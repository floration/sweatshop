// growroad.h - paths, roads and railways grown from knobs. Included by grow.h, inside its namespace.
// A Flow is where a road runs: a line of samples about a meter apart, each with a height, a sideways tilt and whether it is a bridge there.
// A Bed builds one stretch of it. As an object in the catalog that is a short piece on level ground; in a land roads.h lays the Flow over
// the ground first. Heights are counted away from the ground, so the same road also hangs from a ceiling: up is then -1.
#pragma once

enum { K_ROAD = 11 }; // its place among the kinds
static const char* const MADE_OF[] = { "dirt", "gravel", "cobbles", "paving", "asphalt", "planks", "stepping stones", "rails" };
static const char* const EDGES[] = { "nothing", "curb", "row of stones", "low wall", "wooden fence", "sidewalk", "guard rail" };
static const char* const LINES[] = { "nothing", "line in the middle", "dashes", "lanes" };
static const char* const BESIDE[] = { "nothing", "lamp posts", "stone posts", "poplars", "cottages", "telephone poles" };
static const char* const BRIDGES[] = { "planks", "stone arches", "concrete" };
enum { OF_DIRT, OF_GRAVEL, OF_COBBLES, OF_PAVING, OF_ASPHALT, OF_PLANKS, OF_STEPS, OF_RAILS };
enum { EDGE_NONE, EDGE_CURB, EDGE_STONES, EDGE_WALL, EDGE_FENCE, EDGE_WALK, EDGE_RAIL };
enum { BY_NONE, BY_LAMPS, BY_POSTS, BY_TREES, BY_HOUSES, BY_WIRES };
enum { RD_WIDE, RD_OF, RD_STONE, RD_HIGH, RD_DOME, RD_RUTS, RD_GRASS, RD_RAGGED, RD_WORN, RD_EDGE, RD_LINES, RD_BESIDE, RD_EVERY, RD_CLIMB, RD_BANKS, RD_LEVEL, RD_BRIDGE, RD_SPAN, RD_LEN, RD_BEND, RD_TRAFFIC };
static const Knob ROAD[] = {
    { "width, m", .4f, 24, .1f, 0, 0 },
    { "made of", 0, 7, 1, 0, MADE_OF },
    { "size of a stone, m", .15f, 2, .01f, 0, 0 },
    { "lies higher, m", -.4f, 1.5f, .01f, 0, 0 },
    { "domed", 0, 1, .01f, 0, 0 },
    { "wheel ruts", 0, 1, .01f, "what time did", 0 },
    { "grass in the middle", 0, 1, .01f, 0, 0 },
    { "ragged sides", 0, 1, .01f, 0, 0 },
    { "worn", 0, 1, .01f, 0, 0 },
    { "along the edge", 0, 6, 1, "sides", EDGES },
    { "painted", 0, 3, 1, 0, LINES },
    { "beside it", 0, 5, 1, 0, BESIDE },
    { "one every, m", 3, 80, .5f, 0, 0 },
    { "steepest climb, %", 3, 60, 1, "over the land", 0 },
    { "banks, m", 1, 24, .5f, 0, 0 },
    { "level across", 0, 1, .01f, 0, 0 },
    { "bridges", 0, 2, 1, 0, BRIDGES },
    { "bridge when higher than, m", 1, 20, .5f, 0, 0 },
    { "length, m", 4, 60, .5f, "as an object", 0 },
    { "bends", 0, 1, .01f, 0, 0 },
    { "traffic", 0, 1, .01f, "who is on it", 0 },
};
static bool isLine(const Made& q);                 // wires on poles are laid out like a road, but touch the ground only here and there
static bool isLaid(const Made& q);                 // one or the other
static float roadHalf(const Made& q) { return isLine(q) ? 1 : q.v[RD_WIDE] * .5f; } // what you walk or drive on
static float roadAll(const Made& q) {              // with its edges
    if (isLine(q)) return 1.2f;
    static const float E[] = { .1f, .25f, .45f, .5f, .35f, 2.0f, .45f };
    return roadHalf(q) + E[(int)(q.v[RD_EDGE] + .5f)];
}

