// skip.inc - included inside struct Game: things one gets better at, and the first of them: skipping stones with Skip at the beach.
// The throw is a flick with the mouse: hold the stone at the start of a chain of circles and pull it through all the small ones without leaving the big ones.

// ------------------------------------------------------------------ skills. Everything an activity needs to show up on the page is in this list
enum { SK_STONE, SKILLS }; static const int TOP_LEVEL = 10; struct SkillDef { const char *name, *line, *cols[3]; };
static const SkillDef& skillDef(int s) { static const SkillDef S[SKILLS] = { { "Stone Skipping", "Every level makes the chain longer and the perfect throw better.", { "Circles", "Flick", "Perfect throw" } } }; return S[s]; }
int skillXp[SKILLS] = {}, skillAt = 0; static int xpAt(int level) { return 30 * level * (level - 1); }      // all one needs to get to a level
int levelOf(int s) const { int l = 1; while (l < TOP_LEVEL && skillXp[s] >= xpAt(l + 1)) l++; return l; }
bool learn(int s, int xp) { const int was = levelOf(s); skillXp[s] = tmin(skillXp[s] + xp, xpAt(TOP_LEVEL)); const int is = levelOf(s); if (is == was) return false; char b[80]; snprintf(b, sizeof b, "%s: level %d", skillDef(s).name, is); toast(b, IC_STAR); play(S_NEW, 0.8f); return true; }

// ------------------------------------------------------------------ the numbers of stone skipping
static int skCircles(int level) { return 7 + level; }
static int skLo(int level) { static const int N[TOP_LEVEL] = { 10, 13, 16, 20, 24, 29, 35, 42, 50, 60 }; return N[level - 1]; }      // a perfect throw makes between this many skips
static int skHi(int level) { static const int N[TOP_LEVEL] = { 15, 19, 23, 28, 34, 41, 49, 58, 70, 88 }; return N[level - 1]; }      // and this many. 88 is the real world record
static float skSpeed(int level) { return 670.0f + 30 * level; }      // how fast the flick has to be, in units a second; the window is 720 high
static int skPrize(int level) { return 150 * level; }
static constexpr float PERFECT_CHANCE = 0.05f; int perfects = 0, skBest = 0, skWon = 0, skLost = 0; bool shownPerfect = false;
void clearSkills() { memset(skillXp, 0, sizeof skillXp); perfects = skBest = skWon = skLost = 0; skRival = -1; shownPerfect = false; }

// ------------------------------------------------------------------ where: a free lane out to sea, found when the game starts
vec3 skipPos, skStand; bool skipSet = false; static vec3 skDir() { return V(0, 0, 1); } static vec3 skSide() { return V(-1, 0, 0); }      // to the right when one looks at the sea
float shoreFrom(vec3 p) const { for (float k = 0.4f; k < 9; k += 0.1f) if (depth(p.x, p.z + k) > 0.12f) return k; return 99; }
bool laneFree(vec3 p) const { const float a = shoreFrom(p); if (a > 5) return false; for (float k = a + 0.3f; k < 90; k += 0.5f) for (float s : { -1.2f, 0.0f, 1.2f }) if (depth(p.x + s, p.z + k) < 0.05f) return false; for (auto& b : buoys[0]) if (fabsf(b.p.x - p.x) < 2.6f && b.p.z > p.z) return false; return true; }
void skipInit() {
    float best = 1e9f; for (const vec3& p : spots[0]) { if (p.x < -28 || p.x > 22 || p.z < 12 || P->field(p.x, p.z, 1) <= 0 || !freeSpot(p, 1)) continue; const float a = shoreFrom(p), sc = fabsf(a - 1.6f) * 3 + fabsf(p.x + 18) * 0.25f; /* where the path from his hut comes down */ if (sc >= best || !laneFree(p)) continue;
        vec3 q = p; float bd = 0.35f; for (const vec3& t : spots[0]) { const float d = dist2(t, p + skSide() * 1.55f); if (d < bd) { bd = d; q = t; } } if (bd >= 0.35f || !laneFree(q)) continue; best = sc; skipPos = p; skStand = q; }
    skipSet = best < 1e8f; LOG("stone skipping at %.1f %.1f, the water is %.1f m away", skipPos.x, skipPos.z, skipSet ? shoreFrom(skipPos) : 0);
}

