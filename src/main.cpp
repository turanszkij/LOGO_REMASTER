#include "engine.h"

// ============================================================
// Freestanding libc primitives required by Clang wasm32
// ============================================================
extern "C" {
void* memset(void* dst, int val, size_t n) {
    uint8_t* p = (uint8_t*)dst;
    uint8_t v = (uint8_t)val;
    for (size_t i = 0; i < n; i++) p[i] = v;
    return dst;
}
void* memcpy(void* dst, const void* src, size_t n) {
    uint8_t* d = (uint8_t*)dst;
    const uint8_t* s = (const uint8_t*)src;
    for (size_t i = 0; i < n; i++) d[i] = s[i];
    return dst;
}
void* memmove(void* dst, const void* src, size_t n) {
    uint8_t* d = (uint8_t*)dst;
    const uint8_t* s = (const uint8_t*)src;
    if (d < s) {
        for (size_t i = 0; i < n; i++) d[i] = s[i];
    } else if (d > s) {
        for (size_t i = n; i > 0; i--) d[i - 1] = s[i - 1];
    }
    return dst;
}
}

// ============================================================
// Global Engine State
// ============================================================
InputState g_input;
RenderList g_render;
Rng        g_rng;
GameState  g_state = STATE_MAINMENU;
int        g_viewW = 1280;
int        g_viewH = 720;
int        g_fps = 60;
uint32_t   g_totalMs = 0;
bool       g_escapePressed = false;
char       g_fileBuf[65536];

static bool g_stateInitialized = false;
static bool g_pendingLoadGame = false;
static int  g_pendingToLevel = 100;
static float g_accumSec = 0.0f;
static int   g_fpsFrameCounter = 0;
static float g_fpsTimerSec = 0.0f;

// ============================================================
// Options I/O (DATA/SavedOption.ini)
// ============================================================
void load_options(OptionsData& opt) {
    opt.fullscreenMode = 0;
    opt.resMode = 0;
    opt.pointerStyle = 1;
    opt.masterVolume = 0.6f;
    c_strcpy(opt.language, sizeof(opt.language), "langen");

    int len = vfs_read("DATA/SavedOption.ini", g_fileBuf, sizeof(g_fileBuf) - 1);
    if (len > 0) {
        g_fileBuf[len] = 0;
        LineReader lr(g_fileBuf, len);
        char line[64];
        if (lr.read_line(line, 64)) opt.fullscreenMode = parse_int(line, 0);
        if (lr.read_line(line, 64)) opt.resMode        = parse_int(line, 0);
        if (lr.read_line(line, 64)) opt.pointerStyle   = parse_int(line, 1);
        if (lr.read_line(line, 64)) opt.masterVolume   = parse_float(line, 0.6f);
        if (lr.read_line(line, 64) && line[0]) c_strcpy(opt.language, sizeof(opt.language), line);
    }
    if (opt.pointerStyle < 0 || opt.pointerStyle > 1) opt.pointerStyle = 0;
    if (opt.masterVolume < 0.0f) opt.masterVolume = 0.0f;
    if (opt.masterVolume > 1.0f) opt.masterVolume = 1.0f;
}

void save_options(const OptionsData& opt) {
    char buf[128];
    StrBuf sb(buf, sizeof(buf));
    sb.add_int_line(opt.fullscreenMode);
    sb.add_int_line(opt.resMode);
    sb.add_int_line(opt.pointerStyle);
    sb.add_float(opt.masterVolume, 2); sb.add_char('\n');
    sb.add_line(opt.language);
    vfs_write("DATA/SavedOption.ini", sb.c_str(), sb.len);
}

void apply_options_display(const OptionsData& opt) {
    switch (opt.resMode) {
        case 1: g_viewW = 1366; g_viewH = 768; break;
        case 2: g_viewW = 1920; g_viewH = 1080; break;
        default: g_viewW = 1280; g_viewH = 720; break;
    }
    js_set_display(g_viewW, g_viewH, opt.fullscreenMode);
}

static void switch_state(GameState next) {
    if (next == g_state && g_stateInitialized) return;
    GameState prev = g_state;
    g_state = next;
    g_stateInitialized = true;

    switch (next) {
        case STATE_MAINMENU:
            menu_enter();
            break;
        case STATE_SELECTOR:
            selector_enter();
            break;
        case STATE_GAME:
            if (prev != STATE_PAUSEMENU) {
                gameplay_enter();
            } else {
                js_set_cursor_visible(0);
            }
            break;
        case STATE_PAUSEMENU:
            pause_init();
            js_set_cursor_visible(0);
            break;
        case STATE_EDITOR:
            editor_enter();
            break;
    }
}

