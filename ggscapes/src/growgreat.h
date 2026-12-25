// growgreat.h - more great works: a seed vault, torii, tunnels, pyramids, obelisks, spiral towers, treehouses, monasteries on a cliff,
// stones that were stood up, tombs, dishes that listen, forts in the sea, and what is left of factories. Included by growwonder.h after
// its enums, inside the same namespace. Made in meters, looking toward -z, like everything there.
#pragma once

// ---- tools
static vec3 hue(float t) { return V(.55f + .40f * cosf(6.283f * t), .55f + .40f * cosf(6.283f * (t - .33f)), .55f + .40f * cosf(6.283f * (t - .67f))); }
static vec3 fromSide(int s, float x, float h, float out) { return s == 0 ? V(x, h, -out) : s == 1 ? V(out, h, x) : s == 2 ? V(-x, h, out) : V(-out, h, -x); } // the four sides of something square; 0 is the front
static void slope4(Mold& m, float x, float y0, float y1, float in, vec3 col) { // a square block with leaning walls
    for (int s = 0; s < 4; s++) m.quad(fromSide(s, -x, y0, x), fromSide(s, x, y0, x), fromSide(s, x - in, y1, x - in), fromSide(s, -x + in, y1, x - in), col * (.93f + .04f * s), fromSide(s, 0, .1f, 1));
    m.quad(V(-x + in, y1, -x + in), V(x - in, y1, -x + in), V(x - in, y1, x - in), V(-x + in, y1, x - in), col * 1.06f, UP);
}
static void archWall(Yard& y, float c, float x0, float x1, float y0, float H, float half, float spring, float z0, float z1, vec3 col, vec3 in) { // a wall with a round arch through it
    slab(y, x0, c - half, y0, H, z0, z1, col), slab(y, c + half, x1, y0, H, z0, z1, col);
    const int n = y.n(16, 6);
    for (int i = 0; i < n; i++) {
        const float a = PI - PI * i / n, b = PI - PI * (i + 1) / n;
        const vec3 p = V(c + half * cosf(a), spring + half * sinf(a), 0), q = V(c + half * cosf(b), spring + half * sinf(b), 0), P = V(p.x, H, 0), Q = V(q.x, H, 0);
        y.m.quad(p + EZ * z0, q + EZ * z0, Q + EZ * z0, P + EZ * z0, col, -EZ), y.m.quad(p + EZ * z1, q + EZ * z1, Q + EZ * z1, P + EZ * z1, col, EZ);
        y.m.quad(p + EZ * z0, q + EZ * z0, q + EZ * z1, p + EZ * z1, in, V(-cosf((a + b) * .5f), -sinf((a + b) * .5f), 0));
    }
    y.m.quad(V(c - half, H, z0), V(c + half, H, z0), V(c + half, H, z1), V(c - half, H, z1), col * 1.05f, UP);
}
static void archPanel(Yard& y, vec3 o, vec3 X, float half, float h, vec3 out, vec3 col, bool lit) { // a pointed niche or window drawn on a wall, o its foot
    const vec3 p = o + out * .04f, a = p - X * half, b = p + X * half, u = UP * (h - half * 1.1f);
    y.m.glow = lit;
    y.m.quad(a, b, b + u, a + u, col, out);
    if (y.fine) y.m.quad(a + u, b + u, b * .5f + p * .5f + UP * (h - half * .35f), a * .5f + p * .5f + UP * (h - half * .35f), col, out), y.m.tri(a * .5f + p * .5f + UP * (h - half * .35f), b * .5f + p * .5f + UP * (h - half * .35f), p + UP * h, col, out);
    else y.m.tri(a + u, b + u, p + UP * h, col, out);
    y.m.glow = false;
}
static void sweptRoof(Yard& y, vec3 c, float hx, float hz, float h, vec3 tile) { // tiles that swing up at the corners
    Mold& m = y.m;
    const float rx = tmax(0.0f, hx - hz * .9f);
    auto at = [&](int s, float u, float t) {
        const float k = u * 2 - 1, g = s & 1 ? 1.0f : -1.0f;
        vec3 p = s < 2 ? mix(V(k * hx, 0, g * hz), V(k * rx, 0, 0), t) : mix(V(g * hx, 0, k * hz), V(g * rx, 0, 0), t);
        p.y = h * powf(t, 1.55f) + h * .30f * powf(fabsf(k), 5) * (1 - t) * (1 - t);
        return c + p;
    };
    for (int s = 0; s < 4; s++) {
        const vec3 out = s < 2 ? EZ * (s ? 1.0f : -1.0f) : EX * (s == 3 ? 1.0f : -1.0f);
        const int nu = y.n(22, 6);
        net(m, nu, y.n(6, 3), false, UP * 1.2f + out, [&](float u, float t) { return at(s, u, t); }, [&](float u, float t, vec3, vec3) { return tile * ((((int)(u * nu + .5f)) & 1 ? .74f : 1.02f) * (.88f + .16f * t)); });
        net(m, y.n(10, 4), 1, false, -UP, [&](float u, float t) { const vec3 e = at(s, u, 0) - UP * .16f; return t < .5f ? e : V(lerpf(e.x, c.x, .45f), c.y - .06f, lerpf(e.z, c.z, .45f)); }, [&](float, float, vec3, vec3) { return V(.30f, .17f, .12f); });
        net(m, y.n(10, 4), 1, false, out, [&](float u, float t) { return at(s, u, 0) - UP * (.16f * t); }, [&](float, float, vec3, vec3) { return tile * .6f; });
    }
    if (!y.fine) return;
    for (int k = 0; k < 4; k++) { // hips
        std::vector<vec3> p;
        for (int i = 0; i <= 6; i++) p.push_back(at(k & 1, k & 2 ? 1.0f : 0.0f, i / 6.0f) + UP * .06f);
        hose(m, p, { .13f }, 6, tile * .7f);
    }
    if (rx > .1f) hose(m, { c + V(-rx - .2f, h + .22f, 0), c + V(-rx * .6f, h + .1f, 0), c + V(rx * .6f, h + .1f, 0), c + V(rx + .2f, h + .22f, 0) }, { .2f }, 6, tile * .66f);
}
static void megalith(Yard& y, vec3 c, vec3 X, vec3 Y, vec3 Z, float rough, u32 s, vec3 a, vec3 b, int n, int rows) { // a big stone somebody chose for its shape
    auto e = [](float v, float k) { return (v < 0 ? -1 : 1) * powf(fabsf(v), k); };
    net(y.m, n, rows, true, BODY, [&](float u, float t) {
        const float g = 2 * PI * u, h = PI * (t - .5f);
        const vec3 d = V(e(cosf(h), .5f) * e(cosf(g), .55f), e(sinf(h), .65f), e(cosf(h), .5f) * e(sinf(g), .55f));
        const float k = (1 + rough * .45f * bumpy(d, 1.5f, s)) * (1 - .14f * d.y);
        return c + X * (d.x * k) + Y * (d.y * (1 + rough * .22f * bumpy(V(d.x, 0, d.z), 1.4f, s + 3))) + Z * (d.z * k);
    }, [&](float, float, vec3 p, vec3 nn) { return mix(a, b, patch(p, .8f, s)) * (.84f + .16f * nn.y + .22f * bumpy(p, 2.6f, s + 9)); });
}
static void leaves(Yard& y, vec3 c, float R, int n, vec3 a, vec3 b, u32 s) { // a cloud of leaves round a darker middle
    net(y.m, y.n(10, 7), y.n(7, 5), true, BODY, [&](float u, float t) { const float h = PI * (t - .5f); const vec3 d = V(cosf(h) * cosf(2 * PI * u), sinf(h) * .72f, cosf(h) * sinf(2 * PI * u)); return c + d * (R * (y.fine ? .70f : .98f) * (1 + .7f * bumpy(d, 1.9f, s))); }, [&](float, float, vec3, vec3 nn) { return mix(a, b, .25f + .3f * nn.y) * (y.fine ? .62f : .85f); });
    if (!y.fine) return;
    Rng h(s, 3);
    for (int i = 0; i < n; i++) {
        const vec3 d = h.dir(), q = V(d.x, d.y * .72f, d.z), o = c + q * (R * h(.66f, 1.10f) * (1 + .7f * bumpy(q, 1.9f, s))), t = norm(cross(d, h.dir()) + V(0, 1e-4f, 0)), w = norm(cross(t, d + h.dir() * .7f) + V(1e-4f, 0, 0));
        const float k = R * h(.09f, .16f);
        y.m.quad(o - t * k, o + w * (k * .55f), o + t * k, o - w * (k * .55f), mix(a, b, clampf(.4f + .4f * d.y + h(-.25f, .25f), 0, 1)) * h(.85f, 1.12f), norm(d + UP * .3f));
    }
}
static void dishOn(Yard& y, vec3 P, float R, float el, vec3 A, vec3 B) { // a dish and what holds its back, hung up at P
    Mold& m = y.m;
    const vec3 d = V(0, sinf(el), -cosf(el)), u = cross(d, EX), O = P + d * (R * .13f);
    auto at = [&](float a, float t) { return O + (EX * cosf(a) + u * sinf(a)) * (R * t) + d * (R * .27f * t * t); };
    const int n = y.n(40, 14), k = y.n(9, 4);
    net(m, n, k, true, d, [&](float a, float t) { return at(2 * PI * a, t); }, [&](float, float t, vec3, vec3) { return A * ((int)(t * k + .5f) & 1 ? .95f : 1.0f); });
    net(m, n, y.n(5, 3), true, -d, [&](float a, float t) { return at(2 * PI * a, t) - d * (R * .022f); }, [&](float, float, vec3, vec3) { return A * .66f; });
    std::vector<vec3> rim;
    for (int i = 0; i <= n; i++) rim.push_back(at(2 * PI * i / n, 1) - d * (R * .011f));
    hose(m, rim, { R * .016f }, y.n(5, 3), A * .85f, false);
    const vec3 hub = O - d * (R * .20f);
    for (int i = 0; i < y.n(16, 6); i++) { // ribs behind it
        const float a = 2 * PI * i / y.n(16, 6), b = 2 * PI * (i + 1) / y.n(16, 6);
        bar(m, hub + (at(a, .16f) - O), at(a, .62f) - d * (R * .10f), R * .008f, 3, B), bar(m, at(a, .62f) - d * (R * .10f), at(a, .96f) - d * (R * .02f), R * .008f, 3, B);
        if (y.fine) bar(m, at(a, .62f) - d * (R * .10f), at(a, .60f), R * .007f, 3, B), bar(m, at(a, .62f) - d * (R * .10f), at(b, .62f) - d * (R * .10f), R * .007f, 3, B), bar(m, at(a, .62f) - d * (R * .10f), at(b, .82f), R * .005f, 3, B);
    }
    turned(m, hub - d * (R * .08f), d, { { 0, 0, B }, { 0, R * .20f, B }, { R * .26f, R * .20f, B * 1.05f }, { R * .26f, 0, B } }, y.n(18, 7));
    const vec3 F = O + d * (R * .78f);
    for (int i = 0; i < 4; i++) bar(m, at(PI * .25f + i * PI * .5f, .58f), F + (at(PI * .25f + i * PI * .5f, .07f) - O), R * .010f, y.n(5, 3), A * .8f);
    turned(m, F + d * (R * .03f), -d, { { 0, 0, B }, { 0, R * .11f, A }, { R * .03f, R * .115f, A }, { R * .06f, 0, A * .9f } }, y.n(20, 7));
    turned(m, O, d, { { 0, R * .085f, A }, { R * .20f, R * .06f, A * .95f }, { R * .20f, R * .045f, INKY }, { R * .19f, 0, INKY } }, y.n(14, 6));
    glim(y, F + d * (R * .06f), R * .016f, V(1, .2f, .13f));
}
static void gableRoof(Yard& y, float x0, float x1, float z0, float z1, float h, float up, vec3 col, vec3 wall) { // the ridge along x
    const float z = (z0 + z1) * .5f, e = .35f, lo = h - up * e / ((z1 - z0) * .5f);
    for (int g = 0; g < 2; g++) {
        const float zz = g ? z1 + e : z0 - e;
        y.m.quad(V(x0 - e, lo, zz), V(x1 + e, lo, zz), V(x1 + e, h + up, z), V(x0 - e, h + up, z), col * (g ? .94f : 1), V(0, 1, g ? 1.0f : -1.0f));
        y.m.quad(V(x0 - e, lo - .12f, zz), V(x1 + e, lo - .12f, zz), V(x1 + e, h + up - .12f, z), V(x0 - e, h + up - .12f, z), col * .5f, V(0, -1, g ? -1.0f : 1.0f));
        y.m.tri(V(g ? x1 : x0, h, z0), V(g ? x1 : x0, h, z1), V(g ? x1 : x0, h + up, z), wall, EX * (g ? 1.0f : -1.0f));
    }
}

