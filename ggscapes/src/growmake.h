// growmake.h - what stands in a factory, and where people live and what they have around the house. Included by growdeep.h, inside its
// namespace, after growworks.h, whose tools it uses.
#pragma once

// ---- tools
static const vec3 PINE = { .72f, .56f, .37f }, OAKEN = { .52f, .36f, .22f }, RUBBER = { .13f, .13f, .14f }, HAZARD = { .92f, .72f, .12f };
static void beltAt(Yard& y, vec3 a, vec3 b, float w, vec3 frame) { // a conveyor on legs, its top at a and b
    const vec3 d = norm(b - a), s = norm(cross(UP, d)), c = mix(a, b, .5f);
    const float L = len(b - a);
    brick(y.m, c - UP * .03f, d * (L * .5f), UP * .03f, s * (w * .5f), RUBBER);
    for (int g = -1; g <= 1; g += 2) brick(y.m, c + s * (g * (w * .5f + .05f)) - UP * .06f, d * (L * .5f + .05f), UP * .11f, s * .04f, frame);
    for (int e = 0; e < 2; e++) turned(y.m, (e ? b : a) - UP * .10f - s * (w * .5f), s, { { 0, 0, STEEL }, { 0, .10f, STEEL }, { w, .10f, RUBBER }, { w, 0, STEEL } }, y.n(12, 5));
    const int n = tmax(2, (int)(L / 1.6f) + 1);
    for (int i = 0; i < n; i++)
        for (int g = -1; g <= 1; g += 2) {
            const vec3 p = mix(a, b, (i + .25f) / (n - .5f)) + s * (g * (w * .5f + .05f));
            brick(y.m, V(p.x, p.y * .5f - .06f, p.z), d * .035f, UP * (p.y * .5f - .06f), s * .035f, frame * .8f);
        }
    if (y.fine) for (int i = 0; i < tmin(40, (int)(L * 3)); i++) bar(y.m, mix(a, b, (i + .5f) / tmin(40, (int)(L * 3))) - s * (w * .5f) - UP * .12f, mix(a, b, (i + .5f) / tmin(40, (int)(L * 3))) + s * (w * .5f) - UP * .12f, .035f, 5, STEEL);
}
static void armAt(Yard& y, vec3 o, float yaw, float lift, float reach, float s, vec3 col, bool sparks) { // a robot with six joints. It reaches out along yaw
    const vec3 f = round_(yaw), t = V(-f.z, 0, f.x), K = y.C;
    turned(y.m, o, UP, { { 0, .42f * s, K }, { .12f * s, .42f * s, K }, { .12f * s, .30f * s, col }, { .45f * s, .27f * s, col }, { .5f * s, .32f * s, K }, { .62f * s, .32f * s, col }, { .62f * s, 0, col } }, y.n(18, 7));
    const vec3 sh = o + UP * (.85f * s) + f * (.16f * s), el = sh + UP * (lerpf(.55f, 1.05f, lift) * s) + f * (lerpf(.62f, .10f, lift) * s), wr = el + f * (reach * s) + UP * (lerpf(.1f, -.35f, lift) * s), tip = wr + f * (.10f * s) - UP * (.38f * s);
    pillow(y.m, o + UP * (.80f * s) + f * (.05f * s), f * (.30f * s), UP * (.27f * s), t * (.22f * s), .5f, y.n(12, 6), y.n(8, 4), col);
    for (const vec3& p : { sh, el }) turned(y.m, p - t * (.23f * s), t, { { 0, 0, K }, { 0, .17f * s, K }, { .46f * s, .17f * s, K }, { .46f * s, 0, K } }, y.n(14, 6));
    hose(y.m, { sh + t * (.12f * s), el + t * (.12f * s) }, { .13f * s, .10f * s }, y.n(8, 4), col);
    hose(y.m, { sh - t * (.12f * s), el - t * (.12f * s) }, { .13f * s, .10f * s }, y.n(8, 4), col);
    hose(y.m, { el - f * (.22f * s), el, wr }, { .15f * s, .14f * s, .085f * s }, y.n(10, 5), col);
    orb(y.m, wr, .10f * s, y.n(10, 5), y.n(7, 4), [&](vec3) { return K; });
    hose(y.m, { wr, tip }, { .065f * s, .055f * s }, y.n(8, 4), K);
    if (y.fine) hose(y.m, curve({ o + UP * (.6f * s) - f * (.25f * s), sh + UP * (.4f * s) - f * (.28f * s), el + UP * (.25f * s) - f * (.05f * s), wr + UP * (.12f * s) }, 5), { .028f * s }, 5, RUBBER, false);
    if (sparks) {
        hose(y.m, { tip, tip - UP * (.16f * s) }, { .03f * s, .012f * s }, y.n(6, 3), V(.80f, .52f, .30f));
        y.m.glow = y.lit;
        if (y.lit) for (int i = 0; i < y.n(12, 4); i++) { const vec3 d = norm(round_(i * GOLD) * .8f + UP * (.5f * sinf(i * 3.1f) + .15f)); hose(y.m, { tip - UP * (.17f * s), tip - UP * (.17f * s) + d * (.30f * s * (.5f + .5f * fabsf(sinf(i * 1.7f)))) }, { .014f * s, .002f }, 3, V(1, .80f, .42f), false); }
        y.m.glow = false;
    } else
        for (int g = -1; g <= 1; g += 2) brick(y.m, tip + t * (g * .09f * s) - UP * (.10f * s), f * (.04f * s), UP * (.12f * s), t * (.018f * s), K * .8f);
}
static void boxAt(Yard& y, vec3 o, float a, float h, float yaw, vec3 col) { // a cardboard box with tape on it, a: half as wide
    const vec3 f = round_(yaw), t = V(-f.z, 0, f.x);
    brick(y.m, o + UP * (h * .5f), f * a, UP * (h * .5f), t * (a * .8f), col);
    if (!y.fine) return;
    brick(y.m, o + UP * (h * .5f), f * (a * 1.006f), UP * (h * .503f), t * (a * .09f), col * 1.22f);
    brick(y.m, o + UP * (h * .62f) + t * (a * .803f) + f * (a * .5f), f * (a * .28f), UP * (h * .16f), t * .002f, WHITISH);
}
static void palletAt(Yard& y, vec3 o, float a) { // a: half as wide
    for (int j = 0; j < y.n(6, 1); j++) y.fine ? brick(y.m, o + V((j - 2.5f) * a * .34f, a * .22f, 0), EX * (a * .13f), UP * (a * .02f), EZ * a, PINE * (.8f + .06f * (j % 3))) : brick(y.m, o + UP * (a * .13f), EX * a, UP * (a * .12f), EZ * a, PINE * .8f);
    if (y.fine) for (int j = -1; j <= 1; j++) brick(y.m, o + V(0, a * .10f, j * a * .88f), EX * a, UP * (a * .10f), EZ * (a * .08f), PINE * .7f);
}
static void screenAt(Yard& y, vec3 c, vec3 o, float w, float h, vec3 col) { // with a graph on it, looks along o
    const vec3 s = norm(cross(o, UP));
    brick(y.m, c - o * .03f, s * (w * .56f), UP * (h * .58f), o * .03f, INKY * 1.5f);
    y.m.glow = y.lit;
    y.m.quad(c - s * (w * .5f) - UP * (h * .5f) + o * .004f, c + s * (w * .5f) - UP * (h * .5f) + o * .004f, c + s * (w * .5f) + UP * (h * .5f) + o * .004f, c - s * (w * .5f) + UP * (h * .5f) + o * .004f, y.lit ? col * .35f : INKY, o);
    if (y.fine && y.lit) for (int i = 0; i < 7; i++) { const float k = h * (.12f + .6f * fabsf(sinf(i * 1.9f + 1))); brick(y.m, c + s * (w * (-.38f + .127f * i)) + UP * (k * .5f - h * .4f) + o * .006f, s * (w * .04f), UP * (k * .5f), o * .002f, i == 4 ? V(1, .55f, .25f) : col); }
    y.m.glow = false;
}
static void cogAt(Yard& y, vec3 c, vec3 ax, float R, float th, int teeth, float turn, vec3 col) { // a gear with spokes
    const Axes f = axes(ax);
    const int n = teeth;
    for (int i = 0; i < n; i++) {
        const float a = turn + 2 * PI * i / n, w = 2 * PI / n;
        const vec3 p[5] = { f.at(a - w * .5f), f.at(a - w * .22f), f.at(a - w * .13f), f.at(a + w * .13f), f.at(a + w * .22f) }, e = f.at(a + w * .5f);
        const float r0 = R * .90f, r1 = R * 1.08f, in = R * .74f;
        const vec3 q[6] = { p[0] * r0, p[1] * r0, p[2] * r1, p[3] * r1, p[4] * r0, e * r0 };
        for (int j = 0; j < 5; j++) y.m.quad(c + q[j] - f.ax * th, c + q[j + 1] - f.ax * th, c + q[j + 1] + f.ax * th, c + q[j] + f.ax * th, col * (j == 2 ? 1.08f : .82f), q[j] + q[j + 1]);
        for (int g = -1; g <= 1; g += 2) {
            const vec3 o = c + f.ax * (g * th);
            y.m.quad(o + p[0] * in, o + e * in, o + e * r0, o + p[0] * r0, col, f.ax * (float)g);
            y.m.quad(o + q[1], o + q[4], o + q[3], o + q[2], col, f.ax * (float)g);
        }
        y.m.quad(c + p[0] * in - f.ax * th, c + e * in - f.ax * th, c + e * in + f.ax * th, c + p[0] * in + f.ax * th, col * .6f, -f.at(a));
    }
    const int sp = tmax(3, tmin(7, teeth / 5));
    for (int i = 0; i < sp; i++) { const vec3 d = f.at(turn + 2 * PI * i / sp), s = cross(ax, d); brick(y.m, c + d * (R * .45f), d * (R * .32f), s * (R * .075f), f.ax * (th * .6f), col * .92f); }
    turned(y.m, c - f.ax * (th * 1.25f), ax, { { 0, 0, INKY }, { 0, R * .09f, INKY }, { .001f, R * .20f, col }, { th * 2.5f, R * .20f, col }, { th * 2.5f, R * .09f, INKY }, { th * 2.5f, 0, INKY } }, y.n(18, 7));
}
static void vat(Yard& y, vec3 o, float R, float H, vec3 col, vec3 in, bool hot) { // a pot, open at the top
    turned(y.m, o, UP, { { 0, 0, col * .6f }, { 0, R * .80f, col * .8f }, { H * .5f, R * .92f, col }, { H * .52f, R * 1.0f, col * .8f }, { H * .60f, R * 1.0f, col * .8f }, { H * .62f, R * .94f, col }, { H, R, col }, { H, R * .84f, col * .7f }, { H * .86f, R * .82f, in * .5f } }, y.n(26, 10));
    y.m.glow = hot && y.lit;
    turned(y.m, o, UP, { { H * .86f, R * .82f, in }, { H * .861f, R * .4f, in * 1.1f }, { H * .862f, 0, in * 1.2f } }, y.n(26, 10));
    y.m.glow = false;
}
static void bottle(Yard& y, vec3 o, float H, vec3 col, vec3 cap) {
    turned(y.m, o, UP, { { 0, H * .15f, col * .8f }, { H * .58f, H * .15f, col }, { H * .78f, H * .055f, col }, { H * .93f, H * .055f, cap }, { H, H * .06f, cap }, { H, 0, cap } }, y.n(9, 5));
    if (y.fine) turned(y.m, o + UP * (H * .2f), UP, { { 0, H * .154f, WHITISH }, { H * .26f, H * .154f, WHITISH } }, 9);
}

template <class PF, class CF> static void checks(Mold& m, int nu, int nv, int each, vec3 out, const PF& P, const CF& C) { // cloth in squares with sharp edges. C(i, j): the color of a square, each of them each x each bits
    const float du = 1.0f / (nu * each), dv = 1.0f / (nv * each);
    auto N = [&](int i, int j) {
        const float u = clampf(i * du, 0, 1), v = clampf(j * dv, 0, 1);
        const vec3 q = cross(P(tmin(1.0f, u + .01f), v) - P(tmax(0.0f, u - .01f), v), P(u, tmin(1.0f, v + .01f)) - P(u, tmax(0.0f, v - .01f)));
        return norm((dot(q, out) < 0 ? -q : q) + out * 1e-7f);
    };
    for (int j = 0; j < nv * each; j++)
        for (int i = 0; i < nu * each; i++) soft4(m, P(i * du, j * dv), P((i + 1) * du, j * dv), P((i + 1) * du, (j + 1) * dv), P(i * du, (j + 1) * dv), N(i, j), N(i + 1, j), N(i + 1, j + 1), N(i, j + 1), C(i / each, j / each));
}
static void tuft(Yard& y, vec3 p, float h, vec3 g) { // a plant that is all leaves
    const int n = y.n(9, 4);
    for (int i = 0; i < n; i++) {
        const float up = .55f + .45f * fabsf(sinf(i * 1.9f + 1));
        const vec3 d = round_(i * GOLD), s = V(-d.z, 0, d.x) * (h * .10f), a = p + d * (h * .03f), b = p + d * (h * .20f) + UP * (h * .62f * up), c = p + d * (h * .50f) + UP * (h * lerpf(.55f, 1, up) * up), o = UP + d * .4f, col = g * (.75f + .35f * up);
        y.m.quad(a - s * .4f, a + s * .4f, b + s, b - s, col * .8f, o), y.m.tri(b - s, b + s, c, col, o);
        y.m.quad(a - s * .4f, a + s * .4f, b + s, b - s, col * .6f, -o), y.m.tri(b - s, b + s, c, col * .75f, -o);
    }
}

