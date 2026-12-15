// car.h - cars: the line-up, upgrades, procedural low-poly models, and the physics (a raycast-suspension rigid body
// with slip-angle tyres, an engine with a power curve and gears, aero, and collisions with the world and each other).
#pragma once
#include "world.h"

enum BodyStyle { BS_HATCH, BS_SEDAN, BS_PICKUP, BS_MUSCLE, BS_COUPE, BS_SUPER };
struct CarSpec {
    const char* name; const char* blurb; int price;
    float mass, kw, redline, topKmh; int drive; float grip; int style; float len, wid, hgt, wheelR; int cyl; bool wing; vec3 paint;
};
static const CarSpec CARS[] = {
    { "PELLA HATCH",  "A tired little hatchback. Light, honest, slow.",              0,      1050, 78,  6800, 182, 0, 1.00f, BS_HATCH,  4.0f, 1.74f, 1.48f, 0.31f, 4, false, {0.85f, 0.82f, 0.74f} },
    { "CORVAN SEDAN", "Four doors, a willing engine and room for your mates.",       9000,   1320, 125, 6500, 212, 0, 1.03f, BS_SEDAN,  4.7f, 1.82f, 1.45f, 0.33f, 4, false, {0.2f, 0.32f, 0.55f} },
    { "MAKO PICKUP",  "A V8 truck. Heavy, tall, and it will push anything.",         14000,  1850, 195, 5800, 198, 1, 0.98f, BS_PICKUP, 5.3f, 1.95f, 1.85f, 0.40f, 8, false, {0.55f, 0.12f, 0.1f} },
    { "RASCA RALLY",  "All-wheel drive turbo hatch. Loves dirt, gravel and snow.",   26000,  1280, 205, 7500, 228, 2, 1.10f, BS_HATCH,  4.1f, 1.80f, 1.46f, 0.33f, 4, true,  {0.15f, 0.45f, 0.8f} },
    { "BRUTUS V8",    "Big block muscle. Straight lines and smoking tyres.",         38000,  1620, 330, 6600, 262, 1, 1.04f, BS_MUSCLE, 4.9f, 1.90f, 1.32f, 0.36f, 8, false, {0.95f, 0.55f, 0.08f} },
    { "KESTREL GT",   "A front-engined grand tourer with a sweet straight six.",     55000,  1380, 300, 7800, 284, 1, 1.12f, BS_COUPE,  4.5f, 1.88f, 1.28f, 0.35f, 6, true,  {0.75f, 0.08f, 0.1f} },
    { "VANTOR R",     "Twin-turbo, four-wheel drive, and very hard to embarrass.",   95000,  1480, 445, 8000, 316, 2, 1.18f, BS_COUPE,  4.6f, 1.96f, 1.26f, 0.36f, 6, true,  {0.12f, 0.12f, 0.13f} },
    { "ZEPHYR X",     "A twelve-cylinder wedge. The fastest thing on any road.",     240000, 1300, 720, 9000, 362, 1, 1.25f, BS_SUPER,  4.6f, 2.02f, 1.12f, 0.36f, 12, true, {0.9f, 0.85f, 0.1f} },
};
static const int NCARS = sizeof CARS / sizeof CARS[0];
enum Upg { UP_ENGINE, UP_TIRES, UP_WEIGHT, UP_GEARBOX, UP_NITRO, UP_COUNT };
static const char* UPG_NAME[UP_COUNT] = { "ENGINE", "TYRES", "WEIGHT", "GEARBOX", "NITRO" };
static const char* UPG_DESC[UP_COUNT] = { "+15% power a level", "+7% grip a level", "-5% weight a level", "+4% top speed, quicker shifts", "+3.5 s of nitrous a level (SHIFT)" };
static int upgCost(int car, int u, int level) { int base = tmax(6000, CARS[car].price); static const float K[4] = { 0, 0.12f, 0.24f, 0.42f }; float k = K[tmin(level, 3)]; if (u == UP_NITRO) k *= 1.3f; return ((int)(base * k) / 50) * 50; }
static const vec3 PAINTS[] = { {0.85f,0.82f,0.74f}, {0.92f,0.92f,0.92f}, {0.08f,0.08f,0.09f}, {0.55f,0.56f,0.58f}, {0.75f,0.08f,0.1f}, {0.95f,0.35f,0.05f}, {0.95f,0.8f,0.1f}, {0.3f,0.7f,0.15f},
                               {0.05f,0.35f,0.2f}, {0.1f,0.55f,0.75f}, {0.12f,0.2f,0.55f}, {0.4f,0.12f,0.55f}, {0.95f,0.4f,0.6f}, {0.45f,0.3f,0.18f}, {0.2f,0.85f,0.8f}, {0.7f,0.6f,0.4f} };
static const int NPAINTS = sizeof PAINTS / sizeof PAINTS[0];

struct Tune { int up[UP_COUNT]; };
struct CarStats { float mass, kw, redline, peak, gears[6], fin, drag, down, grip, cgH, wheelbase, track, wheelR, Ls, k, c, steerMax, brake, nitroCap; int drive, ng; vec3 I; float shift; };
static CarStats statsFor(int id, const Tune& t) {
    const CarSpec& s = CARS[id]; CarStats o; memset(&o, 0, sizeof o);
    o.mass = s.mass * (1 - 0.05f * t.up[UP_WEIGHT]); o.kw = s.kw * (1 + 0.15f * t.up[UP_ENGINE]); o.redline = s.redline; o.peak = s.redline * 0.86f;
    o.grip = s.grip * (1 + 0.07f * t.up[UP_TIRES]); o.drive = s.drive; o.wheelR = s.wheelR; o.cgH = s.style == BS_PICKUP ? 0.62f : s.style == BS_SUPER ? 0.4f : 0.48f;
    o.wheelbase = s.len * 0.6f; o.track = s.wid - 0.16f; o.Ls = s.style == BS_PICKUP ? 0.36f : 0.28f;
    float top = s.topKmh / 3.6f * (1 + 0.04f * t.up[UP_GEARBOX]) * (1 + 0.04f * t.up[UP_ENGINE]);
    o.drag = o.kw * 1000 * 0.82f / (top * top * top); o.down = o.mass * 9.81f * 0.35f / (60.0f * 60.0f) * (s.wing ? 1.6f : 1.0f);
    static const float G6[6] = { 3.4f, 2.15f, 1.55f, 1.2f, 0.98f, 0.82f }; o.ng = 6; for (int i = 0; i < 6; i++) o.gears[i] = G6[i];
    o.fin = (o.redline * 2 * PI / 60 * o.wheelR) / (top * 1.06f * o.gears[5]);
    float x0 = o.Ls * 0.38f; o.k = o.mass * 9.81f / 4 / x0; o.c = 2 * 0.42f * sqrtf(o.k * o.mass / 4);
    o.I = V(o.mass / 12 * (s.hgt * s.hgt + s.len * s.len), o.mass / 12 * (s.wid * s.wid + s.len * s.len), o.mass / 12 * (s.wid * s.wid + s.hgt * s.hgt)) * 1.25f;
    o.steerMax = 0.62f; o.brake = o.mass * 9.81f * 1.15f; o.nitroCap = 2.5f + 3.5f * t.up[UP_NITRO];   // everyone has a little; drifting, air and stunts refill it o.shift = 0.22f - 0.04f * t.up[UP_GEARBOX];
    return o;
}
static int perfIndex(int id, const Tune& t) {
    CarStats s = statsFor(id, t); float pw = s.kw / (s.mass / 1000); float top = CARS[id].topKmh * (1 + 0.04f * t.up[UP_GEARBOX]) * (1 + 0.04f * t.up[UP_ENGINE]);
    float pi = 100 + (sqrtf(pw) - 7) * 44 + (s.grip - 1) * 650 + (top - 180) * 1.3f + t.up[UP_NITRO] * 22 + (s.drive == 2 ? 25 : 0);
    return (int)clampf(pi, 100, 999);
}
static const char* piClass(int pi) { return pi < 300 ? "D" : pi < 450 ? "C" : pi < 600 ? "B" : pi < 750 ? "A" : pi < 900 ? "S" : "X"; }

