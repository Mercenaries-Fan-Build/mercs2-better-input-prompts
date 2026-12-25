#include "resolve.h"

#include <stdio.h>
#include <string.h>

#include "key_icons.h"
#include "text_icons.h"

/* The control each action row drives (the game's table at 0x00B9BCB0, the same in v1.0 and v1.1), in the
 * order of the action list in Mercs2.ini: Forward, Backward, MoveLeft, ... Sprint. */
static const uint8_t ROW_CONTROL[KEY_ROWS] = { 11, 12, 9, 10, 20, 21, 7, 18, 3, 8, 5, 6,
                                               17, 22, 24, 15, 16, 13, 14, 1, 2, 4, 25, 19 };

/* The pad slot of each control (0x00B92A10, the same in both). */
static const uint8_t CONTROL_SLOT[25] = { 25, 12, 14, 15, 13, 0, 2, 3, 1, 16, 17, 19, 18,
                                          20, 21, 23, 22, 6, 4, 9, 7, 5, 10, 11, 8 };

/* The first four slots of each default layout (0x00CF2720 in v1.0, 0x00CF1720 in v1.1): the input that is
 * the top, right, bottom and left face button on a pad of that layout. */
static const uint8_t LAYOUT_FACE[10][4] = {
    { 0x17, 0x16, 0x15, 0x14 }, { 0x14, 0x15, 0x16, 0x17 }, { 0x14, 0x15, 0x16, 0x17 },
    { 0x14, 0x15, 0x16, 0x17 }, { 0x17, 0x15, 0x14, 0x16 }, { 0x17, 0x16, 0x15, 0x14 },
    { 0x17, 0x16, 0x14, 0x15 }, { 0x17, 0x16, 0x15, 0x14 }, { 0x18, 0x15, 0x14, 0x17 },
    { 0x17, 0x15, 0x14, 0x16 },
};

/* Layout 9 whole: the default of an XInput pad. */
static const uint8_t XINPUT_LAYOUT[PAD_SLOTS] = { 0x17, 0x15, 0x14, 0x16, 0x18, 0x19, 0x08, 0x09, 0x1a,
                                                  0x1c, 0x1d, 0x1b, 0x13, 0x11, 0x12, 0x10, 0x00, 0x01,
                                                  0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x35 };

enum { IN_DPAD = 0x10, IN_BUTTON_1 = 0x14, IN_EMPTY = 0x35 };

enum { TOP, RIGHT, BOTTOM, LEFT, LB, RB, LT, RT, BACK, START, LS, RS, GUIDE, TOUCH, BUTTONS };

static const char* const XBOX[BUTTONS] = { "xbox_y", "xbox_b", "xbox_a", "xbox_x", "xbox_lb", "xbox_rb",
                                           "xbox_lt", "xbox_rt", "xbox_back", "xbox_start", "xbox_ls",
                                           "xbox_rs", "xbox_guide", "ps_touchpad" };
static const char* const PS[BUTTONS] = { "ps_triangle", "ps_circle", "ps_cross", "ps_square", "ps_l1",
                                         "ps_r1", "ps_l2", "ps_r2", "ps_share", "ps_options", "ps_l3",
                                         "ps_r3", "ps_home", "ps_touchpad" };
/* Buttons 1, 2, ... of an XInput pad, and of a DualShock 4 or DualSense. */
static const uint8_t XINPUT_BUTTONS[] = { BOTTOM, RIGHT, LEFT, TOP, LB, RB, BACK, START, LS, RS };
static const uint8_t DUALSHOCK_BUTTONS[] = { LEFT, BOTTOM, RIGHT, TOP, LB, RB, LT, RT, BACK, START, LS,
                                             RS, GUIDE, TOUCH };
static const char* const DIRS[4] = { "left", "right", "down", "up" };

static int is_sony(const InputState* in) { return !in->xinput && in->vendor == 0x054C; }

static int is_dualshock(const InputState* in) {
    return is_sony(in) && (in->product == 0x05C4 || in->product == 0x09CC || in->product == 0x0BA0 ||
                           in->product == 0x0CE6 || in->product == 0x0DF2);
}

static void named(Icon* out, const char* name) {
    snprintf(out->name, sizeof(out->name), "qte_%s", name);
    out->frames = 2;
}

/* The place on the pad of its button `n` (from 1), or -1 when the game does not say. */
static int button_place(const InputState* in, int n) {
    int i;
    if (in->xinput) return n <= (int)sizeof(XINPUT_BUTTONS) ? XINPUT_BUTTONS[n - 1] : -1;
    if (is_dualshock(in)) return n <= (int)sizeof(DUALSHOCK_BUTTONS) ? DUALSHOCK_BUTTONS[n - 1] : -1;
    if (in->layout < 0 || in->layout > 9) return -1;
    for (i = 0; i < 4; i++)
        if (LAYOUT_FACE[in->layout][i] == IN_BUTTON_1 + n - 1) return i;
    return -1;
}