static void step_60hz() {
    g_totalMs += 16;

    if (!g_input.key_down(KEY_ESCAPE) && !g_input.pad[0].btnY) {
        g_escapePressed = false;
    }

    if (!g_stateInitialized) {
        switch_state(STATE_MAINMENU);
    }

    switch (g_state) {
        case STATE_MAINMENU: {
            if (!g_input.windowActive) break;
            GameState next = STATE_MAINMENU;
            bool loadActive = false;
            menu_update(next, loadActive);

            if (loadActive) {
                int len = vfs_read("DATA/Savedata.txt", g_fileBuf, sizeof(g_fileBuf) - 1);
                char setUnlocked[32], setCurrent[32];
                setUnlocked[0] = 0; setCurrent[0] = 0;
                if (len > 0) {
                    g_fileBuf[len] = 0;
                    LineReader lr(g_fileBuf, len);
                    char dummy[32];
                    lr.read_line(dummy, 32);
                    lr.read_line(setUnlocked, 32);
                    lr.read_line(setCurrent, 32);
                }
                if (str_eq(setCurrent, setUnlocked)) {
                    next = STATE_SELECTOR;
                } else {
                    next = STATE_GAME;
                    g_pendingLoadGame = true;
                }
            }
            if (next != STATE_MAINMENU) {
                switch_state(next);
            }
            break;
        }
        case STATE_PAUSEMENU: {
            if (!g_input.windowActive) break;
            GameState next = STATE_PAUSEMENU;
            bool saveToMap = false;
            pause_update(next, saveToMap);
            if (saveToMap) {
                gameplay_save_from_pause();
            }
            if (next != STATE_PAUSEMENU) {
                switch_state(next);
            }
            break;
        }
        case STATE_GAME: {
            if (g_pendingLoadGame) {
                gameplay_load_game();
                g_pendingLoadGame = false;
            }
            if (g_pendingToLevel != 100) {
                gameplay_load_stats_only(g_pendingToLevel);
                g_pendingToLevel = 100;
            }

            if ((g_input.key_down(KEY_ESCAPE) || g_input.pad[0].btnY || !g_input.windowActive) &&
                gameplay_is_player_alive()) {
                if (!g_escapePressed || !g_input.windowActive) {
                    g_escapePressed = true;
                    switch_state(STATE_PAUSEMENU);
                    break;
                }
            }

            gameplay_update();

            if (gameplay_completed_set()) {
                switch_state(STATE_SELECTOR);
            }
            break;
        }
        case STATE_EDITOR: {
            if (!g_input.windowActive) break;
            GameState next = STATE_EDITOR;
            editor_update(next);
            if (next != STATE_EDITOR) {
                switch_state(next);
            }
            break;
        }
        case STATE_SELECTOR: {
            if (!g_input.windowActive) break;
            GameState next = STATE_SELECTOR;
            int toLevel = 100;
            selector_update(next, toLevel);
            if (next == STATE_GAME && toLevel != 100) {
                g_pendingToLevel = toLevel;
            }
            if (next != STATE_SELECTOR) {
                switch_state(next);
            }
            break;
        }
    }
}

// ============================================================
// WASM Exports (called by main.js)
// ============================================================
extern "C" {

__attribute__((export_name("wasm_init")))
void wasm_init(uint32_t seed) {
    memset(&g_input, 0, sizeof(g_input));
    g_input.windowActive = 1;
    g_rng.seed(seed);
    g_stateInitialized = false;
    g_pendingLoadGame = false;
    g_pendingToLevel = 100;
    g_accumSec = 0.0f;
    g_fps = 60;
    g_totalMs = 0;

    OptionsData opt;
    load_options(opt);
    apply_options_display(opt);
    switch_state(STATE_MAINMENU);
}

__attribute__((export_name("wasm_tick")))
void wasm_tick(float dtSec) {
    if (dtSec < 0.0f) dtSec = 0.0f;
    if (dtSec > 0.1f) dtSec = 0.1f;

    g_fpsTimerSec += dtSec;
    g_fpsFrameCounter++;
    if (g_fpsTimerSec >= 1.0f) {
        g_fps = g_fpsFrameCounter;
        g_fpsFrameCounter = 0;
        g_fpsTimerSec -= 1.0f;
    }

    const float fixedDt = 1.0f / 60.0f;
    g_accumSec += dtSec;
    int steps = 0;
    while (g_accumSec >= fixedDt && steps < 4) {
        step_60hz();
        g_accumSec -= fixedDt;
        steps++;
    }
}

__attribute__((export_name("wasm_render")))
void wasm_render() {
    g_render.reset();
    switch (g_state) {
        case STATE_MAINMENU:
            menu_draw();
            break;
        case STATE_PAUSEMENU:
            gameplay_draw();
            pause_draw();
            break;
        case STATE_GAME:
            gameplay_draw();
            break;
        case STATE_EDITOR:
            editor_draw();
            break;
        case STATE_SELECTOR:
            selector_draw();
            break;
    }
}

__attribute__((export_name("wasm_get_input_ptr")))
InputState* wasm_get_input_ptr() { return &g_input; }

__attribute__((export_name("wasm_get_cmd_ptr")))
DrawCmd* wasm_get_cmd_ptr() { return g_render.cmds; }

__attribute__((export_name("wasm_get_cmd_count")))
int wasm_get_cmd_count() { return g_render.cmdCount; }

__attribute__((export_name("wasm_get_text_pool_ptr")))
char* wasm_get_text_pool_ptr() { return g_render.textPool; }

__attribute__((export_name("wasm_get_viewport_w")))
int wasm_get_viewport_w() { return g_viewW; }

__attribute__((export_name("wasm_get_viewport_h")))
int wasm_get_viewport_h() { return g_viewH; }

} // extern "C"