// ------------------------------------------------------------------ models
struct CarModel { std::vector<Vtx> body, wheel; size_t tailA, tailB, headA, headB; float len, wid, hgt, wheelR, track, wheelbase; };
static void buildCarModel(int id, vec3 paint, CarModel& m) {
    const CarSpec& s = CARS[id]; m.body.clear(); m.wheel.clear(); MB mb; mb.v = &m.body;
    float L = s.len, W = s.wid, r = s.wheelR; m.len = L; m.wid = W; m.hgt = s.hgt; m.wheelR = r; m.track = W - 0.16f; m.wheelbase = L * 0.6f;
    // side profile, distances from the nose: nose height, belt line, windscreen base, cabin base back, roof front/back, roof height, deck height
    float nose = 0.62f, belt = 0.95f, zw = 0.95f, zcb = 3.85f, zr0 = 1.75f, zr1 = 3.55f, roof = s.hgt, deck = 0.95f, bottom = 0.27f;
    switch (s.style) {
    case BS_SEDAN:  nose = 0.68f; belt = 0.98f; zw = 1.35f; zcb = 3.6f; zr0 = 2.15f; zr1 = 3.2f; deck = 0.98f; break;
    case BS_PICKUP: nose = 0.98f; belt = 1.18f; zw = 1.6f; zcb = 3.0f; zr0 = 2.05f; zr1 = 2.95f; deck = 1.18f; bottom = 0.42f; break;
    case BS_MUSCLE: nose = 0.78f; belt = 0.92f; zw = 2.0f; zcb = 4.0f; zr0 = 2.75f; zr1 = 3.6f; deck = 0.95f; break;
    case BS_COUPE:  nose = 0.6f; belt = 0.85f; zw = 1.55f; zcb = 4.05f; zr0 = 2.3f; zr1 = 3.15f; deck = 0.88f; break;
    case BS_SUPER:  nose = 0.45f; belt = 0.74f; zw = 1.25f; zcb = 3.6f; zr0 = 2.0f; zr1 = 2.75f; deck = 0.82f; bottom = 0.22f; break;
    default: { float k = L / 4.0f; zw *= k; zcb *= k; zr0 *= k; zr1 *= k; } break;
    }
    auto Z = [&](float zf) { return -L / 2 + zf; };
    C3 pc = colv(paint), dark = col3(0.06f, 0.06f, 0.07f), trim = col3(0.12f, 0.12f, 0.13f);
    float hw = W / 2;
    // lower body: a pentagon extruded across the width, the top edges pulled in a little
    vec3 prof[5] = { V(0, bottom, Z(0.02f)), V(0, nose, Z(0)), V(0, belt, Z(zw)), V(0, deck, Z(L)), V(0, bottom + 0.05f, Z(L - 0.02f)) };
    float inset[5] = { 0, 0.04f, 0.06f, 0.06f, 0 };
    for (int sd = -1; sd <= 1; sd += 2) { vec3 o = V(sd * hw, 0, 0); for (int i = 1; i < 4; i++) { vec3 a = prof[0] + o, b = prof[i] + o - V(sd * inset[i], 0, 0), c = prof[i + 1] + o - V(sd * inset[i + 1], 0, 0); mb.tri(a, b, c, V((float)sd, 0, 0), pc, 10); } }
    for (int i = 0; i < 5; i++) { int j = (i + 1) % 5; vec3 a = prof[i] + V(-hw + inset[i], 0, 0), b = prof[j] + V(-hw + inset[j], 0, 0), c = prof[j] + V(hw - inset[j], 0, 0), d = prof[i] + V(hw - inset[i], 0, 0);
        mb.quad(a, b, c, d, i == 4 ? dark : pc, i == 4 ? 13 : 10); }
    // cabin: glass all round under a painted roof
    float cb = hw - 0.08f, ct = hw - 0.28f;
    vec3 c0 = V(0, belt, Z(zw)), c1 = V(0, roof, Z(zr0)), c2 = V(0, roof, Z(zr1)), c3 = V(0, s.style == BS_HATCH ? deck : belt, Z(tmin(zcb, L - 0.05f)));
    C3 glass = col3(0.1f, 0.12f, 0.14f);
    mb.quad(c0 + V(-cb, 0, 0), c1 + V(-ct, 0, 0), c1 + V(ct, 0, 0), c0 + V(cb, 0, 0), glass, 11);
    mb.quad(c3 + V(-cb, 0, 0), c2 + V(-ct, 0, 0), c2 + V(ct, 0, 0), c3 + V(cb, 0, 0), glass, 11);
    mb.quad(c1 + V(-ct, 0, 0), c2 + V(-ct, 0, 0), c2 + V(ct, 0, 0), c1 + V(ct, 0, 0), pc, 10);
    for (int sd = -1; sd <= 1; sd += 2) { float f = (float)sd; mb.quad(c0 + V(f * cb, 0, 0), c1 + V(f * ct, 0, 0), c2 + V(f * ct, 0, 0), c3 + V(f * cb, 0, 0), glass, 11);
        vec3 pa = c1 + V(f * (ct + 0.01f), 0, 0), pb = (c1 + c2) * 0.5f + V(f * (ct + 0.01f), 0, 0), pa2 = (c0 + c3) * 0.5f + V(f * (cb + 0.01f), 0, 0);   // the door pillar
        mb.quad(pa2 - V(0, 0, 0.06f), pb - V(0, 0, 0.06f), pb + V(0, 0, 0.06f), pa2 + V(0, 0, 0.06f), pc, 10); (void)pa; }
    if (s.style == BS_PICKUP) {   // the load bed
        float z0 = Z(zcb + 0.08f), z1 = Z(L - 0.05f), y0 = deck, y1 = deck + 0.42f;
        mb.box(0, (z0 + z1) * 0.5f, y0, y1, hw, 0.05f + (z1 - z0) * 0, 0, pc, 10, pc, 10);
        mb.box(-hw + 0.06f, (z0 + z1) * 0.5f, y0, y1, 0.06f, (z1 - z0) * 0.5f, 0, pc, 10, pc, 10); mb.box(hw - 0.06f, (z0 + z1) * 0.5f, y0, y1, 0.06f, (z1 - z0) * 0.5f, 0, pc, 10, pc, 10);
        mb.box(0, z0 + 0.05f, y0, y1, hw, 0.05f, 0, pc, 10, pc, 10); mb.box(0, z1 - 0.05f, y0, y1, hw, 0.05f, 0, pc, 10, pc, 10);
        mb.quadN(V(-hw + 0.1f, y0 + 0.02f, z0), V(hw - 0.1f, y0 + 0.02f, z0), V(hw - 0.1f, y0 + 0.02f, z1), V(-hw + 0.1f, y0 + 0.02f, z1), V(0, 1, 0), trim, 13);
    }
    if (s.wing) { float zz = Z(L - 0.25f), wy = deck + (s.style == BS_SUPER ? 0.38f : 0.22f); mb.box(0, zz, wy, wy + 0.05f, hw - 0.1f, 0.2f, 0, pc, 10, pc, 10);
        for (int sd = -1; sd <= 1; sd += 2) mb.box(sd * (hw - 0.35f), zz, deck - 0.02f, wy, 0.04f, 0.12f, 0, dark, 13, dark, 13); }
    // bumpers, grille, lights
    float fz = Z(0) - 0.012f, rz = Z(L) + 0.012f;
    mb.quadN(V(-hw, bottom, fz), V(hw, bottom, fz), V(hw, bottom + 0.16f, fz), V(-hw, bottom + 0.16f, fz), V(0, 0, -1), trim, 13);
    mb.quadN(V(-hw, bottom + 0.05f, rz), V(hw, bottom + 0.05f, rz), V(hw, bottom + 0.2f, rz), V(-hw, bottom + 0.2f, rz), V(0, 0, 1), trim, 13);
    float gy0 = bottom + 0.18f, gy1 = nose - 0.1f; if (gy1 > gy0 + 0.05f) mb.quadN(V(-0.4f, gy0, fz), V(0.4f, gy0, fz), V(0.4f, gy1, fz), V(-0.4f, gy1, fz), V(0, 0, -1), dark, 13);
    m.headA = m.body.size();
    for (int sd = -1; sd <= 1; sd += 2) { float x0 = sd * (hw - 0.12f), x1 = sd * (hw - 0.45f); float y0 = nose - 0.16f, y1 = nose - 0.04f; mb.quadN(V(x0, y0, fz - 0.002f), V(x1, y0, fz - 0.002f), V(x1, y1, fz - 0.002f), V(x0, y1, fz - 0.002f), V(0, 0, -1), col3(1.0f, 0.97f, 0.85f), 14); }
    m.headB = m.body.size(); m.tailA = m.body.size();
    for (int sd = -1; sd <= 1; sd += 2) { float x0 = sd * (hw - 0.1f), x1 = sd * (hw - 0.42f); float y0 = deck - 0.2f, y1 = deck - 0.06f; mb.quadN(V(x0, y0, rz + 0.002f), V(x1, y0, rz + 0.002f), V(x1, y1, rz + 0.002f), V(x0, y1, rz + 0.002f), V(0, 0, 1), col3(0.5f, 0.03f, 0.02f), 14); }
    m.tailB = m.body.size();
    // a wheel, centred on its axle, outer face towards +x
    MB wb; wb.v = &m.wheel; const int S = 12; float tw = 0.24f;
    for (int i = 0; i < S; i++) { float a0 = i * 2 * PI / S, a1 = (i + 1) * 2 * PI / S; vec3 d0 = V(0, cosf(a0), sinf(a0)), d1 = V(0, cosf(a1), sinf(a1));
        wb.quadN(V(-tw / 2, 0, 0) + d0 * r, V(tw / 2, 0, 0) + d0 * r, V(tw / 2, 0, 0) + d1 * r, V(-tw / 2, 0, 0) + d1 * r, norm(d0 + d1), col3(0.07f, 0.07f, 0.07f), 13);
        wb.tri(V(tw / 2, 0, 0), V(tw / 2, 0, 0) + d0 * r * 0.98f, V(tw / 2, 0, 0) + d1 * r * 0.98f, V(1, 0, 0), col3(0.07f, 0.07f, 0.07f), 13);
        wb.tri(V(-tw / 2, 0, 0), V(-tw / 2, 0, 0) + d0 * r * 0.98f, V(-tw / 2, 0, 0) + d1 * r * 0.98f, V(-1, 0, 0), col3(0.07f, 0.07f, 0.07f), 13);
        C3 rim = (i % 3 == 0) ? col3(0.2f, 0.2f, 0.22f) : col3(0.75f, 0.76f, 0.78f);
        wb.tri(V(tw / 2 + 0.01f, 0, 0), V(tw / 2 + 0.01f, 0, 0) + d0 * r * 0.66f, V(tw / 2 + 0.01f, 0, 0) + d1 * r * 0.66f, V(1, 0, 0), rim, 12); }
}

