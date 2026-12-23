// growmach.h - vehicles and machines grown from knobs. Included by grow.h, inside its namespace, after growwire.h.
// Nothing here is a list of finished cars: a vehicle is a nose, a cab and something behind it on wheels, tracks or rails, with or without
// trailers. A machine is something to stand on, a house, an arm and a tool. Both look toward -z, and stand on 0.
#pragma once

enum { K_VEHICLE = 14, K_MACHINE = 15 }; // their places among the kinds
static const char* const LOADS[] = { "nothing", "trunk", "open bed", "closed body", "box", "coach", "tank", "flat deck", "logs", "tipper", "crates", "gun turret" };
static const char* const RUNS[] = { "tires", "twin tires", "wooden wheels", "tracks", "rails" };
static const char* const GEAR[] = { "nothing", "roof rack", "flashing lights", "exhaust stacks", "spare wheel, bars", "boiler and chimney", "roof sign", "ladder" };
static const char* const PAINTED[] = { "none", "stripe", "two colors", "checks" };
enum { LD_NONE, LD_TRUNK, LD_BED, LD_CLOSED, LD_BOX, LD_COACH, LD_TANK, LD_FLAT, LD_LOGS, LD_TIPPER, LD_CRATES, LD_TURRET };
enum { RUN_TIRES, RUN_TWIN, RUN_WOOD, RUN_TRACKS, RUN_RAILS };
enum { GE_NONE, GE_RACK, GE_FLASH, GE_STACKS, GE_BARS, GE_BOILER, GE_SIGN, GE_LADDER };
enum { VE_LONG, VE_WIDE, VE_HIGH, VE_GAP, VE_NOSE, VE_CAB, VE_SLANT, VE_ROUND, VE_LOAD, VE_LOADH, VE_RUNS, VE_AXLES, VE_WHEEL, VE_BACK, VE_TRAIL, VE_TLEN, VE_CARGO, VE_GEAR, VE_STRIPE, VE_ANY, VE_RUST, VE_WRECK, VE_LIGHTS };
static const Knob VEHICLE[] = {
    { "length, m", 1.5f, 20, .1f, "body", 0 },
    { "width, m", .8f, 4, .05f, 0, 0 },
    { "height, m", .8f, 5, .05f, 0, 0 },
    { "off the ground, m", .08f, 1.6f, .01f, 0, 0 },
    { "nose", 0, .7f, .01f, 0, 0 },
    { "cab", 0, 1, .01f, 0, 0 },
    { "slanted windows", 0, 1, .01f, 0, 0 },
    { "rounded", 0, 1, .01f, 0, 0 },
    { "behind the cab", 0, 11, 1, "what it carries", LOADS },
    { "load up to, m", .5f, 5, .05f, 0, 0 },
    { "runs on", 0, 4, 1, "wheels", RUNS },
    { "axles", 1, 8, 1, 0, 0 },
    { "wheel, m", .25f, 2.4f, .01f, 0, 0 },
    { "back wheels bigger", 1, 2.5f, .01f, 0, 0 },
    { "trailers", 0, 6, 1, "trailers", 0 },
    { "length of one, m", 1.5f, 18, .1f, 0, 0 },
    { "they carry", 0, 11, 1, 0, LOADS },
    { "extras", 0, 7, 1, "looks", GEAR },
    { "painted", 0, 3, 1, 0, PAINTED },
    { "comes in any color", 0, 1, .01f, 0, 0 },
    { "rust and dirt", 0, 1, .01f, 0, 0 },
    { "wrecked", 0, 1, .01f, 0, 0 },
    { "lights on", 0, 1, 1, 0, NOYES },
};

