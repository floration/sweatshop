// kit.h - the parts the premade sites are put together from: painted ground, sloped and round work, wall panels cut around
// their openings, gable roofs, trim, furniture, vehicles, whole houses. Inches around g_org, turned by g_rot; the front of
// everything is its +z side and y is up, like in the site files.
#pragma once

// ------------------------------------------------------------------ painted ground: roads, lawns, water. Looks only, the ground is flat
enum { GK_DIRT, GK_GRASS, GK_ASPHALT, GK_WALK, GK_LINE, GK_YELLOW, GK_WATER, GK_GRAVEL, GK_COUNT };
static const vec3 GK_COL[GK_COUNT] = { { .52f, .42f, .31f }, { .33f, .47f, .2f }, { .2f, .2f, .21f }, { .62f, .61f, .58f }, { .85f, .85f, .82f }, { .85f, .65f, .12f }, { .1f, .24f, .3f }, { .5f, .48f, .44f } };
static const int GK_MAT[GK_COUNT] = { 1, 14, 7, 7, 7, 7, 39, 1 };
struct Pave { float x0, z0, x1, z1; int kind; }; struct GroundQ { float x0, z0, x1, z1; int kind; };
static std::vector<Pave> g_pave; static std::vector<GroundQ> g_groundQ; static float g_pad = 45; static vec3 g_spawn = { 0, 0, 8 }; static float g_spawnPitch = -0.08f;
static u32 g_sr = 77; static float sr() { g_sr = g_sr * 1664525u + 1013904223u; return ((g_sr >> 8) & 0xffff) / 65536.0f; } static int sri(int n) { return tmin(n - 1, (int)(sr() * n)); }   // the same site comes out the same every time
static void resetGround() { g_pave.clear(); g_groundQ.clear(); g_pad = 45; g_spawn = V(0, 0, 8); g_spawnPitch = -0.08f; }
static void pave(int kind, float x0, float z0, float x1, float z1) { vec3 a = atIn(x0, 0, z0), b = atIn(x1, 0, z1); Pave p = { tmin(a.x, b.x), tmin(a.z, b.z), tmax(a.x, b.x), tmax(a.z, b.z), kind }; g_pave.push_back(p); g_groundQ.clear(); }
static int groundKindAt(float x, float z) { int k = fabsf(x) < g_pad && fabsf(z) < g_pad ? GK_DIRT : GK_GRASS; for (const Pave& p : g_pave) if (x > p.x0 && x < p.x1 && z > p.z0 && z < p.z1) k = p.kind; return k; }
static void layGround() {   // cut the ground into rectangles of one kind each, so nothing lies on top of anything else and flickers
    const float G = 1800; std::vector<float> xs, zs; float base[4] = { -G, -g_pad, g_pad, G }; for (float b : base) { xs.push_back(b); zs.push_back(b); }
    for (Pave& p : g_pave) { p.x0 = clampf(p.x0, -G, G); p.x1 = clampf(p.x1, -G, G); p.z0 = clampf(p.z0, -G, G); p.z1 = clampf(p.z1, -G, G); xs.push_back(p.x0); xs.push_back(p.x1); zs.push_back(p.z0); zs.push_back(p.z1); }
    auto uniq = [](std::vector<float>& v) { std::sort(v.begin(), v.end()); size_t n = 0; for (size_t i = 0; i < v.size(); i++) if (!n || v[i] - v[n - 1] > 0.002f) v[n++] = v[i]; v.resize(n); }; uniq(xs); uniq(zs);
    g_groundQ.clear(); std::vector<GroundQ> prev, row;
    for (size_t j = 0; j + 1 < zs.size(); j++) { row.clear(); float zm = (zs[j] + zs[j + 1]) * 0.5f;
        for (size_t i = 0; i + 1 < xs.size(); i++) { int k = groundKindAt((xs[i] + xs[i + 1]) * 0.5f, zm); if (!row.empty() && row.back().kind == k) row.back().x1 = xs[i + 1]; else { GroundQ q = { xs[i], zs[j], xs[i + 1], zs[j + 1], k }; row.push_back(q); } }
        for (GroundQ& q : row) for (size_t m = 0; m < prev.size(); m++) if (prev[m].kind == q.kind && prev[m].x0 == q.x0 && prev[m].x1 == q.x1) { q.z0 = prev[m].z0; prev[m] = prev.back(); prev.pop_back(); break; }
        g_groundQ.insert(g_groundQ.end(), prev.begin(), prev.end()); prev = row; }
    g_groundQ.insert(g_groundQ.end(), prev.begin(), prev.end());
}

