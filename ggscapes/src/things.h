// things.h - what the nodes need to build with: things put together out of other things, formulas, lines from dot to dot, and tiles of the
// cities that are grown by programs of their own. Included by graph.h.
#pragma once
#include "assets.h"
#include "roads.h"
#include <deque>
#ifdef _MSC_VER
#pragma optimize("st", off) // small rather than fast
#pragma optimize("gs", on)
#endif

// ---- things out of things
static const size_t MOST_PIECES = 6000;
static Asset flat(const Asset& a) { // every copy becomes a piece of its own, the way stamp() lays them out
    const float D = PI / 180;
    Asset o;
    o.name = a.name;
    o.lamps = a.lamps;
    for (const Piece& q : a.pieces) {
        if (o.pieces.size() >= MOST_PIECES) break;
        if (q.copies <= 1 && !q.mirror) {
            o.pieces.push_back(q);
            continue;
        }
        const Xf own = turnXf(q.p, q.yaw * D, q.pitch * D, q.roll * D);
        for (int c = 0; c < tmax(1, q.copies); c++)
            for (int side = 0; side <= (q.mirror ? 1 : 0); side++) {
                Xf m = own;
                m.t += q.step * (float)c;
                if (q.turn != 0 && c) m = mul(turnXf(V(0, 0, 0), q.turn * D * c, 0, 0), m);
                Piece p = q;
                if (side) {
                    m.x = V(m.x.x, -m.x.y, -m.x.z);
                    m.y.x = -m.y.x, m.z.x = -m.z.x, m.t.x = -m.t.x;
                    if (lib().m[q.mesh].name != "block") p.s.x = -p.s.x;
                }
                p.copies = 1, p.mirror = 0, p.turn = 0, p.step = V(0, 0, 0), p.seed += c, p.p = m.t;
                anglesOf(m, p.yaw, p.pitch, p.roll);
                p.yaw /= D, p.pitch /= D, p.roll /= D;
                o.pieces.push_back(p);
            }
    }
    return o;
}
static void addMoved(Asset& o, const Asset& a, const Xf& f, vec3 k, vec3 tint) { // f: a frame without scale. k: stretched so much first
    const float D = PI / 180;
    const Asset b = flat(a);
    for (Piece p : b.pieces) {
        if (o.pieces.size() >= MOST_PIECES) return;
        Xf m = turnXf(p.p, p.yaw * D, p.pitch * D, p.roll * D);
        auto by = [&](vec3 v) { return len(V(v.x * k.x, v.y * k.y, v.z * k.z)); };
        p.s = V(p.s.x * by(m.x), p.s.y * by(m.y), p.s.z * by(m.z));
        m.t = V(m.t.x * k.x, m.t.y * k.y, m.t.z * k.z);
        m = mul(f, m);
        p.p = m.t;
        anglesOf(m, p.yaw, p.pitch, p.roll);
        p.yaw /= D, p.pitch /= D, p.roll /= D;
        p.tint = V(p.tint.x * tint.x, p.tint.y * tint.y, p.tint.z * tint.z);
        o.pieces.push_back(p);
    }
    for (vec3 l : b.lamps) o.lamps.push_back(mul(f, V(l.x * k.x, l.y * k.y, l.z * k.z)));
}
static Asset mirrored(const Asset& a) { // the same again across the x axis
    Asset b = flat(a);
    const size_t n = b.pieces.size(), l = b.lamps.size();
    for (size_t i = 0; i < n; i++) {
        Piece p = b.pieces[i];
        p.mirror = 1;
        Asset one;
        one.pieces.push_back(p);
        b.pieces.push_back(flat(one).pieces.back());
    }
    for (size_t i = 0; i < l; i++) b.lamps.push_back(V(-b.lamps[i].x, b.lamps[i].y, b.lamps[i].z));
    return b;
}
// One knob of every grown piece that has it, by its name: 0 is its lowest, 1 its highest
static void turnKnob(Asset& a, const std::string& knob, float t) {
    t = floorf(clampf(t, 0, 1) * 32 + .5f) / 32; // every step is a model of its own
    for (Piece& p : a.pieces) {
        grow::Made q;
        if (!grow::parse(lib().m[p.mesh].name, q)) continue;
        const grow::Kind& k = grow::KINDS[q.kind];
        for (int i = 0; i < k.n; i++)
            if (knob == k.k[i].name) {
                const grow::Knob& b = k.k[i];
                q.v[i] = clampf(b.lo + floorf((b.hi - b.lo) * t / b.step + .5f) * b.step, b.lo, b.hi);
                p.mesh = grow::meshOf(q);
            }
    }
}
// Seen from the front and a little above, for the little picture on a node
static void portrait(const Asset& a, int N, u8* out) {
    const vec3 back = V(.80f, .84f, .83f);
    std::vector<float> z(N * N, -1e9f);
    std::vector<vec3> col(N * N, back);
    TileData t;
    stamp(a, turnXf(V(0, 0, 0), .55f, 0, 0), 1, V(1, 1, 1), 0, t);
    std::vector<vec3> p, c;
    const vec3 f = norm(V(0, -.38f, -1)), r = V(1, 0, 0), u = cross(r, f);
    vec3 lo = V(1e9f, 1e9f, 0), hi = -lo;
    for (const Part& q : t.parts) {
        if (p.size() > 900000) break;
        const Xf m = partXf(q);
        const int far_ = lib().m[q.mesh].far_;
        const grow::Verts v = grow::vertsOf(far_ >= 0 && t.parts.size() > 3 ? far_ : q.mesh);
        for (u32 i = 0; i < v.n; i++) {
            const Vtx& k = v.p[i];
            const vec3 w = mul(m, V(k.p[0], k.p[1], k.p[2])), s = V(dot(w, r), dot(w, u), -dot(w, f)), own = V(k.c[0] / 255.0f, k.c[1] / 255.0f, k.c[2] / 255.0f);
            p.push_back(s);
            c.push_back(k.c[3] > 127 ? own : V(own.x * q.tint.x, own.y * q.tint.y, own.z * q.tint.z));
            lo = V(tmin(lo.x, s.x), tmin(lo.y, s.y), 0), hi = V(tmax(hi.x, s.x), tmax(hi.y, s.y), 0);
        }
    }
    const float k = (N - 6) / tmax(1e-4f, tmax(hi.x - lo.x, hi.y - lo.y)), mx = (lo.x + hi.x) * .5f, my = (lo.y + hi.y) * .5f;
    for (size_t i = 0; i + 2 < p.size(); i += 3) {
        vec3 q[3];
        for (int j = 0; j < 3; j++) q[j] = V((p[i + j].x - mx) * k + N * .5f, N * .5f - (p[i + j].y - my) * k, p[i + j].z * k);
        vec3 n = norm(cross(q[1] - q[0], q[2] - q[0]));
        if (n.z < 0) n = -n;
        const float light = clampf(.42f + .38f * n.z - .4f * n.y - .18f * n.x, .25f, 1.15f), det = (q[1].x - q[0].x) * (q[2].y - q[0].y) - (q[2].x - q[0].x) * (q[1].y - q[0].y);
        if (fabsf(det) < 1e-6f) continue;
        for (int y = tmax(0, (int)tmin(q[0].y, tmin(q[1].y, q[2].y))); y <= tmin(N - 1, (int)tmax(q[0].y, tmax(q[1].y, q[2].y))); y++)
            for (int x = tmax(0, (int)tmin(q[0].x, tmin(q[1].x, q[2].x))); x <= tmin(N - 1, (int)tmax(q[0].x, tmax(q[1].x, q[2].x))); x++) {
                const float X = x + .5f, Y = y + .5f, b = ((X - q[0].x) * (q[2].y - q[0].y) - (q[2].x - q[0].x) * (Y - q[0].y)) / det, g = ((q[1].x - q[0].x) * (Y - q[0].y) - (X - q[0].x) * (q[1].y - q[0].y)) / det;
                if (b < 0 || g < 0 || b + g > 1) continue;
                const float d = q[0].z + (q[1].z - q[0].z) * b + (q[2].z - q[0].z) * g;
                if (d <= z[y * N + x]) continue;
                z[y * N + x] = d;
                col[y * N + x] = c[i] * light;
            }
    }
    for (int i = 0; i < N * N; i++) {
        out[i * 4] = (u8)(clampf(col[i].x, 0, 1) * 255), out[i * 4 + 1] = (u8)(clampf(col[i].y, 0, 1) * 255), out[i * 4 + 2] = (u8)(clampf(col[i].z, 0, 1) * 255);
    }
}

