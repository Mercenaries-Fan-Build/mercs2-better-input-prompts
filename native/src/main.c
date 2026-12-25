/* better_input_prompts.asi: gives the hijack HUD script the icon of the key or button the player has bound to a
 * prompt, on the device they used last, and draws the same icons in the game's text (text.c). */
#include <m2_ini.h>
#include <m2_log.h>
#include <m2_lua.h>
#include <m2_luastack.h>
#include <m2_version.h>

#include <string.h>
#include <windows.h>

#include "resolve.h"
#include "text.h"

/* The input record, at the same offsets in v1.0 and v1.1. */
enum {
    REC_PAD_COUNT = 0x58,
    REC_PAD_0 = 0x5C,
    PAD_PRODUCT_GUID = 0x118,   /* DirectInput's guidProduct: vendor id, then product id */
    PAD_NAME = 0x238,
    PAD_LAYOUT = 0x340,
    PAD_XINPUT_INDEX = 0x358,   /* -1 for a DirectInput pad */
    PAD_BINDS = 0x374,
    REC_KEYS = 0xEA0,
    REC_LAST_USED = 0xFB8,
};

static IconMode g_mode = ICONS_AUTO;
static uint8_t* const* g_record;       /* the game's pointer to the record */
static const uint8_t* g_menu;          /* the game's "a menu has the keyboard" byte */
static void* g_lua_global;             /* the global state g_callback belongs to */
static int g_callback;
static DWORD g_last_check;
static InputState g_seen;              /* what the icons on screen were chosen from */
static int g_seen_valid;
static int g_text_ready;               /* the text hook is in */
static int g_text_loaded;              /* the script has loaded the text icons */

static int ReadState(InputState* in) {
    const uint8_t* rec = g_record ? *g_record : NULL;
    const uint8_t* pad;
    if (!rec) return 0;
    memset(in, 0, sizeof(*in));
    in->last_used = *(const int*)(rec + REC_LAST_USED);
    memcpy(in->keys, rec + REC_KEYS, sizeof(in->keys));
    in->menu = g_menu && *g_menu;
    /* The player is always on the first pad. */
    if (*(const int*)(rec + REC_PAD_COUNT) > 0) {
        pad = rec + REC_PAD_0;
        in->has_pad = 1;
        in->xinput = *(const int*)(pad + PAD_XINPUT_INDEX) != -1;
        in->vendor = *(const uint16_t*)(pad + PAD_PRODUCT_GUID);
        in->product = *(const uint16_t*)(pad + PAD_PRODUCT_GUID + 2);
        in->layout = *(const int*)(pad + PAD_LAYOUT);
        memcpy(in->binds, pad + PAD_BINDS, sizeof(in->binds));
    }
    return 1;
}

/* InputPrompts.GetIcon(control) -> texture name, frame count; nothing for a control no action feeds. */
static int GetIcon(void* L) {
    InputState in;
    Icon icon;
    double control;
    if (!m2_lua_arg_number(L, 0, &control)) {
        m2_lua_raise(L, "InputPrompts.GetIcon: a control number is required");
        return 0;
    }
    if (!ReadState(&in)) {
        m2_lua_raise(L, "InputPrompts.GetIcon: the game has no input record yet");
        return 0;
    }
    if (!resolve_icon(&in, g_mode, (int)control, &icon)) return 0;
    m2_lua_push_string(L, icon.name, -1);
    m2_lua_push_number(L, icon.frames);
    return 2;
}

/* InputPrompts.GetTextIcon(glyph, n) -> name of the nth texture (from 1) that stands for a control glyph (0 to 27)
 * in text; nothing past the last. */
static int GetTextIcon(void* L) {
    InputState in;
    TextIcon icons[GLYPH_ICONS];
    double glyph, n;
    if (!m2_lua_arg_number(L, 0, &glyph) || !m2_lua_arg_number(L, 1, &n)) {
        m2_lua_raise(L, "InputPrompts.GetTextIcon: a glyph and an icon number are required");
        return 0;
    }
    if (!g_text_ready) return 0;
    if (!ReadState(&in)) {
        m2_lua_raise(L, "InputPrompts.GetTextIcon: the game has no input record yet");
        return 0;
    }
    if (n < 1 || n > resolve_glyph(&in, g_mode, (int)glyph, icons)) return 0;
    m2_lua_push_string(L, icons[(int)n - 1].name, -1);
    return 1;
}

/* InputPrompts.ShowTextIcons(): the textures of every GetTextIcon are loaded; draw them. */
static int ShowTextIcons(void* L) {
    InputState in;
    if (!g_text_ready) return 0;
    if (!ReadState(&in)) {
        m2_lua_raise(L, "InputPrompts.ShowTextIcons: the game has no input record yet");
        return 0;
    }
    g_text_loaded = 1;
    text_set_icons(&in, g_mode);
    return 0;
}

static void* GlobalOf(void* L) { return *(void**)((uint8_t*)L + 0x10); }

/* InputPrompts.OnChange(fn): call fn whenever an icon changes: another device, a new binding, or a menu. */
static int OnChange(void* L) {
    int ref = m2_lua_ref(L, 1);
    if (!ref) {
        m2_lua_raise(L, "InputPrompts.OnChange: a function is required");
        return 0;
    }
    if (g_callback && g_lua_global == GlobalOf(L)) m2_lua_unref(L, g_callback);
    g_callback = ref;
    g_lua_global = GlobalOf(L);
    g_seen_valid = 0;
    return 0;
}

static const m2_lua_reg LIB[] = { { "GetIcon", GetIcon }, { "OnChange", OnChange },
                                  { "GetTextIcon", GetTextIcon }, { "ShowTextIcons", ShowTextIcons }, { NULL, NULL } };

