// growmarvel.h - what no nature ever made: mountains that open like a flower, a tree of light, rivers that run through the air, gardens that
// float. Included by growdeep.h after growplay.h, inside its namespace. Made in meters round x = z = 0, and it stays there: rings of petals,
// the tree and the rivers can all be put down on one spot and fit into each other.
// Two surfaces of their own in shaders/mesh.frag, by the fourth number of a normal: FLOWS is running water, OPAL lets light through.
// Running water says where on it one is with its color: red across it, green how much foam, blue how wide, and the alpha how far along.
#pragma once

enum { K_MARVEL = 51 }; // its place among the kinds
enum { FLOWS = 20, FALLS = 24, OPAL = 40, LEAFY = 50, SHINES = 127 };
static const char* const MARVELS[] = { "ring of stone petals", "tree of light", "river in the air", "floating garden", "giant lotus", "seed of light", "waterfall", "meadow" };
enum { MV_PETALS, MV_TREE, MV_RIVER, MV_ISLE, MV_LOTUS, MV_SEED, MV_FALL, MV_TURF, MV_N };
enum { MV_WHAT, MV_SIZE, MV_MANY, MV_TALL, MV_OPEN, MV_WIDE, MV_ROUGH, MV_WATER };
static const Knob MARVEL[] = {
    { "what", 0, MV_N - 1, 1, 0, MARVELS },
    { "size, m", .3f, 600, .1f, 0, 0 },
    { "how many, how often round", 1, 16, 1, 0, 0 },
    { "height", .1f, 3, .01f, 0, 0 },
    { "opened", 0, 1.5f, .01f, 0, 0 },
    { "how wide", .2f, 2, .01f, 0, 0 },
    { "ruffled", 0, 1, .01f, 0, 0 },
    { "with water", 0, 1, 1, 0, NOYES },
};
static u8 by(float x) { return (u8)(clampf(x, 0, 1) * 255 + .5f); }
static void dress(Mold& m, size_t from, int code, const Dye& C) { // another surface and other colors for what was made since
    for (size_t i = from; i < m.v.size(); i++) {
        Vtx& t = m.v[i];
        const vec3 c = C(0, 0, V(t.p[0], t.p[1], t.p[2]), V(t.n[0], t.n[1], t.n[2]) * (1 / 127.0f));
        t.n[3] = (int8_t)code, t.c[0] = by(c.x), t.c[1] = by(c.y), t.c[2] = by(c.z), t.c[3] = 255;
    }
}
// Water that runs: P(u across, s along). L: how long it is, W: how wide at s, foam 0 to 1 at (u, s)
static void stream(Mold& m, int across, int each, float L, const Skin& P, const Fun<float(float)>& W, const Fun<float(float, float)>& foam) {
    const int turns = tmax(1, (int)(L / 24 + .5f)), rows = turns * each;
    const float e = .002f;
    auto put = [&](int i, int j, bool end) {
        const float u = i / (float)across, s = j / (float)rows;
        const vec3 p = P(u, s), n = norm(cross(P(tmin(1.0f, u + e), s) - P(tmax(0.0f, u - e), s), P(u, tmin(1.0f, s + e)) - P(u, tmax(0.0f, s - e))) + V(0, 1e-7f, 0));
        const float f = end ? 1 : (j % each) / (float)each;
        Vtx t = { { p.x, p.y, p.z }, { (int8_t)(n.x * 127), (int8_t)(n.y * 127), (int8_t)(n.z * 127), FLOWS }, { by(.25f + .4f * u), by(.72f + .28f * foam(u, s)), by(.7f + .3f * tmin(W(s) / 40, 1.0f)), (u8)(128 + 127 * f) } };
        m.v.push_back(t);
    };
    for (int j = 0; j < rows; j++)
        for (int i = 0; i < across; i++) {
            const bool end = (j + 1) % each == 0;
            put(i, j, false), put(i + 1, j, false), put(i + 1, j + 1, end);
            put(i, j, false), put(i + 1, j + 1, end), put(i, j + 1, end);
        }
}
struct BigPetal { // one of a ring: a0 which way, R where it starts, H how high, wide: half of it at its widest
    float a0, R, H, open, wide, rough, ph;
    bool cup = false; // out first and then up, like a lotus, instead of up and then out
    float halfAt(float v) const { return wide * lerpf(.50f, 1, sinf(PI * .5f * smooth(-.1f, .50f, v))) * (1 - powf(v, 2.5f)) * (1 - .3f * smooth(.55f, 1, v)); }
    vec3 at(float u, float v, float in = 0) const { // u -1 to 1 across, v 0 to 1 up to its tip. in: so far off its face, toward the middle
        const vec3 d = round_(a0), t = V(-d.z, 0, d.x);
    // ends in a point, which bends out last of all
        const float w = halfAt(v), e = v * 1.42f, u2 = u * u;
        const float ruffle = rough * wide * .12f * u2 * u2 * sinf(v * 15 + ph + u * 2.2f) * smooth(.1f, .5f, v), fold = rough * wide * (.045f * sinf(u * 9 + ph + v * 3) + .022f * sinf(u * 23 + ph * 2)) * smooth(0, .3f, v) * (1 - v * v);
        if (cup) {
            const float r = R + open * H * sinf(e) + in * .7f - wide * .25f * u2 * v, y = H * (1 - cosf(e)) * 1.15f + wide * .45f * u2 * (1 - .5f * v) - in * .5f;
            return d * r + t * (u * w) + UP * y;
        }
        const float r = R + open * H * (.6f * (1 - cosf(e)) + .15f * powf(v, 5)) - wide * .34f * u2 * (1 - .35f * v) + ruffle + fold - in + wide * .05f * expf(-u2 * 120) * smooth(0, .15f, v);
        const float y = H * sinf(e) * (1 - .06f * u2) + ruffle * .5f - .03f * H * smooth(.8f, 1, v) * open + in * open * .6f * v;
        return d * r + t * (u * w + rough * wide * .06f * sinf(v * 6 + ph)) + UP * y;
    }
};
static vec3 petalDye(float u, float v, vec3 A, vec3 B, vec3 C, u32 sd) { // deep below, pale at the rim, with fine veins that fan out
    const float edge = powf(fabsf(u), 3), vein = powf(.5f + .5f * cosf(u * (26 + 10 * v) + 3 * v), 10);
    vec3 c = v < .55f ? mix(A, B, smooth(0, .55f, v)) : mix(B, C, smooth(.55f, 1, v));
    c = mix(c, C, .55f * edge);
    c = mix(c, A * .8f, .30f * vein * (1 - .5f * v));
    const float lay = noise(V(u * 1.5f, v * 26, 3), sd), spots = noise(V(u * 6, v * 9, 7), sd + 3);
    return c * (.86f + .16f * lay + .12f * spots);
}
static void bigPetal(Mold& m, const BigPetal& p, int nu, int nv, vec3 A, vec3 B, vec3 C, u32 sd) {
    const float th = tmin(p.wide * .10f, p.H * .06f);
    size_t from = m.v.size();
    auto up = [](float v) { return 1 - powf(1 - v, 1.35f); }; // more rows toward the tip. Both faces have the same ones, so neither pokes through the other
    net(m, nu, nv, false, -round_(p.a0), [&](float u, float v) { return p.at(u * 2 - 1, up(v)); }, [&](float u, float v, vec3, vec3) { return petalDye(u * 2 - 1, up(v), A, B, C, sd); });
    net(m, nu, nv, false, round_(p.a0), [&](float u, float v) { const float x = u * 2 - 1, y = up(v); return p.at(x, y, -th * (.06f + (1 - x * x) * (1 - y * y * y))); },
        [&](float u, float v, vec3, vec3) { return petalDye(u * 2 - 1, up(v), A * .75f, mix(A, B, .6f), mix(B, C, .7f), sd + 9) * .92f; });
    for (size_t i = from; i < m.v.size(); i++) m.v[i].n[3] = OPAL, m.v[i].c[3] = (u8)(250 - 60 * smooth(.35f, 1, m.v[i].p[1] / p.H)); // the less of it, the more it glows
}
static void flakes(Mold& m, vec3 c, vec3 r3, int n, float s, vec3 A, vec3 B, vec3 light, float lit, Rng& r) { // a cloud of blossom, its skin made of petals
    for (int i = 0; i < n; i++) {
        const vec3 d = r.dir(), p = c + V(d.x * r3.x, d.y * r3.y, d.z * r3.z) * r(.76f, 1.04f), a = norm(cross(d, r.dir()) + V(0, 1e-4f, 0)), b = norm(cross(d + r.dir() * .5f, a) + V(0, 1e-4f, 0));
        const float k = s * r(.65f, 1.25f);
        const bool on = r() < lit;
        const vec3 col = on ? light : mix(A, B, clampf(.5f + .5f * d.y + r(-.25f, .25f), 0, 1)) * r(.88f, 1.08f), n0 = norm(d + UP * .3f);
        const vec3 q[4] = { p - a * k, p - b * (k * .55f) + d * (k * .2f), p + a * k, p + b * (k * .55f) + d * (k * .2f) };
        for (int t = 0; t < 2; t++) {
            const vec3 x[3] = { q[0], q[1 + t], q[2 + t] }, nn[3] = { n0, n0, n0 }, cc[3] = { col * .9f, col, col * 1.06f };
            const size_t from = m.v.size();
            soft(m, x, nn, cc);
            for (size_t j = from; j < m.v.size(); j++) m.v[j].n[3] = on ? SHINES : OPAL, m.v[j].c[3] = on ? 255 : 150;
        }
    }
}
static void strandOf(Mold& m, vec3 p, float L, int n, float s, vec3 A, vec3 B, float ph) { // lights on a thread, smaller toward its end
    for (int i = 0; i < n; i++) {
        const float t = (i + .5f) / n, k = s * (1 - .65f * t);
        const vec3 c = p + V(sinf(t * 4 + ph) * L * .03f, -L * t, cosf(t * 3 + ph) * L * .03f), x = round_(ph + i * 2.1f);
        const vec3 q[3] = { c + UP * k, c - UP * k * 1.5f, c + x * k * .7f }, q2[3] = { q[0], q[1], c - x * k * .7f }, nn[3] = { x, x, x }, col = mix(A, B, t), cc[3] = { col, col, col };
        const size_t from = m.v.size();
        soft(m, q, nn, cc), soft(m, q2, nn, cc);
        for (size_t j = from; j < m.v.size(); j++) m.v[j].n[3] = SHINES, m.v[j].c[3] = 255;
    }
}
static void lightTree(Mold& m, bool fine, int strands, float open, float wide, vec3 bark, vec3 bloom_, vec3 light, u32 sd) { // one hundred high
    Rng r(sd, 171);
    const int sides = fine ? 9 : 5, steps = fine ? 26 : 9;
    std::vector<vec3> heads;
    std::vector<float> big;
    auto limb = [&](const std::vector<vec3>& line, float r0, float r1, int n, int k) {
        std::vector<vec3> p;
        std::vector<float> w;
        for (int i = 0; i <= n; i++) p.push_back(onLine(line, i / (float)n)), w.push_back(lerpf(r0, r1, powf(i / (float)n, .8f)));
        hose(m, p, w, k, bark, false);
    };
    for (int i = 0; i < strands; i++) { // they wind round each other, and each becomes a limb
        const float a0 = 2 * PI * i / strands + r(-.15f, .15f), top = r(.42f, .56f);
        std::vector<vec3> l;
        for (int j = 0; j <= 7; j++) {
            const float t = j / 7.0f, rr = 15 * expf(-t * 6.5f) + 2.7f + .9f * sinf(t * 7) * (1 - t);
            l.push_back(round_(a0 + 3.4f * t) * rr + UP * (t * top * 100 - 2.5f));
        }
        limb(l, 1.7f, 1.05f, steps, sides);
        const float a1 = a0 + 3.4f, out = (24 + 14 * r()) * wide, up = 30 + 14 * r();
        const vec3 s = l.back(), d = round_(a1 + .5f), e = round_(a1 + .95f);
        const vec3 mid = s + d * (out * .42f) + UP * (up * .55f), end = e * (out + 3) + UP * (s.y + up * (.72f + .3f * (i & 1)));
        if (open > 0) limb({ s, s + round_(a1 + .2f) * (out * .12f) + UP * (up * .30f), mid, end }, 1.8f, .55f, steps / 2, sides);
        else limb({ l[6], s, s + round_(a1 + .2f) * (out * .12f) + UP * (up * .30f), mid, end }, 1.13f, .45f, steps / 2 + 4, sides); // it grows out of the one below
        heads.push_back(end), big.push_back(9.5f);
        heads.push_back(mid + UP * 7), big.push_back(8.5f);
        for (int k = 0; k < 4; k++) {
            const float a = a1 + .5f + (k - 1.5f) * .55f + r(-.2f, .2f), o = out * r(.65f, 1.25f), y = s.y + up * r(.45f, 1.18f);
            const vec3 b = round_(a) * o + UP * y, from = k & 1 ? mix(mid, end, .4f) : mid;
            limb({ from, mix(from, b, .5f) + UP * 3.5f, b }, .8f, .22f, fine ? 7 : 3, fine ? 6 : 3);
            heads.push_back(b), big.push_back(r(5.5f, 9));
        }
    }
    dress(m, 0, OPAL, [&](float, float, vec3 p, vec3) { return mix(mix(bark, light, .14f + .14f * sinf(p.y * .32f + 3 * atan2f(p.z, p.x))), bloom_, smooth(40, 90, p.y) * .4f) * (.72f + .28f * noise(V(p.x, p.y * .25f, p.z) * 1.1f, sd)); });
    if (open <= 0)
        for (float& b : big) b *= strands < 6 ? 1.5f : 1.22f;
    { // under the blossom there is more of it, darker
        const size_t from = m.v.size();
        for (size_t i = 0; i < heads.size(); i++) {
            const vec3 c = heads[i], b = V(big[i] * .90f, big[i] * .54f, big[i] * .90f);
            net(m, fine ? 14 : 6, fine ? 8 : 4, true, V(0, 0, 0), [&](float u, float v) { const float a = 2 * PI * u, h = PI * v; const vec3 d = V(cosf(a) * sinf(h), cosf(h), sinf(a) * sinf(h)); return c + V(d.x * b.x, d.y * b.y, d.z * b.z) * (open > 0 ? .8f + .4f * noise(d * 2.2f + c * .1f, sd + 2) : .55f + .9f * noise(d * 2.4f + c * .3f, sd + 2)); },
                [&](float, float v, vec3 p, vec3) { return mix(bloom_, bark, (open > 0 ? .1f : 0) + .3f * v) * ((open > 0 ? .50f : .62f) + .4f * noise(p * .9f, sd + 4)); });
        }
        for (size_t j = from; j < m.v.size(); j++) m.v[j].n[3] = OPAL, m.v[j].c[3] = 185;
    }
    heads.push_back(V(0, 94, 0)), big.push_back(12);
    if (open <= 0) // a real crown closes: smaller clouds between the big ones
        for (size_t i = 0, n = heads.size(); i + 1 < n; i++) {
            size_t near_ = n - 1;
            for (size_t j = 0; j < n; j++)
                if (j != i && len(heads[j] - heads[i]) > 5 && len(heads[j] - heads[i]) < len(heads[near_] - heads[i])) near_ = j;
            const vec3 d = r.dir();
            heads.push_back(mix(heads[i], heads[near_], r(.35f, .65f)) + V(d.x, fabsf(d.y) * .5f, d.z) * 3), big.push_back(r(6, 10));
        }
    const int all = (int)((fine ? 30000 : 2150) * (open > 0 ? 1 : .55f + .05f * strands));
    float sum = 0;
    for (float b : big) sum += b * b;
    for (size_t i = 0; i < heads.size(); i++) flakes(m, heads[i], V(big[i] * 1.22f, big[i] * .74f, big[i] * 1.22f), (int)(all * big[i] * big[i] / sum), fine ? (open > 0 ? .84f : 1.15f) : 3.1f, bloom_ * (open > 0 ? .92f : .84f), open > 0 ? mix(bloom_, V(1, 1, 1), .55f) : mix(bloom_, V(1, .96f, .8f), .10f) * 1.06f, light, open > 0 ? .05f + .04f * open : 0, r);
    for (size_t i = 0; i < heads.size() && open > 0; i++) // not opened at all, it is only a very old tree
        for (int k = 0; k < (fine ? 6 : 2); k++) {
            const vec3 p = heads[i] + round_(r(0, 6.28f)) * (big[i] * r(.3f, 1.15f)) - UP * (big[i] * .3f);
            strandOf(m, p, tmin(p.y - 22, r(9, 30)), fine ? 13 : 5, fine ? .42f : .8f, light, mix(light, bloom_, .6f), r(0, 6));
        }
    if (open <= 0)
        for (Vtx& t : m.v) t.c[3] = t.c[3] == 255 ? 255 : (u8)(255 - 90 * smooth(.62f, .85f, tmin(bloom_.x, bloom_.z))), t.n[3] = LEAFY; // pale blossom is bright even in its own shade
}
static void garden(Mold& m, bool fine, bool water, float rough, vec3 rock, vec3 turf, vec3 bloom_, u32 sd) { // two across. Its meadow lies at 0
    Rng r(sd, 172);
    const float s1 = spot(1, 2, 3, sd) * 50;
    auto edge = [&](float a) { return .80f + .20f * noise(V(cosf(a) * 1.7f + s1, sinf(a) * 1.7f, 2), sd) + .09f * noise(V(cosf(a) * 5, sinf(a) * 5 + s1, 5), sd); };
    auto hill = [&](float x, float z) { return .10f * noise(V(x * 2 + s1, 0, z * 2), sd + 1) - .05f; };
    size_t from = m.v.size();
    const int nu = fine ? 64 : 18;
    net(m, nu, fine ? 22 : 4, true, UP,
        [&](float u, float v) { const float a = 2 * PI * u, R = edge(a) * v; return V(cosf(a) * R, hill(cosf(a) * R, sinf(a) * R) * (1 - v * v), sinf(a) * R); },
        [&](float, float v, vec3 p, vec3) { const float k = noise(p * 9, sd + 2); return mix(mix(turf, bloom_, smooth(.50f, .72f, noise(p * 7, sd + 4)) * .7f), turf * .6f, .6f * k) * (.80f - .2f * v * v); });
    net(m, nu, fine ? 20 : 6, true, V(0, 0, 0), // the rock below, torn out of somewhere
        [&](float u, float v) {
            const float a = 2 * PI * u, w = powf(tmax(0.0f, 1 - v), .62f), c = noise(V(cosf(a) * 3.2f, v * 3.5f, sinf(a) * 3.2f + s1), sd + 5) - .5f, d = noise(V(cosf(a) * 8, v * 6, sinf(a) * 8), sd + 6) - .5f;
            const float R = edge(a) * w * (1 + (.55f * c + .28f * d) * (.5f + rough) * smooth(0, .15f, v) * smooth(1, .85f, v));
            return V(cosf(a) * R, -v * (1.25f + .35f * c) - .05f * smooth(0, .1f, v), sinf(a) * R);
        },
        [&](float, float v, vec3 p, vec3 n) { return mix(rock * (.62f + .5f * noise(V(p.x * 2, p.y * 11, p.z * 2), sd + 7)), turf * .8f, smooth(.10f, .0f, v) * .8f) * (.92f + .12f * n.y); });
    for (size_t i = from; i < m.v.size(); i++) m.v[i].c[3] = 255;
    const int trees = 5;
    for (int i = 0; i < trees; i++) {
        const float a = i * GOLD + 1.9f, R = (i ? .30f + .30f * r() : .05f), H = i ? r(.22f, .36f) : .52f;
        const vec3 p = V(cosf(a) * R, hill(cosf(a) * R, sinf(a) * R) * (1 - R * R) - .01f, sinf(a) * R), lean = round_(r(0, 6.28f)) * (H * .2f);
        from = m.v.size();
        hose(m, { p, p + UP * (H * .35f) + lean * .3f, p + UP * (H * .75f) + lean }, { H * .055f, H * .035f, H * .018f }, fine ? 7 : 4, rock * .7f, false);
        for (size_t j = from; j < m.v.size(); j++) m.v[j].c[3] = 255;
        for (int k = 0; k < 4; k++) flakes(m, p + lean + UP * (H * .8f) + round_(k * 1.7f + i) * (H * (k ? .25f : 0)) + UP * (H * r(-.1f, .12f)), V(1, .62f, 1) * (H * .30f), fine ? 300 : 26, H * (fine ? .044f : .13f), bloom_ * .85f, mix(bloom_, V(1, 1, 1), .45f), V(1, .93f, .74f), .06f, r);
    }
    for (int i = 0; i < 26 * (int)fine; i++) { // roots that hang into nothing
        const float a = r(0, 6.28f), R = edge(a) * r(.55f, .93f), y = -r(.08f, .3f), L = r(.15f, .5f);
        from = m.v.size();
        hose(m, { V(cosf(a) * R, y, sinf(a) * R), V(cosf(a) * R * .98f, y - L * .5f, sinf(a) * R), V(cosf(a) * R * .93f, y - L, sinf(a) * R * .95f) }, { .012f, .008f, .002f }, 3, rock * .55f, false);
        for (size_t j = from; j < m.v.size(); j++) m.v[j].c[3] = 255;
    }
    for (int g = 0; g < 2 * (int)water; g++) { // over the edge, until there is nothing left of it
        const float a = 1.1f + g * 2.7f + s1, E = edge(a), w = g ? .10f : .16f;
        const vec3 d = round_(a), t = V(-d.z, 0, d.x);
        auto line = [&](float s) { const float k = tmax(0.0f, s - .14f) / .86f; return d * (s < .14f ? lerpf(E * .45f, E * 1.01f, s / .14f) : E * 1.01f + .16f * sqrtf(k) * (1 - .3f * k)) + UP * (s < .14f ? .05f - .035f * s / .14f : .012f - 2.9f * k * k - .25f * k); };
        auto W = [&](float s) { return w * (.6f + 1.1f * s); };
        stream(m, fine ? 8 : 3, fine ? 12 : 4, 72, [&](float u, float s) { const float x = u * 2 - 1; return line(s) + t * (x * W(s)) - d * (x * x * .05f * s); }, [&](float s) { return W(s) * 60; }, [&](float, float s) { return smooth(.08f, .3f, s) * .65f + .4f * smooth(.55f, 1, s); });
    }
}
static void marvel(const Made& q, Mold& out, bool fine) {
    const float* v = q.v;
    const int what = (int)v[MV_WHAT], many = (int)v[MV_MANY];
    const float S = v[MV_SIZE], tall = v[MV_TALL], open = v[MV_OPEN], wide = v[MV_WIDE], rough = v[MV_ROUGH];
    const bool water = v[MV_WATER] > .5f;
    const vec3 A = q.c[0], B = q.c[1], C = q.c[2];
    const u32 sd = q.seed;
    Mold m;
    m.keep = true;
    Rng r(sd, 170);
    float k = 1;
    if (what == MV_PETALS) { // size: across, where they stand. Water runs down the middle of each
        const float R = S * .5f, H = R * tall, W = PI * (R + open * H * .3f) / many * .92f * wide;
        for (int i = 0; i < many; i++) {
            const BigPetal p = { 2 * PI * i / many + r(-.05f, .05f), R * (i & 1 ? 1.045f : .965f), H * r(.90f, 1.08f) * (i & 1 ? 1.08f : .95f), open * r(.92f, 1.08f), W * r(.94f, 1.04f), rough, r(0, 6.28f) };
            bigPetal(m, p, fine ? 20 : 7, fine ? 32 : 10, A * r(.92f, 1.06f), B, C, sd + i);
            if (!water) continue;
            const float w = W * .085f, top = r(.80f, .92f);
            stream(m, fine ? 6 : 2, fine ? 8 : 3, H * 1.25f, [&](float u, float s) { const float t = top * (1 - s), x = (u * 2 - 1); return p.at(x * w * (.55f + .9f * s) / tmax(1.0f, p.halfAt(t)), t, W * .05f + .5f); },
                   [&](float s) { return 2 * w * (.55f + .9f * s); }, [&](float, float s) { return .15f + .6f * smooth(.1f, .8f, s); });
            const vec3 d = round_(p.a0), t = V(-d.z, 0, d.x); // and where it arrives it spreads out
            stream(m, fine ? 8 : 3, fine ? 8 : 3, 24, [&](float u, float s) { const float x = u * 2 - 1; return d * (p.R - 1 - w * 3.4f * s * (1 - .35f * x * x)) + t * (x * w * (1.3f + 1.9f * s)) + UP * (H * .055f * powf(1 - s, 3) + .6f); }, [&](float s) { return w * (2.6f + 3.8f * s); }, [&](float, float s) { return .78f + .3f * smooth(.4f, 1, s); });
        }
    } else if (what == MV_TREE) {
        lightTree(m, fine, tmax(3, tmin(many, 12)), open, wide, A, B, C, sd);
        k = S / 100;
    } else if (what == MV_RIVER) { // round and round, further out and higher. size: across at its end
        const float R = S * .5f, H = R * tall, ph = r(0, 6.28f);
        auto line = [&](float t) { const float a = 2 * PI * many * .5f * t; return round_(a) * (R * (.19f + .81f * t) * (1 + .05f * sinf(a * 2.3f + ph))) + UP * (H * powf(smooth(0, 1.02f, t), .65f) + H * .035f * sinf(a * 3.1f + ph) * smooth(.05f, .3f, t)); };
        float L = 0;
        for (int i = 0; i < 200; i++) L += len(line((i + 1) / 200.0f) - line(i / 200.0f));
        auto W = [&](float t) { return S * .034f * wide * (.12f + .88f * smooth(0, .20f, t)) * (1 - .97f * smooth(.72f, 1, t)) * (1 + .22f * sinf(t * 31 + ph)); };
        auto sheet = [&](float side_, float drop) {
            return [&, side_, drop](float u, float t) {
                const vec3 c = line(t), f = norm(line(tmin(1.0f, t + .003f)) - line(tmax(0.0f, t - .003f))), out_ = norm(V(c.x, 0, c.z) + V(1e-5f, 0, 0)), s = norm(out_ + UP * (.12f + .30f * sinf(t * 17 + ph))), up = norm(cross(s, f)) * (cross(s, f).y < 0 ? -1.0f : 1.0f);
                const float x = u * 2 - 1, w = W(t);
                return c + s * (x * w * .5f * side_) + up * (w * (.24f * x * x - .12f - drop) + w * .05f * sinf(x * 5 + t * 60)); };
        };
        const auto a = sheet(1, 0), b = sheet(.82f, .10f);
        const int e = fine ? 5 : 2;
        stream(m, fine ? 10 : 3, e, L, a, W, [&](float u, float t) { return .12f + .5f * powf(fabsf(u * 2 - 1), 4) + .9f * smooth(.75f, 1, t); });
        stream(m, fine ? 6 : 2, e, L, b, [&](float t) { return W(t) * .82f; }, [&](float, float t) { return .05f + .5f * smooth(.75f, 1, t); });
        const int drops = fine ? 900 : 120; // what it loses on its way
        const size_t from = m.v.size();
        for (int i = 0; i < drops; i++) {
            const float t = r(.04f, .98f), w = tmax(W(t), S * .008f), g = (fine ? 1 : 2) * r(.14f, .42f) * S / 420;
            const vec3 p = line(t) + r.dir() * (w * r(.45f, .95f)) - UP * (w * r(0, .7f)), x = r.dir() * g;
            m.tri(p + UP * g * 1.5f, p + x, p - UP * g * 1.3f - x * .3f, mix(B, V(1, 1, 1), r(.2f, .8f)), r.dir());
        }
        dress(m, from, SHINES, [&](float, float, vec3 p, vec3) { return mix(B, C, .5f + .5f * sinf(p.x * .7f + p.y)); });
    } else if (what == MV_ISLE) {
        garden(m, fine, water, rough, A, B, C, sd);
        k = S * .5f;
    } else if (what == MV_LOTUS) { // on the water, or anywhere
        for (int j = 0; j < 3; j++) {
            const int n = tmax(5, many - j);
            for (int i = 0; i < n; i++) bigPetal(m, { 2 * PI * (i + .5f * (j & 1)) / n + r(-.05f, .05f), .07f - .02f * j, (.30f + .13f * j) * tall * r(.95f, 1.05f), open * (1.85f - .62f * j), PI * .42f / n * wide * (1.75f - .15f * j), rough, r(0, 6), true }, fine ? 10 : 4, fine ? 14 : 5, mix(A, C, .25f * j), mix(B, C, .2f * j), C, sd + i + j * 20);
        }
        const size_t from = m.v.size();
        m.ball(UP * .16f, V(.11f, .10f, .11f), fine ? 14 : 6, fine ? 8 : 4, V(1, .86f, .45f), 0, 1);
        for (int i = 0; i < (fine ? 46 : 8); i++) { const vec3 d = round_(i * GOLD), e = d * r(.12f, .22f) + UP * r(.26f, .40f); m.tube(d * .08f + UP * .16f, e, .004f, .003f, 3, V(1, .8f, .4f), false), m.ball(e, V(1, 1, 1) * .014f, 4, 3, V(1, .92f, .6f), 0, 1); }
        dress(m, from, SHINES, [&](float, float, vec3 p, vec3) { return mix(V(1, .70f, .30f), V(1, .96f, .74f), smooth(.12f, .36f, p.y)); });
        for (Vtx& t : m.v) t.p[1] -= .045f; // it lies in the water, not on it
        k = S / 1.3f;
    } else if (what == MV_FALL) { // an ordinary one. It leaves its edge at z = 0 and comes down toward -z, in strands that part and meet
        const float W0 = S * .16f * wide, H = S * tall;
        const int n = 2 + many;
        for (int i = 0; i < n; i++) {
            const bool sheet = i < 2; // the whole width of it, and the strands before that
            const float x0 = sheet ? 0 : W0 * r(-.42f, .42f), w0 = W0 * (sheet ? 1 - .2f * i : r(.14f, .34f)), out_ = S * (sheet ? .07f + .015f * i : r(.09f, .13f)), ph = r(0, 6.28f), from = sheet ? 0 : r(0, .25f), to = 1;
            auto W = [&](float t) { return w0 * (1 + .45f * t + rough * .25f * sinf(t * 9 + ph)); };
            stream(m, fine ? (sheet ? 14 : 5) : 3, fine ? 6 : 3, H * 1.1f, [&](float u, float s) {
                const float t = lerpf(from, to, s), x = u * 2 - 1, tear = rough * (noise(V(u * 7, t * 5, ph), sd) - .5f);
                const float lip = smooth(0, .05f, t);
                return V(x0 + x * W(t) * .5f * (1 + .25f * tear), H * (1 - t * lerpf(.25f, 1, lip)) - S * .012f, S * .03f * (1 - lip) - out_ * sqrtf(t) - S * .012f * tear * lip - S * .012f * (1 - x * x) * lip); }, W,
                [&](float u, float s) { return clampf(.62f + .45f * lerpf(from, to, s) + .3f * powf(fabsf(u * 2 - 1), 3) + .3f * (noise(V(u * 9, s * 4, ph), sd + 2) - .5f), 0, .86f); });
        }
        for (Vtx& t : m.v) t.n[3] = FALLS;
        const size_t at_ = m.v.size(); // where it lands, it jumps up again
        for (int i = 0; i < (fine ? 700 : 90); i++) {
            const float a = r(0, 6.28f), q = sqrtf(r()), g = S * (fine ? .004f : .011f) * r(.6f, 1.6f);
            const vec3 p = V(cosf(a) * q * W0 * .95f, S * .10f * r() * r() * (1 - .6f * q), -S * .09f + sinf(a) * q * W0 * .5f), x = r.dir() * g, y = r.dir() * g;
            m.tri(p + x, p + y, p - x * .8f, V(1, 1, 1), UP);
        }
        dress(m, at_, OPAL, [&](float, float, vec3, vec3) { return V(.93f, .97f, 1); });
        k = 1;
    } else if (what == MV_TURF) { // grass as thick as it grows: what is under it does not show. size: across, tall: the longest of it
        const int n = tmax(20, (int)((fine ? 210 : 6) * S * S * many)); // so many to a square meter
        const size_t from = m.v.size();
        for (int i = 0; i < n; i++) {
            const float a = r(0, 6.28f), q = sqrtf(r()) * S * .5f, w = (fine ? .015f : .055f) * wide * r(.7f, 1.4f), h = tall * r(.35f, 1) * (1 - .35f * q * q / (S * S * .25f));
            const vec3 p = V(cosf(a) * q, -.06f, sinf(a) * q), s = round_(r(0, 6.28f)) * w, lean = round_(r(0, 6.28f)) * (h * rough * r(.2f, 1)), mid = p + UP * (h * .55f + .06f) + lean * .3f, tip = p + UP * (h + .06f) + lean;
            const float dry = r(), t0 = noise(p * .8f, sd);
            const vec3 b = mix(mix(B, C, dry > .86f ? .8f : .25f * dry), B * .8f, t0 * .6f), n0 = norm(UP + lean * (.4f / h)), nn[3] = { n0, n0, n0 };
            const vec3 x[3] = { p - s, p + s, mid + s * .75f }, c1[3] = { A, A, mix(A, b, .7f) }, y[3] = { p - s, mid + s * .75f, mid - s * .75f }, c2[3] = { A, mix(A, b, .7f), mix(A, b, .7f) }, z[3] = { mid - s * .75f, mid + s * .75f, tip }, c3[3] = { mix(A, b, .7f), mix(A, b, .7f), b };
            soft(m, x, nn, c1);
            if (fine) soft(m, y, nn, c2);
            soft(m, z, nn, c3);
        }
        for (size_t i = from; i < m.v.size(); i++) m.v[i].n[3] = LEAFY, m.v[i].c[3] = 255;
        k = 1;
    } else { // a seed that has got a parachute of light
        const int n = fine ? 22 : 8;
        for (int i = 0; i < n; i++) {
            const float y = 1 - (i + .5f) / n * .95f, w = sqrtf(1 - y * y), a = i * GOLD;
            const vec3 d = V(cosf(a) * w, y, sinf(a) * w), s = norm(cross(d, UP + V(.01f, 0, 0)));
            m.tri(UP * .45f, UP * .45f + d * .46f + s * .035f, UP * .45f + d * .46f - s * .035f, B, d);
            m.tri(UP * .45f + d * .42f, UP * .45f + d * .50f + s * .06f, UP * .45f + d * .50f - s * .06f, C, d);
        }
        m.ball(UP * .10f, V(.045f, .10f, .045f), 6, 4, C, 0, 1), m.tube(UP * .15f, UP * .46f, .008f, .006f, 3, B, false);
        dress(m, 0, SHINES, [&](float, float, vec3 p, vec3) { return mix(B, C, smooth(.3f, .95f, p.y)); });
        k = S;
    }
    for (Vtx t : m.v) {
        for (float& x : t.p) x *= k;
        out.v.push_back(t);
    }
}
