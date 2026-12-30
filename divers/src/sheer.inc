// sheer.inc - part of World (world.h): the cliff that goes straight down all the way, over a fjord. No slope, no paths.
// To the left of the edge a waterfall goes over it. To the right a second mountain stands in the fjord, thin as a blade where it begins, and between the two
// runs the gorge: it winds away to the right, kilometers deep, wide at the top and tight at the bottom.
// The other mountains are a grid with rows at fixed distances from the edge. Here a row on a wall is at a fixed height instead, and every column has its own
// distances (gX), so the walls can have ledges, bulges and corners. gX only ever grows along a column: nothing hangs over.

bool sheer = false; std::vector<float> gX;
int iLip = 0, iFoot = 0, iIn = 0, iTop = 0, iTop1 = 0, iSea = 0;      // rows: the edge, the foot of the wall, the foot of the other mountain, its top from and to, its foot on the side of the sea
static constexpr float FALL_B = -430, GORGE0 = 430, GORGE1 = 4900, PAD_B = 5450;      // the waterfall, where the gorge begins and ends, and the meadow behind it
float padA = 0;

float sheerRim(float b) const {
    u32 s = L->seed; float k = smooth(16, 130, fabsf(b)), r = k * (62 * (fbm(b / 230, 3.5f, s + 41, 3) - 0.5f) + 8 * (vnoise(b / 17, 8.5f, s + 42) - 0.5f)), w = (b - FALL_B) / 55; r -= 38 * expf(-w * w);
    float u = b - 650; if (u > 0) r += smooth(0, 800, u) * (0.16f * u + 290 * sinf(u * 2 * PI / 2900) + 40 * sinf(u * 2 * PI / 1500 + 1)); return r; }
float rimTop(float b) const { return topY + 520 * (fbm(b / 1300, 5.5f, L->seed + 43, 3) - 0.5f) * smooth(250, 1400, fabsf(b)); }
float gapAt(float b) const { return lerpf(1500, 85, smooth(-150, 1200, b)) + 1300 * smooth(4500, 5500, b) + 60 * (fbm(b / 480, 2.5f, L->seed + 44, 2) - 0.5f) * smooth(1200, 1600, b); }      // how wide it is at the bottom
float bladeH(float b) const { float r = smooth(GORGE0, 1500, b) * (1 - smooth(4250, GORGE1 + 50, b)); return r <= 0 ? 0 : 5300 * r * (0.82f + 0.36f * fbm(b / 420, 7.5f, L->seed + 45, 3)); }
// the ground between the walls: the bottom of the fjord, and two small meadows that stick out of it
float shoreAt(float a, float b) const {
    u32 s = L->seed; float n = 0.16f * (fbm(a / 70, b / 70, s + 46, 3) - 0.5f), da = a - edgeA, e = sqrtf(da * da / (da > 0 ? 190.0f * 190 : 260.0f * 260) + b * b / (270.0f * 270)) + n, h = -40, d1 = sqrtf(da * da + b * b);
    if (e < 1.3f) h = tmax(h, lerpf(FLOOR + 9 * (fbm(a / 60, b / 60, s + 47, 2) - 0.35f) * smooth(60, 150, d1), -40, smooth(0.78f, 1.2f, e)));
    da = a - padA; float db = b - PAD_B; e = sqrtf(da * da + db * db) / 270 + n; if (padA > 0 && e < 1.3f) h = tmax(h, lerpf(FLOOR, -40, smooth(0.72f, 1.2f, e))); return h; }

