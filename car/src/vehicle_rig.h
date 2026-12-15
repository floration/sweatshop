// vehicle_rig.h - the visual car. Purely cosmetic: it reads the sphere (position, contact) and the controller's
// telemetry (heading, steer angle, accelerations, wheel speeds) and poses the Car04 model on top:
// chassis follows the heading (never the ball's roll), ground tilt from four wheel probes, spring-damper body pitch
// and roll, heave on landings, per-wheel suspension travel, steering front wheels, spinning wheels, steering wheel.
// Changing anything in here can never change how the car drives.
#pragma once
#include "vehicle_controller.h"

struct CarPart { const char* name; V3 pivot; int first, count; };
struct CarVert { float px, py, pz, nx, ny, nz, u, v; int glass; };
#include "car_model.inc"
enum { PART_BODY, PART_DOOR_FL, PART_DOOR_FR, PART_STEERWHEEL, PART_WFL, PART_WFR, PART_WRL, PART_WRR, PART_COUNT };

struct RigParams {
    float rideHeight = 0.0f;       // m added to the model's own ground line
    float modelOffset = 0.05f;     // m: slide the model forward(+)/back(-) over the ball
    float pitchAmount = 0.0075f;   // rad per m/s^2 of forward acceleration (squat / dive)
    float rollAmount = 0.0065f;    // rad per m/s^2 of side acceleration
    float maxPitch = 7.0f, maxRoll = 8.0f;   // deg
    float bodyFreq = 1.9f;         // Hz: body pitch/roll spring
    float bodyDamping = 0.32f;     // damping ratio (1 = no overshoot)
    float heaveFreq = 2.4f, heaveDamping = 0.38f;
    float landingKick = 0.012f;    // heave per m/s of landing speed
    float suspTravel = 0.12f;      // m wheels can push up into the arches
    float suspDroop = 0.14f;       // m wheels can hang down
    float groundFollow = 14.0f;    // 1/s how fast the chassis follows ground tilt
    float airPitch = 0.35f;        // nose follows the flight path in the air
    float steerVisual = 1.0f;      // front wheel angle multiplier (visual only)
    float wheelSpin = 1.0f;        // wheel spin multiplier (visual only)
    float steeringWheel = 7.0f;    // steering wheel turns per front wheel angle
    float driftYawLag = 0.0f;      // extra visual yaw into the slide (0 = off)
    float landSettle = 14.0f;      // 1/s how fast the body slams from its flight pose onto the wheels
};

struct VisualRig {
    V3 pos = { 0, 0, 0 }; M3 basis = m3id();
    float pitch = 0, pitchV = 0, roll = 0, rollV = 0, heave = 0, heaveV = 0;
    float tiltPitch = 0, tiltRoll = 0, baseY = 0;
    float wheelOff[4] = {}, wheelAng[4] = {};
    V3 wheelPos[4]; M3 wheelRot[4]; bool wheelOnGround[4];
    float wheelR = 0.304f, steerShown = 0;
    bool init = false;
    M3 freeB = m3id(); V3 freePos = { 0, 0, 0 }; float blend = 0;   // last flight pose, blended out after landing
    V3 bbMin = { 0, 0, 0 }, bbMax = { 0, 0, 0 }; bool bbInit = false;
};

