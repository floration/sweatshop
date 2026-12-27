// menus.h - every screen that isn't the game: title, pause, the end of a run, settings, help, weapons, the tree and the shop.
// Part of main.cpp. Page does the work they share: what the mouse or the keys point at, clicking, buttons, headers.
#pragma once
#include "icons.h"

static const Col SHADE = { .03f, .05f, .08f, .62f }, PANEL = { .06f, .09f, .13f, .92f }, WARM = { .17f, .24f, .30f, .97f },
                 GOLD = { 1.0f, .86f, .24f, 1 };
static const int WICON[W_COUNT] = { IC_REVOLVER, IC_RIFLE, IC_SHIELD, IC_MISSILE, IC_SHOTGUN };
static const int UICON[U_COUNT] = { IC_JUMP, IC_RATE, IC_DMG,  IC_MOVE,  IC_ROPE,   IC_WIRE,
                                    IC_HEART, IC_PET, IC_DASH, IC_SPLIT, IC_BOUNCE, IC_THROW };
static const int PICON[P_COUNT] = { IC_RIFLE, IC_SHIELD, IC_MISSILE, IC_SHOTGUN, IC_ENDLESS, IC_SCAV, IC_SKULL, IC_JUMP,
                                    IC_DASH,  IC_LAND,   IC_WIRE,    IC_CLOUD,   IC_PET,     IC_HEART, IC_CROSS, IC_SWEET,
                                    IC_EYE,   IC_SPITE,  IC_COINS,   IC_TAG,     IC_STORM,   IC_GIFT,  IC_MASK,  IC_TOLL,
                                    IC_HAND,  IC_MAG,    IC_ONE,     IC_LAST,    IC_PIERCE,  IC_WINCH, IC_LONG,  IC_CATAPULT,
                                    IC_COMET, IC_CANNON, IC_BRACED,  IC_REGROW,  IC_LEECH,   IC_GRUDGE, IC_INTEREST, IC_FLAG,
                                    IC_FUEL,  IC_TROPHY, IC_WIND,    IC_CLING,   IC_CHAIN,   IC_STAR,  IC_SHAVE, IC_HOT,
                                    IC_HIGH,  IC_SWIFT, IC_GIFT2,   IC_BOUNTY, IC_ENCORE,  IC_ZONE,   IC_RUSH,  IC_FEAST };

struct Spot {
    int id;
    float x, y, w, h;
};
static std::vector<Spot> g_spots; // everything that could be pointed at in the last frame
static int g_at = -1, g_sure = -1, g_pageKey = -1, g_drag = -1;
static float g_openT, g_atT;
static POINT g_lastC;
static Screen g_back = SC_TITLE; // where the tree goes back to
static int g_treeAt = P_RIFLE, g_bought = -1, g_shopAt = 0, g_pointAt = -1; // g_pointAt: --point, for pictures
static float g_boughtT;

struct Page {
    Ui u;
    int k;
    float W, H, mx, my;
    bool moved, lock, yes;
    struct It {
        bool on, click;
    };
    static void go(int id) {
        if (g_at == id) return;
        g_at = id;
        g_atT = g_t;
        g_sure = -1;
        A.ui(S_UI, .12f);
    }
    // first: what is pointed at when the screen opens. sideways: whether left and right move about.
    Page(int key, int first, bool sideways = true) {
        u.v = &F.ui;
        u.W = R.W;
        u.H = R.H;
        k = UK();
        W = (float)R.W;
        H = (float)R.H;
        POINT c = { g_cursor.x / R.scale, g_cursor.y / R.scale };
        mx = (float)c.x;
        my = (float)c.y;
        moved = c.x != g_lastC.x || c.y != g_lastC.y;
        g_lastC = c;
        lock = yes = false;
        u.whole();
        if (g_uiCheck) {
            g_spots.clear();
            return;
        }
        if (key != g_pageKey) {
            g_pageKey = key;
            g_at = first;
            g_sure = g_drag = -1;
            g_openT = g_atT = g_t;
            g_spots.clear();
        }
        if (g_pointAt >= 0) g_at = g_pointAt;
        // a run can end in the middle of a click, so its screen doesn't listen straight away
        lock = (g_sc == SC_DEAD || g_sc == SC_DONE || g_sc == SC_NEXT) && g_t - g_openT < .4f;
        if (g_hit[VK_UP] || g_hit['W']) nav(0, -1);
        if (g_hit[VK_DOWN] || g_hit['S']) nav(0, 1);
        if (sideways && (g_hit[VK_LEFT] || g_hit['A'])) nav(-1, 0);
        if (sideways && (g_hit[VK_RIGHT] || g_hit['D'])) nav(1, 0);
        yes = !lock && (g_hit[VK_RETURN] || g_hit[VK_SPACE]);
        g_spots.clear();
    }
    static void nav(int dx, int dy) { // to the nearest thing that way, or round to the far end
        const Spot* a = 0;
        for (const Spot& s : g_spots)
            if (s.id == g_at) a = &s;
        if (!a) {
            if (!g_spots.empty()) go(g_spots[0].id);
            return;
        }
        for (int pass = 0; pass < 2; pass++) {
            float best = 1e9f;
            int to = -1;
            for (const Spot& b : g_spots) {
                if (b.id == a->id) continue;
                float cx = b.x + b.w / 2 - a->x - a->w / 2, cy = b.y + b.h / 2 - a->y - a->h / 2, along = cx * dx + cy * dy,
                      gap = dx ? tmax(tmax(b.y - a->y - a->h, a->y - b.y - b.h), 0.0f)
                               : tmax(tmax(b.x - a->x - a->w, a->x - b.x - b.w), 0.0f),
                      off = fabsf(dx ? cy : cx);
                float s = along + gap * 3 + off * .3f;
                if (pass ? along > -1 : along < 3) continue;
                if (s < best) {
                    best = s;
                    to = b.id;
                }
            }
            if (to >= 0) {
                go(to);
                return;
            }
        }
    }
    It item(int id, float x, float y, float w, float h) {
        Spot s = { id, x, y, w, h };
        g_spots.push_back(s);
        bool in = mx >= x && mx < x + w && my >= y && my < y + h && !g_uiCheck;
        if (in && (moved || g_mbHit[0])) go(id);
        It r;
        r.on = g_at == id;
        r.click = !lock && ((in && g_mbHit[0]) || (r.on && yes));
        if (r.click) yes = false;
        return r;
    }
    // Things that can't be taken back want a second click.
    bool twice(int id, const It& i) {
        if (!i.click) return false;
        if (g_sure == id) return true;
        g_sure = id;
        A.ui(S_NO, .25f);
        return false;
    }
    void put(float x, float y, const char* s, Col c, int scale, float room, bool shadow = true) {
        if (g_uiCheck && Ui::width(s, scale) > room) {
            g_uiOut++;
            LOG("  too long: %s", s);
        }
        u.text(x, y, s, c, scale, shadow);
    }
    float bw(const char* s) const { return Ui::width(s, k) + 14.0f * k; }
    It button(int id, float x, float y, const char* s, bool strong) {
        It i = item(id, x, y, bw(s), 15.0f * k);
        u.rect(x, y, bw(s), 15.0f * k, i.on ? PAPER : strong ? LIP : PANEL);
        u.text(x + 7 * k, y + 4 * k, s, i.on || strong ? INK : PAPER, k, false);
        return i;
    }
    float tw() const { return floorf(tmin(W - 20.0f * k, 470.0f * k)); }
    float x0() const { return floorf((W - tw()) / 2); }
    void crowns(float right, float y, int n, int scale) { // the count, with the crown in front of it
        char t[16];
        snprintf(t, sizeof t, "%d", n);
        float w = (float)Ui::width(t, scale * k);
        u.text(right - w, y + (scale == 1 ? 2 : -1) * k, t, GOLD, scale * k);
        icon(u, IC_CROWN, right - w - 15 * k, y, GOLD, k);
    }
    void head(const char* s, bool showCrowns) {
        u.rect(0, 0, W, H, SHADE);
        u.text(x0(), 9.0f * k, s, PAPER, 2 * k);
        u.rect(x0(), 27.0f * k, tw(), (float)k, LIP);
        if (showCrowns) crowns(x0() + tw(), 10.0f * k, cfg.crowns, 2);
    }
};

