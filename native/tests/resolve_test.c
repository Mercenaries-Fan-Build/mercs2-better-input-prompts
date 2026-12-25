/* resolve_test <icon folder> [unpacked game image]... */
#include "resolve.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_failed;
static const char* g_icons;

static void icon_is(int line, const InputState* in, IconMode mode, int control, const char* want) {
    Icon got = { "", 0 };
    char path[512];
    FILE* f;
    unsigned char h[24];
    int ok = resolve_icon(in, mode, control, &got);
    if (!want) {
        if (ok) { printf("line %d: got %s, want none\n", line, got.name); g_failed++; }
        return;
    }
    if (!ok || strcmp(got.name, want) != 0) { printf("line %d: got \"%s\", want %s\n", line, got.name, want); g_failed++; return; }
    /* The icon exists, and its shape is the one its frame count says. */
    snprintf(path, sizeof(path), "%s/%s.png", g_icons, got.name);
    f = fopen(path, "rb");
    if (!f || fread(h, 1, 24, f) != 24) { printf("line %d: %s is missing\n", line, path); g_failed++; if (f) fclose(f); return; }
    fclose(f);
    if ((h[18] << 8 | h[19]) != (got.frames == 3 ? 1024 : 256)) { printf("line %d: %s does not have %d frames\n", line, path, got.frames); g_failed++; }
}
#define IS(in, mode, control, want) icon_is(__LINE__, in, mode, control, want)
#define CHECK(c) do { if (!(c)) { printf("line %d: %s\n", __LINE__, #c); g_failed++; } } while (0)

enum { TOP = 5, BOTTOM, LEFT, RIGHT, S_LEFT, S_RIGHT, S_UP, S_DOWN };
enum { FORWARD = 0, RELOAD = 6, MELEE = 9, USE = 10, JUMP = 11 };

/* The shipped Mercs2.ini: [Actions1], [Actions2] and its two pad sections. */
static InputState shipped(void) {
    static const int KEYS[KEY_ROWS] = { 0x11, 0x1f, 0x1e, 0x20, 0x100, 0x0f, 0x13, 0x101, 0x2f, 0x21, 0x12, 0x39,
                                        0x2e, 0x30, 0x32, 0x17, 0x25, 0x24, 0x26, 2, 3, 5, 0x1d, 0x2a };
    InputState in = { 0 };
    int i;
    for (i = 0; i < KEY_ROWS; i++) in.keys[i][0] = KEYS[i];
    in.keys[MELEE][1] = 0x102;
    return in;
}
static InputState pad(int xinput, int vendor, int product, int layout, const char* binds) {
    InputState in = shipped();
    int i;
    in.last_used = xinput ? 2 : 1;
    in.has_pad = 1; in.xinput = xinput; in.vendor = (uint16_t)vendor; in.product = (uint16_t)product; in.layout = layout;
    for (i = 0; i < PAD_SLOTS; i++) { unsigned b; sscanf(binds + 2 * i, "%2x", &b); in.binds[i] = (uint8_t)b; }
    return in;
}
static const char L0[] = "171615141a1b18191c1e1f1d13111210000102030405060735";
static const char L9[] = "17151416181908091a1c1d1b13111210000102030405060735";

