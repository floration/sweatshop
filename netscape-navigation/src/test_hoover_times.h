// test_hoover_times.h - how long the kitchen takes: the word "clean" in obj\autotest. Players of three skills with human hands, and one
// that searches for the fastest run, frame by frame, the way tool assisted runs are made.
#pragma once

// What all of them know about the kitchen: for each dirty place, where to stand to clean it
struct HvPlan {
    const HvKitchen& K; std::vector<int> stand; static const int N = HGX * HGY;
    explicit HvPlan(const HvKitchen& k) : K(k), stand(N, -1) {
        const int R = (int)(HREACH / HCELL);
        for (int i = 0; i < N; i++) if (K.reach[i]) {
            if (K.open[i]) { stand[i] = i; continue; }
            int best = 1 << 30; const int x = i % HGX, y = i / HGX;
            for (int v = -R; v <= R; v++) for (int u = -R; u <= R; u++) { const int a = x + u, b = y + v, d = u * u + v * v; if (a >= 0 && b >= 0 && a < HGX && b < HGY && d < best && K.open[b * HGX + a]) { best = d; stand[i] = b * HGX + a; } }
        }
    }
    int at(float x, float y) const {                         // the nearest place where it fits
        const int s = K.cell(x, y); if (K.open[s]) return s;
        int best = 1 << 30, to = K.cell(K.START_X, K.START_Y); for (int v = -6; v <= 6; v++) for (int u = -6; u <= 6; u++) { const int a = s % HGX + u, b = s / HGX + v, d = u * u + v * v; if (a >= 0 && b >= 0 && a < HGX && b < HGY && d < best && K.open[b * HGX + a]) { best = d; to = b * HGX + a; } }
        return to;
    }
    void flood(int s, std::vector<int>& from, std::vector<u16>& far_) const {
        from.assign(N, -1); far_.assign(N, 65535); std::vector<int> q; q.reserve(N); q.push_back(s); from[s] = s; far_[s] = 0;
        for (size_t i = 0; i < q.size(); i++) for (int d : { 1, -1, HGX, -HGX, HGX + 1, HGX - 1, 1 - HGX, -1 - HGX }) { const int c = q[i], e = c + d; if (e < 0 || e >= N || from[e] >= 0 || !K.open[e] || abs(e % HGX - c % HGX) > 1) continue; from[e] = c; far_[e] = far_[c] + 1; q.push_back(e); }
    }
};

// Dirt that is near is likely to be the next. scale: how many meters further still seems all right to him
static int hvPick(const HvPlan& P, const HvGame& b, const std::vector<u16>& far_, float scale, Rng& g, int* dirt = nullptr) {
    float best = 1e9f; int to = -1;
    auto look = [&](int c, float more) {
        const int s = P.stand[c]; if (s < 0 || far_[s] == 65535) return;
        const float d = far_[s] * HCELL - more + scale * logf(-logf(clampv(g.f(), 1e-6f, .999999f))); if (d < best) { best = d; to = s; if (dirt) *dirt = c; }
    };
    const int step = b.left > 3000 ? 7 : 1; for (int c = g.i(step); c < HvPlan::N; c += step) if (b.dust[c]) look(c, 0);
    for (auto& c : b.crumbs) look(P.K.cell(c.x, c.y), .05f);
    for (auto& s : b.socks) look(P.K.cell(s.x, s.y), 0);
    return to;
}
static bool hvDirty(const HvPlan& P, const HvGame& b, int c) {   // whether what he was after is still there
    if (c < 0) return false; if (b.dust[c]) return true;
    for (auto& q : b.crumbs) if (P.K.cell(q.x, q.y) == c) return true;
    for (auto& q : b.socks) if (P.K.cell(q.x, q.y) == c) return true;
    return false;
}
struct HvDrive {                                            // the way to one place, and how to stay on it
    std::vector<int> way; size_t at = 0; float off = 0;      // off: how far it is from the right direction
    void set(const std::vector<int>& from, int to) { way.clear(); at = 0; for (int c = to; ; c = from[c]) { way.push_back(c); if (c == from[c]) break; } std::reverse(way.begin(), way.end()); }
    bool there(const HvGame& b, float r) const { if (way.empty()) return true; const V2 p = b.k->mid(way.back()); return hypotf(p.x - b.x, p.y - b.y) < r; }
    void hands(HvGame& b, float ahead, float cruise, float wrong, float dead) {
        b.gas = b.back = false; b.steer = 0; if (way.empty()) return;
        while (at + 1 < way.size()) { const V2 p = b.k->mid(way[at]); if (hypotf(p.x - b.x, p.y - b.y) >= ahead) break; at++; }
        const V2 p = b.k->mid(way[at]); float a = atan2f(p.y - b.y, p.x - b.x) - b.yaw + wrong - b.turn * .10f; while (a > PI_) a -= TAU; while (a < -PI_) a += TAU;
        off = a; b.steer = a > dead ? 1 : a < -dead ? -1 : 0; b.gas = fabsf(a) < .9f && b.pace < cruise * (1.05f - .8f * fabsf(a)); b.back = (fabsf(a) > 1.1f && b.pace > .25f) || b.pace > cruise * 1.5f;
    }
};

