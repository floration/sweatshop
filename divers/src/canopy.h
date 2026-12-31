// canopy.h - the square parachute. A rigid body made of a light wing on lines over a heavy man, and nothing in here sets a speed or a turn rate: every
// one of the eight panels across the span meets the air where it is, with its own toggle and risers, and pushes. What comes out of that is how it flies.
//   size    real ones: 2.58 times as wide as deep. The same man under less cloth flies faster by the root of it, on shorter lines, under less wing
//           to swing around, so a small one snaps into a turn and a big one takes its time
//   trim    the lines hold the wing nose down by RIG degrees. It settles where the push of the air points straight at the man
//   toggles bend the back edge down: more lift, a lot more drag. One of them drags its side back and he turns. Both slow him, and pulled all the way
//           they trade speed for lift for a few seconds. After that the wing hangs back too far and stalls
//   front risers pull the nose of the wing down: less lift, a dive. One of them tips the wing over to its side as well. Let go and it swoops out by itself
//   rear risers pull the back half down in one piece: flatter and slower, turns without much of a dive, and stalls early
//   opening the slider holds the cloth together. It fills by the meters of air it goes through, not by the clock
// Sources for the numbers: USPA SIM 5-9 (2.5 to 1 glide, 4 to 8 s to recover, 5 to 6 s on the toggles until it stalls), Slegers and Costello 2003 (the
// panels, and how a brake turns a wing), the Sabre2's sizes, 3 to 4 s and 3 to 4 g for an opening.
#pragma once
#include "base.h"

static const int CAN_N = 9;
static const int CAN_SQFT[CAN_N] = { 260, 230, 210, 190, 170, 150, 135, 120, 97 };
static const char* const CAN_WORD[CAN_N] = { "A TANK. SLOW, SOFT AND FORGIVING", "BIG AND CALM", "CALM", "STEADY", "ALL AROUND", "LIVELY", "FAST, DIVES HARD", "VERY FAST, NEEDS ROOM", "A ROCKET. START EVERYTHING EARLY" };

struct CanIn { float tog[2], fr[2], rr[2]; };      // left and right, 0..1: toggles, front risers, rear risers

struct Canopy {
    static const int P = 8;
    // the shape
    float sq, S, span, chord, line, mass, lift0;
    // what moves
    vec3 pos, vel, f, s, u, w;      // f: where it flies, s: its right, u: along the lines, from him up to the wing. w: how it turns, rad/s
    CanIn at;                       // where his hands really are
    // the opening. bag: until the lines are stretched. fill: 0 the slider is up, 1 the wing is there. stow: how far the brakes are still set from packing
    float t, bag, fill, stow, meters, peak; bool flying;
    // to look at
    float load, alpha, bank, stall, air, inflated, sag; vec3 rel;      // sag: held all the way down the wing hangs back more and more, radians

    static constexpr float D = PI / 180, RHO = 1.10f, AR = 2.58f, SLOPE = 3.0f, ZERO = -5.5f * D, RIG = 9.8f * D, SNIVEL = 104, SLIDE = 27;
    void size(int sqft, float kg) { sq = (float)sqft; S = sq * 0.0929f; span = sqrtf(S * AR); chord = S / span; line = 0.62f * span; mass = kg; }
    float loading() const { return mass * 2.2046f / sq; }      // pounds to the square foot, what jumpers go by

    void throwOut(vec3 p, vec3 v, float yaw, vec3 wind) {
        pos = p; vel = v; w = V(0, 0, 0); memset(&at, 0, sizeof at); t = bag = fill = meters = peak = 0; stow = 1; flying = false; load = 1; alpha = bank = stall = air = sag = 0; inflated = 0;
        vec3 a = v - wind, h = V(sinf(yaw), 0, -cosf(yaw)); u = len(a) > 3 ? -norm(a) : V(0, 1, 0); u = norm(u + V(0, 0.25f, 0)); f = norm(h - u * dot(h, u)); s = cross(f, u); }
    void stand() { t = 9; bag = fill = 1; stow = 0; flying = true; inflated = 1; }      // the tests: already open

