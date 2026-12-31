// hull.h - what things are really made of, for bullets, eyes and bodies: the same triangles you see. Included by world.h, filled once at startup by bakeHulls (meshes.h).
// Nothing in the game may stop a bullet, a look or a body where there's nothing to see. The self-test "solid" (solidtest.h) goes through every prop there is and checks that.
#pragma once
struct Hull {
    struct Node { vec3 lo, hi; int at, n; };   // n > 0: triangles at .. at + n. n = 0: the first half is the next node, the second one is node at
    bool made = false; std::vector<vec3> t; std::vector<Node> tree; vec3 lo, hi;   // t: three corners each
    float cell = .06f, ox = 0, oz = 0; int nx = 0, nz = 0; std::vector<float> top, low;   // from above: how high it reaches and how low it hangs over every few centimeters. top -1e9: nothing there

    void build() {
        made = true; const int n = (int)t.size() / 3; lo = V(1e9f, 1e9f, 1e9f); hi = lo * -1.0f; for (auto& p : t) { lo = V(tmin(lo.x, p.x), tmin(lo.y, p.y), tmin(lo.z, p.z)); hi = V(tmax(hi.x, p.x), tmax(hi.y, p.y), tmax(hi.z, p.z)); }
        tree.clear(); if (n) { std::vector<int> id(n); for (int i = 0; i < n; i++) id[i] = i; split(id, 0, n); std::vector<vec3> o(t.size()); for (int i = 0; i < n; i++) for (int k = 0; k < 3; k++) o[i * 3 + k] = t[id[i] * 3 + k]; t.swap(o); } }
    int split(std::vector<int>& id, int a, int b) {
        const int me = (int)tree.size(); tree.push_back(Node()); vec3 l = V(1e9f, 1e9f, 1e9f), h = l * -1.0f; for (int i = a; i < b; i++) for (int k = 0; k < 3; k++) { const vec3 p = t[id[i] * 3 + k]; l = V(tmin(l.x, p.x), tmin(l.y, p.y), tmin(l.z, p.z)); h = V(tmax(h.x, p.x), tmax(h.y, p.y), tmax(h.z, p.z)); }
        const vec3 e = V(1e-4f, 1e-4f, 1e-4f), s = h - l; tree[me].lo = l - e; tree[me].hi = h + e; tree[me].at = a; tree[me].n = b - a; if (b - a <= 4) return me;
        const int ax = s.x > s.y && s.x > s.z ? 0 : s.y > s.z ? 1 : 2; auto mid = [&](int i) { const vec3 q = t[i * 3] + t[i * 3 + 1] + t[i * 3 + 2]; return ax == 0 ? q.x : ax == 1 ? q.y : q.z; }; const int m = (a + b) / 2; std::nth_element(id.begin() + a, id.begin() + m, id.begin() + b, [&](int p, int q) { return mid(p) < mid(q); });
        split(id, a, m); const int k = split(id, m, b); tree[me].at = k; tree[me].n = 0; return me; }
    void footprint() {   // for bodies
        cell = tmax(.06f, tmax(hi.x - lo.x, hi.z - lo.z) / 160); ox = lo.x; oz = lo.z; nx = (int)((hi.x - lo.x) / cell) + 1; nz = (int)((hi.z - lo.z) / cell) + 1; top.assign(nx * nz, -1e9f); low.assign(nx * nz, 1e9f);
        for (size_t i = 0; i + 2 < t.size(); i += 3) { const vec3 a = t[i], u = t[i + 1] - a, v = t[i + 2] - a; const int n = tmin(400, 1 + (int)(tmax(len(u), tmax(len(v), len(v - u))) / (cell * .7f))); for (int j = 0; j <= n; j++) for (int k = 0; k + j <= n; k++) { const vec3 p = a + u * (j / (float)n) + v * (k / (float)n); const int x = tmin(nx - 1, tmax(0, (int)((p.x - ox) / cell))), z = tmin(nz - 1, tmax(0, (int)((p.z - oz) / cell))); float &q = top[z * nx + x], &w = low[z * nx + x]; q = tmax(q, p.y); w = tmin(w, p.y); } } }

