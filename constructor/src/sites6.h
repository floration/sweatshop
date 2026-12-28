// sites6.h - 35. THE BRAID: 800 stories, 10,000 feet to the roof.
//
// Three glass towers wind around an empty middle like the strands of a rope, a little over one turn from the ground to the
// top, leaning in as they rise. Each strand carries its weight outside its skin, in four corner columns that are ten feet
// thick at the bottom. Rungs tie the strands together every 20 stories, and every 100 stories a town hangs between them, with
// lawns, houses and a square in the middle. Everything here is in meters.
//
// One piece of a strand is four stories high. Every story has its floor.
#pragma once
static const float BR_FH = 3.81f, BR_MOD = 4 * BR_FH, BR_Y0 = 8; static const int BR_N = 200, BR_TOWN = 25, BR_RUNG = 5;
static const float BR_SX[4] = { 1, 1, -1, -1 }, BR_SZ[4] = { 1, -1, -1, 1 };   // the corners, going round
struct BrAt { vec3 c, er, et; float a; };   // the middle of a strand, out from the axis, along the turn, half its width
static float brRadius(float t) { return 30 + 60 * powf(1 - t, 1.25f); }
static BrAt brAt(int k, float lv) { const float t = lv / BR_N, an = 2 * PI * (1.1f * t + k / 3.0f) + 0.5f; BrAt b; b.er = V(cosf(an), 0, sinf(an)); b.et = V(-sinf(an), 0, cosf(an)); b.a = 8 + 9 * (1 - t); b.c = b.er * brRadius(t) + V(0, BR_Y0 + lv * BR_MOD, 0); return b; }
// a box with sides along d0, d1, d2 that is joined to nothing yet
static int brBox(int item, int look, vec3 c, vec3 d0, float e0, vec3 d1, float e1, vec3 d2, float e2) {
    vec3 d[3] = { d0, d1, d2 }; float e[3] = { e0, e1, e2 }; int o[3] = { 0, 1, 2 }; for (int a = 0; a < 3; a++) for (int b = a + 1; b < 3; b++) if (e[o[b]] > e[o[a]] + 1e-3f) { int t = o[a]; o[a] = o[b]; o[b] = t; }
    vec3 c0 = d[o[0]], c1 = d[o[1]], c2 = cross(c0, c1); int pi = addPiece(item, ITEMS[item].mat, V(e[o[0]], e[o[1]], e[o[2]]) * 0.5f, c, matq(M3(c0, c1, c2)), true); g_P[pi].wet = 0; g_P[pi].look = look; gridInsert(pi); return pi; }
static void brJoin(int a, int b, vec3 p, vec3 n, vec3 t1, float e1, float e2, int type = J_SPLICE) { n = norm(n); t1 = norm(t1 - n * dot(t1, n)); makeJoint(a, b, p, n, t1, cross(n, t1), e1, e2, type); }
static int brBar(int item, int look, vec3 a, vec3 b, vec3 side, float w, float d) { vec3 u = norm(b - a); side = norm(side - u * dot(side, u)); return brBox(item, look, (a + b) * 0.5f, u, len(b - a), side, w, cross(u, side), d); }

// ------------------------------------------------------------------ the towns
struct BrSpot { vec3 o, x, z; };   // a place on a deck: x along it, z toward its outer edge
static int brPut(const BrSpot& s, int item, int look, float x0, float y0, float z0, float x1, float y1, float z1, int mode = FM_ADHESIVE) {
    int pi = boxAt(item, s.o + s.x * ((x0 + x1) * 0.5f) + V(0, (y0 + y1) * 0.5f, 0) + s.z * ((z0 + z1) * 0.5f), s.x, (x1 - x0) / INCH, V(0, 1, 0), (y1 - y0) / INCH, s.z, (z1 - z0) / INCH, mode); g_P[pi].look = look; return pi; }
