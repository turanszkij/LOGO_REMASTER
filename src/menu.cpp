#include "engine.h"

// ============================================================
// MAIN MENU (faithful port of MENU/Main/MenuComponent.cs)
// ============================================================
namespace {

struct MenuBGObj {
    int tex;
    Rect rect;
    Vec2 vel;
    Color col;

    void init(int t, const Rect& r, const Vec2& v, const Color& c) {
        tex = t; rect = r; vel = v; col = c;
    }
    void update_bg() {
        rect.x += (int)vel.x;
    }
    void update_particle() {
        rect.x += (int)vel.x;
        rect.y += (int)vel.y;
    }
    void draw(RenderList& rl) const {
        rl.draw_sprite(tex, rect, col);
    }
};

struct MenuBtn {
    int tex;
    Rect pos;
    Rect src;
    int currentFrame;
    Vec2 vel;
    int font;
    char text[128];
    Color fontColor;
    bool hasText;
    bool isPlain;

    void init_main(int t, const Rect& p, int f, const char* txt, const Color& fc) {
        tex = t; pos = p; src = Rect(0, 0, p.w, p.h); currentFrame = 0; vel = Vec2(0, 0);
        font = f; c_strcpy(text, sizeof(text), txt); fontColor = fc;
        hasText = true; isPlain = false;
    }
    void init_sub(int t, const Rect& p, int frame) {
        tex = t; pos = p; src = Rect(0, 0, p.w, p.h); currentFrame = frame; vel = Vec2(0, 0);
        font = -1; text[0] = 0; fontColor = Colors::White();
        hasText = false; isPlain = false;
    }
    void init_plain(int t, const Rect& p) {
        tex = t; pos = p; src = Rect(0, 0, p.w, p.h); currentFrame = 0; vel = Vec2(0, 0);
        font = -1; text[0] = 0; fontColor = Colors::White();
        hasText = false; isPlain = true;
    }
    void update_main() {
        int tw = tex_w(tex), th = tex_h(tex);
        src = Rect(currentFrame * (tw / 2), 0, tw / 2, th);
        pos.x += (int)vel.x;
        if (pos.right() - pos.w / 2 < 0) {
            vel.x = 0; vel.y = 0;
        }
    }
    void update_sub() {
        int tw = tex_w(tex), th = tex_h(tex);
        src = Rect(currentFrame * (tw / 2), 0, tw / 2, th);
        pos.x += (int)vel.x;
    }
    void draw(RenderList& rl) const {
        if (isPlain) {
            rl.draw_sprite(tex, pos, Colors::White());
        } else {
            rl.draw_sprite(tex, pos, src, Colors::White());
        }
        if (hasText && font >= 0) {
            float mw = font_measure_w(font, text);
            float mh = font_measure_h(font, text);
            rl.draw_text(font, text,
                         (float)pos.center_x() - mw * 0.5f,
                         (float)pos.center_y() - mh * 0.5f + 5.0f,
                         fontColor);
        }
    }
};

struct MainMenuState {
    PointerObj pointer;
    MenuBtn itemNew, itemLoad, itemOptions, itemExit, itemBack;
    MenuBtn itemBox, itemRes0, itemRes1, itemRes2, itemAccept, itemPointerStyle;
    MenuBtn itemPopup, itemPopupBtn, itemLang;
    MenuBtn sliderBase, sliderSlide;

    MenuBGObj ground1, ground2, clouds1, clouds2, trees1, trees2, treesFar1, treesFar2, moon1;
    MenuBGObj particles[30];
    MenuBGObj particlesSmall[30];

    int logoTex;
    Rect logoRect;
    int fontMain, fontSub, fontPopup, fontData;

    OptionsData opt;
    char menutext[12][128];

