// game.h - one job at a time: keys become moves, moves become motion. The rules are in sim.h; nothing here can change them.
// A step is decided at once and then shown. Everything in it moves together, on the clock and not on frames.
#pragma once
#include "levels.h"
#include "rooms.h"
#include "ui.h"
#include "audio.h"

enum { ST_TITLE, ST_PLAY, ST_ROOM };   // ST_ROOM: the test room, which has rules of its own (room.h, roomview.h)
enum { C_SLIDE = 100, C_WHEEL_UP = 110, C_WHEEL_DOWN = 111, C_SWAP = 120 };   // C_SLIDE + direction
struct Pose { float x, z, y; float lx, lz, lh, ang; float g; float dip, held; };   // the man; the ladder's blue end, height and direction; g: grip from the blue end

struct Game {
    Renderer* r = 0; Audio* a = 0; FrameIn fi; UI ui; Input in; bool quit = false, wantFull = false, isFull = false; int st = ST_TITLE; bool menu = false; char savePath[600] = "";
    float yawM[2] = {}, walkM[2] = {}, duckM[2] = {}, holdM[2] = {}, sawUp = 0, sawTurn = 0, weldGlow = 0; int workLad = 0;   // of each man: where he faces, his stride, how low he ducks, how far his hands are up. workLad: the ladder's number before a machine got it
    Board b; St cur, prev, start; Goal goal; int lad = 0; float T1 = 1, n1 = 1; float gateH[MAXT] = {}, padH[MAXT] = {}; struct Later { float t; int id; float g, pan; }; std::vector<Later> later;   // lad: the ladder you have or had. T1: how long the step is, in tiles you could have walked; n1: how many you did
    const Level* L = 0; int lv = 0, steps = 0, par = 0, mv = 0; std::vector<St> hist; std::vector<int> hsteps; std::vector<int> queue; double time = 0; float animT = 1, dur = .16f; bool refused = false, moved = false; Info last; float badT = 9; int turned = 0; bool walkRep = false; float heldT = 0, undoT = 0;
    bool won = false; float wonT = 0; bool wonFx = false; float wob = 0, wobV = 0, fade = 0; int hints = 1; int bestOf[NLV] = {};   /* 0: not done yet */ int drag = 0; Info iCW, iCCW; bool okCW = false, okCCW = false; int prop = -1; vec3 propAt = { 0, 0, 0 }; bool propHouse = false;
    struct Puff { vec3 p, v; float t, s; bool wet = false; u32 c = 0; }; std::vector<Puff> puff; Rng rn; float shot = 0; vec3 shotEye = { 0, 0, 0 }, shotAt = { 0, 0, 0 }; M44 vp; float camAsp = 0; int camLv = -1; vec3 camEye = { 0, 0, 0 }, camAt = { 0, 0, 0 }; float camD[4] = {}, camS[4] = {}, slideIn = 0;

