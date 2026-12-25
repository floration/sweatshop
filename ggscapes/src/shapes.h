// shapes.h - what the nodes need of things: a thing seen from above as heights, and something in between two things. Included by graph.h.
#pragma once
#include "roads.h"
#include <map>
#include <mutex>
#ifdef _MSC_VER
#pragma optimize("st", off) // small rather than fast; things.h comes next and sets it back
#pragma optimize("gs", on)
#endif

struct Print {
    static const int N = 128;
    float reach = 1; // it lies between -reach and reach
    std::vector<float> h;
    float at(float x, float z) const {
        const float u = (x / reach * .5f + .5f) * N - .5f, w = (z / reach * .5f + .5f) * N - .5f;
        if (!(u >= 0 && w >= 0 && u < N - 1 && w < N - 1)) return 0;
        const int i = (int)u, j = (int)w;
        const float* p = &h[j * N + i];
        return lerpf(lerpf(p[0], p[1], u - i), lerpf(p[N], p[N + 1], u - i), w - j);
    }
};
static std::shared_ptr<const Print> printOf(const AssetP& a) {
    static std::mutex mx;
    static std::map<std::string, std::shared_ptr<const Print>> made;
    if (!a || a->pieces.empty()) return std::shared_ptr<const Print>();
    const std::string key = assetText(*a);
    std::lock_guard<std::mutex> lk(mx);
    auto it = made.find(key);
    if (it != made.end()) return it->second;
    TileData t;
    stamp(*a, xfIdent(), 1, V(1, 1, 1), 0, t);
    std::vector<vec3> tri;
    float far_ = .05f;
    for (const Part& p : t.parts) {
        Xf m = partXf(p);
        grow::Verts k = grow::vertsOf(p.mesh);
        for (u32 i = 0; i + 2 < k.n; i += 3)
            for (int c = 0; c < 3; c++) {
                const float* q = k.p[i + c].p;
                vec3 w = mul(m, V(q[0], q[1], q[2]));
                far_ = tmax(far_, tmax(fabsf(w.x), fabsf(w.z)));
                tri.push_back(w);
            }
    }
    auto o = std::make_shared<Print>();
    const int N = Print::N;
    o->reach = far_ * 1.05f;
    o->h.assign(N * N, 0);
    for (size_t i = 0; i + 2 < tri.size(); i += 3) {
        float x[3], z[3];
        for (int c = 0; c < 3; c++) {
            x[c] = (tri[i + c].x / o->reach * .5f + .5f) * N - .5f;
            z[c] = (tri[i + c].z / o->reach * .5f + .5f) * N - .5f;
        }
        const float det = (x[1] - x[0]) * (z[2] - z[0]) - (x[2] - x[0]) * (z[1] - z[0]);
        if (fabsf(det) < 1e-9f) continue;
        const int b0 = tmax(0, (int)ceilf(tmin(z[0], tmin(z[1], z[2])))), b1 = tmin(N - 1, (int)floorf(tmax(z[0], tmax(z[1], z[2]))));
        const int c0 = tmax(0, (int)ceilf(tmin(x[0], tmin(x[1], x[2])))), c1 = tmin(N - 1, (int)floorf(tmax(x[0], tmax(x[1], x[2]))));
        for (int b = b0; b <= b1; b++)
            for (int c = c0; c <= c1; c++) {
                const float u = ((c - x[0]) * (z[2] - z[0]) - (x[2] - x[0]) * (b - z[0])) / det, w = ((x[1] - x[0]) * (b - z[0]) - (c - x[0]) * (z[1] - z[0])) / det;
                if (u < -.001f || w < -.001f || u + w > 1.001f) continue;
                float& q = o->h[b * N + c];
                q = tmax(q, tri[i].y + (tri[i + 1].y - tri[i].y) * u + (tri[i + 2].y - tri[i].y) * w);
            }
    }
    if (made.size() > 60) made.clear();
    made[key] = o;
    return o;
}
// Something between two models: when both are grown and of one kind, their knobs meet in the middle. Null when they have nothing in common.
static AssetP between(const AssetP& a, const AssetP& b, float t) {
    grow::Made p, q;
    if (!a || !b || a->pieces.size() != 1 || b->pieces.size() != 1 || !grow::parse(lib().m[a->pieces[0].mesh].name, p) || !grow::parse(lib().m[b->pieces[0].mesh].name, q) || p.kind != q.kind) return AssetP();
    const grow::Kind& kd = grow::KINDS[p.kind];
    for (int i = 0; i < kd.n; i++) {
        const grow::Knob& k = kd.k[i];
        if (k.words) p.v[i] = t < .5f ? p.v[i] : q.v[i];
        else p.v[i] = clampf(k.lo + floorf((lerpf(p.v[i], q.v[i], t) - k.lo) / k.step + .5f) * k.step, k.lo, k.hi);
    }
    for (int i = 0; i < 3; i++) p.c[i] = mix(p.c[i], q.c[i], t);
    auto o = std::make_shared<Asset>(*a);
    o->pieces[0].mesh = grow::meshOf(p);
    o->pieces[0].tint = mix(a->pieces[0].tint, b->pieces[0].tint, t);
    o->pieces[0].s = mix(a->pieces[0].s, b->pieces[0].s, t);
    return o;
}
