// parts.h - the parts catalogue, craft made of parts, the historical aircraft (built from the very same parts),
// the mass / balance / lift analysis the workshop shows, and the aircraft mesh (moving surfaces, props, gear).
// Body frame: +x right wing, +y up, +z nose. Lengths in metres, masses in kg, power in kW, thrust in N.
#pragma once
#include "render.h"

enum Kind { K_FUSE, K_COCKPIT, K_WING, K_HTAIL, K_VTAIL, K_ENGINE, K_GEAR, K_TANK, K_CARGO, K_COUNT };
static const char* KIND_NAME[K_COUNT] = { "FUSELAGE", "COCKPIT", "WING", "TAILPLANE", "FIN", "ENGINE", "GEAR", "FUEL TANK", "CARGO" };
enum EngT { E_PROP, E_JET, E_ROCKET };
enum GearT { G_MAIN, G_TAIL, G_NOSE, G_SKID };
enum Look { L_PAINT = 6, L_FABRIC = 7, L_METAL = 8, L_WOOD = 9 };

struct PartDef {
    const char* name; int kind; int tech; float cost; const char* desc;
    float mass;                  // kg; for fuselages kg per m^2 of skin, for surfaces kg per m^2 of area
    int look;
    float L, Wd, Ht, rear, front;   // fuselage-like defaults
    float span, chord, taper, maxSweep, clmax, cd0, mcrit, glim; int flaps;   // surfaces
    int eng; float power, propD, sfc, critAlt; int cyl; float rpmMax;   // engines (power kW, or thrust N for jets/rockets)
    int gear, retract; float strut, wheelR;   // gear
    float cap;                   // fuel kg (tanks) or payload kg (cargo)
};
#define FUSE(n, t, c, d, m, lk, L, W, H, r, f) { n, K_FUSE, t, c, d, m, lk, L, W, H, r, f }
static const PartDef DEFS[] = {
    // ---- 0: Pioneer aviation
    FUSE("WOOD FRAME FUSELAGE", 0, 140, "A box of ash longerons and piano wire, doped linen over the top. Cheap and light.", 6, L_WOOD, 2.2f, 0.8f, 0.9f, 1, 1),
    FUSE("FABRIC TAIL BOOM", 0, 90, "A tapering fabric-covered tail frame. Puts the tail feathers out where they work.", 4, L_FABRIC, 3.5f, 0.8f, 0.9f, 0.15f, 1),
    { "OPEN COCKPIT", K_COCKPIT, 0, 250, "A wicker seat, a stick and the wind in your face. Pilot included.", 95, L_WOOD, 1.2f, 0.8f, 0.9f, 1, 1 },
    { "FABRIC WING", K_WING, 0, 40, "Spruce spars and linen. Gentle stall, little else. No flaps.", 4.5f, L_FABRIC, 0,0,0,0,0, 4.0f, 1.7f, 1.0f, 10, 1.35f, 0.012f, 0.68f, 5.5f, 0 },
    { "FABRIC TAILPLANE", K_HTAIL, 0, 40, "A horizontal stabiliser with elevators. Keeps the nose where you put it.", 4.5f, L_FABRIC, 0,0,0,0,0, 1.2f, 0.9f, 0.8f, 20, 1.1f, 0.012f, 0.7f, 6, 0 },
    { "FABRIC FIN", K_VTAIL, 0, 40, "A fin and rudder. Without one an aeroplane flies sideways, then backwards.", 4.5f, L_FABRIC, 0,0,0,0,0, 1.0f, 0.9f, 0.6f, 30, 1.1f, 0.012f, 0.7f, 6, 0 },
    { "ANZANI 3-CYL 25HP", K_ENGINE, 0, 400, "The fan-shaped triple that took Bleriot across the Channel in 1909. Barely enough.", 66, L_METAL, 0.5f,0,0,0,0, 0,0,0,0,0,0,0,0,0, E_PROP, 21, 2.08f, 0.40f, 0, 3, 1400 },
    { "GNOME OMEGA 50HP", K_ENGINE, 0, 900, "A rotary: the whole engine spins with the propeller. Sprays castor oil everywhere.", 76, L_METAL, 0.5f,0,0,0,0, 0,0,0,0,0,0,0,0,0, E_PROP, 37, 2.4f, 0.45f, 0, 7, 1200 },
    { "BUNGEE MAIN GEAR", K_GEAR, 0, 120, "Two wire wheels sprung on rubber cord. Mirrored automatically.", 9, L_WOOD, 0,0,0,0,0, 0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0, G_MAIN, 0, 0.9f, 0.35f },
    { "TAIL SKID", K_GEAR, 0, 30, "An ash skid under the tail. Drags along the ground: free brakes.", 4, L_WOOD, 0,0,0,0,0, 0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0, G_SKID, 0, 0.35f, 0.05f },
    { "SMALL FUEL TANK", K_TANK, 0, 80, "40 kg of petrol in a brass-riveted can.", 4, L_METAL, 0.6f, 0.5f, 0.5f, 1, 1, 0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0, 0,0,0,0, 40 },
    // ---- 1: Biplane rigging
    { "CLERGET 9B 130HP", K_ENGINE, 1, 1600, "The rotary of the Sopwith Camel. Its gyroscope throws the nose around in turns.", 173, L_METAL, 0.6f,0,0,0,0, 0,0,0,0,0,0,0,0,0, E_PROP, 97, 2.6f, 0.42f, 0, 9, 1250 },
    { "BRACED WING", K_WING, 1, 60, "A wire-braced bay for biplanes: stack two of these. Strong, but the wires drag.", 6, L_FABRIC, 0,0,0,0,0, 4.1f, 1.4f, 1.0f, 10, 1.4f, 0.016f, 0.66f, 8, 0 },
    // ---- 2: Light aircraft
    { "CONTINENTAL A-65", K_ENGINE, 2, 1200, "A flat-four with an aircooled hum. Sips fuel. The Cub's engine.", 77, L_METAL, 0.6f,0,0,0,0, 0,0,0,0,0,0,0,0,0, E_PROP, 48.5f, 1.83f, 0.30f, 0, 4, 2350 },
    { "ENCLOSED CABIN", K_COCKPIT, 2, 600, "Doors, windows, a heater that doesn't work. Pilot included.", 120, L_FABRIC, 1.8f, 0.8f, 1.2f, 1, 1 },
    { "STEERABLE TAILWHEEL", K_GEAR, 2, 120, "A small tailwheel linked to the rudder pedals.", 6, L_METAL, 0,0,0,0,0, 0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0, G_TAIL, 0, 0.35f, 0.13f },
    // ---- 3: Flaps
    { "FLAPPED WING", K_WING, 3, 70, "Fabric wing with split flaps: slower landings, steeper approaches.", 5.5f, L_FABRIC, 0,0,0,0,0, 4.5f, 1.6f, 0.8f, 10, 1.45f, 0.011f, 0.68f, 6, 1 },
    { "MEDIUM FUEL TANK", K_TANK, 3, 200, "150 kg of fuel.", 12, L_METAL, 1.0f, 0.7f, 0.7f, 1, 1, 0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0, 0,0,0,0, 150 },
    // ---- 4: Monocoque
    FUSE("METAL FUSELAGE", 4, 220, "Stressed-skin aluminium. Heavier than wood, slipperier, much stronger.", 22, L_METAL, 3.0f, 1.1f, 1.3f, 1, 1),
    FUSE("METAL TAIL CONE", 4, 160, "A riveted tail cone that tapers to a point.", 18, L_METAL, 4.0f, 1.0f, 1.2f, 0.2f, 1),
    FUSE("METAL NOSE CONE", 4, 160, "A rounded aluminium nose. Smooth air, less drag.", 18, L_METAL, 1.6f, 1.1f, 1.2f, 1, 0.25f),
    { "STRESSED-SKIN WING", K_WING, 4, 120, "All-metal cantilever wing with flaps. Fast, strong, a sharper stall.", 20, L_METAL, 0,0,0,0,0, 5.0f, 2.2f, 0.5f, 20, 1.5f, 0.0085f, 0.72f, 9, 1 },
    { "METAL TAILPLANE", K_HTAIL, 4, 100, "Aluminium stabiliser and elevators.", 15, L_METAL, 0,0,0,0,0, 1.6f, 1.2f, 0.6f, 25, 1.1f, 0.009f, 0.74f, 9, 0 },
    { "METAL FIN", K_VTAIL, 4, 100, "Aluminium fin and rudder.", 15, L_METAL, 0,0,0,0,0, 1.3f, 1.3f, 0.5f, 35, 1.1f, 0.009f, 0.74f, 9, 0 },
    { "CARGO HOLD S", K_CARGO, 4, 600, "A fuselage bay for 400 kg of mail, crates or passengers.", 60, L_METAL, 2.0f, 1.2f, 1.4f, 1, 1, 0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0, 0,0,0,0, 400 },
    // ---- 5: Radial power
    { "WRIGHT CYCLONE 1100HP", K_ENGINE, 5, 5000, "A nine-cylinder radial the size of a dustbin lid. The DC-3's heartbeat.", 600, L_METAL, 2.4f,0,0,0,0, 0,0,0,0,0,0,0,0,0, E_PROP, 820, 3.5f, 0.29f, 2500, 9, 2200 },
    { "NOSE WHEEL", K_GEAR, 5, 400, "A steerable nose wheel: a tricycle sits level and can't ground-loop.", 30, L_METAL, 0,0,0,0,0, 0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0, G_NOSE, 0, 1.0f, 0.3f },
    { "CARGO HOLD L", K_CARGO, 5, 2500, "A wide hold for 3000 kg. Stretch it for more.", 300, L_METAL, 6.0f, 2.4f, 2.4f, 1, 1, 0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0, 0,0,0,0, 3000 },
    { "LARGE FUEL TANK", K_TANK, 5, 800, "600 kg of fuel.", 40, L_METAL, 2.0f, 1.0f, 1.0f, 1, 1, 0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0, 0,0,0,0, 600 },
    { "HEAVY MAIN GEAR", K_GEAR, 5, 1500, "Oleo struts and big tyres for heavy aircraft. Retractable (G).", 180, L_METAL, 0,0,0,0,0, 0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0, G_MAIN, 1, 1.8f, 0.6f },
    // ---- 6: Liquid-cooled V12
    { "ROLLS-ROYCE MERLIN II", K_ENGINE, 6, 6000, "The V12 of the Spitfire and Hurricane. Supercharged to 5000 m.", 630, L_METAL, 1.8f,0,0,0,0, 0,0,0,0,0,0,0,0,0, E_PROP, 768, 3.27f, 0.29f, 5000, 12, 3000 },
    { "RETRACTABLE MAIN GEAR", K_GEAR, 6, 1600, "Folds into the wings with G. Less drag, more to forget.", 70, L_METAL, 0,0,0,0,0, 0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0, G_MAIN, 1, 1.2f, 0.33f },
    { "RETRACTABLE TAILWHEEL", K_GEAR, 6, 400, "A tailwheel that tucks away.", 12, L_METAL, 0,0,0,0,0, 0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0, G_TAIL, 1, 0.4f, 0.14f },
    { "BUBBLE CANOPY", K_COCKPIT, 6, 1200, "A sliding perspex canopy. Pilot included, wind not.", 130, L_METAL, 1.8f, 0.9f, 1.3f, 1, 1 },
    // ---- 7: Laminar flow
    { "LAMINAR WING", K_WING, 7, 220, "A laminar-flow section held to fine tolerances. The Mustang's secret.", 21, L_METAL, 0,0,0,0,0, 5.6f, 2.6f, 0.45f, 20, 1.45f, 0.0062f, 0.75f, 9, 1 },
    { "PACKARD MERLIN V-1650", K_ENGINE, 7, 9000, "Two-stage supercharged Merlin. Full power all the way to 7600 m.", 745, L_METAL, 1.9f,0,0,0,0, 0,0,0,0,0,0,0,0,0, E_PROP, 1111, 3.4f, 0.30f, 7600, 12, 3000 },
    // ---- 8: Turbojet
    { "JUNKERS JUMO 004", K_ENGINE, 8, 8000, "The first production turbojet. Slow to spool, thirsty, 8.8 kN.", 745, L_METAL, 3.9f,0,0,0,0, 0,0,0,0,0,0,0,0,0, E_JET, 8800, 0.8f, 0.143f, 0, 0, 8700 },
    { "RETRACTABLE NOSE GEAR", K_GEAR, 8, 1500, "A nose leg that retracts forwards.", 60, L_METAL, 0,0,0,0,0, 0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0, G_NOSE, 1, 1.1f, 0.3f },
    { "JET FUEL TANK", K_TANK, 8, 1200, "900 kg of kerosene.", 50, L_METAL, 3.0f, 1.0f, 1.0f, 1, 1, 0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0, 0,0,0,0, 900 },
    // ---- 9: Swept wing
    { "SWEPT WING", K_WING, 9, 300, "Swept back to 45 degrees: pushes the shock waves out towards Mach 0.9.", 22, L_METAL, 0,0,0,0,0, 5.6f, 3.3f, 0.45f, 45, 1.3f, 0.0062f, 0.86f, 9, 1 },
    { "SWEPT TAILPLANE", K_HTAIL, 9, 200, "A swept, all-flying tail.", 18, L_METAL, 0,0,0,0,0, 2.2f, 1.4f, 0.5f, 45, 1.1f, 0.007f, 0.88f, 9, 0 },
    { "SWEPT FIN", K_VTAIL, 9, 200, "A swept fin and rudder.", 18, L_METAL, 0,0,0,0,0, 2.0f, 2.1f, 0.4f, 50, 1.1f, 0.007f, 0.88f, 9, 0 },
    { "GENERAL ELECTRIC J47", K_ENGINE, 9, 18000, "Axial-flow turbojet, 26 kN. Powers the Sabre.", 1150, L_METAL, 3.7f,0,0,0,0, 0,0,0,0,0,0,0,0,0, E_JET, 26300, 1.0f, 0.105f, 0, 0, 7950 },
    // ---- 10: Rocketry
    { "REACTION MOTORS XLR11", K_ENGINE, 10, 25000, "Four rocket chambers, 26.7 kN. Burns a tank in under three minutes.", 95, L_METAL, 1.2f,0,0,0,0, 0,0,0,0,0,0,0,0,0, E_ROCKET, 26700, 1.2f, 1.83f, 0, 4, 0 },
    { "THIN WING", K_WING, 10, 400, "An 8% section milled from solid plate. Built for 18 g and Mach 1.", 24, L_PAINT, 0,0,0,0,0, 4.3f, 1.95f, 0.55f, 20, 1.2f, 0.0058f, 0.9f, 18, 0 },
    { "THIN TAILPLANE", K_HTAIL, 10, 300, "An all-moving thin stabiliser that still works past Mach 1.", 24, L_PAINT, 0,0,0,0,0, 1.6f, 1.0f, 0.6f, 30, 1.1f, 0.006f, 0.95f, 18, 0 },
    { "PROPELLANT TANK", K_TANK, 10, 2000, "2300 kg of alcohol and liquid oxygen.", 150, L_METAL, 4.0f, 1.3f, 1.3f, 1, 1, 0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0, 0,0,0,0, 2300 },
};
static const int NDEFS = (int)(sizeof DEFS / sizeof DEFS[0]);
static int defByName(const char* n) { for (int i = 0; i < NDEFS; i++) if (!strcmp(DEFS[i].name, n)) return i; return -1; }

