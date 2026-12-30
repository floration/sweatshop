// finds.inc - part of World (world.h): the hidden rings. One on each way down, never two in a row: some are straight ahead, for some he has to turn
// the moment he leaves the edge, some take all the glide he has, and some are inside things. The things are built here too: a ridge with
// a saddle, a canyon, a rock arch, a gap between two towers, a lane through the trees.
// Every place is tried before it is used: a flight there from the edge, over the ground and the trees as they are drawn, with height to spare,
// and out again on the other side. What fails is taken back and another place is tried.

static constexpr float FST = 6;                          // the ways there are kept every so many meters out
float span() const { return tall ? 1.0f : 0.62f; }       // on the short mountains everything is closer together
static constexpr float LANE = 14.5f;                     // no trunk closer than this to the middle of a way in
std::vector<Find> finds; std::vector<Feature> feats; std::vector<Rock> rocks; mutable Tree rockT; mutable bool lastRock = false;

static float along(const std::vector<float>& v, float a) { float x = clampf(a / FST, 0, (float)v.size() - 1.001f); int i = (int)x; return lerpf(v[i], v[i + 1], x - i); }
static float leanAt(const std::vector<float>& v, float a) { return (along(v, a + 6) - along(v, a - 6)) / 12; }

// how much of a thing there is at a place, and what it does to the ground there
float carve(const Feature& f, float a, float b, float h, float* rock = 0) const {
    if (rock) *rock = 0; float da = a - f.a, db = b - f.b; if (fabsf(da) > f.reach || fabsf(db) > f.reach) return h; u32 s = L->seed + 300 + (int)f.a; float keep = smooth(3, 26, offPath(a, b)); if (keep <= 0) return h;
    if (f.kind == FK_CANYON) {
        float z = da / span(), k = smooth(-250, -150, z) * (1 - smooth(120, 200, z)) * keep; if (k <= 0) return h; float m = leanAt(f.way, a), d = fabsf(b - along(f.way, a)) / sqrtf(1 + m * m) + 7 * (vnoise(a / 24, b / 24, s) - 0.5f) * smooth(10, 24, fabsf(b - along(f.way, a)));
        float in = 1 - smooth(f.gap, f.gap + 20, d), lift = smooth(f.gap + 6, f.gap + 24, d) * (1 - smooth(f.gap + 34, f.gap + 80, d)); if (rock) *rock = k * tmax(lift, in > 0.02f && in < 0.98f ? 1.0f : 0.0f); return h + k * (-f.deep * in + f.top * lift * (0.55f + 0.9f * vnoise(a / 31, b / 31, s + 1))); }
    float u = da * f.ca + db * f.cb, v = -da * f.cb + db * f.ca, w = fabsf(v); if (w > f.len || fabsf(u) > f.wide * 1.7f) return h;
    float side1 = (1 - smooth(f.len * 0.55f, f.len, w)) * keep, uu = fabsf(u + f.wide * 0.35f * (vnoise(v / 27, 4.5f, s + 2) - 0.5f)), m = (1 - smooth(f.wide * 0.18f, f.wide * (0.75f + 0.6f * vnoise(v / 19, 9.5f, s + 3)), uu)) * side1;
    float shoulder = smooth(f.gap, f.gap + (f.kind == FK_RIDGE ? 40 : 7), w), crest = lerpf(f.floor, f.top + (f.top - f.floor + 14) * 0.55f * (vnoise(v / 23, 2.5f, s + 4) - 0.45f) * smooth(f.gap + 6, f.gap + 40, w), shoulder);
    if (f.kind != FK_RIDGE && w < f.gap + 7) { h = lerpf(h, tmin(h, f.floor), 1 - smooth(f.wide, f.wide * 1.7f, fabsf(u))); }      // the floor of a gap is level with the way in
    if (rock) *rock = m; return crest > h ? lerpf(h, crest, m) : h; }