struct Sam { // the ground under one step of a road: left, middle, right. pin: it has to be exactly there
    float l, m, r, pin;
};
struct Post { // where a pole of a line stands
    vec3 p;         // its foot
    float dx, dz;   // which way the line goes there
    u32 id;         // every pole is a little different. 0: this one is not, because two tiles have to agree about it
    bool own, keep; // own: this line put it there. keep: it was put exactly there, and stays
    float s = 0;    // how far along the line
};
static Made roadPoles(); // the ones beside a road
struct Flow {
    std::vector<Post> posts; // only of a line
    std::vector<Sam> ground; // what was measured
    const void* from = 0;    // the Road it was made of
    struct S {
        float x, z, y, tilt, dx, dz, on, g; // on: 1 on a bridge. g: how high the ground was before the road came
    };
    Made q;
    std::vector<S> s;
    std::vector<std::pair<float, float>> spans; // bridges, from where to where
    float step = 1, len = 0, half = 1, all = 1, x0 = 0, z0 = 0, x1 = 0, z1 = 0;
    bool closed = false, freeA = true, freeB = true; // free: it just stops there, nothing to join
    bool borderA = false, borderB = false;           // that end lies on the border of a tile and goes on in the next
    int rank = 0;                                    // how many roads it has to stay below where they cross
    S at(float d) const {
        if (closed && len > 0) d -= len * floorf(d / len);
        float k = clampf(d / step, 0, (float)s.size() - 1);
        int i = tmin((int)k, (int)s.size() - 2);
        float t = k - i;
        const S &a = s[i], &b = s[i + 1];
        S o = { lerpf(a.x, b.x, t), lerpf(a.z, b.z, t), lerpf(a.y, b.y, t), lerpf(a.tilt, b.tilt, t), lerpf(a.dx, b.dx, t), lerpf(a.dz, b.dz, t), lerpf(a.on, b.on, t), lerpf(a.g, b.g, t) };
        float l = tmax(sqrtf(o.dx * o.dx + o.dz * o.dz), 1e-4f);
        o.dx /= l;
        o.dz /= l;
        return o;
    }
    // How far it is to the middle of the road, or most if it is further. along: where on the road, off: to which side.
    // wrap: the land repeats after so many meters, 0 if it does not.
    float nearest(float x, float z, float wrap, float most, float& along, float& off) const {
        float best = most;
        int n = (int)s.size(), bi = -1;
        auto dist = [&](int i, float& dx, float& dz) {
            dx = x - s[i].x;
            dz = z - s[i].z;
            if (wrap > 0) dx -= wrap * floorf(dx / wrap + .5f), dz -= wrap * floorf(dz / wrap + .5f);
            return sqrtf(dx * dx + dz * dz);
        };
        float dx, dz, near_ = most + step;
        for (int i = 0; i < n;) { // no sample can be nearer than its neighbor by more than the way between them
            float d = dist(i, dx, dz);
            if (d < near_) near_ = d, bi = i;
            i += tmax(1, (int)((d - near_) / step));
        }
        if (bi < 0) return most;
        for (int i = tmax(0, bi - 1); i <= tmin(n - 2, bi); i++) {
            dist(i, dx, dz);
            float ex = s[i + 1].x - s[i].x, ez = s[i + 1].z - s[i].z, t = clampf((dx * ex + dz * ez) / tmax(ex * ex + ez * ez, 1e-6f), 0, 1), px = dx - ex * t, pz = dz - ez * t, d = sqrtf(px * px + pz * pz);
            if (d >= best) continue;
            best = d;
            along = (i + t) * step;
            off = -px * s[i].dz + pz * s[i].dx;
        }
        return best;
    }
};
// A smooth line through some dots.
static void trace(const std::vector<vec3>& in, Flow& f) {
    std::vector<vec3> p;
    for (vec3 a : in) {
        a.y = 0;
        if (p.empty() || len(a - p.back()) > .05f) p.push_back(a);
    }
    f.s.clear();
    f.len = 0;
    int n = (int)p.size();
    if (n < 2) return;
    f.closed = n > 3 && len(p[0] - p[n - 1]) < .6f;
    if (f.closed) p[n - 1] = p[0];
    std::vector<vec3> d(1, p[0]);
    for (int i = 0; i + 1 < n; i++) {
        vec3 b = p[i], c = p[i + 1], a = i ? p[i - 1] : f.closed ? p[n - 2] : b * 2 - c, e = i + 2 < n ? p[i + 2] : f.closed ? p[1] : c * 2 - b;
        float t1 = sqrtf(len(b - a)), t2 = t1 + sqrtf(len(c - b)), t3 = t2 + sqrtf(len(e - c));
        int m = tmin(400, (int)(len(c - b) * 2) + 1);
        for (int k = 1; k <= m; k++) {
            float t = lerpf(t1, t2, k / (float)m);
            vec3 A1 = mix(a, b, t / t1), A2 = mix(b, c, (t - t1) / (t2 - t1)), A3 = mix(c, e, (t - t2) / (t3 - t2));
            vec3 B1 = mix(A1, A2, t / t2), B2 = mix(A2, A3, (t - t1) / (t3 - t1));
            d.push_back(k == m ? c : mix(B1, B2, (t - t1) / (t2 - t1)));
        }
    }
    float L = 0;
    for (size_t i = 1; i < d.size(); i++) L += len(d[i] - d[i - 1]);
    L = tmin(L, 6000.0f);
    int m = tmax(2, (int)(L + .5f));
    f.len = L;
    f.step = L / m;
    size_t k = 1;
    float at = 0;
    for (int i = 0; i <= m; i++) {
        float want = i * f.step;
        while (k + 1 < d.size() && at + len(d[k] - d[k - 1]) < want) at += len(d[k] - d[k - 1]), k++;
        vec3 q = mix(d[k - 1], d[k], clampf((want - at) / tmax(len(d[k] - d[k - 1]), 1e-6f), 0, 1));
        Flow::S o = { q.x, q.z, 0, 0, 1, 0, 0, 0 };
        f.s.push_back(o);
    }
    if (f.closed) f.s[m].x = f.s[0].x, f.s[m].z = f.s[0].z;
    f.x0 = f.z0 = 1e9f;
    f.x1 = f.z1 = -1e9f;
    for (int i = 0; i <= m; i++) {
        const Flow::S &a = f.s[i ? i - 1 : f.closed ? m - 1 : 0], &b = f.s[i < m ? i + 1 : f.closed ? 1 : m];
        float x = b.x - a.x, z = b.z - a.z, l = tmax(sqrtf(x * x + z * z), 1e-5f);
        f.s[i].dx = x / l;
        f.s[i].dz = z / l;
        f.x0 = tmin(f.x0, f.s[i].x);
        f.x1 = tmax(f.x1, f.s[i].x);
        f.z0 = tmin(f.z0, f.s[i].z);
        f.z1 = tmax(f.z1, f.s[i].z);
    }
}
// A line goes straight from dot to dot, with a pole at each and as many between them as it takes.
static void traceLine(const std::vector<vec3>& in, float every, Flow& f) {
    std::vector<vec3> p;
    for (int pass = 0; pass < 2 && p.size() < 2; pass++) { // dots that a road had found for itself mean nothing to it
        p.clear();
        for (vec3 a : in) {
            if (!pass && a.y > .5f) continue;
            a.y = 0;
            if (p.empty() || len(a - p.back()) > .5f) p.push_back(a);
        }
    }
    f.s.clear();
    f.posts.clear();
    f.len = 0;
    const int n = (int)p.size();
    if (n < 2) return;
    f.closed = false;
    std::vector<float> at(1, 0.0f);
    for (int i = 1; i < n; i++) at.push_back(at.back() + len(p[i] - p[i - 1]));
    f.len = at.back();
    const int m = tmax(2, (int)(tmin(f.len, 6000.0f) + .5f));
    f.step = f.len / m;
    f.x0 = f.z0 = 1e9f;
    f.x1 = f.z1 = -1e9f;
    for (int i = 0, k = 0; i <= m; i++) {
        float d = i * f.step;
        while (k + 2 < n && at[k + 1] < d) k++;
        vec3 w = norm(p[k + 1] - p[k]), q = mix(p[k], p[k + 1], clampf((d - at[k]) / tmax(at[k + 1] - at[k], .01f), 0, 1));
        Flow::S o = { q.x, q.z, 0, 0, w.x, w.z, 0, 0 };
        f.s.push_back(o);
        f.x0 = tmin(f.x0, q.x);
        f.x1 = tmax(f.x1, q.x);
        f.z0 = tmin(f.z0, q.z);
        f.z1 = tmax(f.z1, q.z);
    }
    for (int k = 0; k + 1 < n; k++) {
        vec3 w = norm(p[k + 1] - p[k]), b = k ? norm(p[k] - p[k - 1]) : w, d = b + w;
        int c = tmin(400, tmax(1, (int)((at[k + 1] - at[k]) / every + .5f)));
        for (int i = 0; i < c; i++) {
            vec3 e = i || len(d) < .1f ? w : norm(d), q = mix(p[k], p[k + 1], i / (float)c);
            Post o = { q, e.x, e.z, (u32)f.posts.size() + 1, true, i == 0, lerpf(at[k], at[k + 1], i / (float)c) };
            f.posts.push_back(o);
        }
    }
    vec3 e = norm(p[n - 1] - p[n - 2]);
    Post o = { p[n - 1], e.x, e.z, (u32)f.posts.size() + 1, true, true, f.len };
    f.posts.push_back(o);
}
static float lineEvery(const Made& q);
static void follow(const std::vector<vec3>& dots, const Made& q, Flow& f) { // whichever way it goes
    if (isLine(q)) traceLine(dots, lineEvery(q), f);
    else trace(dots, f);
}
static void dress(Flow& f, const Made& q) {
    f.q = q;
    f.half = roadHalf(q);
    f.all = roadAll(q);
}
// Where number i of the things beside a road stands. False when there is no such one.
static bool besideAt(const Flow& f, int i, float& s, float& off) {
    float every = f.q.v[RD_EVERY];
    int by = (int)(f.q.v[RD_BESIDE] + .5f), row = by == BY_LAMPS ? i : i / 2;
    s = (row + .5f) * every;
    if (by == BY_NONE || by == BY_WIRES || s > f.len) return false; // wires have poles of their own
    bool walk = (int)(f.q.v[RD_EDGE] + .5f) == EDGE_WALK;
    off = by == BY_LAMPS ? f.half + (walk ? .55f : .75f) : by == BY_POSTS ? f.half + (walk ? .5f : .6f) : by == BY_TREES ? f.all + 2.2f : f.all + 6.5f;
    if (i & 1) off = -off;
    return true;
}

