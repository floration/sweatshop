// app.h - the commander: camera, pointing, selecting, giving orders, and everything around a match (loading, ticking, who hears what).
// What it looks like is in hud.h (during a match) and menu.h.
#pragma once
#include <deque>
#include "net.h"
#include "audio.h"
#include "ui.h"

struct Cfg {
    int volume = 70, music = 45, sens = 100, padSens = 100, fov = 60, invert = 0, fullscreen = 1, vsync = 1, hints = 1, edge = 1;
    char name[24] = "Commander", ip[64] = "";
    int theme = 0, kind[PLAYERS] = { -1, -1, -1, -1 }, team[PLAYERS] = {}, skill[PLAYERS] = {}; // the last match that was set up
    int form = 0, labTheme = 0, apm[PLAYERS] = { 120, 120, 120, 120 }, wit[PLAYERS] = { 70, 70, 70, 70 }, craft[PLAYERS] = { 30, 30, 30, 30 }; // the lab: bots against bots, a set for every team
};
static const int APM_MIN = 10, APM_MAX = 300;
struct Pad {
    bool on;
    u32 down, hit;
    float lx, ly, rx, ry, lt, rt;
};
enum { PB_UP = 1, PB_DOWN = 2, PB_LEFT = 4, PB_RIGHT = 8, PB_START = 16, PB_BACK = 32, PB_L3 = 64, PB_R3 = 128, PB_LB = 256, PB_RB = 512, PB_A = 0x1000, PB_B = 0x2000, PB_X = 0x4000, PB_Y = 0x8000 };
struct Keys { // one frame of what the hands did
    bool hit[256], down[256], mb[3], mbHit[3];
    float mx, my, cx, cy; // mouse travel; where the pointer is
    int wheel;
    char typed[32];
    bool moved;
    Pad pad;
    struct Ev { // a stroke, with what was held and where the mouse was at that moment. Several fit into one frame, in the right order
        u8 k, btn; // btn: 0 a key, 1 a mouse button goes down, 2 it comes up
        bool ctrl, shift, alt, left, mid;
        float mx, my, cx, cy;
    } ev[40];
    int nev;
    void push(int k, int btn) {
        if (nev < 40) ev[nev++] = { (u8)k, (u8)btn, down[VK_CONTROL], down[VK_SHIFT], down[VK_MENU], mb[0], mb[2], mx, my, cx, cy };
    }
    void keyDown(int k) {
        hit[k] = down[k] = true;
        if (k != VK_SHIFT && k != VK_CONTROL && k != VK_MENU && k != 'W' && k != 'A' && k != 'S' && k != 'D') push(k, 0);
    }
    void keyUp(int k) { down[k] = false; }
    void btnDown(int b) {
        mb[b] = mbHit[b] = true;
        if (b < 2) push(b, 1);
    }
    void btnUp(int b) {
        mb[b] = false;
        if (b < 2) push(b, 2);
    }
    void next() { // a new frame begins
        memset(hit, 0, sizeof hit), memset(mbHit, 0, sizeof mbHit);
        mx = my = 0, wheel = 0, typed[0] = 0, moved = false, nev = 0;
    }
};

enum { MD_NONE, MD_PLACE, MD_TARGET };
enum { A_NONE, A_AMOVE, A_STOP, A_HOLD, A_PATROL, A_DEPLOY, A_TRAIN, A_BUILD, A_MENU, A_CANCEL, A_SCRAP };
struct Slot {
    int act = A_NONE, arg = 0, icon = 0;
    bool sym = false, ok = true, lit = false;
    const char* name = "";
};
static const char CARDKEY[] = "QERTZXCVFGHB";
struct Marker {
    vec3 p, c;
    float t;
};
struct Alert {
    char text[96];
    float t;
    Rgba c;
    int type, times = 1;
};
struct Floater {
    vec3 p;
    char text[24];
    float t;
    Rgba c;
};
struct Seat { // one person at this PC, or somebody looking on
    int player = -1;
    bool pad = false, cursor = false, menu = false, drag = false, dragBox = false, hasAt = false, bigMap = false, anyAlert = false, alt = false, shift = false, over = false;
    int x = 0, y = 0, w = 0, h = 0;
    vec3 pos = { 0, 1, 0 }, f = { 1, 0, 0 }, vel = { 0, 0, 0 };
    float pitch = -.6f, high = 17, highWant = 17, lvl = 0, cx = 0, cy = 0;
    std::vector<u32> sel, group[10];
    int lastGroup = -1, mode = MD_NONE, what = 0;
    std::vector<u32> whole, part, rest; // Y: what the kinds are taken from, and the kind taken last. N: the other half
    bool dragShift = false, dragCtrl = false;
    u32 dragOn = 0; // what was under the crosshair when the button went down
    float dragAt = -9, dragX = 0, dragY = 0; // when, and how far the mouse has gone since, in pixels
    float dragCx = 0, dragCy = 0;
    float tilt = -.62f, jumped = 9; // how steep the view was before the last jump, and after it
    bool dragLand = false;
    vec3 dragP = { 0, 0, 0 }; // the ground where the sweep began
    u32 foeOn = 0;            // the enemy at the crosshair, even with one of ours in front
    float groupAt = -9, clickAt = -9, keyAt[8] = { -9, -9, -9, -9, -9, -9, -9, -9 };
    u32 clickOn = 0, pointed = 0;
    vec3 dragDir = { 0, 0, 1 }, at = { 0, 0, 0 }, ray = { 0, 0, 1 }, lastAlert = { 0, 0, 0 };
    std::vector<Marker> marks;
    std::vector<Alert> alerts;
    std::vector<Floater> floats;
    float hurt = 0, camAt = 0;
    std::vector<float> fogNow, fogWant;
    int fogTick = -1;
    float foodAt = -99; // when it was last said that food runs short
    std::vector<u32> fog, map;
    Slot card[12];
    int padSlot = 0, idleAt = 0, hallAt = 0, cuts = 0, mapTick = -99;
    bool moved = false; // the army was sent out at least once
};
struct Cue {
    int id;
    bool here;
    vec3 p;
    float gain, rate;
};
enum { PG_TITLE, PG_SETUP, PG_JOIN, PG_OPTIONS, PG_HELP, PG_LAB, PG_LOAD, PG_PLAY, PG_RESULT };

struct App {
    Cfg cfg;
    Renderer* R = 0;
    Letters L;
    Icons I;
    Ui u;
    Scene sc;
    FrameDesc f;
    models::Builder mb;
    Net net;
    Lobby lob;
    Match* m = 0;
    Seat seat[2];
    int seats = 0, page = PG_TITLE, back = PG_TITLE, W = 0, H = 0, helpPage = 0, speed = 1, optFrom = PG_TITLE;
    bool paused = false, quit = false, cfgDirty = false, save = false, online = false, attract = true, typing = false, waitText = false;
    float S = 1, now = 0, acc = 0, alpha = 0, fade = 1, overAt = -1, sumAt = 0, war = 0;
    char* edit = 0; // the text being typed
    int editN = 0;
    char say[120] = {}, note[160] = {};
    float noteAt = -99;
    std::vector<Cue> cues;
    std::vector<Cmd> out;
    std::vector<int> vcell; // the cell at every corner of the land
    std::vector<u32> mapCol;
    std::vector<int> mapCell;
    u32 seedAt = 1;
    float lastClick = -9;
    // ---- the lab: bots against bots with their heads and hands set by you, and you looking on
    bool lab = false, follow = true;
    int tally[PLAYERS] = {}, draws = 0; // wins of every team since something was changed
    Cfg tallied;
    int cmdsAt[PLAYERS][16] = {}, liveApm[PLAYERS] = {}, liveTick = -99, liveN = 0;
    size_t newsAt[PLAYERS] = {};
    struct Bang {
        vec3 p;
        float t;
    };
    std::vector<Bang> bangs; // where was shot lately
    vec3 watchAt = { 0, 0, 0 };
    float watchSince = -99, watchLook = -99;
    int watchTurn = 0;
    static int teamsOf(int form) { return form < 2 ? 2 : form + 1; } // 0 one against one, 1 two against two, 2 three teams, 3 four
    void playLab() {
        lob.clear();
        if (!labSeed) labSeed = roll();
        lob.theme = cfg.labTheme, lob.seed = labSeed;
        for (int i = 0; i < PLAYERS; i++) {
            const bool in = i < (cfg.form == 1 ? 4 : teamsOf(cfg.form));
            lob.kind[i] = in ? SL_BOT : SL_CLOSED, lob.team[i] = cfg.form == 1 ? i / 2 : i, lob.skill[i] = 3;
        }
        bool same = tallied.form == cfg.form;
        for (int t = 0; t < teamsOf(cfg.form); t++) same &= tallied.apm[t] == cfg.apm[t] && tallied.wit[t] == cfg.wit[t] && tallied.craft[t] == cfg.craft[t];
        if (!same) memset(tally, 0, sizeof tally), draws = 0;
        tallied = cfg, save = true;
        lab = true, follow = true;
        play(lob);
    }
    u32 labSeed = 0;
    void watching() { // once a frame while looking on: what the bots say, how fast they are, where something happens
        const Sim& s = m->s;
        if (s.tick < liveTick) liveTick = -99;
        if (s.tick - liveTick >= TPS) {
            if (liveTick < 0) liveN = 0;
            liveTick = s.tick;
            for (int i = 0; i < PLAYERS; i++) {
                const int back = tmin(liveN, 15);
                cmdsAt[i][liveN & 15] = s.pl[i].cmds;
                liveApm[i] = back ? (s.pl[i].cmds - cmdsAt[i][(liveN - back) & 15]) * 60 / back : 0;
                if (s.pl[i].tuned) liveApm[i] = tmin(liveApm[i], s.pl[i].apm); // a moment saved up can fall into the last 15 seconds
            }
            liveN++;
        }
        for (int i = 0; i < PLAYERS; i++)
            for (const std::vector<Bot::News>& n = m->bot[i].news; newsAt[i] < n.size(); newsAt[i]++) alert(seat[0], 100 + i, rgba(TEAMCOL[i] * .7f + V(.3f, .3f, .3f)), 0, "%s: %s", COLNAME[i], n[newsAt[i]].text);
        for (size_t i = 0; i < bangs.size();)
            if (now - bangs[i].t > 1.5f) bangs[i] = bangs.back(), bangs.pop_back();
            else i++;
        if (now - watchLook < .4f) return;
        watchLook = now;
        vec3 best = V(0, 0, 0);
        int bn = 0, here = 0;
        for (size_t i = 0; i < bangs.size(); i += 1 + bangs.size() / 60) {
            int n = 0;
            for (const Bang& b : bangs) n += len(b.p - bangs[i].p) < 18;
            if (n > bn) bn = n, best = bangs[i].p;
            if (len(bangs[i].p - watchAt) < 30) here = tmax(here, n);
        }
        const float held = now - watchSince;
        if (here) { // stay with it, unless something much bigger goes on elsewhere
            if (bn > here * 3 && held > 5) watchAt = best, watchSince = now;
            else {
                vec3 mid = V(0, 0, 0);
                int n = 0;
                for (const Bang& b : bangs)
                    if (len(b.p - watchAt) < 30) mid += b.p, n++;
                watchAt = s.w.ground(mid * (1.0f / n));
            }
        } else if (bn && held > 2.5f)
            watchAt = best, watchSince = now;
        else if (!bn && held > 9) { // all quiet: an army on its way, or one base after the other
            watchSince = now;
            for (int k = 0; k < PLAYERS * 2; k++) {
                const int p = watchTurn++ % PLAYERS;
                if (!s.pl[p].in || !s.pl[p].alive) continue;
                const Bot& b = m->bot[p];
                if (!b.squads.empty() && !b.squads[0].ids.empty() && m->s.get(b.squads[0].ids[0])) watchAt = m->s.get(b.squads[0].ids[0])->p;
                else if (b.out && dot(b.mood.mid, b.mood.mid) > 1) watchAt = s.w.ground(b.mood.mid);
                else {
                    const Ent* h = 0;
                    for (const Ent& e : s.e)
                        if (e.kind == B_HALL && e.owner == p && (!h || (watchTurn / PLAYERS & 1))) h = &e;
                    if (!h) continue;
                    watchAt = h->p;
                }
                break;
            }
        }
    }
    struct Act;
    void director(Seat& s, Act& a) { // flies there, or cuts to it when it is far
        const vec3 up = m->s.w.upAt(s.pos);
        if (!s.hasAt || len(watchAt - s.at) > 40) {
            jump(s, watchAt, true);
            return;
        }
        const vec3 d = World::flat(watchAt - s.at, up);
        const float l = len(d);
        a.lookX += .0006f;
        if (l < 2) return;
        const vec3 go = d * (tmin(.45f, (l - 2) * .035f) / l);
        a.goX = dot(go, cross(s.f, up)), a.goZ = dot(go, s.f);
    }