struct Tech { const char* name; int cost; int req[2]; const char* desc; };
static const Tech TECHS[] = {
    { "PIONEER AVIATION", 0, { -1, -1 }, "Wood, wire and linen. Where everybody starts." },
    { "BIPLANE RIGGING", 15, { 0, -1 }, "Two wings braced together: more lift from a small span. Plans: Sopwith Camel." },
    { "LIGHT AIRCRAFT", 25, { 0, -1 }, "Reliable flat engines, closed cabins, steerable tailwheels. Plans: Piper J-3 Cub." },
    { "FLAPS", 35, { 2, -1 }, "Trailing-edge flaps for slow landings, and bigger tanks." },
    { "MONOCOQUE", 60, { 1, 3 }, "Stressed aluminium skins: metal fuselages, wings and cargo holds." },
    { "RADIAL POWER", 80, { 4, -1 }, "Big radials, nose wheels and heavy gear. Plans: Douglas DC-3." },
    { "LIQUID-COOLED V12", 100, { 4, -1 }, "The Merlin, retractable gear, bubble canopies. Plans: Supermarine Spitfire Mk I." },
    { "LAMINAR FLOW", 160, { 6, -1 }, "Low-drag wings and two-stage superchargers. Plans: North American P-51D Mustang." },
    { "TURBOJET", 260, { 6, -1 }, "Gas turbines. No propeller at all. Plans: Messerschmitt Me 262." },
    { "SWEPT WING", 360, { 8, 7 }, "Swept surfaces for high Mach numbers. Plans: North American F-86 Sabre." },
    { "ROCKETRY", 300, { 9, -1 }, "Rocket motors and razor-thin wings. Plans: Bell X-1." },
};
static const int NTECH = (int)(sizeof TECHS / sizeof TECHS[0]);

struct Paint { const char* name; vec3 top, bot, trim; };
static const Paint PAINTS[] = {
    { "LINEN", { .86f, .8f, .64f }, { .82f, .77f, .62f }, { .35f, .25f, .15f } },
    { "CUB YELLOW", { .98f, .78f, .12f }, { .98f, .78f, .12f }, { .08f, .08f, .08f } },
    { "RAF CAMOUFLAGE", { .33f, .36f, .22f }, { .64f, .74f, .68f }, { .78f, .2f, .16f } },
    { "PC10 KHAKI", { .42f, .38f, .24f }, { .82f, .77f, .62f }, { .8f, .2f, .15f } },
    { "BARE METAL", { .8f, .82f, .84f }, { .78f, .8f, .82f }, { .12f, .14f, .2f } },
    { "OLIVE DRAB", { .32f, .34f, .22f }, { .58f, .6f, .6f }, { .9f, .9f, .9f } },
    { "RLM GREY-GREEN", { .36f, .41f, .32f }, { .6f, .7f, .78f }, { .9f, .8f, .2f } },
    { "RACING RED", { .82f, .12f, .1f }, { .9f, .86f, .76f }, { .95f, .95f, .95f } },
    { "ROCKET ORANGE", { .96f, .5f, .1f }, { .96f, .5f, .1f }, { .1f, .1f, .1f } },
    { "NAVY BLUE", { .14f, .2f, .38f }, { .9f, .9f, .9f }, { .95f, .8f, .2f } },
    { "SKY WHITE", { .94f, .94f, .92f }, { .9f, .9f, .88f }, { .1f, .35f, .7f } },
};
static const int NPAINT = (int)(sizeof PAINTS / sizeof PAINTS[0]);