// ---- a tile of a city that a program of its own grows. The last ones are kept: the land asks for the same one again and again
static int cityOfName(const std::string& id) {
    for (int i = 0; i < NGEN; i++)
        if (!GENS[i].graph && id == GENS[i].id) return i;
    return -1;
}
static bool cityRecipe(const std::string& what, const std::string& knobs, const float* v, Recipe& q) { // knobs: numbers in a row, or nothing for those of the place
    const int gen = cityOfName(what);
    if (gen < 0) return false;
    q = recipeOf(gen, tmax(0, tmin((int)v[0], GENS[gen].nPresets - 1)), (u32)v[1]);
    const char* p = knobs.c_str();
    char* to = 0;
    for (int i = 0; i < GENS[gen].nPar; i++, p = to) {
        const float x = strtof(p, &to);
        if (to == p) break;
        q.v[i] = clampf(x, GENS[gen].par[i].lo, GENS[gen].par[i].hi);
    }
    return true;
}
typedef std::shared_ptr<const TileData> TileP;
static TileP cityTile(const Recipe& q, bool endless, int tx, int tz) {
    struct Kept {
        Recipe q;
        int e, x, z;
        TileP d;
    };
    static std::mutex mx;
    static std::deque<Kept> kept;
    if (!endless) tx = tz = 0;
    {
        std::lock_guard<std::mutex> l(mx);
        for (size_t i = 0; i < kept.size(); i++) {
            const Kept& k = kept[i];
            if (k.e != (int)endless || k.x != tx || k.z != tz || memcmp(&k.q, &q, sizeof q)) continue;
            const Kept a = k;
            kept.erase(kept.begin() + i);
            kept.push_front(a);
            return a.d;
        }
    }
    auto d = std::make_shared<TileData>();
    GENS[q.gen].make(q, endless, tx, tz, *d);
    std::lock_guard<std::mutex> l(mx);
    kept.push_front(Kept{ q, (int)endless, tx, tz, d });
    if (kept.size() > 30) kept.pop_back();
    return d;
}

