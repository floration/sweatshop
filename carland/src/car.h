// car.h - cars: the line-up, upgrades, the models (built by coach.h, volvo.h and vehicles.h), and the physics (a raycast-suspension rigid body
// with slip-angle tyres, an engine with a power curve and gears, aero, and collisions with the world and each other).
#pragma once
#include "world.h"

enum BodyStyle { BS_HATCH, BS_SEDAN, BS_PICKUP, BS_MUSCLE, BS_COUPE, BS_SUPER, BS_CAB,   // the cars
                 BS_BIKE, BS_VAN, BS_AMBO, BS_BOX, BS_SCHOOL, BS_BUS, BS_FIRE, BS_SEMI };   // and the rest (vehicles.h); from BS_BOX on they're heavy
struct CarSpec {
    const char* name; const char* blurb; int price;
    float mass, kw, redline, topKmh; int drive; float grip; int style; float len, wid, hgt, wheelR; int cyl; bool wing; vec3 paint;
};
static const CarSpec CARS[] = {
    { "PELLA HATCH",  "A tired little hatchback. Light, honest, slow.",              0,      1050, 78,  6800, 182, 0, 1.00f, BS_HATCH,  4.0f, 1.74f, 1.48f, 0.31f, 4, false, {0.85f, 0.82f, 0.74f} },
    { "CORVAN SEDAN", "Four doors, a willing engine and room for your mates.",       9000,   1320, 125, 6500, 212, 0, 1.03f, BS_SEDAN,  4.7f, 1.82f, 1.45f, 0.33f, 4, false, {0.05f, 0.28f, 0.3f} },
    { "MAKO PICKUP",  "A V8 truck. Heavy, tall, and it will push anything.",         14000,  1850, 195, 5800, 198, 1, 0.98f, BS_PICKUP, 5.3f, 1.95f, 1.85f, 0.40f, 8, false, {0.42f, 0.06f, 0.07f} },
    { "RASCA RALLY",  "All-wheel drive turbo hatch. Loves dirt, gravel and snow.",   26000,  1280, 205, 7500, 228, 2, 1.10f, BS_HATCH,  4.1f, 1.80f, 1.46f, 0.33f, 4, true,  {0.15f, 0.45f, 0.8f} },
    { "BRUTUS V8",    "Big block muscle. Straight lines and smoking tyres.",         38000,  1620, 330, 6600, 262, 1, 1.04f, BS_MUSCLE, 4.9f, 1.90f, 1.32f, 0.36f, 8, false, {0.04f, 0.2f, 0.18f} },
    { "KESTREL GT",   "A front-engined grand tourer with a sweet straight six.",     55000,  1380, 300, 7800, 284, 1, 1.12f, BS_COUPE,  4.5f, 1.88f, 1.28f, 0.35f, 6, true,  {0.75f, 0.08f, 0.1f} },
    { "VANTOR R",     "Twin-turbo, four-wheel drive, and very hard to embarrass.",   95000,  1480, 445, 8000, 316, 2, 1.18f, BS_COUPE,  4.6f, 1.96f, 1.26f, 0.36f, 6, true,  {0.05f, 0.05f, 0.06f} },
    { "ZEPHYR X",     "A twelve-cylinder wedge. The fastest thing on any road.",     240000, 1300, 720, 9000, 362, 1, 1.25f, BS_SUPER,  4.6f, 2.02f, 1.12f, 0.36f, 12, true, {0.8f, 0.76f, 0.66f} },
    // the working fleet: never race rivals, but you can own and drive them all (saves know vehicles by their place in this list: only add at the end)
    { "HORNET 750",   "A V-twin motorcycle. Leans, squirts through gaps, hates trucks.", 12000, 290, 62,  9200, 208, 1, 1.02f, BS_BIKE,  2.1f, 0.76f, 1.55f, 0.32f, 2, false, {0.5f, 0.05f, 0.05f} },
    { "CHECKER CAB",  "Meter's running. A tough old taxi with a big lazy six.",      6500,   1480, 112, 5600, 178, 1, 1.00f, BS_CAB,    4.9f, 1.86f, 1.52f, 0.34f, 6, false, {0.9f, 0.62f, 0.07f} },
    { "PARCEL VAN",   "A walk-in delivery van. Tall, boxy and always late.",         7500,   2600, 135, 5000, 152, 1, 0.94f, BS_VAN,    5.6f, 2.05f, 2.45f, 0.38f, 6, false, {0.33f, 0.19f, 0.09f} },
    { "AMBULANCE",    "Quick for its size. H runs the siren, and traffic pulls over.", 24000, 3200, 260, 5200, 188, 1, 1.02f, BS_AMBO,  6.0f, 2.10f, 2.70f, 0.40f, 8, false, {0.88f, 0.86f, 0.8f} },
    { "MULE BOX TRUCK", "Moves houses, one box at a time.",                          16000,  5600, 230, 3800, 138, 1, 0.88f, BS_BOX,    7.4f, 2.35f, 3.25f, 0.47f, 6, false, {0.06f, 0.3f, 0.32f} },
    { "SCHOOL BUS",   "Ten metres of yellow. Nobody argues with it.",                18000,  7600, 260, 3200, 128, 1, 0.84f, BS_SCHOOL, 10.0f, 2.45f, 3.05f, 0.50f, 6, false, {0.92f, 0.55f, 0.05f} },
    { "CITY BUS",     "The downtown express, and you decide where it stops.",        22000,  9600, 300, 3000, 122, 1, 0.84f, BS_BUS,    11.4f, 2.50f, 3.05f, 0.50f, 6, false, {0.05f, 0.3f, 0.22f} },
    { "LADDER 9",     "A fire engine. 13 tons, a siren on H, and right of way.",     60000,  13000, 520, 3000, 142, 1, 0.86f, BS_FIRE,  9.8f, 2.50f, 3.15f, 0.54f, 8, false, {0.55f, 0.04f, 0.035f} },
    { "LONGHAUL 18",  "An eighteen wheeler. The trailer follows. Mostly.",           75000,  15000, 600, 2800, 148, 1, 0.84f, BS_SEMI,  7.0f, 2.50f, 3.35f, 0.52f, 8, false, {0.08f, 0.16f, 0.42f} },
};
static const int NCARS = sizeof CARS / sizeof CARS[0], NRACE = 8;   // the first eight are the racers
static inline bool isHeavy(int id) { return CARS[id].style >= BS_BOX; }
static inline bool isSpecial(int id) { return CARS[id].style >= BS_BIKE; }
static inline float noseOf(int id) { return CARS[id].len / 2; }
static const float HITCH_Z = 2.2f, HITCH_Y = 1.15f, TRAIL_L = 8.76f, TRAIL_BACK = 10.2f, TRAIL_FRONT = 0.9f;   // the eighteen wheeler: the hitch behind the cab's middle, its height, then hitch to axles, to the back doors, and the overhang in front
static inline float tailOf(int id) { return CARS[id].style == BS_SEMI ? HITCH_Z + TRAIL_BACK : CARS[id].len / 2; }   // from the middle to the very back, trailer and all
static float wheelbaseOf(const CarSpec& s);   // vehicles.h
enum Upg { UP_ENGINE, UP_TIRES, UP_WEIGHT, UP_GEARBOX, UP_NITRO, UP_COUNT };
static const char* UPG_NAME[UP_COUNT] = { "ENGINE", "TYRES", "WEIGHT", "GEARBOX", "NITRO" };
static const char* UPG_DESC[UP_COUNT] = { "+15% power a level", "+7% grip a level", "-5% weight a level", "+4% top speed, quicker shifts", "+3.5 s of nitrous a level (SHIFT)" };
static int upgCost(int car, int u, int level) { int base = tmax(6000, CARS[car].price); static const float K[4] = { 0, 0.12f, 0.24f, 0.42f }; float k = K[tmin(level, 3)]; if (u == UP_NITRO) k *= 1.3f; return ((int)(base * k) / 50) * 50; }
static const vec3 PAINTS[] = { {0.85f,0.82f,0.74f}, {0.92f,0.92f,0.92f}, {0.08f,0.08f,0.09f}, {0.55f,0.56f,0.58f}, {0.75f,0.08f,0.1f}, {0.95f,0.35f,0.05f}, {0.95f,0.8f,0.1f}, {0.3f,0.7f,0.15f},
                               {0.05f,0.35f,0.2f}, {0.1f,0.55f,0.75f}, {0.12f,0.2f,0.55f}, {0.4f,0.12f,0.55f}, {0.95f,0.4f,0.6f}, {0.45f,0.3f,0.18f}, {0.2f,0.85f,0.8f}, {0.7f,0.6f,0.4f} };
static const int NPAINTS = sizeof PAINTS / sizeof PAINTS[0];

static const vec3 COP_PAINT = { 0.035f, 0.04f, 0.055f };   // nobody else can buy this black: a car in it gets the police's white doors and lettering
// the setup: choices, not upgrades. 0 is always how it left the factory
enum Setup { ST_TYRE, ST_DIFF, ST_TRAIN, ST_FINAL, ST_ECU, ST_SPRING, ST_HEIGHT, ST_BRAKE, ST_COUNT };
static const char* SETUP_NAME[ST_COUNT] = { "TYRE COMPOUND", "DIFFERENTIAL", "DRIVETRAIN", "FINAL DRIVE", "ENGINE MAP", "SPRINGS", "RIDE HEIGHT", "BRAKE BIAS" };
static const int SETUP_N[ST_COUNT] = { 4, 4, 4, 3, 3, 4, 3, 3 };
static const char* SETUP_OPT[ST_COUNT][4] = { { "STREET", "SPORT", "ALL-TERRAIN", "WINTER" }, { "FACTORY", "OPEN", "LIMITED SLIP", "LOCKED" }, { "FACTORY", "FRONT WHEEL", "REAR WHEEL", "ALL WHEEL" }, { "FACTORY", "SHORT", "LONG", "" },
    { "FACTORY", "TORQUE", "TOP END", "" }, { "FACTORY", "SOFT", "SPORT", "RACE" }, { "FACTORY", "LOWERED", "RAISED", "" }, { "FACTORY", "FORWARD", "REARWARD", "" } };
static const char* SETUP_DESC[ST_COUNT] = { "sport for dry roads, all-terrain for dirt, winter for snow", "open spins the light wheel, locked drives both but resists turning", "which wheels the engine turns", "short pulls harder, long goes faster",
    "pull low down, or power near the redline", "soft soaks up bumps, race keeps it flat", "low corners flatter, high clears rough ground", "forward is stable, rearward turns in under braking" };
static const float SETUP_COST[ST_COUNT] = { 0.03f, 0.05f, 0.18f, 0.04f, 0.04f, 0.05f, 0.02f, 0.01f };
struct Tune { int up[UP_COUNT] = {}; int set[ST_COUNT] = {}; };
static inline int setOf(const Tune& t, int k) { return t.set[k] < 0 || t.set[k] >= SETUP_N[k] ? 0 : t.set[k]; }
static int setupCost(int car, int k) { return tmax(50, (int)(tmax(6000, CARS[car].price) * SETUP_COST[k]) / 50 * 50); }
// the parts that wear and break, each 1 (new) down to 0 (finished). The tyres are in the wheels' order
enum Part_ { PT_ENGINE, PT_RADIATOR, PT_GEARBOX, PT_STEER, PT_SUSP, PT_BRAKES, PT_TYRE, PT_COUNT = PT_TYRE + 4 };
static const char* PART_NAME[PT_COUNT] = { "ENGINE", "RADIATOR", "GEARBOX", "STEERING", "SUSPENSION", "BRAKES", "TYRE FRONT LEFT", "TYRE FRONT RIGHT", "TYRE REAR LEFT", "TYRE REAR RIGHT" };
static const float PART_COST[PT_COUNT] = { 0.10f, 0.03f, 0.06f, 0.03f, 0.05f, 0.03f, 0.01f, 0.01f, 0.01f, 0.01f };   // of the car's price, for a whole new one
// what the weather has done to the ground: all 0..1 (weather.h moves these)
struct Ground { float wet, snow, flood; };
static Ground g_gnd;
static float puddleN(double X, double Z) {   // surface.glsl has the same sum, so the water you see is the water you hit
    double x = X - floor(X / 8192.0) * 8192.0, z = Z - floor(Z / 8192.0) * 8192.0;
    return (float)(0.5 + 0.4 * sin(x * 0.11 + 1.3 * sin(z * 0.07)) * sin(z * 0.13 + 1.7 * sin(x * 0.05)) + 0.1 * sin(x * 0.31 + z * 0.23));
}
static float puddleAt(double X, double Z, float flat) { if (g_gnd.flood <= 0.01f || flat < 0.985f) return 0; float e = 1.02f - 0.62f * g_gnd.flood; return clampf((puddleN(X, Z) - e) / 0.2f, 0, 1); }
struct CarStats { float lsd, spring, damp, arb, bias, lowEnd; int tyre; float mass, kw, redline, peak, gears[6], fin, drag, down, grip, cgH, wheelbase, track, wheelR, Ls, k, c, steerMax, brake, nitroCap; int drive, ng; vec3 I; float shift, brakeK, trL; bool bike; };   // brakeK: trucks stop slower. trL: hitch to trailer axles, 0 for no trailer
static CarStats statsFor(int id, const Tune& t) {
    const CarSpec& s = CARS[id]; CarStats o; memset(&o, 0, sizeof o);
    o.mass = s.mass * (1 - 0.05f * t.up[UP_WEIGHT]); o.kw = s.kw * (1 + 0.15f * t.up[UP_ENGINE]); o.redline = s.redline; o.peak = s.redline * 0.86f;
    o.grip = s.grip * (1 + 0.07f * t.up[UP_TIRES]); o.drive = s.drive; o.wheelR = s.wheelR; o.cgH = s.style == BS_PICKUP ? 0.62f : s.style == BS_SUPER ? 0.4f : 0.48f;
    o.wheelbase = wheelbaseOf(s); o.track = s.wid - 0.16f; o.Ls = s.style == BS_PICKUP ? 0.36f : 0.28f; o.brakeK = 1;
    if (s.style >= BS_BIKE) { bool heavy = s.style >= BS_BOX; o.bike = s.style == BS_BIKE; o.cgH = o.bike ? 0.5f : heavy ? 0.92f : 0.66f; o.track = o.bike ? 0.04f : s.wid - 0.28f; if (heavy) { o.Ls = 0.36f; o.brakeK = 0.62f; } if (s.style == BS_SEMI) o.trL = TRAIL_L; }
    float top = s.topKmh / 3.6f * (1 + 0.04f * t.up[UP_GEARBOX]) * (1 + 0.04f * t.up[UP_ENGINE]);
    o.drag = o.kw * 1000 * 0.82f / (top * top * top); o.down = o.mass * 9.81f * 0.35f / (60.0f * 60.0f) * (s.wing ? 1.6f : 1.0f);
    static const float G6[6] = { 3.4f, 2.15f, 1.55f, 1.2f, 0.98f, 0.82f }; o.ng = 6; for (int i = 0; i < 6; i++) o.gears[i] = G6[i];
    o.fin = (o.redline * 2 * PI / 60 * o.wheelR) / (top * 1.06f * o.gears[5]);
    float x0 = o.Ls * 0.38f; o.k = o.mass * 9.81f / 4 / x0; o.c = 2 * 0.42f * sqrtf(o.k * o.mass / 4);
    {   // the setup
        static const float LSD[4] = { 1.6f, 1, 4, 99 }, SPR[4] = { 1, 0.65f, 1.5f, 2.4f }, FIN[3] = { 1, 1.16f, 0.9f }, BIAS[3] = { 0, 0.09f, -0.12f }; int h = setOf(t, ST_HEIGHT), dr = setOf(t, ST_TRAIN), ec = setOf(t, ST_ECU);
        o.lsd = LSD[setOf(t, ST_DIFF)]; o.spring = SPR[setOf(t, ST_SPRING)]; o.damp = setOf(t, ST_SPRING) == 1 ? 0.8f : 1.0f; o.arb = o.spring * (h == 1 ? 1.25f : h == 2 ? 0.75f : 1.0f); o.bias = BIAS[setOf(t, ST_BRAKE)]; o.tyre = setOf(t, ST_TYRE);
        if (dr && !o.bike) o.drive = dr - 1; o.fin *= FIN[setOf(t, ST_FINAL)]; o.peak *= ec == 1 ? 0.82f : ec == 2 ? 1.07f : 1.0f; o.kw *= ec == 1 ? 0.97f : ec == 2 ? 1.03f : 1.0f; o.lowEnd = ec == 1 ? 0.12f : ec == 2 ? -0.08f : 0.0f;
        if (h == 1) { o.cgH -= 0.04f; o.grip *= 1.015f; } if (h == 2) { o.cgH += 0.08f; o.grip *= 0.985f; }
    }
    o.I = V(o.mass / 12 * (s.hgt * s.hgt + s.len * s.len), o.mass / 12 * (s.wid * s.wid + s.len * s.len), o.mass / 12 * (s.wid * s.wid + s.hgt * s.hgt)) * 1.25f;
    o.steerMax = 0.62f; o.brake = o.mass * 9.81f * 1.15f; o.nitroCap = 2.5f + 3.5f * t.up[UP_NITRO]; o.shift = 0.22f - 0.04f * t.up[UP_GEARBOX];   // everyone has a little nitro; drifting, air and stunts refill it
    return o;
}
static int perfIndex(int id, const Tune& t) {
    CarStats s = statsFor(id, t); float pw = s.kw / (s.mass / 1000); float top = CARS[id].topKmh * (1 + 0.04f * t.up[UP_GEARBOX]) * (1 + 0.04f * t.up[UP_ENGINE]);
    float pi = 100 + (sqrtf(pw) - 7) * 44 + (s.grip - 1) * 650 + (top - 180) * 1.3f + t.up[UP_NITRO] * 22 + (s.drive == 2 ? 25 : 0);
    return (int)clampf(pi, 100, 999);
}
static const char* piClass(int pi) { return pi < 300 ? "D" : pi < 450 ? "C" : pi < 600 ? "B" : pi < 750 ? "A" : pi < 900 ? "S" : "X"; }

