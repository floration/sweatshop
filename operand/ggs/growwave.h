// growwave.h - things from the record sleeves of vaporwave, synthwave and barber beats: old electronics, neon signs, dream scenery, and a
// barber shop with a lounge. Included by grow.h, inside its namespace, after growstatue.h. Everything looks toward -z. In here u runs to
// the right for whoever stands in front of a thing, s toward them and h up; at the end each one is made as big as it was asked for.
#pragma once

// ---- tools
static float sgnPow(float a, float e) { return a < 0 ? -powf(-a, e) : powf(a, e); }
static void pillow(Mold& m, vec3 c, vec3 X, vec3 Y, vec3 Z, float e, int n, int rows, vec3 col) { // a box when e is small, a ball at 1
    auto P = [&](int i, int j, vec3& nn) {
        const float t = PI * (j / (float)rows - .5f), a = 2 * PI * i / n, ct = tmax(0.0f, cosf(t)), st = sinf(t), ca = cosf(a), sa = sinf(a);
        nn = X * (sgnPow(ct, 2 - e) * sgnPow(ca, 2 - e) / dot(X, X)) + Z * (sgnPow(ct, 2 - e) * sgnPow(sa, 2 - e) / dot(Z, Z)) + Y * (sgnPow(st, 2 - e) / dot(Y, Y));
        return c + X * (sgnPow(ct, e) * sgnPow(ca, e)) + Z * (sgnPow(ct, e) * sgnPow(sa, e)) + Y * sgnPow(st, e);
    };
    for (int j = 0; j < rows; j++)
        for (int i = 0; i < n; i++) {
            vec3 na, nb, nc, nd;
            const vec3 a = P(i, j, na), b = P(i + 1, j, nb), g = P(i + 1, j + 1, nc), d = P(i, j + 1, nd);
            soft4(m, a, b, g, d, na, nb, nc, nd, col);
        }
}
static vec3 chrome(vec3 n, vec3 sky, vec3 ground) { // what polished metal shows of a place that is not there
    n = norm(n);
    const float y = n.y + .08f * sinf(n.x * 5 + n.z * 3);
    if (y > .02f) return mix(mix(sky, V(1, 1, 1), .85f), sky * .75f, smooth(.02f, .9f, y));
    return mix(ground * .22f, ground, smooth(.0f, .9f, -y));
}
template <class C> static void orb(Mold& m, vec3 c, float r, int n, int rows, const C& col) {
    auto D = [&](int i, int j) {
        const float t = PI * (j / (float)rows - .5f), a = 2 * PI * i / n;
        return V(cosf(t) * cosf(a), sinf(t), cosf(t) * sinf(a));
    };
    for (int j = 0; j < rows; j++)
        for (int i = 0; i < n; i++) {
            const vec3 d[4] = { D(i, j), D(i + 1, j), D(i + 1, j + 1), D(i, j + 1) };
            for (int t = 0; t < 2; t++) {
                if ((t && j == rows - 1) || (!t && j == 0)) continue;
                const vec3 a = d[0], b = t ? d[2] : d[1], e = t ? d[3] : d[2];
                const vec3 nn[3] = { a, t ? b : b, e }, p[3] = { c + a * r, c + b * r, c + e * r }, q[3] = { col(a), col(b), col(e) };
                soft(m, p, nn, q);
            }
            if (j == 0) {
                const vec3 nn[3] = { d[0], d[2], d[3] }, p[3] = { c + d[0] * r, c + d[2] * r, c + d[3] * r }, q[3] = { col(d[0]), col(d[2]), col(d[3]) };
                soft(m, p, nn, q);
            } else if (j == rows - 1) {
                const vec3 nn[3] = { d[0], d[1], d[2] }, p[3] = { c + d[0] * r, c + d[1] * r, c + d[2] * r }, q[3] = { col(d[0]), col(d[1]), col(d[2]) };
                soft(m, p, nn, q);
            }
        }
}
template <class C> static void donut(Mold& m, vec3 c, vec3 x, vec3 y, float R, float r, int n, int k, const C& col) {
    const vec3 z = cross(x, y);
    auto at = [&](int i, int j, vec3& nn) {
        const vec3 d = x * cosf(2 * PI * i / n) + y * sinf(2 * PI * i / n);
        nn = d * cosf(2 * PI * j / k) + z * sinf(2 * PI * j / k);
        return c + d * R + nn * r;
    };
    for (int i = 0; i < n; i++)
        for (int j = 0; j < k; j++) {
            vec3 na, nb, nc, nd;
            const vec3 a = at(i, j, na), b = at(i + 1, j, nb), e = at(i + 1, j + 1, nc), d = at(i, j + 1, nd);
            const vec3 p0[3] = { a, b, e }, n0[3] = { na, nb, nc }, c0[3] = { col(na), col(nb), col(nc) }, p1[3] = { a, e, d }, n1[3] = { na, nc, nd }, c1[3] = { col(na), col(nc), col(nd) };
            soft(m, p0, n0, c0);
            soft(m, p1, n1, c1);
        }
}
static std::vector<vec3> curve(const std::vector<vec3>& p, int per) { // a soft line through these points
    std::vector<vec3> o;
    const int n = (int)p.size();
    for (int i = 0; i + 1 < n; i++)
        for (int k = 0; k < per; k++) {
            const float t = k / (float)per;
            const vec3 a = p[tmax(0, i - 1)], b = p[i], c = p[i + 1], d = p[tmin(n - 1, i + 2)];
            o.push_back((b * 2 + (c - a) * t + (a * 2 - b * 5 + c * 4 - d) * (t * t) + (b * 3 - a - c * 3 + d) * (t * t * t)) * .5f);
        }
    o.push_back(p.back());
    return o;
}
static void leanBack(Mold& m, float a) {
    const float c = cosf(a), s = sinf(a);
    for (Vtx& t : m.v) {
        const float y = t.p[1], z = t.p[2], ny = t.n[1], nz = t.n[2];
        t.p[1] = y * c - z * s, t.p[2] = y * s + z * c;
        t.n[1] = (int8_t)clampf(ny * c - nz * s, -127, 127), t.n[2] = (int8_t)clampf(ny * s + nz * c, -127, 127);
    }
}
static Fab bench(Mold& m, bool fine, u32 seed, float worn) {
    Fab f(m, fine, seed, worn);
    f.R = V(-1, 0, 0);
    f.least = 1e-5f;
    return f;
}
static void knob(Fab& f, vec3 p, vec3 ax, float r, float h, vec3 col) {
    turned(f.m, p, ax, { { 0, r, col }, { h, r * .88f, col * 1.15f }, { h, 0, col } }, f.fine ? 12 : 5);
    if (f.fine) {
        const vec3 up = fabsf(ax.y) > .9f ? f.F * -1.0f : UP;
        grow::brick(f.m, p + ax * (h * 1.02f) + up * (r * .45f), cross(up, ax) * (r * .08f), up * (r * .38f), ax * (h * .06f), V(.92f, .92f, .88f));
    }
}

// ---- what a screen shows. x runs to the right and y up, both from 0 to 1
static const char* const SHOWS[] = { "switched off", "test picture", "grid and hills", "a window", "static", "text", "palms at dusk", "a face" };
static vec3 shown(int what, float x, float y, const vec3* c, u32 seed) {
    const vec3 INK_ = V(.03f, .025f, .05f), W = V(.94f, .94f, .92f);
    if (what == 0) return mix(V(.045f, .055f, .06f), V(.17f, .20f, .21f), smooth(.55f, 1.25f, y + (.5f - x) * .5f));
    if (what == 1) {
        static const float B[7][3] = { { .8f, .8f, .8f }, { .8f, .78f, .1f }, { .1f, .75f, .76f }, { .1f, .72f, .14f }, { .75f, .12f, .72f }, { .76f, .1f, .12f }, { .1f, .12f, .74f } };
        const int i = tmin(6, (int)(x * 7));
        if (y > .34f) return V(B[i][0], B[i][1], B[i][2]);
        if (y > .25f) return i & 1 ? INK_ : V(B[6 - i][0], B[6 - i][1], B[6 - i][2]);
        return x < .18f ? V(.05f, .12f, .32f) : x < .36f ? W : x < .54f ? V(.2f, .05f, .42f) : INK_;
    }
    if (what == 2) {
        const float hill = .46f + .22f * fabsf(x - .5f) * (.4f + 1.1f * noise(V(x * 9, 3, 1), seed + 9));
        if (y > hill) return mix(c[1], c[2] * .22f, smooth(.42f, .95f, y));
        if (y > .43f) return y > hill - .035f ? c[2] : INK_ + c[2] * .12f;
        const float d = .43f / tmax(.43f - y, .012f), a = (x - .5f) * d * 1.6f;
        return fabsf(a - floorf(a + .5f)) < .05f * d * .7f || fabsf(d - floorf(d + .5f)) < .06f * d ? c[2] : INK_ + c[1] * .10f;
    }
    if (what == 3) {
        if (x < .12f || x > .88f || y < .16f || y > .86f) return y < .08f ? V(.72f, .72f, .70f) : V(.02f, .46f, .46f);
        if (y > .75f) return x > .80f ? V(.75f, .74f, .72f) : mix(c[2], c[1], (x - .12f) / .7f);
        if (y < .34f && y > .22f && x > .38f && x < .62f) return V(.58f, .58f, .57f);
        if (x < .30f && x > .18f && y > .46f && y < .66f) return V(.82f, .14f, .12f);
        if (x > .36f && x < .80f && ((y > .62f && y < .66f) || (y > .53f && y < .57f && x < .7f) || (y > .44f && y < .48f && x < .6f))) return V(.12f, .12f, .14f);
        return V(.78f, .77f, .75f);
    }
    if (what == 4) return V(1, 1, 1.04f) * (.08f + .8f * spot((int)(x * 97), (int)(y * 71), 3, seed));
    if (what == 5) {
        const int row = (int)(y * 13);
        const float end = .12f + .8f * spot(row, 4, 4, seed);
        const bool on = row > 0 && row < 12 && y * 13 - row > .35f && x > .06f && x < end && spot((int)(x * 34), row, 6, seed) > .2f;
        return on || (row == 1 && x > end + .03f && x < end + .07f) ? c[2] : INK_ + c[2] * .05f;
    }
    if (what == 6) {
        auto palmAt = [&](float px, float top, float k) {
            const float bend = px + .05f * k * sinf(y * 3);
            if (y < top && fabsf(x - bend) < .012f * k) return true;
            const float dx = (x - (px + .05f * k * sinf(top * 3))) / (.20f * k), dy = (y - top) / (.20f * k), a = atan2f(dy, dx), r = sqrtf(dx * dx + dy * dy);
            return r < 1 && fabsf(sinf(a * 3.5f + r * 1.2f)) < .55f * (1 - r) + .10f;
        };
        if (y < .10f || palmAt(.24f, .66f, 1.1f) || palmAt(.76f, .50f, .85f)) return INK_;
        return mix(mix(V(1, .82f, .55f), c[1], smooth(.08f, .5f, y)), c[2], smooth(.45f, 1, y));
    }
    const float dx = (x - .5f) * 1.3f, dy = y - .5f, r = sqrtf(dx * dx + dy * dy);
    if (r > .40f) return c[2] * .35f;
    if ((fabsf(fabsf(dx) - .13f) < .035f && fabsf(dy - .10f) < .07f) || (dy < -.04f && fabsf(r - .25f) < .028f)) return INK_;
    return c[2];
}
static void screen(Fab& f, const vec3* q, int what, bool on, float glitch, const vec3* c, u32 seed, int nx, float bulge) { // q: from the lower left, once round
    Mold& m = f.m;
    const int ny = tmax(4, nx * 3 / 4);
    const vec3 out = f.F;
    if (!on) what = 0;
    auto P = [&](float x, float y) { return mix(mix(q[0], q[1], x), mix(q[3], q[2], x), y) + out * (bulge * 16 * x * (1 - x) * y * (1 - y)); };
    m.glow = what > 0;
    for (int j = 0; j < ny; j++) {
        const bool torn = spot(j / 2, 5, 5, seed) < glitch * .75f;
        const float slide = torn ? (spot(j / 2, 6, 5, seed) - .5f) * glitch : 0;
        auto C = [&](int i) {
            float x = (i + .5f) / nx + slide;
            x -= floorf(x);
            vec3 k = shown(what, x, (j + .5f) / ny, c, seed);
            if (torn && spot(j / 2, 7, 5, seed) < .4f) k = V(k.z, k.x, k.y);
            return what ? k * (j & 1 ? .90f : 1.0f) : k;
        };
        vec3 was = C(0);
        int from = 0;
        for (int i = 1; i <= nx; i++) {
            const vec3 k = i < nx ? C(i) : V(9, 9, 9);
            if (len(k - was) < .02f && i - from < (bulge > 0 ? 6 : 99)) continue;
            const float x0 = from / (float)nx, x1 = i / (float)nx, y0 = j / (float)ny, y1 = (j + 1) / (float)ny;
            m.quad(P(x0, y0), P(x1, y0), P(x1, y1), P(x0, y1), was, out);
            was = k, from = i;
        }
    }
    m.glow = false;
}
static void face4(const Fab& f, float s, float u0, float u1, float h0, float h1, vec3* q) { q[0] = f.at(s, u0, h0), q[1] = f.at(s, u1, h0), q[2] = f.at(s, u1, h1), q[3] = f.at(s, u0, h1); }