// ------------------------------------------------------------------ placing things
static int pt(int item, int look, float x0, float y0, float z0, float x1, float y1, float z1, int mode = FM_NONE, bool rb = false) { int pi = putIn(item, x0, y0, z0, x1, y1, z1, mode, rb); g_P[pi].look = look; return pi; }
struct At { vec3 o; int r; At(float x, float y, float z, int rot = 0) { o = g_org; r = g_rot; g_org = atIn(x, y, z); g_rot = (g_rot + rot) & 3; } ~At() { g_org = o; g_rot = r; } };   // moves and turns the local frame while it lives
struct Joined { int o; Joined(int t) { o = g_jointOverride; g_jointOverride = t; } ~Joined() { g_jointOverride = o; } };   // every joint made while it lives is of this type
enum { CL_LAP, CL_SHINGLE, CL_BATTEN, CL_GLASS };   // the last: curtain wall, a row of windows for every 12'-6" story
static int dress(int pi, int kind, int tint, vec3 up = V(0, 1, 0)) {   // siding, shingles or battens painted on a piece; up: the way up the wall or roof
    int a = 0; float m = -1; for (int c = 0; c < 3; c++) { float d = fabsf(dot(mcol(g_P[pi].R, c), up)); if (d > m) { m = d; a = c; } } g_P[pi].look = tint | (a + 1) << 5 | kind << 7; return pi;
}
static int boxAt(int item, vec3 c, vec3 d0, float e0, vec3 d1, float e1, vec3 d2, float e2, int mode, bool rb = false) {   // a box of any orientation: center in meters, axes, sizes in inches
    vec3 d[3] = { d0, d1, d2 }; float e[3] = { e0, e1, e2 }; int o[3] = { 0, 1, 2 }; for (int a = 0; a < 3; a++) for (int b = a + 1; b < 3; b++) if (e[o[b]] > e[o[a]] + 1e-3f) { int t = o[a]; o[a] = o[b]; o[b] = t; }
    vec3 c0 = d[o[0]], c1 = d[o[1]], c2 = cross(c0, c1); if (dot(c2, d[o[2]]) < 0) c2 = cross(c0, c1); return placePiece(item, V(e[o[0]], e[o[1]], e[o[2]]) * (0.5f * INCH), c, matq(M3(c0, c1, c2)), rb, mode, true);
}
// a board or sheet from x0 to x1 whose underside runs from (za, ya) to (zb, yb)
static int tilt(int item, int look, float x0, float x1, float za, float ya, float zb, float yb, float th, int mode, int kind = -1, bool rb = false) {
    vec3 a = atIn((x0 + x1) * 0.5f, ya, za), b = atIn((x0 + x1) * 0.5f, yb, zb), s = norm(b - a), x = turnIn(1, 0, 0), n = cross(s, x); if (n.y < 0) n = -n;
    int pi = boxAt(item, (a + b) * 0.5f + n * (th * 0.5f * INCH), x, x1 - x0, s, len(b - a) / INCH, n, th, mode, rb); g_P[pi].look = look; if (kind >= 0) dress(pi, kind, look, s); return pi;
}
// a bar w wide sideways between two points lying on the faces it runs into: upright faces, or level ones where ea, eb are 1.
// Its ends are square, so it is pulled back until just the leading edge bites half an inch into the face
static int strut(int item, int look, float ax, float ay, float az, float bx, float by, float bz, float w, float t, int mode, int ea = 0, int eb = 0) {
    vec3 a = atIn(ax, ay, az), b = atIn(bx, by, bz), s = norm(b - a), side = cross(V(0, 1, 0), s); if (len(side) < 0.01f) side = turnIn(1, 0, 0); side = norm(side);
    const float up = fabsf(s.y), fl = sqrtf(tmax(0.0f, 1 - up * up)); auto back = [&](int e) { return tmax(0.0f, (t * 0.5f * (e ? fl : up) - 0.5f) / tmax(e ? up : fl, 0.2f)) * INCH; }; a += s * back(ea); b = b - s * back(eb);
    int pi = boxAt(item, (a + b) * 0.5f, s, len(b - a) / INCH, side, w, cross(s, side), t, mode); g_P[pi].look = look; return pi;
}
// a ring of n flat staves, r to the middle of an outer face; skip leaves out skipN of them from number skip on (0 is the first one counterclockwise of the front)
static void ringOf(int item, int look, float cx, float cz, float r, float t, int n, float y0, float y1, int mode, bool rb = false, int skip = -1, int skipN = 1, int kind = -1) {
    const float tn = tanf(PI / n), ex = tmin(t * tn, 1.0f / sinf(2 * PI / n)), w = 2 * ((r - t) * tn + ex);
    for (int k = 0; k < n; k++) { if (skip >= 0 && ((k - skip + n) % n) < skipN) continue; float a = 2 * PI * (k + 0.5f) / n - PI / n; vec3 out = turnIn(sinf(a), 0, cosf(a)), side = turnIn(cosf(a), 0, -sinf(a));
        int pi = boxAt(item, atIn(cx + sinf(a) * (r - t * 0.5f), (y0 + y1) * 0.5f, cz + cosf(a) * (r - t * 0.5f)), side, w, V(0, 1, 0), y1 - y0, out, t, mode, rb); g_P[pi].look = look; if (kind >= 0) dress(pi, kind, look); }
}
// a round roof: rings stepping in as they go up, and a cap. round 0 makes a cone, 1 a dome
static float roundRoof(int item, int look, float cx, float cz, float r, float y, float h, int n, int steps, float round, int mode, int kind = -1) {
    auto rad = [&](int s) { float f = (float)s / steps; const float dome = sqrtf(tmax(0.0f, 1 - f * f)); return r * (1 - f + (dome - 1 + f) * round); }; const float dh = h / steps;
    for (int s = 0; s < steps; s++) { float a = rad(s), b = rad(s + 1); if (s == steps - 1 || a < 16) { float q = tmax(4.0f, a * 0.78f); int pi = pt(item, look, cx - q, y, cz - q, cx + q, y + dh, cz + q, mode); if (kind >= 0) dress(pi, kind, look); return y + dh; }
        ringOf(item, look, cx, cz, a, tmin(a - 3, a - b + 6), n, y, y + dh, mode, false, -1, 1, kind); y += dh; }
    return y;
}
// a wall of panels along x (ax 0) or z (ax 2), cut around its openings (measured up from yo)
static void panelWall(int item, int kind, int tint, int ax, float a0, float a1, float y0, float y1, float t0, float t1, const Open* op, int nop, float yo, float maxW, int mode, bool rb = false) {
    std::vector<float> br; br.push_back(a0); br.push_back(a1); for (int i = 0; i < nop; i++) { if (op[i].u0 > a0 && op[i].u0 < a1) br.push_back(op[i].u0); if (op[i].u1 > a0 && op[i].u1 < a1) br.push_back(op[i].u1); } std::sort(br.begin(), br.end());
    auto put = [&](float a, float b, float lo, float hi) { if (hi - lo < 0.6f) return; int pi = ax == 0 ? putIn(item, a, lo, t0, b, hi, t1, mode, rb) : putIn(item, t0, lo, a, t1, hi, b, mode, rb); g_P[pi].look = tint; if (kind >= 0) dress(pi, kind, tint); };
    for (size_t i = 0; i + 1 < br.size(); i++) { float u = br[i], v = br[i + 1]; if (v - u < 0.6f) continue; const Open* o = 0; for (int k = 0; k < nop; k++) if (op[k].u0 < (u + v) * 0.5f && op[k].u1 > (u + v) * 0.5f) o = &op[k];
        int n = tmax(1, (int)ceilf((v - u) / maxW - 0.01f)); for (int k = 0; k < n; k++) { float a = u + (v - u) * k / n, b = u + (v - u) * (k + 1) / n; if (!o) put(a, b, y0, y1); else { put(a, b, y0, yo + o->y0); put(a, b, yo + o->y1, y1); } } }
}
static void trimOpen(int ax, const Open& o, float yo, float t, float out, int tint, bool door = false) {   // casing around an opening on the wall face at t, standing out by `out`
    const float a = tmin(t, t + out), b = tmax(t, t + out), y0 = yo + o.y0, y1 = yo + o.y1; auto put = [&](float u0, float u1, float lo, float hi) { if (ax == 0) pt(IT_1X6, tint, u0, lo, a, u1, hi, b, FM_SCREWS); else pt(IT_1X6, tint, a, lo, u0, b, hi, u1, FM_SCREWS); };
    put(o.u0 - 4, o.u1 + 4, y1, y1 + 4.5f); put(o.u0 - 3.5f, o.u0, y0, y1); put(o.u1, o.u1 + 3.5f, y0, y1); if (!door) put(o.u0 - 4, o.u1 + 4, y0 - 3, y0);
}
static void deckOf(int item, int look, float x0, float x1, float z0, float z1, float y, float th, float mw, float md, int mode, bool rb = false) {   // sheets, slabs or planks over a rectangle
    int nx = tmax(1, (int)ceilf((x1 - x0) / mw - 0.01f)), nz = tmax(1, (int)ceilf((z1 - z0) / md - 0.01f));
    for (int i = 0; i < nx; i++) for (int j = 0; j < nz; j++) pt(item, look, x0 + (x1 - x0) * i / nx, y, z0 + (z1 - z0) * j / nz, x0 + (x1 - x0) * (i + 1) / nx, y + th, z0 + (z1 - z0) * (j + 1) / nz, mode, rb);
}