static void brTree(const BrSpot& s, float x, float z, float h, int leaf) { const float r = h * 0.28f, t = tmax(0.35f, h * 0.06f); brPut(s, IT_LOG, TN_BROWN, x - t, 0.3f, z - t, x + t, h * 0.45f, z + t); brPut(s, IT_MATTRESS, leaf, x - r, h * 0.45f, z - r, x + r, h, z + r); }
static void brHouse(const BrSpot& s, float x, float z, float w, float d, float h, int wall, int roof) {
    const float t = 0.3f, y = 0.3f; for (int k = 0; k < 2; k++) { dress(brPut(s, IT_SKYDECK, wall, x - w, y, k ? z + d - t : z - d, x + w, y + h, k ? z + d : z - d + t), CL_LAP, wall); dress(brPut(s, IT_SKYDECK, wall, k ? x + w - t : x - w, y, z - d + t, k ? x + w : x - w + t, y + h, z + d - t), CL_LAP, wall); }
    const float rise = d * 0.7f, len2d = sqrtf(d * d + rise * rise) + 0.5f; for (int k = 0; k < 2; k++) { const float sg = k ? 1.0f : -1.0f; vec3 up = norm(V(0, rise, 0) - s.z * (sg * d)), n = cross(s.x, up); if (n.y < 0) n = -n;
        int pi = boxAt(IT_SKYDECK, s.o + s.x * x + s.z * (z + sg * d * 0.5f) + V(0, y + h + rise * 0.5f, 0) + n * 0.12f, s.x, (2 * w + 1) / INCH, up, len2d / INCH, n, 0.25f / INCH, FM_ADHESIVE); dress(pi, CL_SHINGLE, roof, up); } }
static void brFeature(int n, const BrSpot& hub, float H, int leaf);
static void brTown(int n, const BrSpot* bridge, const float* half, float wide, BrSpot hub, float hh) {
    static const int LEAF[7] = { TN_LEAF, TN_GREEN, TN_LEAF, TN_MUSTARD, TN_LEAF, TN_ORANGE, TN_GREEN }, ROOF[7] = { TN_CLAY, TN_SLATE, TN_BARN, TN_TEAL, TN_CHAR, TN_BROWN, TN_NAVY }; static const int WALL[4] = { TN_WHITE, TN_CREAM, TN_SAGE, TN_BIRCH };
    Joined strong(J_MOMENT); for (int k = 0; k < 3; k++) { const BrSpot& b = bridge[k]; const float L = half[k] - 7, W = wide * 0.5f;
        brPut(b, IT_SKYDECK, TN_LEAF, -L, 0, -W + 0.6f, L, 0.3f, -1.5f); brPut(b, IT_SKYDECK, TN_LEAF, -L, 0, 1.5f, L, 0.3f, W - 0.6f); brPut(b, IT_SKYDECK, TN_CREAM, -L, 0, -1.5f, L, 0.2f, 1.5f);
        for (int s = 0; s < 2; s++) brPut(b, IT_SKYDECK, TN_SKY, -L, 0, s ? W - 0.4f : -W, L, 1.5f, s ? W : -W + 0.4f);
        const int nh = tmax(1, (int)(L / 13)), nt = tmax(2, (int)(L / 6)); for (int i = 0; i < nh; i++) { const float x = -L + (i + 0.5f) * 2 * L / nh; brHouse(b, x, W * 0.5f + 0.6f, tmin(4.6f, L / nh * 0.6f), W * 0.24f, 3.4f + 2.6f * sri(2), WALL[sri(4)], ROOF[n]); }
        for (int i = 0; i < nt; i++) brTree(b, -L + (i + 0.5f) * 2 * L / nt, -W * 0.5f - 0.6f + (sr() - 0.5f) * W * 0.3f, 6 + sr() * 6, LEAF[n]); }
    const float H = hh * 0.92f; brPut(hub, IT_SKYDECK, n == 3 ? TN_CREAM : TN_LEAF, -H, 0, -H, H, 0.3f, H); brFeature(n, hub, H, LEAF[n]);
}
static void brFeature(int n, const BrSpot& hub, float H, int leaf) {   // what stands in the middle of a town, H meters to each side
    if (n == 0 || n == 3) { brPut(hub, IT_SKYDECK, TN_WHITE, -H * 0.62f, 0.3f, -H * 0.62f, H * 0.62f, 0.7f, H * 0.62f); brPut(hub, IT_SKYDECK, TN_SKY, -H * 0.56f, 0.7f, -H * 0.56f, H * 0.56f, 0.9f, H * 0.56f); }   // a pond, a swimming pool
    else if (n == 1) { brPut(hub, IT_LIME, 0, -2.5f, 0.3f, -2.5f, 2.5f, 2.3f, 2.5f); for (int s = 0; s < 3; s++) { const float r = 1.5f - 0.35f * s; brPut(hub, IT_LIME, 0, -r, 2.3f + s * 7, -r, r, 9.3f + s * 7, r); } }   // an obelisk
    else if (n == 2) { brPut(hub, IT_SKYDECK, TN_WHITE, -H * 0.75f, 0.3f, -0.15f, H * 0.75f, 0.36f, 0.15f); for (int s = 0; s < 2; s++) { const float x = s ? H * 0.75f : -H * 0.75f; for (int q = 0; q < 2; q++) brPut(hub, IT_SKYDECK, TN_WHITE, x - 0.12f, 0.3f, q ? 3.0f : -3.24f, x + 0.12f, 2.7f, q ? 3.24f : -3.0f); brPut(hub, IT_SKYDECK, TN_WHITE, x - 0.12f, 2.7f, -3.24f, x + 0.12f, 2.94f, 3.24f); } }   // a soccer field
    else if (n == 4) { for (int s = 0; s < 3; s++) { const float r = H * (0.6f - 0.17f * s); dress(brPut(hub, IT_SKYDECK, TN_SAGE, -r, 0.3f + s * 3.81f, -r, r, 0.3f + (s + 1) * 3.81f, r), CL_GLASS, TN_SAGE); } }   // a terraced greenhouse
    else if (n == 5) { for (int s = 0; s < 3; s++) { const float r = H * (0.5f - 0.13f * s); brPut(hub, IT_SKYDECK, s ? TN_RUST : TN_CREAM, -r, 0.3f + s * 2.6f, -r, r, 2.9f + s * 2.6f, r); } }   // a stepped temple of music
    else brTree(hub, 0, 0, 17, TN_GREEN);
    if (n != 2 && n != 6) for (int k = 0; k < 4; k++) brTree(hub, BR_SX[k] * H * 0.84f, BR_SZ[k] * H * 0.84f, 5, leaf);
}

