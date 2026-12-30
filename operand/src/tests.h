// tests.h - developer checks without a window: pictures of every model and world, whole matches between bots, and whether two copies of
// a match stay the same. build.bat runs them when test.req exists.
#pragma once
#include "menu.h"

static bool has(const char* s, const char* w) { return strstr(s, w) != 0; }
static int argOf(const char* s, const char* w, int def) {
    const char* p = strstr(s, w);
    return p ? atoi(p + strlen(w)) : def;
}

// one model, four sides on one picture
static void shotModel(Renderer& R, FrameDesc& f, const char* name, float size, float mid, void (*put)(Stage&, void*), void* arg) {
    static const float YAW[4] = { .75f, -2.3f, 1.5708f, .0f }, PIT[4] = { .42f, .35f, .06f, 1.1f };
    const int w = R.W, h = R.H;
    for (int pass = 0; pass < 2; pass++) {
        f.clear();
        f.nviews = 2, f.shape = 3, f.world = 0, f.time = 1;
        f.sun = norm(V(.45f, .8f, .55f)), f.sunCol = V(1, .96f, .90f), f.turn = 0;
        for (int k = 0; k < 2; k++) {
            View& v = f.view[k];
            float yaw = YAW[pass * 2 + k], pit = PIT[pass * 2 + k];
            v.f = -V(sinf(yaw) * cosf(pit), sinf(pit), cosf(yaw) * cosf(pit));
            v.r = norm(cross(v.f, V(0, 1, 0)));
            v.u = cross(v.r, v.f);
            v.ty = .30f, v.tx = v.ty * (w / 2) / h;
            float d = size / v.ty * 1.22f;
            v.cam = V(0, mid, 0) - v.f * d;
            v.zn = .1f, v.zf = d * 4 + 40;
            v.x = k * w / 2, v.y = 0, v.w = w / 2, v.h = h;
            Stage s;
            s.near_ = v.near_, s.far_ = v.far_;
            s.tint = TEAMCOL[k];
            put(s, arg);
            vec3 floor_ = V(.33f, .34f, .36f);
            Stage g = s;
            g.paintAll = true;
            g.put(M_BLOCK, shift(0, -.55f, 0), size * 6, 1, size * 6, &floor_);
        }
        snprintf(R.shotPath, sizeof R.shotPath, "shots\\model_%s_%d.png", name, pass);
        R.draw(f);
    }
}
static Setup botSetup(int theme, u32 seed, int a, int b, bool four = false) {
    Setup s;
    memset(&s, 0, sizeof s);
    s.theme = theme, s.seed = seed;
    for (int i = 0; i < PLAYERS; i++) {
        s.in[i] = four || i < 2, s.bot[i] = true;
        s.team[i] = four ? i & 1 : i;
        s.skill[i] = i & 1 ? b : a;
        s.place[i] = four ? i : i * 2; // one against one: far apart
    }
    return s;
}
// whole matches, as fast as they go: "bots <theme> <skill> <skill> <how many> <first seed>", "four" for two against two
static void runBots(const char* cmd) {
    int th = 0, a = 2, b = 2, n = 1, sd = 1;
    sscanf(strstr(cmd, "bots") + 4, "%d %d %d %d %d", &th, &a, &b, &n, &sd);
    LARGE_INTEGER fq, t0, t1;
    QueryPerformanceFrequency(&fq);
    static Match m;
    for (int k = 0; k < n; k++) {
        m.init(botSetup(th, sd + k, a, b, has(cmd, "four")));
        Sim& s = m.s;
        double worst = 0, all = 0;
        int made[PLAYERS][K_COUNT] = {}, fights = 0, first = 0;
        char at5[PLAYERS][96] = {};
        while (!s.over && s.now() < MATCH_END + 60) {
            QueryPerformanceCounter(&t0);
            m.run({});
            QueryPerformanceCounter(&t1);
            double ms = (t1.QuadPart - t0.QuadPart) * 1000.0 / fq.QuadPart;
            worst = tmax(worst, ms), all += ms;
            for (const Event& e : s.events) {
                if ((e.type == E_TRAINED || e.type == E_DONE) && e.player < PLAYERS) made[e.player][e.kind]++;
                if (e.type == E_DIE && isUnit(e.kind)) fights++, first = first ? first : s.tick;
            }
            if (has(cmd, "why") && s.now() > 13 * 60 && s.tick % (75 * TPS) == 0) // what the bots have in mind
                for (int p = 0; p < PLAYERS; p++) {
                    if (!s.pl[p].in) continue;
                    const Bot::Mood& q = m.bot[p].mood;
                    int near_ = 0, moving = 0, idle = 0, blind = 0;
                    float close_ = 1e9f;
                    const char* what = "-";
                    for (Ent& e : s.e)
                        if (isUnit(e.kind) && e.owner == p && e.kind != U_HAULER) near_ += len(e.p - q.foe) < 25, moving += e.nq && e.q[0].type == O_AMOVE, idle += !e.nq;
                        else if (isBuilding(e.kind) && s.foe(p, e.owner) && len(e.p - q.foe) < close_) close_ = len(e.p - q.foe), what = DEF[e.kind].name, blind = !s.sees(p, e);
                    LOG("   %d:%02d P%d mine %.0f field %.0f his %.0f need %.0f threat %.0f trouble %d out %d gone %d stay %d | near the goal %d, moving %d, idle %d | goal %s%s %.0f off, mid to goal %.0f, front to goal %.0f, alarm to front %.0f", (int)s.now() / 60, (int)s.now() % 60, p, q.mine, q.field, q.his, q.need, q.threat, q.trouble, q.out, q.gone, q.stay, near_, moving, idle, what, blind ? " unseen" : "", close_, len(q.mid - q.foe), len(q.front - q.foe), len(q.alarm - q.front));
                }
            if (s.tick == 5 * 60 * TPS || s.tick == 10 * 60 * TPS)
                for (int p = 0; p < PLAYERS; p++)
                    if (s.pl[p].in) snprintf(at5[p] + strlen(at5[p]), 40, " %d/%d+%d", s.pl[p].used, s.pl[p].cap, s.pl[p].ore);
        }
        LOG("%s seed %d skill %d v %d: %d:%02d team %d won, first blood %d:%02d, %d units lost, %.2f ms a tick (worst %.0f), land took %d tries%s", THEMES[th].name, sd + k, a, b, (int)s.now() / 60, (int)s.now() % 60, s.winner, first / TPS / 60, first / TPS % 60, fights, all / tmax(1, s.tick), worst, s.w.tries + 1, s.now() >= MATCH_END ? " TIME RAN OUT" : "");
        for (int p = 0; p < PLAYERS; p++) {
            if (!s.pl[p].in) continue;
            char l[1024];
            int o = snprintf(l, sizeof l, "   P%d style %d, supply at 5 and 10 min%s, mined %d, killed %d, %.0f a minute, worth:", p, m.bot[p].style, at5[p], s.pl[p].mined, s.pl[p].kills, s.pl[p].cmds / tmax(.1f, s.now() / 60));
            for (int c = 0; c < s.pl[p].ncurve; c += 2) o += snprintf(l + o, sizeof l - o, " %d", s.pl[p].curve[c]);
            o += snprintf(l + o, sizeof l - o, " |");
            for (int c = 1; c < R_ORE; c++)
                if (made[p][c]) o += snprintf(l + o, sizeof l - o, " %s %d", DEF[c].name, made[p][c]);
            LOG("%s", l);
        }
    }
}
// how much quick hands are worth: "apm <skill> <commands a minute> <the other's, 0 as many as it likes> <pairs> <first seed>".
// Both bots think alike. Every land is played twice with the slow hands on the other side, so place and style cancel out
static void runApm(const char* cmd) {
    int sk = 3, ca = 30, cb = 0, n = 6, sd = 1;
    sscanf(strstr(cmd, "apm") + 3, "%d %d %d %d %d", &sk, &ca, &cb, &n, &sd);
    static Match m;
    const DWORD t0 = GetTickCount();
    int games = 0, won = 0, draws = 0;
    double did[2] = {}, mined[2] = {}, killed[2] = {}, mins = 0;
    for (int k = 0; k < n * 2 && GetTickCount() - t0 < 330000; k++) {
        const int slow = k & 1, th = (sd + k / 2) * 4 % NTHEME;
        m.init(botSetup(th, sd + k / 2, sk, sk));
        m.bot[slow].cpm = (float)ca, m.bot[1 - slow].cpm = (float)cb;
        Sim& s = m.s;
        while (!s.over && s.now() < MATCH_END + 60 && GetTickCount() - t0 < 370000) m.run({});
        if (!s.over) break; // out of time: this one does not count
        const float t = s.now() / 60;
        games++, mins += t;
        if (s.winner < 0) draws++;
        else won += s.winner == slow;
        for (int q = 0; q < 2; q++) {
            const Player& P = s.pl[q ? 1 - slow : slow];
            did[q] += P.cmds / t, mined[q] += P.mined / t, killed[q] += P.kills / t;
        }
        LOG("   %s seed %d, limit on P%d: %d:%02d %s, %.0f v %.0f a minute", THEMES[th].name, sd + k / 2, slow, (int)s.now() / 60, (int)s.now() % 60, s.winner < 0 ? "draw" : s.winner == slow ? "WON" : "lost", s.pl[slow].cmds / t, s.pl[1 - slow].cmds / t);
    }
    const double g = tmax(1, games);
    LOG("APM %s limit %d v %d: won %d of %d (%d draws) = %.0f%%, really %.0f v %.0f a minute, mined %.0f v %.0f, killed %.0f v %.0f a minute, %.1f min on average", SKILL[sk], ca, cb, won, games, draws, (won + draws * .5) * 100 / g, did[0] / g, did[1] / g, mined[0] / g, mined[1] / g, killed[0] / g, killed[1] / g, mins / g);
}
// bots from the lab: "lab <apm> <intellect> <creativity> <the other's three> <pairs> <first seed>", each land played from both sides, "news" for what they say
static void runLab(const char* cmd) {
    int a[2][3] = { { 120, 70, 30 }, { 120, 70, 30 } }, n = 3, sd = 1;
    sscanf(strstr(cmd, "lab") + 3, "%d %d %d %d %d %d %d %d", &a[0][0], &a[0][1], &a[0][2], &a[1][0], &a[1][1], &a[1][2], &n, &sd);
    static Match m;
    const DWORD t0 = GetTickCount();
    int games = 0, won = 0, draws = 0, late = 0;
    double did[2] = {}, mins = 0;
    for (int k = 0; k < n * 2 && GetTickCount() - t0 < 330000; k++) {
        const int first = k & 1, th = (sd + k / 2) * 4 % NTHEME; // first: where the first set sits
        Setup u = botSetup(th, sd + k / 2, 3, 3);
        for (int i = 0; i < 2; i++) {
            const int* q = a[i == first ? 0 : 1];
            u.tuned[i] = true, u.apm[i] = q[0], u.wit[i] = q[1], u.craft[i] = q[2];
        }
        m.init(u);
        m.bot[0].off = m.bot[1].off = 0;
        m.bot[first].off = argOf(cmd, "off ", 0); // the first set does without some habit
        Sim& s = m.s;
        while (!s.over && s.now() < MATCH_END + 60 && GetTickCount() - t0 < 400000) m.run({});
        if (!s.over) break;
        const float t = s.now() / 60;
        games++, mins += t, late += s.now() >= MATCH_END;
        if (s.winner < 0) draws++;
        else won += s.winner == first;
        char l[400] = "";
        for (int i = 0; i < 2; i++) {
            const int p = i ? 1 - first : first;
            did[i] += s.pl[p].cmds / t;
            snprintf(l + strlen(l), sizeof l - strlen(l), " |");
            for (int q : m.bot[p].played)
                if (strlen(l) < 340) snprintf(l + strlen(l), sizeof l - strlen(l), " %s,", PLAN[q].name);
            snprintf(l + strlen(l), sizeof l - strlen(l), " %.0f a min", s.pl[p].cmds / t);
        }
        LOG("   %s seed %d: %.1f min %s%s", THEMES[th].name, sd + k / 2, t, s.winner < 0 ? "draw" : s.winner == first ? "WON" : "lost", l);
        if (has(cmd, "news"))
            for (int p = 0; p < 2; p++)
                for (const Bot::News& q : m.bot[p].news) LOG("      %d:%02d %s: %s", q.tick / TPS / 60, q.tick / TPS % 60, COLNAME[p], q.text);
    }
    const double g = tmax(1, games);
    if (has(cmd, "off ")) LOG("without %d:", argOf(cmd, "off ", 0));
    LOG("LAB %d/%d/%d v %d/%d/%d: won %d of %d (%d draws), really %.0f v %.0f a minute, %.1f min on average, %d ran out of time", a[0][0], a[0][1], a[0][2], a[1][0], a[1][1], a[1][2], won, games, draws, did[0] / g, did[1] / g, mins / g, late);
}
// the page, a match looked on at, and the result, by hand as a person would get there
static void openApp(App& a, Renderer& r, int w, int h, u32 seed);
// "party 1" and "party 3": two against two and four teams at 1280 x 720, to the end
template <class Rob> static void shotsParty(const char* cmd) {
    static App a;
    static Renderer r;
    openApp(a, r, 1280, 720, 79);
    Rob b(a, r);
    const int form = argOf(cmd, "party ", 1);
    a.cfg.form = form, a.cfg.labTheme = form * 2, a.labSeed = 11;
    static const int D[4][3] = { { 200, 90, 60 }, { 60, 40, 100 }, { 120, 70, 0 }, { 20, 100, 50 } };
    for (int t = 0; t < 4; t++) a.cfg.apm[t] = D[t][0], a.cfg.wit[t] = D[t][1], a.cfg.craft[t] = D[t][2];
    a.playLab();
    b.ready();
    a.speed = 16;
    char n[32];
    bool shot = false;
    const DWORD t0 = GetTickCount();
    while (!a.m->s.over && GetTickCount() - t0 < 420000) {
        b.step(1, 1 / 30.0f);
        if (!shot && a.m->s.now() > 420 && a.bangs.size() > 30) shot = true, b.step(20), snprintf(n, sizeof n, "party_%d_fight", form), b.shot(n);
    }
    const Sim& s = a.m->s;
    LOG("party %d: over %d after %.1f min, winner %d", form, s.over, s.now() / 60, s.winner);
    for (int i = 0; i < PLAYERS; i++) {
        char l[300] = "";
        for (int q : a.m->bot[i].played)
            if (strlen(l) < 250) snprintf(l + strlen(l), sizeof l - strlen(l), " %s,", PLAN[q].name);
        if (s.pl[i].in) LOG("   %s team %d, %d/%d/%d, %.0f a minute:%s", COLNAME[i], s.pl[i].team, s.pl[i].apm, s.pl[i].wit, s.pl[i].craft, s.pl[i].cmds / (s.now() / 60), l);
    }
    b.step(200);
    snprintf(n, sizeof n, "party_%d_result", form), b.shot(n);
    LOG("party: validation errors %d", g_validationErrors);
    a.end();
}
template <class Rob> static void shotsWatch() { // Rob: the Robot further down
    static App a;
    static Renderer r;
    openApp(a, r, 1920, 1080, 78);
    Rob b(a, r);
    a.title();
    b.ready();
    b.step(20);
    b.shot("watch_0_title");
    a.page = PG_LAB, a.labSeed = 3, a.cfg.labTheme = 3, a.cfg.form = 3;
    b.step(3);
    b.shot("watch_1_four");
    a.cfg.form = 1;
    b.step(3);
    b.shot("watch_2_two");
    // pull the first slider of the first team to the right end, then the quick picks
    const float px = (1920 - 1180) * .5f, py = (1080 - 900) * .5f;
    b.K.cx = px + 218 + 279, b.K.cy = py + 98 + 53, b.K.btnDown(0);
    b.step(2);
    b.K.btnUp(0);
    b.step(2);
    LOG("slider pulled: APM %d", a.cfg.apm[0]);
    b.press("Artist v textbook", px + 36 + 2 * 223 + 100, py + 574);
    LOG("creativity %d v %d", a.cfg.craft[0], a.cfg.craft[1]);
    a.cfg.form = 0;
    b.press("Watch", px + 1180 - 200, py + 900 - 48);
    b.ready();
    b.step(30);
    LOG("watching: player %d, lab %d, tuned %d %d", a.seat[0].player, a.lab, a.m->s.pl[0].tuned, a.m->s.pl[1].tuned);
    a.speed = 16;
    int cuts = 0, shots_ = 0;
    vec3 was = a.seat[0].pos;
    for (int i = 0; i < 60000 && !a.m->s.over; i++) {
        b.step(1, 1 / 30.0f);
        if (len(a.seat[0].pos - was) > 20) cuts++;
        was = a.seat[0].pos;
        const float t = a.m->s.now();
        if (shots_ < 3 && t > 240 + shots_ * 180 && a.bangs.size() > 30) {
            b.step(40, 1 / 30.0f);
            char n[32];
            snprintf(n, sizeof n, "watch_3_fight%d", shots_++);
            b.shot(n);
        }
    }
    LOG("over after %.1f min, %d cuts, tally %d %d", a.m->s.now() / 60, cuts, a.tally[0], a.tally[1]);
    b.step(200);
    b.shot("watch_4_result");
    b.press("Again", 1920 * .5f + 550 - 186, 1080 * .5f - 400 + 750);
    b.ready();
    b.step(20);
    b.K.down['W'] = true;
    b.step(3);
    b.K.down['W'] = false;
    LOG("again: page %d, tally kept %d %d, flying by hand turns following off: %d", a.page, a.tally[0], a.tally[1], !a.follow);
    b.key('F');
    LOG("F: following %d", a.follow);
    LOG("watch: validation errors %d", g_validationErrors);
    a.end();
}
static void runLands() { // does every land let everybody through
    static World w;
    for (int t = 0; t < NTHEME; t++) {
        char l[256];
        int o = snprintf(l, sizeof l, "%-10s tries:", THEMES[t].name);
        DWORD a = GetTickCount();
        for (u32 s = 1; s <= 12; s++) w.init(t, s), o += snprintf(l + o, sizeof l - o, " %d%s", w.tries + 1, w.joined() ? "" : "(CUT OFF)");
        LOG("%s  %u ms each", l, (u32)(GetTickCount() - a) / 12);
    }
}
// what the camera of a commander sees
static void aimView(View& v, const World& w, vec3 at, vec3 f, float high, float pitch, int W, int H) {
    vec3 up = w.upAt(at);
    f = norm(World::flat(f, up));
    v.cam = w.surface(at) + up * high;
    v.f = norm(f * cosf(pitch) - up * sinf(pitch));
    v.r = norm(cross(v.f, up));
    v.u = cross(v.r, v.f);
    v.ty = .58f, v.tx = v.ty * W / H, v.zn = .3f, v.zf = 900;
    v.x = v.y = 0, v.w = W, v.h = H;
}
static void shotsWorld(const char* cmd) {
    int th = argOf(cmd, "world ", 0), mins = argOf(cmd, "min ", 5);
    static Match m;
    static Renderer R;
    static models::Builder mb;
    static Scene sc;
    static FrameDesc f;
    m.init(botSetup(th, 3, 2, 2, true));
    Sim& s = m.s;
    LOG("%s: %d tries, %d plants, water %.1f", THEMES[th].name, s.w.tries + 1, (int)s.w.props.size(), s.w.water);
    mb.build();
    mb.props(THEMES[th].props);
    for (int i = 0; i < 5; i++) LOG("  %-16s %u triangles", THEMES[th].props[i], mb.range[M_PROP0 + i].count / 3);
    if (s.w.shape == W_HALO) {
        std::vector<Vtx> h;
        haloHull(h, s.w);
        mb.add(M_HULL, h.data(), h.size(), 1);
    }
    R.W = 1600, R.H = 900;
    R.init(0, 0, true, false);
    R.setModels(mb);
    R.setWorld(s.w);
    std::vector<float> rgb;
    UbxLight li;
    std::atomic<bool> stop(false);
    ubxBake(THEMES[th].sky, 2048, 1024, 6, stop, rgb, li);
    R.setSky(rgb, 2048, 1024);
    while (s.tick < mins * 60 * TPS && !s.over) {
        m.run({});
        if (s.tick > mins * 60 * TPS - 48) sc.hear(s), sc.fx.step(DT), sc.time += DT;
    }
    static std::vector<u32> fog;
    fog.assign(s.w.nv, 0xffffffffu);
    vec3 army = s.pl[0].cam;
    int most = 0;
    for (Ent& u : s.e)
        if (isUnit(u.kind) && u.kind != U_HAULER) {
            int k = 0;
            for (Ent& t : s.e)
                if (isUnit(t.kind) && t.kind != U_HAULER && len(t.p - u.p) < 12) k++;
            if (k > most) most = k, army = u.p;
        }
    for (int k = 0; k < 4; k++) {
        f.clear();
        f.shape = s.w.shape, f.world = &s.w, f.time = sc.time;
        f.turn = k == 3 ? 2.6f : .25f;
        f.sun = Scene::sunAt(THEMES[th], f.turn), f.sunCol = THEMES[th].sunCol;
        View& v = f.view[0];
        vec3 home = s.pl[0].cam, face = s.pl[0].camF, up = s.w.upAt(home);
        if (k == 0) aimView(v, s.w, home - face * 24, face, 17, .60f, R.W, R.H);
        if (k == 1) aimView(v, s.w, home - face * 10, rotAxis(face, up, 1.9f), 6, .10f, R.W, R.H);
        if (k == 2) aimView(v, s.w, army - s.w.east(army) * 13, s.w.east(army), 9, .52f, R.W, R.H);
        if (k == 3) aimView(v, s.w, home - face * 30, face, 42, .42f, R.W, R.H);
        v.fog = &fog;
        sc.look(v, s, .5f, 0, 0);
        size_t n = 0;
        for (int q = 0; q < M_COUNT; q++) n += v.near_[q].size() * R.range[q].count / 3 + v.far_[q].size() * R.lo[q].count / 3;
        LOG("  view %d: %.1f million triangles of models", k, n / 1e6);
        snprintf(R.shotPath, sizeof R.shotPath, "shots\\world_%d_%c.png", th, 'a' + k);
        R.draw(f);
    }
    LOG("validation errors: %d", g_validationErrors);
    R.shutdown();
}
// ---- the whole program without a window: keys go in, pictures come out
struct Robot {
    App& A;
    Renderer& R;
    Keys K;
    Robot(App& a, Renderer& r) : A(a), R(r) { memset(&K, 0, sizeof K), K.cx = r.W * .5f, K.cy = r.H * .5f; }
    void step(int n = 1, float dt = 1 / 30.0f, bool draw = false) {
        for (int i = 0; i < n; i++) {
            A.frame(dt, K, R.W, R.H);
            K.next(), K.pad.hit = 0;
            if (draw) R.draw(A.f);
        }
    }
    void shot(const char* n) {
        for (Seat& s : A.seat) s.mapTick = -99; // the frames in between were not drawn, so their maps never arrived
        A.frame(1 / 60.0f, K, R.W, R.H);
        snprintf(R.shotPath, sizeof R.shotPath, "shots\\%s.png", n);
        R.draw(A.f);
    }
    void key(int k, bool ctrl = false, bool shift = false) {
        K.down[VK_CONTROL] = ctrl, K.down[VK_SHIFT] = shift;
        K.keyDown(k);
        step();
        K.keyUp(k);
        K.down[VK_CONTROL] = K.down[VK_SHIFT] = false;
        step();
    }
    void click(int b = 0) {
        K.btnDown(b);
        step();
        K.btnUp(b);
        step();
    }
    void ready() { // until loading is over
        for (int i = 0; i < 3000 && (A.job.state != 0 || !A.m || A.page == PG_LOAD); i++) step(), Sleep(10);
        for (int i = 0; i < 6000 && A.late.state == 1; i++) Sleep(10);
        step(2);
    }
    bool press(const char* what, float x, float y) { // a button at 1080-line places
        K.cx = x * A.S, K.cy = y * A.S;
        step();
        click();
        LOG("  %s -> page %d", what, A.page);
        return true;
    }
};
static void openApp(App& a, Renderer& r, int w, int h, u32 seed) {
    r.W = w, r.H = h;
    r.init(0, 0, true, false);
    a.skyThreads = 3, a.late.w = 2048;
    a.init(&r, seed);
}
static void shotsMenus() {
    static App a;
    static Renderer r;
    openApp(a, r, 1920, 1080, 77);
    Robot b(a, r);
    b.step();
    b.shot("menu_0_first");
    a.title();
    b.ready();
    b.step(40);
    b.shot("menu_1_title");
    a.page = PG_SETUP;
    b.step(3);
    b.shot("menu_2_setup");
    a.page = PG_JOIN;
    b.step(3);
    b.shot("menu_3_join");
    a.page = PG_OPTIONS;
    b.step(3);
    b.shot("menu_4_options");
    a.page = PG_HELP;
    for (int i = 0; i < 4; i++) {
        a.helpPage = i;
        b.step(2);
        char n[32];
        snprintf(n, sizeof n, "menu_5_help%d", i);
        b.shot(n);
    }
    a.preset(0), a.lob.theme = 6, a.lob.seed = 5;
    a.play(a.lob);
    b.step(1);
    b.shot("menu_6_load");
    b.ready();
    b.step(10);
    b.key(VK_ESCAPE);
    b.shot("menu_7_pause");
    LOG("menus: validation errors %d", g_validationErrors);
    a.end();
}
// a match played by a bot through our own seat's eyes, with hands on the keys now and then
static void shotsHud(const char* cmd) {
    static App a;
    static Renderer r;
    const bool split = has(cmd, "split");
    int th = argOf(cmd, "hud ", 0);
    openApp(a, r, has(cmd, "small") ? 1280 : 1920, has(cmd, "small") ? 720 : 1080, 5);
    Robot b(a, r);
    char n[64];
    auto shot = [&](const char* what) {
        snprintf(n, sizeof n, "hud_%d%s_%s", th, split ? "s" : "", what);
        b.shot(n);
    };
    a.preset(split ? 1 : 0);
    if (split) a.lob.kind[1] = SL_HUMAN;
    a.lob.theme = th, a.lob.seed = 3;
    a.play(a.lob);
    b.ready();
    b.step(70);
    Seat& s = a.seat[0];
    Sim& sm = a.m->s;
    LOG("page %d, %d seats, player %d", a.page, a.seats, s.player);
    if (split) b.K.pad.on = true;
    shot("a_start");
    b.key(VK_F4);
    LOG("F4: %d selected, card %s", (int)s.sel.size(), s.card[9].name);
    b.key('G'), b.key('G');
    b.step(12);
    int q = 0;
    for (Ent& e : sm.e)
        if (e.kind == B_HALL && e.owner == s.player) q = e.nqueue;
    LOG("G twice: %d in the queue, ore %d", q, sm.pl[s.player].ore);
    shot("b_hall");
    b.step(30 * 20);
    b.key('B');
    shot("c_build");
    b.key('E');
    // look for a place that is free
    bool ok = false;
    for (int i = 0; i < 60 && !ok; i++) {
        b.K.mx = 130, b.K.my = i % 9 == 8 ? 40.0f : 0;
        b.step();
        ok = s.hasAt && !sm.canPlace(B_FARM, sm.snap(B_FARM, s.at), s.player);
    }
    LOG("farm: place found %d, mode %d", ok, s.mode);
    shot("d_place");
    b.click();
    b.step(20);
    int sites = 0;
    for (Ent& e : sm.e)
        for (int i = 0; e.kind == U_HAULER && e.owner == s.player && i < e.nq; i++) sites += e.q[i].type == O_BUILD || e.q[i].type == O_MAKE;
    LOG("clicked: %d haulers on their way to build", sites);
    // now a bot does the work for some minutes, as our player
    for (int p = 0; p < a.seats; p++) sm.pl[a.seat[p].player].bot = true, sm.pl[a.seat[p].player].skill = 2;
    a.speed = 16;
    while (sm.now() < 60 * 7.5f && !sm.over) b.step(1, .05f);
    a.speed = 1;
    for (int p = 0; p < a.seats; p++) sm.pl[a.seat[p].player].bot = false;
    b.step(10);
    b.key(VK_F2);
    LOG("F2: %d in the army, card %s", (int)s.sel.size(), s.card[0].name);
    b.key('1', true);
    b.step(2);
    b.key(VK_F2), b.key(VK_F2);
    b.step(4);
    shot("e_army");
    b.key('Q');
    b.step(8);
    int go = 0;
    for (u32 id : s.sel)
        if (Ent* e = sm.get(id)) go += e->nq && e->q[0].type == O_AMOVE;
    LOG("Q: %d of %d on the way", go, (int)s.sel.size());
    b.key(VK_F3), b.key(VK_F3);
    b.step(4);
    b.key('Q', false, true);
    b.step(4);
    shot("f_makers");
    b.key(VK_TAB);
    b.K.cx = r.W - 180 * a.S, b.K.cy = r.H - 200 * a.S;
    b.step(3);
    shot("g_pointer");
    b.key(VK_TAB);
    b.key('M');
    b.step(3);
    shot("h_map");
    b.key('M');
    // sweep a box over the base
    b.key(VK_F4), b.key(VK_F4);
    b.step(3);
    b.K.mx = -300, b.K.my = -150;
    b.step();
    b.K.btnDown(0);
    b.step();
    b.K.mx = 700, b.K.my = 300;
    b.step(2);
    shot("i_box");
    b.K.btnUp(0);
    b.step(2);
    LOG("box: %d selected, first %s", (int)s.sel.size(), s.sel.empty() ? "-" : DEF[sm.get(s.sel[0])->kind].name);
    shot("j_boxed");
    b.K.down[VK_MENU] = true;
    b.step(3);
    shot("k_alt");
    b.K.down[VK_MENU] = false;
    s.sel.clear();
    b.step(3);
    shot("n_nothing");
    { // a barrage and a falling building, for the marks they leave
        const vec3 at = s.at;
        Ent* f = 0;
        for (Ent& e : sm.e)
            if (e.kind == B_FARM && e.owner == s.player && (!f || len(e.p - at) < len(f->p - at))) f = &e;
        if (f) f->hp = -1;
        b.step(10);
        shot("o_blast");
        sm.areas.push_back({ P_BARRAGE, s.player, sm.tick + 8, at });
        b.step(21);
        shot("p_barrage");
        b.step(110);
        shot("q_marks");
    }
    // and the end
    if (!split) {
        for (Ent& e : sm.e)
            if (isBuilding(e.kind) && e.owner == 1) e.hp = -1;
        b.step(100);
        shot("l_won");
        b.step(200);
        shot("m_result");
    }
    LOG("validation errors: %d", g_validationErrors);
    a.end();
}
// quick hands: the same jobs typed faster and faster, with fingers that overlap and a mouse that does not wait. Every order that comes out
// is compared with what was meant. A stroke is a key or a button; it comes "gap" milliseconds after the one before
struct Hands {
    enum { KD, KU, MD, MU, LOOK };
    struct Ev {
        float t;
        int what, k;
        float x, y;
    };
    Robot& b;
    App& A;
    Seat& s;
    std::vector<Ev> ev;
    std::vector<Cmd> got;
    float t = 0, gap = 100, yaw = 0, pit = 0; // where the script looks, against the start
    int strokes = 0;
    char trace[1700] = "";
    Hands(Robot& r) : b(r), A(r.A), s(r.A.seat[0]) {}
    float count() const { return .00002f * A.cfg.sens * (A.cfg.fov / 60.0f); }
    void key(int k, int mod = 0) {
        t += gap, strokes++;
        if (mod) ev.push_back({ t - tmin(25.0f, gap * .4f), KD, mod, 0, 0 });
        ev.push_back({ t, KD, k, 0, 0 });
        ev.push_back({ t + 60, KU, k, 0, 0 });
        if (mod) ev.push_back({ t + tmin(20.0f, gap * .3f), KU, mod, 0, 0 });
    }
    void turn(float y, float p, float from, float to) { // to a direction, in steps of 4 ms
        const int n = tmax(1, (int)((to - from) / 4));
        const float dx = (y - yaw) / count() / n, dy = -(p - pit) / count() / n;
        for (int i = 0; i < n; i++) ev.push_back({ from + (to - from) * (i + .5f) / n, LOOK, 0, dx, dy });
        yaw = y, pit = p;
    }
    void look(float y, float p) { turn(y, p, t + gap * .1f, t + gap * .95f); } // on the way to the next stroke
    void click(int btn, float slide = 0) {
        t += gap, strokes++;
        ev.push_back({ t, MD, btn, 0, 0 });
        ev.push_back({ t + 70, MU, btn, 0, 0 });
        if (slide != 0) turn(yaw + slide * count(), pit, t + 1, t + 60);
    }
    void toward(vec3 p, float& y, float& q) const { // which way the camera has to turn for this
        const vec3 up = A.m->s.w.upAt(s.pos), d = p - A.f.view[0].cam, fl = norm(World::flat(d, up));
        y = -atan2f(dot(cross(s.f, fl), up), dot(s.f, fl));
        q = asinf(clampf(dot(norm(d), up), -1, 1)) - s.pitch;
    }
    bool hits(float y, float q, vec3& p) const { // what lies there
        const vec3 up = A.m->s.w.upAt(s.pos), f = rotAxis(s.f, up, -y);
        return A.m->s.w.ray(A.f.view[0].cam, norm(f * cosf(s.pitch + q) + up * sinf(s.pitch + q)), 200, p);
    }
    void start(vec3 at, float gap_, int phase) {
        ev.clear(), got.clear(), trace[0] = 0;
        s.mode = MD_NONE, s.menu = false, s.drag = false, s.sel.clear(), s.clickAt = -9, s.lastGroup = -1, s.alerts.clear();
        for (float& q : s.keyAt) q = -9;
        A.jump(s, at, true);
        b.step(14, .1f);
        Player& P = A.m->s.pl[s.player];
        P.ore = P.grain = P.flux = 9000, P.charge = 100;
        t = phase * 3.7f, gap = gap_, yaw = pit = 0, strokes = 0;
    }
    void play(int fps) {
        std::stable_sort(ev.begin(), ev.end(), [](const Ev& x, const Ev& y) { return x.t < y.t; });
        A.spy = &got;
        size_t i = 0;
        const float dt = 1000.0f / fps, end = (ev.empty() ? 0 : ev.back().t) + 300;
        for (float now_ = dt; now_ < end; now_ += dt) {
            for (; i < ev.size() && ev[i].t < now_; i++) {
                const Ev& e = ev[i];
                if (e.what == KD) b.K.keyDown(e.k);
                if (e.what == KU) b.K.keyUp(e.k);
                if (e.what == MD) b.K.btnDown(e.k);
                if (e.what == MU) b.K.btnUp(e.k);
                if (e.what == LOOK) b.K.mx += e.x, b.K.my += e.y;
            }
            const bool any = b.K.nev > 0;
            b.step(1, dt / 1000);
            if (any && strlen(trace) < 1500) {
                Ent* on = A.m->s.get(s.pointed);
                snprintf(trace + strlen(trace), 100, " [%.0f: %d selected, mode %d, ground %d, on %s, %d orders]", now_, (int)s.sel.size(), s.mode, s.hasAt, on ? DEF[on->kind].name : "-", (int)(got.size() + A.out.size()));
            }
        }
        A.spy = 0;
        got.erase(std::remove_if(got.begin(), got.end(), [&](const Cmd& c) { return c.type == C_CAM || c.player != s.player; }), got.end());
    }
    static bool same(std::vector<u32> x, std::vector<u32> y) {
        std::sort(x.begin(), x.end()), std::sort(y.begin(), y.end());
        return x == y;
    }
};
static void handsTest() {
    static App a;
    static Renderer r;
    openApp(a, r, 1280, 720, 5);
    Robot b(a, r);
    a.preset(0);
    a.lob.theme = 0, a.lob.seed = 3;
    a.play(a.lob);
    b.ready();
    Seat& s = a.seat[0];
    Sim& sm = a.m->s;
    for (int p = 0; p < 2; p++) sm.pl[p].bot = true, sm.pl[p].skill = 2;
    a.speed = 16;
    while (sm.now() < 60 * 6.5f && !sm.over) b.step(1, .05f);
    a.speed = 1;
    for (int p = 0; p < 2; p++) sm.pl[p].bot = false;
    for (Ent& e : sm.e) // nobody disturbs
        if (isUnit(e.kind) && e.owner == 1) e.hp = -1;
    // the army stands in the open, well apart, in three groups
    vec3 home = V(0, 0, 0), face = sm.pl[s.player].camF;
    std::vector<Ent*> army;
    for (Ent& e : sm.e) {
        if (e.kind == B_HALL && e.owner == s.player && dot(home, home) < 1) home = e.p;
        if (isUnit(e.kind) && e.kind != U_HAULER && e.owner == s.player && !sm.air(e)) army.push_back(&e);
    }
    b.step(20);
    const vec3 up = sm.w.upAt(home), side = norm(cross(up, face));
    if (army.size() > 9) army.resize(9);
    std::vector<vec3> spot;
    for (int i = 0; i < 4000 && spot.size() < army.size(); i++) {
        const float an = i * 2.4f, d = 12 + i * .02f;
        const int c = sm.w.nearestOpen(sm.w.ground(home + face * (cosf(an) * d) + side * (sinf(an) * d)), 6);
        if (c < 0) continue;
        bool free_ = true;
        for (vec3 q : spot) free_ &= len(q - sm.w.cpos[c]) > 7;
        if (free_) spot.push_back(sm.w.cpos[c]);
    }
    for (size_t i = 0; i < army.size() && i < spot.size(); i++) army[i]->p = army[i]->was = spot[i], army[i]->nq = 0;
    std::vector<u32> grp[3], unit, all_;
    for (size_t i = 0; i < army.size(); i++) grp[i % 3].push_back(army[i]->id), unit.push_back(army[i]->id), all_.push_back(army[i]->id);
    Ent *bar = 0, *other = 0;
    for (Ent& e : sm.e)
        if (e.owner == s.player && sm.done(e)) {
            if (e.kind == B_BARRACKS) bar = &e;
            if (e.kind == B_FACTORY || e.kind == B_AIRFIELD) other = &e;
        }
    LOG("hands: %d soldiers, barracks %d, factory %d", (int)army.size(), bar != 0, other != 0);
    if (army.size() < 6 || !bar || !other) return;
    const u32 barId = bar->id, otherId = other->id;
    Hands h(b);
    enum { TRAIN, FIVE, SETGROUP, FARMS, GO, AIMED, PICKKEY, PICKHOUSE, FLICK, MIND, SKY, JOBS };
    static const char* NAME[JOBS] = { "train: F3 Q Q Q E E", "five at once: F3 Shift+Q", "set a group: Ctrl+5", "two farms: B E click, B E click", "three groups go: 1 right click, 2 .., 3 ..", "three groups attack: 1 Q, 2 Q, 3 Q", "click a soldier, then R", "click the Barracks, then Q", "click while the mouse still moves", "B E, changed my mind: 1 right click", "just over the horizon: 1 Q" };
    static const int GAP[5] = { 250, 150, 100, 70, 45 };
    const int N = 10, tick0 = sm.tick;
    int why[JOBS] = {};
    for (int fps : { 60, 30 }) {
        LOG("%d pictures a second. Right orders out of %d tries, at 250 / 150 / 100 / 70 / 45 ms a stroke (240 / 400 / 600 / 860 / 1330 strokes a minute):", fps, N);
        for (int j = 0; j < JOBS; j++) {
            char l[160];
            int o = 0, strokes = 0;
            for (int gi = 0; gi < 5; gi++) {
                int good = 0;
                for (int n = 0; n < N; n++) {
                    sm.tick = tick0; // or the world comes apart before we are through
                    for (size_t i = 0; i < unit.size(); i++) // back to their places
                        if (Ent* e = sm.get(unit[i])) e->p = e->was = spot[i], e->nq = 0, e->tgt = 0;
                    for (Ent& e : sm.e)
                        if (isBuilding(e.kind) && e.owner == s.player && !sm.done(e)) e.hp = -2; // the sites of the last try
                        else if (isBuilding(e.kind) && e.owner == s.player) e.nqueue = 0;
                        else if (e.kind == U_HAULER && e.owner == s.player)
                            for (int i = 0; i < e.nq; i++)
                                if (e.q[i].type == O_BUILD) e.nq = 0;
                    for (int g = 0; g < 3; g++) s.group[g + 1] = grp[g];
                    s.group[5].clear();
                    Ent* u = sm.get(unit[n % unit.size()]);
                    if (!u) continue;
                    s.high = s.highWant = j == FARMS ? 30.0f : 18.0f;
                    h.start(j == PICKHOUSE ? sm.get(barId)->p : j == PICKKEY || j == FLICK ? u->p : home, (float)GAP[gi], n);
                    const std::vector<Cmd>& c = h.got;
                    float y, q;
                    if (j == TRAIN) {
                        h.key(VK_F3), h.key('Q'), h.key('Q'), h.key('Q'), h.key('E'), h.key('E');
                        h.play(fps);
                        int k[2] = {};
                        for (const Cmd& e : c) k[0] += e.type == C_TRAIN && e.k == U_RIFLE, k[1] += e.type == C_TRAIN && e.k == U_LANCER;
                        good += k[0] == 3 && k[1] == 2;
                    } else if (j == FIVE) {
                        h.key(VK_F3), h.key('Q', VK_SHIFT);
                        h.play(fps);
                        good += c.size() == 5;
                    } else if (j == SETGROUP) {
                        s.sel = all_;
                        h.key('5', VK_CONTROL);
                        h.play(fps);
                        good += h.same(s.group[5], all_);
                    } else if (j == FARMS) {
                        vec3 at[2];
                        float yy[2], qq[2];
                        int k = 0;
                        for (int i = 0; i < 1600 && k < 2; i++) {
                            const float ty = (i & 1 ? 1 : -1) * (i % 80) * .04f, tq = .38f - (i / 80) * .035f;
                            vec3 p;
                            if (!h.hits(ty, tq, p) || sm.canPlace(B_FARM, sm.snap(B_FARM, p), s.player) || (k && len(p - at[0]) < 13)) continue;
                            at[k] = p, yy[k] = ty, qq[k] = tq, k++;
                        }
                        if (k < 2) {
                            if (!n) LOG("  no room for two farms");
                            continue;
                        }
                        for (int i = 0; i < 2; i++) h.key('B'), h.key('E'), h.look(yy[i], qq[i]), h.click(0);
                        h.play(fps);
                        bool ok = c.size() == 2;
                        for (int i = 0; ok && i < 2; i++) ok = c[i].type == C_BUILD && c[i].k == B_FARM && len(c[i].p - at[i]) < 3;
                        good += ok;
                    } else if (j == GO || j == AIMED) {
                        vec3 at[3];
                        bool ok = true;
                        for (int i = 0; i < 3; i++) {
                            const float ty = -.35f + .3f * ((i + n) % 3), tq = -.06f - .1f * i;
                            ok &= h.hits(ty, tq, at[i]);
                            h.key('1' + i), h.look(ty, tq);
                            if (j == GO) h.click(1);
                            else h.key('Q');
                        }
                        h.play(fps);
                        ok &= c.size() == 3;
                        for (int i = 0; ok && i < 3; i++) ok = h.same(c[i].ids, grp[i]) && len(c[i].p - at[i]) < 3.5f && (j == GO || c[i].type == C_AMOVE);
                        if (!ok && why[j]++ < 2) {
                            LOG("    not right at %d ms: %d orders, wanted %d %d %d soldiers", GAP[gi], (int)c.size(), (int)grp[0].size(), (int)grp[1].size(), (int)grp[2].size());
                            for (const Cmd& e : c) LOG("      type %d, group %d, %d soldiers, from the three places %.1f %.1f %.1f, target %u", e.type, h.same(e.ids, grp[0]) ? 1 : h.same(e.ids, grp[1]) ? 2 : h.same(e.ids, grp[2]) ? 3 : 0, (int)e.ids.size(), len(e.p - at[0]), len(e.p - at[1]), len(e.p - at[2]), e.t);
                            LOG("     %s", h.trace);
                        }
                        good += ok;
                    } else if (j == PICKKEY || j == PICKHOUSE || j == FLICK) {
                        Ent* e = j == PICKHOUSE ? sm.get(barId) : u;
                        s.sel.clear();
                        if (j == PICKHOUSE) s.sel.push_back(otherId);
                        else
                            for (u32 id : all_)
                                if (id != u->id) s.sel.push_back(id);
                        h.toward(j == PICKHOUSE ? e->p + sm.w.upAt(e->p) * 2.0f : sm.middle(*e), y, q);
                        h.look(y, q);
                        h.click(0, j == FLICK ? (n & 1 ? 70.0f : -70.0f) : 0.0f);
                        if (j != FLICK) h.key(j == PICKHOUSE ? 'Q' : 'R');
                        h.play(fps);
                        if (j == FLICK) good += s.sel.size() == 1 && s.sel[0] == u->id;
                        else good += c.size() == 1 && c[0].type == (j == PICKHOUSE ? C_TRAIN : C_HOLD) && c[0].ids.size() == 1 && c[0].ids[0] == e->id && (j != PICKHOUSE || c[0].k == U_RIFLE);
                    } else if (j == MIND) {
                        h.key('B'), h.key('E'), h.key('1'), h.look(.2f, 0), h.click(1);
                        h.play(fps);
                        good += c.size() == 1 && h.same(c[0].ids, grp[0]) && c[0].type != C_BUILD;
                    }
                    else if (j == SKY) {
                        vec3 p;
                        float tq = -.1f;
                        while (tq < .6f && h.hits(0, tq, p)) tq += .01f;
                        h.key('1'), h.look(0, tq + .08f), h.key('Q');
                        h.play(fps);
                        good += c.size() == 1 && c[0].type == C_AMOVE && h.same(c[0].ids, grp[0]);
                    }
                    strokes = h.strokes;
                }
                o += snprintf(l + o, sizeof l - o, " %2d", good);
            }
            LOG("  %-46s %d strokes: %s", NAME[j], strokes, l);
        }
    }
    // the keys that take selections apart
    h.start(home, 100, 0);
    s.sel = all_;
    b.key('N');
    const std::vector<u32> one = s.sel;
    b.key('N', false, true);
    std::vector<u32> both = one;
    both.insert(both.end(), s.sel.begin(), s.sel.end());
    LOG("N: %d of %d, the other half %d, together everybody: %s", (int)one.size(), (int)all_.size(), (int)s.sel.size(), h.same(both, all_) ? "yes" : "NO");
    s.sel.clear();
    a.choose(s, all_, false);
    char ks[200] = "";
    for (int i = 0; i < 5; i++) {
        b.key('Y');
        snprintf(ks + strlen(ks), 36, " %d %s,", (int)s.sel.size(), DEF[sm.get(s.sel[0])->kind].name);
    }
    LOG("Y five times:%s", ks);
    b.key(VK_F2);
    const int whole = (int)s.sel.size();
    b.key(VK_F2, true);
    LOG("F2: %d, Ctrl+F2: %d", whole, (int)s.sel.size());
    { // the panel at the bottom: every button of it, one after the other
        for (Ent& e : sm.e)
            if (isBuilding(e.kind) && e.owner == s.player) e.nqueue = 0;
        s.sel.clear();
        b.key(VK_TAB);
        int hit = 0;
        const App::Rect q = a.selRect(s);
        for (float x = q.x; x < q.x + q.w; x += 30 * a.S) {
            s.sel.clear();
            b.K.cx = x, b.K.cy = q.y + q.h - 40 * a.S;
            b.step(2);
            b.click();
            b.step(12);
            hit += s.sel.size() == 1 && isBuilding(sm.get(s.sel[0])->kind);
        }
        LOG("panel of idle buildings: %d clicks picked one", hit);
        b.key(VK_TAB);
    }
    a.end();
}
// how it feels: does the view stop where the finger stops, does the crosshair keep its place, do clicks land while flying
static void feelTest() {
    static App a;
    static Renderer r;
    openApp(a, r, 1280, 720, 5);
    Robot b(a, r);
    a.preset(0);
    a.lob.seed = 3;
    for (int th : { 0, 3, 6 }) {
        a.lob.theme = th;
        a.play(a.lob);
        b.ready();
        Seat& s = a.seat[0];
        Sim& sm = a.m->s;
        const vec3 home = sm.pl[s.player].cam;
        sm.pl[1].bot = false;
        LOG("%s", THEMES[th].name);
        for (int fps : { 30, 60, 144 }) {
            const float dt = 1.0f / fps;
            auto fresh = [&] {
                s.f = sm.pl[s.player].camF, s.high = s.highWant = 18;
                a.jump(s, home, true);
                b.step(fps, dt);
            };
            fresh();
            vec3 p0 = s.pos;
            b.K.down['D'] = true;
            float t90 = 0, most = 0;
            for (int i = 0; i < fps; i++) {
                b.step(1, dt);
                most = tmax(most, len(s.vel));
                if (!t90 && len(s.vel) > .9f * (18 + 18 * 1.7f)) t90 = (i + 1) * dt;
            }
            const float way = len(s.pos - p0);
            b.K.down['D'] = false;
            p0 = s.pos;
            float still = 0;
            vec3 at = s.at;
            for (int i = 0; i < fps; i++) {
                b.step(1, dt);
                if (len(s.at - at) > .02f) still = (i + 1) * dt;
                at = s.at;
            }
            const float slide = len(s.pos - p0);
            fresh();
            vec3 z0 = s.at;
            if (fps == 60) LOG("  a jump leaves the crosshair %.2f m from the place", len(s.at - sm.w.ground(home)));
            b.K.wheel = 360;
            b.step(fps, dt);
            const float in = len(s.at - z0);
            fresh();
            z0 = s.at;
            b.K.wheel = -360;
            b.step(fps, dt);
            LOG("  %3d a second: one second of flying %.1f m, full speed after %.2f s, slides %.2f m after letting go, crosshair rests after %.2f s; three notches of the wheel move the crosshair %.1f m in, %.1f m out", fps, way, t90, slide, still, in, len(s.at - z0));
        }
        // soldiers to aim at
        std::vector<u32> own;
        const vec3 up = sm.w.upAt(home), f = sm.pl[s.player].camF, sd = norm(cross(up, f));
        int c0 = sm.w.nearestOpen(sm.w.ground(home - f * 22), 30);
        const vec3 mid = sm.w.cpos[c0 < 0 ? 0 : c0];
        for (int i = 0; i < 6; i++) own.push_back(sm.spawn(U_RIFLE, s.player, sm.w.ground(mid + sd * ((i % 3 - 1) * 3.0f) + f * ((i / 3) * 3.0f)), f, true).id);
        b.step(5);
        std::vector<vec3> stand;
        for (u32 id : own) stand.push_back(sm.get(id)->p);
        auto back = [&] {
            for (size_t i = 0; i < own.size(); i++)
                if (Ent* e = sm.get(own[i])) e->p = e->was = stand[i], e->nq = 0;
        };
        int hit = 0, sweep = 0, n = 0;
        s.high = s.highWant = 18; // the wheel was used above
        for (int hold : { 2, 5, 9, 16 }) // a click of 33 to 270 ms on a soldier, flying sideways
            for (size_t i = 0; i < own.size(); i++, n++) {
                back();
                s.f = f;
                a.jump(s, stand[i], true);
                b.step(20, .05f);
                b.K.down[i & 1 ? 'A' : 'D'] = true;
                back();
                for (int q = 0; q < 40 && s.pointed != own[i]; q++) { // follow it with the crosshair, as one does
                    const View& v = a.f.view[0];
                    const vec3 d = norm(a.mid(*sm.get(own[i])) - (v.cam + s.vel * (1 / 60.0f))); // where the view will be in the next frame
                    b.K.mx = dot(d, v.r) / .002f, b.K.my = -dot(d, v.u) / .002f;
                    b.step(1, 1 / 60.0f);
                }
                if (s.pointed != own[i] && hold == 2) {
                    LOG("    never on soldier %d. Crosshair at 640 360, land %.1f m away:", (int)i, len(s.at - a.f.view[0].cam));
                    for (size_t q = 0; q < own.size(); q++) {
                        float x = 0, y = 0;
                        const Ent& e = *sm.get(own[q]);
                        App::proj(a.f.view[0], a.mid(e), x, y);
                        LOG("      soldier %d at %.0f %.0f, %.1f m away, %.2f m from soldier %d, moved %.2f m%s", (int)q, x, y, len(e.p - a.f.view[0].cam), len(e.p - sm.get(own[i])->p), (int)i, len(e.p - stand[q]), s.pointed == own[q] ? " <- picked" : "");
                    }
                }
                s.sel.clear();
                b.K.btnDown(0);
                b.step(hold, 1 / 60.0f);
                b.K.btnUp(0);
                b.step(2, 1 / 60.0f);
                b.K.down['A'] = b.K.down['D'] = false;
                const bool ok = s.sel.size() == 1 && s.sel[0] == own[i];
                hit += ok;
                if (!ok) LOG("    missed: soldier %d, held %d frames, on it %d, got %d things (%s), %.1f m away, pitch %.2f, %.1f m high", (int)i, hold, s.dragOn == own[i], (int)s.sel.size(), s.sel.empty() ? "-" : DEF[sm.get(s.sel[0])->kind].name, len(sm.get(own[i])->p - a.f.view[0].cam), s.pitch, s.high);
            }
        // hold the button left of them all and fly over: the box has to stay on the ground where it began
        back();
        s.f = f;
        a.jump(s, sm.w.ground(mid + sd * 9 + f * 9), true);
        b.step(20, .05f);
        s.sel.clear();
        b.K.btnDown(0);
        b.step(1, 1 / 60.0f);
        b.K.my = 250;
        b.K.down['D'] = true;
        b.step(24, 1 / 60.0f);
        b.K.down['D'] = false;
        b.step(12, 1 / 60.0f);
        b.K.btnUp(0);
        b.step(2, 1 / 60.0f);
        for (u32 id : own) sweep += std::find(s.sel.begin(), s.sel.end(), id) != s.sel.end();
        // an enemy right behind one of ours
        back();
        const u32 fid = sm.spawn(U_ANVIL, 1, sm.w.ground(stand[0] + f * 1.6f), f, true).id;
        s.f = f;
        a.jump(s, stand[0], true);
        std::vector<Cmd> got;
        s.sel.assign(own.begin() + 1, own.end());
        b.step(2, 1 / 60.0f);
        {
            const View& v = a.f.view[0];
            const vec3 d = norm(a.mid(*sm.get(own[0])) - v.cam);
            b.K.mx = dot(d, v.r) / .002f, b.K.my = -dot(d, v.u) / .002f;
        }
        a.spy = &got;
        b.click(1);
        b.step(4);
        a.spy = 0;
        bool attack = false;
        for (const Cmd& c : got) attack |= c.type == C_ATTACK && c.t == fid;
        LOG("  clicks while flying: %d of %d right; sweep by flying: %d of %d soldiers; right click on an enemy behind one of ours: %s", hit, n, sweep, (int)own.size(), attack ? "attacks" : "WALKS THERE");
    }
    a.end();
}
// two copies of a match fed the same way have to stay the same, and so do host and guest over a real connection
static void netTest() {
    static Match x, y;
    for (int th = 0; th < NTHEME; th += 4) {
        Setup u = botSetup(th, 5 + th, 2, 2, true);
        x.init(u), y.init(u);
        int bad = 0;
        for (int i = 0; i < TPS * 60 * 6 && !bad; i++) {
            x.run({}), y.run({});
            if ((i & 63) == 0 && x.s.sum() != y.s.sum()) bad = i;
        }
        LOG("twin matches on %s: %s", THEMES[th].name, bad ? "DIFFERENT" : "the same");
    }
    static Net h, g;
    const int port = 47690;
    h.lob.clear();
    h.lob.kind[0] = SL_HUMAN, h.lob.kind[1] = SL_OPEN, h.lob.kind[2] = SL_BOT, h.lob.kind[3] = SL_BOT;
    h.lob.team[0] = h.lob.team[2] = 0, h.lob.team[1] = h.lob.team[3] = 1;
    h.lob.theme = 6, h.lob.seed = 9;
    LOG("host: %d %s", h.host("Host", true, port), h.why);
    LOG("join: %d %s", g.join("127.0.0.1:47690", "Guest"), g.why);
    auto both = [&](int n) {
        for (int i = 0; i < n; i++) h.poll(), g.poll(), Sleep(1);
    };
    both(200);
    LOG("guest mode %d, slot %d, sees host \"%s\", host sees \"%s\"", g.mode, g.mySlot, g.lob.name[0], h.lob.name[1]);
    g.say("hello");
    both(30);
    LOG("chat arrived: %s", h.chat.empty() ? "NO" : h.chat[0].text);
    h.start();
    both(60);
    LOG("guest was told to start: %d", g.fresh);
    x.init(h.lob.setup()), y.init(g.lob.setup());
    g.iAmLoaded();
    both(60);
    LOG("host may begin: %d", h.begin());
    u32 r = 5;
    int behind = 0, sent = 0;
    for (int i = 0; i < TPS * 60 * 3; i++) {
        std::vector<Cmd> a, b;
        for (int k = 0; k < 2; k++) { // both throw orders at everything they have
            if (rnd32(r) % 5) continue;
            Match& M = k ? y : x;
            Cmd c = mkCmd(k, rnd32(r) % 3 ? C_AMOVE : C_TRAIN);
            c.k = (u8)(U_HAULER), c.p = M.s.w.ground(M.s.w.spots[rnd32(r) % M.s.w.spots.size()].p);
            for (Ent& e : M.s.e)
                if (e.kind && e.owner == k && rnd32(r) % 3) c.ids.push_back(e.id);
            (k ? b : a).push_back(c);
            sent++;
        }
        h.order(a);
        if (!b.empty()) g.order(b);
        h.bundle();
        h.poll(), g.poll();
        while (!h.ticks.empty()) {
            x.run(h.ticks.front()), h.ticks.pop_front();
            if (x.s.tick % TPS == 0) h.sum(x.s.tick, x.s.sum());
        }
        if (rnd32(r) % 4 == 0) continue; // the guest stutters
        while (!g.ticks.empty()) {
            y.run(g.ticks.front()), g.ticks.pop_front();
            if (y.s.tick % TPS == 0) g.sum(y.s.tick, y.s.sum());
        }
        behind = tmax(behind, x.s.tick - y.s.tick);
        if ((i & 31) == 0) Sleep(1);
    }
    both(100);
    while (!g.ticks.empty()) y.run(g.ticks.front()), g.ticks.pop_front();
    LOG("after %d ticks and %d orders: host %08x, guest %08x at %d, at most %d behind, desync %d %d, ping %d", x.s.tick, sent, x.s.sum(), y.s.sum(), y.s.tick, behind, h.desync, g.desync, h.peers.empty() ? -1 : h.peers[0].ping);
    LOG(x.s.sum() == y.s.sum() && x.s.tick == y.s.tick ? "NETWORK OK" : "NETWORK FAILED");
    g.stop();
    both(50);
    LOG("after the guest left: %d peers, %d gone", (int)h.peers.size(), (int)h.gone.size());
    h.stop();
}
static void soundTest() { // nothing is played, only measured
    static Audio a;
    a.synth();
    for (int i = 0; i < SN_COUNT; i++) {
        double q = 0;
        bool bad = false;
        for (float x : a.snd[i]) q += x * x, bad |= !(x == x) || fabsf(x) > 1.01f;
        LOG("%-9s %.2f s, loudness %.3f%s", SNAME[i], a.snd[i].size() / 44100.0f, sqrt(q / a.snd[i].size()), bad ? " BROKEN" : "");
    }
    for (int k = 0; k < 2; k++) {
        a.band.want = (float)k;
        double q = 0;
        float pk = 0;
        for (int i = 0; i < 44100 * 40; i++) {
            float l, r;
            a.band.render(l, r);
            if (i > 44100 * 20) q += l * l, pk = tmax(pk, fabsf(l));
        }
        LOG("music at %d: loudness %.3f, peak %.2f, heat %.2f", k, sqrt(q / (44100 * 20)), pk, a.band.heat);
    }
}
static void shotsModels(const char* cmd);
// the real way onto a screen, with a window that is never shown: swapchain, new sizes, vsync off and on, a screenshot, a rematch
static void windowTest() {
    static App a;
    static Renderer r;
    HINSTANCE hi = GetModuleHandleA(0);
    WNDCLASSEXA wc = { sizeof wc };
    wc.lpfnWndProc = DefWindowProcA, wc.hInstance = hi, wc.lpszClassName = "operand_test";
    RegisterClassExA(&wc);
    HWND w = CreateWindowExA(0, "operand_test", "", WS_POPUP, 0, 0, 1280, 720, 0, 0, hi, 0);
    r.init(w, hi, true, true);
    a.skyThreads = 3;
    a.init(&r, 9);
    a.title();
    Robot b(a, r);
    b.step(3, 1 / 30.0f, true); // drawn while nothing is loaded yet
    b.ready();
    b.step(60, 1 / 60.0f, true);
    LOG("title drawn at %dx%d", r.W, r.H);
    static const int SZ[4][2] = { { 1600, 900 }, { 800, 600 }, { 1920, 1080 }, { 1280, 720 } };
    for (int k = 0; k < 4; k++) {
        a.preset(k & 1), a.lob.theme = k * 2 + 1, a.lob.seed = 40 + k;
        a.play(a.lob);
        for (int i = 0; i < 20; i++) b.step(1, 1 / 60.0f, true);
        b.ready();
        SetWindowPos(w, 0, 0, 0, SZ[k][0], SZ[k][1], SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOMOVE);
        r.dirty = true, r.vsync = k & 1;
        LARGE_INTEGER fq, t0, t1;
        QueryPerformanceFrequency(&fq);
        b.step(10, 1 / 60.0f, true);
        QueryPerformanceCounter(&t0);
        b.step(120, 1 / 60.0f, true);
        QueryPerformanceCounter(&t1);
        LOG("%s at %dx%d, vsync %d: %.2f ms a frame", THEMES[a.lob.theme].name, r.W, r.H, (int)r.vsync, (t1.QuadPart - t0.QuadPart) * 1000.0 / fq.QuadPart / 120);
        if (k == 2) snprintf(r.shotPath, sizeof r.shotPath, "shots\\window.png"), b.step(2, 1 / 60.0f, true);
    }
    a.title();
    b.ready();
    b.step(10, 1 / 60.0f, true);
    LOG("window: validation errors %d", g_validationErrors);
    a.end();
    r.shutdown();
    DestroyWindow(w);
    LOG("WINDOW OK");
}
static int runTests(const char* cmd) {
    if (has(cmd, "window")) windowTest();
    if (has(cmd, "net")) netTest();
    if (has(cmd, "sound")) soundTest();
    if (has(cmd, "menus")) shotsMenus();
    if (has(cmd, "hud")) shotsHud(cmd);
    if (has(cmd, "bots")) runBots(cmd);
    if (has(cmd, "apm")) runApm(cmd);
    if (has(cmd, "hands")) handsTest();
    if (has(cmd, "feel")) feelTest();
    if (has(cmd, "lab ")) runLab(cmd);
    if (has(cmd, "party")) shotsParty<Robot>(cmd);
    if (has(cmd, "watch")) shotsWatch<Robot>();
    if (has(cmd, "lands")) runLands();
    if (has(cmd, "models")) shotsModels(cmd);
    if (has(cmd, "world")) shotsWorld(cmd);
    return 0;
}
static void shotsModels(const char* cmd) {
    static models::Builder mb;
    mb.build();
    static const char* PR[5] = { "oak", "poplar", "chipped granite", "tall grass", "daisies" };
    mb.props(PR);
    static Renderer R;
    R.W = 1280, R.H = 720;
    R.init(0, 0, true, false);
    R.setModels(mb);
    LOG("models: %u triangles", mb.fixed / 3);
    static FrameDesc f;
    int only = argOf(cmd, "only ", -1);
    static const char* NAME[K_COUNT] = { "", "hauler", "rifle", "lancer", "mender", "whippet", "anvil", "longbow", "stilt", "shrike", "pelican", "hall", "farm", "refinery", "barracks", "factory", "airfield", "lab", "turret", "ore", "vent" };
    for (int k = 1; k < K_COUNT; k++) {
        if (only >= 0 && k != only) continue;
        u32 n = 0;
        static std::vector<Inst> l[M_COUNT];
        for (auto& q : l) q.clear();
        Stage s;
        s.near_ = s.far_ = l;
        Pose p;
        p.kind = k, p.id = 3, p.time = 1.3f, p.carry = 3, p.moving = isUnit(k) && k != U_LONGBOW ? 1.0f : 0.0f, p.walked = .75f, p.deploy = 1, p.grow = 1;
        pose(s, p);
        for (int m = 0; m < M_COUNT; m++) n += (u32)l[m].size() * mb.range[m].count / 3;
        LOG("%-9s %6u triangles", NAME[k], n);
        bool fly = k == U_SHRIKE || k == U_PELICAN;
        float size = k == U_STILT ? 3.4f : isUnit(k) ? DEF[k].radius * 1.55f + .5f : isBuilding(k) ? tmax(DEF[k].radius, TALL_OF[k] * .6f) * 1.05f : DEF[k].radius * 1.4f;
        float mid = fly ? AIR_HIGH + .3f : TALL_OF[k] * .45f;
        if (fly) size = DEF[k].radius * 1.7f;
        shotModel(R, f, NAME[k], size, mid, [](Stage& s, void* a) { pose(s, *(Pose*)a); }, &p);
    }
    if (only < 0) {
        shotModel(R, f, "drone", 1.3f, .2f, [](Stage& s, void*) { s.put(M_DRONE, shift(0, .4f, 0)); }, 0);
        Letters L;
        L.load();
        L.make(1);
        R.setTex(R.font, Letters::SW, Letters::SH, VK_FORMAT_R8_UNORM, L.pix.data(), 1);
        Icons I;
        I.make(mb);
        R.setTex(R.icons, Icons::S * Icons::COLS, Icons::S * Icons::ROWS, Renderer::CF, I.pix.data(), 4);
        f.clear();
        f.shape = 3, f.world = 0;
        View& v = f.view[0];
        v.cam = V(0, 0, 0), v.f = V(0, 0, 1), v.r = V(-1, 0, 0), v.u = V(0, 1, 0), v.tx = 1, v.ty = .6f, v.zn = .1f, v.zf = 100, v.x = v.y = 0, v.w = R.W, v.h = R.H;
        Ui u;
        u.L = &L;
        u.begin(&f.ui);
        u.quad(0, 0, 1280, 720, PANEL);
        for (int p = 0; p < PLAYERS; p++)
            for (int k = 1; k < K_COUNT; k++) u.icon(k, p, 10 + (k - 1) * 63.0f, 10 + p * 66.0f, 60);
        for (int k = 0; k < IC_SYMS; k++) u.sym(k, 10 + k % 14 * 60.0f, 290 + k / 14 * 60.0f, 52);
        u.text(20, 420, T_HUGE, INK, "OPERAND");
        u.text(700, 420, T_TITLE, AMB, "Commander 0123");
        u.text(700, 490, T_HEAD, INK, "Barracks, Factory & Lab");
        u.text(700, 530, T_BIG, INK, "Rifleman 50 ore  10 grain  (Q) 12:45");
        u.wrap(700, 565, 500, T_TEXT, INK, "The quick brown fox jumps over the lazy dog, then trains 24 riflemen; 100% of them \xb7 eat grain.");
        u.text(700, 640, T_SMALL, DIM, "The quick brown fox jumps over the lazy dog 0123456789");
        snprintf(R.shotPath, sizeof R.shotPath, "shots\\icons.png");
        R.draw(f);
    }
    LOG("validation errors: %d", g_validationErrors);
    R.shutdown();
}