// ---- electronics
static const char* const RETROS[] = { "home computer", "television", "boombox", "cassette", "synthesizer", "drum machine", "arcade cabinet", "turntable", "windows", "tape machine", "video tape", "floppy disk" };
static const char* const LIT[] = { "off", "on" };
enum { RT_COMPUTER, RT_TV, RT_BOOMBOX, RT_CASSETTE, RT_SYNTH, RT_DRUMS, RT_ARCADE, RT_TURNTABLE, RT_WINDOWS, RT_REELS, RT_VHS, RT_FLOPPY };
enum { RE_WHAT, RE_SIZE, RE_MANY, RE_SHOWS, RE_GLITCH, RE_LIT, RE_LEAN, RE_WORN, RE_OCT, RE_WIRE, RE_STAND };
static const Knob RETRO[] = {
    { "what", 0, 11, 1, 0, RETROS },
    { "size, m", .03f, 20, .01f, 0, 0 },
    { "how many", 1, 9, 1, 0, 0 },
    { "the screen shows", 0, 7, 1, "screen and lights", SHOWS },
    { "glitches", 0, 1, .01f, 0, 0 },
    { "power", 0, 1, 1, 0, LIT },
    { "leaned back, degrees", 0, 80, 1, "looks", 0 },
    { "worn", 0, 1, .01f, 0, 0 },
    { "octaves", 1, 7, 1, 0, 0 },
    { "cables", 0, 1, 1, 0, NOYES },
    { "on legs", 0, 1, 1, 0, NOYES },
};
static void speaker(Fab& f, vec3 p, float r, vec3 rim, vec3 cone) {
    turned(f.m, p, f.F, { { 0, r * 1.1f, rim }, { r * .10f, r * 1.08f, rim }, { r * .10f, r * .92f, cone * .6f }, { r * .02f, r * .86f, cone }, { -r * .06f, r * .35f, cone * 1.5f }, { r * .06f, r * .22f, cone * 1.3f }, { r * .10f, 0, cone } }, f.fine ? 24 : 9);
}
static void television(Fab f, const Made& q, int which, int cells) { // 1 wide, 0.8 high
    const float* v = q.v;
    const bool fine = f.fine;
    const vec3 cs = q.c[0], DK = V(.07f, .07f, .08f);
    f.brick(-.22f, .28f, -.5f, .5f, 0, .80f, cs);
    f.beam(f.at(-.22f, 0, .42f), f.at(-.44f, 0, .40f), .80f, .42f, .60f, .34f, DK * 1.6f);
    f.brick(.27f, .30f, -.46f, .27f, .05f, .75f, DK * 1.5f);
    vec3 s[4];
    face4(f, .305f, -.42f, .23f, .11f, .69f, s);
    const int shows = (int)v[RE_SHOWS];
    int own = which && shows ? 1 + (int)(spot(which, 2, 2, q.seed) * 6.99f) : shows;
    if (own == 6 && cells < 30) own = which % 2 + 1; // palms need more dots than a small one has
    screen(f, s, own, v[RE_LIT] > .5f, v[RE_GLITCH], q.c, q.seed + which * 31, cells, fine ? .012f : 0);
    f.brick(.28f, .33f, -.46f, .27f, .05f, .10f, DK * 1.3f);
    f.brick(.28f, .33f, -.46f, .27f, .70f, .75f, DK * 1.9f);
    f.brick(.28f, .33f, -.46f, -.42f, .10f, .70f, DK * 1.6f);
    f.brick(.28f, .33f, .23f, .27f, .10f, .70f, DK * 1.6f);
    f.brick(.27f, .29f, .30f, .47f, .05f, .75f, mix(cs, V(.75f, .75f, .73f), .6f));
    for (int i = 0; i < 2; i++) knob(f, f.at(.29f, .385f, .64f - i * .17f), f.F, .058f, .045f, DK * 2);
    for (int i = 0; i < (fine ? 8 : 2); i++) f.brick(.285f, .296f, .325f, .445f, .10f + i * (fine ? .036f : .14f), .118f + i * (fine ? .036f : .14f), DK * 1.4f);
}
static void computer(Fab& f, const Made& q) {
    const float* v = q.v;
    const bool fine = f.fine;
    const vec3 cs = q.c[0], DK = V(.10f, .10f, .10f);
    f.brick(-.20f, .20f, -.23f, .23f, .01f, .13f, cs);
    f.brick(.20f, .206f, -.225f, .225f, .015f, .125f, cs * 1.04f);
    f.brick(.20f, .211f, .03f, .20f, .075f, .110f, cs * .88f);
    f.brick(.20f, .213f, .045f, .185f, .089f, .095f, DK);
    f.brick(.20f, .216f, .10f, .13f, .080f, .086f, cs * .7f);
    if (fine)
        for (int i = 0; i < 9; i++) f.brick(.20f, .209f, -.20f + i * .021f, -.190f + i * .021f, .035f, .105f, cs * .45f);
    f.m.glow = v[RE_LIT] > .5f;
    f.brick(.20f, .210f, .17f, .182f, .045f, .053f, v[RE_LIT] > .5f ? V(.3f, 1, .4f) : DK);
    f.m.glow = false;
    turned(f.m, f.at(-.01f, 0, .13f), UP, { { 0, .12f, cs * .8f }, { .018f, .11f, cs * .8f }, { .03f, .07f, cs * .7f }, { .045f, .07f, cs * .7f } }, fine ? 18 : 8);
    f.brick(.0f, .15f, -.205f, .205f, .165f, .515f, cs);
    f.beam(f.at(.0f, 0, .345f), f.at(-.21f, 0, .335f), .37f, .22f, .32f, .20f, cs * .93f);
    vec3 s[4];
    face4(f, .153f, -.165f, .165f, .215f, .475f, s);
    f.brick(.15f, .151f, -.18f, .18f, .20f, .49f, DK * .6f);
    screen(f, s, (int)v[RE_SHOWS], v[RE_LIT] > .5f, v[RE_GLITCH], q.c, q.seed, fine ? 52 : 12, fine ? .008f : 0);
    const vec3 lip = cs * .97f;
    f.brick(.15f, .172f, -.205f, .205f, .165f, .210f, lip);
    f.brick(.15f, .172f, -.205f, .205f, .480f, .515f, lip);
    f.brick(.15f, .172f, -.205f, -.170f, .210f, .480f, lip);
    f.brick(.15f, .172f, .170f, .205f, .210f, .480f, lip);
    for (int i = 0; i < 2; i++) knob(f, f.at(.172f, .13f + i * .035f, .188f), f.F, .009f, .008f, cs * .7f);
    f.beam(f.at(.27f, 0, .026f), f.at(.43f, 0, .014f), .46f, .46f, .028f, .020f, cs * .96f); // keyboard
    const int rows = fine ? 5 : 2, keys = fine ? 15 : 4;
    for (int r = 0; r < rows; r++)
        for (int k = 0; k < keys; k++) {
            const float s0 = .285f + r * (.132f / rows), u0 = -.215f + k * (.43f / keys), hh = .040f - r * (.013f / rows) * 1.1f;
            if (r == rows - 1 && fine && k > 3 && k < 10) continue;
            f.brick(s0, s0 + .132f / rows * .82f, u0, u0 + .43f / keys * .84f, hh - .008f, hh + .006f, k == 0 || k > 12 || r == rows - 1 ? cs * .80f : cs * 1.05f);
        }
    if (fine) f.brick(.391f, .413f, -.10f, .068f, .018f, .032f, cs * 1.05f);
    pillow(f.m, f.at(.37f, .30f, .014f), f.R * .028f, UP * .019f, f.F * .046f, .6f, fine ? 14 : 6, fine ? 7 : 4, cs);
    if (v[RE_WIRE] > .5f) {
        hose(f.m, curve({ f.at(.325f, .30f, .012f), f.at(.25f, .31f, .006f), f.at(.16f, .27f, .005f), f.at(.02f, .29f, .005f), f.at(-.18f, .22f, .03f) }, fine ? 7 : 2), { .0032f }, fine ? 5 : 3, cs * .7f);
        hose(f.m, curve({ f.at(.275f, -.05f, .02f), f.at(.24f, -.06f, .006f), f.at(.215f, -.02f, .015f) }, fine ? 6 : 2), { .0040f }, fine ? 5 : 3, cs * .7f);
    }
}
static void boombox(Fab& f, const Made& q) {
    const bool fine = f.fine, on = q.v[RE_LIT] > .5f;
    const vec3 cs = q.c[0], DK = V(.07f, .07f, .08f), SI = V(.74f, .75f, .77f);
    f.brick(-.08f, .06f, -.36f, .36f, .01f, .36f, cs);
    f.brick(.06f, .066f, -.35f, .35f, .02f, .25f, cs * .72f);
    f.brick(.06f, .068f, -.35f, .35f, .262f, .35f, SI);
    for (int two = 0; two < 2; two++) {
        const float g = two ? .235f : -.235f;
        speaker(f, f.at(.066f, g, .133f), .098f, SI, DK * 1.4f);
        speaker(f, f.at(.066f, two ? .115f : -.115f, .215f), .026f, SI, DK * 1.4f);
        f.brick(-.06f, .04f, g - .05f, g + .05f, 0, .012f, DK);
    }
    f.brick(.066f, .076f, -.105f, .105f, .045f, .165f, DK * 1.8f); // the deck
    f.brick(.076f, .079f, -.080f, .080f, .065f, .150f, mix(q.c[1], DK, .35f));
    for (int two = 0; two < 2; two++) turned(f.m, f.at(.079f, two ? .035f : -.035f, .105f), f.F, { { 0, .017f, SI }, { .003f, .016f, SI }, { .003f, .008f, DK }, { .002f, 0, DK } }, fine ? 14 : 6);
    for (int i = 0; i < 6; i++) f.brick(.05f, .080f, -.10f + i * .034f, -.071f + i * .034f, .018f, .036f, i == 5 ? V(.75f, .14f, .12f) : SI);
    f.m.glow = on;
    f.brick(.068f, .071f, -.20f, .20f, .305f, .338f, on ? mix(q.c[2], V(1, 1, 1), .25f) : DK * 2);
    if (on)
        for (int i = 0; i < (fine ? 12 : 4); i++) {
            const int lit = (int)(spot(i, 9, 9, q.seed) * 5) + 1;
            for (int k = 0; k < (fine ? lit : 1); k++) f.brick(.066f, .073f, -.078f + i * (fine ? .0132f : .04f), -.069f + i * (fine ? .0132f : .04f), .185f + k * .010f, .192f + k * .010f, k > 3 ? q.c[1] : q.c[2]);
        }
    f.m.glow = false;
    if (fine)
        for (int i = 0; i < 27; i++) f.brick(.071f, .0725f, -.19f + i * .0145f, -.1885f + i * .0145f, i % 5 ? .322f : .312f, .334f, DK);
    f.brick(.071f, .074f, .052f, .055f, .305f, .338f, V(.85f, .1f, .1f));
    for (int i = 0; i < 4; i++) knob(f, f.at(.068f, (i < 2 ? -.32f : .245f) + (i & 1) * .062f + (i < 2 ? 0 : .013f), .308f), f.F, .022f, .024f, DK * 2.5f);
    hose(f.m, curve({ f.at(-.01f, -.33f, .35f), f.at(-.01f, -.33f, .43f), f.at(-.01f, -.27f, .455f), f.at(-.01f, .27f, .455f), f.at(-.01f, .33f, .43f), f.at(-.01f, .33f, .35f) }, fine ? 6 : 2), { .014f }, fine ? 8 : 4, DK * 2);
    bar(f.m, f.at(-.06f, .30f, .36f), f.at(-.10f, .44f, .72f), .0035f, fine ? 6 : 3, SI);
    turned(f.m, f.at(-.10f, .44f, .72f), UP, { { -.006f, 0, SI }, { 0, .007f, SI }, { .006f, 0, SI } }, fine ? 8 : 4);
}
static void tapeAt(Fab f, const Made& q, int which, int what) { // cassette, video tape, floppy: standing up, its picture side to the front
    const bool fine = f.fine;
    Rng r(q.seed, 60 + which);
    vec3 cs = q.c[0], la = q.c[1];
    if (which) la = mix(q.c[1], q.c[2], r()), cs = cs * r(.7f, 1.15f);
    const vec3 W = V(.93f, .92f, .88f), DK = V(.05f, .05f, .06f);
    if (what == RT_CASSETTE) {
        f.brick(-.006f, .006f, -.050f, .050f, 0, .064f, cs);
        f.brick(-.0075f, .0075f, -.034f, .034f, 0, .016f, cs * .9f);
        f.brick(.006f, .0066f, -.045f, .045f, .017f, .060f, W);
        f.brick(.0066f, .0070f, -.045f, .045f, .021f, .034f, la);
        f.brick(.0066f, .0070f, -.045f, .045f, .0345f, .0385f, mix(la, q.c[2], .6f));
        f.brick(.0066f, .0070f, -.045f, .045f, .039f, .0405f, q.c[2]);
        if (fine)
            for (int i = 0; i < 2; i++) f.brick(.0066f, .0069f, -.036f, .040f, .047f + i * .0055f, .0475f + i * .0055f, DK * 5);
        f.brick(.0066f, .0076f, -.031f, .031f, .022f, .038f, cs * .8f);
        f.brick(.0076f, .0079f, -.012f, .012f, .0245f, .0355f, DK * 1.6f);
        for (int two = 0; two < 2; two++) {
            const vec3 p = f.at(.0076f, two ? .0215f : -.0215f, .030f);
            turned(f.m, p, f.F, { { 0, .0070f, W }, { .0006f, .0068f, W }, { .0006f, .0046f, DK }, { 0, 0, DK } }, fine ? 16 : 7);
            if (fine)
                for (int k = 0; k < 6; k++) {
                    const float a = k * PI / 3 + r();
                    grow::brick(f.m, p + f.way(.0005f, cosf(a) * .0038f, sinf(a) * .0038f), f.way(0, cosf(a), sinf(a)) * .0012f, f.way(0, -sinf(a), cosf(a)) * .0006f, f.F * .0004f, W);
                }
        }
        for (int i = 0; i < (fine ? 5 : 0); i++) turned(f.m, f.at(i == 4 ? .0075f : .006f, i == 4 ? 0 : i & 1 ? .0465f : -.0465f, i == 4 ? .010f : i & 2 ? .0605f : .0035f), f.F, { { 0, .0018f, V(.6f, .6f, .6f) }, { .0004f, .0014f, V(.6f, .6f, .6f) }, { .0002f, 0, DK } }, 8);
        for (int i = 0; i < (fine ? 4 : 0); i++) f.brick(.0075f, .0077f, -.026f + i * .0155f, -.021f + i * .0155f, .002f, .006f, DK);
    } else if (what == RT_VHS) {
        f.brick(-.0125f, .0125f, -.094f, .094f, 0, .103f, cs);
        f.brick(.0125f, .0131f, -.032f, .032f, .020f, .088f, W);
        f.brick(.0131f, .0134f, -.032f, .032f, .062f, .088f, la);
        f.brick(.0131f, .0134f, -.032f, .032f, .054f, .059f, q.c[2]);
        if (fine)
            for (int i = 0; i < 4; i++) f.brick(.0131f, .0133f, -.027f, .027f, .026f + i * .0065f, .0265f + i * .0065f, DK * 5);
        for (int two = 0; two < 2; two++) {
            const float g = two ? 1.0f : -1.0f;
            f.brick(.0125f, .0128f, two ? .037f : -.086f, two ? .086f : -.037f, .026f, .080f, DK * 2.2f);
            turned(f.m, f.at(.0128f, g * .0615f, .053f), f.F, { { 0, two ? .024f : .017f, DK * .8f }, { .0003f, .012f, W }, { .0005f, .011f, W }, { .0005f, .006f, DK }, { .0002f, 0, DK } }, fine ? 22 : 8);
            if (fine)
                for (int k = 0; k < 6; k++) {
                    const float a = k * PI / 3 + r() * .4f;
                    grow::brick(f.m, f.at(.0133f, g * .0615f + cosf(a) * .0055f, .053f + sinf(a) * .0055f), f.way(0, cosf(a), sinf(a)) * .0015f, f.way(0, -sinf(a), cosf(a)) * .0009f, f.F * .0003f, W);
                }
        }
        f.brick(-.0130f, .0130f, -.0945f, .0945f, .092f, .1035f, cs * 1.35f);
        for (int i = 0; i < (fine ? 9 : 0); i++) f.both(-.0130f, .0130f, .040f + i * .0055f, .0425f + i * .0055f, .003f, .013f, cs * 1.4f);
    } else {
        f.brick(-.0016f, .0016f, -.045f, .045f, 0, .083f, cs);
        f.brick(-.0016f, .0016f, -.045f, .040f, .083f, .094f, cs);
        f.brick(.0016f, .0020f, -.036f, .036f, .002f, .054f, W);
        f.brick(.0020f, .0022f, -.036f, .036f, .042f, .054f, la);
        if (fine)
            for (int i = 0; i < 4; i++) f.brick(.0020f, .0021f, -.031f, .031f, .009f + i * .0075f, .0096f + i * .0075f, DK * 7);
        const vec3 SI = V(.72f, .73f, .76f);
        f.brick(-.0021f, .0021f, -.026f, .026f, .061f, .0945f, SI);
        f.brick(.0021f, .0023f, .005f, .016f, .066f, .090f, DK);
        turned(f.m, f.at(-.0016f, 0, .046f), -f.F, { { 0, .0135f, SI }, { .0005f, .013f, SI }, { .0006f, 0, SI } }, fine ? 18 : 7);
        f.both(-.0017f, .0017f, .0385f, .0425f, .004f, .008f, DK);
    }
}
static void keysOf(Fab& f, const Made& q) { // a synthesizer, 0.165 for each octave
    const bool fine = f.fine, on = q.v[RE_LIT] > .5f;
    const int oct = (int)q.v[RE_OCT], n = oct * 7 + 1;
    const float W = .0236f, w = n * W * .5f, H = q.v[RE_STAND] > .5f ? .80f : .02f;
    const vec3 cs = q.c[0], IV = V(.93f, .92f, .87f), DK = V(.06f, .06f, .07f), WOOD = V(.40f, .24f, .14f);
    Rng r(q.seed, 71);
    f.brick(-.20f, .17f, -w - .01f, w + .01f, H, H + .045f, cs);
    f.beam(f.at(.015f, 0, H + .062f), f.at(-.19f, 0, H + .095f), w * 2 + .02f, w * 2 + .02f, .035f, .055f, cs);
    f.both(-.215f, .180f, w + .01f, w + .034f, H - .008f, H + .075f, WOOD);
    f.both(-.215f, -.06f, w + .01f, w + .034f, H + .075f, H + .125f, WOOD);
    static const int BLACK[7] = { 1, 1, 0, 1, 1, 1, 0 };
    if (fine || n < 23)
        for (int i = 0; i < n; i++) f.brick(.02f, .165f, -w + i * W + .0008f, -w + (i + 1) * W - .0008f, H + .040f, H + .058f, IV);
    else f.brick(.02f, .165f, -w, w, H + .040f, H + .058f, IV);
    for (int i = 0; i + 1 < n; i++)
        if (BLACK[i % 7]) f.brick(.02f, .112f, -w + (i + 1) * W - .0068f, -w + (i + 1) * W + .0068f, H + .050f, H + .069f, DK);
    auto top = [&](float t, float u) { return mix(f.at(.015f, u, H + .080f), f.at(-.19f, u, H + .1235f), t); };
    const vec3 back = norm(top(1, 0) - top(0, 0)), nn = norm(cross(back, f.R)) * (cross(back, f.R).y < 0 ? -1.0f : 1.0f);
    auto plate = [&](float t0, float t1, float u0, float u1, float h, vec3 col) {
        grow::brick(f.m, top((t0 + t1) * .5f, (u0 + u1) * .5f) + nn * (h * .5f), f.R * ((u1 - u0) * .5f), back * ((t1 - t0) * .105f), nn * (h * .5f), col);
    };
    const int cols = tmax(4, (int)(w * 2 / (fine ? .046f : .13f)));
    f.m.glow = on;
    plate(.52f, .86f, -w * .30f, w * .04f, .003f, on ? mix(q.c[2], V(1, 1, 1), .15f) : DK * 2);
    f.m.glow = false;
    if (on && fine)
        for (int i = 0; i < 9; i++) plate(.60f + .1f * spot(i, 3, 3, q.seed), .78f, -w * .28f + i * w * .034f, -w * .28f + (i + .7f) * w * .034f, .0036f, DK);
    for (int i = 0; i < cols; i++) {
        const float u = lerpf(-w + .025f, w - .025f, i / (float)(cols - 1));
        if (u < -w * .32f) { // sliders
            plate(.15f, .85f, u - .0025f, u + .0025f, .0015f, DK);
            const float t = r(.25f, .75f);
            plate(t - .05f, t + .05f, u - .009f, u + .009f, .012f, i % 3 ? IV : q.c[1]);
        } else if (u > w * .08f) {
            for (int k = 0; k < (fine ? 2 : 1); k++) {
                turned(f.m, top(.35f + k * .38f, u), nn, { { 0, .013f, DK * 2 }, { .013f, .011f, DK * 2.6f }, { .013f, 0, k ? IV * .8f : q.c[1] } }, fine ? 10 : 4);
            }
        } else {
            f.m.glow = on && r() < .6f;
            plate(.16f, .30f, u - .010f, u + .010f, .006f, i & 1 ? q.c[1] : q.c[2]);
            f.m.glow = false;
        }
    }
    if (q.v[RE_STAND] > .5f) { // the stand tips it toward whoever plays
        for (Vtx& t : f.m.v) t.p[1] -= H;
        leanBack(f.m, -.27f);
        for (Vtx& t : f.m.v) t.p[1] += H + .045f;
    }
    if (q.v[RE_STAND] > .5f)
        for (int two = 0; two < 2; two++) {
            const float g = two ? 1.0f : -1.0f, k = tmin(w * .7f, .45f), z = two ? .03f : -.03f;
            bar(f.m, f.at(z, -g * k, .02f), f.at(z, g * k, H - .01f), .014f, fine ? 8 : 4, DK * 1.6f);
            bar(f.m, f.at(-.20f, g * k, .015f), f.at(.20f, g * k, .015f), .015f, fine ? 8 : 4, DK * 1.6f);
            bar(f.m, f.at(-.19f, g * k, H + .083f), f.at(.16f, g * k, H - .014f), .013f, fine ? 8 : 4, DK * 1.6f);
        }
    if (q.v[RE_WIRE] > .5f) hose(f.m, curve({ f.at(-.20f, w * .6f, H + .06f), f.at(-.27f, w * .62f, H * .8f + .02f), f.at(-.30f, w * .7f, H * .3f + .006f), f.at(-.27f, w * .9f, .006f), f.at(-.12f, w * 1.15f, .006f) }, fine ? 8 : 2), { .0045f }, fine ? 6 : 3, DK);
}
static void drumBox(Fab& f, const Made& q) {
    const bool fine = f.fine, on = q.v[RE_LIT] > .5f;
    const vec3 cs = q.c[0], DK = V(.08f, .08f, .09f), LT = V(.86f, .85f, .81f);
    Rng r(q.seed, 72);
    f.brick(-.15f, .15f, -.20f, .20f, .008f, .055f, cs);
    f.brick(-.145f, .145f, -.195f, .195f, .055f, .058f, cs * .84f);
    f.brick(-.14f, -.07f, -.18f, -.02f, .058f, .066f, DK * 1.6f);
    vec3 s[4] = { f.at(-.078f, -.17f, .0665f), f.at(-.078f, -.03f, .0665f), f.at(-.132f, -.03f, .0665f), f.at(-.132f, -.17f, .0665f) };
    const vec3 shine = f.F;
    f.F = UP;
    screen(f, s, on ? tmax(1, (int)q.v[RE_SHOWS]) : 0, on, q.v[RE_GLITCH], q.c, q.seed, fine ? 32 : 6, 0);
    f.F = shine;
    for (int i = 0; i < 8; i++) knob(f, f.at(-.125f + (i / 4) * .042f, .025f + (i % 4) * .045f, .058f), UP, .0135f, .016f, i == 0 ? q.c[1] : DK * 2.4f);
    for (int j = 0; j < 4; j++) // the pads
        for (int i = 0; i < 4; i++) {
            const bool hit = on && r() < .35f;
            const vec3 c = f.at(-.022f + j * .043f, .035f + i * .043f, .060f);
            f.m.glow = hit;
            pillow(f.m, c, f.R * .0185f, UP * .007f, f.F * .0185f, .3f, 8, fine ? 6 : 2, hit ? (i + j) & 1 ? q.c[1] : q.c[2] : mix(LT, cs, .35f));
            f.m.glow = false;
        }
    for (int j = 0; j < 3; j++)
        for (int i = 0; i < 5; i++) f.brick(-.035f + j * .040f, -.013f + j * .040f, -.18f + i * .038f, -.152f + i * .038f, .058f, .065f, i == 0 && j == 2 ? V(.78f, .16f, .14f) : j == 0 ? DK * 2.2f : LT * .9f);
    f.both(-.13f, .13f, .16f, .185f, 0, .009f, DK);
    if (q.v[RE_WIRE] > .5f) hose(f.m, curve({ f.at(-.15f, .1f, .03f), f.at(-.20f, .11f, .015f), f.at(-.23f, .05f, .004f), f.at(-.20f, -.08f, .004f), f.at(-.26f, -.14f, .004f) }, fine ? 7 : 2), { .0035f }, fine ? 6 : 3, DK);
}
static void arcade(Fab& f, const Made& q) {
    const bool fine = f.fine, on = q.v[RE_LIT] > .5f;
    const vec3 cs = q.c[0], DK = V(.05f, .05f, .07f);
    static const float S[10][2] = { { .30f, 0 }, { .30f, .72f }, { .44f, .86f }, { .44f, .93f }, { .20f, 1.02f }, { .07f, 1.48f }, { .10f, 1.52f }, { .30f, 1.56f }, { .30f, 1.80f }, { .22f, 1.84f } };
    for (int two = 0; two < 2; two++) {
        const float u0 = two ? .31f : -.34f, u1 = u0 + .03f, g = two ? 1.0f : -1.0f;
        for (int i = 0; i + 1 < 10; i++) {
            const float a = S[i][0], b = S[i][1], c = S[i + 1][0], d = S[i + 1][1];
            for (int e = 0; e < 2; e++) {
                const float u = e ? u1 : u0;
                const bool outer = (e == 1) == (two == 1);
                f.m.quad(f.at(-.34f, u, b), f.at(a, u, b), f.at(c, u, d), f.at(-.34f, u, d), outer ? cs : cs * .5f, f.R * (e ? 1.0f : -1.0f));
            }
            f.m.glow = on;
            f.m.quad(f.at(a, u0, b), f.at(a, u1, b), f.at(c, u1, d), f.at(c, u0, d), on ? q.c[1] : q.c[1] * .5f, V(0, .1f, -1));
            f.m.glow = false;
        }
        const float o = two ? .3415f : -.3415f; // a wave down the side
        for (int k = 0; k < 3; k++)
            for (int i = 0; i < (fine ? 14 : 5); i++) {
                const int nn = fine ? 14 : 5;
                auto W = [&](float t, float up) { return f.at(-.32f + t * .58f, o, .24f + k * .13f + up + .13f * sinf(t * 5 + k * .3f)); };
                f.m.quad(W(i / (float)nn, 0), W((i + 1) / (float)nn, 0), W((i + 1) / (float)nn, .075f), W(i / (float)nn, .075f), mix(q.c[1], q.c[2], k * .5f), f.R * g);
            }
    }
    f.brick(-.34f, .28f, -.31f, .31f, .04f, .72f, DK * 2);
    f.brick(-.34f, -.30f, -.31f, .31f, .04f, 1.83f, DK * 2);
    f.brick(-.34f, .24f, -.31f, .31f, 1.80f, 1.835f, cs * .8f);
    f.beam(f.at(.27f, 0, .725f), f.at(.42f, 0, .865f), .62f, .62f, .04f, .04f, DK * 2.5f);
    f.beam(f.at(.43f, 0, .895f), f.at(.19f, 0, .985f), .62f, .62f, .05f, .05f, DK * 2.5f); // where the hands go
    f.beam(f.at(.17f, 0, 1.00f), f.at(.03f, 0, 1.50f), .62f, .62f, .03f, .03f, DK);
    const vec3 lo = f.at(.176f, 0, 1.045f), hi = f.at(.066f, 0, 1.44f), sl = norm(hi - lo), no = norm(cross(sl, f.R)) * (dot(cross(sl, f.R), f.F) < 0 ? -1.0f : 1.0f);
    vec3 s[4] = { lo - f.R * .25f + no * .012f, lo + f.R * .25f + no * .012f, hi + f.R * .25f + no * .012f, hi - f.R * .25f + no * .012f };
    Fab g = f;
    g.F = no;
    screen(g, s, (int)q.v[RE_SHOWS], on, q.v[RE_GLITCH], q.c, q.seed, fine ? 56 : 12, fine ? .008f : 0);
    f.m.glow = on;
    f.brick(.27f, .295f, -.31f, .31f, 1.565f, 1.795f, on ? q.c[2] : q.c[2] * .5f); // the sign on top
    f.brick(.295f, .299f, -.27f, .27f, 1.60f, 1.76f, on ? mix(q.c[1], V(1, 1, 1), .1f) : q.c[1] * .4f);
    for (int i = 0; i < 6; i++) f.brick(.299f, .302f, -.22f + i * .075f, -.165f + i * .075f, 1.635f, 1.635f + (i % 2 ? .06f : .09f), on ? V(1, 1, .95f) : DK * 4);
    f.m.glow = false;
    f.brick(.10f, .29f, -.31f, .31f, 1.53f, 1.57f, DK * 2);
    for (int p = 0; p < 2; p++) {
        const float u = p ? .06f : -.24f;
        const vec3 j = f.at(.32f, u, .955f);
        bar(f.m, j, j + UP * .075f, .007f, fine ? 8 : 4, V(.7f, .7f, .72f));
        orb(f.m, j + UP * .088f, .021f, fine ? 12 : 6, fine ? 8 : 4, [&](vec3) { return p ? q.c[2] : q.c[1]; });
        for (int i = 0; i < 4; i++) turned(f.m, f.at(.345f - (i / 2) * .055f, u + .075f + (i % 2) * .048f + (i / 2) * .012f, .945f + (i / 2) * .021f), norm(f.way(.35f, 0, 1)), { { 0, .019f, DK * 3 }, { .008f, .018f, i & 1 ? q.c[1] : q.c[2] }, { .016f, .013f, i & 1 ? q.c[1] : q.c[2] }, { .016f, 0, DK } }, fine ? 12 : 5);
    }
    f.brick(.28f, .292f, -.15f, .15f, .22f, .52f, DK * 3.5f); // coins
    for (int two = 0; two < 2; two++) {
        const float u = two ? .035f : -.105f;
        f.brick(.292f, .300f, u, u + .07f, .36f, .47f, DK * 1.4f);
        f.m.glow = on;
        f.brick(.300f, .304f, u + .018f, u + .052f, .40f, .45f, on ? V(1, .35f, .2f) : V(.3f, .1f, .08f));
        f.m.glow = false;
        f.brick(.292f, .298f, u + .01f, u + .06f, .25f, .31f, DK);
    }
}
static void record(Fab& f, vec3 c, vec3 ax, float r, vec3 label, float t) {
    const vec3 A_ = V(.035f, .035f, .04f), B = V(.085f, .085f, .095f);
    std::vector<Turn> p = { { -t, 0, A_ }, { -t, r, A_ }, { 0, r, B } };
    const int n = f.fine ? 7 : 2;
    for (int i = 0; i < n; i++) p.push_back({ t * .1f, r * (.96f - .56f * i / n), i & 1 ? B : A_ });
    p.push_back({ t * .1f, r * .36f, label });
    p.push_back({ t * .2f, r * .345f, label });
    p.push_back({ t * .2f, r * .12f, label * .75f });
    p.push_back({ t * .2f, r * .03f, V(.8f, .8f, .8f) });
    p.push_back({ t * 3, r * .02f, V(.8f, .8f, .8f) });
    p.push_back({ t * 3, 0, V(.8f, .8f, .8f) });
    turned(f.m, c, ax, p, f.fine ? 48 : 14);
}
static void turntable(Fab& f, const Made& q) {
    const bool fine = f.fine, on = q.v[RE_LIT] > .5f;
    const vec3 cs = q.c[0], SI = V(.76f, .77f, .79f), DK = V(.08f, .08f, .09f);
    f.brick(-.175f, .175f, -.225f, .225f, .03f, .095f, cs);
    f.brick(-.170f, .170f, -.220f, .220f, .095f, .098f, mix(cs, SI, .35f));
    for (int i = 0; i < 4; i++) turned(f.m, f.at(i & 1 ? .13f : -.13f, i & 2 ? .18f : -.18f, 0), UP, { { 0, .026f, DK }, { .022f, .028f, SI }, { .034f, .022f, SI } }, fine ? 14 : 6);
    const vec3 c = f.at(0, -.045f, .098f);
    turned(f.m, c, UP, { { 0, .160f, SI }, { .006f, .162f, DK }, { .010f, .162f, SI }, { .017f, .160f, SI }, { .019f, 0, DK } }, fine ? 48 : 14);
    if (fine)
        for (int i = 0; i < 60; i++) {
            const float a = i * 2 * PI / 60;
            grow::brick(f.m, c + V(cosf(a), 0, sinf(a)) * .1622f + UP * .0082f, V(-sinf(a), 0, cosf(a)) * .0025f, UP * .0015f, V(cosf(a), 0, sinf(a)) * .001f, SI * 1.2f);
        }
    record(f, c + UP * .022f, UP, .150f, q.c[1], .003f);
    const vec3 piv = f.at(-.10f, .165f, .098f); // the arm
    turned(f.m, piv, UP, { { 0, .040f, SI }, { .010f, .038f, SI }, { .012f, .022f, DK * 2 }, { .035f, .020f, SI }, { .050f, .012f, SI }, { .050f, 0, SI } }, fine ? 20 : 8);
    const vec3 tip = f.at(.062f, .035f, .126f), k = piv + UP * .042f;
    hose(f.m, curve({ k - norm(tip - k) * .055f, k, f.at(.0f, .152f, .142f), f.at(.045f, .085f, .138f), tip }, fine ? 8 : 2), { .0042f }, fine ? 7 : 4, SI);
    turned(f.m, k - norm(tip - k) * .055f, norm(tip - k), { { -.012f, 0, DK * 2 }, { -.012f, .015f, DK * 2 }, { .016f, .015f, DK * 2 }, { .016f, 0, DK } }, fine ? 14 : 6);
    grow::brick(f.m, tip - UP * .002f, norm(f.way(.5f, -.7f, 0)) * .016f, norm(f.way(.7f, .5f, 0)) * .007f, UP * .004f, DK);
    f.brick(.03f, .155f, .195f, .203f, .098f, .0995f, DK);
    f.brick(.085f, .097f, .186f, .212f, .098f, .108f, SI);
    turned(f.m, f.at(.135f, -.195f, .098f), UP, { { 0, .018f, SI }, { .014f, .017f, SI }, { .014f, 0, DK * 2 } }, fine ? 18 : 7);
    f.m.glow = on;
    turned(f.m, f.at(.13f, -.155f, .098f), UP, { { 0, .006f, q.c[2] }, { .018f, .004f, q.c[2] }, { .020f, 0, q.c[2] } }, fine ? 8 : 4);
    f.m.glow = false;
    f.brick(.142f, .160f, -.125f, -.090f, .098f, .104f, SI * .9f);
    f.brick(.142f, .160f, -.082f, -.047f, .098f, .104f, SI * .9f);
}
static void windowsAt(Fab& f, const Made& q) { // a message that would not close
    const bool fine = f.fine, on = q.v[RE_LIT] > .5f;
    const int n = (int)q.v[RE_MANY];
    const vec3 G = V(.77f, .76f, .74f), DK = V(.10f, .10f, .12f);
    Rng r(q.seed, 73);
    f.m.glow = on;
    for (int k = 0; k < n; k++) {
        const float wild = q.v[RE_GLITCH], u = k * .13f + r(-1, 1) * wild * .35f, h = (n - 1 - k) * .11f + r(-1, 1) * wild * .25f, s = k * .055f;
        const float w = .5f, t = .31f;
        auto B = [&](float s0, float s1, float a0, float a1, float b0, float b1, vec3 c) { f.brick(s + s0, s + s1, u + a0, u + a1, h + b0, h + b1, c); };
        B(0, .012f, 0, w, 0, t, G);
        B(.010f, .0135f, 0, w, t - .006f, t, V(1, 1, 1));
        B(.010f, .0135f, 0, .006f, 0, t, V(1, 1, 1));
        B(.010f, .0135f, w - .006f, w, 0, t, G * .5f);
        B(.010f, .0135f, 0, w, 0, .006f, G * .5f);
        const int bars_ = fine ? 12 : 4;
        for (int i = 0; i < bars_; i++) B(.011f, .014f, lerpf(.012f, w - .012f, i / (float)bars_), lerpf(.012f, w - .012f, (i + 1) / (float)bars_), t - .052f, t - .012f, mix(q.c[1], q.c[2], i / (float)(bars_ - 1)));
        B(.0135f, .0145f, .024f, .17f, t - .037f, t - .027f, V(1, 1, 1));
        B(.0135f, .016f, w - .050f, w - .018f, t - .047f, t - .017f, G);
        if (fine) {
            for (int two = 0; two < 2; two++) f.beam(f.at(s + .017f, u + w - .042f, h + t - (two ? .040f : .024f)), f.at(s + .017f, u + w - .026f, h + t - (two ? .024f : .040f)), .002f, .002f, .004f, .004f, DK);
            for (int i = 0; i < 2; i++) B(.0135f, .016f, w - .092f - i * .035f, w - .060f - i * .035f, t - .047f, t - .017f, G);
        }
        turned(f.m, f.at(s + .012f, u + .082f, h + .165f), f.F, { { 0, .042f, V(.80f, .13f, .13f) }, { .003f, .040f, V(.86f, .16f, .15f) }, { .003f, 0, DK } }, fine ? 22 : 8);
        for (int two = 0; two < 2; two++) f.beam(f.at(s + .016f, u + .066f, h + (two ? .149f : .181f)), f.at(s + .016f, u + .098f, h + (two ? .181f : .149f)), .003f, .003f, .009f, .009f, V(1, 1, 1));
        for (int i = 0; i < 3; i++) B(.012f, .013f, .150f, .150f + (i == 2 ? .17f : .30f) - .06f * r(), .192f - i * .027f, .201f - i * .027f, DK);
        B(.012f, .0155f, .19f, .31f, .030f, .072f, G * .45f);
        B(.012f, .0165f, .193f, .307f, .033f, .069f, G * 1.02f);
        B(.0165f, .0172f, .235f, .265f, .047f, .056f, DK);
    }
    f.m.glow = false;
}
static void reelMachine(Fab& f, const Made& q) {
    const bool fine = f.fine, on = q.v[RE_LIT] > .5f;
    const vec3 cs = q.c[0], SI = V(.74f, .75f, .77f), DK = V(.07f, .07f, .08f), TAPE = V(.24f, .14f, .10f);
    f.brick(-.12f, .06f, -.23f, .23f, .01f, .47f, V(.36f, .22f, .13f));
    f.brick(.06f, .070f, -.222f, .222f, .018f, .462f, cs);
    const float a0 = q.seed * .7f;
    for (int two = 0; two < 2; two++) {
        const vec3 c = f.at(.070f, two ? .112f : -.112f, .340f);
        const float pack = two ? .058f : .088f;
        turned(f.m, c, f.F, { { 0, .015f, DK }, { .012f, .104f, SI * .7f }, { .013f, pack, TAPE }, { .022f, pack, TAPE }, { .022f, .034f, SI }, { .026f, .030f, SI }, { .026f, .010f, DK }, { .036f, .008f, SI }, { .036f, 0, SI } }, fine ? 40 : 12);
        for (int k = 0; k < 3; k++) { // spokes and rim of the front side
            const float a = a0 + k * 2 * PI / 3 + two;
            const vec3 d = f.way(0, cosf(a), sinf(a)), e = f.way(0, -sinf(a), cosf(a));
            const vec3 i0 = c + f.F * .025f + d * .028f, o0 = c + f.F * .025f + d * .100f;
            f.m.quad(i0 - e * .012f, i0 + e * .012f, o0 + e * .032f, o0 - e * .032f, SI, f.F);
        }
        ringAt(f.m, c + f.F * .025f, f.R, UP, .101f, .0036f, fine ? 40 : 12, fine ? 5 : 3, SI);
        f.m.glow = on;
        const float u = two ? .015f : -.095f; // meters
        f.brick(.070f, .076f, u, u + .080f, .055f, .105f, on ? mix(q.c[2], V(1, 1, .9f), .45f) : V(.5f, .48f, .42f));
        f.m.glow = false;
        const float w = -.6f + 1.1f * spot(two, 5, 1, q.seed);
        f.beam(f.at(.077f, u + .04f, .058f), f.at(.077f, u + .04f + sinf(w) * .036f, .058f + cosf(w) * .036f), .001f, .001f, .0016f, .0016f, DK);
    }
    f.brick(.070f, .100f, -.075f, .075f, .165f, .215f, SI); // the heads
    f.brick(.100f, .103f, -.068f, .068f, .171f, .209f, cs * .8f);
    for (int two = 0; two < 2; two++) {
        const float g = two ? 1.0f : -1.0f;
        turned(f.m, f.at(.070f, g * .120f, .195f), f.F, { { 0, .013f, SI }, { .030f, .013f, SI }, { .030f, 0, DK } }, fine ? 14 : 6);
        f.beam(f.at(.088f, g * .116f, .183f), f.at(.088f, g * .19f, .30f), .010f, .010f, .0012f, .0012f, TAPE);
        f.beam(f.at(.088f, g * .116f, .183f), f.at(.088f, g * .07f, .180f), .010f, .010f, .0012f, .0012f, TAPE);
    }
    for (int i = 0; i < 4; i++) knob(f, f.at(.070f, (i < 2 ? -.195f : .135f) + (i & 1) * .055f, .080f), f.F, .020f, .020f, i == 3 ? q.c[1] : SI * .85f);
    for (int i = 0; i < 6; i++) f.brick(.070f, .082f, -.085f + i * .030f, -.060f + i * .030f, .125f, .143f, i == 5 ? V(.75f, .15f, .12f) : DK * 2.5f);
    f.both(-.10f, .05f, .16f, .20f, 0, .012f, DK);
}
static void retro(const Made& q, Mold& out, bool fine) {
    const float* v = q.v;
    const int what = (int)v[RE_WHAT], many = (int)v[RE_MANY];
    Mold m;
    m.keep = out.keep;
    Made k = q;
    k.c[0] = mix(q.c[0], V(.72f, .62f, .40f), v[RE_WORN] * .30f);
    Fab f = bench(m, fine, q.seed, tmax(0.0f, v[RE_WORN] - .4f) * .8f);
    Rng r(q.seed, 70);
    if (what == RT_COMPUTER) computer(f, k);
    else if (what == RT_TV) {
        int at = 0;
        for (int row = 0, wide = many < 2 ? 1 : many < 4 ? 2 : many < 6 ? 3 : 4; at < many; row++, wide = tmax(1, wide - (many > 6 ? row > 1 : 1)))
            for (int i = 0; i < wide && at < many; i++, at++) {
                Fab g = f.turned(r(-.05f, .05f), (i - (wide - 1) * .5f) * 1.09f + (many > 1 ? r(-.03f, .03f) : 0), row * .80f, many > 1 ? r(-.16f, .16f) : 0);
                Made own = k;
                if (at) own.c[0] = mix(k.c[0], r() < .5f ? V(.34f, .20f, .12f) : V(.16f, .16f, .18f), r(.2f, .9f));
                television(g, own, at, tmax(6, (int)((fine ? 56 : 14) / sqrtf((float)many))));
            }
        if (many == 1) {
            for (int two = 0; two < 2; two++) bar(m, f.at(-.05f, two ? .04f : -.04f, .80f), f.at(-.10f, two ? .36f : -.30f, 1.32f), .006f, fine ? 6 : 3, V(.75f, .75f, .78f));
            turned(m, f.at(-.05f, 0, .80f), UP, { { 0, .09f, V(.1f, .1f, .1f) }, { .03f, .06f, V(.1f, .1f, .1f) }, { .04f, 0, V(.1f, .1f, .1f) } }, fine ? 16 : 6);
        }
        if (v[RE_STAND] > .5f)
            for (int i = 0; i < 4; i++) {
                const float w = (many < 2 ? 1 : many < 4 ? 2 : many < 6 ? 3 : 4) * .5f;
                hose(m, { f.at(i & 1 ? .20f : -.16f, i & 2 ? w * .8f : -w * .8f, .02f), f.at(i & 1 ? .30f : -.26f, i & 2 ? w * .94f : -w * .94f, -.42f) }, { .030f, .016f }, fine ? 10 : 4, V(.34f, .20f, .12f));
            }
        if (v[RE_WIRE] > .5f) hose(m, curve({ f.at(-.42f, .1f, .3f), f.at(-.56f, .12f, .12f), f.at(-.55f, .3f, .012f), f.at(-.35f, .62f, .012f), f.at(-.1f, .75f, .012f) }, fine ? 8 : 2), { .010f }, fine ? 6 : 3, V(.08f, .08f, .09f));
    } else if (what == RT_BOOMBOX) boombox(f, k);
    else if (what == RT_CASSETTE || what == RT_VHS || what == RT_FLOPPY) {
        const float th = what == RT_CASSETTE ? .0156f : what == RT_VHS ? .0268f : .0046f, tall = what == RT_CASSETTE ? .064f : what == RT_VHS ? .103f : .094f;
        const bool few = !fine && many > 5;
        for (int i = 1; i < many; i++) { // a pile of them, and the first one leans on it
            Mold one;
            one.keep = m.keep;
            Fab g = bench(one, fine && many < 6, q.seed, 0);
            tapeAt(g, k, i, what);
            leanBack(one, PI * .5f);
            const float a = r(-.35f, .35f), c = cosf(a), s = sinf(a), y = (i - .5f) * th;
            size_t t = 0;
            for (Vtx x : one.v) {
                if (few && t++ >= 36) break;
                const float px = x.p[0], pz = x.p[2] - tall * .5f, nx = x.n[0], nz = x.n[2];
                x.p[0] = px * c - pz * s, x.p[2] = px * s + pz * c + tall * .55f, x.p[1] += y;
                x.n[0] = (int8_t)(nx * c - nz * s), x.n[2] = (int8_t)(nx * s + nz * c);
                m.v.push_back(x);
            }
        }
        Mold one;
        one.keep = m.keep;
        Fab g = bench(one, fine, q.seed, v[RE_WORN] * .1f);
        tapeAt(g, k, 0, what);
        leanBack(one, many > 1 ? .22f : 0);
        for (Vtx x : one.v) {
            if (many > 1) x.p[2] -= tall * .22f;
            m.v.push_back(x);
        }
    } else if (what == RT_SYNTH) keysOf(f, k);
    else if (what == RT_DRUMS) drumBox(f, k);
    else if (what == RT_ARCADE) arcade(f, k);
    else if (what == RT_TURNTABLE) turntable(f, k);
    else if (what == RT_WINDOWS) windowsAt(f, k);
    else reelMachine(f, k);
    const bool flat = what == RT_SYNTH || what == RT_DRUMS || what == RT_TURNTABLE; // those are tipped up toward you instead
    leanBack(m, v[RE_LEAN] * PI / (flat ? -180 : 180));
    putDown(m, out, v[RE_SIZE], q.seed);
}