float carved(float a, float b, float h) const { for (const Feature& f : feats) h = carve(f, a, b, h); return h; }
float rockiness(float a, float b) const { float t = 0, r; for (const Feature& f : feats) { carve(f, a, b, 0, &r); t = tmax(t, r); } return t; }
void press(const Feature& f) {   // into the grid everything stands on
    int nx = (int)gA.size(); for (int j = 0; j < (int)gB.size(); j++) { if (fabsf(gB[j] - f.b) > f.reach) continue; for (int i = 0; i < nx; i++) { float a = gA[i] + gR[j]; if (gA[i] < 40 || gA[i] > aFoot || fabsf(a - f.a) > f.reach) continue; float& h = gH[j * nx + i]; h = carve(f, a, gB[j], h); } } }

// 1: nothing grows here, it is a way in or bare rock. 2: a wall of trees beside a lane
int growth(float a, float b) const {
    int g = 0; for (const Find& f : finds) { if (f.kind == FK_PATH || f.kind == FK_FAR) continue; float x = a - f.a; if (x < -280 || x > 310 || fabsf(b - f.b) > 330) continue; float m = leanAt(f.way, a), d = fabsf(b - along(f.way, a)) / sqrtf(1 + m * m);
        if (d < LANE && x > (f.kind == FK_WOODS || f.kind == FK_CANYON ? -280 : f.kind == FK_RIDGE ? -90 : -200)) return 1; if (f.kind == FK_WOODS && x < 90 && d < LANE + 26) g = 2; }
    return !feats.empty() && rockiness(a, b) > 0.12f ? 1 : g; }

// from the edge, or off one of the paths, over to a place, there on a heading, and then turning straight down the mountain again
void wayTo(Find& f, int k, float a0, float lean) const {
    int n = (int)((f.a + 420) / FST) + 2; f.way.resize(n); f.line = k; float b0 = 0, m0 = 0; if (k >= 0) { b0 = pathB(k, a0); m0 = (pathB(k, a0 + 5) - pathB(k, a0 - 5)) / 10; } float len1 = f.a - a0;
    for (int i = 0; i < n; i++) { float a = i * FST, x = a - f.a, b;
        if (f.kind == FK_PATH) b = pathB(k, a) + (f.b - pathB(k, f.a)) * smooth(-200, -60, x) * (1 - smooth(60, 200, x)); else if (x > 0) { float e = 260 * span(); b = f.b + lean * (x < e ? x - x * x / (2 * e) : e / 2); } else if (k < 0) b = f.b * a / f.a; else if (a < a0) b = pathB(k, a); else { float t = (a - a0) / len1, t2 = t * t, t3 = t2 * t; b = (2 * t3 - 3 * t2 + 1) * b0 + (t3 - 2 * t2 + t) * len1 * m0 + (3 * t2 - 2 * t3) * f.b + (t3 - t2) * len1 * lean; }
        if (f.kind == FK_CANYON) { float z = x / span(); b += 8 * span() * sinf(z * 2 * PI / 400) * smooth(-260, -170, z) * (1 - smooth(120, 200, z)); } f.way[i] = b; } }