// a part as placed. Meaning of a..f by kind:
//   fuselage, cockpit, cargo: a length, b width, c rear scale, d front scale, e height   (pos = centre of the front face)
//   wing, tailplane: a semi-span, b root chord, c taper, d dihedral deg, e incidence deg, f sweep deg   (pos = root leading edge)
//   fin: a height, b root chord, c taper, f sweep   (pos = root leading edge)
//   gear: a strut length (attach point to the ground)       engine, tank: -   (pos = front centre)
struct Part { int def; vec3 pos; float a, b, c, d, e, f; };
struct Craft { char name[32]; std::vector<Part> parts; int paint; float fuel; };

static Part makePart(int def, vec3 pos) {
    const PartDef& D = DEFS[def]; Part p; p.def = def; p.pos = pos; p.a = p.b = p.c = p.d = p.e = p.f = 0;
    switch (D.kind) {
    case K_FUSE: case K_COCKPIT: case K_CARGO: p.a = D.L; p.b = D.Wd; p.c = D.rear; p.d = D.front; p.e = D.Ht; break;
    case K_WING: case K_HTAIL: p.a = D.span; p.b = D.chord; p.c = D.taper; p.d = D.kind == K_WING ? 3 : 0; p.e = D.kind == K_WING ? 2 : 0; p.f = 0; break;
    case K_VTAIL: p.a = D.span; p.b = D.chord; p.c = D.taper; p.f = tmin(20.0f, D.maxSweep); break;
    case K_GEAR: p.a = D.strut; break;
    default: break;
    }
    return p;
}
static bool mirrored(const Part& p) { int k = DEFS[p.def].kind; return k == K_WING || k == K_HTAIL || ((k == K_ENGINE || k == K_GEAR || k == K_TANK || k == K_VTAIL) && fabsf(p.pos.x) > 0.05f); }
static float partArea(const Part& p) { int k = DEFS[p.def].kind; if (k == K_WING || k == K_HTAIL) return 2 * p.a * p.b * (1 + p.c) * 0.5f; if (k == K_VTAIL) return p.a * p.b * (1 + p.c) * 0.5f * (mirrored(p) ? 2 : 1); return 0; }
static float partCost(const Part& p) {
    const PartDef& D = DEFS[p.def]; float n = mirrored(p) && D.kind != K_WING && D.kind != K_HTAIL ? 2.0f : 1.0f;
    if (D.kind == K_WING || D.kind == K_HTAIL || D.kind == K_VTAIL) return D.cost * partArea(p);
    if (D.kind == K_FUSE) return D.cost * p.a; if (D.kind == K_CARGO) return D.cost * p.a / D.L;
    return D.cost * n;
}
static float cargoCap(const Part& p) { const PartDef& D = DEFS[p.def]; return D.kind == K_CARGO ? D.cap * p.a / D.L : 0; }
static float engineLen(const PartDef& D) { return D.L; }
static float propR(const PartDef& D) { return D.eng == E_PROP ? D.propD * 0.5f : 0; }

// ------------------------------------------------------------------ point masses for balance and inertia
struct PM { float m; vec3 p; };
static void fusePoints(const Part& p, float kgm2, std::vector<PM>& out) {
    float w0 = p.b * p.d, h0 = p.e * p.d, w1 = p.b * p.c, h1 = p.e * p.c; float per0 = 1.6f * (w0 + h0), per1 = 1.6f * (w1 + h1);
    for (int i = 0; i < 4; i++) { float t = (i + 0.5f) / 4; float per = lerpf(per0, per1, t); PM q; q.m = per * p.a / 4 * kgm2; q.p = p.pos - V(0, 0, p.a * t); out.push_back(q); }
}
static vec3 surfPoint(const Part& p, float eta, float chordFrac, bool left) {   // a point on a surface: eta along span, fraction back along the chord
    const PartDef& D = DEFS[p.def]; float ch = p.b * (1 - (1 - p.c) * eta); float sw = tanf(p.f * DEG) * eta * p.a;
    if (D.kind == K_VTAIL) { vec3 v = p.pos + V(0, eta * p.a, -sw - ch * chordFrac); if (left) v.x = -v.x; return v; }
    float dh = p.d * DEG; vec3 v = p.pos + V(cosf(dh) * eta * p.a, sinf(dh) * eta * p.a, -sw - ch * chordFrac); if (left) v.x = -v.x; return v;
}
static void massPoints(const Craft& c, std::vector<PM>& dry, std::vector<PM>& fuel) {
    dry.clear(); fuel.clear();
    for (const Part& p : c.parts) { const PartDef& D = DEFS[p.def]; bool mir = mirrored(p);
        for (int s = 0; s < (mir ? 2 : 1); s++) { Part q = p; if (s) q.pos.x = -q.pos.x; bool left = s == 1;
            switch (D.kind) {
            case K_FUSE: fusePoints(q, D.mass, dry); break;
            case K_COCKPIT: case K_CARGO: { float m = D.kind == K_CARGO ? D.mass * p.a / D.L : D.mass; PM a = { m, q.pos - V(0, 0, q.a * 0.5f) }; dry.push_back(a); break; }
            case K_WING: case K_HTAIL: case K_VTAIL: { if (D.kind != K_VTAIL && s == 1) break; float area = partArea(p) / ((D.kind == K_VTAIL && mir) ? 2 : 1); float m = area * D.mass;
                int sides = D.kind == K_VTAIL ? 1 : 2; for (int sd = 0; sd < sides; sd++) for (int i = 0; i < 3; i++) { float eta = (i + 0.5f) / 3; PM a = { m / sides / 3 * (1.3f - 0.3f * eta * 2) , surfPoint(q, eta, 0.4f, sd == 1 || left) }; dry.push_back(a); } break; }
            case K_ENGINE: { PM a = { D.mass, q.pos - V(0, 0, engineLen(D) * 0.45f) }; dry.push_back(a); break; }
            case K_GEAR: { PM a = { D.mass, q.pos - V(0, q.a * 0.6f, 0) }; dry.push_back(a); break; }
            case K_TANK: { PM a = { D.mass, q.pos - V(0, 0, D.L * 0.5f) }; dry.push_back(a); PM f = { D.cap, a.p }; fuel.push_back(f); break; }
            default: break; } } }
}
static vec3 centreOf(const std::vector<PM>& v, float* m) { float s = 0; vec3 c = V(0, 0, 0); for (const PM& p : v) { s += p.m; c += p.p * p.m; } if (m) *m = s; return s > 0 ? c * (1 / s) : V(0, 0, 0); }