    // ================================================================ loading
    struct Job {
        std::thread t;
        std::atomic<int> state{ 0 }; // 1 at work, 2 ready
        std::atomic<int> part{ 0 };
        std::atomic<bool> stop{ false };
        Setup set;
        int pre = 0, theme = 0;
        Match* m = 0;
        std::vector<u32> sky;
    } job;
    struct Late { // the sharp sky comes a little later
        std::thread t;
        std::atomic<int> state{ 0 };
        std::atomic<bool> stop{ false };
        std::vector<u32> sky;
        int w = 4096;
    } late;
    bool want = false; // another match is to be loaded after the one in work
    Setup wantSet;
    int wantPre = 0;
    int skyThreads = 5;

    void init(Renderer* r, u32 seed) {
        R = r;
        seedAt = seed;
        mb.build();
        L.load();
        I.make(mb);
        R->setTex(R->icons, Icons::S * Icons::COLS, Icons::S * Icons::ROWS, Renderer::CF, I.pix.data(), 4);
        u.L = &L;
        lob.clear();
        preset(0);
        f.clear();
        f.world = 0, f.shape = 3, f.time = 0, f.turn = 0, f.sun = V(0, 1, 0), f.sunCol = V(1, 1, 1);
    }
    u32 roll() { return rnd32(seedAt) % 9000 + 1; }
    void preset(int k) { // 0 one against one, 1 two against two, 2 everybody for themselves, 3 bots only
        for (int i = 0; i < PLAYERS; i++) {
            if (lob.kind[i] == SL_HUMAN && net.mode == NET_HOST && i) continue;
            lob.kind[i] = k == 0 && i > 1 ? SL_CLOSED : i || k == 3 ? SL_BOT : SL_HUMAN;
            lob.team[i] = k == 1 ? i / 2 : i;
            if (k == 3 && i > 1) lob.kind[i] = SL_CLOSED;
        }
        snprintf(lob.name[0], 24, "%s", cfg.name);
        if (lob.skill[1] == 0 && k != 3) lob.skill[1] = 1;
    }
    void remember() { // the last match set up here comes back the next time
        cfg.theme = lob.theme, save = true;
        for (int i = 0; i < PLAYERS; i++) cfg.kind[i] = lob.kind[i], cfg.team[i] = lob.team[i], cfg.skill[i] = lob.skill[i];
    }
    void recall() {
        if (cfg.kind[0] < 0) return;
        lob.theme = cfg.theme;
        int people = 0;
        for (int i = 0; i < PLAYERS; i++) {
            lob.kind[i] = cfg.kind[i] < 0 ? SL_CLOSED : cfg.kind[i], lob.team[i] = cfg.team[i], lob.skill[i] = cfg.skill[i];
            if (lob.kind[i] == SL_OPEN) lob.kind[i] = SL_CLOSED;
            if (lob.kind[i] == SL_HUMAN && people++ > 1) lob.kind[i] = SL_BOT;
        }
        if (!people || lob.sides() < 2) preset(0); // only bots, or nobody to play against
    }
    void load(const Setup& s, int pre) {
        if (job.state == 1) {
            want = true, wantSet = s, wantPre = pre;
            job.stop = true;
            return;
        }
        if (job.state == 2) finishJob(false);
        stopLate();
        job.set = s, job.pre = pre, job.theme = s.theme;
        job.part = 0, job.stop = false;
        job.state = 1;
        job.t = std::thread([this] {
            job.m = new Match;
            job.m->init(job.set);
            job.part = 1;
            mb.props(THEMES[job.theme].props);
            if (THEMES[job.theme].shape == W_HALO) {
                std::vector<Vtx> h;
                haloHull(h, job.m->s.w);
                mb.add(M_HULL, h.data(), h.size(), 1);
            }
            job.part = 2;
            std::vector<float> rgb;
            UbxLight li;
            ubxBake(THEMES[job.theme].sky, 1024, 512, skyThreads, job.stop, rgb, li);
            if (rgb.size() != 1024 * 512 * 3) rgb.assign(1024 * 512 * 3, 0.0f);
            Renderer::packSky(rgb, job.sky);
            job.part = 3;
            for (int i = 0; i < job.pre && !job.stop; i++) job.m->run({});
            job.part = 4;
            job.state = 2;
        });
    }
    void stopLate() {
        late.stop = true;
        if (late.t.joinable()) late.t.join();
        late.state = 0, late.stop = false;
    }
    void finishJob(bool use) {
        if (job.t.joinable()) job.t.join();
        job.state = 0;
        if (!use) {
            delete job.m;
            job.m = 0;
            return;
        }
        delete m;
        m = job.m, job.m = 0;
        R->setModels(mb);
        R->setWorld(m->s.w);
        R->setSky(job.sky, 1024, 512);
        begin();
        late.state = 1;
        const int th = m->s.w.theme;
        late.t = std::thread([this, th] {
            std::vector<float> rgb;
            UbxLight li;
            if (ubxBake(THEMES[th].sky, late.w, late.w / 2, skyThreads, late.stop, rgb, li) && !late.stop) Renderer::packSky(rgb, late.sky), late.state = 2;
        });
    }
    void end() {
        job.stop = true;
        if (job.t.joinable()) job.t.join();
        stopLate();
        net.stop();
    }
    void title() { // a match between bots goes on behind the menu
        page = PG_TITLE, attract = true, paused = false, online = false, lab = false;
        net.stop();
        backdrop();
    }
    void backdrop() {
        Setup s;
        memset(&s, 0, sizeof s);
        s.theme = (int)(roll() % NTHEME), s.seed = roll();
        for (int i = 0; i < 2; i++) s.in[i] = s.bot[i] = true, s.team[i] = i, s.skill[i] = 2, s.place[i] = i * 2;
        load(s, 60 * 5 * TPS);
    }
    void play(const Lobby& l) {
        attract = false, paused = false;
        page = PG_LOAD;
        fade = 1;
        lob = l;
        if (!online && !lab) remember();
        Setup s = l.setup();
        for (int i = 0; lab && i < PLAYERS; i++) {
            const int t = l.team[i];
            s.tuned[i] = s.in[i], s.apm[i] = cfg.apm[t], s.wit[i] = cfg.wit[t], s.craft[i] = cfg.craft[t];
        }
        load(s, 0);
    }
    void begin() { // the match in m is new
        const World& w = m->s.w;
        acc = alpha = 0, overAt = -1, speed = 1, war = 0, typing = false;
        sc.fx.clear();
        sc.time = 0;
        // the map, and which cell lies under every corner
        mapCol.resize(Renderer::MAPW * Renderer::MAPH), mapCell.resize(mapCol.size());
        const Theme& T = THEMES[w.theme];
        const int MW = Renderer::MAPW, MH = Renderer::MAPH;
        std::vector<float> mh(mapCol.size());
        for (int j = 0; j < MH; j++)
            for (int i = 0; i < MW; i++) {
                vec3 p = mapPos((i + .5f) / MW, (j + .5f) / MH);
                mapCell[(size_t)j * MW + i] = w.cellAt(p), mh[(size_t)j * MW + i] = w.height(p);
            }
        for (int j = 0; j < MH; j++)
            for (int i = 0; i < MW; i++) {
                auto at = [&](int x, int y) { return mh[(size_t)tmin(MH - 1, tmax(0, y)) * MW + ((x + MW) % MW)]; };
                const float h = at(i, j), dx = at(i + 1, j) - at(i - 1, j), dy = at(i, j + 1) - at(i, j - 1);
                vec3 q = mix(mix(T.low, T.mid, smooth(-T.high, T.high * .2f, h)), T.top, smooth(T.high * .3f, T.high * 1.6f, h));
                q = mix(q, T.cliff, smooth(1.6f, 3.6f, sqrtf(dx * dx + dy * dy)));
                q = q * (1.35f * (1 + clampf((dx + dy) * .16f, -.45f, .45f))); // lit from the upper left, so hills stand out
                const float sea = smooth(w.water + .35f, w.water - .35f, h);
                q = mix(q, T.water * (T.lava > 0 ? .8f : 1.3f), sea);
                auto b = [](float x) { return (u32)(powf(clampf(x, 0, 1), 1 / 2.2f) * 255 + .5f); };
                mapCol[(size_t)j * MW + i] = b(q.x) | b(q.y) << 8 | b(q.z) << 16;
            }
        vcell.resize(w.nv);
        for (int i = 0; i < w.nv; i++) vcell[i] = w.cellAt(w.vpos[i]);
        // who sits where
        seats = 0;
        if (!attract)
            for (int i = 0; i < PLAYERS; i++)
                if (m->s.pl[i].in && !m->s.pl[i].bot && (online ? i == net.mySlot : seats < 2)) seat[seats] = Seat(), seat[seats].player = i, seat[seats].pad = seats == 1, seats++;
        if (!seats) seat[0] = Seat(), seats = 1;
        for (int k = 0; k < seats; k++) {
            Seat& s = seat[k];
            const Player& P = m->s.pl[s.player >= 0 ? s.player : m->s.pl[0].in ? 0 : 1];
            vec3 home = P.cam;
            for (Ent& e : m->s.e) // P.cam may have moved
                if (e.kind == B_HALL && e.owner == tmax(0, s.player)) {
                    home = e.p;
                    break;
                }
            s.f = P.camF;
            s.high = s.highWant = attract ? 13.0f : 18.0f;
            jump(s, home, true);
            s.fogNow.assign(w.nv * 2, 0);
            s.fog.assign(w.nv, 0);
            s.map.assign(mapCol.size(), 0xff000000u);
            if (attract) s.high = s.highWant = 24, s.pitch = -.42f;
            if (!k) watchAt = w.ground(home);
        }
        watchSince = now, watchLook = -99, watchTurn = 1, liveTick = -99, bangs.clear();
        memset(newsAt, 0, sizeof newsAt), memset(liveApm, 0, sizeof liveApm);
        fade = 1;
    }
    void toLocal() { // the others are gone, bots take their places
        for (int i = 0; i < PLAYERS; i++)
            if (m && m->s.pl[i].in && !m->s.pl[i].bot && i != seat[0].player) out.push_back(mkCmd(i, C_TOBOT));
        online = false;
    }
    void tell(const char* t) { snprintf(note, sizeof note, "%s", t), noteAt = now; }