// how high he can be over every place of it, tracking as well as eff of the best
void highest(const Find& f, float eff, std::vector<float>& y) const { int n = (int)f.way.size(); y.resize(n); float v = topY; for (int i = 0; i < n; i++) { y[i] = v; if (i + 1 < n) { float db = f.way[i + 1] - f.way[i]; v -= sqrtf(FST * FST + db * db) / tmax(eff * trackGlide(topY - v), 0.02f); v = tmax(v, 0.0f); } } }
// the lowest line there, how much higher than it a good track is where it is tightest, and how much room there is on the way out
void judge(Find& f) const {
    int n = (int)f.way.size(), is = (int)(f.a / FST + 0.5f); std::vector<float> top; const float wk = clampf(1 + dot(L->wind, out) / 44, 0.93f, 1.03f); highest(f, 0.985f * wk, top); f.low.resize(n); const bool cut = f.kind != FK_PATH && f.kind != FK_FAR; std::vector<float> need(n);
    for (int i = 0; i < n; i++) { float a = i * FST, b = f.way[i], x = a - f.a, g = heightAB(a, b); if (a > 60) g = tmax(g, tmax(heightAB(a, b - 8), heightAB(a, b + 8)) - 3); bool lane = cut && x > (f.kind == FK_WOODS || f.kind == FK_CANYON ? -266 : f.kind == FK_RIDGE ? -75 : -188) && x < 298; float trees1 = a < aFoot && a > 60 && !lane && offPath(a, b) > 2 ? (L->theme == T_PEAKS && tall ? 25.0f : 31.0f) : 0; need[i] = g + tmax(lane ? 6.0f : 13.0f, trees1); }
    float at1 = f.p.y; for (int i = tmax(is - 2, 0); i <= is + 1 && i < n; i++) need[i] = tmin(need[i], at1);
    f.low = need; f.low[is] = at1; f.spare = 1e9f; for (int i = is - 1; i >= 0; i--) { if (i * FST < 120) { f.low[i] = tmax(need[i], tmin(top[i], f.low[i + 1] + (top[i] - top[i + 1]) * 1.02f)); continue; } float db = f.way[i + 1] - f.way[i]; f.low[i] = tmax(need[i], f.low[i + 1] + sqrtf(FST * FST + db * db) / tmax(0.94f * wk * trackGlide(topY - f.low[i + 1]), 0.35f)); f.spare = tmin(f.spare, top[i] - f.low[i]); }
    f.after = 1e9f; float y = at1; for (int i = is + 1; i < n; i++) { float db = f.way[i] - f.way[i - 1]; y -= sqrtf(FST * FST + db * db) / tmax((cut && f.kind != FK_RIDGE ? 0.86f : 0.92f) * wk * trackGlide(topY - y), 0.35f); if (i > is + 1 && (i - is) * FST < 330) f.after = tmin(f.after, y - need[i]); }
    for (int i = n - 2; i > is; i--) { float db = f.way[i + 1] - f.way[i]; f.low[i] = tmax(need[i], f.low[i + 1] + sqrtf(FST * FST + db * db) / tmax(0.90f * wk * trackGlide(topY - f.low[i + 1]), 0.35f)); }
    float dive = tall ? 0.70f : 0.52f; for (int i = 20; i <= is; i++) f.low[i] = tmax(f.low[i], f.low[i - 1] - FST / (i * FST > 250 || !tall ? dive : 0.42f)); f.steep = f.low[is] - at1; f.low[is] = at1; }      // steep: how far over the ring he still is when he comes down to it as fast as he can
bool roomFor(const Find& f, float more) const {   // nothing of the mountain inside the ring
    for (int i = 0; i < 12; i++) { float an = i * PI / 6, rr = f.r + more, w = cosf(an) * rr; vec3 q = f.p + f.right * w; q.y += sinf(an) * rr; float a, b; toAB(q.x, q.z, a, b); if (heightAB(a, b) > q.y) return false; if (a > 0 && f.kind != FK_WOODS && offPath(a, b) > 4 && f.kind == FK_FAR && heightAB(a, b) + 30 > q.y) return false; } return true; }
void setRing(Find& f, float lean, float y) const { f.p = out * (f.a - edgeA) + side * f.b; f.p.y = y; vec3 h = norm(out + side * lean); f.right = V(-h.z, 0, h.x); f.n = norm(h - V(0, 0.75f / tmax(trackGlide(topY - y), 0.6f), 0)); }

// a natural bridge from one side of a gap to the other: thick lumps of rock along a bow
void makeArch(const Find& f, float floor1, float gap) {
    vec3 mid = f.p, s1 = f.right; u32 s = L->seed + (int)f.a; mid.y = floor1 - 6; float hi = f.p.y + f.r + 11.5f - mid.y, half = gap + 7.5f; const int N = 20; for (int i = 0; i <= N; i++) { float t = i * PI / N, c = cosf(t), up = tmax(sinf(t), 0.0f), lean = 3.0f * (hashf(1, 1, s) - 0.5f); Rock r; r.p = mid + s1 * (half * (c < 0 ? -powf(-c, 0.75f) : powf(c, 0.75f)) + lean * up) + V(0, hi * powf(up, 0.8f), 0);
        r.r = lerpf(8.6f, 5.6f, powf(up, 0.7f)) * (0.86f + 0.3f * vnoise(i * 0.55f, 3.5f, s)); r.find = (int)(&f - &finds[0]); r.next = i < N; rocks.push_back(r); } }
