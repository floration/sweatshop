// desert.inc - included inside struct Game: what happens in the desert (the land itself is made in desertland.h).
// It has no edge: whoever walks out of it on one side comes back in on the other without noticing. Every time that happens the obelisk shows the next of three signs.
// Those three, in that order, have to be walked over in front of the tomb, where eight of them lie around an eye that is shut. Leaving the desert starts the obelisk over.
// Every new game draws signs of its own. When they were wrong the game says nothing, the plates only come up again.
enum { DS_TRAP, DS_DIAL, DS_DOOR, DS_LOOT }; static constexpr int DEVILS = 6, BLOWS = 26; static constexpr float SLIP0 = 0.50f, SLIP1 = 0.66f /* from this slope on the sand gives way, and from this one it takes one all the way down */, TOMB_T = 7.0f /* seconds the door takes */;
// saved
static constexpr int SIGNS = 3; /* how many the tomb wants */ int dsCode[4] = { 0, 1, 2, 3 } /* the first three of them. The fourth is from when it were four, and older games still have it in their file */; bool tombOpen = false, tombTaken = false;
// not saved
int dsLoops = 0 /* edges crossed since one came */, dsDown = 0 /* plates that are pressed, one bit each */, dsOn = -1 /* the one under the feet */, dsSeq[4] = {}, dsSteps = 0; float plateK[8] = {}, dsWait = 0, tombK = 0 /* 0 shut, 1 gone */, eyeT = 0, dsDriftX = 0, dsDriftZ = 0, stormNow = 0, stormTo = 0, stormFor = 50, slideK = 0, slidePuff = 0, plumeT = 0; vec3 sandV = { 0, 0, 0 }, trapAt = { 0, 0, 0 }, dialAt = { 0, 0, 0 }, ringAt_ = { 0, 0, 0 }, plateAt[8] = {}; bool dsSet = false, dsHere = false; Mat tombM = {}, tombInv = {};
struct Devil { vec3 p; float yaw, turn, size, age, life; }; Devil devils[DEVILS] = {}; struct Blow { vec3 p; float size, off; }; std::vector<Blow> blows;
void drawCode() { static u32 drawn = 0; LARGE_INTEGER now; QueryPerformanceCounter(&now); u32 s = ((u32)now.QuadPart + ++drawn * 40503u) * 2654435761u ^ (u32)GetTickCount64() ^ g_rng; for (int i = 0; i < 4; i++) rnd01(s); int all[8]; for (int i = 0; i < 8; i++) all[i] = i; for (int i = 0; i < 4; i++) { const int k = i + tmin(7 - i, (int)(rnd01(s) * (8 - i))); const int t = all[i]; all[i] = all[k]; all[k] = t; dsCode[i] = all[i]; } }
void resetPlates() { dsDown = dsSteps = 0; dsWait = 0; dsOn = -1; }
void clearDesert() { drawCode(); tombOpen = tombTaken = false; tombK = eyeT = 0; dsLoops = 0; resetPlates(); stormNow = stormTo = 0; stormFor = 50; }
void arriveDesert() { dsLoops = 0; resetPlates(); sandV = V(0, 0, 0); stormNow = stormTo = 0; stormFor = rnd(35, 70); dsDriftX = dsDriftZ = 0; for (auto& q : devils) q.life = 0; }
int dsSign() const { return dsCode[dsLoops % SIGNS]; }      // what the obelisk shows
void desertInit() {
    dsSet = true; using namespace dsl; tombM = tombMat(*P); for (int i = 0; i < 8; i++) plateAt[i] = buttonAt(*P, i); ringAt_ = mPt(tombM, dsl::RING); ringAt_.y = P->ground(ringAt_.x, ringAt_.z); trapAt = V(PO[OASIS].x + TRAP.x, 0, PO[OASIS].z + TRAP.z + Z0); trapAt.y = P->ground(trapAt.x, trapAt.z); dialAt = V(PO[DIAL].x, P->ground(PO[DIAL].x, PO[DIAL].z + Z0), PO[DIAL].z + Z0);
    // where sand flies off the tops: points on crests, found by looking for the edge between the long side and the steep one
    u32 s = 515; blows.clear(); for (int n = 0; n < 60000 && blows.size() < 420; n++) { const float x = -HALF + L * rnd01(s), z = Z0 - HALF + L * rnd01(s), h = P->ground(x, z); const vec3 w = windDir(); const float up = h - P->ground(x - w.x * 3, z - w.z * 3), dn = h - P->ground(x + w.x * 3, z + w.z * 3); if (up < 0.35f || dn < 1.5f || h < P->ground(x + w.x * 0.6f, z + w.z * 0.6f) || h < P->ground(x - w.x * 0.6f, z - w.z * 0.6f)) continue; bool ok = true; for (auto& q : blows) ok = ok && hypotf(q.p.x - x, q.p.z - z) > 9; if (ok) blows.push_back({ V(x, h, z), 0.7f + 0.7f * rnd01(s), 20 * rnd01(s) }); }
    LOG("desert: sand blows off %d crests, tomb at %.0f %.0f", (int)blows.size(), tombM.t.x, tombM.t.z - Z0);
}
static vec3 windDir() { return V(0.9398f, 0, 0.3417f); }      // across the larger dunes
static vec3 nearer(vec3 p, vec3 to) { p.x = to.x + shortWay(p.x - to.x); p.z = to.z + shortWay(p.z - to.z); return p; }      // the same place of the desert, where it is nearest
static float flatGap(vec3 a, vec3 b) { return hypotf(shortWay(a.x - b.x), shortWay(a.z - b.z)); }
bool inDesert() const { return !inside && isIsle(pos) == P_DESERT; }
bool onSand(vec3 p) const { return p.y < P->ground(p.x, p.z) + 0.04f; }
vec3 inTombOf(vec3 p) const { const vec3 d = p - tombM.t; return V(dot(d, tombM.x), d.y, dot(d, tombM.z)); }
// How steep the sand is under somebody, and which way is down. Measured over a step, so that the edge of a crest is not steep in itself
vec3 downhill(vec3 p, float* steep) const { const float e = 0.9f, dx = P->ground(p.x + e, p.z) - P->ground(p.x - e, p.z), dz = P->ground(p.x, p.z + e) - P->ground(p.x, p.z - e), s = hypotf(dx, dz) / (2 * e); *steep = s; return s < 1e-4f ? V(0, 0, 0) : V(-dx, 0, -dz) * (1 / hypotf(dx, dz)); }

