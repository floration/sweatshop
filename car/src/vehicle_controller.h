// vehicle_controller.h - custom car handling layered on the sphere.
//
// The sphere carries the momentum. This controller keeps its own HEADING (yaw) and YAW RATE, independent from the
// direction the sphere is travelling, and each step turns driver input into accelerations on the sphere and
// torque on the heading using a single-track ("bicycle") model with one front and one rear axle:
//   - slip angle of each axle from the sphere velocity seen in the car frame + yaw rate
//   - a tyre curve per axle: grip rises to a peak slip angle, then falls off to a sliding level
//     (rear past its peak = oversteer / drift, front past its peak = understeer / pushing)
//   - friction circle: drive force eats rear lateral grip (power oversteer), braking eats grip on both axles
//   - load transfer: braking moves grip to the front (lift-off / brake oversteer), throttle to the rear
//   - handbrake kills rear lateral grip and slows the rear wheels
//   - drift helpers: drift grip while sliding, momentum keeping, countersteer assist, spin guard
// No wheel colliders: the axles are just two points along the heading.
#pragma once
#include "sphere_body.h"

struct CarParams {
    // power / brakes
    float engineAccel = 10.5f;    // m/s^2 drive at standstill
    float topSpeed = 55.0f;       // m/s where drive fades to nothing
    float reverseAccel = 7.0f, reverseSpeed = 13.0f;
    float brakeDecel = 24.0f;     // m/s^2 at full brake
    float brakeBias = 0.7f;       // share of braking on the front axle
    float engineBrake = 1.6f;     // m/s^2 coasting decel
    float rollResist = 0.25f;     // m/s^2
    float aeroDrag = 0.0012f;     // 1/m  (decel = drag * v^2)
    // tyres
    float frontGrip = 1.25f;      // friction coefficient front
    float rearGrip = 1.2f;        // friction coefficient rear
    float frontPeakSlip = 8.0f;   // deg: slip angle where the front tyres peak
    float rearPeakSlip = 9.0f;    // deg
    float frontSlide = 0.85f;     // grip left once the front is past its peak (understeer when low)
    float rearSlide = 0.72f;      // grip left once the rear is past its peak (snappy oversteer when low)
    float slideFalloff = 1.2f;    // how fast grip drops past the peak
    float tractionLimit = 1.55f;  // how much drive the rear can put down before wheelspin (x rear grip)
    float powerOversteer = 0.85f; // how much drive force eats rear lateral grip (friction circle)
    float loadTransfer = 0.22f;   // CG height / wheelbase: braking loads the front, throttle the rear
    float weightFront = 0.52f;    // static weight on the front axle
    float yawInertia = 1.45f;     // m^2 (k^2): bigger = lazier rotation
    float yawDamping = 0.6f;      // 1/s
    // drifting
    float driftGrip = 0.8f;       // rear lateral grip multiplier while drifting
    float driftEnter = 11.0f;     // deg body slip to count as drifting
    float driftExit = 5.0f;       // deg body slip to leave the drift
    float driftMomentum = 0.55f;  // 0..1: how much speed a slide keeps instead of scrubbing
    float driftPower = 0.25f;     // extra push along the velocity while drifting on throttle (m/s^2 per deg/10)
    float countersteerAssist = 0.25f; // auto steer into the slide (0 = none, 1 = full)
    float spinGuard = 1.0f;       // pulls the car back when body slip passes the max drift angle
    float maxDriftAngle = 65.0f;  // deg
    float handbrakeGrip = 0.32f;  // rear lateral grip multiplier on the handbrake
    float handbrakeDecel = 5.0f;  // m/s^2 the handbrake pulls on the rear
    // steering
    float maxSteer = 34.0f;       // deg at standstill
    float steerSensitivity = 1.0f;// scales lock and input speed
    float steerSpeed = 5.0f;      // 1/s: keyboard input ramp
    float steerReturn = 7.0f;     // 1/s: back to centre when released
    float steerFalloff = 0.045f;  // less lock at speed: lock / (1 + v * falloff)
    float counterLock = 1.0f;     // 0..1: steering into a slide ignores the speed falloff
    float lowSpeedBlend = 4.0f;   // m/s below which rotation follows plain geometry
    // air
    float airControl = 2.0f;      // rad/s^2 yaw from steering in the air
    float airYawDamp = 0.6f;      // 1/s
    float wallYawKick = 0.18f;    // yaw from hitting walls
    // geometry (from the model)
    float wheelbase = 2.436f;
};

struct CarInput { float throttle, brake, steer, handbrake; bool analogSteer; };

