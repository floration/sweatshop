// growstatue.h - marble: busts, heads, hands and robed figures. Included by grow.h, inside its namespace, after growair.h.
// They are modeled like clay: soft shapes that melt into each other, described by how far any point is from their surface, and a skin is
// laid over that. Here and in growwave.h things are made looking toward -z; at the very end putDown turns them round, because the sun and
// the camera of the catalog are on the other side.
#pragma once

enum { K_STATUE = 20, K_RETRO = 21, K_DREAM = 22, K_NEON = 23, K_PARLOR = 24 }; // their places among the kinds

// ---- tools for this file and growwave.h
static void soft(Mold& m, const vec3* p, const vec3* n, const vec3* c) { // a triangle with a direction and a color for each corner
    const bool flip = dot(cross(p[1] - p[0], p[2] - p[0]), n[0] + n[1] + n[2]) < 0;
    for (int i = 0; i < 3; i++) {
        const int k = flip ? 2 - i : i;
        const vec3 d = norm(n[k]);
        Vtx t = { { p[k].x, p[k].y, p[k].z }, { (int8_t)(d.x * 127), (int8_t)(d.y * 127), (int8_t)(d.z * 127), (int8_t)(m.glow ? 127 : 0) }, { (u8)(clampf(c[k].x, 0, 1) * 255), (u8)(clampf(c[k].y, 0, 1) * 255), (u8)(clampf(c[k].z, 0, 1) * 255), (u8)(m.keep ? 255 : 0) } };
        m.v.push_back(t);
    }
}
static void soft4(Mold& m, vec3 a, vec3 b, vec3 c, vec3 d, vec3 na, vec3 nb, vec3 nc, vec3 nd, vec3 col) {
    const vec3 p[4] = { a, b, c, d }, n[4] = { na, nb, nc, nd }, q[3] = { col, col, col };
    const vec3 p1[3] = { p[0], p[2], p[3] }, n1[3] = { n[0], n[2], n[3] };
    if (len(b - a) > 1e-6f) soft(m, p, n, q);
    if (len(d - c) > 1e-6f) soft(m, p1, n1, q);
}
static void turned(Mold& m, vec3 o, vec3 ax, const std::vector<Turn>& p, int n) { // like lathe, but round to the eye
    const vec3 x = norm(fabsf(ax.y) < .9f ? cross(ax, UP) : cross(ax, V(1, 0, 0))), y = cross(ax, x);
    for (size_t j = 0; j + 1 < p.size(); j++) {
        const Turn &a = p[j], &b = p[j + 1];
        const float da = b.along - a.along, dr = b.r - a.r;
        if (fabsf(da) + fabsf(dr) < 1e-6f) continue;
        for (int i = 0; i < n; i++) {
            const vec3 d0 = x * cosf(2 * PI * i / n) + y * sinf(2 * PI * i / n), d1 = x * cosf(2 * PI * (i + 1) / n) + y * sinf(2 * PI * (i + 1) / n);
            const vec3 n0 = d0 * da - ax * dr, n1 = d1 * da - ax * dr;
            soft4(m, o + ax * a.along + d0 * a.r, o + ax * a.along + d1 * a.r, o + ax * b.along + d1 * b.r, o + ax * b.along + d0 * b.r, n0, n1, n1, n0, a.col);
        }
    }
}
static void hose(Mold& m, const std::vector<vec3>& p, const std::vector<float>& r, int n, vec3 col, bool caps = true) { // round, along a line, as thick as it says
    if (p.size() < 2) return;
    vec3 x = V(0, 0, 0), y = x, lx = x, ly = x;
    for (size_t j = 0; j < p.size(); j++) {
        const vec3 d = norm((j + 1 < p.size() ? p[j + 1] : p[j]) - (j ? p[j - 1] : p[j]) + V(0, 1e-6f, 0));
        x = j ? x - d * dot(x, d) : cross(d, fabsf(d.y) < .9f ? UP : V(1, 0, 0));
        x = len(x) > 1e-4f ? norm(x) : norm(cross(d, fabsf(d.y) < .9f ? UP : V(1, 0, 0)));
        y = cross(d, x);
        const float rr = r[tmin(j, r.size() - 1)], lr = r[tmin(j ? j - 1 : 0, r.size() - 1)];
        for (int i = 0; i < n; i++) {
            const float a = 2 * PI * i / n, b = 2 * PI * (i + 1) / n;
            const vec3 d0 = x * cosf(a) + y * sinf(a), d1 = x * cosf(b) + y * sinf(b), e0 = lx * cosf(a) + ly * sinf(a), e1 = lx * cosf(b) + ly * sinf(b);
            if (j) soft4(m, p[j - 1] + e0 * lr, p[j - 1] + e1 * lr, p[j] + d1 * rr, p[j] + d0 * rr, e0, e1, d1, d0, col);
            if (caps && (!j || j + 1 == p.size()) && rr > 0) m.tri(p[j], p[j] + d0 * rr, p[j] + d1 * rr, col, j ? d : -d);
        }
        lx = x, ly = y;
    }
}
static void ringAt(Mold& m, vec3 c, vec3 x, vec3 y, float r, float thick, int n, int k, vec3 col, float from = 0, float to = 2 * PI) { // a hoop, or part of one
    std::vector<vec3> p;
    for (int i = 0; i <= n; i++) {
        const float a = lerpf(from, to, i / (float)n);
        p.push_back(c + x * (cosf(a) * r) + y * (sinf(a) * r));
    }
    hose(m, p, { thick }, k, col, to - from < 6.28f);
}
// Put down what was made: as big as wanted along its longest side, on 0, in the middle. No two seeds look quite the same.
static void putDown(const Mold& in, Mold& out, float size, u32 seed, float tall = 1) {
    if (in.v.empty()) return;
    vec3 lo = V(1e9f, 1e9f, 1e9f), hi = -lo;
    for (const Vtx& t : in.v) lo = V(tmin(lo.x, t.p[0]), tmin(lo.y, t.p[1]), tmin(lo.z, t.p[2])), hi = V(tmax(hi.x, t.p[0]), tmax(hi.y, t.p[1]), tmax(hi.z, t.p[2]));
    const vec3 s = hi - lo;
    const float k = size / tmax(1e-4f, tmax(s.x, tmax(s.y * tall, s.z)));
    Rng own(seed, 41);
    vec3 dye = V(1, 1, 1);
    if (seed != 7) dye = V(own(.86f, .98f), own(.86f, .98f), own(.86f, .98f));
    for (Vtx t : in.v) {
        t.p[0] = ((lo.x + hi.x) * .5f - t.p[0]) * k, t.p[1] = (t.p[1] - lo.y) * k * tall, t.p[2] = ((lo.z + hi.z) * .5f - t.p[2]) * k; // into the light
        t.n[0] = (int8_t)-t.n[0], t.n[2] = (int8_t)-t.n[2];
        if (tall != 1) {
            const vec3 n = norm(V(t.n[0], t.n[1] / tall, t.n[2]) + V(0, 1e-6f, 0));
            t.n[0] = (int8_t)(n.x * 127), t.n[1] = (int8_t)(n.y * 127), t.n[2] = (int8_t)(n.z * 127);
        }
        t.c[0] = (u8)(t.c[0] * dye.x), t.c[1] = (u8)(t.c[1] * dye.y), t.c[2] = (u8)(t.c[2] * dye.z);
        out.v.push_back(t);
    }
}

