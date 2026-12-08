#pragma once
#include "libc_mini.h"

// ============================================================
// WASM Host Imports (JS <-> WebGPU / WebAudio / VFS)
// ============================================================
extern "C" {
__attribute__((import_module("env"), import_name("js_tex_load")))
int js_tex_load(const char* path, int len);

__attribute__((import_module("env"), import_name("js_tex_width")))
int js_tex_width(int texId);

__attribute__((import_module("env"), import_name("js_tex_height")))
int js_tex_height(int texId);

__attribute__((import_module("env"), import_name("js_font_load")))
int js_font_load(const char* path, int len);

__attribute__((import_module("env"), import_name("js_font_measure_w")))
float js_font_measure_w(int fontId, const char* text, int len);

__attribute__((import_module("env"), import_name("js_font_measure_h")))
float js_font_measure_h(int fontId, const char* text, int len);

__attribute__((import_module("env"), import_name("js_sfx_load")))
int js_sfx_load(const char* path, int len);

__attribute__((import_module("env"), import_name("js_sfx_play")))
void js_sfx_play(int sfxId, float volume);

__attribute__((import_module("env"), import_name("js_bgm_play")))
void js_bgm_play(const char* path, int len, float volume);

__attribute__((import_module("env"), import_name("js_bgm_volume")))
void js_bgm_volume(float volume);

__attribute__((import_module("env"), import_name("js_vfs_exists")))
int js_vfs_exists(const char* path, int len);

__attribute__((import_module("env"), import_name("js_vfs_read")))
int js_vfs_read(const char* path, int len, char* dst, int maxLen);

__attribute__((import_module("env"), import_name("js_vfs_write")))
void js_vfs_write(const char* path, int len, const char* src, int srcLen);

__attribute__((import_module("env"), import_name("js_set_display")))
void js_set_display(int width, int height, int fullscreen);

__attribute__((import_module("env"), import_name("js_set_cursor_visible")))
void js_set_cursor_visible(int visible);

__attribute__((import_module("env"), import_name("js_request_exit")))
void js_request_exit();

__attribute__((import_module("env"), import_name("js_log")))
void js_log(const char* msg, int len);
}

// Convenience C++ wrappers
inline int tex_load(const char* path) { return js_tex_load(path, c_strlen(path)); }
inline int tex_w(int id) { return id >= 0 ? js_tex_width(id) : 0; }
inline int tex_h(int id) { return id >= 0 ? js_tex_height(id) : 0; }
inline int font_load(const char* path) { return js_font_load(path, c_strlen(path)); }
inline float font_measure_w(int id, const char* s) { return id >= 0 && s ? js_font_measure_w(id, s, c_strlen(s)) : 0.0f; }
inline float font_measure_h(int id, const char* s) { return id >= 0 && s ? js_font_measure_h(id, s, c_strlen(s)) : 0.0f; }
inline int sfx_load(const char* path) { return js_sfx_load(path, c_strlen(path)); }
inline void sfx_play(int id, float vol = 1.0f) { if (id >= 0) js_sfx_play(id, vol); }
inline void bgm_play(const char* path, float vol) { js_bgm_play(path, c_strlen(path), vol); }
inline void bgm_volume(float vol) { js_bgm_volume(vol); }
inline bool vfs_exists(const char* path) { return js_vfs_exists(path, c_strlen(path)) != 0; }
inline int vfs_read(const char* path, char* dst, int maxLen) { return js_vfs_read(path, c_strlen(path), dst, maxLen); }
inline void vfs_write(const char* path, const char* src, int len) { js_vfs_write(path, c_strlen(path), src, len); }
inline void log_msg(const char* msg) { js_log(msg, c_strlen(msg)); }

