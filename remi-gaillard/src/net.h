// net.h - a goal's net: knots and strings, one single layer. Included by ball.h, which gives it the balls and takes back what it did
// to them (Phys::nets).
//
// Position based: the knots fall, then every string that is too long pulls its two ends together, a few times over. A string only
// ever pulls. Tethers keep each knot within reach of the frame it hangs on, which is what stops a hard shot from stretching the net
// like rubber. The ball meets the sheet between the strings, not only the knots, and always stays on the side it came from.
// A net that hangs still goes to sleep and costs nothing until something touches it.
#pragma once
#include <queue>

struct Net {
    struct Str { int a, b; float l; };                  // a string between two knots
    struct Tie { int i, to; float l; };                 // knot i is never further than l from the pinned knot `to`
    struct Face { int a, b, c, d; };                    // one mesh of the net
    struct Tri { int a, b, c; float side; };
    struct Hit { int ball; vec3 from, p, dp; float invM, R, speed; bool still; std::vector<Tri> tri; };
    struct Held { float gone = 1, peak = 0; bool on = false; };
    static constexpr float KNOT = 0.004f, SLACK = 1.03f, SKIN = 0.004f, BEND = 900;      // kg of one knot; how much longer the strings are than the frame needs; stiffness against folding

    std::vector<vec3> x, v, was, old, sum; std::vector<float> w, cnt; std::vector<int> grp; std::vector<Str> str; std::vector<Tie> tie; std::vector<Face> face;
    std::vector<float> loose; float give = 0;      // a hard shot pulls net towards itself out of all the folds around: how much longer the strings get for a moment, and where (0 to 1)
    vec3 lo, hi; float limZ = 0, quiet = 0; bool awake = false, stale = true, drawn = false; static const int MOST = 40; Held held[MOST];      // MOST: balls it knows. limZ: the net cannot go past this z, there is a fence

    // ---- making one
    int knot(vec3 p, int pin) {      // pin: 0 hangs free, else which part of the frame holds it
        for (int i = 0; i < (int)x.size(); i++) if (len(x[i] - p) < 0.004f) { if (pin && !grp[i]) { grp[i] = pin; w[i] = 0; } return i; }
        x.push_back(p); grp.push_back(pin); w.push_back(pin ? 0 : 1 / KNOT); return (int)x.size() - 1;
    }
    void string(int a, int b, float slack) { for (const Str& s : str) if ((s.a == a && s.b == b) || (s.a == b && s.b == a)) return; Str s = { a, b, len(x[a] - x[b]) * slack }; str.push_back(s); }
    void mesh4(int a, int b, int c, int d, vec3 out) { if (dot(cross(x[b] - x[a], x[c] - x[a]), out) < 0) std::swap(b, d); Face f = { a, b, c, d }; face.push_back(f); }
    void finishBuild() {
        const int n = (int)x.size(); v.assign(n, V(0, 0, 0)); sum = v; cnt.assign(n, 0); loose = cnt; give = 0; int groups = 0; for (int g : grp) groups = tmax(groups, g);
        std::vector<std::vector<std::pair<int, float>>> to(n); for (const Str& s : str) { to[s.a].push_back({ s.b, s.l }); to[s.b].push_back({ s.a, s.l }); }
        for (int g = 1; g <= groups; g++) {      // the shortest way along the strings to each part of the frame
            std::vector<float> d(n, 1e9f); std::vector<int> src(n, -1); std::priority_queue<std::pair<float, int>> q; for (int i = 0; i < n; i++) if (grp[i] == g) { d[i] = 0; src[i] = i; q.push({ 0, i }); }
            while (!q.empty()) { float k = -q.top().first; int i = q.top().second; q.pop(); if (k > d[i]) continue; for (auto& e : to[i]) if (k + e.second < d[e.first]) { d[e.first] = k + e.second; src[e.first] = src[i]; q.push({ -d[e.first], e.first }); } }
            for (int i = 0; i < n; i++) if (w[i] > 0 && src[i] >= 0) { Tie t = { i, src[i], d[i] * 1.02f }; tie.push_back(t); }
        }
        std::vector<Hit> none; bounds(); awake = true; for (int i = 0; i < 480; i++) { solve(1 / 240.0f, 9.81f, none, 6); finish(1 / 240.0f, none, 3); } sleep();      // let it hang
    }
    void bounds() { lo = V(1e9f, 1e9f, 1e9f); hi = V(-1e9f, -1e9f, -1e9f); for (const vec3& p : x) { lo = V(tmin(lo.x, p.x), tmin(lo.y, p.y), tmin(lo.z, p.z)); hi = V(tmax(hi.x, p.x), tmax(hi.y, p.y), tmax(hi.z, p.z)); } }
    void struck(vec3 p, float speed) { const float k = 0.30f * smooth(8, 34, speed); if (k <= give) return; give = k; for (int i = 0; i < (int)x.size(); i++) { const vec3 d = x[i] - p; loose[i] = expf(-dot(d, d) / 1.21f); } }
    void sleep() { awake = false; quiet = give = 0; for (vec3& a : v) a = V(0, 0, 0); }
    void mark() { if (awake || stale) was = x; stale = awake; }      // where it was when the tick began, for drawing in between

