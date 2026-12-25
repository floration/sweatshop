// bag_play.h - the rules of Face Baguette, without a window: how the ball rolls, what it hits, and what the Frenchman wants.
#pragma once
#include "bag_table.h"

// What he wants, one thing after the other. Each one that is done is a promotion
enum { J_EYES, J_NOSE, J_STACHE, J_CHEESE, J_FEED, J_LANES, J_TABAC, J_SLING, J_DECK, J_WIRE, J_ALL };
struct BagJob { int what, n; const char* say; };
static const BagJob BAG_JOBS[] = {
    { J_EYES, 6, "Poke him in the eyes" }, { J_SLING, 5, "Bother the big cheese" }, { J_NOSE, 2, "Hit the nose. It is asking for it" }, { J_FEED, 1, "Put the ball in his mouth" },
    { J_WIRE, 1, "Up the brass ramp, over his forehead" }, { J_STACHE, 8, "Ruin the mustache" }, { J_DECK, 1, "Up the leather ramp, onto the beret" }, { J_CHEESE, 2, "Knock over the small cheese" },{ J_TABAC, 2, "Hit the red TABAC sign" }, { J_LANES, 3, "Roll through O U I until he agrees" },
    { J_NOSE, 4, "The nose again. He misses you" }, { J_EYES, 15, "Look him in the eyes. Hard" }, { J_FEED, 2, "Feed him twice. He is thin" }, { J_CHEESE, 6, "Two rounds of cheese" },
};
static const int BAG_NJOBS = sizeof BAG_JOBS / sizeof *BAG_JOBS;
static const char* const BAG_RANKS[] = { "Tourist", "Intern", "Waiter", "Rude Waiter", "Baker", "Mime", "Painter (unsold)", "Philosopher", "Mayor", "President" };

enum { E_EYE, E_NOSE, E_STACHE, E_SLING, E_WALL, E_POST, E_CHEESE, E_CHEESES, E_FEED, E_SPIT, E_TOOFAST, E_LANE, E_OUI, E_TABAC, E_SMOKE, E_NOCIG, E_LAUNCH,E_DRAIN, E_SAVED, E_JOB, E_EXTRA, E_TILT, E_OVER, E_ROLL, E_DECK, E_WIRE, E_WIREEND, E_DROP, E_WHIP, E_ALL };
struct BagEvent { int what; float power; };

struct BagGame {
    static constexpr float DT = 1 / 960.f, GRAVITY = 26, FASTEST = 58, DOWN = 42;   // GRAVITY along the table, DOWN towards it
    enum { WAIT, LANE, PLAY, EATEN, BONUS, OVER, WIRE };
    struct Seg { V2 a, b; float r, bounce; int id; float top = 99; };   // a ball that is higher than top rolls over it
    struct Knob { V2 at; float r, bounce; int id; };
    enum { S_WALL, S_GATE, S_POST, S_STACHE, S_SLINGL, S_SLINGR, S_CHEESE, S_TABAC = S_CHEESE + 3, S_EYEL, S_EYER, S_NOSE, S_WING, S_CURL };

    Rng g{ 1 }; int st = WAIT; float x = LANE_MID, y = 30, z = 0, vx = 0, vy = 0, vz = 0, clock = 0, wait = 0;
    static constexpr float WHIP = .42f; float whip[2] = {};  // the two halves of the mustache: how long until they are rolled up again
    int meals = 0;                                       // he is less and less hungry, until a ramp is climbed
    int wire = 0, combo = 0, pokes = 0; float poked = 0, ws = 0, wv = 0, woff = 0, comboT = 0; bool ramp = false;   // on a wireform: which, how far, how fast, and how far beside its middle
    long long score = 0; int balls = 3, mult = 1, rank = 0, job = 0, did = 0, bonus = 0, lastBonus = 0, extra = 0, hits = 0, cig = 0, fed = 0, stuck = 0, tired = 0; bool lane[3] = {}, down[3] = {}, feed = false, noCig = false, tilt = false;
    float saver = 0, pull = 0, still = 0, shook = 0, ang[2] = { FLIP_REST, FLIP_REST }, spin[2] = {}, lit[G_ALL] = {}, lampT[LAMPS] = {}, eatPause = 0, spun = 0; bool flip[2] = {}, launched = false;
    std::vector<Seg> segs; std::vector<Knob> knobs; std::vector<BagEvent> ev;