// ------------------------------------------------------------------ physics: the sphere handling from the "car" prototype
// The only physics body is a rolling ball (centre = c.p, radius = the car's CG height). A handling layer keeps its
// own HEADING and YAW RATE, separate from where the ball is rolling, and runs a two-axle bicycle model on the
// ball's velocity: per-axle slip angles, a tyre curve with a peak and a slide level, friction circle, load
// transfer, wheelspin and handbrake. On top sit the arcade layers: grip assist (the nose follows the steering up
// to a cornering limit, past it you push wide), arcade drift (handbrake + steer kicks the tail out, then throttle
// and steering set the drift ANGLE and how tight the ARC is), and flips (in the air the body spins freely on
// every axis, taking the ramp's own rotation into the air; land on the roof and you crash).
// Each car's power, gearing, top speed and grip come from its spec and upgrades.
struct CarParams {
    float reverseAccel = 7.0f, reverseSpeed = 13.0f;
    float brakeDecel = 24.0f, brakeBias = 0.7f, engineBrake = 1.6f, rollResist = 0.25f;
    float frontGrip = 1.25f, rearGrip = 1.5f, frontPeakSlip = 8.0f, rearPeakSlip = 9.0f, frontSlide = 0.85f, rearSlide = 0.9f, slideFalloff = 1.2f;
    float tractionLimit = 1.55f, powerOversteer = 0.5f, loadTransfer = 0.22f, weightFront = 0.52f, yawInertia = 1.45f, yawDamping = 0.6f;
    float gripAssist = 0.8f, cornerAccel = 15.0f, sideGrip = 4.0f, handbrakeKick = 7.0f;
    float driftEnter = 11.0f, driftExit = 5.0f, driftAngle = 32.0f, driftSteerAngle = 26.0f, driftCurve = 13.0f, driftSteerCurve = 0.7f;
    float driftThrottle = 0.65f, driftDrag = 7.0f, driftYawResponse = 6.0f, driftMomentum = 0.55f, countersteerAssist = 0.25f;
    float spinGuard = 1.0f, maxDriftAngle = 65.0f, handbrakeGrip = 0.32f, handbrakeDecel = 5.0f;
    float maxSteer = 34.0f, steerFalloff = 0.045f, counterLock = 1.0f, lowSpeedBlend = 4.0f;
    float airControl = 1.2f, airPitchControl = 2.0f, airRollControl = 2.2f, airSpinDamp = 0.08f, flipCarry = 1.0f;
    float lipPitch = 10.0f, lipMin = 20.0f, lipRoll = 12.0f, maxTakeoffSpin = 6.0f, landAlign = 0.55f, tumbleSpin = 0.3f, tumbleFriction = 13.0f;
    float landAssist = 2.5f, rightingSpeed = 3.0f, flipAssist = 1.0f;
    float gravity = 22.0f, groundAngle = 50.0f, groundSnap = 0.35f, wallBounce = 0.15f, wallFriction = 0.12f, maxSpeed = 120.0f;
};
static const CarParams g_cp;
static const float DEGR = PI / 180.0f;
static inline float sgnf(float x) { return x < 0 ? -1.0f : 1.0f; }
static inline float expo(float k, float dt) { return 1 - expf(-k * dt); }
static inline vec3 fwdOfYaw(float y) { return V(-sinf(y), 0, -cosf(y)); }   // handling yaw: 0 = -z, grows turning LEFT
static quat quatFromBasis(vec3 x, vec3 y, vec3 z) {   // columns: right, up, back
    float tr = x.x + y.y + z.z; quat q;
    if (tr > 0) { float s = sqrtf(tr + 1) * 2; q.w = 0.25f * s; q.x = (y.z - z.y) / s; q.y = (z.x - x.z) / s; q.z = (x.y - y.x) / s; }
    else if (x.x > y.y && x.x > z.z) { float s = sqrtf(1 + x.x - y.y - z.z) * 2; q.w = (y.z - z.y) / s; q.x = 0.25f * s; q.y = (y.x + x.y) / s; q.z = (z.x + x.z) / s; }
    else if (y.y > z.z) { float s = sqrtf(1 + y.y - x.x - z.z) * 2; q.w = (z.x - x.z) / s; q.x = (y.x + x.y) / s; q.y = 0.25f * s; q.z = (z.y + y.z) / s; }
    else { float s = sqrtf(1 + z.z - x.x - y.y) * 2; q.w = (x.y - y.x) / s; q.x = (z.x + x.z) / s; q.y = (z.y + y.z) / s; q.z = 0.25f * s; }
    return qnorm(q);
}
static quat basisQ(vec3 f, vec3 up) { vec3 y = norm(up); vec3 x = norm(cross(f, y)); vec3 z = cross(x, y); return quatFromBasis(x, y, z); }
// tyre curve: normalised slip x = alpha / peak. Rises to 1 at the peak, then decays toward the slide level.
static float tyreCurve(float x, float slide, float falloff) { float ax = fabsf(x), f; if (ax <= 1) f = ax * (2 - ax); else f = slide + (1 - slide) * expf(-(ax - 1) * falloff); return f * sgnf(x); }