// What everything here is put together from. s runs forward, u to the right, h up.
struct Fab {
    Mold& m;
    bool fine;
    u32 seed;
    float rust = 0, least = 1e-3f; // thinner than that is left out
    vec3 o = { 0, 0, 0 }, F = { 0, 0, -1 }, R = { 1, 0, 0 };
    Fab(Mold& mold, bool fn, u32 sd, float ru) : m(mold), fine(fn), seed(sd), rust(ru) {}
    vec3 at(float s, float u, float h) const { return o + F * s + R * u + UP * h; }
    vec3 way(float s, float u, float h) const { return F * s + R * u + UP * h; }
    Fab turned(float s, float u, float h, float a) const {
        Fab f = *this;
        f.o = at(s, u, h);
        f.F = F * cosf(a) + R * sinf(a);
        f.R = R * cosf(a) - F * sinf(a);
        return f;
    }
    vec3 worn(vec3 c, vec3 p) const {
        if (rust <= .01f || m.glow) return c;
        const vec3 RED = V(.40f, .22f, .13f);
        c = mix(c, V(.44f, .37f, .28f), rust * .28f);
        if (!fine) return mix(c, RED, rust * rust * .5f);
        float n = noise(p * 1.7f + V(50, 50, 50), seed + 3) * .6f + noise(p * 5.0f + V(90, 90, 90), seed + 4) * .4f;
        return mix(c, RED * (.75f + .5f * noise(p * 9.0f + V(70, 70, 70), seed + 5)), smooth(.80f - rust * .55f, .90f - rust * .50f, n));
    }
    void sheet(vec3 a, vec3 b, vec3 c, vec3 d, vec3 col, vec3 out) { // a flat piece, cut up when there is rust to show
        int n = 1, k = 1;
        if (fine && rust > .02f) {
            const float cell = rust > .4f ? .28f : .45f;
            n = tmax(1, tmin(rust > .4f ? 10 : 6, (int)(tmax(len(b - a), len(c - d)) / cell + 1)));
            k = tmax(1, tmin(rust > .4f ? 6 : 4, (int)(tmax(len(d - a), len(c - b)) / cell + 1)));
        }
        auto P = [&](int i, int j) { return mix(mix(a, b, i / (float)n), mix(d, c, i / (float)n), j / (float)k); };
        for (int i = 0; i < n; i++)
            for (int j = 0; j < k; j++) {
                vec3 p = P(i, j), q = P(i + 1, j + 1);
                m.quad(p, P(i + 1, j), q, P(i, j + 1), worn(col, (p + q) * .5f), out);
                stain(6, col);
            }
    }
    void stain(int last, vec3 col) { // rust runs on from corner to corner instead of filling whole pieces
        if (!fine || rust <= .02f || m.glow) return;
        for (size_t i = m.v.size() - last; i < m.v.size(); i++) {
            Vtx& t = m.v[i];
            vec3 c = worn(col, V(t.p[0], t.p[1], t.p[2]));
            t.c[0] = (u8)(clampf(c.x, 0, 1) * 255), t.c[1] = (u8)(clampf(c.y, 0, 1) * 255), t.c[2] = (u8)(clampf(c.z, 0, 1) * 255);
        }
    }
    void brick(float s0, float s1, float u0, float u1, float h0, float h1, vec3 col) {
        if (s1 - s0 < least || u1 - u0 < least || h1 - h0 < least) return;
        auto P = [&](int i) { return at(i & 1 ? s1 : s0, i & 2 ? u1 : u0, i & 4 ? h1 : h0); };
        sheet(P(0), P(1), P(3), P(2), col * .6f, -UP);
        sheet(P(4), P(5), P(7), P(6), col * 1.05f, UP);
        sheet(P(0), P(1), P(5), P(4), col * .93f, -R);
        sheet(P(2), P(3), P(7), P(6), col * .93f, R);
        sheet(P(0), P(2), P(6), P(4), col * .9f, -F);
        sheet(P(1), P(3), P(7), P(5), col * .9f, F);
    }
    void both(float s0, float s1, float u0, float u1, float h0, float h1, vec3 col) { // the same on the left and on the right
        brick(s0, s1, u0, u1, h0, h1, col);
        brick(s0, s1, -u1, -u0, h0, h1, col);
    }
    void lit(float s0, float s1, float u0, float u1, float h0, float h1, vec3 col, bool on) {
        m.glow = on;
        both(s0, s1, u0, u1, h0, h1, on ? col : col * .75f);
        m.glow = false;
    }
    void pane(const vec3* q, float a0, float a1, float b0, float b1, vec3 col, vec3 out) { // part of a side, a little in front of it
        auto P = [&](float a, float b) { return mix(mix(q[0], q[1], a), mix(q[3], q[2], a), b); };
        vec3 n = norm(cross(q[1] - q[0], q[3] - q[0]));
        n = n * ((dot(n, out) < 0 ? -1.0f : 1.0f) * (fine ? .008f : .025f));
        m.quad(P(a0, b0) + n, P(a1, b0) + n, P(a1, b1) + n, P(a0, b1) + n, col, out);
    }
    void beam(vec3 a, vec3 b, float wa, float wb, float ha, float hb, vec3 col) { // a box from here to there. Points in the world
        vec3 d = norm(b - a), side = fabsf(dot(d, R)) > .95f ? F : norm(R - d * dot(d, R)), up = cross(side, d), p[8];
        for (int i = 0; i < 8; i++) {
            bool e = (i & 1) != 0;
            p[i] = (e ? b : a) + side * ((i & 2 ? .5f : -.5f) * (e ? wb : wa)) + up * ((i & 4 ? .5f : -.5f) * (e ? hb : ha));
        }
        sheet(p[0], p[1], p[3], p[2], col * .85f, -up);
        sheet(p[4], p[5], p[7], p[6], col, up);
        sheet(p[0], p[1], p[5], p[4], col * .93f, -side);
        sheet(p[2], p[3], p[7], p[6], col * .93f, side);
        m.quad(p[0], p[2], p[6], p[4], worn(col * .8f, p[0]), -d);
        m.quad(p[1], p[3], p[7], p[5], worn(col * .8f, p[1]), d);
    }
    void push(vec3 a, vec3 b, float r) { // a hydraulic cylinder
        bar(m, a, mix(a, b, .58f), r, fine ? 8 : 4, V(.16f, .16f, .17f));
        bar(m, a, b, r * .55f, fine ? 6 : 3, V(.72f, .73f, .75f));
    }
    // A wheel: rings of points round its axle. side: which way its outside looks.
    void wheel(float s, float u, float h, float r, float w, float side, vec3 hub, int how) {
        const vec3 RUB = how == RUN_RAILS ? V(.30f, .29f, .29f) : V(.085f, .085f, .09f);
        int n = fine ? r > .5f ? 20 : 14 : 8;
        auto P = [&](float rr, float du, int i) { return at(s + cosf(2 * PI * i / n) * rr, u + side * du * w, h + sinf(2 * PI * i / n) * rr); };
        auto ring = [&](float r0, float u0, float r1, float u1, vec3 col, float along, float away) {
            for (int i = 0; i < n; i++) {
                float a = 2 * PI * (i + .5f) / n;
                vec3 out = way(cosf(a) * away, side * along, sinf(a) * away);
                if (r1 < 1e-3f) m.tri(P(r0, u0, i), P(r0, u0, i + 1), P(0, u1, 0), col, out);
                else m.quad(P(r0, u0, i), P(r0, u0, i + 1), P(r1, u1, i + 1), P(r1, u1, i), col, out);
            }
        };
        if (how == RUN_WOOD) {
            float in = r * .86f;
            ring(r, -.5f, r, .5f, V(.25f, .24f, .23f), 0, 1);
            ring(in, -.5f, in, .5f, hub * .8f, 0, -1);
            ring(r, .5f, in, .5f, hub, 1, 0);
            ring(r, -.5f, in, -.5f, hub * .8f, -1, 0);
            for (int i = 0; i < (fine ? 10 : 6); i++) bar(m, at(s, u, h), at(s + cosf(i * 2 * PI / (fine ? 10 : 6)) * in, u, h + sinf(i * 2 * PI / (fine ? 10 : 6)) * in), tmax(.018f, r * .035f), 4, hub * .92f);
            m.tube(at(s, u - w, h), at(s, u + w, h), r * .15f, r * .15f, fine ? 8 : 5, hub * .85f);
            return;
        }
        if (!fine) {
            n = how == RUN_RAILS ? 6 : 8;
            ring(r, -.5f, r, .5f, RUB, 0, 1);
            if (how != RUN_RAILS) ring(r, .5f, r * .58f, .5f, RUB, 1, 0);
            ring(how == RUN_RAILS ? r : r * .58f, .5f, 0, .5f, hub * .8f, 1, 0);
            if (how != RUN_RAILS) ring(r, -.5f, 0, -.5f, RUB * .7f, -1, 0);
            return;
        }
        if (how == RUN_RAILS) {
            n = r > .6f ? 18 : 12;
            ring(r * 1.10f, -.5f, r * 1.10f, -.25f, RUB, 0, 1);
            ring(r * 1.10f, -.25f, r, -.2f, RUB, 1, 0);
            ring(r, -.2f, r, .5f, RUB * 1.3f, 0, 1);
            ring(r, .5f, r * .8f, .4f, RUB * 1.5f, 1, 0);
            ring(r * .8f, .4f, r * .25f, .2f, hub * .7f, 1, 0);
            ring(r * .25f, .2f, 0, .7f, hub, 1, .3f);
            ring(r * 1.10f, -.5f, 0, -.5f, RUB, -1, 0);
            return;
        }
        ring(r * .93f, -.5f, r, -.3f, RUB, -1, .6f);
        ring(r, -.3f, r, .3f, RUB * 1.15f, 0, 1);
        ring(r, .3f, r * .93f, .5f, RUB, 1, .6f);
        ring(r * .93f, .5f, r * .62f, .5f, RUB * .95f, 1, 0);
        ring(r * .62f, .5f, r * .56f, .30f, hub * .7f, .3f, -1);
        ring(r * .56f, .30f, r * .2f, .36f, hub, 1, .1f);
        ring(r * .2f, .36f, 0, .46f, hub * .75f, 1, .3f);
        ring(r * .93f, -.5f, 0, -.5f, RUB * .7f, -1, 0);
        if (r > .5f)
            for (int i = 0; i < 22; i++) { // lugs
                float a = 2 * PI * i / 22, l = i & 1 ? .24f : -.24f;
                vec3 d = way(cosf(a), 0, sinf(a)), t = way(-sinf(a), 0, cosf(a)), c = at(s, u + l * w, h) + d * r;
                grow::brick(m, c, t * (r * .055f), d * (r * .045f), norm(R + t * (l > 0 ? .5f : -.5f)) * (w * .25f), RUB * 1.1f);
            }
    }
    void track(float s0, float s1, float u0, float u1, float high, vec3 hub) {
        const vec3 IRON = V(.17f, .16f, .15f);
        float r = tmin(high * .5f, (s1 - s0) * .45f), a = s0 + r, b = s1 - r;
        int k = fine ? 8 : 4;
        std::vector<vec3> p;
        for (int i = 0; i <= k; i++) p.push_back(V(b + sinf(PI * i / k) * r, r + cosf(PI * i / k) * r, 0));
        for (int i = 0; i <= k; i++) p.push_back(V(a - sinf(PI * i / k) * r, r - cosf(PI * i / k) * r, 0));
        const int n = (int)p.size();
        vec3 mid = V((a + b) * .5f, r, 0);
        for (int i = 0; i < n; i++) {
            vec3 c = p[i], d = p[(i + 1) % n], e = (c + d) * .5f - mid, out = way(fabsf(e.y) > r * .98f ? 0 : e.x, 0, e.y);
            sheet(at(c.x, u0, c.y), at(d.x, u0, d.y), at(d.x, u1, d.y), at(c.x, u1, c.y), IRON, out);
            for (int two = 0; two < 2; two++) m.tri(at(mid.x, two ? u1 : u0, r), at(c.x, two ? u1 : u0, c.y), at(d.x, two ? u1 : u0, d.y), IRON * .55f, R * (two ? 1.0f : -1.0f));
            if (!fine) continue;
            float l = len(d - c);
            int pads = tmin(26, (int)(l / tmax(.16f, r * .22f) + .5f));
            vec3 t = norm(d - c), nn = V(t.y, -t.x, 0);
            if (dot(nn, V(c.x + d.x, c.y + d.y, 0) * .5f - mid) < 0) nn = -nn;
            for (int j = 0; j < tmax(1, pads); j++) {
                vec3 q = mix(c, d, (j + .5f) / tmax(1, pads));
                grow::brick(m, at(q.x, (u0 + u1) * .5f, q.y), way(t.x, 0, t.y) * (l / tmax(1, pads) * .32f), way(nn.x, 0, nn.y) * .022f, R * ((u1 - u0) * .5f + .015f), IRON * 1.35f);
            }
        }
        int wheels = tmax(2, tmin(9, (int)((s1 - s0) / (r * 1.75f) + .5f)));
        for (int i = 0; i < wheels; i++)
            for (int two = 0; two < 2; two++) {
                bool end = i == 0 || i == wheels - 1;
                float s = lerpf(a, b, i / (float)(wheels - 1)), k2 = end ? r * .74f : r * .62f, u = two ? u1 : u0, g = two ? 1.0f : -1.0f, h = end ? r : r * .80f;
                m.tube(at(s, u - g * .02f, h), at(s, u + g * .035f, h), k2, k2 * .92f, fine ? 12 : 6, worn(hub * .85f, at(s, u, h)));
                if (fine) m.tube(at(s, u + g * .03f, h), at(s, u + g * .07f, h), k2 * .3f, k2 * .25f, 8, hub * .5f);
            }
    }
    void loop(vec3 a, vec3 b, float r, vec3 col, int n = 0) { // a pipe or a tank lying or standing, with rust. Points in the world
        n = n ? n : fine ? 14 : 7;
        int k = fine && rust > .02f ? tmax(1, tmin(8, (int)(len(b - a) / .6f))) : 1;
        vec3 d = norm(b - a), s = norm(fabsf(d.y) < .9f ? cross(d, UP) : cross(d, V(1, 0, 0))), t = cross(d, s);
        for (int j = 0; j < k; j++)
            for (int i = 0; i < n; i++) {
                vec3 c = mix(a, b, j / (float)k), e = mix(a, b, (j + 1) / (float)k), p = s * cosf(2 * PI * i / n) + t * sinf(2 * PI * i / n), q = s * cosf(2 * PI * (i + 1) / n) + t * sinf(2 * PI * (i + 1) / n);
                m.quad(c + p * r, c + q * r, e + q * r, e + p * r, worn(col, (c + e) * .5f + p * r), p + q);
                stain(6, col);
            }
        for (int two = 0; two < 2; two++) { // domed ends
            vec3 c = two ? b : a, e = d * (two ? 1.0f : -1.0f);
            for (int i = 0; i < n; i++) {
                vec3 p = s * cosf(2 * PI * i / n) + t * sinf(2 * PI * i / n), q = s * cosf(2 * PI * (i + 1) / n) + t * sinf(2 * PI * (i + 1) / n), e2 = c + e * (r * .16f);
                m.quad(c + p * r, c + q * r, e2 + q * (r * .7f), e2 + p * (r * .7f), worn(col * .95f, c + p * r), e + p);
                m.tri(e2 + p * (r * .7f), e2 + q * (r * .7f), c + e * (r * .24f), worn(col * .97f, e2 + p * r * .5f), e);
            }
        }
    }
};
struct Rib { // a slice through a body: how high its top is there, half its width, how much its edges are taken off
    float s, top, w, cut;
};
// A body along s, with openings for the wheels cut out of its lower edge (s, height of the axle, radius).
static void hull(Fab& f, const std::vector<Rib>& k, const std::vector<vec3>& arches, float gap, vec3 col) {
    if (k.size() < 2) return;
    std::vector<float> all, at;
    for (const Rib& r : k) all.push_back(r.s);
    for (vec3 a : arches) {
        int n = f.fine ? 10 : 4;
        for (int i = 0; i <= n; i++) all.push_back(a.x + cosf(PI * i / n) * a.z);
        all.push_back(a.x - a.z - .015f);
        all.push_back(a.x + a.z + .015f);
    }
    std::sort(all.begin(), all.end());
    for (float s : all)
        if (s >= k.front().s && s <= k.back().s && (at.empty() || s - at.back() > .004f)) at.push_back(s);
    std::vector<std::array<vec3, 8>> ring;
    std::vector<float> mid;
    for (float s : at) {
        size_t i = 1;
        while (i + 1 < k.size() && k[i].s < s) i++;
        const Rib &a = k[i - 1], &b = k[i];
        float t = clampf((s - a.s) / tmax(b.s - a.s, 1e-4f), 0, 1), top = lerpf(a.top, b.top, t), w = lerpf(a.w, b.w, t), lo = gap;
        for (vec3 q : arches)
            if (fabsf(s - q.x) < q.z) lo = tmax(lo, q.y + sqrtf(tmax(0.0f, q.z * q.z - (s - q.x) * (s - q.x))));
        lo = tmin(lo, top - .06f);
        float c = tmin(lerpf(a.cut, b.cut, t), tmin((top - lo) * .4f, w * .5f)), e = c * .5f;
        ring.push_back({ f.at(s, -w + e, lo), f.at(s, w - e, lo), f.at(s, w, lo + e), f.at(s, w, top - c), f.at(s, w - c, top), f.at(s, -w + c, top), f.at(s, -w, top - c), f.at(s, -w, lo + e) });
        mid.push_back((lo + top) * .5f);
    }
    for (size_t i = 0; i + 1 < ring.size(); i++)
        for (int j = 0; j < 8; j++) {
            int n = (j + 1) % 8;
            vec3 out = (ring[i][j] + ring[i][n] + ring[i + 1][j] + ring[i + 1][n]) * .25f - f.at((at[i] + at[i + 1]) * .5f, 0, (mid[i] + mid[i + 1]) * .5f);
            f.sheet(ring[i][j], ring[i + 1][j], ring[i + 1][n], ring[i][n], j ? col * (j == 4 ? 1.04f : j == 3 || j == 5 ? 1.0f : .95f) : V(.13f, .13f, .13f), out);
        }
    for (int two = 0; two < 2; two++) {
        const auto& r = two ? ring.back() : ring.front();
        vec3 d = f.F * (two ? 1.0f : -1.0f);
        f.sheet(r[7], r[2], r[3], r[6], col * .93f, d);
        f.sheet(r[6], r[3], r[4], r[5], col * .93f, d);
        f.sheet(r[0], r[1], r[2], r[7], col * .9f, d);
    }
}
// Windows all round under a roof. The windows lean in by rb behind and rf in front, the sides by tuck.
static void cabin(Fab& f, float sb, float sf, float u0, float u1, float h0, float h1, float rb, float rf, float tuck, int n, vec3 paint, vec3 roof, vec3 glass, bool lit, bool back) {
    if (sf - sb < .15f || h1 - h0 < .12f) return;
    rf = clampf(rf, 0, (sf - sb) * .5f);
    rb = clampf(rb, 0, (sf - sb) * .35f);
    float rc = tmin(.10f, (h1 - h0) * .16f), ht = h1 - rc, in = rc * 1.3f;
    vec3 a[4] = { f.at(sb, u0, h0), f.at(sf, u0, h0), f.at(sf, u1, h0), f.at(sb, u1, h0) };
    vec3 b[4] = { f.at(sb + rb, u0 + tuck, ht), f.at(sf - rf, u0 + tuck, ht), f.at(sf - rf, u1 - tuck, ht), f.at(sb + rb, u1 - tuck, ht) };
    vec3 c[4] = { f.at(sb + rb + in, u0 + tuck + in, h1), f.at(sf - rf - in, u0 + tuck + in, h1), f.at(sf - rf - in, u1 - tuck - in, h1), f.at(sb + rb + in, u1 - tuck - in, h1) };
    const vec3 out[4] = { -f.R, f.F, f.R, -f.F };
    for (int k = 0; k < 4; k++) {
        int j = (k + 1) % 4;
        vec3 q[4] = { a[k], a[j], b[j], b[k] };
        f.sheet(q[0], q[1], q[2], q[3], paint * .96f, out[k] + UP * .2f);
        f.sheet(b[k], b[j], c[j], c[k], roof, out[k] + UP);
        if (k == 3 && !back) continue;
        int w = k == 1 || k == 3 ? 1 : n;
        float e = (k == 1 || k == 3 ? .07f : .05f / tmax(.5f, (sf - sb) / tmax(1, w)));
        f.m.glow = lit;
        for (int i = 0; i < w; i++) f.pane(q, (i + e) / w, (i + 1 - e) / w, .07f, .93f, lit ? LAMP * .85f : glass * (.9f + .25f * spot(i, k, 3, f.seed)), out[k]);
        f.m.glow = false;
    }
    f.sheet(c[0], c[1], c[2], c[3], roof * 1.05f, UP);
}
// What a deck carries, from s0 to s1, standing on hd and reaching up to top.
static void cargo(Fab& f, int kind, float s0, float s1, float hd, float w, float top, vec3 col, vec3 trim, Rng& r, bool lit, bool coal, vec3 glass) {
    const float L = s1 - s0;
    if (L < .3f || kind == LD_NONE) return;
    top = tmax(top, hd + .25f);
    const float T = top - hd;
    if (kind == LD_TRUNK || kind == LD_TURRET) kind = LD_FLAT;
    if (kind == LD_BED) kind = LD_TIPPER;
    if (kind == LD_CLOSED) kind = LD_BOX;
    f.brick(s0, s1, -w, w, hd - .10f, hd, trim * .55f);
    if (kind == LD_BOX) {
        hull(f, { { s0, top, w, .05f }, { s1, top, w, .05f } }, {}, hd, col);
        if (f.fine) {
            int n = tmin(16, tmax(2, (int)(L / .9f)));
            for (int i = 0; i <= n; i++) f.both(lerpf(s0, s1 - .05f, i / (float)n), lerpf(s0 + .05f, s1, i / (float)n), w, w + .025f, hd, top - .05f, col * .88f);
            f.brick(s0 - .02f, s0, -.012f, .012f, hd + .08f, top - .1f, trim * .3f);
            for (int two = 0; two < 2; two++) bar(f.m, f.at(s0 - .05f, two ? .16f : -.16f, hd + .1f), f.at(s0 - .05f, two ? .16f : -.16f, top - .12f), .015f, 4, trim);
        }
    } else if (kind == LD_COACH) {
        float mid = hd + T * .42f;
        hull(f, { { s0, mid, w, .02f }, { s1, mid, w, .02f } }, {}, hd - .15f, col);
        cabin(f, s0, s1, -w, w, mid, top, .02f, .02f, w * .05f, tmax(2, tmin(16, (int)(L / 1.25f))), col, trim, glass, lit, true);
        if (f.fine) f.both(s0 + .1f, s1 - .1f, w, w + .015f, mid - .16f, mid - .09f, trim);
    } else if (kind == LD_TANK) {
        float rad = tmin(w * .97f, T * .5f), h = hd + rad + .06f;
        f.loop(f.at(s0 + rad * .24f, 0, h), f.at(s1 - rad * .24f, 0, h), rad, col, f.fine ? 20 : 9);
        for (int i = 0; i < 3; i++) {
            float s = lerpf(s0 + L * .14f, s1 - L * .14f, i / 2.0f);
            f.m.tube(f.at(s - .04f, 0, h), f.at(s + .04f, 0, h), rad * 1.015f, rad * 1.015f, f.fine ? 20 : 9, trim * .8f, false);
            f.brick(s - .08f, s + .08f, -w * .7f, w * .7f, hd, h - rad * .6f, trim * .6f);
        }
        f.m.tube(f.at((s0 + s1) * .5f, 0, h + rad * .95f), f.at((s0 + s1) * .5f, 0, h + rad + .14f), .24f, .22f, f.fine ? 10 : 6, trim);
        if (f.fine) {
            f.brick(s0 + L * .15f, s1 - L * .15f, -.18f, .18f, h + rad + .01f, h + rad + .04f, trim * .7f);
            for (int two = 0; two < 2; two++) bar(f.m, f.at(s0 + L * .3f + two * .3f, w, hd), f.at(s0 + L * .3f + two * .3f, rad * .45f, h + rad * .92f), .016f, 4, trim);
            for (int i = 1; i < 6; i++) bar(f.m, f.at(s0 + L * .3f, lerpf(w, rad * .45f, i / 6.0f), lerpf(hd, h + rad * .92f, i / 6.0f)), f.at(s0 + L * .3f + .3f, lerpf(w, rad * .45f, i / 6.0f), lerpf(hd, h + rad * .92f, i / 6.0f)), .013f, 4, trim);
        }
    } else if (kind == LD_FLAT) {
        f.brick(s0, s1, -w, w, hd, hd + .05f, col);
        f.brick(s1 - .07f, s1, -w, w, hd + .05f, tmin(top, hd + .9f), trim * .8f);
        if (f.fine)
            for (int i = 0; i < 6; i++) f.both(lerpf(s0 + .1f, s1 - .2f, i / 5.0f), lerpf(s0 + .16f, s1 - .14f, i / 5.0f), w - .02f, w + .03f, hd - .12f, hd + .07f, trim);
    } else if (kind == LD_LOGS) {
        int stakes = tmax(2, tmin(5, (int)(L / 2)));
        for (int i = 0; i < stakes; i++) f.both(lerpf(s0 + .2f, s1 - .28f, i / (float)(stakes - 1)), lerpf(s0 + .28f, s1 - .2f, i / (float)(stakes - 1)), w - .08f, w, hd, top, trim * .7f);
        float rad = clampf(w * .2f, .08f, .30f);
        int row = tmax(1, (int)((w * 2 - .16f) / (rad * 2)));
        for (int j = 0; j < 9 && hd + rad + j * rad * 1.75f < top - rad * .4f; j++)
            for (int i = 0; i < row - (j & 1); i++) {
                float u = (i - (row - (j & 1) - 1) * .5f) * rad * 2, h = hd + rad + j * rad * 1.75f, k = rad * r(.78f, 1.0f), e = r(0, .35f), e2 = r(0, .35f);
                vec3 bark = V(.36f, .27f, .19f) * r(.8f, 1.2f);
                f.m.tube(f.at(s0 + e, u, h), f.at(s1 - e2, u, h), k, k * .9f, f.fine ? 9 : 5, bark, false);
                f.m.tube(f.at(s0 + e - .004f, u, h), f.at(s1 - e2 + .004f, u, h), k * .97f, k * .87f, f.fine ? 9 : 5, V(.74f, .58f, .38f), true);
            }
    } else if (kind == LD_TIPPER) {
        float in = tmin(.25f, L * .08f), wt = w, wb = w * .82f, t = .06f;
        auto side = [&](float sa, float ua, float sb, float ub, float sc, float uc, float sd, float ud, vec3 out) {
            f.sheet(f.at(sa, ua, hd), f.at(sb, ub, hd), f.at(sc, uc, top), f.at(sd, ud, top), col, out);
            f.sheet(f.at(sa, ua, hd) - out * t, f.at(sb, ub, hd) - out * t, f.at(sc, uc, top) - out * t, f.at(sd, ud, top) - out * t, col * .7f, -out);
        };
        side(s0 + in, -wb, s1 - in, -wb, s1, -wt, s0, -wt, -f.R);
        side(s0 + in, wb, s1 - in, wb, s1, wt, s0, wt, f.R);
        side(s0 + in, -wb, s0 + in, wb, s0, wt, s0, -wt, -f.F);
        side(s1 - in, -wb, s1 - in, wb, s1, wt, s1, -wt, f.F);
        f.both(s0, s1, wt - .06f, wt + .03f, top - .07f, top + .02f, col * .85f);
        f.brick(s0 - .03f, s0 + .06f, -wt, wt, top - .07f, top + .02f, col * .85f);
        f.brick(s1 - .06f, s1 + .03f, -wt, wt, top - .07f, top + .02f, col * .85f);
        if (f.fine) {
            int n = tmax(2, tmin(10, (int)(L / .8f)));
            for (int i = 0; i <= n; i++)
                for (int two = 0; two < 2; two++) {
                    float g = two ? 1.0f : -1.0f, s = lerpf(s0 + in, s1 - in, i / (float)n);
                    f.beam(f.at(s, g * wb, hd), f.at(s, g * wt, top - .06f), .07f, .07f, .07f, .07f, col * .85f);
                }
        }
        vec3 heap = coal ? V(.09f, .09f, .10f) : V(.45f, .36f, .25f);
        f.m.ball(f.at((s0 + s1) * .5f, 0, top - T * .28f), f.F.x * f.F.x > .5f ? V(L * .47f, T * .45f, w * .93f) : V(w * .93f, T * .45f, L * .47f), f.fine ? 14 : 8, f.fine ? 8 : 4, heap, .16f, f.seed + 9);
    } else { // crates
        for (int i = 0; i < 4; i++) f.both(lerpf(s0, s1 - .06f, i / 3.0f), lerpf(s0 + .06f, s1, i / 3.0f), w - .05f, w, hd, hd + tmin(T, .7f), trim * .7f);
        for (int j = 0; j < 2; j++) f.both(s0, s1, w - .02f, w + .01f, hd + tmin(T, .7f) * (.35f + .4f * j), hd + tmin(T, .7f) * (.55f + .4f * j), col);
        float s = s0 + .15f;
        for (int i = 0; i < 12 && s < s1 - .3f; i++) {
            float l = tmin(r(.5f, 1.3f), s1 - .1f - s), h = tmax(.2f, T * r(.4f, 1.0f)), e = w * r(.55f, .9f), u = (w * .95f - e) * r(-1, 1);
            vec3 c = r() < .3f ? V(.35f, .40f, .30f) : V(.60f, .46f, .30f);
            c = c * r(.75f, 1.15f);
            f.brick(s, s + l, u - e, u + e, hd, hd + h, c);
            if (f.fine)
                for (int k = 0; k < 2; k++) f.brick(s - .015f, s + l + .015f, u - e - .015f, u + e + .015f, hd + h * (.18f + .55f * k), hd + h * (.28f + .55f * k), c * .8f);
            s += l + r(.05f, .3f);
        }
    }
}
// Bent, sunk and tipped over a little, and put where it belongs. down: shift it until its lowest point is on the ground.
static void settle(Mold& in, Mold& out, float wreck, u32 seed, float size, bool down) {
    Rng r(seed, 77);
    float roll = wreck * r(-.16f, .16f), pitch = wreck * r(-.07f, .07f), lo = 1e9f, amp = wreck * tmin(.42f, size * .06f), often = 2.2f / tmax(1.0f, size * .28f);
    auto move = [&](vec3 p) {
        if (wreck < .01f) return p;
        vec3 q = p * often + V(60, 60, 60);
        p += V(noise(q, seed + 1) - .5f, (noise(q, seed + 2) - .62f) * smooth(.2f, 1.2f, p.y), noise(q, seed + 3) - .5f) * amp;
        return rotAxis(rotAxis(p, V(0, 0, 1), roll), V(1, 0, 0), pitch);
    };
    for (size_t i = 0; i + 2 < in.v.size(); i += 3) {
        vec3 p[3];
        for (int k = 0; k < 3; k++) {
            float* q = in.v[i + k].p;
            p[k] = move(V(q[0], q[1], q[2]));
            q[0] = p[k].x, q[1] = p[k].y, q[2] = p[k].z;
            lo = tmin(lo, p[k].y);
        }
        if (wreck < .01f || in.v[i].n[3] < 0) continue;
        vec3 n = norm(cross(p[1] - p[0], p[2] - p[0])), old = V(in.v[i].n[0], in.v[i].n[1], in.v[i].n[2]);
        if (dot(n, old) < 0) n = -n;
        for (int k = 0; k < 3; k++) in.v[i + k].n[0] = (int8_t)(n.x * 127), in.v[i + k].n[1] = (int8_t)(n.y * 127), in.v[i + k].n[2] = (int8_t)(n.z * 127);
    }
    if (down)
        for (Vtx& q : in.v) q.p[1] -= lo + wreck * .07f;
    out.v.insert(out.v.end(), in.v.begin(), in.v.end());
}