    // ================================================================ the map laid flat. u goes right, v goes down
    vec3 mapPos(float a, float b) const {
        const World& w = m->s.w;
        if (w.shape == W_HALO) {
            float q = a * 2 * PI;
            return V(cosf(q) * w.R, clampf(.5f - b, -.495f, .495f) * w.W, sinf(q) * w.R);
        }
        float o = -a * 2 * PI;
        if (w.shape == W_PLANET) {
            float l = clampf(.5f - b, -.499f, .499f) * PI;
            return V(cosf(l) * cosf(o), sinf(l), cosf(l) * sinf(o)) * w.R;
        }
        float l = (.5f - b) * 2 * PI, q = w.R + w.r * cosf(l);
        return V(cosf(o) * q, w.r * sinf(l), sinf(o) * q);
    }
    void mapUv(vec3 p, float& a, float& b) const {
        const World& w = m->s.w;
        float o = atan2f(p.z, p.x) / (2 * PI), q = sqrtf(p.x * p.x + p.z * p.z);
        a = w.shape == W_HALO ? o : -o;
        a -= floorf(a);
        if (w.shape == W_HALO) b = .5f - p.y / w.W;
        else if (w.shape == W_PLANET) b = .5f - asinf(clampf(p.y / tmax(1e-3f, len(p)), -1, 1)) / PI;
        else b = .5f - atan2f(p.y, q - w.R) / (2 * PI), b -= floorf(b);
    }
    struct MapView {
        float x, y, w, h, cu, cv;
    };
    MapView mapView(const Seat& s, float x, float y, float w, float h) const { // you are always in the middle
        MapView v = { x, y, w, h, .5f, .5f };
        mapUv(s.pos, v.cu, v.cv);
        if (m->s.w.shape != W_TORUS) v.cv = .5f;
        return v;
    }
    void onMap(const MapView& v, vec3 p, float& x, float& y) const {
        float a, b;
        mapUv(p, a, b);
        a -= v.cu, b -= v.cv;
        a -= floorf(a + .5f);
        if (m->s.w.shape == W_TORUS) b -= floorf(b + .5f);
        x = v.x + (a + .5f) * v.w, y = v.y + (b + .5f) * v.h;
    }
    vec3 offMap(const MapView& v, float x, float y) const {
        float a = (x - v.x) / v.w - .5f + v.cu, b = (y - v.y) / v.h - .5f + v.cv;
        if (m->s.w.shape == W_TORUS) b -= floorf(b);
        return m->s.w.ground(mapPos(a, b));
    }

    // ================================================================ helpers
    int maskOf(const Seat& s) const { // 0 sees everything
        if (s.player < 0) return 0;
        int t = m->s.teamMask(s.player);
        for (int i = 0; i < PLAYERS; i++)
            if ((t >> i & 1) && m->s.pl[i].alive) return m->s.over ? 0 : t;
        return 0; // out of it: look on
    }
    bool shows(const Seat& s, const Ent& e) const {
        int k = maskOf(s);
        if (!k || (e.owner < PLAYERS && (k >> e.owner & 1)) || (m->s.vis[m->s.w.cellAt(e.p)] & k)) return true;
        return !isUnit(e.kind) && (e.seenBy & k);
    }
    bool mine(const Seat& s, const Ent& e) const { return s.player >= 0 && e.owner == s.player; }
    vec3 mid(const Ent& e) const {
        return m->s.middle(e) + (mix(e.was, e.p, alpha) - e.p);
    }
    static bool proj(const View& v, vec3 p, float& x, float& y) {
        vec3 d = p - v.cam;
        float z = dot(d, v.f);
        if (z < .2f) return false;
        x = v.x + (dot(d, v.r) / (z * v.tx) + 1) * .5f * v.w;
        y = v.y + (1 - dot(d, v.u) / (z * v.ty)) * .5f * v.h;
        return true;
    }
    static vec3 dirAt(const View& v, float x, float y) { return norm(v.f + v.r * (((x - v.x) / v.w * 2 - 1) * v.tx) - v.u * (((y - v.y) / v.h * 2 - 1) * v.ty)); }
    void cue(int id, float g = .5f, float rate = 1) { cues.push_back({ id, true, V(0, 0, 0), g, rate }); }
    void cueAt(int id, vec3 p, float g, float rate) { cues.push_back({ id, false, p, g, rate }); }
    void alert(Seat& s, int type, Rgba c, float every, const char* fmt, ...) {
        for (Alert& a : s.alerts)
            if (a.type == type && a.t > 6 - every) return;
        Alert a;
        va_list v;
        va_start(v, fmt);
        vsnprintf(a.text, sizeof a.text, fmt, v);
        va_end(v);
        a.t = 6, a.c = c, a.type = type;
        for (size_t i = 0; i < s.alerts.size(); i++)
            if (s.alerts[i].type == type && !strcmp(s.alerts[i].text, a.text)) { // the same again: one line, counted
                a.times = s.alerts[i].times + 1;
                s.alerts.erase(s.alerts.begin() + i);
                break;
            }
        s.alerts.push_back(a);
        if (s.alerts.size() > 5) s.alerts.erase(s.alerts.begin());
    }
    void jump(Seat& s, vec3 to, bool ownPitch = false) { // so that the crosshair rests on it
        const World& w = m->s.w;
        if (s.pitch == s.jumped) s.pitch = s.tilt; // not touched since the last jump: from the tilt chosen by hand, or every jump gets steeper
        if (s.pitch > -.35f || s.pitch < -1.2f || ownPitch) s.pitch = -.62f;
        s.tilt = s.pitch;
        to = w.ground(to);
        vec3 up = w.upAt(to);
        vec3 fw = World::flat(s.f, up);
        fw = dot(fw, fw) > .01f ? norm(fw) : w.east(to);
        s.vel = V(0, 0, 0), s.high = s.highWant;
        float d = s.highWant / tanf(-s.pitch);
        for (int i = 0; i < 10; i++, d *= .85f) { // closer, until no hill and no horizon lies in between
            const vec3 p = w.baseAt(to - fw * d), q = w.upAt(p);
            s.pos = p;
            s.lvl = tmax(w.height(p), w.water);
            const vec3 cam = p + q * (s.lvl + s.high), dir = norm(to - cam), fl = World::flat(dir, q);
            s.f = dot(fl, fl) > 1e-4f ? norm(fl) : norm(World::flat(fw, q));
            s.pitch = clampf(asinf(clampf(dot(dir, q), -1, 1)), -1.5f, 1.35f);
            vec3 hit;
            if (w.ray(cam, dir, 420, hit) && len(hit - to) < 1.5f) break;
        }
        s.jumped = s.pitch;
    }
    vec3 middleOf(const std::vector<u32>& ids) { // where most of them are, not somewhere inside the planet
        const Ent* best = 0;
        int bn = -1;
        for (u32 a : ids) {
            Ent* x = m->s.get(a);
            if (!x) continue;
            int k = 0;
            for (u32 b : ids) {
                Ent* y = m->s.get(b);
                if (y && len(y->p - x->p) < 14) k++;
            }
            if (k > bn) bn = k, best = x;
        }
        return best ? best->p : V(0, 0, 0);
    }
    Cmd& cmd(Seat& s, int type) {
        out.push_back(mkCmd(s.player, type));
        return out.back();
    }
    std::vector<u32> pickKind(const Seat& s, const std::vector<u32>& from, bool (*ok)(int)) {
        std::vector<u32> o;
        for (u32 id : from) {
            Ent* e = m->s.get(id);
            if (e && mine(s, *e) && ok(e->kind)) o.push_back(id);
        }
        return o;
    }
    std::vector<u32> all(const Seat& s, bool (*ok)(const Ent&)) {
        std::vector<u32> o;
        for (Ent& e : m->s.e)
            if (e.kind && mine(s, e) && ok(e)) o.push_back(e.id);
        return o;
    }
    void mark(Seat& s, vec3 p, vec3 c) { s.marks.push_back({ p, c, 0 }); }
    void choose(Seat& s, const std::vector<u32>& ids, bool add) {
        if (!add) s.sel.clear();
        for (u32 id : ids) {
            bool in = false;
            for (u32 q : s.sel) in |= q == id;
            if (!in && s.sel.size() < 390) s.sel.push_back(id);
        }
        // your own things and those of others never in one selection
        bool own = false;
        for (u32 id : s.sel) {
            Ent* e = m->s.get(id);
            own |= e && mine(s, *e);
        }
        if (own)
            for (size_t i = 0; i < s.sel.size();) {
                Ent* e = m->s.get(s.sel[i]);
                if (!e || !mine(s, *e)) s.sel.erase(s.sel.begin() + i);
                else i++;
            }
        std::stable_sort(s.sel.begin(), s.sel.end(), [&](u32 a, u32 b) {
            Ent *x = m->s.get(a), *y = m->s.get(b);
            return (x ? x->kind : 0) > (y ? y->kind : 0);
        });
        s.menu = false;
        s.mode = MD_NONE; // also a building that was about to be placed: whoever picks something has changed their mind
        cue(SN_SELECT, .28f, s.sel.size() > 1 ? .85f : 1);
    }

