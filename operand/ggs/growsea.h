// growsea.h - who lives in water and in caves, and what sank. Included by growdeep.h, whose tools it uses. An animal is one long from its
// nose at z = -.5 to its tail at z = .5.
#pragma once

// ---- tools for bodies
struct Slice { // of a body that lies along z: how high its middle is, half its width, how far it goes up and down from there
    float z, y, w, up, dn;
};
static Slice sliceAt(const std::vector<Slice>& r, float z) {
    size_t i = 0;
    while (i + 2 < r.size() && r[i + 1].z < z) i++;
    const Slice &a = r[i], &b = r[i + 1];
    const float d = tmax(1e-6f, b.z - a.z), t = clampf((z - a.z) / d, 0, 1), t2 = t * t, t3 = t2 * t;
    auto rise = [&](size_t k, float Slice::*q) { return (r[k + 1].*q - r[k].*q) / tmax(1e-6f, r[k + 1].z - r[k].z); };
    auto slope = [&](size_t k, float Slice::*q) { // never past a top or a bottom
        if (!k) return rise(0, q);
        if (k + 1 == r.size()) return rise(k - 1, q);
        const float s0 = rise(k - 1, q), s1 = rise(k, q);
        return s0 * s1 <= 0 ? 0.0f : 2 * s0 * s1 / (s0 + s1);
    };
    Slice o = { z, 0, 0, 0, 0 };
    for (float Slice::*q : { &Slice::y, &Slice::w, &Slice::up, &Slice::dn }) o.*q = a.*q * (2 * t3 - 3 * t2 + 1) + slope(i, q) * d * (t3 - 2 * t2 + t) + b.*q * (3 * t2 - 2 * t3) + slope(i + 1, q) * d * (t3 - t2);
    return o;
}
template <class CF> static void loft(Mold& m, const std::vector<Slice>& r, int n, int rows, const CF& C, float e = 1) { // C(z, up -1 to 1, p, n)
    const float z0 = r.front().z, z1 = r.back().z;
    net(
        m, n, rows, true, BODY,
        [&](float u, float v) {
            const float t = lerpf(v, .5f - .5f * cosf(PI * v), .55f), a = 2 * PI * u, s = sinf(a);
            const Slice q = sliceAt(r, lerpf(z0, z1, t));
            return V(tmax(0.0f, q.w) * sgnPow(cosf(a), e), q.y + tmax(0.0f, s > 0 ? q.up : q.dn) * sgnPow(s, e), q.z);
        },
        [&](float u, float, vec3 p, vec3 nn) { return C(p.z, sinf(2 * PI * u), p, nn); });
}
// A fin or a wing: from root to tip between its front and its back edge. N: across it. C(t, front 1 to back -1)
template <class CF> static void blade(Mold& m, const std::vector<vec3>& front, const std::vector<vec3>& back, vec3 N, const std::vector<float>& thick, int nu, int nv, const CF& C) {
    net(
        m, nu, nv, true, BODY,
        [&](float u, float v) {
            const vec3 a = onLine(front, v), b = onLine(back, v);
            const float c = cosf(2 * PI * u);
            return (a + b) * .5f + (a - b) * (.5f * c) + N * (tmax(0.0f, onLine(thick, v)) * sinf(2 * PI * u) * (.75f + .25f * c));
        },
        [&](float u, float v, vec3, vec3) { return C(v, cosf(2 * PI * u)); });
}
static std::vector<vec3> mirrored(std::vector<vec3> p) {
    for (vec3& q : p) q.x = -q.x;
    return p;
}
static void tilt(Mold& m, float roll, float pitch) {
    const float c = cosf(roll), s = sinf(roll), c2 = cosf(pitch), s2 = sinf(pitch);
    auto turn = [&](vec3 p) {
        p = V(p.x * c - p.y * s, p.x * s + p.y * c, p.z);
        return V(p.x, p.y * c2 - p.z * s2, p.y * s2 + p.z * c2);
    };
    for (Vtx& t : m.v) {
        const vec3 p = turn(V(t.p[0], t.p[1], t.p[2])), n = turn(V(t.n[0], t.n[1], t.n[2]));
        t.p[0] = p.x, t.p[1] = p.y, t.p[2] = p.z;
        t.n[0] = (int8_t)clampf(n.x, -127, 127), t.n[1] = (int8_t)clampf(n.y, -127, 127), t.n[2] = (int8_t)clampf(n.z, -127, 127);
    }
}

