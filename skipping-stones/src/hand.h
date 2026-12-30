// hand.h - the arm you see: a right hand that really holds the stone, and an arm in one of four sleeves. The hand is one skin grown over its bones
// (a field of distances, turned into triangles), made anew when its grip changes, because every stone needs its own: it lies on the middle finger,
// the index finger goes around its rim and the thumb presses on top. Wrist and elbow bend the skin along a curve, so there is no joint to see.
// The hand's own space: the wrist is at 0, +z to the knuckles, +y the side of the thumb, +x where the palm looks (left, for a right hand).
#pragma once
#include "arm.h"
#include "creature.h"

enum { P_SKIN = 8, P_CLOTH = 9, P_PLAID = 10, P_KNIT = 11, P_COAT = 12 };

struct Grip {   // how one stone lies in the hand
    const Shape* s = 0; mat3 R = ident(); vec3 c = V(.04f, .03f, .11f); std::vector<vec3> v; int id = 0;
    float rim(vec3 d) const { float m = 0; for (vec3 p : v) m = tmax(m, dot(p, d)); return m; }
    // the edge seen from above in the direction e, and which way it looks there
    float edge(vec3 e, vec3& n) const { float best = 1e9f; for (int i = 0; i < 72; i++) { float a = i * TAU / 72; vec3 d = V(cosf(a), 0, sinf(a)); float c_ = dot(d, e); if (c_ < .2f) continue; float r = rim(d) / c_; if (r < best) { best = r; n = d; } } return best; }
    float face(float x, float z, float sgn) const {   // where the surface is above (+1) or below (-1) a point beside the middle, seen from the middle; 1e9 if there is no stone
        float best = 1e9f; for (size_t i = 0; i < s->t.size(); i += 3) { vec3 a = v[s->t[i]], b = v[s->t[i + 1]], q = v[s->t[i + 2]]; float d = (b.x - a.x) * (q.z - a.z) - (b.z - a.z) * (q.x - a.x); if (fabsf(d) < 1e-12f) continue; float u = ((x - a.x) * (q.z - a.z) - (z - a.z) * (q.x - a.x)) / d, w = ((b.x - a.x) * (z - a.z) - (b.z - a.z) * (x - a.x)) / d; if (u < 0 || w < 0 || u + w > 1) continue; float y = a.y + (b.y - a.y) * u + (q.y - a.y) * w; if (best > 1e8f || (y - best) * sgn > 0) best = y; } return best;
    }
    void make(const Shape& sh, float yaw) { static int ids = 0; id = ++ids; s = &sh; R = rotY(yaw); v.clear(); for (vec3 p : sh.v) v.push_back(R * p); float left = rim(V(-1, 0, 0)), fore = rim(V(0, 0, 1)), back = rim(V(0, 0, -1)), low = rim(V(0, -1, 0)); c = V(.0125f + left, .0205f + low, tmax(.112f, .070f + back) + .10f * tmin(fore, .04f)); }
};

struct ArmPose { vec3 shoulder, elbow, wrist; mat3 hand; float open = 0; const Grip* grip = 0; int look = 0; };   // everything from the eye, in the directions of the world

struct ArmLook { const char* name; vec3 back, palm; float hair, build, thick; };
static const ArmLook ARMS[4] = {
    { "T-shirt", { .74f, .60f, .51f }, { .82f, .675f, .605f }, .15f, 1.f, 1.f },
    { "rolled flannel", { .63f, .485f, .395f }, { .74f, .59f, .515f }, .8f, 1.12f, 1.06f },
    { "wool sweater", { .84f, .685f, .605f }, { .89f, .73f, .665f }, .05f, .93f, .95f },
    { "raincoat", { .42f, .275f, .20f }, { .66f, .49f, .41f }, .15f, 1.02f, 1.f } };

struct ArmMesh {
    Rig r, skin; std::vector<vec3> a, b; int madeFor = -1, madeLook = -1; float madeOpen = -1; int tris = 0; double ms = 0;
    struct Bone3 { vec3 b, p, d, t; };
    // two bones from a to c, bent toward the side of hint
    static vec3 knee(vec3 a, vec3 c, float l1, float l2, vec3 hint) { vec3 d = c - a; float D = len(d), q = clampf(D, fabsf(l1 - l2) + 1e-4f, (l1 + l2) * .9995f); d = d * (1 / tmax(D, 1e-6f)); float ca = clampf((l1 * l1 + q * q - l2 * l2) / (2 * l1 * q), -1, 1); vec3 h = norm(hint - d * dot(hint, d)); return a + d * (l1 * ca) + h * (l1 * sqrtf(1 - ca * ca)); }

