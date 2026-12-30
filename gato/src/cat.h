// cat.h - the base cat: joints and skin from data\cat.bin, one flat list of numbers that describes a whole body pose, and the solver that turns it into joints:
// spine, stabilized head, legs that reach for their paws, shoulder blades that slide, paws that stay where they were put down, a tail with weight.
// Every cat in the game shares this; a coat (coats.h) is only paint.
#pragma once
#include "mesh.h"
#include <windows.h>

struct CatV { vec3 p, n; u8 k[4], j[4], w[4]; };   // 36 bytes
enum { FL, FR, HL, HR };

struct CatModel {
    struct J { char name[24]; int parent; vec3 p; }; std::vector<J> j; std::vector<CatV> v; std::vector<u32> ix; vec3 eyeC[2], eyeR[2]; float sole = 0;   // how high the pads hold the sole off the ground
    bool load() {
        HRSRC h = FindResourceA(0, MAKEINTRESOURCEA(100), MAKEINTRESOURCEA(10)); if (!h) return false; const u8* d = (const u8*)LockResource(LoadResource(0, h)); size_t n = SizeofResource(0, h), at = 0; u32 c[4]; if (!d || n < 20 || memcmp(d, "GATO", 4)) return false; memcpy(c, d + 4, 16); at = 20;
        if (at + c[1] * 40ull + 48 + c[2] * 36ull + c[3] * 4ull != n) return false; j.resize(c[1]); for (J& q : j) { memcpy(&q, d + at, 40); q.name[23] = 0; at += 40; } memcpy(&eyeC[0], d + at, 12); memcpy(&eyeR[0], d + at + 12, 12); memcpy(&eyeC[1], d + at + 24, 12); memcpy(&eyeR[1], d + at + 36, 12); at += 48; v.resize(c[2]); memcpy(v.data(), d + at, c[2] * 36ull); at += c[2] * 36ull; ix.resize(c[3]); memcpy(ix.data(), d + at, c[3] * 4ull); sole = 9; for (const CatV& q : v) if (q.k[0] == 0) sole = tmin(sole, q.p.y); return true;
    }
    int find(const char* s) const { for (size_t i = 0; i < j.size(); i++) if (!strcmp(j[i].name, s)) return (int)i; fatal("The cat has no joint called %s", s); return 0; }
};

// ---- a pose. Lengths in meters away from standing still, angles in radians. The body looks along +Z, +X is its left side
struct Pose {
    float hipX, hipY, hipZ, chestY;            // where the pelvis is, how high the chest is (the body's pitch follows from the two)
    float yaw, roll, spineP, spineY, spineR;   // whole body turn and roll; the spine: hunched +, bent to the left +, twisted
    float neckP, headP, headY, headR, headRel; // neck down +, head: nose down +, left +, tilt; headRel 1 = the head goes with the chest instead of staying level
    float tailP, tailC, tailY, tailW, tailK;   // tail base up +, curl up +, base to the left +, curl to the left +, stiffness
    float earP, earS, jaw, lid, pupil, puff, breath, splay; // ears back +, out +; mouth; eyelids 0 open 1 shut; pupils; fur on end; breathing; knees apart
    float x[4], y[4], z[4], p[4], on[4];       // paws: away from standing, heel up +, planted on the ground or free
    float* f() { return (float*)this; } const float* f() const { return (const float*)this; }
};
static const int PN = sizeof(Pose) / 4;
static inline Pose mixp(const Pose& a, const Pose& b, float t) { Pose r; for (int i = 0; i < PN; i++) r.f()[i] = lerpf(a.f()[i], b.f()[i], t); return r; }
static inline Pose addp(const Pose& a, const Pose& b, float t = 1) { Pose r; for (int i = 0; i < PN; i++) r.f()[i] = a.f()[i] + b.f()[i] * t; return r; }

struct Foot { vec3 w, from, to, off; float yaw, fromYaw, t, dur, lift, pitch, rest; bool swing, free; float gy; };