// ------------------------------------------------------------------ gable roofs. The ridge runs along x from 0 to L; the walls it stands on are D apart, their tops at y
struct Roof { int raf; float rw, rd, sp; int cho; float cd; int post; float pw; int sheet; float st; int kind, tint; int gItem; float gT; int gKind, gTint; float gRow, ov, oe; int trim, mode; bool chords; float maxL; bool flush0, flush1; float split; };   // flush: no overhang at that end; split: the tie beams are spliced this far either side of the middle
static Roof houseRoof(int tint, int gKind, int gTint) { Roof r = { IT_2X8, 1.5f, 7.25f, 24, IT_2X8, 7.25f, IT_2X4, 3.5f, IT_PLY, 0.75f, CL_SHINGLE, tint, IT_OSB, 0.4375f, gKind, gTint, 12, 14, 12, TN_WHITE, FM_STRAPS, true, 96 }; return r; }
static Roof timberRoof(int tint, int gItem, float gT, int gKind, int gTint) { Roof r = { IT_GLULAM, 5.125f, 12, 96, IT_GLULAM, 12, IT_GLULAM, 5.125f, IT_PLY, 1.5f, CL_SHINGLE, tint, gItem, gT, gKind, gTint, 24, 18, 14, 0, FM_THRUBOLT, true, 100 }; return r; }
static void gable(float L, float D, float y, float rise, const Roof& R) {
    // a masonry end wall stands on the wall below, inside the roof's length, with the first truss just clear of it; a thin skin hangs on the end truss
    const bool thick = R.gItem >= 0 && R.gT > 2.5f; const float X0 = thick ? R.gT + 0.6f : 0, XW = L - 2 * X0 - R.rw;
    const float s = rise / (D * 0.5f), cs = 1 / sqrtf(1 + s * s), yj = y + (R.chords ? R.cd : 0), dip = 0.8f, off = R.rd / cs, m = D * 0.5f; const int n = tmax(1, (int)roundf(XW / R.sp)); const float p = XW / n;
    const float skin = R.gItem >= 0 && !thick ? R.gT : 0, xa = R.flush0 ? -skin : -R.oe, xb = L + (R.flush1 ? skin : R.oe);
    auto under = [&](float z) { return yj - dip + s * z; };   // underside of the rafters, z in from the eave
    const float ridge = under(m);
    for (int k = 0; k <= n; k++) { float x = X0 + p * k;
        if (R.chords) { if (R.split > 0) { pt(R.cho, 0, x, y, 0, x + R.rw, yj, m - R.split, R.mode); pt(R.cho, 0, x, y, m - R.split, x + R.rw, yj, m + R.split, R.mode); pt(R.cho, 0, x, y, m + R.split, x + R.rw, yj, D, R.mode); } else pt(R.cho, 0, x, y, 0, x + R.rw, yj, D, R.mode);
            pt(R.post, 0, x, yj, m - R.pw * 0.5f, x + R.rw, ridge, m + R.pw * 0.5f, R.mode);
            if (D > 260) for (int q = 0; q < 2; q++) { float z = q ? D * 0.75f : D * 0.25f; pt(R.post, 0, x, yj, z - R.pw * 0.5f, x + R.rw, under(D * 0.25f) + 0.5f, z + R.pw * 0.5f, R.mode); } } }
    const int ns = tmax(1, (int)ceilf(L / tmax(192.0f, R.sp * 2) - 0.01f)); for (int k = 0; k < ns; k++) pt(R.rw > 3 ? R.raf : IT_2X10, 0, k ? X0 + p * ((n * k) / ns) + R.rw * 0.5f : X0, ridge, m - R.rw * 0.5f, k == ns - 1 ? X0 + XW + R.rw : X0 + p * ((n * (k + 1)) / ns) + R.rw * 0.5f, ridge + R.rd + 1, m + R.rw * 0.5f, R.mode);
    for (int k = 0; k <= n; k++) { float x = X0 + p * k, zt = m - R.rw * 0.5f + 0.6f;
        tilt(R.raf, 0, x, x + R.rw, -R.ov, under(-R.ov), zt, under(zt), R.rd, R.mode); tilt(R.raf, 0, x, x + R.rw, D + R.ov, under(-R.ov), D - zt, under(zt), R.rd, R.mode); }
    const float len1 = (m + R.ov) / cs; const int nr = tmax(1, (int)ceilf(len1 / 60 - 0.01f)), per = tmax(1, (int)floorf(R.maxL / p + 0.01f)), nc = (n + per - 1) / per;
    auto brk = [&](int c) { return c <= 0 ? xa : c >= nc ? xb : X0 + p * (c * per) + R.rw * 0.5f; };   // the sheets break over the middle of a rafter
    for (int h = 0; h < 2; h++) for (int r = 0; r < nr; r++) for (int c = 0; c < nc; c++) { float za = -R.ov + (m + R.ov - 0.2f) * r / nr, zb = -R.ov + (m + R.ov - 0.2f) * (r + 1) / nr, x0 = brk(c), x1 = brk(c + 1);
        tilt(R.sheet, R.tint, x0, x1, h ? D - za : za, under(za) + off, h ? D - zb : zb, under(zb) + off, R.st, FM_SCREWS, R.kind); }
    { const int nk = tmax(1, (int)ceilf((xb - xa) / 180 - 0.01f)); const float za = m - 5.4f * cs, zb = m - 0.15f, yo = off + R.st / cs;   // two cap boards along the ridge
        for (int h = 0; h < 2; h++) for (int k = 0; k < nk; k++) tilt(IT_1X6, R.tint, xa + (xb - xa) * k / nk, xa + (xb - xa) * (k + 1) / nk, h ? D - za : za, under(za) + yo, h ? D - zb : zb, under(zb) + yo, 0.75f, FM_SCREWS); }
    for (int e = 0; e < 2; e++) { if (R.gItem >= 0) { float t0 = thick ? (e ? L - R.gT : 0) : e ? L : -R.gT, t1 = t0 + R.gT; const int gm = thick ? FM_NAILS : FM_SCREWS; const float lap = thick ? 0.3f : 0;
            for (float h = y; ; h += R.gRow) { float z0 = tmax(0.0f, (h + R.gRow - (yj - dip + off)) / s + lap); if (z0 > m - 6) { z0 = (h - (yj - dip + off)) / s + 3; if (z0 < m - 4 && z0 > 0) { int pi = pt(R.gItem, R.gTint, t0, h, z0 + (m - z0) * 0.5f, t1, h + (m - z0) * s * 0.5f, D - z0 - (m - z0) * 0.5f, gm); if (R.gKind >= 0) dress(pi, R.gKind, R.gTint); } break; }
                const float w = D - 2 * z0; const int np = tmax(1, (int)ceilf(w / (thick ? 60 : 168))); for (int k = 0; k < np; k++) { int pi = pt(R.gItem, R.gTint, t0, h, z0 + w * k / np, t1, h + R.gRow, z0 + w * (k + 1) / np, gm); if (R.gKind >= 0) dress(pi, R.gKind, R.gTint); } } }
        if (R.trim && !(e ? R.flush1 : R.flush0)) for (int h = 0; h < 2; h++) { float x = e ? xb - 0.75f : xa, dn = 5.5f / cs, za = -R.ov, zb = m - 0.3f; tilt(IT_1X6, R.trim, x, x + 0.75f, h ? D - za : za, under(za) + off - dn, h ? D - zb : zb, under(zb) + off - dn, 5.5f, FM_SCREWS); } }
}