    // ---- a ball against one triangle of the sheet
    static vec3 closest(vec3 p, vec3 a, vec3 b, vec3 c, float* k, bool& inside) {
        vec3 ab = b - a, ac = c - a, ap = p - a; inside = false; auto R = [&](float u, float s, float t) { k[0] = u; k[1] = s; k[2] = t; return a * u + b * s + c * t; };
        float d1 = dot(ab, ap), d2 = dot(ac, ap); if (d1 <= 0 && d2 <= 0) return R(1, 0, 0); vec3 bp = p - b; float d3_ = dot(ab, bp), d4 = dot(ac, bp); if (d3_ >= 0 && d4 <= d3_) return R(0, 1, 0);
        float vc = d1 * d4 - d3_ * d2; if (vc <= 0 && d1 >= 0 && d3_ <= 0) { float t = d1 / (d1 - d3_); return R(1 - t, t, 0); } vec3 cp = p - c; float d5 = dot(ab, cp), d6 = dot(ac, cp); if (d6 >= 0 && d5 <= d6) return R(0, 0, 1);
        float vb = d5 * d2 - d1 * d6; if (vb <= 0 && d2 >= 0 && d6 <= 0) { float t = d2 / (d2 - d6); return R(1 - t, 0, t); } float va = d3_ * d6 - d5 * d4; if (va <= 0 && d4 - d3_ >= 0 && d5 - d6 >= 0) { float t = (d4 - d3_) / ((d4 - d3_) + (d5 - d6)); return R(0, 1 - t, t); }
        float s = va + vb + vc; if (s < 1e-14f) return R(1, 0, 0); inside = true; return R(va / s, vb / s, vc / s);
    }
    // how deep the ball is in the sheet (negative: it is not), which way is out, and how the three knots share it
    float depth(const Tri& t, vec3 p, float R, vec3& dir, float* k) const {
        const vec3 a = x[t.a], b = x[t.b], c = x[t.c]; bool in; vec3 q = closest(p, a, b, c, k, in), e = p - q, n = cross(b - a, c - a); float l = len(n); if (l < 1e-9f) return -1; n = n * (t.side / l); float d = dot(e, n), el = len(e);
        if (in) dir = n; else if (d >= -1e-4f && el > 1e-5f) { dir = e * (1 / el); d = el; } else { if (el > R) return -1; dir = n; } return R + SKIN - d;
    }
    bool gather(Hit& k, float h) const {      // the triangles this ball could meet. false: none
        k.tri.clear(); k.dp = V(0, 0, 0); const float r = k.R + 0.06f + k.speed * h; if (k.p.x < lo.x - r || k.p.x > hi.x + r || k.p.y < lo.y - r || k.p.y > hi.y + r || k.p.z < lo.z - r || k.p.z > hi.z + r) return false;
        const float far = r + 0.36f; for (const Face& f : face) { vec3 e = x[f.a] - k.p; if (dot(e, e) > far * far) continue; Tri t[2] = { { f.a, f.b, f.c, 1 }, { f.a, f.c, f.d, 1 } }; for (Tri& u : t) { u.side = dot(cross(x[u.b] - x[u.a], x[u.c] - x[u.a]), k.from - x[u.a]) < 0 ? -1.0f : 1.0f; k.tri.push_back(u); } }
        return !k.tri.empty();
    }
    bool meets(const Hit& k) const { vec3 d; float b[3]; for (const Tri& t : k.tri) if (depth(t, k.p, k.R, d, b) > 0) return true; return false; }
    void push(Hit& k, float invM) {
        for (const Tri& t : k.tri) { vec3 d; float b[3], c = depth(t, k.p, k.R, d, b); if (c <= 0) continue; float s = invM + b[0] * b[0] * w[t.a] + b[1] * b[1] * w[t.b] + b[2] * b[2] * w[t.c]; if (s < 1e-6f) continue; c /= s;
            if (invM > 0) { k.dp += d * (c * invM); k.p += d * (c * invM); } x[t.a] += d * (-c * b[0] * w[t.a]); x[t.b] += d * (-c * b[1] * w[t.b]); x[t.c] += d * (-c * b[2] * w[t.c]); }
    }
    void keepIn() { for (int i = 0; i < (int)x.size(); i++) if (w[i] > 0) { if (x[i].y < 0.012f) x[i].y = 0.012f; if (limZ != 0 && fabsf(x[i].z) > fabsf(limZ)) x[i].z = limZ; } }