// ------------------------------------------------------------------ one throw
enum { SKP_RIVAL, SKP_FLICK, SKP_THROW }; static constexpr float SK_WIND = 0.56f;      // until it leaves the hand
struct Flight { int n = 0; bool foul = false; std::vector<float> t, d; } fly; struct Ring { vec3 p; float t, s; }; std::vector<Ring> rings;
int skPhase = 0, skMode = 0 /* 1: against Skip */, skRival = -1, skMine = 0, skTouch = 0, skXp = 0, skPaid = 0, skLevel = 1; bool skUsed = false /* the stone for this one is thrown */, skFast = false, skUp = false, skCut = false;
void planFlight(int n, bool foul) {      // when and how far out it touches the water; the last touch is the one where it sinks
    fly = Flight{}; fly.n = n; fly.foul = foul; const float first = shoreFrom(skPhase == SKP_RIVAL ? skipPos : skStand) + (foul ? 1.2f : 2.6f); float t = foul ? 0.42f : 0.36f, d = first; fly.t.push_back(t); fly.d.push_back(d); if (!n) return; std::vector<float> w; float sw = 0, st = 0; for (int k = 0; k < n; k++) { const float x = powf(1 - 0.88f * k / n, 1.3f); w.push_back(x); sw += x; st += sqrtf(x) + 0.12f; }
    const float D = foul ? 1.2f : tmin(9 + 0.85f * n, 74.0f), T = foul ? 0.4f : tmin(0.8f + 0.2f * n, 9.5f); for (float x : w) { t += (sqrtf(x) + 0.12f) / st * T; d += x / sw * D; fly.t.push_back(t); fly.d.push_back(d); }
}
vec3 skFrom() const { return skPhase == SKP_RIVAL ? skipPos : skStand; } vec3 skAlong(float d) const { const vec3 a = skFrom(); const float e = fly.foul ? 0.75f : 0.0f; return V(a.x, 0, a.z) + dirOf(-e) * d; }
vec3 stoneAt(float t) const {      // t: since it left the hand
    const float W0 = -0.33f; const vec3 h = skFrom() + skDir() * 0.62f + skSide() * 0.42f + V(0, 0.62f, 0); if (fly.t.empty() || t <= 0) return h; if (t < fly.t[0]) { const float k = t / fly.t[0]; vec3 q = mix(h, skAlong(fly.d[0]), k); q.y = lerpf(h.y, W0, k) + (fly.foul ? 1.1f : 0.25f) * 4 * k * (1 - k); return q; }
    for (size_t i = 1; i < fly.t.size(); i++) if (t < fly.t[i]) { const float l = fly.t[i] - fly.t[i - 1], k = (t - fly.t[i - 1]) / l; vec3 q = skAlong(lerpf(fly.d[i - 1], fly.d[i], k)); q.y = W0 + tmin(0.65f, 0.05f + 1.9f * l * l * 2) * 4 * k * (1 - k); return q; } vec3 q = skAlong(fly.d.back() + tmin(0.4f, 0.8f * (t - fly.t.back()))); q.y = W0 - 1.3f * (t - fly.t.back()); return q;
}
// how many skips a flick makes. An ordinary stone flies about half as far
int skipsFor(int hits, int of, float speed, bool foul, bool smoothStone) const {
    if (foul) return rndi(2); const int L = skLevel; const float pw = clampf(speed / skSpeed(L), 0, 1); int n; if (hits == of && pw >= 1) n = skLo(L) + rndi(skHi(L) - skLo(L) + 1); else n = (int)((skLo(L) - 1) * powf((float)hits / of, 1.4f) * (0.30f + 0.70f * pw)); return smoothStone ? n : (n + 1) / 2;
}
int stoneSlot() const { for (int i = 0; i < (int)bag.size(); i++) if (bag[i] == RIVERSTONE) return i; return -1; }
bool startSkip(int mode) {
    if (mode ? perfects < 1 : stoneSlot() < 0) { play(S_NO); return false; } skMode = mode; skLevel = levelOf(SK_STONE); biking = false; pos = skStand; yaw = 0; speed = 0; setAct(A_SKIP); menu = M_NONE; skTouch = 0; skFast = false; skCut = true; rings.clear(); cy = PI; play(S_YES);
    if (mode) { if (skRival < 0 || skUsed) skUsed = false, skRival = skLo(skLevel) / 2 + rndi(skLo(skLevel) - skLo(skLevel) / 2); /* stays the same until the stone is thrown */ skPhase = SKP_RIVAL; planFlight(skRival, false); } else { skPhase = SKP_FLICK; newChain(); } return true;
}
void endSkip() { setAct(A_NONE); menu = M_NONE; rings.clear(); look = pos + V(0, 1.15f, 0); play(S_MOVE); }      // away before the flick: the stone is still there
void updateSkip(const In& in, float dt) {
    for (auto& r : rings) r.t += dt; if (skPhase == SKP_FLICK) return; if (in.act || in.use) skFast = true; if (skFast) at += dt * 2.5f; const float t = at - SK_WIND; if (!hit && at > SK_WIND - 0.08f) { hit = true; play(S_SWING, 0.9f, 1.3f); }
    while (skTouch < (int)fly.t.size() && t >= fly.t[skTouch]) { const vec3 p = skAlong(fly.d[skTouch]); const bool last = skTouch == fly.n; if (rings.size() > 40) rings.erase(rings.begin()); rings.push_back({ V(p.x, -0.33f, p.z), 0, last ? 1.5f : 1.0f }); puff(V(p.x, -0.28f, p.z), V(0.92f, 0.98f, 1.0f), last ? 16 : 6, last ? 1.9f : 1.1f, last ? 6.0f : 4.0f); if (last) play(S_PLOP, 0.9f, fly.foul ? 0.6f : 0.8f); else { play(S_NIBBLE, 0.8f, tmin(2.4f, 0.75f + 0.045f * skTouch)); play(S_PLOP, 0.22f, 1.9f); } skTouch++; }
    if (t < fly.t.back() + 1.25f) return; if (skPhase == SKP_RIVAL) { skPhase = SKP_FLICK; skCut = true; newChain(); return; }
    skMine = fly.n; const bool won = skMode && skMine >= skRival; skBest = tmax(skBest, skMine); skPaid = 0; if (skMode) { if (won) { skWon++; skPaid = skPrize(skLevel); setMoney(skPaid); play(S_COIN); } else skLost++; } skXp = skMode ? 30 + 2 * skMine + (won ? 40 : 0) : 4 + skMine; skUp = learn(SK_STONE, skXp); play(won ? S_FOUND : S_YES, 0.8f); setAct(A_NONE); menu = M_SKIPPED; look = pos + V(0, 1.15f, 0); save();
}

