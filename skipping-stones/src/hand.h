// hand.h - the arm you see: a sleeve, a forearm and a right hand that really holds the stone. The hand is made anew for every picture, because
// every stone needs its own grip: it lies on the middle finger, the index finger goes around its rim and the thumb presses on top.
// The hand's own space: the wrist is at 0, +z to the knuckles, +y the side of the thumb, +x where the palm looks (left, for a right hand).
#pragma once
#include "arm.h"
#include "creature.h"

enum { P_SKIN = 8, P_CLOTH = 9 };

struct Grip {   // how one stone lies in the hand
    const Shape* s = 0; mat3 R = ident(); vec3 c = V(.04f, .03f, .11f); std::vector<vec3> v;
    float rim(vec3 d) const { float m = 0; for (vec3 p : v) m = tmax(m, dot(p, d)); return m; }
    float face(float x, float z, float sgn) const {   // where the surface is above (+1) or below (-1) a point beside the middle, seen from the middle; 1e9 if there is no stone
        float best = 1e9f; for (size_t i = 0; i < s->t.size(); i += 3) { vec3 a = v[s->t[i]], b = v[s->t[i + 1]], q = v[s->t[i + 2]]; float d = (b.x - a.x) * (q.z - a.z) - (b.z - a.z) * (q.x - a.x); if (fabsf(d) < 1e-12f) continue; float u = ((x - a.x) * (q.z - a.z) - (z - a.z) * (q.x - a.x)) / d, w = ((b.x - a.x) * (z - a.z) - (b.z - a.z) * (x - a.x)) / d; if (u < 0 || w < 0 || u + w > 1) continue; float y = a.y + (b.y - a.y) * u + (q.y - a.y) * w; if (best > 1e8f || (y - best) * sgn > 0) best = y; } return best;
    }
    void make(const Shape& sh, float yaw) { s = &sh; R = rotY(yaw); v.clear(); for (vec3 p : sh.v) v.push_back(R * p); float left = rim(V(-1, 0, 0)), fore = rim(V(0, 0, 1)), back = rim(V(0, 0, -1)), low = rim(V(0, -1, 0)); c = V(.0105f + left, .0205f + low, tmax(.112f, .070f + back) + .10f * tmin(fore, .04f)); }
};

struct ArmPose { vec3 shoulder, elbow, wrist; mat3 hand; float open = 0; const Grip* grip = 0; };   // everything from the eye, in the directions of the world

