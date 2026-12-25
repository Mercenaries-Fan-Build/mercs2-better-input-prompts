#include "text.h"

#include <m2_hook.h>

#include <string.h>
#include <windows.h>

/* A run of a line. The game lays a line out as a list of these and draws one after another. */
typedef struct Segment {
    int kind;
    int colour;
    float width, height;
    uint16_t* text;               /* freed with the segment */
    uint8_t line_end, pad0[3];
    uint32_t texture;
    uint8_t arrow, pad1[3];
    uint32_t percent;             /* of a bar; 100 in every other kind, which is where an icon keeps its mark */
    struct Segment* next;
} Segment;
typedef char segment_is_0x28[sizeof(Segment) == 0x28 ? 1 : -1];

enum { SEG_NONE = 0, SEG_TEXT = 1, SEG_IMAGE = 2 };
enum { COLOUR_WHITE = 4 };        /* [white]: a texture's own colours, at the widget's opacity */
enum { WIDGET_FONT = 0x158, WIDGET_DRAWN = 0x164 };
enum { FIRST_GLYPH = 0xE000 };
#define MARK 0x51540000u          /* | icon << 8 | glyph */

typedef struct { int count[GLYPHS]; TextIcon icon[GLYPHS][GLYPH_ICONS]; } IconTable;

static IconTable g_tables[2];
static const IconTable* volatile g_icons;   /* one of g_tables, or NULL */
static TextCode g_code;
static void(__fastcall* g_draw)(void* widget, int edx, int arg);

/* Built for x87, so the compiler keeps nothing in the xmm registers these two calls overwrite. */
static void* Alloc(uint32_t size) {
    void* p;
    uint32_t zero_a = 0, zero_c = 0;
    __asm__ volatile("pushl $1\n\tpushl %[size]\n\tcall *%[fn]\n\taddl $8, %%esp"
                     : "=a"(p), "+c"(zero_c)
                     : "0"(zero_a), [size] "S"(size), [fn] "D"(g_code.alloc)
                     : "edx", "memory", "cc");
    return p;
}

/* The advance of `c`; `font` is the widget's loaded font. The game's function takes its argument off the stack. */
static float CharWidth(const uint8_t* font, uint16_t c) {
    float w;
    uint32_t a = *(const uint32_t*)(font + 4), ch = c;
    __asm__ volatile("pushl %[ch]\n\tcall *%[fn]\n\tmovss %%xmm0, %[w]"
                     : "+a"(a), [w] "=m"(w)
                     : [ch] "S"(ch), [fn] "D"(g_code.char_width)
                     : "ecx", "edx", "memory", "cc");
    return w;
}

static float TextWidth(const uint8_t* font, const uint16_t* s) {
    float w = 0;
    for (; *s; s++) w += CharWidth(font, *s);
    return w;
}

/* Show the icon that segment stands for now. A place with none, such as the last three of "move" on a pad,
 * takes no room. */
static void Refresh(Segment* s, const IconTable* icons) {
    int glyph = s->percent & 0xFF, i = s->percent >> 8 & 0xFF;
    if (i < icons->count[glyph]) {
        s->kind = SEG_IMAGE;
        s->texture = icons->icon[glyph][i].hash;
        s->width = icons->icon[glyph][i].width * s->height;
    } else {
        s->kind = SEG_NONE;
        s->width = 0;
    }
}

/* Cut the first control glyph out of `s` and put its icons there. Returns the text after it, or NULL. */
static Segment* Split(const uint8_t* font, Segment* s, const IconTable* icons) {
    Segment *last = s, *made[GLYPH_ICONS + 1] = { 0 }, *next = s->next;
    uint16_t *p, *rest = NULL;
    uint8_t line_end = s->line_end;
    size_t len;
    int i, glyph;
    for (p = s->text; *p; p++)
        if (*p >= FIRST_GLYPH && *p < FIRST_GLYPH + GLYPHS && icons->count[*p - FIRST_GLYPH]) break;
    if (!*p) return NULL;
    glyph = *p - FIRST_GLYPH;

    for (len = 0; p[1 + len]; len++) {}
    for (i = 0; i <= GLYPH_ICONS; i++) {
        if (i == GLYPH_ICONS && !len) break;
        made[i] = Alloc(sizeof(Segment));
        if (!made[i]) return NULL;
        memset(made[i], 0, sizeof(Segment));
        made[i]->percent = 100;
        made[i]->height = s->height;
    }
    if (len) {
        rest = Alloc((uint32_t)(len + 1) * 2);
        if (!rest) return NULL;
        memcpy(rest, p + 1, (len + 1) * 2);
    }

    *p = 0;
    s->width = TextWidth(font, s->text);
    s->line_end = 0;
    for (i = 0; i < GLYPH_ICONS; i++) {
        made[i]->colour = COLOUR_WHITE;
        made[i]->percent = MARK | (uint32_t)i << 8 | (uint32_t)glyph;
        Refresh(made[i], icons);
        last = last->next = made[i];
    }
    if (len) {
        made[GLYPH_ICONS]->kind = SEG_TEXT;
        made[GLYPH_ICONS]->colour = s->colour;
        made[GLYPH_ICONS]->text = rest;
        made[GLYPH_ICONS]->width = TextWidth(font, rest);
        last = last->next = made[GLYPH_ICONS];
    }
    last->line_end = line_end;
    last->next = next;
    return len ? last : NULL;
}

/* Draws a text widget; every frame while it shows. */
static void __fastcall Draw(uint8_t* widget, int edx, int arg) {
    const IconTable* icons = g_icons;
    const uint8_t* font = *(const uint8_t**)(widget + WIDGET_FONT);
    Segment *s, *rest;
    for (s = icons ? *(Segment**)(widget + WIDGET_DRAWN) : NULL; s; s = s->next) {
        if ((s->percent & 0xFFFF0000u) == MARK) Refresh(s, icons);
        while (s->kind == SEG_TEXT && s->text && font && *font && (rest = Split(font, s, icons)) != NULL) s = rest;
    }
    g_draw(widget, edx, arg);
}

int text_install(const TextCode* code, const char** why) {
    g_code = *code;
    if (!m2_hook_init()) { *why = "the hook library did not start"; return 0; }
    if (!m2_hook_attach((void*)(uintptr_t)code->draw, (void*)Draw, (void**)&g_draw)) {
        *why = "the text drawing could not be hooked";
        return 0;
    }
    return 1;
}

void text_set_icons(const InputState* in, IconMode mode) {
    IconTable* t = g_icons == &g_tables[0] ? &g_tables[1] : &g_tables[0];
    int i;
    if (!in) { g_icons = NULL; return; }
    for (i = 0; i < GLYPHS; i++) t->count[i] = resolve_glyph(in, mode, i, t->icon[i]);
    MemoryBarrier();
    g_icons = t;
}