// ------------------------------------------------------------------ furniture and fixtures. Each stands on y 0 with its back at z 0 and its middle at x 0, facing +z
static const int FABRIC[8] = { TN_NAVY, TN_RUST, TN_CHAR, TN_SAGE, TN_MUSTARD, TN_TEAL, TN_BLUE, TN_PLUM }, WOODS[4] = { TN_WALNUT, TN_BIRCH, TN_CHAR, TN_BROWN }, PAINTS[8] = { TN_RED, TN_BLUE, TN_WHITE, TN_CHAR, TN_STAINLESS, TN_GREEN, TN_YELLOW, TN_NAVY };
static int anyFabric() { return FABRIC[sri(8)]; } static int anyWood() { return WOODS[sri(4)]; } static int anyPaint() { return PAINTS[sri(8)]; }
static void kSofa(int c, float w = 78) { pt(IT_MATTRESS, c, -w / 2, 0, 1, w / 2, 16, 35, FM_NONE); pt(IT_MATTRESS, c, -w / 2 + 8, 16, 1, w / 2 - 8, 33, 10, FM_GLUE); for (int k = 0; k < 2; k++) pt(IT_MATTRESS, c, k ? w / 2 - 8 : -w / 2, 16, 1, k ? w / 2 : -w / 2 + 8, 24, 35, FM_GLUE); }
static void kTable(int c, float w, float d, float h) { for (int k = 0; k < 2; k++) { float x = k ? w / 2 - 5 : -w / 2 + 1; pt(IT_CABINET, c, x, 0, 3, x + 4, h - 1.5f, d - 3, FM_NONE); } pt(IT_TABLETOP, c, -w / 2, h - 1.5f, 0, w / 2, h, d, FM_SCREWS); }
static void kChair(int c) { pt(IT_CABINET, c, -8, 0, 2, 8, 17, 18, FM_NONE); pt(IT_TABLETOP, c, -8, 17, 2, 8, 34, 3.5f, FM_SCREWS); }
static void kTV(int c) { pt(IT_CABINET, c, -30, 0, 1, 30, 20, 17, FM_NONE); pt(IT_APPLIANCE, TN_SCREEN, -24, 20, 5, 24, 49, 8, FM_GLUE); }
static void kBed(int c, int w) { pt(IT_CABINET, w, -30, 0, 2, 30, 10, 82, FM_NONE); pt(IT_MATTRESS, TN_WHITE, -30, 10, 2, 30, 20, 82, FM_GLUE); pt(IT_MATTRESS, c, -30, 20, 26, 30, 22.5f, 82, FM_GLUE); for (int k = 0; k < 2; k++) pt(IT_MATTRESS, TN_CREAM, k ? 2.0f : -26.0f, 20, 4, k ? 26.0f : -2.0f, 25, 20, FM_GLUE); pt(IT_TABLETOP, w, -30, 1, 0.5f, 30, 42, 2, FM_SCREWS); }
static void kDresser(int c, float w, float h) { pt(IT_CABINET, c, -w / 2, 0, 1, w / 2, h, 19, FM_NONE); }
static void kRug(int c, float x0, float z0, float x1, float z1) { pt(IT_MATTRESS, c, x0, 0, z0, x1, 0.6f, z1, FM_NONE); }
static void kLamp() { pt(IT_CABINET, TN_CHAR, -5, 0, 4, 5, 2, 14, FM_NONE); pt(IT_HSS, TN_CHAR, -0.8f, 2, 8.2f, 0.8f, 52, 9.8f, FM_SCREWS); pt(IT_MATTRESS, TN_CREAM, -8, 52, 1, 8, 64, 17, FM_GLUE); }
static void kDesk(int c, bool full) { pt(IT_CABINET, c, -29, 0, 3, -13, 28, 25, FM_NONE); pt(IT_CABINET, c, 26, 0, 3, 29, 28, 25, FM_NONE); pt(IT_TABLETOP, c, -30, 28, 1, 30, 29.5f, 29, FM_SCREWS); pt(IT_APPLIANCE, TN_SCREEN, -12, 29.5f, 6, 12, 46, 8, FM_GLUE); if (full) { pt(IT_MATTRESS, TN_CHAR, -9, 0, 34, 9, 18, 52, FM_NONE); pt(IT_MATTRESS, TN_CHAR, -9, 18, 49, 9, 38, 52, FM_GLUE); } }
static void kKitchen(int c, float w) {   // base and wall cabinets, a stove, a fridge
    pt(IT_APPLIANCE, TN_STAINLESS, -w / 2, 0, 1, -w / 2 + 32, 68, 30, FM_NONE); pt(IT_APPLIANCE, TN_STAINLESS, -15, 0, 1, 15, 36, 27, FM_NONE);
    float a[2] = { -w / 2 + 33, 16 }, b[2] = { -16, w / 2 }; for (int k = 0; k < 2; k++) if (b[k] - a[k] > 12) { pt(IT_CABINET, c, a[k], 0, 1, b[k], 34.5f, 25, FM_NONE); pt(IT_TABLETOP, TN_STONE, a[k], 34.5f, 1, b[k], 36, 26, FM_GLUE); }
}
static void kIsland(int c, float w) { pt(IT_CABINET, c, -w / 2, 0, 0, w / 2, 34.5f, 28, FM_NONE); pt(IT_TABLETOP, TN_STONE, -w / 2 - 3, 34.5f, -3, w / 2 + 3, 36, 36, FM_GLUE); }
static void kBath(int c) { pt(IT_APPLIANCE, TN_WHITE, -60, 0, 1, 0, 20, 31, FM_NONE); pt(IT_APPLIANCE, TN_WHITE, 12, 0, 8, 27, 16, 30, FM_NONE); pt(IT_APPLIANCE, TN_WHITE, 10, 0, 1, 29, 31, 8, FM_NONE); pt(IT_CABINET, c, 36, 0, 1, 66, 31, 21, FM_NONE); pt(IT_TABLETOP, TN_WHITE, 36, 31, 1, 66, 32.5f, 22, FM_GLUE); }
static void kDining(int c, float w, int chairs) { { At a(0, 0, 40); kTable(c, w, 38, 29); } for (int k = 0; k < chairs; k++) { int side = k & 1; float x = -w / 2 + (k / 2 + 0.5f) * w / ((chairs + 1) / 2); At a(x, 0, side ? 101.0f : 17.0f, side ? 2 : 0); kChair(c); } }
static void kShelf(float w, int levels, int c, bool both) {   // a shop gondola with goods on it
    const float d = both ? 40 : 21, H = levels * 18.0f + 8; pt(IT_TABLETOP, c, -w / 2, 0, both ? 19.2f : 0.5f, w / 2, H, both ? 20.7f : 2.0f, FM_NONE);
    for (int l = 0; l < levels; l++) for (int s = 0; s < (both ? 2 : 1); s++) { float z0 = both ? (s ? 20.7f : 3.0f) : 2.0f, y = l ? l * 18.0f + 4 : 0.0f; if (!l) pt(IT_CABINET, c, -w / 2, 0, z0, w / 2, 6, z0 + 16.2f, FM_LAGS); else pt(IT_TABLETOP, c, -w / 2, y, z0, w / 2, y + 1.5f, z0 + 16.2f, FM_LAGS);
        float yy = l ? y + 1.5f : 6.0f, h = 6 + sr() * 7; pt(IT_CABINET, anyPaint(), -w / 2 + 2, yy, z0 + 2, w / 2 - 2 - sr() * w * 0.3f, yy + h, z0 + 14, FM_NONE); } (void)d;
}
static void kCartons(float w, float d, int layers) { int nx = tmax(1, (int)(w / 24)), nz = tmax(1, (int)(d / 24)); for (int i = 0; i < nx; i++) for (int j = 0; j < nz; j++) { const int nl = 1 + sri(layers); for (int l = 0; l < nl; l++) pt(IT_CABINET, sr() < 0.7f ? TN_BIRCH : TN_CREAM, -w / 2 + i * w / nx + 1, l * 20.0f, j * d / nz + 1, -w / 2 + (i + 1) * w / nx - 1, l * 20 + 20.0f, (j + 1) * d / nz - 1, FM_NONE); } }
static void kDrum(int c) { ringOf(IT_APPLIANCE, c, 0, 12, 12, 3, 6, 0, 34, FM_THRUBOLT); pt(IT_APPLIANCE, c, -9, 34, 3, 9, 35, 21, FM_GLUE); }
static void kBarrel() { pt(IT_OAK8, TN_BROWN, -11, 0, 1, 11, 34, 23, FM_NONE); }
static void kBench(int c) { for (int k = 0; k < 2; k++) pt(IT_LIME, 0, k ? 22.0f : -30.0f, 0, 4, k ? 30.0f : -22.0f, 16, 18, FM_NONE); pt(IT_OAK8, c, -36, 16, 3, 36, 19, 19, FM_NAILS); }
static void kPew(float w) { pt(IT_OAK8, TN_BROWN, -w / 2, 0, 1, w / 2, 17, 17, FM_NONE); pt(IT_OAK8, TN_BROWN, -w / 2, 17, 1, w / 2, 36, 3, FM_NAILS); }
static void kUnit(float w, float d, float h) { pt(IT_APPLIANCE, TN_STAINLESS, -w / 2, 0, 0, w / 2, h, d, FM_THRUBOLT); pt(IT_APPLIANCE, TN_CHAR, -w / 4, h, d * 0.25f, w / 4, h + 5, d * 0.75f, FM_THRUBOLT); }   // an air handler
static void kLampPost(float h = 216) { pt(IT_PIER, 0, -10, 0, -10, 10, 14, 10, FM_NAILS, true); Joined j(J_WELD); pt(IT_HSS, TN_CHAR, -2, 14, -2, 2, h, 2); pt(IT_HSS, TN_CHAR, -2, h, -2, 2, h + 4, 58); pt(IT_APPLIANCE, TN_CREAM, -6, h - 5, 34, 6, h, 58); }
static void kTree(float s) { float t = 5 * s; pt(IT_PIER, TN_BROWN, -18, 0, -18, 18, 5, 18, FM_NAILS, true); pt(IT_LOG, TN_BROWN, -t, 5, -t, t, 110 * s, t, FM_THRUBOLT); for (int k = 0; k < 3; k++) { float r = (46 - k * 12) * s, y = (110 + k * 46) * s; pt(IT_MATTRESS, TN_LEAF, -r, y, -r, r, y + 46 * s, r, FM_ADHESIVE); } }
static void kHedge(float w) { pt(IT_MATTRESS, TN_LEAF, -w / 2, 0, 0, w / 2, 34, 26, FM_NONE); }
static void kDumpster(int c) { pt(IT_APPLIANCE, c, -36, 0, 0, 36, 3, 50, FM_NONE); pt(IT_APPLIANCE, c, -36, 3, 0, 36, 50, 3, FM_WELD); pt(IT_APPLIANCE, c, -36, 3, 47, 36, 44, 50, FM_WELD); for (int k = 0; k < 2; k++) pt(IT_APPLIANCE, c, k ? 33.0f : -36.0f, 3, 3, k ? 36.0f : -33.0f, 44, 47, FM_WELD); }
static void kPallet(int item, int look, int nx, int nz, int ny, float w, float h, float d) { pt(IT_2X12, 0, -nx * w / 2, 0, 0, nx * w / 2, 5, nz * d, FM_NONE); for (int l = 0; l < ny; l++) for (int i = 0; i < nx; i++) for (int j = 0; j < nz; j++) pt(item, look, -nx * w / 2 + i * w, 5 + l * h, j * d, -nx * w / 2 + (i + 1) * w, 5 + (l + 1) * h, (j + 1) * d, FM_NONE); }