// ---- animals
static const char* const SEALIFES[] = { "small fish", "clownfish", "tang", "butterflyfish", "angelfish", "parrotfish", "pufferfish", "lionfish", "tuna", "swordfish", "reef shark", "hammerhead", "great white", "manta ray", "stingray", "sea turtle", "humpback whale", "orca", "moray eel", "seahorse", "anglerfish", "moon jellyfish", "lion's mane", "squid", "octopus", "nautilus", "crab", "lobster", "bat", "sleeping bats", "olm", "spider" };
enum { SL_SMALL, SL_CLOWN, SL_TANG, SL_BUTTER, SL_ANGEL, SL_PARROT, SL_PUFF, SL_LION, SL_TUNA, SL_SWORD, SL_REEF, SL_HAMMER, SL_WHITE, SL_MANTA, SL_STING, SL_TURTLE, SL_WHALE, SL_ORCA, SL_MORAY, SL_HORSE, SL_ANGLER, SL_MOON, SL_MANE, SL_SQUID, SL_OCTO, SL_NAUT, SL_CRAB, SL_LOBSTER, SL_BAT, SL_SLEEPER, SL_OLM, SL_SPIDER, SL_N };
static const int SEAMOVES[SL_N] = { 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 6, 6, 4, 0, 4, 3, 3, 4, 0, 0, 0, 0, 5, 0, 4, 0 };
enum { SL_WHAT, SL_SIZE, SL_MANY, SL_FAT, SL_FINS, SL_MARKS, SL_GLOW, SL_STILL };
static const Knob SEALIFE[] = {
    { "what", 0, SL_N - 1, 1, 0, SEALIFES },
    { "size, m", .05f, 40, .01f, 0, 0 },
    { "how many", 1, 12, 1, 0, 0 },
    { "fat", .5f, 2, .01f, 0, 0 },
    { "fins, arms", .4f, 2, .01f, 0, 0 },
    { "markings", 0, 1, .01f, "looks", 0 },
    { "glows", 0, 1, 1, 0, NOYES },
    { "stays still", 0, 1, 1, 0, NOYES },
};
struct Sea { // one animal in the making
    Mold& m;
    int lod; // 2 near, 1 from afar, 0 one of many from afar
    vec3 A, B, C;
    float fat, fins, marks;
    bool lit;
    u32 sd;
    int pick(int a, int b, int c) const { return lod == 2 ? a : lod ? b : c; }
    void eye(vec3 p, vec3 d, float r, vec3 iris) const {
        const vec3 K = V(.02f, .02f, .025f);
        d = norm(d);
        if (!lod) return;
        if (lod == 1) {
            orb(m, p, r * .8f, 5, 4, [&](vec3 n) { return dot(n, d) > .5f ? K : iris; });
            return;
        }
        turned(m, p - d * (r * .35f), d, { { 0, r, iris * .6f }, { r * .45f, r * .92f, iris }, { r * .55f, r * .60f, K }, { r * .75f, r * .35f, K }, { r * .82f, 0, K } }, 12);
        const vec3 h = p + d * (r * .38f) + UP * (r * .30f), k = V(r, r, r) * .10f;
        m.box(h - k, h + k, V(.95f, .97f, 1));
    }
    template <class CF> void along(const std::vector<Slice>& r, float z0, float z1, float h, float g, const std::vector<float>& shape, const CF& C) const { // a long fin on the back (g 1) or the belly (g -1)
        std::vector<vec3> root, edge;
        const int n = pick(9, 5, 3);
        for (int i = 0; i <= n; i++) {
            const float t = i / (float)n, z = lerpf(z0, z1, t);
            const Slice s = sliceAt(r, z);
            const vec3 p = V(0, s.y + g * (g > 0 ? s.up : s.dn) * .86f, z);
            root.push_back(p), edge.push_back(p + V(0, g * h * onLine(shape, t), h * .45f * t));
        }
        blade(m, root, edge, V(1, 0, 0), { .004f, .006f, .003f }, pick(8, 4, 4), n, [&](float t, float f) { return C(t, .5f - .5f * f); });
    }
    template <class CF> void tail(float z0, float z1, float y, float h, float fork, float root, const CF& C, bool lies = false, float low = 1) const { // two lobes
        for (int two = 0; two < 2; two++) {
            const float g = two ? -low : 1, d = z1 - z0;
            auto P = [&](float a, float b, float z) { return lies ? V(g * a, y + b, z) : V(0, y + g * a, z); };
            blade(m, { P(root, 0, z0), P(h * .55f, 0, z0 + d * .55f), P(h, 0, z1 - d * .06f) }, { P(0, 0, z0 + d * .12f), P(h * .30f, 0, z1 - fork * d * .72f), P(h * .98f, 0, z1) }, lies ? UP : V(1, 0, 0), { root * .55f + .004f, .005f, .001f }, pick(8, 4, 4), pick(8, 3, 2), C);
        }
    }
    template <class CF> void pair(vec3 p, vec3 reach, vec3 sweep, float chord, float thick, const CF& C) const { // a fin on either side. p: front of its root
        const vec3 tip = p + reach + sweep, mid = p + reach * .55f + sweep * .28f, z = V(0, 0, 1);
        const std::vector<vec3> f = { p, mid, tip }, b = { p + z * chord, mid + z * (chord * .80f) + sweep * .10f, tip + z * (chord * .14f) };
        const vec3 N = norm(cross(reach + V(1e-5f, 0, 0), z));
        blade(m, f, b, N, { thick, thick * .6f, thick * .1f }, pick(8, 4, 4), pick(7, 3, 2), C);
        blade(m, mirrored(f), mirrored(b), V(-N.x, N.y, N.z), { thick, thick * .6f, thick * .1f }, pick(8, 4, 4), pick(7, 3, 2), C);
    }
};
static void fishOf(const Sea& s, int what) { // everything that is flat from side to side
    struct Look {
        float deep, wide, snout, tail, fork, back, belly, from;
    };
    static const Look LOOKS[8] = { { .105f, .050f, 0, .13f, .75f, .06f, .045f, -.08f }, { .165f, .080f, 0, .10f, .05f, .075f, .06f, -.24f }, { .235f, .055f, .10f, .13f, .45f, .065f, .06f, -.28f }, { .265f, .045f, .75f, .10f, .05f, .075f, .07f, -.20f },
        { .270f, .055f, .20f, .11f, .10f, .075f, .07f, -.18f }, { .185f, .085f, 0, .13f, .25f, .050f, .04f, -.22f }, { .220f, .200f, .15f, .09f, 0, .080f, .06f, .12f }, { .150f, .080f, 0, .13f, 0, .060f, .06f, -.05f } };
    const Look& k = LOOKS[what];
    const vec3 A = s.A, B = s.B, C = s.C, K = V(.04f, .04f, .05f);
    const float F = s.fat, L = .80f, mk = s.marks;
    std::vector<Slice> r;
    static const float Z[9] = { 0, .04f, .10f, .20f, .36f, .58f, .80f, .92f, 1 }, U[9] = { .05f, .22f, .46f, .78f, 1, .84f, .40f, .20f, .22f }, W[9] = { .10f, .42f, .68f, .92f, 1, .78f, .32f, .13f, .04f };
    for (int i = 0; i < 9; i++) {
        const float slim = 1 - k.snout * (i < 3 ? 1 - i * .28f : 0) * .8f;
        r.push_back({ -.5f + L * Z[i], (i < 3 ? -.10f * k.deep : 0), k.wide * W[i] * F * slim, k.deep * U[i] * F * slim * (i > 6 ? .55f / tmax(.55f, F) : 1), k.deep * U[i] * F * slim * .95f * (i > 6 ? .55f / tmax(.55f, F) : 1) });
    }
    auto paint = [&](float z, float up, vec3 p) { // up: -1 at the belly to 1 on the back
        const float t = (z + .5f) / L;
        vec3 c = A;
        if (what == SL_SMALL) {
            c = up > .35f ? mix(A, B, smooth(.35f, .75f, up)) : mix(A, V(.95f, .96f, .97f), smooth(.2f, -.6f, up) * .6f);
            c = mix(c, C, mk * smooth(.16f, .06f, fabsf(up - .22f)));
        } else if (what == SL_CLOWN) {
            for (float at : { .24f, .56f, .92f }) {
                const float d = fabsf(t - at - .035f * (1 - up * up) * (at < .4f ? 1 : -1));
                c = mix(c, K, mk * smooth(.075f, .060f, d));
                c = mix(c, C, mk * smooth(.055f, .045f, d));
            }
        } else if (what == SL_TANG) {
            const float w = up * .9f, a = smooth(.30f, .22f, fabsf(w - .55f + (t - .5f) * .7f)) * smooth(.12f, .22f, t), hole = smooth(.02f, .0f, (t - .46f) * (t - .46f) * 5 + (w - .25f) * (w - .25f) * .30f - .012f);
            c = mix(c, B, mk * a * (1 - hole));
            c = mix(c, C, smooth(.86f, .92f, t));
        } else if (what == SL_BUTTER) {
            c = mix(c, V(.97f, .97f, .94f), smooth(.55f, .30f, t) * .8f);
            for (int i = 0; i < 6; i++) c = mix(c, B, mk * .55f * smooth(.018f, .006f, fabsf(t - .34f - i * .085f + up * .07f)));
            c = mix(c, K, mk * smooth(.050f, .036f, fabsf(t - .155f)));
            c = mix(c, K, mk * smooth(.08f, .06f, len(V(0, (up - .45f) * .30f, t - .80f))));
        } else if (what == SL_ANGEL) {
            const float ring = len(V(0, up * .55f, (t - 1.05f) * .9f));
            c = mix(A, B, mk * smooth(.1f, .5f, sinf(ring * 62)));
            c = mix(c, C, smooth(.17f, .12f, t));
            c = mix(c, K, mk * smooth(.05f, .035f, fabsf(t - .19f)));
        } else if (what == SL_PARROT) {
            const float scale = s.lod == 2 ? .85f + .22f * fabsf(sinf(t * 62 + (int)(up * 7 + 20) % 2 * 1.57f)) : 1;
            c = mix(A, B, smooth(-.2f, .7f, patch(p, 5, s.sd) - .5f + up * .3f)) * scale;
            c = mix(c, C, mk * smooth(.05f, .03f, fabsf(up - .15f + t * .4f)) * smooth(.45f, .3f, t));
        } else if (what == SL_PUFF) {
            c = mix(A, V(.96f, .94f, .88f), smooth(.1f, -.45f, up));
            c = mix(c, B, mk * smooth(.60f, .66f, noise(p * 26.0f + V(50, 50, 50), s.sd)) * smooth(-.3f, .1f, up));
        } else {
            c = mix(C, A, smooth(-.15f, .25f, sinf(t * 46 + up * 2.2f) + .35f * sinf(t * 91)));
            c = mix(A, c, mk);
        }
        if (what != SL_CLOWN) c = mix(c, K, .8f * smooth(.014f, .006f, t) * smooth(.8f, .5f, fabsf(up)));
        return c * (s.lod == 2 ? 1 - .16f * smooth(.012f, .004f, fabsf(t - .225f - .03f * (1 - up * up))) : 1); // the edge of its gill cover
    };
    s.m.glow = s.lit;
    loft(s.m, r, s.pick(20, 8, 6), s.pick(34, 9, 5), [&](float z, float up, vec3 p, vec3) { return paint(z, up, p); });
    const vec3 fin = what == SL_CLOWN || what == SL_BUTTER ? A : what == SL_TANG ? A * .8f : what == SL_LION ? C : mix(A, B, .5f), edge = what == SL_CLOWN ? K : what == SL_TANG ? B : what == SL_ANGEL ? C : what == SL_PARROT ? C : fin * 1.15f;
    auto rays = [&](float t, float f) { return mix(fin, edge, smooth(.65f, .9f, f)) * (s.lod == 2 ? .86f + .14f * sinf(t * 70) : 1); };
    const float q = s.fins;
    if (what == SL_LION) { // spines like quills, each with its own rag
        const int n = s.pick(13, 7, 4);
        for (int i = 0; i < n; i++) {
            const float t = i / (n - 1.0f), z = lerpf(-.27f, .10f, t), L2 = q * (.22f + .08f * sinf(PI * t));
            const Slice c = sliceAt(r, z);
            const vec3 p = V(0, c.y + c.up * .9f, z), e = p + V(.02f * (i % 2 ? 1 : -1), L2, .04f + .10f * t);
            s.m.quad(p, p + V(0, 0, .035f), mix(p, e, .7f) + V(0, 0, .022f), mix(p, e, .85f), i % 2 ? A : C, V(1, 0, 0));
            hose(s.m, { p, e }, { .005f, .0015f }, 3, i % 2 ? C : A, false);
        }
        for (int two = 0; two < 2; two++)
            for (int i = 0; i < n; i++) {
                const float g = two ? 1.0f : -1.0f, a = -.55f + 1.9f * i / (n - 1.0f);
                const vec3 p = V(g * k.wide * F * .8f, -.03f, -.17f), e = p + V(g * .75f, sinf(a) * .8f, .25f + cosf(a) * .5f) * (.32f * q), o = p + (e - p) * .9f + V(0, -.05f, .035f) * q;
                s.m.tri(p, e, o, i % 2 ? A : C, V(g, .3f, 0));
                hose(s.m, { p, e }, { .005f, .002f }, 3, i % 2 ? C : A, false);
            }
        s.along(r, .10f, .26f, .11f * q, 1, { .4f, 1, .8f }, rays);
        s.along(r, .10f, .26f, .11f * q, -1, { .4f, 1, .8f }, rays);
    } else {
        s.along(r, k.from, what == SL_SMALL ? .10f : .27f, k.back * q, 1, what == SL_BUTTER || what == SL_ANGEL ? std::vector<float>{ .3f, .7f, 1, 1.5f, 1.1f } : std::vector<float>{ .35f, 1, .95f, .9f, .6f }, rays);
        s.along(r, what == SL_PUFF ? .14f : .02f, what == SL_SMALL ? .16f : .27f, k.belly * q, -1, what == SL_BUTTER || what == SL_ANGEL ? std::vector<float>{ .3f, 1, 1.5f, 1 } : std::vector<float>{ .3f, 1, .8f, .5f }, rays);
        const float w = k.wide * F * .85f;
        s.pair(V(w * .9f, -.02f, -.24f), V(.075f, -.03f, 0) * q, V(0, -.02f, .10f) * q, .045f, .004f, [&](float t, float) { return what == SL_TANG ? mix(A, C, smooth(.5f, .8f, t)) : mix(fin, edge, smooth(.8f, 1, t)); });
        if (what != SL_PUFF) s.pair(V(w * .3f, -k.deep * F * .82f, -.17f), V(.02f, -.075f, 0) * q, V(0, 0, .06f) * q, .035f, .004f, rays);
    }
    s.tail(.29f, .5f, 0, k.tail * (.75f + .25f * q), k.fork, .022f, [&](float t, float f) { return what == SL_TANG ? mix(C, K, smooth(.7f, .9f, f)) : mix(what == SL_LION ? A : fin, edge, smooth(.8f, 1, t)); });
    if (what == SL_PUFF)
        for (int i = 0; i < s.pick(150, 40, 0); i++) {
            const float y = 1 - 2 * (i + .5f) / s.pick(150, 40, 1), a = i * GOLD, z = lerpf(-.40f, .12f, spot(i, 1, 1, 5));
            const Slice c = sliceAt(r, z);
            const vec3 d = V(cosf(a), sinf(a), y * .4f), p = V(cosf(a) * c.w, c.y + sinf(a) * c.up, z);
            hose(s.m, { p, p + norm(d) * .035f }, { .004f, 0 }, 3, C, false);
        }
    s.m.glow = false;
    const float ez = what == SL_BUTTER ? -.375f : -.40f + .02f * k.snout;
    const Slice c = sliceAt(r, ez);
    for (int two = 0; two < 2; two++) s.eye(V((two ? 1 : -1) * c.w * .86f, c.y + c.up * .32f, ez), V(two ? 1.0f : -1.0f, .1f, -.15f), what == SL_SMALL || what == SL_PUFF ? .026f : .021f, what == SL_CLOWN ? V(.9f, .55f, .15f) : V(.92f, .86f, .55f));
}
static void hunter(const Sea& s, int what) { // tuna, swordfish and sharks
    const vec3 A = s.A, B = s.B, K = V(.05f, .05f, .06f);
    const bool shark = what >= SL_REEF, white = what == SL_WHITE, ham = what == SL_HAMMER, sword = what == SL_SWORD;
    const float F = s.fat * (white ? 1.18f : 1), q = s.fins;
    std::vector<Slice> r;
    if (shark) {
        r = { { -.5f, .004f, .006f, .004f, .004f }, { -.48f, .004f, .030f, .014f, .012f }, { -.43f, .004f, .050f, .030f, .026f }, { -.34f, 0, .066f, .052f, .046f }, { -.18f, 0, .075f, .075f, .064f }, { .0f, 0, .064f, .066f, .056f }, { .16f, .002f, .040f, .042f, .036f }, { .30f, .004f, .020f, .022f, .020f }, { .37f, .010f, .013f, .018f, .014f }, { .40f, .014f, .005f, .014f, .012f } };
        if (ham) r[0].w = .004f, r[1].w = .020f;
    } else {
        const float z0 = sword ? -.27f : -.5f;
        r = { { z0, 0, .010f, .008f, .008f }, { z0 + .05f, 0, .036f, .038f, .036f }, { z0 + .15f, 0, .062f, .078f, .074f }, { z0 + .30f, 0, .072f, .098f, .092f }, { z0 + .50f, 0, .050f, .066f, .062f }, { .30f, 0, .018f, .018f, .018f }, { .40f, 0, .009f, .010f, .010f } };
        if (sword) r[3].z = -.02f, r[4].z = .16f;
    }
    for (Slice& c : r) c.w *= F, c.up *= F, c.dn *= F;
    s.m.glow = s.lit;
    loft(s.m, r, s.pick(24, 10, 6), s.pick(44, 12, 6), [&](float z, float up, vec3 p, vec3) {
        const float line = white ? -.05f + .10f * sinf(z * 40) * s.marks : shark ? -.25f : .05f;
        vec3 c = mix(B, A, smooth(line - (white ? .06f : .35f), line + (white ? .06f : .35f), up));
        c = c * (.93f + .14f * noise(p * 18.0f + V(50, 50, 50), s.sd));
        if (shark && s.lod == 2) {
            for (int i = 0; i < 5; i++) c = mix(c, K, .75f * smooth(.0050f, .0020f, fabsf(z + .255f - i * .016f)) * smooth(.60f, .45f, fabsf(up - .02f)));
        }
        if (shark && up < -.35f) c = mix(c, V(.30f, .08f, .08f), .85f * smooth(.010f, .004f, fabsf(z + .425f - .55f * p.x * p.x / .05f)));
        if (!shark) {
            c = c * (1 + .10f * sinf(up * 30) * s.marks * smooth(0, -.5f, up));
            c = mix(c, K, .7f * smooth(.004f, .001f, fabsf(z - (sword ? -.16f : -.31f) - .02f * up * up)));
        }
        return c; });
    auto skin = [&](float, float) { return A * .95f; };
    auto dip = [&](float t, float) { return what == SL_REEF ? mix(A, K, s.marks * smooth(.62f, .75f, t)) : A * .95f; };
    auto stand = [&](float z, float h, float chord, float sweep, float g) { // one fin in the middle, up or down
        const Slice c = sliceAt(r, z + chord * .5f);
        const float y = c.y + g * (g > 0 ? c.up : c.dn) * .75f;
        blade(s.m, { V(0, y, z), V(0, y + g * h * .6f, z + sweep * .50f), V(0, y + g * h, z + sweep) }, { V(0, y, z + chord), V(0, y + g * h * .5f, z + chord * .85f), V(0, y + g * h * .97f, z + sweep + chord * .16f) }, V(1, 0, 0), { .010f, .006f, .001f }, s.pick(8, 4, 4), s.pick(7, 3, 2), dip);
    };
    if (shark) {
        stand(-.10f, (ham ? .150f : .115f) * q, .105f, .085f, 1);
        stand(.215f, .032f * q, .040f, .035f, 1);
        stand(.215f, .032f * q, .040f, .035f, -1);
        s.pair(V(.050f * F, -.030f * F, -.19f), V(.165f, -.050f, 0) * q, V(0, 0, .105f) * q, .085f, .009f, dip);
        s.pair(V(.022f * F, -.030f * F, .09f), V(.045f, -.022f, 0) * q, V(0, 0, .035f), .042f, .005f, skin);
        s.tail(.36f, .5f, .010f, .175f * q, .80f, .016f, dip, false, white ? .80f : .50f);
    } else {
        stand(sword ? -.13f : -.19f, (sword ? .15f : .070f) * q, .085f, .070f, 1);
        stand(.05f, .110f * q, .045f, .100f, 1);
        stand(.06f, .100f * q, .045f, .095f, -1);
        s.pair(V(.050f * F, -.01f, sword ? -.13f : -.26f), V(.10f, -.03f, 0) * q, V(0, 0, .13f) * q, .035f, .005f, skin);
        s.tail(.375f, .5f, 0, .150f * q, .92f, .010f, skin);
        for (int i = 0; i < s.pick(8, 0, 0); i++) // finlets
            for (int g = 0; g < 2; g++) {
                const float z = .165f + i * .024f;
                const Slice c = sliceAt(r, z);
                const float y = (g ? -c.dn : c.up) * .9f;
                s.m.tri(V(0, y, z), V(0, y, z + .018f), V(0, y + (g ? -.018f : .018f), z + .020f), sword ? A : s.C, V(1, 0, 0));
            }
        if (sword) blade(s.m, { V(.012f, 0, -.28f), V(.006f, 0, -.40f), V(.001f, 0, -.5f) }, { V(-.012f, 0, -.28f), V(-.006f, 0, -.40f), V(-.001f, 0, -.5f) }, UP, { .008f, .005f, .001f }, s.pick(8, 4, 4), 4, skin);
    }
    if (ham) // the hammer
        blade(s.m, { V(-.125f, .004f, -.455f), V(-.07f, .004f, -.492f), V(0, .004f, -.5f), V(.07f, .004f, -.492f), V(.125f, .004f, -.455f) }, { V(-.125f, .004f, -.425f), V(-.07f, .004f, -.435f), V(0, .004f, -.415f), V(.07f, .004f, -.435f), V(.125f, .004f, -.425f) }, UP, { .008f, .014f, .020f, .014f, .008f }, s.pick(12, 6, 4), s.pick(16, 6, 4), skin);
    s.m.glow = false;
    const float ez = ham ? -.442f : shark ? -.405f : sword ? -.235f : -.452f;
    const Slice c = sliceAt(r, ez);
    for (int two = 0; two < 2; two++) s.eye(V((two ? 1 : -1) * (ham ? .125f : c.w * .90f), c.y + (ham ? 0 : c.up * .35f), ez), V(two ? 1.0f : -1.0f, .1f, -.1f), shark ? .008f : .013f, shark ? V(.08f, .08f, .09f) : V(.85f, .85f, .75f));
}
static void rayFish(const Sea& s, bool manta) {
    const vec3 A = s.A, B = s.B, C = s.C;
    const float W = (manta ? .62f : .36f) * s.fins, z1 = manta ? .12f : .16f;
    auto front = [&](float x) { return manta ? -.34f + .34f * powf(x, 1.5f) + .05f * x : -.42f + .30f * powf(x, 2.2f); };
    auto back = [&](float x) { return manta ? z1 - .26f * sinf(PI * powf(x, .7f)) * .5f + .06f * x * x : z1 - .27f * powf(x, 2.0f); };
    s.m.glow = s.lit;
    for (int two = 0; two < 2; two++)
        net(
            s.m, s.pick(40, 14, 8), s.pick(16, 6, 3), false, two ? -UP : UP,
            [&](float u, float v) {
                const float x = u * 2 - 1, a = fabsf(x), f = front(a), b = tmax(back(a), f + .004f), h = (manta ? .065f : .055f) * s.fat * (expf(-a * a * 9) + .22f * (1 - a)) * powf(sinf(PI * powf(v, .62f)), .8f);
                return V(x * W, (two ? -.55f : 1) * h + (manta ? .05f : .02f) * a * a, lerpf(f, b, v));
            },
            [&](float u, float v, vec3 p, vec3) {
                const float a = fabsf(u * 2 - 1);
                if (two) {
                    const float gill = manta && s.lod == 2 && a < .16f && a > .05f && v > .25f && v < .55f ? .5f + .5f * smooth(-.2f, .5f, sinf(v * 100)) : 1;
                    return mix(B, A, smooth(.82f, 1, a) * .7f) * gill;
                }
                if (manta) return mix(A, B, s.marks * smooth(.11f, .05f, fabsf(v - .22f - .55f * fabsf(a - .30f))) * smooth(.62f, .5f, a));
                return mix(A, C, s.marks * smooth(.68f, .73f, noise(p * 17.0f + V(50, 50, 50), s.sd))) * (.9f + .2f * noise(p * 30.0f + V(50, 50, 50), s.sd)); });
    const float y = manta ? .015f : .018f;
    worm(s.m, { V(0, y, z1 - .04f), V(0, y + .01f, .30f), V(0, y, .5f) }, { manta ? .012f : .020f, .005f, .001f }, s.pick(6, 4, 3), s.pick(12, 5, 2), A * .8f);
    if (manta) {
        for (int two = 0; two < 2; two++) { // the horns that steer food into its mouth
            const float g = two ? 1.0f : -1.0f;
            blade(s.m, { V(g * .085f, .012f, -.33f), V(g * .092f, .0f, -.42f), V(g * .075f, -.02f, -.5f) }, { V(g * .115f, .010f, -.30f), V(g * .118f, -.02f, -.40f), V(g * .085f, -.03f, -.49f) }, norm(V(g, .6f, 0)), { .012f, .007f, .003f }, s.pick(8, 4, 4), s.pick(6, 3, 2), [&](float, float) { return A; });
        }
        if (s.lod) pillow(s.m, V(0, .001f, -.325f), V(.075f, 0, 0), V(0, .014f, 0), V(0, 0, .022f), 1, s.pick(12, 6, 4), s.pick(6, 3, 3), V(.05f, .05f, .06f));
    }
    s.m.glow = false;
    for (int two = 0; two < 2; two++) s.eye(manta ? V((two ? 1 : -1) * .105f, .012f, -.31f) : V((two ? 1 : -1) * .045f, .050f * s.fat, -.27f), V(two ? 1.0f : -1.0f, manta ? 0 : 1.0f, -.2f), manta ? .009f : .012f, V(.75f, .65f, .35f));
}
static void turtle(const Sea& s) {
    const vec3 A = s.A, B = s.B, C = s.C, SK = mix(C, B, .35f);
    auto scale = [&](vec3 p, float often) { // dark plates in pale lines
        float a = 9, b = 9;
        const vec3 q = V(p.x * often + 50, 50, p.z * often + 50);
        for (int i = -1; i <= 1; i++)
            for (int j = -1; j <= 1; j++) {
                const float x = floorf(q.x) + i, z = floorf(q.z) + j, d = len(V(x + .25f + .5f * spot((int)x, (int)z, 1, 4) - q.x, 0, z + .25f + .5f * spot((int)x, (int)z, 2, 4) - q.z));
                if (d < a) b = a, a = d;
                else b = tmin(b, d);
            }
        return smooth(.03f, .13f, b - a);
    };
    s.m.glow = s.lit;
    const std::vector<Slice> shell = { { -.27f, 0, .05f, .02f, .02f }, { -.23f, 0, .16f, .05f, .03f }, { -.10f, 0, .235f, .098f, .045f }, { .06f, 0, .225f, .100f, .045f }, { .22f, 0, .13f, .055f, .03f }, { .32f, 0, .015f, .006f, .006f } };
    loft(s.m, shell, s.pick(40, 12, 8), s.pick(26, 8, 5), [&](float z, float up, vec3 p, vec3) {
        if (up < -.05f) return C * .95f;
        vec3 seam = V(fabsf(p.x), 0, z), c = mix(A, B, patch(p, 14, s.sd));
        // five plates down the middle, four on each side, a ring of little ones
        const float row = seam.x < .075f ? fabsf(fmodf(z + .5f, .11f) - .055f) : fabsf(fmodf(z + .445f, .13f) - .065f), edge = seam.x < .075f ? .055f : .065f;
        const float line = tmin(edge - row, tmin(fabsf(seam.x - .075f), up < .35f ? fabsf(up - .30f) * .15f : 1.0f));
        return mix(c, C, s.marks * .8f * smooth(.007f, .002f, line)); });
    auto hide = [&](vec3 p) { return mix(C, SK * .7f, s.marks * scale(p, 26) + (1 - s.marks) * .5f); };
    const std::vector<Slice> head = { { -.5f, .010f, .010f, .010f, .012f }, { -.48f, .012f, .035f, .032f, .030f }, { -.42f, .014f, .052f, .046f, .038f }, { -.35f, .010f, .042f, .036f, .034f }, { -.24f, 0, .055f, .030f, .030f } };
    loft(s.m, head, s.pick(18, 8, 6), s.pick(18, 6, 4), [&](float, float up, vec3 p, vec3) { return up < -.3f ? C : hide(p); });
    const float q = s.fins;
    auto flipper = [&](vec3 p, vec3 mid, vec3 tip, float c0, float c1) {
        const std::vector<vec3> f = { p, p + mid, p + tip }, b = { p + V(-.01f, 0, c0), p + mid + V(-.03f, 0, c1), p + tip + V(-.008f, 0, .035f) };
        for (int two = 0; two < 2; two++) blade(s.m, two ? mirrored(f) : f, two ? mirrored(b) : b, UP, { .020f, .012f, .003f }, s.pick(12, 5, 4), s.pick(16, 4, 2), [&](float t, float g) { return hide(V(t * .4f + .2f, 0, g * .06f)); });
    };
    flipper(V(.13f, .0f, -.24f), V(.17f, -.015f, -.06f) * q, V(.40f, .03f, .17f) * q, .11f, .11f);
    flipper(V(.10f, .0f, .20f), V(.08f, -.01f, .08f) * q, V(.13f, -.01f, .18f) * q, .06f, .06f);
    s.m.tri(V(-.02f, 0, .29f), V(.02f, 0, .29f), V(0, -.004f, .38f), SK, UP);
    s.m.glow = false;
    for (int two = 0; two < 2; two++) s.eye(V((two ? 1 : -1) * .044f, .026f, -.45f), V(two ? 1.0f : -1.0f, .25f, -.35f), .010f, V(.12f, .10f, .08f));
}
static void whale(const Sea& s, bool orca) {
    const vec3 A = s.A, B = s.B, K = V(.05f, .05f, .06f);
    const float F = s.fat, q = s.fins;
    std::vector<Slice> r;
    if (orca) r = { { -.5f, -.012f, .012f, .012f, .012f }, { -.475f, -.010f, .046f, .040f, .034f }, { -.40f, 0, .078f, .074f, .062f }, { -.24f, 0, .104f, .104f, .096f }, { -.04f, 0, .102f, .100f, .096f }, { .16f, .004f, .062f, .066f, .062f }, { .32f, .006f, .026f, .034f, .032f }, { .41f, .004f, .012f, .014f, .014f } };
    else r = { { -.5f, -.010f, .020f, .008f, .014f }, { -.47f, -.012f, .046f, .018f, .034f }, { -.38f, -.012f, .068f, .038f, .066f }, { -.24f, -.006f, .088f, .070f, .096f }, { -.06f, 0, .090f, .086f, .088f }, { .14f, .004f, .058f, .064f, .056f }, { .32f, .006f, .022f, .032f, .030f }, { .42f, .004f, .010f, .012f, .012f } };
    for (Slice& c : r) c.w *= F, c.up *= F, c.dn *= F;
    s.m.glow = s.lit;
    loft(s.m, r, s.pick(44, 12, 7), s.pick(54, 14, 7), [&](float z, float up, vec3 p, vec3) {
        if (orca) {
            vec3 c = A;
            const float chin = z < -.26f ? -.30f : z < .08f ? -.72f : z < .24f ? -.72f + .75f * sinf(PI * clampf((z - .08f) / .16f, 0, 1)) : -.9f;
            c = mix(B, c, smooth(chin - .05f, chin + .05f, up));
            const float e = len(V(0, (up - .34f) * .22f, (z + .355f) + (up - .34f) * .03f) * 1.0f), eye = e * e * 1.0f;
            if (fabsf(p.x) > .02f) c = mix(c, B, s.marks * smooth(.0022f, .0014f, eye * (1 + 0)));
            return mix(c, mix(A, B, .45f), s.marks * smooth(.70f, .85f, up) * smooth(.050f, .030f, fabsf(z - .075f)));
        }
        const float line = z < .05f ? -.12f : -.12f - (z - .05f) * 4;
        vec3 c = mix(mix(B, A, .15f + .3f * noise(p * 14.0f + V(50, 50, 50), s.sd)), A, smooth(line - .12f, line + .10f, up));
        if (z < .0f && up < line) c = c * (.62f + .38f * smooth(-.5f, .5f, sinf(p.x * 260 / F))); // the folds of its throat
        c = mix(c, K, .7f * smooth(.030f, .012f, fabsf(up - .12f - (z + .5f) * .6f)) * smooth(-.31f, -.34f, z));
        return c * (.90f + .20f * noise(p * 22.0f + V(50, 50, 50), s.sd)); });
    s.tail(.385f, .5f, .004f, (orca ? .135f : .175f) * q, .55f, .013f, [&](float t, float f) { return orca ? A : mix(A, B, .5f * s.marks * smooth(.4f, .8f, t) * (f > 0 ? 0.0f : 1.0f)); }, true);
    const float top = sliceAt(r, orca ? -.02f : .16f).up * .85f;
    if (orca) {
        blade(s.m, { V(0, top, -.07f), V(0, top + .09f * q, -.02f), V(0, top + .165f * q, .035f) }, { V(0, top - .01f, .055f), V(0, top + .08f * q, .040f), V(0, top + .16f * q, .050f) }, V(1, 0, 0), { .012f, .008f, .002f }, s.pick(8, 4, 4), s.pick(8, 3, 2), [&](float, float) { return A; });
        s.pair(V(.075f * F, -.05f * F, -.27f), V(.12f, -.07f, 0) * q, V(0, 0, .07f) * q, .085f, .014f, [&](float, float) { return A; });
    } else {
        blade(s.m, { V(0, top, .13f), V(0, top + .02f, .17f), V(0, top + .030f * q, .205f) }, { V(0, top - .02f, .24f), V(0, top + .008f, .22f), V(0, top + .028f * q, .212f) }, V(1, 0, 0), { .010f, .007f, .002f }, s.pick(8, 4, 4), 3, [&](float, float) { return A; });
        s.pair(V(.075f * F, -.045f * F, -.27f), V(.26f, -.10f, 0) * q, V(0, 0, .16f) * q, .070f, .013f, [&](float t, float f) { return mix(A, B, s.marks * smooth(-.3f, .3f, sinf(t * 23) + f)); }); // almost a third of its length
        for (int i = 0; i < s.pick(26, 0, 0); i++) {
            const float z = lerpf(-.485f, -.34f, spot(i, 1, 1, 6)), a = (spot(i, 2, 1, 6) - .5f) * 2.2f;
            const Slice c = sliceAt(r, z);
            orb(s.m, V(sinf(a) * c.w, c.y + cosf(a) * c.up, z), .0045f, 5, 4, [&](vec3) { return A * 1.25f; });
        }
    }
    s.m.glow = false;
    const Slice c = sliceAt(r, orca ? -.41f : -.335f);
    for (int two = 0; two < 2; two++) s.eye(V((two ? 1 : -1) * c.w * .985f, c.y - c.dn * .05f, c.z), V(two ? 1.0f : -1.0f, 0, 0), .006f, V(.15f, .12f, .10f));
}
static void eel(const Sea& s, bool olm) {
    const vec3 A = s.A, B = s.B, C = s.C;
    const float h = (olm ? .030f : .050f) * s.fat;
    std::vector<vec3> l;
    for (int i = 0; i <= 9; i++) l.push_back(V((olm ? .05f : .085f) * sinf(i * .85f) * i / 9.0f, 0, -.5f + i / 9.0f));
    s.m.glow = s.lit;
    auto skin = [&](float t, float a, vec3 p, vec3) {
        if (olm) return mix(A, B, .5f * s.marks * patch(p, 12, s.sd) + .25f * smooth(.1f, 0, t)) * (.94f + .06f * sinf(t * 160));
        vec3 c = mix(A, B, s.marks * smooth(.50f, .58f, noise(p * 21.0f + V(50, 50, 50), s.sd)));
        return mix(c, V(.10f, .04f, .04f), .9f * smooth(.10f, .04f, fabsf(sinf(a) - .05f)) * smooth(.105f, .09f, t)) * (.95f + .05f * sinf(t * 90));
    };
    worm(s.m, l, olm ? std::vector<float>{ h * .55f, h * 1.05f, h * .85f, h, h * .95f, h * .8f, h * .55f, h * .1f } : std::vector<float>{ h * .30f, h * .95f, h * 1.05f, h, h * .95f, h * .85f, h * .65f, h * .35f, h * .05f }, s.pick(16, 7, 5), s.pick(70, 18, 7), skin, 1.25f);
    if (!olm) { // one fin from its head to round its tail
        std::vector<vec3> a, b;
        for (int i = 0; i <= 12; i++) {
            const float t = .16f + .84f * i / 12.0f;
            const float up = h * (1.0f - .98f * powf(clampf((t - .35f) / .65f, 0, 1), 1.3f));
            a.push_back(onLine(l, t) + UP * up);
            b.push_back(onLine(l, t) + UP * (up + .030f * s.fins * smooth(.16f, .3f, t) * (1 - .6f * smooth(.8f, 1, t))));
        }
        blade(s.m, a, b, V(1, 0, 0), { .006f }, s.pick(6, 4, 4), s.pick(40, 12, 5), [&](float t, float f) { return mix(C, mix(A, B, .5f), .5f + .5f * f) * (.9f + .1f * sinf(t * 150)); });
    } else {
        for (int two = 0; two < 2; two++) {
            const float g = two ? 1.0f : -1.0f;
            for (int i = 0; i < s.pick(3, 1, 0); i++) // its gills are outside
                for (int k = 0; k < 5; k++) {
                    const vec3 p = V(g * h * .8f, .01f, -.385f + i * .014f), e = p + V(g * .05f, .035f - i * .02f, .035f + i * .006f) * s.fins;
                    if (!k) hose(s.m, { p, e }, { .005f, .003f }, 4, C, false);
                    hose(s.m, { mix(p, e, .3f + k * .16f), mix(p, e, .3f + k * .16f) + V(g * .012f, k & 1 ? .020f : -.018f, .010f) }, { .003f, .001f }, 3, C, false);
                }
            for (int i = 0; i < 2; i++) {
                const float z = i ? .06f : -.32f;
                const vec3 p = onLine(l, z + .5f) + V(g * h * .8f, -.01f, 0), e = p + V(g * .05f, -.016f, i ? .02f : -.015f) * s.fins, f = e + V(g * .008f, -.012f, -.040f) * s.fins;
                hose(s.m, { p, e, f }, { .008f, .006f, .005f }, s.pick(6, 4, 3), A);
                for (int k = 0; k < s.pick(3, 0, 0); k++) hose(s.m, { f, f + V((k - 1) * .008f, -.002f, -.014f) }, { .003f, .001f }, 3, A);
            }
        }
        blade(s.m, { V(l[7].x, 0, l[7].z), l[8] + UP * .015f, l[9] }, { V(l[7].x, 0, l[7].z), l[8] + UP * .045f, l[9] + UP * .01f }, V(1, 0, 0), { .003f }, 5, s.pick(8, 3, 2), [&](float, float) { return B; });
    }
    s.m.glow = false;
    if (!olm)
        for (int two = 0; two < 2; two++) s.eye(V((two ? 1 : -1) * h * .56f, h * .42f, -.445f), V(two ? 1.0f : -1.0f, .5f, -.2f), .011f, V(.95f, .9f, .6f));
}
static void seahorse(const Sea& s) {
    const vec3 A = s.A, B = s.B, C = s.C;
    const std::vector<vec3> l = { V(0, .90f, -.03f), V(0, .84f, .035f), V(0, .74f, .055f), V(0, .60f, -.005f), V(0, .46f, -.02f), V(0, .33f, .035f), V(0, .20f, .055f), V(0, .09f, .010f), V(0, .055f, -.075f), V(0, .115f, -.115f), V(0, .155f, -.070f), V(0, .125f, -.040f) };
    const float f = s.fat;
    s.m.glow = s.lit;
    auto skin = [&](float t, float a, vec3 p, vec3) { return mix(mix(A, B, s.marks * patch(p, 13, s.sd)), C, .5f * smooth(.2f, .9f, fabsf(sinf(a * 3.5f)) * fabsf(sinf(t * 88)))); };
    const int n = s.pick(14, 7, 5), rows = s.pick(90, 24, 11);
    std::vector<float> th;
    static const float TH[12] = { .050f, .052f, .056f, .088f, .092f, .060f, .040f, .030f, .023f, .017f, .012f, .006f };
    for (int i = 0; i < s.pick(90, 24, 11) + 1; i++) th.push_back(onLine(std::vector<float>(TH, TH + 12), i / (float)rows) * f * (1 + (s.lod == 2 ? .10f * fabsf(sinf(i * PI * .5f)) : 0)));
    worm(s.m, l, th, n, rows, skin);
    worm(s.m, { V(0, .905f, .045f), V(0, .915f, -.02f), V(0, .885f, -.075f), V(0, .855f, -.125f), V(0, .835f, -.175f), V(0, .832f, -.195f) }, { .028f, .062f, .050f, .022f, .018f, .022f }, n, s.pick(22, 8, 5), skin);
    for (int i = 0; i < s.pick(5, 3, 0); i++) hose(s.m, { V(0, .95f, .0f), V((i - 2) * .018f, 1.0f - .008f * fabsf(i - 2.0f), .02f + (i & 1) * .012f) }, { .014f, .004f }, 4, C); // its crown
    if (s.lod == 2)
        for (int i = 0; i < 9; i++)
            for (int two = 0; two < 2; two++) {
                const vec3 p = onLine(l, .10f + i * .055f);
                hose(s.m, { p + V((two ? 1 : -1) * .03f, 0, .02f), p + V((two ? 1 : -1) * .06f * f, .008f, .055f + (i == 3 || i == 4 ? .03f : 0)) }, { .014f, .003f }, 4, C);
            }
    blade(s.m, { V(0, .66f, .06f), V(0, .62f, .15f * s.fins) }, { V(0, .47f, .06f), V(0, .50f, .14f * s.fins) }, V(1, 0, 0), { .004f, .002f }, 6, 3, [&](float t, float g) { return mix(C, A, .4f + .3f * sinf(g * 14 + t)); });
    s.m.glow = false;
    for (int two = 0; two < 2; two++) s.eye(V((two ? 1 : -1) * .043f, .915f, -.055f), V(two ? 1.0f : -1.0f, 0, -.2f), .018f, V(.9f, .75f, .3f));
}
static void angler(const Sea& s) {
    const vec3 A = s.A, B = s.B, C = s.C, T = V(.86f, .86f, .78f);
    const float F = s.fat;
    // two jaws, open
    const std::vector<Slice> body = { { -.30f, .05f, .11f, .11f, .02f }, { -.22f, .03f, .16f, .17f, .12f }, { -.05f, 0, .19f, .20f, .20f }, { .12f, 0, .14f, .14f, .14f }, { .26f, .01f, .055f, .055f, .05f }, { .33f, .01f, .020f, .035f, .03f } };
    std::vector<Slice> b = body;
    for (Slice& c : b) c.w *= F, c.up *= F, c.dn *= F;
    auto skin = [&](float, float, vec3 p, vec3) { return mix(A, B, s.marks * patch(p, 11, s.sd)); };
    loft(s.m, b, s.pick(24, 9, 6), s.pick(26, 8, 5), skin);
    const int n = s.pick(17, 7, 5);
    for (int up = 0; up < 2; up++) {
        const float g = up ? 1.0f : -1.0f;
        auto rim = [&](float u) { // round the mouth from corner to corner
            const float a = PI * u;
            return V(-cosf(a) * .150f * F, (up ? .085f : -.13f) * sinf(a) + .0f, -.18f - sinf(a) * (up ? .17f : .24f));
        };
        net(s.m, s.pick(24, 9, 5), s.pick(6, 3, 2), false, V(0, g, -.3f), [&](float u, float v) {
            const vec3 r = rim(u), in = V(r.x * 1.05f, g * .15f * F, -.10f);
            return mix(r, in, v) + V(0, g * .05f * sinf(PI * v) * sinf(PI * u), 0); }, [&](float, float v, vec3 p, vec3) { return mix(mix(A, B, .4f), skin(0, 0, p, UP), smooth(0, .4f, v)); });
        for (int i = 0; i < n; i++) { // teeth like glass splinters
            const vec3 p = rim((i + .5f) / n);
            const float L = (.045f + .055f * spot(i, up, 1, s.sd)) * (i % 2 ? .7f : 1.1f);
            hose(s.m, { p, p + V(0, -g * L, .012f) }, { .0065f, 0 }, s.pick(5, 3, 3), T, false);
        }
    }
    pillow(s.m, V(0, -.01f, -.20f), V(.125f * F, 0, 0), V(0, .09f, 0), V(0, 0, .06f), 1, s.pick(14, 6, 5), s.pick(8, 4, 3), V(.10f, .03f, .04f));
    auto fin = [&](float t, float f) { return mix(A, B, .5f) * (.85f + .15f * sinf(t * 40 + f)); };
    s.tail(.30f, .5f, .01f, .13f * s.fins, .1f, .03f, fin);
    s.along(b, .08f, .27f, .10f * s.fins, 1, { .5f, 1, .8f }, fin);
    s.along(b, .10f, .27f, .08f * s.fins, -1, { .5f, 1, .8f }, fin);
    s.pair(V(.15f * F, -.05f, .0f), V(.09f, -.02f, 0) * s.fins, V(0, 0, .06f), .05f, .006f, fin);
    const vec3 lure = V(0, .30f * F, -.49f);
    worm(s.m, { V(0, .16f * F, -.18f), V(0, .33f * F, -.24f), V(0, .40f * F, -.38f), lure }, { .012f, .007f, .005f, .004f }, s.pick(6, 4, 3), s.pick(16, 6, 3), A);
    s.m.glow = s.lit;
    orb(s.m, lure, .030f, s.pick(12, 6, 4), s.pick(8, 4, 3), [&](vec3) { return C; });
    s.m.glow = false;
    for (int two = 0; two < 2; two++) s.eye(V((two ? 1 : -1) * .115f * F, .10f * F, -.235f), V(two ? 1.0f : -1.0f, .5f, -.6f), .016f, V(.7f, .85f, .85f));
}
static void jelly(const Sea& s, bool mane) {
    const vec3 A = s.A, B = s.B, C = s.C;
    const float R = (mane ? .20f : .36f) * s.fat, H = (mane ? .13f : .20f) * s.fat, y0 = 1 - H;
    Rng r(s.sd, 101);
    s.m.glow = s.lit;
    const int lobes = mane ? 8 : 16;
    auto bell = [&](float u, float v, float in) { // v: 0 at its rim, 1 at the top
        const float a = PI * .5f * v, k = cosf(a), wave = 1 + (mane ? .10f : .03f) * powf(fabsf(cosf(u * PI * lobes)), .6f) * (1 - v) - (v < .15f ? .07f * (1 - v / .15f) : 0);
        return round_(2 * PI * u) * (R * in * powf(tmax(0.0f, k), .8f) * wave) + UP * (y0 + H * in * powf(sinf(a), .9f) - (v < .01f ? .012f : 0));
    };
    net(s.m, s.pick(64, 20, 9), s.pick(12, 5, 3), true, BODY, [&](float u, float v) { return bell(u, v, 1); }, [&](float u, float v, vec3, vec3) {
        vec3 c = mix(B, A, smooth(0, .35f, v)) * (.90f + .10f * cosf(2 * PI * u * lobes));
        if (mane) return mix(c, C, .5f * s.marks * smooth(.5f, 1, v));
        const float x = sinf(PI * .5f * (1 - v)) * 1.0f; // the four rings one sees through it
        for (int i = 0; i < 4; i++) {
            const vec3 d = round_(2 * PI * u) * x - round_(i * PI / 2 + .4f) * .34f;
            c = mix(c, C, s.marks * smooth(.075f, .035f, fabsf(len(d) - .20f)));
        }
        return c; });
    net(s.m, s.pick(32, 12, 7), s.pick(6, 3, 2), true, -UP, [&](float u, float v) { return bell(u, v, .90f) - UP * .004f; }, [&](float, float v, vec3, vec3) { return mix(B, C, v * .6f) * .85f; });
    const int arms = mane ? s.pick(12, 6, 3) : 4; // the frilly ones in the middle
    for (int i = 0; i < arms; i++) {
        const float a = i * 2 * PI / arms + .4f, L = (mane ? r(.30f, .55f) : r(.45f, .60f)) * tmin(1.3f, s.fins), w = mane ? .030f : .035f;
        const vec3 p = V(0, y0 + H * .35f, 0) + round_(a) * (R * .22f);
        for (int k = 0; k < s.pick(2, 1, 1); k++)
            ribbon(s.m, { p, p + round_(a) * .03f - UP * (L * .35f), p + round_(a + .5f) * .06f - UP * (L * .7f), p + round_(a + .2f) * .04f - UP * L }, norm(round_(a + PI / 2 + k * 1.3f) + V(0, .001f, 0)), w, .9f, s.pick(26, 7, 3), s.pick(3, 1, 1), mix(C, A, .3f), B, r(0, 6));
    }
    const int n = mane ? s.pick(120, 34, 10) : s.pick(90, 26, 8);
    for (int i = 0; i < n; i++) {
        const float a = i * 2 * PI / n * (mane ? 5.2f : 1), k = mane ? r(.35f, .95f) : .95f, L = (mane ? y0 * r(.55f, 1) : r(.10f, .28f)) * tmin(1.0f / tmin(1.0f, y0 + .2f), mane ? tmin(1.0f, .6f + .4f * s.fins) : s.fins), w = r(-.04f, .04f);
        const vec3 p = round_(a) * (R * k) + UP * (y0 + .004f);
        hose(s.m, { p, p + round_(a) * w * .5f - UP * (L * .33f), p + round_(a + 1.5f) * w - UP * (L * .66f), p + round_(a) * w - UP * L }, { mane ? .0032f : .0022f, .0012f }, 3, mix(mane ? C : A, B, r()), false);
    }
    s.m.glow = false;
}
static void squid(const Sea& s) { // it swims with its pointed end first
    const vec3 A = s.A, B = s.B, C = s.C;
    const float F = s.fat;
    auto skin = [&](float, float up, vec3 p, vec3) { return mix(mix(C, A, smooth(-.7f, .2f, up)), B, s.marks * smooth(.58f, .64f, noise(p * 60.0f + V(50, 50, 50), s.sd)) * smooth(-.4f, .2f, up)); };
    s.m.glow = s.lit;
    std::vector<Slice> r = { { -.5f, 0, .004f, .004f, .004f }, { -.46f, 0, .020f, .020f, .020f }, { -.32f, 0, .052f, .052f, .052f }, { -.10f, 0, .066f, .066f, .066f }, { .03f, 0, .060f, .060f, .060f }, { .05f, 0, .044f, .044f, .044f }, { .10f, 0, .052f, .046f, .046f }, { .17f, 0, .034f, .034f, .034f }, { .19f, 0, .012f, .012f, .012f } };
    for (Slice& c : r) c.w *= F, c.up *= F, c.dn *= F;
    loft(s.m, r, s.pick(22, 9, 6), s.pick(40, 12, 7), skin);
    for (int two = 0; two < 2; two++) {
        const float g = two ? 1.0f : -1.0f;
        blade(s.m, { V(g * .012f, .01f, -.49f), V(g * .10f * s.fins, .012f, -.40f), V(g * .155f * s.fins, .01f, -.31f) }, { V(g * .04f, .01f, -.17f), V(g * .09f * s.fins, .012f, -.20f), V(g * .150f * s.fins, .01f, -.29f) }, UP, { .008f, .005f, .001f }, s.pick(8, 4, 4), s.pick(8, 3, 2), [&](float t, float) { return mix(A, C, t * .5f); });
    }
    for (int i = 0; i < 10; i++) {
        const bool feeler = i >= 8;
        if (!s.lod && i % 2) continue;
        const float a = (feeler ? (i - 8) * PI : i * PI / 4 + .4f), L = (feeler ? .31f : .17f + .04f * (i % 3)) * tmin(1.2f, tmax(.6f, s.fins)), w = .4f * sinf(i * 2.3f);
        const vec3 d = V(cosf(a), sinf(a), 0), p = d * .022f + V(0, 0, .17f), e = V(cosf(a + w), sinf(a + w), 0);
        worm(s.m, { p, p + d * .025f + V(0, 0, L * .4f), p + e * .035f + V(0, 0, L * .75f), p + e * .012f + V(0, 0, L) }, feeler ? std::vector<float>{ .007f, .005f, .004f, .010f, .002f } : std::vector<float>{ .015f, .011f, .007f, .001f }, s.pick(7, 4, 3), s.pick(16, 5, 2), [&](float t, float, vec3, vec3) { return mix(A, C, .3f + .3f * sinf(t * 40)); });
    }
    s.m.glow = false;
    for (int two = 0; two < 2; two++) s.eye(V((two ? 1 : -1) * .050f * F, .004f, .10f), V(two ? 1.0f : -1.0f, 0, 0), .021f, V(.85f, .88f, .80f));
}
static void octopus(const Sea& s) {
    const vec3 A = s.A, B = s.B, C = s.C;
    const float F = s.fat;
    Rng r(s.sd, 102);
    auto skin = [&](vec3 p) { return mix(A, B, s.marks * patch(p, 8, s.sd, 1.8f)); };
    s.m.glow = s.lit;
    // the bag behind its eyes, then the head
    worm(s.m, { V(0, .17f, -.09f), V(0, .27f, -.05f), V(0, .36f, .05f), V(0, .40f, .17f), V(0, .37f, .27f) }, { .060f * F, .088f * F, .105f * F, .125f * F, .085f * F, .01f }, s.pick(24, 10, 6), s.pick(26, 8, 5), [&](float, float, vec3 p, vec3) { return skin(p); });
    for (int i = 0; i < 8; i++) {
        const float a = (i + .5f) * PI / 4 + r(-.12f, .12f), L = r(.40f, .58f) * s.fins, curl = (i & 1 ? 1 : -1) * r(.7f, 1.5f), hi = r(.0f, .06f);
        std::vector<vec3> l = { V(0, .17f, -.05f) + round_(a) * .03f };
        float w = a;
        vec3 p = V(0, 0, -.04f) + round_(a) * .14f;
        l.push_back(p + UP * .075f);
        for (int k = 0; k < 7; k++) {
            w += curl * (.10f + .13f * k);
            p += round_(w) * (L / 7 * (1.35f - .10f * k));
            l.push_back(p + UP * (.020f + hi * fabsf(sinf(k * 1.2f)) * (1 - k / 8.0f)));
        }
        worm(s.m, l, { .055f * F, .046f * F, .036f, .027f, .018f, .010f, .003f }, s.pick(10, 5, 3), s.pick(44, 12, 6), [&](float, float, vec3 q, vec3 n) { return n.y < -.35f ? C : skin(q); });
        if (s.lod == 2)
            for (int k = 0; k < 16; k++) { // suckers along the side
                const float t = .22f + k * .045f, th = lerpf(.034f, .008f, k / 16.0f);
                const vec3 q = onLine(l, t), d = norm(onLine(l, t + .02f) - q), o = norm(cross(d, UP)) * (i & 1 ? 1.0f : -1.0f);
                orb(s.m, q + o * th * .85f - UP * (th * .45f), th * .32f, 6, 4, [&](vec3) { return C; });
            }
    }
    s.m.glow = false;
    for (int two = 0; two < 2; two++) {
        const float g = two ? 1.0f : -1.0f;
        orb(s.m, V(g * .070f * F, .300f, -.080f), .034f, s.pick(12, 6, 4), s.pick(8, 4, 3), [&](vec3) { return skin(V(g * .07f, .3f, -.08f)); });
        s.eye(V(g * .090f * F, .308f, -.098f), V(g, .15f, -.7f), .020f, V(.90f, .78f, .35f));
    }
}
static void nautilus(const Sea& s) {
    snail(s.m, .36f, 0, 2.4f, s.lod == 2, s.A, s.B, 9 * s.marks, s.sd, true);
    const vec3 p = V(0, .24f, -.20f);
    pillow(s.m, p + V(0, .045f, -.045f), V(.105f * s.fat, 0, 0), V(0, .055f, .055f), V(0, -.045f, .075f), .9f, s.pick(16, 7, 5), s.pick(9, 5, 3), mix(s.B, s.C, .4f)); // its hood
    for (int i = 0; i < s.pick(34, 12, 5); i++) {
        const float a = i * GOLD, e = sqrtf((i + .5f) / s.pick(34, 12, 5)), L = (.16f + .10f * spot(i, 1, 1, s.sd)) * s.fins;
        const vec3 o = p + V(cosf(a) * e * .075f, -.035f + sinf(a) * e * .045f, -.05f), d = norm(V(cosf(a) * e * .8f, sinf(a) * e * .8f - .25f, -1));
        hose(s.m, { o, o + d * (L * .5f), o + d * L + V(cosf(a * 3), -.5f, 0) * .02f }, { .0085f, .0065f, .002f }, s.pick(5, 3, 3), s.C, false);
    }
    for (int two = 0; two < 2; two++) s.eye(p + V((two ? 1 : -1) * .100f * s.fat, 0, -.035f), V(two ? 1.0f : -1.0f, 0, -.2f), .026f, V(.88f, .80f, .66f));
}
static void claw(const Sea& s, vec3 p, vec3 d, float g, float L, vec3 col, vec3 tip) { // points along d, its thumb on the inside
    const vec3 side = norm(cross(d, UP)) * g, m0 = p + d * (L * .40f);
    worm(s.m, { p, p + d * (L * .22f) + side * (L * .05f), m0 + side * (L * .06f), p + d * (L * .75f) + side * (L * .12f), p + d * L + side * (L * -.02f) }, { L * .08f, L * .21f, L * .22f, L * .10f, L * .01f }, s.pick(10, 5, 4), s.pick(14, 6, 3), [&](float t, float, vec3 q, vec3) { return mix(col * (.85f + .3f * noise(q * 30.0f + V(50, 50, 50), s.sd)), tip, smooth(.72f, .85f, t)); }, .7f);
    worm(s.m, { m0 - side * (L * .10f), p + d * (L * .62f) - side * (L * .24f), p + d * (L * .95f) - side * (L * .10f) }, { L * .09f, L * .075f, L * .01f }, s.pick(8, 4, 3), s.pick(9, 4, 2), [&](float t, float, vec3, vec3) { return mix(col, tip, smooth(.55f, .75f, t)); }, .7f);
}
static void crabOf(const Sea& s, bool lobster) {
    const vec3 A = s.A, B = s.B, C = s.C;
    const float F = s.fat, q = s.fins;
    auto skin = [&](vec3 p) { return mix(A, B, s.marks * patch(p, 15, s.sd, 1.6f)); };
    auto limb = [&](const std::vector<vec3>& l, float r0, float r1, vec3 c) {
        for (int two = 0; two < 2; two++) {
            const std::vector<vec3> k = two ? mirrored(l) : l;
            for (size_t i = 0; i + 1 < k.size(); i++) {
                const float a = lerpf(r0, r1, i / (float)(k.size() - 1)), b = lerpf(r0, r1, (i + 1) / (float)(k.size() - 1));
                hose(s.m, { k[i], mix(k[i], k[i + 1], .7f), k[i + 1] }, { a * .8f, a, b * .8f }, s.pick(7, 4, 3), i + 2 == k.size() ? mix(c, C, .5f) : c * (1 - .06f * i));
            }
        }
    };
    s.m.glow = s.lit;
    if (!lobster) {
        net(
            s.m, s.pick(48, 16, 9), s.pick(14, 5, 3), true, BODY,
            [&](float u, float v) {
                const float a = 2 * PI * u, b = PI * (v - .5f), w = 1 + .05f * sinf(a * 2 + PI * .5f) + (cosf(a - PI * 1.5f) > .3f && s.lod == 2 ? .035f * powf(fabsf(sinf(a * 9)), 3) : 0);
                return V(cosf(a) * .255f * w * powf(cosf(b), .55f), .165f + sinf(b) * (b > 0 ? .085f : .060f) * F, sinf(a) * .175f * w * powf(cosf(b), .55f));
            },
            [&](float, float v, vec3 p, vec3) { return v < .42f ? mix(C, A, .3f) : skin(p); });
        for (int i = 0; i < 4; i++) {
            const float a = -.35f + i * .42f;
            const vec3 d = V(cosf(a), 0, sinf(a)), p = V(d.x * .20f, .15f, d.z * .14f);
            limb({ p, p + V(d.x * .15f, .085f, d.z * .13f) * q, p + V(d.x * .27f, .0f, d.z * .24f) * q, V(p.x + d.x * .33f * q, 0, p.z + d.z * .30f * q) }, .026f, .008f, A);
        }
        limb({ V(.15f, .15f, -.12f), V(.27f, .17f, -.17f), V(.27f, .15f, -.27f) }, .030f, .036f, A);
        for (int two = 0; two < 2; two++) claw(s, V((two ? 1 : -1) * .27f, .15f, -.26f), norm(V(two ? -.45f : .45f, -.05f, -1)), two ? 1.0f : -1.0f, (two ? .23f : .19f) * q, A, B);
        for (int two = 0; two < 2; two++) {
            const vec3 p = V((two ? 1 : -1) * .055f, .20f, -.165f), e = p + V(0, .045f, -.015f);
            hose(s.m, { p, e }, { .009f }, 4, A, false);
            s.eye(e, V(0, .3f, -1), .014f, V(.1f, .1f, .1f));
        }
    } else {
        const std::vector<Slice> head = { { -.28f, .080f, .012f, .010f, .010f }, { -.22f, .078f, .034f, .032f, .028f }, { -.10f, .078f, .056f, .052f, .042f }, { .04f, .076f, .056f, .050f, .042f }, { .055f, .076f, .040f, .036f, .032f } };
        loft(s.m, head, s.pick(18, 8, 6), s.pick(18, 7, 4), [&](float, float up, vec3 p, vec3) { return up < -.4f ? C : skin(p); });
        for (int i = 0; i < 6; i++) { // its tail, ring over ring
            const float z = .045f + i * .052f, w = .050f - i * .0035f, y = .074f - i * .004f;
            loft(s.m, { { z - .008f, y, w * .92f, w * .85f, w * .70f }, { z + .020f, y, w * 1.05f, w * .98f, w * .75f }, { z + .055f, y, w * .90f, w * .82f, w * .65f } }, s.pick(16, 7, 5), s.pick(5, 2, 2), [&](float k, float up, vec3 p, vec3) { return up < -.4f ? C : mix(skin(p), B, .5f * smooth(z + .040f, z + .055f, k)); });
        }
        for (int i = 0; i < 5; i++) {
            const float a = (i - 2) * .48f;
            const vec3 p = V(sinf(a) * .015f, .052f, .345f), e = p + V(sinf(a), -.18f, cosf(a)) * (.135f * q), x = V(cosf(a), 0, -sinf(a));
            blade(s.m, { p + x * .010f, mix(p, e, .6f) + x * .034f, e + x * .020f }, { p - x * .010f, mix(p, e, .6f) - x * .034f, e - x * .020f }, UP, { .006f, .004f, .002f }, s.pick(8, 4, 4), s.pick(6, 3, 2), [&](float t, float) { return mix(A, B, t * .8f); });
        }
        for (int i = 0; i < 4; i++) limb({ V(.045f, .065f, -.10f + i * .042f), V(.045f + .075f * q, .10f, -.13f + i * .062f), V(.045f + .135f * q, 0, -.16f + i * .085f) }, .011f, .004f, mix(A, C, .25f));
        limb({ V(.040f, .070f, -.18f), V(.105f, .078f, -.225f), V(.105f, .070f, -.295f) }, .016f, .020f, A);
        for (int two = 0; two < 2; two++) {
            const float g = two ? 1.0f : -1.0f;
            claw(s, V(g * .105f, .068f, -.285f), norm(V(-g * .15f, -.02f, -1)), g, (two ? .235f : .205f) * tmin(q, 1.3f), A, B);
            if (s.lod) worm(s.m, { V(g * .016f, .095f, -.25f), V(g * .10f, .19f, -.30f), V(g * .22f, .24f, -.12f), V(g * .27f, .20f, .16f) }, { .0055f, .003f, .0015f }, s.pick(4, 3, 3), s.pick(20, 6, 3), C);
            s.eye(V(g * .026f, .105f, -.235f), V(g, .4f, -.7f), .010f, V(.1f, .1f, .1f));
        }
    }
    s.m.glow = false;
}
static void batHead(const Sea& s, vec3 p, float k) { // looks toward -z
    orb(s.m, p, .052f * k, s.pick(12, 6, 4), s.pick(8, 4, 3), [&](vec3 d) { return s.A * (.85f + .25f * d.y); });
    pillow(s.m, p + V(0, -.012f, -.046f) * k, V(.022f * k, 0, 0), V(0, .018f * k, 0), V(0, 0, .024f * k), 1, s.pick(8, 5, 4), s.pick(5, 3, 3), s.B * 1.3f);
    for (int two = 0; two < 2; two++) {
        const float g = two ? 1.0f : -1.0f;
        for (int in = 0; in < s.pick(2, 1, 1); in++) {
            const vec3 a = p + V(g * .012f, .035f, .004f - in * .003f) * k, b = p + V(g * .050f, .022f, .010f - in * .003f) * k, t = p + V(g * .050f, .115f, -.004f - in * .003f) * k, o = p + V(g * .062f, .065f, .004f - in * .003f) * k;
            s.m.quad(a, b, o, t, in ? V(.45f, .28f, .25f) : s.B, V(0, 0, -1));
        }
        if (s.lod) orb(s.m, p + V(g * .022f, .012f, -.044f) * k, .0065f * k, 5, 4, [&](vec3) { return V(.02f, .02f, .02f); });
    }
}
static void bat(const Sea& s) {
    const vec3 A = s.A, B = s.B, C = s.C;
    s.m.glow = s.lit;
    loft(s.m, { { -.16f, 0, .020f, .020f, .020f }, { -.11f, 0, .048f * s.fat, .046f * s.fat, .046f * s.fat }, { .0f, 0, .055f * s.fat, .050f * s.fat, .055f * s.fat }, { .12f, 0, .030f, .030f, .030f }, { .17f, 0, .006f, .006f, .006f } }, s.pick(14, 7, 5), s.pick(14, 6, 4), [&](float, float, vec3 p, vec3) { return A * (.75f + .5f * noise(p * 60.0f + V(50, 50, 50), s.sd)); });
    batHead(s, V(0, .025f, -.185f), 1.1f);
    const float q = s.fins;
    for (int two = 0; two < 2; two++) {
        const float g = two ? 1.0f : -1.0f;
        auto P = [&](float x, float y, float z) { return V(g * x * q, y, z); };
        const vec3 sh = V(g * .045f, .02f, -.09f), el = P(.21f, .055f, .0f), wr = P(.33f, .075f, -.19f), foot = V(g * .025f, 0, .15f);
        const vec3 T[4] = { P(.70f, .02f, -.10f), P(.66f, .0f, .12f), P(.47f, .0f, .21f), P(.26f, .0f, .21f) };
        hose(s.m, { sh, el, wr }, { .013f, .009f, .008f }, s.pick(6, 4, 3), B * 1.2f);
        for (int i = 0; i < 4; i++) {
            const vec3 o = i == 3 ? el : wr;
            hose(s.m, { o, mix(o, T[i], .5f) + UP * .02f, T[i] }, { .006f, .004f, .0015f }, s.pick(5, 3, 3), B * 1.2f, false);
        }
        hose(s.m, { wr, wr + P(.02f, .02f, -.05f) }, { .006f, .001f }, 4, B * 1.2f);
        auto skin = [&](vec3 o, vec3 a, vec3 o2, vec3 b) { // between two fingers, its edge drawn in
            const int nu = s.pick(8, 3, 2), nv = s.pick(8, 3, 2);
            net(s.m, nu, nv, false, UP, [&](float u, float v) {
                const vec3 x = mix(o, a, v), y = mix(o2, b, v), mid = (o + o2) * .5f;
                const float in = sinf(PI * u);
                return mix(x, y, u) + (mid - mix(x, y, .5f)) * (in * .22f * v) + UP * (.020f * in * v + .02f * sinf(PI * v) * (1 - in)); }, [&](float u, float v, vec3, vec3) { return mix(B, C, .5f * v) * (.88f + .12f * sinf(u * PI)); });
        };
        skin(wr, T[0], wr, T[1]);
        skin(wr, T[1], wr, T[2]);
        skin(wr, T[2], el, T[3]);
        skin(el, T[3], sh, foot);
        skin(sh, el, sh, wr);
        hose(s.m, { foot, foot + V(g * .005f, 0, .05f) }, { .006f, .003f }, 4, B);
    }
    s.m.glow = false;
}
static void sleepers(const Sea& s, int many) { // wrapped in their wings, upside down. The roof is at y = 1
    const int n = many + 2;
    Rng r(s.sd, 103);
    for (int i = 0; i < n; i++) {
        const float a = i * GOLD, d = i ? .23f * sqrtf((float)i) : 0, L = i ? r(.60f, .85f) : .90f, yaw = r(-.9f, .9f);
        Mold one;
        one.keep = s.m.keep;
        Sea t = { one, tmin(s.lod, many > 5 ? 1 : 2), s.A, s.B, s.C, s.fat, s.fins, s.marks, s.lit, s.sd + i };
        // built standing on its head's end: y 0 is its feet, then turned over
        for (int two = 0; two < 2; two++) hose(one, { V((two ? 1 : -1) * .020f, 0, 0), V((two ? 1 : -1) * .035f, .14f, 0) }, { .008f, .011f }, t.pick(5, 3, 3), s.B);
        net(
            one, t.pick(26, 9, 6), t.pick(16, 6, 4), true, BODY,
            [&](float u, float v) {
                static const float X[6] = { .02f, .085f, .125f, .135f, .105f, .055f };
                const float w = onLine(std::vector<float>(X, X + 6), v) * s.fat * (1 + .10f * fabsf(sinf(u * PI * 5)));
                return round_(2 * PI * u) * w + UP * (.10f + .66f * v);
            },
            [&](float u, float v, vec3, vec3) { return mix(s.B, s.C, .4f * powf(fabsf(sinf(u * PI * 5)), 3)) * (.85f + .15f * v); });
        batHead(t, V(0, .80f, -.02f), 1.7f);
        upsideDown(one);
        float hi = 0;
        for (const Vtx& x : one.v) hi = tmax(hi, x.p[1]);
        spread(s.m, one, V(cosf(a) * d, 1 - hi * L, sinf(a) * d), yaw, L);
    }
}
static void spider(const Sea& s) {
    const vec3 A = s.A, B = s.B, C = s.C;
    const int n = s.pick(16, 7, 5), k = s.pick(11, 5, 4);
    s.m.glow = s.lit;
    pillow(s.m, V(0, .20f, .17f), V(.115f * s.fat, 0, 0), V(0, .10f * s.fat, 0), V(0, 0, .150f * s.fat), 1, n, k, A);
    for (int i = 0; i < (s.marks > .3f && s.lod ? 4 : 0); i++) pillow(s.m, V(0, .20f + .088f * s.fat - i * i * .006f, .09f + i * .055f), V(.040f - i * .006f, 0, 0), V(0, .016f, 0), V(0, 0, .016f), .7f, 6, 4, C);
    pillow(s.m, V(0, .175f, -.04f), V(.075f, 0, 0), V(0, .055f, 0), V(0, 0, .095f), 1, n, k, B);
    for (int i = 0; i < 4; i++)
        for (int two = 0; two < 2; two++) {
            const float g = two ? 1.0f : -1.0f, a = -.95f + i * .60f;
            const vec3 d = V(g * cosf(a), 0, sinf(a)), p = V(d.x * .06f, .17f, -.04f + d.z * .07f), kn = p + (d * .20f + UP * .20f) * s.fins, an = p + d * (.36f * s.fins) - UP * .04f;
            vec3 ft = p + d * (.46f * s.fins);
            ft.y = 0;
            hose(s.m, { p, mix(p, kn, .5f), kn, mix(kn, an, .5f), an, ft }, { .015f, .017f, .012f, .012f, .008f, .003f }, s.pick(6, 4, 3), (i & 1) ? A : mix(A, B, .5f));
            if (s.lod == 2) // hairs
                for (int j = 0; j < 7; j++) {
                    const vec3 h = mix(kn, an, j / 7.0f);
                    hose(s.m, { h, h + V(d.x * .02f, .025f, (j & 1 ? .02f : -.02f)) }, { .0015f, 0 }, 3, B, false);
                }
        }
    for (int two = 0; two < 2; two++) {
        const float g = two ? 1.0f : -1.0f;
        hose(s.m, { V(g * .025f, .155f, -.12f), V(g * .030f, .12f, -.155f), V(g * .015f, .085f, -.150f) }, { .017f, .014f, .002f }, s.pick(6, 4, 3), B);
        hose(s.m, { V(g * .045f, .165f, -.11f), V(g * .075f, .18f, -.19f), V(g * .060f, .10f, -.24f) }, { .009f, .009f, .006f }, s.pick(5, 3, 3), A);
        for (int i = 0; i < s.pick(3, 1, 0); i++) orb(s.m, V(g * (.013f + i * .018f), .212f - i * .010f, -.118f + i * .014f), .0085f - i * .0015f, 6, 4, [&](vec3) { return V(.02f, .02f, .02f); });
    }
    s.m.glow = false;
}
static void seaLife(const Made& q, Mold& out, bool fine) {
    const float* v = q.v;
    const int what = tmax(0, tmin(SL_N - 1, (int)v[SL_WHAT])), many = (int)v[SL_MANY];
    Mold one, m;
    one.keep = m.keep = out.keep;
    const Sea s = { one, fine ? (many > 4 ? 1 : 2) : many > 3 ? 0 : 1, q.c[0], q.c[1], q.c[2], v[SL_FAT], v[SL_FINS], v[SL_MARKS], v[SL_GLOW] > .5f, q.seed };
    if (what <= SL_LION) fishOf(s, what);
    else if (what <= SL_WHITE) hunter(s, what);
    else if (what == SL_MANTA || what == SL_STING) rayFish(s, what == SL_MANTA);
    else if (what == SL_TURTLE) turtle(s);
    else if (what == SL_WHALE || what == SL_ORCA) whale(s, what == SL_ORCA);
    else if (what == SL_MORAY || what == SL_OLM) eel(s, what == SL_OLM);
    else if (what == SL_HORSE) seahorse(s);
    else if (what == SL_ANGLER) angler(s);
    else if (what == SL_MOON || what == SL_MANE) jelly(s, what == SL_MANE);
    else if (what == SL_SQUID) squid(s);
    else if (what == SL_OCTO) octopus(s);
    else if (what == SL_NAUT) nautilus(s);
    else if (what == SL_CRAB || what == SL_LOBSTER) crabOf(s, what == SL_LOBSTER);
    else if (what == SL_BAT) bat(s);
    else if (what == SL_SLEEPER) sleepers(s, many);
    else spider(s);
    // no two are quite the same: a little longer, a little thinner
    Rng r(q.seed, 100);
    const float lx = q.seed == 7 ? 1 : r(.94f, 1.06f), ly = q.seed == 7 ? 1 : r(.95f, 1.05f);
    for (Vtx& t : one.v) t.p[0] *= lx, t.p[1] *= ly;
    if (many < 2 || what == SL_SLEEPER) {
        putDown(one, out, v[SL_SIZE], q.seed);
        return;
    }
    const bool walks = what == SL_HORSE || what == SL_OCTO || (what >= SL_CRAB && what <= SL_LOBSTER) || what == SL_SPIDER || what == SL_OLM;
    for (int i = 0; i < many; i++) {
        const float a = i * GOLD, d = i ? .85f * sqrtf((float)i) : 0;
        spread(m, one, V(cosf(a) * d * .8f, walks ? 0 : r(-.35f, .35f), sinf(a) * d * 1.2f), r(-.25f, .25f) * (walks ? 9 : 1), r(.75f, 1.05f));
    }
    vec3 lo = V(1e9f, 0, 1e9f), hi = -lo; // its size is that of one of them
    for (const Vtx& t : m.v) lo.x = tmin(lo.x, t.p[0]), hi.x = tmax(hi.x, t.p[0]), lo.z = tmin(lo.z, t.p[2]), hi.z = tmax(hi.z, t.p[2]);
    putDown(m, out, v[SL_SIZE] * tmax(1.0f, tmax(hi.x - lo.x, hi.z - lo.z)), q.seed);
}

