// camera.h - chase / hood / top-down / orbit cameras. Reads the rig pose and the controller telemetry only.
#pragma once
#include "vehicle_rig.h"

struct CamParams {
    float mode = 0;               // 0 chase, 1 hood, 2 top-down, 3 orbit
    float distance = 6.6f, height = 2.3f, lookHeight = 1.0f;
    float fov = 62.0f, fovBoost = 14.0f;      // extra fov at top speed
    float yawFollow = 4.5f;       // 1/s how fast the camera swings behind the car
    float velocityFollow = 0.55f; // 0 = behind the nose, 1 = behind the travel direction (drifts stay in view)
    float posFollow = 12.0f;      // 1/s position smoothing
    float heightFollow = 6.0f;    // 1/s vertical smoothing
    float lookAhead = 0.08f;      // s of velocity to look ahead
    float speedPullback = 0.03f;  // extra distance per m/s
    float shake = 1.0f;           // impact shake
    float driftOffset = 0.6f;     // swing sideways to show the drift angle
    float hoodHeight = 1.12f, hoodForward = -0.95f;
    float topHeight = 38.0f;      // top-down height
    float topRotate = 0;          // top-down rotates with the car
    float orbitDist = 9.0f;
    float fog = 0.0016f;
};
static CamParams g_cam;
static const char* const CAM_MODES[] = { "CHASE", "HOOD", "TOP DOWN", "ORBIT" };
static void registerCamTweaks() {
    const char* P = "CAMERA";
    twChoice(P, "mode", &g_cam.mode, 4, CAM_MODES, "Camera mode (C cycles).");
    tw(P, "distance", &g_cam.distance, 2, 20, 0.1f, "Chase distance behind the car (m).");
    tw(P, "height", &g_cam.height, 0.3f, 10, 0.05f, "Chase height (m).");
    tw(P, "look height", &g_cam.lookHeight, -1, 4, 0.05f, "Aim point above the car (m).");
    tw(P, "fov", &g_cam.fov, 30, 110, 1, "Field of view (deg).");
    tw(P, "fov speed boost", &g_cam.fovBoost, 0, 40, 0.5f, "Extra field of view at top speed (deg).");
    tw(P, "yaw follow", &g_cam.yawFollow, 0.2f, 20, 0.1f, "How fast the camera swings behind (1/s).");
    tw(P, "velocity follow", &g_cam.velocityFollow, 0, 1, 0.02f, "0 = follow the nose, 1 = follow the travel direction.");
    tw(P, "pos follow", &g_cam.posFollow, 0.5f, 40, 0.25f, "Position smoothing (1/s).");
    tw(P, "height follow", &g_cam.heightFollow, 0.5f, 40, 0.25f, "Vertical smoothing (1/s).");
    tw(P, "look ahead", &g_cam.lookAhead, 0, 0.5f, 0.01f, "Aim ahead along the velocity (s).");
    tw(P, "speed pullback", &g_cam.speedPullback, 0, 0.15f, 0.005f, "Extra distance per m/s.");
    tw(P, "drift offset", &g_cam.driftOffset, 0, 3, 0.05f, "Swing sideways during slides to show the angle.");
    tw(P, "shake", &g_cam.shake, 0, 3, 0.05f, "Impact shake.");
    tw(P, "hood height", &g_cam.hoodHeight, 0.5f, 2.5f, 0.02f, "Hood camera height (m).");
    tw(P, "hood forward", &g_cam.hoodForward, -2, 2.5f, 0.05f, "Hood camera position along the car (m).");
    tw(P, "top height", &g_cam.topHeight, 8, 120, 1, "Top-down camera height (m).");
    twBool(P, "top rotate", &g_cam.topRotate, "Top-down view turns with the car.");
    tw(P, "orbit distance", &g_cam.orbitDist, 3, 40, 0.25f, "Orbit camera distance (m). Drag with the mouse.");
    tw(P, "fog", &g_cam.fog, 0, 0.01f, 0.0002f, "Distance haze.");
}

struct ChaseCam {
    V3 eye = { 0, 3, 8 }, at = { 0, 1, 0 }; float yaw = 0; float fovNow = 62;
    float orbitYaw = 0.6f, orbitPitch = 0.35f; float shakeT = 0; bool init = false;
};