// vehicles: 0,0,0 is the middle of the car on the ground, the nose toward +z
static void wheels(float x, float z0, float z1, float r, float w) { for (int k = 0; k < 4; k++) { float z = k & 2 ? z1 : z0; pt(IT_APPLIANCE, TN_BLACK, k & 1 ? x : -x - w, 0, z - r, k & 1 ? x + w : -x, 2 * r, z + r, FM_WELD); } }
static void kCar(int c, bool lite = false) {
    pt(IT_APPLIANCE, c, -29, 10, -88, 29, 31, 88, FM_NONE); wheels(29, -56, 56, 12.5f, 8);
    if (lite) { pt(IT_APPLIANCE, TN_SCREEN, -27, 31, -58, 27, 50, 30, FM_WELD); pt(IT_APPLIANCE, c, -26, 50, -52, 26, 53, 20, FM_WELD); return; }
    for (int k = 0; k < 4; k++) { float x = k & 1 ? 24.5f : -27.5f, z = k & 2 ? 27.0f : -60.0f; pt(IT_APPLIANCE, c, x, 31, z, x + 3, 51, z + 3, FM_WELD); } pt(IT_APPLIANCE, c, -27.5f, 51, -60, 27.5f, 53.5f, 30, FM_WELD);
    for (int k = 0; k < 2; k++) { pt(IT_GLASS, 0, -24.5f, 31, k ? 28.0f : -59.0f, 24.5f, 51, k ? 28.4f : -58.6f, FM_GLUE); pt(IT_GLASS, 0, k ? 26.0f : -26.4f, 31, -57, k ? 26.4f : -26.0f, 51, 27, FM_GLUE); }
    for (int k = 0; k < 2; k++) pt(IT_MATTRESS, TN_CHAR, k ? 3.0f : -21.0f, 31, -20, k ? 21.0f : -3.0f, 44, 0, FM_GLUE);
    for (int k = 0; k < 2; k++) pt(IT_MULLION, TN_CHAR, -31, 12, k ? 88.0f : -91.0f, 31, 20, k ? 91.0f : -88.0f, FM_WELD);
}
static void kVan(int c, float L = 260) {   // a box truck: cab in front, a corrugated box behind
    pt(IT_W8, TN_CHAR, -20, 24, -L / 2, 20, 32, L / 2, FM_NONE); wheels(20, -L / 2 + 46, L / 2 - 36, 18, 12); float zc = L / 2 - 78;
    pt(IT_APPLIANCE, c, -40, 32, zc + 4, 40, 62, L / 2, FM_WELD); pt(IT_APPLIANCE, TN_SCREEN, -38, 62, zc + 4, 38, 86, L / 2 - 14, FM_WELD); pt(IT_APPLIANCE, c, -40, 86, zc + 4, 40, 90, L / 2 - 12, FM_WELD);
    pt(IT_CORR, TN_WHITE, -44, 32, -L / 2, 44, 34, zc, FM_THRUBOLT); for (int k = 0; k < 2; k++) { pt(IT_CORR, TN_WHITE, k ? 42.0f : -44.0f, 34, -L / 2, k ? 44.0f : -42.0f, 122, zc, FM_THRUBOLT); pt(IT_CORR, TN_WHITE, -42, 34, k ? zc - 2 : -L / 2, 42, 122, k ? zc : -L / 2 + 2, FM_THRUBOLT); }
    pt(IT_CORR, TN_WHITE, -44, 122, -L / 2, 44, 124, zc, FM_THRUBOLT); { At a(0, 34, -L / 2 + 6); kCartons(80, tmin(96.0f, L * 0.4f), 3); }
}