// ------------------------------------------------------------------ the flick
struct P2 { float x, y; }; std::vector<P2> chain, line_; std::vector<u8> got; float flR = 46, flr = 16, flT = 0, flEnd = 0, flSpeed = 0, flX = 0, flY = 0, flTurn = 0; bool flOn = false, flAway = false, flFoul = false, flDone = false, flShort = false; int flReach = 0, flHits = 0;
static void chainFor(int level, u32 seed_, std::vector<P2>& c, float& R, float& r) {      // the stone's place first, then the circles; always to the right, around the middle of the window
    const int n = skCircles(level); R = 53.0f - 1.7f * level; r = 19.0f - 0.75f * level; const float step_ = R * 1.46f, f = 0.55f + 0.075f * level + 0.15f * rnd01(seed_), ph = rnd01(seed_) * 2 * PI, A = 0.75f + 0.035f * level;
    for (float amp = A;; amp *= 0.9f) { c.assign(1, { 0, 0 }); for (int k = 0; k < n; k++) { const float a = amp * sinf(2 * PI * f * (k + 0.5f) / n + ph); c.push_back({ c.back().x + cosf(a) * step_, c.back().y + sinf(a) * step_ }); } float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f; for (auto& p : c) { x0 = tmin(x0, p.x); x1 = tmax(x1, p.x); y0 = tmin(y0, p.y); y1 = tmax(y1, p.y); } if (y1 - y0 > 390 && amp > 0.1f) continue; for (auto& p : c) { p.x -= (x0 + x1) / 2; p.y -= (y0 + y1) / 2; } return; }
}
void newChain() { chainFor(skLevel, (u32)(rnd() * 1e9f) + 1, chain, flR, flr); menu = M_FLICK; resetFlick(); holdWas = true; }
void resetFlick() { got.assign(chain.size(), 0); line_.clear(); flOn = flAway = flFoul = flDone = flShort = false; flReach = flHits = 0; flT = flEnd = flSpeed = 0; flX = chain[0].x; flY = chain[0].y; }
float chainLong() const { return (chain.size() - 1) * flR * 1.46f - flR; }      // from the edge of the first circle to the middle of the last one
void flickEnd(bool foul) { flDone = true; flEnd = 0; flFoul = foul; flHits = 0; for (u8 g : got) flHits += g; const bool all = flReach == (int)chain.size() - 1; flShort = !all && !foul; flSpeed = all ? chainLong() / tmax(flT, 0.001f) : skSpeed(skLevel) * 0.5f; play(foul ? S_SNAP : perfectFlick() ? S_FOUND : S_PICK, 0.9f); }
bool perfectFlick() const { return flDone && !flFoul && flHits == (int)chain.size() - 1 && flSpeed >= skSpeed(skLevel); }
// the pointer went from where it was to x, y in dt seconds; everything on the way counts, however fast it was
void flickTo(float x, float y, float dt) {
    if (!flOn || flDone) return; const float ox = flX, oy = flY, way = hypotf(x - ox, y - oy); const int n = 1 + (int)(way / 2), N = (int)chain.size() - 1; for (int i = 1; i <= n && !flDone; i++) {
        flX = lerpf(ox, x, i / (float)n); flY = lerpf(oy, y, i / (float)n); bool in_ = false; for (int k = 0; k <= N; k++) { const float d = hypotf(flX - chain[k].x, flY - chain[k].y); if (d > flR) continue; in_ = true; if (k == flReach + 1) flReach = k; if (k && k <= flReach && d < flr && !got[k]) { got[k] = 1; play(S_MOVE, 0.7f, 0.9f + 0.07f * k); } }
        if (hypotf(flX - chain[0].x, flY - chain[0].y) > flR) flAway = true; if (flAway) flT += dt / n; if (!in_) { flickEnd(true); break; }
        if (flReach == N) { const float ax = chain[N].x - chain[N - 1].x, ay = chain[N].y - chain[N - 1].y; if (got[N] || (flX - chain[N].x) * ax + (flY - chain[N].y) * ay > 0) flickEnd(false); } } line_.push_back({ flX, flY });
}
void letFly() {      // the flick is done, the stone is gone
    const bool smooth_ = skMode == 1; if (smooth_) { perfects = tmax(0, perfects - 1); skUsed = true; } else if (stoneSlot() >= 0) bag.erase(bag.begin() + stoneSlot()); const int n = skipsFor(flHits, (int)chain.size() - 1, flSpeed, flFoul, smooth_); skPhase = SKP_THROW; planFlight(n, flFoul); skTouch = 0; skFast = false; skCut = true; setAct(A_SKIP); menu = M_NONE;
}
void flicking(const In& in) {
    const float cx = scrW / 2, cy_ = 372; if (flDone) { if ((flEnd += frameT) > 0.95f) { letFly(); return; } } else if (in.pad && !in.moved) { if (flOn) flickTo(flX + in.mx * 1500 * frameT, flY - in.my * 1500 * frameT, frameT); if (in.hold && !holdWas) flOn = true; }
    else { const float x = in.px - cx, y = in.py - cy_; if (!flOn && in.hold && !holdWas && hypotf(x - chain[0].x, y - chain[0].y) < flR) { flOn = true; flX = x; flY = y; play(S_PICK, 0.6f); } else flickTo(x, y, frameT); }
    if (flOn && !flDone && !in.hold) { if (flAway) flickEnd(false); else resetFlick(); } holdWas = in.hold;
    // the chain: first all the edges, then all the insides, so the circles melt into one shape
    const int N = (int)chain.size() - 1; const float R = flR; auto disc = [&](float x, float y, float r_, Col c, int kind = 0) { ui.box(cx + x - r_, cy_ + y - r_, 2 * r_, 2 * r_, r_, c, kind); }; const u32 edge_ = flFoul ? REDB : perfectFlick() ? GOLDB : SKYB; for (auto& c : chain) disc(c.x + 1, c.y + 6, R + 8, col(0x12303f, 0.22f)); for (auto& c : chain) disc(c.x, c.y, R + 5, col(edge_)); for (auto& c : chain) disc(c.x, c.y, R, col(PANEL)); for (auto& c : chain) disc(c.x, c.y, R - 1, col(0xb7dcec, 0.75f), 5);
    for (int k = 1; k <= N; k++) { const P2& c = chain[k]; const bool miss = flDone && !got[k]; disc(c.x, c.y, flr, col(got[k] ? GREENB : miss ? 0xe7b1ab : 0xcfe6f0)); disc(c.x, c.y, flr, col(got[k] ? 0x3a9155 : miss ? REDB : SKYB), 5); }
    for (size_t i = 1; i < line_.size(); i++) ui.line(cx + line_[i - 1].x, cy_ + line_[i - 1].y, cx + line_[i].x, cy_ + line_[i].y, 6, col(flFoul ? REDB : INK, 0.30f + 0.4f * i / line_.size())); disc(chain[0].x, chain[0].y, R * 0.80f, col(SOFT)); flTurn += (flOn ? 9.0f : 0.0f) * frameT; const float s = R * (flOn ? 0.74f : 0.78f + 0.03f * sinf(time * 4)); ui.stone(cx + flX, cy_ + flY, s, flTurn, skMode == 1);
    char b[120]; const char* top = flFoul ? "Out of the chain!" : perfectFlick() ? "Perfect flick!" : flShort ? "Let go too early" : flDone && flHits == N ? "All of them, but too slow" : flDone ? (snprintf(b, sizeof b, "%d of %d circles", flHits, N), b) : "Hold the stone, then flick it through every small circle"; const float w = ui.f->width(top, 24) + 60; ui.pill(cx - w / 2, 34, w, 52, flFoul ? REDB : perfectFlick() ? GOLDB : PANEL); ui.text(top, cx, 68, 24, col(flFoul || perfectFlick() ? 0xffffff : INK), 0.5f, 0.04f);
    char q[120]; if (skMode) snprintf(q, sizeof q, "Skip threw %d. Level %d, a perfect flick makes %d to %d", skRival, skLevel, skLo(skLevel), skHi(skLevel)); else snprintf(q, sizeof q, "Practice with an ordinary stone, it flies half as far. Level %d", skLevel); ui.over(q, cx, 116, 19); if (flDone && !flFoul && !flShort) { snprintf(q, sizeof q, "Speed %d%%", (int)(100 * flSpeed / skSpeed(skLevel))); ui.over(q, cx, 640, 26); } else if (!flDone) ui.over(in.pad ? "Hold A and pull with the left stick. Be quick, and stay inside the big circles" : "Hold the mouse button and be quick. Leaving the big circles ruins the throw. Esc to put the stone away", cx, 690, 18);
}