static int perkCost(int p) {
    return PERKS[p].cost[tmin(cfg.perk[p], PERKS[p].max - 1)];
}
static bool perkOpen(int p) { // does it hang from something you have?
    return PERKS[p].parent < 0 || cfg.perk[PERKS[p].parent] > 0;
}
static bool perkFull(int p) {
    return cfg.perk[p] >= PERKS[p].max;
}
static bool perkCan(int p) {
    return perkOpen(p) && !perkFull(p) && cfg.crowns >= perkCost(p);
}
static bool buyPerk(int p) {
    if (!perkCan(p)) {
        A.ui(S_NO, .35f);
        return false;
    }
    cfg.crowns -= perkCost(p);
    cfg.perk[p]++;
    syncUnlocks();
    saveCfg();
    g_bought = p;
    g_boughtT = g_t;
    A.ui(S_BUY, .5f);
    A.ui(S_LEVEL, .3f, 1.5f);
    LOG("tree: %s %d, %d crowns left", PERKS[p].name, cfg.perk[p], cfg.crowns);
    return true;
}
static int nextPerk() { // the cheapest thing within reach, weapons first
    int best = -1, bc = 999;
    for (int p = 0; p < P_COUNT; p++)
        if (perkOpen(p) && !perkFull(p)) {
            int c = perkCost(p) * 4 - (p <= P_SHOTGUN ? 6 : 0);
            if (c < bc) {
                bc = c;
                best = p;
            }
        }
    return best;
}
static bool perkAny() {
    for (int p = 0; p < P_COUNT; p++)
        if (perkCan(p)) return true;
    return false;
}
static void openTree(int at) {
    if (at >= 0) g_treeAt = at;
    g_back = g_sc;
    g_sc = SC_TREE;
    g_page = 0;
}
static void toTitle() {
    G.running = false;
    g_sc = SC_TITLE;
    g_page = 0;
    g_fade = 1;
    g_menuSeed = g_seed ? g_seed : newSeed();
}

// ------------------------------------------------------------------ small panels
static const char* const KEYS[8][2] = {
    { "right mouse", "throw the rope. let go to fly" }, { "space", "on the rope: reel in. else: jump" },
    { "left mouse", "fire" },                           { "w a s d", "run, and steer" },
    { "r", "reload" },                                  { "ctrl", "slide" },
    { "shift", "dash, once you have it" },              { "tab", "spend points" },
};
static void keysPanel(Page& p, float x, float y, float w, int n) {
    int k = p.k;
    p.u.rect(x, y, w, (9.0f + n * 11) * k, PANEL);
    for (int i = 0; i < n; i++) {
        p.u.text(x + 7 * k, y + (6 + i * 11) * k, KEYS[i][0], LIP, k);
        p.put(x + 78 * k, y + (6 + i * 11) * k, i == 1 && w < 280 * k ? "reel in, or jump" : i == 0 && w < 280 * k ? "throw the rope" : KEYS[i][1],
              PAPER, k, w - 82 * k);
    }
}
static float goalPanel(Page& p, float x, float y, float w) { // what the next few crowns are for
    int g = nextPerk(), k = p.k;
    if (g < 0) return 0;
    char t[64];
    int left = perkCost(g) - cfg.crowns;
    p.u.rect(x, y, w, 28.0f * k, PANEL);
    p.u.rect(x, y, 2.0f * k, 28.0f * k, left <= 0 ? GOLD : C(.25f, .30f, .35f, 1));
    icon(p.u, PICON[g], x + 9 * k, y + 8 * k, left <= 0 ? GOLD : DUSK, k);
    if (left <= 0)
        snprintf(t, sizeof t, "ready in the tree");
    else
        snprintf(t, sizeof t, "%d more crown%s for", left, left == 1 ? "" : "s");
    p.put(x + 27 * k, y + 6 * k, t, left <= 0 ? GOLD : DUSK, k, w - 30 * k);
    p.put(x + 27 * k, y + 16 * k, PERKS[g].name, PAPER, k, w - 30 * k);
    return 34.0f * k;
}
static const char* actName(int lv, int a) {
    const ActDef& d = STAGES[lv].a[a];
    static const char* N[6] = { "hunt", "race", "chase", "beacon", "boss", "two bosses" };
    if (d.kind == A_HUNT && d.ev) return d.ev == EV_ANY ? "surprise" : EVNAME[d.ev];
    return N[d.kind];
}
static float runPanel(Page& p, float x, float y, float w) { // pause: where you are in the stage, and what you have on you
    int k = p.k, n = G.level < LEVELS ? STAGES[G.level].n : 0, own = 0;
    for (int u = 0; u < U_COUNT; u++) own += G.up[u] > 0;
    int per = tmax(1, (int)((w - 10 * k) / (30 * k))), rows = (own + per - 1) / per;
    float h = (22.0f + n * 10 + (rows ? 5 + rows * 15 : 0)) * k;
    y -= h;
    p.u.rect(x, y, w, h, PANEL);
    p.u.within(x, y, w, h);
    char t[96];
    if (G.level < LEVELS)
        snprintf(t, sizeof t, "stage %d of 8, %s", G.level + 1, THEMES[G.level].name);
    else
        snprintf(t, sizeof t, "%s, threat %d", THEMES[G.level].name, G.threat);
    p.put(x + 7 * k, y + 7 * k, t, LIP, k, w - 14 * k);
    float yy = y + 19 * k;
    for (int a = 0; a < n; a++, yy += 10 * k) {
        bool done = G.gate || a < G.act, now = !done && a == G.act;
        p.u.rect(x + 8 * k, yy + 2 * k, 4.0f * k, 4.0f * k, done ? LIME : now ? LIP : C(.25f, .30f, .35f, 1));
        p.u.text(x + 18 * k, yy, actName(G.level, a), done ? DUSK : now ? PAPER : fade(DUSK, .7f), k);
    }
    yy += 3 * k;
    int i = 0;
    for (int u = 0; u < U_COUNT; u++)
        if (G.up[u]) {
            float xx = x + (7 + (i % per) * 30) * k, y2 = yy + (i / per) * 15 * k;
            icon(p.u, UICON[u], xx, y2, PAPER, k);
            p.u.textf(xx + 13 * k, y2 + 3 * k, LIP, k, 0, "%d", G.up[u]);
            i++;
        }
    p.u.whole();
    return h + 6 * k;
}