    bool optionsActive;
    bool clickHeld;
    bool enterClickGuard;
    bool applyButtonPressed;
    int kepszel, kepmag;
} g_menu;

static void menu_load_texts() {
    for (int i = 0; i < 12; i++) g_menu.menutext[i][0] = 0;
    char path[64];
    StrBuf sb(path, sizeof(path));
    sb.add("LANG/MainMenu/");
    sb.add(g_menu.opt.language);
    sb.add(".txt");
    int len = vfs_read(sb.c_str(), g_fileBuf, sizeof(g_fileBuf) - 1);
    if (len > 0) {
        g_fileBuf[len] = 0;
        LineReader lr(g_fileBuf, len);
        int idx = 0;
        while (!lr.eof() && idx < 12) {
            lr.read_line(g_menu.menutext[idx], 128);
            idx++;
        }
    }
}

static void menu_layout_ui() {
    int w = g_viewW;
    int h = g_viewH;
    g_menu.kepszel = w;
    g_menu.kepmag = h;

    g_menu.itemNew.init_main(tex_load("MENU/MenuItem/menuitem_newgame"),
                             Rect(w / 2 - 200, h / 2 - 100, 400, 50), g_menu.fontMain, g_menu.menutext[0], Colors::GreenYellow());
    g_menu.itemLoad.init_main(tex_load("MENU/MenuItem/menuitem_loadgame"),
                              Rect(w / 2 - 200, h / 2, 400, 50), g_menu.fontMain, g_menu.menutext[1], Colors::Aquamarine());
    g_menu.itemOptions.init_main(tex_load("MENU/MenuItem/menuitem_options"),
                                 Rect(w / 2 - 200, h / 2 + 100, 400, 50), g_menu.fontMain, g_menu.menutext[2], Colors::Orange());
    g_menu.itemExit.init_main(tex_load("MENU/MenuItem/menuitem_exit"),
                              Rect(w / 2 - 200, h / 2 + 200, 400, 50), g_menu.fontMain, g_menu.menutext[3], Colors::Red());
    g_menu.itemBack.init_main(tex_load("MENU/MenuItem/menuitem_back"),
                              Rect(w / 2 + w / 3, h / 2 + h / 3, 100, 100), g_menu.fontSub, g_menu.menutext[9], Colors::Black());

    g_menu.logoTex = tex_load("MENU/MenuArt/logo");
    int lw = tex_w(g_menu.logoTex);
    int lh = tex_h(g_menu.logoTex);
    g_menu.logoRect = Rect(w / 2 - lw / 2, h / 20, lw, lh);

    int tGround = tex_load("MENU/MenuArt/ground");
    int tClouds = tex_load("MENU/MenuArt/clouds");
    int tTrees = tex_load("MENU/MenuArt/trees1");
    int tTreesFar = tex_load("MENU/MenuArt/trees_far1");
    int tMoon = tex_load("MENU/MenuArt/moon");
    int tPart = tex_load("MENU/MenuArt/particle");

    g_menu.ground1.init(tGround, Rect(0, h - 67, w, 67), Vec2(-4, 0), Colors::White());
    g_menu.ground2.init(tGround, Rect(w, h - 67, w, 67), Vec2(-4, 0), Colors::White());
    g_menu.clouds1.init(tClouds, Rect(0, 0, w, h), Vec2(-2, 0), Colors::White());
    g_menu.clouds2.init(tClouds, Rect(w, 0, w, h), Vec2(-2, 0), Colors::White());
    g_menu.trees1.init(tTrees, Rect(0, 0, w, h), Vec2(-3, 0), Colors::White());
    g_menu.trees2.init(tTrees, Rect(w, 0, w, h), Vec2(-3, 0), Colors::White());
    g_menu.treesFar1.init(tTreesFar, Rect(0, 0, w, h), Vec2(-1, 0), Colors::White());
    g_menu.treesFar2.init(tTreesFar, Rect(w, 0, w, h), Vec2(-1, 0), Colors::White());
    g_menu.moon1.init(tMoon, Rect(0, 0, w, h), Vec2(0, 0), Colors::White());

    for (int i = 0; i < 30; i++) {
        g_menu.particles[i].init(tPart, Rect(g_rng.next(w), g_rng.next(h), 100, 100),
                                 Vec2((float)-g_rng.next(-1, 1), (float)g_rng.next(-1, 1)), Colors::Yellow());
        g_menu.particlesSmall[i].init(tPart, Rect(g_rng.next(w), g_rng.next(h), 50, 50),
                                      Vec2((float)-g_rng.next(-1, 1), (float)g_rng.next(-1, 1)), Colors::Yellow());
    }

    // Submenu controls
    g_menu.itemBox.init_sub(tex_load("MENU/MenuItem/menuitem_box"),
                            Rect(w / 2 + w / 3, h / 2 - h / 6, 30, 30), g_menu.opt.fullscreenMode);
    g_menu.itemRes0.init_sub(tex_load("MENU/MenuItem/res_720"),
                             Rect(w / 2 + w / 3, h / 2 - h / 12, 100, 20), g_menu.opt.resMode == 0 ? 1 : 0);
    g_menu.itemRes1.init_sub(tex_load("MENU/MenuItem/res_768"),
                             Rect(w / 2 + w / 3, h / 2 - h / 24, 100, 20), g_menu.opt.resMode == 1 ? 1 : 0);
    g_menu.itemRes2.init_sub(tex_load("MENU/MenuItem/res_1080"),
                             Rect(w / 2 + w / 3, h / 2, 100, 20), g_menu.opt.resMode == 2 ? 1 : 0);
    g_menu.itemPointerStyle.init_sub(tex_load("MENU/MousePointer/arrowselect"),
                                     Rect(w / 2 + w / 3, h / 2 + h / 12, 32, 32), g_menu.opt.pointerStyle);
    g_menu.itemAccept.init_sub(tex_load("MENU/MenuItem/accept"),
                               Rect(w / 2 + w / 6, h / 2 + h / 3, 200, 50), 0);
    g_menu.sliderBase.init_sub(tex_load("MENU/MenuItem/slider_base"),
                               Rect(w / 2 + w / 3, h / 2 + h / 6, 200, 20), 0);
    int slideX = (int)(g_menu.sliderBase.pos.x + g_menu.opt.masterVolume * (float)g_menu.sliderBase.pos.w - 5.0f);
    g_menu.sliderSlide.init_sub(tex_load("MENU/MenuItem/slider_slide"),
                                Rect(slideX, h / 2 + h / 6 - 11, 10, 40), 0);
    g_menu.itemPopup.init_plain(tex_load("MENU/MenuItem/popupmessage"), Rect(w, h, 500, 250));
    g_menu.itemPopupBtn.init_sub(tex_load("MENU/MenuItem/popupbutton"), Rect(w, h, 100, 50), 0);
    g_menu.itemLang.init_sub(tex_load("MENU/MenuItem/language_selector"),
                             Rect(w / 2 + w / 3, h / 2 + h / 4, 100, 20),
                             str_eq(g_menu.opt.language, "langen") ? 0 : 1);
}

static void menu_shift_left() {
    g_menu.itemNew.vel.x = -30;
    g_menu.itemLoad.vel.x = -30;
    g_menu.itemOptions.vel.x = -30;
    g_menu.itemExit.vel.x = -30;
}

static void menu_return_center() {
    int w = g_menu.kepszel;
    g_menu.itemNew.pos.x = w / 2 - g_menu.itemNew.pos.w / 2;
    g_menu.itemLoad.pos.x = w / 2 - g_menu.itemLoad.pos.w / 2;
    g_menu.itemOptions.pos.x = w / 2 - g_menu.itemOptions.pos.w / 2;
    g_menu.itemExit.pos.x = w / 2 - g_menu.itemExit.pos.w / 2;
    g_menu.itemNew.vel.x = 0;
    g_menu.itemLoad.vel.x = 0;
    g_menu.itemOptions.vel.x = 0;
    g_menu.itemExit.vel.x = 0;
    g_menu.optionsActive = false;
}

static void menu_write_new_save() {
    char buf[512];
    StrBuf sb(buf, sizeof(buf));
    sb.add_int_line(1);
    sb.add_line("");
    sb.add_line("");
    sb.add_line("");
    sb.add_line("");
    sb.add_int_line(0);
    sb.add_line("");
    sb.add_line("");
    sb.add_int_line(0);
    sb.add_line("");
    sb.add_int_line(1);
    sb.add_int_line(10);
    sb.add_int_line(10);
    sb.add_int_line(10);
    sb.add_int_line(0);
    sb.add_int_line(597600);
    sb.add_int_line(0);
    sb.add_line("False");
    sb.add_int_line(1);
    sb.add_int_line(10);
    sb.add_int_line(10);
    sb.add_int_line(10);
    sb.add_int_line(0);
    sb.add_int_line(0);
    sb.add_int_line(0);
    vfs_write("DATA/Savedata.txt", sb.c_str(), sb.len);
}

static void menu_update_options(bool leftDown) {
    int w = g_menu.kepszel;
    int h = g_menu.kepmag;

    if (!g_menu.clickHeld) {
        if (g_menu.applyButtonPressed) {
            g_menu.itemPopup.pos.x = w / 2 - g_menu.itemPopup.pos.w / 2;
            g_menu.itemPopup.pos.y = h / 2 - g_menu.itemPopup.pos.h / 2;
            g_menu.itemPopupBtn.pos.x = w / 2 - g_menu.itemPopupBtn.pos.w / 2;
            g_menu.itemPopupBtn.pos.y = h / 2;
            if (g_menu.pointer.hitbox.intersects(g_menu.itemPopupBtn.pos)) {
                g_menu.itemPopupBtn.currentFrame = 1;
                if (leftDown) {
                    g_menu.applyButtonPressed = false;
                    g_menu.clickHeld = true;
                    g_menu.itemPopup.pos.x = w;
                    g_menu.itemPopup.pos.y = h;
                    g_menu.itemPopupBtn.pos.x = w;
                    g_menu.itemPopupBtn.pos.y = h;
                }
            } else {
                g_menu.itemPopupBtn.currentFrame = 0;
            }
        } else {
            if (g_menu.pointer.hitbox.intersects(g_menu.itemBox.pos) && leftDown) {
                g_menu.clickHeld = true;
                g_menu.itemBox.currentFrame = g_menu.itemBox.currentFrame == 0 ? 1 : 0;
                g_menu.opt.fullscreenMode = g_menu.itemBox.currentFrame;
            } else if (g_menu.pointer.hitbox.intersects(g_menu.itemRes0.pos) && leftDown) {
                g_menu.clickHeld = true;
                g_menu.itemRes0.currentFrame = 1;
                g_menu.itemRes1.currentFrame = 0;
                g_menu.itemRes2.currentFrame = 0;
                g_menu.opt.resMode = 0;
            } else if (g_menu.pointer.hitbox.intersects(g_menu.itemRes1.pos) && leftDown) {
                g_menu.clickHeld = true;
                g_menu.itemRes0.currentFrame = 0;
                g_menu.itemRes1.currentFrame = 1;
                g_menu.itemRes2.currentFrame = 0;
                g_menu.opt.resMode = 1;
            } else if (g_menu.pointer.hitbox.intersects(g_menu.itemRes2.pos) && leftDown) {
                g_menu.clickHeld = true;
                g_menu.itemRes0.currentFrame = 0;
                g_menu.itemRes1.currentFrame = 0;
                g_menu.itemRes2.currentFrame = 1;
                g_menu.opt.resMode = 2;
            } else if (g_menu.pointer.hitbox.intersects(g_menu.itemPointerStyle.pos) && leftDown) {
                g_menu.clickHeld = true;
                if (g_menu.itemPointerStyle.currentFrame == 0) {
                    g_menu.itemPointerStyle.currentFrame = 1;
                    g_menu.opt.pointerStyle = 1;
                    g_menu.pointer.tex = tex_load("MENU/MousePointer/arrow2");
                } else {
                    g_menu.itemPointerStyle.currentFrame = 0;
                    g_menu.opt.pointerStyle = 0;
                    g_menu.pointer.tex = tex_load("MENU/MousePointer/arrow1");
                }
            } else if ((g_menu.pointer.hitbox.intersects(g_menu.sliderBase.pos) ||
                        g_menu.pointer.hitbox.intersects(g_menu.sliderSlide.pos)) && leftDown) {
                g_menu.sliderSlide.currentFrame = 1;
                g_menu.sliderBase.currentFrame = 1;
                if (g_menu.pointer.pos.x >= g_menu.sliderBase.pos.left() &&
                    g_menu.pointer.pos.x <= g_menu.sliderBase.pos.right()) {
                    g_menu.sliderSlide.pos.x = g_menu.pointer.pos.x - g_menu.sliderSlide.pos.w / 2;
                }
                g_menu.opt.masterVolume = (float)(g_menu.sliderSlide.pos.center_x() - g_menu.sliderBase.pos.left()) / 200.0f;
                if (g_menu.opt.masterVolume < 0.0f) g_menu.opt.masterVolume = 0.0f;
                if (g_menu.opt.masterVolume > 1.0f) g_menu.opt.masterVolume = 1.0f;
                bgm_volume(g_menu.opt.masterVolume);
            } else if (g_menu.pointer.hitbox.intersects(g_menu.itemLang.pos) && leftDown) {
                g_menu.clickHeld = true;
                if (g_menu.itemLang.currentFrame == 0) {
                    g_menu.itemLang.currentFrame = 1;
                    c_strcpy(g_menu.opt.language, sizeof(g_menu.opt.language), "langhu");
                } else {
                    g_menu.itemLang.currentFrame = 0;
                    c_strcpy(g_menu.opt.language, sizeof(g_menu.opt.language), "langen");
                }
            } else if (g_menu.pointer.hitbox.intersects(g_menu.itemAccept.pos)) {
                g_menu.itemAccept.currentFrame = 1;
                if (leftDown) {
                    g_menu.clickHeld = true;
                    g_menu.opt.pointerStyle = g_menu.itemPointerStyle.currentFrame;
                    save_options(g_menu.opt);
                    apply_options_display(g_menu.opt);
                    menu_load_texts();
                    bool wasOptions = g_menu.optionsActive;
                    menu_layout_ui();
                    g_menu.optionsActive = wasOptions;
                    if (g_menu.optionsActive) {
                        // Keep main buttons off to the left
                        g_menu.itemNew.pos.x = -g_menu.itemNew.pos.w;
                        g_menu.itemLoad.pos.x = -g_menu.itemLoad.pos.w;
                        g_menu.itemOptions.pos.x = -g_menu.itemOptions.pos.w;
                        g_menu.itemExit.pos.x = -g_menu.itemExit.pos.w;
                    }
                    g_menu.applyButtonPressed = true;
                }
            } else {
                g_menu.itemAccept.currentFrame = 0;
            }
        }
    }

    if (!leftDown) {
        g_menu.clickHeld = false;
        g_menu.sliderSlide.currentFrame = 0;
        g_menu.sliderBase.currentFrame = 0;
    }
}

} // anonymous namespace