// ------------------------------------------------------------------ walking on sand
// d: where one wants to go, v: how fast. On sand it is as fast as anywhere else, only a little slower where it goes up, and where it is too steep one slides down again
void sandWalk(vec3 d, float l, float v, float dt) {
    const bool sand = onSand(pos); float steep = 0; const vec3 down = downhill(pos, &steep); const float slip = sand ? smooth(SLIP0, SLIP1, steep) : 0; vec3 want = l > 0.12f ? norm(d) * v : V(0, 0, 0); const bool rides = biking;
    if (sand && !(rides && hover)) { const float up = -dot(want, down); if (len(want) > 0.01f) { const float grade = up / len(want) * steep; want = want * (grade > 0 ? 1 - 0.45f * tmin(grade, 0.55f) : 1 + 0.15f * tmin(-grade, 0.6f)); } const float u2 = -dot(want, down); if (u2 > 0) want += down * (u2 * slip * 0.9f); }      // what goes up is lost
    slideK = damp(slideK, slip, 8, dt); want += down * (6.2f * slip * (rides && hover ? 0.4f : 1.0f)); const float k = sand && slip > 0.1f ? 3.2f : 14.0f; sandV = sandV + (want - sandV) * (1 - expf(-k * dt)); const vec3 was = pos; const float go = len(sandV); if (go > 0.02f) { const int n = 1 + (int)(go * dt / 0.12f); for (int i = 0; i < n; i++) step(pos, sandV * (dt / n), false); } const float did = dist2(was, pos) / tmax(dt, 1e-4f); if (did < go * 0.5f) sandV = sandV * (did / tmax(go, 0.01f));
    const float legs = l > 0.12f ? tmin(did + 0.25f * v * l, v) * (1 - 0.45f * slideK) : did * (1 - slideK) * 0.5f; speed = damp(speed, legs, 12, dt); if (l <= 0.12f && speed < 0.05f) speed = 0;
    if (slideK > 0.3f && did > 1.2f && (slidePuff -= dt) < 0) { slidePuff = 0.09f; puff(pos + V(rnd(-0.2f, 0.2f), 0.08f, rnd(-0.2f, 0.2f)), V(0.93f, 0.70f, 0.46f), 2, 0.8f, 9); if (rnd() < 0.30f) play(S_SAND, 0.30f, rnd(0.55f, 0.8f)); }
}
// out at one side, in at the other: everything close by comes along, so nothing in the picture moves
void crossEdge() {
    const float H2 = DESERT_L / 2 + 2, z = pos.z - 1000.0f * P_DESERT; vec3 by = V(pos.x > H2 ? -DESERT_L : pos.x < -H2 ? DESERT_L : 0, 0, z > H2 ? -DESERT_L : z < -H2 ? DESERT_L : 0); if (by.x == 0 && by.z == 0) return;
    pos += by; look += by; camP += by; for (auto& b : bits) b.p += by; for (auto& s : trail) { s.x += by.x; s.z += by.z; } if (trailP.x < 1e8f) trailP += by; bob += by; rodTip += by; dartFrom += by; dartTo += by; dsDriftX -= by.x; dsDriftZ -= by.z; dsLoops += (by.x != 0) + (by.z != 0); target = Target();
}