// ------------------------------------------------------------------ settings and help: pages of the title and pause screens
static void settings() {
    enum { SENS, FOV, SOUND, MUSIC, WIND, PIXELS, ROPE, FULL, VSYNC, N, BACK };
    static const char* NAME[N] = { "mouse speed", "field of view", "sound", "music", "wind",
                                   "pixels",      "rope button",   "screen", "vsync" };
    static const int LN[4] = { 270, 360, 540, 1080 };
    static const char* PX[4] = { "chunky", "coarse", "normal", "sharp" };
    Page p(g_sc * 10 + 1, SENS, false);
    int k = p.k, px = cfg.lines == 270 ? 0 : cfg.lines == 360 ? 1 : cfg.lines == 1080 ? 3 : 2;
    p.head("settings", false);
    float tw = tmin(p.tw(), 330.0f * k), x = floorf((p.W - tw) / 2), lh = floorf(tmin(20.0f * k, (p.H - 60 * k) / N)),
          y = floorf(34.0f * k + (p.H - 60 * k - lh * N) / 2), bx = x + 104 * k, bw = tw - 170 * k;
    if (!g_mb[0]) g_drag = -1;
    int lr = 0;
    if (g_hit[VK_LEFT] || g_hit['A']) lr = -1;
    if (g_hit[VK_RIGHT] || g_hit['D']) lr = 1;
    for (int i = 0; i < N; i++, y += lh) {
        Page::It it = p.item(i, x, y, tw, lh - k);
        p.u.rect(x, y, tw, lh - k, it.on ? WARM : PANEL);
        if (it.on) p.u.rect(x, y, 2.0f * k, lh - k, LIP);
        float ty = floorf(y + (lh - k - 7 * k) / 2);
        p.u.text(x + 9 * k, ty, NAME[i], it.on ? PAPER : DUSK, k);
        char v[24];
        if (i < PIXELS) {
            int* q = i == FOV ? &cfg.fov : i == SOUND ? &cfg.volume : i == MUSIC ? &cfg.music : &cfg.wind;
            float lo = i == FOV ? 50.0f : 0, hi = i == FOV ? 95.0f : 100;
            float f = i == SENS ? logf(tmax(cfg.sens, .1f) / .1f) / logf(50) : (*q - lo) / (hi - lo);
            f = clampf(f, 0, 1);
            bool inBar = p.mx >= bx - 4 * k && p.mx < bx + bw + 4 * k && p.my >= y && p.my < y + lh;
            if (g_mbHit[0] && inBar && !g_uiCheck) g_drag = i;
            if (g_drag == i) {
                f = clampf((p.mx - bx) / bw, 0, 1);
                if (i == SENS)
                    cfg.sens = floorf(.1f * powf(50, f) * 20 + .5f) / 20;
                else
                    *q = (int)((lo + f * (hi - lo)) / 5 + .5f) * 5;
            }
            if (it.on && lr) {
                if (i == SENS)
                    cfg.sens = clampf(cfg.sens + lr * .05f, .05f, 10);
                else
                    *q = (int)clampf(*q + lr * 5.0f, lo, hi);
                A.ui(S_UI, .2f, 1 + .5f * f);
            }
            p.u.rect(bx, ty + 2 * k, bw, 3.0f * k, C(.25f, .30f, .35f, 1));
            p.u.rect(bx, ty + 2 * k, floorf(bw * f), 3.0f * k, it.on ? LIP : DUSK);
            p.u.rect(floorf(bx + bw * f) - k, ty - k, 3.0f * k, 9.0f * k, PAPER);
            if (i == SENS)
                snprintf(v, sizeof v, "%.2f", cfg.sens);
            else
                snprintf(v, sizeof v, "%d", *q);
        } else {
            int step = it.click ? 1 : it.on ? lr : 0;
            if (step) {
                A.ui(S_UI, .3f, 1.4f);
                if (i == PIXELS) {
                    px = (px + step + 4) % 4;
                    cfg.lines = LN[px];
                    R.targetLines = cfg.lines;
                    R.dirty = true;
                }
                if (i == ROPE) cfg.hookToggle ^= 1;
                if (i == FULL) {
                    cfg.fullscreen ^= 1;
                    setFullscreen(cfg.fullscreen != 0);
                }
                if (i == VSYNC) {
                    cfg.vsync ^= 1;
                    R.vsync = cfg.vsync != 0;
                }
            }
            if (i == PIXELS) // four steps, so you see where you are
                for (int q = 0; q < 4; q++)
                    p.u.rect(floorf(bx + q * (bw + 3 * k) / 4), ty + 2 * k, floorf((bw + 3 * k) / 4) - 3 * k, 3.0f * k,
                             q == px ? (it.on ? LIP : DUSK) : C(.25f, .30f, .35f, 1));
            snprintf(v, sizeof v, "%s",
                     i == PIXELS ? PX[px]
                     : i == ROPE ? (cfg.hookToggle ? "click, click" : "hold")
                     : i == FULL ? (cfg.fullscreen ? "full" : "window")
                                 : (cfg.vsync ? "on" : "off"));
        }
        p.u.textf(x + tw - 9 * k, ty, it.on ? PAPER : DUSK, k, 2, "%s", v);
    }
    Page::It b = p.button(BACK, floorf(p.W / 2 - p.bw("done") / 2), floorf(tmin(y + 4 * k, p.H - 17 * k)), "done", true);
    if (b.click || g_hit[VK_ESCAPE]) {
        A.ui(S_UI, .3f, 1.4f);
        g_page = 0;
        saveCfg();
    }
}
static void help() {
    Page p(g_sc * 10 + 2, 0);
    int k = p.k;
    p.head("how to play", false);
    static const char* const RULE[6] = {
        "one life. die anywhere and the climb is over",       "a stage is a few short acts and a boss, then a gate",
        "stay in the air: your multiplier grows with it",     "the ground puts the multiplier back to one",
        "points buy upgrades that last for this run",         "bosses drop crowns. they buy things you keep",
    };
    float x = p.x0(), tw = p.tw(), y = floorf(tmax(34.0f * k, (p.H - 176 * k) / 2 + 8 * k));
    keysPanel(p, x, y, tw, 8);
    y += 103 * k;
    p.u.rect(x, y, tw, 73.0f * k, PANEL);
    for (int i = 0; i < 6; i++) {
        p.u.rect(x + 7 * k, y + (8 + i * 11) * k, 3.0f * k, 3.0f * k, i == 5 ? GOLD : LIP);
        p.put(x + 17 * k, y + (6 + i * 11) * k, RULE[i], PAPER, k, tw - 20 * k);
    }
    Page::It b = p.button(0, x + tw - p.bw("done"), y + 77 * k, "done", true);
    if (b.click || g_hit[VK_ESCAPE]) {
        A.ui(S_UI, .3f, 1.4f);
        g_page = 0;
    }
}