void menu_enter() {
    load_options(g_menu.opt);
    bgm_play("MENU/Music/menu_music", g_menu.opt.masterVolume);
    menu_load_texts();

    g_menu.fontMain  = font_load("MENU/MenuItem/Mainmenuitems");
    g_menu.fontSub   = font_load("MENU/MenuItem/Submenuitems");
    g_menu.fontPopup = font_load("MENU/MenuItem/Popupfont");
    g_menu.fontData  = font_load("GAME/Stats/data");

    g_menu.pointer.init(g_menu.opt.pointerStyle);
    g_menu.optionsActive = false;
    g_menu.clickHeld = false;
    g_menu.applyButtonPressed = false;
    g_menu.enterClickGuard = (g_input.mouseLeft != 0 || g_input.pad[0].btnA != 0);

    menu_layout_ui();
    js_set_cursor_visible(0);
}

void menu_update(GameState& nextState, bool& loadActive) {
    nextState = STATE_MAINMENU;
    loadActive = false;

    int w = g_menu.kepszel;
    int h = g_menu.kepmag;

    // Update particles
    for (int i = 0; i < 30; i++) {
        MenuBGObj& p = g_menu.particles[i];
        if (p.vel.x == 0) p.vel.x = 1;
        if (p.vel.y == 0) p.vel.y = 1;
        if (g_rng.next(200) == 1) {
            p.vel.x = (float)g_rng.next(-1, 1);
            p.vel.y = (float)g_rng.next(-1, 1);
        }
        if (p.rect.x + p.rect.w < 0 || p.rect.y + p.rect.h < 0 || p.rect.x > w || p.rect.y > h) {
            p.vel.x *= -1; p.vel.y *= -1;
        }
        p.update_particle();

        MenuBGObj& ps = g_menu.particlesSmall[i];
        if (ps.vel.x == 0) ps.vel.x = 1;
        if (ps.vel.y == 0) ps.vel.y = 1;
        if (g_rng.next(300) == 1) {
            ps.vel.x = (float)g_rng.next(-1, 1);
            ps.vel.y = (float)g_rng.next(-1, 1);
        }
        if (ps.rect.x + ps.rect.w < 0 || ps.rect.y + ps.rect.h < 0 || ps.rect.x > w || ps.rect.y > h) {
            ps.vel.x *= -1; ps.vel.y *= -1;
        }
        ps.update_particle();
    }

    // Loop scrolling backgrounds
    if (g_menu.ground1.rect.x + g_menu.ground1.rect.w <= 0) g_menu.ground1.rect.x = g_menu.ground2.rect.w;
    if (g_menu.ground2.rect.x + g_menu.ground2.rect.w <= 0) g_menu.ground2.rect.x = g_menu.ground1.rect.w;
    if (g_menu.trees1.rect.x + g_menu.trees1.rect.w <= 0) g_menu.trees1.rect.x = g_menu.trees2.rect.w;
    if (g_menu.trees2.rect.x + g_menu.trees2.rect.w <= 0) g_menu.trees2.rect.x = g_menu.trees1.rect.w;
    if (g_menu.treesFar1.rect.x + g_menu.treesFar1.rect.w <= 0) g_menu.treesFar1.rect.x = g_menu.treesFar2.rect.w;
    if (g_menu.treesFar2.rect.x + g_menu.treesFar2.rect.w <= 0) g_menu.treesFar2.rect.x = g_menu.treesFar1.rect.w;
    if (g_menu.clouds1.rect.x + g_menu.clouds1.rect.w <= 0) g_menu.clouds1.rect.x = g_menu.clouds2.rect.w;
    if (g_menu.clouds2.rect.x + g_menu.clouds2.rect.w <= 0) g_menu.clouds2.rect.x = g_menu.clouds1.rect.w;

    // Mouse / Gamepad pointer
    g_input.mouseX += (int)(g_input.pad[0].rstickX * 10.0f);
    g_input.mouseY -= (int)(g_input.pad[0].rstickY * 10.0f);
    if (g_input.mouseX < 0) g_input.mouseX = 0;
    if (g_input.mouseY < 0) g_input.mouseY = 0;
    if (g_input.mouseX > w) g_input.mouseX = w;
    if (g_input.mouseY > h) g_input.mouseY = h;

    g_menu.pointer.pos.x = g_input.mouseX;
    g_menu.pointer.pos.y = g_input.mouseY;
    bool rawClick = (g_input.mouseLeft != 0 || g_input.pad[0].btnA != 0);
    if (!rawClick) g_menu.enterClickGuard = false;
    bool leftDown = rawClick && !g_menu.enterClickGuard;

    g_menu.pointer.currentFrame = (g_input.mouseLeft != 0) ? 1 : 0;

    // Main icons
    if (g_menu.itemNew.pos.right() - g_menu.itemNew.pos.w / 2 > 0) {
        if (g_menu.pointer.hitbox.intersects(g_menu.itemNew.pos)) {
            g_menu.itemNew.currentFrame = 1;
            if (leftDown) {
                menu_write_new_save();
                nextState = STATE_SELECTOR;
            }
        } else g_menu.itemNew.currentFrame = 0;
    }

    if (g_menu.itemLoad.pos.right() - g_menu.itemLoad.pos.w / 2 > 0) {
        if (g_menu.pointer.hitbox.intersects(g_menu.itemLoad.pos) && vfs_exists("DATA/Savedata.txt")) {
            g_menu.itemLoad.currentFrame = 1;
            if (leftDown) {
                loadActive = true;
            }
        } else g_menu.itemLoad.currentFrame = 0;
    }

    if (g_menu.itemOptions.pos.right() - g_menu.itemOptions.pos.w / 2 > 0) {
        if (g_menu.pointer.hitbox.intersects(g_menu.itemOptions.pos)) {
            g_menu.itemOptions.currentFrame = 1;
            if (leftDown) {
                menu_shift_left();
                g_menu.optionsActive = true;
                g_menu.clickHeld = true;
            }
        } else g_menu.itemOptions.currentFrame = 0;
    }

    if (g_menu.itemExit.pos.right() - g_menu.itemExit.pos.w / 2 > 0) {
        if (g_menu.pointer.hitbox.intersects(g_menu.itemExit.pos)) {
            g_menu.itemExit.currentFrame = 1;
            if (leftDown) {
                js_request_exit();
            }
        } else g_menu.itemExit.currentFrame = 0;
    }

    if (g_menu.optionsActive) {
        if (g_menu.pointer.hitbox.intersects(g_menu.itemBack.pos)) {
            g_menu.itemBack.currentFrame = 1;
            if (leftDown && !g_menu.clickHeld) {
                menu_return_center();
                g_menu.clickHeld = true;
            }
        } else g_menu.itemBack.currentFrame = 0;
    }

    // Update all items
    g_menu.pointer.update_geom();
    g_menu.itemNew.update_main();
    g_menu.itemLoad.update_main();
    g_menu.itemOptions.update_main();
    g_menu.itemExit.update_main();
    g_menu.itemBack.update_main();

    g_menu.itemBox.update_sub();
    g_menu.itemRes0.update_sub();
    g_menu.itemRes1.update_sub();
    g_menu.itemRes2.update_sub();
    g_menu.itemPointerStyle.update_sub();
    g_menu.itemAccept.update_sub();
    g_menu.sliderBase.update_sub();
    g_menu.sliderSlide.update_sub();
    g_menu.itemPopupBtn.update_sub();
    g_menu.itemLang.update_sub();

    g_menu.ground1.update_bg();
    g_menu.ground2.update_bg();
    g_menu.clouds1.update_bg();
    g_menu.clouds2.update_bg();
    g_menu.treesFar1.update_bg();
    g_menu.treesFar2.update_bg();
    g_menu.trees1.update_bg();
    g_menu.trees2.update_bg();

    if (g_menu.optionsActive) {
        menu_update_options(leftDown);
    }
}

