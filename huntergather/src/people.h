// people.h - the curator and the townsfolk. Every body part is a stiff model hung from its joint; poses are only angles.
// They look to +z, their right hand is at -x. Angles are in radians: arms and legs forward, elbows and knees bent.
#pragma once
#include "render.h"

struct Pose {
    float shR = 0.05f, elR = 0.2f, inR = 0, shL = 0.05f, elL = 0.2f, inL = 0, wrist = 0, turnR = 0;      // in: arm turned toward the middle. turnR: the forearm round itself, palm down at PI / 2
    float hipR = 0, hipL = 0, kneeR = 0, kneeL = 0, ankR = 0, ankL = 0 /* toes down */, lean = 0, twist = 0, roll = 0 /* over the right leg */, nod = 0, look = 0, out = 0.27f, down = -1;      // out: arms away from the body. down: how far the hips sink, -1: feet on the ground
    bool openR = false, fistL = false;
};
static Pose mix(const Pose& a, const Pose& b, float t) { Pose o = b; const float *p = &a.shR, *q = &b.shR; float* r = &o.shR; for (int i = 0; &r[i] != &o.down; i++) r[i] = lerpf(p[i], q[i], t); return o; }

// ------------------------------------------------------------------ walking and running
// The feet lead: while a foot is on the ground it moves back exactly as fast as the body moves forward, so nothing slides. It lands on the heel, rolls over and
// leaves with the toes, and swings forward in a bow. Hips, knees and ankles follow from that, the arms and shoulders swing against the legs.
static const float THIGH_L = 0.27f, SHIN_L = 0.225f, ANKLE_Y = 0.095f, HIP_Y = 0.585f;
static float stepLength(float v) { return 0.18f + 0.14f * clampf(v, 0, 4.5f); }      // meters from one foot to the other; the phase grows by PI on the way
struct Sole { float z, y, pitch; bool down; };      // the ankle, seen from below the hips; and how far the toes point down
static Sole soleAt(float u, float v) {      // u: 0..1 once around, 0 is where the heel lands
    const float on = smooth(0.0f, 0.6f, v), r = smooth(2.0f, 3.2f, v), d = lerpf(0.60f, 0.38f, r), S = 2 * stepLength(v) * d, front = lerpf(0.42f, 0.38f, r), off = lerpf(0.50f, 0.85f, r), heel = lerpf(0.30f, 0.14f, r); u -= floorf(u); Sole o; float lift = 0; o.down = u < d;
    if (o.down) { const float t = u / d; o.z = S * (front - t); o.pitch = off * smooth(0.55f, 1.05f, t) - heel * (1 - smooth(0.0f, 0.22f, t)); }
    else { const float t = (u - d) / (1 - d), k = t * t * (3 - 2 * t); o.z = S * (front - 1 + k); lift = lerpf(0.055f, 0.15f, r) * sinf(PI * powf(t, 0.8f)); o.pitch = lerpf(off * smooth(0.55f, 1.05f, 1), -heel, smooth(0.05f, 0.85f, t)) + 0.35f * r * sinf(PI * t) * (1 - t); }
    o.z *= on; o.pitch *= on; const float piv = o.pitch > 0 ? 0.14f : -0.06f, c = cosf(o.pitch), s = sinf(o.pitch); o.y = lift * on + ANKLE_Y * c + piv * s; o.z += piv + ANKLE_Y * s - piv * c; return o;      // it rolls over the ball of the foot or the heel
}
static void legTo(float z, float y, float& hip, float& knee) { const float a = THIGH_L, b = SHIN_L, D = clampf(hypotf(z, y), 0.10f, a + b - 0.002f); hip = atan2f(z, y) + acosf(clampf((a * a + D * D - b * b) / (2 * a * D), -1, 1)); knee = PI - acosf(clampf((a * a + b * b - D * D) / (2 * a * b), -1, 1)); }
static Pose walking(float phase, float v) {
    Pose p; const float on = smooth(0.0f, 0.6f, v), r = smooth(2.0f, 3.2f, v), u = phase / (2 * PI), d = lerpf(0.60f, 0.38f, r); if (on <= 0) return p;
    const float over = cosf(4 * PI * (u - d / 2)); p.down = tmax(0.0f, on * (lerpf(0.018f, 0.060f, r) - lerpf(0.013f, -0.030f, r) * over));      // walking one is highest over the standing leg, running lowest
    for (int k = 0; k < 2; k++) { const Sole f = soleAt(u + k * 0.5f, v); float hip, knee; legTo(f.z, HIP_Y - p.down - f.y, hip, knee); (k ? p.hipL : p.hipR) = hip; (k ? p.kneeL : p.kneeR) = knee; (k ? p.ankL : p.ankR) = f.pitch + hip - knee; }
    const float C = cosf(2 * PI * u + 0.35f), late = cosf(2 * PI * u - 0.15f), A = on * lerpf(0.46f, 0.72f, r);      // the right leg is in front at C = 1; elbows follow a moment later
    p.shR = 0.05f - on * lerpf(0.10f, 0.02f, r) - A * C; p.shL = 0.05f - on * lerpf(0.10f, 0.02f, r) + A * C; p.elR = 0.2f + on * (lerpf(0.10f, 0.95f, r) - lerpf(0.12f, 0.32f, r) * late); p.elL = 0.2f + on * (lerpf(0.10f, 0.95f, r) + lerpf(0.12f, 0.32f, r) * late);
    p.inR = 0.30f * r * tmax(0.0f, -C); p.inL = 0.30f * r * tmax(0.0f, C); p.lean = on * lerpf(0.035f, 0.19f, r); p.twist = -on * lerpf(0.10f, 0.20f, r) * C; p.roll = on * lerpf(0.050f, 0.035f, r) * cosf(2 * PI * (u - d / 2)); p.nod = on * (0.02f - 0.03f * over); return p;
}
static const vec3 FIST = { 0.028f, -0.29f, 0 }, PALM = { -0.004f, -0.315f, 0 };      // where a pole runs through the fist, and the middle of an open right hand