// ============================================================
// Math & Color Structs (matching XNA exactly)
// ============================================================
struct Rect {
    int x, y, w, h;
    Rect() = default;
    Rect(int X, int Y, int W, int H) : x(X), y(Y), w(W), h(H) {}
    int left() const { return x; }
    int right() const { return x + w; }
    int top() const { return y; }
    int bottom() const { return y + h; }
    int center_x() const { return x + w / 2; }
    int center_y() const { return y + h / 2; }
    void offset(int dx, int dy) { x += dx; y += dy; }
    bool intersects(const Rect& o) const {
        return o.x < x + w && x < o.x + o.w && o.y < y + h && y < o.y + o.h;
    }
};

struct Vec2 {
    float x, y;
    Vec2() = default;
    Vec2(float X, float Y) : x(X), y(Y) {}
};

struct Color {
    uint8_t r, g, b, a;
    Color() = default;
    Color(uint8_t R, uint8_t G, uint8_t B, uint8_t A = 255) : r(R), g(G), b(B), a(A) {}
    uint32_t pack() const {
        return (uint32_t)r | ((uint32_t)g << 8) | ((uint32_t)b << 16) | ((uint32_t)a << 24);
    }
    bool operator==(const Color& o) const { return r == o.r && g == o.g && b == o.b && a == o.a; }
    bool operator!=(const Color& o) const { return !(*this == o); }
};

namespace Colors {
    inline Color White()       { return Color(255, 255, 255, 255); }
    inline Color Black()       { return Color(0,   0,   0,   255); }
    inline Color Red()         { return Color(255, 0,   0,   255); }
    inline Color Yellow()      { return Color(255, 255, 0,   255); }
    inline Color Orange()      { return Color(255, 165, 0,   255); }
    inline Color GreenYellow() { return Color(173, 255, 47,  255); }
    inline Color Aquamarine()  { return Color(127, 255, 212, 255); }
    inline Color LightYellow() { return Color(255, 255, 224, 255); }
    inline Color LightBlue()   { return Color(173, 216, 230, 255); }
    inline Color Aqua()        { return Color(0,   255, 255, 255); }
    inline Color Blue()        { return Color(0,   0,   255, 255); }
    inline Color BlueViolet()  { return Color(138, 43,  226, 255); }
    inline Color MediumBlue()  { return Color(0,   0,   205, 255); }
    inline Color Purple()      { return Color(128, 0,   128, 255); }
    inline Color YellowGreen() { return Color(154, 205, 50,  255); }
    inline Color Azure()       { return Color(240, 255, 255, 255); }
}

// ============================================================
// Key Codes (must match JS keymap table in main.js)
// ============================================================
enum KeyCode {
    KEY_NONE = 0,
    KEY_A = 1, KEY_D = 2, KEY_E = 3, KEY_H = 4, KEY_I = 5, KEY_K = 6,
    KEY_L = 7, KEY_N = 8, KEY_O = 9, KEY_S = 10, KEY_W = 11,
    KEY_SPACE = 12, KEY_ENTER = 13, KEY_ESCAPE = 14, KEY_TAB = 15, KEY_BACK = 16,
    KEY_LSHIFT = 17, KEY_RSHIFT = 18, KEY_RCTRL = 19,
    KEY_LEFT = 20, KEY_RIGHT = 21, KEY_UP = 22, KEY_DOWN = 23,
    KEY_NUMPAD0 = 24, KEY_D8 = 25,
    KEY_F1 = 26, KEY_F2 = 27, KEY_F3 = 28, KEY_F4 = 29, KEY_F5 = 30, KEY_F6 = 31, KEY_F7 = 32,
    KEY_COUNT = 64
};

struct GamepadInput {
    uint8_t dpadLeft, dpadRight, dpadUp, dpadDown;
    uint8_t btnA, btnB, btnX, btnY, btnStart, btnBack;
    float rstickX, rstickY;
};

struct InputState {
    uint8_t keys[KEY_COUNT];
    int32_t mouseX;
    int32_t mouseY;
    uint8_t mouseLeft;
    uint8_t mouseRight;
    uint8_t mouseMiddle;
    uint8_t windowActive;
    GamepadInput pad[2];

