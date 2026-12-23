// growbuild.h - buildings, towers and walls grown from knobs. Included by grow.h, inside its namespace.
// All three are made of walls: a strip with a length, a height and a thickness that is laid along a house, round a tower or along an arc.
// A ruin is the same wall with a ragged height, so whatever can be built can also fall down.
#pragma once

static const vec3 GLASS = { .17f, .22f, .27f }, LAMP = { 1, .78f, .42f }, IVY = { .27f, .40f, .17f };
struct Strip {
    Mold& m;
    bool fine;
    u32 seed;
    std::function<vec3(vec3)> at;                       // along, up, outward: where that is
    std::function<float(int)> top;                      // how high column i still stands. Empty: it is whole
    std::function<vec3(vec3, vec3, int, int)> paint;    // the place, which way it faces, column and row
    float z0 = -.3f, z1 = 0, bs = 1, ch = 1, crest = 1e9f; // inside, outside, size of a stone, where the top gets a lid
    bool stones = false, in = false, bent = false, many = false; // each stone its own color, the inside shows, it goes round a bend

    Strip(Mold& mold, bool f, u32 s) : m(mold), fine(f), seed(s) {}
    void quad(vec3 a, vec3 b, vec3 c, vec3 d, vec3 col, vec3 out) {
        vec3 mid = (a + c) * .5f;
        m.quad(at(a), at(b), at(c), at(d), col, at(mid + out * .05f) - at(mid));
    }
    float still(float s) const { return top ? top((int)floorf(s / bs)) : 1e9f; }
    vec3 shade(float s, float y, float z, vec3 n, int i, int j) const { return paint(at(V(s, y, z)), n, i, j); }
    void face(float a, float b, float y0, float y1, int i, int j) {
        vec3 c = shade((a + b) * .5f, (y0 + y1) * .5f, z1, V(0, 0, 1), i, j);
        quad(V(a, y0, z1), V(b, y0, z1), V(b, y1, z1), V(a, y1, z1), c, V(0, 0, 1));
        if (in) quad(V(a, y0, z0), V(b, y0, z0), V(b, y1, z0), V(a, y1, z0), c * .88f, V(0, 0, -1));
    }
    void side(float s, float y0, float y1, float dir, float inner) {
        if (y1 > y0 + .005f) quad(V(s, y0, inner), V(s, y0, z1), V(s, y1, z1), V(s, y1, inner), shade(s, (y0 + y1) * .5f, z1, V(dir, 0, 0), (int)floorf(s / bs), 3) * .86f, V(dir, 0, 0));
    }
    void lid(float a, float b, float y, int i) { quad(V(a, y, z0), V(b, y, z0), V(b, y, z1), V(a, y, z1), shade((a + b) * .5f, y, (z0 + z1) * .5f, V(0, 1, 0), i, 5) * 1.05f, V(0, 1, 0)); }
    void slab(float s0, float s1, float y0, float y1) {
        if (s1 - s0 < 1e-3f || y1 - y0 < 1e-3f) return;
        if (!stones && !top && !bent) {
            face(s0, s1, y0, y1, 0, 0);
            if (y1 > crest - .001f) lid(s0, s1, y1, 0);
            return;
        }
        for (int i = (int)floorf(s0 / bs + .001f); i * bs < s1 - .001f; i++) {
            float a = tmax(s0, i * bs), b = tmin(s1, (i + 1) * bs), yt = top ? tmin(y1, top(i)) : y1;
            if (yt < y0 + .01f || b - a < 1e-4f) continue;
            if (stones)
                for (int j = (int)floorf(y0 / ch + .001f); j * ch < yt - .001f; j++) face(a, b, tmax(y0, j * ch), tmin(yt, (j + 1) * ch), i, j);
            else face(a, b, y0, yt, i, 0);
            if (yt < y1 - .001f || yt > crest - .001f) lid(a, b, yt, i);
            if (!top) continue;
            if (a <= i * bs + 1e-4f) side(a, tmax(y0, top(i - 1)), yt, -1, z0);
            if (b >= (i + 1) * bs - 1e-4f) side(b, tmax(y0, top(i + 1)), yt, 1, z0);
        }
    }
    // A piece of wall with a hole in it. arch: 0 square, 1 round, 2 pointed. zr: how far in the hole goes
    void hole(float s0, float s1, float y0, float y1, float o0, float o1, float p0, float p1, int arch, float zr) {
        slab(s0, o0, y0, y1);
        slab(o1, s1, y0, y1);
        slab(o0, o1, y0, p0);
        slab(o0, o1, p1, y1);
        float w = (o1 - o0) * .5f, c = (o0 + o1) * .5f, rise = arch ? tmin(w * (arch == 2 ? 1.6f : 1), (p1 - p0) * .9f) : 0;
        auto f = [&](float u) { return p1 - rise + rise * (arch == 1 ? sqrtf(tmax(0.0f, 1 - u * u)) : powf(tmax(0.0f, 1 - fabsf(u)), .55f)); };
        vec3 col = shade(c, p1, z1, V(0, 0, 1), (int)floorf(c / bs), 2);
        int N = arch ? (fine ? (many ? 6 : 8) : many ? 2 : 4) : 0;
        for (int k = 0; k < N; k++) {
            float u0 = -1 + 2.0f * k / N, u1 = -1 + 2.0f * (k + 1) / N, a = c + w * u0, b = c + w * u1, ya = f(u0), yb = f(u1);
            float t = tmin(p1, still((a + b) * .5f)); // a broken arch keeps its lower part
            if (t < p1 - .001f && t < tmax(ya, yb) + .02f) continue;
            quad(V(a, ya, z1), V(b, yb, z1), V(b, t, z1), V(a, t, z1), col, V(0, 0, 1));
            if (in) quad(V(a, ya, z0), V(b, yb, z0), V(b, t, z0), V(a, t, z0), col * .88f, V(0, 0, -1));
            if (t < p1) quad(V(a, t, z0), V(b, t, z0), V(b, t, z1), V(a, t, z1), col * 1.04f, V(0, 1, 0));
            quad(V(a, ya, z1), V(b, yb, z1), V(b, yb, zr), V(a, ya, zr), col * .74f, V(-(u0 + u1) * .5f, -1, 0));
        }
        side(o0, p0, tmin(p1 - rise, still(o0 - .01f)), 1, zr);
        side(o1, p0, tmin(p1 - rise, still(o1 + .01f)), -1, zr);
        if (p0 > y0 + .01f && still(c) > p0) quad(V(o0, p0, zr), V(o1, p0, zr), V(o1, p0, z1), V(o0, p0, z1), col * .95f, V(0, 1, 0));
        if (!arch && still(c) >= p1 - .01f) quad(V(o0, p1, zr), V(o1, p1, zr), V(o1, p1, z1), V(o0, p1, z1), col * .7f, V(0, -1, 0));
    }
    void box(float s0, float s1, float y0, float y1, float b0, float b1, vec3 col, bool back = false) {
        quad(V(s0, y0, b1), V(s1, y0, b1), V(s1, y1, b1), V(s0, y1, b1), col, V(0, 0, 1));
        quad(V(s0, y1, b0), V(s1, y1, b0), V(s1, y1, b1), V(s0, y1, b1), col * 1.06f, V(0, 1, 0));
        quad(V(s0, y0, b0), V(s1, y0, b0), V(s1, y0, b1), V(s0, y0, b1), col * .7f, V(0, -1, 0));
        quad(V(s0, y0, b0), V(s0, y0, b1), V(s0, y1, b1), V(s0, y1, b0), col * .88f, V(-1, 0, 0));
        quad(V(s1, y0, b0), V(s1, y0, b1), V(s1, y1, b1), V(s1, y1, b0), col * .88f, V(1, 0, 0));
        if (back) quad(V(s0, y0, b0), V(s1, y0, b0), V(s1, y1, b0), V(s0, y1, b0), col, V(0, 0, -1));
    }
    void band(float len_, float y0, float y1, float out, vec3 col, bool both) { // a ledge along the whole wall, where the wall still stands
        float step = bent || top ? bs : len_;
        for (float s = 0; s < len_ - .001f; s += step) {
            float e = tmin(len_, s + step);
            if (still((s + e) * .5f) < y1 - .01f) continue;
            box(s, e, y0, y1, z1, z1 + out, col);
            if (both) quad(V(s, y0, z0 - out), V(e, y0, z0 - out), V(e, y1, z0 - out), V(s, y1, z0 - out), col, V(0, 0, -1)), quad(V(s, y1, z0 - out), V(e, y1, z0 - out), V(e, y1, z0), V(s, y1, z0), col, V(0, 1, 0));
        }
    }
    void pane(float o0, float o1, float p0, float p1, int arch, float zr, bool lit, vec3 frame, bool bars) {
        m.glow = lit;
        vec3 col = lit ? LAMP * (.85f + .3f * spot((int)(o0 * 9), (int)(p0 * 9), 1, seed)) : GLASS * (.8f + .5f * spot((int)(o0 * 9), (int)(p0 * 9), 2, seed));
        quad(V(o0, p0, zr), V(o1, p0, zr), V(o1, p1, zr), V(o0, p1, zr), col, V(0, 0, 1));
        m.glow = false;
        if (!bars) return;
        float t = tmin(.06f, (o1 - o0) * .06f), c = (o0 + o1) * .5f, y = lerpf(p0, p1, arch ? .5f : .6f), z = zr + .03f;
        quad(V(c - t, p0, z), V(c + t, p0, z), V(c + t, p1, z), V(c - t, p1, z), frame, V(0, 0, 1));
        quad(V(o0, y - t, z), V(o1, y - t, z), V(o1, y + t, z), V(o0, y + t, z), frame, V(0, 0, 1));
    }
};
// How high a column of a ruin stands when there are openings: what is over one only stays up while both sides of it do
static float propped(const std::function<float(int)>& raw, int i, float bs, float cell, float half) {
    float x = (i + .5f) * bs, c = (floorf(x / cell) + .5f) * cell;
    int a = (int)floorf((c - half) / bs + .001f), b = (int)floorf((c + half) / bs - .001f);
    return i > a && i < b ? tmin(raw(i), tmin(raw(a), raw(b))) : raw(i);
}
static void chunk(Mold& m, vec3 p, vec3 h, Rng& r, vec3 col) { // a block that fell down
    float a = r(0, 2 * PI), b = r(-.5f, .5f);
    vec3 x = round_(a), z = norm(V(-x.z, b, x.x)), y = cross(z, x);
    if (y.y < 0) y = -y;
    static const int F[6][4] = { { 0, 2, 6, 4 }, { 1, 3, 7, 5 }, { 0, 1, 5, 4 }, { 2, 3, 7, 6 }, { 0, 1, 3, 2 }, { 4, 5, 7, 6 } };
    vec3 c[8];
    for (int i = 0; i < 8; i++) c[i] = p + x * (i & 1 ? h.x : -h.x) + y * (i & 2 ? h.y : -h.y) + z * (i & 4 ? h.z : -h.z);
    for (auto& f : F) m.quad(c[f[0]], c[f[1]], c[f[2]], c[f[3]], col, (c[f[0]] + c[f[2]]) * .5f - p);
}
static vec3 overgrow(vec3 col, vec3 p, vec3 n, float much, float high, u32 seed) { // climbs up from the ground, and grows on what is level
    if (much <= 0) return col;
    float t = clampf(p.y / tmax(high, .1f), 0, 1), k = noise(p * .45f, seed + 21) * .65f + noise(p * 1.6f, seed + 22) * .35f;
    if (k + (n.y > .5f ? .25f : 0) < 1.05f - much * .75f + t * (.45f - much * .35f)) return col;
    return IVY * (.75f + .6f * noise(p * 3, seed + 23));
}