static RigParams g_rp;
static void registerRigTweaks() {
    const char* P = "VISUAL RIG";
    tw(P, "ride height", &g_rp.rideHeight, -0.3f, 0.5f, 0.01f, "Raise/lower the body (visual only).");
    tw(P, "model offset", &g_rp.modelOffset, -1.5f, 1.5f, 0.01f, "Slide the model forward/back over the ball.");
    tw(P, "pitch amount", &g_rp.pitchAmount, 0, 0.03f, 0.0005f, "Body squat/dive per m/s^2 of acceleration.");
    tw(P, "roll amount", &g_rp.rollAmount, 0, 0.03f, 0.0005f, "Body roll per m/s^2 of cornering.");
    tw(P, "max pitch", &g_rp.maxPitch, 0, 20, 0.5f, "Pitch limit (deg).");
    tw(P, "max roll", &g_rp.maxRoll, 0, 20, 0.5f, "Roll limit (deg).");
    tw(P, "body spring hz", &g_rp.bodyFreq, 0.3f, 6, 0.05f, "Body pitch/roll spring frequency.");
    tw(P, "body damping", &g_rp.bodyDamping, 0.05f, 1.5f, 0.01f, "Damping ratio. Low = wobbly, 1 = no overshoot.");
    tw(P, "heave spring hz", &g_rp.heaveFreq, 0.3f, 6, 0.05f, "Up/down spring frequency.");
    tw(P, "heave damping", &g_rp.heaveDamping, 0.05f, 1.5f, 0.01f, "Up/down damping ratio.");
    tw(P, "landing kick", &g_rp.landingKick, 0, 0.06f, 0.001f, "How much landings compress the body.");
    tw(P, "susp travel", &g_rp.suspTravel, 0, 0.4f, 0.01f, "How far wheels push up into the arches (m).");
    tw(P, "susp droop", &g_rp.suspDroop, 0, 0.4f, 0.01f, "How far wheels hang down (m).");
    tw(P, "ground follow", &g_rp.groundFollow, 1, 40, 0.5f, "How fast the body follows the ground tilt.");
    tw(P, "air pitch", &g_rp.airPitch, 0, 1, 0.02f, "Nose follows the flight path when airborne.");
    tw(P, "steer visual", &g_rp.steerVisual, 0, 2.5f, 0.05f, "Front wheel angle multiplier (looks only).");
    tw(P, "wheel spin", &g_rp.wheelSpin, 0, 3, 0.05f, "Wheel spin speed multiplier (looks only).");
    tw(P, "steering wheel", &g_rp.steeringWheel, 0, 20, 0.25f, "Steering wheel turns per wheel angle.");
    tw(P, "land settle", &g_rp.landSettle, 1, 40, 0.5f, "How fast the body drops from its flight pose onto the wheels.");
    tw(P, "drift yaw lag", &g_rp.driftYawLag, 0, 0.5f, 0.01f, "Extra visual body angle into slides (cheat the look).");
}

static inline V3 rigLocalToWorld(const VisualRig& r, V3 l) { return r.pos + mulv(r.basis, l); }

static void springStep(float& x, float& v, float target, float freq, float zeta, float dt) {
    float w = 2 * PI * freq, k = w * w, c = 2 * zeta * w;
    v += (k * (target - x) - c * v) * dt; x += v * dt;
}

