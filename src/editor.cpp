#include "engine.h"

// ============================================================
// LEVEL EDITOR (faithful port of GAME/COMPONENTS/Editor.cs)
// ============================================================
namespace {

enum ControlState {
    CS_IDLE = 0,
    CS_XP, CS_BLUEKEY, CS_REDKEY, CS_HP, CS_MAGIC,
    CS_FLY, CS_EAGLE, CS_GOMI, CS_SNAKE, CS_TREANT, CS_STICK, CS_GHOST, CS_TOWER,
    CS_PLATFORM, CS_PFILLER, CS_BLOCK, CS_DEATHZONE, CS_BLUEGATE, CS_BLUESMALL,
    CS_REDGATE, CS_REDSMALL, CS_KEYRESET, CS_SPRING, CS_TRAP, CS_SAVE, CS_FINISH,
    CS_TOMAP, CS_BEGIN, CS_HOUSE0, CS_ROCK0, CS_ROCK1, CS_TREE0, CS_TREE1
};

struct EdTile {
    bool active;
    int tex;
    Rect pos, src;
    char id;
    int currentFrame;
    int anima;

    void set(int t, const Rect& p, char c, bool animated = false) {
        active = true; tex = t; pos = p; id = c;
        src = animated ? Rect(0, 0, 100, 100) : Rect();
        currentFrame = 0; anima = 0;
    }

    void update() {
        if (!active || src.w == 0) return;
        anima++;
        if (anima > 9) currentFrame = 1;
        if (anima > 18) { anima = 0; currentFrame = 0; }
        int tw = tex_w(tex), th = tex_h(tex);
        if (id == 'f' || id == 'g' || id == 's' || id == 'e' || id == 'a' || id == 'h' || id == 'i') {
            src = Rect(currentFrame * (tw / 2), 0, tw / 2, th / 2);
        } else {
            src = Rect(currentFrame * (tw / 2), 0, tw / 2, th);
        }
    }

    void draw(RenderList& rl) const {
        if (!active || tex < 0) return;
        if (src.w == 0) rl.draw_sprite(tex, pos, Colors::White());
        else            rl.draw_sprite(tex, pos, src, Colors::White());
    }
};

struct EdEnemyPicker {
    int tex;
    Rect pos, src;
    int currentFrameX;
    int divH, divV;
    char def;
    int timing1, timing2;

    void set(int t, const Rect& p, int dh, int dv, char d, int t2) {
        tex = t; pos = p; src = Rect(); currentFrameX = 0;
        divH = dh; divV = dv; def = d; timing1 = 0; timing2 = t2;
    }

    void update() {
        timing1++;
        if (timing1 >= timing2) {
            timing1 = 0;
            currentFrameX = (currentFrameX == 0) ? 1 : 0;
        }
        int tw = tex_w(tex), th = tex_h(tex);
        src = Rect(currentFrameX * (tw / divH), 0, tw / divH, th / divV);
    }

    void draw(RenderList& rl) const {
        rl.draw_sprite(tex, pos, src, Colors::White());
    }
};

struct EdBgLayer {
    int tex;
    Rect rect;
    Vec2 vel;
    void init(int t, const Rect& r) { tex = t; rect = r; vel = Vec2(0, 0); }
    void update() { rect.x += (int)vel.x; rect.y += (int)vel.y; }
    void draw(RenderList& rl) const { rl.draw_sprite(tex, rect, Colors::White()); }
};

struct EditorState {
    Camera2D camera;
    int hudFont;
    int centerTex;
    Rect centerPos;
    Vec2 centerVel;

    PointerObj pointer;
    int kepszel, kepmag;

    EdBgLayer layer[4][5];
    EdTile tile[50][300];
    int sCols;
    int dbe, dbk;
    int saving;

    EdTile tilePicker[15];
    EdTile extraPicker[10];
    EdEnemyPicker enemyPicker[8];

    char set[16];
    char levelname[32];
    char language[16];
    char text[7][128];

    char pathPlatform[64], pathPlatformFill[64], pathBlock[64];
    char pathBg0[64], pathBg1[64], pathBg2[64], pathBg3[64];

