// wagon_rob.h - The Wagon Queen, two places where the vacation can end early: the robbery in the gas station, and the edge of The Hole.
// First the rules of the robbery (no window and no sound, so the self test can play it), then the pictures of both.
#pragma once

// Seen from above. s: a shelf, c: the counter, K: the car keys, S: where Dad comes out of the restroom, D: the door
static const char* const WR_MAP[] = {
    "####################",
    "#S.................#",
    "#..ssss.ssss.ssss..#",
    "#..................#",
    "#..ssss.ssss.ssss..#",
    "#..................#",
    "#..ssss.ssss.cccc..#",
    "#............cK....#",
    "#..ssss.ssss.cccc..#",
    "#..................#",
    "###DD###############" };

struct WgRob {
    enum { COLS = 20, ROWS = 11, T = 14, FAR_OFF = 999 };       // T: dots for one square
    static constexpr float DAD = 54, STROLL = 25, RUN = 48;     // dots in a second
    static constexpr float SIGHT = 88, WIDTH = .74f;            // how far they see, and how wide (the cosine)
    static constexpr float HEARD = .45f, SHOOT = 1.5f;          // seconds in the light until they run, and until it is over
    static constexpr float BUMP = 9;                            // closer than this is too close in any case

    struct Man {
        PV p; float dx = -1, dy = 0; int goal = 0, next = 0; float wait = 0, turn = 0, seen = 0; bool chase = false;
    };
    enum State { PLAYS, AWAY, SHOT } state = PLAYS;
    enum Event { NOTHING, KEYS, LOCKED, SPOTTED, LEFT, BANG };
    PV dad; Man man[2]; bool keys = false, atDoor = false; float t = 0, over = 0; Rng g;

    // ---- the store
    static char tile(int c, int r) { return c < 0 || r < 0 || c >= COLS || r >= ROWS ? '#' : WR_MAP[r][c]; }
    static bool open(int c, int r) { const char q = tile(c, r); return q != '#' && q != 's' && q != 'c'; }
    static bool openAt(float x, float y) { return open((int)floorf(x / T), (int)floorf(y / T)); }
    static int at(PV p) { return clampv((int)(p.y / T), 0, ROWS - 1) * COLS + clampv((int)(p.x / T), 0, COLS - 1); }
    static PV mid(int i) { return { (i % COLS + .5f) * T, (i / COLS + .5f) * T }; }
    static int find(char q) { for (int i = 0; i < COLS * ROWS; i++) if (tile(i % COLS, i / COLS) == q) return i; return 0; }
    static float apart(PV a, PV b) { return hypotf(a.x - b.x, a.y - b.y); }
    // how many squares it is from everywhere to there
    static std::vector<int> way(int to) {
        std::vector<int> d(COLS * ROWS, (int)FAR_OFF), q = { to }; d[to] = 0;
        for (size_t i = 0; i < q.size(); i++) for (int n : around(q[i])) if (d[n] == FAR_OFF) { d[n] = d[q[i]] + 1; q.push_back(n); }
        return d;
    }
    static std::vector<int> around(int i) {
        std::vector<int> v; const int c = i % COLS, r = i / COLS;
        if (open(c - 1, r)) v.push_back(i - 1);
        if (open(c + 1, r)) v.push_back(i + 1);
        if (open(c, r - 1)) v.push_back(i - COLS);
        if (open(c, r + 1)) v.push_back(i + COLS);
        return v;
    }
    static int stepTo(int from, int to) {
        const auto d = way(to); int best = from;
        for (int n : around(from)) if (d[n] < d[best]) best = n;
        return best;
    }

    explicit WgRob(u64 seed) : g(seed) {
        dad = mid(find('S')); man[0].p = mid(9 * COLS + 15); man[1].p = mid(5 * COLS + 12);
        for (Man& m : man) { m.goal = m.next = at(m.p); m.wait = 1; }
    }

