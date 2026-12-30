// growworks.h - industry and energy: refineries, silos, halls, furnaces, power stations, dams, substations, rigs. Included by growdeep.h,
// inside its namespace, after growspace.h, whose Yard and tools it uses. growmake.h goes on with factories and homes, growsolid.h with
// geometry. Everything looks toward -z and is built in meters; landed turns it round and makes it as big as it was asked for.
#pragma once

enum { K_INDUSTRY = 38, K_ENERGY = 39, K_FACTORY = 40, K_HOME = 41, K_SOLID = 42 }; // their places among the kinds

// ---- tools
static const vec3 INKY = { .075f, .08f, .09f }, GLOWARM = { 1, .88f, .62f }, STEEL = { .56f, .58f, .61f }, CONCRETE = { .62f, .61f, .58f }, WHITISH = { .90f, .90f, .88f };
static void slab(Yard& y, float x0, float x1, float y0, float y1, float z0, float z1, vec3 col) { // a box from side to side
    brick(y.m, V((x0 + x1) * .5f, (y0 + y1) * .5f, (z0 + z1) * .5f), EX * (fabsf(x1 - x0) * .5f), UP * (fabsf(y1 - y0) * .5f), EZ * (fabsf(z1 - z0) * .5f), col);
}
static void glim(Yard& y, vec3 p, float s, vec3 col) {
    y.m.glow = y.lit;
    orb(y.m, p, s, y.n(8, 4), y.n(6, 3), [&](vec3) { return y.lit ? col : col * .4f; });
    y.m.glow = false;
}
static void collar(Yard& y, vec3 p, vec3 d, float R, vec3 col) { // two pipes bolted together
    if (y.fine) turned(y.m, p, d, { { -R * .22f, R, col }, { -R * .22f, R * 1.32f, col * 1.05f }, { R * .22f, R * 1.32f, col }, { R * .22f, R, col } }, 10);
}
static void piped(Yard& y, const std::vector<vec3>& p, float R, vec3 col, bool joints = true) { // a pipe with round bends through these points
    std::vector<vec3> l = { p[0] };
    for (size_t i = 1; i + 1 < p.size(); i++) {
        const vec3 a = p[i - 1] - p[i], b = p[i + 1] - p[i];
        const float k = tmin(R * 2.4f, tmin(len(a), len(b)) * .46f);
        if (k < 1e-3f || !y.fine) {
            l.push_back(p[i]);
            continue;
        }
        const vec3 s = p[i] + norm(a) * k, e = p[i] + norm(b) * k;
        for (int j = 0; j <= 4; j++) l.push_back(mix(mix(s, p[i], j * .25f), mix(p[i], e, j * .25f), j * .25f));
        if (joints) collar(y, s, norm(a), R, col * .85f), collar(y, e, norm(b), R, col * .85f);
    }
    l.push_back(p.back());
    hose(y.m, l, { R }, y.n(10, 4), col);
}
static void guard(Yard& y, const std::vector<vec3>& p, float h, vec3 col) { // a handrail
    if (!y.fine) return;
    for (size_t i = 0; i < p.size(); i++) {
        bar(y.m, p[i], p[i] + UP * h, .035f, 3, col);
        if (i + 1 < p.size()) bar(y.m, p[i] + UP * h, p[i + 1] + UP * h, .035f, 3, col), bar(y.m, p[i] + UP * (h * .5f), p[i + 1] + UP * (h * .5f), .025f, 3, col);
    }
}
static std::vector<vec3> circle(vec3 c, float R, int n, float from = 0, float to = 2 * PI) {
    std::vector<vec3> p;
    for (int i = 0; i <= n; i++) p.push_back(c + round_(lerpf(from, to, i / (float)n)) * R);
    return p;
}
static void walkway(Yard& y, vec3 c, float R0, float R1, vec3 deck, vec3 rail) { // a platform round something
    turned(y.m, c, UP, { { -.12f, R0, deck * .7f }, { -.12f, R1, deck }, { 0, R1, deck }, { 0, R0, deck } }, y.n(14, 8));
    guard(y, circle(c, R1 * .97f, 10), 1.05f, rail);
}
static void rungs(Yard& y, vec3 foot, float H, vec3 out, float w, vec3 col) { // a ladder on a wall that looks along out
    if (!y.fine) return;
    const vec3 s = norm(cross(UP, out)) * (w * .5f);
    bar(y.m, foot - s, foot - s + UP * H, .035f, 3, col), bar(y.m, foot + s, foot + s + UP * H, .035f, 3, col);
    const int n = tmin(40, (int)(H / .45f));
    for (int i = 0; i < n; i++) bar(y.m, foot - s + UP * ((i + .5f) * H / n), foot + s + UP * ((i + .5f) * H / n), .022f, 3, col);
}
static void vessel(Yard& y, vec3 c, float R, float H, int top, vec3 col, vec3 band) { // a tank that stands. top: 0 flat, 1 a cone, 2 a dome
    std::vector<Turn> p = { { 0, 0, col * .6f }, { 0, R * 1.02f, col * .7f }, { H * .02f, R * 1.02f, col }, { H * .02f, R, col }, { H * .62f, R, band }, { H * .74f, R, col }, { H, R, col * .9f } };
    if (top == 1) p.push_back({ H + R * .32f, R * .06f, col * .8f }), p.push_back({ H + R * .36f, 0, col });
    else if (top == 2) for (int i = 1; i <= y.n(6, 3); i++) { const float a = PI * .5f * i / y.n(6, 3); p.push_back({ H + R * .55f * sinf(a), R * cosf(a), col }); }
    else p.push_back({ H - .1f, R * .97f, col * .8f }), p.push_back({ H - .1f, 0, col * .8f });
    turned(y.m, c, UP, p, y.n(28, 10));
    if (y.fine) for (float t : { .25f, .5f, .98f }) donut(y.m, c + UP * (H * t), EX, EZ, R * 1.005f, R * .012f + .03f, 28, 4, [&](vec3) { return col * .8f; });
}
static void panes(Yard& y, vec3 o, vec3 X, vec3 Y, vec3 out, int nx, int ny, vec3 glass, float often = .35f) { // rows of windows from the lower left corner on
    if (!y.fine) nx = tmax(1, nx / 3), ny = tmax(1, (ny + 1) / 2);
    for (int j = 0; j < ny; j++)
        for (int i = 0; i < nx; i++) {
            const vec3 p = o + X * ((i + .5f) / nx) + Y * ((j + .5f) / ny) + out * .035f, a = X * (.39f / nx), b = Y * (.37f / ny);
            const bool on = y.lit && y.r() < often;
            y.m.glow = on;
            y.m.quad(p - a - b, p + a - b, p + a + b, p - a + b, on ? GLOWARM * y.r(.75f, 1) : glass * y.r(.7f, 1.15f), out);
            y.m.glow = false;
        }
}
static void ribs(Yard& y, vec3 o, vec3 X, vec3 Y, vec3 out, int n, float deep, vec3 col) { // corrugated sheet over a wall
    if (!y.fine) return;
    for (int i = 0; i < n; i++) {
        const vec3 p = o + X * ((i + .28f) / n), q = o + X * ((i + .72f) / n), t = X * (.12f / n);
        y.m.quad(p + t + out * deep, q - t + out * deep, q - t + Y + out * deep, p + t + Y + out * deep, col * 1.04f, out);
        y.m.quad(p, p + t + out * deep, p + t + Y + out * deep, p + Y, col * .82f, out - norm(X));
        y.m.quad(q, q - t + out * deep, q - t + Y + out * deep, q + Y, col * .90f, out + norm(X));
    }
}
static void truss(Yard& y, vec3 a, vec3 b, float w, float h, int n, float r, vec3 col) { // a lattice beam: four chords with braces between them
    const vec3 d = norm(b - a), s = norm(cross(fabsf(d.y) < .9f ? UP : EX, d)) * (w * .5f), u = norm(cross(d, s)) * (h * .5f);
    if (!y.fine) n = tmax(2, n / 3);
    const vec3 c[4] = { s + u, s - u, -s - u, -s + u };
    for (int k = 0; k < 4; k++) {
        bar(y.m, a + c[k], b + c[k], r * 1.5f, y.n(4, 3), col);
        for (int i = 0; i < n; i++) {
            const vec3 p = mix(a, b, i / (float)n), q = mix(a, b, (i + 1) / (float)n);
            bar(y.m, p + c[(k + i) % 4], q + c[(k + i + 1) % 4], r, 3, col * .92f);
            if (y.fine) bar(y.m, p + c[k], p + c[(k + 1) % 4], r, 3, col * .86f);
        }
    }
}
static void billow(Yard& y, vec3 o, vec3 lean, float high, float w0, float w1, u32 s, vec3 a, vec3 b, int nu, int nt) { // steam or smoke, in one puffy skin
    net(y.m, nu, nt, true, BODY, [&](float u, float t) {
        const vec3 d = round_(2 * PI * u), q = d * (1.3f + t) + UP * (t * high / tmax(.1f, w1) * .9f) + V(40, 40, 40);
        const float R = lerpf(w0, w1, powf(t, .8f)) * sqrtf(tmax(0.0f, 1 - powf(t, 6))), puff = fabsf(noise(q, s) * 2 - 1) * .8f + fabsf(noise(q * 2.1f, s + 7) * 2 - 1) * .4f;
        return o + d * (R * lerpf(1, .55f + 1.0f * puff, smooth(0, .15f, t))) + UP * (high * t) + lean * (t * t);
    }, [&](float, float t, vec3 p, vec3 nn) { return mix(a, b, clampf(.45f + .45f * nn.y + .15f * t, 0, 1)) * (.88f + .14f * noise(p * (2 / tmax(.1f, w1)) + V(20, 20, 20), s)); });
}
static void insulator(Yard& y, vec3 p, vec3 d, float L, float R, vec3 col) { // china in rings
    const int n = y.n(4, 1);
    std::vector<Turn> t = { { 0, R * .5f, col } };
    for (int i = 0; i < n; i++) t.push_back({ L * (i + .35f) / n, R, col }), t.push_back({ L * (i + .6f) / n, R * .45f, col * .8f });
    t.push_back({ L, R * .45f, STEEL }), t.push_back({ L, 0, STEEL });
    turned(y.m, p, d, t, y.n(8, 3));
}
static void transformer(Yard& y, vec3 o, float s) { // 3 wide, 3 high and a bit
    const vec3 A = y.A, C = y.C;
    slab(y, o.x - 1.5f * s, o.x + 1.5f * s, o.y, o.y + .25f * s, o.z - 1.2f * s, o.z + 1.2f * s, CONCRETE);
    slab(y, o.x - 1.1f * s, o.x + 1.1f * s, o.y + .25f * s, o.y + 2.1f * s, o.z - .7f * s, o.z + .7f * s, A);
    slab(y, o.x - 1.18f * s, o.x + 1.18f * s, o.y + 2.0f * s, o.y + 2.12f * s, o.z - .78f * s, o.z + .78f * s, A * .8f);
    const int fins = y.n(9, 3);
    for (int g = -1; g <= 1; g += 2)
        for (int i = 0; i < fins; i++) brick(y.m, o + V((-.9f + 1.8f * (i + .5f) / fins) * s, 1.15f * s, g * .93f * s), EX * (.035f * s * (y.fine ? 1 : 3)), UP * (.68f * s), EZ * (.24f * s), A * .86f);
    turned(y.m, o + V(-.9f, 2.6f, .35f) * s, EX, { { 0, 0, A }, { 0, .26f * s, A }, { 1.8f * s, .26f * s, A * .9f }, { 1.8f * s, 0, A } }, y.n(14, 6));
    for (int i = 0; i < 3; i++) insulator(y, o + V((-.7f + .7f * i) * s, 2.1f * s, -.3f * s), norm(V((i - 1) * .25f, 1, -.15f)), 1.05f * s, .13f * s, V(.46f, .24f, .17f));
    if (y.fine) {
        slab(y, o.x + .35f * s, o.x + .85f * s, o.y + .8f * s, o.y + 1.5f * s, o.z - 1.32f * s, o.z - .7f * s, C);
        slab(y, o.x + .5f * s, o.x + .7f * s, o.y + 1.1f * s, o.y + 1.3f * s, o.z - 1.35f * s, o.z - 1.32f * s, V(.95f, .78f, .10f));
    }
}
static void valve(Yard& y, vec3 p, vec3 d, float R, vec3 col) { // with a wheel to turn it. d: where the wheel looks
    orb(y.m, p, R * 1.5f, y.n(10, 5), y.n(7, 3), [&](vec3) { return y.C; });
    if (!y.fine) return;
    bar(y.m, p, p + d * (R * 3.6f), R * .28f, 6, STEEL);
    const Axes f = axes(d);
    donut(y.m, p + d * (R * 3.6f), f.x, f.y, R * 1.5f, R * .16f, 14, 5, [&](vec3) { return col; });
    for (int i = 0; i < 4; i++) bar(y.m, p + d * (R * 3.6f), p + d * (R * 3.6f) + f.at(i * PI / 2) * (R * 1.5f), R * .10f, 3, col);
}
static void crate20(Yard& y, vec3 o, vec3 along, vec3 col, float L = 6.06f) { // a shipping container, o: the middle of its floor
    const vec3 s = norm(cross(UP, along)), c = o + UP * 1.3f;
    brick(y.m, c, along * (L * .5f - .04f), UP * 1.25f, s * 1.18f, col * .92f);
    for (int g = -1; g <= 1; g += 2) {
        ribs(y, c - along * (L * .47f) + s * (g * 1.18f) - UP * 1.14f, along * (L * .94f), UP * 2.28f, s * (float)g, (int)(L * 2.4f), .045f, col);
        if (y.fine) for (int k = -1; k <= 1; k += 2) brick(y.m, c + along * (k * L * .49f) + s * (g * 1.17f), along * .08f, UP * 1.3f, s * .07f, col * .8f), brick(y.m, c + UP * (k * 1.25f) + s * (g * 1.19f), along * (L * .5f), UP * .07f, s * .05f, col * .8f);
    }
    if (y.fine) for (int i = 0; i < 4; i++) bar(y.m, c - along * (L * .5f + .03f) + s * (-.9f + .6f * i) - UP * 1.1f, c - along * (L * .5f + .03f) + s * (-.9f + .6f * i) + UP * 1.1f, .035f, 4, V(.75f, .75f, .73f));
}
static vec3 paintOf(int i, u32 sd, const Yard& y) { // what containers, crates and cars come in
    static const vec3 P[] = { { .60f, .22f, .16f }, { .16f, .34f, .52f }, { .24f, .42f, .30f }, { .78f, .52f, .16f }, { .70f, .70f, .68f }, { .34f, .36f, .40f } };
    const float w = spot(i, 7, 7, sd);
    return (w < .25f ? y.A : w < .45f ? y.B : P[(int)(spot(i, 8, 7, sd) * 5.99f)]) * (.85f + .2f * spot(i, 9, 7, sd));
}