// ---- what sank, and what went down to look for it
static const char* const WRECKS[] = { "wooden ship", "rowing boat", "submarine", "airplane", "diving bell", "diving helmet", "little submarine", "treasure chest", "anchor", "amphoras", "black smokers", "sea mine", "oil drums", "cannon", "container", "propeller" };
enum { WR_SHIP, WR_BOAT, WR_SUB, WR_PLANE, WR_BELL, WR_HELMET, WR_MINI, WR_CHEST, WR_ANCHOR, WR_AMPHORA, WR_SMOKER, WR_MINE, WR_DRUMS, WR_CANNON, WR_BOX, WR_PROP };
enum { WK_WHAT, WK_SIZE, WK_MANY, WK_WORN, WK_GROWN, WK_TILT, WK_LIT };
static const Knob WRECK[] = {
    { "what", 0, 15, 1, 0, WRECKS },
    { "size, m", .1f, 90, .05f, 0, 0 },
    { "how many", 1, 12, 1, 0, 0 },
    { "worn", 0, 1, .01f, "looks", 0 },
    { "overgrown", 0, 1, .01f, 0, 0 },
    { "tilted", 0, 1, .01f, 0, 0 },
    { "lit", 0, 1, 1, 0, NOYES },
};
static void overgrow(Mold& m, float how, float k, bool fine, u32 seed) { // little corals and sponges wherever it is open to the light
    if (how < .02f || m.v.empty()) return;
    static const u32 COLORS[6] = { 0xc8604c, 0xd8a040, 0x9858a0, 0x5c9460, 0xd08898, 0x6c9cb4 };
    Rng r(seed, 104);
    const std::vector<Vtx> was = m.v;
    const int n = (int)((fine ? 90 : 26) * how), tris = (int)was.size() / 3;
    for (int i = 0; i < n; i++) {
        vec3 p = V(0, 0, 0), d = UP;
        for (int t = 0; t < 12; t++) { // big sides get more of it than small ones
            const Vtx* q = &was[(size_t)tmin(tris - 1, (int)(r() * tris)) * 3];
            const vec3 a = V(q[0].p[0], q[0].p[1], q[0].p[2]), b = V(q[1].p[0], q[1].p[1], q[1].p[2]), c = V(q[2].p[0], q[2].p[1], q[2].p[2]);
            const float x = r(), y = r() * (1 - x);
            p = a + (b - a) * x + (c - a) * y, d = norm(V(q[0].n[0], q[0].n[1], q[0].n[2]) + V(0, 1e-3f, 0));
            if (d.y > -.1f && len(cross(b - a, c - a)) > r() * k * k * .002f) break;
        }
        const vec3 c = rgbOf(COLORS[(int)(r() * 5.999f)]);
        const float s = k * r(.010f, .026f);
        const int kind = (int)(r() * 2.999f);
        if (!kind) orb(m, p, s, fine ? 7 : 4, fine ? 5 : 3, [&](vec3 q) { return c * (.75f + .25f * q.y); });
        else
            for (int j = 0; j < (fine ? 4 : 2); j++) {
                const vec3 e = p + norm(d + UP * .5f + r.dir() * .6f) * (s * r(1.5f, 2.8f));
                hose(m, { p, e }, { s * (kind == 1 ? .30f : .16f), s * (kind == 1 ? .36f : .08f) }, fine ? 5 : 3, mix(c, V(1, 1, 1), .15f * j), true);
            }
    }
}
static void woodenHull(Mold& m, const Made& q, bool fine, bool boat) { // 1 long, its bow at z = -.5. The planks go first, the frames last
    const float worn = q.v[WK_WORN];
    const vec3 A = q.c[0], B = q.c[1], C = q.c[2];
    const u32 sd = q.seed;
    const int along = fine ? (boat ? 16 : 26) : 10, strakes = fine ? (boat ? 6 : 10) : 5;
    const float W = boat ? .19f : .135f, H = boat ? .15f : .20f;
    auto P = [&](float t, float g, float s) { // t from bow to stern, g from the keel (0) to the rail (1), s the side
        const float fat = powf(sinf(PI * clampf(.02f + t * .80f, 0, 1)), boat ? .75f : .55f), sheer = .055f * (2 * t - 1) * (2 * t - 1) + (boat ? 0 : .085f * smooth(.66f, .72f, t)), rise = (t < .12f ? (1 - t / .12f) * .35f : t > .9f ? (t - .9f) * 2.0f : 0);
        const float k = powf(sinf(PI * .5f * clampf(g * 1.05f, 0, 1)), .62f) * (boat ? 1 : 1 - .12f * smooth(.75f, 1, g));
        return V(s * W * fat * k, rise * H * (1 - g) + g * (H + sheer), -.5f + t + (1 - g) * .06f * (t < .5f ? 1 - t * 2 : 0));
    };
    auto tone = [&](int i, int j, int k) { return mix(A, B, .55f * spot(i / 3, j, k, sd)) * (.80f + .30f * spot(i / 2, j, k + 3, sd)); };
    for (int two = 0; two < 2; two++) {
        const float s = two ? 1.0f : -1.0f;
        for (int j = 0; j < strakes; j++)
            for (int i = 0; i < along; i++) {
                const float hole = noise(V(i * 9.0f / along + two * 20.0f + 30, j * 2.6f / strakes + 30, 30), sd) * .75f + .25f * spot(i, j, two, sd);
                if (hole < worn * .62f) continue;
                const float t0 = i / (float)along, t1 = (i + 1.0f) / along, g0 = j / (float)strakes, g1 = (j + .93f) / strakes;
                const vec3 a = P(t0, g0, s), b = P(t1, g0, s), c = P(t1, g1, s), d = P(t0, g1, s), o = V(s, -.2f, 0);
                m.quad(a, b, c, d, tone(i, j, two), o);
                if (fine) {
                    const vec3 in = V(-s * .005f, .002f, 0);
                    m.quad(a + in, b + in, c + in, d + in, tone(i, j, two) * .55f, -o);
                }
            }
        const int fr = fine ? (boat ? 9 : 17) : 7;
        for (int i = 1; i < fr; i++) { // the frames inside
            std::vector<vec3> l;
            const float t = i / (float)fr, top = spot(i, two, 7, sd) < worn * .5f ? .6f : 1.02f;
            for (int k = 0; k <= 5; k++) l.push_back(P(t, k / 5.0f * top, s * .965f));
            hose(m, l, { boat ? .0055f : .0070f }, fine ? 5 : 3, B * .8f);
        }
        std::vector<vec3> rail;
        for (int i = 0; i <= 12; i++) rail.push_back(P(i / 12.0f, 1, s));
        hose(m, rail, { .0065f }, fine ? 5 : 3, B);
    }
    const vec3 st = P(1, 0, 1);
    for (int j = 0; j < strakes; j++) { // the stern
        const float g0 = j / (float)strakes, g1 = (j + .93f) / strakes;
        m.quad(P(1, g0, -1), P(1, g0, 1), P(1, g1, 1), P(1, g1, -1), tone(j, 5, 5), V(0, 0, 1));
    }
    hose(m, { P(0, 1.06f, 0), P(0, .5f, 0), P(.02f, 0, 0), P(.5f, 0, 0), V(0, st.y, .5f), V(0, H * .9f, .505f) }, { .010f }, fine ? 6 : 4, B * .9f); // stem, keel and stern post
    if (boat) {
        for (int i = 0; i < 3; i++) {
            const float t = .30f + i * .24f;
            const vec3 a = P(t, .72f, -1), b = P(t, .72f, 1);
            if (spot(i, 1, 8, sd) < worn * .4f) continue;
            brick(m, (a + b) * .5f, (b - a) * .5f, UP * .006f, V(0, 0, .030f), tone(i, 2, 9));
        }
        hose(m, { V(.05f, .10f, -.28f), V(-.08f, .155f, .22f) }, { .007f, .006f }, fine ? 6 : 4, C); // an oar somebody left
        brick(m, V(-.092f, .160f, .27f), V(.020f, 0, 0), V(0, .003f, 0), V(-.013f, .006f, .055f), C);
        return;
    }
    for (int i = 0; i < (fine ? 30 : 12); i++) { // what is left of the deck
        const float t = .06f + .90f * i / (fine ? 30 : 12), up = t > .68f ? .98f : .80f, w = .90f / (fine ? 30 : 12);
        if (noise(V(t * 5 + 40, 40, 44), sd) < worn * .55f) continue;
        const vec3 a = P(t, up, -1), b = P(t, up, 1), c = P(t + w * .9f, up, 1), d = P(t + w * .9f, up, -1);
        m.quad(a, b, c, d, tone(i, 3, 11), UP);
    }
    const float broke[3] = { .34f, .55f, .20f };
    for (int i = 0; i < 3; i++) { // masts, broken off
        const float z = -.26f + i * .27f, h = lerpf(.58f, broke[i], worn), lean = (spot(i, 1, 12, sd) - .5f) * .25f * worn;
        const vec3 a = V(0, .05f, z), b = V(lean * h, .05f + h, z + .06f * worn * h);
        hose(m, { a, mix(a, b, .5f), b }, { .012f, .010f, .007f }, fine ? 7 : 4, mix(A, B, .4f));
        if (h > .3f) {
            const vec3 y = mix(a, b, .78f), x = V(.15f, .03f * (i - 1.0f) + lean * .4f, .01f);
            hose(m, { y - x, y, y + x }, { .003f, .006f, .003f }, fine ? 6 : 3, B);
            const int n = fine ? 9 : 4;
            for (int k = 0; k < n; k++) { // rags of its sail
                const float t0 = k / (float)n * 2 - 1, t1 = (k + 1.0f) / n * 2 - 1, L = .17f * (spot(k, i, 13, sd) < worn * .5f ? .15f : .4f + .6f * spot(k, i, 14, sd));
                m.quad(y + x * t0, y + x * t1, y + x * (t1 * .97f) - UP * (L * .9f) + V(0, 0, .02f), y + x * (t0 * .97f) - UP * L + V(0, 0, .02f), C * (.8f + .2f * spot(k, i, 15, sd)), V(0, 0, -1));
            }
        }
        if (fine)
            for (int two = 0; two < 2; two++)
                for (int k = 0; k < 3; k++) hose(m, { P(.24f + i * .27f + k * .02f, 1, two ? 1.0f : -1.0f), mix(a, b, .92f) }, { .0014f }, 3, C * .5f, false);
    }
    hose(m, { P(.02f, .9f, 0), V(0, H + .16f, -.68f) }, { .010f, .005f }, fine ? 6 : 4, mix(A, B, .4f));
    for (int i = 0; i < (fine ? 10 : 4); i++) // gun ports
        for (int two = 0; two < 2; two++) {
            const float t = .24f + .56f * i / (fine ? 10 : 4);
            const vec3 p = P(t, .64f, two ? 1.0f : -1.0f);
            brick(m, p, V(.005f, 0, 0), V(0, .011f, 0), V(0, 0, .011f), V(.03f, .03f, .03f));
        }
}
static void wreck(const Made& q, Mold& out, bool fine) {
    const float* v = q.v;
    const int what = (int)v[WK_WHAT], many = (int)v[WK_MANY];
    const vec3 A = q.c[0], B = q.c[1], C = q.c[2], RUST = V(.42f, .23f, .13f), DK = V(.05f, .05f, .06f);
    const float worn = v[WK_WORN];
    const bool on = v[WK_LIT] > .5f;
    const u32 sd = q.seed;
    Mold m;
    m.keep = out.keep;
    Rng r(sd, 105);
    auto steel = [&](vec3 c, vec3 p, float often) { return mix(c * (.88f + .24f * noise(p * (often * 2.5f) + V(50, 50, 50), sd)), RUST * (.7f + .6f * noise(p * (often * 4) + V(50, 50, 50), sd + 3)), smooth(.72f - .55f * worn, .84f - .50f * worn, patch(p, often, sd + 1))); };
    auto port = [&](vec3 p, vec3 d, float R, vec3 rim, vec3 glass) { // a round window
        const int n = fine ? 18 : 8;
        turned(m, p, d, { { -R * .2f, R * 1.25f, rim }, { R * .15f, R * 1.25f, rim * 1.1f }, { R * .22f, R * 1.05f, rim * 1.1f }, { R * .12f, R * .95f, rim } }, n);
        m.glow = on;
        turned(m, p, d, { { R * .10f, R * .96f, glass }, { R * .20f, R * .5f, mix(glass, V(1, 1, 1), .3f) }, { R * .22f, 0, glass } }, n);
        m.glow = false;
    };
    auto screw = [&](vec3 c, float R, int n, vec3 col) { // a ship's propeller, pushing toward +z
        turned(m, c - V(0, 0, R * .25f), V(0, 0, 1), { { 0, 0, col }, { 0, R * .20f, col }, { R * .35f, R * .19f, col }, { R * .55f, R * .08f, col }, { R * .58f, 0, col } }, fine ? 14 : 6);
        for (int i = 0; i < n; i++) {
            const float a = 2 * PI * i / n + .3f;
            const vec3 d = V(cosf(a), sinf(a), 0), t = V(-sinf(a), cosf(a), 0), z = V(0, 0, 1);
            blade(m, { c + d * (R * .14f) + t * (R * .10f) - z * (R * .12f), c + d * (R * .62f) + t * (R * .34f) - z * (R * .12f), c + d * (R * .98f) + t * (R * .14f) - z * (R * .02f) }, { c + d * (R * .14f) - t * (R * .10f) + z * (R * .12f), c + d * (R * .60f) - t * (R * .26f) + z * (R * .14f), c + d * R - t * (R * .02f) + z * (R * .02f) }, norm(z + t * .4f), { R * .04f, R * .022f, R * .006f }, fine ? 10 : 4, fine ? 9 : 3, [&](float k, float) { return steel(col * (.9f + .15f * k), d * k, 3); });
        }
    };
    auto cone = [&](vec3 a, vec3 b, float r0, float r1, int n, vec3 c) { hose(m, { a, b }, { r0, r1 }, n, c); };
    if (what == WR_SHIP || what == WR_BOAT) {
        woodenHull(m, q, fine, what == WR_BOAT);
        tilt(m, v[WK_TILT] * .65f, -v[WK_TILT] * .10f);
    } else if (what == WR_SUB || what == WR_MINI) {
        const bool mini = what == WR_MINI;
        const float R = mini ? .20f : .052f;
        const std::vector<Slice> h = mini ? std::vector<Slice>{ { -.40f, .24f, .02f, .02f, .02f }, { -.36f, .24f, .12f, .12f, .12f }, { -.22f, .24f, R, R, R }, { .10f, .24f, R, R, R }, { .30f, .25f, .10f, .10f, .11f }, { .38f, .26f, .03f, .03f, .03f } } : std::vector<Slice>{ { -.5f, 0, .004f, .010f, .010f }, { -.47f, 0, .016f, .028f, .026f }, { -.36f, 0, .040f, .042f, .044f }, { -.10f, 0, R, .046f, .052f }, { .16f, 0, .046f, .042f, .048f }, { .36f, 0, .022f, .024f, .026f }, { .46f, 0, .005f, .008f, .008f } };
        loft(m, h, fine ? 26 : 10, fine ? 54 : 12, [&](float z, float up, vec3 p, vec3) {
            vec3 c = up < (mini ? -.45f : -.15f) ? B : A;
            if (mini && fabsf(up + .1f) < .09f) c = C;
            if (fine) c = c * (1 - .18f * smooth(.004f, .001f, fabsf(fmodf(z + .5f, mini ? .16f : .06f) - .03f)));
            return steel(c, p, mini ? 5.0f : 9.0f); });
        if (!mini) {
            brick(m, V(0, .048f, -.02f), V(.020f, 0, 0), V(0, .004f, 0), V(0, 0, .36f), A * .8f); // its deck
            loft(m, { { -.085f, .085f, .006f, .042f, .045f }, { -.06f, .085f, .021f, .044f, .045f }, { .01f, .085f, .021f, .042f, .045f }, { .06f, .080f, .006f, .024f, .040f } }, fine ? 18 : 8, fine ? 12 : 5, [&](float, float, vec3 p, vec3) { return steel(A, p, 12); }, .5f); // its tower
            cone(V(0, .12f, -.02f), V(0, .20f, -.02f), .0035f, .003f, fine ? 7 : 4, A * .7f);
            cone(V(0, .12f, .0f), V(0, .178f, .0f), .0030f, .0025f, fine ? 7 : 4, A * .7f);
            for (int i = 0; i < 7; i++) cone(V(-.02f, .13f + .012f * (i % 2), -.05f + i * .016f), V(.02f, .13f + .012f * (i % 2), -.05f + i * .016f), .0012f, .0012f, 3, A * .6f);
            cone(V(0, .058f, -.19f), V(0, .070f, -.29f), .006f, .0045f, fine ? 7 : 4, A * .7f); // its gun
            brick(m, V(0, .058f, -.18f), V(.012f, 0, 0), V(0, .012f, 0), V(0, 0, .014f), A * .75f);
            hose(m, { V(0, .125f, -.06f), V(0, .085f, -.28f), V(0, .022f, -.485f) }, { .0009f }, 3, DK, false);
        } else {
            turned(m, V(0, .43f, -.06f), UP, { { -.03f, .10f, A }, { .05f, .10f, A }, { .07f, .085f, C }, { .085f, .085f, C }, { .085f, 0, C } }, fine ? 18 : 8);
            port(V(0, .25f, -.375f), V(0, 0, -1), .105f, C, V(.55f, .85f, .95f));
            for (int two = 0; two < 2; two++) {
                const float g = two ? 1.0f : -1.0f;
                for (int i = 0; i < 2; i++) port(V(g * R, .27f, -.12f + i * .18f), V(g, 0, 0), .040f, C, V(.55f, .85f, .95f));
                hose(m, { V(g * .15f, .055f, -.28f), V(g * .16f, .04f, .0f), V(g * .15f, .055f, .26f) }, { .022f }, fine ? 8 : 4, B * .8f); // what it stands on
                for (int i = 0; i < 2; i++) cone(V(g * .15f, .05f, -.16f + i * .28f), V(g * .10f, .13f, -.16f + i * .28f), .012f, .012f, 5, B * .8f);
                turned(m, V(g * .15f, .13f, -.33f), V(0, 0, -1), { { 0, .02f, DK }, { .03f, .038f, C }, { .05f, .038f, C } }, fine ? 12 : 6);
                m.glow = on;
                turned(m, V(g * .15f, .13f, -.365f), V(0, 0, -1), { { 0, .036f, V(1, .97f, .8f) }, { .008f, 0, V(1, 1, .9f) } }, fine ? 12 : 6);
                m.glow = false;
                hose(m, { V(g * .09f, .12f, -.33f), V(g * .10f, .07f, -.42f), V(g * .06f, .09f, -.49f) }, { .012f, .010f, .008f }, fine ? 6 : 4, DK * 4); // arms
                for (int i = 0; i < 2; i++) cone(V(g * .06f, .09f, -.49f), V(g * .06f + (i ? .02f : -.02f), .075f, -.525f), .007f, .003f, 4, C);
            }
        }
        const float z = mini ? .36f : .43f, y = mini ? .26f : 0, f = mini ? .15f : .062f;
        for (int i = 0; i < 4; i++) {
            const float a = i * PI / 2;
            const vec3 d = V(cosf(a), sinf(a), 0), o = V(0, y, 0);
            blade(m, { o + d * (f * .12f) + V(0, 0, z - f * .9f), o + d * f + V(0, 0, z - f * .5f) }, { o + d * (f * .12f) + V(0, 0, z), o + d * f + V(0, 0, z + f * .05f) }, V(-d.y, d.x, 0), { f * .08f, f * .04f }, fine ? 8 : 4, 2, [&](float, float) { return mini ? C : A * .9f; });
        }
        if (mini) ringAt(m, V(0, y, z + .04f), V(1, 0, 0), UP, .15f, .012f, fine ? 28 : 10, fine ? 6 : 3, C);
        screw(V(0, y, z + (mini ? .05f : .035f)), mini ? .115f : .036f, 4, V(.62f, .48f, .24f));
        tilt(m, v[WK_TILT] * .35f, -v[WK_TILT] * .12f);
    } else if (what == WR_PLANE) {
        const std::vector<Slice> h = { { -.40f, .10f, .030f, .034f, .034f }, { -.36f, .10f, .046f, .050f, .050f }, { -.20f, .10f, .048f, .056f, .052f }, { .0f, .10f, .046f, .052f, .050f }, { .25f, .11f, .026f, .032f, .030f }, { .44f, .125f, .006f, .012f, .010f } };
        loft(m, h, fine ? 22 : 9, fine ? 46 : 11, [&](float z, float up, vec3 p, vec3) {
            vec3 c = up < -.35f ? B : A;
            if (z > -.27f && z < -.15f && up > .55f) return V(.10f, .14f, .16f);
            if (fabsf(z - .16f) < .018f) c = C;
            return steel(c, p, 6); });
        auto skin = [&](float t, float f) { return steel(t > .62f && t < .72f ? C : A, V(t * .5f, 0, f * .1f), 7) * (fine ? .92f + .08f * sinf(t * 60) : 1); };
        for (int two = 0; two < 2; two++) {
            const float g = two ? 1.0f : -1.0f, L = two && worn > .35f ? .55f : 1; // one wing is broken off
            const vec3 a = V(g * .03f, .075f, -.20f), b = V(g * .53f * L, .075f + .045f * L, -.20f + .055f * L);
            blade(m, { a, mix(a, b, .5f), b }, { a + V(0, 0, .175f), mix(a, b, .5f) + V(0, 0, .175f - .035f * L), b + V(0, 0, .175f - .095f * L) }, UP, { .016f, .012f, L < 1 ? .008f : .003f }, fine ? 14 : 6, fine ? 16 : 5, skin);
            const vec3 e = V(g * .19f, .088f, -.25f); // an engine on each
            turned(m, e, V(0, 0, 1), { { -.045f, .014f, DK }, { -.035f, .036f, C }, { .0f, .040f, A }, { .10f, .026f, A }, { .16f, 0, A } }, fine ? 16 : 7);
            for (int i = 0; i < 3; i++) {
                const float w = i * 2.0944f + .4f + two, l = i == 1 && worn > .3f ? .05f : .10f;
                const vec3 d = V(cosf(w), sinf(w), 0);
                hose(m, { e + V(0, 0, -.050f), e + V(0, 0, -.052f) + d * (l * .5f), e + V(0, 0, -.05f + (l < .06f ? .02f : 0)) + d * l }, { .006f, .009f, .004f }, fine ? 6 : 3, DK * 3);
            }
            blade(m, { V(0, .13f, .34f), V(g * .17f, .135f, .375f) }, { V(0, .13f, .45f), V(g * .165f, .135f, .435f) }, UP, { .008f, .003f }, fine ? 10 : 5, fine ? 6 : 2, skin);
        }
        blade(m, { V(0, .13f, .32f), V(0, .27f, .41f) }, { V(0, .12f, .46f), V(0, .265f, .47f) }, V(1, 0, 0), { .008f, .003f }, fine ? 10 : 5, fine ? 6 : 2, skin);
        tilt(m, v[WK_TILT] * .30f, v[WK_TILT] * .16f);
    } else if (what == WR_BELL) {
        turned(m, V(0, .16f, 0), UP, { { 0, .28f, A }, { .02f, .31f, C }, { .05f, .31f, C }, { .07f, .29f, A }, { .40f, .26f, A }, { .42f, .275f, C }, { .46f, .275f, C }, { .48f, .25f, A }, { .56f, .20f, A }, { .61f, .10f, A }, { .625f, 0, A } }, fine ? 32 : 12);
        turned(m, V(0, .17f, 0), UP, { { 0, .28f, DK }, { .10f, 0, DK } }, fine ? 24 : 10);
        ringAt(m, V(0, .83f, 0), V(1, 0, 0), UP, .045f, .012f, fine ? 20 : 8, fine ? 6 : 3, B);
        hose(m, { V(0, .87f, 0), V(.01f, 1.2f, 0) }, { .008f }, 5, B);
        hose(m, curve({ V(.10f, .77f, .05f), V(.14f, .95f, .06f), V(.06f, 1.08f, .03f), V(.03f, 1.2f, 0) }, 3), { .010f }, fine ? 6 : 3, DK * 3);
        for (int i = 0; i < 4; i++) port(round_(i * PI / 2 - PI / 2) * .275f + UP * .38f, round_(i * PI / 2 - PI / 2), .060f, C, V(.60f, .88f, .95f));
        for (int i = 0; i < 4; i++) {
            const vec3 d = round_(i * PI / 2 + PI / 4);
            cone(d * .27f + UP * .18f, d * .34f + UP * .03f, .012f, .012f, 5, B);
        }
        ringAt(m, V(0, .03f, 0), V(1, 0, 0), V(0, 0, 1), .34f, .020f, fine ? 32 : 12, fine ? 6 : 4, B);
        for (int i = 0; i < (fine ? 24 : 0); i++) orb(m, round_(i * PI / 12) * .312f + UP * .195f, .008f, 5, 4, [&](vec3) { return C * 1.1f; });
    } else if (what == WR_HELMET) {
        turned(m, V(0, 0, 0), UP, { { 0, .37f, A }, { .02f, .38f, A * 1.1f }, { .06f, .34f, A }, { .13f, .25f, A }, { .17f, .235f, B }, { .22f, .235f, B }, { .23f, .21f, B } }, fine ? 32 : 12);
        orb(m, V(0, .45f, 0), .27f, fine ? 32 : 12, fine ? 20 : 8, [&](vec3 d) { return steel(A * (.9f + .15f * d.y), d, 2.2f); });
        auto window = [&](vec3 d, float R) {
            const vec3 p = V(0, .45f, 0) + d * .262f, x = norm(cross(d, UP)), y = cross(x, d);
            port(p, d, R, B, V(.10f, .16f, .18f));
            for (int i = 0; i < (fine && R > .08f ? 3 : 0); i++) {
                const float o = (i - 1) * R * .55f, h = sqrtf(tmax(0.0f, R * R * 1.2f - o * o));
                cone(p + d * (R * .42f) + x * o - y * h, p + d * (R * .42f) + x * o + y * h, .006f, .006f, 5, B);
            }
        };
        window(V(0, 0, -1), .115f);
        window(V(.94f, .05f, -.33f), .075f);
        window(V(-.94f, .05f, -.33f), .075f);
        window(norm(V(0, .85f, -.55f)), .060f);
        for (int i = 0; i < 12; i++) {
            const float a = i * PI / 6 + PI / 12;
            turned(m, round_(a) * .315f + UP * .075f, UP, { { 0, .020f, B }, { .035f, .020f, B * 1.15f }, { .035f, 0, B * 1.15f } }, 6);
        }
        hose(m, curve({ V(.10f, .48f, .24f), V(.13f, .50f, .34f), V(.24f, .30f, .42f), V(.40f, .04f, .36f), V(.55f, .02f, .15f) }, 4), { .026f }, fine ? 8 : 4, C);
        cone(V(-.12f, .48f, .24f), V(-.13f, .49f, .32f), .030f, .024f, fine ? 9 : 5, B);
    } else if (what == WR_CHEST) {
        const float w = .5f, d = .30f, h = .30f, open = 1.9f;
        auto wood = [&](int i) { return A * (.8f + .3f * spot(i, 1, 1, sd)); };
        for (int i = 0; i < 4; i++) { // planks
            const float y = (i + .5f) * h / 4;
            for (int g = 0; g < 2; g++) {
                brick(m, V(0, y, g ? d : -d), V(w, 0, 0), V(0, h / 8 - .003f, 0), V(0, 0, .018f), wood(i + g * 4));
                brick(m, V(g ? w : -w, y, 0), V(.018f, 0, 0), V(0, h / 8 - .003f, 0), V(0, 0, d), wood(i + g * 4 + 9));
            }
        }
        brick(m, V(0, .01f, 0), V(w, 0, 0), V(0, .012f, 0), V(0, 0, d), A * .6f);
        auto L = [&](float x, float a, float k) { // on the lid, open on its hinge at the back
            const vec3 q2 = V(x, sinf(a) * .20f * k, -cosf(a) * d * k); // round about its middle, closed
            const float y = q2.y, z = q2.z - d;
            return V(x, h + y * cosf(open) - z * sinf(open), d + z * cosf(open) + y * sinf(open));
        };
        const int n = fine ? 10 : 5;
        for (int i = 0; i < n; i++) {
            const float a = PI * i / n, b = PI * (i + 1) / n, c = (a + b) * .5f;
            const vec3 out_ = norm(L(0, c, 1.1f) - L(0, c, 1));
            m.quad(L(-w, a, 1.06f), L(w, a, 1.06f), L(w, b, 1.06f), L(-w, b, 1.06f), wood(i + 20), out_);
            m.quad(L(-w, a, .95f), L(w, a, .95f), L(w, b, .95f), L(-w, b, .95f), wood(i + 20) * .55f, -out_);
            for (int g = 0; g < 2; g++) m.tri(L(g ? w : -w, a, 1.06f), L(g ? w : -w, b, 1.06f), L(g ? w : -w, 0, 0), A * .8f, V(g ? 1.0f : -1.0f, 0, 0));
            for (int s = 0; s < 3; s++) m.quad(L((s - 1) * .40f - .035f, a, 1.10f), L((s - 1) * .40f + .035f, a, 1.10f), L((s - 1) * .40f + .035f, b, 1.10f), L((s - 1) * .40f - .035f, b, 1.10f), B, out_);
        }
        for (int s = 0; s < 3; s++)
            for (int g = 0; g < 2; g++) brick(m, V((s - 1) * .40f, h * .5f, (g ? 1 : -1) * (d + .02f)), V(.035f, 0, 0), V(0, h * .5f, 0), V(0, 0, .006f), B);
        brick(m, V(0, h - .06f, -d - .032f), V(.05f, 0, 0), V(0, .055f, 0), V(0, 0, .010f), C);
        // the gold: a heap, and coins on it
        auto H = [&](float x, float z) { return h * .72f + .15f * (1 - x * x) * (1 - z * z) + .02f * bumpy(V(x * 3, 0, z * 3), 1, sd); };
        m.glow = on;
        net(m, fine ? 14 : 6, fine ? 10 : 4, false, UP, [&](float a, float b) { return V((a * 2 - 1) * (w - .02f), H(a * 2 - 1, b * 2 - 1), (b * 2 - 1) * (d - .02f)); }, [&](float a, float b, vec3, vec3) { return C * (.70f + .3f * spot((int)(a * 14), (int)(b * 10), 2, sd)); });
        for (int i = 0; i < (fine ? 40 + many * 8 : 14); i++) {
            const bool spilt = i % 5 == 4;
            const float x = r(-.92f, .92f), z = r(-.9f, .9f);
            const vec3 p = spilt ? V(x * .6f, .010f, -d - r(.07f, .30f)) : V(x * w, H(x, z) + .008f, z * d * .9f);
            turned(m, p, norm(UP + r.dir() * (spilt ? .12f : .7f)), { { -.006f, .036f, C * .8f }, { .006f, .036f, C * r(.95f, 1.15f) }, { .006f, 0, C } }, fine ? 9 : 5);
        }
        static const u32 GEM[3] = { 0xd02840, 0x28a060, 0x3860d0 };
        for (int i = 0; i < (fine ? 9 : 4); i++) {
            const float x = r(-.8f, .8f), z = r(-.8f, .8f);
            shard(m, V(x * w, H(x, z), z * d * .9f), norm(UP + r.dir() * .6f), .06f, .026f, rgbOf(GEM[i % 3]) * .8f, rgbOf(GEM[i % 3]), r(0, 3));
        }
        m.glow = false;
    } else if (what == WR_ANCHOR) {
        const int n = fine ? 9 : 5;
        auto iron = [&](float, float, vec3 p, vec3) { return steel(A, p, 6); };
        worm(m, { V(0, .06f, 0), V(0, .5f, 0), V(0, .90f, 0) }, { .042f, .034f, .028f }, n, fine ? 14 : 4, iron);
        worm(m, { V(-.36f, .30f, 0), V(-.27f, .13f, 0), V(0, .04f, 0), V(.27f, .13f, 0), V(.36f, .30f, 0) }, { .018f, .034f, .044f, .034f, .018f }, n, fine ? 26 : 8, iron);
        for (int two = 0; two < 2; two++) {
            const float g = two ? 1.0f : -1.0f;
            m.tri(V(g * .40f, .36f, 0), V(g * .22f, .25f, -.085f), V(g * .22f, .25f, .085f), A, V(-g, 1, 0));
            m.tri(V(g * .40f, .36f, 0), V(g * .30f, .16f, 0), V(g * .22f, .25f, -.085f), A * .8f, V(g, -.5f, -1));
            m.tri(V(g * .40f, .36f, 0), V(g * .30f, .16f, 0), V(g * .22f, .25f, .085f), A * .8f, V(g, -.5f, 1));
        }
        worm(m, { V(0, .80f, -.30f), V(0, .82f, 0), V(0, .80f, .30f) }, { .026f, .040f, .026f }, n, fine ? 8 : 3, [&](float t, float, vec3, vec3) { return B * (.8f + .2f * sinf(t * 40)); });
        ringAt(m, V(0, .965f, 0), V(1, 0, 0), UP, .062f, .014f, fine ? 22 : 9, fine ? 7 : 4, A);
        if (v[WK_TILT] > .02f) tilt(m, 0, v[WK_TILT] * 1.2f);
        std::vector<vec3> l = curve({ V(.02f, .92f * cosf(v[WK_TILT] * 1.2f), .95f * sinf(v[WK_TILT] * 1.2f)), V(.10f, .50f, .95f * sinf(v[WK_TILT] * 1.2f) + .10f), V(.24f, .035f, .55f), V(.55f, .03f, .62f), V(.80f, .03f, .35f) }, fine ? 7 : 4); // its chain
        for (size_t i = 0; i + 1 < l.size(); i++) {
            const vec3 d = l[i + 1] - l[i], s = norm(cross(d, UP) + V(1e-4f, 0, 0)), u = i & 1 ? s : norm(cross(s, d));
            std::vector<vec3> k;
            for (int j = 0; j <= (fine ? 10 : 5); j++) {
                const float a = 2 * PI * j / (fine ? 10 : 5);
                k.push_back((l[i] + l[i + 1]) * .5f + d * (cosf(a) * .68f) + u * (sinf(a) * .030f));
            }
            hose(m, k, { .0095f }, fine ? 5 : 3, A * .9f, false);
        }
    } else if (what == WR_AMPHORA) {
        for (int i = 0; i < many; i++) {
            const float a = i * GOLD + sd, d = i ? .42f * sqrtf((float)i) : 0, k = r(.8f, 1.05f);
            const bool lies = i % 3 != 0, cut = spot(i, 1, 1, sd) < worn * .5f;
            Mold one;
            one.keep = m.keep;
            const vec3 c = mix(A, B, r(0, .6f));
            const int n = fine ? tmax(12, 26 - many) : 7;
            const int rows = fine ? 22 : 8;
            static const float X[10] = { .015f, .045f, .12f, .19f, .215f, .19f, .085f, .062f, .062f, .080f };
            net(
                one, n, rows, true, BODY,
                [&](float u, float t) {
                    const float f = (cut ? .62f + .10f * noise(round_(2 * PI * u) * 2 + V(50, 50, 50), sd + i) : 1) * t;
                    return round_(2 * PI * u) * onLine(std::vector<float>(X, X + 10), f) + UP * f;
                },
                [&](float, float t, vec3 p, vec3) { return (fabsf(t - .55f) < .02f || fabsf(t - .61f) < .012f ? C : c) * (.85f + .3f * noise(p * 9.0f + V(50, 50, 50), sd + i)); });
            if (!cut) {
                turned(one, V(0, .985f, 0), UP, { { 0, .075f, c }, { .015f, .090f, c }, { .03f, .085f, c }, { .03f, .055f, DK }, { -.10f, .05f, DK }, { -.10f, 0, DK } }, n);
                for (int two = 0; two < 2; two++) worm(one, { V((two ? 1 : -1) * .06f, .94f, 0), V((two ? 1 : -1) * .17f, .95f, 0), V((two ? 1 : -1) * .185f, .80f, 0), V((two ? 1 : -1) * .15f, .68f, 0) }, { .020f }, fine ? 6 : 3, fine ? 9 : 4, c);
            }
            tilt(one, 0, lies ? 1.42f : r(-.2f, .2f));
            float lo = 1e9f;
            for (const Vtx& t : one.v) lo = tmin(lo, t.p[1]);
            spread(m, one, V(cosf(a) * d, -lo * k, sinf(a) * d), r(0, 6.28f), k);
        }
    } else if (what == WR_SMOKER) { // chimneys of hot water at the bottom of the sea
        const int n = tmin(many, 7);
        for (int i = 0; i < n; i++) {
            const float a = i * GOLD + sd, d = i ? .17f * sqrtf((float)i) : 0, H = i ? r(.30f, .70f) : .92f, R = .062f * (i ? r(.6f, 1) : 1);
            const vec3 c = V(cosf(a) * d, 0, sinf(a) * d);
            net(
                m, fine ? 24 : 9, fine ? 34 : 9, true, BODY,
                [&](float u, float t) {
                    const vec3 e = round_(2 * PI * u);
                    const float f = tmin(1.0f, t * 1.12f), k = t > .9f ? 1 - (t - .9f) * 6 : 1;
                    return c + e * (R * k * (1 + 1.9f * powf(1 - f, 3)) * (1 + 1.3f * bumpy(e * .8f + UP * (f * H * 11 + i * 9), 1.4f, sd + i))) + UP * (t > .9f ? H - (t - .9f) * .3f : f * H) + V(.04f * sinf(f * 4 + i), 0, .03f * sinf(f * 5 + i * 2));
                },
                [&](float, float t, vec3 p, vec3) { return t > .9f ? mix(C, DK, .3f) : mix(mix(A, B, patch(p, 14, sd + 2)), C, .55f * smooth(.70f, .9f, t) * patch(p, 20, sd + 5)); });
            const vec3 top = c + UP * H + V(.04f * sinf(4.0f + i), 0, .03f * sinf(5.0f + i * 2));
            m.glow = on;
            orb(m, top - UP * .012f, R * .5f, fine ? 8 : 5, fine ? 5 : 3, [&](vec3) { return C; });
            m.glow = false;
            for (int k = 0; k < (fine ? 9 : 3); k++) { // its smoke, in puffs
                const float t = k / (fine ? 9.0f : 3.0f), s = R * (.5f + 1.9f * t);
                pillow(m, top + UP * (.02f + t * .40f) + V(sinf(k * 1.9f + i) * .03f * (t + .3f), 0, cosf(k * 2.3f + i) * .03f * (t + .3f)), V(s, 0, 0), V(0, s * 1.05f, 0), V(0, 0, s), 1, fine ? 9 : 5, fine ? 6 : 4, mix(DK * 2.2f, V(.34f, .35f, .37f), t));
            }
        }
        plate(m, .36f, .09f, fine ? 30 : 10, sd, A, B);
        for (int i = 0; i < (fine ? 34 : 9); i++) { // worms in white tubes with red heads
            const float a = r(0, 6.28f), d = r(.20f, .32f);
            const vec3 p = V(cosf(a) * d, .02f, sinf(a) * d), e = p + V(r(-.05f, .05f), r(.08f, .19f), r(-.05f, .05f));
            hose(m, { p, mix(p, e, .5f) + V(r(-.01f, .01f), 0, r(-.01f, .01f)), e }, { .008f }, fine ? 5 : 3, V(.88f, .86f, .80f), false);
            hose(m, { e, e + UP * .032f }, { .009f, .004f }, fine ? 5 : 3, V(.80f, .12f, .10f));
        }
    } else if (what == WR_MINE) {
        const vec3 c = V(0, .72f, 0);
        orb(m, c, .24f, fine ? 30 : 12, fine ? 20 : 8, [&](vec3 d) { return steel(fabsf(d.y) < .05f ? A * .6f : A, d, 2.4f); });
        for (int i = 0; i < 13; i++) {
            const float y = 1 - 1.75f * (i + .5f) / 13, a = i * GOLD, e = sqrtf(1 - y * y);
            const vec3 d = V(cosf(a) * e, y, sinf(a) * e);
            cone(c + d * .23f, c + d * .295f, .026f, .020f, fine ? 9 : 5, B);
            m.glow = on;
            orb(m, c + d * .298f, .020f, fine ? 8 : 5, fine ? 5 : 3, [&](vec3) { return C; });
            m.glow = false;
        }
        for (int i = 0; i < 9; i++) ringAt(m, V(0, .45f - i * .048f, 0), i & 1 ? V(1, 0, 0) : V(0, 0, 1), UP, .030f, .008f, fine ? 12 : 6, fine ? 5 : 3, B);
        brick(m, V(0, .035f, 0), V(.13f, 0, 0), V(0, .035f, 0), V(0, 0, .13f), B * .8f);
    } else if (what == WR_DRUMS) {
        for (int i = 0; i < many; i++) {
            const float a = i * GOLD + sd, d = i ? .60f * sqrtf((float)i) : 0;
            const bool lies = i % 3 == 1;
            const vec3 c = i % 4 == 2 ? C : i % 2 ? B : A;
            Mold one;
            one.keep = m.keep;
            const int n = fine ? tmax(12, 26 - many) : 8;
            net(
                one, n, fine ? 20 : 5, true, BODY,
                [&](float u, float t) {
                    const float R = .29f * (1 + (fine ? .035f * (powf(fabsf(sinf(t * PI * 3)), 24) + (t < .02f || t > .98f ? 1.0f : 0)) : 0)) - .05f * worn * smooth(.5f, .75f, noise(round_(2 * PI * u) * 1.5f + V(50, 50 + t * 3, 50), sd + i));
                    return round_(2 * PI * u) * R + UP * (t * .88f);
                },
                [&](float, float t, vec3 p, vec3) { return steel(t > .42f && t < .58f && i % 2 == 0 ? mix(c, V(.9f, .9f, .85f), .6f) : c, p + V(i * 3.0f, 0, 0), 3.2f); });
            for (int g = 0; g < 2; g++) turned(one, V(0, g ? .86f : .02f, 0), g ? UP : -UP, { { 0, .285f, c * .8f }, { .001f, 0, c * .8f } }, n);
            turned(one, V(.16f, .86f, 0), UP, { { 0, .04f, DK * 3 }, { .02f, .04f, DK * 4 }, { .02f, 0, DK * 4 } }, fine ? 8 : 5);
            tilt(one, 0, lies ? PI / 2 : r(-.10f, .10f) * worn);
            float lo = 1e9f;
            for (const Vtx& t : one.v) lo = tmin(lo, t.p[1]);
            spread(m, one, V(cosf(a) * d, -lo, sinf(a) * d), r(0, 6.28f), 1);
        }
    } else if (what == WR_CANNON) {
        const vec3 d = norm(V(0, .10f + .2f * v[WK_TILT], -1)), o = V(0, .33f, .42f);
        turned(m, o, d, { { -.10f, 0, A }, { -.09f, .035f, A }, { -.05f, .040f, A }, { -.035f, .025f, A }, { -.01f, .055f, A }, { .0f, .098f, A * 1.1f }, { .035f, .102f, A }, { .045f, .092f, A }, { .32f, .080f, A }, { .33f, .090f, A * 1.1f }, { .36f, .090f, A }, { .37f, .074f, A }, { .82f, .056f, A }, { .84f, .066f, A * 1.1f }, { .88f, .074f, A }, { .92f, .062f, A * 1.1f }, { .92f, .036f, DK }, { .70f, .034f, DK }, { .70f, 0, DK } }, fine ? 24 : 9);
        cone(o + d * .40f - V(.16f, 0, 0), o + d * .40f + V(.16f, 0, 0), .030f, .030f, fine ? 9 : 5, A);
        for (int two = 0; two < 2; two++) {
            const float g = two ? 1.0f : -1.0f;
            for (int i = 0; i < 4; i++) brick(m, V(g * .12f, .12f + i * .062f, .30f - i * .075f + .02f), V(.022f, 0, 0), V(0, .031f, 0), V(0, 0, .30f - i * .062f), B * (.85f + .06f * i)); // steps, as they were built
            for (int k = 0; k < 2; k++) turned(m, V(g * .150f, .075f, .10f + k * .36f), V(g, 0, 0), { { 0, .075f, B }, { .045f, .075f, B * .8f }, { .045f, .02f, A }, { .06f, .02f, A }, { .06f, 0, A } }, fine ? 16 : 7);
        }
        for (int k = 0; k < 2; k++) cone(V(-.16f, .075f, .10f + k * .36f), V(.16f, .075f, .10f + k * .36f), .022f, .022f, fine ? 7 : 4, B * .7f);
        for (int i = 0; i < tmin(many, 10); i++) { // its shot, in a heap
            const float s = .052f;
            const vec3 p = i < 6 ? V(.36f + (i % 3) * s * 2, s, -.05f + (i / 3) * s * 2) : i < 8 ? V(.36f + s + (i - 6) * s * 2, s * 2.45f, -.05f + s) : V(.36f + s * 2 + (i - 8) * s * 4.2f, s * (i == 8 ? 3.9f : 1), -.05f + s);
            orb(m, p, s, fine ? 14 : 6, fine ? 9 : 4, [&](vec3 k) { return steel(A * .8f, k + p, 4); });
        }
    } else if (what == WR_BOX) {
        for (int i = 0; i < tmin(many, 4); i++) {
            const vec3 c = i == 1 ? B : i == 2 ? C : A;
            Mold one;
            one.keep = m.keep;
            const float w = .20f, h = .215f, l = .5f;
            const int n = fine ? 22 : 8;
            auto side = [&](vec3 o, vec3 x, vec3 y, vec3 nn, int k) { // corrugated
                net(one, k * 2, fine ? 5 : 2, false, nn, [&](float a, float b) { return o + x * a + y * b - nn * ((int)(a * k * 2 + .5f) & 1 ? .010f : 0); }, [&](float, float, vec3 p, vec3) { return steel(c, p + V(i * 2.0f, 0, 0), 5); });
            };
            side(V(-w, 0, -l), V(0, 0, 2 * l), V(0, 2 * h, 0), V(-1, 0, 0), n);
            side(V(w, 0, -l), V(0, 0, 2 * l), V(0, 2 * h, 0), V(1, 0, 0), n);
            side(V(-w, 2 * h, -l), V(0, 0, 2 * l), V(2 * w, 0, 0), UP, n);
            side(V(-w, 0, l), V(2 * w, 0, 0), V(0, 2 * h, 0), V(0, 0, 1), fine ? 8 : 4);
            one.quad(V(-w, .01f, -l), V(w, .01f, -l), V(w, .01f, l), V(-w, .01f, l), c * .4f, UP);
            for (int k = 0; k < 8; k++) brick(one, V(k & 1 ? w : -w, k & 2 ? h * 2 : 0, k & 4 ? l : -l), V(.018f, 0, 0), V(0, .018f, 0), V(0, 0, .024f), c * .6f);
            for (int k = 0; k < 4; k++) {
                brick(one, V(k & 1 ? w : -w, h, k & 2 ? l : -l), V(.012f, 0, 0), V(0, h, 0), V(0, 0, .014f), c * .75f);
                brick(one, V(k & 1 ? w : -w, k & 2 ? h * 2 : 0, 0), V(.012f, 0, 0), V(0, .014f, 0), V(0, 0, l), c * .75f);
            }
            for (int two = 0; two < 2; two++) { // its doors: one shut, one swung open
                const float g = two ? 1.0f : -1.0f, a = two ? 1.9f * tmin(1.0f, worn * 1.6f) : 0;
                const vec3 hinge = V(g * w, h, -l), x = V(-g * cosf(a), 0, -sinf(a)), z = norm(cross(x, UP));
                brick(one, hinge + x * (w * .5f), x * (w * .49f), UP * (h * .97f), z * .008f, steel(c, hinge, 4));
                for (int k = 0; k < 2; k++) hose(one, { hinge + x * (w * (.35f + k * .4f)) - UP * (h * .95f) - z * (.014f * (z.z > 0 ? 1 : -1)), hinge + x * (w * (.35f + k * .4f)) + UP * (h * .95f) - z * (.014f * (z.z > 0 ? 1 : -1)) }, { .006f }, 4, V(.6f, .6f, .6f));
            }
            spread(m, one, i == 0 ? V(0, 0, 0) : i == 1 ? V(.52f, 0, .15f) : i == 2 ? V(.10f, .44f, .06f) : V(-.56f, 0, -.2f), i == 0 ? 0 : (i == 2 ? .25f : r(-.5f, .5f)), 1);
        }
        tilt(m, v[WK_TILT] * .25f, v[WK_TILT] * .10f);
    } else {
        screw(V(0, .5f, 0), .5f, tmax(3, tmin(6, many)), A);
        cone(V(0, .5f, -.10f), V(0, .5f, -.62f), .060f, .060f, fine ? 14 : 6, B);
        if (v[WK_TILT] > .02f) tilt(m, 0, -v[WK_TILT] * .9f);
    }
    float hi = 0, wide = 0;
    for (const Vtx& t : m.v) hi = tmax(hi, fabsf(t.p[1])), wide = tmax(wide, tmax(fabsf(t.p[0]), fabsf(t.p[2])));
    overgrow(m, v[WK_GROWN], tmax(hi, wide) * (what == WR_SHIP || what == WR_SUB || what == WR_PLANE ? 1.1f : 1.8f), fine, sd);
    putDown(m, out, v[WK_SIZE], sd);
}