// ---- neon: lines on a plane, bent out of glass tube
static const char* const NEONS[] = { "palm", "triangle", "heart", "lightning", "arrow", "star", "cocktail", "flamingo", "waves", "diamond", "moon", "saxophone", "scissors", "eye", "music note", "\"open\"", "\"barber\"", "\"lounge\"", "\"dream\"", "\"night\"" };
static const char* const BEHINDS[] = { "nothing", "board", "frame", "brick wall" };
static const char* const HOLDS[] = { "nothing", "posts", "chains" };
enum { NE_WHAT, NE_SIZE, NE_THICK, NE_ECHO, NE_APART, NE_BEHIND, NE_HOLD, NE_BROKEN, NE_LIT };
static const Knob NEON[] = {
    { "shape", 0, 19, 1, 0, NEONS },
    { "size, m", .2f, 40, .05f, 0, 0 },
    { "tube", .3f, 3, .01f, 0, 0 },
    { "repeated behind", 0, 6, 1, 0, 0 },
    { "how far behind", 0, 1, .01f, 0, 0 },
    { "behind it", 0, 3, 1, "where it hangs", BEHINDS },
    { "held by", 0, 2, 1, 0, HOLDS },
    { "burned out", 0, 1, .01f, "power", 0 },
    { "power", 0, 1, 1, 0, LIT },
};
struct Stroke {
    std::vector<vec3> p;
    int col;
};
static const char* letterOf(char c) { // how a sign maker would bend it, on a grid 4 wide and 6 high
    switch (c) {
    case 'a': return "002640|1232";
    case 'b': return "0006364544330333424130 00";
    case 'd': return "0006264542200 0";
    case 'e': return "46060040|0333";
    case 'g': return "453616050110304143 23";
    case 'h': return "0006|4046|0343";
    case 'i': return "2026";
    case 'l': return "060040";
    case 'm': return "0006234640";
    case 'n': return "00064046";
    case 'o': return "103041453616050110";
    case 'p': return "00063645443303";
    case 'r': return "00063645443303|2340";
    case 't': return "0646|2026";
    case 'u': return "060110304146";
    }
    return "";
}
static std::vector<Stroke> strokes(int what) { // about 2 high, round the middle
    std::vector<Stroke> o;
    auto P = [](float x, float y) { return V(x, y, 0); };
    auto line = [&](std::vector<vec3> p, int col) { o.push_back({ p, col }); };
    auto bent = [&](std::vector<vec3> p, int col) { o.push_back({ curve(p, 6), col }); };
    auto arc = [&](float x, float y, float rx, float ry, float a, float b, int n, int col) {
        std::vector<vec3> p;
        for (int i = 0; i <= n; i++) p.push_back(P(x + rx * cosf(lerpf(a, b, i / (float)n)), y + ry * sinf(lerpf(a, b, i / (float)n))));
        o.push_back({ p, col });
    };
    switch (what) {
    case 0:
        bent({ P(-.12f, -1), P(-.10f, -.5f), P(.0f, 0), P(.10f, .42f) }, 1);
        bent({ P(.08f, -1), P(.07f, -.5f), P(.13f, 0), P(.18f, .40f) }, 1);
        for (int i = 0; i < 7; i++) {
            static const float E[7][4] = { { -.45f, .72f, -.80f, .20f }, { -.30f, .92f, -.72f, .72f }, { .0f, .95f, -.22f, 1.10f }, { .38f, .95f, .60f, 1.05f }, { .62f, .85f, 1.02f, .58f }, { .58f, .60f, .92f, .10f }, { -.20f, .45f, -.42f, -.08f } };
            bent({ P(.14f, .44f), P(E[i][0], E[i][1]), P(E[i][2], E[i][3]) }, 0);
        }
        arc(.05f, -1.02f, .6f, .09f, 0, PI, 10, 1);
        break;
    case 1: line({ P(0, 1), P(1.08f, -.87f), P(-1.08f, -.87f), P(0, 1) }, 0), line({ P(0, .62f), P(.75f, -.67f), P(-.75f, -.67f), P(0, .62f) }, 1); break;
    case 2:
        for (int k = 0; k < 2; k++) {
            std::vector<vec3> p;
            const float s = k ? .68f : 1;
            for (int i = 0; i <= 44; i++) {
                const float t = 2 * PI * i / 44, a = sinf(t);
                p.push_back(P(s * a * a * a, s * (.8125f * cosf(t) - .3125f * cosf(2 * t) - .125f * cosf(3 * t) - .0625f * cosf(4 * t)) + .08f));
            }
            o.push_back({ p, k });
        }
        break;
    case 3: line({ P(.28f, 1), P(-.48f, -.08f), P(-.04f, -.08f), P(-.26f, -1), P(.52f, .22f), P(.08f, .22f), P(.28f, 1) }, 0); break;
    case 4:
        line({ P(-1.2f, .28f), P(.35f, .28f), P(.35f, .65f), P(1.25f, 0), P(.35f, -.65f), P(.35f, -.28f), P(-1.2f, -.28f), P(-1.2f, .28f) }, 0);
        for (int i = 0; i < 3; i++) line({ P(-.95f + i * .38f, .13f), P(-.80f + i * .38f, 0), P(-.95f + i * .38f, -.13f) }, 1);
        break;
    case 5:
        for (int k = 0; k < 2; k++) {
            std::vector<vec3> p;
            for (int i = 0; i <= 10; i++) p.push_back(P(sinf(i * PI / 5), cosf(i * PI / 5)) * ((i & 1 ? .42f : 1) * (k ? .62f : 1)));
            line(p, k);
        }
        break;
    case 6:
        line({ P(-.85f, .75f), P(0, -.12f), P(.85f, .75f), P(-.85f, .75f) }, 0);
        line({ P(0, -.12f), P(0, -.95f) }, 0);
        line({ P(-.45f, -.97f), P(.45f, -.97f) }, 0);
        line({ P(-.60f, .50f), P(.60f, .50f) }, 1);
        arc(.18f, .30f, .11f, .11f, 0, 2 * PI, 12, 1);
        line({ P(.24f, .39f), P(.62f, 1.08f) }, 1);
        break;
    case 7:
        bent({ P(-.62f, .62f), P(-.50f, .82f), P(-.28f, .95f), P(-.10f, .82f), P(-.14f, .58f), P(-.34f, .34f), P(-.40f, .10f), P(-.20f, -.12f), P(.20f, -.16f), P(.62f, .02f), P(.88f, .26f), P(.50f, .34f), P(.10f, .30f), P(-.12f, .08f) }, 0);
        line({ P(-.62f, .62f), P(-.66f, .44f), P(-.48f, .66f) }, 1);
        bent({ P(.08f, .16f), P(.34f, .06f), P(.62f, .16f) }, 0);
        line({ P(.10f, -.15f), P(.10f, -1), P(-.10f, -1) }, 1);
        line({ P(.24f, -.14f), P(.46f, -.52f), P(.16f, -.68f) }, 1);
        arc(-.28f, .78f, .02f, .02f, 0, 2 * PI, 5, 1);
        break;
    case 8:
        for (int k = 0; k < 4; k++) {
            std::vector<vec3> p;
            for (int i = 0; i <= 36; i++) p.push_back(P(-1.3f + 2.6f * i / 36, .6f - k * .40f + .16f * sinf(i * PI / 6 + k * .7f)));
            o.push_back({ p, k & 1 });
        }
        break;
    case 9:
        line({ P(-.6f, .7f), P(.6f, .7f), P(1, .25f), P(0, -1), P(-1, .25f), P(-.6f, .7f) }, 0);
        line({ P(-1, .25f), P(1, .25f) }, 1);
        line({ P(-.6f, .7f), P(-.36f, .25f), P(0, -1), P(.36f, .25f), P(.6f, .7f) }, 1);
        line({ P(-.36f, .25f), P(0, .7f), P(.36f, .25f) }, 1);
        break;
    case 10: {
        std::vector<vec3> p;
        for (int i = 0; i <= 26; i++) p.push_back(P(cosf(lerpf(.95f, 5.33f, i / 26.0f)), sinf(lerpf(.95f, 5.33f, i / 26.0f))));
        for (int i = 0; i <= 18; i++) p.push_back(P(.55f + .815f * cosf(lerpf(4.70f, 1.58f, i / 18.0f)), .815f * sinf(lerpf(4.70f, 1.58f, i / 18.0f))));
        o.push_back({ p, 0 });
        for (int k = 0; k < 2; k++) {
            const float x = k ? .85f : .45f, y = k ? -.25f : .30f, s = k ? .13f : .20f;
            line({ P(x, y + s), P(x + s * .28f, y + s * .28f), P(x + s, y), P(x + s * .28f, y - s * .28f), P(x, y - s), P(x - s * .28f, y - s * .28f), P(x - s, y), P(x - s * .28f, y + s * .28f), P(x, y + s) }, 1);
        }
        break;
    }
    case 11:
        bent({ P(-.72f, .86f), P(-.50f, 1.0f), P(-.28f, .92f), P(-.16f, .60f), P(-.02f, -.40f), P(.10f, -.84f), P(.42f, -.98f), P(.70f, -.76f), P(.72f, -.35f), P(.92f, .05f) }, 0);
        bent({ P(.92f, .05f), P(.60f, .10f), P(.30f, -.04f), P(.42f, -.30f), P(.40f, -.62f), P(.30f, -.60f), P(.22f, -.30f), P(.02f, .66f), P(-.10f, .96f) }, 0);
        for (int i = 0; i < 4; i++) arc(-.01f + i * .055f, .42f - i * .24f, .055f, .055f, 0, 2 * PI, 8, 1);
        line({ P(-.72f, .86f), P(-.86f, .78f) }, 1);
        break;
    case 12:
        for (int k = 0; k < 2; k++) {
            const float g = k ? 1.0f : -1.0f;
            line({ P(g * .22f, -.42f), P(-g * .42f, 1), P(-g * .12f, .30f), P(g * .34f, -.40f) }, 0);
            arc(g * .42f, -.70f, .25f, .30f, 0, 2 * PI, 18, 1);
        }
        arc(0, .02f, .04f, .04f, 0, 2 * PI, 6, 1);
        break;
    case 13:
        bent({ P(-1.2f, 0), P(-.6f, .48f), P(0, .62f), P(.6f, .48f), P(1.2f, 0), P(.6f, -.44f), P(0, -.56f), P(-.6f, -.44f), P(-1.2f, 0) }, 0);
        arc(0, .02f, .36f, .36f, 0, 2 * PI, 24, 1);
        arc(0, .02f, .13f, .13f, 0, 2 * PI, 12, 1);
        for (int i = 0; i < 5; i++) line({ P(-.7f + i * .35f, i == 2 ? .80f : i % 4 ? .74f : .58f), P(-.86f + i * .43f, i == 2 ? 1.05f : i % 4 ? .97f : .78f) }, 0);
        break;
    case 14:
        line({ P(-.42f, -.62f), P(-.42f, .80f), P(.62f, 1), P(.62f, -.42f) }, 0);
        line({ P(-.42f, .56f), P(.62f, .76f) }, 0);
        arc(-.66f, -.68f, .25f, .19f, 0, 2 * PI, 16, 1);
        arc(.38f, -.48f, .25f, .19f, 0, 2 * PI, 16, 1);
        break;
    default: {
        static const char* const WORD[5] = { "open", "barber", "lounge", "dream", "night" };
        const std::string w = WORD[tmin(4, what - 15)];
        const float k = .16f, step = 5.5f * k, x0 = -(step * w.size() - 1.5f * k) * .5f;
        for (size_t i = 0; i < w.size(); i++) {
            std::vector<vec3> p;
            int digit = 0, first = 0;
            for (const char* c = letterOf(w[i]);; c++) {
                if (*c >= '0' && *c <= '9') {
                    if (digit++ & 1) p.push_back(P(x0 + step * i + first * k, (*c - '0' - 3) * k * 1.25f));
                    else first = *c - '0';
                } else if (*c == '|' || !*c) {
                    if (p.size() > 1) o.push_back({ p, 0 });
                    p.clear();
                }
                if (!*c) break;
            }
        }
        const float e = step * w.size() * .5f + .1f;
        line({ P(-e, -.86f), P(e, -.86f) }, 1);
        line({ P(-e, .86f), P(e, .86f) }, 1);
    }
    }
    return o;
}
static void neon(const Made& q, Mold& out, bool fine) {
    const float* v = q.v;
    Mold m;
    m.keep = out.keep;
    Rng r(q.seed, 80);
    const std::vector<Stroke> all = strokes((int)v[NE_WHAT]);
    const int echo = (int)v[NE_ECHO], behind = (int)v[NE_BEHIND], hold = (int)v[NE_HOLD];
    const bool on = v[NE_LIT] > .5f;
    const float R = .030f * v[NE_THICK], gap = .06f + .50f * v[NE_APART];
    float x0 = 9, x1 = -9, y0 = 9, y1 = -9;
    size_t pts = 0;
    for (const Stroke& s : all)
        for (vec3 p : s.p) x0 = tmin(x0, p.x), x1 = tmax(x1, p.x), y0 = tmin(y0, p.y), y1 = tmax(y1, p.y), pts++;
    const vec3 mid = V((x0 + x1) * .5f, (y0 + y1) * .5f, 0), DK = V(.10f, .10f, .12f);
    auto W = [&](vec3 p, int e) { return V(-(p.x - mid.x), p.y - mid.y, 0) * powf(.90f, (float)e) + V(0, 0, e * gap); };
    const int room = fine ? 11500 : 1500, sides = fine ? tmax(3, tmin(8, room / (int)(pts * 2 * (echo + 1)))) : 3; // so that much glass stays cheap
    const int skip = tmax(1, (int)ceilf(pts * 2.0f * sides * (echo + 1) / room));
    for (int e = 0; e <= echo; e++)
        for (size_t i = 0; i < all.size(); i++) {
            const Stroke& s = all[i];
            std::vector<vec3> p;
            const int by = s.p.size() > 8 ? skip : 1;
            for (size_t j = 0; j < s.p.size(); j++)
                if (j % by == 0 || j + 1 == s.p.size()) p.push_back(W(s.p[j], e));
            const bool dead = !on || r() < v[NE_BROKEN];
            const float dim = powf(.72f, (float)e);
            const vec3 c = mix(q.c[s.col], q.c[1 - s.col], e / (echo + 1.0f) * .8f);
            m.glow = !dead;
            hose(m, p, { R }, sides, dead ? mix(c, V(.55f, .55f, .58f), .7f) * .7f : mix(c, V(1, 1, 1), e ? 0 : .22f) * dim);
            m.glow = false;
            if (fine && !e && behind) // little feet of glass
                for (size_t j = 0; j < p.size(); j += tmax((size_t)1, p.size() - 1)) bar(m, p[j], p[j] + V(0, 0, .09f + echo * gap), R * .5f, 4, DK * 3);
        }
    const float pad = .24f, a = (x1 - x0) * .5f + pad, b = (y1 - y0) * .5f + pad, z = echo * gap + .09f + R;
    if (behind == 1) {
        m.box(V(-a, -b, z), V(a, b, z + .07f), q.c[2]);
        m.box(V(-a - .03f, -b - .03f, z + .03f), V(a + .03f, b + .03f, z + .10f), q.c[2] * .6f);
    } else if (behind == 2) {
        for (int i = 0; i < 2; i++) {
            const float g = i ? 1.0f : -1.0f;
            m.box(V(g * a - .04f, -b - .04f, z - .02f), V(g * a + .04f, b + .04f, z + .06f), q.c[2]);
            m.box(V(-a, g * b - .04f, z - .02f), V(a, g * b + .04f, z + .06f), q.c[2]);
            bar(m, V(-a, g * b * .33f, z + .03f), V(a, g * b * .33f, z + .03f), .018f, fine ? 6 : 3, q.c[2] * .7f);
        }
    } else if (behind == 3) {
        const int rows = fine ? tmin(16, (int)(b * 2 / .15f) + 1) : 5, cols = fine ? tmin(14, (int)(a * 2 / .34f) + 1) : 4;
        const float h = b * 2 / rows, w = a * 2 / cols;
        m.box(V(-a, -b, z + .03f), V(a, b, z + .22f), q.c[2] * .55f);
        for (int j = 0; j < rows; j++)
            for (int i = 0; i <= cols; i++) {
                const float o = j & 1 ? .5f : 0, l = tmax(-a, -a + (i - o) * w), e = tmin(a, -a + (i + 1 - o) * w);
                if (e - l < w * .1f) continue;
                m.box(V(l + .012f, -b + j * h + .012f, z + r(0, .02f)), V(e - .012f, -b + (j + 1) * h - .012f, z + .06f), q.c[2] * r(.78f, 1.12f));
            }
    }
    if (hold == 1) {
        for (int i = 0; i < 2; i++) {
            const float g = i ? 1.0f : -1.0f;
            m.box(V(g * a * .72f - .045f, -b - 1.5f, z + .06f), V(g * a * .72f + .045f, behind ? b * .8f : -b + pad * .6f, z + .15f), DK * 1.5f);
            m.box(V(g * a * .72f - .16f, -b - 1.5f, z - .06f), V(g * a * .72f + .16f, -b - 1.45f, z + .27f), DK * 1.5f);
        }
        if (behind != 3 && behind != 1) m.box(V(-a * .76f, -b + pad * .4f, z + .02f), V(a * .76f, -b + pad * .65f, z + .10f), DK * 1.5f);
    } else if (hold == 2) {
        const int links = fine ? 9 : 3;
        for (int i = 0; i < 2; i++)
            for (int k = 0; k < links; k++) {
                const float t = 1.0f / links, x = (i ? 1.0f : -1.0f) * a * .7f, y = b + (behind ? 0 : -pad) + t * (k + .5f);
                if (fine) ringAt(m, V(x, y, z + .05f), k & 1 ? V(0, 0, .55f) : V(.55f, 0, 0), UP, t * .60f, .011f, 9, 4, DK * 4);
                else bar(m, V(x, y - t * .5f, z + .05f), V(x, y + t * .5f, z + .05f), .014f, 3, DK * 4);
            }
        m.box(V(-a * .8f, b + (behind ? 0 : -pad) + 1, z), V(a * .8f, b + (behind ? 0 : -pad) + 1.06f, z + .10f), DK * 2);
    }
    putDown(m, out, v[NE_SIZE], q.seed);
}