// ------------------------------------------------------------------ furnished rooms: the back wall is at z0
enum { RM_LIVING, RM_DINING, RM_KITCHEN, RM_BED, RM_BATH, RM_DESKS, RM_MEETING, RM_STORAGE, RM_LOUNGE, RM_FILES, RM_COUNT };
static void room(int kind, float x0, float z0, float x1, float z1, float y) {
    const float W = x1 - x0, D = z1 - z0; if (W < 60 || D < 60) return; At a((x0 + x1) * 0.5f, y, z0 + 0.6f); const int c = anyFabric(), w = anyWood();
    switch (kind) {
    case RM_LIVING: case RM_LOUNGE: { kSofa(c, tmin(84.0f, W - 40)); if (D > 90) { At t(0, 0, 48); pt(IT_CABINET, w, -6, 0, 6, 6, 14, 18, FM_NONE); pt(IT_TABLETOP, w, -22, 14, 1, 22, 15.5f, 23, FM_SCREWS); } if (D > 130) { At t(0, 0, D - 2, 2); kTV(w); } if (W > 130) { At t(-W / 2 + 14, 0, 0); kLamp(); } if (W > 150) { At t(W / 2 - 20, 0, 0); kDresser(w, 34, 72); } if (W > 150 && D > 120) { At t(W / 2 - 1, 0, D * 0.55f, 3); kSofa(c, 40); } break; }
    case RM_DINING: { kDining(w, tmin(76.0f, W - 40), W > 100 ? 6 : 4); if (D > 150) { At t(0, 0, D - 1, 2); kDresser(w, 60, 34); } break; }
    case RM_KITCHEN: { int k = sri(2) ? TN_WHITE : TN_SAGE; kKitchen(k, tmin(150.0f, W - 6)); if (D > 110) { At t(10, 0, 66); kIsland(k, tmin(70.0f, W - 80)); } if (D > 150) for (int q = 0; q < 2; q++) { At t(-8 + q * 34.0f, 0, 128, 2); kChair(w); } break; }
    case RM_BED: { kBed(c, w); if (W > 110) for (int q = 0; q < 2; q++) { At t(q ? 42.0f : -42.0f, 0, 0); kDresser(w, 18, 24); } if (D > 130) { At t(-W * 0.2f, 0, D - 2, 2); kDresser(w, 48, 34); } if (W > 130) { At t(W / 2 - 1, 0, D * 0.5f, 3); kDresser(TN_WHITE, 44, 78); } break; }
    case RM_BATH: kBath(sri(2) ? TN_WHITE : TN_NAVY); break;
    case RM_DESKS: { int nx = tmax(1, (int)(W / 84)), nz = tmax(1, (int)(D / 92)); for (int i = 0; i < nx; i++) for (int j = 0; j < nz; j++) { At t(-W / 2 + (i + 0.5f) * W / nx, 0, (j + 0.15f) * D / nz); kDesk(w, sr() < 0.7f); if (j) pt(IT_PARTITION, 0, -34, 0, -6, 34, 48, -3.5f, FM_NONE); } break; }
    case RM_MEETING: { At t(0, 0, D * 0.5f - 60); kDining(w, tmin(120.0f, W - 30), 8); At b(0, 0, -D * 0.5f + 60); pt(IT_TABLETOP, TN_WHITE, -36, 0, 0.5f, 36, 76, 2, FM_NONE); break; }
    case RM_STORAGE: kCartons(tmin(W - 20, 120.0f), tmin(D - 30, 72.0f), 3); break;
    case RM_FILES: { int n = tmax(1, (int)(W / 40)); for (int i = 0; i < n; i++) { At t(-W / 2 + (i + 0.5f) * W / n, 0, 0); pt(IT_APPLIANCE, TN_GRAY, -16, 0, 1, 16, 54, 21, FM_NONE); } if (D > 100) { At t(0, 0, D * 0.5f); kDesk(w, true); } break; }
    }
}