static void pad_icon(const InputState* in, int ps, int input, Icon* out) {
    const char* const* set = ps ? PS : XBOX;
    char name[24];
    int place;
    if (input >= IN_EMPTY) {
        named(out, "unbound");
    } else if (input >= IN_BUTTON_1) {
        place = button_place(in, input - IN_BUTTON_1 + 1);
        if (place >= 0) {
            named(out, set[place]);
        } else {
            snprintf(name, sizeof(name), "pad_button_%d", input - IN_BUTTON_1 + 1);
            named(out, name);
        }
    } else if (input >= IN_DPAD) {
        snprintf(name, sizeof(name), "pad_dpad_%s", DIRS[input - IN_DPAD]);
        named(out, name);
    } else if (in->xinput && (input == 8 || input == 9)) {
        named(out, set[input == 8 ? LT : RT]);
    } else {
        if (input < 8)
            snprintf(name, sizeof(name), "%s_%s_%s", ps ? "ps" : "xbox", input < 4 ? "ls" : "rs", DIRS[input & 3]);
        else
            snprintf(name, sizeof(name), "pad_axis%d_%s", input < 12 ? 3 : 4, DIRS[input & 3]);
        named(out, name);
        out->frames = 3;
    }
}

static void key_icon(int32_t key, Icon* out) {
    char name[16];
    if (key > 0 && key < (int32_t)sizeof(KEY_ICONS) * 8 && (KEY_ICONS[key / 8] >> (key % 8) & 1)) {
        snprintf(name, sizeof(name), "key_%03x", (unsigned)key);
        named(out, name);
    } else {
        named(out, "unbound");
    }
}

/* What a menu takes from the keyboard: the arrows, for the d-pad and the left stick alike, Space (or Enter) for
 * Jump, which confirms, and Escape for Melee, which cancels. 0 where the binding is shown. */
static const uint8_t MENU_KEY[13] = { 0, 0xC8, 0xD0, 0xCB, 0xCD, 0, 0x39, 0, 0x01, 0xCB, 0xCD, 0xC8, 0xD0 };

int resolve_icon(const InputState* in, IconMode mode, int control, Icon* out) {
    int row, slot;
    if (control < 1 || control > 24) return 0;
    if (mode == ICONS_KEYBOARD || (mode == ICONS_AUTO && in->last_used == 0)) {
        if (in->menu && control < (int)sizeof(MENU_KEY) && MENU_KEY[control]) {
            key_icon(MENU_KEY[control], out);
            return 1;
        }
        for (row = 0; row < KEY_ROWS && ROW_CONTROL[row] != control; row++) {}
        if (row == KEY_ROWS) return 0;
        key_icon(in->keys[row][0] ? in->keys[row][0] : in->keys[row][1], out);
        return 1;
    }
    slot = CONTROL_SLOT[control];
    if (in->has_pad) {
        pad_icon(in, mode == ICONS_AUTO ? is_sony(in) : mode == ICONS_PLAYSTATION, in->binds[slot], out);
    } else {
        /* A pad set is forced and none is connected: the default buttons. */
        InputState none = { 0 };
        none.xinput = 1;
        pad_icon(&none, mode == ICONS_PLAYSTATION, XINPUT_LAYOUT[slot], out);
    }
    return 1;
}

uint32_t name_hash(const char* name) {
    uint32_t h = 0x811C9DC5u;
    for (; *name; name++) h = (h ^ ((uint8_t)*name | 0x20)) * 0x01000193u;
    return (h ^ 0x2A) * 0x01000193u;
}

/* The controls of each glyph; four for a whole stick, in the order they are read out: up, left, down, right.
 * The game's own tag table (v1.0 0x006265E0, v1.1 0x00626480) gives the glyph of a tag. */
static const uint8_t GLYPH_CONTROL[GLYPHS][GLYPH_ICONS] = {
    { 6 }, { 8 }, { 7 }, { 5 }, { 17 }, { 20 }, { 18 }, { 21 },       /* jump bash reload action crouch pfire sfire pswitch */
    { 11, 9, 12, 10 }, { 15, 13, 16, 14 }, { 19 }, { 22 }, { 0 },     /* move aim sprint zoom - */
    { 23 }, { 24 }, { 0 },                                            /* pause pda - */
    { 9 }, { 10 }, { 11 }, { 12 }, { 13 }, { 14 }, { 15 }, { 16 },    /* left stick L R U D, right stick L R U D */
    { 1 }, { 2 }, { 4 }, { 3 },                                       /* d-pad up down right left */
};
enum { GLYPH_AIM = 9, GLYPH_PAUSE = 13 };

static int text_icon(const char* button, TextIcon* out) {
    size_t i;
    snprintf(out->name, sizeof(out->name), "qti_%s", button);
    out->hash = name_hash(out->name);
    for (i = 0; i < sizeof(TEXT_ICONS) / sizeof(TEXT_ICONS[0]); i++) {
        if (strcmp(TEXT_ICONS[i].name, button) == 0) {
            out->width = TEXT_ICONS[i].width;
            return 1;
        }
    }
    return 0;
}