struct ArmMesh {
    Rig r; std::vector<vec3> a, b;
    static vec3 skinCol(float palm) { return pick(V(.80f, .585f, .455f), V(.875f, .655f, .545f), palm); }
    struct Bone3 { vec3 b, p, d, t; };
    // two bones from a to c, bent toward the side of hint
    static vec3 knee(vec3 a, vec3 c, float l1, float l2, vec3 hint) { vec3 d = c - a; float D = len(d), q = clampf(D, fabsf(l1 - l2) + 1e-4f, (l1 + l2) * .9995f); d = d * (1 / tmax(D, 1e-6f)); float ca = clampf((l1 * l1 + q * q - l2 * l2) / (2 * l1 * q), -1, 1); vec3 h = norm(hint - d * dot(hint, d)); return a + d * (l1 * ca) + h * (l1 * sqrtf(1 - ca * ca)); }
    void finger(const Xf& X_, const Bone3& f, float w, vec3 side, bool thumb = false) {
        vec3 p[4] = { X_ * f.b, X_ * f.p, X_ * f.d, X_ * f.t }; std::vector<Ring> c; auto at = [&](int i, float t) { return mix(p[i], p[i + 1], t); }; auto ring = [&](vec3 q, float k, float fl = 1) { c.push_back({ q, w * k, w * k * fl, w * k * fl, 0 }); };
        ring(p[0], 1.10f); ring(at(0, .5f), 1.0f); ring(at(0, .86f), 1.03f); ring(at(1, .14f), 1.03f); ring(at(1, .55f), .93f); ring(at(1, .86f), .95f); ring(at(2, .16f), .94f, .97f); ring(at(2, .55f), .90f, .92f); ring(at(2, .83f), .74f, .76f); ring(at(2, .97f), .42f, .45f); ring(p[3], .10f, .12f);
        float L[3], all = 0; for (int i = 0; i < 3; i++) all += L[i] = len(p[i + 1] - p[i]); float k1 = L[0] / all, k2 = (L[0] + L[1]) / all; (void)k1; (void)k2; size_t v0 = r.v.size(), t0 = r.t.size(); (void)t0;
        loft(r, c, 14, 3, P_SKIN, thumb ? .5f : .6f, [=](float u, float cs, vec3) { vec3 o = skinCol(smooth(.2f, -.5f, cs)); float row = u * 10, crease = tmax(expf(-powf((row - 2.5f) / .16f, 2)), expf(-powf((row - 5.5f) / .15f, 2))); o = o * (1 - .13f * crease * (cs > .3f || cs < -.5f ? 1.f : .3f)); o = pick(o, V(.86f, .54f, .46f), .35f * smooth(6.6f, 9.5f, row) + .16f * crease); return o; }, X_.R * side, .80f);
        // the nail lies on the back of the last joint
        (void)v0; vec3 T = norm(p[3] - p[2]), S = norm(X_.R * side - T * dot(X_.R * side, T)), U = cross(T, S); float lw = w * .72f, ll = L[2] * .42f; vec3 m = at(2, .60f); sheet(r, 5, 6, [=](float s, float q) { float x = q * 2 - 1, e = s * 2 - 1, round_ = sqrtf(tmax(0.f, 1 - .38f * powf(fabsf(e), 3))); float hw = lw * round_, ta = 1 - .17f * smooth(.2f, 1, s); return m + T * (e * ll * .5f) + S * (x * hw) + U * (w * ta * (.955f - .30f * x * x) - w * .16f * smooth(.35f, 1, s)); }, [](float) { return hold(0); }, 0, P_GLOSS, .5f, [](float s, float, bool) { return pick(V(.88f, .66f, .58f), V(.90f, .77f, .68f), smooth(.84f, .97f, s)); });
    }
    void make(const ArmPose& P) {
        r = Rig(); r.bone(-1, V(0, 0, 0)); const Xf H = X(P.hand, P.wrist); const float op = P.open; vec3 C = V(.045f, .032f, .112f); float top = .012f, low = -.012f; const Grip* g = P.grip; if (g) { C = g->c; }
        // ---- where the fingertips go
        auto reach = [](vec3 from, vec3 to, float most) { vec3 d = to - from; float l = len(d); return l > most ? from + d * (most / l) : to; };
        static const vec3 B[4] = { { 0, .031f, .0940f }, { .0010f, .0105f, .0975f }, { .0005f, -.0100f, .0935f }, { -.0005f, -.0285f, .0860f } }; static const float L[4][3] = { { .046f, .026f, .023f }, { .050f, .030f, .024f }, { .046f, .028f, .023f }, { .036f, .021f, .020f } }, W[4] = { .0092f, .0095f, .0089f, .0078f };
        vec3 tip[4], dirT[4], bend[4]; for (vec3& q : bend) q = V(-1, 0, .35f);
        {   // index: around the rim, as far to the left as it gets
            float a = 1.95f, w = W[0]; vec3 e; for (;; a -= .05f) { e = V(-cosf(a), 0, sinf(a)); float o = g ? g->rim(e) : .035f; tip[0] = C + e * (o + w * .80f); tip[0].y = clampf(C.y * .75f + .031f * .25f, .022f, .052f); if (len(tip[0] - B[0]) < .080f || a < .5f) break; } dirT[0] = norm(V(sinf(a), 0, cosf(a)) + e * -.25f); bend[0] = V(-1, 0, .5f);
            // middle: under it
            float hx = 0, hz = .10f; vec3 q; for (float k = 0; k < 1; k += .08f) { q = V(lerpf(C.x + .008f, .020f, k), 0, C.z + .010f); hx = q.x - C.x; hz = q.z - C.z; float y = g ? g->face(hx, hz, -1) : low; if (y > 1e8f) y = low; q.y = C.y + y - W[1] * .84f; if (len(q - B[1]) < .078f) break; } tip[1] = q; dirT[1] = norm(V(1, .10f, -.20f));
            tip[2] = V(.036f, tmin(-.008f, q.y - .017f), .104f); dirT[2] = norm(V(.75f, 0, -.65f)); tip[3] = V(.032f, tip[2].y - .0165f, .092f); dirT[3] = norm(V(.70f, 0, -.70f)); }
        for (int i = 0; i < 4; i++) {
            Bone3 f; f.b = B[i]; vec3 d = tip[i] - dirT[i] * L[i][2]; float m = L[i][0] + L[i][1]; d = reach(B[i], d, m * .985f); f.p = knee(B[i], d, L[i][0], L[i][1], bend[i]); f.d = d; f.t = d + norm(tip[i] - d) * L[i][2];
            if (op > 0) { static const float SP[4] = { .20f, .05f, -.08f, -.22f }; float k = .26f + .05f * i; vec3 u = norm(V(k * .5f, SP[i], 1)), u2 = norm(V(k * 1.5f, SP[i], 1)), u3 = norm(V(k * 2.4f, SP[i], 1)); vec3 p1 = f.b + u * L[i][0], d1 = p1 + u2 * L[i][1], t1 = d1 + u3 * L[i][2]; vec3 a1 = norm(mix(norm(f.p - f.b), u, op)), a2 = norm(mix(norm(f.d - f.p), u2, op)), a3 = norm(mix(norm(f.t - f.d), u3, op)); (void)t1; (void)d1; f.p = f.b + a1 * L[i][0]; f.d = f.p + a2 * L[i][1]; f.t = f.d + a3 * L[i][2]; }
            finger(H, f, W[i], V(0, 1, 0)); }
        {   // the thumb: from beside the wrist, over the stone
            vec3 b0 = V(.0065f, .0175f, .024f); float px = C.x - .004f, pz = tmin(C.z - .004f, .114f); vec3 q; for (float k = 0; k < 1; k += .08f) { q = V(lerpf(px, .022f, k), 0, lerpf(pz, .085f, k)); float y = g ? g->face(q.x - C.x, q.z - C.z, 1) : top; if (y > 1e8f) y = top; q.y = C.y + y + .0104f * .80f; if (len(q - V(.022f, .049f, .062f)) < .0585f) break; }
            vec3 mcp = V(.021f, .047f + .35f * tmax(0.f, q.y - .052f), .060f), ti = q; if (op > 0) { ti = mix(ti, V(.030f, .078f, .108f), op); mcp = mix(mcp, V(.020f, .050f, .060f), op); } Bone3 f; f.b = mix(b0, mcp, .55f); f.p = mcp; vec3 d = knee(mcp, ti, .033f, .027f, V(-.25f, 1, .15f)); f.d = d; f.t = d + norm(ti - d) * .027f; vec3 b1 = b0 + V(-.0050f, -.0130f, -.0330f); std::vector<Ring> c = { { H * b1, .0030f, .0045f, .0045f, 0 }, { H * mix(b1, b0, .30f), .0085f, .0115f, .0115f, 0 }, { H * mix(b1, b0, .62f), .0108f, .0158f, .0158f, 0 }, { H * mix(b1, b0, .86f), .0122f, .0195f, .0190f, 0 }, { H * mix(b0, mcp, .10f), .0130f, .0215f, .0205f, 0 }, { H * mix(b0, mcp, .5f), .0138f, .0180f, .0180f, 0 }, { H * mcp, .0122f, .0122f, .0122f, 0 }, { H * mix(mcp, d, .35f), .0104f, .0104f, .0104f, 0 } }; loft(r, c, 14, 4, P_SKIN, .5f, [](float, float cs, vec3) { return skinCol(cs < 0 ? .6f : .2f); }, H.R * V(1, 0, -.3f), .82f);
            finger(H, f, .0106f, V(1, 0, -.3f), true); }
        // ---- palm: wide in y, flat in x
        { auto R_ = [&](float z, float y, float w, float back, float in_, float x = 0) { Ring q = { H * V(x, y, z), w, back, in_, 0 }; return q; }; std::vector<Ring> c = { R_(-.022f, 0, .0120f, .0090f, .0090f), R_(-.010f, 0, .0232f, .0172f, .0172f), R_(.008f, .001f, .0284f, .0197f, .0202f), R_(.030f, .002f, .0350f, .0175f, .0205f), R_(.055f, .0015f, .0400f, .0150f, .0185f), R_(.078f, .0010f, .0415f, .0130f, .0150f), R_(.094f, .0010f, .0400f, .0110f, .0110f), R_(.1015f, .0010f, .0330f, .0070f, .0070f) };
          loft(r, c, 26, 4, P_SKIN, .5f, [](float u, float cs, vec3) { vec3 o = skinCol(smooth(.1f, -.4f, cs)); return pick(o, V(.86f, .56f, .47f), .22f * smooth(.70f, .92f, u) * smooth(.2f, .7f, cs)); }, H.R * V(0, 1, 0), .84f);
          for (int i = 0; i < 4; i++) ball(r, H * (B[i] + V(-.0030f, 0, -.0035f)), V(.0090f, .0090f, .0090f), 0, P_SKIN, V(.83f, .60f, .48f), 12); }
        // ---- forearm and sleeve
        vec3 f = P.wrist - P.elbow, side = H.R * V(0, 1, 0); auto fa = [&](float t) { return P.elbow + f * t; }; { std::vector<Ring> c = { { fa(.08f), .0400f, .0390f, .0390f, 0 }, { fa(.20f), .0425f, .0400f, .0400f, 0 }, { fa(.34f), .0425f, .0390f, .0390f, 0 }, { fa(.50f), .0390f, .0350f, .0355f, 0 }, { fa(.66f), .0340f, .0295f, .0300f, 0 }, { fa(.82f), .0292f, .0240f, .0245f, 0 }, { fa(.95f), .0272f, .0212f, .0212f, 0 }, { H * V(0, 0, .004f), .0272f, .0198f, .0200f, 0 }, { H * V(0, 0, .020f), .0230f, .0140f, .0150f, 0 } }; loft(r, c, 26, 5, P_SKIN, .5f, [](float, float cs, vec3) { return skinCol(smooth(.1f, -.6f, cs) * .6f); }, side, .84f); }
        { vec3 u = P.elbow - P.shoulder; auto ua = [&](float t) { return P.shoulder + u * t; }; auto fold = [](float u_, float a) { return 1 + .055f * sinf(u_ * 31 + a) + .035f * sinf(u_ * 57 + 2 * a); }; std::vector<Ring> c = { { ua(-.30f), .004f, .004f, .004f, 0 }, { ua(-.27f), .034f, .034f, .034f, 0 }, { ua(-.18f), .052f, .052f, .052f, 0 }, { ua(-.05f), .058f, .058f, .058f, 0 }, { ua(.15f), .057f, .057f, .057f, 0 }, { ua(.45f), .053f, .053f, .053f, 0 }, { ua(.75f), .049f, .049f, .049f, 0 }, { mix(ua(.96f), fa(.03f), .5f), .0485f, .0490f, .0490f, 0 }, { fa(.09f), .0490f, .0470f, .0470f, 0 }, { fa(.15f), .0485f, .0465f, .0465f, 0 }, { fa(.21f), .0465f, .0445f, .0445f, 0 } }; c.back().w = .0450f; c.back().hu = c.back().hd = .0425f; for (size_t i = 3; i + 2 < c.size(); i++) { c[i].hu *= fold((float)i * .13f, .5f); c[i].hd *= fold((float)i * .17f, 2.f); }
          auto cloth = [](float u_, float cs, vec3) { vec3 o = V(.235f, .275f, .225f); return o * (1 + .10f * sinf(u_ * 44 + 2.4f * cs) * smooth(.3f, .6f, u_)); }; loft(r, c, 28, 6, P_CLOTH, 1, cloth, side, .75f);
          // rolled up twice: the cuff stands off the arm and is open
          std::vector<Ring> k = { { fa(.165f), .0415f, .0395f, .0395f, 0 }, { fa(.150f), .0475f, .0455f, .0455f, 0 }, { fa(.156f), .0525f, .0502f, .0502f, 0 }, { fa(.190f), .0538f, .0514f, .0514f, 0 }, { fa(.245f), .0533f, .0508f, .0508f, 0 }, { fa(.268f), .0512f, .0486f, .0486f, 0 }, { fa(.263f), .0468f, .0440f, .0440f, 0 }, { fa(.215f), .0430f, .0405f, .0405f, 0 } }; loft(r, k, 28, 4, P_CLOTH, 1, [](float u_, float, vec3) { return V(.275f, .315f, .26f) * (u_ > .72f ? .55f : 1.f); }, side, .75f); }
        r.done();
    }
    u32 put(FrameDesc& F, vec3 eye) {   // hangs it behind the animals in this frame's list of bodies
        u32 n = (u32)r.t.size(); if (!n || F.dynN + n > R.MAXDYN) return 0; Pose P; P.begin(r, X(ident(), eye), 1); P.b[0] = X(ident(), V(0, 0, 0)); if (F.dyn.size() < F.dynN + n) F.dyn.resize(F.dynN + n + 4000); P.skin(&F.dyn[F.dynN], a, b); return n;
    }
};
