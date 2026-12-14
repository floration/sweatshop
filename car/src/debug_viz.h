// debug_viz.h - debug views: velocity / heading arrows and the slip angle arc, axle force arrows, the physics
// sphere as a rolling wireframe, a driven-path trail, and the telemetry panel with a slip/steer graph.
#pragma once
#include "effects.h"
#include "ui.h"

struct DebugParams { float vectors = 1, forces = 1, sphere = 0, trail = 0, panel = 1, ghost = 0.35f, scale = 1.0f, hideCar = 0; };
static DebugParams g_dbg;
static void registerDebugTweaks() {
    const char* P = "DEBUG";
    twBool(P, "vectors (F2)", &g_dbg.vectors, "Velocity (green), heading (blue), slip angle arc (yellow), steer (cyan).");
    twBool(P, "axle forces", &g_dbg.forces, "Lateral force per axle: white = gripping, red = past the peak.");
    twBool(P, "sphere (F3)", &g_dbg.sphere, "Show the physics ball rolling under a see-through car.");
    tw(P, "ghost alpha", &g_dbg.ghost, 0, 1, 0.05f, "Car opacity while the sphere view is on.");
    twBool(P, "hide car", &g_dbg.hideCar, "Hide the visual car completely (sphere only).");
    twBool(P, "trail (F4)", &g_dbg.trail, "Path of the ball: white grip, orange drift, blue understeer, red oversteer.");
    twBool(P, "telemetry (F6)", &g_dbg.panel, "Telemetry panel with the slip / steer graph.");
    tw(P, "vector scale", &g_dbg.scale, 0.2f, 3, 0.05f, "Length of the debug arrows.");
}

struct TrailPt { V3 p; int state; };
struct DebugState {
    std::vector<TrailPt> trail; float trailAcc = 0;
    float hist[3][240] = {}; int histN = 0, histHead = 0; float histAcc = 0;   // beta, steer, yaw rate
};

static int carState(const CarTelemetry& t) {
    if (!t.grounded) return 4; if (t.drifting) return 1; if (t.understeer) return 2; if (t.oversteer) return 3; return 0;
}
static const char* const STATE_NAMES[] = { "GRIP", "DRIFT", "UNDERSTEER", "OVERSTEER", "AIRBORNE" };
static const Col4 STATE_COLS[] = { { 0.9f, 0.95f, 1.0f, 1 }, { 1.0f, 0.6f, 0.15f, 1 }, { 0.3f, 0.6f, 1.0f, 1 }, { 1.0f, 0.25f, 0.25f, 1 }, { 0.7f, 0.7f, 0.7f, 1 } };

static void dbgUpdate(DebugState& d, const SphereBody& s, const VehicleController& vc, float dt) {
    d.trailAcc += dt;
    if (d.trailAcc > 0.04f) { d.trailAcc = 0; d.trail.push_back({ s.p - v3(0, g_sp.radius - 0.05f, 0), carState(vc.t) }); if (d.trail.size() > 900) d.trail.erase(d.trail.begin(), d.trail.begin() + 100); }
    d.histAcc += dt;
    if (d.histAcc > 1.0f / 40) {
        d.histAcc = 0; d.hist[0][d.histHead] = vc.t.beta; d.hist[1][d.histHead] = vc.t.steerAngle; d.hist[2][d.histHead] = vc.t.yawRate;
        d.histHead = (d.histHead + 1) % 240; d.histN = std::min(d.histN + 1, 240);
    }
}