    explicit BagGame(u64 seed = 1) : g(seed) {
        auto both = [&](V2 a, V2 b, float r, float e, int l, int rr) { segs.push_back({ a, b, r, e, l }); segs.push_back({ { bMir(a.x), a.y }, { bMir(b.x), b.y }, r, e, rr }); };
        segs.push_back({ { WALL_L, 42 }, { WALL_L, ARCH_Y }, WALL_W, .35f, S_WALL }); segs.push_back({ { WALL_R, 42 }, { WALL_R, ARCH_Y }, WALL_W, .35f, S_WALL });
        for (int i = 0; i < 48; i++) segs.push_back({ archAt(i / 48.f), archAt((i + 1) / 48.f), WALL_W, .12f, S_WALL });
        segs.push_back({ { LANE_X, LANE_TOP }, { LANE_X, 42 }, .15f, .35f, S_WALL }); segs.push_back({ { LANE_X, LANE_TOP }, { 19.5f, LANE_TOP - 1.3f }, .08f, .2f, S_GATE });
        segs.push_back({ { RAMPL_X, RAMPL_Y }, { RAMPL_X, bRim(RAMPL_X) }, .14f, .3f, S_WALL }); segs.push_back({ { RAMPR_X, RAMPR_Y }, { RAMPR_X, BACK_Y }, .14f, .3f, S_WALL });
        segs.push_back({ { RAMPR_X, BACK_Y }, { LANE_X, LANE_TOP }, .15f, .3f, S_WALL });
        for (int i = 0; i < 8; i++) { const float a = mixf(RAMPL_X, RAMPR_X, i / 8.f), b = mixf(RAMPL_X, RAMPR_X, (i + 1) / 8.f); segs.push_back({ { a, bRim(a) }, { b, bRim(b) }, .08f, .35f, S_WALL, DECK_Z - .3f }); }   // from below the beret is a wall, from above an edge
        for (float px : LANE_POST) segs.push_back({ { px, LANES_Y0 }, { px, LANES_Y1 }, .18f, .5f, S_POST });
        for (int i = 0; i + 1 < STACHES; i++) { const int id = i < CURL_FROM ? S_STACHE : S_CURL; both(STACHE[i], STACHE[i + 1], .20f, .4f, id, id); }
        both(SLING[0], SLING[1], .15f, .4f, S_WALL, S_WALL); both(SLING[1], SLING[2], .15f, .3f, S_WALL, S_WALL); both(SLING[0], SLING[2], .15f, .5f, S_SLINGL, S_SLINGR);
        both(GUIDE[0], GUIDE[1], .15f, .3f, S_WALL, S_WALL); both(GUIDE[1], GUIDE[2], .15f, .1f, S_WALL, S_WALL);
        segs.push_back({ { FACE_X, 11.7f }, { FACE_X, 16.6f }, .60f, .5f, S_POST });
        for (int i = 0; i < 3; i++) segs.push_back({ { 1.4f, CHEESE_Y[i] - .50f }, { 1.4f, CHEESE_Y[i] + .50f }, .47f, .5f, S_CHEESE + i });
        segs.push_back({ { LANE_X - .40f, TABAC_Y - .9f }, { LANE_X - .40f, TABAC_Y + .9f }, .24f, .6f, S_TABAC });
        knobs = { { BADGE_AT, BADGE_R, .25f, S_POST }, { EYE_AT, EYE_R, .6f, S_EYEL }, { { bMir(EYE_AT.x), EYE_AT.y }, EYE_R, .6f, S_EYER }, { NOSE_AT, NOSE_R, .6f, S_NOSE }, { WING_AT, WING_R, .6f, S_WING }, { { bMir(WING_AT.x), WING_AT.y }, WING_R, .6f, S_WING } };
    }
    void tell(int e, float p = 1) { if (ev.size() < 64) ev.push_back({ e, p }); }
    void add(int pts) { if (!tilt) { score += pts; bonus += pts / 20; } }
    const BagJob& want() const { return BAG_JOBS[job]; }
    void start() {
        score = 0; balls = 3; mult = 1; rank = job = did = bonus = extra = hits = cig = fed = 0; feed = noCig = false; for (int i = 0; i < 3; i++) lane[i] = down[i] = false; place();
    }
    void place() { st = LANE; x = LANE_MID; y = PLUNGER_Y - BALL_R; z = vx = vy = vz = 0; ramp = false; combo = meals = 0; pull = still = shook = 0; tilt = launched = false; saver = 12; }
    void progress(int what, int n = 1) {
        if (tilt || want().what != what) return; did += n; if (did < want().n) return;
        score += 25000LL * (rank + 1); if (rank < 9) rank++; job = (job + 1) % BAG_NJOBS; did = 0; tell(E_JOB); if (rank == 3 || rank == 6 || rank == 9) { extra++; tell(E_EXTRA); }
    }
    void smoke() { if (noCig || ++hits % 7) return; cig = std::min(cig + 1, CIGS - 1); if (cig == CIGS - 1) { noCig = true; tell(E_NOCIG); } }
    void nudge(float dx, float dy) {
        if (st != PLAY || tilt) return; vx += dx; vy += dy; shook += 1; if (shook > 3.2f) { tilt = true; bonus = 0; saver = 0; tell(E_TILT); }
    }
    void letGo() { if (plungerHolds() && pull > .03f && y > PLUNGER_Y - BALL_R - .1f) { vy = -(28 + 23 * pull); vx = 0; launched = true; tell(E_LAUNCH, pull); } pull = 0; }
    bool plungerHolds() const { return st == LANE && !launched; }