// ---- factories
static const char* const MADE[] = { "assembly line", "welding cell", "stamping press", "lathe", "milling machine", "pillar drill", "ladle of steel", "power hammer", "printing press", "loom", "bottling line", "pallet rack", "steel coils", "gears", "workbench", "band saw", "3D printer", "boxes on a pallet", "rotary kiln", "control desk" };
enum { FA_LINE, FA_CELL, FA_PRESS, FA_LATHE, FA_MILL, FA_DRILL, FA_LADLE, FA_HAMMER, FA_PRINT, FA_LOOM, FA_BOTTLES, FA_RACK, FA_COILS, FA_GEARS, FA_BENCH, FA_SAW, FA_PRINT3, FA_PALLET, FA_KILN, FA_DESK };
static const Knob FACTORY[] = {
    { "what", 0, 19, 1, 0, MADE },
    { "size, m", .3f, 200, .1f, 0, 0 },
    { "how many", 1, 20, 1, 0, 0 },
    { "width", .5f, 2, .01f, 0, 0 },
    { "bolted on", 0, 2, .01f, "looks", 0 },
    { "oil and dirt", 0, 1, .01f, 0, 0 },
    { "it is running", 0, 1, 1, 0, NOYES },
};
static void factory(const Made& q, Mold& out, bool fine) {
    const float* v = q.v;
    const int what = (int)v[SF_WHAT], many = (int)v[SF_MANY];
    const float W = v[SF_WIDE];
    const u32 sd = q.seed;
    Mold m;
    m.keep = out.keep;
    Rng r(sd, 130);
    Yard y = { m, r, fine, v[SF_LIT] > .5f, v[SF_BUSY], q.c[0], q.c[1], q.c[2] };
    const vec3 A = y.A, B = y.B, C = y.C, RED = V(.80f, .14f, .10f), CARD = V(.70f, .54f, .36f), HOT = V(1, .46f, .10f), GREEN = V(.35f, 1, .45f);
    auto S = [&](int i, int j) { return spot(i, j, 8, sd); };
    if (what == FA_LINE) {
        const int k = tmin(many, 10);
        const float L = k * 2.6f + 1, w = .9f * W;
        beltAt(y, V(-L * .5f, .95f, 0), V(L * .5f, .95f, 0), w, C);
        for (int i = 0; i < k * 2; i++) { // the same thing, further on every time
            const float x = -L * .5f + (i + .5f) * L / (k * 2), t = i / (k * 2 - 1.0f + .001f);
            slab(y, x - .30f, x + .30f, .95f, 1.13f, -.28f, .28f, B);
            if (t > .2f) slab(y, x - .22f, x + .22f, 1.13f, 1.30f, -.20f, .20f, STEEL);
            if (t > .45f) turned(m, V(x, 1.30f, 0), UP, { { 0, .13f, C }, { .16f, .13f, C }, { .18f, 0, C } }, y.n(12, 5));
            if (t > .7f) slab(y, x - .31f, x + .31f, 1.12f, 1.52f, -.29f, .29f, A);
        }
        for (int i = 0; i < k; i++) armAt(y, V(-L * .5f + (i + .5f) * L / k, 0, (i % 2 ? 1 : -1) * (w * .5f + 1.15f)), i % 2 ? -PI / 2 : PI / 2, .35f + .6f * S(i, 1), .75f + .25f * S(i, 2), 1.05f, A, i % 3 == 1);
        for (int i = 0; i <= k; i += 2) for (int g = -1; g <= 1; g += 2) slab(y, -L * .5f + i * L / k - .05f, -L * .5f + i * L / k + .05f, 0, 3.4f, g * 2.1f - .05f, g * 2.1f + .05f, C);
        for (int g = -1; g <= 1; g += 2) slab(y, -L * .5f, L * .5f, 3.3f, 3.45f, g * 2.1f - .05f, g * 2.1f + .05f, C);
        for (int i = 0; i <= k; i += 2) slab(y, -L * .5f + i * L / k - .05f, -L * .5f + i * L / k + .05f, 3.3f, 3.42f, -2.1f, 2.1f, C);
        m.glow = y.lit;
        slab(y, -L * .48f, L * .48f, 3.18f, 3.24f, -.12f, .12f, y.lit ? V(1, .98f, .92f) : WHITISH);
        m.glow = false;
        slab(y, -L * .5f - 1.0f, -L * .5f - .4f, 0, 1.3f, -1.4f, -.8f, C), screenAt(y, V(-L * .5f - .7f, 1.6f, -1.25f), -EZ, .55f, .36f, V(.4f, .8f, 1));
    } else if (what == FA_CELL) {
        const float X = 3.6f * W, Z = 3.0f;
        hullOf(m, { { -2.1f, .72f, .20f, .72f, .4f }, { -1.9f, .84f, .30f, .74f, .4f }, { -.8f, .88f, .36f, .80f, .4f }, { 1.6f, .88f, .38f, .82f, .4f }, { 2.1f, .80f, .28f, .84f, .4f } }, y.n(26, 10), y.n(3, 1), [&](float, float, vec3, vec3 nn) { return B * (.80f + .2f * nn.y); }); // the body of a car, no paint on it yet
        for (int g = -1; g <= 1; g += 2) { // its roof stands on bare posts
            const vec3 a = V(g * .82f, 1.12f, -.85f), b = V(g * .62f, 1.55f, -.15f), c = V(g * .62f, 1.56f, .95f), d = V(g * .80f, 1.15f, 1.75f), e = V(g * .82f, 1.12f, .35f);
            hose(m, { a, b, c, d }, { .055f }, y.n(6, 4), B * .9f), hose(m, { e, V(g * .62f, 1.55f, .40f) }, { .05f }, y.n(6, 4), B * .9f);
            for (float z : { -1.35f, 1.35f }) turned(m, V(g * .80f, .52f, z), EX * (float)g, { { 0, .34f, INKY }, { .085f, .34f, B * .6f }, { .086f, 0, INKY } }, y.n(18, 7));
        }
        slab(y, -.62f, .62f, 1.53f, 1.59f, -.15f, .95f, B);
        for (float z : { -1.2f, 1.2f }) slab(y, -.7f, .7f, 0, .42f, z - .15f, z + .15f, C);
        for (int i = 0; i < tmax(2, tmin(many, 6)); i++) armAt(y, V((i % 2 ? 1 : -1) * 2.15f, 0, (i / 2 - (tmax(2, tmin(many, 6)) - 1) / 2 * .5f) * 1.7f + .2f), i % 2 ? PI + .15f : -.15f, .55f + .4f * S(i, 1), .95f, 1.15f, A, true);
        const int posts = 5;
        for (int side = 0; side < 4; side++) // nobody goes in there while it runs
            for (int i = 0; i < posts; i++) {
                if (side == 0 && i == 2) continue;
                const vec3 c[4] = { V(-X, 0, -Z), V(X, 0, -Z), V(X, 0, Z), V(-X, 0, Z) }, a = mix(c[side], c[(side + 1) % 4], i / (float)posts), b = mix(c[side], c[(side + 1) % 4], (i + 1) / (float)posts);
                slab(y, a.x - .04f, a.x + .04f, 0, 2, a.z - .04f, a.z + .04f, HAZARD);
                for (float h : { .15f, 1.95f }) bar(m, a + UP * h, b + UP * h, .025f, y.n(4, 3), HAZARD);
                if (fine) for (int j = 1; j < 7; j++) bar(m, mix(a, b, j / 7.0f) + UP * .15f, mix(a, b, j / 7.0f) + UP * 1.95f, .010f, 3, INKY * 1.5f);
                if (fine) for (int j = 1; j < 6; j++) bar(m, a + UP * (.15f + .3f * j), b + UP * (.15f + .3f * j), .010f, 3, INKY * 1.5f);
            }
        slab(y, X + .2f, X + .9f, 0, 1.9f, -Z, -Z + .7f, C), screenAt(y, V(X + .55f, 1.45f, -Z - .02f), -EZ, .45f, .32f, V(.4f, 1, .6f));
        hose(m, { V(X - .1f, 2, -Z), V(X - .1f, 2.5f, -Z) }, { .04f }, y.n(6, 3), C);
        for (int i = 0; i < 3; i++) { m.glow = y.lit && i == 0; turned(m, V(X - .1f, 2.35f + .12f * i, -Z), UP, { { 0, .06f, i == 0 ? GREEN : i == 1 ? HAZARD * .5f : RED * .5f }, { .11f, .06f, INKY } }, y.n(9, 5)); m.glow = false; }
    } else if (what == FA_PRESS) {
        const float X = 1.7f * W, Z = 1.2f;
        slab(y, -X - .3f, X + .3f, 0, 1.2f, -Z - .3f, Z + .3f, A);
        for (int i = 0; i < 4; i++) slab(y, (i & 1 ? 1 : -1) * X - .32f, (i & 1 ? 1 : -1) * X + .32f, 1.2f, 5.2f, (i & 2 ? 1 : -1) * Z - .28f, (i & 2 ? 1 : -1) * Z + .28f, A * .95f);
        slab(y, -X - .4f, X + .4f, 5.0f, 6.9f, -Z - .4f, Z + .4f, A);
        slab(y, -X * .72f, X * .72f, 1.2f, 1.55f, -Z * .8f, Z * .8f, C);
        const float h = 2.3f + .9f * S(1, 1);
        slab(y, -X * .78f, X * .78f, h, h + .9f, -Z * .85f, Z * .85f, B), slab(y, -X * .62f, X * .62f, h - .25f, h, -Z * .66f, Z * .66f, C);
        for (int g = -1; g <= 1; g += 2) hose(m, { V(g * X * .45f, h + .9f, 0), V(g * X * .45f, 5.1f, 0) }, { .2f }, y.n(14, 6), V(.80f, .82f, .85f)), vessel(y, V(g * X * .5f, 6.9f, 0), .38f, .8f, 2, C, C);
        slab(y, -X * .5f, X * .5f, 1.55f, 1.63f, -Z * .5f, Z * .5f, V(.78f, .80f, .82f)); // what it is stamping
        cogAt(y, V(X + .62f, 5.9f, 0), EX, .95f, .10f, y.n(26, 12), .1f, B);
        for (int i = 0; i < y.n(10, 0); i++) slab(y, -X - .3f + i * (2 * X + .6f) / 10, -X - .3f + (i + 1) * (2 * X + .6f) / 10, .95f, 1.15f, -Z - .33f, -Z - .29f, i % 2 ? INKY : HAZARD);
        slab(y, -X * .8f, X * .8f, 5.4f, 6.4f, -Z - .44f, -Z - .40f, B);
        slab(y, X + .7f, X + 1.2f, 0, 1.5f, -Z - .6f, -Z - .1f, C), glim(y, V(X + .85f, 1.55f, -Z - .4f), .06f, V(.3f, 1, .4f)), glim(y, V(X + 1.05f, 1.55f, -Z - .4f), .06f, V(1, .25f, .15f));
        piped(y, { V(-X - .4f, 6, .4f), V(-X - .9f, 6, .4f), V(-X - .9f, .3f, .4f) }, .09f, C);
        rungs(y, V(-X - .34f, 1.2f, -.4f), 5.6f, -EX, .5f, HAZARD);
    } else if (what == FA_LATHE) {
        const float L = 3.0f * W;
        slab(y, -L * .5f, -L * .5f + .8f, 0, .75f, -.35f, .35f, A * .9f), slab(y, L * .5f - .6f, L * .5f, 0, .75f, -.35f, .35f, A * .9f);
        slab(y, -L * .5f, L * .5f, .70f, .92f, -.32f, .32f, A);
        slab(y, -L * .5f, L * .5f, .55f, .62f, -.62f, .5f, C * .8f);
        for (int g = -1; g <= 1; g += 2) slab(y, -L * .5f + .8f, L * .5f, .92f, .98f, g * .2f - .05f, g * .2f + .05f, V(.78f, .80f, .82f));
        pillow(m, V(-L * .5f + .42f, 1.18f, 0), EX * .42f, UP * .33f, EZ * .34f, .18f, y.n(16, 8), y.n(8, 4), A);
        const vec3 c = V(-L * .5f + .84f, 1.22f, 0);
        turned(m, c, EX, { { 0, .12f, C }, { .06f, .24f, STEEL }, { .22f, .24f, STEEL }, { .22f, .10f, INKY } }, y.n(24, 9));
        for (int i = 0; i < 3; i++) { const float a = i * 2.0944f + .3f; brick(m, c + EX * .27f + (UP * cosf(a) + EZ * sinf(a)) * .14f, EX * .07f, (UP * cosf(a) + EZ * sinf(a)) * .06f, (UP * -sinf(a) + EZ * cosf(a)) * .035f, INKY * 2); }
        turned(m, c + EX * .24f, EX, { { 0, .085f, B }, { L * .12f, .085f, B }, { L * .12f, .06f, B }, { L * .24f, .06f, B * 1.1f }, { L * .26f, .10f, B }, { L * .38f, .10f, B }, { L * .45f, .03f, B }, { L * .46f, 0, B } }, y.n(20, 8)); // what it turns
        slab(y, L * .5f - .75f, L * .5f - .2f, .98f, 1.32f, -.16f, .16f, A), turned(m, V(L * .5f - .78f, 1.22f, 0), -EX, { { 0, .06f, STEEL }, { .22f, .05f, STEEL }, { .32f, 0, STEEL } }, y.n(12, 5));
        slab(y, L * .02f, L * .02f + .5f, .98f, 1.10f, -.42f, .38f, C), slab(y, L * .02f + .12f, L * .02f + .38f, 1.10f, 1.22f, -.30f, -.06f, STEEL);
        for (const vec3& p : { V(L * .02f + .25f, 1.04f, -.48f), V(L * .02f + .12f, .74f, -.40f), V(L * .5f - .1f, 1.2f, 0) }) { const bool end = p.x > L * .4f; turned(m, p, end ? EX : -EZ, { { 0, .10f, C }, { .04f, .10f, STEEL }, { .04f, 0, STEEL } }, y.n(14, 6)); if (fine) bar(m, p + (end ? EX * .04f - EZ * .08f : -EZ * .04f + EX * .08f), p + (end ? EX * .12f - EZ * .08f : -EZ * .12f + EX * .08f), .014f, 5, INKY); }
        for (int i = 0; i < 3; i++) if (fine) turned(m, V(-L * .5f + .2f + .2f * i, 1.30f, -.33f), -EZ, { { 0, .045f, i == 1 ? RED : INKY }, { .04f, .04f, i == 1 ? RED : INKY }, { .04f, 0, i == 1 ? RED : INKY } }, 10);
        if (fine) for (int i = 0; i < 24; i++) hose(m, { V(L * (.42f * S(i, 1) - .12f), .63f, -.5f + .5f * S(i, 2)), V(L * (.42f * S(i, 1) - .12f) + .06f, .68f, -.46f + .5f * S(i, 2)) }, { .008f }, 3, B * 1.2f);
        hose(m, { V(-L * .5f + .7f, 1.45f, .3f), V(-L * .5f + .9f, 1.9f, .15f), V(-L * .5f + 1.2f, 1.85f, -.05f) }, { .015f }, y.n(5, 3), INKY), turned(m, V(-L * .5f + 1.2f, 1.86f, -.05f), norm(V(.2f, -1, -.1f)), { { 0, .04f, A }, { .12f, .10f, A }, { .11f, 0, WHITISH } }, y.n(12, 6));
    } else if (what == FA_MILL) {
        const float X = 1.6f * W;
        slab(y, -X, X, .12f, 2.35f, -.9f, 1.1f, A), slab(y, -X * .97f, X * .97f, 0, .12f, -.85f, 1.0f, INKY), slab(y, -X - .02f, X + .02f, 2.1f, 2.37f, -.92f, 1.12f, B);
        slab(y, -X * .75f, X * .35f, .95f, 1.95f, -.93f, -.89f, INKY); // through the window one sees it cut
        m.glow = y.lit;
        m.quad(V(-X * .72f, .98f, -.935f), V(X * .32f, .98f, -.935f), V(X * .32f, 1.92f, -.935f), V(-X * .72f, 1.92f, -.935f), y.lit ? V(.52f, .62f, .66f) : V(.12f, .15f, .17f), -EZ);
        m.glow = false;
        const float sx = -X * .2f;
        slab(y, -X * .6f, X * .2f, 1.0f, 1.10f, -.955f, -.937f, STEEL * .7f), slab(y, sx - .12f, sx + .12f, 1.10f, 1.26f, -.955f, -.937f, B);
        slab(y, sx - .14f, sx + .14f, 1.52f, 1.92f, -.955f, -.937f, INKY * 2.2f), slab(y, sx - .025f, sx + .025f, 1.26f, 1.52f, -.955f, -.937f, V(.82f, .84f, .86f));
        for (int g = 0; g < 2; g++) slab(y, -X * .77f + g * X * 1.08f, -X * .74f + g * X * 1.08f, .93f, 1.97f, -.97f, -.9f, STEEL);
        slab(y, -X * .21f, -X * .18f, .93f, 1.97f, -.97f, -.93f, STEEL), bar(m, V(-X * .26f, 1.25f, -1.0f), V(-X * .26f, 1.65f, -1.0f), .018f, y.n(6, 3), STEEL);
        slab(y, X * .45f, X * .95f, 1.05f, 2.0f, -1.02f, -.9f, INKY * 2), screenAt(y, V(X * .70f, 1.72f, -1.06f), -EZ, X * .36f, .36f, V(.45f, .85f, 1));
        if (fine) for (int i = 0; i < 18; i++) slab(y, X * .52f + (i % 6) * X * .062f, X * .56f + (i % 6) * X * .062f, 1.14f + (i / 6) * .09f, 1.20f + (i / 6) * .09f, -1.05f, -1.02f, i == 17 ? RED : WHITISH * .7f);
        hose(m, { V(X * .85f, 2.35f, .8f), V(X * .85f, 2.62f, .8f) }, { .025f }, y.n(6, 3), STEEL);
        for (int i = 0; i < 3; i++) { m.glow = y.lit && i == 0; turned(m, V(X * .85f, 2.62f + .10f * i, .8f), UP, { { 0, .05f, i == 0 ? GREEN : i == 1 ? HAZARD * .5f : RED * .5f }, { .09f, .05f, INKY }, { .09f, 0, INKY } }, y.n(9, 5)); m.glow = false; }
        beltAt(y, V(X + .1f, .5f, .2f), V(X + 1.5f, 1.15f, .2f), .32f, C); // chips go out here
        vat(y, V(X + 1.65f, 0, .2f), .34f, .8f, C, STEEL, false);
        clutter(y, V(0, 2.37f, .3f), EX * (X * .7f), EZ * .5f, UP, 7, .5f);
    } else if (what == FA_DRILL) {
        slab(y, -.32f * W, .32f * W, 0, .10f, -.42f, .42f, A);
        hose(m, { V(0, .1f, .16f), V(0, 1.75f, .16f) }, { .075f }, y.n(16, 6), V(.80f, .82f, .85f));
        slab(y, -.28f * W, .28f * W, .88f, .94f, -.40f, .12f, C), turned(m, V(0, .80f, .16f), UP, { { 0, .12f, A }, { .16f, .12f, A }, { .16f, 0, A } }, y.n(14, 6));
        pillow(m, V(0, 1.72f, -.02f), EX * .17f, UP * .22f, EZ * .36f, .28f, y.n(18, 8), y.n(10, 5), A);
        turned(m, V(0, 1.90f, .20f), UP, { { 0, .15f, A }, { .22f, .15f, C }, { .24f, 0, C } }, y.n(16, 7));
        slab(y, -.17f, .17f, 1.93f, 2.10f, -.30f, .30f, B);
        hose(m, { V(0, 1.55f, -.24f), V(0, 1.30f, -.24f) }, { .055f, .045f }, y.n(12, 6), STEEL), turned(m, V(0, 1.30f, -.24f), -UP, { { 0, .06f, INKY * 2 }, { .08f, .045f, INKY * 2 }, { .08f, .014f, STEEL }, { .26f, .012f, V(.82f, .74f, .46f) }, { .28f, 0, V(.82f, .74f, .46f) } }, y.n(12, 6));
        for (int i = 0; i < 3; i++) { const float a = i * 2.0944f + .4f; const vec3 d = UP * cosf(a) + EZ * sinf(a); hose(m, { V(.18f, 1.62f, -.14f), V(.24f, 1.62f, -.14f) + d * .24f }, { .012f }, y.n(5, 3), STEEL), orb(m, V(.24f, 1.62f, -.14f) + d * .25f, .028f, y.n(8, 4), y.n(6, 3), [&](vec3) { return INKY; }); }
        slab(y, -.13f, .13f, .94f, 1.02f, -.36f, -.10f, B), slab(y, -.05f, .05f, 1.02f, 1.05f, -.28f, -.18f, STEEL);
        slab(y, -.06f, .06f, 1.62f, 1.80f, -.40f, -.37f, INKY * 2), glim(y, V(-.03f, 1.76f, -.41f), .018f, V(.3f, 1, .4f)), glim(y, V(.03f, 1.76f, -.41f), .018f, V(1, .2f, .1f));
        if (fine) for (int i = 0; i < 26; i++) { const vec3 p = V(.24f * (S(i, 1) - .5f), .95f, -.23f + .24f * (S(i, 2) - .5f)); hose(m, { p, p + V(.02f * (S(i, 3) - .5f), .02f, .02f) }, { .004f }, 3, STEEL * 1.3f, false); }
    } else if (what == FA_LADLE) {
        const vec3 c = V(0, 5.2f, 0);
        const float R = 1.5f * W, a = y.lit ? .55f : 0; // it is being poured
        Mold one;
        one.keep = m.keep;
        Yard z = { one, r, fine, y.lit, y.busy, A, B, C };
        vat(z, V(0, -1.6f, 0), R, 3.0f, A, HOT, true);
        for (int j = 0; j < 3; j++) donut(one, V(0, -1.2f + j, 0), EX, EZ, R * (.86f + .05f * j), .08f, y.n(26, 10), y.n(5, 3), [&](vec3) { return A * .7f; });
        one.quad(V(-.3f, 1.0f, -R * .95f), V(.3f, 1.0f, -R * .95f), V(.2f, 1.5f, -R * 1.25f), V(-.2f, 1.5f, -R * 1.25f), A, -UP), one.quad(V(-.3f, 1.0f, -R * .95f), V(.3f, 1.0f, -R * .95f), V(.2f, 1.5f, -R * 1.25f), V(-.2f, 1.5f, -R * 1.25f), A * .8f, UP);
        for (int g = -1; g <= 1; g += 2) turned(one, V(g * R * .9f, 0, 0), EX * (float)g, { { 0, .38f, C }, { .2f, .38f, C }, { .2f, .2f, STEEL }, { .7f, .2f, STEEL }, { .7f, 0, STEEL } }, y.n(14, 6));
        tilt(one, 0, a);
        for (Vtx t : one.v) t.p[0] += c.x, t.p[1] += c.y, t.p[2] += c.z, m.v.push_back(t);
        for (int g = -1; g <= 1; g += 2) hose(m, { c + EX * (g * (R + .4f)) - UP * .25f, c + EX * (g * (R + .4f)) + UP * 3.4f }, { .16f }, y.n(6, 4), C), brick(m, c + EX * (g * (R + .4f)), EX * .10f, UP * .5f, EZ * .42f, C);
        slab(y, -R - .8f, R + .8f, c.y + 3.3f, c.y + 4.0f, -.35f, .35f, B);
        for (int g = -1; g <= 1; g += 2) bar(m, V(g * .5f, c.y + 4.0f, 0), V(g * .5f, c.y + 6.5f, 0), .06f, y.n(5, 3), INKY);
        slab(y, -3.5f, 3.5f, c.y + 6.5f, c.y + 7.2f, -.9f, .9f, HAZARD);
        const float zz = -R * 1.9f;
        if (y.lit) {
            m.glow = true;
            const vec3 lip = c + V(0, 1.5f * cosf(a) - R * 1.2f * sinf(a), -(R * 1.2f * cosf(a) + 1.5f * sinf(a)));
            hose(m, { lip + V(0, .10f, .5f), lip, lip + V(0, -.35f, -.25f), V(0, 2.2f, lip.z - .45f), V(0, 1.0f, lip.z - .48f) }, { .16f, .15f, .12f, .10f, .09f }, y.n(9, 5), V(1, .74f, .30f));
            for (int i = 0; i < y.n(40, 8); i++) { const vec3 d = norm(round_(i * GOLD) + UP * (.4f + 1.2f * S(i, 1))) * (.5f + 1.1f * S(i, 2)); hose(m, { V(0, 1.3f, lip.z - .48f) + d * .8f, V(0, 1.3f, lip.z - .48f) + d }, { .02f, .004f }, 3, V(1, .84f, .46f), false); }
            m.glow = false;
            vat(y, V(0, 0, lip.z - .48f), 1.15f, 1.3f, C * .8f, HOT, true);
        } else vat(y, V(0, 0, zz), 1.15f, 1.3f, C * .8f, INKY * 1.5f, false);
        for (int i = 0; i < tmin(many, 6); i++) { const float x = (i % 2 ? 1 : -1) * (2.4f + 1.1f * (i / 2)); slab(y, x - .4f, x + .4f, 0, .9f, zz - 1.6f, zz + .4f, C * .7f); m.glow = y.lit; slab(y, x - .28f, x + .28f, .9f, .93f, zz - 1.45f, zz + .25f, y.lit ? mix(HOT, RED * .6f, S(i, 4)) : INKY); m.glow = false; }
    } else if (what == FA_HAMMER) {
        slab(y, -1.0f * W, 1.0f * W, 0, .4f, -1.2f, 1.2f, C * .8f);
        for (int g = -1; g <= 1; g += 2) hose(m, { V(g * .95f * W, .4f, .2f), V(g * .85f * W, 1.7f, .2f), V(g * .42f * W, 3.0f, .2f), V(g * .3f * W, 3.4f, .2f) }, { .26f, .22f, .20f, .22f }, y.n(10, 5), A);
        slab(y, -.62f * W, .62f * W, 3.0f, 3.9f, -.35f, .65f, A), turned(m, V(0, 3.9f, .1f), UP, { { 0, .42f, B }, { 1.2f, .42f, B }, { 1.35f, .3f, C }, { 1.35f, 0, C } }, y.n(18, 7));
        turned(m, V(0, .4f, 0), UP, { { 0, .5f, C }, { .5f, .42f, STEEL * .8f }, { .75f, .42f, STEEL } , { .75f, 0, STEEL } }, y.n(8, 6));
        hose(m, { V(0, 1.75f, 0), V(0, 3.1f, 0) }, { .15f }, y.n(12, 6), V(.80f, .82f, .85f)), slab(y, -.34f, .34f, 1.38f, 1.85f, -.3f, .3f, C);
        m.glow = y.lit;
        slab(y, -.75f, .30f, 1.15f, 1.36f, -.12f, .12f, y.lit ? HOT : STEEL); // red hot
        if (y.lit) for (int i = 0; i < y.n(26, 6); i++) { const vec3 d = norm(round_(i * GOLD) + UP * (.6f * S(i, 1))) * (.5f + .7f * S(i, 2)); hose(m, { V(0, 1.26f, 0) + d * .7f, V(0, 1.26f, 0) + d }, { .014f, .003f }, 3, V(1, .80f, .40f), false); }
        m.glow = false;
        hose(m, { V(-.75f, 1.25f, .03f), V(-1.9f, 1.15f, -.1f) }, { .03f }, y.n(6, 3), INKY * 2), hose(m, { V(-.75f, 1.25f, -.03f), V(-1.9f, 1.05f, .05f) }, { .03f }, y.n(6, 3), INKY * 2); // tongs
        piped(y, { V(.3f, 4.6f, .3f), V(.9f, 4.6f, .9f), V(1.3f, 4.6f, .9f), V(1.3f, 0, .9f) }, .08f, C);
        slab(y, .9f * W, 1.35f * W, 0, .25f, -1.5f, -1.0f, B);
    } else if (what == FA_PRINT) {
        const int k = tmax(2, tmin(many, 8));
        const float w = 1.0f * W, L = k * 2.3f;
        std::vector<vec3> web = { V(-L * .5f - 2.2f, 1.9f, 0) };
        turned(m, V(-L * .5f - 2.2f, 1.1f, -w), EZ, { { 0, 0, CARD }, { 0, .14f, CARD }, { 0, .8f, WHITISH }, { 2 * w, .8f, WHITISH * .95f }, { 2 * w, 0, CARD } }, y.n(28, 10)); // paper goes in as a roll
        for (int g = -1; g <= 1; g += 2) slab(y, -L * .5f - 2.4f, -L * .5f - 2.0f, 0, 1.25f, g * (w + .12f) - .07f, g * (w + .12f) + .07f, C);
        for (int i = 0; i < k; i++) { // one unit for each color
            const float x = -L * .5f + (i + .5f) * 2.3f;
            static const vec3 INKS[] = { { .08f, .08f, .09f }, { .10f, .62f, .82f }, { .84f, .14f, .48f }, { .96f, .84f, .12f } };
            for (int g = -1; g <= 1; g += 2) slab(y, x - .75f, x + .75f, 0, 2.9f, g * (w + .16f) - .14f, g * (w + .16f) + .14f, A);
            slab(y, x - .75f, x + .75f, 2.75f, 3.0f, -w - .3f, w + .3f, A * .9f);
            if (fine) for (int e = 0; e < 5; e++) cogAt(y, V(x + (e == 1 ? -.38f : e == 2 ? .36f : 0), .75f + .42f * e, -w - .36f), EZ, .20f, .04f, 12, e * .2f, C);
            for (int e = 0; e < 5; e++) { const float R = e == 4 ? .16f : .21f; turned(m, V(x + (e == 1 ? -.38f : e == 2 ? .36f : 0), .75f + .42f * e, -w), EZ, { { 0, 0, STEEL }, { 0, R, STEEL }, { .05f, R, e % 2 ? INKS[i % 4] : STEEL * 1.2f }, { 2 * w - .05f, R, STEEL } , { 2 * w, 0, STEEL } }, y.n(16, 7)); }
            slab(y, x - .30f, x + .30f, 2.95f, 3.35f, -w * .8f, w * .8f, INKS[i % 4]);
            web.push_back(V(x - .55f, 2.15f, 0)), web.push_back(V(x, 1.38f, 0)), web.push_back(V(x + .55f, 2.15f, 0));
            slab(y, x - .1f, x + .1f, 3.0f, 3.2f, -w - .34f, -w - .3f, HAZARD), glim(y, V(x + .5f, 2.5f, -w - .33f), .045f, GREEN);
        }
        web.push_back(V(L * .5f + .9f, 2.4f, 0)), web.push_back(V(L * .5f + 1.9f, 1.1f, 0));
        for (size_t i = 0; i + 1 < web.size(); i++)
            for (int side = 0; side < 2; side++) {
                const vec3 a = web[i], b = web[i + 1], n = norm(cross(EZ, b - a)) * (side ? -1.0f : 1.0f);
                const int bits = y.n(8, 2);
                for (int j = 0; j < bits; j++) { const float z0 = lerpf(-w * .9f, w * .9f, j / (float)bits), z1 = lerpf(-w * .9f, w * .9f, (j + 1.0f) / bits); m.quad(a + EZ * z0 + n * .006f, b + EZ * z0 + n * .006f, b + EZ * z1 + n * .006f, a + EZ * z1 + n * .006f, i > 2 && S((int)i, j) < .10f * i ? mix(WHITISH, paintOf(j + (int)i * 9, sd, y), .7f) : WHITISH, n); }
            }
        slab(y, L * .5f + 1.3f, L * .5f + 2.9f, 0, 1.3f, -w - .2f, w + .2f, A), slab(y, L * .5f + 1.1f, L * .5f + 2.2f, 1.9f, 2.7f, -w - .2f, w + .2f, B);
        for (int i = 0; i < 5; i++) boxAt(y, V(L * .5f + 3.6f, .16f * i, -.5f + .3f * (i % 2)), .34f, .15f, .1f * i, WHITISH * .95f);
    } else if (what == FA_LOOM) {
        const float X = 1.3f * W;
        for (int g = -1; g <= 1; g += 2) slab(y, g * X - .07f, g * X + .07f, 0, 1.25f, -.9f, .9f, A), slab(y, g * X - .06f, g * X + .06f, 1.25f, 2.2f, -.12f, .12f, A), wheel(y, V(g * (X + .15f), .75f, .55f), EX * (float)g, .38f, .05f);
        slab(y, -X, X, 2.12f, 2.26f, -.10f, .10f, A), slab(y, -X, X, .35f, .45f, -.75f, -.65f, A);
        turned(m, V(-X, .75f, .95f), EX, { { 0, .34f, C }, { .05f, .34f, C }, { .05f, .27f, B }, { 2 * X - .05f, .27f, B }, { 2 * X - .05f, .34f, C }, { 2 * X, .34f, C } }, y.n(20, 8));
        turned(m, V(-X, .55f, -.75f), EX, { { 0, .05f, C }, { .05f, .22f, B }, { 2 * X - .05f, .22f, B }, { 2 * X, .05f, C } }, y.n(20, 8));
        const int th = y.n(70, 12);
        for (int i = 0; i < th; i++) { // the threads lift by turns
            const float x = lerpf(-X * .92f, X * .92f, i / (th - 1.0f)), h = 1.05f + (i % 2 ? .10f : -.10f);
            hose(m, { V(x, 1.02f, .95f), V(x, h, .05f), V(x, 1.02f, -.35f) }, { fine ? .005f : .02f }, 3, mix(B, WHITISH, i % 6 < 3 ? .1f : .65f), false);
        }
        checks(m, y.n(22, 11), y.n(10, 5), 1, UP - EZ * .3f, [&](float u, float t) { return t < .5f ? V(lerpf(-X * .93f, X * .93f, u), 1.02f, -.35f - .8f * t) : V(lerpf(-X * .93f, X * .93f, u), 1.02f - .55f * (t - .5f), -.75f - .20f * sinf((t - .5f) * PI)); }, [&](int a, int b) { return (a + b) % 2 ? B : mix(B, WHITISH, a % 3 == 0 ? .85f : .45f); });
        for (int j = 0; j < 2; j++) for (float h : { .72f, 1.52f }) slab(y, -X * .95f, X * .95f, h + .1f * j, h + .05f + .1f * j, .02f + .09f * j, .05f + .09f * j, C);
        slab(y, -X * .95f, X * .95f, .92f, 1.22f, -.32f, -.26f, OAKEN), hose(m, { V(X * .2f, 1.10f, -.22f), V(X * .4f, 1.10f, -.22f) }, { .035f }, y.n(8, 4), OAKEN * 1.3f);
    } else if (what == FA_BOTTLES) {
        const int k = tmin(many, 10);
        const float L = k * 1.5f + 2;
        beltAt(y, V(-L * .5f, .95f, 0), V(L * .5f, .95f, 0), .28f, C);
        for (int i = 0; i < y.n(k * 7, k * 3); i++) { const float t = (i + .5f) / y.n(k * 7, k * 3); bottle(y, V(lerpf(-L * .48f, L * .48f, t), .95f, 0), .30f, t < .4f ? mix(B, V(.85f, .95f, .92f), .6f) : B, t > .62f ? HAZARD : B * 1.1f); }
        for (int g = -1; g <= 1; g += 2) bar(m, V(-L * .48f, 1.10f, g * .10f), V(L * .48f, 1.10f, g * .10f), .012f, y.n(5, 3), STEEL * 1.2f);
        const float fx = -L * .1f; // the filler
        turned(m, V(fx, 0, .55f), UP, { { 0, .75f * W, C }, { .9f, .75f * W, C }, { .95f, .62f * W, STEEL * 1.2f }, { 1.5f, .3f * W, STEEL }, { 1.9f, .75f * W, STEEL * 1.2f }, { 2.5f, .75f * W, STEEL * 1.25f }, { 2.9f, .3f * W, STEEL }, { 2.95f, 0, STEEL } }, y.n(30, 10));
        for (int i = 0; i < y.n(16, 6); i++) { const vec3 d = round_(i * 2 * PI / y.n(16, 6)) * (.62f * W); hose(m, { V(fx, 1.95f, .55f) + d, V(fx, 1.42f, .55f) + d }, { .028f }, y.n(6, 3), STEEL * 1.3f); if (fine) bottle(y, V(fx, .98f, .55f) + d, .30f, B, B); }
        piped(y, { V(fx, 2.9f, .55f), V(fx, 3.3f, .55f), V(fx, 3.3f, 1.7f), V(fx, 0, 1.7f) }, .07f, STEEL * 1.2f);
        const float cx = L * .22f; // the one that puts caps on, and the one with the labels
        slab(y, cx - .45f, cx + .45f, 1.45f, 2.2f, -.4f, .5f, A), slab(y, cx - .4f, cx + .4f, 0, 1.45f, .25f, .5f, A * .9f), turned(m, V(cx, 2.2f, 0), UP, { { 0, .1f, STEEL }, { .3f, .38f, STEEL }, { .45f, .38f, STEEL }, { .44f, 0, HAZARD } }, y.n(16, 7));
        slab(y, L * .38f - .3f, L * .38f + .3f, .5f, 1.9f, .2f, .7f, A), turned(m, V(L * .38f, 1.5f, -.02f), UP, { { -.12f, 0, WHITISH }, { -.12f, .22f, WHITISH }, { .12f, .22f, WHITISH }, { .12f, 0, CARD } }, y.n(18, 7));
        screenAt(y, V(cx, 1.85f, -.42f), -EZ, .4f, .28f, V(.5f, .9f, 1));
    } else if (what == FA_RACK) {
        const int bays = tmax(1, tmin(many, 10)), lv = 4;
        const float w = 2.7f * W, h = 1.75f;
        for (int i = 0; i <= bays; i++) {
            const float x = (i - bays * .5f) * w;
            for (int g = -1; g <= 1; g += 2) slab(y, x - .05f, x + .05f, 0, lv * h + .3f, g * .5f - .04f, g * .5f + .04f, B);
            if (fine) for (int j = 0; j < lv * 2; j++) bar(m, V(x, .1f + j * h * .5f, j % 2 ? .5f : -.5f), V(x, .1f + (j + 1) * h * .5f, j % 2 ? -.5f : .5f), .02f, 3, B * .9f);
        }
        for (int l = 0; l < lv; l++)
            for (int i = 0; i < bays; i++) {
                const float x = (i - (bays - 1) * .5f) * w, y0 = l * h;
                if (l) for (int g = -1; g <= 1; g += 2) slab(y, x - w * .5f, x + w * .5f, y0 - .12f, y0, g * .5f - .03f, g * .5f + .03f, A);
                for (int g = -1; g <= 1; g += 2) {
                    const int id = l * 50 + i * 2 + (g > 0);
                    if (S(id, 1) < .14f) continue;
                    const vec3 o = V(x + g * w * .24f, y0, 0);
                    palletAt(y, o, .52f);
                    const float t = S(id, 2);
                    if (t < .55f) { const int n = fine ? 2 : 1; for (int a = 0; a < n; a++) for (int b = 0; b < n; b++) for (int c = 0; c < (fine ? 2 : 1); c++) if (c == 0 || !fine || S(id * 9 + a * 2 + b, 3) > .25f) boxAt(y, o + V((a - (n - 1) * .5f) * .48f, .13f + c * .45f, (b - (n - 1) * .5f) * .46f), fine ? .225f : .46f, fine ? .44f : .85f, 0, CARD * (.85f + .25f * S(id * 9 + a * 2 + b, 4))); }
                    else if (t < .8f) slab(y, o.x - .46f, o.x + .46f, .13f + y0, y0 + 1.05f, -.46f, .46f, paintOf(id, sd, y));
                    else for (int a = 0; a < 4; a++) turned(m, o + V(a & 1 ? .23f : -.23f, .13f, a & 2 ? .23f : -.23f), UP, { { 0, .21f, paintOf(id, sd, y) }, { .75f, .21f, paintOf(id, sd, y) }, { .75f, 0, STEEL } }, y.n(12, 5));
                }
            }
    } else if (what == FA_COILS) {
        const int k = tmin(many, 15);
        int base = 1;
        while (base * (base + 1) / 2 < k) base++;
        int i = 0;
        for (int row = 0; row < base && i < k; row++)
            for (int j = 0; j < base - row && i < k; j++, i++) {
                const float R = .9f, w = .75f * W + .1f * S(i, 1);
                const vec3 c = V((j - (base - row - 1) * .5f) * R * 2.03f, R + row * R * 1.76f, (S(i, 2) - .5f) * .15f), col = S(i, 3) < .7f ? A : B;
                const int laps = y.n(9, 2);
                std::vector<Turn> p = { { -w, R * .42f, col * .45f } };
                for (int e = 0; e <= laps; e++) { const float t = lerpf(.42f, 1, e / (float)laps); p.push_back({ -w - .012f * (e % 2), R * t, col * (e % 2 ? 1.08f : .80f) }); }
                p.push_back({ w, R, col });
                for (int e = laps; e >= 0; e--) p.push_back({ w + .012f * (e % 2), R * lerpf(.42f, 1, e / (float)laps), col * (e % 2 ? 1.08f : .80f) });
                p.push_back({ -w, R * .42f, col * .4f });
                turned(m, c, EZ, p, y.n(34, 11));
                for (int g = -1; g <= 1; g += 2) turned(m, c + EZ * (g * w * .5f), EZ, { { -.03f, R * 1.006f, INKY * 1.5f }, { .03f, R * 1.006f, INKY * 1.5f } }, y.n(34, 11));
            }
        for (int g = 0; g <= base; g++) slab(y, (g - base * .5f) * 1.827f - .09f, (g - base * .5f) * 1.827f + .09f, 0, .16f, -.7f * W, .7f * W, PINE * .7f);
    } else if (what == FA_GEARS) {
        const int k = tmax(2, tmin(many, 9));
        vec3 c = V(0, 0, 0);
        std::vector<vec3> axles;
        float R0 = 0, way = .5f, turn = 0;
        int t0 = 0;
        for (int i = 0; i < k; i++) { // each one drives the next
            const int teeth = 12 + (int)(S(i, 1) * 5) * 5;
            const float R = teeth * .055f;
            if (i) {
                way = (i % 2 ? .3f : -1.0f) + 1.3f * S(i, 2);
                const vec3 d = EX * cosf(way) + UP * sinf(way);
                const Axes f = axes(-EZ);
                const float at0 = atan2f(dot(d, f.y), dot(d, f.x)), at1 = at0 + PI; // where they touch: a tooth of one, a gap of the other
                const float ph = (at0 - turn) / (2 * PI / t0), fr = ph - floorf(ph);
                c = c + d * (R0 + R);
                turn = at1 + (fr + .5f) * (2 * PI / teeth);
            }
            cogAt(y, c, -EZ, R, .16f * W, fine ? teeth : tmax(8, teeth / 2), turn, i % 3 == 0 ? A : i % 3 == 1 ? B : C);
            hose(m, { c - EZ * (.3f * W), c + EZ * (.55f * W) }, { .10f }, y.n(12, 5), STEEL * 1.2f);
            axles.push_back(c);
            R0 = R, t0 = teeth;
        }
        float lo = 1e9f, x0 = 1e9f, x1 = -1e9f;
        for (const Vtx& t : m.v) lo = tmin(lo, t.p[1]), x0 = tmin(x0, t.p[0]), x1 = tmax(x1, t.p[0]);
        slab(y, x0, x1, lo - .25f, lo - .10f, -.5f * W, .9f * W, STEEL * .5f);
        for (const vec3& a : axles) slab(y, a.x - .09f, a.x + .09f, lo - .10f, a.y + .10f, .42f * W, .54f * W, STEEL * .6f), turned(m, V(a.x, a.y, .36f * W), EZ, { { 0, .2f, STEEL }, { .24f * W, .2f, STEEL }, { .24f * W, 0, STEEL } }, y.n(14, 6)); // what holds the axles
    } else if (what == FA_BENCH) {
        const float X = 1.1f * W;
        slab(y, -X, X, .84f, .92f, -.38f, .38f, PINE), slab(y, -X * .95f, X * .95f, .25f, .29f, -.32f, .32f, PINE * .8f);
        for (int i = 0; i < 4; i++) slab(y, (i & 1 ? 1 : -1) * X * .92f - .045f, (i & 1 ? 1 : -1) * X * .92f + .045f, 0, .84f, (i & 2 ? 1 : -1) * .3f - .045f, (i & 2 ? 1 : -1) * .3f + .045f, A);
        slab(y, X * .30f, X * .86f, .42f, .84f, -.35f, .3f, A);
        for (int j = 0; j < 3; j++) slab(y, X * .33f, X * .83f, .44f + .135f * j, .555f + .135f * j, -.37f, -.35f, A * 1.1f), slab(y, X * .53f, X * .63f, .49f + .135f * j, .51f + .135f * j, -.395f, -.37f, STEEL);
        slab(y, -X, X, .92f, 1.75f, .35f, .38f, B); // the board where everything has its place
        for (int i = 0; i < 9; i++) {
            const vec3 o = V(-X * .85f + i * X * .21f, 1.62f, .335f);
            if (i % 3 == 0) hose(m, { o, o - UP * .26f }, { .013f }, y.n(5, 3), OAKEN), slab(y, o.x - .06f, o.x + .06f, 1.58f, 1.63f, .31f, .35f, STEEL);
            else if (i % 3 == 1) hose(m, { o, o - UP * .14f }, { .007f }, y.n(5, 3), STEEL * 1.3f), hose(m, { o - UP * .14f, o - UP * .26f }, { .018f }, y.n(6, 3), i % 2 ? RED : HAZARD);
            else slab(y, o.x - .015f, o.x + .015f, 1.36f, 1.60f, .325f, .345f, STEEL * 1.2f), donut(m, o, EX, UP, .035f, .012f, y.n(10, 5), y.n(5, 3), [&](vec3) { return STEEL * 1.2f; });
        }
        const vec3 o = V(-X * .62f, .92f, -.26f); // a vise
        slab(y, o.x - .07f, o.x + .07f, .92f, 1.02f, -.32f, -.14f, C), slab(y, o.x - .09f, o.x + .09f, 1.0f, 1.11f, -.26f, -.20f, C), slab(y, o.x - .09f, o.x + .09f, 1.0f, 1.11f, -.42f, -.36f, C);
        hose(m, { V(o.x, 1.03f, -.20f), V(o.x, 1.03f, -.52f) }, { .018f }, y.n(7, 4), STEEL * 1.2f), bar(m, V(o.x - .09f, 1.03f, -.51f), V(o.x + .09f, 1.03f, -.51f), .008f, y.n(5, 3), STEEL);
        for (int i = 0; i < tmin(many, 9); i++) { const float x = lerpf(-X * .3f, X * .9f, S(i, 5)), z = lerpf(-.28f, .2f, S(i, 6)); if (i % 3 == 0) boxAt(y, V(x, .92f, z), .10f, .10f, S(i, 7) * 3, paintOf(i, sd, y)); else if (i % 3 == 1) cogAt(y, V(x, .945f, z), UP, .075f, .018f, 10, 0, STEEL); else hose(m, { V(x, .94f, z), V(x + .2f, .94f, z + .1f) }, { .016f, .008f }, y.n(6, 3), RED); }
        hose(m, { V(X * .8f, .92f, .2f), V(X * .86f, 1.3f, .16f), V(X * .6f, 1.5f, -.05f) }, { .012f }, y.n(5, 3), INKY), turned(m, V(X * .62f, 1.50f, -.03f), norm(V(-.3f, -1, -.2f)), { { 0, .03f, RED }, { .10f, .09f, RED }, { .09f, 0, V(1, .95f, .8f) } }, y.n(12, 6));
    } else if (what == FA_SAW) {
        slab(y, -.42f * W, .42f * W, 0, .12f, -.35f, .35f, C), slab(y, -.38f * W, .10f, .12f, .92f, -.22f, .22f, A);
        slab(y, -.62f * W, .42f * W, .92f, .97f, -.42f, .42f, STEEL * 1.1f);
        slab(y, -.40f * W, -.24f * W, .97f, 1.9f, -.10f, .10f, A);
        for (float h : { .55f, 1.78f }) turned(m, V(0, h, -.13f), EZ, { { 0, 0, A }, { 0, .32f, A }, { .22f, .32f, A * .9f }, { .22f, 0, A } }, y.n(28, 10)), turned(m, V(0, h, -.14f), -EZ, { { 0, .10f, B }, { .02f, .10f, B }, { .02f, 0, B } }, y.n(14, 6));
        slab(y, .295f, .305f, .97f, 1.55f, -.02f, .015f, V(.85f, .87f, .90f)), slab(y, .25f, .33f, 1.35f, 1.6f, -.05f, .05f, C);
        slab(y, .02f, .29f, .97f, 1.10f, -.30f, .26f, PINE), slab(y, .31f, .40f, .97f, 1.10f, -.30f, .26f, PINE * 1.05f);
        net(m, y.n(16, 7), 2, true, UP, [&](float u, float t) { return V(.35f, .13f + .08f * t, -.1f) + round_(u * 2 * PI) * ((1 - t) * .18f); }, [&](float, float, vec3, vec3) { return PINE * 1.2f; });
        slab(y, -.40f * W, -.26f * W, 1.2f, 1.45f, -.13f, -.10f, INKY), glim(y, V(-.33f * W, 1.38f, -.14f), .02f, V(.3f, 1, .4f)), glim(y, V(-.33f * W, 1.28f, -.14f), .025f, V(1, .2f, .1f));
    } else if (what == FA_PRINT3) {
        const float X = .30f * W, H = .62f;
        slab(y, -X - .05f, X + .05f, 0, .10f, -.35f, .35f, A), slab(y, -X - .05f, X + .05f, H + .02f, H + .08f, -.35f, .35f, A);
        for (int i = 0; i < 4; i++) slab(y, (i & 1 ? 1 : -1) * (X + .02f) - .025f, (i & 1 ? 1 : -1) * (X + .02f) + .025f, .1f, H + .02f, (i & 2 ? 1 : -1) * .32f - .025f, (i & 2 ? 1 : -1) * .32f + .025f, A * .9f);
        slab(y, -X * .85f, X * .85f, .13f, .15f, -.24f, .24f, INKY * 1.6f);
        const float R = .13f, top = .30f; // what it is printing is not finished
        net(m, y.n(48, 14), y.n(22, 7), true, BODY, [&](float u, float t) { const float a = u * 2 * PI; return round_(a) * (R * (.55f + .40f * sinf(t * 2.6f + .4f)) * (1 + .13f * cosf(a * 6 + t * 5))) + UP * (.15f + (top - .15f) * t); }, [&](float, float t, vec3, vec3) { return B * ((int)(t * 22) % 2 ? 1.05f : .88f); });
        turned(m, V(0, .15f, 0), UP, { { top - .151f, R * .5f, B * .9f }, { top - .15f, 0, B * .7f } }, y.n(20, 8));
        slab(y, -X, X, top + .10f, top + .125f, -.02f, .02f, STEEL * 1.2f), slab(y, -.05f, .05f, top + .05f, top + .17f, -.06f, .04f, INKY * 2), turned(m, V(.03f, top + .055f, 0), -UP, { { 0, .018f, V(.82f, .62f, .30f) }, { .045f, .004f, V(.82f, .62f, .30f) } }, y.n(9, 5));
        for (int g = -1; g <= 1; g += 2) slab(y, g * X - .015f, g * X + .015f, top + .09f, top + .135f, -.30f, .30f, STEEL);
        for (int i = 0; i < 2; i++) turned(m, V((i - .5f) * .24f, H + .20f, .1f), EX, { { -.05f, 0, INKY }, { -.05f, .12f, INKY }, { -.04f, .12f, INKY }, { -.04f, .10f, i ? C : B }, { .04f, .10f, i ? C : B }, { .04f, .12f, INKY }, { .05f, .12f, INKY }, { .05f, 0, INKY } }, y.n(22, 8));
        hose(m, curve({ V(-.12f, H + .30f, .1f), V(-.05f, H + .42f, 0), V(.06f, H + .1f, -.02f), V(.02f, top + .17f, 0) }, y.n(6, 2)), { .008f }, y.n(5, 3), B, false);
        screenAt(y, V(X * .5f, .055f, -.36f), -EZ, .13f, .06f, V(.5f, .9f, 1));
    } else if (what == FA_PALLET) {
        const int layers = tmax(1, tmin(many, 8));
        palletAt(y, V(0, 0, 0), .6f * W);
        const float a = .19f * W;
        for (int l = 0; l < layers; l++)
            for (int i = 0; i < 9; i++) {
                if (l == layers - 1 && S(i, 1) < .35f && layers > 1) continue;
                boxAt(y, V((i % 3 - 1) * a * 2.03f + (l % 2 ? .01f : 0), .145f * W + l * .30f, (i / 3 - 1) * a * 1.95f), a, .295f, l % 2 ? 0 : 0.0f + (l == layers - 1 ? .12f * (S(i, 2) - .5f) : 0), A * (.86f + .22f * S(i, l + 3)));
            }
        if (fine) for (int g = -1; g <= 1; g += 2) for (int e = 0; e < 2; e++) { const float H = .145f * W + tmax(1, layers - 1) * .30f, w = a * 3.07f; slab(y, g * a * 1.4f - .012f, g * a * 1.4f + .012f, .13f, H, e ? w * .955f : -w * .965f, e ? w * .965f : -w * .955f, B); }
    } else if (what == FA_KILN) {
        const float L = 34, R = 1.7f * W, drop = .045f;
        const vec3 a = V(-L * .5f, 5.2f + L * drop, 0), b = V(L * .5f, 5.2f, 0), d = norm(b - a);
        std::vector<Turn> p = { { 0, 0, INKY }, { 0, R, A * .8f } };
        for (int i = 1; i < 12; i++) p.push_back({ L * i / 12, R, mix(A, i > 7 ? V(.52f, .26f, .16f) : A * .9f, .4f * (i % 2)) });
        p.push_back({ L, R, A }), p.push_back({ L, 0, INKY });
        turned(m, a, d, p, y.n(30, 10));
        for (int i = 0; i < 3; i++) { // it lies on rollers and turns
            const float t = .16f + .34f * i;
            const vec3 c = mix(a, b, t);
            turned(m, c - d * .35f, d, { { 0, R, STEEL }, { 0, R * 1.13f, STEEL }, { .7f, R * 1.13f, STEEL }, { .7f, R, STEEL } }, y.n(30, 10));
            slab(y, c.x - 1.3f, c.x + 1.3f, 0, c.y - R * 1.35f - .25f, -R * 1.2f, R * 1.2f, CONCRETE);
            for (int g = -1; g <= 1; g += 2) turned(m, V(c.x, c.y - R * 1.10f - .12f, g * R * .72f) - d * .5f, d, { { 0, 0, C }, { 0, .42f, C }, { 1.0f, .42f, C }, { 1.0f, 0, C } }, y.n(14, 6));
        }
        cogAt(y, mix(a, b, .40f), d, R * 1.28f, .18f, y.n(48, 16), 0, C);
        slab(y, a.x - 3, a.x + 1.0f, 0, a.y + R + 5, -R * 1.4f, R * 1.4f, B), slab(y, b.x - .6f, b.x + 3.4f, 0, b.y + R * 1.3f, -R * 1.4f, R * 1.4f, B);
        for (int i = 0; i < tmin(many, 5); i++) { const vec3 c = V(a.x - 1, a.y + R + 5 + i * 4.2f, 0); turned(m, c, UP, { { 0, .5f, C }, { 1.2f, 1.6f, A }, { 3.0f, 1.6f, A }, { 3.6f, .6f, A }, { 4.2f, .6f, A } }, y.n(20, 8)); walkway(y, c + UP * .1f, .4f, 2.5f, C, HAZARD); }
        for (int i = 0; i < 4; i++) slab(y, a.x - 1 + (i & 1 ? 2.2f : -2.2f) - .12f, a.x - 1 + (i & 1 ? 2.2f : -2.2f) + .12f, a.y + R + 5, a.y + R + 5 + tmin(many, 5) * 4.2f, (i & 2 ? 2.2f : -2.2f) - .12f, (i & 2 ? 2.2f : -2.2f) + .12f, C);
        m.glow = y.lit;
        turned(m, b + V(3.41f, 0, 0), EX, { { 0, R * .5f, y.lit ? HOT : INKY }, { .02f, 0, y.lit ? V(1, .8f, .4f) : INKY } }, y.n(18, 7));
        m.glow = false;
    } else { // who watches it all
        const int k = tmin(many, 6);
        for (int i = 0; i < k; i++) {
            const float ang = (i - (k - 1) * .5f) * .42f;
            const vec3 f = V(-sinf(ang), 0, -cosf(ang)), s = norm(cross(f, UP)), o = f * -2.4f * W;
            const vec3 c = V(o.x, 0, o.z) + V(0, 0, 0);
            brick(m, c + UP * .38f, s * .5f, UP * .38f, f * .28f, A * .85f);
            const vec3 n = norm(UP * .85f + f * .5f), t = cross(s, n);
            brick(m, c + UP * .84f + f * .12f, s * .52f, n * .04f, t * .40f, A);
            for (int j = 0; j < y.n(26, 6); j++) {
                const vec3 p = c + UP * .84f + f * .12f + n * .045f + s * ((j % 7 - 3) * .13f) + t * ((j / 7 - 1.5f) * .16f);
                m.glow = y.lit && S(j, i) < .4f;
                brick(m, p, s * .03f, n * .015f, t * .025f, S(j, i + 9) < .3f ? RED : S(j, i + 9) < .6f ? HAZARD : S(j, i + 9) < .8f ? V(.3f, .85f, .4f) : WHITISH);
                m.glow = false;
            }
            brick(m, c + UP * 1.42f - f * .30f, s * .54f, UP * .46f, f * .10f, A * .92f);
            screenAt(y, c + UP * 1.45f - f * .17f, f, .8f, .55f, i % 2 ? V(.45f, .85f, 1) : V(.5f, 1, .6f));
        }
        const vec3 c = V(0, 0, -.35f); // a chair
        for (int i = 0; i < 5; i++) hose(m, { c + UP * .10f, c + round_(i * 1.2566f) * .30f + UP * .05f }, { .025f }, y.n(5, 3), INKY * 1.6f);
        hose(m, { c + UP * .1f, c + UP * .46f }, { .03f }, y.n(8, 4), STEEL), pillow(m, c + UP * .50f, EX * .26f, UP * .05f, EZ * .25f, .5f, y.n(14, 7), y.n(8, 4), B), pillow(m, c + V(0, .88f, -.27f), EX * .24f, UP * .30f, EZ * .05f, .5f, y.n(14, 7), y.n(8, 4), B);
    }
    wear(m, v[SF_WORN], sd, V(.22f, .18f, .14f));
    landed(m, out, v[SF_SIZE], sd);
}