// ------------------------------------------------------------------ the tomb
void pressPlate(int i) {
    dsDown |= 1 << i; play(S_WOOD, 0.5f, 0.55f); play(S_SAND, 0.4f, 0.7f); puff(plateAt[i] + V(0, 0.1f, 0), V(0.93f, 0.72f, 0.50f), 8, 0.6f, 6); if (dsSteps < SIGNS) dsSeq[dsSteps++] = i; if (dsSteps == SIGNS) dsWait = 0.9f; }
bool rightOrder() const { for (int i = 0; i < SIGNS; i++) if (dsSeq[i] != dsCode[i]) return false; return true; }
void updateTomb(float dt) {
    const bool here = inDesert(); int on_ = -1; if (here) for (int i = 0; i < 8; i++) if (dist2(pos, plateAt[i]) < dsl::BUTTON_R + 0.06f && pos.y < plateAt[i].y + 0.6f) on_ = i;
    if (on_ != dsOn) { dsOn = on_; if (on_ >= 0 && !tombOpen && dsSteps < SIGNS && !(dsDown >> on_ & 1)) pressPlate(on_); }
    if (dsWait > 0 && (dsWait -= dt) <= 0) { const bool yes = rightOrder(); dsDown = dsSteps = 0; dsWait = 0; play(S_WOOD, 0.45f, 0.45f); if (yes && !tombOpen) { tombOpen = true; eyeT = 0; play(S_CRACK, 0.7f, 0.5f); save(); } }
    for (int i = 0; i < 8; i++) plateK[i] = damp(plateK[i], dsDown >> i & 1 ? 1.0f : 0.0f, dsDown >> i & 1 ? 16.0f : 5.0f, dt); if (!tombOpen) { eyeT = tombK = 0; return; } eyeT += dt; if (eyeT < 1.3f || tombK >= 1) return;
    const float was = tombK; tombK = tmin(1.0f, tombK + dt / TOMB_T); if (!here) return; if ((int)(was * TOMB_T / 0.55f) != (int)(tombK * TOMB_T / 0.55f)) { playAt(S_THUNDER, tombM.t, 0.55f, rnd(0.42f, 0.55f)); playAt(S_CRACK, tombM.t, 0.25f, rnd(0.35f, 0.5f)); }    if (tombK >= 1) { play(S_DOOR, 0.5f, 0.5f); saveWait = tmin(saveWait, 1.0f); }
}
float rumble() const { return tombOpen && tombK > 0 && tombK < 1 && inDesert() ? smooth(45, 10, flatGap(tombM.t, pos)) * smooth(0, 0.06f, tombK) * smooth(1, 0.94f, tombK) : 0; }
void pushDesert(vec3& p, float rad, int pl) const { if (pl != P_DESERT || !dsSet || tombK > 0.90f || flatGap(p, tombM.t) > 8) return; const vec3 c = mPt(tombM, V(0, 0, -0.1f)); pushBox(p, c.x, c.z, 1.55f, 0.34f, dsl::TOMB_YAW, rad); }

