// effects.h - skid marks and tyre smoke, driven by the rig's wheel positions and the controller's slip numbers.
#pragma once
#include "camera.h"

struct FxParams { float skids = 1, smoke = 1, smokeAmount = 1.0f, skidLife = 0; };
static FxParams g_fx;
static void registerFxTweaks() {
    const char* P = "EFFECTS";
    twBool(P, "skid marks", &g_fx.skids, "Tyre marks on the ground while sliding.");
    twBool(P, "smoke", &g_fx.smoke, "Tyre smoke while sliding / spinning.");
    tw(P, "smoke amount", &g_fx.smokeAmount, 0, 4, 0.1f, "Smoke particle rate multiplier.");
}

struct SkidQuad { V3 a, b, c, d; float alpha; };
struct Smoke { V3 p, v; float life, max, size; };
struct Effects {
    std::vector<SkidQuad> skids; size_t skidHead = 0;
    V3 last[4]; bool lastOn[4] = {};
    std::vector<Smoke> smoke; float smokeAcc[4] = {};
};
static const size_t MAX_SKIDS = 6000;

static void fxClear(Effects& e) { e.skids.clear(); e.skidHead = 0; e.smoke.clear(); for (bool& b : e.lastOn) b = false; }

static void fxUpdate(Effects& e, const VisualRig& r, const VehicleController& vc, float dt) {
    const CarTelemetry& t = vc.t;
    float fpk = g_cp.frontPeakSlip * DEG, rpk = g_cp.rearPeakSlip * DEG;
    float sF = clampf((fabsf(t.alphaF) - fpk * 1.1f) / (fpk * 2.5f), 0, 1);
    float sR = clampf((fabsf(t.alphaR) - rpk * 0.9f) / (rpk * 2.5f), 0, 1);
    sR = std::max(sR, t.wheelspin * 0.9f);
    if (t.handbrake > 0.5f && fabsf(t.vx) > 2) sR = std::max(sR, 0.7f);
    if (t.brake > 0.9f && fabsf(t.vx) > 8) sF = std::max(sF, 0.25f);
    if (t.speed < 1.5f && t.wheelspin < 0.1f) sF = sR = 0;
    for (int i = 0; i < 4; i++) {
        float s = i < 2 ? sF : sR;
        V3 down = r.basis.y * -r.wheelR;
        V3 p = r.wheelPos[i] + down; p.y += 0.018f + i * 0.001f;
        bool on = r.wheelOnGround[i] && s > 0.05f;
        if (on && e.lastOn[i] && g_fx.skids > 0.5f) {
            V3 d = p - e.last[i]; float dl = len(d);
            if (dl > 0.25f) {
                V3 side = norm(v3(-d.z, 0, d.x)) * 0.11f;
                SkidQuad q = { e.last[i] - side, p - side, p + side, e.last[i] + side, clampf(s * 0.8f + 0.15f, 0, 0.75f) };
                if (e.skids.size() < MAX_SKIDS) e.skids.push_back(q); else { e.skids[e.skidHead] = q; e.skidHead = (e.skidHead + 1) % MAX_SKIDS; }
                e.last[i] = p;
            }
        } else e.last[i] = p;
        e.lastOn[i] = on;
        // smoke
        if (g_fx.smoke > 0.5f && on) {
            e.smokeAcc[i] += dt * s * 45.0f * g_fx.smokeAmount;
            while (e.smokeAcc[i] >= 1) {
                e.smokeAcc[i] -= 1;
                Smoke sm; sm.p = p + v3(frand2() * 0.2f, 0.15f, frand2() * 0.2f); sm.v = v3(frand2() * 0.8f, 0.8f + frand() * 0.8f, frand2() * 0.8f) + v3(t.fwd.x, 0, t.fwd.z) * (t.vx * 0.15f);
                sm.life = 0; sm.max = 1.2f + frand() * 1.3f; sm.size = 0.5f + frand() * 0.3f;
                if (e.smoke.size() < 1500) e.smoke.push_back(sm);
            }
        } else e.smokeAcc[i] = 0;
    }
    for (size_t i = 0; i < e.smoke.size();) {
        Smoke& s = e.smoke[i]; s.life += dt; s.p += s.v * dt; s.v = s.v * expf(-dt * 1.5f); s.v.y += dt * 0.4f; s.size += dt * 1.4f;
        if (s.life > s.max) { s = e.smoke.back(); e.smoke.pop_back(); } else i++;
    }
}

static void fxDraw(const Effects& e) {
    for (auto& q : e.skids) quad(g_alpha, q.a, q.b, q.c, q.d, rgba(0.05f, 0.05f, 0.05f, q.alpha), 1, v3(0, 1, 0));
    V3 cam = v3(g_pc.cam[0], g_pc.cam[1], g_pc.cam[2]);
    for (auto& s : e.smoke) {
        V3 to = norm(cam - s.p); V3 rt = norm(cross(v3(0, 1, 0), to)); V3 up = cross(to, rt);
        float k = s.life / s.max; float a = (1 - k) * std::min(1.0f, s.life * 6) * 0.35f;
        V3 R = rt * s.size, U = up * s.size;
        quad(g_alpha, s.p - R - U, s.p + R - U, s.p + R + U, s.p - R + U, rgba(0.85f, 0.85f, 0.86f, a), 5, to);
    }
}