static void rigUpdate(VisualRig& r, const SphereBody& s, const VehicleController& c, float dt) {
    const RigParams& P = g_rp; const CarTelemetry& t = c.t;
    r.wheelR = CAR_PARTS[PART_WFL].pivot.y;
    if (!r.bbInit) {   // bodywork bounds in rig space, for keeping a tumbling car above the ground
        r.bbMin = v3(1e9f, 1e9f, 1e9f); r.bbMax = v3(-1e9f, -1e9f, -1e9f);
        const CarPart& bp = CAR_PARTS[PART_BODY];
        for (int i = bp.first; i < bp.first + bp.count; i++) {
            V3 p = bp.pivot + v3(CAR_VERTS[i].px, CAR_VERTS[i].py, CAR_VERTS[i].pz);
            r.bbMin = v3(std::min(r.bbMin.x, p.x), std::min(r.bbMin.y, p.y), std::min(r.bbMin.z, p.z));
            r.bbMax = v3(std::max(r.bbMax.x, p.x), std::max(r.bbMax.y, p.y), std::max(r.bbMax.z, p.z));
        }
        r.bbInit = true;
    }
    bool free = c.inAir || c.tumbling;
    float yawShown = c.yaw + clampf(t.beta, -1, 1) * -P.driftYawLag;
    V3 fwdF = fwdOf(yawShown), rightF = rightOf(yawShown);
    V3 root = s.p - v3(0, g_sp.radius, 0) + fwdF * P.modelOffset;
    // probe the ground under each wheel
    float gh[4]; bool hit[4];
    for (int i = 0; i < 4; i++) {
        V3 pv = CAR_PARTS[PART_WFL + i].pivot;
        V3 wp = root + rightF * pv.x - fwdF * pv.z;
        gh[i] = groundAt(wp.x, wp.z, root.y + 1.2f);
        hit[i] = s.grounded && !free && (root.y - gh[i]) < 0.6f;
    }
    float track = CAR_PARTS[PART_WFR].pivot.x - CAR_PARTS[PART_WFL].pivot.x;
    float L = CAR_PARTS[PART_WRL].pivot.z - CAR_PARTS[PART_WFL].pivot.z;
    float tp = 0, tr = 0, by = root.y;
    if (s.grounded && hit[0] && hit[1] && hit[2] && hit[3]) {
        float hF = (gh[0] + gh[1]) * 0.5f, hR = (gh[2] + gh[3]) * 0.5f, hL = (gh[0] + gh[2]) * 0.5f, hRt = (gh[1] + gh[3]) * 0.5f;
        tp = atan2f(hF - hR, L); tr = atan2f(hRt - hL, track);
        by = std::max((gh[0] + gh[1] + gh[2] + gh[3]) * 0.25f, root.y - 0.25f);
    } else if (!s.grounded) {
        float vh = sqrtf(s.v.x * s.v.x + s.v.z * s.v.z);
        tp = clampf(atan2f(s.v.y, std::max(vh, 1.0f)), -0.6f, 0.6f) * P.airPitch;
    }
    if (!r.init) { r.tiltPitch = tp; r.tiltRoll = tr; r.baseY = by; r.init = true; }
    float k = expo(P.groundFollow, dt);
    r.tiltPitch = lerpf(r.tiltPitch, tp, s.grounded ? k : expo(2.5f, dt));
    r.tiltRoll = lerpf(r.tiltRoll, tr, s.grounded ? k : expo(2.5f, dt));
    r.baseY = s.grounded ? lerpf(r.baseY, by, expo(P.groundFollow * 2, dt)) : root.y;
    // body springs driven by the controller's accelerations
    float tgtP = s.grounded ? clampf(t.ax * P.pitchAmount, -P.maxPitch * DEG, P.maxPitch * DEG) : 0;
    float tgtR = s.grounded ? clampf(-t.ay * P.rollAmount, -P.maxRoll * DEG, P.maxRoll * DEG) : 0;
    springStep(r.pitch, r.pitchV, tgtP, P.bodyFreq, P.bodyDamping, dt);
    springStep(r.roll, r.rollV, tgtR, P.bodyFreq, P.bodyDamping, dt);
    if (s.landingSpeed > 0.5f) r.heaveV -= s.landingSpeed * P.landingKick * 12.0f;
    springStep(r.heave, r.heaveV, 0, P.heaveFreq, P.heaveDamping, dt);
    r.heave = clampf(r.heave, -0.25f, 0.25f);
    // compose: heading, then ground tilt + body pitch about the right axis, then roll about the long axis
    M3 B = basisFromFwdUp(fwdF, v3(0, 1, 0));
    B = mulm(B, rotAxis(v3(1, 0, 0), r.tiltPitch + r.pitch));
    B = mulm(B, rotAxis(v3(0, 0, 1), r.tiltRoll + r.roll));
    V3 pos = v3(root.x, r.baseY + P.rideHeight + r.heave, root.z);
    if (free) {
        // flying / tumbling: the controller's full 3D body, pivoting around the ball's centre
        B = c.body;
        pos = s.p + mulv(B, v3(0, -g_sp.radius + P.rideHeight, -P.modelOffset));
        // never sink the bodywork into the ground: lift by the deepest corner
        float lift = 0;
        for (int i = 0; i < 8; i++) {
            V3 lc = v3(i & 1 ? r.bbMax.x : r.bbMin.x, i & 2 ? r.bbMax.y : r.bbMin.y, i & 4 ? r.bbMax.z : r.bbMin.z);
            V3 wc = pos + mulv(B, lc);
            lift = std::max(lift, groundAt(wc.x, wc.z, wc.y + 2.0f) - wc.y);
        }
        pos.y += lift;
        r.freeB = B; r.freePos = pos; r.blend = 1;
        r.tiltPitch = 0; r.tiltRoll = 0; r.baseY = root.y; r.pitch = r.roll = r.pitchV = r.rollV = 0;
    } else if (r.blend > 0.001f) {
        // just landed: slam from the flight pose down onto the wheels
        r.blend *= expf(-P.landSettle * dt);
        float k2 = r.blend;
        B.x = norm(lerp3(B.x, r.freeB.x, k2)); B.y = norm(lerp3(B.y, r.freeB.y, k2)); B.z = norm(lerp3(B.z, r.freeB.z, k2));
        orthonormalize(B);
        pos = lerp3(pos, r.freePos, k2 * 0.5f);
    }
    r.basis = B;
    r.pos = pos;
    // wheels: stay on the ground within their travel, steer, spin
    float steer = t.steerAngle * P.steerVisual;
    r.steerShown = steer;
    for (int i = 0; i < 4; i++) {
        V3 pv = CAR_PARTS[PART_WFL + i].pivot;
        V3 c0 = rigLocalToWorld(r, pv);
        float target = -P.suspDroop;
        if (hit[i]) target = clampf((gh[i] + r.wheelR - c0.y) / std::max(B.y.y, 0.3f), -P.suspDroop, P.suspTravel);
        r.wheelOff[i] = lerpf(r.wheelOff[i], target, expo(hit[i] ? 40.0f : 8.0f, dt));
        r.wheelOnGround[i] = hit[i] && target > -P.suspDroop + 0.01f;
        bool front = i < 2;
        float spd = front ? t.frontWheelSpeed : t.rearWheelSpeed;
        r.wheelAng[i] = fmodf(r.wheelAng[i] - spd / r.wheelR * dt * P.wheelSpin, 2 * PI);
        M3 R = B;
        if (front) R = mulm(R, rotAxis(v3(0, 1, 0), steer));
        R = mulm(R, rotAxis(v3(1, 0, 0), r.wheelAng[i]));
        r.wheelRot[i] = R;
        r.wheelPos[i] = c0 + B.y * r.wheelOff[i];
    }
}