void makeSheer() {
    static const float BACK[] = { -4200, -3000, -2200, -1600, -1200, -900, -700, -550, -430, -330, -250, -190, -140, -100, -70, -45, -25, -12, -5, -0.3f, 0 }; const int NB = sizeof BACK / sizeof BACK[0], NW = 200, NF = 26, NI = 120, NT = 8, NO = 56, NS = 14; u32 s = L->seed;
    iLip = NB - 1; iFoot = iLip + NW; iIn = iFoot + NF; iTop = iIn + NI; iTop1 = iTop + NT; iSea = iTop1 + NO; const int nx = iSea + NS + 1; std::vector<float> B;
    for (float b = 0, st = 7; b < 9500; b += st) { if (b > 480) st *= 1.12f; B.push_back(-b); } for (float b = 7, st = 7; b < 9500; b += st) { st = b < 420 ? 7 : b < 5800 ? 15 : st * 1.12f; B.push_back(b); } std::sort(B.begin(), B.end());
    const int nz = (int)B.size(); gA.assign(nx, 0); gB = B; gR.resize(nz); gX.assign(nx * nz, 0); std::vector<float> H(nx * nz); padA = 0;
    auto fill = [&](float b, float* X, float* Y) {
        const float r0 = sheerRim(b), t0 = rimTop(b), side1 = fabsf(b); int i = 0;
        for (; i < NB; i++) { float r = -BACK[i]; X[i] = r0 + BACK[i]; Y[i] = t0 + (r < 0.5f ? 0 : r * 0.04f + 210 * smooth(30, 900, r) * fbm(X[i] / 330, b / 330, s + 3, 4) + 700 * smooth(700, 3000, r) * fbm(X[i] / 1100, b / 1100, s + 4, 3)); }
        // down the wall. It leans out a little, more in the gorge, and what is rough about it makes ledges
        const float lean = lerpf(30, 110, smooth(520, 1100, b)) * lerpf(1, 0.6f, smooth(4600, 5200, b)); auto rough = [&](float q, float d, u32 k) { return lerpf(4, 14, smooth(80, 400, side1)) * smooth(250, 1600, d) * 2 * (fbm(q / 70, d / 420, s + 50 + k, 3) - 0.5f) + 44 * smooth(150, 500, side1) * smooth(600, 2500, d) * (fbm(q / 300, d / 1500, s + 51 + k, 2) - 0.5f); };
        float top = t0 + 40, x = r0; for (int k = 1; k <= NW; k++, i++) { float d = top * k / NW, go = r0 + 2 * tmin(d / 200, 1.0f) + lean * powf(d / top, 1.2f) + rough(b, d, 0); x = tmax(x + 0.0012f * top / NW, go); X[i] = x; Y[i] = t0 - d; }
        const float x0 = x, g0 = shoreAt(x0, b); for (int k = iLip + 1; k <= iFoot; k++) if (Y[k] < g0) Y[k] = g0;
        const float gap = gapAt(b), Hm = bladeH(b); for (int k = 1; k <= NF; k++, i++) { X[i] = x0 + gap * powf(k / (float)NF, 1.5f); float over = X[i] - x0; Y[i] = shoreAt(X[i], b); if (Y[i] > -30) Y[i] += 26 * (1 - smooth(0, 40, over)); }
        // up the other mountain, over its jagged top and down to the sea
        x = X[i - 1]; const float x1 = x, foot = Hm > 1 ? -40.0f : Y[i - 1], T = lerpf(6, 420, smooth(GORGE0, 1900, b)) * (1 - 0.9f * smooth(4000, 4900, b)); if (Hm > 1) Y[i - 1] = -40;
        for (int k = 1; k <= NI; k++, i++) { float t = k / (float)NI, go = x1 + 110 * powf(t, 0.85f) + rough(b + 900, (1 - t) * 3000 * smooth(0, 0.1f, t), 7); x = tmax(x + 0.05f, go); X[i] = x; Y[i] = Hm > 1 ? foot + (Hm + 40) * t : shoreAt(x, b); }
        for (int k = 1; k <= NT; k++, i++) { x += T / NT; X[i] = x; Y[i] = Hm > 1 ? Hm + tmin(Hm * 0.12f, 420.0f) * sinf(PI * k / NT) * fbm(x / 130, b / 160, s + 56, 3) : shoreAt(x, b); }
        const float x2 = x; for (int k = 1; k <= NO; k++, i++) { float t = k / (float)NO, go = x2 + 260 * powf(t, 1.3f) + rough(b + 1800, t * 3000, 13) * smooth(0, 0.1f, t); x = tmax(x + 0.05f, go); X[i] = x; Y[i] = Hm > 1 ? Hm - (Hm + 40) * t : shoreAt(x, b); }
        float st = 60; for (int k = 0; k < NS; k++, i++) { x += st; st *= 1.42f; X[i] = x; float m = smooth(3600, 5600, x), h = shoreAt(x, b); if (m > 0) { float r = 1 - fabsf(2 * fbm(x / 1500, b / 1500, s + 7, 4) - 1); h += m * (400 + 2300 * r * r); } Y[i] = h; } };
    std::vector<float> X0(nx), Y0(nx); fill(PAD_B, X0.data(), Y0.data()); padA = X0[iFoot] + 210;
    for (int j = 0; j < nz && !off(); j++) { fill(B[j], &gX[j * nx], &H[j * nx]); gR[j] = sheerRim(B[j]); }
    gH.swap(H); }