static void rules(void) {
    InputState in = shipped(), none;
    int c, k, i;
    IS(&in, ICONS_AUTO, BOTTOM, "qte_key_039"); IS(&in, ICONS_AUTO, RIGHT, "qte_key_021");
    IS(&in, ICONS_AUTO, LEFT, "qte_key_013");   IS(&in, ICONS_AUTO, TOP, "qte_key_012");
    IS(&in, ICONS_AUTO, S_LEFT, "qte_key_01e"); IS(&in, ICONS_AUTO, S_RIGHT, "qte_key_020");
    IS(&in, ICONS_AUTO, S_UP, "qte_key_011");   IS(&in, ICONS_AUTO, S_DOWN, "qte_key_01f");
    IS(&in, ICONS_AUTO, 0, NULL); IS(&in, ICONS_AUTO, 23, NULL); IS(&in, ICONS_AUTO, 26, NULL);
    /* Rebound keys: another key, a mouse button, the alternate alone, nothing, a key id with no key. */
    in.keys[RELOAD][0] = 0x14;  IS(&in, ICONS_AUTO, LEFT, "qte_key_014");
    in.keys[RELOAD][0] = 0x103; IS(&in, ICONS_AUTO, LEFT, "qte_key_103");
    in.keys[MELEE][0] = 0;      IS(&in, ICONS_AUTO, RIGHT, "qte_key_102");
    in.keys[MELEE][1] = 0;      IS(&in, ICONS_AUTO, RIGHT, "qte_unbound");
    in.keys[USE][0] = 0x54;     IS(&in, ICONS_AUTO, TOP, "qte_unbound");
    in.keys[USE][0] = 0x7fffffff; IS(&in, ICONS_AUTO, TOP, "qte_unbound");
    in.keys[FORWARD][0] = 0xc8; IS(&in, ICONS_AUTO, S_UP, "qte_key_0c8");

    in = pad(1, 0, 0, 9, L9);
    IS(&in, ICONS_AUTO, BOTTOM, "qte_xbox_a"); IS(&in, ICONS_AUTO, RIGHT, "qte_xbox_b");
    IS(&in, ICONS_AUTO, LEFT, "qte_xbox_x");   IS(&in, ICONS_AUTO, TOP, "qte_xbox_y");
    IS(&in, ICONS_AUTO, S_LEFT, "qte_xbox_ls_left"); IS(&in, ICONS_AUTO, S_RIGHT, "qte_xbox_ls_right");
    IS(&in, ICONS_AUTO, S_UP, "qte_xbox_ls_up");     IS(&in, ICONS_AUTO, S_DOWN, "qte_xbox_ls_down");
    /* Forced sets keep the player's own bindings. */
    IS(&in, ICONS_PLAYSTATION, LEFT, "qte_ps_square"); IS(&in, ICONS_KEYBOARD, LEFT, "qte_key_013");
    in.binds[3] = 0x19; IS(&in, ICONS_AUTO, LEFT, "qte_xbox_rb"); IS(&in, ICONS_PLAYSTATION, LEFT, "qte_ps_r1");
    in.binds[3] = 9;    IS(&in, ICONS_AUTO, LEFT, "qte_xbox_rt");
    in.binds[3] = 0x10; IS(&in, ICONS_AUTO, LEFT, "qte_pad_dpad_left");
    in.binds[3] = 0x35; IS(&in, ICONS_AUTO, LEFT, "qte_unbound");
    in.binds[3] = 7;    IS(&in, ICONS_AUTO, LEFT, "qte_xbox_rs_up");
    /* The pad stays connected; the keyboard was used last. */
    in.last_used = 0;   IS(&in, ICONS_AUTO, BOTTOM, "qte_key_039"); IS(&in, ICONS_XBOX, BOTTOM, "qte_xbox_a");

    in = pad(0, 0x054C, 0x09CC, 0, L0);
    IS(&in, ICONS_AUTO, BOTTOM, "qte_ps_cross"); IS(&in, ICONS_AUTO, RIGHT, "qte_ps_circle");
    IS(&in, ICONS_AUTO, LEFT, "qte_ps_square");  IS(&in, ICONS_AUTO, TOP, "qte_ps_triangle");
    IS(&in, ICONS_AUTO, S_UP, "qte_ps_ls_up");   IS(&in, ICONS_XBOX, LEFT, "qte_xbox_x");
    in.binds[3] = 0x1a; IS(&in, ICONS_AUTO, LEFT, "qte_ps_l2");

    /* Other pads: Xbox icons where the game knows the button's place, its number elsewhere. */
    in = pad(0, 0x1234, 0x5678, 0, L0);
    IS(&in, ICONS_AUTO, BOTTOM, "qte_xbox_a"); IS(&in, ICONS_AUTO, TOP, "qte_xbox_y");
    in.binds[3] = 0x1a; IS(&in, ICONS_AUTO, LEFT, "qte_pad_button_7");
    in.binds[3] = 8;    IS(&in, ICONS_AUTO, LEFT, "qte_pad_axis3_left");

    none = shipped();
    IS(&none, ICONS_PLAYSTATION, BOTTOM, "qte_ps_cross"); IS(&none, ICONS_XBOX, S_UP, "qte_xbox_ls_up");

    /* Every input of every device has an icon file. */
    for (k = -1; k < 0x200; k++) {
        Icon out;
        in = shipped(); in.keys[RELOAD][0] = k;
        resolve_icon(&in, ICONS_AUTO, LEFT, &out); IS(&in, ICONS_AUTO, LEFT, out.name);
    }
    for (i = 0; i < 4; i++) for (k = 0; k < 256; k++) for (c = ICONS_AUTO; c <= ICONS_XBOX; c++) {
        Icon out;
        in = pad(i == 0, i == 1 || i == 2 ? 0x054C : 0x1234, i == 1 ? 0x0CE6 : 0x0268, i == 0 ? 9 : 0, L0);
        in.binds[3] = (uint8_t)k;
        resolve_icon(&in, (IconMode)c, LEFT, &out); IS(&in, (IconMode)c, LEFT, out.name);
    }
}