// ---- vehicles
static bool semi(const Made& q) { return (int)q.v[VE_LOAD] == LD_NONE && (int)q.v[VE_RUNS] != RUN_RAILS && (int)q.v[VE_TRAIL] > 0 && q.v[VE_NOSE] + q.v[VE_CAB] < .85f; }
static float vehicleFront(const Made& q) { // how far its front is from its middle, trailers and all
    float L = q.v[VE_LONG], back = -L * .5f, end = back, cb = L * (.5f - tmin(1.0f, q.v[VE_NOSE] + q.v[VE_CAB]));
    int n = (int)q.v[VE_TRAIL];
    if (n) end = (semi(q) ? cb - .45f - q.v[VE_TLEN] : back - 1.0f - q.v[VE_TLEN]) - (n - 1) * (q.v[VE_TLEN] + 1.0f);
    return (L * .5f - tmin(end, back)) * .5f;
}
static void vehicle(const Made& q, Mold& out, bool fine) {
    const float* v = q.v;
    Mold m;
    m.keep = out.keep;
    Rng r(q.seed);
    const float L = v[VE_LONG], w = v[VE_WIDE] * .5f, G = v[VE_GAP], H = tmax(v[VE_HIGH], G + .5f), Rd = v[VE_ROUND], wreck = v[VE_WRECK];
    const int load = (int)v[VE_LOAD], runs = (int)v[VE_RUNS], na = (int)v[VE_AXLES], gear = (int)v[VE_GEAR], stripe = (int)v[VE_STRIPE], nt = (int)v[VE_TRAIL];
    const bool rail = runs == RUN_RAILS, tracks = runs == RUN_TRACKS, wood = runs == RUN_WOOD, on = v[VE_LIGHTS] > .5f, boiler = gear == GE_BOILER && v[VE_NOSE] > .1f;
    Fab f(m, fine, q.seed, v[VE_RUST]);
    vec3 paint = q.c[0];
    static const u32 ANY[] = { 0xb23a30, 0x2f5c8c, 0xe4e2da, 0x26282c, 0x8c9398, 0x4c6b48, 0xc8a03c, 0x6c2c34, 0x7fa6b4, 0xb86a34, 0x55606c, 0xd6c8a8 };
    Rng own(q.seed, (int)(L * 1000) + (int)(H * 777)); // a van and a car with the same seed need not match
    if (own() < v[VE_ANY]) {
        u32 c = ANY[(int)(own() * 11.99f)];
        paint = V((c >> 16 & 255) / 255.0f, (c >> 8 & 255) / 255.0f, (c & 255) / 255.0f);
    }
    paint = paint * r(.93f, 1.05f);
    const vec3 second = q.c[1] * r(.95f, 1.04f), trim = q.c[2], DARK = V(.12f, .12f, .13f), glass = wreck > .35f ? V(.045f, .045f, .05f) : GLASS;
    const float R = v[VE_WHEEL] * .5f, Rb = rail || tracks ? R : R * v[VE_BACK], tw = wood ? .09f : rail ? .13f : clampf(R * .6f, .12f, .6f);
    const float front = L * .5f, back = -front, cf = front - v[VE_NOSE] * L, cb = tmax(back, cf - v[VE_CAB] * L);
    const bool flush = load == LD_TRUNK || load == LD_BED || load == LD_CLOSED || load == LD_TURRET, cab = cf - cb > .25f;
    float belt = G + (H - G) * lerpf(.60f, .42f, smooth(1.5f, 2.8f, H));
    const bool open = !rail && (tracks || wood || 2 * Rb > tmax(belt, G + .3f) * .95f);
    if (!rail && !open) belt = tmax(belt, 2 * tmax(R, Rb) * 1.08f + .12f);
    if (load == LD_TURRET) belt = G + (H - G) * .58f;
    if (cab) belt = tmin(belt, H - .25f);
    const float hw = open ? tmax(.15f, w - tw - .05f) : w, cut = lerpf(.03f, .17f, Rd) * tmin(1.0f, belt);
    f.o = f.F * (vehicleFront(q) - front);

    // where its wheels are
    struct Axle {
        float s, r;
    };
    std::vector<Axle> ax;
    if (rail && boiler) {
        for (int i = 0; i < na; i++) ax.push_back({ lerpf(back + L * .16f, front - L * .24f, na < 2 ? .5f : i / (float)(na - 1)), R });
        ax.push_back({ front - L * .07f, R * .5f });
    } else if (rail) {
        int each = tmax(1, na / 2);
        for (int two = 0; two < 2; two++)
            for (int i = 0; i < each; i++) ax.push_back({ (two ? front - L * .19f : back + L * .19f) + (i - (each - 1) * .5f) * R * 2.4f, R });
    } else if (!tracks) {
        if (na == 1) ax.push_back({ (back + cb) * .5f, Rb });
        else if (load == LD_TURRET)
            for (int i = 0; i < na; i++) ax.push_back({ lerpf(back + R * 1.4f, front - R * 1.4f, i / (float)(na - 1)), R });
        else {
            ax.push_back({ front - tmax(R * 1.35f, v[VE_NOSE] < .03f ? tmin(L * .2f, 2.6f) : tmin(L * .18f, 1.7f)), R });
            for (int i = 0; i < na - 1; i++) {
                float s = back + tmax(Rb * 1.2f, tmin(L * .2f, 2.9f)) + i * Rb * 2.25f;
                if (s < ax[0].s - R - Rb) ax.push_back({ s, Rb });
            }
        }
    }
    std::vector<vec3> arch;
    if (!open && !rail)
        for (const Axle& a : ax) arch.push_back(V(a.s, a.r, a.r * 1.15f));
    float deck = open ? tmax(G + .25f, tracks ? 2 * R * .8f : 0) : tmax(2 * tmax(R, Rb) + .08f, G + .2f);
    if (rail) deck = tmax(2 * (boiler ? tmin(R, .5f) : R) + .1f, G + .15f);
    const float hullGap = rail ? tmax(G, deck - .1f) : G;

    // body
    const float back0 = flush ? back : cb, hoodB = belt * .97f, hoodF = tmax(G + .2f, belt * lerpf(.90f, .76f, Rd));
    std::vector<Rib> k;
    float floor_ = tmax(G + .2f, belt * .7f);
    for (vec3 a : arch)
        if (a.x < cb) floor_ = tmax(floor_, a.y + a.z + .03f);
    floor_ = tmin(floor_, belt - .15f);
    if (load == LD_TRUNK) k.push_back({ back, belt * .90f, hw * (1 - .10f * Rd), cut }), k.push_back({ back + tmin(.35f, (cb - back) * .4f), belt * .985f, hw, cut });
    if (load == LD_BED) k.push_back({ back, floor_, hw, .02f }), k.push_back({ cb - .06f, floor_, hw, .02f }), k.push_back({ cb - .05f, belt, hw, cut });
    if (load == LD_CLOSED || load == LD_TURRET) k.push_back({ back, belt, hw, load == LD_TURRET ? .02f : cut * .5f });
    if (cb > back + .02f && load != LD_BED) k.push_back({ cb, belt, hw, cut });
    if (k.empty()) k.push_back({ back, belt, hw, cut });
    if (load == LD_TURRET) k.push_back({ front - L * tmax(.08f, v[VE_NOSE]), belt, hw, .02f }), k.push_back({ front, G + (belt - G) * .45f, hw, .02f });
    else if (boiler || front - cf < .06f) {
        k.push_back({ cf - .10f, belt, hw, cut });
        k.push_back({ cf, belt * .985f, hw * (1 - .06f * Rd), cut });
    } else {
        k.push_back({ cf, hoodB, hw, cut });
        k.push_back({ front - tmin(.3f, (front - cf) * .3f), hoodF, hw, cut });
        k.push_back({ front, lerpf(hoodF, G + (hoodF - G) * .8f, Rd), hw * (1 - .16f * Rd), cut });
    }
    std::vector<Rib> k2;
    for (const Rib& a : k)
        if (k2.empty() || a.s > k2.back().s + .005f) k2.push_back(a);
    const bool body = cab || flush || front - cf > .1f;
    if (body) {
        std::vector<vec3> mine;
        for (vec3 a : arch)
            if (a.x + a.z > back0) mine.push_back(a);
        hull(f, k2, mine, hullGap, paint);
        if (open && load == LD_TURRET) // over the tracks or wheels
            hull(f, { { back, belt, w, .03f }, { front - L * tmax(.08f, v[VE_NOSE]), belt, w, .03f }, { front - L * .03f, lerpf(2 * R, belt, .35f), w, .03f } }, {}, tmin(belt - .1f, 2 * R + .06f), paint);
    }
    if (!rail) f.brick(back + .12f, front - .15f, -hw * .4f, hw * .4f, tmax(.06f, tmin(G, deck - .3f)), tmax(.12f, tmin(G, deck - .3f)) + .16f, DARK);
    if (load == LD_BED) {
        f.both(back, cb - .03f, hw - .07f, hw, floor_ - .02f, belt, paint);
        f.brick(back, back + .06f, -hw + .07f, hw - .07f, floor_ - .02f, belt - .02f, paint);
        f.brick(back + .06f, cb - .04f, -hw + .07f, hw - .07f, floor_ - .01f, floor_ + .015f, DARK * 1.6f);
        if (fine)
            for (int i = 0; i < 7; i++) f.brick(back + .08f, cb - .06f, -hw * .8f + i * hw * .266f - .02f, -hw * .8f + i * hw * .266f + .02f, floor_, floor_ + .03f, DARK * 1.9f);
    }
    if (load == LD_CLOSED) hull(f, { { back, tmax(v[VE_LOADH], belt + .1f) - .04f, w * .97f, .09f }, { back + .1f, tmax(v[VE_LOADH], belt + .1f), w * .98f, .09f }, { cb + .03f, tmax(v[VE_LOADH], belt + .1f), w * .98f, .09f } }, {}, belt - .04f, second);

    // the nose of a steam engine
    if (boiler) {
        float low = rail ? deck : G + .2f, rad = tmin(hw * .72f, (H - low) * .30f), h = low + rad + (H - low) * .10f, s1 = front - (rail ? .25f : .1f);
        f.brick(cf - .1f, front, -hw * .62f, hw * .62f, low - .14f, low + .02f, DARK * 1.2f);
        f.loop(f.at(cf - .05f, 0, h), f.at(s1 - rad * .24f, 0, h), rad, paint, fine ? 18 : 8);
        for (int i = 0; i < 4; i++) {
            float s = lerpf(cf + .15f, s1 - rad * .5f, i / 3.0f);
            m.tube(f.at(s - .035f, 0, h), f.at(s + .035f, 0, h), rad * 1.02f, rad * 1.02f, fine ? 18 : 8, trim, false);
        }
        float cs = s1 - (s1 - cf) * .13f, ch = h + rad;
        m.tube(f.at(cs, 0, ch - .08f), f.at(cs, 0, tmax(ch + .3f, H + .1f)), rad * .19f, rad * .23f, fine ? 12 : 6, DARK);
        m.tube(f.at(cs, 0, tmax(ch + .3f, H + .1f) - .02f), f.at(cs, 0, tmax(ch + .3f, H + .1f) + .12f), rad * .32f, rad * .30f, fine ? 12 : 6, DARK * 1.3f);
        for (int i = 0; i < 2; i++) m.ball(f.at(lerpf(cf, s1, .32f + .28f * i), 0, ch), V(rad * .32f, rad * .5f, rad * .32f), fine ? 10 : 6, fine ? 6 : 4, i ? paint : V(.72f, .56f, .24f), 0, 1, .1f);
        m.tube(f.at(s1, 0, h), f.at(s1 + .05f, 0, h), rad * .55f, rad * .5f, fine ? 14 : 6, DARK * 1.5f);
        m.glow = on;
        m.tube(f.at(s1 - .05f, 0, ch + .12f), f.at(s1 + .16f, 0, ch + .12f), .13f, .15f, fine ? 10 : 5, on ? LAMP : V(.8f, .8f, .75f));
        m.glow = false;
        if (rail) { // rods between the wheels, cylinders, and a catcher in front
            f.both(ax[na - 1].s + R * 1.2f, ax[na - 1].s + R * 1.2f + .9f, hw * .62f, hw * .95f, deck - .45f, deck - .02f, DARK * 1.3f);
            for (int two = 0; two < 2; two++) {
                float u = (two ? 1.0f : -1.0f) * (.72f + tw), a = two ? .8f : 2.3f;
                vec3 d = f.way(cosf(a) * R * .45f, 0, sinf(a) * R * .45f);
                if (na > 1) f.beam(f.at(ax[0].s, u, R) + d, f.at(ax[na - 1].s, u, R) + d, .05f, .05f, .09f, .09f, V(.62f, .62f, .64f));
                f.beam(f.at(ax[na / 2].s, u + (two ? .06f : -.06f), R) + d, f.at(ax[na - 1].s + R * 1.2f + .3f, u + (two ? .06f : -.06f), deck - .24f), .05f, .05f, .08f, .08f, V(.55f, .55f, .57f));
            }
            for (int i = 0; i < (fine ? 9 : 5); i++) {
                float u = lerpf(-hw * .7f, hw * .7f, i / (fine ? 8.0f : 4.0f));
                f.beam(f.at(front - .05f, u * .5f, deck - .15f), f.at(front + .32f - fabsf(u) * .3f, u, .14f), .05f, .05f, .05f, .05f, trim * .8f);
            }
        }
    }

    // cab
    if (cab && load != LD_TURRET) {
        const bool toBack = cb - back < .3f;
        float sf = cf - (front - cf < .06f ? .06f : 0), len_ = cf - cb, slant = v[VE_SLANT] * (H - belt), tuck = hw * (H < 2.2f ? .07f + .09f * Rd : .03f);
        int n = tmax(1, tmin(16, (int)(len_ / 1.15f + .5f)));
        cabin(f, cb + (toBack ? .05f : .01f), sf, -hw + .02f, hw - .02f, belt - .01f, H, load == LD_TRUNK ? slant * 1.05f : .04f + (toBack ? slant * .3f : 0), slant * 1.5f, tuck, n, stripe == 2 ? second : paint, stripe == 2 ? second : paint, glass, on && len_ > 4, load <= LD_BED || toBack);
        if (fine && !boiler) {
            for (int i = 0; i <= n; i++) { // doors
                float s = lerpf(cb + .04f, cf - .08f, i / (float)n), lo = G + .14f;
                if (n > 4 && i != n && i != n - 1 && i != n / 2 && i != n / 2 + 1) continue;
                for (vec3 a : arch)
                    if (fabsf(s - a.x) < a.z) lo = tmax(lo, a.y + a.z + .02f);
                if (lo < belt - .1f) f.both(s - .009f, s + .009f, hw - .01f, hw + .004f, lo, belt - cut * .8f, DARK);
                if (i < n && n <= 4) f.both(s + .07f, s + .22f, hw - .01f, hw + .025f, belt - cut - .10f, belt - cut - .065f, trim * .8f);
            }
            for (int two = 0; two < 2; two++) { // mirrors
                float g = two ? 1.0f : -1.0f, s = cf - slant * .35f - .12f;
                f.beam(f.at(s, g * (hw - .05f), belt + .08f), f.at(s, g * (hw + .14f), belt + .12f), .04f, .04f, .03f, .03f, DARK);
                f.brick(s - .05f, s + .05f, tmin(g * (hw + .10f), g * (hw + .24f)), tmax(g * (hw + .10f), g * (hw + .24f)), belt + .05f, belt + (H > 2.2f ? .42f : .22f), H > 2.2f ? DARK : paint);
            }
        }
    }
    // what is painted on it
    if (stripe && body && fine) {
        float h1 = belt - cut - .02f, h0 = h1 - tmin(.18f, belt * .13f), s1 = boiler ? cf : tmin(front - .35f, tmax(cf, front - .6f)), s0 = back0 + .06f;
        if (stripe == 1) f.both(s0, s1, hw - .02f, hw + .006f, h0, h1, second);
        if (stripe == 3)
            for (int i = 0; s0 + i * .16f < s1 - .16f && i < 90; i++) {
                float h = i & 1 ? (h0 + h1) * .5f : h0;
                f.both(s0 + i * .16f, s0 + i * .16f + .16f, hw - .02f, hw + .006f, h, h + (h1 - h0) * .5f, second);
            }
    }
    // its face, and its back
    if (body && load != LD_TURRET) {
        const float fw = hw * (1 - .16f * Rd), fh = G + (hoodF - G) * .60f, sz = tmax(.07f, tmin(.14f, hw * .13f));
        if (!boiler) {
            const float nose = front - cf < .06f ? front : front;
            if (tracks || open) f.lit(nose - .02f, nose + .06f, fw * .45f, fw * .45f + sz * 1.4f, fh, fh + sz * 1.4f, LAMP * 1.0f, on);
            else f.lit(nose - .04f, nose + .02f, fw * .62f, fw * .94f, fh, fh + sz * 1.3f, on ? V(1, .93f, .75f) : V(1, 1, 1), on);
            f.brick(nose - .04f, nose + .012f, -fw * .52f, fw * .52f, fh - sz * .4f, fh + sz * 1.4f, DARK);
            if (fine)
                for (int i = 0; i < 4; i++) f.brick(nose, nose + .025f, -fw * .5f, fw * .5f, fh - sz * .3f + i * sz * .42f, fh - sz * .2f + i * sz * .42f, trim);
            if (!open) f.brick(nose - .10f, nose + .09f, -w * .97f, w * .97f, tmax(G, .1f) + .02f, tmax(G, .1f) + .02f + tmin(.24f, belt * .2f), H > 2.2f ? trim : mix(paint, DARK, .5f));
            if (fine && !open && !rail) f.brick(nose + .08f, nose + .10f, -.24f, .24f, tmax(G, .1f) + .06f, tmax(G, .1f) + .17f, V(.86f, .84f, .74f));
        }
        if (flush || cb - back < .3f) {
            float h = G + (belt - G) * .62f, bw = load == LD_TRUNK ? hw * (1 - .10f * Rd) : hw;
            f.lit(back - .015f, back + .03f, bw * .74f, bw * .97f, h, h + sz * 1.4f, V(.85f, .10f, .07f), on);
            if (!open) f.brick(back - .08f, back + .1f, -w * .97f, w * .97f, tmax(G, .1f) + .02f, tmax(G, .1f) + .02f + tmin(.22f, belt * .2f), H > 2.2f ? trim : mix(paint, DARK, .5f));
            if (fine && !rail && !open) f.brick(back - .10f, back - .08f, -.24f, .24f, tmax(G, .1f) + .06f, tmax(G, .1f) + .17f, V(.86f, .84f, .74f));
            if (fine && load == LD_CLOSED) f.brick(back - .012f, back + .02f, -.01f, .01f, G + .3f, v[VE_LOADH] - .1f, DARK);
        }
    }
    // what it carries on a frame of its own
    const bool pulls = semi(q);
    float ls1 = cb - .08f;
    if (!flush && ls1 - back > .3f) {
        const float fr = tmin(.35f, hw * .5f), lw = open && !wood ? hw : wood ? hw : w;
        f.both(back, cb, fr - .05f, fr + .05f, deck - .34f, deck - .10f, DARK * 1.3f);
        cargo(f, load, back, ls1, deck, lw, v[VE_LOADH], second, trim, r, on, boiler, glass);
        if (!rail && !wood) {
            f.lit(back - .03f, back + .01f, w * .66f, w * .9f, deck - .26f, deck - .12f, V(.85f, .10f, .07f), on);
            f.brick(back - .02f, back + .05f, -w * .92f, w * .92f, deck - .30f, deck - .10f, trim * .6f);
        }
        if (!open && !rail && ax.size() > 1 && ls1 - (ax[1].s + ax[1].r) > 1.6f && !pulls) f.loop(f.at(cb - 1.35f, w * .74f, deck - .42f), f.at(cb - .45f, w * .74f, deck - .42f), .24f, trim * .9f);
        if (pulls) m.tube(f.at((back + cb) * .5f - .1f, 0, deck - .1f), f.at((back + cb) * .5f - .1f, 0, deck + .06f), .5f, .48f, fine ? 14 : 7, DARK * 1.4f);
    }
    if (wood && !cab && na == 1) // to be pulled by something with legs
        for (int two = 0; two < 2; two++) bar(m, f.at(front - .1f, (two ? 1 : -1) * hw * .8f, deck - .06f), f.at(front + tmin(1.6f, L * .6f), (two ? 1 : -1) * hw * .7f, .06f), .035f, fine ? 6 : 4, trim);

    // wheels
    auto pair = [&](float s, float rad, bool twin, const vec3& hub) {
        float u = rail ? .72f : w - tw * .5f - (open ? 0 : .012f);
        for (int two = 0; two < 2; two++) {
            float g = two ? 1.0f : -1.0f;
            Fab f2 = f;
            if (wreck > .3f && !rail && rnd01(r.s) < wreck * .45f) { // this one is gone: just the drum it sat on
                m.tube(f.at(s, g * (u - tw), rad), f.at(s, g * u, rad), rad * .4f, rad * .4f, fine ? 10 : 6, V(.33f, .20f, .13f));
                continue;
            }
            f2.wheel(s, g * u, rad, rad, tw, g, hub, runs);
            if (twin) f2.wheel(s, g * (u - tw * 1.12f), rad, rad, tw, g, hub, runs);
        }
        rod(m, f.at(s, -u, rad), f.at(s, u, rad), rail ? .07f : .05f, rail ? .07f : .05f, fine ? 6 : 3, DARK * 1.2f);
    };
    const vec3 hub = open && !wood ? second : trim;
    for (size_t i = 0; i < ax.size(); i++) pair(ax[i].s, ax[i].r, runs == RUN_TWIN && i > 0, rail && boiler ? second : hub);
    if (rail && !boiler) // the frames they turn in
        for (int two = 0; two < 2; two++) {
            float s = two ? front - L * .19f : back + L * .19f, l = tmax(1, na / 2) * R * 1.35f + .15f;
            f.both(s - l, s + l, .72f + tw * .55f, .72f + tw * .55f + .09f, R * .75f, R * 1.45f, DARK * 1.5f);
            f.brick(s - .3f, s + .3f, -.8f, .8f, R * 1.2f, hullGap, DARK);
        }
    if (rail)
        for (int two = 0; two < 2; two++) { // buffers
            float s = two ? front : back, g = two ? 1.0f : -1.0f;
            if (two && boiler) continue;
            for (int k3 = 0; k3 < 2; k3++) m.tube(f.at(s, (k3 ? 1 : -1) * w * .6f, deck - .12f), f.at(s + g * .3f, (k3 ? 1 : -1) * w * .6f, deck - .12f), .07f, .16f, fine ? 8 : 5, DARK * 1.5f);
        }
    if (tracks)
        for (int two = 0; two < 2; two++) f.track(back + L * .02f, front - L * .02f, two ? w - tw : -w, two ? w : -w + tw, 2 * R, load == LD_TURRET ? paint : second);
    if (open && !tracks && !wood && body) // mudguards
        for (size_t i = 1; i < ax.size(); i++)
            for (int two = 0; two < 2; two++)
                for (int j = 0; j < 6; j++) {
                    float g = (two ? 1.0f : -1.0f) * (w - tw * .5f), a0 = PI * (.12f + .13f * j), a1 = a0 + PI * .13f, rr = ax[i].r * 1.10f;
                    f.beam(f.at(ax[i].s + cosf(a0) * rr, g, ax[i].r + sinf(a0) * rr), f.at(ax[i].s + cosf(a1) * rr, g, ax[i].r + sinf(a1) * rr), tw * 1.05f, tw * 1.05f, .035f, .035f, paint);
                }

    // extras
    const float roofB = cab ? cb + .15f : back + .1f, roofF = cab ? cf - v[VE_SLANT] * (H - belt) * 1.5f - .15f : front - .2f, roofM = (roofB + roofF) * .5f;
    if (gear == GE_RACK && cab) {
        f.both(roofB, roofF, hw * .72f, hw * .72f + .04f, H + .10f, H + .14f, DARK);
        for (int i = 0; i < 4; i++) f.brick(lerpf(roofB, roofF - .04f, i / 3.0f), lerpf(roofB + .04f, roofF, i / 3.0f), -hw * .74f, hw * .74f, H + .06f, H + .10f, DARK);
        for (int i = 0; i < 4; i++) {
            float l = (roofF - roofB) * r(.16f, .3f), s = lerpf(roofB + .03f, roofF - l - .03f, r()), u = r(-.35f, .1f) * hw;
            f.brick(s, s + l, u - hw * .25f, u + hw * .5f, H + .10f, H + .14f + r(.1f, .32f), V(r(.3f, .6f), r(.25f, .42f), r(.18f, .35f)));
        }
    }
    if (gear == GE_FLASH && cab) {
        f.brick(roofF - .32f, roofF - .02f, -hw * .6f, hw * .6f, H - .01f, H + .05f, DARK);
        m.glow = on;
        f.brick(roofF - .30f, roofF - .04f, -hw * .58f, -.06f, H + .05f, H + .17f, V(.92f, .12f, .10f));
        f.brick(roofF - .30f, roofF - .04f, .06f, hw * .58f, H + .05f, H + .17f, V(.15f, .32f, .95f));
        m.glow = false;
    }
    if (gear == GE_STACKS) {
        bool side = open || !cab || rail;
        for (int two = 0; two < (side ? 1 : 2); two++) {
            float u = side ? hw * .5f : (two ? 1 : -1) * (hw - .12f), s = side ? cf + (front - cf) * .55f : cb - .12f, h = side ? tmin(hoodF, belt) - .05f : deck - .1f;
            m.tube(f.at(s, u, h), f.at(s, u, H + .25f), .065f, .065f, fine ? 10 : 5, trim * .9f);
            m.tube(f.at(s, u, lerpf(h, H, .3f)), f.at(s, u, lerpf(h, H, .75f)), .10f, .10f, fine ? 10 : 5, trim * .7f);
        }
    }
    if (gear == GE_BARS) {
        f.wheel(back - .12f, 0, belt * .82f, R * .9f, tw, 1, hub, RUN_TIRES);
        for (int two = 0; two < 2; two++) bar(m, f.at(front + .12f, (two ? 1 : -1) * hw * .42f, G + .05f), f.at(front + .12f, (two ? 1 : -1) * hw * .42f, hoodF + .05f), .03f, fine ? 6 : 4, DARK);
        for (int i = 0; i < 2; i++) bar(m, f.at(front + .12f, -hw * .8f, lerpf(G + .15f, hoodF, i * .9f)), f.at(front + .12f, hw * .8f, lerpf(G + .15f, hoodF, i * .9f)), .03f, fine ? 6 : 4, DARK);
        if (cab) {
            f.brick(roofF - .1f, roofF, -hw * .7f, hw * .7f, H, H + .05f, DARK);
            f.lit(roofF - .06f, roofF + .05f, hw * .2f, hw * .55f, H + .05f, H + .19f, LAMP, on);
        }
    }
    if (gear == GE_SIGN && cab) {
        m.glow = on;
        f.brick(roofM - .10f, roofM + .10f, -.30f, .30f, H, H + .17f, V(.95f, .90f, .72f));
        m.glow = false;
        if (fine) f.brick(roofM - .105f, roofM + .105f, -.20f, .20f, H + .05f, H + .12f, DARK);
    }
    if (gear == GE_LADDER) {
        float h = tmax(H, flush || !cab ? v[VE_LOADH] : tmax(H, v[VE_LOADH])) + .14f, s0 = back + .1f, s1 = cf - .5f;
        for (int two = 0; two < 2; two++) f.brick(s0, s1, two ? .22f : -.27f, two ? .27f : -.22f, h, h + .10f, trim);
        int n = fine ? tmin(24, (int)((s1 - s0) / .33f)) : 5;
        for (int i = 0; i < n; i++) bar(m, f.at(lerpf(s0, s1, (i + .5f) / n), -.24f, h + .05f), f.at(lerpf(s0, s1, (i + .5f) / n), .24f, h + .05f), .02f, 4, trim);
        for (int i = 0; i < 2; i++) f.brick(lerpf(s0, s1 - .2f, i * .8f + .1f), lerpf(s0, s1 - .2f, i * .8f + .1f) + .12f, -.32f, .32f, h - .2f, h, DARK);
    }
    if (load == LD_TURRET) {
        float ts = back + L * .52f, tr = hw * (open ? .92f : .72f), th = H - belt, a = r(-.35f, .35f);
        Fab t = f.turned(ts, 0, belt, a);
        hull(t, { { -tr * 1.15f, th * .8f, tr * .7f, .06f }, { -tr * .5f, th, tr, .10f }, { tr * .35f, th, tr * .92f, .10f }, { tr * 1.1f, th * .62f, tr * .45f, .06f } }, {}, .02f, paint * .97f);
        m.tube(t.at(tr * .8f, 0, th * .42f), t.at(tr * 1.3f, 0, th * .44f), .16f, .13f, fine ? 12 : 6, DARK * 1.6f);
        m.tube(t.at(tr * .8f, 0, th * .42f), t.at(tr + L * .42f, 0, th * .42f + L * .012f), .075f, .06f, fine ? 10 : 5, paint * .85f);
        m.tube(t.at(tr + L * .40f, 0, th * .42f + L * .0115f), t.at(tr + L * .44f, 0, th * .42f + L * .0125f), .095f, .095f, fine ? 10 : 5, DARK * 1.4f);
        m.tube(t.at(-tr * .25f, tr * .4f, th - .02f), t.at(-tr * .25f, tr * .4f, th + .12f), .30f, .27f, fine ? 12 : 6, paint * .9f);
        bar(m, t.at(-tr * .9f, -tr * .5f, th * .8f), t.at(-tr * 1.1f, -tr * .5f, th * .8f + 1.6f), .012f, 4, DARK);
        if (fine) f.both(back + L * .08f, back + L * .32f, w - tw, w - .06f, belt, belt + .22f, second);
        if (stripe && fine) t.both(-tr * .45f, -tr * .1f, tr * .97f, tr + .01f, th * .35f, th * .7f, second);
    }

    // trailers
    const float TL = v[VE_TLEN];
    float at = pulls ? cb - .45f : back - 1.0f;
    static const int GOODS[] = { LD_BOX, LD_TANK, LD_LOGS, LD_TIPPER, LD_CRATES, LD_BOX };
    for (int i = 0; i < nt; i++) {
        float s1 = at, s0 = at - TL, tr = rail && boiler ? tmin(R, .45f) : R, h = pulls && i == 0 ? tmax(deck + .16f, 2 * tr + .1f) : rail ? 2 * tr + .1f : wood ? G + .3f : 2 * tr + .08f, tall = tmax(v[VE_LOADH], h + .3f);
        int what = (int)v[VE_CARGO];
        vec3 col = second;
        if (rail && what != LD_COACH && nt > 2 && i) what = GOODS[(int)(r() * 5.99f)];
        if (rail && what != LD_COACH && nt > 2) col = mix(second, V(r(.3f, .6f), r(.25f, .4f), r(.2f, .4f)), .6f);
        f.both(s0, s1, .30f, .42f, h - .32f, h - .10f, DARK * 1.3f);
        cargo(f, what, s0, s1, h, wood ? hw : w, tall, col, trim, r, on, false, glass);
        if (!pulls || i) f.brick(s1, s1 + 1.0f, -.05f, .05f, h - .30f, h - .20f, DARK * 1.4f);
        if (rail) {
            for (int two = 0; two < 2; two++) {
                float s = two ? s1 - TL * .17f : s0 + TL * .17f;
                for (int j = 0; j < 2; j++) pair(s + (j ? 1 : -1) * tr * 1.2f, tr, false, trim);
                f.both(s - tr * 2.2f, s + tr * 2.2f, .72f + tw * .55f, .72f + tw * .55f + .08f, tr * .75f, tr * 1.4f, DARK * 1.5f);
            }
        } else {
            int n = TL > 8 ? 3 : TL > 5 ? 2 : 1;
            for (int j = 0; j < n; j++) pair((n == 1 ? (s0 + s1) * .5f - TL * .06f : s0 + tr * 1.5f + TL * .05f) + j * tr * 2.25f, tr, runs == RUN_TWIN, trim);
            if (pulls && !i)
                for (int two = 0; two < 2; two++) f.brick(s1 - 2.7f, s1 - 2.55f, two ? w * .6f : -w * .6f - .12f, two ? w * .6f + .12f : -w * .6f, .28f, h - .1f, trim * .7f);
            f.lit(s0 - .03f, s0 + .01f, w * .7f, w * .94f, h - .26f, h - .12f, V(.85f, .10f, .07f), on);
            f.brick(s0 - .02f, s0 + .04f, -w * .95f, w * .95f, h - .30f, h - .10f, trim * .6f);
        }
        at = s0 - 1.0f;
    }
    settle(m, out, wreck, q.seed, L, true);
}