    int texEditorOverlay;
    int texHelp;
    ControlState control;
    bool helpPressed, helpActive;
    bool enterPressed;
    int pointerTileX, pointerTileY;
} g_ed;

static void ed_define_set(const char* setName) {
    c_strcpy(g_ed.set, sizeof(g_ed.set), setName);
    StrBuf sb1(g_ed.pathPlatform, 64);     sb1.add("GAME/Definitions/"); sb1.add(setName); sb1.add("/Tile/platform");
    StrBuf sb2(g_ed.pathPlatformFill, 64); sb2.add("GAME/Definitions/"); sb2.add(setName); sb2.add("/Tile/platform_fill");
    StrBuf sb3(g_ed.pathBlock, 64);        sb3.add("GAME/Definitions/"); sb3.add(setName); sb3.add("/Tile/block");
    StrBuf sb4(g_ed.pathBg0, 64);          sb4.add("GAME/Definitions/"); sb4.add(setName); sb4.add("/Background/bg0");
    StrBuf sb5(g_ed.pathBg1, 64);          sb5.add("GAME/Definitions/"); sb5.add(setName); sb5.add("/Background/bg1");
    StrBuf sb6(g_ed.pathBg2, 64);          sb6.add("GAME/Definitions/"); sb6.add(setName); sb6.add("/Background/bg2");
    StrBuf sb7(g_ed.pathBg3, 64);          sb7.add("GAME/Definitions/"); sb7.add(setName); sb7.add("/Background/bg3");
}

static void ed_load_pickers() {
    int w = g_ed.kepszel;
    auto S = [w](int v) { return v * w / 1280; };

    g_ed.extraPicker[0].set(tex_load("GAME/Pickup/bluekey"),     Rect(S(1230), 0,      S(50), S(50)), '-', true);
    g_ed.extraPicker[1].set(tex_load("GAME/Pickup/redkey"),      Rect(S(1230), S(100), S(50), S(50)), '+', true);
    g_ed.extraPicker[2].set(tex_load("GAME/Pickup/hppickup"),    Rect(S(1230), S(166), S(50), S(50)), 'H', true);
    g_ed.extraPicker[3].set(tex_load("GAME/Pickup/magicpickup"), Rect(S(1230), S(250), S(50), S(50)), 'M', true);
    g_ed.extraPicker[4].set(tex_load("GAME/Pickup/xp"),          Rect(S(1205), S(300), 100,   100),   '*', true);

    g_ed.extraPicker[5].set(tex_load("GAME/Definitions/global/Scenery/house_0"), Rect(S(1180), 0,      S(25), S(50)), 'u', false);
    g_ed.extraPicker[6].set(tex_load("GAME/Definitions/global/Scenery/rock_0"),  Rect(S(1180), S(100), S(50), S(50)), 'R', false);
    g_ed.extraPicker[7].set(tex_load("GAME/Definitions/global/Scenery/rock_1"),  Rect(S(1180), S(200), S(50), S(50)), 'r', false);
    g_ed.extraPicker[8].set(tex_load("GAME/Definitions/global/Scenery/tree_0"),  Rect(S(1180), S(300), S(25), S(50)), 't', false);
    g_ed.extraPicker[9].set(tex_load("GAME/Definitions/global/Scenery/tree_1"),  Rect(S(1180), S(400), S(50), S(50)), 'T', false);

    g_ed.enemyPicker[0].set(tex_load("GAME/Enemy/fly"),    Rect(S(1180), S(450), S(60), S(50)), 2, 2, 'f', 5);
    g_ed.enemyPicker[1].set(tex_load("GAME/Enemy/gomi"),   Rect(S(1230), S(450), S(50), S(50)), 2, 2, 'g', 15);
    g_ed.enemyPicker[2].set(tex_load("GAME/Enemy/tower"),  Rect(S(1230), S(500), S(50), S(50)), 2, 1, '<', 40);
    g_ed.enemyPicker[3].set(tex_load("GAME/Enemy/snake"),  Rect(S(1230), S(550), S(50), S(50)), 2, 2, 's', 15);
    g_ed.enemyPicker[4].set(tex_load("GAME/Enemy/treant"), Rect(S(1230), S(600), S(50), S(50)), 2, 2, 'e', 15);
    g_ed.enemyPicker[5].set(tex_load("GAME/Enemy/eagle"),  Rect(S(1180), S(500), S(50), S(50)), 2, 2, 'a', 10);
    g_ed.enemyPicker[6].set(tex_load("GAME/Enemy/ghost"),  Rect(S(1180), S(550), S(50), S(50)), 2, 2, 'h', 10);
    g_ed.enemyPicker[7].set(tex_load("GAME/Enemy/stick"),  Rect(S(1180), S(600), S(50), S(50)), 2, 2, 'i', 10);

    g_ed.tilePicker[0].set(tex_load(g_ed.pathPlatform),                          Rect(S(10),  S(645), S(50), S(50)), '1');
    g_ed.tilePicker[1].set(tex_load(g_ed.pathPlatformFill),                      Rect(S(70),  S(645), S(50), S(50)), '2');
    g_ed.tilePicker[2].set(tex_load(g_ed.pathBlock),                             Rect(S(130), S(645), S(50), S(50)), '3');
    g_ed.tilePicker[3].set(tex_load("GAME/Definitions/global/Tiles/deathzone"),  Rect(S(190), S(645), S(50), S(50)), 'x');
    g_ed.tilePicker[4].set(tex_load("GAME/Definitions/global/Tiles/bluegate"),   Rect(S(250), S(645), S(50), S(50)), 'K');
    g_ed.tilePicker[5].set(tex_load("GAME/Definitions/global/Tiles/bluesmall"),  Rect(S(310), S(645), S(50), S(50)), '9');
    g_ed.tilePicker[6].set(tex_load("GAME/Definitions/global/Tiles/redgate"),    Rect(S(370), S(645), S(50), S(50)), 'A');
    g_ed.tilePicker[7].set(tex_load("GAME/Definitions/global/Tiles/redsmall"),   Rect(S(430), S(645), S(50), S(50)), '8');
    g_ed.tilePicker[8].set(tex_load("GAME/Definitions/global/Tiles/dropzone"),   Rect(S(490), S(645), S(5),  S(50)), 'X');
    g_ed.tilePicker[9].set(tex_load("GAME/Definitions/global/Tiles/bouncer"),    Rect(S(550), S(645), S(50), S(50)), 'O');
    g_ed.tilePicker[10].set(tex_load("GAME/Definitions/global/Tiles/trap"),      Rect(S(610), S(645), S(50), S(50)), '#');
    g_ed.tilePicker[11].set(tex_load("GAME/InteractObject/savepoint"),           Rect(S(670), S(645), S(50), S(50)), 'S');
    g_ed.tilePicker[12].set(tex_load("GAME/InteractObject/finish_0"),            Rect(S(730), S(645), S(50), S(50)), 'E');
    g_ed.tilePicker[13].set(tex_load("GAME/InteractObject/tomap"),               Rect(S(790), S(645), S(50), S(50)), 'P');
    g_ed.tilePicker[14].set(tex_load("GAME/Definitions/global/Tiles/begin"),     Rect(S(850), S(645), S(25), S(50)), 'Q');
}

static void ed_load_backgrounds() {
    int w = g_ed.kepszel, h = g_ed.kepmag;
    int t0 = tex_load(g_ed.pathBg0), t1 = tex_load(g_ed.pathBg1), t2 = tex_load(g_ed.pathBg2), t3 = tex_load(g_ed.pathBg3);

    g_ed.layer[0][0].init(t0, Rect(0, 0, w, h));
    for (int i = 0; i < 5; i++) {
        g_ed.layer[1][i].init(t1, Rect(i * w, 0, w, 1500 * w / 1280));
        g_ed.layer[2][i].init(t2, Rect(i * w, 0, w, 1333 * w / 1280));
        g_ed.layer[3][i].init(t3, Rect(i * w, 0, w, 1500 * w / 1280));
    }
}

static void ed_load_level() {
    memset(g_ed.tile, 0, sizeof(g_ed.tile));
    g_ed.dbe = 0; g_ed.dbk = 0; g_ed.sCols = 298;

    char lpath[64];
    StrBuf sb(lpath, sizeof(lpath));
    sb.add("GAME/LEVELS/"); sb.add(g_ed.levelname); sb.add(".txt");

    int tEmpty = tex_load("GAME/Definitions/global/Tiles/empty");
    int tPlat = tex_load(g_ed.pathPlatform);
    int tPFill = tex_load(g_ed.pathPlatformFill);
    int tBlock = tex_load(g_ed.pathBlock);

    int len = vfs_read(sb.c_str(), g_fileBuf, sizeof(g_fileBuf) - 1);
    if (len > 0) {
        g_fileBuf[len] = 0;
        LineReader lr(g_fileBuf, len);
        char line[512];
        int j = 0;
        while (!lr.eof() && j < 50) {
            lr.read_line(line, sizeof(line));
            int lineLen = c_strlen(line);
            if (j == 0 && lineLen > 0) g_ed.sCols = lineLen > 300 ? 300 : lineLen;
            for (int i = 0; i < g_ed.sCols; i++) {
                char r = (i < lineLen) ? line[i] : '.';
                EdTile& t = g_ed.tile[j][i];
                switch (r) {
                    case 'Q': t.set(tex_load("GAME/Definitions/global/Tiles/begin"),     Rect(i * 100, j * 100, 100, 200), 'Q'); break;
                    case '1': t.set(tPlat,  Rect(i * 100 - 10, j * 100 - 10, 120, 120), '1'); break;
                    case '2': t.set(tPFill, Rect(i * 100 - 25, j * 100 - 25, 150, 150), '2'); break;
                    case '3': t.set(tBlock, Rect(i * 100 - 10, j * 100 - 10, 120, 120), '3'); break;
                    case 'O': t.set(tex_load("GAME/Definitions/global/Tiles/bouncer"),   Rect(i * 100, j * 100 - 5, 100, 100), 'O'); break;
                    case '#': t.set(tex_load("GAME/Definitions/global/Tiles/trap"),      Rect(i * 100, j * 100, 100, 100), '#'); g_ed.dbe++; break;
                    case 'E': t.set(tex_load("GAME/InteractObject/finish_0"),            Rect(i * 100, j * 100, 100, 100), 'E'); break;
                    case 'P': t.set(tex_load("GAME/InteractObject/tomap"),               Rect(i * 100, j * 100, 100, 100), 'P'); break;
                    case 'x': t.set(tex_load("GAME/Definitions/global/Tiles/deathzone"), Rect(i * 100, j * 100, 100, 540), 'x'); break;
                    case 'A': t.set(tex_load("GAME/Definitions/global/Tiles/redgate"),   Rect(i * 100, j * 100, 100, 6000), 'A'); break;
                    case '8': t.set(tex_load("GAME/Definitions/global/Tiles/redsmall"),  Rect(i * 100, j * 100, 100, 100), '8'); break;
                    case 'K': t.set(tex_load("GAME/Definitions/global/Tiles/bluegate"),  Rect(i * 100, j * 100, 100, 6000), 'K'); break;
                    case '9': t.set(tex_load("GAME/Definitions/global/Tiles/bluesmall"), Rect(i * 100, j * 100, 100, 100), '9'); break;
                    case 'X': t.set(tex_load("GAME/Definitions/global/Tiles/dropzone"),  Rect(i * 100 + 40, j * 100, 10, 6000), 'X'); break;
                    case 'S': t.set(tex_load("GAME/InteractObject/savepoint"),           Rect(i * 100, j * 100, 100, 100), 'S'); break;
                    case 'R': t.set(tex_load("GAME/Definitions/global/Scenery/rock_0"),  Rect(i * 100, j * 100 - 5, 100, 100), 'R'); break;
                    case 'r': t.set(tex_load("GAME/Definitions/global/Scenery/rock_1"),  Rect(i * 100, j * 100 - 5, 100, 100), 'r'); break;
                    case 't': t.set(tex_load("GAME/Definitions/global/Scenery/tree_0"),  Rect(i * 100, j * 100 - 5, 100, 200), 't'); break;
                    case 'T': t.set(tex_load("GAME/Definitions/global/Scenery/tree_1"),  Rect(i * 100, j * 100 - 5, 400, 500), 'T'); break;
                    case 'u': t.set(tex_load("GAME/Definitions/global/Scenery/house_0"), Rect(i * 100, j * 100 - 5, 200, 300), 'u'); break;
                    case '*': t.set(tex_load("GAME/Pickup/xp"),          Rect(i * 100, j * 100 - 5, 100, 100), '*', true); break;
                    case '+': t.set(tex_load("GAME/Pickup/redkey"),      Rect(i * 100, j * 100 - 5, 100, 100), '+', true); g_ed.dbk++; break;
                    case '-': t.set(tex_load("GAME/Pickup/bluekey"),     Rect(i * 100, j * 100 - 5, 100, 100), '-', true); g_ed.dbk++; break;
                    case 'H': t.set(tex_load("GAME/Pickup/hppickup"),    Rect(i * 100 + 50, j * 100 + 45, 50, 50), 'H', true); break;
                    case 'M': t.set(tex_load("GAME/Pickup/magicpickup"), Rect(i * 100 + 50, j * 100 + 45, 50, 50), 'M', true); break;
                    case 'f': t.set(tex_load("GAME/Enemy/fly"),    Rect(i * 100, j * 100, 90, 60),    'f', true); g_ed.dbe++; break;
                    case 'a': t.set(tex_load("GAME/Enemy/eagle"),  Rect(i * 100, j * 100, 100, 100),  'a', true); g_ed.dbe++; break;
                    case 'h': t.set(tex_load("GAME/Enemy/ghost"),  Rect(i * 100, j * 100, 100, 100),  'h', true); g_ed.dbe++; break;
                    case 'g': t.set(tex_load("GAME/Enemy/gomi"),   Rect(i * 100, j * 100 + 45, 50, 50), 'g', true); g_ed.dbe++; break;
                    case '<': t.set(tex_load("GAME/Enemy/tower"),  Rect(i * 100, j * 100, 100, 100),  '<', true); g_ed.dbe++; break;
                    case 's': t.set(tex_load("GAME/Enemy/snake"),  Rect(i * 100, j * 100 - 7, 100, 100), 's', true); g_ed.dbe++; break;
                    case 'e': t.set(tex_load("GAME/Enemy/treant"), Rect(i * 100, j * 100 - 7, 100, 100), 'e', true); g_ed.dbe++; break;
                    case 'i': t.set(tex_load("GAME/Enemy/stick"),  Rect(i * 100, j * 100 - 7, 100, 100), 'i', true); g_ed.dbe++; break;
                    default:  t.set(tEmpty, Rect(i * 100, j * 100, 100, 100), '.'); break;
                }
            }
            j++;
        }
    }
}

static void ed_save_now() {
    char lpath[64];
    StrBuf lp(lpath, sizeof(lpath));
    lp.add("GAME/LEVELS/"); lp.add(g_ed.levelname); lp.add(".txt");

    int outPos = 0;
    for (int j = 0; j < 50; j++) {
        for (int i = 0; i < g_ed.sCols; i++) {
            char c = g_ed.tile[j][i].active ? g_ed.tile[j][i].id : '.';
            if (outPos < (int)sizeof(g_fileBuf) - 2) g_fileBuf[outPos++] = c;
        }
        if (outPos < (int)sizeof(g_fileBuf) - 1) g_fileBuf[outPos++] = '\n';
    }
    vfs_write(lp.c_str(), g_fileBuf, outPos);
    vfs_write("GAME/LEVELS/customlevel-Definition.txt", g_ed.set, c_strlen(g_ed.set));
}

static void ed_switch_set(const char* newSet) {
    if (str_eq(g_ed.set, newSet)) return;
    ed_define_set(newSet);
    ed_save_now();
    ed_load_pickers();
    ed_load_backgrounds();
    ed_load_level();
}

static bool ed_ground_at(int ty, int tx) {
    if (ty < 0 || ty >= 50 || tx < 0 || tx >= g_ed.sCols) return false;
    char id = g_ed.tile[ty][tx].id;
    return id == '1' || id == '3';
}

} // anonymous namespace