// ---- houses, from a hut to a tower block
static const char* const ROOFS[] = { "flat", "gable", "four slopes", "one on every floor" };
static const char* const ARCHES[] = { "square", "round arch", "pointed arch" };
static const char* const TRIMS[] = { "plain", "timber frame", "ledges", "balconies" };
static const Knob HOUSE[] = {
    { "width, m", 2, 50, .1f, 0, 0 },
    { "depth, m", 2, 40, .1f, 0, 0 },
    { "floors", 1, 30, 1, 0, 0 },
    { "floor height, m", 2, 6, .05f, 0, 0 },
    { "each floor narrower", 0, .3f, .005f, 0, 0 },
    { "side wing", 0, 1, .01f, 0, 0 },
    { "on stilts, m", 0, 6, .1f, 0, 0 },
    { "crooked", 0, 1, .01f, 0, 0 },
    { "roof", 0, 3, 1, "roof", ROOFS },
    { "steepness", 0, 2.5f, .01f, 0, 0 },
    { "overhang, m", 0, 2, .01f, 0, 0 },
    { "swings up at the edge", -1, 1, .01f, 0, 0 },
    { "chimneys", 0, 4, 1, 0, 0 },
    { "one every, m", 1.2f, 6, .05f, "windows", 0 },
    { "size", 0, 1, .01f, 0, 0 },
    { "shape", 0, 2, 1, 0, ARCHES },
    { "lit", 0, 1, .01f, 0, 0 },
    { "walls", 0, 3, 1, "around it", TRIMS },
    { "broken", 0, 1, .01f, 0, 0 },
    { "overgrown", 0, 1, .01f, 0, 0 },
};
struct House {
    const Made& q;
    Mold& m;
    bool fine;
    Rng r;
    float base, all, phase; // where the lowest floor lies, how high the walls go
    House(const Made& a, Mold& b, bool f) : q(a), m(b), fine(f), r(a.seed) {
        base = q.v[6];
        all = base + q.v[2] * q.v[3];
        phase = r(0, 6);
    }
    vec3 sway(float y) const {
        float t = y / all, k = q.v[7] * tmin(all, 14.0f);
        return V(k * .10f * (sinf(t * 2.6f + phase) - sinf(phase)), 0, k * .07f * (sinf(t * 3.4f + phase * 2) - sinf(phase * 2)));
    }
    vec3 bend(vec3 p) const { // crooked: straight within a floor, or the pieces of a wall would not meet
        if (q.v[7] <= 0) return p;
        float f = (p.y - base) / q.v[3], i = floorf(f);
        vec3 s = mix(sway(base + i * q.v[3]), sway(base + (i + 1) * q.v[3]), f - i);
        return V(p.x + s.x, p.y + q.v[7] * .05f * p.x * p.y / all, p.z + s.z);
    }
    void quad(vec3 a, vec3 b, vec3 c, vec3 d, vec3 col, vec3 out) { m.quad(bend(a), bend(b), bend(c), bend(d), col, out); }
    void box(vec3 a, vec3 b, vec3 col) {
        vec3 mid = (a + b) * .5f;
        auto P = [&](int i) { return V(i & 1 ? b.x : a.x, i & 2 ? b.y : a.y, i & 4 ? b.z : a.z); };
        static const int F[6][4] = { { 0, 2, 6, 4 }, { 1, 3, 7, 5 }, { 0, 1, 5, 4 }, { 2, 3, 7, 6 }, { 0, 1, 3, 2 }, { 4, 5, 7, 6 } };
        for (auto& f : F) quad(P(f[0]), P(f[1]), P(f[2]), P(f[3]), col, (P(f[0]) + P(f[2])) * .5f - mid);
    }
    float pane(float cell) const { // how wide a window is
        float k = q.v[14];
        return tmin(cell * lerpf(.22f, .88f, k), tmax(tmax(2.6f * k, .5f), cell * .8f * k * k));
    }
    // Rings of a roof from the eaves up. upTo: only as far as this half depth, for the roofs between floors
    void roof(vec3 c, float hw, float hd, bool hip, float upTo) {
        const float* v = q.v;
        bool swap = hd > hw;
        float a = swap ? hd : hw, b = swap ? hw : hd, ov = v[10], pitch = tmax(v[9], .02f), full = (b + ov) * pitch, tb = ov / (b + ov), curl = v[11] * .75f;
        auto W = [&](float x, float y, float z) { return swap ? V(c.x + z, y, c.z + x) : V(c.x + x, y, c.z + z); };
        auto prof = [&](float t) { return t + curl * (t * t - t); };
        float y0 = c.y - full * prof(tb), end = upTo < 0 ? 1 : clampf(1 - upTo / (b + ov), .02f, 1), side = a + (hip ? ov : ov * .6f);
        int rows = fine ? tmax(3, tmin(12, (int)((b + ov) * end * sqrtf(1 + pitch * pitch) / .55f))) : curl != 0 ? 3 : 2;
        int cols = fine ? tmax(1, tmin(14, (int)(a * 2 / 1.3f))) : 1;
        for (int i = 0; i < rows; i++) {
            float t0 = end * i / rows, t1 = end * (i + 1) / rows, ya = y0 + full * prof(t0) + (fine && i ? .05f : 0), yb = y0 + full * prof(t1), za = (b + ov) * (1 - t0), zb = (b + ov) * (1 - t1);
            float xa = hip ? side - (b + ov) * t0 : side, xb = hip ? side - (b + ov) * t1 : side;
            for (int g = -1; g <= 1; g += 2) {
                for (int k = 0; k < cols; k++) {
                    float k0 = -1 + 2.0f * k / cols, k1 = -1 + 2.0f * (k + 1) / cols;
                    vec3 col = q.c[1] * (.86f + .24f * spot(i * 2 + (g > 0), k, 1, q.seed));
                    col = overgrow(col, W(xa * k0, ya, za * g), V(0, 1, 0), v[19] * .75f, 1e3f, q.seed);
                    quad(W(xa * k0, ya, za * g), W(xa * k1, ya, za * g), W(xb * k1, yb, zb * g), W(xb * k0, yb, zb * g), col, W(0, 1, (float)g * pitch) - W(0, 0, 0));
                }
                if (fine && i) { // the edge of a row, which lies on the one below
                    quad(W(-xa, ya, za * g), W(xa, ya, za * g), W(xa, ya - .06f, za * g), W(-xa, ya - .06f, za * g), q.c[1] * .7f, W(0, 0, (float)g) - W(0, 0, 0));
                    if (hip) quad(W(xa * g, ya, -za), W(xa * g, ya, za), W(xa * g, ya - .06f, za), W(xa * g, ya - .06f, -za), q.c[1] * .7f, W((float)g, 0, 0) - W(0, 0, 0));
                }
                if (hip) quad(W(xa * g, ya, -za), W(xa * g, ya, za), W(xb * g, yb, zb), W(xb * g, yb, -zb), q.c[1] * (.84f + .24f * spot(i, g + 5, 2, q.seed)), W((float)g * pitch, 1, 0) - W(0, 0, 0));
                else {
                    float wa = tmin(za, b), wb = tmin(zb, b);
                    if (zb < b) quad(W(a * g, tmin(ya, y0 + full * prof(tmax(t0, tb))), -wa), W(a * g, tmin(ya, y0 + full * prof(tmax(t0, tb))), wa), W(a * g, yb, wb), W(a * g, yb, -wb), q.c[0] * .97f, W((float)g, 0, 0) - W(0, 0, 0));
                    for (int s = -1; s <= 1; s += 2) quad(W(side * g, ya, za * s), W(side * g, yb, zb * s), W(side * g, yb - .22f, zb * s), W(side * g, ya - .22f, za * s), q.c[2], W((float)g, 0, 0) - W(0, 0, 0));
                }
            }
        }
        float ya = y0 + full * prof(0); // the edge of the eaves
        for (int g = -1; g <= 1; g += 2) {
            quad(W(-side, ya, (b + ov) * g), W(side, ya, (b + ov) * g), W(side, ya - .2f, (b + ov) * g), W(-side, ya - .2f, (b + ov) * g), q.c[2], W(0, 0, (float)g) - W(0, 0, 0));
            if (hip) quad(W(side * g, ya, -(b + ov)), W(side * g, ya, b + ov), W(side * g, ya - .2f, b + ov), W(side * g, ya - .2f, -(b + ov)), q.c[2], W((float)g, 0, 0) - W(0, 0, 0));
        }
        if (!hip && fine && v[14] > .1f && full > 2.2f) // a window under the roof
            for (int g = -1; g <= 1; g += 2) {
                float s = tmin(b * .22f, .55f), y = c.y + b * pitch * .22f, x = (a + .04f) * g;
                quad(W(x, y, -s * 1.2f), W(x, y, s * 1.2f), W(x, y + s * 2.3f, s * 1.2f), W(x, y + s * 2.3f, -s * 1.2f), q.c[2], W((float)g, 0, 0) - W(0, 0, 0));
                quad(W(x * 1.002f, y + s * .15f, -s), W(x * 1.002f, y + s * .15f, s), W(x * 1.002f, y + s * 2.1f, s), W(x * 1.002f, y + s * 2.1f, -s), GLASS, W((float)g, 0, 0) - W(0, 0, 0));
            }
    }
    void block(float cx, float cz, float hw, float hd, int floors, bool main) {
        const float* v = q.v;
        const float fh = v[3], thick = .3f, H = base + floors * fh, broken = v[18];
        const bool ruin = broken > .02f, each = v[8] > 2.5f;
        const int trim = (int)(v[17] + .5f), arch = (int)(v[15] + .5f);
        float per = 4 * (hw + hd), gap = tmax(v[13], per * floors / (fine ? 250.0f : 80.0f));
        for (int fl = 0; fl < floors; fl++) {
            float k = powf(1 - v[4], (float)fl), w = tmax(hw * k, .6f), d = tmax(hd * k, .6f), y0 = base + fl * fh, y1 = y0 + fh, k1 = powf(1 - v[4], fl + 1.0f);
            for (int f = 0; f < 4; f++) {
                float L = f & 1 ? 2 * d : 2 * w;
                Strip s(m, fine, q.seed + fl * 4 + f);
                vec3 o = f == 0 ? V(cx - w, 0, cz + d) : f == 1 ? V(cx + w, 0, cz + d) : f == 2 ? V(cx + w, 0, cz - d) : V(cx - w, 0, cz - d);
                vec3 x = f == 0 ? V(1, 0, 0) : f == 1 ? V(0, 0, -1) : f == 2 ? V(-1, 0, 0) : V(0, 0, 1), z = f == 0 ? V(0, 0, 1) : f == 1 ? V(1, 0, 0) : f == 2 ? V(0, 0, -1) : V(-1, 0, 0);
                auto flat = [=](vec3 p) { return o + x * p.x + UP * p.y + z * p.z; };
                s.at = [=](vec3 p) { return bend(flat(p)); };
                int n = tmax(1, (int)(L / gap + .5f));
                float cell = L / n;
                s.z0 = -thick;
                s.in = ruin;
                s.crest = ruin && fl == floors - 1 ? y1 : 1e9f;
                if (ruin) {
                    int parts = tmax(1, (int)(L / (fine ? tmax(.55f, per * H / 1500) : tmax(1.6f, per * H / 260)) + .5f));
                    s.bs = L / parts;
                    float ch = fine ? .4f : .8f, bs = s.bs;
                    std::function<float(int)> raw = [=](int i) {
                        vec3 p = flat(V(clampf((i + .5f) * bs, 0, L), 0, 0));
                        float e = noise(V(p.x, 0, p.z) * (2.1f / tmax(3.0f, hw)) + V(q.seed % 97 + .5f, 0, 0), q.seed + 31) * .75f + noise(V(p.x, 0, p.z) * .9f, q.seed + 32) * .25f;
                        return tmax(base + ch, floorf((base + (H - base) * (1 - broken * 1.3f * clampf(e * 1.5f - .15f, 0, 1))) / ch) * ch);
                    };
                    float half = pane(cell) * .5f;
                    s.top = [=](int i) { return propped(raw, i, bs, cell, half); };
                }
                s.paint = [=](vec3 p, vec3 nn, int i, int j) {
                    float dirt = ruin ? .84f + .24f * noise(p * .8f, q.seed + 5) : 1;
                    return overgrow(q.c[0] * ((.95f + .07f * spot(f, fl, i, q.seed)) * dirt), p, nn, v[19], all, q.seed);
                };
                if (fl == 0) { // it goes on into the ground, or ends at the floor of a hut on stilts
                    float dp = base > .1f ? tmin(.35f, base) : tmin(1.0f, H * .12f), b0 = base > .1f ? base - dp : -dp, out = base > .1f ? .25f : .08f;
                    s.quad(V(-out, b0, out), V(L + out, b0, out), V(L + out, base + .12f, out), V(-out, base + .12f, out), (base > .1f ? q.c[2] : q.c[0] * .62f), V(0, 0, 1));
                    s.quad(V(-out, base + .12f, out), V(L + out, base + .12f, out), V(L, base + .12f, 0), V(0, base + .12f, 0), (base > .1f ? q.c[2] : q.c[0] * .7f), V(0, 1, 0));
                }
                for (int i = 0; i < n; i++) {
                    float a = i * cell, b = a + cell, mid = (a + b) * .5f;
                    bool door = main && fl == 0 && f == 0 && i == n / 2, none = v[14] < .02f || spot(i, fl * 5 + f, 7, q.seed) < .07f;
                    if (!door && none) {
                        s.slab(a, b, y0, y1);
                        if (trim == 1 && fine && !ruin) { // a slanting beam where there is no window
                            float t = .09f, up = spot(i, fl, 3, q.seed) < .5f ? 1.0f : 0.0f;
                            s.quad(V(a, lerpf(y1, y0, up) - t, .05f), V(b, lerpf(y0, y1, up) - t, .05f), V(b, lerpf(y0, y1, up) + t, .05f), V(a, lerpf(y1, y0, up) + t, .05f), q.c[2], V(0, 0, 1));
                        }
                        continue;
                    }
                    float ow = door ? tmin(1.25f, cell * .7f) : pane(cell), p0 = door ? y0 : y0 + fh * lerpf(.38f, .14f, v[14]), p1 = door ? y0 + tmin(2.3f, fh * .86f) : y0 + fh * lerpf(.68f, .88f, v[14]);
                    float o0 = mid - ow * .5f, o1 = mid + ow * .5f;
                    bool lit = !door && spot(i, fl * 7 + f, 11, q.seed) < v[16], hollow = ruin && spot(i, fl * 3 + f, 13, q.seed) < broken * 3;
                    if (!fine && !ruin) { // from afar a window is a dark patch
                        s.slab(a, b, y0, y1);
                        m.glow = lit;
                        s.quad(V(o0, p0, .04f), V(o1, p0, .04f), V(o1, p1, .04f), V(o0, p1, .04f), door ? q.c[2] * .7f : lit ? LAMP : GLASS, V(0, 0, 1));
                        m.glow = false;
                        continue;
                    }
                    float zr = hollow ? -thick : -.18f;
                    s.hole(a, b, y0, y1, o0, o1, p0, p1, arch, zr);
                    if (!hollow && s.still(mid) >= p1) {
                        if (door) s.quad(V(o0, p0, zr), V(o1, p0, zr), V(o1, p1, zr), V(o0, p1, zr), q.c[2] * .72f, V(0, 0, 1));
                        else s.pane(o0, o1, p0, p1, arch, zr, lit, q.c[2], fine);
                    }
                    if (ruin || !fine) continue;
                    if (!door) s.box(o0 - .1f, o1 + .1f, p0 - .1f, p0, 0, .12f, q.c[2]);
                    if (!arch) s.box(o0 - .1f, o1 + .1f, p1, p1 + .12f, 0, .07f, q.c[2]);
                    if (door && base < .1f) s.box(o0 - .3f, o1 + .3f, -.1f, .13f, .05f, .8f, q.c[0] * .7f);
                    if (trim == 3 && fl > 0 && !door && f == 0) {
                        s.box(o0 - .35f, o1 + .35f, y0 - .08f, y0 + .08f, 0, 1.1f, q.c[0] * .9f);
                        s.box(o0 - .35f, o1 + .35f, y0 + .95f, y0 + 1.03f, 1.02f, 1.1f, q.c[2]);
                        for (int g = 0; g < 5; g++) {
                            float gx = lerpf(o0 - .33f, o1 + .29f, g / 4.0f);
                            s.quad(V(gx, y0, 1.06f), V(gx + .05f, y0, 1.06f), V(gx + .05f, y0 + .98f, 1.06f), V(gx, y0 + .98f, 1.06f), q.c[2], V(0, 0, 1));
                        }
                    }
                }
                if (ruin && f % 2 == 0) s.side(0, tmax(y0, base), tmin(y1, s.top(0)), -1, -thick), s.side(L, y0, tmin(y1, s.top((int)(L / s.bs - .5f))), 1, -thick);
                if (ruin) continue;
                if (trim == 1) {
                    for (int i = 0; i <= n && fine; i++) s.box(tmax(0.0f, i * cell - .09f), tmin(L, i * cell + .09f), y0, y1, 0, .06f, q.c[2]);
                    s.box(-.06f, L + .06f, y1 - .2f, y1, 0, .08f, q.c[2]);
                } else if (trim >= 2 && (fine || fl == floors - 1))
                    s.box(-.14f, L + .14f, y1 - .22f, y1, 0, .16f, q.c[2]);
            }
            if (fl == 0 && ruin) quad(V(cx - w, base + .06f, cz - d), V(cx + w, base + .06f, cz - d), V(cx + w, base + .06f, cz + d), V(cx - w, base + .06f, cz + d), overgrow(q.c[0] * .6f, V(cx, 0, cz), UP, v[19], all, q.seed), UP);
            if (ruin) continue;
            if (fl < floors - 1) {
                if (each) roof(V(cx, y1, cz), w, d, true, tmin(hw, hd) * k1);
                else if (v[4] > .001f) quad(V(cx - w, y1, cz - d), V(cx + w, y1, cz - d), V(cx + w, y1, cz + d), V(cx - w, y1, cz + d), q.c[1] * .9f, UP);
                continue;
            }
            int kind = (int)(v[8] + .5f);
            if (kind) {
                roof(V(cx, y1, cz), w, d, kind >= 2, -1);
                continue;
            }
            float lip = tmin(1.2f, .15f + v[9] * .5f), o = tmin(v[10], .6f); // a flat one, with a rim
            quad(V(cx - w - o, y1, cz - d - o), V(cx + w + o, y1, cz - d - o), V(cx + w + o, y1, cz + d + o), V(cx - w - o, y1, cz + d + o), q.c[1], UP);
            for (int f = 0; f < 4; f++) {
                float t = .22f, X = w + o, Z = d + o;
                vec3 a = f == 0 ? V(-X, 0, Z - t) : f == 1 ? V(X - t, 0, -Z + t) : f == 2 ? V(-X, 0, -Z) : V(-X, 0, -Z + t), b = f == 0 ? V(X, 0, Z) : f == 1 ? V(X, 0, Z - t) : f == 2 ? V(X, 0, -Z + t) : V(-X + t, 0, Z - t);
                box(V(cx + a.x, y1 - (o > .02f ? .15f : 0), cz + a.z), V(cx + b.x, y1 + lip, cz + b.z), q.c[2]);
            }
            for (int i = 0; i < (floors > 2 && w > 2.5f && d > 2.5f ? 3 : 0); i++) { // machines
                float sx = r(.5f, 1.3f), sz = r(.5f, 1.3f), px = r(-1, 1) * (w - 1.8f), pz = r(-1, 1) * (d - 1.8f), h = r(.7f, i ? 1.6f : 2.8f);
                box(V(cx + px - sx, y1, cz + pz - sz), V(cx + px + sx, y1 + h, cz + pz + sz), q.c[0] * r(.65f, .85f));
            }
        }
    }
};
static void house(const Made& q, Mold& m, bool fine) {
    const float* v = q.v;
    House h(q, m, fine);
    const float hw = v[0] * .5f, hd = v[1] * .5f;
    const int floors = (int)v[2];
    h.block(0, 0, hw, hd, floors, true);
    if (v[5] > .02f) { // the wing stands across the main house, in front of one half of it
        float w = tmin(hw * .46f, hd * .95f), l = (.35f + v[5] * 1.4f) * hd;
        h.block(hw - w - .02f, hd + l - .3f, w, l, tmax(1, floors - (floors > 1)), false);
    }
    if (v[6] > .1f) {
        int nx = tmax(2, tmin(6, (int)(v[0] / 2.4f) + 1)), nz = tmax(2, tmin(5, (int)(v[1] / 2.4f) + 1));
        float R = tmin(.18f, v[0] * .03f), dp = tmin(1.0f, h.all * .12f);
        for (int i = 0; i < nx; i++)
            for (int j = 0; j < nz; j++) {
                vec3 a = V(lerpf(-hw + R, hw - R, i / (nx - 1.0f)), 0, lerpf(-hd + R, hd - R, j / (nz - 1.0f)));
                m.tube(h.bend(a - UP * dp), h.bend(a + UP * v[6]), R * 1.15f, R, fine ? 6 : 3, q.c[2] * h.r(.8f, 1), false);
                if (i + 1 < nx && (j == 0 || j == nz - 1) && fine) m.tube(h.bend(a + UP * (v[6] * .15f)), h.bend(V(lerpf(-hw + R, hw - R, (i + 1) / (nx - 1.0f)), v[6] * .85f, a.z)), R * .45f, R * .45f, 4, q.c[2] * .8f, false);
            }
        int steps = tmin(26, (int)(v[6] / .24f));
        for (int i = 0; i < steps && fine; i++) {
            float y = v[6] - (i + 1) * v[6] / (steps + 1), z = hd + .2f + i * .24f;
            h.box(V(-.6f, y - .05f, z), V(.6f, y + .05f, z + .28f), q.c[2]);
        }
    }
    float up = v[8] > .5f ? tmin(hw, hd) * v[9] : 1;
    for (int i = 0; i < (int)v[12] && v[18] < .3f; i++) {
        float x = (i & 1 ? .55f : -.55f) * hw * (i > 1 ? .3f : 1) * powf(1 - v[4], floors - 1.0f), z = (i > 1 ? -.45f : .12f) * hd * powf(1 - v[4], floors - 1.0f), s = .38f, y = v[18] > .02f ? h.all + .4f : h.all + up + .7f + .25f * (i % 3);
        h.box(V(x - s, v[18] > .02f ? v[6] : h.all - .2f, z - s), V(x + s, y, z + s), q.c[0] * .72f);
        h.box(V(x - s * 1.2f, y, z - s * 1.2f), V(x + s * 1.2f, y + .16f, z + s * 1.2f), q.c[2]);
    }
    int fell = (int)(v[18] * (fine ? 34 : 9));
    for (int i = 0; i < fell; i++) {
        float a = h.r(0, 2 * PI), k = h.r(.5f, 1.35f), s = h.r(.12f, .42f);
        chunk(m, V(cosf(a) * hw * k * 1.1f, s * .35f, sinf(a) * hd * k * 1.1f), V(s * h.r(.8f, 1.6f), s * .6f, s), h.r, overgrow(q.c[0] * h.r(.7f, .95f), V((float)i, 0, 0), UP, v[19] * .7f, 1, q.seed));
    }
    if (fine)
        for (int i = 0; i < (int)(v[19] * 22); i++) { // bushes along the walls
            float a = h.r(0, 2 * PI), c = cosf(a), s = sinf(a), k = 1 / tmax(fabsf(c), fabsf(s)), R = h.r(.3f, .8f);
            m.ball(V(c * k * (hw + .2f), v[6] > .1f ? 0 : R * .3f, s * k * (hd + .2f)), V(R, R * h.r(.7f, 1.2f), R), 6, 4, IVY * h.r(.8f, 1.25f), .3f, q.seed + i);
        }
}