// ------------------------------------------------------------------ models
struct Axle { float z; bool dual; int src; bool trailer; };   // src: which of the four physical wheels it copies the spin and bounce of (0 front, 2 back)
struct CarModel { std::vector<Vtx> body, wheel; size_t tailA, tailB, headA, headB; float len, wid, hgt, wheelR, track, wheelbase; float wheelX = 0;
    std::vector<Vtx> trailer, rider; size_t trTailA = 0, trTailB = 0; std::vector<Axle> axles; float dualX = 0; bool bike = false;
    std::vector<CarModel> lo; bool tint = false; };   // vehicles.h: no axles listed means the usual four wheels
// what each upgrade level bolts onto the car, so you can see what you're buying
static const char* UPG_LOOK[UP_COUNT][3] = {
    { "bonnet vents and twin exhausts", "a bonnet scoop", "a supercharger through the bonnet and quad exhausts" },
    { "wider tyres on alloy wheels", "fatter tyres on gold mesh wheels", "the fattest tyres on black race wheels" },
    { "a carbon bonnet", "a carbon roof", "a carbon boot and wing" },
    { "a front splitter", "a rear diffuser", "a big rear wing" },
    { "twin bonnet stripes", "stripes over the roof and boot", "side stripes" },
};
#include "vehicles.h"
static const char* upgLook(int id, int u, int level) { return CARS[id].style == BS_BIKE ? UPG_LOOK_BIKE[u][level] : isSpecial(id) ? UPG_LOOK_BIG[u][level] : UPG_LOOK[u][level]; }
#include "coach.h"
#include "volvo.h"
// Every car comes in three levels of detail: the full thing, one for across the street, one for far off (m.lo).
// share: no liveries or stripes, so the model can serve every colour: its painted corners are marked in pad (1 the
// paint, 2 the dark of a panel gap) and drawCar puts each car's own colour on them.
static void buildCarModel(int id, vec3 paint, const Tune& tn, CarModel& m, bool share = false) {
    if (isSpecial(id)) { buildVehicle(id, paint, tn, m); m.lo.clear(); if (m.bike) return; CarModel same = m; for (int lod = 1; lod < 3; lod++) { CarModel o = same; o.wheel.clear(); truckWheel(o.wheel, o.wheelR, o.dualX - 0.03f, tn.up[UP_TIRES], lod); m.lo.push_back(o); } return; }   /* the big ones only have lighter wheels: they have a lot of them */
    const CarSpec& s = CARS[id]; bool volvo = s.style == BS_SEDAN || s.style == BS_CAB; m.lo.assign(2, CarModel());
    for (int lod = 0; lod < 3; lod++) { CarModel& o = lod ? m.lo[lod - 1] : m; if (volvo) buildVolvo(id, paint, tn, o, lod); else buildCoach(id, paint, tn, o, lod); o.len = s.len; o.wid = s.wid; o.hgt = s.hgt; o.wheelR = s.wheelR; o.track = s.wid - 0.16f; o.wheelbase = s.len * 0.6f;
        if (!share) continue; C3 p = colv(paint), g = col3(paint.x * 0.13f, paint.y * 0.13f, paint.z * 0.13f); auto mark = [&](std::vector<Vtx>& vs) { for (Vtx& v : vs) if (v.m == 10 && v.r == p.r && v.g == p.g && v.b == p.b) v.pad = 1; else if (v.m == 13 && v.r == g.r && v.g == g.g && v.b == g.b) v.pad = 2; }; mark(o.body); mark(o.wheel); }
    m.tint = share;
}
#if 0
static void buildCarModelProc(int id, vec3 paint, const Tune& tn, CarModel& m) {
    const CarSpec& s = CARS[id]; m.body.clear(); m.wheel.clear(); MB mb; mb.v = &m.body;
    int uE = tn.up[UP_ENGINE], uT = tn.up[UP_TIRES], uW = tn.up[UP_WEIGHT], uG = tn.up[UP_GEARBOX], uN = tn.up[UP_NITRO];
    float L = s.len, W = s.wid, r = s.wheelR; m.len = L; m.wid = W; m.hgt = s.hgt; m.wheelR = r; m.track = W - 0.16f; m.wheelbase = L * 0.6f;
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
    C3 pc = colv(paint), dark = col3(0.06f, 0.06f, 0.07f), trim = col3(0.12f, 0.12f, 0.13f), chrome = col3(0.82f, 0.83f, 0.86f), carbon = col3(0.055f, 0.058f, 0.065f);
    float lum = paint.x * 0.3f + paint.y * 0.59f + paint.z * 0.11f; C3 stripe = lum > 0.72f && uW == 0 ? col3(0.07f, 0.07f, 0.08f) : col3(0.95f, 0.95f, 0.93f);
    float hw = W / 2; const float crown = 0.035f, sh = 0.12f; bool mid = s.style == BS_SUPER, pick = s.style == BS_PICKUP;
    (void)crown; (void)sh;
    // ---- the lower body: a rounded hull lofted nose to tail through eight stations with a superellipse cross-section.
    // It's narrower than the car: separate teardrop fenders stand out from it, 1940s style.
    struct Sta { float z, yb, yt, k; };
    const int NS = 8, NR = 16;
    float z3 = tmin(zcb, L - 0.32f), z2 = tmin(0.2f * L, zw - 0.12f), z5 = z3 + (L - z3) * 0.5f, tailY = (mid || s.style == BS_COUPE) ? deck - 0.2f : deck - 0.1f;
    Sta S[NS] = { { 0, bottom + 0.1f, nose - 0.06f, 0.46f }, { 0.07f * L, bottom + 0.02f, nose, 0.7f }, { z2, bottom, lerpf(nose, belt, 0.55f), 0.8f }, { zw, bottom, belt, 0.84f },
                  { z3, bottom, s.style == BS_HATCH ? deck : belt, 0.86f }, { z5, bottom + 0.02f, deck, 0.8f }, { L - 0.14f, bottom + 0.07f, tailY, 0.62f }, { L, bottom + 0.14f, tailY - 0.12f, 0.4f } };
    const float SE = 2.0f / 3.2f;   // the superellipse's 2/n: boxy-round
    auto sp = [&](float c) { return c < 0 ? -powf(-c, SE) : powf(c, SE); };
    auto spN = [&](float c) { return c < 0 ? -powf(-c, 2 - SE) : powf(c, 2 - SE); };
    auto ringOf = [&](const Sta& t, int si, vec3* o, vec3* nn) { float w = hw * t.k, zz = Z(t.z), yc = (t.yb + t.yt) * 0.5f, hh = tmax((t.yt - t.yb) * 0.5f, 0.02f);
        float nz = si == 0 ? -0.8f : si == 1 ? -0.35f : si == NS - 1 ? 0.8f : si == NS - 2 ? 0.4f : 0.0f;
        for (int j = 0; j < NR; j++) { float a = -PI / 2 + j * 2 * PI / NR, ca = cosf(a), sa = sinf(a); o[j] = V(w * sp(ca), yc + hh * sp(sa), zz); nn[j] = norm(norm(V(spN(ca) / w, spN(sa) / hh, 0)) + V(0, 0, nz)); } };
    for (int i = 0; i < NS - 1; i++) { vec3 A[NR], B[NR], NA[NR], NB[NR]; ringOf(S[i], i, A, NA); ringOf(S[i + 1], i + 1, B, NB);
        bool cf = (i >= 1 && i < 3 && uW >= 1) || (i >= 4 && uW >= 3 && !pick);
        for (int e = 0; e < NR; e++) { int f = (e + 1) % NR; bool bot = e <= 1 || e >= NR - 2, top = e >= 6 && e <= 9;
            mb.quadS(A[e], A[f], B[f], B[e], NA[e], NA[f], NB[f], NB[e], bot ? dark : (top && cf) ? carbon : pc, bot ? 13 : 10); } }
    for (int cap = 0; cap < 2; cap++) { int si = cap ? NS - 1 : 0; const Sta& t = S[si]; vec3 o[NR], nn[NR]; ringOf(t, si, o, nn); vec3 cc = V(0, (t.yb + t.yt) * 0.5f, Z(t.z)), n = V(0, 0, cap ? 1.0f : -1.0f);
        for (int e = 0; e < NR; e++) mb.tri(cc, o[e], o[(e + 1) % NR], n, pc, 10); }
    auto stAt = [&](float zf, int fld) { for (int i = 0; i < NS - 1; i++) if (zf <= S[i + 1].z || i == NS - 2) { float u = clampf((zf - S[i].z) / tmax(S[i + 1].z - S[i].z, 0.01f), 0, 1); return fld == 1 ? lerpf(S[i].k, S[i + 1].k, u) : fld == 2 ? lerpf(S[i].yb, S[i + 1].yb, u) : lerpf(S[i].yt, S[i + 1].yt, u); } return 0.0f; };
    auto surfY = [&](float zf, float x) { float w = hw * stAt(zf, 1), yt = stAt(zf, 0), yb = stAt(zf, 2), hh = (yt - yb) * 0.5f; float q = clampf(fabsf(x) / w, 0, 0.98f); return yb + hh + hh * powf(1 - powf(q, 3.2f), 1 / 3.2f) + 0.008f; };
    auto hullX = [&](float zf, float y) { float w = hw * stAt(zf, 1), yt = stAt(zf, 0), yb = stAt(zf, 2), hh = (yt - yb) * 0.5f; float q = clampf(fabsf(y - (yb + hh)) / tmax(hh, 0.01f), 0, 0.99f); return w * powf(1 - powf(q, 3.2f), 1 / 3.2f); };
    auto disc = [&](vec3 c, float rad, vec3 n, C3 col, u8 mt) { vec3 a = norm(cross(n, fabsf(n.y) > 0.9f ? V(1, 0, 0) : V(0, 1, 0))), b = cross(n, a); const int K = 14;
        for (int k = 0; k < K; k++) { float a0 = k * 2 * PI / K, a1 = (k + 1) * 2 * PI / K; mb.tri(c, c + (a * cosf(a0) + b * sinf(a0)) * rad, c + (a * cosf(a1) + b * sinf(a1)) * rad, n, col, mt); } };
    auto topStrip = [&](float x0, float x1, float za, float zb, C3 col, u8 mt) {   // a band laid on the bonnet or boot, za..zb measured from the nose
        int n = tmax(1, (int)((zb - za) / 0.25f));
        for (int i = 0; i < n; i++) { float a = za + (zb - za) * i / n, b = za + (zb - za) * (i + 1) / n;
            vec3 p0 = V(x0, surfY(a, x0), Z(a)), p1 = V(x1, surfY(a, x1), Z(a)), p2 = V(x1, surfY(b, x1), Z(b)), p3 = V(x0, surfY(b, x0), Z(b));
            vec3 nn = norm(cross(p1 - p0, p3 - p0)); if (nn.y < 0) nn = -nn; mb.quadN(p0, p1, p2, p3, nn, col, mt); } };
    // ---- teardrop fenders: a pontoon at the front that sweeps back into the doors with the headlamp in its nose, and a
    // rounded one at the back carrying the tail lamp (skirted over the wheel on the big cruisers)
    float fa = L * 0.2f, ra = L * 0.8f, fw = clampf(W * 0.16f, 0.24f, 0.34f), fxc = hw + 0.03f - fw;
    float fTop = tmax(2 * r + 0.14f, belt - ((mid || s.style == BS_COUPE) ? 0.03f : 0.1f)), fyc = r + 0.06f, fh = tmax(0.16f, fTop - fyc);
    bool skirt = s.style == BS_SEDAN || s.style == BS_MUSCLE || mid;
    vec3 lampP[2][2]; float lampR[2] = { 0, 0 };   // [front/back][side]: where the round lamps go, and their radius
    auto fender = [&](float zs, float ze, float zc, bool front) {
        static const float U[11] = { 0, 0.02f, 0.05f, 0.1f, 0.18f, 0.3f, 0.45f, 0.6f, 0.75f, 0.9f, 1 }; const int NA = 8;
        auto prof = [&](float u) { float v = front ? u : 1 - u; return v < 0.24f ? 0.55f + 0.45f * sinf(v / 0.24f * PI / 2) : v < 0.62f ? 1.0f : lerpf(1.0f, 0.08f, smooth(0.62f, 1.0f, v)); };
        for (int sd = -1; sd <= 1; sd += 2) { float f = (float)sd; vec3 P[11][NA + 1], Nn[11][NA + 1];
            for (int i = 0; i < 11; i++) { float u = U[i], z = zs + (ze - zs) * u, p = prof(u), w = fw * p, h = fh * p;
                float nz = -clampf((prof(tmin(u + 0.01f, 1.0f)) - prof(tmax(u - 0.01f, 0.0f))) / (0.02f * (ze - zs)) * 0.25f, -1.2f, 1.2f);
                float dz = z - zc, ar = r + 0.07f, yLow = bottom + 0.06f;
                if (fabsf(dz) < ar) yLow = (!front && skirt) ? r * 0.62f : r + 0.8f * sqrtf(ar * ar - dz * dz);
                yLow = tmin(yLow, fyc); float zz = Z(z);
                P[i][0] = V(f * (fxc + w), yLow, zz); Nn[i][0] = norm(V(f, 0, nz));
                for (int j = 0; j < NA; j++) { float a = PI * j / (NA - 1), ca = cosf(a), sa = sinf(a); P[i][j + 1] = V(f * (fxc + w * sp(ca)), fyc + h * sp(sa), zz); Nn[i][j + 1] = norm(norm(V(f * spN(ca) / fw, spN(sa) / fh, 0)) + V(0, 0, nz)); } }
            for (int i = 0; i < 10; i++) for (int j = 0; j < NA; j++) mb.quadS(P[i][j], P[i][j + 1], P[i + 1][j + 1], P[i + 1][j], Nn[i][j], Nn[i][j + 1], Nn[i + 1][j + 1], Nn[i + 1][j], pc, 10);
            int ce = front ? 0 : 10; float zz = P[ce][1].z, w0 = fw * prof(U[ce]), h0 = fh * prof(U[ce]); vec3 C = V(f * fxc, fyc, zz), cn = V(0, 0, front ? -1.0f : 1.0f);   // the blunt end: a chrome bezel and the lamp
            for (int j = 0; j < NA; j++) mb.tri(C, P[ce][j], P[ce][j + 1], cn, pc, 10);
            float lr = tmin(w0, h0) * 0.62f; vec3 lc = V(f * fxc, fyc + h0 * 0.3f, zz + cn.z * 0.006f); disc(lc, lr * 1.22f, cn, chrome, 12);
            lampP[front ? 0 : 1][sd > 0] = lc + cn * 0.006f; lampR[front ? 0 : 1] = lr; }
    };
    fender(0.03f * L, tmin(fa + r + 0.95f, z3 - 0.2f), fa, true);
    float rzs = tmax(ra - r - 0.8f, zw + 0.4f), rze = L - 0.04f; fender(rzs, rze, ra, false);
    if (s.wing) for (int sd = -1; sd <= 1; sd += 2) {   // the sporty ones grow tail fins off the rear fenders
        float f = (float)sd, x = f * (fxc + fw * 0.1f), z0 = rzs + (rze - rzs) * 0.4f, z1 = rze - 0.02f, y0 = fyc + fh * 0.92f, y1 = y0 + (mid ? 0.16f : 0.24f);
        mb.tri(V(x, y0, Z(z0)), V(x, y0 - 0.06f, Z(z1)), V(x, y1, Z(z1)), V(f, 0, 0), pc, 10);
        mb.quadN(V(x, y1, Z(z1)), V(x, y0 - 0.06f, Z(z1)), V(x, y0 - 0.06f, Z(z1) + 0.02f), V(x, y1, Z(z1) + 0.02f), V(0, 0, 1), chrome, 12);
        mb.quadN(V(x - 0.012f, y0, Z(z0)), V(x - 0.012f, y1, Z(z1)), V(x + 0.012f, y1, Z(z1)), V(x + 0.012f, y0, Z(z0)), norm(V(0, 1, 0.4f)), chrome, 12); }
    // ---- chrome side spears, mirrors, side stripes
    for (int sd = -1; sd <= 1; sd += 2) { float f = (float)sd, sy = belt - 0.16f, za = fa + r + 0.5f, zb = ra - r - 0.4f;
        if (zb > za + 0.3f) { float xa = hullX(za, sy) + 0.01f, xb = hullX(zb, sy) + 0.01f; mb.quadN(V(f * xa, sy, Z(za)), V(f * xb, sy, Z(zb)), V(f * xb, sy + 0.035f, Z(zb)), V(f * xa, sy + 0.035f, Z(za)), V(f, 0, 0), chrome, 12);
            if (uN >= 3) mb.quadN(V(f * xa, sy - 0.11f, Z(za)), V(f * xb, sy - 0.11f, Z(zb)), V(f * xb, sy - 0.04f, Z(zb)), V(f * xa, sy - 0.04f, Z(za)), V(f, 0, 0), stripe, 10); }
        float mx = hullX(zw + 0.2f, belt) * 0.92f; mb.box(f * mx, Z(zw + 0.2f), belt - 0.02f, belt + 0.1f, 0.014f, 0.014f, 0, chrome, 12, chrome, 12);
        mb.box(f * (mx + 0.03f), Z(zw + 0.2f), belt + 0.1f, belt + 0.16f, 0.055f, 0.03f, 0, chrome, 12, chrome, 12, true);
    }
    // ---- the greenhouse: a rounded cabin lofted over the belt line, glass round the sides, a painted roof and pillars
    float zEnd = tmin(zcb, L - 0.05f), endY = s.style == BS_HATCH ? deck : belt, cl = zEnd - zw;
    float ta = clampf((zr0 - zw) / cl, 0.08f, 0.6f), tb = clampf((zr1 - zw) / cl, ta + 0.05f, 0.97f);
    const int NC = 9, NA2 = 8; float T[NC] = { 0, ta * 0.35f, ta * 0.7f, ta, (ta + tb) * 0.5f, tb, tb + (1 - tb) * 0.35f, tb + (1 - tb) * 0.7f, 1 };
    auto cabH = [&](float t) { t = clampf(t, 0, 1); return t < ta ? belt + (roof - belt) * sinf(t / ta * PI / 2) : t > tb ? roof - (roof - endY) * (1 - cosf((t - tb) / (1 - tb) * PI / 2)) : roof; };
    float wB = hw * 0.8f, wT = hw * 0.56f; C3 glass = col3(0.1f, 0.12f, 0.14f), roofC = uW >= 2 ? carbon : pc;
    { vec3 CP[NC][NA2 + 1], CN[NC][NA2 + 1];
      for (int i = 0; i < NC; i++) { float t = T[i], z = Z(zw + cl * t), hg = tmax(cabH(t) - belt, 0.01f), dh = (cabH(t + 0.01f) - cabH(t - 0.01f)) / (0.02f * cl);
          for (int j = 0; j <= NA2; j++) { float a = PI * j / NA2, ca = cosf(a), sa = sinf(a), k = sp(sa); CP[i][j] = V((wB + (wT - wB) * k) * sp(ca), belt + 0.004f + hg * k, z);
              CN[i][j] = norm(norm(V(spN(ca) / wB, spN(sa) / tmax(roof - belt, 0.1f), 0)) + V(0, 0, -clampf(dh, -3, 3) * k * 0.5f)); } }
      for (int i = 0; i < NC - 1; i++) for (int j = 0; j < NA2; j++) { bool band = j >= 2 && j <= 5, edge = j == 0 || j == NA2 - 1; C3 c = glass; u8 mt = 11;
          if (i < 3) { if (edge) { c = pc; mt = 10; } }                       // the windscreen between its A pillars
          else if (i < 5) { if (band) { c = roofC; mt = 10; } }               // the roof over the side windows
          else if (i == 5) { if (band) { c = roofC; mt = 10; } }
          else if (!band) { c = pc; mt = 10; }                                // C pillars round the rear window
          mb.quadS(CP[i][j], CP[i][j + 1], CP[i + 1][j + 1], CP[i + 1][j], CN[i][j], CN[i][j + 1], CN[i + 1][j + 1], CN[i + 1][j], c, mt); } }
    vec3 c1 = V(0, roof, Z(zw + cl * ta)), c2 = V(0, roof, Z(zw + cl * tb)), c3 = V(0, endY, Z(zEnd));
    // ---- pickup load bed
    if (pick) {
        float z0 = Z(zcb + 0.08f), z1 = Z(L - 0.05f), y0 = deck, y1 = deck + 0.42f;
        mb.box(-hw + 0.06f, (z0 + z1) * 0.5f, y0, y1, 0.06f, (z1 - z0) * 0.5f, 0, pc, 10, pc, 10); mb.box(hw - 0.06f, (z0 + z1) * 0.5f, y0, y1, 0.06f, (z1 - z0) * 0.5f, 0, pc, 10, pc, 10);
        mb.box(0, z0 + 0.05f, y0, y1, hw, 0.05f, 0, pc, 10, pc, 10); mb.box(0, z1 - 0.05f, y0, y1, hw, 0.05f, 0, pc, 10, pc, 10);
        mb.quadN(V(-hw + 0.1f, y0 + 0.02f, z0), V(hw - 0.1f, y0 + 0.02f, z0), V(hw - 0.1f, y0 + 0.02f, z1), V(-hw + 0.1f, y0 + 0.02f, z1), V(0, 1, 0), trim, 13);
    }
    // ---- engine upgrades: vents, then a scoop, then a supercharger (on the engine cover behind the cabin for the mid-engined car)
    float ez = mid ? (zcb + L) * 0.5f - 0.1f : (0.2f + zw) * 0.5f + 0.05f; C3 hoodC = (mid ? uW >= 3 : uW >= 1) ? carbon : pc;
    if (uE >= 1) for (int sd = -1; sd <= 1; sd += 2) topStrip(sd * 0.22f, sd * 0.4f, ez - 0.22f, ez + 0.14f, dark, 13);
    if (uE == 2) { float y = surfY(ez, 0); mb.box(0, Z(ez), y - 0.03f, y + 0.11f, 0.22f, 0.26f, 0, hoodC, 10, hoodC, 10);
        mb.quadN(V(-0.17f, y, Z(ez) - 0.263f), V(0.17f, y, Z(ez) - 0.263f), V(0.17f, y + 0.09f, Z(ez) - 0.263f), V(-0.17f, y + 0.09f, Z(ez) - 0.263f), V(0, 0, -1), dark, 13); }
    if (uE >= 3) { float y = surfY(ez, 0); mb.box(0, Z(ez), y - 0.03f, y + 0.2f, 0.2f, 0.24f, 0, chrome, 12, chrome, 12);
        mb.box(0, Z(ez) - 0.02f, y + 0.2f, y + 0.31f, 0.15f, 0.17f, 0, dark, 13, dark, 13);
        mb.box(0, Z(ez) - 0.25f, y + 0.02f, y + 0.16f, 0.12f, 0.03f, 0, chrome, 12, chrome, 12); }
    // ---- nitro: stripes
    if (uN >= 1) for (int sd = -1; sd <= 1; sd += 2) {
        topStrip(sd * 0.035f, sd * 0.15f, 0.0f, zw, stripe, 10);
        if (uN >= 2) { float y = roof + 0.006f, x0 = sd * 0.035f, x1 = sd * 0.15f; mb.quadN(V(x0, y, c1.z), V(x1, y, c1.z), V(x1, y, c2.z), V(x0, y, c2.z), V(0, 1, 0), stripe, 10);
            if (!pick && z3 + 0.1f < L) topStrip(x0, x1, c3.z - Z(0) + 0.02f, L, stripe, 10); }
    }
    // ---- aero: splitter, diffuser, wing
    if (uG >= 1) mb.box(0, Z(0.04f), bottom - 0.03f, bottom + 0.005f, hw * 0.9f, 0.14f, 0, dark, 13, dark, 13, true);
    if (uG >= 2) { mb.box(0, Z(L - 0.14f), bottom - 0.01f, bottom + 0.03f, hw * 0.78f, 0.18f, 0, dark, 13, dark, 13, true);
        for (int k = 0; k < 4; k++) mb.box((-0.45f + 0.3f * k) * hw, Z(L - 0.08f), bottom, bottom + 0.14f, 0.012f, 0.14f, 0, dark, 13, dark, 13); }
    if (uG >= 3) { bool big = uG >= 3; C3 wc = uW >= 3 ? carbon : big ? dark : pc; u8 wm = (uW >= 3 || !big) ? 10 : 13;
        float zz = Z(L - 0.28f), base = pick ? deck + 0.42f : stAt(L - 0.28f, 0), wy = base + (mid ? 0.36f : 0.22f) + (big ? 0.16f : 0), hz2 = big ? 0.24f : 0.18f, hx2 = big ? hw - 0.02f : hw - 0.12f;
        mb.box(0, zz, wy, wy + 0.045f, hx2, hz2, 0, wc, wm, wc, wm, true);
        for (int sd = -1; sd <= 1; sd += 2) { mb.box(sd * (hw - 0.4f), zz + 0.04f, base - 0.02f, wy, 0.03f, 0.08f, 0, dark, 13, dark, 13);
            if (big) mb.box(sd * (hx2 + 0.012f), zz, wy - 0.1f, wy + 0.12f, 0.012f, hz2 + 0.04f, 0, wc, wm, wc, wm, true); } }
    // ---- nose: a tall chrome grille, a plate; bumpers with overriders front and back
    const Sta& N0 = S[0]; float fz = Z(0) - 0.008f, nw = hw * N0.k;
    { float gy0 = N0.yb + 0.02f, gy1 = N0.yt - 0.01f, gx = nw * 0.62f; mb.quadN(V(-gx, gy0, fz), V(gx, gy0, fz), V(gx, gy1, fz), V(-gx, gy1, fz), V(0, 0, -1), dark, 13);
      const int nb = 7; for (int k = 0; k < nb; k++) { float x = -gx + 2 * gx * (k + 0.5f) / nb; mb.box(x, fz - 0.01f, gy0, gy1, 0.011f, 0.012f, 0, chrome, 12, chrome, 12); }
      mb.box(0, fz - 0.01f, gy1, gy1 + 0.024f, gx + 0.02f, 0.02f, 0, chrome, 12, chrome, 12); mb.box(0, fz - 0.01f, gy0 - 0.024f, gy0, gx + 0.02f, 0.02f, 0, chrome, 12, chrome, 12); }
    auto bumper = [&](float zc, float dir) { float y0 = bottom + 0.05f, y1 = bottom + 0.16f; mb.box(0, zc, y0, y1, hw * 0.97f, 0.05f, 0, chrome, 12, chrome, 12, true);
        for (int sd = -1; sd <= 1; sd += 2) mb.box(sd * hw * 0.42f, zc + dir * 0.03f, y0 - 0.02f, y1 + 0.1f, 0.04f, 0.05f, 0, chrome, 12, chrome, 12, true); };
    bumper(Z(0) - 0.07f, -1); bumper(Z(L) + 0.07f, 1);
    mb.quadN(V(-0.18f, bottom + 0.065f, Z(0) - 0.125f), V(0.18f, bottom + 0.065f, Z(0) - 0.125f), V(0.18f, bottom + 0.145f, Z(0) - 0.125f), V(-0.18f, bottom + 0.145f, Z(0) - 0.125f), V(0, 0, -1), col3(0.92f, 0.86f, 0.45f), 13);
    m.headA = m.body.size();
    for (int k = 0; k < 2; k++) disc(lampP[0][k], lampR[0], V(0, 0, -1), col3(1.0f, 0.95f, 0.8f), 14);
    m.headB = m.body.size();
    // ---- tail: plate, exhausts, round tail lamps
    const Sta& T5 = S[NS - 1]; float rz = Z(L) + 0.008f, tw5 = hw * 0.8f;
    { float py = T5.yb + 0.02f; mb.quadN(V(-0.2f, py, rz), V(0.2f, py, rz), V(0.2f, py + 0.1f, rz), V(-0.2f, py + 0.1f, rz), V(0, 0, 1), col3(0.92f, 0.86f, 0.45f), 13); }
    { int ne = uE == 0 ? 1 : uE >= 3 ? 4 : 2; float er = 0.045f + 0.01f * uE, xs[4]; int k = 0;
      if (ne == 1) xs[k++] = tw5 * 0.6f; else if (ne == 2) { xs[k++] = -tw5 * 0.6f; xs[k++] = tw5 * 0.6f; } else { xs[k++] = -tw5 * 0.68f; xs[k++] = -tw5 * 0.48f; xs[k++] = tw5 * 0.48f; xs[k++] = tw5 * 0.68f; }
      for (int e = 0; e < ne; e++) { float x = xs[e], y = bottom + 0.0f, za = Z(L) - 0.2f, zb = Z(L) + 0.14f; const int N = 8;
          for (int i = 0; i < N; i++) { float a0 = 2 * PI * i / N, a1 = 2 * PI * (i + 1) / N; vec3 d0 = V(cosf(a0), sinf(a0), 0), d1 = V(cosf(a1), sinf(a1), 0), c = V(x, y, 0);
              mb.quadN(c + d0 * er + V(0, 0, za), c + d1 * er + V(0, 0, za), c + d1 * er + V(0, 0, zb), c + d0 * er + V(0, 0, zb), norm(d0 + d1), chrome, 12);
              mb.tri(c + V(0, 0, zb - 0.01f), c + d0 * (er * 0.78f) + V(0, 0, zb - 0.01f), c + d1 * (er * 0.78f) + V(0, 0, zb - 0.01f), V(0, 0, 1), dark, 13); } } }
    m.tailA = m.body.size();
    for (int k = 0; k < 2; k++) disc(lampP[1][k], lampR[1], V(0, 0, 1), col3(0.22f, 0.02f, 0.01f), 14);
    m.tailB = m.body.size();
    // ---- a wheel, centred on its axle, outer face towards +x; the tyre level sets the width and the rim
    MB wb; wb.v = &m.wheel; const int SG = 14; float tw = 0.24f + 0.035f * uT, o = tw / 2, rr = r * (0.62f + 0.03f * uT);
    C3 rub = col3(0.07f, 0.07f, 0.07f), wall = col3(0.11f, 0.11f, 0.11f), rimC = uT == 0 ? pc : uT == 1 ? col3(0.82f, 0.83f, 0.86f) : uT == 2 ? col3(0.86f, 0.62f, 0.2f) : col3(0.03f, 0.03f, 0.035f);
    u8 rimM = uT >= 2 ? 10 : 12;   // gold and gloss black read better under the clear-coat shader than the chrome one
    for (int i = 0; i < SG; i++) { float a0 = i * 2 * PI / SG, a1 = (i + 1) * 2 * PI / SG; vec3 d0 = V(0, cosf(a0), sinf(a0)), d1 = V(0, cosf(a1), sinf(a1)), X = V(o, 0, 0);
        wb.quadN(d0 * r - X, d0 * r + X, d1 * r + X, d1 * r - X, norm(d0 + d1), rub, 13);
        wb.quadN(X + d0 * rr, X + d1 * rr, X + d1 * r, X + d0 * r, V(1, 0, 0), wall, 13);
        wb.tri(-X, -X + d0 * r, -X + d1 * r, V(-1, 0, 0), rub, 13);
        vec3 R = V(o - 0.07f, 0, 0); wb.tri(R, R + d0 * rr, R + d1 * rr, V(1, 0, 0), col3(0.04f, 0.04f, 0.045f), 13);
        vec3 Lp = V(o + 0.004f, 0, 0); wb.quadN(Lp + d0 * (rr * 0.88f), Lp + d1 * (rr * 0.88f), Lp + d1 * rr, Lp + d0 * rr, V(1, 0, 0), uT == 0 ? rimC : chrome, 12);
        if (uT == 0) { wb.tri(Lp, Lp + d0 * (rr * 0.88f), Lp + d1 * (rr * 0.88f), V(1, 0, 0), rimC, 10); }
        vec3 Wp = X + V(0.003f, 0, 0); float w0 = rr + (r - rr) * 0.2f, w1 = rr + (r - rr) * 0.72f;   // whitewalls
        wb.quadN(Wp + d0 * w0, Wp + d1 * w0, Wp + d1 * w1, Wp + d0 * w1, V(1, 0, 0), col3(0.9f, 0.88f, 0.82f), 13);
    }
    vec3 F0 = V(o + 0.008f, 0, 0);
    if (uT == 0) for (int i = 0; i < 10; i++) { float a0 = i * 2 * PI / 10, a1 = (i + 1) * 2 * PI / 10; vec3 d0 = V(0, cosf(a0), sinf(a0)), d1 = V(0, cosf(a1), sinf(a1));   // a domed chrome hubcap
        vec3 apex = F0 + V(0.025f, 0, 0); wb.tri(apex, F0 + d0 * (rr * 0.6f), F0 + d1 * (rr * 0.6f), norm(V(1, 0, 0) + (d0 + d1) * 0.4f), chrome, 12); }
    else { int n = uT == 1 ? 5 : uT == 2 ? 10 : 6; float w0 = uT == 2 ? 0.018f : 0.04f, w1 = uT == 2 ? 0.022f : uT == 3 ? 0.05f : 0.065f;
        for (int k = 0; k < n; k++) { float a = k * 2 * PI / n; vec3 d = V(0, cosf(a), sinf(a)), p = V(0, -sinf(a), cosf(a));
            wb.quadN(F0 + d * (rr * 0.2f) - p * w0, F0 + d * (rr * 0.2f) + p * w0, F0 + d * (rr * 0.9f) + p * w1, F0 + d * (rr * 0.9f) - p * w1, V(1, 0, 0), rimC, rimM); } }
    for (int i = 0; i < 8; i++) { float a0 = i * 2 * PI / 8, a1 = (i + 1) * 2 * PI / 8; vec3 d0 = V(0, cosf(a0), sinf(a0)), d1 = V(0, cosf(a1), sinf(a1)); vec3 H = F0 + V(0.004f, 0, 0);
        wb.tri(H, H + d0 * (rr * 0.24f), H + d1 * (rr * 0.24f), V(1, 0, 0), rimC, rimM); wb.tri(H + V(0.002f, 0, 0), H + V(0.002f, 0, 0) + d0 * (rr * 0.09f), H + V(0.002f, 0, 0) + d1 * (rr * 0.09f), V(1, 0, 0), dark, 13); }
}

