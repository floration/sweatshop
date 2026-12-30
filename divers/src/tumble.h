// tumble.h - hitting the mountain at an angle: he is thrown off it again and goes on bouncing down, folded by every hit on the side of him that
// took it and flung through the air in between. Only a hit that is close enough to straight on makes a splat (splat.h). When there is no speed
// left he stays lying there. His poses change in steps of a twelfth of a second like the splats, how he turns and flies is smooth.
#pragma once
#include "splat.h"

struct Tumble {
    enum End { GOING, HIT, SPLAT, STOP };
    enum Side { CHEST, BACK, LEFT, RIGHT, HEAD };
    static constexpr float DIRECT = 0.62f, DIRECT_TREE = 0.80f, AGAIN = 0.82f, HARD = 16, BODY = 0.35f, DROP = 0.85f, DROP_V = 36, DROP_IN = 0.38f, DROP_AGAIN = 0.55f;      // DROP: falling more down than that (32 degrees off straight down) and faster than DROP_V, less square is enough, unless the ground is steeper than 53 degrees.
    // how square a hit has to be for a splat (1: straight on, 0.62: 38 degrees to the slope) and how fast into it (m/s). AGAIN: the same as DIRECT once he is tumbling (55 degrees), so that he gets to bounce on down. BODY: how thick he is
    vec3 w, dir; float t = 0, since = 0, rest = 0; int bounces = 0, side = 0; std::vector<Splat::Bit> bits; float bitT = 0; int bitN = 0; bool tree = false; vec3 mark; float markT = 0, free1 = 0; int stuck = 0;      // mark: where he was a moment ago. If he doesn't get away from there he is caught between trees and falls through them

    static bool direct(vec3 vel, vec3 n, bool tree, bool again = false) { float in = -dot(vel, n); if (tree) { vec3 h = flat(vel); return in > HARD && in > (again ? 0.96f : DIRECT_TREE) * len(h); } const float v = len(vel); const bool drop = -vel.y > DROP_V && -vel.y > DROP * v && n.y > (again ? 0.64f : 0.60f); return in > HARD && in > (drop ? again ? DROP_AGAIN : DROP_IN : again ? AGAIN : DIRECT) * v; }
    // which part of him the ground at n hits
    static int sideFor(vec3 n, vec3 F, vec3 U) { vec3 R = cross(F, U); float k[5] = { dot(n, U), -dot(n, U), dot(n, R), -dot(n, R), -dot(n, F) * 0.95f }; int b = 0; for (int i = 1; i < 5; i++) if (k[i] > k[b]) b = i; return b; }
    void start(vec3 vel) { w = V(0, 0, 0); dir = len(vel) > 1 ? norm(vel) : V(0, -1, 0); t = since = rest = 0; bounces = 0; bits.clear(); bitT = 0; bitN = 0; markT = free1 = 0; stuck = 0; }

