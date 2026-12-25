/* Which icon shows a prompt, from what the game's input record says. No Windows or game calls here, so
 * native/tests runs it on the build machine. */
#ifndef RESOLVE_H
#define RESOLVE_H

#include <stddef.h>
#include <stdint.h>

/* `icons` in better_input_prompts.ini. */
typedef enum { ICONS_AUTO, ICONS_KEYBOARD, ICONS_PLAYSTATION, ICONS_XBOX } IconMode;

enum { KEY_ROWS = 24, PAD_SLOTS = 25 };

typedef struct {
    int last_used;                /* 0 keyboard and mouse, otherwise a pad */
    int32_t keys[KEY_ROWS][2];    /* per action row: the main key and the alternate, 0 for none */
    int menu;                     /* a menu is open: the keyboard has the menus' own keys, whatever is bound */
    int has_pad;                  /* the fields below describe a pad */
    int xinput;                   /* the pad is an XInput one */
    uint16_t vendor, product;
    int layout;                   /* the game's button layout for this pad, 0 to 9 */
    uint8_t binds[PAD_SLOTS];     /* per action slot: an input of the game's 54-entry list */
} InputState;

typedef struct {
    char name[32];
    int frames;                   /* 2: a button texture; 3: a stick texture */
} Icon;

/* The icon for the prompt that waits for `control` (the scripts' Controller.* / Joystick.BUTTON_* number,
 * 1 to 24). 0 when no action feeds that control. */
int resolve_icon(const InputState* in, IconMode mode, int control, Icon* out);

/* Find the game's pointer to its input record in `size` bytes of code: `mov eax, [p]; cmp dword ptr
 * [eax+0x3B4], -1`, the test of Gui.IsXboxController. Counts the sites in *hits; 0 when there is none or
 * they do not all read one pointer. */
uint32_t find_record_pointer(const uint8_t* code, size_t size, int* hits);

/* Find the byte LTILibName.ChangeShellState sets while a menu has the keyboard, in `size` bytes of code. 0 unless
 * exactly one place in the code matches. */
uint32_t find_menu_flag(const uint8_t* code, size_t size);

/* The control glyphs of the game's text fonts, U+E000 to U+E01B: what `[action]`, `[reload]` ... become. */
enum { GLYPHS = 28, GLYPH_ICONS = 4 };

typedef struct {
    char name[32];
    uint32_t hash;                /* of `name` */
    float width;                  /* for a height of 1 */
} TextIcon;

/* The icons that stand for glyph U+E000 + `glyph` in a line of text. Returns how many, 0 for a glyph that is
 * no control. "Move" on a keyboard is four. */
int resolve_glyph(const InputState* in, IconMode mode, int glyph, TextIcon out[GLYPH_ICONS]);

/* The game's text code. */
typedef struct {
    uint32_t draw;                /* the text widget's draw method */
    uint32_t alloc;               /* the game's allocator: size and alignment pushed, eax and ecx 0 */
    uint32_t char_width;          /* a character pushed, which it pops; the font in eax; the width comes back in xmm0 */
} TextCode;

/* Find them in `size` bytes of code that run at `va`. 0 when any is missing or is not the only match. */
int find_text_code(const uint8_t* code, size_t size, uint32_t va, TextCode* out);

/* The game's name hash. */
uint32_t name_hash(const char* name);

#endif