// ---- industry
static const char* const WORKS[] = { "refinery columns", "storage tanks", "gas spheres", "pipe bridge", "silos", "sawtooth hall", "warehouse", "blast furnace", "chimneys", "containers", "container crane", "dust filter", "water tower", "settling basins", "flare", "oil drums", "ore heap and stacker" };
enum { IN_COLUMNS, IN_TANKS, IN_SPHERES, IN_RACK, IN_SILOS, IN_HALL, IN_STORE, IN_BLAST, IN_STACKS, IN_BOXES, IN_CRANE, IN_FILTER, IN_WATER, IN_BASIN, IN_FLARE, IN_DRUMS, IN_HEAP };
static const Knob INDUSTRY[] = {
    { "what", 0, 16, 1, 0, WORKS },
    { "size, m", .5f, 400, .5f, 0, 0 },
    { "how many", 1, 20, 1, 0, 0 },
    { "width", .5f, 2, .01f, 0, 0 },
    { "bolted on", 0, 2, .01f, "looks", 0 },
    { "rust and dirt", 0, 1, .01f, 0, 0 },
    { "lights, fire, steam", 0, 1, 1, 0, NOYES },
};
static void industry(const Made& q, Mold& out, bool fine) {
    const float* v = q.v;
    const int what = (int)v[SF_WHAT], many = (int)v[SF_MANY];
    const float W = v[SF_WIDE];
    const u32 sd = q.seed;
    Mold m;
    m.keep = out.keep;
    Rng r(sd, 120);
    Yard y = { m, r, fine, v[SF_LIT] > .5f, v[SF_BUSY], q.c[0], q.c[1], q.c[2] };
    const vec3 A = y.A, B = y.B, C = y.C, RED = V(1, .22f, .14f), GLASS = V(.24f, .34f, .40f), YEL = V(.90f, .70f, .12f);
    auto S = [&](int i, int j) { return spot(i, j, 5, sd); };
    if (what == IN_COLUMNS) {
        const int k = tmin(many, 9);
        const float len_ = k * 4.8f;
        slab(y, -len_ * .5f - 2, len_ * .5f + 2, -.3f, 0, -6, 6, CONCRETE * .9f);
        for (int i = 0; i < k; i++) {
            const float H = 13 + 15 * S(i, 1), R = (.75f + .75f * S(i, 2)) * W, x = (i - (k - 1) * .5f) * 4.8f;
            const vec3 o = V(x, 0, .5f + 1.2f * (S(i, 3) - .5f));
            turned(m, o, UP, { { 0, R * 1.15f, C * .7f }, { 1.6f, R, C }, { 1.7f, R, A }, { H * .5f, R, i % 3 == 1 ? B : A * .95f }, { H * .58f, R, A }, { H * .72f, R * .82f, A * .97f }, { H, R * .82f, A }, { H + R * .4f, R * .6f, A }, { H + R * .62f, 0, A } }, y.n(20, 9));
            if (fine) for (int j = 1; j < 5; j++) donut(m, o + UP * (H * j / 6), EX, EZ, R * (j > 3 ? .90f : 1.01f), .05f, 14, 3, [&](vec3) { return A * .78f; });
            const int decks = tmax(1, (int)(H / 7.5f));
            for (int j = 0; j < decks; j++) {
                const float h = 4.5f + (H - 5.5f) * j / tmax(1, decks - 1);
                walkway(y, o + UP * h, R * .8f, R + 1.0f, C, YEL);
                if (j + 1 < decks) rungs(y, o + UP * h + round_(j * 2.4f) * (R + .18f), (H - 5.5f) / tmax(1, decks - 1) + 1, round_(j * 2.4f), .5f, YEL);
            }
            const float side = i % 2 ? 1.0f : -1.0f, pr = .16f + .12f * S(i, 4); // what leaves at the top comes down its side
            piped(y, { o + UP * (H + R * .5f), o + UP * (H + 1.7f), o + V(side * (R + 1.35f), H + 1.7f, 0), o + V(side * (R + 1.35f), 3.6f, 0), V(x + side * (R + 1.35f), 3.6f, 3.6f) }, pr, i % 3 ? A * .85f : B, k < 5);
            can(y, V(x - 1.7f, 1.7f, -4), V(x + 1.7f, 1.7f, -4), .62f * W, i % 2 ? A : C, 3); // heat exchangers in front
            for (int g = -1; g <= 1; g += 2) slab(y, x + g * 1.0f - .15f, x + g * 1.0f + .15f, 0, 1.3f, -4.45f, -3.55f, CONCRETE);
            piped(y, { V(x + .8f, 2.2f, -4), V(x + .8f, 3.0f, -4), V(x + .8f, 3.0f, o.z - R * .8f) }, .11f, A * .8f);
            if (i % 2 == 0) glim(y, o + UP * (H + R * .62f + .2f), .16f, RED);
        }
        for (int j = 0; j < 4; j++) piped(y, { V(-len_ * .5f - 1.5f, 3.5f + .02f * j, 3.0f + .5f * j), V(len_ * .5f + 1.5f, 3.5f + .02f * j, 3.0f + .5f * j) }, .13f + .05f * (j % 3), j == 2 ? B : A * (.75f + .08f * j), false);
        for (int i = 0; i <= k; i++)
            for (float z : { 2.6f, 5.0f }) slab(y, (i - k * .5f) * 4.8f - .1f, (i - k * .5f) * 4.8f + .1f, 0, 3.3f, z - .1f, z + .1f, C);
        for (int i = 0; i <= k; i++) slab(y, (i - k * .5f) * 4.8f - .12f, (i - k * .5f) * 4.8f + .12f, 3.1f, 3.3f, 2.5f, 5.1f, C);
        for (int i = 0; i < k; i++) valve(y, V((i - (k - 1) * .5f) * 4.8f, 3.5f, 3.0f), UP, .17f, RED * .8f);
    } else if (what == IN_TANKS || what == IN_SPHERES) {
        const bool ball = what == IN_SPHERES;
        const int k = tmin(many, 9), per = k < 4 ? k : 3, rows = (k + per - 1) / per;
        const float R = (ball ? 4.4f : 6.0f) * W, gap = R * 2.6f;
        slab(y, -per * gap * .5f - 1, per * gap * .5f + 1, -.3f, 0, -rows * gap * .5f - 1, rows * gap * .5f + 1, CONCRETE * .85f);
        for (int g = -1; g <= 1; g += 2) { // whatever leaks stays inside
            slab(y, -per * gap * .5f - 1, per * gap * .5f + 1, 0, .9f, g * (rows * gap * .5f + 1) - .15f, g * (rows * gap * .5f + 1) + .15f, CONCRETE);
            slab(y, g * (per * gap * .5f + 1) - .15f, g * (per * gap * .5f + 1) + .15f, 0, .9f, -rows * gap * .5f - 1, rows * gap * .5f + 1, CONCRETE);
        }
        for (int i = 0; i < k; i++) {
            const vec3 c = V((i % per - (per - 1) * .5f) * gap, 0, (i / per - (rows - 1) * .5f) * gap);
            const float H = ball ? R * 1.35f : 8.5f + 2.5f * S(i, 1);
            if (ball) {
                orb(m, c + UP * H, R, y.n(30, 10), y.n(18, 7), [&](vec3 d) { return fabsf(d.y) < .06f ? B : A * (.90f + .10f * d.y); });
                for (int j = 0; j < 8; j++) {
                    const vec3 d = round_(j * PI / 4 + PI / 8), e = round_((j + 1) * PI / 4 + PI / 8);
                    hose(m, { c + d * (R * .98f), c + d * (R * .98f) + UP * H }, { R * .055f }, y.n(8, 4), C);
                    if (fine) bar(m, c + d * (R * .98f) + UP * .4f, c + e * (R * .98f) + UP * (H * .8f), .06f, 4, C * .9f), bar(m, c + e * (R * .98f) + UP * .4f, c + d * (R * .98f) + UP * (H * .8f), .06f, 4, C * .9f);
                }
                walkway(y, c + UP * (H + R * .99f), 0, R * .26f, C, YEL);
                piped(y, { c + UP * (H - R), c + UP * .7f, c + V(0, .7f, -R * 1.25f) }, .20f, B);
            } else {
                vessel(y, c, R, H, i % 3 == 2 ? 2 : 1, A, i % 2 ? B : A * .96f);
                guard(y, circle(c + UP * H, R * .98f, 18), 1.0f, YEL);
                piped(y, { c + V(R * .6f, .6f, -R * .8f), c + V(R * .6f, .6f, -R * 1.22f), c + V(-R * .4f, .6f, -R * 1.22f) }, .22f, B);
            }
            const int steps = fine ? 30 : 0; // stairs that wind up its side
            for (int j = 0; j < steps; j++) {
                const float a = 1.9f + j * (ball ? .085f : .075f), t = (j + .5f) / steps, rr = ball ? R * sqrtf(tmax(.04f, 1 - powf(t * 1.35f - .38f, 2))) : R, h = ball ? H * .75f * t + (H + R * .98f) * t * t * .43f : H * t;
                const vec3 d = round_(a), s = V(-d.z, 0, d.x);
                brick(m, c + d * (rr + .45f) + UP * h, d * .42f, UP * .04f, s * .24f, C);
                if (j % 3 == 0) bar(m, c + d * (rr + .85f) + UP * h, c + d * (rr + .85f) + UP * (h + 1), .03f, 3, YEL);
            }
            valve(y, c + V(R * .1f, ball ? .7f : .6f, -R * 1.22f), UP, .22f, RED * .8f);
        }
    } else if (what == IN_RACK) {
        const int k = tmax(2, tmin(many, 12));
        const float L = k * 5.5f, w = 2.6f * W;
        for (int i = 0; i <= k; i++) {
            const float x = -L * .5f + i * 5.5f;
            for (int g = -1; g <= 1; g += 2) slab(y, x - .16f, x + .16f, 0, 6.9f, g * w - .16f, g * w + .16f, C), slab(y, x - .4f, x + .4f, -.1f, .25f, g * w - .4f, g * w + .4f, CONCRETE);
            for (float h : { 4.6f, 6.6f }) slab(y, x - .13f, x + .13f, h, h + .28f, -w - .3f, w + .3f, C);
            if (i < k && i % 3 == 0) for (int g = -1; g <= 1; g += 2) bar(m, V(x, .3f, g * w), V(x + 5.5f, 4.6f, g * w), .06f, y.n(5, 3), C), bar(m, V(x + 5.5f, .3f, g * w), V(x, 4.6f, g * w), .06f, y.n(5, 3), C);
        }
        for (int g = -1; g <= 1; g += 2) for (float h : { 4.75f, 6.75f }) slab(y, -L * .5f, L * .5f, h - .1f, h + .1f, g * w - .07f, g * w + .07f, C * .9f);
        for (int lv = 0; lv < 2; lv++) {
            float z = -w + .45f;
            for (int j = 0; z < w - .3f && j < 12; j++) {
                const float R = .10f + .26f * powf(S(j, lv), 2), h = (lv ? 6.88f : 4.88f) + R;
                z += R;
                const vec3 col = S(j, lv + 4) < .22f ? B : S(j, lv + 4) < .36f ? YEL * .9f : A * (.68f + .32f * S(j, lv + 8));
                if (j % 4 == 1 && fine) { // a loop, so that it can grow when it gets hot
                    const float x = (S(j, 3) - .5f) * L * .5f;
                    piped(y, { V(-L * .5f - .8f, h, z), V(x - 1.2f, h, z), V(x - 1.2f, h + 1.8f, z), V(x + 1.2f, h + 1.8f, z), V(x + 1.2f, h, z), V(L * .5f + .8f, h, z) }, R, col);
                } else piped(y, { V(-L * .5f - .8f, h, z), V(L * .5f + .8f, h, z) }, R, col);
                if (fine) for (int i = 0; i < k; i++) collar(y, V(-L * .5f + 2.6f + i * 5.5f, h, z), EX, R, col * .85f);
                z += R + .16f;
            }
        }
        piped(y, { V(-L * .22f, 4.9f, -w + .5f), V(-L * .22f, 4.9f, -w - .8f), V(-L * .22f, 0, -w - .8f) }, .17f, B);
        valve(y, V(-L * .22f, 1.5f, -w - .8f), -EZ, .2f, RED * .8f);
        guard(y, { V(-L * .5f, 6.9f, -w), V(-L * .25f, 6.9f, -w), V(0, 6.9f, -w), V(L * .25f, 6.9f, -w), V(L * .5f, 6.9f, -w) }, 1.0f, YEL);
        for (int i = 0; i < k; i += 2) glim(y, V(-L * .5f + i * 5.5f + 2.7f, 4.3f, -w), .13f, GLOWARM);
    } else if (what == IN_SILOS) {
        const int k = tmax(1, tmin(many, 12)), per = (k + 1) / 2;
        const float R = 2.7f * W, H = 17, X = per * R * 2.02f;
        for (int i = 0; i < k; i++) {
            const vec3 c = V((i / 2 - (per - 1) * .5f) * R * 2.02f, 0, k > 1 ? (i % 2 ? R : -R) * 1.01f : 0);
            const vec3 col = A * (.92f + .10f * S(i, 1));
            turned(m, c, UP, { { 0, R * 1.02f, col * .8f }, { .5f, R, col }, { H * .33f, R, col * .97f }, { H * .66f, R, col }, { H, R, col }, { H, R * .98f, C }, { H + (k < 3 ? R * .5f : .3f), k < 3 ? R * .1f : 0, C }, { H + (k < 3 ? R * .5f : .3f), 0, C } }, y.n(28, 10));
            if (fine) for (int j = 1; j < 11; j++) donut(m, c + UP * (H * j / 11), EX, EZ, R, .045f, 26, 3, [&](vec3) { return col * .84f; });
        }
        if (k > 2) { // the gallery on top that fills them
            slab(y, -X * .5f, X * .5f, H + .3f, H + 3.1f, -1.5f, 1.5f, B);
            slab(y, -X * .5f - .2f, X * .5f + .2f, H + 3.1f, H + 3.3f, -1.75f, 1.75f, C);
            for (int g = -1; g <= 1; g += 2) panes(y, V(-X * .5f, H + 1.3f, g * 1.5f), EX * X, UP * 1.2f, EZ * (float)g, per * 3, 1, GLASS), ribs(y, V(-X * .5f, H + .3f, g * 1.5f), EX * X, UP * .95f, EZ * (float)g, per * 8, .04f, B);
        }
        const float tx = -X * .5f - 2.0f; // the elevator beside them
        slab(y, tx - 1.5f, tx + 1.5f, 0, H + 6.5f, -1.6f, 1.6f, B * .95f);
        ribs(y, V(tx - 1.5f, 0, -1.6f), EX * 3, UP * (H + 6.5f), -EZ, 10, .05f, B);
        ribs(y, V(tx - 1.5f, 0, -1.6f), EZ * 3.2f, UP * (H + 6.5f), -EX, 10, .05f, B);
        slab(y, tx - 1.8f, tx + 1.8f, H + 6.5f, H + 6.8f, -1.9f, 1.9f, C);
        panes(y, V(tx - 1.2f, 3, -1.66f), EX * 2.4f, UP * (H + 2), -EZ, 1, 6, GLASS);
        slab(y, tx - .9f, tx + .9f, 0, 2.6f, -1.8f, -1.55f, C * .7f);
        for (int i = 0; i < per; i++) piped(y, { V((i - (per - 1) * .5f) * R * 2.02f, 4.2f, -R * 2.0f), V((i - (per - 1) * .5f) * R * 2.02f, 3.4f, -R * 2.35f), V((i - (per - 1) * .5f) * R * 2.02f, 1.6f, -R * 2.35f) }, .3f, C, false);
        rungs(y, V(X * .5f + .12f, 0, k > 1 ? -R : 0), H, EX, .6f, YEL);
        glim(y, V(tx, H + 7.1f, 0), .2f, RED);
    } else if (what == IN_HALL || what == IN_STORE) {
        const bool saw = what == IN_HALL;
        const int k = tmin(many, 10);
        const float X = saw ? 9.0f * W : k * 5.2f * .5f + 3, Z = saw ? k * 3.4f : 13.0f * W, H = saw ? 7.0f : 8.5f;
        slab(y, -X, X, 0, H, -Z, Z, A);
        slab(y, -X - .06f, X + .06f, 0, 1.0f, -Z - .06f, Z + .06f, C);
        for (int g = -1; g <= 1; g += 2) {
            ribs(y, V(-X, saw ? 5.2f : 4.9f, g * Z), EX * (2 * X), UP * (H - (saw ? 5.2f : 4.9f)), EZ * (float)g, (int)(X * 2.4f), .06f, saw ? A : B);
            if (saw) panes(y, V(g * X, 1.6f, -Z + .5f), EZ * (2 * Z - 1), UP * 3.2f, EX * (float)g, k * 3, 2, GLASS);
            else ribs(y, V(g * X, 1.0f, -Z), EZ * (2 * Z), UP * (H - 1), EX * (float)g, (int)(Z * 2.0f), .06f, A);
        }
        if (saw) {
            for (int i = 0; i < k; i++) { // light comes in from the north
                const float z0 = -Z + 2 * Z * i / k, z1 = -Z + 2 * Z * (i + 1) / k, h = 3.4f;
                m.quad(V(-X, H, z1), V(X, H, z1), V(X, H + h, z0 + .4f), V(-X, H + h, z0 + .4f), B, UP + EZ * .4f);
                m.quad(V(-X, H, z0), V(X, H, z0), V(X, H + h, z0 + .4f), V(-X, H + h, z0 + .4f), C * .8f, -EZ);
                panes(y, V(-X + .3f, H + .3f, z0 + .03f), EX * (2 * X - .6f), V(0, h - .6f, .34f), norm(V(0, .1f, -1)), 12, 1, V(.45f, .60f, .66f), .55f);
                for (int g = -1; g <= 1; g += 2) m.tri(V(g * X, H, z0), V(g * X, H, z1), V(g * X, H + h, z0 + .4f), A * .92f, EX * (float)g);
                if (fine) for (int j = 0; j < 9; j++) bar(m, V(-X + 2 * X * j / 8, H + .06f, z1), V(-X + 2 * X * j / 8, H + h + .06f, z0 + .4f), .05f, 3, B * .8f);
                if (i % 2) turned(m, V(X * .5f, H + 1.2f, (z0 + z1) * .5f), UP, { { 0, .55f, STEEL }, { 1.6f, .55f, STEEL }, { 1.7f, .9f, STEEL * .8f }, { 2.0f, .9f, STEEL }, { 2.4f, 0, STEEL } }, y.n(14, 6));
            }
            slab(y, -2.6f, 2.6f, 0, 4.6f, -Z - .12f, -Z, C * .6f);
            for (int j = 0; j < y.n(9, 0); j++) slab(y, -2.45f, 2.45f, .1f + j * .5f, .5f + j * .5f, -Z - .18f, -Z - .1f, B * .85f);
            slab(y, 4.0f, 5.1f, 0, 2.2f, -Z - .15f, -Z, B * .7f);
            panes(y, V(-X + .6f, 1.6f, -Z), EX * (X - 3.8f), UP * 3.0f, -EZ, 3, 2, GLASS);
            panes(y, V(5.6f, 1.6f, -Z), EX * tmax(.8f, X - 6.2f), UP * 3.0f, -EZ, 2, 2, GLASS);
            for (int g = -1; g <= 1; g += 2) glim(y, V(g * 3.0f, 5.0f, -Z - .3f), .18f, GLOWARM);
            piped(y, { V(X + .5f, 0, Z * .4f), V(X + .5f, H + 1, Z * .4f), V(X * .7f, H + 1, Z * .4f) }, .3f, STEEL);
        } else {
            slab(y, -X - .15f, X + .15f, H, H + .5f, -Z - .15f, Z + .15f, C);
            slab(y, -X, X, H + .1f, H + .52f, -Z, Z, C * .8f);
            for (int i = 0; i < k; i++) { // gates, with a rubber bumper on each side
                const float x = (i - (k - 1) * .5f) * 5.2f;
                slab(y, x - 1.7f, x + 1.7f, 1.0f, 4.3f, -Z - .10f, -Z, WHITISH * .85f);
                for (int j = 0; j < y.n(6, 0); j++) slab(y, x - 1.6f, x + 1.6f, 1.08f + j * .53f, 1.55f + j * .53f, -Z - .15f, -Z - .08f, WHITISH * (.84f + .05f * (j & 1)));
                for (int g = -1; g <= 1; g += 2) slab(y, x + g * 1.95f - .2f, x + g * 1.95f + .2f, .3f, 4.5f, -Z - .45f, -Z, INKY * 1.3f);
                slab(y, x - 2.15f, x + 2.15f, 4.4f, 4.85f, -Z - .6f, -Z, INKY * 1.3f);
                slab(y, x - 1.7f, x + 1.7f, 0, 1.0f, -Z - .7f, -Z, CONCRETE);
                glim(y, V(x, 5.6f, -Z - .35f), .16f, GLOWARM);
                if (fine) for (int j = 0; j < 6; j++) slab(y, x - 1.6f + j * .54f, x - 1.33f + j * .54f, .55f, .8f, -Z - .73f, -Z - .7f, j % 2 ? INKY : YEL);
            }
            slab(y, X - .2f, X + 3.2f, 0, 5.6f, -Z - 1.2f, -Z + 7, B); // the office
            panes(y, V(X + .1f, .9f, -Z - 1.2f), EX * 2.9f, UP * 4.2f, -EZ, 3, 2, GLASS, .7f);
            panes(y, V(X + 3.2f, .9f, -Z - .8f), EZ * 7.2f, UP * 4.2f, EX, 5, 2, GLASS, .7f);
            for (int i = 0; i < y.n(8, 3); i++) {
                const vec3 c = V(lerpf(-X * .8f, X * .8f, S(i, 1)), H + .5f, lerpf(-Z * .7f, Z * .8f, S(i, 2)));
                slab(y, c.x - .9f, c.x + .9f, c.y, c.y + 1.0f, c.z - .7f, c.z + .7f, STEEL);
                turned(m, c + UP, UP, { { 0, .5f, INKY }, { .15f, .5f, STEEL * .8f }, { .15f, 0, INKY } }, y.n(12, 5));
            }
        }
    } else if (what == IN_BLAST) {
        const float R = 4.2f * W;
        slab(y, -13, 15, -.3f, 0, -9, 9, CONCRETE * .8f);
        turned(m, V(0, 0, 0), UP, { { 0, R * 1.05f, C * .8f }, { 5, R * 1.05f, C }, { 5, R * .92f, A }, { 9, R * 1.12f, A }, { 12, R * 1.12f, A * .95f }, { 22, R * .66f, A }, { 25, R * .62f, B }, { 27, R * .30f, C }, { 30, R * .30f, C }, { 30.5f, 0, C } }, y.n(32, 11));
        if (fine) for (float h : { 6.5f, 10.5f, 13.0f, 16.0f, 19.0f }) donut(m, V(0, h, 0), EX, EZ, h < 12.5f ? R * lerpf(.99f, 1.13f, (h - 5) / 6) : R * lerpf(1.12f, .66f, (h - 12) / 10), .14f, 28, 4, [&](vec3) { return A * .7f; });
        donut(m, V(0, 7.2f, 0), EX, EZ, R * 1.42f, .55f, y.n(28, 10), y.n(9, 4), [&](vec3) { return B; }); // the wind for the fire goes round it
        for (int i = 0; i < y.n(14, 5); i++) {
            const vec3 d = round_(i * 2 * PI / y.n(14, 5));
            hose(m, { d * (R * 1.36f) + UP * 6.8f, d * (R * 1.18f) + UP * 5.5f, d * (R * .95f) + UP * 5.3f }, { .16f }, y.n(6, 3), C);
        }
        for (float h : { 13.5f, 20.0f, 25.2f }) walkway(y, V(0, h, 0), R * .5f, h < 15 ? R * 1.42f : R * 1.05f, C, YEL);
        for (int i = 0; i < 4; i++) { // the steel frame that carries its top
            const vec3 d = V(i & 1 ? 1.0f : -1.0f, 0, i & 2 ? 1.0f : -1.0f) * (R * 1.12f), e = V(i == 0 || i == 3 ? 1.0f : -1.0f, 0, i & 2 ? 1.0f : -1.0f) * (R * 1.12f);
            slab(y, d.x - .28f, d.x + .28f, 0, 26, d.z - .28f, d.z + .28f, C);
            const vec3 f = V(d.x, 0, -d.z);
            if (d.z < 0) for (float h : { 8.0f, 14.0f, 20.0f, 26.0f }) slab(y, d.x - .2f, d.x + .2f, h - .2f, h + .2f, d.z, f.z, C);
            if (fine) for (int j = 0; j < 3; j++) bar(m, d + UP * (8.0f + 6 * j), V(-d.x, 14.0f + 6 * j, d.z), .10f, 4, C * .9f);
            (void)e;
        }
        for (int i = 0; i < 3; i++) { // stoves that heat the wind
            const vec3 c = V(9.2f, 0, (i - 1) * 5.2f);
            turned(m, c, UP, { { 0, 2.0f, C * .8f }, { .8f, 1.9f, A }, { 9, 1.9f, B }, { 10, 1.9f, A }, { 17, 1.9f, A * .95f }, { 18.2f, 1.5f, A }, { 19, .5f, A }, { 20, .5f, C }, { 20, 0, C } }, y.n(22, 8));
            piped(y, { c + V(-1.8f, 6.8f, 0), c + V(-3.0f, 6.8f, 0) }, .5f, C);
        }
        piped(y, { V(6.2f, 6.8f, -5.2f), V(6.2f, 6.8f, 5.2f) }, .6f, C);
        for (int g = -1; g <= 1; g += 2) piped(y, { V(g * R * .28f, 27.5f, 0), V(g * R * .7f, 31, 0), V(0, 34.5f, 0) }, .55f, C, false); // the gas leaves up there
        piped(y, { V(0, 34.5f, 0), V(-6, 33.5f, 2), V(-10, 15, 4) }, .85f, C, false);
        turned(m, V(-10, 4, 4), UP, { { -4, .5f, C }, { 0, .6f, C }, { 3, 2.3f, A }, { 9, 2.3f, A }, { 11.4f, .8f, A }, { 11.5f, 0, A } }, y.n(22, 8)); // and drops its dust here
        for (int i = 0; i < 3; i++) hose(m, { V(-10, 7, 4) + round_(i * 2.09f) * 2.2f, V(-10, 0, 4) + round_(i * 2.09f) * 2.6f }, { .18f }, y.n(6, 3), C);
        truss(y, V(0, .6f, -13), V(0, 27, -1.6f), 2.0f, 1.2f, 14, .07f, C); // ore goes up on rails
        slab(y, -.8f, .8f, 13.4f, 14.9f, -8.0f, -6.6f, B);
        slab(y, -9, -3, 0, 5.2f, -8, -2, A * .8f); // where the iron runs out
        m.quad(V(-9.4f, 5.2f, -8.4f), V(-2.6f, 5.2f, -8.4f), V(-2.6f, 7.0f, -5), V(-9.4f, 7.0f, -5), B, UP);
        m.quad(V(-9.4f, 5.2f, -1.6f), V(-2.6f, 5.2f, -1.6f), V(-2.6f, 7.0f, -5), V(-9.4f, 7.0f, -5), B, UP);
        for (float x : { -9.0f, -3.0f }) m.tri(V(x, 5.2f, -8), V(x, 5.2f, -2), V(x, 7, -5), A * .8f, V(x + 6, 0, 0));
        m.glow = y.lit;
        slab(y, -7.6f, -4.4f, .1f, 3.4f, -8.08f, -8, y.lit ? V(1, .50f, .12f) : INKY);
        slab(y, -6.5f, -5.5f, .01f, .06f, -9, -8, y.lit ? V(1, .72f, .25f) : INKY);
        m.glow = false;
        clutter(y, V(4, 0, -7), EX * 5, EZ * 1.4f, UP, 14, 1.6f);
        glim(y, V(0, 35.6f, 0), .3f, RED);
        if (y.lit) billow(y, V(9.2f, 20, 5.2f), V(3, 0, 2), 9, .4f, 2.0f, sd, V(.72f, .70f, .68f), V(.92f, .91f, .90f), y.n(22, 8), y.n(20, 7));
    } else if (what == IN_STACKS) {
        const int k = tmin(many, 6);
        for (int i = 0; i < k; i++) {
            const float H = 46 + 10 * S(i, 1), R = 2.4f * W;
            const vec3 o = V((i - (k - 1) * .5f) * R * 4.2f, 0, 0);
            std::vector<Turn> p;
            for (int j = 0; j <= 14; j++) p.push_back({ H * j / 14, R * lerpf(1.25f, .66f, j / 14.0f), j > 8 && j % 2 ? B : A * (.94f + .06f * S(i, j)) });
            p.push_back({ H, R * .54f, INKY }), p.push_back({ H - 3, R * .52f, INKY }), p.push_back({ H - 3, 0, INKY });
            turned(m, o, UP, p, y.n(26, 9));
            for (float t : { .55f, .93f }) walkway(y, o + UP * (H * t), R * .6f, R * lerpf(1.25f, .66f, t) + 1, C, C);
            rungs(y, o + V(0, 2, -R * 1.22f), 24, -EZ, .6f, C); // it leans in less than a ladder is thick, near enough
            slab(y, o.x - 1.1f, o.x + 1.1f, 0, 2.8f, -R * 1.35f, -R * .9f, C);
            for (int j = 0; j < 4; j++) for (float t : { .56f, .985f }) glim(y, o + UP * (H * t) + round_(j * PI / 2 + .8f) * (R * lerpf(1.25f, .66f, t) + .15f), .22f, RED);
            slab(y, o.x - 2.2f, o.x + 2.2f, 2.5f, 6.5f, R * .8f, R * 2.4f, C);
            if (y.lit) billow(y, o + UP * (H - 1), V(9, 0, 4), 20, R * .5f, 4.5f, sd + i, V(.66f, .66f, .67f), V(.90f, .90f, .91f), y.n(24, 7), y.n(26, 8));
        }
        if (k > 1) piped(y, { V(-(k - 1) * 5.04f * W, 4.5f, 4.6f * W), V((k - 1) * 5.04f * W, 4.5f, 4.6f * W) }, 1.3f, C, false);
    } else if (what == IN_BOXES) {
        const int cols = tmax(1, (int)(sqrtf(many * .8f) + .5f));
        int left_ = many;
        for (int lv = 0; left_ > 0 && lv < 8; lv++)
            for (int i = 0; i < cols && left_ > 0; i++)
                for (int j = 0; j < 2 && left_ > 0; j++) {
                    if (lv && S(i * 2 + j, lv) < .28f) continue; // some of the upper ones are gone
                    if (lv > 1 && S(i * 2 + j, lv - 1) < .28f) continue;
                    const int id = lv * 40 + i * 2 + j;
                    crate20(y, V((i - (cols - 1) * .5f) * 2.75f * tmax(.9f, W) + .12f * (S(id, 11) - .5f), lv * 2.62f, (j - .5f) * 6.5f + .2f * (S(id, 12) - .5f)), S(id, 13) < .5f ? EZ : -EZ, paintOf(id, sd, y));
                    left_--;
                }
    } else if (what == IN_CRANE) {
        const float X = 11 * W, H = 13;
        for (int g = -1; g <= 1; g += 2) {
            for (int e = -1; e <= 1; e += 2) {
                hose(m, { V(g * X, 1.2f, e * 4.6f), V(g * X * .97f, H, e * 2.6f) }, { .42f, .5f }, y.n(4, 4), A);
                slab(y, g * X - .5f, g * X + .5f, .15f, 1.2f, e * 4.6f - 1.5f, e * 4.6f + 1.5f, B);
                for (float z : { -.9f, .9f }) turned(m, V(g * X - .35f, .45f, e * 4.6f + z), EX, { { 0, 0, STEEL }, { 0, .45f, STEEL }, { .7f, .45f, STEEL * .8f }, { .7f, 0, STEEL } }, y.n(14, 6));
            }
            slab(y, g * X - .4f, g * X + .4f, 1.0f, 1.8f, -5.4f, 5.4f, A);
            slab(y, g * X * .985f - .35f, g * X * .985f + .35f, 7, 7.7f, -3.6f, 3.6f, A);
            slab(y, g * X - .12f, g * X + .12f, 0, .15f, -9, 9, STEEL * .7f);
        }
        for (int e = -1; e <= 1; e += 2) {
            slab(y, -X * 1.35f, X * 1.35f, H, H + 1.5f, e * 2.6f - .45f, e * 2.6f + .45f, A);
            guard(y, { V(-X * 1.35f, H + 1.5f, e * 2.9f), V(-X * .7f, H + 1.5f, e * 2.9f), V(0, H + 1.5f, e * 2.9f), V(X * .7f, H + 1.5f, e * 2.9f), V(X * 1.35f, H + 1.5f, e * 2.9f) }, 1.0f, B);
            for (int i = 0; i < y.n(8, 0); i++) slab(y, X * (-1.3f + .035f * i), X * (-1.283f + .035f * i), H + .1f, H + 1.4f, e * 2.6f - .48f, e * 2.6f + .48f, i % 2 ? INKY : YEL);
        }
        for (float x : { -1.33f, 1.33f }) slab(y, X * x - .3f, X * x + .3f, H + .2f, H + 1.3f, -2.6f, 2.6f, A);
        const float tx = X * (S(1, 1) - .5f); // the trolley, its cabin, and what it holds
        slab(y, tx - 1.8f, tx + 1.8f, H + 1.5f, H + 2.0f, -3.2f, 3.2f, C);
        slab(y, tx - 1.1f, tx + 1.1f, H + 2.0f, H + 3.4f, -1.6f, 1.6f, B);
        slab(y, tx + 2.0f, tx + 3.9f, H - 2.6f, H - .2f, -1.0f, 1.0f, WHITISH);
        panes(y, V(tx + 2.1f, H - 1.9f, -1.0f), EX * 1.7f, UP * 1.3f, -EZ, 1, 1, GLASS, 1);
        const float hy = 5.2f;
        for (int g = -1; g <= 1; g += 2) for (int e = -1; e <= 1; e += 2) bar(m, V(tx + g * .8f, H + 1.6f, e * 1.2f), V(tx + g * .9f, hy + 2.95f, e * 1.4f), .035f, y.n(4, 3), INKY);
        slab(y, tx - 1.2f, tx + 1.2f, hy + 2.65f, hy + 2.95f, -3.0f, 3.0f, YEL);
        crate20(y, V(tx, hy, 0), EZ, B * .9f);
        for (int i = 0; i < tmin(many, 4); i++) crate20(y, V(-X * .6f + i * 2.8f, 0, 0), EZ, paintOf(i, sd, y));
        for (int g = -1; g <= 1; g += 2) glim(y, V(g * X * 1.3f, H + 1.9f, 0), .2f, RED);
    } else if (what == IN_FILTER) {
        const int k = tmax(1, tmin(many, 6));
        const float X = k * 1.7f * W;
        for (int i = 0; i <= k; i++) for (int g = -1; g <= 1; g += 2) slab(y, -X + 2 * X * i / k - .13f, -X + 2 * X * i / k + .13f, 0, 4.2f, g * 1.7f - .13f, g * 1.7f + .13f, C);
        slab(y, -X, X, 4.2f, 10, -1.8f, 1.8f, A);
        for (int g = -1; g <= 1; g += 2) ribs(y, V(-X, 4.4f, g * 1.8f), EX * (2 * X), UP * 5.4f, EZ * (float)g, k * 7, .06f, A);
        slab(y, -X - .1f, X + .1f, 9.9f, 10.2f, -1.9f, 1.9f, B);
        for (int i = 0; i < k; i++) { // what it catches falls into these
            const float a = -X + 2 * X * i / k, b = -X + 2 * X * (i + 1) / k, c = (a + b) * .5f, e = .35f;
            const vec3 p[4] = { V(a, 4.2f, -1.8f), V(b, 4.2f, -1.8f), V(b, 4.2f, 1.8f), V(a, 4.2f, 1.8f) }, l[4] = { V(c - e, 1.7f, -e), V(c + e, 1.7f, -e), V(c + e, 1.7f, e), V(c - e, 1.7f, e) };
            for (int j = 0; j < 4; j++) m.quad(p[j], p[(j + 1) % 4], l[(j + 1) % 4], l[j], A * (.72f + .08f * j), p[j] + p[(j + 1) % 4] - l[j] - l[(j + 1) % 4] - UP * 2);
            turned(m, V(c, .9f, 0), UP, { { 0, .3f, C }, { .8f, .4f, C } }, y.n(12, 5));
        }
        piped(y, { V(-X, 8, 0), V(-X - 2.6f, 8, 0), V(-X - 2.6f, 3, 0) }, .85f, B, true);
        for (int i = 0; i < 2; i++) { // cyclones
            const vec3 c = V(X + 2.4f, 0, (i - .5f) * 3.2f);
            turned(m, c, UP, { { 1.4f, .25f, C }, { 1.8f, .3f, A }, { 5.4f, 1.3f, A * .95f }, { 8.6f, 1.3f, A }, { 8.7f, .55f, B }, { 10.2f, .55f, B }, { 10.2f, 0, B } }, y.n(20, 8));
            for (int j = 0; j < 3; j++) hose(m, { c + round_(j * 2.09f) * 1.25f + UP * 5.4f, c + round_(j * 2.09f) * 1.3f }, { .1f }, y.n(5, 3), C);
            piped(y, { c + UP * 9.8f, c + UP * 11, V(X * .6f, 11, (i - .5f) * 1.6f), V(X * .6f, 10, (i - .5f) * 1.6f) }, .5f, B);
        }
        turned(m, V(-X - 2.6f, 1.6f, -.9f), EZ, { { 0, 0, C }, { 0, 1.5f, C }, { 1.8f, 1.5f, C * .9f }, { 1.8f, 0, C } }, y.n(22, 8)); // the fan
        slab(y, -X - 4.4f, -X - .8f, 0, .3f, -1.4f, 1.4f, CONCRETE);
        guard(y, { V(-X, 10.2f, -1.8f), V(-X * .33f, 10.2f, -1.8f), V(X * .33f, 10.2f, -1.8f), V(X, 10.2f, -1.8f), V(X, 10.2f, 1.8f), V(-X, 10.2f, 1.8f), V(-X, 10.2f, -1.8f) }, 1.0f, YEL);
        rungs(y, V(-X + .5f, .1f, -1.95f), 10.6f, -EZ, .5f, YEL);
        clutter(y, V(0, 10.2f, 0), EX * (X * .8f), EZ * 1.3f, UP, 12, 1.4f);
    } else if (what == IN_WATER) {
        const float R = 3.4f * W, H = 15;
        const int legs = tmax(4, tmin(many, 8));
        for (int i = 0; i < legs; i++) {
            const vec3 d = round_(2 * PI * i / legs + .4f), e = round_(2 * PI * (i + 1) / legs + .4f);
            hose(m, { d * (R * 1.25f), d * (R * .92f) + UP * H }, { .2f, .16f }, y.n(8, 4), C);
            for (int j = 1; j < 4; j++) {
                const float t = j / 3.0f, s = (j - 1) / 3.0f, a = lerpf(1.25f, .92f, t) * R, b = lerpf(1.25f, .92f, s) * R;
                bar(m, d * a + UP * (H * t), e * a + UP * (H * t), .08f, y.n(5, 3), C);
                if (fine) bar(m, d * b + UP * (H * s), e * a + UP * (H * t), .035f, 3, C * .8f), bar(m, e * b + UP * (H * s), d * a + UP * (H * t), .035f, 3, C * .8f);
            }
            slab(y, d.x * R * 1.25f - .45f, d.x * R * 1.25f + .45f, -.2f, .3f, d.z * R * 1.25f - .45f, d.z * R * 1.25f + .45f, CONCRETE);
        }
        std::vector<Turn> p;
        for (int i = 0; i <= y.n(7, 3); i++) { const float a = PI * .5f * i / y.n(7, 3); p.push_back({ H - 1.6f * cosf(a), R * sinf(a) + .3f * (i ? 0 : 1), A * .9f }); }
        for (const Turn& t : { Turn{ H + 1.4f, R, B }, Turn{ H + 2.6f, R, A }, Turn{ H + 4.6f, R, A }, Turn{ H + 4.6f, R * 1.08f, C }, Turn{ H + 6.8f, R * .12f, C }, Turn{ H + 7.4f, R * .05f, C }, Turn{ H + 7.5f, 0, C } }) p.push_back(t);
        turned(m, V(0, 0, 0), UP, p, y.n(32, 11));
        walkway(y, V(0, H, 0), R * .97f, R + .9f, C, C);
        hose(m, { V(0, 0, 0), V(0, H - 1.4f, 0) }, { .45f }, y.n(12, 5), A * .85f);
        rungs(y, round_(.4f) * (R * 1.12f) + UP * .3f, H + .5f, round_(.4f), .5f, C);
        glim(y, V(0, H + 7.7f, 0), .16f, RED);
    } else if (what == IN_BASIN) {
        const int k = tmin(many, 6), per = k < 3 ? k : (k + 1) / 2;
        const float R = 7 * W;
        for (int i = 0; i < k; i++) {
            const vec3 c = V((i % per - (per - 1) * .5f) * R * 2.35f, 0, k < 3 ? 0 : (i / per - .5f) * R * 2.35f);
            const vec3 WAT = mix(B, V(.10f, .20f, .20f), .3f);
            turned(m, c, UP, { { 0, R * 1.04f, A * .9f }, { 1.6f, R * 1.04f, A }, { 1.6f, R * .98f, A * .8f }, { 1.2f, R * .98f, A * .6f }, { 1.2f, R * .90f, A * .9f }, { 1.45f, R * .90f, A * .9f }, { 1.45f, R * .87f, A * .7f }, { 1.05f, R * .87f, WAT } }, y.n(40, 14));
            net(m, y.n(36, 12), y.n(6, 2), true, UP, [&](float u, float t) { return c + round_(2 * PI * u) * (R * .87f * (1 - t)) + UP * 1.05f; }, [&](float u, float t, vec3 p, vec3) { return WAT * (.8f + .5f * noise(p * .9f + V(30, 30, 30), sd)) + V(1, 1, 1) * (.18f * smooth(.75f, 1, t)); (void)u; });
            const vec3 d = round_(6.28f * S(i, 1)), s = V(-d.z, 0, d.x);
            brick(m, c + d * (R * .5f) + UP * 1.95f, d * (R * .52f), UP * .1f, s * .55f, C); // the arm that stirs it
            guard(y, { c + s * .55f + UP * 2.05f, c + s * .55f + d * (R * .5f) + UP * 2.05f, c + s * .55f + d * R + UP * 2.05f }, 1.0f, YEL);
            guard(y, { c - s * .55f + UP * 2.05f, c - s * .55f + d * (R * .5f) + UP * 2.05f, c - s * .55f + d * R + UP * 2.05f }, 1.0f, YEL);
            turned(m, c, UP, { { 0, .9f, A }, { 2.1f, .9f, C }, { 2.1f, .5f, C }, { 2.9f, .5f, B }, { 3.0f, 0, B } }, y.n(16, 7));
            brick(m, c + d * (R * 1.01f) + UP * 1.75f, d * .3f, UP * .22f, s * .7f, C * .8f);
        }
        if (k > 1) piped(y, { V(-per * R * 1.1f, .6f, 0), V(per * R * 1.1f, .6f, 0) }, .4f, C, false);
    } else if (what == IN_FLARE) {
        const float H = 34;
        lattice(m, fine, 3, y.n(14, 5), .07f, [&](int l, float t) { return round_(l * 2.0944f + .5f) * (lerpf(2.4f, .5f, t) * W) + UP * (H * t); }, [&](float t) { return (int)(t * 7) % 2 ? B : A; });
        hose(m, { V(0, 0, 0), V(0, H + 1, 0) }, { .32f }, y.n(10, 4), C);
        turned(m, V(0, H, 0), UP, { { 0, .32f, C }, { .5f, .7f, INKY }, { 2.2f, .7f, INKY }, { 2.2f, .5f, INKY }, { 1.4f, 0, INKY } }, y.n(14, 6));
        walkway(y, V(0, H - 1.4f, 0), .3f, 1.5f, C, YEL);
        if (y.lit) flames(m, V(0, H + 1.9f, 0), 7.5f, y.n(16, 5), fine, V(1, .42f, .08f), V(1, .86f, .38f), r);
        can(y, V(-5.5f, 1.8f, 1), V(-1.6f, 1.8f, 1), 1.1f, A, 3);
        for (float x : { -4.6f, -2.5f }) slab(y, x - .2f, x + .2f, 0, 1.2f, .3f, 1.7f, CONCRETE);
        piped(y, { V(-1.6f, 1.8f, 1), V(0, 1.8f, 1), V(0, 1.8f, 0) }, .25f, B);
        slab(y, -6.5f, 3, -.25f, 0, -3, 3.4f, CONCRETE * .9f);
    } else if (what == IN_DRUMS) {
        auto drum = [&](vec3 c, vec3 d, vec3 col) {
            turned(m, c, d, { { 0, 0, col * .6f }, { 0, .29f, col }, { .29f, .29f, col }, { .30f, .305f, col * 1.1f }, { .33f, .29f, col }, { .58f, .29f, col }, { .59f, .305f, col * 1.1f }, { .62f, .29f, col }, { .88f, .29f, col }, { .88f, .27f, col * .8f }, { .86f, .26f, col * .9f }, { .86f, 0, col * .9f } }, y.n(22, 8));
            if (fine) turned(m, c + d * .86f + axes(d).x * .17f, d, { { 0, .035f, STEEL }, { .025f, .035f, STEEL }, { .025f, 0, STEEL } }, 8);
        };
        const int k = tmin(many, 20), pal = (k + 7) / 8;
        for (int p = 0; p < pal; p++) {
            const float ox = (p - (pal - 1) * .5f) * 1.7f;
            for (int j = 0; j < 5; j++) slab(y, ox - .66f, ox + .66f, .11f, .14f, -.6f + j * .27f, -.46f + j * .27f, V(.60f, .47f, .31f) * (.85f + .2f * S(p, j)));
            for (int j = 0; j < 3; j++) slab(y, ox - .62f + j * .55f, ox - .48f + j * .55f, 0, .11f, -.6f, .62f, V(.52f, .40f, .26f));
            for (int i = p * 8; i < tmin(k, p * 8 + 8); i++) {
                const int j = i - p * 8;
                drum(V(ox + (j & 1 ? .31f : -.31f), .14f + (j >> 2) * .89f, (j >> 1 & 1 ? .31f : -.31f)), UP, S(i, 3) < .55f ? A : S(i, 3) < .8f ? B : C);
            }
        }
        if (k > 3) {
            drum(V(-pal * .85f - .9f, .30f, -.9f), norm(V(.8f, 0, .5f)), B);
            net(m, y.n(18, 8), 2, true, UP, [&](float u, float t) { return V(-pal * .85f - 1.15f, .012f, -1.1f) + round_(u * 2 * PI) * ((1 - t) * (.5f + .22f * sinf(u * 2 * PI * 3 + 1))); }, [&](float, float, vec3, vec3) { return V(.06f, .055f, .07f); });
        }
    } else { // a heap, and the belt that makes it
        const float R = 10 * W;
        net(m, y.n(48, 16), y.n(16, 7), true, UP, [&](float u, float t) { const vec3 d = round_(u * 2 * PI); const float w = R * (1 - t); return d * (w * (1 + .10f * bumpy(d * 1.5f, 1.3f, sd))) + UP * (R * .62f * powf(t, .92f) - R * .04f * smooth(.85f, 1, t) + (t > .01f && t < .99f ? .5f * bumpy(d * w + UP * t, .8f, sd + 3) : 0)); }, [&](float, float, vec3 p, vec3) { return mix(B, B * .62f, patch(p, .8f, sd, 1.8f)); });
        const vec3 a = V(R * 1.9f, 1.4f, 0), b = V(0, R * .62f + 3.2f, 0);
        truss(y, a, b, 1.5f, 1.3f, 16, .06f, A);
        const vec3 d = norm(b - a), n = norm(cross(EZ, d));
        brick(m, mix(a, b, .5f) + n * (n.y > 0 ? .78f : -.78f), d * (len(b - a) * .51f), n * .05f, EZ * .55f, INKY * 1.5f);
        for (int i = 0; i < y.n(12, 4); i++) brick(m, mix(a, b, (i + .5f) / y.n(12, 4)) + n * (n.y > 0 ? .9f : -.9f), d * .5f, n * .12f, EZ * .34f, B * .8f);
        for (int g = -1; g <= 1; g += 2) hose(m, { mix(a, b, .52f) + EZ * (g * .7f), V(R * 1.02f, .9f, g * 2.6f) }, { .16f }, y.n(6, 4), A), wheel(y, V(R * 1.02f, .8f, g * 2.6f), EZ * (float)g, .8f, .3f);
        slab(y, a.x - 1, a.x + 2.2f, 0, .9f, -1.3f, 1.3f, C);
        m.quad(V(a.x + .2f, 1.0f, -1), V(a.x + 1.6f, 2.6f, -1.6f), V(a.x + 1.6f, 2.6f, 1.6f), V(a.x + .2f, 1.0f, 1), A * .9f, UP - EX);
        m.quad(V(a.x + .2f, 1.0f, -1), V(a.x + 1.6f, 2.6f, -1.6f), V(a.x + 1.6f, 2.6f, 1.6f), V(a.x + .2f, 1.0f, 1), A * .7f, EX - UP);
        for (int g = -1; g <= 1; g += 2) m.quad(V(a.x - 1, 2.6f, g * 1.6f), V(a.x + 1.6f, 2.6f, g * 1.6f), V(a.x + .2f, 1, g * 1.0f), V(a.x - .8f, 1, g * 1.0f), A * .82f, EZ * (float)g);
        glim(y, b + UP * .9f, .2f, RED);
    }
    wear(m, v[SF_WORN], sd, V(.42f, .26f, .16f));
    landed(m, out, v[SF_SIZE], sd);
}