// ---- machines
static const char* const STANDS[] = { "tracks", "wheels", "concrete slab", "four legs", "lattice tower", "tube tower" };
static const char* const HOUSES[] = { "none", "engine house", "engine house and cab", "cab", "open cab", "rounded housing" };
static const char* const ARMS[] = { "none", "digger arm", "crane jib", "nodding beam", "lifting arms", "upright mast", "rotor", "conveyor" };
static const char* const TOOLS[] = { "none", "bucket", "hook", "blade", "claw", "hammer", "forks", "reel", "drill", "magnet" };
enum { ON_TRACKS, ON_WHEELS, ON_SLAB, ON_LEGS, ON_LATTICE, ON_TUBE };
enum { HO_NONE, HO_ENGINE, HO_BOTH, HO_CAB, HO_OPEN, HO_ROUND };
enum { AR_NONE, AR_BOOM, AR_JIB, AR_NOD, AR_LIFT, AR_MAST, AR_ROTOR, AR_BELT };
enum { TO_NONE, TO_BUCKET, TO_HOOK, TO_BLADE, TO_CLAW, TO_HAMMER, TO_FORKS, TO_REEL, TO_DRILL, TO_MAGNET };
enum { MC_ON, MC_LONG, MC_WIDE, MC_UP, MC_HOUSE, MC_HLONG, MC_HHIGH, MC_TURN, MC_ARM, MC_REACH, MC_RAISE, MC_BEND, MC_BLADES, MC_TOOL, MC_SIZE, MC_BACK, MC_PIPES, MC_RAIL, MC_BANDS, MC_RUST, MC_WRECK, MC_LIGHTS };
static const Knob MACHINE[] = {
    { "stands on", 0, 5, 1, "foot", STANDS },
    { "length of it, m", .5f, 20, .1f, 0, 0 },
    { "width of it, m", .4f, 14, .1f, 0, 0 },
    { "height of it, m", .15f, 90, .05f, 0, 0 },
    { "house", 0, 5, 1, "house", HOUSES },
    { "length of the house, m", .5f, 16, .1f, 0, 0 },
    { "height of the house, m", .3f, 6, .05f, 0, 0 },
    { "turned, degrees", -180, 180, 1, 0, 0 },
    { "arm", 0, 7, 1, "arm", ARMS },
    { "reach, m", .5f, 70, .1f, 0, 0 },
    { "raised, degrees", -20, 85, 1, 0, 0 },
    { "bent, degrees", -20, 160, 1, 0, 0 },
    { "blades of a rotor", 2, 18, 1, 0, 0 },
    { "tool", 0, 9, 1, 0, TOOLS },
    { "size of the tool, m", .2f, 8, .05f, 0, 0 },
    { "counterweight", 0, 1, .01f, "looks", 0 },
    { "pipes and stacks", 0, 8, 1, 0, 0 },
    { "ladders and railings", 0, 1, 1, 0, NOYES },
    { "warning stripes", 0, 1, 1, 0, NOYES },
    { "rust and dirt", 0, 1, .01f, 0, 0 },
    { "wrecked", 0, 1, .01f, 0, 0 },
    { "lights on", 0, 1, 1, 0, NOYES },
};
// A tool at the end of an arm. p in s, u, h of f; to: which way the arm goes there, as an angle up from forward.
static void toolAt(Fab& f, int tool, float s, float u, float h, float to, float z, vec3 col, vec3 steel) {
    Mold& m = f.m;
    const bool fine = f.fine;
    auto turnedIn = [&](float a, float d) { return f.at(s + cosf(a) * d, u, h + sinf(a) * d); };
    if (tool == TO_BUCKET) {
        bool dig = to < -.35f; // a digger's looks back at it, a loader's looks ahead
        float rad = z * .5f, half = dig ? z * .55f : z * 1.15f, face = dig ? to + PI * -.62f : .55f, cs = s + (dig ? cosf(to) * rad * .9f : rad * .8f), ch = h + (dig ? sinf(to) * rad * .9f : rad * .15f);
        const int n = fine ? 9 : 5;
        auto P = [&](int i, float k, float uu) {
            float a = face + 1.05f + (2 * PI - 2.1f) * i / n;
            return f.at(cs + cosf(a) * rad * k, u + uu, ch + sinf(a) * rad * k);
        };
        for (int i = 0; i < n; i++) {
            float a = face + 1.05f + (2 * PI - 2.1f) * (i + .5f) / n;
            vec3 o = f.way(cosf(a), 0, sinf(a));
            f.sheet(P(i, 1, -half), P(i + 1, 1, -half), P(i + 1, 1, half), P(i, 1, half), col, o);
            f.sheet(P(i, .9f, -half), P(i + 1, .9f, -half), P(i + 1, .9f, half), P(i, .9f, half), col * .55f, -o);
            for (int two = 0; two < 2; two++) {
                float e = two ? half : -half;
                m.tri(f.at(cs, u + e, ch), P(i, 1, e), P(i + 1, 1, e), f.worn(col * .92f, P(i, 1, e)), f.R * (two ? 1.0f : -1.0f));
                m.tri(f.at(cs, u + e * .96f, ch), P(i, 1, e * .96f), P(i + 1, 1, e * .96f), col * .5f, f.R * (two ? -1.0f : 1.0f));
            }
        }
        int lip = dig ? 0 : n; // teeth on the lower lip
        vec3 e0 = P(lip, 1, -half), e1 = P(lip, 1, half), d = norm(P(lip, 1, 0) - P(lip ? lip - 1 : 1, 1, 0));
        int teeth = fine ? 6 : 3;
        for (int i = 0; i < teeth; i++) {
            vec3 t = mix(e0, e1, (i + .5f) / teeth);
            f.beam(t - d * (z * .05f), t + d * (z * .15f), z * .10f, z * .04f, z * .07f, z * .02f, steel);
        }
    } else if (tool == TO_HOOK) {
        float b = z * .45f;
        f.brick(s - b * .28f, s + b * .28f, u - b * .5f, u + b * .5f, h - b, h, V(.85f, .66f, .12f));
        f.brick(s - b * .30f, s + b * .30f, u - b * .52f, u + b * .52f, h - b * .62f, h - b * .38f, V(.12f, .12f, .12f));
        vec3 was = f.at(s, u, h - b);
        for (int i = 0; i <= 7; i++) {
            float a = PI * .5f - i * PI * 1.45f / 7;
            vec3 p = f.at(s, u + cosf(a) * b * .42f, h - b * 1.62f + sinf(a) * b * .42f);
            rod(m, was, p, b * .11f, b * .11f, fine ? 6 : 4, steel, true);
            was = p;
        }
    } else if (tool == TO_BLADE) {
        const int n = fine ? 7 : 4;
        float half = z * .5f, tall = z * .30f;
        auto P = [&](int i, float uu, float t) {
            float k = i / (float)n * 2 - 1;
            return f.at(s + tall * .12f + k * k * tall * .28f - t, u + uu, h - tall * .5f + (k * .5f + .5f) * tall);
        };
        for (int i = 0; i < n; i++) {
            f.sheet(P(i, -half, 0), P(i, half, 0), P(i + 1, half, 0), P(i + 1, -half, 0), i ? col * .95f : steel, f.F);
            f.sheet(P(i, -half, .06f), P(i, half, .06f), P(i + 1, half, .06f), P(i + 1, -half, .06f), col * .75f, -f.F);
        }
        for (int two = 0; two < 2; two++) f.brick(s - .02f, s + tall * .42f, u + (two ? half : -half - .05f), u + (two ? half + .05f : -half), h - tall * .5f, h + tall * .5f, col * .9f);
    } else if (tool == TO_CLAW) {
        m.tube(turnedIn(to, 0), turnedIn(to, z * .22f), z * .16f, z * .20f, fine ? 12 : 6, col);
        vec3 c = turnedIn(to, z * .22f), d = f.way(cosf(to), 0, sinf(to)), a = f.R, b = cross(d, a);
        for (int i = 0; i < 5; i++) {
            vec3 o = a * cosf(i * 2 * PI / 5 + .3f) + b * sinf(i * 2 * PI / 5 + .3f), p[4] = { c + o * (z * .14f), c + o * (z * .46f) + d * (z * .20f), c + o * (z * .44f) + d * (z * .50f), c + o * (z * .12f) + d * (z * .74f) };
            for (int j = 0; j < 3; j++) rod(m, p[j], p[j + 1], z * (.055f - .012f * j), z * (.043f - .014f * j), fine ? 6 : 4, f.worn(steel, p[j]), true);
        }
    } else if (tool == TO_HAMMER) {
        f.beam(turnedIn(to, 0), turnedIn(to, z * .62f), z * .30f, z * .26f, z * .30f, z * .26f, col);
        rod(m, turnedIn(to, z * .6f), turnedIn(to, z * .92f), z * .07f, z * .07f, fine ? 8 : 5, steel);
        rod(m, turnedIn(to, z * .92f), turnedIn(to, z * 1.08f), z * .07f, z * .008f, fine ? 8 : 5, steel);
    } else if (tool == TO_FORKS) {
        f.brick(s, s + .06f, u - z * .42f, u + z * .42f, h, h + z * .42f, V(.14f, .14f, .15f));
        for (int two = 0; two < 2; two++) {
            float c = u + (two ? 1 : -1) * z * .25f;
            f.brick(s + .06f, s + .11f, c - z * .05f, c + z * .05f, h - .04f, h + z * .45f, steel);
            f.beam(f.at(s + .08f, c, h - .02f), f.at(s + z, c, h - .03f), z * .10f, z * .08f, .05f, .02f, steel);
        }
    } else if (tool == TO_REEL) {
        float half = z * .5f, rad = z * .11f, cs = s + rad * 1.5f, ch = h + rad * .7f;
        f.brick(s - .05f, s + .08f, u - half, u + half, h - rad * .8f, h + rad * 1.2f, col);
        f.brick(s, s + rad * 2.2f, u - half, u + half, h - rad * .95f, h - rad * .75f, col * .8f);
        for (int two = 0; two < 2; two++) f.brick(s, s + rad * 2.9f, u + (two ? half : -half - .06f), u + (two ? half + .06f : -half), h - rad * .95f, h + rad * .5f, col);
        const int n = 6;
        bar(m, f.at(cs, u - half, ch), f.at(cs, u + half, ch), rad * .10f, fine ? 8 : 4, steel);
        for (int i = 0; i < n; i++) {
            float a = i * 2 * PI / n + .2f, ds = cosf(a) * rad, dh = sinf(a) * rad;
            f.beam(f.at(cs + ds, u - half * .97f, ch + dh), f.at(cs + ds, u + half * .97f, ch + dh), .05f, .05f, .05f, .05f, steel);
            for (int j = 0; j < 4; j++) bar(m, f.at(cs, u + half * (j / 1.5f - 1) * .95f, ch), f.at(cs + ds, u + half * (j / 1.5f - 1) * .95f, ch + dh), .02f, 3, steel);
        }
    } else if (tool == TO_DRILL) {
        vec3 d = f.way(cosf(to), 0, sinf(to)), a = f.R, b = cross(d, a), o = turnedIn(to, 0);
        rod(m, o, o + d * z, z * .035f, z * .03f, fine ? 8 : 4, steel, true);
        const int n = fine ? 48 : 16;
        for (int i = 0; i < n; i++) {
            float t0 = i / (float)n, t1 = (i + 1) / (float)n, tr = z * .11f, turns = 4 * 2 * PI;
            vec3 e0 = a * cosf(t0 * turns) + b * sinf(t0 * turns), e1 = a * cosf(t1 * turns) + b * sinf(t1 * turns), p0 = o + d * (z * (.12f + .86f * t0)), p1 = o + d * (z * (.12f + .86f * t1));
            m.quad(p0, p1, p1 + e1 * tr, p0 + e0 * tr, steel, d);
            m.quad(p0 + d * .01f, p1 + d * .01f, p1 + e1 * tr + d * .01f, p0 + e0 * tr + d * .01f, steel * .8f, -d);
        }
    } else if (tool == TO_MAGNET) {
        m.tube(f.at(s, u, h - z * .24f), f.at(s, u, h - z * .06f), z * .5f, z * .46f, fine ? 20 : 9, V(.20f, .20f, .22f));
        m.tube(f.at(s, u, h - z * .27f), f.at(s, u, h - z * .24f), z * .48f, z * .5f, fine ? 20 : 9, steel);
        for (int i = 0; i < 3; i++) bar(m, f.at(s + cosf(i * 2.094f) * z * .36f, u + sinf(i * 2.094f) * z * .36f, h - z * .06f), f.at(s, u, h + z * .3f), z * .015f, 3, steel);
    }
}
static void railing(Fab& f, float s0, float s1, float u0, float u1, float h, vec3 col) {
    vec3 p[4] = { f.at(s0, u0, h), f.at(s1, u0, h), f.at(s1, u1, h), f.at(s0, u1, h) };
    for (int k = 0; k < 4; k++) {
        vec3 a = p[k], b = p[(k + 1) % 4];
        int n = f.fine ? tmax(1, tmin(6, (int)(len(b - a) / 1.2f + .5f))) : 1;
        for (int i = 0; i < n; i++) bar(f.m, mix(a, b, i / (float)n), mix(a, b, i / (float)n) + UP * 1.05f, .02f, 3, col);
        for (int j = 1; j < (f.fine ? 3 : 2); j++) bar(f.m, a + UP * (f.fine ? .525f * j : 1.05f), b + UP * (f.fine ? .525f * j : 1.05f), .02f, 3, col);
    }
}
static void machine(const Made& q, Mold& out, bool fine) {
    const float* v = q.v;
    Mold m;
    m.keep = out.keep;
    Rng r(q.seed);
    const int on = (int)v[MC_ON], house = (int)v[MC_HOUSE], arm = (int)v[MC_ARM], tool = (int)v[MC_TOOL], pipes = (int)v[MC_PIPES];
    const bool rails = v[MC_RAIL] > .5f, bands = v[MC_BANDS] > .5f, lights = v[MC_LIGHTS] > .5f;
    const float L = v[MC_LONG], W = v[MC_WIDE], top = v[MC_UP], hl = v[MC_HLONG], hh = v[MC_HHIGH], reach = v[MC_REACH], z = v[MC_SIZE], wreck = v[MC_WRECK], D = PI / 180;
    const vec3 paint = q.c[0] * r(.94f, 1.05f), second = q.c[1] * r(.95f, 1.04f), steel = q.c[2], DARK = V(.13f, .13f, .14f), CEMENT = V(.60f, .59f, .56f), glass = wreck > .35f ? V(.05f, .05f, .055f) : GLASS;
    Fab f(m, fine, q.seed, v[MC_RUST]);
    // what it stands on
    const bool tower = on == ON_LATTICE || on == ON_TUBE;
    if (on == ON_TRACKS) {
        float tw = clampf(W * .22f, .12f, 1.2f), th = tmin(top * .92f, L * .5f);
        for (int two = 0; two < 2; two++) f.track(-L * .5f, L * .5f, two ? W * .5f - tw : -W * .5f, two ? W * .5f : -W * .5f + tw, th, second);
        f.brick(-L * .32f, L * .32f, -W * .5f + tw, W * .5f - tw, th * .35f, th * .85f, DARK * 1.6f);
        m.tube(f.at(0, 0, th * .8f), f.at(0, 0, top), W * .26f, W * .26f, fine ? 18 : 8, DARK * 1.3f);
    } else if (on == ON_WHEELS) {
        float rad = tmin(top * .52f, L * .26f), tw = tmin(rad * .75f, W * .24f);
        int n = tmax(2, tmin(5, (int)(L / (rad * 3.1f))));
        for (int i = 0; i < n; i++)
            for (int two = 0; two < 2; two++) f.wheel(lerpf(-L * .5f + rad * 1.05f, L * .5f - rad * 1.05f, i / (float)(n - 1)), (two ? 1 : -1) * (W - tw) * .5f, rad, rad, tw, two ? 1.0f : -1.0f, second, RUN_TIRES);
        f.brick(-L * .5f, L * .5f, -W * .5f + tw + .04f, W * .5f - tw - .04f, rad * .8f, top, paint * .9f);
        for (int i = 0; i < n; i++) bar(m, f.at(lerpf(-L * .5f + rad * 1.05f, L * .5f - rad * 1.05f, i / (float)(n - 1)), -W * .45f, rad), f.at(lerpf(-L * .5f + rad * 1.05f, L * .5f - rad * 1.05f, i / (float)(n - 1)), W * .45f, rad), .07f, 5, DARK);
    } else if (on == ON_SLAB) {
        float slab = tmin(.18f, top);
        f.brick(-L * .5f - .2f, L * .5f + .2f, -W * .5f - .2f, W * .5f + .2f, -.25f, slab, CEMENT);
        if (top > slab + .05f) {
            f.both(-L * .47f, L * .47f, W * .40f, W * .48f, slab, top, steel * .7f);
            for (int i = 0; i < 4; i++) f.brick(lerpf(-L * .47f, L * .47f - .12f, i / 3.0f), lerpf(-L * .47f + .12f, L * .47f, i / 3.0f), -W * .42f, W * .42f, slab, top - .02f, steel * .6f);
        }
    } else if (on == ON_LEGS) {
        float t = clampf(top * .05f, .12f, .8f);
        for (int two = 0; two < 2; two++) {
            float g = two ? 1.0f : -1.0f;
            for (int k = 0; k < 2; k++) {
                float s = k ? L * .5f : -L * .5f;
                f.beam(f.at(s, g * W * .5f, t * .6f), f.at(s * .82f, g * W * .42f, top - t * .5f), t, t, t, t, paint);
                f.brick(s - t * 1.3f, s + t * 1.3f, g * W * .5f - t * .8f, g * W * .5f + t * .8f, -.05f, t * .8f, DARK * 1.6f);
            }
            f.beam(f.at(-L * .47f, g * W * .488f, top * .15f), f.at(L * .47f, g * W * .488f, top * .15f), t * .6f, t * .6f, t * .6f, t * .6f, paint * .95f);
            f.beam(f.at(-L * .46f, g * W * .48f, top * .2f), f.at(L * .41f, g * W * .42f, top * .93f), t * .5f, t * .5f, t * .5f, t * .5f, paint * .9f);
            f.beam(f.at(L * .46f, g * W * .48f, top * .2f), f.at(-L * .41f, g * W * .42f, top * .93f), t * .5f, t * .5f, t * .5f, t * .5f, paint * .9f);
        }
        f.brick(-L * .44f, L * .44f, -W * .46f, W * .46f, top - t, top, paint);
    } else if (on == ON_LATTICE) {
        float half = tmin(L, W) * .5f, thick = clampf(half * .05f, .025f, .22f);
        int n = tmax(2, tmin(fine ? 26 : 9, (int)(top / (half * 2.1f) + .5f)));
        lattice(m, fine, 4, n, thick, [&](int l, float t) { return round_(l * PI / 2 + PI / 4) * (half * 1.414f * (arm == AR_ROTOR ? lerpf(1.0f, .35f, t) : 1.0f)) + UP * (t * top); }, [&](float t) { return f.worn(paint, V(0, t * top, 0)); });
        f.brick(-half * 1.5f, half * 1.5f, -half * 1.5f, half * 1.5f, -.3f, .22f, CEMENT);
        if (rails) {
            for (int two = 0; two < 2; two++) bar(m, V(two ? .2f : -.2f, 0, half * .55f), V(two ? .2f : -.2f, top, half * .3f), .02f, 3, steel);
            for (int i = 0; i < (fine ? tmin(60, (int)(top / .45f)) : 0); i++) bar(m, V(-.2f, i * .45f, lerpf(half * .55f, half * .3f, i * .45f / top)), V(.2f, i * .45f, lerpf(half * .55f, half * .3f, i * .45f / top)), .014f, 3, steel);
        }
    } else {
        float ra = tmin(L, W) * .5f, rb = ra * .55f;
        int n = fine ? 22 : 9, k = fine ? 8 : 4;
        for (int i = 0; i < k; i++) m.tube(V(0, top * i / k - (i ? 0 : .2f), 0), V(0, top * (i + 1) / k, 0), lerpf(ra, rb, i / (float)k), lerpf(ra, rb, (i + 1) / (float)k), n, f.worn(paint * (1 - .02f * (i & 1)), V(0, top * i / k, ra)), i == k - 1);
        m.tube(V(0, -.3f, 0), V(0, .2f, 0), ra * 1.6f, ra * 1.5f, n, CEMENT);
        if (ra > .7f) f.brick(ra * .8f, ra + .04f, -.42f, .42f, .25f, 2.3f, steel * .6f);
    }

    // its house, turned
    Fab g = f.turned(0, 0, top, v[MC_TURN] * D);
    const float hw = tower || on == ON_LEGS ? tmax(tmin(L, W) * .42f, hl * .26f) : W * .46f, back = -hl * .62f, front = hl * .38f;
    float topH = 0; // how high it is
    auto engine = [&](float s0, float s1, float u0, float u1, float h1) {
        const float c = tmin(.12f, h1 * .1f);
        Fab e = g;
        e.o = g.at(0, (u0 + u1) * .5f, 0);
        hull(e, { { s0, h1 * .93f, (u1 - u0) * .5f, c }, { s0 + (s1 - s0) * .18f, h1, (u1 - u0) * .5f, c }, { s1, h1, (u1 - u0) * .5f, c } }, {}, .05f, paint);
        if (fine) {
            for (int j = 0; j < 6; j++) { // where the air goes in
                float h = lerpf(h1 * .35f, h1 * .75f, j / 5.0f);
                for (int two = 0; two < 2; two++) e.brick(lerpf(s0, s1, .12f), lerpf(s0, s1, .45f), two ? (u1 - u0) * .5f - .01f : -(u1 - u0) * .5f - .014f, two ? (u1 - u0) * .5f + .014f : -(u1 - u0) * .5f + .01f, h, h + h1 * .035f, DARK);
                e.brick(s0 - .014f, s0 + .01f, -(u1 - u0) * .32f, (u1 - u0) * .32f, h, h + h1 * .035f, DARK);
            }
            for (int two = 0; two < 2; two++) e.brick(lerpf(s0, s1, .55f), lerpf(s0, s1, .55f) + .02f, two ? (u1 - u0) * .5f - .01f : -(u1 - u0) * .5f - .006f, two ? (u1 - u0) * .5f + .006f : -(u1 - u0) * .5f + .01f, h1 * .12f, h1 * .88f, DARK);
        }
        if (bands) {
            int n = tmax(4, tmin(14, (int)((u1 - u0) / .28f)));
            for (int i = 0; i < n; i++) e.brick(s0 - .03f, s0 + .02f, lerpf(-.5f, .5f, i / (float)n) * (u1 - u0), lerpf(-.5f, .5f, (i + 1) / (float)n) * (u1 - u0), h1 * .08f, h1 * .22f, i & 1 ? V(.90f, .70f, .10f) : V(.10f, .10f, .10f));
        }
    };
    auto cabAt = [&](float s0, float s1, float u0, float u1, float h1) {
        float sill = tmin(h1 * .38f, 1.0f);
        g.brick(s0, s1, u0, u1, .05f, sill, paint);
        cabin(g, s0, s1, u0, u1, sill, h1, .02f, (h1 - sill) * .10f, .03f, tmax(1, (int)((s1 - s0) / 1.2f)), paint, paint * .9f, glass, lights, true);
        if (lights || fine) {
            m.glow = lights;
            g.brick(s1 - .22f, s1 - .10f, u0 + .1f, u0 + .28f, h1, h1 + .13f, LAMP);
            g.brick(s1 - .22f, s1 - .10f, u1 - .28f, u1 - .1f, h1, h1 + .13f, LAMP);
            m.glow = false;
        }
    };
    if (house == HO_ENGINE) engine(back, front, -hw, hw, topH = hh);
    if (house == HO_BOTH) {
        float cs = lerpf(back, front, .52f), cu = -hw + tmin(hw * 1.05f, 1.7f);
        engine(back, cs, -hw, hw, hh * .82f);
        engine(cs - .02f, front - hl * .06f, cu + .05f, hw, hh * .6f);
        cabAt(cs + .02f, front, -hw, cu, tmax(hh, 1.2f));
        topH = hh * .82f;
    }
    if (house == HO_CAB) cabAt(-hl * .5f, hl * .5f, -hw, hw, topH = hh);
    if (house == HO_OPEN) {
        float s0 = lerpf(back, front, .10f), s1 = lerpf(back, front, .58f), low = hh * .42f;
        engine(back, lerpf(back, front, .2f), -hw, hw, hh * .55f);
        hull(g, { { lerpf(back, front, .56f), low, hw * .72f, .06f }, { front, low * .86f, hw * .68f, .10f } }, {}, .03f, paint);
        g.brick(back, front, -hw, hw, .02f, hh * .14f, paint * .92f);
        g.brick(s0 + .28f, s0 + .75f, -.25f, .25f, hh * .14f, hh * .36f, DARK * 1.3f);
        g.brick(s0 + .24f, s0 + .34f, -.25f, .25f, hh * .30f, hh * .62f, DARK * 1.3f);
        bar(m, g.at(s1 + .02f, 0, low * .8f), g.at(s1 - .16f, 0, hh * .56f), .02f, 5, DARK);
        m.tube(g.at(s1 - .18f, 0, hh * .55f), g.at(s1 - .16f, 0, hh * .57f), .17f, .17f, fine ? 12 : 6, DARK);
        for (int two = 0; two < 2; two++) {
            float u = (two ? 1 : -1) * (hw - .06f);
            g.beam(g.at(s0, u, hh * .14f), g.at(s0 + .05f, u, hh - .05f), .07f, .07f, .07f, .07f, DARK * 1.4f);
            g.beam(g.at(s1, u, hh * .14f), g.at(s1 - .12f, u, hh - .05f), .07f, .07f, .07f, .07f, DARK * 1.4f);
        }
        g.brick(s0 - .06f, s1 + .02f, -hw, hw, hh - .06f, hh, paint);
        topH = hh;
    }
    if (house == HO_ROUND) {
        hull(g, { { -hl * .62f, hh * .7f, hw * .55f, hw * .3f }, { -hl * .4f, hh, hw * .95f, hw * .45f }, { hl * .2f, hh, hw, hw * .45f }, { hl * .38f, hh * .85f, hw * .7f, hw * .4f } }, {}, 0, paint);
        topH = hh;
    }
    if (rails && house && topH > 0 && house != HO_OPEN && house != HO_ROUND && hl > 2) railing(g, back + .1f, house == HO_BOTH ? lerpf(back, front, .5f) : front - .1f, -hw + .08f, hw - .08f, topH, V(.85f, .70f, .18f));
    if (rails && tower && !fine) {}
    const float hb = house ? back : -tmin(L, W) * .3f, hf = house ? front : 0, bk = v[MC_BACK];
    if (bk > .02f && arm != AR_JIB && arm != AR_NOD && house) g.brick(hb - bk * hl * .22f, hb + .02f, -hw * .97f, hw * .97f, hh * .06f, hh * (.35f + .3f * bk), second);

    // its arm
    const float ph = house ? hh * .32f : .25f, pu = house == HO_BOTH ? hw * .28f : 0, thick = clampf(reach * .055f, .06f, .9f);
    auto dirA = [&](float a) { return g.way(cosf(a), 0, sinf(a)); };
    if (arm == AR_BOOM) {
        float a = (v[MC_RAISE] + r(-4, 4)) * D, bend = (v[MC_BEND] + r(-5, 5)) * D, l1 = reach * .56f, l2 = reach * .44f, ps = hf - (house ? hl * .05f : 0);
        for (int i = 0; i < 60 && top + ph + sinf(a) * l1 + sinf(a - bend) * l2 - z * 1.0f < 0 && a < 1.45f; i++) a += 2 * D;
        for (int i = 0; i < 60 && top + ph + sinf(a) * l1 + sinf(a - bend) * l2 - z * 1.0f < 0 && bend > 0; i++) bend -= 2 * D;
        float b = a - bend;
        vec3 p0 = g.at(ps, pu, ph), p1 = p0 + dirA(a) * l1, pm = p0 + dirA(a + .28f) * (l1 * .52f), p2 = p1 + dirA(b) * l2, pb = p1 - dirA(b) * (l2 * .16f);
        g.beam(p0, pm, thick * .8f, thick * .9f, thick * 1.0f, thick * 1.5f, paint);
        g.beam(pm, p1, thick * .9f, thick * .7f, thick * 1.5f, thick * .8f, paint);
        g.beam(pb, p1 + dirA(b) * (l2 * .1f), thick * .6f, thick * .72f, thick * .5f, thick * 1.2f, paint);
        g.beam(p1 + dirA(b) * (l2 * .1f), p2, thick * .72f, thick * .5f, thick * 1.2f, thick * .55f, paint);
        for (int two = 0; two < 2; two++) g.push(p0 + g.way(thick * .8f, (two ? 1 : -1) * thick * .62f, -thick * 1.0f), pm + g.way(0, (two ? 1 : -1) * thick * .62f, 0), thick * .2f);
        g.push(pm + dirA(a + PI * .5f) * (thick * .9f), pb + dirA(b + PI * .5f) * (thick * .1f), thick * .2f);
        vec3 k0 = p1 + dirA(b) * (l2 * .15f) + dirA(b + PI * .5f) * (thick * .8f);
        if (tool != TO_NONE) g.push(k0, p2 - dirA(b) * (l2 * .10f) + dirA(b + PI * .5f) * (thick * .6f), thick * .17f);
        for (vec3 p : { p0, p1, p2 }) rod(m, p - g.R * (thick * .62f), p + g.R * (thick * .62f), thick * .22f, thick * .22f, fine ? 10 : 5, DARK * 1.6f, true);
        vec3 e = p2 - g.o;
        bool hangs = tool == TO_HOOK || tool == TO_MAGNET;
        float eh = e.y;
        if (hangs) bar(m, p2, p2 - UP * (thick + z * .3f), .02f, 3, DARK), eh -= thick + z * .3f;
        toolAt(g, tool, dot(e, g.F), dot(e, g.R), eh, tool == TO_BUCKET ? tmin(b, -.4f) : b, z, tool == TO_BUCKET ? second : paint, steel);
    } else if (arm == AR_JIB) {
        const float a = v[MC_RAISE] * D, half = clampf(reach * .022f, .12f, 1.1f), base = house ? topH : 0;
        const bool flat = a < .35f;
        vec3 p0 = flat ? g.at(0, 0, base + half * 1.2f) : g.at(hf, 0, ph), tip = p0 + dirA(a) * reach, n = dirA(a + PI * .5f), peak = flat ? g.at(0, 0, base + reach * .15f + half * 2) : g.at(hb * .6f, 0, tmax(topH, 1.0f) + reach * .12f);
        lattice(m, fine, 3, fine ? tmax(5, tmin(24, (int)(reach / (half * 2.4f)))) : 7, clampf(half * .10f, .02f, .11f), [&](int l, float t) {
            float taper = flat ? lerpf(1.0f, .6f, t) : tmin(1.0f, .25f + 5 * tmin(t, 1 - t)), aa = l * 2 * PI / 3;
            return p0 + (tip - p0) * t + (n * cosf(aa) + g.R * sinf(aa)) * (half * taper);
        }, [&](float t) { return g.worn(paint, p0 + (tip - p0) * t); });
        float drop;
        vec3 hang = tip;
        if (flat) {
            float bl = -reach * (.18f + .16f * bk);
            for (int k = 0; k < 4; k++) g.beam(g.at(0, k & 1 ? half : -half, base + (k & 2 ? .1f : half)), peak, .16f, .12f, .16f, .12f, paint * .95f);
            g.brick(bl, 0, -half * 1.1f, half * 1.1f, base + half * .5f, base + half * .7f, steel * .7f);
            for (int two = 0; two < 2; two++) g.beam(g.at(0, (two ? 1 : -1) * half, base + half * 1.0f), g.at(bl, (two ? 1 : -1) * half, base + half * 1.0f), .14f, .14f, .22f, .22f, paint);
            for (int i = 0; i < 1 + (int)(bk * 4); i++) g.brick(bl + i * half * .75f, bl + i * half * .75f + half * .65f, -half * .95f, half * .95f, base - half * 1.8f, base + half * .9f, CEMENT * (.95f + .05f * (i & 1)));
            bar(m, peak, g.at(bl + half, 0, base + half), .045f, 4, DARK * 1.5f);
            for (int i = 1; i < 3; i++) bar(m, peak, p0 + (tip - p0) * (i * .4f) + n * half * lerpf(1, .6f, i * .4f), .045f, 4, DARK * 1.5f);
            float at = r(.45f, .8f);
            hang = p0 + (tip - p0) * at - n * half * .6f;
            grow::brick(m, hang, g.F * (half * .8f), UP * (half * .18f), g.R * (half * .7f), DARK * 2);
            if (house == HO_NONE || house == HO_ENGINE) { // someone has to sit up there
                Fab k = g;
                k.o = g.at(half * 1.4f, half * 1.6f + .6f, base - 1.2f);
                cabin(k, -.8f, .9f, -.65f, .65f, 0, 1.9f, .02f, .25f, .03f, 1, paint, paint, glass, lights, true);
                k.brick(-.8f, .9f, -.65f, .65f, -.12f, 0, paint * .8f);
            }
        } else {
            for (int two = 0; two < 2; two++) {
                float u = (two ? 1 : -1) * hw * .5f;
                g.beam(g.at(hf * .5f, u, topH), peak, .12f, .1f, .12f, .1f, paint * .9f);
                g.beam(g.at(hb * .95f, u, topH * .8f), peak, .10f, .08f, .10f, .08f, paint * .9f);
                bar(m, peak, tip + g.R * ((two ? 1 : -1) * half * .2f), .03f, 4, DARK * 1.4f);
            }
            if (bk > .02f) g.brick(hb - bk * hl * .25f, hb + .05f, -hw, hw, hh * .06f, hh * (.4f + .4f * bk), second);
            hang = tip - UP * (half * .4f);
        }
        drop = tmin(tmax(0.0f, hang.y - z * 1.6f), hang.y * r(.35f, .62f));
        for (int two = 0; two < 2; two++) bar(m, hang + g.R * ((two ? 1 : -1) * z * .12f), hang + g.R * ((two ? 1 : -1) * z * .12f) - UP * drop, .02f, 3, DARK);
        vec3 e = hang - UP * drop - g.o;
        toolAt(g, tool, dot(e, g.F), dot(e, g.R), e.y, -PI * .5f, z, second, steel);
    } else if (arm == AR_NOD) { // a beam that nods over a well
        float post = reach * .62f, a = v[MC_RAISE] * D * .4f + r(-.08f, .08f), l1 = reach * .52f, l2 = reach * .46f, cs = -l2 * .96f;
        vec3 c = g.at(0, 0, post), e = c + dirA(a) * l1, b = c - dirA(a) * l2;
        for (int k = 0; k < 4; k++) g.beam(g.at((k & 1 ? .20f : -.20f) * reach, (k & 2 ? .13f : -.13f) * reach, 0), c - UP * (thick * .5f), thick * .55f, thick * .45f, thick * .55f, thick * .45f, paint);
        for (int k = 0; k < 2; k++) g.beam(g.at(-.10f * reach, (k ? .065f : -.065f) * reach, post * .5f), g.at(.10f * reach, (k ? .065f : -.065f) * reach, post * .5f), .08f, .08f, .08f, .08f, paint);
        g.beam(b, e, thick * .8f, thick * .8f, thick * 1.1f, thick * 1.1f, second);
        const int n = fine ? 8 : 4; // the head: part of a round, so that the rope hangs straight
        float hr = l1 * .30f, ha = .95f;
        vec3 hc = e - dirA(a) * (hr * .55f);
        for (int i = 0; i < n; i++) {
            float a0 = a - ha + 2 * ha * i / n, a1 = a - ha + 2 * ha * (i + 1) / n;
            vec3 p = hc + dirA(a0) * hr, q2 = hc + dirA(a1) * hr, s = g.R * (thick * .5f);
            g.sheet(p - s, q2 - s, q2 + s, p + s, second, dirA((a0 + a1) * .5f));
            for (int two = 0; two < 2; two++) m.tri(hc + s * (two ? 1.0f : -1.0f), p + s * (two ? 1.0f : -1.0f), q2 + s * (two ? 1.0f : -1.0f), g.worn(second * .92f, p), g.R * (two ? 1.0f : -1.0f));
        }
        vec3 rope = hc + g.F * hr;
        for (int two = 0; two < 2; two++) bar(m, rope + g.R * (two ? .07f : -.07f), V(rope.x, .85f, rope.z) + g.R * (two ? .07f : -.07f), .016f, 3, DARK * 1.5f);
        rod(m, V(rope.x, 1.6f, rope.z), V(rope.x, 0, rope.z), .05f, .05f, 6, V(.7f, .7f, .72f));
        m.tube(V(rope.x, -.1f, rope.z), V(rope.x, .55f, rope.z), .2f, .17f, fine ? 10 : 5, steel);
        m.tube(V(rope.x, .55f, rope.z), V(rope.x, .7f, rope.z), .28f, .28f, fine ? 10 : 5, steel * .8f);
        float crank = reach * .16f, ca = r(0, 6.28f), chh = tmax(.3f, crank * 1.35f); // cranks with weights, rods up to the beam, a motor
        vec3 cc = g.at(cs, 0, chh);
        g.brick(cs - reach * .10f, cs + reach * .10f, -.08f * reach, .08f * reach, 0, chh + reach * .05f, paint * .85f);
        for (int two = 0; two < 2; two++) {
            vec3 u = g.R * ((two ? 1 : -1) * reach * .115f), d = dirA(ca);
            g.beam(cc + u, cc + u + d * crank, thick * .3f, thick * .3f, thick * .6f, thick * .5f, second * .8f);
            m.tube(cc + u + d * (crank * .62f) - g.R * (thick * .2f), cc + u + d * (crank * .62f) + g.R * (thick * .2f), crank * .5f, crank * .5f, fine ? 14 : 7, second);
            g.beam(cc + u * 1.12f + d * (crank * .55f), b + u * 1.12f, thick * .25f, thick * .25f, thick * .25f, thick * .25f, paint);
        }
        g.beam(b - g.R * (reach * .14f), b + g.R * (reach * .14f), thick * .4f, thick * .4f, thick * .4f, thick * .4f, paint);
        m.tube(g.at(cs - reach * .28f, -.06f * reach, chh * .7f), g.at(cs - reach * .28f, .06f * reach, chh * .7f), reach * .045f, reach * .045f, fine ? 12 : 6, steel);
        g.brick(cs - reach * .33f, cs - reach * .10f, -.05f * reach, .05f * reach, 0, chh * .35f, DARK * 1.6f);
    } else if (arm == AR_LIFT) {
        float a = v[MC_RAISE] * D - .3f, arms = tmin(hw * .82f, (tool == TO_BUCKET ? z * 1.0f : z * .4f)), ps = hf - reach * .45f, h0 = tmax(ph, hh * .4f);
        for (int i = 0; i < 80 && top + h0 + sinf(a) * reach - z * (tool == TO_BUCKET ? .42f : tool == TO_REEL ? .11f : .16f) < 0; i++) a += D;
        while (top + h0 + sinf(a) * reach - z * .55f > .4f && a > -1.1f && v[MC_RAISE] < 1) a -= D; // down on the ground when it is not raised
        vec3 e = g.at(ps, 0, h0) + dirA(a) * reach;
        for (int two = 0; two < 2; two++) {
            float u = (two ? 1 : -1) * arms, us = (two ? 1 : -1) * (hw + thick * .4f);
            vec3 p0 = g.at(ps, us, h0), p1 = e + g.R * u, pm = mix(p0, p1, .55f) + UP * (reach * .10f);
            g.beam(p0, pm, thick * .7f, thick * .7f, thick * 1.2f, thick * 1.3f, second);
            g.beam(pm, p1, thick * .7f, thick * .7f, thick * 1.3f, thick * 1.0f, second);
            g.push(g.at(ps + reach * .12f, us, tmax(.05f, h0 - hh * .28f)), mix(p0, pm, .8f), thick * .3f);
        }
        bar(m, e - g.R * arms, e + g.R * arms, thick * .35f, fine ? 8 : 4, second * .8f);
        vec3 l = e - g.o;
        toolAt(g, tool, dot(l, g.F), 0, l.y, 0, z, tool == TO_REEL ? second : paint, steel);
    } else if (arm == AR_MAST) {
        float s = hf + thick * .6f, u = tmax(.18f, tmin(hw * .55f, reach * .08f)), lean = (90 - tmax(60.0f, v[MC_RAISE])) * D * .3f, low = -top + .12f, t2 = clampf(reach * .02f, .05f, .22f);
        vec3 d = g.way(-sinf(lean), 0, cosf(lean)), foot = g.at(s, 0, low);
        for (int two = 0; two < 2; two++) g.beam(foot + g.R * ((two ? 1 : -1) * u), foot + g.R * ((two ? 1 : -1) * u) + d * reach, t2, t2, t2 * 1.6f, t2 * 1.6f, second);
        int n = fine ? tmax(2, tmin(16, (int)(reach / (u * 2.2f)))) : 4;
        for (int i = 0; i <= n; i++) {
            vec3 p = foot + d * (reach * i / n);
            if (i == 0 || i == n || tool == TO_DRILL || i == n / 2) g.beam(p - g.R * u, p + g.R * u, t2 * .7f, t2 * .7f, t2 * .7f, t2 * .7f, second);
            if (tool == TO_DRILL && i < n) bar(m, p - g.R * u, p + d * (reach / n) + g.R * u, t2 * .3f, 4, second);
        }
        if (reach > 4)
            for (int two = 0; two < 2; two++) g.push(g.at(hb * .3f, (two ? 1 : -1) * hw * .6f, tmax(.2f, topH * .8f)), foot + d * (reach * .55f) + g.R * ((two ? 1 : -1) * u), t2 * .6f);
        float up = tool == TO_DRILL ? tmin(z, reach * .8f) : clampf(v[MC_BEND] / 160, 0, 1) * reach * .7f + .08f;
        vec3 l = foot + d * up - g.o;
        if (tool == TO_DRILL) {
            grow::brick(m, foot + d * (up + reach * .04f), g.F * (u * .7f), d * (reach * .05f), g.R * (u * .85f), paint);
            toolAt(g, tool, dot(l, g.F), 0, l.y, -PI * .5f - lean * 0, up, paint, steel);
        } else {
            bar(m, foot + d * (reach * .98f), foot + d * up, .02f, 3, DARK);
            toolAt(g, tool, dot(l, g.F) + t2, 0, l.y, tool == TO_HAMMER || tool == TO_CLAW ? -PI * .5f : 0, z, paint, steel);
        }
    } else if (arm == AR_ROTOR) {
        int n = (int)v[MC_BLADES];
        float h = house ? hh * .55f : .4f, s = house ? hl * .38f : on == ON_LATTICE ? tmin(L, W) * .175f + .45f : tmin(L, W) * .5f, spin = r(0, 6.28f), hubR = clampf(reach * .035f, .08f, 1.6f), wide = n > 5 ? tmin(.42f, 1.9f / n) : .085f;
        if (!house) { // the axle, on a block that sits on top
            m.tube(g.at(-s * .6f, 0, h), g.at(s, 0, h), hubR * .7f, hubR * .7f, fine ? 10 : 6, steel, true);
            g.brick(-s * .5f, s * .5f, -hubR * 1.3f, hubR * 1.3f, -.08f, h, steel * .8f);
        }
        m.tube(g.at(s - .1f, 0, h), g.at(s + hubR * 1.2f, 0, h), hubR, hubR, fine ? 16 : 8, steel);
        m.tube(g.at(s + hubR * 1.2f, 0, h), g.at(s + hubR * 2.4f, 0, h), hubR, hubR * .2f, fine ? 16 : 8, second);
        vec3 c = g.at(s + hubR * .7f, 0, h);
        const int k = fine ? 9 : 4;
        for (int b = 0; b < n; b++) {
            float a = spin + b * 2 * PI / n;
            vec3 d = g.way(0, cosf(a), sinf(a)), t = g.way(0, -sinf(a), cosf(a)), was[4];
            for (int i = 0; i <= k; i++) {
                float p = i / (float)k, rr = lerpf(n > 5 ? reach * .25f : hubR * .8f, reach, p), twist = n > 5 ? .5f : lerpf(.55f, .05f, sqrtf(p)), chord = reach * wide * (n > 5 ? .5f + .5f * p : p < .15f ? lerpf(.45f, 1, p / .15f) : lerpf(1, .22f, (p - .15f) / .85f)), th = tmax(.012f, chord * (n > 5 ? .02f : .10f));
                vec3 x = t * cosf(twist) + g.F * sinf(twist), y = g.F * cosf(twist) - t * sinf(twist), o = c + d * rr;
                vec3 now[4] = { o - x * (chord * .35f), o + y * th, o + x * (chord * .65f), o - y * th };
                if (i)
                    for (int j = 0; j < 4; j++) g.sheet(was[j], now[j], now[(j + 1) % 4], was[(j + 1) % 4], i == k && n < 6 ? second : paint, (now[j] + now[(j + 1) % 4]) * .5f - o);
                if (i == k) m.quad(now[0], now[1], now[2], now[3], second, d);
                for (int j = 0; j < 4; j++) was[j] = now[j];
            }
            if (n > 5) bar(m, c, c + d * (reach * .97f), .025f, 3, steel);
        }
        if (n > 5) { // rings that hold the blades, and a tail that turns it into the wind
            for (int j = 0; j < 2; j++)
                for (int i = 0; i < n; i++) {
                    float a0 = spin + i * 2 * PI / n, a1 = a0 + 2 * PI / n, rr = reach * (j ? .92f : .45f);
                    bar(m, c + g.way(0, cosf(a0), sinf(a0)) * rr, c + g.way(0, cosf(a1), sinf(a1)) * rr, .02f, 3, steel);
                }
            g.beam(g.at(0, 0, h), g.at(-reach * 1.15f, 0, h), .07f, .05f, .07f, .05f, steel);
            g.brick(-reach * 1.75f, -reach * 1.05f, -.015f, .015f, h - reach * .28f, h + reach * .30f, second);
        }
    } else if (arm == AR_BELT) {
        float a = clampf(v[MC_RAISE], 0, 40) * D, half = clampf(W * .3f, .2f, 1.6f), t = clampf(reach * .02f, .05f, .3f), s0 = -reach * .5f * cosf(a);
        vec3 p0 = g.at(s0, 0, .5f), p1 = p0 + dirA(a) * reach, n = dirA(a + PI * .5f);
        for (int two = 0; two < 2; two++) {
            vec3 u = g.R * ((two ? 1 : -1) * half), dn = n * (-t * 4);
            g.beam(p0 + u, p1 + u, t, t, t, t, paint);
            g.beam(p0 + u + dn, p1 + u + dn, t, t, t, t, paint);
            int k = fine ? tmax(3, tmin(18, (int)(reach / (t * 9)))) : 5;
            for (int i = 0; i < k; i++) {
                vec3 b = mix(p0, p1, i / (float)k) + u, c = mix(p0, p1, (i + 1) / (float)k) + u;
                bar(m, b + (i & 1 ? dn : V(0, 0, 0)), c + (i & 1 ? V(0, 0, 0) : dn), t * .3f, 4, paint * .92f);
            }
        }
        g.sheet(p0 - g.R * half + n * t, p1 - g.R * half + n * t, p1 + g.R * half * .0f + n * t * .2f, p0 + n * t * .2f, DARK * 1.3f, n);
        g.sheet(p0 + g.R * half + n * t, p1 + g.R * half + n * t, p1 + n * t * .2f, p0 + n * t * .2f, DARK * 1.3f, n);
        g.sheet(p0 - g.R * half - n * t * 3, p1 - g.R * half - n * t * 3, p1 + g.R * half - n * t * 3, p0 + g.R * half - n * t * 3, DARK, -n);
        for (int two = 0; two < 2; two++) m.tube((two ? p1 : p0) - g.R * half * .95f - n * t * 1.3f, (two ? p1 : p0) + g.R * half * .95f - n * t * 1.3f, t * 1.8f, t * 1.8f, fine ? 12 : 6, steel);
        if (fine)
            for (int i = 0; i < 40; i++) { // what lies on it
                vec3 p = mix(p0, p1, r(.05f, .97f)) + g.R * (half * r(-.4f, .4f)) + n * (t * .8f);
                float s = t * r(.8f, 2.2f);
                m.ball(p, V(s, s * .7f, s), 5, 3, second * r(.8f, 1.15f), .3f, q.seed + i);
            }
        for (int i = 0; i < 2; i++) { // legs under it
            vec3 p = mix(p0, p1, i ? .82f : .42f) - n * (t * 4);
            for (int two = 0; two < 2; two++) g.beam(V(p.x, 0, p.z) + g.R * ((two ? 1 : -1) * half * 1.25f), p + g.R * ((two ? 1 : -1) * half), t, t, t, t, paint * .9f);
        }
        float pile = tmin(p1.y * .62f, reach * .2f);
        vec3 e = V(p1.x, 0, p1.z) + g.F * (t * 4);
        const size_t old = m.v.size();
        for (int i = 0; i < 3; i++) m.ball(e + round_(i * 2.1f) * (pile * .3f * (i > 0)), V(pile * (1.45f - .3f * i), pile * (1 - .3f * i), pile * (1.45f - .3f * i)), fine ? 14 : 8, fine ? 8 : 4, second, .12f, q.seed + 60 + i, .12f);
        for (size_t i = old; i < m.v.size(); i++) m.v[i].p[1] = tmax(m.v[i].p[1], -.15f);
    } else if (tool != TO_NONE) toolAt(g, tool, hf + .05f, 0, tmax(.05f - top + z * .2f, ph), 0, z, second, steel);

    // pipes: some up, some along its side
    for (int i = 0; i < pipes; i++) {
        float rad = clampf(hh * .05f, .035f, .22f) * r(.7f, 1.3f);
        if (i % 2 == 0) {
            float s = lerpf(hb, house == HO_BOTH ? (hb + hf) * .5f : hf, r(.12f, .7f)), u = hw * r(-.7f, .7f), h = topH + hh * r(.2f, .7f);
            m.tube(g.at(s, u, topH - .05f), g.at(s, u, h), rad, rad, fine ? 10 : 5, g.worn(steel * .8f, g.at(s, u, h)));
            m.tube(g.at(s, u, h), g.at(s - rad * 2.2f, u, h + rad * 1.8f), rad, rad * .9f, fine ? 10 : 5, DARK * 1.4f);
        } else {
            float u = (i % 4 == 1 ? 1 : -1) * (hw + rad * 1.3f), h = hh * r(.2f, .8f), s0 = lerpf(hb, hf, r(.05f, .3f)), s1 = lerpf(hb, hf, r(.6f, .95f));
            rod(m, g.at(s0, u, h), g.at(s1, u, h), rad, rad, fine ? 8 : 4, g.worn(steel, g.at(s0, u, h)), true);
            rod(m, g.at(s1, u, h + rad * .5f), g.at(s1, u, .02f), rad, rad, fine ? 8 : 4, g.worn(steel * .95f, g.at(s1, u, h)));
            rod(m, g.at(s0, u, h), g.at(s0, u - (u > 0 ? 1 : -1) * rad * 2.5f, h), rad, rad, fine ? 8 : 4, steel * .9f);
        }
    }
    settle(m, out, tower ? wreck * .3f : wreck, q.seed, tmax(L, hl), false);
}

// Something on a road (growrides.h). In a road that is an object by itself it is part of it; on a land each is a thing of its own (roads.h).
struct Ride {
    const char* what; // what to start from
    float s, off, len;
    int which;        // which of its seeds
    bool turned;      // goes against the way the road was drawn
};