    // ---- what they see. The light on the floor is painted with the same question
    static bool sees(const Man& m, PV p) {
        const float d = apart(m.p, p); if (d < BUMP) return true;
        if (d > SIGHT || ((p.x - m.p.x) * m.dx + (p.y - m.p.y) * m.dy) / d < WIDTH) return false;
        const int n = (int)(d / 3) + 1;
        for (int i = 1; i < n; i++) if (!openAt(mixf(m.p.x, p.x, (float)i / n), mixf(m.p.y, p.y, (float)i / n))) return false;
        return true;
    }

    // ---- walking. A corner that is nearly right is right
    static bool fits(float x, float y) { return openAt(x - 5, y - 4) && openAt(x + 5, y - 4) && openAt(x - 5, y + 4) && openAt(x + 5, y + 4); }
    void walk(float dx, float dy, float far_) {
        const int c = (int)(dad.x / T), r = (int)(dad.y / T); const PV m = { (c + .5f) * T, (r + .5f) * T };
        if (dx != 0) {
            if (fits(dad.x + dx * far_, dad.y)) dad.x += dx * far_;
            else if (dy == 0 && open(c + (dx > 0 ? 1 : -1), r)) dad.y += clampv(m.y - dad.y, -far_, far_);
        }
        if (dy != 0) {
            if (fits(dad.x, dad.y + dy * far_)) dad.y += dy * far_;
            else if (dx == 0 && open(c, r + (dy > 0 ? 1 : -1))) dad.x += clampv(m.x - dad.x, -far_, far_);
        }
    }
    // the direction for somebody who points at a place
    PV toward(PV to) const {
        const int here = at(dad), there = at(to); if (!open(there % COLS, there / COLS) || apart(dad, to) < 3) return { 0, 0 };
        const PV q = here == there ? to : mid(stepTo(here, there)); const float dx = q.x - dad.x, dy = q.y - dad.y;
        if (fabsf(dx) > fabsf(dy)) return { dx > 0 ? 1.f : -1.f, 0 };
        return { 0, dy > 0 ? 1.f : -1.f };
    }

    void look(Man& m, float dx, float dy) { const float d = hypotf(dx, dy); if (d > .01f) { m.dx = dx / d; m.dy = dy / d; } }
    void stroll(Man& m) {                                       // somewhere else, not around the corner
        const auto d = way(at(m.p)); int i; do i = g.i(COLS * ROWS); while (d[i] == FAR_OFF || d[i] < 7 || i / COLS == ROWS - 1);
        m.goal = i;
    }
    int think(Man& m, float dt) {
        int e = NOTHING; const bool see = sees(m, dad); const float near_ = apart(m.p, dad);
        m.seen = clampv(m.seen + (see ? dt : -dt * .5f), 0.f, SHOOT);
        if (near_ < BUMP || m.seen >= SHOOT) { state = SHOT; look(m, dad.x - m.p.x, dad.y - m.p.y); return BANG; }
        if (see) {
            look(m, dad.x - m.p.x, dad.y - m.p.y); if (m.seen < HEARD && !m.chase) return NOTHING;   // he stops: was there something?
            if (!m.chase) { e = SPOTTED; m.next = at(m.p); }     // forget where he was going
            m.chase = true; m.goal = at(dad); m.wait = 0;
        }
        if (m.wait > 0) {                                       // he looks around
            m.wait -= dt; m.turn -= dt; if (m.turn <= 0) { m.turn = .55f; const float x = m.dx; m.dx = -m.dy; m.dy = x; }
            if (m.wait <= 0) { m.chase = false; stroll(m); }
            return e;
        }
        const PV to = mid(m.next); const float d = apart(m.p, to), go = (m.chase ? RUN : STROLL) * dt;
        if (d > go) { m.p.x += (to.x - m.p.x) / d * go; m.p.y += (to.y - m.p.y) / d * go; if (!see) look(m, to.x - m.p.x, to.y - m.p.y); return e; }
        m.p = to;
        if (m.next == m.goal) { m.wait = m.chase ? 1.7f : g.r(.6f, 1.7f); m.turn = .3f; } else m.next = stepTo(m.next, m.goal);
        return e;
    }
    int step(float dt, float dx, float dy) {
        if (state != PLAYS) { over += dt; return NOTHING; }
        t += dt; const float d = hypotf(dx, dy); if (d > 0) walk(dx / d, dy / d, DAD * dt);
        int e = NOTHING; if (!keys && apart(dad, mid(find('K'))) < 9) { keys = true; e = KEYS; }
        const bool door = tile((int)(dad.x / T), (int)(dad.y / T)) == 'D'; if (door && keys) { state = AWAY; return LEFT; }
        if (door && !atDoor) e = LOCKED;
        atDoor = door;
        for (Man& m : man) { const int q = think(m, dt); if (q) e = q; if (state == SHOT) break; }
        return e;
    }
};