// ------------------------------------------------------------------ what the workshop shows
struct Analysis {
    float dry, fuelCap, fuelMass, gross, payloadCap, cost, wingArea, span, thrustStatic, power, stallKmh, stallFlapKmh, tw, wingLoad, margin, glim, mac;
    vec3 com, col; int engines, cockpits, wings, htails, vtails, mains, tails, noses, gear; bool retract, flaps;
    std::vector<std::string> warn;
};
static float airDensity(float h) { if (h < 11000) { float T = 288.15f - 0.0065f * h; return 1.225f * powf(T / 288.15f, 4.256f); } return 0.3639f * expf(-(h - 11000) / 6341.6f); }
static float soundSpeed(float h) { float T = h < 11000 ? 288.15f - 0.0065f * h : 216.65f; return sqrtf(1.4f * 287.05f * T); }
static float liftSlope(float ar, float sweepDeg) { float t = tanf(sweepDeg * DEG); return 2 * PI * ar / (2 + sqrtf(ar * ar * (1 + t * t) + 4)); }
static float staticThrust(const PartDef& D, float rho) {
    if (D.eng != E_PROP) return D.power; float P = D.power * 1000, A = PI * D.propD * D.propD * 0.25f; return 0.7f * cbrtf(P * P * 2 * rho * A);
}
static Analysis analyse(const Craft& c, float payload = 0) {
    Analysis a; memset(&a, 0, sizeof(float) * 17); a.com = a.col = V(0, 0, 0); a.engines = a.cockpits = a.wings = a.htails = a.vtails = a.mains = a.tails = a.noses = a.gear = 0; a.retract = a.flaps = false; a.glim = 99;
    std::vector<PM> dry, fuel; massPoints(c, dry, fuel); vec3 cd = centreOf(dry, &a.dry); vec3 cf = centreOf(fuel, &a.fuelCap); a.fuelMass = a.fuelCap * c.fuel;
    float lsum = 0, lz = 0, mac = 0, macW = 0;
    for (const Part& p : c.parts) { const PartDef& D = DEFS[p.def]; bool mir = mirrored(p); int n = mir ? 2 : 1; a.cost += partCost(p);
        switch (D.kind) {
        case K_ENGINE: a.engines += n; a.thrustStatic += staticThrust(D, 1.225f) * n; if (D.eng == E_PROP) a.power += D.power * n; break;
        case K_COCKPIT: a.cockpits++; break;
        case K_CARGO: a.payloadCap += cargoCap(p); break;
        case K_GEAR: a.gear += n; if (D.gear == G_MAIN) a.mains += n; if (D.gear == G_TAIL || D.gear == G_SKID) a.tails += n; if (D.gear == G_NOSE) a.noses += n; if (D.retract) a.retract = true; break;
        case K_WING: case K_HTAIL: { float area = partArea(p); float semi = p.a + fabsf(p.pos.x); float ar = (2 * semi) * (2 * semi) / tmax(area, 0.1f); float cla = liftSlope(ar, p.f);
            float eff = D.kind == K_WING ? 1.0f : 0.55f; vec3 qc = surfPoint(p, 0.42f, 0.25f, false); lsum += cla * area * eff; lz += cla * area * eff * qc.z;
            if (D.kind == K_WING) { a.wings++; a.wingArea += area; a.span = tmax(a.span, 2 * semi); a.glim = tmin(a.glim, D.glim); if (D.flaps) a.flaps = true; mac += p.b * (1 + p.c) * 0.5f * area; macW += area; } else a.htails++; break; }
        case K_VTAIL: a.vtails += n; break;
        default: break; } }
    if (a.glim > 90) a.glim = 6;
    a.mac = macW > 0 ? mac / macW : 1;
    a.gross = a.dry + a.fuelMass + payload; a.com = (cd * a.dry + cf * a.fuelMass) * (1 / tmax(a.dry + a.fuelMass, 1.0f)); a.col = V(0, a.com.y, lsum > 0 ? lz / lsum : a.com.z);
    a.margin = lsum > 0 ? (a.com.z - a.col.z) / a.mac : 0;
    float clm = 1.35f; { float s = 0, w = 0; for (const Part& p : c.parts) if (DEFS[p.def].kind == K_WING) { s += DEFS[p.def].clmax * partArea(p); w += partArea(p); } if (w > 0) clm = s / w; }
    a.stallKmh = a.wingArea > 0 ? sqrtf(2 * a.gross * 9.81f / (1.225f * a.wingArea * clm * 0.92f)) * 3.6f : 0;
    a.stallFlapKmh = a.flaps && a.wingArea > 0 ? sqrtf(2 * a.gross * 9.81f / (1.225f * a.wingArea * (clm + 0.45f) * 0.92f)) * 3.6f : a.stallKmh;
    a.tw = a.gross > 0 ? a.thrustStatic / (a.gross * 9.81f) : 0; a.wingLoad = a.wingArea > 0 ? a.gross / a.wingArea : 0;
    if (!a.cockpits) a.warn.push_back("NO COCKPIT: SOMEBODY HAS TO FLY IT");
    if (!a.wings) a.warn.push_back("NO WINGS");
    if (!a.engines) a.warn.push_back("NO ENGINE: GLIDER");
    if (a.engines && a.fuelCap <= 0) a.warn.push_back("NO FUEL TANK");
    if (!a.htails) a.warn.push_back("NO TAILPLANE: NO PITCH CONTROL");
    if (!a.vtails) a.warn.push_back("NO FIN: IT WILL YAW AWAY");
    if (!a.mains) a.warn.push_back("NO MAIN GEAR");
    else if (!a.tails && !a.noses) a.warn.push_back("NEEDS A TAILWHEEL, SKID OR NOSE WHEEL");
    if (a.wings && a.htails && a.margin < 0.02f) a.warn.push_back("TAIL-HEAVY: CENTRE OF MASS BEHIND LIFT");
    if (a.wings && a.htails && a.margin > 0.45f) a.warn.push_back("VERY NOSE-HEAVY: MAY NOT ROTATE");
    if (a.engines && a.tw < 0.12f) a.warn.push_back("UNDERPOWERED");
    if (payload > a.payloadCap + 80.5f) a.warn.push_back("NOT ENOUGH CARGO SPACE FOR THE PAYLOAD");
    return a;
}