void editor_enter() {
    memset(&g_ed, 0, sizeof(g_ed));
    OptionsData opt;
    load_options(opt);
    c_strcpy(g_ed.language, sizeof(g_ed.language), opt.language);

    char path[64];
    StrBuf sb(path, sizeof(path));
    sb.add("LANG/Editor/"); sb.add(g_ed.language); sb.add(".txt");
    int len = vfs_read(sb.c_str(), g_fileBuf, sizeof(g_fileBuf) - 1);
    if (len > 0) {
        g_fileBuf[len] = 0;
        LineReader lr(g_fileBuf, len);
        int idx = 0;
        while (!lr.eof() && idx < 7) lr.read_line(g_ed.text[idx++], 128);
    }

    c_strcpy(g_ed.set, sizeof(g_ed.set), "set0");
    len = vfs_read("GAME/LEVELS/customlevel-Definition.txt", g_fileBuf, sizeof(g_fileBuf) - 1);
    if (len > 0) {
        g_fileBuf[len] = 0;
        LineReader lr(g_fileBuf, len);
        char line[32];
        if (lr.read_line(line, 32) && line[0]) c_strcpy(g_ed.set, sizeof(g_ed.set), line);
    }

    c_strcpy(g_ed.levelname, sizeof(g_ed.levelname), "level42");
    len = vfs_read("GAME/LEVELS/toedit.txt", g_fileBuf, sizeof(g_fileBuf) - 1);
    if (len > 0) {
        g_fileBuf[len] = 0;
        LineReader lr(g_fileBuf, len);
        char line[32];
        if (lr.read_line(line, 32) && line[0]) c_strcpy(g_ed.levelname, sizeof(g_ed.levelname), line);
    }

    g_ed.kepszel = g_viewW;
    g_ed.kepmag  = g_viewH;
    g_ed.camera.init(g_viewW, g_viewH);
    g_ed.hudFont = font_load("GAME/Stats/StatsFont");
    g_ed.centerTex = tex_load("EDITOR/Center/center");
    g_ed.centerPos = Rect(635, 335, 30, 30);
    g_ed.texEditorOverlay = tex_load("EDITOR/editor");

    StrBuf hp(path, sizeof(path));
    hp.add("HELP/editor/"); hp.add(g_ed.language);
    g_ed.texHelp = tex_load(hp.c_str());

    g_ed.pointer.init(opt.pointerStyle);
    ed_define_set(g_ed.set);
    ed_load_pickers();
    ed_load_backgrounds();
    ed_load_level();
    g_ed.camera.update(g_ed.centerPos);

    g_ed.control = CS_IDLE;
    g_ed.helpActive = false;
    g_ed.helpPressed = false;
    g_ed.saving = 0;
    js_set_cursor_visible(0);
}