// ------------------------------------------------------------------ what one can do
template<class F> void desertOffers(F offer) const {
    if (!dsSet || !inDesert()) return; offer(G_DESERT, DS_TRAP, trapAt, 2.4f, 1.0f, 0.3f, "Look at the trap door"); offer(G_DESERT, DS_DIAL, dialAt, 3.6f, 2.9f, 0.2f, "Read the sundial"); if (!tombOpen) offer(G_DESERT, DS_DOOR, mPt(tombM, V(0, 0, 0.3f)), 1.9f, 2.2f, 0.2f, "Look at the stone door"); if (tombK >= 1 && !tombTaken) offer(G_DESERT, DS_LOOT, mPt(tombM, V(0, 0, -4.9f)), 1.9f, 1.7f, 0.4f, (std::string("Take: ") + ITEM[MASK].name).c_str()); }
std::string dialSays() const { const float h = hour(); if (h < 6.0f || h > 20.0f) return "The sun is down. There is no shadow to read"; if (stormNow > 0.6f) return "Too much sand in the air for a shadow"; const int m = (int)((h * 60) / 5 + 0.5f) * 5; return "The shadow says " + clockText(m / 60.0f, true); }
void useDesert(int i) {
    turnTo(target.p); switch (i) { case DS_TRAP: toast("Locked. The lock is as big as a dinner plate"); play(S_NO); break; case DS_DIAL: toast(dialSays().c_str()); play(S_YES); break; case DS_DOOR: toast("It does not move. The eye on it is shut"); play(S_NO); break; case DS_LOOT: if (give(MASK, true)) { tombTaken = true; save(); } break; } }

// ------------------------------------------------------------------ every moment
void updateDesert(float dt) {
    if (!dsSet) return; const bool was = dsHere; dsHere = inDesert(); if (dsHere && !was) arriveDesert(); /* however one got here */ updateTomb(dt); if (!dsHere) { stormNow = 0; slideK = 0; return; } crossEdge(); if ((stormFor -= dt) < 0) { stormTo = stormTo > 0.5f ? 0.0f : rnd(0.75f, 1.0f); stormFor = stormTo > 0.5f ? rnd(30, 55) : rnd(45, 90); } stormNow += clampf(stormTo - stormNow, -dt / 9, dt / 9); plumeT += dt;
    for (auto& q : devils) { q.age += dt; if (q.age > q.life || flatGap(q.p, pos) > 190) { const float a = rnd(0, 6.283f), r = rnd(28, 120); q.p = pos + V(cosf(a) * r, 0, sinf(a) * r); q.yaw = rnd(0, 6.283f); q.turn = rnd(-0.3f, 0.3f); q.size = rnd(0.7f, 1.9f); q.age = 0; q.life = rnd(18, 45); } if (rnd() < dt * 0.5f) q.turn = rnd(-0.5f, 0.5f); q.yaw += q.turn * dt; q.p += (dirOf(q.yaw) * 2.6f + windDir() * 1.2f) * dt; q.p = nearer(q.p, pos); q.p.y = P->ground(q.p.x, q.p.z);
        const float d = dist2(q.p, pos); if (d < 2.2f * q.size && act == A_NONE && !inside) { const vec3 in_ = norm(V(q.p.x - pos.x, 0, q.p.z - pos.z)), round_ = V(-in_.z, 0, in_.x); const float k = smooth(2.2f * q.size, 0.5f, d); sandV += (round_ * 15.0f + in_ * 4.0f) * (k * dt); if (rnd() < dt * 9) { puff(pos + V(0, 0.6f, 0), V(0.93f, 0.72f, 0.50f), 2, 1.2f, 7); if (rnd() < 0.15f) play(S_SAND, 0.35f, 1.3f); } } }
}
// how far one walks up and down until everything can be reached, and where things may lie: around what stands there, and a few out in the dunes
std::vector<u8> dsReach; static constexpr int DSR = 640; static constexpr float DSS = 1.25f;
vec3 dsNode(int k) const { const float x = -DESERT_L / 2 + (k % DSR) * DSS, z = 1000.0f * P_DESERT - DESERT_L / 2 + (k / DSR) * DSS; return V(x, P->ground(x, z), z); }
int dsNodeAt(vec3 p) const { const int i = (int)floorf((p.x + DESERT_L / 2) / DSS + 0.5f), j = (int)floorf((p.z - 1000.0f * P_DESERT + DESERT_L / 2) / DSS + 0.5f); return ((j % DSR + DSR) % DSR) * DSR + (i % DSR + DSR) % DSR; }
void floodDesert(vec3 from, bool back, std::vector<u8>& r, const std::vector<u8>& no) const {      // back: from where one gets there
    r.assign(DSR * DSR, 0); std::vector<int> q(1, dsNodeAt(from)); r[q[0]] = 1; std::vector<float> h(DSR * DSR); for (int k = 0; k < DSR * DSR; k++) h[k] = dsNode(k).y; for (size_t n = 0; n < q.size(); n++) { const int k = q[n], i = k % DSR, j = k / DSR; for (int e = 0; e < 8; e++) { static const int DX[8] = { 1, -1, 0, 0, 1, 1, -1, -1 }, DY[8] = { 0, 0, 1, -1, 1, -1, 1, -1 }; const int t = ((j + DY[e] + DSR) % DSR) * DSR + (i + DX[e] + DSR) % DSR; if (r[t] || no[t]) continue; const float rise = (back ? h[k] - h[t] : h[t] - h[k]) / (DSS * (e < 4 ? 1.0f : 1.4142f)); if (rise > SLIP0 * 0.94f) continue; r[t] = 1; q.push_back(t); } } }