void menu_draw() {
    g_render.reset_transform();
    int w = g_menu.kepszel;
    int h = g_menu.kepmag;

    g_menu.moon1.draw(g_render);
    g_menu.treesFar1.draw(g_render);
    g_menu.treesFar2.draw(g_render);
    g_menu.clouds1.draw(g_render);
    g_menu.clouds2.draw(g_render);

    for (int i = 0; i < 30; i++) g_menu.particlesSmall[i].draw(g_render);

    g_menu.trees1.draw(g_render);
    g_menu.trees2.draw(g_render);
    g_menu.ground1.draw(g_render);
    g_menu.ground2.draw(g_render);

    g_render.draw_sprite(g_menu.logoTex, g_menu.logoRect, Colors::White());

    g_menu.itemNew.draw(g_render);
    g_menu.itemLoad.draw(g_render);
    g_menu.itemOptions.draw(g_render);
    g_menu.itemExit.draw(g_render);

    if (g_menu.optionsActive) {
        g_menu.itemBack.draw(g_render);

        g_render.draw_text(g_menu.fontSub, g_menu.menutext[4], (float)(w / 2), (float)(h / 2 - h / 6), Colors::LightYellow());
        g_menu.itemBox.draw(g_render);
        g_render.draw_text(g_menu.fontSub, g_menu.menutext[5], (float)(w / 2), (float)(h / 2 - h / 12), Colors::LightYellow());
        g_menu.itemRes0.draw(g_render);
        g_menu.itemRes1.draw(g_render);
        g_menu.itemRes2.draw(g_render);
        g_render.draw_text(g_menu.fontSub, g_menu.menutext[6], (float)(w / 2), (float)(h / 2 + h / 12), Colors::LightYellow());
        g_menu.itemPointerStyle.draw(g_render);
        g_render.draw_text(g_menu.fontSub, g_menu.menutext[7], (float)(w / 2), (float)(h / 2 + h / 6), Colors::LightYellow());
        g_menu.sliderBase.draw(g_render);
        g_menu.sliderSlide.draw(g_render);
        g_menu.itemAccept.draw(g_render);
        g_menu.itemLang.draw(g_render);
        g_render.draw_text(g_menu.fontSub, g_menu.menutext[11], (float)(w / 2), (float)(h / 2 + h / 4), Colors::LightYellow());

        float accW = font_measure_w(g_menu.fontSub, g_menu.menutext[8]);
        float accH = font_measure_h(g_menu.fontSub, g_menu.menutext[8]);
        g_render.draw_text(g_menu.fontSub, g_menu.menutext[8],
                           (float)g_menu.itemAccept.pos.center_x() - accW * 0.5f,
                           (float)g_menu.itemAccept.pos.center_y() - accH * 0.5f + 5.0f,
                           Colors::White());

        g_menu.itemPopup.draw(g_render);
        float popW = font_measure_w(g_menu.fontPopup, g_menu.menutext[10]);
        g_render.draw_text(g_menu.fontPopup, g_menu.menutext[10],
                           (float)g_menu.itemPopup.pos.center_x() - popW * 0.5f,
                           (float)(g_menu.itemPopup.pos.center_y() - g_menu.itemPopup.pos.h / 4),
                           Colors::Red());
        g_menu.itemPopupBtn.draw(g_render);
    }

    g_menu.pointer.draw(g_render);
    g_render.draw_text(g_menu.fontData, "\xC2\xA9 Tur\xC3\xA1nszki J\xC3\xA1nos 2012", 5.0f, (float)(h - 20), Colors::White());

    for (int i = 0; i < 30; i++) g_menu.particles[i].draw(g_render);
}