static void dbgDraw3D(const DebugState& d, const SphereBody& s, const VehicleController& vc, const VisualRig& r) {
    const CarTelemetry& t = vc.t; std::vector<WV>& O = g_overlay; float k = g_dbg.scale;
    V3 base = v3(r.pos.x, r.pos.y + 1.55f, r.pos.z);   // just above the roof so the chase camera sees it
    V3 fwdF = fwdOf(vc.yaw), leftF = v3(-rightOf(vc.yaw).x, 0, -rightOf(vc.yaw).z);
    if (g_dbg.trail > 0.5f) for (size_t i = 1; i < d.trail.size(); i++) {
        if (len(d.trail[i].p - d.trail[i - 1].p) > 5) continue;
        Col4 c = STATE_COLS[d.trail[i].state]; c.a = 0.85f; line3(O, d.trail[i - 1].p, d.trail[i].p, 0.09f, c);
    }
    if (g_dbg.vectors > 0.5f) {
        arrow3(O, base, base + fwdF * (3.6f * k), 0.09f * k, rgba(0.3f, 0.55f, 1.0f, 0.95f));
        V3 vh = v3(s.v.x, 0, s.v.z); float sp = len(vh);
        if (sp > 0.5f) arrow3(O, base, base + norm(vh) * ((1.0f + std::min(sp, 60.0f) * 0.09f) * k), 0.09f * k, rgba(0.3f, 1.0f, 0.4f, 0.95f));
        // slip angle arc from the heading to the velocity
        if (sp > 1.0f) {
            float b = t.beta; int n = std::max(2, (int)(fabsf(b) / DEG / 3)); float R = 2.2f * k;
            float yaw0 = vc.yaw;
            for (int i = 0; i < n; i++) {
                float a0 = yaw0 + b * i / n, a1 = yaw0 + b * (i + 1) / n;
                line3(O, base + fwdOf(a0) * R, base + fwdOf(a1) * R, 0.07f * k, rgba(1.0f, 0.85f, 0.2f, 0.95f));
            }
        }
        // front wheel direction
        V3 fa = base + fwdF * 1.22f;
        line3(O, fa, fa + fwdOf(vc.yaw + t.steerAngle) * (1.6f * k), 0.07f * k, rgba(0.3f, 0.95f, 1.0f, 0.95f));
    }
    if (g_dbg.forces > 0.5f && t.grounded) {
        float pkF = g_cp.frontPeakSlip * DEG, pkR = g_cp.rearPeakSlip * DEG;
        V3 fa = base + fwdF * 1.22f - v3(0, 0.2f, 0), ra = base - fwdF * 1.22f - v3(0, 0.2f, 0);
        auto col = [&](float alpha, float pk) { float o = clampf((fabsf(alpha) / pk - 1) * 2, 0, 1); return rgba(1, 1 - o * 0.75f, 1 - o * 0.8f, 0.95f); };
        arrow3(O, fa, fa + leftF * (t.fyF * 0.22f * k), 0.08f * k, col(t.alphaF, pkF));
        arrow3(O, ra, ra + leftF * (t.fyR * 0.22f * k), 0.08f * k, col(t.alphaR, pkR));
    }
    if (g_dbg.sphere > 0.5f) {
        float R = g_sp.radius; int seg = 40;
        V3 ax[3] = { s.spin.x, s.spin.y, s.spin.z };
        Col4 cs[3] = { rgba(1, 0.35f, 0.3f, 0.95f), rgba(0.35f, 1, 0.4f, 0.95f), rgba(0.4f, 0.6f, 1, 0.95f) };
        for (int c = 0; c < 3; c++) {
            V3 u = ax[(c + 1) % 3], v = ax[(c + 2) % 3];
            for (int i = 0; i < seg; i++) {
                float a0 = i * 2 * PI / seg, a1 = (i + 1) * 2 * PI / seg;
                line3(O, s.p + (u * cosf(a0) + v * sinf(a0)) * R, s.p + (u * cosf(a1) + v * sinf(a1)) * R, 0.035f, cs[c]);
            }
        }
        // a stripe so the roll reads even edge-on
        line3(O, s.p, s.p + s.spin.y * R, 0.05f, rgba(1, 1, 1, 0.9f));
        V3 gp = s.p - s.groundN * R; line3(O, gp, gp + s.groundN * 0.6f, 0.04f, rgba(1, 1, 0, 0.9f));
    }
}

static void uiBar(float x, float y, float w, float h, float v, Col4 c) {   // v in 0..1
    uiRect(x, y, w, h, rgba(0, 0, 0, 0.5f)); uiRect(x, y, w * clampf(v, 0, 1), h, c);
}
static void uiBarC(float x, float y, float w, float h, float v, Col4 c) {  // v in -1..1, centred
    uiRect(x, y, w, h, rgba(0, 0, 0, 0.5f)); uiRect(x + w * 0.5f, y - 1, 1, h + 2, rgba(1, 1, 1, 0.5f));
    v = clampf(v, -1, 1); float m = w * 0.5f * fabsf(v); uiRect(v >= 0 ? x + w * 0.5f : x + w * 0.5f - m, y, m, h, c);
}