    bool key_down(int k) const { return (k >= 0 && k < KEY_COUNT) ? (keys[k] != 0) : false; }
    bool key_up(int k) const { return !key_down(k); }
};

// ============================================================
// Draw Command Buffer (read directly by WebGPU host)
// ============================================================
enum DrawCmdType : uint32_t {
    CMD_TRANSFORM = 0,
    CMD_SPRITE    = 1,
    CMD_TEXT      = 2
};

struct DrawCmd {
    uint32_t type;
    int32_t  id;      // texId or fontId
    float    f0;      // dx / x / scaleX
    float    f1;      // dy / y / scaleY
    float    f2;      // dw / tx
    float    f3;      // dh / ty
    int32_t  i0;      // sx / textOff
    int32_t  i1;      // sy / textLen
    int32_t  i2;      // sw
    int32_t  i3;      // sh
    uint32_t rgba;    // packed RGBA
    uint32_t pad;
};

static const int MAX_DRAW_CMDS = 32768;
static const int MAX_TEXT_POOL = 65536;

struct RenderList {
    DrawCmd cmds[MAX_DRAW_CMDS];
    int     cmdCount;
    char    textPool[MAX_TEXT_POOL];
    int     textPoolLen;

    void reset() {
        cmdCount = 0;
        textPoolLen = 0;
    }

    void set_transform(float scaleX, float scaleY, float tx, float ty) {
        if (cmdCount >= MAX_DRAW_CMDS) return;
        DrawCmd& c = cmds[cmdCount++];
        c.type = CMD_TRANSFORM;
        c.id = 0;
        c.f0 = scaleX; c.f1 = scaleY; c.f2 = tx; c.f3 = ty;
        c.i0 = c.i1 = c.i2 = c.i3 = 0;
        c.rgba = 0; c.pad = 0;
    }

    void reset_transform() {
        set_transform(1.0f, 1.0f, 0.0f, 0.0f);
    }

    void draw_sprite(int texId, const Rect& dst, const Color& col) {
        if (texId < 0 || cmdCount >= MAX_DRAW_CMDS) return;
        DrawCmd& c = cmds[cmdCount++];
        c.type = CMD_SPRITE;
        c.id = texId;
        c.f0 = (float)dst.x; c.f1 = (float)dst.y;
        c.f2 = (float)dst.w; c.f3 = (float)dst.h;
        c.i0 = 0; c.i1 = 0; c.i2 = 0; c.i3 = 0; // sw==0 means full texture
        c.rgba = col.pack();
        c.pad = 0;
    }

    void draw_sprite(int texId, const Rect& dst, const Rect& src, const Color& col) {
        if (texId < 0 || cmdCount >= MAX_DRAW_CMDS) return;
        DrawCmd& c = cmds[cmdCount++];
        c.type = CMD_SPRITE;
        c.id = texId;
        c.f0 = (float)dst.x; c.f1 = (float)dst.y;
        c.f2 = (float)dst.w; c.f3 = (float)dst.h;
        c.i0 = src.x; c.i1 = src.y; c.i2 = src.w; c.i3 = src.h;
        c.rgba = col.pack();
        c.pad = 0;
    }

    void draw_text(int fontId, const char* text, float x, float y, const Color& col) {
        if (fontId < 0 || !text || !text[0] || cmdCount >= MAX_DRAW_CMDS) return;
        int len = c_strlen(text);
        if (textPoolLen + len > MAX_TEXT_POOL) return;
        int off = textPoolLen;
        memcpy(textPool + off, text, (size_t)len);
        textPoolLen += len;
        DrawCmd& c = cmds[cmdCount++];
        c.type = CMD_TEXT;
        c.id = fontId;
        c.f0 = x; c.f1 = y; c.f2 = 0; c.f3 = 0;
        c.i0 = off; c.i1 = len; c.i2 = 0; c.i3 = 0;
        c.rgba = col.pack();
        c.pad = 0;
    }
};

