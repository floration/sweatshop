// growtunnel.h - tunnels: the portal, stone by stone or cast in panels, and the lined bore behind it with the light in there worked out.
// Included by growgreat.h, inside the same namespace. Made in meters, looking toward -z. The road is at 0 and the mountain starts at z = 0.
#pragma once

// ---- tools
static std::vector<vec3> cutAway(const std::vector<vec3>& p, vec3 n, float d) { // only what is further along n than d
    std::vector<vec3> o;
    for (size_t i = 0; i < p.size(); i++) {
        const vec3 a = p[i], b = p[(i + 1) % p.size()];
        const float x = dot(n, a) - d, w = dot(n, b) - d;
        if (x >= 0) o.push_back(a);
        if ((x > 0 && w < 0) || (x < 0 && w > 0)) o.push_back(mix(a, b, x / (x - w)));
    }
    return o;
}
static std::vector<vec3> oblong(float x0, float x1, float y0, float y1) { return { V(x0, y0, 0), V(x1, y0, 0), V(x1, y1, 0), V(x0, y1, 0) }; }
// One stone of a wall: p is its outline on the wall, which starts at o and goes along X and up. swell: how far its rough face stands out
static void ashlar(Yard& y, vec3 o, vec3 X, vec3 out, const std::vector<vec3>& p, float joint, float bevel, float deep, float swell, vec3 col) {
    if (p.size() < 3) return;
    vec3 lo = p[0], hi = p[0], mid = V(0, 0, 0);
    for (vec3 q : p) lo = V(tmin(lo.x, q.x), tmin(lo.y, q.y), 0), hi = V(tmax(hi.x, q.x), tmax(hi.y, q.y), 0), mid += q * (1.0f / p.size());
    const vec3 c = (lo + hi) * .5f, h = (hi - lo) * .5f;
    if (h.x < .07f || h.y < .07f) return;
    auto at = [&](vec3 q, float by, float d) { return o + X * (c.x + (q.x - c.x) * tmax(.1f, 1 - by / h.x)) + UP * (c.y + (q.y - c.y) * tmax(.1f, 1 - by / h.y)) + out * d; };
    const vec3 top = at(mid + V(h.x * y.r(-.3f, .3f), h.y * y.r(-.3f, .3f), 0), 0, deep + swell * y.r(.4f, 1.2f));
    const size_t n = p.size();
    for (size_t i = 0; i < n; i++) {
        const vec3 a = p[i], b = p[(i + 1) % n], f0 = at(a, joint * .5f + bevel, deep), f1 = at(b, joint * .5f + bevel, deep);
        y.m.quad(at(a, joint * .5f, 0), at(b, joint * .5f, 0), f1, f0, col * .82f, out * .4f + (at((a + b) * .5f, 0, 0) - at(mid, 0, 0)));
        if (swell > 0) y.m.tri(f0, f1, top, col * y.r(.93f, 1.05f), out);
        else if (i && i + 1 < n) y.m.tri(at(p[0], joint * .5f + bevel, deep), f0, f1, col, out);
    }
}
static vec3 boreAt(float cx, float R, float spring, int i, int jamb, int arc, float z) { // the line of a tunnel's wall: up one side, over and down the other
    if (i <= jamb) return V(cx - R, spring * i / jamb, z);
    if (i >= jamb + arc) return V(cx + R, spring * (2 * jamb + arc - i) / jamb, z);
    const float a = PI * (1 - (i - jamb) / (float)arc);
    return V(cx + R * cosf(a), spring + R * sinf(a), z);
}
// The bore from z0 on, L long, with a lamp on both sides every 5 m. d0, d1: how far it still is to daylight from its two ends.
// With lights on, what light gets where is part of its colors: neither sun nor sky comes in here.
static void bored(Yard& y, float cx, float half, float spring, float z0, float L, bool stone, bool rail, float d0, float d1, u32 sd) {
    Mold& m = y.m;
    const float R = half + .1f, road = 3.5f;
    const int jamb = y.n(2, 1), arc = y.n(20, 7), nu = 2 * jamb + arc, lamps = tmax(1, (int)(L / 5 + .5f)), nv = y.n(lamps * 4, lamps);
    const vec3 warm = stone ? V(1, .74f, .42f) : V(1, .93f, .80f);
    auto lampAt = [&](int k, int g) { return V(cx + g * R * .60f, spring + R * .74f, z0 + 2.5f + k * 5); };
    auto daylight = [&](float z) { return clampf(expf(-tmax(0.0f, d0 + z - z0) / 6) + expf(-tmax(0.0f, d1 + z0 + L - z) / 6), 0, 1); };
    auto seen = [&](vec3 p, vec3 n, vec3 own) { // what is left of a color in this light
        const float day = daylight(p.z);
        if (!y.lit) return own * (.12f + .88f * day);
        vec3 e = V(.10f, .095f, .09f);
        const int j = (int)floorf((p.z - z0) / 5);
        for (int k = j - 1; k <= j + 1; k++)
            for (int g = -1; g <= 1; g += 2) {
                const vec3 to = lampAt(k, g) - p;
                const float d2 = dot(to, to);
                e += warm * (3.4f * (.22f + .78f * tmax(0.0f, dot(n, to) / sqrtf(d2 + .01f))) / (d2 + .9f));
            }
        return V(own.x * (.72f * day + e.x / (1 + .7f * e.x)), own.y * (.77f * day + e.y / (1 + .7f * e.y)), own.z * (.84f * day + e.z / (1 + .7f * e.z)));
    };
    const vec3 wall = stone ? mix(V(.50f, .45f, .39f), y.A, .5f) : V(.58f, .58f, .57f), tile = V(.86f, .87f, .84f);
    auto own = [&](int i, vec3 p) {
        const float n = patch(p, .55f, sd), wet = smooth(.62f, .86f, patch(V(p.x * 3, 0, p.z * 2.1f), .5f, sd + 7)); // water finds its way in somewhere
        const bool low = i <= jamb || i >= jamb + arc;
        vec3 c = !stone && low ? tile * (.90f + .10f * n) : wall * (stone ? .72f + .42f * n : .88f + .16f * n);
        c = c * (1 - .42f * smooth(spring + R * .55f, spring + R, p.y)); // soot under the crown
        c = c * (1 - (!stone ? .16f : low ? .3f : .42f) * wet);
        return p.y < .6f ? c * .62f : c;
    };
    m.glow = y.lit;
    if (stone && y.fine) // block by block, each a little different
        for (int i = 0; i < nu; i++)
            for (int j = -(i & 1); j < nv; j++) {
                const float g = L / nv, a = z0 + g * tmax(0.0f, j + (i & 1) * .5f), b = z0 + g * tmin((float)nv, j + 1 + (i & 1) * .5f);
                const vec3 p[4] = { boreAt(cx, R, spring, i, jamb, arc, a), boreAt(cx, R, spring, i + 1, jamb, arc, a), boreAt(cx, R, spring, i + 1, jamb, arc, b), boreAt(cx, R, spring, i, jamb, arc, b) };
                vec3 c = own(i < nu / 2 ? i : i + 1, (p[0] + p[2]) * .5f) * lerpf(.74f, 1.16f, spot(i, j, 61, sd)), n[4], k[4];
                if (spot(i, j, 62, sd) < .12f) c = mix(c, V(.30f, .22f, .15f), .5f);
                for (int q = 0; q < 4; q++) n[q] = p[q].y < spring - .01f ? EX * (p[q].x < cx ? 1.0f : -1.0f) : norm(V(cx, spring, p[q].z) - p[q]), k[q] = seen(p[q], n[q], c);
                for (int t = 0; t < 2; t++) { const vec3 pp[3] = { p[0], p[1 + t], p[2 + t] }, nn[3] = { n[0], n[1 + t], n[2 + t] }, kk[3] = { k[0], k[1 + t], k[2 + t] }; soft(m, pp, nn, kk); }
            }
    else net(m, nu, nv, false, -UP, [&](float u, float t) { return boreAt(cx, R, spring, (int)(u * nu + .5f), jamb, arc, z0 + L * t); }, [&](float u, float, vec3 p, vec3 n) { return seen(p, n, own((int)(u * nu + .5f), p)); });
    for (int k = 0; k < y.n(lamps, 0); k++) { // a rib of stone, or the joint between two rings
        const float z = z0 + (k + 1) * 5 - (k + 1 == lamps ? .2f : 0), w = stone ? .26f : .035f, in = stone ? .13f : .012f;
        const float side[4][2] = { { 0, -w }, { in, -w }, { in, w }, { 0, w } };
        net(m, nu, stone ? 3 : 1, false, -UP, [&](float u, float t) { const float* s = side[stone ? (int)(t * 3 + .5f) : t > .5f ? 2 : 1]; return boreAt(cx, R - s[0], spring, (int)(u * nu + .5f), jamb, arc, z + s[1]); }, [&](float u, float, vec3 p, vec3 n) { return seen(p, n, stone ? own((int)(u * nu + .5f), p) * 1.2f : wall * .34f); });
    }
    if (rail) { // the track lies there already, only what is beside it is needed
        for (int g = -1; g <= 1; g += 2)
            net(m, 2, nv, false, UP, [&](float u, float t) { return V(cx + g * lerpf(1.5f, R, u), .06f, z0 + L * t); }, [&](float, float, vec3 p, vec3 n) { return seen(p, n, V(.34f, .31f, .28f) * (.7f + .5f * patch(p, 1.4f, sd + 3))); });
    } else {
        auto top = [&](float o) { return .095f + .126f * (1 - o * o / (road * road)); }; // just over a road 7 m wide
        net(m, y.n(8, 4), nv, false, UP, [&](float u, float t) { const float o = lerpf(-road, road, u); return V(cx + o, top(o) + (y.fine ? 0 : .03f), z0 + L * t); }, [&](float, float, vec3 p, vec3 n) { return seen(p, n, V(.25f, .25f, .26f) * (.80f + .28f * patch(p, .8f, sd + 5))); });
        for (int g = -1; g <= 1; g += 2) {
            net(m, 2, nv, false, UP, [&](float u, float t) { return V(cx + g * lerpf(road, R, u), top(road) + (y.fine ? 0 : .03f), z0 + L * t); }, [&](float, float, vec3 p, vec3 n) { return seen(p, n, V(.25f, .25f, .26f) * (.80f + .28f * patch(p, .8f, sd + 5))); }); // paved as far as the walls
            for (int k = 0; k < y.n(lamps * 2, 0); k++) { // a line along the edge
                const float a = z0 + k * 2.5f, o = road - .25f;
                m.quad(V(cx + g * (o - .06f), top(o) + .015f, a), V(cx + g * (o + .06f), top(o) + .015f, a), V(cx + g * (o + .06f), top(o) + .015f, a + 2.5f), V(cx + g * (o - .06f), top(o) + .015f, a + 2.5f), seen(V(cx + g * o, 0, a + 1.25f), UP, V(.80f, .79f, .74f)), UP);
            }
        }
        for (float z = z0 + 1; z + 2 < z0 + L && y.fine; z += 6)
            for (int k = 0; k < 2; k++) m.quad(V(cx - .06f, top(0) + .015f, z + k), V(cx + .06f, top(0) + .015f, z + k), V(cx + .06f, top(0) + .015f, z + k + 1), V(cx - .06f, top(0) + .015f, z + k + 1), seen(V(cx, .1f, z + k + .5f), UP, V(.84f, .83f, .78f)), UP);
    }
    for (int g = -1; g <= 1; g += 2) {
        for (int k = 0; k < lamps; k++) {
            const vec3 p = lampAt(k, g), in = norm(V(cx, spring, p.z) - p), s = cross(in, EZ), q = p - in * .02f;
            m.glow = false;
            if (y.fine) brick(m, q, s * .20f, in * .07f, EZ * .75f, V(.10f, .10f, .11f)), bar(m, q + EZ * .5f, q + EZ * .5f - in * .4f, .025f, 3, V(.08f, .08f, .08f)), bar(m, q - EZ * .5f, q - EZ * .5f - in * .4f, .025f, 3, V(.08f, .08f, .08f));
            m.glow = y.lit;
            const vec3 f = q + in * .085f;
            m.quad(f - s * .15f - EZ * .68f, f + s * .15f - EZ * .68f, f + s * .15f + EZ * .68f, f - s * .15f + EZ * .68f, y.lit ? mix(warm, V(1, 1, 1), .35f) : STEEL, in);
        }
        for (int c = 0; c < y.n(3, 0); c++) { // cables on their way through
            const float a = .30f + c * .035f;
            const vec3 d = V(g * cosf(a), sinf(a), 0) * (R - .12f) + V(cx, spring, 0);
            for (int k = 0; k < lamps; k++) bar(m, d + EZ * (z0 + k * 5), d + EZ * (z0 + k * 5 + 5), .035f, 4, seen(d + EZ * (z0 + k * 5 + 2.5f), -EX * (float)g, V(.20f, .20f, .21f)));
        }
        for (int k = 0; k < y.n(lamps, 0); k++) { const float z = z0 + k * 5 + 1, a = .335f; const vec3 o = V(g * cosf(a), sinf(a), 0), p = o * (R - .08f) + V(cx, spring, z); brick(m, p, o * .10f, V(-o.y, o.x, 0) * .42f, EZ * .04f, seen(p, -EX * (float)g, V(.24f, .24f, .25f))); }
    }
    for (int k = 0; L > 50 && k < y.n((int)(L / 40), 0); k++) { // the way to the other side, should it burn
        const float z = z0 + 20 + k * 40, x = cx + R - .03f;
        m.quad(V(x, .10f, z - .55f), V(x, .10f, z + .55f), V(x, 2.45f, z + .55f), V(x, 2.45f, z - .55f), seen(V(x, 1.4f, z), -EX, V(.16f, .30f, .24f)), -EX);
        m.glow = y.lit;
        slab(y, x - .16f, x, 2.62f, 2.98f, z - .45f, z + .45f, V(.10f, .72f, .36f));
    }
    m.glow = false;
    const vec3 back = y.A * .45f; // the outside, only seen before it is in the ground
    for (int g = -1; g <= 1; g += 2) slab(y, cx + g * R, cx + g * (R + .4f), -.35f, 0, z0, z0 + L, back); // as deep in the ground as a portal, or their floors would not meet
    net(m, nu, 1, false, UP, [&](float u, float t) { return boreAt(cx, R + .4f, spring, (int)(u * nu + .5f), jamb, arc, z0 + L * t); }, [&](float, float, vec3, vec3) { return back; });
    for (int e = 0; e < 2; e++)
        for (int i = 0; i < nu; i++) { const float z = z0 + e * L; m.quad(boreAt(cx, R, spring, i, jamb, arc, z), boreAt(cx, R, spring, i + 1, jamb, arc, z), boreAt(cx, R + .4f, spring, i + 1, jamb, arc, z), boreAt(cx, R + .4f, spring, i, jamb, arc, z), back, EZ * (e ? 1.0f : -1.0f)); }
}