int resolve_glyph(const InputState* in, IconMode mode, int glyph, TextIcon out[GLYPH_ICONS]) {
    const uint8_t* control;
    Icon icon[GLYPH_ICONS];
    int i, n = 0, keyboard = mode == ICONS_KEYBOARD || (mode == ICONS_AUTO && in->last_used == 0);
    if (glyph < 0 || glyph >= GLYPHS) return 0;
    control = GLYPH_CONTROL[glyph];
    if (!control[0]) return 0;
    /* Looking around is moving the mouse, and the pause key is Escape: Mercs2.ini has no row for either. */
    if (keyboard && glyph == GLYPH_AIM) return text_icon("mouse_move", &out[0]);
    if (keyboard && glyph == GLYPH_PAUSE) return text_icon("key_001", &out[0]);
    for (; n < GLYPH_ICONS && control[n]; n++)
        if (!resolve_icon(in, mode, control[n], &icon[n])) return 0;
    if (n == GLYPH_ICONS) {
        /* The four directions of one stick are that stick. */
        static const char* const ENDS[GLYPH_ICONS] = { "_up", "_left", "_down", "_right" };
        size_t stem = 0;
        for (i = 0; i < n; i++) {
            size_t len = strlen(icon[i].name), end = strlen(ENDS[i]);
            if (icon[i].frames != 3 || len <= end || strcmp(icon[i].name + len - end, ENDS[i]) != 0) break;
            if (i == 0) stem = len - end;
            else if (len - end != stem || memcmp(icon[i].name, icon[0].name, stem) != 0) break;
        }
        if (i == n) {
            memcpy(icon[0].name + stem, "_move", 6);
            return text_icon(icon[0].name + 4, &out[0]);
        }
    }
    for (i = 0; i < n; i++)
        if (!text_icon(icon[i].name + 4, &out[i])) return 0;
    return n;
}

uint32_t find_record_pointer(const uint8_t* code, size_t size, int* hits) {
    static const uint8_t CMP[] = { 0x83, 0xB8, 0xB4, 0x03, 0x00, 0x00, 0xFF };
    uint32_t found = 0, p;
    size_t i;
    *hits = 0;
    for (i = 0; i + 5 + sizeof(CMP) <= size; i++) {
        if (code[i] != 0xA1 || memcmp(code + i + 5, CMP, sizeof(CMP)) != 0) continue;
        memcpy(&p, code + i + 1, 4);
        if (*hits && p != found) return 0;
        found = p;
        ++*hits;
    }
    return found;
}

uint32_t find_menu_flag(const uint8_t* code, size_t size) {
    /* cmp [flag], bl; push esi; push edi; mov [esp+0x10], ecx; jz +0x16: the game state's update */
    static const uint8_t AFTER[] = { 0x56, 0x57, 0x89, 0x4C, 0x24, 0x10, 0x74, 0x16 };
    uint32_t found = 0;
    size_t i;
    for (i = 0; i + 6 + sizeof(AFTER) <= size; i++) {
        if (code[i] != 0x38 || code[i + 1] != 0x1D || memcmp(code + i + 6, AFTER, sizeof(AFTER)) != 0) continue;
        if (found) return 0;
        memcpy(&found, code + i + 2, 4);
    }
    return found;
}

/* The address of the code that starts with `sig`, 0 unless every match agrees. With `call`, that is where the
 * `call` right after the signature goes. */
static uint32_t find_sig(const uint8_t* code, size_t size, uint32_t va, const uint8_t* sig, size_t len, int call) {
    uint32_t found = 0, at;
    int32_t rel;
    size_t i;
    for (i = 0; i + len + 4 <= size; i++) {
        if (code[i] != sig[0] || memcmp(code + i, sig, len) != 0) continue;
        at = va + (uint32_t)i;
        if (call) {
            memcpy(&rel, code + i + len, 4);
            at += (uint32_t)len + 4 + (uint32_t)rel;
        }
        if (found && at != found) return 0;
        found = at;
    }
    return found;
}

int find_text_code(const uint8_t* code, size_t size, uint32_t va, TextCode* out) {
    /* mov eax, ecx; cmp dword [eax+0x164], 0; jz +5; jmp */
    static const uint8_t DRAW[] = { 0x8B, 0xC1, 0x83, 0xB8, 0x64, 0x01, 0x00, 0x00, 0x00, 0x74, 0x05, 0xE9 };
    /* push ecx; push 1; push 0x28; xor eax, eax; xor ecx, ecx; call: a new segment of a line */
    static const uint8_t ALLOC[] = { 0x51, 0x6A, 0x01, 0x6A, 0x28, 0x33, 0xC0, 0x33, 0xC9, 0xE8 };
    /* movzx ecx, word [esi+edx]; mov eax, [eax+4]; push ecx; call: adding up a segment's width */
    static const uint8_t WIDTH[] = { 0x0F, 0xB7, 0x0C, 0x16, 0x8B, 0x40, 0x04, 0x51, 0xE8 };
    out->draw = find_sig(code, size, va, DRAW, sizeof(DRAW), 0);
    out->alloc = find_sig(code, size, va, ALLOC, sizeof(ALLOC), 1);
    out->char_width = find_sig(code, size, va, WIDTH, sizeof(WIDTH), 1);
    return out->draw && out->alloc && out->char_width;
}