// ------------------------------------------------------------------ title, pause, and the end of a run
static void menu() {
    if (g_page == 1) {
        settings();
        return;
    }
    if (g_page == 2) {
        help();
        return;
    }
    enum { RESUME, PLAY, AGAIN, SETTINGS, TITLE, QUIT, CARRY, PICK, NEXTLV, TREE, HELP };
    bool over = g_sc == SC_DEAD || g_sc == SC_DONE, done = g_sc == SC_DONE;
    Page p(g_sc * 10, over ? AGAIN : g_sc == SC_PAUSE ? RESUME : cfg.run.on ? CARRY : PLAY);
    Ui& u = p.u;
    int k = p.k;
    float W = p.W, H = p.H, x = floorf(tmax(W * .05f, 14.0f * k)), y, pw = floorf(tmin(W * .5f, 260.0f * k)), room = pw - x - 6 * k;
    u.rect(0, 0, pw, H, SHADE);
    u.rect(pw, 0, (float)k, H, LIP);
    u.within(0, 0, pw, H);
    char t[96];
    if (over) {
        char n[32], bn[32];
        num(n, G.score);
        num(bn, cfg.lvBest[tmin(G.level, 8)]);
        y = floorf(H * .06f);
        if (!done)
            snprintf(t, sizeof t, "%s", strcmp(G.deathBy, "the sky") ? "you lost your grip" : "the sky kept you");
        else if (G.level == SECRET)
            snprintf(t, sizeof t, "%s: gone", EDEF[E_TWIN + G.secret].name);
        else if (G.run == RUN_PRACTICE)
            snprintf(t, sizeof t, "level %d, %s: cleared", G.level + 1, THEMES[G.level].name);
        else
            snprintf(t, sizeof t, "you climbed out");
        p.put(x, y, t, DUSK, k, room);
        u.text(x, y + 12 * k, n, PAPER, fit(n, room, 4, k));
        y += 45 * k;
        if (g_rank == 0)
            u.text(x, y, "your best run so far", LIP, k);
        else if (g_rank > 0)
            u.textf(x, y, LIP, k, 0, "number %d on your list", g_rank + 1);
        else if (G.run == RUN_PRACTICE && g_newBest)
            u.text(x, y, "your best on this level", LIP, k);
        else if (G.run == RUN_PRACTICE)
            u.textf(x, y, DUSK, k, 0, "best here %s", bn);
        else if (!done)
            u.textf(x, y, DUSK, k, 0, "killed by %s", G.deathBy);
        y += 13 * k;
        u.textf(x, y, PAPER, k, 0,
                G.level == ENDLESS      ? "endless, threat %d, %d kills"
                : G.level == SECRET     ? "the hollow, %d kills"
                : G.run == RUN_PRACTICE ? "level %d, %d kills"
                                        : "level %d of 8, %d kills",
                G.level == ENDLESS  ? G.threat
                : G.level == SECRET ? G.kills
                                    : G.level + 1,
                G.kills);
        u.textf(x, y + 10 * k, DUSK, k, 0, "%d:%02d alive, %.0f%% in the air", (int)G.lived / 60, (int)G.lived % 60,
                100 * G.airTotal / tmax(G.lived, 1.0f));
        u.textf(x, y + 20 * k, DUSK, k, 0, "%.1f km, top speed %.0f m/s", G.dist / 1000, G.topSpeed);
        y += 34 * k;
        if (G.run != RUN_PRACTICE) {
            icon(u, IC_CROWN, x, y - 2 * k, G.crowns ? GOLD : fade(DUSK, .6f), k);
            u.textf(x + 16 * k, y, G.crowns ? GOLD : DUSK, k, 0, G.crowns > 1 ? "%d crowns won" : G.crowns ? "a crown won" : "no crowns. bosses have them", G.crowns);
            y += 13 * k;
        }
        for (int q = 0; q < 2; q++)
            if (g_note[q][0]) {
                p.put(x, y, g_note[q], LIME, k, room);
                y += 10 * k;
            }
        y += 7 * k;
    } else {
        y = floorf(H * .07f);
        u.text(x, y, "HANG", PAPER, 6 * k, false);
        u.rect(x - 4 * k, y + 45 * k, 146.0f * k, 2.0f * k, DUSK);
        u.flipped(x, y + 50 * k, "TOWN", LIP, 6 * k);
        y += 106 * k;
    }
    bool can = perkAny(), safe = savedRun();
    int act = -1;
    float lh = 15.0f * k;
    auto row = [&](int id, const char* s, bool sure = false) {
        Page::It i = p.item(id, x - 6 * k, y - 4 * k, pw - x, lh);
        bool ask = sure && g_sure == id;
        const char* say = ask ? "this ends the run. sure?" : s;
        if (i.on) u.rect(x - 6 * k, y - 4 * k, pw - x, lh - k, ask ? HURT : LIP);
        p.put(x, y, say, i.on ? INK : id == TREE && can ? GOLD : PAPER, k, room - (id == TREE ? 32 * k : 0), !i.on);
        if (id == TREE) {
            snprintf(t, sizeof t, "%d", cfg.crowns);
            float w = (float)Ui::width(t, k), xx = pw - 12 * k - w;
            u.text(xx, y, t, i.on ? INK : GOLD, k, !i.on);
            icon(u, IC_CROWN, xx - 14 * k, y - 2 * k, i.on ? INK : GOLD, k);
        }
        if (sure ? p.twice(id, i) : i.click) act = id;
        y += lh;
    };
    if (g_sc == SC_PAUSE) {
        row(RESUME, "keep swinging");
        row(AGAIN, "start over", G.run != RUN_PRACTICE);
    } else if (done) {
        if (G.run == RUN_PRACTICE && G.level + 1 < LEVELS && (cfg.practice[G.level + 1] >> G.p.weapon & 1)) {
            snprintf(t, sizeof t, "on to %d, %s", G.level + 2, THEMES[G.level + 1].name);
            char keep[96];
            snprintf(keep, sizeof keep, "%s", t);
            row(NEXTLV, keep);
        }
        row(AGAIN, G.run == RUN_PRACTICE ? "again, new world" : "climb again");
    } else if (g_sc == SC_DEAD)
        row(AGAIN, G.run == RUN_CAMPAIGN ? "again, from the top" : "again");
    else {
        if (cfg.run.on) {
            char keep[96];
            if (cfg.run.level + 1 < LEVELS)
                snprintf(keep, sizeof keep, "carry on: stage %d, %s", cfg.run.level + 2, WNAME[cfg.run.weapon]);
            else
                snprintf(keep, sizeof keep, "carry on: the hollow, %s", WNAME[cfg.run.weapon]);
            row(CARRY, keep);
        }
        row(PLAY, "step off the edge");
    }
    if (g_sc != SC_PAUSE) row(TREE, can ? "the tree: spend" : "the tree");
    if (over) row(PICK, "other weapon, other mode");
    if (!over) {
        row(SETTINGS, "settings");
        row(HELP, "how to play");
    }
    if (g_sc != SC_TITLE) row(TITLE, "title screen", g_sc == SC_PAUSE && !safe && G.run != RUN_PRACTICE);
    if (!over) row(QUIT, "quit", g_sc == SC_PAUSE && !safe && G.run != RUN_PRACTICE);
    if (g_uiCheck && y - 4 * k > H) g_uiOut++;

    // right half
    u.whole();
    float w2 = floorf(tmin(W - pw - 16 * k, 200.0f * k)), xx = W - w2 - 8 * k, yy = H - 8 * k;
    if (g_sc == SC_PAUSE) {
        yy -= runPanel(p, xx, yy, w2);
        snprintf(t, sizeof t, "stage %d waits at its gate", cfg.run.level + 2);
        if (safe) {
            u.rect(xx, yy - 18 * k, w2, 18.0f * k, PANEL);
            p.put(xx + 7 * k, yy - 12 * k, cfg.run.level + 1 < LEVELS ? t : "the hollow waits for you", LIME, k, w2 - 10 * k);
        }
    } else if (!cfg.best[0].score && !over)
        keysPanel(p, xx, yy - 75 * k, w2, 6);
    else {
        int nb = 1;
        for (int i = 1; i < 5; i++) nb += cfg.best[i].score > 0;
        float ph = (22.0f + 11 * nb) * k;
        w2 = tmin(w2, 180.0f * k);
        xx = W - w2 - 8 * k;
        yy -= ph;
        u.rect(xx, yy, w2, ph, PANEL);
        u.within(xx, yy, w2, ph);
        bestTable(u, xx + 7 * k, yy + 7 * k, k, over ? g_rank : -1);
        u.whole();
        yy -= 34 * k;
        goalPanel(p, xx, yy, w2);
    }

    if (over && !p.lock && g_hit['R'] && !g_uiCheck) act = AGAIN;
    if (g_uiCheck) return;
    if (g_sc == SC_PAUSE && g_hit[VK_ESCAPE]) act = RESUME;
    if (act < 0) return;
    A.ui(S_UI, .3f, 1.4f);
    if (act == RESUME) g_sc = SC_PLAY;
    if (act == CARRY) carryOn();
    if (act == AGAIN) again();
    if (act == NEXTLV) {
        g_from = G.level + 1;
        begin(newSeed(), g_from);
    }
    if (act == TREE) openTree(can ? nextPerk() : -1);
    if (act == PLAY) g_sc = SC_PICK;
    if (act == PICK) {
        leave();
        toTitle();
        g_sc = SC_PICK;
    }
    if (act == SETTINGS) g_page = 1;
    if (act == HELP) g_page = 2;
    if (act == TITLE) {
        leave();
        toTitle();
    }
    if (act == QUIT) g_quit = true;
}

