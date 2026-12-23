// tests.h - pictures and bot nights, started by build.bat when there is a test.req. No window, no sound, no input.
#pragma once
#include "app.h"
#include "bot.h"

static App P;
static Renderer R;

static void snap(FrameDesc& f, const char* name) {
    snprintf(R.shotPath, sizeof R.shotPath, "shots/%s.png", name);
    R.draw(f);
}
static void sendLand() {
    if (!P.landDirty) return;
    P.landDirty = false;
    P.g.land.pack(P.packed);
    R.setLand(P.packed.data());
}
static void page(int pg, const char* name, float secs = .5f) {
    P.go(pg);
    P.fade = 0;
    float uw = (float)R.W / R.uiScale(), uh = (float)R.H / R.uiScale();
    for (int i = 0; i < 2; i++) P.frame(secs, Input(), R.W, R.H, uw, uh, false);
    sendLand();
    snap(P.f, name);
}
static void shotModels() {
    FrameDesc& F = P.f;
    Draw& D = P.s.D;
    for (int k = 0; k < E_COUNT; k++) {
        F.clear();
        F.time = 1;
        F.ground = false;
        F.air = airStudio();
        float tall = FOE_TALL[k], wide = k == E_HOUSE ? 13 : k == E_VAN ? 6 : k == E_CLOCK ? 4 : tall * 1.15f + .3f, dist = tmax(tall, wide * .8f) * 3.2f;
        P.s.look(F, V(100, tall * .5f + dist * .22f, 100 + dist), 0, -.22f, 0, .65f, R.W, R.H);
        for (int i = 0; i < 4; i++) {
            Puppet p = {};
            p.kind = k;
            p.size = 1;
            p.pos = V(100 + (i % 2 - .5f) * wide * 1.15f, (i / 2 ? -tall * .62f : tall * .62f), 100);
            if (k == E_BOOKBAT || k == E_BROLLY || k == E_BOOMLOON) p.pos.y += tall * .4f;
            p.yaw = i == 0 ? PI : i == 1 ? PI * .72f : i == 2 ? PI * .5f : .5f;
            p.walk = 1 + i * 1.3f;
            p.t = i * .7f + .3f;
            p.act = i == 1 ? 1.0f : 0;
            p.n = 3;
            p.alt = i == 2 && (k == E_GNOME || k == E_BROLLY);
            p.aim = V(0, -1, -.4f);
            p.elite = i == 3;
            p.fat = i * .3f;
            D.creature(F, p, 20);
        }
        char n[64];
        snprintf(n, sizeof n, "foe%02d", k);
        D.pickLights(F);
        snap(F, n);
    }
}
static void shotWorld() {
    static const float T[6] = { 0, .06f, .4f, .4f, .97f, .3f };
    for (int th = 0; th < 6; th++) {
        P.seed = 1000 + th;
        P.newLand(th);
        sendLand();
        for (int s = 0; s < 2; s++) {
            FrameDesc& F = P.f;
            F.clear();
            F.time = 10 + th;
            F.air = airAt(s == 1 ? .45f : T[th]);
            P.s.look(F, P.g.land.start + V(0, 1.7f, 0), P.titleYaw + s * 2.1f, .03f, 0, 1.15f, R.W, R.H);
            P.s.world(F, P.g.land);
            P.s.D.motes(F, P.g.land);
            P.s.D.pickLights(F);
            char n[64];
            snprintf(n, sizeof n, "world%d%d", th, s);
            snap(F, n);
        }
    }
}
static void shotFont() {
    FrameDesc& F = P.f;
    F.clear();
    F.ground = false;
    F.air = airStudio();
    P.s.look(F, V(100, 100, 100), 0, 0, 0, 1, R.W, R.H);
    P.u.begin(&F.ui, (float)R.W, (float)R.H, 0);
    P.u.rect(0, 0, 960, 540, PAPER);
    const char* L[6] = { "ABCDEFGHIJKLMNOPQRSTUVWXYZ", "abcdefghijklmnopqrstuvwxyz", "0123456789 .,!?'\":;-+%/()&*=<>_", "The quick brown fox jumps over a lazy dog.", "GNASHER  Mr. Drippy  HOME SWEET HOME", "Wound up at eight o'clock sharp. Alone it is funny." };
    float y = 12;
    for (int i = 0; i < 6; i++) P.u.text(12, y, L[i], INK, 1), y += 16;
    for (int i = 0; i < 4; i++) P.u.text(12, y, L[i], INK, 2), y += 30;
    P.u.text(12, y, L[4], TOMATO, 3), y += 44;
    P.u.text(12, y, "ZONKERS 1234", MUSTARD, 6, 0, 1), y += 80;
    P.u.text(12, y, "GOOD morning?", TEAL, 4, 0, 1);
    for (int m = W_NAILER, i = 0; m <= I_PHONE; m++, i++) P.u.icon(m, 610 + (i % 9) * 37, 210 + (i / 9) * 37), P.u.icon(m, 610 + (i % 9) * 37, 400 + (i / 9) * 26, 1, 1, true);
    snap(F, "font");
}
static void shotMenus() {
    page(PG_TITLE, "menu_title", 1.2f);
    P.m.coins = 640;
    P.m.person[1] = P.m.person[3] = true;
    P.m.place[1] = true;
    P.m.perk[0] = 3, P.m.perk[4] = 1, P.m.perk[8] = 1;
    P.m.chore[0] = P.m.chore[1] = P.m.chore[4] = true;
    P.m.best[0] = 512;
    for (int& s : P.m.seen) s = 12;
    page(PG_PEOPLE, "menu_people");
    page(PG_PLACES, "menu_places");
    page(PG_SHED, "menu_shed");
    page(PG_CHORES, "menu_chores");
    page(PG_OPTIONS, "menu_options");
    page(PG_HELP, "menu_help");
    P.guide = E_CLOCK;
    page(PG_GUIDE, "menu_guide");
    P.guide = E_HOUSE;
    page(PG_GUIDE, "menu_guide2");
}
static void playFor(Bot& b, float until, bool godly) {
    const float dt = 1 / 60.0f;
    float uw = (float)R.W / R.uiScale(), uh = (float)R.H / R.uiScale();
    (void)uw, (void)uh;
    while (P.g.now < until && P.g.mode != MD_DEAD && P.g.mode != MD_DAWN) {
        if (P.g.mode == MD_CARDS) b.pick(P.g);
        if (P.g.mode == MD_BOX) P.g.closeBox();
        if (godly) P.g.me.hp = tmax(P.g.me.hp, P.g.me.maxHp * .5f);
        P.g.update(dt, b.play(P.g, dt));
        P.s.live(P.g.land, P.g.me.pos, len(P.g.me.vel), dt);
        P.g.cues.clear();
    }
}
static void shotGame(int st) {
    P.place = st;
    P.person = 0;
    P.m.place[st] = true;
    P.startNight();
    sendLand();
    Bot b;
    float uw = (float)R.W / R.uiScale(), uh = (float)R.H / R.uiScale();
    static const float AT[9] = { 20, 100, 215, 262, 400, 505, 640, 700, 872 };
    for (int i = 0; i < 9; i++) {
        playFor(b, AT[i], true);
        if (P.g.mode != MD_PLAY && P.g.mode != MD_CARDS && P.g.mode != MD_BOX) break;
        // look at the crowd
        for (int k = 0; k < 4; k++) {
            if (P.g.mode == MD_CARDS) b.pick(P.g);
            if (P.g.mode == MD_BOX) P.g.closeBox();
            P.fade = 0;
            P.t = P.g.now;
            P.frame(1 / 60.0f, b.play(P.g, 1 / 60.0f), R.W, R.H, uw, uh, true);
        }
        char n[64];
        snprintf(n, sizeof n, "game%d_%d", st, i);
        snap(P.f, n);
        u32 a = 0, c = 0;
        for (int m = 0; m < M_COUNT; m++) a += (u32)(P.f.inst[0][m].size() + P.f.inst[3][m].size()), c += (u32)P.f.inst[2][m].size();
        LOG("%s: t %.0f mobs %u inst %u shadow %u fx %u ui %u lvl %d", n, P.g.now, (u32)P.g.mobs.size(), a, c, (u32)P.f.fx.size(), (u32)P.f.ui.size(), P.g.me.level);
        if (i == 1 || i == 4) {
            P.g.owed = 1;
            P.g.deal();
            P.g.mode = MD_CARDS;
            for (int k = 0; k < 30; k++) P.frame(1 / 60.0f, Input(), R.W, R.H, uw, uh, false);
            snprintf(n, sizeof n, "cards%d_%d", st, i);
            snap(P.f, n);
            b.pick(P.g);
        }
        if (i == 5) {
            for (WSlot& w : P.g.guns) w.lvl = WMAX, P.g.pass[WEAPS[w.id].pair] = 1;
            P.g.openBox(3);
            for (int k = 0; k < 160; k++) P.frame(1 / 60.0f, Input(), R.W, R.H, uw, uh, false);
            snprintf(n, sizeof n, "box%d", st);
            snap(P.f, n);
            P.g.closeBox();
            P.go(PG_PAUSE);
            P.frame(.1f, Input(), R.W, R.H, uw, uh, false);
            snprintf(n, sizeof n, "pause%d", st);
            snap(P.f, n);
            P.go(PG_PLAY);
        }
    }
    P.g.mode = MD_DEAD;
    P.g.killer = E_WASHER;
    P.overT = 2.5f;
    P.page = PG_PLAY;
    for (int k = 0; k < 3; k++) P.frame(1 / 60.0f, Input(), R.W, R.H, uw, uh, true), P.fade = 0;
    char n[64];
    snprintf(n, sizeof n, "over%d", st);
    snap(P.f, n);
}
// How far does a bot get? perks: 0 nothing bought, 1 everything
static void bots(int st, float skill, float perks, int nights) {
    float total = 0;
    int dawns = 0;
    for (int i = 0; i < nights; i++) {
        P.m.reset();
        for (int k = 0; k < K_COUNT; k++) P.m.perk[k] = (int)(PERKS[k].max * perks + .01f);
        P.m.nights = 5;
        P.place = st;
        P.person = i % CHARS;
        P.seed = 7000 + i * 77 + st * 1000;
        P.startNight();
        Bot b;
        b.skill = skill;
        b.r = 99 + i;
        int lv[4] = {}, most = 0;
        double hurtBy[E_COUNT] = {};
        const float dt = 1 / 60.0f;
        int guard = 0;
        LARGE_INTEGER fq, t0, t1;
        QueryPerformanceFrequency(&fq);
        QueryPerformanceCounter(&t0);
        while (P.g.mode != MD_DEAD && P.g.mode != MD_DAWN && guard++ < 60 * 60 * 22) {
            if (P.g.mode == MD_CARDS) b.pick(P.g);
            if (P.g.mode == MD_BOX) P.g.closeBox();
            P.g.update(dt, b.play(P.g, dt));
            P.g.cues.clear();
            most = tmax(most, (int)P.g.mobs.size());
            for (int k = 0; k < 4; k++)
                if (!lv[k] && P.g.now > (k + 1) * 180) lv[k] = P.g.me.level;
        }
        QueryPerformanceCounter(&t1);
        (void)hurtBy;
        const Game& g = P.g;
        total += g.now;
        dawns += g.won;
        char w[256] = "";
        for (const WSlot& q : g.guns) {
            size_t L = strlen(w);
            snprintf(w + L, sizeof w - L, " %s%d%s:%.0fk", WEAPS[q.id].name, q.lvl, q.evo ? "*" : "", q.dealt / 1000);
        }
        LOG("st%d p%d sk%.1f pk%.1f: %4.0f s %s lvl %d (3m %d 6m %d 9m %d 12m %d) kills %d coins %d most %d by %s hurt %.0f | %.2f ms/step |%s", st, P.person, skill, perks, g.now, g.won ? "DAWN" : "dead", g.me.level, lv[0], lv[1], lv[2], lv[3], g.me.kills, g.me.coins, most,
            g.killer >= 0 ? FOES[g.killer].name : "-", g.dealtMe, (t1.QuadPart - t0.QuadPart) * 1000.0 / fq.QuadPart / tmax(1, guard), w);
    }
    LOG("== stage %d skill %.1f perks %.1f: average %.0f s, %d of %d dawns", st, skill, perks, total / nights, dawns, nights);
}
static int runTests(const char* cmd) {
    char lg[256];
    snprintf(lg, sizeof lg, "obj/test_%u.log", (unsigned)GetCurrentProcessId());
    g_log = fopen(lg, "w");
    P.init(4242);
    if (const char* b = strstr(cmd, "--bots")) {
        int st = 0, n = 4;
        float sk = 1, pk = 0;
        sscanf(b + 6, "%d %f %f %d", &st, &sk, &pk, &n);
        bots(st, sk, pk, n);
        return 0;
    }
    if (strstr(cmd, "--sound")) { // is every sound there, and does the band behave?
        static Audio A;
        A.synth();
        for (int i = 0; i < S_COUNT; i++) {
            double e = 0;
            for (float x : A.snd[i]) e += x * x;
            LOG("sound %2d: %.2f s rms %.3f", i, A.snd[i].size() / 44100.0, sqrt(e / tmax((size_t)1, A.snd[i].size())));
        }
        for (int q = 0; q < 3; q++) {
            A.band.want = q * .5f;
            A.band.boss = q == 2;
            float pk = 0, l, r;
            double e = 0;
            for (int i = 0; i < 44100 * 20; i++) A.band.render(l, r), pk = tmax(pk, tmax(fabsf(l), fabsf(r))), e += l * l;
            LOG("band %d: peak %.2f rms %.3f", q, pk, sqrt(e / 44100 / 20));
        }
        return 0;
    }
    R.W = 960;
    R.H = 540;
    R.vsync = false;
    R.init(0, 0, true, false, 540);
    if (strstr(cmd, "models")) shotModels();
    if (strstr(cmd, "world")) shotWorld();
    if (strstr(cmd, "font")) shotFont();
    if (strstr(cmd, "menus")) sendLand(), shotMenus();
    if (const char* q = strstr(cmd, "game")) shotGame(atoi(q + 4));
    LOG("validation errors %d", g_validationErrors);
    R.shutdown();
    return g_validationErrors ? 2 : 0;
}