// the same triangles as they are drawn
float sheerHeight(float a, float b) const {
    const int nx = (int)gA.size(), nz = (int)gB.size(); b = clampf(b, gB.front() + 0.01f, gB.back() - 0.01f); int j = (int)(std::upper_bound(gB.begin(), gB.end(), b) - gB.begin()) - 1; j = j < 0 ? 0 : j > nz - 2 ? nz - 2 : j; const float t = (b - gB[j]) / (gB[j + 1] - gB[j]);
    const float *X0 = &gX[j * nx], *X1 = X0 + nx, *H0 = &gH[j * nx], *H1 = H0 + nx; int lo = 0, hi = nx - 1; if (a <= lerpf(X0[0], X1[0], t)) return lerpf(H0[0], H1[0], t); if (a >= lerpf(X0[hi], X1[hi], t)) return lerpf(H0[hi], H1[hi], t);
    while (hi - lo > 1) { int m = (lo + hi) / 2; if (lerpf(X0[m], X1[m], t) <= a) lo = m; else hi = m; }
    const float l = lerpf(X0[lo], X1[lo], t), r = lerpf(X0[lo + 1], X1[lo + 1], t), d = lerpf(X0[lo], X1[lo + 1], t), hd = lerpf(H0[lo], H1[lo + 1], t);
    return a >= d ? lerpf(hd, lerpf(H0[lo + 1], H1[lo + 1], t), clampf((a - d) / tmax(r - d, 1e-4f), 0, 1)) : lerpf(lerpf(H0[lo], H1[lo], t), hd, clampf((a - l) / tmax(d - l, 1e-4f), 0, 1)); }

// how far out the wall is at a height, and the wall across the gorge from it. Over the top of the other mountain: as if it went on
float wallA(float b, float y, bool across) const {
    const int nx = (int)gA.size(); int j = (int)(std::upper_bound(gB.begin(), gB.end(), b) - gB.begin()) - 1; j = j < 0 ? 0 : j > (int)gB.size() - 2 ? (int)gB.size() - 2 : j; float t = clampf((b - gB[j]) / (gB[j + 1] - gB[j]), 0, 1), v[2];
    for (int c = 0; c < 2; c++) { const float *X = &gX[(j + c) * nx], *H = &gH[(j + c) * nx]; if (!across) { int i = iLip; while (i < iFoot && H[i + 1] > y) i++; v[c] = X[i]; } else { int i = iIn; while (i < iTop && H[i] < y) i++; v[c] = X[i]; } } return lerpf(v[0], v[1], t); }
float gorgeA(float b, float y) const { return (wallA(b, y, false) + wallA(b, y, true)) * 0.5f; }
bool inGorge(float a, float b, float y) const { return b > GORGE0 - 60 && b < GORGE1 && a < wallA(b, y, true) + 40 && y < topY - 60; }

void sheerLook(float a, float b, float h, float ny, vec3& c, int& m) const {
    u32 s = L->seed; float v = vnoise(a / 45, b / 45, s + 8);
    if (ny < 0.60f) {   // gray granite, in slabs, with dark streaks where the water runs down it, wet beside the falls
        float q = b + a * 0.7f, slab = vnoise(q / 60, h / 210, s + 60), run = vnoise(q / 9, h / 1500, s + 61), wet = expf(-(b - FALL_B) * (b - FALL_B) / 2600) * (h > 0 && a < 200 ? 1 : 0); c = mix(V(0.49f, 0.53f, 0.60f), V(0.62f, 0.62f, 0.62f), vnoise(q / 260, h / 700, s + 62)) * (0.80f + 0.36f * slab); c = c * (1 - 0.34f * smooth(0.60f, 0.85f, run)) * (1 - 0.42f * wet); m = M_GRANITE; return; }
    if (h < 2.5f) { c = V(0.62f, 0.60f, 0.54f); m = M_SAND; return; }
    if (h < 400) { c = mix(V(0.38f, 0.58f, 0.27f), V(0.28f, 0.44f, 0.20f), v); m = M_GRASS; return; }
    const float old = fbm(a / 150, b / 150, s + 63, 3), high = smooth(3500, 6500, h), moss = vnoise(a / 40, b / 40, s + 64) * 0.6f + v * 0.4f;      // bare rock with moss on it, and in the hollows the last snow. All in one cloth, so that it runs into each other
    c = mix(V(0.60f, 0.59f, 0.57f) * (0.82f + 0.3f * v), V(0.42f, 0.46f, 0.28f), smooth(0.42f, 0.66f, moss)); c = mix(c, V(0.87f, 0.91f, 0.96f), smooth(-0.03f, 0.05f, old - lerpf(0.84f, 0.60f, high))); m = M_GRASS; }