struct CatRig {
    static const int NT = 10; const CatModel* m = 0; std::vector<quat> q; std::vector<vec3> p; std::vector<vec3> r; std::vector<int> par;
    int jRoot, jSp[6], jNeck[3], jHead, jJaw, jEar[2], jScap[2], jSh[2], jEl[2], jWr[2], jFi[2], jHip[2], jKn[2], jAn[2], jTo[2], jTail[NT]; std::vector<u8> toe;
    vec3 tail[NT + 1], tailV[NT + 1]; bool tailInit = false; vec3 paw0[4]; float reachLost = 0, kneeOut = 0, shinOff = 0, lost[4] = {}, load[2] = { 1, 1 }, scapUp[2] = {}, gFs = 0, gHs = 0;   // for the self-test: how far a paw ended up from where it should be, how far a hind knee points sideways
    void init(const CatModel* M) {
        m = M; size_t n = M->j.size(); q.resize(n); p.resize(n); r.resize(n); par.resize(n); toe.assign(n, 0); for (size_t i = 0; i < n; i++) { r[i] = M->j[i].p; par[i] = M->j[i].parent; const char* s = M->j[i].name; if (strstr(s, "Finger") || strstr(s, "Toe")) toe[i] = strstr(s, "Fingers1") || strstr(s, "Toes1") ? 0 : 1; }
        static const char* S[6] = { "RootPart1_M", "RootPart2_M", "Spine1_M", "Spine2_M", "Spine3_M", "Chest_M" }; jRoot = M->find("Root_M"); for (int i = 0; i < 6; i++) jSp[i] = M->find(S[i]); jNeck[0] = M->find("Neck_M"); jNeck[1] = M->find("Neck1_M"); jNeck[2] = M->find("Neck2_M"); jHead = M->find("Head_M"); jJaw = M->find("Jaw_M");
        for (int s = 0; s < 2; s++) { auto f = [&](const char* a) { return M->find((std::string(a) + (s ? "_R" : "_L")).c_str()); }; jEar[s] = f("Ear"); jScap[s] = f("Scapula"); jSh[s] = f("Shoulder"); jEl[s] = f("Elbow"); jWr[s] = f("Wrist"); jFi[s] = f("Fingers1"); jHip[s] = f("Hip"); jKn[s] = f("Knee"); jAn[s] = f("Ankle"); jTo[s] = f("Toes1"); paw0[s] = r[jFi[s]]; paw0[2 + s] = r[jTo[s]]; } for (int i = 0; i < NT; i++) { char b[16]; snprintf(b, sizeof b, "Tail%d_M", i); jTail[i] = M->find(b); }
    }
    void hang(int i, quat Q) { int a = par[i]; q[i] = Q; p[i] = p[a] + rot(q[a], r[i] - r[a]); }
    // the turn that takes a bone from direction d0 (bending towards k0) to direction d1 (bending towards k1)
    static quat aim(vec3 d0, vec3 k0, vec3 d1, vec3 k1) {
        auto fr = [](vec3 d, vec3 k, vec3* o) { o[0] = norm(d); o[2] = cross(o[0], k); o[2] = len(o[2]) > 1e-5f ? norm(o[2]) : V(1, 0, 0); o[1] = cross(o[2], o[0]); }; vec3 a[3], b[3]; fr(d0, k0, a); fr(d1, k1, b); float M[3][3]; for (int i = 0; i < 3; i++) for (int k = 0; k < 3; k++) { M[i][k] = 0; for (int s = 0; s < 3; s++) M[i][k] += (&b[s].x)[i] * (&a[s].x)[k]; }
        float t = M[0][0] + M[1][1] + M[2][2]; if (t > 0) { float s = sqrtf(t + 1) * 2; return qn(Q((M[2][1] - M[1][2]) / s, (M[0][2] - M[2][0]) / s, (M[1][0] - M[0][1]) / s, s / 4)); } if (M[0][0] > M[1][1] && M[0][0] > M[2][2]) { float s = sqrtf(1 + M[0][0] - M[1][1] - M[2][2]) * 2; return qn(Q(s / 4, (M[0][1] + M[1][0]) / s, (M[0][2] + M[2][0]) / s, (M[2][1] - M[1][2]) / s)); }
        if (M[1][1] > M[2][2]) { float s = sqrtf(1 + M[1][1] - M[0][0] - M[2][2]) * 2; return qn(Q((M[0][1] + M[1][0]) / s, s / 4, (M[1][2] + M[2][1]) / s, (M[0][2] - M[2][0]) / s)); } float s = sqrtf(1 + M[2][2] - M[0][0] - M[1][1]) * 2; return qn(Q((M[0][2] + M[2][0]) / s, (M[1][2] + M[2][1]) / s, s / 4, (M[1][0] - M[0][1]) / s));
    }
    // the shortest turn from how the parent bone hangs: the limb never rolls around itself, so the skin at hip and shoulder doesn't fold
    static quat follow(quat parent, vec3 d0, vec3 d1) { return qn(qBetween(rot(parent, d0), d1) * parent); }
    // knees and heels are hinges: the bone turns around the sideways axis of the one above it, however far the leg folds
    static quat hinge(vec3 d0, vec3 d1, vec3 side) { return aim(d0, cross(V(1, 0, 0), d0), d1, cross(side, d1)); }
    // where a point of the resting head is now, in the body's frame
    vec3 onHead(vec3 rest) const { return p[jHead] + rot(q[jHead], rest - r[jHead]); }
    // elbow or knee between a and t; pulls t closer when it is out of reach
    static vec3 bend(vec3 a, vec3& t, float l1, float l2, vec3 pole) { vec3 d = t - a; float D = len(d), mx = (l1 + l2) * .998f, mn = fabsf(l1 - l2) * 1.04f + .002f; vec3 u = norm(d); if (D > mx) { D = mx; t = a + u * D; } if (D < mn) { D = mn; t = a + u * D; } float c = clampf((l1 * l1 + D * D - l2 * l2) / (2 * l1 * D), -1, 1), s = sqrtf(1 - c * c); vec3 k = pole - u * dot(pole, u); k = norm(k); return a + u * (l1 * c) + k * (l1 * s); }