// ---- places and things out of a dream
static const char* const DREAMS[] = { "leaping dolphin", "pool", "checkered floor", "grid hills", "pyramid", "row of arches", "fountain", "stairs to nowhere", "light tunnel", "chrome ring", "door in the open", "soda can", "water bottle", "wire cube", "wedge car" };
enum { DR_DOLPHIN, DR_POOL, DR_CHECKS, DR_HILLS, DR_PYRAMID, DR_ARCHES, DR_FOUNTAIN, DR_STAIRS, DR_TUNNEL, DR_RING, DR_DOOR, DR_CAN, DR_BOTTLE, DR_CUBE, DR_CAR };
enum { DM_WHAT, DM_SIZE, DM_MANY, DM_CELLS, DM_TALL, DM_WILD, DM_LIT };
static const Knob DREAM[] = {
    { "what", 0, 14, 1, 0, DREAMS },
    { "size, m", .1f, 200, .05f, 0, 0 },
    { "how many", 1, 12, 1, 0, 0 },
    { "tiles across", 2, 20, 1, 0, 0 },
    { "stretched up", .3f, 3, .01f, 0, 0 },
    { "uneven", 0, 1, .01f, 0, 0 },
    { "glows", 0, 1, 1, 0, NOYES },
};
static void checks(Mold& m, float x0, float x1, float z0, float z1, float y, int nx, int nz, vec3 a, vec3 b) {
    for (int j = 0; j < nz; j++)
        for (int i = 0; i < nx; i++)
            m.quad(V(lerpf(x0, x1, i / (float)nx), y, lerpf(z0, z1, j / (float)nz)), V(lerpf(x0, x1, (i + 1) / (float)nx), y, lerpf(z0, z1, j / (float)nz)), V(lerpf(x0, x1, (i + 1) / (float)nx), y, lerpf(z0, z1, (j + 1) / (float)nz)), V(lerpf(x0, x1, i / (float)nx), y, lerpf(z0, z1, (j + 1) / (float)nz)), (i + j) & 1 ? a : b, UP);
}
static void dolphin(const Made& q, Mold& m, bool fine) { // it leaps toward -z
    vec3 P[8];
    static const float SZ[8] = { -.86f, -.66f, -.42f, -.10f, .22f, .52f, .76f, .93f }, SY[8] = { 1.10f, 1.22f, 1.33f, 1.36f, 1.25f, 1.02f, .74f, .48f }, SR[8] = { .035f, .125f, .185f, .205f, .185f, .130f, .070f, .035f };
    for (int i = 0; i < 8; i++) P[i] = V(0, SY[i], SZ[i]);
    auto f = [&](vec3 p, float) {
        const vec3 a = V(fabsf(p.x), p.y, p.z);
        float d = 1e9f;
        for (int i = 1; i < 7; i++) d = melt(d, pill(V(p.x * 1.08f, p.y, p.z), P[i], P[i + 1], SR[i], SR[i + 1]), .05f);
        d = melt(d, egg(p, V(0, 1.20f, -.72f), V(.105f, .115f, .12f)), .05f);
        d = melt(d, pill(V(p.x * .8f, p.y, p.z), V(0, 1.125f, -.76f), V(0, 1.035f, -.975f), .050f, .026f), .045f); // beak
        d = carve(d, pill(a, V(0, 1.030f, -1.00f), V(.062f, 1.120f, -.800f), .005f, .003f), .010f);
        const vec3 e = V(p.x, p.y - 1.53f, p.z - .06f); // the fin on its back
        const float up = clampf((e.y + .06f) / .26f, 0, 1);
        d = melt(d, tmax(egg(V(e.x, e.y, e.z - .24f * up * up), V(0, .0f, -.02f), V(.034f, .22f, .15f * (1.05f - .75f * up))), -e.y - .12f) * .8f, .03f);
        const vec3 w = a - V(.13f, 1.21f, -.30f), out = norm(V(.70f, -.62f, .36f)), back = norm(V(.05f, .42f, .90f)), nn = cross(out, back);
        const float l = clampf(dot(w, out), -.4f, .4f), sweep = clampf(l, 0, .34f);
        d = melt(d, egg(V(dot(w, out), dot(w, back) - 1.1f * sweep * sweep, dot(w, nn)), V(.12f, 0, 0), V(.22f, .080f, .034f)) * .8f, .03f);
        const vec3 t = a - V(0, .44f, .965f), dn = norm(V(0, -.72f, .70f)), nt = norm(V(0, .70f, .72f)); // flukes
        const float g = tmin(t.x, .36f);
        d = melt(d, egg(V(t.x, dot(t, dn) - g * g * 1.1f - .02f, dot(t, nt)), V(.14f, 0, 0), V(.20f, .080f * (1.15f - clampf(g / .34f, 0, 1) * .7f), .032f)) * .8f, .035f);
        return d;
    };
    clayOf(m, V(-.46f, .18f, -1.08f), V(.46f, 1.88f, 1.24f), fine ? 11800 : 1500, .07f, .06f, .12f, f, [&](vec3 p, vec3 n, float open) {
        float along = 0, best = 9;
        for (int i = 0; i < 7; i++) {
            const vec3 e = P[i + 1] - P[i];
            const float t = clampf(dot(p - P[i], e) / dot(e, e), 0, 1), l = len(p - P[i] - e * t);
            if (l < best) best = l, along = (P[i] + e * t).y;
        }
        const vec3 a = V(fabsf(p.x), p.y, p.z);
        if (len(a - V(.105f, 1.165f, -.755f)) < .019f) return V(.02f, .02f, .03f);
        vec3 c = mix(q.c[1], q.c[0], smooth(-.10f, .01f, p.y - along - .015f));
        return c * lerpf(.6f, 1, open) * (.96f + .08f * n.y);
    });
    Rng r(q.seed, 90);
    const vec3 WA = q.c[2], FO = mix(WA, V(1, 1, 1), .75f); // where it came out of the water
    turned(m, V(0, 0, .55f), UP, { { .03f, 0, WA }, { .04f, .20f, FO }, { .09f, .30f, WA }, { .03f, .40f, WA }, { .06f, .56f, WA }, { .02f, .68f, WA * .9f }, { .035f, .84f, WA * .9f }, { 0, 1, WA * .9f } }, fine ? 40 : 12);
    for (int i = 0; i < (fine ? 34 : 9); i++) {
        const float a = r(0, 2 * PI), d = r(.14f, .42f), h = r(.06f, .60f) * (1 - d);
        const vec3 b = V(cosf(a) * d, .05f, .55f + sinf(a) * d);
        if (i % 3 == 0) hose(m, { b, b + V(cosf(a) * .05f, h * .6f, sinf(a) * .05f), b + V(cosf(a) * .13f, h, sinf(a) * .13f) }, { .035f, .020f, .003f }, fine ? 6 : 3, FO);
        else orb(m, b + V(cosf(a) * .1f, h * 1.2f, sinf(a) * .1f), r(.010f, .026f), fine ? 7 : 4, fine ? 5 : 3, [&](vec3) { return FO; });
    }
}
static void wedge(const Made& q, Mold& m, bool fine) { // a sports car drawn with a ruler
    const bool on = q.v[DM_LIT] > .5f;
    const vec3 PA = q.c[0], ST = q.c[1], LI = q.c[2], DK = V(.045f, .045f, .055f), GL = V(.07f, .09f, .13f);
    Fab f = bench(m, fine, q.seed, 0);
    static const float S[8][6] = { // where, half as wide, sill, shoulder, middle, half the width of its top
        { 2.17f, .80f, .24f, .40f, .43f, .70f }, { 1.98f, .90f, .17f, .49f, .52f, .78f }, { 1.30f, .955f, .15f, .61f, .65f, .84f }, { .60f, .965f, .15f, .71f, .75f, .86f },
        { -.60f, .975f, .15f, .78f, .82f, .88f }, { -1.40f, .985f, .16f, .85f, .90f, .88f }, { -2.02f, .955f, .22f, .87f, .93f, .86f }, { -2.17f, .91f, .32f, .85f, .90f, .82f } };
    for (int i = 0; i + 1 < 8; i++)
        for (int two = 0; two < 2; two++) {
            const float g = two ? 1.0f : -1.0f;
            const float *a = S[i], *b = S[i + 1];
            auto P = [&](const float* s, int k) { return k == 0 ? f.at(s[0], g * s[1] * .94f, s[2]) : k == 1 ? f.at(s[0], g * s[1], lerpf(s[2], s[3], .55f)) : k == 2 ? f.at(s[0], g * s[1] * .975f, s[3]) : k == 3 ? f.at(s[0], g * s[5], s[4]) : f.at(s[0], 0, s[4] + .012f); };
            m.quad(P(a, 0), P(b, 0), P(b, 1), P(a, 1), PA * .80f, f.R * g - UP * .2f);
            m.quad(P(a, 1), P(b, 1), P(b, 2), P(a, 2), PA * .95f, f.R * g + UP * .1f);
            m.quad(P(a, 2), P(b, 2), P(b, 3), P(a, 3), PA, f.R * g + UP);
            m.quad(P(a, 3), P(b, 3), P(b, 4), P(a, 4), PA, UP);
            m.quad(P(a, 0), P(b, 0), f.at(b[0], 0, b[2]), f.at(a[0], 0, a[2]), DK, -UP);
            const vec3 o = f.R * (g * .006f); // the line that runs along the side, and one of light under it
            m.quad(mix(P(a, 1), P(a, 2), -.02f) + o, mix(P(b, 1), P(b, 2), -.02f) + o, mix(P(b, 1), P(b, 2), .22f) + o, mix(P(a, 1), P(a, 2), .22f) + o, ST, f.R * g);
            if (i > 1 && i < 5) {
                m.glow = on;
                hose(m, { f.at(a[0], g * .84f, .125f), f.at(b[0], g * .84f, .125f) }, { .016f }, fine ? 6 : 3, on ? ST : DK);
                m.glow = false;
            }
        }
    for (int end = 0; end < 2; end++) { // front and back
        const float* s = S[end ? 7 : 0];
        const vec3 out = f.F * (end ? -1.0f : 1.0f);
        m.quad(f.at(s[0], -s[1], s[2]), f.at(s[0], s[1], s[2]), f.at(s[0], s[1], s[3]), f.at(s[0], -s[1], s[3]), end ? DK * 1.6f : PA * .9f, out);
        m.quad(f.at(s[0], -s[1], s[3]), f.at(s[0], s[1], s[3]), f.at(s[0], s[5], s[4]), f.at(s[0], -s[5], s[4]), end ? DK * 1.6f : PA * .9f, out);
    }
    f.brick(2.165f, 2.185f, -.66f, .66f, .255f, .335f, DK);
    f.brick(1.99f, 2.20f, -.78f, .78f, .165f, .21f, DK * 1.5f);
    m.glow = on;
    f.both(2.168f, 2.180f, .46f, .76f, .352f, .392f, on ? V(1, .72f, .30f) : V(.6f, .4f, .2f));
    f.brick(-2.185f, -2.168f, -.82f, .82f, .66f, .74f, on ? mix(V(1, .08f, .16f), ST, .3f) : V(.35f, .04f, .06f));
    m.glow = false;
    for (int i = 0; i < (fine ? 7 : 0); i++) f.brick(-2.190f, -2.180f, -.72f + i * .235f, -.705f + i * .235f, .65f, .75f, DK);
    f.brick(-2.182f, -2.168f, -.26f, .26f, .42f, .56f, V(.85f, .85f, .82f));
    f.both(-2.25f, -2.15f, .32f, .42f, .33f, .39f, V(.6f, .6f, .62f));
    const float w0 = .82f, w1 = .60f; // the glass, and the roof on it
    const vec3 A0 = f.at(1.02f, -w0, .665f), A1 = f.at(1.02f, w0, .665f), B0 = f.at(-.08f, -w1, 1.11f), B1 = f.at(-.08f, w1, 1.11f), C0 = f.at(-.72f, -w1, 1.13f), C1 = f.at(-.72f, w1, 1.13f), D0 = f.at(-1.86f, -.76f, .91f), D1 = f.at(-1.86f, .76f, .91f);
    const vec3 front[4] = { A0, A1, B1, B0 }, rear[4] = { D0, D1, C1, C0 };
    m.quad(A0, A1, B1, B0, PA, f.F + UP);
    f.pane(front, .05f, .95f, .03f, .94f, GL, f.F + UP);
    m.quad(B0, B1, C1, C0, PA * 1.03f, UP);
    m.quad(D0, D1, C1, C0, PA * .97f, UP);
    f.pane(rear, .09f, .91f, .10f, .95f, DK, UP - f.F * .3f);
    for (int i = 0; i < (fine ? 7 : 3); i++) { // slats over the engine
        const float t = lerpf(.14f, .88f, i / (fine ? 6.0f : 2.0f));
        const vec3 a = mix(mix(D0, D1, .10f), mix(C0, C1, .10f), t), b = mix(mix(D0, D1, .90f), mix(C0, C1, .90f), t);
        grow::brick(m, (a + b) * .5f + UP * .025f, (b - a) * .5f, f.F * .055f + UP * .004f, UP * .009f, PA * .92f);
    }
    for (int two = 0; two < 2; two++) {
        const float g = two ? 1.0f : -1.0f;
        const vec3 a = two ? A1 : A0, b = two ? B1 : B0, c = two ? C1 : C0, d = two ? D1 : D0, out = f.R * g + UP * .4f;
        const vec3 low = f.at(-.72f, g * .86f, .80f);
        m.tri(a, b, mix(a, low, .60f), PA, out);
        m.quad(mix(a, low, .60f), low, c, b, PA, out);
        m.tri(low, d, c, PA, out);
        const vec3 n = norm(out) * .009f; // side window
        const vec3 q0 = mix(a, low, .14f) + UP * .035f, q1 = mix(a, low, .93f) + UP * .035f, q2 = mix(b, c, .90f) - UP * .045f, q3 = mix(b, c, .04f) - UP * .045f;
        m.quad(q0 + n, q1 + n, q2 + n, q3 + n, GL, out);
        const vec3 mid = f.at(.42f, g * .93f, .84f); // mirror
        grow::brick(m, mid, f.R * .085f, UP * .042f, f.F * .055f, PA * .9f);
        bar(m, mid - f.R * (g * .03f), f.at(.44f, g * .80f, .765f), .014f, fine ? 6 : 3, DK);
        f.brick(-1.20f, -.72f, two ? .968f : -.988f, two ? .988f : -.968f, .50f, .66f, DK); // where it breathes in
        for (int i = 0; i < (fine ? 4 : 0); i++) f.brick(-1.17f + i * .115f, -1.13f + i * .115f, two ? .975f : -.996f, two ? .996f : -.975f, .49f, .67f, PA * .9f);
        for (int e = 0; e < 2; e++) {
            const float s = e ? -1.36f : 1.33f, R = .325f, u = e ? .990f : .962f;
            const int n2 = fine ? 18 : 7;
            for (int i = 0; i < n2; i++) { // the arch
                const float a0 = lerpf(-.42f, PI + .42f, i / (float)n2), a1 = lerpf(-.42f, PI + .42f, (i + 1) / (float)n2), k = R + .062f;
                m.tri(f.at(s, g * u, R), f.at(s + cosf(a0) * k, g * u, R + sinf(a0) * k), f.at(s + cosf(a1) * k, g * u, R + sinf(a1) * k), DK * .7f, f.R * g);
            }
            f.wheel(s, g * .885f, R, R, .25f, g, mix(V(.80f, .81f, .84f), LI, .12f), RUN_TIRES);
        }
    }
    f.both(-2.10f, -1.98f, .66f, .70f, .90f, 1.10f, PA * .8f); // the wing
    f.brick(-2.24f, -1.92f, -.92f, .92f, 1.10f, 1.135f, PA);
    f.brick(1.45f, 1.70f, -.60f, -.30f, .622f, .636f, PA * .86f); // lids of the headlights
    f.brick(1.45f, 1.70f, .30f, .60f, .622f, .636f, PA * .86f);
}
static void dream(const Made& q, Mold& out, bool fine) {
    const float* v = q.v;
    const int what = (int)v[DM_WHAT], many = (int)v[DM_MANY], cells = (int)v[DM_CELLS];
    const float wild = v[DM_WILD];
    const bool on = v[DM_LIT] > .5f;
    const vec3 A_ = q.c[0], B = q.c[1], C = q.c[2], DK = V(.05f, .045f, .07f), W = V(.95f, .95f, .94f), SI = V(.76f, .78f, .81f);
    Mold m;
    m.keep = out.keep;
    Rng r(q.seed, 91);
    if (what == DR_DOLPHIN) dolphin(q, m, fine);
    else if (what == DR_CAR) wedge(q, m, fine);
    else if (what == DR_POOL) {
        const float L = 1, D = .62f, e = .17f;
        const int n = tmin(fine ? 16 : 6, tmax(4, cells));
        for (int two = 0; two < 2; two++) { // round the edge
            const float g = two ? 1.0f : -1.0f;
            checks(m, tmin(g * D, g * (D + e)), tmax(g * D, g * (D + e)), -L - e, L + e, .20f, 2, n + 4, A_, B);
            for (int i = 0; i < n; i++) checks(m, lerpf(-D, D, i / (float)n), lerpf(-D, D, (i + 1) / (float)n), tmin(g * L, g * (L + e)), tmax(g * L, g * (L + e)), .20f, 1, 2, i & 1 ? A_ : B, i & 1 ? B : A_);
            m.box(V(tmin(g * D, g * (D + e)), 0, -L - e), V(tmax(g * D, g * (D + e)), .198f, L + e), A_ * .92f);
            m.box(V(-D, 0, tmin(g * L, g * (L + e))), V(D, .198f, tmax(g * L, g * (L + e))), A_ * .92f);
            m.box(V(tmin(g * D, g * (D + .02f)), .16f, -L), V(tmax(g * D, g * (D + .02f)), .215f, L), W);
            m.box(V(-D, .16f, tmin(g * L, g * (L + .02f))), V(D, .215f, tmax(g * L, g * (L + .02f))), W);
        }
        const int k = fine ? 44 : 14; // light running over the bottom
        m.glow = on;
        auto wave = [&](float x, float z) { return .135f + .006f * wild * sinf(x * 14 + 2 * sinf(z * 5)); };
        auto tone = [&](float x, float z) {
            const float wx = x + .05f * sinf(z * 13 + q.seed), wz = z + .05f * sinf(x * 11 + 2), a = fabsf(noise(V(wx * 6 + 20, 1, wz * 6 + 20), q.seed + 4) - .5f), b = fabsf(noise(V(wx * 9 + 50, 2, wz * 9 + 50), q.seed + 5) - .5f);
            vec3 c = mix(C, C * .62f, smooth(-L, L, z));
            const float tx = (x + 1) * n * .8f, tz = (z + 1) * n * .8f;
            if (fabsf(tx - floorf(tx) - .5f) > .44f || fabsf(tz - floorf(tz) - .5f) > .44f) c = c * .90f;
            return mix(c, V(1, 1, 1), .55f * (1 - smooth(0, .06f, a)) + .30f * (1 - smooth(0, .05f, b)));
        };
        for (int j = 0; j < k; j++)
            for (int i = 0; i < k; i++) {
                const float xa = lerpf(-D, D, i / (float)k), xb = lerpf(-D, D, (i + 1) / (float)k), za = lerpf(-L, L, j / (float)k), zb = lerpf(-L, L, (j + 1) / (float)k);
                const vec3 a = V(xa, wave(xa, za), za), b = V(xb, wave(xb, za), za), c = V(xb, wave(xb, zb), zb), d = V(xa, wave(xa, zb), zb);
                const vec3 p0[3] = { a, b, c }, p1[3] = { a, c, d }, nn[3] = { UP, UP, UP }, c0[3] = { tone(xa, za), tone(xb, za), tone(xb, zb) }, c1[3] = { c0[0], c0[2], tone(xa, zb) };
                soft(m, p0, nn, c0);
                soft(m, p1, nn, c1);
            }
        m.glow = false;
        for (int two = 0; two < 2; two++) {
            const float z = two ? .12f : -.12f;
            hose(m, curve({ V(D - .06f, .08f, z), V(D - .06f, .30f, z), V(D - .02f, .42f, z), V(D + .06f, .42f, z), V(D + .10f, .30f, z), V(D + .10f, .20f, z) }, fine ? 6 : 2), { .014f }, fine ? 8 : 4, SI);
        }
        for (int i = 0; i < 2; i++) bar(m, V(D - .06f, .16f + i * .09f, -.12f), V(D - .06f, .16f + i * .09f, .12f), .012f, fine ? 6 : 3, SI);
    } else if (what == DR_CHECKS) {
        const int n = cells;
        for (int j = 0; j < n; j++)
            for (int i = 0; i < n; i++) {
                const float x = i * 2.0f / n - 1, z = j * 2.0f / n - 1, w = 2.0f / n;
                const vec3 c = (i + j) & 1 ? A_ : B;
                m.glow = on && ((i + j) & 1) && spot(i, j, 1, q.seed) < .4f;
                const vec3 k = m.glow ? C : c;
                if (wild < .01f) m.quad(V(x, .05f, z), V(x + w, .05f, z), V(x + w, .05f, z + w), V(x, .05f, z + w), k, UP);
                else {
                    const float edge = clampf(1.6f - tmax(fabsf(x + w * .5f), fabsf(z + w * .5f)) * 1.6f, 0, 1), drop = (1 - edge * edge) * wild * .5f * spot(i, j, 2, q.seed);
                    if (spot(i, j, 3, q.seed) < wild * .5f * (1 - edge) && (i || j)) continue;
                    m.box(V(x + .004f, -drop, z + .004f), V(x + w - .004f, .05f - drop, z + w - .004f), k);
                }
                m.glow = false;
            }
        if (wild < .01f) m.box(V(-1, 0, -1), V(1, .049f, 1), mix(A_, B, .5f) * .8f);
    } else if (what == DR_HILLS) {
        const int n = fine ? tmax(6, cells) : tmin(9, tmax(5, cells / 2));
        auto H = [&](float x, float z) {
            const float side = smooth(.14f, .75f, fabsf(x)), back = smooth(-1, .6f, z);
            return (side * (.25f + .75f * back)) * (.12f + .85f * powf(noise(V(x * (2 + 2 * wild) + 20, 4, z * (2 + 2 * wild) + 20), q.seed + 7), 1.3f)) * .9f + .03f;
        };
        auto P = [&](int i, int j) { return V(i * 2.0f / n - 1, H(i * 2.0f / n - 1, j * 2.0f / n - 1), j * 2.0f / n - 1); };
        const float R = .0045f;
        for (int j = 0; j <= n; j++)
            for (int i = 0; i <= n; i++) {
                const vec3 p = P(i, j);
                const vec3 c = mix(A_, B, clampf(p.y * 1.9f, 0, 1));
                if (i < n && j < n) {
                    const vec3 a = P(i + 1, j), b = P(i + 1, j + 1), d = P(i, j + 1);
                    m.tri(p, a, b, C, UP);
                    m.tri(p, b, d, C, UP);
                }
                m.glow = on;
                if (i < n) m.tube(p + UP * R, P(i + 1, j) + UP * R, R, R, fine ? 4 : 3, c, false);
                if (j < n) m.tube(p + UP * R, P(i, j + 1) + UP * R, R, R, fine ? 4 : 3, c, false);
                m.glow = false;
            }
        for (int k = 0; k < 4; k++)
            for (int i = 0; i < n; i++) { // the cut sides
                const vec3 a = k == 0 ? P(i, 0) : k == 1 ? P(i, n) : k == 2 ? P(0, i) : P(n, i), b = k == 0 ? P(i + 1, 0) : k == 1 ? P(i + 1, n) : k == 2 ? P(0, i + 1) : P(n, i + 1);
                m.quad(V(a.x, 0, a.z), V(b.x, 0, b.z), b, a, C * .7f, k == 0 ? V(0, 0, -1) : k == 1 ? V(0, 0, 1) : k == 2 ? V(-1, 0, 0) : V(1, 0, 0));
            }
    } else if (what == DR_PYRAMID) {
        const int n = fine ? 12 : 5;
        auto ring = [&](float y0, float y1, float up) { // a slice of it, y from 0 to 1
            for (int s = 0; s < 4; s++) {
                const float a = s * PI / 2;
                const vec3 d = V(sinf(a), 0, -cosf(a)), e = V(cosf(a), 0, sinf(a));
                for (int j = 0; j < n; j++) {
                    const float t0 = lerpf(y0, y1, j / (float)n), t1 = lerpf(y0, y1, (j + 1) / (float)n), w0 = 1 - t0, w1 = 1 - t1;
                    const vec3 p[4] = { (d - e) * w0 + UP * (t0 * 1.25f + up), (d + e) * w0 + UP * (t0 * 1.25f + up), (d + e) * w1 + UP * (t1 * 1.25f + up), (d - e) * w1 + UP * (t1 * 1.25f + up) };
                    const vec3 nn = norm(d * 1.25f + UP), c0 = mix(A_, B, t0) * (s & 1 ? .8f : 1), c1 = mix(A_, B, t1) * (s & 1 ? .8f : 1);
                    const vec3 a0[3] = { p[0], p[1], p[2] }, a1[3] = { p[0], p[2], p[3] }, n3[3] = { nn, nn, nn }, k0[3] = { c0, c0, c1 }, k1[3] = { c0, c1, c1 };
                    soft(m, a0, n3, k0);
                    if (w1 > .001f) soft(m, a1, n3, k1);
                }
                const vec3 b0 = (d + e) * (1 - y0) + UP * (y0 * 1.25f + up), b1 = (d + e) * (1 - y1) + UP * (y1 * 1.25f + up);
                m.glow = on;
                hose(m, { b0, b1 }, { .013f }, fine ? 6 : 3, C);
                hose(m, { (d - e) * (1 - y0) + UP * (y0 * 1.25f + up), b0 }, { .013f }, fine ? 6 : 3, C);
                if (y1 < .999f) hose(m, { (d - e) * (1 - y1) + UP * (y1 * 1.25f + up), b1 }, { .013f }, fine ? 6 : 3, C);
                m.glow = false;
                if (y0 > .001f) m.tri(UP * (y0 * 1.25f + up), (d - e) * (1 - y0) + UP * (y0 * 1.25f + up), b0, A_ * .4f, -UP);
                if (y1 < .999f) m.tri(UP * (y1 * 1.25f + up), (d - e) * (1 - y1) + UP * (y1 * 1.25f + up), b1, B * .6f, UP);
            }
        };
        const int parts = tmin(many, fine ? 8 : 4);
        for (int i = 0; i < parts; i++) ring(i / (float)parts, (i + 1) / (float)parts, i * (.05f + wild * .3f));
    } else if (what == DR_ARCHES || what == DR_STAIRS) {
        auto arch = [&](float z, float half, float high, float th, float deep, float y, vec3 c, vec3 in) {
            const int n = fine ? 18 : 7;
            const float R1 = half + th;
            for (int two = 0; two < 2; two++) {
                const float g = two ? 1.0f : -1.0f;
                m.box(V(tmin(g * half, g * R1), y, z - deep), V(tmax(g * half, g * R1), y + high, z + deep), c);
                m.box(V(tmin(g * (half - th * .18f), g * R1 * 1.03f), y + high - th * .22f, z - deep * 1.15f), V(tmax(g * (half - th * .18f), g * R1 * 1.03f), y + high, z + deep * 1.15f), c * 1.05f);
            }
            for (int i = 0; i < n; i++) {
                const vec3 d0 = V(cosf(PI * i / n), sinf(PI * i / n), 0), d1 = V(cosf(PI * (i + 1) / n), sinf(PI * (i + 1) / n), 0), o = V(0, y + high, z), k = V(0, 0, deep);
                soft4(m, o + d0 * half - k, o + d1 * half - k, o + d1 * half + k, o + d0 * half + k, -d0, -d1, -d1, -d0, in);
                soft4(m, o + d0 * R1 - k, o + d1 * R1 - k, o + d1 * R1 + k, o + d0 * R1 + k, d0, d1, d1, d0, c);
                m.quad(o + d0 * half - k, o + d1 * half - k, o + d1 * R1 - k, o + d0 * R1 - k, c, V(0, 0, -1));
                m.quad(o + d0 * half + k, o + d1 * half + k, o + d1 * R1 + k, o + d0 * R1 + k, c, V(0, 0, 1));
            }
        };
        if (what == DR_ARCHES) {
            const int n = tmin(many, 9);
            for (int i = 0; i < n; i++) arch(i * .75f, .50f, 1.0f, .15f, .13f, .06f + r(0, .12f) * wild, mix(A_, B, n > 1 ? i / (float)(n - 1) : 0), C);
            const int nz = tmax(4, (int)(((n - 1) * .75f + .9f) / 1.6f * cells));
            checks(m, -.8f, .8f, -.45f, (n - 1) * .75f + .45f, .06f, fine ? tmin(cells, 16) : 4, fine ? tmin(nz, 60) : tmin(nz, 14), mix(A_, W, .5f), B * .8f);
            m.box(V(-.8f, 0, -.45f), V(.8f, .058f, (n - 1) * .75f + .45f), A_ * .8f);
        } else {
            const int n = tmax(4, many + 3);
            for (int i = 0; i < n; i++) m.box(V(-.55f, 0, i * .24f), V(.55f, (i + 1) * .16f, (i + 1) * .24f + (i == n - 1 ? .5f : 0)), mix(A_, B, i / (float)n) * (i & 1 ? .96f : 1.02f));
            const float y = n * .16f, z = n * .24f + .22f;
            arch(z, .30f, .62f, .10f, .08f, y, W, C);
            m.glow = on; // another sky in it
            const int k = fine ? 16 : 6;
            for (int i = 0; i < k; i++) {
                const float a = i / (float)k, b = (i + 1) / (float)k;
                auto half = [&](float t) { const float h = t * .92f; return h < .62f ? .30f : sqrtf(tmax(0.0f, .09f - (h - .62f) * (h - .62f))); };
                m.quad(V(-half(a), y + a * .92f, z), V(half(a), y + a * .92f, z), V(half(b), y + b * .92f, z), V(-half(b), y + b * .92f, z), mix(B, C, (a + b) * .5f), V(0, 0, -1));
            }
            m.glow = false;
            for (int i = 0; i < 3; i++) {
                const int st = tmin(n - 1, (int)(i * n / 3));
                const float R = .10f - .018f * i;
                orb(m, V((i & 1 ? -1 : 1) * r(.18f, .40f), (st + 1) * .16f + R, st * .24f + .12f), R, fine ? 22 : 8, fine ? 14 : 5, [&](vec3 d) { return chrome(d, mix(C, W, .3f), B); });
            }
        }
    } else if (what == DR_FOUNTAIN) {
        const int n = tmax(1, tmin(4, many)), k = fine ? 30 : 10;
        const vec3 WA = C, FO = mix(C, W, .7f);
        float y = 0, R = 1;
        for (int i = 0; i < n; i++) {
            const float th = R * .09f;
            if (!i) turned(m, V(0, 0, 0), UP, { { 0, 1.06f, A_ }, { .06f, 1.06f, A_ }, { .07f, .98f, A_ * .94f }, { .24f, .96f, A_ }, { .26f, 1.04f, A_ }, { .32f, 1.04f, A_ }, { .32f, .92f, A_ * .8f }, { .25f, .91f, WA }, { .25f, .80f, FO }, { .255f, .62f, WA }, { .25f, .40f, FO }, { .255f, 0, WA } }, k);
            else turned(m, V(0, y, 0), UP, { { -.22f * R - .02f, .10f * R, A_ * .8f }, { -.10f * R, .45f * R, A_ * .9f }, { 0, R * .94f, A_ }, { th * .6f, R, A_ }, { th, R * .98f, A_ }, { th, R * .88f, A_ * .8f }, { th * .7f, R * .86f, WA }, { th * .72f, R * .5f, FO }, { th * .75f, 0, WA } }, k);
            const float up = i ? .42f * R + .20f : .75f, base = i ? y + th * .6f : .22f, nr = i + 1 < n ? R * .55f : R * .3f;
            if (i + 1 < n) {
                turned(m, V(0, base, 0), UP, { { 0, .17f * R + .03f, A_ }, { .05f, .16f * R + .02f, A_ }, { .08f, .09f * R + .02f, A_ }, { up * .45f, .13f * R + .02f, A_ }, { up * .75f, .07f * R + .02f, A_ }, { up, .10f * R + .02f, A_ } }, k);
                const int jets = fine ? 16 : 7;
                m.glow = on;
                for (int j = 0; j < jets; j++) { // over the rim of the bowl above
                    const vec3 d = round_(2 * PI * (j + .3f * r()) / jets);
                    const float top = base + up + .05f, low = i ? y + th : .26f, out_ = nr * 1.02f;
                    hose(m, { d * out_ + UP * top, d * (out_ + .05f * R) + UP * lerpf(top, low, .3f), d * (out_ + .085f * R) + UP * lerpf(top, low, .68f), d * (out_ + .10f * R) + UP * low }, { .008f, .015f, .013f, .02f }, fine ? 5 : 3, FO);
                }
                m.glow = false;
            } else {
                m.glow = on;
                hose(m, { V(0, base, 0), V(0, base + .30f, 0), V(0, base + .42f, 0) }, { .035f * R + .012f, .02f, .008f }, fine ? 8 : 4, FO);
                for (int j = 0; j < (fine ? 10 : 5); j++) {
                    const vec3 d = round_(2 * PI * j / (fine ? 10 : 5) + r(-.1f, .1f));
                    hose(m, curve({ V(0, base + .30f, 0), d * (R * .16f) + UP * (base + .40f), d * (R * .38f) + UP * (base + .28f), d * (R * .55f) + UP * (base + .03f) }, fine ? 4 : 1), { .012f }, fine ? 5 : 3, FO);
                }
                m.glow = false;
            }
            y = base + up + .02f, R = nr;
        }
    } else if (what == DR_TUNNEL) {
        const int n = many, sides = cells < 5 ? 3 : cells < 9 ? 4 : cells < 14 ? 6 : 24, k = fine ? 6 : 3;
        for (int i = 0; i < n; i++) {
            const float t = n > 1 ? i / (float)(n - 1) : 0, turn = wild * i * .22f, R = .022f;
            std::vector<vec3> p;
            const int nn = sides == 24 && !fine ? 10 : sides;
            for (int j = 0; j <= nn; j++) {
                const float a = 2 * PI * j / nn + turn + (sides == 4 ? PI / 4 : sides == 6 ? PI / 6 : 0);
                p.push_back(V(sinf(a), cosf(a), i * .45f));
            }
            m.glow = on;
            hose(m, p, { R }, k, mix(A_, B, t) * lerpf(1, .85f, t));
            m.glow = false;
        }
        float low = 0;
        for (const Vtx& t : m.v) low = tmin(low, t.p[1]);
        m.box(V(-.75f, low - .06f, -.2f), V(.75f, low, (n - 1) * .45f + .2f), C);
    } else if (what == DR_RING) {
        auto shine = [&](vec3 d) { return chrome(d, A_, B); };
        const int n = tmin(many, 5);
        m.box(V(-.42f, 0, -.42f), V(.42f, .10f, .42f), C * .9f);
        m.box(V(-.34f, .10f, -.34f), V(.34f, .62f, .34f), C);
        m.box(V(-.40f, .62f, -.40f), V(.40f, .70f, .40f), C * 1.05f);
        for (int i = 0; i < n; i++) {
            const float a = .5f + i * PI / n + wild * r(-.5f, .5f), R = .62f - i * .075f, t = .25f + wild * i * .4f;
            const vec3 x = V(cosf(a), 0, sinf(a)), y = norm(UP + V(-sinf(a), 0, cosf(a)) * (i ? t : 0));
            donut(m, V(0, 1.40f, 0), x, y, R, .072f - i * .008f, fine ? 48 / (1 + n / 3) : 12, fine ? 14 : n > 3 ? 4 : 6, shine);
        }
        orb(m, V(0, 1.40f, 0), .17f, fine ? 28 : 9, fine ? 18 : 6, shine);
    } else if (what == DR_DOOR) {
        const vec3 F = A_;
        m.box(V(-.62f, 0, -.30f), V(.62f, .05f, .30f), F * .9f);
        for (int two = 0; two < 2; two++) {
            const float g = two ? 1.0f : -1.0f;
            m.box(V(tmin(g * .45f, g * .56f), .05f, -.08f), V(tmax(g * .45f, g * .56f), 2.10f, .08f), F);
        }
        m.box(V(-.60f, 2.08f, -.10f), V(.60f, 2.20f, .10f), F);
        m.box(V(-.65f, 2.20f, -.12f), V(.65f, 2.25f, .12f), F * 1.03f);
        m.glow = on;
        const int nx = fine ? 20 : 6, ny = fine ? 44 : 12; // clouds behind it
        auto sky_ = [&](float x, float y) {
            const float c = noise(V(x * 3 + 9, y * 5, 2), q.seed + 3) * .6f + noise(V(x * 7 + 9, y * 11, 5), q.seed + 4) * .4f;
            return mix(mix(C, B, y / 2.1f), W, smooth(.48f, .66f, c) * .85f);
        };
        for (int j = 0; j < ny; j++)
            for (int i = 0; i < nx; i++) {
                const float a = lerpf(-.45f, .45f, i / (float)nx), b = lerpf(-.45f, .45f, (i + 1) / (float)nx), c = lerpf(.05f, 2.08f, j / (float)ny), d = lerpf(.05f, 2.08f, (j + 1) / (float)ny);
                const vec3 p0[3] = { V(a, c, .02f), V(b, c, .02f), V(b, d, .02f) }, p1[3] = { V(a, c, .02f), V(b, d, .02f), V(a, d, .02f) }, nn[3] = { V(0, 0, -1), V(0, 0, -1), V(0, 0, -1) };
                const vec3 c0[3] = { sky_(a, c), sky_(b, c), sky_(b, d) }, c1[3] = { sky_(a, c), sky_(b, d), sky_(a, d) };
                soft(m, p0, nn, c0);
                soft(m, p1, nn, c1);
            }
        m.glow = false;
        m.box(V(-.45f, .05f, .03f), V(.45f, 2.08f, .05f), F * .7f);
        const float an = 2.45f - wild * 1.6f; // the door, open toward us
        const vec3 h = V(.45f, .06f, -.06f), d = V(-cosf(an), 0, -sinf(an)), nn = V(-sinf(an), 0, cosf(an));
        auto slab = [&](float a0, float a1, float y0, float y1, float t0, float t1, vec3 c) { grow::brick(m, h + d * ((a0 + a1) * .5f) + UP * ((y0 + y1) * .5f) + nn * ((t0 + t1) * .5f), d * ((a1 - a0) * .5f), UP * ((y1 - y0) * .5f), nn * ((t1 - t0) * .5f), c); };
        slab(0, .89f, 0, 2.01f, -.02f, .02f, F);
        for (int i = 0; i < 6; i++) slab(i & 1 ? .48f : .09f, i & 1 ? .80f : .41f, .12f + (i / 2) * .64f, .66f + (i / 2) * .64f, -.030f, .030f, F * .93f);
        for (int two = 0; two < 2; two++) orb(m, h + d * .83f + UP * .98f + nn * (two ? .065f : -.065f), .035f, fine ? 14 : 6, fine ? 9 : 4, [&](vec3 e) { return chrome(e, V(.95f, .80f, .45f), V(.55f, .38f, .15f)); });
    } else if (what == DR_CAN || what == DR_BOTTLE) {
        const int k = fine ? 36 : 12, n = tmin(many, 6);
        for (int c = 0; c < n; c++) {
            const vec3 o = c ? V(((c + 1) / 2) * (c & 1 ? 1.05f : -1.05f), 0, (c & 1 ? .22f : .34f) + r(-.1f, .1f)) : V(0, 0, 0);
            const vec3 a = c & 1 ? mix(A_, B, .8f) : A_, b = c & 1 ? A_ : B;
            const int kk = fine ? k : tmax(6, k - n);
            if (what == DR_CAN) {
                turned(m, o, UP, { { .04f, 0, SI * .6f }, { .0f, .30f, SI }, { .05f, .36f, SI }, { .10f, .42f, a }, { 1.42f, .42f, SI }, { 1.54f, .345f, SI }, { 1.58f, .355f, SI }, { 1.59f, .335f, SI * .8f }, { 1.54f, .31f, SI }, { 1.54f, 0, SI } }, kk);
                const int cols = fine ? 40 : 12, rows = fine ? 12 : 4;
                for (int i = 0; i < cols; i++) // a wave printed round it
                    for (int two = 0; two < 2; two++) {
                        auto P = [&](int j, float up) {
                            const float an = 2 * PI * j / cols;
                            return o + round_(an) * .4225f + UP * (.52f + two * .20f + up + .16f * sinf(an * 2 + two * .4f + q.seed));
                        };
                        const vec3 na = round_(2 * PI * i / cols), nb = round_(2 * PI * (i + 1) / cols);
                        soft4(m, P(i, 0), P(i + 1, 0), P(i + 1, two ? .07f : .15f), P(i, two ? .07f : .15f), na, nb, nb, na, two ? C : b);
                    }
                (void)rows;
                ringAt(m, o + V(0, 1.552f, -.08f), V(1, 0, 0), V(0, 0, .75f), .085f, .012f, fine ? 14 : 6, fine ? 5 : 3, SI * .9f);
                grow::brick(m, o + V(0, 1.548f, .08f), V(.05f, 0, 0), V(0, .006f, 0), V(0, 0, .09f), SI * .9f);
                pillow(m, o + V(0, 1.542f, -.19f), V(.085f, 0, 0), V(0, .003f, 0), V(0, 0, .075f), 1, fine ? 14 : 6, 4, SI * .45f);
            } else {
                const vec3 G = mix(C, W, .35f);
                turned(m, o, UP, { { .03f, 0, G * .7f }, { 0, .24f, G }, { .06f, .31f, G }, { .20f, .32f, G * .9f }, { .23f, .295f, G * .9f }, { .26f, .32f, G }, { .40f, .32f, G * .9f }, { .43f, .295f, G * .9f }, { .46f, .32f, G }, { .56f, .32f, G }, { .565f, .328f, a }, { 1.05f, .328f, G }, { 1.055f, .32f, G }, { 1.15f, .32f, G }, { 1.30f, .28f, G }, { 1.45f, .18f, G }, { 1.53f, .125f, G }, { 1.60f, .12f, G }, { 1.61f, .16f, G }, { 1.64f, .16f, G }, { 1.645f, .135f, b }, { 1.80f, .13f, b }, { 1.81f, .12f, b }, { 1.81f, 0, b } }, kk);
                const int cols = fine ? 40 : 10;
                for (int i = 0; i < cols; i++) { // mountains on the label
                    const float a0 = 2 * PI * i / cols, a1 = 2 * PI * (i + 1) / cols;
                    auto hill = [&](int j) { return .07f + .26f * fabsf(sinf(2 * PI * j / cols * 2.5f + q.seed)) * (j % 2 ? .85f : 1); };
                    const vec3 p = round_(a0), e = round_(a1);
                    soft4(m, o + p * .331f + UP * .60f, o + e * .331f + UP * .60f, o + e * .331f + UP * (.60f + hill((i + 1) % cols)), o + p * .331f + UP * (.60f + hill(i)), p, e, e, p, b);
                }
            }
        }
    } else { // wire cube: one in another
        const int n = tmin(many, 6), k = fine ? 6 : 3;
        for (int i = 0; i < n; i++) {
            const float s = 1 - i / (float)n * .85f, a = .5f + i * wild * .5f, e = i * wild * .35f, c = cosf(a), d = sinf(a);
            vec3 p[8];
            for (int j = 0; j < 8; j++) {
                vec3 x = V(j & 1 ? s : -s, j & 2 ? s : -s, j & 4 ? s : -s);
                x = V(x.x, x.y * cosf(e) - x.z * sinf(e), x.y * sinf(e) + x.z * cosf(e));
                p[j] = V(x.x * c - x.z * d, x.y, x.x * d + x.z * c);
            }
            m.glow = on;
            for (int j = 0; j < 8; j++)
                for (int b = 1; b < 8; b <<= 1)
                    if (!(j & b)) hose(m, { p[j], p[j | b] }, { .024f }, k, mix(A_, B, n > 1 ? i / (float)(n - 1) : 0));
            for (int j = 0; j < 8; j++) orb(m, p[j], .042f, fine ? 9 : 4, fine ? 6 : 2, [&](vec3) { return C; });
            if (i + 1 < n && wild < .01f)
                for (int j = 0; j < 8; j++) hose(m, { p[j], p[j] * ((1 - (i + 1) / (float)n * .85f) / s) }, { .014f }, fine ? 5 : 3, C);
            m.glow = false;
        }
    }
    putDown(m, out, v[DM_SIZE], q.seed, v[DM_TALL]);
}