    void turnBy(vec3 r) { float a = len(r); if (a < 1e-8f) return; vec3 k = r * (1 / a); float c = cosf(a), n = sinf(a); auto T = [&](vec3 v) { return v * c + cross(k, v) * n + k * (dot(k, v) * (1 - c)); }; f = norm(T(f)); u = T(u); u = norm(u - f * dot(u, f)); s = cross(f, u); }
    float yaw() const { return atan2f(f.x, -f.z); }

    // one panel's lift and drag for its angle to the air and how far its back edge is down
    static void foil(float a, float brake, float sag, float& cl, float& cd, float& st) {
        const float top = (17.5f - 1.5f * brake) * D - tmax(sag, 0.0f); st = smooth(top, top + 9 * D, a);
        float c = SLOPE * (a - ZERO) + 0.52f * brake; c = tmax(c, -0.15f); const float sa = sinf(a), flat1 = 0.85f * sinf(2 * clampf(a, 0, PI / 2));
        cl = lerpf(c, flat1, st); cd = 0.094f + 0.050f * brake + 0.10f * brake * brake + c * c / (PI * AR * 0.82f) * (1 - st) + st * (0.16f + 1.15f * sa * sa);
        if (a < -6 * D) cd += 0.8f * (-6 * D - a); }

    void step(const CanIn& want, vec3 wind, float dt) { const int n = tmax(1, (int)ceilf(dt * 480 - 0.01f)); for (int i = 0; i < n; i++) sub(want, wind, dt / n); }
    void sub(const CanIn& want, vec3 wind, float dt) {
        const float g = 9.81f; t += dt; rel = vel - wind; air = len(rel);
        // his arms. Front risers are heavy: the faster the wing already goes, the less of them he can hold
        const float strong = clampf(1.25f - 0.018f * air, 0.5f, 1.0f);
        for (int k = 0; k < 2; k++) { at.tog[k] = approach(at.tog[k], want.tog[k], (want.tog[k] > at.tog[k] ? 2.2f : 3.2f) * dt); at.fr[k] = approach(at.fr[k], want.fr[k] * strong, 2.4f * dt); at.rr[k] = approach(at.rr[k], want.rr[k], 2.4f * dt); }
        { const float both = tmin(at.tog[0], at.tog[1]); sag = clampf(sag + (both > 0.88f ? 1.7f : -9.0f) * D * dt, -3.5f * D, 13 * D); }
        // ---- it comes out of the bag, then it fills
        float bluff = 0; vec3 F = V(0, -mass * g, 0), M = V(0, 0, 0); const float q0 = 0.5f * RHO * air * air;
        if (bag < 1) { bag = tmin(1.0f, bag + dt * lerpf(0.75f, 1.15f, smooth(15, 50, air))); bluff = 0.62f + 0.4f * smooth(0.2f, 0.5f, bag); }
        else if (fill < 1) {
            meters += air * dt; const float k = powf(S / 15.8f, 0.25f), a = SNIVEL * k, b = SLIDE * k; float need = air > 58 ? 0.55f : 1.0f;      // too fast and the slider can't hold it: it slams open
            fill = meters < a * need ? 0.55f * meters / (a * need) : 0.55f + 0.45f * (meters - a * need) / b; if (air < 9) fill += 0.9f * dt; fill = tmin(fill, 1.0f); }
        const float wing = smooth(0.60f, 1.0f, fill); if (bag >= 1) { const float area = lerpf(0.055f, 0.120f, smooth(0, 0.55f, fill)) * sqrtf(15.8f / S) + 0.62f * smooth(0.55f, 0.95f, fill); bluff = S * area * (1 - wing); }
        inflated = fill; if (fill >= 1) { flying = true; stow = tmax(0.0f, stow - dt / 1.1f); }
        const float R = lerpf(0.55f, 1.0f, bag) * line, puff = 9.0f * powf(S / 15.8f, 1.5f), hang = (3.4f + 0.09f * S + puff * wing) * R * R + 9, Iy = (3.4f + puff) * (span * span / 12 + 0.25f) * 1.5f + 6;      // the cloth, the air in it and the air that has to go along
        if (bluff > 0 && air > 0.1f) { vec3 d = rel * (-0.5f * RHO * bluff * air); F += d; M += cross(u * R, d); }
        { vec3 d = rel * (-0.5f * RHO * 0.42f * air); F += d; }      // the air on him
        // ---- the panels
        float lost = 0, amean = 0; if (wing > 0) for (int i = 0; i < P; i++) {
            const float x = (i + 0.5f) / P * 2 - 1, gam = x * span * 0.5f / line * 0.80f, outer = smooth(0.0f, 0.55f, fabsf(x)); const int k = x > 0; const float hand = clampf(0.5f + 1.6f * x, 0, 1);      // hand: how much of it hangs on the right
            const float tog = tmax(lerpf(at.tog[0], at.tog[1], hand), 0.42f * stow) * lerpf(0.55f, 1.10f, outer), fr = lerpf(at.fr[0], at.fr[1], hand), rr = lerpf(at.rr[0], at.rr[1], hand); (void)k;
            const float tip = 0.34f * (at.fr[1] - at.fr[0]) + 0.125f * (at.rr[1] - at.rr[0]) + 0.15f * (at.tog[1] - at.tog[0]);      // the shorter side's lines tip the whole wing over
            const float rig = RIG + 6.0f * D * fr - 5.5f * D * rr, ga = gam + tip; vec3 n = u * cosf(ga) + s * sinf(ga), at1 = u * (line * cosf(gam) + 0.12f) + s * (line * sinf(gam)), c = f * cosf(rig) - n * sinf(rig), up = n * cosf(rig) + f * sinf(rig);
            vec3 v = rel + cross(w, at1), sd = cross(c, up); v = v - sd * dot(v, sd); const float vv = len(v); if (vv < 0.2f) continue; const float a = atan2f(-dot(v, up), dot(v, c)); float cl, cd, st; foil(a, tog, sag, cl, cd, st); cd += 0.050f * rr; cl *= 1 - 0.12f * x * x;
            vec3 dv = v * (1 / vv), lv = norm(cross(sd, dv)); if (dot(lv, up) < 0 && fabsf(a) < PI / 2) lv = -lv; const float qs = 0.5f * RHO * vv * vv * S / P * wing; vec3 e = lv * (cl * qs) - dv * (cd * qs); F += e; M += cross(at1, e); lost += st / P; amean += a / P; }
        alpha = amean; stall = lost;
        if (wing > 0) {   // the ends of the wing stand upright and keep it from sliding sideways, and turning around itself costs the air something
            vec3 vc = rel + cross(w, u * line); const float side = dot(vc, s), q = 0.5f * RHO * tmax(len(vc), 2.0f) * wing; vec3 y = s * (-q * S * 0.75f * side); F += y; M += cross(u * line * 0.96f, y);
            const float yr = -dot(w, u); M += u * (-q * S * span * 0.070f * dot(rel, s)); M += u * (q * S * span * span * 0.022f * yr);
            M += s * (-q * S * chord * chord * 0.55f * dot(w, s)); M += f * (-q * S * span * line * 0.030f * dot(w, f)); }
        if (wing < 1) { M = M - w * (hang * 3.2f * (1 - wing)); }
        // ---- he and it move
        vec3 dw = f * (dot(M, f) / hang) + s * (dot(M, s) / hang) + u * (dot(M, u) / Iy); w += dw * dt; const float wm = len(w); if (wm > 9) w = w * (9 / wm);
        vel += F * (dt / mass); pos += vel * dt; turnBy(w * dt);
        load = len(F + V(0, mass * g, 0)) / (mass * g); if (fill < 1) peak = tmax(peak, load); bank = atan2f(s.y * -1, tmax(u.y, 0.01f)); (void)q0; }
};