// ---- all of them
static void great(Yard& y, int what, int many, float W, float rough, u32 sd, bool& built) {
    Mold& m = y.m;
    Rng& r = y.r;
    const vec3 A = y.A, B = y.B, C = y.C, DARK = V(.05f, .045f, .045f), WOOD = V(.42f, .29f, .18f), GOLD_ = V(.90f, .70f, .26f), GREEN = V(.26f, .40f, .16f);
    auto S = [&](int i, int j) { return spot(i, j, 53, sd); };

    if (what == WN_VAULT) { // what grows everywhere, kept cold inside a mountain
        const float w = 2.3f * W, H = 9, z0 = -10, z1 = 18;
        for (int g = -1; g <= 1; g += 2) slab(y, g * (w - .5f), g * w, 0, H, z0, z1, A);
        slab(y, -w, w, H - .5f, H, z0, z1, A * 1.03f), slab(y, -w, w, 0, .3f, z0, z1, A * .8f);
        slab(y, -w + .5f, w - .5f, .3f, H - .5f, z0 + 1.6f, z0 + 2, A * .72f);
        slab(y, -w - .15f, w + .15f, 3.3f, 3.6f, z0 - .5f, z0 + 1.7f, A * .92f);
        slab(y, -1.25f, 1.25f, .3f, 3.0f, z0 + 1.35f, z0 + 1.62f, B * .8f);
        for (int g = -1; g <= 1; g += 2) slab(y, g * .04f, g * 1.12f, .35f, 2.88f, z0 + 1.28f, z0 + 1.4f, B), slab(y, g * .16f, g * .24f, 1.3f, 1.9f, z0 + 1.18f, z0 + 1.3f, STEEL * .5f);
        for (int k = 1; k < y.n(9, 0); k++) for (int g = -1; g <= 1; g += 2) slab(y, g * w, g * (w + .03f), 0, H, z0 + k * 3.1f, z0 + k * 3.1f + .08f, A * .72f); // where one pour ended
        const int nx = y.n(6, 3), ny = y.n(8, 4), nz = y.n(14, 5);
        auto facets = [&](int nu, int nv, int s, const Fun<vec3(float, float)>& at, vec3 out) { // broken mirrors with lights behind them
            auto knot = [&](int i, int j) { return at((i + (i && i < nu ? (S(i, j + s) - .5f) * .7f : 0)) / nu, (j + (j && j < nv ? (S(i + 50, j + s) - .5f) * .7f : 0)) / nv); };
            for (int j = 0; j < nv; j++)
                for (int i = 0; i < nu; i++)
                    for (int t = 0; t < 2; t++) {
                        const float k = S(i * 2 + t, j + s + 200);
                        m.glow = y.lit && k > .25f;
                        m.tri(knot(i, j), t ? knot(i, j + 1) : knot(i + 1, j), knot(i + 1, j + 1), y.lit ? mix(C * .45f, mix(C, V(.92f, 1, 1), .6f), k * k) : mix(STEEL * .5f, STEEL * 1.6f, k), out + EX * ((k - .5f) * .8f) + UP * ((S(i, j + s + 300) - .5f) * .6f));
                    }
            m.glow = false;
        };
        facets(nx, ny, 0, [&](float u, float t) { return V(lerpf(-w + .5f, w - .5f, u), lerpf(3.6f, H - .5f, t), z0 + .75f); }, -EZ);
        facets(nx, nz, 20, [&](float u, float t) { return V(lerpf(-w + .5f, w - .5f, u), H + .05f, lerpf(z0 + .2f, z0 + 12, t)); }, UP);
        slab(y, -1.7f, 1.7f, -.2f, .05f, z0 - 15, z0, STEEL * .8f); // a bridge over the snow
        for (int k = 0; k < y.n(14, 0); k++) slab(y, -1.6f, 1.6f, .05f, .09f, z0 - 14.8f + k * 1.07f, z0 - 14.2f + k * 1.07f, STEEL * .62f);
        for (int g = -1; g <= 1; g += 2) {
            guard(y, { V(g * 1.65f, .05f, z0 - 15), V(g * 1.65f, .05f, z0 - 12), V(g * 1.65f, .05f, z0 - 9), V(g * 1.65f, .05f, z0 - 6), V(g * 1.65f, .05f, z0 - 3), V(g * 1.65f, .05f, z0) }, 1.1f, STEEL);
            for (int k = 0; k < 4; k++) bar(m, V(g * 1.4f, -2, z0 - 14 + k * 4), V(g * 1.4f, 0, z0 - 14 + k * 4), .12f, y.n(6, 3), STEEL * .7f);
            for (int k = 0; k < 3; k++) bar(m, V(g * 1.65f, 0, z0 - 13 + k * 5), V(g * 1.65f, 1.5f, z0 - 13 + k * 5), .05f, 4, STEEL * .6f), glim(y, V(g * 1.65f, 1.6f, z0 - 13 + k * 5), .13f, V(1, .9f, .7f));
        }
    } else if (what == WN_TORII) { // each a gift from somebody
        const float X = 2.6f * W, H = 5.2f;
        const bool plain = !y.fine && many > 8;
        const int seg = plain ? 1 : !y.fine ? 2 : many > 8 ? 6 : 12;
        for (int i = 0; i < many; i++) {
            const float z = (i - (many - 1) * .5f) * 1.9f, k = many > 1 ? r(.96f, 1.04f) : 1, h = H * k;
            const vec3 red = A * r(.86f, 1.06f);
            for (int g = -1; g <= 1; g += 2) {
                bar(m, V(g * X * 1.07f, 0, z), V(g * X * .965f, h + .28f, z), .28f, y.n(many > 8 ? 9 : 16, 4), red);
                if (!plain) turned(m, V(g * X * 1.07f, 0, z), norm(V(-g * X * .10f, h, 0)), { { 0, .40f, B }, { .55f, .38f, B }, { .62f, .32f, B }, { .75f, .29f, B } }, y.n(many > 8 ? 9 : 16, 4));
            }
            slab(y, -X * 1.28f, X * 1.28f, h * .74f, h * .74f + .42f, z - .15f, z + .15f, red * .96f);
            if (!plain) slab(y, -.30f, .30f, h * .74f + .42f, h, z - .12f, z + .12f, many > 1 ? red : B);
            if (many == 1) slab(y, -.22f, .22f, h * .74f + .5f, h - .08f, z - .17f, z - .11f, GOLD_);
            for (int s = 0; s < seg; s++) {
                const float a = s * 2.0f / seg - 1, b = (s + 1) * 2.0f / seg - 1;
                const vec3 p = V(a * X * 1.52f, h + .5f * powf(fabsf(a), 2.5f), z), q = V(b * X * 1.52f, h + .5f * powf(fabsf(b), 2.5f), z), d = (q - p) * .505f, c = (p + q) * .5f, u = norm(cross(EZ, d));
                if (!plain) brick(m, c + u * .16f, d, u * .17f, EZ * .20f, red);
                brick(m, c + u * .46f, d, u * .15f, EZ * .27f, red * .97f), brick(m, c + u * .66f, d * 1.01f, u * .06f, EZ * .36f, B);
            }
            if (many == 1) { // a rope of straw with paper on it
                std::vector<vec3> p;
                for (int s = 0; s <= 8; s++) p.push_back(V((s / 4.0f - 1) * X * .98f, h * .74f - .16f - .5f * (1 - powf(s / 4.0f - 1, 2)), z));
                worm(m, p, { .07f, .15f, .19f, .15f, .07f }, y.n(9, 5), y.n(24, 8), V(.80f, .68f, .42f));
                for (int s = 0; s < 4; s++) for (int j = 0; j < 3; j++) { const vec3 c = V((s - 1.5f) * X * .42f + (j & 1 ? .10f : 0), h * .74f - .75f - j * .24f + .12f * fabsf(s - 1.5f), z - .06f); slab(y, c.x - .11f, c.x + .11f, c.y - .15f, c.y + .12f, c.z - .01f, c.z + .01f, V(.95f, .95f, .93f)); }
            }
        }
    } else if (what == WN_TUNNEL) { // through instead of over
        const int t = tmin(many, 2);
        const float half = 4.6f * W, spring = 2.6f, gap = 2.4f, H = spring + half + 3, X = t * (half + gap * .5f) + 3, L = 14;
        for (int g = -1; g <= 1; g += 2) {
            slab(y, g * t * (half + gap * .5f), g * X, 0, H, -1, 1, A);
            const vec3 a = V(g * X, 0, -1), b = V(g * (X + 6), 0, -10), in = norm(V(-g * 9.0f, 0, -6)), h0 = UP * H, h1 = UP * 2.2f;
            m.quad(a, b, b + h1, a + h0, A * .92f, in), m.quad(a - in, b - in, b - in + h1, a - in + h0, A * .7f, -in), m.quad(a + h0, b + h1, b + h1 - in, a + h0 - in, B, UP), m.quad(b, b - in, b - in + h1, b + h1, A, V(0, 0, -1));
            slab(y, g * (X - .9f), g * (X + .4f), 0, H + 1.2f, -1.5f, 1.1f, B);
        }
        slab(y, -X - .4f, X + .4f, H, H + .7f, -1.6f, 1.2f, B * 1.04f);
        for (int k = 0; k < y.n(110, 0); k++) { // the stones in the wall are not all the same
            const float x = (roundf(r(-X + 1.8f, X - 1.8f) / 1.3f) + .5f) * 1.3f, h = roundf(r(0, H - .8f) / .62f) * .62f;
            bool free_ = fabsf(x) < X - 1.6f;
            for (int i = 0; i < t; i++) { const float cx = (i - (t - 1) * .5f) * (2 * half + gap); free_ = free_ && (fabsf(x - cx) > half + 1.9f || (h > spring && len(V(x - cx, h + .3f - spring, 0)) > half + 2.0f)); }
            if (free_) slab(y, x - .62f, x + .62f, h + .03f, h + .58f, -1.05f, -.9f, A * r(.80f, 1.10f));
        }
        for (int i = 0; i < t; i++) {
            const float cx = (i - (t - 1) * .5f) * (2 * half + gap);
            archWall(y, cx, cx - half - gap * .5f, cx + half + gap * .5f, 0, H, half, spring, -1, 1, A, A * .6f);
            const int n = y.n(17, 0);
            for (int k = 0; k < n; k++) { const float a = PI * (k + .5f) / n, h = k == n / 2 ? .85f : .55f; const vec3 d = V(cosf(a), sinf(a), 0), s = V(-d.y, d.x, 0); brick(m, V(cx, spring, -1.02f) + d * (half + h), s * (PI * (half + h) * .47f / n), d * h, EZ * (k == n / 2 ? .34f : .22f), B * r(.9f, 1.06f)); }
            auto tube = [&](float R, float u, float z) { if (u < .14f) return V(cx - R, spring * u / .14f, z); if (u > .86f) return V(cx + R, spring * (1 - u) / .14f, z); const float a = PI * (1 - (u - .14f) / .72f); return V(cx + R * cosf(a), spring + R * sinf(a), z); };
            net(m, y.n(24, 9), y.n(5, 2), false, -UP, [&](float u, float k) { return tube(half, u, 1 + L * k); }, [&](float, float k, vec3, vec3) { return mix(V(.34f, .32f, .30f), V(.10f, .095f, .09f), powf(k, .6f)); });
            net(m, y.n(16, 7), 1, false, UP, [&](float u, float k) { return tube(half + .6f, u, 1 + L * k); }, [&](float, float, vec3, vec3) { return A * .5f; });
            slab(y, cx - half, cx + half, -.3f, .02f, -4, 1 + L, V(.20f, .20f, .21f));
            for (int k = 0; k < y.n(6, 2); k++) for (int g = -1; g <= 1; g += 2) { m.glow = y.lit; slab(y, cx + g * half * .62f - .16f, cx + g * half * .62f + .16f, spring + half * .74f, spring + half * .74f + .1f, 1.6f + k * L / y.n(6, 2), 2.7f + k * L / y.n(6, 2), y.lit ? V(1, .80f, .48f) : STEEL); m.glow = false; }
        }
    } else if (what == WN_PYRAMID) { // one block after the other, for twenty years
        built = false;
        const int n = tmax(5, many), cap = y.lit ? (int)(n * .84f) : n;
        const float X = n * .80f / W;
        for (int i = 0; i < cap; i++) {
            const float w = X * (1 - i / (float)n) + .1f;
            slab(y, -w, w, i, i + 1.0f, -w, w, mix(A, B, S(i, 1)) * (y.fine ? .74f : .95f));
            if (!y.fine) continue;
            const int k = tmax(1, (int)(w * 2 / 1.65f));
            for (int s = 0; s < 4; s++) {
                float x = -w;
                for (int j = 0; j < k; j++) {
                    const float x1 = j == k - 1 ? w : -w + 2 * w * (j + 1 + (S(j + s * 64, i + 90) - .5f) * .6f) / k, d = w + .02f + .16f * rough * r(), a = x + .02f, b = x1 - .02f, top = i + 1 - .10f * rough * r();
                    x = x1;
                    if (r() < rough * .07f) continue; // somebody needed it for a house
                    const vec3 col = mix(A, B, r()) * r(.86f, 1.06f);
                    m.quad(fromSide(s, a, (float)i, d), fromSide(s, b, (float)i, d), fromSide(s, b, top, d), fromSide(s, a, top, d), col, fromSide(s, 0, 0, 1));
                    m.quad(fromSide(s, a, top + .02f, d), fromSide(s, b, top + .02f, d), fromSide(s, b, top + .02f, d - 1), fromSide(s, a, top + .02f, d - 1), col * 1.1f, UP);
                }
            }
        }
        if (y.lit) { const float w = X * (1 - cap / (float)n) + .22f; for (int s = 0; s < 4; s++) m.tri(fromSide(s, -w, (float)cap, w), fromSide(s, w, (float)cap, w), V(0, (float)n, 0), C * (.92f + .05f * s), fromSide(s, 0, .7f, 1)); }
        const float e = n * .10f, w = X * (1 - e / n) + .1f, s = n * .028f; // the way in, on the north side
        slab(y, -s * 1.5f, s * 1.5f, e, e + s * 2.4f, -w - s, -w + s * 3, B * .86f), slab(y, -s * .8f, s * .8f, e, e + s * 1.8f, -w - s - .06f, -w, DARK);
        for (int g = -1; g <= 1; g += 2) brick(m, V(g * s * .95f, e + s * 3, -w), V(s * 1.25f, -g * s * .85f, 0), V(g * s * .16f, s * .24f, 0), EZ * (s * 1.1f), A);
    } else if (what == WN_OBELISK) { // a single stone, and all four sides tell of the same king
        for (int i = 0; i < many; i++) {
            const float x = (i - (many - 1) * .5f) * 9 * W, H = 22, b = 1.28f, t = .84f;
            slab(y, x - 2.9f, x + 2.9f, 0, .5f, -2.9f, 2.9f, B * .9f), slab(y, x - 2.4f, x + 2.4f, .5f, 1.0f, -2.4f, 2.4f, B * .95f), slab(y, x - 1.75f, x + 1.75f, 1, 2.8f, -1.75f, 1.75f, B), slab(y, x - 1.95f, x + 1.95f, 2.8f, 3.1f, -1.95f, 1.95f, B * 1.05f);
            auto at = [&](int s, float u, float k, float out) { const float w = lerpf(b, t, k); return V(x, 0, 0) + fromSide(s, u * w, 3.1f + H * k, w + out); };
            for (int s = 0; s < 4; s++) {
                const vec3 o = fromSide(s, 0, .02f, 1);
                m.quad(at(s, -1, 0, 0), at(s, 1, 0, 0), at(s, 1, 1, 0), at(s, -1, 1, 0), A * (.95f + .03f * s), o);
                m.tri(at(s, -1, 1, 0), at(s, 1, 1, 0), V(x, 3.1f + H + 2.5f, 0), y.lit ? C : A * 1.05f, fromSide(s, 0, .5f, 1));
                const int rows = many > 2 ? y.n(18, 0) : y.n(34, 5);
                for (int k = 0; k < rows; k++) { // signs, one below the other
                    const float k0 = .05f + .90f * k / rows, h = .60f * .90f / rows;
                    const int sign = (int)(S(k, s + i * 4) * 6);
                    auto mark = [&](float u0, float u1, float a, float c) { m.quad(at(s, u0, k0 + h * a, .025f), at(s, u1, k0 + h * a, .025f), at(s, u1, k0 + h * c, .025f), at(s, u0, k0 + h * c, .025f), A * .50f, o); };
                    if (!y.fine) { mark(-.5f, .5f, 0, 1); continue; }
                    if (sign == 0) mark(-.5f, .5f, .4f, .6f), mark(-.15f, .15f, .6f, 1), mark(-.4f, -.25f, 0, .4f), mark(.25f, .4f, 0, .4f);
                    else if (sign == 1) mark(-.55f, -.1f, .1f, .9f), mark(.1f, .22f, 0, 1), mark(.4f, .52f, 0, 1);
                    else if (sign == 2) for (int j = 0; j < 3; j++) mark(-.5f, .5f, j * .36f, j * .36f + .18f);
                    else if (sign == 3) mark(-.12f, .12f, 0, .55f), mark(-.4f, .4f, .55f, .72f), mark(-.2f, .2f, .78f, 1);
                    else if (sign == 4) mark(-.5f, .1f, 0, .5f), mark(-.2f, .5f, .5f, .75f), mark(.25f, .5f, .75f, 1);
                    else mark(-.5f, -.36f, 0, 1), mark(.36f, .5f, 0, 1), mark(-.36f, .36f, 0, .14f), mark(-.36f, .36f, .86f, 1), mark(-.15f, .15f, .3f, .7f);
                }
                for (int g = -1; g <= 1 && y.fine; g += 2) m.quad(at(s, g * .72f, .03f, .02f), at(s, g * .78f, .03f, .02f), at(s, g * .78f, .97f, .02f), at(s, g * .72f, .97f, .02f), A * .6f, o);
            }
        }
    } else if (what == WN_SPIRAL) { // one can walk up all the way on the outside
        const int T = tmax(2, tmin(many, 9)), N = y.n(40, 14), all = T * N;
        const float R0 = 14 * W, pitch = 6;
        auto R = [&](int i) { return R0 * (1 - .76f * i / (float)(all + N)); };
        auto H = [&](int i) { return tmax(0.0f, pitch * i / N); };
        auto at = [&](int i, float rr, float h) { return round_(-PI * .5f + 2 * PI * i / N) * rr + UP * (h + 2.4f); };
        slab(y, -R0 * 1.18f, R0 * 1.18f, 0, 1.2f, -R0 * 1.18f, R0 * 1.18f, B * .85f), slab(y, -R0 * 1.09f, R0 * 1.09f, 1.2f, 2.4f, -R0 * 1.09f, R0 * 1.09f, B * .92f);
        for (int i = 0; i < y.n(8, 3); i++) slab(y, -2, 2, 0, 2.4f - i * 2.4f / y.n(8, 3), -R0 * 1.09f - .5f * i - .5f, -R0 * 1.05f, B * (.86f + .05f * (i & 1)));
        for (int i = 0; i < all; i++) {
            const vec3 out = norm(at(i, 1, 0) + at(i + 1, 1, 0) - UP * 4.8f);
            const float lo0 = H(i - N), lo1 = H(i + 1 - N), h0 = H(i), h1 = H(i + 1);
            const vec3 col = mix(A, B, .5f * S(i, 1)) * (.93f + .08f * S(i, 2));
            m.quad(at(i, R(i), lo0), at(i + 1, R(i + 1), lo1), at(i + 1, R(i + 1), h1), at(i, R(i), h0), col, out);
            m.quad(at(i, R(i), h0), at(i + 1, R(i + 1), h1), at(i + 1, R(i + 1 + N), h1), at(i, R(i + N), h0), B * .96f, UP);
            const float p = .85f; // a wall to hold on to
            m.quad(at(i, R(i) + .05f, h0 - .1f), at(i + 1, R(i + 1) + .05f, h1 - .1f), at(i + 1, R(i + 1) + .05f, h1 + p), at(i, R(i) + .05f, h0 + p), col * 1.04f, out), m.quad(at(i, R(i) - .3f, h0), at(i + 1, R(i + 1) - .3f, h1), at(i + 1, R(i + 1) - .3f, h1 + p), at(i, R(i) - .3f, h0 + p), col * .8f, -out), m.quad(at(i, R(i) - .3f, h0 + p), at(i + 1, R(i + 1) - .3f, h1 + p), at(i + 1, R(i + 1) + .05f, h1 + p), at(i, R(i) + .05f, h0 + p), col * 1.1f, UP);
            const float tall = (h0 + h1 - lo0 - lo1) * .5f;
            if (tall < 2.6f) continue;
            const vec3 a = at(i, R(i), 0), b = at(i + 1, R(i + 1), 0);
            const bool on = y.lit && S(i, 5) < .55f;
            archPanel(y, V((a.x + b.x) * .5f, 2.4f + (lo0 + lo1) * .5f + 1.0f, (a.z + b.z) * .5f) + out * .03f, norm(b - a), len(b - a) * .27f, tall - 1.7f, out, on ? GLOWARM * .95f : col * .52f, on);
        }
        m.quad(at(all, R(all), H(all - N)), at(all, R(all + N), H(all - N)), at(all, R(all + N), H(all)), at(all, R(all), H(all)), A * .8f, cross(UP, at(all, 1, -2.4f)));
        const float q = R(all + N), top = H(all) + 2.4f;
        turned(m, V(0, top - pitch - 1, 0), UP, { { 0, q, A }, { pitch + 5, q * .96f, A }, { pitch + 5, q * 1.12f, B }, { pitch + 5.7f, q * 1.12f, B }, { pitch + 5.7f, q * .9f, B }, { pitch + 7.5f, q * .72f, C }, { pitch + 8.7f, q * .3f, C }, { pitch + 9.4f, q * .06f, C }, { pitch + 11, 0, GOLD_ } }, y.n(28, 9));
        for (int k = 0; k < y.n(8, 4); k++) { const vec3 d = round_(2 * PI * k / y.n(8, 4)); archPanel(y, V(0, top + .1f, 0) + d * (q * .985f), cross(UP, d), q * .20f, 3.0f, d, y.lit ? GLOWARM : A * .45f, y.lit); }
    } else if (what == WN_TREEHOUSE) { // nobody ever wanted to come down again
        auto bark = [&](float t, float a, vec3, vec3) { return A * (.70f + .5f * noise(V(cosf(a) * 2.4f + 20, t * 9, sinf(a) * 2.4f + 20), sd)); };
        worm(m, { V(0, -.3f, 0), V(.1f, 2, 0), V(.3f, 7, .1f), V(-.1f, 13, 0), V(.2f, 20, 0), V(.2f, 23, 0) }, { 2.4f, 1.45f, 1.2f, 1.0f, .55f, .2f }, y.n(18, 7), y.n(26, 8), bark);
        for (int i = 0; i < 7; i++) { const float a = i * .9f + r(-.2f, .2f); const vec3 d = round_(a); worm(m, { d * .8f + UP * 2.2f, d * 1.7f + UP * .9f, d * 3.0f + UP * .15f, d * r(3.8f, 5.0f) - UP * .5f }, { .55f, .5f, .32f, .1f }, y.n(9, 4), y.n(9, 3), bark); }
        const int puffs = 11;
        for (int i = 0; i < puffs; i++) {
            const float a = i * 2.4f + r(-.2f, .2f), e = i < 7 ? r(5.4f, 7.2f) : r(1.4f, 3.4f), h = i < 7 ? 15.5f + 3.4f * S(i, 3) : 20 + 2.6f * S(i, 3);
            const vec3 d = round_(a), c = d * e + UP * h;
            if (i < 7) worm(m, { V(0, h - 5.5f, 0), d * (e * .35f) + UP * (h - 3.9f), d * (e * .75f) + UP * (h - 1.7f), c }, { .45f, .36f, .26f, .10f }, y.n(8, 4), y.n(9, 3), bark);
            leaves(y, c, r(3.0f, 3.9f), 400, C * .62f, C * 1.18f, sd + i);
        }
        const float P = 8.5f, R = 5.2f * W; // the deck goes round the tree
        for (int i = 0; i < y.n(36, 10); i++) { const float a = 2 * PI * i / y.n(36, 10), b = 2 * PI * (i + .94f) / y.n(36, 10); const vec3 p = round_(a), q = round_(b), col = B * r(.80f, 1.08f); m.quad(p * 1.0f + UP * P, q * 1.0f + UP * P, q * R + UP * P, p * R + UP * P, col, UP), m.quad(p * 1.0f + UP * (P - .16f), q * 1.0f + UP * (P - .16f), q * R + UP * (P - .16f), p * R + UP * (P - .16f), col * .5f, -UP), m.quad(p * R + UP * (P - .16f), q * R + UP * (P - .16f), q * R + UP * P, p * R + UP * P, col * .8f, p); }
        for (int i = 0; i < 8; i++) { const vec3 d = round_(i * PI / 4 + .2f); bar(m, d * .9f + UP * (P - 3.4f), d * (R * .92f) + UP * (P - .15f), .13f, y.n(6, 3), A * .9f); }
        for (int i = 0; i < y.n(22, 0); i++) { const float a = -PI * .5f + .17f + (2 * PI - .34f) * i / 21, b = -PI * .5f + .17f + (2 * PI - .34f) * (i + 1) / 21; const vec3 p = round_(a) * (R * .96f) + UP * P, q = round_(b) * (R * .96f) + UP * P; bar(m, p, p + UP * 1.05f, .05f, 4, B * .8f); if (i < 21) hose(m, { p + UP, (p + q) * .5f + UP * .9f, q + UP }, { .03f }, 4, V(.72f, .60f, .40f)), hose(m, { p + UP * .5f, (p + q) * .5f + UP * .42f, q + UP * .5f }, { .025f }, 4, V(.72f, .60f, .40f)); }
        auto hut = [&](float base, float hx, float hz, float H) {
            const vec3 wall = mix(B, V(.62f, .48f, .30f), .5f);
            slab(y, -hx, hx, base, base + H, -hz, hz, wall * .86f);
            for (int s = 0; s < 4; s++) for (int i = 0; i < y.n(11, 0); i++) { const float w = s & 1 ? hz : hx, o = s & 1 ? hx : hz, x = -w + 2 * w * (i + .5f) / 11; const vec3 p = fromSide(s, x, base + H * .5f, o + .03f); brick(m, p, fromSide(s, w * .078f, 0, 0) - fromSide(s, 0, 0, 0), UP * (H * .5f), fromSide(s, 0, 0, .03f), wall * r(.80f, 1.12f)); }
            const vec3 F = V(0, 0, -hz - .08f);
            slab(y, -.95f, -.05f, base, base + 2.0f, F.z - .04f, F.z + .05f, A * .75f), slab(y, .55f, 1.75f, base + .85f, base + 1.85f, F.z - .05f, F.z + .05f, A * .8f);
            panes(y, V(.63f, base + .92f, F.z - .06f), EX * 1.04f, UP * .86f, -EZ, 2, 2, V(.16f, .20f, .22f), 1.1f);
            for (int g = -1; g <= 1; g += 2) panes(y, V(g * (hx + .08f), base + .9f, -.8f), EZ * 1.6f, UP * .9f, EX * (float)g, 2, 1, V(.16f, .20f, .22f), 1.1f);
            const vec3 thatch = V(.60f, .48f, .27f);
            net(m, y.n(26, 8), y.n(7, 3), true, BODY, [&](float u, float t) { const vec3 d = round_(2 * PI * u); const float k = (1 - t) * (1.42f - .16f * sinf(PI * t)) + .30f * t; return V(d.x * hx * 1.15f * k, base + H - .45f + (H * 1.05f) * powf(t, .9f) + .05f * sinf(u * 90), d.z * hz * 1.15f * k); }, [&](float u, float t, vec3 p, vec3) { return thatch * (.72f + .3f * t + .25f * bumpy(p, 2.2f, sd) + .10f * (((int)(u * 26 + .5f)) & 1)); });
        };
        hut(P, 2.5f, 2.3f, 2.4f);
        if (many > 1) { // and one more, further up
            turned(m, V(0, 13.8f, 0), UP, { { -.14f, .9f, B * .6f }, { -.14f, 3.2f, B * .8f }, { 0, 3.2f, B }, { 0, .9f, B } }, y.n(22, 8)), hut(13.8f, 1.7f, 1.6f, 2.0f);
            for (int i = 0; i < 5; i++) { const vec3 d = round_(i * 1.257f); bar(m, d * .8f + UP * 11.6f, d * 2.9f + UP * 13.7f, .10f, y.n(5, 3), A * .9f); }
            rungs(y, V(2.6f, P, .6f), 5.4f, EX, .6f, V(.62f, .48f, .30f));
        }
        rungs(y, V(0, 0, -R - .05f), P + .4f, -EZ, .8f, V(.62f, .48f, .30f));
        for (int i = 0; i < 4; i++) { const vec3 p = round_(i * PI * .5f + .8f) * (R * .8f) + UP * (P - .7f); bar(m, p, p + UP * .6f, .02f, 3, INKY), glim(y, p - UP * .12f, .20f, V(1, .72f, .34f)); }
    } else if (what == WN_HANGING) { // halls on beams that go into the cliff. The rock behind them goes with them
        const int n = tmax(2, tmin(many, 7));
        const float step = 9 * W, X = n * step * .5f;
        const vec3 plaster = V(.80f, .70f, .52f);
        auto floor_ = [&](int i) { return 13 + 3.6f * S(i, 1) + 2.8f * sinf(PI * (i + .5f) / n) + (i & 1 ? 2.2f : 0); };
        float top = 0;
        for (int i = 0; i < n; i++) top = tmax(top, floor_(i));
        top += 13;
        net(m, y.n(tmin(46, n * 8), 10), y.n(20, 7), false, -EZ, [&](float u, float t) { const vec3 p = V(lerpf(-X - 5, X + 5, u), lerpf(0, top, t), 0); const float e = clampf(tmin(tmin(u, 1 - u), t > .5f ? 1 - t : .5f) * 9, 0, 1); return p + EZ * (1.4f - (1.2f + 2.4f * bumpy(p, .10f, sd) * (.4f + rough)) * e); }, [&](float, float, vec3 p, vec3) { return B * (1.12f + .38f * noise(V(p.x * .06f + 9, (p.y + 2 * bumpy(p, .1f, sd)) * .55f, 1), sd)); });
        slab(y, -X - 5, X + 5, 0, top, 1.4f, 5, B * .7f);
        for (int i = 0; i < n; i++) {
            const float x = -X + (i + .5f) * step, F = floor_(i), hx = step * .36f;
            const int storeys = S(i, 7) > .45f || n < 3 ? 2 : 1;
            slab(y, x - hx - .7f, x + hx + .7f, F - .22f, F, -5.4f, 2, V(.36f, .22f, .15f));
            for (int k = 0; k < 5; k++) { const float px = x + (k - 2) * hx * .5f; bar(m, V(px, F - .40f, 1.5f), V(px, F - .40f, -5.7f), .17f, y.n(7, 4), WOOD); }
            for (int k = 0; k < 4; k++) { const float px = x + (k - 1.5f) * hx * .62f, d = 8 + 4.5f * S(i * 4 + k, 9); bar(m, V(px, F - .4f, -5.0f), V(px + .3f * (S(i * 4 + k, 11) - .5f), F - d, -.2f), .11f, y.n(7, 4), A * .75f); } // these long poles hold nothing, people say. They only calm the monks
            float b = F, w = hx, dz = 0;
            for (int s = 0; s < storeys; s++) {
                slab(y, x - w + .5f, x + w - .5f, b, b + 2.7f, -3.8f + dz, 2, s ? plaster : A * .82f);
                panes(y, V(x - w + .8f, b + .75f, -3.82f + dz), EX * (w - 1.6f), UP * 1.6f, -EZ, 3, 1, V(.13f, .09f, .08f), .8f), panes(y, V(x + .8f, b + .75f, -3.82f + dz), EX * (w - 1.6f), UP * 1.6f, -EZ, 3, 1, V(.13f, .09f, .08f), .8f);
                if (y.fine) for (int k = 0; k < 13; k++) { const float px = lerpf(x - w + .8f, x + w - .8f, k / 12.0f); if (fabsf(px - x) > .75f) slab(y, px - .03f, px + .03f, b + .75f, b + 2.35f, -3.93f + dz, -3.86f + dz, A * .7f); }
                slab(y, x - .6f, x + .6f, b, b + 2.2f, -3.9f + dz, -3.8f + dz, V(.30f, .10f, .07f));
                for (int k = 0; k < 5; k++) bar(m, V(x + (k - 2) * w * .48f, b, -5.0f + dz), V(x + (k - 2) * w * .48f, b + 2.75f, -5.0f + dz), .13f, y.n(8, 4), A);
                slab(y, x - w, x + w, b + 2.4f, b + 2.7f, -5.1f + dz, -4.85f + dz, C * .5f + V(.05f, .12f, .16f));
                for (int k = 0; k < y.n(4, 0); k++) { const float a = x + (k - 2) * w * .48f, c = a + w * .48f; slab(y, a, c, b + .85f, b + .95f, -5.06f + dz, -4.96f + dz, A), slab(y, a, c, b + .35f, b + .42f, -5.04f + dz, -4.98f + dz, A); for (int j = 1; j < 5; j++) slab(y, lerpf(a, c, j / 5.0f) - .025f, lerpf(a, c, j / 5.0f) + .025f, b, b + .9f, -5.03f + dz, -4.98f + dz, A * .9f); }
                sweptRoof(y, V(x, b + 2.75f, -2.2f + dz), w + 1.0f, 3.9f, s == storeys - 1 ? 2.3f : 1.2f, C);
                b += 3.7f, w *= .80f, dz += .7f;
            }
            for (int g = -1; g <= 1; g += 2) glim(y, V(x + g * hx * .9f, F + 2.2f, -5.3f), .20f, V(1, .32f, .14f));
            if (i + 1 == n) continue;
            const vec3 p = V(x + hx + .5f, F - .1f, -2.6f), q = V(x + step - hx - .5f, floor_(i + 1) - .1f, -2.6f); // from hall to hall over planks
            brick(m, (p + q) * .5f, (q - p) * .52f, norm(cross(EZ, q - p)) * .09f, EZ * .75f, WOOD * 1.2f);
            bar(m, (p + q) * .5f, V((p.x + q.x) * .5f, tmin(p.y, q.y) - 3.5f, 0), .09f, y.n(5, 3), WOOD);
            guard(y, { p - EZ * .7f, mix(p, q, .33f) - EZ * .7f, mix(p, q, .67f) - EZ * .7f, q - EZ * .7f }, 1, A);
        }
    } else if (what == WN_ZIGGURAT) { // a hill where there were none. With lights: stairs on all four sides, for another people's gods
        const int n = tmax(2, tmin(many, 9));
        const float in = n > 5 ? .7f : 1.1f, ledge = n > 5 ? 1.9f : 3.4f, X = (9 + n * (in + ledge)) * W;
        std::vector<float> front, foot;
        float w = X, h = 0;
        for (int i = 0; i < n; i++) {
            const float tall = i || n > 5 ? 4.4f : 7.5f;
            front.push_back(w), foot.push_back(h);
            slope4(m, w, h, h + tall, in, mix(A, B, .35f * S(i, 1)));
            const int k = y.fine ? tmin(17, (int)(w / 1.7f)) : 0;
            for (int s = 0; s < 4; s++) for (int j = 0; j <= k && k; j++) { const float x = lerpf(-w * .94f, w * .94f, j / (float)k); const vec3 a = fromSide(s, x, h, w), b = fromSide(s, x * (w - in) / w, h + tall - .5f, w - in * (tall - .5f) / tall); brick(m, (a + b) * .5f + fromSide(s, 0, 0, .08f), fromSide(s, w * .032f, 0, 0), (b - a) * .5f, fromSide(s, 0, 0, .14f), A * r(.90f, 1.06f)); }
            for (int s = 0; s < 4; s++) { const vec3 a = fromSide(s, 0, h + tall - .2f, w - in - .1f); brick(m, a, fromSide(s, w - in + .15f, 0, 0), UP * .32f, fromSide(s, 0, 0, .25f), B); }
            h += tall, w -= in + ledge;
        }
        const float T = w + in + ledge * .55f, t = (T - 1) * .72f; // the temple on top
        slab(y, -t, t, h, h + 4.6f, -t * .8f, t * .8f, B), slab(y, -t - .3f, t + .3f, h + 4.6f, h + 5.3f, -t * .8f - .3f, t * .8f + .3f, C);
        for (int g = -1; g <= 1; g++) slab(y, g * t * .58f - t * .15f, g * t * .58f + t * .15f, h, h + 3.1f, -t * .8f - .08f, -t * .8f + .1f, DARK);
        if (y.lit) for (int k = 0; k < y.n(9, 3); k++) { const float x = lerpf(-t, t, (k + .5f) / y.n(9, 3)); slab(y, x - t * .07f, x + t * .07f, h + 5.3f, h + 7.6f, -.3f, .3f, mix(A, C, .4f)); }
        else for (int s = 0; s < 4; s++) for (int k = 0; k < y.n(9, 0); k++) { const float ww = s & 1 ? t * .8f : t; const vec3 p = fromSide(s, lerpf(-ww, ww, k / 8.0f), h + 5.7f, s & 1 ? t : t * .8f); slab(y, p.x - .3f, p.x + .3f, p.y - .4f, p.y + .3f, p.z - .3f, p.z + .3f, C); }
        float lean = .75f;
        for (int i = 0; i < n; i++) lean = tmax(lean, (front[i] - T) / (h - foot[i]) + .02f);
        const float run = h * lean, sw = 2.6f * W;
        for (int s = 0; s < (y.lit ? 4 : 1); s++) {
            const int k = y.n(y.lit ? 40 : 60, 9);
            for (int i = 0; i < k; i++) { // steps to the very top
                const float h1 = h * (i + 1) / k, o1 = T + run * (1 - i / (float)k), o0 = T + run * (1 - (i + 1.4f) / k) - .6f;
                m.quad(fromSide(s, -sw, h1 - h / k, o1), fromSide(s, sw, h1 - h / k, o1), fromSide(s, sw, h1, o1), fromSide(s, -sw, h1, o1), B * .72f, fromSide(s, 0, 0, 1)), m.quad(fromSide(s, -sw, h1, o1), fromSide(s, sw, h1, o1), fromSide(s, sw, h1, o0), fromSide(s, -sw, h1, o0), B * 1.04f, UP);
            }
            for (int g = -1; g <= 1; g += 2) {
                const vec3 a = fromSide(s, g * (sw + .45f), 0, T + run + .6f), b = fromSide(s, g * (sw + .45f), h, T + .1f), l = b - a, up = norm(cross(l, fromSide(s, 1, 0, 0)));
                brick(m, (a + b) * .5f, l * .5f, up * .8f, fromSide(s, .48f, 0, 0), A * 1.03f);
                m.tri(a + fromSide(s, g * .47f, 0, 0), V(b.x, 0, b.z) + fromSide(s, g * .47f, 0, 0), b + fromSide(s, g * .47f, 0, 0), A * .85f, fromSide(s, (float)g, 0, 0)); // closed at the side
            }
        }
        if (!y.lit) for (int g = -1; g <= 1; g += 2) for (int i = 0; i < y.n(24, 6); i++) { const int k = y.n(24, 6); const float x0 = sw + 1 + (X * .86f - sw - 1) * (1 - i / (float)k), h1 = 7.5f * (i + 1) / k; slab(y, g * (sw + .9f), g * x0, h1 - 7.5f / k, h1, -X - 2.6f, -X + 1.2f, B * (.84f + .05f * (i & 1))); } // and two along the wall
    } else if (what == WN_DOLMEN) { // a table for giants, or a grave
        built = false;
        const int pairs = tmax(1, many / 2), n = y.n(pairs > 3 ? 14 : 24, 7), k = y.n(pairs > 3 ? 9 : 15, 4);
        for (int i = 0; i < pairs; i++) {
            const float z = (i - (pairs - 1) * .5f) * 2.0f, H = 1.25f + (pairs > 1 ? .10f * S(i, 2) : .15f);
            for (int g = -1; g <= 1; g += 2) {
                megalith(y, V(g * 1.45f * W, H - .12f, z + .3f * (S(i, g + 5) - .5f)), V(.36f, g * .05f, .04f), V(-g * .10f, H + .12f, 0), V(0, 0, pairs > 1 ? .92f : 1.15f), .5f + rough, sd + i * 5 + g, A, B, n, k);
                if (pairs == 1) megalith(y, V(g * .95f * W, H * .82f, 1.5f), V(.75f, 0, g * .16f), V(0, H * .84f, .05f), V(0, 0, .34f), .5f + rough, sd + 31 + g, A, B, n, k);
            }
            megalith(y, V(.08f, 2 * H + .24f, z), V(2.35f * W, .10f * (S(i, 8) - .5f), 0), V(0, .50f, 0), V(0, pairs > 1 ? 0 : .10f, pairs > 1 ? 1.12f : 2.2f), .5f + rough * .8f, sd + i * 5 + 2, A * 1.04f, B, n, k);
        }
        if (pairs > 1) megalith(y, V(0, 1.1f, pairs * 1.0f + .3f), V(1.2f * W, 0, 0), UP * 1.2f, EZ * .35f, .5f + rough, sd + 77, A, B, n, k); // closed at the end
        for (int i = 0; i < y.n(tmin(22, 8 + many), 5); i++) { const float a = r(0, 6.28f); chip(m, V(cosf(a) * (2.4f + r(0, 1.2f)) * W, .05f, sinf(a) * (pairs + 1.6f + r(0, 1))), r(.12f, .42f), r, mix(A, B, r())); }
        flatFoot(m);
    } else if (what == WN_MENHIR) { // stood up by many people on one day. With lights: stones across the top
        built = false;
        if (many == 1) megalith(y, V(0, 2.6f, 0), V(.95f * W, .06f, 0), V(.22f, 3.1f, .10f), V(0, 0, .62f), .6f + rough, sd, A, B, y.n(34, 10), y.n(30, 8));
        else {
            const float gap = 2.5f * W, R = many * gap / (2 * PI), H = y.lit ? 1.95f : 1.6f;
            const int n = y.n(many > 20 ? 13 : 18, 6), k = y.n(many > 20 ? 10 : 13, 4);
            for (int i = 0; i < many; i++) {
                const float a = 2 * PI * (i + .5f) / many - PI * .5f, h = y.lit ? H : H * (.7f + .65f * S(i, 1));
                const vec3 d = round_(a), t = V(-d.z, 0, d.x), lean = d * (rough * .35f * (S(i, 2) - .5f)) + t * (rough * .35f * (S(i, 3) - .5f));
                const bool fell = S(i, 4) < rough * .22f;
                if (fell) { megalith(y, d * (R + h * .8f) + UP * .2f, t * .62f, d * h, UP * .38f, .5f + rough, sd + i, A, B, n, k); continue; }
                megalith(y, d * R + UP * (h - .25f), t * (y.lit ? .78f : .62f), UP * (h + .25f) + lean, d * .42f, .5f + rough, sd + i, A, B, n, k);
                if (y.lit && !(S((i + 1) % many, 4) < rough * .22f) && S(i, 5) > .3f) { const vec3 d1 = round_(a + 2 * PI / many), c = (d + d1) * (R * .5f) + UP * (2 * h + .22f); megalith(y, c, (d1 - d) * (R * .50f), UP * .36f, norm(d + d1) * .46f, .4f + rough * .5f, sd + i + 90, A, B, n, y.n(8, 3)); }
            }
            if (y.lit) for (int i = 0; i < 3; i++) { // three greater ones in the middle
                const float a = PI * .5f + (i - 1) * 1.25f;
                const vec3 d = round_(a), t = V(-d.z, 0, d.x), c = d * (R * .48f);
                for (int g = -1; g <= 1; g += 2) megalith(y, c + t * (g * 1.25f) + UP * 2.5f, t * .80f, UP * 2.8f, d * .5f, .4f + rough * .5f, sd + 200 + i * 3 + g, A, B, n, k);
                megalith(y, c + UP * 5.5f, t * 2.3f, UP * .45f, d * .55f, .4f + rough * .5f, sd + 220 + i, A, B, n, y.n(8, 3));
            }
        }
        flatFoot(m);
    } else if (what == WN_AMPHI) { // whoever whispers down there is heard in the last row
        const int rows = tmax(6, tmin(many, 28)), nu = y.n(rows > 20 ? 36 : 48, 14), skip = y.fine ? 1 : 3;
        const float R0 = 9 * W, d = .95f, h = .52f, a0 = -.05f * PI, a1 = 1.05f * PI;
        auto at = [&](float u, float R, float hh) { return round_(lerpf(a0, a1, u)) * R + UP * hh; };
        auto wide = [&](int i) { return R0 + i * d + (i > rows / 2 ? 1.6f : 0); };
        for (int i = 0; i < rows; i += skip) {
            const int e = tmin(rows, i + skip);
            const float h0 = .5f + i * h, h1 = .5f + e * h, r0 = wide(i), r1 = wide(e);
            for (int j = 0; j < nu; j++) {
                const float u = j / (float)nu, v = (j + 1) / (float)nu;
                const vec3 in = -round_(lerpf(a0, a1, (u + v) * .5f)), col = mix(A, B, .7f * S(j, i)) * (.90f + .12f * S(i, j + 70));
                if (rough > .7f && y.fine && S(j / 2, i / 2 + 200) < .10f) { m.quad(at(u, r0, h0), at(v, r0, h0), at(v, r1, h1), at(u, r1, h1), mix(col * .8f, GREEN, .5f), in + UP); continue; } // grass has it now
                m.quad(at(u, r0, h0), at(v, r0, h0), at(v, r0, h1), at(u, r0, h1), col * .74f, in), m.quad(at(u, r0, h1), at(v, r0, h1), at(v, r1, h1), at(u, r1, h1), col * 1.04f, UP);
            }
            for (int g = 0; g < 2; g++) m.quad(at((float)g, r0, 0), at((float)g, r1, 0), at((float)g, r1, h1), at((float)g, r0, h1), A * .8f, V(0, 0, -1));
        }
        for (int k = 0; k < 7; k++) for (int i = 0; i < y.n(rows, 0); i++) { const vec3 q = round_(lerpf(a0, a1, (k + .5f) / 7)), s = V(-q.z, 0, q.x); brick(m, q * (wide(i) - .02f) + UP * (.5f + i * h + h * .25f), s * .5f, UP * (h * .25f), q * .24f, B * .9f); } // two steps to each row
        const float top = .5f + rows * h, Rn = wide(rows);
        for (int j = 0; j < nu; j++) {
            const float u = j / (float)nu, v = (j + 1) / (float)nu, tall = top + (rough > .55f ? 2.6f * S(j / 3, 31) : 2.4f);
            const vec3 o = round_(lerpf(a0, a1, (u + v) * .5f)), p = at(u, Rn + .9f, 0), q = at(v, Rn + .9f, 0);
            m.quad(p, q, q + UP * tall, p + UP * tall, A * (.86f + .10f * S(j, 5)), o), m.quad(at(u, Rn, top - .1f), at(v, Rn, top - .1f), at(v, Rn, tall), at(u, Rn, tall), A * .8f, -o), m.quad(at(u, Rn, tall), at(v, Rn, tall), at(v, Rn + .9f, tall), at(u, Rn + .9f, tall), B, UP);
            for (int f = 0; f * 4.6f + 4.4f < top; f++) archPanel(y, (p + q) * .5f + UP * (f * 4.6f + .3f) - o * .01f, norm(q - p), len(q - p) * .30f, 3.5f, o, DARK * 2, false);
        }
        turned(m, V(0, 0, 0), UP, { { 0, R0 * 1.02f, B * .8f }, { .5f, R0 * 1.02f, B * .8f }, { .5f, R0 * .72f, B * .95f }, { .52f, R0 * .70f, C }, { .52f, R0 * .26f, C }, { .54f, R0 * .25f, B }, { .54f, 0, B } }, y.n(48, 14));
        const float sx = R0 * 1.25f, zb = -R0 * .62f - 6, two = rough > .7f ? .45f : 1; // the stage, and the house behind it
        slab(y, -sx, sx, 0, 1.7f, zb, -R0 * .62f, B * .86f), slab(y, -sx * 1.06f, sx * 1.06f, 0, 6.4f, zb - 2, zb, A * .92f);
        for (int k = 0; k < 6; k++) if (rough < .4f || S(k, 41) < two + .15f) slab(y, lerpf(-sx, sx, k / 6.0f), lerpf(-sx, sx, (k + 1) / 6.0f), 6.4f, 11, zb - 2, zb - .6f, A * .9f);
        for (int k = -1; k <= 1; k++) slab(y, k * sx * .52f - 1.1f, k * sx * .52f + 1.1f, 1.7f, k ? 4.6f : 5.4f, zb - .1f, zb + .12f, DARK);
        for (int k = 0; k < 10; k++) {
            const float x = lerpf(-sx * .95f, sx * .95f, k / 9.0f), H = rough > .55f && S(k, 42) < .35f ? r(1.2f, 3) : 4;
            auto column = [&](float base, float hh, float R, float z) { turned(m, V(x, base, z), UP, { { 0, R * 1.5f, B }, { .25f, R * 1.4f, B }, { .3f, R, C }, { hh - .4f, R * .86f, C }, { hh - .35f, R * 1.3f, B }, { hh, R * 1.5f, B }, { hh, 0, B } }, y.n(12, 5)); };
            column(1.7f, H, .34f, zb + 1.3f);
            if (H > 3.9f && (rough < .4f || S(k, 41) < two)) column(6.4f, 3.6f, .28f, zb + .9f);
        }
        if (rough < .8f) slab(y, -sx, sx, 5.7f, 6.4f, zb - .2f, zb + 1.8f, B);
    } else if (what == WN_TUMULUS) { // a hill with a door
        const float R = 13 * W, H = 6.4f;
        net(m, y.n(56, 16), y.n(16, 6), true, BODY, [&](float u, float t) { const float a = 2 * PI * u, e = t * PI * .5f; const vec3 d = round_(a); return d * (R * powf(tmax(0.0f, cosf(e)), .82f)) + UP * (H * sinf(e) * (1 + .08f * rough * bumpy(d * 2 + UP * t, 1.3f, sd)) + .6f * (1 - t)); }, [&](float, float t, vec3 p, vec3) { return mix(A, V(.62f, .55f, .34f), .55f * patch(p, .16f, sd) * rough + .15f * t) * (.82f + .35f * noise(p * .7f + V(30, 30, 30), sd)); });
        const int n = y.n(54, 16);
        for (int i = 0; i < n; i++) { const float a = -PI * .5f + 2 * PI * (i + .5f) / n; if (i < n * .045f || i > n * .945f) continue; const vec3 d = round_(a); const float h = .62f + .30f * S(i, 1); brick(m, d * (R + .05f) + UP * h, V(-d.z, 0, d.x) * (PI * R / n * .95f), UP * h, d * .38f, mix(B, B * .72f, S(i, 2))); }
        for (int g = -1; g <= 1; g += 2) for (int k = 0; k < 4; k++) slab(y, g * 1.55f, g * 2.4f, 0, 1.5f + k * .75f, -R - 4.4f + k * 1.7f, -R + 6, B * (.80f + .06f * k));
        slab(y, -2.7f, 2.7f, 3.1f, 4.0f, -R + .7f, -R + 6, B * 1.05f), slab(y, -1.56f, 1.56f, 0, 3.1f, -R + 1.9f, -R + 6, B * .7f);
        m.tri(V(-1.3f, 4.0f, -R + .62f), V(1.3f, 4.0f, -R + .62f), V(0, 5.5f, -R + .62f), DARK, -EZ);
        for (int g = -1; g <= 1; g += 2) brick(m, V(g * .85f, 4.85f, -R + 1.1f), V(.95f, -g * 1.05f, 0), V(g * .20f, .18f, 0), EZ * .6f, B);
        slab(y, -.95f, .95f, 0, 2.6f, -R + 1.78f, -R + 1.95f, DARK);
        for (int g = -1; g <= 1; g += 2) slab(y, g * .95f, g * 1.25f, 0, 2.8f, -R + 1.6f, -R + 1.95f, C), glim(y, V(g * 1.36f, 1.9f, -R + 1.4f), .15f, V(1, .62f, .24f));
        slab(y, -1.35f, 1.35f, 2.6f, 2.95f, -R + 1.55f, -R + 1.95f, C), slab(y, -1.5f, 1.5f, -.1f, .05f, -R - 4.6f, -R + 2, B * .85f);
        for (int g = -1; g <= 1; g += 2) megalith(y, V(g * 3.3f, .8f, -R - 3.6f), EX * .5f, UP * 1.1f, EZ * .4f, .8f, sd + g + 4, B, B * .7f, y.n(16, 6), y.n(12, 4));
    } else if (what == WN_MAUSOLEUM) { // built for one, visited by everybody
        const float X = 9 * W, H = 11;
        const int towers = many >= 4 ? 4 : 0;
        const float P = towers ? X * 2.0f : X * 1.35f;
        slab(y, -P, P, 0, 1.6f, -P, P, A * .94f), slab(y, -P - .25f, P + .25f, 1.6f, 1.85f, -P - .25f, P + .25f, B);
        for (int i = 0; i < y.n(8, 3); i++) slab(y, -2.6f, 2.6f, 0, 1.85f * (1 - i / (float)y.n(8, 3)), -P - .5f - i * .45f, -P, A * (.86f + .05f * (i & 1)));
        slab(y, -X, X, 1.85f, H + 1.85f, -X, X, A), slab(y, -X - .2f, X + .2f, H + 1.3f, H + 1.85f, -X - .2f, X + .2f, B);
        for (int s = 0; s < 4; s++) {
            const vec3 o = fromSide(s, 0, 0, 1), t = fromSide(s, 1, 0, 0);
            auto box = [&](float x0, float x1, float h0, float h1, float out, float deep, vec3 col) { brick(m, fromSide(s, (x0 + x1) * .5f, (h0 + h1) * .5f, X + out - deep * .5f), t * ((x1 - x0) * .5f), UP * ((h1 - h0) * .5f), o * (deep * .5f), col); };
            const float w = X * .40f, top = H + 4.2f;
            box(-w - .55f, -w * .72f, 1.85f, top, .7f, 1.2f, A * 1.02f), box(w * .72f, w + .55f, 1.85f, top, .7f, 1.2f, A * 1.02f), box(-w - .75f, w + .75f, top - .9f, top, .78f, 1.4f, B);
            archPanel(y, fromSide(s, 0, 1.85f, X + .02f), t, w * .80f, H + .6f, o, A * .55f, false);
            box(-w * .8f, w * .8f, H + 1.6f, top - .9f, .5f, .8f, C);
            archPanel(y, fromSide(s, 0, 1.85f, X + .08f), t, w * .36f, H * .48f, o, y.lit ? GLOWARM * .8f : DARK * 2, y.lit);
            for (int g = -1; g <= 1; g += 2) for (int f = 0; f < 2; f++) { archPanel(y, fromSide(s, g * X * .73f, 2.2f + f * 5.4f, X + .01f), t, X * .15f, 4.4f, o, A * .60f, false), archPanel(y, fromSide(s, g * X * .73f, 2.2f + f * 5.4f, X + .06f), t, X * .07f, 2.8f, o, DARK * 3, false); box(g * X * .73f - X * .20f, g * X * .73f + X * .20f, 7.0f + f * 5.3f, 7.18f + f * 5.3f, .08f, .16f, C); }
        }
        auto dome = [&](vec3 o, float R, float neck, vec3 col) {
            std::vector<Turn> p = { { 0, R * .96f, A }, { neck * .8f, R * .96f, A }, { neck * .8f, R * 1.08f, B }, { neck, R * 1.08f, B } };
            const int n = y.n(16, R > 3 ? 6 : 3);
            for (int i = 0; i < n; i++) { const float t = i / (float)n; p.push_back({ neck + R * 2.0f * t, R * powf(1 - t * t, .72f) * (1 + .26f * sinf(PI * powf(t, .8f))), col * (i & 1 ? .97f : 1.0f) }); }
            p.push_back({ neck + R * 2.05f, R * .05f, GOLD_ }), p.push_back({ neck + R * 2.2f, R * .09f, GOLD_ }), p.push_back({ neck + R * 2.3f, R * .02f, GOLD_ }), p.push_back({ neck + R * 2.6f, 0, GOLD_ });
            turned(m, o, UP, p, y.n(R > 3 ? 36 : 22, R > 3 ? 10 : 5));
        };
        dome(V(0, H + 1.85f, 0), X * .58f, 3.6f, C);
        for (int k = 0; k < 4; k++) {
            const float gx = k & 1 ? 1.0f : -1.0f, gz = k & 2 ? 1.0f : -1.0f;
            const vec3 c = V(gx * X * .74f, H + 1.85f, gz * X * .74f);
            for (int i = 0; i < 6; i++) bar(m, c + round_(i * PI / 3) * (X * .13f), c + round_(i * PI / 3) * (X * .13f) + UP * 2.2f, X * .018f, y.n(6, 3), A);
            dome(c + UP * 2.2f, X * .17f, .4f, C);
            if (!towers) continue;
            std::vector<Turn> t = { { 0, 1.9f, B }, { .6f, 1.9f, B }, { .6f, 1.5f, A } };
            for (int i = 1; i <= 3; i++) { const float h = i * 6.6f, R = 1.5f - i * .13f; t.push_back({ h - .3f, R, A }), t.push_back({ h, R + .75f, B }), t.push_back({ h + .8f, R + .75f, B }), t.push_back({ h + .8f, R - .08f, A }); }
            turned(m, V(gx * (P - 2.2f), 1.85f, gz * (P - 2.2f)), UP, t, y.n(20, 7)), dome(V(gx * (P - 2.2f), 1.85f + 20.6f, gz * (P - 2.2f)), 1.15f, 2.0f, C);
        }
    } else if (what == WN_DISH) { // one great one, or one of many that listen together
        if (many == 1) {
            const float R = 19 * W, h = R * 1.02f, w = R * .46f;
            const vec3 P = V(0, h, 0);
            turned(m, V(0, 0, 0), UP, { { 0, R * .66f, CONCRETE * .8f }, { .8f, R * .66f, CONCRETE }, { .8f, R * .56f, CONCRETE }, { .3f, R * .56f, CONCRETE * .8f }, { .3f, 0, CONCRETE * .7f } }, y.n(44, 14));
            turned(m, V(0, .8f, 0), UP, { { 0, R * .625f, STEEL * .7f }, { .2f, R * .625f, STEEL }, { .2f, R * .595f, STEEL }, { 0, R * .595f, STEEL * .7f } }, y.n(44, 14));
            for (int g = -1; g <= 1; g += 2) { // it turns on a ring of rails
                const vec3 top = V(g * w, h, 0), a = V(g * w, 1.7f, -R * .39f), b = V(g * w, 1.7f, R * .39f);
                bar(m, a, top, R * .030f, y.n(8, 4), B), bar(m, b, top, R * .030f, y.n(8, 4), B), bar(m, a, b, R * .026f, y.n(8, 4), B), bar(m, V(g * w, 1.7f, 0), top, R * .018f, y.n(6, 3), B);
                for (int k = 1; k < 4; k++) { const float t = k * .25f; bar(m, mix(a, top, t), mix(b, top, t), R * .012f, y.n(5, 3), B); if (y.fine) bar(m, mix(a, top, t), mix(b, top, t - .25f), R * .011f, 4, B), bar(m, mix(b, top, t), mix(a, top, t - .25f), R * .011f, 4, B); }
                turned(m, top - EX * (R * .05f), EX, { { 0, 0, STEEL }, { 0, R * .06f, STEEL }, { R * .10f, R * .06f, STEEL * .9f }, { R * .10f, 0, STEEL } }, y.n(16, 6));
                for (int k = -1; k <= 1; k += 2) slab(y, g * w - R * .05f, g * w + R * .05f, .9f, 2.1f, k * R * .39f - R * .09f, k * R * .39f + R * .09f, B * .7f);
            }
            for (int k = -1; k <= 1; k += 2) bar(m, V(-w, 1.7f, k * R * .39f), V(w, 1.7f, k * R * .39f), R * .026f, y.n(8, 4), B), bar(m, V(-w, h * .55f, k * R * .17f), V(w, h * .55f, k * R * .17f), R * .014f, y.n(6, 3), B);
            bar(m, P - EX * w, P + EX * w, R * .035f, y.n(10, 5), STEEL * .9f);
            const float el = .92f;
            const vec3 d = V(0, sinf(el), -cosf(el)), u = cross(d, EX); // the great toothed wheel behind it
            std::vector<vec3> arc;
            for (int k = 0; k <= y.n(20, 7); k++) { const float a = PI + (k / (float)y.n(20, 7) - .5f) * 2.7f; arc.push_back(P + (d * cosf(a) + u * sinf(a)) * (R * .52f)); }
            for (int g = -1; g <= 1; g += 2) { std::vector<vec3> p = arc; for (vec3& q : p) q += EX * (g * R * .05f); hose(m, p, { R * .018f }, y.n(5, 3), B * .8f); }
            for (size_t k = 0; k < arc.size(); k += 2) bar(m, P + d * (R * .02f), arc[k], R * .011f, y.n(4, 3), B);
            dishOn(y, P, R, el, A, B);
            slab(y, -R * .16f, R * .16f, .3f, 4, -R * .12f, R * .16f, A * .9f), panes(y, V(-R * .15f, 1.6f, -R * .12f), EX * (R * .30f), UP * 1.4f, -EZ, 5, 1, V(.16f, .22f, .27f), .8f);
            slab(y, -w - R * .04f, -w + R * .08f, h * .30f, h * .30f + 2.4f, -R * .10f, R * .10f, A), rungs(y, V(-w - R * .07f, .8f, 0), h * .92f, -EX, .7f, STEEL);
        } else {
            const float R = 12.5f * W, h = R * 1.10f;
            for (int g = -1; g <= 1; g += 2) slab(y, g * 4.4f - .16f, g * 4.4f + .16f, 0, .3f, -9, 9, STEEL * .6f), slab(y, g * 4.4f - .7f, g * 4.4f + .7f, .3f, 1.3f, -4.6f, 4.6f, B * .75f);
            for (int k = 0; k < y.n(11, 0); k++) slab(y, -5.4f, 5.4f, -.12f, .06f, -8.6f + k * 1.7f, -8.1f + k * 1.7f, WOOD * .7f);
            for (int k = -1; k <= 1; k++) slab(y, -4.4f, 4.4f, .5f, 1.3f, k * 3.6f - .45f, k * 3.6f + .45f, B * .8f);
            for (int k = 0; k < 4; k++) bar(m, V(k & 1 ? 4.2f : -4.2f, 1.3f, k & 2 ? 3.8f : -3.8f), V(k & 1 ? 1.5f : -1.5f, h * .62f, k & 2 ? 1.5f : -1.5f), .26f, y.n(7, 4), A * .9f);
            turned(m, V(0, 1.2f, 0), UP, { { 0, 1.9f, A * .8f }, { h * .5f, 1.5f, A * .85f }, { h * .5f, 2.4f, B }, { h * .5f + 1.0f, 2.4f, B }, { h * .5f + 1.0f, 0, B } }, y.n(20, 7));
            for (int g = -1; g <= 1; g += 2) brick(m, V(g * 2.6f, h * .5f + 2.2f + (h * .5f - 2.2f) * .5f, .3f), EX * .35f, UP * ((h * .5f - 1.6f) * .5f), EZ * 1.0f, A * .92f), slab(y, g * 1.4f, g * 2.95f, h * .5f + 1.6f, h * .5f + 2.4f, -1, 1.3f, B);
            bar(m, V(-3, h, 0), V(3, h, 0), .4f, y.n(9, 4), STEEL), dishOn(y, V(0, h, 0), R, 1.02f, A, B);
            rungs(y, V(0, 1.2f, 2.0f), h * .5f, EZ, .6f, STEEL), slab(y, -1.4f, 1.4f, 1.3f, 3.6f, 3.0f, 4.6f, A * .95f);
        }
    } else if (what == WN_BOWL) { // laid out in a hollow between the hills: it cannot turn, the earth does
        const float R = 50, deep = 15 * W, F = 27;
        net(m, y.n(64, 20), y.n(20, 7), true, UP, [&](float u, float t) { return round_(2 * PI * u) * (R * t) + UP * (deep * (t * t - 1)); }, [&](float u, float t, vec3 p, vec3) { const int j = (int)(t * 20 + .5f); return A * (j & 1 ? .88f : 1.0f) * (.95f + .05f * cosf(u * 6.283f * 16)) * (.93f + .10f * noise(p * .12f + V(20, 20, 20), sd)); });
        for (int k = 0; k < 2; k++) donut(m, V(0, .6f + k * 2.4f, 0), EX, EZ, R + 1 + k * .4f, .42f, y.n(48, 18), y.n(6, 3), [&](vec3) { return B; });
        for (int i = 0; i < y.n(48, 0); i++) { const vec3 a = round_(2 * PI * i / 48), b = round_(2 * PI * (i + 1) / 48); bar(m, a * (R + 1) + UP * .6f, b * (R + 1.4f) + UP * 3, .13f, 3, B), bar(m, a * (R + 1.4f) + UP * 3, a * (R + 1.2f) - UP * 3, .28f, 4, B * .8f); }
        const int n = tmax(3, tmin(many, 6));
        for (int i = 0; i < n; i++) {
            const vec3 d = round_(2 * PI * i / n + PI * .5f), foot = d * (R * 1.30f), top = foot + UP * 50, end = d * 7.5f + UP * (F + 3);
            truss(y, foot - UP * 4, top, 4.4f, 4.4f, 15, .20f, C), slab(y, top.x - 2.8f, top.x + 2.8f, top.y, top.y + 1, top.z - 2.8f, top.z + 2.8f, C);
            const vec3 s = V(-d.z, 0, d.x);
            for (int g = -1; g <= 1; g += 2) {
                std::vector<vec3> p;
                for (int k = 0; k <= 8; k++) { const float t = k / 8.0f; p.push_back(mix(top + s * (g * 1.6f), end + s * (g * 1.6f), t) - UP * (9 * t * (1 - t))); }
                hose(m, p, { .13f }, 3, INKY * 2), bar(m, top + s * (g * 1.6f), d * (R * 1.85f) - UP * 4 + s * (g * 3.0f), .13f, 3, INKY * 2);
            }
            glim(y, top + UP * 1.8f, .6f, V(1, .2f, .13f));
            truss(y, end, round_(2 * PI * (i + 1) / n + PI * .5f) * 7.5f + UP * (F + 3), 1.6f, 2, 6, .13f, B), truss(y, end, V(0, F + 3, 0), 1.6f, 2, 4, .13f, B);
        }
        truss(y, V(-10, F - .2f, 0), V(10, F - .2f, 0), 2, 1.8f, 9, .13f, B); // what hangs from it moves along here
        turned(m, V(4, F - 7.2f, 0), UP, { { 0, 1.6f, INKY }, { .2f, 2.4f, A }, { 2.4f, 3.4f, A }, { 4.4f, 2.6f, A }, { 5.4f, 1.0f, A }, { 6.2f, .5f, B } }, y.n(22, 8)), turned(m, V(-6, F - 8, 0), UP, { { 0, .15f, STEEL }, { 7, .5f, STEEL }, { 7, 0, STEEL } }, y.n(8, 4));
    } else if (what == WN_INFINITY) { // the water ends where the view begins
        const float X = 9 * W, P = 5, D = P + .04f;
        const vec3 deck = A;
        slab(y, -X, X, P - .5f, P - .1f, -1, 9, B * .8f), slab(y, -X, X, 0, P - .5f, 5, 9, B * .7f);
        for (int i = 0; i < y.n(34, 8); i++) { const int n = y.n(34, 8); slab(y, -X + 2 * X * i / n, -X + 2 * X * (i + .94f) / n, P - .1f, D, 1, 9, deck * r(.86f, 1.08f)); }
        slab(y, -X, X, P - 1.9f, P - .12f, -8, 1, B), slab(y, -X + .35f, X - .35f, P - .3f, P - .03f, -7.98f, .8f, C); // full to the edge
        for (int i = 0; i < y.n(26, 5); i++) { const float x = r(-X * .9f, X * .8f), z = r(-7.5f, .2f), l = r(.4f, 1.3f); slab(y, x, x + l, P - .03f, P - .022f, z, z + .05f, mix(C, V(1, 1, 1), .5f)); }
        slab(y, -X + .35f, X - .35f, P - 1.7f, P - .05f, -8.1f, -7.96f, mix(C, V(.9f, 1, 1), .25f)), slab(y, -X, X, P - 2.3f, P - 1.7f, -9.2f, -7.9f, B * .9f), slab(y, -X + .2f, X - .2f, P - 1.72f, P - 1.66f, -9.0f, -8.1f, C * .9f);
        for (int g = -1; g <= 1; g += 2) slab(y, g * (X - .35f), g * X, P - .3f, D + .02f, -8, 1, V(.88f, .87f, .84f));
        slab(y, -X, X, P - .3f, D + .02f, .8f, 1.1f, V(.88f, .87f, .84f));
        for (int i = 0; i < 5; i++) slab(y, lerpf(-X + .6f, X - .6f, i / 4.0f) - .35f, lerpf(-X + .6f, X - .6f, i / 4.0f) + .35f, 0, P - 1.9f, -7.4f, -6.7f, B * .85f), slab(y, lerpf(-X + .6f, X - .6f, i / 4.0f) - .35f, lerpf(-X + .6f, X - .6f, i / 4.0f) + .35f, 0, P - .5f, -.6f, .1f, B * .8f);
        if (y.lit) for (int i = 0; i < 4; i++) { m.glow = true; slab(y, lerpf(-X + 2, X - 2, i / 3.0f) - .5f, lerpf(-X + 2, X - 2, i / 3.0f) + .5f, P - .028f, P - .018f, .2f, .5f, V(.75f, 1, .98f)); m.glow = false; }
        for (int i = 0; i < tmax(2, tmin(many, 6)); i++) {
            const int n = tmax(2, tmin(many, 6));
            const float x = lerpf(-X * .80f, X * .50f, i / (n - 1.0f));
            const vec3 white = V(.92f, .91f, .87f);
            slab(y, x - .36f, x + .36f, D + .26f, D + .42f, 2.4f, 3.8f, white), brick(m, V(x, D + .66f, 4.15f), EX * .36f, norm(V(0, .8f, .62f)) * .52f, norm(V(0, .62f, -.8f)) * .08f, white);
            for (int k = 0; k < 4; k++) bar(m, V(x + (k & 1 ? .30f : -.30f), D, k & 2 ? 2.6f : 3.7f), V(x + (k & 1 ? .30f : -.30f), D + .3f, k & 2 ? 2.6f : 3.7f), .035f, y.n(5, 3), WOOD);
            if (i % 2 == 0) { const vec3 p = V(x + .85f, D, 3.7f); bar(m, p, p + UP * 2.7f, .04f, y.n(6, 3), WOOD), turned(m, p + UP * 2.2f, UP, { { 0, 1.55f, white * .7f }, { .02f, 1.6f, white }, { .55f, .1f, white * 1.02f }, { .65f, 0, white } }, y.n(8, 6)); }
        }
        for (int g = -1; g <= 1; g += 2) for (int k = 0; k < 2; k++) { const vec3 p = V(g * (X - .9f), D, 4.6f + k * 3); turned(m, p, UP, { { 0, .38f, B }, { .75f, .52f, B * 1.05f }, { .75f, .44f, B }, { .65f, 0, V(.24f, .17f, .12f) } }, y.n(14, 6)), leaves(y, p + UP * 1.35f, .75f, 60, GREEN * .8f, GREEN * 1.5f, sd + k * 2 + g); }
        for (int g = 0; g < 2; g++) hose(m, { V(X * .72f + g * .7f, P - .3f, .1f), V(X * .72f + g * .7f, D + .75f, .35f), V(X * .72f + g * .7f, D + .8f, 1.0f), V(X * .72f + g * .7f, D, 1.4f) }, { .04f }, y.n(7, 3), STEEL * 1.4f);
        slab(y, X * .52f, X * .98f, D + 2.7f, D + 2.9f, 5.2f, 8.9f, B), slab(y, X * .58f, X * .92f, D, D + 1.05f, 6.0f, 6.5f, deck * .8f), slab(y, X * .56f, X * .94f, D + 1.05f, D + 1.13f, 5.85f, 6.6f, V(.9f, .9f, .88f)), slab(y, X * .55f, X * .95f, D, D + 2.7f, 8.5f, 8.7f, deck * .7f); // a bar, of course
        for (int g = 0; g < 2; g++) bar(m, V(g ? X * .95f : X * .55f, D, 5.4f), V(g ? X * .95f : X * .55f, D + 2.7f, 5.4f), .09f, y.n(6, 4), WOOD);
        for (int i = 0; i < y.n(9, 0); i++) turned(m, V(X * .60f + i * X * .038f, D + 1.13f, 6.35f), UP, { { 0, .05f, V(.2f, .4f, .25f) }, { .18f, .05f, V(.2f, .4f, .25f) }, { .24f, .02f, V(.5f, .3f, .1f) }, { .32f, 0, V(.7f, .6f, .3f) } }, 6);
    } else if (what == WN_FORT) { // nobody gets to it without being seen. It stands in the water up to 3 m
        const int k = tmax(4, tmin(many, 7));
        const float Rc = 38 * W, H = 11, court = 5;
        std::vector<vec3> o, in; // the walls from outside and from inside
        for (int i = 0; i < k; i++) {
            auto corner = [&](int j) { return round_(-PI * .5f + (j + .5f) * 2 * PI / k); };
            const vec3 d = corner(i), c = d * Rc, e0 = norm(corner(i + k - 1) - d), e1 = norm(corner(i + 1) - d);
            o.push_back(c + e0 * 12), in.push_back(c + e0 * 13 - d * 6.5f);
            o.push_back(c + e0 * 10 + d * 6), in.push_back(c + e0 * 8 - d * 5);
            o.push_back(c + d * 16), in.push_back(c - d * 3);
            o.push_back(c + e1 * 10 + d * 6), in.push_back(c + e1 * 8 - d * 5);
            o.push_back(c + e1 * 12), in.push_back(c + e1 * 13 - d * 6.5f);
        }
        const int n = (int)o.size();
        std::vector<vec3> foot; // the walls lean, and still meet at the corners down there
        auto outward = [&](int i) { const vec3 d = o[(i + 1) % n] - o[i % n], q = norm(V(d.z, 0, -d.x)); return dot(q, o[i % n] + o[(i + 1) % n]) < 0 ? -q : q; };
        for (int i = 0; i < n; i++) { const vec3 p = outward(i + n - 1), q = outward(i); foot.push_back(o[i] + (p + q) * (2.2f / tmax(.4f, 1 + dot(p, q)))); }
        for (int i = 0; i < n; i++) {
            const vec3 a = o[i], b = o[(i + 1) % n], ia = in[i], ib = in[(i + 1) % n];
            vec3 out = norm(V((b - a).z, 0, -(b - a).x));
            if (dot(out, a + b) < 0) out = -out;
            const int nx = y.n(tmax(3, (int)(len(b - a) / 4)), 1), ny = y.n(5, 1);
            for (int u = 0; u < nx; u++)
                for (int t = 0; t < ny; t++) {
                    auto at = [&](float uu, float tt) { return mix(mix(foot[i], foot[(i + 1) % n], uu), mix(a, b, uu), tt) + UP * (H * tt); };
                    const float t0 = t / (float)ny, t1 = (t + 1) / (float)ny;
                    m.quad(at(u / (float)nx, t0), at((u + 1.0f) / nx, t0), at((u + 1.0f) / nx, t1), at(u / (float)nx, t1), mix(A, B, .8f * S(u + i * 40, t)) * (t0 < .25f && y.fine ? .58f : r(.88f, 1.04f)), out + UP * .2f);
                }
            for (int g = 0; g < 1; g++) brick(m, (a + b) * .5f + UP * (H - .1f) + out * .1f, (b - a) * .5f, UP * .28f, out * .35f, B * 1.05f);
            m.quad(a + UP * H, b + UP * H, ib + UP * H, ia + UP * H, mix(GREEN, V(.55f, .52f, .34f), .4f), UP);
            m.quad(ia + UP * court, ib + UP * court, ib + UP * H, ia + UP * H, A * .8f, -out);
            m.tri(V(0, court, 0), ia + UP * court, ib + UP * court, B * .92f, UP);
            const float L = len(b - a);
            const int slots = tmax(1, (int)(L / 4.6f));
            const vec3 x = (b - a) * (1 / L);
            if (L < 6) { brick(m, (a + b) * .5f + UP * (H + .8f) - out * .9f, x * (L * .5f), UP * .8f, out * .9f, A); continue; }
            for (int s = 0; s < slots; s++) { // guns between pieces of wall
                const float w = L / slots;
                brick(m, a + x * ((s + .5f) * w) + UP * (H + .8f) - out * .9f, x * (w * .39f), UP * .8f, out * .9f, A * r(.92f, 1.05f));
                if (s && (y.fine || s % 3 == 0)) { const vec3 p = a + x * (s * w) + UP * (H + .75f); hose(m, { p - out * 3.4f, p - out * 3.0f, p + out * .7f }, { .30f, .32f, .20f }, y.n(8, 4), INKY), brick(m, p - out * 2.7f - UP * .45f, x * .38f, UP * .28f, out * 1.0f, WOOD); }
            }
        }
        const float z = -Rc * cosf(PI / k); // the gate, and where boats land
        slab(y, -5, 5, 0, H + 3.2f, z - 3.2f, z + 6.4f, B), slab(y, -5.6f, 5.6f, H + 3.2f, H + 4, z - 3.8f, z + 6.8f, C), archPanel(y, V(0, 3.3f, z - 3.2f), EX, 2.1f, 6, -EZ, DARK, false);
        for (int g = -1; g <= 1; g += 2) turned(m, V(g * 3.6f, 3.3f, z - 3.5f), UP, { { 0, .7f, A }, { .5f, .55f, A * 1.05f }, { 6.8f, .5f, A * 1.05f }, { 7.2f, .8f, A }, { 7.7f, .8f, A } }, y.n(14, 6));
        slab(y, -3, 3, 1, 3.3f, z - 26, z - 3, A * .8f), slab(y, -5, 5, 1, 3.3f, z - 30, z - 25, A * .8f);
        for (int g = 0; g < y.n(8, 3); g++) for (int s = -1; s <= 1; s += 2) turned(m, V(s * 2.7f, 3.3f, z - 24 + g * 2.8f), UP, { { 0, .22f, INKY }, { .5f, .18f, INKY }, { .7f, .28f, INKY }, { .8f, 0, INKY } }, y.n(9, 4));
        const float Q = Rc * cosf(PI / k) - 14; // houses round the yard
        for (int s = 0; s < 3; s++) {
            const float w = Q * .52f, d = 3.6f, c = s ? 0 : Q;
            const float x0 = s == 0 ? -w : s == 1 ? -Q - d : Q - d, x1 = s == 0 ? w : s == 1 ? -Q + d : Q + d, z0 = s ? -w : c - d, z1 = s ? w : c + d;
            slab(y, x0, x1, court, court + 6, z0, z1, V(.80f, .74f, .62f));
            if (!s) gableRoof(y, x0, x1, z0, z1, court + 6, 3.2f, C, V(.80f, .74f, .62f)), panes(y, V(x0 + .5f, court + .8f, z0), EX * (x1 - x0 - 1), UP * 4.6f, -EZ, 9, 2, V(.14f, .17f, .20f), .5f);
            else {
                for (int g = -1; g <= 1; g += 2) m.quad(V((x0 + x1) * .5f + g * (d + .35f), court + 5.7f, z0 - .3f), V((x0 + x1) * .5f + g * (d + .35f), court + 5.7f, z1 + .3f), V((x0 + x1) * .5f, court + 9.2f, z1 + .3f), V((x0 + x1) * .5f, court + 9.2f, z0 - .3f), C, V((float)g, 1, 0)), m.tri(V(x0, court + 6, g < 0 ? z0 : z1), V(x1, court + 6, g < 0 ? z0 : z1), V((x0 + x1) * .5f, court + 9.1f, g < 0 ? z0 : z1), V(.80f, .74f, .62f), EZ * (float)g);
                panes(y, V(s == 1 ? x1 : x0, court + .8f, z0 + .5f), EZ * (z1 - z0 - 1), UP * 4.6f, EX * (s == 1 ? 1.0f : -1.0f), 9, 2, V(.14f, .17f, .20f), .5f);
            }
        }
        slab(y, -5, 5, court, court + 19, -5, 5, A * 1.02f), slab(y, -5.8f, 5.8f, court + 19, court + 20.5f, -5.8f, 5.8f, B); // the keep, with a light for ships
        for (int s = 0; s < 4; s++) {
            for (int j = 0; j < 5; j++) { const vec3 p = fromSide(s, (j - 2) * 2.7f, court + 21.1f, 5.4f); slab(y, p.x - .6f, p.x + .6f, p.y - .6f, p.y + .6f, p.z - .6f, p.z + .6f, B); }
            for (int f = 0; f < 3; f++) for (int g = -1; g <= 1; g += 2) archPanel(y, fromSide(s, g * 2.2f, court + 3 + f * 5.2f, 5), fromSide(s, 1, 0, 0), .55f, 2.6f, fromSide(s, 0, 0, 1), y.lit && S(s * 6 + f, g + 60) < .6f ? GLOWARM : DARK * 2, y.lit && S(s * 6 + f, g + 60) < .6f);
        }
        turned(m, V(0, court + 20.5f, 0), UP, { { 0, 2.2f, WHITISH }, { 4, 1.9f, WHITISH }, { 4, 2.5f, INKY }, { 4.3f, 2.5f, INKY }, { 4.3f, 1.4f, INKY }, { 6.4f, 1.4f, V(.75f, .85f, .85f) }, { 6.4f, 1.9f, C }, { 8, .2f, C }, { 8.8f, 0, INKY } }, y.n(20, 8)), glim(y, V(0, court + 25.8f, -1.2f), .7f, V(1, .92f, .66f));
    } else if (what == WN_REEF) { // put there on purpose, so that something moves in. With lights: pipes and cubes too
        for (int i = 0; i < many; i++) {
            const float a = i * 2.39996f, e = many == 1 ? 0 : 1.55f * W * sqrtf(i + .3f), R = r(.75f, 1.1f), yaw = r(0, 6.28f);
            const vec3 c = V(cosf(a) * e, 0, sinf(a) * e), X = V(cosf(yaw), 0, sinf(yaw)), Z = V(-X.z, 0, X.x), stone = mix(A, mix(B, C, S(i, 4)), .22f + .3f * S(i, 1)) * r(.88f, 1.05f);
            const int kind = y.lit ? i % 3 : 0;
            auto grown = [&](vec3 p, vec3 up, float s) { // who moved in
                const vec3 col = (S(i, (int)(p.x * 91 + p.z * 37) & 63) < .5f ? B : C) * r(.8f, 1.2f);
                if (r() < .5f) orb(m, p, s, 7, 5, [&](vec3 d) { return col * (.75f + .3f * d.y); });
                else for (int k = 0; k < 3; k++) hose(m, { p, p + (up + r.dir() * .6f) * (s * 1.6f), p + (up + r.dir() * .8f) * (s * 3) }, { s * .35f, s * .28f, s * .12f }, 5, col);
            };
            if (kind == 0) {
                net(m, y.n(18, 7), y.n(8, 3), true, BODY, [&](float u, float t) { const float h = t * 1.18f; return c + round_(2 * PI * u) * (R * cosf(h * .97f) * (1 + .06f * bumpy(round_(2 * PI * u) + UP * t, 2, sd + i))) + UP * (R * 1.05f * sinf(h)); }, [&](float, float, vec3 p, vec3) { return stone * (.8f + .35f * noise(p * 2 + V(30, 30, 30), sd)); });
                turned(m, c + UP * (R * .93f), UP, { { 0, R * .44f, stone }, { .03f, R * .30f, stone * 1.05f }, { -.12f, R * .27f, stone * .5f }, { -.12f, 0, DARK } }, y.n(12, 5));
                for (int k = 0; k < y.n(8, 0); k++) { const float b = k * 2 * PI / 8 + yaw, h = k & 1 ? .24f : .62f; const vec3 d = V(cosf(b) * cosf(h), sinf(h), sinf(b) * cosf(h)); turned(m, c + V(d.x * R, d.y * R * 1.05f, d.z * R) * .955f, d, { { 0, R * .24f, stone * .9f }, { .06f, R * .21f, stone * 1.08f }, { .03f, R * .17f, stone * .4f }, { .02f, 0, DARK } }, 9); }
                for (int k = 0; k < y.n(many > 12 ? 3 : 11, 0); k++) { const float b = r(0, 6.28f), h = r(.2f, 1.1f); const vec3 d = V(cosf(b) * cosf(h), sinf(h), sinf(b) * cosf(h)); grown(c + d * R, d, r(.06f, .14f)); }
            } else if (kind == 1) for (int k = 0; k < 3; k++) { // three pipes in a heap
                const vec3 o = c + Z * ((k == 2 ? 0 : k - .5f) * R * 1.06f) + UP * (R * .53f * (k == 2 ? 2.72f : 1)) - X * (R * 1.1f);
                turned(m, o, X, { { 0, R * .40f, stone * .5f }, { 0, R * .53f, stone }, { R * 2.2f, R * .53f, stone * .95f }, { R * 2.2f, R * .40f, stone }, { 0, R * .40f, DARK * 2 } }, y.n(16, 6));
                for (int g = 0; g < y.n(many > 12 ? 1 : 3, 0); g++) grown(o + X * (R * r(.2f, 2.0f)) + UP * (R * .52f), UP, r(.06f, .13f));
            } else { // a cube with a window in each side
                const float w = R * .72f, t = w * .22f;
                for (int k = 0; k < 4; k++) { const float p = k & 1 ? 1.0f : -1.0f, q = k & 2 ? 1.0f : -1.0f; brick(m, c + X * (p * (w - t)) + Z * (q * (w - t)) + UP * w, X * t, UP * w, Z * t, stone), brick(m, c + X * (p * (w - t)) + UP * (w + q * (w - t)), X * (t * .97f), UP * t, Z * w, stone * .97f), brick(m, c + Z * (p * (w - t)) + UP * (w + q * (w - t)), X * w, UP * (t * .97f), Z * (t * .97f), stone * 1.03f); }
                for (int g = 0; g < y.n(many > 12 ? 4 : 7, 0); g++) grown(c + X * (w * r(-.9f, .9f)) + Z * (w * (g & 1 ? .85f : -.85f)) + UP * (w * 2), UP, r(.06f, .14f));
            }
        }
    } else if (what == WN_RUIN) { // the last shift ended long ago
        const int nx = tmax(4, tmin(many, 14)), nz = 4;
        const float bay = 4.2f * W, X = nx * bay * .5f, D = nz * 4.2f * .5f, H = 8;
        const vec3 rust = C, glass = V(.22f, .30f, .29f);
        slab(y, -X, X, -.2f, .06f, -D, D, CONCRETE * .72f);
        for (int s = 0; s < 4; s++) {
            const int n = s & 1 ? nz : nx;
            const float half = s & 1 ? D : X, o = s & 1 ? X : D, w = half / n;
            const vec3 out = fromSide(s, 0, 0, 1), t = fromSide(s, 1, 0, 0);
            auto box = [&](float x0, float x1, float h0, float h1, float th, vec3 col) { brick(m, fromSide(s, (x0 + x1) * .5f, (h0 + h1) * .5f, o), t * ((x1 - x0) * .5f), UP * ((h1 - h0) * .5f), out * th, col); };
            for (int i = 0; i <= n; i++) if (S(i, s + 10) > rough * .16f) box(-half + i * 2 * w - .34f, -half + i * 2 * w + .34f, 0, H + .5f, .36f, B * r(.86f, 1.02f)); else box(-half + i * 2 * w - .34f, -half + i * 2 * w + .34f, 0, H * r(.3f, .7f), .36f, B * .9f);
            for (int i = 0; i < n; i++) {
                const float x0 = -half + i * 2 * w + .34f, x1 = x0 + 2 * w - .68f;
                const vec3 col = mix(A, B, .5f * S(i, s)) * r(.86f, 1.04f);
                if (s == 0 && i == n / 2) { box(x0, x1, H - 2.2f, H, .24f, col), box(x0, x1, H - 2.6f, H - 2.2f, .30f, rust * .8f); continue; } // the gate is gone
                if (S(i, s + 20) < rough * .34f) { // fallen in
                    const int parts = y.n(7, 3);
                    float h = r(1, 3.4f);
                    for (int k = 0; k < parts; k++) h = clampf(h + r(-1.1f, 1.1f), .5f, 5), box(lerpf(x0, x1, k / (float)parts), lerpf(x0, x1, (k + 1.0f) / parts), 0, h, .24f, col * r(.9f, 1.05f));
                    for (int k = 0; k < y.n(12, 0); k++) chip(m, fromSide(s, r(x0, x1), .06f, o + r(-.6f, 2.0f)), r(.15f, .5f), r, mix(A, B, r()) * r(.8f, 1.05f));
                    continue;
                }
                box(x0, x1, 0, 1.6f, .24f, col), box(x0, x1, H - 1.5f, H, .24f, col);
                if (y.fine && S(i, s + 70) < rough * .4f) sprayOver(y, fromSide(s, (x0 + x1) * .5f, .08f, o + .241f), norm(cross(UP, out)), out, x1 - x0, 1.46f, .55f, sd + i * 7 + s * 90); // others found it since
                if (y.fine) box(x0, x1, 1.6f, 1.8f, .34f, CONCRETE);
                const int gx = 5, gy = 5;
                for (int k = 1; k < gx && y.fine; k++) box(lerpf(x0, x1, k / (float)gx) - .035f, lerpf(x0, x1, k / (float)gx) + .035f, 1.8f, H - 1.5f, .05f, rust * .7f);
                for (int k = 1; k < gy && y.fine; k++) { const float h = lerpf(1.8f, H - 1.5f, k / (float)gy); box(x0, x1, h - .035f, h + .035f, .05f, rust * .7f); }
                for (int k = 0; k < y.n(gx * gy, 1); k++) if (!y.fine || S(k + i * 25, s + 30) > .30f + rough * .35f) { const int c = k % gx, d = k / gx; const float a = y.fine ? lerpf(x0, x1, c / (float)gx) + .03f : lerpf(x0, x1, k * .5f), b = y.fine ? lerpf(x0, x1, (c + 1.0f) / gx) - .03f : lerpf(x0, x1, .8f), h0 = y.fine ? lerpf(1.8f, H - 1.5f, d / (float)gy) + .03f : 1.8f, h1 = y.fine ? lerpf(1.8f, H - 1.5f, (d + 1.0f) / gy) - .03f : H - 1.5f; box(a, b, h0, h1, .015f, glass * r(.6f, 1.5f)); }
            }
        }
        for (int i = 0; i <= nx; i++) { // iron over it, and what is left of the roof
            const float x = -X + i * bay, up = 3;
            const vec3 a = V(x, H, -D), b = V(x, H, D), c = V(x, H + up, 0);
            const bool down = i && i < nx && S(i, 50) < rough * .22f;
            if (!down) {
                if (y.fine) bar(m, a, b, .10f, 4, rust * .8f);
                bar(m, a, c, .13f, y.n(4, 3), rust), bar(m, b, c, .13f, y.n(4, 3), rust);
                for (int k = 1; k < 4 && y.fine; k++) for (int g = -1; g <= 1; g += 2) bar(m, V(x, H, g * D * k / 4), V(x, H + up * (1 - (k - .5f) / 4), g * D * (k - .5f) / 4), .06f, 4, rust * .9f), bar(m, V(x, H, g * D * k / 4), V(x, H + up * (1 - (k + .5f) / 4), g * D * (k + .5f) / 4), .06f, 4, rust * .9f);
            } else bar(m, a - UP * .2f, V(x + 1.5f, .3f, D * .3f), .13f, y.n(4, 3), rust);
            for (int g = -1; g <= 1; g += 2) if (i && !down && S(i, 52) > .3f) bar(m, V(x, .05f, g * D * .42f), V(x, H, g * D * .42f), .17f, y.n(6, 4), rust * .85f);
            if (i == nx) continue;
            for (int g = -1; g <= 1; g += 2) for (int k = 0; k < 4; k++) {
                const float t0 = k / 4.0f, t1 = (k + 1) / 4.0f;
                if (y.fine && S(i, 60 + k * 2 + g) > rough * .30f) bar(m, V(x, H + .15f + up * (1 - t1), g * D * t1), V(x + bay, H + .15f + up * (1 - t1), g * D * t1), .06f, 4, rust * .75f);
                if (S(i, 70 + k * 2 + g) < rough * .62f) continue;
                const vec3 p = V(x + bay * .5f, H + .25f + up * (1 - (t0 + t1) * .5f), g * D * (t0 + t1) * .5f), l = V(0, -up * .125f, g * D * .125f);
                brick(m, p + UP * r(-.03f, .06f), EX * (bay * .49f), l * 1.02f, norm(cross(EX, l)) * .04f, mix(rust, STEEL * .8f, S(i, k + g * 9 + 90)) * r(.75f, 1.05f));
            }
        }
        for (int i = 0; i < y.n(46, 4); i++) chip(m, V(r(-.94f, .94f) * X, .06f, r(-.9f, .9f) * D), r(.10f, .55f), r, mix(A, CONCRETE, r()) * r(.6f, .95f));
        vessel(y, V(-X * .55f, .06f, D * .35f), 1.5f, 4.4f, 1, rust, rust * .8f), vessel(y, V(-X * .55f + 3.6f, .06f, D * .35f), 1.3f, 3.6f, 2, rust * .9f, STEEL * .7f);
        slab(y, X * .30f, X * .30f + 3.4f, .06f, 1.6f, -D * .2f, D * .2f, STEEL * .45f), turned(m, V(X * .30f - .5f, 1.7f, 0), EX, { { 0, 0, rust }, { 0, 1.5f, rust }, { .4f, 1.5f, rust * .9f }, { .4f, 0, rust } }, y.n(20, 8));
        for (int i = 0; i < y.n(9, 3); i++) { const vec3 p = V(r(-.9f, .9f) * X, 0, r(-1.1f, 1.1f) * D); const float h = r(1.8f, 5); bar(m, p, p + V(.2f, h, .1f), .06f, y.n(5, 3), V(.72f, .70f, .64f)), leaves(y, p + UP * h, h * .30f, 55, GREEN * .8f, GREEN * 1.6f, sd + i); } // birches came first
        for (int i = 0; i < y.n(16, 2); i++) { const int s = (int)(r() * 4) & 3; const float o = s & 1 ? X : D, half = s & 1 ? D : X; leaves(y, fromSide(s, r(-.95f, .95f) * half, r(.2f, 2.6f), o + .05f), r(.4f, 1.0f), 40, GREEN * .6f, GREEN * 1.2f, sd + 50 + i); }
        const vec3 ch = V(X + 3.4f, 0, D * .4f);
        turned(m, ch, UP, { { 0, 2.1f, B * .8f }, { 1.6f, 2.1f, B * .85f }, { 1.6f, 1.7f, B }, { 14, 1.35f, A }, { 14.5f, 1.55f, B * .8f }, { 15.2f, 1.55f, B * .8f }, { 15.2f, 1.33f, A }, { 21, 1.18f, A * .8f }, { 21, .9f, A * .5f }, { 18, .9f, DARK } }, y.n(20, 8));
    } else if (what == WN_ELEVATOR) { // a town can be seen by it from an hour away
        const int cols = tmax(2, many / 2);
        const float R = 3.7f * W, H = 31, X = cols * R * .985f;
        for (int i = 0; i < cols * 2; i++) {
            const vec3 c = V(-X + R + (i % cols) * R * 1.97f, 0, i < cols ? -R * .985f : R * .985f);
            const vec3 a = A * (.95f + .07f * S(i, 1));
            turned(m, c, UP, { { 0, R * 1.02f, a * .8f }, { 1.4f, R * 1.02f, a * .85f }, { 1.4f, R, a * .93f }, { H * .30f, R, a }, { H * .72f, R, a }, { H * .72f, R * 1.004f, C }, { H * .88f, R * 1.004f, C }, { H * .88f, R, a }, { H, R, a * 1.02f }, { H, 0, a } }, y.n(30, 9));
            if (y.fine) for (int k = 1; k < 7; k++) donut(m, c + UP * (k * H / 7), EX, EZ, R * 1.002f, .045f, 24, 3, [&](vec3) { return a * .82f; });
        }
        slab(y, -X, X, 0, H - .4f, -R * .5f, R * .5f, A * .7f), slab(y, -X, X, H, H + .6f, -R * 1.98f, R * 1.98f, A * .85f);
        slab(y, -X + 1, X + 2, H + .6f, H + 5, -2.6f, 2.6f, B), slab(y, -X + .7f, X + 2, H + 5, H + 5.4f, -3, 3, C * .8f);
        for (int g = -1; g <= 1; g += 2) panes(y, V(-X + 1.6f, H + 1.8f, g * 2.6f), EX * (2 * X - 1), UP * 1.9f, EZ * (float)g, tmin(20, cols * 3), 1, V(.17f, .24f, .29f), .5f);
        const float x0 = X + .4f, x1 = X + 9.4f, T = H + 15;
        slab(y, x0, x1, 0, T, -4.5f, 4.5f, A * .97f), slab(y, x0 - .3f, x1 + .3f, T, T + .7f, -4.8f, 4.8f, B * .8f);
        for (int g = -1; g <= 1; g += 2) panes(y, V(x0 + 1, 4, g * 4.5f), EX * 7, UP * (T - 6), EZ * (float)g, 3, 11, V(.17f, .24f, .29f), .4f);
        panes(y, V(x1, 4, -3.5f), EZ * 7, UP * (T - 6), EX, 3, 11, V(.17f, .24f, .29f), .4f), rungs(y, V(x0 - .15f, H + 1, -3.6f), T - H - 1, -EX, .6f, STEEL);
        const vec3 a = V(-X - 6, 1.6f, -R * 2 - 13), b = V(x0 + 2, T - 8, -4.6f), l = b - a; // corn goes up in here
        brick(m, (a + b) * .5f, l * .5f, norm(cross(cross(l, UP), l)) * 1.2f, norm(cross(l, UP)) * 1.2f, B * .92f);
        for (int k = 1; k < 5; k++) { const vec3 p = mix(a, b, k / 5.0f); for (int g = -1; g <= 1; g += 2) bar(m, V(p.x + g * 1.4f, 0, p.z), p + V(g * .5f, -1, 0), .18f, y.n(6, 3), STEEL * .8f); if (p.y > 9) bar(m, V(p.x - 1, p.y * .45f, p.z), V(p.x + 1, p.y * .45f, p.z), .1f, y.n(4, 3), STEEL * .8f); }
        slab(y, a.x - 5, a.x + 5, 0, 5.4f, a.z - 3.4f, a.z + 3.4f, B), slab(y, a.x - 5.1f, a.x - 4.9f, .2f, 4.2f, a.z - 1.9f, a.z + 1.9f, DARK), gableRoof(y, a.x - 5, a.x + 5, a.z - 3.4f, a.z + 3.4f, 5.4f, 1.7f, C * .9f, B);
        for (int i = 0; i < y.n(cols, 2); i++) { const float x = -X + R + i * R * 1.97f; hose(m, { V(x, 7, -R * 1.95f), V(x, 6.4f, -R * 1.95f - 1.2f), V(x, 4.2f, -R * 1.95f - 1.9f) }, { .32f }, y.n(9, 4), STEEL * .8f); }
        glim(y, V((x0 + x1) * .5f, T + 3.4f, 0), .4f, V(1, .2f, .13f)), bar(m, V((x0 + x1) * .5f, T, 0), V((x0 + x1) * .5f, T + 3.2f, 0), .09f, 4, STEEL);
    } else if (what == WN_INTAKE) { // where the town's water comes from
        const float R = 3.4f * W, H = 24;
        turned(m, V(0, 0, 0), UP, { { 0, R * 1.5f, A * .7f }, { 3, R * 1.25f, A * .8f }, { 3.2f, R * 1.08f, A * .9f }, { H * .5f, R, A }, { H - 2, R * .97f, A }, { H - 1.6f, R * 1.22f, B }, { H - .4f, R * 1.3f, B }, { H, R * 1.3f, B * 1.05f }, { H, R * .92f, B }, { H + 4.2f, R * .90f, A }, { H + 4.4f, R * 1.16f, B }, { H + 4.7f, R * 1.2f, C }, { H + 7.4f, R * .55f, C }, { H + 10.4f, R * .06f, C }, { H + 12, 0, GOLD_ } }, y.n(32, 11));
        for (int i = 0; i < y.n(130, 0); i++) { const float a = r(0, 6.28f), h = 3.6f + floorf(r(0, 1) * 26) * .62f; const vec3 d = round_(a); brick(m, d * (R * lerpf(1.075f, 1, clampf((h - 3.2f) / 8.8f, 0, 1)) - .02f) + UP * h, V(-d.z, 0, d.x) * .52f, UP * .27f, d * .06f, mix(A, B, r()) * r(.82f, 1.1f)); }
        for (int k = 0; k < 6; k++) { const vec3 d = round_(k * PI / 3 + PI * .5f); archPanel(y, d * (R * .905f) + UP * (H + .7f), V(-d.z, 0, d.x), R * .22f, 2.9f, d, y.lit ? GLOWARM : DARK * 2, y.lit); if (k & 1) archPanel(y, d * (R * 1.03f) + UP * (H * .56f), V(-d.z, 0, d.x), R * .15f, 2.4f, d, DARK * 2, false); }
        guard(y, circle(V(0, H, 0), R * 1.24f, 14), 1.05f, INKY);
        const int spans = tmax(1, tmin(many, 5));
        for (int s = 0; s < spans; s++) { // a bridge from the shore, on iron
            const float z0 = R + s * 13, z1 = z0 + 13;
            slab(y, -1.1f, 1.1f, H - .25f, H, z0, z1, V(.42f, .34f, .26f));
            for (int g = -1; g <= 1; g += 2) for (int k = 0; k < 5; k++) { const float a = lerpf(z0, z1, k / 5.0f), b = lerpf(z0, z1, (k + 1) / 5.0f); bar(m, V(g * 1.1f, H + 1.3f, a), V(g * 1.1f, H + 1.3f, b), .09f, y.n(4, 3), C * .8f), bar(m, V(g * 1.1f, H - .1f, a), V(g * 1.1f, H - .1f, b), .09f, y.n(4, 3), C * .8f), bar(m, V(g * 1.1f, k & 1 ? H + 1.3f : H - .1f, a), V(g * 1.1f, k & 1 ? H - .1f : H + 1.3f, b), .06f, y.n(4, 3), C * .8f); if (y.fine) bar(m, V(g * 1.1f, H - .1f, b), V(g * 1.1f, H + 1.3f, b), .06f, 4, C * .8f); }
            slab(y, -1.5f, 1.5f, 0, H - .25f, z1 - .7f, z1 + .7f, A * .86f), slab(y, -1.8f, 1.8f, H - .9f, H - .25f, z1 - 1, z1 + 1, B);
        }
    } else if (what == WN_SPILL) { // when the lake is full the rest goes down here
        const float R = 12 * W, D = 16;
        auto wall = [&](float t) { return R * lerpf(1, .34f, powf(clampf(t * 1.25f, 0, 1), .55f)); };
        net(m, y.n(56, 18), y.n(18, 7), true, UP, [&](float u, float t) { return round_(2 * PI * u) * wall(t) + UP * (D - D * powf(t, 1.7f)); }, [&](float u, float t, vec3 p, vec3) { const float s = noise(V(cosf(u * 6.283f) * 16 + 20, t * 3, sinf(u * 6.283f) * 16 + 20), sd); return y.lit ? mix(mix(C, V(.93f, .97f, .97f), clampf(s * 1.5f * smooth(0, .3f, t), 0, 1)), C * .25f, smooth(.5f, 1, t)) : A * lerpf(.95f, .22f, t) * (.75f + .4f * s); });
        turned(m, V(0, 0, 0), UP, { { 0, R * .80f, A * .6f }, { D - 3, R * .84f, A * .75f }, { D - 1, R * 1.05f, A * .9f }, { D - .3f, R * 1.09f, A }, { D, R * 1.05f, A * 1.05f }, { D, R, A } }, y.n(48, 16));
        turned(m, V(0, .3f, 0), UP, { { 0, R * .34f, DARK }, { 0, 0, DARK } }, y.n(20, 8));
        const int n = tmax(4, tmin(many, 24));
        for (int i = 0; i < n; i++) { const vec3 d = round_(2 * PI * i / n), s = V(-d.z, 0, d.x); brick(m, d * (R * .965f) + UP * (D + .35f), s * .28f, UP * 1.0f, d * (R * .125f), B), brick(m, d * (R * .965f) + UP * (D + 1.42f), s * .34f, UP * .10f, d * (R * .135f), A * 1.05f); } // so that it does not start to spin
    } else if (what == WN_PLAZA) { // a square one floor down
        const float X = 23 * W, Z = 17, H = 8;
        const int nx = y.n(15, 5), nz = y.n(11, 4);
        for (int i = 0; i < nx * nz; i++) { const int a = i % nx, b = i / nx; const float x = lerpf(-X, X, a / (float)nx), z = lerpf(-Z, Z, b / (float)nz); m.quad(V(x, 0, z), V(x + 2 * X / nx, 0, z), V(x + 2 * X / nx, 0, z + 2 * Z / nz), V(x, 0, z + 2 * Z / nz), ((a + b) & 1 ? A : B) * r(.93f, 1.03f), UP); }
        const vec3 glass = V(.20f, .32f, .37f), rim = B * 1.05f;
        for (int s = 1; s < 4; s++) { // shops on three sides, on two floors
            const float half = s & 1 ? Z : X, o = s & 1 ? X : Z;
            const vec3 t = fromSide(s, 1, 0, 0), in = -fromSide(s, 0, 0, 1);
            const int n = s & 1 ? 6 : 9;
            auto box = [&](float x0, float x1, float h0, float h1, float o0, float o1, vec3 col) { brick(m, fromSide(s, (x0 + x1) * .5f, (h0 + h1) * .5f, (o0 + o1) * .5f), t * ((x1 - x0) * .5f), UP * ((h1 - h0) * .5f), in * ((o1 - o0) * .5f), col); };
            box(-half, half, 0, H - .3f, o, o + .8f, A * .62f), box(-half, half, 3.55f, 3.85f, o - 3, o, rim * .92f), box(-half, half, H - .35f, H + .12f, o - 1.4f, o + 3, rim);
            for (int f = 0; f < 2; f++) for (int i = 0; i < n; i++) {
                const float w = half / n, x = -half + (2 * i + 1) * w, b = f * 3.85f;
                const bool on = y.lit && S(i + f * 20, s + 5) < .8f;
                m.glow = on;
                m.quad(fromSide(s, x - w * .86f, b + .25f, o - .04f), fromSide(s, x + w * .86f, b + .25f, o - .04f), fromSide(s, x + w * .86f, b + 2.55f, o - .04f), fromSide(s, x - w * .86f, b + 2.55f, o - .04f), on ? mix(GLOWARM, hue(S(i, s + f * 9)), .22f) * r(.7f, .95f) : glass, in);
                m.quad(fromSide(s, x - w * .7f, b + 2.75f, o - .06f), fromSide(s, x + w * .7f, b + 2.75f, o - .06f), fromSide(s, x + w * .7f, b + 3.25f, o - .06f), fromSide(s, x - w * .7f, b + 3.25f, o - .06f), on ? hue(S(i + 7, s + f * 9)) : STEEL, in);
                m.glow = false;
                if (y.fine) for (int k = -1; k <= 1; k++) box(x + k * w * .43f - .04f, x + k * w * .43f + .04f, b + .2f, b + 2.6f, o - .14f, o - .04f, INKY);
                bar(m, fromSide(s, x - w, b, o - 2.7f), fromSide(s, x - w, b + (f ? 3.8f : 3.6f), o - 2.7f), .20f, y.n(8, 4), rim);
            }
            for (int k = 0; k < y.n(n * 2, 0); k++) { const float w = half / n; const vec3 a = fromSide(s, -half + k * w, 3.85f, o - 2.95f), b = fromSide(s, -half + (k + 1) * w, 3.85f, o - 2.95f); bar(m, a, a + UP * 1.05f, .035f, 3, STEEL), bar(m, a + UP * 1.05f, b + UP * 1.05f, .04f, 4, STEEL * 1.3f); }
        }
        const int steps = y.n(26, 8);
        for (int i = 0; i < steps; i++) slab(y, -X, X * .42f, 0, H * (1 - i / (float)steps), -Z + i * 13.0f / steps, -Z + (i + 1) * 13.0f / steps, rim * (.88f + .08f * (i & 1))); // wide stairs, where everybody sits
        for (int i = 0; i < 3; i++) slab(y, -X * .72f + i * X * .36f, -X * .72f + i * X * .36f + .1f, H * .06f, H * .06f + .1f, -Z, -Z + .1f, STEEL);
        for (int k = 0; k < 2; k++) { // and two that move
            const float x = X * .60f + k * X * .22f;
            const vec3 a = V(x, .5f, -Z + 13.6f), b = V(x, H + .1f, -Z + .4f), l = b - a, u = norm(cross(l, EX)) * (cross(l, EX).y < 0 ? -1.0f : 1.0f);
            brick(m, (a + b) * .5f - u * .55f, l * .5f, u * .5f, EX * .85f, STEEL * .7f);
            for (int g = -1; g <= 1; g += 2) brick(m, (a + b) * .5f + EX * (g * .78f) + u * .45f, l * .5f, u * .5f, EX * .05f, glass * 1.4f), hose(m, { a + EX * (g * .78f) + u * .98f, b + EX * (g * .78f) + u * .98f }, { .08f }, y.n(6, 3), INKY);
            for (int i = 0; i < y.n(24, 0); i++) { const vec3 p = mix(a, b, (i + .5f) / 24); slab(y, x - .68f, x + .68f, p.y - .25f, p.y + .06f, p.z - .24f, p.z + .24f, INKY * (i & 1 ? 2.6f : 3.6f)); }
        }
        slab(y, X * .42f, X * .50f, 0, H, -Z, -Z + 13, rim * .8f), slab(y, -X - 3, X + 3, H - .35f, H + .12f, -Z - 3, -Z, rim), slab(y, X * .50f, X, 0, H - .3f, -Z - .4f, -Z, A * .62f);
        turned(m, V(0, 0, 3.5f), UP, { { 0, 5, rim }, { .5f, 5, rim }, { .5f, 4.5f, rim }, { .32f, 4.5f, C }, { .32f, 0, C } }, y.n(40, 12));
        for (int i = 0; i < y.n(12, 5); i++) { const float a = 2 * PI * i / y.n(12, 5); const vec3 p = V(cosf(a) * 3.4f, .3f, 3.5f + sinf(a) * 3.4f); hose(m, { p, p + V(-cosf(a) * .7f, 1.5f, -sinf(a) * .7f), p + V(-cosf(a) * 1.7f, 1.8f, -sinf(a) * 1.7f), p + V(-cosf(a) * 2.6f, .1f, -sinf(a) * 2.6f) }, { .05f, .07f, .09f, .13f }, y.n(6, 3), V(.86f, .94f, .96f)); }
        for (int k = 0; k < 4; k++) { const vec3 p = V((k & 1 ? 1 : -1) * X * .56f, 0, k & 2 ? 10.0f : 1.5f); slab(y, p.x - 1.6f, p.x + 1.6f, 0, .6f, p.z - 1.6f, p.z + 1.6f, rim), slab(y, p.x - 1.4f, p.x + 1.4f, .55f, .64f, p.z - 1.4f, p.z + 1.4f, GREEN); bar(m, p, p + UP * 4, .15f, y.n(7, 4), WOOD), leaves(y, p + UP * 5.2f, 2.2f, 170, GREEN * .8f, GREEN * 1.6f, sd + k); }
        for (int k = 0; k < y.n(7, 3); k++) { const vec3 p = V(-X * .32f + k * X * .115f, 0, 12.0f + (k & 1)); turned(m, p, UP, { { 0, .3f, STEEL }, { .04f, .05f, STEEL }, { .72f, .05f, STEEL }, { .74f, .5f, WHITISH }, { .78f, .5f, WHITISH }, { .78f, 0, WHITISH } }, y.n(12, 5)), bar(m, p, p + UP * 2.4f, .03f, 3, STEEL), turned(m, p + UP * 2.0f, UP, { { 0, 1.2f, hue(S(k, 80)) }, { .5f, 0, hue(S(k, 80)) } }, 8); for (int j = 0; j < y.n(3, 0); j++) { const vec3 c = p + round_(j * 2.1f + k) * .85f; slab(y, c.x - .2f, c.x + .2f, .42f, .47f, c.z - .2f, c.z + .2f, INKY * 3), slab(y, c.x - .2f, c.x + .2f, 0, .42f, c.z - .02f, c.z + .02f, INKY * 3); } }
        for (int s = 1; s < 4; s++) { const float half = s & 1 ? Z : X, o = s & 1 ? X : Z; const vec3 t = fromSide(s, 1, 0, 0), q = fromSide(s, 0, 0, 1); for (int k = 0; k < y.n(12, 4); k++) brick(m, fromSide(s, lerpf(-half, half, (k + .5f) / y.n(12, 4)), H + .65f, o - 1.3f), t * (half / y.n(12, 4) * .94f), UP * .5f, q * .03f, glass * 1.8f); }
        for (int g = -1; g <= 1; g += 2) m.quad(V(g * (X + 1), 0, -Z - 1), V(g * (X + 1), 0, Z + 1), V(g * (X + 1), H, Z + 1), V(g * (X + 1), H, -Z - 1), A * .4f, EX * (float)g), m.quad(V(-X - 1, 0, g * (Z + 1)), V(X + 1, 0, g * (Z + 1)), V(X + 1, H, g * (Z + 1)), V(-X - 1, H, g * (Z + 1)), A * .4f, EZ * (float)g);
    } else if (what == WN_SLUICE) { // lets the fields have some of the river
        const int n = tmax(1, tmin(many, 6));
        const float w = 5.4f * W, X = n * w * .5f, H = 7;
        for (int i = 0; i <= n; i++) { const float x = -X + i * w; slab(y, x - .8f, x + .8f, 0, H, -4.6f, 4.6f, A * r(.94f, 1.03f)); for (int g = -1; g <= 1; g += 2) turned(m, V(x, 0, g * 4.6f), UP, { { 0, .8f, A * .7f }, { H, .8f, A }, { H, 0, A } }, y.n(12, 5)); }
        slab(y, -X - 6, X + 6, H, H + .6f, -3.2f, 3.4f, B), slab(y, -X - 6, -X - .8f, 0, H, -2.6f, 2.8f, A * .9f), slab(y, X + .8f, X + 6, 0, H, -2.6f, 2.8f, A * .9f);
        for (int i = 0; i < n; i++) {
            const float x0 = -X + i * w + .8f, x1 = x0 + w - 1.6f, lift = y.lit ? 1.3f + (i & 1) : .1f;
            slab(y, x0, x1, 0, .4f, -4.6f, 4.6f, A * .6f), slab(y, x0, x1, lift, lift + 4.6f, -1.7f, -1.45f, C);
            for (int k = 0; k < 4; k++) slab(y, x0, x1, lift + .25f + k * 1.3f, lift + .5f + k * 1.3f, -1.95f, -1.7f, C * .8f);
            for (float x : { x0 + .5f, x1 - .5f }) bar(m, V(x, lift + 4.4f, -1.6f), V(x, H + 1.9f, -1.6f), .07f, y.n(6, 3), STEEL);
            if (y.lit) net(m, y.n(10, 3), y.n(6, 2), false, UP - EZ, [&](float u, float t) { return V(lerpf(x0, x1, u), lerpf(1.4f, .5f, powf(t, 1.6f)) + .14f * sinf(u * 40 + t * 9) * t, lerpf(-1.4f, -5.6f, t)); }, [&](float u, float t, vec3, vec3) { return mix(V(.44f, .62f, .62f), V(.95f, .98f, .98f), clampf(t * .8f + .3f * sinf(u * 31), 0, 1)); });
            turned(m, V((x0 + x1) * .5f, H + 1.7f, -2.0f), -EZ, { { 0, .15f, INKY }, { .25f, .15f, INKY }, { .25f, .62f, V(.70f, .16f, .10f) }, { .35f, .62f, V(.70f, .16f, .10f) }, { .35f, .50f, V(.70f, .16f, .10f) }, { .25f, .50f, V(.55f, .12f, .08f) } }, y.n(18, 7));
        }
        slab(y, -X, X, H + .6f, H + 4, -1.2f, 2.8f, B * .95f), gableRoof(y, -X, X, -1.2f, 2.8f, H + 4, 1.9f, mix(C, V(.35f, .16f, .10f), .6f), B * .95f); // the house over it
        for (int g = -1; g <= 1; g += 2) panes(y, V(-X + .5f, H + 1.7f, g < 0 ? -1.2f : 2.8f), EX * (2 * X - 1), UP * 1.4f, EZ * (float)g, tmax(3, n * 2), 1, V(.15f, .19f, .22f), .8f), guard(y, { V(-X - 6, H + .6f, g * 3.1f), V(-X, H + .6f, g * 3.1f), V(0, H + .6f, g * 3.1f), V(X, H + .6f, g * 3.1f), V(X + 6, H + .6f, g * 3.1f) }, 1.1f, STEEL * .8f);
    } else if (what == WN_PAVILION) { // for looking at the lake, and for being looked at
        const int f = tmax(1, tmin(many, 5));
        float b = 1.35f, w = 3.8f * W;
        for (int k = 0; k < 3; k++) slope4(m, w + 2.6f - k * .45f, k * .45f, (k + 1) * .45f, .04f, B * (.84f + .07f * k));
        for (int s = 0; s < 4; s++) for (int i = 0; i < 4; i++) { const vec3 p = fromSide(s, 0, 0, w + 2.6f + i * .34f); brick(m, V(p.x, .17f * (4 - i), p.z), fromSide(s, 1.25f, 0, 0), UP * (.17f * (4 - i)), fromSide(s, 0, 0, .2f), B * (.80f + .05f * (i & 1))); }
        for (int k = 0; k < f; k++) {
            const float H = k ? 2.5f : 3.6f, half = w + .55f;
            if (k) slab(y, -w - .9f, w + .9f, b - .16f, b, -w - .9f, w + .9f, WOOD);
            slab(y, -w * .62f, w * .62f, b, b + H, -w * .62f, w * .62f, V(.80f, .74f, .62f));
            for (int s = 0; s < 4; s++) {
                const vec3 o = fromSide(s, 0, 0, 1), t = fromSide(s, 1, 0, 0);
                panes(y, fromSide(s, -w * .52f, b + .5f, w * .62f), t * (w * 1.04f), UP * (H - 1.1f), o, 5, 1, V(.16f, .11f, .09f), .9f);
                for (int i = 0; i < 4; i++) { const float x = lerpf(-half, half, i / 3.0f); bar(m, fromSide(s, x, b, half), fromSide(s, x, b + H, half), .17f, y.n(10, 4), A); if (i == 3) continue; const float x1 = lerpf(-half, half, (i + 1) / 3.0f); brick(m, fromSide(s, (x + x1) * .5f, b + H - .22f, half), t * ((x1 - x) * .5f), UP * .2f, o * .10f, C * .4f + V(.05f, .16f, .20f)); if (i == 1) continue; brick(m, fromSide(s, (x + x1) * .5f, b + .85f, half), t * ((x1 - x) * .5f), UP * .05f, o * .06f, A); for (int j = 1; j < y.n(7, 0); j++) brick(m, fromSide(s, lerpf(x, x1, j / 7.0f), b + .42f, half), t * .025f, UP * .42f, o * .025f, A * .9f); }
                glim(y, fromSide(s, half * .9f, b + H - .75f, half * .9f + .3f), .22f, V(1, .38f, .16f));
            }
            sweptRoof(y, V(0, b + H, 0), half + 1.7f, half + 1.7f, k == f - 1 ? w * .95f : 1.5f, C);
            if (k == f - 1) turned(m, V(0, b + H + w * .95f - .1f, 0), UP, { { 0, .34f, GOLD_ }, { .3f, .40f, GOLD_ }, { .5f, .18f, GOLD_ }, { .8f, .32f, GOLD_ }, { 1.15f, .26f, GOLD_ }, { 1.35f, .07f, GOLD_ }, { 2.1f, 0, GOLD_ } }, y.n(14, 6));
            b += H + 1.0f, w *= .78f;
        }
    } else if (what == WN_ADOBE) { // the street of whoever built all that
        const int n = tmax(1, tmin(many, 9));
        for (int i = 0; i < n; i++) {
            const int gx = n < 3 ? i : i % 3 - 1, gz = n < 3 ? 0 : i / 3 - (n - 1) / 6;
            const float w = lerpf(2.1f, 2.9f, S(i, 1)) * W, d = lerpf(2.0f, 2.8f, S(i, 2)), x = gx * 5.7f * W + r(-.3f, .3f), z = gz * 6.4f + r(-.6f, .6f);
            const int floors = S(i, 3) > .62f ? 2 : 1;
            float b = -.4f, hw = w, hd = d, zc = z;
            for (int f = 0; f < floors; f++) {
                const float t = (f ? b + 2.7f : 3.0f + .5f * S(i, 4)), wall = .28f;
                const vec3 c = mix(A, B, S(i, 5 + f)) * r(.92f, 1.05f);
                slab(y, x - hw, x + hw, b, t, zc - hd, zc + hd, c);
                for (int g = -1; g <= 1; g += 2) slab(y, x + g * hw - (g > 0 ? wall : 0), x + g * hw + (g > 0 ? 0 : wall), t, t + .55f, zc - hd, zc + hd, c * 1.04f), slab(y, x - hw + wall, x + hw - wall, t, t + .55f, zc + g * hd - (g > 0 ? wall : 0), zc + g * hd + (g > 0 ? 0 : wall), c * 1.04f);
                slab(y, x - hw + wall, x + hw - wall, t - .1f, t + .03f, zc - hd + wall, zc + hd - wall, c * .82f);
                const float front = zc - hd, floor_ = f ? b : 0, door = x + (S(i, 8 + f) - .5f) * hw * .7f;
                slab(y, door - .48f, door + .48f, floor_, floor_ + 2.0f, front - .03f, front + .1f, y.lit ? GLOWARM * .8f : DARK), slab(y, door - .75f, door + .75f, floor_ + 2.0f, floor_ + 2.2f, front - .12f, front + .1f, WOOD);
                for (int s = 0; s < 4; s++) { // small windows, against the heat
                    const float half = s & 1 ? hd : hw, out = s & 1 ? hw : hd, u = s ? (S(i * 4 + s, 12 + f) - .5f) * half : door - x > 0 ? half * .6f - half * 1.2f : half * .6f;
                    const vec3 p = V(x, 0, zc) + fromSide(s, u, floor_ + 1.65f, out);
                    brick(m, p, fromSide(s, .27f, 0, 0), UP * .32f, fromSide(s, 0, 0, .03f), DARK), brick(m, p + UP * .40f, fromSide(s, .42f, 0, 0), UP * .07f, fromSide(s, 0, 0, .08f), WOOD);
                }
                for (int k = 0; k < y.n(5, 0); k++) { const float bx = lerpf(x - hw + .5f, x + hw - .5f, k / 4.0f); bar(m, V(bx, t - .35f, front + .1f), V(bx, t - .35f, front - .45f), .08f, 6, WOOD); } // the beams of the roof look out
                b = t, hw *= .62f, zc += hd * .30f, hd *= .62f;
            }
            if (y.fine && S(i, 16) > .4f) { // up to the roof, where it is cool at night
                const float lx = x + w + .12f, top = 3.9f;
                for (int g = -1; g <= 1; g += 2) bar(m, V(lx + 1.0f, 0, z + g * .28f), V(lx, top, z + g * .28f), .05f, 5, WOOD);
                for (int k = 1; k < 9; k++) bar(m, V(lx + 1.0f - k / 9.0f, top * k / 9, z - .30f), V(lx + 1.0f - k / 9.0f, top * k / 9, z + .30f), .035f, 4, WOOD);
            }
            if (S(i, 17) > .5f) { // a cloth for shade
                const float s0 = z - d;
                m.quad(V(x - w * .9f, 2.75f, s0), V(x + w * .1f, 2.75f, s0), V(x + w * .1f, 2.2f, s0 - 1.9f), V(x - w * .9f, 2.2f, s0 - 1.9f), C, norm(V(0, 1, -.3f))), m.quad(V(x - w * .9f, 2.74f, s0), V(x + w * .1f, 2.74f, s0), V(x + w * .1f, 2.19f, s0 - 1.9f), V(x - w * .9f, 2.19f, s0 - 1.9f), C * .6f, norm(V(0, -1, .3f)));
                for (int g = 0; g < 2; g++) bar(m, V(x - w * .9f + g * w, 0, s0 - 1.9f), V(x - w * .9f + g * w, 2.25f, s0 - 1.9f), .05f, 5, WOOD);
            }
            for (int k = 0; k < y.n(3, 0); k++) turned(m, V(x + w * .6f + k * .5f - .5f, 0, z - d - .45f - .2f * (k & 1)), UP, { { 0, .12f, B * .8f }, { .28f, .24f, B * .9f }, { .5f, .11f, B * .85f }, { .58f, .15f, B * .9f }, { .5f, 0, DARK } }, 9);
        }
    } else { // WN_MOONBRIDGE: with the water it makes a circle
        const float L = 8, w = 1.5f * W, rise = 3.7f;
        auto at = [&](float u, float z, float up) { const float k = u * 2 - 1; return V(k * L, .2f + rise * powf(tmax(0.0f, cosf(k * PI * .5f)), .85f) + up, z); };
        auto low = [&](float u) { const float k = u * 2 - 1, c = 1 - powf(fabsf(k) / .74f, 2); return c > 0 ? tmax(0.0f, (rise - .35f) * sqrtf(c)) : 0; };
        const int n = y.n(44, 14);
        for (int i = 0; i < n; i++) {
            const float a = i / (float)n, b = (i + 1) / (float)n, h = tmax(at(a, 0, 0).y, at(b, 0, 0).y);
            slab(y, at(a, 0, 0).x, at(b, 0, 0).x, tmax(0.0f, tmin(at(a, 0, 0).y, at(b, 0, 0).y) - .3f), h, .05f - w, w - .05f, B * (.86f + .10f * (i & 1))); // steps
            for (int g = -1; g <= 1; g += 2) m.quad(V(at(a, 0, 0).x, low(a), g * w), V(at(b, 0, 0).x, low(b), g * w), at(b, g * w, -.05f), at(a, g * w, -.05f), y.lit ? A : B * .92f, EZ * (float)g);
            m.quad(V(at(a, 0, 0).x, low(a), -w), V(at(b, 0, 0).x, low(b), -w), V(at(b, 0, 0).x, low(b), w), V(at(a, 0, 0).x, low(a), w), B * .5f, V((a + b - 1) * -.6f, -1, 0));
        }
        const int p = y.n(11, 5);
        for (int g = -1; g <= 1; g += 2) {
            std::vector<vec3> top, mid;
            for (int i = 0; i <= y.n(28, 10); i++) top.push_back(at(i / (float)y.n(28, 10), g * w, 1.12f)), mid.push_back(at(i / (float)y.n(28, 10), g * w, .55f));
            hose(m, top, { .085f }, y.n(8, 4), A), hose(m, mid, { .05f }, y.n(6, 3), A);
            for (int i = 0; i < p; i++) { const float u = i / (p - 1.0f); bar(m, at(u, g * w, -.1f), at(u, g * w, 1.4f), .11f, y.n(8, 4), A), turned(m, at(u, g * w, 1.35f), UP, { { 0, .13f, y.lit ? GOLD_ : A }, { .12f, .15f, y.lit ? GOLD_ : A }, { .3f, 0, y.lit ? GOLD_ : A } }, y.n(8, 4)); }
        }
    }
}
