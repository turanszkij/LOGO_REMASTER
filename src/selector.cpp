#include "engine.h"

// ============================================================
// LEVEL SELECTOR & STORY VIEWER (LevelselectComponent.cs + DisplayStory.cs)
// ============================================================
namespace {

struct MapNode {
    int tex;
    Rect pos;
    Rect src;
    int currentFrame;

    void init(int t, const Rect& p) {
        tex = t; pos = p; src = Rect(0, 0, p.w, p.h); currentFrame = 0;
    }
    void update() {
        int tw = tex_w(tex), th = tex_h(tex);
        src = Rect(currentFrame * (tw / 2), 0, tw / 2, th);
    }
    void draw(RenderList& rl) const {
        rl.draw_sprite(tex, pos, src, Colors::White());
    }
};

struct SelBox {
    int tex;
    Rect pos;
    Rect src;
    int font;
    Vec2 vel;
    char text[4];
    int currentFrame;

    void init(int t, const Rect& p, const char* txt, int f) {
        tex = t; pos = p; src = Rect(0, 0, 100, 100); font = f;
        vel = Vec2(0, 0); c_strcpy(text, sizeof(text), txt); currentFrame = 0;
    }
    void update() {
        pos.offset((int)vel.x, (int)vel.y);
        int tw = tex_w(tex);
        src = Rect(currentFrame * (tw / 2), 0, 100, 100);
    }
    void draw(RenderList& rl) const {
        rl.draw_sprite(tex, pos, src, Colors::White());
        float mw = font_measure_w(font, text);
        float mh = font_measure_h(font, text);
        Color c = (currentFrame == 0) ? Colors::White() : Colors::Yellow();
        rl.draw_text(font, text,
                     (float)pos.center_x() - mw * 0.5f,
                     (float)pos.center_y() - mh * 0.5f, c);
    }
};

struct SelectorState {
    int mapTex;
    int textbgTex;
    int storybgTex;
    Rect textbgPos;

    char storyText[4096];
    bool storyDrawable;

    PointerObj pointer;
    MapNode node[11];
    SelBox box[6];

    OptionsData opt;
    char text[13][128];
    int fontBig, fontSmall, fontStory;

    bool displayTextbox;
    char currentText[128];

    int displayNodes;
    int selectedNode;