    // ---- one step: solve moves the knots and works out what the balls get; finish is called once those have been moved
    void solve(float h, float g, std::vector<Hit>& hits, int rounds) {
        const int n = (int)x.size(); old = x; for (int i = 0; i < n; i++) if (w[i] > 0) { v[i].y -= g * h; x[i] += v[i] * h; }
        for (int i = 0; i < n; i++) { sum[i] = V(0, 0, 0); cnt[i] = 0; } for (const Str& s : str) { sum[s.a] += x[s.b]; sum[s.b] += x[s.a]; cnt[s.a]++; cnt[s.b]++; } const float bend = tmin(0.4f, BEND * h * h); for (int i = 0; i < n; i++) if (w[i] > 0 && cnt[i] > 0) x[i] += (sum[i] * (1 / cnt[i]) - x[i]) * bend;
        give = give > 0.002f ? give * expf(-3.5f * h) : 0; const float g2 = give * 0.5f, g3 = give * 0.8f;
        for (int it = 0; it < rounds; it++) {
            for (const Str& s : str) { vec3 d = x[s.b] - x[s.a]; const float most = s.l * (1 + g2 * (loose[s.a] + loose[s.b])); float q = dot(d, d), W = w[s.a] + w[s.b]; if (q <= most * most || W <= 0) continue; float l = sqrtf(q); d = d * ((l - most) / (l * W)); x[s.a] += d * w[s.a]; x[s.b] += d * -w[s.b]; }
            for (const Tie& t : tie) { vec3 d = x[t.i] - x[t.to]; const float most = t.l * (1 + g3 * loose[t.i]); float q = dot(d, d); if (q > most * most) x[t.i] = x[t.to] + d * (most / sqrtf(q)); }
            for (Hit& k : hits) push(k, k.invM);
        }
    }
    void finish(float h, std::vector<Hit>& hits, float damp) {
        for (int it = 0; it < 2; it++) for (Hit& k : hits) push(k, 0); keepIn();
        const float keep = expf(-damp * h), ih = 1 / h; float most = 0; for (int i = 0; i < (int)x.size(); i++) { if (w[i] <= 0) continue; v[i] = (x[i] - old[i]) * (ih * keep); float q = dot(v[i], v[i]); if (q > 3600) v[i] = v[i] * (60 / sqrtf(q)); most = tmax(most, q); }
        bounds(); drawn = false; quiet += h; if (quiet > 5 || (quiet > 0.6f && most < 0.02f * 0.02f)) sleep();
    }
    // somebody walking into it
    bool body(vec3 a, vec3 b, float r, bool dry) {
        if (a.x < lo.x - r || a.x > hi.x + r || a.z < lo.z - r || a.z > hi.z + r) return false; bool any = false; for (int i = 0; i < (int)x.size(); i++) { if (w[i] <= 0) continue; vec3 p = x[i], e = V(p.x - a.x, 0, p.z - a.z); if (p.y > b.y + r) continue; float l = len(e); if (l >= r || l < 1e-4f) continue; any = true; if (dry) return true; x[i] += e * ((r - l) / l); } return any;
    }
    float strain() const { float m = 0; for (const Str& s : str) m = tmax(m, len(x[s.a] - x[s.b]) / s.l - 1); return m; }
};