// ------------------------------------------------------------------ the store
static const int WR_TOP = 8;                                    // the first line of the store on the screen
static void wgRobber(int x, int ground, const WgRob::Man& m, bool fires, float time) {
    for (int o = 0; o < 2; o++) {                               // first the black line around him
        const int e = o ? 0 : 2, f = o ? 0 : 1; auto part = [&](int u, int v, int w, int h, u32 c) { fillB(x + u - e, ground + v - f, w + e * 2, h + f * 2, o ? c : (u32)HK); };
        part(-5, -8, 4, 8, HO); part(1, -8, 4, 8, HO); part(-6, -17, 12, 10, hi(HW, HK, HI_LINES)); disc((float)x, ground - 21.f, 5.f + e, 5.f + f, o ? HW : HK); part(1, -30, 3, 5, HW);   // the end of the stocking
        if (fabsf(m.dx) > .5f) part(m.dx > 0 ? 6 : -14, -14, 8, 3, HW); else if (m.dy > 0) part(3, -14, 4, 6, HW);
    }
    if (m.dy > -.7f) { const int s = m.dx > .5f ? 2 : m.dx < -.5f ? -2 : 0; fillB(x - 4 + s, ground - 23, 3, 3, HK); fillB(x + 1 + s, ground - 23, 3, 3, HK); }
    if (fires && fmodf(time, .2f) < .12f) disc(x + m.dx * 18, ground - 12 + m.dy * 10, 6, 5, HO);
    if (m.chase || m.seen > .02f) hiText(x - 3, ground - 41, m.chase ? "!" : "?", m.chase);
}
static void wgShelf(int c, int r) {
    const int T = WgRob::T, x = c * T, y = WR_TOP + r * T; const char me = WgRob::tile(c, r);
    fillB(x, y, T, T, HK); fillB(x, y + 1, T, 6, HW); fillB(x, y + 8, T, 5, me == 'c' ? WG_ROCK : WG_SHADE);
    if (me == 's') for (int i = 0; i < 2; i++) {                // what is on it
        const int h = 5 + hash2(c * 2 + i, r, 21) % 4; const u32 paint = hash2(c * 2 + i, r, 22) % 3 ? HB : HO;
        fillB(x + i * 7, y + 5 - h, 7, h, HK); fillB(x + i * 7 + 1, y + 6 - h, 5, h - 1, paint); fillB(x + i * 7 + 1, y + 8 - h, 5, 1, HW);
    }
    if (me == 'c' && r == 6 && c == 14) { fillB(x - 2, y - 7, 18, 13, HK); fillB(x, y - 6, 14, 5, HB); fillB(x, y, 14, 4, HW); fillB(x + 2, y + 1, 10, 1, HK); }   // the cash register
}
static void wgKeys(int x, int y) {
    disc((float)x, (float)y - 2, 5, 5, HW); disc((float)x, (float)y - 2, 2, 2, HK); fillB(x + 4, y - 3, 10, 2, HW); fillB(x + 8, y - 1, 2, 3, HW); fillB(x + 12, y - 1, 2, 3, HW);
}
static void wgRobPicture(const WgRob& b, float time) {
    const int T = WgRob::T; const bool calm = b.state == WgRob::PLAYS;
    // the floor, and the light of their flashlights on it
    for (int y = 0; y < WgRob::ROWS * T; y += 2) for (int x = 0; x < WG_W; x += 2) if (WgRob::openAt(x + 1.f, y + 1.f)) {
        const PV p = { x + 1.f, y + 1.f }; auto lit = [&](const WgRob::Man& m) { return WgRob::apart(m.p, p) > WgRob::BUMP && WgRob::sees(m, p); };
        if (lit(b.man[0]) || lit(b.man[1])) fillB(x, y + WR_TOP, 2, 2, WG_GRAY);
    }
    // the walls. The back one has a restroom and things that are cold
    fillB(0, WR_TOP, WG_W, T, HW); fillB(0, WR_TOP + T - 2, WG_W, 2, HB); fillB(16, WR_TOP, 12, T, HK); fillB(18, WR_TOP + 1, 8, T - 1, WG_BOARDS);
    for (int i = 0; i < 9; i++) { fillB(70 + i * 20, WR_TOP + 1, 18, T - 4, HK); fillB(72 + i * 20, WR_TOP + 2, 14, T - 6, HB); fillB(75 + i * 20, WR_TOP + 4, 2, 4, HW); fillB(80 + i * 20, WR_TOP + 4, 2, 4, HW); }
    for (int s : { 0, WG_W - T }) { fillB(s, WR_TOP, T, WgRob::ROWS * T, HW); fillB(s ? s : T - 2, WR_TOP, 2, WgRob::ROWS * T, HB); }
    if (!b.keys && fmodf(time, .6f) < .42f) { const PV k = WgRob::mid(WgRob::find('K')); wgKeys((int)k.x - 4, (int)k.y + WR_TOP); }
    for (int r = 1; r < WgRob::ROWS; r++) {                     // from the back to the front, so that everybody stands behind the right things
        for (int c = 1; c < WgRob::COLS - 1; c++) if (r < WgRob::ROWS - 1 && !WgRob::open(c, r)) wgShelf(c, r);
        if (r == WgRob::ROWS - 1) {
            const int y = WR_TOP + r * T; fillB(0, y, 3 * T, T, HW); fillB(5 * T, y, WG_W - 5 * T, T, HW); fillB(0, y, 3 * T, 2, HB); fillB(5 * T, y, WG_W - 5 * T, 2, HB);
            const bool now = b.keys && fmodf(time, .5f) < .3f; for (int i = 0; i < 3; i++) fillB(3 * T + 2, y + 2 + i * 4, 2 * T - 4, 2, now ? HO : HW);
            wgLetters(5 * T + 8, y + 5, "EXIT", HTK, 1);
        }
        if ((int)(b.dad.y / T) == r) wgFigure((int)b.dad.x, WR_TOP + (int)b.dad.y + 5, 0, .52f, true);
        for (const WgRob::Man& m : b.man) if ((int)(m.p.y / T) == r) wgRobber((int)m.p.x, WR_TOP + (int)m.p.y + 5, m, b.state == WgRob::SHOT && WgRob::sees(m, b.dad), time);
    }
    if (!calm && b.state == WgRob::SHOT && b.over < .1f) fillB(0, 0, WG_W, WG_H, HW);
}