// ---- formulas: read once into a row of steps, each of which takes numbers off a pile and puts one back
struct Formula {
    enum { NUM, ADD, SUB, MUL, DIV, POW, NEG, LESS, MORE, VAR, FN = 40 };
    struct Step {
        int op;
        float k;
    };
    std::vector<Step> s;
    std::string bad;    // what is wrong with it
    bool place = false; // it asks where it is
};
struct FormulaFn {
    const char* name;
    int takes;
};
static const FormulaFn FORMULA_FN[] = { { "sin", 1 }, { "cos", 1 }, { "abs", 1 }, { "sqrt", 1 }, { "floor", 1 }, { "fract", 1 }, { "sign", 1 }, { "exp", 1 }, { "log", 1 }, { "min", 2 }, { "max", 2 }, { "mod", 2 }, { "atan", 2 }, { "noise", 2 }, { "hills", 2 }, { "cells", 2 }, { "clamp", 3 }, { "mix", 3 }, { "smooth", 3 }, { "if", 3 } };
enum { FF_SIN, FF_COS, FF_ABS, FF_SQRT, FF_FLOOR, FF_FRACT, FF_SIGN, FF_EXP, FF_LOG, FF_MIN, FF_MAX, FF_MOD, FF_ATAN, FF_NOISE, FF_HILLS, FF_CELLS, FF_CLAMP, FF_MIX, FF_SMOOTH, FF_IF, FF_N };
static const char* const FORMULA_VAR[] = { "a", "b", "c", "x", "z", "p", "q", "r", "s", "seed", "pi" };
enum { FV_X = 3, FV_Z = 4, FV_N = 11 };
struct FormulaReader {
    const char* c;
    Formula& f;
    int deep = 0;
    void fail(const std::string& w) {
        if (f.bad.empty()) f.bad = w;
    }
    void put(int op, float k = 0) { f.s.push_back(Formula::Step{ op, k }); }
    bool eat(char k) {
        while (*c == ' ') c++;
        if (*c != k) return false;
        c++;
        return true;
    }
    void sum() { // the loosest first: < and >, then + and -, then * and /, then ^
        add();
        for (;;)
            if (eat('<')) add(), put(Formula::LESS);
            else if (eat('>')) add(), put(Formula::MORE);
            else return;
    }
    void add() {
        mul_();
        for (;;)
            if (!f.bad.empty()) return;
            else if (eat('+')) mul_(), put(Formula::ADD);
            else if (eat('-')) mul_(), put(Formula::SUB);
            else return;
    }
    void mul_() {
        minus();
        for (;;)
            if (!f.bad.empty()) return;
            else if (eat('*')) minus(), put(Formula::MUL);
            else if (eat('/')) minus(), put(Formula::DIV);
            else return;
    }
    void minus() {
        if (++deep > 60) return fail("too many brackets");
        if (eat('-')) minus(), put(Formula::NEG);
        else {
            one();
            if (eat('^')) minus(), put(Formula::POW);
        }
        deep--;
    }
    void one() {
        if (!f.bad.empty()) return;
        if (eat('(')) {
            sum();
            if (!eat(')')) fail("a bracket is not closed");
            return;
        }
        if ((*c >= '0' && *c <= '9') || *c == '.') {
            char* to = 0;
            const float k = strtof(c, &to);
            if (to == c) return fail("that is no number");
            c = to;
            return put(Formula::NUM, k);
        }
        std::string w;
        while ((*c >= 'a' && *c <= 'z') || (*c >= 'A' && *c <= 'Z') || *c == '_') w += (char)tolower(*c++);
        if (w.empty()) return fail(*c ? std::string("did not expect ") + *c : "something is missing at the end");
        for (int i = 0; i < FV_N; i++)
            if (w == FORMULA_VAR[i]) {
                f.place = f.place || i == FV_X || i == FV_Z;
                return put(Formula::VAR, (float)i);
            }
        for (int i = 0; i < FF_N; i++)
            if (w == FORMULA_FN[i].name) {
                if (!eat('(')) return fail(w + " wants brackets");
                for (int k = 0; k < FORMULA_FN[i].takes; k++) {
                    if (k && !eat(',')) return fail(w + " wants " + std::to_string(FORMULA_FN[i].takes) + " numbers");
                    sum();
                }
                if (!eat(')')) return fail(w + " wants " + std::to_string(FORMULA_FN[i].takes) + (FORMULA_FN[i].takes > 1 ? " numbers" : " number"));
                return put(Formula::FN + i);
            }
        fail("nobody knows " + w);
    }
};
static Formula formulaOf(const std::string& t) {
    Formula f;
    FormulaReader r = { t.c_str(), f };
    r.sum();
    while (*r.c == ' ') r.c++;
    if (f.bad.empty() && *r.c) f.bad = std::string("did not expect ") + *r.c;
    if (f.s.size() > 400) f.bad = "that is too long";
    int have = 0, most = 0; // how high the pile gets
    for (const Formula::Step& s : f.s) {
        have += s.op == Formula::NUM || s.op == Formula::VAR ? 1 : s.op == Formula::NEG ? 0 : s.op >= Formula::FN ? 1 - FORMULA_FN[s.op - Formula::FN].takes : -1;
        most = tmax(most, have);
    }
    if (f.bad.empty() && (have != 1 || most > 60)) f.bad = "that is too long";
    if (!f.bad.empty()) f.s.clear();
    return f;
}

