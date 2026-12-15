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
    float rearGrip = 1.5f;        // friction coefficient rear (above front = stable, arcade)
    float frontPeakSlip = 8.0f;   // deg: slip angle where the front tyres peak
    float rearPeakSlip = 9.0f;    // deg
    float frontSlide = 0.85f;     // grip left once the front is past its peak (understeer when low)
    float rearSlide = 0.9f;       // grip left once the rear is past its peak (snappy oversteer when low)
    float slideFalloff = 1.2f;    // how fast grip drops past the peak
    float tractionLimit = 1.55f;  // how much drive the rear can put down before wheelspin (x rear grip)
    float powerOversteer = 0.5f;  // how much drive force eats rear lateral grip (friction circle)
    float loadTransfer = 0.22f;   // CG height / wheelbase: braking loads the front, throttle the rear
    float weightFront = 0.52f;    // static weight on the front axle
    float yawInertia = 1.45f;     // m^2 (k^2): bigger = lazier rotation
    float yawDamping = 0.6f;      // 1/s
    // arcade grip assist
    float gripAssist = 0.8f;      // 0..1: nose follows the steering, velocity follows the nose (0 = raw tyre sim)
    float cornerAccel = 15.0f;    // m/s^2 max cornering before the assisted car pushes wide (understeer)
    float sideGrip = 4.0f;        // 1/s: how fast sideways sliding is killed while gripping
    float handbrakeKick = 7.0f;  // rad/s^2 yaw kick from handbrake + steer (throws the tail out)
    // drifting (arcade: steering/throttle set the drift angle and the arc)
    float driftEnter = 11.0f;     // deg body slip to count as drifting
    float driftExit = 5.0f;       // deg body slip to leave the drift
    float driftAngle = 32.0f;     // deg drift angle on full throttle, neutral steering
    float driftSteerAngle = 26.0f;// deg extra angle from steering in (countersteer takes it away)
    float driftCurve = 13.0f;     // m/s^2 sideways pull that bends the drift into an arc
    float driftSteerCurve = 0.7f; // how much steering tightens / widens the arc
    float driftThrottle = 0.65f;  // share of engine push available while drifting
    float driftDrag = 7.0f;       // m/s^2 speed scrub from sliding fully sideways
    float driftYawResponse = 6.0f;// 1/s: how fast the nose settles on the wanted angle
    float driftMomentum = 0.55f;  // 0..1: how much speed a slide keeps instead of scrubbing (grip mode)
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
    float airControl = 1.2f;      // rad/s^2 yaw from steering in the air
    float airYawDamp = 0.6f;      // 1/s
    float wallYawKick = 0.18f;    // yaw from hitting walls
    // flips: in the air the car body rotates freely on all three axes
    float airPitchControl = 2.0f; // rad/s^2 throttle (nose down) / brake (nose up) in the air
    float airRollControl = 2.2f;  // rad/s^2 steering rolls the car in the air
    float airSpinDamp = 0.08f;    // 1/s: how fast air spins die out (low = keeps flipping)
    float flipCarry = 1.0f;       // how much of the ramp's own rotation the car takes into the air
    float lipPitch = 10.0f;       // rad/s backflip kick per rad of ramp steepness past lipMin
    float lipMin = 20.0f;         // deg: ramps flatter than this don't flip you
    float lipRoll = 12.0f;      // rad/s roll kick per rad of sideways ramp tilt
    float maxTakeoffSpin = 6.0f;  // rad/s cap on the spin carried off a ramp
    float landAlign = 0.55f;      // cos of how crooked a landing can be and still be on the wheels
    float tumbleSpin = 0.3f;      // how hard a crash landing rolls the car along its travel
    float tumbleFriction = 13.0f; // m/s^2 while tumbling on the roof / side
    float explodeOnCrash = 1.0f;  // bad landing = explode + respawn (0 = tumble and right itself)
    float respawnDelay = 2.2f;    // s between the bang and the respawn
    float landAssist = 2.5f;     // rad/s^2 nudge toward the wheels when coming down nearly upright
    float rightingSpeed = 3.0f;   // rad/s the car rights itself after a tumble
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
    bool grounded, drifting, understeer, oversteer, countersteer, reversing, tumbling;
    V3 fwd, left, up;
};