// ------------------------------------------------------------------ the historical aircraft, built from parts
static void add(Craft& c, const char* def, vec3 pos, float a = -1, float b = -1, float cc = -1, float d = -999, float e = -999, float f = -999) {
    int id = defByName(def); if (id < 0) { LOG("missing part %s", def); return; } Part p = makePart(id, pos);
    if (a >= 0) p.a = a; if (b >= 0) p.b = b; if (cc >= 0) p.c = cc; if (d > -998) p.d = d; if (e > -998) p.e = e; if (f > -998) p.f = f; c.parts.push_back(p);
}
static void fuse(Craft& c, const char* def, float z, float L, float W, float H, float rear = 1, float front = 1, float y = 0) { add(c, def, V(0, y, z), L, W, rear, front, H); }
struct Plan { const char* name; int tech; int year; const char* blurb; };
static const Plan PLANS[] = {
    { "BLERIOT XI", 0, 1909, "First across the English Channel. 25 hp and a prayer." },
    { "SOPWITH CAMEL", 1, 1917, "The WWI dogfighter. Twitchy, torquey, deadly to both sides." },
    { "PIPER J-3 CUB", 2, 1938, "Yellow, slow, forgiving. Half of America learned on one." },
    { "DOUGLAS DC-3", 5, 1936, "The airliner that made air travel pay. Two Cyclones." },
    { "SPITFIRE MK I", 6, 1938, "Elliptical wings and a Merlin. A pilot's aeroplane." },
    { "P-51D MUSTANG", 7, 1944, "Laminar wing, two-stage Merlin: range and speed." },
    { "MESSERSCHMITT ME 262", 8, 1944, "The first jet fighter. Slow to spool, then very fast." },
    { "F-86 SABRE", 9, 1949, "Swept wings and a J47. Nudges Mach 1 in a dive." },
    { "BELL X-1", 10, 1947, "A bullet with wings. First through the sound barrier." },
};
static const int NPLANS = (int)(sizeof PLANS / sizeof PLANS[0]);
// slide the wings (and wing-mounted engines) until the centre of mass sits a healthy margin ahead of the neutral
// point, then put the wheels where they belong relative to the centre of mass
static void autoBalance(Craft& c, float target = 0.1f) {
    for (int it = 0; it < 8; it++) { Analysis a = analyse(c); if (!a.wings || !a.htails) return; float dz = (a.com.z - target * a.mac - a.col.z) / 0.8f; if (fabsf(dz) < 0.005f) break;
        for (Part& p : c.parts) { int k = DEFS[p.def].kind; if (k == K_WING || (k == K_ENGINE && fabsf(p.pos.x) > 0.3f)) p.pos.z += dz; } }
    bool nose = false; for (const Part& p : c.parts) if (DEFS[p.def].kind == K_GEAR && DEFS[p.def].gear == G_NOSE) nose = true;
    for (int it = 0; it < 9; it++) { Analysis a = analyse(c);
        if (it & 1) { float dz = (a.com.z - target * a.mac - a.col.z) / 0.8f; for (Part& p : c.parts) { int k = DEFS[p.def].kind; if (k == K_WING || (k == K_ENGINE && fabsf(p.pos.x) > 0.3f)) p.pos.z += dz; } continue; }
        for (Part& p : c.parts) { const PartDef& D = DEFS[p.def]; if (D.kind != K_GEAR || D.gear != G_MAIN) continue; float h = a.com.y - (p.pos.y - p.a);
            p.pos.z = nose ? a.com.z - h * tanf(14 * DEG) - 0.1f : a.com.z + h * tanf(15 * DEG) + 0.05f; } }
}
static Craft planCraftRaw(int i);
static Craft planCraft(int i) { Craft c = planCraftRaw(i); autoBalance(c); return c; }
static Craft planCraftRaw(int i) {
    Craft c; memset(c.name, 0, sizeof c.name); snprintf(c.name, sizeof c.name, "%s", PLANS[i].name); c.fuel = 1; c.paint = 0;
    switch (i) {
    case 0:   // Bleriot XI
        add(c, "ANZANI 3-CYL 25HP", V(0, 0.05f, 1.5f)); fuse(c, "WOOD FRAME FUSELAGE", 1.0f, 2.2f, 0.8f, 0.9f); fuse(c, "OPEN COCKPIT", -1.2f, 1.2f, 0.8f, 0.9f); fuse(c, "FABRIC TAIL BOOM", -2.4f, 3.6f, 0.8f, 0.9f, 0.15f);
        add(c, "FABRIC WING", V(0, 0.35f, 0.6f), 4.2f, 1.9f, 1.0f, 2, 3); add(c, "FABRIC TAILPLANE", V(0, 0.0f, -4.9f), 1.05f, 0.9f, 0.9f, 0, 0); add(c, "FABRIC FIN", V(0, 0.3f, -5.2f), 0.9f, 0.8f, 0.7f, 0, 0, 10);
        add(c, "BUNGEE MAIN GEAR", V(0.65f, -0.45f, 0.75f), 1.0f); add(c, "TAIL SKID", V(0, -0.45f, -5.6f), 0.35f); add(c, "SMALL FUEL TANK", V(0, 0, 0.2f)); c.paint = 0; c.fuel = 0.5f; break;
    case 1:   // Sopwith Camel
        add(c, "CLERGET 9B 130HP", V(0, 0, 1.0f)); fuse(c, "WOOD FRAME FUSELAGE", 0.4f, 1.6f, 0.85f, 1.0f); fuse(c, "OPEN COCKPIT", -1.2f, 1.0f, 0.85f, 1.0f); fuse(c, "FABRIC TAIL BOOM", -2.2f, 2.8f, 0.85f, 1.0f, 0.15f);
        add(c, "BRACED WING", V(0, -0.45f, 0.35f), 4.1f, 1.37f, 1.0f, 5, 2); add(c, "BRACED WING", V(0, 1.1f, 0.55f), 4.27f, 1.37f, 1.0f, 0, 2);
        add(c, "FABRIC TAILPLANE", V(0, 0.1f, -4.2f), 1.6f, 0.9f, 0.8f, 0, 0); add(c, "FABRIC FIN", V(0, 0.4f, -4.4f), 0.8f, 0.9f, 0.6f, 0, 0, 20);
        add(c, "BUNGEE MAIN GEAR", V(0.7f, -0.5f, 0.45f), 1.05f); add(c, "TAIL SKID", V(0, -0.5f, -4.6f), 0.35f); add(c, "SMALL FUEL TANK", V(0, 0.1f, 0.1f)); add(c, "SMALL FUEL TANK", V(0, 0.1f, -0.5f)); c.paint = 3; break;
    case 2:   // Piper J-3 Cub
        add(c, "CONTINENTAL A-65", V(0, 0.15f, 1.6f)); fuse(c, "WOOD FRAME FUSELAGE", 1.0f, 1.0f, 0.75f, 1.0f); fuse(c, "ENCLOSED CABIN", 0.0f, 1.8f, 0.75f, 1.25f); fuse(c, "FABRIC TAIL BOOM", -1.8f, 3.6f, 0.75f, 1.1f, 0.15f);
        add(c, "FABRIC WING", V(0, 0.78f, 0.3f), 5.37f, 1.6f, 1.0f, 1, 2.5f); add(c, "FABRIC TAILPLANE", V(0, 0.25f, -4.7f), 1.45f, 0.85f, 0.85f, 0, 0); add(c, "FABRIC FIN", V(0, 0.5f, -4.9f), 1.0f, 0.9f, 0.6f, 0, 0, 15);
        add(c, "BUNGEE MAIN GEAR", V(0.85f, -0.55f, 0.6f), 0.75f); add(c, "STEERABLE TAILWHEEL", V(0, -0.4f, -5.2f), 0.35f); add(c, "SMALL FUEL TANK", V(0, 0.2f, 0.6f)); c.paint = 1; break;
    case 3:   // Douglas DC-3
        add(c, "WRIGHT CYCLONE 1100HP", V(4.0f, 0.1f, 3.4f)); fuse(c, "METAL NOSE CONE", 5.4f, 1.8f, 2.4f, 2.5f, 1, 0.3f); fuse(c, "ENCLOSED CABIN", 3.6f, 2.0f, 2.4f, 2.5f); fuse(c, "CARGO HOLD L", 1.6f, 7.0f, 2.4f, 2.5f); fuse(c, "METAL TAIL CONE", -5.4f, 8.5f, 2.4f, 2.5f, 0.2f);
        add(c, "STRESSED-SKIN WING", V(0, -0.9f, 2.6f), 14.5f, 4.4f, 0.35f, 6, 2, 8); add(c, "METAL TAILPLANE", V(0, 0.3f, -11.4f), 4.3f, 2.4f, 0.5f, 0, 0, 10); add(c, "METAL FIN", V(0, 1.2f, -11.8f), 3.2f, 3.0f, 0.4f, 0, 0, 30);
        add(c, "HEAVY MAIN GEAR", V(4.0f, -1.2f, 3.0f), 1.8f); add(c, "RETRACTABLE TAILWHEEL", V(0, -0.9f, -12.5f), 0.5f); add(c, "LARGE FUEL TANK", V(0, -0.6f, 3.0f)); add(c, "LARGE FUEL TANK", V(0, -0.6f, 1.0f)); c.paint = 4; c.fuel = 0.8f; break;
    case 4:   // Spitfire Mk I
        add(c, "ROLLS-ROYCE MERLIN II", V(0, 0, 2.2f)); fuse(c, "METAL FUSELAGE", 0.6f, 2.0f, 1.0f, 1.4f, 1, 0.85f); fuse(c, "BUBBLE CANOPY", -1.4f, 1.6f, 0.9f, 1.4f); fuse(c, "METAL TAIL CONE", -3.0f, 4.2f, 0.9f, 1.3f, 0.2f);
        add(c, "STRESSED-SKIN WING", V(0, -0.4f, 0.8f), 5.6f, 2.9f, 0.38f, 6, 2, 4); add(c, "METAL TAILPLANE", V(0, 0.2f, -6.0f), 1.6f, 1.2f, 0.5f, 0, 0, 12); add(c, "METAL FIN", V(0, 0.6f, -6.3f), 1.3f, 1.3f, 0.5f, 0, 0, 25);
        add(c, "RETRACTABLE MAIN GEAR", V(1.0f, -0.55f, 0.65f), 1.25f); add(c, "RETRACTABLE TAILWHEEL", V(0, -0.5f, -6.8f), 0.35f); add(c, "MEDIUM FUEL TANK", V(0, 0.1f, 0.4f)); add(c, "MEDIUM FUEL TANK", V(0, -0.1f, -0.7f)); c.paint = 2; break;
    case 5:   // P-51D
        add(c, "PACKARD MERLIN V-1650", V(0, 0, 2.6f)); fuse(c, "METAL FUSELAGE", 0.7f, 2.0f, 1.0f, 1.5f, 1, 0.85f); fuse(c, "BUBBLE CANOPY", -1.3f, 1.8f, 0.9f, 1.5f); fuse(c, "METAL TAIL CONE", -3.1f, 4.6f, 1.0f, 1.5f, 0.2f);
        add(c, "LAMINAR WING", V(0, -0.45f, 0.9f), 5.64f, 2.65f, 0.45f, 5, 1, 3); add(c, "METAL TAILPLANE", V(0, 0.2f, -6.6f), 2.0f, 1.25f, 0.55f, 0, 0, 10); add(c, "METAL FIN", V(0, 0.65f, -6.8f), 1.4f, 1.5f, 0.45f, 0, 0, 25);
        add(c, "RETRACTABLE MAIN GEAR", V(1.7f, -0.6f, 0.65f), 1.3f); add(c, "RETRACTABLE TAILWHEEL", V(0, -0.55f, -7.2f), 0.35f); add(c, "LARGE FUEL TANK", V(0, -0.2f, 0.0f)); c.paint = 4; break;
    case 6:   // Me 262
        add(c, "JUNKERS JUMO 004", V(2.4f, -0.9f, 1.8f)); fuse(c, "METAL NOSE CONE", 5.0f, 1.8f, 1.3f, 1.4f, 1, 0.2f); fuse(c, "METAL FUSELAGE", 3.2f, 1.6f, 1.3f, 1.4f); fuse(c, "BUBBLE CANOPY", 1.6f, 1.8f, 1.1f, 1.5f); fuse(c, "METAL TAIL CONE", -0.2f, 5.4f, 1.2f, 1.4f, 0.2f);
        add(c, "STRESSED-SKIN WING", V(0, -0.3f, 1.6f), 6.3f, 2.4f, 0.45f, 6, 1, 18); add(c, "METAL TAILPLANE", V(0, 0.5f, -4.7f), 2.0f, 1.2f, 0.5f, 0, 0, 20); add(c, "METAL FIN", V(0, 0.6f, -4.9f), 1.6f, 1.6f, 0.4f, 0, 0, 30);
        add(c, "RETRACTABLE NOSE GEAR", V(0, -0.65f, 3.4f), 1.15f); add(c, "RETRACTABLE MAIN GEAR", V(1.4f, -0.5f, -0.4f), 1.3f); add(c, "JET FUEL TANK", V(0, 0, 2.8f)); add(c, "JET FUEL TANK", V(0, 0, 0.0f)); c.paint = 6; c.fuel = 0.8f; break;
    case 7:   // F-86 Sabre
        add(c, "GENERAL ELECTRIC J47", V(0, 0, 1.0f)); fuse(c, "METAL NOSE CONE", 5.4f, 1.6f, 1.3f, 1.4f, 1, 0.55f); fuse(c, "BUBBLE CANOPY", 3.8f, 2.2f, 1.15f, 1.55f); fuse(c, "METAL FUSELAGE", 1.6f, 3.0f, 1.4f, 1.6f); fuse(c, "METAL TAIL CONE", -1.4f, 4.8f, 1.4f, 1.6f, 0.45f);
        add(c, "SWEPT WING", V(0, -0.35f, 1.8f), 5.65f, 3.4f, 0.45f, 3, 1, 35); add(c, "SWEPT TAILPLANE", V(0, 0.4f, -4.6f), 2.2f, 1.4f, 0.5f, 0, 0, 35); add(c, "SWEPT FIN", V(0, 0.7f, -4.4f), 2.0f, 2.2f, 0.4f, 0, 0, 40);
        add(c, "RETRACTABLE NOSE GEAR", V(0, -0.7f, 3.9f), 1.1f); add(c, "RETRACTABLE MAIN GEAR", V(1.3f, -0.6f, -0.6f), 1.25f); add(c, "JET FUEL TANK", V(0, 0.1f, 2.6f)); add(c, "MEDIUM FUEL TANK", V(0, 0.2f, -1.0f)); add(c, "MEDIUM FUEL TANK", V(0, 0.2f, -2.0f)); c.paint = 4; break;
    case 8:   // Bell X-1
        add(c, "REACTION MOTORS XLR11", V(0, 0, -5.8f)); fuse(c, "METAL NOSE CONE", 3.2f, 1.6f, 1.4f, 1.4f, 1, 0.1f); fuse(c, "BUBBLE CANOPY", 1.6f, 1.4f, 1.4f, 1.4f); fuse(c, "METAL FUSELAGE", 0.2f, 2.8f, 1.4f, 1.4f); fuse(c, "METAL TAIL CONE", -2.6f, 3.2f, 1.4f, 1.4f, 0.6f);
        add(c, "THIN WING", V(0, -0.2f, 0.3f), 4.27f, 1.95f, 0.55f, 0, 1.5f, 0); add(c, "THIN TAILPLANE", V(0, 0.5f, -4.6f), 1.6f, 1.0f, 0.6f, 0, 0, 10); add(c, "SWEPT FIN", V(0, 0.6f, -4.5f), 1.5f, 1.6f, 0.5f, 0, 0, 30);
        add(c, "RETRACTABLE NOSE GEAR", V(0, -0.65f, 2.4f), 0.9f); add(c, "RETRACTABLE MAIN GEAR", V(0.8f, -0.6f, -0.5f), 0.95f); add(c, "PROPELLANT TANK", V(0, 0, 0.0f)); c.paint = 8; break;
    }
    return c;
}
static Craft starterCraft() {   // the first design in a new career: a little shoulder-wing monoplane
    Craft c; memset(c.name, 0, sizeof c.name); snprintf(c.name, sizeof c.name, "FIRST FLIE"); c.fuel = 1; c.paint = 10;
    add(c, "GNOME OMEGA 50HP", V(0, 0.05f, 1.3f)); fuse(c, "WOOD FRAME FUSELAGE", 0.8f, 1.6f, 0.8f, 0.9f); fuse(c, "OPEN COCKPIT", -0.8f, 1.2f, 0.8f, 0.9f); fuse(c, "FABRIC TAIL BOOM", -2.0f, 3.4f, 0.8f, 0.9f, 0.15f);
    add(c, "FABRIC WING", V(0, 0.35f, 0.6f), 4.2f, 1.7f, 1.0f, 3, 2.5f); add(c, "FABRIC TAILPLANE", V(0, 0.05f, -4.4f), 1.2f, 0.9f, 0.8f, 0, 0); add(c, "FABRIC FIN", V(0, 0.35f, -4.6f), 0.95f, 0.85f, 0.6f, 0, 0, 15);
    add(c, "BUNGEE MAIN GEAR", V(0.65f, -0.45f, 0.75f), 1.05f); add(c, "TAIL SKID", V(0, -0.45f, -5.1f), 0.35f); add(c, "SMALL FUEL TANK", V(0, 0, 0.1f));
    autoBalance(c); return c;
}