// ------------------------------------------------------------------ the tree: a wheel. It grows outwards from the middle, a branch every fifth
struct Wheel {
    float cx, cy, step, half; // middle, how far apart the rings are, half the size of a thing on it
    static float angle(const PerkDef& d) { return (d.branch * 72 + d.turn - 90) * PI / 180; }
    void at(float ring, float a, float& x, float& y) const {
        x = cx + cosf(a) * ring * step;
        y = cy + sinf(a) * ring * step;
    }
    void at(const PerkDef& d, float& x, float& y) const {
        at((float)d.row, angle(d), x, y);
        x = floorf(x);
        y = floorf(y);
    }
};
static void tree() {
    enum { BACK = 900 };
    Page p(g_sc * 10, g_treeAt);
    Ui& u = p.u;
    int k = p.k;
    float W = p.W, H = p.H, pw = 160.0f * k, px = floorf(tmax(10.0f * k, W * .03f)), R = tmin(H / 2 - 5 * k, (W - px - pw - 14 * k) / 2);
    Wheel w;
    w.half = (R > 156 * k ? 10.0f : R > 142 * k ? 9.0f : R > 124 * k ? 8.0f : 7.0f) * k;
    w.step = (R - w.half - 2 * k) / RINGS_OUT;
    w.cx = floorf(tmax(W / 2, px + pw + 6 * k + R));
    w.cy = floorf(H / 2);
    int s = g_uiCheck && g_at >= 0 && g_at < P_COUNT ? g_at : g_treeAt;
    u.rect(0, 0, W, H, SHADE);
    // the ground it stands on: a disc, the branch you are on a little lighter, and its rings
    auto wedge = [&](float a0, float a1, float r0, float r1, Col c) {
        int n = tmax(2, (int)((a1 - a0) * 12));
        for (int i = 0; i < n; i++) {
            float a = a0 + (a1 - a0) * i / n, b = a0 + (a1 - a0) * (i + 1) / n;
            u.quad(w.cx + cosf(a) * r0, w.cy + sinf(a) * r0, w.cx + cosf(a) * r1, w.cy + sinf(a) * r1, w.cx + cosf(b) * r1,
                   w.cy + sinf(b) * r1, w.cx + cosf(b) * r0, w.cy + sinf(b) * r0, c);
        }
    };
    wedge(0, 2 * PI, 0, R, C(.03f, .05f, .08f, .66f));
    float mid = (PERKS[s].branch * 72 - 90) * PI / 180;
    wedge(mid - .2f * PI, mid + .2f * PI, 0, R, C(.45f, .62f, .75f, .13f));
    for (int r = 1; r <= RINGS_OUT; r++) wedge(0, 2 * PI, r * w.step - k * .5f, r * w.step + k * .5f, C(.6f, .7f, .8f, .10f));
    for (int b = 0; b < BRANCHES; b++) {
        float a = (b * 72 - 54) * PI / 180;
        u.line(w.cx + cosf(a) * w.step, w.cy + sinf(a) * w.step, w.cx + cosf(a) * R, w.cy + sinf(a) * R, (float)k, C(.6f, .7f, .8f, .10f));
    }
    // branches first, the ones you have on top of the ones you don't
    for (int pass = 0; pass < 3; pass++)
        for (int i = 0; i < P_COUNT; i++) {
            const PerkDef& d = PERKS[i];
            int state = cfg.perk[i] ? 2 : perkOpen(i) ? 1 : 0;
            if (state != pass) continue;
            Col c = state == 2 ? LIP : state == 1 ? C(.50f, .47f, .43f, 1) : C(.21f, .26f, .31f, 1);
            float a0 = d.parent < 0 ? Wheel::angle(d) : Wheel::angle(PERKS[d.parent]), a1 = Wheel::angle(d), x0, y0, x1, y1;
            w.at(d.row - 1.0f, a0, x0, y0);
            for (int q = 1; q <= 8; q++) { // leaves its parent straight outwards and bends over to its own place
                float t = q / 8.0f;
                w.at(d.row - 1 + t, a0 + (a1 - a0) * smooth(.1f, .9f, t), x1, y1);
                u.line(x0, y0, x1, y1, 2.0f * k, c);
                x0 = x1;
                y0 = y1;
            }
        }
    float core = 11.0f * k;
    wedge(0, 2 * PI, 0, core, LIP);
    icon(u, IC_ROOT, w.cx - 5 * k, w.cy - 5 * k, INK, k);
    int want = -1, own = 0, all = 0;
    for (int i = 0; i < P_COUNT; i++) {
        const PerkDef& d = PERKS[i];
        const float half = w.half;
        float cx, cy;
        w.at(d, cx, cy);
        float x = cx - half, y = cy - half;
        own += cfg.perk[i];
        all += d.max;
        Page::It it = p.item(i, x, y, half * 2, half * 2);
        if (it.click) want = i;
        if (it.on) g_treeAt = i;
        bool open = perkOpen(i), full = perkFull(i), can = perkCan(i);
        float glow = .5f + .5f * sinf(g_t * 4);
        if (it.on) u.rect(x - 2 * k, y - 2 * k, half * 2 + 4 * k, half * 2 + 4 * k, PAPER);
        Col edge = full ? LIP : can ? C(1, .86f * (.75f + .25f * glow), .24f, 1) : open ? C(.50f, .47f, .43f, 1) : C(.21f, .26f, .31f, 1);
        u.rect(x, y, half * 2, half * 2, edge);
        u.rect(x + k, y + k, half * 2 - 2 * k, half * 2 - 2 * k, full ? LIP : can ? C(.26f, .22f, .08f, 1) : C(.07f, .10f, .14f, 1));
        bool pips = d.max > 1;
        icon(u, PICON[i], cx - 5 * k, cy - (pips ? 7 : 5) * k, full ? INK : can ? GOLD : open ? DUSK : fade(DUSK, .40f), k);
        if (pips)
            for (int q = 0; q < d.max; q++)
                u.rect(floorf(cx - (d.max * 5 - 1) * k / 2.0f) + q * 5 * k, cy + 5 * k, 4.0f * k, 2.0f * k,
                       q < cfg.perk[i] ? (full ? INK : LIP) : C(.36f, .40f, .45f, 1));
        if (g_bought == i && g_t - g_boughtT < .5f) { // it lights up
            float a = (g_t - g_boughtT) * 2, r = half + a * 16 * k;
            Col c = fade(GOLD, 1 - a);
            for (int q = 0; q < 24; q++)
                u.line(cx + cosf(q * PI / 12) * r, cy + sinf(q * PI / 12) * r, cx + cosf((q + 1) * PI / 12) * r, cy + sinf((q + 1) * PI / 12) * r,
                       (float)k, c);
        }
    }
    // on the left: what you are pointing at
    const PerkDef& d = PERKS[s];
    char t[64];
    float y = floorf(tmax(10.0f * k, H * .06f)), ty = floorf(tmax(y + 48 * k, H * .30f));
    u.text(px, y, "the tree", PAPER, 2 * k);
    icon(u, IC_CROWN, px, y + 21 * k, GOLD, k);
    snprintf(t, sizeof t, "%d crown%s", cfg.crowns, cfg.crowns == 1 ? "" : "s");
    p.put(px + 16 * k, y + 23 * k, t, GOLD, k, pw - 16 * k);
    u.rect(px, y + 37 * k, pw, (float)k, LIP);
    static const char* const BR[BRANCHES] = { "arms", "rope", "style", "city", "body" };
    u.text(px, ty, BR[d.branch], LIP, k);
    p.put(px, ty + 12 * k, d.name, PAPER, 2 * k, pw);
    int ln = u.wrap(px, ty + 32 * k, d.what, 26, 10.0f * k, DUSK, k);
    if (g_uiCheck && ln > 3) g_uiOut++;
    ty += 68 * k;
    int cost = perkCost(s), left = cost - cfg.crowns;
    if (d.max > 1) {
        u.textf(px, ty, DUSK, k, 0, "you have %d of %d", cfg.perk[s], d.max);
        ty += 11 * k;
    }
    if (perkFull(s))
        u.text(px, ty, "yours for good", LIP, k);
    else {
        icon(u, IC_CROWN, px, ty - 2 * k, perkCan(s) ? GOLD : DUSK, k);
        u.textf(px + 16 * k, ty, perkCan(s) ? GOLD : PAPER, k, 0, "%d", cost);
        if (!perkOpen(s))
            snprintf(t, sizeof t, "first: %s", PERKS[d.parent].name);
        else if (left <= 0)
            snprintf(t, sizeof t, "click to buy it");
        else
            snprintf(t, sizeof t, "%d more to go", left);
        p.put(px, ty + 13 * k, t, perkCan(s) ? GOLD : DUSK, k, pw);
    }
    float by = H - floorf(tmax(10.0f * k, H * .06f)) - 15 * k;
    if (g_uiCheck && ty + 22 * k > by - 12 * k) g_uiOut++;
    u.textf(px, by - 12 * k, fade(DUSK, .8f), k, 0, "%d of %d bought", own, all);
    Page::It b = p.button(BACK, px, by, "back", true);
    if (g_uiCheck) return;
    if (want >= 0) buyPerk(want);
    if (b.click || g_hit[VK_ESCAPE]) {
        A.ui(S_UI, .3f, 1.4f);
        g_sc = g_back;
    }
}

