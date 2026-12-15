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
struct Smoke { V3 p, v; float life, max, size, heat = 0, dark = 0; };
// a car part flying off after an explosion: c = centre, R = rotation, ctr = the part's centre in rig space
struct Debris { int part; V3 c, v, w, ctr; M3 R; float rad, life, burn; int shade; };
struct Effects {
    std::vector<SkidQuad> skids; size_t skidHead = 0;
    V3 last[4]; bool lastOn[4] = {};
    std::vector<Smoke> smoke; float smokeAcc[4] = {};
    std::vector<Debris> debris; float flash = 0;
};
static const size_t MAX_SKIDS = 6000;

static void fxClear(Effects& e) { e.skids.clear(); e.skidHead = 0; e.smoke.clear(); e.debris.clear(); for (bool& b : e.lastOn) b = false; }

static V3 randDir() { V3 d; do { d = v3(frand2(), frand2(), frand2()); } while (dot(d, d) > 1 || dot(d, d) < 0.01f); return norm(d); }

// the car blows up: fireball, black smoke, and the body, doors and wheels flying off
static void fxExplode(Effects& e, const VisualRig& r, V3 carV) {
    V3 c0 = r.pos + r.basis.y * 0.7f;
    V3 vel = v3(carV.x, std::max(carV.y, 0.0f), carV.z) * 0.35f;
    for (int i = 0; i < 90; i++) {           // fireball
        Smoke s; V3 d = randDir(); d.y = fabsf(d.y) * 0.8f + 0.2f;
        s.p = c0 + d * (frand() * 1.2f); s.v = d * (4 + frand() * 10) + vel; s.life = 0; s.max = 0.5f + frand() * 0.7f;
        s.size = 0.9f + frand() * 1.1f; s.heat = 1; s.dark = 0.6f; e.smoke.push_back(s);
    }
    for (int i = 0; i < 50; i++) {           // black smoke column
        Smoke s; V3 d = randDir();
        s.p = c0 + d * (frand() * 1.5f); s.v = v3(d.x * 2, 2.5f + frand() * 4, d.z * 2) + vel * 0.5f; s.life = 0; s.max = 2.5f + frand() * 2.0f;
        s.size = 1.2f + frand() * 1.0f; s.heat = 0.5f; s.dark = 1; e.smoke.push_back(s);
    }
    // parts: body (charred), doors, wheels
    auto add = [&](int part, V3 ctrLocal, float rad, int shade, float kick, float up) {
        Debris d; d.part = part; d.ctr = ctrLocal; d.R = r.basis; d.c = rigLocalToWorld(r, ctrLocal);
        V3 out = d.c - c0; out.y = 0; out = len(out) > 0.01f ? norm(out) : randDir();
        d.v = vel + out * (kick * (0.6f + frand() * 0.8f)) + v3(0, up * (0.7f + frand() * 0.6f), 0);
        d.w = randDir() * (2 + frand() * (kick > 3 ? 9.0f : 3.0f)); d.rad = rad; d.life = 0; d.burn = part == PART_BODY ? 4.0f : 0.0f; d.shade = shade;
        e.debris.push_back(d);
    };
    add(PART_BODY, (r.bbMin + r.bbMax) * 0.5f, 0.55f, 55, 1.5f, 9);
    add(PART_DOOR_FL, CAR_PARTS[PART_DOOR_FL].pivot + v3(-0.05f, 0.3f, 0.5f), 0.35f, 90, 7, 8);
    add(PART_DOOR_FR, CAR_PARTS[PART_DOOR_FR].pivot + v3(0.05f, 0.3f, 0.5f), 0.35f, 90, 7, 8);
    for (int i = 0; i < 4; i++) add(PART_WFL + i, CAR_PARTS[PART_WFL + i].pivot, r.wheelR, 200, 6, 10);
    if (e.debris.size() > 40) e.debris.erase(e.debris.begin(), e.debris.begin() + (e.debris.size() - 40));
    e.flash = 1;
}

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
        Smoke& s = e.smoke[i]; s.life += dt; s.p += s.v * dt; s.v = s.v * expf(-dt * (s.heat > 0.9f ? 3.5f : 1.5f)); s.v.y += dt * (0.4f + s.dark * 1.2f); s.size += dt * (1.4f + s.heat * 1.5f);
        if (s.life > s.max) { s = e.smoke.back(); e.smoke.pop_back(); } else i++;
    }
    // debris: tumble, fall, bounce, burn
    for (size_t i = 0; i < e.debris.size();) {
        Debris& d = e.debris[i]; d.life += dt;
        d.v.y -= g_sp.gravity * dt; d.c += d.v * dt;
        float wl = len(d.w); if (wl > 1e-4f) { d.R = mulm(rotAxis(d.w * (1 / wl), wl * dt), d.R); orthonormalize(d.R); }
        float gy = groundAt(d.c.x, d.c.z, d.c.y + 1.0f);
        if (d.c.y - d.rad < gy) {
            d.c.y = gy + d.rad;
            if (d.v.y < 0) d.v.y = -d.v.y * 0.3f;
            d.v.x *= expf(-dt * 4); d.v.z *= expf(-dt * 4); d.w = d.w * expf(-dt * 3);
            if (fabsf(d.v.y) < 0.6f) d.v.y = 0;
        }
        if (d.burn > d.life && frand() < dt * 30 && e.smoke.size() < 1500) {   // the shell keeps burning
            Smoke s; s.p = d.c + v3(frand2() * 0.6f, 0.3f, frand2() * 0.6f); s.v = v3(frand2() * 0.5f, 2 + frand() * 2, frand2() * 0.5f);
            s.life = 0; s.max = 0.8f + frand() * 1.2f; s.size = 0.5f + frand() * 0.4f; s.heat = frand() < 0.6f ? 1.0f : 0.3f; s.dark = 0.9f;
            e.smoke.push_back(s);
        }
        if (d.life > 9) { d = e.debris.back(); e.debris.pop_back(); } else i++;
    }
    e.flash = std::max(0.0f, e.flash - dt * 3.0f);
}

static void fxDraw(const Effects& e) {
    for (auto& q : e.skids) quad(g_alpha, q.a, q.b, q.c, q.d, rgba(0.05f, 0.05f, 0.05f, q.alpha), 1, v3(0, 1, 0));
    V3 cam = v3(g_pc.cam[0], g_pc.cam[1], g_pc.cam[2]);
    for (auto& s : e.smoke) {
        V3 to = norm(cam - s.p); V3 rt = norm(cross(v3(0, 1, 0), to)); V3 up = cross(to, rt);
        float k = s.life / s.max;
        float h = s.heat * clampf(1 - k * 1.8f, 0, 1);                       // fire burns out into smoke
        float a = (1 - k) * std::min(1.0f, s.life * 6) * (0.35f + 0.5f * h + 0.25f * s.dark);
        float g = lerpf(0.85f, 0.1f, s.dark);
        Col4 col = rgba(lerpf(g, 1.0f, h), lerpf(g, 0.3f + 0.4f * h * h, h), lerpf(g, 0.06f, h), a);
        V3 R = rt * s.size, U = up * s.size;
        quad(g_alpha, s.p - R - U, s.p + R - U, s.p + R + U, s.p - R + U, col, 5, to);
    }
    for (auto& d : e.debris) rigEmitPart(d.part, d.c + mulv(d.R, CAR_PARTS[d.part].pivot - d.ctr), d.R, d.shade);
}