    // ================================================================ orders
    void order(Seat& s, int type, vec3 p, u32 t, bool more) {
        std::vector<u32> us = pickKind(s, s.sel, isUnit);
        if (us.empty()) return;
        Cmd& c = cmd(s, type);
        c.p = p, c.t = t, c.more = more, c.ids = us;
        bool red = type == C_AMOVE || type == C_ATTACK;
        if (type == C_AMOVE || type == C_ATTACK) s.moved = true;
        mark(s, p, red ? V(1.8f, .35f, .2f) : V(.5f, 1.7f, .6f));
        cue(red ? SN_ATTACK : SN_ORDER, .32f);
    }
    void smart(Seat& s, vec3 p, u32 on, bool ctrl, bool shift) {
        Sim& sm = m->s;
        Ent* t = sm.get(on);
        std::vector<u32> bs = pickKind(s, s.sel, isBuilding), us = pickKind(s, s.sel, isUnit);
        if (us.empty()) {
            if (bs.empty()) return;
            Cmd& c = cmd(s, C_RALLY);
            c.p = t ? t->p : p, c.t = t ? t->id : 0, c.ids = bs;
            mark(s, c.p, V(.4f, 1.0f, 1.9f));
            cue(SN_ORDER, .3f, .8f);
            return;
        }
        if (ctrl) return order(s, C_AMOVE, p, 0, shift);
        std::vector<u32> crew = pickKind(s, us, [](int k) { return k == U_HAULER; }), rest = pickKind(s, us, [](int k) { return k != U_HAULER; });
        if (t && on && on == s.pointed && isUnit(t->kind) && mine(s, *t) && crew.empty() && sm.get(s.foeOn)) t = sm.get(s.foeOn); // nobody means to walk into the enemy behind their own soldier
        if (t && t->owner < PLAYERS && sm.foe(s.player, t->owner)) return order(s, C_ATTACK, t->p, t->id, shift);
        if (t && !crew.empty()) {
            int type = 0;
            if (t->kind == R_ORE || (t->kind == B_REFINERY && mine(s, *t) && sm.done(*t) && t->hp >= DEF[t->kind].hp - 1)) type = C_GATHER;
            else if (t->owner < PLAYERS && (!sm.done(*t) || (t->hp < DEF[t->kind].hp - 1 && (DEF[t->kind].cls & (A_MECH | A_STRUCT))))) type = C_REPAIR;
            if (type) {
                Cmd& c = cmd(s, type);
                c.t = t->id, c.p = t->p, c.more = shift, c.ids = crew;
                mark(s, t->p, V(1.8f, 1.3f, .4f));
                cue(SN_ORDER, .32f, 1.12f);
                if (rest.empty()) return;
                Cmd& d = cmd(s, C_MOVE);
                d.p = p, d.more = shift, d.ids = rest;
                return;
            }
        }
        order(s, C_MOVE, p, 0, shift); // the ground, also behind one of our own: a soldier in front must not catch it
    }
    void power(Seat& s, int k) {
        if (s.player < 0 || !m->s.pl[s.player].alive) return;
        Player& P = m->s.pl[s.player];
        if (P.charge < POW[k].cost) {
            alert(s, 40 + k, BAD, 1, "%s needs %d charge", POW[k].name, (int)POW[k].cost);
            cue(SN_NO);
            return;
        }
        Ent* t = m->s.get(s.pointed);
        if (k == P_OVERCLOCK && (!t || !mine(s, *t) || !isBuilding(t->kind))) { // nothing under the crosshair: what is selected
            t = 0;
            for (u32 id : s.sel) {
                Ent* e = m->s.get(id);
                if (e && isBuilding(e->kind) && mine(s, *e) && m->s.done(*e)) t = e;
            }
            if (!t) {
                alert(s, 44, BAD, 1, "Look at one of your buildings");
                cue(SN_NO);
                return;
            }
        }
        if (!s.hasAt && k != P_OVERCLOCK) return;
        Cmd& c = cmd(s, C_POWER);
        c.k = (u8)k, c.p = k == P_OVERCLOCK ? t->p : s.at, c.t = t ? t->id : 0;
    }
    void place(Seat& s, bool shift) {
        Sim& sm = m->s;
        if (!s.hasAt) return;
        vec3 p = sm.snap(s.what, s.at);
        int why = sm.canPlace(s.what, p, s.player);
        if (why) {
            static const char* WHY[6] = { "", "The ground is too rough", "Something is in the way", "A refinery goes on a vent", "Too close to the ore", "Nobody has been there yet" };
            alert(s, 20, BAD, .5f, "%s", WHY[why]);
            cue(SN_NO);
            return;
        }
        std::vector<u32> crew = pickKind(s, s.sel, [](int k) { return k == U_HAULER; });
        // ground that somebody is already on the way to, or that was clicked a moment ago
        auto close_ = [&](int k, vec3 q) { return len(q - p) < (DEF[k].radius + DEF[s.what].radius) * .92f; };
        bool twice = false;
        for (const Cmd& c : out) twice |= c.type == C_BUILD && c.player == s.player && close_(c.k, c.p);
        for (Ent& e : sm.e) {
            if (e.kind != U_HAULER || !mine(s, e) || (!shift && std::find(crew.begin(), crew.end(), e.id) != crew.end())) continue;
            for (int i = 0; i < e.nq; i++) twice |= e.q[i].type == O_BUILD && close_(e.q[i].k, e.q[i].p);
        }
        if (twice) {
            alert(s, 20, BAD, .5f, "Something is to be built there already");
            cue(SN_NO);
            return;
        }
        bool chosen = !crew.empty();
        if (!chosen) { // whoever is near does it
            std::vector<std::pair<float, u32>> l;
            for (Ent& e : sm.e)
                if (e.kind == U_HAULER && mine(s, e)) l.push_back({ len(e.p - p), e.id });
            std::sort(l.begin(), l.end());
            for (size_t i = 0; i < l.size() && i < 24; i++) crew.push_back(l[i].second);
        }
        if (crew.empty()) {
            alert(s, 21, BAD, 1, "There is no hauler left to build it");
            cue(SN_NO);
            return;
        }
        Cmd& c = cmd(s, C_BUILD);
        c.k = (u8)s.what, c.p = p, c.more = shift && chosen, c.ids = crew;
        if (sm.pl[s.player].ore >= DEF[s.what].ore) cue(SN_PLACE, .45f), mark(s, p, V(.4f, 1.0f, 1.9f));
        if (!shift) s.mode = MD_NONE;
    }

    // ================================================================ the twelve slots
    void fillCard(Seat& s) {
        for (Slot& c : s.card) c = Slot();
        if (s.player < 0) return;
        Sim& sm = m->s;
        Player& P = sm.pl[s.player];
        auto set = [&](int i, int act, int arg, int icon, bool sym, bool ok, const char* name) {
            Slot& c = s.card[i];
            c.act = act, c.arg = arg, c.icon = icon, c.sym = sym, c.ok = ok, c.name = name;
        };
        if (s.menu) {
            for (int k = 0; k < 8; k++) set(k, A_BUILD, B_HALL + k, B_HALL + k, false, sm.has(s.player, DEF[B_HALL + k].needs), DEF[B_HALL + k].name);
            set(11, A_MENU, 0, IC_CANCEL, true, true, "Back");
            return;
        }
        int n[K_COUNT] = {}, busy = 0, raw = 0, units = 0;
        bool dep = false;
        for (u32 id : s.sel) {
            Ent* e = sm.get(id);
            if (!e || !mine(s, *e)) continue;
            if (isUnit(e->kind)) units++, n[e->kind]++;
            else if (sm.done(*e)) n[e->kind]++, busy += e->nqueue;
            else raw++;
            dep |= e->wantDeploy;
        }
        if (units) {
            set(0, A_AMOVE, 0, IC_ATTACK, true, true, "Attack");
            set(1, A_STOP, 0, IC_STOP, true, true, "Stop");
            set(2, A_HOLD, 0, IC_HOLD, true, true, "Hold");
            set(3, A_PATROL, 0, IC_PATROL, true, true, "Patrol");
            if (n[U_LONGBOW]) set(4, A_DEPLOY, 0, IC_DEPLOY, true, true, dep ? "Pack up" : "Deploy"), s.card[4].lit = dep;
        } else if (n[B_BARRACKS] + n[B_FACTORY] + n[B_AIRFIELD] + n[B_HALL]) { // every unit has its key, whatever else is selected
            static const int AT[9] = { U_RIFLE, U_LANCER, U_MENDER, U_WHIPPET, U_ANVIL, U_LONGBOW, U_STILT, U_SHRIKE, U_PELICAN };
            for (int i = 0; i < 9; i++)
                if (n[DEF[AT[i]].from]) set(i, A_TRAIN, AT[i], AT[i], false, sm.has(s.player, DEF[AT[i]].needs), DEF[AT[i]].name);
            if (n[B_HALL]) set(9, A_TRAIN, U_HAULER, U_HAULER, false, true, DEF[U_HAULER].name);
        } else if (n[B_LAB]) {
            static const int IC[UP_COUNT] = { IC_WEAPONS, IC_PLATING, IC_SEED, IC_MOTORS };
            for (int i = 0; i < UP_COUNT; i++)
                if (P.up[i] < UPS[i].max) set(i, A_TRAIN, Q_UP + i, IC[i], true, !sm.researching(s.player, i), UPS[i].name);
        }
        if (busy) set(10, A_CANCEL, 0, IC_CANCEL, true, true, "Cancel");
        else if (raw) set(10, A_SCRAP, 0, IC_CANCEL, true, true, "Scrap");
        set(11, A_MENU, 0, IC_BUILD, true, true, "Build");
    }
    void press(Seat& s, int i, bool shift, bool atOnce) { // atOnce: by key, so it goes where the crosshair is
        if (i < 0 || i > 11 || s.player < 0) return;
        const Slot c = s.card[i];
        if (c.act == A_NONE) return;
        Sim& sm = m->s;
        if (!c.ok) {
            int need = c.act == A_BUILD || (c.act == A_TRAIN && c.arg < Q_UP) ? DEF[c.arg].needs : 0;
            if (need) alert(s, 22, BAD, .5f, "%s needs a %s first", c.name, DEF[need].name);
            else alert(s, 22, BAD, .5f, "That is being worked on");
            cue(SN_NO);
            return;
        }
        std::vector<u32> bs = pickKind(s, s.sel, isBuilding), us = pickKind(s, s.sel, isUnit);
        if (c.act >= A_AMOVE && c.act <= A_DEPLOY) s.mode = MD_NONE;
        switch (c.act) {
        case A_MENU:
            s.menu = !s.menu;
            s.mode = MD_NONE;
            cue(SN_CLICK, .4f);
            break;
        case A_BUILD:
            s.mode = MD_PLACE, s.what = c.arg, s.menu = false;
            cue(SN_CLICK, .4f, 1.2f);
            break;
        case A_AMOVE:
        case A_PATROL:
            if (atOnce) {
                if (s.hasAt) order(s, c.act == A_AMOVE ? C_AMOVE : C_PATROL, s.at, 0, shift);
            } else
                s.mode = MD_TARGET, s.what = c.act == A_AMOVE ? C_AMOVE : C_PATROL, cue(SN_CLICK, .4f);
            break;
        case A_STOP:
        case A_HOLD:
        case A_DEPLOY: {
            Cmd& q = cmd(s, c.act == A_STOP ? C_STOP : c.act == A_HOLD ? C_HOLD : C_DEPLOY);
            q.ids = us, q.more = c.act == A_HOLD && shift;
            cue(SN_ORDER, .32f, .7f);
            break;
        }
        case A_TRAIN: {
            int from = c.arg >= Q_UP ? (int)B_LAB : DEF[c.arg].from;
            std::vector<u32> at;
            for (u32 id : bs) {
                Ent* e = sm.get(id);
                if (e && e->kind == from && sm.done(*e)) at.push_back(id);
            }
            for (int k = 0; k < (shift && c.arg < Q_UP ? 5 : 1); k++) {
                Cmd& q = cmd(s, C_TRAIN);
                q.k = (u8)c.arg, q.ids = at;
            }
            cue(SN_CLICK, .45f, 1.4f);
            break;
        }
        case A_CANCEL: { // the one with the longest queue gives up its last
            Ent* b = 0;
            for (u32 id : bs) {
                Ent* e = sm.get(id);
                if (e && e->nqueue && (!b || e->nqueue > b->nqueue)) b = e;
            }
            if (b) {
                Cmd& q = cmd(s, C_UNQUEUE);
                q.k = 255, q.ids.push_back(b->id);
                cue(SN_CLICK, .4f, .6f);
            }
            break;
        }
        case A_SCRAP: cmd(s, C_SCRAP).ids = bs; break;
        }
    }