struct People {
    enum { HEAD, TORSO, THIGH, SHIN, UARM, ARMR, ARML, FOOT, PARTS_ }; static const int MANY = 26; int m[MANY][PARTS_], bag = 0, map = 0; void init(const Pack& P) { bag = P.model("cur_bag"); map = P.model("atlas_map"); const char *who[MANY] = { "cur", "shop", "va", "vb", "taxi", "bota", "arch", "anti", "skip", "brook", "cliff", "sandy", "pearl", "marlo", "bram", "zara", "odet", "tomas", "inga", "rocco", "willa", "citya", "cityb", "cityc", "ollo" /* the visitor, his green parts shine */, "atlas" /* the travel guide */ }, *part[PARTS_] = { "head", "torso", "thigh", "shin", "uarm", "armR", "armL", "foot" }; for (int i = 0; i < MANY; i++) for (int k = 0; k < PARTS_; k++) m[i][k] = P.model((std::string(who[i]) + "_" + part[k]).c_str()); }
    struct Hands { Mat r, l; };      // the forearms, to put things into the hands
    static Hands arms(const Mat& base, const Pose& p, Mat* upR = 0, Mat* upL = 0, Mat* chest = 0) {
        const float sink = sinkOf(p); const Mat T = base * mT(0, 0.56f - sink, 0) * mZ(p.roll) * mX(p.lean) * mY(p.twist) * mT(0, -0.56f, 0); if (chest) *chest = T; const Mat r = T * mT(-0.23f, 1.06f, 0) * mZ(-p.out) * mY(p.inR) * mX(-p.shR), l = T * mT(0.23f, 1.06f, 0) * mZ(p.out) * mY(-p.inL) * mX(-p.shL); if (upR) *upR = r; if (upL) *upL = l; return { r * mT(0, -0.21f, 0) * mX(-p.elR) * mY(p.turnR), l * mT(0, -0.21f, 0) * mX(-p.elL) };
    }
    static float sinkOf(const Pose& p) { if (p.down >= 0) return p.down; const float a = THIGH_L * cosf(p.hipR) + 0.315f * cosf(p.hipR - p.kneeR), b = THIGH_L * cosf(p.hipL) + 0.315f * cosf(p.hipL - p.kneeL); return HIP_Y - tmax(a, b); }
    Hands draw(std::vector<DrawCmd>& d, int who, const Mat& base, const Pose& p, float glow = 0, bool head = true) const {
        const int* q = m[who]; Mat uR, uL, T; const Hands h = arms(base, p, &uR, &uL, &T); const float shines = who == 24 ? 42.0f : 0.0f; auto put = [&](int k, const Mat& M) { d.push_back({ q[k], M, glow, 0, 0, shines }); }; const Mat flip = { V(-1, 0, 0), V(0, 1, 0), V(0, 0, 1), V(0, 0, 0) };
        put(TORSO, T); if (head && (!who || who == 25)) d.push_back({ who ? map : bag, T, glow, 0, 0, 0 }); /* no bag under water, the air tanks hang there */ if (head) put(HEAD, T * mT(0, 1.22f, 0) * mY(p.look - p.twist) * mX(p.nod - p.lean * 0.6f) * mZ(-p.roll * 0.8f)); put(UARM, uR); put(UARM, uL); if (p.openR) put(ARML, h.r * flip); else put(ARMR, h.r); if (p.fistL) put(ARMR, h.l * flip); else put(ARML, h.l);
        const float s = sinkOf(p); for (int k = 0; k < 2; k++) { const Mat t = base * mT(k ? 0.135f : -0.135f, HIP_Y - s, 0) * mX(-(k ? p.hipL : p.hipR)), n = t * mT(0, -THIGH_L, 0) * mX(k ? p.kneeL : p.kneeR); put(THIGH, t); put(SHIN, n); put(FOOT, n * mT(0, -SHIN_L, 0) * mX(k ? p.ankL : p.ankR)); } return h;
    }
};
