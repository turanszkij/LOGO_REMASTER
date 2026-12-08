#include "engine.h"

// ============================================================
// GAMEPLAY + STATS/HUD (GamePlayComponent.cs + StatsComponent.cs)
// ============================================================
namespace {

enum PlayerState {
    PS_IDLE = 0,
    PS_MOVING,
    PS_JUMPING,
    PS_FALLING,
    PS_CROUCHING,
    PS_ATTACKING,
    PS_DEAD,
    PS_UNDAMAGABLE,
    PS_COMPLETELEVEL,
    PS_COMPLETESET,
    PS_LOADINGSAVEGAME
};

enum KeyOwned {
    KEY_OWN_NONE = 0,
    KEY_OWN_RED,
    KEY_OWN_BLUE
};

struct HudData {
    int level;
    int hp, maxhp;
    int xp, maxxp;
    int time;
    int dmg;
    int magicAmount;

    void init(int lvl, int h, int mh, int x, int mx, int t, int d) {
        level = lvl; hp = h; maxhp = mh; xp = x; maxxp = mx; time = t; dmg = d; magicAmount = 0;
    }
};

struct CharacterObj {
    bool active;
    int tex;
    Rect pos, src, hitbox;
    int currentFrameX, currentFrameY;
    int divH, divV;
    Vec2 vel;
    Color col;
    char def;
    int timing1, timing2;
    int damage;
    int xp;
    int jumptime;
    int coyoteTimer;
    int jumpBuffer;
    int lastDx, lastDy;
    int elapsedFrameTime;
    int hp;

    void clear() { memset(this, 0, sizeof(*this)); tex = -1; }

    void sync_sprite_and_hitbox() {
        if (!active) return;
        if (tex >= 0 && divH > 0 && divV > 0) {
            int tw = tex_w(tex), th = tex_h(tex);
            src = Rect(currentFrameX * (tw / divH), currentFrameY * (th / divV), tw / divH, th / divV);
        }
        if (pos.w == 50) { // Player 1
            if (currentFrameY == 0) hitbox = Rect(pos.x, pos.y, 20, 125);
            else                    hitbox = Rect(pos.right() - 20, pos.y, 20, 125);
            if (currentFrameX == 6 || currentFrameX == 9) {
                hitbox.h = 70;
                hitbox.y += pos.h - hitbox.h;
            }
        } else { // Witch / Player 2
            if (currentFrameY == 0) hitbox = Rect(pos.center_x() - pos.w / 4, pos.y + pos.h / 3, 20, 80);
            else                    hitbox = Rect(pos.center_x() - pos.w / 6, pos.y + pos.h / 3, 20, 80);
            if (currentFrameX == 6 || currentFrameX == 9) {
                hitbox.h = 30;
                hitbox.y = pos.y + pos.h - pos.h / 4;
            }
        }
    }

    void update_player() {
        if (!active) return;
        pos.offset((int)vel.x, (int)vel.y);
        sync_sprite_and_hitbox();
    }

    void update_enemy() {
        if (!active) return;
        timing1++;
        if (timing1 >= timing2) {
            timing1 = 0;
            currentFrameX = (currentFrameX == 0) ? 1 : 0;
        }
        if (tex >= 0 && divH > 0 && divV > 0) {
            int tw = tex_w(tex), th = tex_h(tex);
            src = Rect(currentFrameX * (tw / divH), currentFrameY * (th / divV), tw / divH, th / divV);
        }
        pos.offset((int)vel.x, (int)vel.y);
    }

    void draw(RenderList& rl) const {
        if (!active || tex < 0) return;
        rl.draw_sprite(tex, pos, src, col);
    }
};

struct CombatObj {
    bool active;
    Rect pos, origin;
    int tex;
    Vec2 vel;
    int clock;
    int dmg;
    int reload;

    void clear() { memset(this, 0, sizeof(*this)); tex = -1; }
    void update() {
        pos.offset((int)vel.x, (int)vel.y);
        if (reload > 0) reload++;
        if (reload >= 60) reload = 0;
    }
    void draw(RenderList& rl) const {
        if (!active || tex < 0) return;
        rl.draw_sprite(tex, pos, Colors::White());
    }
};

struct TileObj {
    bool active;
    int tex;
    Rect pos, src;
    char id;
    int currentFrame;
    int anima;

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

struct SceneryObj {
    bool active;
    int tex;
    Rect pos;
    char id;
};

struct KeyObj {
    bool active;
    int tex;
    Rect pos, src, origin;
    int currentFrame;
    char def;

    void update() {
        if (!active || tex < 0) return;
        int tw = tex_w(tex), th = tex_h(tex);
        src = Rect(currentFrame * (tw / 2), 0, tw / 2, th);
    }
    void draw(RenderList& rl) const {
        if (!active || tex < 0) return;
        rl.draw_sprite(tex, pos, src, Colors::White());
    }
};

struct ParticleObj {
    bool active;
    int tex;
    Rect pos;
    int originX, originY;
    Vec2 vel;
    int size;
    Color col;

    void update_and_wander(Rng& rng) {
        if (!active) return;
        if (rng.next(200) == 1) {
            vel.x = (float)rng.next(-1, 1);
            vel.y = (float)rng.next(-1, 1);
        }
        if (vel.x == 0) vel.x = 1;
        if (vel.y == 0) vel.y = 1;
        if (vel.x < 0 && pos.x < originX - 70) vel.x = 1;
        else if (vel.x > 0 && pos.x > originX + 70) vel.x = -1;
        if (vel.y < 0 && pos.y < originY - 70) vel.y = 1;
        else if (vel.x > 0 && pos.y > originY + 70) vel.y = -1;
        pos.offset((int)vel.x, (int)vel.y);
    }
};

struct FloatingTextObj {
    bool active;
    int font;
    char text[64];
    Vec2 pos, vel;
    Color col;
    int timing1, timing2;

    void spawn(int f, const char* t, Vec2 p, Vec2 v, Color c, int t1, int t2) {
        active = true; font = f; c_strcpy(text, sizeof(text), t);
        pos = p; vel = v; col = c; timing1 = t1; timing2 = t2;
    }
    void update() {
        if (!active) return;
        pos.x += vel.x; pos.y += vel.y;
        if (timing1 > 0) timing1++;
        if (timing1 > timing2) timing1 = 0;
    }
    void draw(RenderList& rl) const {
        if (active && timing1 > 0) rl.draw_text(font, text, pos.x, pos.y, col);
    }
};

struct BloodEffect {
    int tex;
    Rect pos, src;
    int currentFrameX;
    int timer;

    void init(int t) { tex = t; pos = Rect(); src = Rect(); currentFrameX = 0; timer = 0; }
    void update() {
        int tw = tex_w(tex), th = tex_h(tex);
        src = Rect(currentFrameX * (tw / 2), 0, tw / 2, th);
        if (timer > 30) timer = 0;
        else if (timer > 15) { currentFrameX = 1; timer++; }
        else if (timer > 0)  { timer++; currentFrameX = 0; }
    }
    void draw(RenderList& rl) const {
        if (timer != 0) rl.draw_sprite(tex, pos, src, Colors::White());
    }
};

struct BgLayerObj {
    bool active;
    int tex;
    Rect rect;
    Vec2 vel;
    void init(int t, const Rect& r) { active = true; tex = t; rect = r; vel = Vec2(0, 0); }
    void update() { rect.x += (int)vel.x; rect.y += (int)vel.y; }
    void draw(RenderList& rl) const { if (active) rl.draw_sprite(tex, rect, Colors::White()); }
};

struct LevelDef {
    char currentlevel[64];
    char platform[64];
    char platformfill[64];
    char block[64];
    char trap[64];
    char bg0[64], bg1[64], bg2[64], bg3[64];
    char bgm[64];
    char set[16];
};

struct BarObj {
    int borderTex, fillTex;
    Rect posBorder, posFill;
    void init(int b, int f, const Rect& pb, const Rect& pf) {
        borderTex = b; fillTex = f; posBorder = pb; posFill = pf;
    }
    void draw(RenderList& rl) const {
        rl.draw_sprite(fillTex, posFill, Colors::White());
        rl.draw_sprite(borderTex, posBorder, Colors::White());
    }
};

static const int MAX_ROWS = 50;
static const int MAX_COLS = 300;
static const int MAX_SCENERY = 15000;
static const int MAX_ENEMIES = 100;

struct GameplayState {
    // Timing
    int fpsdiv;
    int statsFpsdiv;
    bool timeLoadable;

    // Audio
    int sfxDeath[2], sfxLaugh0, sfxThrow[2], sfxDamaged0;
    int sfxPotion, sfxMagic, sfxXp, sfxHapci;
    float masterVolume;

    // Entities
    CharacterObj player;
    CharacterObj player2;
    bool p2Connected, p2OnLevel;
    CharacterObj witchBoss;
    bool jumpingBoss, bossDead, bossDeadFirst;
    int timeBoss, timeSummon;

    CombatObj attack[3];
    char weaponP1[16];
    char weaponP2[16];
    CombatObj enemyAttack[100];
    bool enemyAttackUpdatable;

    CharacterObj enemy[MAX_ENEMIES];
    int dbe;

    // Enemy data table
    int mosXp, mosDmg, mosHp;
    int eagXp, eagDmg, eagHp;
    int gomiXp, gomiDmg, gomiHp;
    int towXp, towDmg, towHp;
    int snaXp, snaDmg, snaHp;
    int treXp, treDmg, treHp;
    int stiXp, stiDmg, stiHp;
    int ghoXp, ghoDmg, ghoHp;
    int wdmg, wxp;

    // Levels & world
    LevelDef levels[43];
    int levelnow;
    BgLayerObj layer[4][5];
    KeyObj keys[10];
    TileObj tile[MAX_ROWS][MAX_COLS];
    int sCols;
    SceneryObj scenery[MAX_SCENERY];
    int scCount;
    int texGrassLeft, texGrassRight, texGrass, texGrain;
    int texHitbox;

    ParticleObj particles[100][12];
    FloatingTextObj floatingXp[10];
    int counterx;
    FloatingTextObj floatingD1, floatingD2;
    BloodEffect effectBlood[2];

    Camera2D camera;
    int kepszel, kepmag;
    int undamagableTime, undamagableTime2;
    bool isHitboxVisible, keyPressed;

    PlayerState state, state2, buff, buff2;
    KeyOwned slot1;

    int dataSaveTime;
    char set[16], completeSet[16], setPrevious[16];
    int displayNodes, displayNodesCompleted;
    bool flying;

    bool buttonPressed, buttonPressed2;
    int buttonBufferTime, buttonBufferTime2;
    bool enterPressed;
    bool jumpKeyPressed1, jumpKeyPressed2;