    // ---------------------------------------------------------------- how thick the arm is, t meters from the wrist toward the shoulder
    static void thick(float t, float build, float& ax, float& ay) {
        static const std::vector<float> Y = { .0280f, .0272f, .0310f, .0375f, .0425f, .0425f, .0405f, .0415f, .0440f, .0470f, .0500f, .0530f, .0550f }, X_ = { .0195f, .0203f, .0250f, .0310f, .0365f, .0390f, .0405f, .0425f, .0455f, .0490f, .0520f, .0540f, .0550f };
        float m = lerpf(1, build, smooth(.02f, .16f, t)); ax = curve(X_, t / .6f) * m; ay = curve(Y, t / .6f) * m;
    }
    // ---------------------------------------------------------------- the hand as a field
    struct Rod { vec3 a, b; float ra, rb; };
    static float rod(const Rod& q, vec3 p) { vec3 d = q.b - q.a, e = p - q.a; float t = clampf(dot(e, d) / len2(d), 0, 1); return len(e - d * t) - lerpf(q.ra, q.rb, t); }
    static float melt(float a, float b, float k) { float h = tmax(k - fabsf(a - b), 0.f) / k; return tmin(a, b) - h * h * k * .25f; }
    std::vector<Rod> palm, cords; Rod fg[5][3]; int segs[5] = { 3, 3, 3, 3, 2 }; float build = 1; bool opening = false;   // opening: made again in every picture, so with bigger cells
    float field(vec3 p) const {
        float ax, ay; thick(-p.z, build, ax, ay); if (p.z > -.006f) { float n = 1 - .55f * smooth(-.006f, .050f, p.z); ax *= n; ay *= n; } float x = p.x / ax, y = p.y / ay, d = tmax((sqrtf(x * x + y * y) - 1) * ax, p.z - .050f); for (const Rod& q : palm) d = melt(d, rod(q, p), .011f); if (p.x < .004f) for (const Rod& q : cords) d = melt(d, rod(q, p), .006f);
        const float pd = d; for (int i = 0; i < 5; i++) { float f0 = rod(fg[i][0], p), f = f0; for (int k = 1; k < segs[i]; k++) f = melt(f, rod(fg[i][k], p), .0035f); d = tmin(d, tmin(f, melt(pd, f0, i == 4 ? .013f : .010f))); } return d;
    }
    vec3 slope(vec3 p) const { const float e = .0008f; return norm(V(field(p + V(e, 0, 0)) - field(p - V(e, 0, 0)), field(p + V(0, e, 0)) - field(p - V(0, e, 0)), field(p + V(0, 0, e)) - field(p - V(0, 0, e)))); }
    vec3 tint(vec3 p, vec3 n, const ArmLook& L) const {
        float inner = smooth(-.1f, .65f, n.x), red = .10f, fold = 0; int bi = -1; float bd = .004f; for (int i = 0; i < 5; i++) for (int k = 0; k < segs[i]; k++) { float d = fabsf(rod(fg[i][k], p)); if (d < bd) { bd = d; bi = i * 3 + k; } }
        if (bi >= 0) { int i = bi / 3, k = bi % 3; const Rod& q = fg[i][k]; vec3 d = q.b - q.a; float t = clampf(dot(p - q.a, d) / len2(d), 0, 1), l = len(d); vec3 in_ = norm(fg[i][0].a + fg[i][segs[i] - 1].b - fg[i][0].b * 2.f); float to = dot(n, in_); inner = smooth(-.25f, .45f, to); if (k == segs[i] - 1) red += .38f * smooth(.25f, 1, t); float j = tmin(k ? t * l : 1.f, k < segs[i] - 1 ? (1 - t) * l : 1.f); fold = expf(-j * j / (.0022f * .0022f)); red += .22f * expf(-j * j / (.006f * .006f)); if (k == 0 && i < 4) red += .30f * smooth(.012f, 0, t * l) * smooth(.3f, -.6f, n.x); }
        vec3 o = pick(L.back, L.palm, inner); o = pick(o, V(o.x * 1.05f, o.y * .80f, o.z * .76f), red); return o * (1 - .13f * fold * (.25f + .75f * inner));
    }
    // the surface where the field is 0: one point in every cell it goes through, pushed onto it
    void grow(const ArmLook& L) {
        const float c = opening ? .0042f : .0029f; vec3 lo = V(-.034f, -.05f, -.034f), hi = V(.03f, .05f, .10f); for (int i = 0; i < 5; i++) for (int k = 0; k < segs[i]; k++) for (int e = 0; e < 2; e++) { vec3 q = e ? fg[i][k].b : fg[i][k].a; for (int j = 0; j < 3; j++) { lo[j] = tmin(lo[j], q[j] - .016f); hi[j] = tmax(hi[j], q[j] + .016f); } } lo.z = -.034f;
        const int nx = (int)((hi.x - lo.x) / c) + 2, ny = (int)((hi.y - lo.y) / c) + 2, nz = (int)((hi.z - lo.z) / c) + 2, B = 6; static std::vector<float> f; f.resize((size_t)nx * ny * nz); auto id = [&](int x, int y, int z) { return ((size_t)z * ny + y) * nx + x; }; auto P = [&](float x, float y, float z) { return lo + V(x, y, z) * c; };
        g_pool.parallelFor((nz + B - 1) / B, [&](int bz, int) { for (int by = 0; by * B < ny; by++) for (int bx = 0; bx * B < nx; bx++) { int x1 = tmin(nx, bx * B + B), y1 = tmin(ny, by * B + B), z1 = tmin(nz, bz * B + B); float m = field(P(bx * B + B * .5f, by * B + B * .5f, bz * B + B * .5f)); bool skip = fabsf(m) > c * B * 1.15f; for (int z = bz * B; z < z1; z++) for (int y = by * B; y < y1; y++) for (int x = bx * B; x < x1; x++) f[id(x, y, z)] = skip ? m : field(P((float)x, (float)y, (float)z)); } });
        static std::vector<int> at; at.assign(f.size(), -1); std::vector<vec3> pt; static const int E[12][2] = { { 0, 1 }, { 2, 3 }, { 4, 5 }, { 6, 7 }, { 0, 2 }, { 1, 3 }, { 4, 6 }, { 5, 7 }, { 0, 4 }, { 1, 5 }, { 2, 6 }, { 3, 7 } };
        for (int z = 0; z + 1 < nz; z++) for (int y = 0; y + 1 < ny; y++) for (int x = 0; x + 1 < nx; x++) { float v[8]; int in_ = 0; for (int k = 0; k < 8; k++) { v[k] = f[id(x + (k & 1), y + (k >> 1 & 1), z + (k >> 2))]; in_ += v[k] < 0; } if (!in_ || in_ == 8) continue; vec3 s = V(0, 0, 0); int n = 0; for (auto& e : E) { float a_ = v[e[0]], b_ = v[e[1]]; if ((a_ < 0) == (b_ < 0)) continue; float t = a_ / (a_ - b_); s += mix(V((float)(e[0] & 1), (float)(e[0] >> 1 & 1), (float)(e[0] >> 2)), V((float)(e[1] & 1), (float)(e[1] >> 1 & 1), (float)(e[1] >> 2)), t); n++; } at[id(x, y, z)] = (int)pt.size(); pt.push_back(P((float)x, (float)y, (float)z) + s * (c / n)); }
        size_t v0 = skin.v.size(); skin.v.resize(v0 + pt.size()); g_pool.parallelFor((int)(pt.size() + 127) / 128, [&](int j, int) { for (size_t i = j * 128; i < tmin(pt.size(), (size_t)j * 128 + 128); i++) { vec3 p = pt[i], n = slope(p); if (p.z > -.030f) p -= n * field(p); n = slope(p); RigV o; o.p = p; o.n = n; o.b0 = o.b1 = 0; o.w = 0; o.pat = P_SKIN; o.str = (u8)(255 * L.hair * smooth(.02f, -.03f, p.z)); vec3 cl = tint(p, n, L); float ao = clampf(field(p + n * .011f) / .011f, 0, 1) * .55f + .45f; o.c = rgb(cl.x, cl.y, cl.z, ao); o.u = -p.z + p.x * .6f; o.v = p.y + p.x * .8f; skin.v[v0 + i] = o; } });
        auto quad = [&](int a_, int b_, int c_, int d_, bool flip) { if (a_ < 0 || b_ < 0 || c_ < 0 || d_ < 0) return; u32 q[6] = { (u32)a_, (u32)b_, (u32)c_, (u32)a_, (u32)c_, (u32)d_ }; if (flip) { std::swap(q[1], q[2]); std::swap(q[4], q[5]); } for (u32 k : q) skin.t.push_back((u32)v0 + k); };
        for (int z = 0; z + 1 < nz; z++) for (int y = 0; y + 1 < ny; y++) for (int x = 0; x + 1 < nx; x++) { bool s = f[id(x, y, z)] < 0; if (y && z && s != (f[id(x + 1, y, z)] < 0)) quad(at[id(x, y - 1, z - 1)], at[id(x, y, z - 1)], at[id(x, y, z)], at[id(x, y - 1, z)], !s); if (x && z && s != (f[id(x, y + 1, z)] < 0)) quad(at[id(x - 1, y, z - 1)], at[id(x - 1, y, z)], at[id(x, y, z)], at[id(x, y, z - 1)], !s); if (x && y && s != (f[id(x, y, z + 1)] < 0)) quad(at[id(x - 1, y - 1, z)], at[id(x, y - 1, z)], at[id(x, y, z)], at[id(x - 1, y, z)], !s); }
    }
    void nail(const Bone3& f, float w, vec3 side, const ArmLook& L) {
        vec3 T = norm(f.t - f.d), S = norm(side - T * dot(side, T)), U = cross(T, S), m = mix(f.d, f.t, .60f); float ll = len(f.t - f.d) * .42f, lw = w * .66f; vec3 pink = pick(L.palm, V(.88f, .64f, .57f), .28f), tip = pick(pink, V(.92f, .86f, .78f), .40f);
        sheet(skin, 8, 8, [=](float s, float q) { float x = q * 2 - 1, e = s * 2 - 1, round_ = sqrtf(tmax(0.f, 1 - .40f * powf(fabsf(e), 4))); vec3 p = m + T * (e * ll * .5f * (1 - .30f * x * x)) + S * (x * lw * round_); float h = w * 1.2f; for (int i = 0; i < 8; i++) h -= field(p + U * h); return p + U * (h + .00050f - .00022f * x * x * x * x - .0002f * smooth(.15f, 0, s)); }, [](float) { return hold(0); }, 0, P_GLOSS, .35f, [=](float s, float x, bool) { return pick(pink, tip, smooth(.86f, .97f, s)) * (1 - .10f * smooth(.75f, 1, fabsf(x * 2 - 1))); });
    }
    void hand(const ArmPose& P, const ArmLook& L) {
        skin = Rig(); build = L.build; opening = P.open > 0 && P.open < .999f; const float op = P.open, K = L.thick; vec3 C = V(.045f, .032f, .112f); float top = .012f, low = -.012f; const Grip* g = P.grip; if (g) C = g->c;
        auto reach = [](vec3 from, vec3 to, float most) { vec3 d = to - from; float l = len(d); return l > most ? from + d * (most / l) : to; };
        static const vec3 B[4] = { { 0, .031f, .0940f }, { .0010f, .0105f, .0975f }, { .0005f, -.0100f, .0935f }, { -.0005f, -.0285f, .0860f } }; static const float LN[4][3] = { { .046f, .026f, .023f }, { .050f, .030f, .024f }, { .046f, .028f, .023f }, { .036f, .021f, .020f } }; const float W[4] = { .0088f * K, .0091f * K, .0086f * K, .0076f * K };
        vec3 tip[4], dirT[4], bend[4]; for (vec3& q : bend) q = V(-1, 0, .35f);
        {   // index: around the rim, as far to the left as it gets
            float a = 1.95f, w = W[0]; vec3 e; for (;; a -= .05f) { e = V(-cosf(a), 0, sinf(a)); vec3 n = e; float o = g ? g->edge(e, n) : .035f; tip[0] = C + e * o + n * (w * .80f); tip[0].y = clampf(C.y * .75f + .031f * .25f, .022f, .052f); if (len(tip[0] - B[0]) < .080f || a < .5f) { e = n; break; } } dirT[0] = norm(V(e.z, 0, -e.x) + e * -.10f); bend[0] = V(-1, 0, .5f);
            // middle: under it
            float hx = 0, hz = .10f; vec3 q; for (float k = 0; k < 1; k += .08f) { q = V(lerpf(C.x + .008f, .020f, k), 0, C.z + .010f); hx = q.x - C.x; hz = q.z - C.z; float y = g ? g->face(hx, hz, -1) : low; if (y > 1e8f) y = low; q.y = C.y + y - W[1] * .88f; if (len(q - B[1]) < .078f) break; } tip[1] = q; dirT[1] = norm(V(1, .10f, -.20f));
            tip[2] = V(.036f, tmin(-.008f, q.y - .0175f), .104f); dirT[2] = norm(V(.75f, 0, -.65f)); tip[3] = V(.032f, tip[2].y - .0168f, .092f); dirT[3] = norm(V(.70f, 0, -.70f)); }
        Bone3 fb[5]; for (int i = 0; i < 4; i++) {
            Bone3 f; f.b = B[i]; vec3 d = tip[i] - dirT[i] * LN[i][2]; float m = LN[i][0] + LN[i][1]; d = reach(B[i], d, m * .985f); f.p = knee(B[i], d, LN[i][0], LN[i][1], bend[i]); f.d = d; f.t = d + norm(tip[i] - d) * LN[i][2];
            if (op > 0) { static const float SP[4] = { .17f, .04f, -.08f, -.21f }; float k = .22f + .07f * i; vec3 u = norm(V(k * .5f, SP[i], 1)), u2 = norm(V(k * 1.7f, SP[i] * .9f, 1)), u3 = norm(V(k * 2.8f, SP[i] * .8f, 1)); vec3 a1 = norm(mix(norm(f.p - f.b), u, op)), a2 = norm(mix(norm(f.d - f.p), u2, op)), a3 = norm(mix(norm(f.t - f.d), u3, op)); f.p = f.b + a1 * LN[i][0]; f.d = f.p + a2 * LN[i][1]; f.t = f.d + a3 * LN[i][2]; }
            fb[i] = f; float w = W[i]; fg[i][0] = { f.b, f.p, w * 1.12f, w * 1.04f }; fg[i][1] = { f.p, f.d, w * 1.04f, w * .93f }; vec3 e = norm(f.t - f.d); fg[i][2] = { f.d, f.t - e * (w * .80f), w * .95f, w * .77f }; }
        vec3 mcp;
        {   // the thumb: from beside the wrist, over the stone
            float px = C.x - .004f, pz = tmin(C.z - .004f, .114f); vec3 q; for (float k = 0; k < 1; k += .08f) { q = V(lerpf(px, .022f, k), 0, lerpf(pz, .085f, k)); float y = g ? g->face(q.x - C.x, q.z - C.z, 1) : top; if (y > 1e8f) y = top; q.y = C.y + y + .0100f * K * .80f; if (len(q - V(.022f, .049f, .062f)) < .0585f) break; }
            if (g) for (int j = 0; j < 4; j++) { float bd = 1e9f; vec3 to = q; for (vec3 v : g->v) { float d2 = len2(C + v - q); if (d2 < bd) { bd = d2; to = C + v; } } bd = sqrtf(bd); float gap = bd - .0100f * K * .80f; if (gap < .0004f || bd < 1e-5f) break; q += (to - q) * (gap / bd); }   // on a round stone the nearest side is not straight below
            mcp = V(.021f, .047f + .35f * tmax(0.f, q.y - .052f), .060f); vec3 ti = q; if (op > 0) { ti = mix(ti, V(.026f, .076f, .110f), op); mcp = mix(mcp, V(.017f, .047f, .060f), op); } vec3 d = knee(mcp, ti, .033f, .027f, V(-.25f, 1, .15f)), e = norm(ti - d); Bone3 f; f.b = f.p = mcp; f.d = d; f.t = d + e * .027f; fb[4] = f; fg[4][0] = { mcp, d, .0112f * K, .0100f * K }; fg[4][1] = { d, f.t - e * (.0088f * K), .0102f * K, .0088f * K }; }
        // ---- the palm: four bones to the knuckles, the ball of the thumb, the heel on the other side, the web, the knob on the wrist
        palm.clear(); static const float WY[4] = { .0125f, .0045f, -.0045f, -.0125f }, KR[4] = { .0108f, .0112f, .0106f, .0096f }; for (int i = 0; i < 4; i++) palm.push_back({ V(-.0015f, WY[i], .010f), B[i], .0135f, KR[i] * K }); palm.push_back({ V(.005f, .013f, .012f), mcp, .0125f, .0112f * K }); palm.push_back({ V(.010f, .004f, .026f), V(.0125f, .022f, .052f), .0105f, .0105f }); palm.push_back({ V(.006f, -.015f, .016f), V(.005f, -.0225f, .064f), .0120f, .0110f }); palm.push_back({ mcp + V(-.007f, -.007f, .004f), V(.0005f, .030f, .082f), .0068f, .0066f }); palm.push_back({ V(-.0105f, -.0165f, -.010f), V(-.0110f, -.0165f, -.006f), .0088f, .0088f });
        // the cords over the back of the hand, and the knuckles they go across
        cords.clear(); for (int i = 0; i < 4; i++) { cords.push_back({ V(-.0128f, WY[i] * .7f, .022f), B[i] + V(-.0098f, 0, -.004f), .0018f, .0030f }); cords.push_back({ B[i] + V(-.0052f, 0, -.004f), B[i] + V(-.0046f, 0, .001f), .0076f * K, .0076f * K }); }
        grow(L); for (int i = 0; i < 4; i++) nail(fb[i], W[i], V(0, 1, 0), L); nail(fb[4], .0096f * K, V(1, 0, -.3f), L);
    }
    // ---------------------------------------------------------------- the line the arm follows: straight, round at the wrist and at the elbow
    struct Path {
        vec3 W, E, d1, d2, hy, hz, ye, out; float L1;
        void set(const ArmPose& P) { W = P.wrist; E = P.elbow; d1 = norm(E - W); d2 = norm(P.shoulder - E); L1 = len(E - W); hy = P.hand * V(0, 1, 0); hz = P.hand * V(0, 0, 1); vec3 o = d1 - d2; float l = len(o); out = l > .05f ? o * (1 / l) : V(0, -1, 0); ye = norm(out * -1.f + hy * .15f); }
        void at(float t, vec3& c, vec3& x, vec3& y) const {
            const float A = .034f, G_ = .060f; vec3 T; auto turn = [&](vec3 m, vec3 i, vec3 o, float k, float s) { float u = (s + k) / (2 * k); c = m - i * (k * (1 - u) * (1 - u)) + o * (k * u * u); T = norm(mix(i, o, u)); }; if (t < -A) { c = W - hz * t; T = -hz; } else if (t < A) turn(W, -hz, d1, A, t); else if (t < L1 - G_) { c = W + d1 * t; T = d1; } else if (t < L1 + G_) turn(E, d1, d2, G_, t - L1); else { c = E + d2 * (t - L1); T = d2; }
            vec3 q = mix(norm(hy - T * dot(hy, T)), norm(ye - T * dot(ye, T)), smooth(.03f, .22f, t)); y = norm(q - T * dot(q, T)); x = cross(T, y); }
    } path;
    // ---------------------------------------------------------------- skin and cloth around that line. rows: where along it, how far off the skin, how much of the width
    struct Row { float t, off, k; };
    typedef std::function<float(float, float, float, float)> Bulge;   // t, x and y of the way out, how much it looks to the outside of the elbow
    void tube(const std::vector<Row>& c, int sub, int side, float a0, float a1, float bld, int pat, float str, const Bulge& bulge, const std::function<vec3(float, float, float)>& paint) {
        size_t v0 = r.v.size(); int rows = ((int)c.size() - 1) * sub + 1, w = side + 1; bool round_ = a1 - a0 > 6.28f; for (int j = 0; j < rows; j++) { int i = tmin(j / sub, (int)c.size() - 2); float f = j / (float)sub - i; Row q = { lerpf(c[i].t, c[i + 1].t, f), lerpf(c[i].off, c[i + 1].off, f), lerpf(c[i].k, c[i + 1].k, f) }; float ax, ay; thick(q.t, bld, ax, ay); vec3 m, X_, Y_; path.at(q.t, m, X_, Y_);
            for (int k = 0; k <= side; k++) { float a = lerpf(a0, a1, k / (float)side), cs = cosf(a), sn = sinf(a); vec3 o = X_ * sn + Y_ * cs; float od = dot(o, path.out), b_ = bulge(q.t, sn, cs, od) + q.off; RigV v; v.p = m + (X_ * (sn * (ax + b_)) + Y_ * (cs * (ay + b_))) * q.k; v.n = V(0, 0, 0); v.b0 = v.b1 = 0; v.w = 0; v.pat = (u8)pat; v.str = (u8)(clampf(str, 0, 1) * 255); vec3 cl = paint(q.t, a, j / (float)(rows - 1)); v.c = rgb(cl.x, cl.y, cl.z, 1); v.u = q.t; v.v = a * (.288f / TAU); r.v.push_back(v); } }
        for (int j = 0; j < rows; j++) for (int k = 0; k <= side; k++) { auto p = [&](int jj, int kk) { if (round_) kk = (kk + side) % side; else kk = clampi(kk, 0, side); return r.v[v0 + clampi(jj, 0, rows - 1) * w + kk].p; }; vec3 n = cross(p(j + 1, k) - p(j - 1, k), p(j, k + 1) - p(j, k - 1)); r.v[v0 + j * w + k].n = len2(n) > 1e-20f ? norm(n) : path.d2; }
        // the fold inside a sleeve is dark
        for (int j = 0; j + 1 < rows; j++) for (int k = 0; k < side; k++) { u32 a_ = (u32)v0 + j * w + k, d = a_ + w, f[6] = { a_, d, a_ + 1, a_ + 1, d, d + 1 }; r.t.insert(r.t.end(), f, f + 6); }
    }
    static float gs(float x) { return expf(-x * x); }
    void make(const ArmPose& P) {
        const ArmLook& L = ARMS[clampi(P.look, 0, 3)]; int id = P.grip ? P.grip->id : 0; if (P.open > .999f) id = -7; if (id != madeFor || P.look != madeLook || fabsf(P.open - madeOpen) > .004f) { hand(P, L); madeFor = id; madeLook = P.look; madeOpen = P.open; }
        r = Rig(); r.bone(-1, V(0, 0, 0)); path.set(P); r.v = skin.v; r.t = skin.t; for (RigV& q : r.v) { if (q.p.z > .034f) { q.p = P.wrist + P.hand * q.p; q.n = P.hand * q.n; continue; } vec3 c, x, y; path.at(-q.p.z, c, x, y); vec3 z = cross(x, y); q.p = c + x * q.p.x + y * q.p.y; q.n = norm(x * q.n.x + y * q.n.y + z * q.n.z); }
        // ---- skin of the arm: muscles, two tendons in the wrist, the point of the elbow
        const float L1 = path.L1, m = L.build; auto flesh = [=](float t, float x, float y, float o) { auto toward = [&](float u, float v) { return tmax(0.f, x * u + y * v); }; float b_ = .0055f * m * gs((t - .195f) / .058f) * powf(toward(-.40f, .92f), 2) + .0040f * m * gs((t - .18f) / .065f) * powf(toward(.72f, -.69f), 2) + .0030f * m * gs((t - .20f) / .06f) * powf(toward(-.85f, -.52f), 3); b_ += .0013f * smooth(.028f, .05f, t) * gs((t - .05f) / .045f) * (powf(toward(.985f, .17f), 70) + powf(toward(.95f, -.31f), 70)); b_ += .0075f * gs((t - L1) / .022f) * powf(tmax(0.f, o), 7) - .0025f * gs((t - L1) / .03f) * tmax(0.f, -o); return b_; };
        auto skinP = [&](float t, float a_, float) { float x = sinf(a_), y = cosf(a_); vec3 o = pick(L.back, L.palm, smooth(-.1f, .8f, x) * .75f); o = pick(o, V(o.x * 1.04f, o.y * .82f, o.z * .78f), .10f + .25f * gs((t - L1) / .03f)); float vein = gs((sinf(a_ * 2 + t * 9 + 1.2f * sinf(t * 31)) - .2f) / .10f) * smooth(.2f, -.6f, x) * smooth(.03f, .07f, t) * smooth(.24f, .15f, t); (void)y; return pick(o, V(o.x * .80f, o.y * .88f, o.z * .92f), .5f * vein); };
        static const float END[4] = { .47f, .19f, .055f, .060f }; { std::vector<Row> c; float e = END[P.look], t = .0275f; for (; t < e; t += .011f) c.push_back({ t, 0, 1 }); c.push_back({ e, 0, 1 }); tube(c, 1, 40, 0, TAU, m, P_SKIN, L.hair, flesh, skinP); }
        // ---- the sleeves
        auto creased = [=](float loose) { return [=](float t, float x, float y, float o) { float e = gs((t - L1) / .075f); return flesh(t, x, y, o) * .7f + loose * (e * .0050f * sinf(t * 235 + 1.7f * x) * (.45f - .55f * o) + (vnoise(V(x * 1.7f + 5, y * 1.7f, t * 17)) - .5f) * .010f + .0016f * sinf(t * 74 + 2 * atan2f(x, y))); }; };
        auto one = [](vec3 q, float in_) { return [=](float, float, float s) { return s < in_ ? q * .30f : q; }; };
        if (P.look == 0) { std::vector<Row> c = { { .435f, .006f, 1 }, { .402f, .0085f, 1 }, { .3985f, .0105f, 1 }, { .400f, .0125f, 1 }, { .418f, .0125f, 1 }, { .421f, .0110f, 1 }, { .45f, .0110f, 1 }, { .50f, .0100f, 1 }, { .56f, .0090f, 1 }, { .61f, .0070f, 1 }, { .625f, 0, .55f }, { .628f, 0, .05f } }; tube(c, 3, 44, 0, TAU, m, P_CLOTH, .35f, creased(.8f), one(V(.33f, .40f, .47f), .13f)); }
        if (P.look == 1) {   // turned up three times, uneven the way it is by hand
            auto cuff = [=](float t, float x, float y, float o) { return flesh(t, x, y, o) + .0022f * (vnoise(V(x * 2.3f, y * 2.3f, t * 30)) - .5f) + .0015f * x; }; std::vector<Row> k = { { .165f, .0030f, 1 }, { .122f, .0040f, 1 }, { .1175f, .0070f, 1 }, { .1185f, .0100f, 1 }, { .124f, .0118f, 1 }, { .142f, .0122f, 1 }, { .157f, .0126f, 1 }, { .1605f, .0110f, 1 }, { .1610f, .0085f, 1 } }; tube(k, 2, 48, 0, TAU, m, P_PLAID, 0, cuff, one(V(.42f, .095f, .08f), .10f)); std::vector<Row> k2 = { { .1570f, .0080f, 1 }, { .1575f, .0140f, 1 }, { .164f, .0152f, 1 }, { .180f, .0150f, 1 }, { .184f, .0125f, 1 }, { .1845f, .0070f, 1 } }; tube(k2, 2, 48, 0, TAU, m, P_PLAID, 0, cuff, one(V(.42f, .095f, .08f), 0));
            std::vector<Row> c = { { .172f, .0060f, 1 }, { .20f, .0095f, 1 }, { .24f, .0090f, 1 }, { .29f, .0090f, 1 }, { .34f, .0090f, 1 }, { .40f, .0085f, 1 }, { .47f, .0085f, 1 }, { .54f, .0080f, 1 }, { .60f, .0070f, 1 }, { .620f, 0, .55f }, { .624f, 0, .05f } }; tube(c, 5, 48, 0, TAU, m, P_PLAID, 0, creased(1), one(V(.42f, .095f, .08f), 0)); }
        if (P.look == 2) { std::vector<Row> c = { { .045f, .0020f, 1 }, { .012f, .0025f, 1 }, { .0085f, .0045f, 1 }, { .0100f, .0068f, 1 }, { .030f, .0072f, 1 }, { .062f, .0075f, 1 }, { .072f, .0105f, 1 }, { .090f, .0140f, 1 }, { .13f, .0125f, 1 }, { .19f, .0100f, 1 }, { .25f, .0095f, 1 }, { .31f, .0105f, 1 }, { .38f, .0105f, 1 }, { .46f, .0100f, 1 }, { .54f, .0090f, 1 }, { .60f, .0080f, 1 }, { .62f, 0, .55f }, { .624f, 0, .05f } }; tube(c, 4, 48, 0, TAU, m, P_KNIT, 1, creased(1.05f), one(V(.80f, .755f, .655f), .07f)); }
        if (P.look == 3) { vec3 y_ = V(.84f, .60f, .085f); std::vector<Row> c = { { .055f, .0050f, 1 }, { .006f, .0085f, 1 }, { .0025f, .0100f, 1 }, { .0030f, .0118f, 1 }, { .014f, .0122f, 1 }, { .050f, .0135f, 1 }, { .10f, .0150f, 1 }, { .16f, .0140f, 1 }, { .22f, .0130f, 1 }, { .28f, .0135f, 1 }, { .35f, .0135f, 1 }, { .43f, .0125f, 1 }, { .52f, .0115f, 1 }, { .60f, .0095f, 1 }, { .62f, 0, .55f }, { .624f, 0, .05f } }; tube(c, 5, 48, 0, TAU, m, P_COAT, 0, creased(1.35f), one(y_, .10f));
            // a strap to pull the cuff tight, on the back of the hand's side
            std::vector<Row> s = { { .0170f, .0120f, 1 }, { .0175f, .0150f, 1 }, { .0190f, .0158f, 1 }, { .040f, .0165f, 1 }, { .0415f, .0157f, 1 }, { .0420f, .0125f, 1 } }; tube(s, 2, 16, PI * 1.12f, PI * 1.85f, m, P_COAT, 0, creased(1.35f), one(y_ * .86f, 0)); std::vector<Row> s2 = { { .0205f, .0157f, 1 }, { .0210f, .0172f, 1 }, { .0375f, .0176f, 1 }, { .0380f, .0160f, 1 } }; tube(s2, 2, 6, PI * 1.16f, PI * 1.34f, m, P_COAT, 0, creased(1.35f), one(V(.10f, .10f, .10f), 0)); }
        r.done(); tris = (int)r.t.size() / 3;
    }
    u32 put(FrameDesc& F, vec3 eye) {   // hangs it behind the animals in this frame's list of bodies
        u32 n = (u32)r.t.size(); if (!n || F.dynN + n > R.MAXDYN) return 0; Pose P; P.begin(r, X(ident(), eye), 1); P.b[0] = X(ident(), V(0, 0, 0)); if (F.dyn.size() < F.dynN + n) F.dyn.resize(F.dynN + n + 4000); P.skin(&F.dyn[F.dynN], a, b); return n;
    }
};