// ------------------------------------------------------------------ the aircraft mesh (body space)
struct Anim { float ail, elev, rud, flap, gear; float prop[8]; float rpm[8]; bool burner[8]; bool hideProp, hidePilot; };
static Anim restAnim() { Anim a; memset(&a, 0, sizeof a); return a; }
struct MeshOut {
    std::vector<Vtx>* v; vec3 top, bot, trim; int selPart; float pulse; int curPart;
    void put(vec3 p, vec3 n, vec3 c, int m) { Vtx q; q.x = p.x; q.y = p.y; q.z = p.z; n = norm(n); q.nx = (i8)(n.x * 127); q.ny = (i8)(n.y * 127); q.nz = (i8)(n.z * 127); q.pad = 0;
        if (curPart == selPart && selPart >= 0) c = mix(c, V(1.0f, 0.75f, 0.2f), 0.35f + 0.25f * pulse);
        q.r = (u8)(clampf(c.x, 0, 1) * 255); q.g = (u8)(clampf(c.y, 0, 1) * 255); q.b = (u8)(clampf(c.z, 0, 1) * 255); q.m = (u8)m; v->push_back(q); }
    vec3 paintFor(vec3 n) { return n.y < -0.25f ? bot : top; }
    void tri(vec3 a, vec3 b, vec3 c, int m, const vec3* col = 0) { vec3 n = cross(b - a, c - a); if (len(n) < 1e-9f) return; vec3 cc = col ? *col : paintFor(norm(n)); put(a, n, cc, m); put(b, n, cc, m); put(c, n, cc, m); }
    void quad(vec3 a, vec3 b, vec3 c, vec3 d, int m, const vec3* col = 0) { tri(a, b, c, m, col); tri(a, c, d, m, col); }
    // a lofted octagonal tube from ring A (centre ca, half sizes) to ring B
    void loft(vec3 ca, float wa, float ha, vec3 cb, float wb, float hb, int m, const vec3* col = 0, bool capA = true, bool capB = true, int N = 8) {
        vec3 A[16], B[16]; for (int i = 0; i < N; i++) { float t = (i + 0.5f) * 2 * PI / N; float cx = cosf(t), sy = sinf(t); float k = 1.0f / tmax(fabsf(cx), fabsf(sy)); k = lerpf(1, k, 0.35f); A[i] = ca + V(cx * wa * k, sy * ha * k, 0); B[i] = cb + V(cx * wb * k, sy * hb * k, 0); }
        for (int i = 0; i < N; i++) { int j = (i + 1) % N; vec3 mid = (A[i] + A[j] + B[i] + B[j]) * 0.25f; vec3 ax = (ca + cb) * 0.5f; vec3 n = cross(B[i] - A[i], A[j] - A[i]); if (dot(n, mid - ax) < 0) { quad(A[i], A[j], B[j], B[i], m, col); } else quad(A[i], B[i], B[j], A[j], m, col); }
        if (capA && (wa > 0.01f)) for (int i = 0; i < N; i++) tri(ca, A[(i + 1) % N], A[i], m, col);
        if (capB && (wb > 0.01f)) for (int i = 0; i < N; i++) tri(cb, B[i], B[(i + 1) % N], m, col);
    }
    void boxp(vec3 c, vec3 h, int m, const vec3* col) { vec3 P[8]; for (int k = 0; k < 8; k++) P[k] = c + V((k & 1) ? h.x : -h.x, (k & 2) ? h.y : -h.y, (k & 4) ? h.z : -h.z);
        int F[6][4] = { {0,2,3,1}, {4,5,7,6}, {0,1,5,4}, {2,6,7,3}, {0,4,6,2}, {1,3,7,5} }; for (int f = 0; f < 6; f++) quad(P[F[f][0]], P[F[f][1]], P[F[f][2]], P[F[f][3]], m, col); }
    // a thin slab between two chord lines (root and tip), each given as leading and trailing points, with thickness t along nrm
    void slab(vec3 rl, vec3 rt, vec3 tl, vec3 tt, vec3 nr, float thR, float thT, int m, const vec3* col = 0) {
        vec3 ru = rl + (rt - rl) * 0.3f + nr * thR, rd = rl + (rt - rl) * 0.3f - nr * thR * 0.6f, tu = tl + (tt - tl) * 0.3f + nr * thT, td = tl + (tt - tl) * 0.3f - nr * thT * 0.6f;
        quad(rl, ru, tu, tl, m, col); quad(ru, rt, tt, tu, m, col); quad(rl, tl, td, rd, m, col); quad(rd, td, tt, rt, m, col);
        tri(rl, rd, rt, m, col); tri(rl, rt, ru, m, col); tri(tl, tt, td, m, col); tri(tl, tu, tt, m, col);
    }
};
static void surfaceMesh(MeshOut& o, const Part& p, bool left, float ctrl, float flap, int look) {
    const PartDef& D = DEFS[p.def]; bool vt = D.kind == K_VTAIL; float th = 0.06f; if (look == L_METAL || look == L_PAINT) th = 0.05f;
    float dh = vt ? 0 : p.d * DEG; vec3 nrm = vt ? V(1, 0, 0) : V(-sinf(dh), cosf(dh), 0); if (left && !vt) nrm.x = -nrm.x;
    float hinge = D.kind == K_WING ? 0.74f : 0.62f;
    float cuts[3] = { 0, D.kind == K_WING ? 0.5f : 1.0f, 1.0f }; int segs = D.kind == K_WING ? 2 : 1;
    for (int s = 0; s < segs; s++) {
        float e0 = cuts[s], e1 = cuts[s + 1]; float defl = D.kind == K_WING ? (s == 0 ? (D.flaps ? flap * 35 * DEG : 0) : ctrl * 20 * DEG * (left ? -1 : 1)) : ctrl * 25 * DEG;
        vec3 rl = surfPoint(p, e0, 0, left), rt = surfPoint(p, e0, 1, left), tl = surfPoint(p, e1, 0, left), tt = surfPoint(p, e1, 1, left);
        float c0 = len(rt - rl), c1 = len(tt - tl);
        vec3 rh = rl + (rt - rl) * hinge, thg = tl + (tt - tl) * hinge;
        o.slab(rl, rh, tl, thg, nrm, c0 * th, c1 * th, look);
        // the control surface, turned about the hinge line
        vec3 back = V(0, 0, -1); float cd = cosf(defl), sd = sinf(defl); vec3 dir = back * cd - nrm * sd;
        bool movable = D.kind != K_WING || s == 1 || D.flaps;
        vec3 rte = movable ? rh + dir * (c0 * (1 - hinge)) : rt, tte = movable ? thg + dir * (c1 * (1 - hinge)) : tt;
        o.slab(rh, rte, thg, tte, nrm, c0 * th * 0.35f, c1 * th * 0.35f, look);
    }
    if (!vt && D.kind == K_WING && fabsf(p.pos.x) < 0.2f && look != L_PAINT) {   // a roundel near the tip
        vec3 c = surfPoint(p, 0.8f, 0.4f, left); float r = p.b * (1 - (1 - p.c) * 0.8f) * 0.25f; vec3 up = nrm * (p.b * th * 1.05f + 0.01f); (void)up;
    }
}
static void buildCraftMesh(const Craft& c, const Anim& an, std::vector<Vtx>& out, int selPart = -1, float pulse = 0) {
    MeshOut o; o.v = &out; const Paint& P = PAINTS[c.paint % NPAINT]; o.top = P.top; o.bot = P.bot; o.trim = P.trim; o.selPart = selPart; o.pulse = pulse;
    vec3 tyre = V(0.08f, 0.08f, 0.09f), metal = V(0.55f, 0.56f, 0.58f), dark = V(0.12f, 0.12f, 0.13f), leather = V(0.4f, 0.25f, 0.14f), wood = V(0.55f, 0.36f, 0.2f);
    int ei = 0;
    for (size_t pi = 0; pi < c.parts.size(); pi++) { const Part& p = c.parts[pi]; const PartDef& D = DEFS[p.def]; bool mir = mirrored(p); o.curPart = (int)pi;
        for (int sd = 0; sd < (mir ? 2 : 1); sd++) { bool left = sd == 1; Part q = p; if (left && D.kind != K_WING && D.kind != K_HTAIL) q.pos.x = -q.pos.x;
            switch (D.kind) {
            case K_FUSE: case K_CARGO: case K_COCKPIT: {
                if (D.kind == K_COCKPIT && an.hidePilot) break;   // the cockpit view sits inside it
                vec3 a = q.pos, b = q.pos - V(0, 0, q.a); float lk = D.look == L_WOOD ? L_FABRIC : D.look;
                o.loft(a, q.b * 0.5f * q.d, q.e * 0.5f * q.d, b, q.b * 0.5f * q.c, q.e * 0.5f * q.c, (int)lk);
                if (D.kind == K_CARGO) { vec3 dc = V(0, 0, 0); (void)dc; vec3 s0 = q.pos + V(q.b * 0.5f + 0.01f, -q.e * 0.3f, -q.a * 0.3f); o.quad(s0, s0 + V(0, q.e * 0.6f, 0), s0 + V(0, q.e * 0.6f, -tmin(1.2f, q.a * 0.3f)), s0 + V(0, 0, -tmin(1.2f, q.a * 0.3f)), L_PAINT, &o.trim);
                    vec3 s1 = s0; s1.x = -s1.x; o.quad(s1, s1 + V(0, 0, -tmin(1.2f, q.a * 0.3f)), s1 + V(0, q.e * 0.6f, -tmin(1.2f, q.a * 0.3f)), s1 + V(0, q.e * 0.6f, 0), L_PAINT, &o.trim); }
                if (D.kind == K_COCKPIT) {
                    vec3 seat = q.pos - V(0, 0, q.a * 0.55f); float top = q.e * 0.5f;
                    if (D.look == L_WOOD) {   // open: a windscreen and a leather-helmeted head
                        vec3 ws = q.pos + V(0, top, -q.a * 0.2f); o.quad(ws + V(-0.22f, 0, 0), ws + V(0.22f, 0, 0), ws + V(0.18f, 0.22f, -0.1f), ws + V(-0.18f, 0.22f, -0.1f), 10, &metal);
                        if (!an.hidePilot) { o.boxp(seat + V(0, top + 0.12f, 0), V(0.13f, 0.14f, 0.14f), 7, &leather); o.boxp(seat + V(0, top + 0.13f, 0.12f), V(0.11f, 0.05f, 0.03f), 10, &dark); }
                    } else if (D.look == L_FABRIC) {   // a cabin: side windows
                        for (int s2 = -1; s2 <= 1; s2 += 2) { vec3 w0 = q.pos + V(s2 * (q.b * 0.5f * 0.98f + 0.01f), 0.0f, -0.15f); vec3 L1 = V(0, 0, -q.a * 0.7f), U = V(0, q.e * 0.38f, 0); vec3 a2 = w0, b2 = w0 + L1, c2 = w0 + L1 + U, d2 = w0 + U; if (s2 > 0) o.quad(a2, b2, c2, d2, 10, &dark); else o.quad(a2, d2, c2, b2, 10, &dark); }
                        vec3 ws = q.pos + V(0, top * 0.55f, 0.02f); o.quad(ws + V(-q.b * 0.42f, 0, 0), ws + V(q.b * 0.42f, 0, 0), ws + V(q.b * 0.38f, top * 0.42f, -0.25f), ws + V(-q.b * 0.38f, top * 0.42f, -0.25f), 10, &dark);
                    } else {   // a bubble canopy
                        vec3 cb = seat + V(0, top, 0.1f); o.loft(cb + V(0, 0, q.a * 0.35f), 0.05f, 0.02f, cb + V(0, 0.18f, 0.05f), q.b * 0.32f, 0.34f, 10, &dark, false, false); o.loft(cb + V(0, 0.18f, 0.05f), q.b * 0.32f, 0.34f, cb + V(0, 0.05f, -q.a * 0.45f), 0.08f, 0.06f, 10, &dark, false, true);
                        if (!an.hidePilot) o.boxp(seat + V(0, top + 0.18f, 0.05f), V(0.12f, 0.13f, 0.13f), 7, &leather);
                    }
                }
                break; }
            case K_WING: case K_HTAIL: case K_VTAIL: {
                if ((D.kind == K_WING || D.kind == K_HTAIL)) { surfaceMesh(o, p, false, D.kind == K_WING ? -an.ail : -an.elev, an.flap, D.look); surfaceMesh(o, p, true, D.kind == K_WING ? -an.ail : -an.elev, an.flap, D.look); sd = 2; }
                else surfaceMesh(o, q, false, -an.rud, 0, D.look);
                break; }
            case K_ENGINE: {
                int k = ei < 8 ? ei : 7; float L = engineLen(D); vec3 f = q.pos;
                if (D.eng == E_PROP) {
                    float R = propR(D); bool radial = D.cyl >= 7; float cw = radial ? R * 0.36f : R * 0.26f;
                    if (radial) { o.loft(f - V(0, 0, 0.12f), cw, cw, f - V(0, 0, L), cw * 0.85f, cw * 0.85f, L_PAINT, &o.trim, true, true, 12); for (int cy = 0; cy < D.cyl && D.cyl < 12; cy++) { float a = cy * 2 * PI / D.cyl + an.prop[k] * (D.power < 200 ? 1 : 0); vec3 cc = f - V(0, 0, 0.12f) + V(cosf(a), sinf(a), 0) * (cw * 0.8f); o.boxp(cc, V(0.06f, 0.06f, 0.05f), 8, &metal); } }
                    else if (D.cyl <= 4) { o.loft(f - V(0, 0, 0.2f), cw * 0.9f, cw * 0.8f, f - V(0, 0, L), cw, cw * 0.9f, L_METAL, &metal); if (D.cyl == 3) for (int cy = 0; cy < 3; cy++) { float a = PI * 0.5f + (cy - 1) * 0.9f; o.boxp(f - V(0, 0, 0.25f) + V(cosf(a), sinf(a), 0) * 0.3f, V(0.07f, 0.07f, 0.08f), 8, &metal); } }
                    else { o.loft(f - V(0, 0, 0.25f), cw * 0.8f, cw * 0.9f, f - V(0, 0, L), cw * 1.05f, cw * 1.15f, D.look == L_METAL ? L_PAINT : L_PAINT, 0); for (int ex = 0; ex < 6; ex++) for (int s2 = -1; s2 <= 1; s2 += 2) o.boxp(f + V(s2 * cw * 1.0f, cw * 0.3f, -0.5f - ex * (L - 0.7f) / 6), V(0.04f, 0.03f, 0.06f), 8, &dark); }
                    // spinner and propeller
                    o.loft(f + V(0, 0, 0.32f), 0.01f, 0.01f, f - V(0, 0, 0.15f), R * 0.12f, R * 0.12f, L_PAINT, &o.trim, false, true);
                    if (!an.hideProp) {
                        int nb = D.power < 100 ? 2 : D.power < 900 ? 3 : 4; float rpm = an.rpm[k];
                        if (rpm > 500 && !an.hidePilot) { vec3 pc = f + V(0, 0, 0.0f); int N = 20; vec3 pcol = V(0.2f, 0.18f, 0.15f); for (int i = 0; i < N; i++) { float a0 = i * 2 * PI / N, a1 = (i + 1) * 2 * PI / N; o.tri(pc, pc + V(cosf(a1) * R, sinf(a1) * R, 0), pc + V(cosf(a0) * R, sinf(a0) * R, 0), 14, &pcol); } }
                        if (rpm < 1500) for (int b2 = 0; b2 < nb; b2++) { float a = an.prop[k] + b2 * 2 * PI / nb; vec3 d = V(cosf(a), sinf(a), 0), s2 = V(-sinf(a), cosf(a), 0); vec3 r0 = f + d * (R * 0.1f), r1 = f + d * R; float w = R * 0.08f; vec3 pcol = D.power < 100 ? wood : dark;
                            o.quad(r0 - s2 * w + V(0, 0, 0.02f), r1 - s2 * w * 0.6f, r1 + s2 * w * 0.6f, r0 + s2 * w - V(0, 0, 0.02f), D.power < 100 ? 9 : 6, &pcol); }
                    }
                } else if (D.eng == E_JET) {
                    float r = D.propD * 0.5f; o.loft(f, r * 0.9f, r * 0.9f, f - V(0, 0, L * 0.3f), r * 1.05f, r * 1.05f, L_METAL, 0, false, false, 12); o.loft(f - V(0, 0, L * 0.3f), r * 1.05f, r * 1.05f, f - V(0, 0, L), r * 0.7f, r * 0.7f, L_METAL, 0, false, false, 12);
                    o.loft(f - V(0, 0, 0.3f), r * 0.85f, r * 0.85f, f - V(0, 0, 0.31f), r * 0.85f, r * 0.85f, 16, &dark, true, false, 12); o.loft(f + V(0, 0, 0.05f), 0.01f, 0.01f, f - V(0, 0, 0.35f), r * 0.3f, r * 0.3f, 8, &metal, false, true, 8);
                    vec3 ex = an.burner[k] ? V(1.0f, 0.55f, 0.2f) : V(0.15f, 0.12f, 0.1f); o.loft(f - V(0, 0, L - 0.05f), r * 0.6f, r * 0.6f, f - V(0, 0, L - 0.04f), r * 0.6f, r * 0.6f, an.burner[k] ? 5 : 16, &ex, false, true, 12);
                } else {
                    float r = 0.18f; for (int ch = 0; ch < 4; ch++) { vec3 cc = f + V((ch & 1) ? r * 1.4f : -r * 1.4f, (ch & 2) ? r * 1.4f : -r * 1.4f, 0); o.loft(cc, r, r, cc - V(0, 0, L), r * 1.3f, r * 1.3f, 16, &dark, true, false, 8);
                        if (an.burner[k] && an.rpm[k] > (ch + 0.5f) * 0.25f) { vec3 fl = V(1.0f, 0.6f, 0.3f), fl2 = V(0.5f, 0.6f, 1.0f); o.loft(cc - V(0, 0, L), r * 1.2f, r * 1.2f, cc - V(0, 0, L + 2.2f + 0.4f * an.prop[k]), 0.02f, 0.02f, 5, &fl, false, false, 8); o.loft(cc - V(0, 0, L), r * 0.8f, r * 0.8f, cc - V(0, 0, L + 0.9f), 0.02f, 0.02f, 5, &fl2, false, false, 8); } }
                }
                ei++; break; }
            case K_GEAR: {
                float g = D.retract ? an.gear : 0; float wr = D.wheelR, sl = q.a; vec3 at = q.pos;
                if (D.gear == G_SKID) { vec3 tip = at + V(0, -sl, -0.3f); o.quad(at + V(-0.03f, 0, 0), at + V(0.03f, 0, 0), tip + V(0.03f, 0, 0), tip + V(-0.03f, 0, 0), 9, &wood); o.quad(at + V(0, 0, 0.05f), tip + V(0, 0, 0.0f), tip + V(0, 0.05f, 0), at + V(0, 0.05f, 0.05f), 9, &wood); break; }
                // retract: mains fold inwards, nose/tail legs fold along the body
                float ang = g * PI * 0.5f; vec3 down = V(0, -1, 0);
                if (D.gear == G_MAIN) { float s = q.pos.x >= 0 ? -1.0f : 1.0f; down = V(sinf(ang) * -s * -1, -cosf(ang), 0); down.x = s * sinf(ang); }
                else if (D.gear == G_NOSE) down = V(0, -cosf(ang), sinf(ang)); else down = V(0, -cosf(ang), -sinf(ang));
                vec3 wc = at + down * (sl - wr); vec3 strut = metal; o.loft(at, 0.05f, 0.05f, wc, 0.04f, 0.04f, 8, &strut, false, false, 6);
                if (D.gear == G_MAIN && !D.retract && sl > 0.7f) { vec3 br = at + V(q.pos.x >= 0 ? -0.6f : 0.6f, 0, 0.2f); br.x = tmax(-0.05f, tmin(0.05f, br.x)) + 0; o.loft(br, 0.02f, 0.02f, wc, 0.02f, 0.02f, 8, &strut, false, false, 4); }
                // the wheel: an octagonal disc across x
                int N = 10; float hw = tmax(0.05f, wr * 0.32f); vec3 ax = g > 0.5f && D.gear == G_MAIN ? V(0, 1, 0) : V(1, 0, 0); vec3 u = V(0, 1, 0), w = V(0, 0, 1); if (ax.y > 0.5f) u = V(1, 0, 0);
                for (int i = 0; i < N; i++) { float a0 = i * 2 * PI / N, a1 = (i + 1) * 2 * PI / N; vec3 p0 = wc + (u * cosf(a0) + w * sinf(a0)) * wr, p1 = wc + (u * cosf(a1) + w * sinf(a1)) * wr;
                    o.quad(p0 - ax * hw, p1 - ax * hw, p1 + ax * hw, p0 + ax * hw, 16, &tyre); vec3 hub = V(0.7f, 0.7f, 0.72f); o.tri(wc + ax * hw, p0 + ax * hw, p1 + ax * hw, 8, a0 < 0.1f ? &hub : &tyre); o.tri(wc - ax * hw, p1 - ax * hw, p0 - ax * hw, 8, &tyre); }
                break; }
            case K_TANK: { float r = D.Wd * 0.5f; o.loft(q.pos, r * 0.6f, r * 0.6f, q.pos - V(0, 0, 0.15f), r, r, L_METAL, &metal, true, false, 8); o.loft(q.pos - V(0, 0, 0.15f), r, r, q.pos - V(0, 0, D.L - 0.15f), r, r, L_METAL, &metal, false, false, 8); o.loft(q.pos - V(0, 0, D.L - 0.15f), r, r, q.pos - V(0, 0, D.L), r * 0.6f, r * 0.6f, L_METAL, &metal, false, true, 8); break; }
            default: break; } } }
    // interplane struts between stacked wings
    for (size_t i = 0; i < c.parts.size(); i++) for (size_t j = i + 1; j < c.parts.size(); j++) { const Part& A = c.parts[i]; const Part& B = c.parts[j]; if (DEFS[A.def].kind != K_WING || DEFS[B.def].kind != K_WING) continue;
        float dy = fabsf(A.pos.y - B.pos.y), dz = fabsf(A.pos.z - B.pos.z); if (dy < 0.6f || dy > 3.0f || dz > tmax(A.b, B.b)) continue; o.curPart = -2;
        float sp = tmin(A.a, B.a) * 0.72f; for (int s = 0; s < 2; s++) for (int fb = 0; fb < 2; fb++) { vec3 pa = surfPoint(A, sp / A.a, fb ? 0.7f : 0.15f, s == 1), pb = surfPoint(B, sp / B.a, fb ? 0.7f : 0.15f, s == 1); vec3 wc = V(0.5f, 0.4f, 0.3f); o.loft(pa, 0.035f, 0.025f, pb, 0.035f, 0.025f, 9, &wc, false, false, 4); }
        for (int s = 0; s < 2; s++) { vec3 pa = surfPoint(A, 0.0f, 0.3f, s == 1), pb = surfPoint(B, 0.05f, 0.3f, s == 1); pa.x = (s ? -1 : 1) * 0.3f; pb.x = (s ? -1 : 1) * 0.2f; vec3 wc = V(0.5f, 0.4f, 0.3f); o.loft(pa, 0.03f, 0.02f, pb, 0.03f, 0.02f, 9, &wc, false, false, 4); } }
}