// ---- the way in. rough: cut stone, otherwise cast in concrete. Narrow ones are for a railway
static void portal(Yard& y, int t, float W, float rough, u32 sd) {
    Mold& m = y.m;
    Rng& r = y.r;
    const vec3 A = y.A, B = y.B, C = y.C, MOSS = V(.26f, .33f, .13f), front = -EZ;
    const bool stone = rough >= .5f, rail = W < .9f;
    const float half = 5.2f * W, spring = 2.6f, gap = 1.6f, ring = !stone ? .6f : t > 1 ? .78f : .95f, crown = spring + half, Hs = crown + 1.5f, H = Hs + 1.3f, X = t * (half + gap * .5f) + 2.2f, F = -1, low = -.35f;
    const vec3 bed = y.fine ? (stone ? mix(C, A, .25f) * .72f : A * .5f) : stone ? mix(A, B, .25f) * .84f : A * .95f;
    auto mid = [&](int i) { return (i - (t - 1) * .5f) * (2 * half + gap); };
    auto hew = [&](float x, float h, float top) { // what years did to a stone there
        vec3 c = mix(A, B, clampf(.15f + .7f * patch(V(x, h, 3), .35f, sd) + (stone ? r(-.25f, .25f) : 0), 0, 1)) * (stone ? r(.84f, 1.10f) : r(.96f, 1.03f));
        if (stone && r() < .14f) c = mix(c, r() < .5f ? V(.50f, .40f, .28f) : V(.38f, .40f, .42f), .4f);
        for (int i = 0; i < t; i++) { // smoke goes up from the mouth
            const float d = (x - mid(i)) / (half * .62f), k = h - crown;
            if (k > -1) c = c * (1 - (stone ? .50f : .16f) *expf(-d * d) * expf(-tmax(0.0f, k) * .45f));
        }
        c = c * (1 - .34f * smooth(1.6f, 0, top - h) * smooth(.40f, .75f, patch(V(x * 2.2f, h * .15f, 0), .8f, sd + 2))); // rain runs down from the ledge
        c = c * (.74f + .26f * smooth(0, 1.6f, h));
        return stone ? mix(c, MOSS * r(.8f, 1.15f), .62f * smooth(1.9f, 0, h) * smooth(.45f, .75f, patch(V(x, h, 9), .6f, sd + 3))) : c;
    };
    const float course = stone ? spring / 5 : 1.55f;
    auto foot = [&](int j) { return t > 1 ? .78f : j & 1 ? 1.02f : .68f; }; // the stones up its sides are long and short in turn
    auto stones = [&](float x0, float x1, float y0, float y1) {
        const int rows = (int)ceilf((y1 - y0) / course - .05f);
        for (int j = 0; j < rows; j++) {
            const float a = y0 + j * course, b = j == rows - 1 ? y1 : a + course, h = (a + b) * .5f;
            float x = x0;
            for (int k = 0; x < x1 - .01f; k++) {
                float e = x + (stone ? r(.62f, 1.25f) * (k ? 1 : .75f) : 2.4f);
                if (x1 - e < (stone ? .5f : .9f)) e = x1;
                std::vector<vec3> p = oblong(x, e, a, b);
                const float c = (x + e) * .5f;
                for (int i = 0; i < t; i++) {
                    const float cx = mid(i), g = c > cx ? 1.0f : -1.0f;
                    if (b <= spring + .01f) p = cutAway(p, EX * g, cx * g + half + (stone ? foot(j) : ring));
                    else {
                        const vec3 o = V(cx, spring, 0), d = norm(V(c - cx, tmax(0.0f, h - spring), 0) + V(0, 1e-4f, 0));
                        p = cutAway(p, d, dot(d, o) + half + ring - .03f);
                    }
                }
                ashlar(y, V(0, 0, F), EX, front, p, stone ? .035f : .03f, stone ? .03f : .015f, j == 0 && stone ? .16f : stone ? r(.05f, .09f) : .05f, stone ? .06f : 0, hew(c, h, Hs));
                if (!stone && p.size() == 4 && e - x > 1.5f && b - a > 1 && len(p[0] - V(x, a, 0)) + len(p[2] - V(e, b, 0)) < .01f) // where the molds were held together
                    for (int k2 = 0; k2 < 4; k2++) { const vec3 q = V(k2 & 1 ? e - .45f : x + .45f, k2 & 2 ? b - .35f : a + .35f, F - .055f); m.quad(q + V(-.035f, -.035f, 0), q + V(.035f, -.035f, 0), q + V(.035f, .035f, 0), q + V(-.035f, .035f, 0), A * .42f, front); }
                x = e;
            }
        }
    };
    auto ledge = [&](float x0, float x1, float h, float high, float far_, float z1, vec3 col) { // stones that stick out, side by side
        const int n = y.n(tmax(1, (int)((x1 - x0) / 1.3f + .5f)), 1);
        for (int i = 0; i < n; i++) {
            const float a = lerpf(x0, x1, i / (float)n) + (i ? .008f : 0), b = lerpf(x0, x1, (i + 1) / (float)n) - (i + 1 < n ? .008f : 0), z = F - far_, k = high * .3f;
            const vec3 c = col * (y.fine ? r(.88f, 1.08f) : 1), g = mix(c, MOSS, y.fine && stone ? .55f * smooth(.45f, .7f, patch(V(a, h, 1), .9f, sd + 6)) : 0);
            m.quad(V(a, h, z), V(b, h, z), V(b, h + high - k, z), V(a, h + high - k, z), c, front), m.quad(V(a, h + high - k, z), V(b, h + high - k, z), V(b, h + high, z + k), V(a, h + high, z + k), c * 1.04f, front + UP);
            m.quad(V(a, h + high, z + k), V(b, h + high, z + k), V(b, h + high, z1), V(a, h + high, z1), g, UP), m.quad(V(a, h, z), V(b, h, z), V(b, h, z1), V(a, h, z1), c * .42f, -UP);
            for (int e = 0; e < 2; e++) if (e ? i + 1 == n : !i) m.quad(V(e ? b : a, h, z), V(e ? b : a, h, z1), V(e ? b : a, h + high, z1), V(e ? b : a, h + high - k, z), c * .9f, EX * (e ? 1.0f : -1.0f));
        }
    };
    auto pointed = [&](vec3 c, float w, float h, vec3 col) { for (int s = 0; s < 4; s++) m.tri(c + fromSide(s, -w, 0, w), c + fromSide(s, w, 0, w), c + UP * h, col * (.95f + .03f * s), fromSide(s, 0, .8f, 1)); };
    auto pier = [&](vec3 c, float hx, float hz, float top) { // it ends a wall
        slab(y, c.x - hx + .05f, c.x + hx - .05f, low, top, c.z - hz + .05f, c.z + hz - .05f, stone ? bed : A * .96f);
        const int rows = (int)(top / course + .5f);
        for (int s = 0; s < 4 && y.fine && stone; s++) {
            const float w = s & 1 ? hz : hx, d = s & 1 ? hx : hz;
            const vec3 o = c + fromSide(s, 0, 0, d - .05f), e = fromSide(s, 1, 0, 0), out = fromSide(s, 0, 0, 1);
            for (int j = 0; j < rows; j++) {
                const float a = j * top / rows, b = (j + 1) * top / rows, cut = (j + s) & 1 || w < .5f ? w : w * r(-.15f, .15f);
                ashlar(y, V(o.x, 0, o.z), e, out, oblong(-w, cut, a, b), .03f, .03f, .06f, .05f, hew(c.x, (a + b) * .5f, top) * 1.03f);
                if (cut < w) ashlar(y, V(o.x, 0, o.z), e, out, oblong(cut, w, a, b), .03f, .03f, .06f, .05f, hew(c.x + 1, (a + b) * .5f, top) * 1.03f);
            }
        }
        slab(y, c.x - hx - .06f, c.x + hx + .06f, top, top + .12f, c.z - hz - .06f, c.z + hz + .06f, B * .86f), slab(y, c.x - hx - .16f, c.x + hx + .16f, top + .12f, top + .32f, c.z - hz - .16f, c.z + hz + .16f, B * .96f);
        if (stone) pointed(V(c.x, top + .32f, c.z), tmin(hx, hz) + .08f, .42f, B * .92f);
    };

    // the wall
    for (int g = -1; g <= 1; g += 2) slab(y, g * t * (half + gap * .5f), g * X, low, H, F, 1, bed);
    for (int i = 0; i < t; i++) archWall(y, mid(i), mid(i) - half - gap * .5f, mid(i) + half + gap * .5f, low, H, half + (stone ? .07f : .03f), spring, F, 1, bed, bed * .5f);
    slab(y, -X, X, H - 1.6f, H - .2f, 1, 4.5f, V(.30f, .27f, .18f)); // earth behind it, so that no gap shows from above
    if (y.fine) stones(stone ? -X + 1.7f : -X, stone ? X - 1.7f : X, 0, Hs);
    for (int i = 0; i < t; i++) {
        const float cx = mid(i);
        if (stone && y.fine) {
            const int n = (int)(PI * (half + ring * .5f) / .80f) | 1;
            for (int k = 0; k < n; k++) { // wedges, and the last one on top holds them all
                const bool key = k == n / 2;
                const float a = PI * k / n, b = PI * (k + 1) / n, R1 = half + ring + (key ? .34f : 0), deep = key ? .30f : .17f;
                auto on = [&](float g, float R) { return V(cx + R * cosf(g), spring + R * sinf(g), 0); };
                const vec3 c = hew(on((a + b) * .5f, 0).x + (half + .4f) * cosf((a + b) * .5f), spring + (half + .4f) * sinf((a + b) * .5f), Hs + 3) * (key ? 1.12f : 1.10f);
                ashlar(y, V(0, 0, F), EX, front, { on(a, half), on(b, half), on(b, R1), on(a, R1) }, .02f, .03f, deep, key ? .02f : .035f, c);
                const vec3 p = on(a + .002f, half), q = on(b - .002f, half);
                for (int s = 0; s < 2; s++) { const float z0 = s ? -.1f : F - .14f, z1 = s ? 1.02f : -.12f; m.quad(p + EZ * z0, q + EZ * z0, q + EZ * z1, p + EZ * z1, c * (s ? .42f : .62f), V(cx, spring, 0) - (p + q) * .5f); }
            }
            for (int j = 0; j < 5; j++)
                for (int g = -1; g <= 1; g += 2) {
                    const float a = j * course, b = a + course, x = cx + g * half, e = x + g * foot(j);
                    const vec3 c = hew(e, (a + b) * .5f, Hs) * 1.08f;
                    ashlar(y, V(0, 0, F), EX, front, oblong(tmin(x, e), tmax(x, e), a, b), .02f, .03f, .17f, .035f, c);
                    for (int s = 0; s < 2; s++) { const float z0 = s ? -.1f : F - .14f, z1 = s ? 1.02f : -.12f; m.quad(V(x, a + .01f, z0), V(x, b - .01f, z0), V(x, b - .01f, z1), V(x, a + .01f, z1), c * (s ? .46f : .66f), EX * (float)-g); }
                }
        }
        if (stone && t == 1) { // a band round the wedges, down to where they start
            const float R0 = half + ring - .01f, band[4][2] = { { 0, 0 }, { .02f, -.27f }, { .19f, -.27f }, { .25f, 0 } };
            net(m, y.n(44, 12), 3, false, front, [&](float u, float k) { const float* s = band[(int)(k * 3 + .5f)]; const float a = PI * u; return V(cx + (R0 + s[0]) * cosf(a), spring + (R0 + s[0]) * sinf(a), F + s[1]); }, [&](float, float, vec3 p, vec3) { return B * (.80f + .24f * patch(p, 1.5f, sd + 8)); });
            for (int g = -1; g <= 1 && y.fine; g += 2) slab(y, cx + g * (R0 - .04f), cx + g * (R0 + .32f), spring - .26f, spring + .02f, F - .30f, F, B * .92f);
        }
        if (!stone || !y.fine) { // a round collar that sticks out of the wall
            const float lip = stone ? .17f : .85f, col[6][2] = { { 0, 1.02f }, { 0, F - lip + .08f }, { .08f, F - lip }, { ring - .08f, F - lip }, { ring, F - lip + .08f }, { ring, F } };
            const int jamb = y.n(2, 1), arc = y.n(36, 9), nu = 2 * jamb + arc;
            for (int s = 0; s < 5; s++) net(m, nu, 1, false, s == 0 ? -UP : s > 3 ? UP : front + (s == 1 ? -UP * .5f : V(0, 0, 0)), [&](float u, float k) { const float* q = col[s + (k > .5f)]; return boreAt(cx, half + q[0], spring, (int)(u * nu + .5f), jamb, arc, q[1]); }, [&](float, float, vec3 p, vec3) { return B * ((s == 0 ? lerpf(.40f, .75f, clampf(-p.z, 0, 1)) : 1.0f) * (.90f + .12f * patch(p, 1.2f, sd + 8)) * (p.y < .5f ? .75f : 1)); });
        }
        const float lip_ = F - (stone ? .17f : .85f), in = rail ? 1.5f : 0, tall = rail ? .06f : .035f; // what is in the mouth is paved too, and it narrows to the road in front of it
        const vec3 tar = rail ? V(.40f, .37f, .33f) : V(.315f, .32f, .335f);
        for (int g = -1; g <= 1; g += 2) {
            m.quad(V(cx + g * in, tall, lip_), V(cx + g * (half + .08f), tall, lip_), V(cx + g * (half + .08f), rail ? .06f : .095f, 1.03f), V(cx + g * in, rail ? .06f : .095f, 1.03f), tar, UP);
            m.quad(V(cx + g * in, tall, lip_), V(cx + g * half, tall, lip_), V(cx + g * (rail ? 1.7f : 3.4f), tall, -8), V(cx + g * in, tall, -8), tar, UP);
        }
        bored(y, cx, half, spring, 1, 15, stone, rail, 1, 1e6f, sd + i);
    }

    // over it
    const float x1 = stone ? X - 1.6f : X + .1f;
    if (stone) {
        for (int k = 0, n = y.n((int)(2 * x1 / .62f), 0); k < n; k++) { const float x = lerpf(-x1 + .3f, x1 - .3f, k / (n - 1.0f)); slab(y, x - .13f, x + .13f, Hs - .30f, Hs, F - .24f, F, B * r(.78f, .96f)); }
        ledge(-x1, x1, Hs, .26f, .36f, F + .1f, B);
        if (y.fine)
            for (int j = 0; j < 2; j++) {
                float x = -x1 + .1f;
                for (int k = 0; x < x1 - .11f; k++) { float e = x + r(.8f, 1.4f) * (k || j ? 1 : .6f); if (x1 - .1f - e < .5f) e = x1 - .1f; if (e < -1.7f || x > 1.7f) ashlar(y, V(0, 0, F), EX, front, oblong(x < -1.7f ? x : tmax(x, 1.7f), e, Hs + .26f + j * .52f, Hs + .78f + j * .52f), .03f, .03f, r(.04f, .08f), .05f, hew((x + e) * .5f, H - .5f + j * .3f, H)); else if (x < -1.7f) ashlar(y, V(0, 0, F), EX, front, oblong(x, -1.7f, Hs + .26f + j * .52f, Hs + .78f + j * .52f), .03f, .03f, .06f, .05f, hew(x, H - .5f, H)); x = e; }
            }
        slab(y, -1.7f, 1.7f, Hs + .26f, H, F - .16f, F, B * .98f); // for the year, but nobody can read it any more
        if (y.fine) slab(y, -1.45f, 1.45f, Hs + .42f, H - .16f, F - .19f, F - .15f, B * .72f), slab(y, -1.38f, 1.38f, Hs + .49f, H - .23f, F - .20f, F - .15f, B * .90f);
        ledge(-x1, x1, H, .24f, .24f, 1.2f, B * 1.02f);
        for (int g = -1; g <= 1; g += 2) {
            pier(V(g * (X - .85f), 0, -.45f), .85f, 1.2f, H + .25f);
            const vec3 p = V(g * (X - .85f), 4.5f, -1.72f); // a lantern on it
            if (y.fine) bar(m, p, p + V(0, .1f, -.55f), .03f, 5, V(.06f, .06f, .06f)), bar(m, p - UP * .4f, p + V(0, .06f, -.35f), .022f, 4, V(.06f, .06f, .06f)), turned(m, p + V(0, .02f, -.55f), -UP, { { -.10f, 0, V(.06f, .06f, .06f) }, { .02f, .17f, V(.07f, .07f, .07f) }, { .05f, .17f, V(.05f, .05f, .05f) } }, 8);
            m.glow = y.lit;
            turned(m, p + V(0, -.03f, -.55f), -UP, { { 0, .13f, V(1, .80f, .48f) }, { .26f, .08f, V(1, .72f, .38f) }, { .28f, 0, V(1, .72f, .38f) } }, y.n(8, 4));
            m.glow = false;
        }
    } else {
        ledge(-x1, x1, Hs + .3f, .5f, .34f, 1.2f, B);
        if (y.fine) {
            std::vector<vec3> rail_;
            for (int k = 0; k <= (int)(X / .8f); k++) rail_.push_back(V(lerpf(-X + .2f, X - .2f, k / (float)(int)(X / .8f)), H, F + .2f));
            guard(y, rail_, 1.0f, STEEL * .8f);
            for (int k = 0; k < 40; k++) { // what the rain washes out of it
                const float x = r(-X + .3f, X - .3f), w = r(.05f, .22f), h = r(.7f, 3.2f);
                bool ok = true;
                for (int i = 0; i < t; i++) ok = ok && (Hs + .3f - h > crown + ring + .2f || fabsf(x - mid(i)) > half + ring + .3f);
                const vec3 a = V(x - w, Hs + .3f, F - .062f), b = V(x + w, Hs + .3f, F - .062f), c = V(x, Hs + .3f - h, F - .062f), p[3] = { a, b, c }, n[3] = { front, front, front }, d[3] = { A * .62f, A * .62f, A * .96f };
                if (ok) soft(m, p, n, d);
            }
            for (int i = 0; i < t && !rail; i++) // which lane is open
                for (int g = -1; g <= 1; g += 2) {
                    const vec3 p = V(mid(i) + g * 1.75f, crown - 1.45f, -.6f);
                    slab(y, p.x - .45f, p.x + .45f, p.y - .45f, p.y + .45f, p.z - .12f, p.z + .12f, V(.04f, .04f, .045f)), bar(m, p + UP * .4f, V(p.x, spring + sqrtf(half * half - 1.75f * 1.75f), p.z), .035f, 4, STEEL * .5f);
                    m.glow = y.lit;
                    const vec3 f = p - EZ * .135f, on = V(.20f, 1, .35f);
                    m.quad(f + V(-.06f, -.05f, 0), f + V(.06f, -.05f, 0), f + V(.06f, .32f, 0), f + V(-.06f, .32f, 0), on, front), m.tri(f + V(-.24f, -.03f, 0), f + V(.24f, -.03f, 0), f + V(0, -.33f, 0), on, front);
                    m.glow = false;
                }
        }
    }

    // walls that hold back the hill on both sides, lower and lower
    for (int g = -1; g <= 1; g += 2) {
        const float L = 10, h0 = H - 1.0f, h1 = 2.2f, k = (h1 - h0) / L;
        const vec3 o = V(g * X, 0, -.9f), d = V(g * .6f, 0, -.8f), n = V(-g * .8f, 0, -.6f), e = o + d * L, b = n * -.95f, lo_ = UP * low;
        m.quad(o + lo_, e + lo_, e + UP * h1, o + UP * h0, bed, n), m.quad(o + b + lo_, e + b + lo_, e + b + UP * h1, o + b + UP * h0, bed * .95f, -n), m.quad(e + lo_, e + b + lo_, e + b + UP * h1, e + UP * h1, bed, d);
        const int rows = y.n((int)(h0 / course + 1), 0);
        for (int j = 0; j < rows; j++)
            for (float x = 0, w; x < L - .01f; x = w) {
                w = x + (stone ? r(.62f, 1.25f) : 2.5f);
                if (L - w < .5f) w = L;
                const float h = (j + .5f) * course, top = h0 + k * (x + w) * .5f;
                if (h0 + k * x > j * course) ashlar(y, o, d, n, cutAway(oblong(x, w, j * course, (j + 1) * course), V(k, -1, 0), -h0), stone ? .035f : .03f, stone ? .03f : .015f, stone ? r(.05f, .09f) : .05f, stone ? .06f : 0, hew(g * (X + 3 + x * .5f), h, top));
            }
        const vec3 s = norm(d * L + UP * (h1 - h0)), u = norm(cross(s, n)) * (dot(cross(s, n), UP) < 0 ? -1.0f : 1.0f);
        const float len_ = sqrtf(L * L + (h1 - h0) * (h1 - h0));
        const int c = y.n(11, 1);
        for (int i = 0; i < c; i++) brick(m, o + UP * h0 + b * .5f + s * (len_ * (i + .5f) / c) + u * .10f, s * (len_ * .5f / c - (c > 1 ? .008f : 0)), u * .13f, n * .66f, B * (y.fine ? r(.86f, 1.06f) : .96f));
        pier(e + d * .45f + b * .5f, .68f, .68f, h1 + .45f);
    }

    if (stone && y.fine) // ivy, from above
        for (int k = 0; k < 26; k++) {
            const bool side = k < 17;
            float x = side ? -X + r(-.25f, 2.0f) : r(1.9f, X - 1.8f), h = side ? H + .5f : H + .2f;
            const float to = h - (side ? r(1.5f, 7.0f) : r(.5f, 1.5f));
            for (; h > to; h -= .085f) {
                x += r(-.05f, .05f);
                if (side) x = clampf(x, -X - .2f, -half - ring - .4f);
                const float z = side && x < -X + 1.75f ? (h > H + .2f ? -1.86f : -1.76f) : h > Hs + .3f ? F - .28f : h > Hs - .05f ? F - .40f : F - .16f;
                for (int q = 0; q < 2; q++) {
                    const vec3 c = V(x + r(-.16f, .16f), h + r(-.05f, .05f), z - r(0, .07f)), a = norm(V(r(-1, 1), r(-1, .2f), r(-.35f, .1f))) * r(.07f, .13f), b = norm(cross(a, V(r(-.5f, .5f), r(-.2f, .6f), -1))) * r(.05f, .09f);
                    m.quad(c - a, c + b, c + a, c - b, mix(V(.13f, .24f, .08f), V(.34f, .44f, .15f), r()) * r(.8f, 1.1f), front + UP * .4f);
                }
            }
        }
}