struct CarTelemetry {
    float vx, vy, speed;          // m/s in the car frame (x forward, y left)
    float beta;                   // body slip angle (rad): velocity direction vs heading
    float alphaF, alphaR;         // axle slip angles (rad)
    float steerAngle;             // front wheel angle (rad), +left
    float yawRate;                // rad/s, +left
    float ax, ay;                 // m/s^2 in the car frame (x forward, y left)
    float fyF, fyR, capF, capR;   // lateral force per unit mass and its limit, per axle
    float throttle, brake, handbrake;
    float wheelspin;              // 0..1
    float frontWheelSpeed, rearWheelSpeed;   // tread speed, m/s
    bool grounded, drifting, understeer, oversteer, countersteer, reversing;
    V3 fwd, left, up;
};

struct VehicleController {
    float yaw = 0, yawRate = 0;
    float steerInput = 0;         // -1..1 after ramping (+ = left)
    bool drifting = false, reverseGear = false;
    float axPrev = 0;
    CarTelemetry t = {};
};

static CarParams g_cp;
static void registerCarTweaks() {
    const char* P = "POWER";
    tw(P, "acceleration", &g_cp.engineAccel, 2, 40, 0.5f, "Drive acceleration from standstill (m/s^2).");
    tw(P, "top speed", &g_cp.topSpeed, 10, 110, 1, "Speed where drive fades out (m/s). 58 = ~209 km/h.");
    tw(P, "braking", &g_cp.brakeDecel, 2, 60, 0.5f, "Full brake deceleration (m/s^2).");
    tw(P, "brake bias", &g_cp.brakeBias, 0, 1, 0.02f, "Share of braking on the front axle. Low = brakes swing the rear.");
    tw(P, "engine brake", &g_cp.engineBrake, 0, 10, 0.1f, "Coasting deceleration (m/s^2).");
    tw(P, "rolling resist", &g_cp.rollResist, 0, 3, 0.05f, "Constant rolling drag (m/s^2).");
    tw(P, "aero drag", &g_cp.aeroDrag, 0, 0.01f, 0.0002f, "Air drag: decel = drag * speed^2.");
    tw(P, "reverse accel", &g_cp.reverseAccel, 1, 20, 0.5f, "Reverse acceleration (m/s^2).");
    tw(P, "reverse speed", &g_cp.reverseSpeed, 2, 30, 0.5f, "Reverse top speed (m/s).");
    tw(P, "traction limit", &g_cp.tractionLimit, 0.3f, 4, 0.05f, "Drive the rear tyres can take before wheelspin (x rear grip).");
    P = "GRIP";
    tw(P, "front grip", &g_cp.frontGrip, 0.2f, 3, 0.02f, "Front tyre friction. Lower than rear = understeer.");
    tw(P, "rear grip", &g_cp.rearGrip, 0.2f, 3, 0.02f, "Rear tyre friction. Lower than front = oversteer.");
    tw(P, "front peak slip", &g_cp.frontPeakSlip, 1, 30, 0.5f, "Front slip angle (deg) at peak grip. Small = sharp turn-in.");
    tw(P, "rear peak slip", &g_cp.rearPeakSlip, 1, 30, 0.5f, "Rear slip angle (deg) at peak grip.");
    tw(P, "front slide grip", &g_cp.frontSlide, 0.1f, 1.2f, 0.02f, "Front grip once past the peak. Low = ploughs on (understeer).");
    tw(P, "rear slide grip", &g_cp.rearSlide, 0.1f, 1.2f, 0.02f, "Rear grip once past the peak. Low = snaps into oversteer.");
    tw(P, "slide falloff", &g_cp.slideFalloff, 0.1f, 8, 0.1f, "How quickly grip drops after the peak slip.");
    tw(P, "power oversteer", &g_cp.powerOversteer, 0, 2, 0.05f, "How much throttle eats rear side grip (friction circle).");
    tw(P, "load transfer", &g_cp.loadTransfer, 0, 0.8f, 0.01f, "Braking shifts grip forward, throttle shifts it back.");
    tw(P, "weight front", &g_cp.weightFront, 0.3f, 0.7f, 0.01f, "Static weight on the front axle.");
    tw(P, "yaw inertia", &g_cp.yawInertia, 0.3f, 5, 0.05f, "Rotational inertia (m^2). Big = lazy, small = twitchy.");
    tw(P, "yaw damping", &g_cp.yawDamping, 0, 5, 0.05f, "Extra damping on rotation (1/s).");
    P = "DRIFT";
    tw(P, "drift grip", &g_cp.driftGrip, 0.2f, 1.5f, 0.02f, "Rear side grip multiplier while drifting. Low = long easy slides.");
    tw(P, "drift enter", &g_cp.driftEnter, 2, 40, 0.5f, "Body slip angle (deg) that starts a drift.");
    tw(P, "drift exit", &g_cp.driftExit, 1, 30, 0.5f, "Body slip angle (deg) that ends a drift.");
    tw(P, "drift momentum", &g_cp.driftMomentum, 0, 1, 0.02f, "How much speed a slide keeps instead of scrubbing it off.");
    tw(P, "drift power", &g_cp.driftPower, 0, 2, 0.05f, "Throttle push along the travel direction while sliding.");
    tw(P, "countersteer assist", &g_cp.countersteerAssist, 0, 1, 0.02f, "Front wheels auto-steer into the slide.");
    tw(P, "spin guard", &g_cp.spinGuard, 0, 4, 0.05f, "Pulls the nose back past the max drift angle. 0 = free spins.");
    tw(P, "max drift angle", &g_cp.maxDriftAngle, 20, 120, 1, "Body slip angle (deg) where the spin guard starts.");
    tw(P, "handbrake grip", &g_cp.handbrakeGrip, 0, 1, 0.02f, "Rear side grip left on the handbrake.");
    tw(P, "handbrake decel", &g_cp.handbrakeDecel, 0, 20, 0.25f, "How hard the handbrake slows the car (m/s^2).");
    P = "STEERING";
    tw(P, "max steer", &g_cp.maxSteer, 5, 60, 0.5f, "Front wheel lock at standstill (deg).");
    tw(P, "sensitivity", &g_cp.steerSensitivity, 0.2f, 3, 0.05f, "Scales steering lock and input speed.");
    tw(P, "steer speed", &g_cp.steerSpeed, 0.5f, 20, 0.25f, "Keyboard steering ramp (1/s).");
    tw(P, "steer return", &g_cp.steerReturn, 0.5f, 25, 0.25f, "Self-centering speed on release (1/s).");
    tw(P, "speed falloff", &g_cp.steerFalloff, 0, 0.1f, 0.001f, "Less lock at speed: lock / (1 + speed * falloff).");
    tw(P, "counter lock", &g_cp.counterLock, 0, 1, 0.05f, "Steering into a slide gets full lock at any speed.");
    tw(P, "low speed blend", &g_cp.lowSpeedBlend, 0, 10, 0.25f, "Below this speed (m/s) turning follows simple geometry.");
    tw(P, "air control", &g_cp.airControl, 0, 10, 0.1f, "Yaw from steering while airborne.");
    tw(P, "air yaw damp", &g_cp.airYawDamp, 0, 5, 0.05f, "Rotation damping in the air.");
    tw(P, "wall yaw kick", &g_cp.wallYawKick, 0, 1, 0.01f, "How much wall hits spin the car.");
}

