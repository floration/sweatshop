// growsolid.h - geometry: the regular solids and their relatives, knots, bands with one side, sponges, fractals, curves and what can be
// strung out of straight lines. Included by growdeep.h, inside its namespace, after growmake.h. Anything with flat faces is a list of
// faces that solidFaces draws: whole, as a frame, or open so that one looks inside.
#pragma once

static const char* const SOLIDS[] = { "tetrahedron", "cube", "octahedron", "dodecahedron", "icosahedron", "cuboctahedron", "cut octahedron", "football", "rhombic dodecahedron", "icosidodecahedron", "geodesic ball", "knot", "Moebius band", "Klein bottle", "sponge", "pyramid of pyramids", "gyroid", "wave ball", "double helix", "looping wire", "cube in four dimensions", "three golden rectangles", "ball of cones", "linked rings", "twisted tower", "space filling pipe", "cube tree", "string saddle", "string tower", "rounded cube", "endless column", "spiral of cubes" };
enum { SL_TETRA, SL_CUBE, SL_OCTA, SL_DODECA, SL_ICOSA, SL_CUBOCTA, SL_CUTOCTA, SL_FOOTBALL, SL_RHOMBIC, SL_ICOSIDO, SL_GEODESIC, SL_KNOT, SL_MOEBIUS, SL_KLEIN, SL_SPONGE, SL_PYRAMIDS, SL_GYROID, SL_WAVE, SL_HELIX, SL_LOOPS, SL_FOURD, SL_GOLDEN, SL_CONES, SL_LINKS, SL_TWIST, SL_HILBERT, SL_TREE, SL_SADDLE, SL_STRINGS, SL_ROUND, SL_ENDLESS, SL_SPIRAL };
static const char* const SKINS[] = { "whole", "open", "faces and edges", "only edges" };
static const char* const DYES[] = { "one", "each face its own", "from below to above", "chrome" };
static const char* const LIGHTS[] = { "nothing", "the edges", "all of it" };
enum { SV_WHAT, SV_SIZE, SV_MANY, SV_POINTED, SV_TWIST, SV_THICK, SV_SKIN, SV_NEST, SV_DYE, SV_GLOW };
static const Knob SOLID[] = {
    { "what", 0, 31, 1, 0, SOLIDS },
    { "size, m", .1f, 150, .1f, 0, 0 },
    { "how many, how fine", 1, 12, 1, 0, 0 },
    { "pointed", -.6f, 1.6f, .01f, 0, 0 },
    { "twisted", -1, 1, .01f, 0, 0 },
    { "thick", .2f, 3, .01f, 0, 0 },
    { "faces", 0, 3, 1, "looks", SKINS },
    { "one inside the other", 1, 5, 1, 0, 0 },
    { "colors", 0, 3, 1, 0, DYES },
    { "glows", 0, 2, 1, 0, LIGHTS },
};
static const float PHI = 1.6180340f;
typedef std::vector<vec3> Face;
static std::vector<vec3> corners(int what) { // as far out as 1
    std::vector<vec3> p;
    auto cyc = [&](float a, float b, float c) { // with every sign, and turned over the three axes
        for (int s = 0; s < 8; s++) {
            if ((!a && s & 1) || (!b && s & 2) || (!c && s & 4)) continue;
            const float x = s & 1 ? -a : a, y = s & 2 ? -b : b, z = s & 4 ? -c : c;
            p.push_back(V(x, y, z)), p.push_back(V(y, z, x)), p.push_back(V(z, x, y));
        }
    };
    auto between = [&](float t) { // points on the edges of what is there already
        const std::vector<vec3> q = p;
        float d = 1e9f;
        for (size_t i = 1; i < q.size(); i++) d = tmin(d, len(q[i] - q[0]));
        p.clear();
        for (size_t i = 0; i < q.size(); i++)
            for (size_t j = 0; j < q.size(); j++)
                if (i != j && len(q[i] - q[j]) < d * 1.01f && (t != .5f || i < j)) p.push_back(mix(q[i], q[j], t));
    };
    if (what == SL_TETRA) p = { V(1, 1, 1), V(1, -1, -1), V(-1, 1, -1), V(-1, -1, 1) };
    else if (what == SL_CUBE) for (int s = 0; s < 8; s++) p.push_back(V(s & 1 ? 1.0f : -1.0f, s & 2 ? 1.0f : -1.0f, s & 4 ? 1.0f : -1.0f));
    else if (what == SL_OCTA) cyc(1, 0, 0);
    else if (what == SL_DODECA) {
        p = corners(SL_CUBE);
        for (vec3& q : p) q = q * sqrtf(3.0f);
        cyc(0, 1 / PHI, PHI);
    } else if (what == SL_CUBOCTA) cyc(0, 1, 1);
    else if (what == SL_CUTOCTA) cyc(0, 1, 2), cyc(0, 2, 1);
    else if (what == SL_RHOMBIC) {
        p = corners(SL_CUBE);
        for (vec3& q : p) q = q * sqrtf(3.0f);
        cyc(2, 0, 0);
    } else {
        cyc(0, 1, PHI);
        if (what == SL_FOOTBALL) between(1 / 3.0f);
        if (what == SL_ICOSIDO) between(.5f);
    }
    float far_ = 0;
    for (const vec3& q : p) far_ = tmax(far_, len(q));
    for (vec3& q : p) q = q * (1 / far_);
    return p;
}
static std::vector<Face> facesOf(const std::vector<vec3>& p) { // of a body without dents: every plane that has all the corners on one side
    std::vector<Face> out;
    std::vector<vec3> seen;
    const int n = (int)p.size();
    for (int i = 0; i < n; i++)
        for (int j = i + 1; j < n; j++)
            for (int k = j + 1; k < n; k++) {
                vec3 q = cross(p[j] - p[i], p[k] - p[i]);
                if (len(q) < 1e-5f) continue;
                q = norm(q);
                float d = dot(q, p[i]);
                if (d < 0) q = -q, d = -d;
                bool good = d > 1e-3f;
                for (int e = 0; e < n && good; e++) good = dot(q, p[e]) < d + 1e-3f;
                for (size_t e = 0; e < seen.size() && good; e++) good = dot(seen[e], q) < .9995f;
                if (!good) continue;
                seen.push_back(q);
                Face f;
                vec3 c = V(0, 0, 0);
                for (const vec3& e : p) if (dot(q, e) > d - 1e-3f) f.push_back(e), c = c + e;
                c = c * (1.0f / f.size());
                const vec3 x = norm(f[0] - c), y = cross(q, x);
                std::sort(f.begin(), f.end(), [&](const vec3& a, const vec3& b) { return atan2f(dot(a - c, y), dot(a - c, x)) < atan2f(dot(b - c, y), dot(b - c, x)); });
                out.push_back(f);
            }
    return out;
}
static vec3 middle(const Face& f) {
    vec3 c = V(0, 0, 0);
    for (const vec3& p : f) c = c + p;
    return c * (1.0f / f.size());
}
static void onFace(std::vector<Face>& f) { // put it down on its widest face
    size_t best = 0;
    for (size_t i = 1; i < f.size(); i++) if (f[i].size() > f[best].size()) best = i;
    const vec3 n = norm(middle(f[best])), z = norm(cross(n, fabsf(n.y) < .9f ? UP : EX)), x = cross(z, n);
    for (Face& g : f) for (vec3& p : g) p = V(dot(p, x), -dot(p, n), -dot(p, z));
}
static vec3 shine(vec3 n, vec3 sky, vec3 ground) { // polished metal without a sharp horizon, which corners of triangles could not follow
    n = norm(n + V(0, 1e-6f, 0));
    const float t = n.y + .10f * n.x;
    return mix(mix(ground * .55f, ground, smooth(-1, -.2f, t)), mix(mix(sky, V(1, 1, 1), .75f), sky, smooth(.15f, .8f, t)), smooth(-.32f, .22f, t));
}
struct Look { // how geometry is drawn
    Mold& m;
    bool fine;
    int skin, dye, glow;
    float thick;
    vec3 A, B, C;
    int n(int a, int b) const { return fine ? a : b; }
    vec3 at(int i, vec3 p, vec3 nn) const { // the color of part i. p: from -1 to 1
        if (dye == 1) return (i % 3 == 0 ? A : i % 3 == 1 ? B : C) * (1 - .06f * (i / 3 % 3));
        if (dye == 2) return p.y < 0 ? mix(A, B, clampf(p.y + 1, 0, 1)) : mix(B, C, clampf(p.y, 0, 1));
        if (dye == 3) return shine(nn, A, B);
        return A;
    }
};
static void solidFaces(const Look& k, const std::vector<Face>& f, float pointed, float twist, float size) { // these faces, around 0
    auto W = [&](vec3 p) { const float a = twist * 1.6f * p.y / size, c = cosf(a), s = sinf(a); return V(p.x * c + p.z * s, p.y, p.z * c - p.x * s); };
    const int cut = fabsf(twist) > .01f ? k.n(6, 3) : 1;
    auto flat = [&](vec3 a, vec3 b, vec3 c, vec3 d, int id, vec3 out, float shade) { // finer where it has to bend
        vec3 n0 = cross(c - a, d - b);
        n0 = norm(dot(n0, out) < 0 ? -n0 : n0);
        const vec3 t1 = norm(cross(fabsf(n0.y) < .9f ? UP : EX, n0)) * (size * .01f), t2 = cross(n0, t1);
        auto N = [&](vec3 q) { return norm(cross(W(q + t1) - W(q - t1), W(q + t2) - W(q - t2))); };
        if (cut > 1) {
            for (int j = 0; j < cut; j++)
                for (int i = 0; i < cut; i++) {
                    auto Q = [&](int u, int v) { return mix(mix(a, b, u / (float)cut), mix(d, c, u / (float)cut), v / (float)cut); };
                    const vec3 q0 = Q(i, j), q1 = Q(i + 1, j), q2 = Q(i + 1, j + 1), q3 = Q(i, j + 1), mid = (q0 + q1 + q2 + q3) * .25f;
                    soft4(k.m, W(q0), W(q1), W(q2), W(q3), N(q0), N(q1), N(q2), N(q3), k.at(id, W(mid) * (1 / size), N(mid)) * shade);
                }
            return;
        }
        for (int j = 0; j < cut; j++)
            for (int i = 0; i < cut; i++) {
                auto P = [&](int u, int v) { return W(mix(mix(a, b, u / (float)cut), mix(d, c, u / (float)cut), v / (float)cut)); };
                const vec3 p0 = P(i, j), p1 = P(i + 1, j), p2 = P(i + 1, j + 1), p3 = P(i, j + 1), mid = (p0 + p1 + p2 + p3) * .25f, o = W(out + mid) - W(mid);
                const vec3 nn = len(cross(p1 - p0, p2 - p0)) > 1e-9f ? norm(cross(p1 - p0, p2 - p0)) : norm(cross(p2 - p0, p3 - p0) + V(0, 1e-9f, 0));
                k.m.quad(p0, p1, p2, p3, k.at(id, mid * (1 / size), dot(nn, o) < 0 ? -nn : nn) * shade, o);
            }
    };
    const float edge = .022f * k.thick * size;
    k.m.glow = k.glow == 2;
    if (k.skin != 3)
        for (size_t i = 0; i < f.size(); i++) {
            const Face& g = f[i];
            const int n = (int)g.size();
            const vec3 c = middle(g), o = norm(c), q = norm(cross(g[1] - g[0], g[2] - g[0])), nn = dot(q, o) < 0 ? -q : q;
            float R = 0;
            for (const vec3& p : g) R += len(p - c) / n;
            const vec3 tip = c + nn * (pointed * R);
            const bool spiky = fabsf(pointed) > .01f;
            const int id = k.dye == 1 && n != 3 ? n - 3 + (int)i * (n == 4) : (int)i;
            if (k.skin == 1 && !spiky) { // a rim, and what one sees of its thickness
                const float in = clampf(1 - .26f * k.thick, .12f, .94f), deep = .05f * size * tmin(1.6f, k.thick);
                for (int j = 0; j < n; j++) {
                    const vec3 a = g[j], b = g[(j + 1) % n], a1 = mix(c, a, in), b1 = mix(c, b, in), away = c - (a + b) * .5f;
                    flat(a, b, b1, a1, id, nn, 1);
                    flat(a1, b1, b1 - nn * deep, a1 - nn * deep, id, away, .78f);
                    flat(a * (1 - deep / size), b * (1 - deep / size), b1 - nn * deep, a1 - nn * deep, id, -nn, .62f);
                }
                continue;
            }
            for (int j = 0; j < n; j++) {
                const vec3 a = g[j], b = g[(j + 1) % n];
                if (spiky) { const vec3 s = cross(b - a, tip - a); flat(a, b, tip, tip, k.dye == 1 ? (int)i + j : id, dot(s, nn) < 0 ? -s : s, 1); }
                else if (n == 4 && j == 0) flat(g[0], g[1], g[2], g[3], id, nn, 1);
                else if (n == 3 && j == 0) flat(g[0], g[1], g[2], g[2], id, nn, 1);
                else if (n > 4) flat(a, b, c, c, id, nn, 1);
            }
        }
    if (k.skin >= 2) {
        k.m.glow = k.glow > 0;
        std::vector<vec3> done, dots;
        auto first = [](std::vector<vec3>& l, vec3 p, float e) { for (const vec3& q : l) if (len(q - p) < e) return false; l.push_back(p); return true; };
        auto line = [&](vec3 a, vec3 b) {
            if (!first(done, (a + b) * .5f, edge * .3f)) return;
            std::vector<vec3> l;
            for (int i = 0; i <= cut; i++) l.push_back(W(mix(a, b, i / (float)cut)));
            const vec3 c = k.skin == 3 ? k.at((int)done.size(), l[0] * (1 / size), norm(a + b + V(0, 1e-5f, 0))) : k.C;
            if (!k.fine && f.size() > 90) { // too many to be round from afar: two flat strips each
                const vec3 o = norm(a + b + V(0, 1e-5f, 0)), s = norm(cross(b - a, o)) * edge;
                for (int g = -1; g <= 1; g += 2) k.m.quad(W(a) - s, W(b) - s, W(b) + s, W(a) + s, c, o * (float)g);
                return;
            }
            hose(k.m, l, { edge }, f.size() > 90 ? 6 : k.n(8, 3), c, false);
        };
        for (const Face& g : f) {
            const int n = (int)g.size();
            for (int j = 0; j < n; j++) line(g[j], g[(j + 1) % n]), first(dots, g[j], edge * .3f);
            if (fabsf(pointed) > .01f && f.size() < 40) {
                const vec3 c = middle(g), q = norm(cross(g[1] - g[0], g[2] - g[0]));
                float R = 0;
                for (const vec3& p : g) R += len(p - c) / n;
                const vec3 tip = c + (dot(q, c) < 0 ? -q : q) * (pointed * R);
                for (const vec3& p : g) line(p, tip);
                first(dots, tip, edge * .3f);
            }
        }
        if (k.fine || dots.size() < 90) for (const vec3& p : dots) orb(k.m, W(p), edge * 1.75f, k.n(dots.size() > 60 ? 6 : 12, 4), k.n(dots.size() > 60 ? 4 : 8, 3), [&](vec3 d) { return k.dye == 3 ? shine(d, k.A, k.B) : k.B; });
    }
    k.m.glow = false;
}
template <class PF> static void loopOf(const Look& k, const PF& P, float R, int n, int rows, int parts) { // a tube along a line that ends where it began
    std::vector<vec3> p(rows + 1), x(rows + 1), y(rows + 1);
    for (int i = 0; i <= rows; i++) p[i] = P(i % rows / (float)rows);
    vec3 d0 = V(0, 0, 0);
    for (int i = 0; i <= rows; i++) {
        const vec3 d = norm(p[(i + 1) % rows] - p[(i + rows - 1) % rows]);
        if (!i) d0 = d;
        const vec3 s = i ? x[i - 1] - d * dot(x[i - 1], d) : cross(d, fabsf(d.y) < .9f ? UP : EX);
        x[i] = norm(s), y[i] = cross(d, x[i]);
    }
    const float off = atan2f(dot(x[rows], y[0]), dot(x[rows], x[0])); // it came round a little turned: spread that over the whole way
    k.m.glow = k.glow > 0;
    net(
        k.m, n, rows, true, BODY,
        [&](float u, float v) { const int i = (int)(v * rows + .5f); const float a = 2 * PI * u - off * v; return p[i] + (x[i] * cosf(a) + y[i] * sinf(a)) * R; },
        [&](float, float v, vec3 q, vec3 nn) { return k.at(k.dye == 1 ? (int)(v * parts * .999f) : 0, q, nn); });
    k.m.glow = false;
}
static float gyroidAt(vec3 p) { // how far it is, more or less
    const float sx = sinf(p.x), cx = cosf(p.x), sy = sinf(p.y), cy = cosf(p.y), sz = sinf(p.z), cz = cosf(p.z);
    const vec3 g = V(cx * cy - sz * sx, cy * cz - sx * sy, cz * cx - sy * sz);
    return (sx * cy + sy * cz + sz * cx) / tmax(.55f, len(g));
}
static void hilbert(std::vector<vec3>& o, int order) { // through every room of a cube, 2^order to a side, one after the other
    const u32 n = 1u << (3 * order);
    for (u32 h = 0; h < n; h++) { // Skilling: from a number to its place
        u32 X[3] = { 0, 0, 0 };
        for (int b = 0; b < order * 3; b++) X[b % 3] |= (h >> (order * 3 - 1 - b) & 1) << (order - 1 - b / 3);
        u32 t = X[2] >> 1;
        for (int i = 2; i > 0; i--) X[i] ^= X[i - 1];
        X[0] ^= t;
        for (u32 Q = 2; Q != 1u << order; Q <<= 1) {
            const u32 P = Q - 1;
            for (int i = 2; i >= 0; i--)
                if (X[i] & Q) X[0] ^= P;
                else t = (X[0] ^ X[i]) & P, X[0] ^= t, X[i] ^= t;
        }
        o.push_back(V((float)X[0], (float)X[1], (float)X[2]) * (2.0f / ((1 << order) - 1)) - V(1, 1, 1));
    }
}
static void solid(const Made& q, Mold& out, bool fine) {
    const float* v = q.v;
    const int what = (int)v[SV_WHAT], many = (int)v[SV_MANY], nest = (int)v[SV_NEST];
    const float point = v[SV_POINTED], twist = v[SV_TWIST], T = v[SV_THICK];
    const u32 sd = q.seed;
    const vec3 A = q.c[0], B = q.c[1], C = q.c[2];
    Mold m;
    m.keep = out.keep;
    const Look k = { m, fine, (int)v[SV_SKIN], (int)v[SV_DYE], (int)v[SV_GLOW], T, A, B, C };
    const bool glow = k.glow > 0;
    auto S = [&](int i, int j) { return spot(i, j, 6, sd); };
    auto cube = [&](vec3 c, vec3 X, vec3 Y, vec3 Z, int id) { // half of it each way
        const vec3 e[3] = { X, Y, Z };
        for (int s = 0; s < 6; s++) { const vec3 o = e[s / 2] * (s & 1 ? 1.0f : -1.0f), a = e[(s / 2 + 1) % 3], b = e[(s / 2 + 2) % 3]; m.quad(c + o - a - b, c + o + a - b, c + o + a + b, c + o - a + b, k.at(k.dye == 1 ? id + s / 2 * (what != SL_TREE) : id, c + o, norm(o)), o); }
    };
    if (what <= SL_GEODESIC) {
        std::vector<Face> f;
        if (what == SL_GEODESIC) {
            const std::vector<vec3>& p = icoBall(many < 3 ? 1 : 2);
            for (size_t i = 0; i + 2 < p.size(); i += 3) f.push_back({ norm(p[i]), norm(p[i + 1]), norm(p[i + 2]) });
        } else f = facesOf(corners(what)), onFace(f);
        for (int j = 0; j < nest; j++) { // the next one stands in the last one, turned the other way
            const float s = powf(.60f, (float)j), a = j * .5f;
            std::vector<Face> g = f;
            for (Face& e : g) for (vec3& p : e) { p = p * s; if (j) p = V(p.x * cosf(a) + p.z * sinf(a), p.y, p.z * cosf(a) - p.x * sinf(a)); }
            Look l = { m, fine, k.skin, k.dye, k.glow, T, j % 3 == 1 ? B : j % 3 == 2 ? C : A, j % 3 == 1 ? C : j % 3 == 2 ? A : B, j % 3 == 1 ? A : j % 3 == 2 ? B : C };
            solidFaces(l, g, point, twist, s);
        }
    } else if (what == SL_KNOT) {
        static const int K[][2] = { { 2, 3 }, { 2, 5 }, { 3, 4 }, { 3, 5 }, { 2, 7 }, { 4, 5 }, { 3, 7 }, { 5, 6 }, { 5, 7 }, { 3, 8 }, { 7, 8 }, { 5, 9 } };
        const int a = K[(many - 1) % 12][0], b = K[(many - 1) % 12][1];
        loopOf(k, [&](float t) { const float u = 2 * PI * t * a, w = 2 * PI * t * b, R = .68f + .30f * cosf(w); return V(cosf(u) * R, sinf(u) * R, .30f * sinf(w)); }, .30f * T / (a + 1.3f), fine ? 18 : 5, fine ? 90 + 40 * a : 50 + 18 * a, a * b);
    } else if (what == SL_MOEBIUS) { // a flat bar bent round, with half a turn or more in it
        const int rows = fine ? 180 : 60;
        const float w = .30f, th = .035f * T;
        m.glow = glow;
        for (int i = 0; i < rows; i++)
            for (int s = 0; s < 4; s++) {
                auto P = [&](int j, int e) {
                    const float a = 2 * PI * j / rows, h = a * many * .5f + twist * PI;
                    const vec3 d = V(cosf(a), 0, sinf(a)), x = d * cosf(h) + UP * sinf(h), y = UP * cosf(h) - d * sinf(h);
                    return d * .72f + x * (e == 0 || e == 3 ? -w : w) + y * (e < 2 ? -th : th);
                };
                const vec3 a = P(i, s), b = P(i, (s + 1) % 4), c = P(i + 1, (s + 1) % 4), d = P(i + 1, s), o = (P(i, 0) + P(i, 1) + P(i, 2) + P(i, 3)) * .25f, mid = (a + b + c + d) * .25f, nn = (a + b) * .5f - o;
                const bool face = s % 2 == 0;
                if (k.skin && k.skin < 3 && face && i % 6 > 3) continue;
                const vec3 o1 = (P(i + 1, 0) + P(i + 1, 1) + P(i + 1, 2) + P(i + 1, 3)) * .25f, n0 = norm(nn), n1 = norm((c + d) * .5f - o1);
                soft4(m, a, b, c, d, n0, n0, n1, n1, k.dye == 0 ? (face ? A : B) : k.at(k.dye == 1 ? i * 12 / rows : 0, mid, n0));
                if (k.skin && k.skin < 3 && face && (i % 6 == 0 || i % 6 == 3)) { const bool end = i % 6 == 3; const vec3 e = end ? c : b, g = end ? d : a, e1 = P(i + end, (s + 3) % 4), g1 = P(i + end, (s + 2) % 4); if (s == 0) m.quad(g, e, g1, e1, B, end ? c - b : b - c); }
            }
        m.glow = false;
    } else if (what == SL_KLEIN) {
        const int nu = fine ? 90 : 45, nv = fine ? 28 : 9;
        auto P = [&](int i, int j) {
            const float u = 2 * PI * i / nu, w = 2 * PI * j / nv, r = 4 * (1 - cosf(u) * .5f), x = u < PI ? 6 * cosf(u) * (1 + sinf(u)) + r * cosf(u) * cosf(w) : 6 * cosf(u) * (1 + sinf(u)) + r * cosf(w + PI), y = 16 * sinf(u) + (u < PI ? r * sinf(u) * cosf(w) : 0);
            return V(x, -y, r * sinf(w)) * (1 / 22.0f);
        };
        m.glow = glow;
        for (int i = 0; i < nu; i++) {
            if (k.skin && (fine ? i % 4 > 1 + (T > 1.5f) : i % 2)) continue; // cut into hoops, or one would never see that it goes through itself
            vec3 mid = V(0, 0, 0);
            for (int j = 0; j < nv; j++) mid = mid + P(i, j) * (1.0f / nv);
            for (int j = 0; j < nv; j++) {
                auto N = [&](int a, int b) { const vec3 z = cross(P(a, b + 1) - P(a, b - 1), P(a + 1, b) - P(a - 1, b)); return norm(dot(z, P(a, b) - mid) < 0 ? -z : z); };
                const vec3 a = P(i, j), b = P(i, j + 1), c = P(i + 1, j + 1), d = P(i + 1, j), na = N(i, j), nb = N(i, j + 1), nc = N(i + 1, j + 1), nd = N(i + 1, j);
                const vec3 col = k.at(k.dye == 1 ? i / 4 : 0, a, na);
                soft4(m, a, b, c, d, na, nb, nc, nd, col);
                if (k.skin) soft4(m, a - na * .008f, b - nb * .008f, c - nc * .008f, d - nd * .008f, -na, -nb, -nc, -nd, col * .7f);
            }
        }
        m.glow = false;
    } else if (what == SL_SPONGE) {
        const int lv = many < 3 ? 1 : 2, n = lv == 1 ? 3 : 9;
        auto full = [&](int x, int y, int z) {
            if (x < 0 || y < 0 || z < 0 || x >= n || y >= n || z >= n) return false;
            for (int e = 0; e < lv; e++, x /= 3, y /= 3, z /= 3) if ((x % 3 == 1) + (y % 3 == 1) + (z % 3 == 1) > 1) return false;
            return true;
        };
        const float h = 1.0f / n;
        auto W = [&](vec3 p) { const float a = twist * p.y, c = cosf(a), s = sinf(a); return V(p.x * c + p.z * s, p.y, p.z * c - p.x * s); };
        static const int D[6][3] = { { 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 }, { 0, 0, 1 }, { 0, 0, -1 } };
        m.glow = k.glow == 2;
        for (int i = 0; i < n * n * n; i++) {
            const int x = i % n, y = i / n % n, z = i / n / n;
            if (!full(x, y, z)) continue;
            const vec3 c = V((float)x, (float)y, (float)z) * (2 * h) - V(1, 1, 1) * (1 - h);
            for (int s = 0; s < 6; s++) {
                const int X = x + D[s][0], Y = y + D[s][1], Z = z + D[s][2];
                if (full(X, Y, Z)) continue;
                const vec3 o = V((float)D[s][0], (float)D[s][1], (float)D[s][2]), a = V(o.y, o.z, o.x) * h, b = V(o.z, o.x, o.y) * h, f = c + o * h;
                const bool in = X >= 0 && Y >= 0 && Z >= 0 && X < n && Y < n && Z < n;
                const float deep = in ? 1 - tmax(fabsf(f.x), tmax(fabsf(f.y), fabsf(f.z))) : 0;
                m.glow = k.glow == 2 || (glow && in);
                m.quad(W(f - a - b), W(f + a - b), W(f + a + b), W(f - a + b), k.dye == 1 ? (in ? mix(B, C, clampf(deep * 2.4f, 0, 1)) : A) : k.dye == 0 ? A * (in ? 1 - .55f * deep : 1) : k.at(0, f, o), W(f + o) - W(f));
            }
        }
        m.glow = false;
    } else if (what == SL_PYRAMIDS) {
        std::vector<vec3> p = { V(0, 0, 0) };
        const int lv = tmin(many, 5) - (!fine && many > 4);
        const vec3 e[4] = { V(0, .943f, 0), V(.943f, -.333f, 0), V(-.4714f, -.333f, .8165f), V(-.4714f, -.333f, -.8165f) };
        float s = 1;
        for (int i = 0; i < lv - 1; i++) {
            std::vector<vec3> o;
            s *= .5f;
            for (const vec3& c : p) for (const vec3& d : e) o.push_back(c + d * s);
            p = o;
        }
        m.glow = glow;
        for (size_t i = 0; i < p.size(); i++)
            for (int f = 0; f < 4; f++) {
                const vec3 a = p[i] + e[(f + 1) % 4] * s, b = p[i] + e[(f + 2) % 4] * s, c = p[i] + e[(f + 3) % 4] * s, nn = -norm(e[f]);
                m.tri(a, b, c, k.at(k.dye == 1 ? f : 0, (a + b + c) * (1 / 3.0f), nn), nn);
            }
        m.glow = false;
    } else if (what == SL_GYROID) {
        const bool ball = k.skin != 0;
        const float w = ball ? 2.4f + .5f * tmin(many, 4) : PI / .97f * (many < 6 ? 1 : 1.5f), th = tmax(clampf(.42f * T, .32f, .85f), .105f * w); // a cube holds the pattern once, or one and a half times
        const vec3 off = ball ? V(S(1, 1), S(1, 2), S(1, 3)) * .6f : V(PI / 4, PI / 4, PI / 4); // so that the corners of a cube are air, not crumbs
        m.glow = k.glow == 2;
        clayOf(m, V(-1.06f, -1.06f, -1.06f), V(1.06f, 1.06f, 1.06f), fine ? 13500 : 2100, fine ? .07f : .15f, .10f, .20f,
            [&](vec3 p, float) {
                const float g = (fabsf(gyroidAt(p * w + off)) - th) / w, c = ball ? len(p) - 1 : tmax(fabsf(p.x), tmax(fabsf(p.y), fabsf(p.z))) - .97f;
                const float h = clampf(.5f + .5f * (g - c) / .07f, 0, 1); // where they meet the edge is round
                return lerpf(c, g, h) + .07f * h * (1 - h);
            },
            [&](vec3 p, vec3 nn, float open_) {
                const float g = gyroidAt(p * w + off);
                const float cut = smooth(-.075f, -.03f, ball ? len(p) - 1 : tmax(fabsf(p.x), tmax(fabsf(p.y), fabsf(p.z))) - .97f);
                return (k.dye == 1 ? mix(g > 0 ? A : B, C, cut) : k.at(0, p, nn)) * (.72f + .28f * open_);
            });
        m.glow = false;
    } else if (what == SL_WAVE) { // a ball that rings like a bell
        const int a = many, b = tmax(1, many / 2 + 1);
        m.glow = glow;
        net(
            m, fine ? 110 : 40, fine ? 64 : 24, true, BODY,
            [&](float u, float t) {
                const float h = 2 * PI * u, z = PI * (t - .5f), w = cosf(a * h + twist * 4 * z) * powf(cosf(z) > 0 ? cosf(z) : 0, 1.4f) * cosf(b * z * 2), R = .68f + .30f * clampf(.5f + point, .1f, 1) * w;
                return V(cosf(h) * cosf(z), sinf(z), sinf(h) * cosf(z)) * R;
            },
            [&](float, float, vec3 p, vec3 nn) { const float R = len(p); return k.dye == 1 || k.dye == 0 ? (R > .68f ? mix(A, B, smooth(.68f, .92f, R)) : mix(A, k.dye ? C : A * .5f, smooth(.68f, .44f, R))) : k.at(0, p, nn); });
        m.glow = false;
    } else if (what == SL_HELIX) {
        const float turns = .5f + .5f * many, R = .30f, way = twist < 0 ? -1.0f : 1.0f;
        const int rows = (int)((fine ? 26 : 9) * turns) + 4, rung = (int)(10 * turns);
        auto P = [&](int s, float t) { const float a = way * 2 * PI * turns * t + s * 2.4f; return V(cosf(a) * R, 2 * t - 1, sinf(a) * R); };
        for (int s = 0; s < 2; s++) {
            std::vector<vec3> l;
            for (int i = 0; i <= rows; i++) l.push_back(P(s, i / (float)rows));
            m.glow = k.glow == 2;
            net(m, fine ? 10 : 4, rows, true, BODY, [&](float u, float t) { const vec3 c = P(s, t), d = norm(P(s, t + .002f) - P(s, t - .002f)), x = norm(cross(d, UP)), y = cross(d, x); const float a = 2 * PI * u; return c + (x * cosf(a) + y * sinf(a)) * (.036f * T); }, [&](float, float, vec3 p, vec3 nn) { return k.dye > 1 ? k.at(s, p, nn) : s ? B : A; });
        }
        m.glow = glow;
        for (int i = 0; i < rung; i++) {
            const float t = (i + .5f) / rung;
            const vec3 a = P(0, t), b = P(1, t), c = (a + b) * .5f;
            const bool sw = S(i, 1) < .5f;
            bar(m, a, c, .016f * T, fine ? 7 : 3, k.dye == 1 ? (sw ? C : A) : C), bar(m, c, b, .016f * T, fine ? 7 : 3, k.dye == 1 ? (sw ? B : C * .6f) : C);
        }
        m.glow = false;
    } else if (what == SL_LOOPS) {
        const int a = many + 1, b = many + 2, c = 2 * many + 3;
        loopOf(k, [&](float t) { const float w = 2 * PI * t; return V(sinf(a * w + .5f + twist) * .9f, sinf(b * w) * .9f, sinf(c * w + .9f) * .9f * clampf(.55f + point * .3f, .1f, 1)); }, .032f * T, fine ? 9 : 3, tmin(fine ? 60 * (many + 3) : 28 * (many + 3), fine ? 720 : 400), 3 * a);
    } else if (what == SL_FOURD) { // the sixteen corners of a cube with one direction more, turned there and drawn with perspective
        vec3 p[16];
        const float a = .35f + twist * PI, ca = cosf(a), sa = sinf(a);
        for (int i = 0; i < 16; i++) {
            const float x = i & 1 ? 1.0f : -1.0f, y = i & 2 ? 1.0f : -1.0f, z = i & 4 ? 1.0f : -1.0f, w = i & 8 ? 1.0f : -1.0f, x1 = x * ca - w * sa, w1 = x * sa + w * ca, s = 1.0f / (3.1f - w1);
            p[i] = V(x1, y, z) * s;
        }
        const float R = .018f * T;
        m.glow = glow;
        for (int i = 0; i < 16; i++)
            for (int b = 0; b < 4; b++) {
                const int j = i ^ (1 << b);
                if (j < i) continue;
                rod(m, p[i], p[j], R * (.6f + .9f * len(p[i])), R * (.6f + .9f * len(p[j])), fine ? 10 : 4, b == 3 ? C : k.at(k.dye == 1 ? (i & 8 ? 1 : 0) : 0, p[i], norm(p[i])));
            }
        m.glow = k.glow == 2;
        for (int i = 0; i < 16; i++) orb(m, p[i], R * 2.1f * (.6f + .9f * len(p[i])), fine ? 16 : 6, fine ? 11 : 4, [&](vec3 d) { return k.dye == 3 ? shine(d, A, B) : B; });
        if (k.skin == 2 || k.skin == 1) for (int f = 0; f < 3; f++) for (int g = 0; g < 2; g++) { const int u = 1 << f, w = 1 << (f + 1) % 3, o = g ? 1 << (f + 2) % 3 : 0; const vec3 n = p[o] + p[o | u | w]; m.quad(p[o] * .97f, p[o | u] * .97f, p[o | u | w] * .97f, p[o | w] * .97f, A * .8f, n); m.quad(p[o] * .95f, p[o | u] * .95f, p[o | u | w] * .95f, p[o | w] * .95f, A * .6f, -n); }
        m.glow = false;
    } else if (what == SL_GOLDEN) { // no two of them are linked, and yet the three cannot be pulled apart
        const float a = .52f, b = a * PHI, w = .11f * tmin(1.7f, T), th = .035f;
        for (int i = 0; i < 3; i++) {
            auto R = [&](vec3 p) { return i == 0 ? p : i == 1 ? V(p.y, p.z, p.x) : V(p.z, p.x, p.y); };
            const vec3 col = i == 0 ? A : i == 1 ? B : C;
            m.glow = glow;
            for (int s = -1; s <= 1; s += 2) {
                auto put = [&](vec3 c, vec3 h) { const vec3 e[3] = { V(h.x, 0, 0), V(0, h.y, 0), V(0, 0, h.z) }; for (int f = 0; f < 6; f++) { const vec3 o = e[f / 2] * (f & 1 ? 1.0f : -1.0f), x = e[(f / 2 + 1) % 3], y = e[(f / 2 + 2) % 3], nn = R(norm(o)); m.quad(R(c + o - x - y), R(c + o + x - y), R(c + o + x + y), R(c + o - x + y), k.dye == 3 ? shine(nn, mix(col, V(1, 1, 1), .3f), col * .4f) : col, nn); } };
                put(V(0, s * (a - w * .5f), 0), V(b, w * .5f, th)), put(V(s * (b - w * .5f), 0, 0), V(w * .5f, a - w, th));
            }
            if (k.skin == 2) for (int s = 0; s < 4; s++) orb(m, R(V(s & 1 ? b : -b, s & 2 ? a : -a, 0)), .055f, fine ? 14 : 6, fine ? 9 : 4, [&](vec3) { return col; });
        }
        m.glow = false;
        tilt(m, .5f, .35f);
    } else if (what == SL_CONES) { // set out like the seeds of a sunflower
        const int n = 30 + 25 * many;
        const float s = 1.72f / sqrtf((float)n), H = clampf(.45f + point * .55f, .05f, 1.4f);
        orb(m, V(0, 0, 0), .56f, fine ? 30 : 12, fine ? 20 : 8, [&](vec3) { return C; });
        m.glow = glow;
        for (int i = 0; i < n; i++) {
            const float y = 1 - 2 * (i + .5f) / n, r_ = sqrtf(1 - y * y);
            const vec3 d = V(cosf(i * GOLD) * r_, y, sinf(i * GOLD) * r_), col = k.dye == 1 ? (i % 8 < 3 ? A : i % 8 < 6 ? B : mix(A, B, .5f)) : k.dye == 0 ? mix(A, B, .5f + .5f * y) : k.at(i, d, d);
            const Axes f = axes(d);
            const int sides = fine ? 7 : 3;
            const vec3 tip = d * (.55f + H * .5f) + f.x * (twist * .3f), nn = norm(d + V(1e-6f, 0, 0));
            for (int e = 0; e < sides; e++) { const vec3 a = d * .54f + f.at(2 * PI * e / sides) * (s * .27f * tmin(1.5f, T)), b = d * .54f + f.at(2 * PI * (e + 1) / sides) * (s * .27f * tmin(1.5f, T)); m.tri(a, b, tip, col, (a + b) * .5f - nn * .54f); }
        }
        m.glow = false;
    } else if (what == SL_LINKS) {
        const int n = tmax(3, many * 2);
        const float R = .72f, r = tmin(.62f, 2.9f / n), th = tmin(.075f * T, .16f) * tmin(1.0f, 6.0f / n);
        for (int i = 0; i < n; i++) {
            const float a = 2 * PI * i / n, h = i % 2 ? .78f : -.78f;
            const vec3 d = V(cosf(a), sinf(a), 0), t = V(-sinf(a), cosf(a), 0), w = norm(d * cosf(h) + EZ * sinf(h));
            m.glow = glow;
            donut(m, d * R, t, w, r, th, fine ? 44 : 14, fine ? 12 : 5, [&](vec3 nn) { return k.dye == 3 ? shine(nn, A, B) : k.dye == 0 ? A : k.dye == 1 ? (i % 3 == 0 ? A : i % 3 == 1 ? B : C) : k.at(0, d, nn); });
        }
        m.glow = false;
    } else if (what == SL_TWIST) { // floors, each one turned a little further than the one below
        const int n = 8 + 3 * many, sides = 3 + (int)(S(3, 3) * 0) + (nest > 1 ? nest - 1 : 1);
        for (int i = 0; i < n; i++) {
            const float t = i / (n - 1.0f), h0 = 3.2f * i / n, h1 = h0 + 3.2f / n * (k.skin == 0 ? 1.0f : .62f), a = twist * 3.4f * t, R = .52f * lerpf(1, 1 - .55f * clampf(point, -.6f, 1.5f), t);
            auto P = [&](int e, float s) { return round_(a + 2 * PI * e / sides) * (R * s); };
            const vec3 c = V(0, h0 / 1.6f - 1, 0);
            m.glow = k.glow == 2 || (glow && i % 4 == 0);
            for (int e = 0; e < sides; e++) {
                const vec3 p = P(e, 1), q0 = P(e + 1, 1), o = p + q0;
                const vec3 col = k.dye == 1 ? (i % 3 == 0 ? A : i % 3 == 1 ? B : C) : k.dye == 0 ? (i % 2 ? A : A * .88f) : k.at(0, c, norm(o));
                m.quad(p + UP * h0, q0 + UP * h0, q0 + UP * h1, p + UP * h1, col, o);
                m.tri(UP * h1, p + UP * h1, q0 + UP * h1, col * .96f, UP), m.tri(UP * h0, p + UP * h0, q0 + UP * h0, col * .7f, -UP);
                if (k.skin && i + 1 < n) m.quad(P(e, .55f) + UP * h1, P(e + 1, .55f) + UP * h1, P(e + 1, .55f) + UP * (3.2f * (i + 1) / n), P(e, .55f) + UP * (3.2f * (i + 1) / n), B, o);
            }
        }
        m.glow = false;
    } else if (what == SL_HILBERT) {
        std::vector<vec3> all, p;
        hilbert(all, many < 3 ? 1 : many < 6 ? 2 : 3);
        for (size_t i = 0; i < all.size(); i++) if (!i || i + 1 == all.size() || len(all[i] - all[i - 1] - (all[i + 1] - all[i])) > 1e-3f) p.push_back(all[i]); // only where it bends
        const float R = (many < 3 ? .20f : many < 6 ? .10f : .045f) * T * .8f;
        m.glow = glow;
        for (size_t i = 0; i + 1 < p.size(); i++) {
            const float t = i / (float)p.size();
            const vec3 d = norm(p[i + 1] - p[i]), x = norm(cross(d, fabsf(d.y) < .5f ? UP : EX)), y = cross(d, x);
            const vec3 a = p[i] - d * R, b = p[i + 1] + d * (i + 2 == p.size() ? R : -R), dye = k.dye == 1 ? ((int)(t * 12) % 3 == 0 ? A : (int)(t * 12) % 3 == 1 ? B : C) : k.dye == 0 ? A : k.at(0, k.dye == 2 ? V(0, t * 2 - 1, 0) : p[i], y);
            for (int s = 0; s < 4; s++) { if (!fine && many > 5 && dot(s % 2 ? y : x, a + b) * (s < 2 ? 1 : -1) < 0) continue; // from afar only the sides that look out
                const vec3 o = s == 0 ? x : s == 1 ? y : s == 2 ? -x : -y, w = s % 2 ? x : y; m.quad(a + o * R - w * R, b + o * R - w * R, b + o * R + w * R, a + o * R + w * R, k.dye == 3 ? k.at(0, a, o) : dye, o); }
            if (fine || !i) m.quad(a - x * R - y * R, a + x * R - y * R, a + x * R + y * R, a - x * R + y * R, dye, -d);
            if (fine || i + 2 == p.size()) m.quad(b - x * R - y * R, b + x * R - y * R, b + x * R + y * R, b - x * R + y * R, dye, d);
        }
        m.glow = false;
    } else if (what == SL_TREE) { // on every cube two smaller ones, and so on
        const int deep = tmin(many, fine ? 9 : 8);
        std::function<void(vec3, vec3, vec3, vec3, float, int)> grow_ = [&](vec3 o, vec3 x, vec3 u, vec3 z, float s, int d) {
            m.glow = k.glow == 2 || (glow && d + 1 >= many);
            const float t = d / tmax(1.0f, many - 1.0f);
            const vec3 c = o + u * (s * .5f), col = t < .5f ? mix(A, B, t * 2) : mix(B, C, t * 2 - 1), e[3] = { x * (s * .5f), u * (s * .5f), z * (s * .5f) };
            for (int f = 0; f < 6; f++) {
                if (f == 2 && d) continue; // it stands on the one below
                const vec3 out_ = e[f / 2] * (f & 1 ? 1.0f : -1.0f), a = e[(f / 2 + 1) % 3], b = e[(f / 2 + 2) % 3];
                m.quad(c + out_ - a - b, c + out_ + a - b, c + out_ + a + b, c + out_ - a + b, k.dye == 0 ? A : k.dye == 3 ? k.at(0, c, norm(out_)) : col, out_);
            }
            if (d + 1 >= deep) return;
            const float a = .785f + twist * .45f, ca = cosf(a), sa = sinf(a);
            const vec3 l = o + u * s - x * (s * .5f), lu = u * ca - x * sa, lx = x * ca + u * sa, ru = u * sa + x * ca, rx = x * sa - u * ca; // a right angle on top of it
            const vec3 lo_ = l + lx * (s * ca * .5f), ro = l + lx * (s * ca) + rx * (s * sa * .5f);
            const float q0 = clampf(point + .6f, 0, 1.6f) * .6f; // and turned out of the plane
            const vec3 z1 = z * cosf(q0) + lx * sinf(q0), x1 = lx * cosf(q0) - z * sinf(q0), z2 = z * cosf(q0) + rx * sinf(q0), x2 = rx * cosf(q0) - z * sinf(q0);
            grow_(lo_, x1, lu, z1, s * ca, d + 1), grow_(ro, x2, ru, z2, s * sa, d + 1);
        };
        grow_(V(0, 0, 0), EX, UP, EZ, .5f, 0);
        m.glow = false;
    } else if (what == SL_SADDLE || what == SL_STRINGS) { // straight lines only
        const int n = tmin(8 + 5 * many, fine ? 68 : 40);
        const float R = .010f * T, H = .55f * clampf(.8f + point, .2f, 2);
        if (what == SL_SADDLE) {
            const vec3 c[4] = { V(-.7f, H, -.7f), V(.7f, -H, -.7f), V(.7f, H, .7f), V(-.7f, -H, .7f) };
            for (int i = 0; i < 4; i++) hose(m, { c[i], c[(i + 1) % 4] }, { .028f * T }, fine ? 10 : 4, C), orb(m, c[i], .045f * T, fine ? 12 : 6, fine ? 8 : 4, [&](vec3) { return C; });
            m.glow = glow;
            for (int i = 1; i < n; i++) { const float t = i / (float)n; bar(m, mix(c[0], c[1], t), mix(c[3], c[2], t), R, fine ? 5 : 3, mix(A, k.dye ? B : A, t)), bar(m, mix(c[1], c[2], t), mix(c[0], c[3], t), R, fine ? 5 : 3, k.dye ? mix(B, A, t) : B); }
            m.glow = false;
            for (int i = 1; i < 4; i += 2) hose(m, { c[i], V(c[i].x * 1.0f, -H - .25f, c[i].z) }, { .024f * T }, fine ? 8 : 4, C), hose(m, { c[i - 1], V(c[i - 1].x, -H - .25f, c[i - 1].z) }, { .024f * T }, fine ? 8 : 4, C);
        } else {
            const float a = twist * PI * .95f + (fabsf(twist) < .05f ? 1.9f : 0);
            for (int g = 0; g < 2; g++) donut(m, UP * (g ? 1.0f : -1.0f), EX, EZ, g ? .62f : .72f, .030f * T, fine ? 48 : 16, fine ? 9 : 4, [&](vec3) { return C; });
            m.glow = glow;
            for (int i = 0; i < n; i++)
                for (int g = -1; g <= 1; g += 2) {
                    const float h = 2 * PI * i / n;
                    bar(m, V(cosf(h) * .72f, -1, sinf(h) * .72f), V(cosf(h + g * a) * .62f, 1, sinf(h + g * a) * .62f), R, fine ? 5 : 3, k.dye == 0 ? (g > 0 ? A : B) : i % 3 ? (g > 0 ? A : B) : mix(A, B, .5f));
                }
            m.glow = false;
        }
    } else if (what == SL_ROUND) {
        for (int j = 0; j < nest; j++) {
            const float s = powf(.8f, (float)j), e = clampf(.35f - point * .5f, .06f, 1.9f), a = twist * PI * .5f * (j + 1), up = .62f * (2 * (1 - powf(.8f, (float)j)) / .2f - 1 + s); // one on the other: all those below it, and half of itself
            const vec3 x = V(cosf(a), 0, sinf(a)), z = V(-sinf(a), 0, cosf(a));
            const vec3 c = V(0, up, 0), col = j % 3 == 0 ? A : j % 3 == 1 ? B : C;
            const int n = fine ? 48 : 18, rows = fine ? 28 : 10;
            m.glow = glow;
            net(
                m, n, rows, true, BODY,
                [&](float u, float t) { const float h = 2 * PI * u, w = PI * (t - .5f), cw = tmax(0.0f, cosf(w)); return c + (x * (sgnPow(cosf(h), e) * powf(cw, e)) + z * (sgnPow(sinf(h), e) * powf(cw, e)) + UP * sgnPow(sinf(w), e)) * (.62f * s); },
                [&](float, float, vec3 p, vec3 nn) { return k.dye == 3 ? shine(nn, A, B) : k.dye == 2 ? k.at(0, (p - c) * (1.6f / s), nn) : col; });
            m.glow = false;
        }
    } else if (what == SL_ENDLESS) { // the same bead over and over, as if it went on above
        const int n = 2 + many, sides = tmax(4, 3 + nest);
        for (int i = 0; i < n * 2; i++) {
            if (i == n * 2 - 1) break;
            const float r0 = i % 2 ? 1.0f : .56f + .2f * point, r1 = i % 2 ? .56f + .2f * point : 1.0f, a = twist * i * .35f, b = twist * (i + 1) * .35f;
            m.glow = glow;
            for (int e = 0; e < sides; e++) {
                auto P = [&](int g, float r_, float t, int h) { return round_(2 * PI * g / sides + t + PI / 4) * (r_ * .5f * tmin(1.6f, .4f + .6f * T)) + UP * (h * .72f); };
                const vec3 p0 = P(e, r0, a, i), p1 = P(e + 1, r0, a, i), p2 = P(e + 1, r1, b, i + 1), p3 = P(e, r1, b, i + 1), o = p0 + p1 - UP * (p0.y + p1.y), nn = norm(cross(p1 - p0, p3 - p0));
                const vec3 dye = k.dye == 1 ? ((i / 2 + e) % 3 == 0 ? A : (i / 2 + e) % 3 == 1 ? B : C) : k.dye == 0 ? A : k.at(0, V(0, i / (float)n - 1, 0), dot(nn, o) < 0 ? -nn : nn);
                m.tri(p0, p1, p2, dye, o), m.tri(p0, p2, p3, dye * .97f, o);
                if (!i) m.tri(p0, p1, UP * p0.y, dye * .6f, -UP);
                if (i == n * 2 - 2) m.tri(p2, p3, UP * p2.y, dye, UP);
            }
            m.glow = false;
        }
    } else { // cubes that grow as they go round
        const int n = 10 + 7 * many;
        for (int i = 0; i < n; i++) {
            const float t = i / (float)n, a = i * (.42f + .05f * twist) * (twist < 0 ? -1 : 1), s = lerpf(.05f, .16f, t) * (.6f + .4f * T), R = .16f + .80f * t;
            const vec3 d = round_(a), z = V(-d.z, 0, d.x), c = d * R + UP * (point * 1.2f * (1 - t) + s);
            const float e = i * .21f;
            const vec3 x = d * cosf(e) + UP * sinf(e), y = UP * cosf(e) - d * sinf(e);
            m.glow = k.glow == 2 || (glow && i % 5 == 0);
            if (k.dye == 1 || k.dye == 3) cube(c, x * s, y * s, z * s, i);
            else brick(m, c, x * s, y * s, z * s, k.dye == 2 ? (t < .5f ? mix(A, B, t * 2) : mix(B, C, t * 2 - 1)) : A);
        }
        m.glow = false;
    }
    landed(m, out, v[SV_SIZE], sd);
}
