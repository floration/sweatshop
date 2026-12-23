// growcowtown.h - Fort Worth: its landmarks, and what a Texas city needs besides. Included by growdeep.h, inside its namespace, after
// growsolid.h. Everything looks toward -z and is built in meters at its true height; footprints are drawn in a little where the blocks of
// gen_fortworth.h are smaller than the real ones. The second knob is not a size here but how many times as big.
#pragma once

enum { K_COWTOWN = 43 }; // its place among the kinds
static const char* const COWTOWNS[] = { "county courthouse", "Burnett Plaza", "pinwheel tower", "777 Main", "The Tower", "Frost Tower", "convention center", "Water Gardens", "T&P station", "Bass Hall", "Sundance Square", "Stock Yards sign", "livestock exchange", "Cowtown Coliseum", "cattle pens", "longhorn", "Kimbell museum", "the Modern", "Will Rogers center", "Dickies Arena", "Montgomery Plaza", "horseshoe stadium", "bridge arches", "deco tower", "convention hotel", "parking garage", "traffic light", "brick ranch house", "western storefronts", "flatiron building" };
enum { CW_COURT, CW_BURNETT, CW_PIN, CW_777, CW_TOWER, CW_FROST, CW_ARENA, CW_WATER, CW_TP, CW_BASS, CW_PLAZA, CW_SIGN, CW_EXCH, CW_COLI, CW_PENS, CW_HORN, CW_KIMBELL, CW_MODERN, CW_ROGERS, CW_DICKIES, CW_WARDS, CW_STADIUM, CW_ARCH, CW_DECO, CW_OMNI, CW_GARAGE, CW_SIGNAL, CW_RANCH, CW_WEST, CW_IRON };
static const Knob COWTOWN[] = {
    { "what", 0, 29, 1, 0, COWTOWNS },
    { "times as big", .1f, 4, .01f, 0, 0 },
    { "how many, how many floors", 1, 60, 1, 0, 0 },
    { "width", .5f, 2, .01f, 0, 0 },
    { "details", 0, 2, .01f, "looks", 0 },
    { "worn", 0, 1, .01f, 0, 0 },
    { "lights", 0, 1, 1, 0, NOYES },
};

// ---- tools
typedef std::vector<vec3> Ring; // the outline of a building, seen from above
static Ring boxRing(float X, float Z) { return { V(-X, 0, -Z), V(X, 0, -Z), V(X, 0, Z), V(-X, 0, Z) }; }
static Ring cutRing(float X, float Z, float c) { return { V(-X + c, 0, -Z), V(X - c, 0, -Z), V(X, 0, -Z + c), V(X, 0, Z - c), V(X - c, 0, Z), V(-X + c, 0, Z), V(-X, 0, Z - c), V(-X, 0, -Z + c) }; }
static Ring sized(Ring p, float k) {
    for (vec3& q : p) q = q * k;
    return p;
}
static float handOf(const Ring& p) {
    float a = 0;
    for (size_t i = 0; i < p.size(); i++) a += p[i].x * p[(i + 1) % p.size()].z - p[(i + 1) % p.size()].x * p[i].z;
    return a > 0 ? 1.0f : -1.0f;
}
static void lid(Yard& y, const Ring& p, float h, vec3 col) {
    vec3 c = V(0, 0, 0);
    for (vec3 q : p) c += q * (1.0f / p.size());
    for (size_t i = 0; i < p.size(); i++) y.m.tri(p[i] + UP * h, p[(i + 1) % p.size()] + UP * h, c + UP * h, col, UP);
}
static void skirt(Yard& y, const Ring& p, float h0, float h1, vec3 col) { // plain walls round an outline
    const float sg = handOf(p);
    for (size_t i = 0; i < p.size(); i++) {
        const vec3 a = p[i], b = p[(i + 1) % p.size()], d = b - a;
        y.m.quad(a + UP * h0, b + UP * h0, b + UP * h1, a + UP * h1, col, V(d.z, 0, -d.x) * sg);
    }
}
static void ledge(Yard& y, const Ring& p, float h, float out, float thick, vec3 col) { // a cornice
    const Ring q = sized(p, out);
    skirt(y, q, h, h + thick, col), lid(y, q, h + thick, col * .92f);
    const float sg = handOf(p);
    for (size_t i = 0; i < p.size() && y.fine; i++) y.m.quad(p[i] + UP * h, p[(i + 1) % p.size()] + UP * h, q[(i + 1) % p.size()] + UP * h, q[i] + UP * h, col * .7f, -UP);
    (void)sg;
}
// A tower's skin: every floor a band of wall and a band of glass. share: how much of a floor is glass, bay: how wide a pane is, fin: how far
// the uprights between them stand out.
static void shaft(Yard& y, const Ring& p, float h0, float h1, int floors, float bay, vec3 wall, vec3 glass, float share, float often, float fin, u32 sd) {
    const float sg = handOf(p);
    const int fl = y.fine ? tmax(1, floors) : tmax(1, (floors + 2) / 4);
    const float fh = (h1 - h0) / fl;
    for (size_t i = 0; i < p.size(); i++) {
        const vec3 a = p[i], b = p[(i + 1) % p.size()], d = b - a;
        const float L = len(d);
        if (L < .05f) continue;
        const vec3 n = V(d.z, 0, -d.x) * (sg / L);
        const int nb = tmax(1, (int)(L / bay / (y.fine ? 1 : 3) + .5f));
        const float sky = .86f + .16f * n.x + .10f * n.z; // some sides see more of it
        for (int j = 0; j < fl; j++) {
            const float lo = h0 + fh * j, mid = lo + fh * (1 - share), hi = lo + fh;
            if (share < .995f) y.m.quad(a + UP * lo, b + UP * lo, b + UP * mid, a + UP * mid, wall * (.95f + .08f * spot(j, (int)i, 1, sd)), n);
            for (int q = 0; q < nb; q++) {
                const vec3 u = mix(a, b, q / (float)nb), w = mix(a, b, (q + 1.0f) / nb);
                const float s = spot(q + (int)i * 97, j, 3, sd);
                const bool on = y.lit && spot(q + (int)i * 97, j, 4, sd) < often * .55f;
                y.m.glow = on;
                y.m.quad(u + UP * mid, w + UP * mid, w + UP * hi, u + UP * hi, on ? GLOWARM * (.72f + .2f * s) : mix(glass * .78f, glass * 1.18f + V(.03f, .05f, .07f), s * .7f + .3f * j / fl) * sky, n);
                y.m.glow = false;
            }
        }
        if (fin > .01f)
            for (int q = 0; q <= nb; q += y.fine ? 1 : nb) brick(y.m, mix(a, b, q / (float)nb) + n * (fin * .5f) + UP * ((h0 + h1) * .5f), d * (.10f / L), UP * ((h1 - h0) * .5f), n * (fin * .5f), wall * 1.04f);
    }
}
// A masonry house front on all four sides: windows between piers, a ledge at the top.
static void hall(Yard& y, float x0, float x1, float h0, float h1, float z0, float z1, int floors, float bay, vec3 wall, vec3 glass, vec3 trim, float often = .12f) {
    slab(y, x0, x1, h0, h1 - .1f, z0, z1, wall);
    often *= .5f;
    const float e = .7f, X = x1 - x0 - 2 * e, Z = z1 - z0 - 2 * e, H = h1 - h0 - 1.3f;
    const int nx = tmax(1, (int)(X / bay + .5f)), nz = tmax(1, (int)(Z / bay + .5f));
    if (X > 0 && Z > 0 && H > 0) {
        panes(y, V(x0 + e, h0 + .5f, z0), EX * X, UP * H, -EZ, nx, floors, glass, often), panes(y, V(x0 + e, h0 + .5f, z1), EX * X, UP * H, EZ, nx, floors, glass, often);
        panes(y, V(x0, h0 + .5f, z0 + e), EZ * Z, UP * H, -EX, nz, floors, glass, often), panes(y, V(x1, h0 + .5f, z0 + e), EZ * Z, UP * H, EX, nz, floors, glass, often);
    }
    slab(y, x0 - .4f, x1 + .4f, h1 - .55f, h1, z0 - .4f, z1 + .4f, trim);
    if (!y.fine) return;
    slab(y, x0 - .15f, x1 + .15f, h0, h0 + .45f, z0 - .15f, z1 + .15f, trim * .92f);
    for (int i = 0; i <= nx; i += tmax(1, nx / 14)) for (int g = 0; g < 2; g++) slab(y, x0 + e + X * i / nx - .16f, x0 + e + X * i / nx + .16f, h0, h1 - .5f, g ? z1 : z0 - .14f, g ? z1 + .14f : z0, wall * 1.05f);
    for (int i = 0; i <= nz; i += tmax(1, nz / 14)) for (int g = 0; g < 2; g++) slab(y, g ? x1 : x0 - .14f, g ? x1 + .14f : x0, h0, h1 - .5f, z0 + e + Z * i / nz - .16f, z0 + e + Z * i / nz + .16f, wall * 1.05f);
}
static void hip(Yard& y, float x0, float x1, float z0, float z1, float h, float rise, vec3 col) {
    const float cx = (x0 + x1) * .5f, cz = (z0 + z1) * .5f, hx = (x1 - x0) * .5f, hz = (z1 - z0) * .5f, k = tmin(hx, hz) * .85f, ax = tmax(0.0f, hx - k), az = tmax(0.0f, hz - k);
    const vec3 a = V(x0, h, z0), b = V(x1, h, z0), c = V(x1, h, z1), d = V(x0, h, z1), e = V(cx - ax, h + rise, cz - az), f = V(cx + ax, h + rise, cz - az), g = V(cx + ax, h + rise, cz + az), i = V(cx - ax, h + rise, cz + az);
    y.m.quad(a, b, f, e, col, UP - EZ), y.m.quad(c, d, i, g, col * .94f, UP + EZ), y.m.quad(b, c, g, f, col * .97f, UP + EX), y.m.quad(d, a, e, i, col * .97f, UP - EX);
    y.m.quad(e, f, g, i, col * .9f, UP);
}
static void gavel(Yard& y, float x0, float x1, float z0, float z1, float h, float rise, int n, vec3 roof, vec3 end) { // a barrel vault along z, and what closes its ends
    const float c = (x0 + x1) * .5f, r = (x1 - x0) * .5f;
    vec3 p = V(x0, h, 0);
    for (int i = 1; i <= n; i++) {
        const float a = PI * i / n;
        const vec3 q = V(c - cosf(a) * r, h + sinf(a) * rise, 0), o = V(-cosf(a - PI * .5f / n), sinf(a - PI * .5f / n), 0);
        y.m.quad(p + EZ * z0, q + EZ * z0, q + EZ * z1, p + EZ * z1, roof * (.94f + .08f * (i & 1)), o);
        y.m.quad(V(p.x, h, z0), V(q.x, h, z0), q + EZ * z0, p + EZ * z0, end, -EZ), y.m.quad(V(p.x, h, z1), V(q.x, h, z1), q + EZ * z1, p + EZ * z1, end, EZ);
        p = q;
    }
}
static void mission(Yard& y, float x0, float x1, float z, float h, float rise, vec3 col, vec3 trim) { // a Spanish gable: steps and curves up to a round top
    const int n = y.n(20, 8);
    for (int i = 0; i < n; i++) {
        const float t = fabsf((i + .5f) / n * 2 - 1), k = t < .32f ? .70f + .30f * sqrtf(tmax(0.0f, 1 - t * t / .1024f)) : t < .62f ? .62f - .22f * smooth(.32f, .62f, t) : t < .7f ? .40f : .12f + .2f * (1 - smooth(.7f, 1, t));
        const float a = lerpf(x0, x1, i / (float)n), b = lerpf(x0, x1, (i + 1.0f) / n);
        slab(y, a, b, h - .2f, h + rise * k, z - .3f, z + .3f, col), slab(y, a, b, h + rise * k, h + rise * k + .22f, z - .42f, z + .42f, trim);
    }
}
static void column(Yard& y, vec3 o, float r, float H, vec3 col) {
    if (!y.fine) return turned(y.m, o, UP, { { 0, r * 1.1f, col }, { H, r * 1.1f, col } }, 4);
    turned(y.m, o, UP, { { 0, r * 1.35f, col * .95f }, { H * .04f, r * 1.35f, col }, { H * .05f, r, col }, { H * .92f, r * .86f, col }, { H * .95f, r * 1.25f, col }, { H, r * 1.3f, col } }, y.n(10, 5));
}
static void clockAt(Yard& y, vec3 c, vec3 o, float r) { // it is ten past ten
    const vec3 s = norm(cross(UP, o));
    turned(y.m, c, o, { { 0, r * 1.14f, V(.30f, .27f, .25f) }, { .12f, r * 1.14f, V(.34f, .30f, .28f) }, { .12f, r, V(.34f, .30f, .28f) } }, y.n(20, 8));
    y.m.glow = y.lit;
    turned(y.m, c + o * .14f, o, { { 0, r, V(.98f, .95f, .84f) }, { .01f, 0, V(.98f, .95f, .84f) } }, y.n(20, 8));
    y.m.glow = false;
    const vec3 a = UP * (r * .5f) - s * (r * .32f), b = UP * (r * .42f) + s * (r * .66f);
    bar(y.m, c + o * .2f, c + o * .2f + a, r * .05f, 3, INKY), bar(y.m, c + o * .2f, c + o * .2f + b, r * .04f, 3, INKY);
    for (int i = 0; i < y.n(12, 0); i++) bar(y.m, c + o * .17f + (s * sinf(i * PI / 6) + UP * cosf(i * PI / 6)) * (r * .8f), c + o * .17f + (s * sinf(i * PI / 6) + UP * cosf(i * PI / 6)) * (r * .93f), r * .03f, 3, INKY);
}
static void flagAt(Yard& y, vec3 p, float H, bool texas) {
    bar(y.m, p, p + UP * H, .06f + H * .004f, y.n(6, 3), WHITISH);
    const float w = H * .26f, h = w * .64f, top = p.y + H * .98f;
    const int n = y.n(6, 1);
    auto at = [&](float u, float v) { return V(p.x + w * u, top - h * v, p.z + (y.fine ? w * .07f * sinf(u * 7) : 0)); };
    auto put = [&](float u0, float u1, float v0, float v1, vec3 c) {
        for (int g = -1; g <= 1; g += 2) y.m.quad(at(u0, v0) + EZ * (.01f * g), at(u1, v0) + EZ * (.01f * g), at(u1, v1) + EZ * (.01f * g), at(u0, v1) + EZ * (.01f * g), c, EZ * (float)g);
    };
    const vec3 red = V(.72f, .10f, .16f), blue = V(.08f, .16f, .40f), white = V(.95f, .95f, .93f);
    for (int i = 0; i < n; i++) {
        const float a = i / (float)n, b = (i + 1.0f) / n;
        if (texas) {
            if (b < .36f) put(a, b, 0, 1, blue);
            else put(a, b, 0, .5f, white), put(a, b, .5f, 1, red);
        } else
            for (int k = 0; k < y.n(7, 3); k++) put(a, b, k / (float)y.n(7, 3), (k + 1.0f) / y.n(7, 3), b < .45f && k < y.n(4, 2) ? blue : k & 1 ? white : red);
    }
    if (texas && y.fine) for (int g = -1; g <= 1; g += 2) for (int i = 0; i < 5; i++) { // the lone star
        const vec3 c = at(.17f, .5f) + EZ * (.03f * g);
        auto d = [&](float t, float r) { return c + V(sinf(t), cosf(t), 0) * (r * h); };
        y.m.tri(c, d(i * PI * .4f, .24f), d(i * PI * .4f + PI * .2f, .095f), white, EZ * (float)g), y.m.tri(c, d(i * PI * .4f, .24f), d(i * PI * .4f - PI * .2f, .095f), white, EZ * (float)g);
    }
}
static const char* strokesOf(char c) { // on a grid of 4 by 6, a pen that is lifted at every space
    switch (c) {
    case 'A': return "00042644400 0242"; case 'C': return "4000 0006 0646"; case 'D': return "000636444230 3000"; case 'E': return "40000646 0333"; case 'F': return "000646 0333";
    case 'G': return "460600404323"; case 'H': return "0006 4046 0343"; case 'I': return "2026"; case 'K': return "0006 4603 0340"; case 'L': return "060040"; case 'M': return "0006234640"; case 'N': return "00064046";
    case 'O': return "0006464000"; case 'P': return "0006464303"; case 'R': return "0006464303 2340"; case 'S': return "004043030646"; case 'T': return "0646 2026"; case 'U': return "06004046"; case 'W': return "0610233046"; case 'X': return "0046 0640"; case 'Y': return "062346 2320";
    }
    return "";
}
static float letters(Yard& y, const char* w, vec3 o, vec3 X, float h, float r, vec3 col, bool shine = false) { // from the lower left corner of the first one on
    const float s = h / 6, step = h * .86f;
    y.m.glow = shine && y.lit;
    int k = 0;
    for (; w[k]; k++) {
        const char* p = strokesOf(w[k]);
        vec3 was = V(0, 0, 0);
        bool down = false;
        for (; *p; p++) {
            if (*p == ' ') {
                down = false;
                continue;
            }
            if (!p[1] || p[1] == ' ') continue;
            const vec3 q = o + X * (k * step + (p[0] - '0') * s) + UP * ((p[1] - '0') * s);
            if (down) bar(y.m, was, q, r, 3, col);
            was = q, down = true, p++;
        }
    }
    y.m.glow = false;
    return k * step;
}
static float wordWide(const char* w, float h) { return (float)strlen(w) * h * .86f - h * .19f; }
static void cowAt(Yard& y, vec3 o, float yaw, float s, vec3 col, vec3 spots, u32 sd) { // a longhorn. s: its height at the shoulder
    const vec3 f = V(sinf(yaw), 0, -cosf(yaw)), t = V(-f.z, 0, f.x);
    auto P = [&](float a, float b, float c) { return o + (f * a + t * b + UP * c) * s; };
    const int n = y.n(10, 4);
    const size_t from = y.m.v.size();
    if (y.fine) hose(y.m, { P(-.72f, 0, .80f), P(-.66f, 0, .76f), P(-.45f, 0, .73f), P(-.05f, 0, .69f), P(.30f, 0, .72f), P(.52f, 0, .78f), P(.64f, 0, .80f) }, { .10f * s, .19f * s, .235f * s, .25f * s, .25f * s, .20f * s, .12f * s }, n, col);
    else hose(y.m, { P(-.70f, 0, .78f), P(-.3f, 0, .72f), P(.55f, 0, .76f) }, { .15f * s, .25f * s, .18f * s }, n, col);
    hose(y.m, { P(.52f, 0, .82f), P(.72f, 0, .92f), P(.84f, 0, .97f) }, { .16f * s, .115f * s, .10f * s }, y.n(9, 4), col);
    hose(y.m, { P(.80f, 0, 1.02f), P(.95f, 0, .92f), P(1.10f, 0, .78f) }, { .105f * s, .09f * s, .058f * s }, y.n(9, 4), col);
    for (int g = -1; g <= 1; g += 2)
        for (int e = -1; e <= 1; e += 2) {
            const float a = e > 0 ? .42f : -.54f, w = .12f * g, go = .05f * (spot(g + 2, e + 2, 1, sd) - .5f);
            if (y.fine) hose(y.m, { P(a, w, .66f), P(a - .03f * e + go, w, .36f), P(a + go * 2, w, .33f), P(a + go * 2, w, .05f), P(a + .02f + go * 2, w, 0) }, { .11f * s, .055f * s, .05f * s, .036f * s, .05f * s }, 7, col * .92f);
            else hose(y.m, { P(a, w, .6f), P(a + go * 2, w, 0) }, { .08f * s, .04f * s }, 3, col * .92f);
        }
    for (size_t i = from; i < y.m.v.size(); i++) { // patches
        Vtx& v = y.m.v[i];
        const vec3 p = (V(v.p[0], v.p[1], v.p[2]) - o) * (1 / s);
        if (noise(p * 3.1f + V(30, 30, 30), sd) < .47f) continue;
        v.c[0] = (u8)(clampf(spots.x, 0, 1) * 255), v.c[1] = (u8)(clampf(spots.y, 0, 1) * 255), v.c[2] = (u8)(clampf(spots.z, 0, 1) * 255);
    }
    for (int g = -1; g <= 1; g += 2) {
        const vec3 bone = V(.88f, .82f, .70f), tip = V(.36f, .29f, .24f);
        if (y.fine) {
            const std::vector<vec3> c = curve({ P(.82f, .06f * g, 1.09f), P(.82f, .30f * g, 1.12f), P(.84f, .62f * g, 1.10f), P(.90f, .88f * g, 1.22f), P(.88f, 1.02f * g, 1.42f) }, 4);
            std::vector<float> r;
            for (size_t i = 0; i < c.size(); i++) r.push_back(lerpf(.042f, .008f, i / (c.size() - 1.0f)) * s);
            hose(y.m, c, r, 7, bone);
            hose(y.m, { c[c.size() - 4], c[c.size() - 2], c.back() }, { .0175f * s, .013f * s, .009f * s }, 6, tip);
            y.m.tri(P(.80f, .09f * g, 1.03f), P(.76f, .30f * g, 1.0f), P(.80f, .20f * g, .92f), col * .8f, -f), y.m.tri(P(.80f, .09f * g, 1.03f), P(.76f, .30f * g, 1.0f), P(.80f, .20f * g, .92f), col * .8f, f);
            orb(y.m, P(.92f, .082f * g, .99f), .016f * s, 6, 4, [&](vec3) { return INKY; });
        } else hose(y.m, { P(.82f, .06f * g, 1.09f), P(.84f, .62f * g, 1.10f), P(.88f, 1.02f * g, 1.42f) }, { .04f * s, .03f * s, .01f * s }, 3, bone);
    }
    if (y.fine) {
        hose(y.m, { P(-.70f, 0, .84f), P(-.80f, 0, .66f), P(-.78f, 0, .36f), P(-.78f, 0, .24f) }, { .025f * s, .014f * s, .014f * s, .035f * s }, 5, col * .8f);
        pillow(y.m, P(1.11f, 0, .77f), f * (.035f * s), UP * (.045f * s), t * (.055f * s), .7f, 8, 5, V(.30f, .22f, .20f));
    }
}
static void pondAt(Yard& y, float x0, float x1, float z0, float z1, float h, vec3 col) { // still water, a tone for every few meters
    const int nx = y.n(tmax(1, (int)((x1 - x0) / 3)), 1), nz = y.n(tmax(1, (int)((z1 - z0) / 3)), 1);
    for (int i = 0; i < nx * nz; i++) {
        const float a = lerpf(x0, x1, (i % nx) / (float)nx), b = lerpf(x0, x1, (i % nx + 1.0f) / nx), c = lerpf(z0, z1, (i / nx) / (float)nz), d = lerpf(z0, z1, (i / nx + 1.0f) / nz);
        y.m.quad(V(a, h, c), V(b, h, c), V(b, h, d), V(a, h, d), col * (.92f + .16f * spot(i % nx, i / nx, 1, 77)), UP);
    }
}

