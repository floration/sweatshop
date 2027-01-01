// sea.inc - included inside struct Game: ships that sail along the horizon and the buoys near the shore. Only for the eye. The models are in tools\ships.py
struct Vessel { int model; float radius, speed, start, scale; };      // goes round the place at that distance: far enough out that it looks like a straight line. speed below zero: the other way
static constexpr int VESSELS = 9, BUOYS = 3; int mShip[5] = {}, mWake[5] = {}, mBuoy[BUOYS] = {}; struct Buoy { int kind; vec3 p; float yaw; }; std::vector<Buoy> buoys[PLACES];
static const Vessel& vessel(int i) { static const Vessel S[VESSELS] = { { 0, 352, 3.0f, 0.3f, 2.5f }, { 1, 378, -3.6f, 2.0f, 2.6f }, { 2, 344, 2.4f, 3.7f, 2.4f }, { 0, 392, -2.6f, 5.2f, 2.6f }, { 2, 364, -2.2f, 0.9f, 2.4f }, { 3, 338, 2.0f, 5.6f, 2.6f }, { 4, 150, 1.9f, 0.2f, 1.2f }, { 4, 160, -1.7f, 2.6f, 1.2f }, { 3, 170, 1.8f, 4.4f, 1.2f } }; return S[i]; }
static vec3 seaMiddle(int pl) { return pl <= P_ISLE ? V(55, 0, -20) : V(0, 0, pl * 1000.0f); }
static bool shipsAt(int pl) { return hasSea(pl) && pl != P_SWAMP; }      // people made those, and the swamp is left alone
Mat shipMat(int i, int pl) const {
    const Vessel& s = vessel(i); const vec3 m = seaMiddle(pl); const float a = s.start + pl * 1.3f + time * s.speed / s.radius, side_ = s.speed < 0 ? -1.0f : 1.0f, sea = 0.5f + tmin(wind, 1.6f), big = s.model < 3 ? 0.35f : 1.0f;
    const vec3 p = m + V(cosf(a) * s.radius, 0, sinf(a) * s.radius), go = V(-sinf(a) * side_, 0, cosf(a) * side_); const float lean = s.model == 4 ? 0.13f : s.model == 2 ? 0.05f : 0;      // the wind lays the sails over
    return mT(p.x, -0.35f + 0.09f * sea * big * sinf(time * 0.9f + i * 1.7f), p.z) * mY(angOf(go)) * mZ(lean + 0.035f * sea * big * sinf(time * 0.8f + i)) * mX(0.022f * sea * big * sinf(time * 1.05f + i * 2.3f)) * mS(s.scale);
}
Mat buoyMat(const Buoy& b) const { const float ph = b.p.x * 0.7f + b.p.z * 0.9f, k = (0.45f + tmin(wind, 1.6f)) * (b.kind == 2 ? 1.3f : 1.0f); return mT(b.p.x, -0.35f + 0.055f * k * sinf(time * 1.5f + ph), b.p.z) * mX(0.09f * k * sinf(time * 1.25f + ph * 1.3f)) * mZ(0.10f * k * sinf(time * 1.05f + ph)) * mY(b.yaw); }
// from the middle of the land outward until the water is that deep
vec3 offshore(vec3 from, float ang, float deep, float further) const { const vec3 d = dirOf(ang); const float most = 115.0f; float r = 5; while (r < most && depth(from.x + d.x * r, from.z + d.z * r) < deep) r += 0.25f; for (float q = r + 0.25f; q < (from.z > 500 ? most : 60); q += 0.25f) if (P->ground(from.x + d.x * q, from.z + d.z * q) > -0.35f) { r = q; while (r < most && depth(from.x + d.x * r, from.z + d.z * r) < deep) r += 0.25f; q = r; } return from + d * (r + further); }
void seaInit() {
    static const char* S[5] = { "ship0", "ship1", "ship2", "ship3", "ship4" }; static const char* W[5] = { "wake0", "wake1", "wake2", "wake3", "wake4" }; for (int i = 0; i < 5; i++) { mShip[i] = P->model(S[i]); mWake[i] = P->model(W[i]); } mBuoy[0] = P->model("buoyred"); mBuoy[1] = P->model("buoygreen"); mBuoy[2] = P->model("buoysmall"); for (auto& b : buoys) b.clear();
    auto put = [&](int pl, int kind, vec3 p) { for (int r : { RIDE_MOTOR, RIDE_PLANE }) for (int q : { P_TOWN + 0, P_ISLE + 0 }) { const int at_ = pl <= P_ISLE ? q : pl; if (const Pt* e = ridePt(r, at_)) if (hypotf(e->x - p.x, e->z - p.z) < 5.5f) return; } buoys[pl].push_back({ kind, V(p.x, -0.35f, p.z), p.x * 1.7f + p.z }); };
    // the town: a gate of two on the way to the island, some along the shore, and a row of small ones off the south beach where one could swim
    const Pt &a = P->pt("boat1"), &b = P->pt("boat2"); const float mx = lerpf(a.x, b.x, 0.42f), mz = lerpf(a.z, b.z, 0.42f); put(0, 0, V(mx, 0, mz - 3.4f)); put(0, 1, V(mx + 0.6f, 0, mz + 5.8f));
    int n = 0; for (float g : { 0.62f, 2.35f, 3.35f, -1.45f, -0.55f }) put(0, n++ & 1, offshore(V(0, 0, 0), g, 1.5f, 2.5f)); for (int i = 0; i < 9; i++) if (i != 3 && i != 4 /* Brook throws through here */) put(0, 2, offshore(V(0, 0, 0), -0.34f + 0.085f * i, 1.0f, 1.2f + 0.5f * sinf(i * 0.8f)));
    put(1, 1, offshore(V(128, 0, 8), 0.7f, 1.5f, 2.5f)); put(1, 0, offshore(V(128, 0, 8), 2.4f, 1.5f, 2.5f)); buoys[1].insert(buoys[1].end(), buoys[0].begin(), buoys[0].end()); buoys[0] = buoys[1];
    for (int pl = P_DESERT; pl < PLACES; pl++) if (shipsAt(pl)) { n = 0; for (float g : { 0.25f, 0.55f, 1.9f, 3.3f, 4.7f }) put(pl, n++ & 1, offshore(V(0, 0, pl * 1000.0f), g, 1.4f, 2.0f)); }
}
void drawSea(FrameDesc& f, int pl) const {
    if (!shipsAt(pl)) return; auto& d = f.draws; const float night = f.air.misc[2];
    for (int i = 0; i < VESSELS; i++) {
        const Vessel& s = vessel(i); const Mat M = shipMat(i, pl); const bool sails = s.model == 2 || s.model == 4;      // light comes through the sails
        d.push_back({ mShip[s.model], M, sails ? 0.36f * (1 - 0.8f * tmax(night, f.air.sunC[3])) : 0.0f, 0, 0, 2 }); d.push_back({ mWake[s.model], mT(M.t.x, -0.35f, M.t.z) * mY(atan2f(M.z.x, M.z.z)) * mS(s.scale), 0, 0, 0, 2 });      // 2: scenery, so the windows shine at night
    }
    for (auto& b : buoys[pl]) {
        const Mat M = buoyMat(b); d.push_back({ mBuoy[b.kind], M, 0, 0, 0, 2 }); if (b.kind == 2 || tmax(night, f.air.sunC[3]) < 0.4f || f.glints.size() >= 160) continue;
        const float t = fmodf(time + b.p.x * 0.31f, 3.2f), k = smooth(0, 0.12f, t) * smooth(0.75f, 0.45f, t); if (k < 0.02f) continue; Glint g; g.p = mPt(M, V(0, 1.80f, 0)); g.size = 0.62f * k; g.turn = 0.4f; g.r = b.kind ? 0.25f : 1.0f; g.g = b.kind ? 1.0f : 0.22f; g.b = b.kind ? 0.45f : 0.16f; g.k = 1; g.frame = 1; f.glints.push_back(g);      // every one blinks in its own time
    }
}