// ------------------------------------------------------------------ human hands
struct HvSkill {
    const char* name; float delay, wrong, dead, cruise, ahead, scale, rest, bagLate, shake; bool items;
    // seconds until the hands do what the eyes see; how badly a tap on the steering keys is measured (.3: up to 30% too long or too short);
    // when he is content with the direction; how fast he dares to be; how far he looks ahead; how much he wanders about; how long he looks for the next place; how long he drives with a full bag; seconds
    // for one shake of a sock; whether he picks up and uses what lies around
};
static const HvSkill HV_SKILLS[] = {
    { "low",    .30f, .45f, .22f, 1.0f, .30f, .90f, .55f, 15, .34f, false },
    { "normal", .21f, .25f, .13f, 1.5f, .30f, .35f, .25f,  5, .20f, true },
    { "high",   .13f, .10f, .07f, 2.1f, .32f, .10f, .08f,  0, .11f, true } };
static float hvHuman(const HvPlan& P, const HvSkill& s, int seed, float* most) {   // most: when only the last 4% were left
    int was = 0; float idle = 0;
    HvGame b(&P.K); b.start(); Rng g(seed * 37 + 11); HvDrive d; const float dt = 1 / 60.f; int target = -1; float since = 0, rest = 0, full = 0, stuck = 0, away = 0, shake = 0; int side = 1; std::vector<int> from; std::vector<u16> far_;
    struct Hands { bool gas, back; int steer; }; std::deque<Hands> late((size_t)(s.delay / dt), Hands{ false, false, 0 });
    int dirt = -1, tap = 0; float press = 0, look = 0;       // steering is done in taps: look, press for about as long as it needs, look again
    while (b.st == HvGame::PLAY && b.clock < 3600) {
        Hands now = { false, false, 0 }; since += dt; rest -= dt;
        if (b.full) full += dt; else full = 0;
        if (!b.last) *most = b.clock;
        if (b.left != was) { was = b.left; idle = 0; } else if ((idle += dt) > 15) { idle = 0; away = g.r(.6f, 1.6f); side = g.i(2) ? 1 : -1; target = -1; rest = 0; }   // this leads nowhere: out of here
        if (b.wiggle) { shake -= dt; if (shake <= 0) { shake = s.shake * g.r(.8f, 1.3f); side = -side; } now.steer = side; target = -1; }
        else if (away > 0) { away -= dt; now.back = true; now.steer = side; }
        else {
            const bool home = b.full && full > s.bagLate;
            if (home && b.have[HI_BAG]) b.use(HI_BAG);
            if (s.items && b.have[HI_TURBO] && b.turbo <= 0 && b.left > 1500 && b.pace > .6f) b.use(HI_TURBO);
            // near the end he stays where he is until the spot under him is gone
            const bool more = hvDirty(P, b, dirt); bool on = false; if (b.last && target >= 0 && more && b.dust[dirt]) { const V2 p = P.K.mid(dirt); on = hypotf(p.x - b.x, p.y - b.y) < HREACH - .012f; }
            if (target < 0 || (!on && d.there(b, b.last ? .03f : .10f)) || since > 6 || (dirt >= 0 && !home && since > s.delay && !more)) {   // and it takes him a moment to see that it is gone
                if (target >= 0) rest = s.rest * g.r(.5f, 1.5f);
                P.flood(P.at(b.x, b.y), from, far_); target = dirt = -1; since = 0; on = false;
                if (b.full && full > s.bagLate) { float best = 1e9f; for (int c = 0; c < HvPlan::N; c++) if (far_[c] != 65535) { const V2 p = P.K.mid(c); if (hypotf(p.x - P.K.CAN_X, p.y - P.K.CAN_Y) < P.K.CAN_R + HBODY + .035f && far_[c] < best) { best = far_[c]; target = c; } } }
                else {
                    if (s.items) for (auto& i : b.items) { const int c = P.at(i.x, i.y); if (far_[c] * HCELL < .9f) target = c; }
                    if (target < 0) target = hvPick(P, b, far_, b.last ? .02f : s.scale, g, &dirt);
                }
                if (target >= 0) d.set(from, target);
            }
            press -= dt; look -= dt;
            if (on) now.back = b.pace > .2f;
            else if (target >= 0 && rest <= 0) {
                d.hands(b, s.ahead, s.cruise * (d.there(b, .4f) ? b.last ? .4f : .75f : 1), 0, s.dead); now = { b.gas, b.back, 0 };
                if (press <= 0 && look <= 0) { tap = b.steer; press = tap ? fabsf(d.off) / 2.7f * (1 + g.r(-s.wrong, s.wrong)) : 0; look = press + s.delay + .08f; }
                if (press > 0) now.steer = tap;
            }
            stuck = hypotf(b.vx, b.vy) < .06f && rest <= 0 && !on && press <= 0 ? stuck + dt : 0; if (stuck > 1.2f) { stuck = 0; away = .5f; side = g.i(2) ? 1 : -1; target = -1; }
        }
        late.push_back(now); const Hands h = late.front(); late.pop_front(); b.gas = h.gas; b.back = h.back; b.steer = h.steer; b.step(dt); b.ev.clear();
    }
    return b.st == HvGame::WIN ? b.clock : -(float)b.left;                 // less than 0: how much was left after an hour
}