/* The icons of glyph U+E000 + n, joined by spaces; each has its file. */
static void glyph_is(int line, const InputState* in, IconMode mode, int glyph, const char* want) {
    TextIcon got[GLYPH_ICONS];
    char all[160] = "", path[512];
    FILE* f;
    int i, n = resolve_glyph(in, mode, glyph, got);
    for (i = 0; i < n; i++) {
        if (i) strcat(all, " ");
        strcat(all, got[i].name);
        snprintf(path, sizeof(path), "%s/%s.png", g_icons, got[i].name);
        f = fopen(path, "rb");
        if (!f) { printf("line %d: %s is missing\n", line, path); g_failed++; } else fclose(f);
        if (!(got[i].width > 0.3f && got[i].width < 3)) { printf("line %d: %s is %f wide\n", line, got[i].name, got[i].width); g_failed++; }
    }
    if (want && strcmp(all, want) != 0) { printf("line %d: got \"%s\", want \"%s\"\n", line, all, want); g_failed++; }
}
#define GLYPH(in, mode, glyph, want) glyph_is(__LINE__, in, mode, glyph, want)

static void glyphs(void) {
    InputState in = shipped();
    int d, m, g, k;
    CHECK(name_hash("qti_key_012") == 0x44A3BB8F);   /* tools/pandemic_hash.py --m2 */
    GLYPH(&in, ICONS_AUTO, 3, "qti_key_012");
    GLYPH(&in, ICONS_AUTO, 2, "qti_key_013");
    GLYPH(&in, ICONS_AUTO, 8, "qti_key_011 qti_key_01e qti_key_01f qti_key_020");
    GLYPH(&in, ICONS_AUTO, 9, "qti_mouse_move");
    GLYPH(&in, ICONS_AUTO, 13, "qti_key_001");
    GLYPH(&in, ICONS_AUTO, 24, "qti_key_002");
    GLYPH(&in, ICONS_AUTO, 27, "qti_key_02f");
    GLYPH(&in, ICONS_AUTO, 12, ""); GLYPH(&in, ICONS_AUTO, 15, "");
    GLYPH(&in, ICONS_AUTO, -1, ""); GLYPH(&in, ICONS_AUTO, 28, "");
    in.keys[USE][0] = 0x10; GLYPH(&in, ICONS_AUTO, 3, "qti_key_010");
    GLYPH(&in, ICONS_AUTO, 18, "qti_key_011"); GLYPH(&in, ICONS_AUTO, 19, "qti_key_01f");
    /* A menu: its own keys, whatever is bound. */
    in.menu = 1; in.keys[JUMP][0] = 0x14; in.keys[FORWARD][0] = 0;
    GLYPH(&in, ICONS_AUTO, 0, "qti_key_039"); GLYPH(&in, ICONS_AUTO, 1, "qti_key_001");
    GLYPH(&in, ICONS_AUTO, 8, "qti_key_0c8 qti_key_0cb qti_key_0d0 qti_key_0cd");
    GLYPH(&in, ICONS_AUTO, 16, "qti_key_0cb"); GLYPH(&in, ICONS_AUTO, 17, "qti_key_0cd");
    GLYPH(&in, ICONS_AUTO, 18, "qti_key_0c8"); GLYPH(&in, ICONS_AUTO, 19, "qti_key_0d0");
    GLYPH(&in, ICONS_AUTO, 24, "qti_key_0c8"); GLYPH(&in, ICONS_AUTO, 25, "qti_key_0d0");
    GLYPH(&in, ICONS_AUTO, 26, "qti_key_0cd"); GLYPH(&in, ICONS_AUTO, 27, "qti_key_0cb");
    GLYPH(&in, ICONS_AUTO, 3, "qti_key_010"); GLYPH(&in, ICONS_XBOX, 18, "qti_xbox_ls_up");
    in.menu = 0; GLYPH(&in, ICONS_AUTO, 0, "qti_key_014");
    in = pad(1, 0, 0, 9, L9);
    GLYPH(&in, ICONS_AUTO, 3, "qti_xbox_y"); GLYPH(&in, ICONS_AUTO, 8, "qti_xbox_ls_move");
    GLYPH(&in, ICONS_AUTO, 9, "qti_xbox_rs_move"); GLYPH(&in, ICONS_AUTO, 13, "qti_xbox_start");
    GLYPH(&in, ICONS_PLAYSTATION, 8, "qti_ps_ls_move"); GLYPH(&in, ICONS_AUTO, 24, "qti_pad_dpad_up");
    in.binds[19] = 0x10;    /* Forward on the d-pad: no longer one stick */
    GLYPH(&in, ICONS_AUTO, 8, "qti_pad_dpad_left qti_xbox_ls_left qti_xbox_ls_down qti_xbox_ls_right");
    /* Every device, set and input. */
    for (d = 0; d < 4; d++) for (m = ICONS_AUTO; m <= ICONS_XBOX; m++) for (k = 0; k < 256; k++) {
        in = pad(d == 0, d == 1 || d == 2 ? 0x054C : 0x1234, d == 1 ? 0x0CE6 : 0x0268, d == 0 ? 9 : 0, L0);
        memset(in.binds, k, sizeof(in.binds));
        for (g = 0; g < KEY_ROWS; g++) in.keys[g][0] = k + 16;
        for (g = 0; g < GLYPHS; g++) GLYPH(&in, (IconMode)m, g, NULL);
    }
}

