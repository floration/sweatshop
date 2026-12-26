// people.h - the curator and the townsfolk. Every body part is a stiff model hung from its joint; poses are only angles.
// They look to +z, their right hand is at -x. Angles are in radians: arms and legs forward, elbows and knees bent.
#pragma once
#include "render.h"

struct Pose {
    float shR = 0.05f, elR = 0.2f, inR = 0, shL = 0.05f, elL = 0.2f, inL = 0, wrist = 0;      // in: arm turned toward the middle
    float hipR = 0, hipL = 0, kneeR = 0, kneeL = 0, lean = 0, twist = 0, nod = 0, look = 0, out = 0.20f, down = -1;      // out: arms away from the body. down: how far the hips sink, -1: feet on the ground
    bool openR = false, fistL = false;
};
static Pose mix(const Pose& a, const Pose& b, float t) { Pose o = b; const float *p = &a.shR, *q = &b.shR; float* r = &o.shR; for (int i = 0; i < 16; i++) r[i] = lerpf(p[i], q[i], t); return o; }
static Pose walking(float phase, float speed) {
    Pose p; const float k = clampf(speed / 3.6f, 0, 1), s = sinf(phase), c = cosf(phase), A = 0.78f * k; p.hipR = A * s + 0.06f * k; p.hipL = -A * s + 0.06f * k; p.kneeR = k * (0.12f + 1.0f * tmax(0.0f, c)); p.kneeL = k * (0.12f + 1.0f * tmax(0.0f, -c)); p.shR = -0.62f * k * s + 0.05f; p.shL = 0.62f * k * s + 0.05f; p.elR = p.elL = 0.18f + 0.62f * k; p.lean = 0.13f * k; p.twist = 0.12f * k * s; return p;
}
static const vec3 FIST = { 0.028f, -0.29f, 0 }, PALM = { -0.004f, -0.315f, 0 };      // where a pole runs through the fist, and the middle of an open right hand

struct People {
    enum { HEAD, TORSO, THIGH, SHIN, UARM, ARMR, ARML }; static const int MANY = 8; int m[MANY][7], bag = 0; void init(const Pack& P) { bag = P.model("cur_bag"); const char *who[MANY] = { "cur", "shop", "va", "vb", "taxi", "bota", "arch", "anti" }, *part[7] = { "head", "torso", "thigh", "shin", "uarm", "armR", "armL" }; for (int i = 0; i < MANY; i++) for (int k = 0; k < 7; k++) m[i][k] = P.model((std::string(who[i]) + "_" + part[k]).c_str()); }
    struct Hands { Mat r, l; };      // the forearms, to put things into the hands
    static Hands arms(const Mat& base, const Pose& p, Mat* upR = 0, Mat* upL = 0, Mat* chest = 0) {
        const float sink = sinkOf(p); const Mat T = base * mT(0, 0.56f - sink, 0) * mX(p.lean) * mY(p.twist) * mT(0, -0.56f, 0); if (chest) *chest = T; const Mat r = T * mT(-0.23f, 1.06f, 0) * mZ(-p.out) * mY(p.inR) * mX(-p.shR), l = T * mT(0.23f, 1.06f, 0) * mZ(p.out) * mY(-p.inL) * mX(-p.shL); if (upR) *upR = r; if (upL) *upL = l; return { r * mT(0, -0.21f, 0) * mX(-p.elR), l * mT(0, -0.21f, 0) * mX(-p.elL) };
    }
    static float sinkOf(const Pose& p) { if (p.down >= 0) return p.down; const float a = 0.27f * cosf(p.hipR) + 0.315f * cosf(p.hipR - p.kneeR), b = 0.27f * cosf(p.hipL) + 0.315f * cosf(p.hipL - p.kneeL); return 0.585f - tmax(a, b); }
    Hands draw(std::vector<DrawCmd>& d, int who, const Mat& base, const Pose& p, float glow = 0, bool head = true) const {
        const int* q = m[who]; Mat uR, uL, T; const Hands h = arms(base, p, &uR, &uL, &T); auto put = [&](int k, const Mat& M) { d.push_back({ q[k], M, glow, 0, 0, 0 }); }; const Mat flip = { V(-1, 0, 0), V(0, 1, 0), V(0, 0, 1), V(0, 0, 0) };
        put(TORSO, T); if (head && !who) d.push_back({ bag, T, glow, 0, 0, 0 }); /* no bag under water, the air tanks hang there */ if (head) put(HEAD, T * mT(0, 1.22f, 0) * mY(p.look - p.twist) * mX(p.nod - p.lean * 0.6f)); put(UARM, uR); put(UARM, uL); if (p.openR) put(ARML, h.r * flip); else put(ARMR, h.r); if (p.fistL) put(ARMR, h.l * flip); else put(ARML, h.l);
        const float s = sinkOf(p); for (int k = 0; k < 2; k++) { const Mat t = base * mT(k ? 0.135f : -0.135f, 0.585f - s, 0) * mX(-(k ? p.hipL : p.hipR)); put(THIGH, t); put(SHIN, t * mT(0, -0.27f, 0) * mX(k ? p.kneeL : p.kneeR)); } return h;
    }
};