// ---- the landmarks
static void cowtown(const Made& q, Mold& out, bool fine) {
    const float* v = q.v;
    const int what = (int)v[SF_WHAT], many = (int)v[SF_MANY];
    const float W = v[SF_WIDE];
    const u32 sd = q.seed;
    Mold m;
    m.keep = out.keep;
    Rng r(sd, 143);
    Yard y = { m, r, fine, v[SF_LIT] > .5f, v[SF_BUSY], q.c[0], q.c[1], q.c[2] };
    const vec3 A = y.A, B = y.B, C = y.C, GLASS = V(.17f, .23f, .28f), LEAF = V(.30f, .46f, .20f), TILE_ = V(.66f, .32f, .22f), WATER_ = V(.24f, .46f, .54f);
    auto S = [&](int i, int j) { return spot(i, j, 5, sd); };
    if (what == CW_COURT) { // Tarrant County's, 1895, in pink granite
        const float X = 40 * W;
        slab(y, -X - 3, X + 3, 0, 1.4f, -19, 19, A * .82f);
        hall(y, -X, X, 1.4f, 17, -11, 11, 4, 3.0f, A, GLASS, A * 1.08f), hip(y, -X + 1, X - 1, -10, 10, 17, 4.2f, B);
        for (int g = -1; g <= 1; g += 2) {
            const float x0 = g > 0 ? X - 13 : -X - 1, x1 = g > 0 ? X + 1 : -X + 13, c = (x0 + x1) * .5f;
            hall(y, x0, x1, 1.4f, 18.4f, -14.5f, 14.5f, 4, 3.0f, A * 1.02f, GLASS, A * 1.1f), hip(y, x0, x1, -14.5f, 14.5f, 18.4f, 6.5f, B);
            for (int e = -1; e <= 1; e += 2) {
                gableRoof(y, c - 3.6f, c + 3.6f, e > 0 ? 9.0f : -15.2f, e > 0 ? 15.2f : -9.0f, 18.4f, 4.2f, .3f, B, A * 1.05f, false);
                for (int k = 0; k < 4; k++) column(y, V(c - 4.2f + 2.8f * k, 6.2f, e * 15.3f), .42f, 9.6f, A * 1.12f);
                slab(y, c - 5.4f, c + 5.4f, 1.4f, 6.2f, e * 15.4f - .9f, e * 15.4f + .9f, A * .95f), slab(y, c - 5.4f, c + 5.4f, 15.8f, 17.2f, e * 15.4f - .9f, e * 15.4f + .9f, A * 1.08f);
            }
        }
        hall(y, -11, 11, 1.4f, 21, -16, 16, 5, 3.0f, A * 1.02f, GLASS, A * 1.1f);
        for (int e = -1; e <= 1; e += 2) { // the way in, up the steps and between the columns
            for (int k = 0; k < 6; k++) column(y, V(-7.5f + 3.0f * k, 6.4f, e * 17.4f), .55f, 11.2f, A * 1.14f);
            slab(y, -9, 9, 1.4f, 6.4f, e * 17.2f - 1.4f, e * 17.2f + 1.4f, A * .94f), slab(y, -9, 9, 17.6f, 19.4f, e * 17.2f - 1.4f, e * 17.2f + 1.4f, A * 1.08f);
            m.tri(V(-9.4f, 19.4f, e * 18.7f), V(9.4f, 19.4f, e * 18.7f), V(0, 23.4f, e * 18.7f), A * 1.1f, EZ * (float)e);
            for (int g = -1; g <= 1; g += 2) m.quad(V(g * 9.6f, 19.3f, e * 19), V(0, 23.6f, e * 19), V(0, 23.6f, e * 8), V(g * 9.6f, 19.3f, e * 8), B, UP + EX * (float)g);
            for (int k = 0; k < y.n(8, 3); k++) slab(y, -5.5f, 5.5f, 0, 1.4f * (1 - k / (float)y.n(8, 3)), e * (19 + k * 3.6f / y.n(8, 3)) - .3f, e * (19 + (k + 1) * 3.6f / y.n(8, 3)) + .3f, A * .9f);
            for (float x : { -5.0f, 0.0f, 5.0f }) doorAt(y, V(x, 1.4f, e * 18.6f), EZ * (float)e, 1.9f, 3.6f, V(.26f, .17f, .12f), A * 1.1f);
        }
        hip(y, -11, 11, -16, 16, 21, 3, B);
        // the clock tower
        hall(y, -6.6f, 6.6f, 21, 33, -6.6f, 6.6f, 3, 3.0f, A * 1.02f, GLASS, A * 1.12f);
        for (int k = 0; k < 4; k++) {
            const float sx = k & 1 ? 1.0f : -1.0f, sz = k & 2 ? 1.0f : -1.0f;
            slab(y, sx * 6 - 1.2f, sx * 6 + 1.2f, 33, 36.4f, sz * 6 - 1.2f, sz * 6 + 1.2f, A * 1.05f), turned(m, V(sx * 6, 36.4f, sz * 6), UP, { { 0, 1.5f, B }, { 1.4f, 1.1f, B }, { 2.6f, 0, B } }, y.n(10, 4));
        }
        slab(y, -5, 5, 33, 41, -5, 5, A * 1.03f), slab(y, -5.6f, 5.6f, 40.6f, 41.6f, -5.6f, 5.6f, A * 1.14f);
        for (int g = -1; g <= 1; g += 2) clockAt(y, V(0, 37, g * 5.0f), EZ * (float)g, 2.3f), clockAt(y, V(g * 5.0f, 37, 0), EX * (float)g, 2.3f);
        turned(m, V(0, 41.6f, 0), UP, { { 0, 3.4f, GLASS }, { 5.2f, 3.4f, GLASS } }, y.n(16, 8));
        for (int k = 0; k < y.n(12, 6); k++) column(y, V(0, 41.6f, 0) + round_(2 * PI * k / y.n(12, 6)) * 4.3f, .34f, 5.2f, A * 1.15f);
        std::vector<Turn> dome = { { 0, 5.0f, A * 1.12f }, { .8f, 5.0f, A * 1.12f }, { .8f, 4.5f, C } };
        for (int k = 1; k <= y.n(8, 4); k++) dome.push_back({ .8f + 4.6f * sinf(PI * .5f * k / y.n(8, 4)), tmax(.9f, 4.5f * cosf(PI * .5f * k / y.n(8, 4))), C });
        turned(m, V(0, 46.8f, 0), UP, dome, y.n(24, 9));
        turned(m, V(0, 52.2f, 0), UP, { { 0, 1.0f, A }, { 1.9f, .9f, A }, { 1.9f, 1.15f, C }, { 3.1f, 0, C } }, y.n(12, 5)), flagAt(y, V(0, 55, 0), 7, false);
    } else if (what == CW_BURNETT) { // 40 floors, 173 m, the tallest
        const float X = 21 * W;
        slab(y, -X - 3, X + 3, 0, .5f, -21, 21, CONCRETE);
        for (int i = 0; i < 12; i++) slab(y, -X + 1 + (2 * X - 2) * (i % 6) / 5 - .8f, -X + 1 + (2 * X - 2) * (i % 6) / 5 + .8f, 0, 9, (i < 6 ? -17 : 17) - .8f, (i < 6 ? -17 : 17) + .8f, A);
        shaft(y, boxRing(X - 3, 14.5f), .5f, 9, 1, 3, A, GLASS * 1.1f, .92f, .5f, .15f, sd);
        shaft(y, cutRing(X, 18, 3.4f), 9, 152, 35, 2.6f, A, B, .56f, .07f, .45f, sd), lid(y, cutRing(X, 18, 3.4f), 152, A * .8f);
        shaft(y, cutRing(X - 3.4f, 15, 3), 152, 165, 3, 2.6f, A, B, .5f, .07f, .45f, sd + 1), lid(y, cutRing(X - 3.4f, 15, 3), 165, A * .75f);
        shaft(y, boxRing(X - 9, 10), 165, 173, 1, 2.6f, A * .95f, B * .7f, .35f, 0, .3f, sd + 2), lid(y, boxRing(X - 9, 10), 173, A * .7f);
        slab(y, -5, 5, .5f, 12, -19.6f, -19.2f, STEEL * 1.2f); // the man with the briefcase is cut out of a sheet of aluminum
        const vec3 k = V(.10f, .12f, .14f);
        for (int g = -1; g <= 1; g += 2) {
            const float z = g < 0 ? -19.62f : -19.18f;
            m.quad(V(-1.5f, 1.2f, z), V(-.25f, 1.2f, z), V(-.1f, 5.4f, z), V(-1.6f, 5.4f, z), k, EZ * (float)g), m.quad(V(.25f, 1.2f, z), V(1.5f, 1.2f, z), V(1.6f, 5.4f, z), V(.1f, 5.4f, z), k, EZ * (float)g);
            m.quad(V(-1.7f, 5.4f, z), V(1.7f, 5.4f, z), V(2.1f, 9.4f, z), V(-2.1f, 9.4f, z), k, EZ * (float)g), m.quad(V(-.6f, 9.4f, z), V(.6f, 9.4f, z), V(.6f, 11.2f, z), V(-.6f, 11.2f, z), k, EZ * (float)g);
            m.quad(V(1.8f, 3.4f, z), V(3.6f, 3.4f, z), V(3.6f, 4.9f, z), V(1.8f, 4.9f, z), k, EZ * (float)g), m.quad(V(1.8f, 4.9f, z), V(2.6f, 4.9f, z), V(2.2f, 9.2f, z), V(1.7f, 9.2f, z), k, EZ * (float)g);
        }
    } else if (what == CW_PIN) { // the two by Paul Rudolph: the plan of a pinwheel, mirror glass
        Ring p;
        const float K = W, H = tmax(3, many) * 4.33f;
        for (int k = 0; k < 4; k++)
            for (vec3 a : { V(-13, 0, -21), V(9, 0, -21), V(9, 0, -16.5f) }) {
                for (int j = 0; j < k; j++) a = V(-a.z, 0, a.x);
                p.push_back(a * K);
            }
        slab(y, -22 * K, 22 * K, 0, .4f, -22 * K, 22 * K, CONCRETE * 1.05f);
        for (size_t i = 0; i < p.size(); i++) bar(m, p[i] * .97f, p[i] * .97f + UP * 13, .7f, y.n(10, 4), C);
        shaft(y, sized(p, .72f), .4f, 13, 2, 3, C, A * .8f, .9f, .4f, .1f, sd);
        const float h1 = 13 + (H - 13) * .80f, h2 = 13 + (H - 13) * .91f;
        shaft(y, p, 13, h1, (int)(many * .74f), 2.4f, B, A, .80f, .05f, .10f, sd), lid(y, p, 13, B), lid(y, p, h1, B * .7f);
        shaft(y, sized(p, .82f), h1, h2, tmax(1, many / 9), 2.4f, B, A, .80f, .05f, .10f, sd + 1), lid(y, sized(p, .82f), h2, B * .7f);
        shaft(y, sized(p, .60f), h2, H, tmax(1, many / 10), 2.4f, B, A, .80f, .05f, .10f, sd + 2), lid(y, sized(p, .60f), H, B * .6f);
    } else if (what == CW_777) { // 40 floors, 160 m, dark glass in brown granite with its corners taken out
        auto notched = [&](float X, float Z, float c) { return Ring{ V(-X + c, 0, -Z), V(X - c, 0, -Z), V(X - c, 0, -Z + c), V(X, 0, -Z + c), V(X, 0, Z - c), V(X - c, 0, Z - c), V(X - c, 0, Z), V(-X + c, 0, Z), V(-X + c, 0, Z - c), V(-X, 0, Z - c), V(-X, 0, -Z + c), V(-X + c, 0, -Z + c) }; };
        const float X = 20.5f * W;
        slab(y, -X - 1.5f, X + 1.5f, 0, .4f, -22, 22, CONCRETE);
        shaft(y, notched(X, 20, 4), .4f, 10, 2, 3.4f, A * 1.05f, GLASS, .7f, .4f, .5f, sd);
        shaft(y, notched(X, 20, 4), 10, 134, 31, 2.7f, A, B, .58f, .06f, .28f, sd), lid(y, notched(X, 20, 4), 134, A * .7f);
        shaft(y, notched(X - 3.5f, 16.5f, 4), 134, 150, 4, 2.7f, A, B, .58f, .06f, .28f, sd + 1), lid(y, notched(X - 3.5f, 16.5f, 4), 150, A * .7f);
        shaft(y, notched(X - 7.5f, 12.5f, 3), 150, 160, 2, 2.7f, A, B, .40f, 0, .28f, sd + 2), lid(y, notched(X - 7.5f, 12.5f, 3), 160, A * .7f);
    } else if (what == CW_TOWER) { // rebuilt after the tornado of 2000, with a crown of glass
        const Ring p = cutRing(18 * W, 18, 7.5f);
        hall(y, -22 * W, 22 * W, 0, 12, -22, 22, 3, 3.6f, A, GLASS, A * 1.08f, .3f);
        shaft(y, p, 12, 122, 30, 2.5f, A, B, .70f, .09f, .12f, sd), lid(y, p, 122, A * .8f);
        const Ring t = cutRing(14.5f * W, 14.5f, 6);
        shaft(y, t, 122, 131, 2, 2.5f, A, B, .80f, .09f, .12f, sd + 1), lid(y, t, 131, A * .8f);
        for (int g = -1; g <= 1; g += 2) { // two slopes that lean past each other
            const float x0 = g * .6f, x1 = g * 13.5f * W, h = g > 0 ? 149.0f : 144.0f, z = 9.5f;
            const vec3 a = V(x0, 131, -z), b = V(x1, 131, -z), c = V(x0, h, -z), d = V(x1, 134, -z), e = EZ * (2 * z);
            m.quad(a, b, d, c, B * 1.05f, -EZ), m.quad(a + e, b + e, d + e, c + e, B * .9f, EZ), m.quad(c, d, d + e, c + e, B * 1.25f + V(.04f, .05f, .06f), UP + EX * (float)g), m.quad(b, d, d + e, b + e, B, EX * (float)g), m.quad(a, c, c + e, a + e, B * .85f, EX * (float)-g);
            if (fine) for (int k = 0; k <= 6; k++) bar(m, mix(c, d, k / 6.0f), mix(c, d, k / 6.0f) + e, .16f, 3, A), bar(m, V(lerpf(x0, x1, k / 6.0f), 131, -z - .05f), V(lerpf(x0, x1, k / 6.0f), lerpf(h, 134, k / 6.0f), -z - .05f), .13f, 3, A);
        }
    } else if (what == CW_FROST) { // 25 floors with a lantern on top
        const float X = 17.5f * W;
        hall(y, -X - 4, X + 4, 0, 11, -19, 19, 2, 4, C, GLASS, C * 1.06f, .5f);
        shaft(y, cutRing(X, 15, 1.6f), 11, 96, 21, 2.2f, A, B, .84f, .07f, .16f, sd), lid(y, cutRing(X, 15, 1.6f), 96, A * .8f);
        m.glow = y.lit;
        skirt(y, cutRing(X - 2, 13, 1.5f), 96, 110, y.lit ? V(.93f, .96f, .95f) : V(.66f, .76f, .80f)), lid(y, cutRing(X - 2, 13, 1.5f), 110, V(.84f, .90f, .92f));
        m.glow = false;
        const int n = y.n(16, 5);
        for (int g = -1; g <= 1; g += 2) for (int i = 0; i <= n; i++) slab(y, -X + 2 * X * i / n - .14f, -X + 2 * X * i / n + .14f, 96, 112.2f, g * 15 - .16f, g * 15 + .16f, A * 1.1f), slab(y, g * X - .16f, g * X + .16f, 96, 112.2f, -15 + 30.0f * i / n - .14f, -15 + 30.0f * i / n + .14f, A * 1.1f);
        for (float h : { 101.0f, 106.0f, 112.0f }) for (int g = -1; g <= 1; g += 2) slab(y, -X, X, h - .25f, h + .25f, g * 15 - .25f, g * 15 + .25f, A * 1.1f), slab(y, g * X - .25f, g * X + .25f, h - .25f, h + .25f, -15, 15, A * 1.1f);
    } else if (what == CW_ARENA) { // the flying saucer of 1968 and the long halls behind it
        const float R = 44;
        slab(y, -54 * W, 54 * W, 0, 15, 34, 128, A), slab(y, -54.6f * W, 54.6f * W, 13.2f, 15.6f, 33.4f, 128.6f, A * 1.08f);
        panes(y, V(-54 * W, 1, 36), EZ * 90, UP * 7, -EX, 30, 1, GLASS, .4f), panes(y, V(54 * W, 1, 36), EZ * 90, UP * 7, EX, 30, 1, GLASS, .4f), panes(y, V(-52 * W, 1, 128), EX * (104 * W), UP * 7, EZ, 34, 1, GLASS, .4f);
        for (int i = 0; i < y.n(9, 3); i++) gavel(y, -52 * W, 52 * W, 38 + 88.0f * i / y.n(9, 3), 36 + 88.0f * (i + 1) / y.n(9, 3), 15.6f, 3.2f, y.n(10, 4), B * .9f, A * .9f);
        turned(m, V(0, 0, 0), UP, { { 0, R * .80f, GLASS }, { 7, R * .80f, GLASS } }, y.n(48, 16));
        turned(m, V(0, 0, 0), UP, { { 6.6f, R * .78f, A * .7f }, { 7.6f, R * .92f, A * .9f }, { 11, R, A }, { 17.5f, R * 1.01f, A * 1.05f }, { 19.6f, R * .95f, A }, { 19.8f, R * .90f, B }, { 23.4f, R * .62f, B * 1.04f }, { 26.2f, R * .28f, B * 1.08f }, { 26.8f, 0, B * 1.08f } }, y.n(60, 18));
        for (int i = 0; i < y.n(60, 16); i++) { // ribs that hold up the rim
            const vec3 d = round_(2 * PI * i / y.n(60, 16)), t = V(-d.z, 0, d.x) * .28f;
            m.quad(d * (R * .82f) + t, d * (R * 1.03f) + t + UP * 10.5f, d * (R * 1.035f) + t + UP * 18, d * (R * .82f) + t + UP * 8, A * 1.1f, t), m.quad(d * (R * .82f) - t, d * (R * 1.03f) - t + UP * 10.5f, d * (R * 1.035f) - t + UP * 18, d * (R * .82f) - t + UP * 8, A * .9f, -t);
            m.quad(d * (R * 1.03f) + t + UP * 10.5f, d * (R * 1.03f) - t + UP * 10.5f, d * (R * 1.035f) - t + UP * 18, d * (R * 1.035f) + t + UP * 18, A * 1.14f, d), m.quad(d * (R * .82f) + t, d * (R * .82f) - t, d * (R * 1.03f) - t + UP * 10.5f, d * (R * 1.03f) + t + UP * 10.5f, A, d - UP);
        }
        slab(y, -13, 13, 5.2f, 6, -R - 5, -R * .7f, A * 1.1f);
        for (float x : { -11.0f, -4.0f, 4.0f, 11.0f }) bar(m, V(x, 0, -R - 4), V(x, 5.2f, -R - 4), .35f, y.n(8, 4), A);
    } else if (what == CW_WATER) { // Philip Johnson's: one pool one can climb down into, water running over every step. Its brim is at 9 m
        const int nx = y.n(40, 18), nz = y.n(18, 8);
        const float X = 56 * W, Z = 25, cx = 14 * W, sx = 2 * X / nx, sz = 2 * Z / nz;
        for (int j = 0; j < nz; j++)
            for (int i = 0; i < nx; i++) {
                const float x = -X + sx * (i + .5f), z = -Z + sz * (j + .5f), jag = (spot(i / 2, j / 2, 2, 99) - .5f) * 5, e = tmin(X - fabsf(x), Z - fabsf(z));
                const float d = sqrtf((x - cx) * (x - cx) * .62f + z * z * 1.25f) + jag * .7f, mound = tmax(0.0f, 1 - sqrtf((x + 37 * W) * (x + 37 * W) + (z - 4) * (z - 4)) / 15);
                const bool quiet = fabsf(x + 14 * W) < 6.5f && fabsf(z + 3) < 13;
                float h = 9 - tmax(0.0f, 1 - d / 25) * 9.6f;
                h = quiet ? 3.0f : e < 3 ? 9.0f : tmin(9.0f, h) + floorf(mound * 7 + jag * .3f) * .62f * (mound > 0);
                h = tmax(.5f, floorf(h / .75f + .5f) * .75f);
                const bool wet = !quiet && ((d > 6 && d < 21 && (spot(i, j, 5, 41) < .55f || fabsf(z) < 6)) || d <= 6);
                const vec3 stone = A * (.93f + .12f * spot(i, j, 3, 41));
                slab(y, x - sx * .5f, x + sx * .5f, -.4f, h, z - sz * .5f, z + sz * .5f, stone);
                if (quiet || wet) slab(y, x - sx * .5f - (wet ? .05f : 0), x + sx * .5f + (wet ? .05f : 0), tmax(-.3f, h - (wet ? .72f : 0)), h + .07f, z - sz * .5f - (wet ? .05f : 0), z + sz * .5f + (wet ? .05f : 0), quiet ? WATER_ * .8f : mix(WATER_, V(.86f, .93f, .95f), d <= 6 ? .25f : .45f + .4f * spot(i, j, 8, 41)));
            }
    } else if (what == CW_TP) { // the Texas and Pacific station, 1931, 13 floors in zigzag deco
        const float X = 50 * W;
        slab(y, -X - 2, X + 2, 0, .5f, -13, 13, CONCRETE);
        hall(y, -X, X, .5f, 17, -9.5f, 9.5f, 3, 4.2f, A, GLASS, A * 1.1f, .2f);
        hall(y, -17, 17, .5f, 44, -11, 11, 11, 3.4f, A, GLASS, A * 1.1f), hall(y, -13.5f, 13.5f, 44, 52, -8.5f, 8.5f, 2, 3.4f, A * 1.02f, GLASS, A * 1.1f), hall(y, -8, 8, 52, 56.5f, -5.5f, 5.5f, 1, 4, A * 1.03f, GLASS, B);
        for (int g = -1; g <= 1; g += 2)
            for (int i = 0; i <= 9; i++) {
                const float x = -17 + 34.0f * i / 9, h = i == 0 || i == 9 ? 48.0f : 45.6f; // piers that go up past the edge
                slab(y, x - .55f, x + .55f, .5f, h, g * 11.35f - .4f, g * 11.35f + .4f, A * 1.07f), slab(y, x - .75f, x + .75f, h, h + 1.2f, g * 11.35f - .5f, g * 11.35f + .5f, B);
                if (fine && i < 9) for (int k = 0; k < 10; k++) slab(y, x + .8f, x + 3.0f, 4.3f + 3.93f * k, 4.9f + 3.93f * k, g * 11.12f - .06f, g * 11.12f + .06f, B * (.8f + .3f * (k & 1)));
            }
        for (int g = -1; g <= 1; g += 2) for (int e = -1; e <= 1; e += 2) hall(y, g > 0 ? X - 9 : -X - .5f, g > 0 ? X + .5f : -X + 9, .5f, 20.5f, e > 0 ? 0 : -10.5f, e > 0 ? 10.5f : 0, 3, 3.6f, A * 1.02f, GLASS, B);
        slab(y, -13, 13, 5.2f, 5.9f, -15.5f, -11, C), slab(y, -12.8f, 12.8f, 0, 5, -11.3f, -11, GLASS);
        for (float x : { -12.4f, 12.4f }) bar(m, V(x, .5f, -15), V(x, 5.3f, -15), .18f, y.n(8, 4), C);
        letters(y, "TEXAS", V(7.4f + wordWide("TEXAS", 1.7f) * .5f, 47, -8.75f), -EX, 1.7f, .16f, B, true), letters(y, "PACIFIC", V(-6.0f + wordWide("PACIFIC", 1.7f) * .5f, 47, -8.75f), -EX, 1.7f, .16f, B, true);
        flagAt(y, V(0, 56.5f, 0), 9, true);
    } else if (what == CW_BASS) { // the opera house, 1998, with two angels 15 m tall on its front
        const float X = 25 * W;
        slab(y, -X - 1.5f, X + 1.5f, 0, .6f, -23, 22.5f, CONCRETE * 1.05f);
        hall(y, -X, X, .6f, 24, -18, 22, 4, 4.4f, A, GLASS, A * 1.06f, .25f);
        slab(y, -8, 8, .6f, 25.6f, -20.5f, -18, A * 1.03f), slab(y, -8.6f, 8.6f, 25.2f, 26.4f, -21.1f, -17.6f, A * 1.1f);
        for (int i = 0; i < 3; i++) { // three tall windows between columns
            m.glow = y.lit;
            m.quad(V(-6.2f + 4.4f * i, 6.5f, -20.55f), V(-2.6f + 4.4f * i, 6.5f, -20.55f), V(-2.6f + 4.4f * i, 20, -20.55f), V(-6.2f + 4.4f * i, 20, -20.55f), y.lit ? GLOWARM * .9f : GLASS, -EZ);
            m.glow = false;
            for (int k = 1; k < y.n(6, 2); k++) slab(y, -6.2f + 4.4f * i, -2.6f + 4.4f * i, 6.5f + 13.5f * k / y.n(6, 2) - .08f, 6.5f + 13.5f * k / y.n(6, 2) + .08f, -20.68f, -20.55f, C);
            slab(y, -4.45f + 4.4f * i, -4.3f + 4.4f * i, 6.5f, 20, -20.7f, -20.55f, C), doorAt(y, V(-4.4f + 4.4f * i, .6f, -20.55f), -EZ, 2.4f, 3.6f, C, A * 1.1f);
        }
        for (int i = 0; i < 4; i++) column(y, V(-6.6f + 4.4f * i, 5.6f, -21.1f), .55f, 15.5f, A * 1.1f);
        slab(y, -9, 9, 4.7f, 5.6f, -22.4f, -20.4f, A * 1.08f);
        for (int g = -1; g <= 1; g += 2) { // the angels
            const float x = g * 13.2f;
            const vec3 a = A * 1.12f;
            slab(y, x - 2.4f, x + 2.4f, .6f, 5.4f, -20.6f, -18, A * .98f);
            hose(m, { V(x, 5.4f, -19.6f), V(x, 8, -19.7f), V(x, 11.4f, -19.8f), V(x, 14, -20), V(x, 15.6f, -20) }, { 1.6f, 1.25f, 1.0f, 1.25f, .9f }, y.n(12, 6), a);
            orb(m, V(x, 17, -20.3f), .85f, y.n(12, 6), y.n(8, 4), [&](vec3) { return a; });
            for (int w = -1; w <= 1; w += 2) { // wings laid back along the wall
                const int n = y.n(9, 3);
                for (int i = 0; i < n; i++) {
                    const float t = i / (float)n, u = (i + 1.0f) / n;
                    m.quad(V(x + w * .5f, 16 - 2 * t, -18.9f), V(x + w * (1.4f + 2.6f * t), 17.5f + 1.6f * sinf(t * 2.6f) - 9.5f * t * t, -18.5f), V(x + w * (1.4f + 2.6f * u), 17.3f + 1.6f * sinf(u * 2.6f) - 9.5f * u * u, -18.5f), V(x + w * .5f, 16 - 2 * u, -18.9f), a * (.86f + .16f * (i & 1)), -EZ);
                }
            }
            hose(m, { V(x - 1.0f, 14.6f, -20.4f), V(x - 1.1f, 14.2f, -21.8f), V(x - .3f, 16.2f, -22.6f) }, { .38f, .30f, .24f }, y.n(8, 4), a), hose(m, { V(x + 1.0f, 14.6f, -20.4f), V(x + 1.1f, 14.0f, -21.6f), V(x + .3f, 15.9f, -22.0f) }, { .38f, .30f, .24f }, y.n(8, 4), a);
            turned(m, V(x, 16.8f, -21.1f), norm(V(0, .10f, -1)), { { 0, .12f, B }, { 4.4f, .16f, B }, { 5.3f, .36f, B }, { 5.8f, .85f, B }, { 5.75f, .7f, B * .6f }, { 5.0f, 0, B * .4f } }, y.n(12, 5));
        }
        std::vector<Turn> d = { { 0, 14, A * 1.05f }, { 3, 14, A * 1.05f }, { 3, 13.2f, C } };
        for (int k = 1; k <= y.n(8, 4); k++) d.push_back({ 3 + 7 * sinf(PI * .5f * k / y.n(8, 4)), tmax(1.4f, 13.2f * cosf(PI * .5f * k / y.n(8, 4))), C });
        turned(m, V(0, 24, 4), UP, d, y.n(32, 12)), turned(m, V(0, 34, 4), UP, { { 0, 1.5f, A }, { 1.8f, 1.4f, A }, { 2.9f, 0, C } }, y.n(12, 5));
    } else if (what == CW_PLAZA) { // four umbrellas over the bricks, and water jumping out of the ground
        const float X = 22 * W;
        const int n = y.n(22, 5);
        for (int j = 0; j < n; j++) for (int i = 0; i < n; i++) m.quad(V(-X + 2 * X * i / n, .06f, -22 + 44.0f * j / n), V(-X + 2 * X * (i + 1) / n, .06f, -22 + 44.0f * j / n), V(-X + 2 * X * (i + 1) / n, .06f, -22 + 44.0f * (j + 1) / n), V(-X + 2 * X * i / n, .06f, -22 + 44.0f * (j + 1) / n), ((i + j) & 1 ? A : B) * (.92f + .14f * S(i, j)), UP);
        for (int k = 0; k < 4; k++) {
            const vec3 o = V(k & 1 ? 8.0f : -8.0f, 0, k & 2 ? 2.0f : -13.0f);
            hose(m, { o, o + UP * 6, o + UP * 11 }, { .34f, .26f, .16f }, y.n(12, 5), STEEL * 1.1f);
            const float e = 7.4f;
            for (int g = 0; g < 4; g++) { // cloth pulled up at the corners
                const vec3 a = round_(PI * .25f + g * PI * .5f) * (e * 1.4142f), b = round_(PI * .25f + (g + 1) * PI * .5f) * (e * 1.4142f), t = o + UP * 10.4f, s = o + UP * 7.6f, mid = o + (a + b) * .5f + UP * 7.1f;
                for (int f = -1; f <= 1; f += 2) m.tri(t, s + a, mid, V(.95f, .94f, .90f), UP * (float)f), m.tri(t, mid, s + b, V(.91f, .90f, .86f), UP * (float)f);
                bar(m, o + UP * 5, s + a, .07f, 3, STEEL);
            }
            if (fine) for (int t = 0; t < 3; t++) { // tables in the shade
                const vec3 c = o + round_(t * 2.1f + k) * 4.4f;
                turned(m, c, UP, { { 0, .3f, INKY * 2 }, { .05f, .05f, INKY * 2 }, { .72f, .05f, INKY * 2 }, { .72f, .45f, C }, { .76f, .45f, C }, { .76f, 0, C } }, 10);
                for (int s = 0; s < 3; s++) chairAt(y, c + round_(s * 2.1f) * .95f, s * 2.1f + PI, C);
            }
        }
        for (int i = 0; i < y.n(24, 8); i++) { // the jets
            const float h = 1.2f + 2.2f * S(i, 9);
            turned(m, V(-9.0f + 18.0f * (i % 8) / 7, .06f, 14 + 2.2f * (i / 8)), UP, { { 0, .09f, V(.80f, .90f, .94f) }, { h * .8f, .13f, V(.90f, .95f, .97f) }, { h, 0, WHITISH } }, y.n(6, 3));
        }
        slab(y, -12, 12, 0, .8f, 20.6f, 21.6f, C), slab(y, -X, -X + .6f, 0, .7f, -14, 14, C), slab(y, X - .6f, X, 0, .7f, -14, 14, C);
    } else if (what == CW_SIGN) { // over East Exchange Avenue
        const float X = 11 * W;
        for (int g = -1; g <= 1; g += 2) slab(y, g * X - .9f, g * X + .9f, 0, 7.4f, -.9f, .9f, A), slab(y, g * X - 1.15f, g * X + 1.15f, 7.4f, 7.9f, -1.15f, 1.15f, C), slab(y, g * X - 1.1f, g * X + 1.1f, 0, .8f, -1.1f, 1.1f, C), glim(y, V(g * X, 8.4f, 0), .42f, GLOWARM);
        const int n = y.n(24, 8);
        vec3 a = V(-X, 7.3f, 0), b = V(-X, 6.0f, 0);
        for (int i = 1; i <= n; i++) {
            const float t = i / (float)n * 2 - 1;
            const vec3 c = V(X * t, 7.3f + 2.4f * (1 - t * t), 0), d = V(X * t, 6.0f + .5f * (1 - t * t), 0);
            for (int g = -1; g <= 1; g += 2) m.quad(a + EZ * (.16f * g), c + EZ * (.16f * g), d + EZ * (.16f * g), b + EZ * (.16f * g), B, EZ * (float)g);
            m.quad(a - EZ * .16f, a + EZ * .16f, c + EZ * .16f, c - EZ * .16f, B * 1.3f, UP), m.quad(b - EZ * .16f, b + EZ * .16f, d + EZ * .16f, d - EZ * .16f, B * .7f, -UP);
            a = c, b = d;
        }
        for (int g = -1; g <= 1; g += 2) {
            const vec3 x = EX * (float)g; // to be read from both sides
            letters(y, "FORT WORTH", V(-g * wordWide("FORT WORTH", .92f) * .5f, 8.05f, g * .24f), x, .92f, .075f, WHITISH, true);
            letters(y, "STOCK YARDS", V(-g * wordWide("STOCK YARDS", 1.12f) * .5f, 6.72f, g * .24f), x, 1.12f, .09f, WHITISH, true);
        }
        for (int g = -1; g <= 1; g += 2) hose(m, { V(g * .2f, 10, 0), V(g * 1.1f, 10.1f, 0), V(g * 1.7f, 10.5f, 0), V(g * 1.8f, 11, 0) }, { .15f, .12f, .08f, .02f }, y.n(8, 4), WHITISH);
        turned(m, V(0, 10.4f, 0), -UP, { { 0, .16f, WHITISH }, { .3f, .3f, WHITISH }, { .8f, .14f, WHITISH }, { .95f, .1f, WHITISH } }, y.n(8, 4));
    } else if (what == CW_EXCH) { // the Livestock Exchange, 1902: white walls, red tiles
        const float X = 30 * W;
        slab(y, -X - 1, X + 1, 0, .5f, -15, 11, CONCRETE);
        hall(y, -X, X, .5f, 10, -8, 9, 2, 3.4f, A, GLASS, A * 1.04f, .2f), hip(y, -X - .8f, X + .8f, -8.8f, 9.8f, 10, 4, B);
        hall(y, -7, 7, .5f, 11, -10, 0, 2, 3.2f, A * 1.02f, GLASS, A * 1.04f), mission(y, -7.4f, 7.4f, -10, 11, 4.6f, A * 1.02f, B), gableRoof(y, -7, 7, -9.6f, 4, 11, 3, .1f, B, A, false);
        for (int g = -1; g <= 1; g += 2) { // an arcade on both sides of the door
            const int n = 6;
            for (int i = 0; i <= n; i++) slab(y, g * lerpf(8, X - 1, i / (float)n) - .4f, g * lerpf(8, X - 1, i / (float)n) + .4f, .5f, 4.6f, -12.6f, -11.8f, A);
            slab(y, g > 0 ? 7.4f : -X, g > 0 ? X : -7.4f, 3.9f, 5.0f, -12.8f, -11.6f, A);
            m.quad(V(g * 7.4f, 5.6f, -8), V(g * X, 5.6f, -8), V(g * X, 4.8f, -13.2f), V(g * 7.4f, 4.8f, -13.2f), B, UP - EZ);
            m.quad(V(g * 7.4f, 5.5f, -8), V(g * X, 5.5f, -8), V(g * X, 4.7f, -13.2f), V(g * 7.4f, 4.7f, -13.2f), B * .5f, -UP);
        }
        doorAt(y, V(0, .5f, -10), -EZ, 2.4f, 3.2f, OAKEN * .8f, A * .9f), clockAt(y, V(0, 13.4f, -10.3f), -EZ, .8f);
        slab(y, -2.2f, 2.2f, 14, 19, -2.2f, 2.2f, A), slab(y, -2.6f, 2.6f, 18.6f, 19.1f, -2.6f, 2.6f, A * 1.04f); // the cupola
        for (int g = 0; g < 4; g++) { const vec3 o = round_(g * PI / 2); m.quad(o * 2.22f + V(-o.z, 0, o.x) * 1.1f + UP * 15.4f, o * 2.22f - V(-o.z, 0, o.x) * 1.1f + UP * 15.4f, o * 2.22f - V(-o.z, 0, o.x) * 1.1f + UP * 18, o * 2.22f + V(-o.z, 0, o.x) * 1.1f + UP * 18, INKY * 2, o); }
        turned(m, V(0, 19.1f, 0), UP, { { 0, 3.3f, B }, { 1.6f, 1.6f, B }, { 2.4f, 0, B } }, y.n(12, 4)), flagAt(y, V(0, 21, 0), 6, true);
    } else if (what == CW_COLI) { // Cowtown Coliseum, 1908, where the rodeo went indoors
        const float X = 20 * W;
        slab(y, -X, X, 0, 9.5f, -20, 32, A), gavel(y, -X, X, -20, 32, 9.5f, 8.4f, y.n(16, 6), B, A * .96f);
        if (fine) for (int i = 0; i < 13; i++) for (int g = -1; g <= 1; g += 2) windowAt(y, V(g * X, 6, -17 + 3.9f * i), EX * (float)g, 1.9f, 2.6f, C, 2);
        slab(y, -X - 3, X + 3, 0, 11, -24, -19, A * 1.02f), mission(y, -10, 10, -24.2f, 11, 8.6f, A * 1.02f, C);
        for (int g = -1; g <= 1; g += 2) {
            hall(y, g > 0 ? X - 2 : -X - 5, g > 0 ? X + 5 : -X + 2, 0, 15, -26, -19, 3, 2.6f, A * 1.03f, GLASS, C, .3f), hip(y, g > 0 ? X - 2.7f : -X - 5.7f, g > 0 ? X + 5.7f : -X + 2.7f, -26.7f, -18.3f, 15, 3, TILE_);
            for (int i = 0; i < 2; i++) windowAt(y, V(g * (5 + 5.5f * i), 7.6f, -24), -EZ, 2.6f, 3, C, 2);
        }
        for (float x : { -6.0f, -2.0f, 2.0f, 6.0f }) doorAt(y, V(x, 0, -24), -EZ, 2.4f, 3.4f, C, A * .9f);
        slab(y, -9, 9, 4.0f, 4.4f, -27.4f, -24, C);
        for (float x : { -8.6f, 8.6f }) bar(m, V(x, 0, -27), V(x, 4.1f, -27), .13f, y.n(6, 3), C);
        letters(y, "COLISEUM", V(wordWide("COLISEUM", 1.4f) * .5f, 12.2f, -24.62f), -EX, 1.4f, .12f, C, true), flagAt(y, V(0, 19.5f, -24), 6, true);
    } else if (what == CW_PENS) { // where up to a million head a year went through
        const int nx = tmax(2, tmin(8, (int)(many * .5f + .5f))), nz = 2;
        const float L = 9.5f * W, D = 11;
        auto fence = [&](vec3 a, vec3 b) {
            const vec3 d = b - a;
            const int n = y.n(tmax(1, (int)(len(d) / 3.0f)), 1);
            for (int i = 0; i < n + (fine ? 1 : 0); i++) { const vec3 p = mix(a, b, i / (float)n); slab(y, p.x - .09f, p.x + .09f, 0, 1.95f, p.z - .09f, p.z + .09f, A * (.8f + .3f * S(i, (int)(p.x + p.z)))); }
            for (int k = 0; k < y.n(5, 2); k++) brick(m, mix(a, b, .5f) + UP * (.35f + (fine ? .36f : 1.0f) * k), d * .5f, UP * (fine ? .085f : .2f), norm(cross(UP, d)) * .035f, A * (.86f + .22f * S(k, (int)(a.x * 3 + a.z))));
        };
        for (int j = 0; j <= nz; j++) for (int i = 0; i < nx; i++) fence(V((i - nx * .5f) * L, 0, (j - nz * .5f) * D), V((i + 1 - nx * .5f) * L, 0, (j - nz * .5f) * D));
        for (int i = 0; i <= nx; i++) for (int j = 0; j < nz; j++) fence(V((i - nx * .5f) * L, 0, (j - nz * .5f) * D), V((i - nx * .5f) * L, 0, (j + 1 - nz * .5f) * D));
        for (int i = 0; i < nx * nz; i++) {
            const vec3 c = V((i % nx + .5f - nx * .5f) * L, 0, (i / nx + .5f - nz * .5f) * D);
            slab(y, c.x - 1.4f, c.x + 1.4f, .1f, .7f, c.z + D * .5f - .95f, c.z + D * .5f - .25f, STEEL * .8f), slab(y, c.x - 1.3f, c.x + 1.3f, .7f, .72f, c.z + D * .5f - .85f, c.z + D * .5f - .35f, WATER_);
            for (int k = 0; k < (nx < 4 ? 2 : 1); k++)
                if (S(i, 20 + k) < .55f + .35f * y.busy) cowAt(y, c + V((S(i, 30 + k) - .5f) * 3.4f + (k ? 2.2f : -2.0f), 0, (S(i, 40 + k) - .5f) * 4 - .8f), S(i, 50 + k) * 6.28f, 1.35f + .15f * S(i, 60 + k), mix(B, C, S(i, 70 + k)), S(i, 80 + k) < .5f ? V(.88f, .84f, .76f) : B * .6f, sd + i * 7 + k);
        }
        walkway(y, V(0, 3.2f, 0), 0, .1f, OAKEN, OAKEN); // hands on the catwalk could look down into every pen
        slab(y, -nx * .5f * L, nx * .5f * L, 3.1f, 3.25f, -.7f, .7f, OAKEN);
        for (int i = 0; i <= nx; i++) slab(y, (i - nx * .5f) * L - .1f, (i - nx * .5f) * L + .1f, 0, 3.1f, -.6f, .6f, OAKEN * .8f);
        if (fine) guard(y, { V(-nx * .5f * L, 3.2f, -.68f), V(0, 3.2f, -.68f), V(nx * .5f * L, 3.2f, -.68f) }, 1, OAKEN), guard(y, { V(-nx * .5f * L, 3.2f, .68f), V(0, 3.2f, .68f), V(nx * .5f * L, 3.2f, .68f) }, 1, OAKEN);
    } else if (what == CW_HORN) {
        const int n = tmin(many, 9);
        for (int i = 0; i < n; i++) cowAt(y, V((i - (n - 1) * .5f) * 2.3f * W, 0, n > 1 ? (S(i, 1) - .5f) * 3 : 0), PI * .5f * (n > 1 ? .2f * (S(i, 2) - .5f) : .55f), 1.45f, i % 3 == 1 ? C : A, i % 3 == 2 ? A * .5f : B, sd + i * 13);
    } else if (what == CW_KIMBELL) { // Louis Kahn, 1972: sixteen vaults, each cut open along the top
        const float bz = 7.4f, L = 31 * W;
        slab(y, -L * 1.5f - 3, L * 1.5f + 3, 0, .5f, -25, 25, A * .92f);
        for (int c = -1; c <= 1; c++)
            for (int k = 0; k < 6; k++) {
                const float z0 = -22.2f + bz * k, x0 = (c - .5f) * L + .5f, x1 = (c + .5f) * L - .5f;
                if (c == 0 && k < 2) continue; // the court with the trees
                const bool porch = k == 0 || (c == 0 && k == 2);
                if (!porch) slab(y, x0 + .3f, x1 - .3f, .5f, 4.0f, z0 + .4f, z0 + bz - .4f, B);
                for (float x : { x0 + .4f, x1 - .4f }) for (float z : { z0 + .3f, z0 + bz - .3f }) slab(y, x - .4f, x + .4f, .5f, 4.2f, z - .3f, z + .3f, A);
                slab(y, x0, x1, 4.0f, 4.7f, z0 + .05f, z0 + .75f, A), slab(y, x0, x1, 4.0f, 4.7f, z0 + bz - .75f, z0 + bz - .05f, A);
                const int n = y.n(12, 5);
                vec3 p = V(0, 4.7f, z0 + .35f);
                for (int i = 1; i <= n; i++) { // a cycloid
                    const float t = 2 * PI * i / n;
                    const vec3 g = V(0, 4.7f + (1 - cosf(t)) * .5f * 2.3f, z0 + .35f + (bz - .7f) * (t - sinf(t)) / (2 * PI)), o = V(0, 1, (i - .5f) / n * 2 - 1);
                    m.quad(V(x0, p.y, p.z), V(x1, p.y, p.z), V(x1, g.y, g.z), V(x0, g.y, g.z), (i == n / 2 + 1 && fine ? STEEL * 1.2f : C) * (.96f + .05f * (i & 1)), o);
                    for (float x : { x0, x1 }) m.quad(V(x, 4.0f, p.z), V(x, 4.0f, g.z), g + EX * x, p + EX * x, porch ? C * .6f : B * .96f, EX * (x > (x0 + x1) * .5f ? 1.0f : -1.0f));
                    p = g;
                }
            }
        panes(y, V(-L * .45f, .6f, -22.2f + bz * 3 + .35f), EX * (L * .9f), UP * 3.3f, -EZ, 10, 1, GLASS, .6f);
        for (int g = -1; g <= 1; g += 2) slab(y, g * L - 13, g * L + 13, .5f, .8f, -32.5f, -24.2f, A), pondAt(y, g * L - 12.5f, g * L + 12.5f, -32, -24.7f, .86f, WATER_);
    } else if (what == CW_MODERN) { // Tadao Ando, 2002: glass boxes in a pond, on arms of concrete that open like a Y
        const float X = 46 * W;
        slab(y, -X - 1, X + 1, 0, .7f, -34, 30, A * .9f), pondAt(y, -X, X, -33, -6, .74f, WATER_ * .82f);
        for (int k = 0; k < 5; k++) {
            const float x = -X + 9 + (2 * X - 18) * k / 4, z0 = k == 1 || k == 3 ? -9.0f : k == 2 ? -12.0f : -25.0f, w = 6.6f;
            slab(y, x - w * .72f, x + w * .72f, .7f, 11.4f, z0 + 3.6f, 27, A);
            shaft(y, { V(x - w, 0, z0), V(x + w, 0, z0), V(x + w, 0, 27.5f), V(x - w, 0, 27.5f) }, .7f, 12, 2, 3, STEEL, V(.46f, .60f, .64f), .95f, .18f, .12f, sd + k);
            slab(y, x - w - 2.4f, x + w + 2.4f, 12, 13.1f, z0 - 3.6f, 29.5f, A * 1.08f);
            for (int g = -1; g <= 1; g += 2) hose(m, { V(x, .7f, z0 - 1.6f), V(x, 6.5f, z0 - 1.6f), V(x + g * w * .8f, 12, z0 - 1.6f) }, { .55f, .5f, .42f }, y.n(6, 4), A * 1.1f);
        }
        hall(y, -X * .5f, X, .7f, 10.5f, 14, 29, 2, 4, A, GLASS, A * 1.05f);
        hose(m, { V(-X * .62f, .7f, -1), V(-X * .62f + 1, 9, -1), V(-X * .62f + 2.6f, 20.4f, -1) }, { .1f, 1.1f, .1f }, y.n(5, 4), V(.42f, .26f, .18f)); // Serra's Vortex, more or less
    } else if (what == CW_ROGERS) { // Will Rogers: Pioneer Tower between the auditorium and the coliseum, 1936
        slab(y, -7, 7, 0, 8, -7, 7, A * .95f);
        const float half = 5.2f;
        shaft(y, cutRing(half, half, 1.2f), 8, 52, 1, 40, A, A, .02f, 0, 0, sd);
        for (int g = 0; g < 4; g++) { // glass bricks up the middle of every side
            const vec3 o = round_(g * PI * .5f), s = V(-o.z, 0, o.x);
            for (int k = -1; k <= 1; k++) {
                m.glow = y.lit;
                m.quad(o * (half + .05f) + s * (k * 1.9f - .45f) + UP * 11, o * (half + .05f) + s * (k * 1.9f + .45f) + UP * 11, o * (half + .05f) + s * (k * 1.9f + .45f) + UP * 50, o * (half + .05f) + s * (k * 1.9f - .45f) + UP * 50, y.lit ? V(.98f, .86f, .60f) : V(.50f, .60f, .62f), o);
                m.glow = false;
            }
            for (int k = 0; k < 4; k++) brick(m, o * (half + .2f) + s * (-2.85f + 1.9f * k) + UP * 31, s * .38f, UP * 22.4f, o * .3f, A * 1.08f);
        }
        slab(y, -4.4f, 4.4f, 52, 57, -4.4f, 4.4f, A * 1.02f), slab(y, -3.2f, 3.2f, 57, 60.5f, -3.2f, 3.2f, A * 1.05f), slab(y, -2, 2, 60.5f, 62.4f, -2, 2, B);
        const float cx = 48 * W;
        hall(y, -cx - 26, -cx + 26, 0, 14, -16, 40, 2, 5, A, GLASS, A * 1.08f), slab(y, -cx - 20, -cx + 20, 14, 20, -4, 36, A * .96f); // the auditorium
        hall(y, cx - 30, cx + 30, 0, 13, -16, 44, 2, 5, A, GLASS, A * 1.08f); // the coliseum under its dome
        std::vector<Turn> d;
        for (int k = 0; k <= y.n(9, 4); k++) d.push_back({ 13 + 11 * sinf(PI * .5f * k / y.n(9, 4)), 28 * cosf(PI * .5f * k / y.n(9, 4)), C * (.95f + .05f * (k & 1)) });
        turned(m, V(cx, 0, 14), UP, d, y.n(40, 14));
        for (int g = -1; g <= 1; g += 2) {
            for (int k = 0; k < 7; k++) slab(y, g * cx - 18 + 6.0f * k - .6f, g * cx - 18 + 6.0f * k + .6f, 0, 11, -18.6f, -17.4f, A * 1.06f);
            slab(y, g * cx - 20, g * cx + 20, 11, 13.4f, -19, -16, A * 1.08f), slab(y, g * cx - 19, g * cx + 19, 11.5f, 12.8f, -19.08f, -19, B);
        }
    } else if (what == CW_DICKIES) { // 2019, with the vault of the old coliseum in mind
        const float X = 62 * W, Z = 50;
        const int n = y.n(56, 18);
        auto at = [&](float k, float h, int i) { const vec3 d = round_(2 * PI * i / n); return V(sgnPow(d.x, .72f) * X * k, h, sgnPow(d.z, .72f) * Z * k); };
        for (int i = 0; i < n; i++) {
            const vec3 o = at(1, 0, i) + at(1, 0, i + 1);
            m.quad(at(1, 0, i), at(1, 0, i + 1), at(1, 4.6f, i + 1), at(1, 4.6f, i), A * .86f, o), m.quad(at(.985f, 4.6f, i), at(.985f, 4.6f, i + 1), at(.985f, 13, i + 1), at(.985f, 13, i), y.lit && i % 3 ? GLASS * 1.3f : GLASS, o);
            m.quad(at(1, 13, i), at(1, 13, i + 1), at(1, 19, i + 1), at(1, 19, i), A, o), m.quad(at(1, 13, i), at(1, 13, i + 1), at(.96f, 13, i + 1), at(.96f, 13, i), A * .6f, -UP);
            m.quad(at(1.02f, 19, i), at(1.02f, 19, i + 1), at(1.02f, 20.4f, i + 1), at(1.02f, 20.4f, i), A * 1.1f, o);
            const float R[] = { 1.02f, .86f, .66f, .40f, 0 }, H[] = { 20.4f, 26, 30.5f, 33.4f, 34.6f };
            for (int k = 0; k < 4; k++) m.quad(at(R[k], H[k], i), at(R[k], H[k], i + 1), at(R[k + 1], H[k + 1], i + 1), at(R[k + 1], H[k + 1], i), B * (.93f + .07f * (i & 1)), UP + norm(o) * .3f);
            const vec3 e = norm(at(1, 0, i)), s = V(-e.z, 0, e.x);
            brick(m, at(1.005f, 9.4f, i), s * .75f, UP * 9.6f, e * .6f, A * 1.05f);
        }
        for (int g = -1; g <= 1; g += 2) hall(y, -20, 20, 0, 22, g > 0 ? Z - 6 : -Z - 5, g > 0 ? Z + 5 : -Z + 6, 2, 5, A * 1.04f, GLASS, C, .5f), gavel(y, -14, 14, g > 0 ? Z - 14 : -Z - 5.2f, g > 0 ? Z + 5.2f : -Z + 14, 22, 8, y.n(12, 5), B, C);
        letters(y, "DICKIES ARENA", V(wordWide("DICKIES ARENA", 2) * .5f, 17.6f, -Z - 5.6f), -EX, 2, .2f, WHITISH, true);
    } else if (what == CW_WARDS) { // Montgomery Ward's mail order house, 1928, with a passage cut through the middle
        const float X = 58 * W;
        for (int g = -1; g <= 1; g += 2) {
            hall(y, g > 0 ? 7.0f : -X, g > 0 ? X : -7.0f, 0, 33, -13, 13, 8, 3.8f, A, GLASS, A * 1.06f, .16f);
            for (float x : { g * 12.0f, g * (X - 6) }) hall(y, x - 6, x + 6, 0, 38, -14.4f, 14.4f, 9, 3.6f, A * 1.02f, GLASS, A * 1.08f, .16f), hip(y, x - 7, x + 7, -15.4f, 15.4f, 38, 5, B), mission(y, x - 5, x + 5, -14.6f, 38, 4, A * 1.02f, B);
        }
        slab(y, -7, 7, 27, 33, -10, 10, C), panes(y, V(-7, 27.4f, -10), EX * 14, UP * 5, -EZ, 6, 1, GLASS), panes(y, V(-7, 27.4f, 10), EX * 14, UP * 5, EZ, 6, 1, GLASS);
        for (int g = -1; g <= 1; g += 2) for (int i = 0; i < y.n(12, 4); i++) m.quad(V(g * (18 + (X - 24) * i / y.n(12, 4)), 4.2f, -13), V(g * (18 + (X - 24) * (i + .8f) / y.n(12, 4)), 4.2f, -13), V(g * (18 + (X - 24) * (i + .8f) / y.n(12, 4)), 3.4f, -15.4f), V(g * (18 + (X - 24) * i / y.n(12, 4)), 3.4f, -15.4f), i & 1 ? B : C * .8f, UP - EZ);
    } else if (what == CW_STADIUM) { // TCU's: open to the south, a tall side in the west
        const float X = 64 * W, Z = 46;
        const int n = y.n(64, 22), rows = y.n(9, 3);
        slab(y, -58 * W, 58 * W, -.2f, .1f, -27, 27, LEAF);
        for (int i = 0; i < y.n(20, 10); i++) if (i & 1) m.quad(V((-50 + 100.0f * i / y.n(20, 10)) * W, .13f, -24.4f), V((-50 + 100.0f * (i + 1) / y.n(20, 10)) * W, .13f, -24.4f), V((-50 + 100.0f * (i + 1) / y.n(20, 10)) * W, .13f, 24.4f), V((-50 + 100.0f * i / y.n(20, 10)) * W, .13f, 24.4f), LEAF * 1.14f, UP);
        for (int g = -1; g <= 1; g += 2) m.quad(V(g * 50 * W, .15f, -24.4f), V(g * 57 * W, .15f, -24.4f), V(g * 57 * W, .15f, 24.4f), V(g * 50 * W, .15f, 24.4f), B, UP), bar(m, V(g * 57.5f * W, 0, 0), V(g * 57.5f * W, 3, 0), .15f, 4, V(.9f, .8f, .2f));
        if (fine) for (int i = 0; i <= 20; i++) m.quad(V((-50 + 5.0f * i) * W - .12f, .16f, -24.4f), V((-50 + 5.0f * i) * W + .12f, .16f, -24.4f), V((-50 + 5.0f * i) * W + .12f, .16f, 24.4f), V((-50 + 5.0f * i) * W - .12f, .16f, 24.4f), WHITISH, UP);
        auto at = [&](float k, float h, float i) { const vec3 d = round_(2 * PI * i / n); return V(sgnPow(d.x, .5f) * (X + k), h, sgnPow(d.z, .5f) * (Z - 14 + k)); };
        for (int i = 0; i < n; i++) {
            const float t = (i + .5f) / n;
            if (t < .055f || t > .945f) continue; // the open end
            const bool tall = t > .60f && t < .90f, low = t > .10f && t < .40f;
            const float top = tall ? 30.0f : low ? 22.0f : 15.0f, deep = tall ? 34.0f : low ? 27.0f : 21.0f;
            for (int k = 0; k < rows; k++) {
                const float a = 4 + (deep - 4) * k / rows, b = 4 + (deep - 4) * (k + 1) / rows, h = 1.4f + (top - 1.4f) * powf(k / (float)rows, 1.15f), h1 = 1.4f + (top - 1.4f) * powf((k + 1.0f) / rows, 1.15f);
                const bool gap = k == rows / 2 || (fine && i % 8 == 0);
                m.quad(at(a, h, (float)i), at(a, h, i + 1.0f), at(b, h1 - .4f, i + 1.0f), at(b, h1 - .4f, (float)i), gap ? CONCRETE * 1.05f : B * (.85f + .3f * S(i, k)), UP), m.quad(at(b, h1 - .4f, (float)i), at(b, h1 - .4f, i + 1.0f), at(b, h1, i + 1.0f), at(b, h1, (float)i), CONCRETE, -at(1, 0, (float)i));
            }
            const vec3 o = at(1, 0, i + .5f);
            m.quad(at(4, 0, (float)i), at(4, 0, i + 1.0f), at(4, 1.4f, i + 1.0f), at(4, 1.4f, (float)i), B, -o);
            m.quad(at(deep, 0, (float)i), at(deep, 0, i + 1.0f), at(deep, top + 1, i + 1.0f), at(deep, top + 1, (float)i), A * (.92f + .1f * (i & 1)), o), m.quad(at(deep, top + 1, (float)i), at(deep, top + 1, i + 1.0f), at(deep - .8f, top, i + 1.0f), at(deep - .8f, top, (float)i), A * 1.1f, UP);
            if (fine) for (int k = 1; k < (tall ? 6 : low ? 4 : 3); k++) { const vec3 a = at(deep + .05f, 5.0f * k - 2.6f, i + .18f), b = at(deep + .05f, 5.0f * k - 2.6f, i + .82f); m.quad(a, b, b + UP * 2.8f, a + UP * 2.8f, GLASS, o); }
        }
        slab(y, -34 * W, 34 * W, 30, 38, -Z - 21, -Z - 15, A), panes(y, V(-34 * W, 31, -Z - 15), EX * (68 * W), UP * 6, EZ, 24, 2, GLASS, .4f), panes(y, V(-34 * W, 31, -Z - 21), EX * (68 * W), UP * 6, -EZ, 24, 2, GLASS, .4f);
        slab(y, X + 30, X + 31.6f, 8, 24, -17, 17, INKY * 1.6f), slab(y, X + 29.8f, X + 30, 9, 21, -16, 16, B * .6f), letters(y, "TCU", V(X + 29.7f, 11.6f, -wordWide("TCU", 7.4f) * .5f), EZ, 7.4f, .5f, WHITISH, true);
        for (float z : { -13.0f, 13.0f }) bar(m, V(X + 31, 0, z), V(X + 31, 9, z), .8f, y.n(8, 4), A);
        for (int k = 0; k < 4; k++) { const vec3 o = V((k & 1 ? 46 : -46) * W, 0, k & 2 ? Z + 14 : -Z - 24.0f); truss(y, o, o + UP * 48, 2, 2, 12, .1f, STEEL); y.m.glow = y.lit; brick(m, o + UP * 48, EX * 5, UP * 2.4f, EZ * .5f, V(.96f, .96f, .92f)); y.m.glow = false; }
    } else if (what == CW_ARCH) { // one span of the West 7th Street bridge, 2013: an arch on either side, crossed cables
        const float L = 25 * W, H = 7.4f;
        for (int g = -1; g <= 1; g += 2) {
            const int n = y.n(18, 7);
            auto P = [&](float t) { return V(L * t, .4f + H * (1 - t * t), g * (9.4f + .5f * (1 - t * t))); };
            for (int i = 0; i < n; i++) {
                const vec3 a = P(i / (float)n * 2 - 1), b = P((i + 1.0f) / n * 2 - 1), d = b - a;
                brick(m, (a + b) * .5f, d * .52f, norm(cross(EZ, d)) * .42f, EZ * .5f, A);
            }
            slab(y, -L, L, -.9f, .3f, g * 9.4f - .55f, g * 9.4f + .55f, A * .96f);
            for (int i = 0; i < y.n(9, 4); i++) for (int e = -1; e <= 1; e += 2) { const float t = -.82f + 1.64f * i / (y.n(9, 4) - 1), u = clampf(t + e * .13f, -1, 1); bar(m, P(u), V(L * clampf(t - e * .09f, -1, 1), .3f, g * 9.4f), .055f, 3, STEEL * 1.15f); }
            slab(y, -L - .8f, -L + .8f, -1.2f, 1.4f, g * 9.4f - .8f, g * 9.4f + .8f, A), slab(y, L - .8f, L + .8f, -1.2f, 1.4f, g * 9.4f - .8f, g * 9.4f + .8f, A);
        }
    } else if (what == CW_DECO) { // the Sinclair, the Blackstone, the Electric Building: steps, piers and a bright top
        const float X = 11.5f * W, fh = 3.7f, H = tmax(4, many) * fh;
        const float a = many < 9 ? H : H * .68f, b = many < 9 ? H : H * .87f;
        hall(y, -X, X, 0, 7, -11.5f, 11.5f, 1, 4.6f, B, GLASS, B * 1.1f, .5f);
        hall(y, -X, X, 7, a, -11.5f, 11.5f, tmax(1, (int)((a - 7) / fh)), 2.7f, A, GLASS, B);
        if (many >= 9) hall(y, -X * .78f, X * .78f, a, b, -9, 9, tmax(1, (int)((b - a) / fh)), 2.7f, A, GLASS, B), hall(y, -X * .52f, X * .52f, b, H, -6, 6, tmax(1, (int)((H - b) / fh)), 2.7f, A, GLASS, B);
        for (int k = 0; k < 4; k++) {
            const float sx = k & 1 ? 1.0f : -1.0f, sz = k & 2 ? 1.0f : -1.0f;
            slab(y, sx * X - .8f, sx * X + .8f, 7, a + 2.2f, sz * 11.5f - .8f, sz * 11.5f + .8f, A * 1.08f), slab(y, sx * X - .5f, sx * X + .5f, a + 2.2f, a + 3.4f, sz * 11.5f - .5f, sz * 11.5f + .5f, C);
            if (many >= 9) slab(y, sx * X * .78f - .6f, sx * X * .78f + .6f, a, b + 1.8f, sz * 9 - .6f, sz * 9 + .6f, A * 1.08f), slab(y, sx * X * .52f - .5f, sx * X * .52f + .5f, b, H + 1.6f, sz * 6 - .5f, sz * 6 + .5f, C);
        }
        slab(y, -3, 3, H, H + 2.8f, -2.4f, 2.4f, A * .9f), slab(y, -X * .5f, X * .5f, 4.6f, 5.1f, -14.2f, -11.5f, C);
        if (many >= 14) truss(y, V(0, H + 2.8f, 0), V(0, H + 13, 0), 1, 1, 8, .06f, STEEL), glim(y, V(0, H + 13.3f, 0), .3f, V(1, .25f, .15f));
    } else if (what == CW_OMNI) { // the hotel: a long bent slab of blue glass on a stone foot
        const float X = 29 * W;
        hall(y, -X, X, 0, 13, -13, 20, 3, 4.6f, C, GLASS, C * 1.06f, .4f);
        const int n = y.n(8, 4);
        Ring p;
        for (int i = 0; i <= n; i++) { const float t = i / (float)n * 2 - 1; p.push_back(V(X * t, 0, -9 - 4 * (1 - t * t))); }
        for (int i = n; i >= 0; i--) { const float t = i / (float)n * 2 - 1; p.push_back(V(X * t, 0, 9 - 4 * (1 - t * t))); }
        shaft(y, p, 13, 58, 14, 3.2f, A, B, .72f, .12f, .14f, sd), lid(y, p, 58, A * .8f);
        slab(y, -X * .6f, X * .2f, 58, 63, -6, 5, C * .95f), slab(y, X * .3f, X * .34f, 13, 66, -13.4f, -12.4f, C), letters(y, "OMNI", V(X * .15f, 59.2f, -6.2f), -EX, 2.8f, .24f, WHITISH, true);
    } else if (what == CW_GARAGE) {
        const float X = 21 * W, Z = 20;
        const int f = tmax(2, tmin(12, many));
        for (int k = 0; k <= f; k++) {
            slab(y, -X, X, k * 3.2f - .3f, k * 3.2f, -Z, Z, A * .9f);
            for (int g = -1; g <= 1; g += 2) slab(y, -X - .15f, X + .15f, k * 3.2f - .4f, k * 3.2f + 1.05f, g * Z - .15f, g * Z + .15f, A * (.98f + .04f * (k & 1))), slab(y, g * X - .15f, g * X + .15f, k * 3.2f - .4f, k * 3.2f + 1.05f, -Z, Z, A * (.96f + .04f * (k & 1)));
        }
        slab(y, -X + 1.5f, X - 1.5f, 0, f * 3.2f - .3f, -Z + 1.5f, Z - 1.5f, INKY * 1.4f); // it is dark in there
        for (int i = 0; i <= 6; i++) for (int g = -1; g <= 1; g += 2) slab(y, -X + 2 * X * i / 6 - .35f, -X + 2 * X * i / 6 + .35f, 0, f * 3.2f, g * (Z - .4f) - .4f, g * (Z - .4f) + .4f, A * .94f), slab(y, g * (X - .4f) - .4f, g * (X - .4f) + .4f, 0, f * 3.2f, -Z + 2 * Z * i / 6 - .35f, -Z + 2 * Z * i / 6 + .35f, A * .94f);
        for (int g = -1; g <= 1; g += 2) hall(y, g * (X - 3) - 3.2f, g * (X - 3) + 3.2f, 0, f * 3.2f + 4, g * (Z - 3) - 3.2f, g * (Z - 3) + 3.2f, f, 3, B, GLASS, B * 1.1f, .6f);
        for (int i = 0; i < y.n(22, 8); i++) { // cars on the roof, and at the rail of every floor
            const vec3 c = V(-X + 6 + (2 * X - 12) * S(i, 3), i % 3 ? (1 + (int)(S(i, 4) * (f - 1))) * 3.2f : f * 3.2f, i % 3 ? (i & 1 ? 1 : -1) * (Z - 2.6f) : (S(i, 5) - .5f) * Z * 1.3f), k = paintOf(i, sd, y);
            slab(y, c.x - .9f, c.x + .9f, c.y + .25f, c.y + .85f, c.z - 2.1f, c.z + 2.1f, k), slab(y, c.x - .78f, c.x + .78f, c.y + .85f, c.y + 1.4f, c.z - .9f, c.z + 1.2f, GLASS);
        }
        letters(y, "PARK", V(wordWide("PARK", 1.6f) * .5f, 3.9f, -Z - .3f), -EX, 1.6f, .14f, WHITISH, true);
    } else if (what == CW_SIGNAL) { // an arm over the street with two heads. It hangs over toward +x
        const vec3 mt = A;
        turned(m, V(0, 0, 0), UP, { { 0, .24f, mt * .8f }, { .3f, .24f, mt }, { .32f, .13f, mt }, { 6.4f, .09f, mt } }, y.n(10, 4));
        const float L = 6.4f * W;
        hose(m, { V(0, 5.6f, 0), V(L * .3f, 6.1f, 0), V(L, 6.3f, 0) }, { .09f, .075f, .05f }, y.n(7, 3), mt), bar(m, V(0, 6.4f, 0), V(L * .36f, 6.13f, 0), .02f, 3, mt);
        for (float x : { 0.0f, L * .55f, L * .97f }) {
            const vec3 c = V(x, x < 1 ? 3.6f : 5.8f, x < 1 ? -.3f : -.1f);
            slab(y, c.x - .19f, c.x + .19f, c.y - .55f, c.y + .55f, c.z - .16f, c.z + .12f, B);
            for (int k = 0; k < 3; k++) {
                m.glow = y.lit && k == 2;
                turned(m, c + V(0, .34f - .34f * k, -.17f), -EZ, { { 0, .13f, k == 2 ? V(.25f, .95f, .50f) : k ? V(.40f, .32f, .08f) : V(.36f, .08f, .07f) }, { .02f, 0, k == 2 ? V(.25f, .95f, .50f) : k ? V(.40f, .32f, .08f) : V(.36f, .08f, .07f) } }, y.n(10, 4));
                m.glow = false;
                if (fine) slab(y, c.x - .15f, c.x + .15f, c.y + .47f - .34f * k, c.y + .49f - .34f * k, c.z - .34f, c.z - .16f, B);
            }
        }
        slab(y, L * .2f, L * .2f + 1.5f, 6.25f, 6.6f, -.03f, .03f, V(.10f, .36f, .22f)), glim(y, V(0, 6.55f, 0), .08f, GLOWARM);
        if (fine) slab(y, -.13f, .13f, 1.0f, 1.25f, -.2f, -.1f, V(.9f, .75f, .15f)), slab(y, -.25f, .25f, 2.5f, 2.95f, -.2f, -.14f, INKY);
    } else if (what == CW_RANCH) { // one floor of brick, a low roof, a carport: half of Texas lives in one
        const float X = 7.5f * W, Z = 4.6f, H = 2.8f, k = many > 1 ? 2.9f : 0;
        slab(y, -X, X, 0, H + k, -Z, Z, A);
        if (fine) for (int i = 0; i < 9; i++) slab(y, -X - .012f, X + .012f, .16f + .3f * i, .19f + .3f * i, -Z - .012f, Z + .012f, A * .84f);
        hip(y, -X - .7f, X + .7f, -Z - .7f, Z + .7f, H + k, 1.9f, B), slab(y, -X - .7f, X + .7f, H + k - .16f, H + k, -Z - .7f, Z + .7f, WHITISH * .92f);
        slab(y, X * .30f, X * .98f, 0, H - .1f, -Z - 2.6f, -Z, A * 1.02f), gableRoof(y, X * .30f, X * .98f, -Z - 2.6f, -Z + 1.2f, H - .1f, 1.5f, .45f, B, A, false);
        slab(y, X + .1f, X + 5.4f, H - .32f, H - .08f, -Z + .4f, Z - .8f, B * .9f), slab(y, X, X + 5.4f, -.02f, .04f, -Z - 7, Z - .8f, CONCRETE * 1.05f);
        for (float z : { -Z + .7f, Z - 1.1f }) bar(m, V(X + 5.2f, 0, z), V(X + 5.2f, H - .3f, z), .07f, y.n(6, 3), WHITISH);
        doorAt(y, V(-X * .02f, .12f, -Z), -EZ, .95f, 2.1f, C, WHITISH), slab(y, -X * .02f - 1.2f, -X * .02f + 1.2f, 0, .12f, -Z - 1.4f, -Z, CONCRETE);
        windowAt(y, V(X * .64f, 1.45f, -Z - 2.6f), -EZ, 2.0f, 1.3f, WHITISH, 2);
        for (int l = 0; l < (k > 0 ? 2 : 1); l++) {
            for (float x : { -.72f, -.38f }) windowAt(y, V(X * x, 1.55f + k * l, -Z), -EZ, 1.5f, 1.2f, WHITISH);
            for (float x : { -.7f, -.1f, .55f }) windowAt(y, V(X * x, 1.55f + k * l, Z), EZ, 1.4f, 1.1f, WHITISH);
            windowAt(y, V(-X, 1.6f + k * l, .6f), -EX, 1.2f, 1.1f, WHITISH);
        }
        slab(y, -X * .55f, -X * .55f + .9f, H + k, H + k + 2.5f, .4f, 1.2f, A * .9f);
        for (int i = 0; i < (int)((fine ? 6 : 2) * y.busy); i++) shrub(y, V(lerpf(-X * .95f, -X * .2f, i / 5.0f), 0, -Z - .6f), .75f + .4f * S(i, 4), LEAF * (.85f + .3f * S(i, 5)));
    } else if (what == CW_WEST) { // brick and false fronts under one long porch roof
        const int n = tmax(1, tmin(9, many));
        const float w = 6.4f * W, X = n * w * .5f;
        for (int i = 0; i < n; i++) {
            const float x0 = -X + w * i, x1 = x0 + w, h = 5.6f + 3.2f * (int)(S(i, 1) * 2.2f) + .5f * S(i, 2), cx = (x0 + x1) * .5f;
            const float pick = S(i, 3);
            const vec3 c = pick < .4f ? A : pick < .7f ? B : pick < .85f ? C : A * .72f;
            slab(y, x0, x1, 0, h, -6, 7, c);
            const float up = h + .9f + 1.2f * S(i, 4);
            slab(y, x0, x1, h, up, -6, -5.6f, c), slab(y, x0 - .05f, x1 + .05f, up, up + .3f, -6.3f, -5.5f, c * 1.12f);
            if (S(i, 5) < .5f) slab(y, cx - w * .25f, cx + w * .25f, up + .3f, up + 1.2f, -6, -5.6f, c), slab(y, cx - w * .28f, cx + w * .28f, up + 1.2f, up + 1.4f, -6.2f, -5.5f, c * 1.12f);
            for (int g = -1; g <= 1; g += 2) windowAt(y, V(cx + g * w * .30f, 1.7f, -6), -EZ, w * .30f, 2.1f, OAKEN, 1);
            doorAt(y, V(cx, 0, -6), -EZ, 1.1f, 2.4f, S(i, 6) < .5f ? OAKEN : C * .7f, OAKEN * .7f);
            for (float f = 5.6f; f < h - 1; f += 3.2f) for (int g = -1; g <= 1; g++) windowAt(y, V(cx + g * w * .30f, f, -6), -EZ, 1.0f, 1.8f, WHITISH * .9f);
            slab(y, cx - w * .38f, cx + w * .38f, 4.0f, 4.9f, -6.2f, -6, S(i, 7) < .5f ? V(.20f, .14f, .10f) : V(.42f, .12f, .10f)); // what they sell
            static const char* const SIGN[] = { "SALOON", "BOOTS", "HATS", "STEAKS", "HOTEL", "GENERAL", "LEATHER", "GRILL", "TACK" };
            const char* word = SIGN[(int)(S(i, 8) * 8.99f)];
            const float hh = tmin(.62f, w * .68f / (float)strlen(word) / .86f);
            if (fine) letters(y, word, V(cx + wordWide(word, hh) * .5f, 4.45f - hh * .5f, -6.28f), -EX, hh, .045f, V(.95f, .84f, .55f), true);
        }
        slab(y, -X, X, 0, .3f, -9, -6, OAKEN), m.quad(V(-X, 3.9f, -6), V(X, 3.9f, -6), V(X, 3.2f, -9.4f), V(-X, 3.2f, -9.4f), OAKEN * .85f, UP - EZ), m.quad(V(-X, 3.8f, -6), V(X, 3.8f, -6), V(X, 3.1f, -9.4f), V(-X, 3.1f, -9.4f), OAKEN * .55f, -UP);
        for (int i = 0; i <= n * 2; i++) slab(y, -X + w * .5f * i - .09f, -X + w * .5f * i + .09f, .3f, 3.2f, -9.1f, -8.92f, OAKEN * 1.1f);
        if (fine) for (int i = 0; i < n; i++) if (S(i, 9) < .5f) guard(y, { V(-X + w * i + .5f, 0, -10.2f), V(-X + w * (i + .5f), 0, -10.2f) }, 1, OAKEN); // to tie a horse to
    } else { // the Flatiron Building, 1907, seven floors to a point
        const float K = W;
        const Ring p = { V(-2.2f, 0, -16) * K, V(2.2f, 0, -16) * K, V(9.5f, 0, 14) * K, V(-9.5f, 0, 14) * K };
        const float H = 6 + tmax(1, many) * 3.6f;
        shaft(y, p, 0, 6, 1, 3.2f, B, GLASS, .62f, .5f, .3f, sd), ledge(y, p, 6, 1.04f, .5f, B * 1.1f);
        shaft(y, p, 6.5f, H, many, 2.4f, A, GLASS, .52f, .14f, .16f, sd + 1), ledge(y, p, H, 1.09f, 1.1f, C);
        for (int g = -1; g <= 1; g += 2) turned(m, V(g * 1.6f, H - 1.6f, -16.2f) * 1.0f, -EZ, { { 0, .7f, C }, { .5f, .55f, C }, { .8f, 0, C } }, y.n(8, 4)); // panthers' heads look down from it
        slab(y, -3, 3, H + 1.1f, H + 4, 2, 9, A * .9f);
    }
    wear(m, v[SF_WORN], sd, V(.44f, .38f, .28f));
    if (m.v.empty()) return;
    vec3 lo = V(1e9f, 1e9f, 1e9f), hi = -lo;
    for (const Vtx& t : m.v) lo = V(tmin(lo.x, t.p[0]), tmin(lo.y, t.p[1]), tmin(lo.z, t.p[2])), hi = V(tmax(hi.x, t.p[0]), tmax(hi.y, t.p[1]), tmax(hi.z, t.p[2]));
    // In meters, turned round like all the others, and put down where it was drawn: the middle of the plan stays the middle.
    const float k = v[SF_SIZE];
    vec3 dye = V(1, 1, 1);
    if (sd != 7) { Rng own(sd, 41); dye = V(own(.90f, 1), own(.90f, 1), own(.90f, 1)); }
    for (Vtx t : m.v) {
        t.p[0] = -t.p[0] * k, t.p[1] = (t.p[1] - lo.y) * k, t.p[2] = -t.p[2] * k;
        t.n[0] = (int8_t)-t.n[0], t.n[2] = (int8_t)-t.n[2];
        t.c[0] = (u8)(t.c[0] * dye.x), t.c[1] = (u8)(t.c[1] * dye.y), t.c[2] = (u8)(t.c[2] * dye.z);
        if (t.n[3] < 0) t.n[3] = (int8_t)-clampf(-t.n[3] * k + .5f, 1, 127);
        out.v.push_back(t);
    }
}