void emitSheer(Mesh& M) {
    const int nx = (int)gA.size(), nz = (int)gB.size(); std::vector<vec3> P(nx * nz), N(nx * nz), C(nx * nz);
    for (int j = 0; j < nz; j++) for (int i = 0; i < nx; i++) { int k = j * nx + i; P[k] = out * (gX[k] - edgeA) + side * gB[j]; P[k].y = gH[k]; }
    for (int j = 0; j < nz; j++) for (int i = 0; i < nx; i++) { vec3 du = P[j * nx + tmin(i + 1, nx - 1)] - P[j * nx + tmax(i - 1, 0)], dv = P[tmin(j + 1, nz - 1) * nx + i] - P[tmax(j - 1, 0) * nx + i], n = norm(cross(dv, du)); int k = j * nx + i, m; N[k] = n.y < 0 ? -n : n; sheerLook(gX[k], gB[j], gH[k], N[k].y, C[k], m); }
    for (int j = 0; j + 1 < nz && !off(); j++) for (int i = 0; i + 1 < nx; i++) {
        int k0 = j * nx + i, k1 = k0 + 1, k2 = k1 + nx, k3 = k0 + nx; if (tmax(tmax(P[k0].y, P[k1].y), tmax(P[k2].y, P[k3].y)) < -1) continue;
        vec3 c = (P[k0] + P[k1] + P[k2] + P[k3]) * 0.25f, n = norm(cross(P[k3] - P[k0], P[k1] - P[k0])), col; int mat; if (n.y < 0) n = -n; float a = (gX[k0] + gX[k2]) * 0.5f, b = (gB[j] + gB[j + 1]) * 0.5f; sheerLook(a, b, c.y, n.y, col, mat); const bool wall = mat == M_GRANITE, soft = mat == M_GRASS, lip = i == iLip, top = i == iLip - 1; if (top) col = V(0.66f, 0.65f, 0.63f), mat = M_ROCK;
        const float s0 = gB[j] * 0.5f, s1 = gB[j + 1] * 0.5f; auto v = [&](int k) { return (P[k].y < topY - 1 && wall ? topY - P[k].y : gX[k] + 40) * 0.5f; };
        auto put = [&](int k, float u) { M.vert(P[k], u, v(k), wall ? C[k] * 0.6f + col * 0.4f : soft && N[k].y > 0.6f ? C[k] : col, mat, lip ? n : top && (k == k1 || k == k2) ? V(0, 1, 0) : N[k]); };
        put(k0, s0); put(k1, s0); put(k2, s1); put(k0, s0); put(k2, s1); put(k3, s1); } }