    // ================================================================ one person, one frame
    struct Act { // what they want, from whichever device
        float lookX = 0, lookY = 0, goX = 0, goZ = 0, wheel = 0;
        bool selHit = false, selDown = false, smart = false, ctrl = false, shift = false, alt = false, amove = false, cancel = false, same = false;
        bool kinds = false, half = false, stroke = false; // stroke: one key or click, not the whole frame
        int slot = -1, group = -1, power = -1, jumpTo = -1; // jumpTo: 0 idle, 1 army, 2 production, 3 halls, 4 alert
        bool cursor = false, map = false;
    };
    void aimAct(Seat& s, Act& a, float mx, float my, float cx, float cy, bool mid_) {
        const float q = .00002f * cfg.sens * (cfg.fov / 60.0f);
        if (!s.cursor || mid_) a.lookX = mx * q, a.lookY = -my * q * (cfg.invert ? -1 : 1);
        s.cx = s.cursor ? cx : s.x + s.w * .5f, s.cy = s.cursor ? cy : s.y + s.h * .5f;
    }
    Act fromStroke(Seat& s, const Keys::Ev& e, float mx, float my) { // mx, my: how far the mouse went since the stroke before
        Act a;
        a.stroke = true;
        a.ctrl = e.ctrl, a.shift = e.shift, a.alt = e.alt, a.selDown = e.left;
        aimAct(s, a, mx, my, e.cx, e.cy, e.mid);
        if (e.btn) {
            a.selHit = e.btn == 1 && e.k == 0, a.smart = e.btn == 1 && e.k == 1;
            return a;
        }
        a.cursor = e.k == VK_TAB, a.map = e.k == 'M', a.kinds = e.k == 'Y', a.half = e.k == 'N';
        for (int i = 0; i < 12; i++) {
            if (e.k != CARDKEY[i]) continue;
            if (!e.alt) a.slot = i;
            else if (i < 4) a.power = i;
        }
        if (e.k >= '0' && e.k <= '9') a.group = e.k - '0';
        if (e.k >= VK_F1 && e.k <= VK_F4) a.jumpTo = e.k - VK_F1;
        if (e.k == VK_SPACE) a.jumpTo = 4;
        return a;
    }
    void hands(Seat& s, View& v, const Keys& k, float dt) { // stroke after stroke, each with the view it was made in, then the rest of the frame
        float mx = 0, my = 0;
        for (int i = 0; i < k.nev; i++) {
            const Keys::Ev& e = k.ev[i];
            act(s, v, fromStroke(s, e, e.mx - mx, e.my - my), 0);
            mx = e.mx, my = e.my;
        }
        act(s, v, fromKeys(s, k, k.mx - mx, k.my - my, dt), dt);
    }
    Act fromKeys(Seat& s, const Keys& k, float mx, float my, float dt) { // what is held down
        Act a;
        a.shift = k.down[VK_SHIFT], a.ctrl = k.down[VK_CONTROL], a.alt = k.down[VK_MENU];
        aimAct(s, a, mx, my, k.cx, k.cy, k.mb[2]);
        if (s.cursor && !k.mb[2] && cfg.edge && !s.over) { // pointer at the edge
            const float e = 5, r = 1.5f * dt;
            if (k.cx < s.x + e) a.lookX -= r;
            if (k.cx > s.x + s.w - e - 1) a.lookX += r;
            if (k.cy < s.y + e) a.lookY += r * .7f;
            if (k.cy > s.y + s.h - e - 1) a.lookY -= r * .7f;
        }
        a.wheel = k.wheel / 120.0f;
        a.selDown = k.mb[0];
        a.goX = (float)(k.down['D'] || k.down[VK_RIGHT]) - (k.down['A'] || k.down[VK_LEFT]), a.goZ = (float)(k.down['W'] || k.down[VK_UP]) - (k.down['S'] || k.down[VK_DOWN]);
        if (s.player < 0 && lab) {
            if (a.goX != 0 || a.goZ != 0) follow = false; // whoever flies by hand wants to look for themselves
            if (follow) director(s, a);
        }
        return a;
    }
    Act fromPad(Seat& s, const Pad& p, float dt) {
        Act a;
        s.cx = s.x + s.w * .5f, s.cy = s.y + s.h * .5f, s.cursor = false;
        const Ent* on = m->s.get(s.pointed); // slower over somebody small; buildings fill half the view and must not hold it back
        const float q = 2.3f * cfg.padSens * .01f * dt * (on && isUnit(on->kind) ? .6f : 1);
        a.lookX = p.rx * fabsf(p.rx) * q * 1.2f, a.lookY = p.ry * fabsf(p.ry) * q * (cfg.invert ? -1 : 1);
        a.goX = p.lx, a.goZ = p.ly;
        a.wheel = (p.lt - p.rt) * dt * 7;
        const bool card = s.menu || (p.down & PB_LB);
        const u32 h = p.hit;
        a.alt = (p.down & PB_LB) != 0;
        if (h & PB_RB) a.slot = 11;
        if (card) { // the cross walks over the card
            int x = s.padSlot & 3, y = s.padSlot >> 2;
            if (h & PB_LEFT) x = (x + 3) & 3;
            if (h & PB_RIGHT) x = (x + 1) & 3;
            if (h & PB_UP) y = (y + 2) % 3;
            if (h & PB_DOWN) y = (y + 1) % 3;
            s.padSlot = y * 4 + x;
            if (h & PB_A) a.slot = s.padSlot;
            if (!s.menu) {
                if (h & PB_X) a.power = P_OVERCLOCK;
                if (h & PB_Y) a.power = P_MEND;
                if (h & PB_B) a.power = P_SCAN;
                if (h & PB_R3) a.power = P_BARRAGE;
            } else
                a.cancel = (h & PB_B) != 0;
            return a;
        }
        a.selHit = (h & PB_A) != 0, a.selDown = (p.down & PB_A) != 0;
        a.smart = (h & PB_X) != 0, a.amove = (h & PB_Y) != 0, a.cancel = (h & PB_B) != 0, a.same = (h & PB_R3) != 0;
        if (h & PB_DOWN) a.jumpTo = 0;
        if (h & PB_UP) a.jumpTo = 1;
        if (h & PB_RIGHT) a.jumpTo = 2;
        if (h & PB_LEFT) a.jumpTo = 3;
        if (h & PB_L3) a.jumpTo = 4;
        return a;
    }
    void camera(Seat& s, View& v, const Act& a, float dt) {
        const World& w = m->s.w;
        vec3 up = w.upAt(s.pos);
        s.f = norm(World::flat(rotAxis(s.f, up, -a.lookX), up));
        s.pitch = clampf(s.pitch + a.lookY, -1.5f, 1.35f);
        s.highWant = clampf(s.highWant * powf(.86f, a.wheel), 2.5f, w.shape == W_HALO ? 60.0f : 45.0f);
        vec3 r = cross(s.f, up), go = s.f * a.goZ + r * a.goX;
        float l = len(go);
        if (l > 1) go = go * (1 / l);
        go = go * (18 + s.high * 1.7f);
        // full speed at once and still at once: no slide, no settling
        if (dt > 0) s.vel = go;
        const vec3 step = go * dt;
        auto move = [&](vec3 by) {
            s.pos = w.baseAt(s.pos + by);
            const vec3 q = w.upAt(s.pos);
            s.f = norm(World::flat(s.f, q));
            s.vel = World::flat(s.vel, q);
        };
        auto stand = [&] {
            const vec3 q = w.upAt(s.pos);
            v.cam = s.pos + q * tmax(s.lvl + s.high, tmax(w.height(s.pos), w.water) + 1.6f);
            v.f = norm(s.f * cosf(s.pitch) + q * sinf(s.pitch));
            v.r = norm(cross(s.f, q));
            v.u = cross(v.r, v.f);
        };
        if (dt > 0) move(step);
        // hills are followed only while flying: once the hand rests, so does the crosshair
        s.lvl = damp(s.lvl, tmax(w.height(s.pos), w.water), 7 * tmin(1.0f, len(s.vel) / 10), dt);
        stand();
        const float was = s.high;
        s.high = damp(s.high, s.highWant, 24, dt);
        if (fabsf(s.high - s.highWant) < .004f) s.high = s.highWant;
        if (s.high != was) { // the wheel: what the crosshair is on stays under it
            vec3 at, now_;
            const vec3 d = v.f;
            const bool hold = !s.cursor && w.ray(v.cam, d, 160, at);
            s.lvl = damp(s.lvl, tmax(w.height(s.pos), w.water), 5, dt);
            stand();
            for (int i = 0; i < 4 && hold; i++) {
                if (!w.ray(v.cam, v.f, 220, now_)) break; // slipped over the horizon
                const vec3 off = World::flat(at - now_, w.upAt(s.pos));
                if (dot(off, off) < 1e-4f) break;
                move(off * tmin(.8f, 4 / len(off))), stand();
            }
            if (hold) s.pitch = clampf(asinf(clampf(dot(norm(at - v.cam), w.upAt(s.pos)), -1, 1)), -1.5f, 1.35f), stand(); // the rest by tilting: on a small world there is no other way
        }
        const bool split = seats > 1;
        v.ty = tanf((split ? tmin(cfg.fov + 12, 84) : cfg.fov) * PI / 360), v.tx = v.ty * s.w / s.h;
        v.zn = .3f, v.zf = 900;
        v.x = s.x, v.y = s.y, v.w = s.w, v.h = s.h;
    }
    void point(Seat& s, const View& v) { // what is under the crosshair or the pointer
        Sim& sm = m->s;
        s.ray = dirAt(v, s.cx, s.cy);
        const u32 before = s.pointed;
        s.pointed = s.foeOn = 0;
        s.hasAt = false;
        if (s.over) return;
        const bool land = sm.w.ray(v.cam, s.ray, 420, s.at);
        s.hasAt = land;
        const vec3 down = -sm.w.upAt(v.cam);
        for (int i = 1; i <= 10 && !s.hasAt; i++) s.hasAt = sm.w.ray(v.cam, norm(s.ray + down * (i * .022f)), 420, s.at); // just over the horizon: the horizon is meant
        const float far_ = land ? dot(s.at - v.cam, s.ray) : 420, slack = 16 * S * 2 * v.ty / v.h;
        float best = 1, bestFoe = 1;
        for (Ent& e : sm.e) {
            if (!e.kind || !shows(s, e)) continue;
            const bool b = isBuilding(e.kind);
            const float rad = DEF[e.kind].radius;
            vec3 c = b ? e.p + sm.w.upAt(e.p) * (TALL_OF[e.kind] * .35f) : mid(e), d = c - v.cam;
            float t = dot(d, s.ray);
            if (t < .5f || t > far_ + rad + 2.5f) continue;
            float q = len(d - s.ray * t) / (rad * (b ? .92f : 1.1f) + (b ? 0 : slack * t));
            if (q > 1) continue;
            q = q * .5f + (isUnit(e.kind) ? 0 : .5f);
            if (s.mode == MD_PLACE) continue;
            if (e.id == before) q *= .85f; // two side by side: no flicker from one to the other
            if (q < bestFoe && s.player >= 0 && e.owner < PLAYERS && sm.foe(s.player, e.owner)) bestFoe = q, s.foeOn = e.id;
            if (q < best) best = q, s.pointed = e.id;
        }
        if (Ent* t = sm.get(s.pointed)) // a vent with a refinery on it is the refinery
            if (t->kind == R_VENT && t->link)
                if (Ent* r = sm.get(t->link))
                    if (shows(s, *r)) s.pointed = r->id;
    }
    void click(Seat& s, const View& v, const Act& a, u32 on) {
        Sim& sm = m->s;
        Ent* t = sm.get(on);
        const bool twice = t && s.clickOn == t->id && now - s.clickAt < .38f;
        const bool again = !t && !s.clickOn && now - s.clickAt < .38f;
        s.clickAt = now, s.clickOn = t ? t->id : 0;
        if (!t) { // the ground: keep what you have, unless it is clicked twice
            if (again) s.sel.clear();
            return;
        }
        if (mine(s, *t) && t->kind == B_FARM && sm.done(*t) && t->grow >= 1 && !twice) {
            cmd(s, C_HARVEST).ids.push_back(t->id);
            s.cuts++;
            s.clickOn = 0;
            return;
        }
        if (mine(s, *t) && (twice || a.ctrl || a.same)) {
            std::vector<u32> l;
            for (Ent& e : sm.e) {
                float x, y;
                if (e.kind == t->kind && mine(s, e) && proj(v, mid(e), x, y) && x > s.x && x < s.x + s.w && y > s.y && y < s.y + s.h && len(e.p - v.cam) < 200) l.push_back(e.id);
            }
            choose(s, l, a.shift);
            return;
        }
        if (a.shift && mine(s, *t)) { // in or out
            for (size_t i = 0; i < s.sel.size(); i++)
                if (s.sel[i] == t->id) {
                    s.sel.erase(s.sel.begin() + i);
                    return;
                }
        }
        choose(s, { t->id }, a.shift && mine(s, *t));
    }
    bool boxRect(const Seat& s, const View& v, float* r) const {
        float x, y;
        if (!(s.dragLand && proj(v, s.dragP, x, y)) && !proj(v, v.cam + s.dragDir * 50.0f, x, y)) return false; // it stays on the ground where it began, also when flying
        r[0] = tmin(x, s.cx), r[1] = tmin(y, s.cy), r[2] = tmax(x, s.cx), r[3] = tmax(y, s.cy);
        return true;
    }
    bool box(Seat& s, const View& v, bool add) { // was there anybody in it
        float r[4];
        if (!boxRect(s, v, r)) return false;
        std::vector<u32> army, crew, houses, ripe;
        for (Ent& e : m->s.e) {
            if (!e.kind || !mine(s, e)) continue;
            float x, y;
            if (!proj(v, mid(e), x, y) || x < r[0] || x > r[2] || y < r[1] || y > r[3] || Scene::vis(v, m->s.w, mid(e), 1) < 0 || len(e.p - v.cam) > 200) continue;
            if (e.kind == U_HAULER) crew.push_back(e.id);
            else if (isUnit(e.kind)) army.push_back(e.id);
            else if (e.kind == B_FARM && e.grow >= 1) ripe.push_back(e.id);
            else houses.push_back(e.id);
        }
        if (!ripe.empty() && army.empty()) cmd(s, C_HARVEST).ids = ripe, s.cuts += (int)ripe.size();
        if (!army.empty()) choose(s, army, add);
        else if (!crew.empty()) choose(s, crew, add);
        else if (!houses.empty() && ripe.empty()) choose(s, houses, add);
        return !army.empty() || !crew.empty() || !houses.empty() || !ripe.empty();
    }
    void letGo(Seat& s, const View& v, Act a) { // the left button came up, or the next key was quicker than the finger on it
        s.drag = false;
        a.shift |= s.dragShift, a.ctrl |= s.dragCtrl;
        bool sweep = s.dragBox;
        if (s.dragOn && now - s.dragAt < .2f && tmin(fabsf(s.dragX), fabsf(s.dragY)) < 40 * S) sweep = false; // a quick click by a hand that had not stopped yet
        if (sweep && (box(s, v, a.shift) || !s.dragOn)) return;
        click(s, v, a, s.dragOn);
    }
    void kinds(Seat& s) { // of what is selected only one kind, then the next, then everybody again
        if (s.sel.empty()) return;
        if (s.whole.empty() || s.part != s.sel) s.whole = s.sel, s.part.clear();
        prune(s.whole, s);
        std::vector<int> l;
        for (u32 id : s.whole) {
            const int k = m->s.get(id)->kind;
            if (std::find(l.begin(), l.end(), k) == l.end()) l.push_back(k);
        }
        if (l.size() < 2) return;
        size_t at = 0;
        if (!s.part.empty() && s.part.size() < s.whole.size()) at = std::find(l.begin(), l.end(), (int)m->s.get(s.part[0])->kind) - l.begin() + 1;
        std::vector<u32> o;
        for (u32 id : s.whole)
            if (at >= l.size() || m->s.get(id)->kind == l[at]) o.push_back(id);
        choose(s, o, false);
        s.part = s.sel;
    }
    void half(Seat& s, bool other) { // the half nearest to where you look; with Shift those that were left out
        if (other) {
            prune(s.rest, s);
            if (s.rest.empty()) return;
            const std::vector<u32> o = s.rest;
            s.rest = s.sel;
            choose(s, o, false);
            return;
        }
        std::vector<u32> us = pickKind(s, s.sel, isUnit);
        if (us.size() < 2 || !s.hasAt) return;
        std::stable_sort(us.begin(), us.end(), [&](u32 a, u32 b) { return len(m->s.get(a)->p - s.at) < len(m->s.get(b)->p - s.at); });
        const size_t n = (us.size() + 1) / 2;
        s.rest.assign(us.begin() + n, us.end());
        us.resize(n);
        choose(s, us, false);
    }
    void go(Seat& s, int where, bool near_ = false) { // F1 to F4 and space. near_: only those in the picture
        const bool twice = where < 8 && now - s.keyAt[where] < .4f;
        s.keyAt[where] = now;
        auto idle = [](const Ent& e) { return e.kind == U_HAULER && !e.nq; };
        auto army = [](const Ent& e) { return isUnit(e.kind) && e.kind != U_HAULER; };
        auto prod = [](const Ent& e) { return (e.kind == B_BARRACKS || e.kind == B_FACTORY || e.kind == B_AIRFIELD) && e.build >= 1; };
        auto hall = [](const Ent& e) { return e.kind == B_HALL && e.build >= 1; };
        std::vector<u32> l;
        if (where == 0) {
            l = all(s, idle);
            if (l.empty()) {
                alert(s, 23, DIM, 1, "Every hauler is busy");
                return;
            }
            u32 id = l[s.idleAt++ % l.size()];
            choose(s, { id }, false);
            jump(s, m->s.get(id)->p);
        } else if (where == 4) {
            if (s.anyAlert) jump(s, s.lastAlert);
        } else if (where == 5) { // a ripe farm
            for (Ent& e : m->s.e)
                if (e.kind == B_FARM && mine(s, e) && e.grow >= 1) return jump(s, e.p);
        } else {
            l = where == 1 ? all(s, army) : where == 2 ? all(s, prod) : all(s, hall);
            if (l.empty()) {
                alert(s, 23 + where, DIM, 1, where == 1 ? "There is no army yet" : where == 2 ? "Nothing makes troops yet: build a Barracks" : "There is no Hall");
                return;
            }
            if (near_) {
                const View& v = f.view[&s - seat];
                l.erase(std::remove_if(l.begin(), l.end(), [&](u32 id) {
                    float x, y;
                    const vec3 p = mid(*m->s.get(id));
                    return !proj(v, p, x, y) || x < s.x || x > s.x + s.w || y < s.y || y > s.y + s.h || len(p - v.cam) > 200;
                }), l.end());
                if (l.empty()) return;
            }
            choose(s, l, false);
            if (twice && !near_) jump(s, where == 1 ? middleOf(l) : m->s.get(l[s.hallAt++ % l.size()])->p);
        }
    }
    void group(Seat& s, int g, const Act& a) {
        std::vector<u32>& G = s.group[g];
        if (a.ctrl || a.shift) {
            if (a.ctrl) G.clear();
            for (u32 id : s.sel) {
                Ent* e = m->s.get(id);
                bool in = !e || !mine(s, *e);
                for (u32 q : G) in |= q == id;
                if (!in) G.push_back(id);
            }
            cue(SN_GROUP, .4f);
            return;
        }
        if (G.empty()) return;
        const bool twice = s.lastGroup == g && now - s.groupAt < .4f;
        s.lastGroup = g, s.groupAt = now;
        choose(s, G, false);
        if (twice) jump(s, middleOf(G));
    }
    void prune(std::vector<u32>& l, const Seat& s) {
        for (size_t i = 0; i < l.size();) {
            Ent* e = m->s.get(l[i]);
            if (!e || !shows(s, *e)) l.erase(l.begin() + i);
            else i++;
        }
    }
    struct Rect {
        float x, y, w, h;
        bool in(float a, float b) const { return a >= x && b >= y && a < x + w && b < y + h; }
    };
    // where the HUD is, in pixels
    float vw(const Seat& s) const { return s.w / S; }
    Rect mapRect(const Seat& s) const {
        const float w = (vw(s) > 1500 ? 400.0f : 310.0f) * S;
        if (s.bigMap) {
            const float q = tmin(s.w * .8f, s.h * 1.3f);
            return { s.x + (s.w - q) * .5f, s.y + (s.h - q * .5f) * .45f, q, q * .5f };
        }
        return { s.x + 20 * S, s.y + s.h - 20 * S - w * .5f, w, w * .5f };
    }
    Rect cardRect(const Seat& s) const { return { s.x + s.w - (14 + 366) * S, s.y + s.h - (14 + 238) * S, 366 * S, 238 * S }; }
    Rect selRect(const Seat& s) const {
        const float a = s.x + (vw(s) > 1500 ? 400.0f : 310.0f) * S + 42 * S, b = cardRect(s).x - 12 * S, w = tmin(b - a, 760 * S);
        return { a + (b - a - w) * .5f, s.y + s.h - 164 * S, w, 150 * S };
    }