void drawRocks(Mesh& M) const {
    const int S = 9; for (size_t i = 0; i + 1 < rocks.size(); i++) { const Rock &A = rocks[i], &B = rocks[i + 1]; if (!A.next) continue; vec3 F = finds[A.find].n; F = norm(flat(F)); u32 s = L->seed + (int)i; vec3 dA = B.p - (i && rocks[i - 1].next && rocks[i - 1].find == A.find ? rocks[i - 1].p : A.p), dB = (B.next && i + 2 < rocks.size() ? rocks[i + 2].p : B.p) - A.p, uA = norm(cross(F, dA)), uB = norm(cross(F, dB));
        for (int j = 0; j < S; j++) { auto at1 = [&](const Rock& R, vec3 U1, int id, int k) { float an = k % S * 2 * PI / S; return R.p + (U1 * cosf(an) + F * (1.25f * sinf(an))) * (R.r * (0.80f + 0.42f * hashf(id * 31 + k % S, 7, L->seed))); };
            vec3 P[4] = { at1(A, uA, (int)i, j), at1(B, uB, (int)i + 1, j), at1(B, uB, (int)i + 1, j + 1), at1(A, uA, (int)i, j + 1) }, c = (P[0] + P[1] + P[2] + P[3]) * 0.25f, n = norm(cross(P[1] - P[0], P[3] - P[0])); if (dot(n, c - (A.p + B.p) * 0.5f) < 0) n = -n;
            float a, b; toAB(c.x, c.z, a, b); int T = themeAt(a, b, c.y); bool white = T == T_PEAKS && n.y > 0.45f; vec3 col = white ? V(0.92f, 0.94f, 1) : rockAt(T, a, b, c.y) * 1.2f; int m = white ? M_SNOW : M_ROCK; float v0 = i * 2.2f, u0 = j * 2.0f;
            M.vert(P[0], u0, v0, col, m, n); M.vert(P[1], u0, v0 + 2.2f, col, m, n); M.vert(P[2], u0 + 2, v0 + 2.2f, col, m, n); M.vert(P[0], u0, v0, col, m, n); M.vert(P[2], u0 + 2, v0 + 2.2f, col, m, n); M.vert(P[3], u0 + 2, v0, col, m, n); } } }