// ------------------------------------------------------------------ the edge of The Hole, from the side. how: the place that is chosen
static const struct { const char *label, *line, *does; int x; } WG_EDGE[] = {
    { "Behind the fence", "It is a good photo of a fence. Behind it is Dad, and he is already packing up.", "m-2", 72 },
    { "Ten feet away", "One can see Dad, and a dark spot. He will have to tell everybody what the spot is.", "m3", 122 },
    { "Three feet away", "Dad, and a lot of hole. {N} looked up from the comic for this.", "m7", 140 },
    { "One foot away", "It is the best photo Dad has ever taken. A pebble went over the edge. Nobody has heard it land yet.", "m13", 156 },
    { "Toes over the edge", "", "", 172 } };
static const int WG_NEDGE = (int)(sizeof WG_EDGE / sizeof *WG_EDGE), WG_BRINK = 174;

// The family begs him to think again: one text after the other, for each of these places. {N} talks, {K} is somebody else
static const std::vector<const char*> WG_BEG[] = {
    {},
    { "\"That is close enough,\" says {N}. \"Please. It was already close enough in the car.\"" },
    { "\"Dad, please come back,\" says {N}. \"The sign says NO. It does not say no to what. It only says NO.\"" },
    { "\"Please, Dad!\" says {N}. \"We will eat the potato salad. All of it. Also the old one.\"",
      "{N} has said \"I love you\". Nobody in this family says that. {K} is crying now." },
    { "\"DAD! Please think about it!\" says {N}. \"They have a postcard of the hole! It is 50 cents!\"",
      "{N} holds on to {K}, and {K} holds on to the fence. \"We will never ask if we are there yet! NEVER again!\"",
      "\"Nobody else can drive,\" says {N}, very quietly. \"We have talked about it. Dad. Nobody else can drive.\"" } };