    bool boxesIn;
    bool buttonPressed;
    int moveValue;
    int kepszel, kepmag;
} g_sel;

static void sel_load_story(int storyIdx) {
    g_sel.storyText[0] = 0;
    char path[64];
    StrBuf sb(path, sizeof(path));
    sb.add("LANG/Story/");
    sb.add_int(storyIdx);
    sb.add("/");
    sb.add(g_sel.opt.language);
    sb.add(".txt");
    int len = vfs_read(sb.c_str(), g_fileBuf, sizeof(g_fileBuf) - 1);
    if (len > 0) {
        g_fileBuf[len] = 0;
        int start = 0;
        if (len >= 3 && (uint8_t)g_fileBuf[0] == 0xEF && (uint8_t)g_fileBuf[1] == 0xBB && (uint8_t)g_fileBuf[2] == 0xBF) {
            start = 3;
        }
        int out = 0;
        for (int i = start; i < len && out < (int)sizeof(g_sel.storyText) - 1; i++) {
            if (g_fileBuf[i] == '\r') continue;
            g_sel.storyText[out++] = g_fileBuf[i];
        }
        g_sel.storyText[out] = 0;
    }
}

static void sel_init_nodes() {
    int w = g_sel.kepszel;
    int tStory = tex_load("SELECTOR/node_story");
    int tNode  = tex_load("SELECTOR/node");
    int tLast  = tex_load("SELECTOR/node_last");

    g_sel.node[0].init(tStory, Rect(50   * w / 1280, 630 * w / 1280, 40 * w / 1280, 40 * w / 1280));
    g_sel.node[1].init(tNode,  Rect(150  * w / 1280, 550 * w / 1280, 40 * w / 1280, 40 * w / 1280));
    g_sel.node[2].init(tNode,  Rect(300  * w / 1280, 450 * w / 1280, 40 * w / 1280, 40 * w / 1280));
    g_sel.node[3].init(tStory, Rect(470  * w / 1280, 430 * w / 1280, 40 * w / 1280, 40 * w / 1280));
    g_sel.node[4].init(tNode,  Rect(535  * w / 1280, 395 * w / 1280, 40 * w / 1280, 40 * w / 1280));
    g_sel.node[5].init(tNode,  Rect(650  * w / 1280, 300 * w / 1280, 40 * w / 1280, 40 * w / 1280));
    g_sel.node[6].init(tNode,  Rect(800  * w / 1280, 280 * w / 1280, 40 * w / 1280, 40 * w / 1280));
    g_sel.node[7].init(tNode,  Rect(880  * w / 1280, 170 * w / 1280, 40 * w / 1280, 40 * w / 1280));
    g_sel.node[8].init(tStory, Rect(1080 * w / 1280, 130 * w / 1280, 40 * w / 1280, 40 * w / 1280));
    g_sel.node[9].init(tNode,  Rect(1080 * w / 1280, 40  * w / 1280, 40 * w / 1280, 40 * w / 1280));
    g_sel.node[10].init(tLast, Rect(750  * w / 1280, 620 * w / 1280, 40 * w / 1280, 40 * w / 1280));
}

static void sel_init_boxes() {
    int w = g_sel.kepszel;
    int h = g_sel.kepmag;
    int tBox = tex_load("SELECTOR/box");
    g_sel.box[0].init(tBox, Rect(w,       h / 2 + h / 10,          50, 50), "1", g_sel.fontBig);
    g_sel.box[1].init(tBox, Rect(w + 60,  h / 2 + h / 10,          50, 50), "2", g_sel.fontBig);
    g_sel.box[2].init(tBox, Rect(w + 120, h / 2 + h / 10,          50, 50), "3", g_sel.fontBig);
    g_sel.box[3].init(tBox, Rect(w,       h / 2 + h / 10 + h / 10, 50, 50), "4", g_sel.fontBig);
    g_sel.box[4].init(tBox, Rect(w + 60,  h / 2 + h / 10 + h / 10, 50, 50), "5", g_sel.fontBig);
    g_sel.box[5].init(tBox, Rect(w + 120, h / 2 + h / 10 + h / 10, 50, 50), "6", g_sel.fontBig);
}

static int node_base_level(int nodeIdx) {
    switch (nodeIdx) {
        case 1: return 0;
        case 2: return 6;
        case 4: return 12;
        case 5: return 18;
        case 6: return 24;
        case 7: return 30;
        case 9: return 36;
        default: return -1;
    }
}

} // anonymous namespace

void selector_enter() {
    load_options(g_sel.opt);

    for (int i = 0; i < 13; i++) g_sel.text[i][0] = 0;
    char path[64];
    StrBuf sb(path, sizeof(path));
    sb.add("LANG/Map/");
    sb.add(g_sel.opt.language);
    sb.add(".txt");
    int len = vfs_read(sb.c_str(), g_fileBuf, sizeof(g_fileBuf) - 1);
    if (len > 0) {
        g_fileBuf[len] = 0;
        LineReader lr(g_fileBuf, len);
        int idx = 0;
        while (!lr.eof() && idx < 13) {
            lr.read_line(g_sel.text[idx], 128);
            idx++;
        }
    }

    g_sel.kepszel = g_viewW;
    g_sel.kepmag  = g_viewH;

    g_sel.mapTex     = tex_load("SELECTOR/map");
    g_sel.textbgTex  = tex_load("SELECTOR/textbg");
    g_sel.storybgTex = tex_load("SELECTOR/storybg");
    g_sel.fontBig    = font_load("SELECTOR/BigFont");
    g_sel.fontSmall  = font_load("SELECTOR/SmallFont");
    g_sel.fontStory  = font_load("SELECTOR/story");

    g_sel.pointer.init(g_sel.opt.pointerStyle);
    g_sel.textbgPos = Rect(0, 0, 150, 30);

    sel_init_nodes();
    sel_init_boxes();

    int bgmIdx = g_rng.next(1, 3); // 1 or 2
    StrBuf bp(path, sizeof(path));
    bp.add("SELECTOR/bgm");
    bp.add_int(bgmIdx);
    bgm_play(bp.c_str(), g_sel.opt.masterVolume);

    // Load displaynodes from Savedata.txt
    g_sel.displayNodes = 2;
    if (vfs_exists("DATA/Savedata.txt")) {
        int slen = vfs_read("DATA/Savedata.txt", g_fileBuf, sizeof(g_fileBuf) - 1);
        if (slen > 0) {
            g_fileBuf[slen] = 0;
            LineReader lr(g_fileBuf, slen);
            char line[64];
            if (lr.read_line(line, sizeof(line))) {
                g_sel.displayNodes = parse_int(line, 2);
                if (g_sel.displayNodes < 1) g_sel.displayNodes = 1;
                if (g_sel.displayNodes > 11) g_sel.displayNodes = 11;
            }
        }
    }

    g_sel.storyDrawable = false;
    g_sel.displayTextbox = false;
    g_sel.currentText[0] = 0;
    g_sel.selectedNode = 0;
    g_sel.boxesIn = false;
    g_sel.buttonPressed = true; // Guard click carried over from MainMenu
    g_sel.moveValue = 0;

    js_set_cursor_visible(0);
}