// the falls: a ribbon in front of the rock, thick at the top, coming apart into mist on the long way down, and spray where it lands
void drawFalls(Mesh& M) {
    const int nx = (int)gA.size(); (void)nx; const float y0 = rimTop(FALL_B); auto strip = [&](vec3 a0, vec3 a1, vec3 b0, vec3 b1, float va, float vb, float da, float db) {      // a0 a1: its upper corners. da, db: how thick
        const int m = M_FALL | M_UNLIT; vec3 n = out, ca = V(da, da, da), cb = V(db, db, db); M.vert(a0, 0, va, ca, m, n); M.vert(a1, 1, va, ca, m, n); M.vert(b1, 1, vb, cb, m, n); M.vert(a0, 0, va, ca, m, n); M.vert(b1, 1, vb, cb, m, n); M.vert(b0, 0, vb, cb, m, n); };
    for (int layer = 0; layer < 3; layer++) { const int NS = 90; vec3 l0, r0; float d0 = 0, v0 = 0, reach = 0; for (int i = 0; i <= NS; i++) { float t = i / (float)NS, d = (y0 + 1) * powf(t, 1.25f), w = lerpf(11, 62, smooth(0, 5200, d)) * (1 + 0.45f * layer), thick = lerpf(1.0f, 0.72f, smooth(300, 5200, d)) * (1 - 0.24f * layer); float y = y0 - d; if (i == 0) y = y0 + 0.8f;
            reach = tmax(reach, wallA(FALL_B, y - 60, false)); float a = i ? tmax(reach, wallA(FALL_B + 14, y - 60, false)) + 4 + 3.0f * layer + 16 * smooth(0, 700, d) : sheerRim(FALL_B) - 0.5f, b = FALL_B + 6 * (vnoise(d / 260, layer * 7.5f, L->seed + 65) - 0.5f) * 2 * smooth(100, 900, d) + (layer - 1) * 3; vec3 m = out * (a - edgeA) + side * b; m.y = y; vec3 l = m - side * w, r = m + side * w; if (i) strip(l0, r0, l, r, v0, d, d0, thick); l0 = l; r0 = r; d0 = thick; v0 = d; } }
    const float af = wallA(FALL_B, 5, false); for (int i = 0; i < 9; i++) { float an = i * 0.7f, w = 60 + 9 * i, h = 70 + 16 * ((i * 5) % 7); vec3 d = side * cosf(an) + out * sinf(an), m = out * (af + 30 + 5 * i - edgeA) + side * (FALL_B + 14 * sinf(i * 2.4f)); m.y = 0; strip(m - d * w + V(0, h, 0), m + d * w + V(0, h, 0), m - d * w, m + d * w, 0, h * 3, 0.10f, 0.62f); }
    // the stream that feeds it
    vec3 l0, r0; for (int i = 0; i <= 26; i++) { float a = sheerRim(FALL_B) - i * 14.0f, b = FALL_B + 26 * sinf(i * 0.33f) * smooth(0, 6, (float)i), w = 8 + 2.5f * sinf(i * 0.9f); vec3 l = at(a, b - w), r = at(a, b + w); l.y = r.y = tmax(l.y, r.y) + 0.35f; if (i) M.quad(l0, r0, r, l, V(0.42f, 0.60f, 0.68f), M_WATER, 0, i * 3.0f, 3, i * 3.0f + 3); l0 = l; r0 = r; } }