static const char* const WG_STUBBORN[] = { "Dad knows what he is doing", "It is only a photo", "One more step" };   // what he says to that

static void wgCamera(int x, int y) { fillB(x - 7, y - 5, 14, 10, HK); fillB(x - 5, y - 4, 10, 8, HW); disc((float)x, (float)y, 3, 3, HK); fillB(x + 2, y - 7, 4, 3, HK); }
// begs: who of them is talking, 0 as long as nobody does
static void wgEdge(const WgTrip& t, int how, float time, int begs = 0) {
    ClipTo k({ 0, 0, WG_W, 86 }); const int ground = 58;
    fillB(0, 0, WG_W, ground, HB); wgCloud(60, 12, 1); wgCloud(214, 18, 1.2f); fillB(0, ground - 5, WG_W, 5, HW);
    fillB(0, ground, WG_W, 28, HK); area({ { 0, (float)ground }, { (float)WG_BRINK, (float)ground }, { WG_BRINK - 4.f, 66 }, { WG_BRINK + 3.f, 74 }, { WG_BRINK - 6.f, 86 }, { 0, 86 } }, WG_ROCK); fillB(0, ground, WG_BRINK, 4, HO);
    area({ { 268, (float)ground }, { 280, (float)ground }, { 280, 86 }, { 272, 86 }, { 266, 70 } }, WG_ROCK); fillB(268, ground, 12, 4, HO);
    static const int AT[] = { 0, 10, 27, 42, 55 };
    for (int i = 1; i < WG_FAMILY; i++) if (t.who[i].alive) {   // when they beg, they jump, and whoever talks waves
        const int hop = begs && fmodf(time * 2 + i * .37f, 1) < .3f ? 2 : 0; wgFigure(AT[i], ground - hop, i, .85f, true, i == begs ? 5 + 5 * sinf(time * 12) : 0);
    }
    for (int i = 0; i < 2; i++) { fillB(90 + i * 12, ground - 16, 5, 16, HK); fillB(91 + i * 12, ground - 15, 2, 15, HW); }
    fillB(86, ground - 13, 26, 3, HK); fillB(86, ground - 12, 26, 1, HW);
    const int lean = how == WG_NEDGE - 1 ? (int)(1.6f * sinf(time * 7)) : 0, x = WG_EDGE[how].x + lean; wgFigure(x, ground, 0, 1, true, 4); wgCamera(x + 19, ground - 42);
}
// What the camera saw: Dad's face, and behind it as much hole as he dared
static void wgPhoto(int how) {
    fillB(66, 4, 148, 110, HK); fillB(68, 5, 144, 108, HTW); fillB(76, 11, 128, 84, HK); ClipTo k({ 78, 12, 124, 82 });
    fillB(78, 12, 124, 40, HB); wgCloud(108, 24, 1); wgCloud(186, 20, .8f); fillB(78, 50, 124, 2, HK); fillB(78, 52, 124, 44, HO);
    static const float WIDE[] = { 0, 9, 34, 56 }, TALL[] = { 0, 2, 9, 19 }; const float cy = 56 + TALL[how];
    if (how) { disc(120, cy, WIDE[how] + 4, TALL[how] + 2, WG_ROCK); disc(120, cy, WIDE[how], TALL[how], HK); }
    if (how == 3) for (int i = 0; i < 3; i++) { fillB(88 + i * 9, 80 - i % 2 * 2, 4, 5, HW); fillB(91 + i * 9, 75 - i % 2 * 2, 2, 5, HW); }   // the other family. They wave
    // the arm that holds the camera, the shoulders, and the head
    area({ { 146, 96 }, { 150, 84 }, { 166, 80 }, { 186, 80 }, { 200, 88 }, { 204, 96 } }, HK); area({ { 149, 96 }, { 153, 86 }, { 167, 82 }, { 185, 82 }, { 198, 90 }, { 202, 96 } }, HW);
    area({ { 152, 84 }, { 130, 96 }, { 156, 96 } }, HK); area({ { 153, 87 }, { 138, 96 }, { 156, 96 } }, HW);
    disc(174, 58, 21, 25, HK); disc(174, 58, 18, 23, HW); for (int s : { 154, 194 }) { disc((float)s, 60, 4, 5, HK); disc((float)s, 60, 2, 3, HW); }
    area({ { 152, 46 }, { 156, 30 }, { 174, 24 }, { 192, 30 }, { 196, 46 } }, HK); area({ { 156, 43 }, { 159, 32 }, { 174, 27 }, { 189, 32 }, { 192, 43 } }, HG); fillB(138, 43, 46, 5, HK); fillB(140, 44, 42, 2, HG);
    const int eye = how == 3 ? 5 : 3; for (int s : { 166, 182 }) { disc((float)s, 56, eye + 1.f, eye + .5f, HK); disc((float)s, 56, eye - 1.f, eye - 1.5f, HW); fillB(s - 1, 55, 2, 3, HK); }
    disc(173, 64, 4, 4, HK); disc(173, 63, 3, 3, HW); area({ { 158, 74 }, { 164, 68 }, { 184, 68 }, { 190, 74 }, { 174, 72 } }, HK); if (how > 1) { fillB(166, 75, 16, 3, HK); }
    if (!how) for (int i = 0; i < 5; i++) { fillB(76 + i * 30, 40, 10, 60, HK); fillB(78 + i * 30, 41, 6, 60, HW); fillB(76, 58, 130, 7, HK); fillB(76, 60, 130, 3, HW); }
}

// Dad and the hole, after the photo. t: seconds
static void wgFall(const WgTrip& trip, float t, float time) {
    wgNoDad = true; wgStopPicture(7, trip, time); wgNoDad = false;
    const float POSE = 1.1f, DOWN = 1.5f; if (t > POSE + DOWN) return;
    if (t < POSE) { wgFigure(168, 98, 0, .8f, true, 4); wgCamera(183, 64); if (t > .55f && t < .7f) disc(183, 64, 22, 16, HW); return; }
    const float f = (t - POSE) / DOWN; ClipTo k({ 60, 0, 180, 146 }); wgFigure(168 - (int)(f * 14), 98 + (int)(66 * f * f), 0, .8f - f * .5f, true, 8 + 4 * sinf(time * 20));
}
// The station when it is quiet again
static void wgQuiet(const WgTrip& trip, int stop, float time) {
    wgStopPicture(stop, trip, time); ClipTo k({ 0, 0, WG_W, WG_PIC }); WgCar c; c.k = .95f; c.edge = true; c.t = &trip; wgWagon(66, 150, c);
}
