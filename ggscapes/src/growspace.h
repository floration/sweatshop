// growspace.h - outer space: what flies there, what people build on a moon, and asteroids and living things nobody has a name for.
// Included by growdeep.h, inside its namespace, after growsea.h. Everything looks toward -z and is built in meters, more or less; landed
// turns it round at the end and makes it as big as it was asked for.
#pragma once

enum { K_CRAFT = 35, K_MOONBASE = 36, K_ALIEN = 37 }; // their places among the kinds

// ---- tools
static const vec3 EX = { 1, 0, 0 }, EZ = { 0, 0, 1 };
struct Yard { // where a ship is built: what everything in it needs to know
    Mold& m;
    Rng& r;
    bool fine, lit;
    float busy; // how much is bolted onto it
    vec3 A, B, C;
    int n(int near_, int far_) const { return fine ? near_ : far_; }
};
static void landed(const Mold& in, Mold& out, float size, u32 seed) { // putDown, and rods stay as thick as they were next to the rest
    if (in.v.empty()) return;
    vec3 lo = V(1e9f, 1e9f, 1e9f), hi = -lo;
    for (const Vtx& t : in.v) lo = V(tmin(lo.x, t.p[0]), tmin(lo.y, t.p[1]), tmin(lo.z, t.p[2])), hi = V(tmax(hi.x, t.p[0]), tmax(hi.y, t.p[1]), tmax(hi.z, t.p[2]));
    const float k = size / tmax(1e-4f, tmax(hi.x - lo.x, tmax(hi.y - lo.y, hi.z - lo.z)));
    const size_t from = out.v.size();
    putDown(in, out, size, seed);
    for (size_t i = from; i < out.v.size(); i++)
        if (out.v[i].n[3] < 0) out.v[i].n[3] = (int8_t)-clampf(-out.v[i].n[3] * k + .5f, 1, 127);
}
static void wear(Mold& m, float worn, u32 seed, vec3 dust) { // grime in patches, and dust that comes up from below
    if (worn < .01f || m.v.empty()) return;
    float lo = 1e9f, hi = -1e9f, wide = 0;
    for (const Vtx& t : m.v) lo = tmin(lo, t.p[1]), hi = tmax(hi, t.p[1]), wide = tmax(wide, tmax(fabsf(t.p[0]), fabsf(t.p[2])));
    const float S = tmax(hi - lo, wide);
    for (Vtx& t : m.v) {
        if (t.n[3] == 127) continue;
        const vec3 p = V(t.p[0], t.p[1], t.p[2]) * (1 / S), c = V(t.c[0], t.c[1], t.c[2]) * (1 / 255.0f);
        const float low = 1 - smooth(0, .45f, (t.p[1] - lo) / tmax(1e-4f, hi - lo)), k = clampf(worn * (.75f * patch(p, 5, seed, 2) + .35f * patch(p, 19, seed + 4, 2) + .4f * low), 0, .92f);
        const vec3 q = mix(c, mix(c * .45f, dust, .45f), k);
        t.c[0] = (u8)(clampf(q.x, 0, 1) * 255), t.c[1] = (u8)(clampf(q.y, 0, 1) * 255), t.c[2] = (u8)(clampf(q.z, 0, 1) * 255);
    }
}
static void clutter(Yard& y, vec3 c, vec3 X, vec3 Z, vec3 up, int n, float s) { // boxes, pipes and lights bolted onto a face. X, Z: half of it each way
    const int k = (int)((y.fine ? n : n / 6.0f) * y.busy + .5f);
    const vec3 x = norm(X), z = norm(Z);
    const float big = y.fine ? 1 : 1.7f;
    for (int i = 0; i < k; i++) {
        const vec3 p = c + X * y.r(-.86f, .86f) + Z * y.r(-.86f, .86f);
        const bool turn = y.r() < .5f;
        const float a = s * big * y.r(.12f, .5f), b = s * big * y.r(.2f, .85f), h = s * y.r(.05f, .32f) * y.r(.5f, 1.2f), w = y.r();
        const vec3 col = w < .10f ? y.B * y.r(.7f, 1) : w < .34f ? y.A * .42f : y.A * y.r(.66f, 1.02f);
        if (y.fine && w > .90f) { // a pipe along the skin
            hose(y.m, { p - x * b, p - x * b + up * h, p + x * b + up * h, p + x * b }, { s * .045f }, 5, y.C * y.r(.7f, 1), false);
            continue;
        }
        brick(y.m, p + up * (h * .5f), x * (turn ? a : b), up * h, z * (turn ? b : a), col);
        if (y.fine && y.lit && w > .80f) {
            y.m.glow = true;
            brick(y.m, p + up * (h * 1.55f), x * (s * .035f), up * (s * .02f), z * (s * .035f), w > .86f ? V(1, .30f, .20f) : V(1, .92f, .70f));
            y.m.glow = false;
        }
    }
}
static void glowRow(Yard& y, vec3 a, vec3 b, vec3 out, int n, float w, float h, vec3 col) { // windows, some of them dark
    const vec3 d = norm(b - a), u = norm(cross(out, d));
    if (!y.fine) n = tmax(1, n / 3), w *= 2.2f;
    for (int i = 0; i < n; i++) {
        const vec3 p = mix(a, b, (i + .5f) / n);
        const bool on = y.lit && y.r() < .82f;
        y.m.glow = on;
        y.m.quad(p - d * w - u * h, p + d * w - u * h, p + d * w + u * h, p - d * w + u * h, on ? col * y.r(.75f, 1.05f) : V(.05f, .07f, .10f), out);
        y.m.glow = false;
    }
}
static void bell(Yard& y, vec3 o, vec3 d, float R, float L, vec3 hot) { // the nozzle of an engine, open toward d
    const vec3 G = y.C * .75f, K = V(.07f, .065f, .065f);
    if (!y.fine) turned(y.m, o, d, { { -L * .15f, R * .42f, G * .7f }, { L * .34f, R * .68f, G * .9f }, { L, R, G * .5f }, { L * .5f, R * .66f, K }, { L * .45f, 0, K } }, 6);
    else turned(y.m, o, d, { { -L * .15f, R * .42f, G * .7f },{ L * .10f, R * .40f, G }, { L * .34f, R * .68f, G * .9f }, { L * .66f, R * .88f, G * .75f }, { L, R, G * .5f }, { L * .98f, R * .92f, K }, { L * .45f, R * .66f, K }, { L * .44f, 0, K } }, y.n(18, 7));
    if (y.fine)
        for (int j = 1; j < 4; j++) {
            const Axes f = axes(d);
            donut(y.m, o + d * (L * (.28f + .19f * j)), f.x, f.y, R * (.64f + .10f * j), R * .035f, 14, 3, [&](vec3) { return G * .9f; });
        }
    if (!y.lit) return;
    y.m.glow = true;
    turned(y.m, o, d, { { L * .52f, R * .70f, hot * .75f }, { L * .56f, R * .42f, mix(hot, V(1, 1, 1), .6f) }, { L * .58f, 0, V(1, 1, 1) } }, y.n(18, 7));
    y.m.glow = false;
}
static void solar(Yard& y, vec3 o, vec3 d, vec3 s, float L, float W, int n) { // a wing of solar cells from o along d, as wide as W
    const vec3 nn = norm(cross(d, s)), frame = V(.62f, .63f, .66f);
    if (!y.fine) n = tmax(1, n / 3);
    for (int i = 0; i < n; i++) {
        const float half = L * .47f / n;
        const vec3 c = o + d * (L * (i + .5f) / n);
        brick(y.m, c, d * half, nn * (W * .010f), s * (W * .5f), frame);
        const int cu = y.n(2, 1), cv = y.n(5, 1);
        for (int g = -1; g <= 1; g += 2)
            for (int a = 0; a < cu; a++)
                for (int b = 0; b < cv; b++) {
                    const vec3 p = c + d * (half * (-1 + (2 * a + 1.0f) / cu)) + s * (W * (-.5f + (b + .5f) / cv)) + nn * (g * W * .0125f), e = d * (half * .92f / cu), f = s * (W * .465f / cv);
                    y.m.quad(p - e - f, p + e - f, p + e + f, p - e + f, mix(V(.05f, .08f, .20f), V(.11f, .19f, .42f), y.r()), nn * (float)g);
                }
    }
    bar(y.m, o - d * (L * .08f), o + d * L, W * .022f, y.n(6, 3), frame * .85f);
}
static void can(Yard& y, vec3 a, vec3 b, float R, vec3 col, int rings = 3) { // a pressurized module, with a rounded end on each side
    const float L = len(b - a);
    const vec3 d = (b - a) * (1 / L), G = y.C * .8f;
    const int n = y.n(22, 8);
    turned(y.m, a, d, { { 0, 0, G * .6f }, { 0, R * .50f, G }, { tmin(L * .12f, R * .4f), R, col }, { L * .5f, R, col * .96f }, { L - tmin(L * .12f, R * .4f), R, G }, { L, R * .50f, G * .6f }, { L, 0, G * .6f } }, n);
    const Axes f = axes(d);
    for (int j = 0; j < (y.fine ? rings : 0); j++) donut(y.m, a + d * (L * (.16f + .68f * (rings > 1 ? j / (rings - 1.0f) : .5f))), f.x, f.y, R * 1.005f, R * .035f, n, 4, [&](vec3) { return col * .72f; });
}
struct Sec { // one cross section of a hull: where, half as wide, half as high, how far up, and how round (.3 a box, 1 round, 2 a diamond)
    float z, w, h, y, e;
};
template <class CF> static void hullOf(Mold& m, const std::vector<Sec>& s, int n, int each, const CF& C) {
    const int S = (int)s.size() - 1;
    net(
        m, n, S * each, true, BODY,
        [&](float u, float v) {
            const float f = v * S, a = 2 * PI * u;
            const int i = tmin(S - 1, (int)(f + 1e-4f));
            const float t = f - i, e = lerpf(s[i].e, s[i + 1].e, t);
            return V(lerpf(s[i].w, s[i + 1].w, t) * sgnPow(cosf(a), e), lerpf(s[i].y, s[i + 1].y, t) + lerpf(s[i].h, s[i + 1].h, t) * sgnPow(sinf(a), e), lerpf(s[i].z, s[i + 1].z, t));
        },
        C);
}
static void wedge(Mold& m, float z0, float z1, float w0, float w, float y0, float y1, vec3 col) { // a flat wedge that points to -z
    const vec3 a = V(-w0, y0, z0), b = V(w0, y0, z0), c = V(w, y0, z1), d = V(-w, y0, z1), k = V(0, 1, 0) * (y1 - y0), in = V(0, 0, (z1 - z0) * .03f);
    const vec3 A = a + k + in, B = b + k + in, C = c + k - V(w * .04f, 0, 0), D = d + k + V(w * .04f, 0, 0);
    m.quad(A, B, C, D, col * 1.04f, UP);
    m.quad(a, b, c, d, col * .6f, -UP);
    m.quad(a, b, B, A, col * .9f, -EZ);
    m.quad(b, c, C, B, col * .86f, EX);
    m.quad(d, a, A, D, col * .86f, -EX);
    m.quad(c, d, D, C, col * .7f, EZ);
}
static void wheel(Yard& y, vec3 c, vec3 ax, float R, float W) {
    const vec3 T = V(.13f, .13f, .14f), H = y.C;
    turned(y.m, c, ax, { { -W, 0, H * .7f }, { -W, R * .58f, H * .5f }, { -W, R * .66f, T }, { -W * .7f, R * .98f, T * 1.1f }, { W * .7f, R * .98f, T }, { W, R * .66f, T }, { W, R * .58f, H * .6f }, { W * .5f, R * .3f, H * .9f }, { W * 1.1f, R * .16f, H }, { W * 1.1f, 0, H } }, y.n(20, 8));
    if (!y.fine) return;
    const Axes f = axes(ax);
    for (int i = 0; i < 18; i++) {
        const vec3 d = f.at(i * PI / 9), t = f.at(i * PI / 9 + PI / 2);
        brick(y.m, c + d * R, t * (R * .06f), d * (R * .035f), f.ax * (W * .86f), T * .8f);
    }
}
static void legTo(Yard& y, vec3 hip, vec3 foot, float r) { // a leg with a pad under it
    hose(y.m, { hip, foot + UP * (r * 1.2f) }, { r * 1.15f, r * .8f }, y.n(8, 4), y.C);
    turned(y.m, foot, UP, { { 0, 0, y.C * .5f }, { 0, r * 4.2f, y.C * .8f }, { r * .7f, r * 4.2f, y.C }, { r * 1.5f, r * 1.2f, y.C * .9f }, { r * 1.6f, 0, y.C } }, y.n(14, 6));
}
static void suit(Yard& y, vec3 p, float H, float yaw, float wave) { // somebody in a space suit
    Mold one;
    one.keep = y.m.keep;
    Yard s = { one, y.r, y.fine, y.lit, 1, y.A, y.B, y.C };
    const vec3 W = y.A, G = V(.34f, .35f, .38f);
    const int n = y.n(10, 5), k = y.n(8, 3);
    pillow(one, V(0, 1.22f, 0), V(.25f, 0, 0), V(0, .30f, 0), V(0, 0, .18f), .72f, y.n(14, 6), y.n(10, 4), W);
    pillow(one, V(0, .92f, 0), V(.21f, 0, 0), V(0, .14f, 0), V(0, 0, .16f), .8f, n, k, W * .9f);
    pillow(one, V(0, 1.27f, .25f), V(.21f, 0, 0), V(0, .31f, 0), V(0, 0, .12f), .3f, y.n(12, 5), k, W * .96f);
    orb(one, V(0, 1.66f, -.01f), .185f, y.n(18, 7), y.n(12, 5), [&](vec3) { return W; });
    pillow(one, V(0, 1.665f, -.075f), V(.150f, 0, 0), V(0, .125f, 0), V(0, 0, .135f), .9f, y.n(16, 6), y.n(10, 4), V(.80f, .56f, .20f));
    if (s.fine) {
        pillow(one, V(-.04f, 1.71f, -.202f), V(.05f, 0, 0), V(0, .018f, 0), V(0, 0, .012f), .9f, 8, 5, V(1, .95f, .78f));
        brick(one, V(0, 1.22f, -.20f), V(.12f, 0, 0), V(0, .08f, 0), V(0, 0, .04f), G);
        for (int i = 0; i < 3; i++) brick(one, V(-.07f + .07f * i, 1.24f, -.245f), V(.018f, 0, 0), V(0, .018f, 0), V(0, 0, .006f), i == 1 ? y.B : W);
        brick(one, V(.13f, 1.40f, -.165f), V(.055f, 0, 0), V(0, .035f, 0), V(0, 0, .012f), y.B);
        for (int g = -1; g <= 1; g += 2) hose(one, { V(g * .10f, 1.20f, -.22f), V(g * .24f, 1.10f, -.17f), V(g * .25f, 1.24f, .16f) }, { .020f }, 5, G, false);
        donut(one, V(0, 1.50f, 0), EX, EZ, .16f, .030f, 16, 6, [&](vec3) { return G; });
    }
    for (int g = -1; g <= 1; g += 2) {
        const float up = g > 0 ? wave : 0;
        const vec3 sh = V(g * .25f, 1.40f, 0), el = mix(V(g * .40f, 1.12f, -.04f), V(g * .47f, 1.52f, -.05f), up), ha = mix(V(g * .38f, .90f, -.20f), V(g * .44f, 1.84f, -.08f), up);
        hose(one, { sh, el, ha }, { .105f, .090f, .075f }, n, W);
        orb(one, el, .092f, n, k, [&](vec3) { return W * .82f; });
        orb(one, ha, .080f, n, k, [&](vec3) { return G; });
        const vec3 hip = V(g * .11f, .90f, 0), kn = V(g * .15f, .50f, -.05f), an = V(g * .16f, .12f, .02f);
        hose(one, { hip, kn, an }, { .125f, .108f, .095f }, n, W);
        orb(one, kn, .112f, n, k, [&](vec3) { return W * .82f; });
        if (s.fine) hose(one, { mix(hip, kn, .45f), mix(hip, kn, .60f) }, { .124f, .122f }, 10, y.B);
        pillow(one, V(g * .16f, .06f, -.05f), V(.090f, 0, 0), V(0, .065f, 0), V(0, 0, .17f), .55f, n, k, G);
    }
    spread(y.m, one, p, yaw, H / 1.85f);
}