    void bounce(const World& wo, vec3 pos, vec3& vel, vec3 n, bool isTree, vec3 F, vec3 U) {
        const float was = len(vel), in = tmax(-dot(vel, n), 0.0f), tired = smooth(7, 14, t); vec3 along = vel + n * in; const float al = len(along); vec3 a = al > 0.3f ? along * (1 / al) : norm(Splat::flatOn(wo.out, n)); vec3 across = cross(n, a);
        const float back = isTree ? 0.30f : lerpf(0.52f, 0.20f, tired), keep = isTree ? 0.72f : lerpf(0.88f, 0.55f, tired);
        vel = a * (al * keep) + n * tmax(in * back, tmin(4.5f, al * 0.13f) * (1 - 0.8f * tired)) + across * (rnd(-0.10f, 0.10f) * al); float l = len(vel); if (l > was * 0.93f) vel = vel * (was * 0.93f / l);
        w = across * clampf(al / 3.2f, 2.5f, 10.0f) * rnd(0.8f, 1.15f) + a * rnd(-2.6f, 2.6f) + n * rnd(-2.2f, 2.2f); if (isTree) w = w + n * (rnd() < 0.5f ? -4.0f : 4.0f);
        side = sideFor(n, F, U); since = 0; bounces++;
        // what comes loose: the ground, and a little of him
        vec3 col; int mat; float x, y; wo.toAB(pos.x, pos.z, x, y); vec3 g = V(pos.x, wo.ground(pos.x, pos.z), pos.z); if (isTree) { col = V(0.20f, 0.30f, 0.14f); mat = M_FLAT; } else { wo.groundLook(x, y, g.x, g.z, g.y, n.y, col, mat); if (mat == M_ROWSU || mat == M_ROWSV || mat == M_LEAVES) mat = M_GRASS; }
        const int N = 5 + (int)(clampf(was / 60, 0, 1) * 13); for (int i = 0; i < N; i++) { Splat::Bit q; bool his = i % 6 == 5; float an = rnd(0, 2 * PI); vec3 r = a * cosf(an) + across * sinf(an); q.p = pos - n * BODY + r * rnd(0.1f, 0.6f) + n * 0.12f; q.v = r * rnd(1, 4) + n * rnd(2, 6.5f) + a * (al * rnd(0.15f, 0.5f)); q.n = n; q.lies = false; q.seed = (u32)(bounces * 97 + i * 17); q.mat = his ? M_FLAT : mat; q.sz = his ? rnd(0.03f, 0.06f) : rnd(0.05f, 0.17f); q.col = his ? V(0.26f, 0.27f, 0.30f) : col * rnd(0.6f, 1.05f); bits.push_back(q); }
        if (bits.size() > 90) bits.erase(bits.begin(), bits.begin() + (bits.size() - 90));
    }
    // flies on for dt. HIT: he bounced. SPLAT: straight into something, STOP: he is done
    End tick(const World& wo, vec3& pos, vec3& vel, Body& b, float dt) {
        if (t == 0) mark = pos; t += dt; since += dt; free1 = tmax(0.0f, free1 - dt); if ((markT += dt) > 1.2f) { bool here = len(pos - mark) < 7; stuck = here ? stuck + 1 : 0; if (here) free1 = 1.6f; mark = pos; markT = 0; } End got = GOING; tree = false; int n = tmax(1, (int)ceilf(len(vel) * dt / 0.4f)); const float h = dt / n;
        for (int i = 0; i < n && got != SPLAT && got != STOP; i++) {
            vel = vel + V(0, -9.81f, 0) * h - vel * (len(vel) * 0.0036f * h); pos = pos + vel * h;
            float g = pos.y - wo.ground(pos.x, pos.z); vec3 N; bool hit = false, isTree = false;
            if (g < 5) { N = Splat::normalAt(wo, pos.x, pos.z); float d = tmin(g * N.y, g); if (d < BODY) { hit = true; pos = pos + N * tmin(BODY - d, 1.5f); pos.y = tmax(pos.y, wo.ground(pos.x, pos.z) + BODY * 0.8f); } }
            if (!hit && free1 <= 0) if (const Tree* T = wo.treeAt(pos, 0.3f)) { vec3 o = V(pos.x - T->x, 0, pos.z - T->z); N = len(o) > 0.05f ? norm(o) : -norm(flat(vel) + V(0.01f, 0, 0)); hit = isTree = true; }
            if (hit && !isTree && (stuck > 1 || (t > 18 && len(vel) < 22) || t > 26)) { got = STOP; break; }      // wedged in a notch of the rock, however steep it is
            if (!hit || dot(vel, N) >= -0.2f) continue;
            if (direct(vel, N, isTree, true)) { got = SPLAT; tree = isTree; break; }
            bool light = since < 0.12f && !isTree; vec3 keepW = w; float s0 = since; int side0 = side; bounce(wo, pos, vel, N, isTree, b.F, b.U); if (light) { w = keepW; since = s0; side = side0; bounces--; } else got = HIT;      // still in the same hit
            if (!isTree && N.y > 0.45f && (len(vel) < 5.5f || (t > 15 && len(vel) < 14))) got = STOP;
        }
        b.spinBy(w * dt); w = w * expf(-0.25f * dt); b.w = w; dir = norm(dir + ((len(vel) > 1 ? norm(vel) : dir) - dir) * (1 - expf(-3.5f * dt)));
        for (bitT += dt; bitT >= Splat::STEP; bitT -= Splat::STEP) { bitN++; for (Splat::Bit& q : bits) { if (q.lies) continue; q.v = q.v + V(0, -13, 0) * Splat::STEP; q.p = q.p + q.v * Splat::STEP; float gr = wo.ground(q.p.x, q.p.z); if (q.p.y < gr + 0.01f && q.v.y < 0) { q.p.y = gr + 0.01f; q.lies = true; q.n = Splat::normalAt(wo, q.p.x, q.p.z); } } }
        return got;
    }
    // folded for two steps, then opened up by the throw, then one way of flailing after the other until the next hit
    int picture() const {
#ifdef SPR_HURL
        int s = (int)(since / Splat::STEP); if (s < 2) return SPR_HIT[side]; s -= 2; const int* L = SPR_HIT_FLY[side]; if (s < L[2]) return L[1] + s; s -= L[2]; int f = L[0];
        for (;; f = (f + 1) % 3) { if (s < 3) return SPR_FLY[f]; s -= 3; if (s < SPR_FLY_FLY[f][1]) return SPR_FLY_FLY[f][0] + s; s -= SPR_FLY_FLY[f][1]; }
#else
        return 0;
#endif
    }
    // close to the ground the flat card would stick in it: bring it toward the eye, and make it smaller by as much, so it looks the same
    static void clear(std::vector<Vtx>& out, size_t n, vec3 eye, vec3 at, float agl) {
        float d = tmax(len(eye - at), 0.5f), k = 1 - tmin(1.15f * (1 - smooth(0.9f, 2.6f, agl)), d * 0.55f) / d; for (size_t i = n; i < out.size(); i++) { vec3 p = eye + (V(out[i].x, out[i].y, out[i].z) - eye) * k; out[i].x = p.x; out[i].y = p.y; out[i].z = p.z; } }
    void draw(Mesh& M) const { Splat s; s.wet = true; s.steps = 99; s.bits = bits; for (const Splat::Bit& b : bits) { vec3 y = b.n, x = norm(fabsf(y.x) < 0.8f ? cross(y, V(1, 0, 0)) : cross(y, V(0, 0, 1))), z = cross(x, y); float fl = b.lies ? 0.42f : 1; Splat::lump(M, b.p, x * b.sz, y * (b.sz * fl), z * b.sz, b.col, b.mat, b.seed + (b.lies ? 0 : bitN)); } }
};