// ------------------------------------------------------------------ the 142 bodies
// Every car's body is goochie's Volvo 142 (src/car142.h, baked from uploads/Volvo_142.fbx by tools/fbx_to_car.py),
// reshaped to the car: the length is warped piecewise so the wheel arches land on the car's axles, it's scaled to its
// width, the lower body to its wheel size and the greenhouse to its height. Then each body style reworks it: the
// coupes and the supercar get a fastback (the roof sweeps down behind the B pillar), the hatches a shorter tail, the
// pickup has its rear cabin cut down to a load bed. The upgrade parts (scoops, stripes, wings...) sit on a height map
// of the finished body. The wheels are the procedural ones.
#include "car142.h"
static void buildCarModel(int id, vec3 paint, const Tune& tn, CarModel& m) {
    if (isSpecial(id)) { buildVehicle(id, paint, tn, m); return; }
    buildCarModelProc(id, paint, tn, m);   // for the wheels (the old procedural body is thrown away)
    const CarSpec& s = CARS[id]; m.body.clear(); MB mb; mb.v = &m.body;
    int uE = tn.up[UP_ENGINE], uW = tn.up[UP_WEIGHT], uG = tn.up[UP_GEARBOX], uN = tn.up[UP_NITRO];
    float L = s.len, W = s.wid, r = s.wheelR, hw = W / 2, wbH = L * 0.3f; bool mid = s.style == BS_SUPER, pick = s.style == BS_PICKUP;
    const float BELT = 0.92f;   // the 142's waist, metres off the ground
    // the length warp: nose, front axle, rear axle, tail
    float zN = -L / 2, zT = L / 2; if (s.style == BS_HATCH) zT = wbH + (L / 2 - wbH) * 0.7f;
    auto mapZ = [&](float z) { if (z < C142_AXF) return zN + (z - C142_MINZ) / (C142_AXF - C142_MINZ) * (-wbH - zN);
        if (z < C142_AXR) return -wbH + (z - C142_AXF) / (C142_AXR - C142_AXF) * 2 * wbH; return wbH + (z - C142_AXR) / (C142_MAXZ - C142_AXR) * (zT - wbH); };
    auto dZ = [&](float z) { return z < C142_AXF ? (-wbH - zN) / (C142_AXF - C142_MINZ) : z < C142_AXR ? 2 * wbH / (C142_AXR - C142_AXF) : (zT - wbH) / (C142_MAXZ - C142_AXR); };
    float kx = hw / C142_MAXX;
    float kb = r / C142_WR * (mid ? 0.86f : s.style == BS_COUPE ? 0.95f : 1.0f), belt = BELT * kb;
    float kr = tmax(0.35f, (s.hgt - belt) / (C142_MAXY - BELT));   // the greenhouse, scaled to make the car's height
    float bPil = mapZ(-0.75f);   // roughly the B pillar
    auto mapP = [&](vec3 p, float& sy) { float y; if (p.y < BELT) { y = p.y * kb; sy = kb; } else { y = belt + (p.y - BELT) * kr; sy = kr; }
        float z = mapZ(p.z);
        if (p.y > BELT && (s.style == BS_COUPE || mid)) { float t = smooth(bPil - 0.2f, zT - 0.2f, z); float k = lerpf(1.0f, mid ? 0.12f : 0.25f, t); y = belt + (y - belt) * k; sy *= k; }
        if (p.y > BELT && pick && z > bPil + 0.15f) { y = belt + tmin(y - belt, 0.04f); sy = 0.05f; }
        return V(p.x * kx, y, z); };
    C3 pc = colv(paint), dark = col3(0.06f, 0.06f, 0.07f), chrome = col3(0.82f, 0.83f, 0.86f), carbon = col3(0.055f, 0.058f, 0.065f), glass = col3(0.1f, 0.12f, 0.14f);
    float lum = paint.x * 0.3f + paint.y * 0.59f + paint.z * 0.11f; C3 stripe = lum > 0.72f && uW == 0 ? col3(0.07f, 0.07f, 0.08f) : col3(0.95f, 0.95f, 0.93f);
    // a height map of the reshaped body (24 across x 64 along), for laying the upgrade parts on it
    const int HX = 24, HZ = 64; std::vector<float> hm(HX * HZ, 0.0f);
    auto hIdx = [&](float x, float z, int& i, int& j) { i = (int)clampf((x / hw * 0.5f + 0.5f) * HX, 0, HX - 1); j = (int)clampf((z - zN) / (zT - zN) * HZ, 0, HZ - 1); };
    // and how wide the sides are, by height (16) and along (64)
    const int SY = 16; std::vector<float> wm(SY * HZ, 0.0f); auto sIdx = [&](float y, float z, int& i, int& j) { i = (int)clampf(y / (belt + 0.05f) * SY, 0, SY - 1); j = (int)clampf((z - zN) / (zT - zN) * HZ, 0, HZ - 1); };
    vec3 pl0 = V(9, 9, -9), pl1 = V(-9, -9, 0); bool cop = paint.x == COP_PAINT.x && paint.y == COP_PAINT.y && paint.z == COP_PAINT.z; C3 white = col3(0.62f, 0.62f, 0.6f);
    float minY = 9;
    auto emitClass = [&](int want) {
        for (int t = 0; t < C142_NTRI; t++) { const short* q = C142 + t * 19; int cls = q[18]; if (cls != want) continue;
            vec3 P[3], Nn[3];
            for (int k = 0; k < 3; k++) { const short* e = q + k * 6; vec3 p0 = V(e[0] * 0.001f, e[1] * 0.001f, e[2] * 0.001f); float sy; P[k] = mapP(p0, sy);
                Nn[k] = norm(V(e[3] / kx, e[4] / tmax(sy, 0.05f), e[5] / dZ(p0.z))); }
            if (pick && cls == 1 && P[0].z > bPil + 0.15f) cls = 2;   // the flattened rear glass becomes the bed floor
            C3 c = pc; u8 mt = 10;
            switch (cls) {
            case 0: { vec3 fn = norm(cross(P[1] - P[0], P[2] - P[0])); float my = (P[0].y + P[1].y + P[2].y) / 3, mz = (P[0].z + P[1].z + P[2].z) / 3;
                if (cop && ((my > belt + 0.2f && fabsf(fn.y) > 0.6f) || (fabsf(fn.x) > 0.6f && mz > mapZ(-1.32f) && mz < bPil + 0.12f && my < belt + 0.02f))) c = white;   /* the police's white roof and doors */
                else if (uW >= 2 && my > belt + 0.15f && fabsf(fn.y) > 0.6f) c = carbon;                                 /* carbon roof */
                else if (uW >= 1 && !mid && mz < -wbH + 0.5f && my > belt - 0.25f && fabsf(fn.y) > 0.6f) c = carbon;   /* carbon bonnet */
                else if (uW >= 3 && mz > wbH - 0.3f && my > belt - 0.25f && fabsf(fn.y) > 0.6f) c = carbon; } break;  /* carbon boot */
            case 1: c = glass; mt = 11; break; case 2: c = dark; mt = 13; break; case 3: c = chrome; mt = 12; break;
            case 4: c = col3(1.0f, 0.95f, 0.8f); mt = 14; break; case 5: c = col3(0.85f, 0.42f, 0.08f); mt = 13; break;
            case 6: c = col3(0.22f, 0.02f, 0.01f); mt = 14; break; case 7: c = col3(0.85f, 0.84f, 0.78f); mt = 13; break; default: c = col3(0.8f, 0.79f, 0.74f); mt = 13; break; }
            for (int k = 0; k < 3; k++) mb.vert(P[k], Nn[k], c, mt);
            if (cls == 0 || cls == 1 || cls == 2) for (int a = 0; a <= 4; a++) for (int b = 0; a + b <= 4; b++) {   // the height map
                vec3 sp = P[0] + (P[1] - P[0]) * (a / 4.0f) + (P[2] - P[0]) * (b / 4.0f); int i, j; hIdx(sp.x, sp.z, i, j); hm[j * HX + i] = tmax(hm[j * HX + i], sp.y); }
            if (cls == 0) for (int a = 0; a <= 4; a++) for (int b = 0; a + b <= 4; b++) { vec3 sp = P[0] + (P[1] - P[0]) * (a / 4.0f) + (P[2] - P[0]) * (b / 4.0f); if (sp.y < belt + 0.03f) { int i, j; sIdx(sp.y, sp.z, i, j); wm[j * SY + i] = tmax(wm[j * SY + i], fabsf(sp.x)); } }
            if (cls == 8 && P[0].z > 0) for (int k = 0; k < 3; k++) { pl0.x = tmin(pl0.x, P[k].x); pl0.y = tmin(pl0.y, P[k].y); pl0.z = tmax(pl0.z, P[k].z); pl1.x = tmax(pl1.x, P[k].x); pl1.y = tmax(pl1.y, P[k].y); }   /* the number plate */
            if (cls == 0) for (int k = 0; k < 3; k++) minY = tmin(minY, P[k].y); }
    };
    for (int c : { 0, 1, 2, 3, 5, 7, 8 }) emitClass(c);
    // fill the holes in the height map from their neighbours along the car
    for (int i = 0; i < HX; i++) for (int pass = 0; pass < 2; pass++) for (int j = 1; j < HZ; j++) { int jj = pass ? HZ - 1 - j : j, jp = pass ? jj + 1 : jj - 1; if (hm[jj * HX + i] <= 0) hm[jj * HX + i] = hm[jp * HX + i]; }
    auto Zf = [&](float zf) { return zN + zf; };
    auto surfY = [&](float zf, float x) { int i, j; hIdx(x, Zf(zf), i, j); return hm[j * HX + i] + 0.01f; };
    float bottom = tmax(minY, 0.16f), roof = 0; for (float v : hm) roof = tmax(roof, v);
    // landmarks along the centre line: the windscreen's foot, the flat of the roof, the end of the cabin
    float Lb = zT - zN, zw = 0, zr0 = 0, zr1 = 0, zcb = Lb * 0.65f; { bool a = false, b = false; for (int j = 0; j < HZ; j++) { float zf = (j + 0.5f) / HZ * Lb, y = surfY(zf, 0);
        if (!a && y > belt + 0.12f) { zw = zf; a = true; } if (!b && y > roof - 0.05f) { zr0 = zf; b = true; } if (y > roof - 0.05f) zr1 = zf; if (a && y > belt + 0.12f) zcb = zf; } }
    auto topStrip = [&](float x0, float x1, float za, float zb, C3 col, u8 mt) {
        int n = tmax(1, (int)((zb - za) / 0.12f));
        for (int i = 0; i < n; i++) { float a = za + (zb - za) * i / n, b = za + (zb - za) * (i + 1) / n;
            vec3 p0 = V(x0, surfY(a, x0), Zf(a)), p1 = V(x1, surfY(a, x1), Zf(a)), p2 = V(x1, surfY(b, x1), Zf(b)), p3 = V(x0, surfY(b, x0), Zf(b));
            vec3 nn = norm(cross(p1 - p0, p3 - p0)); if (nn.y < 0) nn = -nn; mb.quadN(p0, p1, p2, p3, nn, col, mt); } };
    // ---- pickup load bed: sides and a tailgate round the cut-down rear
    if (pick) { float z0 = bPil + 0.2f, z1 = zT - 0.08f, y0 = belt - 0.05f, y1 = belt + 0.32f;
        mb.box(-hw + 0.06f, (z0 + z1) * 0.5f, y0, y1, 0.06f, (z1 - z0) * 0.5f, 0, pc, 10, pc, 10); mb.box(hw - 0.06f, (z0 + z1) * 0.5f, y0, y1, 0.06f, (z1 - z0) * 0.5f, 0, pc, 10, pc, 10);
        mb.box(0, z0 + 0.05f, y0, y1 + 0.12f, hw, 0.05f, 0, pc, 10, pc, 10); mb.box(0, z1 - 0.05f, y0, y1, hw, 0.05f, 0, pc, 10, pc, 10); }
    // ---- engine upgrades: vents, a scoop, a supercharger (on the rear deck of the mid-engined car)
    float ez = mid ? (zcb + Lb) * 0.5f : zw * 0.5f + 0.05f; C3 hoodC = (mid ? uW >= 3 : uW >= 1) ? carbon : pc;
    if (uE >= 1) for (int sd = -1; sd <= 1; sd += 2) topStrip(sd * 0.22f, sd * 0.4f, ez - 0.22f, ez + 0.14f, dark, 13);
    if (uE == 2) { float y = surfY(ez, 0); mb.box(0, Zf(ez), y - 0.03f, y + 0.11f, 0.22f, 0.26f, 0, hoodC, 10, hoodC, 10);
        mb.quadN(V(-0.17f, y, Zf(ez) - 0.263f), V(0.17f, y, Zf(ez) - 0.263f), V(0.17f, y + 0.09f, Zf(ez) - 0.263f), V(-0.17f, y + 0.09f, Zf(ez) - 0.263f), V(0, 0, -1), dark, 13); }
    if (uE >= 3) { float y = surfY(ez, 0); mb.box(0, Zf(ez), y - 0.03f, y + 0.2f, 0.2f, 0.24f, 0, chrome, 12, chrome, 12);
        mb.box(0, Zf(ez) - 0.02f, y + 0.2f, y + 0.31f, 0.15f, 0.17f, 0, dark, 13, dark, 13); mb.box(0, Zf(ez) - 0.25f, y + 0.02f, y + 0.16f, 0.12f, 0.03f, 0, chrome, 12, chrome, 12); }
    // ---- nitro: stripes over the bonnet, then the roof and boot, then down the sides
    if (uN >= 1) for (int sd = -1; sd <= 1; sd += 2) { topStrip(sd * 0.035f, sd * 0.15f, 0.02f, zw, stripe, 10);
        if (uN >= 2) { topStrip(sd * 0.035f, sd * 0.15f, zr0, zr1, stripe, 10); if (!pick) topStrip(sd * 0.035f, sd * 0.15f, zcb + 0.05f, Lb - 0.03f, stripe, 10); }
        if (uN >= 3) { float f = (float)sd, sy = belt - 0.2f, za = Lb * 0.22f, zb = Lb * 0.8f; mb.quadN(V(f * (hw + 0.004f), sy - 0.07f, Zf(za)), V(f * (hw + 0.004f), sy - 0.07f, Zf(zb)), V(f * (hw + 0.004f), sy, Zf(zb)), V(f * (hw + 0.004f), sy, Zf(za)), V(f, 0, 0), stripe, 10); } }
    // ---- aero: splitter, diffuser, wing (the supercar always has its wing)
    if (uG >= 1) mb.box(0, zN + 0.06f, bottom - 0.05f, bottom - 0.015f, hw * 0.9f, 0.14f, 0, dark, 13, dark, 13, true);
    if (uG >= 2) { mb.box(0, zT - 0.16f, bottom - 0.03f, bottom + 0.01f, hw * 0.78f, 0.18f, 0, dark, 13, dark, 13, true);
        for (int k = 0; k < 4; k++) mb.box((-0.45f + 0.3f * k) * hw, zT - 0.1f, bottom - 0.02f, bottom + 0.12f, 0.012f, 0.14f, 0, dark, 13, dark, 13); }
    if (uG >= 3 || (s.wing && mid)) { C3 wc = uW >= 3 ? carbon : dark; u8 wm = uW >= 3 ? 10 : 13;
        float zz = zT - 0.3f, base = pick ? belt + 0.32f : surfY(Lb - 0.3f, hw * 0.6f), wy = base + (mid ? 0.3f : 0.32f), hz2 = 0.22f, hx2 = hw - 0.04f;
        mb.box(0, zz, wy, wy + 0.045f, hx2, hz2, 0, wc, wm, wc, wm, true);
        for (int sd = -1; sd <= 1; sd += 2) { mb.box(sd * (hw - 0.4f), zz + 0.04f, base - 0.04f, wy, 0.03f, 0.08f, 0, dark, 13, dark, 13);
            mb.box(sd * (hx2 + 0.012f), zz, wy - 0.1f, wy + 0.12f, 0.012f, hz2 + 0.04f, 0, wc, wm, wc, wm, true); } }
    // ---- exhausts: one, two, then four
    { int ne = uE == 0 ? 1 : uE >= 3 ? 4 : 2; float er = 0.04f + 0.01f * uE, tw5 = hw * 0.8f, xs[4]; int k = 0;
      if (ne == 1) xs[k++] = tw5 * 0.6f; else if (ne == 2) { xs[k++] = -tw5 * 0.6f; xs[k++] = tw5 * 0.6f; } else { xs[k++] = -tw5 * 0.68f; xs[k++] = -tw5 * 0.48f; xs[k++] = tw5 * 0.48f; xs[k++] = tw5 * 0.68f; }
      for (int e = 0; e < ne; e++) { float x = xs[e], y = bottom - 0.02f, za = zT - 0.3f, zb = zT + 0.06f; const int N = 8;
          for (int i = 0; i < N; i++) { float a0 = 2 * PI * i / N, a1 = 2 * PI * (i + 1) / N; vec3 d0 = V(cosf(a0), sinf(a0), 0), d1 = V(cosf(a1), sinf(a1), 0), c = V(x, y, 0);
              mb.quadN(c + d0 * er + V(0, 0, za), c + d1 * er + V(0, 0, za), c + d1 * er + V(0, 0, zb), c + d0 * er + V(0, 0, zb), norm(d0 + d1), chrome, 12);
              mb.tri(c + V(0, 0, zb - 0.01f), c + d0 * (er * 0.78f) + V(0, 0, zb - 0.01f), c + d1 * (er * 0.78f) + V(0, 0, zb - 0.01f), V(0, 0, 1), dark, 13); } } }
    // ---- the small stuff: gaps round the doors, a strip along the sills, mirrors, wipers, an aerial, mud flaps, plates, fog lamps
    { VB v; v.b.v = &m.body; C3 gapC = col3(paint.x * 0.18f, paint.y * 0.18f, paint.z * 0.18f), rubber = col3(0.045f, 0.045f, 0.05f);
      for (int i = 0; i < SY; i++) for (int pass = 0; pass < 2; pass++) for (int j = 1; j < HZ; j++) { int jj = pass ? HZ - 1 - j : j, jp = pass ? jj + 1 : jj - 1; if (wm[jj * SY + i] <= 0) wm[jj * SY + i] = wm[jp * SY + i]; }
      auto sideX = [&](float y, float z) { int i, j; sIdx(y, z, i, j); float x = wm[j * SY + i]; return x > hw * 0.5f ? x : hw; };
      auto seam = [&](float z, float y0, float y1, float w, C3 c, u8 mt) { const int N = 6; for (int sd = -1; sd <= 1; sd += 2) for (int k = 0; k < N; k++) { float ya = lerpf(y0, y1, k / (float)N), yb = lerpf(y0, y1, (k + 1) / (float)N), xa = sideX((ya + yb) * 0.5f, z) + 0.006f; mb.quadN(V(sd * xa, ya, z), V(sd * xa, ya, z + w), V(sd * xa, yb, z + w), V(sd * xa, yb, z), V((float)sd, 0, 0), c, mt); } };
      float doorA = mapZ(-1.3f), doorB = bPil + 0.1f, sill = bottom + 0.1f; if (!cop) { seam(doorA, sill, belt - 0.03f, 0.014f, gapC, 13); seam(doorB, sill, belt - 0.03f, 0.014f, gapC, 13); }
      float fa = -wbH + r * 1.35f, fb = wbH - r * 1.35f; const int SN = 8; for (int sd = -1; sd <= 1; sd += 2) for (int k = 0; k < SN; k++) { float za = lerpf(fa, fb, k / (float)SN), zb = lerpf(fa, fb, (k + 1) / (float)SN), xa = sideX(sill, (za + zb) * 0.5f) + 0.012f; mb.quadN(V(sd * xa, sill - 0.02f, za), V(sd * xa, sill - 0.02f, zb), V(sd * xa, sill + 0.025f, zb), V(sd * xa, sill + 0.025f, za), V((float)sd, 0, 0), mid ? rubber : chrome, mid ? 13 : 12); }
      for (int sd = -1; sd <= 1; sd += 2) { float f = (float)sd;   /* mirrors, side lamps, mud flaps */
          float mz = Zf(zw) + 0.38f, my = belt + 0.1f, mx = hw + 0.09f; v.tube(V(f * (hw - 0.1f), belt + 0.01f, mz), V(f * (mx - 0.02f), my, mz - 0.02f), 0.014f, 0.012f, mid ? rubber : chrome, 12, 5, false); v.ellip(V(f * mx, my + 0.03f, mz - 0.03f), 0.095f, 0.062f, 0.05f, cop || mid ? pc : chrome, cop || mid ? 10 : 12, 8, 6); v.box(f * mx, mz + 0.015f, my - 0.015f, my + 0.075f, 0.07f, 0.006f, col3(0.3f, 0.35f, 0.38f), 12);
          for (int e = 0; e < 2; e++) { float z = e ? zT - 0.42f : zN + 0.42f, y = belt * 0.62f, x = sideX(y, z); v.box(f * x, z, y - 0.022f, y + 0.022f, 0.014f, 0.055f, e ? col3(0.35f, 0.03f, 0.02f) : col3(0.6f, 0.28f, 0.04f), 13); }
          for (int e = 0; e < 2; e++) { float z = (e ? wbH : -wbH) + r + 0.09f; v.box(f * (hw - 0.14f), z, r * 0.42f, r * 1.05f, 0.1f, 0.008f, rubber, 13); }
          if (!pick || sd < 0) { float x0 = f * hw * 0.12f, zfa = zw + 0.03f, zfb = tmin(zw + 0.34f, zr0); vec3 a = V(x0 + 0.05f, surfY(zfa, x0) + 0.02f, Zf(zfa)), b = V(x0 + hw * 0.42f, surfY(zfb, x0) + 0.012f, Zf(zfb)); v.tube(a, b, 0.01f, 0.007f, rubber, 13, 4, false); }   /* wipers */
          if (!mid) v.disc(V(f * hw * 0.5f, bottom + 0.1f, zN + 0.02f), 0.06f, V(0, 0, -1), col3(0.6f, 0.5f, 0.25f), 13, 10); }
      { float zf = zw * 0.82f, x = hw * 0.74f, y = surfY(zf, x) - 0.01f; if (!mid) v.tube(V(x, y, Zf(zf)), V(x + 0.03f, y + 0.72f, Zf(zf) + 0.22f), 0.008f, 0.005f, chrome, 12, 4, false); }   /* the aerial */
      { float z = wbH + r * 0.25f, y = belt - 0.1f, x = sideX(y, z); v.disc(V(x + 0.008f, y, z), 0.06f, V(1, 0, 0), chrome, 12, 10); v.disc(V(x + 0.012f, y, z), 0.045f, V(1, 0, 0), cop ? white : pc, 10, 10); }   /* the filler cap */
      static const char* PLATE[8] = { "KIP 142", "SED 204", "WGN 77", "RUM 389", "TOW 55", "ZIP 911", "VAN 700", "LUX 12" }; const char* pt = cop ? "POLICE" : PLATE[id & 7];
      if (pl1.x > pl0.x) v.text(V((pl0.x + pl1.x) * 0.5f, (pl0.y + pl1.y) * 0.5f, pl0.z + 0.008f), V(0, 0, 1), tmin(0.055f, (pl1.y - pl0.y) * 0.7f), pt, col3(0.08f, 0.1f, 0.2f), 13);
      { float y = bottom + 0.2f, z = zN - 0.012f; v.box(0, z, y - 0.05f, y + 0.05f, 0.23f, 0.008f, col3(0.6f, 0.59f, 0.55f), 13); v.text(V(0, y, z - 0.014f), V(0, 0, -1), 0.06f, pt, col3(0.08f, 0.1f, 0.2f), 13); }
      if (cop) {   /* lettering on the doors, a push bar, a searchlight and a second aerial on the boot */
          float zc = (doorA + doorB) * 0.5f, y = belt * 0.68f, x = 0; for (int k = 0; k < 27; k++) x = tmax(x, sideX(y + (k % 3 - 1) * 0.08f, lerpf(doorA, doorB, k / 26.0f))); v.textSides(x + 0.022f, y, zc, 0.15f, "POLICE", col3(0.03f, 0.05f, 0.14f), 13);
          for (int sd = -1; sd <= 1; sd += 2) { v.tube(V(sd * 0.34f, bottom + 0.02f, zN - 0.1f), V(sd * 0.34f, belt - 0.12f, zN - 0.08f), 0.03f, 0.03f, rubber, 13, 6); for (int k = 0; k < 2; k++) v.tube(V(sd * 0.34f, bottom + 0.16f + k * 0.2f, zN - 0.1f), V(sd * 0.34f, bottom + 0.16f + k * 0.2f, zN + 0.3f), 0.022f, 0.022f, rubber, 13, 5); } for (int k = 0; k < 2; k++) v.tube(V(-0.42f, bottom + 0.16f + k * 0.26f, zN - 0.1f), V(0.42f, bottom + 0.16f + k * 0.26f, zN - 0.1f), 0.026f, 0.026f, rubber, 13, 6);
          v.tube(V(-hw + 0.02f, belt + 0.16f, Zf(zw) + 0.12f), V(-hw + 0.02f, belt + 0.16f, Zf(zw) + 0.3f), 0.075f, 0.055f, chrome, 12, 9); float yb = surfY(Lb - 0.35f, 0.3f); v.tube(V(0.3f, yb - 0.02f, zT - 0.35f), V(0.3f, yb + 0.9f, zT - 0.25f), 0.009f, 0.005f, rubber, 13, 4, false); } }
    // ---- the taxi's checkers and its roof sign
    if (s.style == BS_CAB) { VB v; v.b.v = &m.body; float za = Zf(Lb * 0.24f), zb = Zf(Lb * 0.76f), q = 0.08f, y = belt - 0.27f; int n = (int)((zb - za) / q);
        for (int sd = -1; sd <= 1; sd += 2) for (int i = 0; i < n; i++) for (int j = 0; j < 2; j++) v.side((float)sd, hw + 0.006f, za + i * q, za + (i + 1) * q, y + j * q, y + (j + 1) * q, (i + j) & 1 ? dark : col3(0.93f, 0.91f, 0.84f), 13);
        float z = Zf((zr0 + zr1) * 0.5f); v.box(0, z, roof - 0.01f, roof + 0.2f, 0.36f, 0.1f, col3(1.0f, 0.78f, 0.35f), 14); v.text(V(0, roof + 0.1f, z - 0.106f), V(0, 0, -1), 0.13f, "TAXI", dark, 13); v.text(V(0, roof + 0.1f, z + 0.106f), V(0, 0, 1), 0.13f, "TAXI", dark, 13); }
    // ---- the lamps last, each kind in one run, so the game can light them
    m.headA = m.body.size(); emitClass(4); m.headB = m.body.size();
    m.tailA = m.body.size(); emitClass(6); m.tailB = m.body.size();
    m.len = L; m.wid = W; m.hgt = s.hgt; m.wheelR = r; m.track = W - 0.16f; m.wheelbase = L * 0.6f;
    m.wheelX = C142_WX * kx + 0.02f + 0.0175f * tn.up[UP_TIRES];   /* in the arches, a touch further out on fatter tyres */
}
#endif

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
    float hp; int nd; vec3 dentP[8]; float dentK[8];   // damage: health, and dents pressed into the body (car-local)
    float driftT, boostT, boostEvt, landEvt, heave, heaveV; vec3 skidLast[4]; bool skidOn[4];
    float trYaw, trRate, trSlope; vec3 trUp;   // the trailer: its own heading, swinging from the hitch
    // each wheel's own state: the load on it (m/s^2, its share of the car's weight), the grip under it, how high the ground is
    // against the car's level, how fast its tread is moving, how far the tyre is squashed
    float load[4], mu[4], bump[4], om[4], squash[4], latF, latR, puddle;
    float part[PT_COUNT], temp, pullDir, towM;   // the mechanical side. towM: what it's dragging behind it, kg
    bool flat(int w) const { return part[PT_TYRE + w] <= 0.02f; }
    float worst() const { float k = 1; for (int i = 0; i < PT_COUNT; i++) k = tmin(k, part[i]); return k; }
    float shape() const { float k = 0; for (int i = 0; i < PT_COUNT; i++) k += part[i]; return k / PT_COUNT * 0.8f + hp * 0.002f; }   // 0..1, all of it together
    float engineK() const { return (0.3f + 0.7f * smooth(0, 0.8f, part[PT_ENGINE])) * (0.85f + 0.15f * part[PT_GEARBOX]) * (1 - 0.5f * clampf((temp - 112) / 25, 0, 1)); }
    vec3 hitch() const { return p + qrot(q, V(0, HITCH_Y - st.cgH, HITCH_Z)); }
    quat trailerQ() const { vec3 f = norm(fwdOfYaw(trYaw) + V(0, trSlope, 0)); return basisQ(f, trUp - f * dot(trUp, f)); }
    vec3 pp; quat pq, pvq; float pTrYaw;   // the pose before the last physics step, so drawing can blend between steps
    void savePrev() { pp = p; pq = q; pvq = vq; pTrYaw = trYaw; }
    void init(int carId, const Tune& t, vec3 color) { id = carId; tune = t; paint = color; st = statsFor(id, t); reset(V(0, 0, 0), 0); nitro = st.nitroCap; towM = 0; repair(); }
    void repair() { hp = 100; nd = 0; for (int i = 0; i < PT_COUNT; i++) part[i] = 1; temp = 84; pullDir = 0; }
    void reset(vec3 pos, float yawR) {
        p = pos; v = w = V(0, 0, 0); q = vq = qyaw(yawR); steer = 0; rpm = 900; shiftT = 0; gear = 1; for (int i = 0; i < 4; i++) { wheelRot[i] = 0; comp[i] = 0; slip[i] = 0; contact[i] = false; } skid = 0; onRoad = true; revLimit = false; nitroOn = false; braking = false; airT = 0; upsideT = 0; lastHit = 0; wheelsDown = 0;
        for (int i = 0; i < 4; i++) { load[i] = 9.81f * 0.5f * (i < 2 ? 0.52f : 0.48f); mu[i] = 1; bump[i] = om[i] = 0; squash[i] = 0; } latF = latR = puddle = 0;
        trYaw = -yawR; trRate = trSlope = 0; trUp = V(0, 1, 0);
        yaw = -yawR; yawRate = 0; driftDir = 1; assistRamp = 1; hbTimer = 0; tumbleTime = 0; flipAngle = 0; axPrev = 0; beta = 0; pitchA = pitchV = rollA = rollV = 0; landSpeed = 0;
        grounded = true; inAir = tumbling = drifting = reverseGear = wrecked = false; flipsLanded = 0; groundN = prevN = V(0, 1, 0); surfW = V(0, 0, 0);
        driftT = boostT = boostEvt = landEvt = heave = heaveV = 0; for (int i = 0; i < 4; i++) { skidOn[i] = false; skidLast[i] = pos; } dbgTakeoffW = V(0, 0, 0); dbgLandDot = 1;
    }
    vec3 invI(vec3 wv) const { vec3 b = qrot(qconj(q), wv); b = V(b.x / st.I.x, b.y / st.I.y, b.z / st.I.z); return qrot(q, b); }
    void applyImpulse(vec3 at, vec3 j) { v += j * (1.0f / st.mass); w += invI(cross(at - p, j)); }
    vec3 wheelLocal(int i) const { float x = (i & 1) ? st.track / 2 : -st.track / 2, z = (i < 2) ? -st.wheelbase / 2 : st.wheelbase / 2; float ya = st.wheelR - st.cgH + st.Ls - st.Ls * 0.38f; return V(x, ya, z); }
};
static float powerAt(const CarStats& s, float rpm) {   // kW across the rev range
    float x = rpm / s.peak; float p = x <= 1 ? 1 - (1 - x) * (1 - x) * 0.9f : 1 - (x - 1) * 1.6f; return s.kw * clampf(p + (x < 0.8f ? s.lowEnd : 0.0f), 0.18f, 1.0f);
}
static const float SURF_GRIP[] = { 1.0f, 0.78f, 0.72f, 0.66f, 0.55f, 0.85f, 0.95f };
// what one tyre can hold on to: the surface, the compound, rain, snow lying on it, and standing water taken too fast
static float tyreMu(int surf, int tyre, float puddle, float speed) {
    static const float PAVED[4] = { 1, 1.08f, 0.93f, 0.92f }, LOOSE[4] = { 1, 0.9f, 1.17f, 1.05f }, SNOWY[4] = { 1, 0.8f, 1.2f, 1.5f }, WETL[4] = { 0.26f, 0.38f, 0.24f, 0.2f };
    surf = surf < 0 ? 0 : surf > 6 ? 6 : surf; bool paved = surf == SF_ROAD || surf == SF_CONCRETE || surf == SF_ROCK;
    float m = SURF_GRIP[surf] * (surf == SF_SNOW ? SNOWY[tyre] : paved ? PAVED[tyre] : LOOSE[tyre]); if (surf != SF_SNOW) m *= 1 - WETL[tyre] * g_gnd.wet * (paved ? 1.0f : 0.8f);
    if (g_gnd.snow > 0 && surf != SF_SNOW) m = lerpf(m, tmin(m, 0.52f * SNOWY[tyre]), clampf(g_gnd.snow * 1.3f, 0, 1));
    return m * (1 - 0.6f * puddle * smooth(13, 30, speed));
}
static const float G = 9.81f;