    // Stats / HUD state
    int fontHud, fontData, fontNumber, fontIndicator, fontOver, fontFloating;
    int texBg, texBg2, texLevelupBg, texSetIndicator, texOver;
    Rect lupBg[4];
    HudData data, data2, dataWitchBoss;
    int levelupTime, levelupTime2;
    int dbtCount, dbsCount;
    bool debugDataViewable, debugKeyPressed;
    char hudText[13][128];
    char setText[13][128];
    BarObj hpBar[3];
    BarObj xpBar[2];
    ParticleObj hudBack[20];
    ParticleObj hudFore[5];
} g_gp;

// Helper to read 3 integers from an enemy data file
static void read_enemy_file(const char* path, int& dmg, int& xp, int& hp) {
    int len = vfs_read(path, g_fileBuf, sizeof(g_fileBuf) - 1);
    if (len <= 0) return;
    g_fileBuf[len] = 0;
    LineReader lr(g_fileBuf, len);
    char line[64];
    if (lr.read_line(line, sizeof(line))) dmg = parse_int(line);
    if (lr.read_line(line, sizeof(line))) xp  = parse_int(line);
    if (lr.read_line(line, sizeof(line))) hp  = parse_int(line);
}

static void gp_levelup(HudData& d) {
    d.level++;
    if (d.xp > 0) d.xp -= d.maxxp;
    else d.xp = 0;
    d.maxxp += 10;
    d.maxhp += 5;
    d.hp = d.maxhp;
    d.dmg = d.maxhp;
}

static void gp_leveldown(HudData& d) {
    d.level--;
    d.xp = 0;
    d.maxxp -= 10;
    d.maxhp -= 5;
    d.hp = d.maxhp;
}

static void gp_xp_text(const CharacterObj& ch, int xp) {
    int rx = g_rng.next(-2, 2);
    char txt[32];
    StrBuf sb(txt, sizeof(txt));
    sb.add_int(xp);
    sb.add(" XP");
    g_gp.floatingXp[g_gp.counterx].spawn(
        g_gp.fontFloating, sb.c_str(),
        Vec2((float)ch.hitbox.center_x(), (float)ch.hitbox.top()),
        Vec2((float)rx, -1.0f),
        Colors::Yellow(), 1, 40
    );
}

static void gp_spawn_dmg_text(FloatingTextObj& dst, const CharacterObj& ch, int dmg, Color col, int vx = 0) {
    char txt[32];
    StrBuf sb(txt, sizeof(txt));
    sb.add_int(dmg);
    sb.add(" !");
    dst.spawn(g_gp.fontFloating, sb.c_str(),
              Vec2((float)ch.hitbox.center_x(), (float)ch.hitbox.top()),
              Vec2((float)vx, -2.0f), col, 1, 40);
}

static void gp_drop_key(char def) {
    for (int i = 0; i < 10; i++) {
        if (g_gp.keys[i].active && g_gp.keys[i].def == def) {
            g_gp.keys[i].pos = g_gp.keys[i].origin;
        }
    }
}

static void gp_move_sideways(CharacterObj& ch) {
    if (ch.elapsedFrameTime > 10 && ch.jumptime == 0) {
        ch.currentFrameX += 1;
        ch.elapsedFrameTime = 0;
    }
    if ((ch.currentFrameX > 4 || ch.currentFrameX < 2) && ch.jumptime == 0) {
        ch.currentFrameX = 2;
    }
}

static void gp_jump(CharacterObj& ch, const HudData& d) {
    if (ch.jumptime == 0) {
        ch.vel.y = 0;
    } else {
        if (ch.vel.y < 30.0f) ch.vel.y += 1.0f;
        ch.currentFrameX = 5;
        float maxAir = (float)(6 + d.level / 400);
        if (ch.vel.x > maxAir)  ch.vel.x = maxAir;
        if (ch.vel.x < -maxAir) ch.vel.x = -maxAir;
    }
}

static void gp_harc(CharacterObj& ch, PlayerState st, CombatObj& atk, const char* weapon, HudData& d) {
    if (!atk.active || (atk.clock == 0 && atk.reload == 0)) {
        atk.active = true;
        char wpath[64];
        StrBuf sb(wpath, sizeof(wpath));
        sb.add("GAME/Weapons/");
        sb.add(weapon);
        if (ch.currentFrameY == 0) {
            sb.add("1");
            atk.tex = tex_load(sb.c_str());
            if (str_eq(weapon, "knife")) {
                atk.dmg = 10; atk.vel.x = 20; atk.vel.y = 1;
            } else {
                atk.dmg = d.level * 10; atk.vel.x = 30; atk.vel.y = 0;
                d.magicAmount--;
            }
        } else {
            sb.add("2");
            atk.tex = tex_load(sb.c_str());
            if (str_eq(weapon, "knife")) {
                atk.dmg = 10; atk.vel.x = -20; atk.vel.y = 1;
            } else {
                atk.dmg = d.level * 10; atk.vel.x = -30; atk.vel.y = 0;
                d.magicAmount--;
            }
        }
        if (ch.pos.w == 50) {
            atk.pos.x = ch.hitbox.center_x() - ch.hitbox.w / 3;
            atk.pos.y = ch.hitbox.center_y() - ch.hitbox.h / 3;
        } else {
            atk.pos.x = ch.hitbox.center_x();
            atk.pos.y = ch.hitbox.center_y() - ch.hitbox.h / 2;
        }
        atk.pos.w = tex_w(atk.tex);
        atk.pos.h = tex_h(atk.tex);
        atk.clock = 1;
        atk.reload = 1;
    }

    if (atk.clock < 20 && atk.reload < 20) {
        if (st == PS_IDLE || st == PS_MOVING)       ch.currentFrameX = 7;
        else if (st == PS_JUMPING || st == PS_FALLING) ch.currentFrameX = 8;
        else if (st == PS_CROUCHING)                ch.currentFrameX = 9;
    }
}

static void gp_grass_move(const CharacterObj& ch) {
    for (int i = 0; i < g_gp.scCount; i++) {
        SceneryObj& x = g_gp.scenery[i];
        if (x.active && x.id == 'f') {
            if (ch.hitbox.intersects(x.pos) && x.pos.bottom() > ch.hitbox.center_y()) {
                if (ch.vel.x < 0)      x.tex = g_gp.texGrassLeft;
                else if (ch.vel.x > 0) x.tex = g_gp.texGrassRight;
            } else if (!g_gp.player.hitbox.intersects(x.pos) && g_gp.player2.active && !g_gp.player2.hitbox.intersects(x.pos)) {
                x.tex = g_gp.texGrass;
            } else if (!g_gp.player.hitbox.intersects(x.pos)) {
                x.tex = g_gp.texGrass;
            }
        }
    }
}

static void gp_update_bg(const CharacterObj& ch) {
    if (ch.lastDx == 0 && ch.lastDy == 0) return;
    for (int j = 1; j < 4; j++) {
        for (int i = 0; i < 5; i++) {
            BgLayerObj& l = g_gp.layer[j][i];
            if (l.active) {
                l.vel.x = (float)(-ch.lastDx);
                l.vel.y = (float)(-ch.lastDy);
                l.update();
            }
        }
    }
}

static void gp_define_levels() {
    int len = vfs_read("GAME/LEVELS/Definition.txt", g_fileBuf, sizeof(g_fileBuf) - 1);
    int ldb = 0;
    if (len > 0) {
        g_fileBuf[len] = 0;
        LineReader lr(g_fileBuf, len);
        char lvlName[64], setName[32];
        while (!lr.eof() && ldb < 42) {
            if (!lr.read_line(lvlName, sizeof(lvlName)) || !lvlName[0]) break;
            if (!lr.read_line(setName, sizeof(setName))) break;
            LevelDef& L = g_gp.levels[ldb];
            c_strcpy(L.set, sizeof(L.set), setName);
            StrBuf sb1(L.currentlevel, 64); sb1.add("GAME/LEVELS/"); sb1.add(lvlName); sb1.add(".txt");
            StrBuf sb2(L.platform, 64);     sb2.add("GAME/Definitions/"); sb2.add(setName); sb2.add("/Tile/platform");
            StrBuf sb3(L.platformfill, 64); sb3.add("GAME/Definitions/"); sb3.add(setName); sb3.add("/Tile/platform_fill");
            StrBuf sb4(L.block, 64);        sb4.add("GAME/Definitions/"); sb4.add(setName); sb4.add("/Tile/block");
            StrBuf sb5(L.trap, 64);         sb5.add("GAME/Definitions/"); sb5.add(setName); sb5.add("/Tile/trap");
            StrBuf sb6(L.bg0, 64);          sb6.add("GAME/Definitions/"); sb6.add(setName); sb6.add("/Background/bg0");
            StrBuf sb7(L.bg1, 64);          sb7.add("GAME/Definitions/"); sb7.add(setName); sb7.add("/Background/bg1");
            StrBuf sb8(L.bg2, 64);          sb8.add("GAME/Definitions/"); sb8.add(setName); sb8.add("/Background/bg2");
            StrBuf sb9(L.bg3, 64);          sb9.add("GAME/Definitions/"); sb9.add(setName); sb9.add("/Background/bg3");
            StrBuf sb10(L.bgm, 64);         sb10.add("GAME/Definitions/"); sb10.add(setName); sb10.add("/Bgm/bgm");
            ldb++;
        }
    }

    // Custom level 42
    char cset[32]; c_strcpy(cset, sizeof(cset), "set0");
    int clen = vfs_read("GAME/LEVELS/customlevel-Definition.txt", g_fileBuf, sizeof(g_fileBuf) - 1);
    if (clen > 0) {
        g_fileBuf[clen] = 0;
        LineReader lr(g_fileBuf, clen);
        char line[32];
        if (lr.read_line(line, sizeof(line)) && line[0]) c_strcpy(cset, sizeof(cset), line);
    }
    LevelDef& C = g_gp.levels[42];
    c_strcpy(C.set, sizeof(C.set), cset);
    c_strcpy(C.currentlevel, 64, "GAME/LEVELS/level42.txt");
    StrBuf sb2(C.platform, 64);     sb2.add("GAME/Definitions/"); sb2.add(cset); sb2.add("/Tile/platform");
    StrBuf sb3(C.platformfill, 64); sb3.add("GAME/Definitions/"); sb3.add(cset); sb3.add("/Tile/platform_fill");
    StrBuf sb4(C.block, 64);        sb4.add("GAME/Definitions/"); sb4.add(cset); sb4.add("/Tile/block");
    StrBuf sb5(C.trap, 64);         sb5.add("GAME/Definitions/"); sb5.add(cset); sb5.add("/Tile/trap");
    StrBuf sb6(C.bg0, 64);          sb6.add("GAME/Definitions/"); sb6.add(cset); sb6.add("/Background/bg0");
    StrBuf sb7(C.bg1, 64);          sb7.add("GAME/Definitions/"); sb7.add(cset); sb7.add("/Background/bg1");
    StrBuf sb8(C.bg2, 64);          sb8.add("GAME/Definitions/"); sb8.add(cset); sb8.add("/Background/bg2");
    StrBuf sb9(C.bg3, 64);          sb9.add("GAME/Definitions/"); sb9.add(cset); sb9.add("/Background/bg3");
    StrBuf sb10(C.bgm, 64);         sb10.add("GAME/Definitions/"); sb10.add(cset); sb10.add("/Bgm/bgm");
}

static void gp_round_right_platform(int j, int i, int& dbs, const char* platRightPath) {
    if (i > 1 && g_gp.tile[j][i - 1].active && g_gp.tile[j][i - 1].id == '1' && dbs > 1) {
        g_gp.tile[j][i - 1].tex = tex_load(platRightPath);
        g_gp.tile[j][i - 1].id = 'J';
        g_gp.scenery[dbs - 1].active = false;
    }
}

static void gp_save_game(const char* xy) {
    if (g_gp.data.hp == 0 && g_gp.player.active) {
        g_gp.state = PS_IDLE;
        g_gp.data.hp = 1;
        int rx = g_gp.player2.active ? (g_gp.player2.pos.x + g_gp.player.pos.w) : g_gp.player.pos.x;
        int ry = g_gp.player2.active ? g_gp.player2.pos.y : g_gp.player.pos.y;
        g_gp.player.tex = tex_load("GAME/CharacterSpriteSheets/sheet1");
        g_gp.player.pos = Rect(rx, ry, 50, 125);
        g_gp.player.currentFrameX = 0; g_gp.player.currentFrameY = 0;
        g_gp.player.vel = Vec2(0, 0); g_gp.player.col = Colors::White();
        g_gp.player.divH = 10; g_gp.player.divV = 2; g_gp.player.jumptime = 0;
    }
    if (g_gp.data2.hp == 0 && g_gp.player2.active) {
        g_gp.state2 = PS_IDLE;
        g_gp.data2.hp = 1;
        g_gp.player2.tex = tex_load("GAME/CharacterSpriteSheets/sheet2");
        g_gp.player2.pos = Rect(g_gp.player.pos.x + g_gp.player2.pos.w, g_gp.player.pos.y, 62, 125);
        g_gp.player2.currentFrameX = 0; g_gp.player2.currentFrameY = 0;
        g_gp.player2.vel = Vec2(0, 0); g_gp.player2.col = Colors::White();
        g_gp.player2.divH = 10; g_gp.player2.divV = 2; g_gp.player2.jumptime = 0;
    }

    char buf[1024];
    StrBuf sb(buf, sizeof(buf));
    sb.add_int_line(g_gp.displayNodes);
    sb.add_line(g_gp.set);
    sb.add_line(xy);
    sb.add_int_line(g_gp.player.pos.x);
    sb.add_int_line(g_gp.player.pos.y);
    sb.add_int_line(g_gp.data.magicAmount);
    if (g_gp.player2.active) {
        sb.add_int_line(g_gp.player2.pos.x);
        sb.add_int_line(g_gp.player2.pos.y);
        sb.add_int_line(g_gp.data2.magicAmount);
    } else {
        sb.add_int_line(0);
        sb.add_int_line(0);
        sb.add_int_line(0);
    }
    sb.add_int_line(g_gp.levelnow);
    sb.add_int_line(g_gp.data.level);
    sb.add_int_line(g_gp.data.maxhp);
    sb.add_int_line(g_gp.data.hp);
    sb.add_int_line(g_gp.data.maxxp);
    sb.add_int_line(g_gp.data.xp);
    sb.add_int_line(g_gp.data.time);
    sb.add_int_line(g_gp.data.dmg);
    sb.add_bool(g_gp.p2Connected); sb.add_char('\n');
    sb.add_int_line(g_gp.data2.level);
    sb.add_int_line(g_gp.data2.maxhp);
    sb.add_int_line(g_gp.data2.hp);
    sb.add_int_line(g_gp.data2.maxxp);
    sb.add_int_line(g_gp.data2.xp);
    sb.add_int_line(g_gp.data2.time);
    sb.add_int_line(g_gp.data2.dmg);
    vfs_write("DATA/Savedata.txt", sb.c_str(), sb.len);

    StrBuf bg(buf, sizeof(buf));
    for (int j = 1; j < 4; j++) {
        for (int i = 0; i < 5; i++) {
            if (g_gp.layer[j][i].active) {
                bg.add_int_line(g_gp.layer[j][i].rect.x);
                bg.add_int_line(g_gp.layer[j][i].rect.y);
            }
        }
    }
    vfs_write("DATA/Bgdata.txt", bg.c_str(), bg.len);
    g_gp.dataSaveTime++;
}

static void gp_load_level() {
    OptionsData opt;
    load_options(opt);
    g_gp.masterVolume = opt.masterVolume;

    read_enemy_file("GAME/ENEMY DATA/Mosquito.txt", g_gp.mosDmg, g_gp.mosXp, g_gp.mosHp);
    read_enemy_file("GAME/ENEMY DATA/Eagle.txt",    g_gp.eagDmg, g_gp.eagXp, g_gp.eagHp);
    read_enemy_file("GAME/ENEMY DATA/Gomi.txt",     g_gp.gomiDmg, g_gp.gomiXp, g_gp.gomiHp);
    read_enemy_file("GAME/ENEMY DATA/Tower.txt",    g_gp.towDmg, g_gp.towXp, g_gp.towHp);
    read_enemy_file("GAME/ENEMY DATA/Snake.txt",    g_gp.snaDmg, g_gp.snaXp, g_gp.snaHp);
    read_enemy_file("GAME/ENEMY DATA/Treant.txt",   g_gp.treDmg, g_gp.treXp, g_gp.treHp);
    read_enemy_file("GAME/ENEMY DATA/Stick.txt",    g_gp.stiDmg, g_gp.stiXp, g_gp.stiHp);
    read_enemy_file("GAME/ENEMY DATA/Ghost.txt",    g_gp.ghoDmg, g_gp.ghoXp, g_gp.ghoHp);
    if (g_gp.levelnow == 41) {
        int whp = 10000;
        read_enemy_file("GAME/ENEMY DATA/WitchBoss.txt", g_gp.wdmg, g_gp.wxp, whp);
        g_gp.dataWitchBoss.maxhp = whp;
        g_gp.dataWitchBoss.hp = whp;
    }

    if (g_gp.levelnow < 0) g_gp.levelnow = 0;
    if (g_gp.levelnow > 42) g_gp.levelnow = 42;
    const LevelDef& L = g_gp.levels[g_gp.levelnow];
    c_strcpy(g_gp.set, sizeof(g_gp.set), L.set);

    g_gp.state = PS_IDLE; g_gp.buff = PS_IDLE;
    g_gp.state2 = PS_IDLE; g_gp.buff2 = PS_IDLE;
    g_gp.slot1 = KEY_OWN_NONE;

    // Clear all level arrays
    memset(g_gp.tile, 0, sizeof(g_gp.tile));
    memset(g_gp.scenery, 0, sizeof(g_gp.scenery));
    memset(g_gp.enemy, 0, sizeof(g_gp.enemy));
    memset(g_gp.keys, 0, sizeof(g_gp.keys));
    memset(g_gp.enemyAttack, 0, sizeof(g_gp.enemyAttack));
    memset(g_gp.particles, 0, sizeof(g_gp.particles));
    for (int k = 0; k < 3; k++) g_gp.attack[k].clear();
    g_gp.witchBoss.clear();
    g_gp.bossDead = false;
    g_gp.bossDeadFirst = true;
    g_gp.jumpingBoss = false;
    g_gp.timeBoss = 0;
    g_gp.timeSummon = 0;
    g_gp.enemyAttackUpdatable = false;
    g_gp.counterx = 0;

    char platLeftPath[80], platRightPath[80];
    StrBuf pl(platLeftPath, sizeof(platLeftPath));  pl.add(L.platform);  pl.add("_left");
    StrBuf pr(platRightPath, sizeof(platRightPath)); pr.add(L.platform); pr.add("_right");

    int tPlat      = tex_load(L.platform);
    int tPlatLeft  = tex_load(platLeftPath);
    int tPlatFill  = tex_load(L.platformfill);
    int tBlock     = tex_load(L.block);
    int tBouncer   = tex_load("GAME/Definitions/global/Tiles/bouncer");
    int tTrap      = tex_load("GAME/Definitions/global/Tiles/trap");
    int tSpikes    = tex_load("GAME/Definitions/global/Tiles/spikes");
    int tFinish    = tex_load("GAME/InteractObject/finish_0");
    int tToMap     = tex_load("GAME/InteractObject/tomap");
    int tDeath     = tex_load("GAME/Definitions/global/Tiles/deathzone");
    int tRedGate   = tex_load("GAME/Definitions/global/Tiles/redgate");
    int tBlueGate  = tex_load("GAME/Definitions/global/Tiles/bluegate");
    int tRedSmall  = tex_load("GAME/Definitions/global/Tiles/redsmall");
    int tBlueSmall = tex_load("GAME/Definitions/global/Tiles/bluesmall");
    int tDropzone  = tex_load("GAME/Definitions/global/Tiles/dropzone");
    int tSave      = tex_load("GAME/InteractObject/savepoint");
    int tRock0     = tex_load("GAME/Definitions/global/Scenery/rock_0");
    int tRock1     = tex_load("GAME/Definitions/global/Scenery/rock_1");
    int tTree0     = tex_load("GAME/Definitions/global/Scenery/tree_0");
    int tTree1     = tex_load("GAME/Definitions/global/Scenery/tree_1");
    int tHouse0    = tex_load("GAME/Definitions/global/Scenery/house_0");
    int tXp        = tex_load("GAME/Pickup/xp");
    int tRedKey    = tex_load("GAME/Pickup/redkey");
    int tBlueKey   = tex_load("GAME/Pickup/bluekey");
    int tHp        = tex_load("GAME/Pickup/hppickup");
    int tMagic     = tex_load("GAME/Pickup/magicpickup");
    int tParticle  = tex_load("GAME/Effect/gameparticle");

    int dbs = 0, dbk = 0, dbtower = 0, particlenodes = 0;
    g_gp.dbe = 0;
    g_gp.sCols = 0;

    int flen = vfs_read(L.currentlevel, g_fileBuf, sizeof(g_fileBuf) - 1);
    if (flen > 0) {
        g_fileBuf[flen] = 0;
        LineReader lr(g_fileBuf, flen);
        char line[512];
        int j = 0;
        while (!lr.eof() && j < MAX_ROWS) {
            lr.read_line(line, sizeof(line));
            int lineLen = c_strlen(line);
            if (lineLen > g_gp.sCols) g_gp.sCols = lineLen;
            if (g_gp.sCols > MAX_COLS) g_gp.sCols = MAX_COLS;

            for (int i = 0; i < lineLen && i < MAX_COLS; i++) {
                char r = line[i];
                switch (r) {
                    case 'Q': {
                        g_gp.player.clear();
                        g_gp.player.active = true;
                        g_gp.player.tex = tex_load("GAME/CharacterSpriteSheets/sheet1");
                        g_gp.player.pos = Rect(i * 100, j * 100, 50, 125);
                        g_gp.player.col = Colors::White();
                        g_gp.player.divH = 10; g_gp.player.divV = 2;
                        if (g_gp.p2Connected) {
                            g_gp.player2.clear();
                            g_gp.player2.active = true;
                            g_gp.player2.tex = tex_load("GAME/CharacterSpriteSheets/sheet2");
                            g_gp.player2.pos = Rect((i + 1) * 100, j * 100, 62, 125);
                            g_gp.player2.col = Colors::White();
                            g_gp.player2.divH = 10; g_gp.player2.divV = 2;
                            g_gp.p2OnLevel = true;
                        }
                        break;
                    }
                    case '1': {
                        TileObj& t = g_gp.tile[j][i];
                        t.active = true; t.tex = tPlat;
                        t.pos = Rect(i * 100 - 10, j * 100 - 10, 120, 120);
                        t.id = '1'; t.src = Rect(); t.currentFrame = 0; t.anima = 0;

                        bool leftIsNotPlat = (i > 1) && (!g_gp.tile[j][i - 1].active ||
                            (g_gp.tile[j][i - 1].id != '1' && g_gp.tile[j][i - 1].id != 'B' && g_gp.tile[j][i - 1].id != 'J'));
                        if (leftIsNotPlat) {
                            t.tex = tPlatLeft;
                            t.id = 'B';
                        } else if (dbs < MAX_SCENERY) {
                            g_gp.scenery[dbs].active = true;
                            g_gp.scenery[dbs].tex = g_gp.texGrass;
                            g_gp.scenery[dbs].pos = Rect(i * 100, (j - 1) * 100 - 5, 100, 100);
                            g_gp.scenery[dbs].id = 'f';
                            dbs++;
                        }
                        break;
                    }
                    case '2': {
                        TileObj& t = g_gp.tile[j][i];
                        t.active = true; t.tex = tPlatFill;
                        t.pos = Rect(i * 100 - 25, j * 100 - 25, 150, 150);
                        t.id = '2'; t.src = Rect();
                        gp_round_right_platform(j, i, dbs, platRightPath);
                        break;
                    }
                    case '3': {
                        TileObj& t = g_gp.tile[j][i];
                        t.active = true; t.tex = tBlock;
                        t.pos = Rect(i * 100 - 10, j * 100 - 10, 120, 120);
                        t.id = '3'; t.src = Rect();
                        if (j > 0 && (!g_gp.tile[j - 1][i].active || g_gp.tile[j - 1][i].id != '3') && dbs < MAX_SCENERY) {
                            g_gp.scenery[dbs].active = true;
                            g_gp.scenery[dbs].tex = g_gp.texGrain;
                            g_gp.scenery[dbs].pos = Rect(i * 100, (j - 1) * 100 - 5, 100, 100);
                            g_gp.scenery[dbs].id = 'b';
                            dbs++;
                        }
                        gp_round_right_platform(j, i, dbs, platRightPath);
                        break;
                    }
                    case 'O': {
                        TileObj& t = g_gp.tile[j][i];
                        t.active = true; t.tex = tBouncer;
                        t.pos = Rect(i * 100, j * 100 - 5, 100, 100); t.id = 'O';
                        gp_round_right_platform(j, i, dbs, platRightPath);
                        break;
                    }
                    case '#': {
                        TileObj& t = g_gp.tile[j][i];
                        t.active = true; t.tex = tTrap;
                        t.pos = Rect(i * 100, j * 100, 100, 100); t.id = '#';
                        if (g_gp.dbe < MAX_ENEMIES) {
                            CharacterObj& e = g_gp.enemy[g_gp.dbe++];
                            e.clear(); e.active = true; e.tex = tSpikes;
                            e.pos = Rect(i * 100, j * 100 - 100, 100, 100);
                            e.col = Colors::White(); e.divH = 1; e.divV = 1; e.def = '#';
                            e.timing1 = 0; e.timing2 = 60;
                        }
                        gp_round_right_platform(j, i, dbs, platRightPath);
                        break;
                    }
                    case 'E': {
                        TileObj& t = g_gp.tile[j][i];
                        t.active = true; t.tex = tFinish;
                        t.pos = Rect(i * 100, j * 100, 100, 100); t.id = 'E';
                        gp_round_right_platform(j, i, dbs, platRightPath);
                        break;
                    }
                    case 'P': {
                        TileObj& t = g_gp.tile[j][i];
                        t.active = true; t.tex = tToMap;
                        t.pos = Rect(i * 100, j * 100, 100, 100); t.id = 'P';
                        gp_round_right_platform(j, i, dbs, platRightPath);
                        break;
                    }
                    case 'x': {
                        TileObj& t = g_gp.tile[j][i];
                        t.active = true; t.tex = tDeath;
                        t.pos = Rect(i * 100, j * 100, 100, 540); t.id = 'x';
                        gp_round_right_platform(j, i, dbs, platRightPath);
                        break;
                    }
                    case 'A': {
                        TileObj& t = g_gp.tile[j][i];
                        t.active = true; t.tex = tRedGate;
                        t.pos = Rect(i * 100, j * 100, 100, 6000); t.id = 'A';
                        gp_round_right_platform(j, i, dbs, platRightPath);
                        break;
                    }
                    case 'K': {
                        TileObj& t = g_gp.tile[j][i];
                        t.active = true; t.tex = tBlueGate;
                        t.pos = Rect(i * 100, j * 100, 100, 6000); t.id = 'K';
                        gp_round_right_platform(j, i, dbs, platRightPath);
                        break;
                    }
                    case '8': {
                        TileObj& t = g_gp.tile[j][i];
                        t.active = true; t.tex = tRedSmall;
                        t.pos = Rect(i * 100, j * 100, 100, 100); t.id = '8';
                        gp_round_right_platform(j, i, dbs, platRightPath);
                        break;
                    }
                    case '9': {
                        TileObj& t = g_gp.tile[j][i];
                        t.active = true; t.tex = tBlueSmall;
                        t.pos = Rect(i * 100, j * 100, 100, 100); t.id = '9';
                        gp_round_right_platform(j, i, dbs, platRightPath);
                        break;
                    }
                    case 'X': {
                        TileObj& t = g_gp.tile[j][i];
                        t.active = true; t.tex = tDropzone;
                        t.pos = Rect(i * 100 + 40, j * 100, 10, 6000); t.id = 'X';
                        gp_round_right_platform(j, i, dbs, platRightPath);
                        break;
                    }
                    case 'S': {
                        TileObj& t = g_gp.tile[j][i];
                        t.active = true; t.tex = tSave;
                        t.pos = Rect(i * 100, j * 100, 100, 100); t.id = 'S';
                        gp_round_right_platform(j, i, dbs, platRightPath);
                        break;
                    }
                    case 'R': {
                        TileObj& t = g_gp.tile[j][i];
                        t.active = true; t.tex = tRock0;
                        t.pos = Rect(i * 100, j * 100 - 5, 100, 100); t.id = 0; // non-collidable scenery
                        gp_round_right_platform(j, i, dbs, platRightPath);
                        break;
                    }
                    case 'r': {
                        TileObj& t = g_gp.tile[j][i];
                        t.active = true; t.tex = tRock1;
                        t.pos = Rect(i * 100, j * 100 - 5, 100, 100); t.id = 0;
                        gp_round_right_platform(j, i, dbs, platRightPath);
                        break;
                    }
                    case 't': {
                        TileObj& t = g_gp.tile[j][i];
                        t.active = true; t.tex = tTree0;
                        t.pos = Rect(i * 100, j * 100 - 5, 100, 200); t.id = 0;
                        gp_round_right_platform(j, i, dbs, platRightPath);
                        particlenodes++;
                        if (particlenodes < 100) {
                            for (int p = 0; p < 8; p++) {
                                ParticleObj& po = g_gp.particles[particlenodes][p];
                                po.active = true; po.tex = tParticle;
                                po.originX = t.pos.center_x();
                                po.originY = t.pos.center_y() - t.pos.h / 4;
                                po.col = Colors::Yellow();
                                po.size = g_rng.next(10, 40);
                                po.pos = Rect(g_rng.next(po.originX - 30, po.originX + 30),
                                              g_rng.next(po.originY - 30, po.originY + 30), po.size, po.size);
                                po.vel = Vec2((float)g_rng.next(-1, 1), (float)g_rng.next(-1, 1));
                            }
                        }
                        break;
                    }
                    case 'T': {
                        TileObj& t = g_gp.tile[j][i];
                        t.active = true; t.tex = tTree1;
                        t.pos = Rect(i * 100, j * 100 + 10, 400, 500); t.id = 0;
                        gp_round_right_platform(j, i, dbs, platRightPath);
                        particlenodes++;
                        if (particlenodes < 100) {
                            for (int p = 0; p < 12; p++) {
                                ParticleObj& po = g_gp.particles[particlenodes][p];
                                po.active = true; po.tex = tParticle;
                                po.originX = t.pos.center_x();
                                po.originY = t.pos.center_y() - t.pos.h / 4;
                                po.col = Colors::Yellow();
                                po.size = g_rng.next(10, 40);
                                po.pos = Rect(g_rng.next(po.originX - 30, po.originX + 30),
                                              g_rng.next(po.originY - 30, po.originY + 30), po.size, po.size);
                                po.vel = Vec2((float)g_rng.next(-1, 1), (float)g_rng.next(-1, 1));
                            }
                        }
                        break;
                    }
                    case 'u': {
                        TileObj& t = g_gp.tile[j][i];
                        t.active = true; t.tex = tHouse0;
                        t.pos = Rect(i * 100, j * 100 - 5, 200, 300); t.id = 0;
                        gp_round_right_platform(j, i, dbs, platRightPath);
                        break;
                    }
                    case '*': {
                        TileObj& t = g_gp.tile[j][i];
                        t.active = true; t.tex = tXp;
                        t.pos = Rect(i * 100, j * 100, 100, 100); t.id = '*';
                        t.src = Rect(0, 0, 100, 100);
                        gp_round_right_platform(j, i, dbs, platRightPath);
                        break;
                    }
                    case '+': {
                        if (dbk < 10) {
                            KeyObj& k = g_gp.keys[dbk++];
                            k.active = true; k.tex = tRedKey;
                            k.pos = Rect(i * 100, j * 100, 100, 100);
                            k.origin = k.pos; k.currentFrame = 0; k.def = '+';
                        }
                        gp_round_right_platform(j, i, dbs, platRightPath);
                        break;
                    }
                    case '-': {
                        if (dbk < 10) {
                            KeyObj& k = g_gp.keys[dbk++];
                            k.active = true; k.tex = tBlueKey;
                            k.pos = Rect(i * 100, j * 100, 100, 100);
                            k.origin = k.pos; k.currentFrame = 0; k.def = '-';
                        }
                        gp_round_right_platform(j, i, dbs, platRightPath);
                        break;
                    }
                    case 'H': {
                        TileObj& t = g_gp.tile[j][i];
                        t.active = true; t.tex = tHp;
                        t.pos = Rect(i * 100 + 50, j * 100 + 45, 50, 50); t.id = 'H';
                        t.src = Rect(0, 0, 100, 100);
                        gp_round_right_platform(j, i, dbs, platRightPath);
                        break;
                    }
                    case 'M': {
                        TileObj& t = g_gp.tile[j][i];
                        t.active = true; t.tex = tMagic;
                        t.pos = Rect(i * 100 + 50, j * 100 + 45, 50, 50); t.id = 'M';
                        t.src = Rect(0, 0, 100, 100);
                        gp_round_right_platform(j, i, dbs, platRightPath);
                        break;
                    }
                    case 'f': {
                        if (g_gp.dbe < MAX_ENEMIES) {
                            CharacterObj& e = g_gp.enemy[g_gp.dbe++];
                            e.clear(); e.active = true; e.tex = tex_load("GAME/Enemy/fly");
                            e.pos = Rect(i * 100, j * 100, 90, 60); e.col = Colors::White();
                            e.divH = 2; e.divV = 2; e.def = 'f'; e.timing2 = 5;
                            e.damage = (g_gp.levelnow + 1) * g_gp.mosDmg;
                            e.xp     = (g_gp.levelnow + 1) * g_gp.mosXp;
                            e.hp     = (g_gp.levelnow + 1) * g_gp.mosHp;
                        }
                        gp_round_right_platform(j, i, dbs, platRightPath);
                        break;
                    }
                    case 'a': {
                        if (g_gp.dbe < MAX_ENEMIES) {
                            CharacterObj& e = g_gp.enemy[g_gp.dbe++];
                            e.clear(); e.active = true; e.tex = tex_load("GAME/Enemy/eagle");
                            e.pos = Rect(i * 100, j * 100, 100, 100); e.col = Colors::White();
                            e.divH = 2; e.divV = 2; e.def = 'a'; e.timing2 = 5;
                            e.damage = (g_gp.levelnow + 1) * g_gp.eagDmg;
                            e.xp     = (g_gp.levelnow + 1) * g_gp.eagXp;
                            e.hp     = (g_gp.levelnow + 1) * g_gp.eagHp;
                        }
                        gp_round_right_platform(j, i, dbs, platRightPath);
                        break;
                    }
                    case 'h': {
                        if (g_gp.dbe < MAX_ENEMIES) {
                            CharacterObj& e = g_gp.enemy[g_gp.dbe++];
                            e.clear(); e.active = true; e.tex = tex_load("GAME/Enemy/ghost");
                            e.pos = Rect(i * 100, j * 100, 100, 100); e.col = Colors::White();
                            e.divH = 2; e.divV = 2; e.def = 'h'; e.timing2 = 10;
                            e.damage = (g_gp.levelnow + 1) * g_gp.ghoDmg;
                            e.xp     = (g_gp.levelnow + 1) * g_gp.ghoXp;
                            e.hp     = (g_gp.levelnow + 1) * g_gp.ghoHp;
                        }
                        gp_round_right_platform(j, i, dbs, platRightPath);
                        break;
                    }
                    case 'g': {
                        if (g_gp.dbe < MAX_ENEMIES) {
                            CharacterObj& e = g_gp.enemy[g_gp.dbe++];
                            e.clear(); e.active = true; e.tex = tex_load("GAME/Enemy/gomi");
                            e.pos = Rect(i * 100, j * 100 + 45, 50, 50); e.vel = Vec2(-3, 0);
                            e.col = Colors::White(); e.divH = 2; e.divV = 2; e.def = 'g'; e.timing2 = 15;
                            e.damage = (g_gp.levelnow + 1) * g_gp.gomiDmg;
                            e.xp     = (g_gp.levelnow + 1) * g_gp.gomiXp;
                            e.hp     = (g_gp.levelnow + 1) * g_gp.gomiHp;
                        }
                        gp_round_right_platform(j, i, dbs, platRightPath);
                        break;
                    }
                    case '<': {
                        if (g_gp.dbe < MAX_ENEMIES) {
                            CharacterObj& e = g_gp.enemy[g_gp.dbe++];
                            e.clear(); e.active = true; e.tex = tex_load("GAME/Enemy/tower");
                            e.pos = Rect(i * 100, j * 100 - 5, 100, 100);
                            e.col = Colors::White(); e.divH = 2; e.divV = 1; e.def = '<'; e.timing2 = 40;
                            e.damage = (g_gp.levelnow + 1) * g_gp.towDmg;
                            e.xp     = (g_gp.levelnow + 1) * g_gp.towXp;
                            e.hp     = (g_gp.levelnow + 1) * g_gp.towHp;
                            if (dbtower < 100) {
                                CombatObj& ea = g_gp.enemyAttack[dbtower++];
                                ea.clear(); ea.active = true;
                                ea.pos = Rect(e.pos.left() - 50, e.pos.top() + 20, 50, 20);
                                ea.origin = ea.pos;
                                ea.tex = tex_load("GAME/Weapons/projectile_tower");
                                ea.vel = Vec2(-1.0f, 0.0f);
                                ea.dmg = (g_gp.levelnow + 1) * g_gp.towDmg;
                            }
                        }
                        gp_round_right_platform(j, i, dbs, platRightPath);
                        break;
                    }
                    case 's': {
                        if (g_gp.dbe < MAX_ENEMIES) {
                            CharacterObj& e = g_gp.enemy[g_gp.dbe++];
                            e.clear(); e.active = true; e.tex = tex_load("GAME/Enemy/snake");
                            e.pos = Rect(i * 100, j * 100 - 7, 100, 100); e.vel = Vec2(-5, 0);
                            e.col = Colors::White(); e.divH = 2; e.divV = 2; e.def = 's'; e.timing2 = 15;
                            e.damage = (g_gp.levelnow + 1) * g_gp.snaDmg;
                            e.xp     = (g_gp.levelnow + 1) * g_gp.snaXp;
                            e.hp     = (g_gp.levelnow + 1) * g_gp.snaHp;
                        }
                        gp_round_right_platform(j, i, dbs, platRightPath);
                        break;
                    }
                    case 'e': {
                        if (g_gp.dbe < MAX_ENEMIES) {
                            CharacterObj& e = g_gp.enemy[g_gp.dbe++];
                            e.clear(); e.active = true; e.tex = tex_load("GAME/Enemy/treant");
                            e.pos = Rect(i * 100, j * 100 - 7, 100, 100); e.vel = Vec2(-2, 0);
                            e.col = Colors::White(); e.divH = 2; e.divV = 2; e.def = 'e'; e.timing2 = 15;
                            e.damage = (g_gp.levelnow + 1) * g_gp.treDmg;
                            e.xp     = (g_gp.levelnow + 1) * g_gp.treXp;
                            e.hp     = (g_gp.levelnow + 1) * g_gp.treHp;
                        }
                        gp_round_right_platform(j, i, dbs, platRightPath);
                        break;
                    }
                    case 'i': {
                        if (g_gp.dbe < MAX_ENEMIES) {
                            CharacterObj& e = g_gp.enemy[g_gp.dbe++];
                            e.clear(); e.active = true; e.tex = tex_load("GAME/Enemy/stick");
                            e.pos = Rect(i * 100, j * 100 - 7, 100, 100); e.vel = Vec2(-4, 0);
                            e.col = Colors::White(); e.divH = 2; e.divV = 2; e.def = 'i'; e.timing2 = 10;
                            e.damage = (g_gp.levelnow + 1) * g_gp.stiDmg;
                            e.xp     = (g_gp.levelnow + 1) * g_gp.stiXp;
                            e.hp     = (g_gp.levelnow + 1) * g_gp.stiHp;
                        }
                        gp_round_right_platform(j, i, dbs, platRightPath);
                        break;
                    }
                    case 'W': {
                        g_gp.witchBoss.clear();
                        g_gp.witchBoss.active = true;
                        g_gp.witchBoss.tex = tex_load("GAME/CharacterSpriteSheets/sheet2");
                        g_gp.witchBoss.pos = Rect(i * 100, j * 100, 62, 125);
                        g_gp.witchBoss.col = Colors::Yellow();
                        g_gp.witchBoss.divH = 10; g_gp.witchBoss.divV = 2;
                        g_gp.witchBoss.damage = g_gp.wdmg;
                        break;
                    }
                    default: {
                        gp_round_right_platform(j, i, dbs, platRightPath);
                        break;
                    }
                }
            }
            j++;
        }
    }
    g_gp.scCount = dbs;

    // Fallback spawn if level42 has no 'Q'
    if (!g_gp.player.active) {
        g_gp.player.clear();
        g_gp.player.active = true;
        g_gp.player.tex = tex_load("GAME/CharacterSpriteSheets/sheet1");
        g_gp.player.pos = Rect(200, 200, 50, 125);
        g_gp.player.col = Colors::White();
        g_gp.player.divH = 10; g_gp.player.divV = 2;
    }

    // Re-init attack slots
    g_gp.attack[0].active = true; g_gp.attack[0].tex = tex_load("GAME/Weapons/knife1");
    g_gp.attack[1].active = g_gp.p2OnLevel; g_gp.attack[1].tex = tex_load("GAME/Weapons/knife1");
    if (g_gp.levelnow == 41) {
        g_gp.attack[2].active = true; g_gp.attack[2].tex = tex_load("GAME/Weapons/magic1");
    }

    // Setup parallax background layers
    memset(g_gp.layer, 0, sizeof(g_gp.layer));
    int w = g_gp.kepszel, h = g_gp.kepmag;
    int tBg0 = tex_load(L.bg0), tBg1 = tex_load(L.bg1), tBg2 = tex_load(L.bg2), tBg3 = tex_load(L.bg3);
    int px = g_gp.player.pos.x, py = g_gp.player.pos.y;

    g_gp.layer[0][0].init(tBg0, Rect(0, 0, w, h));

    int h1 = 1500 * h / 720;
    g_gp.layer[1][0].init(tBg1, Rect(-px, -py + 300, w, h1));
    g_gp.layer[1][1].init(tBg1, Rect(g_gp.layer[1][0].rect.right(), -py + 300, w, h1));
    g_gp.layer[1][2].init(tBg1, Rect(g_gp.layer[1][1].rect.right(), -py + 300, w, h1));

    int h2 = 1333 * h / 720;
    g_gp.layer[2][0].init(tBg2, Rect(-px, -py + 300, w, h2));
    g_gp.layer[2][1].init(tBg2, Rect(g_gp.layer[2][0].rect.right(), -py + 300, w, h2));
    g_gp.layer[2][2].init(tBg2, Rect(g_gp.layer[2][1].rect.right(), -py + 300, w, h2));
    g_gp.layer[2][3].init(tBg2, Rect(g_gp.layer[2][2].rect.right(), -py + 300, w, h2));

    int h3 = 1500 * h / 720;
    g_gp.layer[3][0].init(tBg3, Rect(-px, -py + 300, w, h3));
    g_gp.layer[3][1].init(tBg3, Rect(g_gp.layer[3][0].rect.right(), -py + 300, w, h3));
    g_gp.layer[3][2].init(tBg3, Rect(g_gp.layer[3][1].rect.right(), -py + 300, w, h3));
    g_gp.layer[3][3].init(tBg3, Rect(g_gp.layer[3][2].rect.right(), -py + 300, w, h3));
    g_gp.layer[3][4].init(tBg3, Rect(g_gp.layer[3][3].rect.right(), -py + 300, w, h3));

    // Initial player hitbox & camera sync
    g_gp.player.update_player();
    g_gp.camera.update(g_gp.player.pos);
}

static bool gp_is_solid_tile(const TileObj& t, bool forY, Rect& outBox) {
    if (!t.active) return false;
    switch (t.id) {
        case '3':
            // Exact 100x100 grid collision box flush with top of visual block (prevents internal seam snagging)
            outBox = Rect(t.pos.x + 10, t.pos.y, 100, 100);
            return true;
        case '#':
            outBox = t.pos;
            return true;
        case '8':
            if (g_gp.slot1 != KEY_OWN_RED) { outBox = t.pos; return true; }
            return false;
        case '9':
            if (g_gp.slot1 != KEY_OWN_BLUE) { outBox = t.pos; return true; }
            return false;
        case 'A':
            if (!forY && g_gp.slot1 != KEY_OWN_RED) { outBox = t.pos; return true; }
            return false;
        case 'K':
            if (!forY && g_gp.slot1 != KEY_OWN_BLUE) { outBox = t.pos; return true; }
            return false;
        default:
            return false;
    }
}

static bool gp_is_oneway_tile(const TileObj& t) {
    return t.active && (t.id == '1' || t.id == 'B' || t.id == 'J');
}

// Axis-separated movement + collision (X then Y) with swept one-way platform landing
static void gp_move_and_collide(CharacterObj& ch, HudData& d, bool isPlayer) {
    if (!ch.active) return;

    int prevX = ch.pos.x;
    int prevY = ch.pos.y;
    int prevBottom = ch.pos.bottom();

    // Helper column range around character
    auto col_bounds = [](const Rect& r, int& c0, int& c1) {
        c0 = (r.left() / 100) - 2;
        c1 = (r.right() / 100) + 2;
        if (c0 < 0) c0 = 0;
        if (c1 >= g_gp.sCols) c1 = g_gp.sCols - 1;
    };

    // 1. Move & resolve X axis
    int dx = (int)ch.vel.x;
    if (dx != 0) {
        ch.pos.x += dx;
        int c0, c1;
        col_bounds(ch.pos, c0, c1);
        for (int j = 0; j < MAX_ROWS; j++) {
            for (int i = c0; i <= c1; i++) {
                Rect box;
                if (!gp_is_solid_tile(g_gp.tile[j][i], false, box)) continue;
                if (!ch.pos.intersects(box)) continue;
                if (dx > 0) {
                    ch.pos.x = box.left() - ch.pos.w;
                    ch.vel.x = 0;
                } else {
                    ch.pos.x = box.right();
                    ch.vel.x = 0;
                }
            }
        }
    }

    // 2. Move & resolve Y axis
    int dy = (int)ch.vel.y;
    ch.pos.y += dy;
    bool grounded = false;

    int c0, c1;
    col_bounds(ch.pos, c0, c1);

    // 2a. Solid tiles (blocks, traps, locked small gates)
    for (int j = 0; j < MAX_ROWS; j++) {
        for (int i = c0; i <= c1; i++) {
            Rect box;
            if (!gp_is_solid_tile(g_gp.tile[j][i], true, box)) continue;
            if (!ch.pos.intersects(box)) continue;
            if (dy >= 0) {
                ch.pos.y = box.top() - ch.pos.h;
                ch.vel.y = 0;
                grounded = true;
            } else {
                ch.pos.y = box.bottom();
                ch.vel.y = 0;
            }
        }
    }

    // 2b. One-way platforms (swept crossing prevents tunneling at high fall speed AND prevents side-snap)
    if (dy >= 0 && ch.vel.y >= 0.0f) {
        for (int j = 0; j < MAX_ROWS; j++) {
            for (int i = c0; i <= c1; i++) {
                const TileObj& t = g_gp.tile[j][i];
                if (!gp_is_oneway_tile(t)) continue;
                if (ch.pos.right() <= t.pos.left() || ch.pos.left() >= t.pos.right()) continue;
                if (prevBottom <= t.pos.top() + 8 && ch.pos.bottom() >= t.pos.top()) {
                    if (!grounded || (t.pos.top() - ch.pos.h) < ch.pos.y) {
                        ch.pos.y = t.pos.top() - ch.pos.h;
                        ch.vel.y = 0;
                        grounded = true;
                    }
                }
            }
        }
    }

    // 2c. Flush ground support probe (2px below feet when not rising)
    if (!grounded && ch.vel.y >= 0.0f) {
        Rect foot(ch.pos.x, ch.pos.bottom(), ch.pos.w, 2);
        for (int j = 0; j < MAX_ROWS && !grounded; j++) {
            for (int i = c0; i <= c1 && !grounded; i++) {
                const TileObj& t = g_gp.tile[j][i];
                if (!t.active) continue;
                Rect box;
                if (gp_is_solid_tile(t, true, box)) {
                    if (foot.intersects(box) && ch.pos.bottom() <= box.top() + 2) {
                        ch.pos.y = box.top() - ch.pos.h;
                        ch.vel.y = 0;
                        grounded = true;
                    }
                } else if (gp_is_oneway_tile(t)) {
                    if (ch.pos.right() > t.pos.left() && ch.pos.left() < t.pos.right() &&
                        ch.pos.bottom() >= t.pos.top() - 2 && ch.pos.bottom() <= t.pos.top() + 2) {
                        ch.pos.y = t.pos.top() - ch.pos.h;
                        ch.vel.y = 0;
                        grounded = true;
                    }
                }
            }
        }
    }

    ch.jumptime = grounded ? 0 : 1;
    if (grounded) {
        ch.coyoteTimer = 5;
    } else if (ch.coyoteTimer > 0) {
        ch.coyoteTimer--;
    }

    // 3. Triggers, bouncers, pickups, portals
    col_bounds(ch.pos, c0, c1);
    for (int j = 0; j < MAX_ROWS; j++) {
        for (int i = c0; i <= c1; i++) {
            TileObj& t = g_gp.tile[j][i];
            if (!t.active) continue;
            if (!ch.pos.intersects(t.pos)) continue;

            switch (t.id) {
                case 'O': {
                    if (ch.vel.y >= 0.0f) {
                        ch.vel.y = -40.0f;
                        ch.jumptime = 1;
                        ch.coyoteTimer = 0;
                    }
                    break;
                }
                case 'E': {
                    if (isPlayer && g_gp.state != PS_DEAD) {
                        char nextPath[64];
                        StrBuf sb(nextPath, sizeof(nextPath));
                        sb.add("GAME/LEVELS/level"); sb.add_int(g_gp.levelnow + 1); sb.add(".txt");
                        if (vfs_exists(sb.c_str()) && g_gp.levelnow + 1 < 43) {
                            g_gp.state = PS_COMPLETELEVEL;
                            g_gp.levelnow++;
                            gp_load_level();
                            return;
                        }
                    }
                    break;
                }
                case 'P': {
                    if (!isPlayer) break;
                    if (d.hp > 0) {
                        int targetNode = 0;
                        if (str_eq(g_gp.set, "set0")) targetNode = 3;
                        else if (str_eq(g_gp.set, "set1")) targetNode = 4;
                        else if (str_eq(g_gp.set, "set2")) targetNode = 6;
                        else if (str_eq(g_gp.set, "set3")) targetNode = 7;
                        else if (str_eq(g_gp.set, "set4")) targetNode = 8;
                        else if (str_eq(g_gp.set, "set5")) targetNode = 9;
                        else if (str_eq(g_gp.set, "set6")) targetNode = 11;
                        if (targetNode > 0) {
                            g_gp.displayNodes = (g_gp.displayNodesCompleted < targetNode) ? targetNode : g_gp.displayNodesCompleted;
                        }
                    }
                    gp_save_game(g_gp.completeSet);
                    c_strcpy(g_gp.completeSet, sizeof(g_gp.completeSet), g_gp.set);
                    return;
                }
                case 'x': {
                    d.hp = 0;
                    break;
                }
                case 'X': {
                    if (!isPlayer) break;
                    for (int k = 0; k < 10; k++) {
                        if (g_gp.keys[k].active) g_gp.keys[k].pos = g_gp.keys[k].origin;
                    }
                    g_gp.slot1 = KEY_OWN_NONE;
                    break;
                }
                case 'S': {
                    if (isPlayer && d.hp > 0) {
                        t.active = false;
                        c_strcpy(g_gp.completeSet, sizeof(g_gp.completeSet), " ");
                        gp_save_game(g_gp.completeSet);
                    }
                    break;
                }
                case '*': {
                    if (!isPlayer) break;
                    sfx_play(g_gp.sfxXp);
                    int gain = 1 * (g_gp.levelnow + 1);
                    d.xp += gain;
                    t.active = false;
                    g_gp.counterx = (g_gp.counterx < 9) ? (g_gp.counterx + 1) : 0;
                    gp_xp_text(ch, gain);
                    break;
                }
                case 'H': {
                    if (!isPlayer) break;
                    sfx_play(g_gp.sfxPotion);
                    int gain = 20 * (g_gp.levelnow + 1);
                    d.hp += gain;
                    if (d.hp > d.maxhp) d.hp = d.maxhp;
                    t.active = false;
                    char txt[32];
                    StrBuf sb(txt, sizeof(txt)); sb.add_int(gain); sb.add(" HP");
                    g_gp.floatingD1.spawn(g_gp.fontFloating, sb.c_str(),
                        Vec2((float)ch.hitbox.center_x(), (float)ch.hitbox.top()),
                        Vec2(0, -2), Colors::Aqua(), 1, 40);
                    break;
                }
                case 'M': {
                    if (!isPlayer) break;
                    sfx_play(g_gp.sfxMagic);
                    d.magicAmount++;
                    t.active = false;
                    g_gp.floatingD1.spawn(g_gp.fontFloating, "1 Magic",
                        Vec2((float)ch.hitbox.center_x(), (float)ch.hitbox.top()),
                        Vec2(0, -2), Colors::Blue(), 1, 40);
                    break;
                }
                default: break;
            }
        }
    }

    ch.lastDx = ch.pos.x - prevX;
    ch.lastDy = ch.pos.y - prevY;
    ch.sync_sprite_and_hitbox();
}

static void gp_stats_init() {
    OptionsData opt;
    load_options(opt);

    for (int i = 0; i < 13; i++) { g_gp.hudText[i][0] = 0; g_gp.setText[i][0] = 0; }
    char path[64];
    {
        StrBuf sb(path, sizeof(path));
        sb.add("LANG/Hud/"); sb.add(opt.language); sb.add(".txt");
        int len = vfs_read(sb.c_str(), g_fileBuf, sizeof(g_fileBuf) - 1);
        if (len > 0) {
            g_fileBuf[len] = 0;
            LineReader lr(g_fileBuf, len);
            int idx = 0;
            while (!lr.eof() && idx < 13) { lr.read_line(g_gp.hudText[idx++], 128); }
        }
    }
    {
        StrBuf sb(path, sizeof(path));
        sb.add("LANG/Map/"); sb.add(opt.language); sb.add(".txt");
        int len = vfs_read(sb.c_str(), g_fileBuf, sizeof(g_fileBuf) - 1);
        if (len > 0) {
            g_fileBuf[len] = 0;
            LineReader lr(g_fileBuf, len);
            int idx = 0;
            while (!lr.eof() && idx < 13) { lr.read_line(g_gp.setText[idx++], 128); }
        }
    }

    g_gp.data.init(1, 10, 10, 0, 10, 10000, 0);
    g_gp.data2.init(1, 10, 10, 0, 10, 10000, 0);
    g_gp.dataWitchBoss.init(0, 50000, 50000, 0, 0, 0, 500);
    int wd = 150, wx = 20000, whp = 10000;
    read_enemy_file("GAME/ENEMY DATA/WitchBoss.txt", wd, wx, whp);
    g_gp.dataWitchBoss.maxhp = whp;
    g_gp.dataWitchBoss.hp = whp;

    g_gp.fontHud       = font_load("GAME/Stats/StatsFont");
    g_gp.fontData      = font_load("GAME/Stats/data");
    g_gp.fontNumber    = font_load("GAME/Stats/numberfont");
    g_gp.fontIndicator = font_load("GAME/Stats/indicator");
    g_gp.fontOver      = font_load("GAME/Stats/overfont");
    g_gp.fontFloating  = font_load("GAME/GameFont/floatingfont");

    g_gp.texBg           = tex_load("GAME/Stats/Bg");
    g_gp.texBg2          = tex_load("GAME/Stats/Bg2");
    g_gp.texLevelupBg    = tex_load("GAME/Stats/LevelupBg");
    g_gp.texSetIndicator = tex_load("GAME/Stats/setindicator");
    g_gp.texOver         = tex_load("GAME/Stats/over");

    int w = g_gp.kepszel, h = g_gp.kepmag;
    g_gp.lupBg[0] = Rect(40 * w / 1280, 180 * w / 1280, 200, 150);
    g_gp.lupBg[1] = Rect(w - 220 * w / 1280, 180 * w / 1280, 200, 150);
    g_gp.lupBg[2] = Rect(50 * w / 1280, 300 * w / 1280, 350, 150);
    g_gp.lupBg[3] = Rect(w - 400 * w / 1280, 300 * w / 1280, 350, 150);

    int tBorder = tex_load("GAME/Stats/bar_border");
    int tLife   = tex_load("GAME/Stats/lifebar");
    int tXp     = tex_load("GAME/Stats/xpbar");
    g_gp.hpBar[0].init(tBorder, tLife, Rect(50, 45, 200, 25), Rect(50, 45, 200, 25));
    g_gp.hpBar[1].init(tBorder, tLife, Rect(50, 45, 200, 25), Rect(50, 45, 200, 25));
    g_gp.hpBar[2].init(tBorder, tLife, Rect(w / 2 - 200, 45, 400, 25), Rect(w / 2 - 200, 45, 400, 25));
    g_gp.xpBar[0].init(tBorder, tXp,   Rect(50, 80, 200, 25), Rect(50, 80, 0, 25));
    g_gp.xpBar[1].init(tBorder, tXp,   Rect(50, 80, 200, 25), Rect(50, 80, 0, 25));

    int tGp = tex_load("GAME/Effect/gameparticle");
    for (int i = 0; i < 20; i++) {
        ParticleObj& p = g_gp.hudBack[i];
        p.active = true; p.tex = tGp; p.originX = w / 2; p.originY = h - 80;
        p.col = Colors::MediumBlue();
        p.pos = Rect(g_rng.next(p.originX - 30, p.originX + 30), g_rng.next(p.originY - 30, p.originY + 30), 30, 30);
        p.vel = Vec2(0, 0);
    }
    for (int i = 0; i < 5; i++) {
        ParticleObj& p = g_gp.hudFore[i];
        p.active = true; p.tex = tGp; p.originX = w / 2; p.originY = h - 80;
        p.col = Colors::Purple();
        p.pos = Rect(g_rng.next(p.originX - 30, p.originX + 30), g_rng.next(p.originY - 30, p.originY + 30), 40, 40);
        p.vel = Vec2(0, 0);
    }

    g_gp.levelupTime = 0;
    g_gp.levelupTime2 = 0;
    g_gp.debugDataViewable = false;
    g_gp.debugKeyPressed = false;
    g_gp.statsFpsdiv = 0;
}

static void gp_stats_update() {
    if (g_input.key_down(KEY_BACK) && !g_gp.debugKeyPressed) {
        g_gp.debugKeyPressed = true;
        g_gp.debugDataViewable = !g_gp.debugDataViewable;
    } else if (!g_input.key_down(KEY_BACK)) {
        g_gp.debugKeyPressed = false;
    }

    // Count active tiles & scenery only if debug visible
    if (g_gp.debugDataViewable) {
        int dbt = 0, dbs = 0;
        for (int j = 0; j < MAX_ROWS; j++)
            for (int i = 0; i < g_gp.sCols; i++)
                if (g_gp.tile[j][i].active) dbt++;
        for (int i = 0; i < g_gp.scCount; i++)
            if (g_gp.scenery[i].active) dbs++;
        g_gp.dbtCount = dbt;
        g_gp.dbsCount = dbs;
    }

    // Player 1 levelup / leveldown
    if ((g_gp.data.xp >= g_gp.data.maxxp || g_input.key_down(KEY_L)) && g_gp.data.level < 999) {
        gp_levelup(g_gp.data);
        g_gp.levelupTime = 1;
    }
    if (g_input.key_down(KEY_K)) {
        gp_leveldown(g_gp.data);
    }
    if (g_gp.levelupTime > 0) g_gp.levelupTime++;
    if (g_gp.levelupTime >= 180) g_gp.levelupTime = 0;

    if (g_gp.data.maxhp > 0) g_gp.hpBar[0].posFill.w = (int)(200.0f / (float)g_gp.data.maxhp * (float)g_gp.data.hp);
    if (g_gp.data.maxxp > 0) g_gp.xpBar[0].posFill.w = (int)(200.0f / (float)g_gp.data.maxxp * (float)g_gp.data.xp);

    // Player 2
    if (g_gp.player2.active) {
        if ((g_gp.data2.xp >= g_gp.data2.maxxp || g_input.key_down(KEY_L)) && g_gp.data2.level < 999) {
            gp_levelup(g_gp.data2);
            g_gp.levelupTime2 = 1;
        }
        if (g_input.key_down(KEY_K)) {
            gp_leveldown(g_gp.data2);
        }
        if (g_gp.levelupTime2 > 0) g_gp.levelupTime2++;
        if (g_gp.levelupTime2 >= 180) g_gp.levelupTime2 = 0;

        if (g_gp.data2.maxhp > 0) g_gp.hpBar[1].posFill.w = (int)(200.0f / (float)g_gp.data2.maxhp * (float)g_gp.data2.hp);
        g_gp.hpBar[1].posBorder.x = g_gp.kepszel - g_gp.hpBar[1].posBorder.w - 60;
        g_gp.hpBar[1].posFill.x   = g_gp.hpBar[1].posBorder.x;

        if (g_gp.data2.maxxp > 0) g_gp.xpBar[1].posFill.w = (int)(200.0f / (float)g_gp.data2.maxxp * (float)g_gp.data2.xp);
        g_gp.xpBar[1].posBorder.x = g_gp.kepszel - g_gp.xpBar[1].posBorder.w - 60;
        g_gp.xpBar[1].posFill.x   = g_gp.xpBar[1].posBorder.x;
    }

    if (g_gp.witchBoss.active && g_gp.dataWitchBoss.maxhp > 0) {
        g_gp.hpBar[2].posFill.w = (int)(400.0f / (float)g_gp.dataWitchBoss.maxhp * (float)g_gp.dataWitchBoss.hp);
        if (g_gp.hpBar[2].posFill.w < 0) g_gp.hpBar[2].posFill.w = 0;
    }

    if (g_gp.data.time > 0) g_gp.data.time--;

    if (g_gp.statsFpsdiv == 0) {
        for (int i = 0; i < 20; i++) g_gp.hudBack[i].update_and_wander(g_rng);
        for (int i = 0; i < 5; i++)  g_gp.hudFore[i].update_and_wander(g_rng);
    }
    g_gp.statsFpsdiv = (g_gp.statsFpsdiv > 0) ? 0 : 1;
}

static const char* player_state_name(PlayerState s) {
    switch (s) {
        case PS_IDLE: return "Idle";
        case PS_MOVING: return "Moving";
        case PS_JUMPING: return "Jumping";
        case PS_FALLING: return "Falling";
        case PS_CROUCHING: return "Crouching";
        case PS_ATTACKING: return "Attacking";
        case PS_DEAD: return "Dead";
        case PS_UNDAMAGABLE: return "Undamagable";
        case PS_COMPLETELEVEL: return "CompleteLevel";
        case PS_COMPLETESET: return "Completeset";
        case PS_LOADINGSAVEGAME: return "LoadingSaveGame";
    }
    return "Idle";
}

static void gp_stats_draw() {
    g_render.reset_transform();
    int w = g_gp.kepszel, h = g_gp.kepmag;

    if (g_gp.data.time <= 0) {
        g_render.draw_sprite(g_gp.texOver, Rect(0, 0, w, h), Colors::White());
        float mw = font_measure_w(g_gp.fontHud, g_gp.hudText[10]);
        g_render.draw_text(g_gp.fontOver, g_gp.hudText[10], (float)w / 2.0f - mw / 2.0f, (float)(h / 2), Colors::White());
        return;
    }

    g_render.draw_sprite(g_gp.texBg, Rect(0, 0, w, h), Colors::White());
    if (g_gp.p2Connected) {
        g_render.draw_sprite(g_gp.texBg2, Rect(w - 200, 0, 200, 280), Colors::White());
    }

    // Player 1 stats
    g_gp.hpBar[0].draw(g_render);
    g_gp.xpBar[0].draw(g_render);
    char buf[1024];
    {
        StrBuf sb(buf, sizeof(buf));
        sb.add(g_gp.hudText[0]); sb.add("  "); sb.add_int(g_gp.data.level); sb.add("\n");
        sb.add(g_gp.hudText[1]); sb.add("        "); sb.add_int(g_gp.data.hp); sb.add("/"); sb.add_int(g_gp.data.maxhp); sb.add("\n");
        sb.add(g_gp.hudText[2]); sb.add("        "); sb.add_int(g_gp.data.xp); sb.add("/"); sb.add_int(g_gp.data.maxxp); sb.add("\n");
        g_render.draw_text(g_gp.fontHud, sb.c_str(), 10.0f, 10.0f, Colors::White());
    }
    {
        StrBuf sb(buf, sizeof(buf));
        sb.add(g_gp.hudText[3]); sb.add_int(g_gp.data.time / 60);
        Color tc = Colors::White();
        if (g_gp.data.time < 108000) tc = Colors::Red();
        else if (g_gp.data.time < 216000) tc = Colors::Yellow();
        g_render.draw_text(g_gp.fontHud, sb.c_str(), 10.0f, 110.0f, tc);
    }
    g_render.draw_text(g_gp.fontHud, g_gp.hudText[9], 10.0f, 140.0f, Colors::White());

    // Player 2 stats
    if (g_gp.p2Connected) {
        g_gp.hpBar[1].draw(g_render);
        g_gp.xpBar[1].draw(g_render);
        StrBuf sb(buf, sizeof(buf));
        sb.add(g_gp.hudText[0]); sb.add("  "); sb.add_int(g_gp.data2.level);
        g_render.draw_text(g_gp.fontHud, sb.c_str(), (float)(w - 190), 10.0f, Colors::White());

        sb.clear(); sb.add(g_gp.hudText[1]); sb.add("\n"); sb.add(g_gp.hudText[2]);
        g_render.draw_text(g_gp.fontHud, sb.c_str(), (float)(w - 50), 45.0f, Colors::White());

        sb.clear();
        sb.add_int(g_gp.data2.hp); sb.add("/"); sb.add_int(g_gp.data2.maxhp); sb.add("\n");
        sb.add_int(g_gp.data2.xp); sb.add("/"); sb.add_int(g_gp.data2.maxxp);
        g_render.draw_text(g_gp.fontHud, sb.c_str(), (float)(w - 180), 45.0f, Colors::White());
        g_render.draw_text(g_gp.fontHud, g_gp.hudText[9], (float)(w - 150), 110.0f, Colors::White());
    }

    // Boss bar
    if (g_gp.levelnow == 41 && g_gp.player.pos.x > 13500) {
        float bw = font_measure_w(g_gp.fontHud, g_gp.hudText[11]);
        g_render.draw_text(g_gp.fontHud, g_gp.hudText[11], (float)w / 2.0f - bw / 2.0f, 70.0f, Colors::Yellow());
        g_gp.hpBar[2].draw(g_render);
        if (g_gp.timeSummon > 0 && g_gp.timeSummon < 100) {
            float sw = font_measure_w(g_gp.fontHud, g_gp.hudText[12]);
            g_render.draw_text(g_gp.fontHud, g_gp.hudText[12], (float)w / 2.0f - sw / 2.0f, 100.0f, Colors::Orange());
        }
    }

    // Levelup screens
    if (g_gp.levelupTime > 0) {
        g_render.draw_sprite(g_gp.texLevelupBg, g_gp.lupBg[0], Colors::White());
        float w4 = font_measure_w(g_gp.fontHud, g_gp.hudText[4]);
        float h4 = font_measure_h(g_gp.fontHud, g_gp.hudText[4]);
        g_render.draw_text(g_gp.fontHud, g_gp.hudText[4],
                           (float)g_gp.lupBg[0].center_x() - w4 / 2.0f, (float)g_gp.lupBg[0].center_y() - h4, Colors::Yellow());
        StrBuf sb(buf, sizeof(buf)); sb.add(g_gp.hudText[5]); sb.add_int(g_gp.data.level);
        float w5 = font_measure_w(g_gp.fontHud, g_gp.hudText[5]);
        float h5 = font_measure_h(g_gp.fontHud, g_gp.hudText[5]);
        g_render.draw_text(g_gp.fontHud, sb.c_str(),
                           (float)g_gp.lupBg[0].center_x() - w5 / 2.0f, (float)g_gp.lupBg[0].center_y() + h5, Colors::Yellow());
    }
    if (g_gp.levelupTime2 > 0) {
        g_render.draw_sprite(g_gp.texLevelupBg, g_gp.lupBg[1], Colors::White());
        float w4 = font_measure_w(g_gp.fontHud, g_gp.hudText[4]);
        float h4 = font_measure_h(g_gp.fontHud, g_gp.hudText[4]);
        g_render.draw_text(g_gp.fontHud, g_gp.hudText[4],
                           (float)g_gp.lupBg[1].center_x() - w4 / 2.0f, (float)g_gp.lupBg[1].center_y() - h4, Colors::Yellow());
        StrBuf sb(buf, sizeof(buf)); sb.add(g_gp.hudText[5]); sb.add_int(g_gp.data2.level);
        float w5 = font_measure_w(g_gp.fontHud, g_gp.hudText[5]);
        float h5 = font_measure_h(g_gp.fontHud, g_gp.hudText[5]);
        g_render.draw_text(g_gp.fontHud, sb.c_str(),
                           (float)g_gp.lupBg[1].center_x() - w5 / 2.0f, (float)g_gp.lupBg[1].center_y() + h5, Colors::Yellow());
    }

    // Weapon 1 & 2 icons
    if (g_gp.attack[0].active) {
        char wp[64]; StrBuf sb(wp, sizeof(wp));
        sb.add("GAME/Weapons/"); sb.add(g_gp.weaponP1); sb.add("1");
        g_render.draw_sprite(tex_load(sb.c_str()), Rect(110, 145, 50, 20), Colors::White());
        if (str_eq(g_gp.weaponP1, "magic")) {
            StrBuf nb(buf, sizeof(buf)); nb.add_int(g_gp.data.magicAmount);
            g_render.draw_text(g_gp.fontNumber, nb.c_str(), 160.0f, 165.0f, Colors::BlueViolet());
        }
    }
    if (g_gp.player2.active && g_gp.attack[1].active) {
        char wp[64]; StrBuf sb(wp, sizeof(wp));
        sb.add("GAME/Weapons/"); sb.add(g_gp.weaponP2); sb.add("1");
        g_render.draw_sprite(tex_load(sb.c_str()), Rect(w - 60, 115, 50, 20), Colors::White());
        if (str_eq(g_gp.weaponP2, "magic")) {
            StrBuf nb(buf, sizeof(buf)); nb.add_int(g_gp.data2.magicAmount);
            g_render.draw_text(g_gp.fontNumber, nb.c_str(), (float)(w - 20), 165.0f, Colors::BlueViolet());
        }
    }

    // Death screens
    if (g_gp.state == PS_DEAD) {
        g_render.draw_sprite(g_gp.texLevelupBg, g_gp.lupBg[2], Colors::White());
        float w6 = font_measure_w(g_gp.fontHud, g_gp.hudText[6]);
        float h6 = font_measure_h(g_gp.fontHud, g_gp.hudText[6]);
        g_render.draw_text(g_gp.fontHud, g_gp.hudText[6],
                           (float)g_gp.lupBg[2].center_x() - w6 / 2.0f, (float)g_gp.lupBg[2].center_y() - h6, Colors::Red());
        float w7 = font_measure_w(g_gp.fontHud, g_gp.hudText[7]);
        float h7 = font_measure_h(g_gp.fontHud, g_gp.hudText[7]);
        g_render.draw_text(g_gp.fontHud, g_gp.hudText[7],
                           (float)g_gp.lupBg[2].center_x() - w7 / 2.0f, (float)g_gp.lupBg[2].center_y() + h7, Colors::Red());
    }
    if (g_gp.state2 == PS_DEAD) {
        g_render.draw_sprite(g_gp.texLevelupBg, g_gp.lupBg[3], Colors::White());
        float w6 = font_measure_w(g_gp.fontHud, g_gp.hudText[6]);
        float h6 = font_measure_h(g_gp.fontHud, g_gp.hudText[6]);
        g_render.draw_text(g_gp.fontHud, g_gp.hudText[6],
                           (float)g_gp.lupBg[3].center_x() - w6 / 2.0f, (float)g_gp.lupBg[3].center_y() - h6, Colors::Red());
        float w7 = font_measure_w(g_gp.fontHud, g_gp.hudText[7]);
        float h7 = font_measure_h(g_gp.fontHud, g_gp.hudText[7]);
        g_render.draw_text(g_gp.fontHud, g_gp.hudText[7],
                           (float)g_gp.lupBg[3].center_x() - w7 / 2.0f, (float)g_gp.lupBg[3].center_y() + h7, Colors::Red());
    }

    // Save indicator
    if (g_gp.dataSaveTime > 0) {
        float w8 = font_measure_w(g_gp.fontHud, g_gp.hudText[8]);
        g_render.draw_text(g_gp.fontHud, g_gp.hudText[8], (float)w / 2.0f - w8, 10.0f, Colors::Azure());
    }

    // Back HUD particles
    for (int i = 0; i < 20; i++) {
        if (g_gp.hudBack[i].active) g_render.draw_sprite(g_gp.hudBack[i].tex, g_gp.hudBack[i].pos, g_gp.hudBack[i].col);
    }

    // Set name indicator
    g_render.draw_sprite(g_gp.texSetIndicator, Rect(w / 2 - 115, h - 100, 230, 100), Colors::White());
    int setTextIdx = -1;
    if (str_eq(g_gp.set, "set0")) setTextIdx = 2;
    else if (str_eq(g_gp.set, "set1")) setTextIdx = 3;
    else if (str_eq(g_gp.set, "set2")) setTextIdx = 5;
    else if (str_eq(g_gp.set, "set3")) setTextIdx = 6;
    else if (str_eq(g_gp.set, "set4")) setTextIdx = 7;
    else if (str_eq(g_gp.set, "set5")) setTextIdx = 8;
    else if (str_eq(g_gp.set, "set6")) setTextIdx = 10;
    if (setTextIdx >= 0) {
        float iw = font_measure_w(g_gp.fontIndicator, g_gp.setText[setTextIdx]);
        g_render.draw_text(g_gp.fontIndicator, g_gp.setText[setTextIdx],
                           (float)w / 2.0f - iw / 2.0f, (float)(h - 50), Colors::LightBlue());
    }

    // Fore HUD particles
    for (int i = 0; i < 5; i++) {
        if (g_gp.hudFore[i].active) g_render.draw_sprite(g_gp.hudFore[i].tex, g_gp.hudFore[i].pos, g_gp.hudFore[i].col);
    }

    // Debug overlay
    if (g_gp.debugDataViewable) {
        StrBuf sb(buf, sizeof(buf));
        sb.add("Camera.Zoom: "); sb.add_float(g_gp.camera.zoom, 3); sb.add("\n");
        sb.add("screenwidth: "); sb.add_int(w); sb.add("\n");
        sb.add("player.pos.Center: "); sb.add_int(g_gp.player.pos.center_x()); sb.add(","); sb.add_int(g_gp.player.pos.y); sb.add("\n");
        sb.add("player.velocity.X: "); sb.add_float(g_gp.player.vel.x, 2); sb.add("\n");
        sb.add("player.velocity.Y: "); sb.add_float(g_gp.player.vel.y, 2); sb.add("\n");
        sb.add("playerstate: "); sb.add(player_state_name(g_gp.state)); sb.add("\n");
        sb.add("playerbuff: "); sb.add(player_state_name(g_gp.buff)); sb.add("\n");
        sb.add("Equip: "); sb.add(g_gp.weaponP1); sb.add("\n");
        sb.add("player.currentframe(X): "); sb.add_int(g_gp.player.currentFrameX); sb.add("\n");
        sb.add("player.currentframe(Y): "); sb.add_int(g_gp.player.currentFrameY); sb.add("\n");
        sb.add("player.jumptime: "); sb.add_int(g_gp.player.jumptime); sb.add("\n");
        sb.add("levelnumber: "); sb.add_int(g_gp.levelnow); sb.add("\n");
        sb.add("FrameRate: "); sb.add_int(g_fps); sb.add("\n");
        sb.add("Tiles: "); sb.add_int(g_gp.dbtCount); sb.add("/15000\n");
        sb.add("Scenery: "); sb.add_int(g_gp.dbsCount); sb.add("/15000\n");
        g_render.draw_text(g_gp.fontData, sb.c_str(), 5.0f, (float)(h - 365), Colors::White());
    }
}

} // anonymous namespace

// ============================================================
// Public Gameplay API
// ============================================================

void gameplay_enter() {
    memset(&g_gp, 0, sizeof(g_gp));
    g_gp.kepszel = g_viewW;
    g_gp.kepmag  = g_viewH;
    g_gp.camera.init(g_viewW, g_viewH);
    g_gp.timeLoadable = true;
    c_strcpy(g_gp.weaponP1, sizeof(g_gp.weaponP1), "knife");
    c_strcpy(g_gp.weaponP2, sizeof(g_gp.weaponP2), "knife");
    c_strcpy(g_gp.set, sizeof(g_gp.set), " ");
    c_strcpy(g_gp.completeSet, sizeof(g_gp.completeSet), " ");
    c_strcpy(g_gp.setPrevious, sizeof(g_gp.setPrevious), " ");
    g_gp.displayNodes = 2;
    g_gp.displayNodesCompleted = 2;

    gp_define_levels();
    gp_stats_init();

    g_gp.texHitbox     = tex_load("GAME/CharacterSpriteSheets/hitbox");
    g_gp.texGrassLeft  = tex_load("GAME/Definitions/global/Scenery/grass_2");
    g_gp.texGrassRight = tex_load("GAME/Definitions/global/Scenery/grass_1");
    g_gp.texGrass      = tex_load("GAME/Definitions/global/Scenery/grass");
    g_gp.texGrain      = tex_load("GAME/Definitions/global/Scenery/grain");

    int tBlood = tex_load("GAME/Effect/blood");
    g_gp.effectBlood[0].init(tBlood);
    g_gp.effectBlood[1].init(tBlood);

    g_gp.sfxDeath[0] = sfx_load("SOUNDEFFECT/death0");
    g_gp.sfxDeath[1] = sfx_load("SOUNDEFFECT/death1");
    g_gp.sfxLaugh0   = sfx_load("SOUNDEFFECT/laugh0");
    g_gp.sfxThrow[0] = sfx_load("SOUNDEFFECT/throw0");
    g_gp.sfxThrow[1] = sfx_load("SOUNDEFFECT/throw1");
    g_gp.sfxDamaged0 = sfx_load("SOUNDEFFECT/damaged0");
    g_gp.sfxPotion   = sfx_load("SOUNDEFFECT/potion");
    g_gp.sfxMagic    = sfx_load("SOUNDEFFECT/magic");
    g_gp.sfxXp       = sfx_load("SOUNDEFFECT/xp");
    g_gp.sfxHapci    = sfx_load("SOUNDEFFECT/hapci");

    gp_load_level();
    pause_init();
    js_set_cursor_visible(0);
}

void gameplay_load_game() {
    int len = vfs_read("DATA/Savedata.txt", g_fileBuf, sizeof(g_fileBuf) - 1);
    if (len <= 0) { gp_load_level(); return; }
    g_fileBuf[len] = 0;

    int p1x = 0, p1y = 0, p1m = 0, p2x = 0, p2y = 0, p2m = 0;
    {
        LineReader lr(g_fileBuf, len);
        char line[64];
        if (lr.read_line(line, 64)) { g_gp.displayNodesCompleted = parse_int(line, 2); g_gp.displayNodes = g_gp.displayNodesCompleted; }
        lr.read_line(line, 64); // set
        lr.read_line(line, 64); // xy
        if (lr.read_line(line, 64)) p1x = parse_int(line);
        if (lr.read_line(line, 64)) p1y = parse_int(line);
        if (lr.read_line(line, 64)) p1m = parse_int(line);
        if (lr.read_line(line, 64)) p2x = parse_int(line);
        if (lr.read_line(line, 64)) p2y = parse_int(line);
        if (lr.read_line(line, 64)) p2m = parse_int(line);
        if (lr.read_line(line, 64)) g_gp.levelnow = parse_int(line);
        if (lr.read_line(line, 64)) g_gp.data.level = parse_int(line, 1);
        if (lr.read_line(line, 64)) g_gp.data.maxhp = parse_int(line, 10);
        if (lr.read_line(line, 64)) g_gp.data.hp    = parse_int(line, 10);
        if (lr.read_line(line, 64)) g_gp.data.maxxp = parse_int(line, 10);
        if (lr.read_line(line, 64)) g_gp.data.xp    = parse_int(line, 0);
        if (lr.read_line(line, 64)) { if (g_gp.timeLoadable) g_gp.data.time = parse_int(line, 597600); }
        if (lr.read_line(line, 64)) g_gp.data.dmg   = parse_int(line, 0);
        if (lr.read_line(line, 64)) g_gp.p2Connected = parse_bool(line);
        if (g_gp.p2Connected) {
            if (lr.read_line(line, 64)) g_gp.data2.level = parse_int(line, 1);
            if (lr.read_line(line, 64)) g_gp.data2.maxhp = parse_int(line, 10);
            if (lr.read_line(line, 64)) g_gp.data2.hp    = parse_int(line, 10);
            if (lr.read_line(line, 64)) g_gp.data2.maxxp = parse_int(line, 10);
            if (lr.read_line(line, 64)) g_gp.data2.xp    = parse_int(line, 0);
            if (lr.read_line(line, 64)) { if (g_gp.timeLoadable) g_gp.data2.time = parse_int(line, 0); }
            if (lr.read_line(line, 64)) g_gp.data2.dmg   = parse_int(line, 0);
        }
    }

    g_gp.state = PS_LOADINGSAVEGAME;
    gp_load_level();

    g_gp.player.pos.x = p1x;
    g_gp.player.pos.y = p1y;
    g_gp.data.magicAmount = p1m;
    if (g_gp.player2.active) {
        g_gp.player2.pos.x = p2x;
        g_gp.player2.pos.y = p2y;
        g_gp.data2.magicAmount = p2m;
    }

    int bglen = vfs_read("DATA/Bgdata.txt", g_fileBuf, sizeof(g_fileBuf) - 1);
    if (bglen > 0) {
        g_fileBuf[bglen] = 0;
        LineReader lr(g_fileBuf, bglen);
        char line[64];
        for (int j = 1; j < 4; j++) {
            for (int i = 0; i < 5; i++) {
                if (g_gp.layer[j][i].active) {
                    if (lr.read_line(line, 64)) g_gp.layer[j][i].rect.x = parse_int(line);
                    if (lr.read_line(line, 64)) g_gp.layer[j][i].rect.y = parse_int(line);
                }
            }
        }
    }
    g_gp.player.update_player();
    g_gp.camera.update(g_gp.player.pos);
}

void gameplay_load_stats_only(int newLevel) {
    g_gp.levelnow = newLevel;
    int p1m = 0, p2m = 0;
    int len = vfs_read("DATA/Savedata.txt", g_fileBuf, sizeof(g_fileBuf) - 1);
    if (len > 0) {
        g_fileBuf[len] = 0;
        LineReader lr(g_fileBuf, len);
        char line[64];
        if (lr.read_line(line, 64)) { g_gp.displayNodesCompleted = parse_int(line, 2); g_gp.displayNodes = g_gp.displayNodesCompleted; }
        lr.read_line(line, 64);
        lr.read_line(line, 64);
        lr.read_line(line, 64);
        lr.read_line(line, 64);
        if (lr.read_line(line, 64)) p1m = parse_int(line, 0);
        lr.read_line(line, 64);
        lr.read_line(line, 64);
        if (lr.read_line(line, 64)) p2m = parse_int(line, 0);
        lr.read_line(line, 64); // levelnow skipped
        if (lr.read_line(line, 64)) g_gp.data.level = parse_int(line, 1);
        if (lr.read_line(line, 64)) g_gp.data.maxhp = parse_int(line, 10);
        if (lr.read_line(line, 64)) g_gp.data.hp    = parse_int(line, 10);
        if (lr.read_line(line, 64)) g_gp.data.maxxp = parse_int(line, 10);
        if (lr.read_line(line, 64)) g_gp.data.xp    = parse_int(line, 0);
        if (lr.read_line(line, 64)) g_gp.data.time  = parse_int(line, 597600);
        if (lr.read_line(line, 64)) g_gp.data.dmg   = parse_int(line, 0);
        if (lr.read_line(line, 64)) g_gp.p2Connected = parse_bool(line);
        if (g_gp.p2Connected) {
            if (lr.read_line(line, 64)) g_gp.data2.level = parse_int(line, 1);
            if (lr.read_line(line, 64)) g_gp.data2.maxhp = parse_int(line, 10);
            if (lr.read_line(line, 64)) g_gp.data2.hp    = parse_int(line, 10);
            if (lr.read_line(line, 64)) g_gp.data2.maxxp = parse_int(line, 10);
            if (lr.read_line(line, 64)) g_gp.data2.xp    = parse_int(line, 0);
            if (lr.read_line(line, 64)) g_gp.data2.time  = parse_int(line, 0);
            if (lr.read_line(line, 64)) g_gp.data2.dmg   = parse_int(line, 0);
        }
        // Guard against corrupt/empty initial Savedata.txt (original Savedata.txt had 0s)
        if (g_gp.data.level <= 0) g_gp.data.level = 1;
        if (g_gp.data.maxhp <= 0) { g_gp.data.maxhp = 10; g_gp.data.hp = 10; }
        if (g_gp.data.maxxp <= 0) g_gp.data.maxxp = 10;
        if (g_gp.data.time <= 0)  g_gp.data.time = 597600;
    }

    g_gp.state = PS_LOADINGSAVEGAME;
    gp_load_level();
    g_gp.data.magicAmount = p1m;
    if (g_gp.player2.active) g_gp.data2.magicAmount = p2m;
}

void gameplay_save_from_pause() {
    gp_save_game(g_gp.set);
}

bool gameplay_is_player_alive() {
    return g_gp.data.hp > 0;
}

bool gameplay_completed_set() {
    return !str_eq(g_gp.set, " ") && str_eq(g_gp.set, g_gp.completeSet);
}

void gameplay_update() {
    gp_stats_update();
    if (g_gp.data.time <= 0) return;

    // BGM loader
    if (!str_eq(g_gp.setPrevious, g_gp.set)) {
        bgm_play(g_gp.levels[g_gp.levelnow].bgm, g_gp.masterVolume);
        c_strcpy(g_gp.setPrevious, sizeof(g_gp.setPrevious), g_gp.set);
    }

    // Save banner timer
    if (g_gp.dataSaveTime > 0) {
        g_gp.dataSaveTime++;
        if (g_gp.dataSaveTime >= 100) g_gp.dataSaveTime = 0;
    }

    // Key pickup follow for P1
    for (int k = 0; k < 10; k++) {
        KeyObj& x = g_gp.keys[k];
        if (!x.active) continue;
        if (g_gp.player.hitbox.intersects(x.pos)) {
            x.pos.x = g_gp.player.hitbox.center_x() - x.pos.w / 2;
            x.pos.y = g_gp.player.hitbox.center_y() - x.pos.h / 2;
            if (x.def == '+') { g_gp.slot1 = KEY_OWN_RED;  gp_drop_key('-'); }
            else if (x.def == '-') { g_gp.slot1 = KEY_OWN_BLUE; gp_drop_key('+'); }
        } else {
            x.pos.x = x.origin.x;
            x.pos.y = x.origin.y;
        }
    }

    // Enemies update
    for (int ei = 0; ei < MAX_ENEMIES; ei++) {
        CharacterObj& x = g_gp.enemy[ei];
        if (!x.active) continue;

        if ((x.def == 'f' || x.def == 'a' || x.def == 'h') && x.col == Colors::White()) {
            int dx = g_gp.player.pos.x - x.pos.x;
            int dy = g_gp.player.pos.y - x.pos.y;
            if (dx < 700 && dx > -700 && dy < 700 && dy > -700) {
                if (x.pos.center_x() < g_gp.player.hitbox.center_x())      x.vel.x = 4;
                else if (x.pos.center_x() > g_gp.player.hitbox.center_x()) x.vel.x = -4;
                if (x.pos.center_y() < g_gp.player.hitbox.center_y() - 10)      x.vel.y = 4;
                else if (x.pos.center_y() > g_gp.player.hitbox.center_y() + 10) x.vel.y = -4;
                else x.vel.y = 0;
            } else {
                x.vel.x = 0; x.vel.y = 0;
            }
            if (g_gp.player.pos.x < x.pos.x)      x.currentFrameY = 0;
            else if (g_gp.player.pos.x > x.pos.x) x.currentFrameY = 1;
            x.update_enemy();
        } else if (x.def == 'g' || x.def == 's' || x.def == 'e' || x.def == 'i') {
            for (int i = 1; i < g_gp.sCols; i++) {
                for (int j = 1; j < MAX_ROWS; j++) {
                    TileObj& t = g_gp.tile[j][i];
                    if (t.active && x.pos.intersects(t.pos)) {
                        bool turn = false;
                        if (t.id == 'B' && x.pos.left() <= t.pos.left()) turn = true;
                        else if (t.id == 'J' && x.pos.right() >= t.pos.right()) turn = true;
                        else if (g_gp.tile[j - 1][i - 1].active && g_gp.tile[j - 1][i - 1].id == '3' && x.pos.left() <= g_gp.tile[j - 1][i - 1].pos.right()) turn = true;
                        else if (i + 1 < MAX_COLS && g_gp.tile[j - 1][i + 1].active && g_gp.tile[j - 1][i + 1].id == '3' && x.pos.right() >= g_gp.tile[j - 1][i + 1].pos.left()) turn = true;
                        else if (t.id == '3' && !g_gp.tile[j][i - 1].active && x.pos.left() <= t.pos.left()) turn = true;
                        else if (t.id == '3' && i + 1 < MAX_COLS && !g_gp.tile[j][i + 1].active && x.pos.right() >= t.pos.right()) turn = true;
                        if (turn) x.vel.x *= -1.0f;
                    }
                }
            }
            x.update_enemy();
            if (x.col == Colors::White()) {
                x.currentFrameY = (x.vel.x < 0) ? 0 : 1;
            }
        } else if (x.def == '#') {
            x.update_enemy();
        } else if (x.def == '<') {
            x.update_enemy();
            g_gp.enemyAttackUpdatable = (x.currentFrameX == 1);
        }

        // Tower projectiles (reproduced inside enemy loop just like original for identical velocity!)
        if (g_gp.enemyAttackUpdatable) {
            for (int ti = 0; ti < 100; ti++) {
                CombatObj& y = g_gp.enemyAttack[ti];
                if (!y.active) continue;
                y.update();
                if (y.pos.intersects(g_gp.player.hitbox) && g_gp.buff != PS_UNDAMAGABLE && g_gp.state != PS_DEAD) {
                    g_gp.data.hp -= y.dmg;
                    if (g_gp.data.hp > 0) { g_gp.buff = PS_UNDAMAGABLE; g_gp.undamagableTime++; }
                    gp_spawn_dmg_text(g_gp.floatingD1, g_gp.player, y.dmg, Colors::Red(), g_rng.next(-2, 2));
                } else if (g_gp.player2.active && y.pos.intersects(g_gp.player2.hitbox) && g_gp.buff2 != PS_UNDAMAGABLE && g_gp.state2 != PS_DEAD) {
                    g_gp.data2.hp -= y.dmg;
                    if (g_gp.data2.hp > 0) { g_gp.buff2 = PS_UNDAMAGABLE; g_gp.undamagableTime2++; }
                    gp_spawn_dmg_text(g_gp.floatingD1, g_gp.player2, y.dmg, Colors::Red(), g_rng.next(-2, 2));
                }
            }
        } else {
            for (int ti = 0; ti < 100; ti++) {
                if (g_gp.enemyAttack[ti].active) g_gp.enemyAttack[ti].pos = g_gp.enemyAttack[ti].origin;
            }
        }

        // Contact damage to P1
        if (x.pos.intersects(g_gp.player.hitbox) && g_gp.buff != PS_UNDAMAGABLE && g_gp.state != PS_DEAD && x.col == Colors::White()) {
            if (x.def != '#') {
                sfx_play(g_gp.sfxDamaged0);
                g_gp.data.hp -= x.damage;
                if (g_gp.data.hp > 0) { g_gp.undamagableTime++; g_gp.buff = PS_UNDAMAGABLE; }
                gp_spawn_dmg_text(g_gp.floatingD1, g_gp.player, x.damage, Colors::Red());
                g_gp.effectBlood[0].timer++;
                g_gp.effectBlood[0].pos = Rect(g_gp.player.pos.center_x(), g_gp.player.pos.top(), 50, 50);
            } else if (x.currentFrameX != 1) {
                g_gp.data.hp *= x.damage;
            }
        }

        // Contact damage to P2
        if (g_gp.player2.active && x.pos.intersects(g_gp.player2.hitbox) && g_gp.buff2 != PS_UNDAMAGABLE && g_gp.state2 != PS_DEAD && x.col == Colors::White()) {
            if (x.def != '#') {
                g_gp.data2.hp -= x.damage;
                if (g_gp.data2.hp > 0) { g_gp.undamagableTime2++; g_gp.buff2 = PS_UNDAMAGABLE; }
                gp_spawn_dmg_text(g_gp.floatingD2, g_gp.player2, x.damage, Colors::Red());
                g_gp.effectBlood[1].timer++;
                g_gp.effectBlood[1].pos = Rect(g_gp.player2.pos.center_x(), g_gp.player2.pos.top(), 50, 50);
            } else if (x.currentFrameX != 1) {
                g_gp.data2.hp *= x.damage;
            }
        }
    }

    // Player attacks hitting enemies
    for (int i = 0; i < MAX_ENEMIES; i++) {
        CharacterObj& e = g_gp.enemy[i];
        if (!e.active) continue;

        if (g_gp.attack[0].active && g_gp.attack[0].clock > 0 && g_gp.attack[0].pos.intersects(e.pos) &&
            e.def != '#' && e.def != '<' && ((e.def == 'h' && str_eq(g_gp.weaponP1, "magic")) || e.def != 'h')) {
            gp_spawn_dmg_text(g_gp.floatingD1, g_gp.player, g_gp.player.damage, Colors::YellowGreen());
            e.hp -= g_gp.player.damage;
            if (e.hp <= 0) {
                gp_xp_text(g_gp.player, e.xp);
                g_gp.counterx = (g_gp.counterx < 9) ? (g_gp.counterx + 1) : 0;
                g_gp.data.xp += e.xp;
                if (g_rng.next(0, 3) == 0) sfx_play(g_gp.sfxLaugh0);
            }
            g_gp.attack[0].clock = 0;
            g_gp.attack[0].pos.x = 0; g_gp.attack[0].pos.y = 0;
        }

        if (g_gp.player2.active && e.active && g_gp.attack[1].active && g_gp.attack[1].clock > 0 && g_gp.attack[1].pos.intersects(e.pos) &&
            e.def != '#' && e.def != '<' && ((e.def == 'h' && str_eq(g_gp.weaponP2, "magic")) || e.def != 'h')) {
            gp_spawn_dmg_text(g_gp.floatingD2, g_gp.player2, g_gp.player2.damage, Colors::Orange());
            e.hp -= g_gp.player2.damage;
            if (e.hp <= 0) {
                gp_xp_text(g_gp.player2, e.xp);
                g_gp.counterx = (g_gp.counterx < 9) ? (g_gp.counterx + 1) : 0;
                g_gp.data2.xp += e.xp;
            }
            g_gp.attack[1].clock = 0;
            g_gp.attack[1].pos.x = 0; g_gp.attack[1].pos.y = 0;
        }

        if (e.hp <= 0 && e.def != '#' && e.def != '<') {
            e.vel.x = 0; e.vel.y = 0;
            if (e.col.a >= 15) e.col.a -= 15;
            else e.active = false;
        }
    }

    // Witch Boss
    if (g_gp.witchBoss.active) {
        CharacterObj& wb = g_gp.witchBoss;
        wb.elapsedFrameTime++;

        int dx = g_gp.player.pos.x - wb.pos.x;
        int dy = g_gp.player.pos.y - wb.pos.y;
        if (dx < 3000 && dx > -3000 && dy < 3000 && dy > -3000) {
            if (g_gp.state != PS_DEAD && g_gp.dataWitchBoss.hp > 0 && g_gp.timeSummon == 0) {
                if (g_gp.player.pos.right() < wb.pos.center_x()) {
                    wb.vel.x = -4; wb.currentFrameY = 1; gp_move_sideways(wb);
                } else if (g_gp.player.pos.x > wb.pos.center_x()) {
                    wb.vel.x = 4; wb.currentFrameY = 0; gp_move_sideways(wb);
                } else {
                    if (wb.elapsedFrameTime < 10) wb.currentFrameX = 0;
                    else if (wb.elapsedFrameTime > 10) wb.currentFrameX = 1;
                    if (wb.elapsedFrameTime > 20) wb.elapsedFrameTime = 0;
                    wb.vel.x *= 0.8f;
                    if (wb.vel.x < 0.01f && wb.vel.x > -0.01f) wb.vel.x = 0;
                }
            } else {
                if (wb.elapsedFrameTime < 10) wb.currentFrameX = 0;
                else if (wb.elapsedFrameTime > 10) wb.currentFrameX = 1;
                if (wb.elapsedFrameTime > 20) wb.elapsedFrameTime = 0;
                wb.vel.x *= 0.8f;
                if (wb.vel.x < 0.01f && wb.vel.x > -0.01f) wb.vel.x = 0;
            }

            if (g_rng.next(10) == 1 && g_gp.attack[0].clock > 0 && !g_gp.jumpingBoss) {
                wb.vel.y = -20; wb.jumptime = 1; g_gp.jumpingBoss = true;
            }

            if (g_gp.attack[2].active) {
                g_gp.timeBoss++;
                if (g_gp.timeBoss > 100 && g_gp.dataWitchBoss.hp > 0 && g_gp.timeSummon == 0 && g_gp.data.hp > 0) {
                    int savedMagic = g_gp.data.magicAmount;
                    gp_harc(wb, PS_MOVING, g_gp.attack[2], "magic", g_gp.data);
                    g_gp.data.magicAmount = savedMagic; // don't drain player magic! (wait: original passed stats.data; preserving exact or safe)
                    g_gp.attack[2].vel.x *= 0.7f;
                    g_gp.timeBoss = 0;
                }
                if (g_gp.attack[2].clock > 0) g_gp.attack[2].clock++;
                if (g_gp.attack[2].clock > 60) g_gp.attack[2].clock = 0;

                for (int j = 0; j < MAX_ROWS; j++)
                    for (int i = 0; i < g_gp.sCols; i++)
                        if (g_gp.tile[j][i].active && g_gp.tile[j][i].id == '3' && g_gp.attack[2].pos.intersects(g_gp.tile[j][i].pos)) {
                            g_gp.attack[2].clock = 0; g_gp.attack[2].pos.x = 0; g_gp.attack[2].pos.y = 0;
                        }
                if (g_gp.attack[2].pos.right() < g_gp.player.pos.center_x() - g_gp.kepszel / 2 ||
                    g_gp.attack[2].pos.left()  > g_gp.player.pos.center_x() + g_gp.kepszel / 2) {
                    g_gp.attack[2].clock = 0; g_gp.attack[2].pos.x = 0; g_gp.attack[2].pos.y = 0;
                }
                if (g_gp.attack[2].clock > 0 && g_gp.attack[2].pos.intersects(g_gp.player.hitbox) && g_gp.buff != PS_UNDAMAGABLE && g_gp.data.hp > 0) {
                    g_gp.data.hp -= wb.damage;
                    g_gp.attack[2].clock = 0; g_gp.attack[2].pos.x = 0; g_gp.attack[2].pos.y = 0;
                    sfx_play(g_gp.sfxDamaged0);
                    if (g_gp.data.hp > 0) { g_gp.undamagableTime++; g_gp.buff = PS_UNDAMAGABLE; }
                    gp_spawn_dmg_text(g_gp.floatingD1, g_gp.player, wb.damage, Colors::Red());
                    g_gp.effectBlood[0].timer++;
                    g_gp.effectBlood[0].pos = Rect(g_gp.player.pos.center_x(), g_gp.player.pos.top(), 50, 50);
                }
                if (g_gp.player2.active && g_gp.attack[2].clock > 0 && g_gp.attack[2].pos.intersects(g_gp.player2.hitbox) && g_gp.buff2 != PS_UNDAMAGABLE && g_gp.data2.hp > 0) {
                    g_gp.data2.hp -= wb.damage;
                    g_gp.attack[2].clock = 0; g_gp.attack[2].pos.x = 0; g_gp.attack[2].pos.y = 0;
                    if (g_gp.data2.hp > 0) { g_gp.undamagableTime2++; g_gp.buff2 = PS_UNDAMAGABLE; }
                    gp_spawn_dmg_text(g_gp.floatingD1, g_gp.player2, wb.damage, Colors::Red());
                    g_gp.effectBlood[1].timer++;
                    g_gp.effectBlood[1].pos = Rect(g_gp.player2.pos.center_x(), g_gp.player2.pos.top(), 50, 50);
                }
                g_gp.attack[2].update();
            }

            if (g_rng.next(500) == 1 && !g_gp.jumpingBoss && g_gp.dataWitchBoss.hp > 0 && g_gp.timeSummon == 0 && g_gp.data.hp > 0) {
                wb.jumptime = 1; wb.vel.y = -24; g_gp.jumpingBoss = true;
            }
            if (g_gp.jumpingBoss && wb.jumptime == 0) g_gp.jumpingBoss = false;

            // Summon
            if (g_rng.next(500) == 0 && wb.jumptime == 0 && g_gp.dataWitchBoss.hp > 0 && g_gp.dbe < MAX_ENEMIES - 1) {
                g_gp.timeSummon = 1;
                CharacterObj& e = g_gp.enemy[g_gp.dbe++];
                e.clear(); e.active = true; e.col = Colors::White(); e.divH = 2; e.divV = 2;
                switch (g_rng.next(0, 6)) {
                    case 0:
                        e.tex = tex_load("GAME/Enemy/fly"); e.pos = Rect(wb.pos.x, wb.pos.y, 90, 60);
                        e.def = 'f'; e.timing2 = 5;
                        e.damage = (g_gp.levelnow + 1) * g_gp.mosDmg; e.xp = (g_gp.levelnow + 1) * g_gp.mosXp; e.hp = (g_gp.levelnow + 1) * g_gp.mosHp;
                        break;
                    case 1:
                        e.tex = tex_load("GAME/Enemy/eagle"); e.pos = Rect(wb.pos.x, wb.pos.y, 100, 100);
                        e.def = 'a'; e.timing2 = 5;
                        e.damage = (g_gp.levelnow + 1) * g_gp.eagDmg; e.xp = (g_gp.levelnow + 1) * g_gp.eagXp; e.hp = (g_gp.levelnow + 1) * g_gp.eagHp;
                        break;
                    case 2:
                        e.tex = tex_load("GAME/Enemy/gomi"); e.pos = Rect(wb.pos.x, wb.pos.y + 80, 50, 50); e.vel.x = -3;
                        e.def = 'g'; e.timing2 = 15;
                        e.damage = (g_gp.levelnow + 1) * g_gp.gomiDmg; e.xp = (g_gp.levelnow + 1) * g_gp.gomiXp; e.hp = (g_gp.levelnow + 1) * g_gp.gomiHp;
                        break;
                    case 3:
                        e.tex = tex_load("GAME/Enemy/snake"); e.pos = Rect(wb.pos.x, wb.pos.y + 25, 100, 100); e.vel.x = -5;
                        e.def = 's'; e.timing2 = 15;
                        e.damage = (g_gp.levelnow + 1) * g_gp.snaDmg; e.xp = (g_gp.levelnow + 1) * g_gp.snaXp; e.hp = (g_gp.levelnow + 1) * g_gp.snaHp;
                        break;
                    case 4:
                        e.tex = tex_load("GAME/Enemy/treant"); e.pos = Rect(wb.pos.x, wb.pos.y + 25, 100, 100); e.vel.x = -2;
                        e.def = 'e'; e.timing2 = 15;
                        e.damage = (g_gp.levelnow + 1) * g_gp.treDmg; e.xp = (g_gp.levelnow + 1) * g_gp.treXp; e.hp = (g_gp.levelnow + 1) * g_gp.treHp;
                        break;
                    case 5:
                        e.tex = tex_load("GAME/Enemy/stick"); e.pos = Rect(wb.pos.x, wb.pos.y + 25, 100, 100); e.vel.x = -4;
                        e.def = 'i'; e.timing2 = 10;
                        e.damage = (g_gp.levelnow + 1) * g_gp.stiDmg; e.xp = (g_gp.levelnow + 1) * g_gp.stiXp; e.hp = (g_gp.levelnow + 1) * g_gp.stiHp;
                        break;
                }
            }
            if (g_gp.timeSummon > 0) {
                g_gp.timeSummon++;
                if (g_gp.timeSummon > 240) g_gp.timeSummon = 0;
            }

            // Players damaging Boss
            if (g_gp.attack[0].active && g_gp.attack[0].clock > 0 && g_gp.attack[0].pos.intersects(wb.hitbox) && g_gp.dataWitchBoss.hp > 0) {
                g_gp.dataWitchBoss.hp -= g_gp.player.damage;
                g_gp.attack[0].clock = 0; g_gp.attack[0].pos.x = 0; g_gp.attack[0].pos.y = 0;
                gp_spawn_dmg_text(g_gp.floatingD1, g_gp.player, g_gp.player.damage, Colors::YellowGreen());
            }
            if (g_gp.player2.active && g_gp.attack[1].active && g_gp.attack[1].clock > 0 && g_gp.attack[1].pos.intersects(wb.hitbox) && g_gp.dataWitchBoss.hp > 0) {
                g_gp.dataWitchBoss.hp -= g_gp.player2.damage;
                g_gp.attack[1].clock = 0; g_gp.attack[1].pos.x = 0; g_gp.attack[1].pos.y = 0;
                gp_spawn_dmg_text(g_gp.floatingD1, g_gp.player, g_gp.player2.damage, Colors::Orange());
            }
        }

        if (g_gp.dataWitchBoss.hp <= 0) {
            if (g_gp.bossDeadFirst) { g_gp.bossDead = true; g_gp.bossDeadFirst = false; }
            wb.vel.x = 0;
            if (wb.vel.y < 0) wb.vel.y *= -1;
            wb.tex = tex_load("GAME/CharacterSpriteSheets/dead2");
            wb.pos.w = 125; wb.pos.h = 125;
            wb.divH = 1; wb.divV = 1; wb.currentFrameX = 0; wb.currentFrameY = 0;
        }
        if (g_gp.bossDead) {
            KeyObj& bk = g_gp.keys[9];
            bk.active = true; bk.tex = tex_load("GAME/Pickup/bluekey");
            bk.pos = Rect(wb.pos.x, wb.pos.y + 20, 100, 100);
            bk.origin = bk.pos; bk.currentFrame = 0; bk.def = '-';

            g_gp.data.xp += g_gp.wxp;
            g_gp.counterx = (g_gp.counterx < 9) ? (g_gp.counterx + 1) : 0;
            gp_xp_text(g_gp.player, g_gp.wxp);
            if (g_gp.player2.active) {
                g_gp.data2.xp += g_gp.wxp;
                g_gp.counterx = (g_gp.counterx < 9) ? (g_gp.counterx + 1) : 0;
                gp_xp_text(g_gp.player2, g_gp.wxp);
            }
            g_gp.bossDead = false;
        }

        gp_jump(wb, g_gp.data);
        gp_move_and_collide(wb, g_gp.dataWitchBoss, false);
    }

    // Player 1 Alive
    if (g_gp.state != PS_DEAD) {
        for (int k = 0; k < 10; k++) {
            if (g_gp.keys[k].active && g_gp.slot1 == KEY_OWN_NONE && !g_gp.player.hitbox.intersects(g_gp.keys[k].pos)) {
                g_gp.keys[k].pos.x = g_gp.keys[k].origin.x;
                g_gp.keys[k].pos.y = g_gp.keys[k].origin.y;
            }
        }

        int invulnFrames = (g_fps > 10) ? (int)(1.5f * (float)g_fps) : 90;
        if (g_gp.undamagableTime > 0 && g_gp.data.hp > 0) {
            g_gp.buff = PS_UNDAMAGABLE;
            g_gp.undamagableTime++;
            if (g_gp.undamagableTime >= invulnFrames) g_gp.undamagableTime = 0;
        } else {
            g_gp.buff = PS_IDLE;
        }

        gp_grass_move(g_gp.player);

        if (g_gp.state != PS_ATTACKING) {
            g_gp.player.elapsedFrameTime++;

            bool kRight = g_input.key_down(KEY_D) || g_input.pad[0].dpadRight;
            bool kLeft  = g_input.key_down(KEY_A) || g_input.pad[0].dpadLeft;
            bool kDown  = g_input.key_down(KEY_S) || g_input.pad[0].dpadDown;
            bool kJump  = g_input.key_down(KEY_SPACE) || g_input.key_down(KEY_W) || g_input.pad[0].dpadUp || g_input.pad[0].btnA;

            // Jump buffer + clean key release reset
            if (kJump && !g_gp.jumpKeyPressed1) {
                g_gp.player.jumpBuffer = 6;
                g_gp.jumpKeyPressed1 = true;
            } else if (!kJump) {
                g_gp.jumpKeyPressed1 = false;
            }
            if (g_gp.player.jumpBuffer > 0) g_gp.player.jumpBuffer--;

            // Gravity (applied when airborne)
            if (g_gp.player.jumptime != 0) {
                if (g_gp.player.vel.y < 30.0f) g_gp.player.vel.y += 1.0f;
                g_gp.player.currentFrameX = 5;
            }

            // Trigger jump (supports coyote time + jump buffer + flying cheat)
            if (((g_gp.player.jumpBuffer > 0 && (g_gp.player.jumptime == 0 || g_gp.player.coyoteTimer > 0)) ||
                 (g_gp.flying && kJump)) && !kDown) {
                g_gp.player.jumptime = 1;
                g_gp.player.coyoteTimer = 0;
                g_gp.player.jumpBuffer = 0;
                g_gp.player.vel.y = (float)(-24 - g_gp.data.level / 200);
            }

            bool crouching = (kDown && g_gp.player.jumptime == 0);
            float maxSpeed = (g_gp.player.jumptime == 0)
                ? (float)(12 + g_gp.data.level / 200)
                : (float)(9 + g_gp.data.level / 400);

            if (crouching) {
                g_gp.player.currentFrameX = 6;
                g_gp.player.vel.x = 0;
                g_gp.state = PS_CROUCHING;
            } else if (kRight && !kLeft) {
                g_gp.player.vel.x += 3.0f;
                if (g_gp.player.vel.x > maxSpeed) g_gp.player.vel.x = maxSpeed;
                g_gp.player.currentFrameY = 0;
                gp_move_sideways(g_gp.player);
            } else if (kLeft && !kRight) {
                g_gp.player.vel.x -= 3.0f;
                if (g_gp.player.vel.x < -maxSpeed) g_gp.player.vel.x = -maxSpeed;
                g_gp.player.currentFrameY = 1;
                gp_move_sideways(g_gp.player);
            } else {
                // Friction on ground, gentle drag in air
                g_gp.player.vel.x *= (g_gp.player.jumptime == 0) ? 0.8f : 0.90f;
                if (g_gp.player.vel.x < 0.25f && g_gp.player.vel.x > -0.25f) g_gp.player.vel.x = 0;
                if (g_gp.player.jumptime == 0) {
                    if (g_gp.player.elapsedFrameTime < 10) g_gp.player.currentFrameX = 0;
                    else if (g_gp.player.elapsedFrameTime > 10) g_gp.player.currentFrameX = 1;
                    if (g_gp.player.elapsedFrameTime > 20) g_gp.player.elapsedFrameTime = 0;
                }
            }

            if (!crouching) {
                if (g_gp.player.vel.y < 0)      g_gp.state = PS_JUMPING;
                else if (g_gp.player.vel.y > 0) g_gp.state = PS_FALLING;
                else if (g_gp.player.vel.x != 0) g_gp.state = PS_MOVING;
                else                            g_gp.state = PS_IDLE;
            }
        }

        // Weapon switch P1
        if (g_gp.buttonPressed) {
            g_gp.buttonBufferTime++;
            if (g_gp.buttonBufferTime > 30) { g_gp.buttonBufferTime = 0; g_gp.buttonPressed = false; }
        }
        if ((g_input.key_down(KEY_E) || g_input.pad[0].btnB) && !g_gp.buttonPressed) {
            if (str_eq(g_gp.weaponP1, "knife") && g_gp.data.magicAmount > 0) c_strcpy(g_gp.weaponP1, 16, "magic");
            else c_strcpy(g_gp.weaponP1, 16, "knife");
            g_gp.buttonPressed = true;
        }
        if (g_gp.data.magicAmount <= 0) c_strcpy(g_gp.weaponP1, 16, "knife");

        // Combat P1
        if (g_input.key_down(KEY_LSHIFT) || g_input.pad[0].btnX) {
            if (str_eq(g_gp.weaponP1, "knife") && g_gp.attack[0].reload == 0) sfx_play(g_gp.sfxThrow[0]);
            else if (str_eq(g_gp.weaponP1, "magic") && g_gp.attack[0].reload == 0) sfx_play(g_gp.sfxThrow[1]);
            gp_harc(g_gp.player, g_gp.state, g_gp.attack[0], g_gp.weaponP1, g_gp.data);
        }
        if (g_gp.attack[0].active) {
            g_gp.player.damage = g_gp.data.dmg + g_gp.attack[0].dmg;
            if (g_gp.attack[0].clock > 0) g_gp.attack[0].clock++;
            if (g_gp.attack[0].clock > 60) g_gp.attack[0].clock = 0;

            for (int j = 0; j < MAX_ROWS; j++)
                for (int i = 0; i < g_gp.sCols; i++)
                    if (g_gp.tile[j][i].active && g_gp.tile[j][i].id == '3' && g_gp.attack[0].pos.intersects(g_gp.tile[j][i].pos)) {
                        g_gp.attack[0].clock = 0; g_gp.attack[0].pos.x = 0; g_gp.attack[0].pos.y = 0;
                    }
            if (g_gp.attack[0].pos.right() < g_gp.player.pos.center_x() - g_gp.kepszel / 2 ||
                g_gp.attack[0].pos.left()  > g_gp.player.pos.center_x() + g_gp.kepszel / 2) {
                g_gp.attack[0].clock = 0; g_gp.attack[0].pos.x = 0; g_gp.attack[0].pos.y = 0;
            }
            g_gp.attack[0].update();
        }

        // Death P1
        if (g_gp.data.hp <= 0 || g_input.key_down(KEY_O)) {
            g_gp.state = PS_DEAD;
            sfx_play(g_gp.sfxDeath[0]);
            g_gp.data.hp = 0;
            g_gp.player.vel.x = 0;
            if (g_gp.player.vel.y < 0) g_gp.player.vel.y *= -1;
            g_gp.player.tex = tex_load("GAME/CharacterSpriteSheets/dead1");
            g_gp.player.pos.w = 125; g_gp.player.pos.h = 125;
            g_gp.player.divH = 1; g_gp.player.divV = 1;
            g_gp.player.currentFrameX = 0; g_gp.player.currentFrameY = 0;
        }

        g_gp.effectBlood[0].pos.x = g_gp.player.pos.center_x();
        g_gp.effectBlood[0].pos.y = g_gp.player.pos.top();
    }

    // Player 2 Co-op
    if ((g_input.key_down(KEY_F1) || g_input.pad[1].btnStart) && g_gp.displayNodesCompleted == 11) {
        g_gp.p2Connected = true;
    }
    if ((g_gp.player2.active && g_input.key_down(KEY_F2)) || g_input.pad[1].btnBack) {
        g_gp.p2Connected = false;
        g_gp.p2OnLevel = false;
        g_gp.player2.clear();
        g_gp.attack[1].clear();
    }
    if (g_gp.p2Connected && g_gp.state2 != PS_DEAD) {
        if (!g_gp.p2OnLevel) {
            g_gp.p2OnLevel = true;
            g_gp.player2.clear();
            g_gp.player2.active = true;
            g_gp.player2.tex = tex_load("GAME/CharacterSpriteSheets/sheet2");
            g_gp.player2.pos = Rect(g_gp.player.pos.x + 100, g_gp.player.pos.y, 62, 125);
            g_gp.player2.col = Colors::White();
            g_gp.player2.divH = 10; g_gp.player2.divV = 2;
            g_gp.attack[1].clear();
            g_gp.attack[1].active = true;
            g_gp.attack[1].tex = tex_load("GAME/Weapons/knife1");
            gp_save_game(g_gp.completeSet);
        }
        if (g_gp.player2.active) {
            if (g_gp.state2 != PS_ATTACKING) {
                g_gp.player2.elapsedFrameTime++;
                bool kR = g_input.key_down(KEY_RIGHT) || g_input.pad[1].dpadRight;
                bool kL = g_input.key_down(KEY_LEFT)  || g_input.pad[1].dpadLeft;
                bool kD = g_input.key_down(KEY_DOWN)  || g_input.pad[1].dpadDown;
                bool kJ = g_input.key_down(KEY_UP) || g_input.key_down(KEY_NUMPAD0) || g_input.pad[1].dpadUp || g_input.pad[1].btnA;

                if (kJ && !g_gp.jumpKeyPressed2) {
                    g_gp.player2.jumpBuffer = 6;
                    g_gp.jumpKeyPressed2 = true;
                } else if (!kJ) {
                    g_gp.jumpKeyPressed2 = false;
                }
                if (g_gp.player2.jumpBuffer > 0) g_gp.player2.jumpBuffer--;

                if (g_gp.player2.jumptime != 0) {
                    if (g_gp.player2.vel.y < 30.0f) g_gp.player2.vel.y += 1.0f;
                    g_gp.player2.currentFrameX = 5;
                }

                if (((g_gp.player2.jumpBuffer > 0 && (g_gp.player2.jumptime == 0 || g_gp.player2.coyoteTimer > 0)) ||
                     (g_gp.flying && kJ)) && !kD) {
                    g_gp.player2.jumptime = 1;
                    g_gp.player2.coyoteTimer = 0;
                    g_gp.player2.jumpBuffer = 0;
                    g_gp.player2.vel.y = (float)(-24 - g_gp.data2.level / 200);
                }

                bool crouching2 = (kD && g_gp.player2.jumptime == 0);
                float maxSpeed2 = (g_gp.player2.jumptime == 0)
                    ? (float)(12 + g_gp.data2.level / 200)
                    : (float)(9 + g_gp.data2.level / 400);

                if (crouching2) {
                    g_gp.player2.currentFrameX = 6;
                    g_gp.player2.vel.x = 0;
                    g_gp.state2 = PS_CROUCHING;
                } else if (kR && !kL) {
                    g_gp.player2.vel.x += 3.0f;
                    if (g_gp.player2.vel.x > maxSpeed2) g_gp.player2.vel.x = maxSpeed2;
                    g_gp.player2.currentFrameY = 0; gp_move_sideways(g_gp.player2);
                } else if (kL && !kR) {
                    g_gp.player2.vel.x -= 3.0f;
                    if (g_gp.player2.vel.x < -maxSpeed2) g_gp.player2.vel.x = -maxSpeed2;
                    g_gp.player2.currentFrameY = 1; gp_move_sideways(g_gp.player2);
                } else {
                    g_gp.player2.vel.x *= (g_gp.player2.jumptime == 0) ? 0.8f : 0.90f;
                    if (g_gp.player2.vel.x < 0.25f && g_gp.player2.vel.x > -0.25f) g_gp.player2.vel.x = 0;
                    if (g_gp.player2.jumptime == 0) {
                        if (g_gp.player2.elapsedFrameTime < 10) g_gp.player2.currentFrameX = 0;
                        else if (g_gp.player2.elapsedFrameTime > 10) g_gp.player2.currentFrameX = 1;
                        if (g_gp.player2.elapsedFrameTime > 20) g_gp.player2.elapsedFrameTime = 0;
                    }
                }
                if (!crouching2) {
                    if (g_gp.player2.vel.y < 0)       g_gp.state2 = PS_JUMPING;
                    else if (g_gp.player2.vel.y > 0)  g_gp.state2 = PS_FALLING;
                    else if (g_gp.player2.vel.x != 0) g_gp.state2 = PS_MOVING;
                    else                              g_gp.state2 = PS_IDLE;
                }
            }
            gp_grass_move(g_gp.player2);

            if (g_gp.buttonPressed2) {
                g_gp.buttonBufferTime2++;
                if (g_gp.buttonBufferTime2 > 30) { g_gp.buttonBufferTime2 = 0; g_gp.buttonPressed2 = false; }
            }
            if ((g_input.key_down(KEY_RCTRL) || g_input.pad[1].btnB) && !g_gp.buttonPressed2) {
                if (str_eq(g_gp.weaponP2, "knife") && g_gp.data2.magicAmount > 0) c_strcpy(g_gp.weaponP2, 16, "magic");
                else c_strcpy(g_gp.weaponP2, 16, "knife");
                g_gp.buttonPressed2 = true;
            }
            if (g_gp.data2.magicAmount <= 0) c_strcpy(g_gp.weaponP2, 16, "knife");

            if (g_input.key_down(KEY_RSHIFT) || g_input.pad[1].btnX) {
                gp_harc(g_gp.player2, g_gp.state2, g_gp.attack[1], g_gp.weaponP2, g_gp.data2);
            }
            if (g_gp.attack[1].active) {
                g_gp.player2.damage = g_gp.data2.dmg + g_gp.attack[1].dmg;
                if (g_gp.attack[1].clock > 0) g_gp.attack[1].clock++;
                if (g_gp.attack[1].clock > 60) g_gp.attack[1].clock = 0;
                for (int j = 0; j < MAX_ROWS; j++)
                    for (int i = 0; i < g_gp.sCols; i++)
                        if (g_gp.tile[j][i].active && g_gp.tile[j][i].id == '3' && g_gp.attack[1].pos.intersects(g_gp.tile[j][i].pos)) {
                            g_gp.attack[1].clock = 0; g_gp.attack[1].pos.x = 0; g_gp.attack[1].pos.y = 0;
                        }
                if (g_gp.attack[1].pos.right() < g_gp.player2.pos.center_x() - g_gp.kepszel / 2 ||
                    g_gp.attack[1].pos.left()  > g_gp.player2.pos.center_x() + g_gp.kepszel / 2) {
                    g_gp.attack[1].clock = 0; g_gp.attack[1].pos.x = 0; g_gp.attack[1].pos.y = 0;
                }
                g_gp.attack[1].update();
            }

            int invulnFrames = (g_fps > 10) ? (int)(1.5f * (float)g_fps) : 90;
            if (g_gp.undamagableTime2 > 0 && g_gp.data2.hp > 0) {
                g_gp.buff2 = PS_UNDAMAGABLE;
                g_gp.undamagableTime2++;
                if (g_gp.undamagableTime2 >= invulnFrames) g_gp.undamagableTime2 = 0;
            } else g_gp.buff2 = PS_IDLE;

            if (g_gp.data2.hp <= 0 || g_input.key_down(KEY_I)) {
                g_gp.state2 = PS_DEAD;
                sfx_play(g_gp.sfxDeath[1]);
                g_gp.data2.hp = 0;
                g_gp.player2.vel.x = 0;
                if (g_gp.player2.vel.y < 0) g_gp.player2.vel.y *= -1;
                g_gp.player2.tex = tex_load("GAME/CharacterSpriteSheets/dead2");
                g_gp.player2.pos.w = 125; g_gp.player2.pos.h = 125;
                g_gp.player2.divH = 1; g_gp.player2.divV = 1;
                g_gp.player2.currentFrameX = 0; g_gp.player2.currentFrameY = 0;
            }

            g_gp.effectBlood[1].pos.x = g_gp.player2.pos.center_x();
            g_gp.effectBlood[1].pos.y = g_gp.player2.pos.top();
        }
    }

    // Reload / retry on Enter / Start
    if (g_input.key_down(KEY_ENTER) || g_input.pad[0].btnStart) {
        if (!g_gp.enterPressed) {
            g_gp.timeLoadable = false;
            if (!vfs_exists("DATA/Savedata.txt")) {
                gp_load_level();
            } else {
                int len = vfs_read("DATA/Savedata.txt", g_fileBuf, sizeof(g_fileBuf) - 1);
                char a[32], b[32]; a[0] = 0; b[0] = 0;
                if (len > 0) {
                    g_fileBuf[len] = 0;
                    LineReader lr(g_fileBuf, len);
                    char dummy[32];
                    lr.read_line(dummy, 32);
                    lr.read_line(a, 32);
                    lr.read_line(b, 32);
                }
                if (!str_eq(a, b)) gameplay_load_game();
                else               gp_load_level();
            }
            g_gp.enterPressed = true;
        }
    } else {
        g_gp.timeLoadable = true;
        g_gp.enterPressed = false;
    }

    // Camera zoom
    if (g_gp.player2.active) {
        if (g_gp.state != PS_DEAD && g_gp.state2 != PS_DEAD) {
            int diff = g_gp.player.pos.center_x() - g_gp.player2.pos.center_x();
            if (diff < 0) diff = -diff;
            if (diff > 500 && g_gp.camera.zoom > 0.800f * (float)g_gp.kepszel / 1280.0f) {
                g_gp.camera.set_zoom(g_gp.camera.zoom - 0.001f);
            } else if (diff < 400 && g_gp.camera.zoom < 1.000f * (float)g_gp.kepszel / 1280.0f) {
                g_gp.camera.set_zoom(g_gp.camera.zoom + 0.001f);
            }
        } else {
            if (g_gp.camera.zoom < 1.0f) g_gp.camera.set_zoom(g_gp.camera.zoom + 0.001f);
            else g_gp.camera.set_zoom(1.0f);
        }
    } else {
        if ((g_input.key_down(KEY_DOWN) || g_input.pad[0].rstickY < -0.2f) && g_gp.camera.zoom >= 0.800f) {
            g_gp.camera.set_zoom(g_gp.camera.zoom - 0.002f);
        } else if ((g_input.key_down(KEY_UP) || g_input.pad[0].rstickY > 0.2f) && g_gp.camera.zoom < 1.000f) {
            g_gp.camera.set_zoom(g_gp.camera.zoom + 0.002f);
        }
    }

    // Hidden keys (H hitbox, 8 invincibility, I sneeze, N flying)
    if (g_input.key_down(KEY_H) && !g_gp.keyPressed) {
        g_gp.keyPressed = true; g_gp.isHitboxVisible = !g_gp.isHitboxVisible;
    } else if (g_input.key_down(KEY_D8) && !g_gp.keyPressed) {
        g_gp.keyPressed = true;
        g_gp.buff = PS_UNDAMAGABLE; g_gp.undamagableTime++;
        if (g_gp.player2.active) { g_gp.buff2 = PS_UNDAMAGABLE; g_gp.undamagableTime2++; }
    } else if (g_input.key_down(KEY_I) && !g_gp.keyPressed) {
        sfx_play(g_gp.sfxHapci); g_gp.keyPressed = true;
    } else if (g_input.key_down(KEY_N) && !g_gp.keyPressed) {
        g_gp.flying = !g_gp.flying; g_gp.keyPressed = true;
    } else if (!g_input.key_down(KEY_H) && !g_input.key_down(KEY_D8) && !g_input.key_down(KEY_I) && !g_input.key_down(KEY_N)) {
        g_gp.keyPressed = false;
    }

    g_gp.player.col.a = g_gp.flying ? 100 : 255;
    if (g_gp.player2.active) g_gp.player2.col.a = g_gp.flying ? 100 : 255;

    // Dead players still fall under gravity cleanly onto platforms
    if (g_gp.state == PS_DEAD && g_gp.player.active && g_gp.player.jumptime != 0 && g_gp.player.vel.y < 30.0f) {
        g_gp.player.vel.y += 1.0f;
    }
    if (g_gp.state2 == PS_DEAD && g_gp.player2.active && g_gp.player2.jumptime != 0 && g_gp.player2.vel.y < 30.0f) {
        g_gp.player2.vel.y += 1.0f;
    }

    // Move & resolve world collisions for players (axis-separated X then Y) + blood effects
    if (g_gp.player.active) {
        gp_move_and_collide(g_gp.player, g_gp.data, true);
        if (gameplay_completed_set()) return;
        g_gp.effectBlood[0].update();
    }
    if (g_gp.player2.active) {
        gp_move_and_collide(g_gp.player2, g_gp.data2, true);
        if (gameplay_completed_set()) return;
        g_gp.effectBlood[1].update();
    }

    // Tile & particle animations at 30Hz (fpsdiv)
    if (g_gp.fpsdiv == 0) {
        for (int j = 0; j < MAX_ROWS; j++)
            for (int i = 0; i < g_gp.sCols; i++)
                if (g_gp.tile[j][i].active && g_gp.tile[j][i].src.w != 0)
                    g_gp.tile[j][i].update();

        for (int n = 0; n < 100; n++)
            for (int p = 0; p < 12; p++)
                if (g_gp.particles[n][p].active)
                    g_gp.particles[n][p].update_and_wander(g_rng);
    }
    g_gp.fpsdiv = (g_gp.fpsdiv > 0) ? 0 : 1;

    // Floating texts
    for (int i = 0; i < 10; i++) g_gp.floatingXp[i].update();
    g_gp.floatingD1.update();
    g_gp.floatingD2.update();

    // Key animations (250ms cadence)
    uint32_t ms = g_totalMs % 1000;
    int keyFrame = (ms < 250) ? 0 : (ms < 500) ? 1 : (ms < 750) ? 0 : 1;
    for (int k = 0; k < 10; k++) {
        if (g_gp.keys[k].active) {
            g_gp.keys[k].currentFrame = keyFrame;
            g_gp.keys[k].update();
        }
    }

    // Background & camera follow living player
    if (g_gp.state != PS_DEAD) {
        gp_update_bg(g_gp.player);
        g_gp.camera.update(g_gp.player.pos);
    } else if (g_gp.player2.active && g_gp.state2 != PS_DEAD) {
        gp_update_bg(g_gp.player2);
        g_gp.camera.update(g_gp.player2.pos);
    }
}

void gameplay_draw() {
    // 1. Parallax backgrounds
    g_render.reset_transform();
    g_gp.layer[0][0].draw(g_render);

    g_gp.camera.apply_bg(g_render, g_gp.layer[1][0].rect, 0.98f);
    for (int i = 0; i < 3; i++) g_gp.layer[1][i].draw(g_render);

    g_gp.camera.apply_bg(g_render, g_gp.layer[2][0].rect, 0.95f);
    for (int i = 0; i < 4; i++) g_gp.layer[2][i].draw(g_render);

    g_gp.camera.apply_bg(g_render, g_gp.layer[3][0].rect, 0.90f);
    for (int i = 0; i < 5; i++) g_gp.layer[3][i].draw(g_render);

    // 2. World objects under main camera transform
    g_gp.camera.apply_main(g_render);

    // Compute rough world-space culling bounds (with generous margin for 400x500 trees & 6000px gates!)
    float invZ = 1.0f / g_gp.camera.zoom;
    int viewMinX = (int)(g_gp.camera.center.x * invZ) - 600;
    int viewMaxX = (int)((g_gp.camera.center.x + (float)g_gp.kepszel) * invZ) + 600;

    // Platform fillers ('2') first
    for (int j = 0; j < MAX_ROWS; j++) {
        for (int i = 0; i < g_gp.sCols; i++) {
            const TileObj& t = g_gp.tile[j][i];
            if (t.active && t.id == '2' && t.pos.right() >= viewMinX && t.pos.left() <= viewMaxX) {
                t.draw(g_render);
            }
        }
    }
    // All other tiles
    for (int j = 0; j < MAX_ROWS; j++) {
        for (int i = 0; i < g_gp.sCols; i++) {
            const TileObj& t = g_gp.tile[j][i];
            if (t.active && t.id != '2' && t.pos.right() >= viewMinX && t.pos.left() <= viewMaxX) {
                t.draw(g_render);
            }
        }
    }

    // Enemies
    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (g_gp.enemy[i].active) g_gp.enemy[i].draw(g_render);
    }
    if (g_gp.witchBoss.active) g_gp.witchBoss.draw(g_render);
    if (g_gp.attack[2].active && g_gp.attack[2].tex >= 0 && g_gp.attack[2].clock > 0) g_gp.attack[2].draw(g_render);

