// vehicles.h - everything on the road that isn't a car: the motorcycle, vans, trucks, buses, the fire engine and the
// eighteen wheeler. These bodies are built here from simple parts (rounded hulls, tubes, discs, fender arcs and a tiny
// block alphabet for the lettering). Included by car.h. Nose is -z, x is right, y is metres off the ground.
#pragma once

// where the lamps sit: hx/hy/hz the headlamps (sideways, up, forward of the middle), tx/ty/tz the tail lamps
struct LampP { float hx, hy, hz, tx, ty, tz; };
static LampP g_lamps[32]; static bool g_lampsSet[32];   // the cars' own: measured off the finished model (coach.h, volvo.h)
static void setLamps(int id, const LampP& p) { g_lamps[id] = p; g_lampsSet[id] = true; }
static LampP lampsOf(int id) {
    if (g_lampsSet[id]) return g_lamps[id]; const CarSpec& s = CARS[id]; float hw = s.wid / 2, h = s.len / 2;
    switch (s.style) {
    case BS_BIKE:   return { 0, 0.9f, 0.74f, 0, 0.72f, 1.04f };
    case BS_VAN:    return { hw - 0.34f, 0.92f, h + 0.02f, hw - 0.2f, 1.05f, h + 0.02f };
    case BS_AMBO:   return { hw - 0.36f, 0.88f, h + 0.02f, hw - 0.2f, 1.0f, h + 0.02f };
    case BS_BOX:    return { hw - 0.42f, 1.0f, h + 0.02f, hw - 0.3f, 0.82f, h + 0.02f };
    case BS_SCHOOL: return { hw - 0.48f, 1.1f, h + 0.02f, hw - 0.3f, 1.15f, h + 0.02f };
    case BS_BUS:    return { hw - 0.36f, 0.78f, h + 0.02f, hw - 0.28f, 1.1f, h + 0.02f };
    case BS_FIRE:   return { hw - 0.36f, 1.05f, h + 0.02f, hw - 0.26f, 1.05f, h + 0.02f };
    case BS_SEMI:   return { hw - 0.34f, 1.12f, h - 0.12f, hw - 0.3f, 0.98f, 10.22f };   /* the tail lamps are on the trailer: tz is behind the hitch */
    default:        return { hw - 0.3f, 0.62f, h + 0.05f, hw - 0.28f, 0.8f, h + 0.05f };
    }
}
static float wheelbaseOf(const CarSpec& s) {
    switch (s.style) { case BS_BIKE: return 1.42f; case BS_SEMI: return 4.4f; case BS_BUS: return 5.9f; case BS_SCHOOL: return 6.2f; case BS_FIRE: return 5.2f; default: return s.len * 0.6f; }
}
// the roof beacons on the fire engine and the ambulance
static bool beaconOf(int id, float& y, float& z, float& hw) {
    const CarSpec& s = CARS[id]; if (s.style == BS_FIRE) { y = 2.8f; z = -s.len / 2 + 0.75f; hw = 0.85f; return true; }
    if (s.style == BS_AMBO) { y = 2.08f; z = -s.len / 2 + 1.75f; hw = 0.7f; return true; } return false;
}

// ------------------------------------------------------------------ parts
struct VB {   // its block letters come from blockGlyph (details.h)
    MB b;
    void face(vec3 p0, vec3 p1, vec3 p2, vec3 p3, vec3 out, C3 c, u8 m) { vec3 n = norm(cross(p1 - p0, p2 - p0)); if (dot(n, out) < 0) n = -n; b.quadN(p0, p1, p2, p3, n, c, m); }
    void side(float sd, float x, float z0, float z1, float y0, float y1, C3 c, u8 m) { b.quadN(V(sd * x, y0, z0), V(sd * x, y0, z1), V(sd * x, y1, z1), V(sd * x, y1, z0), V(sd, 0, 0), c, m); }
    void end(float z, float dir, float x0, float x1, float y0, float y1, C3 c, u8 m) { b.quadN(V(x0, y0, z), V(x1, y0, z), V(x1, y1, z), V(x0, y1, z), V(0, 0, dir), c, m); }
    void top(float y, float x0, float x1, float z0, float z1, C3 c, u8 m) { b.quadN(V(x0, y, z0), V(x1, y, z0), V(x1, y, z1), V(x0, y, z1), V(0, 1, 0), c, m); }
    void box(float x, float z, float y0, float y1, float hx, float hz, C3 c, u8 m) { b.box(x, z, y0, y1, hx, hz, 0, c, m, c, m, true); }
    // a body: a box with its top edges rounded (r) and its ends eased in (bev), cut every couple of metres so it takes light well
    void hull(float z0, float z1, float y0, float y1, float hw, float r, float bev, C3 c, u8 m) {
        const int NP = 12; float px[NP], py[NP], nx[NP], ny[NP]; px[0] = hw; py[0] = y0; nx[0] = 1; ny[0] = 0; px[11] = -hw; py[11] = y0; nx[11] = -1; ny[11] = 0;
        for (int i = 0; i < 5; i++) { float a = i * PI / 8, ca = cosf(a), sa = sinf(a); px[1 + i] = hw - r + r * ca; py[1 + i] = y1 - r + r * sa; nx[1 + i] = ca; ny[1 + i] = sa; px[10 - i] = -px[1 + i]; py[10 - i] = py[1 + i]; nx[10 - i] = -ca; ny[10 - i] = sa; }
        std::vector<float> zs; zs.push_back(z0); int n = tmax(1, (int)((z1 - z0 - 2 * bev) / 2.2f + 0.5f)); for (int i = 0; i <= n; i++) zs.push_back(z0 + bev + (z1 - z0 - 2 * bev) * i / n); zs.push_back(z1);
        int S = (int)zs.size(); float in = bev * 0.6f, kx = (hw - in) / hw, ky = (y1 - y0 - in) / (y1 - y0);
        auto P = [&](int s, int i) { bool e = s == 0 || s == S - 1; return V(px[i] * (e ? kx : 1), y0 + (py[i] - y0) * (e ? ky : 1), zs[s]); };
        auto N = [&](int s, int i) { return norm(V(nx[i], ny[i], s == 0 ? -1.0f : s == S - 1 ? 1.0f : 0.0f)); };
        for (int s = 0; s < S - 1; s++) for (int i = 0; i < NP - 1; i++) b.quadS(P(s, i), P(s, i + 1), P(s + 1, i + 1), P(s + 1, i), N(s, i), N(s, i + 1), N(s + 1, i + 1), N(s + 1, i), c, m);
        for (int e = 0; e < 2; e++) { int s = e ? S - 1 : 0; vec3 nn = V(0, 0, e ? 1.0f : -1.0f), o = V(0, (y0 + y1) * 0.5f, zs[s]); for (int i = 0; i < NP; i++) b.tri(o, P(s, i), P(s, (i + 1) % NP), nn, c, m); }
        b.quadN(V(-hw, y0, z0), V(hw, y0, z0), V(hw, y0, z1), V(-hw, y0, z1), V(0, -1, 0), col3(0.05f, 0.05f, 0.05f), 13);
    }
    void disc(vec3 c, float r, vec3 n, C3 col, u8 m, int K = 12) { vec3 a = norm(cross(n, fabsf(n.y) > 0.9f ? V(1, 0, 0) : V(0, 1, 0))), q = cross(n, a);
        for (int k = 0; k < K; k++) { float a0 = k * 2 * PI / K, a1 = (k + 1) * 2 * PI / K; b.tri(c, c + (a * cosf(a0) + q * sinf(a0)) * r, c + (a * cosf(a1) + q * sinf(a1)) * r, n, col, m); } }
    void tube(vec3 p, vec3 e, float r0, float r1, C3 c, u8 m, int K = 8, bool caps = true) {
        vec3 d = norm(e - p), a = norm(cross(d, fabsf(d.y) > 0.9f ? V(1, 0, 0) : V(0, 1, 0))), q = cross(d, a);
        for (int k = 0; k < K; k++) { float a0 = k * 2 * PI / K, a1 = (k + 1) * 2 * PI / K; vec3 d0 = a * cosf(a0) + q * sinf(a0), d1 = a * cosf(a1) + q * sinf(a1);
            b.quadS(p + d0 * r0, p + d1 * r0, e + d1 * r1, e + d0 * r1, d0, d1, d1, d0, c, m); if (caps) { b.tri(p, p + d0 * r0, p + d1 * r0, -d, c, m); b.tri(e, e + d0 * r1, e + d1 * r1, d, c, m); } }
    }
    void ellip(vec3 c, float rx, float ry, float rz, C3 col, u8 m, int K = 8, int J = 5) {
        auto P = [&](int j, int k, vec3& n) { float v = PI * j / J, u = 2 * PI * k / K; vec3 d = V(sinf(v) * cosf(u), cosf(v), sinf(v) * sinf(u)); n = norm(V(d.x / rx, d.y / ry, d.z / rz)); return c + V(d.x * rx, d.y * ry, d.z * rz); };
        for (int j = 0; j < J; j++) for (int k = 0; k < K; k++) { vec3 n0, n1, n2, n3, p0 = P(j, k, n0), p1 = P(j, k + 1, n1), p2 = P(j + 1, k + 1, n2), p3 = P(j + 1, k, n3); b.quadS(p0, p1, p2, p3, n0, n1, n2, n3, col, m); }
    }
    // a mudguard: a band round an axle, from angle a0 to a1 (0 is dead ahead, PI/2 straight up)
    void guard(float x, float hx, float cy, float cz, float R, float a0, float a1, C3 c, u8 m) {
        const int K = 8; for (int k = 0; k < K; k++) { float t0 = a0 + (a1 - a0) * k / K, t1 = a0 + (a1 - a0) * (k + 1) / K; vec3 d0 = V(0, sinf(t0), -cosf(t0)), d1 = V(0, sinf(t1), -cosf(t1)), o = V(x, cy, cz), X = V(hx, 0, 0);
            b.quadS(o + d0 * R - X, o + d0 * R + X, o + d1 * R + X, o + d1 * R - X, d0, d0, d1, d1, c, m);
            for (int s = -1; s <= 1; s += 2) b.quadN(o + d0 * R + X * (float)s, o + d1 * R + X * (float)s, o + d1 * (R - 0.05f) + X * (float)s, o + d0 * (R - 0.05f) + X * (float)s, V((float)s, 0, 0), c, m); }
    }
    // the dark mouth of a wheel arch, painted on a body side
    void well(float x, float cz, float cy, float R, float y0) { C3 k = col3(0.03f, 0.03f, 0.032f); const int K = 10;
        for (int s = -1; s <= 1; s += 2) { float f = (float)s; for (int i = 0; i < K; i++) { float a0 = i * PI / K, a1 = (i + 1) * PI / K; b.tri(V(f * x, cy, cz), V(f * x, cy + sinf(a0) * R, cz - cosf(a0) * R), V(f * x, cy + sinf(a1) * R, cz - cosf(a1) * R), V(f, 0, 0), k, 13); }
            if (y0 < cy) side(f, x, cz - R, cz + R, y0, cy, k, 13); } }
    // block capitals on a flat side facing n, h metres tall, centred on c
    void text(vec3 c, vec3 n, float h, const char* s, C3 col, u8 m) {
        static const u8 WM[5] = { 17, 27, 21, 17, 17 }, WN[5] = { 9, 13, 11, 9, 9 };   /* M is five wide and N four: they can't be told from H at three */
        auto wide = [](char k) { return k == 'M' ? 5 : k == 'N' ? 4 : 3; }; int tot = -1; for (const char* k = s; *k; k++) tot += wide(*k) + 1;
        vec3 up = V(0, 1, 0), r = norm(cross(-n, up)); float q = h / 5; vec3 o = c - r * (q * tot * 0.5f) + up * (h * 0.5f); int at = 0;
        for (const char* k = s; *k; k++) { int w = wide(*k); u16 g = blockGlyph(*k); for (int y = 0; y < 5; y++) { int row = *k == 'M' ? WM[y] : *k == 'N' ? WN[y] : g >> (12 - y * 3) & 7;
                for (int x = 0; x < w; x++) { if (!(row >> (w - 1 - x) & 1)) continue; int x1 = x; while (x1 < w - 1 && (row >> (w - 2 - x1) & 1)) x1++;
                    vec3 a = o + r * (q * (at + x)) - up * (q * y), e = o + r * (q * (at + x1 + 1)) - up * (q * y); b.quadN(a, e, e - up * q, a - up * q, n, col, m); x = x1; } }
            at += w + 1; }
    }
    void textSides(float x, float y, float z, float h, const char* s, C3 col, u8 m) { text(V(x, y, z), V(1, 0, 0), h, s, col, m); text(V(-x, y, z), V(-1, 0, 0), h, s, col, m); }
    // a row of windows down both sides
    void windows(float x, float z0, float z1, int n, float y0, float y1, float gap, C3 c) { float w = (z1 - z0) / n; const C3 seal = col3(0.05f, 0.05f, 0.055f), trim = col3(0.6f, 0.61f, 0.63f); for (int s = -1; s <= 1; s += 2) for (int i = 0; i < n; i++) { float a = z0 + w * i + gap * 0.5f, e = z0 + w * (i + 1) - gap * 0.5f, q = tmin(0.03f, tmax(gap * 0.4f, 0.015f)); side((float)s, x, a - q, e + q, y0 - q, y1 + q, seal, 13); side((float)s, x + 0.004f, a, e, y0, y1, c, 11);   /* in a rubber seal, with a sliding pane's bar and a lit lower edge */
            box(s * (x + 0.006f), (a + e) * 0.5f, y0 - q - 0.012f, y0 - q + 0.006f, 0.008f, (e - a) * 0.5f + q, trim, 12); if (e - a > 0.6f) box(s * (x + 0.005f), (a + e) * 0.5f, y0, y1, 0.005f, 0.012f, seal, 13); } }
    void mirrors(float hw, float y, float z, C3 c) { for (int s = -1; s <= 1; s += 2) { tube(V(s * (hw - 0.03f), y, z + 0.05f), V(s * (hw + 0.2f), y + 0.04f, z - 0.05f), 0.014f, 0.014f, c, 12, 4, false); box(s * (hw + 0.2f), z - 0.05f, y - 0.16f, y + 0.18f, 0.06f, 0.03f, c, 12); } }
};

