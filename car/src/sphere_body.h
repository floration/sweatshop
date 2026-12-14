// sphere_body.h - the ONLY physics body: a rolling sphere. It owns position, velocity, gravity, collisions,
// ground contact and its own (purely physical) spin. It knows nothing about cars: the vehicle controller pushes
// accelerations into it, and the visual rig only reads it.
#pragma once
#include "world.h"
#include "tweak.h"

struct SphereParams {
    float radius = 0.85f;        // m
    float gravity = 22.0f;       // m/s^2 (heavier than real: keeps the car planted and jumps snappy)
    float wallBounce = 0.15f;    // restitution against steep surfaces
    float wallFriction = 0.12f;  // fraction of sliding speed lost along a wall per hit
    float groundAngle = 50.0f;   // surfaces flatter than this (deg) count as ground
    float groundSnap = 0.35f;    // m: stay glued to the ground over small crests
    float maxSpeed = 120.0f;     // m/s safety clamp
};

struct SphereBody {
    V3 p = { 0, 0.85f, 0 }, v = { 0, 0, 0 };
    M3 spin = m3id();            // the ball's own rolling rotation (debug view only)
    bool grounded = false; V3 groundN = { 0, 1, 0 }; float airTime = 0;
    V3 lastImpulse = { 0, 0, 0 };  // velocity change from walls this step (for yaw kicks, shake, sound)
    float landingSpeed = 0;        // downward speed absorbed when it touched down this step
};

static SphereParams g_sp;
static void registerSphereTweaks() {
    const char* P = "SPHERE";
    tw(P, "radius", &g_sp.radius, 0.3f, 2.0f, 0.05f, "Physics ball radius (m). Bigger rolls over bumps, keeps walls further away.");
    tw(P, "gravity", &g_sp.gravity, 5, 50, 0.5f, "Gravity on the ball (m/s^2). Real is 9.8; more feels planted.");
    tw(P, "wall bounce", &g_sp.wallBounce, 0, 1, 0.05f, "Restitution when the ball hits a wall.");
    tw(P, "wall friction", &g_sp.wallFriction, 0, 1, 0.02f, "Speed lost sliding along a wall.");
    tw(P, "ground angle", &g_sp.groundAngle, 10, 80, 1, "Steepest slope (deg) that still counts as ground.");
    tw(P, "ground snap", &g_sp.groundSnap, 0, 1.5f, 0.05f, "Keeps the ball glued over small crests (m).");
    tw(P, "max speed", &g_sp.maxSpeed, 20, 200, 1, "Hard safety clamp on ball speed (m/s).");
}

static std::vector<Contact> g_contacts;
static void sphereStep(SphereBody& s, V3 accel, float dt) {
    const SphereParams& P = g_sp;
    bool wasGrounded = s.grounded;
    s.v += accel * dt;
    s.v.y -= P.gravity * dt;
    float sp = len(s.v); if (sp > P.maxSpeed) s.v = s.v * (P.maxSpeed / sp);
    s.p += s.v * dt;
    s.grounded = false; s.lastImpulse = v3(0, 0, 0); s.landingSpeed = 0;
    float cosG = cosf(P.groundAngle * DEG);
    V3 gn = v3(0, 0, 0);
    for (int iter = 0; iter < 3; iter++) {
        sphereContacts(s.p, P.radius, g_contacts);
        if (g_contacts.empty()) break;
        for (auto& c : g_contacts) {
            s.p += c.n * c.pen;
            float vn = dot(s.v, c.n);
            bool ground = c.n.y > cosG;
            if (ground) { gn += c.n; s.grounded = true; }
            if (vn < 0) {
                if (ground) { if (!wasGrounded) s.landingSpeed = std::max(s.landingSpeed, -vn); s.v -= c.n * vn; }
                else {
                    V3 before = s.v;
                    s.v -= c.n * (vn * (1 + P.wallBounce));
                    V3 vt = s.v - c.n * dot(s.v, c.n); s.v -= vt * P.wallFriction;
                    s.lastImpulse += s.v - before;
                }
            }
        }
    }
    // stay glued over small crests while driving (not when launched upward off a ramp lip)
    if (!s.grounded && wasGrounded && P.groundSnap > 0) {
        V3 n; float gy = groundAt(s.p.x, s.p.z, s.p.y, &n);
        float gap = s.p.y - P.radius - gy;
        if (gap > 0 && gap < P.groundSnap && n.y > cosG && dot(s.v, n) < 2.0f) {
            s.p.y -= gap; float vn = dot(s.v, n); if (vn > 0) s.v -= n * vn; s.grounded = true; gn = n;
        }
    }
    if (s.grounded) { s.groundN = norm(gn); s.airTime = 0; } else { s.airTime += dt; s.groundN = norm(lerp3(s.groundN, v3(0, 1, 0), expo(2, dt))); }
    // the ball's own roll: w = n x v / r (pure visual bookkeeping, independent from the car body)
    V3 w = cross(s.groundN, s.v) * (1.0f / P.radius); float wl = len(w);
    if (wl > 1e-5f) { s.spin = mulm(rotAxis(w * (1 / wl), wl * dt), s.spin); orthonormalize(s.spin); }
}