// ---- towers
static const char* const CROWN[] = { "nothing", "battlements", "pointed roof", "dome", "onion", "lantern" };
static const char* const STRIPES[] = { "none", "rings", "spiral" };
static const Knob TOWER[] = {
    { "height, m", 3, 90, .1f, 0, 0 },
    { "width, m", 1, 24, .1f, 0, 0 },
    { "sides", 3, 28, 1, 0, 0 },
    { "narrower on top", -.3f, .85f, .01f, 0, 0 },
    { "wide foot", 0, 1, .01f, 0, 0 },
    { "lean", 0, .4f, .005f, 0, 0 },
    { "twisted", 0, 2, .01f, 0, 0 },
    { "on top", 0, 5, 1, "top", CROWN },
    { "sticks out", 0, 1, .01f, 0, 0 },
    { "roof height", .2f, 4, .01f, 0, 0 },
    { "rows", 0, 16, 1, "windows", 0 },
    { "in each row", 1, 12, 1, 0, 0 },
    { "size", .1f, 1, .01f, 0, 0 },
    { "shape", 0, 2, 1, 0, ARCHES },
    { "lit", 0, 1, .01f, 0, 0 },
    { "stripes", 0, 2, 1, "stone", STRIPES },
    { "rough stones", 0, 1, .01f, 0, 0 },
    { "broken", 0, 1, .01f, 0, 0 },
    { "overgrown", 0, 1, .01f, 0, 0 },
};
static void tower(const Made& q, Mold& m, bool fine) {
    const float* v = q.v;
    Rng r(q.seed);
    const float H = v[0], R0 = v[1] * .5f, P = 2 * PI * R0, broken = v[17];
    const int sides = fine ? (int)v[2] : tmin(10, (int)v[2]), crown = (int)(v[7] + .5f), rows = (int)v[10], round1 = (int)v[11];
    const bool ruin = broken > .02f;
    auto wide = [&](float y) { float t = clampf(y / H, 0, 1); return R0 * tmax(.12f, 1 - v[3] * t + v[4] * .8f * powf(1 - t, 5)); };
    auto axis = [&](float y) { return V(v[5] * y, y, v[5] * y * .3f); };
    auto rim = [&](float k, float rad, float y) { // k counts sides. Between two corners the wall is straight
        float i = floorf(k), tw = v[6] * y / H;
        return axis(y) + mix(round_(i * 2 * PI / sides + tw), round_((i + 1) * 2 * PI / sides + tw), k - i) * rad;
    };
    Strip s(m, fine, q.seed);
    s.at = [&](vec3 p) { return rim(p.x / P * sides, wide(p.y) + p.z, p.y); };
    int per = tmax(1, (int)(P / sides / tmax(fine ? .7f : 3.0f, sqrtf(P * H / (fine ? 700.0f : 130.0f))) + .5f));
    s.bs = P / sides / per;
    int courses = tmax(3, (int)(H / tmax(fine ? .5f : 2.0f, sqrtf(P * H / (fine ? 1100.0f : 120.0f)))));
    s.ch = H / courses;
    s.stones = s.bent = true;
    s.z0 = -tmin(R0 * .35f, .9f);
    s.in = ruin;
    s.crest = H;
    const int cols = sides * per;
    std::function<float(int)> raw = [&](int i) {
        vec3 d = round_(2 * PI * ((i % cols + cols) % cols) / cols);
        float e = .5f + .5f * d.x * .9f + (noise(d * 2.2f + V(5, 5, 5), q.seed + 3) - .5f) * .7f; // it broke off to one side
        return tmax(s.ch, floorf(H * (1 - broken * .95f * clampf(e, 0, 1)) / s.ch) * s.ch);
    };
    const float gap = P / round1, open = tmin(gap * .75f, tmin(2.4f, R0 * .9f) * v[12]);
    if (ruin) s.top = [&](int i) { return rows ? propped(raw, i, s.bs, gap, open * .5f) : raw(i); };
    auto stripe = [&](float y, float along) {
        int kind = (int)(v[15] + .5f);
        return kind == 1 ? ((int)floorf(y / H * 7) & 1) != 0 : kind == 2 ? ((int)floorf(y / H * 5 + along / P * 2 + 8) & 1) != 0 : false;
    };
    s.paint = [&](vec3 p, vec3 n, int i, int j) {
        vec3 c = stripe((j + .5f) * s.ch, i * s.bs) ? q.c[2] : q.c[0];
        c = c * (1 - v[16] * .20f + v[16] * .40f * spot((((i % cols + cols) % cols) + (j & 1)) / 2, j, 4, q.seed));
        return overgrow(c, p, n, v[18], H, q.seed);
    };
    const float dp = tmin(1.2f, H * .1f);
    for (int i = 0; i < sides; i++) m.quad(rim((float)i, wide(0) * 1.03f, -dp), rim(i + 1.0f, wide(0) * 1.03f, -dp), rim(i + 1.0f, wide(0) * 1.03f, .2f), rim((float)i, wide(0) * 1.03f, .2f), q.c[0] * .7f, rim(i + .5f, 1, 0));
    int bands = tmax(1, rows);
    for (int k = 0; k < bands; k++) {
        float y0 = H * k / bands, y1 = H * (k + 1) / bands, tall = y1 - y0;
        if (!rows) {
            s.slab(0, P, y0, y1);
            continue;
        }
        float cell = gap, w = open, h = tmin(tall * .7f, w * 2.4f);
        for (int i = 0; i < round1; i++) {
            float c = (i + .5f) * cell, p0 = y0 + (tall - h) * .5f;
            bool door = !k && !i;
            float dw = door ? tmin(tmin(1.4f, cell * .8f), R0) : w, dh = door ? tmin(2.4f, tall * .85f) : h, p = door ? tmin(.2f, tall * .05f) : p0;
            float zr = tmax(s.z0, -.35f);
            bool lit = spot(i, k, 11, q.seed) < v[14];
            s.hole(i * cell, (i + 1) * cell, y0, y1, c - dw * .5f, c + dw * .5f, p, p + dh, (int)(v[13] + .5f), ruin ? s.z0 : zr);
            if (!ruin) s.pane(c - dw * .5f, c + dw * .5f, p, p + dh, 0, zr, lit && !door, q.c[2], false);
        }
    }
    auto lathe = [&](float ra, float rb, float ya, float yb, vec3 col) {
        for (int i = 0; i < sides; i++) m.quad(rim((float)i, ra, ya), rim(i + 1.0f, ra, ya), rim(i + 1.0f, rb, yb), rim((float)i, rb, yb), col * (.94f + .1f * spot(i, (int)(ya * 5), 8, q.seed)), rim(i + .5f, 1, 0) + UP * ((ra - rb) / tmax(yb - ya, .01f)));
    };
    auto disc = [&](float rad, float y, vec3 col, vec3 out) {
        for (int i = 0; i < sides; i++) m.tri(axis(y), rim((float)i, rad, y), rim(i + 1.0f, rad, y), col, out);
    };
    if (ruin) {
        disc(wide(0) * .95f, .05f, q.c[0] * .5f, UP);
        int fell = (int)(broken * (fine ? 46 : 10));
        for (int i = 0; i < fell; i++) {
            float a = r(-1.3f, 1.3f) + (i % 3 ? 0 : r(0, 6)), d = wide(0) * r(.9f, 2.3f), b = r(.16f, .5f) * tmin(1.3f, .4f + R0 * .2f);
            chunk(m, V(cosf(a) * d, b * .3f, sinf(a) * d), V(b * r(.8f, 1.6f), b * .65f, b), r, overgrow(q.c[0] * r(.75f, 1), V((float)i, 0, 3), UP, v[18] * .7f, 1, q.seed));
        }
    } else {
        const float top = wide(H), R = top * (1 + v[8] * .5f), rh = top * 2 * v[9];
        if (v[8] > .01f) { // what sticks out rests on a slope
            lathe(top, R, H - (R - top) * 1.3f, H, q.c[0] * .86f);
            disc(R, H, q.c[0] * .75f, -UP);
        }
        float y = H;
        if (crown <= 1) disc(R, H + .02f, q.c[0] * .8f, UP);
        if (crown == 1 || crown == 5) {
            float ph = tmin(.95f, .3f + R * .2f), t = tmin(.4f, R * .2f);
            lathe(R, R, H, H + ph, q.c[0]);
            for (int i = 0; i < sides; i++) m.quad(rim((float)i, R - t, H), rim(i + 1.0f, R - t, H), rim(i + 1.0f, R - t, H + ph), rim((float)i, R - t, H + ph), q.c[0] * .85f, -rim(i + .5f, 1, 0)), m.quad(rim((float)i, R - t, H + ph), rim(i + 1.0f, R - t, H + ph), rim(i + 1.0f, R, H + ph), rim((float)i, R, H + ph), q.c[0] * 1.05f, UP);
            disc(R, H + .02f, q.c[0] * .8f, UP);
            if (crown == 1) {
                int n = tmax(4, tmin(24, (int)(2 * PI * R / 1.7f)));
                for (int i = 0; i < n; i++) {
                    float k0 = i * (float)sides / n, k1 = (i + .55f) * sides / n, a = H + ph, b = a + ph * .8f;
                    vec3 A[4] = { rim(k0, R, a), rim(k1, R, a), rim(k1, R - t, a), rim(k0, R - t, a) }, u = UP * (b - a), mid = (A[0] + A[2]) * .5f;
                    vec3 c = q.c[0] * (.92f + .14f * spot(i, 3, 3, q.seed));
                    for (int e = 0; e < 4; e++) m.quad(A[e], A[(e + 1) % 4], A[(e + 1) % 4] + u, A[e] + u, c, (A[e] + A[(e + 1) % 4]) * .5f - mid);
                    m.quad(A[0] + u, A[1] + u, A[2] + u, A[3] + u, c * 1.06f, UP);
                }
            } else { // the lamp of a lighthouse
                float lr = R * .52f, lh = top * 1.5f;
                m.glow = true;
                lathe(lr * .8f, lr * .8f, H, H + lh, LAMP);
                m.glow = false;
                for (int i = 0; i < sides; i += tmax(1, sides / 8)) m.tube(rim((float)i, lr, H), rim((float)i, lr, H + lh), top * .03f, top * .03f, 4, q.c[1], false);
                y = H + lh;
            }
        }
        float rr = crown == 5 ? R * .68f : R * 1.12f, hh = crown == 5 ? rh * .5f : rh;
        int steps = fine ? 9 : 4;
        if (crown == 2 || crown == 5)
            for (int i = 0; i < steps; i++) {
                float a = i / (float)steps, b = (i + 1) / (float)steps;
                auto w = [&](float t) { return rr * (1 - t) * (1 - .28f * sinf(PI * t)); };
                lathe(w(a) * (i ? 1.03f : 1), w(b), y + hh * a, y + hh * b, q.c[1] * (i & 1 ? .93f : 1.03f));
            }
        if (crown == 2) disc(rr, H, q.c[1] * .6f, -UP);
        if (crown == 3 || crown == 4)
            for (int i = 0; i < steps; i++) {
                auto w = [&](float t) { return crown == 3 ? R * sqrtf(tmax(0.0f, 1 - t * t)) : R * (t < .4f ? lerpf(.92f, 1.32f, sinf(t / .4f * PI * .5f)) : 1.32f * powf(1 - (t - .4f) / .6f, 1.35f)); };
                float a = i / (float)steps, b = (i + 1) / (float)steps;
                lathe(w(a), w(b), y + hh * .75f * a, y + hh * .75f * b, q.c[1] * (i & 1 ? .95f : 1.03f));
            }
        if (crown >= 2) {
            vec3 t = axis(y + hh * (crown == 3 || crown == 4 ? .75f : 1));
            m.tube(t - UP * (hh * .06f), t + UP * (top * .5f), top * .04f, top * .012f, 4, q.c[2], false);
            if (fine) m.ball(t + UP * (top * .15f), V(1, 1, 1) * (top * .09f), 6, 4, q.c[2], 0, 1);
        }
    }
    if (fine)
        for (int i = 0; i < (int)(v[18] * 20); i++) {
            float k = r(0, (float)sides), b = r(.3f, .8f);
            m.ball(rim(k, wide(0) + .1f, b * .2f), V(b, b * r(.7f, 1.2f), b), 6, 4, IVY * r(.8f, 1.25f), .3f, q.seed + i);
        }
}