static void OnTick(void* L, void* ud) {
    InputState in;
    Icon icon;
    DWORD t = GetTickCount();
    int i, status;
    (void)ud;
    if (!g_callback || t - g_last_check < 50) return;
    if (!m2_lua_state_ok(L)) return;
    if (GlobalOf(L) != g_lua_global) {
        /* The front end: the world's scripts and the textures they loaded are gone. */
        if (g_text_loaded) text_set_icons(NULL, g_mode);
        g_text_loaded = 0;
        return;
    }
    g_last_check = t;
    if (!ReadState(&in)) return;
    if (g_seen_valid && memcmp(&in, &g_seen, sizeof(in)) == 0) return;
    g_seen = in;
    g_seen_valid = 1;

    if (in.has_pad)
        m2_logf("last used %d; pad \"%.64s\" %04X:%04X%s layout %d", in.last_used,
                (const char*)(*g_record + REC_PAD_0 + PAD_NAME), in.vendor, in.product,
                in.xinput ? " (XInput)" : "", in.layout);
    else
        m2_logf("last used %d; no pad", in.last_used);
    if (in.menu) m2_logf("  in a menu");
    for (i = 1; i <= 24; i++)
        if (resolve_icon(&in, g_mode, i, &icon)) m2_logf("  control %d: %s", i, icon.name);

    if (!m2_lua_push_ref(L, g_callback)) {
        m2_logf("ERROR: the script's callback is gone: %s", m2_lua_last_error());
        g_callback = 0;
        return;
    }
    status = m2_lua_pcall(L, 0, 0);
    if (status == -1) m2_lua_pop(L, 1);
    if (status != 0) m2_logf("ERROR: the script's callback failed: %s", m2_lua_last_error());
}

static void OnIniKey(void* ud, const char* key, const char* value) {
    static const char* const NAMES[] = { "auto", "keyboard", "playstation", "xbox" };
    int i;
    (void)ud;
    if (lstrcmpiA(key, "icons") != 0) {
        m2_logf("ERROR: better_input_prompts.ini: unknown setting \"%s\"", key);
        return;
    }
    for (i = 0; i < 4; i++) {
        if (lstrcmpiA(value, NAMES[i]) == 0) {
            g_mode = (IconMode)i;
            return;
        }
    }
    m2_logf("ERROR: better_input_prompts.ini: icons = \"%s\" is not auto, keyboard, playstation or xbox", value);
}

/* The game's own code: the exe's first section. */
static const uint8_t* GameCode(size_t* size) {
    uint8_t* base = (uint8_t*)GetModuleHandleA(NULL);
    IMAGE_NT_HEADERS32* nt = (IMAGE_NT_HEADERS32*)(base + ((IMAGE_DOS_HEADER*)base)->e_lfanew);
    IMAGE_SECTION_HEADER* s = IMAGE_FIRST_SECTION(nt);
    *size = s->Misc.VirtualSize;
    return base + s->VirtualAddress;
}

static uint8_t* const* FindRecord(void) {
    size_t size;
    const uint8_t* code = GameCode(&size);
    int hits = 0;
    uint32_t p = find_record_pointer(code, size, &hits);
    m2_logf("input record pointer 0x%08lX, from %d sites", (unsigned long)p, hits);
    return (uint8_t* const*)(uintptr_t)p;
}

static const uint8_t* FindMenuFlag(void) {
    size_t size;
    const uint8_t* code = GameCode(&size);
    uint32_t p = find_menu_flag(code, size);
    if (p) m2_logf("menu flag 0x%08lX", (unsigned long)p);
    else m2_logf("ERROR: this game build's menu flag was not found; menus show the keys of the game's controls");
    return (const uint8_t*)(uintptr_t)p;
}

static int HookText(void) {
    TextCode found;
    size_t size;
    const uint8_t* code = GameCode(&size);
    const char* why = "this game build's text code was not found";
    int ok = find_text_code(code, size, (uint32_t)(uintptr_t)code, &found);
    m2_logf("text: draw 0x%08lX, alloc 0x%08lX, char width 0x%08lX", (unsigned long)found.draw,
            (unsigned long)found.alloc, (unsigned long)found.char_width);
    if (ok && text_install(&found, &why)) return 1;
    m2_logf("ERROR: %s; prompts in text keep the game's icons", why);
    return 0;
}

static DWORD WINAPI Install(LPVOID unused) {
    char ini[MAX_PATH];
    (void)unused;
    m2_module_path(M2_SELF_MODULE, "better_input_prompts.ini", ini, sizeof(ini));
    if (!m2_ini_parse(ini, OnIniKey, NULL)) m2_logf("ERROR: %s could not be read", ini);

    /* Waits for SecuROM to decrypt the game's code, which FindRecord then reads. */
    if (!m2_lua_install()) {
        m2_logf("FATAL: m2_lua_install: %s", m2_lua_last_error());
        return 0;
    }
    g_record = FindRecord();
    if (!g_record) {
        m2_logf("FATAL: this game build's input record was not found; hijacks keep the game's icons");
        return 0;
    }
    g_menu = FindMenuFlag();
    g_text_ready = HookText();
    if (!m2_lua_on_tick(OnTick, NULL) || !m2_lua_add_namespace("InputPrompts", LIB))
        m2_logf("FATAL: %s", m2_lua_last_error());
    return 0;
}

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason != DLL_PROCESS_ATTACH) return TRUE;
    DisableThreadLibraryCalls(inst);
    if (!m2_abi_ok()) return FALSE;
    m2_log_init(inst);
    m2_logf("Better Input Prompts " PLUGIN_VERSION ", m2 %s", m2_version_string());
    /* Off the loader lock: m2_lua_install waits, and attaches detours. */
    CreateThread(NULL, 0, Install, NULL, 0, NULL);
    return TRUE;
}