    // joints have weight: elbow, knee and heel turn at most this fast, so a leg that has to fold the other way swings over instead of flipping
    vec3 eDir[2], kDir[2], hDir[2], tDir[2]; float onS[4] = { 1, 1, 1, 1 }; bool settled = false; float quick = 1, restK[2] = {}; bool busy[2] = {};
    vec3 slew(vec3& s, vec3 want, float dt) const { want = norm(want); if (!settled) return s = want; const float a = acosf(clampf(dot(s, want), -1, 1)); if (a < 1e-4f) return s = want; const float st = tmin(a * (1 - expf(-42 * quick * dt)), 10 * quick * dt); vec3 w = want; if (a > 3.0f) w = norm(want + V(want.y * .2f, -want.x * .2f + .05f, .1f)); const float b = acosf(clampf(dot(s, w), -1, 1)), sb = sinf(b); if (sb < 1e-4f) return s = want; return s = norm(s * (sinf(b - st) / sb) + w * (sinf(st) / sb)); }

    // the side an elbow or heel stands out to, seen along the line a from one end of the limb to the other. It is carried along when that line turns, and swings around it towards where it wants to be: no flips, wherever the paw goes
    struct Hinge { vec3 a, k; }; Hinge eH[2], hH[2];
    vec3 swing(Hinge& H, vec3 a, vec3 want, float dt) const {
        a = norm(a); want = want - a * dot(want, a); const float sure = len(want); if (!settled) { H.a = a; return H.k = sure > 1e-5f ? norm(want) : norm(cross(a, V(1, 0, 0))); } vec3 k = rot(qBetween(H.a, a), H.k); k = norm(k - a * dot(k, a)); H.a = a; if (sure < 1e-5f) return H.k = k;
        want = norm(want); const float d = atan2f(dot(cross(k, want), a), dot(k, want)), st = clampf(d * (1 - expf(-45 * clampf(sure / .3f, 0, 1) * dt)), -10 * quick * dt, 10 * quick * dt); return H.k = norm(k * cosf(st) + cross(a, k) * sinf(st));
    }
    // the same side, turned up just far enough that the joint stays off the ground
    static vec3 above(vec3 o, vec3 t, float l1, float l2, vec3 k, float fl) {
        const vec3 d = t - o; const float D = clampf(len(d), fabsf(l1 - l2) * 1.04f + .002f, (l1 + l2) * .998f), c = clampf((l1 * l1 + D * D - l2 * l2) / (2 * l1 * D), -1, 1), r = l1 * sqrtf(1 - c * c); const vec3 a = norm(d); k = norm(k - a * dot(k, a)); vec3 u = V(0, 1, 0) - a * a.y; const float uy = len(u), y = fl - o.y - a.y * l1 * c; if (uy < .05f || r * dot(k, V(0, 1, 0)) >= y) return k;
        u = norm(u); const vec3 w = cross(a, u); const float m = acosf(clampf(y / tmax(1e-5f, r * uy), -1, 1)), f = atan2f(dot(k, w), dot(k, u)); return u * cosf(clampf(f, -m, m)) + w * sinf(clampf(f, -m, m));
    }

    // a part of the turn r. A raised forearm is turned by about 180 degrees against its paw: which way around is remembered in o, so that the wrist doesn't flip
    quat wrRel[2] = { { 0, 0, 0, 1 }, { 0, 0, 0, 1 } }; float heelW[2] = {};
    quat part(quat& o, quat r, float t) const { const float d = r.x * o.x + r.y * o.y + r.z * o.z + r.w * o.w; if (settled ? (d < 0 ? r.w <= .35f : r.w < -.35f) : r.w < 0) r = Q(-r.x, -r.y, -r.z, -r.w); o = r; const float a = acosf(clampf(r.w, -1, 1)), s = sinf(a); if (s < 1e-4f) return Q(0, 0, 0, 1); const float k = sinf(a * t) / s; return qn(Q(r.x * k, r.y * k, r.z * k, cosf(a * t))); }