// ============================================================
// Shared Game State & Engine Globals
// ============================================================
enum GameState {
    STATE_MAINMENU  = 0,
    STATE_PAUSEMENU = 1,
    STATE_GAME      = 2,
    STATE_EDITOR    = 3,
    STATE_SELECTOR  = 4
};

struct OptionsData {
    int fullscreenMode;
    int resMode;
    int pointerStyle;
    float masterVolume;
    char language[16]; // "langen" or "langhu"
};

struct Camera2D {
    int viewW, viewH;
    float zoom;
    Vec2 center;
    Vec2 center2;

    void init(int w, int h) {
        viewW = w;
        viewH = h;
        zoom = 1.0f;
        center = Vec2(0, 0);
        center2 = Vec2(0, 0);
    }

    void set_zoom(float z) {
        zoom = z < 0.1f ? 0.1f : z;
    }

    void update(const Rect& targetPos) {
        center.x = ((float)targetPos.center_x() - (float)viewW / 2.0f) * zoom;
        center.y = ((float)targetPos.center_y() - (float)viewH / 1.6f) * zoom;
        center2.x = (float)(targetPos.center_x() - viewW / 2);
        center2.y = (float)(targetPos.center_y() - viewH / 2);
    }

    void apply_main(RenderList& rl) const {
        rl.set_transform(zoom, zoom, -center.x, -center.y);
    }

    void apply_editor(RenderList& rl) const {
        rl.set_transform(1.0f, 1.0f, -center2.x, -center2.y);
    }

    void apply_bg(RenderList& rl, const Rect& bgRect, float parallax) const {
        float px = -(float)(bgRect.center_x() - viewW / 2) * parallax;
        float py = -(float)(bgRect.center_y() - viewH / 2) * parallax;
        rl.set_transform(1.0f, 1.0f, px, py);
    }
};

struct PointerObj {
    int tex;
    Rect pos;
    Rect src;
    Rect hitbox;
    int currentFrame;

    void init(int pointerStyle) {
        char path[64];
        StrBuf sb(path, sizeof(path));
        sb.add("MENU/MousePointer/arrow");
        sb.add_int(pointerStyle + 1);
        tex = tex_load(sb.c_str());
        pos = Rect(0, 0, 32, 32);
        src = Rect(0, 0, 32, 32);
        currentFrame = 0;
        update_geom();
    }

    void update_geom() {
        int tw = tex_w(tex);
        int th = tex_h(tex);
        src = Rect(currentFrame * (tw / 2), 0, tw / 2, th);
        hitbox = Rect(pos.center_x() - pos.w / 4, pos.center_y() - pos.h / 4, 1, 1);
    }

    void draw(RenderList& rl) const {
        rl.draw_sprite(tex, pos, src, Colors::White());
    }
};

// Shared engine globals (defined in main.cpp)
extern InputState  g_input;
extern RenderList  g_render;
extern Rng         g_rng;
extern GameState   g_state;
extern int         g_viewW;
extern int         g_viewH;
extern int         g_fps;
extern uint32_t    g_totalMs;
extern bool        g_escapePressed;
extern char        g_fileBuf[65536];

// Options helper
void load_options(OptionsData& opt);
void save_options(const OptionsData& opt);
void apply_options_display(const OptionsData& opt);

// Module entrypoints
void menu_enter();
void menu_update(GameState& nextState, bool& loadActive);
void menu_draw();

void pause_init();
void pause_update(GameState& nextState, bool& requestSaveToMap);
void pause_draw();

void selector_enter();
void selector_update(GameState& nextState, int& toLevel);
void selector_draw();

void gameplay_enter();
void gameplay_load_game();
void gameplay_load_stats_only(int newLevel);
void gameplay_save_from_pause();
bool gameplay_is_player_alive();
bool gameplay_completed_set();
void gameplay_update();
void gameplay_draw();

void editor_enter();
void editor_update(GameState& nextState);
void editor_draw();