// which of the many ways to spread them each mountain uses. Picked by the self test (ringpick), which flies to all of them
int salt = 0;
static int saltOf(int l) { static const int S[NLEVELS] = { 3, 0, 0, 0, 0, 0, 1, 0, 0 }; return S[l]; }
void placeFinds() {
    finds.clear(); feats.clear(); rocks.clear(); u32 rs = L->seed * 31 + 17 + salt * 7919; const float R0 = lerpf(9.6f, 8.0f, L->diff); int sg = (hashf(3, 9, L->seed) < 0.5f) != (salt & 1) ? 1 : -1;
    // two on the paths: one straight ahead that nobody misses, one low over another path, far down
    for (int i = 0; i < 2; i++) { Find f; f.kind = FK_PATH; f.line = i ? (sg > 0 ? 1 : 2) : 0; f.r = i ? R0 + 1.5f : 14; f.a = i ? aLow * lerpf(0.62f, 0.72f, hashf(4, 1, L->seed)) : tall ? 1050 + 300 * hashf(4, 2, L->seed) : aLow * lerpf(0.40f, 0.48f, hashf(4, 2, L->seed));
        f.b = pathB(f.line, f.a) + (i ? 4.0f : 0.0f); wayTo(f, f.line, f.a - 60, (pathB(f.line, f.a + 6) - pathB(f.line, f.a - 6)) / 12); float g = heightAB(f.a, f.b), y = tall ? tmax(flyAt(f.line, f.a) - (i ? 5 : 0), g + f.r + 7) : g + (i ? f.r + 9 : 34); setRing(f, leanAt(f.way, f.a), y); judge(f); f.worth = i ? 300 : 200; finds.push_back(f); }
    static const int KIND[6] = { FK_RIDGE, FK_FAR, FK_CANYON, FK_ARCH, FK_GAP, FK_WOODS }; static const int SIDE[6] = { 1, -1, -1, 1, 1, -1 }; static const float TALL0[6] = { 0, 0.10f, 0.30f, 0.44f, 0.58f, 0.72f }, SHORT0[6] = { 0, 0.40f, 0.34f, 0.48f, 0.40f, 0.52f };
    for (int q = 0; q < 6; q++) { int kind = KIND[q], tries = 0; bool done = false; const int MOST = 900; std::vector<float> keep = gH, yb; int no[8] = {};
        for (; tries < MOST && !done && !off(); tries++) { auto rn = [&](float lo, float hi) { return lerpf(lo, hi, rnd01(rs)); }; float ease1 = tries / (float)MOST; Find f; f.kind = kind; f.r = R0; int sd = (rnd01(rs) < 0.8f - 0.4f * ease1 ? 1 : -1) * SIDE[q] * sg, k = -1; float a0 = 0, lean = 0;
            if (kind == FK_RIDGE) { float th = tall ? rn(0.20f, 0.60f) : rn(0.42f, 0.80f), d = tall ? rn(330, 1000) : rn(240, 560); f.a = d * cosf(th); f.b = sd * d * sinf(th); f.r += 1; }
            else if (kind == FK_FAR && tall && ease1 > 0.45f) { k = sd < 0 ? 1 : 2; float off = sd * rn(230, 480); f.a = rn(1300, aLow * 0.45f); f.b = pathB(k, f.a) + off; a0 = f.a - sqrtf(6 * fabsf(off) / 0.0013f); if (a0 < 60) { no[0]++; continue; } lean = sd * rn(0.05f, 0.35f); f.r += 2; }
            else if (kind == FK_FAR) { float th = rn(0.22f, 0.66f), d = tall ? rn(900, 2400) : rn(aLow * 0.55f, aLow * 1.0f); f.a = d * cosf(th); f.b = sd * d * sinf(th); f.r += 2; if (fabsf(f.b) < (tall ? 420.0f : 330.0f) * (1 - 0.6f * ease1)) { no[0]++; continue; } }
            else if (!tall && rnd01(rs) < 0.6f) { float th = rn(0.12f, kind == FK_CANYON ? 0.60f : 0.50f), d = aLow * rn(SHORT0[q], SHORT0[q] + 0.34f); f.a = d * cosf(th); f.b = sd * d * sinf(th); }
            else { k = (int)(rnd01(rs) * 2.999f); float off = sd * rn(tall ? 75 : 50, tall ? 260 : 130); f.a = aLow * (tall ? rn(TALL0[q] - 0.02f * ease1, TALL0[q] + 0.13f + 0.1f * ease1) : rn(SHORT0[q], SHORT0[q] + 0.32f)); f.b = pathB(k, f.a) + off; a0 = f.a - sqrtf(6 * fabsf(off) / (tall ? 0.0013f : 0.0040f)); if (a0 < 60) { no[0]++; continue; } lean = (pathB(k, f.a + 6) - pathB(k, f.a - 6)) / 12 + sd * rn(-0.10f, 0.22f); }
            if (k < 0) lean = f.b / f.a; if (fabsf(f.b) > (kind == FK_FAR ? 1150 : 590) || f.a > aLow - (tall ? 130 : kind == FK_FAR ? 80 : 150) || f.a < 190 || offPath(f.a, f.b) < (kind == FK_FAR ? 60 : tall ? 44 : (kind == FK_CANYON ? 20 : 27) - 6 * ease1)) { no[0]++; continue; }
            bool close1 = false; for (const Find& o : finds) close1 |= sqrtf((o.a - f.a) * (o.a - f.a) + (o.b - f.b) * (o.b - f.b)) < (kind == FK_RIDGE || kind == FK_FAR ? 260.0f : 210.0f) * (tall ? 1.0f : 0.5f - 0.12f * ease1); if (close1) { no[1]++; continue; }
            wayTo(f, k, a0, lean); if (ease1 < 0.5f) { for (const Find& o : finds) close1 |= o.a < f.a ? fabsf(along(f.way, o.a) - o.b) < o.r + 12 : fabsf(along(o.way, f.a) - f.b) < f.r + 12; if (close1) { no[2]++; continue; } }      // one on each way, not two
            float g = heightAB(f.a, f.b), sl = sqrtf(1 + lean * lean); Feature e; e.kind = kind; e.a = f.a; e.b = f.b; e.ca = 1 / sl; e.cb = lean / sl; float y = 0; bool shape = true;
            if (kind == FK_RIDGE || kind == FK_FAR) { highest(f, 0.95f * clampf(1 + dot(L->wind, out) / 44, 0.93f, 1.0f), yb); y = yb[(int)(f.a / FST)] - (kind == FK_FAR ? 16 : tall ? 30 : 24); if (kind == FK_FAR && k >= 0) y = tmin(y, g + 100); }
            if (kind == FK_RIDGE) { e.floor = y - f.r - 4.5f; e.top = e.floor + 15; e.gap = 13; e.len = 190; e.wide = 62; if (e.floor - g < 16 || e.floor - g > 140) { no[3]++; continue; } }
            else if (kind == FK_FAR) { shape = false; if (y - g < 44 || y - g > (L->flat ? 340 : 210)) { no[3]++; continue; } }
            else if (kind == FK_CANYON) { e.gap = 15; e.deep = tall ? 44.0f : 26.0f; e.top = tall ? 24.0f : 36.0f; e.way = f.way; }
            else if (kind == FK_ARCH) { e.gap = f.r + 5; e.floor = g - 2; e.top = g + 23; e.len = 82; e.wide = 26; }
            else if (kind == FK_GAP) { e.gap = f.r + 3.5f; e.floor = g - 2; e.top = g + rn(58, 78); e.len = 74; e.wide = 34; }
            else shape = false;
            e.reach = kind == FK_CANYON ? 260 * span() + 80 : sqrtf(e.len * e.len + e.wide * e.wide * 3) + 4; if (shape) press(e);
            if (kind == FK_CANYON || kind == FK_ARCH || kind == FK_GAP || kind == FK_WOODS) { float gg = -1e9f; for (int j = -1; j <= 1; j++) { float bb = f.b + j * f.r * 0.6f; gg = tmax(gg, heightAB(f.a, bb)); } y = gg + f.r + (kind == FK_WOODS ? 6.5f : 5.0f); if (kind == FK_CANYON && g - gg < e.deep * 0.55f) y = -1; }
            bool ok = y > 0; if (ok) { setRing(f, leanAt(f.way, f.a), y); judge(f); float lo = kind == FK_FAR ? 6.0f : kind == FK_RIDGE ? 22.0f - 6 * ease1 : 22 - 12 * ease1; bool a1 = f.spare > lo, a2 = f.after > (kind == FK_FAR || kind == FK_RIDGE ? -4.0f : 1 - 4 * ease1), a3 = roomFor(f, kind == FK_FAR ? 6.0f : kind == FK_ARCH ? 2.5f : 1.8f), a4 = f.steep < 1.5f; ok = a1 && a2 && a3 && a4; if (!ok) no[!a1 ? 4 : !a2 ? 5 : !a3 ? 6 : 7]++; }
            if (ok && shape) for (Find& o : finds) { Find t = o; judge(t); if (t.spare < tmin(o.spare, 16.0f) - 6 || t.after < tmin(o.after, 0.0f) - 5 || !roomFor(t, 1)) { ok = false; break; } }      // it must not stand in the way of another one
            if (!ok) { if (shape) gH = keep; continue; }
            f.worth = kind == FK_FAR ? 800 : kind == FK_GAP || kind == FK_ARCH ? 600 : 500; finds.push_back(f); if (shape) feats.push_back(e); if (kind == FK_ARCH) makeArch(finds.back(), heightAB(f.a, f.b), e.gap); done = true; }
        if (!done && !off()) LOG("  RINGS: no place for the %s: outside %d, too close to others %d, on another's way %d, height %d, can't reach %d, no way out %d, in the rock %d, too steep %d", FIND_NAME[kind], no[0], no[1], no[2], no[3], no[4], no[5], no[6], no[7]); }
    for (Find& f : finds) { judge(f); LOG("  ring %-16s off path %2d, %5.0f m out, %5.0f to the side, %4.0f m down, %3.0f over the ground, %4.0f m to spare on the way, %4.0f after it", FIND_NAME[f.kind], f.line, f.a, f.b, topY - f.p.y, f.p.y - heightAB(f.a, f.b), f.spare, f.after); }
}