static void camUpdate(ChaseCam& c, const VisualRig& r, const VehicleController& vc, const SphereBody& s, float dt) {
    const CamParams& P = g_cam; const CarTelemetry& t = vc.t;
    V3 carP = r.pos;
    float vh = sqrtf(s.v.x * s.v.x + s.v.z * s.v.z);
    float velYaw = vh > 2 ? atan2f(-s.v.x, -s.v.z) : vc.yaw;
    float w = P.velocityFollow * smooth01(2, 8, vh);
    if (t.reversing || t.vx < -1) w = 0;
    float targetYaw = vc.yaw + wrapPi(velYaw - vc.yaw) * w;
    if (!c.init) { c.yaw = targetYaw; c.init = true; c.eye = carP + v3(0, P.height, 0) - fwdOf(c.yaw) * P.distance; }
    c.yaw = wrapPi(c.yaw + wrapPi(targetYaw - c.yaw) * expo(P.yawFollow, dt));
    // impact shake
    float imp = len(s.lastImpulse) + s.landingSpeed * 0.3f; if (imp > 1.5f) c.shakeT = std::min(1.0f, c.shakeT + imp * 0.08f * P.shake);
    c.shakeT = std::max(0.0f, c.shakeT - dt * 2.5f);
    V3 shake = v3(frand2(), frand2(), frand2()) * (c.shakeT * c.shakeT * 0.25f);
    float spdK = clampf(vh / std::max(g_cp.topSpeed, 1.0f), 0, 1.2f);
    float fov = P.fov + P.fovBoost * spdK;
    int mode = (int)P.mode;
    if (mode == 0) {
        float dist = P.distance + vh * P.speedPullback;
        V3 side = rightOf(c.yaw) * (clampf(-t.beta, -1, 1) * P.driftOffset * (t.grounded ? 1.0f : 0.0f));
        V3 want = carP - fwdOf(c.yaw) * dist + v3(0, P.height, 0) + side;
        float gy = groundAt(want.x, want.z, want.y + 2) + 0.4f; if (want.y < gy) want.y = gy;
        V3 e = lerp3(c.eye, want, expo(P.posFollow, dt));
        e.y = lerpf(c.eye.y, want.y, expo(P.heightFollow, dt));
        // keep a sane distance even when the smoothing lags
        V3 d = e - carP; float dl = len(d); if (dl > dist * 1.6f) e = carP + d * (dist * 1.6f / dl);
        c.eye = e;
        c.at = carP + v3(0, P.lookHeight, 0) + s.v * P.lookAhead;
    } else if (mode == 1) {
        V3 f = norm(v3(-r.basis.z.x, -r.basis.z.y, -r.basis.z.z));
        c.eye = rigLocalToWorld(r, v3(0, P.hoodHeight, P.hoodForward));
        c.at = c.eye + f * 10.0f + v3(0, -0.3f, 0);
    } else if (mode == 2) {
        float yaw = P.topRotate > 0.5f ? vc.yaw : 0;
        c.eye = carP + v3(0, P.topHeight, 0) - fwdOf(yaw) * 0.01f;
        c.at = carP;
        fov = 50;
    } else {
        V3 dir = v3(cosf(c.orbitPitch) * sinf(c.orbitYaw), sinf(c.orbitPitch), cosf(c.orbitPitch) * cosf(c.orbitYaw));
        c.eye = carP + dir * P.orbitDist + v3(0, 0.8f, 0);
        c.at = carP + v3(0, 0.8f, 0);
    }
    c.fovNow = lerpf(c.fovNow, fov, expo(4, dt));
    V3 eye = c.eye + shake;
    g_pc = camLookAt(eye, c.at, c.fovNow, (float)SW / SH);
    V3 sun = norm(v3(0.45f, 0.8f, 0.35f));
    g_pc.sun[0] = sun.x; g_pc.sun[1] = sun.y; g_pc.sun[2] = sun.z; g_pc.sun[3] = 1;
    g_pc.fog[0] = P.fog;
    g_pc.sky[0] = g_clear[0]; g_pc.sky[1] = g_clear[1]; g_pc.sky[2] = g_clear[2];
}