// ------------------------------------------------------------------ the building
static void buildBraid() {
    static const int GLASS[3] = { TN_TEAL, TN_MUSTARD, TN_BLUE };
    // from the top down: what each level has to carry, and how thick that makes its columns
    static float w[BR_N + 2]; { double N = 9e7; for (int i = BR_N; i >= 0; i--) { const float a = 8 + 9 * (1 - (float)i / BR_N); w[i] = tmax(0.9f, sqrtf((float)(N / 4 / 62e6)));
        N += 9.81 * (4 * 5000.0 * w[i] * w[i] * BR_MOD * 1.62 + 4 * 250.0 * 0.5 * 4 * a * a + 8 * a * BR_MOD * 0.15 * 250); if (i % BR_RUNG == 0) N += 9.81 * 1650 * 9 * 1.8 * brRadius((float)i / BR_N); if (i % BR_TOWN == 0) N += 1.9e7; } w[BR_N + 1] = w[BR_N]; }
    auto post = [&](int k, float lv, int j) { BrAt b = brAt(k, lv); const int i = (int)lv; const float f = lv - i, r = b.a + 0.5f * (w[i] + (w[i + 1] - w[i]) * f); return b.c + b.er * (BR_SX[j] * r) + b.et * (BR_SZ[j] * r); };
    static int col[3][BR_N][4], node[3][BR_N + 1];
    for (int k = 0; k < 3; k++) for (int i = 0; i < BR_N; i++) for (int j = 0; j < 4; j++) { BrAt b = brAt(k, i + 0.5f); vec3 p0 = post(k, (float)i, j), p1 = post(k, i + 1.0f, j); const float ww = w[i];
        const int c = col[k][i][j] = brBar(IT_BUILTUP, TN_CHAR, p0, p1, b.er, ww, ww);
        if (i) brJoin(col[k][i - 1][j], c, p0, V(0, 1, 0), b.er, ww, ww);
        else { const float s = ww * 2.6f, m = ww * 7.2f; int foot = brBox(IT_BUILTUP, TN_GRAY, p0 - V(0, 2, 0), b.er, s, V(0, 1, 0), 4, b.et, s), mat = brBox(IT_FOOTING, 0, p0 - V(0, 6, 0), b.er, m, V(0, 1, 0), 4, b.et, m);   // a steel shoe on a slab of concrete
            brJoin(foot, c, p0, V(0, 1, 0), b.er, ww, ww); brJoin(mat, foot, p0 - V(0, 4, 0), V(0, 1, 0), b.er, s, s, J_WELD); brJoin(mat, -1, V(p0.x, 0, p0.z), V(0, -1, 0), b.er, m, m, J_GROUNDCAST); } }
    // floors: every story. The four corners sit on the columns
    for (int k = 0; k < 3; k++) for (int i = 0; i <= BR_N; i++) for (int s = 0; s < (i < BR_N ? 4 : 1); s++) { BrAt b = brAt(k, i + s * 0.25f); const bool deck = !s && i && i % BR_TOWN == 0; const float th = deck ? 2.0f : 0.5f;
        const int f = brBox(IT_SKYDECK, i == BR_N ? TN_CHAR : TN_STONE, b.c - V(0, th * 0.5f, 0), b.er, 2 * b.a, V(0, 1, 0), th, b.et, 2 * b.a); if (!s) node[k][i] = f;
        for (int j = 0; j < 4; j++) { vec3 out = norm(b.er * BR_SX[j] + b.et * BR_SZ[j]); brJoin(f, col[k][tmin(i, BR_N - 1)][j], b.c + b.er * (BR_SX[j] * b.a) + b.et * (BR_SZ[j] * b.a) - V(0, th * 0.5f, 0), out, V(0, 1, 0), tmax(th, 0.9f), tmin(3.0f, w[i] * 1.2f)); } }
    for (int k = 0; k < 3; k++) for (int i = 0; i < BR_N; i++) { BrAt b0 = brAt(k, (float)i), b1 = brAt(k, i + 1.0f);
        for (int f = 0; f < 4; f++) { const int g = (f + 1) & 3; const bool flip = (i + f) & 1; const int lo = flip ? g : f, hi = flip ? f : g; vec3 p = post(k, (float)i, lo), q = post(k, i + 1.0f, hi), u = norm(q - p); const float ww = w[i], tr = ww * 0.62f;   // one brace across each side, back and forth on the way up
            vec3 out = norm(b0.er * (BR_SX[f] + BR_SX[g]) + b0.et * (BR_SZ[f] + BR_SZ[g])); p += u * tr; q = q - u * tr; const float bw = ww * 0.6f, bd = ww * 0.54f, gs = 1.15f; const int d = brBar(IT_BUILTUP, TN_CHAR, p, q, out, bd, bw);
            brJoin(d, col[k][i][lo], p, -u, out, bd * gs, bw * gs); brJoin(d, col[k][i][hi], q, u, out, bd * gs, bw * gs);   // (gravity tries to unwind the braid, and it is these that stop it)
            for (int s = 0; s < 2; s++) {   // two sheets of curtain wall, leaning along with the strand
                auto edge = [&](const BrAt& b, float v) { const float x = BR_SX[f] + (BR_SX[g] - BR_SX[f]) * v, z = BR_SZ[f] + (BR_SZ[g] - BR_SZ[f]) * v; return b.c + b.er * (x * b.a) + b.et * (z * b.a); };
                vec3 A = edge(b0, s * 0.5f), B = edge(b0, s * 0.5f + 0.5f), C = edge(b1, s * 0.5f), D = edge(b1, s * 0.5f + 0.5f); vec3 bm = (A + B) * 0.5f, tm = (C + D) * 0.5f, up = norm(tm - bm), hz = (B - A) + (D - C); const float wd = len(hz) * 0.5f; hz = norm(hz - up * dot(hz, up)); vec3 n = cross(hz, up); if (dot(n, out) < 0) n = -n;
                const int g2 = brBox(IT_SKYDECK, 0, (bm + tm) * 0.5f + n * 0.09f, up, len(tm - bm) - 0.02f, hz, wd - 0.02f, n, 0.15f); dress(g2, CL_GLASS, GLASS[k], up);
                brJoin(node[k][i], g2, bm - V(0, 0.25f, 0), out, hz, wd, 0.5f, J_MOMENT); } } }   // (fixed at the bottom only and free to slide past the floor above, like real curtain wall, so the frame can sway without breaking it)
    // the rungs between the strands, and the towns
    for (int i = BR_RUNG; i <= BR_N; i += BR_RUNG) { const int ci = tmin(i, BR_N - 1); const float R = brRadius((float)i / BR_N); if (i % BR_TOWN || i == BR_N) for (int k = 0; k < 3; k++) { const int k2 = (k + 1) % 3; vec3 a = post(k, (float)i, 3), b = post(k2, (float)i, 2), u = norm(b - a); const float ww = w[i] * 0.55f, h = 1.6f + R * 0.032f, wd = 1.0f + R * 0.011f; a += u * ww; b = b - u * ww;
            const int r = brBox(IT_HSS, TN_WHITE, (a + b) * 0.5f, u, len(b - a), V(0, 1, 0), h, cross(u, V(0, 1, 0)), wd); brJoin(r, col[k][ci][3], a, -u, V(0, 1, 0), h, wd); brJoin(r, col[k2][ci][2], b, u, V(0, 1, 0), h, wd); }
        else { BrSpot br[3]; float half[3]; int dk[3]; const float wide = R * 0.27f, hh = R * 0.18f; vec3 mid = V(0, BR_Y0 + i * BR_MOD, 0); BrSpot hub; hub.o = mid; hub.x = V(1, 0, 0); hub.z = V(0, 0, 1);
            for (int k = 0; k < 3; k++) { BrAt a = brAt(k, (float)i), b = brAt((k + 1) % 3, (float)i); vec3 d = b.c - a.c; const float D = len(d), L = D - 2 * a.a / 0.866f + 1; d = d / D; vec3 m = (a.c + b.c) * 0.5f, out = norm(m - mid);
                dk[k] = brBox(IT_SKYDECK, TN_STONE, m - V(0, 1, 0), d, L, V(0, 1, 0), 2, out, wide); brJoin(dk[k], node[k][i], m - d * (L * 0.5f) - V(0, 1, 0), -d, V(0, 1, 0), 2, wide * 0.7f); brJoin(dk[k], node[(k + 1) % 3][i], m + d * (L * 0.5f) - V(0, 1, 0), d, V(0, 1, 0), 2, wide * 0.7f);
                br[k].o = m; br[k].x = d; br[k].z = out; half[k] = L * 0.5f; if (!k) { hub.x = d; hub.z = out; } }
            const int hb = brBox(IT_SKYDECK, TN_STONE, mid - V(0, 1, 0), hub.x, 2 * hh, V(0, 1, 0), 2, hub.z, 2 * hh);
            for (int k = 0; k < 3; k++) { vec3 out = br[k].z; const float r0 = hh * 1.02f, r1 = len(br[k].o - mid) - wide * 0.5f, sw = hh * 0.8f; const int sp = brBox(IT_SKYDECK, TN_CREAM, mid + out * ((r0 + r1) * 0.5f) - V(0, 1, 0), out, r1 - r0, V(0, 1, 0), 2, br[k].x, sw);
                brJoin(sp, hb, mid + out * r0 - V(0, 1, 0), -out, V(0, 1, 0), 2, sw); brJoin(sp, dk[k], mid + out * r1 - V(0, 1, 0), out, V(0, 1, 0), 2, sw); }
            brTown(i / BR_TOWN - 1, br, half, wide, hub, hh); } }
    // the crown: three ribs bend together over the gap and hold up a lantern
    const float yt = BR_Y0 + BR_N * BR_MOD; int hold; { vec3 c = V(0, yt + 62, 0); hold = brBox(IT_BUILTUP, TN_YELLOW, c, V(1, 0, 0), 9, V(0, 1, 0), 5, V(0, 0, 1), 9); }
    for (int k = 0; k < 3; k++) { BrAt b = brAt(k, (float)BR_N); vec3 pt0 = b.c; int last = node[k][BR_N]; for (int s = 1; s <= 4; s++) { const float f = s / 4.0f; vec3 q = b.er * (30 * (1 - f * f) + 3.6f * f * f) + V(0, yt + 59.5f * (f + 0.35f * f * (1 - f)), 0); const int r = brBar(IT_HSS, TN_YELLOW, pt0, q, b.et, 3.2f, 3.2f - 0.3f * s); brJoin(last, r, pt0, s == 1 ? V(0, 1, 0) : q - pt0, b.et, 3.2f, 3.2f); last = r; pt0 = q; } brJoin(last, hold, pt0, V(0, 1, 0), b.et, 3, 2.4f); }
    { int last = hold; float y = yt + 64.5f; for (int s = 0; s < 3; s++) { const float e = 13.0f - 3 * s, an = 0.5f + s * PI / 6; vec3 x = V(cosf(an), 0, sinf(an)), z = V(-sinf(an), 0, cosf(an)); const int q = brBox(IT_SKYDECK, 0, V(0, y + e * 0.5f, 0), x, e, V(0, 1, 0), e, z, e); dress(q, CL_GLASS, TN_YELLOW); brJoin(last, q, V(0, y, 0), V(0, 1, 0), x, 7.0f - s, 7.0f - s); last = q; y += e; }
      for (int s = 0; s < 4; s++) { const float e = 2.0f - 0.4f * s; const int q = brBox(IT_HSS, s & 1 ? TN_WHITE : TN_RED, V(0, y + 6, 0), V(0, 1, 0), 12, V(1, 0, 0), e, V(0, 0, 1), e); brJoin(last, q, V(0, y, 0), V(0, 1, 0), V(1, 0, 0), e, e); last = q; y += 12; }
      const int q = brBox(IT_MULLION, TN_RED, V(0, y + 0.8f, 0), V(1, 0, 0), 1.5f, V(0, 1, 0), 1.6f, V(0, 0, 1), 1.5f); brJoin(last, q, V(0, y, 0), V(0, 1, 0), V(1, 0, 0), 0.8f, 0.8f); }
}
static const float BR_G = 115; static const int BR_NB = 8;   // a city block, and how many of them each way
static void brGround() {
    g_world = 3900; setGridCell(12.0f); g_pad = 150; g_org = V(0, 0, 0); g_rot = 0; const float M = 1 / INCH, G = BR_G; const int NB = BR_NB;
    // a city to stand in: sidewalks, a grid of streets, a park around the foot of it
    pave(GK_WALK, -(NB + 0.5f) * G * M, -(NB + 0.5f) * G * M, (NB + 0.5f) * G * M, (NB + 0.5f) * G * M);
    for (int i = -NB; i <= NB + 1; i++) { const float c = (i - 0.5f) * G * M, w = 9 * M, e = (NB + 0.5f) * G * M; pave(GK_ASPHALT, c - w, -e, c + w, e); pave(GK_ASPHALT, -e, c - w, e, c + w); }
    pave(GK_GRASS, -1.42f * G * M, -1.42f * G * M, 1.42f * G * M, 1.42f * G * M); pave(GK_WALK, -8 * M, -1.42f * G * M, 8 * M, 1.42f * G * M); pave(GK_WALK, -1.42f * G * M, -8 * M, 1.42f * G * M, 8 * M); pave(GK_WALK, -50 * M, -50 * M, 50 * M, 50 * M); pave(GK_WATER, -34 * M, -34 * M, 34 * M, 34 * M);
}
static void brCity() { const float M = 1 / INCH, G = BR_G; const int NB = BR_NB;
    static const int TINT[6] = { TN_SLATE, TN_CREAM, TN_NAVY, TN_CLAY, TN_GRAY, TN_SAGE };
    for (int i = -NB; i <= NB; i++) for (int j = -NB; j <= NB; j++) { const float r = sqrtf((float)(i * i + j * j)); if (r < 2.1f || r > NB || sr() < 0.42f || (i == 0 && j > 0)) continue; const float w = 24 + sr() * 14, d = 24 + sr() * 14, h = BR_FH * (float)(int)(8 + sr() * sr() * 46 * (1.25f - r / NB)); const int tn = TINT[sri(6)];
        BrSpot s; s.o = V(i * G, 0, j * G); s.x = V(1, 0, 0); s.z = V(0, 0, 1); brPut(s, IT_FOOTING, 0, -w - 2, 0, -d - 2, w + 2, 1.4f, d + 2, FM_NAILS); const float t = 0.6f, y = 1.4f;
        for (int k = 0; k < 2; k++) { dress(brPut(s, IT_SKYDECK, tn, -w, y, k ? d - t : -d, w, y + h, k ? d : -d + t), CL_GLASS, tn); dress(brPut(s, IT_SKYDECK, tn, k ? w - t : -w, y, -d + t, k ? w : -w + t, y + h, d - t), CL_GLASS, tn); }
        brPut(s, IT_SKYDECK, TN_STONE, -w + t, y + h * 0.5f, -d + t, w - t, y + h * 0.5f + t, d - t); brPut(s, IT_SKYDECK, TN_CHAR, -w, y + h, -d, w, y + h + 0.8f, d); if (sr() < 0.5f) brPut(s, IT_SKYDECK, TN_GRAY, -w * 0.4f, y + h + 0.8f, -d * 0.4f, w * 0.3f, y + h + 6, d * 0.3f); }
    for (int k = 0; k < 14; k++) { At t((k & 1 ? 4.5f : -4.5f) * M + (k % 4 < 2 ? 1.5f : 2.5f) * G * M, 0, (-420 + k * 62) * M, k & 1 ? 0 : 2); kCar(k % 3 ? (k & 1 ? TN_BLUE : TN_RED) : TN_WHITE); }
}
static void siteBraid() { brGround(); buildBraid(); brCity(); g_spawn = V(3, 0, 430); g_spawnPitch = 0.55f; }