    if (g_gp.enemyAttackUpdatable) {
        for (int i = 0; i < 100; i++) {
            if (g_gp.enemyAttack[i].active) g_gp.enemyAttack[i].draw(g_render);
        }
    }

    // Scenery (grass & grain)
    for (int i = 0; i < g_gp.scCount; i++) {
        const SceneryObj& sc = g_gp.scenery[i];
        if (sc.active && sc.pos.right() >= viewMinX && sc.pos.left() <= viewMaxX) {
            g_render.draw_sprite(sc.tex, sc.pos, Colors::White());
        }
    }

    // Tree particles
    for (int n = 0; n < 100; n++) {
        for (int p = 0; p < 12; p++) {
            const ParticleObj& po = g_gp.particles[n][p];
            if (po.active && po.pos.right() >= viewMinX && po.pos.left() <= viewMaxX) {
                g_render.draw_sprite(po.tex, po.pos, po.col);
            }
        }
    }

    // Keys
    for (int k = 0; k < 10; k++) g_gp.keys[k].draw(g_render);

    // Player 1
    if (g_gp.buff != PS_UNDAMAGABLE) {
        g_gp.player.col.r = 255; g_gp.player.col.g = 255; g_gp.player.col.b = 255;
        g_gp.player.draw(g_render);
    } else if (g_gp.undamagableTime % 10 == 0) {
        g_gp.player.col.r = 255; g_gp.player.col.g = 0; g_gp.player.col.b = 0;
        g_gp.player.draw(g_render);
    }