void selector_update(GameState& nextState, int& toLevel) {
    nextState = STATE_SELECTOR;
    toLevel = 100;

    int w = g_sel.kepszel;
    int h = g_sel.kepmag;

    // Mouse / Gamepad pointer
    g_input.mouseX += (int)(g_input.pad[0].rstickX * 10.0f);
    g_input.mouseY -= (int)(g_input.pad[0].rstickY * 10.0f);
    if (g_input.mouseX < 0) g_input.mouseX = 0;
    if (g_input.mouseY < 0) g_input.mouseY = 0;
    if (g_input.mouseX > w) g_input.mouseX = w;
    if (g_input.mouseY > h) g_input.mouseY = h;

    g_sel.pointer.pos.x = g_input.mouseX;
    g_sel.pointer.pos.y = g_input.mouseY;

    bool leftOrA = (g_input.mouseLeft != 0 || g_input.pad[0].btnA != 0);
    if (leftOrA) {
        g_sel.pointer.currentFrame = 1;
    } else {
        g_sel.pointer.currentFrame = 0;
        g_sel.buttonPressed = false;
    }
    g_sel.pointer.update_geom();

    // Escape -> MainMenu
    if ((g_input.key_down(KEY_ESCAPE) || g_input.pad[0].btnBack) && !g_escapePressed) {
        nextState = STATE_MAINMENU;
        g_escapePressed = true;
        return;
    }

    if (!g_sel.boxesIn && !g_sel.storyDrawable) {
        g_sel.displayTextbox = false;
        g_sel.currentText[0] = 0;
        for (int i = 0; i < g_sel.displayNodes && i < 11; i++) {
            if (g_sel.node[i].pos.intersects(g_sel.pointer.hitbox)) {
                g_sel.node[i].currentFrame = 1;
                if (leftOrA && !g_sel.buttonPressed) {
                    g_sel.buttonPressed = true;
                    if (i == 0) {
                        sel_load_story(1);
                        g_sel.storyDrawable = true;
                    } else if (i == 3) {
                        sel_load_story(2);
                        g_sel.storyDrawable = true;
                    } else if (i == 8) {
                        sel_load_story(3);
                        g_sel.storyDrawable = true;
                    } else if (i == 10) {
                        if (vfs_exists("GAME/LEVELS/level42.txt")) {
                            toLevel = 42;
                            nextState = STATE_GAME;
                        }
                    } else {
                        int baseLvl = node_base_level(i);
                        if (baseLvl >= 0) {
                            if (g_sel.displayNodes == i + 1) {
                                toLevel = baseLvl;
                                nextState = STATE_GAME;
                            } else {
                                g_sel.selectedNode = i;
                                g_sel.boxesIn = true;
                                g_sel.moveValue = -20;
                            }
                        }
                    }
                } else if ((g_input.mouseRight != 0) && i == 10) {
                    nextState = STATE_EDITOR;
                }
                g_sel.displayTextbox = true;
                c_strcpy(g_sel.currentText, sizeof(g_sel.currentText), g_sel.text[i + 1]);
            } else {
                g_sel.node[i].currentFrame = 0;
            }
            g_sel.node[i].update();
        }
    } else if (g_sel.boxesIn && !g_sel.storyDrawable) {
        g_sel.displayTextbox = false;
        bool intersectBox = false;
        for (int b = 0; b < 6; b++) {
            g_sel.box[b].currentFrame = 0;
            if (g_sel.pointer.hitbox.intersects(g_sel.box[b].pos)) {
                intersectBox = true;
                g_sel.box[b].currentFrame = 1;
                if (leftOrA && !g_sel.buttonPressed) {
                    int baseLvl = node_base_level(g_sel.selectedNode);
                    if (baseLvl >= 0) {
                        toLevel = baseLvl + b;
                        nextState = STATE_GAME;
                    }
                }
            }
        }
        if (!intersectBox && leftOrA && !g_sel.buttonPressed) {
            g_sel.moveValue = 0;
            sel_init_boxes();
            g_sel.boxesIn = false;
            g_sel.buttonPressed = true;
        }
    } else if (!g_sel.boxesIn && g_sel.storyDrawable) {
        if (g_input.key_down(KEY_SPACE) || g_input.key_down(KEY_ENTER)) {
            g_sel.storyDrawable = false;
            if (g_sel.displayNodes == 1 || g_sel.displayNodes == 4 || g_sel.displayNodes == 9) {
                g_sel.displayNodes++;
            }
        }
    }

    for (int b = 0; b < 6; b++) g_sel.box[b].vel.x = (float)g_sel.moveValue;

    if (g_sel.box[0].pos.x < w / 2 + w / 4) {
        for (int b = 0; b < 6; b++) g_sel.box[b].vel.x = 0;
        g_sel.moveValue = 0;
    }
    for (int b = 0; b < 6; b++) g_sel.box[b].update();

    g_sel.textbgPos.x = g_sel.pointer.pos.right();
    g_sel.textbgPos.y = g_sel.pointer.pos.bottom();
    g_sel.textbgPos.w = (int)font_measure_w(g_sel.fontSmall, g_sel.currentText);
}