std::vector<u8> dsBlocked() const { std::vector<u8> no(DSR * DSR, 0); const int pl = P_DESERT; for (int k = P->rectOf[pl][0]; k < P->rectOf[pl][1]; k++) { const Rect& w = P->rect[k]; if (w.surf) continue; const float R = hypotf(w.hx, w.hz) + 0.5f; for (float z = w.z - R; z <= w.z + R; z += DSS * 0.5f) for (float x = w.x - R; x <= w.x + R; x += DSS * 0.5f) { const int n = dsNodeAt(V(x, 0, z)); const vec3 p = dsNode(n); if (inRect(w, p.x, p.z, 0.28f)) no[n] = 1; } } for (int j = -12; j <= 12; j++) for (int i = -12; i <= 12; i++) { const Pt& pd = *P->ptOf("pond", pl); const int n = dsNodeAt(V(pd.x + i * DSS, 0, pd.z + j * DSS)); if (dsNode(n).y < -0.50f) no[n] = 1; } return no; }
void surveyDesert() {
    const Pt& s = *P->ptOf("spawn", P_DESERT); const std::vector<u8> no = dsBlocked(); std::vector<u8> back; floodDesert(V(s.x, s.y, s.z), false, dsReach, no); floodDesert(V(s.x, s.y, s.z), true, back, no); int walk = 0; u32 r = 88; for (int k = 0; k < DSR * DSR; k++) { dsReach[k] &= back[k]; walk += dsReach[k]; } spots[P_DESERT].clear(); ponds[P_DESERT].clear();
    for (int k = 0; k < DSR * DSR; k++) { const vec3 p = dsNode(k); const float x = p.x, z = p.z - dsl::Z0; if (depth(p.x, p.z) > 0.45f) ponds[P_DESERT].push_back(V(p.x, 0, p.z)); if (!dsReach[k] || fabsf(x) > 338 || fabsf(z) > 338 || slopeAt(p.x, p.z) > 0.42f) continue; float d = 1e9f; for (int i = 0; i < dsl::POIS; i++) d = tmin(d, dsl::gap(x, z, i)); if (dsl::gap(x, z, dsl::DIAL) < 5 || dsl::gap(x, z, dsl::TOMB) < 16 || dsl::gap(x, z, dsl::OBELISK) < 3) continue; if (d < 42 || rnd01(r) < 0.05f) spots[P_DESERT].push_back(p); }
    LOG("size: Desert: %.0f x %.0f m without an edge, %.0f%% of it can be walked to and back. %d spots, %d in the pond", DESERT_L, DESERT_L, 100.0f * walk / (DSR * DSR), (int)spots[P_DESERT].size(), (int)ponds[P_DESERT].size()); }