// tyre curve: normalised slip x = alpha / peak. Rises to 1 at the peak, then decays toward the slide level.
static float tyreCurve(float x, float slide, float falloff) {
    float ax = fabsf(x), f;
    if (ax <= 1) f = ax * (2 - ax);                                    // smooth rise, flat at the peak
    else f = slide + (1 - slide) * expf(-(ax - 1) * falloff);
    return f * sgn(x);
}

static void controllerStep(VehicleController& c, SphereBody& s, const CarInput& in, float dt) {
    const CarParams& P = g_cp;
    CarTelemetry& t = c.t;
    const float g = 9.81f;
    V3 up = s.grounded ? s.groundN : v3(0, 1, 0);
    V3 fwdFlat = fwdOf(c.yaw);
    V3 fwd = norm(fwdFlat - up * dot(fwdFlat, up));
    V3 left = cross(up, fwd);
    float vx = dot(s.v, fwd), vy = dot(s.v, left);
    float speed = sqrtf(vx * vx + vy * vy);

    // ---- steering input (ramped for keys, direct for sticks)
    float target = clampf(in.steer, -1, 1);
    if (in.analogSteer) c.steerInput = target;
    else {
        float rate = (fabsf(target) < 0.01f || target * c.steerInput < 0 ? P.steerReturn : P.steerSpeed) * P.steerSensitivity;
        c.steerInput = moveTo(c.steerInput, target, rate * dt);
    }
    float beta = speed > 1.0f ? atan2f(vy, fabsf(vx)) : 0;   // + = velocity points left of the nose
    float lock = P.maxSteer * DEG * P.steerSensitivity;
    float lockAtSpeed = lock / (1 + fabsf(vx) * P.steerFalloff);
    float steerDir = c.steerInput;
    float intoSlide = steerDir * beta > 0 ? smooth01(5 * DEG, 15 * DEG, fabsf(beta)) : 0;   // steering toward where the car is going
    float lim = lerpf(lockAtSpeed, lock, P.counterLock * intoSlide);
    float delta = steerDir * lim;
    // countersteer assist: aim the front wheels toward the travel direction while sliding
    if (s.grounded && vx > 2 && P.countersteerAssist > 0) delta += clampf(beta, -lock, lock) * P.countersteerAssist * smooth01(3 * DEG, 12 * DEG, fabsf(beta));
    delta = clampf(delta, -lock * 1.1f, lock * 1.1f);

    // ---- longitudinal demand
    bool reversing = false;
    float drive = 0, brakeF = 0, brakeR = 0;
    float throttle = clampf(in.throttle, 0, 1), brake = clampf(in.brake, 0, 1);
    // brake held from (near) standstill = reverse gear; it stays engaged while the brake is held
    if (brake < 0.05f || throttle > 0.05f) c.reverseGear = false;
    else if (speed < 1.0f) c.reverseGear = true;
    if (c.reverseGear) {
        reversing = true;
        float rv = std::max(0.0f, -vx);
        drive = -brake * P.reverseAccel * clampf(1 - rv / P.reverseSpeed, 0, 1);
        brake = 0;
    } else if (vx < -0.5f && throttle > 0.05f) {                        // throttle while rolling back = brake
        brake = throttle; throttle = 0;
    }
    if (!reversing) drive = throttle * P.engineAccel * clampf(1 - (vx / P.topSpeed) * (vx / P.topSpeed), 0, 1);
    float brakeTotal = brake * P.brakeDecel;
    brakeF = brakeTotal * P.brakeBias; brakeR = brakeTotal * (1 - P.brakeBias);

    // ---- loads (per unit mass) with longitudinal load transfer
    float L = P.wheelbase, a = L * (1 - P.weightFront), b = L * P.weightFront;
    float Nf = g * P.weightFront - c.axPrev * P.loadTransfer * 1.0f;
    float Nr = g * (1 - P.weightFront) + c.axPrev * P.loadTransfer * 1.0f;
    Nf = std::max(Nf, g * 0.08f); Nr = std::max(Nr, g * 0.08f);
    float capF = P.frontGrip * Nf, capR = P.rearGrip * Nr;

    // handbrake
    float hb = clampf(in.handbrake, 0, 1);
    capR *= lerpf(1.0f, P.handbrakeGrip, hb);
    // drift state (hysteresis on body slip)
    if (c.drifting) { if (fabsf(beta) < P.driftExit * DEG || speed < 4) c.drifting = false; }
    else if (fabsf(beta) > P.driftEnter * DEG && speed > 6 && s.grounded) c.drifting = true;
    if (c.drifting) capR *= P.driftGrip;

    // ---- rear longitudinal: drive limited by traction, wheelspin when demand exceeds it
    float tracCap = capR * P.tractionLimit;
    float rearLong = drive;
    float wheelspin = 0;
    if (fabsf(rearLong) > tracCap) { wheelspin = clampf((fabsf(rearLong) - tracCap) / std::max(tracCap, 0.1f), 0, 1); rearLong = sgn(rearLong) * tracCap; }
    // friction circle: what the rear has left for cornering
    float usedR = (fabsf(rearLong) / std::max(P.tractionLimit, 0.01f)) * P.powerOversteer + brakeR * 0.8f + hb * P.handbrakeDecel * 0.5f;
    float latCapR = sqrtf(std::max(capR * capR - usedR * usedR, capR * capR * 0.04f));
    float latCapF = sqrtf(std::max(capF * capF - brakeF * brakeF * 0.6f, capF * capF * 0.1f));

    // ---- slip angles and lateral forces
    float vxs = std::max(fabsf(vx), 2.5f);
    float alphaF = atan2f(vy + a * c.yawRate, vxs) - delta * sgn(vx >= 0 ? 1.0f : -1.0f);
    float alphaR = atan2f(vy - b * c.yawRate, vxs);
    float fyF = -latCapF * tyreCurve(alphaF / (P.frontPeakSlip * DEG), P.frontSlide, P.slideFalloff);
    float fyR = -latCapR * tyreCurve(alphaR / (P.rearPeakSlip * DEG), P.rearSlide, P.slideFalloff);

    t = {};
    if (s.grounded) {
        // longitudinal decel from brakes, handbrake, rolling, engine braking, aero
        float sv = sgn(vx);
        float resist = (brakeF + brakeR + hb * P.handbrakeDecel) + P.rollResist + (throttle < 0.05f && !reversing ? P.engineBrake : 0) + P.aeroDrag * vx * vx;
        float longAcc = rearLong - sv * std::min(resist, fabsf(vx) / dt);
        // lateral forces in the car frame
        float ax = longAcc - fyF * sinf(delta);
        float ay = fyF * cosf(delta) + fyR;
        V3 F = fwd * ax + left * ay;
        // drift momentum: while sliding, keep part of the speed the tyres would scrub off
        float slideAmt = smooth01(4 * DEG, 25 * DEG, fabsf(beta));
        if (speed > 1 && slideAmt > 0) {
            V3 vdir = norm(fwd * vx + left * vy);
            float along = dot(F, vdir) - longAcc * dot(fwd, vdir);         // tyre side forces' component against travel
            if (along < 0) F -= vdir * (along * P.driftMomentum * slideAmt);
            if (throttle > 0 && c.drifting) F += vdir * (throttle * P.driftPower * fabsf(beta) / DEG * 0.1f);
        }
        // yaw
        float yawAcc = (a * fyF * cosf(delta) - b * fyR) / P.yawInertia - c.yawRate * P.yawDamping;
        // spin guard: past the max drift angle, pull the nose back toward the travel direction
        float over = fabsf(beta) - P.maxDriftAngle * DEG;
        if (over > 0 && speed > 3) yawAcc += sgn(beta) * over * P.spinGuard * 30.0f;
        c.yawRate += yawAcc * dt;
        // at walking pace the car just follows its wheels (no slip maths blowing up)
        float kin = P.lowSpeedBlend > 0 ? 1 - smooth01(P.lowSpeedBlend * 0.5f, P.lowSpeedBlend, speed) : 0;
        if (kin > 0) {
            float rKin = vx * tanf(delta) / L;
            c.yawRate = lerpf(c.yawRate, rKin, kin);
            // and kills sideways creep
            F -= left * (vy * 8.0f * kin);
        }
        // wall hits twist the car
        if (P.wallYawKick > 0) { float side = dot(s.lastImpulse, left); c.yawRate += side * P.wallYawKick * sgn(vx) * 0.5f; }
        // standstill: no creeping
        if (speed < 0.3f && throttle < 0.05f && !reversing && brake < 0.05f) F -= (fwd * vx + left * vy) * 6.0f;
        c.axPrev = lerpf(c.axPrev, dot(F, fwd), expo(10, dt));
        t.ax = dot(F, fwd); t.ay = dot(F, left);
        sphereStep(s, F, dt);
    } else {
        // airborne: no tyre forces, a little steering yaw
        c.yawRate += c.steerInput * P.airControl * dt;
        c.yawRate *= expf(-P.airYawDamp * dt);
        c.axPrev = lerpf(c.axPrev, 0, expo(5, dt));
        sphereStep(s, v3(0, 0, 0), dt);
    }
    c.yaw = wrapPi(c.yaw + c.yawRate * dt);

    // ---- telemetry for the rig, camera, HUD and debug views
    t.vx = vx; t.vy = vy; t.speed = speed; t.beta = beta; t.alphaF = alphaF; t.alphaR = alphaR; t.steerAngle = delta; t.yawRate = c.yawRate;
    t.fyF = fyF; t.fyR = fyR; t.capF = latCapF; t.capR = latCapR;
    t.throttle = throttle; t.brake = brake; t.handbrake = hb; t.wheelspin = s.grounded ? wheelspin : 0;
    t.frontWheelSpeed = vx;
    t.rearWheelSpeed = hb > 0.5f ? 0 : vx + (s.grounded ? wheelspin * 25.0f * sgn(drive) : (throttle * 20.0f));
    t.grounded = s.grounded; t.drifting = c.drifting; t.reversing = reversing;
    float fpk = P.frontPeakSlip * DEG, rpk = P.rearPeakSlip * DEG;
    t.understeer = s.grounded && speed > 5 && fabsf(alphaF) > fpk * 1.15f && fabsf(alphaR) < rpk;
    t.oversteer = s.grounded && speed > 5 && fabsf(alphaR) > rpk * 1.15f && !t.understeer;
    t.countersteer = s.grounded && fabsf(beta) > 5 * DEG && delta * beta > 0 && fabsf(delta) > 1 * DEG;
    t.fwd = fwd; t.left = left; t.up = up;
}