struct VehicleController {
    float yaw = 0, yawRate = 0;
    float steerInput = 0;         // -1..1 after ramping (+ = left)
    bool drifting = false, reverseGear = false;
    float driftDir = 1;           // +1 = drifting through a left turn, -1 = right
    float assistRamp = 1;         // grip assist fades back in after a drift
    float hbTimer = 0;            // time left since the handbrake was pulled
    // full 3D body for flights and tumbles (on the ground it just follows heading + ground normal)
    M3 body = m3id(); V3 angVel = { 0, 0, 0 };
    V3 prevN = { 0, 1, 0 }, surfW = { 0, 0, 0 };   // ground normal last step and how fast it was turning
    bool inAir = false, tumbling = false, bodyInit = false, wrecked = false;
    float tumbleTime = 0;
    int flips = 0; float flipAngle = 0, trickTimer = 0;   // landed-flip counter for the HUD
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
    tw(P, "grip assist", &g_cp.gripAssist, 0, 1, 0.02f, "Arcade: nose follows the steering, no snap oversteer. 0 = raw tyre sim.");
    tw(P, "corner accel", &g_cp.cornerAccel, 3, 40, 0.5f, "Max cornering (m/s^2) before the assisted car pushes wide.");
    tw(P, "side grip", &g_cp.sideGrip, 0, 20, 0.25f, "How fast sideways sliding dies while gripping (1/s).");
    P = "DRIFT";
    tw(P, "drift angle", &g_cp.driftAngle, 5, 70, 1, "Drift angle (deg) on full throttle with neutral steering.");
    tw(P, "steer angle", &g_cp.driftSteerAngle, 0, 50, 1, "Extra drift angle from steering in. Countersteer removes it.");
    tw(P, "drift curve", &g_cp.driftCurve, 0, 30, 0.25f, "Sideways pull (m/s^2) that bends the drift into an arc.");
    tw(P, "steer curve", &g_cp.driftSteerCurve, 0, 1.5f, 0.05f, "How much steering tightens (in) or widens (counter) the arc.");
    tw(P, "drift throttle", &g_cp.driftThrottle, 0, 2, 0.05f, "Engine push kept while drifting.");
    tw(P, "drift drag", &g_cp.driftDrag, 0, 20, 0.25f, "Speed scrub (m/s^2) when fully sideways.");
    tw(P, "yaw response", &g_cp.driftYawResponse, 0.5f, 20, 0.25f, "How quickly the nose snaps to the wanted drift angle.");
    tw(P, "drift enter", &g_cp.driftEnter, 2, 40, 0.5f, "Body slip angle (deg) that starts a drift.");
    tw(P, "drift exit", &g_cp.driftExit, 1, 30, 0.5f, "Body slip angle (deg) that ends a drift (countersteer to get there).");
    tw(P, "handbrake kick", &g_cp.handbrakeKick, 0, 30, 0.25f, "Yaw kick from handbrake + steer. Throws the tail out.");
    tw(P, "drift momentum", &g_cp.driftMomentum, 0, 1, 0.02f, "Grip mode: how much speed a slide keeps instead of scrubbing it off.");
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
    tw(P, "wall yaw kick", &g_cp.wallYawKick, 0, 1, 0.01f, "How much wall hits spin the car.");
    P = "FLIPS";
    tw(P, "air pitch control", &g_cp.airPitchControl, 0, 10, 0.1f, "In the air: lift off gas = nose down, brake = nose up (rad/s^2).");
    tw(P, "air roll control", &g_cp.airRollControl, 0, 10, 0.1f, "Steering rolls the car in the air (rad/s^2).");
    tw(P, "air yaw control", &g_cp.airControl, 0, 10, 0.1f, "Steering yaws the car in the air (rad/s^2).");
    tw(P, "air spin damp", &g_cp.airSpinDamp, 0, 3, 0.02f, "How fast spins die out in the air. Low = keeps flipping.");
    tw(P, "flip carry", &g_cp.flipCarry, 0, 3, 0.05f, "How much of the ramp's own curve/twist rotation you keep.");
    tw(P, "lip pitch", &g_cp.lipPitch, 0, 10, 0.1f, "Backflip kick from steep ramps (rad/s per rad).");
    tw(P, "lip min", &g_cp.lipMin, 0, 45, 0.5f, "Ramps flatter than this (deg) don't kick a flip.");
    tw(P, "lip roll", &g_cp.lipRoll, 0, 12, 0.1f, "Barrel roll kick from sideways-tilted ramps.");
    tw(P, "max takeoff spin", &g_cp.maxTakeoffSpin, 0, 15, 0.25f, "Cap on the spin you take off with (rad/s).");
    tw(P, "land align", &g_cp.landAlign, -1, 1, 0.02f, "How upright a landing must be to stay on the wheels (cos).");
    twBool(P, "explode on crash", &g_cp.explodeOnCrash, "Bad landing blows the car up and respawns it before the jump. Off = tumble.");
    tw(P, "respawn delay", &g_cp.respawnDelay, 0.3f, 6, 0.1f, "Seconds between the explosion and the respawn.");
    tw(P, "landing assist", &g_cp.landAssist, 0, 10, 0.1f, "Eases the car onto its wheels when it comes down nearly upright.");
    tw(P, "tumble spin", &g_cp.tumbleSpin, 0, 2, 0.02f, "How hard a crash landing rolls the car over.");
    tw(P, "tumble friction", &g_cp.tumbleFriction, 0, 30, 0.25f, "Slowdown while sliding on the roof (m/s^2).");
    tw(P, "righting speed", &g_cp.rightingSpeed, 0.5f, 10, 0.1f, "How fast the car flips back onto its wheels (rad/s).");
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
    if (!c.bodyInit) { c.body = basisFromFwdUp(fwdOf(c.yaw), v3(0, 1, 0)); c.prevN = v3(0, 1, 0); c.bodyInit = true; }
    // ---- touchdown: on the wheels if the body is upright enough, otherwise a crash landing tumble
    if (s.grounded && c.inAir) {
        c.inAir = false;
        V3 n = s.groundN;
        if (dot(c.body.y, n) > P.landAlign) {
            V3 fb = c.body.z * -1.0f, fp = fb - n * dot(fb, n);
            if (len(fp) < 0.05f) fp = c.body.y * -1.0f;               // landed nose-first straight down
            c.yaw = atan2f(-fp.x, -fp.z);
            c.yawRate = clampf(dot(c.angVel, n), -4, 4);
            int fl = (int)floorf((c.flipAngle + 1.2f) / (2 * PI));
            if (fl > 0) { c.flips = fl; c.trickTimer = 2.5f; }
        } else if (P.explodeOnCrash > 0.5f) {
            c.wrecked = true; c.drifting = false;          // main.cpp blows it up and respawns
        } else {
            c.tumbling = true; c.tumbleTime = 0; c.drifting = false;
            V3 vt = s.v - n * dot(s.v, n);
            c.angVel = c.angVel * 0.5f + cross(n, vt) * P.tumbleSpin;
        }
        c.prevN = n; c.surfW = v3(0, 0, 0);
    }
    c.trickTimer = std::max(0.0f, c.trickTimer - dt);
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
    // ---- drift state. Arcade drift: once the tail is out, steering and throttle set the drift ANGLE and
    // the ARC directly, so the car carves a clean controllable curve instead of fighting the tyre maths.
    c.hbTimer = hb > 0.3f ? 0.8f : std::max(0.0f, c.hbTimer - dt);   // a drift needs a recent handbrake
    float sIn = c.steerInput * c.driftDir;   // + = steering into the drift, - = countersteer
    float driftTarget = 0;
    if (c.drifting) {
        // swinging through to the other side (a transition / flick): flip the drift direction
        if (beta * c.driftDir > 3 * DEG) { c.driftDir = -c.driftDir; sIn = -sIn; }
        driftTarget = P.driftAngle * (0.25f + 0.75f * throttle) + sIn * P.driftSteerAngle;
        driftTarget = clampf(driftTarget, -P.maxDriftAngle, P.maxDriftAngle) * DEG;
        bool settle = fabsf(beta) < P.driftExit * DEG && driftTarget < (P.driftExit + 5) * DEG;
        if (settle || speed < 5 || brake > 0.6f || reversing) { c.drifting = false; c.assistRamp = 0; }
    } else if (s.grounded && speed > 7 && !reversing && fabsf(beta) > P.driftEnter * DEG && (c.hbTimer > 0 || fabsf(beta) > 2.5f * P.driftEnter * DEG)) {
        c.drifting = true; c.driftDir = -sgn(beta);
    }
    c.assistRamp = std::min(1.0f, c.assistRamp + dt * 2.5f);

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
    bool assistPush = false;
    bool groundedAtStart = s.grounded;
    auto spinBody = [&](float h) {
        float wl = len(c.angVel);
        if (wl > 1e-5f) { c.body = mulm(rotAxis(c.angVel * (1 / wl), wl * h), c.body); orthonormalize(c.body); }
    };
    if (c.tumbling) {
        // ---- crash landing: sliding on the roof / side, rolling over, then flipping back onto the wheels
        c.tumbleTime += dt; c.drifting = false;
        V3 n = s.grounded ? s.groundN : v3(0, 1, 0);
        V3 vt = s.v - n * dot(s.v, n); float vts = len(vt);
        V3 F = v3(0, 0, 0);
        if (s.grounded) {
            if (vts > 0.01f) F = vt * (-std::min(P.tumbleFriction, vts / dt) / vts);
            // keep rolling the way it was spinning (barrel roll / endo), at a rate set by the slide speed
            V3 ax = c.angVel - n * dot(c.angVel, n);
            if (len(ax) < 0.5f) ax = cross(n, vt);
            c.angVel = lerp3(c.angVel, norm(ax) * std::min(vts * P.tumbleSpin, 8.0f), expo(3.0f, dt));
        }
        c.angVel = c.angVel * expf(-0.6f * dt);
        if (s.grounded && (vts < 9 || c.tumbleTime > 1.6f)) {
            V3 ax = cross(c.body.y, n); float sa = len(ax), ca = dot(c.body.y, n);
            float ang = atan2f(sa, ca);
            V3 axis = sa > 1e-3f ? ax * (1 / sa) : c.body.z;       // exactly upside down: roll over sideways
            c.angVel = lerp3(c.angVel, axis * std::min(P.rightingSpeed, ang * 6), expo(8, dt));
            if (ang < 0.12f) {
                c.tumbling = false; c.angVel = v3(0, 0, 0);
                V3 fb = c.body.z * -1.0f, fp = fb - n * dot(fb, n);
                if (len(fp) > 0.05f) c.yaw = atan2f(-fp.x, -fp.z);
                c.prevN = n; c.surfW = v3(0, 0, 0);
            }
        }
        spinBody(dt);
        c.yawRate = 0;
        c.axPrev = lerpf(c.axPrev, 0, expo(5, dt));
        sphereStep(s, F, dt);
    } else if (s.grounded && c.drifting) {
        V3 vdir = speed > 0.5f ? norm(fwd * vx + left * vy) : fwd;
        V3 vleft = cross(up, vdir);
        float d = c.driftDir;
        // the front wheels point roughly down the travel direction (the classic countersteer look)
        delta = clampf(beta * 0.85f + c.steerInput * lock * 0.35f, -lock * 1.1f, lock * 1.1f);
        // the arc: sideways push on the velocity. Steer in = tighter, countersteer = wider, handbrake = tighter
        float curve = P.driftCurve * clampf(1 + sIn * P.driftSteerCurve, 0.15f, 2.0f) * (1 + hb * 0.35f);
        V3 F = vleft * (d * curve);
        // speed: throttle keeps it going, the slide angle scrubs a little, brakes as usual
        float push = throttle * P.engineAccel * P.driftThrottle * clampf(1 - (speed / P.topSpeed) * (speed / P.topSpeed), 0, 1);
        float scrub = P.driftDrag * fabsf(sinf(beta)) + P.rollResist + P.aeroDrag * speed * speed + brake * P.brakeDecel + hb * P.handbrakeDecel;
        F += vdir * (push - std::min(scrub, speed / dt));
        // the nose: steer toward (travel direction + drift angle)
        float velYawRate = d * curve / std::max(speed, 1.0f);
        float err = wrapPi(beta + d * driftTarget);           // heading error toward the wanted angle
        float want = velYawRate + clampf(err * P.driftYawResponse, -4.0f, 4.0f);
        c.yawRate = lerpf(c.yawRate, want, expo(10, dt));
        if (P.wallYawKick > 0) { float side = dot(s.lastImpulse, left); c.yawRate += side * P.wallYawKick * sgn(vx) * 0.5f; }
        c.axPrev = lerpf(c.axPrev, dot(F, fwd), expo(10, dt));
        t.ax = dot(F, fwd); t.ay = dot(F, left);
        wheelspin = std::max(wheelspin, throttle * 0.6f);
        sphereStep(s, F, dt);
    } else if (s.grounded) {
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
        }
        // yaw
        float yawAcc = (a * fyF * cosf(delta) - b * fyR) / P.yawInertia - c.yawRate * P.yawDamping;
        // throwing it in: handbrake + steer kicks the tail out (the only way into a drift, so braking stays safe)
        yawAcc += c.steerInput * hb * P.handbrakeKick * smooth01(4, 12, speed);
        // spin guard: past the max drift angle, pull the nose back toward the travel direction
        float over = fabsf(beta) - P.maxDriftAngle * DEG;
        if (over > 0 && speed > 3) yawAcc += sgn(beta) * over * P.spinGuard * 30.0f;
        c.yawRate += yawAcc * dt;
        // grip assist: the nose follows the steering geometry up to a corner-g limit (past it you push wide =
        // understeer), and the velocity follows the nose. No snap oversteer from just steering at speed.
        float assist = P.gripAssist * c.assistRamp * (1 - hb);
        if (assist > 0 && speed > 2 && vx > 0) {
            float rGeo = vx * tanf(delta) / L;
            float rMax = P.cornerAccel / std::max(speed, 1.0f);
            assistPush = fabsf(rGeo) > rMax * 1.05f;
            c.yawRate = lerpf(c.yawRate, clampf(rGeo, -rMax, rMax), expo(assist * 18, dt));
            F -= left * (vy * P.sideGrip * assist);
        }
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
        // ---- airborne: the body rotates freely on all three axes
        if (!c.inAir) {
            // takeoff: leave aligned with the ramp, carrying the ramp's own rotation plus a lip kick
            c.inAir = true; c.flipAngle = 0;
            V3 n = c.prevN;
            V3 f0 = norm(fwdFlat - n * dot(fwdFlat, n));
            c.body = basisFromFwdUp(f0, n);
            V3 w = n * c.yawRate;
            V3 sw = c.surfW; float swl = len(sw);
            if (swl > P.maxTakeoffSpin) sw = sw * (P.maxTakeoffSpin / swl);
            w += sw * P.flipCarry;
            float spdK = clampf(speed / 15.0f, 0, 1);   // faster = longer flight already, so no extra spin
            V3 tilt = cross(v3(0, 1, 0), n);                       // the rotation that leaned the car onto the ramp
            float pitchPart = dot(tilt, c.body.x), rollPart = dot(tilt, c.body.z * -1.0f);
            w += c.body.x * (P.lipPitch * std::max(0.0f, pitchPart - sinf(P.lipMin * DEG)) * spdK);   // steep = backflip
            w += c.body.z * -1.0f * (P.lipRoll * sgn(rollPart) * std::max(0.0f, fabsf(rollPart) - 0.05f) * spdK);   // tilted = barrel roll
            float wl = len(w), cap = P.maxTakeoffSpin * 1.5f;
            if (wl > cap) w = w * (cap / wl);
            c.angVel = w;
        }
        // a little influence: holding gas = neutral, lifting off dips the nose, brake pulls it up; steering rolls
        float thr = clampf(in.throttle, 0, 1), brk = clampf(in.brake, 0, 1);
        float pitchIn = brk - (1 - thr) * (1 - brk);
        c.angVel += c.body.x * (pitchIn * P.airPitchControl * dt);
        // landing assist: coming down within ~75 deg of upright, ease the body toward its wheels
        if (s.v.y < 0 && P.landAssist > 0) {
            V3 ax = cross(c.body.y, v3(0, 1, 0)); float sa = len(ax);
            if (sa > 1e-3f && c.body.y.y > 0.25f) c.angVel += ax * (1 / sa) * (P.landAssist * sa * dt);
        }
        c.angVel += c.body.z * (c.steerInput * P.airRollControl * dt);
        c.angVel += c.body.y * (c.steerInput * P.airControl * dt);
        c.angVel = c.angVel * expf(-P.airSpinDamp * dt);
        c.flipAngle += len(c.angVel) * dt;
        spinBody(dt);
        c.yawRate = c.angVel.y;
        c.axPrev = lerpf(c.axPrev, 0, expo(5, dt));
        sphereStep(s, v3(0, 0, 0), dt);
    }
    c.yaw = wrapPi(c.yaw + c.yawRate * dt);
    // on the wheels: the body follows heading + ground, and we track how fast the ground is turning under us
    if (groundedAtStart && !c.tumbling && !c.inAir) {
        V3 wInst = cross(c.prevN, up) * (1 / dt);
        c.surfW = lerp3(c.surfW, wInst, expo(6, dt));
        c.prevN = up;
        V3 ff = fwdOf(c.yaw);
        c.body = basisFromFwdUp(norm(ff - up * dot(ff, up)), up);
    }

    // ---- telemetry for the rig, camera, HUD and debug views
    t.vx = vx; t.vy = vy; t.speed = speed; t.beta = beta; t.alphaF = alphaF; t.alphaR = alphaR; t.steerAngle = delta; t.yawRate = c.yawRate;
    t.fyF = fyF; t.fyR = fyR; t.capF = latCapF; t.capR = latCapR;
    t.throttle = throttle; t.brake = brake; t.handbrake = hb; t.wheelspin = s.grounded ? wheelspin : 0;
    t.frontWheelSpeed = vx;
    t.rearWheelSpeed = hb > 0.5f ? 0 : vx + (s.grounded ? wheelspin * 25.0f * sgn(drive) : (throttle * 20.0f));
    t.grounded = s.grounded && !c.tumbling; t.drifting = c.drifting; t.reversing = reversing; t.tumbling = c.tumbling;
    float fpk = P.frontPeakSlip * DEG, rpk = P.rearPeakSlip * DEG;
    t.understeer = !c.drifting && s.grounded && speed > 5 && ((fabsf(alphaF) > fpk * 1.15f && fabsf(alphaR) < rpk) || assistPush);
    t.oversteer = s.grounded && speed > 5 && fabsf(alphaR) > rpk * 1.15f && !t.understeer;
    t.countersteer = s.grounded && fabsf(beta) > 5 * DEG && delta * beta > 0 && fabsf(delta) > 1 * DEG;
    t.fwd = fwd; t.left = left; t.up = up;
}