// ---- clay
static float melt(float a, float b, float k) { // the nearer of two, blended where they meet
    const float h = tmax(k - fabsf(a - b), 0.0f) / k;
    return tmin(a, b) - h * h * k * .25f;
}
static float carve(float a, float b, float k) { return -melt(-a, b, k); } // a without b
static float egg(vec3 p, vec3 c, vec3 r) {
    p = p - c;
    const float a = len(V(p.x / r.x, p.y / r.y, p.z / r.z)), b = len(V(p.x / (r.x * r.x), p.y / (r.y * r.y), p.z / (r.z * r.z)));
    return b > 1e-5f ? a * (a - 1) / b : -tmin(r.x, tmin(r.y, r.z));
}
static float pill(vec3 p, vec3 a, vec3 b, float ra, float rb) {
    const vec3 d = b - a;
    const float t = clampf(dot(p - a, d) / dot(d, d), 0, 1);
    return len(p - a - d * t) - lerpf(ra, rb, t);
}
// f(p, y): how far p is from the surface. y is the height it is asked for, which stays the same when the slope around one point is felt.
// paint(p, n, open): its color; open: 1 out in the open, 0 deep in a fold. slack: how wrong f may be
static void clay(Mold& m, vec3 lo, vec3 hi, float cell, float feel, float slack, const Fun<float(vec3, float)>& f, const Fun<vec3(vec3, vec3, float)>& paint) {
    const int nx = tmin(190, (int)((hi.x - lo.x) / cell) + 2), ny = tmin(190, (int)((hi.y - lo.y) / cell) + 2), nz = tmin(190, (int)((hi.z - lo.z) / cell) + 2), B = 4;
    std::vector<float> d((size_t)nx * ny * nz);
    auto at = [&](int i, int j, int k) { return ((size_t)k * ny + j) * nx + i; };
    for (int bk = 0; bk < nz; bk += B)
        for (int bj = 0; bj < ny; bj += B)
            for (int bi = 0; bi < nx; bi += B) {
                const vec3 c = lo + V(bi + 1.5f, bj + 1.5f, bk + 1.5f) * cell;
                const float mid = f(c, c.y);
                const bool skip = fabsf(mid) > cell * 7 + slack;
                for (int k = bk; k < tmin(nz, bk + B); k++)
                    for (int j = bj; j < tmin(ny, bj + B); j++)
                        for (int i = bi; i < tmin(nx, bi + B); i++) {
                            const vec3 p = lo + V((float)i, (float)j, (float)k) * cell;
                            d[at(i, j, k)] = skip ? mid : f(p, p.y);
                        }
            }
    std::vector<int> id(d.size(), -1);
    std::vector<vec3> P, N, Q;
    for (int k = 0; k + 1 < nz; k++)
        for (int j = 0; j + 1 < ny; j++)
            for (int i = 0; i + 1 < nx; i++) {
                float v[8];
                int in = 0, hits = 0;
                for (int c = 0; c < 8; c++) v[c] = d[at(i + (c & 1), j + (c >> 1 & 1), k + (c >> 2))], in += v[c] < 0;
                if (!in || in == 8) continue;
                vec3 s = V(0, 0, 0);
                for (int c = 0; c < 8; c++)
                    for (int b = 1; b < 8; b <<= 1)
                        if (!(c & b) && (v[c] < 0) != (v[c | b] < 0)) {
                            const float t = v[c] / (v[c] - v[c | b]);
                            s = s + V((c & 1) + (b == 1 ? t : 0), (c >> 1 & 1) + (b == 2 ? t : 0), (c >> 2) + (b == 4 ? t : 0));
                            hits++;
                        }
                const vec3 p = lo + (V((float)i, (float)j, (float)k) + s * (1.0f / hits)) * cell;
                const float e = cell * .45f;
                vec3 n = V(1, -1, -1) * f(p + V(1, -1, -1) * e, p.y) + V(-1, -1, 1) * f(p + V(-1, -1, 1) * e, p.y) + V(-1, 1, -1) * f(p + V(-1, 1, -1) * e, p.y) + V(1, 1, 1) * f(p + V(1, 1, 1) * e, p.y);
                n = norm(n + V(0, 1e-7f, 0));
                id[at(i, j, k)] = (int)P.size();
                P.push_back(p);
                N.push_back(n);
                Q.push_back(paint(p, n, clampf(f(p + n * feel, p.y) / feel, 0, 1)));
            }
    for (int k = 1; k + 1 < nz; k++)
        for (int j = 1; j + 1 < ny; j++)
            for (int i = 1; i + 1 < nx; i++)
                for (int a = 0; a < 3; a++) {
                    if ((d[at(i, j, k)] < 0) == (d[at(i + (a == 0), j + (a == 1), k + (a == 2))] < 0)) continue;
                    const int q[4] = { id[at(i, j, k)], id[at(i - (a == 1), j - (a == 2), k - (a == 0))], id[at(i - (a != 0), j - (a != 1), k - (a != 2))], id[at(i - (a == 2), j - (a == 0), k - (a == 1))] };
                    if (q[0] < 0 || q[1] < 0 || q[2] < 0 || q[3] < 0) continue;
                    for (int t = 0; t < 2; t++) {
                        const int w[3] = { q[0], q[1 + t], q[2 + t] };
                        const vec3 p3[3] = { P[w[0]], P[w[1]], P[w[2]] }, n3[3] = { N[w[0]], N[w[1]], N[w[2]] }, c3[3] = { Q[w[0]], Q[w[1]], Q[w[2]] };
                        soft(m, p3, n3, c3);
                    }
                }
}
// The same with about this many triangles: a rough one is counted first
static void clayOf(Mold& m, vec3 lo, vec3 hi, int want, float rough, float feel, float slack, const Fun<float(vec3, float)>& f, const Fun<vec3(vec3, vec3, float)>& paint) {
    Mold probe;
    clay(probe, lo, hi, rough, feel, slack, f, [](vec3, vec3, float) { return V(1, 1, 1); });
    const float have = tmax(60.0f, probe.v.size() / 3.0f);
    clay(m, lo, hi, clampf(rough * sqrtf(have / want) * 1.04f, rough * .12f, rough * 1.6f), feel, slack, f, paint);
}