// ------------------------------------------------------------------ tool assisted: many runs at once, and only the best ones go on
struct HvRun { HvGame b; std::vector<u8> keys; float score = 0; int parent = 0; };   // keys: 1 left, 2 right, 4 gas, 8 back, 16 turbo, 32 hop, 64 bag; one for each 60th of a second
static void hvPress(HvGame& b, u8 k) {
    b.steer = (k & 1) - (k >> 1 & 1); b.gas = k & 4; b.back = k & 8; if (k & 16) b.use(HI_TURBO); if (k & 32) b.use(HI_SPRING); if (k & 64) b.use(HI_BAG); b.step(1 / 60.f); b.ev.clear();
}
// How many meters it is around to everything that is left: on foot to the nearest, and from there always to the next one
static float hvTour(const HvPlan& P, const HvGame& b) {
    static const int B = 10, W = HGX / B + 1; std::vector<int> spot; std::vector<u8> seen(W * (HGY / B + 1), 0);
    auto add = [&](int c) { const int s = P.stand[c], q = s < 0 ? 0 : s / HGX / B * W + s % HGX / B; if (s >= 0 && !seen[q]) { seen[q] = 1; spot.push_back(s); } };
    std::vector<int> from; std::vector<u16> far_; P.flood(P.at(b.x, b.y), from, far_); int first = -1;
    auto look = [&](int c) { const int s = P.stand[c]; if (s >= 0 && (first < 0 || far_[s] < far_[first])) first = s; };
    for (int c = 0; c < HvPlan::N; c++) if (b.dust[c]) { add(c); look(c); }
    for (auto& c : b.crumbs) { add(P.K.cell(c.x, c.y)); look(P.K.cell(c.x, c.y)); }
    for (auto& s : b.socks) { add(P.K.cell(s.x, s.y)); look(P.K.cell(s.x, s.y)); }
    if (first < 0) return 0;
    float sum = std::min<int>(far_[first], 2000) * HCELL; V2 at = P.K.mid(first);
    while (!spot.empty()) {
        size_t n = 0; float best = 1e9f;
        for (size_t i = 0; i < spot.size(); i++) { const V2 p = P.K.mid(spot[i]); const float d = hypotf(p.x - at.x, p.y - at.y); if (d < best) { best = d; n = i; } }
        sum += best; at = P.K.mid(spot[n]); spot[n] = spot.back(); spot.pop_back();
    }
    return sum;
}
// About how many seconds it still takes: the work that is left, and how scattered it is
static float hvGuess(const HvPlan& P, const HvGame& b) {
    int cells = 0, edge = 0; for (int y = 1; y < HGY - 1; y++) for (int c = y * HGX + 1; c < y * HGX + HGX - 1; c++) if (b.dust[c]) { cells++; edge += (P.K.reach[c + 1] && !b.dust[c + 1]) + (P.K.reach[c - 1] && !b.dust[c - 1]) + (P.K.reach[c + HGX] && !b.dust[c + HGX]) + (P.K.reach[c - HGX] && !b.dust[c - HGX]); }
    float t = cells / 1500.f + edge / 260.f + b.crumbs.size() * .03f + b.socks.size() * 1.2f + (b.wiggle ? .15f * b.wiggle : 0);
    if (b.bag > .8f) t += 3 * (b.bag - .8f) / .2f * std::min(1.f, cells / 3000.f);
    t -= b.have[HI_TURBO] * std::min(1.6f, cells / 3000.f) + b.turbo * std::min(.25f, cells / 20000.f) + b.have[HI_BAG] * std::min(1.f, cells / 6000.f);
    return t + hvTour(P, b) / 1.5f;                          // always, because a jump in the guess is a wall that the search never climbs
}
static void hvBranch(const HvPlan& P, const HvRun& from_, const std::vector<int>& from, const std::vector<u16>& far_, Rng g, HvRun& o) {
    o = from_; HvGame& b = o.b; static const float SCALE[] = { .04f, .15f, .4f, 1.0f }, AHEAD[] = { .14f, .22f, .34f, .5f }, CRUISE[] = { 1.3f, 1.8f, 2.4f, 4 };
    int to = -1, dirt = -1; const int kind = g.i(12);
    if (b.bag > .55f && (kind == 0 || (b.bag > .9f && kind < 4))) { int best = 65535; for (int c = 0; c < HvPlan::N; c++) if (far_[c] < best) { const V2 p = P.K.mid(c); if (hypotf(p.x - P.K.CAN_X, p.y - P.K.CAN_Y) < P.K.CAN_R + HBODY + .035f) { best = far_[c]; to = c; } } }
    else if (kind == 4 && !b.items.empty()) { const auto& i = b.items[g.i((int)b.items.size())]; to = P.at(i.x, i.y); if (far_[to] == 65535) to = -1; }
    if (to < 0) to = hvPick(P, b, far_, SCALE[g.i(4)], g, &dirt);
    if (to < 0) return;
    HvDrive d; d.set(from, to); const float ahead = AHEAD[g.i(4)], cruise = CRUISE[g.i(4)], wrong = g.r(-.1f, .1f); const bool turbo = g.ch(.35f), bag = b.bag > .75f && g.ch(.5f);
    for (int f = 0; f < 60 && b.st == HvGame::PLAY; f++) {     // one second, then all of them are compared
        const bool more = b.last && hvDirty(P, b, dirt);  // near the end: not away from a spot before it is gone
        if (d.there(b, more ? .02f : .07f) || (b.last && dirt >= 0 && !more)) { std::vector<int> fr; std::vector<u16> fa; P.flood(P.at(b.x, b.y), fr, fa); dirt = -1; to = hvPick(P, b, fa, .05f, g, &dirt); if (to >= 0) d.set(fr, to); }
        d.hands(b, ahead, cruise, wrong, .03f); u8 k = (b.gas ? 4 : 0) | (b.back ? 8 : 0) | (b.steer > 0 ? 1 : b.steer < 0 ? 2 : 0);
        if (b.wiggle) { k = b.lastSide > 0 ? 2 : 1; if (b.gas) k |= 4; if (b.have[HI_SPRING]) k |= 32; }
        if (turbo && b.turbo <= 0 && b.have[HI_TURBO]) k |= 16;
        if (bag && b.have[HI_BAG] && b.bag > .75f) k |= 64;
        o.keys.push_back(k); hvPress(b, k);
    }
    o.score = b.st == HvGame::WIN ? b.clock - 1000 : b.clock + hvGuess(P, b);
}
static float hvSearch(const HvPlan& P, int seed, int wide, int tries, std::vector<u8>& best) {
    std::vector<HvRun> now(1, HvRun{ HvGame(&P.K) }); now[0].b.start();
    for (int s = 0; s < 400; s++) {
        std::vector<HvRun> next(now.size() * tries, now[0]);
        pRows((int)now.size(), [&](int i) { std::vector<int> from; std::vector<u16> far_; P.flood(P.at(now[i].b.x, now[i].b.y), from, far_); for (int j = 0; j < tries; j++) { HvRun& o = next[i * tries + j]; hvBranch(P, now[i], from, far_, Rng((u64)seed << 40 ^ (u64)s << 20 ^ (i * tries + j)), o); o.parent = i; } });
        std::vector<int> order(next.size()); for (size_t i = 0; i < order.size(); i++) order[i] = (int)i;
        std::sort(order.begin(), order.end(), [&](int a, int c) { return next[a].score < next[c].score; });
        if (next[order[0]].b.st == HvGame::WIN) { best = next[order[0]].keys; return next[order[0]].b.clock; }
        std::vector<HvRun> keep; std::vector<int> kids(now.size()); for (int i : order) if ((int)keep.size() < wide && kids[next[i].parent]++ < 5) keep.push_back(std::move(next[i]));
        now.swap(keep);
    }
    LOGT("   tas is stuck: %d left, %d crumbs, %d socks, nearest at %.2f %.2f, he at %.2f %.2f", now[0].b.left, (int)now[0].b.crumbs.size(), (int)now[0].b.socks.size(), now[0].b.rest.x, now[0].b.rest.y, now[0].b.x, now[0].b.y);
    return -1;
}