// ------------------------------------------------------------------ wheels
enum WheelKind { WK_STEEL, WK_TRUCK, WK_FIVE, WK_WIRE, WK_TEN, WK_SPLIT, WK_RALLY, WK_MESH, WK_RACE, WK_ALLOY };   // these three are in coach.h
static void carWheel(std::vector<Vtx>& out, float r, float tw, int kind, C3 paint, bool white, int lod);
static void puff(MB& b, vec3 c, float rx, float ry, float rz, float pitch, float pw, C3 col, u8 m, int K = 12, int J = 7);
static void hoop(MB& b, vec3 c, vec3 ax, float R, float r, C3 col, u8 m, int K = 18, int J = 6);
static void truckWheel(std::vector<Vtx>& out, float r, float tw, int uT, int lod) { carWheel(out, r, tw, uT == 3 ? WK_RACE : WK_TRUCK, uT == 0 ? col3(0.5f, 0.48f, 0.44f) : uT == 1 ? col3(0.62f, 0.63f, 0.65f) : col3(0.62f, 0.42f, 0.12f), false, lod); }
#if 0
static void truckWheelOld(std::vector<Vtx>& out, float r, float tw, int uT) {   // like the car's: centred on the axle, outer face towards +x
    MB b; b.v = &out; const int SG = 14; float o = tw / 2, rr = r * 0.62f, in = o - 0.06f; C3 rub = col3(0.06f, 0.06f, 0.062f), wall = col3(0.1f, 0.1f, 0.1f), hole = col3(0.03f, 0.03f, 0.03f), chrome = col3(0.82f, 0.83f, 0.86f);
    C3 rim = uT == 0 ? col3(0.72f, 0.7f, 0.64f) : uT == 1 ? chrome : uT == 2 ? col3(0.86f, 0.62f, 0.2f) : col3(0.03f, 0.03f, 0.035f); u8 rm = uT == 1 ? 12 : 10; vec3 X = V(1, 0, 0);
    for (int i = 0; i < SG; i++) { float a0 = i * 2 * PI / SG, a1 = (i + 1) * 2 * PI / SG; vec3 d0 = V(0, cosf(a0), sinf(a0)), d1 = V(0, cosf(a1), sinf(a1));
        b.quadN(d0 * r - X * o, d0 * r + X * o, d1 * r + X * o, d1 * r - X * o, norm(d0 + d1), rub, 13); b.quadN(X * o + d0 * rr, X * o + d1 * rr, X * o + d1 * r, X * o + d0 * r, X, wall, 13); b.tri(X * -o, X * -o + d0 * r, X * -o + d1 * r, -X, rub, 13);
        b.quadN(X * (o + 0.004f) + d0 * (rr * 0.9f), X * (o + 0.004f) + d1 * (rr * 0.9f), X * (o + 0.004f) + d1 * rr, X * (o + 0.004f) + d0 * rr, X, rim, rm);
        b.quadN(X * o + d0 * (rr * 0.9f), X * o + d1 * (rr * 0.9f), X * in + d1 * (rr * 0.8f), X * in + d0 * (rr * 0.8f), norm(X - (d0 + d1) * 0.5f), rim, rm); b.tri(X * in, X * in + d0 * (rr * 0.8f), X * in + d1 * (rr * 0.8f), X, rim, rm);
        b.quadN(X * in + d0 * (rr * 0.34f), X * in + d1 * (rr * 0.34f), X * (o + 0.02f) + d1 * (rr * 0.24f), X * (o + 0.02f) + d0 * (rr * 0.24f), norm(X * 0.4f + d0 + d1), chrome, 12); b.tri(X * (o + 0.02f), X * (o + 0.02f) + d0 * (rr * 0.24f), X * (o + 0.02f) + d1 * (rr * 0.24f), X, chrome, 12); }
    for (int i = 0; i < 8; i++) { float a = i * 2 * PI / 8; vec3 d = V(0, cosf(a), sinf(a)), p = V(0, -sinf(a), cosf(a)) * (rr * 0.09f), at = X * (in + 0.004f); b.quadN(at + d * (rr * 0.5f) - p, at + d * (rr * 0.5f) + p, at + d * (rr * 0.7f) + p, at + d * (rr * 0.7f) - p, X, hole, 13); }
}
#endif
static void bikeWheel(std::vector<Vtx>& out, float r, int uT) {   // open and spoked, the same from both sides
    VB v; v.b.v = &out; MB& b = v.b; const int SG = 16; float o = 0.055f + 0.012f * uT, rr = r * 0.78f, ri = rr * 0.9f; C3 rub = col3(0.06f, 0.06f, 0.062f), chrome = col3(0.82f, 0.83f, 0.86f);
    C3 rim = uT <= 1 ? chrome : uT == 2 ? col3(0.86f, 0.62f, 0.2f) : col3(0.03f, 0.03f, 0.035f); u8 rm = uT <= 1 ? 12 : 10; vec3 X = V(1, 0, 0);
    for (int i = 0; i < SG; i++) { float a0 = i * 2 * PI / SG, a1 = (i + 1) * 2 * PI / SG; vec3 d0 = V(0, cosf(a0), sinf(a0)), d1 = V(0, cosf(a1), sinf(a1));
        b.quadN(d0 * r - X * o, d0 * r + X * o, d1 * r + X * o, d1 * r - X * o, norm(d0 + d1), rub, 13); b.quadN(d0 * ri - X * o, d0 * ri + X * o, d1 * ri + X * o, d1 * ri - X * o, -norm(d0 + d1), rim, rm);
        for (int s = -1; s <= 1; s += 2) { vec3 Q = X * (o * s), n = X * (float)s; b.quadN(Q + d0 * rr, Q + d1 * rr, Q + d1 * r, Q + d0 * r, n, rub, 13); b.quadN(Q + d0 * ri, Q + d1 * ri, Q + d1 * rr, Q + d0 * rr, n, rim, rm);
            if (s > 0) b.quadN(X * 0.05f + d0 * (rr * 0.32f), X * 0.05f + d1 * (rr * 0.32f), X * 0.05f + d1 * (rr * 0.55f), X * 0.05f + d0 * (rr * 0.55f), n, chrome, 12); } }   /* the brake disc */
    int n = uT == 0 ? 12 : uT == 1 ? 9 : 6; float w = uT == 0 ? 0.007f : uT == 1 ? 0.012f : 0.024f; for (int i = 0; i < n; i++) { float a = i * 2 * PI / n; vec3 d = V(0, cosf(a), sinf(a)), p = V(0, -sinf(a), cosf(a)) * w; for (int s = -1; s <= 1; s += 2) b.quadN(X * (0.02f * s) - p, X * (0.02f * s) + p, X * (0.012f * s) + d * ri + p, X * (0.012f * s) + d * ri - p, X * (float)s, rim, rm); }
    v.tube(X * -0.075f, X * 0.075f, 0.045f, 0.045f, chrome, 12, 8);
}