void sheerThings(Mesh& M) {
    u32 s = L->seed; trees.clear(); cells.assign(CX * CZ, std::vector<int>());
    auto grow = [&](float a, float b, float H, u32 h) { vec3 p = at(a, b); float R = H * 0.23f; bool close1 = fabsf(b) < 330; tree(M, p, 1, H, R, mix(V(0.09f, 0.28f, 0.16f), V(0.20f, 0.38f, 0.18f), hashf((int)h, 4, s)), h, close1 ? 0 : 1); Tree t = { p.x, p.y, p.z, H, R, 1, close1 ? 0 : 1 }; int i = (int)floorf((a + 200) / CELL), j = (int)floorf(b / CELL) + CZ / 2; if (i >= 0 && j >= 0 && i < CX && j < CZ) { cells[j * CX + i].push_back((int)trees.size()); trees.push_back(t); } };
    for (int i = 0; i < 900; i++) { float b = (hashf(i, 1, s + 70) - 0.5f) * 1500, a = sheerRim(b) - 22 - 700 * hashf(i, 2, s + 70) * hashf(i, 6, s + 70); if (vnoise(a / 80, b / 80, s + 71) < 0.45f || (fabsf(b) < 26 && a > -120) || fabsf(b - FALL_B) < 40) continue; grow(a, b, lerpf(4, 11, hashf(i, 3, s + 70)), i * 7919u + 13); }
    for (int i = 0; i < 260; i++) { float b = (hashf(i, 1, s + 72) - 0.5f) * 480, a = edgeA + (hashf(i, 2, s + 72) - 0.5f) * 420, d = sqrtf((a - edgeA) * (a - edgeA) + b * b); if (d < 125 || heightAB(a, b) < 6 || heightAB(a, b) > 40 || vnoise(a / 40, b / 40, s + 73) < 0.42f) continue; grow(a, b, lerpf(9, 19, hashf(i, 3, s + 72)), i * 6151u + 5); }
    auto stone = [&](float a, float b, float r, int i) { vec3 p = at(a, b); float w = hashf(i, 5, s + 74) * 6; M.box(p, V(cosf(w), 0.3f, sinf(w)) * r, V(-0.25f, 0.9f, 0.1f) * (r * 0.75f), V(-sinf(w), 0.1f, cosf(w)) * (r * 0.85f), V(0.56f, 0.55f, 0.54f) * (0.8f + 0.35f * hashf(i, 6, s + 74)), M_ROCK, 0.5f); };
    for (int i = 0; i < 420; i++) { float b = (hashf(i, 1, s + 74) - 0.5f) * 1100, a = sheerRim(b) - 3 - 260 * hashf(i, 2, s + 74), r = 0.4f + 3.2f * hashf(i, 3, s + 74) * hashf(i, 4, s + 74) * hashf(i, 7, s + 74); if (fabsf(b) < 16 && a > -60) continue; stone(a, b, r, i); }
    for (int i = 0; i < 160; i++) { float b = (hashf(i, 1, s + 75) - 0.5f) * 420, a = wallA(b, 20, false) + 4 + 34 * hashf(i, 2, s + 75) * hashf(i, 8, s + 75); if (heightAB(a, b) < 1) continue; stone(a, b, 0.8f + 3.5f * hashf(i, 3, s + 75) * hashf(i, 4, s + 75), i + 500); }
    static const vec3 W[4] = { { 0.75f, 0.16f, 0.12f }, { 0.92f, 0.92f, 0.88f }, { 0.88f, 0.65f, 0.16f }, { 0.25f, 0.42f, 0.6f } };
    for (int i = 0; i < 4; i++) { static const float H[4][2] = { { -45, -150 }, { 20, 160 }, { -70, 140 }, { 60, -140 } }; vec3 p = at(edgeA + H[i][0], H[i][1]); if (p.y > 4) house(M, p.x, p.z, 11, 8, 6, W[i], V(0.25f, 0.25f, 0.28f), faceYaw + i * 0.4f); p = at(padA + H[i][0], PAD_B + H[i][1]); if (p.y > 4) house(M, p.x, p.z, 11, 8, 6, W[3 - i], V(0.25f, 0.25f, 0.28f), faceYaw - i * 0.5f); }
    for (int k = 0; k < 30; k++) { float a = lerpf(420, 2400, hashf(k, 1, s + 76)), b = (hashf(k, 2, s + 76) - 0.6f) * 3600; vec3 p = at(a, b); if (p.y > -30) continue; float rot = hashf(k, 3, s) * 6.28f; vec3 d = V(cosf(rot), 0, sinf(rot)), sd = V(-d.z, 0, d.x), up = V(0, 1, 0); p.y = 0.8f; M.box(p, d * 7, up * 1.2f, sd * 2.4f, V(0.95f, 0.95f, 0.95f), M_FLAT); M.box(p + up * 2 - d * 1.5f, d * 2.5f, up, sd * 1.6f, V(0.2f, 0.4f, 0.7f), M_FLAT); M.box(p + up * 3.6f - d * 1.5f, d * 0.3f, up * 0.3f, sd * 0.3f, V(1, 0.85f, 0.5f), M_LAMP); }
    vec3 q = out * (padA - edgeA) + side * PAD_B; q.y = heightAB(padA, PAD_B) + 0.12f; M.disc(q, 26, 28, V(0.62f, 0.58f, 0.5f), M_TARGET, 25); lamps(M, q, 29); }
vec3 pad2() const { vec3 q = out * (padA - edgeA) + side * PAD_B; q.y = FLOOR; return q; }
vec3 padFor(vec3 p) const { return sheer && len2d(p - pad2()) < len2d(p) ? pad2() : V(0, targetY, 0); }      // the closer one of the places to land