struct CarInput { float steer, throttle, brake, hand; bool nitro; };   // steer + = right
struct Car {
    int id; Tune tune; CarStats st; vec3 paint;
    vec3 p, v, w; quat q, vq;   // q = physics body, vq = q plus the visual pitch / roll from the springs
    float steer, rpm, shiftT, nitro, wheelRot[4], comp[4], slip[4], skid; int gear; bool contact[4], onRoad, revLimit, nitroOn, braking;
    float speed() const { return len(v); }
    vec3 fwd() const { return qrot(q, V(0, 0, -1)); } vec3 right() const { return qrot(q, V(1, 0, 0)); } vec3 up() const { return qrot(q, V(0, 1, 0)); }
    float fwdSpeed() const { return dot(v, fwd()); }
    float airT, upsideT, lastHit; int wheelsDown;
    // handling state
    float yaw, yawRate, driftDir, assistRamp, hbTimer, tumbleTime, flipAngle, axPrev, beta, pitchA, pitchV, rollA, rollV, landSpeed;
    bool grounded, inAir, tumbling, drifting, reverseGear, wrecked; int flipsLanded; vec3 groundN, prevN, surfW;
    vec3 dbgTakeoffW; float dbgLandDot;   // for the self test
    float driftT, boostT, boostEvt, landEvt, heave, heaveV; vec3 skidLast[4]; bool skidOn[4];
    void init(int carId, const Tune& t, vec3 color) { id = carId; tune = t; paint = color; st = statsFor(id, t); reset(V(0, 0, 0), 0); nitro = st.nitroCap; }
    void reset(vec3 pos, float yawR) {
        p = pos; v = w = V(0, 0, 0); q = vq = qyaw(yawR); steer = 0; rpm = 900; shiftT = 0; gear = 1; for (int i = 0; i < 4; i++) { wheelRot[i] = 0; comp[i] = 0; slip[i] = 0; contact[i] = false; } skid = 0; onRoad = true; revLimit = false; nitroOn = false; braking = false; airT = 0; upsideT = 0; lastHit = 0; wheelsDown = 0;
        yaw = -yawR; yawRate = 0; driftDir = 1; assistRamp = 1; hbTimer = 0; tumbleTime = 0; flipAngle = 0; axPrev = 0; beta = 0; pitchA = pitchV = rollA = rollV = 0; landSpeed = 0;
        grounded = true; inAir = tumbling = drifting = reverseGear = wrecked = false; flipsLanded = 0; groundN = prevN = V(0, 1, 0); surfW = V(0, 0, 0);
        driftT = boostT = boostEvt = landEvt = heave = heaveV = 0; for (int i = 0; i < 4; i++) { skidOn[i] = false; skidLast[i] = pos; } dbgTakeoffW = V(0, 0, 0); dbgLandDot = 1;
    }
    vec3 invI(vec3 wv) const { vec3 b = qrot(qconj(q), wv); b = V(b.x / st.I.x, b.y / st.I.y, b.z / st.I.z); return qrot(q, b); }
    void applyImpulse(vec3 at, vec3 j) { v += j * (1.0f / st.mass); w += invI(cross(at - p, j)); }
    vec3 wheelLocal(int i) const { float x = (i & 1) ? st.track / 2 : -st.track / 2, z = (i < 2) ? -st.wheelbase / 2 : st.wheelbase / 2; float ya = st.wheelR - st.cgH + st.Ls - st.Ls * 0.38f; return V(x, ya, z); }
};
static float powerAt(const CarStats& s, float rpm) {   // kW across the rev range
    float x = rpm / s.peak; float p = x <= 1 ? 1 - (1 - x) * (1 - x) * 0.9f : 1 - (x - 1) * 1.6f; return s.kw * clampf(p, 0.18f, 1.0f);
}
static const float SURF_GRIP[] = { 1.0f, 0.78f, 0.72f, 0.66f, 0.55f, 0.85f, 0.95f };
static const float G = 9.81f;

// the ball: gravity, ground contact (the terrain under its centre), steep ground acts as a wall, crest snapping
static void sphereStep(Car& c, const World& world, double orgX, double orgZ, vec3 acc, float dt) {
    const CarParams& P = g_cp; float R = c.st.cgH; bool was = c.grounded;
    c.v += acc * dt; c.v.y -= P.gravity * dt;
    float sp = len(c.v); if (sp > P.maxSpeed) c.v = c.v * (P.maxSpeed / sp);
    c.p += c.v * dt; c.grounded = false; c.landSpeed = 0;
    float cosG = cosf(P.groundAngle * DEGR);
    GroundHit g; groundAt(world, orgX + c.p.x, orgZ + c.p.z, g); vec3 n = g.n;
    float d = (c.p.y - g.h) * n.y, pen = R - d;
    if (pen > 0) {
        c.p += n * pen; float vn = dot(c.v, n);
        if (n.y > cosG) { c.grounded = true; if (vn < 0) { if (!was) { c.landSpeed = -vn; c.landEvt = tmax(c.landEvt, -vn); } c.v -= n * vn; } }
        else if (vn < 0) { c.v -= n * (vn * (1 + P.wallBounce)); vec3 vt = c.v - n * dot(c.v, n); c.v -= vt * P.wallFriction; }
    } else if (was && -pen < P.groundSnap && n.y > cosG && dot(c.v, n) < 2.0f) {   // stay glued over small crests
        c.p -= n * (-pen); float vn = dot(c.v, n); if (vn > 0) c.v -= n * vn; c.grounded = true;
    }
    if (c.grounded) { c.groundN = n; c.airT = 0; } else { c.airT += dt; c.groundN = norm(mix(c.groundN, V(0, 1, 0), expo(2, dt))); }
}