    float hit(vec3 o, vec3 d) const {   // how far along d the first triangle is, or 2. It doesn't matter from which side, and starting inside of something hollow is fine
        if (tree.empty()) return 2; float best = 2; int st[64], n = 0; st[n++] = 0; const float O[3] = { o.x, o.y, o.z }, D[3] = { d.x, d.y, d.z };
        while (n) { const Node& q = tree[st[--n]]; const float L[3] = { q.lo.x, q.lo.y, q.lo.z }, H[3] = { q.hi.x, q.hi.y, q.hi.z }; float t0 = 0, t1 = tmin(1.0f, best); bool out = false;
            for (int i = 0; i < 3 && !out; i++) { if (fabsf(D[i]) < 1e-9f) { out = O[i] < L[i] || O[i] > H[i]; continue; } float a = (L[i] - O[i]) / D[i], b = (H[i] - O[i]) / D[i]; if (a > b) std::swap(a, b); t0 = tmax(t0, a); t1 = tmin(t1, b); out = t0 > t1; } if (out) continue;
            if (!q.n) { if (n < 62) { st[n++] = q.at; st[n++] = (int)(&q - &tree[0]) + 1; } continue; }
            for (int i = q.at; i < q.at + q.n; i++) { const vec3 a = t[i * 3], u = t[i * 3 + 1] - a, v = t[i * 3 + 2] - a, p = cross(d, v); const float det = dot(u, p); if (fabsf(det) < 1e-12f) continue; const vec3 s = o - a; const float b = dot(s, p) / det; if (b < 0 || b > 1) continue; const vec3 w = cross(s, u); const float c = dot(d, w) / det; if (c < 0 || b + c > 1) continue; const float k = dot(v, w) / det; if (k >= 0 && k <= 1 && k < best) best = k; } }
        return best; }
    bool blocks(int x, int z, float feet, float head) const { if (x < 0 || z < 0 || x >= nx || z >= nz) return false; const int c = z * nx + x; return top[c] > feet && low[c] < head; }
    float under(float x, float z, float r, float below_) const {   // the highest thing within r that isn't above below_, or -1e9
        float f = -1e9f; for (int j = (int)floorf((z - r - oz) / cell); j <= (int)floorf((z + r - oz) / cell); j++) for (int i = (int)floorf((x - r - ox) / cell); i <= (int)floorf((x + r - ox) / cell); i++) if (i >= 0 && j >= 0 && i < nx && j < nz && top[j * nx + i] <= below_) f = tmax(f, top[j * nx + i]); return f; }
    bool push(float& x, float& z, float r, float feet, float head) const {   // an upright body out of it, sideways
        bool any = false; for (int turn = 0; turn < 5; turn++) {
            float bd = r * r, bx = 0, bz = 0; bool hit_ = false; const int x0 = (int)floorf((x - r - ox) / cell), x1 = (int)floorf((x + r - ox) / cell), z0 = (int)floorf((z - r - oz) / cell), z1 = (int)floorf((z + r - oz) / cell); for (int j = tmax(0, z0); j <= tmin(nz - 1, z1); j++) for (int i = tmax(0, x0); i <= tmin(nx - 1, x1); i++) { if (!blocks(i, j, feet, head)) continue; const float cx = clampf(x, ox + i * cell, ox + (i + 1) * cell), cz = clampf(z, oz + j * cell, oz + (j + 1) * cell), q = (x - cx) * (x - cx) + (z - cz) * (z - cz); if (q < bd - 1e-9f) { bd = q; bx = cx; bz = cz; hit_ = true; } }
            if (!hit_) return any; any = true; if (bd > 1e-8f) { const float l = sqrtf(bd), k = (r + 1e-4f) / l; x = bx + (x - bx) * k; z = bz + (z - bz) * k; continue; }
            float best = 1e9f, tx = x, tz = z; for (int j = -1; j <= nz; j++) for (int i = -1; i <= nx; i++) { if (blocks(i, j, feet, head)) continue; const float cx = clampf(x, ox + i * cell, ox + (i + 1) * cell), cz = clampf(z, oz + j * cell, oz + (j + 1) * cell), q = (x - cx) * (x - cx) + (z - cz) * (z - cz); if (q < best) { best = q; tx = ox + (i + .5f) * cell; tz = oz + (j + .5f) * cell; } } x = tx; z = tz; }   // in the middle of it: the closest free spot, and from there on as usual
        return any; }
};