// ============================================================
// PAUSE MENU (faithful port of MENU/Pause/PauseMenuComponent.cs)
// ============================================================
namespace {

struct PauseState {
    char menutext[6][128];
    Rect rec[6];
    int font;
    int bgTex;
    int helpTex;
    PointerObj pointer;
    bool helpDrawable;
    bool clickGuard;
} g_pause;

} // anonymous namespace

void pause_init() {
    OptionsData opt;
    load_options(opt);

    for (int i = 0; i < 6; i++) g_pause.menutext[i][0] = 0;
    char path[64];
    StrBuf sb(path, sizeof(path));
    sb.add("LANG/PauseMenu/");
    sb.add(opt.language);
    sb.add(".txt");
    int len = vfs_read(sb.c_str(), g_fileBuf, sizeof(g_fileBuf) - 1);
    if (len > 0) {
        g_fileBuf[len] = 0;
        LineReader lr(g_fileBuf, len);
        int idx = 0;
        while (!lr.eof() && idx < 6) {
            lr.read_line(g_pause.menutext[idx], 128);
            idx++;
        }
    }

    g_pause.font = font_load("MENU/PauseItem/MenuFont");
    g_pause.bgTex = tex_load("MENU/PauseItem/bg");

    StrBuf hp(path, sizeof(path));
    hp.add("HELP/game/");
    hp.add(opt.language);
    g_pause.helpTex = tex_load(hp.c_str());

    for (int i = 1; i < 6; i++) {
        float mw = font_measure_w(g_pause.font, g_pause.menutext[i]);
        float mh = font_measure_h(g_pause.font, g_pause.menutext[i]);
        g_pause.rec[i] = Rect(
            (int)((float)g_viewW / 2.0f - mw / 2.0f),
            g_viewH / 4 + (g_viewH / 8) * i,
            (int)mw,
            (int)mh
        );
    }

    g_pause.pointer.init(opt.pointerStyle);
    g_pause.helpDrawable = false;
    g_pause.clickGuard = true;
}