// ---- a head. It is 1 high from the chin (0) to the crown, and looks toward +z in here
static const char* const FORMS[] = { "bust", "head", "hand", "robed figure" };
static const char* const HAIRS[] = { "none", "waves", "curls", "long" };
static const char* const WORN[] = { "nothing", "sunglasses", "blindfold", "laurel wreath", "headphones", "flowers", "veil" };
enum { SF_BUST, SF_HEAD, SF_HAND, SF_ROBED };
enum { HA_NONE, HA_WAVES, HA_CURLS, HA_LONG };
enum { WO_NONE, WO_SHADES, WO_BLIND, WO_LAUREL, WO_PHONES, WO_FLOWERS, WO_VEIL };
enum { SU_FORM, SU_SIZE, SU_PLINTH, SU_HAIR, SU_BEARD, SU_TURN, SU_LEAN, SU_CLOTH, SU_WORN, SU_SLICES, SU_SHIFT, SU_BROKEN, SU_VEINS, SU_CURL, SU_POINT, SU_BALL };
static const Knob STATUE[] = {
    { "form", 0, 3, 1, 0, FORMS },
    { "size, m", .15f, 40, .05f, 0, 0 },
    { "plinth", 0, 2, .01f, 0, 0 },
    { "hair", 0, 3, 1, "head", HAIRS },
    { "beard", 0, 1, .01f, 0, 0 },
    { "turned", -1, 1, .01f, 0, 0 },
    { "tilted", -1, 1, .01f, 0, 0 },
    { "cloth over the shoulder", 0, 1, 1, 0, NOYES },
    { "wears", 0, 6, 1, 0, WORN },
    { "cut into slices", 0, 24, 1, "what time did, or a glitch", 0 },
    { "pushed apart", 0, 1, .01f, 0, 0 },
    { "broken off", 0, 1, .01f, 0, 0 },
    { "veins", 0, 1, .01f, 0, 0 },
    { "fingers bent", 0, 1, .01f, "hand", 0 },
    { "it points", 0, 1, 1, 0, NOYES },
    { "it holds a ball", 0, 1, 1, 0, NOYES },
};
struct Head {
    struct Curl {
        vec3 c;
        float r;
    };
    int hair = 0;
    float beard = 0;
    bool veil = false, neck = true;
    std::vector<Curl> curls, chin;
    static float line(vec3 p) { return (.52f + 1.30f * (p.z - .02f) - p.y) / 1.64f; } // below 0: where hair grows
    void grow_(bool fine, u32 seed) {
        Rng r(seed, 12);
        if (hair == HA_CURLS) {
            const int n = fine ? 190 : 70;
            for (int i = 0; i < n; i++) {
                const float y = 1 - 2 * (i + .5f) / n, k = sqrtf(1 - y * y), a = i * GOLD;
                const vec3 q = V(k * sinf(a) * .345f, .665f + y * .35f, -.06f + k * cosf(a) * .43f);
                if (line(q) > -.015f || q.y < .26f) continue;
                curls.push_back({ q + V(r(-1, 1), r(-1, 1), r(-1, 1)) * .012f, (fine ? .047f : .07f) * r(.85f, 1.2f) });
            }
        }
        if (beard > .02f) {
            const int n = fine ? 170 : 60;
            for (int i = 0; i < n; i++) {
                const float y = 1 - 2 * (i + .5f) / n, k = sqrtf(1 - y * y), a = i * GOLD;
                const float down = .06f + .12f * beard;
                vec3 q = V(k * sinf(a) * .235f, .17f - down * .5f + y * (.17f + down), .12f + k * cosf(a) * .235f);
                if (q.z < .02f || q.y > .36f || (q.y > .20f && fabsf(q.x) < .16f) || (q.y > .30f && fabsf(q.x) < .20f)) continue;
                chin.push_back({ q, .040f * (fine ? 1 : 1.5f) * r(.8f, 1.25f) });
            }
        }
    }
    float face(vec3 p) const {
        const float x = fabsf(p.x);
        const vec3 a = V(x, p.y, p.z);
        const float skull = egg(p, V(0, .665f, -.06f), V(.330f, .335f, .41f));
        float d = melt(skull, egg(p, V(0, .43f, .09f), V(.262f, .40f, .265f)), .10f);
        if (d > .5f) return d;
        d = melt(d, egg(p, V(0, .185f, .115f), V(.205f, .165f, .20f)), .09f);
        d = melt(d, egg(a, V(.165f, .395f, .20f), V(.085f, .06f, .10f)), .08f);
        d = melt(d, egg(p, V(0, .065f, .265f), V(.075f, .06f, .06f)), .06f);
        d = melt(d, pill(a, V(.035f, .578f, .325f), V(.175f, .590f, .255f), .032f, .026f), .055f);
        d = carve(d, len(a - V(.122f, .513f, .405f)) - .072f, .055f);
        d = melt(d, len(a - V(.120f, .505f, .272f)) - .062f, .012f);
        d = melt(d, pill(a, V(.062f, .517f, .330f), V(.120f, .539f, .332f), .012f, .013f), .012f); // lids
        d = melt(d, pill(a, V(.120f, .539f, .332f), V(.185f, .510f, .290f), .013f, .010f), .012f);
        d = melt(d, pill(a, V(.070f, .488f, .322f), V(.175f, .490f, .294f), .009f, .008f), .014f);
        d = melt(d, pill(p, V(0, .575f, .335f), V(0, .375f, .452f), .026f, .031f), .035f);
        d = melt(d, len(p - V(0, .365f, .452f)) - .034f, .02f);
        d = melt(d, egg(a, V(.040f, .355f, .405f), V(.026f, .022f, .034f)), .018f);
        d = carve(d, egg(a, V(.020f, .333f, .430f), V(.012f, .010f, .018f)), .008f);
        d = melt(d, pill(a, V(.014f, .266f, .350f), V(.098f, .243f, .296f), .021f, .010f), .024f);
        d = melt(d, pill(a, V(0, .216f, .342f), V(.082f, .233f, .298f), .024f, .011f), .024f);
        d = carve(d, pill(a, V(0, .242f, .376f), V(.108f, .239f, .306f), .0055f, .003f), .010f);
        d = carve(d, egg(p, V(0, .155f, .345f), V(.06f, .018f, .02f)), .03f);
        float ear = egg(V(x + (p.y - .47f) * -.12f, p.y, p.z + (p.y - .47f) * .25f), V(.300f, .470f, -.02f), V(.030f, .098f, .058f));
        ear = carve(ear, egg(a, V(.335f, .480f, .0f), V(.022f, .058f, .030f)), .014f);
        d = melt(d, ear, .018f);
        if (neck) {
            d = melt(d, pill(p, V(0, .20f, -.09f), V(0, -.42f, -.13f), .185f, .205f), .05f);
            d = melt(d, pill(a, V(.170f, .22f, -.12f), V(.045f, -.42f, .050f), .034f, .042f), .09f);
        }
        return d;
    }
    float all(vec3 p) const {
        float d = face(p);
        if (d > .45f) return d;
        if (hair) {
            const float in = line(p), skull = egg(p, V(0, .665f, -.06f), V(.330f, .335f, .41f));
            if (hair == HA_CURLS) {
                float h = 1e9f;
                if (skull < .2f)
                    for (const Curl& c : curls) {
                        const vec3 q = p - c.c;
                        const float s = len(q);
                        if (s < c.r + .10f) h = melt(h, s - c.r + .010f * sinf(s * 150 + atan2f(q.y, q.x + q.z)), .010f);
                    }
                d = melt(d, h, .012f);
            } else {
                const float w = sinf(34 * (p.y - .42f * fabsf(p.x + .06f) + .35f * p.z) + 2.2f * sinf(p.x * 9 + 1)), part = expf(-(p.x + .09f) * (p.x + .09f) * 900) * (p.z > -.15f ? 1 : 0);
                float h = skull - .042f - .014f * w + .03f * part;
                h = -melt(-h, -(in - .004f * w), .03f);
                d = melt(d, h, .008f);
                if (hair == HA_LONG && p.y < .75f) {
                    for (int i = 0; i < 5; i++) {
                        const float t = i / 4.0f, y0 = .62f, y1 = -.52f + .10f * t;
                        const float wob = .030f * sinf(p.y * 15 + i * 1.7f), z0 = lerpf(.06f, -.34f, t), x0 = lerpf(.315f, .10f, t * t), side = p.x < 0 ? -1.0f : 1.0f;
                        const vec3 q = V(p.x * side - wob * .7f, p.y, p.z - wob);
                        d = melt(d, pill(q, V(x0, y0, z0), V(x0 + .03f, y1, z0 + .05f * (1 - t)), .070f, .030f) - .006f * sinf(p.x * 90 + p.y * 30), .02f);
                    }
                }
            }
        }
        if (!chin.empty()) {
            float h = 1e9f;
            if (p.y < .5f && p.z > -.2f)
                for (const Curl& c : chin) {
                    const vec3 q = p - c.c;
                    const float s = len(q);
                    if (s < c.r + .08f) h = melt(h, s - c.r + .008f * sinf(s * 160 + atan2f(q.y, q.x)), .012f);
                }
            h = melt(h, pill(V(fabsf(p.x), p.y, p.z), V(.012f, .300f, .392f), V(.125f, .225f, .305f), .020f, .014f) + .004f * sinf(p.x * 110), .01f);
            d = melt(d, h, .015f);
        }
        return d;
    }
    float operator()(vec3 p) const {
        if (!veil) return all(p);
        const float e = .028f; // wet cloth: what is under it, blurred
        const float far_ = face(p);
        const float cape = pill(V(p.x * .88f, p.y, p.z), V(0, .50f, -.13f), V(0, -.85f, -.10f), .300f, .52f);
        if (tmin(far_, cape) > .4f) return tmin(far_, cape) - .1f;
        float d = far_ > .45f ? far_ : (face(p + V(e, e, e)) + face(p + V(-e, e, -e)) + face(p + V(e, -e, -e)) + face(p + V(-e, -e, e))) * .25f - .020f;
        const float a = atan2f(p.x, p.z + .10f), low = clampf((.75f - p.y) * 1.1f, 0, 1), side = smooth(.25f, 1.1f, fabsf(a));
        d = melt(d, cape, .16f);
        const float fold = sinf(a * 11 + 2.2f * sinf(p.y * 4.5f + a * 2)) + .5f * sinf(a * 23 + p.y * 7);
        d -= .017f * fold * low * lerpf(.25f, 1, side);
        d -= .012f * sinf((p.y - 1.1f * fabsf(p.x + .05f)) * 21 + 1.3f * sinf(p.x * 6 + p.y * 3)) * smooth(.05f, -.25f, p.y) * (1 - side * .8f); // it hangs in curves between the shoulders
        return d * .85f;
    }
};
static float handAt(vec3 p, float curl, bool points, bool ball) { // 1 from the wrist to the tips, the palm toward +z, the thumb on the left
    const vec3 q = V(tmax(0.0f, fabsf(p.x + .002f) - .125f), tmax(0.0f, fabsf(p.y - .30f) - .16f), tmax(0.0f, fabsf(p.z) - .012f));
    float d = len(q) - .052f;
    d = melt(d, pill(V(p.x, p.y, p.z * 1.25f), V(0, -.62f, -.01f), V(0, .14f, 0), .135f, .105f), .09f);
    d = melt(d, egg(p, V(-.105f, .19f, .045f), V(.075f, .13f, .05f)), .05f);
    d = melt(d, egg(p, V(.105f, .20f, .035f), V(.055f, .14f, .045f)), .05f);
    static const float X[4] = { -.138f, -.046f, .046f, .132f }, L[4] = { .40f, .45f, .42f, .32f }, Y[4] = { .475f, .500f, .490f, .455f };
    for (int i = 0; i < 4; i++) {
        const float own = points && i == 0 ? .05f : clampf(curl * (.85f + .13f * i) + (points ? .25f : 0), 0, 1);
        vec3 a = V(X[i], Y[i], .005f);
        float ang = -.06f, w = i == 3 ? .85f : 1, fan = (i - 1.5f) * .075f * (1 - own);
        float one = 1e9f;
        for (int j = 0; j < 3; j++) {
            ang += own * (j == 0 ? 1.15f : j == 1 ? 1.45f : .95f) + .05f;
            const float l = L[i] * (j == 0 ? .46f : j == 1 ? .30f : .24f);
            const vec3 b = a + V(sinf(fan) * cosf(ang), cosf(ang) * cosf(fan), sinf(ang)) * l;
            one = melt(one, pill(p, a, b, (.047f - j * .004f) * w, (.043f - j * .004f) * w), .012f);
            one = melt(one, len(p - a) - .049f * w * (j ? .95f : 1.05f), .02f);
            a = b;
        }
        d = melt(d, one, i ? .016f : .022f);
    }
    const float in = ball ? .4f : curl;
    const vec3 t0 = V(-.10f, .10f, .03f), t1 = V(-.235f, .28f, .07f + .05f * in), t2 = V(-.275f + .16f * in, .43f, .095f + .12f * in), t3 = V(-.270f + .30f * in, .53f - .02f * in, .10f + .17f * in);
    float th = melt(pill(p, t0, t1, .068f, .052f), pill(p, t1, t2, .052f, .046f), .02f);
    th = melt(th, pill(p, t2, t3, .046f, .034f), .015f);
    d = melt(d, th, .035f);
    return d;
}
static void rose(Mold& m, bool fine, vec3 p, vec3 up, float r, vec3 col, Rng& own) { // petals round each other
    const vec3 x = norm(cross(up, fabsf(up.x) < .9f ? V(1, 0, 0) : V(0, 0, 1))), z = cross(up, x);
    const int rows = fine ? 4 : 2;
    for (int k = 0; k < rows; k++) {
        const int n = fine ? 3 + k * 2 : 4;
        const float t = (k + 1) / (float)rows, h = r * (1.05f - .45f * t), o = r * (.22f + .62f * t);
        for (int i = 0; i < n; i++) {
            const float a = 2 * PI * (i + .5f * k) / n + own(-.15f, .15f), w = PI / n * 1.25f;
            auto D = [&](float b) { return x * cosf(b) + z * sinf(b); };
            const vec3 a0 = p + D(a - w * .5f) * (r * .12f), a1 = p + D(a + w * .5f) * (r * .12f), b0 = p + D(a - w) * (o * .82f) + up * (h * .55f), b1 = p + D(a + w) * (o * .82f) + up * (h * .55f), n0 = D(a) - up * .2f;
            const vec3 e0 = p + D(a - w * .72f) * (o * 1.02f) + up * (h * .92f), e1 = p + D(a + w * .72f) * (o * 1.02f) + up * (h * .92f), c = p + D(a) * (o * 1.16f) + up * (h * (1.0f - .10f * t)), in = -n0 * (r * .015f);
            const vec3 q = col * lerpf(.72f, 1.06f, t) * own(.94f, 1.04f);
            m.quad(a0, a1, b1, b0, q * .85f, n0);
            m.quad(b0, b1, e1, e0, q, n0);
            m.tri(e0, e1, c, q * 1.06f, n0);
            m.quad(a0 + in, a1 + in, b1 + in, b0 + in, q * .7f, -n0 + up);
            m.quad(b0 + in, b1 + in, e1 + in, e0 + in, q * .82f, -n0 + up);
            m.tri(e0 + in, e1 + in, c + in, q * .92f, -n0 + up);
        }
    }
    m.ball(p + up * (r * .5f), V(r * .24f, r * .42f, r * .24f), fine ? 7 : 4, fine ? 5 : 3, col * .8f, 0, 1, .2f);
}