    // ---- one touch. n points away from what was hit
    void kick(V2 n, float speed, float spread) { const float a = atan2f(n.y, n.x) + g.r(-spread, spread); const float along = vx * -n.y + vy * n.x; vx = cosf(a) * speed - n.y * along * .6f; vy = sinf(a) * speed + n.x * along * .6f; }
    void bounce(V2 n, float e) { const float v = vx * n.x + vy * n.y; if (v >= 0) return; const float k = v < -1.2f ? 1 + e : 1; vx -= k * v * n.x; vy -= k * v * n.y; }
    // A ball on top of the mustache: that half unrolls and throws it out over the cheek. Close to the nose it has to go sideways first
    void unroll() {
        const int s = x > FACE_X; const float v = g.r(26, 31); float a = fabsf(x - FACE_X) < 2 ? g.r(.08f, .45f) : g.r(.80f, 1.10f);
        if (fabsf(x - FACE_X) >= 2 && g.ch(.25f)) a = PI_ - g.r(.6f, 1.0f);   // now and then into his own nose
        vx = (s ? 1 : -1) * v * cosf(a); vy = -v * sinf(a); if (whip[s] <= 0) { add(500); tell(E_WHIP); progress(J_STACHE); } whip[s] = WHIP;
    }
    int stachePic(int s) const { const float w = whip[s]; return w > .37f ? 1 : w > .17f ? 2 : w > .11f ? 1 : w > 0 || lit[s ? G_STACHER : G_STACHEL] > 0 ? 3 : 0; }
    float weaker() { pokes = clock - poked < .7f ? pokes + 1 : 0; poked = clock; return std::max(.3f, powf(.88f, (float)pokes)); }   // many hits in a row
    void touch(int id, V2 n, float e) {
        const float v = -(vx * n.x + vy * n.y); if (v < 0) return;
        if ((id == S_STACHE || id == S_CURL) && n.y < .3f && y < 20.9f && fabsf(x - FACE_X) < 4.1f) { unroll(); return; }
        if (tilt || id <= S_POST) { bounce(n, e); if (v > 5) tell(id == S_POST ? E_POST : E_WALL, sat(v / 30)); return; }
        if (id != S_SLINGL && id != S_SLINGR) tired = 0;     // the big cheeses get tired, or the ball goes back and forth between them all day
        const int half = noCig ? 2 : 1;                     // without a cigarette he does not feel much
        if (id == S_EYEL || id == S_EYER) {
            // between an eye and the beret there is little room: towards the nose, and weaker each time, or it stays there
            if (n.y < -.2f) { n.x += id == S_EYEL ? .9f : -.9f; const float l = hypotf(n.x, n.y); n = { n.x / l, n.y / l }; }
            kick(n, 17 * weaker(), .12f); lit[id == S_EYEL ? G_EYEL : G_EYER] = .22f; add(500 / half); tell(E_EYE); smoke(); progress(J_EYES); }
        else if (id == S_NOSE || id == S_WING) { kick(n, 19 * weaker(), .12f); lit[G_NOSE] = .30f; add(1000 / half); tell(E_NOSE); smoke(); progress(J_NOSE); }
        else if (id == S_STACHE || id == S_CURL) { float& l = lit[x > FACE_X ? G_STACHER : G_STACHEL]; kick(n, 13, .30f); if (l < .05f) { add(250); tell(E_STACHE); progress(J_STACHE); } l = .12f; }
        else if (id == S_SLINGL || id == S_SLINGR) { if (v > 3.5f) { kick(n, 16.f * powf(.72f, (float)std::min(tired++, 8)), .14f); lit[id == S_SLINGL ? G_SLINGL : G_SLINGR] = .14f; add(200); tell(E_SLING); progress(J_SLING); } else bounce(n, e); }
        else if (id == S_TABAC) { bounce(n, e); if (lit[G_TABAC] > 0) return; lit[G_TABAC] = .30f; if (noCig) { noCig = false; cig = 0; add(25000); tell(E_SMOKE); } else { add(1500); tell(E_TABAC); } progress(J_TABAC); }
        else if (id >= S_CHEESE && id < S_CHEESE + 3) {
            bounce(n, e); down[id - S_CHEESE] = true; add(2000); tell(E_CHEESE); progress(J_CHEESE); if (down[0] && down[1] && down[2]) { feed = true; add(5000); tell(E_CHEESES); }
        }
    }
    void flipper(int s) {
        const float d = s ? -1.f : 1.f, a = ang[s]; const V2 p = { s ? bMir(FLIP_AT.x) : FLIP_AT.x, FLIP_AT.y }, u = { d * cosf(a), sinf(a) };
        const float t = clampv((x - p.x) * u.x + (y - p.y) * u.y, 0.f, FLIP_L), cx = p.x + u.x * t, cy = p.y + u.y * t, dx = x - cx, dy = y - cy, l = hypotf(dx, dy), R = BALL_R + mixf(FLIP_R0, FLIP_R1, t / FLIP_L); if (l >= R || l < 1e-4f) return;
        const V2 n = { dx / l, dy / l }; x = cx + n.x * R; y = cy + n.y * R;
        // the baguette moves around its end, so further out it hits harder
        const float w = spin[s] * d, sx = -(y - p.y) * w, sy = (x - p.x) * w, v = (vx - sx) * n.x + (vy - sy) * n.y; if (v >= 0) return;
        tired = 0; const float k = 1 + (spin[s] ? .22f : v < -6 ? .32f : 0); vx -= k * v * n.x; vy -= k * v * n.y;
    }
    float floorAt(float px, float py) const { const float h = bHeight(px, py); return h > z + .4f ? 0 : h; }   // what is much higher is not below the ball
    void height() {                                          // up and down: it follows a slope up, and falls off an edge
        const float h = floorAt(x, y);
        if (z > h + .02f || vz < 0) { vz -= DOWN * DT; z += vz * DT; if (z > h) return; if (vz < -6) tell(E_DROP, sat(-vz / 14)); }
        z = h; vz = 0; const float slope = (bHeight(x, y + .04f) - bHeight(x, y - .04f)) / .08f; if (fabsf(slope) < 1.2f) vy -= DOWN * slope * DT;
    }
    // ---- the wireforms. Nothing can touch the ball there
    void mount(int w, float speed, float off) { wire = w; ws = 0; wv = clampv(speed, 9.f, 26.f); woff = off; st = WIRE; ramp = false; }
    void ride() {
        const BagWire& W = bWire(wire); V3 d; W.on(ws, d); wv += (GRAVITY * d.y - DOWN * d.z) * DT; wv = clampv(wv * (1 - .5f * DT), 9.f, 26.f); ws += wv * DT;
        const V3 p = W.on(ws, d); woff *= 1 - 5 * DT; x = p.x + woff; y = p.y; z = p.z; vx = d.x * wv; vy = d.y * wv; vz = 0;
        if (ws >= W.all) { st = PLAY; const float k = std::min(1.f, 11 / wv); vx *= k; vy *= k; tell(E_WIREEND); }
    }
    void roll() {   // one 960th of a second
        for (int s = 0; s < 2; s++) { const float to = flip[s] && !tilt ? FLIP_UP : FLIP_REST, was = ang[s]; ang[s] = to < was ? std::max(to, was - 17 * DT) : std::min(to, was + 11 * DT); spin[s] = (ang[s] - was) / DT; }
        if (st == WIRE) { ride(); return; }
        height(); const float y0 = y; vy += GRAVITY * DT; const float drag = 1 - .05f * DT; vx *= drag; vy *= drag; const float v = hypotf(vx, vy); if (v > FASTEST) { vx *= FASTEST / v; vy *= FASTEST / v; }
        x += vx * DT; y += vy * DT;
        if (st == LANE) { const float floor_ = PLUNGER_Y + PLUNGER_PULL * pull - BALL_R; if (!launched && y > PLUNGER_Y - BALL_R - .05f) { y = floor_; vy = 0; }   // it sits on the cork
            if (y > floor_) { y = floor_; if (vy > 0) { vy = vy > 4 ? -vy * .25f : 0; if (launched && fabsf(vy) < 1) launched = false; } } if (y < LANE_TOP - 1.7f) { st = PLAY; } }
        for (auto& q : segs) {
            if ((q.id == S_GATE && st == LANE) || z > q.top || (q.id == S_CURL && whip[q.a.x > FACE_X] > .11f)) continue; if (q.id >= S_CHEESE && q.id < S_CHEESE + 3 && down[q.id - S_CHEESE]) continue;
            const float R = q.r + BALL_R; if (x < std::min(q.a.x, q.b.x) - R || x > std::max(q.a.x, q.b.x) + R || y < std::min(q.a.y, q.b.y) - R || y > std::max(q.a.y, q.b.y) + R) continue;
            const float ex = q.b.x - q.a.x, ey = q.b.y - q.a.y, t = sat(((x - q.a.x) * ex + (y - q.a.y) * ey) / (ex * ex + ey * ey)), dx = x - q.a.x - ex * t, dy = y - q.a.y - ey * t, l = hypotf(dx, dy);
            if (l >= R || l < 1e-4f) continue; const V2 n = { dx / l, dy / l }; x = q.a.x + ex * t + n.x * R; y = q.a.y + ey * t + n.y * R; touch(q.id, n, q.bounce);
        }
        for (auto& q : knobs) { const float dx = x - q.at.x, dy = y - q.at.y, R = q.r + BALL_R, l = hypotf(dx, dy); if (l >= R || l < 1e-4f) continue; const V2 n = { dx / l, dy / l }; x = q.at.x + n.x * R; y = q.at.y + n.y * R; touch(q.id, n, q.bounce); }
        flipper(0); flipper(1);
        if (st == PLAY) places(y0);
    }
    void over(int l, int pts, int e = E_ROLL) { if (lampT[l] > 0) return; lampT[l] = .8f; add(pts); tell(e); }
    void places(float y0) {   // what the ball rolls over
        if (const float mid = (LANES_Y0 + LANES_Y1) / 2; y0 < mid && y >= mid) for (int i = 0; i < 3; i++) if (x > LANE_POST[i] && x < LANE_POST[i + 1]) {
            add(1000); progress(J_LANES); tell(E_LANE); lane[i] = true;
            if (lane[0] && lane[1] && lane[2]) { for (bool& b : lane) b = false; mult = mult == 1 ? 2 : mult == 2 ? 3 : 5; add(10000); tell(E_OUI); }
        }
        // up the left ramp is the beret, up the right one the wire. Again within ten seconds is worth more
        if (x < RAMPL_X && y > 12) ramp = vy < 0; else if (ramp && y < 9.6f) { ramp = false; meals = 0; add(3000); tell(E_DECK); progress(J_DECK); }
        if (x > RAMPR_X && x < LANE_X && y < RAMPR_TOP + .1f && y > bBack(x) && z > 1.8f && vy < 0) {
            combo = comboT > 0 ? std::min(combo + 1, 5) : 1; comboT = 10; meals = 0; add(5000 * combo); tell(E_WIRE, (float)combo); progress(J_WIRE); mount(W_BROW, -vy, x - bWire(W_BROW).p[0].x); return;
        }
        if (y0 < 30 && y >= 30) { if (x < 2.4f) over(L_OUTL, 5000); else if (x < 4.2f) over(L_INL, 1000); else if (x > bMir(2.4f) && x < LANE_X) over(L_OUTR, 5000); else if (x > bMir(4.2f) && x < LANE_X) over(L_INR, 1000); }
        if (eatPause <= 0 && !tilt && hypotf((x - MOUTH_AT.x) / .95f, (y - MOUTH_AT.y) / .7f) < 1) {
            if (hypotf(vx, vy) > 37) { eatPause = .4f; add(500); tell(E_TOOFAST); }
            else { st = EATEN; wait = 1.5f; x = MOUTH_AT.x; y = MOUTH_AT.y; vx = vy = 0; fed++; tell(E_FEED, feed ? 1.f : 0.f); add(feed ? 30000 * mult : 3000 / ++meals); feed = false; if (down[0] && down[1] && down[2]) for (bool& b : down) b = false; progress(J_FEED); }
        }
        still = hypotf(vx, vy) < 1.2f && !flip[0] && !flip[1] ? still + DT : 0; if (still > 1.6f) { still = 0; stuck++; vx = g.r(-9, 9); vy = -g.r(6, 12); }   // he sneezes
        if (y > 39.3f) {
            if (saver > 0) { place(); saver = 0; tell(E_SAVED); return; }
            tell(E_DRAIN); st = BONUS; wait = 2.6f; lastBonus = tilt ? 0 : bonus * mult; score += lastBonus; bonus = 0; mult = 1;
        }
    }
    void step(float dt) {
        clock += dt; for (float& w : whip) w = std::max(0.f, w - dt); for (float& l : lit) l = std::max(0.f, l - dt); for (float& l : lampT) l = std::max(0.f, l - dt); shook = std::max(0.f, shook - dt * .9f); eatPause -= dt; if (st == PLAY) { saver -= dt; comboT -= dt; }
        spun += dt; while (spun >= DT) {
            spun -= DT; if (st == LANE || st == PLAY || st == WIRE) roll();
            else for (int s = 0; s < 2; s++) { const float to = flip[s] && st != OVER ? FLIP_UP : FLIP_REST; ang[s] = to < ang[s] ? std::max(to, ang[s] - 17 * DT) : std::min(to, ang[s] + 11 * DT); }
        }
        if (st == EATEN && (wait -= dt) <= 0) { mount(W_EAR, 11, 0); eatPause = .7f; lit[G_MOUTH] = 0; tell(E_SPIT); }   // in at the mouth, out at the ear
        if (st == BONUS && (wait -= dt) <= 0) { if (extra > 0) { extra--; place(); } else if (--balls > 0) place(); else { st = OVER; tell(E_OVER); } }
    }
    void shift(int s) { std::rotate(lane, lane + (s ? 2 : 1), lane + 3); }   // the flippers move the letters that are lit
    bool lampOn(int i) const {
        const bool blink = fmodf(clock, .5f) < .3f; if (st == WAIT || st == OVER) return fmodf(clock * 1.6f + i * .37f, 1.f) < .4f;
        if (tilt) return false; if (i < L_CHEESE) return lane[i]; if (i < L_ARROW) return !down[i - L_CHEESE] && (want().what != J_CHEESE || blink);
        if (i < L_TABAC) return (feed || want().what == J_FEED) && fmodf(clock * 2.2f - (i - L_ARROW) * .25f + 1, 1.f) < .45f; if (i == L_TABAC) return (noCig || want().what == J_TABAC) && blink;
        if (i < L_MULT) return i - L_RANK < rank || (i - L_RANK == rank && blink); if (i < L_OUTL) return mult >= (i == L_MULT ? 2 : i == L_MULT + 1 ? 3 : 5);
        if (i == L_RAMPL) return want().what == J_DECK ? blink : !(lane[0] && lane[1]); if (i == L_RAMPR) return comboT > 0 || want().what == J_WIRE ? blink : true;
        if (i == L_AGAIN) return extra > 0 || (saver > 0 && st != BONUS && (saver > 3 || blink)); return lampT[i] > 0;
    }
};
// The ball at the plunger never leaves unless it is shot, so the lane needs no more rules. A simple player for the tests:
static void bagBot(BagGame& b, float dt, float& hold, float skill) {
    if (b.st == BagGame::LANE) { b.flip[0] = b.flip[1] = false; if (b.plungerHolds()) { b.pull += dt; if (b.pull > .66f + .34f * b.g.f()) b.letGo(); } return; }
    hold -= dt; for (int s = 0; s < 2; s++) {
        const float d = s ? -1.f : 1.f, px = s ? bMir(FLIP_AT.x) : FLIP_AT.x, t = (b.x - px) * d, line = FLIP_AT.y + t * tanf(FLIP_REST);
        const bool near_ = t > .9f && t < 3.7f && b.y > line - 1.75f && b.y < line + .3f && b.vy > -2; if (near_ && hold <= 0 && b.g.ch(skill * .5f)) { b.flip[s] = true; hold = .16f; }
    }
    if (hold <= 0) b.flip[0] = b.flip[1] = false;
}