// ---- what flies
static const char* const CRAFTS[] = { "moon rocket", "heavy launcher", "rocket of the fifties", "shuttle", "capsule", "crew ship", "lander", "probe", "satellite", "space telescope", "space station", "ring station", "cargo hauler", "star fighter", "mining ship", "colony ship", "star cruiser", "escape pod", "wrecked ship" };
enum { SC_ROCKET, SC_HEAVY, SC_RETRO, SC_SHUTTLE, SC_CAPSULE, SC_CREW, SC_LANDER, SC_PROBE, SC_SAT, SC_SCOPE, SC_STATION, SC_RING, SC_HAULER, SC_FIGHTER, SC_MINER, SC_COLONY, SC_CRUISER, SC_POD, SC_WRECK };
enum { SF_WHAT, SF_SIZE, SF_MANY, SF_WIDE, SF_BUSY, SF_WORN, SF_LIT };
static const Knob SPACECRAFT[] = {
    { "what", 0, 18, 1, 0, CRAFTS },
    { "size, m", .5f, 400, .5f, 0, 0 },
    { "engines, wings, holds", 1, 12, 1, 0, 0 },
    { "width", .5f, 2, .01f, 0, 0 },
    { "bolted on", 0, 2, .01f, "looks", 0 },
    { "worn", 0, 1, .01f, 0, 0 },
    { "lights, engines", 0, 1, 1, 0, NOYES },
};
static void checksOn(Mold& m, vec3 o, float h0, float h1, float R, int n, int parts, vec3 a, vec3 b) { // the black and white one sees a rocket roll by
    for (int i = 0; i < n; i++) {
        const vec3 d0 = round_(2 * PI * i / n), d1 = round_(2 * PI * (i + 1) / n);
        soft4(m, o + d0 * R + UP * h0, o + d1 * R + UP * h0, o + d1 * R + UP * h1, o + d0 * R + UP * h1, d0, d1, d1, d0, i * parts / n % 2 ? a : b);
    }
}
static void stack(Yard& y, vec3 o, float H, float R, int engines, bool pointed) { // stages on top of each other, standing on o
    const vec3 A = y.A, B = y.B, K = V(.10f, .10f, .11f);
    const int n = y.n(28, 9);
    std::vector<Turn> p = { { 0, 0, K }, { 0, R * 1.02f, K }, { H * .03f, R * 1.02f, A }, { H * .20f, R, A * .97f }, { H * .36f, R, B }, { H * .39f, R, A }, { H * .425f, R, K }, { H * .455f, R * .96f, A }, { H * .62f, R * .96f, A * .95f }, { H * .66f, R * .96f, K }, { H * .69f, R * .82f, A } };
    if (pointed) {
        const Turn t[] = { { H * .72f, R * .82f, B }, { H * .735f, R * .82f, A }, { H * .80f, R * .50f, A }, { H * .855f, R * .50f, K }, { H * .86f, R * .46f, A * .9f }, { H * .905f, R * .14f, A }, { H * .91f, R * .05f, B }, { H * .985f, R * .04f, B }, { H, 0, B } };
        for (const Turn& k : t) p.push_back(k);
    } else {
        const Turn t[] = { { H * .72f, R * 1.06f, A }, { H * .82f, R * 1.06f, A }, { H * .88f, R * .94f, A }, { H * .94f, R * .66f, A * .97f }, { H * .98f, R * .30f, A * .94f }, { H, 0, A } };
        for (const Turn& k : t) p.push_back(k);
    }
    turned(y.m, o, UP, p, n);
    checksOn(y.m, o, H * .205f, H * .27f, R * 1.006f, n, 4, A, K);
    checksOn(y.m, o, H * .47f, H * .53f, R * .968f, n, 4, K, A);
    if (y.fine) {
        for (int i = 0; i < 4; i++) { // what runs down its side
            const vec3 d = round_(i * PI / 2 + .5f);
            brick(y.m, o + d * R + UP * (H * .21f), V(-d.z, 0, d.x) * (R * .05f), UP * (H * .17f), d * (R * .05f), A * .8f);
        }
        const Axes f = axes(UP);
        for (float t : { .10f, .15f, .32f, .56f, .60f }) donut(y.m, o + UP * (H * t), f.x, f.y, R * (t > .45f ? .965f : 1.005f), R * .02f, n, 4, [&](vec3) { return A * .75f; });
    }
    const float er = engines == 1 ? R * .62f : R * tmin(.42f, 1.7f / engines);
    for (int i = 0; i < engines; i++) {
        const bool mid = i == 0 && engines % 4 != 0;
        const int ring = engines - (engines % 4 != 0);
        bell(y, o + (mid ? V(0, 0, 0) : round_(i * 2 * PI / tmax(1, ring) + .4f) * (R * .64f)), -UP, er, H * .030f + er * .9f, V(1, .72f, .36f));
    }
}
static void craft(const Made& q, Mold& out, bool fine) {
    const float* v = q.v;
    const int what = (int)v[SF_WHAT], many = (int)v[SF_MANY];
    const float W = v[SF_WIDE];
    const u32 sd = q.seed;
    Mold m;
    m.keep = out.keep;
    Rng r(sd, 110);
    Yard y = { m, r, fine, v[SF_LIT] > .5f, v[SF_BUSY], q.c[0], q.c[1], q.c[2] };
    const vec3 A = y.A, B = y.B, C = y.C, K = V(.08f, .085f, .095f), WARM = V(1, .90f, .66f), COLD = V(.60f, .85f, 1), GOLD_ = V(.86f, .62f, .24f);
    auto glass = [&](vec3 c, vec3 X, vec3 Y, vec3 Z) { // a canopy: dark, with the sky in it
        pillow(m, c, X, Y, Z, .85f, y.n(16, 7), y.n(10, 4), V(.10f, .16f, .24f));
        if (fine) pillow(m, c + Y * .30f - Z * .10f, X * .72f, Y * .74f, Z * .70f, .85f, 14, 8, V(.40f, .56f, .70f));
    };
    auto plated = [&](vec3 base, float often) { // a hull in plates that were not all painted on the same day
        return [&, base, often](float u, float t, vec3, vec3 nn) { return base * (.84f + .20f * spot((int)(u * 10 + .5f), (int)(t * often + .5f), 3, sd)) * (.92f + .10f * nn.y); };
    };
    if (what == SC_ROCKET || what == SC_HEAVY) {
        const float H = 50, R = 2.6f * W;
        stack(y, V(0, 0, 0), H, R, many, what == SC_ROCKET);
        if (what == SC_ROCKET)
            for (int i = 0; i < 4; i++) {
                const vec3 d = round_(i * PI / 2 + PI / 4);
                foil(m, fine, d * R + UP * 5.5f, d * (R * 2.0f) + UP * 1.6f, -UP, V(-d.z, 0, d.x), 5.0f, 2.0f, .10f, A * .92f, K);
            }
        else
            for (int g = -1; g <= 1; g += 2) { // two more beside it
                const vec3 o = V(g * R * 2.02f, 0, 0);
                turned(m, o, UP, { { 0, 0, K }, { 0, R * .94f, K }, { H * .03f, R * .94f, A }, { H * .30f, R * .94f, B }, { H * .33f, R * .94f, A }, { H * .56f, R * .94f, K }, { H * .575f, R * .90f, A * .95f }, { H * .64f, R * .52f, A * .95f }, { H * .68f, R * .14f, A }, { H * .69f, 0, A } }, y.n(24, 8));
                for (int i = 0; i < tmin(many, 5); i++) bell(y, o + (i ? round_(i * PI / 2) * (R * .5f) : V(0, 0, 0)), -UP, R * .30f, 2.6f, V(1, .72f, .36f));
                for (float t : { .10f, .52f }) brick(m, V(g * R * 1.02f, H * t, 0), V(R * .2f, 0, 0), V(0, .35f, 0), V(0, 0, R * .3f), C);
            }
    } else if (what == SC_RETRO) { // like on the cover of a magazine
        const float R = 1.9f * W;
        const int n = y.n(36, 10);
        std::vector<Turn> p;
        const int rows = y.n(26, 9);
        for (int i = 0; i <= rows; i++) {
            const float t = i / (float)rows, w = powf(sinf(PI * clampf(t * .83f + .17f, 0, 1)), .72f);
            p.push_back({ 1.2f + 12.8f * t, i == rows ? .02f : R * w, t > .74f ? B : t > .44f && t < .50f ? B * .95f : A * (.94f + .06f * t) });
        }
        turned(m, V(0, 0, 0), UP, p, n);
        turned(m, V(0, 1.2f, 0), UP, { { -.02f, 0, K }, { 0, R * .51f, K } }, n);
        rod(m, V(0, 13.9f, 0), V(0, 15.6f, 0), .07f, .02f, y.n(6, 3), C);
        orb(m, V(0, 15.6f, 0), .12f, y.n(10, 5), y.n(8, 3), [&](vec3) { return B; });
        bell(y, V(0, 1.25f, 0), -UP, R * .46f, 1.1f, V(1, .70f, .32f));
        const int fins = tmax(3, tmin(many, 6));
        for (int i = 0; i < fins; i++) {
            const vec3 d = round_(i * 2 * PI / fins + .5f), s = V(-d.z, 0, d.x);
            const std::vector<vec3> edge = { d * (R * .90f) + UP * 6.0f, d * (R * 1.55f) + UP * 4.2f, d * (R * 1.95f) + UP * 1.8f, d * (R * 2.0f) + UP * 0 };
            const int k = y.n(10, 4);
            for (int side = -1; side <= 1; side += 2)
                net(m, 3, k, false, s * (float)side, [&](float u, float t) { const vec3 e = onLine(edge, t), in = d * (R * .55f) + UP * lerpf(5.4f, 1.7f, t); return mix(e, in, u) + s * (side * .14f * powf(u, .6f)); }, [&](float u, float, vec3, vec3) { return B * (u < .3f ? 1.08f : .92f); });
            orb(m, d * (R * 2.0f) + UP * .1f, .16f, y.n(10, 5), y.n(8, 3), [&](vec3) { return C; });
        }
        for (int i = 0; i < 3; i++) { // round windows, one over the other
            const float h = 9.8f - 1.75f * i, t = (h - 1.2f) / 12.8f, w = R * powf(sinf(PI * (t * .83f + .17f)), .72f);
            const vec3 c = V(0, h, -w * .985f);
            donut(m, c, EX, UP, .50f, .11f, y.n(22, 8), y.n(7, 3), [&](vec3) { return C; });
            m.glow = y.lit;
            turned(m, c, -EZ, { { .02f, .48f, y.lit ? WARM : K }, { .10f, .30f, y.lit ? WARM : V(.3f, .4f, .5f) }, { .13f, 0, WARM } }, y.n(20, 7));
            m.glow = false;
        }
    } else if (what == SC_SHUTTLE) {
        const float w = 2.6f;
        hullOf(m, { { -18.6f, 0, 0, -.7f, 1 }, { -18.2f, .7f, .55f, -.7f, .95f }, { -16.5f, 1.55f, 1.25f, -.35f, .9f }, { -13.5f, 2.3f, 2.1f, .15f, .8f }, { -10.5f, w, 2.5f, .35f, .62f }, { 11.5f, w, 2.6f, .4f, .60f }, { 15.5f, w, 2.7f, .55f, .66f }, { 16.0f, w * .9f, 2.4f, .5f, .7f }, { 16.0f, 0, 0, .5f, .7f } }, y.n(30, 12), fine ? 3 : 1,
             [&](float u, float t, vec3 p, vec3 nn) { return p.z < -17.4f || nn.y < -.35f || p.y < -1.35f ? K * 1.4f : t > .86f && t < .9f ? A * .8f : A * (.90f + .10f * spot((int)(u * 30), (int)(t * 40), 2, sd)); });
        for (int g = -1; g <= 1; g += 2) {
            foil(m, fine, V(g * w * .8f, -1.7f, -9.5f), V(g * 5.2f * W, -1.7f, 6.2f), EZ, UP, 23, 9.5f, .05f, A * .96f, K);
            foil(m, fine, V(g * 5.2f * W, -1.7f, 6.2f), V(g * 11.6f * W, -1.6f, 12.4f), EZ, UP, 9.5f, 3.4f, .07f, A * .96f, K);
            pillow(m, V(g * 1.75f, 3.0f, 13.6f), V(1.0f, 0, 0), V(0, 1.1f, 0), V(0, 0, 3.0f), .8f, y.n(14, 6), y.n(10, 4), A);
            bell(y, V(g * 1.75f, 3.0f, 16.4f), EZ, .55f, 1.0f, COLD);
        }
        foil(m, fine, V(0, 2.8f, 8.2f), V(0, 10.4f, 15.6f), EZ, EX, 7.6f, 3.4f, .09f, A * .96f, K);
        bell(y, V(0, 1.9f, 15.8f), EZ, 1.15f, 2.4f, COLD);
        for (int g = -1; g <= 1; g += 2) bell(y, V(g * 1.35f, -.55f, 15.8f), EZ, 1.15f, 2.4f, COLD);
        auto nose = [&](float a, float z) { const float t = (z + 16.5f) / 3, e = lerpf(.9f, .8f, t); return V(lerpf(1.55f, 2.3f, t) * sgnPow(cosf(a), e), lerpf(-.35f, .15f, t) + lerpf(1.25f, 2.1f, t) * sgnPow(sinf(a), e), z); };
        for (int i = 0; i < 6; i++) { // the windscreen goes round the nose
            const float a = PI / 2 + (i - 2.5f) * .36f, z = -14.35f + .16f * fabsf(i - 2.5f), b = .155f;
            const vec3 l0 = nose(a - b, z - .42f), r0 = nose(a + b, z - .42f), l1 = nose(a - b, z + .42f), r1 = nose(a + b, z + .42f), o = norm(nose(a, z) - V(0, -.4f, z + 1.5f));
            m.quad(l0 + o * .07f, r0 + o * .07f, r1 + o * .07f, l1 + o * .07f, V(.05f, .065f, .09f), o);
        }
        if (many > 3) { // both doors of its hold stand open
            m.quad(V(-w * .78f, 2.93f, -8.5f), V(w * .78f, 2.93f, -8.5f), V(w * .78f, 2.93f, 9.5f), V(-w * .78f, 2.93f, 9.5f), V(.30f, .29f, .26f), UP);
            for (int g = -1; g <= 1; g += 2)
                net(m, y.n(8, 4), y.n(6, 2), false, V((float)-g, .4f, 0), [&](float u, float t) { const float a = 1.15f * u; return V(g * (w * .86f + 1.7f * sinf(a)), 2.75f + 2.6f * (1 - cosf(a)) * .4f + 1.0f * u, lerpf(-8.5f, 9.5f, t)); }, [&](float, float, vec3, vec3) { return V(.78f, .80f, .84f); });
            can(y, V(0, 2.9f, 3.0f), V(0, 2.9f, 8.6f), 1.35f, GOLD_, 3);
        } else if (fine) for (int i = 0; i <= 6; i++) brick(m, V(0, 2.99f, -8.5f + 3 * i), V(w * .55f, 0, 0), V(0, .02f, 0), V(0, 0, .03f), A * .6f);
        clutter(y, V(0, 2.7f, 13.6f), V(.7f, 0, 0), V(0, 0, 1.4f), UP, 6, .6f);
    } else if (what == SC_CAPSULE || what == SC_CREW) {
        const float R = 2 * W;
        const int n = y.n(32, 10);
        const vec3 ax = what == SC_CAPSULE ? UP : -EZ, o = V(0, 0, 0);
        turned(m, o, ax, { { -.38f, 0, B * .45f }, { -.34f, R * .45f, B * .45f }, { -.18f, R * .82f, B * .55f }, { 0, R, C * .8f }, { .16f, R * 1.01f, A }, { .9f, R * .80f, A * .96f }, { 1.5f, R * .64f, A }, { 2.2f, R * .44f, B }, { 2.4f, R * .38f, C }, { 2.85f, R * .36f, C * .7f }, { 2.85f, R * .28f, K }, { 2.7f, 0, K } }, n);
        const Axes f = axes(ax);
        for (int i = 0; i < 4; i++) {
            const vec3 d = f.at(i * PI / 2 + .6f), s = f.at(i * PI / 2 + .6f + PI / 2), up = norm(ax + d * -.45f), c = o + ax * 1.2f + d * (R * .735f);
            brick(m, c, s * (R * .13f), up * (R * .10f), norm(cross(s, up)) * .03f, C * .8f);
            m.glow = y.lit;
            brick(m, c + d * .02f, s * (R * .10f), up * (R * .07f), norm(cross(s, up)) * .035f, y.lit ? WARM : K);
            m.glow = false;
        }
        if (fine)
            for (int i = 0; i < 12; i++) {
                const vec3 d = f.at(i * PI / 6), up = norm(ax + d * -.45f);
                brick(m, o + ax * 1.0f + d * (R * .775f), up * .85f, f.at(i * PI / 6 + PI / 2) * .015f, d * .02f, A * .7f);
            }
        if (what == SC_CREW) {
            const float L = 5.2f;
            turned(m, o, EZ, { { .18f, 0, K }, { .18f, R * .9f, K }, { .4f, R * .98f, A }, { L * .5f, R * .98f, C }, { L * .54f, R * .98f, A * .95f }, { L, R * .98f, C }, { L + .1f, R * .5f, K }, { L + .1f, 0, K } }, n);
            for (int i = 0; i < 6 && fine; i++) clutter(y, f.at(i * PI / 3) * (R * .98f) + EZ * (L * .5f), f.at(i * PI / 3 + PI / 2) * (R * .3f), EZ * (L * .36f), f.at(i * PI / 3), 5, .55f);
            bell(y, EZ * (L + .1f), EZ, R * .52f, 1.7f, COLD);
            const int wings = many < 2 ? 2 : tmin(many, 6);
            for (int i = 0; i < wings; i++) {
                const float a = i * 2 * PI / wings;
                const vec3 d = V(cosf(a), sinf(a), 0);
                solar(y, d * (R * 1.05f) + EZ * (L * .78f), d, norm(cross(d, EZ)) * .15f + EZ * .985f, 6.4f, 2.1f, 4);
            }
        }
    } else if (what == SC_LANDER) {
        const vec3 FOIL = GOLD_;
        const int sides = 8;
        for (int i = 0; i < sides; i++) { // the lower half, wrapped in foil
            const float a0 = (i - .5f) * PI / 4, a1 = (i + .5f) * PI / 4, R0 = 2.15f * W;
            const vec3 d0 = round_(a0) * R0, d1 = round_(a1) * R0, o0 = d0 + d1;
            const int k = y.n(5, 1);
            for (int j = 0; j < k; j++)
                for (int g = 0; g < k; g++) {
                    auto P = [&](int a, int b) { const vec3 e = mix(d0, d1, a / (float)k) + UP * lerpf(1.35f, 3.0f, b / (float)k); return e + norm(o0) * (a % k && b % k ? .09f * (spot(a + i * 9, b, 1, sd) - .5f) : 0); };
                    m.quad(P(g, j), P(g + 1, j), P(g + 1, j + 1), P(g, j + 1), (i % 2 ? FOIL : mix(FOIL, K, .75f)) * r(.72f, 1.12f), o0);
                }
            m.tri(UP * 3.0f, d0 + UP * 3.0f, d1 + UP * 3.0f, A * .8f, UP);
            m.tri(UP * 1.35f, d0 + UP * 1.35f, d1 + UP * 1.35f, K * 1.6f, -UP);
        }
        for (int i = 0; i < 4; i++) {
            const vec3 d = round_(i * PI / 2), s = V(-d.z, 0, d.x), foot = d * (4.3f * W);
            legTo(y, d * (2.1f * W) + UP * 2.8f, foot, .11f);
            for (int g = -1; g <= 1; g += 2) hose(m, { d * (2.0f * W) + s * (g * .8f) + UP * 1.45f, mix(d * (2.1f * W) + UP * 2.8f, foot, .62f) }, { .055f }, y.n(6, 3), FOIL * .9f);
            if (i == 3 && fine) // the way down
                for (int j = 0; j < 9; j++) {
                    const vec3 c = mix(d * (2.32f * W) + UP * 2.75f, foot + d * .15f + UP * .75f, j / 8.0f);
                    hose(m, { c - s * .22f, c + s * .22f }, { .022f }, 5, C);
                    if (j) for (int g = -1; g <= 1; g += 2) hose(m, { c + s * (g * .22f), mix(d * (2.32f * W) + UP * 2.75f, foot + d * .15f + UP * .75f, (j - 1) / 8.0f) + s * (g * .22f) }, { .02f }, 4, C, false);
                }
        }
        bell(y, UP * 1.4f, -UP, .75f, 1.0f, V(1, .72f, .36f));
        pillow(m, V(0, 4.25f, .1f), V(1.45f * W, 0, 0), V(0, 1.15f, 0), V(0, 0, 1.25f), .55f, y.n(20, 8), y.n(12, 5), A);
        for (int g = -1; g <= 1; g += 2) {
            pillow(m, V(g * 1.65f * W, 4.0f, .2f), V(.62f, 0, 0), V(0, .75f, 0), V(0, 0, .75f), .8f, y.n(14, 6), y.n(10, 4), A * .84f);
            const vec3 c = V(g * .58f * W, 4.75f, -1.20f);
            m.tri(c + V(-.32f, .28f, 0), c + V(.32f, .28f, 0), c + V(-g * .26f, -.34f, -.03f), K * .6f, -EZ);
            for (int s = -1; s <= 1; s += 2) { // small engines to turn with
                const vec3 e = V(g * 1.9f * W, 4.6f, s * 1.25f + .2f);
                brick(m, e, EX * .13f, UP * .13f, EZ * .13f, C);
                if (fine) for (int j = 0; j < 3; j++) turned(m, e, j == 0 ? UP : j == 1 ? -UP : EX * (float)g, { { .12f, .03f, K }, { .32f, .11f, K * 1.6f }, { .30f, .08f, K } }, 8);
            }
        }
        pillow(m, V(0, 4.25f, 1.45f), V(.85f * W, 0, 0), V(0, .9f, 0), V(0, 0, .42f), .35f, y.n(12, 5), y.n(8, 4), A * .72f);
        brick(m, V(0, 3.75f, -1.18f), V(.42f, 0, 0), V(0, .42f, 0), V(0, 0, .06f), C * .9f);
        dish(m, V(.95f * W, 5.7f, .2f), norm(V(.35f, .75f, -.5f)), .55f, fine, C);
        bar(m, V(.95f * W, 5.0f, .2f), V(.95f * W, 5.7f, .2f), .04f, y.n(5, 3), C);
        bar(m, V(-.7f * W, 5.2f, 0), V(-.7f * W, 6.5f, 0), .02f, 3, C);
        clutter(y, V(0, 3.02f, 0), V(1.7f * W, 0, 0), V(0, 0, 1.6f), UP, 14, .5f);
    } else if (what == SC_PROBE) {
        const Axes f = axes(UP);
        for (int i = 0; i < 10; i++) { // a ten-sided box
            const float a0 = i * PI / 5, a1 = a0 + PI / 5;
            const vec3 d0 = round_(a0) * .9f, d1 = round_(a1) * .9f;
            m.quad(d0 - UP * .25f, d1 - UP * .25f, d1 + UP * .25f, d0 + UP * .25f, (i % 3 ? K * 1.8f : GOLD_) * r(.8f, 1.1f), d0 + d1);
            m.tri(-UP * .25f, d0 - UP * .25f, d1 - UP * .25f, K, -UP);
            m.tri(UP * .25f, d0 + UP * .25f, d1 + UP * .25f, K * 1.5f, UP);
        }
        dish(m, V(0, .45f, 0), UP, 1.85f * W, fine, A);
        clutter(y, V(0, -.25f, 0), EX * .6f, EZ * .6f, -UP, 14, .35f);
        const float L = 7.5f; // a boom for what must stay away from the rest
        lattice(m, fine, 3, y.n(16, 5), .012f, [&](int l, float t) { return V(.6f + L * t, 0, 0) + (UP * sinf(l * 2.0944f) + EZ * cosf(l * 2.0944f)) * (.13f * (1 - .4f * t)); }, [&](float) { return C; });
        orb(m, V(.6f + L, 0, 0), .12f, y.n(10, 5), y.n(8, 4), [&](vec3) { return A; });
        hose(m, { V(-.7f, 0, 0), V(-2.0f, -.25f, 0) }, { .05f }, y.n(6, 4), C);
        for (int i = 0; i < 3; i++) { // what keeps it warm for fifty years
            const vec3 c = V(-2.1f - i * .62f, -.27f - i * .10f, 0), d = norm(V(-1, -.17f, 0));
            turned(m, c, d, { { 0, 0, K }, { 0, .16f, K * 1.7f }, { .55f, .16f, K * 1.7f }, { .55f, 0, K } }, y.n(12, 6));
            const Axes g = axes(d);
            if (fine) for (int j = 0; j < 6; j++) brick(m, c + d * .275f + g.at(j * PI / 3) * .2f, d * .26f, g.at(j * PI / 3) * .09f, g.at(j * PI / 3 + PI / 2) * .008f, K * 2);
        }
        hose(m, { V(0, 0, .7f), V(0, -.2f, 2.2f) }, { .045f }, y.n(6, 4), C);
        brick(m, V(0, -.3f, 2.4f), V(.28f, 0, 0), V(0, .2f, 0), V(0, 0, .22f), GOLD_);
        for (int g = -1; g <= 1; g += 2) turned(m, V(g * .13f, -.35f, 2.55f), -UP, { { 0, .09f, A }, { .42f, .09f, K }, { .40f, 0, K } }, y.n(10, 5));
        for (int g = -1; g <= 1; g += 2) bar(m, V(.2f, -.2f, -.6f), V(.2f + g * 2.2f, -1.6f, -3.6f), .012f, 3, C);
        (void)f;
    } else if (what == SC_SAT) {
        brick(m, V(0, 0, 0), V(.8f, 0, 0), V(0, 1.0f, 0), V(0, 0, .8f), GOLD_);
        if (fine)
            for (int i = 0; i < 90; i++) { // crinkled foil
                const int s = i % 4;
                const vec3 o = s == 0 ? EX : s == 1 ? -EX : s == 2 ? EZ : -EZ, t = V(-o.z, 0, o.x), c = o * .805f + t * r(-.7f, .7f) + UP * r(-.9f, .9f), a = norm(t * r(-1, 1) + UP * r(-1, 1)), b = cross(o, a);
                m.tri(c + a * r(.08f, .22f), c - a * .1f + b * r(.05f, .2f), c - b * r(.05f, .2f), GOLD_ * r(.65f, 1.25f), norm(o + r.dir() * .5f));
            }
        const int wings = tmax(1, tmin(many, 4));
        for (int g = -1; g <= 1; g += 2) solar(y, V(g * 1.5f, 0, 0), EX * (float)g, norm(UP * .8f + EZ * .6f), 1.75f * wings * W, 1.7f, wings * 2);
        for (int g = -1; g <= 1; g += 2) bar(m, V(g * .7f, 0, 0), V(g * 1.6f, 0, 0), .05f, y.n(6, 3), C);
        dish(m, V(0, 1.35f, -.2f), norm(V(0, .5f, -.85f)), .95f, fine, A);
        hose(m, { V(0, .95f, 0), V(0, 1.3f, -.1f) }, { .07f }, y.n(7, 4), C);
        dish(m, V(.55f, -.7f, -.95f), norm(V(.2f, -.5f, -.85f)), .45f, fine, A);
        clutter(y, V(0, 1.0f, .3f), V(.7f, 0, 0), V(0, 0, .4f), UP, 8, .3f);
        clutter(y, V(0, 0, .8f), V(.7f, 0, 0), V(0, .8f, 0), EZ, 12, .3f);
        bell(y, V(0, -1.0f, 0), -UP, .24f, .4f, COLD);
        for (int i = 0; i < 4; i++) bar(m, V(i & 1 ? .7f : -.7f, 1, i & 2 ? .7f : -.7f), V(i & 1 ? 1.0f : -1.0f, 2.3f, i & 2 ? 1.0f : -1.0f), .012f, 3, C);
    } else if (what == SC_SCOPE) {
        const float R = 2.1f * W;
        const int n = y.n(30, 10);
        turned(m, V(0, 0, 0), -EZ, { { -5.4f, 0, C * .7f }, { -5.4f, R * .92f, C }, { -5.1f, R * 1.02f, A * .85f }, { -1.8f, R * 1.02f, C * .9f }, { -1.6f, R * .80f, A }, { 4.4f, R * .80f, A * .9f }, { 5.6f, R * .80f, C }, { 5.6f, R * .73f, K }, { -.4f, R * .70f, K }, { -.5f, 0, V(.35f, .42f, .50f) } }, n);
        if (fine)
            for (int j = 0; j < 9; j++) donut(m, -EZ * (-1.2f + .8f * j), EX, UP, R * .803f, .035f, n, 4, [&](vec3) { return A * .7f; });
        turned(m, V(0, R * 1.52f, -5.6f), norm(V(0, .35f, 1)), { { 0, 0, A }, { -.01f, R * .78f, C }, { .10f, R * .80f, A * .8f }, { .12f, 0, A * .8f } }, n); // its lid
        for (int i = 0; i < 6 && fine; i++) clutter(y, (EX * cosf(i * 1.047f) + UP * sinf(i * 1.047f)) * (R * 1.02f) + EZ * 3.4f, (UP * cosf(i * 1.047f) - EX * sinf(i * 1.047f)) * (R * .4f), EZ * 1.4f, EX * cosf(i * 1.047f) + UP * sinf(i * 1.047f), 5, .6f);
        for (int g = -1; g <= 1; g += 2) {
            solar(y, V(g * (R + .6f), 0, .9f), EX * (float)g, EZ, 5.4f, 3.0f, 5);
            bar(m, V(g * R * .7f, 0, .9f), V(g * (R + .6f), 0, .9f), .09f, y.n(6, 3), C);
            bar(m, V(0, g * R * .8f, 1.4f), V(0, g * (R + 2.2f), 1.4f), .06f, y.n(5, 3), C);
            dish(m, V(0, g * (R + 2.3f), 1.4f), norm(V(0, (float)g, -.4f)), .65f, fine, A);
        }
    } else if (what == SC_STATION) {
        const float T = 44 * W * .5f; // half its truss
        lattice(m, fine, 4, y.n(26, 9), .10f, [&](int l, float t) { return V(lerpf(-T, T, t), ((l + 1) / 2 % 2 ? 1.1f : -1.1f), (l / 2 ? 1.1f : -1.1f)); }, [&](float) { return C; });
        const int rows = tmax(1, tmin(many, 5));
        for (int g = -1; g <= 1; g += 2)
            for (int i = 0; i < rows; i++)
                for (int s = -1; s <= 1; s += 2) {
                    const float x = g * (T - 2.4f - i * 5.4f);
                    solar(y, V(x, 0, s * 2.0f), EZ * (float)s, norm(EX + UP * .35f), 15, 4.4f, y.n(9, 3));
                }
        for (int g = -1; g <= 1; g += 2) // what gets rid of the heat
            for (int i = 0; i < 3; i++) brick(m, V(g * 4.6f, -1.8f - 1.9f * i, 1.4f), EX * 1.4f, UP * .85f, EZ * .05f, V(.92f, .92f, .90f));
        can(y, V(0, -3.2f, -11), V(0, -3.2f, -3.4f), 2.1f, A, 4);
        can(y, V(0, -3.2f, -3.2f), V(0, -3.2f, 4.6f), 2.1f, A * .95f, 4);
        can(y, V(0, -3.2f, 4.8f), V(0, -3.2f, 14), 1.7f, mix(A, B, .35f), 4);
        can(y, V(2.0f, -3.2f, -7.4f), V(9.2f, -3.2f, -7.4f), 2.0f, A, 3);
        can(y, V(-2.0f, -3.2f, -7.4f), V(-10.6f, -3.2f, -7.4f), 2.0f, mix(A, GOLD_, .3f), 3);
        can(y, V(0, -5.2f, -1), V(0, -9.6f, -1), 1.7f, A * .92f, 2);
        for (int i = 0; i < 6; i++) { // the window one looks down from
            const float a = i * PI / 3;
            m.glow = y.lit;
            m.quad(V(cosf(a) * 1.3f, -9.7f, -1 + sinf(a) * 1.3f), V(cosf(a + 1.0f) * 1.3f, -9.7f, -1 + sinf(a + 1.0f) * 1.3f), V(cosf(a + 1.0f) * .7f, -10.4f, -1 + sinf(a + 1.0f) * .7f), V(cosf(a) * .7f, -10.4f, -1 + sinf(a) * .7f), y.lit ? WARM : K, V(cosf(a + .5f), -1, sinf(a + .5f)));
            m.glow = false;
        }
        turned(m, V(0, -10.4f, -1), -UP, { { 0, .8f, C }, { .1f, 0, C } }, 6);
        glowRow(y, V(2.12f, -2.8f, -10), V(2.12f, -2.8f, -4.4f), EX, 5, .18f, .18f, WARM);
        hose(m, { V(-3, 1.2f, 0), V(-4.5f, 5, -1), V(-8.5f, 5.5f, -4), V(-9.5f, 2.6f, -5.5f) }, { .20f }, y.n(8, 4), A); // the long arm
        orb(m, V(-4.5f, 5, -1), .32f, y.n(8, 5), y.n(6, 3), [&](vec3) { return C; });
        orb(m, V(-8.5f, 5.5f, -4), .32f, y.n(8, 5), y.n(6, 3), [&](vec3) { return C; });
        clutter(y, V(0, 1.1f, 0), EX * (T * .8f), EZ * 1.0f, UP, 40, 1.3f);
    } else if (what == SC_RING) {
        const float R = 20, tube_ = 2.3f * W;
        const int n = y.n(72, 20), spokes = tmax(2, tmin(many, 8)), rings = 1;
        for (int k = 0; k < rings; k++) {
            net(
                m, n, y.n(12, 6), true, UP, [&](float u, float t) { const float a = 2 * PI * u, b = 2 * PI * t; return round_(a) * (R + tube_ * sgnPow(cosf(b), .7f)) + UP * (tube_ * .8f * sgnPow(sinf(b), .7f)); },
                [&](float u, float, vec3, vec3) { return A * ((int)(u * 72 + .5f) % 6 == 0 ? .62f : .96f - .10f * spot((int)(u * 72 + .5f), 4, 1, sd)); });
        }
        for (int i = 0; i < y.n(96, 24); i++) { // windows all the way round, inside and out
            const float a = (i + .5f) * 2 * PI / y.n(96, 24);
            const vec3 d = round_(a), t = V(-d.z, 0, d.x);
            for (int g = 0; g < 2; g++) {
                const bool on = y.lit && r() < .8f;
                const vec3 c = d * (g ? R - tube_ * 1.012f : R + tube_ * 1.012f), o = g ? -d : d;
                m.glow = on;
                m.quad(c - t * .42f - UP * .38f, c + t * .42f - UP * .38f, c + t * .42f + UP * .38f, c - t * .42f + UP * .38f, on ? WARM * r(.8f, 1) : K, o);
                m.glow = false;
            }
        }
        for (int i = 0; i < spokes; i++) {
            const vec3 d = round_(i * 2 * PI / spokes);
            hose(m, { d * 3, d * (R - tube_ * .8f) }, { .85f }, y.n(12, 5), A * .86f, false);
            if (fine) for (int j = 1; j < 6; j++) donut(m, d * (3 + j * 2.4f), UP, V(-d.z, 0, d.x), .9f, .12f, 12, 4, [&](vec3) { return C; });
            clutter(y, d * R + UP * (tube_ * .8f), V(-d.z, 0, d.x) * 4, d * (tube_ * .6f), UP, 10, 1.1f);
        }
        turned(m, V(0, 0, 0), UP, { { -6.5f, 0, K }, { -6.5f, 1.6f, C }, { -5.5f, 2.0f, A }, { -3.0f, 2.0f, B }, { -2.4f, 3.6f, A }, { 2.4f, 3.6f, C }, { 3.0f, 2.2f, A }, { 7.5f, 2.2f, B }, { 8.0f, 1.6f, C }, { 9.2f, 1.6f, K }, { 9.2f, 1.2f, K }, { 8.8f, 0, K } }, y.n(28, 10));
        for (int g = -1; g <= 1; g += 2) solar(y, V(g * 1.8f, -5.0f, 0), EX * (float)g, EZ, 13, 5, 7);
        rod(m, V(0, -6.5f, 0), V(0, -13, 0), .18f, .05f, y.n(6, 3), C);
    } else if (what == SC_HAULER) {
        const int rows = tmax(2, tmin(many, 10));
        const float cl = 6.2f, L = rows * cl;
        lattice(m, fine, 4, rows * y.n(3, 1), .13f, [&](int l, float t) { return V((l + 1) / 2 % 2 ? 1 : -1, l / 2 ? 1 : -1, lerpf(-L * .5f, L * .5f, t)) * 1.0f; }, [&](float) { return C; });
        const vec3 paint[4] = { B, A * .82f, mix(B, V(.25f, .35f, .45f), .7f), C };
        for (int i = 0; i < rows; i++)
            for (int s = 0; s < 4; s++) { // a hold on each side of the spine
                if (r() < .10f) continue;
                const vec3 o = s == 0 ? EX : s == 1 ? -EX : s == 2 ? UP : -UP, t = s < 2 ? UP : EX, c = o * (1.3f + 1.45f * W) + EZ * (-L * .5f + (i + .5f) * cl);
                const vec3 col = paint[(int)(r() * 3.99f)] * r(.8f, 1.05f);
                brick(m, c, t * (1.45f * W), o * (1.4f * W), EZ * (cl * .46f), col);
                if (fine)
                    for (int j = 0; j < 7; j++)
                        for (int g = -1; g <= 1; g += 2) {
                            brick(m, c + EZ * (cl * (-.4f + .133f * j)) + t * (g * 1.47f * W), t * .05f, o * (1.25f * W), EZ * .14f, col * .82f);
                            if (g > 0) brick(m, c + EZ * (cl * (-.4f + .133f * j)) + o * (1.42f * W), t * (1.3f * W), o * .05f, EZ * .14f, col * .86f);
                        }
            }
        const float f0 = -L * .5f;
        hullOf(m, { { f0 - 9.5f, 0, 0, .4f, .6f }, { f0 - 9.3f, 1.5f * W, .8f, .4f, .6f }, { f0 - 7.4f, 2.6f * W, 1.9f, .7f, .5f }, { f0 - 4, 3.1f * W, 2.6f, .8f, .4f }, { f0 - .6f, 3.0f * W, 2.6f, .6f, .4f }, { f0, 2.0f * W, 1.8f, .3f, .5f }, { f0, 0, 0, .3f, .5f } }, y.n(24, 10), fine ? 3 : 1, plated(A, 18));
        for (int i = -2; i <= 2; i++) {
            m.glow = y.lit;
            const vec3 c = V(i * .72f * W, 1.95f - .08f * fabsf((float)i), f0 - 8.05f + .22f * i * i);
            brick(m, c, norm(V(1, 0, i * .22f)) * (.30f * W), norm(V(0, .75f, .66f)) * .42f, norm(V(0, .66f, -.75f)) * .20f, y.lit ? COLD : K);
            m.glow = false;
        }
        clutter(y, V(0, 3.38f, f0 - 2.8f), EX * (2.0f * W), EZ * 1.9f, UP, 22, 1.0f);
        dish(m, V(1.2f, 4.6f, f0 - 2.2f), norm(V(.3f, .7f, -.6f)), 1.2f, fine, A);
        bar(m, V(1.2f, 3.2f, f0 - 2.2f), V(1.2f, 4.6f, f0 - 2.2f), .10f, y.n(5, 3), C);
        const float b0 = L * .5f;
        hullOf(m, { { b0, 0, 0, 0, .5f }, { b0, 2.4f * W, 2.2f, 0, .4f }, { b0 + 1.4f, 3.7f * W, 3.2f, 0, .35f }, { b0 + 6.5f, 3.7f * W, 3.2f, 0, .35f }, { b0 + 8, 2.9f * W, 2.6f, 0, .4f }, { b0 + 8, 0, 0, 0, .4f } }, y.n(24, 10), fine ? 3 : 1, plated(A * .85f, 15));
        for (int s = 0; s < 4; s++) {
            const vec3 o = s == 0 ? EX * W : s == 1 ? -EX * W : s == 2 ? UP : -UP, t = s < 2 ? UP : EX * W;
            clutter(y, o * (s < 2 ? 3.7f : 3.2f) + EZ * (b0 + 4), t * 2.4f, EZ * 2.4f, norm(o), 20, 1.1f);
            bell(y, V((s & 1 ? 1.5f : -1.5f) * W, s & 2 ? 1.35f : -1.35f, b0 + 8), EZ, 1.3f, 2.6f, COLD);
        }
    } else if (what == SC_FIGHTER) {
        hullOf(m, { { -8.2f, 0, 0, 0, .9f }, { -8.0f, .16f, .12f, 0, .9f }, { -5.5f, .55f, .42f, .02f, .8f }, { -2.5f, .95f, .75f, .10f, .7f }, { 1.0f, 1.25f, .95f, .12f, .55f }, { 4.0f, 1.2f, .85f, .10f, .5f }, { 4.6f, .9f, .65f, .10f, .5f }, { 4.6f, 0, 0, .10f, .5f } }, y.n(26, 10), fine ? 4 : 1, [&](float u, float t, vec3 p, vec3 nn) { return p.z < -6.0f || (fabsf(p.x) < .22f && nn.y > .5f && p.z < -3) ? B : A * (.86f + .16f * spot((int)(u * 12 + .5f), (int)(t * 20 + .5f), 3, sd)); });
        glass(V(0, .88f, -1.1f), V(.50f, 0, 0), V(0, .52f, 0), V(0, 0, 1.55f));
        if (fine) for (int i = 0; i < 3; i++) donut(m, V(0, .86f, -1.9f + .8f * i), EX, UP, .52f, .03f, 20, 4, [&](vec3) { return C * .7f; });
        const int pairs = many >= 4 ? 2 : 1;
        for (int g = -1; g <= 1; g += 2)
            for (int k = 0; k < pairs; k++) {
                const float up = pairs > 1 ? (k ? -.26f : .26f) : .04f, span = 6.0f * W;
                const vec3 a = V(g * 1.0f, .1f + up * .6f, -.6f), b = V(g * (1.0f + span), .1f + up * span, 2.4f);
                foil(m, fine, a, b, EZ, UP, 4.4f, 1.8f, .06f, A, C * .8f);
                foil(m, fine, mix(a, b, .52f) - EZ * .02f + UP * .02f, mix(a, b, .66f) - EZ * .02f + UP * .02f, EZ, UP, 3.1f, 2.75f, .085f, B, B * .8f);
                turned(m, b - EZ * 3.4f, EZ, { { 0, 0, K }, { 0, .05f, K }, { 1.8f, .06f, C }, { 1.9f, .15f, C }, { 4.6f, .17f, C * .8f }, { 5.4f, .08f, K }, { 5.4f, 0, K } }, y.n(12, 5)); // guns out at the ends
                if (y.lit) {
                    m.glow = true;
                    orb(m, b - EZ * 3.42f, .07f, 6, 4, [&](vec3) { return V(1, .35f, .25f); });
                    m.glow = false;
                }
                const vec3 e = V(g * 1.55f, .1f + up * 1.5f + (pairs > 1 ? up * 1.6f : .1f), 1.2f);
                turned(m, e, EZ, { { -.6f, 0, K }, { -.55f, .42f, K }, { -.75f, .60f, C }, { -.5f, .66f, A }, { 1.6f, .66f, B }, { 1.9f, .66f, A * .9f }, { 3.0f, .52f, C }, { 3.0f, 0, K } }, y.n(20, 8));
                bell(y, e + EZ * 3.0f, EZ, .48f, .8f, COLD);
            }
        clutter(y, V(0, 1.02f, 2.6f), V(.55f, 0, 0), V(0, 0, 1.5f), UP, 16, .42f);
        for (int g = -1; g <= 1; g += 2) foil(m, fine, V(g * .7f, .8f, 2.6f), V(g * 1.5f, 2.5f, 4.0f), EZ, EX, 1.9f, .9f, .08f, B, A);
        clutter(y, V(0, -.80f, 1.4f), V(.6f, 0, 0), V(0, 0, 2), -UP, 12, .4f);
    } else if (what == SC_MINER) {
        hullOf(m, { { -5.6f, 0, 0, 1.1f, .5f }, { -5.6f, 1.9f * W, 1.2f, 1.1f, .4f }, { -3.6f, 2.9f * W, 2.0f, .8f, .35f }, { 3.6f, 3.1f * W, 2.2f, .6f, .3f }, { 6.4f, 2.7f * W, 1.9f, .6f, .35f }, { 6.4f, 0, 0, .6f, .35f } }, y.n(24, 10), fine ? 4 : 1, [&](float u, float t, vec3 p, vec3) { return p.z > 1.0f && p.z < 2.2f ? B * .55f : B * (.80f + .24f * spot((int)(u * 12 + .5f), (int)(t * 16 + .5f), 3, sd)); });
        for (int i = -1; i <= 1; i++) {
            m.glow = y.lit;
            brick(m, V(i * 1.12f * W, 1.65f, -5.58f), EX * (.48f * W), UP * .42f, EZ * .08f, y.lit ? WARM : K);
            m.glow = false;
        }
        for (int g = -1; g <= 1; g += 2) { // bins of ore on both sides
            const vec3 c = V(g * 4.5f * W, .3f, 1.2f);
            for (int s = -1; s <= 1; s += 2) brick(m, c + EX * (s * 1.3f * W), EX * .12f, UP * 1.5f, EZ * 3.4f, C * .9f), brick(m, c + EZ * (s * 3.4f), EX * (1.3f * W), UP * 1.5f, EZ * .12f, C * .85f);
            brick(m, c - UP * 1.4f, EX * (1.3f * W), UP * .1f, EZ * 3.4f, C * .7f);
            for (int i = 0; i < y.n(26, 7); i++) {
                const float s = y.n(1, 0) ? r(.35f, .75f) : 1.0f;
                orb(m, c + V(r(-.8f, .8f) * W, r(.7f, 1.4f), r(-2.8f, 2.8f)), s, y.n(6, 4), y.n(4, 3), [&](vec3 d) { return mix(V(.36f, .32f, .30f), V(.60f, .44f, .30f), spot((int)(d.x * 3), (int)(d.y * 3), i, sd)); });
            }
            // an arm that reaches forward, with a drill
            const vec3 sh = V(g * 2.4f * W, -.6f, -4.2f), el = V(g * 4.4f * W, 1.2f, -8.0f), ha = V(g * 2.6f * W, -.8f, -11.5f), d = norm(V(-g * .25f, -.25f, -1));
            hose(m, { sh, el }, { .48f, .40f }, y.n(10, 5), A);
            hose(m, { el, ha }, { .38f, .30f }, y.n(10, 5), A);
            orb(m, el, .62f, y.n(12, 6), y.n(8, 4), [&](vec3) { return C; });
            hose(m, { mix(sh, el, .3f) + UP * .6f, mix(el, ha, .35f) + UP * .55f }, { .13f }, y.n(6, 3), V(.8f, .8f, .82f));
            turned(m, ha, d, { { -.7f, 0, C }, { -.7f, .72f, C }, { .4f, .72f, C * .6f }, { .5f, .95f, K * 2 }, { 1.2f, .80f, C }, { 1.3f, .72f, K * 2 }, { 2.0f, .55f, C }, { 2.1f, .48f, K * 2 }, { 2.8f, .28f, C }, { 3.6f, 0, C } }, y.n(12, 6));
        }
        clutter(y, V(0, 2.8f, 0), EX * (2.2f * W), EZ * 3.4f, UP, 44, 1.2f);
        for (int g = -1; g <= 1; g += 2) bell(y, V(g * 1.4f * W, .7f, 6.4f), EZ, 1.15f, 2.0f, V(1, .72f, .36f));
        for (int i = 0; i < 4; i++) legTo(y, V((i & 1 ? 2.2f : -2.2f) * W, -1.2f, i & 2 ? 4.0f : -3.0f), V((i & 1 ? 3.0f : -3.0f) * W, -4.2f, i & 2 ? 4.6f : -3.6f), .22f);
        bar(m, V(1.2f, 2.8f, 3), V(1.2f, 6.6f, 3), .08f, y.n(5, 3), C);
        if (y.lit) {
            m.glow = true;
            for (int g = -1; g <= 1; g += 2) brick(m, V(g * 1.9f * W, 2.7f, -4.6f), EX * .35f, UP * .22f, EZ * .15f, V(1, .97f, .86f));
            orb(m, V(1.2f, 6.7f, 3), .16f, 8, 5, [&](vec3) { return V(1, .3f, .2f); });
            m.glow = false;
        }
    } else if (what == SC_COLONY) {
        const float L = 60;
        lattice(m, fine, 6, y.n(17, 4), .22f, [&](int l, float t) { return V(cosf(l * PI / 3), sinf(l * PI / 3), 0) * 2.2f + EZ * lerpf(-L * .42f, L * .40f, t); }, [&](float) { return C; });
        const int rings = tmax(1, tmin(many, 4));
        for (int k = 0; k < rings; k++) { // people live in the rings, because they turn
            const float z = lerpf(-L * .24f, L * .16f, rings > 1 ? k / (rings - 1.0f) : .4f), R = 14 * W;
            const int n = y.n(48, 14);
            net(
                m, n, y.n(8, 4), true, EZ, [&](float u, float t) { const float a = 2 * PI * u, b = 2 * PI * t; return V(cosf(a), sinf(a), 0) * (R + 1.6f * sgnPow(cosf(b), .5f)) + EZ * (z + 2.6f * sgnPow(sinf(b), .5f)); },
                [&](float u, float, vec3, vec3) { return (int)(u * 48 + .5f) % 8 == 0 ? B : A * (.84f + .14f * spot((int)(u * 48 + .5f), k, 1, sd)); });
            for (int i = 0; i < y.n(64, 16); i++) {
                const float a = (i + .5f) * 2 * PI / y.n(64, 16);
                const vec3 d = V(cosf(a), sinf(a), 0), t = V(-sinf(a), cosf(a), 0);
                for (int g = -1; g <= 1; g += 2) {
                    const bool on = y.lit && r() < .8f;
                    const vec3 c = d * R + EZ * (z + g * 2.64f);
                    m.glow = on;
                    m.quad(c - t * .35f - d * .55f, c + t * .35f - d * .55f, c + t * .35f + d * .55f, c - t * .35f + d * .55f, on ? WARM * r(.8f, 1) : K, EZ * (float)g);
                    m.glow = false;
                }
            }
            for (int i = 0; i < 4; i++) {
                const vec3 d = V(cosf(i * PI / 2 + k * .4f), sinf(i * PI / 2 + k * .4f), 0);
                hose(m, { d * 2 + EZ * z, d * (R - 1) + EZ * z }, { .62f }, y.n(8, 4), A * .8f, false);
            }
        }
        turned(m, V(0, 0, -L * .42f), -EZ, { { -1, 0, C }, { -1, 4.5f, C }, { 0, 6.4f, A }, { 3, 7.4f, B }, { 3.6f, 7.4f, A * .9f }, { 5, 7.0f, C } }, y.n(36, 12));
        // a park under glass, right in front
        net(m, y.n(36, 12), y.n(8, 3), true, -EZ, [&](float u, float t) { const float a = 2 * PI * u, w = PI * .5f * t; return V(cosf(a), sinf(a), 0) * (7.0f * cosf(w)) - EZ * (L * .42f + 5 + 4.6f * sinf(w)); }, [&](float u, float t, vec3 p, vec3) { return (int)(u * 36 + .5f) % 3 == 0 || t < .06f ? C : mix(V(.22f, .42f, .24f), V(.34f, .60f, .70f), patch(p, .25f, sd)); });
        for (int i = 0; i < 6; i++) { // tanks behind it
            const vec3 d = V(cosf(i * PI / 3), sinf(i * PI / 3), 0);
            pillow(m, d * 5.4f + EZ * (L * .28f), V(-d.y, d.x, 0) * 2.5f, d * 2.5f, EZ * 6.2f, .9f, y.n(16, 6), y.n(12, 4), i % 2 ? A : mix(A, B, .4f));
        }
        turned(m, V(0, 0, L * .40f), EZ, { { 0, 0, C }, { 0, 6.5f, C }, { 1.5f, 8.0f, A * .8f }, { 6, 8.0f, B * .8f }, { 7, 8.0f, C }, { 9, 6.0f, K }, { 9, 0, K } }, y.n(30, 10));
        for (int i = 0; i < 7; i++) bell(y, (i ? V(cosf(i * PI / 3), sinf(i * PI / 3), 0) * 4.6f : V(0, 0, 0)) + EZ * (L * .40f + 9), EZ, 2.1f, 5, COLD);
        for (int i = 0; i < 6; i++) {
            const vec3 d = V(cosf(i * PI / 3 + .5f), sinf(i * PI / 3 + .5f), 0);
            clutter(y, d * 8.0f + EZ * (L * .40f + 4), V(-d.y, d.x, 0) * 3, EZ * 2.2f, d, 14, 1.5f);
        }
    } else if (what == SC_CRUISER) {
        const float w = 13 * W;
        wedge(m, -30, 24, .5f, w, -1.4f, 1.0f, A);
        wedge(m, -28, 24, .4f, w * .93f, -3.2f, -1.4f, A * .74f);
        wedge(m, -20, 23, .5f, w * .72f, 1.0f, 2.6f, A * .97f);
        wedge(m, -9, 22, 1.2f, w * .50f, 2.6f, 4.4f, A);
        wedge(m, 2, 21, 1.6f, w * .34f, 4.4f, 6.4f, A * .96f);
        for (int g = -1; g <= 1; g += 2) { // the trench along its edge
            const vec3 a = V(g * .6f, -.2f, -29), b = V(g * w, -.2f, 24), d = norm(b - a), o = V(d.z, 0, -d.x) * (float)(g > 0 ? 1 : -1);
            clutter(y, mix(a, b, .5f) + o * .02f, (b - a) * .5f, UP * .75f, norm(V(g * 1.0f, 0, -.25f)), 120, 1.0f);
            glowRow(y, a + V(g * .16f, .55f, 0), b + V(g * .16f, .55f, 0), norm(V(g * 1.0f, 0, -.25f)), 90, .13f, .10f, WARM);
            clutter(y, V(g * w * .40f, 1.05f, 13), EX * (w * .20f), EZ * 8, UP, 60, 1.5f);
            clutter(y, V(g * w * .24f, 2.65f, 15), EX * (w * .14f), EZ * 6, UP, 40, 1.3f);
        }
        clutter(y, V(0, 1.02f, -14), EX * 1.4f, EZ * 7, UP, 30, 1.2f);
        clutter(y, V(0, -3.25f, 10), EX * (w * .5f), EZ * 11, -UP, 60, 2);
        // the bridge
        brick(m, V(0, 8.0f, 16), EX * 2.2f, UP * 1.8f, EZ * 2.4f, A * .92f);
        brick(m, V(0, 10.4f, 15.4f), EX * (5.6f * W), UP * .85f, EZ * 1.7f, A);
        brick(m, V(0, 11.6f, 15.6f), EX * (3.2f * W), UP * .4f, EZ * 1.2f, A * .9f);
        glowRow(y, V(-5.0f * W, 10.6f, 13.66f), V(5.0f * W, 10.6f, 13.66f), -EZ, 22, .16f, .16f, WARM);
        for (int g = -1; g <= 1; g += 2) orb(m, V(g * 3.6f * W, 12.6f, 15.6f), 1.25f, y.n(14, 7), y.n(10, 5), [&](vec3 d) { return A * (.8f + .2f * d.y); });
        for (int g = -1; g <= 1; g += 2)
            for (int i = 0; i < tmin(4, 1 + many / 2); i++) { // guns in a row on both sides
                const vec3 c = V(g * (w * .34f + 1.2f + i * .8f), 1.0f, 4 + i * 4.2f);
                turned(m, c, UP, { { 0, 1.1f, C }, { .5f, 1.0f, C * .8f }, { 1.2f, .7f, C }, { 1.3f, 0, C } }, y.n(12, 6));
                for (int s = -1; s <= 1; s += 2) hose(m, { c + V(s * .3f, .85f, 0), c + V(s * .3f + g * .9f, 1.5f, -2.8f) }, { .13f }, y.n(6, 3), K * 2);
            }
        const int e = tmax(3, tmin(many, 7));
        for (int i = 0; i < e; i++) bell(y, V(lerpf(-w * .66f, w * .66f, i / (e - 1.0f)), i % 2 ? .7f : -.6f, 24), EZ, 1.8f, 3.2f, COLD);
    } else if (what == SC_POD) {
        const int n = y.n(28, 10);
        turned(m, V(0, 0, 0), -EZ, { { -1.7f, 0, K }, { -1.7f, .75f, C }, { -1.4f, 1.0f, A }, { -.6f, 1.16f, B }, { -.35f, 1.18f, A }, { .5f, 1.14f, A * .96f }, { 1.1f, .94f, C }, { 1.2f, .84f, A }, { 1.5f, .55f, A * .95f }, { 1.62f, 0, A } }, n);
        for (int i = 0; i < 4; i++) {
            const float a = i * PI / 2 + PI / 4;
            const vec3 d = V(cosf(a), sinf(a), 0);
            foil(m, fine, d * 1.05f + EZ * .2f, d * (1.9f * W) + EZ * 1.2f, EZ, V(-d.y, d.x, 0), 1.4f, .7f, .10f, B, C);
            bell(y, d * .48f + EZ * 1.7f, EZ, .26f, .45f, V(1, .72f, .36f));
        }
        donut(m, V(0, .84f, -.72f), EX, norm(V(0, .45f, .9f)), .46f, .08f, y.n(24, 8), y.n(6, 3), [&](vec3) { return C; });
        m.glow = y.lit;
        turned(m, V(0, .84f, -.72f), norm(V(0, .9f, -.45f)), { { 0, .45f, y.lit ? WARM * .8f : K }, { .14f, .28f, y.lit ? WARM : V(.25f, .38f, .5f) }, { .18f, 0, WARM } }, y.n(22, 8));
        m.glow = false;
        clutter(y, V(0, 1.12f, .4f), EX * .4f, EZ * .5f, UP, 6, .3f);
        if (fine) for (int i = 0; i < 10; i++) brick(m, V(cosf(i * .628f), sinf(i * .628f), 0) * 1.17f + EZ * .47f, V(-sinf(i * .628f), cosf(i * .628f), 0) * .16f, V(cosf(i * .628f), sinf(i * .628f), 0) * .015f, EZ * .06f, i % 2 ? K : V(.95f, .75f, .15f));
    } else { // what is left of one: half of its hull, ribs, and everything that fell out
        const float R = 5 * W, L = 26;
        auto torn = [&](float u, float t) { return .62f + .30f * bumpy(round_(2 * PI * u), 1.6f, sd) * 2 + .10f * sinf(u * 40); };
        for (int side = 0; side < 2; side++)
            net(
                m, y.n(30, 12), y.n(24, 8), false, side ? -UP : UP,
                [&](float u, float t) {
                    const float a = lerpf(-.35f, PI + .35f, u), end = torn(u * .5f, t), z = -L * .5f + L * t * end, k = 1 - .55f * powf(1 - t, 3), in = side ? .96f : 1;
                    return V(cosf(a) * R * k * in, sinf(a) * R * k * in * .9f, z);
                },
                [&](float u, float t, vec3 p, vec3) { return side ? K * 2.2f : mix(A * (.7f + .3f * spot((int)(u * 14), (int)(t * 12), 2, sd)), V(.10f, .08f, .07f), smooth(.70f, 1, t) * .8f + .3f * patch(p, .3f, sd)); });
        for (int i = 0; i < 8; i++) { // ribs that go on where the skin ends
            const float z = -L * .32f + i * 3.0f, a1 = lerpf(PI + .3f, r(1.2f, 2.6f), smooth(3, 7, (float)i));
            std::vector<vec3> l;
            for (int j = 0; j <= y.n(12, 5); j++) {
                const float a = lerpf(-.3f, a1, j / (float)y.n(12, 5));
                l.push_back(V(cosf(a) * R * .95f, sinf(a) * R * .86f, z));
            }
            hose(m, l, { .22f }, y.n(6, 3), C * .7f);
        }
        for (int i = 0; i < 4; i++) hose(m, { V(cosf(.4f + i * .75f) * R * .93f, sinf(.4f + i * .75f) * R * .83f, -L * .4f), V(cosf(.4f + i * .75f) * R * .93f, sinf(.4f + i * .75f) * R * .83f, -L * .4f + r(18, 25)) }, { .16f }, y.n(5, 3), C * .6f);
        brick(m, V(0, .1f, -3), EX * (R * .85f), UP * .12f, EZ * 7, K * 2.5f); // a deck
        for (int i = 0; i < 3; i++) bell(y, V((i - 1) * 2.6f, 1.4f + (i == 1 ? 1.6f : 0), -L * .5f + .5f), -EZ, 1.2f, 2.2f, V(1, .5f, .2f));
        for (int i = 0; i < y.n(26, 9); i++) { // plates in the sand
            const float s = r(.5f, 2.0f);
            const vec3 c = V(r(-1, 1) * R * 1.8f, r(-.3f, .1f), r(-.2f, 1) * L * .72f), x = norm(V(r(-1, 1), r(-.4f, .4f), r(-1, 1))), z = norm(cross(x, UP + r.dir() * .4f));
            brick(m, c, x * s, norm(cross(z, x)) * .06f, z * (s * r(.3f, .8f)), (r() < .3f ? B : A) * r(.4f, .85f));
        }
        clutter(y, V(0, .25f, -3), EX * (R * .7f), EZ * 6, UP, 34, 1.4f);
        for (int i = 0; i < (fine ? 9 : 0); i++) hose(m, { V(r(-3, 3), 3.8f, r(-2, 6)), V(r(-3, 3), 2.0f, r(0, 7)), V(r(-4, 4), r(.3f, 1.2f), r(2, 9)) }, { .05f }, 4, i % 3 ? K : B, false);
    }
    wear(m, v[SF_WORN], sd, V(.44f, .37f, .31f));
    landed(m, out, v[SF_SIZE], sd);
}