// ------------------------------------------------------------------ what to play, and with what
static void pick() {
    enum { MODE = 10, CAMPAIGN = 10, ENDL, TODAY, HOLLOW, WEAPON = 100, LEVEL = 200, BACK = 300, TREE };
    static const char* WWHAT[W_COUNT] = { "one heavy, dead straight round for every click", "hold to fire. fast and forgiving",
                                          "no gun: ram them. twice the speed, four times the hurt",
                                          "locks on and chases. aim down to launch yourself",
                                          "nine pellets, and a kick. aim down to fly" };
    Page p(g_sc * 10, CAMPAIGN);
    Ui& u = p.u;
    int k = p.k;
    if (!(cfg.weapons >> g_weapon & 1)) g_weapon = W_REVOLVER;
    p.head("one life, one weapon", true);
    float tw = p.tw(), x0 = p.x0(), gp = 4.0f * k, y = floorf(33 * k + tmax(0.0f, (p.H - 236 * k) * .45f));
    char t[128], n[32];
    int act = -1;
    // weapons
    auto col = [&](int i, int n) { return floorf(x0 + (tw + gp) * i / n); }; // n in a row, the last one ending where the line above ends
    float wh = 45.0f * k;
    int shown = g_weapon;
    for (int w = 0; w < W_COUNT; w++) {
        float x = col(w, W_COUNT), ww = col(w + 1, W_COUNT) - gp - x;
        bool own = cfg.weapons >> w & 1, sel = g_weapon == w;
        Page::It it = p.item(WEAPON + w, x, y, ww, wh);
        if (it.on) shown = w;
        u.rect(x, y, ww, wh, sel ? LIP : it.on ? WARM : PANEL);
        if (it.on) u.rect(x, y, ww, (float)k, PAPER);
        Col c = sel ? INK : own ? PAPER : fade(DUSK, .55f);
        icon(u, WICON[w], x + floorf((ww - 22 * k) / 2), y + 6 * k, c, 2 * k);
        float lw = (float)Ui::width(WNAME[w], k);
        if (g_uiCheck && lw + 6 * k > ww) g_uiOut++;
        u.text(x + floorf((ww - lw) / 2), y + 33 * k, WNAME[w], c, k, !sel);
        if (cfg.beat >> w & 1) u.rect(x + ww - 6 * k, y + 3 * k, 3.0f * k, 3.0f * k, sel ? INK : LIME);
        if (!own) icon(u, IC_LOCK, x + ww - 14 * k, y + 2 * k, fade(DUSK, .8f), k);
        if (it.click) {
            if (own) {
                g_weapon = w;
                A.ui(S_UI, .3f, 1.2f);
            } else {
                A.ui(S_UI, .3f, 1.4f);
                openTree(WPERK[w]);
                return;
            }
        }
    }
    y += wh + 4 * k;
    bool own = cfg.weapons >> shown & 1;
    p.put(x0, y, WWHAT[shown], PAPER, k, tw - 74 * k);
    u.textf(x0 + tw, y, !own ? GOLD : cfg.beat >> shown & 1 ? LIME : DUSK, k, 2, "%s",
            !own ? "in the tree" : cfg.beat >> shown & 1 ? "has won" : "yours");
    y += 14 * k;
    // modes
    bool endless = endlessOpen(), hollow = g_weapon < SECRETS && (cfg.found >> g_weapon & 1), saved = cfg.run.on != 0;
    static const char* MN[4] = { "campaign", "endless", "today", "hollow" };
    static const int MI[4] = { IC_CITY, IC_ENDLESS, IC_SUN, IC_HOLLOW };
    float mw = floorf((tw - gp * 3) / 4), mh = 44.0f * k;
    int chars = (int)((mw - 10 * k) / (6 * k));
    if (cfg.dailyDate == today() && cfg.dailyBest > 0) {
        brief(n, cfg.dailyBest);
        snprintf(t, sizeof t, "best %s. race its ghost", n);
    } else
        snprintf(t, sizeof t, "same city for all");
    const char* what[4] = { "eight stages, eight bosses", endless ? "never ends, no caps" : "in the tree", t,
                            hollow ? EDEF[E_TWIN + g_weapon].name : "beat the campaign" };
    const char* info = 0;
    for (int m = 0; m < 4; m++) {
        float x = col(m, 4), mw = col(m + 1, 4) - gp - x;
        bool ok = m == 1 ? endless : m == 3 ? hollow : true;
        Page::It it = p.item(MODE + m, x, y, mw, mh);
        u.rect(x, y, mw, mh, it.on ? (ok ? LIP : WARM) : PANEL);
        bool ink = it.on && ok;
        Col c = ink ? INK : ok ? PAPER : fade(DUSK, .6f);
        icon(u, ok ? MI[m] : IC_LOCK, x + 6 * k, y + 6 * k, c, k);
        p.put(x + 22 * k, y + 8 * k, MN[m], c, k, mw - 24 * k, !ink);
        // the text sits on the button's own color, so no shadow under it: wrap by hand
        const char* s = what[m];
        int ln = 0;
        while (*s) {
            int l = (int)strlen(s), e = l;
            if (l > chars) {
                e = chars;
                while (e > 0 && s[e] != ' ') e--;
                if (!e) e = chars;
            }
            char b[64];
            snprintf(b, sizeof b, "%.*s", e, s);
            u.text(x + 6 * k, y + (23 + ln * 9) * k, b, ink ? INK : m == 1 && !ok ? GOLD : fade(DUSK, ok ? 1 : .7f), k, !ink);
            ln++;
            s += e;
            while (*s == ' ') s++;
        }
        if (g_uiCheck && ln > 2) g_uiOut++;
        if (it.on)
            info = m == 0   ? (saved ? "replaces your saved climb at its first gate" : "a new stage every two or three minutes")
                   : m == 1 ? (ok ? "a boss every second threat level" : "buy it in the tree first")
                   : m == 2 ? "one city a day. nothing from the tree but weapons"
                            : (ok ? "straight down to the secret boss" : "win with this weapon and something wakes up");
        if (it.click) {
            if (ok)
                act = MODE + m;
            else if (m == 1) {
                A.ui(S_UI, .3f, 1.4f);
                openTree(P_ENDLESS);
                return;
            } else
                A.ui(S_NO, .3f);
        }
    }
    y += mh + 6 * k;
    // practice
    p.put(x0, y, "practice a stage this weapon has cleared", DUSK, k, tw);
    y += 11 * k;
    float lh = 20.0f * k;
    for (int l = 0; l < LEVELS; l++) {
        float x = col(l, LEVELS), lw = col(l + 1, LEVELS) - gp - x;
        bool ok = cfg.practice[l] >> g_weapon & 1;
        Page::It it = p.item(LEVEL + l, x, y, lw, lh);
        bool ink = it.on && ok;
        u.rect(x, y, lw, lh, ink ? LIP : it.on ? WARM : PANEL);
        u.textf(x + lw / 2, y + 4 * k, ink ? INK : ok ? PAPER : fade(DUSK, .5f), 2 * k, 1, "%d", l + 1);
        if (it.on) {
            static char li[96];
            if (cfg.lvBest[l] > 0 && ok) {
                brief(n, cfg.lvBest[l]);
                snprintf(li, sizeof li, "%s, best %s", THEMES[l].name, n);
            } else
                snprintf(li, sizeof li, "%s%s", THEMES[l].name, ok ? "" : ": clear it in a campaign");
            info = li;
        }
        if (it.click) {
            if (ok)
                act = LEVEL + l;
            else
                A.ui(S_NO, .3f);
        }
    }
    y += lh + 6 * k;
    float bx = x0 + tw - p.bw("back"), tx = bx - 4 * k - p.bw("tree");
    if (info) p.put(x0, y + 4 * k, info, PAPER, k, tx - x0 - 4 * k);
    Page::It tr = p.button(TREE, tx, y, "tree", perkAny()), b = p.button(BACK, bx, y, "back", false);
    if (g_uiCheck) {
        if (y + 15 * k > p.H) g_uiOut++;
        return;
    }
    if (tr.click) {
        A.ui(S_UI, .3f, 1.4f);
        openTree(-1);
        return;
    }
    if (b.click || g_hit[VK_ESCAPE]) {
        A.ui(S_UI, .3f, 1.4f);
        g_sc = SC_TITLE;
        g_page = 0;
        return;
    }
    // the world you are about to get, grown once you rest on it
    int prev = g_at >= LEVEL && g_at < LEVEL + LEVELS ? g_at - LEVEL : g_at == ENDL ? ENDLESS : g_at == HOLLOW && hollow ? SECRET : 0;
    if (g_t - g_atT > .3f) {
        if (g_at == TODAY)
            G.makeWorld(dailySeed(), 0);
        else if (g_at < WEAPON || g_at >= LEVEL)
            G.makeWorld(g_menuSeed + prev * 7919, prev);
    }
    if (act < 0) return;
    A.ui(S_UI, .3f, 1.4f);
    g_daily = act == TODAY;
    g_run = act == ENDL ? RUN_ENDLESS : act == HOLLOW ? RUN_SECRET : act >= LEVEL ? RUN_PRACTICE : RUN_CAMPAIGN;
    g_from = act == ENDL ? ENDLESS : act == HOLLOW ? SECRET : act >= LEVEL ? act - LEVEL : 0;
    g_secretPick = g_weapon;
    begin(g_daily ? dailySeed() : g_menuSeed, g_from);
}