// org: world position of local (0,0,0)
static void carStep(Car& c, const CarInput& in, const World& world, double orgX, double orgZ, float dt) {
    const CarParams& P = g_cp; CarStats& S = c.st; const float g = 9.81f;
    // bumps since the last step (walls, other cars) changed c.w: on the wheels that becomes a yaw kick
    if (!c.inAir && !c.tumbling) c.yawRate = clampf(dot(c.w, c.groundN), -6, 6);
    GroundHit gs; groundAt(world, orgX + c.p.x, orgZ + c.p.z, gs); c.onRoad = gs.road;
    float gripK = S.grip * SURF_GRIP[(int)clampf((float)gs.surf, 0, 6)]; if (S.drive == 2 && !gs.road) gripK *= 1.12f;   // all-wheel drive keeps its feet off the tarmac
    // ---- touchdown: on the wheels if the body is upright enough, otherwise a crash landing
    if (c.grounded && c.inAir) {
        c.inAir = false; vec3 n = c.groundN; c.dbgLandDot = dot(c.up(), n);
        if (dot(c.up(), n) > P.landAlign) {
            vec3 fb = c.fwd(), fp = fb - n * dot(fb, n); if (len(fp) < 0.05f) fp = c.up() * -1.0f;
            c.yaw = atan2f(-fp.x, -fp.z); c.yawRate = clampf(dot(c.w, n), -4, 4);
            int fl = (int)floorf((c.flipAngle + 1.2f) / (2 * PI)); if (fl > 0) c.flipsLanded = fl;
            if (c.landSpeed > 2.0f) { float k = tmin(c.landSpeed, 14.0f); c.heaveV -= k * 0.22f; c.pitchV -= k * 0.04f; }   // landings squash the springs
        } else {
            c.tumbling = true; c.tumbleTime = 0; c.drifting = false; c.wrecked = true;
            vec3 vt = c.v - n * dot(c.v, n); c.w = c.w * 0.5f + cross(n, vt) * P.tumbleSpin;
        }
        c.prevN = n; c.surfW = V(0, 0, 0);
    }
    vec3 up = c.grounded ? c.groundN : V(0, 1, 0);
    vec3 fwdFlat = fwdOfYaw(c.yaw); vec3 fwd = norm(fwdFlat - up * dot(fwdFlat, up)); vec3 left = cross(up, fwd);
    float vx = dot(c.v, fwd), vy = dot(c.v, left); float speed = sqrtf(vx * vx + vy * vy);
    // ---- steering (the input is already ramped by the caller; + = left in here)
    float steerIn = clampf(-in.steer, -1, 1);
    float beta = speed > 1.0f ? atan2f(vy, fabsf(vx)) : 0;   // + = velocity points left of the nose
    float lock = P.maxSteer * DEGR, lockAtSpeed = lock / (1 + fabsf(vx) * P.steerFalloff);
    float intoSlide = steerIn * beta > 0 ? smooth(5 * DEGR, 15 * DEGR, fabsf(beta)) : 0;
    float delta = steerIn * lerpf(lockAtSpeed, lock, P.counterLock * intoSlide);
    if (c.grounded && vx > 2 && P.countersteerAssist > 0) delta += clampf(beta, -lock, lock) * P.countersteerAssist * smooth(3 * DEGR, 12 * DEGR, fabsf(beta));
    delta = clampf(delta, -lock * 1.1f, lock * 1.1f);
    // ---- pedals: brake held from a standstill = reverse, throttle while rolling back = brake
    float throttle = clampf(in.throttle, 0, 1), brake = clampf(in.brake, 0, 1);
    if (brake < 0.05f || throttle > 0.05f) c.reverseGear = false; else if (speed < 1.0f) c.reverseGear = true;
    bool reversing = c.reverseGear;
    if (!reversing && vx < -0.5f && throttle > 0.05f) { brake = throttle; throttle = 0; }
    // ---- engine and automatic gearbox (rpm for the sound and the HUD, power for the push)
    bool onWheels = c.grounded && !c.tumbling;
    if (reversing) c.gear = -1; else if (c.gear < 0) c.gear = 1;
    float wheelV = fabsf(vx), thrE = reversing ? brake : throttle;
    float ratio = c.gear > 0 ? S.gears[c.gear - 1] * S.fin : 3.2f * S.fin;
    float engRpm = wheelV / S.wheelR * ratio * 60 / (2 * PI);
    float launch = 1000 + thrE * (S.peak * 0.55f); if (onWheels && engRpm < launch && wheelV < 12) engRpm = lerpf(launch, engRpm, clampf(wheelV / 12, 0, 1));
    if (!onWheels) engRpm = lerpf(c.rpm, 1000 + thrE * S.redline * 0.95f, clampf(dt * 4, 0, 1));
    c.rpm = clampf(engRpm, 850, S.redline * 1.02f);
    if (c.shiftT > 0) c.shiftT -= dt;
    if (!reversing && c.shiftT <= 0 && onWheels) {
        if (c.rpm > S.redline * 0.94f && c.gear < S.ng) { c.gear++; c.shiftT = S.shift; }
        else if (c.gear > 1) { float lower = wheelV / S.wheelR * S.gears[c.gear - 2] * S.fin * 60 / (2 * PI); if (lower < S.redline * 0.72f && c.rpm < S.peak * 0.6f) { c.gear--; c.shiftT = S.shift * 0.6f; } }
    }
    c.revLimit = c.rpm >= S.redline; float kw = powerAt(S, c.rpm);
    c.nitroOn = in.nitro && c.nitro > 0 && throttle > 0.3f && !reversing;
    if (c.nitroOn) { kw *= 1.45f; c.nitro = tmax(0.0f, c.nitro - dt); }
    float drive = 0;
    if (reversing) { float rv = tmax(0.0f, -vx); drive = -brake * P.reverseAccel * clampf(1 - rv / P.reverseSpeed, 0, 1); brake = 0; }
    else if (c.shiftT <= 0 && !c.revLimit) drive = tmin(throttle * kw * 1000 / (S.mass * tmax(wheelV, 4.0f)), throttle * g * 1.6f);
    c.braking = brake > 0.1f || in.hand > 0.5f;
    float aero = S.drag / S.mass;   // decel = aero * v^2, set so each car tops out at its listed speed
    float brakeTotal = brake * P.brakeDecel * clampf(gripK, 0.55f, 1.3f), brakeF = brakeTotal * P.brakeBias, brakeR = brakeTotal * (1 - P.brakeBias);
    // ---- loads (per unit mass) with longitudinal load transfer
    float L = S.wheelbase, a = L * (1 - P.weightFront), b = L * P.weightFront;
    float Nf = tmax(g * P.weightFront - c.axPrev * P.loadTransfer, g * 0.08f), Nr = tmax(g * (1 - P.weightFront) + c.axPrev * P.loadTransfer, g * 0.08f);
    float capF = P.frontGrip * gripK * Nf, capR = P.rearGrip * gripK * Nr;
    float hb = clampf(in.hand, 0, 1); capR *= lerpf(1.0f, P.handbrakeGrip, hb);
    // ---- drift state: once the tail is out, steering and throttle set the drift ANGLE and the ARC directly
    c.hbTimer = hb > 0.3f ? 0.8f : tmax(0.0f, c.hbTimer - dt);
    float sIn = steerIn * c.driftDir;   // + = steering into the drift, - = countersteer
    float driftTarget = 0;
    if (c.drifting) {
        if (beta * c.driftDir > 3 * DEGR) { c.driftDir = -c.driftDir; sIn = -sIn; }   // flicked through to the other side
        // steering into the drift holds the angle; centre the wheel and it straightens out (and fires the exit boost)
        driftTarget = clampf(P.driftAngle * (0.25f + 0.75f * throttle) * (0.22f + 0.78f * clampf(sIn * 1.4f, 0, 1)) + sIn * P.driftSteerAngle, -P.maxDriftAngle, P.maxDriftAngle) * DEGR;
        bool settle = fabsf(beta) < P.driftExit * DEGR && driftTarget < (P.driftExit + 5) * DEGR;
        if (settle || speed < 5 || brake > 0.6f || reversing) {
            c.drifting = false; c.assistRamp = 0;
            // a clean exit out of a long drift fires a short boost (the longer the drift, the longer the boost)
            if (settle && speed > 8 && c.driftT > 0.8f) { c.boostT = tmin(0.35f + c.driftT * 0.22f, 1.4f); c.boostEvt = c.driftT; }
        }
    } else if (c.grounded && !c.tumbling && speed > 7 && !reversing && fabsf(beta) > P.driftEnter * DEGR && (c.hbTimer > 0 || fabsf(beta) > 2.5f * P.driftEnter * DEGR)) {
        c.drifting = true; c.driftDir = -sgnf(beta);
    }
    c.assistRamp = tmin(1.0f, c.assistRamp + dt * 2.5f);
    if (c.drifting && c.grounded) { c.driftT += dt; c.nitro = tmin(S.nitroCap, c.nitro + dt * 0.22f); } else if (!c.drifting) c.driftT = 0;
    if (c.inAir && !c.tumbling) c.nitro = tmin(S.nitroCap, c.nitro + dt * 0.3f);
    float boostA = 0; if (c.boostT > 0) { c.boostT -= dt; boostA = 7.0f * clampf(c.boostT * 3, 0, 1); }
    // ---- driven axle: drive limited by traction, wheelspin when demand exceeds it
    float tracLim = P.tractionLimit * (S.drive == 2 ? 1.3f : 1.0f), pov = P.powerOversteer * (S.drive == 0 ? 0.0f : S.drive == 2 ? 0.5f : 1.0f);
    float tracCap = (S.drive == 0 ? capF : capR) * tracLim, rearLong = drive, wheelspin = 0;
    if (fabsf(rearLong) > tracCap) { wheelspin = clampf((fabsf(rearLong) - tracCap) / tmax(tracCap, 0.1f), 0, 1); rearLong = sgnf(rearLong) * tracCap; }
    float usedR = (fabsf(rearLong) / tmax(tracLim, 0.01f)) * pov + brakeR * 0.8f + hb * P.handbrakeDecel * 0.5f;
    float latCapR = sqrtf(tmax(capR * capR - usedR * usedR, capR * capR * 0.04f));
    float latCapF = sqrtf(tmax(capF * capF - brakeF * brakeF * 0.6f, capF * capF * 0.1f));
    // ---- slip angles and lateral forces
    float vxs = tmax(fabsf(vx), 2.5f);
    float alphaF = atan2f(vy + a * c.yawRate, vxs) - delta * (vx >= 0 ? 1.0f : -1.0f), alphaR = atan2f(vy - b * c.yawRate, vxs);
    float fyF = -latCapF * tyreCurve(alphaF / (P.frontPeakSlip * DEGR), P.frontSlide, P.slideFalloff);
    float fyR = -latCapR * tyreCurve(alphaR / (P.rearPeakSlip * DEGR), P.rearSlide, P.slideFalloff);
    float tax = 0, tay = 0; bool assistPush = false, groundedAtStart = c.grounded;
    auto spinBody = [&](float h) { float wl = len(c.w); if (wl > 1e-5f) c.q = qnorm(qmul(qaxis(c.w * (1 / wl), wl * h), c.q)); };
    if (c.tumbling) {
        // ---- crash landing: sliding on the roof / side, rolling over, then flipping back onto the wheels
        c.tumbleTime += dt; c.drifting = false;
        vec3 n = c.grounded ? c.groundN : V(0, 1, 0); vec3 vt = c.v - n * dot(c.v, n); float vts = len(vt); vec3 F = V(0, 0, 0);
        if (c.grounded) {
            if (vts > 0.01f) F = vt * (-tmin(P.tumbleFriction, vts / dt) / vts);
            vec3 ax = c.w - n * dot(c.w, n); if (len(ax) < 0.5f) ax = cross(n, vt);
            c.w = mix(c.w, norm(ax) * tmin(vts * P.tumbleSpin, 8.0f), expo(3.0f, dt));
        }
        c.w = c.w * expf(-0.6f * dt);
        if (c.grounded && (vts < 9 || c.tumbleTime > 1.6f)) {
            vec3 by = c.up(); vec3 ax = cross(by, n); float sa = len(ax), ca = dot(by, n), ang = atan2f(sa, ca);
            vec3 axis = sa > 1e-3f ? ax * (1 / sa) : c.fwd() * -1.0f;
            c.w = mix(c.w, axis * tmin(P.rightingSpeed, ang * 6), expo(8, dt));
            if (ang < 0.12f) {
                c.tumbling = false; c.w = V(0, 0, 0);
                vec3 fb = c.fwd(), fp = fb - n * dot(fb, n); if (len(fp) > 0.05f) c.yaw = atan2f(-fp.x, -fp.z);
                c.prevN = n; c.surfW = V(0, 0, 0);
            }
        }
        spinBody(dt); c.yawRate = 0; c.axPrev = lerpf(c.axPrev, 0, expo(5, dt));
        sphereStep(c, world, orgX, orgZ, F, dt);
    } else if (c.grounded && c.drifting) {
        vec3 vdir = speed > 0.5f ? norm(fwd * vx + left * vy) : fwd; vec3 vleft = cross(up, vdir); float d = c.driftDir;
        delta = clampf(beta * 0.85f + steerIn * lock * 0.35f, -lock * 1.1f, lock * 1.1f);   // the front wheels point down the travel direction
        float curve = P.driftCurve * gripK * clampf(1 + sIn * P.driftSteerCurve, 0.15f, 2.0f) * (1 + hb * 0.35f);
        vec3 F = vleft * (d * curve);
        float push = tmin(throttle * kw * 1000 / (S.mass * tmax(speed, 4.0f)), throttle * g * 1.6f) * P.driftThrottle;
        float scrub = P.driftDrag * fabsf(sinf(beta)) + P.rollResist + aero * speed * speed + brake * P.brakeDecel + hb * P.handbrakeDecel;
        F += vdir * (push - tmin(scrub, speed / dt) + boostA * 0.5f);
        float velYawRate = d * curve / tmax(speed, 1.0f), err = wrapAngle(beta + d * driftTarget);
        c.yawRate = lerpf(c.yawRate, velYawRate + clampf(err * P.driftYawResponse, -4.0f, 4.0f), expo(10, dt));
        c.axPrev = lerpf(c.axPrev, dot(F, fwd), expo(10, dt)); tax = dot(F, fwd); tay = dot(F, left);
        wheelspin = tmax(wheelspin, throttle * 0.6f);
        sphereStep(c, world, orgX, orgZ, F, dt);
    } else if (c.grounded) {
        float sv = sgnf(vx);
        float resist = (brakeF + brakeR + hb * P.handbrakeDecel) + P.rollResist + (throttle < 0.05f && !reversing ? P.engineBrake : 0) + aero * vx * vx;
        float longAcc = rearLong - sv * tmin(resist, fabsf(vx) / dt);
        float ax = longAcc - fyF * sinf(delta), ay = fyF * cosf(delta) + fyR;
        vec3 F = fwd * (ax + (vx > 0 ? boostA : 0)) + left * ay;
        float slideAmt = smooth(4 * DEGR, 25 * DEGR, fabsf(beta));   // drift momentum: a slide keeps part of its speed
        if (speed > 1 && slideAmt > 0) { vec3 vdir = norm(fwd * vx + left * vy); float along = dot(F, vdir) - longAcc * dot(fwd, vdir); if (along < 0) F -= vdir * (along * P.driftMomentum * slideAmt); }
        float yawAcc = (a * fyF * cosf(delta) - b * fyR) / P.yawInertia - c.yawRate * P.yawDamping;
        yawAcc += steerIn * hb * P.handbrakeKick * smooth(4, 12, speed);   // handbrake + steer throws the tail out
        float over = fabsf(beta) - P.maxDriftAngle * DEGR; if (over > 0 && speed > 3) yawAcc += sgnf(beta) * over * P.spinGuard * 30.0f;
        c.yawRate += yawAcc * dt;
        // grip assist: the nose follows the steering up to a corner-g limit (past it you push wide), velocity follows the nose
        float assist = P.gripAssist * c.assistRamp * (1 - hb);
        if (assist > 0 && speed > 2 && vx > 0) {
            float rGeo = vx * tanf(delta) / L, rMax = P.cornerAccel * gripK / tmax(speed, 1.0f);
            assistPush = fabsf(rGeo) > rMax * 1.05f;
            c.yawRate = lerpf(c.yawRate, clampf(rGeo, -rMax, rMax), expo(assist * 18, dt));
            F -= left * (vy * P.sideGrip * assist);
        }
        float kin = P.lowSpeedBlend > 0 ? 1 - smooth(P.lowSpeedBlend * 0.5f, P.lowSpeedBlend, speed) : 0;   // walking pace: follow the wheels
        if (kin > 0) { c.yawRate = lerpf(c.yawRate, vx * tanf(delta) / L, kin); F -= left * (vy * 8.0f * kin); }
        if (speed < 0.3f && throttle < 0.05f && !reversing && brake < 0.05f) F -= (fwd * vx + left * vy) * 6.0f;
        c.axPrev = lerpf(c.axPrev, dot(F, fwd), expo(10, dt)); tax = dot(F, fwd); tay = dot(F, left);
        sphereStep(c, world, orgX, orgZ, F, dt);
    } else {
        // ---- airborne: the body rotates freely on all three axes
        if (!c.inAir) {
            c.inAir = true; c.flipAngle = 0; vec3 n = c.prevN;
            c.q = basisQ(norm(fwdFlat - n * dot(fwdFlat, n)), n);
            vec3 bx = c.right(), bf = c.fwd();
            vec3 wv = n * c.yawRate; vec3 sw = c.surfW; float swl = len(sw); if (swl > P.maxTakeoffSpin) sw = sw * (P.maxTakeoffSpin / swl);
            sw -= bf * (dot(sw, bf) * 0.65f);   // cresting a hill sideways shouldn't barrel-roll you: carry less roll than pitch
            wv += sw * P.flipCarry;
            float spdK = clampf(speed / 15.0f, 0, 1); vec3 tilt = cross(V(0, 1, 0), n);
            float pitchPart = dot(tilt, bx), rollPart = dot(tilt, bf);
            wv += bx * (P.lipPitch * tmax(0.0f, pitchPart - sinf(P.lipMin * DEGR)) * spdK);           // steep = backflip
            wv += bf * (P.lipRoll * sgnf(rollPart) * tmax(0.0f, fabsf(rollPart) - 0.05f) * spdK);       // tilted = barrel roll
            float wl = len(wv), cap = P.maxTakeoffSpin * 1.5f; if (wl > cap) wv = wv * (cap / wl);
            c.w = wv; c.dbgTakeoffW = V(dot(wv, bx), dot(wv, c.up()), dot(wv, bf));
        }
        float pitchIn = brake - (1 - throttle) * (1 - brake);   // gas = neutral, lift = nose down, brake = nose up
        vec3 bx = c.right(), by = c.up(), bz = c.fwd() * -1.0f;
        c.w += bx * (pitchIn * P.airPitchControl * dt);
        if (c.v.y < 0 && P.landAssist > 0) { vec3 ax = cross(by, V(0, 1, 0)); float sa = len(ax); if (sa > 1e-3f && by.y > 0.25f) c.w += ax * (1 / sa) * (P.landAssist * sa * dt); }
        c.w += bz * (steerIn * P.airRollControl * dt); c.w += by * (steerIn * P.airControl * dt);
        // flip assist: while a flip or roll is going, ease the spin rate so the car comes round to its wheels
        // right as it lands (within +-35%), so committed flips land and half-hearted ones still need a save
        float wl = len(c.w);
        if (P.flipAssist > 0 && wl > 2.0f && c.airT > 0.15f) {
            GroundHit gb; groundAt(world, orgX + c.p.x, orgZ + c.p.z, gb); float h0 = c.p.y - S.cgH - gb.h, vy = c.v.y;
            float tl = (vy + sqrtf(tmax(vy * vy + 2 * P.gravity * tmax(h0, 0.0f), 0.0f))) / P.gravity;
            if (tl > 0.12f && tl < 3.0f) {
                vec3 ax = c.w * (1 / wl), bp = by - ax * dot(by, ax), up0 = V(0, 1, 0) - ax * dot(V(0, 1, 0), ax);
                if (len(bp) > 0.2f && len(up0) > 0.2f) {
                    bp = norm(bp); up0 = norm(up0); float th = atan2f(dot(ax, cross(bp, up0)), dot(bp, up0)); if (th < 0) th += 2 * PI;
                    float want = th / tl; if (fabsf((th + 2 * PI) / tl - wl) < fabsf(want - wl)) want = (th + 2 * PI) / tl;
                    want = clampf(want, wl * (1 - 0.35f * P.flipAssist), wl * (1 + 0.35f * P.flipAssist));
                    c.w = c.w + ax * ((want - wl) * expo(4, dt));
                }
            }
        }
        c.w = c.w * expf(-P.airSpinDamp * dt);
        c.flipAngle += len(c.w) * dt;
        spinBody(dt); c.yawRate = c.w.y; c.axPrev = lerpf(c.axPrev, 0, expo(5, dt));
        sphereStep(c, world, orgX, orgZ, V(0, 0, 0), dt);
    }
    c.yaw = wrapAngle(c.yaw + c.yawRate * dt);
    if (groundedAtStart && !c.tumbling && !c.inAir) {   // on the wheels: body = heading + ground, and track how fast the ground turns under us
        c.surfW = mix(c.surfW, cross(c.prevN, up) * (1 / dt), expo(6, dt)); c.prevN = up;
        vec3 ff = fwdOfYaw(c.yaw); c.q = basisQ(norm(ff - up * dot(ff, up)), up); c.w = up * c.yawRate;
    }
    c.beta = beta; c.steer = -delta;
    // ---- the visual side: wheels on the ground, spinning; body pitch and roll on springs
    bool wheelsOn = c.grounded && !c.tumbling && !c.inAir; int down = 0; float skid = 0;
    float rearSpd = hb > 0.5f ? 0 : vx + (wheelsOn ? wheelspin * 25.0f * sgnf(drive) : throttle * 20.0f);
    float side = smooth(6 * DEGR, 22 * DEGR, fabsf(beta)) * smooth(3, 8, speed);
    for (int i = 0; i < 4; i++) {
        bool front = i < 2; vec3 wa = c.p + qrot(c.q, c.wheelLocal(i)); GroundHit gw; groundAt(world, orgX + wa.x, orgZ + wa.z, gw);
        float x = S.Ls + S.wheelR - (wa.y - gw.h) * gw.n.y; bool on = wheelsOn && x > -0.15f;
        c.contact[i] = on; if (on) down++;
        c.comp[i] = lerpf(c.comp[i], on ? clampf(x, 0, S.Ls) : 0.0f, expo(on ? 30.0f : 6.0f, dt));
        c.wheelRot[i] += (front ? vx : rearSpd) / S.wheelR * dt;
        bool drv = S.drive == 2 || (S.drive == 0 ? front : !front);
        float sl = front ? side * 0.6f + (assistPush ? 0.22f : 0) : side + (hb > 0.5f && speed > 3 ? 0.6f : 0);   // pushing wide squeals, but doesn't smoke
        if (drv) sl = tmax(sl, clampf((wheelspin - 0.25f) * 1.6f, 0, 1));
        c.slip[i] = on ? clampf(sl, 0, 1) : 0; skid += c.slip[i];
    }
    c.wheelsDown = down; c.skid = skid / 4;
    float tp = wheelsOn ? clampf(tax * 0.004f, -0.07f, 0.07f) : 0, tr = wheelsOn ? clampf(-tay * 0.0045f, -0.085f, 0.085f) : 0;
    c.pitchV += ((tp - c.pitchA) * 110 - c.pitchV * 13) * dt; c.pitchA += c.pitchV * dt;
    c.rollV += ((tr - c.rollA) * 110 - c.rollV * 13) * dt; c.rollA += c.rollV * dt;
    c.heaveV += (-c.heave * 170 - c.heaveV * 11) * dt; c.heave = clampf(c.heave + c.heaveV * dt, -0.28f, 0.2f);
    c.vq = qnorm(qmul(c.q, qmul(qaxis(V(1, 0, 0), c.pitchA), qaxis(V(0, 0, 1), c.rollA))));
    if (c.up().y < 0.2f) c.upsideT += dt; else c.upsideT = 0;
    c.lastHit += dt;
}
// footprint circles for bumping into things: three along the length
static void carCircles(const Car& c, vec3 out[3], float& r) {
    r = CARS[c.id].wid * 0.5f; float hl = CARS[c.id].len * 0.5f - r; vec3 f = c.fwd(); f.y = 0; f = norm(f);
    out[0] = c.p + f * hl; out[1] = c.p; out[2] = c.p - f * hl;
}
// returns the impact speed of the worst hit (for sounds and sparks)
static float collideStatic(Car& c, const World& w, double orgX, double orgZ) {
    vec3 cs[3]; float r; carCircles(c, cs, r); float worst = 0;
    int ccx = (int)floor((orgX + c.p.x) / CHUNK), ccz = (int)floor((orgZ + c.p.z) / CHUNK);
    for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
        auto it = w.chunks.find(ckey(ccx + dx, ccz + dz)); if (it == w.chunks.end() || it->second.lod != 0 || !it->second.data) continue; const ChunkData* d = it->second.data;
        float ox = (float)((ccx + dx) * (double)CHUNK - orgX), oz = (float)((ccz + dz) * (double)CHUNK - orgZ);
        for (int k = 0; k < 3; k++) {
            float px = cs[k].x - ox, pz = cs[k].z - oz; if (px < -12 || pz < -12 || px > CHUNK + 12 || pz > CHUNK + 12) continue;
            auto resolve = [&](float nx, float nz, float pen) {
                vec3 n = V(nx, 0, nz); c.p += n * pen; vec3 at = cs[k] - n * r; vec3 ra = at - c.p; vec3 vp = c.v + cross(c.w, ra); float vn = dot(vp, n); if (vn >= 0) return;
                float den = 1.0f / c.st.mass + dot(n, cross(c.invI(cross(ra, n)), ra)); float j = -(1.25f) * vn / den; c.applyImpulse(at, n * j);
                vec3 vt = vp - n * vn; float vtl = len(vt); if (vtl > 0.01f) { float jt = tmin(j * 0.3f, vtl * c.st.mass * 0.5f); c.applyImpulse(at, vt * (-jt / vtl)); }
                worst = tmax(worst, -vn);
            };
            for (const Circ& ci : d->circs) { float ddx = px - ci.x, ddz = pz - ci.z; float dd = ddx * ddx + ddz * ddz, rr = r + ci.r; if (dd >= rr * rr || dd < 1e-6f) continue; float l = sqrtf(dd); resolve(ddx / l, ddz / l, rr - l); }
            for (const Box2& b : d->boxes) {
                if (px < b.x0 - r || px > b.x1 + r || pz < b.z0 - r || pz > b.z1 + r) continue; if (c.p.y - 0.4f > b.y1) continue;
                float qx = clampf(px, b.x0, b.x1), qz = clampf(pz, b.z0, b.z1); float ddx = px - qx, ddz = pz - qz; float dd = ddx * ddx + ddz * ddz;
                if (dd > 1e-6f) { if (dd >= r * r) continue; float l = sqrtf(dd); resolve(ddx / l, ddz / l, r - l); }
                else { float e0 = px - b.x0, e1 = b.x1 - px, e2 = pz - b.z0, e3 = b.z1 - pz; float mn = tmin(tmin(e0, e1), tmin(e2, e3)); if (mn == e0) resolve(-1, 0, e0 + r); else if (mn == e1) resolve(1, 0, e1 + r); else if (mn == e2) resolve(0, -1, e2 + r); else resolve(0, 1, e3 + r); }
                carCircles(c, cs, r); px = cs[k].x - ox; pz = cs[k].z - oz;
            }
        }
    }
    if (worst > 1) c.lastHit = 0;
    return worst;
}
static float collideCars(Car& a, Car& b) {
    vec3 ca[3], cb[3]; float ra, rb; carCircles(a, ca, ra); carCircles(b, cb, rb); float worst = 0;
    if (fabsf(a.p.y - b.p.y) > 2.5f) return 0;
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) {
        vec3 d = ca[i] - cb[j]; d.y = 0; float l2 = d.x * d.x + d.z * d.z, rr = ra + rb; if (l2 >= rr * rr || l2 < 1e-6f) continue;
        float l = sqrtf(l2); vec3 n = d * (1.0f / l); float pen = rr - l; float ma = a.st.mass, mb = b.st.mass;
        a.p += n * (pen * mb / (ma + mb)); b.p -= n * (pen * ma / (ma + mb));
        vec3 at = (ca[i] + cb[j]) * 0.5f; vec3 r1 = at - a.p, r2 = at - b.p; vec3 vrel = (a.v + cross(a.w, r1)) - (b.v + cross(b.w, r2)); float vn = dot(vrel, n); if (vn >= 0) continue;
        float den = 1 / ma + 1 / mb + dot(n, cross(a.invI(cross(r1, n)), r1)) + dot(n, cross(b.invI(cross(r2, n)), r2)); float jm = -1.3f * vn / den;
        a.applyImpulse(at, n * jm); b.applyImpulse(at, n * -jm); worst = tmax(worst, -vn); a.lastHit = b.lastHit = 0;
    }
    return worst;
}