// one model part at a world origin/rotation, tinted (shade 255 = untouched, low = charred)
static void rigEmitPart(int part, V3 org, const M3& R, int shade) {
    const CarPart& P = CAR_PARTS[part]; u8 s = (u8)clampf((float)shade, 0, 255);
    for (int i = P.first; i < P.first + P.count; i++) {
        const CarVert& v = CAR_VERTS[i];
        V3 p = org + mulv(R, v3(v.px, v.py, v.pz)), n = mulv(R, v3(v.nx, v.ny, v.nz));
        g_opaque.push_back({ p.x, p.y, p.z, n.x, n.y, n.z, v.u, v.v, s, s, s, 255, (u8)(v.glass ? 1 : 2), 0, 0, 0 });
    }
}
static void rigDraw(const VisualRig& r, float alpha = 1) {
    std::vector<WV>& L = alpha < 0.99f ? g_alpha : g_opaque;
    auto emit = [&](int part, V3 org, const M3& R) {
        const CarPart& P = CAR_PARTS[part];
        for (int i = P.first; i < P.first + P.count; i++) {
            const CarVert& v = CAR_VERTS[i];
            V3 p = org + mulv(R, v3(v.px, v.py, v.pz)), n = mulv(R, v3(v.nx, v.ny, v.nz));
            L.push_back({ p.x, p.y, p.z, n.x, n.y, n.z, v.u, v.v, 255, 255, 255, cb8(alpha), (u8)(v.glass ? 3 : 2), 0, 0, 0 });
        }
    };
    for (int p : { PART_BODY, PART_DOOR_FL, PART_DOOR_FR }) emit(p, rigLocalToWorld(r, CAR_PARTS[p].pivot), r.basis);
    {   // steering wheel turns about its tilted column
        V3 axis = mulv(r.basis, norm(v3(0, 0.42f, 1)));
        M3 R = mulm(rotAxis(axis, r.steerShown * g_rp.steeringWheel / std::max(g_rp.steerVisual, 0.05f)), r.basis);
        emit(PART_STEERWHEEL, rigLocalToWorld(r, CAR_PARTS[PART_STEERWHEEL].pivot), R);
    }
    for (int i = 0; i < 4; i++) emit(PART_WFL + i, r.wheelPos[i], r.wheelRot[i]);
}
// soft blob shadow on the ground under the car
static void rigShadow(const VisualRig& r, const SphereBody& s) {
    V3 f = norm(v3(-r.basis.z.x, 0, -r.basis.z.z)), rt = v3(-f.z, 0, f.x);
    float gy = groundAt(s.p.x, s.p.z, s.p.y) + 0.02f;
    float hgt = std::max(0.0f, r.pos.y - gy); float a = clampf(0.55f - hgt * 0.12f, 0.08f, 0.55f);
    V3 c = v3(r.pos.x, gy, r.pos.z); float sx = 1.25f + hgt * 0.1f, sz = 2.45f + hgt * 0.1f;
    quad(g_alpha, c - rt * sx - f * sz, c + rt * sx - f * sz, c + rt * sx + f * sz, c - rt * sx + f * sz, rgba(0, 0, 0, a), 6, v3(0, 1, 0));
}