// ------------------------------------------------------------------ in the picture
Mat faceMat() const { using namespace dsl; return poiMat(*P, FACE, FACE_YAW, 4.9f) * mZ(0.30f) * mX(-0.62f); }
void drawDesert(FrameDesc& f, float pulse) const {
    using namespace dsl; auto& d = f.draws; auto put = [&](int m, Mat M, float glow = 0) { const vec3 p = nearer(M.t, pos); M.t.x = p.x; M.t.z = p.z; d.push_back({ m, M, glow, 0, 0, 0 }); }; for (int m : { mFace[0], mFace[1], mCrag }) { put(m, faceMat()); d.back().fade = 1; }
    { const float y = 2.02f, lean = 0.30f / 9.72f, z = 0.80f - lean * (y - 0.68f) + 0.012f; const int s = dsSign(); for (int k = 0; k < 4; k++) { Mat S = mS(0.47f); S.y = norm(V(0, 1, -lean)) * 0.47f; put(mSign[s], poiMat(*P, OBELISK, 0.30f, -0.05f) * mY(k * PI / 2) * mT(0, y, z) * S); } }
    const float sh = rumble() * 0.018f; put(mDoor, tombM * mT(sh * sinf(time * 61), -3.95f * smooth(0, 1, tombK) * 0.5f - 3.95f * tombK * 0.5f, sh * sinf(time * 53 + 1)), target.kind == G_DESERT && target.i == DS_DOOR ? pulse * 0.3f : 0); for (int i = 0; i < 8; i++) { const float a = 2 * PI * (i + 0.5f) / 8; const Mat M = mT(plateAt[i] - V(0, 0.115f * plateK[i], 0)) * mY(TOMB_YAW + a); put(mPlate, M); put(mSign[i], M * mT(0, 0.162f, 0) * mX(-PI / 2) * mS(0.42f)); } put(mEye[tombOpen ? 1 : 0], mT(ringAt_) * mY(TOMB_YAW), tombOpen ? 0.25f * smooth(0, 0.5f, eyeT) * (tombK < 1 ? 1.0f : 0.25f) : 0);
    if (tombOpen && !tombTaken && tombK > 0.05f) { const Mat M = tombM * mT(0, 0.80f, -5.0f); put(rModel[MASK], M * standing(MASK, 0.62f, 0.70f), target.kind == G_DESERT && target.i == DS_LOOT ? pulse : 0.05f); twinkle(f, M.t + V(0, 0.4f, 0.2f), 0.6f, 2.2f, 1, 0xffe9a0); }
    if (tombOpen && tombK > 0 && tombK < 1) for (int i = 0; i < 9; i++) { /* dust that the door presses out, cloud after cloud */ const float t = fmodf(tombK * 4.5f + slHash(i, 3), 1.0f), a = (i - 4) * 0.30f, s = 0.9f + 1.7f * t, k = 1.5f *smooth(0, 0.15f, t) * smooth(1, 0.45f, t) * smooth(1, 0.92f, tombK); if (k < 0.02f) continue; Mat M = tombM * mT((i - 4) * 0.34f + sinf(a) * 1.3f * t, -0.05f, 0.35f + cosf(a) * 1.9f * t) * mY(i * 1.9f); M.x = M.x * s; M.z = M.z * s; M.y = M.y * (0.15f + 0.22f * t); f.veils.push_back({ mDevil, M, k, 0, 0, 0 }); }
    for (auto& q : devils) { const float k = smooth(0, 3, q.age) * smooth(q.life, q.life - 3, q.age); if (k > 0.01f) { Mat M = mT(q.p - V(0, 0.2f, 0)) * mS(q.size); f.veils.push_back({ mDevil, M, k * 0.9f, 0, 0, 0 }); } }
    { std::vector<std::pair<float, int>> n; for (int i = 0; i < (int)blows.size(); i++) { const float g = flatGap(blows[i].p, pos); if (g < 130) n.push_back({ g, i }); } std::sort(n.begin(), n.end()); const float yaw_ = atan2f(windDir().x, windDir().z); for (int i = 0; i < (int)n.size() && i < BLOWS; i++) { const Blow& b = blows[n[i].second]; const float gust = (0.35f + 0.65f * stormNow) * smooth(-0.3f, 0.6f, sinf(plumeT * 0.45f + b.off) + stormNow); if (gust > 0.03f) f.veils.push_back({ mBlow, mT(nearer(b.p, pos) - V(0, 0.05f, 0)) * mY(yaw_) * mS(b.size), gust * smooth(130, 95, n[i].first), 0, 0, 0 }); } }
}
// for the shaders: how far the desert has gone past (so that the pattern in the sand goes on at the edge), the storm, how thick the air is
void fillDesert(FrameDesc& f) const { if (!inDesert()) return; f.pool[0][0] = dsDriftX; f.pool[0][1] = dsDriftZ; f.pool[1][0] = stormNow; f.pool[1][1] = lerpf(0.0078f, 0.068f, smooth(0, 1, stormNow)); f.pool[1][2] = windDir().x; f.pool[1][3] = windDir().z; f.duneFar = lerpf(330, 190, smooth(0.5f, 1, stormNow)); }