// ------------------------------------------------------------------ following a path (racers and traffic)
struct Path {
    std::vector<DP> p; std::vector<float> s;   // world points and the distance along to each
    void finish() { s.resize(p.size()); for (size_t i = 0; i < p.size(); i++) s[i] = i ? s[i - 1] + (float)sqrt((p[i].x - p[i - 1].x) * (p[i].x - p[i - 1].x) + (p[i].z - p[i - 1].z) * (p[i].z - p[i - 1].z)) : 0; }
    float length() const { return s.empty() ? 0 : s.back(); }
    // nearest index to a point, looking near a previous guess
    int nearest(double x, double z, int guess, int window) const {
        int n = (int)p.size(), best = tmin(tmax(guess, 0), n - 1); double bd = 1e30; int a = tmax(0, guess - window), b = tmin(n - 1, guess + window);
        for (int i = a; i <= b; i++) { double d = (p[i].x - x) * (p[i].x - x) + (p[i].z - z) * (p[i].z - z); if (d < bd) { bd = d; best = i; } } return best;
    }
    double d2(int i, double x, double z) const { return (p[i].x - x) * (p[i].x - x) + (p[i].z - z) * (p[i].z - z); }
    // on a loop, the end and the start are the same place: look across the seam too
    int nearestL(double x, double z, int guess, int window, bool loop) const {
        int i = nearest(x, z, guess, window); int n = (int)p.size(); if (!loop || n < 2 * window) return i;
        if (i > n - window - 2) { int j = nearest(x, z, 0, window); if (d2(j, x, z) < d2(i, x, z)) i = j; }
        else if (i < window + 2) { int j = nearest(x, z, n - 1, window); if (d2(j, x, z) < d2(i, x, z) - 1) i = j; }
        return i;
    }
    DP at(float dist) const { if (p.empty()) { DP z = { 0, 0 }; return z; } if (dist <= 0) return p[0]; if (dist >= s.back()) return p.back(); int lo = 0, hi = (int)s.size() - 1; while (hi - lo > 1) { int mi = (lo + hi) / 2; if (s[mi] <= dist) lo = mi; else hi = mi; } double t = (dist - s[lo]) / tmax(s[hi] - s[lo], 0.001f); DP r = { p[lo].x + (p[hi].x - p[lo].x) * t, p[lo].z + (p[hi].z - p[lo].z) * t }; return r; }
    // distance along the path of a point, using the segment around index i
    float project(double x, double z, int i) const {
        int n = (int)p.size(); if (n < 2) return 0; float best = s[tmin(tmax(i, 0), n - 1)]; double bd = 1e30;
        for (int k = tmax(0, i - 2); k < tmin(n - 1, i + 2); k++) { double dx = p[k + 1].x - p[k].x, dz = p[k + 1].z - p[k].z, l2 = dx * dx + dz * dz; double t = l2 > 1e-6 ? ((x - p[k].x) * dx + (z - p[k].z) * dz) / l2 : 0; t = t < 0 ? 0 : t > 1 ? 1 : t;
            double qx = p[k].x + dx * t - x, qz = p[k].z + dz * t - z, d = qx * qx + qz * qz; if (d < bd) { bd = d; best = s[k] + (float)(t * (s[k + 1] - s[k])); } }
        return best;
    }
};
// a driver for the path: steers to a point ahead and brakes for the corners it can see
struct Driver { int idx; float skill, lane, limit, stuckT; float wantSpeed; };
static CarInput drivePath(Car& c, Driver& d, const Path& path, double orgX, double orgZ, bool loop) {
    CarInput in = { 0, 0, 0, 0, false }; int n = (int)path.p.size(); if (n < 3) { in.brake = 1; return in; }
    double wx = orgX + c.p.x, wz = orgZ + c.p.z; d.idx = path.nearestL(wx, wz, d.idx, 40, loop);
    float spd = c.speed(), here = path.s[d.idx];
    float look = 7 + spd * 0.55f; DP tp = path.at(loop ? fmodf(here + look, path.length()) : here + look);
    // keep to a lane: offset to the right of the path direction
    DP ta = path.at(here + look - 2), tb = path.at(here + look + 2); double ddx = tb.x - ta.x, ddz = tb.z - ta.z, dl = sqrt(ddx * ddx + ddz * ddz) + 1e-6; double sx = -ddz / dl, sz = ddx / dl;
    double tx = tp.x + sx * d.lane, tz = tp.z + sz * d.lane;
    vec3 to = V((float)(tx - wx), 0, (float)(tz - wz)); vec3 f = c.fwd(); f.y = 0; f = norm(f); vec3 r = c.right(); r.y = 0; r = norm(r);
    float ang = atan2f(dot(to, r), dot(to, f)); in.steer = clampf(ang * 2.2f, -1, 1);
    // corner speed: look ahead for curvature
    float mu = c.st.grip * 1.15f * d.skill, target = d.limit; float brakeA = 8.5f * d.skill;
    for (float a = 8; a < 30 + spd * spd / (2 * brakeA); a += 6) {
        float sa = here + a; if (!loop && sa > path.length() - 8) break;
        DP p0 = path.at(sa - 6), p1 = path.at(sa), p2 = path.at(sa + 6);
        double ax = p1.x - p0.x, az = p1.z - p0.z, bx = p2.x - p1.x, bz = p2.z - p1.z; double la = sqrt(ax * ax + az * az) + 1e-6, lb = sqrt(bx * bx + bz * bz) + 1e-6;
        double cr = (ax * bz - az * bx) / (la * lb), dt = (ax * bx + az * bz) / (la * lb); float turn = fabsf(atan2f((float)cr, (float)dt)); float k = turn / 6.0f;
        if (k < 1e-4f) continue; float vmax = sqrtf(mu * G / k) * (1 + c.st.down * 0.0f); float allow = sqrtf(vmax * vmax + 2 * brakeA * (a - 6)); target = tmin(target, allow);
    }
    d.wantSpeed = target;
    if (spd < target - 1) in.throttle = 1; else if (spd > target + 2.5f) { in.brake = clampf((spd - target) / 8, 0.3f, 1); } else in.throttle = 0.3f;
    if (fabsf(ang) > 1.3f && spd > 8) { in.throttle = 0; in.brake = 0.5f; }
    if (fabsf(ang) > 2.0f && spd < 6) { in.throttle = 0; in.brake = 1; in.steer = -in.steer; }   // facing the wrong way: back up round
    in.nitro = c.st.nitroCap > 0 && fabsf(ang) < 0.08f && spd > 25 && target > spd + 15;
    return in;
}