// the ball: gravity, ground contact (the terrain under its centre), steep ground acts as a wall, crest snapping
static void sphereStep(Car& c, const World& world, double orgX, double orgZ, vec3 acc, float dt) {
    const CarParams& P = g_cp; float R = c.st.cgH; bool was = c.grounded;
    c.v += acc * dt; c.v.y -= P.gravity * dt;
    float sp = len(c.v); if (sp > P.maxSpeed) c.v = c.v * (P.maxSpeed / sp);
    c.p += c.v * dt; c.grounded = false; c.landSpeed = 0;
    float cosG = cosf(P.groundAngle * DEGR);
    GroundHit g; groundAt(world, orgX + c.p.x, orgZ + c.p.z, g, c.p.y); vec3 n = g.n;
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

// the trailer is towed: its nose goes where the hitch goes, its wheels only roll the way they point, so it cuts the
// corners, swings out when you do, and folds up if you reverse it crooked. Its back end rides its own bit of ground
static void trailerStep(Car& c, const World& world, double orgX, double orgZ, float dt) {
    vec3 h = c.hitch(), vh = c.v + cross(c.w, h - c.p), f = fwdOfYaw(c.trYaw), left = V(f.z, 0, -f.x);
    c.trRate = clampf(dot(vh, left) / c.st.trL, -3, 3); vec3 cf = c.fwd(); float cy = atan2f(-cf.x, -cf.z);
    c.trYaw = wrapAngle(cy + clampf(wrapAngle(c.trYaw + c.trRate * dt - cy), -1.35f, 1.35f)); f = fwdOfYaw(c.trYaw);
    vec3 r = h - f * c.st.trL; GroundHit g; groundAt(world, orgX + r.x, orgZ + r.z, g, h.y - HITCH_Y + c.st.cgH); float k = expo(10, dt);
    c.trSlope = lerpf(c.trSlope, clampf((h.y - g.h - HITCH_Y) / c.st.trL, -0.5f, 0.5f), k); c.trUp = norm(mix(c.trUp, g.n, k));
}
// org: world position of local (0,0,0)
static void carStep(Car& c, const CarInput& in, const World& world, double orgX, double orgZ, float dt) {
    const CarParams& P = g_cp; CarStats& S = c.st; const float g = 9.81f;
    // bumps since the last step (walls, other cars) changed c.w: on the wheels that becomes a yaw kick
    if (!c.inAir && !c.tumbling) c.yawRate = clampf(dot(c.w, c.groundN), -6, 6);
    GroundHit gs; groundAt(world, orgX + c.p.x, orgZ + c.p.z, gs, c.p.y); c.onRoad = gs.road;
    // ---- the four contact patches: load times the grip under that wheel. A heavily loaded tyre gives a little less for each kilo
    const float N0[2] = { g * P.weightFront * 0.5f, g * (1 - P.weightFront) * 0.5f }; float patch[4], sumN = 0, sumP = 0, lean = S.bike ? 1.0f : 1 - 1.8f * tmin(tmax(0.0f, fabsf(c.rollA) - 0.015f), 0.08f);   /* a body that leans tips its tyres off their flat */
    for (int i = 0; i < 4; i++) { patch[i] = c.load[i] * c.mu[i] * clampf(1.08f - 0.08f * c.load[i] / N0[i >> 1], 0.7f, 1.08f) * lean; sumN += c.load[i]; sumP += patch[i]; }
    float awd = S.drive == 2 && !gs.road ? 1.12f : 1.0f;   // all-wheel drive keeps its feet off the tarmac
    float gripK = S.grip * awd * (sumN > g * 0.2f ? sumP / sumN : 0.5f);
    // ---- touchdown: on the wheels if the body is upright enough, otherwise a crash landing
    if (c.grounded && c.inAir) {
        c.inAir = false; vec3 n = c.groundN; c.dbgLandDot = dot(c.up(), n);
        if (dot(c.up(), n) > P.landAlign) {
            vec3 fb = c.fwd(), fp = fb - n * dot(fb, n); if (len(fp) < 0.05f) fp = c.up() * -1.0f;
            c.yaw = atan2f(-fp.x, -fp.z); c.yawRate = clampf(dot(c.w, n), -4, 4);
            int fl = (int)floorf((c.flipAngle + 1.2f) / (2 * PI)); if (fl > 0) c.flipsLanded = fl;
            if (c.landSpeed > 2.0f) { float k = tmin(c.landSpeed, 14.0f); c.heaveV -= k * 0.2f; c.pitchV -= k * 0.04f; if (k > 9) c.part[PT_SUSP] = tmax(0.0f, c.part[PT_SUSP] - (k - 9) * 0.004f); }   // landings squash the springs, and the hardest ones bend something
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
    float lock = P.maxSteer * DEGR * (0.6f + 0.4f * c.part[PT_STEER]), lockAtSpeed = lock / (1 + fabsf(vx) * P.steerFalloff);
    float intoSlide = steerIn * beta > 0 ? smooth(5 * DEGR, 15 * DEGR, fabsf(beta)) : 0;
    float delta = steerIn * lerpf(lockAtSpeed, lock, P.counterLock * intoSlide);
    if (c.grounded && vx > 2 && P.countersteerAssist > 0) delta += clampf(beta, -lock, lock) * P.countersteerAssist * smooth(3 * DEGR, 12 * DEGR, fabsf(beta));
    if (vx > 2) delta += (c.pullDir * (1 - c.part[PT_STEER]) * 0.035f + 0.02f * ((c.flat(0) ? 1 : 0) - (c.flat(1) ? 1 : 0))) * smooth(2, 12, vx);   // bent steering or a flat at the front drags it to one side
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
    float gbx = c.part[PT_GEARBOX], shiftFor = S.shift * (1 + 4 * (1 - gbx)); int topGear = S.ng - (gbx < 0.5f) - (gbx < 0.25f);   // a worn gearbox is slow to shift, then loses its top gears
    if (c.gear > topGear) c.gear = topGear;
    if (!reversing && c.shiftT <= 0 && onWheels) {
        if (c.rpm > tmin(S.redline * 0.94f, S.peak * 1.1f) && c.gear < topGear) { c.gear++; c.shiftT = shiftFor; }
        else if (c.gear > 1) { float lower = wheelV / S.wheelR * S.gears[c.gear - 2] * S.fin * 60 / (2 * PI); if (lower < S.redline * 0.72f && c.rpm < S.peak * 0.6f) { c.gear--; c.shiftT = shiftFor * 0.6f; } }
    }
    c.revLimit = c.rpm >= S.redline; float kw = powerAt(S, c.rpm) * c.engineK();
    { float rad = 1 - c.part[PT_RADIATOR]; c.temp = lerpf(c.temp, 84 + 8 * thrE + rad * (30 + 45 * thrE * c.rpm / S.redline), expo(0.06f, dt)); if (c.temp > 122) c.part[PT_ENGINE] = tmax(0.0f, c.part[PT_ENGINE] - dt * 0.0012f * (c.temp - 122)); }   // a leaking radiator cooks the engine
    c.nitroOn = in.nitro && c.nitro > 0 && throttle > 0.3f && !reversing;
    if (c.nitroOn) { kw *= 1.45f; c.nitro = tmax(0.0f, c.nitro - dt); }
    float drive = 0;
    if (reversing) { float rv = tmax(0.0f, -vx); drive = -brake * P.reverseAccel * clampf(1 - rv / P.reverseSpeed, 0, 1); brake = 0; }
    else if (c.shiftT <= 0 && !c.revLimit) drive = tmin(throttle * kw * 1000 / (S.mass * tmax(wheelV, 4.0f)), throttle * g * 1.6f);
    float haul = S.mass / (S.mass + c.towM); drive *= haul;
    c.braking = brake > 0.1f || in.hand > 0.5f;
    float aero = S.drag / S.mass;   // decel = aero * v^2, set so each car tops out at its listed speed
    float bBias = clampf(P.brakeBias + S.bias, 0.4f, 0.9f), brakeTotal = brake * P.brakeDecel * S.brakeK * (1 + S.bias * (S.bias > 0 ? 0.5f : 0.8f)) * clampf(gripK, 0.3f, 1.3f) * (0.35f + 0.65f * c.part[PT_BRAKES]) * (0.4f + 0.6f * haul), brakeF = brakeTotal * bBias, brakeR = brakeTotal * (1 - bBias);
    bool locked[4]; for (int i = 0; i < 4; i++) locked[i] = brake > 0.85f && speed > 3 && c.mu[i] < 0.62f && c.load[i] > 0.1f;   // stamp on the pedal on something slippery and the wheels stop turning
    // ---- what each axle can hold: its two wheels' patches (the springs further down shift the load about)
    float L = S.wheelbase, a = L * (1 - P.weightFront), b = L * P.weightFront;
    float capF = P.frontGrip * S.grip * awd * tmax(patch[0] + patch[1], g * 0.04f), capR = P.rearGrip * S.grip * awd * tmax(patch[2] + patch[3], g * 0.04f);
    float hb = clampf(in.hand, 0, 1), hbK = lerpf(1.0f, P.handbrakeGrip, hb); capR *= hbK;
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
    // Each side takes what it can; the differential decides how much more the wheel that grips may have than the one that doesn't
    float tracLim = P.tractionLimit * (S.drive == 2 ? 0.85f : 1.0f), pov = P.powerOversteer * (S.drive == 0 ? 0.0f : S.drive == 2 ? 0.5f : 1.0f);
    float rearLong = 0, wheelspin = 0, spin[4] = { 0, 0, 0, 0 }, twist = 0;
    for (int ax = 0; ax < 2; ax++) {
        float share = S.drive == 2 ? (ax ? 0.6f : 0.4f) : (S.drive == 0) == (ax == 0) ? 1.0f : 0.0f; if (share <= 0) continue; float want = fabsf(drive) * share, sg = sgnf(drive);
        float k = (ax ? P.rearGrip * hbK : P.frontGrip) * S.grip * awd * tracLim, cl = tmax(patch[ax * 2] * k, 0.05f), cr = tmax(patch[ax * 2 + 1] * k, 0.05f), lo = tmin(cl, cr), hi = tmax(cl, cr); if (S.bike) lo = hi = (cl + cr) * 0.5f;
        float most = lo + tmin(hi, lo * S.lsd), put = tmin(want, most), each = put * 0.5f, fl = each, fr = each; if (each > lo) { (cl < cr ? fl : fr) = lo; (cl < cr ? fr : fl) = put - lo; }
        rearLong += sg * put; twist += sg * (fr - fl) * S.track * 0.5f; float over = clampf((want - most) / tmax(most, 0.1f), 0, 1); wheelspin = tmax(wheelspin, over);
        spin[ax * 2] = spin[ax * 2 + 1] = over; if (S.lsd < 1.5f) spin[ax * 2 + (cl < cr ? 1 : 0)] = 0;   // an open differential spins only the light one
    }
    float usedR = (fabsf(rearLong) / tmax(tracLim, 0.01f)) * pov + brakeR * 0.8f + hb * P.handbrakeDecel * 0.5f;
    float latCapR = sqrtf(tmax(capR * capR - usedR * usedR, capR * capR * 0.04f));
    float latCapF = sqrtf(tmax(capF * capF - brakeF * brakeF * 0.6f, capF * capF * 0.1f));
    // ---- slip angles and lateral forces
    float vxs = tmax(fabsf(vx), 2.5f);
    float alphaF = atan2f(vy + a * c.yawRate, vxs) - delta * (vx >= 0 ? 1.0f : -1.0f), alphaR = atan2f(vy - b * c.yawRate, vxs);
    float fyF = -latCapF * tyreCurve(alphaF / (P.frontPeakSlip * DEGR), P.frontSlide, P.slideFalloff);
    float fyR = -latCapR * tyreCurve(alphaR / (P.rearPeakSlip * DEGR), P.rearSlide, P.slideFalloff);
    if (locked[0] && locked[1]) fyF *= 0.45f; if (locked[2] && locked[3]) fyR *= 0.6f;   // a locked wheel slides, it doesn't steer
    // the sidewalls flex before they push: a sideways force takes about a third of a metre of rolling to build, more on a flat
    { float v = tmax(speed, 4.0f), sf = 0.35f + 0.4f * (c.flat(0) + c.flat(1)), sr = 0.35f + 0.4f * (c.flat(2) + c.flat(3)); c.latF = lerpf(c.latF, fyF, expo(v / sf, dt)); c.latR = lerpf(c.latR, fyR, expo(v / sr, dt)); fyF = c.latF; fyR = c.latR; }
    // what holds the car back: flat tyres, snow and standing water
    float slog = 0; for (int i = 0; i < 4; i++) slog += c.flat(i) ? 0.5f : 0.0f; slog += (g_gnd.snow * 0.9f + c.puddle * 5.0f * clampf(speed / 20, 0, 1)) * (speed > 1 ? 1.0f : 0.0f);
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
        float scrub = P.driftDrag * fabsf(sinf(beta)) + P.rollResist + slog + aero * speed * speed + brake * P.brakeDecel + hb * P.handbrakeDecel;
        F += vdir * (push - tmin(scrub, speed / dt) + boostA * 0.5f);
        float velYawRate = d * curve / tmax(speed, 1.0f), err = wrapAngle(beta + d * driftTarget);
        c.yawRate = lerpf(c.yawRate, velYawRate + clampf(err * P.driftYawResponse, -4.0f, 4.0f), expo(10, dt));
        c.axPrev = lerpf(c.axPrev, dot(F, fwd), expo(10, dt)); tax = dot(F, fwd); tay = dot(F, left);
        wheelspin = tmax(wheelspin, throttle * 0.6f);
        sphereStep(c, world, orgX, orgZ, F, dt);
    } else if (c.grounded) {
        float sv = sgnf(vx);
        float resist = (brakeF + brakeR + hb * P.handbrakeDecel) + P.rollResist + slog + (throttle < 0.05f && !reversing ? P.engineBrake : 0) + aero * vx * vx;
        float longAcc = rearLong - sv * tmin(resist, fabsf(vx) / dt);
        float ax = longAcc - fyF * sinf(delta), ay = fyF * cosf(delta) + fyR;
        vec3 F = fwd * (ax + (vx > 0 ? boostA : 0)) + left * ay;
        float slideAmt = smooth(4 * DEGR, 25 * DEGR, fabsf(beta));   // drift momentum: a slide keeps part of its speed
        if (speed > 1 && slideAmt > 0) { vec3 vdir = norm(fwd * vx + left * vy); float along = dot(F, vdir) - longAcc * dot(fwd, vdir); if (along < 0) F -= vdir * (along * P.driftMomentum * slideAmt); }
        float yawAcc = (a * fyF * cosf(delta) - b * fyR) / P.yawInertia - c.yawRate * (P.yawDamping + (S.lsd > 50 ? 1.6f : 0.0f)) + twist * 0.5f / P.yawInertia;
        yawAcc += steerIn * hb * P.handbrakeKick * smooth(4, 12, speed);   // handbrake + steer throws the tail out
        float over = fabsf(beta) - P.maxDriftAngle * DEGR; if (over > 0 && speed > 3) yawAcc += sgnf(beta) * over * P.spinGuard * 30.0f;
        c.yawRate += yawAcc * dt;
        // grip assist: the nose follows the steering up to a corner-g limit (past it you push wide), velocity follows the nose
        float assist = P.gripAssist * c.assistRamp * (1 - hb);
        if (assist > 0 && speed > 2 && vx > 0) {
            float rGeo = vx * tanf(delta) / L, rMax = P.cornerAccel * gripK / tmax(speed, 1.0f) * (1 - 1.6f * S.bias * brake);   /* brakes biased to the back leave the front tyres more to turn with */
            assistPush = fabsf(rGeo) > rMax * 1.05f;
            c.yawRate = lerpf(c.yawRate, clampf(rGeo, -rMax, rMax), expo(assist * 18, dt));
            F -= left * (vy * P.sideGrip * assist);
        }
        float kin = P.lowSpeedBlend > 0 ? 1 - smooth(P.lowSpeedBlend * 0.5f, P.lowSpeedBlend, speed) : 0;   // walking pace: follow the wheels
        if (kin > 0) { c.yawRate = lerpf(c.yawRate, vx * tanf(delta) / L, kin); F -= left * (vy * 8.0f * kin); }
        if (speed < 0.3f && throttle < 0.05f && !reversing && c.towM <= 0) { vec3 vt = c.v - up * dot(c.v, up), gt = V(0, -P.gravity, 0); gt -= up * dot(gt, up); F = vt * (-12.0f) - gt; }   /* stopped is stopped: the tyres hold it on a slope */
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
            GroundHit gb; groundAt(world, orgX + c.p.x, orgZ + c.p.z, gb, c.p.y); float h0 = c.p.y - S.cgH - gb.h, vy = c.v.y;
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
    bool wheelsOn = c.grounded && !c.tumbling && !c.inAir; int down = 0; float skid = 0, dBump[4];
    c.puddle = wheelsOn ? puddleAt(orgX + c.p.x, orgZ + c.p.z, c.groundN.y) : 0;
    float side = smooth(6 * DEGR, 22 * DEGR, fabsf(beta)) * smooth(3, 8, speed);
    for (int i = 0; i < 4; i++) {
        bool front = i < 2; vec3 wa = c.p + qrot(c.q, c.wheelLocal(i)); GroundHit gw; groundAt(world, orgX + wa.x, orgZ + wa.z, gw, c.p.y);
        float x = S.Ls + S.wheelR - (wa.y - gw.h) * gw.n.y; bool on = wheelsOn && x > -0.15f;
        c.contact[i] = on; if (on) down++;
        c.comp[i] = lerpf(c.comp[i], on ? clampf(x, 0, S.Ls) : 0.0f, expo(on ? 30.0f : 6.0f, dt));
        bool drv = S.drive == 2 || (S.drive == 0 ? front : !front); float want = locked[i] || (!front && hb > 0.5f) ? 0.0f : wheelsOn ? vx + spin[i] * 25.0f * sgnf(drive) : drv ? vx + throttle * 20.0f : c.om[i];
        c.om[i] = lerpf(c.om[i], want, expo(on ? 26.0f : 5.0f, dt)); c.wheelRot[i] += c.om[i] / S.wheelR * dt;
        // the grip under this one wheel, and the ground's height there against the level the car stands at
        float health = c.part[PT_TYRE + i], pud = on ? puddleAt(orgX + wa.x, orgZ + wa.z, gw.n.y) : 0;
        c.mu[i] = tyreMu(gw.surf, S.tyre, pud, speed) * (c.flat(i) ? 0.5f : 0.8f + 0.2f * smooth(0, 0.5f, health)) * (0.92f + 0.08f * c.part[PT_SUSP]);
        float was = c.bump[i]; c.bump[i] = lerpf(was, on ? clampf(x - S.Ls * 0.38f, -0.3f, 0.3f) : 0.0f, expo(28, dt)); dBump[i] = clampf((c.bump[i] - was) / dt, -4, 4);
        float sl = front ? side * 0.6f + (assistPush ? 0.22f : 0) : side + (hb > 0.5f && speed > 3 ? 0.6f : 0);   // pushing wide squeals, but doesn't smoke
        if (drv) sl = tmax(sl, clampf((wheelspin - 0.25f) * 1.6f, 0, 1));
        if (locked[i]) sl = tmax(sl, 0.7f);
        c.slip[i] = on ? clampf(sl, 0, 1) : 0; skid += c.slip[i];
        if (!c.flat(i)) c.part[PT_TYRE + i] = tmax(0.03f, health - (c.slip[i] * 0.0011f + speed * 4e-7f) * (S.tyre == 1 ? 1.6f : 1.0f) * dt);   // they wear with every slide, but only damage bursts one
    }
    c.wheelsDown = down; c.skid = skid / 4;
    float tp = wheelsOn ? clampf(tax * 0.004f, -0.07f, 0.07f) : 0, tr = wheelsOn ? clampf(-tay * 0.0045f, -0.085f, 0.085f) : 0;
    if (S.bike) tr = wheelsOn ? clampf(atanf(tay / g) * 0.9f, -0.9f, 0.9f) * smooth(1.5f, 7.0f, speed) : 0;   // a bike leans INTO the corner, as far as the corner asks
    else if (S.wheelbase > 4) { tp *= 0.5f; tr *= 0.7f; }
    if (S.trL > 0) trailerStep(c, world, orgX, orgZ, dt);
    if (S.bike || !wheelsOn) {   // in the air there's nothing to push against; a bike balances instead
        c.pitchV += ((tp - c.pitchA) * 110 - c.pitchV * 13) * dt; c.pitchA += c.pitchV * dt;
        c.rollV += ((tr - c.rollA) * 110 - c.rollV * 13) * dt; c.rollA += c.rollV * dt;
        c.heaveV += (-c.heave * 170 - c.heaveV * 11) * dt; c.heave = clampf(c.heave + c.heaveV * dt, -0.28f, 0.2f);
        for (int i = 0; i < 4; i++) c.load[i] = wheelsOn ? tmax(N0[i >> 1] + (i < 2 ? -0.5f : 0.5f) * c.axPrev * P.loadTransfer, g * 0.04f) : 0;
        if (!wheelsOn && !c.inAir) for (int i = 0; i < 4; i++) c.load[i] = N0[i >> 1];
    } else {   // the body rides on four springs: it squats, dives, leans and bounces, and what each spring pushes back with is that wheel's load
        float sus = c.part[PT_SUSP], K = 90 * S.spring * (0.7f + 0.3f * sus), D = sqrtf(K) * S.damp * (0.2f + 0.8f * sus), ht = S.track * 0.5f, hp_ = 0.57f, hr = 0.34f, arb = 30 * S.arb * (S.wheelbase > 4 ? 2.0f : 1.0f), sF = 0, sP = 0, sR = 0;
        for (int i = 0; i < 4; i++) {
            float x = (i & 1) ? ht : -ht, z = i < 2 ? -a : b, sh = N0[i >> 1] / g, y = c.heave - z * c.pitchA + x * c.rollA, dy = c.heaveV - z * c.pitchV + x * c.rollV;
            float f = sh * (K * (c.bump[i] - y) + D * (dBump[i] - dy)) - sgnf(x) * arb * c.rollA * sh / ht; float N = c.contact[i] ? clampf(N0[i >> 1] + f, 0, N0[i >> 1] * 2.5f) : 0;
            c.load[i] = N; f = N - N0[i >> 1]; sF += f; sP -= f * z; sR += f * x;
        }
        c.heaveV += sF * dt; c.pitchV += (sP + tax * hp_) / (a * b) * dt; c.rollV += (sR - tay * hr) / (ht * ht) * dt;
        c.heave = clampf(c.heave + c.heaveV * dt, -0.28f, 0.2f); c.pitchA = clampf(c.pitchA + c.pitchV * dt, -0.12f, 0.12f); c.rollA = clampf(c.rollA + c.rollV * dt, -0.14f, 0.14f);
        if (fabsf(c.heave) >= 0.2f && c.heave * c.heaveV > 0) c.heaveV *= 0.5f; if (fabsf(c.pitchA) >= 0.12f) c.pitchV = 0; if (fabsf(c.rollA) >= 0.14f) c.rollV = 0;
    }
    for (int i = 0; i < 4; i++) { float s = S.wheelR * (c.flat(i) ? 0.17f : 0.035f) * clampf(c.load[i] / N0[i >> 1], 0, 2.2f); c.squash[i] = lerpf(c.squash[i], tmin(s, S.wheelR * 0.24f), expo(40, dt)); }
    c.vq = qnorm(qmul(c.q, qmul(qaxis(V(1, 0, 0), c.pitchA), qaxis(V(0, 0, 1), c.rollA))));
    if (c.up().y < 0.2f) c.upsideT += dt; else c.upsideT = 0;
    c.lastHit += dt;
}
// footprint circles for bumping into things: three along the length of a car, more down a long truck, then the trailer's
struct Rings { vec3 p[20]; int n, nc; float r; };   // the first nc are the vehicle itself, the rest its trailer
static void carCircles(const Car& c, Rings& o) {
    float r = o.r = CARS[c.id].wid * 0.5f, hl = CARS[c.id].len * 0.5f - r; vec3 f = c.fwd(); f.y = 0; f = norm(f); o.nc = isHeavy(c.id) ? (int)clampf(ceilf(2 * hl / (r * 1.35f)) + 1, 3, 9) : 3;
    for (int i = 0; i < o.nc; i++) o.p[i] = c.p + f * (hl - 2 * hl * i / (o.nc - 1)); o.n = o.nc;
    if (c.st.trL > 0) { vec3 h = c.hitch(), b = norm(fwdOfYaw(c.trYaw) + V(0, c.trSlope, 0)); h.y += c.st.cgH - HITCH_Y; float z0 = -TRAIL_FRONT + r, z1 = TRAIL_BACK - r; const int K = 7; for (int i = 0; i < K; i++) o.p[o.n++] = h - b * (z0 + (z1 - z0) * i / (K - 1)); }
}
// how a point on ring k is moving: the trailer turns about its hitch, not with the cab
static vec3 ringVel(const Car& c, const Rings& o, int k, vec3 at) { if (k < o.nc) return c.v + cross(c.w, at - c.p); vec3 h = c.hitch(); return c.v + cross(c.w, h - c.p) + cross(V(0, c.trRate, 0), at - h); }
// returns the impact speed of the worst hit (for sounds and sparks). slack trims the outline: the traffic's long trucks get
// some so they don't hang up on every lamp post they turn past, and their trailers clear corners
static float collideStatic(Car& c, const World& w, double orgX, double orgZ, float slack = 0) {
    Rings cs; carCircles(c, cs); float r = cs.r - slack; float worst = 0; const int nk = slack > 0 ? cs.nc : cs.n;
    int ccx = (int)floor((orgX + c.p.x) / CHUNK), ccz = (int)floor((orgZ + c.p.z) / CHUNK);
    for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
        auto it = w.chunks.find(ckey(ccx + dx, ccz + dz)); if (it == w.chunks.end() || it->second.lod != 0 || !it->second.data) continue; const ChunkData* d = it->second.data;
        float ox = (float)((ccx + dx) * (double)CHUNK - orgX), oz = (float)((ccz + dz) * (double)CHUNK - orgZ);
        for (int k = 0; k < nk; k++) {
            float px = cs.p[k].x - ox, pz = cs.p[k].z - oz; if (px < -60 || pz < -60 || px > CHUNK + 60 || pz > CHUNK + 60) continue;   /* a big building can overhang its own chunk by this much */
            auto resolve = [&](float nx, float nz, float pen) {
                vec3 n = V(nx, 0, nz);
                if (k >= cs.nc) {   /* the trailer: what pushes it sideways swings it round the hitch, what pushes along it stops the truck */
                    vec3 h = c.hitch(), f = fwdOfYaw(c.trYaw), left = V(f.z, 0, -f.x); float back = tmax(dot(h - cs.p[k], f), 2.0f), al = fabsf(dot(n, f)); c.trYaw = wrapAngle(c.trYaw - clampf(dot(n, left) * pen / back, -0.1f, 0.1f)); c.p += n * (pen * (0.25f + 0.75f * al));
                    float vn = dot(c.v, n); if (vn < 0) { c.v -= n * (vn * al); worst = tmax(worst, -vn * al); } return; }
                c.p += n * pen; vec3 at = cs.p[k] - n * r; vec3 ra = at - c.p; vec3 vp = c.v + cross(c.w, ra); float vn = dot(vp, n); if (vn >= 0) return;
                float den = 1.0f / c.st.mass + dot(n, cross(c.invI(cross(ra, n)), ra)); float j = -(1.25f) * vn / den; c.applyImpulse(at, n * j);
                vec3 vt = vp - n * vn; float vtl = len(vt); if (vtl > 0.01f) { float jt = tmin(j * 0.3f, vtl * c.st.mass * 0.5f); c.applyImpulse(at, vt * (-jt / vtl)); }
                worst = tmax(worst, -vn);
            };
            for (const Wall& wl : d->walls) {   // crash barriers, for cars on the same deck
                if (fabsf(c.p.y - wl.y) > 1.8f) continue; float ex = wl.bx - wl.ax, ez = wl.bz - wl.az, l2 = ex * ex + ez * ez, t = l2 > 1e-6f ? clampf(((px - wl.ax) * ex + (pz - wl.az) * ez) / l2, 0, 1) : 0;
                float ddx = px - wl.ax - ex * t, ddz = pz - wl.az - ez * t, dd = ddx * ddx + ddz * ddz, rr = r + 0.16f; if (dd >= rr * rr || dd < 1e-6f) continue; float l = sqrtf(dd); resolve(ddx / l, ddz / l, rr - l); carCircles(c, cs); px = cs.p[k].x - ox; pz = cs.p[k].z - oz; }
            for (const Circ& ci : d->circs) { if (c.p.y - 0.4f > ci.y1) continue; float ddx = px - ci.x, ddz = pz - ci.z; float dd = ddx * ddx + ddz * ddz, rr = r + ci.r; if (dd >= rr * rr || dd < 1e-6f) continue; float l = sqrtf(dd); resolve(ddx / l, ddz / l, rr - l); }
            for (const Box2& b : d->boxes) {
                // turn the point into the box's own axes, and the push back out of them
                float mx = (b.x0 + b.x1) * 0.5f, mz = (b.z0 + b.z1) * 0.5f, hx = (b.x1 - b.x0) * 0.5f, hz = (b.z1 - b.z0) * 0.5f, wx = px - mx, wz = pz - mz, lx = wx * b.c + wz * b.s, lz = wz * b.c - wx * b.s;
                if (fabsf(lx) > hx + r || fabsf(lz) > hz + r || c.p.y - 0.4f > b.y1) continue; auto push = [&](float nx, float nz, float pen) { resolve(nx * b.c - nz * b.s, nx * b.s + nz * b.c, pen); };
                float ddx = lx - clampf(lx, -hx, hx), ddz = lz - clampf(lz, -hz, hz), dd = ddx * ddx + ddz * ddz;
                if (dd > 1e-6f) { if (dd >= r * r) continue; float l = sqrtf(dd); push(ddx / l, ddz / l, r - l); }
                else { float e0 = lx + hx, e1 = hx - lx, e2 = lz + hz, e3 = hz - lz; float mn = tmin(tmin(e0, e1), tmin(e2, e3)); if (mn == e0) push(-1, 0, e0 + r); else if (mn == e1) push(1, 0, e1 + r); else if (mn == e2) push(0, -1, e2 + r); else push(0, 1, e3 + r); }
                carCircles(c, cs); px = cs.p[k].x - ox; pz = cs.p[k].z - oz;
            }
        }
    }
    if (worst > 1) c.lastHit = 0;
    return worst;
}
static float collideCars(Car& a, Car& b) {
    Rings ca, cb; carCircles(a, ca); carCircles(b, cb); float worst = 0, ra = ca.r, rb = cb.r;
    for (int i = 0; i < ca.n; i++) for (int j = 0; j < cb.n; j++) {
        vec3 d = ca.p[i] - cb.p[j]; if (fabsf(d.y) > 2.5f) continue; d.y = 0; float l2 = d.x * d.x + d.z * d.z, rr = ra + rb; if (l2 >= rr * rr || l2 < 1e-6f) continue;
        float l = sqrtf(l2); vec3 n = d * (1.0f / l); float pen = rr - l; float ma = a.st.mass, mb = b.st.mass;
        vec3 pa = n * (pen * mb / (ma + mb)), pb = n * (-pen * ma / (ma + mb)); a.p += pa; b.p += pb; if (ca.n + cb.n > 6) { for (int k = 0; k < ca.n; k++) ca.p[k] += pa; for (int k = 0; k < cb.n; k++) cb.p[k] += pb; }   /* long ones touch in several places at once: only push them apart once */
        vec3 at = (ca.p[i] + cb.p[j]) * 0.5f; bool ta = i >= ca.nc, tb = j >= cb.nc; vec3 r1 = ta ? V(0, 0, 0) : at - a.p, r2 = tb ? V(0, 0, 0) : at - b.p; vec3 vrel = ringVel(a, ca, i, at) - ringVel(b, cb, j, at); float vn = dot(vrel, n); if (vn >= 0) continue;   /* a knock on a trailer shoves the truck but doesn't spin it */
        float den = 1 / ma + 1 / mb + dot(n, cross(a.invI(cross(r1, n)), r1)) + dot(n, cross(b.invI(cross(r2, n)), r2)); float jm = -1.3f * vn / den;
        a.applyImpulse(a.p + r1, n * jm); b.applyImpulse(b.p + r2, n * -jm); worst = tmax(worst, -vn); a.lastHit = b.lastHit = 0;
    }
    return worst;
}

// how much of a crash each side feels: the lighter one gets the worst of it (1 each for two of the same weight)
static float crashShare(const Car& me, const Car& other) { return clampf(2 * other.st.mass / (me.st.mass + other.st.mass), 0.1f, 1.6f); }

// ------------------------------------------------------------------ following a path (racers and traffic)
struct Path {
    std::vector<DP> p; std::vector<float> s;   // world points and the distance along to each
    void finish() { s.resize(p.size()); for (size_t i = 0; i < p.size(); i++) s[i] = i ? s[i - 1] + (float)sqrt((p[i].x - p[i - 1].x) * (p[i].x - p[i - 1].x) + (p[i].z - p[i - 1].z) * (p[i].z - p[i - 1].z)) : 0; }
    float length() const { return s.empty() ? 0 : s.back(); }
    // nearest index to a point, looking near a previous guess
    int nearest(double x, double z, int guess, int window, float y = NOY) const {   // y tells a road apart from the one it crosses on a bridge
        int n = (int)p.size(), best = tmin(tmax(guess, 0), n - 1); double bd = 1e30; int a = tmax(0, guess - window), b = tmin(n - 1, guess + window);
        for (int i = a; i <= b; i++) { double d = (p[i].x - x) * (p[i].x - x) + (p[i].z - z) * (p[i].z - z); if (y != NOY && p[i].y != NOY && fabsf(p[i].y - y) > 3.5f) d += 2500; if (d < bd) { bd = d; best = i; } } return best;
    }
    double d2(int i, double x, double z) const { return (p[i].x - x) * (p[i].x - x) + (p[i].z - z) * (p[i].z - z); }
    // on a loop, the end and the start are the same place: look across the seam too
    int nearestL(double x, double z, int guess, int window, bool loop) const {
        int i = nearest(x, z, guess, window); int n = (int)p.size(); if (!loop || n < 2 * window) return i;
        if (i > n - window - 2) { int j = nearest(x, z, 0, window); if (d2(j, x, z) < d2(i, x, z)) i = j; }
        else if (i < window + 2) { int j = nearest(x, z, n - 1, window); if (d2(j, x, z) < d2(i, x, z) - 1) i = j; }
        return i;
    }
    DP at(float dist) const { if (p.empty()) { DP z = { 0, 0 }; return z; } if (dist <= 0) return p[0]; if (dist >= s.back()) return p.back(); int lo = 0, hi = (int)s.size() - 1; while (hi - lo > 1) { int mi = (lo + hi) / 2; if (s[mi] <= dist) lo = mi; else hi = mi; } double t = (dist - s[lo]) / tmax(s[hi] - s[lo], 0.001f); DP r = { p[lo].x + (p[hi].x - p[lo].x) * t, p[lo].z + (p[hi].z - p[lo].z) * t }; if (p[lo].y != NOY && p[hi].y != NOY) r.y = lerpf(p[lo].y, p[hi].y, (float)t); return r; }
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
    float look = 7 + spd * 0.55f + tmax(0.0f, c.st.wheelbase - 3.2f) * 0.8f; const float PL = path.length();
    auto ahead = [&](float s) { return path.at(loop && s >= PL ? fmodf(s, PL) : s); };   // on a loop, carry on looking past the finish line into the next lap: there may be a corner right after it
    DP tp = ahead(here + look);
    // keep to a lane: offset to the right of the path direction
    DP ta = ahead(here + look - 2), tb = ahead(here + look + 2); double ddx = tb.x - ta.x, ddz = tb.z - ta.z, dl = sqrt(ddx * ddx + ddz * ddz) + 1e-6; double sx = -ddz / dl, sz = ddx / dl;
    double tx = tp.x + sx * d.lane, tz = tp.z + sz * d.lane;
    vec3 to = V((float)(tx - wx), 0, (float)(tz - wz)); vec3 f = c.fwd(); f.y = 0; f = norm(f); vec3 r = c.right(); r.y = 0; r = norm(r);
    float ang = atan2f(dot(to, r), dot(to, f)); in.steer = clampf(ang * 2.2f, -1, 1);
    // corner speed: look ahead for curvature
    float mu = c.st.grip * 1.15f * d.skill, target = d.limit; float brakeA = 8.5f * d.skill;
    for (float a = 8; a < 30 + spd * spd / (2 * brakeA); a += 6) {
        float sa = here + a; if (!loop && sa > path.length() - 8) break;
        DP p0 = ahead(sa - 6), p1 = ahead(sa), p2 = ahead(sa + 6);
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