// How it moves: shaders/mesh.vert. 0 not at all, 2 sways, 3 like a jellyfish, 4 a fish, 5 wings, 6 a whale, 7 in the wind
static int moves(const Made& q) {
    if (q.kind == K_SEAPLANT) return 2;
    if (q.kind == K_PLANT) return 7;
    if (q.kind == K_FLOWER) return (int)q.v[FO_WHAT] == FW_WATER ? 0 : 7;
    if (q.kind == K_BUSH) {
        const int w = (int)q.v[BS_WHAT];
        return w == BU_HEDGE || w == BU_BALL || w == BU_SPIRAL || w == BU_IVY || w == BU_STONE || w == BU_WISTERIA || w == BU_ARCH || w == BU_GRAPES ? 0 : 7;
    }
    if (q.kind == K_CORAL) {
        const int w = (int)q.v[CR_WHAT];
        return w == CO_FAN || w == CO_ANEMONE || w == CO_SOFT || w == CO_PENS ? 2 : 0;
    }
    if (q.kind == K_SEALIFE && q.v[SL_MANY] < 1.5f && q.v[SL_STILL] < .5f) return SEAMOVES[tmax(0, tmin(SL_N - 1, (int)q.v[SL_WHAT]))];
    return 0;
}
static bool hangs(const Made& q) { // it was made hanging down: from the roof of a cave it goes as it is
    if (q.kind == K_SPELEO) {
        const int w = (int)q.v[SO_WHAT];
        return w == SP_TITES || w == SP_CURTAIN || w == SP_WORMS || w == SP_ROOTS;
    }
    if (q.kind == K_BUSH) return (int)q.v[BS_WHAT] == BU_IVY;
    if (q.kind == K_LITTER) return (int)q.v[LR_WHAT] == LT_BASKET;
    return (q.kind == K_CAVEGEAR && (int)q.v[GG_WHAT] == CG_LAMP) || (q.kind == K_SEALIFE && (int)q.v[SL_WHAT] == SL_SLEEPER);
}