static void statue(const Made& q, Mold& out, bool fine) {
    const float* v = q.v;
    const int form = (int)v[SU_FORM], worn = (int)v[SU_WORN], slices = (int)v[SU_SLICES];
    const vec3 stone = q.c[0], other = q.c[1], base = q.c[2], INK_ = V(.055f, .05f, .065f), LEAF = V(.72f, .56f, .24f);
    Mold m;
    m.keep = out.keep;
    Rng r(q.seed, 2);
    const vec3 away = V(q.seed * .37f, q.seed * .19f + 9, 40); // where in the marble this one was cut
    const float bottom = form == SF_ROBED ? -6.1f : form == SF_BUST ? -1.0f : form == SF_HAND ? -.62f : -.36f, top = 1.08f;
    auto apart = [&](float y) { // how far the slice at this height has been pushed
        if (slices < 1 || v[SU_SHIFT] < .005f) return 0.0f;
        const int i = (int)floorf((y - bottom) / (top - bottom) * (slices + 1));
        return (spot(i, 3, 5, q.seed) - .5f) * v[SU_SHIFT] * (spot(i, 8, 5, q.seed) < .35f ? .2f : 1.0f) * .8f;
    };
    const vec3 cutN = norm(V(r(.4f, .8f) * (r() < .5f ? -1 : 1), r(.35f, .8f), r(-.2f, .5f)));
    const float cutAt = lerpf(form == SF_ROBED ? .95f : .75f, form == SF_ROBED ? -3.0f : -.35f, v[SU_BROKEN]);
    auto broken = [&](vec3 p) { // more than 0: gone
        if (v[SU_BROKEN] < .01f) return -1.0f;
        const vec3 a = p + V(20, 20, 20);
        return dot(p - V(0, .35f, 0), cutN) - cutAt - .16f * (noise(a * 4.5f, q.seed) - .5f) - .09f * (noise(a * 11, q.seed + 1) - .5f);
    };
    auto marble = [&](vec3 p, float open, vec3 col) {
        col = col * lerpf(.50f, 1.0f, sqrtf(open));
        if (v[SU_VEINS] > .01f) {
            const vec3 a = (p + away) * (form == SF_ROBED ? 1.1f : 2.6f);
            const float n = noise(a, 5) * .6f + noise(a * 2.3f, 6) * .28f + noise(a * 5, 7) * .12f, w = fabsf(n - .5f);
            col = mix(col, other * lerpf(.6f, 1, open), (1 - smooth(.0f, .045f, w)) * v[SU_VEINS] * .8f);
            col = col * (1 - .10f * v[SU_VEINS] * noise(a * .7f, 9));
        }
        return col;
    };
    const float feel = .055f;

    if (form == SF_HAND) {
        const bool ball = v[SU_BALL] > .5f;
        const float curl = ball ? tmax(.34f, v[SU_CURL] * .5f) : v[SU_CURL];
        const vec3 orb = V(-.01f, .47f, .245f);
        auto f = [&](vec3 p, float y) {
            const vec3 a = V(p.x - apart(y), p.y, -p.z);
            return tmax(tmax(handAt(a, curl, v[SU_POINT] > .5f, ball), -.62f - a.y), broken(a));
        };
        clay(m, V(-.85f, -.66f, -.75f), V(.85f, 1.05f, .35f), fine ? 1 / 58.0f : 1 / 17.0f, .05f, slices ? .45f : .06f, f, [&](vec3 p, vec3, float open) {
            const vec3 a = V(p.x - apart(p.y), p.y, -p.z);
            return v[SU_BROKEN] > .01f && broken(a) > -.012f ? other * lerpf(.7f, 1, open) : marble(a, open, stone);
        });
        if (ball) {
            std::vector<Turn> t;
            const int n = fine ? 12 : 6;
            for (int i = 0; i <= n; i++) t.push_back({ -.15f * cosf(PI * i / n), .15f * sinf(PI * i / n) + 1e-4f, mix(other, V(1, 1, 1), i > n * .7f ? .35f : 0) });
            turned(m, V(orb.x, orb.y, -orb.z), UP, t, fine ? 20 : 9);
        }
    } else {
        Head h;
        h.hair = worn == WO_VEIL ? 0 : (int)v[SU_HAIR];
        h.beard = worn == WO_VEIL ? 0 : v[SU_BEARD];
        h.veil = worn == WO_VEIL;
        h.grow_(fine, q.seed);
        const float yaw = v[SU_TURN] * .9f, lean = v[SU_LEAN] * .55f, cy = cosf(yaw), sy = sinf(yaw), cl = cosf(lean), sl = sinf(lean);
        const vec3 PV = V(0, .10f, -.10f); // the neck bends here
        auto toHead = [&](vec3 p) { // out of the world, where it looks toward -z
            const float bend = clampf((p.y + .40f) / .5f, 0, 1); // the neck follows bit by bit
            vec3 a = V(p.x, p.y, -p.z) - PV;
            const float c1 = lerpf(1, cy, bend), s1 = lerpf(0, sy, bend), c2 = lerpf(1, cl, bend), s2 = lerpf(0, sl, bend);
            a = V(a.x * c1 - a.z * s1, a.y, a.x * s1 + a.z * c1);
            return V(a.x * c2 - a.y * s2, a.x * s2 + a.y * c2, a.z) + PV;
        };
        auto toWorld = [&](vec3 a) { // the way back, for what the head wears
            a = a - PV;
            a = V(a.x * cl + a.y * sl, a.y * cl - a.x * sl, a.z);
            a = V(a.x * cy + a.z * sy, a.y, a.z * cy - a.x * sy) + PV;
            return V(a.x + apart(a.y), a.y, -a.z);
        };
        const bool cloth_ = v[SU_CLOTH] > .5f;
        auto body = [&](vec3 p) { // shoulders and chest, looking toward +z
            const vec3 a = V(fabsf(p.x), p.y, p.z);
            float d = melt(pill(a, V(0, -.42f, -.14f), V(.50f, -.52f, -.14f), .165f, .150f), egg(p, V(0, -.78f, -.08f), V(.52f, .42f, .27f)), .16f);
            d = melt(d, pill(a, V(.03f, -.20f, -.17f), V(.36f, -.44f, -.16f), .13f, .10f), .12f);
            d = melt(d, egg(a, V(.20f, -.74f, .095f), V(.20f, .15f, .10f)), .07f);
            d = melt(d, pill(a, V(.035f, -.425f, .115f), V(.40f, -.420f, .010f), .022f, .024f), .05f); // collar bones
            return d;
        };
        auto fabric = [&](vec3 p) { // from the left shoulder across the chest
            const float t = (p.x * .62f + p.y * -.78f), along = p.x * .78f + p.y * .62f;
            const float w = sinf(t * 34 + 1.5f * sinf(along * 5)) * .55f + sinf(t * 61 + along * 3) * .25f;
            const float rim = p.y * .80f + p.x * .60f + .50f + .03f * sinf(p.x * 9); // it lies below this line
            return -melt(-(body(p) - .055f - .020f * w), -rim * .8f, .03f);
        };
        auto whole = [&](vec3 p) {
            const vec3 a = V(p.x, p.y, -p.z);
            float d = h(toHead(p));
            if (form == SF_BUST) {
                d = melt(d, h.veil ? body(a) + .03f : body(a), .10f);
                if (cloth_ && !h.veil) d = melt(d, fabric(a), .008f);
                if (a.y < -.28f) d = -melt(-d, -egg(a, V(0, -.28f, -.08f), V(.64f, .70f, .62f)), .02f); // cut off in a curve
            } else if (form == SF_HEAD) d = tmax(d, -.36f - p.y + .06f * (noise(p * 5 + V(30, 30, 30), q.seed + 2) - .5f));
            return d;
        };
        auto bound = [&](vec3 p) { // the blindfold
            const vec3 a = toHead(p);
            const float y = a.y - .515f - .10f * (.30f - a.z) * .35f, w = .004f * sinf(y * 190 + a.x * 8);
            const float skin = h.face(a) - .021f - w;
            const float knot = tmin(len(a - V(.03f, .50f, -.50f)) - .05f, pill(a, V(.03f, .49f, -.49f), V(.09f, .16f, -.44f), .032f, .045f));
            return melt(tmax(skin, fabsf(y) - .058f), knot, .02f);
        };
        const bool blind = worn == WO_BLIND;
        const int want = form == SF_ROBED ? fine ? 11000 : 800 : worn == WO_FLOWERS ? fine ? 17500 : 1000 : fine ? 22000 : worn == WO_NONE || worn == WO_VEIL ? 2000 : 1500;
        const float wide = (form == SF_BUST ? .72f : .62f) + (slices ? v[SU_SHIFT] * .42f : 0), low = form == SF_BUST ? -1.02f : form == SF_ROBED ? h.veil ? -.95f : -.62f : -.42f;
        auto f = [&](vec3 p, float y) {
            const vec3 a = V(p.x - apart(y), p.y, p.z);
            float d = whole(a);
            if (form == SF_ROBED) d = tmax(d, low + .02f - a.y);
            if (blind && d < .3f) d = tmin(d, bound(a));
            return tmax(d, broken(a));
        };
        clayOf(m, V(-wide, low, h.veil ? -.68f : -.62f), V(wide, 1.12f, .72f), want, 1 / 13.0f, feel, slices ? .45f : .05f, f, [&](vec3 p, vec3, float open) {
            const vec3 a = V(p.x - apart(p.y), p.y, p.z);
            if (v[SU_BROKEN] > .01f && broken(a) > -.014f) return other * lerpf(.7f, 1, open);
            if (blind && bound(a) < whole(a)) return other * lerpf(.5f, 1, open);
            return marble(a, open, stone);
        });
        if (form == SF_ROBED) {
            auto robe = [&](vec3 p) {
                const vec3 a = V(p.x, p.y, -p.z);
                const float t = clampf((-.45f - a.y) / 5.6f, 0, 1), an = atan2f(a.x, a.z), R = lerpf(.55f, .98f, powf(t, .8f)) + .30f * smooth(.92f, 1, t) * .5f;
                const float round_2 = len(V(a.x / 1.30f, 0, (a.z + .12f) / .80f)), deep = lerpf(.015f, .085f, smooth(.10f, .75f, t));
                const float fold = sinf(an * 9 + 1.6f * sinf(a.y * .8f + an)) * .65f + sinf(an * 17 + a.y * .6f) * .35f;
                float d = (round_2 - R - deep * fold) * .72f;
                d = -melt(-d, -(a.y + .42f), .32f);
                d = tmax(d, -6.05f - a.y);
                const vec3 s = V(fabsf(a.x), a.y, a.z);
                float arm = melt(pill(s, V(.62f, -.78f, -.10f), V(.98f, -2.10f, .10f), .24f, .29f), pill(s, V(.98f, -2.10f, .10f), V(.24f, -2.28f, .84f), .29f, .24f), .12f);
                arm = melt(arm, pill(s, V(.80f, -2.25f, .30f), V(.62f, -3.3f, .42f), .22f, .10f), .15f); // the sleeve hangs down
                arm -= .035f * sinf(a.y * 9 + s.x * 6);
                d = melt(d, arm, .10f);
                d = melt(d, pill(s, V(.24f, -2.24f, .86f), V(.02f, -2.16f, .98f), .12f, .10f), .04f);
                return melt(d, pill(s, V(0, -.30f, -.10f), V(.60f, -.72f, -.12f), .24f, .24f) - .02f * sinf(s.x * 22), .12f);
            };
            auto g = [&](vec3 p, float y) {
                const vec3 a = V(p.x - apart(y), p.y, p.z);
                return tmax(robe(a), broken(a));
            };
            clayOf(m, V(-1.75f, -6.1f, -1.35f), V(1.75f, -.02f, 1.35f), fine ? 12000 : 1150, .30f, .16f, slices ? .7f : .15f, g, [&](vec3 p, vec3, float open) {
                const vec3 a = V(p.x - apart(p.y), p.y, p.z);
                return v[SU_BROKEN] > .01f && broken(a) > -.03f ? other * lerpf(.7f, 1, open) : marble(a, open, stone);
            });
        }

        // ---- what it wears
        auto W = [&](float x, float y, float z) { return toWorld(V(x, y, z)); };
        auto slab = [&](vec3 c, vec3 a, vec3 b, vec3 d, vec3 col) { // a box in the head's own directions
            const vec3 o = toWorld(c);
            grow::brick(m, o, toWorld(c + a) - o, toWorld(c + b) - o, toWorld(c + d) - o, col);
        };
        const bool clear_ = v[SU_BROKEN] < .5f;
        if (worn == WO_SHADES && clear_) {
            for (int two = 0; two < 2; two++) {
                const float g = two ? 1.0f : -1.0f;
                std::vector<vec3> rim, mid_;
                const int n = fine ? 18 : 8;
                for (int i = 0; i <= n; i++) { // wide at the top, pulled in toward the nose
                    const float a = 2 * PI * i / n, c = cosf(a), s = sinf(a), x = .128f + .098f * (c > 0 ? 1 : -1) * powf(fabsf(c), .7f), y = .510f + .066f * (s > 0 ? 1 : -1) * powf(fabsf(s), .7f) + (c > 0 ? .012f * s : 0);
                    rim.push_back(W(g * x, y, .386f - .30f * tmax(0.0f, x - .10f)));
                }
                const vec3 mid2 = W(g * .128f, .510f, .394f), nn = norm(W(0, 0, 1) - W(0, 0, 0));
                for (int i = 0; i < n; i++) {
                    const vec3 c = mix(INK_, other, clampf((rim[i].y - mid2.y) * 4 + .15f, 0, .8f));
                    m.tri(mid2, rim[i], rim[i + 1], c, nn);
                    m.tri(mid2 - nn * .03f, rim[i] - nn * .02f, rim[i + 1] - nn * .02f, INK_, -nn);
                }
                hose(m, rim, { .0105f }, fine ? 6 : 3, INK_, false);
                hose(m, { W(g * .222f, .530f, .350f), W(g * .325f, .530f, .26f), W(g * .345f, .525f, -.02f), W(g * .335f, .455f, -.09f) }, { .012f, .012f, .010f, .008f }, fine ? 6 : 4, INK_);
            }
            hose(m, { W(-.038f, .535f, .388f), W(0, .548f, .406f), W(.038f, .535f, .388f) }, { .011f }, fine ? 6 : 4, INK_);
        } else if (worn == WO_LAUREL && clear_) {
            const int n = fine ? 17 : 8;
            for (int two = 0; two < 2; two++)
                for (int i = 0; i < n; i++)
                    for (int k = -1; k <= 1; k++) {
                        const float t = (i + .5f) / n, a = lerpf(PI, .16f, t) * (two ? 1 : -1), up = k * .034f, R = 1.0f + (k ? .02f : .05f);
                        auto on = [&](float b, float y, float o) { return W(sinf(b) * .372f * o, lerpf(.60f, .80f, .5f + .5f * cosf(b)) + y, -.06f + cosf(b) * .450f * o); };
                        const float da = (two ? -1 : 1) * (.24f + .04f * r());
                        const vec3 a0 = on(a, up * .3f, R), t0 = on(a + da, up + k * .045f, R + .06f), m0 = mix(a0, t0, .5f), s = norm(on(a, .1f, R) - a0) * .030f, o = norm(m0 - W(0, .65f, -.06f)) * .016f;
                        const vec3 c = mix(other, LEAF, .2f) * r(.82f, 1.08f);
                        m.quad(a0, m0 - s + o, t0, m0 + o * 1.8f, c, o);
                        m.quad(a0, m0 + s + o, t0, m0 + o * 1.8f, c * .86f, o);
                        m.quad(a0, m0 - s + o, t0, m0 + s + o, c * .6f, -o);
                    }
        } else if (worn == WO_PHONES && clear_) {
            std::vector<vec3> band;
            for (int i = 0; i <= (fine ? 18 : 8); i++) {
                const float a = PI * i / (fine ? 18 : 8);
                band.push_back(W(cosf(a) * .435f, .50f + sinf(a) * .600f, -.06f));
            }
            hose(m, band, { .026f }, fine ? 7 : 4, INK_ * 2);
            for (int two = 0; two < 2; two++) {
                const float g = two ? 1.0f : -1.0f;
                const vec3 o = W(g * .37f, .48f, -.03f), ax = norm(W(g * 1.37f, .48f, -.03f) - o);
                turned(m, o, ax, { { -.045f, .06f, INK_ }, { -.045f, .13f, INK_ * 1.8f }, { .01f, .142f, INK_ * 1.8f }, { .03f, .125f, other }, { .075f, .118f, other }, { .092f, .09f, other * .8f }, { .088f, .05f, stone * .9f }, { .095f, 0, stone } }, fine ? 20 : 9);
            }
        } else if (worn == WO_FLOWERS && clear_) {
            const int n = fine ? 26 : 13;
            for (int i = 0; i < n; i++) {
                const float a = 2 * PI * i / n + r(-.1f, .1f), k = r(0, .16f), R = 1 - k * .8f;
                const vec3 c = V(sinf(a) * .355f * R, lerpf(.64f, .82f, .5f + .5f * cosf(a)) + k, -.06f + cosf(a) * .435f * R), n0 = norm(c - V(0, .60f, -.06f));
                const vec3 o = toWorld(c), up = norm(toWorld(c + n0) - o);
                rose(m, fine && i % 3 == 0, o, up, r(.075f, .115f), mix(other, V(1, .95f, .92f), r() < .35f ? .75f : r(0, .2f)), r);
                if (fine) m.leaf(o, o + up * .05f + V(r(-1, 1), r(-1, 1), r(-1, 1)) * .08f, o + V(r(-1, 1), r(-1, .4f), r(-1, 1)) * .16f + up * .04f, .035f, V(.30f, .42f, .26f) * r(.8f, 1.2f));
            }
        }
    }

    // ---- what it stands on
    const float pl = v[SU_PLINTH];
    if (form == SF_BUST) {
        turned(m, V(0, -.94f, .06f), UP, { { -.34f, 0, base }, { -.34f, .27f, base }, { -.29f, .27f, base * .9f }, { -.26f, .23f, base }, { -.20f, .15f, base }, { -.10f, .115f, base }, { -.05f, .15f, base }, { -.02f, .17f, base }, { .02f, .14f, base }, { .10f, .12f, base } }, fine ? 24 : 10);
    }
    if (pl > .01f) {
        const float y = form == SF_BUST ? -1.28f : form == SF_ROBED ? -6.05f : form == SF_HAND ? -.62f : -.36f, w = form == SF_BUST ? .36f : form == SF_ROBED ? 1.6f : form == SF_HAND ? .26f : .40f, H = pl * (form == SF_ROBED ? 2.2f : 1.5f), z = form == SF_BUST ? .06f : 0, e = w * .12f;
        auto step = [&](float y0, float y1, float k) {
            m.box(V(-w * k, y0, z - w * k), V(w * k, y1, z + w * k), base * lerpf(.94f, 1.02f, spot((int)(y0 * 90), 1, 1, 3)));
        };
        if (H < e * 4) step(y - H, y, 1);
        else {
            step(y - e, y, 1.12f);
            step(y - e * 1.6f, y - e, 1.03f);
            step(y - H + e * 1.8f, y - e * 1.6f, .92f);
            step(y - H + e, y - H + e * 1.8f, 1.03f);
            step(y - H, y - H + e, 1.16f);
        }
    }
    putDown(m, out, v[SU_SIZE], q.seed);
}