void editor_update(GameState& nextState) {
    nextState = STATE_EDITOR;

    if (g_input.key_down(KEY_H) && !g_ed.helpPressed) {
        g_ed.helpPressed = true;
        g_ed.helpActive = !g_ed.helpActive;
    } else if (!g_input.key_down(KEY_H)) {
        g_ed.helpPressed = false;
    }

    if (g_input.key_down(KEY_ESCAPE) && !g_escapePressed) {
        nextState = STATE_SELECTOR;
        g_escapePressed = true;
        return;
    }

    if (g_ed.helpActive) return;

    // Pointer
    g_ed.pointer.pos.x = g_input.mouseX;
    g_ed.pointer.pos.y = g_input.mouseY;
    bool anyBtn = (g_input.mouseLeft || g_input.mouseRight || g_input.mouseMiddle);
    g_ed.pointer.currentFrame = anyBtn ? 1 : 0;
    g_ed.pointer.update_geom();

    if (anyBtn) {
        int dbk = 0, dbe = 0;
        for (int j = 0; j < 50; j++) {
            for (int i = 0; i < g_ed.sCols; i++) {
                char id = g_ed.tile[j][i].id;
                if (id == '+' || id == '-') dbk++;
                if (id == 'g' || id == 's' || id == 'f' || id == '<' || id == '#' || id == 'e' || id == 'a' || id == 'h' || id == 'i') dbe++;
            }
        }
        g_ed.dbk = dbk;
        g_ed.dbe = dbe;
    }

    // F1-F7 set switching
    if (g_input.key_down(KEY_F1)) ed_switch_set("set0");
    else if (g_input.key_down(KEY_F2)) ed_switch_set("set1");
    else if (g_input.key_down(KEY_F3)) ed_switch_set("set2");
    else if (g_input.key_down(KEY_F4)) ed_switch_set("set3");
    else if (g_input.key_down(KEY_F5)) ed_switch_set("set4");
    else if (g_input.key_down(KEY_F6)) ed_switch_set("set5");
    else if (g_input.key_down(KEY_F7)) ed_switch_set("set6");

    // Background parallax update
    for (int j = 1; j < 4; j++) {
        for (int i = 0; i < 5; i++) {
            g_ed.layer[j][i].vel.x = -g_ed.centerVel.x;
            g_ed.layer[j][i].vel.y = -g_ed.centerVel.y;
            g_ed.layer[j][i].update();
        }
    }

    // Center pan (WASD)
    if (g_input.key_down(KEY_A) && g_ed.centerPos.center_x() - 640 > 0) {
        g_ed.centerVel.x = (g_ed.centerVel.x >= -30) ? (g_ed.centerVel.x - 5) : -30;
    } else if (g_input.key_down(KEY_D) && g_ed.centerPos.center_x() + 640 < 100 * 300) {
        g_ed.centerVel.x = (g_ed.centerVel.x <= 30) ? (g_ed.centerVel.x + 5) : 30;
    } else g_ed.centerVel.x = 0;

    if (g_input.key_down(KEY_S) && g_ed.centerPos.center_y() + 360 < 100 * 51) {
        g_ed.centerVel.y = (g_ed.centerVel.y <= 30) ? (g_ed.centerVel.y + 5) : 30;
    } else if (g_input.key_down(KEY_W) && g_ed.centerPos.center_y() - 360 > 0) {
        g_ed.centerVel.y = (g_ed.centerVel.y >= -30) ? (g_ed.centerVel.y - 5) : -30;
    } else g_ed.centerVel.y = 0;

    g_ed.centerPos.offset((int)g_ed.centerVel.x, (int)g_ed.centerVel.y);
    g_ed.camera.update(g_ed.centerPos);

    // Exact world tile under pointer
    int wx = g_ed.pointer.pos.x + (int)g_ed.camera.center2.x;
    int wy = g_ed.pointer.pos.y + (int)g_ed.camera.center2.y;
    g_ed.pointerTileX = wx / 100;
    g_ed.pointerTileY = wy / 100;
    if (g_ed.pointerTileX < 0) g_ed.pointerTileX = 0;
    if (g_ed.pointerTileX >= g_ed.sCols) g_ed.pointerTileX = g_ed.sCols - 1;
    if (g_ed.pointerTileY < 0) g_ed.pointerTileY = 0;
    if (g_ed.pointerTileY >= 50) g_ed.pointerTileY = 49;

    // Right click cancels selection
    if (g_ed.control != CS_IDLE && g_input.mouseRight) {
        g_ed.control = CS_IDLE;
        ed_load_pickers();
    }

    int tx = g_ed.pointerTileX;
    int ty = g_ed.pointerTileY;
    int maxCanvasX = 1080 * g_ed.kepszel / 1280;
    int maxCanvasY = 590 * g_ed.kepmag / 720;

    // Left click places selected object
    if (g_ed.control != CS_IDLE && g_input.mouseLeft && g_ed.pointer.pos.right() < maxCanvasX && g_ed.pointer.pos.bottom() < maxCanvasY) {
        EdTile& dst = g_ed.tile[ty][tx];
        switch (g_ed.control) {
            case CS_XP:       dst.set(tex_load("GAME/Pickup/xp"), Rect(tx * 100, ty * 100, 100, 100), '*', true); break;
            case CS_BLUEKEY:  if (g_ed.dbk < 10) dst.set(tex_load("GAME/Pickup/bluekey"), Rect(tx * 100, ty * 100, 100, 100), '-', true); break;
            case CS_REDKEY:   if (g_ed.dbk < 10) dst.set(tex_load("GAME/Pickup/redkey"),  Rect(tx * 100, ty * 100, 100, 100), '+', true); break;
            case CS_HP:       dst.set(tex_load("GAME/Pickup/hppickup"),    Rect(tx * 100 + 50, ty * 100 + 50, 50, 50), 'H', true); break;
            case CS_MAGIC:    dst.set(tex_load("GAME/Pickup/magicpickup"), Rect(tx * 100 + 50, ty * 100 + 50, 50, 50), 'M', true); break;
            case CS_FLY:      if (g_ed.dbe < 100 && dst.id == '.') dst.set(tex_load("GAME/Enemy/fly"),   Rect(tx * 100, ty * 100, 90, 60), 'f', true); break;
            case CS_EAGLE:    if (g_ed.dbe < 100 && dst.id == '.') dst.set(tex_load("GAME/Enemy/eagle"), Rect(tx * 100, ty * 100, 100, 100), 'a', true); break;
            case CS_GHOST:    if (g_ed.dbe < 100 && dst.id == '.') dst.set(tex_load("GAME/Enemy/ghost"), Rect(tx * 100, ty * 100, 100, 100), 'h', true); break;
            case CS_GOMI:     if (g_ed.dbe < 100 && ed_ground_at(ty + 1, tx)) dst.set(tex_load("GAME/Enemy/gomi"),   Rect(tx * 100, ty * 100 + 45, 50, 50), 'g', true); break;
            case CS_SNAKE:    if (g_ed.dbe < 100 && ed_ground_at(ty + 1, tx)) dst.set(tex_load("GAME/Enemy/snake"),  Rect(tx * 100, ty * 100 - 7, 100, 100), 's', true); break;
            case CS_TREANT:   if (g_ed.dbe < 100 && ed_ground_at(ty + 1, tx)) dst.set(tex_load("GAME/Enemy/treant"), Rect(tx * 100, ty * 100 - 7, 100, 100), 'e', true); break;
            case CS_STICK:    if (g_ed.dbe < 100 && ed_ground_at(ty + 1, tx)) dst.set(tex_load("GAME/Enemy/stick"),  Rect(tx * 100, ty * 100, 100, 100), 'i', true); break;
            case CS_TOWER:    if (g_ed.dbe < 100 && ed_ground_at(ty + 1, tx)) dst.set(tex_load("GAME/Enemy/tower"),  Rect(tx * 100, ty * 100, 100, 100), '<', true); break;
            case CS_PLATFORM: dst.set(tex_load(g_ed.pathPlatform),     Rect(tx * 100 - 10, ty * 100 - 10, 120, 120), '1'); break;
            case CS_PFILLER:  dst.set(tex_load(g_ed.pathPlatformFill), Rect(tx * 100 - 25, ty * 100 - 25, 150, 150), '2'); break;
            case CS_BLOCK:    dst.set(tex_load(g_ed.pathBlock),        Rect(tx * 100 - 10, ty * 100 - 10, 120, 120), '3'); break;
            case CS_DEATHZONE:dst.set(tex_load("GAME/Definitions/global/Tiles/deathzone"), Rect(tx * 100, ty * 100, 100, 540), 'x'); break;
            case CS_BLUEGATE: dst.set(tex_load("GAME/Definitions/global/Tiles/bluegate"),  Rect(tx * 100, ty * 100, 100, 6000), 'K'); break;
            case CS_BLUESMALL:dst.set(tex_load("GAME/Definitions/global/Tiles/bluesmall"), Rect(tx * 100, ty * 100, 100, 100), '9'); break;
            case CS_REDGATE:  dst.set(tex_load("GAME/Definitions/global/Tiles/redgate"),   Rect(tx * 100, ty * 100, 100, 6000), 'A'); break;
            case CS_REDSMALL: dst.set(tex_load("GAME/Definitions/global/Tiles/redsmall"),  Rect(tx * 100, ty * 100, 100, 100), '8'); break;
            case CS_KEYRESET: dst.set(tex_load("GAME/Definitions/global/Tiles/dropzone"),  Rect(tx * 100 + 40, ty * 100, 10, 6000), 'X'); break;
            case CS_SPRING:   if (ed_ground_at(ty + 1, tx) || (ty + 1 < 50 && g_ed.tile[ty + 1][tx].id == '#')) dst.set(tex_load("GAME/Definitions/global/Tiles/bouncer"), Rect(tx * 100, ty * 100, 100, 100), 'O'); break;
            case CS_TRAP:     if (g_ed.dbe < 100) dst.set(tex_load("GAME/Definitions/global/Tiles/trap"), Rect(tx * 100, ty * 100, 100, 100), '#'); break;
            case CS_SAVE:     if (ed_ground_at(ty + 1, tx)) dst.set(tex_load("GAME/InteractObject/savepoint"), Rect(tx * 100, ty * 100, 100, 100), 'S'); break;
            case CS_FINISH:   if (ed_ground_at(ty + 1, tx)) dst.set(tex_load("GAME/InteractObject/finish_0"),  Rect(tx * 100, ty * 100, 100, 100), 'E'); break;
            case CS_TOMAP:    if (ed_ground_at(ty + 1, tx)) dst.set(tex_load("GAME/InteractObject/tomap"),     Rect(tx * 100, ty * 100, 100, 100), 'P'); break;
            case CS_BEGIN:    dst.set(tex_load("GAME/Definitions/global/Tiles/begin"), Rect(tx * 100, ty * 100, 100, 200), 'Q'); break;
            case CS_HOUSE0:   if (ed_ground_at(ty + 3, tx)) dst.set(tex_load("GAME/Definitions/global/Scenery/house_0"), Rect(tx * 100, ty * 100 - 5, 200, 300), 'u'); break;
            case CS_ROCK0:    if (ed_ground_at(ty + 1, tx)) dst.set(tex_load("GAME/Definitions/global/Scenery/rock_0"),  Rect(tx * 100, ty * 100 - 5, 100, 100), 'R'); break;
            case CS_ROCK1:    if (ed_ground_at(ty + 1, tx)) dst.set(tex_load("GAME/Definitions/global/Scenery/rock_1"),  Rect(tx * 100, ty * 100 - 5, 100, 100), 'r'); break;
            case CS_TREE0:    if (ed_ground_at(ty + 2, tx)) dst.set(tex_load("GAME/Definitions/global/Scenery/tree_0"),  Rect(tx * 100, ty * 100 - 5, 100, 200), 't'); break;
            case CS_TREE1:    if (ed_ground_at(ty + 5, tx)) dst.set(tex_load("GAME/Definitions/global/Scenery/tree_1"),  Rect(tx * 100, ty * 100 - 5, 400, 500), 'T'); break;
            default: break;
        }
    }

    // Middle click erases
    if (g_input.mouseMiddle && g_ed.pointer.pos.right() < maxCanvasX && g_ed.pointer.pos.bottom() < maxCanvasY) {
        g_ed.tile[ty][tx].set(tex_load("GAME/Definitions/global/Tiles/empty"), Rect(tx * 100, ty * 100, 100, 100), '.');
    }

    // Clicking sidebar/bottom pickers
    if (g_input.mouseLeft) {
        for (int i = 0; i < 10; i++) {
            if (g_ed.pointer.hitbox.intersects(g_ed.extraPicker[i].pos)) {
                ed_load_pickers();
                switch (g_ed.extraPicker[i].id) {
                    case '-': g_ed.control = CS_BLUEKEY; break;
                    case '+': g_ed.control = CS_REDKEY; break;
                    case '*': g_ed.control = CS_XP; break;
                    case 'M': g_ed.control = CS_MAGIC; break;
                    case 'H': g_ed.control = CS_HP; break;
                    case 'u': g_ed.control = CS_HOUSE0; break;
                    case 'r': g_ed.control = CS_ROCK1; break;
                    case 'R': g_ed.control = CS_ROCK0; break;
                    case 't': g_ed.control = CS_TREE0; break;
                    case 'T': g_ed.control = CS_TREE1; break;
                }
            }
        }
        for (int i = 0; i < 8; i++) {
            if (g_ed.pointer.hitbox.intersects(g_ed.enemyPicker[i].pos)) {
                ed_load_pickers();
                switch (g_ed.enemyPicker[i].def) {
                    case 'f': g_ed.control = CS_FLY; break;
                    case 'g': g_ed.control = CS_GOMI; break;
                    case '<': g_ed.control = CS_TOWER; break;
                    case 's': g_ed.control = CS_SNAKE; break;
                    case 'e': g_ed.control = CS_TREANT; break;
                    case 'a': g_ed.control = CS_EAGLE; break;
                    case 'h': g_ed.control = CS_GHOST; break;
                    case 'i': g_ed.control = CS_STICK; break;
                }
            }
        }
        for (int i = 0; i < 15; i++) {
            if (g_ed.pointer.hitbox.intersects(g_ed.tilePicker[i].pos)) {
                ed_load_pickers();
                switch (g_ed.tilePicker[i].id) {
                    case '1': g_ed.control = CS_PLATFORM; break;
                    case '2': g_ed.control = CS_PFILLER; break;
                    case '3': g_ed.control = CS_BLOCK; break;
                    case 'x': g_ed.control = CS_DEATHZONE; break;
                    case 'K': g_ed.control = CS_BLUEGATE; break;
                    case '9': g_ed.control = CS_BLUESMALL; break;
                    case 'A': g_ed.control = CS_REDGATE; break;
                    case '8': g_ed.control = CS_REDSMALL; break;
                    case 'X': g_ed.control = CS_KEYRESET; break;
                    case 'O': g_ed.control = CS_SPRING; break;
                    case '#': g_ed.control = CS_TRAP; break;
                    case 'S': g_ed.control = CS_SAVE; break;
                    case 'E': g_ed.control = CS_FINISH; break;
                    case 'P': g_ed.control = CS_TOMAP; break;
                    case 'Q': g_ed.control = CS_BEGIN; break;
                }
            }
        }
    }

    // Move selected preview icon to follow cursor
    int px = g_ed.pointer.pos.center_x();
    int py = g_ed.pointer.pos.center_y();
    switch (g_ed.control) {
        case CS_PLATFORM:  g_ed.tilePicker[0].pos  = Rect(px - 60,  py - 60,  120, 120); break;
        case CS_PFILLER:   g_ed.tilePicker[1].pos  = Rect(px - 75,  py - 75,  150, 150); break;
        case CS_BLOCK:     g_ed.tilePicker[2].pos  = Rect(px - 60,  py - 60,  120, 120); break;
        case CS_DEATHZONE: g_ed.tilePicker[3].pos  = Rect(px - 50,  py - 67,  100, 540); break;
        case CS_BLUEGATE:  g_ed.tilePicker[4].pos  = Rect(px - 50,  py - 30,  100, 6000); break;
        case CS_BLUESMALL: g_ed.tilePicker[5].pos  = Rect(px - 50,  py - 50,  100, 100); break;
        case CS_REDGATE:   g_ed.tilePicker[6].pos  = Rect(px - 50,  py - 30,  100, 6000); break;
        case CS_REDSMALL:  g_ed.tilePicker[7].pos  = Rect(px - 50,  py - 50,  100, 100); break;
        case CS_KEYRESET:  g_ed.tilePicker[8].pos  = Rect(px - 5,   py - 30,  10,  6000); break;
        case CS_SPRING:    g_ed.tilePicker[9].pos  = Rect(px - 50,  py - 50,  100, 100); break;
        case CS_TRAP:      g_ed.tilePicker[10].pos = Rect(px - 50,  py - 50,  100, 100); break;
        case CS_SAVE:      g_ed.tilePicker[11].pos = Rect(px - 50,  py - 50,  100, 100); break;
        case CS_FINISH:    g_ed.tilePicker[12].pos = Rect(px - 50,  py - 50,  100, 100); break;
        case CS_TOMAP:     g_ed.tilePicker[13].pos = Rect(px - 50,  py - 50,  100, 100); break;
        case CS_BEGIN:     g_ed.tilePicker[14].pos = Rect(px - 50,  py - 100, 100, 200); break;
        case CS_BLUEKEY:   g_ed.extraPicker[0].pos = Rect(px - 50,  py - 50,  100, 100); break;
        case CS_REDKEY:    g_ed.extraPicker[1].pos = Rect(px - 50,  py - 50,  100, 100); break;
        case CS_HP:        g_ed.extraPicker[2].pos = Rect(px - 25,  py - 25,  50,  50);  break;
        case CS_MAGIC:     g_ed.extraPicker[3].pos = Rect(px - 25,  py - 25,  50,  50);  break;
        case CS_XP:        g_ed.extraPicker[4].pos = Rect(px - 50,  py - 50,  100, 100); break;
        case CS_HOUSE0:    g_ed.extraPicker[5].pos = Rect(px - 33,  py - 33,  200, 300); break;
        case CS_ROCK0:     g_ed.extraPicker[6].pos = Rect(px - 50,  py - 50,  100, 100); break;
        case CS_ROCK1:     g_ed.extraPicker[7].pos = Rect(px - 50,  py - 50,  100, 100); break;
        case CS_TREE0:     g_ed.extraPicker[8].pos = Rect(px - 12,  py - 25,  100, 200); break;
        case CS_TREE1:     g_ed.extraPicker[9].pos = Rect(px - 50,  py - 50,  400, 500); break;
        case CS_FLY:       g_ed.enemyPicker[0].pos = Rect(px - 40,  py - 30,  80,  60);  break;
        case CS_GOMI:      g_ed.enemyPicker[1].pos = Rect(px - 25,  py - 25,  50,  50);  break;
        case CS_TOWER:     g_ed.enemyPicker[2].pos = Rect(px - 50,  py - 50,  100, 100); break;
        case CS_SNAKE:     g_ed.enemyPicker[3].pos = Rect(px - 50,  py - 50,  100, 100); break;
        case CS_TREANT:    g_ed.enemyPicker[4].pos = Rect(px - 50,  py - 50,  100, 100); break;
        case CS_EAGLE:     g_ed.enemyPicker[5].pos = Rect(px - 50,  py - 50,  100, 100); break;
        case CS_GHOST:     g_ed.enemyPicker[6].pos = Rect(px - 50,  py - 50,  100, 100); break;
        case CS_STICK:     g_ed.enemyPicker[7].pos = Rect(px - 50,  py - 50,  100, 100); break;
        default: break;
    }

    // Enter resets editor from disk
    if (g_input.key_down(KEY_ENTER) && !g_ed.enterPressed) {
        g_ed.enterPressed = true;
        ed_load_pickers();
        ed_load_backgrounds();
        ed_load_level();
        g_ed.control = CS_IDLE;
    } else if (!g_input.key_down(KEY_ENTER)) {
        g_ed.enterPressed = false;
    }

    // Update tile & picker animations
    for (int j = 0; j < 50; j++)
        for (int i = 0; i < g_ed.sCols; i++)
            if (g_ed.tile[j][i].active && g_ed.tile[j][i].src.w != 0)
                g_ed.tile[j][i].update();

    for (int i = 0; i < 10; i++) g_ed.extraPicker[i].update();
    for (int i = 0; i < 8; i++)  g_ed.enemyPicker[i].update();

    // Save on TAB
    if (g_input.key_down(KEY_TAB)) {
        if (g_ed.saving == 0) ed_save_now();
        g_ed.saving++;
    }
    if (g_ed.saving > 0) g_ed.saving++;
    if (g_ed.saving >= 60) g_ed.saving = 0;
}

