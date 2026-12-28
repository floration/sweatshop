// sites7.h - 36. BASALT: 800 stories, solid through and through.
//
// Nineteen six-sided towers stand packed wall against wall, like the stone columns of the Giant's Causeway. Each is 40
// stories taller than the one before it: twelve climb around the outside, six more around the middle, and the last one
// stands alone at the top. So the roofs are a spiral stair 10,000 feet high, with a garden on every step, and a waterfall runs
// down all of it, from the summit to a pool in the street. Neighbors share their corner columns and the walls between them.
//
// One piece of a column is four stories high. Every story has its floor, turned 60 degrees from the one below. In meters.
#pragma once
static const float BS_D = 46, BS_S = BS_D * 0.57735f;   // across the flats of a tower, and along one side
static const int BS_CELLS = 19, BS_LINES = 54, BS_EDGES = 72, BS_FOOT = 1;   // the last: which way the lowest step faces (1: +z, toward where you start)
static int bsH(int k) { return 20 + k * 10; }   // how many four-story lengths tower k is high
static vec3 bsDir(int m) { const float a = (30 + 60 * m) * PI / 180; return V(cosf(a), 0, sinf(a)); }   // out through side m
static vec3 bsAlong(int m) { const float a = (120 + 60 * m) * PI / 180; return V(cosf(a), 0, sinf(a)); }
struct BsEdge { int a, b, cell[2], side[2]; };   // a wall line: its two corners, the towers either side of it (-1: open air), and which side of each it is
struct BsPlan { vec3 c[BS_CELLS]; int up[BS_CELLS]; vec3 v[BS_LINES]; int nv, ne, cv[BS_CELLS][6]; BsEdge e[BS_EDGES]; int top[BS_LINES]; float w[BS_LINES][BR_N + 2]; };
static BsPlan g_bs;
static void bsLayout() {
    BsPlan& P = g_bs; P.nv = P.ne = 0; int n = 0; for (int r = 2; r > 0; r--) { vec3 p = bsDir(BS_FOOT) * (BS_D * r); for (int i = 0; i < 6; i++) for (int j = 0; j < r; j++) { P.c[n++] = p; p += bsDir(BS_FOOT + 2 + i) * BS_D; } } P.c[n++] = V(0, 0, 0);
    for (int k = 0; k < BS_CELLS; k++) { P.up[k] = -1; if (k + 1 < BS_CELLS) for (int m = 0; m < 6; m++) if (len2(P.c[k] + bsDir(m) * BS_D - P.c[k + 1]) < 1) P.up[k] = m; }
    for (int k = 0; k < BS_CELLS; k++) for (int j = 0; j < 6; j++) { const float a = j * PI / 3; vec3 p = P.c[k] + V(cosf(a), 0, sinf(a)) * BS_S; int f = -1; for (int i = 0; i < P.nv; i++) if (len2(P.v[i] - p) < 1) f = i; if (f < 0) { f = P.nv++; P.v[f] = p; P.top[f] = 0; } P.cv[k][j] = f; P.top[f] = tmax(P.top[f], bsH(k)); }
    for (int k = 0; k < BS_CELLS; k++) for (int m = 0; m < 6; m++) { const int a = P.cv[k][m], b = P.cv[k][(m + 1) % 6]; int f = -1; for (int i = 0; i < P.ne; i++) if ((P.e[i].a == a && P.e[i].b == b) || (P.e[i].a == b && P.e[i].b == a)) f = i;
        if (f < 0) { BsEdge q = { a, b, { k, -1 }, { m, -1 } }; P.e[P.ne++] = q; } else { P.e[f].cell[1] = k; P.e[f].side[1] = m; } }
    // from the top down: what each length of each column has to carry, and how thick that makes it
    const float mod = BR_MOD, floorKg = BS_D * BS_S * 0.35f * 250;
    for (int v = 0; v < P.nv; v++) { double N = P.top[v] == bsH(BS_CELLS - 1) ? 2.2e7 : 0; for (int i = BR_N + 1; i >= 0; i--) { float& w = P.w[v][i]; w = tmax(1.9f, sqrtf((float)(N / 105e6))); if (i >= P.top[v]) continue;
        int nc = 0; for (int k = 0; k < BS_CELLS; k++) for (int j = 0; j < 6; j++) if (P.cv[k][j] == v) { if (i < bsH(k)) nc++; if (i == bsH(k) - 1) N += 9.81 * 4e5; }
        N += 9.81 * (nc * (4 * floorKg / 6 + 2000) + 2 * BS_S * mod * 0.15 * 250 * 0.6 + 5000.0 * (w * w * mod + 1.33 * 31 * tmax(0.9, 0.16 * w * w))); } }
}
static float bsY(int i) { return BR_Y0 + i * BR_MOD; }
// what stands on the roof of tower k: a lawn, houses, trees, and the pool the waterfall comes down into
static void bsGarden(int k, const int* deck) {
    static const int LEAF[6] = { TN_LEAF, TN_GREEN, TN_LEAF, TN_ORANGE, TN_LEAF, TN_MUSTARD }, ROOF[6] = { TN_CLAY, TN_SLATE, TN_BARN, TN_TEAL, TN_CHAR, TN_NAVY }, WALL[4] = { TN_WHITE, TN_CREAM, TN_SAGE, TN_BIRCH };
    const int u = g_bs.up[k]; const float y = bsY(bsH(k)); BrSpot s; s.o = g_bs.c[k] + V(0, y, 0); s.x = bsDir(u); s.z = bsAlong(u);   // x: toward the next step up
    auto lay = [&](int look, float x0, float z0, float x1, float z1, float h, int on) { const int q = brBox(IT_SKYDECK, look, s.o + s.x * ((x0 + x1) * 0.5f) + s.z * ((z0 + z1) * 0.5f) + V(0, h * 0.5f, 0), s.x, x1 - x0, V(0, 1, 0), h, s.z, z1 - z0); brJoin(deck[on], q, s.o + s.x * ((x0 + x1) * 0.5f) + s.z * ((z0 + z1) * 0.5f), V(0, 1, 0), s.x, tmin(4.0f, x1 - x0), tmin(4.0f, z1 - z0), J_MOMENT); return q; };
    const float R = BS_D * 0.5f - 1.6f, Z = BS_S * 0.5f - 0.6f, PX = R - 6.5f; const int o = u % 3;
    lay(TN_LEAF, -R, -Z, PX, Z, 0.3f, o); lay(TN_SKY, PX, -Z * 0.75f, R + 0.8f, Z * 0.75f, 0.24f, o); for (int q = 0; q < 2; q++) lay(TN_STONE, PX, q ? Z * 0.75f : -Z, R, q ? Z : -Z * 0.75f, 0.5f, o);
    for (int q = 0; q < 2; q++) for (int j = 0; j < 3; j++) { const float a = Z + j * 3.2f, b = a + 3.2f, r = R * (1 - (b - Z) / (BS_S * 0.5f)) + 1.2f; if (r < 1.5f) break; lay(j == 1 ? TN_CREAM : TN_LEAF, -r, q ? a : -b, r, q ? b : -a, j == 1 ? 0.2f : 0.3f, (o + (q ? 1 : 2)) % 3); }
    Joined strong(J_MOMENT); BrSpot hub = s; hub.o = s.o - s.x * 6; brFeature(k % 7, hub, 7.5f, LEAF[k % 6]);
    for (int q = 0; q < 2; q++) { const float z = q ? 1.0f : -1.0f; if (k % 3 != 2) { const float hz = z * (Z - 3.4f), h = 3.4f + 2.0f * sri(2); brHouse(s, 6.5f, hz, 3.0f, 2.6f, h, WALL[sri(4)], ROOF[k % 6]);
            const int n = (int)g_P.size(); for (int r = 0; r < 2; r++) brJoin(r ? n - 4 : n - 6, r ? n - 1 : n - 2, s.o + s.x * 6.5f + s.z * (hz + (r ? 2.5f : -2.5f)) + V(0, 0.35f + h, 0), V(0, 1, 0), s.x, 6, 0.3f); }   // each side of the roof spiked down along the top of its wall
        else brTree(s, 6.5f, z * (Z - 3), 8 + sr() * 4, LEAF[k % 6]);
        for (int j = 0; j < 2; j++) brTree(s, -12 + j * 8.5f, z * (Z + 1.6f), 6 + sr() * 7, LEAF[k % 6]); }
}
static void buildBasalt() {
    // dark stone at the foot, lighter and bluer all the way up, gold at the summit
    static const int GLASS[BS_CELLS] = { TN_CHAR, TN_SLATE, TN_SLATE, TN_SLATE, TN_NAVY, TN_NAVY, TN_NAVY, TN_TEAL, TN_TEAL, TN_TEAL, TN_BLUE, TN_BLUE, TN_BLUE, TN_SKY, TN_SKY, TN_TILE, TN_TILE, TN_WHITE, TN_YELLOW };
    bsLayout(); const BsPlan& P = g_bs; static int col[BS_LINES][BR_N]; const vec3 X = V(1, 0, 0), Y = V(0, 1, 0), Z = V(0, 0, 1);
    auto at = [&](int v, float y) { return P.v[v] + V(0, y, 0); };
    for (int v = 0; v < P.nv; v++) for (int i = 0; i < P.top[v]; i++) { const float w = P.w[v][i]; const vec3 p = at(v, bsY(i)); const int c = col[v][i] = brBar(IT_BUILTUP, TN_CHAR, p, at(v, bsY(i + 1)), X, w, w);
        if (i) brJoin(col[v][i - 1], c, p, Y, X, w, w);
        else { const float s = tmin(w * 2.6f, 14.0f), m = 18.5f; const int foot = brBox(IT_BUILTUP, TN_GRAY, p - Y * 2, X, s, Y, 4, Z, s), mat = brBox(IT_FOOTING, 0, p - Y * 6, X, m, Y, 4, Z, m);
            brJoin(foot, c, p, Y, X, w, w); brJoin(mat, foot, p - Y * 4, Y, X, s, s, J_WELD); brJoin(mat, -1, V(p.x, 0, p.z), -Y, X, m * 2.6f, m * 2.6f, J_GROUNDCAST); } }   // (on piles down to the bedrock, which spread its load over far more ground than it covers)
    auto wAt = [&](int k, int i) { float w = 0; for (int j = 0; j < 6; j++) w = tmax(w, P.w[P.cv[k][j]][tmin(i, BR_N)]); return w; };
    auto floorOf = [&](int k, int i, int r, float y, float th, int look, float cut, float trim) {   // a floor between sides r and r + 3, sitting on the four columns at their ends
        const vec3 d = bsDir(r), t = bsAlong(r), c = P.c[k] + V(0, y - th * 0.5f, 0); const float L = BS_D - cut, W = BS_S - trim; const int f = brBox(IT_SKYDECK, look, c, d, L, Y, th, t, W);
        for (int q = 0; q < 4; q++) { const int m = q < 2 ? r : r + 3, v = P.cv[k][(m + (q & 1)) % 6]; const vec3 to = V(P.v[v].x, c.y, P.v[v].z) - c, p = c + d * (dot(to, d) > 0 ? L * 0.5f : -L * 0.5f) + t * (dot(to, t) > 0 ? W * 0.5f : -W * 0.5f); brJoin(f, col[v][tmin(i, P.top[v] - 1)], p, norm(to), Y, tmax(th, 0.9f), 3.0f); } return f; };
    for (int k = 0; k < BS_CELLS; k++) for (int i = 0; i < bsH(k); i++) for (int s = 0; s < 4; s++) { const float w = wAt(k, i); floorOf(k, i, (i * 4 + s) % 3, bsY(i) + s * BR_FH, 0.35f, TN_STONE, w * 0.4f + 0.3f, w + 0.1f); }
    // the walls: one brace across each side, back and forth on the way up, and glass where a wall faces the open
    for (int n = 0; n < P.ne; n++) { const BsEdge& e = P.e[n]; const int h0 = bsH(e.cell[0]), h1 = e.cell[1] >= 0 ? bsH(e.cell[1]) : 0, lo = tmin(h0, h1), hi = tmax(h0, h1), tall = h0 > h1 ? 0 : 1, k = e.cell[tall]; const vec3 out = bsDir(e.side[tall]), al = norm(P.v[e.b] - P.v[e.a]);
        for (int i = 0; i < hi; i++) { const float wa = P.w[e.a][i], wb = P.w[e.b][i], ww = tmin(wa, wb); const bool flip = (i + n) & 1; const int a = flip ? e.b : e.a, b = flip ? e.a : e.b; vec3 p = at(a, bsY(i)), q = at(b, bsY(i + 1)); const vec3 u = norm(q - p); p += u * (0.62f * P.w[a][i]); q = q - u * (0.62f * P.w[b][i]);
            const float bw = tmax(1.0f, ww * 0.42f), bd = tmax(0.9f, ww * 0.38f), gs = 1.15f; const int d = brBar(IT_BUILTUP, TN_CHAR, p, q, out, bd, bw); brJoin(d, col[a][i], p, -u, out, bd * gs, bw * gs); brJoin(d, col[b][i], q, u, out, bd * gs, bw * gs);
            if (i < lo) continue; const float off = bd * 0.5f + 0.3f, x0 = -BS_S * 0.5f + wa * 0.5f + 0.03f, x1 = BS_S * 0.5f - wb * 0.5f - 0.03f, xm = (x0 + x1) * 0.5f; const bool belt = i % 12 == 11; const vec3 mid = (P.v[e.a] + P.v[e.b]) * 0.5f + V(0, bsY(i), 0) + out * off;
            for (int s = 0; s < 2; s++) { const float a0 = s ? xm + 0.01f : x0, a1 = s ? x1 : xm - 0.01f; const int g = brBox(IT_SKYDECK, belt ? TN_STONE : 0, mid + al * ((a0 + a1) * 0.5f) + Y * (BR_MOD * 0.5f), Y, BR_MOD - 0.02f, al, a1 - a0, out, 0.15f); if (!belt) dress(g, CL_GLASS, GLASS[k]);
                brJoin(col[s ? e.b : e.a][i], g, mid + al * (s ? x1 : x0) + Y * 2.5f, al * (s ? -1.0f : 1.0f), Y, 4.5f, 0.6f, J_MOMENT);   // (hung from its own column at its foot, free to slide past everything else)
                const int dn = e.cell[1 - tall]; const bool fall = dn >= 0 ? dn + 1 == k : k == 0 && e.side[0] == BS_FOOT;   // the waterfall, down the face above the step before
                if (fall && s) { const float ww2 = 5.0f; const int f = brBox(IT_SKYDECK, i % 3 == 1 ? TN_WHITE : TN_SKY, mid + al * (xm + ww2 * 0.5f + 0.02f) + out * 0.33f + Y * (BR_MOD * 0.5f), Y, BR_MOD - 0.02f, al, ww2, out, 0.4f); brJoin(g, f, mid + al * (xm + ww2 * 0.5f) + out * 0.08f + Y * (BR_MOD * 0.5f), out, Y, 10, 4, J_MOMENT); } } } }
    // the steps: three crossed slabs make a six-sided roof
    int deck[3]; for (int k = 0; k < BS_CELLS; k++) { const int h = bsH(k), o = k + 1 < BS_CELLS ? P.up[k] % 3 : 0; for (int r = 0; r < 3; r++) deck[r] = floorOf(k, h - 1, r, bsY(h) - 0.04f * ((r - o + 3) % 3), 0.6f, TN_STONE, 0.1f, 0.05f);
        for (int m = 0; m < 6; m++) { bool wall = false; for (int j = 0; j < BS_CELLS; j++) if (len2(P.c[k] + bsDir(m) * BS_D - P.c[j]) < 1 && bsH(j) > h) wall = true; if (wall) continue;   // a parapet wherever there is a drop
            const vec3 p = P.c[k] + bsDir(m) * (BS_D * 0.5f - 0.35f) + V(0, bsY(h), 0); const int q = brBox(IT_SKYDECK, TN_CREAM, p + Y * 0.75f, bsAlong(m), BS_S - 1.4f, Y, 1.5f, bsDir(m), 0.4f); brJoin(deck[m % 3], q, p, Y, bsAlong(m), 8, 0.4f, J_MOMENT); }
        if (k + 1 < BS_CELLS) bsGarden(k, deck); }
    // the crown: a cluster of crystals growing out of the summit
    { const float y = bsY(BR_N) + 0.3f; const int K = BS_CELLS - 1; auto crystal = [&](int on, vec3 foot, vec3 dir, float w, float h, int tint, float patch) { const vec3 u = norm(dir), sd = fabsf(u.y) > 0.99f ? X : norm(cross(u, Y)); vec3 p = foot; int last = on; const float ph[3] = { h * 0.55f, h * 0.3f, h * 0.15f };
            for (int s = 0; s < 3; s++) { const float ws = w * (s == 0 ? 1.0f : s == 1 ? 0.76f : 0.42f); const int q = brBar(IT_SKYDECK, 0, p, p + u * ph[s], sd, ws, ws); dress(q, CL_GLASS, tint); brJoin(last, q, p, u, sd, s ? ws : patch, s ? ws : patch); last = q; p += u * ph[s]; } return last; };
        const int hub = brBox(IT_BUILTUP, TN_CHAR, V(0, y + 2.5f, 0), X, 9, Y, 3, Z, 9); for (int j = 0; j < 6; j++) { const int v = P.cv[K][j]; const vec3 o = norm(P.v[v]); const vec3 a = at(v, y + 2.0f), b = o * 4.2f + V(0, y + 2.5f, 0); const int cap = brBox(IT_BUILTUP, TN_CHAR, at(v, y + 1.35f), X, 2.6f, Y, 3.3f, Z, 2.6f); brJoin(col[v][BR_N - 1], cap, at(v, y - 0.3f), Y, X, P.w[v][BR_N - 1] * 1.2f, P.w[v][BR_N - 1] * 1.2f);
            const vec3 a2 = a - o * 1.3f; const int arm = brBar(IT_BUILTUP, TN_CHAR, a2, b, Y, 2.2f, 1.6f); brJoin(cap, arm, a2, -o, Y, 2.2f, 1.6f); brJoin(arm, hub, b, -o, Y, 2.2f, 1.6f);
            crystal(cap, at(v, y + 3.0f), Y + o * (0.10f + 0.05f * (j & 1)), 6.5f, 34 + 9.0f * ((j * 2) % 5), j & 1 ? TN_YELLOW : TN_ORANGE, 2.6f); }
        int last = crystal(hub, V(0, y + 4, 0), Y, 11, 92, TN_YELLOW, 8); float my = y + 96; for (int s = 0; s < 2; s++) { const float e = 1.6f - 0.5f * s; const int q = brBox(IT_HSS, s ? TN_RED : TN_WHITE, V(0, my + 6, 0), Y, 12, X, e, Z, e); brJoin(last, q, V(0, my, 0), Y, X, e, e); last = q; my += 12; }
        const int q = brBox(IT_MULLION, TN_RED, V(0, my + 0.8f, 0), Y, 1.6f, X, 1.5f, Z, 1.5f); brJoin(last, q, V(0, my, 0), Y, X, 0.8f, 0.8f); }
    // the lobby: tall panes of glass standing between the feet of the outer columns
    for (int n = 0; n < P.ne; n++) { const BsEdge& e = P.e[n]; if (e.cell[1] >= 0) continue; const vec3 out = bsDir(e.side[0]), al = norm(P.v[e.b] - P.v[e.a]); const bool wet = e.cell[0] == 0 && e.side[0] == BS_FOOT; const int q = brBox(IT_SKYDECK, wet ? TN_SKY : 0, (P.v[e.a] + P.v[e.b]) * 0.5f + out * 9.6f + Y * 3.6f, al, BS_S + 9, Y, 7.2f, out, 0.4f); if (!wet) dress(q, CL_GLASS, TN_SLATE); brJoin(q, -1, V(g_P[q].pos.x, 0, g_P[q].pos.z), -Y, al, BS_S, 0.4f, J_ANCHOR); }
}
// where the self-test puts its 10-ton charges: against the outer columns, along the low side (1, 3) or all around (2), lv lengths up
static std::vector<vec3> bsCharges(int how, int lv) {
    std::vector<vec3> r; const BsPlan& P = g_bs; for (int v = 0; v < P.nv; v++) { const vec3 p = P.v[v]; if (P.top[v] <= lv) continue; int around = 0; for (int n = 0; n < P.ne; n++) if (P.e[n].a == v || P.e[n].b == v) { const int h = tmin(bsH(P.e[n].cell[0]), P.e[n].cell[1] >= 0 ? bsH(P.e[n].cell[1]) : 0); if (h <= lv) around++; } if (!around) continue;
        if (how != 2 && dot(p, bsDir(BS_FOOT + 4)) < 0) continue; r.push_back(p + norm(p) * (P.w[v][lv] * 0.7f + 0.3f) + V(0, bsY(lv) + 2.5f, 0)); } return r; }
static void siteBasalt() {
    brGround(); g_solid = true; { const vec3 p = bsDir(BS_FOOT) * (BS_D * 2.5f + 26); const float M = 1 / INCH; pave(GK_WATER, (p.x - 22) * M, (p.z - 14) * M, (p.x + 22) * M, (p.z + 14) * M); }
    buildBasalt(); brCity(); g_spawn = V(3, 0, 430); g_spawnPitch = 0.55f;
}