    void play(int id, float g = .5f, float rate = 1, float pan = 0) { if (a) a->play(id, g, rate, pan); }
    void init(Renderer* R, Audio* A) { r = R; a = A; rn.s = 77; load(0); readSave(); if (a) a->vol = vol; }
    float vol = .7f;
    // what a job took until it worked for the first time: every step, also the ones taken back or lost to a restart; how often you started over; the time. Nothing is counted after that
    int toil[NLV] = {}, again[NLV] = {}; float spent[NLV] = {}, idle = 0; bool firstWin = false;
    float ratio(int i) const { return LV[i].par ? toil[i] / (float)LV[i].par : 0; }
    void readSave() { FILE* f = savePath[0] ? fopen(savePath, "r") : 0; if (!f) return; int v = 0, l = 0; unsigned long long old = 0; if (fscanf(f, "longladder %d %llu %f %d %d", &v, &old, &vol, &hints, &l) == 5) { for (int i = 0; i < NLV; i++) if (fscanf(f, "%d", &bestOf[i]) != 1) bestOf[i] = 0; if (v < 2) bestOf[9] = 0;   /* job 10 is another board since then */ if (v < 4) for (int i : REMADE) bestOf[i] = 0; char word[16] = ""; if (v >= 5 && fscanf(f, "%15s", word) == 1 && !strcmp(word, "until")) { int i, n, k; float t; while (fscanf(f, "%d %d %d %f", &i, &n, &k, &t) == 4) if (i >= 0 && i < NLV) { toil[i] = n; again[i] = k; spent[i] = t; } } if (v >= 5) { unsigned fo = 0; int q = 0, k; if ((!strcmp(word, "rooms") || (fscanf(f, "%15s", word) == 1 && !strcmp(word, "rooms"))) && fscanf(f, "%u %d", &fo, &q) == 2) { rFound = fo; if (q > 0 && q < NROOM) rIdx = q; for (int i = 0; i < NROOM && fscanf(f, "%d", &k) == 1; i++) rBest[i] = k; if (fscanf(f, " keys %d", &k) == 1) rTank = k != 0; rUnl = fscanf(f, " open %d", &k) == 1 ? tmax(1, tmin(k, NPROTO)) : 0; if (v < 7) { memset(rBest, 0, sizeof rBest); rIdx = 0; } /* before 7 they were other rooms, in 7 the ones that come after the first 19 now */ if (v == 7) { for (int i = NROOM - 1; i >= 2; i--) rBest[i] = i >= 2 + NOLD ? rBest[i - NOLD] : 0; if (rIdx > 1) rIdx = tmin(rIdx + NOLD, NROOM - 1); } if (!rUnl) { rUnl = 1; for (int i = 0; i < NROOM; i++) if (rBest[i] && numOf(i) >= 0) rUnl = tmin(NPROTO, tmax(rUnl, numOf(i) + 2)); }   /* a save from before there were locks */ if (v < 9) memset(rBest, 0, sizeof rBest);   /* since 9 they all have more floor and other step counts. What was open stays open */ } } load(l >= 0 && l < NLV ? l : 0); } fclose(f); vol = clampf(vol, 0, 1); }
    void save() { FILE* f = savePath[0] ? fopen(savePath, "w") : 0; if (!f) return; fprintf(f, "longladder 9 0 %.2f %d %d\n", vol, hints, lv); for (int i = 0; i < NLV; i++) fprintf(f, "%d ", bestOf[i]); fprintf(f, "\nuntil\n"); for (int i = 0; i < NLV; i++) if (toil[i]) fprintf(f, "%d %d %d %.0f\n", i, toil[i], again[i], spent[i]); fprintf(f, "rooms %u %d", rFound, rIdx); for (int i = 0; i < NROOM; i++) fprintf(f, " %d", rBest[i]); fprintf(f, "\nkeys %d\nopen %d\n", (int)rTank, rUnl); fclose(f); }
    void load(int i) {
        lv = i; L = &LV[i]; if (!::load(*L, b, start, goal)) fatal("Job %d can't be read", i + 1); cur = prev = start; lad = cur.held ? cur.held - 1 : 0; hist.clear(); hsteps.clear(); queue.clear(); later.clear(); steps = 0; idle = 0; won = wonFx = firstWin = false; wonT = 0; animT = dur; T1 = n1 = 1; last = Info(); badT = 9; refused = false; puff.clear(); wob = wobV = 0; par = L->par; fade = 1; sawUp = weldGlow = 0; for (int w = 0; w < 2; w++) walkM[w] = duckM[w] = holdM[w] = 0; yawM[0] = faceOf(cur); holdM[0] = 1; if (cur.p2 != NOBODY) yawM[1] = atan2f((float)(b.x(cur.p) - b.x(cur.p2)), (float)(b.y(cur.p) - b.y(cur.p2)));
        propHouse = L->py == 0; propAt = V((float)L->px, propHouse ? 2.62f : 1.005f, (float)L->py); machines(9, false); look();
    }
    float angOf(const St& s, int a) const { return (s.ax[a] ? PI / 2 : 0) + (s.red[a] ? 0 : PI); }
    float faceOf(const St& s) const { return PI / 2 - angOf(s, lad); }
    bool working() const { return !refused && animT < dur && !last.job.empty(); }   // it is on its way down onto a saw or a welder and still in one piece, or still two
    const St& shown() const { return working() ? last.mid : cur; }
    int shownLad() const { return working() ? workLad : lad; }
    void myLadder() { if (cur.held) lad = cur.held - 1; else { const int k = cur.lying(b, cur.p); if (k >= 0) lad = k; else if (lad >= cur.nl) lad = 0; } }
    void look() { St o; okCW = stepSim(b, cur, MV_CW, o, &iCW); okCCW = stepSim(b, cur, MV_CCW, o, &iCCW); }
    // gates and plates follow the rules a moment later. A gate comes up only when the step is over, so it never cuts through anything
    void machines(float dt, bool sound = true) {
        const Now N(b, cur, 0); bool move = false, press1 = false; for (int i = 0; i < b.w * b.h; i++) {
            if (b.t[i] == T_GATE) { float want = N.kind(cur, i) == T_FLOOR ? 0.f : 1.f; if (want > gateH[i] && animT < dur) continue; if (fabsf(want - gateH[i]) > .98f) move = true; gateH[i] += clampf(want - gateH[i], -dt * 7, dt * 7); }
            else if (b.ch[i]) { float want = cur.p == i || cur.p2 == i || cur.block(b, i) >= 0 || cur.lying(b, i) >= 0 ? 1.f : 0.f; if (want && animT < dur * .5f) continue; if (fabsf(want - padH[i]) > .98f) press1 = true; padH[i] += clampf(want - padH[i], -dt * 9, dt * 9); }
        } if (sound && move) play(S_GATE, .45f); if (sound && press1) play(S_PLATE, .4f);
    }
    Pose poseOf(const St& s, int a) const {
        const int E = tmax(1, (int)s.len[a]) - 1; Pose p; p.x = (float)b.x(s.p); p.z = (float)b.y(s.p); p.y = s.lying(b, s.p) >= 0 ? .07f : b.ch[s.p] && b.t[s.p] == T_FLOOR ? .025f : 0; int k = s.on(b, a, s.p), t = s.red[a] ? s.tile(b, a, 0) : s.tile(b, a, E); p.lx = (float)b.x(t); p.lz = (float)b.y(t); p.lh = s.inHand(a) ? .92f : .036f; p.ang = angOf(s, a); p.g = k < 0 ? 0 : (float)(s.red[a] ? k : E - k); p.dip = 0; p.held = s.held ? 1.f : 0.f; return p;
    }
    static float ease(float t) { return t * t * (3 - 2 * t); }
    static float speedOf(const Seg& g) { return g.d > 1 ? 1.7f : 1.f; }
    float clock() const { return animT >= dur ? T1 : animT / dur * T1; }   // how far into the step, in tiles
    // where a block is right now; y below 0 while it goes under. False: it lies at the bottom and is part of the ground
    bool blockAt(int k, vec3& at, float& lid) const {
        const float u = clock(); at = V((float)b.x(prev.c[k]), 0, (float)b.y(prev.c[k])); lid = -1; const bool still = refused || animT >= dur; if (still) at = V((float)b.x(cur.c[k]), 0, (float)b.y(cur.c[k])); bool sank = still ? cur.sunk >> k & 1 : prev.sunk >> k & 1; if (sank) { lid = 0; return false; } if (still) return true;
        for (const Seg& g : last.seg) { if (g.k != k || u < g.t0) continue; const float sp = speedOf(g), f0 = clampf((u - g.t0) * sp / g.d, 0, 1), f = mv < 4 ? f0 : ease(f0); at = mixv(V((float)b.x(g.from), 0, (float)b.y(g.from)), V((float)b.x(g.to), 0, (float)b.y(g.to)), f); if (g.sank) { float s = clampf((u - g.t0 - g.d / sp) / .9f, 0, 1); at.y = -1.25f * s * s; if (s > .6f) lid = -.30f * (1 - s) / .4f; } } return true;
    }
    Pose now() const {
        Pose p = poseOf(prev, shownLad()), q = poseOf(shown(), shownLad()); float t = refused ? clampf(animT / dur, 0, 1) : clampf(clock() / n1, 0, 1); if (refused) {   // lean into it and spring back
            float s = sinf(PI * t); if (mv < 4) { q.x += DX[mv] * .07f * s; q.z += DY[mv] * .07f * s; q.lx += DX[mv] * .07f * s; q.lz += DY[mv] * .07f * s; if (!cur.held) { q.lx = p.lx; q.lz = p.lz; } } else if (mv < 6 && cur.held) { float d = (mv == MV_SLIDE_POS ? .08f : -.08f) * s; q.lx += cur.ax[lad] ? 0 : d; q.lz += cur.ax[lad] ? d : 0; q.dip = .3f * s; } else if (mv < 8 && cur.held) { q.ang += (mv == MV_CW ? .13f : -.13f) * s; q.lx = q.x - cosf(q.ang) * q.g; q.lz = q.z - sinf(q.ang) * q.g; } return q;
        }
        if (t >= 1) return q; float e = mv < 4 ? t : ease(t); Pose o; o.x = lerpf(p.x, q.x, e); o.z = lerpf(p.z, q.z, e); o.y = lerpf(p.y, q.y, e); o.held = lerpf(p.held, q.held, e); o.g = lerpf(p.g, q.g, e); o.dip = 0; float da = wrapAngle(q.ang - p.ang); o.ang = p.ang + da * e; o.lx = lerpf(p.lx, q.lx, e); o.lz = lerpf(p.lz, q.lz, e); o.lh = lerpf(p.lh, q.lh, e);
        if (mv >= 6 && mv < 8) { o.lx = o.x - cosf(o.ang) * o.g; o.lz = o.z - sinf(o.ang) * o.g; } if (mv == MV_SLIDE_POS || mv == MV_SLIDE_NEG) o.dip = tmin(1.0f, sinf(PI * t) * 1.5f);
        if (mv == MV_LADDER && last.passed) { o.lh = .92f + .10f * sinf(PI * t); return o; } if (mv == MV_LADDER) { float u = cur.held ? 1 - t : t; o.lh = u < .35f ? lerpf(.92f, 1.34f, ease(u / .35f)) : lerpf(1.34f, .036f, powf((u - .35f) / .65f, 1.8f)); o.y += .20f * sinf(PI * clampf((u - .25f) / .75f, 0, 1)); } return o;
    }
    // ---- moves
    int slideOf(int d) const { const bool red = cur.red[lad] != 0; if (!cur.ax[lad]) return d == MV_RIGHT ? MV_SLIDE_POS : d == MV_LEFT ? MV_SLIDE_NEG : (d == MV_UP) == red ? MV_SLIDE_POS : MV_SLIDE_NEG; return d == MV_DOWN ? MV_SLIDE_POS : d == MV_UP ? MV_SLIDE_NEG : (d == MV_RIGHT) == red ? MV_SLIDE_POS : MV_SLIDE_NEG; }
    void sparks(int i, bool down, u32 c, float at, int n) { for (int j = 0; j < n; j++) { const float s = (j & 1 ? .24f : -.24f) + rn.f(-.03f, .03f), x = b.x(i) + (down ? s : .5f), z = b.y(i) + (down ? .5f : s); puff.push_back({ V(x, .05f, z), V(rn.f(-.9f, .9f), rn.f(.5f, 1.9f), rn.f(-.9f, .9f)), -at - rn.f(0, .10f), rn.f(.035f, .085f), true, c }); } }
    bool act(int c) {
        if (c == C_SWAP) { mv = MV_SWAP; T1 = n1 = 1; dur = .07f; animT = 0; refused = false; badT = 9; last = Info(); if (cur.p2 != NOBODY) { cur = cur.swapped(); myLadder(); wob = wobV = 0; play(S_CLICK, .35f, cur.who ? 1.25f : 1); } prev = cur; look(); return true; }
        int m = c; if (c >= C_WHEEL_UP) m = (c == C_WHEEL_UP) == (cur.red[lad] != 0) ? MV_SLIDE_POS : MV_SLIDE_NEG; else if (c >= C_SLIDE) m = slideOf(c - C_SLIDE); St o; Info I; bool ok = stepSim(b, cur, m, o, &I); mv = m; last = I; prev = cur; animT = 0; T1 = n1 = 1; float px = (b.x(cur.p) - b.w * .5f) / b.w;
        if (!ok) { refused = true; dur = .17f; badT = 0; if (cur.held && (I.why == WHY_WALL || I.why == WHY_CRATE || I.why == WHY_MATE)) { bool red = redHit(I); play(S_CLONK, .55f, red ? 1.22f : .86f, px); wobV += red ? .9f : -.9f; } else play(S_NO, .4f, 1, px); return false; }
        refused = false; badT = 9; hist.push_back(cur); hsteps.push_back(steps); if (cur.held) workLad = cur.held - 1; cur = o; if (o.held || !I.job.empty()) myLadder(); steps++; idle = 0; if (!bestOf[lv]) toil[lv]++; dur = m < 4 ? .155f : m < 6 ? .19f : m < 8 ? .27f : .34f; look();
        for (const Job& j : I.job) { later.push_back({ dur * (j.weld ? .85f : .55f), j.weld ? S_WELD : S_SAW, .5f, px }); sparks(j.i, j.down, j.weld ? HEX(0xbfe8ff) : HEX(0xffc247), dur * .80f, j.weld ? 26 : 34); }
        n1 = (float)I.n; T1 = n1; for (const Seg& g : I.seg) T1 = tmax(T1, g.t0 + g.d / speedOf(g) + (g.sank ? .9f : 0)); dur *= 1 + (T1 - 1) * .62f; const float unit = dur / T1; if (I.n > 1) play(S_ICE, .30f, rn.f(.95f, 1.05f), px);
        for (const Seg& g : I.seg) if (g.sank) { const float at = (g.t0 + g.d / speedOf(g) + .15f) * unit; later.push_back({ at, S_SPLASH, .55f, px }); const int len = b.bl[g.k], st1 = b.bax[g.k] ? b.w : 1; for (int j = 0; j < 9 * len; j++) { int i = g.to + (j % len) * st1; puff.push_back({ V(b.x(i) + rn.f(-.45f, .45f), .05f, b.y(i) + rn.f(-.45f, .45f)), V(rn.f(-.5f, .5f), rn.f(.5f, 1.3f), rn.f(-.5f, .5f)), -at, rn.f(.14f, .34f), true }); } }
        if (m < 4) { play(steps & 1 ? S_STEP : S_STEP2, .28f, rn.f(.95f, 1.05f), px); if (cur.held) wobV += (steps & 1 ? .16f : -.12f); } else if (m < 6) play(S_SLIDE, .32f, rn.f(.95f, 1.05f), px); else if (m < 8) play(S_SWING, .40f, 1, px); else play(I.passed ? S_HAND : cur.held ? S_UP : S_DOWN, .5f, 1, px);
        if (!I.seg.empty()) { play(S_CRATE, .5f, rn.f(.92f, 1.08f), px); for (const Seg& g : I.seg) { int i = g.to; if (g.sank || b.t[i] != T_FLOOR) continue; for (int j = 0; j < 5; j++) puff.push_back({ V(b.x(i) + rn.f(-.4f, .4f), .06f, b.y(i) + rn.f(-.4f, .4f)), V(rn.f(-.3f, .3f), rn.f(.2f, .5f), rn.f(-.3f, .3f)), 0, rn.f(.25f, .45f) }); } }
        if (m == MV_LADDER && !cur.held) for (int j = 0; j < 12; j++) { int i = cur.tile(b, lad, j % tmax(1, (int)cur.len[lad])); if (b.t[i] == T_FLOOR) puff.push_back({ V(b.x(i) + rn.f(-.4f, .4f), .06f, b.y(i) + rn.f(-.4f, .4f)), V(rn.f(-.4f, .4f), rn.f(.2f, .4f), rn.f(-.4f, .4f)), -.16f, rn.f(.2f, .4f) }); }
        if (solved(b, cur, goal)) { won = true; wonT = 0; firstWin = !bestOf[lv]; if (!bestOf[lv] || steps < bestOf[lv]) bestOf[lv] = steps; save(); } return true;
    }
    // which half of the ladder ran into it, as seen from the grip
    bool redHit(const Info& I) const { if (I.bad.empty()) return true; float ca = cosf(angOf(cur, lad)), sa = sinf(angOf(cur, lad)), best = 0; for (int i : I.bad) { float d = (b.x(i) - b.x(cur.p)) * ca + (b.y(i) - b.y(cur.p)) * sa; if (fabsf(d) > fabsf(best)) best = d; } return best >= 0; }
    void undo() { if (hist.empty() || won) return; cur = prev = hist.back(); T1 = n1 = 1; later.clear(); last = Info(); myLadder(); steps = hsteps.back(); hist.pop_back(); hsteps.pop_back(); animT = dur; refused = false; badT = 9; queue.clear(); look(); play(S_CLICK, .25f, .8f); }
    void restart() { if (won || !steps) return; if (!bestOf[lv]) again[lv]++; hist.push_back(cur); hsteps.push_back(steps); cur = prev = start; T1 = n1 = 1; later.clear(); last = Info(); myLadder(); steps = 0; animT = dur; refused = false; badT = 9; queue.clear(); look(); play(S_CLICK, .35f, .6f); }   // can be undone too
    bool lastJob() const { return ORD.pos[lv] == NLV - 1; }
    void next() { const bool end = lastJob(); load(end ? ORD.id[0] : ORD.id[ORD.pos[lv] + 1]); if (end) menu = true; save(); }
    int dirHeld() const { static const int K[4][2] = { { 'D', VK_RIGHT }, { 'S', VK_DOWN }, { 'A', VK_LEFT }, { 'W', VK_UP } }; for (int d = 0; d < 4; d++) if (in.key[K[d][0]] || in.key[K[d][1]]) return d; return -1; }
    void control(float dt) {
        static const int K[4][2] = { { 'D', VK_RIGHT }, { 'S', VK_DOWN }, { 'A', VK_LEFT }, { 'W', VK_UP } }; const bool sh = in.key[VK_SHIFT]; auto add = [&](int c) { if (queue.size() < 2) queue.push_back(c); };
        for (int d = 0; d < 4; d++) if (in.hit[K[d][0]] || in.hit[K[d][1]]) { add(sh ? C_SLIDE + d : d); heldT = 0; } if (in.hit['Q']) add(MV_CCW); if (in.hit['E']) add(MV_CW); if (in.hit[VK_SPACE]) add(MV_LADDER); if (in.hit[VK_TAB] && cur.p2 != NOBODY) add(C_SWAP); for (int w = in.wheel; w > 0; w--) add(C_WHEEL_UP); for (int w = in.wheel; w < 0; w++) add(C_WHEEL_DOWN);
        if (in.hit['T']) { hints = !hints; save(); play(S_CLICK, .3f); } if (in.hit['R']) restart(); if (in.hit['Z'] || in.hit[VK_BACK]) { undo(); undoT = -.35f; } else if (in.key['Z'] || in.key[VK_BACK]) { undoT += dt; while (undoT > .07f) { undoT -= .07f; undo(); } }
        int d = dirHeld(); heldT = d >= 0 ? heldT + dt : 0; animT += dt; for (int guard = 0; guard < 4 && animT >= dur && !won; guard++) { float spare = animT - dur; int c = -1; if (!queue.empty()) { c = queue[0]; queue.erase(queue.begin()); } else if (d >= 0 && heldT > (sh ? .30f : .17f) && !refused) c = sh ? C_SLIDE + d : d; if (c < 0) { animT = dur; break; } act(c); animT = tmin(spare, dur * .5f); }
    }
    // ---- one frame
    void update(float dt, float W, float H) {
        time += dt; fi.clear(); fi.W = W / (H / 720); fi.H = 720; const float S = H / 720; Input raw = in; in.mx /= S; in.my /= S; ui.begin(&fi.ui, &r->font, &in, fi.W, S); badT += dt; fade = tmax(0.0f, fade - dt * 3.2f); slideIn += dt;
        auto done = [&]() { if (ui.clicked) play(S_CLICK, .4f); in.mx = raw.mx; in.my = raw.my; memset(in.hit, 0, sizeof in.hit); in.lh = false; in.wheel = 0; }; if (st == ST_ROOM) { roomFrame(dt, W, H); fi.tilt = 0; fi.fade = fade * fade; done(); return; }
        if (in.hit[VK_ESCAPE]) { if (st == ST_PLAY) { menu = !menu; play(S_CLICK, .4f); queue.clear(); save(); } }
        // two minutes without a step don't count as thinking any more
        const bool active = st == ST_PLAY && !menu; idle += dt; if (active && !won && !bestOf[lv] && idle < 120) spent[lv] += dt; if (active && !won) control(dt); else animT = tmin(dur, animT + dt);
        machines(dt); for (size_t i = 0; i < later.size();) { later[i].t -= dt; if (later[i].t <= 0) { play(later[i].id, later[i].g, rn.f(.94f, 1.06f), later[i].pan); later.erase(later.begin() + i); } else i++; }
        if (won && animT >= dur) { wonT += dt; if (!wonFx) { wonFx = true; play(S_WIN, .5f); } if (wonT > .35f && wonT - dt <= .35f) play(L->prop == 0 ? S_LAMP : L->prop == 1 ? S_MEOW : S_CLOTH, .4f); if (active && wonT > .9f && (in.hit[VK_RETURN] || in.hit[VK_SPACE])) { play(S_CLICK, .4f); next(); } }
        // small motion that belongs to no rule
        { float left = dt; while (left > 0) { float h = tmin(left, .004f); left -= h; wobV += (-wob * 260 - wobV * 9) * h; wob += wobV * h; } } const int me = cur.who; for (int w = 0; w < 2; w++) { float& ph = walkM[w]; if (w == me && animT < dur && mv < 4 && !refused) ph += dt / dur * PI; else ph += (roundf(ph / PI) * PI - ph) * tmin(1.0f, dt * 14); }
        for (int w = 0; w < 2; w++) { const int at = w == me ? cur.p : cur.p2, his = w == me ? cur.held : cur.held2, other = w == me ? cur.held2 : cur.held; const float low = at != NOBODY && !his && other && cur.on(b, other - 1, at) >= 0 ? 1.f : 0.f; duckM[w] += (low - duckM[w]) * (1 - expf(-dt * 22)); if (w != me) holdM[w] += ((his ? 1.f : 0.f) - holdM[w]) * (1 - expf(-dt * 16)); }
        { const bool wk = working(); bool cut = false, weld = false; for (const Job& j : last.job) (j.weld ? weld : cut) = true; sawUp += ((wk && cut ? 1.f : 0.f) - sawUp) * (1 - expf(-dt * (wk ? 16 : 5))); sawTurn += dt * (.35f + 34 * sawUp); weldGlow += ((wk && weld ? 1.f : 0.f) - weldGlow) * (1 - expf(-dt * (wk ? 14 : 4))); }
        float& yaw = yawM[me]; float want = cur.held ? PI / 2 - now().ang : mv < 4 && moved ? atan2f((float)DX[mv], (float)DY[mv]) : yaw; moved = !hist.empty(); if (cur.held && mv >= 6 && mv < 8 && animT < dur) yaw = want; else yaw += wrapAngle(want - yaw) * (1 - expf(-dt * 20)); for (size_t i = 0; i < puff.size();) { Puff& p = puff[i]; p.t += dt; if (p.t > 0) { p.p = p.p + p.v * dt; if (p.wet) p.v.y -= 5 * dt; } if (p.t > .5f) { puff[i] = puff.back(); puff.pop_back(); } else i++; }
        camera(dt, W, H); draw(); screens(); fi.tilt = st == ST_TITLE ? 0 : menu ? 1.f : 0; fi.fade = fade * fade; done();
    }
#include "draw.h"
#include "roomview.h"
#include "screens.h"
};