// ---- where people live
static void windowAt(Yard& y, vec3 c, vec3 o, float w, float h, vec3 frame, int cross_ = 1, bool sill = true) { // looks along o
    const vec3 s = norm(cross(UP, o));
    brick(y.m, c, s * (w * .5f + .07f), UP * (h * .5f + .07f), o * .035f, frame);
    const bool on = y.lit && y.r() < .6f;
    y.m.glow = on;
    const vec3 p = c + o * .04f, a = s * (w * .5f), b = UP * (h * .5f);
    y.m.quad(p - a - b, p + a - b, p + a + b, p - a + b, on ? GLOWARM * .95f : V(.20f, .28f, .34f), o);
    y.m.glow = false;
    if (!y.fine) return;
    if (!on) y.m.quad(p + o * .002f - a * .9f + b * .1f, p + o * .002f - a * .2f + b * .1f, p + o * .002f + a * .5f + b * .95f, p + o * .002f - a * .3f + b * .95f, V(.42f, .54f, .62f), o);
    for (int i = 1; i <= cross_; i++) brick(y.m, p + s * (w * (i / (cross_ + 1.0f) - .5f)), s * .022f, b, o * .018f, frame);
    brick(y.m, p + UP * (h * .08f), a, UP * .022f, o * .018f, frame);
    if (sill) brick(y.m, c - UP * (h * .5f + .10f) + o * .07f, s * (w * .5f + .13f), UP * .035f, o * .10f, frame * .9f);
}
static void doorAt(Yard& y, vec3 c, vec3 o, float w, float h, vec3 col, vec3 frame) { // c: on the ground
    const vec3 s = norm(cross(UP, o));
    brick(y.m, c + UP * (h * .5f + .04f), s * (w * .5f + .08f), UP * (h * .5f + .04f), o * .04f, frame);
    brick(y.m, c + UP * (h * .5f), s * (w * .5f), UP * (h * .5f), o * .06f, col);
    if (!y.fine) return;
    for (int i = 0; i < 4; i++) brick(y.m, c + s * ((i & 1 ? 1 : -1) * w * .22f) + UP * (h * (i & 2 ? .70f : .28f)), s * (w * .15f), UP * (h * .16f), o * .072f, col * .86f);
    orb(y.m, c + s * (w * .38f) + UP * (h * .46f) + o * .10f, .035f, 8, 6, [&](vec3) { return V(.82f, .66f, .30f); });
}
static void gableRoof(Yard& y, float x0, float x1, float z0, float z1, float h, float rise, float over, vec3 roof, vec3 wall, bool alongX) { // over the box of a house
    const vec3 L = alongX ? EX : EZ, S_ = alongX ? EZ : EX;
    const float l0 = alongX ? x0 : z0, l1 = alongX ? x1 : z1, s0 = alongX ? z0 : x0, s1 = alongX ? z1 : x1, mid = (s0 + s1) * .5f, half = (s1 - s0) * .5f, k = rise / half, thin = clampf(half / 2.2f, .22f, 1);
    for (int g = 0; g < 2; g++) y.m.tri(L * (g ? l1 : l0) + S_ * s0 + UP * h, L * (g ? l1 : l0) + S_ * s1 + UP * h, L * (g ? l1 : l0) + S_ * mid + UP * (h + rise), wall, L * (g ? 1.0f : -1.0f));
    for (int g = -1; g <= 1; g += 2) {
        const vec3 top = S_ * mid + UP * (h + rise + .10f * thin), low = S_ * (mid + g * (half + over)) + UP * (h - over * k + .10f * thin), a = L * (l0 - over), b = L * (l1 + over), n = norm(cross(L, low - top)), o = n.y > 0 ? n : -n;
        const int rows = y.n(9, 1);
        for (int i = 0; i < rows; i++) { // rows of shingles, each one over the next
            const vec3 p = mix(top, low, i / (float)rows), e0 = mix(top, low, (i + 1.0f) / rows), e = e0 + o * (y.fine ? .05f * thin : 0);
            if (y.fine) y.m.quad(a + e0, b + e0, b + e, a + e, roof * .55f, S_ * (float)g);
            const int bits = y.n(7, 1);
            for (int j = 0; j < bits; j++) y.m.quad(mix(a, b, j / (float)bits) + p, mix(a, b, (j + 1.0f) / bits) + p, mix(a, b, (j + 1.0f) / bits) + e, mix(a, b, j / (float)bits) + e, roof * (.86f + .22f * spot(i * 7 + j, g + 2, 3, 11)), o);
        }
        const vec3 in = o * (.12f * thin), up = o * (.05f * thin);
        y.m.quad(a + top - in, b + top - in, b + low - in, a + low - in, wall * .7f, -o);
        y.m.quad(a + low - in, b + low - in, b + low + up, a + low + up, WHITISH * .9f, S_ * (float)g);
        for (int e = 0; e < 2; e++) { const vec3 c = (e ? b : a) + L * (e ? .012f : -.012f); y.m.quad(c + top - in, c + low - in, c + low + up, c + top + up, WHITISH * .9f, L * (e ? 1.0f : -1.0f)); }
    }
}
static void siding(Yard& y, float x0, float x1, float h0, float h1, float z0, float z1, vec3 col) { // boards one over the other, all round
    if (!y.fine) return;
    const int n = tmax(5, tmin(26, (int)((h1 - h0) / .2f)));
    for (int i = 0; i < n; i++) {
        const float a = lerpf(h0, h1, i / (float)n), t = tmin(.03f, (h1 - h0) / n * .16f);
        const vec3 c = col * (.97f + .05f * spot(i, 3, 5, 9));
        y.m.quad(V(x0, a, z0 - t), V(x1, a, z0 - t), V(x1, a + (h1 - h0) / n, z0 - .004f), V(x0, a + (h1 - h0) / n, z0 - .004f), c, -EZ), y.m.quad(V(x0, a, z1 + t), V(x1, a, z1 + t), V(x1, a + (h1 - h0) / n, z1 + .004f), V(x0, a + (h1 - h0) / n, z1 + .004f), c, EZ);
        y.m.quad(V(x0 - t, a, z0), V(x0 - t, a, z1), V(x0 - .004f, a + (h1 - h0) / n, z1), V(x0 - .004f, a + (h1 - h0) / n, z0), c, -EX), y.m.quad(V(x1 + t, a, z0), V(x1 + t, a, z1), V(x1 + .004f, a + (h1 - h0) / n, z1), V(x1 + .004f, a + (h1 - h0) / n, z0), c, EX);
    }
}
static void cushion(Yard& y, vec3 c, float x, float h, float z, vec3 col, float e = .45f) { pillow(y.m, c, EX * x, UP * h, EZ * z, e, y.n(16, 7), y.n(9, 4), col); }
static void chairAt(Yard& y, vec3 o, float yaw, vec3 col) {
    const vec3 f = round_(yaw), t = V(-f.z, 0, f.x);
    brick(y.m, o + UP * .45f, f * .21f, UP * .025f, t * .21f, col);
    for (int i = 0; i < 4; i++) { const vec3 p = o + f * (i & 1 ? .18f : -.18f) + t * (i & 2 ? .18f : -.18f); brick(y.m, p + UP * (i & 1 ? .22f : .46f), f * .02f, UP * (i & 1 ? .22f : .46f), t * .02f, col * .85f); }
    for (int j = 0; j < y.n(3, 1); j++) brick(y.m, o - f * .18f + UP * (y.fine ? .62f + .13f * j : .75f), f * .012f, UP * (y.fine ? .04f : .16f), t * .18f, col * .95f);
}
static const char* const HOMES[] = { "suburban house", "row houses", "modern villa", "flats with balconies", "trailer home", "garden shed", "picket fence", "mailbox", "trash cans", "swing set", "trampoline", "barbecue", "garden table", "clothesline", "hot tub", "air conditioners", "basketball hoop", "dog house", "street lamp", "fire hydrant", "sofa", "bed", "kitchen", "bathroom", "table and chairs", "washing machine", "bookshelf" };
enum { HO_HOUSE, HO_ROW, HO_VILLA, HO_FLATS, HO_TRAILER, HO_SHED, HO_FENCE, HO_MAIL, HO_BINS, HO_SWING, HO_TRAMP, HO_GRILL, HO_PATIO, HO_LINE, HO_TUB, HO_AC, HO_HOOP, HO_DOG, HO_LAMP, HO_HYDRANT, HO_SOFA, HO_BED, HO_KITCHEN, HO_BATH, HO_TABLE, HO_WASH, HO_BOOKS };
static const Knob HOME[] = {
    { "what", 0, 26, 1, 0, HOMES },
    { "size, m", .3f, 150, .1f, 0, 0 },
    { "how many", 1, 20, 1, 0, 0 },
    { "width", .5f, 2, .01f, 0, 0 },
    { "details", 0, 2, .01f, "looks", 0 },
    { "worn", 0, 1, .01f, 0, 0 },
    { "lights", 0, 1, 1, 0, NOYES },
};
static void home(const Made& q, Mold& out, bool fine) {
    const float* v = q.v;
    const int what = (int)v[SF_WHAT], many = (int)v[SF_MANY];
    const float W = v[SF_WIDE];
    const u32 sd = q.seed;
    Mold m;
    m.keep = out.keep;
    Rng r(sd, 131);
    Yard y = { m, r, fine, v[SF_LIT] > .5f, v[SF_BUSY], q.c[0], q.c[1], q.c[2] };
    const vec3 A = y.A, B = y.B, C = y.C, LEAF = V(.30f, .50f, .20f), BRASS = V(.82f, .66f, .30f), CHROME = V(.80f, .82f, .85f), WOODY = V(.50f, .35f, .22f);
    auto S = [&](int i, int j) { return spot(i, j, 9, sd); };
    if (what == HO_HOUSE) {
        const float X = 5.6f * W, Z = 4.2f, H = many > 1 ? 5.6f : 3.0f;
        slab(y, -X - .1f, X + .1f, 0, .4f, -Z - .1f, Z + .1f, CONCRETE), slab(y, -X, X, .4f, H + .3f, -Z, Z, A), siding(y, -X, X, .4f, H + .3f, -Z, Z, A);
        gableRoof(y, -X, X, -Z, Z, H + .3f, 2.3f, .5f, B, A * .97f, true);
        const float gx = X + 3.0f; // the garage, and a gable over the porch
        slab(y, X, X + 6, 0, 2.9f, -Z - 1, Z - 1.6f, A), siding(y, X, X + 6, .2f, 2.9f, -Z - 1, Z - 1.6f, A), gableRoof(y, X, X + 6, -Z - 1, Z - 1.6f, 2.9f, 1.7f, .4f, B, A * .97f, false);
        slab(y, gx - 2.4f, gx + 2.4f, 0, 2.3f, -Z - 1.06f, -Z - 1, C);
        for (int j = 0; j < y.n(4, 0); j++) for (int i = 0; i < 4; i++) slab(y, gx - 2.2f + i * 1.12f, gx - 1.24f + i * 1.12f, .10f + j * .55f, .55f + j * .55f, -Z - 1.10f, -Z - 1.05f, C * .92f);
        slab(y, gx - 2.7f, gx + 2.7f, -.02f, .03f, -Z - 7, -Z - 1, CONCRETE * 1.05f); // the drive
        const float dx = -X * .15f;
        slab(y, dx - 1.9f, dx + 1.9f, 0, .35f, -Z - 1.8f, -Z, CONCRETE), slab(y, dx - .8f, dx + .8f, 0, .18f, -Z - 2.2f, -Z - 1.8f, CONCRETE);
        gableRoof(y, dx - 1.9f, dx + 1.9f, -Z - 1.8f, -Z + 1, 2.9f, 1.1f, .25f, B, WHITISH, false);
        for (int g = -1; g <= 1; g += 2) hose(m, { V(dx + g * 1.7f, .35f, -Z - 1.6f), V(dx + g * 1.7f, 2.95f, -Z - 1.6f) }, { .10f }, y.n(10, 5), WHITISH);
        doorAt(y, V(dx, .38f, -Z), -EZ, .95f, 2.1f, C, WHITISH), glim(y, V(dx + .8f, 2.0f, -Z - .15f), .09f, GLOWARM);
        for (int l = 0; l < (many > 1 ? 2 : 1); l++) {
            for (float x : { -.80f, -.50f, .42f, .74f }) windowAt(y, V(X * x, 1.7f + 2.65f * l, -Z), -EZ, .95f, 1.25f, WHITISH);
            if (l) windowAt(y, V(dx, 4.35f, -Z), -EZ, .95f, 1.25f, WHITISH);
            for (float x : { -.75f, -.25f, .3f, .75f }) windowAt(y, V(X * x, 1.7f + 2.65f * l, Z), EZ, 1.1f, 1.25f, WHITISH);
            for (float z : { -.5f, .45f }) windowAt(y, V(-X, 1.7f + 2.65f * l, Z * z), -EX, .95f, 1.25f, WHITISH);
            if (fine) for (float x : { -.80f, -.50f, .42f, .74f }) for (int g = -1; g <= 1; g += 2) slab(y, X * x + g * .72f - .17f, X * x + g * .72f + .17f, 1.05f + 2.65f * l, 2.35f + 2.65f * l, -Z - .07f, -Z, C);
        }
        slab(y, -X * .62f, -X * .62f + .9f, H, H + 3.3f, .7f, 1.5f, V(.55f, .30f, .24f)), slab(y, -X * .62f - .06f, -X * .62f + .96f, H + 3.3f, H + 3.45f, .64f, 1.56f, CONCRETE);
        for (int i = 0; i < (int)(7 * y.busy); i++) { const float x = lerpf(-X * .95f, -X * .05f - 2.2f, S(i, 3)); if (fabsf(x - dx) > 2.1f) shrub(y, V(x, 0, -Z - .75f), .9f + .5f * S(i, 4), mix(LEAF, V(.55f, .62f, .25f), S(i, 5) * .6f)); }
        shrub(y, V(X - .5f, 0, -Z - .7f), 1.0f, LEAF);
    } else if (what == HO_ROW) {
        const int k = tmin(many, 9);
        const float w = 5.0f * W, Z = 4.5f;
        for (int i = 0; i < k; i++) {
            const float x0 = (i - k * .5f) * w, x1 = x0 + w, h = 6.4f + .5f * (int)(S(i, 1) * 3), cx = (x0 + x1) * .5f;
            const vec3 col = S(i, 2) < .4f ? A : S(i, 2) < .7f ? mix(A, B, .5f) : mix(A, WHITISH, .6f), dc = paintOf(i, sd, y);
            slab(y, x0, x1, 0, h, -Z, Z, col);
            gableRoof(y, x0 + .02f, x1 - .02f, -Z, Z, h, 2.4f, .02f, B, col, true);
            slab(y, x0, x1, h - .15f, h + .1f, -Z - .18f, -Z, WHITISH * .92f);
            const float side = i % 2 ? 1.0f : -1.0f;
            doorAt(y, V(cx + side * w * .27f, .45f, -Z), -EZ, .9f, 2.15f, dc, WHITISH);
            for (int s = 0; s < 3; s++) slab(y, cx + side * w * .27f - .6f, cx + side * w * .27f + .6f, 0, .15f * (s + 1), -Z - 1.1f + .33f * s, -Z, CONCRETE);
            slab(y, cx - side * w * .16f - 1.0f, cx - side * w * .16f + 1.0f, .2f, 3.0f, -Z - .65f, -Z, col * .95f); // a bay window
            windowAt(y, V(cx - side * w * .16f, 1.75f, -Z - .65f), -EZ, 1.6f, 1.5f, WHITISH, 2);
            m.quad(V(cx - side * w * .16f - 1.1f, 3.0f, -Z - .75f), V(cx - side * w * .16f + 1.1f, 3.0f, -Z - .75f), V(cx - side * w * .16f + 1.1f, 3.6f, -Z), V(cx - side * w * .16f - 1.1f, 3.6f, -Z), B, UP - EZ);
            for (float x : { -.24f, .24f }) windowAt(y, V(cx + x * w, 4.8f, -Z), -EZ, .95f, 1.45f, WHITISH);
            for (float x : { -.24f, .24f }) for (float hh : { 1.9f, 4.8f }) windowAt(y, V(cx + x * w, hh, Z), EZ, .95f, 1.35f, WHITISH);
            slab(y, x1 - .45f, x1 + .45f, h + 1.4f, h + 3.5f, -.5f, .5f, V(.55f, .30f, .24f));
            for (int c = 0; c < 3; c++) turned(m, V(x1 - .28f + .28f * c, h + 3.5f, 0), UP, { { 0, .10f, V(.70f, .38f, .26f) }, { .4f, .08f, V(.70f, .38f, .26f) }, { .4f, 0, INKY } }, y.n(8, 4));
            guard(y, { V(x0 + .1f, 0, -Z - 2.4f), V(cx - .6f, 0, -Z - 2.4f), V(cx, 0, -Z - 2.4f), V(cx + .6f, 0, -Z - 2.4f), V(x1 - .1f, 0, -Z - 2.4f) }, .8f, INKY * 1.4f);
            if (y.busy > .2f) shrub(y, V(cx - side * w * .30f, 0, -Z - 1.6f), .9f, LEAF);
        }
    } else if (what == HO_VILLA) {
        const float X = 8 * W;
        slab(y, -X - 3, X + 3, 0, .35f, -7, 6, CONCRETE * 1.15f);
        slab(y, -X, X * .55f, .35f, 3.4f, -2.5f, 5, A), slab(y, -X - .8f, X * .55f + 1.4f, 3.4f, 3.75f, -4.2f, 5.4f, WHITISH);
        slab(y, -X * .35f, X + 1.4f, 3.75f, 6.8f, -4.0f, 3.5f, WHITISH * .97f), slab(y, -X * .35f - .1f, X + 1.5f, 6.8f, 7.1f, -4.1f, 3.6f, C);
        slab(y, -X, -X * .62f, .35f, 5.3f, -2.6f, 0, B); // a wall of stone goes up through it
        if (fine) for (int i = 0; i < 44; i++) { const float w = X * .036f; slab(y, -X + X * .38f * (i % 5) / 5 + .02f, -X + X * .38f * (i % 5) / 5 + w * 2 - .02f, .4f + .54f * (i / 5), .9f + .54f * (i / 5), -2.66f, -2.6f, B * (.75f + .4f * S(i, 3))); }
        for (int e = 0; e < 2; e++) { // glass from the floor to the ceiling
            const float x0 = e ? -X * .3f : -X * .58f, x1 = e ? X + 1.2f : X * .5f, h0 = e ? 4.0f : .4f, h1 = e ? 6.6f : 3.3f, z = e ? -4.03f : -2.53f;
            const int n = y.n(6, 3);
            for (int i = 0; i < n; i++) {
                const float a = lerpf(x0, x1, i / (float)n) + .06f, b = lerpf(x0, x1, (i + 1.0f) / n) - .06f;
                const bool on = y.lit && S(i, e + 5) < .7f;
                m.glow = on;
                m.quad(V(a, h0, z), V(b, h0, z), V(b, h1, z), V(a, h1, z), on ? GLOWARM * .9f : V(.22f, .32f, .38f), -EZ);
                m.glow = false;
                if (!on) m.quad(V(a, h0 + .8f, z - .004f), V(mix(V(a, 0, 0), V(b, 0, 0), .5f).x, h0, z - .004f), V(b, h1 - .6f, z - .004f), V(b - .3f, h1, z - .004f), V(.44f, .57f, .64f), -EZ);
                slab(y, b, b + .12f, h0, h1, z - .06f, z, INKY * 1.5f);
            }
            slab(y, x0, x1, h1, h1 + .1f, z - .06f, z, INKY * 1.5f);
        }
        for (float x : { X * .75f, X + 1.1f }) slab(y, x - .1f, x + .1f, .35f, 3.75f, -3.7f, -3.5f, C);
        if (fine) for (int i = 0; i < 12; i++) slab(y, X * .62f + i * .2f, X * .62f + .07f + i * .2f, .35f, 3.75f, 3.0f, 3.2f, WOODY * 1.3f);
        slab(y, -X * .5f, X * .6f, .28f, .37f, -6.6f, -4.7f, V(.86f, .88f, .88f)), slab(y, -X * .47f, X * .57f, .30f, .385f, -6.4f, -4.9f, V(.22f, .62f, .74f)); // a pool along the front
        for (int i = 0; i < 2; i++) { const float x = X * .72f + i * 1.3f; brick(m, V(x, .62f, -5.6f), EX * .32f, UP * .05f, EZ * .8f, WHITISH), brick(m, V(x, .84f, -4.95f), EX * .32f, norm(V(0, 1, .7f)) * .32f, norm(V(0, -.7f, 1)) * .04f, WHITISH); }
        for (int i = 0; i < (int)(6 * y.busy); i++) shrub(y, V(-X - 1.6f + .3f * S(i, 1), .3f, -4 + 1.7f * i), 1.2f + .8f * S(i, 2), LEAF);
        glim(y, V(-X * .52f, 2.9f, -2.7f), .1f, GLOWARM);
    } else if (what == HO_FLATS) {
        const int lv = tmax(2, tmin(many, 14)), bays = 4;
        const float X = 9 * W, Z = 5.5f, h = 2.9f;
        slab(y, -X, X, 0, lv * h + 1.2f, -Z, Z, A), slab(y, -X - .15f, X + .15f, lv * h + 1.0f, lv * h + 1.5f, -Z - .15f, Z + .15f, A * .85f);
        slab(y, -X - .05f, X + .05f, 0, .9f, -Z - .05f, Z + .05f, C);
        for (int l = 0; l < lv; l++)
            for (int i = 0; i < bays; i++) {
                const float x = (i - (bays - 1) * .5f) * 2 * X / bays, y0 = l * h + .9f;
                const int id = l * 10 + i;
                if (!fine && lv > 7) { // a tower of them, far away: a hole and a balcony each
                    const vec3 dark = V(.20f, .28f, .33f);
                    m.glow = y.lit && S(id, 2) < .5f;
                    m.quad(V(x - X / bays * .6f, y0 + .4f, -Z - .03f), V(x + X / bays * .6f, y0 + .4f, -Z - .03f), V(x + X / bays * .6f, y0 + 2, -Z - .03f), V(x - X / bays * .6f, y0 + 2, -Z - .03f), m.glow ? GLOWARM * .9f : dark, -EZ);
                    m.glow = false;
                    m.quad(V(x - X / bays * .5f, y0 + .7f, Z + .03f), V(x + X / bays * .5f, y0 + .7f, Z + .03f), V(x + X / bays * .5f, y0 + 2, Z + .03f), V(x - X / bays * .5f, y0 + 2, Z + .03f), dark, EZ);
                    if (l) slab(y, x - X / bays * .12f, x + X / bays * .88f, y0 - .15f, y0 + .95f, -Z - 1.4f, -Z, S(id, 1) < .6f ? B : mix(B, WHITISH, .5f));
                    continue;
                }
                if (l || i != 1) windowAt(y, V(x - X / bays * .45f, y0 + 1.35f, -Z), -EZ, 1.2f, 1.3f, WHITISH, 1, false);
                if (fine || (l + i) % 2) windowAt(y, V(x, y0 + 1.35f, Z), EZ, fine ? 1.4f : 3, 1.3f, WHITISH, 1, false);
                if (!l) continue;
                const float bx = x + X / bays * .38f, bw = X / bays * .5f; // a balcony, and what people keep there
                slab(y, bx - bw, bx + bw, y0 - .15f, y0, -Z - 1.4f, -Z, CONCRETE), slab(y, bx - bw, bx + bw, y0, y0 + .95f, -Z - 1.42f, -Z - 1.36f, S(id, 1) < .6f ? B : mix(B, WHITISH, .5f));
                for (int g = -1; g <= 1; g += 2) slab(y, bx + g * bw - .03f, bx + g * bw + .03f, y0, y0 + .95f, -Z - 1.4f, -Z, B * .9f);
                const bool on = y.lit && S(id, 2) < .5f;
                m.glow = on, m.quad(V(bx - .7f, y0, -Z - .03f), V(bx + .7f, y0, -Z - .03f), V(bx + .7f, y0 + 2.1f, -Z - .03f), V(bx - .7f, y0 + 2.1f, -Z - .03f), on ? GLOWARM * .9f : V(.20f, .28f, .33f), -EZ), m.glow = false;
                if (!fine || y.busy < .1f) continue;
                if (S(id, 3) < .35f) { bar(m, V(bx - bw, y0 + 1.7f, -Z - 1.2f), V(bx + bw, y0 + 1.7f, -Z - 1.2f), .008f, 3, WHITISH); for (int c = 0; c < 4; c++) slab(y, bx - bw * .8f + c * bw * .42f, bx - bw * .8f + c * bw * .42f + bw * .3f, y0 + 1.05f + .2f * S(id, c + 4), y0 + 1.7f, -Z - 1.21f, -Z - 1.19f, paintOf(id * 5 + c, sd, y)); }
                else if (S(id, 3) < .6f) tuft(y, V(bx - bw * .6f, y0 + .4f, -Z - 1.0f), 1.1f, LEAF), tuft(y, V(bx + bw * .3f, y0 + .5f, -Z - 1.1f), .8f, mix(LEAF, V(.8f, .3f, .3f), .4f));
                else if (S(id, 3) < .75f) dish(m, V(bx + bw * .7f, y0 + 1.2f, -Z - 1.5f), norm(V(.3f, .5f, -.8f)), .4f, false, WHITISH);
                if (S(id, 9) < .4f) slab(y, x - X / bays * .9f, x - X / bays * .62f, y0 + .2f, y0 + .7f, -Z - .4f, -Z, WHITISH * .9f);
            }
        doorAt(y, V(-X / bays * 1.45f, 0, -Z), -EZ, 1.7f, 2.4f, C, WHITISH), slab(y, -X / bays * 1.45f - 1.4f, -X / bays * 1.45f + 1.4f, 2.7f, 2.9f, -Z - 1.6f, -Z, CONCRETE);
        slab(y, -1.8f, 1.8f, lv * h + 1.2f, lv * h + 3.8f, -1.5f, 2, A * .9f);
        for (int i = 0; i < (int)(5 * y.busy); i++) { const float x = lerpf(-X * .85f, X * .85f, S(i, 31)); if (fabsf(x) < 2.4f) continue; bar(m, V(x, lv * h + 1.2f, -2), V(x, lv * h + 4, -2), .03f, y.n(4, 3), STEEL); for (int j = 0; j < y.n(4, 0); j++) bar(m, V(x - .5f + .08f * j, lv * h + 3.9f - .3f * j, -2), V(x + .5f - .08f * j, lv * h + 3.9f - .3f * j, -2), .012f, 3, STEEL); }
    } else if (what == HO_TRAILER) {
        const float X = 5.5f * W;
        pillow(m, V(0, 1.95f, 0), EX * X, UP * 1.35f, EZ * 1.45f, .16f, y.n(28, 12), y.n(14, 6), A);
        slab(y, -X * .985f, X * .985f, 1.45f, 1.75f, -1.475f, 1.475f, B);
        slab(y, -X * .95f, X * .95f, .2f, .7f, -1.3f, 1.3f, C * .7f);
        for (float x : { -.72f, -.42f, .52f, .78f }) windowAt(y, V(X * x, 2.2f, -1.45f), -EZ, 1.0f, .75f, WHITISH), windowAt(y, V(X * x, 2.2f, 1.45f), EZ, 1.0f, .75f, WHITISH);
        doorAt(y, V(X * .1f, .75f, -1.45f), -EZ, .8f, 1.95f, WHITISH, STEEL);
        for (int s = 0; s < 3; s++) slab(y, X * .1f - .6f, X * .1f + .6f, 0, .7f - .22f * s, -1.8f - .3f * s, -1.45f, WOODY * 1.2f);
        for (int g = -1; g <= 1; g += 2) for (float x : { -.4f, .4f }) wheel(y, V(X * .1f + x * 2.2f, .38f, g * 1.2f), EZ * (float)g, .38f, .12f);
        m.quad(V(X * .3f, 3.0f, -1.45f), V(X * .95f, 3.0f, -1.45f), V(X * .95f, 2.65f, -3.4f), V(X * .3f, 2.65f, -3.4f), C, UP), m.quad(V(X * .3f, 2.99f, -1.45f), V(X * .95f, 2.99f, -1.45f), V(X * .95f, 2.64f, -3.4f), V(X * .3f, 2.64f, -3.4f), C * .7f, -UP);
        for (int j = 0; j < y.n(6, 0); j++) m.quad(V(X * (.3f + .1083f * j), 3.006f, -1.45f), V(X * (.354f + .1083f * j), 3.006f, -1.45f), V(X * (.354f + .1083f * j), 2.656f, -3.4f), V(X * (.3f + .1083f * j), 2.656f, -3.4f), WHITISH, UP);
        for (float x : { .31f, .94f }) bar(m, V(X * x, 0, -3.35f), V(X * x, 2.65f, -3.35f), .03f, y.n(5, 3), STEEL);
        vessel(y, V(-X - .5f, .3f, .3f), .22f, .8f, 2, WHITISH, WHITISH), vessel(y, V(-X - .5f, .3f, -.3f), .22f, .8f, 2, WHITISH, WHITISH), hose(m, { V(-X, .45f, 0), V(-X - 1.6f, .45f, 0) }, { .06f }, y.n(5, 3), INKY * 2);
        if (y.busy > .1f) chairAt(y, V(X * .5f, 0, -2.6f), -1.3f, B), chairAt(y, V(X * .78f, 0, -2.5f), -1.9f, B), dish(m, V(-X * .6f, 3.6f, 0), norm(V(.3f, .6f, -.7f)), .4f, fine, WHITISH), bar(m, V(-X * .6f, 3.2f, 0), V(-X * .6f, 3.6f, 0), .03f, 4, STEEL);
    } else if (what == HO_SHED) {
        const float X = 1.4f * W, Z = 1.2f;
        slab(y, -X - .1f, X + .1f, 0, .12f, -Z - .1f, Z + .1f, WOODY * .8f), slab(y, -X, X, .12f, 2.1f, -Z, Z, A);
        if (fine) for (int i = 0; i < 14; i++) for (int g = -1; g <= 1; g += 2) slab(y, -X + i * 2 * X / 14 + .008f, -X + (i + 1) * 2 * X / 14 - .008f, .12f, 2.1f, g * Z - .02f, g * Z + .02f, A * (.86f + .24f * S(i, g + 1))), slab(y, g * X - .02f, g * X + .02f, .12f, 2.1f, -Z + i * 2 * Z / 14 + .008f, -Z + (i + 1) * 2 * Z / 14 - .008f, A * (.86f + .24f * S(i, g + 5)));
        gableRoof(y, -X, X, -Z, Z, 2.1f, .85f, .18f, B, A * .95f, false);
        slab(y, -X * .1f, X * .55f, .14f, 1.95f, -Z - .05f, -Z, C);
        if (fine) for (float h : { .45f, 1.6f }) slab(y, -X * .08f, X * .53f, h, h + .1f, -Z - .075f, -Z - .05f, C * .85f);
        orb(m, V(X * .46f, 1.05f, -Z - .09f), .035f, y.n(8, 4), y.n(6, 3), [&](vec3) { return INKY; });
        windowAt(y, V(-X * .56f, 1.35f, -Z), -EZ, .5f, .5f, WHITISH), windowAt(y, V(-X, 1.35f, 0), -EX, .6f, .5f, WHITISH);
        if (y.busy > .1f) { // what did not fit in
            hose(m, { V(X + .12f, 0, -Z * .5f), V(X + .06f, 1.5f, -Z * .45f) }, { .018f }, y.n(5, 3), PINE), slab(y, X + .02f, X + .1f, 1.5f, 1.55f, -Z * .45f - .18f, -Z * .45f + .18f, STEEL);
            for (int i = 0; i < y.n(8, 0); i++) bar(m, V(X + .06f, 1.55f, -Z * .45f - .16f + .045f * i), V(X + .10f, 1.66f, -Z * .45f - .16f + .045f * i), .007f, 3, STEEL);
            hose(m, { V(X + .2f, 0, Z * .2f), V(X + .06f, 1.3f, Z * .2f) }, { .018f }, y.n(5, 3), PINE), slab(y, X + .15f, X + .22f, 0, .32f, Z * .2f - .11f, Z * .2f + .11f, STEEL);
            for (int i = 0; i < 3; i++) turned(m, V(-X * .75f + .32f * i, 0, -Z - .35f), UP, { { 0, .09f, V(.72f, .38f, .24f) }, { .22f, .13f, V(.72f, .38f, .24f) }, { .22f, .11f, V(.60f, .30f, .20f) }, { .18f, 0, V(.26f, .19f, .13f) } }, y.n(12, 6)), tuft(y, V(-X * .75f + .32f * i, .18f, -Z - .35f), .36f, i == 1 ? V(.62f, .40f, .30f) : LEAF * 1.2f);
        }
    } else if (what == HO_FENCE) {
        const int k = tmin(many, 12) * 2;
        const float L = k * 1.0f * W;
        for (float h : { .32f, .82f }) slab(y, -L * .5f, L * .5f, h, h + .08f, .02f, .06f, A * .92f);
        for (int i = 0; i <= k / 2; i++) { const float x = -L * .5f + i * 2 * W; slab(y, x - .06f, x + .06f, 0, 1.15f, 0, .12f, A), turned(m, V(x, 1.15f, .06f), UP, { { 0, .085f, A }, { .03f, .085f, A }, { .12f, 0, A } }, y.n(4, 4)); }
        const int n = k * y.n(7, 3);
        for (int i = 0; i < n; i++) {
            const float x = -L * .5f + (i + .5f) * L / n, w = L / n * .33f, h = .98f + .08f * (S(i, 1) < .5f ? 0 : 0) + .02f * S(i, 2), t = .04f * (S(i, 3) - .5f) * v[SF_WORN] * 3;
            if (S(i, 4) < v[SF_WORN] * .12f) continue;
            const vec3 col = A * (.95f + .08f * S(i, 5));
            slab(y, x - w, x + w, .08f, h, -.015f, .02f, col);
            m.tri(V(x - w, h, -.015f), V(x + w, h, -.015f), V(x + t, h + .13f, -.015f), col, -EZ), m.tri(V(x - w, h, .02f), V(x + w, h, .02f), V(x + t, h + .13f, .02f), col, EZ);
            if (fine) m.quad(V(x - w, h, -.015f), V(x - w, h, .02f), V(x + t, h + .13f, .02f), V(x + t, h + .13f, -.015f), col, UP - EX), m.quad(V(x + w, h, -.015f), V(x + w, h, .02f), V(x + t, h + .13f, .02f), V(x + t, h + .13f, -.015f), col, UP + EX);
        }
    } else if (what == HO_MAIL) {
        slab(y, -.05f, .05f, 0, 1.0f, -.05f, .05f, C), slab(y, -.04f, .04f, .92f, .98f, -.24f, .24f, C);
        std::vector<vec3> arch;
        const float w = .10f * W;
        for (int i = 0; i <= y.n(12, 5); i++) { const float a = PI * i / y.n(12, 5); arch.push_back(V(cosf(a) * w, 1.12f + sinf(a) * w, 0)); }
        for (size_t i = 0; i + 1 < arch.size(); i++) { const vec3 a = arch[i], b = arch[i + 1]; soft4(m, a - EZ * .26f, b - EZ * .26f, b + EZ * .24f, a + EZ * .24f, a - UP * 1.12f, b - UP * 1.12f, b - UP * 1.12f, a - UP * 1.12f, A); for (int g = -1; g <= 1; g += 2) m.tri(V(0, 1.12f, g > 0 ? .24f : -.26f), V(a.x, a.y, g > 0 ? .24f : -.26f), V(b.x, b.y, g > 0 ? .24f : -.26f), A * .9f, EZ * (float)g); }
        slab(y, -w, w, .98f, 1.12f, -.26f, .24f, A);
        slab(y, -w * .9f, w * .9f, 1.0f, 1.18f, -.275f, -.26f, A * .85f), slab(y, -.015f, .015f, 1.17f, 1.21f, -.30f, -.27f, STEEL);
        slab(y, w, w + .012f, 1.08f, 1.36f, -.05f, -.02f, B), slab(y, w, w + .012f, 1.27f, 1.36f, -.05f, .07f, B); // there is mail in it
        if (y.busy > .1f) for (int i = 0; i < 5; i++) tuft(y, V(.12f * cosf(i * 1.3f), 0, .12f * sinf(i * 1.3f)), .20f + .1f * S(i, 1), LEAF * (1 + .3f * S(i, 2)));
    } else if (what == HO_BINS) {
        const int k = tmin(many, 8);
        for (int i = 0; i < k; i++) {
            const vec3 o = V((i - (k - 1) * .5f) * .82f, 0, .08f * (S(i, 1) - .5f)), col = i % 3 == 0 ? A : i % 3 == 1 ? B : C;
            if (i % 4 == 3) { // an old one made of tin
                turned(m, o, UP, { { 0, .24f, STEEL }, { .75f, .29f, STEEL * 1.15f }, { .75f, .31f, STEEL }, { .80f, .31f, STEEL }, { .90f, .12f, STEEL * 1.1f }, { .92f, 0, STEEL } }, y.n(22, 8));
                if (fine) for (int j = 0; j < 20; j++) bar(m, o + round_(j * PI / 10) * .245f + UP * .06f, o + round_(j * PI / 10) * .288f + UP * .7f, .012f, 3, STEEL * .9f);
                hose(m, curve({ o + V(-.08f, .90f, 0), o + V(0, .98f, 0), o + V(.08f, .90f, 0) }, 4), { .012f }, y.n(5, 3), STEEL);
                continue;
            }
            const float b = .24f, t = .30f * W;
            const vec3 lo[4] = { o + V(-b, .06f, -b), o + V(b, .06f, -b), o + V(b, .06f, b), o + V(-b, .06f, b) }, hi[4] = { o + V(-t, .98f, -t), o + V(t, .98f, -t), o + V(t, .98f, t), o + V(-t, .98f, t) };
            for (int s = 0; s < 4; s++) m.quad(lo[s], lo[(s + 1) % 4], hi[(s + 1) % 4], hi[s], col * (s % 2 ? .85f : .95f), lo[s] + lo[(s + 1) % 4] - o * 2 - UP * .1f);
            m.quad(lo[0], lo[1], lo[2], lo[3], col * .5f, -UP);
            const float open = S(i, 3) < .3f ? .5f : 0;
            brick(m, o + V(0, 1.02f + open * .25f, -.02f), EX * (t + .03f), norm(V(0, 1, -open)) * .025f, norm(V(0, open, 1)) * (t + .04f), col * 1.08f);
            if (open > 0) for (int j = 0; j < 3; j++) orb(m, o + V((j - 1) * .16f, 1.0f, -.05f), .15f, y.n(9, 5), y.n(7, 4), [&](vec3 d) { return INKY * (1.4f + d.y); });
            for (int g = -1; g <= 1; g += 2) turned(m, o + V(g * t * .85f, .11f, b + .05f), EX * (float)g, { { -.03f, 0, INKY }, { -.03f, .11f, INKY }, { .03f, .11f, INKY }, { .03f, 0, INKY } }, y.n(12, 6));
            bar(m, o + V(-t * .8f, .96f, t + .06f), o + V(t * .8f, .96f, t + .06f), .015f, y.n(5, 3), INKY);
            if (fine) slab(y, o.x - .10f, o.x + .10f, .55f, .75f, o.z - .285f * W - .01f, o.z - .27f * W, WHITISH * .85f);
        }
    } else if (what == HO_SWING) {
        const int k = tmax(1, tmin(many, 4));
        const float X = k * .75f * W + .35f, H = 2.3f;
        hose(m, { V(-X, H, 0), V(X, H, 0) }, { .055f }, y.n(10, 5), A);
        for (int g = -1; g <= 1; g += 2) for (int e = -1; e <= 1; e += 2) hose(m, { V(g * X, H, 0), V(g * (X + .25f), 0, e * 1.1f) }, { .05f }, y.n(8, 4), A);
        for (int i = 0; i < k; i++) {
            const float x = (i - (k - 1) * .5f) * 1.45f * W, a = (S(i, 1) - .5f) * 1.1f;
            const vec3 s = V(x, H - 1.75f * cosf(a), 1.75f * sinf(a)), n = norm(V(x, H, 0) - s);
            for (int g = -1; g <= 1; g += 2) bar(m, V(x + g * .22f, H, 0), s + EX * (g * .22f), .010f, y.n(4, 3), STEEL);
            brick(m, s, EX * .25f, n * .02f, cross(EX, n) * .10f, B);
        }
        const float sx = X + 1.3f; // and a slide
        for (int g = -1; g <= 1; g += 2) hose(m, { V(sx + g * .24f, 0, 1.3f), V(sx + g * .24f, 1.75f, .85f), V(sx + g * .24f, 2.3f, .75f) }, { .03f }, y.n(6, 3), C);
        for (int j = 0; j < 6; j++) bar(m, V(sx - .24f, .25f + .28f * j, 1.24f - .072f * j), V(sx + .24f, .25f + .28f * j, 1.24f - .072f * j), .022f, y.n(5, 3), C);
        slab(y, sx - .26f, sx + .26f, 1.70f, 1.75f, .4f, .9f, C);
        for (int side = 0; side < 2; side++) net(m, y.n(10, 5), y.n(16, 7), false, side ? -UP : UP, [&](float u, float t) { const float w = (u - .5f) * 2; return V(sx + w * .27f, lerpf(1.75f, .22f, t < .85f ? t / .85f * (1.15f - .15f * t) : 1) + .16f * powf(fabsf(w), 6) - side * .015f, lerpf(.4f, -2.2f, t)); }, [&](float, float, vec3, vec3) { return B * (side ? .7f : 1.05f); });
        for (int g = -1; g <= 1; g += 2) bar(m, V(sx + g * .22f, 0, -1.7f), V(sx + g * .22f, .24f, -1.7f), .025f, 4, C);
    } else if (what == HO_TRAMP) {
        const float R = 1.9f * W, h = .85f;
        donut(m, V(0, h, 0), EX, EZ, R, .045f, y.n(40, 14), y.n(8, 4), [&](vec3) { return STEEL; });
        net(m, y.n(40, 14), 2, true, UP, [&](float u, float t) { return round_(u * 2 * PI) * lerpf(R * 1.02f, R * .84f, t) + UP * (h + .06f); }, [&](float, float, vec3, vec3) { return A; });
        turned(m, V(0, h, 0), UP, { { .03f, R * .82f, INKY * 1.4f }, { -.02f, R * .4f, INKY * 1.6f }, { -.04f, 0, INKY * 1.8f } }, y.n(40, 14)), turned(m, V(0, h, 0), -UP, { { -.02f, R * 1.0f, INKY }, { .05f, 0, INKY } }, y.n(40, 14));
        const int k = 6;
        for (int i = 0; i < k; i++) {
            const vec3 d = round_(i * 2 * PI / k), e = round_((i + 1) * 2 * PI / k), p = d * (R * 1.04f);
            hose(m, { d * (R * .95f) + UP * h, d * R + UP * .03f, e * R * .0f + d * R + V(-d.z, 0, d.x) * .5f + UP * .03f }, { .03f }, y.n(6, 3), STEEL);
            hose(m, { p + UP * .3f, p + UP * 2.6f }, { .04f }, y.n(8, 4), B), orb(m, p + UP * 2.62f, .06f, y.n(8, 4), y.n(6, 3), [&](vec3) { return A; });
            if (fine) for (int j = 0; j < 7; j++) { const vec3 a = round_((i + j / 7.0f) * 2 * PI / k) * (R * 1.01f), b = round_((i + (j + 1) / 7.0f) * 2 * PI / k) * (R * 1.01f); bar(m, a + UP * (h + .05f), a + UP * 2.5f, .006f, 3, INKY * 2); for (int l = 0; l < 6; l++) bar(m, a + UP * (h + .3f + .26f * l), b + UP * (h + .3f + .26f * l), .006f, 3, INKY * 2); }
            bar(m, p + UP * 2.5f, e * (R * 1.04f) + UP * 2.5f, .015f, 3, A);
        }
        for (int i = 0; i < 3; i++) bar(m, V(-.18f, .2f + .27f * i, -R - .35f + .1f * i), V(.18f, .2f + .27f * i, -R - .35f + .1f * i), .02f, y.n(5, 3), STEEL);
        for (int g = -1; g <= 1; g += 2) bar(m, V(g * .18f, 0, -R - .42f), V(g * .18f, h, -R - .05f), .02f, y.n(5, 3), STEEL);
    } else if (what == HO_GRILL) {
        const vec3 c = V(0, .82f, 0);
        const float R = .30f * W;
        for (int i = 0; i < 3; i++) hose(m, { c + round_(i * 2.0944f + .5f) * (R * .6f) - UP * .1f, round_(i * 2.0944f + .5f) * (R * 1.35f) + UP * .02f }, { .013f }, y.n(6, 3), STEEL);
        turned(m, c, UP, { { -R * .85f, 0, A }, { -R * .80f, R * .42f, A }, { -R * .5f, R * .84f, A }, { 0, R, A }, { 0, R * .95f, A * .7f }, { -R * .3f, R * .82f, INKY } }, y.n(28, 10));
        m.glow = y.lit;
        for (int i = 0; i < y.n(26, 7); i++) orb(m, c + round_(i * GOLD) * (R * .75f * sqrtf((i + .5f) / y.n(26, 7))) - UP * (R * .28f), R * .14f, 6, 4, [&](vec3 d) { return y.lit ? mix(V(.95f, .25f, .06f), V(1, .65f, .2f), clampf(d.y * S(i, 1) * 1.6f, 0, 1)) : INKY * 2; });
        m.glow = false;
        for (int i = 0; i < y.n(15, 5); i++) { const float x = (i - (y.n(15, 5) - 1) * .5f) * R * 1.9f / y.n(15, 5), z = sqrtf(tmax(0.0f, R * R * .88f - x * x)); bar(m, c + V(x, -.01f, -z), c + V(x, -.01f, z), .004f, 3, CHROME); }
        for (int i = 0; i < tmin(many, 9); i++) { const vec3 p = c + round_(i * GOLD) * (R * .62f * sqrtf((i + .5f) / tmin(many, 9))) + UP * .012f; if (i % 3 == 0) hose(m, { p - EX * .06f, p + EX * .06f }, { .016f }, y.n(7, 4), V(.62f, .26f, .16f)); else pillow(m, p, EX * .05f, UP * .016f, EZ * .042f, .8f, y.n(12, 6), y.n(6, 4), i % 3 == 1 ? V(.40f, .20f, .12f) : V(.85f, .62f, .22f)); }
        for (int g = 0; g < 2; g++) turned(m, c + V(.03f, R * .5f, R * 1.05f), norm(V(0, .45f, 1)) * (g ? -1.0f : 1.0f), { { -R * .1f * (g ? -1 : 1), R, A * (g ? .5f : 1) }, { R * .5f * (g ? -1 : 1), R * .72f, A * (g ? .5f : 1) }, { R * .72f * (g ? -1 : 1), 0, A * (g ? .5f : 1) } }, y.n(28, 10)); // the lid, tipped back
        bar(m, V(-R * 1.22f, .09f, R * .64f), V(R * 1.22f, .09f, R * .64f), .012f, y.n(6, 3), STEEL);
        for (int g = -1; g <= 1; g += 2) turned(m, V(g * R * 1.28f, .09f, R * .64f), EX * (float)g, { { -.02f, 0, INKY }, { -.02f, .09f, INKY }, { .02f, .09f, INKY }, { .02f, 0, STEEL } }, y.n(14, 6));
        slab(y, R * 1.15f, R * 2.4f, .80f, .82f, -.2f, .2f, WOODY * 1.3f);
        for (int g = -1; g <= 1; g += 2) bar(m, V(R * 2.3f, 0, g * .17f), V(R * 2.3f, .80f, g * .17f), .014f, y.n(5, 3), STEEL);
        bottle(y, V(R * 1.5f, .82f, .1f), .2f, V(.72f, .14f, .10f), WHITISH), bottle(y, V(R * 1.8f, .82f, .12f), .2f, V(.88f, .70f, .14f), WHITISH), turned(m, V(R * 1.9f, .82f, -.06f), UP, { { 0, .06f, WHITISH }, { .012f, .10f, WHITISH }, { .008f, 0, WHITISH } }, y.n(16, 7));
        if (y.lit) billow(y, c + V(0, .02f, 0), V(.35f, 0, .15f), .95f, .05f, .16f, sd, V(.70f, .70f, .72f), V(.94f, .94f, .95f), y.n(14, 6), y.n(14, 6));
    } else if (what == HO_PATIO) {
        const float R = .62f * W;
        turned(m, V(0, .70f, 0), UP, { { 0, 0, A * .8f }, { 0, R, A }, { .03f, R, A * 1.05f }, { .03f, 0, A } }, y.n(30, 11));
        for (int i = 0; i < 4; i++) hose(m, curve({ V(0, .69f, 0) + round_(i * PI / 2 + .4f) * (R * .7f), V(0, .35f, 0) + round_(i * PI / 2 + .4f) * (R * .35f), round_(i * PI / 2 + .4f) * (R * .72f) }, y.n(4, 1)), { .018f }, y.n(6, 3), A * .85f);
        hose(m, { V(0, 0, 0), V(0, 2.55f, 0) }, { .022f }, y.n(8, 4), PINE), turned(m, V(0, 0, 0), UP, { { 0, .24f, C }, { .08f, .22f, C }, { .09f, 0, C } }, y.n(18, 7));
        const int seg = 8; // the umbrella
        for (int side = 0; side < 2; side++)
            for (int i = 0; i < seg; i++) {
                const vec3 a = round_(i * 2 * PI / seg) * (R * 2.3f), b = round_((i + 1) * 2 * PI / seg) * (R * 2.3f), top = V(0, 2.62f, 0), e = (a + b) * .5f;
                const vec3 col = i % 2 ? B : WHITISH, n = norm(e + UP * 2.4f) * (side ? -1.0f : 1.0f);
                m.tri(top - UP * (side * .01f), a + UP * (2.05f - side * .01f), b + UP * (2.05f - side * .01f), col * (side ? .72f : 1), n), m.quad(a + UP * 2.05f, b + UP * 2.05f, b + UP * 1.92f, a + UP * 1.92f, col * (side ? .75f : .95f), side ? -e : e);
                if (!side && fine) bar(m, a + UP * 2.04f, top - UP * .03f, .008f, 3, PINE);
            }
        const int k = tmax(2, tmin(many, 6));
        for (int i = 0; i < k; i++) { const float a = 2 * PI * i / k + .3f; chairAt(y, round_(a) * (R + .42f + .12f * S(i, 1)), a + PI + .4f * (S(i, 2) - .5f), A); if (y.busy > .1f) turned(m, round_(a) * (R * .62f) + UP * .73f, UP, { { 0, .05f, WHITISH }, { .01f, .11f, WHITISH }, { .006f, 0, WHITISH * .95f } }, y.n(14, 6)), turned(m, round_(a + .35f) * (R * .55f) + UP * .73f, UP, { { 0, .025f, V(.90f, .60f, .20f) }, { .12f, .034f, V(.92f, .70f, .30f) }, { .11f, 0, V(.95f, .75f, .30f) } }, y.n(10, 5)); }
    } else if (what == HO_LINE) {
        const float L = 3.6f * W;
        for (int g = -1; g <= 1; g += 2) hose(m, { V(g * L, 0, 0), V(g * L, 2.1f, 0) }, { .05f }, y.n(8, 4), WOODY), hose(m, { V(g * L, 2.0f, -.7f), V(g * L, 2.0f, .7f) }, { .04f }, y.n(7, 4), WOODY);
        const int lines = 3;
        auto H = [&](float x) { return 2.02f - .22f * (1 - x * x / (L * L)); };
        for (int j = 0; j < lines; j++) {
            const float z = (j - 1) * .6f;
            for (int i = 0; i < y.n(12, 4); i++) { const float a = lerpf(-L, L, i / (float)y.n(12, 4)), b = lerpf(-L, L, (i + 1.0f) / y.n(12, 4)); bar(m, V(a, H(a), z), V(b, H(b), z), .007f, 3, WHITISH); }
            float x = -L * .88f;
            for (int i = 0; i < tmin(many, 9) && x < L * .8f; i++) { // sheets, shirts, trousers, all of them in the wind
                const int id = j * 20 + i;
                const float t = S(id, 1), w = t < .3f ? 1.3f : .55f, h = t < .3f ? 1.35f : t < .7f ? .62f : .9f, blow = .25f + .35f * S(id, 2);
                const vec3 col = t < .3f ? mix(WHITISH, paintOf(id, sd, y), .25f) : paintOf(id, sd, y);
                if (x + w > L * .92f) break;
                for (int side = 0; side < 2; side++)
                    for (int part = 0; part < (t < .3f ? 1 : t < .7f ? 3 : 2); part++) {
                        const float px0 = t < .3f ? 0 : t < .7f ? (part == 0 ? .18f : part == 1 ? 0 : .80f) : (part ? .55f : .05f), pw = t < .3f ? 1 : t < .7f ? (part == 0 ? .64f : .20f) : .40f, ph = t >= .3f && t < .7f && part ? .38f : 1;
                        net(m, y.n(8, 3), y.n(7, 3), false, EZ * (side ? 1.0f : -1.0f), [&](float u, float s) { const float xx = x + w * (px0 + pw * u); return V(xx, H(xx) - h * ph * s, z + blow * s * s * (.6f + .4f * sinf(xx * 4 + id)) + .05f * s * sinf(u * 9 + id) + side * .006f); }, [&](float u, float s, vec3, vec3) { return t < .3f && (int)(u * 8) % 2 ? col * .93f : col * (.95f + .05f * s); });
                    }
                if (fine) for (float u : { .15f, .85f }) slab(y, x + w * u - .008f, x + w * u + .008f, H(x + w * u) - .05f, H(x + w * u) + .05f, z - .02f, z + .02f, PINE * 1.2f);
                x += w + .10f + .3f * S(id, 3);
            }
        }
        turned(m, V(L * .3f, 0, -1.1f), UP, { { 0, .22f, C }, { .28f, .30f, C }, { .28f, .27f, C * .8f }, { .20f, 0, WHITISH } }, y.n(18, 8));
        if (y.busy > .1f) for (int i = 0; i < 4; i++) orb(m, V(L * .3f, .24f, -1.1f) + round_(i * 1.7f) * .12f, .13f, y.n(8, 5), y.n(6, 3), [&](vec3) { return paintOf(i + 70, sd, y); });
    } else if (what == HO_TUB) {
        const float R = 1.05f * W;
        const int n = y.n(26, 10);
        for (int i = 0; i < n; i++) { const vec3 d = round_(2 * PI * (i + .5f) / n); brick(m, d * R + UP * .45f, d * .035f, UP * .45f, V(-d.z, 0, d.x) * (PI * R / n * .97f), A * (.84f + .28f * S(i, 1))); }
        for (float h : { .18f, .72f }) turned(m, V(0, h, 0), UP, { { 0, R * 1.04f, STEEL }, { .05f, R * 1.04f, STEEL } }, y.n(30, 10));
        turned(m, V(0, 0, 0), UP, { { .9f, R * 1.12f, A * 1.1f }, { .95f, R * 1.12f, A * 1.15f }, { .95f, R * .84f, A }, { .80f, R * .84f, A * .7f } }, y.n(30, 10));
        net(m, y.n(30, 10), y.n(6, 3), true, UP, [&](float u, float t) { const vec3 p = round_(u * 2 * PI) * (R * .85f * (1 - t)); return p + UP * (.82f + .03f * bumpy(p, 3, sd)); }, [&](float, float, vec3 p, vec3) { return mix(B, WHITISH, smooth(.52f, .72f, patch(p, 5, sd, 2.2f))); });
        for (int s = 0; s < 2; s++) slab(y, -.4f, .4f, 0, .28f + .28f * s, -R - .62f + .3f * s, -R - .05f, A * .9f);
        for (int i = 0; i < 2; i++) pillow(m, round_(i * 2.4f + .6f) * (R * .98f) + UP * 1.0f, EX * .16f, UP * .05f, EZ * .10f, .7f, y.n(12, 6), y.n(7, 4), C);
        if (y.lit) for (int i = 0; i < 2; i++) billow(y, V((i - .5f) * R * .7f, .84f, (S(i, 2) - .5f) * R), V(.3f, 0, .1f), 1.1f, .12f, .26f, sd + i, V(.82f, .85f, .88f), V(.98f, .98f, .99f), y.n(14, 6), y.n(14, 6));
    } else if (what == HO_AC) {
        const int k = tmin(many, 10), per = tmax(1, tmin(k, 5));
        for (int i = 0; i < k; i++) {
            const vec3 o = V((i % per - (per - 1) * .5f) * 1.15f * W, .12f, (i / per) * 1.2f);
            slab(y, o.x - .42f * W, o.x + .42f * W, 0, .12f, o.z - .42f, o.z + .42f, CONCRETE), slab(y, o.x - .38f * W, o.x + .38f * W, .12f, .92f, o.z - .38f, o.z + .38f, A);
            if (fine) for (int j = 0; j < 12; j++) for (int g = -1; g <= 1; g += 2) slab(y, o.x - .34f * W, o.x + .34f * W, .20f + .055f * j, .225f + .055f * j, o.z + g * .39f - .012f, o.z + g * .39f + .012f, A * .75f);
            turned(m, o + UP * .8f, UP, { { 0, .33f, A }, { .05f, .33f, A }, { .05f, .29f, INKY }, { -.02f, .29f, INKY }, { -.02f, 0, INKY } }, y.n(22, 8));
            for (int j = 0; j < 4; j++) { const vec3 d = round_(j * PI / 2 + S(i, 1) * 3), s = V(-d.z, 0, d.x); m.quad(o + UP * .82f + d * .05f - s * .03f, o + UP * .83f + d * .05f + s * .05f, o + UP * .835f + d * .27f + s * .08f, o + UP * .815f + d * .27f - s * .08f, C, UP); }
            if (fine) for (int j = 1; j < 4; j++) donut(m, o + UP * .86f, EX, EZ, .085f * j, .006f, 18, 3, [&](vec3) { return INKY * 1.6f; });
            piped(y, { o + V(.38f * W, .15f, .2f), o + V(.52f * W, .15f, .2f), o + V(.52f * W, .15f, .75f) }, .025f, V(.72f, .42f, .24f), false);
        }
    } else if (what == HO_HOOP) {
        slab(y, -.45f, .45f, 0, .22f, .7f, 1.5f, C), hose(m, { V(0, .2f, 1.1f), V(0, 2.5f, 1.0f), V(0, 3.1f, .35f) }, { .06f }, y.n(8, 4), INKY * 1.6f);
        slab(y, -.9f * W, .9f * W, 2.9f, 3.95f, .10f, .14f, WHITISH);
        for (int s = 0; s < 4; s++) { const float a = s % 2 ? .52f : .0f; (void)a; }
        slab(y, -.9f * W, .9f * W, 2.9f, 2.95f, .085f, .10f, A), slab(y, -.9f * W, .9f * W, 3.90f, 3.95f, .085f, .10f, A), slab(y, -.9f * W, -.85f * W, 2.9f, 3.95f, .085f, .10f, A), slab(y, .85f * W, .9f * W, 2.9f, 3.95f, .085f, .10f, A);
        slab(y, -.30f, .30f, 3.50f, 3.54f, .085f, .10f, A), slab(y, -.30f, .30f, 3.08f, 3.12f, .085f, .10f, A), slab(y, -.30f, -.26f, 3.08f, 3.54f, .085f, .10f, A), slab(y, .26f, .30f, 3.08f, 3.54f, .085f, .10f, A);
        const vec3 c = V(0, 3.05f, -.18f);
        donut(m, c, EX, EZ, .23f, .010f, y.n(26, 10), y.n(6, 3), [&](vec3) { return V(.90f, .36f, .12f); }), slab(y, -.06f, .06f, 3.02f, 3.08f, .04f, .10f, V(.90f, .36f, .12f));
        const int n = 12;
        for (int i = 0; i < n; i++) for (int j = 0; j < y.n(4, 2); j++) for (int g = -1; g <= 1; g += 2) { const int rows = y.n(4, 2); auto P = [&](float a, float t) { return c + round_(a * 2 * PI / n) * lerpf(.23f, .12f, sqrtf(t)) - UP * (.42f * t); }; bar(m, P(i + g * j * .5f, j / (float)rows), P(i + g * (j + 1) * .5f, (j + 1.0f) / rows), .005f, 3, WHITISH); }
        orb(m, V(.6f, .12f, -.7f), .12f, y.n(20, 8), y.n(14, 6), [&](vec3 d) { return fabsf(d.x) < .07f || fabsf(d.y) < .07f || fabsf(fabsf(d.z) - .62f) < .06f ? INKY : V(.84f, .42f, .16f); });
    } else if (what == HO_DOG) {
        const float X = .42f * W, Z = .55f;
        slab(y, -X - .04f, X + .04f, 0, .06f, -Z - .04f, Z + .04f, WOODY), slab(y, -X, X, .06f, .72f, -Z, Z, A), siding(y, -X, X, .06f, .72f, -Z, Z, A);
        gableRoof(y, -X, X, -Z, Z, .72f, .36f, .10f, B, A, false);
        std::vector<vec3> p = { V(-.19f, .06f, 0), V(-.19f, .36f, 0) };
        for (int i = 0; i <= y.n(8, 3); i++) { const float a = PI - PI * i / y.n(8, 3); p.push_back(V(cosf(a) * .19f, .38f + sinf(a) * .19f, 0)); }
        p.push_back(V(.19f, .36f, 0)), p.push_back(V(.19f, .06f, 0));
        for (size_t i = 0; i + 1 < p.size(); i++) m.tri(V(0, .3f, -Z - .035f), p[i] - EZ * (Z + .035f), p[i + 1] - EZ * (Z + .035f), INKY, -EZ);
        m.tri(V(0, .3f, -Z - .035f), p.back() - EZ * (Z + .035f), p[0] - EZ * (Z + .035f), INKY, -EZ);
        slab(y, -.17f, .17f, .70f, .80f, -Z - .05f, -Z - .02f, WHITISH), hose(m, { V(-.08f, .75f, -Z - .055f), V(.08f, .75f, -Z - .055f) }, { .012f }, y.n(5, 3), C);
        for (int g = -1; g <= 1; g += 2) for (int e = -1; e <= 1; e += 2) orb(m, V(g * .085f, .75f + e * .013f, -Z - .055f), .018f, y.n(7, 4), y.n(5, 3), [&](vec3) { return C; });
        turned(m, V(X + .25f, 0, -Z), UP, { { 0, .15f, C }, { .08f, .12f, C }, { .08f, .10f, C * .8f }, { .04f, 0, V(.42f, .26f, .16f) } }, y.n(18, 7));
        hose(m, { V(-X - .15f, .025f, -Z - .3f), V(-X + .05f, .025f, -Z - .38f) }, { .016f }, y.n(6, 3), WHITISH), orb(m, V(X * .4f, .05f, -Z - .45f), .05f, y.n(10, 5), y.n(8, 4), [&](vec3 d) { return fabsf(d.y) < .15f ? WHITISH : V(.75f, .86f, .24f); });
    } else if (what == HO_LAMP) {
        const float H = 4.4f;
        turned(m, V(0, 0, 0), UP, { { 0, .24f, A }, { .12f, .24f, A }, { .16f, .17f, A }, { .7f, .13f, A }, { .75f, .16f, A }, { .82f, .07f, A }, { H * .8f, .05f, A }, { H * .81f, .08f, A }, { H * .83f, .05f, A }, { H, .04f, A }, { H, 0, A } }, y.n(14, 6));
        const int k = tmin(many, 4);
        for (int i = 0; i < k; i++) {
            const vec3 d = round_(i * 2 * PI / k + (k == 2 ? 0 : .5f)), e = k == 1 ? V(0, H, 0) : d * .62f * W + UP * (H - .22f);
            if (k > 1) hose(m, curve({ V(0, H * .82f, 0), d * (.35f * W) + UP * (H * .80f), d * (.62f * W) + UP * (H * .88f), e }, y.n(5, 2)), { .025f }, y.n(6, 3), A), donut(m, d * (.32f * W) + UP * (H * .89f), d, UP, .10f, .014f, y.n(14, 6), y.n(5, 3), [&](vec3) { return A; });
            turned(m, e, UP, { { 0, .06f, A }, { .04f, .11f, A }, { .06f, .11f, A } }, 6);
            m.glow = y.lit;
            turned(m, e, UP, { { .06f, .09f, y.lit ? GLOWARM : WHITISH * .8f }, { .42f, .16f, y.lit ? GLOWARM : WHITISH * .8f } }, 6);
            m.glow = false;
            for (int j = 0; j < 6; j++) { const Axes f = axes(UP); bar(m, e + f.at(j * PI / 3) * .095f + UP * .06f, e + f.at(j * PI / 3) * .165f + UP * .42f, .011f, 3, A); }
            turned(m, e, UP, { { .42f, .19f, A }, { .46f, .19f, A }, { .60f, .06f, A }, { .64f, .03f, A }, { .70f, .035f, A }, { .74f, 0, A } }, y.n(6, 6));
        }
    } else if (what == HO_HYDRANT) {
        turned(m, V(0, 0, 0), UP, { { 0, .17f, A * .9f }, { .04f, .17f, A }, { .04f, .11f, A }, { .10f, .10f, A }, { .42f, .10f, A }, { .43f, .135f, A }, { .47f, .135f, A }, { .47f, .12f, B }, { .54f, .11f, B }, { .60f, .06f, B }, { .61f, .035f, B }, { .67f, .035f, B }, { .67f, 0, B } }, y.n(24, 9));
        for (int i = 0; i < 3; i++) { const vec3 d = i == 0 ? -EZ : i == 1 ? EX : -EX; const float R = i ? .05f : .07f * W; turned(m, V(0, .32f, 0), d, { { .06f, R * .8f, A }, { .11f, R * .8f, A }, { .11f, R * 1.15f, B }, { .17f, R * 1.1f, B }, { .17f, R * .4f, B }, { .20f, R * .35f, B }, { .20f, 0, B } }, y.n(14, 6)); if (fine) for (int j = 0; j < 7; j++) donut(m, V(0, .28f - .017f * j, 0) + d * (.11f + .003f * (j % 2)), d, UP, .010f, .003f, 6, 3, [&](vec3) { return STEEL; }); }
        if (fine) for (int j = 0; j < 8; j++) turned(m, round_(j * PI / 4) * .145f + UP * .04f, UP, { { 0, .014f, STEEL }, { .016f, .014f, STEEL }, { .016f, 0, STEEL } }, 6), turned(m, round_(j * PI / 4) * .122f + UP * .47f, UP, { { 0, .010f, STEEL }, { .012f, .010f, STEEL }, { .012f, 0, STEEL } }, 6);
    } else if (what == HO_SOFA) {
        const int k = tmax(1, tmin(many, 6));
        const float X = k * .38f * W;
        cushion(y, V(0, .24f, .02f), X + .02f, .13f, .42f, A * .88f, .25f), cushion(y, V(0, .52f, .36f), X + .05f, .36f, .11f, A * .94f, .4f);
        for (int g = -1; g <= 1; g += 2) cushion(y, V(g * (X + .11f), .35f, .02f), .10f, .24f, .45f, A, .28f);
        for (int i = 0; i < k; i++) { const float x = (i - (k - 1) * .5f) * .76f * W; cushion(y, V(x, .42f, -.07f), .37f * W, .09f, .36f, A * 1.04f, .4f), pillow(m, V(x, .66f, .22f), EX * (.36f * W), norm(V(0, 1, .22f)) * .24f, norm(V(0, -.22f, 1)) * .10f, .55f, y.n(16, 7), y.n(9, 4), A * 1.02f); }
        for (int g = -1; g <= 1; g += 2) pillow(m, V(g * X * .78f, .66f, .06f), norm(V(1, g * .3f, .2f)) * .20f, norm(V(-g * .3f, 1, .25f)) * .19f, EZ * .07f, .62f, y.n(14, 7), y.n(9, 4), B);
        for (int i = 0; i < 4; i++) hose(m, { V((i & 1 ? 1 : -1) * X * .95f, .12f, i & 2 ? .34f : -.32f), V((i & 1 ? 1 : -1) * X * 1.0f, 0, i & 2 ? .38f : -.36f) }, { .025f, .016f }, y.n(7, 4), WOODY);
        if (y.busy > .1f) for (int side = 0; side < 2; side++) checks(m, 6, y.n(18, 9), y.n(2, 1), side ? -UP - EZ * .1f : UP - EZ * .1f, [&](float u, float t) { const std::vector<vec3> l = { V(0, .70f, .50f), V(0, .93f, .37f), V(0, .85f, .20f), V(0, .55f, .06f), V(0, .53f, -.2f), V(0, .50f, -.45f), V(0, .28f, -.47f) }; const vec3 p = onLine(l, t); return V(-X * .45f + (u - .5f) * .5f + .04f * sinf(t * 7), p.y + .012f + .012f * sinf(u * 14 + t * 3) - side * .006f, p.z); }, [&](int i, int j) { return (i + j) % 2 ? C : mix(C, WHITISH, .6f); }); // a blanket
    } else if (what == HO_BED) {
        const float X = .85f * W, Z = 1.05f;
        slab(y, -X - .05f, X + .05f, .14f, .32f, -Z - .03f, Z + .05f, C), slab(y, -X - .07f, X + .07f, 0, 1.15f, Z + .03f, Z + .10f, C), slab(y, -X - .06f, X + .06f, .1f, .52f, -Z - .08f, -Z - .02f, C);
        if (fine) for (int i = 0; i < 6; i++) slab(y, -X + i * 2 * X / 6 + .03f, -X + (i + 1) * 2 * X / 6 - .03f, .60f, 1.08f, Z + .015f, Z + .03f, C * 1.1f);
        for (int i = 0; i < 4; i++) slab(y, (i & 1 ? 1 : -1) * X - .04f, (i & 1 ? 1 : -1) * X + .04f, 0, .15f, (i & 2 ? 1 : -1) * Z * .92f - .04f, (i & 2 ? 1 : -1) * Z * .92f + .04f, C * .8f);
        cushion(y, V(0, .43f, 0), X, .13f, Z, WHITISH, .22f);
        checks(m, 10, 8, y.n(3, 1), UP, [&](float u, float t) { const float x = (u * 2 - 1) * 1.16f, over_ = tmax(0.0f, fabsf(x) - 1.0f), z = lerpf(-Z * 1.03f, Z * .42f, t); return V(clampf(x, -1.03f, 1.03f) * X, .60f - over_ * 1.7f + .035f * bumpy(V(x * 2, t * 3, 1), 1.7f, sd) - .10f * powf(fabsf(clampf(x, -1, 1)), 8) + .04f * smooth(.9f, 1, t), z); }, [&](int i, int j) { return j == 7 ? WHITISH : (i + j) % 2 ? A : B; });
        for (int g = -1; g <= 1; g += 2) pillow(m, V(g * X * .47f, .65f, Z * .68f), EX * (X * .40f), norm(V(0, 1, .4f)) * .09f, norm(V(0, -.4f, 1)) * .24f, .62f, y.n(18, 8), y.n(10, 5), WHITISH * .97f);
        for (int g = -1; g <= 1; g += 2) { const float x = g * (X + .36f); slab(y, x - .22f, x + .22f, .08f, .5f, Z - .42f, Z + .02f, C), slab(y, x - .18f, x + .18f, .26f, .44f, Z - .44f, Z - .42f, C * 1.12f), orb(m, V(x, .35f, Z - .455f), .015f, y.n(7, 4), y.n(5, 3), [&](vec3) { return BRASS; }); turned(m, V(x, .5f, Z - .2f), UP, { { 0, .07f, BRASS }, { .02f, .02f, BRASS }, { .18f, .02f, BRASS } }, y.n(12, 5)); m.glow = y.lit; turned(m, V(x, .66f, Z - .2f), UP, { { 0, .13f, y.lit ? GLOWARM : WHITISH }, { .18f, .08f, y.lit ? V(1, .93f, .76f) : WHITISH } , { .18f, 0, WHITISH } }, y.n(16, 7)); m.glow = false; }
    } else if (what == HO_KITCHEN) {
        const int k = tmax(3, tmin(many, 9));
        const float w = .6f, X = k * w * .5f * W;
        for (int i = 0; i < k; i++) {
            const float x0 = -X + i * w * W, x1 = x0 + w * W, cx = (x0 + x1) * .5f;
            if (i == k - 1) { // the fridge
                slab(y, x0, x1 + .05f, .03f, 1.95f, -.32f, .32f, C);
                for (float h : { .03f, .75f }) slab(y, x0 + .015f, x1 + .035f, h + .02f, h < .5f ? .73f : 1.93f, -.37f, -.32f, C * 1.05f);
                for (float h : { .45f, .85f }) bar(m, V(x0 + .07f, h, -.40f), V(x0 + .07f, h + (h > .5f ? .5f : .22f), -.40f), .012f, y.n(6, 3), CHROME);
                if (fine) for (int j = 0; j < 5; j++) slab(y, x0 + .15f + .08f * j, x0 + .20f + .08f * j, 1.25f + .12f * S(j, 1), 1.31f + .12f * S(j, 1), -.376f, -.37f, paintOf(j, sd, y));
                continue;
            }
            slab(y, x0, x1, 0, .10f, -.24f, .3f, INKY * 1.5f), slab(y, x0, x1, .10f, .86f, -.28f, .3f, A * .9f), slab(y, x0, x1, .86f, .90f, -.33f, .32f, B);
            if (i == 1) { // the stove
                slab(y, x0 + .01f, x1 - .01f, .12f, .84f, -.305f, -.28f, STEEL * 1.1f), slab(y, x0 + .06f, x1 - .06f, .22f, .58f, -.312f, -.30f, INKY), bar(m, V(x0 + .07f, .66f, -.34f), V(x1 - .07f, .66f, -.34f), .012f, y.n(6, 3), CHROME), slab(y, x0 + .02f, x1 - .02f, .90f, .912f, -.27f, .27f, INKY);
                for (int j = 0; j < 4; j++) { const vec3 c = V(cx + (j & 1 ? .14f : -.14f), .913f, j & 2 ? .13f : -.13f); m.glow = y.lit && j == 2; donut(m, c, EX, EZ, .075f, .008f, y.n(18, 8), y.n(4, 3), [&](vec3) { return j == 2 && y.lit ? V(1, .30f, .10f) : STEEL * .7f; }); m.glow = false; if (fine) turned(m, V(x0 + .12f + .12f * j, .76f, -.305f), -EZ, { { 0, .022f, INKY }, { .02f, .02f, INKY }, { .02f, 0, INKY } }, 10); }
                vat(y, V(cx - .14f, .92f, .13f), .10f, .13f, V(.72f, .16f, .12f), V(.80f, .42f, .16f), false), bar(m, V(cx - .24f, 1.02f, .13f), V(cx - .28f, 1.02f, .13f), .012f, 5, INKY);
                m.quad(V(x0, 1.45f, -.2f), V(x1, 1.45f, -.2f), V(cx + .12f, 1.85f, .1f), V(cx - .12f, 1.85f, .1f), STEEL * 1.2f, -EZ + UP), slab(y, x0, x1, 1.38f, 1.45f, -.2f, .3f, STEEL * 1.1f), slab(y, cx - .12f, cx + .12f, 1.45f, 2.2f, .08f, .3f, STEEL * 1.15f);
                continue;
            }
            slab(y, x0 + .012f, x1 - .012f, .12f, .84f, -.30f, -.28f, A), bar(m, V(x1 - .06f, .60f, -.325f), V(x1 - .06f, .76f, -.325f), .008f, y.n(5, 3), BRASS);
            if (fine) slab(y, x0 + .07f, x1 - .07f, .19f, .77f, -.306f, -.30f, A * .92f);
            slab(y, x0, x1, 1.40f, 2.1f, 0, .3f, A * .92f), slab(y, x0 + .012f, x1 - .012f, 1.415f, 2.085f, -.02f, 0, A), bar(m, V(x1 - .06f, 1.46f, -.045f), V(x1 - .06f, 1.6f, -.045f), .008f, y.n(5, 3), BRASS);
            if (i == k / 2 + (k > 3)) { slab(y, cx - .22f, cx + .22f, .895f, .905f, -.22f, .16f, STEEL * 1.2f), slab(y, cx - .19f, cx + .19f, .904f, .908f, -.19f, .13f, STEEL * .7f), hose(m, curve({ V(cx, .9f, .2f), V(cx, 1.18f, .2f), V(cx, 1.24f, .08f), V(cx, 1.12f, 0) }, y.n(5, 2)), { .013f }, y.n(7, 4), CHROME); }
            else if (y.busy > .1f) { if (i % 2) for (int j = 0; j < 3; j++) turned(m, V(cx - .16f + .15f * j, .90f, .15f), UP, { { 0, .05f, WHITISH }, { .12f + .03f * j, .05f, WHITISH }, { .13f + .03f * j, .055f, PINE }, { .15f + .03f * j, 0, PINE } }, y.n(12, 5)); else { turned(m, V(cx, .90f, .05f), UP, { { 0, .06f, WHITISH }, { .06f, .14f, WHITISH }, { .055f, .12f, WHITISH * .8f }, { .03f, 0, WHITISH * .8f } }, y.n(16, 7)); for (int j = 0; j < 5; j++) orb(m, V(cx, .98f, .05f) + round_(j * 1.26f) * (j ? .065f : 0), .045f, y.n(8, 5), y.n(6, 4), [&](vec3) { return j % 2 ? V(.82f, .20f, .14f) : V(.92f, .64f, .16f); }); } }
        }
        slab(y, -X, X + .05f, .90f, 1.40f, .30f, .32f, WHITISH);
        if (fine) for (int j = 0; j < 4; j++) for (int i = 0; i < k * 4; i++) slab(y, -X + (i + .06f) * 2 * X / (k * 4), -X + (i + .94f) * 2 * X / (k * 4), .905f + .124f * j, 1.02f + .124f * j, .295f, .30f, mix(WHITISH, B, .12f + .35f * (S(i, j) < .2f)));
    } else if (what == HO_BATH) {
        const float L = .85f * W;
        net(m, y.n(36, 12), y.n(8, 4), true, BODY, [&](float u, float t) { const float a = u * 2 * PI, k = lerpf(.62f, 1.0f, powf(t, .5f)); return V(sgnPow(cosf(a), .7f) * L * k, .14f + .46f * t, sgnPow(sinf(a), .7f) * .40f * k); }, [&](float, float, vec3, vec3) { return A; });
        donut(m, V(0, .60f, 0), EX, EZ, 0.001f, .001f, 3, 3, [&](vec3) { return A; });
        net(m, y.n(36, 12), 2, true, UP, [&](float u, float t) { const float a = u * 2 * PI, k = lerpf(1.04f, .90f, t); return V(sgnPow(cosf(a), .7f) * L * k, .60f + .02f * (1 - fabsf(t * 2 - 1)), sgnPow(sinf(a), .7f) * .40f * k); }, [&](float, float, vec3, vec3) { return A * 1.03f; });
        net(m, y.n(36, 12), y.n(6, 3), true, UP, [&](float u, float t) { const float a = u * 2 * PI, k = .91f * (1 - t); const vec3 p = V(sgnPow(cosf(a), .7f) * L * k, .53f, sgnPow(sinf(a), .7f) * .40f * k); return p + UP * (.05f * patch(p, 6, sd, 2)); }, [&](float, float, vec3 p, vec3) { return mix(B, WHITISH, smooth(.40f, .6f, patch(p, 6, sd, 2))); });
        for (int i = 0; i < 4; i++) hose(m, { V((i & 1 ? 1 : -1) * L * .60f, .18f, i & 2 ? .22f : -.22f), V((i & 1 ? 1 : -1) * L * .72f, .08f, i & 2 ? .28f : -.28f), V((i & 1 ? 1 : -1) * L * .70f, 0, i & 2 ? .30f : -.30f) }, { .035f, .025f, .045f }, y.n(8, 4), BRASS);
        hose(m, curve({ V(L * .85f, .0f, .46f), V(L * .85f, .85f, .46f), V(L * .85f, .95f, .30f), V(L * .85f, .80f, .22f) }, y.n(5, 2)), { .016f }, y.n(7, 4), BRASS);
        const float sx = -L - .75f; // the basin with its mirror, and what else belongs here
        turned(m, V(sx, 0, .2f), UP, { { 0, .14f, A }, { .05f, .10f, A }, { .6f, .08f, A }, { .68f, .16f, A }, { .82f, .28f, A }, { .84f, .28f, A }, { .84f, .24f, A }, { .74f, .10f, A * .85f }, { .73f, 0, A * .7f } }, y.n(24, 9));
        hose(m, { V(sx, .83f, .42f), V(sx, .95f, .42f), V(sx, .95f, .28f) }, { .014f }, y.n(6, 4), BRASS), slab(y, sx - .30f, sx + .30f, 1.15f, 1.85f, .46f, .50f, C), m.quad(V(sx - .26f, 1.19f, .455f), V(sx + .26f, 1.19f, .455f), V(sx + .26f, 1.81f, .455f), V(sx - .26f, 1.81f, .455f), V(.62f, .74f, .80f), -EZ);
        glim(y, V(sx - .2f, 1.95f, .42f), .05f, GLOWARM), glim(y, V(sx + .2f, 1.95f, .42f), .05f, GLOWARM);
        const float tx = L + .75f;
        turned(m, V(tx, 0, -.02f), UP, { { 0, .13f, A }, { .2f, .12f, A }, { .34f, .19f, A }, { .40f, .21f, A }, { .40f, .13f, A }, { .30f, .08f, A * .8f }, { .29f, 0, V(.60f, .74f, .80f) } }, y.n(22, 9)), slab(y, tx - .22f, tx + .22f, .40f, .82f, .22f, .42f, A), slab(y, tx - .23f, tx + .23f, .82f, .86f, .20f, .43f, A * 1.04f);
        pillow(m, V(tx, .62f, .17f), EX * .20f, UP * .22f, EZ * .02f, .6f, y.n(16, 7), y.n(8, 4), C), turned(m, V(tx + .36f, .55f, .3f), EX, { { -.05f, .055f, WHITISH }, { .05f, .055f, WHITISH }, { .05f, 0, PINE } }, y.n(14, 6)), donut(m, V(tx + .36f, .55f, .3f), EZ, UP, .035f, .018f, y.n(12, 6), 4, [&](vec3) { return WHITISH; });
        slab(y, -L * .5f, L * .5f, 0, .02f, -1.0f, -.5f, C);
        if (y.busy > .1f) orb(m, V(-L * .3f, .62f, .05f), .055f, y.n(10, 6), y.n(8, 4), [&](vec3) { return V(.96f, .78f, .14f); }), orb(m, V(-L * .33f, .70f, .03f), .035f, y.n(9, 5), y.n(7, 4), [&](vec3) { return V(.96f, .78f, .14f); }), hose(m, { V(-L * .36f, .70f, .02f), V(-L * .40f, .695f, .01f) }, { .012f, .006f }, y.n(5, 3), V(.92f, .44f, .12f));
    } else if (what == HO_TABLE) {
        const int k = tmax(1, tmin(many, 6));
        const float X = (k * .32f + .35f) * W;
        slab(y, -X, X, .71f, .75f, -.42f, .42f, A), slab(y, -X * .92f, X * .92f, .63f, .71f, -.36f, .36f, A * .85f);
        for (int i = 0; i < 4; i++) turned(m, V((i & 1 ? 1 : -1) * X * .88f, 0, i & 2 ? .34f : -.34f), UP, { { 0, .022f, A * .8f }, { .2f, .035f, A * .85f }, { .23f, .025f, A * .85f }, { .55f, .04f, A * .85f }, { .63f, .04f, A * .85f } }, y.n(10, 5));
        for (int i = 0; i < k; i++) for (int g = -1; g <= 1; g += 2) {
            const float x = (i - (k - 1) * .5f) * .64f * W;
            chairAt(y, V(x, 0, g * (.58f + .12f * S(i, g + 2))), g > 0 ? -PI / 2 : PI / 2, B);
            if (y.busy < .1f) continue;
            turned(m, V(x, .75f, g * .24f), UP, { { 0, .07f, WHITISH }, { .012f, .12f, WHITISH }, { .007f, 0, WHITISH * .96f } }, y.n(18, 7)), turned(m, V(x + .18f, .75f, g * .14f), UP, { { 0, .03f, V(.75f, .86f, .90f) }, { .004f, .006f, V(.75f, .86f, .90f) }, { .06f, .006f, V(.75f, .86f, .90f) }, { .10f, .032f, V(.62f, .10f, .16f) }, { .15f, .028f, V(.78f, .88f, .92f) } }, y.n(10, 5));
            if (fine) for (int e = -1; e <= 1; e += 2) slab(y, x + e * .15f - .006f, x + e * .15f + .006f, .75f, .755f, g * .24f - .08f, g * .24f + .08f, CHROME);
        }
        turned(m, V(0, .75f, 0), UP, { { 0, .05f, C }, { .10f, .075f, C }, { .20f, .04f, C }, { .22f, .05f, C }, { .2f, 0, INKY } }, y.n(16, 7));
        for (int i = 0; i < (int)(9 * y.busy); i++) { const vec3 p = V(0, .95f, 0) + round_(i * GOLD) * .11f + UP * (.10f + .12f * S(i, 8)); hose(m, { V(0, .92f, 0), p }, { .004f }, 3, LEAF, false), orb(m, p, .035f, y.n(7, 4), y.n(5, 3), [&](vec3 d) { return (i % 3 ? V(.90f, .46f, .54f) : V(.96f, .86f, .50f)) * (.8f + .2f * d.y); }); }
        hose(m, { V(0, 2.4f, 0), V(0, 1.75f, 0) }, { .008f }, y.n(5, 3), INKY), turned(m, V(0, 1.55f, 0), UP, { { 0, .22f, C }, { .12f, .14f, C }, { .2f, .03f, C }, { .2f, 0, C } }, y.n(22, 9)), glim(y, V(0, 1.58f, 0), .06f, GLOWARM);
    } else if (what == HO_WASH) {
        const int k = tmin(many, 6);
        for (int i = 0; i < k; i++) {
            const vec3 o = V((i - (k - 1) * .5f) * .64f * W, 0, 0), c = o + V(0, .42f, -.30f);
            slab(y, o.x - .30f * W, o.x + .30f * W, .03f, .85f, -.30f, .30f, A), slab(y, o.x - .305f * W, o.x + .305f * W, .83f, .87f, -.31f, .31f, A * 1.04f), slab(y, o.x - .28f * W, o.x + .28f * W, 0, .03f, -.28f, .28f, INKY);
            turned(m, c, -EZ, { { 0, .22f, CHROME }, { .035f, .215f, CHROME }, { .035f, .17f, CHROME * .8f }, { .01f, .165f, INKY } }, y.n(28, 10));
            net(m, y.n(28, 10), y.n(7, 3), true, -EZ, [&](float u, float t) { const float a = u * 2 * PI; return c - EZ * (.012f + .035f * sinf(t * PI * .5f)) + (EX * cosf(a) + UP * sinf(a)) * (.166f * (1 - t)); }, [&](float, float t, vec3 p, vec3) { const float a = atan2f(p.y - c.y, p.x - c.x), s = sinf(a * 2 + (1 - t) * 5 + i); return p.y > c.y + .06f ? V(.30f, .38f, .44f) : s > .3f ? B : s > -.3f ? WHITISH * .85f : C; }); // it goes round and round
            slab(y, o.x - .27f * W, o.x - .08f * W, .72f, .80f, -.315f, -.30f, A * .92f), turned(m, o + V(.0f, .755f, -.30f), -EZ, { { 0, .035f, CHROME }, { .025f, .032f, CHROME }, { .025f, 0, CHROME } }, y.n(16, 7));
            m.glow = y.lit, slab(y, o.x + .10f * W, o.x + .25f * W, .735f, .785f, -.305f, -.30f, y.lit ? V(.35f, .95f, 1) : INKY), m.glow = false;
            if (i % 2 && y.busy > .1f) turned(m, o + V(0, .87f, 0), UP, { { 0, .17f, PINE }, { .2f, .23f, PINE }, { .2f, .21f, PINE * .8f }, { .15f, 0, B } }, y.n(16, 7)); else if (y.busy > .1f) bottle(y, o + V(-.15f, .87f, .1f), .26f, C, WHITISH), bottle(y, o + V(.02f, .87f, .14f), .22f, B, WHITISH);
        }
    } else { // more books than fit
        const int rows = 5, k = tmax(1, tmin(many, 5));
        const float w = .9f * W, H = 2.1f, X = k * w * .5f;
        for (int i = 0; i <= k; i++) slab(y, -X + i * w - .015f, -X + i * w + .015f, 0, H, -.15f, .15f, A);
        slab(y, -X, X, 0, H, .135f, .15f, A * .8f);
        for (int j = 0; j <= rows; j++) slab(y, -X, X, .06f + (H - .08f) * j / rows - .012f, .06f + (H - .08f) * j / rows + .012f, -.15f, .15f, A * 1.03f);
        for (int s = 0; s < k; s++)
            for (int j = 0; j < rows; j++) {
                const float y0 = .072f + (H - .08f) * j / rows, x0 = -X + s * w + .02f, gap = (H - .08f) / rows - .03f;
                float x = x0;
                const float end = x0 + (w - .04f) * (.55f + .45f * S(s * 9 + j, 1));
                for (int i = 0; x < end && i < 40; i++) {
                    const int id = s * 500 + j * 60 + i;
                    const float t = (.018f + .030f * S(id, 2)) * (fine ? 1 : 3), h = gap * (.62f + .32f * S(id, 3)), d = .10f + .03f * S(id, 4);
                    const vec3 col = S(id, 5) < .3f ? B : S(id, 5) < .5f ? C : paintOf(id, sd, y);
                    if (x + t > x0 + w - .04f) break;
                    slab(y, x, x + t - .002f, y0, y0 + h, -d, .10f, col);
                    if (fine && S(id, 6) < .5f) slab(y, x, x + t - .002f, y0 + h * .72f, y0 + h * .80f, -d - .002f, -d, BRASS);
                    x += t;
                }
                if (y.busy > .1f && x < x0 + w - .25f) { if (S(s * 9 + j, 7) < .5f) turned(m, V(x + .12f, y0, -.02f), UP, { { 0, .04f, C }, { .06f, .07f, C }, { .14f, .03f, C }, { .15f, 0, C } }, y.n(12, 6)); else turned(m, V(x + .12f, y0, -.03f), UP, { { 0, .035f, V(.72f, .38f, .24f) }, { .07f, .05f, V(.72f, .38f, .24f) }, { .06f, 0, V(.26f, .19f, .13f) } }, y.n(10, 5)), tuft(y, V(x + .12f, y0 + .06f, -.03f), gap * .7f, LEAF * 1.2f); }
            }
    }
    wear(m, v[SF_WORN] * (what == HO_FENCE || what == HO_SHED ? 1 : .9f), sd, V(.44f, .38f, .28f));
    landed(m, out, v[SF_SIZE], sd);
}