// ------------------------------------------------------------------ the bolt-on upgrades, the same kit for everything bigger than a car
static const char* UPG_LOOK_BIG[UP_COUNT][3] = {
    { "a pair of chrome exhaust stacks", "taller stacks", "the tallest, fattest stacks" },
    { "chrome wheels on wider tyres", "gold wheels", "black race wheels on the fattest tyres" },
    { "a carbon bumper", "carbon side skirts", "a carbon roof" },
    { "a chin spoiler", "a row of roof lamps", "a big roof wing" },
    { "a side stripe", "a second side stripe", "stripes over the roof" },
};
static const char* UPG_LOOK_BIKE[UP_COUNT][3] = {
    { "a second pipe", "four pipes", "fatter pipes and a supercharger" },
    { "wider tyres", "fatter tyres on gold rims", "the fattest tyres on black rims" },
    { "carbon mudguards", "a carbon tank", "a carbon tail" },
    { "a fly screen", "a belly pan", "a tail wing" },
    { "a tank stripe", "a pair of tank stripes", "stripes down the tail" },
};
struct Kit { float hw, z0, z1, y0, stripeY, roofY, r0, r1, stackX, stackZ, stackY, axF, axR, R; bool always; };   // always: it has exhaust stacks from the factory
static void dressUp(VB& v, const Kit& k, const Tune& t, C3 stripe) {
    C3 dark = col3(0.05f, 0.05f, 0.055f), carbon = col3(0.055f, 0.058f, 0.065f), chrome = col3(0.82f, 0.83f, 0.86f); int uE = t.up[UP_ENGINE], uW = t.up[UP_WEIGHT], uG = t.up[UP_GEARBOX], uN = t.up[UP_NITRO];
    for (int s = -1; s <= 1; s += 2) { float f = (float)s;
        if (uN >= 1) v.side(f, k.hw + 0.012f, k.z0, k.z1, k.stripeY, k.stripeY + 0.08f, stripe, 10); if (uN >= 2) v.side(f, k.hw + 0.012f, k.z0, k.z1, k.stripeY + 0.12f, k.stripeY + 0.2f, stripe, 10);
        if (uN >= 3) v.top(k.roofY + 0.014f, f > 0 ? 0.08f : -0.34f, f > 0 ? 0.34f : -0.08f, k.r0, k.r1, stripe, 10);
        if (uW >= 2) v.box(f * (k.hw - 0.03f), (k.axF + k.axR) * 0.5f, k.y0 - 0.16f, k.y0 + 0.08f, 0.05f, (k.axR - k.axF) * 0.5f - k.R * 1.2f, carbon, 10);
        if (uE >= 1 || k.always) { float h = k.roofY + 0.15f + 0.24f * uE, r = 0.06f + 0.018f * uE; C3 c = uE ? chrome : col3(0.4f, 0.4f, 0.42f); v.tube(V(f * k.stackX, k.stackY, k.stackZ), V(f * k.stackX, h, k.stackZ), r, r, c, 12, 8, false); v.tube(V(f * k.stackX, h, k.stackZ), V(f * k.stackX, h + 0.12f, k.stackZ + 0.1f), r, r, c, 12, 8, false); v.disc(V(f * k.stackX, h + 0.11f, k.stackZ + 0.09f), r * 0.95f, norm(V(0, 1, 0.8f)), dark, 13, 8); } }
    if (uE == 0 && !k.always) v.tube(V(k.hw * 0.6f, k.y0 - 0.08f, k.z1 - 0.5f), V(k.hw * 0.6f, k.y0 - 0.08f, k.z1 + 0.08f), 0.05f, 0.05f, dark, 13, 8);
    if (uW >= 3) v.top(k.roofY + 0.008f, -k.hw + 0.2f, k.hw - 0.2f, k.r0, k.r1, carbon, 10);
    if (uG >= 1) v.box(0, k.z0 + 0.06f, k.y0 - 0.2f, k.y0 - 0.14f, k.hw * 0.94f, 0.2f, dark, 13);
    if (uG >= 2) for (int i = 0; i < 5; i++) v.box((i - 2) * k.hw * 0.36f, k.r0 + 0.12f, k.roofY, k.roofY + 0.09f, 0.08f, 0.05f, col3(1.0f, 0.62f, 0.15f), 14);
    if (uG >= 3) { float y = k.roofY + 0.45f, z = k.r1 - 0.35f; v.box(0, z, y, y + 0.05f, k.hw * 0.96f, 0.28f, uW >= 3 ? carbon : dark, 10); for (int s = -1; s <= 1; s += 2) { v.box(s * k.hw * 0.6f, z, k.roofY - 0.02f, y, 0.03f, 0.1f, dark, 13); v.box(s * k.hw * 0.97f, z, y - 0.12f, y + 0.16f, 0.015f, 0.32f, dark, 13); } }
}