// ------------------------------------------------------------------ what it looks like in the world
Pose skipPose(float t) const {      // sidearm, low over the water
    Pose idle_; idle_.openR = true; Pose bk, fw; bk.twist = -0.95f; bk.shR = -0.55f; bk.elR = 0.95f; bk.shL = 0.75f; bk.elL = 0.5f; bk.lean = 0.12f; bk.hipR = -0.05f; bk.kneeR = 0.35f; bk.hipL = 0.45f; bk.kneeL = 0.40f; bk.out = 0.50f; bk.look = 0.35f; fw.twist = 0.75f; fw.shR = 1.05f; fw.elR = 0.12f; fw.shL = -0.55f; fw.elL = 0.6f; fw.lean = 0.36f; fw.hipR = -0.42f; fw.kneeR = 0.30f; fw.ankR = 0.35f; fw.hipL = 0.62f; fw.kneeL = 0.62f; fw.out = 0.58f; fw.look = 0;
    Pose p = mix(mix(idle_, bk, smooth(0, 0.32f, t)), fw, smooth(0.40f, 0.62f, t)); p = mix(p, idle_, smooth(1.25f, 1.9f, t)); p.openR = true;
    float low = 9; for (int k = 0; k < 2; k++) { const float hip = k ? p.hipL : p.hipR, knee = k ? p.kneeL : p.kneeR, a = (k ? p.ankL : p.ankR) - hip + knee; for (float piv : { 0.14f, -0.06f }) low = tmin(low, HIP_Y - THIGH_L * cosf(hip) - SHIN_L * cosf(hip - knee) - (ANKLE_Y * cosf(a) + piv * sinf(a))); } p.down = tmax(0.0f, low);     /* the lower foot stands on the ground */ return p;
}
bool skThrows(bool me) const { return act == A_SKIP && skPhase == (me ? SKP_THROW : SKP_RIVAL); }
int mStone[2] = {}; void skipDraw(std::vector<DrawCmd>& d, float pulse) const {
    Pose p; p.elR = p.elL = 0.35f; p.openR = true; p.nod = 0.02f * sinf(time * 1.4f); float ya = 0; const float dd = dist2(skipPos, pos); if (skThrows(false)) p = skipPose(at); else if (act == A_SKIP || menu == M_SKIPPED) { ya = skPhase == SKP_THROW ? 0 : -0.5f; p.look = -0.5f; } else { const float w = wrapAngle(angOf(pos - skipPos)), k = smooth(5.0f, 3.5f, dd), t = clampf(w, -2.2f, 2.2f); ya = t * k; p.look = clampf(w - t, -0.7f, 0.7f) * k; }
    const Mat M = mT(skipPos) * mY(ya); const People::Hands h = people.draw(d, 8, M, p, target.kind == G_SKIPPER ? pulse * 0.3f : 0); const float t = at - SK_WIND; if (skThrows(false) && t < 0) d.push_back({ mStone[1], mT(mPt(h.r, V(-PALM.x + 0.03f, PALM.y - 0.02f, 0))) * mZ(1.2f), 0, 0, 0, 0 });
    if ((skThrows(false) || skThrows(true)) && t >= 0 && t < fly.t.back() + 0.25f) d.push_back({ mStone[skMode], mT(stoneAt(t)) * mX(0.22f) * mY(time * 22) * mS(1.8f), 0.05f, 0, 0, 0 });
}
void skipCam(float dt) {
    const float t = at - SK_WIND; const vec3 w = skFrom(); vec3 c, l; float k = 5; if (skPhase == SKP_FLICK || t < 0.02f) { c = w - skDir() * 4.3f + skSide() * 1.3f + V(0, 1.9f, 0); l = w + skDir() * 3.0f + V(0, 0.55f, 0); } else { const vec3 s = stoneAt(tmin(t, fly.t.back())); c = V(s.x, 0, s.z) - skDir() * 5.6f + skSide() * 1.0f + V(0, 1.75f, 0); l = V(s.x, -0.1f, s.z) + skDir() * 1.2f; k = 7; }
    if (skCut || dt <= 0) { camP = c; look = l; skCut = false; } else { camP = V(damp(camP.x, c.x, k, dt), damp(camP.y, c.y, k, dt), damp(camP.z, c.z, k, dt)); look = V(damp(look.x, l.x, k + 3, dt), damp(look.y, l.y, k, dt), damp(look.z, l.z, k + 3, dt)); } camP.y = tmax(camP.y, tmax(P->ground(camP.x, camP.z), -0.35f) + 0.5f); lens = 0.36f; aimAt(look); focusNow = tmax(3.0f, dot((t < 0 || skPhase == SKP_FLICK ? w : stoneAt(tmin(t, fly.t.back()))) - camP, ff));
}
void ringsUi() {      // the circles on the water
    for (auto& r : rings) { const float a = smooth(1.9f, 0.3f, r.t); if (a <= 0) continue; for (int j = 0; j < 2; j++) { const float rad = (0.15f + 0.75f * r.t - 0.28f * j) * r.s; if (rad < 0.05f) continue; float x0, y0, x1, y1; bool ok = project(r.p + V(rad, 0, 0), x0, y0); for (int i = 1; i <= 24; i++) { const float q = i * PI / 12; const bool k = project(r.p + V(cosf(q) * rad, 0, sinf(q) * rad), x1, y1); if (ok && k) ui.line(x0, y0, x1, y1, 2.0f, col(0xffffff, 0.75f * a)); x0 = x1; y0 = y1; ok = k; } } }
}
void skipHud() {
    const int n = tmin(skTouch, fly.n); const bool sunk = skTouch > fly.n; const float t = at - SK_WIND, k = skTouch && t < fly.t.back() + 0.2f ? 1 + 0.18f * smooth(0.12f, 0.0f, t - fly.t[skTouch - 1]) : 1; char b[80]; ui.over(skPhase == SKP_RIVAL ? "Skip throws" : "Your throw", scrW / 2, 60, 26); if (skTouch) { snprintf(b, sizeof b, "%d", n); ui.over(b, scrW / 2, 170, 100 * k); }
    if (sunk) ui.over(fly.foul ? "Ruined" : skPhase == SKP_THROW && n >= skLo(skLevel) && skMode ? "What a throw!" : n == 1 ? "skip" : "skips", scrW / 2, 206, 28); if (skMode && skPhase == SKP_THROW) { snprintf(b, sizeof b, "Skip threw %d", skRival); ui.over(b, scrW / 2, 236 + (sunk ? 10.0f : -30.0f), 19); } if (!skFast) ui.over(isPad ? "A to speed it up" : "Click to speed it up", scrW / 2, 690, 17, 0.5f, 0.85f);
}