void pause_update(GameState& nextState, bool& requestSaveToMap) {
    nextState = STATE_PAUSEMENU;
    requestSaveToMap = false;

    g_input.mouseX += (int)(g_input.pad[0].rstickX * 10.0f);
    g_input.mouseY -= (int)(g_input.pad[0].rstickY * 10.0f);
    if (g_input.mouseX < 0) g_input.mouseX = 0;
    if (g_input.mouseY < 0) g_input.mouseY = 0;
    if (g_input.mouseX > g_viewW) g_input.mouseX = g_viewW;
    if (g_input.mouseY > g_viewH) g_input.mouseY = g_viewH;

    g_pause.pointer.pos.x = g_input.mouseX;
    g_pause.pointer.pos.y = g_input.mouseY;
    bool rawClick = (g_input.mouseLeft != 0 || g_input.pad[0].btnA != 0);
    if (!rawClick) g_pause.clickGuard = false;
    bool click = rawClick && !g_pause.clickGuard;

    g_pause.pointer.currentFrame = (g_input.mouseLeft != 0) ? 1 : 0;
    g_pause.pointer.update_geom();

    if (g_pause.pointer.hitbox.intersects(g_pause.rec[2]) && click && !g_pause.helpDrawable) {
        g_pause.helpDrawable = true;
        g_pause.clickGuard = true;
    } else if (g_pause.helpDrawable && (
        g_input.key_down(KEY_ENTER) || g_input.key_down(KEY_SPACE) ||
        g_input.key_down(KEY_LSHIFT) || g_input.key_down(KEY_ESCAPE) ||
        g_input.pad[0].btnA || g_input.pad[0].btnBack || g_input.pad[0].btnStart)) {
        g_pause.helpDrawable = false;
        g_escapePressed = true;
    }

    if (click && !g_pause.helpDrawable) {
        if (g_pause.pointer.hitbox.intersects(g_pause.rec[1])) {
            nextState = STATE_GAME;
        } else if (g_pause.pointer.hitbox.intersects(g_pause.rec[3])) {
            requestSaveToMap = true;
            nextState = STATE_SELECTOR;
        } else if (g_pause.pointer.hitbox.intersects(g_pause.rec[4])) {
            nextState = STATE_MAINMENU;
        } else if (g_pause.pointer.hitbox.intersects(g_pause.rec[5])) {
            js_request_exit();
        }
    }

    if ((g_input.key_down(KEY_ESCAPE) || g_input.pad[0].btnY) && !g_escapePressed && !g_pause.helpDrawable) {
        nextState = STATE_GAME;
        g_escapePressed = true;
    }
}

void pause_draw() {
    g_render.reset_transform();
    g_render.draw_sprite(g_pause.bgTex, Rect(0, 0, g_viewW, g_viewH), Colors::White());

    if (g_pause.helpDrawable) {
        g_render.draw_sprite(g_pause.helpTex, Rect(0, 0, g_viewW, g_viewH), Colors::White());
    } else {
        float tw = font_measure_w(g_pause.font, g_pause.menutext[0]);
        g_render.draw_text(g_pause.font, g_pause.menutext[0],
                           (float)g_viewW / 2.0f - tw / 2.0f,
                           (float)(g_viewH / 8),
                           Colors::White());

        for (int i = 1; i < 6; i++) {
            Color c = g_pause.rec[i].intersects(g_pause.pointer.hitbox) ? Colors::Red() : Colors::Yellow();
            g_render.draw_text(g_pause.font, g_pause.menutext[i],
                               (float)g_pause.rec[i].x, (float)g_pause.rec[i].y, c);
        }
    }

    g_pause.pointer.draw(g_render);
}