    // Player 2
    if (g_gp.p2OnLevel && g_gp.player2.active) {
        if (g_gp.buff2 != PS_UNDAMAGABLE) {
            g_gp.player2.col.r = 255; g_gp.player2.col.g = 255; g_gp.player2.col.b = 255;
            g_gp.player2.draw(g_render);
        } else if (g_gp.undamagableTime2 % 10 == 0) {
            g_gp.player2.col.r = 255; g_gp.player2.col.g = 0; g_gp.player2.col.b = 0;
            g_gp.player2.draw(g_render);
        }
    }

    // Blood effects
    if (g_gp.player.active)  g_gp.effectBlood[0].draw(g_render);
    if (g_gp.player2.active) g_gp.effectBlood[1].draw(g_render);

    // Weapons
    for (int k = 0; k < 3; k++) {
        if (g_gp.attack[k].active && g_gp.attack[k].clock > 0) g_gp.attack[k].draw(g_render);
    }

    // Floating texts
    for (int i = 0; i < 10; i++) g_gp.floatingXp[i].draw(g_render);
    g_gp.floatingD1.draw(g_render);
    g_gp.floatingD2.draw(g_render);

    // Debug hitboxes
    if (g_gp.isHitboxVisible) {
        g_render.draw_sprite(g_gp.texHitbox, g_gp.player.hitbox, Colors::White());
        if (g_gp.player2.active) g_render.draw_sprite(g_gp.texHitbox, g_gp.player2.hitbox, Colors::White());
    }

    // 3. Stats HUD overlay
    gp_stats_draw();
}