// ------------------------------------------------------------------ the shop, which is also the stop between stages
static void shop() {
    enum { GO = 50, STOP };
    static const int ORDER[U_COUNT] = { U_RATE,  U_HP,   U_ROPE,  U_DMG,    U_MOVE, U_WIRE,
                                        U_SPLIT, U_JUMP, U_THROW, U_BOUNCE, U_DASH, U_PET };
    static const char* COL[3] = { "gun", "body", "rope" };
    bool next = g_sc == SC_NEXT;
    Page p(g_sc * 10 + (next ? 1000 * (G.level + 1) : 0), g_shopAt);
    Ui& u = p.u;
    int k = p.k;
    float W = p.W, H = p.H, gp = 4.0f * k, cw = floorf(tmin(154.0f * k, (W - 20 * k - gp * 2) / 3)), tw = cw * 3 + gp * 2,
          topH = (next ? 47.0f : 32.0f) * k, ch = floorf(tmin(50.0f * k, (H - topH - 24 * k - gp * 3) / 4)), th = ch * 4 + gp * 3,
          x0 = floorf((W - tw) / 2), spare = tmax(0.0f, H - topH - 24 * k - th), air = floorf(tmin(6.0f * k, spare / 3));
    topH += next ? air * 2 : air;
    float y0 = floorf(topH + (H - topH - 24 * k - th) / 2);
    int chars = (int)((cw - 13 * k) / (6 * k));
    u.rect(0, 0, W, H, C(.03f, .05f, .08f, .70f));
    char n[32], t[96];
    float hy = y0 - topH + 5 * k;
    if (next) {
        u.textf(x0, hy, PAPER, 2 * k, 0, G.level + 1 == LEVELS ? "you climbed out" : "stage %d done", G.level + 1);
        // what the gate gave you, on the right
        float ry = hy - 2 * k;
        num(n, G.bonus);
        u.textf(x0 + tw, ry, LIP, k, 2, "+%s", n);
        if (G.gift >= 0) {
            if (G.gift2 >= 0)
                snprintf(t, sizeof t, "gifts: %s, %s", G.upName(G.gift), G.upName(G.gift2));
            else
                snprintf(t, sizeof t, "gift: %s", G.upName(G.gift));
            u.textf(x0 + tw, ry + 10 * k, LIME, k, 2, "%s", t);
        } else if (g_note[0][0])
            u.textf(x0 + tw, ry + 10 * k, LIME, k, 2, "%s", g_note[0]);
        hy += 18 * k + air;
    }
    brief(n, G.purse);
    u.text(x0, hy, n, LIP, 2 * k);
    float sx = x0 + Ui::width(n, 2 * k) + 8 * k;
    const char* say = G.uncapped() ? "to spend. no limits here" : "to spend, for this run";
    p.put(sx, hy + 6 * k, say, DUSK, k, x0 + tw - sx - 30 * k);
    if (G.crowns) p.crowns(x0 + tw, hy + 2 * k, G.crowns, 1);
    for (int c = 0; c < 3; c++) u.text(x0 + c * (cw + gp), y0 - 9 * k, COL[c], fade(DUSK, .8f), k);
    int want = -1;
    for (int q = 0; q < U_COUNT; q++) {
        int i = ORDER[q];
        float x = x0 + (q % 3) * (cw + gp), y = y0 + (q / 3) * (ch + gp);
        Page::It it = p.item(q, x, y, cw, ch);
        if (it.on) g_shopAt = q;
        if (it.click) want = i;
        bool mx = G.maxed(i), can = !mx && G.purse >= G.cost(i);
        u.rect(x, y, cw, ch, it.on ? WARM : PANEL);
        u.within(x, y, cw, ch);
        if (can || it.on) u.rect(x, y, 2.0f * k, ch, can ? LIP : DUSK);
        icon(u, UICON[i], x + 7 * k, y + 3 * k, mx ? LIME : can ? LIP : fade(DUSK, .7f), k);
        u.text(x + 22 * k, y + 5 * k, G.upName(i), can || mx ? PAPER : DUSK, k);
        snprintf(n, sizeof n, "full");
        if (!mx) brief(n, G.cost(i));
        u.textf(x + cw - 5 * k, y + 5 * k, mx ? LIME : can ? LIP : fade(DUSK, .7f), k, 2, "%s", n);
        if (g_uiCheck && Ui::width(G.upName(i), k) + Ui::width(n, k) + 30 * k > cw) g_uiOut++;
        int ln = u.wrap(x + 7 * k, y + 16 * k, G.upWhat(i), chars, 8.0f * k, fade(DUSK, .9f), k);
        if (g_uiCheck && ln > 2) g_uiOut++;
        if (G.up[i] > UPS[i].max || G.uncapped())
            u.textf(x + cw - 5 * k, y + ch - 9 * k, LIP, k, 2, "x%d", G.up[i]);
        else
            for (int m = 0; m < UPS[i].max; m++)
                u.rect(x + (7 + m * 8) * k, y + ch - 5 * k, 6.0f * k, 3.0f * k, m < G.up[i] ? LIP : C(.25f, .30f, .35f, 1));
        u.whole();
    }
    // on, or back
    float fy = y0 + th + 5 * k;
    const char* gs = !next ? "back to swinging" : G.level + 1 == LEVELS ? "go down" : "go on";
    float gx = x0 + tw - p.bw(gs);
    Page::It go = p.button(GO, gx, fy, gs, true), stop = { false, false };
    if (next) {
        float qx = gx - 4 * k - p.bw("stop here");
        stop = p.button(STOP, qx, fy, "stop here", false);
        float room = qx - x0 - 5 * k;
        if (G.level + 1 < LEVELS) {
            int m = G.level + 1, l = 0;
            snprintf(t, sizeof t, "next: %d, %s", m + 1, THEMES[m].name);
            p.put(x0, fy - k, t, PAPER, k, room);
            for (int a = 0; a < STAGES[m].n; a++) l += snprintf(t + l, sizeof t - l, "%s%s", a ? ", " : "", actName(m, a));
            p.put(x0, fy + 8 * k, t, DUSK, k, room);
        } else
            p.put(x0, fy + 4 * k, "something stirs down there", LIME, k, room);
    } else
        p.put(x0, fy + 4 * k, "bosses toughen as you do", DUSK, k, gx - x0 - 5 * k);
    if (g_uiCheck) {
        if (fy + 15 * k > H || y0 - topH < -.5f) g_uiOut++;
        return;
    }
    if (want >= 0) G.buy(want);
    if (next && (stop.click || (g_hit[VK_ESCAPE] && !p.lock))) { // it is saved: the title screen offers to carry on
        A.ui(S_UI, .3f, 1.4f);
        leave();
        toTitle();
        return;
    }
    if (((g_hit[VK_TAB] || g_hit['B']) && !p.lock) || (g_hit[VK_ESCAPE] && !next) || go.click) {
        A.ui(S_UI, .3f, 1.4f);
        if (next) {
            saveRun();
            G.enter(G.level + 1 == LEVELS ? SECRET : G.level + 1);
            arrive();
        } else {
            g_sc = SC_PLAY;
            memset(g_mb, 0, sizeof g_mb);
        }
    }
}