// ------------------------------------------------------------------ the menus
void xpBar(int s, float x, float y, float w) { const int l = levelOf(s), a = xpAt(l), b_ = xpAt(l + 1); const float k = l == TOP_LEVEL ? 1.0f : (skillXp[s] - a) / (float)(b_ - a); ui.box(x, y, w, 20, 10, col(SOFT)); if (k > 0.01f) ui.box(x, y, tmax(20.0f, w * k), 20, 10, col(l == TOP_LEVEL ? GOLDB : GREENB), 4); char b[48]; if (l == TOP_LEVEL) snprintf(b, sizeof b, "Top level"); else snprintf(b, sizeof b, "%d of %d to level %d", skillXp[s] - a, b_ - a, l + 1); ui.text(b, x + w, y + 38, 15, col(INK2), 1); }
void skipperMenu() {
    const float w = 640, h = 474, x = scrW / 2 - w / 2, y = 360 - h / 2; ui.panel(x, y, w, h, 28); ui.text("Skip", x + 32, y + 50, 28, col(INK), 0, 0.04f); if (closer(x + w - 58, y + 18)) return; const int L = levelOf(SK_STONE), n = stoneSlot() < 0 ? 0 : (int)std::count(bag.begin(), bag.end(), (int)RIVERSTONE); char b[120];
    ui.box(x + 24, y + 72, w - 48, 92, 20, col(0xe9f4fa)); ui.para(perfects ? "Now that is a stone. Put it up against me and we will see who gets further. I keep the stone, you keep the prize if you win." : "Bring me a perfect river stone, flat and smooth all around. One in twenty is like that. Then we throw for money.", x + 46, y + 103, w - 92, 19, col(INK));
    ui.stone(x + 66, y + 212, 30, 0.3f, true); snprintf(b, sizeof b, perfects == 1 ? "%d perfect river stone" : "%d perfect river stones", perfects); ui.text(b, x + 110, y + 219, 19, col(INK), 0, 0.03f); ui.stone(x + 366, y + 212, 26, 0.9f, false); snprintf(b, sizeof b, n == 1 ? "%d ordinary one" : "%d ordinary ones", n); ui.text(b, x + 406, y + 219, 19, col(INK), 0, 0.03f);
    snprintf(b, sizeof b, "Throw against Skip for $%d", skPrize(L)); if (ui.button(5600, b, x + 32, y + 262, w - 64, 56, GREENB, perfects > 0, 20)) { startSkip(1); return; } if (ui.button(5601, "Practice with an ordinary stone", x + 32, y + 330, w - 64, 52, SKYB, n > 0, 18)) { startSkip(0); return; } if (ui.button(5602, "Skills", x + 32, y + 394, 190, 48, GOLDB)) { menu = M_SKILLS; skillAt = SK_STONE; play(S_YES); return; } snprintf(b, sizeof b, "Level %d. Won %d, lost %d, best throw %d", L, skWon, skLost, skBest); ui.text(b, x + w - 34, y + 425, 17, col(INK2), 1);
}
void skippedMenu() {
    const float w = 600, h = 452, x = scrW / 2 - w / 2, y = 360 - h / 2; ui.panel(x, y, w, h, 28); char b[120]; const bool won = skMode && skMine >= skRival; ui.text(!skMode ? "Practice throw" : won ? "You win!" : "Skip wins", x + w / 2, y + 56, 32, col(won ? GREENB : INK), 0.5f, 0.05f);
    snprintf(b, sizeof b, "%d", skMine); ui.text(b, x + (skMode ? w * 0.30f : w * 0.5f), y + 156, 84, col(INK), 0.5f, 0.04f); ui.text("your skips", x + (skMode ? w * 0.30f : w * 0.5f), y + 186, 18, col(INK2), 0.5f); if (skMode) { snprintf(b, sizeof b, "%d", skRival); ui.text(b, x + w * 0.70f, y + 156, 84, col(INK2), 0.5f, 0.04f); ui.text("Skip", x + w * 0.70f, y + 186, 18, col(INK2), 0.5f); }
    snprintf(b, sizeof b, flFoul ? "The stone left the chain and went sideways" : flShort ? "Let go after %d of %d circles" : "%d of %d circles, speed %d%%", flHits, (int)chain.size() - 1, (int)(100 * flSpeed / skSpeed(skLevel))); ui.text(b, x + w / 2, y + 228, 18, col(INK), 0.5f, 0.02f); if (skPaid) snprintf(b, sizeof b, "Prize $%d, experience +%d", skPaid, skXp); else snprintf(b, sizeof b, "Experience +%d", skXp); ui.text(b, x + w / 2, y + 258, 19, col(GOLDB), 0.5f, 0.05f);
    snprintf(b, sizeof b, skUp ? "Level %d reached!" : "Stone Skipping, level %d", levelOf(SK_STONE)); ui.text(b, x + 40, y + 304, 18, col(skUp ? GREENB : INK), 0, 0.04f); xpBar(SK_STONE, x + 40, y + 316, w - 80); const bool can = skMode ? perfects > 0 : stoneSlot() >= 0; if (ui.button(5611, can ? "Once more" : skMode ? "No perfect stone left" : "No stone left", x + 40, y + 380, 252, 50, SKYB, can, 17)) { startSkip(skMode); return; } if (ui.button(5610, "Done", x + w - 292, y + 380, 252, 50, GREENB)) close();
}
void skillsMenu() {      // on the left what one can get good at, on the right its levels
    const float w = 1010, h = 590, x = scrW / 2 - w / 2, y = 360 - h / 2; ui.panel(x, y, w, h, 28); ui.text("Skills", x + 32, y + 50, 28, col(INK), 0, 0.04f); if (closer(x + w - 58, y + 18)) return; char b[120];
    for (int s = 0; s < SKILLS; s++) { const float cy_ = y + 78 + s * 138, cw = 330; if (ui.zone(5620 + s, x + 28, cy_, cw, 126)) { skillAt = s; play(S_MOVE); } ui.box(x + 28, cy_, cw, 126, 20, col(skillAt == s ? 0xe1f3fb : 0xffffff)); ui.box(x + 28, cy_, cw, 126, 20, col(SOFT), 5); if (s == SK_STONE) ui.stone(x + 70, cy_ + 40, 27, 0.35f, true); ui.text(skillDef(s).name, x + 112, cy_ + 34, 20, col(INK), 0, 0.04f); snprintf(b, sizeof b, "Level %d", levelOf(s)); ui.text(b, x + 112, cy_ + 58, 17, col(GREENB), 0, 0.05f); xpBar(s, x + 48, cy_ + 76, cw - 40); if (ui.on(5620 + s)) ui.frame(x + 28, cy_, cw, 126, 20); }
    { const float ty = y + 78 + SKILLS * 138 + 26; ui.text("Records", x + 32, ty, 19, col(INK), 0, 0.04f); const int V_[4] = { skBest, skWon, skLost, perfects }; static const char* N_[4] = { "Best throw", "Won against Skip", "Lost against Skip", "Perfect river stones" }; for (int i = 0; i < 4; i++) { ui.text(N_[i], x + 32, ty + 34 + i * 30, 17, col(INK2)); snprintf(b, sizeof b, "%d", V_[i]); ui.text(b, x + 354, ty + 34 + i * 30, 17, col(INK), 1, 0.04f); } }
    const SkillDef& S = skillDef(skillAt); const float rx = x + 390, rw = w - 390 - 32; ui.para(S.line, rx, y + 98, rw, 18, col(INK)); static const float C[3] = { 20, 150, 280 }; ui.text("Level", rx + C[0], y + 138, 15, col(INK2)); ui.text(S.cols[0], rx + C[1], y + 138, 15, col(INK2)); ui.text(S.cols[1], rx + C[2], y + 138, 15, col(INK2)); ui.text(S.cols[2], rx + rw - 20, y + 138, 15, col(INK2), 1); const int L = levelOf(skillAt);
    for (int l = 1; l <= TOP_LEVEL; l++) { const float ry = y + 150 + (l - 1) * 41.5f; const bool now = l == L; ui.box(rx, ry, rw, 37, 12, col(now ? GREENB : l < L ? 0xe4f3e8 : 0xf0f5f8), now ? 4 : 0); const Col c = col(now ? 0xffffff : l < L ? INK : INK2); snprintf(b, sizeof b, "%d", l); ui.text(b, rx + C[0], ry + 25, 18, c, 0, 0.05f); snprintf(b, sizeof b, "%d", skCircles(l)); ui.text(b, rx + C[1], ry + 25, 18, c); snprintf(b, sizeof b, "%s", l < 4 ? "quick" : l < 8 ? "quicker" : "very quick"); ui.text(b, rx + C[2], ry + 25, 18, c); snprintf(b, sizeof b, "%d to %d skips", skLo(l), skHi(l)); ui.text(b, rx + rw - 20, ry + 25, 18, c, 1, 0.03f); }
}