// ---- energy
static const char* const POWERS[] = { "cooling towers", "nuclear plant", "coal plant", "vertical wind turbine", "dam", "substation", "transformer", "mirror troughs", "solar tower", "solar trackers", "battery storage", "oil platform", "gas station", "geothermal wells", "fusion reactor", "tesla coil", "water wheel", "tidal turbine", "gas turbine", "car chargers" };
enum { EN_COOL, EN_NUKE, EN_COAL, EN_HELIX, EN_DAM, EN_SUB, EN_TRAFO, EN_TROUGH, EN_SUNTOWER, EN_TRACK, EN_BATTERY, EN_RIG, EN_PUMPS, EN_GEO, EN_FUSION, EN_TESLA, EN_WHEEL, EN_TIDAL, EN_GASTURB, EN_CHARGE };
static const Knob ENERGY[] = {
    { "what", 0, 19, 1, 0, POWERS },
    { "size, m", .5f, 500, .5f, 0, 0 },
    { "how many", 1, 20, 1, 0, 0 },
    { "width", .5f, 2, .01f, 0, 0 },
    { "bolted on", 0, 2, .01f, "looks", 0 },
    { "rust and dirt", 0, 1, .01f, 0, 0 },
    { "it is running", 0, 1, 1, 0, NOYES },
};
static void coolingTower(Yard& y, vec3 o, float R, float H, u32 sd) {
    auto rr = [&](float t) { return R * .60f * sqrtf(1 + powf((t - .76f) / .60f, 2) * 1.05f); };
    const float low = H * .07f;
    for (int side = 0; side < 2; side++)
        net(y.m, y.n(44, 14), y.n(16, 6), true, BODY, [&](float u, float t) { return o + round_(2 * PI * u) * (rr(side ? 1 - t : t) - (side ? R * .02f : 0)) + UP * (low + (H - low) * (side ? 1 - t : t)); }, [&](float u, float t, vec3 p, vec3) { return side ? y.A * (.45f + .35f * (1 - t)) : (t > .93f ? y.B : y.A) * (.93f + .07f * sinf(u * 2 * PI * 44)) * (.86f + .16f * noise(V(u * 30, p.y * .06f, 3), sd)); });
    if (y.fine) { // the inside looks at the one who looks in
        const size_t n = (size_t)44 * 16 * 6, at = y.m.v.size() - tmin(n, y.m.v.size());
        for (size_t i = at; i + 2 < y.m.v.size(); i += 3) {
            std::swap(y.m.v[i + 1], y.m.v[i + 2]);
            for (int k = 0; k < 3; k++) for (int c = 0; c < 3; c++) y.m.v[i + k].n[c] = (int8_t)-y.m.v[i + k].n[c];
        }
    }
    donut(y.m, o + UP * H, EX, EZ, rr(1), R * .018f, y.n(44, 14), y.n(5, 3), [&](vec3) { return y.A; });
    const int legs = y.n(28, 10);
    for (int i = 0; i < legs; i++) {
        const vec3 a = round_(2 * PI * i / legs) * (rr(0) * 1.03f), b = round_(2 * PI * (i + .5f) / legs) * rr(0), c = round_(2 * PI * (i - .5f) / legs) * rr(0);
        bar(y.m, o + a, o + b + UP * (low * 1.1f), R * .012f, y.n(4, 3), y.A * .9f), bar(y.m, o + a, o + c + UP * (low * 1.1f), R * .012f, y.n(4, 3), y.A * .9f);
    }
    turned(y.m, o, UP, { { -.1f, rr(0) * 1.10f, y.A * .7f }, { .8f, rr(0) * 1.10f, y.A * .85f }, { .8f, rr(0) * 1.05f, y.A * .7f }, { .4f, rr(0) * 1.05f, V(.20f, .30f, .32f) }, { .4f, 0, V(.12f, .18f, .20f) } }, y.n(44, 14));
    if (y.lit) billow(y, o + UP * (H * .93f), V(H * .35f, 0, H * .12f), H * .75f, rr(1) * .88f, R * .85f, sd + 5, V(.74f, .76f, .79f), V(.98f, .98f, .99f), y.n(36, 9), y.n(30, 8));
}
static void rotorAt(Yard& y, vec3 c, vec3 ax, float R, int n, float turn, float wide, vec3 col, vec3 tip) { // blades and a nose
    const Axes f = axes(ax);
    for (int i = 0; i < n; i++) {
        const vec3 d = f.at(turn + 2 * PI * i / n);
        foil(y.m, y.fine, c + d * (R * .06f), c + d * R, norm(cross(ax, d) + ax * .3f), ax, R * wide, R * wide * .35f, .14f, col, tip);
    }
    turned(y.m, c, ax, { { -R * .05f, 0, col }, { -R * .05f, R * .085f, col }, { R * .04f, R * .085f, col }, { R * .10f, R * .05f, col }, { R * .125f, 0, col } }, y.n(16, 7));
}
static void energy(const Made& q, Mold& out, bool fine) {
    const float* v = q.v;
    const int what = (int)v[SF_WHAT], many = (int)v[SF_MANY];
    const float W = v[SF_WIDE];
    const u32 sd = q.seed;
    Mold m;
    m.keep = out.keep;
    Rng r(sd, 121);
    Yard y = { m, r, fine, v[SF_LIT] > .5f, v[SF_BUSY], q.c[0], q.c[1], q.c[2] };
    const vec3 A = y.A, B = y.B, C = y.C, RED = V(1, .22f, .14f), GLASS = V(.22f, .32f, .40f), YEL = V(.92f, .72f, .12f), CYAN = V(.45f, .90f, 1);
    auto S = [&](int i, int j) { return spot(i, j, 6, sd); };
    if (what == EN_COOL) {
        const int k = tmin(many, 5);
        for (int i = 0; i < k; i++) coolingTower(y, V((i - (k - 1) * .5f) * 46 * W, 0, 0), 17 * W, 48, sd + i * 13);
    } else if (what == EN_NUKE) {
        const int k = tmin(many, 3);
        for (int i = 0; i < k; i++) {
            const vec3 o = V((i - (k - 1) * .5f) * 40, 0, 0);
            const float R = 9 * W;
            std::vector<Turn> p = { { 0, R, A * .9f }, { 1, R, A }, { 10, R, A * .96f }, { 20, R, B }, { 21, R, A } };
            for (int j = 1; j <= y.n(9, 4); j++) { const float a = PI * .5f * j / y.n(9, 4); p.push_back({ 21 + R * .85f * sinf(a), R * cosf(a), A }); }
            turned(m, o, UP, p, y.n(40, 14));
            if (fine) for (int j = 0; j < 12; j++) brick(m, o + round_(j * PI / 6) * (R * 1.01f) + UP * 10.5f, round_(j * PI / 6) * .25f, UP * 10.5f, round_(j * PI / 6 + PI / 2) * .5f, A * .94f);
            glim(y, o + UP * (21.4f + R * .85f), .5f, RED);
            slab(y, o.x - 15, o.x + 15, 0, 13, R + 1, R + 19, C); // the turbine hall behind it
            slab(y, o.x - 15.3f, o.x + 15.3f, 13, 13.8f, R + .7f, R + 19.3f, A * .8f);
            for (int g = -1; g <= 1; g += 2) ribs(y, V(o.x + g * 15, 0, R + 1), EZ * 18, UP * 13, EX * (float)g, 22, .15f, C);
            panes(y, V(o.x - 14, 9.4f, R + 19), EX * 28, UP * 2.6f, EZ, 16, 1, GLASS, .6f);
            slab(y, o.x - R - 7, o.x - R + 1, 0, 9, -5, 7, A * .92f); // and what else it takes
            slab(y, o.x + R - 1, o.x + R + 6, 0, 6.5f, -7, 5, B * .9f);
            panes(y, V(o.x + R - .4f, 1.5f, -7), EX * 6, UP * 4, -EZ, 5, 2, GLASS, .6f);
            panes(y, V(o.x - R - 6.5f, 2, -5), EX * 6.5f, UP * 6, -EZ, 4, 3, GLASS, .4f);
            clutter(y, V(o.x - R - 3, 9, 1), EX * 3.2f, EZ * 5, UP, 14, 2.4f);
            for (int j = 0; j < 2; j++) piped(y, { o + V((j * 2 - 1) * 3.0f, 15, R * .9f), o + V((j * 2 - 1) * 3.0f, 15, R + 2.5f), o + V((j * 2 - 1) * 3.0f, 12, R + 2.5f) }, .7f, STEEL);
            turned(m, o + V(R + 9, 0, 9), UP, { { 0, 1.5f, A }, { 26, 1.1f, B }, { 30, 1.05f, A }, { 38, 1.0f, A }, { 38, .8f, INKY }, { 36, 0, INKY } }, y.n(18, 7));
            for (float x : { -9.0f, 0.0f, 9.0f }) transformer(y, V(o.x + x, 0, R + 24), 1.4f);
        }
    } else if (what == EN_COAL) {
        const int k = tmin(many, 5);
        slab(y, -14, 6, 0, 30, -8, 8, A); // the boiler hangs inside this one
        for (int g = -1; g <= 1; g += 2) ribs(y, V(-14, 2, g * 8), EX * 20, UP * 28, EZ * (float)g, 22, .25f, A);
        ribs(y, V(-14, 2, -8), EZ * 16, UP * 28, -EX, 18, .25f, A);
        slab(y, -14.4f, 6.4f, 30, 31, -8.4f, 8.4f, C);
        slab(y, -11, 1, 31, 35, -5, 5, B);
        for (float h : { 6.0f, 13.0f, 20.0f, 26.0f }) panes(y, V(-13, h, -8.25f), EX * 18, UP * 1.4f, -EZ, 14, 1, GLASS, .5f);
        slab(y, 6, 30, 0, 14, -9, 9, B * .95f);
        slab(y, 5.6f, 30.4f, 14, 14.8f, -9.4f, 9.4f, C);
        panes(y, V(7, 3, -9), EX * 22, UP * 8.5f, -EZ, 11, 3, GLASS, .5f);
        ribs(y, V(30, 0, -9), EZ * 18, UP * 14, EX, 18, .2f, B);
        clutter(y, V(18, 14.8f, 0), EX * 10, EZ * 7, UP, 16, 3);
        for (int i = 0; i < k; i++) {
            const vec3 o = V(-20 - 0.0f * i, 0, 0) + V(-6.0f - i * 9.0f, 0, 14);
            const float H = 62 + 6 * S(i, 1);
            std::vector<Turn> p;
            for (int j = 0; j <= 12; j++) p.push_back({ H * j / 12, lerpf(3.6f, 2.0f, j / 12.0f) * W, j > 8 && j % 2 ? B : WHITISH * .85f });
            p.push_back({ H, 1.6f * W, INKY }), p.push_back({ H - 3, 0, INKY });
            turned(m, o, UP, p, y.n(24, 9));
            for (int j = 0; j < 4; j++) glim(y, o + UP * (H * .96f) + round_(j * PI / 2) * (2.2f * W), .4f, RED);
            piped(y, { V(-14, 8, 4), o + UP * 8 }, 1.7f, STEEL, false);
            if (y.lit) billow(y, o + UP * (H - 1), V(16, 0, 7), 24, 1.5f * W, 6, sd + i, V(.62f, .62f, .63f), V(.90f, .90f, .90f), y.n(24, 7), y.n(24, 8));
        }
        for (int i = 0; i < 3; i++) { // dust catchers
            slab(y, -25, -15, 5, 13, -8 + i * 5.2f, -3.4f + i * 5.2f, C);
            for (int j = 0; j < 4; j++) hose(m, { V(-23.8f + j * 2.5f, 5, -5.7f + i * 5.2f), V(-23.8f + j * 2.5f, 2.5f, -5.7f + i * 5.2f) }, { 1.1f, .2f }, y.n(4, 4), C * .8f);
            for (int g = 0; g < 2; g++) slab(y, -25 + g * 9.6f, -24.6f + g * 9.6f, 0, 5, -6 + i * 5.2f, -5.5f + i * 5.2f, C * .8f);
        }
        const vec3 a = V(-4, 2, -44), b = V(-4, 27, -8); // coal comes up this way
        truss(y, a, b, 3, 2.6f, 14, .12f, C);
        brick(m, mix(a, b, .5f), norm(b - a) * (len(b - a) * .5f), norm(cross(EX, b - a)) * 1.15f, EX * 1.3f, B * .85f);
        for (float t : { .3f, .65f }) for (int g = -1; g <= 1; g += 2) hose(m, { mix(a, b, t) + EX * (g * 1.4f), V(-4 + g * 3.2f, 0, lerpf(-44, -8, t)) }, { .3f }, y.n(5, 4), C);
        net(m, y.n(30, 10), y.n(8, 4), true, UP, [&](float u, float t) { const vec3 d = round_(u * 2 * PI); return V(-4, 0, -47) + d * ((1 - t) * (9 + 1.5f * bumpy(d, 1.4f, sd))) + UP * (6.0f * t); }, [&](float, float, vec3 p, vec3) { return V(.10f, .10f, .11f) * (.7f + .7f * noise(p, sd)); });
    } else if (what == EN_HELIX) {
        const int k = tmin(many, 6), blades_ = 3;
        for (int i = 0; i < k; i++) {
            const vec3 o = V((i - (k - 1) * .5f) * 5.2f * W, 0, 0);
            const float H0 = 4.5f, H = 6.5f, R = 1.8f * W, ph = S(i, 1) * 6;
            hose(m, { o, o + UP * (H0 + H + .3f) }, { .24f, .14f, .10f }, y.n(12, 5), C);
            turned(m, o, UP, { { -.2f, .8f, CONCRETE }, { .2f, .8f, CONCRETE }, { .2f, .38f, C }, { .8f, .24f, C } }, y.n(14, 6));
            for (int b = 0; b < blades_; b++) {
                auto at = [&](float t, float off) { const float a = ph + b * 2 * PI / blades_ + t * 2.1f + off; return o + round_(a) * (R * (.55f + .45f * sinf(PI * lerpf(.12f, .88f, t)))) + UP * (H0 + H * t); };
                for (int side = -1; side <= 1; side += 2)
                    net(m, y.n(4, 2), y.n(22, 9), false, V(0, 0, 0) + round_(ph + b * 2 * PI / blades_ + 1.05f) * (float)side, [&](float u, float t) { const vec3 p = at(t, (u - .5f) * .42f); const vec3 d = norm(V(p.x - o.x, 0, p.z - o.z)); return p + d * (side * .075f * sinf(PI * clampf(u, .02f, .98f))); }, [&](float, float t, vec3, vec3) { return t < .06f || t > .94f ? B : A; });
                for (float t : { .14f, .5f, .86f }) bar(m, o + UP * (H0 + H * t), at(t, 0), .055f, y.n(6, 3), C);
            }
            glim(y, o + UP * (H0 + H + .4f), .12f, RED);
        }
    } else if (what == EN_DAM) {
        const int gates = tmax(1, tmin(many, 9));
        const float X = 60 * W, H = 38, bend = 20;
        auto P = [&](float u, float h, float back) { const float x = lerpf(-X, X, u); const float a = x / X; return V(x, h, -bend * (1 - a * a) * -1.0f * .9f - back); }; // the water lies behind it, at +z
        const int nu = y.n(46, 16);
        net(m, nu, y.n(12, 5), false, -EZ, [&](float u, float t) { return P(u, H * t, 14 * powf(1 - t, 1.5f)); }, [&](float u, float t, vec3 p, vec3) { return A * (.84f + .10f * ((int)(u * 22) & 1) + .06f * ((int)(t * 9) & 1)) * (.82f + .3f * noise(V(p.x * .22f, p.y * .03f, 2), sd)); });
        net(m, nu, 2, false, EZ, [&](float u, float t) { return P(u, H * t, -7); }, [&](float, float, vec3, vec3) { return A * .7f; });
        net(m, nu, 1, false, UP, [&](float u, float t) { return P(u, H, lerpf(0, -7, t)); }, [&](float, float, vec3, vec3) { return C * .7f; });
        for (int g = 0; g < 2; g++) {
            std::vector<vec3> rail_;
            for (int i = 0; i <= 24; i++) rail_.push_back(P(i / 24.0f, H, g ? -6.8f : -.2f));
            for (size_t i = 0; i + 1 < rail_.size(); i++) { const vec3 a = rail_[i], b = rail_[i + 1]; brick(m, (a + b) * .5f + UP * .55f, (b - a) * .5f, UP * .55f, EZ * .18f, A * .95f); }
        }
        const float gw = X * .62f / gates;
        for (int i = 0; i < gates; i++) { // spillways, some of them open
            const float u = .5f + (i - (gates - 1) * .5f) * gw / (2 * X) * 1.0f, wu = gw * .36f / (2 * X);
            const bool open = y.lit && S(i, 2) < .72f;
            net(m, y.n(6, 3), y.n(14, 6), false, -EZ + UP * .4f, [&](float a, float t) { return P(u + (a - .5f) * 2 * wu, H * lerpf(.93f, .03f, t), 14 * powf(lerpf(.07f, .97f, t), 1.5f) + (open ? .7f + 1.6f * t + .7f * bumpy(V(a * 5, t * 9, i * 3.0f), 1, sd) : .25f)); }, [&](float a, float t, vec3, vec3) { return open ? mix(V(.62f, .76f, .80f), V(.96f, .98f, .99f), clampf(.2f + t + .5f * bumpy(V(a * 11, t * 5, i * 3.0f), 1, sd), 0, 1)) : A * .55f; });
            for (int g = -1; g <= 1; g += 2) { const vec3 p = P(u + g * wu * 1.25f, H * .55f, 14 * powf(.45f, 1.5f)); brick(m, p + UP * (H * .28f) - EZ * .4f, EX * .9f, UP * (H * .28f), EZ * 5.5f, A * .92f); }
            const vec3 top = P(u, H, -3);
            brick(m, top + UP * 2.6f, EX * (gw * .30f), UP * 1.4f, EZ * 1.8f, B), brick(m, top + UP * 1.0f + EX * (gw * .22f), EX * .3f, UP * 1.2f, EZ * 1.4f, C), brick(m, top + UP * 1.0f - EX * (gw * .22f), EX * .3f, UP * 1.2f, EZ * 1.4f, C);
            if (open) billow(y, P(u, 0, 17), -EZ * 5, 6, gw * .25f, gw * .42f, sd + i, V(.80f, .87f, .90f), V(1, 1, 1), y.n(18, 6), y.n(10, 5));
        }
        for (int g = -1; g <= 1; g += 2) { // power houses at its foot
            const vec3 o = P(.5f + g * .37f, 0, 19);
            slab(y, o.x - 9, o.x + 9, 0, 9, o.z - 5, o.z + 7, B), slab(y, o.x - 9.4f, o.x + 9.4f, 9, 9.8f, o.z - 5.4f, o.z + 7, C);
            panes(y, V(o.x - 8.4f, 2, o.z - 5), EX * 16.8f, UP * 5.5f, -EZ, 9, 2, GLASS, .7f);
            for (int j = 0; j < 2; j++) hose(m, { V(o.x - 4 + 8 * j, 7, o.z + 6), V(o.x - 4 + 8 * j, 20, o.z + 15) }, { 1.5f }, y.n(12, 5), C);
        }
        const vec3 WAT = V(.14f, .34f, .42f);
        net(m, nu, 3, false, UP, [&](float u, float t) { const vec3 a = P(u, H - 3, -7); return V(a.x, a.y, lerpf(a.z, 7 + bend + 16, t)); }, [&](float, float t, vec3 p, vec3) { return WAT * (.85f + .3f * noise(p * .3f + V(90, 90, 90), sd)) * (1 + .1f * t); });
        slab(y, -X, X, H * .2f, H - 3.05f, 7 + bend + 15.8f, 7 + bend + 16, WAT * .7f);
        for (int g = -1; g <= 1; g += 2) slab(y, g * X - (g > 0 ? 0 : 6), g * X + (g > 0 ? 6 : 0), 0, H + 1, -15, bend + 23, mix(A, V(.40f, .36f, .30f), .6f));
    } else if (what == EN_SUB || what == EN_TRAFO) {
        const int k = what == EN_TRAFO ? 1 : tmax(1, tmin(many, 6));
        if (what == EN_TRAFO) transformer(y, V(0, 0, 0), W);
        else {
            const float X = k * 4.2f + 2, Z = 9;
            slab(y, -X, X, -.2f, 0, -Z, Z, CONCRETE * .85f);
            for (int i = 0; i < k; i++) transformer(y, V((i - (k - 1) * .5f) * 8.0f, 0, -4.5f), 1.25f);
            for (float z : { 1.0f, 6.5f }) { // gantries with the bus bars
                for (int i = 0; i <= k; i++) { const float x = (i - k * .5f) * 8.0f; lattice(m, fine, 4, y.n(6, 2), .045f, [&](int l, float t) { const float w = lerpf(.65f, .35f, t); return V(x + (l == 0 || l == 3 ? -w : w), 9 * t, z + (l < 2 ? -w : w)); }, [&](float) { return C; }); }
                truss(y, V(-k * 4.0f, 9, z), V(k * 4.0f, 9, z), .7f, .7f, k * 5, .04f, C);
                if (fine || z < 2) for (int i = 0; i < k * 3; i++) insulator(y, V((i - (k * 3 - 1) * .5f) * 2.6f, 8.6f, z), -UP, 1.5f, .15f, V(.52f, .30f, .22f));
            }
            for (int i = 0; i < k * 3; i++) {
                const float x = (i - (k * 3 - 1) * .5f) * 2.6f;
                std::vector<vec3> l;
                for (int j = 0; j <= y.n(8, 2); j++) { const float t = j / (float)y.n(8, 2); l.push_back(V(x, 7.1f - 1.0f * 4 * t * (1 - t) * .7f, lerpf(1.0f, 6.5f, t))); }
                for (size_t j = 0; j + 1 < l.size(); j++) bar(m, l[j], l[j + 1], .03f, 3, INKY);
                bar(m, V(x, 7.1f, 1.0f), V((i / 3 - (k - 1) * .5f) * 8.0f + (i % 3 - 1) * .95f, 3.9f, -4.9f), .03f, 3, INKY);
                if (!fine) continue;
                hose(m, { V(x, 0, 3.8f), V(x, 2.2f, 3.8f) }, { .12f }, 6, C); // breakers
                insulator(y, V(x, 2.2f, 3.8f), UP, 1.7f, .2f, V(.52f, .30f, .22f));
                bar(m, V(x, 3.9f, 3.8f), V(x, 6.35f, 3.8f), .025f, 3, INKY);
            }
            slab(y, -X + .6f, -X + 4, 0, 3, 5, 8.2f, A), slab(y, -X + .4f, -X + 4.2f, 3, 3.25f, 4.8f, 8.4f, C);
            const int posts = y.n(8, 2);
            for (int side = 0; side < 4; side++) // a fence round it
                for (int i = 0; i < posts; i++) {
                    const vec3 c[4] = { V(-X, 0, -Z), V(X, 0, -Z), V(X, 0, Z), V(-X, 0, Z) }, a = mix(c[side], c[(side + 1) % 4], i / (float)posts), b = mix(c[side], c[(side + 1) % 4], (i + 1) / (float)posts);
                    bar(m, a, a + UP * 2.3f, .05f, y.n(5, 3), STEEL);
                    for (float h : { 2.2f, .15f, 1.2f }) if (fine || h > 2) bar(m, a + UP * h, b + UP * h, .022f, 3, STEEL);
                    if (fine) for (int j = 0; j < 6; j++) bar(m, mix(a, b, (j + .5f) / 6) + UP * .15f, mix(a, b, (j + .5f) / 6) + UP * 2.2f, .012f, 3, STEEL * .9f);
                }
            slab(y, -.5f, .5f, 1.3f, 2.0f, -Z - .07f, -Z - .03f, YEL);
        }
    } else if (what == EN_TROUGH) {
        const int k = tmin(many, 8);
        for (int i = 0; i < k; i++) {
            const float z = (i - (k - 1) * .5f) * 7.0f * W, L = 24, tip = -.55f;
            const vec3 up = V(0, cosf(tip), sinf(tip)), s = V(0, -sinf(tip), cosf(tip)), o = V(0, 2.0f, z);
            auto P = [&](float u, float t) { const float a = (u - .5f) * 5.2f; return o + EX * lerpf(-L * .5f, L * .5f, t) + s * a + up * (a * a * .13f); };
            net(m, y.n(14, 6), y.n(16, 3), false, up, [&](float u, float t) { return P(u, t); }, [&](float u, float t, vec3, vec3) { const float seam = fabsf(fmodf(t * 8 + .5f, 1.0f) - .5f); return seam < .04f ? C : mix(V(.36f, .52f, .72f), V(.86f, .92f, .97f), clampf(.5f + .5f * sinf(u * 7 + t * 2.5f + 1), 0, 1)); });
            net(m, y.n(14, 6), 1, false, -up, [&](float u, float t) { return P(u, t) - up * .06f; }, [&](float, float, vec3, vec3) { return A * .8f; });
            m.glow = y.lit;
            hose(m, { P(.5f, 0) + up * 1.92f, P(.5f, 1) + up * 1.92f }, { .10f }, y.n(8, 4), y.lit ? V(1, .84f, .45f) : INKY * 2);
            m.glow = false;
            for (int j = 0; j <= 4; j++) {
                const vec3 b = P(.5f, j / 4.0f);
                bar(m, b, b + up * 1.9f, .035f, y.n(4, 3), C);
                for (int g = -1; g <= 1; g += 2) hose(m, { b - up * .1f, V(b.x, 0, z + g * .8f) }, { .09f }, y.n(5, 3), C);
                if (fine) for (int g = 0; g < 2; g++) bar(m, P((float)g, j / 4.0f), b - up * .5f, .03f, 3, C);
            }
        }
        const float e = (k - 1) * 3.5f * W;
        piped(y, { V(-13, 1.0f, -e - 1), V(-13, 1.0f, e + 1) }, .22f, B, false);
        for (int i = 0; i < k; i++) piped(y, { V(-13, 1.0f, (i - (k - 1) * .5f) * 7.0f * W), V(-13, 3.6f, (i - (k - 1) * .5f) * 7.0f * W - 1.0f), V(-12, 3.6f, (i - (k - 1) * .5f) * 7.0f * W - 1.0f) }, .1f, B, false);
    } else if (what == EN_SUNTOWER) {
        const float H = 42;
        turned(m, V(0, 0, 0), UP, { { 0, 3.4f * W, A }, { 1, 2.6f * W, A }, { H * .5f, 2.2f * W, A * .96f }, { H * .8f, 2.0f * W, B }, { H * .82f, 3.0f * W, A } , { H * .84f, 3.0f * W, C } }, y.n(24, 9));
        m.glow = y.lit;
        turned(m, V(0, 0, 0), UP, { { H * .84f, 2.7f * W, y.lit ? V(1, .93f, .74f) : INKY * 2 }, { H * .96f, 2.7f * W, y.lit ? V(1, .93f, .74f) : INKY * 2 } }, y.n(24, 9));
        m.glow = false;
        turned(m, V(0, 0, 0), UP, { { H * .96f, 3.0f * W, C }, { H * .98f, 3.0f * W, A }, { H * 1.02f, 1.6f * W, A }, { H * 1.02f, 0, C } }, y.n(24, 9));
        const int per = tmin(many, 20) * y.n(12, 3);
        for (int i = 0; i < per; i++) { // every mirror looks halfway between the sun and the tower
            const float t = (i + .5f) / per, R = lerpf(13, 48, sqrtf(t));
            const vec3 p = round_(i * GOLD) * R + UP * 2.0f, to = norm(V(0, H * .9f, 0) - p), sun = norm(V(.35f, .75f, -.55f)), n = norm(to + sun);
            const vec3 s = norm(cross(UP, n)), u = cross(n, s);
            const float k = fine ? 1.35f : 2.6f;
            brick(m, p, s * k, u * (k * .8f), n * .07f, C);
            m.quad(p + n * .08f - s * (k * .96f) - u * (k * .76f), p + n * .08f + s * (k * .96f) - u * (k * .76f), p + n * .08f + s * (k * .96f) + u * (k * .76f), p + n * .08f - s * (k * .96f) + u * (k * .76f), mix(V(.42f, .60f, .82f), V(.90f, .95f, 1), S(i, 1)), n);
            bar(m, V(p.x, 0, p.z), p, .09f, y.n(5, 3), C);
        }
        for (int i = 0; i < 2; i++) vessel(y, V(-7 + 5.4f * i, 0, 7), 2.3f, 4.2f, 2, WHITISH * .9f, B);
        slab(y, 4, 10, 0, 4, 4, 9, B), panes(y, V(4.3f, 1, 4), EX * 5.4f, UP * 2.2f, -EZ, 4, 1, GLASS, .7f);
    } else if (what == EN_TRACK) {
        const int k = tmin(many, 12), per = tmax(1, (int)(sqrtf((float)k) + .5f));
        for (int i = 0; i < k; i++) {
            const vec3 c = V((i % per - (per - 1) * .5f) * 7.6f * W, 0, (i / per - ((k - 1) / per) * .5f) * 7.2f), s = norm(V(0, .70f, .72f));
            turned(m, c, UP, { { -.2f, .7f, CONCRETE }, { .25f, .7f, CONCRETE }, { .25f, .24f, C }, { 2.9f, .20f, C }, { 2.9f, .34f, C * .8f }, { 3.4f, .34f, C * .8f }, { 3.4f, 0, C } }, y.n(12, 5));
            for (int g = -1; g <= 1; g++) solar(y, c + UP * 3.5f + s * (g * 1.75f) - EX * (3.2f * W), EX, s, 6.4f * W, 1.6f, 4);
        }
    } else if (what == EN_BATTERY) {
        const int k = tmin(many, 16), per = tmax(1, tmin(k, 4));
        for (int i = 0; i < k; i++) {
            const vec3 o = V((i % per - (per - 1) * .5f) * 4.0f * W, 0, (i / per - ((k - 1) / per) * .5f) * 8.4f);
            slab(y, o.x - 1.35f, o.x + 1.35f, 0, .25f, o.z - 3.2f, o.z + 3.2f, CONCRETE);
            slab(y, o.x - 1.2f, o.x + 1.2f, .25f, 2.85f, o.z - 3.0f, o.z + 3.0f, A);
            slab(y, o.x - 1.22f, o.x + 1.22f, 2.35f, 2.55f, o.z - 3.02f, o.z + 3.02f, B);
            for (int g = -1; g <= 1; g += 2)
                for (int j = 0; j < y.n(5, 2); j++) {
                    const float z = o.z - 2.4f + 4.8f * j / (y.n(5, 2) - 1.0f);
                    brick(m, V(o.x + g * 1.215f, 1.3f, z), EX * .02f, UP * .95f, EZ * .50f, A * .90f);
                    if (fine) for (int e = 0; e < 5; e++) brick(m, V(o.x + g * 1.24f, .65f + e * .12f, z), EX * .015f, UP * .035f, EZ * .38f, INKY * 1.6f);
                    if (fine) glim(y, V(o.x + g * 1.24f, 2.0f, z + .3f), .035f, S(i * 9 + j, g + 2) < .9f ? V(.3f, 1, .45f) : V(1, .7f, .2f));
                }
            for (int j = 0; j < 3; j++) turned(m, V(o.x, 2.85f, o.z - 1.9f + 1.9f * j), UP, { { 0, .72f, C }, { .28f, .72f, C }, { .28f, .62f, INKY }, { .18f, .62f, INKY }, { .18f, 0, INKY * 1.5f } }, y.n(18, 6));
            slab(y, o.x - .45f, o.x + .45f, .25f, 1.7f, o.z - 3.7f, o.z - 3.05f, C);
            if (fine) slab(y, o.x - .2f, o.x + .2f, 1.95f, 2.25f, o.z - 3.05f, o.z - 3.0f, YEL);
        }
    } else if (what == EN_RIG) {
        const float X = 15 * W, Z = 13, D = 14;
        for (int i = 0; i < 4; i++) {
            const vec3 c = V(i & 1 ? X * .8f : -X * .8f, 0, i & 2 ? Z * .78f : -Z * .78f);
            hose(m, { c * 1.18f, c + UP * D }, { 1.3f, 1.2f }, y.n(16, 6), B);
            hose(m, { c * 1.18f, c * 1.165f + UP * 2.2f }, { 1.42f }, y.n(16, 6), mix(B, V(.12f, .16f, .10f), .8f));
        }
        for (int s = 0; s < 4; s++) {
            const vec3 c[4] = { V(-X * .8f, 0, -Z * .78f), V(X * .8f, 0, -Z * .78f), V(X * .8f, 0, Z * .78f), V(-X * .8f, 0, Z * .78f) }, a = c[s], b = c[(s + 1) % 4];
            bar(m, a * 1.16f + UP * 1.5f, b * 1.02f + UP * (D - .8f), .4f, y.n(7, 4), B), bar(m, b * 1.16f + UP * 1.5f, a * 1.02f + UP * (D - .8f), .4f, y.n(7, 4), B);
        }
        for (int lv = 0; lv < 3; lv++) {
            const float h = D + lv * 4.6f, k = lv == 2 ? .92f : 1;
            slab(y, -X * k, X * k, h, h + .6f, -Z * k, Z * k, C);
            guard(y, { V(-X * k, h + .6f, -Z * k), V(0, h + .6f, -Z * k), V(X * k, h + .6f, -Z * k), V(X * k, h + .6f, 0), V(X * k, h + .6f, Z * k), V(0, h + .6f, Z * k), V(-X * k, h + .6f, Z * k), V(-X * k, h + .6f, 0), V(-X * k, h + .6f, -Z * k) }, 1.2f, YEL);
            if (lv < 2) for (int i = 0; i < 7; i++) {
                const float a = i * .9f + lv, w = 1.8f + 2.0f * S(i, lv);
                const vec3 p = V(X * .72f * cosf(a), h + .6f, Z * .68f * sinf(a));
                slab(y, p.x - w, p.x + w, p.y, p.y + 3.2f, p.z - 1.7f, p.z + 1.7f, i % 3 == 0 ? A : i % 3 == 1 ? B : C * .9f);
                panes(y, V(p.x - w, p.y + 1.4f, p.z - 1.7f), EX * (2 * w), UP * .9f, -EZ, 4, 1, GLASS, .7f);
            }
            for (int i = 0; i < 6; i++) if (lv < 2) slab(y, lerpf(-X * .9f, X * .9f, i / 5.0f) - .15f, lerpf(-X * .9f, X * .9f, i / 5.0f) + .15f, h + .6f, h + 4.6f, -Z * .9f, -Z * .9f + .3f, C * .85f);
        }
        const float T = D + 9.8f;
        lattice(m, fine, 4, y.n(11, 4), .12f, [&](int l, float t) { const float w = lerpf(3.6f, 1.0f, t); return V(X * .15f + (l == 0 || l == 3 ? -w : w), T + 26 * t, (l < 2 ? -w : w)); }, [&](float t) { return (int)(t * 6) % 2 ? A : B; });
        slab(y, X * .15f - 1.4f, X * .15f + 1.4f, T + 26, T + 27, -1.4f, 1.4f, C);
        bar(m, V(X * .15f, 6, 0), V(X * .15f, T + 26, 0), .22f, y.n(7, 4), STEEL);
        glim(y, V(X * .15f, T + 27.5f, 0), .4f, RED);
        slab(y, X * .45f, X * .9f, T, T + 5.5f, -Z * .7f, Z * .3f, WHITISH * .9f); // where the crew lives
        for (float h : { .8f, 3.2f }) panes(y, V(X * .47f, T + h, -Z * .7f), EX * (X * .41f), UP * 1.5f, -EZ, 6, 1, GLASS, .7f);
        turned(m, V(X * .98f, T + 6.8f, -Z * .55f), UP, { { -.4f, 0, C }, { -.4f, 6, C }, { 0, 6.2f, C }, { 0, 5.4f, V(.20f, .36f, .26f) }, { 0, 4.9f, WHITISH }, { 0, 2.9f, V(.20f, .36f, .26f) }, { 0, 0, V(.20f, .36f, .26f) } }, y.n(8, 8));
        for (int g = -1; g <= 1; g += 2) slab(y, X * .98f + g * .95f - .22f, X * .98f + g * .95f + .22f, T + 6.8f, T + 6.84f, -Z * .55f - 1.5f, -Z * .55f + 1.5f, WHITISH);
        slab(y, X * .98f - .9f, X * .98f + .9f, T + 6.8f, T + 6.84f, -Z * .55f - .22f, -Z * .55f + .22f, WHITISH);
        for (int g = -1; g <= 1; g += 2) hose(m, { V(X * .85f, T + .5f, -Z * .55f + g * 3), V(X * 1.05f, T + 6.4f, -Z * .55f + g * 3) }, { .25f }, y.n(6, 4), C);
        truss(y, V(-X, T, Z * .3f), V(-X - 15, T + 11, Z * .3f), 1.4f, 1.4f, 12, .08f, B); // gas nobody wants burns far out
        if (y.lit) flames(m, V(-X - 15.5f, T + 11.6f, Z * .3f), 6, y.n(12, 4), fine, V(1, .42f, .08f), V(1, .86f, .38f), r);
        turned(m, V(-X * .6f, T, -Z * .6f), UP, { { 0, 1.0f, YEL }, { 5, .9f, YEL }, { 5, 1.4f, YEL * .9f }, { 7.4f, 1.4f, YEL }, { 7.4f, 0, YEL } }, y.n(14, 6)); // a crane
        truss(y, V(-X * .6f, T + 6.4f, -Z * .7f), V(-X * .9f, T + 13, -Z * .7f - 14), .9f, .9f, 12, .05f, YEL);
        bar(m, V(-X * .9f, T + 13, -Z * .7f - 14), V(-X * .9f, T - 2, -Z * .7f - 14), .05f, 3, INKY);
        clutter(y, V(-X * .35f, T + .6f, Z * .5f), EX * (X * .45f), EZ * (Z * .3f), UP, 22, 3);
        for (int i = 0; i < 4; i++) bar(m, V(X * .15f + (i & 1 ? .8f : -.8f), 0, i & 2 ? .8f : -.8f), V(X * .15f + (i & 1 ? .8f : -.8f), D, i & 2 ? .8f : -.8f), .28f, y.n(7, 4), STEEL * .8f);
    } else if (what == EN_PUMPS) {
        const int k = tmin(many, 6);
        const float X = k * 2.4f + 1.6f;
        slab(y, -X, X, 5.0f, 5.9f, -4 * W, 4 * W, A), slab(y, -X - .03f, X + .03f, 5.25f, 5.6f, -4 * W - .03f, 4 * W + .03f, B);
        slab(y, -X - 1, X + 1, -.12f, 0, -6.5f, 6.5f, CONCRETE);
        for (int i = 0; i < k; i++) {
            const float x = (i - (k - 1) * .5f) * 4.6f;
            slab(y, x - .7f, x + .7f, 0, .18f, -2.6f, 2.6f, CONCRETE * 1.2f);
            if (i % 2 == 0 || k < 3) hose(m, { V(x, .1f, 0), V(x, 5, 0) }, { .19f }, y.n(12, 5), WHITISH);
            for (int g = -1; g <= 1; g += 2) {
                const vec3 o = V(x, .18f, g * 1.5f);
                slab(y, x - .32f, x + .32f, .18f, 1.75f, o.z - .42f, o.z + .42f, A), slab(y, x - .34f, x + .34f, 1.75f, 2.2f, o.z - .44f, o.z + .44f, B);
                for (int e = -1; e <= 1; e += 2) {
                    m.glow = y.lit;
                    m.quad(V(x + e * .325f, 1.25f, o.z - .28f), V(x + e * .325f, 1.25f, o.z + .28f), V(x + e * .325f, 1.6f, o.z + .28f), V(x + e * .325f, 1.6f, o.z - .28f), y.lit ? V(.70f, .92f, .80f) : INKY * 2, EX * (float)e);
                    m.glow = false;
                    if (fine) for (int j = 0; j < 2; j++) {
                        const float z = o.z - .24f + .48f * j;
                        brick(m, V(x + e * .37f, .95f, z), EX * .05f, UP * .16f, EZ * .045f, j ? V(.10f, .38f, .18f) : INKY);
                        hose(m, curve({ V(x + e * .36f, .8f, z), V(x + e * .55f, .35f, z), V(x + e * .5f, .5f, z + .1f), V(x + e * .33f, 1.7f, z + .05f) }, 5), { .022f }, 5, INKY, false);
                    }
                }
            }
            for (int j = 0; j < 4; j++) { m.glow = y.lit; slab(y, x - .9f, x + .9f, 4.96f, 5.0f, -3 * W + j * 2 * W - .22f, -3 * W + j * 2 * W + .22f, y.lit ? V(1, .98f, .92f) : WHITISH); m.glow = false; }
        }
        slab(y, -X - 2.6f, -X - 1.2f, 0, 7.4f, -5.6f, -5.3f, C), slab(y, -X - 2.65f, -X - 1.15f, 5.4f, 7.5f, -5.7f, -5.2f, B); // the prices
        m.glow = y.lit;
        for (int j = 0; j < 4; j++) for (int e = 0; e < 3; e++) slab(y, -X - 2.4f + e * .36f, -X - 2.14f + e * .36f, 2.5f + j * .65f, 2.95f + j * .65f, -5.68f, -5.6f, y.lit ? j % 2 ? V(1, .35f, .20f) : V(.4f, 1, .5f) : INKY);
        m.glow = false;
        slab(y, -X * .7f, X * .7f, 0, 3.6f, 8.5f, 13.5f, WHITISH * .92f), slab(y, -X * .72f, X * .72f, 3.6f, 4.1f, 8.2f, 13.6f, B); // the shop
        panes(y, V(-X * .66f, .5f, 8.5f), EX * (X * 1.32f), UP * 2.6f, -EZ, k * 2 + 1, 1, GLASS, .9f);
    } else if (what == EN_GEO) {
        const int k = tmin(many, 6);
        slab(y, -k * 4.0f - 1, k * 4.0f + 6, -.2f, 0, -6, 6, CONCRETE * .8f);
        for (int i = 0; i < k; i++) {
            const vec3 o = V((i - (k - 1) * .5f) * 8.0f, 0, -2.4f);
            hose(m, { o, o + UP * 3.0f }, { .32f }, y.n(12, 5), C);
            for (float h : { .8f, 1.6f, 2.4f }) valve(y, o + UP * h, h > 1 && h < 2 ? EX : -EZ, .27f, RED * .8f), collar(y, o + UP * (h + .35f), UP, .32f, C * .8f);
            piped(y, { o + UP * 3.0f, o + UP * 3.7f, o + V(0, 3.7f, 2.2f), o + V(0, 1.2f, 2.2f), o + V(0, 1.2f, 5.4f) }, .30f, A);
            const vec3 s = o + V(3.4f, 0, .8f); // where steam gets out without a scream
            turned(m, s, UP, { { 0, 1.0f, CONCRETE }, { 3.4f, 1.0f, A }, { 4.4f, 1.0f, B }, { 5.0f, 1.0f, A }, { 5.0f, .85f, INKY }, { 4.0f, 0, INKY } }, y.n(20, 8));
            piped(y, { o + UP * 2.0f + EX * .3f, o + V(1.6f, 2.0f, 0), s + V(-.9f, 1.6f, -.2f) }, .2f, A * .9f);
            if (y.lit) billow(y, s + UP * 4.6f, V(3.5f, 0, 1), 9, .75f, 2.2f, sd + i, V(.80f, .82f, .84f), V(1, 1, 1), y.n(24, 7), y.n(24, 8));
        }
        piped(y, { V(-k * 4.0f, 1.2f, 3), V(0, 1.2f, 3), V(0, 3.4f, 3), V(2.2f, 3.4f, 3), V(2.2f, 1.2f, 3), V(k * 4.0f + 5, 1.2f, 3) }, .5f, A);
        for (int i = 0; i <= k * 2; i++) slab(y, -k * 4.0f + i * 4.0f - .15f, -k * 4.0f + i * 4.0f + .15f, 0, .75f, 2.5f, 3.5f, CONCRETE);
    } else if (what == EN_FUSION) {
        const float R = 5 * W, r0 = 1.9f;
        const vec3 HOT = V(1, .62f, .92f);
        m.glow = y.lit;
        donut(m, V(0, 4.2f, 0), EX, EZ, R, r0 * .62f, y.n(48, 16), y.n(14, 6), [&](vec3 n) { return y.lit ? mix(HOT, V(.72f, .55f, 1), clampf(.5f + .5f * n.y, 0, 1)) : INKY * 2; });
        m.glow = false;
        const int coils = 14, open = 3; // three coils are left out, to look inside
        for (int i = 0; i < coils; i++) {
            const float a = 2 * PI * (i + .5f) / coils - PI / 2;
            const vec3 d = round_(a), c = d * R + UP * 4.2f;
            if (i >= open || !y.lit || true) {
                std::vector<vec3> l;
                const int n = y.n(20, 8);
                for (int j = 0; j <= n; j++) { const float t = 2 * PI * j / n; l.push_back(c + d * (cosf(t) * r0 * (cosf(t) < 0 ? .92f : 1.35f)) + UP * (sinf(t) * r0 * 1.45f)); }
                hose(m, l, { .30f }, y.n(7, 4), B, false);
            }
            if (i >= open) { // the shell between them
                const float w = PI / coils * .92f;
                net(m, y.n(4, 2), y.n(16, 7), false, d, [&](float u, float t) { const vec3 e = round_(a + (u * 2 - 1) * w + PI / coils); const float th = 2 * PI * lerpf(-.36f, .36f, t); return e * (R + cosf(th) * r0 * 1.1f) + UP * (4.2f + sinf(th) * r0 * 1.2f); }, [&](float, float t, vec3, vec3) { return t > .46f && t < .54f ? C : A; });
            }
            slab(y, d.x * (R + r0) * 1.1f - .22f, d.x * (R + r0) * 1.1f + .22f, 0, 2.4f, d.z * (R + r0) * 1.1f - .22f, d.z * (R + r0) * 1.1f + .22f, C);
            if (i % 2) piped(y, { d * (R + r0 * 1.5f) + UP * 4.2f, d * (R + r0 + 3.2f) + UP * 4.2f, d * (R + r0 + 3.2f) }, .32f, i % 4 == 1 ? A : B);
        }
        for (float h : { 1.1f, 7.3f }) donut(m, V(0, h, 0), EX, EZ, R * 1.12f, .34f, y.n(44, 14), y.n(8, 4), [&](vec3) { return C; });
        turned(m, V(0, .6f, 0), UP, { { 0, 1.5f, C }, { 0.4f, 1.1f, B }, { 7.2f, 1.1f, B }, { 7.6f, 1.5f, C }, { 8.0f, 1.5f, C }, { 8.0f, .4f, A }, { 9.4f, .4f, A }, { 9.4f, 0, A } }, y.n(22, 8));
        if (fine) for (int j = 0; j < 12; j++) donut(m, V(0, 1.3f + .54f * j, 0), EX, EZ, 1.13f, .10f, 20, 4, [&](vec3) { return B * .8f; });
        turned(m, V(0, 0, 0), UP, { { -.2f, R + r0 + 4.2f, CONCRETE * .8f }, { .1f, R + r0 + 4.2f, CONCRETE }, { .1f, R + r0 + 3.9f, YEL }, { .1f, R + r0 + 3.7f, CONCRETE }, { .1f, 0, CONCRETE } }, y.n(44, 14));
        for (int i = 0; i < 6; i++) { const vec3 d = round_(i * PI / 3 + .3f) * (R + r0 + 2.3f); brick(m, d + UP * .95f, round_(i * PI / 3 + .3f) * .4f, UP * .85f, round_(i * PI / 3 + .3f + PI / 2) * .7f, A * .85f); }
    } else if (what == EN_TESLA) {
        const float H = 5;
        turned(m, V(0, 0, 0), UP, { { 0, 1.7f * W, C * .6f }, { .5f, 1.7f * W, C }, { .5f, 0, C * .8f } }, y.n(28, 10));
        for (int i = 0; i < 8; i++) brick(m, round_(i * PI / 4) * (1.25f * W) + UP * .75f, round_(i * PI / 4) * .5f, UP * .25f, round_(i * PI / 4 + PI / 2) * .04f, V(.22f, .16f, .12f));
        std::vector<vec3> l;
        for (int i = 0; i <= y.n(130, 40); i++) { const float t = i / (float)y.n(130, 40); l.push_back(round_(t * 2 * PI * 6) * lerpf(.85f, 1.7f, t) * W + UP * (.85f + .25f * t)); }
        hose(m, l, { .055f }, y.n(6, 3), V(.82f, .46f, .24f));
        turned(m, V(0, .5f, 0), UP, { { 0, .42f, INKY }, { .3f, .42f, B }, { H - .3f, .42f, B }, { H - .3f, .48f, INKY }, { H, .48f, INKY }, { H, 0, INKY } }, y.n(22, 8));
        if (fine) for (int i = 0; i < 40; i++) donut(m, V(0, .9f + (H - 1.0f) * i / 40, 0), EX, EZ, .425f, .03f, 16, 3, [&](vec3) { return B * (i % 2 ? 1.0f : .85f); });
        for (int i = 0; i < 2; i++) donut(m, V(0, H + 1.0f + .5f * i, 0), EX, EZ, (i ? .75f : 1.15f) * W, i ? .22f : .34f, y.n(36, 12), y.n(12, 5), [&](vec3 n) { return chrome(n, V(.70f, .80f, .92f), V(.34f, .30f, .30f)); });
        turned(m, V(0, H + .4f, 0), UP, { { 0, .1f, STEEL }, { .6f, 1.1f, STEEL }, { .62f, 0, STEEL } }, y.n(20, 8));
        if (y.lit) {
            m.glow = true;
            for (int i = 0; i < tmin(many, 14); i++) { // it looks for a way to the ground
                const vec3 d = norm(round_(i * GOLD + S(i, 1)) + UP * (.9f * S(i, 2) - .35f));
                std::vector<vec3> p = { V(0, H + 1.1f, 0) + V(d.x, 0, d.z) * (1.4f * W) };
                const int n = 9;
                for (int j = 1; j <= n; j++) p.push_back(p[0] + d * (3.4f * (.6f + .6f * S(i, 3)) * j / n) + V(S(i, j + 10) - .5f, S(i, j + 30) - .5f, S(i, j + 50) - .5f) * .62f);
                hose(m, p, { .05f, .045f, .04f, .035f, .03f, .025f, .02f, .015f, .01f, .004f }, y.n(4, 3), V(.80f, .74f, 1));
                if (fine) for (int j = 3; j < 8; j += 2) hose(m, { p[j], p[j] + (d + V(S(i, j + 70) - .5f, S(i, j + 90) - .5f, S(i, j + 110) - .5f) * 1.9f) * .45f, p[j] + (d + V(S(i, j + 71) - .5f, S(i, j + 91) - .5f, S(i, j + 111) - .5f) * 2.4f) * .9f }, { .02f, .013f, .004f }, 3, V(.66f, .60f, 1));
            }
            m.glow = false;
        }
    } else if (what == EN_WHEEL) {
        const float R = 3.0f;
        const int n = tmax(8, tmin(many, 20)) + 4;
        const vec3 WOOD = A, c = V(0, R + .5f, 0);
        for (int g = -1; g <= 1; g += 2) {
            const vec3 o = c + EZ * (g * .75f * W);
            for (float k : { 1.0f, .78f }) for (int i = 0; i < n; i++) { const float a0 = 2 * PI * i / n, a1 = 2 * PI * (i + 1) / n; const vec3 p = o + (EX * cosf(a0) + UP * sinf(a0)) * (R * k), e = o + (EX * cosf(a1) + UP * sinf(a1)) * (R * k); plank(m, p, e, .20f, .10f, WOOD * (.85f + .25f * S(i, g + 2))); }
            for (int i = 0; i < 8; i++) { const vec3 d = EX * cosf(i * PI / 4 + .2f) + UP * sinf(i * PI / 4 + .2f); plank(m, o + d * .2f, o + d * (R * .98f), .16f, .12f, WOOD * .9f); }
        }
        for (int i = 0; i < n; i++) {
            const float a = 2 * PI * i / n;
            const vec3 d = EX * cosf(a) + UP * sinf(a), t = -EX * sinf(a) + UP * cosf(a), p = c + d * (R * .90f);
            brick(m, p, d * (R * .13f), EZ * (.74f * W), t * .035f, WOOD * (.75f + .3f * S(i, 5)));
            if (y.lit && d.x > .15f && fine) brick(m, p + t * -.10f, d * (R * .10f), EZ * (.68f * W), t * .08f, V(.52f, .70f, .76f)); // water in it
        }
        turned(m, c - EZ * 1.9f, EZ, { { 0, 0, INKY }, { 0, .22f, V(.30f, .22f, .15f) }, { 3.8f, .22f, V(.30f, .22f, .15f) }, { 3.8f, 0, INKY } }, y.n(12, 6));
        for (int g = -1; g <= 1; g += 2) {
            for (int e = -1; e <= 1; e += 2) plank(m, V(e * 1.5f, 0, g * 1.5f), c + V(0, .1f, g * 1.5f), .26f, .26f, WOOD * .8f);
            plank(m, V(-1.1f, 1.0f, g * 1.5f), V(1.1f, 1.0f, g * 1.5f), .2f, .2f, WOOD * .75f);
        }
        const float ty = c.y + R + .35f; // the race that feeds it
        slab(y, .4f, 7.5f, ty, ty + .1f, -.65f * W, .65f * W, WOOD * .8f);
        for (int g = -1; g <= 1; g += 2) slab(y, .4f, 7.5f, ty, ty + .55f, g * .65f * W - .05f, g * .65f * W + .05f, WOOD * .9f);
        for (float x : { 3.6f, 6.8f }) for (int g = -1; g <= 1; g += 2) plank(m, V(x, 0, g * .8f), V(x, ty, g * .55f), .2f, .2f, WOOD * .75f);
        if (y.lit) {
            slab(y, .3f, 7.45f, ty + .1f, ty + .38f, -.6f * W, .6f * W, V(.46f, .66f, .74f));
            net(m, y.n(7, 3), y.n(12, 5), false, EX, [&](float u, float t) { return V(.3f + 1.15f * sinf(t * 1.5f), ty + .38f - 2.6f * t * t, (u - .5f) * 1.2f * W) + V(1, 0, 1) * (.10f * bumpy(V(u * 6, t * 8, 0), 1, sd)); }, [&](float u, float t, vec3, vec3) { return mix(V(.50f, .70f, .78f), V(.95f, .98f, 1), clampf(t + .5f * bumpy(V(u * 9, t * 5, 2), 1, sd), 0, 1)); });
        }
        for (int i = 0; i < 2; i++) slab(y, -4.2f, 4.2f, 0, .45f, i ? 1.3f : -1.75f, i ? 1.75f : -1.3f, C);
    } else if (what == EN_TIDAL) {
        const int k = tmin(many, 4);
        for (int i = 0; i < k; i++) {
            const vec3 o = V((i - (k - 1) * .5f) * 17 * W, 0, 0), c = o + UP * 10;
            for (int j = 0; j < 3; j++) { const vec3 d = round_(j * 2.0944f + .5f); hose(m, { o + UP * 5, o + d * 5 + UP * .6f }, { .55f, .4f }, y.n(10, 5), C); turned(m, o + d * 5, UP, { { 0, 1.2f, C * .8f }, { .7f, 1.1f, C }, { 1.0f, .5f, C }, { 1.0f, 0, C } }, y.n(14, 6)); }
            hose(m, { o + UP * 3.5f, c }, { .8f, .6f }, y.n(14, 6), A);
            turned(m, c + EZ * 3.6f, -EZ, { { 0, 0, B }, { .3f, .55f, B }, { 1.2f, .95f, A }, { 5.4f, 1.0f, A }, { 6.2f, .8f, A } , { 6.2f, 0, C } }, y.n(20, 8));
            rotorAt(y, c - EZ * 2.9f, -EZ, 6.4f, 3, S(i, 1) * 2, .17f, A, B);
        }
    } else if (what == EN_GASTURB) { // cut open, so that one sees what turns
        const float L = 9;
        auto rad = [&](float t) { return t < .5f ? lerpf(1.5f, .95f, t / .5f) : t < .66f ? 1.15f : lerpf(1.05f, 1.7f, (t - .66f) / .34f); };
        turned(m, V(-L * .5f, 2.4f, 0), EX, { { 0, 0, C }, { 0, .3f, C }, { L * .5f, .55f, C }, { L * .66f, .55f, C * .9f }, { L, .4f, C }, { L, 0, C } }, y.n(18, 8));
        const int stages = tmax(6, tmin(many, 16));
        for (int s = 0; s < stages; s++) {
            const float t = s < stages * .7f ? .03f + .46f * s / (stages * .7f) : .70f + .27f * (s - stages * .7f) / tmax(1.0f, stages * .3f);
            const vec3 c = V(-L * .5f + L * t, 2.4f, 0);
            const float R = rad(t) * W * .94f;
            const int n = y.n(26, 9);
            turned(m, c, EX, { { -.09f, .5f, C * .8f }, { -.09f, R * .5f, C }, { .09f, R * .5f, C * .9f }, { .09f, .5f, C * .8f } }, y.n(20, 8));
            for (int i = 0; i < n; i++) {
                const float a = 2 * PI * (i + s * .37f) / n;
                const vec3 d = UP * cosf(a) + EZ * sinf(a), e = UP * -sinf(a) + EZ * cosf(a), k = norm(e * .62f + EX * .55f) * (R * .11f * (fine ? 1 : 2.2f));
                const vec3 g = t > .66f ? mix(V(.82f, .54f, .30f), B, t * .4f) : A;
                m.quad(c + d * (R * .48f) - k, c + d * (R * .48f) + k, c + d * R + k * 1.15f, c + d * R - k * 1.15f, g * (.85f + .2f * S(i, s)), cross(k, d));
                m.quad(c + d * (R * .48f) - k, c + d * (R * .48f) + k, c + d * R + k * 1.15f, c + d * R - k * 1.15f, g * .7f, -cross(k, d));
            }
        }
        for (int side = 0; side < 2; side++) // the casing, its upper front quarter taken off
            net(m, y.n(22, 9), y.n(30, 10), false, side ? UP + EZ : -UP + EZ, [&](float u, float t) { const float a = lerpf(-.1f, PI * 1.5f, u); const float R = rad(t) * W + (side ? 0 : .10f); return V(-L * .5f + L * t, 2.4f, 0) + (UP * cosf(a) + EZ * sinf(a)) * R; }, [&](float, float t, vec3, vec3) { return side ? A * .45f : fmodf(t * 9, 1.0f) < .12f ? B : A * .92f; });
        for (int i = 0; i < 9; i++) { const float a = 2 * PI * i / 9; const vec3 d = UP * cosf(a) + EZ * sinf(a); m.glow = y.lit; hose(m, { V(L * .02f, 2.4f, 0) + d * (.85f * W), V(L * .14f, 2.4f, 0) + d * (.80f * W) }, { .16f, .20f }, y.n(9, 4), y.lit ? V(1, .55f, .18f) : B); m.glow = false; }
        for (float x : { -3.6f, .6f, 3.6f }) for (int g = -1; g <= 1; g += 2) hose(m, { V(x, 1.4f, g * .5f), V(x, .3f, g * 1.4f) }, { .13f }, y.n(6, 4), C);
        slab(y, -5.2f, 5.2f, 0, .3f, -1.8f, 1.8f, CONCRETE);
        slab(y, 4.7f, 7.4f, .3f, 3.6f, -1.5f, 1.5f, B), slab(y, -5.2f, 7.6f, 0, .3f, -1.8f, 1.8f, CONCRETE);
        clutter(y, V(-4.4f, .3f, -1.4f), EX * .7f, EZ * .3f, UP, 5, .8f);
    } else { // somewhere to plug in a car
        const int k = tmin(many, 8);
        const float X = k * 1.6f;
        slab(y, -X - .4f, X + .4f, -.1f, 0, -5.4f, 1, CONCRETE * .55f);
        for (int i = 0; i <= k; i++) slab(y, -X + i * 3.2f - .06f, -X + i * 3.2f + .06f, 0, .015f, -5.2f, -.5f, WHITISH);
        slab(y, -X, X, 0, .16f, -.3f, .9f, CONCRETE);
        for (int i = 0; i < k; i++) {
            const float x = -X + 1.6f + i * 3.2f;
            pillow(m, V(x, 1.05f, .25f), EX * (.33f * W), UP * .92f, EZ * .20f, .3f, y.n(18, 8), y.n(12, 5), A);
            slab(y, x - .20f * W, x + .20f * W, 1.35f, 1.7f, .02f, .06f, INKY);
            m.glow = y.lit;
            slab(y, x - .17f * W, x + .17f * W, 1.39f, 1.66f, .0f, .03f, y.lit ? mix(CYAN, V(.4f, 1, .6f), S(i, 1)) : INKY * 2);
            slab(y, x - .30f * W, x + .30f * W, 1.86f, 1.90f, .03f, .06f, y.lit ? B * 1.2f : B);
            m.glow = false;
            if (fine) hose(m, curve({ V(x + .3f * W, 1.1f, .2f), V(x + .52f * W, .5f, .05f), V(x + .42f * W, .3f, 0), V(x + .36f * W, .95f, .02f) }, 6), { .028f }, 6, INKY, false), brick(m, V(x + .35f * W, 1.05f, .05f), EX * .05f, UP * .12f, EZ * .06f, INKY * 1.4f);
            slab(y, x - .5f, x + .5f, 0, .014f, -3.4f, -2.4f, B);
        }
        for (int g = -1; g <= 1; g += 2) hose(m, { V(g * X * .8f, 0, .75f), V(g * X * .8f, 3.0f, .75f), V(g * X * .8f, 3.55f, -2) }, { .11f }, y.n(8, 4), C);
        solar(y, V(-X, 3.55f, -1.9f), EX, norm(V(0, -.24f, 1)), 2 * X, 5.6f, tmax(2, k * 2));
    }
    wear(m, v[SF_WORN], sd, V(.40f, .30f, .20f));
    landed(m, out, v[SF_SIZE], sd);
}