// ---- the barber shop, and the lounge behind it
static const char* const PARLORS[] = { "barber pole", "barber chair", "mirror with bulbs", "scissors", "jar of combs", "razor", "shaving bowl and brush", "saxophone", "leather armchair", "crate of records", "whiskey", "ashtray", "rose in a vase", "blinds", "lamp" };
enum { PA_POLE, PA_CHAIR, PA_MIRROR, PA_SCISSORS, PA_COMBS, PA_RAZOR, PA_BRUSH, PA_SAX, PA_ARMCHAIR, PA_RECORDS, PA_WHISKEY, PA_ASHTRAY, PA_ROSE, PA_BLINDS, PA_LAMP };
enum { PL_WHAT, PL_SIZE, PL_MANY, PL_OPEN, PL_WORN, PL_LIT, PL_STAND };
static const Knob PARLOR[] = {
    { "what", 0, 14, 1, 0, PARLORS },
    { "size, m", .05f, 20, .01f, 0, 0 },
    { "stripes, bulbs, slats, combs", 1, 30, 1, 0, 0 },
    { "opened, bent", 0, 1, .01f, 0, 0 },
    { "worn", 0, 1, .01f, 0, 0 },
    { "light", 0, 1, 1, 0, LIT },
    { "on a stand", 0, 1, 1, 0, NOYES },
};
static void parlor(const Made& q, Mold& out, bool fine) {
    const float* v = q.v;
    const int what = (int)v[PL_WHAT], many = (int)v[PL_MANY];
    const float open_ = v[PL_OPEN];
    const bool on = v[PL_LIT] > .5f, stand = v[PL_STAND] > .5f;
    const vec3 A_ = q.c[0], B = q.c[1], C = q.c[2], SI = V(.78f, .79f, .82f), DK = V(.06f, .055f, .06f), W = V(.94f, .93f, .90f);
    const int k = fine ? 28 : 10;
    Mold m;
    m.keep = out.keep;
    Fab f = bench(m, fine, q.seed, v[PL_WORN] * .4f);
    Rng r(q.seed, 95);
    auto metal = [&](vec3 d) { return chrome(d, SI, SI * .6f); };
    if (what == PA_POLE) {
        const float y0 = stand ? 1.05f : .26f, H = .95f, R = .115f;
        const int bands = tmax(1, tmin(8, many)) * 4, sub = fine ? tmax(1, 40 / bands) : 1, n = bands * sub, rows = fine ? 22 : 7;
        const float turn = (.6f + open_ * 5) * 2 * PI * .5f;
        m.glow = on;
        for (int j = 0; j < rows; j++)
            for (int i = 0; i < n; i++) { // the edges of the glass follow the stripes, so they come out clean
                auto P = [&](int a, int b, vec3& nn) {
                    const float t = b / (float)rows, an = 2 * PI * a / n + turn * t;
                    nn = round_(an);
                    return nn * R + UP * (y0 + H * t);
                };
                vec3 na, nb, nc, nd;
                const vec3 a = P(i, j, na), b = P(i + 1, j, nb), c = P(i + 1, j + 1, nc), d = P(i, j + 1, nd);
                const int s = i / sub % 4;
                soft4(m, a, b, c, d, na, nb, nc, nd, s == 0 ? A_ : s == 2 ? B : C);
            }
        m.glow = false;
        for (int two = 0; two < 2; two++) { // chrome at both ends
            const vec3 o = V(0, two ? y0 + H : y0, 0), d = two ? UP : -UP;
            turned(m, o, d, { { -.03f, R * 1.02f, SI }, { -.03f, R * 1.22f, SI }, { .02f, R * 1.24f, SI * .8f }, { .03f, R * 1.36f, SI }, { .06f, R * 1.36f, SI }, { .08f, R * 1.22f, SI * .7f }, { .10f, R * 1.16f, SI }, { .15f, R * .92f, SI }, { .19f, R * .50f, SI * .8f }, { .20f, R * .3f, SI }, { .22f, R * .3f, SI }, { .22f, 0, SI } }, k);
        }
        if (stand) {
            turned(m, V(0, 0, 0), UP, { { 0, .30f, DK * 2 }, { .04f, .30f, SI }, { .06f, .24f, DK * 2 }, { .12f, .12f, SI }, { .16f, .055f, DK * 2 }, { .80f, .050f, SI }, { .84f, .085f, SI } }, k);
            m.glow = on;
            orb(m, V(0, y0 + H + .34f, 0), .135f, k, fine ? 16 : 6, [&](vec3) { return on ? mix(W, C, .3f) : W * .9f; });
            m.glow = false;
        } else {
            for (int two = 0; two < 2; two++) {
                const float y = two ? y0 + H + .08f : y0 - .08f;
                bar(m, V(0, y, .05f), V(0, y, .28f), .024f, fine ? 10 : 5, SI);
            }
            m.box(V(-.09f, y0 - .16f, .27f), V(.09f, y0 + H + .16f, .31f), DK * 2);
        }
    } else if (what == PA_CHAIR || what == PA_ARMCHAIR) {
        const float e = .38f;
        const int pn = fine ? 24 : 8, pr = fine ? 14 : 5;
        const vec3 LE = A_, PI_ = A_ * .62f;
        auto pad = [&](vec3 c, vec3 x, vec3 y, vec3 z, vec3 col) { pillow(m, c, x, y, z, e, pn, pr, col); };
        auto button = [&](vec3 c, vec3 n) { turned(m, c, n, { { -.004f, .017f, PI_ }, { .004f, .013f, PI_ }, { .007f, 0, PI_ } }, 8); };
        if (what == PA_CHAIR) {
            const float an = .16f + open_ * .85f, H = .56f;
            const vec3 up = f.way(-sinf(an), 0, cosf(an)), fw = f.way(cosf(an), 0, sinf(an)), piv = f.at(-.24f, 0, H + .05f);
            turned(m, V(0, 0, 0), UP, { { 0, .36f, SI * .7f }, { .02f, .36f, SI }, { .05f, .33f, SI }, { .075f, .20f, SI * .8f }, { .10f, .11f, SI }, { .30f, .10f, DK * 3 }, { .31f, .075f, SI }, { H - .10f, .07f, SI }, { H - .09f, .16f, DK * 3 }, { H - .05f, .18f, DK * 3 } }, k);
            hose(m, { f.at(.02f, .10f, .22f), f.at(.05f, .24f, .24f), f.at(.10f, .33f, .30f) }, { .012f }, fine ? 7 : 4, SI); // the lever that pumps it up
            orb(m, f.at(.10f, .33f, .30f), .024f, fine ? 10 : 5, fine ? 7 : 3, [&](vec3) { return DK; });
            f.brick(-.26f, .26f, -.25f, .25f, H - .05f, H - .01f, SI * .8f);
            pad(f.at(.02f, 0, H + .055f), f.R * .265f, UP * .075f, f.F * .285f, LE);
            pad(piv + up * .33f, f.R * .255f, up * .31f, fw * .065f, LE);
            pad(piv + up * .33f - fw * .055f, f.R * .270f, up * .325f, fw * .03f, SI * .8f);
            for (int two = 0; two < 2; two++) bar(m, piv + up * .60f + f.R * (two ? .06f : -.06f), piv + up * .78f + f.R * (two ? .06f : -.06f), .009f, fine ? 7 : 4, SI);
            pad(piv + up * .80f + fw * .015f, f.R * .135f, up * .075f, fw * .055f, LE);
            if (fine)
                for (int j = 0; j < 3; j++)
                    for (int i = 0; i < 3 + (j & 1); i++) button(piv + up * (.17f + j * .16f) + f.R * ((i - (2 + (j & 1)) * .5f) * .13f) + fw * .061f, fw);
            for (int two = 0; two < 2; two++) {
                const float g = two ? 1.0f : -1.0f;
                hose(m, curve({ f.at(-.20f, g * .30f, H - .03f), f.at(-.21f, g * .315f, H + .14f), f.at(-.15f, g * .32f, H + .235f), f.at(.12f, g * .32f, H + .245f), f.at(.24f, g * .32f, H + .19f), f.at(.23f, g * .305f, H + .02f), f.at(.17f, g * .27f, H - .03f) }, fine ? 6 : 2), { .017f }, fine ? 8 : 4, SI);
                pad(f.at(.01f, g * .32f, H + .275f), f.R * .046f, UP * .030f, f.F * .185f, LE);
                hose(m, curve({ f.at(.22f, g * .19f, H - .03f), f.at(.36f, g * .19f, H - .12f), f.at(.47f, g * .185f, .20f), f.at(.56f, g * .18f, .14f) }, fine ? 6 : 2), { .014f }, fine ? 8 : 4, SI);
            }
            f.beam(f.at(.45f, 0, .15f), f.at(.68f, 0, .19f), .40f, .36f, .022f, .022f, SI);
            for (int i = 0; i < (fine ? 7 : 3); i++) f.brick(.47f + i * (fine ? .028f : .07f), .480f + i * (fine ? .028f : .07f), -.165f, .165f, .163f + i * (fine ? .005f : .012f), .172f + i * (fine ? .005f : .012f), DK * 2);
            pad(f.at(.33f, 0, .36f), f.R * .16f, f.way(-.10f, 0, .12f), f.way(.025f, 0, .02f), LE);
        } else {
            for (int i = 0; i < 4; i++) turned(m, f.at(i & 1 ? .32f : -.30f, i & 2 ? .33f : -.33f, 0), UP, { { 0, .018f, B }, { .02f, .024f, B }, { .11f, .036f, B }, { .13f, .036f, B } }, fine ? 12 : 5);
            pad(f.at(0, 0, .22f), f.R * .43f, UP * .11f, f.F * .40f, LE * .92f);
            pad(f.at(.05f, 0, .38f), f.R * .27f, UP * .085f, f.F * .35f, LE * 1.04f);
            const vec3 up = f.way(-.20f, 0, .98f), fw = f.way(.98f, 0, .20f), c = f.at(-.33f, 0, .66f);
            pad(c, f.R * .42f, up * .36f, fw * .10f, LE);
            for (int two = 0; two < 2; two++) {
                const float g = two ? 1.0f : -1.0f;
                pad(f.at(0, g * .37f, .37f), f.R * .085f, UP * .20f, f.F * .40f, LE * .97f);
                m.keep = out.keep;
                turned(m, f.at(-.36f, g * .375f, .575f), f.F, { { 0, .085f, LE }, { .73f, .100f, LE }, { .755f, .092f, LE }, { .762f, .07f, PI_ }, { .757f, .02f, B }, { .765f, 0, B } }, fine ? 20 : 8);
                hose(m, curve({ c + up * .33f + f.R * (g * .26f) + fw * .02f, c + up * .33f + f.R * (g * .42f) + fw * .06f, c + up * .12f + f.R * (g * .44f) + fw * .12f, f.at(-.24f, g * .40f, .60f) }, fine ? 5 : 2), { .075f, .080f, .085f, .085f }, fine ? 12 : 5, LE);
                for (int i = 0; i < (fine ? 9 : 0); i++) turned(m, f.at(.385f, g * .318f + g * .104f * (i % 2), .20f + i * .035f), f.F, { { -.006f, .008f, B }, { .004f, .006f, B }, { .006f, 0, B } }, 6);
            }
            hose(m, { c + up * .33f - f.R * .30f, c + up * .33f + f.R * .30f }, { .08f }, fine ? 14 : 6, LE);
            if (fine)
                for (int j = 0; j < 4; j++) // tufted: buttons, and folds between them
                    for (int i = 0; i < 4 + (j & 1); i++) {
                        const int nn = 4 + (j & 1);
                        const vec3 p = c + up * (-.13f + j * .115f) + f.R * ((i - (nn - 1) * .5f) * .145f) + fw * (.098f - .012f * powf(fabsf((i - (nn - 1) * .5f) / 2.0f), 2));
                        button(p, fw);
                        if (j < 3)
                            for (int s = -1; s <= 1; s += 2) {
                                const vec3 to = p + up * .115f + f.R * (s * .0725f);
                                if (fabsf(dot(to - c, f.R)) < .31f) bar(m, p, to, .0035f, 4, PI_);
                            }
                    }
        }
    } else if (what == PA_MIRROR) {
        f.brick(-.02f, .05f, -.62f, .62f, .30f, 1.42f, A_);
        f.brick(.05f, .062f, -.54f, .54f, .38f, 1.34f, B);
        vec3 s[4];
        face4(f, .064f, -.45f, .45f, .47f, 1.25f, s);
        const int nx = fine ? 18 : 5; // a room that is not there
        auto tone = [&](float x, float y) { return mix(mix(V(.30f, .32f, .36f), V(.72f, .76f, .80f), y), W, .5f * (1 - smooth(0, .14f, fabsf(x + y * .5f - .75f))) + .3f * (1 - smooth(0, .05f, fabsf(x + y * .5f - 1.0f)))); };
        for (int j = 0; j < nx; j++)
            for (int i = 0; i < nx; i++) {
                const float a = i / (float)nx, b = (i + 1) / (float)nx, c = j / (float)nx, d = (j + 1) / (float)nx;
                auto P = [&](float x, float y) { return mix(mix(s[0], s[1], x), mix(s[3], s[2], x), y); };
                const vec3 p0[3] = { P(a, c), P(b, c), P(b, d) }, p1[3] = { P(a, c), P(b, d), P(a, d) }, nn[3] = { f.F, f.F, f.F }, c0[3] = { tone(a, c), tone(b, c), tone(b, d) }, c1[3] = { tone(a, c), tone(b, d), tone(a, d) };
                soft(m, p0, nn, c0);
                soft(m, p1, nn, c1);
            }
        const int n = tmax(6, tmin(fine ? 26 : 12, many)); // bulbs along both sides and the top
        for (int i = 0; i < n; i++) {
            const float t = (i + .5f) / n * (.88f * 2 + .98f);
            const vec3 p = t < .88f ? f.at(.062f, -.495f, .42f + t) : t < 1.86f ? f.at(.062f, -.49f + (t - .88f), 1.295f) : f.at(.062f, .495f, 1.30f - (t - 1.86f));
            turned(m, p, f.F, { { 0, .022f, SI }, { .012f, .020f, SI }, { .014f, .012f, SI } }, fine ? 10 : 5);
            const bool dead = !on || r() < v[PL_WORN] * .4f;
            m.glow = !dead;
            orb(m, p + f.F * .036f, .027f, fine ? 10 : 5, fine ? 7 : 3, [&](vec3) { return dead ? V(.75f, .74f, .70f) : mix(C, V(1, 1, 1), .35f); });
            m.glow = false;
        }
        f.brick(-.02f, .30f, -.68f, .68f, .24f, .30f, A_ * .9f); // the shelf
        f.both(-.02f, .20f, .50f, .55f, 0, .24f, A_ * .7f);
        for (int i = 0; i < 7; i++) {
            const float u = -.55f + i * .185f + r(-.02f, .02f), h = r(.09f, .19f), w = r(.022f, .036f);
            const vec3 c = mix(i & 1 ? C : B, i % 3 ? V(.20f, .34f, .40f) : V(.55f, .30f, .12f), .7f);
            turned(m, f.at(.16f + r(-.04f, .06f), u, .30f), UP, { { 0, w, c }, { h * .62f, w, c }, { h * .74f, w * .45f, c }, { h * .84f, w * .40f, SI }, { h, w * .40f, SI }, { h, 0, SI } }, fine ? 14 : 5);
        }
    } else if (what == PA_SCISSORS) {
        const float an = .04f + open_ * .55f;
        for (int two = 0; two < 2; two++) {
            const float g = two ? 1.0f : -1.0f, z = two ? -.012f : .012f, c = cosf(an), s = sinf(an);
            auto P = [&](float x, float y, float d) { return V(g * (x * c - y * s), y * c + x * s + 1, z + d); };
            const int n = fine ? 12 : 4; // the blade: hollow, with an edge
            for (int i = 0; i < n; i++) {
                const float a = i / (float)n, b = (i + 1) / (float)n;
                auto wide = [&](float t) { return .062f * powf(1 - t, .45f) + .002f; };
                const vec3 e0 = P(-.012f, a * 1.05f, 0), e1 = P(-.012f, b * 1.05f, 0), m0 = P(wide(a) * .45f, a * 1.05f, two ? -.014f : .014f), m1 = P(wide(b) * .45f, b * 1.05f, two ? -.014f : .014f), o0 = P(wide(a), a * 1.05f, 0), o1 = P(wide(b), b * 1.05f, 0);
                const vec3 fr = V(0, 0, two ? -1.0f : 1.0f);
                m.quad(e0, e1, m1, m0, SI * 1.12f, fr + V(-g * .5f, 0, 0));
                m.quad(m0, m1, o1, o0, SI * .86f, fr + V(g * .5f, 0, 0));
                m.quad(e0, e1, o1, o0, SI * .72f, -fr);
            }
            hose(m, curve({ P(.02f, .06f, 0), P(.0f, -.10f, 0), P(.05f, -.38f, 0), P(.085f, -.58f, 0) }, fine ? 6 : 2), { .034f, .032f, .024f, .023f, .022f, .021f, .021f, .021f }, fine ? 10 : 5, SI);
            const vec3 o = P(.165f, -.76f, 0), x = P(.165f + 1, -.76f, 0) - o, y = P(.165f, -.76f + 1, 0) - o;
            std::vector<vec3> loop;
            for (int i = 0; i <= (fine ? 28 : 10); i++) {
                const float t = 2 * PI * i / (fine ? 28 : 10);
                loop.push_back(o + x * (cosf(t) * .125f) + y * (sinf(t) * (two ? .20f : .165f)));
            }
            hose(m, loop, { .026f }, fine ? 10 : 5, A_, false);
            if (two) hose(m, curve({ P(.25f, -.90f, 0), P(.32f, -1.02f, 0), P(.32f, -1.12f, 0) }, fine ? 5 : 2), { .020f, .012f }, fine ? 8 : 4, SI);
        }
        turned(m, V(0, 1, -.030f), V(0, 0, -1), { { -.002f, .034f, B }, { .010f, .030f, B }, { .012f, 0, B } }, fine ? 16 : 7);
        turned(m, V(0, 1, .030f), V(0, 0, 1), { { -.002f, .028f, SI }, { .008f, .024f, SI }, { .010f, 0, SI } }, fine ? 16 : 7);
    } else if (what == PA_COMBS) {
        turned(m, V(0, 0, 0), UP, { { 0, .40f, SI }, { .06f, .40f, SI }, { .10f, .34f, C }, { .12f, .325f, C }, { .80f, .325f, mix(C, W, .35f) }, { .84f, .325f, mix(C, W, .55f) }, { 1.10f, .325f, mix(C, W, .7f) }, { 1.12f, .33f, SI }, { 1.12f, .36f, SI }, { 1.20f, .36f, SI }, { 1.21f, .30f, SI * .6f }, { 1.17f, .28f, DK }, { 1.17f, 0, DK } }, k);
        if (fine)
            for (int i = 0; i < 4; i++) { // light on the glass
                const float a = -PI * .5f + (i < 2 ? -.55f : .5f) + (i & 1) * .16f, w = i & 1 ? .02f : .05f;
                const vec3 a0 = round_(a - w), a1 = round_(a + w);
                soft4(m, a0 * .328f + UP * .20f, a1 * .328f + UP * .20f, a1 * .328f + UP * 1.02f, a0 * .328f + UP * 1.02f, a0, a1, a1, a0, W);
            }
        const int n = tmax(1, tmin(7, many));
        for (int i = 0; i < n; i++) {
            const float a = i * GOLD + 1, tl = r(.12f, .22f);
            const vec3 b = round_(a) * (n > 1 ? .15f : 0) + UP * 1.08f, d = norm(UP + round_(a) * tl), e = norm(cross(d, round_(a + r(-.4f, .4f)))), z = cross(d, e);
            const vec3 c = i % 3 == 0 ? A_ : i % 3 == 1 ? B : DK * 2;
            const float L = r(.50f, .72f);
            grow::brick(m, b + d * (L * .5f) + e * .05f, d * (L * .5f), e * .022f, z * .011f, c);
            const int teeth = fine ? 24 : 5;
            for (int t = 0; t < teeth; t++) grow::brick(m, b + d * (L * (.12f + .84f * (t + .5f) / teeth)) - e * .015f, d * (L / teeth * (t < teeth / 2 ? .16f : .26f)), e * .046f, z * .007f, c);
        }
    } else if (what == PA_RAZOR) {
        const float an = lerpf(.35f, 2.6f, open_);
        const vec3 piv = V(0, .10f, 0);
        auto P = [&](float a, float along, float over, float d) { return piv + V(cosf(a), sinf(a), 0) * along + V(-sinf(a), cosf(a), 0) * over + V(0, 0, d); };
        for (int two = 0; two < 2; two++) { // the scales
            const float z = two ? .026f : -.026f;
            const int n = fine ? 16 : 5;
            for (int i = 0; i < n; i++) {
                auto mid_ = [&](float t) { return P(0, -.06f + t * 1.12f, -.05f * sinf(t * PI), z); };
                auto half = [&](float t) { return .062f * powf(tmax(0.0f, sinf(PI * lerpf(.10f, .92f, t))), .5f); };
                const float a = i / (float)n, b = (i + 1) / (float)n;
                const vec3 c = (mid_(a) + mid_(b)) * .5f, x = (mid_(b) - mid_(a)) * .52f;
                grow::brick(m, c, x, UP * ((half(a) + half(b)) * .5f), V(0, 0, .010f), A_ * (.94f + .1f * noise(c * 9 + V(30, 30, 30), q.seed)));
            }
            for (int i = 0; i < 3; i++) turned(m, P(0, i * .5f, i == 1 ? -.05f : i ? -.01f : 0, two ? .036f : -.036f), V(0, 0, two ? 1.0f : -1.0f), { { 0, .016f, B }, { .006f, .012f, B }, { .008f, 0, B } }, fine ? 10 : 5);
        }
        const float a = PI - an; // the blade turns out of them
        hose(m, curve({ P(a, -.02f, 0, 0), P(a, .12f, .0f, 0), P(a, .30f, .015f, 0) }, fine ? 5 : 2), { .024f, .020f, .020f, .022f }, fine ? 8 : 4, SI);
        hose(m, curve({ P(a, -.02f, 0, 0), P(a, -.12f, .02f, 0), P(a, -.20f, .08f, 0) }, fine ? 5 : 2), { .022f, .016f, .012f, .010f }, fine ? 8 : 4, SI);
        const float g = 1;
        for (int two = 0; two < 2; two++) {
            const float z = two ? 1.0f : -1.0f;
            const vec3 nn = V(0, 0, z);
            const vec3 b0 = P(a, .28f, .035f * g, z * .020f), b1 = P(a, 1.02f, .035f * g, z * .020f), h0 = P(a, .29f, -.05f * g, z * .007f), h1 = P(a, 1.05f, -.05f * g, z * .007f), e0 = P(a, .31f, -.135f * g, z * .0012f), e1 = P(a, 1.03f, -.135f * g, z * .0012f);
            m.quad(b0, b1, h1, h0, SI, nn);
            m.quad(h0, h1, e1, e0, SI * 1.18f, nn);
        }
        m.quad(P(a, .28f, .035f, -.020f), P(a, 1.02f, .035f, -.020f), P(a, 1.02f, .035f, .020f), P(a, .28f, .035f, .020f), SI * .8f, P(a, 0, 1, 0) - piv);
        m.quad(P(a, 1.02f, .035f, -.020f), P(a, 1.05f, -.05f, -.007f), P(a, 1.05f, -.05f, .007f), P(a, 1.02f, .035f, .020f), SI * .8f, P(a, 1, 0, 0) - piv);
    } else if (what == PA_BRUSH) {
        turned(m, V(0, 0, 0), UP, { { .01f, 0, A_ }, { 0, .20f, A_ }, { .04f, .21f, A_ }, { .06f, .19f, A_ }, { .14f, .34f, A_ }, { .30f, .42f, A_ }, { .32f, .42f, B }, { .345f, .42f, A_ }, { .40f, .425f, A_ }, { .41f, .40f, A_ * .9f }, { .30f, .37f, A_ * .8f } }, k);
        m.ball(V(0, .36f, 0), V(.38f, .15f, .38f), fine ? 22 : 8, fine ? 12 : 5, W, fine ? .10f : .05f, q.seed, .10f);
        for (int i = 0; i < (fine ? 7 : 2); i++) m.ball(V(r(-.2f, .2f), .47f, r(-.2f, .2f)), V(.12f, .08f, .12f) * r(.6f, 1.1f), fine ? 10 : 5, fine ? 7 : 3, W, .06f, q.seed + i, .1f);
        const vec3 o = V(-.72f, 0, -.08f); // the brush stands on its handle
        turned(m, o, UP, { { 0, .15f, B }, { .03f, .16f, B }, { .10f, .12f, B }, { .17f, .075f, B }, { .26f, .11f, B }, { .33f, .125f, B }, { .38f, .10f, SI }, { .385f, .118f, SI }, { .43f, .118f, SI }, { .435f, .105f, C * .8f }, { .55f, .135f, C }, { .72f, .175f, mix(C, W, .7f) }, { .80f, .160f, W }, { .855f, .09f, W }, { .87f, 0, W } }, k);
        if (fine)
            for (int i = 0; i < 70; i++) {
                const vec3 d = round_(i * GOLD) * sqrtf(r());
                bar(m, o + d * .105f + UP * .45f, o + d * .182f + UP * (.86f - .07f * dot(d, d) + r(-.01f, .02f)), .0045f, 3, i % 3 ? mix(C, W, r()) : W);
            }
    } else if (what == PA_SAX) {
        std::vector<vec3> body;
        std::vector<float> rad;
        const int n = fine ? 66 : 20;
        const std::vector<vec3> line = curve({ V(0, 1.72f, 0), V(0, 1.30f, 0), V(0, .80f, 0), V(0, .42f, -.01f), V(0, .20f, -.09f), V(0, .13f, -.23f), V(0, .21f, -.37f), V(0, .42f, -.44f), V(0, .74f, -.47f), V(0, .98f, -.56f) }, 16);
        for (int i = 0; i <= n; i++) {
            const float t = i / (float)n * (line.size() - 1.001f);
            const int j = (int)t;
            const float s = i / (float)n;
            body.push_back(mix(line[j], line[j + 1], t - j));
            rad.push_back(s < .80f ? lerpf(.036f, .118f, s / .80f) : lerpf(.118f, .285f, powf((s - .80f) / .20f, 2.4f)));
        }
        hose(m, body, rad, fine ? 20 : 8, A_, false);
        const vec3 e = body.back(), ed = norm(body.back() - body[body.size() - 2]);
        turned(m, e, ed, { { 0, .285f, A_ * 1.1f }, { .012f, .292f, A_ * 1.1f }, { .010f, .275f, A_ * .75f }, { -.10f, .165f, A_ * .45f }, { -.24f, .10f, DK }, { -.25f, 0, DK } }, fine ? 26 : 9);
        hose(m, curve({ V(0, 1.72f, 0), V(0, 1.84f, .0f), V(0, 1.93f, .07f), V(0, 1.95f, .20f), V(0, 1.90f, .34f) }, fine ? 7 : 2), { .034f, .032f, .030f, .028f, .026f }, fine ? 12 : 5, A_);
        hose(m, { V(0, 1.905f, .31f), V(0, 1.86f, .44f), V(0, 1.835f, .52f) }, { .034f, .032f, .012f }, fine ? 12 : 5, DK);
        for (int i = 0; i < 3; i++) turned(m, V(0, i == 0 ? 1.70f : i == 1 ? .50f : 1.10f, 0), UP, { { -.02f, i == 0 ? .046f : i == 1 ? .100f : .074f, A_ * 1.1f }, { .02f, i == 0 ? .046f : i == 1 ? .097f : .071f, A_ * 1.1f } }, fine ? 18 : 7);
        const int keys = fine ? 11 : 5;
        for (int i = 0; i < keys; i++) { // keys down the front, and the rods they turn on
            const float t = i / (float)(keys - 1), y = lerpf(1.52f, .50f, t), R = lerpf(.028f, .062f, t), z = lerpf(.045f, .098f, t);
            const vec3 d = norm(V(i & 1 ? -.35f : .30f, 0, -1)), p = V(0, y, 0) + d * z;
            turned(m, p, d, { { 0, R * .8f, A_ * .7f }, { .014f, R, A_ * 1.08f }, { .022f, R * .96f, A_ * 1.08f }, { .024f, R * .5f, i % 3 ? A_ : B }, { .028f, 0, i % 3 ? A_ : B } }, fine ? 14 : 6);
            bar(m, p + d * .02f, V(.10f + .02f * t, y + .03f, -.03f), .006f, fine ? 5 : 3, A_ * .9f);
        }
        for (int two = 0; two < 2; two++) bar(m, V(two ? .115f : .095f, 1.56f, two ? -.02f : -.045f), V(two ? .14f : .125f, .42f, two ? -.02f : -.05f), .008f, fine ? 6 : 3, A_ * .9f);
        for (int i = 0; i < 2; i++) {
            const vec3 p = V(.12f, .56f + i * .20f, -.45f - i * .02f);
            turned(m, p, V(1, 0, 0), { { -.03f, .07f, A_ * .8f }, { .012f, .078f, A_ * 1.05f }, { .02f, .07f, A_ * 1.05f }, { .022f, 0, A_ } }, fine ? 18 : 7);
        }
        bar(m, V(0, .66f, -.10f), V(0, .66f, -.37f), .012f, fine ? 6 : 3, A_);
        if (stand) {
            for (int i = 0; i < 3; i++) {
                const vec3 d = round_(i * 2 * PI / 3 + PI / 2);
                hose(m, curve({ V(0, .30f, .14f), V(0, .16f, .10f) + d * .16f, V(0, -.10f, .02f) + d * .50f }, fine ? 5 : 2), { .017f }, fine ? 7 : 4, DK * 2);
            }
            bar(m, V(0, .20f, .13f), V(0, 1.0f, .15f), .016f, fine ? 7 : 4, DK * 2);
            ringAt(m, V(0, 1.0f, .03f), V(1, 0, 0), V(0, 0, 1), .105f, .014f, fine ? 16 : 7, fine ? 6 : 3, DK * 2);
        }
    } else if (what == PA_RECORDS) {
        f.brick(-.19f, .19f, -.20f, .20f, 0, .02f, A_ * .8f);
        for (int i = 0; i < 3; i++) {
            const float y = .02f + i * .085f;
            f.both(-.20f, .20f, .20f, .215f, y, y + .068f, A_ * r(.88f, 1.06f));
            f.brick(.185f, .20f, -.20f, .20f, y, y + .068f, A_ * r(.88f, 1.06f));
            f.brick(-.20f, -.185f, -.20f, .20f, y, y + .068f, A_ * r(.88f, 1.06f));
        }
        for (int i = 0; i < 4; i++) f.brick(i & 1 ? .165f : -.185f, i & 1 ? .185f : -.165f, i & 2 ? .18f : -.20f, i & 2 ? .20f : -.18f, .02f, .258f, A_ * .8f);
        const int n = tmax(3, tmin(fine ? 30 : 10, many));
        for (int i = 0; i < n; i++) {
            const float s = lerpf(-.150f, .130f, i / (float)(n - 1)), tl = lerpf(-.16f, .20f, i / (float)(n - 1)) * (1 + open_), u = r(-.012f, .012f);
            const vec3 up = f.way(sinf(tl), 0, cosf(tl)), fw = f.way(cosf(tl), 0, -sinf(tl)), b = f.at(s, u, .022f);
            vec3 c = r() < .4f ? B : r() < .5f ? C : mix(DK * 2, W, r());
            c = c * r(.7f, 1.1f);
            const float h = .315f + r(-.006f, .012f) + (i == n - 2 ? .06f : 0);
            grow::brick(m, b + up * (h * .5f), f.R * .157f, up * (h * .5f), fw * tmin(.004f, .11f / n), c);
            if (i == n - 1) { // the front one can be seen: a head in a circle, or bars
                turned(m, b + up * .20f + fw * .004f, fw, { { 0, .085f, C }, { .0008f, .082f, C }, { .001f, .050f, B }, { .0012f, 0, B } }, fine ? 32 : 10);
                grow::brick(m, b + up * .295f + fw * .0045f - f.R * .05f, f.R * .09f, up * .006f, fw * .0006f, W);
            }
        }
        const vec3 up = norm(f.way(-.34f, 0, .94f)), fw = norm(f.way(.94f, 0, .34f));
        record(f, f.at(.29f, -.10f, 0) + up * .150f, fw, .150f, C, .0022f); // one leans on the crate
    } else if (what == PA_WHISKEY) {
        const int n = fine ? 16 : 8;
        const vec3 G = V(.80f, .85f, .88f);
        lathe(m, V(0, 0, 0), UP, { { 0, .34f, G }, { .03f, .38f, G * .94f }, { .15f, .40f, G }, { .17f, .395f, A_ * .55f }, { .22f, .398f, A_ * .72f }, { .30f, .402f, A_ * .88f }, { .39f, .407f, A_ * 1.05f }, { .46f, .410f, mix(A_, W, .18f) }, { .50f, .412f, mix(A_, W, .40f) }, { .52f, .413f, G }, { .56f, .415f, G } }, n);
        for (int i = 0; i < n; i++) { // above the drink there is only the edge of the glass to see
            const vec3 d = round_(2 * PI * (i + .5f) / n);
            if (i % 2 == 0) hose(m, { d * .412f + UP * .54f, d * .420f + UP * .74f, d * .425f + UP * .93f }, { .012f, .004f, .010f }, fine ? 5 : 3, G);
        }
        ringAt(m, V(0, .93f, 0), V(1, 0, 0), V(0, 0, 1), .425f, .014f, fine ? 36 : 12, fine ? 8 : 4, W);
        turned(m, V(0, .515f, 0), UP, { { 0, .41f, mix(A_, W, .12f) }, { .004f, 0, A_ } }, n);
        for (int i = 0; i < tmax(1, tmin(4, many)); i++) {
            const vec3 o = round_(i * GOLD * .9f + 1) * (many > 1 ? .19f : .05f) + UP * (.53f + i * .035f), x = norm(V(r(.4f, 1), r(-.3f, .3f), r(-1, 1))), y = norm(cross(x, norm(V(r(-.3f, .3f), .2f, 1)))), z = cross(x, y);
            pillow(m, o, x * .13f, y * .13f, z * .13f, .28f, fine ? 16 : 8, fine ? 10 : 4, mix(V(.90f, .95f, .97f), A_, .16f));
        }
        turned(m, V(0, -.03f, 0), UP, { { 0, .60f, B }, { .025f, .60f, B * 1.1f }, { .03f, .56f, B * .9f }, { .03f, 0, B } }, k);
    } else if (what == PA_ASHTRAY) {
        turned(m, V(0, 0, 0), UP, { { 0, .42f, A_ }, { .03f, .46f, A_ }, { .15f, .50f, A_ }, { .20f, .49f, A_ * 1.1f }, { .21f, .45f, A_ * .9f }, { .19f, .40f, A_ * .8f }, { .08f, .33f, A_ * .6f }, { .06f, 0, A_ } }, k);
        for (int i = 0; i < 4; i++) turned(m, round_(i * PI / 2 + .4f) * .38f + UP * .205f, round_(i * PI / 2 + .4f), { { 0, .036f, A_ * .55f }, { .12f, .036f, A_ * .55f } }, fine ? 10 : 5);
        m.ball(V(.03f, .075f, .02f), V(.17f, .035f, .14f), fine ? 14 : 6, fine ? 7 : 4, V(.55f, .54f, .53f), .10f, q.seed, .2f);
        const vec3 d = norm(V(cosf(.4f), -.10f, sinf(.4f))), a = round_(.4f) * .70f + UP * .285f, b = a - V(d.x, 0, d.z) * .62f - UP * .05f; // a cigar in the notch
        const vec3 ax = norm(b - a);
        turned(m, a, ax, { { 0, 0, B }, { .004f, .034f, B }, { .05f, .046f, B }, { .14f, .048f, C }, { .19f, .048f, B }, { .54f, .046f, V(.62f, .61f, .60f) }, { .60f, .043f, V(.62f, .61f, .60f) } }, fine ? 14 : 6);
        m.glow = on;
        turned(m, a, ax, { { .60f, .043f, V(1, .34f, .08f) }, { .615f, .030f, V(1, .45f, .12f) }, { .618f, 0, V(1, .45f, .12f) } }, fine ? 14 : 6);
        m.glow = false;
        if (on) hose(m, curve({ a + ax * .62f, a + ax * .62f + V(.03f, .22f, .02f), a + ax * .62f + V(-.05f, .46f, .0f), a + ax * .62f + V(.05f, .74f, .03f), a + ax * .62f + V(-.02f, 1.02f, -.02f) }, fine ? 9 : 2), { .007f, .010f, .012f, .009f, .008f, .006f }, fine ? 6 : 3, V(.72f, .73f, .75f));
    } else if (what == PA_ROSE) {
        turned(m, V(0, 0, 0), UP, { { 0, .13f, B }, { .02f, .14f, B }, { .10f, .19f, B }, { .22f, .205f, B }, { .34f, .17f, B }, { .46f, .085f, B }, { .58f, .055f, B }, { .68f, .062f, B }, { .72f, .082f, B * 1.1f }, { .725f, .070f, B * .5f }, { .64f, .045f, DK }, { .64f, 0, DK } }, k);
        const int n = tmax(1, tmin(5, many));
        for (int i = 0; i < n; i++) {
            const vec3 d = i ? round_(i * GOLD) * r(.25f, .42f) : V(.05f + open_ * .4f, 0, -.05f);
            const float H = i ? r(1.15f, 1.45f) : 1.62f;
            const std::vector<vec3> s = curve({ V(0, .60f, 0), V(0, .85f, 0) + d * .15f, V(0, lerpf(.85f, H, .55f), 0) + d * .5f, V(0, H, 0) + d }, fine ? 7 : 3);
            hose(m, s, { .012f }, fine ? 6 : 3, V(.20f, .32f, .17f));
            const vec3 e = s.back(), up = norm(e - s[s.size() - 2]);
            rose(m, fine, e - up * .02f, norm(up + V(0, 0, -.55f)), .15f, A_, r);
            for (int j = 0; j < (fine ? 4 : 2); j++) {
                const vec3 b = s[s.size() * (2 + j) / 7], t = norm(round_(j * 2.6f + i) + UP * .35f);
                m.leaf(b, b + t * .10f + UP * .02f, b + t * .22f - UP * .03f, .055f, V(.20f, .34f, .18f) * r(.85f, 1.2f));
            }
            for (int j = 0; j < (fine ? 5 : 0); j++) {
                const vec3 t = norm(round_(j * 1.3f) - up * .4f);
                m.leaf(e, e + t * .06f, e + t * .11f - UP * .02f, .022f, V(.22f, .36f, .19f));
            }
        }
    } else if (what == PA_BLINDS) {
        const int n = tmax(5, many);
        const float Wd = .62f, H = 1.7f, a = lerpf(1.25f, .05f, open_), h = H / n;
        f.brick(-.04f, .04f, -Wd - .02f, Wd + .02f, H + .02f, H + .09f, A_ * .9f);
        for (int i = 0; i < n; i++) {
            const float y = .06f + h * (i + .5f), wob = r(-1, 1) * v[PL_WORN] * .10f, bent = r() < v[PL_WORN] * .3f ? .05f : 0;
            const vec3 x = f.way(cosf(a), 0, -sinf(a)) * (h * .60f), nn = norm(f.way(sinf(a), 0, cosf(a)));
            const int parts = fine ? 4 : 1; // a slat is bowed
            for (int s = 0; s < parts; s++)
                for (int half = 0; half < 2; half++) {
                    auto P = [&](float t, float c) {
                        const float u = lerpf(-Wd, Wd, t);
                        return f.at(0, u, y + wob * u - bent * (1 - fabsf(t * 2 - 1))) + x * c + nn * (h * .13f * (1 - c * c));
                    };
                    const float t0 = s / (float)parts, t1 = (s + 1) / (float)parts, c0 = half ? 0.0f : -1.0f, c1 = half ? 1.0f : 0.0f;
                    const vec3 na = nn + x * (c0 * .35f / h), nb = nn + x * (c1 * .35f / h), z = nn * .002f;
                    soft4(m, P(t0, c0) + z, P(t1, c0) + z, P(t1, c1) + z, P(t0, c1) + z, na, na, nb, nb, A_);
                    soft4(m, P(t0, c0) - z, P(t1, c0) - z, P(t1, c1) - z, P(t0, c1) - z, -na, -na, -nb, -nb, A_ * .7f);
                }
        }
        f.brick(-.03f, .03f, -Wd, Wd, 0, .035f, A_ * .9f);
        for (int i = 0; i < 3; i++) {
            const float u = (i - 1) * Wd * .72f;
            for (int two = 0; two < 2; two++) bar(m, f.at(two ? h * .55f + .004f : -h * .55f - .004f, u, .03f), f.at(two ? h * .55f + .004f : -h * .55f - .004f, u, H + .04f), .003f, 3, W * .8f);
        }
        bar(m, f.at(.05f, Wd * .92f, H + .03f), f.at(.06f, Wd * .92f, H * .42f), .006f, fine ? 6 : 3, W * .8f);
        if (on) { // the street behind it at night
            m.glow = true;
            const int g = fine ? 24 : 6;
            for (int i = 0; i < g; i++) {
                const float t0 = i / (float)g, t1 = (i + 1) / (float)g;
                m.quad(f.at(-h - .05f, -Wd, .05f + t0 * H), f.at(-h - .05f, Wd, .05f + t0 * H), f.at(-h - .05f, Wd, .05f + t1 * H), f.at(-h - .05f, -Wd, .05f + t1 * H), mix(B, C, t0), f.F);
            }
            m.glow = false;
            f.brick(-h - .07f, -h - .055f, -Wd - .02f, Wd + .02f, .03f, H + .08f, DK * 2);
        }
    } else { // a lamp on a long bent arm
        turned(m, V(0, 0, .35f), UP, { { 0, .24f, B }, { .05f, .24f, B }, { .065f, .225f, B }, { .07f, .03f, A_ }, { .10f, .02f, A_ } }, k);
        const float reach_ = lerpf(.2f, 1.3f, open_);
        const std::vector<vec3> arm = curve({ V(0, .08f, .35f), V(0, .9f, .37f), V(0, 1.62f, .30f), V(0, 1.98f, .35f - reach_ * .45f), V(0, 1.86f, .35f - reach_ * .90f), V(0, 1.70f, .35f - reach_) }, fine ? 9 : 3);
        hose(m, arm, { .017f }, fine ? 9 : 4, A_);
        const vec3 e = arm.back();
        turned(m, e, -UP, { { -.06f, .02f, A_ }, { -.03f, .06f, A_ }, { .02f, .14f, A_ }, { .10f, .205f, A_ }, { .20f, .24f, A_ }, { .205f, .235f, C }, { .10f, .195f, C }, { .03f, .12f, C } }, k);
        m.glow = on;
        orb(m, e - UP * .13f, .085f, fine ? 18 : 7, fine ? 12 : 5, [&](vec3) { return on ? mix(C, V(1, 1, 1), .45f) : W * .85f; });
        m.glow = false;
    }
    putDown(m, out, v[PL_SIZE], q.seed);
}