// ---- what people build where nobody lived before
static const char* const BASES[] = { "dome", "habitat", "greenhouse", "solar field", "rover", "crew rover", "launch pad", "tunnel", "fuel tanks", "crates", "flag", "astronaut", "robot", "gun turret", "hull plates", "hull tower", "beacon", "reactor", "radio telescope" };
enum { SB_DOME, SB_HAB, SB_GREEN, SB_SOLAR, SB_ROVER, SB_CREW, SB_PAD, SB_TUNNEL, SB_TANKS, SB_CRATES, SB_FLAG, SB_ASTRO, SB_ROBOT, SB_TURRET, SB_PLATES, SB_TOWER, SB_BEACON, SB_REACTOR, SB_SCOPE };
static const Knob MOONBASE[] = {
    { "what", 0, 18, 1, 0, BASES },
    { "size, m", .3f, 160, .1f, 0, 0 },
    { "how many", 1, 20, 1, 0, 0 },
    { "width", .5f, 2, .01f, 0, 0 },
    { "bolted on", 0, 2, .01f, "looks", 0 },
    { "dusty", 0, 1, .01f, 0, 0 },
    { "lights", 0, 1, 1, 0, NOYES },
};
static void shrub(Yard& y, vec3 p, float h, vec3 g) { // something green behind the glass
    hose(y.m, { p, p + UP * (h * .5f) }, { h * .05f, h * .03f }, y.n(5, 3), V(.36f, .27f, .18f), false);
    for (int i = 0; i < y.n(3, 1); i++) orb(y.m, p + UP * (h * (.62f + .10f * i)) + round_(i * 2.1f) * (h * .13f * (y.fine ? 1 : 0)), h * (y.fine ? .24f : .34f), y.n(7, 5), y.n(4, 3), [&](vec3 d) { return g * (.62f + .40f * clampf(d.y + .4f, 0, 1)) * (.8f + .4f * spot((int)(d.x * 5), (int)(d.z * 5), i, 7)); });
}
static void moonbase(const Made& q, Mold& out, bool fine) {
    const float* v = q.v;
    const int what = (int)v[SF_WHAT], many = (int)v[SF_MANY];
    const float W = v[SF_WIDE];
    const u32 sd = q.seed;
    Mold m;
    m.keep = out.keep;
    Rng r(sd, 111);
    Yard y = { m, r, fine, v[SF_LIT] > .5f, v[SF_BUSY], q.c[0], q.c[1], q.c[2] };
    const vec3 A = y.A, B = y.B, C = y.C, K = V(.08f, .085f, .095f), WARM = V(1, .90f, .66f), COLD = V(.60f, .85f, 1), LEAF = V(.30f, .52f, .20f);
    auto lamp = [&](vec3 p, float s, vec3 col) {
        m.glow = y.lit;
        orb(m, p, s, y.n(8, 5), y.n(6, 3), [&](vec3) { return y.lit ? col : col * .4f; });
        m.glow = false;
    };
    auto door = [&](vec3 c, vec3 o, float h) { // an airlock that looks along o
        const vec3 s = norm(cross(UP, o));
        brick(m, c + UP * (h * .5f), s * (h * .48f), UP * (h * .5f), o * (h * .35f), A * .92f);
        brick(m, c + UP * (h * .46f) + o * (h * .36f), s * (h * .27f), UP * (h * .40f), o * (h * .02f), B);
        if (fine) {
            brick(m, c + UP * (h * .04f) + o * (h * .55f), s * (h * .42f), UP * (h * .04f), o * (h * .25f), C * .7f);
            for (int i = 0; i < 6; i++) brick(m, c + UP * (h * .92f) + o * (h * .36f) + s * (h * (-.36f + .144f * i)), s * (h * .06f), UP * (h * .035f), o * (h * .015f), i % 2 ? K : V(.92f, .72f, .12f));
        }
        m.glow = y.lit;
        m.quad(c + UP * (h * .60f) + o * (h * .385f) - s * (h * .09f), c + UP * (h * .60f) + o * (h * .385f) + s * (h * .09f), c + UP * (h * .74f) + o * (h * .385f) + s * (h * .09f), c + UP * (h * .74f) + o * (h * .385f) - s * (h * .09f), y.lit ? WARM : K, o);
        m.glow = false;
    };
    if (what == SB_DOME) {
        const float R = 10;
        const int n = y.n(20, 10), rows = y.n(5, 3);
        auto P = [&](int i, int j) { const float a = 2 * PI * (i + (j & 1) * .5f) / n, t = PI * .5f * j / rows; return round_(a) * (R * cosf(t)) + UP * (1.6f + R * .82f * sinf(t)); };
        turned(m, V(0, 0, 0), UP, { { -.3f, R * 1.10f, C * .8f }, { .5f, R * 1.08f, A }, { 1.5f, R * 1.02f, B }, { 1.75f, R * 1.02f, A }, { 1.9f, R * .97f, C }, { 1.4f, R * .95f, V(.34f, .30f, .24f) }, { 1.4f, 0, V(.34f, .30f, .24f) } }, y.n(40, 14));
        for (int j = 0; j < rows; j++)
            for (int i = 0; i < n; i++) { // glass is what one does not see, but for the frame and a pane that catches the light
                const vec3 a = P(i, j), b = P(i + 1, j), c = P(j & 1 ? i + 1 : i, j + 1);
                bar(m, a, b, .10f, y.n(5, 3), A);
                bar(m, a, c, .10f, y.n(5, 3), A * .95f);
                bar(m, b, c, .10f, y.n(5, 3), A * .95f);
                if (r() < .10f) m.tri(a, b, c, V(.66f, .80f, .90f), a);
            }
        for (int i = 0; i < y.n(16, 8); i++) shrub(y, round_(i * GOLD) * (R * .80f * sqrtf((i + .5f) / y.n(16, 8))) + UP * 1.4f, r(1.8f, 4.2f), mix(LEAF, V(.52f, .60f, .22f), r(0, .6f)));
        for (int i = 0; i < 3; i++) { // houses under it
            const vec3 c = round_(i * 2.1f + 1) * (R * .42f) + UP * 1.4f;
            brick(m, c + UP * 1.0f, round_(i * 1.0f) * 1.4f, UP * 1.0f, V(-round_(i * 1.0f).z, 0, round_(i * 1.0f).x) * 1.0f, A * .9f);
            glowRow(y, c + V(-1.1f, 1.2f, -1.75f), c + V(1.1f, 1.2f, -1.75f), -EZ, 3, .22f, .25f, WARM);
        }
        door(V(0, 0, -R * 1.12f), -EZ, 2.9f);
        for (int i = 0; i < 8; i++) clutter(y, round_(i * .785f + .39f) * (R * 1.12f) + UP * .3f, round_(i * .785f + 1.96f) * 1.8f, UP * .8f, round_(i * .785f + .39f), 5, 1.0f);
        lamp(UP * (1.7f + R * .82f), .28f, V(1, .35f, .25f));
    } else if (what == SB_HAB || what == SB_TUNNEL) {
        const bool tunnel = what == SB_TUNNEL;
        const int k = tunnel ? 1 : tmin(many, 6);
        const float R = tunnel ? 1.5f * W : 2.2f * W, L = tunnel ? 12.0f : 9.5f;
        for (int i = 0; i < k; i++) {
            const vec3 d = i == 0 ? EX : i % 2 ? EZ : -EZ, o = i == 0 ? V(-L * .5f, R + .7f, 0) : V((i - 1) / 2 * 4.9f * W - (k > 3 ? 2.45f * W : 0) - 1, R + .7f, (i % 2 ? 1 : -1) * (R * .9f));
            const vec3 e = o + d * L, s = norm(cross(UP, d));
            can(y, o, e, R, i % 3 == 2 ? mix(A, B, .5f) : A, tunnel ? 7 : 4);
            for (int j = 0; j < 3; j++) // cradles it lies in
                for (int g = -1; g <= 1; g += 2) hose(m, { o + d * (L * (.18f + .32f * j)) + s * (g * R * .7f) - UP * (R * .5f), V(0, 0, 0) + (o - UP * o.y) + d * (L * (.18f + .32f * j)) + s * (g * R * 1.05f) - UP * .1f }, { .13f }, y.n(6, 3), C);
            for (int g = -1; g <= 1; g += 2) glowRow(y, o + d * (L * .16f) + s * (g * R * 1.0f) + UP * .25f, o + d * (L * .84f) + s * (g * R * 1.0f) + UP * .25f, s * (float)g, tunnel ? 5 : 4, .30f, .24f, WARM);
            if (!tunnel) {
                clutter(y, o + d * (L * .5f) + UP * (R * .99f), d * (L * .36f), s * (R * .3f), UP, 12, .9f);
                if (i == 1) dish(m, o + d * (L * .7f) + UP * (R + 1.1f), norm(V(.4f, .8f, -.4f)), 1.0f, fine, A), bar(m, o + d * (L * .7f) + UP * R, o + d * (L * .7f) + UP * (R + 1.1f), .07f, y.n(5, 3), C);
                if (i == 0) bar(m, o + d * (L * .25f) + UP * R, o + d * (L * .25f) + UP * (R + 4.5f), .05f, y.n(5, 3), C), lamp(o + d * (L * .25f) + UP * (R + 4.6f), .12f, V(1, .35f, .25f));
            } else
                for (int j = 0; j < (fine ? 2 : 0); j++) hose(m, { o + UP * (R * .85f) + s * (R * (.55f - 1.1f * j)), e + UP * (R * .85f) + s * (R * (.55f - 1.1f * j)) }, { .09f }, 6, j ? B : C);
        }
        if (!tunnel) {
            door(V(-L * .5f - .5f, .2f, 0), -EX, 2.6f);
            if (fine) for (int j = 0; j < 4; j++) brick(m, V(-L * .5f - 1.6f - .32f * j, .5f - .12f * j, 0), EX * .16f, UP * .06f, EZ * .8f, C * .7f);
        }
    } else if (what == SB_GREEN) {
        const float R = 3.4f * W, L = 15;
        const int bows = y.n(9, 5), seg = y.n(10, 6);
        brick(m, V(0, .3f, 0), EX * (R * 1.03f), UP * .4f, EZ * (L * .5f), A * .9f);
        for (int i = 0; i < bows; i++) {
            const float z = lerpf(-L * .5f, L * .5f, i / (bows - 1.0f));
            for (int j = 0; j < seg; j++) {
                const float a = PI * j / seg, b = PI * (j + 1) / seg;
                const vec3 p = V(cosf(a) * R, .7f + sinf(a) * R * .92f, z), e = V(cosf(b) * R, .7f + sinf(b) * R * .92f, z);
                bar(m, p, e, .075f, y.n(5, 3), A);
                if (i + 1 < bows) {
                    const vec3 on = V(0, 0, L / (bows - 1));
                    bar(m, p, p + on, .045f, y.n(4, 3), A * .9f);
                    if (r() < .08f) m.quad(p, e, e + on, p + on, V(.68f, .82f, .90f), V(cosf(a), sinf(a), 0));
                }
            }
        }
        for (int row = 0; row < 3; row++) { // beds, and lamps over them
            const float x = (row - 1) * R * .56f;
            brick(m, V(x, .95f, 0), EX * (R * .19f), UP * .28f, EZ * (L * .46f), C * .8f);
            const int c = y.n(16, 5);
            for (int i = 0; i < c; i++) shrub(y, V(x, 1.15f, lerpf(-L * .44f, L * .44f, (i + .5f) / c)), r(.8f, 1.5f) * (fine ? 1 : 1.3f), row == 1 ? mix(LEAF, V(.75f, .25f, .18f), r(0, .3f)) : mix(LEAF, V(.55f, .70f, .25f), r(0, .7f)));
            m.glow = y.lit;
            brick(m, V(x, 3.1f, 0), EX * .09f, UP * .05f, EZ * (L * .44f), y.lit ? V(1, .55f, .92f) : V(.5f, .5f, .5f));
            m.glow = false;
        }
        for (int g = -1; g <= 1; g += 2) brick(m, V(0, 1.6f, g * L * .5f), EX * (R * .32f), UP * 1.3f, EZ * .12f, A * .85f);
        door(V(0, 0, -L * .5f - .5f), -EZ, 2.7f);
        turned(m, V(R + 1.4f, 0, 2), UP, { { 0, 1.0f, C }, { .2f, 1.0f, B }, { 2.6f, 1.0f, A }, { 3.0f, .5f, A }, { 3.1f, 0, A } }, y.n(18, 7));
        hose(m, { V(R + 1.4f, .8f, 1.2f), V(R + .4f, .6f, 1.0f), V(R * .9f, .5f, 1.0f) }, { .12f }, y.n(6, 3), C);
    } else if (what == SB_SOLAR) {
        const int per = tmax(1, (int)(sqrtf((float)many) + .5f));
        for (int i = 0; i < many; i++) {
            const vec3 c = V((i % per - (per - 1) * .5f) * 5.6f * W, 0, (i / per - (many / per - 1) * .5f) * 4.2f);
            const vec3 s = norm(V(0, .62f, .78f));
            hose(m, { c - UP * .15f, c + UP * 1.55f }, { .11f }, y.n(7, 4), C);
            brick(m, c + UP * .03f, EX * .5f, UP * .06f, EZ * .5f, C * .6f);
            solar(y, c + UP * 1.65f - EX * (2.4f * W), EX, s, 4.8f * W, 2.6f, 4);
        }
    } else if (what == SB_ROVER || what == SB_CREW) {
        const bool crew = what == SB_CREW;
        const int pairs = tmax(2, tmin(many, 4));
        const float L = crew ? 5.4f : 2.5f, w = (crew ? 1.35f : .85f) * W, R = crew ? .62f : .27f, base = R * 2.0f;
        for (int i = 0; i < pairs; i++)
            for (int g = -1; g <= 1; g += 2) {
                const vec3 c = V(g * (w + R * .75f), R, lerpf(-L * .46f, L * .46f, i / (pairs - 1.0f)));
                wheel(y, c, EX * (float)g, R, R * .42f);
                hose(m, { c, V(g * w * 1.02f, base * 1.12f, c.z * .72f) }, { R * .16f }, y.n(6, 3), C);
                if (i) hose(m, { V(g * w * 1.02f, base * 1.12f, c.z * .72f), V(g * w * 1.02f, base * 1.12f, lerpf(-L * .46f, L * .46f, (i - 1) / (pairs - 1.0f)) * .72f) }, { R * .13f }, y.n(5, 3), C, false);
            }
        if (crew) {
            pillow(m, V(0, base + 1.15f, .35f), EX * (w * .98f), UP * 1.08f, EZ * (L * .45f), .5f, y.n(24, 9), y.n(14, 6), A);
            auto front = [&](float x, float h, float off) { return V(x * w * .98f, base + 1.15f + h * 1.08f, .35f - off - L * .45f * powf(tmax(.02f, 1 - x * x * x * x - h * h * h * h), .25f)); }; // the skin of its nose
            net(m, y.n(14, 6), y.n(6, 3), false, -EZ, [&](float u, float t) { return front(lerpf(-.88f, .88f, u), lerpf(.02f, .74f, t), .025f); }, [&](float, float, vec3, vec3) { return K; });
            for (int i = -1; i <= 1; i++) // dark glass with the sky in its upper half
                net(m, y.n(5, 2), y.n(6, 3), false, -EZ, [&](float u, float t) { return front(i * .57f + lerpf(-.255f, .255f, u), lerpf(.08f, .68f, t), .05f); }, [&](float, float t, vec3, vec3) { return mix(V(.10f, .15f, .22f), V(.34f, .47f, .60f), smooth(.35f, .9f, t)); });
            for (int g = -1; g <= 1; g += 2) {
                glowRow(y, V(g * w * 1.0f, base + 1.4f, -.8f), V(g * w * 1.0f, base + 1.4f, 2.0f), EX * (float)g, 3, .22f, .20f, WARM);
                brick(m, V(g * w * .985f, base + .75f, .5f), EX * .03f, UP * .14f, EZ * (L * .36f), B);
                lamp(V(g * w * .7f, base + .55f, -L * .41f), .13f, V(1, .97f, .85f));
            }
            clutter(y, V(0, base + 2.2f, .7f), EX * (w * .6f), EZ * (L * .30f), UP, 14, .55f);
            solar(y, V(-w * .9f, base + 2.75f, 1.2f), EX, norm(EZ + UP * .25f), w * 1.8f, 1.7f, 4);
            door(V(0, base * .55f, L * .46f), EZ, 1.7f);
        } else {
            pillow(m, V(0, base * 1.35f, 0), EX * (w * .9f), UP * .26f, EZ * (L * .40f), .25f, y.n(16, 6), y.n(8, 4), A);
            clutter(y, V(0, base * 1.35f + .25f, .2f), EX * (w * .75f), EZ * (L * .30f), UP, 22, .30f);
            const vec3 h = V(w * .45f, base * 1.35f + 1.35f, -L * .32f); // its head on a neck
            hose(m, { V(h.x, base * 1.35f, h.z), h }, { .045f }, y.n(7, 4), C);
            brick(m, h, EX * .27f, UP * .11f, EZ * .13f, A);
            for (int g = -1; g <= 1; g += 2) turned(m, h + V(g * .14f, 0, -.12f), -EZ, { { 0, .075f, K }, { .07f, .075f, K }, { .06f, .05f, V(.2f, .35f, .5f) }, { .08f, 0, V(.35f, .55f, .75f) } }, y.n(12, 6));
            const vec3 a = V(-w * .55f, base * 1.2f, -L * .38f), b = V(-w * .75f, base * 1.9f, -L * .60f), c = V(-w * .35f, base * .9f, -L * .82f);
            hose(m, { a, b, c }, { .05f, .042f, .036f }, y.n(7, 4), C);
            brick(m, c, EX * .11f, UP * .11f, EZ * .09f, A * .8f);
            hose(m, { V(0, base * 1.4f, L * .36f), V(0, base * 1.75f, L * .56f) }, { .17f, .15f }, y.n(10, 5), K * 1.8f);
            dish(m, V(-w * .4f, base * 1.35f + .85f, .45f), norm(V(.1f, .9f, .4f)), .32f, fine, A);
            bar(m, V(-w * .4f, base * 1.35f, .45f), V(-w * .4f, base * 1.35f + .85f, .45f), .025f, 4, C);
            bar(m, V(w * .7f, base * 1.35f, .8f), V(w * .75f, base * 1.35f + 1.3f, .9f), .012f, 3, C);
            for (int i = 0; i < 3; i++) solar(y, V(-w * .8f, base * 1.35f + .42f, .2f + .27f * i), EX, EZ, w * 1.2f, .24f, 3);
        }
    } else if (what == SB_PAD) {
        const float R = 14;
        for (int i = 0; i < 8; i++) {
            const vec3 d0 = round_((i - .5f) * PI / 4) * R, d1 = round_((i + .5f) * PI / 4) * R;
            m.quad(d0 * 1.12f - UP * .4f, d1 * 1.12f - UP * .4f, d1 + UP * .8f, d0 + UP * .8f, A * .62f, d0 + d1 + UP * 6);
            for (int j = 0; j < y.n(7, 3); j++) {
                const float k = 1 - j / (float)y.n(7, 3), k1 = 1 - (j + 1) / (float)y.n(7, 3);
                m.quad(d0 * k + UP * .8f, d1 * k + UP * .8f, d1 * k1 + UP * .8f, d0 * k1 + UP * .8f, A * (k > .7f ? .78f : lerpf(.36f, .70f, k)) * r(.94f, 1.04f), UP);
            }
            lamp(round_((i - .5f) * PI / 4) * (R * .97f) + UP * 1.0f, .20f, i % 2 ? V(1, .82f, .35f) : V(.40f, 1, .65f));
        }
        turned(m, UP * .82f, UP, { { 0, R * .62f, B }, { .01f, R * .55f, B } }, y.n(40, 14));
        for (int g = -1; g <= 1; g += 2) brick(m, V(g * 1.9f, .83f, 0), EX * .42f, UP * .02f, EZ * 3.6f, B); // an H to aim for
        brick(m, V(0, .83f, 0), EX * 1.9f, UP * .02f, EZ * .42f, B);
        const float H = 30 * W, X = R * .98f; // the tower beside it
        lattice(m, fine, 4, y.n(14, 5), .13f, [&](int l, float t) { return V(X + ((l + 1) / 2 % 2 ? 1.6f : -1.6f), .6f + H * t, (l / 2 ? 1.6f : -1.6f)); }, [&](float t) { return (int)(t * 7) % 2 ? B : A; });
        for (float t : { .38f, .68f, .9f }) {
            brick(m, V(X, H * t, 0), EX * 2, UP * .12f, EZ * 2, C * .8f);
            brick(m, V(X - 4.4f, H * t, 0), EX * 3.0f, UP * .25f, EZ * .5f, C);
            if (fine) for (int g = -1; g <= 1; g += 2) bar(m, V(X - 7.4f, H * t + 1.2f, g * .5f), V(X - 1.6f, H * t + 1.2f, g * .5f), .05f, 4, A);
        }
        lamp(V(X, H + 1.2f, 0), .35f, V(1, .3f, .2f));
        for (int i = 0; i < 3; i++) { // floodlights
            const vec3 c = round_(2.1f + i * 1.05f) * (R * 1.2f);
            bar(m, c, c + UP * 7, .12f, y.n(6, 3), C);
            m.glow = y.lit;
            brick(m, c + UP * 7.2f - norm(c) * .2f, norm(V(-c.z, 0, c.x)) * 1.0f, UP * .5f, norm(c) * .15f, y.lit ? V(1, .97f, .88f) : V(.5f, .5f, .5f));
            m.glow = false;
        }
        clutter(y, V(X * .1f, .82f, R * .78f), EX * 4, EZ * 1.0f, UP, 12, 1.3f);
    } else if (what == SB_TANKS) {
        const int n = tmin(many, 9), per = tmax(1, (int)ceilf(sqrtf((float)n)));
        for (int i = 0; i < n; i++) {
            const vec3 c = V((i % per - (per - 1) * .5f) * 5.2f, 0, (i / per - (per - 1) * .5f) * 5.2f);
            const float R = 1.9f * W;
            if (i % 3 != 2) {
                orb(m, c + UP * (R + 1.0f), R, y.n(26, 9), y.n(18, 7), [&](vec3 d) { return fabsf(d.y) < .12f ? B : A * (.86f + .12f * d.y); });
                for (int j = 0; j < 5; j++) hose(m, { c + round_(j * 1.2566f) * (R * .95f) - UP * .1f, c + round_(j * 1.2566f) * (R * .95f) + UP * (R + .8f) }, { .12f }, y.n(7, 3), C);
                hose(m, { c + UP * 1.1f, c + UP * .3f, c + V(2.6f, .3f, 0) }, { .14f }, y.n(6, 3), C * .9f);
            } else {
                turned(m, c, UP, { { 0, 0, C }, { 0, R * .85f, C }, { .4f, R * .85f, A }, { 2.6f, R * .85f, B }, { 3.0f, R * .85f, A }, { 5.6f, R * .85f, A * .9f }, { 6.2f, R * .6f, A }, { 6.5f, 0, A } }, y.n(24, 9));
                if (fine) for (int j = 0; j < 14; j++) hose(m, { c + V(-.25f, .4f + .4f * j, -R * .92f), c + V(.25f, .4f + .4f * j, -R * .92f) }, { .03f }, 4, C, false);
            }
        }
        clutter(y, V(0, .2f, 0), EX * (per * 2.4f), EZ * (per * 2.4f), UP, 16, 1.0f);
    } else if (what == SB_CRATES) {
        for (int i = 0; i < many; i++) {
            const int floor_ = i < many * .62f ? 0 : 1;
            const float s = r(.42f, .60f), h = s * r(.7f, 1), a = r(-.35f, .35f);
            const vec3 p = round_(i * GOLD) * ((floor_ ? .35f : .82f) * sqrtf((float)(floor_ ? i - (int)(many * .62f) : i)) * W) + UP * (floor_ ? 1.05f : 0), x = round_(a), z = V(-x.z, 0, x.x), col = (i % 4 == 1 ? B : i % 4 == 3 ? C : A) * r(.8f, 1.05f), c = p + UP * h;
            brick(m, c, x * (s * 1.15f), UP * h, z * s, col);
            if (!fine) continue;
            for (int k = 0; k < 8; k++) brick(m, c + x * ((k & 1 ? 1 : -1) * s * 1.12f) + UP * ((k & 2 ? 1 : -1) * h * .95f) + z * ((k & 4 ? 1 : -1) * s * .97f), x * (s * .12f), UP * (h * .12f), z * (s * .10f), K * 2.4f);
            for (int g = -1; g <= 1; g += 2) brick(m, c + z * (g * s * 1.0f), x * (s * .5f), UP * (h * .32f), z * (s * .02f), col * .78f), brick(m, c + z * (g * s * 1.02f) + UP * (h * .55f), x * (s * .75f), UP * (h * .05f), z * (s * .02f), i % 3 ? K : V(.92f, .72f, .12f));
            if (i % 3 == 0) lamp(c + z * (-s * 1.03f) + x * (s * .8f) + UP * (h * .3f), s * .05f, V(.4f, 1, .6f));
        }
    } else if (what == SB_FLAG) {
        hose(m, { V(0, -.1f, 0), V(0, 2.4f, 0) }, { .022f }, y.n(8, 4), C);
        hose(m, { V(0, 2.36f, 0), V(1.35f * W, 2.36f, 0) }, { .014f }, y.n(6, 3), C);
        for (int side = -1; side <= 1; side += 2)
            net(
                m, y.n(22, 6), y.n(12, 3), false, EZ * (float)side, [&](float u, float t) { return V(1.33f * W * u, 2.35f - .82f * t - .02f * sinf(u * 9), .035f * sinf(u * 11 + t * 2) * (.4f + t) + .02f * sinf(u * 23) + side * .004f); },
                [&](float u, float t, vec3, vec3) { const float d = len(V((u - .5f) * 1.6f, t - .5f, 0)); return t < .16f || t > .84f ? C : mix(A, B, smooth(.31f, .22f, d)); });
        for (int i = 0; i < y.n(9, 4); i++) orb(m, round_(i * GOLD) * r(.05f, .22f), r(.05f, .11f), y.n(7, 4), y.n(5, 3), [&](vec3 d) { return V(.52f, .50f, .48f) * (.8f + .2f * d.y); });
    } else if (what == SB_ASTRO) {
        const int n = tmin(many, 5);
        for (int i = 0; i < n; i++) suit(y, i ? round_(i * 1.7f) * (1.1f * W * sqrtf((float)i)) : V(0, 0, 0), 1.85f * (i ? r(.94f, 1.04f) : 1), i ? r(-1.5f, 1.5f) : 0, i % 2 == 0 ? 1.0f : 0.0f);
    } else if (what == SB_ROBOT) {
        const float w = W;
        for (int g = -1; g <= 1; g += 2) { // it runs on tracks
            pillow(m, V(g * .42f * w, .24f, 0), EX * .13f, UP * .24f, EZ * .62f, .45f, y.n(20, 8), y.n(6, 3), K * 1.6f);
            if (fine)
                for (int j = 0; j < 12; j++) brick(m, V(g * .42f * w, j < 6 ? .475f : .012f, -.45f + .18f * (j % 6)), EX * .145f, UP * .015f, EZ * .045f, K * 2.6f);
        }
        pillow(m, V(0, .85f, .05f), EX * (.34f * w), UP * .40f, EZ * .30f, .35f, y.n(18, 7), y.n(10, 4), A);
        brick(m, V(0, .98f, -.262f), EX * (.22f * w), UP * .15f, EZ * .02f, K);
        m.glow = y.lit;
        for (int i = 0; i < 4; i++) brick(m, V((-.15f + .10f * i) * w, .98f + .04f * (i % 2), -.29f), EX * .03f, UP * .03f, EZ * .008f, i == 1 ? V(1, .4f, .25f) : i == 2 ? V(.95f, .85f, .3f) : V(.35f, .95f, .75f));
        m.glow = false;
        hose(m, { V(0, 1.2f, .05f), V(0, 1.42f, .05f) }, { .06f }, y.n(8, 4), C);
        pillow(m, V(0, 1.56f, 0), EX * .25f, UP * .15f, EZ * .18f, .4f, y.n(16, 6), y.n(8, 4), A * .97f);
        for (int g = -1; g <= 1; g += 2) {
            turned(m, V(g * .11f, 1.57f, -.17f), -EZ, { { 0, .085f, C }, { .06f, .085f, C * .6f }, { .05f, .06f, K } }, y.n(14, 6));
            m.glow = y.lit;
            turned(m, V(g * .11f, 1.57f, -.17f), -EZ, { { .045f, .062f, COLD }, { .06f, 0, V(1, 1, 1) } }, y.n(12, 6));
            m.glow = false;
            const vec3 sh = V(g * .40f * w, 1.08f, 0), el = V(g * .58f * w, .80f, -.10f), ha = V(g * .46f * w, .78f, -.55f);
            orb(m, sh, .11f, y.n(10, 5), y.n(8, 4), [&](vec3) { return B; });
            hose(m, { sh, el, ha }, { .055f }, y.n(8, 4), C);
            orb(m, el, .075f, y.n(8, 5), y.n(6, 3), [&](vec3) { return B; });
            for (int f = -1; f <= 1; f += 2) hose(m, { ha, ha + V(f * .09f, 0, -.07f), ha + V(f * .045f, 0, -.19f) }, { .028f, .024f, .014f }, y.n(6, 3), C * .8f);
        }
        bar(m, V(.16f, 1.68f, .05f), V(.20f, 2.05f, .08f), .010f, y.n(5, 3), C);
        lamp(V(.20f, 2.07f, .08f), .030f, V(1, .35f, .25f));
        clutter(y, V(0, .85f, .35f), EX * (.24f * w), UP * .28f, EZ, 8, .18f);
    } else if (what == SB_TURRET) {
        turned(m, V(0, 0, 0), UP, { { -.4f, 3.4f, C * .7f }, { .5f, 3.2f, C }, { .9f, 2.4f, K * 2 }, { 1.4f, 2.2f, A }, { 1.7f, 2.3f, A } }, y.n(8, 8));
        const float up = .32f;
        const vec3 d = V(0, sinf(up), -cosf(up)), n = V(0, cosf(up), sinf(up));
        pillow(m, V(0, 2.7f, .3f), EX * (1.9f * W), UP * 1.25f, EZ * 2.1f, .4f, y.n(20, 8), y.n(12, 5), A);
        brick(m, V(0, 2.8f, 2.4f), EX * (1.2f * W), UP * .8f, EZ * .6f, C);
        const int guns = tmax(1, tmin(many, 4));
        for (int i = 0; i < guns; i++) {
            const vec3 o = V((i - (guns - 1) * .5f) * (guns > 2 ? .85f : 1.4f) * W, 2.8f, -1.2f);
            turned(m, o, d, { { 0, .42f, C }, { 1.2f, .40f, C * .7f }, { 1.3f, .25f, K * 2.2f }, { 3.6f, .23f, C }, { 3.7f, .30f, B }, { 4.4f, .30f, C }, { 4.5f, .21f, K * 2 }, { 6.6f, .19f, C }, { 6.6f, .27f, C * .8f }, { 7.2f, .27f, K }, { 7.2f, .14f, K }, { 6.6f, 0, K } }, y.n(14, 6));
            m.glow = y.lit;
            if (y.lit) turned(m, o, d, { { 7.0f, .15f, V(1, .45f, .25f) }, { 7.02f, 0, V(1, .8f, .6f) } }, y.n(10, 5));
            m.glow = false;
        }
        for (int g = -1; g <= 1; g += 2) clutter(y, V(g * 1.88f * W, 2.7f, .4f), UP * .8f, EZ * 1.5f, EX * (float)g, 9, .6f);
        clutter(y, V(0, 3.93f, .5f), EX * (1.2f * W), EZ * 1.3f, UP, 12, .6f);
        (void)n;
    } else if (what == SB_PLATES) { // a square of a great ship's skin: they fit next to each other
        const float S = 8;
        brick(m, V(0, -.2f, 0), EX * S, UP * .22f, EZ * S, A * .55f);
        const int k = y.n(5, 3);
        for (int i = 0; i < k; i++)
            for (int j = 0; j < k; j++) {
                const float a = S * 2 / k, w = r();
                const vec3 c = V(-S + a * (i + .5f), 0, -S + a * (j + .5f));
                const float h = w < .22f ? .05f : r(.08f, .34f);
                brick(m, c + UP * (h * .5f), EX * (a * .475f), UP * (h * .5f), EZ * (a * .475f), (w > .92f ? B : A) * r(.78f, 1.04f));
                clutter(y, c + UP * h, EX * (a * .40f), EZ * (a * .40f), UP, 1 + (int)(many * .55f * r(.3f, 1.4f)), a * .42f * W);
            }
        for (int g = 0; g < (fine ? 3 : 0); g++) {
            const float x = r(-6, 6);
            hose(m, { V(x, .2f, -S), V(x, .55f, -S * .6f), V(x, .55f, S * .5f), V(x, .2f, S) }, { .16f }, 7, C * r(.7f, 1));
        }
    } else if (what == SB_TOWER) {
        float h = 0, w = 4 * W;
        const int floors = tmax(2, tmin(many, 9));
        for (int i = 0; i < floors; i++) {
            const float H = r(2.4f, 6.0f), x = w * r(.85f, 1.1f), z = w * r(.85f, 1.1f);
            brick(m, V(0, h + H * .5f - (i ? 0 : .3f), 0), EX * x, UP * (H * .5f + (i ? 0 : .3f)), EZ * z, A * r(.82f, 1.02f));
            for (int s = 0; s < 4; s++) {
                const vec3 o = s == 0 ? EX : s == 1 ? -EX : s == 2 ? EZ : -EZ, t = V(-o.z, 0, o.x);
                const float e = s < 2 ? x : z, f = s < 2 ? z : x;
                clutter(y, o * e + UP * (h + H * .5f), t * (f * .9f), UP * (H * .42f), o, 14, 1.3f);
                if (i % 2 == 0) glowRow(y, o * (e * 1.004f) - t * (f * .8f) + UP * (h + H * .8f), o * (e * 1.004f) + t * (f * .8f) + UP * (h + H * .8f), o, 9, .16f, .13f, WARM);
            }
            h += H;
            w *= r(.70f, .94f);
        }
        clutter(y, V(0, h, 0), EX * (w * .8f), EZ * (w * .8f), UP, 10, 1.1f);
        dish(m, V(w * .4f, h + 1.8f, 0), norm(V(.4f, .7f, -.6f)), 1.4f, fine, A);
        bar(m, V(w * .4f, h, 0), V(w * .4f, h + 1.8f, 0), .10f, y.n(5, 3), C);
        for (int i = 0; i < 3; i++) bar(m, V(-w * .3f * i, h, w * .3f), V(-w * .3f * i, h + 6 - i, w * .3f), .07f, y.n(5, 3), C);
        lamp(V(0, h + 6.1f, w * .3f), .22f, V(1, .3f, .2f));
    } else if (what == SB_BEACON) {
        for (int i = 0; i < 3; i++) legTo(y, UP * 1.2f + round_(i * 2.094f) * .2f, round_(i * 2.094f) * (1.1f * W), .055f);
        turned(m, V(0, 1.0f, 0), UP, { { 0, 0, C }, { 0, .30f, C }, { .2f, .34f, A }, { .9f, .30f, B }, { 1.05f, .28f, A }, { 1.3f, .12f, C }, { 3.4f, .07f, C }, { 3.4f, .22f, K * 2 }, { 3.5f, .22f, K * 2 }, { 3.5f, 0, K } }, y.n(18, 7));
        m.glow = y.lit;
        turned(m, V(0, 4.5f, 0), UP, { { 0, .15f, y.lit ? COLD : K * 3 }, { .42f, .15f, y.lit ? V(1, 1, 1) : K * 3 }, { .42f, 0, COLD } }, y.n(14, 6));
        m.glow = false;
        turned(m, V(0, 4.92f, 0), UP, { { 0, .22f, C }, { .1f, .20f, C }, { .2f, 0, C } }, y.n(14, 6));
        for (int i = 0; i < 3; i++) solar(y, UP * 2.7f + round_(i * 2.094f + 1.05f) * .15f, round_(i * 2.094f + 1.05f), norm(UP + round_(i * 2.094f + 1.05f + 1.57f) * .7f), 1.2f, .7f, 2);
    } else if (what == SB_REACTOR) {
        const int n = y.n(32, 11);
        turned(m, V(0, 0, 0), UP, { { -.3f, 6.2f, C * .7f }, { .8f, 6.0f, C }, { .9f, 4.4f, A }, { 5.0f, 4.2f, B }, { 5.5f, 4.2f, A }, { 6.0f, 3.9f, A * .95f }, { 7.6f, 2.8f, A * .9f }, { 8.5f, 1.4f, C }, { 9.2f, 1.3f, C * .7f }, { 9.2f, 0, K } }, n);
        for (int i = 0; i < tmax(3, tmin(many, 10)); i++) { // what glows shows through slits
            const int k = tmax(3, tmin(many, 10));
            const vec3 d = round_(i * 2 * PI / k), s = V(-d.z, 0, d.x);
            m.glow = y.lit;
            brick(m, d * 4.31f + UP * 3.0f, s * .32f, UP * 1.5f, d * .06f, y.lit ? COLD : K);
            m.glow = false;
            const vec3 e = round_((i + .5f) * 2 * PI / k), z = V(-e.z, 0, e.x);
            brick(m, e * (5.0f * W + .6f) + UP * 2.4f, z * .16f, UP * 2.5f, e * 1.3f, V(.90f, .90f, .88f)); // fins that lose the heat
            hose(m, { e * 5.0f + UP * 4.6f, e * 4.2f + UP * 6.2f, e * 1.4f + UP * 8.6f }, { .20f }, y.n(7, 3), C);
        }
        for (int i = 0; i < 4 && fine; i++) donut(m, UP * (1.3f + .8f * i), EX, EZ, 4.36f, .08f, n, 4, [&](vec3) { return C * .8f; });
        clutter(y, V(0, .85f, 0), EX * 4.0f, EZ * 4.0f, UP, 20, 1.2f);
        door(V(0, 0, -6.0f), -EZ, 2.5f);
    } else { // a dish that listens
        const float up = .95f;
        const vec3 d = V(0, sinf(up), -cosf(up));
        turned(m, V(0, 0, 0), UP, { { -.4f, 5.0f, C * .7f }, { .6f, 4.8f, A * .8f }, { .7f, 3.0f, A }, { 5.4f, 2.2f, A }, { 5.6f, 2.8f, C }, { 6.4f, 2.8f, C }, { 6.5f, 0, C } }, y.n(28, 10));
        for (int g = -1; g <= 1; g += 2) brick(m, V(g * 2.6f, 8.0f, 0), EX * .4f, UP * 1.9f, EZ * 1.3f, A * .9f);
        const vec3 c = V(0, 9.4f, 0) + d * .8f;
        const float R = 11 * W;
        const Axes f = axes(d);
        for (int side = 0; side < 2; side++)
            net(
                m, y.n(40, 14), y.n(8, 4), true, side ? -d : d, [&](float u, float t) { return c + f.at(2 * PI * u) * (R * (1 - t)) + d * (R * .30f * (1 - t) * (1 - t) - side * .22f); },
                [&](float u, float t, vec3, vec3) { return A * (side ? .70f : (int)(u * 40 + .5f) % 4 == 0 ? .82f : .97f) * (.94f + .08f * spot((int)(u * 40), (int)(t * 8), 3, sd)); });
        const vec3 e = c + d * (R * .85f);
        for (int i = 0; i < 4; i++) bar(m, c + f.at(i * PI / 2 + .4f) * (R * .72f) + d * (R * .155f), e, .12f, y.n(6, 3), C);
        turned(m, e, -d, { { -.8f, 0, C }, { -.8f, .9f, C }, { .5f, .9f, A }, { 1.1f, .35f, K }, { 1.1f, 0, K } }, y.n(14, 6));
        for (int i = 0; i < y.n(12, 6); i++) { // struts behind it
            const vec3 a = f.at(i * 2 * PI / y.n(12, 6));
            bar(m, c - d * 1.6f + a * 1.0f, c + a * (R * .7f) + d * (R * .14f), .10f, y.n(5, 3), C);
        }
        hose(m, { c - d * 2.0f, c + d * .1f }, { 1.4f, 1.9f }, y.n(14, 6), C * .9f);
        door(V(0, 0, -4.4f), -EZ, 2.4f);
        lamp(e + d * 1.0f, .25f, V(1, .3f, .2f));
    }
    wear(m, v[SF_WORN], sd, V(.52f, .46f, .40f));
    landed(m, out, v[SF_SIZE], sd);
}