    void act(Seat& s, View& v, const Act& a, float dt) {
        s.shift = a.shift, s.alt = a.alt;
        prune(s.sel, s);
        for (auto& g : s.group) prune(g, s);
        if (a.cursor && !s.pad) s.cursor = !s.cursor, s.drag = false;
        if (a.map && !s.pad) s.bigMap = !s.bigMap, s.cursor = s.bigMap;
        // over the map or a panel?
        const Rect M = mapRect(s); // u.was: the button the pointer was on in the last frame
        const bool ptr = s.cursor, onMap_ = ptr && M.in(s.cx, s.cy);
        s.over = ptr && (onMap_ || (s.player >= 0 && cardRect(s).in(s.cx, s.cy)) || (!s.sel.empty() && selRect(s).in(s.cx, s.cy)) || u.was > 0);
        camera(s, v, a, dt);
        point(s, v);
        fillCard(s);
        const bool alive = s.player >= 0 && m->s.pl[s.player].alive && !m->s.over;
        if (a.cancel) {
            if (s.mode) s.mode = MD_NONE;
            else if (s.menu) s.menu = false;
            else s.sel.clear();
        }
        if (onMap_) {
            const MapView mv = mapView(s, M.x, M.y, M.w, M.h);
            vec3 p = offMap(mv, s.cx, s.cy);
            if (s.mode == MD_TARGET && a.selHit) {
                order(s, s.what, p, 0, a.shift), s.mode = MD_NONE;
            } else if (a.selHit) {
                jump(s, p), follow = false;
                if (s.bigMap) s.bigMap = s.cursor = false;
            }
            if (a.smart && alive) smart(s, p, 0, a.ctrl, a.shift);
        }
        if (s.drag && a.stroke && (a.slot >= 0 || a.group >= 0 || a.power >= 0 || a.jumpTo >= 0 || a.kinds || a.half || a.smart)) letGo(s, v, a), fillCard(s);
        // pressing twice only counts with nothing in between
        const bool else_ = a.slot >= 0 || a.power >= 0 || a.selHit || a.smart;
        if (else_ || a.jumpTo >= 0) s.lastGroup = -1;
        for (int i = 0; i < 8; i++)
            if (else_ || a.group >= 0 || (a.jumpTo >= 0 && a.jumpTo != i)) s.keyAt[i] = -9;
        if (a.jumpTo >= 0 && (s.player >= 0 || a.jumpTo == 4)) go(s, a.jumpTo, a.ctrl && !s.pad);
        if (a.group >= 0) group(s, a.group, a);
        if (a.kinds) kinds(s);
        if (a.half) half(s, a.shift);
        if (a.kinds || a.half || a.group >= 0 || a.jumpTo >= 0) fillCard(s);
        if (a.slot >= 0 && alive) press(s, a.slot, a.shift, !s.pad), fillCard(s);
        if (a.power >= 0 && alive) power(s, a.power);
        if (alive && !s.over && !s.hasAt && !s.sel.empty() && ((a.smart && !s.mode) || a.amove || (a.slot >= 0 && !s.pad && s.card[a.slot].act == A_AMOVE))) alert(s, 25, BAD, .5f, "There is only sky there"), cue(SN_NO);
        // the left button: place, aim, or pick up
        if (s.over) {
            if (!a.selDown) s.drag = false;
        } else if (a.selHit) {
            if (s.mode == MD_PLACE) place(s, a.shift);
            else if (s.mode == MD_TARGET) {
                if (s.hasAt) order(s, s.what, s.at, 0, a.shift);
                if (!a.shift) s.mode = MD_NONE;
            } else
                s.drag = true, s.dragBox = false, s.dragDir = s.ray, s.dragOn = s.pointed, s.dragAt = now, s.dragShift = a.shift, s.dragCtrl = a.ctrl, s.dragX = s.dragY = 0, s.dragLand = s.hasAt, s.dragP = s.at, s.dragCx = s.cx, s.dragCy = s.cy;
        } else if (s.drag)
            s.dragX += a.lookX * cosf(s.pitch) * s.h / (2 * v.ty) + s.cx - s.dragCx, s.dragY += a.lookY * s.h / (2 * v.ty) + s.cy - s.dragCy, s.dragCx = s.cx, s.dragCy = s.cy;
        if (s.drag) {
            float r[4];
            const bool far_ = boxRect(s, v, r) && (r[2] - r[0] > 12 * S || r[3] - r[1] > 12 * S);
            // the mouse has to do it. Flying alone only counts when the button is held for longer than a click
            if (far_ && (fabsf(s.dragX) > 12 * S || fabsf(s.dragY) > 12 * S || now - s.dragAt > .3f)) s.dragBox = true;
            if (!a.selDown) letGo(s, v, a);
        }
        if (!s.over && a.same) click(s, v, a, s.pointed);
        if (!s.over && a.smart) {
            if (s.mode) s.mode = MD_NONE, cue(SN_CLICK, .3f, .6f);
            else if (s.hasAt && alive) smart(s, s.at, s.pointed, a.ctrl, a.shift);
        }
        if (!s.over && a.amove && s.hasAt && alive) order(s, C_AMOVE, s.at, 0, a.shift);
        if (alive && now - s.camAt > 1) { // friends see where you are
            s.camAt = now;
            const Player& P = m->s.pl[s.player];
            if (P.used >= 10 && P.cap < SUPPLY_MAX && P.cap - P.used <= 3 && now - s.foodAt > 25) { // say so before training stops
                bool coming = false;
                for (Ent& e : m->s.e) {
                    if (!e.kind || !mine(s, e)) continue;
                    coming |= (e.kind == B_FARM || e.kind == B_HALL) && !m->s.done(e);
                    for (int i = 0; i < e.nq; i++) coming |= e.q[i].type == O_BUILD && e.q[i].k == B_FARM;
                }
                if (!coming && m->s.has(s.player, B_HALL)) s.foodAt = now, alert(s, 24, AMB, 5, "Food runs short soon: build a Farm");
            }
            Cmd& c = cmd(s, C_CAM);
            c.p = s.pos;
        }
        for (size_t i = 0; i < s.marks.size();)
            if ((s.marks[i].t += dt) > .55f) s.marks.erase(s.marks.begin() + i);
            else i++;
        for (size_t i = 0; i < s.alerts.size();)
            if ((s.alerts[i].t -= dt) < 0) s.alerts.erase(s.alerts.begin() + i);
            else i++;
        for (size_t i = 0; i < s.floats.size();)
            if ((s.floats[i].t += dt) > 1.4f) s.floats.erase(s.floats.begin() + i);
            else i++;
        s.hurt = tmax(0.0f, s.hurt - dt * .8f);
    }