    void spine(const Pose& P, float pitch, float gH) {
        q[jRoot] = qY(P.yaw) * qX(-pitch) * qZ(P.roll); p[jRoot] = r[jRoot] + V(P.hipX, P.hipY + gH, P.hipZ); static const float W[6] = { .08f, .12f, .20f, .22f, .20f, .18f };
        for (int i = 0; i < 6; i++) { int a = par[jSp[i]]; hang(jSp[i], q[a] * qY(P.spineY * W[i]) * qX(P.spineP * W[i]) * qZ(P.spineR * W[i])); }
    }
    // an elbow or knee e, l away from its shoulder or hip o, doesn't go into the ground
    float gnd[4] = {};   // the ground under each paw on its own: one can be up on the curb and the other down in the street
    float floorY = 0; void lift(vec3 o, vec3& e, float l, float fl) const { if (e.y >= fl || floorY < -1) return; vec3 h = V(e.x - o.x, 0, e.z - o.z); const float dy = clampf(fl - o.y, -l, l), r = sqrtf(tmax(1e-6f, l * l - dy * dy)); h = len(h) > 1e-4f ? norm(h) : V(0, 0, -1); e = o + h * r + V(0, dy, 0); }
    // feet: where the paws should be, in the body's own frame. gF, gH: how much higher the ground is under the front and hind paws. B: body to world, for the tail
    void solve(const Pose& P, const vec3* feet, const float* fpitch, const float* fyaw, float gF, float gH, const M34& B, const Solid* W, float dt) {
        float lo = -1.4f, hi = 1.5f, want = r[jSp[5]].y + P.chestY + gF; for (int i = 0; i < 15; i++) { float c = (lo + hi) / 2; spine(P, c, gH); if (p[jSp[5]].y < want) lo = c; else hi = c; } spine(P, (lo + hi) / 2, gH); const quat CQ = q[jSp[5]], RQ = q[jRoot]; const vec3 up = rot(CQ, V(0, 1, 0)); p[jSp[5]] += up * (P.breath * .002f); p[jSp[3]] += rot(q[jSp[3]], V(0, P.breath * .003f, 0));
        quat h = qY(P.headY) * qX(P.headP) * qZ(P.headR), H = slerp(h, CQ * h, clampf(P.headRel, 0, 1)); for (int i = 0; i < 3; i++) hang(jNeck[i], slerp(CQ, H, .22f + .2f * i) * qX(P.neckP * (.45f + .275f * i))); hang(jHead, H);
        // the head is thicker than the neck: lying on its side or back it rests on the ground, the neck gives way
        if (floorY > -1) for (int k = 0; k < 3; k++) { const vec3 c = onHead(V(0, .272f, .212f)), d = c - p[jNeck[0]]; const float dy = gF + .056f - c.y; if (dy <= 0) break; const quat b = qBetween(d, d + V(0, dy, 0)); for (int i = 0; i < 3; i++) hang(jNeck[i], qn(b * q[jNeck[i]])); hang(jHead, H); }
        // legs
        reachLost = kneeOut = shinOff = 0; gFs = gF; gHs = gH; if (!tailInit) settled = false; for (int i = 0; i < 4; i++) onS[i] = settled ? ease(onS[i], P.on[i] > .5f ? 1.f : 0.f, 8 * quick, dt) : P.on[i] > .5f ? 1.f : 0.f;
        // rolled over, the paws belong to the body and turn with it. Standing, they belong to the ground. fold: how much of the first
        const float fold = smooth(.45f, 1.05f, fabsf(P.roll)); const quat I = Q(0, 0, 0, 1), CB = slerp(I, CQ, fold), HB = slerp(I, RQ, fold); auto pawAt = [&](int i, vec3 f) { const int b = i < 2 ? jSp[5] : jRoot; vec3 t = mixv(f, p[b] + rot(q[b], paw0[i] + V(P.x[i], P.y[i], P.z[i]) - r[b]), fold); if (floorY > -1 && fold > 0) t.y = tmax(t.y, (i < 2 ? gF : gH) + paw0[i].y * .85f); return t; };
        for (int s = 0; s < 2; s++) {
            const float sg = s ? -1.f : 1.f; const quat FB = slerp(qY(fyaw[s]), CQ, fold); quat fq = FB * qX(fpitch[s]); vec3 T = pawAt(s, feet[s]), up0 = r[jWr[s]] - r[jFi[s]], w = T + rot(fq, up0); const vec3 wWant = w; hang(jScap[s], CQ); vec3 l = rot(conj(CQ), w - p[jScap[s]]), l0 = r[jWr[s]] - r[jScap[s]]; float da = clampf(atan2f(l.z, -l.y) - atan2f(l0.z, -l0.y), -1.9f, 1.9f), dx =clampf(atan2f(l.x, tmax(.04f, -l.y)) - atan2f(l0.x, -l0.y), -.6f, .6f);
            q[jScap[s]] = CQ * qZ(dx * .35f) * qX(-da * .42f); /* the blade slides over the ribs: up when the leg carries (crouching you can see it over the back), down and forward when it reaches */ const float low = smooth(-.025f, -.060f, P.chestY) * (1 - .5f * smooth(-.095f, -.115f, P.chestY)), geo = clampf((len(l0) - len(l)) * .42f, -.012f, .020f), rise = lerpf(geo, geo * .4f + .020f * load[s] - .009f, low); scapUp[s] = geo * .25f + low * (.017f * load[s] - .003f);
            p[jScap[s]] += up * rise + rot(CQ, V(0, 0, clampf(l.z - l0.z, -.13f, .13f) * lerpf(.16f, .26f, low))); hang(jSh[s], q[jScap[s]]);
            const float l1 = len(r[jEl[s]] - r[jSh[s]]), l2 = len(r[jWr[s]] - r[jEl[s]]); vec3 w2 = w, pole = V(sg * (.10f + .2f * P.splay + (floorY > -1 ? .7f * smooth(.070f, .045f, p[jSh[s]].y - gF) : 0)), .12f, -1); { const vec3 u = norm(l); pole = rot(CQ, mixv(pole, V(sg * .25f, -u.z, u.y), smooth(-.35f, .25f, u.y) * (floorY > -1 ? smooth(.055f, .095f, p[jSh[s]].y - gF) : 1))); /* a raised arm: the elbow stays under the paw */ } float d = len(w - p[jSh[s]]), st = clampf(d / ((l1 + l2) * .998f), 1, 1.05f); if (floorY > -1) pole = above(p[jSh[s]], w, l1 * st, l2 * st, pole, gF + .021f); pole = rot(CQ, swing(eH[s], rot(conj(CQ), w - p[jSh[s]]), rot(conj(CQ), pole), dt)); vec3 e = bend(p[jSh[s]], w2, l1 * st, l2 * st, pole);
            // lying, the elbow rests on the ground behind the shoulder and the forearm lies in front of it. The paw is then so close to the shoulder that it says nothing about where the elbow goes
            { const vec3 o = p[jSh[s]]; const float now = floorY > -1 && !busy[s] ? smooth(.068f, .050f, o.y - gF) * smooth(.090f, .055f, d) * smooth(.95f, .5f, fabsf(P.roll)) : 0, rest = restK[s] = settled ? ease(restK[s], now, 11, dt) : now; if (rest > .002f) { vec3 b = rot(CQ, V(sg * .22f, 0, -1)); b.y = 0; const float dy = clampf(gF + .021f - o.y, -l1, 0); const vec3 es = o + norm(b) * sqrtf(l1 * l1 - dy * dy) + V(0, dy, 0); e = o + norm(mixv(e, es, rest) - o) * l1; w2 = e + norm(w2 - e) * lerpf(l2 * st, l2, rest); }
              const float le = len(e - o), lf = len(w2 - e); e = o + rot(CQ, slew(eDir[s], rot(conj(CQ), e - o), dt)) * le; w2 = e + norm(w2 - e) * lf; }
            T += w2 - wWant; lost[s] = len(w2 - wWant); reachLost = tmax(reachLost, lost[s]);
            { const vec3 d0 = r[jEl[s]] - r[jSh[s]], d1 = e - p[jSh[s]]; q[jSh[s]] = slerp(follow(q[jScap[s]], d0, d1), hinge(d0, d1, rot(q[jScap[s]], V(1, 0, 0))), smooth(.3f, -.5f, dot(norm(d1), rot(q[jScap[s]], norm(d0))))); } p[jEl[s]] = e; q[jEl[s]] = slerp(follow(q[jSh[s]], r[jWr[s]] - r[jEl[s]], w2 - e), hinge(r[jWr[s]] - r[jEl[s]], w2 - e, rot(q[jSh[s]], V(1, 0, 0))), smooth(.2f, -.4f, dot(norm(w2 - e), rot(q[jSh[s]], norm(r[jWr[s]] - r[jEl[s]])))) * smooth(.75f, .4f, fabsf(dot(norm(w2 - e), rot(q[jSh[s]], V(1, 0, 0)))))); /* folded far, it is a hinge */ p[jWr[s]] = w2; q[jWr[s]] = q[jEl[s]] * part(wrRel[s], conj(q[jEl[s]]) * fq, .75f); q[jFi[s]] = FB * qX(fpitch[s] * lerpf(.85f, .25f, onS[s])); p[jFi[s]] = T;
        }
        for (int s = 0; s < 2; s++) {
            const float sg = s ? -1.f : 1.f; const quat FB = slerp(qY(fyaw[2 + s]), RQ, fold); vec3 T = pawAt(2 + s, feet[2 + s]); const vec3 T0 = T; hang(jHip[s], RQ); const vec3 h0 = p[jHip[s]], d0 = r[jTo[s]] - r[jHip[s]], d1 = rot(conj(HB), T - h0); float ratio = len(d1) / len(d0), lean = clampf(atan2f(d1.z, tmax(.02f, -d1.y)) - atan2f(d0.z, -d0.y), -1.2f, 1.2f), th = fpitch[2 + s] - lean * .5f * (lean > 0 ? .55f : 1) + clampf((ratio - 1) * 1.9f, -1.25f, .22f) ;
            th = lerpf(th, -1.22f, onS[2 + s] * smooth(-.105f, -.045f, d1.y));   // hips on the ground: the whole foot lies flat
            quat fq = FB * qX(th); vec3 an = T + rot(fq, r[jAn[s]] - r[jTo[s]]); an.y = lerpf(an.y, tmax(an.y, T.y + .006f), onS[2 + s]); const float l1 = len(r[jKn[s]] - r[jHip[s]]), l2 = len(r[jAn[s]] - r[jKn[s]]); const vec3 rx = rot(RQ, V(1, 0, 0));
            // the foot never changes its length: a paw too far away comes closer, and a heel that the leg can't reach (or that is too close to the hip) swings around the paw
            { const float L = len(r[jAn[s]] - r[jTo[s]]), M = (l1 + l2) * .995f, mn = fabsf(l1 - l2) * 1.05f + .004f; vec3 ht = T - h0; float D = len(ht); if (D > M + L - .002f) { vec3 c = ht * ((M + L - .002f) / D) - ht; T += c; an += c; } const float e = len(an - h0); if (e > M || e < mn) { vec3 t = h0; an = bend(T, t, L, e > M ? M : mn, an - T); } an = T + norm(an - T) * L; }
            // the knee stays in the plane of the leg: in front of the line from hip to ankle, up beside the belly when the leg folds, never out to the side
            vec3 a2 = an, pole = cross(norm(an - h0), rx) + rx * (sg * (.10f + .14f * P.splay)); pole += rot(RQ, V(0, .75f, 1)) * (2 * smooth(-.115f, -.065f, d1.y)); /* folded, the knee comes up beside the belly, never down to the ground */ float d = len(an - h0), st = clampf(d / ((l1 + l2) * .998f), 1, 1.03f); vec3 k = bend(h0, a2, l1 * st, l2 * st, pole);
            // a thigh folds against the flank, not through the back: past that the knee stops and the lower leg gives a little
            { const vec3 ru = rot(RQ, V(0, 1, 0)), rf = rot(RQ, V(0, 0, 1)), v = k - h0; const float L = l1 * st, x = clampf(dot(v, rx) * sg, -.012f, .016f) * sg, l = sqrtf(tmax(1e-6f, L * L - x * x)), an2 = atan2f(dot(v, ru), dot(v, rf)), top = .32f + .62f * smooth(-.085f, -.045f, d1.y) + .5f * smooth(0, .08f, d1.y), c = an2 > top - .3f && an2 < 2.6f ? top - .3f * expf(-(an2 - top + .3f) / .3f) : an2; k = h0 + rx * x + ru * (l * sinf(c)) + rf * (l * cosf(c)); }
            // sitting and lying the thigh lies along the belly, pointing forward, whatever the paw says: hip and heel are too close together to decide it
            { const float w = smooth(-.105f, -.060f, d1.y) * smooth(.050f, -.010f, d1.y) * smooth(1.2f, .4f, fabsf(P.roll)) * tmax(onS[2 + s], smooth(.14f, .34f, fabsf(P.roll))); if (w > 0) k = h0 + norm(mixv(norm(k - h0), rot(RQ, norm(V(sg * .12f, -.16f, 1))), w)) * (l1 * st); }
            { slew(kDir[s], rot(conj(RQ), k - h0), dt); vec3& v = kDir[s]; const float x = v.x * sg; if (x > .22f || x < -.25f) v = norm(V(clampf(x, -.25f, .22f) * sg, v.y, v.z)); k = h0 + rot(RQ, v) * (l1 * st); } lift(h0, k, l1 * st, gH + .024f); kneeOut = tmax(kneeOut, dot(k - h0, rx) * sg); T += a2 - an;
            // the knee has moved: put the heel back where both the lower leg and the foot have their own length
            { const float L = len(r[jAn[s]] - r[jTo[s]]); const vec3 pl = cross(rx, norm(T - k)) + rx * (sg * .04f);   /* the heel is always behind the line from knee to toes */ a2 = bend(k, T, l2, L, pl); const float gr = gnd[2 + s], fl = gr + paw0[2 + s].y + .003f, tf = gr + paw0[2 + s].y * .85f; a2 = k + rot(RQ, slew(hDir[s], rot(conj(RQ), a2 - k), dt)) * l2; if (onS[2 + s] > .01f) { vec3 b = a2; for (int i = 0; i < 5; i++) { b = T + norm(b - T) * L; b = k + norm(b - k) * l2; } a2 = k + norm(mixv(a2, b, onS[2 + s]) - k) * l2; } T = a2 + norm(T - a2) * L;
              { const float w = floorY > -1 ? smooth(0, .018f, fl - a2.y) : 0; heelW[s] = settled ? ease(heelW[s], w, 16 * quick, dt) : w; }
              if (floorY > -1 && a2.y < fl) { vec3 u = V(a2.x - k.x, 0, a2.z - k.z), w = V(T.x - a2.x, 0, T.z - a2.z), bk = rot(RQ, V(0, 0, -1)); bk.y = 0; bk = norm(bk); const vec3 sd = V(bk.z, 0, -bk.x); { const float wt = lerpf(.75f, 1, onS[2 + s]) * smooth(.6f, .3f, fabsf(P.yaw)) * heelW[s]; u = mixv(norm(u), bk + sd * clampf(dot(u, sd) / .10f, -.15f, .15f), wt); w = mixv(norm(w), bk * -1.f + sd * clampf(dot(w, sd) / .06f, -.25f, .25f), wt); } const float dy = clampf(fl - k.y, -l2, l2), ty = tmax(T.y, tf), e = clampf(ty - fl, -L, L); a2 = k + norm(u) * sqrtf(l2 * l2 - dy * dy) + V(0, dy, 0); T = a2 + norm(w) * sqrtf(L * L - e * e) + V(0, e, 0); }
              if (floorY > -1 && T.y < tf) { vec3 w = V(T.x - a2.x, 0, T.z - a2.z), fw = rot(FB, V(0, 0, 1)); fw.y = 0; w = w + norm(fw) * .03f; const float e = clampf(tf - a2.y, -L, L); T = a2 + norm(w) * sqrtf(L * L - e * e) + V(0, e, 0); }
              { const vec3 f = rot(RQ, slew(tDir[s], rot(conj(RQ), T - a2), dt)); T = a2 + norm(mixv(f, norm(T - a2), onS[2 + s])) * L; }
            } lost[2 + s] = len(T - T0); reachLost = tmax(reachLost, lost[2 + s]); shinOff = tmax(shinOff, fabsf(len(a2 - k) / l2 - 1));
            q[jHip[s]] = follow(RQ, r[jKn[s]] - r[jHip[s]], k - h0); p[jKn[s]] = k; q[jKn[s]] = hinge(r[jAn[s]] - r[jKn[s]], a2 - k, rot(q[jHip[s]], V(1, 0, 0))); p[jAn[s]] = a2; q[jAn[s]] = hinge(r[jTo[s]] - r[jAn[s]], T - a2, rot(FB, V(1, 0, 0))); q[jTo[s]] = FB * qX(th * .8f * (1 - onS[2 + s])); p[jTo[s]] = T;
        }
        settled = true;
        // whatever is left hangs on its parent: toes, ears, eyes, jaw
        hang(jJaw, H * qX(P.jaw)); for (int s = 0; s < 2; s++) hang(jEar[s], H * qZ((s ? 1.f : -1.f) * P.earS) * qX(-P.earP) * qY((s ? 1.f : -1.f) * P.earP * .5f));
        std::vector<u8> done(q.size(), 0); done[jRoot] = done[jHead] = done[jJaw] = 1; for (int i : jSp) done[i] = 1; for (int i : jNeck) done[i] = 1; for (int i : jTail) done[i] = 1; for (int s = 0; s < 2; s++) for (int i : { jEar[s], jScap[s], jSh[s], jEl[s], jWr[s], jFi[s], jHip[s], jKn[s], jAn[s], jTo[s] }) done[i] = 1; for (size_t i = 0; i < q.size(); i++) if (!done[i]) hang((int)i, q[par[i]]);
        // the tail: a chain that chases its pose, slower towards the tip, and lies on the ground and around the body instead of going through
        const float down = smooth(-.3f, -.6f, P.tailP);   // 1: the tail is put away on the ground
        quat BQ = aim(V(0, 1, 0), V(0, 0, 1), B.y, B.z), tq = slerp(RQ, qY(P.yaw), down) * qY(-P.tailY) * qX(P.tailP); const vec3 t0 = p[jRoot] + rot(RQ, r[jTail[0]] - r[jRoot]); const float sl = len(r[jTail[1]] - r[jTail[0]]); vec3 at = t0, goal[NT + 1]; goal[0] = mpt(B, t0);
        for (int i = 0; i < NT; i++) { if (i) tq = tq * qY(-P.tailW / (NT - 1)) * qX(P.tailC / (NT - 1)); at += rot(tq, V(0, 0, -sl)); goal[i + 1] = mpt(B, at); if (down > 0 && i) goal[i + 1].y = lerpf(goal[i + 1].y, tmin(goal[i + 1].y, B.t.y + .016f), down); } if (!tailInit) { for (int i = 0; i <= NT; i++) { tail[i] = goal[i]; tailV[i] = V(0, 0, 0); } tailInit = true; }
        tail[0] = goal[0]; vec3 hipW = mpt(B, p[jRoot] - V(0, .03f, 0)), chW = mpt(B, p[jSp[5]] - V(0, .03f, 0)); for (int i = 1; i <= NT; i++) { float w = lerpf(34, 11, i / (float)NT) * (1 + P.tailK); vec3 g = tail[i - 1] + (goal[i] - goal[i - 1]); g = mixv(goal[i], g, .65f); spring(tail[i].x, tailV[i].x, g.x, w, dt); spring(tail[i].y, tailV[i].y, g.y, w, dt); spring(tail[i].z, tailV[i].z, g.z, w, dt);
            vec3 d = tail[i] - tail[i - 1]; if (i > 1) { vec3 pd = norm(tail[i - 1] - tail[i - 2]); d = norm(d); float c = dot(d, pd); if (c < .72f) { vec3 s = d - pd * c; s = len(s) > 1e-4f ? norm(s) : V(0, 1, 0); d = pd * .72f + s * .694f; } } tail[i] = tail[i - 1] + norm(d) * sl;
            if (i > 2) { vec3 ax = chW - hipW; float u = clampf(dot(tail[i] - hipW, ax) / tmax(1e-5f, dot(ax, ax)), 0, 1); vec3 c = hipW + ax * u, e = tail[i] - c; float R = .072f, l = len(e); if (l < R && l > 1e-4f) tail[i] = c + e * (R / l); }
            float g0 = W ? W->ground(tail[i].x, tail[i].z, tail[i - 1].y + .08f) + .0155f : -9; if (tail[i].y < g0) { tail[i].y = g0; tailV[i].y = tmax(0.0f, tailV[i].y); } tail[i] = tail[i - 1] + norm(tail[i] - tail[i - 1]) * sl; }
        quat last = BQ * RQ; for (int i = 0; i < NT; i++) { vec3 d = tail[i + 1] - tail[i]; last = qBetween(rot(last, V(0, 0, -1)), d) * last; q[jTail[i]] = conj(BQ) * last; vec3 o = tail[i] - B.t; p[jTail[i]] = V(dot(o, B.x), dot(o, B.y), dot(o, B.z)); }
    }
    // three rows a joint, ready for the graphics card
    void skin(const M34& B, float* o) const { for (size_t i = 0; i < q.size(); i++) { vec3 x = mdir(B, rot(q[i], V(1, 0, 0))), y = mdir(B, rot(q[i], V(0, 1, 0))), z = mdir(B, rot(q[i], V(0, 0, 1))), t = mpt(B, p[i] - rot(q[i], r[i])); float a[12] = { x.x, y.x, z.x, t.x, x.y, y.y, z.y, t.y, x.z, y.z, z.z, t.z }; memcpy(o + i * 12, a, 48); } }
};

// ---- gait: which paw is down when. Numbers from how cats walk (hind, front of the same side, other hind, other front), trot (diagonal pairs) and gallop (both hinds, then both fronts)
struct Gait { float off[4], duty, freq, lift; };
static Gait gaitAt(float v, float sneak) {
    static const float O[3][4] = { { .25f, .75f, 0, .5f }, { .5f, 1.f, 0, .5f }, { .50f, .61f, 0, .11f } }; float a = smooth(1.55f, 2.3f, v), b = smooth(2.9f, 3.9f, v); Gait g; for (int i = 0; i < 4; i++) { g.off[i] = lerpf(lerpf(O[0][i], O[1][i], a), O[2][i], b); }
    g.duty = lerpf(lerpf(lerpf(.62f, .68f, sneak), .46f, a), .27f, b); float S = lerpf(lerpf(lerpf(.235f, .25f, sneak), .27f, a), .33f, b); g.freq = tmax(v * g.duty / S, lerpf(1.15f, .55f, sneak)); g.lift = lerpf(lerpf(lerpf(.034f, .024f, sneak), .045f, a), .058f, b); return g;
}