// ---- asteroids, and what lives under other suns
static const char* const ALIENS[] = { "asteroid", "rubble", "meteorite in its crater", "monolith", "star gate", "eggs", "tentacles", "bulb tree", "spiral plant", "eye stalks", "spore pods", "crystal spire", "skeleton", "visitor", "relic", "hive", "geyser", "star whale" };
enum { AL_ROCK, AL_RUBBLE, AL_CRATER, AL_MONOLITH, AL_GATE, AL_EGGS, AL_TENTACLES, AL_BULBS, AL_SPIRAL, AL_EYES, AL_PODS, AL_SPIRE, AL_BONES, AL_VISITOR, AL_RELIC, AL_HIVE, AL_GEYSER, AL_WHALE };
enum { AV_WHAT, AV_SIZE, AV_MANY, AV_THICK, AV_ROUGH, AV_BENT, AV_GLOW };
static const Knob ALIEN[] = {
    { "what", 0, 17, 1, 0, ALIENS },
    { "size, m", .1f, 300, .1f, 0, 0 },
    { "how many", 1, 40, 1, 0, 0 },
    { "thick", .4f, 2.5f, .01f, 0, 0 },
    { "rough", 0, 1, .01f, "looks", 0 },
    { "bent", 0, 1, .01f, 0, 0 },
    { "glows", 0, 1, 1, 0, NOYES },
};
static void asteroid(Mold& m, vec3 c, float R, int n, int rows, int pits, float rough, float flat, u32 seed, vec3 a, vec3 b, vec3 deep) {
    std::vector<vec3> at;
    std::vector<float> wide;
    Rng r(seed, 5);
    for (int i = 0; i < pits; i++) at.push_back(r.dir()), wide.push_back(r(.16f, .52f) * (i < 3 ? 1 : .55f));
    auto hollow = [&](vec3 d) { // bowls, with a rim
        float h = 0;
        for (size_t i = 0; i < at.size(); i++) {
            const float k = len(d - at[i]) / wide[i];
            if (k < 1.5f) h += wide[i] * (k < 1 ? -.32f * (1 - k * k) + .07f : .07f * (1 - (k - 1) * 2));
        }
        return h;
    };
    auto shape = [&](vec3 d) { return V(d.x, d.y * flat, d.z * .82f) * (R * (1 + (.55f + .55f * rough) * bumpy(d, 1.1f, seed) + .28f * rough * bumpy(d, 4.5f, seed + 3) + hollow(d))); };
    net(
        m, n, rows, true, BODY, [&](float u, float t) { return c + shape(V(sinf(PI * t) * cosf(2 * PI * u), cosf(PI * t), sinf(PI * t) * sinf(2 * PI * u))); },
        [&](float u, float t, vec3 p, vec3) {
            const vec3 d = V(sinf(PI * t) * cosf(2 * PI * u), cosf(PI * t), sinf(PI * t) * sinf(2 * PI * u));
            const float h = hollow(d);
            return mix(mix(a, b, patch(d, 2.6f, seed + 7, 2)) * (.80f + .35f * noise(p * (9 / R) + V(60, 60, 60), seed)), deep, clampf(-h * 3.2f, 0, .75f));
        });
}
static void alien(const Made& q, Mold& out, bool fine) {
    const float* v = q.v;
    const int what = (int)v[AV_WHAT], many = (int)v[AV_MANY];
    const float T = v[AV_THICK], rough = v[AV_ROUGH], bent = v[AV_BENT];
    const bool lit = v[AV_GLOW] > .5f;
    const vec3 A = q.c[0], B = q.c[1], C = q.c[2], WH = V(1, 1, 1);
    const u32 sd = q.seed;
    Mold m;
    m.keep = out.keep;
    Rng r(sd, 112);
    auto N = [&](int a, int b) { return fine ? a : b; };
    auto shiny = [&](vec3 col) { return [&, col](vec3 d) { return mix(col * (.55f + .5f * clampf(d.y + .3f, 0, 1)), WH, .65f * smooth(.88f, .99f, dot(d, norm(V(-.35f, .75f, -.55f))))); }; };
    auto ball = [&](vec3 c, float R, vec3 col, int n = 12) { orb(m, c, R, N(n, tmax(5, n / 3)), N(n * 2 / 3, tmax(3, n / 5)), shiny(col)); };
    auto mound = [&](float R, float h, vec3 a, vec3 b) { plate(m, R, h, N(30, 11), sd, a, b); };
    if (what == AL_ROCK) {
        asteroid(m, V(0, 0, 0), 1, N(72, 20), N(44, 13), tmin(many, 24), rough, lerpf(.55f, 1, clampf(T * .8f, 0, 1)), sd, A, B, C);
        if (lit) { // veins of something
            m.glow = true;
            for (int i = 0; i < N(16, 7); i++) {
                const vec3 d = r.dir();
                shard(m, d * (.62f + .1f * r()), norm(d + r.dir() * .5f), r(.35f, .62f), r(.04f, .09f), C, mix(C, WH, .5f), r(0, 3));
            }
            m.glow = false;
        }
    } else if (what == AL_RUBBLE) {
        for (int i = 0; i < many; i++) {
            const float s = i ? r(.12f, .5f) : .75f;
            const vec3 p = i ? r.dir() * (r(1.1f, 2.4f) * T) : V(0, 0, 0);
            if (!fine && i > 12) break;
            asteroid(m, p, s, i ? N(14, 6) : N(34, 12), i ? N(9, 4) : N(20, 8), i ? 2 : 6, rough, r(.6f, 1), sd + i * 13, A, B, C);
        }
    } else if (what == AL_CRATER) {
        const float R = 5;
        net(
            m, N(60, 18), N(18, 9), true, UP,
            [&](float u, float t) {
                const vec3 d = round_(2 * PI * u);
                const float x = 1.55f * (1 - t), k = x < 1 ? -.42f + .62f * x * x : .20f * expf(-(x - 1) * 5.0f), ray = 1 + .10f * bumpy(d, 3, sd);
                return d * (R * x * ray) + UP * (R * (k * .75f + (x > .3f && x < 1.45f ? .10f * rough * bumpy(d * x, 4, sd + 2) : 0)));
            },
            [&](float u, float t, vec3 p, vec3) { const float x = 1.55f * (1 - t); return mix(mix(A, B, patch(p, .7f, sd)), V(.10f, .085f, .08f), (1 - smooth(.35f, 1.05f, x)) * .75f + .25f * smooth(.55f, .9f, noise(round_(2 * PI * u) * 5.0f + V(9, 9, 9), sd)) * (x > .8f ? 1 : 0)); });
        asteroid(m, V(0, -R * .16f, 0), R * .30f * T, N(34, 11), N(22, 8), 7, rough, .85f, sd, V(.20f, .17f, .16f), V(.34f, .26f, .22f), lit ? V(.9f, .35f, .1f) : V(.08f, .07f, .07f));
        if (lit) {
            m.glow = true;
            for (int i = 0; i < N(30, 9); i++) {
                const vec3 d = r.dir(), p = V(0, -R * .16f, 0) + V(d.x, fabsf(d.y) * .85f, d.z * .82f) * (R * .30f * T * 1.03f), w = norm(cross(d, r.dir()));
                hose(m, { p, p + w * r(.2f, .5f) + r.dir() * .1f, p + w * r(.5f, .9f) - d * .15f }, { .05f, .04f, .01f }, N(5, 3), mix(C, V(1, .85f, .4f), r()), false);
            }
            m.glow = false;
        }
        for (int i = 0; i < N(tmin(many, 30), tmin(many, 9)); i++) {
            const float a = i * GOLD, x = R * r(.75f, 1.5f), s = r(.08f, .34f);
            asteroid(m, round_(a) * x + UP * (R * (x < R ? -.31f + .46f * x * x / (R * R) : .12f)), s, N(8, 5), N(6, 3), 0, .6f, .8f, sd + i, A * .8f, B * .8f, C);
        }
    } else if (what == AL_MONOLITH) {
        for (int i = 0; i < tmin(many, 9); i++) {
            const float a = i * 2 * PI / tmax(1, tmin(many, 9)), h = i ? r(.75f, 1.05f) * 9 : 9, k = many > 1 ? 7 : 0;
            const vec3 c = round_(a) * k, z = many > 1 ? round_(a) : EZ, x = V(-z.z, 0, z.x), up = norm(UP + x * (bent * r(-.4f, .4f)) + z * (bent * r(-.3f, .3f)));
            const vec3 X = x * (2.0f * T), Z = norm(cross(X, up)) * (.5f * T);
            brick(m, c + up * (h * .5f - .4f), X, up * (h * .5f), Z, A);
            for (int s = -1; s <= 1; s += 2) { // it shows a little of the sky
                const vec3 o = c + Z * (s * 1.004f) - up * .4f;
                for (int j = 0; j < N(8, 3); j++) m.quad(o - X * .985f + up * (h * j / N(8, 3)), o + X * .985f + up * (h * j / N(8, 3)), o + X * .985f + up * (h * (j + 1) / N(8, 3)), o - X * .985f + up * (h * (j + 1) / N(8, 3)), mix(A, B, .06f + .34f * powf((j + .5f) / N(8, 3), 2)), Z * (float)s);
                if (!lit) continue;
                m.glow = true;
                for (int j = 0; j < N(22, 8); j++) { // writing that nobody has read
                    const vec3 p = o + Z * (s * .01f) + X * ((j % 4 - 1.5f) * .42f) + up * (h * (.24f + .11f * (j / 4 % 6)));
                    const int k2 = hash2(j, i, sd) % 4;
                    const vec3 e = norm(X) * (.18f * T), f = up * .20f;
                    if (k2 != 1) m.quad(p - e - f * .2f, p + e - f * .2f, p + e + f * .2f, p - e + f * .2f, C, Z * (float)s);
                    if (k2 != 2) m.quad(p - e * .2f - f, p + e * .2f - f, p + e * .2f + f, p - e * .2f + f, C, Z * (float)s);
                    if (k2 == 3) m.quad(p - e + f * .7f, p + e + f * .7f, p + e + f, p - e + f, C, Z * (float)s);
                }
                m.glow = false;
            }
        }
        if (many > 1) mound(8.6f, .4f, B * .6f, A * 1.5f);
    } else if (what == AL_GATE) {
        const float R = 5;
        const int n = tmax(9, many);
        const vec3 c = UP * (R + 1.0f);
        for (int i = 0; i < n; i++) { // stone by stone
            const float a = 2 * PI * (i + .5f) / n, half = PI * R / n * .965f;
            const vec3 d = V(sinf(a), cosf(a), 0), t = V(cosf(a), -sinf(a), 0), col = mix(A, B, spot(i, 2, 0, sd) * .6f);
            if (rough > .75f && spot(i, 9, 1, sd) > 1.35f - rough * .5f) continue;
            brick(m, c + d * R, t * half, d * (.62f * T), EZ * (.62f * T), col);
            brick(m, c + d * (R + .28f * T), t * (half * .7f), d * (.42f * T), EZ * (.72f * T), col * .85f);
            for (int s = -1; s <= 1 && fine; s += 2) brick(m, c + d * (R - .30f * T) + EZ * (s * .64f * T), t * (half * .82f), d * (.14f * T), EZ * (.04f * T), col * .7f);
            m.glow = lit;
            for (int s = -1; s <= 1; s += 2) brick(m, c + d * (R + .06f * T) + EZ * (s * .645f * T), t * (half * (i % 2 ? .20f : .42f)), d * (.07f * T), EZ * (.03f * T), lit ? mix(C, WH, .4f) : B * .5f);
            m.glow = false;
        }
        if (lit) { // what stands in it like water
            m.glow = true;
            for (int s = -1; s <= 1; s += 2)
                net(m, N(48, 16), N(16, 5), true, EZ * (float)s, [&](float u, float t) { const float a = 2 * PI * u, x = 1 - t; return c + V(cosf(a), sinf(a), 0) * ((R - .55f * T) * x) + EZ * (.16f * sinf(x * 19 + 2 * bumpy(round_(a) * x, 2, sd)) * (1 - x)); }, [&](float u, float t, vec3 p, vec3) { const float x = 1 - t, w = .5f + .5f * sinf(x * 19 + 2 * PI * u + 5 * bumpy(p, .5f, sd)); return mix(C * .55f, mix(C, WH, .75f), powf(w, 2) * (.35f + .65f * (1 - x))); });
            m.glow = false;
        }
        for (int i = 0; i < 4; i++) brick(m, V(0, .2f + .35f * i - .1f, 0), EX * (5.2f - .7f * i), UP * .20f, EZ * (3.4f - .7f * i), mix(A, B, .3f) * (.8f + .05f * i)); // steps up to it
        for (int g = -1; g <= 1; g += 2) {
            turned(m, V(g * 4.4f, .3f, -2.6f), UP, { { 0, .45f, B }, { .2f, .32f, A }, { 1.8f, .26f, A }, { 1.9f, .42f, B }, { 2.1f, .42f, B }, { 2.1f, 0, B } }, N(12, 6));
            m.glow = lit;
            orb(m, V(g * 4.4f, 2.6f, -2.6f), .30f, N(12, 6), N(8, 4), [&](vec3) { return lit ? mix(C, WH, .5f) : A; });
            m.glow = false;
        }
    } else if (what == AL_EGGS) {
        mound(1.15f * sqrtf((float)tmin(many, 24)) * .62f + .5f, .22f, A * .55f, B * .5f);
        for (int i = 0; i < tmin(many, 24); i++) {
            const float a = i * GOLD, e = .62f * sqrtf((float)i), H = r(.8f, 1.1f), W = .32f * T * r(.9f, 1.1f);
            const vec3 o = round_(a) * e, lean = round_(a) * (.18f * bent);
            const bool open_ = i % 4 == 2;
            const int n = N(20, 8);
            net(
                m, n, N(16, 6), true, BODY,
                [&](float u, float t) {
                    const float w = 2 * PI * u, k = t < .97f ? powf(sinf(PI * powf(clampf(t * (open_ ? .86f : .97f) + .03f, 0, 1), .80f)), .72f) : (open_ ? .45f : 0), lip = open_ && t > .82f ? .30f * (t - .82f) / .18f * fabsf(cosf(w * 2)) : 0;
                    return o + round_(w) * (W * (k + lip) * (1 + .10f * rough * bumpy(V(cosf(w), t * 3, sinf(w)), 3, sd + i))) + UP * (H * t) + lean * t;
                },
                [&](float u, float t, vec3 p, vec3 nn) { const float vein = smooth(.08f, .02f, fabsf(bumpy(V(p.x * 3, p.y * 2, p.z * 3), 2.2f, sd + 9))); return mix(mix(mix(A, B, t), C, vein * .6f), WH, .5f * smooth(.86f, .98f, dot(nn, norm(V(-.4f, .7f, -.55f))))); });
            if (lit) {
                m.glow = true;
                if (open_) orb(m, o + lean * .8f + UP * (H * .80f), W * .55f, N(10, 5), N(7, 4), [&](vec3) { return C; });
                else if (fine) for (int j = 0; j < 5; j++) ball(o + round_(j * GOLD + i) * (W * .93f) + UP * (H * (.35f + .08f * j)) + lean * .4f, W * .09f, C, 6);
                m.glow = false;
            }
            for (int j = 0; j < N(4, 0); j++) hose(m, { o + round_(j * 1.57f + i) * (W * .7f) + UP * (H * .18f), o + round_(j * 1.57f + i) * (W * 1.5f) + UP * .10f, o + round_(j * 1.57f + i + .4f) * (W * 2.2f) }, { .045f, .035f, .012f }, 5, B * .7f, false);
        }
    } else if (what == AL_TENTACLES) {
        mound(.55f + .25f * T, .22f, A * .7f, B * .7f);
        const int n = tmin(many, 26);
        for (int i = 0; i < n; i++) {
            const float a = i * GOLD, e = sqrtf((i + .3f) / n), H = r(1.8f, 3.2f) * (1 - .3f * e), R = .13f * T * r(.8f, 1.1f), ph = r(0, 6);
            const vec3 d = round_(a), s = V(-d.z, 0, d.x), o = d * (.5f * e);
            const std::vector<vec3> l = { o - UP * .05f, o + d * (.35f * e) + UP * (H * .35f), o + d * (.75f * e + .2f * bent) + s * (.35f * bent * sinf(ph)) + UP * (H * .75f), o + d * (.8f * e + .7f * bent) + s * (.7f * bent * sinf(ph)) + UP * H, o + d * (.6f * e + 1.2f * bent) + s * (.9f * bent * sinf(ph + .8f)) + UP * (H * lerpf(1.12f, .86f, bent)) };
            worm(m, l, { R, R * .85f, R * .62f, R * .36f, R * .05f }, N(9, 4), N(n > 14 ? 14 : 22, n > 14 ? 5 : 7), [&](float t, float w, vec3, vec3 nn) { return mix(mix(A, B, smooth(.35f, 1, t)) * (.86f + .16f * sinf(t * 60)), WH, .35f * smooth(.85f, .98f, nn.y)) * (cosf(w) > .6f ? 1.1f : 1.0f); });
            m.glow = lit;
            for (int j = 0; j < N(n > 14 ? 4 : 9, 0); j++) { // suckers that shine
                const float t = .20f + .08f * j;
                const vec3 p = onLine(l, t), q2 = onLine(l, t + .02f), w = norm(cross(q2 - p, s));
                orb(m, p + w * (R * (1 - t) * .95f), R * .30f * (1.1f - t), 6, 4, [&](vec3) { return C; });
            }
            if (lit) orb(m, l.back(), R * .42f, N(8, 5), N(6, 3), [&](vec3) { return mix(C, WH, .4f); });
            m.glow = false;
        }
    } else if (what == AL_BULBS) {
        const float H = 7;
        const vec3 lean = V(.9f, 0, .3f) * bent;
        const std::vector<vec3> trunk = { V(0, -.1f, 0), V(.15f, H * .3f, 0) + lean * .3f, V(-.1f, H * .6f, .1f) + lean * .8f, V(0, H * .82f, 0) + lean * 1.3f };
        worm(m, trunk, { .62f * T, .30f * T, .22f * T, .16f * T }, N(14, 6), N(20, 6), [&](float t, float a, vec3 p, vec3) { return mix(A, B, .5f + .5f * sinf(t * 46 + sinf(a * 3))) * (.75f + .3f * noise(p * 4.0f + V(30, 30, 30), sd)); });
        for (int i = 0; i < 5; i++) hose(m, { V(0, .45f, 0), round_(i * 1.26f) * (.8f * T) + UP * .12f, round_(i * 1.26f + .3f) * (1.6f * T) - UP * .08f }, { .22f * T, .14f * T, .03f }, N(7, 3), A * .8f, false);
        const int n = tmin(many, 18);
        for (int i = 0; i < n; i++) {
            const float t = lerpf(.55f, 1, (i + .5f) / n), a = i * GOLD, X = lerpf(2.3f, .7f, (i + .5f) / n) * r(.8f, 1.1f), R = lerpf(.62f, .42f, (i + .5f) / n) * r(.75f, 1.2f);
            const vec3 b = onLine(trunk, t), d = round_(a), e = b + d * X + UP * (.9f + .5f * r()), h = e + d * .25f - UP * (.45f + R);
            hose(m, curve({ b, b + d * (X * .5f) + UP * .7f, e, e + d * .22f - UP * .3f }, N(4, 1)), { .10f * T, .07f * T, .04f * T }, N(6, 3), mix(A, B, .3f), false);
            const vec3 col = i % 3 == 1 ? mix(C, B, .5f) : C;
            m.glow = lit;
            net(m, N(16, 7), N(12, 5), true, BODY, [&](float u, float w) { const float s = powf(sinf(PI * clampf(w, 0, 1)), .8f) * (.75f + .35f * w); return h + round_(2 * PI * u) * (R * s * (1 + .06f * cosf(u * 2 * PI * 6))) + UP * (R * 1.15f * cosf(PI * w)); }, [&](float u, float w, vec3, vec3) { return mix(col * (.72f + .4f * w), WH, lit ? .35f * smooth(.35f, .9f, w) : .2f * (cosf(u * 2 * PI * 6) > .5f)); });
            m.glow = false;
            for (int j = 0; j < N(4, 0); j++) petal(m, h + UP * (R * 1.1f), UP, round_(j * 1.57f + i), { R * .9f, R * .5f, 1.5f, .9f, .2f, .7f, 0 }, 2, 4, A, B);
        }
    } else if (what == AL_SPIRAL) {
        const int n = tmin(many, 14);
        for (int i = 0; i < n; i++) {
            const float a = i * GOLD, e = i ? .65f * sqrtf((float)i) : 0, H = i ? r(1.4f, 2.8f) : 3.2f, turns = lerpf(1.2f, 2.6f, bent), Rr = H * .22f;
            const vec3 d = round_(a), o = d * e;
            std::vector<vec3> l = { o - UP * .05f, o + UP * (H * .4f) + d * .05f, o + UP * (H * .72f) + d * .03f };
            const vec3 mid = o + UP * (H * .74f) + d * Rr;
            const int k = N(26, 9);
            for (int j = 0; j <= k; j++) { // rolled up like a young fern
                const float t = j / (float)k, w = PI + -t * turns * 2 * PI, R = Rr * (1 - .92f * t);
                l.push_back(mid + d * (cosf(w) * R) + UP * (sinf(w) * R));
            }
            std::vector<float> rr;
            for (size_t j = 0; j < l.size(); j++) rr.push_back(.085f * T * H / 3 * lerpf(1, .22f, j / (l.size() - 1.0f)));
            hose(m, l, rr, N(8, 4), mix(A, B, r(0, .5f)));
            m.glow = lit;
            for (int j = 3; j < (int)l.size(); j += N(2, 4)) {
                const vec3 out_ = norm(l[j] - mid + V(0, 1e-4f, 0));
                orb(m, l[j] + out_ * (rr[j] * 1.5f), rr[j] * .8f, N(6, 4), N(4, 3), [&](vec3) { return C; });
            }
            m.glow = false;
            for (int j = 0; j < N(5, 2); j++) petal(m, o, UP, round_(a + j * 1.26f), { H * .35f, H * .11f, .9f, .7f, .25f, .7f, .05f }, 2, N(5, 2), A * .7f, B, .2f);
        }
    } else if (what == AL_EYES) {
        mound(.5f + .16f * tmin(many, 14), .16f, A * .6f, B * .6f);
        const int n = tmin(many, 12);
        for (int i = 0; i < n; i++) {
            const float a = i * GOLD, e = .32f * sqrtf((float)i), H = i ? r(.9f, 2.1f) : 2.3f, R = .20f * T * r(.75f, 1.15f), ph = r(0, 6);
            const vec3 d = round_(a), o = d * e, t = o + d * (.5f * e + .3f * bent) + UP * H, look = norm(V(sinf(ph) * .7f, .1f, -1) + d * .4f);
            worm(m, { o - UP * .03f, o + d * (.15f * bent) + round_(ph) * (.25f * bent) + UP * (H * .5f), t }, { .10f * T, .055f * T, .07f * T }, N(9, 4), N(12, 4), [&](float w, float, vec3, vec3) { return mix(A, B, .5f + .5f * sinf(w * 40)) * (.8f + .2f * w); });
            orb(m, t, R, N(22, 7), N(14, 5), [&](vec3 w) { const float k = dot(w, look); return mix(V(.95f, .92f, .86f), V(.75f, .25f, .22f), smooth(.25f, -.6f, k) * .8f); });
            m.glow = lit;
            const Axes f = axes(look);
            const float k = R * .60f;
            net(m, N(20, 8), N(5, 3), true, look, [&](float u, float w) { const float x = k * (1 - w); return t + f.at(2 * PI * u) * x + look * (sqrtf(tmax(0.0f, R * R - x * x)) + R * .035f); }, [&](float u, float w, vec3, vec3) { return w > .55f ? V(.02f, .02f, .03f) : C * (.6f + .5f * spot((int)(u * 20), 1, i, sd)); });
            m.glow = false;
            for (int g = 0; g < 2; g++) // lids
                net(m, N(12, 5), N(4, 2), false, f.y * (g ? 1.0f : -1.0f), [&](float u, float w) { const float p = PI * (u - .5f), s = lerpf(.55f, 1.5f, w) * (g ? 1 : -1); return t + (look * (cosf(p) * cosf(s)) + f.x * sinf(p) + f.y * (cosf(p) * sinf(s))) * (R * 1.09f); }, [&](float, float w, vec3, vec3) { return mix(B, A, w); });
        }
    } else if (what == AL_PODS) {
        const int n = tmin(many, 14), crowd = n > 6;
        for (int i = 0; i < n; i++) {
            const float a = i * GOLD, e = .8f * sqrtf((float)i), H = i ? r(.5f, 1.4f) : 1.6f, R = H * .42f * T;
            const vec3 o = round_(a) * e;
            net(
                m, N(crowd ? 20 : 24, 8), N(crowd ? 11 : 14, 5), true, BODY,
                [&](float u, float t) {
                    const float w = 2 * PI * u, s = powf(sinf(PI * clampf(t, .02f, 1)), .6f);
                    return o + round_(w) * (R * s * (1 - .12f * fabsf(sinf(w * 4)))) + UP * (H * (.46f - .5f * cosf(PI * t)) * (t > .9f ? 1 - (t - .9f) * 1.6f : 1));
                },
                [&](float u, float t, vec3 p, vec3) { return mix(A, B, smooth(.2f, .9f, t)) * (1 - .35f * powf(fabsf(sinf(2 * PI * u * 4)), 6)) * (.86f + .28f * noise(p * 6.0f + V(20, 20, 20), sd)); });
            m.glow = lit;
            for (int j = 0; j < N(crowd ? 10 : 20, crowd ? 2 : 4); j++) { // holes the light comes out of
                const float w = j * GOLD, t = .28f + .5f * ((j * 7) % 20) / 20.0f, s = powf(sinf(PI * t), .6f);
                const vec3 d = round_(w), c = o + d * (R * s * .90f) + UP * (H * (.46f - .5f * cosf(PI * t)));
                orb(m, c, R * .10f * r(.6f, 1.3f), N(crowd ? 6 : 7, 4), N(crowd ? 4 : 5, 3), [&](vec3) { return C; });
            }
            if (lit) for (int j = 0; j < N(crowd ? 3 : 6, 1); j++) ball(o + UP * (H * r(1.0f, 1.9f)) + round_(j * 2.4f) * (R * r(.1f, .8f)), R * .055f, C, 6);
            m.glow = false;
        }
    } else if (what == AL_SPIRE) {
        const int n = tmin(many, 34);
        m.glow = lit;
        for (int i = 0; i < N(n, tmin(n, 16)); i++) {
            const float a = i * GOLD, e = i ? sqrtf(i / (float)n) : 0, L = i ? lerpf(7, 1.6f, e) * r(.7f, 1.1f) : 11;
            const vec3 d = round_(a), w = norm(UP + d * ((.15f + 1.1f * bent) * e) + r.dir() * (.12f * rough));
            shard(m, d * (e * 1.5f * T) - UP * .2f, w, L, (i ? r(.22f, .46f) : .72f) * T, mix(A, B, r(0, .4f)), mix(B, WH, .25f), r(0, 3));
        }
        m.glow = false;
        mound(2.4f * T, .5f, C, C * .7f);
        for (int i = 0; i < (rough > .3f ? N(9, 5) : 0); i++) { // pieces of it that do not come down
            const float a = i * GOLD, L = r(.5f, 1.2f);
            m.glow = lit;
            shard(m, round_(a) * r(1.6f, 3.0f) * T + UP * r(4, 10), norm(UP + r.dir() * .6f), L, L * .2f, A, B, r(0, 3));
            m.glow = false;
        }
    } else if (what == AL_BONES) {
        const vec3 bone = A;
        auto at = [&](float t) { return V(1.3f * bent * sinf(t * 5), lerpf(1.7f, .15f, smooth(.45f, 1, t)) - .5f * smooth(.25f, 0, t), lerpf(-3.4f, 6.5f, t)); };
        std::vector<vec3> l;
        for (int i = 0; i <= 12; i++) l.push_back(at(i / 12.0f));
        worm(m, l, { .13f * T, .17f * T, .16f * T, .11f * T, .03f }, N(8, 4), N(30, 9), bone * .9f);
        for (int i = 0; i < N(34, 0); i++) {
            const float t = i / 34.0f, s = .24f * T * (1 - .75f * t);
            const vec3 p = at(t);
            pillow(m, p, EX * (s * .8f), UP * (s * .8f), EZ * (s * .42f), .6f, 8, 5, mix(bone, B, spot(i, 1, 1, sd) * .5f));
            m.tri(p + EZ * (s * .4f), p - EZ * (s * .4f), p + UP * (s * 2.4f) + EZ * (s * .8f), bone, EX), m.tri(p + EZ * (s * .4f), p - EZ * (s * .4f), p + UP * (s * 2.4f) + EZ * (s * .8f), bone, -EX);
        }
        const int ribs = tmax(4, tmin(many, 14));
        for (int i = 0; i < ribs; i++)
            for (int g = -1; g <= 1; g += 2) {
                if (rough > .3f && spot(i, g + 3, 2, sd) < rough * .28f) continue;
                const float t = lerpf(.16f, .52f, i / (ribs - 1.0f)), w = 1.35f * sinf(PI * lerpf(.25f, .85f, i / (ribs - 1.0f))) * T;
                const vec3 p = at(t);
                hose(m, curve({ p, p + V(g * w * .75f, .30f, .15f), p + V(g * w, -.75f, .05f), p + V(g * w * .55f, -1.55f, -.2f) }, N(4, 1)), { .075f * T, .08f * T, .065f * T, .05f * T, .02f }, N(6, 3), mix(bone, B, spot(i, g, 7, sd) * .4f));
            }
        const vec3 h = at(0) + V(0, -.05f, -.75f); // a long head with three eyes
        net(m, N(24, 9), N(18, 7), true, BODY, [&](float u, float t) { const float a = 2 * PI * u, s = powf(sinf(PI * powf(clampf(t, .001f, .999f), .62f)), .75f); return h + V(cosf(a) * .52f * T * s, sinf(a) * .42f * T * s * (sinf(a) > 0 ? 1.15f : .7f), lerpf(-1.75f, .65f, t)); }, [&](float, float, vec3 p, vec3) { return mix(bone, B, patch(p, 2, sd) * .5f); });
        for (int i = 0; i < 3; i++) orb(m, h + V((i - 1) * .30f * T, i == 1 ? .36f * T : .17f * T, i == 1 ? -.48f : -.58f), .155f * T, N(12, 6), N(8, 4), [&](vec3) { return lit ? C : V(.07f, .055f, .05f); });
        for (int g = -1; g <= 1; g += 2) {
            hose(m, curve({ h + V(g * .38f * T, -.30f, .30f), h + V(g * .36f * T, -.62f, -.5f), h + V(g * .10f, -.55f, -1.55f) }, N(4, 1)), { .10f * T, .09f * T, .05f * T }, N(6, 3), bone);
            for (int j = 0; j < N(7, 0); j++) { // teeth
                const vec3 b = h + V(g * lerpf(.33f, .12f, j / 6.0f) * T, -.14f * T, -.55f - .16f * j);
                turned(m, b, -UP, { { 0, .035f, WH * .9f }, { .20f, 0, WH * .9f } }, 5);
            }
            for (int k = 0; k < 2; k++) { // two pairs of legs
                const vec3 o = at(k ? .55f : .17f) - UP * .15f, kn = o + V(g * 1.25f * T, .25f, k ? .3f : -.25f), an = o + V(g * 1.75f * T, -1.25f + (k ? .5f : 0), k ? .8f : -.5f);
                hose(m, { o, kn }, { .10f * T, .085f * T }, N(7, 3), bone);
                hose(m, { kn, an }, { .08f * T, .055f * T }, N(7, 3), bone * .95f);
                orb(m, kn, .13f * T, N(8, 5), N(6, 3), [&](vec3) { return bone; });
                for (int j = -1; j <= 1; j++) hose(m, { an, an + V(g * .32f, -.10f, j * .25f - .1f), an + V(g * .55f, -.18f, j * .4f - .15f) }, { .045f * T, .035f * T, .01f }, N(5, 3), bone);
            }
        }
    } else if (what == AL_VISITOR) {
        const int n = tmin(many, 4);
        for (int i = 0; i < n; i++) {
            Mold one;
            one.keep = m.keep;
            const vec3 sk = i % 2 ? mix(A, B, .4f) : A;
            auto skin = [&](vec3 p) { return sk * (.80f + .35f * noise(p * 11.0f + V(20, 20, 20), sd)); };
            net(one, N(28, 9), N(20, 6), true, BODY, [&](float u, float t) { const float a = 2 * PI * u, y0 = cosf(PI * t), e = sinf(PI * t), w = y0 > 0 ? 1 : lerpf(1, .52f, powf(-y0, .8f)); return V(cosf(a) * e * .175f * T * w, 1.30f + y0 * .215f, sinf(a) * e * .185f * T * w + .02f - .03f * (y0 < 0 ? -y0 : 0)); }, [&](float, float, vec3 p, vec3 nn) { return mix(skin(p), WH, .22f * smooth(.75f, 1, nn.y)); });
            for (int g = -1; g <= 1; g += 2) {
                const vec3 e = V(g * .078f * T, 1.27f, -.128f * T), x = norm(V((float)g, .55f, .38f)), z = norm(V(g * .50f, .10f, -1)), y0 = norm(cross(z, x));
                pillow(one, e, x * .068f, y0 * .040f, z * .034f, 1, N(16, 7), N(10, 5), V(.015f, .015f, .025f));
                if (fine) pillow(one, e + z * .029f + y0 * .014f * (g > 0 ? 1.0f : 1.0f), x * .017f, y0 * .007f, z * .006f, 1, 7, 4, V(.9f, .95f, 1));
                const float up = i == 0 && g > 0 ? 1.0f : 0.0f;
                const vec3 sh = V(g * .13f, .97f, .02f), el = mix(V(g * .23f, .72f, .02f), V(g * .30f, .92f, -.04f), up), ha = mix(V(g * .22f, .45f, -.06f), V(g * .31f, 1.20f, -.10f), up);
                worm(one, { sh, el, ha }, { .038f, .027f, .024f }, N(8, 4), N(10, 4), sk * .92f);
                for (int f = -1; f <= 1; f++) hose(one, { ha, ha + norm(ha - el) * .06f + V(f * .025f, 0, 0), ha + norm(ha - el) * .12f + V(f * .042f, 0, -.01f) }, { .013f, .011f, .008f }, N(5, 3), sk * .9f);
                worm(one, { V(g * .055f, .58f, .02f), V(g * .075f, .32f, -.01f), V(g * .08f, .04f, .03f) }, { .052f, .036f, .028f }, N(8, 4), N(10, 4), sk * .9f);
                pillow(one, V(g * .085f, .022f, -.03f), EX * .038f, UP * .024f, EZ * .085f, .8f, N(8, 5), N(6, 3), sk * .85f);
            }
            worm(one, { V(0, 1.12f, .02f), V(0, 1.00f, .025f), V(0, .82f, .02f), V(0, .66f, .02f), V(0, .54f, .02f) }, { .036f, .085f, .105f, .078f, .085f, .02f }, N(14, 6), N(16, 6), [&](float, float, vec3 p, vec3) { return skin(p); });
            if (fine) {
                hose(one, { V(-.03f, 1.135f, -.115f * T), V(0, 1.130f, -.12f * T), V(.03f, 1.135f, -.115f * T) }, { .004f }, 4, sk * .4f, false);
                for (int g = -1; g <= 1; g += 2) orb(one, V(g * .012f, 1.185f, -.145f * T), .005f, 5, 3, [&](vec3) { return sk * .3f; });
            }
            if (lit) {
                one.glow = true;
                orb(one, V(0, .86f, -.082f), .022f, N(8, 5), N(6, 3), [&](vec3) { return C; });
                one.glow = false;
            }
            spread(m, one, i ? round_(i * 1.9f) * (.75f * sqrtf((float)i)) : V(0, 0, 0), i ? r(-1, 1) : 0, i ? r(.85f, 1.05f) : 1);
        }
    } else if (what == AL_RELIC) {
        const vec3 c = UP * 3;
        orb(m, c, 1.15f * T * .8f, N(40, 12), N(28, 9), [&](vec3 d) { return mix(chrome(d, mix(B, WH, .3f), A), A, .25f); });
        for (int k = 0; k < tmax(1, tmin(many, 6)); k++) { // rings that turn round it
            const vec3 ax = norm(V(sinf(k * 2.1f + sd), 1.1f - .35f * k, cosf(k * 2.1f + sd)));
            const Axes f = axes(ax);
            const float R = 1.45f * T * .8f + .32f * k;
            donut(m, c, f.x, f.y, R, .06f, N(56, 18), N(7, 4), [&](vec3 d) { return chrome(d, B, A); });
            m.glow = lit;
            for (int j = 0; j < N(10, 4); j++) orb(m, c + f.at(j * 2 * PI / N(10, 4)) * R, .095f, N(8, 4), N(6, 3), [&](vec3) { return C; });
            m.glow = false;
        }
        for (int i = 0; i < 3; i++) { // claws that never touch it
            const vec3 d = round_(i * 2.094f + .5f);
            hose(m, curve({ d * 1.0f, d * 2.5f + UP * .8f, d * 2.4f + UP * 2.6f, d * 1.75f * T * .9f + UP * 4.1f }, N(5, 1)), { .30f, .26f, .20f, .14f, .03f }, N(8, 4), A * .8f);
        }
        turned(m, V(0, 0, 0), UP, { { -.1f, 2.2f, A * .7f }, { .25f, 2.0f, A }, { .3f, 1.3f, B * .8f }, { .5f, 1.1f, A }, { .55f, 0, A } }, N(9, 9));
        if (lit) {
            m.glow = true;
            turned(m, UP * .56f, UP, { { 0, .75f, C }, { .04f, 0, mix(C, WH, .6f) } }, N(18, 8));
            m.glow = false;
        }
    } else if (what == AL_HIVE) {
        const int n = tmin(many, 7);
        for (int i = 0; i < n; i++) {
            const float a = i * GOLD + sd, H = i ? r(3.5f, 7) : 10, R = (i ? 1.15f : 1.9f) * T, e = i ? 1.7f * T * sqrtf((float)i) : 0;
            const vec3 o = round_(a) * e, lean = round_(a + 1) * (1.4f * bent);
            auto P = [&](float w, float t) { const vec3 d = round_(w); return o + d * (R * (powf(1 - t * .96f, .62f) + .55f * expf(-t * 9)) * (1 + .75f * rough * bumpy(V(d.x, t * 5, d.z), 1.8f, sd + i) + .06f * sinf(t * 44 + w * 2))) + UP * (H * t) + lean * (t * t); };
            net(m, N(i ? 20 : 30, i ? 8 : 10), N(i ? 22 : 34, i ? 8 : 10), true, BODY, [&](float u, float t) { return P(2 * PI * u, t); }, [&](float u, float t, vec3 p, vec3) { return mix(A, B, patch(p, .8f, sd + 2)) * (.72f + .2f * sinf(t * 44 + u * 12.566f) + .25f * t); });
            for (int j = 0; j < N(i ? 7 : 18, i ? 3 : 6); j++) { // ways in, with a lip round each
                const float w = j * GOLD, t = .10f + .74f * ((j * 5) % 18) / 18.0f, s = R * .15f * r(.7f, 1.3f);
                const vec3 p = P(w, t), d = norm(round_(w) + UP * .15f);
                const Axes f = axes(d);
                donut(m, p, f.x, f.y, s, s * .32f, N(12, 6), N(5, 3), [&](vec3) { return B; });
                m.glow = lit;
                turned(m, p, d, { { s * .05f, s * .95f, lit ? C : V(.05f, .04f, .04f) }, { s * .12f, 0, lit ? mix(C, WH, .4f) : V(.03f, .02f, .02f) } }, N(10, 5));
                m.glow = false;
            }
        }
        mound(3.2f * T, .5f, A * .7f, B * .7f);
    } else if (what == AL_GEYSER) {
        net(m, N(32, 11), N(12, 6), true, UP, [&](float u, float t) { const vec3 d = round_(2 * PI * u); const float x = 1 - t; return d * (2.4f * T * x * (1 + .3f * bumpy(d, 2, sd))) + UP * (x < .22f ? .95f - 1.2f * (.22f - x) / .22f : 1.0f * powf(1 - (x - .22f) / .78f, 1.7f)); }, [&](float, float t, vec3 p, vec3) { return t > .8f ? C : mix(A, B, patch(p, 1.4f, sd)); });
        auto steam = [&](vec3 lean, float high, float wide, u32 s, int nu, int nt) { // one billowing column: it goes up, and out, and gets thin
            net(m, nu, nt, true, BODY, [&](float u, float t) {
                const vec3 d = round_(2 * PI * u);
                const float R = wide * (.22f + 1.9f * powf(t, 1.4f)) * sqrtf(tmax(0.0f, 1 - powf(t, 7)));
                const vec3 q = d * (1.1f + t) + UP * (t * high * .55f) + V(40, 40, 40);
                const float puff = fabsf(noise(q, s) * 2 - 1) * .75f + fabsf(noise(q * 2.3f, s + 7) * 2 - 1) * .35f;
                return d * (R * (.55f + 1.05f * puff)) + UP * (.6f + high * t) + lean * (t * t);
            }, [&](float, float t, vec3 p, vec3 nn) { return mix(B, WH, clampf(.45f + .35f * nn.y + .3f * t, 0, 1)) * (.86f + .16f * noise(p * 1.7f + V(20, 20, 20), s)); });
        };
        const vec3 lean = V(3.0f, 0, .6f) * bent;
        steam(lean, 13, 1, sd, N(44, 14), N(56, 14));
        steam(lean * .5f + V(-.9f, 0, .8f), 7.5f, .62f, sd + 31, N(26, 8), N(30, 8));
        steam(lean * .4f + V(.7f, 0, -1.0f), 5.5f, .55f, sd + 57, N(24, 8), N(24, 7));
        const int n = N(tmin(many, 40), 8);
        for (int i = 0; i < n; i++) { // drops thrown out of it fall back in arcs
            const vec3 d = round_(i * GOLD);
            const float far_ = .7f + 1.1f * spot(i, 1, 0, sd), up = .9f + 1.5f * spot(i, 2, 0, sd);
            std::vector<vec3> l;
            for (int j = 0; j <= N(8, 3); j++) { const float t = j / (float)N(8, 3) * .85f; l.push_back(d * (.12f + far_ * t) + UP * (.6f + up * 4 * t * (1 - t))); }
            hose(m, l, { .07f, .055f, .04f, .02f }, N(5, 3), mix(B, WH, .5f), false);
        }
    } else { // it lives between the stars
        const std::vector<vec3> l = { V(0, 0, -6.6f), V(0, .15f, -3.5f), V(0, .25f, 0), V(0, .1f + .6f * bent, 4), V(0, .2f + 1.6f * bent, 8), V(0, .5f + 2.6f * bent, 10.5f) };
        worm(m, l, { .02f, 1.5f * T, 1.95f * T, 1.35f * T, .55f * T, .12f }, N(28, 10), N(34, 11), [&](float t, float, vec3 p, vec3 nn) { return mix(mix(A, B, smooth(.15f, -.6f, nn.y)), C, .55f * smooth(.60f, .70f, noise(p * 1.5f + V(30, 30, 30), sd))) * (.85f + .15f * sinf(t * 50) * (nn.y < -.2f ? 1 : 0)); }, .82f);
        for (int g = -1; g <= 1; g += 2) {
            petal(m, V(g * 1.5f * T, -.2f, -2.4f), norm(V((float)g, .1f, .3f)), norm(V(g * .3f, .1f, 1)), { 7.5f, 2.6f, .35f, .55f + .5f * bent, .12f, .7f, .05f }, N(5, 2), N(12, 4), A, C, .1f);
            petal(m, V(g * .9f * T, 0, 4.4f), norm(V((float)g, .15f, .5f)), EZ, { 3.4f, 1.3f, .3f, .6f, .1f, .7f, .05f }, N(4, 2), N(8, 3), A, C, .1f);
            petal(m, l.back() - EZ * .5f, norm(V((float)g, .1f, .55f)), EZ, { 4.6f, 2.0f, .25f, .8f, .1f, .8f, .06f }, N(5, 2), N(9, 3), A, C, .1f);
            orb(m, V(g * 1.32f * T, .35f, -4.3f), .24f * T, N(14, 6), N(10, 4), [&](vec3 d) { return mix(V(.02f, .02f, .04f), WH, smooth(.88f, .95f, dot(d, norm(V((float)g, .8f, -.4f))))); });
            m.glow = lit;
            for (int j = 0; j < N(13, 6); j++) { // lights along its side
                const float t = .16f + .055f * j * (fine ? 1 : 2.1f), R = 1.75f * T * sinf(PI * clampf(t * .85f + .08f, 0, 1));
                orb(m, onLine(l, t) + V(g * R * .93f, -.30f, 0), .13f - .005f * j, N(8, 4), N(6, 3), [&](vec3) { return C; });
            }
            m.glow = false;
        }
        for (int i = 0; i < tmin(many, 14); i++) { // threads it trails behind it
            const float x = (i - (tmin(many, 14) - 1) * .5f) * .28f;
            const vec3 o = V(x, -1.25f * T, -1.5f + .3f * (i % 3));
            hose(m, curve({ o, o + V(x * .3f, -1.4f, 2.5f), o + V(x * .8f + .4f * sinf(i * 2.1f), -1.9f, 6), o + V(x * 1.2f, -1.4f - .5f * (i % 2), 9 + (i % 3)) }, N(4, 1)), { .07f, .05f, .04f, .03f, .015f }, N(5, 3), mix(B, C, .4f), false);
            m.glow = lit;
            orb(m, o + V(x * 1.2f, -1.4f - .5f * (i % 2), 9.0f + (i % 3)), .11f, N(7, 4), N(5, 3), [&](vec3) { return C; });
            m.glow = false;
        }
    }
    landed(m, out, v[AV_SIZE], sd);
}
