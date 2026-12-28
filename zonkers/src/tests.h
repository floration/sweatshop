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
        float tall = FOE_TALL[k], wide = tmax(foeWide(k), tall * 1.15f + .3f), dist = tmax(tall, wide * .8f) * 3.2f;
        P.s.look(F, V(100, tall * .5f + dist * .22f, 100 + dist), 0, -.22f, 0, .65f, R.W, R.H);
        for (int i = 0; i < 4; i++) {
            Puppet p = {};
            p.kind = k;
            p.size = 1;
            p.pos = V(100 + (i % 2 - .5f) * wide * 1.15f, (i / 2 ? -tall * .62f : tall * .62f), 100);
            if (hovers(k)) p.pos.y += tall * .4f;
            p.yaw = i == 0 ? PI : i == 1 ? PI * .72f : i == 2 ? PI * .5f : .5f;
            p.walk = 1 + i * 1.3f;
            p.t = i * .7f + .3f;
            p.act = i == 1 ? 1.0f : 0;
            p.n = 3;
            p.alt = (i == 2 && (k == E_GNOME || k == E_BROLLY || k == E_MIMIC)) || (i == 1 && k == E_SLOUCH);
            if (k == E_SLOUCH && i == 3) p.yaw = .3f;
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
    while (P.g.now < until && P.g.mode != MD_DEAD) {
        if (P.g.mode == MD_CARDS) b.pick(P.g);
        if (P.g.mode == MD_BOX) P.g.closeBox();
        if (godly) P.g.me.hp = tmax(P.g.me.hp, P.g.me.maxHp * .5f);
        P.g.update(dt, b.play(P.g, dt));
        P.s.live(P.g.land, P.g.me.pos, len(P.g.me.vel), dt, P.g.bang);
        P.g.bang = 0;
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
    static const float AT[13] = { 20, 100, 215, 262, 400, 505, 640, 700, 872, 902, 990, 1083, 1500 };
    for (int i = 0; i < 13; i++) {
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
        if (i == 1 || i == 4 || i == 12) {
            if (i == 12) { // nothing left to learn
                for (WSlot& w : P.g.guns) w.lvl = WMAX;
                for (int& k : P.g.pass) k = k ? PMAX : 0;
            }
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
// Every gun at rest, going off, being reloaded and looked through
static void shotGuns() {
    P.place = 0;
    P.startNight();
    sendLand();
    float uw = (float)R.W / R.uiScale(), uh = (float)R.H / R.uiScale();
    Input in = {};
    in.yaw = P.g.me.yaw;
    in.pitch = .02f;
    auto run = [&](int n) {
        for (int i = 0; i < n; i++) {
            P.fade = 0;
            P.g.me.hp = P.g.me.maxHp;
            P.g.spawnT = 5;
            P.frame(1 / 60.0f, in, R.W, R.H, uw, uh, true);
            in.trigger = in.load = false;
            in.pick = 0;
            P.g.cues.clear();
        }
    };
    P.g.hand.have = AR_COUNT;
    for (int a = 0; a < AR_COUNT; a++) {
        char n[64];
        auto pic = [&](const char* w) {
            snprintf(n, sizeof n, "gun%d_%s", a, w);
            snap(P.f, n);
        };
        in.pick = a + 1;
        run(40);
        pic("rest");
        in.fire = in.trigger = true;
        run(a == AR_SLING ? 34 : 2);
        pic("fire");
        in.fire = false;
        run(a == AR_SLING ? 3 : a == AR_RIFLE ? 18 : 6);
        pic("after");
        run(60);
        in.aim = true;
        run(20);
        pic("zoom");
        in.aim = false;
        run(20);
        if (a == AR_SLING) continue;
        in.load = true;
        run((int)(ARMS[a].load * 60 * .25f));
        pic("load1");
        run((int)(ARMS[a].load * 60 * .35f));
        pic("load2");
        run(130);
    }
}
// The things that stand around, each from close by
static void shotToys() {
    P.place = 0;
    P.startNight();
    P.g.rain = 0;
    sendLand();
    auto look = [&](vec3 p, float d, float up, float yaw, const char* name) {
        FrameDesc& F = P.f;
        F.clear();
        F.time = 10;
        F.air = airAt(.03f);
        vec3 c = canon(p - dirFrom(yaw, 0) * d + V(0, up, 0)), t = delta(p + V(0, .6f, 0), c);
        c.y = tmax(c.y, P.g.land.ground(c.x, c.z) + 1);
        t = delta(p + V(0, .6f, 0), c);
        P.s.look(F, c, yawOf(t), pitchOf(t), 0, .9f, R.W, R.H);
        P.s.world(F, P.g.land);
        P.s.night(F, P.g);
        P.s.D.motes(F, P.g.land);
        P.s.D.pickLights(F);
        snap(F, name);
    };
    if (P.g.stands[0].p.x != 0) look(P.g.stands[0].p, 3.4f, 1.6f, P.g.stands[0].yaw + PI + .5f, "toy_stand");
    for (const Spot& s : P.g.spots)
        if (s.kind == SP_TRAMP) {
            look(s.p, 4.5f, 2, 1, "toy_tramp");
            break;
        }
    for (const Toy& q : P.g.toys)
        if (q.kind == TY_DUCK) {
            look(q.p, 2.6f, .5f, q.yaw + 2.6f, "toy_duck");
            break;
        }
    static const int M[8] = { M_GRILL, M_POOL, M_HOOP, M_PICNIC, M_SWING, M_MANHOLE, M_SPRINK, M_CONES };
    for (int k = 0; k < 8; k++) {
        int n = 0;
        const Thing* f = 0;
        for (const Thing& t : P.g.land.things)
            if (t.mesh == M[k]) n++, f = f ? f : &t;
        LOG("yard mesh %d: %d", k, n);
        char b[32];
        snprintf(b, sizeof b, "toy_yard%d", k);
        if (f) look(f->p, k == 2 || k == 4 ? 6.5f : 4, k == 2 ? 2.8f : 1.8f, f->yaw + PI + .6f, b);
    }
    P.g.picks.push_back({ PK_CASE, 1, P.g.land.start + dirFrom(P.g.me.yaw, 0) * 6 + V(0, 1.4f, 0), V(0, 0, 0), 1, false, false });
    look(P.g.picks.back().p + V(0, 1, 0), 6, .2f, P.g.me.yaw, "toy_case");
    P.f.clear();
    P.f.time = 10;
    P.f.air = airAt(.03f);
    float a = 10 * .012f + P.g.land.seed % 7;
    vec3 b = V(WORLD * .5f + cosf(a) * WORLD * .27f, P.g.land.start.y + 74, WORLD * .5f + sinf(a) * WORLD * .27f), c = canon(b + V(45, -40, 10));
    vec3 t = delta(b, c);
    P.s.look(P.f, c, yawOf(t), pitchOf(t), 0, .7f, R.W, R.H);
    P.s.world(P.f, P.g.land);
    P.s.D.motes(P.f, P.g.land);
    P.s.D.pickLights(P.f);
    snap(P.f, "toy_blimp");
}
static void shotMarks() { // the short lines over things worth walking to, by night and by day, next to a box
    P.place = 0;
    P.seed = 1000;
    P.startNight();
    sendLand();
    Game& g = P.g;
    vec3 c = g.land.start, a = dirFrom(g.me.yaw, 0), r = V(-a.z, 0, a.x);
    auto on = [&](float d, float s, float up) {
        vec3 p = c + a * d + r * s;
        p.y = g.land.ground(p.x, p.z) + up;
        return p;
    };
    static const int K[3] = { PK_BURGER, PK_MAGNET, PK_BOX };
    for (int k = 0; k < 3; k++) g.picks.push_back({ K[k], 1, on(12, k * 3.0f - 1, .4f), V(0, 0, 0), 1, false, false });
    g.picks.push_back({ PK_BURGER, 0, on(45, 2, .4f), V(0, 0, 0), 1, false, false });
    g.spots.push_back({ SP_VEND, on(12, -4, 0), g.me.yaw + PI, 0, 3, -1 });
    g.spots.push_back({ SP_PHONE, on(12, -7, 0), g.me.yaw + PI, 0, 0, -1 });
    g.spots.push_back({ SP_PHONE, on(9, 7, 0), g.me.yaw + PI, 0, 2, -1 }); // answered: no line
    for (int k = 0; k < 2; k++) {
        FrameDesc& F = P.f;
        F.clear();
        F.time = 10;
        F.air = airAt(k ? 1.5f : .4f);
        P.s.look(F, canon(on(0, 0, 1.62f)), g.me.yaw, .10f, 0, 1.2f, R.W, R.H);
        P.s.world(F, g.land);
        P.s.night(F, g);
        P.s.D.pickLights(F);
        snap(F, k ? "marks_day" : "marks_night");
    }
}
static void shotGrudge() { // a wave that takes too long, and what the screen says about it
    P.place = 0;
    P.seed = 1000;
    P.startNight();
    sendLand();
    Bot b;
    playFor(b, 420, true);
    float uw = (float)R.W / R.uiScale(), uh = (float)R.H / R.uiScale();
    P.g.grudge = 3;
    for (int k = 0; k < 2; k++) {
        if (k) P.g.waveT = P.g.patience() - .01f, P.g.lull = 0, P.g.waveKills = 0;
        else P.g.waveT = P.g.patience() - 9, P.g.lull = 0, P.g.waveKills = 0;
        for (int i = 0; i < 30; i++) {
            if (P.g.mode == MD_CARDS) b.pick(P.g);
            if (P.g.mode == MD_BOX) P.g.closeBox();
            P.g.me.hp = P.g.me.maxHp * .6f;
            P.fade = 0;
            P.frame(1 / 60.0f, b.play(P.g, 1 / 60.0f), R.W, R.H, uw, uh, true);
            P.g.cues.clear();
        }
        snap(P.f, k ? "grudge2" : "grudge1");
    }
}
// How far does a bot get? perks: 0 nothing bought, 1 everything
static void bots(int st, float skill, float perks, int nights, bool met) { // met: has seen everybody on earlier nights
    float total = 0;
    int dawns = 0;
    for (int i = 0; i < nights; i++) {
        P.m.reset();
        for (int k = 0; k < K_COUNT; k++) P.m.perk[k] = (int)(PERKS[k].max * perks + .01f);
        P.m.nights = met ? 5 : 0;
        for (int& q : P.m.seen) q = met;
        P.place = st;
        P.person = i % CHARS;
        P.seed = 7000 + i * 77 + st * 1000;
        P.startNight();
        Bot b;
        b.skill = skill;
        b.r = 99 + i;
        int lv[4] = {}, most = 0, got[AR_COUNT] = {}, frenzies = 0;
        bool mad = false;
        double hurtBy[E_COUNT] = {};
        const float dt = 1 / 60.0f;
        int guard = 0;
        int atWave = 0, names[16] = {};
        LARGE_INTEGER fq, t0, t1;
        QueryPerformanceFrequency(&fq);
        QueryPerformanceCounter(&t0);
        while (P.g.mode != MD_DEAD && guard++ < 60 * 60 * 90) {
            if (P.g.mode == MD_CARDS) b.pick(P.g);
            if (P.g.mode == MD_BOX) P.g.closeBox();
            P.g.update(dt, b.play(P.g, dt));
            P.g.cues.clear();
            if (P.g.wave != atWave && P.g.lap() == 0 && !P.g.waveDay) names[P.g.waveIx]++;
            atWave = P.g.wave;
            most = tmax(most, (int)P.g.mobs.size());
            for (int k = 0; k < 4; k++)
                if (!lv[k] && P.g.now > (k + 1) * 180) lv[k] = P.g.me.level;
            if (P.g.hand.have > 1 && P.g.hand.have <= AR_COUNT && got[P.g.hand.have - 1] == 0) got[P.g.hand.have - 1] = (int)P.g.now + 1;
            if (P.g.hand.frenzy > 0 && !mad) frenzies++;
            mad = P.g.hand.frenzy > 0;
        }
        QueryPerformanceCounter(&t1);
        (void)hurtBy;
        const Game& g = P.g;
        total += g.now;
        dawns += g.suns > 0;
        char w[400];
        snprintf(w, sizeof w, " HAND %d/%d/%d s, %d kills, %d weak, %d frenzies, %d ducks:%.0fk", got[1], got[2], got[3], g.hand.kills, g.hand.weak, frenzies, g.ducks, g.handW.dealt / 1000);
        for (const WSlot& q : g.guns) {
            size_t L = strlen(w);
            snprintf(w + L, sizeof w - L, " %s%d%s:%.0fk", WEAPS[q.id].name, q.lvl, q.evo ? "*" : "", q.dealt / 1000);
        }
        if (!met) { // who was met when, and were there ever two at once?
            char b[900] = "";
            float last = -1e6f, gap = 1e9f;
            for (;;) {
                int k = -1;
                for (int j = 0; j < E_COUNT; j++)
                    if (g.metT[j] >= 0 && g.metT[j] > last && (k < 0 || g.metT[j] < g.metT[k])) k = j;
                if (k < 0) break;
                gap = tmin(gap, g.metT[k] - last);
                last = g.metT[k];
                size_t L = strlen(b);
                snprintf(b + L, sizeof b - L, " %s@%.0f", FOES[k].name, last);
            }
            LOG("strangers, at least %.1f s apart:%s", gap, b);
        }
        char seq[64] = "";
        for (int k = 0; k < 15; k++) snprintf(seq + strlen(seq), sizeof seq - strlen(seq), " %d", names[k]);
        LOG("wave %d, %d cleared, %d mimics, %d ankles, first night's list came by%s", g.wave, g.clears, g.mimics, g.clings, seq);
        LOG("st%d p%d sk%.1f pk%.1f: %4.0f s %d suns, %d overtime, lvl %d (3m %d 6m %d 9m %d 12m %d) kills %d coins %d most %d by %s hurt %.0f | %.2f ms/step |%s", st, P.person, skill, perks, g.now, g.suns, g.overs(), g.me.level, lv[0], lv[1], lv[2], lv[3], g.me.kills, g.me.coins, most,
            g.killer >= 0 ? FOES[g.killer].name : "-", g.dealtMe, (t1.QuadPart - t0.QuadPart) * 1000.0 / fq.QuadPart / tmax(1, guard), w);
    }
    LOG("== stage %d skill %.1f perks %.1f: average %.0f s, %d of %d saw a sunrise", st, skill, perks, total / nights, dawns, nights);
}
// Everything the second batch can do, each caught in the middle of it
static void shotActs() {
    P.place = 0;
    float uw = (float)R.W / R.uiScale(), uh = (float)R.H / R.uiScale();
    struct Act {
        int kind, st;
        float dist, wait;
        const char* name;
    };
    static const Act ACTS[] = { { E_SOCK, 0, 3.0f, .5f, "sock" }, { E_HOSER, 1, 6, .6f, "hoser1" }, { E_HOSER, 2, 6, .8f, "hoser2" }, { E_SLOUCH, 1, 2.8f, .45f, "slouch" }, { E_SAUCER, 1, 13, .7f, "saucer1" },
                                { E_SAUCER, 2, 11, .6f, "saucer2" }, { E_FIXIT, 0, 7, 1.0f, "fixit" }, { E_MIMIC, 0, 4.5f, .3f, "mimic1" }, { E_MIMIC, 9, 4.5f, .3f, "mimic2" }, { E_IRON, 0, 7, .6f, "iron1" }, { E_IRON, 1, 8, .5f, "iron2" },
                                { E_FRIDGE, 1, 10, 2.0f, "fridge1" }, { E_FRIDGE, 2, 11, 1.6f, "fridge2" }, { E_FRIDGE, 4, 7, .8f, "fridge3" }, { E_FRIDGE, 4, 8, 1.9f, "fridge4" }, { E_TRAIN, 1, 16, .8f, "train1" }, { E_TRAIN, 2, 11, 3.0f, "train2" },
                                { E_TRAIN, 3, 14, 1.4f, "train3" }, { E_PIANO, 1, 12, 1.4f, "piano1" }, { E_PIANO, 2, 11, 1.4f, "piano2" }, { E_PIANO, 3, 11, .9f, "piano3" }, { E_CHAND, 1, 9, 1.6f, "chand1" }, { E_CHAND, 2, 8, 1.4f, "chand2" },
                                { E_CHAND, 5, 7, .9f, "chand3" }, { E_CHAND, 3, 9, 2.4f, "chand4" } };
    for (const Act& a : ACTS) {
        P.seed = 1000;
        P.startNight();
        P.fade = 0;
        sendLand();
        Input in = {};
        in.yaw = P.g.me.yaw;
        in.pitch = a.kind == E_CHAND ? .22f : a.kind == E_SAUCER ? .12f : a.kind < BOSS0 ? -.12f : -.02f;
        auto run = [&](float secs) {
            for (int i = 0; i < (int)(secs * 60); i++) {
                P.fade = 0;
                P.g.me.hp = P.g.me.maxHp;
                P.g.lull = 5, P.g.wave = 0;
                P.g.sayT = P.g.saySmallT = P.g.meetT = 0;
                P.g.meet = -1;
                P.g.guns[0].cd = 9;
                P.frame(1 / 60.0f, in, R.W, R.H, uw, uh, true);
                P.g.cues.clear();
            }
        };
        run(.1f);
        vec3 f = dirFrom(in.yaw, 0), q = P.g.me.pos + f * a.dist;
        if (FOES[a.kind].fly > 0) q.y = P.g.me.pos.y + FOES[a.kind].fly;
        Mob& e = P.g.spawn(a.kind, q);
        e.size = 1;
        e.st = a.st == 9 ? 0 : a.st;
        if (a.st == 9) e.alt = false;
        e.st_t = 0;
        e.cd = a.st ? .2f : 5;
        e.n = 1;
        e.aim = a.kind == E_CHAND ? P.g.me.pos : f * -1.0f;
        if (a.kind == E_HOSER && a.st == 2) e.act = 1, e.fat = e.yaw += .65f;
        if (a.kind == E_SAUCER) e.v = V(0, 0, 0);
        if (a.kind == E_FIXIT) {
            Mob& w = P.g.spawn(E_WASHER, P.g.me.pos + f * 6 + V(-f.z, 0, f.x) * 3.0f);
            w.hp *= .2f;
            w.cd = 9;
        }
        run(a.wait);
        char n[64];
        snprintf(n, sizeof n, "act_%s", a.name);
        snap(P.f, n);
    }
}
// The first night of somebody who has never played: a picture of every introduction
static void shotDebut() {
    P.place = 0;
    P.seed = 1000;
    P.startNight();
    sendLand();
    Bot b;
    float uw = (float)R.W / R.uiScale(), uh = (float)R.H / R.uiScale();
    int last = -1, n = 0;
    while (P.g.now < 420 && P.g.mode != MD_DEAD && n < 7) {
        playFor(b, P.g.now + .05f, true);
        if (P.g.debutId == last || P.g.meet < 0 || P.g.meetT > 5) continue;
        last = P.g.debutId;
        for (int k = 0; k < 3; k++) {
            if (P.g.mode == MD_CARDS) b.pick(P.g);
            P.fade = 0;
            P.t = P.g.now;
            P.frame(1 / 60.0f, b.play(P.g, 1 / 60.0f), R.W, R.H, uw, uh, true);
        }
        char q[64];
        snprintf(q, sizeof q, "debut%d", n++);
        snap(P.f, q);
    }
}
// Can somebody who never dies and never stands still go on for ever? how: 0 plays as usual, 1 lives on the roofs, 2 is always somewhere else
static void camp(int st, int how, float mins) {
    P.m.reset();
    for (int k = 0; k < K_COUNT; k++) P.m.perk[k] = PERKS[k].max;
    P.m.nights = 5;
    for (int& q : P.m.seen) q = 1;
    P.place = st;
    P.person = 0;
    P.seed = 7000 + st;
    P.startNight();
    Game& g = P.g;
    g.deathless = true;
    Bot b;
    const float dt = 1 / 60.0f;
    float hop = 0, next = 300, dealt = 0;
    int lives = 0, clears = 0;
    static const char* const HOW[3] = { "ordinary", "roofs", "runner" };
    while (g.now < mins * 60 && g.mode != MD_DEAD) {
        if (g.mode == MD_CARDS) b.pick(g);
        if (g.mode == MD_BOX) g.closeBox();
        Input in = b.play(g, dt);
        if (how && g.mode == MD_PLAY) {
            hop -= dt;
            if (how == 1) in.mx = in.my = 0, in.dash = in.jump = false;
            if (hop <= 0) { // as if they never missed with the hook
                hop = how == 1 ? 12.0f : 2.0f;
                float best = 1e9f;
                vec3 to = g.me.pos;
                for (int k = 0; k < 24; k++) {
                    vec3 p;
                    if (how == 1 && !g.land.perch.empty())
                        p = g.land.perch[b.r = b.r * 1664525u + 1013904223u, (b.r >> 8) % g.land.perch.size()] + V(0, .2f, 0);
                    else {
                        p = canon(g.me.pos + dirFrom(rnd01(b.r) * 2 * PI, 0) * 45);
                        if (!g.land.walk(p.x, p.z)) continue;
                        p.y = g.land.ground(p.x, p.z) + .1f;
                    }
                    if (how == 1 && p.y - g.land.ground(p.x, p.z) < 5) continue;
                    float c = b.cost(g, p, 0) + rnd01(b.r) * .01f;
                    if (c < best) best = c, to = p;
                }
                g.me.pos = to;
                g.me.vel = V(0, 0, 0);
            }
        }
        g.update(dt, in);
        g.cues.clear();
        if (g.now >= next) {
            LOG("camp st%d %s %2.0f min: %d waves cleared, grudge %d (top %d), +%.0f%% speed, up high %.0f s, died %d times, took %.0f of %.0f health, %d of them, lvl %d", st, HOW[how], g.now / 60, g.clears - clears, g.grudge, g.grudgeTop, g.fury() * 100 - 100, g.perchT, g.lives - lives,
                g.dealtMe - dealt, g.me.maxHp, (int)g.mobs.size(), g.me.level);
            lives = g.lives, clears = g.clears, dealt = g.dealtMe;
            next += 300;
        }
    }
    g.deathless = false;
}
// A minute or so of a night the way it comes out of the speakers, into shots/mix.wav, and how hard the mixer had to work
static void mixdown() {
    static Audio A;
    static Ears E;
    A.quiet();
    P.m.reset();
    P.place = 0;
    P.person = 0;
    P.seed = 1000;
    P.startNight();
    Game& g = P.g;
    Bot b;
    struct Cut {
        float at, secs;
        const char* what;
    };
    static const Cut CUT[] = { { 22, 11, "the first minute" }, { 215, 11, "a few waves in" }, { 303, 12, "a boss" }, { 640, 11, "late" }, { 760, 11, "a grudge" }, { 930, 9, "morning" }, { 1150, 13, "the end" } };
    std::vector<short> out;
    LARGE_INTEGER fq, t0, t1;
    QueryPerformanceFrequency(&fq);
    for (const Cut& c : CUT) {
        playFor(b, c.at - 2, true);
        const bool end = c.at > 1000;
        if (c.at == 760) g.grudge = 5, g.anger();
        A.statPeak = 0, A.statGain = 1, A.statBand = A.statSfx = 0, A.statVoices = A.statStolen = 0;
        double ms = 0, worst = 0, e = 0;
        int hot = 0, blocks = (int)((c.secs + 2) * 100);
        for (int i = 0; i < blocks; i++) {
            if (g.mode == MD_CARDS) b.pick(g);
            if (g.mode == MD_BOX) g.closeBox();
            g.me.hp = tmax(g.me.hp, g.me.maxHp * .5f);
            if (end && i == blocks - 700) g.me.hp = .5f, g.revives = 0, g.me.iframe = g.me.dashT = 0, g.hitMe(500, g.me.pos + V(1, 0, 0), E_GNASHER);
            if (g.mode != MD_DEAD)
                g.update(.01f, b.play(g, .01f));
            P.s.live(g.land, g.me.pos, len(g.me.vel), .01f, g.bang);
            g.bang = 0;
            P.s.look(P.f, g.eye(), b.yaw, b.pitch, 0, 1.2f, 960, 540);
            P.f.air = airAt(g.nightT(), g.rain, 0);
            E.listen(P, A, .01f);
            short o[Audio::N * 2];
            QueryPerformanceCounter(&t0);
            A.mixInto(o);
            QueryPerformanceCounter(&t1);
            double q = (t1.QuadPart - t0.QuadPart) * 1000.0 / fq.QuadPart;
            ms += q, worst = tmax(worst, q);
            if (i < 200) continue; // two seconds to get into it
            for (int k = 0; k < Audio::N * 2; k++) {
                float s = (i - 200) * .01f + k / 88200.0f, f = tmin(1.0f, tmin(s / .25f, tmax(0.0f, c.secs - s) / .4f));
                hot += abs(o[k]) > 31500;
                e += (double)o[k] * o[k] / 1.024e9;
                out.push_back((short)(o[k] * f));
            }
        }
        LOG("mix %-16s: rms %.3f, peak before the limiter %.2f, turned down to %.2f at most, %d samples at the edge, band/rest %.2f, %d voices, %d stolen, %.2f ms per 10 ms (worst %.2f), %d mobs", c.what, sqrt(e / (c.secs * 88200)), A.statPeak, A.statGain, hot,
            sqrt(A.statBand / tmax(1e-9, A.statSfx)), A.statVoices, A.statStolen, ms / blocks, worst, (int)g.mobs.size());
    }
    FILE* f = fopen("shots/mix.wav", "wb");
    if (!f) {
        LOG("could not write shots/mix.wav");
        return;
    }
    u32 bytes = (u32)out.size() * 2;
    u32 h[11] = { 0x46464952, 36 + bytes, 0x45564157, 0x20746d66, 16, 0x00020001, 44100, 44100 * 4, 0x00100004, 0x61746164, bytes };
    bool ok = fwrite(h, 1, 44, f) == 44 && fwrite(out.data(), 1, bytes, f) == bytes;
    if (fclose(f)) ok = false;
    LOG("shots/mix.wav: %.1f s %s", out.size() / 88200.0, ok ? "written" : "NOT WRITTEN, disk full?");
}
// The timed reload: press at some point of it, with R or with the trigger, and see what comes of it
static void reloads() {
    static const char* const HOW[4] = { "R", "tap fire", "hold fire", "hammer fire, then tap" };
    static const float AT[3] = { .20f, .57f, .80f };
    for (int gun = AR_REVOLVER; gun < AR_COUNT; gun++)
        for (int how = 0; how < 4; how++)
            for (float at : AT) {
                P.m.reset();
                P.place = 0;
                P.startNight();
                Game& g = P.g;
                Hand& h = g.hand;
                h.have = AR_COUNT, h.at = gun, h.mag[gun] = 0, h.cd = h.swap = h.load = 0;
                float t = 0, full = 0;
                bool pressed = false, perfect = false;
                int hold = 0;
                for (int i = 0; i < 60 * 5 && !(full > 0 && t > full + .4f); i++) {
                    Input in = {};
                    in.yaw = g.me.yaw;
                    float u = h.load > 0 ? 1 - h.load / h.loadT : 0;
                    if (how == 3 && u > 0 && u < .25f) in.fire = in.trigger = i % 8 == 0;
                    if (!pressed && u >= at) {
                        pressed = true;
                        hold = how == 2 ? 999 : 5;
                        if (how == 0) in.load = true;
                        else in.trigger = true;
                    }
                    if (how && hold-- > 0) in.fire = true;
                    g.me.hp = g.me.maxHp;
                    g.update(1 / 60.0f, in);
                    t += 1 / 60.0f;
                    perfect |= h.good > 4.9f;
                    if (full == 0 && h.load <= 0 && h.mag[gun] > 0) full = t;
                }
                LOG("reload %-13s %-22s at %.0f%%: %s, full after %.2f s, %d of %d rounds left .4 s later", ARMS[gun].name, HOW[how], at * 100, perfect ? "PERFECT" : h.tried ? "missed" : "ignored", full, h.mag[gun], ARMS[gun].mag);
            }
}
static int runTests(const char* cmd) {
    char lg[256];
    snprintf(lg, sizeof lg, "obj/test_%u.log", (unsigned)GetCurrentProcessId());
    g_log = fopen(lg, "w");
    P.init(4242);
    if (const char* b = strstr(cmd, "--bots")) {
        int st = 0, n = 4, met = -1;
        float sk = 1, pk = 0;
        sscanf(b + 6, "%d %f %f %d %d", &st, &sk, &pk, &n, &met);
        bots(st, sk, pk, n, met < 0 ? pk > 0 : met > 0);
        return 0;
    }
    if (const char* b = strstr(cmd, "--camp")) {
        int st = 0, how = 0;
        float mins = 40;
        sscanf(b + 6, "%d %d %f", &st, &how, &mins);
        camp(st, how, mins);
        return 0;
    }
    if (strstr(cmd, "--reload")) {
        reloads();
        return 0;
    }
    if (strstr(cmd, "--mix")) {
        mixdown();
        return 0;
    }
    if (strstr(cmd, "--sound")) { // is every sound there, and does the band behave?
        static Audio A;
        for (int k = 0; k < Audio::TAKES; k++) A.synth(k);
        for (int i = 0; i < S_COUNT; i++) {
            char w[200] = "";
            for (int k = 0; k < Audio::TAKES; k++) {
                const std::vector<float>& s = A.snd[i][k];
                double e = 0, up = 0;
                float was = 0;
                for (float x : s) e += x * x, up += (x - was) * (x - was), was = x;
                size_t L = strlen(w); // how loud, and roughly how high
                snprintf(w + L, sizeof w - L, "  %.3f %5.0f Hz", sqrt(e / tmax((size_t)1, s.size())), sqrt(up / tmax(1e-9, e)) * 44100 / 6.283);
            }
            LOG("sound %2d: %.2f s%s", i, A.snd[i][0].size() / 44100.0, w);
        }
        for (int q = 0; q < 6; q++) {
            A.band.want = q * .2f;
            A.band.boss = q == 5;
            A.band.place = q;
            A.band.anger = q == 4;
            A.band.calm = q == 1;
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
    if (strstr(cmd, "acts")) shotActs();
    if (strstr(cmd, "debut")) shotDebut();
    if (strstr(cmd, "grudge")) shotGrudge();
    if (strstr(cmd, "marks")) shotMarks();
    if (strstr(cmd, "world")) shotWorld();
    if (strstr(cmd, "guns")) shotGuns();
    if (strstr(cmd, "toys")) shotToys();
    if (strstr(cmd, "font")) shotFont();
    if (strstr(cmd, "menus")) sendLand(), shotMenus();
    if (const char* q = strstr(cmd, "game")) shotGame(atoi(q + 4));
    LOG("validation errors %d", g_validationErrors);
    R.shutdown();
    return g_validationErrors ? 2 : 0;
}