struct Bed {
    const Flow& f;
    Mold& m;
    bool fine;
    float up = 1, a = 0, b = 0, deep = .5f; // from where to where, and how far its sides go into the ground
    vec3 org = { 0, 0, 0 };
    std::function<float(float, float)> ground;              // how high the ground is there
    std::function<int(float, float, float, float)> other;   // 1: inside a road that was there first, 2: inside one that came later, with so much to spare, at this height
    std::function<bool(float, float)> bored;                // is it in a tunnel there? No room for posts and lamps then
    bool walled(float s, float off) const {
        if (!bored) return false;
        float x, z;
        flat(s, off, x, z);
        return bored(x, z);
    }
    const float* v;
    vec3 c0, c1, c2;
    u32 seed;
    float H;
    int of, edge;
    Bed(const Flow& flow, Mold& mold, bool fn) : f(flow), m(mold), fine(fn) {
        v = f.q.v;
        c0 = f.q.c[0];
        c1 = f.q.c[1];
        c2 = f.q.c[2];
        seed = f.q.seed;
        H = f.half;
        of = (int)(v[RD_OF] + .5f);
        edge = (int)(v[RD_EDGE] + .5f);
        b = f.len;
    }
    vec3 out() const { return V(0, up, 0); }
    float wob(float s, int salt) const { return noise(V(s, salt * 7.3f, 0), seed + 40) * 2 - 1; }
    void flat(float s, float off, float& x, float& z) const {
        Flow::S p = f.at(s);
        x = p.x - p.dz * off;
        z = p.z + p.dx * off;
    }
    int crossed(float s, float off, float spare = 0) const {
        if (!other) return 0;
        float x, z;
        flat(s, off, x, z);
        return other(x, z, spare, f.at(s).y);
    }
    float rise(float off) const { // the shape of the surface across
        float u = off / H, r = v[RD_HIGH] - .012f * f.rank + v[RD_DOME] * tmin(H * .09f, .45f) * tmax(0.0f, 1 - u * u);
        if (v[RD_RUTS] > 0 && of != OF_RAILS) {
            float k = (fabsf(off) - tmin(.78f, H * .55f)) / .3f;
            r -= v[RD_RUTS] * .1f * expf(-k * k);
        }
        return r;
    }
    vec3 at(float s, float off, float h) const { // h above the road's own height
        Flow::S p = f.at(s);
        float x = p.x - p.dz * off, z = p.z + p.dx * off;
        return V(x, up * (p.y + p.tilt * clampf(off, -f.all, f.all) + h), z) - org;
    }
    vec3 sur(float s, float off, float h = 0) const { // on the surface, and never below the ground
        Flow::S p = f.at(s);
        float x = p.x - p.dz * off, z = p.z + p.dx * off, y = p.y + p.tilt * clampf(off, -f.all, f.all) + rise(clampf(off, -H, H));
        if (ground && p.on < .5f) y = tmax(y, ground(x, z) + .045f - .004f * f.rank);
        return V(x, up * (y + h), z) - org;
    }
    template <class F> void rows(float ds, F g) const { // everything that begins on this stretch
        for (int i = (int)ceilf(a / ds - .001f); i * ds < b - .001f; i++) g(i, i * ds, tmin(f.len, (i + 1) * ds));
    }
    void box(float s0, float s1, float o0, float o1, float h0, float h1, vec3 col, bool onTop) { // onTop: heights count from the surface
        auto P = [&](int i) { return onTop ? sur(i & 1 ? s1 : s0, i & 4 ? o1 : o0, i & 2 ? h1 : h0) : at(i & 1 ? s1 : s0, i & 4 ? o1 : o0, i & 2 ? h1 : h0); };
        vec3 p[8], mid = V(0, 0, 0);
        for (int i = 0; i < 8; i++) p[i] = P(i), mid += p[i] * .125f;
        static const int F[6][4] = { { 2, 3, 7, 6 }, { 0, 1, 3, 2 }, { 4, 5, 7, 6 }, { 0, 2, 6, 4 }, { 1, 3, 7, 5 }, { 0, 1, 5, 4 } };
        static const float K[6] = { 1.05f, .88f, .88f, .8f, .8f, .6f };
        for (int k = 0; k < 6; k++) m.quad(p[F[k][0]], p[F[k][1]], p[F[k][2]], p[F[k][3]], col * K[k], (p[F[k][0]] + p[F[k][2]]) * .5f - mid);
    }
    float side(int g, float s) const { // how far the surface goes on that side
        float e = H;
        if (v[RD_RAGGED] > 0 && of != OF_PLANKS && of != OF_RAILS) {
            float k = v[RD_RAGGED];
            if (f.borderA) k *= smooth(0, 6, s); // the next tile has to meet it
            if (f.borderB) k *= smooth(0, 6, f.len - s);
            e += k * tmin(1.1f, H * .5f) * (wob(s * .33f, g) * .75f + wob(s * 1.1f, g + 5) * .35f - .15f);
        }
        if (of <= OF_GRAVEL && !f.closed) { // a trail fades out where it ends
            float t = 1;
            if (f.freeA) t = tmin(t, s / 2.5f);
            if (f.freeB) t = tmin(t, (f.len - s) / 2.5f);
            e *= .3f + .7f * smooth(0, 1, t);
        }
        return tmax(e, .12f);
    }
    // The ground layer: a net of quads whose sides go into the earth.
    void bed(float ds, int nc, const std::function<vec3(float, float, int, int)>& paint) {
        rows(ds, [&](int i, float s0, float s1) {
            if (s1 - s0 < .01f) return;
            float l0 = side(-1, s0), r0 = side(1, s0), l1 = side(-1, s1), r1 = side(1, s1), mid = (s0 + s1) * .5f;
            for (int c = 0; c < nc; c++) {
                float u0 = c / (float)nc, u1 = (c + 1) / (float)nc;
                m.quad(sur(s0, lerpf(-l0, r0, u0)), sur(s0, lerpf(-l0, r0, u1)), sur(s1, lerpf(-l1, r1, u1)), sur(s1, lerpf(-l1, r1, u0)), paint(mid, lerpf(-(l0 + l1), r0 + r1, (u0 + u1) * .5f) * .5f, i, c), out());
            }
            float lean = of <= OF_GRAVEL || of == OF_RAILS ? .5f : .06f, dp = deep + tmax(0.0f, v[RD_HIGH]);
            for (int g = -1; g <= 1; g += 2) {
                float e0 = (g < 0 ? l0 : r0), e1 = (g < 0 ? l1 : r1);
                vec3 p0 = sur(s0, g * e0), p1 = sur(s1, g * e1);
                m.quad(p0, p1, at(s1, g * (e1 + lean), 0) * 1.0f + V(0, sur(s1, g * e1).y - at(s1, g * e1, 0).y - up * dp, 0), at(s0, g * (e0 + lean), 0) + V(0, sur(s0, g * e0).y - at(s0, g * e0, 0).y - up * dp, 0), paint(mid, g * e0, i, 90 + g) * .82f, at(mid, g * 9.0f, 0) - at(mid, 0, 0) + out() * 3);
            }
            if (!f.closed && !f.borderA && i == 0 && a <= 0) cap(0, -1);
            if (!f.closed && !f.borderB && s1 >= f.len - .001f) cap(f.len, 1);
        });
    }
    void cap(float s, int dir) {
        float l = side(-1, s), r = side(1, s), dp = deep + tmax(0.0f, v[RD_HIGH]);
        vec3 p = sur(s, -l), q = sur(s, r), d = V(0, -up * dp, 0);
        Flow::S k = f.at(s);
        m.quad(p, q, q + d, p + d, c0 * .7f, V(k.dx, 0, k.dz) * (float)dir);
    }
    vec3 earth(float s, float off, int i, int c) const {
        vec3 grass = V(.40f, .50f, .24f);
        float k = noise(V(s * .5f, off * 1.1f, 3), seed), rut = (fabsf(off) - tmin(.78f, H * .55f)) / .38f;
        vec3 col = mix(c0, c1, clampf(v[RD_RUTS] * expf(-rut * rut) + (k - .55f) * .8f, 0, 1)) * (.90f + .2f * spot(i, c, 1, seed));
        if (v[RD_GRASS] > 0 && fabsf(off) < H * (.12f + .33f * v[RD_GRASS]) && spot(i, c, 2, seed) < .35f + v[RD_GRASS] * .8f) col = grass * (.85f + .3f * spot(i, c, 3, seed));
        if (v[RD_RAGGED] > .1f && fabsf(off) > H * .78f && spot(i, c, 4, seed) < v[RD_RAGGED] * .6f) col = mix(col, grass, .6f);
        return col;
    }
    void stones() { // cobbles and paving: every stone by itself, on a darker bed
        bool pave = of == OF_PAVING;
        vec3 joint = mix(c1 * .55f, V(.33f, .36f, .22f), .25f + .5f * v[RD_WORN]);
        bed(fine ? 1.6f : 3.5f, fine ? tmax(2, tmin(14, (int)(H * 2 / 1.0f + .9f))) : 2, [&](float, float, int i, int c) {
            if (fine) return joint * (.9f + .2f * spot(i, c, 1, seed));
            return mix(joint, mix(c0, c1, .25f), .82f) * (.92f + .16f * spot(i, c, 1, seed));
        });
        if (!fine) return;
        float len_ = tmax(b - a, 1.0f), sz = tmax(v[RD_STONE], sqrtf(len_ * H * 2 / 1000)), ds = pave ? sz : sz * .92f, wide = pave ? sz * 1.55f : sz;
        ds = f.len / tmax(1, (int)(f.len / ds + .5f));
        int nc = tmax(1, (int)(H * 2 / wide + .5f));
        rows(ds, [&](int i, float s0, float s1) {
            float mid = (s0 + s1) * .5f, l = side(-1, mid), r = side(1, mid), w = 2 * H / nc, sh = i & 1 ? .5f : 0;
            for (int c = -1; c <= nc; c++) {
                float o0 = -H + (c + sh) * w, o1 = o0 + w;
                o0 = tmax(o0, -l);
                o1 = tmin(o1, r);
                if (o1 - o0 < w * .25f || spot(i, c, 5, seed) < v[RD_WORN] * .3f || crossed(mid, (o0 + o1) * .5f) == 1) continue;
                float g = pave ? .02f : sz * .07f, k = spot(i, c, 6, seed), h = pave ? .022f : .035f, j = (pave ? .006f : .02f) * (1 + v[RD_WORN] * 2);
                vec3 col = (k > .74f ? mix(c0, c1, .75f) : c0) * (.84f + .3f * spot(i, c, 7, seed));
                auto q = [&](float s, float o, int n) {
                    float js = pave ? 0 : (spot(i * 4 + n, c, 8, seed) - .5f) * g, jo = pave ? 0 : (spot(i * 4 + n, c, 9, seed) - .5f) * g;
                    return sur(clampf(s + js, 0, f.len), o + jo, h + j * (spot(i * 4 + n, c, 10, seed) - .5f));
                };
                m.quad(q(s0 + g, o0 + g, 0), q(s0 + g, o1 - g, 1), q(s1 - g, o1 - g, 2), q(s1 - g, o0 + g, 3), col, out());
            }
        });
    }
    void tar() {
        bed(fine ? 2.0f : 4.0f, fine ? tmax(2, tmin(16, (int)(H * 2 / 1.1f + .9f))) : 2, [&](float s, float off, int i, int c) {
            vec3 k = c0 * (.95f + .08f * spot(i, c, 1, seed) + .08f * (noise(V(s * .15f, off * .4f, 1), seed) - .5f));
            return v[RD_WORN] > 0 && spot(i, c, 2, seed) < v[RD_WORN] * .25f ? k * (spot(i, c, 3, seed) < .5f ? .82f : 1.16f) : k;
        });
        if (!fine || v[RD_WORN] < .05f) return;
        rows(3, [&](int i, float s0, float) { // cracks
            if (spot(i, 0, 20, seed) > v[RD_WORN]) return;
            float o = (spot(i, 1, 20, seed) - .5f) * H * 1.6f, s = s0, t = .025f + .03f * v[RD_WORN];
            for (int k = 0; k < 6; k++) {
                float ns = s + .5f * spot(i, k, 21, seed), no = clampf(o + (spot(i, k, 22, seed) - .5f) * 1.1f, -H * .95f, H * .95f);
                if (ns < f.len && !crossed(s, o)) m.quad(sur(s, o - t, .012f), sur(s, o + t, .012f), sur(ns, no + t, .012f), sur(ns, no - t, .012f), c0 * .5f, out());
                s = ns;
                o = no;
            }
        });
    }
    void planks() {
        float w = tmax(.16f, v[RD_STONE]);
        if (!fine) w = tmax(w, 2.0f);
        vec3 beam = c0 * .55f;
        for (int g = -1; g <= 1; g += 2)
            rows(fine ? 2.0f : 4.0f, [&](int, float s0, float s1) { box(s0, s1, g * H * .7f - .07f, g * H * .7f + .07f, v[RD_HIGH] - .28f, v[RD_HIGH] - .05f, beam, false); });
        rows(w, [&](int i, float s0, float s1) {
            float mid = (s0 + s1) * .5f;
            if (crossed(mid, 0) == 1 || (fine && spot(i, 0, 5, seed) < v[RD_WORN] * .22f)) return;
            float g = fine ? w * .06f : 0, e = v[RD_RAGGED] * .22f, l = H + e * (spot(i, 1, 5, seed) - .5f), r = H + e * (spot(i, 2, 5, seed) - .5f), h = v[RD_WORN] * .03f * (spot(i, 3, 5, seed) - .5f);
            box(s0 + g, tmax(s1 - g, s0 + g + .02f), -l, r, v[RD_HIGH] - .05f + h, v[RD_HIGH] + h, (spot(i, 4, 5, seed) > .75f ? c1 : c0) * (.84f + .3f * spot(i, 5, 5, seed)), false);
        });
        rows(3, [&](int i, float s, float) { // it stands on posts
            if (f.at(s).on > .5f) return;
            for (int g = -1; g <= 1; g += 2) {
                float x, z;
                flat(s, g * H * .8f, x, z);
                float y = f.at(s).y, down = ground ? tmax(ground(x, z) - y, -8.0f) - deep : -deep;
                (void)i;
                m.tube(at(s, g * H * .8f, down), at(s, g * H * .8f, v[RD_HIGH]), .09f, .08f, fine ? 6 : 3, beam, false);
            }
        });
    }
    void steps() { // flat stones laid into the grass
        float sz = tmax(.3f, v[RD_STONE]), ds = sz * 1.45f;
        int across = tmax(1, (int)(H * 2 / (sz * 1.7f)));
        rows(ds, [&](int i, float s0, float s1) {
            for (int c = 0; c < across; c++) {
                if (spot(i, c, 5, seed) < v[RD_WORN] * .35f) continue;
                float s = lerpf(s0, s1, .3f + .4f * spot(i, c, 6, seed)), o = across > 1 ? lerpf(-H, H, (c + .5f) / across) + (spot(i, c, 7, seed) - .5f) * sz * .4f : (spot(i, c, 7, seed) - .5f) * tmax(.1f, H * 2 - sz) * (.35f + .65f * v[RD_RAGGED]);
                if (s > f.len || crossed(s, o) == 1) continue;
                int n = fine ? 7 : 4;
                vec3 mid = sur(s, o, .05f), p[8], col = (spot(i, c, 8, seed) > .7f ? c1 : c0) * (.85f + .28f * spot(i, c, 9, seed));
                for (int k = 0; k < n; k++) {
                    float an = 2 * PI * k / n, r = sz * .56f * (.8f + .35f * spot(i * 9 + k, c, 10, seed));
                    p[k] = sur(clampf(s + cosf(an) * r, 0, f.len), o + sinf(an) * r, .05f);
                }
                for (int k = 0; k < n; k++) {
                    vec3 q = p[(k + 1) % n], d = V(0, -up * (.05f + deep * .7f), 0);
                    m.tri(mid, p[k], q, col, out());
                    m.quad(p[k], q, q + d, p[k] + d, col * .7f, (p[k] + q) * .5f - mid);
                }
            }
        });
    }
    void rails() {
        bed(fine ? 1.3f : 4.0f, fine ? tmax(3, tmin(12, (int)(H * 4))) : 2, [&](float, float, int i, int c) { return c0 * (.80f + .4f * spot(i, c, 1, seed)); });
        float gauge = tmin(.72f, H * .6f);
        if (fine)
            rows(.65f, [&](int i, float s0, float) {
                if (s0 + .26f > f.len || spot(i, 0, 5, seed) < v[RD_WORN] * .3f) return;
                float t = v[RD_WORN] * .1f * (spot(i, 1, 5, seed) - .5f);
                box(s0, s0 + .26f, -gauge * 1.75f + t, gauge * 1.75f + t, -.02f, .09f, c1 * (.85f + .3f * spot(i, 2, 5, seed)), true);
            });
        rows(fine ? 1.0f : 4.0f, [&](int, float s0, float s1) {
            for (int g = -1; g <= 1; g += 2) box(s0, s1, g * gauge - .04f, g * gauge + .04f, .08f, .23f, c2, true);
        });
    }
    void lines() {
        int kind = (int)(v[RD_LINES] + .5f);
        if (!kind || of == OF_STEPS || of == OF_RAILS || of == OF_PLANKS) return;
        vec3 white = V(.90f, .88f, .80f);
        float t = tmin(.07f, H * .06f), h = fine ? .025f : .06f;
        auto strip = [&](float off, int on, int all, int salt) {
            rows(2, [&](int i, float s0, float s1) {
                if (((i % all) + all) % all >= on || spot(i, salt, 30, seed) < v[RD_WORN] * .5f || (s1 - s0) < .1f || crossed((s0 + s1) * .5f, off) == 1) return;
                float k = fine ? 1 : 1.4f;
                m.quad(sur(s0, off - t * k, h), sur(s0, off + t * k, h), sur(s1, off + t * k, h), sur(s1, off - t * k, h), white * (1 - .25f * v[RD_WORN] * spot(i, salt, 31, seed)), out());
            });
        };
        if (kind == 1) strip(0, 1, 1, 0);
        if (kind == 2) strip(0, 1, 3, 0);
        if (kind < 3) return;
        int n = tmax(2, (int)(H * 2 / 3.6f + .5f));
        for (int i = 0; i <= n; i++) {
            float o = lerpf(-H + .3f, H - .3f, i / (float)n);
            if (i == 0 || i == n) strip(o, 1, 1, i);
            else if (n > 2 && i * 2 == n) strip(o - .14f, 1, 1, i), strip(o + .14f, 1, 1, i + 20);
            else strip(o, 1, 3, i);
        }
    }
    void sides() {
        if (edge == EDGE_NONE) return;
        float dp = deep + tmax(0.0f, v[RD_HIGH]);
        for (int g = -1; g <= 1; g += 2) {
            auto strip = [&](float o0, float o1, float h, float ds, int salt, bool slabs) { // a low band with an inner side, a top and an outer side
                rows(fine ? ds : 4.0f, [&](int i, float s0, float s1) {
                    if (s1 - s0 < .02f || crossed((s0 + s1) * .5f, g * (o0 + .1f), .15f)) return;
                    float j = fine ? h * .1f * v[RD_WORN] * (spot(i, g + salt, 41, seed) - .5f) : 0;
                    vec3 col = c2 * (.88f + .2f * spot(i, g + salt, 40, seed));
                    vec3 p[4] = { sur(s0, g * o0, h + j), sur(s1, g * o0, h + j), sur(s1, g * o1, h + j), sur(s0, g * o1, h + j) }, d = V(0, -up * (h + dp), 0), away = at(s0, g * 9.0f, 0) - at(s0, 0, 0);
                    int cut = slabs && fine ? 2 : 1;
                    for (int k = 0; k < cut; k++) {
                        float u = k / (float)cut, w = (k + 1) / (float)cut;
                        m.quad(mix(p[0], p[3], u), mix(p[1], p[2], u), mix(p[1], p[2], w), mix(p[0], p[3], w), col * (cut > 1 ? .92f + .16f * spot(i, k * 3 + g, 42, seed) : 1.04f), out());
                    }
                    m.quad(p[0], p[1], p[1] + d, p[0] + d, col * .8f, -away);
                    m.quad(p[3], p[2], p[2] + d, p[3] + d, col * .8f, away);
                });
            };
            if (edge == EDGE_CURB) strip(H, H + .22f, .13f, 1, 0, false);
            if (edge == EDGE_WALK) strip(H, H + .2f, .15f, 1, 0, false), strip(H + .2f, H + 1.95f, .145f, .9f, 50, true);
            if (edge == EDGE_WALL) {
                float step1 = fine ? .7f : 4.0f;
                for (int k = 0; k < (fine ? 3 : 1); k++)
                    rows(step1, [&](int i, float s0, float s1) {
                        float mid = (s0 + s1) * .5f, h0 = fine ? k * .27f : 0, h1 = fine ? h0 + .27f : .8f;
                        if (s1 - s0 < .05f || crossed(mid, g * (H + .25f), .2f) || (k == 2 && spot(i, g, 44, seed) < v[RD_WORN])) return;
                        box(s0, s1, g * (H + .08f) + (g < 0 ? -.38f : 0), g * (H + .08f) + (g < 0 ? 0 : .38f), k ? h0 : -dp, h1, c2 * (.8f + .32f * spot(i, g + k * 5, 45, seed)), true);
                    });
            }
            if (edge == EDGE_STONES)
                rows(fine ? .75f : 2.2f, [&](int i, float s0, float s1) {
                    float s = (s0 + s1) * .5f, r = .16f + .14f * spot(i, g, 46, seed);
                    if (s > f.len || crossed(s, g * (H + .2f), .2f) || spot(i, g, 47, seed) < v[RD_WORN] * .4f) return;
                    vec3 col = c2 * (.8f + .35f * spot(i, g, 48, seed));
                    if (fine) m.ball(sur(s, g * (side(g, s) + .16f), r * .25f), V(r, r * .75f, r * 1.15f), 6, 4, col, .28f, seed + i * 2 + (g > 0));
                    else m.ball(sur(s, g * (H + .2f), .05f), V(.6f, .2f, .3f), 4, 2, col, 0, seed);
                });
            if (edge == EDGE_FENCE) {
                rows(2.4f, [&](int i, float s, float) {
                    if (s + .12f > f.len || crossed(s, g * (H + .22f), .3f)) return;
                    float t = v[RD_WORN] * .3f * (spot(i, g, 49, seed) - .5f);
                    box(s, s + .12f, g * (H + .16f), g * (H + .16f) + .12f, -dp, 1.05f + t, c2 * (.85f + .25f * spot(i, g, 50, seed)), true);
                });
                rows(2.4f, [&](int i, float s0, float s1) {
                    if (s1 - s0 < .3f || crossed((s0 + s1) * .5f, g * (H + .22f), .3f)) return;
                    for (int k = 0; k < 2; k++)
                        if (spot(i, g + k * 3, 51, seed) > v[RD_WORN] * .5f) box(s0, s1, g * (H + .2f) - .02f, g * (H + .2f) + .04f, .42f + k * .42f, .54f + k * .42f, c2 * (.9f + .2f * spot(i, g + k, 52, seed)), true);
                });
            }
            if (edge == EDGE_RAIL) {
                if (fine)
                    rows(3, [&](int, float s, float) {
                        if (s + .1f < f.len && !crossed(s, g * (H + .3f), .3f)) box(s, s + .1f, g * (H + .32f), g * (H + .32f) + .1f, -dp, .72f, c2 * .7f, true);
                    });
                rows(fine ? 1.5f : 4.0f, [&](int, float s0, float s1) {
                    if (s1 - s0 > .05f && !crossed((s0 + s1) * .5f, g * (H + .3f), .3f)) box(s0, s1, g * (H + .26f) - .03f, g * (H + .26f) + .03f, .45f, .78f, c2, true);
                });
            }
        }
    }
    void beside() { // lamps and posts belong to the model. Trees and houses are things of their own: roads.h plants them
        int by = (int)(v[RD_BESIDE] + .5f);
        if (by != BY_LAMPS && by != BY_POSTS) return;
        float s, o;
        for (int i = 0; besideAt(f, i, s, o); i++) {
            if (s < a || s >= b || crossed(s, o, .5f) || f.at(s).on > .5f || walled(s, o)) continue;
            float g = o > 0 ? 1.0f : -1.0f;
            if (by == BY_POSTS) {
                vec3 p = sur(s, o, -deep), q = sur(s, o, .85f);
                m.tube(p, q, .13f, .11f, fine ? 8 : 4, c2);
                if (fine) m.tube(q, q + out() * .08f, .15f, .05f, 8, c2 * 1.08f);
                continue;
            }
            vec3 iron = V(.17f, .19f, .20f), foot = sur(s, o, -deep), top = sur(s, o, 4.3f), arm = sur(s, o - g * .9f, 0);
            arm.y = top.y + up * .25f;
            m.tube(foot, top, .09f, .05f, fine ? 6 : 3, iron, false);
            m.tube(top, arm, .05f, .04f, fine ? 5 : 3, iron, false);
            if (fine) m.tube(foot, foot + out() * (deep + .5f), .16f, .11f, 6, iron, false);
            m.tube(arm + out() * .04f, arm - out() * .10f, .10f, .26f, fine ? 6 : 4, iron);
            m.glow = true;
            m.ball(arm - out() * .18f, V(.17f, .12f, .17f), fine ? 6 : 4, fine ? 4 : 2, LAMP, 0, 1, 0);
            m.glow = false;
        }
    }
    vec3 lampSpot(float s, float o) const { // where its light is
        vec3 p = sur(s, o - (o > 0 ? .9f : -.9f), 0);
        p.y = sur(s, o, 4.35f).y;
        return p + org;
    }
    void bridge() {
        int kind = (int)(v[RD_BRIDGE] + .5f);
        const float W = f.all + .05f, thick = kind == 0 ? .3f : .55f, base = tmin(v[RD_HIGH], 0.0f) - .04f;
        vec3 stone = kind == 0 ? c0 * .75f : kind == 1 ? mix(c2, V(.62f, .58f, .52f), .5f) : V(.62f, .62f, .60f);
        if (kind == 0 && of != OF_PLANKS) stone = V(.42f, .31f, .22f);
        auto floor_ = [&](float s, float o) { // the ground under it, counted from the road
            float x, z;
            flat(s, o, x, z);
            return ground ? tmax(ground(x, z) - f.at(s).y, -120.0f) : -3.0f;
        };
        for (auto& sp : f.spans) {
            float A = sp.first, L = sp.second - sp.first;
            if (sp.second <= a || A >= b || L < 1) continue;
            int cells = tmax(1, (int)(L / (kind == 0 ? 4.0f : kind == 1 ? 9.0f : 14.0f) + .5f));
            float cell = L / cells, pier = kind == 1 ? tmin(1.0f, cell * .14f) : .5f;
            auto under = [&](float s) { // where the arch is
                if (kind != 1) return base - thick;
                float u = (s - A) / cell;
                int k = tmax(0, tmin(cells - 1, (int)floorf(u)));
                float mid = A + (k + .5f) * cell, x = (s - mid) / (cell * .5f - pier), gap = -tmin(floor_(mid, 0), 0.0f), top = base - thick, tall = tmin(cell * .42f, tmax(gap - thick, .4f) * .8f);
                if (fabsf(x) >= 1) return -200.0f;
                return top - tall * (1 - sqrtf(1 - x * x));
            };
            float ds = kind == 1 ? (fine ? .75f : 1.5f) : fine ? 2.0f : 4.0f;
            rows(ds, [&](int i, float r0, float r1) {
                float s0 = tmax(r0, A), s1 = tmin(r1, sp.second);
                if (s1 - s0 < .02f) return;
                float mid = (s0 + s1) * .5f, h = under(mid), h0 = under(s0 + .01f), h1 = under(s1 - .01f);
                bool solid = h < -190;
                if (solid) h0 = h1 = h = 0;
                else if (h0 < -190 || h1 < -190) h0 = h0 < -190 ? h1 < -190 ? h : h1 : h0, h1 = h1 < -190 ? h0 : h1;
                if (crossed(mid, 0) == 1) return; // on the deck of the one it joins
                for (int two = 0; two < 2; two++) { // not g += 2: the compiler ran on to 3, 5, 7 with that
                    const int g = two ? 1 : -1;
                    float b0 = solid ? floor_(s0, g * W) - 1 : h0, b1 = solid ? floor_(s1, g * W) - 1 : h1;
                    vec3 col = stone * (.88f + .2f * spot(i, g, 60, seed));
                    int parts = kind == 1 && fine ? tmax(1, tmin(14, (int)((base - tmin(b0, b1)) / 1.1f))) : 1;
                    for (int k = 0; k < parts; k++) {
                        float u = k / (float)parts, w = (k + 1) / (float)parts;
                        m.quad(at(s0, g * W, lerpf(base + .05f, b0, u)), at(s1, g * W, lerpf(base + .05f, b1, u)), at(s1, g * W, lerpf(base + .05f, b1, w)), at(s0, g * W, lerpf(base + .05f, b0, w)), stone * (.84f + .28f * spot(i / 2 + (k & 1), k * 2 + g, 61, seed)), at(mid, g * 9.0f, 0) - at(mid, 0, 0));
                    }
                    (void)col;
                    m.quad(at(s0, g * H * .97f, base), at(s1, g * H * .97f, base), at(s1, g * W, base + .05f), at(s0, g * W, base + .05f), stone, out());
                }
                if (!solid) m.quad(at(s0, -W, h0), at(s1, -W, h1), at(s1, W, h1), at(s0, W, h0), stone * .6f, -out());
                else
                    for (int d = 0; d < 2; d++) { // the two faces of a pier
                        float s = d ? s1 : s0, n = under(d ? s1 + .05f : s0 - .05f);
                        if (n < -190) continue;
                        float lo = tmin(floor_(s, -W), floor_(s, W)) - 1;
                        m.quad(at(s, -W, n), at(s, W, n), at(s, W, lo), at(s, -W, lo), stone * .7f, at(s, 0, 0) - at(mid, 0, 0));
                    }
            });
            if (kind != 1) // posts or pillars
                for (int c = 0; c <= cells; c++) {
                    float s = clampf(A + c * cell, A + .3f, sp.second - .3f);
                    if (s < a || s >= b) continue;
                    if (kind == 2) {
                        if (c == 0 || c == cells) continue;
                        float o = W * .55f;
                        for (int g = W > 3 ? -1 : 1; g <= 1; g += 2) {
                            float off = W > 3 ? g * o : 0, r = clampf(W * .16f, .3f, .7f);
                            m.tube(at(s, off, floor_(s, off) - 1.5f), at(s, off, base - thick - .5f), r * 1.1f, r, fine ? 10 : 5, stone * .92f, false);
                        }
                        box(s - .5f, s + .5f, -W * .9f, W * .9f, base - thick - .55f, base - thick, stone * .96f, false);
                    } else
                        for (int g = -1; g <= 1; g += 2) m.tube(at(s, g * W * .85f, floor_(s, g * W * .85f) - 1), at(s, g * W * .85f, base), .13f, .11f, fine ? 6 : 3, stone * .85f, false);
                }
            if (edge == EDGE_WALL || edge == EDGE_FENCE || edge == EDGE_RAIL) continue;
            for (int g = -1; g <= 1; g += 2) { // something to hold on to
                if (kind == 0) {
                    rows(2, [&](int, float s, float) {
                        if (s >= A && s + .1f <= sp.second && !crossed(s, g * W, .1f)) box(s, s + .1f, g * W - .05f, g * W + .05f, base, v[RD_HIGH] + 1.05f, stone, false);
                    });
                    rows(2, [&](int, float r0, float r1) {
                        float s0 = tmax(r0, A), s1 = tmin(r1, sp.second);
                        if (s1 - s0 > .1f && !crossed((s0 + s1) * .5f, g * W, .1f))
                            for (int k = 0; k < 2; k++) box(s0, s1, g * W - .03f, g * W + .03f, v[RD_HIGH] + .45f + k * .5f, v[RD_HIGH] + .55f + k * .5f, stone * 1.1f, false);
                    });
                } else
                    rows(fine ? 1.0f : 4.0f, [&](int i, float r0, float r1) {
                        float s0 = tmax(r0, A), s1 = tmin(r1, sp.second);
                        if (s1 - s0 > .05f && !crossed((s0 + s1) * .5f, g * W, .1f)) box(s0, s1, g * W - .16f, g * W + .16f, base, v[RD_HIGH] + .85f, stone * (.94f + .14f * spot(i, g, 62, seed)), false);
                    });
            }
        }
    }
    void build() {
        if (f.s.size() < 2 || b <= a) return;
        if (of == OF_DIRT || of == OF_GRAVEL) {
            float cw = of == OF_DIRT ? .5f : .45f;
            bed(fine ? (of == OF_DIRT ? .9f : .7f) : 3.0f, fine ? tmax(3, tmin(16, (int)(H * 2 / cw))) : 3, [&](float s, float off, int i, int c) {
                vec3 k = earth(s, off, i, c);
                return of == OF_GRAVEL ? k * (.82f + .36f * spot(i, c, 11, seed)) : k;
            });
            if (fine) // loose stones
                rows(1, [&](int i, float s, float) {
                    for (int k = 0; k < (of == OF_GRAVEL ? 3 : 1); k++) {
                        if (spot(i, k, 12, seed) > .35f + v[RD_WORN] * .5f) continue;
                        float o = (spot(i, k, 13, seed) * 2 - 1) * H, r = .04f + .07f * spot(i, k, 14, seed);
                        if (!crossed(s, o)) m.ball(sur(tmin(s + spot(i, k, 15, seed), f.len), o, 0), V(r * 1.3f, r * .8f, r), 4, 2, mix(c1, c0, spot(i, k, 16, seed)) * 1.1f, 0, seed);
                    }
                });
        } else if (of == OF_COBBLES || of == OF_PAVING) stones();
        else if (of == OF_ASPHALT) tar();
        else if (of == OF_PLANKS) planks();
        else if (of == OF_STEPS) steps();
        else rails();
        lines();
        sides();
        beside();
        bridge();
    }
};
static void roadside(const Flow& f, Mold& m, bool fine);
static void traffic(const Flow& f, const Bed& b, Mold& m, bool fine);
static void road(const Made& q, Mold& m, bool fine) { // a piece by itself, on level ground
    Flow f;
    dress(f, q);
    float L = q.v[RD_LEN], turn = q.v[RD_BEND] * PI * .8f;
    std::vector<vec3> d;
    vec3 p = V(0, 0, 0), lo = p, hi = p;
    const int n = 12;
    for (int i = 0; i <= n; i++) {
        d.push_back(p);
        lo = V(tmin(lo.x, p.x), 0, tmin(lo.z, p.z));
        hi = V(tmax(hi.x, p.x), 0, tmax(hi.z, p.z));
        float a = turn * sinf((i + .5f) / n * PI * 2 - PI * .5f) * .5f;
        p += V(cosf(a), 0, sinf(a)) * (L / n);
    }
    for (vec3& k : d) k = k - (lo + hi) * .5f;
    trace(d, f);
    f.freeA = f.freeB = false;
    for (Flow::S& s : f.s) s.y = .1f - tmin(0.0f, q.v[RD_HIGH]);
    Bed b(f, m, fine);
    b.deep = .28f;
    b.build();
    if ((int)(q.v[RD_BESIDE] + .5f) == BY_WIRES) roadside(f, m, fine);
    traffic(f, b, m, fine);
}