static void hooverTimes() {
    GS.res = NMODE - 1; frames(3); HooverWin* w = (HooverWin*)openGame("hoover"); check(w != nullptr, "Hoover! opens"); if (!w) return;
    while (!w->art->ok) Sleep(10);
    const HvPlan P(w->art->room); const int N = 48;
    for (auto& s : HV_SKILLS) {
        std::vector<float> v(N), m(N); const double t0 = nowMs(); pRows(N, [&](int i) { v[i] = hvHuman(P, s, i + 1, &m[i]); }); double most = 0; for (float q : m) most += q / N; LOGT("CLEAR %s: 96%% after %.0f s", s.name, most); std::sort(v.begin(), v.end()); int lost = 0; double sum = 0; for (float q : v) { if (q < 0) lost++; else sum += q; }
        const float mean = (float)(sum / std::max(1, N - lost)); LOGT("CLEAR %s: average %s (%.1f s), fastest %s, median %s, slowest %s, %d of %d did not finish in an hour [%.0f s to compute]", s.name, hvTime(mean).c_str(), mean, hvTime(v[lost]).c_str(), hvTime(v[(N + lost) / 2]).c_str(), hvTime(v[N - 1]).c_str(), lost, N, (nowMs() - t0) / 1000);
        if (lost) LOGT("   what was left over: %.0f to %.0f", -v[lost - 1], -v[0]);
        check(!lost, str("everybody gets there: ") + s.name);
    }
    double sum = 0; float top = 1e9f; const int RUNS = 5; const double t0 = nowMs();
    for (int i = 0; i < RUNS; i++) {
        std::vector<u8> keys; const float t = hvSearch(P, i + 1, 80, 16, keys); check(t > 0, "the search finds a run"); if (t <= 0) return;
        HvGame b(&P.K); b.start(); for (u8 k : keys) hvPress(b, k); check(b.st == HvGame::WIN && b.clock == t, "the same keys give the same run");   // so the level really is always the same
        sum += t; top = std::min(top, t); LOGT("   tas %d: %.2f s", i + 1, t);
    }
    LOGT("CLEAR tas: average %.1f s, fastest %.2f s, %d searches [%.0f s to compute]", sum / RUNS, top, RUNS, (nowMs() - t0) / 1000); closeAll();
}
