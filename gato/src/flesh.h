// flesh.h - what lies between the bones and the skin. Bones alone bend a skin like a hose: it pinches in the crease and the folded leg stays thin.
// Here every vertex is moved by hand each frame: 1 the bones, 2 relaxing (the skin is smoothed over its neighbours and gets its own detail back, so creases open up),
// 3 volume: a folded hind leg fills up into one round haunch, the shoulder blade of a loaded leg stands out over the back, 4 the body goes flat and wide where it lies on the ground, legs and paws never do, 5 new normals.
#pragma once
#include "cat.h"
#include <unordered_map>
#include <array>
#include <algorithm>

struct Flesh {
    const CatModel* m = 0; int n = 0; std::vector<int> act, nbAt, nb, twin; std::vector<float> amt, haunch[2], blade[2], soft, rump, belly; std::vector<vec3> det, P, Q1, D, D1, N; std::vector<u32> tri; std::vector<float> out; float puffed[2] = {}, blades[2] = {}; bool plain = false;
    static const int RELAX = 12, SPREAD = 6;

    void init(const CatModel* M) {
        m = M; n = (int)M->v.size(); P.resize(n); Q1.resize(n); D.assign(n, V(0, 0, 0)); D1 = D; N.resize(n); amt.assign(n, 0); soft.assign(n, 0); rump = belly = soft; det.assign(n, V(0, 0, 0)); for (int s = 0; s < 2; s++) { haunch[s].assign(n, 0); blade[s].assign(n, 0); } out.assign((size_t)n * 8, 0);
        // vertices that lie on each other are one
        twin.resize(n); { std::unordered_map<unsigned long long, int> at; for (int i = 0; i < n; i++) { const vec3 p = M->v[i].p; auto k = [](float f) { return (unsigned long long)(long long)floorf(f * 200000 + .5f) & 0xfffff; }; const unsigned long long key = k(p.x) | k(p.y) << 20 | k(p.z) << 40 | (unsigned long long)(M->v[i].k[0] & 15) << 60; auto f = at.find(key); if (f == at.end()) { at[key] = i; twin[i] = i; } else twin[i] = f->second; } }
        std::vector<std::vector<int>> e(n); for (size_t t = 0; t + 2 < M->ix.size(); t += 3) for (int k = 0; k < 3; k++) { const int a = twin[M->ix[t + k]], b = twin[M->ix[t + (k + 1) % 3]]; if (a == b) continue; if (std::find(e[a].begin(), e[a].end(), b) == e[a].end()) e[a].push_back(b); if (std::find(e[b].begin(), e[b].end(), a) == e[b].end()) e[b].push_back(a); }
        for (int i = 0; i < n; i++) {
            const CatV& v = M->v[i]; if (v.k[0] != 0 || twin[i] != i || e[i].size() < 3) continue; float head = 0; for (int k = 0; k < 4; k++) { const char* s = M->j[v.j[k]].name; if (!strncmp(s, "Head", 4) || !strncmp(s, "Jaw", 3) || !strncmp(s, "Ear", 3) || !strncmp(s, "joint", 5) || !strncmp(s, "Eye", 3) || !strncmp(s, "Neck2", 5)) head += v.w[k] / 255.0f; }
            const vec3 p = v.p; const float a = (1 - smooth(.130f, .168f, p.z) * smooth(.15f, .19f, p.y)) * (1 - smooth(.0f, .3f, head)); if (a <= 0) continue; amt[i] = a * (1 - smooth(-.185f, -.235f, p.z) * smooth(.185f, .20f, p.y)); if (amt[i] <= 0) { amt[i] = 0; continue; } act.push_back(i); soft[i] = smooth(.03f, .07f, p.y);
            const float notTail = 1 - smooth(-.160f, -.178f, p.z) * smooth(.185f, .20f, p.y);
            float leg = 0; for (int k = 0; k < 4; k++) { const char* s = M->j[v.j[k]].name; if (!strncmp(s, "Knee", 4) || !strncmp(s, "Ankle", 5) || !strncmp(s, "Toe", 3) || !strncmp(s, "Elbow", 5) || !strncmp(s, "Wrist", 5) || !strncmp(s, "Shoulder", 8) || !strncmp(s, "Finger", 6)) leg += v.w[k] / 255.0f; }
            rump[i] = smooth(.035f, -.045f, p.z) * smooth(.10f, .14f, p.y) * (1 - smooth(.2f, .7f, leg)) * (1 - smooth(-.148f, -.170f, p.z) * smooth(.195f, .215f, p.y)); belly[i] = smooth(.185f, .145f, p.y) * smooth(-.105f, -.050f, p.z) * smooth(.165f, .120f, p.z) * (1 - smooth(.15f, .6f, leg));
            for (int s = 0; s < 2; s++) { const float x = s ? -p.x : p.x; haunch[s][i] = smooth(.002f, .020f, x) * smooth(.082f, .122f, p.y) * smooth(.012f, -.030f, p.z) * notTail; blade[s][i] = expf(-((x - .021f) * (x - .021f)) / (.013f * .013f) - ((p.z - .132f) * (p.z - .132f)) / (.030f * .030f)) * smooth(.200f, .240f, p.y); }
        }
        nbAt.resize(act.size() + 1); for (size_t k = 0; k < act.size(); k++) { nbAt[k] = (int)nb.size(); for (int j : e[act[k]]) nb.push_back(j); } nbAt[act.size()] = (int)nb.size();
        for (size_t t = 0; t + 2 < M->ix.size(); t += 3) if (amt[twin[M->ix[t]]] > 0 || amt[twin[M->ix[t + 1]]] > 0 || amt[twin[M->ix[t + 2]]] > 0) for (int k = 0; k < 3; k++) tri.push_back(M->ix[t + k]);
        for (int i = 0; i < n; i++) P[i] = M->v[i].p; relax(P, Q1, RELAX); for (int i : act) det[i] = M->v[i].p - P[i];
        legs();
    }
    // ---- legs and paws. They keep their thickness whatever happens: every point turns around the middle of its own section of the leg (so a bend can't make it thinner),
    // and a section that would go into the ground is lifted out as a whole, never pressed flat. The toe beans are pieces of their own that ride along in the sole
    static const int NB = 40; struct Bean { std::vector<int> v, under; vec3 at; quat q; int limb; float t; }; struct Pair { int a, b, part; float d; };
    std::vector<int> limb, legV; std::vector<float> lam, along; std::vector<vec3> cor; std::vector<Bean> beans; std::vector<Pair> pairs;
    void legs() {
        cnt.assign(n, 0); limb.assign(n, -1); lam.assign(n, 0); along.assign(n, 0); cor.assign(n, V(0, 0, 0)); std::vector<std::array<float, 5>> wt(n);
        static const char* const B[2][4] = { { "Shoulder_", "Elbow_", "Wrist_", "Fingers1_" }, { "Hip_", "Knee_", "Ankle_", "Toes1_" } };
        auto bone = [&](int j, int& k) { for (; j >= 0; j = m->j[j].parent) for (int h = 0; h < 2; h++) for (k = 0; k < 4; k++) { const size_t l = strlen(B[h][k]); if (!strncmp(m->j[j].name, B[h][k], l)) return h * 2 + (m->j[j].name[l] == 'R'); } return -1; };
        std::vector<int> jl(m->j.size()), jk(m->j.size()); for (size_t j = 0; j < jl.size(); j++) { int k = 0; jl[j] = bone((int)j, k); jk[j] = k; }
        vec3 line[4][5]; float ln[4][5]; for (int l = 0; l < 4; l++) {
            auto at = [&](const char* s) { return m->j[m->find((std::string(s) + (l & 1 ? "R" : "L")).c_str())].p; }; for (int k = 0; k < 4; k++) line[l][k] = at(B[l / 2][k]);
            line[l][4] = line[l][3] + norm(at(l < 2 ? "Fingers2_" : "Toes2_") - line[l][3]) * .030f; ln[l][0] = 0; for (int k = 1; k < 5; k++) ln[l][k] = ln[l][k - 1] + len(line[l][k] - line[l][k - 1]); }
        for (int i : act) {
            const CatV& v = m->v[i]; float s[4] = {}; for (int k = 0; k < 4; k++) if (jl[v.j[k]] >= 0) s[jl[v.j[k]]] += v.w[k] / 255.0f; int l = 0; for (int k = 1; k < 4; k++) if (s[k] > s[l]) l = k; if (s[l] < .1f) continue;
            auto& w = wt[i]; w = { 1, 0, 0, 0, 0 }; float leg = 0; for (int k = 0; k < 4; k++) if (v.w[k] && jl[v.j[k]] == l) { const float x = v.w[k] / 255.0f; w[1 + jk[v.j[k]]] += x; w[0] -= x; leg += l < 2 || jk[v.j[k]] > 0 ? x : x * smooth(.165f, .130f, v.p.y); } limb[i] = l; lam[i] = smooth(.35f, .85f, leg);
            float bd = 9; for (int k = 0; k < 4; k++) { const vec3 a = line[l][k], u = line[l][k + 1] - a; const float h = clampf(dot(v.p - a, u) / dot(u, u), 0, 1), d = len(v.p - a - u * h); if (d < bd) { bd = d; along[i] = (ln[l][k] + h * (ln[l][k + 1] - ln[l][k])) / ln[l][4] * (NB - 1); } }
        }
        for (int t = 0; t < 10; t++) { const std::vector<float> b = along; for (size_t k = 0; k < act.size(); k++) { const int i = act[k]; if (limb[i] < 0) continue; float s = 0; int c = 0; for (int q = nbAt[k]; q < nbAt[k + 1]; q++) if (limb[nb[q]] == limb[i]) { s += b[nb[q]]; c++; } if (c) along[i] = b[i] * .4f + s / c * .6f; } }
        // the middle of a section: the mean of everything on this leg that listens to the same bones just as much
        std::vector<float> ar(n, 0); for (size_t t = 0; t < tri.size(); t += 3) { const int a = twin[tri[t]], b = twin[tri[t + 1]], c = twin[tri[t + 2]]; const float s = len(cross(m->v[b].p - m->v[a].p, m->v[c].p - m->v[a].p)); ar[a] += s; ar[b] += s; ar[c] += s; }
        std::vector<int> of[4]; for (int i : act) if (limb[i] >= 0) of[limb[i]].push_back(i);
        for (int i : act) if (lam[i] > 0) { legV.push_back(i); vec3 s = V(0, 0, 0); float ws = 0; for (int j : of[limb[i]]) { float d = 0; for (int k = 0; k < 5; k++) { const float e = wt[i][k] - wt[j][k]; d += e * e; } if (d > .16f) continue; const float w = ar[j] * expf(-d / (.10f * .10f)); s += m->v[j].p * w; ws += w; } cor[i] = ws > 0 ? s * (1 / ws) : m->v[i].p; }
        // for the self-test: points that lie across from each other, and how thick the leg is between them
        for (int l = 0; l < 4; l++) {
            vec3 mid[NB] = {}; float mw[NB] = {}; for (int i : of[l]) { const int b = (int)(along[i] + .5f); mid[b] += m->v[i].p * ar[i]; mw[b] += ar[i]; } for (int b = 0; b < NB; b++) if (mw[b] > 0) mid[b] = mid[b] * (1 / mw[b]);
            for (int i : of[l]) if (lam[i] > .6f) { const vec3 c = mid[(int)(along[i] + .5f)], o = m->v[i].p - c; int bj = -1; float best = -.85f; for (int j : of[l]) if (fabsf(along[j] - along[i]) < 1.2f) { const float d = dot(norm(o), norm(m->v[j].p - c)); if (d < best) { best = d; bj = j; } } if (bj < 0) continue; const float d = len(m->v[i].p - m->v[bj].p); if (d > .009f && along[i] > NB * .1f) pairs.push_back({ i, bj, l * 10 + tmin(9, (int)(along[i] * 10 / NB)), d }); }
        }
        for (int i = 0; i < n; i++) if (m->v[i].k[0] == 11 && m->v[i].k[1]) { const size_t b = m->v[i].k[1] - 1; if (beans.size() <= b) beans.resize(b + 1); beans[b].v.push_back(i); }
        for (Bean& b : beans) {
            vec3 c = V(0, 0, 0); for (int i : b.v) c += m->v[i].p * (1.0f / b.v.size()); std::vector<std::pair<float, int>> d; for (int i : legV) d.push_back({ len(m->v[i].p - c) + (m->v[i].n.y > -.2f ? .02f : 0), i }); std::sort(d.begin(), d.end());
            b.at = V(0, 0, 0); b.t = 0; for (int k = 0; k < 8; k++) { b.under.push_back(d[k].second); b.at += m->v[d[k].second].p * .125f; b.t += along[d[k].second] * .125f; } b.limb = limb[d[0].second];
        }
    }
    // how thick the thinnest part of the legs is, 1: as thick as at rest. part: leg * 10 + how far down it, 0 to 9
    float thick(int* part, int from = 0) const {
        float s[2][40] = {}, c[2][40] = {}; for (int t = 0; t < 2; t++) for (const Pair& q : pairs) { const float r = tmin(1.2f, len(P[q.a] - P[q.b]) / q.d); if (t && r * c[0][q.part] > s[0][q.part]) continue; s[t][q.part] += r; c[t][q.part]++; }
        float w = 9; for (int i = 0; i < 40; i++) if (i % 10 >= from && c[1][i] > 3 && s[1][i] / c[1][i] < w) { w = s[1][i] / c[1][i]; *part = i; } return w;
    }
    // the turns of all joints, written so that they can be averaged. A leg folded all the way is turned by about 180 degrees against the bone above it; which way around it got there is remembered, or the skin would flip to the other side
    std::vector<quat> qs, rel; void turns(const CatRig& g) {
        const size_t nj = g.q.size(); if (rel.size() != nj) { rel.assign(nj, Q(0, 0, 0, 1)); qs.resize(nj); } std::vector<u8> done(nj, 0);
        for (size_t left = nj; left;) { const size_t was = left; for (size_t j = 0; j < nj; j++) { const int a = g.par[j]; if (done[j] || (a >= 0 && !done[a])) continue; quat r = a < 0 ? g.q[j] : conj(qs[a]) * g.q[j]; const quat& o = rel[j]; const float d = r.x * o.x + r.y * o.y + r.z * o.z + r.w * o.w; if (d < 0 ? r.w <= .35f : r.w < -.35f) r = Q(-r.x, -r.y, -r.z, -r.w); rel[j] = r; qs[j] = a < 0 ? r : qs[a] * r; done[j] = 1; left--; } if (left == was) break; }
    }
    quat mixq(const CatV& v) const { float x = 0, y = 0, z = 0, w = 0; for (int k = 0; k < 4; k++) if (v.w[k]) { const quat& b = qs[v.j[k]]; const float s = v.w[k]; x += b.x * s; y += b.y * s; z += b.z * s; w += b.w * s; } return qn(Q(x, y, z, w)); }
    void ride() { for (const Bean& b : beans) { vec3 c = V(0, 0, 0); for (int i : b.under) c += P[i] * .125f; for (int i : b.v) { P[i] = c + rot(b.q, m->v[i].p - b.at); N[i] = rot(b.q, m->v[i].n); } } }
    void full() {   // where a leg got thinner anyway (folded hard, or smoothed too much), the two sides push each other apart again
        for (int t = 0; t < 3; t++) {
            for (int i : act) { D[i] = V(0, 0, 0); cnt[i] = 0; } for (const Pair& q : pairs) { const vec3 d = P[q.a] - P[q.b]; const float l = len(d); if (l < 1e-5f) continue; const vec3 e = d * (tmin(.006f, tmax(0.f, q.d * .92f - l) * .5f) / l); D[q.a] += e; D[q.b] += e * -1.f; cnt[q.a]++; cnt[q.b]++; }
            for (int i : act) if (cnt[i] > 1) D[i] = D[i] * (1 / cnt[i]); relax(D, D1, 6); for (int i : legV) P[i] += D[i] * (lam[i] * smooth(2, 7, along[i]) * (1 + .8f * smooth(10, 16, along[i])));
        }
    }
    std::vector<float> cnt;
    void stand(const CatRig& g) {   // lift what is in the ground, section by section
        float lo[4][NB]; for (auto& a : lo) for (float& f : a) f = 9; for (int i : legV) if (lam[i] > .3f) { float& f = lo[limb[i]][(int)(along[i] + .5f)]; f = tmin(f, P[i].y - g.gnd[limb[i]]); } for (const Bean& b : beans) { float& f = lo[b.limb][(int)(b.t + .5f)]; for (int i : b.v) f = tmin(f, P[i].y - g.gnd[b.limb]); }
        float up[4][NB]; for (int l = 0; l < 4; l++) { float a[NB]; for (int k = 0; k < NB; k++) { float w = 9; for (int e = -3; e <= 3; e++) if (k + e >= 0 && k + e < NB) w = tmin(w, lo[l][k + e] + .0008f); const float S = .005f; a[k] = w > S ? 0 : w < -S ? -w : (S - w) * (S - w) / (4 * S); /* touching down is soft */ } for (int t = 0; t < 3; t++) { for (int k = 0; k < NB; k++) up[l][k] = a[tmax(0, k - 1)] * .25f + a[k] * .5f + a[tmin(NB - 1, k + 1)] * .25f; memcpy(a, up[l], sizeof a); } }
        for (int i : legV) { const float t = clampf(along[i], 0, NB - 1.001f); const int k = (int)t; P[i].y += lerpf(up[limb[i]][k], up[limb[i]][k + 1], t - k) * lam[i]; }
    }
    void relax(std::vector<vec3>& a, std::vector<vec3>& b, int times) const {   // the result is in a
        b = a; for (int t = 0; t < times; t++) { for (size_t k = 0; k < act.size(); k++) { vec3 s = V(0, 0, 0); const int f = nbAt[k], l = nbAt[k + 1]; for (int q = f; q < l; q++) { const vec3& o = a[nb[q]]; s.x += o.x; s.y += o.y; s.z += o.z; } const float w = .6f / (l - f); const vec3& c = a[act[k]]; b[act[k]] = V(c.x * .4f + s.x * w, c.y * .4f + s.y * w, c.z * .4f + s.z * w); } a.swap(b); }
    }
    // the push that brings a point at d from the middle of a round muscle (half as big as ax, ay, ae along x, y, z) out to its surface; what is outside already hardly moves, and folds keep their order
    static vec3 fill(vec3 d, vec3 X, vec3 Y, vec3 Z, float ax, float ay, float ae, float most, bool side = true) { const float x = dot(d, X) / ax, y = dot(d, Y) / ay, z = dot(d, Z) / ae, r = sqrtf(x * x + y * y + z * z); if (r > 1.7f || r < .05f) return V(0, 0, 0); const float r1 = 1 + .12f * logf(1 + expf((r - 1) / .12f)); const vec3 o = d * ((r1 - r) / r); const float L = len(o); return L < 1e-6f ? V(0, 0, 0) : o * (most * tanhf(L / most) / L * smooth(.05f, .3f, r) * (side ? smooth(-.35f, .30f, x / r) : 1.f)); }
    void update(const CatRig& g, const Pose& po, const M34& B) {
        const size_t nj = g.q.size(); std::vector<M34> J(nj); for (size_t i = 0; i < nj; i++) { J[i].x = rot(g.q[i], V(1, 0, 0)); J[i].y = rot(g.q[i], V(0, 1, 0)); J[i].z = rot(g.q[i], V(0, 0, 1)); J[i].t = g.p[i] - rot(g.q[i], g.r[i]); }
        const float puff = clampf(po.puff, 0, 1); turns(g);
        for (int i = 0; i < n; i++) {
            const CatV& v = m->v[i]; vec3 r = v.p; if (puff > 0 && v.k[0] == 0) { const float t = smooth(-.17f, -.25f, r.z) * (r.y > .17f ? 1.f : 0.f); r += v.n * (puff * (t * .013f + (1 - t) * .004f * smooth(.17f, .24f, r.y) * (r.z < .20f ? 1.f : 0.f))); }
            vec3 p = V(0, 0, 0), q = V(0, 0, 0); for (int k = 0; k < 4; k++) if (v.w[k]) { const float w = v.w[k] / 255.0f; const M34& j = J[v.j[k]]; p += mpt(j, r) * w; q += mdir(j, v.n) * w; } P[i] = p; N[i] = q;
            if (lam[i] > 0 && !plain) { vec3 c = V(0, 0, 0); for (int k = 0; k < 4; k++) if (v.w[k]) c += mpt(J[v.j[k]], cor[i]) * (v.w[k] / 255.0f); P[i] = mixv(p, c + rot(mixq(v), r - cor[i]), lam[i]); }
        }
        for (Bean& b : beans) b.q = mixq(m->v[b.v[0]]);
        const bool land = g.floorY > -1; auto floorAt = [&](float z) { return lerpf(g.gHs, g.gFs, clampf((z + .15f) / .30f, 0, 1)); };
        if (!plain) {
            // ---- relax
            std::vector<vec3>& S = Q1; S = P; static thread_local std::vector<vec3> T; T = P; relax(S, T, RELAX);
            for (int i : act) D[i] = (S[i] + rot(mixq(m->v[i]), det[i]) - P[i]) * (amt[i] * (1 - .5f * lam[i]));
            for (int i : act) P[i] += D[i];
            // ---- volume, as a push for every vertex; the pushes are smoothed over the skin before they are used
            for (int i : act) D[i] = V(0, 0, 0);
            for (int s = 0; s < 2; s++) {
                const float sg = s ? -1.f : 1.f; const vec3 h = g.p[g.jHip[s]], k = g.p[g.jKn[s]], a = g.p[g.jAn[s]], rx = rot(g.q[g.jRoot], V(sg, 0, 0)); const float l = len(g.r[g.jKn[s]] - g.r[g.jHip[s]]) + len(g.r[g.jAn[s]] - g.r[g.jKn[s]]), f = puffed[s] = smooth(.74f, .42f, len(a - h) / l);
                if (f > 0) {   // hip, knee and heel close together: thigh and shin are one round muscle
                    const vec3 mid = (h + a) * .5f; vec3 e = k - mid; e = e - rx * dot(e, rx); const float ke = len(e); e = norm(e); const vec3 u = cross(e, rx); const vec3 c = mid + e * (ke * .30f) + rx * (dot(h - mid, rx) + .004f); const float ax = .041f, ay = tmax(.5f * len(a - h) + .030f, .052f), ae = tmax(ke * .62f + .044f, .062f);
                    for (int i : act) { const float w = haunch[s][i]; if (w > 0) D[i] += fill(P[i] - c, rx, u, e, ax, ay, ae, .045f) * (w * f); }
                }
                const float b = blades[s] = g.scapUp[s]; if (fabsf(b) > 1e-5f) { const vec3 up = rot(g.q[g.jSp[5]], V(0, 1, 0)); for (int i : act) if (blade[s][i] > .01f) D[i] += up * (b * blade[s][i]); }
            }
            // both hind legs folded: the rump between them is one ball
            { const float f = tmin(puffed[0], puffed[1]) * (1 - .6f * fabsf(puffed[0] - puffed[1])); if (f > 0) { const quat R = g.q[g.jRoot]; const vec3 rx = rot(R, V(1, 0, 0)), u = rot(R, V(0, 1, 0)), e = rot(R, V(0, 0, 1)), c = g.p[g.jRoot] - u * .014f - e * .012f; for (int i : act) if (rump[i] > 0) D[i] += fill(P[i] - c, rx, u, e, .064f, .060f, .074f, .030f, false) * (rump[i] * f); } }
            relax(D, D1, SPREAD); for (int i : act) P[i] += D[i] * amt[i];
            // lying down the belly sinks onto the ground
            if (land) { const float lie = smooth(.125f, .085f, g.p[g.jRoot].y - g.gHs) * smooth(.150f, .115f, g.p[g.jSp[5]].y - g.gFs) * smooth(.75f, .25f, fabsf(po.roll)); if (lie > 0) { for (int i : act) D[i] = V(0, -clampf(P[i].y - floorAt(P[i].z) + .004f, 0, .045f) * belly[i] * lie, 0); relax(D, D1, SPREAD); for (int i : act) P[i] += D[i] * amt[i]; } }
            // ---- weight: the underside goes flat on the ground and the flesh goes to the sides
            if (land) {
                const vec3 mid = (g.p[g.jRoot] + g.p[g.jSp[5]]) * .5f, ax = norm(V(g.p[g.jSp[5]].x - g.p[g.jRoot].x, 0, g.p[g.jSp[5]].z - g.p[g.jRoot].z)), sd = V(ax.z, 0, -ax.x);
                for (int i : act) { D[i] = V(0, 0, 0); const float fl = floorAt(P[i].z), K = .016f * soft[i] + .0005f, dy = P[i].y - fl; if (dy > K) continue; const float hh = (K - fabsf(dy)) / K, up = tmax(dy, 0.0f) + (hh > 0 ? hh * hh * K * .25f : 0) - dy; const float x = dot(P[i] - mid, sd); D[i] = V(0, up, 0) + sd * (clampf(x / .03f, -1, 1) * tmin(up, .012f) * .55f * soft[i]); D[i] = D[i] * (1 - lam[i]); }
                relax(D, D1, 3); for (int i : act) P[i] += D[i] * (1 - lam[i]);
            }
            full(); if (land) { ride(); stand(g); }
        }
        if (land) for (int i = 0; i < n; i++) if (m->v[i].k[0] == 0) { const float l = plain ? 0 : lam[i], fl = l > 0 ? lerpf(floorAt(P[i].z), g.gnd[limb[i]] - .004f, l) : floorAt(P[i].z); if (P[i].y < fl) P[i].y = fl; }
        ride(); for (int i = 0; i < n; i++) if (twin[i] != i && amt[twin[i]] > 0) P[i] = P[twin[i]];
        // ---- normals of everything that was moved
        for (int i : act) D[i] = V(0, 0, 0); for (size_t t = 0; t < tri.size(); t += 3) { const int a = twin[tri[t]], b = twin[tri[t + 1]], c = twin[tri[t + 2]]; const vec3 f = cross(P[b] - P[a], P[c] - P[a]); if (amt[a] > 0) D[a] += f; if (amt[b] > 0) D[b] += f; if (amt[c] > 0) D[c] += f; }
        for (int i : act) if (len(D[i]) > 1e-12f) N[i] = norm(mixv(norm(N[i]), norm(D[i]), clampf(amt[i] * 1.5f, 0, 1)));
        for (int i = 0; i < n; i++) { const vec3 w = mpt(B, P[i]), q = mdir(B, N[amt[twin[i]] > 0 ? twin[i] : i]); float* o = &out[(size_t)i * 8]; o[0] = w.x; o[1] = w.y; o[2] = w.z; o[4] = q.x; o[5] = q.y; o[6] = q.z; }
    }
    vec3 at(int i) const { return V(out[(size_t)i * 8], out[(size_t)i * 8 + 1], out[(size_t)i * 8 + 2]); }
};