// ---- dots, and the line through them
struct Dot2 {
    float x, z;
};
static std::vector<Dot2> lineThrough(const float* v, int n, int shape) { // shape: 0 straight, 1 bent, 2 a closed ring
    std::vector<Dot2> d, o;
    for (int i = 0; i < n; i++) d.push_back(Dot2{ v[i * 2], v[i * 2 + 1] });
    if (n < 3) return d;
    if (!shape) return d;
    const bool ring = shape == 2;
    auto at = [&](int i) { return ring ? d[(i + n) % n] : d[tmax(0, tmin(n - 1, i))]; };
    for (int i = 0; i < (ring ? n : n - 1); i++) {
        const Dot2 a = at(i - 1), b = at(i), c = at(i + 1), e = at(i + 2);
        for (int k = 0; k < 10; k++) {
            const float t = k / 10.0f, t2 = t * t, t3 = t2 * t, w0 = -.5f * t3 + t2 - .5f * t, w1 = 1.5f * t3 - 2.5f * t2 + 1, w2 = -1.5f * t3 + 2 * t2 + .5f * t, w3 = .5f * t3 - .5f * t2;
            o.push_back(Dot2{ a.x * w0 + b.x * w1 + c.x * w2 + e.x * w3, a.z * w0 + b.z * w1 + c.z * w2 + e.z * w3 });
        }
    }
    o.push_back(ring ? d[0] : d.back());
    return o;
}
#ifdef _MSC_VER
#pragma optimize("", on)
#endif
