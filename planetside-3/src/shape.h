// shape.h - what a shot at a vehicle hits: the models themselves, cut into small cubes (7 cm, of giants 30 cm), made once from the triangles you see.
// Without models (a war that is only counted) the plain block of trades.h stands in, see Game::hitCraft.
#pragma once
#include "models.h"
#include "gang.h"

struct Shape {
    float cell = .10f;
    vec3 lo = { 0, 0, 0 }, hi = { 0, 0, 0 };
    int n[3] = { 0, 0, 0 };
    std::vector<u8> full;

    void make(const Vtx* v, u32 count, float cell_) {
        cell = cell_;
        if (count < 3) return;
        lo = V(1e9f, 1e9f, 1e9f), hi = lo * -1.0f;
        for (u32 i = 0; i < count; i++)
            for (int k = 0; k < 3; k++) (&lo.x)[k] = tmin((&lo.x)[k], v[i].p[k]), (&hi.x)[k] = tmax((&hi.x)[k], v[i].p[k]);
        for (int k = 0; k < 3; k++) n[k] = 1 + (int)(((&hi.x)[k] - (&lo.x)[k]) / cell);
        full.assign((size_t)n[0] * n[1] * n[2], 0);
        const float s = cell * .6f;
        for (u32 i = 0; i + 2 < count; i += 3) {
            const vec3 a = V(v[i].p[0], v[i].p[1], v[i].p[2]), b = V(v[i + 1].p[0], v[i + 1].p[1], v[i + 1].p[2]) - a, c = V(v[i + 2].p[0], v[i + 2].p[1], v[i + 2].p[2]) - a;
            const int nb = 1 + (int)(len(b) / s), nc = 1 + (int)(len(c) / s);
            for (int x = 0; x <= nb; x++)
                for (int y = 0; y <= nc; y++) {
                    const float p = (float)x / nb, q = (float)y / nc;
                    if (p + q > 1.0001f) break;
                    full[at(a + b * p + c * q)] = 1;
                }
        }
    }
    size_t at(vec3 p) const {
        int k[3];
        for (int i = 0; i < 3; i++) k[i] = tmin(n[i] - 1, tmax(0, (int)(((&p.x)[i] - (&lo.x)[i]) / cell)));
        return ((size_t)k[2] * n[1] + k[1]) * n[0] + k[0];
    }
    // x: where the piece stands. d is the whole way, t from 0 to 1; only something nearer than t counts
    bool hit(const Xf& x, vec3 p, vec3 d, float& t) const {
        if (full.empty()) return false;
        const vec3 r = p - x.t, o = V(dot(r, x.x), dot(r, x.y), dot(r, x.z)) - lo, q = V(dot(d, x.x), dot(d, x.y), dot(d, x.z));
        const float *O = &o.x, *Q = &q.x;
        float t0 = 0, t1 = t;
        for (int k = 0; k < 3; k++) {
            const float end = n[k] * cell;
            if (fabsf(Q[k]) < 1e-7f) {
                if (O[k] < 0 || O[k] > end) return false;
                continue;
            }
            float a = -O[k] / Q[k], b = (end - O[k]) / Q[k];
            if (a > b) std::swap(a, b);
            t0 = tmax(t0, a), t1 = tmin(t1, b);
            if (t0 > t1) return false;
        }
        int c[3], go[3];
        float next[3], by[3];
        for (int k = 0; k < 3; k++) { // from cube to cube
            c[k] = tmin(n[k] - 1, tmax(0, (int)((O[k] + Q[k] * t0) / cell)));
            go[k] = Q[k] > 0 ? 1 : -1;
            const bool still = fabsf(Q[k]) < 1e-7f;
            by[k] = still ? 1e9f : cell / fabsf(Q[k]), next[k] = still ? 1e9f : ((c[k] + (go[k] > 0)) * cell - O[k]) / Q[k];
        }
        while (t0 <= t1) {
            if (full[((size_t)c[2] * n[1] + c[1]) * n[0] + c[0]]) { t = t0; return true; }
            const int k = next[0] < next[1] ? next[0] < next[2] ? 0 : 2 : next[1] < next[2] ? 1 : 2;
            t0 = tmax(t0, next[k]), next[k] += by[k], c[k] += go[k];
            if (c[k] < 0 || c[k] >= n[k]) return false;
        }
        return false;
    }
};
static Shape SHAPE[M_COUNT];
static bool SHAPED = false;
static void makeShapes(const models::Builder& b) {
    if (SHAPED) return;
    std::vector<int> todo;
    for (int i = M_TANK; i <= M_WHEELB; i++) todo.push_back(i);
    for (int i = M_HULL0; i < M_STILT0 + 2; i++) if (i != M_ROTOR) todo.push_back(i);
    gang().run((int)todo.size(), 1, [&](int k) {
        const int i = todo[k];
        SHAPE[i].make(b.v.data() + b.range[i].first, b.range[i].count, i >= M_GIANT0 ? .30f : .07f);
    });
    size_t all = 0;
    for (int i : todo) all += SHAPE[i].full.size();
    LOG("shapes of %d pieces of machines, %d KB", (int)todo.size(), (int)(all >> 10));
    SHAPED = true;
}