static void dbgPanel(const DebugState& d, const VehicleController& vc, const SphereBody& s) {
    const CarTelemetry& t = vc.t;
    float W = 200, x = UIW - W - 6, y = 6, H = 196;
    uiFrame(x, y, W, H, C_PANEL, rgba(1, 1, 1, 0.15f));
    float tx = x + 6, ty = y + 5, lh = TXT_LH;
    int st = carState(t);
    uiText(tx, ty, "TELEMETRY", C_DIM); uiTextR(x + W - 6, ty, STATE_COLS[st], STATE_NAMES[st]); ty += lh + 2;
    uiTextf(tx, ty, C_WHITE, "SPEED %5.1f KM/H", t.speed * 3.6f); uiTextf(tx + 112, ty, C_WHITE, "YAW %+5.0f", t.yawRate / DEG); ty += lh;
    uiTextf(tx, ty, C_YEL, "SLIP %+6.1f", t.beta / DEG); uiTextf(tx + 112, ty, C_CYAN, "STEER %+5.1f", t.steerAngle / DEG); ty += lh;
    uiTextf(tx, ty, C_WHITE, "FRONT A %+5.1f", t.alphaF / DEG); uiTextf(tx + 112, ty, C_WHITE, "REAR A %+5.1f", t.alphaR / DEG); ty += lh + 1;
    uiText(tx, ty, "FRONT", C_DIM); uiBar(tx + 44, ty + 1, 140, 7, fabsf(t.fyF) / std::max(t.capF, 0.01f), fabsf(t.alphaF) > g_cp.frontPeakSlip * DEG ? C_RED : C_GRN); ty += lh;
    uiText(tx, ty, "REAR", C_DIM); uiBar(tx + 44, ty + 1, 140, 7, fabsf(t.fyR) / std::max(t.capR, 0.01f), fabsf(t.alphaR) > g_cp.rearPeakSlip * DEG ? C_RED : C_GRN); ty += lh;
    uiText(tx, ty, "THR", C_DIM); uiBar(tx + 30, ty + 1, 50, 7, t.throttle, C_GRN); uiText(tx + 96, ty, "BRK", C_DIM); uiBar(tx + 124, ty + 1, 60, 7, t.brake, C_RED); ty += lh;
    uiText(tx, ty, "SPIN", C_DIM); uiBar(tx + 30, ty + 1, 50, 7, t.wheelspin, C_ORG); uiText(tx + 96, ty, "HB", C_DIM); uiBar(tx + 124, ty + 1, 60, 7, t.handbrake, C_YEL); ty += lh + 1;
    char flags[96] = ""; if (t.countersteer) strcat(flags, "COUNTERSTEER  "); if (t.reversing) strcat(flags, "REVERSE  "); if (!s.grounded) strcat(flags, "AIR");
    uiText(tx, ty, flags[0] ? flags : "-", flags[0] ? C_YEL : C_DIM); ty += lh + 2;
    // graph: slip (yellow) and steer (cyan) over the last 6 seconds; matching signs = countersteer
    float gx = tx, gy = ty, gw = W - 12, gh = H - (ty - y) - 6;
    uiRect(gx, gy, gw, gh, rgba(0, 0, 0, 0.45f)); uiRect(gx, gy + gh * 0.5f, gw, 1, rgba(1, 1, 1, 0.25f));
    Col4 cc[2] = { C_YEL, C_CYAN }; float sc[2] = { 1.0f / (60 * DEG), 1.0f / (40 * DEG) };
    for (int k = 0; k < 2; k++) {
        float px = -1, py = 0;
        for (int i = 0; i < d.histN; i++) {
            int idx = (d.histHead - d.histN + i + 240) % 240;
            float xx = gx + gw * (i + 240 - d.histN) / 239.0f, yy = gy + gh * 0.5f - clampf(d.hist[k][idx] * sc[k], -1, 1) * (gh * 0.5f - 1);
            if (px >= 0) uiLine(px, py, xx, yy, cc[k]);
            px = xx; py = yy;
        }
    }
    uiText(gx + 3, gy + 3, "SLIP", C_YEL); uiText(gx + 32, gy + 3, "STEER", C_CYAN);
}