// ---- walls, arcades, bridges and rings of arches
static const char* const TOPS[] = { "plain", "battlements", "a rail on each side", "a ledge" };
static const Knob WALL[] = {
    { "length, m", 2, 160, .5f, 0, 0 },
    { "height, m", .5f, 40, .1f, 0, 0 },
    { "thickness, m", .2f, 8, .05f, 0, 0 },
    { "stories", 1, 5, 1, 0, 0 },
    { "bends round", 0, 1, .01f, 0, 0 },
    { "arched back, m", 0, 12, .1f, 0, 0 },
    { "how many", 0, 48, 1, "openings", 0 },
    { "wide", .15f, .95f, .01f, 0, 0 },
    { "tall", .15f, .97f, .01f, 0, 0 },
    { "shape", 0, 2, 1, 0, ARCHES },
    { "along the top", 0, 3, 1, "stone", TOPS },
    { "pillars", 0, 1, .01f, 0, 0 },
    { "size of a stone, m", .25f, 3, .01f, 0, 0 },
    { "stones differ", 0, 1, .01f, 0, 0 },
    { "broken", 0, 1, .01f, "what time did", 0 },
    { "fallen stones", 0, 40, 1, 0, 0 },
    { "overgrown", 0, 1, .01f, 0, 0 },
};
static void wall(const Made& q, Mold& m, bool fine) {
    const float* v = q.v;
    Rng r(q.seed);
    const float L = v[0], H = v[1], T = v[2], turn = v[4] * 2 * PI, rad = turn > .02f ? tmax(L / turn, T * .6f) : 0, broken = v[14], hump = v[5];
    const bool ruin = broken > .02f, ring = v[4] > .985f;
    const int tiers = (int)v[3], n = (int)v[6];
    const float th = H / tiers;
    Strip s(m, fine, q.seed);
    s.at = [&](vec3 p) {
        float y = p.y + (p.y > 0 ? hump * (1 - powf(2 * p.x / L - 1, 2)) : 0);
        if (rad <= 0) return V(p.x - L * .5f, y, p.z);
        float a = (p.x - L * .5f) / L * turn, R = rad + p.z;
        return V(sinf(a) * R, y, cosf(a) * R - rad * (1 - v[4]));
    };
    float stone = tmax(v[12], sqrtf(L * H / (fine ? 620.0f : 110.0f)));
    if (rad > 0) stone = tmin(stone, tmax(rad * .28f, L / 160));
    if (hump > .1f) stone = tmin(stone, L / 14);
    const bool even = !fine && !ruin && tiers * n > 30; // from afar one column per opening, so no pillar is cut in two
    const int cols = even ? n : tmax(2, (int)(L / stone + .5f)), courses = tmax(tiers, (int)(H / tmax(v[12] * .55f, sqrtf(L * H / (fine ? 1300.0f : 110.0f))) + .5f));
    s.bs = L / cols;
    s.ch = H / courses;
    s.many = tiers * n > 30;
    s.stones = fine || !s.many;
    s.in = true;
    s.bent = rad > 0 || hump > 0;
    s.z0 = -T * .5f;
    s.z1 = T * .5f;
    s.crest = H;
    std::function<float(int)> raw = [&](int i) {
        i = ring ? (i % cols + cols) % cols : (int)clampf((float)i, 0, cols - 1.0f);
        vec3 p = s.at(V((i + .5f) * s.bs, 0, 0));
        float e = noise(p * (1.1f / tmax(H, L * .1f)) + V(9, 0, q.seed % 53 + .5f), q.seed + 3) * .8f + noise(p * .8f, q.seed + 4) * .2f;
        return tmax(s.ch, floorf(H * (1 - broken * 1.35f * clampf(e * 1.7f - .3f, 0, 1)) / s.ch) * s.ch);
    };
    if (ruin) s.top = [&](int i) { return n ? propped(raw, i, s.bs, L / n, L / n * v[7] * .5f) : raw(i); };
    s.paint = [&](vec3 p, vec3 nn, int i, int j) {
        float k = spot((i + (j & 1)) / 2, j, nn.z < 0, q.seed);
        vec3 c = mix(q.c[0], q.c[1], k > .72f ? v[13] : 0) * (1 - v[13] * .16f + v[13] * .32f * spot((i + (j & 1)) / 2, j, 5, q.seed));
        return overgrow(c, p, nn, v[16], H, q.seed);
    };
    const float dp = tmin(1.2f, H * .15f + .1f);
    auto foot = [&](float a, float b) {
        for (float x = a; x < b - .001f; x += s.bs) {
            float e = tmin(b, x + s.bs);
            s.quad(V(x, -dp, s.z1), V(e, -dp, s.z1), V(e, 0, s.z1), V(x, 0, s.z1), q.c[0] * .72f, V(0, 0, 1));
            s.quad(V(x, -dp, s.z0), V(e, -dp, s.z0), V(e, 0, s.z0), V(x, 0, s.z0), q.c[0] * .72f, V(0, 0, -1));
        }
    };
    const float cell = n ? L / n : L;
    for (int k = 0; k < tiers; k++) {
        float y0 = k * th, y1 = y0 + th;
        if (!n) {
            s.slab(0, L, y0, y1);
            continue;
        }
        for (int i = 0; i < n; i++) {
            float c = (i + .5f) * cell, w = cell * v[7], h = th * v[8];
            s.hole(i * cell, (i + 1) * cell, y0, y1, c - w * .5f, c + w * .5f, y0, y0 + h, (int)(v[9] + .5f), s.z0);
            if (!k) foot(i * cell, c - w * .5f), foot(c + w * .5f, (i + 1) * cell);
        }
    }
    if (!n) foot(0, L);
    if (!ring) s.side(0, -dp, tmin(H, s.still(.01f)), -1, s.z0), s.side(L, -dp, tmin(H, s.still(L - .01f)), 1, s.z0);
    vec3 ledge = mix(q.c[0], q.c[1], .5f) * 1.04f;
    if (tiers > 1 && (fine || L < 40))
        for (int k = 1; k < tiers; k++) s.band(L, k * th - tmin(.4f, th * .06f), k * th, tmin(.35f, T * .15f), ledge, true);
    int kind = (int)(v[10] + .5f);
    if (kind == 3) s.band(L, H - tmin(.45f, H * .12f), H, tmin(.4f, T * .22f), ledge, true);
    if (kind == 2) {
        float t = tmin(.3f, T * .18f), h = tmin(1.0f, .35f + H * .1f);
        for (int i = 0; i < cols; i++) {
            float a = i * s.bs, b = a + s.bs;
            if (s.still(a + .01f) < H - .01f) continue;
            vec3 c = q.c[0] * (.92f + .16f * spot(i, 2, 7, q.seed));
            s.box(a, b, H, H + h, s.z1 - t, s.z1, c, true);
            s.box(a, b, H, H + h, s.z0, s.z0 + t, c, true);
        }
    }
    if (kind == 1) {
        float w = clampf(H * .13f, .35f, 1.3f);
        int num = tmin(fine ? 80 : 40, tmax(2, (int)(L / (w * 1.9f))));
        w = L / num;
        for (int i = 0; i < num; i++) {
            float a = (i + .22f) * w, b = (i + .78f) * w;
            if (s.still(a) < H - .01f || s.still(b) < H - .01f) continue;
            s.box(a, b, H, H + w * .55f, s.z1 - tmin(T, .5f), s.z1, q.c[0] * (.92f + .16f * spot(i, 1, 7, q.seed)), true);
        }
    }
    if (v[11] > .02f && (fine || !s.many)) { // pillars between the openings, on both sides
        int num = n ? n : tmax(1, tmin(24, (int)(L / tmax(3.0f, H * .9f))));
        float w = tmin(L / num * (n ? tmin(.5f, 1 - v[7]) * .9f : .25f), .3f + v[11] * tmax(.5f, H * .16f)), out = tmin(.2f + v[11] * tmax(.4f, T * .5f), w * 1.2f);
        for (int i = 0; i <= num; i++) {
            if (ring && i == num) break;
            float c = clampf(i * L / num, ring ? -1.0f : w * .5f, ring ? L : L - w * .5f), h = tmin(H * .94f, tmin(s.still(c - .02f), s.still(c + .02f)));
            if (h < .3f) continue;
            int cuts = fine ? tmax(1, tmin(s.many ? 3 : 8, (int)(h / tmax(1.0f, v[12] * 1.2f)))) : 1;
            for (int k = 0; k < cuts; k++)
                for (int g = -1; g <= 1; g += 2) {
                    float ya = k ? h * k / cuts : -dp, yb = h * (k + 1) / cuts, o = out * (1 - .35f * k / cuts), za = g > 0 ? s.z1 : s.z0 - o, zb = g > 0 ? s.z1 + o : s.z0;
                    vec3 pc = overgrow(q.c[0] * (.90f + .18f * spot(i, k, 8, q.seed)), s.at(V(c, ya, g * T)), V(0, 0, 1), v[16], H, q.seed);
                    s.box(c - w * .5f, c + w * .5f, ya, yb, za, zb, pc, true);
                }
        }
    }
    int fell = (int)v[15];
    for (int i = 0; i < fell; i++) {
        float x = r(0, L), side = r() < .5f ? -1.0f : 1.0f, b = tmin(v[12], 1.2f) * r(.2f, .5f);
        vec3 p = s.at(V(x, 0, side * (T * .5f + r(.3f, 1.2f + H * .35f))));
        p.y = b * .3f;
        if (fine || i % 3 == 0) chunk(m, p, V(b * r(.8f, 1.6f), b * .65f, b), r, overgrow(q.c[0] * r(.75f, 1), p + V(0, 0, 3), UP, v[16] * .7f, 1, q.seed));
    }
    if (fine)
        for (int i = 0; i < (int)(v[16] * tmin(40.0f, 8 + L * .5f)); i++) {
            float b = r(.25f, .7f) * tmin(1.4f, .4f + H * .15f);
            vec3 p = s.at(V(r(0, L), 0, (r() < .5f ? -1.0f : 1.0f) * (T * .5f + b * .3f)));
            m.ball(p, V(b, b * r(.7f, 1.2f), b), 6, 4, IVY * r(.8f, 1.25f), .3f, q.seed + i);
        }
}