void selector_draw() {
    g_render.reset_transform();
    int w = g_sel.kepszel;
    int h = g_sel.kepmag;

    g_render.draw_sprite(g_sel.mapTex, Rect(0, 0, w, h), Colors::White());

    float titleW = font_measure_w(g_sel.fontBig, g_sel.text[0]);
    g_render.draw_text(g_sel.fontBig, g_sel.text[0], (float)w - titleW - 120.0f, (float)(h - 100), Colors::Black());

    if (g_sel.storyDrawable) {
        g_render.draw_sprite(g_sel.storybgTex, Rect(0, 0, w, h), Colors::White());
        g_render.draw_text(g_sel.fontStory, g_sel.storyText, 60.0f, 60.0f, Colors::White());
    } else {
        for (int i = 0; i < g_sel.displayNodes && i < 11; i++) {
            g_sel.node[i].draw(g_render);
        }
        for (int b = 0; b < 6; b++) {
            g_sel.box[b].draw(g_render);
        }
        if (g_sel.displayTextbox) {
            g_render.draw_sprite(g_sel.textbgTex, g_sel.textbgPos, Colors::White());
            float cw = font_measure_w(g_sel.fontSmall, g_sel.currentText);
            g_render.draw_text(g_sel.fontSmall, g_sel.currentText,
                               (float)g_sel.textbgPos.center_x() - cw * 0.5f,
                               (float)(g_sel.textbgPos.top() + 5),
                               Colors::White());
        }
        g_sel.pointer.draw(g_render);
        g_render.draw_text(g_sel.fontSmall, g_sel.text[12], 10.0f, 10.0f, Colors::White());
    }
}