// ------------------------------------------------------------------ a wood-framed house, L wide and D deep, on its slab: studs, siding, drywall, joists, roof, trim and furniture
struct House { float L, D; int st, kind, siding, roof, trim; float rise; bool porch, garage, chimney, finished; };
static void house(const House& h) {
    const float H = 101.625f, T = 3.5f, L = h.L, D = h.D, m = D * 0.5f, FH = H + 10, CT = 0.4375f; const int nf = tmax(3, (int)roundf(L / 104)), dk = nf / 2; auto wx = [&](int k) { return L * (k + 0.5f) / nf; };
    const float fx0 = wx(dk) - 62, fx1 = wx(dk) + 28; const bool up = h.st > 1;   // the stair hall, open to the floor above
    deckOf(IT_SLAB, 0, 0, L, 0, D, 0, 4, 200, 180, FM_NAILS);
    for (int f = 0; f < h.st; f++) { const float yb = 4 + f * FH, yt = yb + H; const bool last = f == h.st - 1;
        Open fo[12], bo[12], so[2] = { { D * 0.25f - 18, D * 0.25f + 18, 36, 80, true }, { D * 0.75f - 18, D * 0.75f + 18, 36, 80, true } };
        for (int k = 0; k < nf; k++) { Open w = { wx(k) - 20, wx(k) + 20, 30, 80, h.finished }, d = { wx(k) - 19, wx(k) + 19, 0, 82, false }; fo[k] = !f && k == dk ? d : w; bo[k] = !f && k == nf - 1 ? d : w; }
        const int ns = h.garage && !f ? 0 : 2; Open mo[3] = { { L * 0.14f - 17, L * 0.14f + 17, 0, 82, false }, { L * 0.86f - 17, L * 0.86f + 17, 0, 82, false }, { fx0 + 1, fx0 + 40, 0, 82, false } }; if (!f) { mo[2].u0 = fx1 - 42; mo[2].u1 = fx1 - 4; }
        studWall(0, 0, L, D - T, yb, H, fo, nf); studWall(0, 0, L, 0, yb, H, bo, nf); studWall(2, T, D - T, 0, yb, H, so, 2); studWall(2, T, D - T, L - T, yb, H, so, ns); studWall(0, T, L - T, m - T * 0.5f, yb, H, mo, 3);
        // outside: sheathing with its siding, corner boards, casings
        const float c0 = f ? yb - 10 : 4; const bool shell = h.finished;
        panelWall(IT_OSB, shell ? h.kind : -1, shell ? h.siding : 0, 0, -CT, L + CT, c0, yt, D, D + CT, fo, nf, yb, 48, FM_NAILS); if (shell) { panelWall(IT_OSB, h.kind, h.siding, 0, -CT, L + CT, c0, yt, -CT, 0, bo, nf, yb, 48, FM_NAILS); panelWall(IT_OSB, h.kind, h.siding, 2, 0, D, c0, yt, -CT, 0, so, 2, yb, 48, FM_NAILS); panelWall(IT_OSB, h.kind, h.siding, 2, 0, D, c0, yt, L, L + CT, so, ns, yb, 48, FM_NAILS);
            for (int k = 0; k < nf; k++) { trimOpen(0, fo[k], yb, D + CT, 1, h.trim, fo[k].y0 < 1); trimOpen(0, bo[k], yb, -CT, -1, h.trim, bo[k].y0 < 1); if (fo[k].y0 > 1 && (h.siding & 1)) for (int s = 0; s < 2; s++) { float u = s ? fo[k].u1 + 3.5f : fo[k].u0 - 17.5f; pt(IT_1X6, TN_GREEN, u, yb + 30, D + CT, u + 14, yb + 80, D + CT + 1, FM_SCREWS); } }
            for (int k = 0; k < 2; k++) { trimOpen(2, so[k], yb, -CT, -1, h.trim); if (ns) trimOpen(2, so[k], yb, L + CT, 1, h.trim); }
            for (int k = 0; k < 2; k++) { float x = k ? L + CT - 4.5f : -CT; pt(IT_1X6, h.trim, x, c0, D + CT, x + 4.5f, yt, D + CT + 0.75f, FM_SCREWS); } }
        if (h.finished) {   // inside: drywall, partitions, floors, ceilings, what people own
            const float g = 0.5f, yd = yt - g; panelWall(IT_DRYWALL, -1, 0, 0, T, L - T, yb, yd, D - T - g, D - T, fo, nf, yb, 96, FM_NAILS); panelWall(IT_DRYWALL, -1, 0, 0, T, L - T, yb, yd, T, T + g, bo, nf, yb, 96, FM_NAILS);
            for (int s = 0; s < 2; s++) { float a = s ? m + T * 0.5f + g : T + g, b = s ? D - T - g : m - T * 0.5f - g; panelWall(IT_DRYWALL, -1, 0, 2, a, b, yb, yd, T, T + g, so, 2, yb, 96, FM_NAILS); panelWall(IT_DRYWALL, -1, 0, 2, a, b, yb, yd, L - T - g, L - T, so, ns, yb, 96, FM_NAILS);
                float t = s ? m + T * 0.5f : m - T * 0.5f - g; panelWall(IT_DRYWALL, -1, 0, 0, T, L - T, yb, yd, t, t + g, mo, 3, yb, 96, FM_NAILS); }
            Open pd[1] = { { m + 60, m + 94, 0, 81, false } }, pb[1] = { { m - 60, m - 26, 0, 81, false } }; const float pz0 = m + T * 0.5f + g, pz1 = D - T - g; const int npd = f ? 0 : 1;
            panelWall(IT_PARTITION, -1, 0, 2, pz0, pz1, yb, yd, fx0 - 5, fx0 - 0.5f, pd, npd, yb, 60, FM_SCREWS); panelWall(IT_PARTITION, -1, 0, 2, pz0, pz1, yb, yd, fx1 + 0.5f, fx1 + 5, pd, npd, yb, 60, FM_SCREWS); panelWall(IT_PARTITION, -1, 0, 2, T + g, m - T * 0.5f - g, yb, yd, L * 0.5f - 2.25f, L * 0.5f + 2.25f, pb, 1, yb, 60, FM_SCREWS);
            const float rz0 = m + T * 0.5f + g + 0.2f, rz1 = D - T - g - 0.2f, bz0 = T + g + 0.2f, bz1 = m - T * 0.5f - g - 0.2f, xl = T + g + 0.2f, xr = L - T - g - 0.2f, fl = 0.5f; const int wood = sri(2) ? TN_WALNUT : 0;
            deckOf(IT_FLOORING, wood, xl, fx0 - 5.2f, rz0, rz1, yb, fl, 120, 96, FM_NAILS); deckOf(IT_FLOORING, wood, fx1 + 5.2f, xr, rz0, rz1, yb, fl, 120, 96, FM_NAILS); deckOf(IT_FLOORING, TN_TILE, xl, L * 0.5f - 2.5f, bz0, bz1, yb, fl, 120, 96, FM_NAILS); deckOf(IT_FLOORING, wood, L * 0.5f + 2.5f, xr, bz0, bz1, yb, fl, 120, 96, FM_NAILS);
            for (int s = 0; s < 2; s++) { float a = s ? pz0 : T + g, b = s ? pz1 : m - T * 0.5f - g; if (s && !last) { deckOf(IT_DRYWALL, 0, T + g, fx0 - 6, a, b, yd, g, 96, 96, FM_SCREWS); deckOf(IT_DRYWALL, 0, fx1 + 6, L - T - g, a, b, yd, g, 96, 96, FM_SCREWS); } else deckOf(IT_DRYWALL, 0, T + g, L - T - g, a, b, yd, g, 96, 96, FM_SCREWS); }
            const float y = yb + fl; if (!f) { room(RM_LIVING, xl, rz0, fx0 - 6, rz1, y); room(RM_DINING, fx1 + 6, rz0, xr, rz1, y); room(RM_KITCHEN, xl, bz0, L * 0.5f - 3, bz1, y); room(up ? RM_LIVING : RM_BED, L * 0.5f + 3, bz0, xr, bz1, y); if (!up) { At a(fx0 + 40, y - fl, rz0); kDresser(anyWood(), 50, 34); } }
            else { room(RM_BED, xl, rz0, fx0 - 6, rz1, y); room(RM_BED, fx1 + 6, rz0, xr, rz1, y); room(RM_BATH, xl, bz0, L * 0.5f - 3, bz1, y); room(RM_BED, L * 0.5f + 3, bz0, xr, bz1, y); }
            for (int k = 0; k < (f ? 0 : 2); k++) { float x = k ? wx(nf - 1) - 18 : wx(dk) - 18; pt(IT_DOOR, k ? TN_WHITE : anyPaint(), x, yb + 0.7f, k ? 0.6f : D - 2.4f, x + 36, yb + 80.7f, k ? 2.4f : D - 0.6f, FM_SCREWS); } }
        if (!last) {   // the floor above, with a hole for the stairs
            const int nj = (int)ceilf((L - 1.5f) / 16); for (int s = 0; s < 2; s++) for (int k = 0; k <= nj; k++) { float x = (L - 1.5f) * k / nj; if (s && x + 1.5f > fx0 - 1.6f && x < fx1 + 1.6f) continue; pt(IT_2X10, 0, x, yt, s ? m : 0, x + 1.5f, yt + 9.25f, s ? D : m, FM_STRAPS); }
            for (int k = 0; k < 2; k++) { float x = k ? fx1 : fx0 - 1.5f; pt(IT_2X10, 0, x, yt, m, x + 1.5f, yt + 9.25f, D, FM_STRAPS); }
            deckOf(IT_PLY, 0, 0, L, 0, m, yt + 9.25f, 0.75f, 96, 90, FM_NAILS); deckOf(IT_PLY, 0, 0, fx0, m, D, yt + 9.25f, 0.75f, 96, 90, FM_NAILS); deckOf(IT_PLY, 0, fx1, L, m, D, yt + 9.25f, 0.75f, 96, 90, FM_NAILS); pt(IT_PLY, 0, fx0, yt + 9.25f, D - T, fx1, yt + 10, D, FM_NAILS);
            for (int k = 0; k < 15; k++) { float z = m + 3 + (14 - k) * 10.0f; if (z + 10 > D - 8) continue; pt(IT_CABINET, TN_BIRCH, fx0 + 2, yb, z, fx0 + 38, yb + (k + 1) * FH / 15 - 0.1f, z + 10, FM_SCREWS); } } }
    const float ytop = 4 + h.st * FH - 10; Roof R = houseRoof(h.roof, h.kind, h.siding); if (!h.finished) { R.sheet = IT_OSB; R.kind = -1; R.tint = 0; R.gItem = -1; R.trim = 0; } R.flush0 = h.chimney; R.flush1 = h.garage && !up; gable(L, D, ytop, h.rise, R);
    // the porch roof hangs on the floor framing of a two-story house, and on the studs over the windows of a low one
    if (h.porch) { const float a = wx(dk) - 110, b = wx(dk) + 110, z0 = D + CT, ya = up ? 113.0f : 94.0f, yq = up ? 101.25f : 87.0f, lh = up ? 7.25f : 5.5f, zb = D + 84; pt(IT_SLAB, 0, a, 0, D + 1, b, 4, D + 90, FM_NAILS); pt(up ? IT_2X8 : IT_2X6, h.trim, a, ya - lh, z0, b, ya, z0 + 1.5f, FM_LAGS);
        for (int k = 0; k < 4; k++) { float x = a + 4 + k * (b - a - 13.5f) / 3; pt(IT_6X6, h.trim, x, 4, zb - 6, x + 5.5f, yq - 9.25f, zb - 0.5f, FM_STRAPS); } pt(IT_2X10, h.trim, a, yq - 9.25f, zb - 4, b, yq, zb - 2.5f, FM_STRAPS);
        auto un = [&](float z) { return ya - 0.6f + (z - z0) * (yq - ya) / (zb - 3 - z0); }; for (int k = 0; k <= 9; k++) { float x = a + (b - a - 1.5f) * k / 9; tilt(IT_2X6, 0, x, x + 1.5f, z0 + 0.2f, un(z0 + 0.2f), zb + 8, un(zb + 8), 5.5f, FM_STRAPS); }
        for (int k = 0; k < 3; k++) tilt(IT_PLY, h.roof, a - 4 + (b - a + 8) * k / 3, a - 4 + (b - a + 8) * (k + 1) / 3, z0 + 1.2f, un(z0 + 1.2f) + 5.6f, zb + 9, un(zb + 9) + 5.6f, 0.75f, FM_SCREWS, CL_SHINGLE);
        for (int s = 0; s < 2; s++) { At t(s ? b - 40 : a + 40, 4, D + 10); kChair(TN_WHITE); } }
    if (h.chimney) for (int k = 0; k * 16.0f < ytop + h.rise + 30; k++) pt(IT_BRICK, 0, -CT - 28.6f, k * 16.0f, m - 20, -CT - 0.6f, k * 16 + 16.0f, m + 20, FM_NAILS);
    if (h.garage) { const float GL = 252, GD = tmin(264.0f, D), x0 = L + CT + 0.6f; At a(x0, 0, D - GD); deckOf(IT_SLAB, 0, 0, GL, 0, GD, 0, 4, 200, 140, FM_NAILS); Open gd[1] = { { 26, GL - 26, 0, 84, false } }, gs[1] = { { GD * 0.5f - 18, GD * 0.5f + 18, 36, 80, true } };
        studWall(0, 0, GL, GD - T, 4, H, gd, 1); studWall(0, 0, GL, 0, 4, H, 0, 0); studWall(2, T, GD - T, 0, 4, H, 0, 0); studWall(2, T, GD - T, GL - T, 4, H, gs, 1);
        panelWall(IT_OSB, h.kind, h.siding, 0, 0, GL + CT, 4, 4 + H, GD, GD + CT, gd, 1, 4, 48, FM_NAILS); panelWall(IT_OSB, h.kind, h.siding, 0, 0, GL + CT, 4, 4 + H, -CT, 0, 0, 0, 4, 48, FM_NAILS); panelWall(IT_OSB, h.kind, h.siding, 2, 0, GD, 4, 4 + H, GL, GL + CT, gs, 1, 4, 48, FM_NAILS);
        for (int k = 0; k < 4; k++) pt(IT_CORR, TN_WHITE, 26, 4.2f + k * 20.8f, GD - 2, GL - 26, 24.8f + k * 20.8f, GD - 0.8f, FM_THRUBOLT); trimOpen(0, gd[0], 4, GD + CT, 1, h.trim, true); { At c(GL * 0.5f, 4, GD * 0.5f); kCar(anyPaint()); } { At c(GL * 0.3f, 4, T + 1); kDresser(TN_GRAY, 60, 36); } { At c(GL * 0.8f, 4, T + 1); kCartons(48, 24, 3); }
        Roof G = houseRoof(h.roof, h.kind, h.siding); G.flush0 = true; gable(GL, GD, 4 + H, h.rise * 0.7f, G); }
}
static void fence(float x0, float x1, float z, int tint, float ht = 42) {   // pickets on two rails between 4x4 posts, along x
    const int n = tmax(1, (int)roundf((x1 - x0) / 96)); const float w = (x1 - x0 - 3.5f) / n; for (int k = 0; k <= n; k++) { float x = x0 + k * w; pt(IT_4X4, tint, x, 0, z, x + 3.5f, ht, z + 3.5f, FM_NAILS); if (k == n) break;
        for (int r = 0; r < 2; r++) pt(IT_2X4, tint, x + 3.5f, 10 + r * (ht - 20), z, x + w, 13.5f + r * (ht - 20), z + 1.5f, FM_SCREWS); const int np = (int)(w / 11); for (int p = 0; p < np; p++) { float a = x + 5 + p * (w - 6) / np; pt(IT_1X6, tint, a, 4, z + 1.5f, a + 7, ht - 1 + (p & 1) * 2, z + 2.25f, FM_NAILS); } }
}
static void chainFence(float x0, float x1, float z) { const int n = tmax(1, (int)roundf((x1 - x0) / 120)); const float w = (x1 - x0) / n; for (int k = 0; k <= n; k++) { float x = x0 + k * w; pt(IT_PIER, 0, x - 5, 0, z - 5, x + 5, 8, z + 5, FM_NAILS, true); pt(IT_HSS, TN_STAINLESS, x - 1.2f, 8, z - 1.2f, x + 1.2f, 92, z + 1.2f, FM_THRUBOLT); if (k < n) for (int r = 0; r < 3; r++) pt(IT_HSS, TN_STAINLESS, x + 1.2f, 14 + r * 36.0f, z - 0.8f, x + w - 1.2f, 15.6f + r * 36.0f, z + 0.8f, FM_WELD); } }