    // ================================================================ what happened, for eyes and ears
    void hear() {
        Sim& s = m->s;
        sc.hear(s);
        for (const Event& e : s.events) {
            if (lab && ((e.type == E_SHOT && e.kind != U_MENDER) || (e.type == E_DIE && isBuilding(e.kind))) && bangs.size() < 3000) bangs.push_back({ e.p, now });
            bool heard = false;
            for (int k = 0; k < seats; k++) {
                int ms = maskOf(seat[k]);
                heard |= !ms || (dot(e.p, e.p) > 1 && (s.vis[s.w.cellAt(e.p)] & ms));
            }
            const float r = .94f + .12f * rnd();
            if (heard) switch (e.type) {
                case E_SHOT: {
                    static const int ID[7] = { SN_RIFLE, SN_ROCKET, SN_SHELL, SN_ARC, SN_BEAM, SN_BOLT, SN_BOMB };
                    static const float G[7] = { .30f, .42f, .60f, .9f, .6f, .32f, .4f };
                    if (e.kind == U_MENDER) break;
                    cueAt(ID[DEF[e.kind].shot], e.p, G[DEF[e.kind].shot], r);
                    war = tmin(1.0f, war + .02f);
                    break;
                }
                case E_HIT: {
                    int k = DEF[e.kind].shot;
                    if (k == SHOT_BULLET || k == SHOT_BOLT) cueAt(SN_TICK, e.p, .10f, r);
                    else if (k != SHOT_BEAM) cueAt(SN_BOOM, e.p, k == SHOT_ARC || k == SHOT_BOMB ? .8f : .45f, k == SHOT_ARC ? .8f : 1.15f * r);
                    break;
                }
                case E_DIE: cueAt(isBuilding(e.kind) ? SN_BIG : DEF[e.kind].cls & A_BIO ? SN_DIE : SN_BOOM, e.p, isBuilding(e.kind) ? 1.1f : .6f, r); break;
                case E_BOOM: cueAt(SN_BIG, e.p, 1.3f, .85f); break;
                case E_PLACED: cueAt(SN_PLACE, e.p, .5f, .8f); break;
                case E_DROP: cueAt(SN_DROP, e.p, .10f, r); break;
                }
            if (attract) continue;
            if (e.type == E_COLLAPSE) {
                cue(SN_COLLAPSE, .8f);
                for (int k = 0; k < seats; k++) alert(seat[k], 1, BAD, 1, "The world is coming apart. Buildings crumble until somebody wins");
            }
            if (e.type == E_OUT)
                for (int k = 0; k < seats; k++) alert(seat[k], 30 + e.player, e.player == seat[k].player ? BAD : AMB, 1, "%s has nothing left standing", nameOf(e.player));
            for (int k = 0; k < seats; k++) {
                Seat& q = seat[k];
                if (e.type == E_POWER && e.kind == P_BARRAGE && heard) cueAt(SN_BARRAGE, e.p, 1, 1);
                if (e.player != q.player) continue;
                switch (e.type) {
                case E_POOR: {
                    static const char* W[3] = { "ore", "grain", "flux" };
                    alert(q, 2 + e.kind, BAD, .8f, "Not enough %s", W[e.kind]);
                    cue(SN_NO, .5f);
                    break;
                }
                case E_HUNGRY: alert(q, 5, BAD, 5, "Nobody else can be fed: build a Farm"); break;
                case E_FULL: alert(q, 6, BAD, 1, "The queue is full"), cue(SN_NO); break;
                case E_HURT:
                    alert(q, 7, BAD, 2, isBuilding(e.kind) ? "Your base is under attack" : e.kind == U_HAULER ? "Your haulers are under attack" : "Your troops are under attack");
                    q.lastAlert = e.p, q.anyAlert = true, q.hurt = 1;
                    cue(SN_ALARM, .4f);
                    break;
                case E_DONE:
                    alert(q, 50 + e.kind, GOOD, .1f, "%s finished", DEF[e.kind].name);
                    q.lastAlert = e.p, q.anyAlert = true;
                    cue(SN_BUILT, .42f);
                    break;
                case E_TRAINED: cue(SN_READY, .22f, e.kind == U_HAULER ? 1.2f : DEF[e.kind].supply > 2 ? .75f : 1); break;
                case E_UPGRADE: alert(q, 80 + e.kind, GOOD, .1f, "%s is ready", UPS[e.kind].name), cue(SN_UPGRADE, .5f); break;
                case E_BADPLACE: alert(q, 9, BAD, 1, "The hauler could not build there"), cue(SN_NO); break;
                case E_HARVEST: {
                    Floater fl = { e.p, {}, 0, e.q.x > 0 ? AMB : DIM };
                    snprintf(fl.text, sizeof fl.text, "+%d grain", e.kind);
                    q.floats.push_back(fl);
                    if (e.q.x > 0) cueAt(SN_CUT, e.p, 1.1f, r);
                    break;
                }
                case E_POWER: cue(e.kind == P_SCAN ? SN_SCAN : SN_POWER, .4f, e.kind == P_MEND ? 1.2f : 1); break;
                case E_NOCHARGE: cue(SN_NO); break;
                }
            }
        }
    }
    const char* nameOf(int p) const {
        if (attract || p < 0) return "";
        if (lob.kind[p] == SL_HUMAN && lob.name[p][0] && !(m && m->s.pl[p].bot)) return lob.name[p];
        return COLNAME[p];
    }
    std::vector<Cmd>* spy = 0; // for the checks in tests.h: every order that reached the match
    void oneTick(const std::vector<Cmd>& c) {
        if (spy) spy->insert(spy->end(), c.begin(), c.end());
        m->run(c);
        hear();
        if (online && m->s.tick % TPS == 0) net.sum(m->s.tick, m->s.sum());
    }
    void run(float dt) { // as many ticks as time has passed
        Sim& s = m->s;
        war = tmax(0.0f, war - dt * .05f);
        if (online) {
            for (int g : net.gone) {
                char t[100];
                snprintf(t, sizeof t, "%s has left. A bot takes over", nameOf(g));
                tell(t);
                net.waiting.push_back(mkCmd(g, C_TOBOT));
            }
            net.gone.clear();
        }
        if (!online) {
            if (paused) return;
            acc += dt * speed;
            for (int n = 0; acc >= DT && n < 12; n++) {
                acc -= DT;
                oneTick(out);
                out.clear();
            }
            if (acc > DT) acc = 0;
        } else if (net.mode == NET_HOST) {
            acc += dt;
            for (int n = 0; acc >= DT && n < 8; n++) {
                if (!net.everybodyFollows()) {
                    acc = tmin(acc, DT);
                    waitText = true;
                    break;
                }
                waitText = false;
                acc -= DT;
                net.order(out);
                out.clear();
                net.bundle();
                std::vector<Cmd> c = net.ticks.front();
                net.ticks.pop_front();
                oneTick(c);
            }
        } else {
            if (!out.empty()) net.order(out), out.clear();
            const int many = (int)net.ticks.size();
            acc += dt * (many > 6 ? 1.5f : many > 3 ? 1.12f : many < 2 ? .96f : 1);
            for (int n = 0; acc >= DT && !net.ticks.empty() && n < (many > 30 ? 40 : 8); n++) {
                acc -= many > 30 ? 0 : DT;
                std::vector<Cmd> c = net.ticks.front();
                net.ticks.pop_front();
                oneTick(c);
            }
            waitText = net.ticks.empty() && acc > 1;
            if (acc > 1.5f) acc = 1.5f;
            if (acc > DT && !net.ticks.empty()) acc = tmin(acc, DT * 3);
        }
        alpha = clampf(acc / DT, 0, 1);
        if (s.over && overAt < 0 && !attract) {
            overAt = now;
            if (lab && s.winner >= 0 && s.winner < PLAYERS) tally[s.winner]++;
            else if (lab) draws++;
            bool won = seat[0].player >= 0 && s.winner == s.pl[seat[0].player].team;
            if (seats > 1) won |= s.winner == s.pl[seat[1].player].team;
            cue(won || seat[0].player < 0 ? SN_WIN : SN_LOSE, .8f);
        }
    }
    void fogStep(Seat& s, float dt) {
        Sim& sm = m->s;
        const int ms = maskOf(s), nv = sm.w.nv;
        if (!ms) {
            s.fog.assign(nv, 0xffffffffu);
        } else {
            if (s.fogWant.size() != (size_t)nv * 2 || (sm.tick >> 2) != s.fogTick) { // the share of the nine cells round every corner
                s.fogTick = sm.tick >> 2;
                s.fogWant.resize((size_t)nv * 2);
                for (int i = 0; i < nv; i++) {
                    const int c = vcell[i], *q = &sm.w.nb[(size_t)c * 8];
                    int v = (sm.vis[c] & ms) != 0, n = (sm.seen[c] & ms) != 0, all = 1;
                    for (int e = 0; e < 8; e++)
                        if (q[e] >= 0) v += (sm.vis[q[e]] & ms) != 0, n += (sm.seen[q[e]] & ms) != 0, all++;
                    s.fogWant[i * 2] = (float)v / all, s.fogWant[i * 2 + 1] = (float)n / all;
                }
            }
            const float k = 1 - expf(-7 * dt);
            for (int i = 0; i < nv; i++) {
                const float a = s.fogWant[i * 2], b = s.fogWant[i * 2 + 1];
                float &x = s.fogNow[i * 2], &y = s.fogNow[i * 2 + 1];
                x += (a - x) * k, y += (b - y) * k;
                s.fog[i] = (u32)(x * 255 + .5f) | (u32)(y * 255 + .5f) << 8 | 0xffff0000u;
            }
        }
    }
    void mapStep(int k) {
        Seat& s = seat[k];
        if (abs(m->s.tick - s.mapTick) < 5) return;
        s.mapTick = m->s.tick;
        const int ms = maskOf(s), MW = Renderer::MAPW, MH = Renderer::MAPH;
        // how bright every point is: unknown, known or in sight, blurred so that the cells of the ground do not show
        static std::vector<int> a, b;
        a.resize(mapCol.size()), b.resize(mapCol.size());
        for (size_t i = 0; i < a.size(); i++) a[i] = !ms || (m->s.vis[mapCell[i]] & ms) ? 256 : m->s.seen[mapCell[i]] & ms ? 128 : 44;
        if (ms)
            for (int pass = 0; pass < 2; pass++) {
                for (int j = 0; j < MH; j++) {
                    const int* r = &a[(size_t)j * MW];
                    int q = r[MW - 2] + r[MW - 1] + r[0] + r[1] + r[2];
                    for (int i = 0; i < MW; i++) {
                        b[(size_t)j * MW + i] = q / 5;
                        q += r[i + 3 < MW ? i + 3 : i + 3 - MW] - r[i >= 2 ? i - 2 : i - 2 + MW];
                    }
                }
                for (int j = 0; j < MH; j++) {
                    const int* r[5];
                    for (int e = 0; e < 5; e++) r[e] = &b[(size_t)tmin(MH - 1, tmax(0, j + e - 2)) * MW];
                    for (int i = 0; i < MW; i++) a[(size_t)j * MW + i] = (r[0][i] + r[1][i] + r[2][i] + r[3][i] + r[4][i]) / 5;
                }
            }
        for (size_t i = 0; i < mapCol.size(); i++) {
            const u32 c = mapCol[i], q = (u32)a[i];
            s.map[i] = ((c & 255) * q >> 8) | ((c >> 8 & 255) * q >> 8) << 8 | ((c >> 16 & 255) * q >> 8) << 16 | 0xff000000u;
        }
        f.map[k] = s.map.data();
    }
    void worldMarks(Seat& s, View& v, int k); // hud.h
    void hud(Seat& s, View& v, int k, const Keys& key);
    void minimap(Seat& s, int k);
    void menus(const Keys& key);