/* The tables compiled in, against a game image. */
static uint32_t u32(const uint8_t* p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
static void image(const char* path) {
    static const uint32_t ROWS[] = { 11, 12, 9, 10, 20, 21, 7, 18, 3, 8, 5, 6, 17, 22, 24, 15, 16, 13, 14, 1, 2, 4, 25, 19 };
    static const uint32_t SLOTS[] = { 25, 12, 14, 15, 13, 0, 2, 3, 1, 16, 17, 19, 18, 20, 21, 23, 22, 6, 4, 9, 7, 5, 10, 11, 8 };
    FILE* f = fopen(path, "rb");
    uint8_t* b; long n; uint8_t *pe, *s; uint32_t p; int hits, i, rows = 0, slots = 0, layouts = 0;
    if (!f) { printf("%s: cannot open\n", path); g_failed++; return; }
    fseek(f, 0, SEEK_END); n = ftell(f); rewind(f);
    b = malloc((size_t)n); if (fread(b, 1, (size_t)n, f) != (size_t)n) { printf("%s: short read\n", path); g_failed++; }
    fclose(f);
    pe = b + u32(b + 60); s = pe + 24 + (pe[20] | pe[21] << 8);
    p = find_record_pointer(b + u32(s + 20), u32(s + 16), &hits);
    printf("  menu flag 0x%08X\n", find_menu_flag(b + u32(s + 20), u32(s + 16)));
    CHECK(find_menu_flag(b + u32(s + 20), u32(s + 16)) != 0);
    for (long o = 0; o + 250 < n; o += 4) {
        rows += !memcmp(b + o, ROWS, sizeof(ROWS)); slots += !memcmp(b + o, SLOTS, sizeof(SLOTS));
        for (i = 0; b[o] == 0x17 && i < 25; i++) { unsigned x; sscanf(L0 + 2 * i, "%2x", &x); if (b[o + i] != x) break; }
        if (b[o] == 0x17 && i == 25) {
            unsigned x; for (i = 0; i < 25; i++) { sscanf(L9 + 2 * i, "%2x", &x); if (b[o + 225 + i] != x) break; }
            layouts += i == 25;
        }
    }
    printf("%s: record pointer 0x%08X from %d sites; tables: rows %d, slots %d, layouts %d\n", path, p, hits, rows, slots, layouts);
    {
        TextCode t;
        uint32_t va = u32(pe + 24 + 28) + u32(s + 12);
        int ok = find_text_code(b + u32(s + 20), u32(s + 16), va, &t);
        const uint8_t* jt;
        uint32_t at = 0, tag;
        printf("  text: draw 0x%08X, alloc 0x%08X, char width 0x%08X\n", t.draw, t.alloc, t.char_width);
        CHECK(ok);
        /* The game's glyph for each tag: cmp eax, 0x4f; ja; jmp [eax*4 + table]. */
        for (long o = 0; o + 16 < n && !at; o++) if (!memcmp(b + o, "\x83\xF8\x4F\x0F\x87\x61\x01\x00\x00\xFF\x24\x85", 12)) at = u32(b + o + 12);
        CHECK(at != 0);
        jt = b + u32(s + 20) + (at - va);
        for (tag = 0x2D; at && tag <= 0x4D; tag++) {
            static const uint8_t GLYPH_OF[] = { 8, 8, 9, 9, 11, 4, 1, 1, 0, 2, 10, 6, 27, 5, 7, 14, 13, 24, 3, 255, 255,
                                                16, 17, 18, 19, 20, 21, 22, 23, 27, 26, 24, 25 };
            const uint8_t* c = b + u32(s + 20) + (u32(jt + 4 * tag) - va);
            if (GLYPH_OF[tag - 0x2D] == 255) continue;   /* confirm and cancel: jump or bash, by region */
            if (!(c[0] == 0x66 && c[1] == 0xB8 && c[2] == GLYPH_OF[tag - 0x2D] && c[3] == 0xE0)) { printf("tag 0x%02X: %02X %02X %02X %02X\n", tag, c[0], c[1], c[2], c[3]); g_failed++; }
        }
    }
    CHECK(p != 0); CHECK(rows == 1); CHECK(slots == 1); CHECK(layouts == 1);
    free(b);
}

int main(int argc, char** argv) {
    if (argc < 2) return 2;
    g_icons = argv[1];
    rules();
    glyphs();
    for (int i = 2; i < argc; i++) image(argv[i]);
    printf(g_failed ? "%d FAILED\n" : "ok\n", g_failed);
    return g_failed != 0;
}