void editor_draw() {
    // 1. Parallax backgrounds
    g_render.reset_transform();
    g_ed.layer[0][0].draw(g_render);

    g_ed.camera.apply_bg(g_render, g_ed.layer[1][0].rect, 0.98f);
    for (int i = 0; i < 5; i++) g_ed.layer[1][i].draw(g_render);

    g_ed.camera.apply_bg(g_render, g_ed.layer[2][0].rect, 0.95f);
    for (int i = 0; i < 5; i++) g_ed.layer[2][i].draw(g_render);

    g_ed.camera.apply_bg(g_render, g_ed.layer[3][0].rect, 0.90f);
    for (int i = 0; i < 5; i++) g_ed.layer[3][i].draw(g_render);

    // 2. World tiles + center marker
    g_ed.camera.apply_editor(g_render);
    int minX = (int)g_ed.camera.center2.x - 500;
    int maxX = (int)g_ed.camera.center2.x + g_ed.kepszel + 500;
    int minY = (int)g_ed.camera.center2.y - 600;
    int maxY = (int)g_ed.camera.center2.y + g_ed.kepmag + 600;

    for (int j = 0; j < 50; j++) {
        for (int i = 0; i < g_ed.sCols; i++) {
            const EdTile& t = g_ed.tile[j][i];
            if (t.active && t.id == '2' && t.pos.right() >= minX && t.pos.left() <= maxX && t.pos.bottom() >= minY && t.pos.top() <= maxY)
                t.draw(g_render);
        }
    }
    for (int j = 0; j < 50; j++) {
        for (int i = 0; i < g_ed.sCols; i++) {
            const EdTile& t = g_ed.tile[j][i];
            if (t.active && t.id != '2' && t.pos.right() >= minX && t.pos.left() <= maxX && t.pos.bottom() >= minY && t.pos.top() <= maxY)
                t.draw(g_render);
        }
    }
    g_render.draw_sprite(g_ed.centerTex, g_ed.centerPos, Colors::White());

    // 3. Editor HUD chrome + pickers + text
    g_render.reset_transform();
    g_render.draw_sprite(g_ed.texEditorOverlay, Rect(0, 0, g_ed.kepszel, g_ed.kepmag), Colors::White());

    for (int i = 0; i < 10; i++) g_ed.extraPicker[i].draw(g_render);
    for (int i = 0; i < 8; i++)  g_ed.enemyPicker[i].draw(g_render);
    for (int i = 0; i < 15; i++) g_ed.tilePicker[i].draw(g_render);
    g_ed.pointer.draw(g_render);

    char buf[512];
    StrBuf sb(buf, sizeof(buf));
    sb.add(g_ed.text[1]); sb.add("\n");
    sb.add(g_ed.text[2]); sb.add("\n");
    sb.add(g_ed.text[3]); sb.add("\n");
    sb.add(g_ed.text[4]); sb.add_int(g_ed.dbe); sb.add("/100\n");
    sb.add(g_ed.text[5]); sb.add_int(g_ed.dbk); sb.add("/10\n");
    sb.add(g_ed.text[6]);
    g_render.draw_text(g_ed.hudFont, sb.c_str(), 5.0f, 5.0f, Colors::White());

    if (g_ed.saving != 0) {
        float w0 = font_measure_w(g_ed.hudFont, g_ed.text[0]);
        g_render.draw_text(g_ed.hudFont, g_ed.text[0], (float)g_ed.kepszel / 2.0f - w0 / 2.0f, 10.0f, Colors::White());
    }

    if (g_ed.helpActive) {
        g_render.draw_sprite(g_ed.texHelp, Rect(0, 0, g_ed.kepszel, g_ed.kepmag), Colors::White());
    }
}