// a street in front of a building whose face is at zf: sidewalks, two lanes, lamp posts, parked cars, trees. hx: half its furnished length
static void street(float zf, float hx, int cars) {
    const float a = zf + 140, b = a + 420, X = 70000; pave(GK_WALK, -hx - 400, zf, hx + 400, a); pave(GK_WALK, -X, a - 60, X, a); pave(GK_ASPHALT, -X, a, X, b); pave(GK_WALK, -X, b, X, b + 90); pave(GK_YELLOW, -X, a + 205, X, a + 208); pave(GK_YELLOW, -X, a + 212, X, a + 215);
    for (float x = -hx; x <= hx; x += 240) pave(GK_LINE, x, a, x + 4, a + 86);
    const int n = tmax(1, (int)(2 * hx / 420)); for (int k = 0; k <= n; k++) { float x = -hx + 2 * hx * k / n; { At t(x, 0, a - 16); kLampPost(); } if (k < n && fabsf(x + hx / n) > 150) { At t(x + hx / n, 0, a - 60); kTree(0.9f + sr() * 0.3f); } if (k < n && (k & 1)) { At t(x + hx / n + 100, 0, a - 80); kBench(TN_BROWN); } }
    const int slots = (int)(2 * hx / 240); for (int k = 0; k < cars && slots > 0; k++) { bool farSide = k & 1; float x = -hx + ((k * 7 + 3) % slots + 0.5f) * 240 + 4; At t(x, 0, farSide ? b - 46 : a + 46, farSide ? 3 : 1); kCar(PAINTS[(k * 5 + 1) % 8]); }
    { At t(hx * 0.35f, 0, a - 26); pt(IT_APPLIANCE, TN_RED, -5, 0, -5, 5, 30, 5, FM_NONE); } { At t(-hx * 0.4f, 0, a - 40); pt(IT_APPLIANCE, TN_NAVY, -10, 0, -10, 10, 46, 10, FM_NONE); }
}

// a rectangular floor cut into rooms of about 20' with things in them; keep: a rectangle to leave clear (stairs, elevators)
static void fitOut(float x0, float z0, float x1, float z1, float y, float cell, float kx0, float kz0, float kx1, float kz1) {
    const int nx = tmax(1, (int)roundf((x1 - x0) / cell)), nz = tmax(1, (int)roundf((z1 - z0) / cell)); static const int KIND[8] = { RM_DESKS, RM_DESKS, RM_MEETING, RM_DESKS, RM_LOUNGE, RM_FILES, RM_DESKS, RM_STORAGE };
    for (int i = 0; i < nx; i++) for (int j = 0; j < nz; j++) { float a = x0 + (x1 - x0) * i / nx, b = x0 + (x1 - x0) * (i + 1) / nx, c = z0 + (z1 - z0) * j / nz, d = z0 + (z1 - z0) * (j + 1) / nz; if (b > kx0 && a < kx1 && d > kz0 && c < kz1) continue; room(KIND[sri(8)], a + 14, c + 14, b - 14, d - 14, y); }
}