// its rings: two for falling, one by the falls, one far out, one in the corner, two in the gorge at different depths, one on the far side of the blade
void sheerFinds() {
    finds.clear(); feats.clear(); rocks.clear(); auto best = [&](float d) { float y = 0, x = 0; while (x < d) { x += 6; y += 6 / tmax(trackGlide(y), 0.02f); } return topY - y; };      // how high he still is after d meters of a full track
    auto put = [&](int kind, float a, float b, float y, vec3 n, float r, int worth) { Find f; f.kind = kind; f.a = a; f.b = b; f.r = r; f.worth = worth; f.p = out * (a - edgeA) + side * b; f.p.y = y; f.n = norm(n); f.right = norm(cross(f.n, fabsf(f.n.y) > 0.9f ? out : V(0, 1, 0))); f.way = { b, b }; f.low = { y, y }; finds.push_back(f); }; const vec3 dn = V(0, -1, 0);
    { float y = topY - 2600; put(FK_PATH, wallA(5, y, false) + 25, 0, y, dn, 13, 300); }
    { float y = topY - 5500; put(FK_PATH, wallA(-55, y, false) + 60, -55, y, dn, 12, 300); }
    { float y = topY - 1500, b = FALL_B + 62; put(FK_RIDGE, wallA(b, y, false) + 30, b, y, dn - side * 0.9f, 10, 500); }
    { float a = 2500, b = -700, y = best(sqrtf(a * a + b * b)) - 160; put(FK_FAR, a, b, y, norm(out * a + side * b) + dn * 0.85f, 11, 800); }
    { float y = topY - 3700, b = 560; put(FK_ARCH, wallA(b, y, false) + 26, b, y, dn + side * 0.35f, 12, 500); }
    auto way = [&](float b) { float l = sqrtf(500.0f * 500 + 250 * 250); for (float x = 500; x < b; x += 20) { float da = gorgeA(x + 20, 3000) - gorgeA(x, 3000); l += sqrtf(400 + da * da); } return l; };
    auto along1 = [&](float b, float y) { return norm(side * 60 + out * (gorgeA(b + 30, y) - gorgeA(b - 30, y))); };
    { float b = 1900, y = best(way(b)) - 260; put(FK_CANYON, gorgeA(b, y), b, y, along1(b, y) + dn * 0.85f, 10, 600); }
    { float b = 3150, y = tmax(best(way(b)) - 1150, 700.0f); put(FK_GAP, gorgeA(b, y), b, y, along1(b, y) + dn, 9, 900); }
    { float b = 1650, y = bladeH(b) - 900; y = tmin(y, best(2600) - 500); float a = wallA(b, y, true); while (heightAB(a, b) > y - 120) a += 3; put(FK_WOODS, a + 24, b, y, side + out * 0.15f + dn * 0.9f, 10, 700); }
    for (const Find& f : finds) LOG("  ring %-18s %5.0f m out, %5.0f to the side, %4.0f m down, %4.0f over the ground", findName((int)(L - g_levels), f.kind), f.a, f.b, topY - f.p.y, f.p.y - heightAB(f.a, f.b)); }

void initSheer() {
    tall = true; bands.clear(); shelves.clear(); crags.clear(); cragAt.clear(); gH.clear(); edgeA = 36 + TARGET_OUT; aFoot = 36; makeSheer();
    dropAt.clear(); for (int q = 0; q <= 60; q++) dropAt.push_back(clampf(topY - sheerHeight((float)q, 0), q ? dropAt.back() : 0.0f, D_FOOT)); aFoot = (float)dropAt.size() - 1; aLow = outAt(D_LOW); CX = (int)((aFoot + 1200) / CELL) + 1; for (int k = 0; k < LINES; k++) flyY[k].assign(2, topY - 60); sheerFinds();
    LOG("sheer: the foot of the wall is %.0f m out, gorge at sea level %.0f, %.0f, %.0f m wide, a kilometer up %.0f, %.0f, %.0f", wallA(0, 14, false), wallA(1500, 1, true) - wallA(1500, 1, false), wallA(2800, 1, true) - wallA(2800, 1, false), wallA(4000, 1, true) - wallA(4000, 1, false), wallA(1500, 1000, true) - wallA(1500, 1000, false), wallA(2800, 1000, true) - wallA(2800, 1000, false), wallA(4000, 1000, true) - wallA(4000, 1000, false)); }