    // ================================================================ a frame
    bool captured() const { return page == PG_PLAY && !paused && !typing && !seat[0].cursor && overAt < 0; }
    bool confined() const { return page == PG_PLAY && !paused && !typing && seat[0].cursor; }
    void layout(int w, int h) {
        W = w, H = h;
        const bool split = seats > 1 && page >= PG_LOAD;
        float want = H / 1080.0f;
        want = tmin(want, (split ? W * .5f : (float)W) / 1240.0f);
        want = tmax(want, .45f);
        if (fabsf(want - S) > .001f || !L.made) {
            S = want;
            L.make(S);
            R->setTex(R->font, Letters::SW, Letters::SH, VK_FORMAT_R8_UNORM, L.pix.data(), 1);
        }
        u.s = S;
        for (int i = 0; i < 2; i++) seat[i].x = split ? i * (W / 2) : 0, seat[i].y = 0, seat[i].w = split ? W / 2 : W, seat[i].h = H;
    }
    void frame(float dt, Keys& k, int w, int h) {
        now += dt;
        cues.clear();
        layout(w, h);
        net.poll();
        if (edit) { // letters go into a text first
            size_t n = strlen(edit);
            for (char* c = k.typed; *c; c++) {
                if (*c == 8) {
                    if (n) edit[--n] = 0;
                } else if ((u8)*c >= 32 && (u8)*c < 127 && (int)n < editN - 1)
                    edit[n++] = *c, edit[n] = 0;
            }
        }
        if (net.lost) {
            net.lost = false;
            if (online && m && page == PG_PLAY && !m->s.over) toLocal(), tell("The host has gone. Bots take their places");
            else if (page == PG_SETUP || page == PG_LOAD || page == PG_JOIN) {
                page = PG_JOIN;
                if (online) online = false, attract = true;
            }
            online = false;
        }
        if (net.mode == NET_CLIENT && net.fresh) { // off we go
            net.fresh = false, online = true;
            play(net.lob);
        }
        // loading
        if (job.state == 2) {
            if (want) {
                want = false;
                finishJob(false);
                load(wantSet, wantPre);
            } else {
                finishJob(true);
                if (!attract) {
                    if (online) net.iAmLoaded();
                    else page = PG_PLAY;
                }
            }
        }
        if (late.state == 2) {
            late.t.join();
            R->setSky(late.sky, late.w, late.w / 2);
            late.sky = std::vector<u32>(), late.state = 0;
        }
        if (attract && m && m->s.over && job.state == 0 && page != PG_LOAD) backdrop();
        const bool ready = m && job.state == 0;
        if (page == PG_LOAD && online && ready && (net.running || (net.mode == NET_HOST && net.begin()))) page = PG_PLAY;

        f.clear();
        f.time = now;
        u.begin(&f.ui);
        const bool live = page == PG_PLAY && !paused && !typing;
        u.mx = k.cx, u.my = k.cy, u.click = k.mbHit[0], u.down = k.mb[0], u.rclick = k.mbHit[1];
        if (captured()) u.mx = u.my = -1e6f, u.click = u.down = false;
        if (page == PG_PLAY && typing) {
            if (k.hit[VK_RETURN] || k.hit[VK_ESCAPE]) {
                if (k.hit[VK_RETURN] && say[0]) net.say(say);
                typing = false, edit = 0;
                k.hit[VK_ESCAPE] = k.hit[VK_RETURN] = false;
            }
        } else if (page == PG_PLAY && online && k.hit[VK_RETURN] && !paused)
            typing = true, say[0] = 0, edit = say, editN = sizeof say;
        if (page == PG_PLAY && k.hit[VK_ESCAPE]) {
            Seat& s = seat[0];
            if (paused) paused = false;
            else if (s.bigMap) s.bigMap = s.cursor = false;
            else if (s.mode || s.menu) s.mode = MD_NONE, s.menu = false;
            else paused = true, u.focus = -1;
            k.hit[VK_ESCAPE] = false;
        }
        if (page == PG_PLAY && (k.pad.hit & PB_START)) paused = !paused, u.focus = -1;
        if (page == PG_PLAY && seat[0].player < 0 && live && !online) { // looking on: how fast
            if (k.hit[VK_OEM_PLUS] || k.hit[VK_ADD]) speed = tmin(speed * 2, 16);
            if (k.hit[VK_OEM_MINUS] || k.hit[VK_SUBTRACT]) speed = tmax(speed / 2, 1);
            if (lab && k.hit['F']) follow = !follow, watchSince = -99;
        }
        if (lab && m && page == PG_PLAY && live && job.state == 0) watching();
        const bool showWorld = m && page != PG_LOAD;
        if (showWorld) {
            World& w = m->s.w;
            f.shape = w.shape, f.world = &w;
            f.nviews = seats;
            for (int i = 0; i < seats; i++) {
                Seat& s = seat[i];
                if (!attract && live && overAt < 0 && !i) {
                    hands(s, f.view[i], k, dt);
                    continue;
                }
                Act a;
                if (attract) { // drift along
                    a.goZ = .10f, a.lookX = dt * .05f;
                    if (s.high > 30) s.highWant = 24;
                } else if (live && overAt < 0 && page == PG_PLAY)
                    a = fromPad(s, k.pad, dt);
                else if (overAt >= 0)
                    a.lookX = dt * .06f;
                act(s, f.view[i], a, dt);
            }
            run(page == PG_RESULT ? 0 : dt);
            f.turn = m->s.now() * 2 * PI / 480;
            f.sun = Scene::sunAt(THEMES[w.theme], f.turn), f.sunCol = THEMES[w.theme].sunCol;
            f.danger = smooth(COLLAPSE_AT - 90, COLLAPSE_AT + 60, m->s.now());
            sc.every = dt * speed / seats;
            if (!(paused && !online)) sc.time += dt * tmin(speed, 2), sc.fx.step(dt * tmin(speed, 3));
            else sc.every = 0;
            for (int i = 0; i < seats; i++) {
                Seat& s = seat[i];
                View& v = f.view[i];
                fogStep(s, dt);
                v.fog = &s.fog;
                v.hurt = s.hurt * .5f;
                sc.look(v, m->s, alpha, maskOf(s), s.pointed);
                if (!attract) worldMarks(s, v, i);
            }
        } else
            f.world = 0, f.shape = 3, f.view[0].cam = V(0, 0, 0), f.view[0].f = V(0, 0, 1), f.view[0].r = V(-1, 0, 0), f.view[0].u = V(0, 1, 0), f.view[0].tx = 1, f.view[0].ty = .6f, f.view[0].zn = .1f, f.view[0].zf = 100, f.view[0].x = f.view[0].y = 0, f.view[0].w = W, f.view[0].h = H;
        if (page == PG_PLAY && m) {
            const int fo = u.focus;
            u.focus = -1, u.act = 0;
            const bool block = paused || typing;
            const float mx = u.mx;
            const bool cl = u.click;
            if (block) u.mx = -1e6f, u.click = false;
            for (int i = 0; i < seats; i++) {
                if (i) u.mx = -1e6f, u.click = false;
                mapStep(i);
                hud(seat[i], f.view[i], i, k);
            }
            u.mx = mx, u.click = cl, u.focus = fo;
            if (overAt >= 0 && now - overAt > 4.5f) page = PG_RESULT, paused = false, u.focus = -1;
        }
        menus(k);
        fade = tmax(0.0f, fade - dt * 1.6f);
        f.fade = showWorld ? smooth(0, 1, fade) : 0;
        if (u.press) cue(SN_CLICK, .5f);
    }
};