// ------------------------------------------------------------------ the bodies
static void buildBike(VB& v, const Tune& t, C3 pc, C3 stripe, CarModel& m) {
    C3 dark = col3(0.06f, 0.06f, 0.07f), chrome = col3(0.82f, 0.83f, 0.86f), carbon = col3(0.055f, 0.058f, 0.065f), steel = col3(0.3f, 0.31f, 0.34f), seat = col3(0.13f, 0.07f, 0.045f); int uE = t.up[UP_ENGINE], uW = t.up[UP_WEIGHT], uG = t.up[UP_GEARBOX], uN = t.up[UP_NITRO];
    const float A = 0.71f, r = 0.32f; C3 gc = uW >= 1 ? carbon : pc;
    v.guard(0, 0.085f, r, -A, r + 0.05f, 0.35f, 2.5f, gc, 10); v.guard(0, 0.1f, r, A, r + 0.06f, 0.75f, 2.75f, gc, 10);
    for (int s = -1; s <= 1; s += 2) { float f = (float)s; v.tube(V(f * 0.1f, r, -A), V(f * 0.1f, 0.98f, -0.44f), 0.024f, 0.028f, chrome, 12, 6);        /* forks, swing arm, shocks, frame */
        v.tube(V(f * 0.1f, r, A), V(f * 0.09f, 0.4f, 0.2f), 0.024f, 0.028f, dark, 12, 6); v.tube(V(f * 0.12f, r + 0.02f, A - 0.03f), V(f * 0.12f, 0.72f, 0.5f), 0.034f, 0.034f, chrome, 12, 6);
        v.tube(V(f * 0.07f, 0.32f, -0.22f), V(f * 0.05f, 0.92f, -0.46f), 0.022f, 0.022f, dark, 12, 6); v.tube(V(f * 0.08f, 0.3f, -0.22f), V(f * 0.08f, 0.32f, 0.26f), 0.022f, 0.022f, dark, 12, 6); v.tube(V(f * 0.08f, 0.32f, 0.26f), V(f * 0.08f, 0.76f, 0.5f), 0.022f, 0.022f, dark, 12, 6);
        v.tube(V(f * 0.06f, 1.0f, -0.42f), V(f * 0.18f, 1.1f, -0.36f), 0.014f, 0.014f, chrome, 12, 5); v.tube(V(f * 0.18f, 1.1f, -0.36f), V(f * 0.38f, 1.05f, -0.22f), 0.014f, 0.014f, chrome, 12, 5); v.tube(V(f * 0.3f, 1.072f, -0.276f), V(f * 0.4f, 1.045f, -0.206f), 0.022f, 0.022f, dark, 13, 6);
        v.tube(V(f * 0.24f, 1.09f, -0.32f), V(f * 0.3f, 1.24f, -0.34f), 0.008f, 0.008f, chrome, 12, 4, false); v.ellip(V(f * 0.32f, 1.26f, -0.34f), 0.055f, 0.04f, 0.015f, chrome, 12, 6, 4); v.box(f * 0.2f, 0.06f, 0.31f, 0.335f, 0.08f, 0.05f, dark, 13); }
    v.box(0, 0.06f, 0.3f, 0.5f, 0.12f, 0.24f, steel, 12); v.disc(V(0.126f, 0.4f, 0.12f), 0.1f, V(1, 0, 0), chrome, 12); v.disc(V(-0.126f, 0.4f, 0.12f), 0.1f, V(-1, 0, 0), chrome, 12);   /* the V-twin */
    for (int i = 0; i < 2; i++) { vec3 a = V(0, 0.46f, -0.04f + 0.06f * i), e = V(0, 0.74f, i ? 0.2f : -0.2f); v.tube(a, e, 0.075f, 0.08f, steel, 12, 10); for (int k = 1; k < 5; k++) { vec3 p = mix(a, e, k / 5.0f + 0.05f), d = norm(e - a) * 0.012f; v.tube(p - d, p + d, 0.108f, 0.108f, k == 4 ? chrome : dark, 12, 10); } }
    C3 tank = uW >= 2 ? carbon : pc; v.ellip(V(0, 0.86f, -0.17f), 0.155f, 0.125f, 0.31f, tank, 10, 12, 8); v.disc(V(0, 0.988f, -0.2f), 0.035f, V(0, 1, 0), chrome, 12, 8);
    v.ellip(V(0, 0.8f, 0.22f), 0.15f, 0.06f, 0.24f, seat, 13, 10, 6); v.ellip(V(0, 0.84f, 0.52f), 0.115f, 0.055f, 0.2f, seat, 13, 10, 6); C3 tail = uW >= 3 ? carbon : pc; v.ellip(V(0, 0.75f, 0.68f), 0.1f, 0.07f, 0.32f, tail, 10, 10, 6);
    if (uN >= 1) for (int s = (uN >= 2 ? -1 : 0); s <= (uN >= 2 ? 1 : 0); s += 2) { float x = s * 0.055f; for (int k = 0; k < 6; k++) { auto P = [&](int j, float dx) { float z = -0.17f + 0.29f * (j / 3.0f - 1), q = 1 - (z + 0.17f) * (z + 0.17f) / 0.0961f - (x + dx) * (x + dx) / 0.024f; return V(x + dx, 0.866f + 0.127f * sqrtf(tmax(q, 0.0f)), z); }; v.face(P(k, -0.022f), P(k, 0.022f), P(k + 1, 0.022f), P(k + 1, -0.022f), V(0, 1, 0), stripe, 10); } if (uN >= 3) v.side(s < 0 ? -1.0f : 1.0f, 0.104f, 0.5f, 0.9f, 0.735f, 0.765f, stripe, 10); if (uN < 2) break; }
    int np = uE == 0 ? 1 : uE == 1 ? 2 : 4; float er = 0.036f + 0.007f * uE; for (int i = 0; i < np; i++) { float f = i & 1 ? -1.0f : 1.0f, y = 0.32f + 0.13f * (i >> 1); v.tube(V(f * 0.1f, 0.58f, -0.18f), V(f * 0.17f, y + 0.04f, -0.06f), 0.026f, er * 0.8f, chrome, 12, 7, false); v.tube(V(f * 0.17f, y + 0.04f, -0.06f), V(f * 0.18f, y, 0.4f), er * 0.8f, er, chrome, 12, 8, false); v.tube(V(f * 0.18f, y, 0.4f), V(f * 0.19f, y + 0.03f, 0.98f), er * 1.25f, er * 1.35f, chrome, 12, 8); v.disc(V(f * 0.19f, y + 0.03f, 0.984f), er, V(0, 0, 1), dark, 13, 8); }
    if (uE >= 3) { v.box(0.17f, -0.02f, 0.5f, 0.68f, 0.07f, 0.12f, chrome, 12); v.disc(V(0.246f, 0.59f, -0.02f), 0.07f, V(1, 0, 0), dark, 13); }
    if (uG >= 1) { for (int k = 0; k < 4; k++) { float a0 = -0.9f + k * 0.45f, a1 = a0 + 0.45f; vec3 p0 = V(sinf(a0) * 0.17f, 0.96f, -0.5f - cosf(a0) * 0.16f), p1 = V(sinf(a1) * 0.17f, 0.96f, -0.5f - cosf(a1) * 0.16f), u = V(0, 0.28f, 0.14f); v.face(p0, p1, p1 + u, p0 + u, V(sinf(a0), 0.3f, -1), col3(0.1f, 0.12f, 0.14f), 11); } }
    if (uG >= 2) v.hull(-0.36f, 0.34f, 0.2f, 0.36f, 0.16f, 0.05f, 0.1f, tail, 10); if (uG >= 3) { v.box(0, 0.95f, 0.98f, 1.0f, 0.24f, 0.09f, dark, 10); for (int s = -1; s <= 1; s += 2) v.box(s * 0.08f, 0.9f, 0.78f, 0.98f, 0.01f, 0.05f, dark, 13); }
    v.ellip(V(0, 0.9f, -0.63f), 0.105f, 0.105f, 0.1f, chrome, 12, 10, 7);
    // the rider: leathers and an open-face lid, drawn only when somebody is riding
    VB q; q.b.v = &m.rider; C3 coat = col3(0.09f, 0.07f, 0.065f), jeans = col3(0.09f, 0.11f, 0.18f), boot = col3(0.04f, 0.035f, 0.03f), skin = col3(0.8f, 0.6f, 0.46f), lid = col3(0.85f, 0.82f, 0.74f);
    vec3 hip = V(0, 0.93f, 0.24f), neck = V(0, 1.42f, 0.06f); q.tube(hip, neck, 0.165f, 0.2f, coat, 13, 9); q.ellip(hip, 0.18f, 0.12f, 0.16f, jeans, 13, 9, 6); q.ellip(neck, 0.23f, 0.09f, 0.12f, coat, 13, 9, 6);
    q.ellip(V(0, 1.6f, -0.01f), 0.105f, 0.13f, 0.12f, skin, 13, 9, 7); q.ellip(V(0, 1.655f, 0.02f), 0.138f, 0.125f, 0.15f, lid, 10, 10, 7); q.box(0, -0.1f, 1.585f, 1.635f, 0.1f, 0.035f, col3(0.05f, 0.05f, 0.06f), 11);
    for (int s = -1; s <= 1; s += 2) { float f = (float)s; vec3 sh = V(f * 0.21f, 1.4f, 0.05f), el = V(f * 0.34f, 1.18f, -0.03f), gr = V(f * 0.35f, 1.07f, -0.23f), hp = V(f * 0.11f, 0.9f, 0.2f), kn = V(f * 0.23f, 0.77f, -0.17f), ft = V(f * 0.21f, 0.4f, 0.08f);
        q.tube(sh, el, 0.068f, 0.055f, coat, 13, 7); q.tube(el, gr, 0.055f, 0.042f, coat, 13, 7); q.ellip(gr, 0.045f, 0.045f, 0.055f, boot, 13, 6, 4); q.tube(hp, kn, 0.095f, 0.07f, jeans, 13, 7); q.ellip(kn, 0.075f, 0.075f, 0.075f, jeans, 13, 6, 4); q.tube(kn, ft, 0.068f, 0.055f, jeans, 13, 7); q.box(f * 0.21f, 0.03f, 0.335f, 0.43f, 0.05f, 0.13f, boot, 13); }
}
static void buildVehicle(int id, vec3 paint, const Tune& t, CarModel& m) {
    const CarSpec& s = CARS[id]; m.body.clear(); m.wheel.clear(); m.trailer.clear(); m.rider.clear(); m.axles.clear(); VB v; v.b.v = &m.body; int uT = t.up[UP_TIRES], uW = t.up[UP_WEIGHT];
    const float L = s.len, W = s.wid, hw = W / 2, r = s.wheelR, zN = -L / 2, zT = L / 2, wb = wheelbaseOf(s), aF = -wb / 2, aR = wb / 2, H = s.hgt, out = hw + 0.008f; const LampP lp = lampsOf(id);
    C3 pc = colv(paint), dark = col3(0.06f, 0.06f, 0.07f), chrome = col3(0.82f, 0.83f, 0.86f), carbon = col3(0.055f, 0.058f, 0.065f), glass = col3(0.1f, 0.12f, 0.14f), cream = col3(0.86f, 0.83f, 0.74f), steel = col3(0.42f, 0.43f, 0.45f), amber = col3(1.0f, 0.55f, 0.12f), red = col3(0.6f, 0.06f, 0.05f);
    float lum = paint.x * 0.3f + paint.y * 0.59f + paint.z * 0.11f; C3 ink = lum > 0.45f ? col3(0.07f, 0.07f, 0.08f) : cream, stripe = lum > 0.72f ? col3(0.07f, 0.07f, 0.08f) : col3(0.95f, 0.95f, 0.93f), bump = uW >= 1 ? carbon : chrome; u8 bm = uW >= 1 ? 10 : 12;
    m.len = L; m.wid = W; m.hgt = H; m.wheelR = r; m.track = W - 0.28f; m.wheelbase = wb; m.bike = s.style == BS_BIKE; float lampR = 0.12f;
    float tw = (s.style >= BS_BOX ? 0.27f : 0.24f) + 0.02f * uT; m.wheelX = hw - tw / 2 + 0.02f; m.dualX = tw + 0.03f;
    auto axle = [&](float z, bool dual, int src, bool tr) { Axle a = { z, dual, src, tr }; m.axles.push_back(a); };
    auto grille = [&](float z, float hx, float y0, float y1, int n) { v.end(z - 0.008f, -1, -hx, hx, y0, y1, dark, 13); for (int k = 0; k < n; k++) { float y = y0 + (y1 - y0) * (k + 0.5f) / n; v.box(0, z - 0.015f, y - 0.014f, y + 0.014f, hx, 0.014f, chrome, 12); } v.box(0, z - 0.012f, y1, y1 + 0.03f, hx + 0.03f, 0.02f, chrome, 12); };
    auto bumper = [&](float z, float y, float hx, C3 c, u8 mt) { v.box(0, z, y - 0.09f, y + 0.09f, hx, 0.07f, c, mt); };
    auto screen = [&](float z, float hx, float y0, float y1, bool split) { v.end(z - 0.01f, -1, -hx, hx, y0, y1, glass, 11); if (split) v.box(0, z - 0.012f, y0, y1, 0.02f, 0.012f, pc, 10); for (int k = -1; k <= 1; k += 2) v.tube(V(k * 0.3f * hx, y0, z - 0.03f), V(k * 0.62f * hx, y0 + (y1 - y0) * 0.6f, z - 0.03f), 0.01f, 0.01f, dark, 13, 4, false); };
    auto plate = [&](float z, float dir, float y) { v.end(z + dir * 0.01f, dir, -0.17f, 0.17f, y, y + 0.09f, col3(0.92f, 0.86f, 0.45f), 13); };
    auto frameRails = [&](float z0, float z1, float y0, float y1) { v.box(0, (z0 + z1) * 0.5f, y0, y1, hw * 0.42f, (z1 - z0) * 0.5f, dark, 13); };
    auto star = [&](vec3 c, vec3 n, float R) { C3 b = col3(0.07f, 0.18f, 0.5f); vec3 up = V(0, 1, 0), q = norm(cross(-n, up)); for (int k = 0; k < 3; k++) { float a = k * PI / 3; vec3 d = up * cosf(a) + q * sinf(a), e = q * cosf(a) - up * sinf(a); v.b.quadN(c - d * R - e * (R * 0.26f), c - d * R + e * (R * 0.26f), c + d * R + e * (R * 0.26f), c + d * R - e * (R * 0.26f), n, b, 13); } };
    if (s.style == BS_BIKE) { buildBike(v, t, pc, stripe, m); bikeWheel(m.wheel, r, uT); m.wheelX = 0.0001f; axle(aF, false, 0, false); axle(aR, false, 2, false); lampR = 0.085f; }
    else truckWheel(m.wheel, r, tw, uT, 0);
    if (s.style == BS_VAN) {   // a walk-in delivery van
        v.hull(zN + 0.55f, zT, 0.45f, H, hw, 0.2f, 0.1f, pc, 10); v.hull(zN, zN + 0.9f, 0.45f, 1.28f, hw * 0.96f, 0.16f, 0.12f, pc, 10);
        screen(zN + 0.55f, hw - 0.18f, 1.34f, 2.12f, true); v.windows(out, zN + 0.8f, zN + 1.65f, 1, 1.3f, 2.05f, 0.04f, glass); for (int k = -1; k <= 1; k += 2) { v.side((float)k, out, zN + 0.7f, zN + 0.73f, 0.5f, 2.2f, dark, 13); v.side((float)k, out, zN + 1.72f, zN + 1.75f, 0.5f, 2.2f, dark, 13); v.side((float)k, out, zN + 0.6f, zT - 0.12f, 1.12f, 1.17f, chrome, 12); }
        v.end(zT + 0.006f, 1, -0.012f, 0.012f, 0.55f, 2.25f, dark, 13); for (int k = -1; k <= 1; k += 2) v.end(zT + 0.008f, 1, k > 0 ? 0.14f : -hw + 0.28f, k > 0 ? hw - 0.28f : -0.14f, 1.5f, 2.05f, glass, 11);
        v.textSides(out + 0.002f, 1.72f, 0.85f, 0.36f, "PARCEL", ink, 13); v.well(out, aF, r, r * 1.22f, 0.45f); v.well(out, aR, r, r * 1.22f, 0.45f); grille(zN, 0.42f, 0.62f, 1.1f, 6);
        bumper(zN - 0.06f, 0.5f, hw * 0.98f, bump, bm); bumper(zT + 0.05f, 0.5f, hw * 0.98f, bump, bm); plate(zT, 1, 0.68f); v.mirrors(hw, 1.65f, zN + 0.65f, chrome); axle(aF, false, 0, false); axle(aR, false, 2, false);
        Kit k = { hw, zN + 0.65f, zT - 0.12f, 0.45f, 0.86f, H, zN + 0.8f, zT - 0.2f, hw - 0.1f, zT + 0.07f, 0.5f, aF, aR, r, false }; dressUp(v, k, t, stripe);
    } else if (s.style == BS_AMBO) {
        v.hull(zN, zN + 1.2f, 0.46f, 1.24f, hw * 0.94f, 0.16f, 0.12f, pc, 10); v.hull(zN + 0.85f, zN + 2.5f, 0.46f, 2.06f, hw * 0.96f, 0.2f, 0.16f, pc, 10); v.hull(zN + 2.35f, zT, 0.5f, H, hw, 0.14f, 0.06f, pc, 10);
        screen(zN + 0.85f, hw * 0.96f - 0.2f, 1.28f, 1.86f, false); v.windows(hw * 0.96f + 0.006f, zN + 1.15f, zN + 2.05f, 1, 1.26f, 1.84f, 0.04f, glass); C3 org = col3(0.85f, 0.28f, 0.05f);
        for (int k = -1; k <= 1; k += 2) { v.side((float)k, out, zN + 2.45f, zT - 0.08f, 1.02f, 1.24f, org, 10); v.side((float)k, hw * 0.96f + 0.006f, zN + 1.02f, zN + 2.34f, 1.02f, 1.24f, org, 10); star(V(k * (out + 0.004f), 1.82f, 1.95f), V((float)k, 0, 0), 0.34f); }
        v.textSides(out + 0.003f, 2.4f, 0.95f, 0.2f, "AMBULANCE", red, 13); v.windows(out + 0.002f, zN + 2.75f, zN + 3.55f, 1, 1.5f, 1.95f, 0.02f, glass); v.end(zT + 0.006f, 1, -0.012f, 0.012f, 0.55f, 2.4f, dark, 13); v.end(zT + 0.006f, 1, -hw + 0.1f, hw - 0.1f, 1.02f, 1.24f, org, 10); for (int k = -1; k <= 1; k += 2) v.end(zT + 0.01f, 1, k > 0 ? 0.14f : -0.72f, k > 0 ? 0.72f : -0.14f, 1.5f, 2.0f, glass, 11); v.text(V(0, 2.3f, zT + 0.012f), V(0, 0, 1), 0.18f, "AMBULANCE", red, 13);
        v.well(hw * 0.96f + 0.004f, aF, r, r * 1.24f, 0.46f); v.well(out, aR, r, r * 1.24f, 0.46f); grille(zN, 0.4f, 0.62f, 1.06f, 6); bumper(zN - 0.06f, 0.52f, hw * 0.96f, bump, bm); bumper(zT + 0.05f, 0.5f, hw * 0.98f, bump, bm); plate(zT, 1, 0.68f); v.mirrors(hw * 0.96f, 1.4f, zN + 1.05f, chrome); axle(aF, false, 0, false); axle(aR, true, 2, false);
        Kit k = { hw, zN + 2.45f, zT - 0.08f, 0.5f, 0.72f, H, zN + 2.5f, zT - 0.15f, hw - 0.1f, zT + 0.07f, 0.55f, aF, aR, r, false }; dressUp(v, k, t, stripe);
    } else if (s.style == BS_BOX) {
        frameRails(zN + 0.5f, zT - 0.05f, 0.5f, 0.86f); v.hull(zN, zN + 1.35f, 0.62f, 1.5f, hw * 0.78f, 0.22f, 0.16f, pc, 10); v.hull(zN + 1.0f, zN + 2.45f, 0.62f, 2.4f, hw * 0.93f, 0.24f, 0.16f, pc, 10); v.hull(zN + 2.6f, zT, 0.92f, H, hw, 0.05f, 0.03f, cream, 13);
        for (int k = -1; k <= 1; k += 2) { v.guard(k * (hw * 0.86f), 0.16f, r, aF, r * 1.24f, 0.1f, 2.7f, pc, 10); v.side((float)k, out, zN + 2.65f, zT - 0.05f, 1.0f, 1.32f, pc, 10); v.tube(V(k * (hw - 0.26f), 0.66f, 0.05f), V(k * (hw - 0.26f), 0.66f, 1.15f), 0.2f, 0.2f, steel, 12, 10); }
        screen(zN + 1.0f, hw * 0.93f - 0.2f, 1.54f, 2.16f, true); v.windows(hw * 0.93f + 0.006f, zN + 1.25f, zN + 2.1f, 1, 1.5f, 2.12f, 0.04f, glass); v.textSides(out + 0.002f, 2.25f, (zN + 2.6f + zT) * 0.5f, 0.52f, "MULE CO", pc, 13);
        for (int k = 0; k < 7; k++) v.end(zT + 0.008f, 1, -hw + 0.1f, hw - 0.1f, 1.05f + k * 0.29f, 1.3f + k * 0.29f, steel, 13); grille(zN, 0.4f, 0.74f, 1.34f, 7);
        bumper(zN - 0.06f, 0.6f, hw * 0.96f, bump, bm); bumper(zT - 0.02f, 0.62f, hw * 0.94f, dark, 13); plate(zT, 1, 0.66f); v.mirrors(hw * 0.93f, 1.85f, zN + 1.2f, chrome); axle(aF, false, 0, false); axle(aR, true, 2, false);
        Kit k = { hw, zN + 2.65f, zT - 0.05f, 0.92f, 1.4f, H, zN + 2.7f, zT - 0.1f, hw * 0.8f, zN + 2.52f, 0.8f, aF, aR, r, false }; dressUp(v, k, t, pc);
    } else if (s.style == BS_SCHOOL) {
        frameRails(zN + 0.5f, zT, 0.45f, 0.75f); v.hull(zN, zN + 2.0f, 0.62f, 1.6f, hw * 0.74f, 0.24f, 0.16f, pc, 10); v.hull(zN + 1.65f, zT, 0.6f, H, hw, 0.34f, 0.14f, pc, 10); for (int k = -1; k <= 1; k += 2) v.guard(k * (hw * 0.86f), 0.17f, r, aF, r * 1.24f, 0.1f, 2.9f, dark, 10);
        screen(zN + 1.65f, hw - 0.28f, 1.66f, 2.4f, true); v.windows(out, zN + 1.95f, zT - 0.3f, 9, 1.72f, 2.38f, 0.12f, glass); for (int k = -1; k <= 1; k += 2) for (float y : { 0.92f, 1.24f, 1.56f }) v.side((float)k, out + 0.002f, zN + 1.85f, zT - 0.15f, y, y + 0.05f, dark, 13);
        v.text(V(0, 2.62f, zN + 1.63f), V(0, 0, -1), 0.2f, "SCHOOL BUS", dark, 13); v.text(V(0, 2.62f, zT + 0.012f), V(0, 0, 1), 0.2f, "SCHOOL BUS", dark, 13); v.end(zT + 0.006f, 1, -0.42f, 0.42f, 0.85f, 2.35f, dark, 13); v.end(zT + 0.01f, 1, -0.36f, 0.36f, 1.6f, 2.28f, glass, 11); for (int k = -1; k <= 1; k += 2) v.end(zT + 0.01f, 1, k > 0 ? 0.54f : -1.0f, k > 0 ? 1.0f : -0.54f, 1.72f, 2.32f, glass, 11);
        for (int k = -1; k <= 1; k += 2) { v.disc(V(k * 0.98f, 2.62f, zN + 1.625f), 0.08f, V(0, 0, -1), amber, 14, 8); v.disc(V(k * 0.98f, 2.62f, zT + 0.014f), 0.08f, V(0, 0, 1), col3(0.7f, 0.06f, 0.04f), 14, 8); }
        v.disc(V(-hw - 0.03f, 1.4f, zN + 2.35f), 0.23f, V(-1, 0, 0), red, 13, 8); v.text(V(-hw - 0.036f, 1.4f, zN + 2.35f), V(-1, 0, 0), 0.14f, "STOP", cream, 13);
        v.well(out, aR, r, r * 1.22f, 0.6f); grille(zN, 0.42f, 0.74f, 1.42f, 8); bumper(zN - 0.06f, 0.62f, hw * 0.96f, uW >= 1 ? carbon : dark, 10); bumper(zT + 0.05f, 0.62f, hw * 0.98f, uW >= 1 ? carbon : dark, 10); plate(zT, 1, 0.74f); v.mirrors(hw, 1.95f, zN + 1.65f, chrome); axle(aF, false, 0, false); axle(aR, true, 2, false);
        Kit k = { hw, zN + 1.85f, zT - 0.15f, 0.6f, 1.0f, H, zN + 1.9f, zT - 0.2f, hw - 0.12f, zT + 0.08f, 0.6f, aF, aR, r, false }; dressUp(v, k, t, stripe);
    } else if (s.style == BS_BUS) {
        v.hull(zN, zT, 0.36f, H, hw, 0.36f, 0.16f, cream, 10); for (int k = -1; k <= 1; k += 2) { v.side((float)k, out, zN + 0.16f, zT - 0.16f, 0.4f, 1.2f, pc, 10); v.side((float)k, out + 0.002f, zN + 0.16f, zT - 0.16f, 1.2f, 1.26f, chrome, 12); v.side((float)k, out + 0.002f, zN + 0.16f, zT - 0.16f, 0.76f, 0.79f, chrome, 12); }
        v.end(zN - 0.004f, -1, -hw + 0.1f, hw - 0.1f, 0.4f, 1.2f, pc, 10); v.end(zT + 0.004f, 1, -hw + 0.1f, hw - 0.1f, 0.4f, 1.2f, pc, 10); screen(zN, hw - 0.2f, 1.34f, 2.4f, true); v.windows(out + 0.002f, zN + 1.5f, zT - 0.5f, 8, 1.42f, 2.3f, 0.14f, glass);
        v.side(-1, out + 0.002f, zN + 0.35f, zN + 1.35f, 1.42f, 2.3f, glass, 11); v.side(1, out + 0.004f, zN + 0.3f, zN + 1.4f, 0.5f, 2.34f, glass, 11); v.side(1, out + 0.006f, zN + 0.83f, zN + 0.87f, 0.5f, 2.34f, chrome, 12);   /* the door is on the curb side */
        v.end(zN - 0.012f, -1, -0.8f, 0.8f, 2.48f, 2.78f, dark, 13); v.text(V(0, 2.63f, zN - 0.018f), V(0, 0, -1), 0.2f, "DOWNTOWN", amber, 14); v.end(zT + 0.01f, 1, -0.8f, 0.8f, 1.5f, 2.3f, glass, 11); for (int k = 0; k < 5; k++) v.end(zT + 0.012f, 1, -0.6f, 0.6f, 0.52f + k * 0.12f, 0.58f + k * 0.12f, dark, 13);
        v.well(out + 0.004f, aF, r, r * 1.2f, 0.36f); v.well(out + 0.004f, aR, r, r * 1.2f, 0.36f); bumper(zN - 0.05f, 0.5f, hw * 0.98f, bump, bm); bumper(zT + 0.05f, 0.46f, hw * 0.98f, bump, bm); v.mirrors(hw, 1.95f, zN + 0.1f, chrome); v.box(0, 1.6f, H - 0.02f, H + 0.18f, 0.7f, 0.9f, steel, 13); axle(aF, false, 0, false); axle(aR, true, 2, false);
        Kit k = { hw, zN + 0.16f, zT - 0.16f, 0.4f, 0.86f, H, zN + 0.25f, zT - 0.25f, hw - 0.14f, zT + 0.08f, 0.5f, aF, aR, r, false }; dressUp(v, k, t, stripe);
    } else if (s.style == BS_FIRE) {
        const float cab = zN + 2.9f, body = zN + 3.65f; frameRails(zN + 0.4f, zT, 0.45f, 0.8f); v.hull(zN, cab, 0.56f, 2.78f, hw, 0.3f, 0.2f, pc, 10); v.hull(body, zT, 0.56f, 2.42f, hw, 0.08f, 0.05f, pc, 10);
        screen(zN, hw - 0.2f, 1.58f, 2.42f, true); v.windows(out, zN + 0.4f, cab - 0.12f, 2, 1.56f, 2.36f, 0.24f, glass); v.box(0, (cab + body) * 0.5f, 0.6f, 2.1f, hw * 0.92f, (body - cab) * 0.5f, chrome, 12);   /* the pump, with its gauges and valves */
        for (int k = -1; k <= 1; k += 2) { float f = (float)k, px = hw * 0.92f + 0.012f; for (int i = 0; i < 3; i++) v.disc(V(f * px, 1.75f, cab + 0.18f + i * 0.2f), 0.075f, V(f, 0, 0), i == 1 ? cream : dark, 13, 10); for (int i = 0; i < 2; i++) v.tube(V(f * px, 1.05f, cab + 0.2f + i * 0.36f), V(f * (px + 0.12f), 1.02f, cab + 0.2f + i * 0.36f), 0.075f, 0.085f, steel, 12, 10);
            v.side(f, out, zN + 0.2f, cab - 0.05f, 1.28f, 1.42f, cream, 10); v.side(f, out, body + 0.05f, zT - 0.05f, 0.72f, 0.84f, cream, 10);
            float d = (zT - body - 0.2f) / 4; for (int i = 0; i < 4; i++) { float z0 = body + 0.1f + d * i + 0.05f, z1 = body + 0.1f + d * (i + 1) - 0.05f; bool over = z0 < aR + r * 1.3f && z1 > aR - r * 1.3f; float y0 = over ? 1.32f : 0.94f; v.side(f, out, z0, z1, y0, 2.2f, steel, 12); for (float y = y0 + 0.12f; y < 2.18f; y += 0.13f) v.side(f, out + 0.003f, z0 + 0.02f, z1 - 0.02f, y, y + 0.025f, dark, 13); }
            v.tube(V(f * 0.92f, 2.5f, body + 0.1f), V(f * 0.92f, 2.5f, zT - 0.1f), 0.025f, 0.025f, chrome, 12, 5, false); }
        v.textSides(out + 0.003f, 1.02f, zN + 0.72f, 0.3f, "FIRE", cream, 13); v.text(V(0, 1.18f, zN - 0.02f), V(0, 0, -1), 0.18f, "FIRE", cream, 13); v.text(V(0, 1.98f, zT + 0.012f), V(0, 0, 1), 0.26f, "LADDER 9", cream, 13);
        float y0 = 2.66f, za = zN + 1.7f, zb = zT + 0.35f; for (int k = -1; k <= 1; k += 2) { for (int e = 0; e < 2; e++) v.box(k * 0.36f, (za + zb) * 0.5f, y0 + 0.2f + e * 0.24f, y0 + 0.25f + e * 0.24f, 0.025f, (zb - za) * 0.5f, chrome, 12); for (int i = 0; i < 9; i++) { float q0 = za + (zb - za) * i / 9, q1 = za + (zb - za) * (i + 1) / 9; v.tube(V(k * 0.36f, y0 + (i & 1 ? 0.23f : 0.46f), q0), V(k * 0.36f, y0 + (i & 1 ? 0.46f : 0.23f), q1), 0.014f, 0.014f, chrome, 12, 4, false); } }
        for (int i = 0; i < 20; i++) { float z = za + (zb - za) * (i + 0.5f) / 20; v.box(0, z, y0 + 0.21f, y0 + 0.24f, 0.35f, 0.018f, chrome, 12); } v.b.prism(V(0, 2.4f, zT - 1.3f), 0.42f, 0.5f, 0.42f, 12, steel, 12, true);   /* the ladder on its turntable */
        for (int k = 0; k < 6; k++) v.end(zT + 0.01f, 1, -hw + 0.1f + k * (2 * hw - 0.2f) / 6, -hw + 0.1f + (k + 0.5f) * (2 * hw - 0.2f) / 6, 0.66f, 0.86f, cream, 13); v.well(out + 0.004f, aF, r, r * 1.2f, 0.56f); v.well(out + 0.004f, aR, r, r * 1.2f, 0.56f); grille(zN, 0.5f, 0.72f, 1.02f, 4);
        v.box(0, zN - 0.16f, 0.5f, 0.72f, hw, 0.18f, bump, bm); v.ellip(V(0.6f, 0.82f, zN - 0.16f), 0.1f, 0.12f, 0.1f, col3(0.86f, 0.62f, 0.2f), 12, 10, 6); bumper(zT + 0.1f, 0.6f, hw * 0.98f, steel, 12); v.mirrors(hw, 1.95f, zN + 0.2f, chrome); axle(aF, false, 0, false); axle(aR, true, 2, false);
        Kit k = { hw, body, zT - 0.05f, 0.56f, 0.6f, 2.42f, body + 0.05f, zT - 0.1f, hw - 0.12f, cab + 0.12f, 1.9f, aF, aR, r, false }; dressUp(v, k, t, stripe);
    } else if (s.style == BS_SEMI) {
        const float nose = zN + 2.0f, cab = zN + 3.1f, sl = zN + 4.0f, cw = hw * 0.86f; frameRails(zN + 0.4f, zT, 0.62f, 0.95f); v.hull(zN, nose, 0.8f, 1.86f, hw * 0.52f, 0.24f, 0.12f, pc, 10); v.hull(nose - 0.35f, cab, 0.8f, 2.95f, cw, 0.28f, 0.18f, pc, 10); v.hull(cab - 0.1f, sl, 0.8f, H, cw, 0.3f, 0.14f, pc, 10);
        for (int k = -1; k <= 1; k += 2) { float f = (float)k; v.guard(f * (hw - 0.26f), 0.24f, r, aF, r * 1.26f, 0.0f, 2.8f, pc, 10); v.ellip(V(f * lp.hx, lp.hy, -lp.hz + 0.14f), 0.17f, 0.17f, 0.14f, chrome, 12, 10, 6);
            v.tube(V(f * (hw - 0.34f), 0.72f, -0.95f), V(f * (hw - 0.34f), 0.72f, 0.5f), 0.31f, 0.31f, chrome, 12, 12); v.box(f * (hw - 0.3f), -1.35f, 0.42f, 0.5f, 0.22f, 0.32f, steel, 12); v.box(f * (hw - 0.3f), -1.3f, 0.72f, 0.78f, 0.2f, 0.28f, steel, 12);
            v.guard(f * (hw - 0.32f), 0.28f, r, aR, r * 1.9f, 0.95f, 2.2f, dark, 13); v.side(f, cw + 0.006f, zN + 2.1f, sl - 0.16f, 1.62f, 1.68f, chrome, 12); }
        v.windows(cw + 0.006f, nose - 0.02f, cab - 0.18f, 1, 1.86f, 2.56f, 0.04f, glass); screen(nose - 0.35f, cw - 0.2f, 1.92f, 2.58f, true); v.face(V(-cw + 0.05f, 2.7f, nose - 0.37f), V(cw - 0.05f, 2.7f, nose - 0.37f), V(cw - 0.05f, 2.56f, nose - 0.72f), V(-cw + 0.05f, 2.56f, nose - 0.72f), V(0, 1, 0), bump, bm);   /* a sun visor */
        for (int i = 0; i < 5; i++) v.box((i - 2) * 0.42f, nose - 0.1f, 2.94f, 3.02f, 0.05f, 0.05f, amber, 14); v.end(zN - 0.01f, -1, -0.46f, 0.46f, 0.86f, 1.68f, dark, 13); for (int k = 0; k < 9; k++) v.box(-0.42f + k * 0.105f, zN - 0.02f, 0.86f, 1.68f, 0.012f, 0.014f, chrome, 12); v.box(0, zN - 0.015f, 1.68f, 1.76f, 0.5f, 0.03f, chrome, 12); for (int k = -1; k <= 1; k += 2) v.box(k * 0.48f, zN - 0.015f, 0.84f, 1.72f, 0.03f, 0.03f, chrome, 12);
        v.box(0, zN - 0.12f, 0.46f, 0.82f, hw * 0.98f, 0.08f, bump, bm); v.mirrors(cw, 2.15f, nose - 0.2f, chrome); v.box(0, 2.2f, 0.95f, 1.1f, 0.48f, 0.55f, steel, 13);
        for (int k = -1; k <= 1; k += 2) v.end(zT + 0.01f, 1, k > 0 ? hw - 0.62f : -hw + 0.08f, k > 0 ? hw - 0.08f : -hw + 0.62f, 0.3f, 0.92f, dark, 13);
        axle(aF, false, 0, false); axle(aR - 0.64f, true, 2, false); axle(aR + 0.64f, true, 2, false);
        Kit k = { cw, zN + 2.1f, sl - 0.16f, 0.72f, 1.2f, H, cab, sl - 0.15f, cw - 0.12f, sl + 0.1f, 0.95f, aF, aR - 0.9f, r, true }; dressUp(v, k, t, stripe);
        // the trailer, in its own space: z = 0 at the hitch, heights off the ground
        VB q; q.b.v = &m.trailer; const float f0 = -0.9f, f1 = 10.2f, y0 = 1.18f, y1 = 4.0f; q.hull(f0, f1, y0, y1, hw, 0.05f, 0.03f, cream, 13); q.box(0, (f0 + f1) * 0.5f, 0.98f, 1.2f, hw * 0.4f, (f1 - f0) * 0.5f, dark, 13);
        for (int k = -1; k <= 1; k += 2) { float f = (float)k; q.side(f, out, f0 + 0.05f, f1 - 0.05f, y0 + 0.04f, y0 + 0.4f, pc, 10); q.side(f, out, f0 + 0.05f, f1 - 0.05f, y1 - 0.2f, y1 - 0.1f, pc, 10); for (int i = 1; i < 9; i++) { float z = f0 + (f1 - f0) * i / 9; q.side(f, out + 0.002f, z - 0.012f, z + 0.012f, y0 + 0.42f, y1 - 0.22f, col3(0.6f, 0.58f, 0.52f), 13); }
            q.box(f * 0.7f, 2.0f, 0.22f, 1.0f, 0.06f, 0.06f, steel, 13); q.box(f * 0.7f, 2.0f, 0.16f, 0.22f, 0.16f, 0.14f, steel, 13); q.box(f * (hw - 0.04f), 5.0f, 0.55f, 0.95f, 0.02f, 1.9f, steel, 13); for (int i = 0; i < 4; i++) q.box(f * (hw - 0.01f), 0.4f + i * 3.0f, y0 - 0.02f, y0 + 0.05f, 0.03f, 0.05f, amber, 14); }
        q.textSides(out + 0.004f, 2.72f, 4.6f, 1.05f, "LONGHAUL", pc, 13); q.end(f0 - 0.006f, -1, -hw + 0.2f, hw - 0.2f, y0 + 0.2f, y1 - 0.2f, pc, 10); q.end(f1 + 0.006f, 1, -0.015f, 0.015f, y0 + 0.05f, y1 - 0.1f, dark, 13); for (int k = -1; k <= 1; k += 2) for (float x : { 0.35f, 0.85f }) q.tube(V(k * x, y0 + 0.1f, f1 + 0.03f), V(k * x, y1 - 0.15f, f1 + 0.03f), 0.018f, 0.018f, steel, 12, 5, false);
        q.box(0, f1 - 0.05f, 0.52f, 0.64f, hw * 0.9f, 0.06f, red, 13); for (int k = -1; k <= 1; k += 2) { q.box(k * 0.7f, f1 - 0.05f, 0.6f, 1.0f, 0.04f, 0.05f, dark, 13); q.end(9.4f + r + 0.14f, 1, k > 0 ? hw - 0.62f : -hw + 0.08f, k > 0 ? hw - 0.08f : -hw + 0.62f, 0.28f, 1.0f, dark, 13); } q.end(f1 + 0.01f, 1, -0.17f, 0.17f, 0.84f, 0.93f, col3(0.92f, 0.86f, 0.45f), 13);
        m.trTailA = m.trailer.size(); for (int k = -1; k <= 1; k += 2) { q.disc(V(k * lp.tx, lp.ty, f1 + 0.02f), 0.1f, V(0, 0, 1), col3(0.22f, 0.02f, 0.01f), 14); q.disc(V(k * (lp.tx - 0.26f), lp.ty, f1 + 0.02f), 0.1f, V(0, 0, 1), col3(0.22f, 0.02f, 0.01f), 14); } m.trTailB = m.trailer.size(); axle(8.12f, true, 2, true); axle(9.4f, true, 2, true); lampR = 0.13f;
    }
    // chrome rims round the lamps, indicators beside them, reflectors and marker lamps along the flanks
    for (int k = m.bike ? 1 : -1; k <= 1; k += 2) { hoop(v.b, V(k * lp.hx, lp.hy, -lp.hz), V(0, 0, 1), lampR + 0.008f, 0.016f, chrome, 12, 20, 6); if (m.bike) continue; float f = (float)k; puff(v.b, V(f * lp.hx, lp.hy - lampR - 0.065f, -lp.hz + 0.02f), 0.075f, 0.026f, 0.025f, 0, 0.5f, col3(0.6f, 0.27f, 0.03f), 13);
        if (s.style != BS_SEMI) { hoop(v.b, V(f * lp.tx, lp.ty, lp.tz), V(0, 0, 1), 0.106f, 0.012f, chrome, 12, 18, 5); puff(v.b, V(f * lp.tx, lp.ty - 0.17f, lp.tz), 0.075f, 0.03f, 0.018f, 0, 0.5f, col3(0.6f, 0.27f, 0.03f), 13); }
        if (s.style != BS_SEMI) for (int i = 0; i < 3; i++) { float z = lerpf(aF + r * 1.5f, aR - r * 1.5f, i * 0.5f); puff(v.b, V(f * (hw + 0.004f), 0.72f, z), 0.014f, 0.022f, 0.05f, 0, 0.5f, i == 2 ? red : col3(0.6f, 0.27f, 0.03f), 13, 10, 5); } }
    // the lamps last, each kind in one run, so the game can light them
    auto lens = [&](float x) { puff(v.b, V(x, lp.hy, -lp.hz + 0.004f), lampR, lampR, 0.032f, 0, 1, col3(1.0f, 0.95f, 0.8f), 14, 18, 6); };
    m.headA = m.body.size(); if (m.bike) lens(0); else for (int k = -1; k <= 1; k += 2) lens(k * lp.hx); m.headB = m.body.size();
    m.tailA = m.body.size(); if (m.bike) v.disc(V(0, lp.ty, lp.tz), 0.06f, V(0, 0, 1), col3(0.22f, 0.02f, 0.01f), 14); else if (s.style != BS_SEMI) for (int k = -1; k <= 1; k += 2) v.disc(V(k * lp.tx, lp.ty, lp.tz), 0.1f, V(0, 0, 1), col3(0.22f, 0.02f, 0.01f), 14); m.tailB = m.body.size();
}
