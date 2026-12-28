// game.h - the zones, what is in them, you, and the people who shoot at you. No drawing in here.
#pragma once
#include "sprites.h"
#include "audio.h"

enum Weapon { W_KNIFE, W_PISTOL, W_REVOLVER, W_SMG, W_RIFLE, W_LAUNCHER, W_ROCKET, W_RAIL, W_THERMO, W_N };
struct WpnDef { const char* name; int mag, pick; bool autoFire; float gap, reload, dmg, spread; };   // pick: rounds lying next to a found one
static const WpnDef WPN[W_N] = {
    { "knife",            0,  0, true,  .42f, 0,      60, 0 },
    { "pistol",          17, 34, false, .16f, 1.375f, 34, .006f },
    { "revolver",         6, 18, false, .48f, 2.3f,   75, .004f },
    { "smg",             30, 60, true,  .075f,2.2f,   22, .020f },
    { "sniper rifle",     5, 10, false, 1.15f,2.9f,  150, .0008f },
    { "grenade launcher", 1,  4, false, .60f, 1.6f,  150, 0 },
    { "rocket launcher",  1,  3, false, .80f, 2.2f,  190, 0 },
    { "rail gun",         1,  6, false, .80f, 2.4f,  300, 0 },
    { "thermo sniper",    5, 10, false, 1.15f,2.9f,  150, .0008f } };
static bool sniper(int w) { return w == W_RIFLE || w == W_THERMO; }

#include "items.h"
#include "worldfile.h"
enum { AR_HILLS, AR_TUNNEL, AR_INSIDE };   // Game::area holds all the zones first, then the tunnels, then every zone's buildings
static const int GN = 56, G0 = 100;   // tunnels and interiors are carved out of a grid of whole meters
static const float RUN_SPEED = 8, EYE = 1.65f, EYE_LOW = 1.02f;

struct Door { vec3 pos; float yaw; int to, toDoor; const char* what; };   // yaw: straight out of it, toward whoever stands in front
struct Deco { vec3 pos, half; vec3 tint; };                              // a painted box you can't bump into
struct Lamp { vec3 pos; vec3 col; float radius; bool flicker; };
struct Item { Stack s; vec3 pos; bool taken; float yaw; };               // lying on the ground
enum { ST_IDLE, ST_MOVE, ST_SHOOT };
struct Foe {
    vec3 pos, post, goal; float yaw, hp; int kind;          // 0 the one with the smg, 1 the one with the rifle, 2 the masked man
    int state, want, left; float t, look, notice, lost, stance, phase, kick, shot, dieT, stepT, stuck; bool alert, sees, moving, dead; int dieAnim; vec3 last; u32 r;
    Grid loot; vec3 gunAt; float gunYaw;                      // once he's dead: what he has on him, and where his gun fell
    int mode, thrown, side; float mt, stay, fade, blind; vec3 from, dest;   // the masked man: what he's doing (MM_), how long for, how long he stands still this time, how much of him is gone (1: all, and nothing hits him), how long since he saw you, and where a phase goes
};
enum { MM_STAND, MM_PHASE, MM_GONE, MM_BEHIND, MM_STABBED };
static const float PHASE_T = .24f, GONE_T = .28f, KNIFE_T = .75f, STAB_R = 1.9f, NEAR_ENOUGH = 8.5f;   // how long he takes for a phase, to vanish, and behind you with the knife up. How far the knife reaches, and from where he goes for your back
struct Drone { int mode; vec3 pos, vel; float t, life, buzz, spin; };    // mode 0 looking for you, 1 it has seen you, 2 on its way
static const float DRONE_R = 5.0f;
struct Area {
    int kind, id; World w; std::vector<Door> doors; std::vector<Deco> deco; std::vector<Lamp> lamps; std::vector<Foe> foes; std::vector<Item> items; std::vector<u8> open; std::vector<u16> flow; vec3 start; float startYaw, high; int size = 256, zone = 0;   // zone: the one it is, or the one it belongs to
    bool dark() const { return kind != AR_HILLS; }
    bool isOpen(int x, int z) const { x -= G0; z -= G0; return x >= 0 && z >= 0 && x < GN && z < GN && open[z * GN + x] == 1; }   // 1 floor, 2 floor with something on it, 0 rock
};
struct Shot { vec3 pos, vel; float t; int kind; bool foe; };             // 0 grenade, 1 rocket. foe: thrown at you
struct Tracer { vec3 a, b; float t, life; vec3 col; float w; };
struct Puff { vec3 pos, vel; float t, life, r0, r1; vec3 col; float al; float grav; };
struct Flash { vec3 pos; float t, size; vec3 col; };
struct Strike { vec3 pos; float t; u32 seed; };                          // lightning on its way down: t runs from -STRIKE_WARN, at 0 it hits
static const float STRIKE_WARN = 2.5f, STRIKE_R = 5.0f;
struct You { vec3 pos, vel; float yaw, pitch, hp; int w, hand, next; float cool, reload, low, kick, bobT, bobA, draw, hurt, deadT, animT, recoil; int clip; bool grounded, crouch, zoom, dead;
    float sick, tv, tvNext; Grid bag; Stack gear[EQ_N], held; };         // hurt: you were just hit, sick: you're nearly dead, tv: static in your eyes for that long (all only for the picture). w: the gun in your hands, -1 none. hand, next: which of the four weapon places it is in. held: what hangs on the mouse in the inventory
struct Input { float fwd, side; bool jump, crouch, fire, fireHit, zoom, reload, use, heal; int pick, wheel; };
enum { NEAR_NONE, NEAR_DOOR, NEAR_ITEM, NEAR_BODY };

struct Save { Grid bag; Stack gear[EQ_N]; int w, hand, cur, via, kills; vec3 pos; float yaw; std::vector<Item> items; };   // the last checkpoint: you as you came in, and what lay around in there

static float flashK(float age) { return expf(-16 * age) + .30f * expf(-5 * age); }
static vec3 turn(vec3 v, float yaw) { float c = cosf(yaw), s = sinf(yaw); return V(v.x * c - v.z * s, v.y, v.x * s + v.z * c); }   // from a man's own axes (he faces -z) into the world

struct Game {
    WorldD wd; std::vector<Area*> area; int nz = 0, nl = 0; std::vector<Strike> strikes; std::vector<Drone> drones; float nextStrike = 4, nextDrone = 12; bool bagOpen = false, combining = false; int looting = -1; int cur = 0, viaDoor = -1;   // wd: the world as the editor left it, nz: how many zones, nl: how many tunnels
    You me; Audio* au = 0; float time = 0; std::vector<Shot> shots; std::vector<Tracer> tracers; std::vector<Puff> puffs; std::vector<Flash> flashes; float sky = 0, thunder = 9; vec3 right; char msg[64] = ""; float msgT = 0; int kills = 0; float flowT = 0;
    Save save; float zap = 0, statik = 0, crackT = 0, hailT = 1, hailFx = 0;   // zap, statik: lightning about to land on you, for the eyes and the ears
    bool worldChanged = false; float tookDmg = 0; int shotsAt = 0, hitsOn = 0;
    // the frozen door: 0 nothing, 1 the picture is closing, 2 it's opening again. Nothing else in the game moves while it runs
    int trans = 0; float fade = 0; int toArea = -1, toDoor = -1;
    Area& A() { return *area[cur]; }
    const ThemeD& sky_() { return wd.themes[wd.zones[A().zone].theme]; }
    float seeFar() { return A().dark() ? 45.0f : tmin(62.0f, fogStart(sky_(), (float)A().size) + fogDist(sky_(), (float)A().size) * .83f); }   // nobody sees further than you do

    void snd(int id, vec3 at, float g, float ref, float rate = 1) { if (au) au->at(id, delta(at, eye()), right, g, ref, rate); }
    void ui(int id, float g, float rate = 1) { if (au) au->ui(id, g, rate); }
    vec3 eye() const { return me.pos + V(0, lerpf(EYE, EYE_LOW, me.low), 0); }
    void say(const char* f, ...) { va_list a; va_start(a, f); vsnprintf(msg, sizeof msg, f, a); va_end(a); msgT = 2.2f; }

    // ------------------------------------------------------------------ building the place
    static Prop box(vec3 lo, vec3 hi, int mesh, float scale) { Prop p = {}; p.mesh = (u8)mesh; p.shape = 3; p.pos = V((lo.x + hi.x) * .5f, lo.y, (lo.z + hi.z) * .5f); p.half = (hi - lo) * .5f; p.scale = scale; p.bound = len(p.half); return p; }
    static void concrete(World& w, vec3 lo, vec3 hi) {   // in pieces of 8 m at most, which is as far as a bump looks for things to bump into
        int nx = (int)ceilf((hi.x - lo.x) / 8 - .001f), nz = (int)ceilf((hi.z - lo.z) / 8 - .001f); for (int i = 0; i < nx; i++) for (int k = 0; k < nz; k++) w.addProp(box(V(lerpf(lo.x, hi.x, i / (float)nx), lo.y, lerpf(lo.z, hi.z, k / (float)nz)), V(lerpf(lo.x, hi.x, (i + 1) / (float)nx), hi.y, lerpf(lo.z, hi.z, (k + 1) / (float)nz)), M_BLOCK, 1)); }
    static void deco(Area& a, vec3 lo, vec3 hi, vec3 tint) { a.deco.push_back({ V((lo.x + hi.x) * .5f, lo.y, (lo.z + hi.z) * .5f), (hi - lo) * .5f, tint }); }
    static void decoAt(Area& a, vec3 p, float yaw, float across, float up, float out, float halfW, float high, float thick, vec3 tint) {   // on a wall facing yaw (quarter turns only)
        vec3 f = dirFrom(yaw, 0), r = V(cosf(yaw), 0, sinf(yaw)), c = p + r * across + f * out; vec3 h = V(fabsf(r.x) * halfW + fabsf(f.x) * thick, 0, fabsf(r.z) * halfW + fabsf(f.z) * thick); deco(a, V(c.x - h.x, p.y + up, c.z - h.z), V(c.x + h.x, p.y + up + high, c.z + h.z), tint); }
    static void doorway(Area& a, vec3 p, float yaw, bool hole) {   // a steel door in a frame, or the black mouth of a tunnel
        vec3 fr = V(.13f, .13f, .125f); decoAt(a, p, yaw, -.72f, 0, .02f, .10f, 2.42f, .10f, fr); decoAt(a, p, yaw, .72f, 0, .02f, .10f, 2.42f, .10f, fr); decoAt(a, p, yaw, 0, 2.24f, .02f, .82f, .18f, .10f, fr);
        if (hole) { decoAt(a, p, yaw, 0, 0, 0, .62f, 2.24f, .03f, V(.004f, .004f, .004f)); return; }
        vec3 st = V(.205f, .125f, .085f); decoAt(a, p, yaw, 0, 0, .01f, .62f, 2.24f, .04f, st); decoAt(a, p, yaw, 0, .25f, .03f, .46f, .72f, .04f, st * .72f); decoAt(a, p, yaw, 0, 1.18f, .03f, .46f, .82f, .04f, st * .72f); decoAt(a, p, yaw, .46f, 1.02f, .08f, .06f, .06f, .05f, V(.45f, .44f, .40f)); }

    static float spanAt(const World& w, vec3 c, float r) { float lo = 1e9f, hi = -1e9f; for (int i = 0; i < 24; i++) { float a = i * PI / 12, q = i % 3 == 0 ? r * .45f : r; float h = w.height(c.x + cosf(a) * q, c.z + sinf(a) * q); lo = tmin(lo, h); hi = tmax(hi, h); } return hi - lo; }
    static float flatten(World& w, vec3 c, float r) {   // a level patch, easing back into the hills
        float s = 0; int n = 0; for (int z = -(int)r; z <= (int)r; z += 2) for (int x = -(int)r; x <= (int)r; x += 2) { s += w.height(c.x + x, c.z + z); n++; } float y = s / n; const float E = 12; r += tmax(0.0f, CELL - 1) * 1.4f; const int R = tmin(HN / 2, (int)((r + E) / CELL) + 2);   // a big zone's samples are further apart, so the flat part has to reach the ones around it
        for (int z = -R; z < R; z++) for (int x = -R; x < R; x++) { int ix = (int)floorf(c.x / CELL) + x, iz = (int)floorf(c.z / CELL) + z; vec3 d = delta(V(ix * CELL, 0, iz * CELL), c); float q = sqrtf(d.x * d.x + d.z * d.z); if (q > r + E) continue; float& h = w.h[(iz & (HN - 1)) * HN + (ix & (HN - 1))]; h = lerpf(y, h, smooth(r, r + E, q)); }
        w.removeProps([&](const Prop& p) { vec3 d = delta(p.pos, c); return d.x * d.x + d.z * d.z < (r + E + 1) * (r + E + 1); }); std::vector<Wire> keep; for (auto& q : w.wires) { vec3 d = delta(q.a, c); if (d.x * d.x + d.z * d.z > (r + E + 4) * (r + E + 4)) keep.push_back(q); } w.wires = keep; return y; }
    Foe foe(vec3 p, float yaw, int kind, u32& r) { Foe f = {}; f.pos = f.post = f.goal = canon(p); f.yaw = yaw; f.hp = kind == 2 ? 180.0f : 100.0f; f.kind = kind; f.side = 1; f.t = 1 + rnd01(r) * 4; f.look = rnd01(r) * .3f; f.r = rnd32(r) | 1; return f; }

    // a spot for something new: the flattest one of many that isn't near anything in `at`. hw: how much ground it takes
    static vec3 flatSpot(const World& w, const std::vector<vec3>& at, float hw, u32& r) {
        float best = 1e9f; vec3 c = V(0, 0, 0); for (float gap = tmin(88.0f, WORLD * .34f); best > 1e8f; gap -= 8) for (int k = 0; k < 500; k++) { vec3 q = V(rnd01(r) * WORLD, 0, rnd01(r) * WORLD); bool ok = true; for (auto& o : at) { vec3 d = delta(o, q); if (d.x * d.x + d.z * d.z < gap * gap) ok = false; } if (!ok) continue; float v = spanAt(w, q, hw + 8); if (v < best) { best = v; c = q; } }
        c.x = floorf(c.x); c.z = floorf(c.z); return c; }
    static float quarter(float yaw) { return ((int)floorf(yaw / (PI * .5f) + .5f) & 3) * PI * .5f; }   // buildings and huts stand along the grid
    int firstBuilding(int z) const { int n = nz + nl; for (int i = 0; i < z; i++) for (auto& o : wd.zones[i].obs) n += o.kind == OB_BUILDING; return n; }
    int doorTo(int from, int to, int toDoor) const { const Area& a = *area[from]; for (size_t i = 0; i < a.doors.size(); i++) if (a.doors[i].to == to && a.doors[i].toDoor == toDoor) return (int)i; return 0; }

    static void lay(Area& a, const Stack& s, vec3 p, float yaw) { a.items.push_back({ s, canon(p), false, yaw }); }
    static void layGun(Area& a, int gun, vec3 p, float yaw) { lay(a, thing(gun, 1, WPN[gun].mag), p, yaw); }
    static void layAmmo(Area& a, int gun, vec3 p) { if (AMMO[gun] >= 0) lay(a, thing(AMMO[gun], WPN[gun].pick), p, 0); }
    void makeHills(Area& a, int z) {
        const ZoneD& Z = wd.zones[z]; a.kind = AR_HILLS; a.high = 1e9f; a.size = Z.size; a.zone = z; setWorldSize((float)Z.size); World& w = a.w; w.wireK = wd.themes[Z.theme].wire; w.generate(Z.seed, MAP_HILLS);
        struct Stand { vec3 c; float yaw; int link, end; const ObD* o; }; std::vector<Stand> at; for (int l = 0; l < nl; l++) for (int e = 0; e < 2; e++) if (wd.links[l].z[e] == z) at.push_back({ V(floorf(wd.links[l].x[e]), 0, floorf(wd.links[l].y[e])), quarter(wd.links[l].yaw[e]), l, e, 0 }); for (auto& o : Z.obs) if (o.kind == OB_BUILDING) at.push_back({ V(floorf(o.x), 0, floorf(o.z)), quarter(o.yaw), 0, 0, &o });
        for (auto& s : at) flatten(w, s.c, s.o ? 17.0f : 7.0f); int nextIn = firstBuilding(z);
        for (auto& s : at) {
            u32 r = (s.o ? s.o->seed : wd.links[s.link].seed + s.end) * 977u | 1; vec3 c = s.c; c.y = w.height(c.x, c.z); float yaw = s.yaw; vec3 f = dirFrom(yaw, 0), sd = V(cosf(yaw), 0, sinf(yaw)); auto P = [&](float x, float y, float z_) { return c + sd * x + f * z_ + V(0, y, 0); }; auto con = [&](float x0, float y0, float z0, float x1, float y1, float z1) { vec3 p = P(x0, y0, z0), q = P(x1, y1, z1); concrete(w, V(tmin(p.x, q.x), p.y, tmin(p.z, q.z)), V(tmax(p.x, q.x), q.y, tmax(p.z, q.z))); };
            if (!s.o) {   // a concrete hut over the stairs
                con(-1.8f, -2, -2.4f, 1.8f, 2.75f, 1.6f); con(-2.1f, 2.75f, -2.7f, 2.1f, 3.0f, 2.1f); con(-1.8f, -1, 1.6f, -1.45f, 2.75f, 2.1f); con(1.45f, -1, 1.6f, 1.8f, 2.75f, 2.1f);
                vec3 dp = P(0, 0, 1.6f); doorway(a, dp, yaw, true); a.doors.push_back({ dp, yaw, nz + s.link, s.end, "go down into the tunnel" }); a.lamps.push_back({ P(0, 2.60f, 2.0f), V(.35f, 1.0f, .55f), 9, false }); continue; }
            int b = s.o->size; float hx = 7.0f + b * 1.5f + (rnd32(r) % 3), hz = 5.5f + (rnd32(r) % 3), H = 4.6f + b * .9f; bool tall = b > 0;
            con(-hx, -2, -hz, hx, H, hz); con(-hx - .25f, H, -hz - .25f, hx + .25f, H + .35f, hz + .25f); if (tall) { con(-hx + 2, H + .35f, -hz + 1.5f, hx * .3f, H + 3.4f, hz - 1.8f); con(-hx + 1.8f, H + 3.4f, -hz + 1.3f, hx * .3f + .2f, H + 3.7f, hz - 1.6f); } con(-1.3f, 2.6f, hz, 1.3f, 2.78f, hz + 1.1f);   // the roof's lip, an upper floor, a canopy
            vec3 dp = P(0, 0, hz); doorway(a, dp, yaw, false); a.doors.push_back({ dp, yaw, nextIn++, 0, "go in" }); a.lamps.push_back({ P(0, 2.50f, hz + .7f), V(1.0f, .62f, .26f), 10, false });
            for (int q = 0; q < 4; q++) { float yw = yaw + q * PI * .5f, half = q & 1 ? hz : hx, out = q & 1 ? hx : hz; vec3 fw = dirFrom(yw, 0); for (float x = -half + 1.6f; x < half - 1.2f; x += 2.7f) { if (q == 0 && fabsf(x) < 2.0f) continue; vec3 p = c + fw * out; decoAt(a, p, yw, x, 1.75f, .01f, .55f, .95f, .03f, V(.035f, .042f, .045f)); decoAt(a, p, yw, x, 1.62f, .03f, .68f, .12f, .10f, V(.30f, .30f, .28f)); for (int k = -1; k <= 1; k++) decoAt(a, p, yw, x + k * .27f, 1.75f, .05f, .02f, .95f, .02f, V(.14f, .10f, .08f)); } }   // barred windows
            for (int q = 0; q < 5; q++) { float an = yaw + (q == 2 ? .36f : (q - 2) * .62f + (rnd01(r) - .5f) * .2f), d = 9.5f + hz * .7f + (q == 2 ? 6 : rnd01(r) * 5); vec3 p = c + dirFrom(an, 0) * d; p.y = w.height(p.x, p.z) - (q == 2 ? .15f : .5f); Prop k = {}; k.mesh = q == 2 ? M_TRUCK : M_WALL; k.shape = 3; k.pos = p; k.yaw = an + (rnd01(r) - .5f) * .8f + (q == 2 ? PI * .5f : 0); k.scale = 1; k.half = q == 2 ? V(1.1f, 1.05f, 2.7f) : V(2.2f, 1.15f, .2f); k.bound = q == 2 ? 3.2f : 2.6f; w.addProp(k); }   // cover in front of it
            for (int q = 0; q < s.o->guards; q++) { float an = yaw + (q * 2 * PI / s.o->guards) + rnd01(r) * .5f, d = (hx + 3.0f) + rnd01(r) * 4; vec3 p = c + dirFrom(an, 0) * d; w.collide(p, .4f); p.y = w.height(p.x, p.z); a.foes.push_back(foe(p, an, b == 2 && q == 2 ? 2 : q % 4 == 3, r)); }
            for (int q = 0; q < 3; q++) { vec3 p = c + dirFrom(rnd01(r) * 2 * PI, 0) * (hx + 3 + rnd01(r) * 9); w.collide(p, .4f); p.y = w.height(p.x, p.z); lay(a, pickOne(JUNK, r), p, rnd01(r) * 6); } }
        for (auto& o : Z.obs) { vec3 p = V(o.x, 0, o.z); u32 r = o.seed * 7919u | 1; if (o.kind == OB_BUILDING || o.kind >= OB_NPC || (o.kind == OB_WEAPON && o.gun < 0)) continue; w.collide(p, .4f); p.y = w.height(p.x, p.z); if (o.kind >= OB_SMG && o.kind <= OB_MASKED) a.foes.push_back(foe(p, o.yaw, o.kind - OB_SMG, r)); else if (o.kind == OB_MEDKIT || o.kind == OB_SUIT) lay(a, thing(o.kind == OB_SUIT ? I_HAILSUIT : I_MEDKIT), p, o.yaw); else { layGun(a, o.gun, p, o.yaw); vec3 q = p + V(.55f, 0, 0); w.collide(q, .3f); q.y = w.height(q.x, q.z); layAmmo(a, o.gun, q); } }
        if (z == wd.startZone) { a.start = V(wd.sx, 0, wd.sz); a.startYaw = wd.syaw; } else if (!a.doors.empty()) { a.start = a.doors[0].pos + dirFrom(a.doors[0].yaw, 0) * 10; a.startYaw = a.doors[0].yaw + PI; } else { a.start = V(WORLD * .5f, 0, WORLD * .5f); a.startYaw = 0; }
        a.start.y = w.height(a.start.x, a.start.z); w.collide(a.start, .5f); a.start = canon(a.start); a.start.y = w.height(a.start.x, a.start.z); }

    // ---- the grid ones: carve rooms, then stand a wall wherever rock touches air
    static void carve(Area& a, int x0, int z0, int x1, int z1) { for (int z = tmax(1, z0); z < tmin(GN - 1, z1); z++) for (int x = tmax(1, x0); x < tmin(GN - 1, x1); x++) a.open[z * GN + x] = 1; }
    static void fill(World& w, float x0, float z0, float x1, float z1, float h) { for (int z = (int)z0; z <= (int)z1; z++) for (int x = (int)x0; x <= (int)x1; x++) { float& q = w.h[z * HN + x]; q = tmin(q, -1e-4f * h); } }   // the height samples carry what throws a shadow (common.glsl)
    static void shell(Area& a) {
        const float H = a.high; auto solid = [&](int x, int z) { return x < 0 || z < 0 || x >= GN || z >= GN || !a.open[z * GN + x]; }; std::vector<u8> wall(GN * GN, 0);
        for (int z = 0; z < GN; z++) for (int x = 0; x < GN; x++) if (solid(x, z)) for (int k = 0; k < 9; k++) if (!solid(x + k % 3 - 1, z + k / 3 - 1)) wall[z * GN + x] = 1;
        for (int z = 0; z < GN; z++) for (int x = 0; x < GN; x++) if (wall[z * GN + x] == 1) { int nx = 1, nz = 1; while (nx < 8 && x + nx < GN && wall[z * GN + x + nx] == 1) nx++; if (nx == 1) while (nz < 8 && z + nz < GN && wall[(z + nz) * GN + x] == 1) nz++; for (int i = 0; i < nx * nz; i++) wall[(z + i / nx) * GN + x + i % nx] = 2;
            concrete(a.w, V((float)G0 + x, -.5f, (float)G0 + z), V((float)G0 + x + nx, H, (float)G0 + z + nz)); fill(a.w, (float)G0 + x, (float)G0 + z, (float)G0 + x + nx, (float)G0 + z + nz, H); }
        for (int z = 0; z < GN; z += 8) for (int x = 0; x < GN; x += 8) { bool any = false; for (int i = 0; i < 64; i++) any |= !solid(x + i % 8, z + i / 8); if (any) concrete(a.w, V((float)G0 + x, H, (float)G0 + z), V((float)G0 + x + 8, H + .4f, (float)G0 + z + 8)); } }
    static void blank(Area& a, int kind, float high) { a.kind = kind; a.high = high; World& w = a.w; w.seed = 1; w.map = MAP_HILLS; memset(w.h, 0, sizeof w.h); a.open.assign(GN * GN, 0); a.flow.assign(GN * GN, 0xffff); }
    static bool roomFor(const Area& a, int x, int z, int s) { for (int k = -2; k < s + 2; k++) for (int i = -2; i < s + 2; i++) if (!a.isOpen(x + i, z + k)) return false; return true; }   // two clear meters all round, so nobody gets walled in and the shadows stay honest
    static void crate(Area& a, int x, int z, int s) { a.w.addProp(box(V((float)x, 0, (float)z), V((float)x + s, (float)s, (float)z + s), M_CRATE, s / 1.3f)); fill(a.w, (float)x, (float)z, (float)x + s, (float)z + s, (float)s); for (int k = 0; k < s * s; k++) a.open[(z - G0 + k / s) * GN + x - G0 + k % s] = 2; }

    void makeTunnel(Area& a, int t) {
        const LinkD& L_ = wd.links[t]; a.zone = L_.z[0]; blank(a, AR_TUNNEL, 3.0f); u32 r = L_.seed * 31u | 1; int x = 3, z = 12 + (int)(rnd32(r) % 32), n = 0; const int W2 = 2; std::vector<vec3> path; path.push_back(V(3, 0, (float)z));
        while (x < GN - 4) { int nx = tmin(GN - 4, x + 11 + (int)(rnd32(r) % 5)); if (GN - 4 - nx < 8) nx = GN - 4; carve(a, x - (n ? W2 : 0), z - W2, nx + (nx < GN - 4 ? W2 : 0), z + W2); x = nx; path.push_back(V((float)x, 0, (float)z)); if (x >= GN - 4) break; int nz; do nz = 6 + (int)(rnd32(r) % (GN - 12)); while (abs(nz - z) < 10); carve(a, x - W2, tmin(z, nz) - W2, x + W2, tmax(z, nz) + W2); z = nz; path.push_back(V((float)x, 0, (float)z)); n++; }
        shell(a); float acc = 5; int k = 0; for (size_t i = 0; i + 1 < path.size(); i++) { vec3 d = path[i + 1] - path[i]; float L = len(d), s = 0; while (s + acc < L) { s += acc; acc = 11; vec3 p = path[i] + d * (s / L); a.lamps.push_back({ V(G0 + p.x, a.high - .25f, G0 + p.z), V(1.05f, .80f, .50f), 15, k % 4 == 2 }); k++; } acc -= L - s; }
        for (int i = 0; i < 14; i++) { vec3 p = path[1 + rnd32(r) % (path.size() - 1)]; int cx = G0 + (int)p.x + (int)(rnd32(r) % 9) - 4, cz = G0 + (int)p.z + (int)(rnd32(r) % 9) - 4; for (int q = 0; q < 1; q++) if (a.isOpen(cx, cz) && !a.isOpen(cx, cz - 1) && a.isOpen(cx, cz + 1) && a.isOpen(cx, cz + 2) && a.isOpen(cx + 1, cz) && a.isOpen(cx - 1, cz) && a.isOpen(cx, cz + 3)) crate(a, cx, cz, 1); }
        vec3 p0 = V((float)G0 + 3, 0, G0 + path[0].z), p1 = V((float)G0 + GN - 4, 0, G0 + path.back().z); a.doors.push_back({ p0, PI * .5f, L_.z[0], doorTo(L_.z[0], nz + t, 0), "climb out" }); a.doors.push_back({ p1, -PI * .5f, L_.z[1], doorTo(L_.z[1], nz + t, 1), "climb out" }); doorway(a, p0, PI * .5f, false); doorway(a, p1, -PI * .5f, false);
        for (int k = 0, n_ = 0; k < 400 && n_ < 5; k++) { int cx = G0 + (int)(rnd32(r) % GN), cz = G0 + (int)(rnd32(r) % GN); if (a.isOpen(cx, cz)) { lay(a, pickOne(JUNK, r), V(cx + .5f, 0, cz + .5f), rnd01(r) * 6); n_++; } } }

    void makeInside(Area& a, int z, const ObD& o, int id) {
        const int b = o.size; a.zone = z; blank(a, AR_INSIDE, 3.5f); u32 r = o.seed * 61u | 1; int RX = b == 0 ? 3 : 4, RZ = b == 2 ? 4 : b == 1 ? 3 : 2; const int P = 13; struct Room { int x0, z0, x1, z1; } rm[16];
        for (int j = 0; j < RZ; j++) for (int i = 0; i < RX; i++) { Room& q = rm[j * RX + i]; q.x0 = 2 + i * P + (int)(rnd32(r) % 2); q.z0 = 2 + j * P + (int)(rnd32(r) % 2); q.x1 = 1 + (i + 1) * P - (int)(rnd32(r) % 3); q.z1 = 1 + (j + 1) * P - (int)(rnd32(r) % 3); carve(a, q.x0, q.z0, q.x1, q.z1); }
        std::vector<int> in(RX * RZ, 0); in[0] = 1; int left = RX * RZ - 1; auto join = [&](int p, int q) { int i0 = tmin(p, q), i1 = tmax(p, q); Room &u = rm[i0], &v = rm[i1]; if (i1 - i0 == 1) { int c = tmax(u.z0, v.z0) + 1 + (int)(rnd32(r) % 6); carve(a, u.x1 - 1, c, v.x0 + 1, c + 2 + (int)(rnd32(r) % 2)); } else { int c = tmax(u.x0, v.x0) + 1 + (int)(rnd32(r) % 6); carve(a, c, u.z1 - 1, c + 2 + (int)(rnd32(r) % 2), v.z0 + 1); } };
        auto side = [&](int p, int d) { int i = p % RX, j = p / RX; i += d == 0 ? 1 : d == 1 ? -1 : 0; j += d == 2 ? 1 : d == 3 ? -1 : 0; return i < 0 || j < 0 || i >= RX || j >= RZ ? -1 : j * RX + i; };
        while (left) { int p = (int)(rnd32(r) % (RX * RZ)), q = side(p, (int)(rnd32(r) & 3)); if (!in[p] || q < 0 || in[q]) continue; join(p, q); in[q] = 1; left--; } for (int k = 0; k < RX * RZ / 3; k++) { int p = (int)(rnd32(r) % (RX * RZ)), q = side(p, (int)(rnd32(r) & 3)); if (q >= 0) join(p, q); }   // every room can be reached, some two ways
        shell(a); Room& e = rm[0]; vec3 dp = V((float)G0 + e.x0, 0, G0 + floorf((e.z0 + e.z1) * .5f)); while (!a.isOpen((int)dp.x, (int)dp.z) || a.isOpen((int)dp.x - 1, (int)dp.z)) dp.z += 1; a.doors.push_back({ dp, PI * .5f, z, doorTo(z, id, 0), "go outside" }); doorway(a, dp, PI * .5f, false);
        findWay(a, dp + V(1, 0, 0)); int far_ = 1, fd = -1; for (int i = 1; i < RX * RZ; i++) { int d = a.flow[((rm[i].z0 + rm[i].z1) / 2) * GN + (rm[i].x0 + rm[i].x1) / 2]; if (d != 0xffff && d > fd) { fd = d; far_ = i; } }
        for (int i = 0; i < RX * RZ; i++) { Room& q = rm[i]; vec3 c = V(G0 + (q.x0 + q.x1) * .5f, 0, G0 + (q.z0 + q.z1) * .5f); bool dim = i && rnd01(r) < .2f; a.lamps.push_back({ c + V(0, a.high - .25f, 0), i == far_ ? V(1.15f, .40f, .28f) : dim ? V(.55f, .62f, .60f) : V(1.02f, 1.10f, 1.0f), 19, rnd01(r) < .15f });
            int things = 2 + (int)(rnd32(r) % 3); for (int k = 0; k < 40 && things; k++) { int s = rnd01(r) < .5f ? 2 : 1, x = G0 + q.x0 + (int)(rnd32(r) % 11), y = G0 + q.z0 + (int)(rnd32(r) % 11); if (!roomFor(a, x, y, s) || len(V(x + .5f, 0, y + .5f) - dp) < 6 || len(V(x + s * .5f, 0, y + s * .5f) - c) < 2.2f) continue; things--; if (s == 1 && rnd01(r) < .55f) { concrete(a.w, V((float)x, -.5f, (float)y), V(x + 1.0f, a.high, y + 1.0f)); fill(a.w, (float)x, (float)y, x + 1.0f, y + 1.0f, a.high); a.open[(y - G0) * GN + x - G0] = 2; } else crate(a, x, y, s); } }   // crates and pillars
        findWay(a, dp + V(1, 0, 0)); auto spot = [&](int i, vec3& o) { for (int k = 0; k < 60; k++) { int x = rm[i].x0 + 1 + (int)(rnd32(r) % 10), y = rm[i].z0 + 1 + (int)(rnd32(r) % 10); if (x < rm[i].x1 && y < rm[i].z1 && a.isOpen(G0 + x, G0 + y) && a.flow[y * GN + x] != 0xffff) { o = V(G0 + x + .5f, 0, G0 + y + .5f); return true; } } return false; };
        vec3 p; for (int i = 1; i < RX * RZ; i++) { int N = RX * RZ - 1, m = o.inside / N + ((i + N - far_) % N < o.inside % N); for (int k = 0; k < m; k++) if (spot(i, p)) { int kd = rnd01(r) < .16f; if (i == far_ && k == 0 && b > 0) kd = 2; a.foes.push_back(foe(p, rnd01(r) * 2 * PI, kd, r)); } if (i != far_ && rnd01(r) < .55f && spot(i, p)) { bool med = rnd01(r) < .5f; float yw = rnd01(r) * 6; lay(a, med ? ROOM_MEDS[(i + id) % 5] : thing(I_9MM, 17), p, yw); } }
        if (o.gun >= 0 && spot(far_, p)) layGun(a, o.gun, p, 1); if (spot(far_, p)) lay(a, thing(I_MEDKIT), p, 2); if (o.gun > 0 && spot(far_, p)) layAmmo(a, o.gun, p);   // what the guards were guarding
        if (id == firstBuilding(z) && nearHail(z) && spot(far_, p)) lay(a, thing(I_HAILSUIT), p, 1);
        for (int i = 0; i < RX * RZ; i++) for (int k = 1 + (int)(rnd32(r) % 3); k > 0; k--) if (spot(i, p)) lay(a, pickOne(JUNK, r), p, rnd01(r) * 6); }

    bool hailIn(int z) const { return wd.themes[wd.zones[z].theme].hail > 0; }
    bool nearHail(int z) const { bool h = hailIn(z); for (auto& l : wd.links) for (int e = 0; e < 2; e++) if (l.z[e] == z) h |= hailIn(l.z[1 - e]); return h; }   // rocks fall here or one tunnel away: the zone's first building has a suit in its best room
    void drop() { for (auto* a : area) delete a; area.clear(); }
    void make(int i) {   // one area, out of its seed: the same every time
        if (i < nz) { makeHills(*area[i], i); return; } setWorldSize(256); if (i < nz + nl) { makeTunnel(*area[i], i - nz); return; }
        for (int z = 0; z < nz; z++) { int k = firstBuilding(z); for (auto& o : wd.zones[z].obs) if (o.kind == OB_BUILDING) { if (k == i) makeInside(*area[k], z, o, k); k++; } } }
    void build(const WorldD& nw) { wd = nw; drop(); nz = (int)wd.zones.size(); nl = (int)wd.links.size(); int n = firstBuilding(nz); for (int i = 0; i < n; i++) { area.push_back(new Area()); area[i]->id = i; } for (int i = 0; i < n; i++) make(i); }

    // ------------------------------------------------------------------ checkpoints: every door you come through is one. Dying puts back what you had then, and everybody in there
    void mark() { save.bag = me.bag; for (int i = 0; i < EQ_N; i++) save.gear[i] = me.gear[i]; save.w = me.w; save.hand = me.hand; save.cur = cur; save.via = viaDoor; save.kills = kills; save.pos = me.pos; save.yaw = me.yaw; save.items = A().items; }
    void retry() {
        cur = save.cur; viaDoor = save.via; kills = save.kills; delete area[cur]; area[cur] = new Area(); area[cur]->id = cur; make(cur); setWorldSize((float)A().size); A().items = save.items; me = You(); me.hp = 100; me.bag = save.bag; for (int i = 0; i < EQ_N; i++) me.gear[i] = save.gear[i]; me.w = save.w; me.hand = me.next = save.hand; me.pos = save.pos; me.yaw = save.yaw; me.grounded = true;
        bool gun = false; for (int i = 0; i < HANDS_N; i++) gun |= me.gear[i].id > W_KNIFE; if (gun) return; me.gear[me.gear[EQ_W3].id < 0 ? EQ_W3 : me.gear[EQ_W4].id < 0 ? EQ_W4 : EQ_W1] = thing(W_PISTOL, 1, 17); Stack s = thing(I_9MM, 34); me.bag.add(s); }   // never left with nothing to shoot with
    void buildOne(const WorldD& nw, int z) {   // only one zone from outside, for the editor to look at
        wd = nw; drop(); nz = (int)wd.zones.size(); nl = (int)wd.links.size(); area.push_back(new Area()); area[0]->id = 0; makeHills(*area[0], z); cur = 0; clearAir(); me = You(); me.w = -1; me.hp = 100; me.pos = A().start; me.yaw = A().startYaw; right = V(1, 0, 0); worldChanged = true; }
    void putAt(int z, float x, float y, float yaw) { cur = z; setWorldSize((float)A().size); me.pos = canon(V(x, 0, y)); me.pos.y = 1e4f; A().w.collide(me.pos, .34f); me.pos.y = A().w.floorAt(me.pos); me.yaw = yaw; worldChanged = true; mark(); }
    void newGame(const WorldD& nw) {
        build(nw); me = You(); me.hp = 100; me.bag.w = 12; me.bag.h = 6; me.gear[EQ_W3] = thing(W_PISTOL, 1, 17); me.gear[EQ_W4] = thing(W_KNIFE); me.gear[EQ_SHIRT] = thing(I_TSHIRT); me.gear[EQ_LEGS] = thing(I_PANTS); me.gear[EQ_SOCKS] = thing(I_SOCKS); me.gear[EQ_FEET] = thing(I_SNEAKERS); Stack s0 = thing(I_9MM, 68), s1 = thing(I_BANDAGE, 2); me.bag.add(s0); me.bag.add(s1);
        me.w = W_PISTOL; me.hand = me.next = 2; bagOpen = combining = false; looting = -1; nextDrone = 12; me.grounded = true; cur = wd.startZone; setWorldSize((float)A().size); viaDoor = -1; kills = 0; time = 0; nextStrike = 4; trans = 0; fade = 0; msgT = 0; sky = 0; thunder = 9; clearAir(); me.pos = A().start; me.yaw = A().startYaw; worldChanged = true; right = V(1, 0, 0); mark(); }
    void clearAir() { zap = statik = 0; shots.clear(); tracers.clear(); puffs.clear(); flashes.clear(); strikes.clear(); drones.clear(); }

    // ------------------------------------------------------------------ what you carry
    int& mag() { return me.gear[EQ_W1 + me.hand].mag; }                  // rounds in the gun you're holding
    int spare() const { return me.w < 0 || AMMO[me.w] < 0 ? 0 : me.bag.count(AMMO[me.w]); }   // and in your bag for it
    float armor() const { int n = 0; for (int i = EQ_HEAD; i < EQ_N; i++) if (me.gear[i].id >= 0) n += ITEM[me.gear[i].id].armor; return tmin(.40f, n / 100.0f); }
    void dropHere(Stack& s) { if (s.id < 0) return; vec3 p = me.pos + dirFrom(me.yaw, 0) * .7f; A().w.collide(p, .3f); p.y = A().w.floorAt(p + V(0, .5f, 0)); lay(A(), s, p, me.yaw + 1.2f); s = Stack(); }
    void keep(Stack& s) { if (s.id >= 0 && !me.bag.add(s)) dropHere(s); }   // into the bag, or at your feet if there's no room
    void closeBag() { keep(me.held); bagOpen = combining = false; looting = -1; }
    void openBag(int body) { if (me.dead || trans) return; bagOpen = true; looting = body; me.zoom = false; ui(S_THROW, .25f, .7f); }
    void locked(bool mags) { say(mags ? "biometrically locked: the magazine won't come out" : "biometrically locked: it won't work for you"); ui(S_DRY, .5f); }
    bool heal(Stack& s) { const ItemDef& d = ITEM[s.id]; if (!d.heal) return false; if (me.hp >= 100) { say("you're not hurt"); return false; } me.hp = tmin(100.0f, me.hp + d.heal); say("%s: +%d", d.name, d.heal); ui(S_MAGIN, .5f, .7f); if (--s.n <= 0) s = Stack(); return true; }
    void healBest() {   // the biggest that isn't mostly wasted, or else the smallest there is
        float need = 100 - me.hp; int best = -1; for (int i = 0; i < (int)me.bag.in.size(); i++) { int h = ITEM[me.bag.in[i].s.id].heal; if (!h) continue; int b = best < 0 ? 0 : ITEM[me.bag.in[best].s.id].heal; bool fit = h <= need * 1.3f, bf = b && b <= need * 1.3f; if (best < 0 || (fit && !bf) || (fit && bf && h > b) || (!fit && !bf && h < b)) best = i; }
        if (best < 0) { say("no medicine"); return; } if (heal(me.bag.in[best].s) && me.bag.in[best].s.id < 0) me.bag.in.erase(me.bag.in.begin() + best); }
    bool unload(Stack& g) {   // takes the rounds out of a gun
        if (!g.gun() || AMMO[g.id] < 0) return false; if (g.locked) { locked(true); return false; } if (!g.mag) { say("it's empty"); return false; } if (&g == &me.gear[EQ_W1 + me.hand]) me.reload = 0; Stack s = thing(AMMO[g.id], g.mag); g.mag = 0; ui(S_MAGOUT, .5f); keep(s); return true; }
    bool wear(int eq, Stack& s) {   // s into that place, and whatever was there into s
        if (s.id >= 0) { if (!fitsPlace(eq, s)) return false; if (s.locked) { locked(false); return false; } } std::swap(me.gear[eq], s); if (eq == EQ_W1 + me.hand) me.reload = 0; ui(S_MAGOUT, .3f, 1.3f); return true; }
    bool putOn(Stack& s) {   // into the first free place for it, or in exchange for what's there. Long guns leave the short places alone
        int to = -1; for (int i = EQ_N; i-- > 0;) if (fitsPlace(i, s) && (to < 0 || me.gear[i].id < 0)) if (to < 0 || me.gear[to].id >= 0 || i > EQ_W2) to = i; return to >= 0 && wear(to, s); }
    // `h` put on `t`. false: they don't go together. What comes out takes t's place if t is used up, and otherwise goes into the bag
    bool combine(Stack& h, Stack& t) {
        if (h.locked || t.locked) { locked(false); return false; } if (!canCombine(h, t)) { say("those don't go together"); ui(S_DRY, .3f); return false; }
        if (loads(t, h) || loads(h, t)) { Stack &g = loads(t, h) ? t : h, &b = &g == &t ? h : t; int k = tmin(WPN[g.id].mag - g.mag, b.n); g.mag += k; b.n -= k; if (!b.n) b = Stack(); say("loaded the %s", ITEM[g.id].name); ui(S_MAGIN, .5f); return true; }
        if (h.id == t.id) { int k = tmin(h.n, ITEM[t.id].stack - t.n); t.n += k; h.n -= k; if (!h.n) h = Stack(); ui(S_MAGIN, .3f, 1.4f); return true; }
        const Recipe r = *recipeOf(h.id, t.id); Stack out = thing(r.out, r.n); for (Stack* s : { &h, &t }) if (s->id != r.keep && --s->n <= 0) *s = Stack(); say("made: %s", ITEM[r.out].name); ui(S_BOLT, .5f, 1.2f);
        if (t.id < 0) t = out; else if (h.id < 0) h = out; else keep(out); return true; }

    void keepIn(Grid& g, Stack& s) { if (s.id >= 0 && !g.add(s)) keep(s); }   // back to where it came from, if it still has something in it
    bool combineIn(Grid& g, int i) {   // the held thing on the i-th in a grid. What comes out may need more room than there was
        Grid::Cell c = g.in[i]; const Stack was = c.s; if (!combine(me.held, c.s)) return false; if (c.s.id == was.id) { g.in[i].s = c.s; return true; } g.in.erase(g.in.begin() + i); if (c.s.id < 0) return true;
        if (g.under(c.x, c.y, c.s.w(), c.s.h()) == -1) g.in.push_back(c); else if (!g.add(c.s)) keep(c.s); return true; }

    // a dead man's pockets: his gun, locked to him, maybe loose rounds for it, and a few of his things
    void fillPockets(Foe& f) {
        u32& r = f.r; f.loot = Grid(); f.loot.w = 10; f.loot.h = 4; if (f.kind == 2) { Stack k = thing(W_KNIFE, 1, 0, true), n = thing(I_GREN, 1 + rnd32(r) % 2); f.loot.add(k); f.loot.add(n); for (int i = 2 + (int)(rnd32(r) % 2); i > 0; i--) { Stack s = pickOne(POCKET, r); f.loot.add(s); } return; } Stack g = f.kind ? thing(W_RIFLE, 1, 1 + rnd32(r) % 5, true) : thing(W_SMG, 1, 5 + rnd32(r) % 26, true); f.loot.add(g);
        if (rnd01(r) < .7f) { Stack s = f.kind ? thing(I_RIFLE, 2 + rnd32(r) % 5) : thing(I_9MM, 6 + rnd32(r) % 17); f.loot.add(s); } for (int k = 1 + (int)(rnd32(r) % 3); k > 0; k--) { Stack s = pickOne(POCKET, r); f.loot.add(s); } }
    // what E would do right now: the closest thing, the ones you look at first
    int closest(int& which) {
        Area& a = A(); int kind = NEAR_NONE; float best = 1e9f; vec3 f = dirFrom(me.yaw, 0); auto offer = [&](int k, int i, vec3 p, float reach) { vec3 d = delta(p, me.pos); if (fabsf(d.y) > 2) return; d.y = 0; float l = len(d); if (l > reach) return; float s = (l + .4f) * (1.8f - dot(f, l > .05f ? d * (1 / l) : f)); if (s < best) { best = s; kind = k; which = i; } };
        for (size_t i = 0; i < a.doors.size(); i++) offer(NEAR_DOOR, (int)i, a.doors[i].pos, 2.3f); for (size_t i = 0; i < a.items.size(); i++) if (!a.items[i].taken) offer(NEAR_ITEM, (int)i, a.items[i].pos, 1.7f);
        for (size_t i = 0; i < a.foes.size(); i++) if (a.foes[i].dead && a.foes[i].dieT > .6f && !a.foes[i].loot.in.empty()) offer(NEAR_BODY, (int)i, a.foes[i].pos, 1.9f); return kind; }
    void pickUp(Item& it) {   // guns go straight into a free weapon place
        Stack s = it.s; int id = s.id, n = s.n; if (s.gun() && !s.locked) for (int i = 0; i < HANDS_N; i++) if (me.gear[i].id < 0 && fitsPlace(i, s) && (s.w() <= 2 ? i > EQ_W2 : true)) { me.gear[i] = s; s = Stack(); if (!me.reload) me.next = i; break; }
        if (s.id >= 0) me.bag.add(s); if (s.id == id && s.n == n) { say("no room for the %s", ITEM[id].name); ui(S_DRY, .3f); return; } ui(S_MAGIN, .5f); if (n - s.n > 1) say("%s x%d", ITEM[id].name, n - s.n); else say("%s", ITEM[id].name); if (s.id < 0) it.taken = true; else it.s = s; }

    // ------------------------------------------------------------------ doors
    void leave(int to, int door) { if (trans) return; closeBag(); trans = 1; fade = 0; toArea = to; toDoor = door; ui(S_DOOR, .7f); }
    void arrive() {   // the screen is black: everything changes at once
        clearAir(); flowT = 0; sky = 0; if (me.dead) { retry(); worldChanged = true; return; }
        cur = toArea; viaDoor = toDoor; Area& a = A(); setWorldSize((float)a.size); if (toDoor >= 0) { const Door& d = a.doors[toDoor]; me.pos = canon(d.pos + dirFrom(d.yaw, 0) * 1.2f); me.yaw = d.yaw; } else { me.pos = a.start; me.yaw = a.startYaw; } me.pos.y = a.w.floorAt(me.pos + V(0, .3f, 0)); me.vel = V(0, 0, 0); me.pitch = 0; me.grounded = true; me.low = 0; me.crouch = me.zoom = false; me.reload = 0; me.clip = 0; me.kick = me.recoil = 0; me.hurt = 0; me.cool = tmax(me.cool, .15f);
        for (auto& f : a.foes) if (!f.dead) { f.alert = false; f.sees = false; f.notice = 0; f.state = ST_IDLE; f.want = 0; f.stance = 0; f.moving = false; f.mode = MM_STAND; f.fade = f.mt = 0; f.thrown = 0; } worldChanged = true; mark(); say("checkpoint"); }
    bool runDoor(float dt) {   // true: everything else stays frozen
        if (!trans) return false; if (trans == 1) { fade += dt * 1.25f; if (fade >= 1) { fade = 1; arrive(); trans = 2; } } else { fade -= dt * 1.25f; if (fade <= 0) { fade = 0; trans = 0; } } return true; }

    // ------------------------------------------------------------------ finding the way inside: how many steps every square is from p
    static void findWay(Area& a, vec3 p) {
        std::fill(a.flow.begin(), a.flow.end(), (u16)0xffff); int x = (int)p.x - G0, z = (int)p.z - G0; if (x < 0 || z < 0 || x >= GN || z >= GN) return; static std::vector<int> q; q.clear(); q.push_back(z * GN + x); a.flow[q[0]] = 0;
        for (size_t i = 0; i < q.size(); i++) { int c = q[i], cx = c % GN, cz = c / GN; static const int D[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } }; for (auto& d : D) { int nx = cx + d[0], nz = cz + d[1]; if (nx < 0 || nz < 0 || nx >= GN || nz >= GN) continue; int n = nz * GN + nx; if (a.open[n] != 1 || a.flow[n] != 0xffff) continue; a.flow[n] = (u16)(a.flow[c] + 1); q.push_back(n); } } }
    bool step(const Area& a, vec3 p, vec3& to) {   // the best square next to this one, corners not cut
        int x = (int)p.x - G0, z = (int)p.z - G0, best = -1, bv = 0xffff; auto at = [&](int i, int k) { return i < 0 || k < 0 || i >= GN || k >= GN ? 0xffff : (int)a.flow[k * GN + i]; }; bv = at(x, z);
        for (int k = 0; k < 9; k++) { int i = k % 3 - 1, j = k / 3 - 1; if (i && j && (at(x + i, z) == 0xffff || at(x, z + j) == 0xffff)) continue; int v = at(x + i, z + j); if (v < bv) { bv = v; best = k; } } if (best < 0) return false; to = V(G0 + x + best % 3 - 1 + .5f, p.y, G0 + z + best / 3 - 1 + .5f); return true; }

    // ------------------------------------------------------------------ the enemies
    static int stanceOf(const Foe& f) { return f.stance < .5f ? 0 : f.stance < 1.5f ? 1 : 2; }
    static int poseOf(const Foe& f, float time) {   // which picture he is, out of SOL_POSE or the masked man's MSK_POSE
        if (f.kind == 2) { auto Q = [&](int an, int i) { return MSK_ANIM[an][0] + (int)clampf((float)i, 0, MSK_ANIM[an][1] - 1.0f); }; if (f.dead) return Q(MA_DIE, (int)(f.dieT / .12f)); if (f.mode == MM_PHASE) return Q(MA_PHASE, f.side > 0 ? 0 : 1); if (f.mode == MM_BEHIND) return Q(MA_STAB, 0); if (f.mode == MM_STABBED) return Q(MA_STAB, 1); if (f.thrown == 1) return Q(MA_THROW, 0); if (f.thrown == 2) return Q(MA_THROW, 1); return Q(MA_IDLE, (int)(time * .8f + f.phase * 9) & 1); }
        int k = f.kind * SOL_KIND; auto P = [&](int an, int i) { return k + SOL_ANIM[an][0] + (int)clampf((float)i, 0, SOL_ANIM[an][1] - 1.0f); };
        if (f.dead) return P(AN_DIE_STAND + f.dieAnim, (int)(f.dieT / .11f)); if (f.stance >= 1.75f) return f.kick > .12f ? P(AN_SHOOT_PRONE, f.kick > .55f ? 0 : 1) : P(AN_DROP, 1); if (f.stance >= 1.25f) return P(AN_DROP, 0); if (f.stance >= .75f) return f.kick > .12f ? P(AN_SHOOT_CROUCH, f.kick > .55f ? 0 : 1) : P(AN_DUCK, 1); if (f.stance >= .25f) return P(AN_DUCK, 0);
        if (f.moving) return P(AN_RUN, (int)(f.phase * SOL_ANIM[AN_RUN][1]) % SOL_ANIM[AN_RUN][1]); if (f.kick > .12f) return P(AN_SHOOT_STAND, f.kick > .55f ? 0 : 1); return P(AN_IDLE, f.alert ? 0 : (int)(time * .7f + f.phase * 9) & 3); }
    static const SolPose& shapeOf(const Foe& f, float time) { return (f.kind == 2 ? MSK_POSE : SOL_POSE)[poseOf(f, time)]; }
    float hitFoe(const Foe& f, vec3 a, vec3 d, bool& head) {   // the shot a -> a+d against his head and his body, a fraction or 2
        if (f.fade > .5f) { head = false; return 2; } const SolPose& P = shapeOf(f, time); vec3 o = delta(f.pos, a), e = o + turn(P.eye, f.yaw), bk = turn(P.look, f.yaw) * -1.0f; float best = 2; head = false; auto ball = [&](vec3 c, float r) { float A_ = dot(d, d), B = dot(c, d), C = dot(c, c) - r * r, D = B * B - A_ * C; if (D < 0 || A_ < 1e-9f) return 2.0f; float t = (B - sqrtf(D)) / A_; return t >= 0 && t <= 1 ? t : 2.0f; };
        float h = ball(e + bk * .09f + V(0, .03f, 0), .185f); vec3 top = e + V(0, -.30f, 0) + bk * .10f, bot = f.stance > 1.4f ? e + bk * 1.35f + V(0, -.12f, 0) : o + V(0, .28f, 0); for (int i = 0; i <= 5; i++) best = tmin(best, ball(mix(top, bot, i / 5.0f), i < 3 ? .30f : .25f)); if (h <= best + .002f && h <= 1) { head = true; return h; } return best; }
    void noise(vec3 p, float r) { for (auto& f : A().foes) if (!f.dead && !f.alert && len(delta(f.pos, p)) < r) { f.alert = true; f.last = p; f.lost = 0; f.state = ST_IDLE; f.t = .25f + rnd01(f.r) * .7f; } }
    void puff(vec3 p, vec3 v, float life, float r0, float r1, vec3 col, float al, float grav) { if (puffs.size() < 500) puffs.push_back({ p, v, 0, life, r0, r1, col, al, grav }); }
    void hurtFoe(Foe& f, float dmg, vec3 dir) {
        if (f.dead) return; f.hp -= dmg; vec3 c = f.pos + V(0, f.stance > 1.4f ? .3f : 1.1f, 0); for (int i = 0; i < 7; i++) puff(c, dir * rnd(.5f, 2.5f) + V(rnd(-1, 1), rnd(0, 1.6f), rnd(-1, 1)), .45f, .05f, .02f, V(.20f, .015f, .01f), .95f, 7); snd(S_FLESH, c, .8f, 8);
        if (!f.alert) { f.alert = true; f.last = me.pos; f.t = .3f; f.state = ST_IDLE; } if (f.hp > 0) return;
        f.dead = true; f.fade = 0; f.dieT = 0; f.dieAnim = stanceOf(f); f.moving = false; f.kick = 0; kills++; vec3 p = f.pos + turn(V(.55f, 0, -.35f), f.yaw); A().w.collide(p, .3f); p.y = A().w.floorAt(p + V(0, .4f, 0)); f.gunAt = canon(p); f.gunYaw = rnd(0, 6); fillPockets(f); }   // he drops what he was holding, but it belongs to him
    void hurtMe(float dmg) { if (me.dead) return; dmg *= 1 - armor(); me.hp -= dmg; me.hurt = tmin(1.0f, tmax(me.hurt * .6f, 0.0f) + .42f + dmg * .016f); tookDmg += dmg; ui(S_FLESH, .5f, .8f); if (me.hp <= 0) { me.hp = 0; me.dead = true; closeBag(); me.deadT = 0; me.zoom = false; ui(S_DEATH, .7f); } }

    void foeShoot(Foe& f) {
        const SolPose& P = SOL_POSE[poseOf(f, time)]; f.kick = 1; vec3 m = f.pos + turn(P.muzzle, f.yaw), aim = eye() - V(0, .35f, 0), d = delta(aim, m); float L = len(d); float sp = (f.kind ? .016f : .068f) * (1 + .11f * len(V(me.vel.x, 0, me.vel.z))); vec3 x = norm(cross(V(0, 1, 0), d)), y = cross(norm(d), x); vec3 dir = norm(norm(d) + x * (rndGauss() * sp) + y * (rndGauss() * sp));
        flashes.push_back({ m, 0, f.kind ? 1.0f : .75f, V(1.5f, 1.04f, .62f) }); snd(f.kind ? S_RIFLE : S_PISTOL, m, f.kind ? 1.0f : .55f, 34, f.kind ? 1.0f : 1.45f); shotsAt++;
        vec3 a = f.pos + V(0, P.eye.y - .1f, 0); vec3 ray = dir * 170; float t = A().w.trace(a, ray, false, 0); vec3 end = m + ray * tmin(t, 1.0f);   // measured from behind the gun, so a barrel poking through a wall doesn't shoot through it
        vec3 o = delta(me.pos, a); float h = me.crouch ? 1.2f : 1.8f; float A_ = ray.x * ray.x + ray.z * ray.z, B = o.x * ray.x + o.z * ray.z, C = o.x * o.x + o.z * o.z - .32f * .32f, D = B * B - A_ * C; bool hit = false; if (D > 0 && A_ > 1e-6f) { float th = (B - sqrtf(D)) / A_, yy = ray.y * th; if (th > 0 && th < t && yy > o.y && yy < o.y + h) { hit = true; end = m + ray * th; } }
        tracers.push_back({ m, end, 0, .09f, V(1.0f, .62f, .28f), .025f }); if (hit) { hitsOn++; hurtMe(f.kind ? 22.0f : 5.0f); } else { float tc = clampf(dot(delta(eye(), m), dir) / 170, 0, tmin(t, 1.0f)); vec3 c = m + ray * tc; if (len(delta(c, eye())) < 2.5f) snd(S_WHIZ, c, .5f, 5); if (t <= 1) impact(end, dir); } (void)L; }
    void impact(vec3 p, vec3 dir) { for (int i = 0; i < 4; i++) puff(p - dir * .05f, dir * rnd(-1.6f, -.3f) + V(rnd(-.8f, .8f), rnd(0, 1.2f), rnd(-.8f, .8f)), rnd(.25f, .6f), .04f, .22f, A().dark() ? V(.10f, .10f, .095f) : V(.24f, .23f, .21f), .55f, 1.5f); }

    // ---- the masked man. He stands and lets you shoot, throws a grenade meanwhile, then phases to the left or the right and closer. Once he's close he is suddenly behind you, and the knife kills whoever is still there when it comes down
    void smoke(vec3 p) { for (int i = 0; i < 9; i++) puff(p + V(rnd(-.3f, .3f), rnd(.1f, 1.7f), rnd(-.3f, .3f)), V(rnd(-.8f, .8f), rnd(0, .7f), rnd(-.8f, .8f)), rnd(.3f, .7f), .18f, .55f, V(.030f, .028f, .027f), .75f, -.3f); }
    bool canStand(vec3 a, vec3& b) {   // from a straight to b, with room for him there. b comes back on the ground
        const World& w = A().w; vec3 up = V(0, .9f, 0), d = delta(b, a); d.y = 0; b = canon(b); b.y = A().dark() ? 0 : w.height(b.x, b.z); if (A().dark() && (!A().isOpen((int)b.x, (int)b.z) || A().flow[((int)b.z - G0) * GN + (int)b.x - G0] == 0xffff)) return false; vec3 e = delta(b, a); if (w.trace(a + up, e, false, 0) <= 1) return false; vec3 q = b; w.collide(q, .34f); vec3 m = delta(q, b); m.y = 0; return len(m) < .3f; }
    void phaseTo(Foe& f, vec3 to) { f.mode = MM_PHASE; f.mt = 0; f.thrown = 0; f.from = f.pos; f.dest = canon(to); snd(S_DASH, f.pos, 1.1f, 14, rnd(.8f, .95f)); smoke(f.pos); }
    void phaseCloser(Foe& f, float L) {
        const bool in = A().dark(); f.side = -f.side; vec3 goal = f.sees ? me.pos : f.last, d = delta(goal, f.pos); d.y = 0; float l = len(d); vec3 n = l > .1f ? d * (1 / l) : dirFrom(f.yaw, 0), s = V(-n.z, 0, n.x) * (float)f.side, to; float close = f.sees ? clampf(l - 5.5f, 0, in ? 3.5f : 4.5f + tmax(0.0f, L - 30) * .15f) : tmin(l, 4.5f);
        for (int k = 0; k < 10; k++) { float side = (in ? 3.2f : 4.4f) * (k < 8 ? 1 - (k & 3) * .24f : 0), fw = close * (k < 8 ? 1 : 1.3f - (k - 8) * .7f); if (k == 4) { f.side = -f.side; s = s * -1.0f; } to = f.pos + s * side + n * fw; if (canStand(f.pos, to)) { phaseTo(f, to); return; } }
        if (in) { vec3 p = f.pos, nx; for (int k = 0; k < 5 && step(A(), p, nx); k++) p = nx; if (len(delta(p, f.pos)) > .5f) { phaseTo(f, p); return; } } f.mt = f.stay - .5f; }   // nowhere to go right now
    void throwAt(Foe& f) {
        vec3 h = f.pos + turn(shapeOf(f, time).muzzle, f.yaw), d = delta(me.pos + V(rnd(-1, 1), .1f, rnd(-1, 1)), h); float L = len(V(d.x, 0, d.z)), T = clampf(L / 16, .6f, A().dark() ? 1.0f : 1.6f); shots.push_back({ h, V(d.x / T, d.y / T + 5.5f * T, d.z / T), 0, 0, true }); snd(S_THROW, h, .9f, 12, .8f); }
    void updateMasked(Foe& f, float L, float dt) {
        const World& w = A().w; const vec3 to = delta(me.pos, f.pos); f.mt += dt; f.kick = 0; f.moving = false; f.blind = f.sees ? 0 : f.blind + dt; if (!me.dead && f.blind < 10) f.last = me.pos; auto face = [&](float rate) { f.yaw = wrapAngle(f.yaw + clampf(wrapAngle(yawOf(f.sees ? to : delta(f.last, f.pos)) - f.yaw), -dt * rate, dt * rate)); };
        if (f.mode == MM_STAND) {
            f.fade = approach(f.fade, 0, dt * 9); face(9); if (me.dead) { f.thrown = 0; return; } const float W0 = .30f, W1 = .80f;   // his arm goes up, it lets go
            if (!f.thrown && f.mt >= W0 && f.mt < W0 + .2f && f.sees && L > 6.5f && L < 45) f.thrown = 1; if (f.thrown == 1 && f.mt >= W1) { throwAt(f); f.thrown = 2; } if (f.thrown == 2 && f.mt > W1 + .4f) f.thrown = 3;
            if (f.mt < f.stay) return; f.stay = 1.6f + rnd01(f.r) * .4f; if (f.sees && L < NEAR_ENOUGH && fabsf(to.y) < 2.5f) { f.mode = MM_GONE; f.mt = 0; f.thrown = 0; snd(S_DASH, f.pos, 1.2f, 14, .65f); smoke(f.pos); } else phaseCloser(f, L); }
        else if (f.mode == MM_PHASE) {
            float k = clampf(f.mt / PHASE_T, 0, 1), e = k * k * (3 - 2 * k); vec3 d = delta(f.dest, f.from); f.pos = canon(f.from + d * e); f.pos.y = w.floorAt(V(f.pos.x, lerpf(f.from.y, f.dest.y, e) + .8f, f.pos.z)); f.fade = clampf(sinf(k * PI) * 1.6f, 0, .92f); if (k > .15f && k < .85f) f.fade = tmax(f.fade, .6f); if (k >= 1) { w.collide(f.pos, .34f); f.pos = canon(f.pos); f.pos.y = w.floorAt(f.pos + V(0, .8f, 0)); f.mode = MM_STAND; f.mt = 0; smoke(f.pos); } }
        else if (f.mode == MM_GONE) {
            f.fade = clampf(f.mt / .12f, 0, 1); if (f.mt < GONE_T) return; vec3 p; bool ok = false; for (int k = 0; k < 9 && !ok && !me.dead; k++) { static const float AN[9] = { 0, .35f, -.35f, .8f, -.8f, 1.3f, -1.3f, .2f, -.2f }; p = me.pos - dirFrom(me.yaw + AN[k], 0) * (k < 7 ? 1.5f : .9f); ok = canStand(me.pos, p); }
            f.mt = 0; if (!ok) { f.mode = MM_STAND; return; } f.pos = p; f.pos.y = w.floorAt(p + V(0, .8f, 0)); f.yaw = yawOf(delta(me.pos, f.pos)); f.mode = MM_BEHIND; f.fade = .9f; smoke(f.pos); snd(S_DASH, f.pos, 1.3f, 10, 1.35f); snd(S_WIRE, f.pos, .5f, 6, .7f); }   // you can hear him arrive: turn around or run
        else if (f.mode == MM_BEHIND) {
            f.fade = approach(f.fade, 0, dt * 6); face(12); if (me.dead) { f.mode = MM_STAND; f.mt = 0; return; } if (L > 1.1f) { vec3 d = V(to.x, 0, to.z); f.pos = f.pos + d * (6.2f * dt / tmax(.01f, len(d))); w.collide(f.pos, .34f); f.pos = canon(f.pos); f.pos.y = w.floorAt(f.pos + V(0, .4f, 0)); }
            if (f.mt < KNIFE_T) return; f.mode = MM_STABBED; f.mt = 0; snd(S_THROW, f.pos, 1.2f, 8, 1.1f); vec3 e = f.pos + V(0, 1.2f, 0); if (L < STAB_R && fabsf(to.y) < 1.4f && w.trace(e, delta(me.pos + V(0, 1.0f, 0), e), false, 0) > 1) { me.hp = 0; hurtMe(60); } }
        else { f.fade = 0; if (f.mt < .65f) return; vec3 n = norm(V(-to.x, 0, -to.z) + V(.001f, 0, 0)), p; f.mode = MM_STAND; f.mt = 0; for (int k = 0; k < 7; k++) { static const float AN[7] = { .5f, -.5f, 1, -1, 0, 1.5f, -1.5f }; p = f.pos + turn(n, AN[k]) * (A().dark() ? 5.0f : 9.0f) ; if (canStand(f.pos, p)) { phaseTo(f, p); return; } } } }   // missed: he gets away from you and starts over

    void updateFoes(float dt) {
        Area& a = A(); const World& w = a.w; if (a.dark()) { flowT -= dt; if (flowT <= 0) { flowT = .25f; findWay(a, me.pos); } }
        for (size_t fi = 0; fi < a.foes.size(); fi++) {
            Foe& f = a.foes[fi]; if (f.dead) { f.dieT += dt; continue; } f.kick = tmax(0.0f, f.kick - dt * 7); vec3 to = delta(me.pos, f.pos); float L = len(to); if (!f.alert && L > 110) continue;
            f.look -= dt; if (f.look <= 0) {   // does he see you?
                f.look = .12f + rnd01(f.r) * .10f; float eh = f.stance > 1.4f ? .42f : f.stance > .5f ? 1.1f : 1.62f; vec3 e = f.pos + V(0, eh, 0), d = delta(eye(), e); float far_ = seeFar(); bool front = dot(norm(d), dirFrom(f.yaw, 0)) > .25f; f.sees = !me.dead && L < far_ && (f.alert || front || L < 2.5f) && w.sees(e, eye() - V(0, .12f, 0));
                if (f.sees) { f.last = me.pos; f.lost = 0; if (!f.alert) { f.notice += .22f * (L < 15 ? 3.0f : L < 35 ? 1.4f : .7f) * (me.crouch ? .5f : 1.0f); if (f.notice > .55f) { f.alert = true; f.state = ST_IDLE; f.t = .35f; for (auto& o : a.foes) if (!o.dead && !o.alert && len(delta(o.pos, f.pos)) < 18) { o.alert = true; o.last = me.pos; o.state = ST_IDLE; o.t = .5f + rnd01(o.r) * .8f; } } } } else if (!f.alert) f.notice = tmax(0.0f, f.notice - .03f); }
            if (f.alert && !f.sees) { f.lost += dt; if (f.lost > (a.dark() ? 25.0f : 14.0f) || me.dead) { f.alert = false; f.notice = 0; f.state = ST_IDLE; f.want = 0; f.t = 1; } }
            if (f.kind == 2) { if (f.alert || f.mode) { updateMasked(f, L, dt); continue; } f.mt = 0; f.stay = 1.0f; f.thrown = 0; f.fade = 0; f.goal = f.pos; }   // until then he only stands there
            f.t -= dt; f.moving = false; float wantYaw = f.yaw; vec3 go = V(0, 0, 0); float speed = 0;
            auto head = [&](vec3 g, float sp) { vec3 d = delta(g, f.pos); d.y = 0; float l = len(d); if (l < .25f) return true; go = d * (1 / l); speed = sp; return false; };
            if (f.state == ST_IDLE) { f.want = 0;
                if (!f.alert) { bool there = head(f.goal, 1.9f); if (there && f.t <= 0) { f.t = 2.5f + rnd01(f.r) * 5; float an = rnd01(f.r) * 2 * PI, d = rnd01(f.r) * (a.dark() ? 3.0f : 6.0f); vec3 g = f.post + dirFrom(an, 0) * d; if (!a.dark() || a.isOpen((int)g.x, (int)g.z)) f.goal = canon(g); f.yaw += (rnd01(f.r) - .5f) * 1.2f; wantYaw = f.yaw; } if (there) f.stuck = 0; }
                else if (f.t <= 0) { f.state = f.sees ? ST_SHOOT : ST_MOVE; f.goal = f.sees ? f.pos : f.last; f.t = f.sees ? .4f : 3; f.left = 3 + (int)(rnd32(f.r) % 4); } else wantYaw = yawOf(delta(f.last, f.pos)); }
            else if (f.state == ST_MOVE) { f.want = 0; bool there = false; vec3 g = f.goal, nx;
                if (a.dark() && !f.sees) there = step(a, f.pos, nx) ? head(nx, 4.8f) && false : true; else there = head(g, 5.4f);
                if ((f.sees && f.t <= 0) || (there && f.sees)) { f.state = ST_SHOOT; float q = rnd01(f.r); f.want = L < 7 ? 0 : a.dark() ? (q < .15f && L > 12 ? 2 : q < .50f ? 1 : 0) : L > 20 ? (q < .38f ? 2 : q < .75f ? 1 : 0) : (q < .45f ? 1 : 0); f.t = .45f + rnd01(f.r) * .35f + (f.kind ? .5f : 0) + (f.want == 2 ? .35f : 0); f.left = f.kind ? 1 : 3 + (int)(rnd32(f.r) % 4); f.stuck = 0; f.shot = 1 + (float)(rnd32(f.r) % 3); }
                else if (there || (f.t <= -4 && !f.sees)) { f.state = ST_IDLE; f.t = 1.5f; f.stuck = 0; } }
            else { wantYaw = yawOf(to);   // standing (or lying) his ground
                if (!f.sees && f.t < -.5f) { if (f.want > 0) { f.want--; f.t = .3f; } else { f.state = ST_MOVE; f.goal = f.last; f.t = .4f; } }
                else if (f.t <= 0 && f.sees && fabsf(f.stance - f.want) < .05f && fabsf(wrapAngle(wantYaw - f.yaw)) < .2f) { f.yaw = wantYaw; foeShoot(f); if (--f.left > 0) f.t = .10f; else if ((f.shot -= 1) > 0) { f.left = f.kind ? 1 : 3 + (int)(rnd32(f.r) % 4); f.t = (f.kind ? 1.5f : .65f) + rnd01(f.r) * .5f; } else {   // enough from here: somewhere else, a little closer
                        f.state = ST_MOVE; f.want = 0; f.t = .7f + rnd01(f.r) * .8f; vec3 d = norm(V(to.x, 0, to.z)), s = V(-d.z, 0, d.x) * (rnd01(f.r) < .5f ? -1.0f : 1.0f); for (int k = 0; k < 4; k++) { vec3 g = f.pos + s * (3 + rnd01(f.r) * 5) + d * ((L > 14 ? 3.5f : -1.0f) * rnd01(f.r)); vec3 mid = f.pos + V(0, .6f, 0); f.goal = canon(g); if (w.trace(mid, delta(V(g.x, mid.y, g.z), mid), false, 0) > 1) break; s = s * -1.0f; } } } }
            f.stance = approach(f.stance, (float)f.want, dt * 4.0f);
            if (speed > 0 && f.stance < .3f) { f.moving = true; wantYaw = yawOf(go); vec3 was = f.pos; f.pos = f.pos + go * (speed * dt); for (size_t k = 0; k < a.foes.size(); k++) if (k != fi && !a.foes[k].dead) { vec3 d = delta(f.pos, a.foes[k].pos); d.y = 0; float l = len(d); if (l < .8f && l > .01f) f.pos = f.pos + d * ((.8f - l) * .5f / l); } w.collide(f.pos, .34f); f.pos = canon(f.pos);
                float moved = len(delta(V(f.pos.x, 0, f.pos.z), V(was.x, 0, was.z))); f.phase += moved / 3.1f; f.phase -= floorf(f.phase); f.stepT += moved; if (f.stepT > 1.55f) { f.stepT = 0; snd(S_STEP0 + (int)(rnd32(f.r) % 3), f.pos, .35f, 6, .9f); }
                if (moved < speed * dt * .35f) { f.stuck += dt; if (f.stuck > .6f) { f.stuck = 0; float an = rnd01(f.r) * 2 * PI; f.goal = canon(f.pos + dirFrom(an, 0) * 3); if (!f.alert) f.t = 3; } } else f.stuck = tmax(0.0f, f.stuck - dt); }
            f.yaw += clampf(wrapAngle(wantYaw - f.yaw), -dt * 7, dt * 7); f.yaw = wrapAngle(f.yaw); f.pos.y = w.floorAt(f.pos + V(0, .3f, 0)); } }

    // ------------------------------------------------------------------ you
    void explode(vec3 p, float dmg, float r, bool theirs = false) {   // theirs: only you get hurt
        flashes.push_back({ p + V(0, .4f, 0), 0, 2.6f, V(1.5f, .95f, .5f) }); snd(S_BOOM, p, 1.3f, 40); if (!theirs) noise(p, 70); for (int i = 0; i < 16; i++) puff(p, V(rnd(-5, 5), rnd(0, 6), rnd(-5, 5)), rnd(.15f, .4f), .5f, 1.3f, V(1.5f, .75f, .25f), 0, 0); for (int i = 0; i < 22; i++) puff(p + V(0, .3f, 0), V(rnd(-3, 3), rnd(.3f, 3), rnd(-3, 3)), rnd(.7f, 1.8f), .5f, 1.9f, V(.075f, .07f, .065f), .6f, -.6f);
        auto blast = [&](vec3 c) { vec3 d = delta(c, p); float l = len(d); if (l > r || A().w.trace(p + V(0, .2f, 0), delta(c, p + V(0, .2f, 0)), false, 0) < .97f) return 0.0f; return dmg * (1 - .75f * l / r); };
        if (!theirs) for (auto& f : A().foes) if (!f.dead && f.fade < .5f) { float q = blast(f.pos + V(0, f.stance > 1.4f ? .3f : 1.0f, 0)); if (q > 0) hurtFoe(f, q, norm(delta(f.pos, p) + V(0, .5f, 0))); } for (auto& d : drones) if (len(delta(d.pos, p)) < r) d.life = 1000; float q = blast(me.pos + V(0, 1, 0)); if (q > 0) { hurtMe(q * .45f); me.vel += norm(delta(me.pos + V(0, 1, 0), p)) * 6; } }
    void shootOne(vec3 dir, float dmg, bool through) {   // from the eye; the tracer starts at the gun
        vec3 e = eye(), ray = dir * 220; float t = A().w.trace(e, ray, false, 0), end = tmin(t, 1.0f); vec3 up = cross(right, dir), m = e + dir * 2 + right * .29f - up * .31f;
        for (auto& d : drones) { vec3 o = delta(d.pos, e); float q = dot(o, dir); if (q > 0 && q < 220 * end && len(o - dir * q) < .42f) { bool man = false, h; if (!through) for (auto& f : A().foes) man |= !f.dead && hitFoe(f, e, ray, h) * 220 < q; if (man) continue; d.life = 1000; if (!through) { end = q / 220; t = 2; } } }
        for (int k = 0; k < 8; k++) { Foe* best = 0; float bt = end; bool hd = false, h; for (auto& f : A().foes) if (!f.dead) { float q = hitFoe(f, e, ray, h); if (q < bt) { bt = q; best = &f; hd = h; } } if (!best) break; hurtFoe(*best, dmg * (hd ? 3 : 1), dir); if (!through) { end = bt; t = 2; break; } }
        vec3 hit = e + ray * end; if (t <= 1) { impact(hit, dir); snd(A().dark() ? S_STONE : S_THUD, hit, .5f, 10); } tracers.push_back({ m, hit, 0, through ? .45f : .07f, through ? V(.35f, .65f, 1.3f) : V(1.0f, .75f, .40f), through ? .05f : .012f }); }
    void fire() {
        const WpnDef& d = WPN[me.w]; vec3 dir = dirFrom(me.yaw, me.pitch), up = cross(right, dir), m = eye() + dir * .9f + right * .17f - up * .15f; me.cool = d.gap; me.clip = 1; me.animT = 0; me.kick = 1;
        if (me.w == W_KNIFE) { ui(S_THROW, .4f, 1.2f); vec3 ray = dir * 2.1f; float t = tmin(1.0f, A().w.trace(eye(), ray, false, 0)); Foe* best = 0; bool h; for (auto& f : A().foes) if (!f.dead) for (int k = -1; k <= 1; k++) { float q = hitFoe(f, eye(), (dir + right * (k * .16f)) * 2.1f, h); if (q < t + .1f && q <= 1) best = &f; } if (best) hurtFoe(*best, best->alert ? d.dmg : 200, dir); else if (t < 1) { snd(S_STONE, eye() + ray * t, .4f, 5); impact(eye() + ray * t, dir); } return; }
        mag()--; me.recoil += me.w >= W_RIFLE ? .055f : me.w == W_REVOLVER ? .045f : me.w == W_SMG ? .010f : .018f; noise(me.pos, A().dark() ? 18.0f : 65.0f); flashes.push_back({ m, 0, me.w == W_SMG || me.w == W_PISTOL ? .8f : 1.1f, me.w == W_RAIL ? V(.6f, .95f, 1.7f) : V(1.5f, 1.04f, .62f) });
        if (me.w == W_LAUNCHER) { ui(S_POP, .9f, .5f); shots.push_back({ m, dir * 27 + V(0, 2.5f, 0), 0, 0, false }); return; } if (me.w == W_ROCKET) { ui(S_BOOM, .5f, 1.7f); shots.push_back({ m, dir * 46, 0, 1, false }); return; } if (me.w == W_RAIL) { ui(S_ZAP, .9f); shootOne(dir, d.dmg, true); return; }
        ui(sniper(me.w) ? S_RIFLE : S_PISTOL, sniper(me.w) ? .85f : me.w == W_SMG ? .40f : .6f, me.w == W_PISTOL ? 1.25f : me.w == W_SMG ? 1.5f : 1.0f); if (sniper(me.w) && mag()) if (au) au->add(S_BOLT, .35f, .45f, 1, 1, .3f); float s = d.spread * (1 + .12f * len(V(me.vel.x, 0, me.vel.z))) * (sniper(me.w) && !me.zoom ? 14.0f : 1.0f); shootOne(norm(dir + right * (rndGauss() * s) + up * (rndGauss() * s)), d.dmg, false); }
    void updateShots(float dt) {
        for (size_t i = 0; i < shots.size();) { Shot& s = shots[i]; s.t += dt; if (s.kind == 0) s.vel.y -= 11 * dt; else if (fmodf(s.t, .03f) < dt) puff(s.pos, V(rnd(-.3f, .3f), rnd(0, .5f), rnd(-.3f, .3f)), .8f, .12f, .5f, V(.20f, .20f, .19f), .4f, 0); vec3 d = s.vel * dt; float t = A().w.trace(s.pos, d, false, 0); bool h, boom = s.t > (s.kind ? 5.0f : 2.2f); if (!s.foe) for (auto& f : A().foes) if (!f.dead && hitFoe(f, s.pos - d * .3f, d * 1.6f, h) <= 1) boom = true; for (auto& q : drones) if (len(delta(q.pos, s.pos + d * .5f)) < .7f + len(d) * .5f) boom = true;
            if (t <= 1 && !boom) { if (s.kind) { s.pos = s.pos + d * (t * .95f); boom = true; } else {   // the grenade bounces
                    vec3 n = V(0, 1, 0), p = s.pos + d * t; if (p.y > A().w.floorAt(p + V(0, .3f, 0)) + .12f) { n = fabsf(d.x) > fabsf(d.z) ? V(d.x > 0 ? -1.0f : 1.0f, 0, 0) : V(0, 0, d.z > 0 ? -1.0f : 1.0f); } else n = A().dark() ? n : A().w.normal(p.x, p.z); float vn = dot(s.vel, n); if (vn < 0) s.vel = (s.vel - n * (vn * 1.45f)) * .72f; s.pos = s.pos + d * (t * .9f) + n * .03f; if (len(s.vel) > 2) snd(S_THUD, s.pos, .4f, 8, 1.5f); } } else s.pos = s.pos + d;
            s.pos = canon(s.pos); if (boom) { vec3 p = s.pos; int k = s.kind; bool his = s.foe; shots.erase(shots.begin() + i); if (his) explode(p, 90, 5, true); else explode(p, WPN[k ? W_ROCKET : W_LAUNCHER].dmg, k ? 6.5f : 6.0f); } else i++; } }
    // ---- multiplayer64's drones: they circle over the fog, and one that sees you under it dives at you
    void droneBeep(const Drone& d) { float hd = len(delta(d.pos, eye())); if (hd > 45 || !au) return; float g = 1 - hd / 45, v = .5f * g * g; snd(S_UI, d.pos, 1.3f * g, 8, 3.6f); au->add(S_UI, v, v, 1, 4.4f, .13f + hd / 343); }
    void updateDrones(float dt) {
        if (A().dark()) return; const World& w = A().w; const int most = sky_().drones; if ((int)drones.size() >= most) nextDrone = tmin(nextDrone, rnd(5, 10)); else if ((nextDrone -= dt * tmax(1.0f, most * .5f)) <= 0) {
            nextDrone = rnd(5, 10); Drone d = {}; float an = rnd(0, 2 * PI), r = rnd(45, tmin(110.0f, WORLD * .45f)); d.pos = canon(me.pos + dirFrom(an, 0) * r); vec3 in = norm(delta(V(me.pos.x, 0, me.pos.z), V(d.pos.x, 0, d.pos.z)) + V(rnd(-15, 15), 0, rnd(-15, 15))); d.pos.y = w.height(d.pos.x, d.pos.z) + 86; d.vel = V(in.x * 9, -12, in.z * 9); drones.push_back(d); }
        for (size_t i = 0; i < drones.size();) {
            Drone& d = drones[i]; bool hit = d.life >= 1000, gone = false; d.t += dt; if (!hit) d.life += dt; const vec3 chest = me.pos + V(0, 1, 0);
            if (d.mode == 2 && !me.dead) { vec3 want = norm(delta(chest + me.vel * .2f, d.pos)) * 25; d.vel += (want - d.vel) * tmin(1.0f, 3.2f * dt); } else if (d.mode == 1) d.vel = d.vel * expf(-4 * dt);
            else if (d.mode == 0) { float h = sqrtf(d.vel.x * d.vel.x + d.vel.z * d.vel.z), k = h < 1 ? 0 : 9 / h; if (k == 0) { d.vel.x = 9; d.vel.z = 0; } else { d.vel.x *= k; d.vel.z *= k; } d.vel.y = clampf((w.height(d.pos.x, d.pos.z) + 16 - d.pos.y) * 1.5f, -14, 9); }
            vec3 go = d.vel * dt; bool wall = d.mode == 2 && w.trace(d.pos, go, false, 0) <= 1; d.pos = canon(d.pos + go); d.spin += dt * (d.mode == 2 ? 90.0f : 60.0f);
            if ((d.buzz -= dt) <= 0) { const float rate = d.mode == 2 ? 1.6f : d.mode == 1 ? 1.35f : 1.15f, reach = d.mode ? 70.0f : 55.0f, L = len(delta(d.pos, eye())); d.buzz = .26f / rate * .78f; if (L < reach) { float f = 1 - L / reach; snd(S_BUZZ, d.pos, (d.mode ? 1.6f : 1.1f) * f * f * .8f, 12, rate); } }
            if (me.dead && d.mode) { d.mode = 0; d.t = 0; }
            if (d.mode == 0) { if (d.life > 110) gone = true; else if (!me.dead && fmodf(d.t, .25f) < dt) { vec3 r = delta(eye() - V(0, .3f, 0), d.pos); if (r.y < -1.5f && sqrtf(r.x * r.x + r.z * r.z) < -r.y * .8f + 3 && len(r) < 45 && w.sees(d.pos, d.pos + r)) { d.mode = 1; d.t = 0; droneBeep(d); } } }
            else if (d.mode == 1) { if (d.t > .75f) { d.mode = 2; d.t = 0; } } else if (wall || d.t > 7 || len(delta(chest, d.pos)) < 1.4f) hit = true;
            if (hit) { vec3 p = d.pos; bool shot = d.life >= 1000; drones.erase(drones.begin() + i); if (shot) explode(p, 60, 3); else explode(p, 210, DRONE_R); } else if (gone) drones.erase(drones.begin() + i); else i++; } }

    void age(float dt) {   // smoke, sparks and flashes
        for (size_t i = 0; i < tracers.size();) { tracers[i].t += dt; if (tracers[i].t > tracers[i].life) { tracers[i] = tracers.back(); tracers.pop_back(); } else i++; } for (size_t i = 0; i < flashes.size();) { flashes[i].t += dt; if (flashes[i].t > .7f) { flashes[i] = flashes.back(); flashes.pop_back(); } else i++; }
        for (size_t i = 0; i < puffs.size();) { Puff& p = puffs[i]; p.t += dt; p.vel.y -= p.grav * dt; p.vel = p.vel * expf(-dt * 1.5f); p.pos = p.pos + p.vel * dt; if (p.t > p.life) { p = puffs.back(); puffs.pop_back(); } else i++; } }
    static vec3 falling(const ThemeD& t, float down) { return dirFrom(t.windTo, 0) * (3.16f * t.wind) - V(0, down, 0); }   // what the wind makes of something that falls
    void rocks(const ThemeD& t, float dt) {   // rock hail: it hurts under the open sky, unless you wear the suit for it
        const vec3 fall = falling(t, 22), up = fall * (-26 / len(fall)); const World& w = A().w; hailFx += dt * tmin(70.0f, 26 * t.hail);
        while (hailFx > 1) { hailFx -= 1; vec3 p = me.pos + dirFrom(rnd(0, 2 * PI), 0) * (sqrtf(rnd()) * 15); p.y = tmax(p.y, w.height(p.x, p.z)) + 1; vec3 a = p + up, d = up * -1.4f; float k = w.trace(a, d, false, 0); if (k > 1) continue; vec3 h = canon(a + d * k); for (int i = 0; i < 2; i++) puff(h + V(0, .05f, 0), V(rnd(-1.2f, 1.2f), rnd(.6f, 2.0f), rnd(-1.2f, 1.2f)), rnd(.2f, .5f), .03f, .16f, V(.22f, .21f, .19f), .5f, 4); if (rnd() < .45f) snd(rnd() < .6f ? S_STONE : S_THUD, h, rnd(.15f, .4f), 5, rnd(.7f, 1.4f)); }
        if (!au || me.dead || (hailT -= dt * t.hail) > 0) return; hailT = rnd(.6f, 1.6f); if (w.trace(eye(), up, false, 0) <= 1) return; if (me.gear[EQ_BODY].id == I_HAILSUIT) { ui(S_THUD, .35f, rnd(1.1f, 1.5f)); return; } ui(S_STONE, .35f, rnd(.7f, .9f)); hurtMe(rnd(4, 7)); }
    void weather(float dt) {
        zap = statik = 0; sky = tmax(0.0f, sky - dt * 1.7f); if (A().dark()) return; const ThemeD& t = sky_(); if (t.hail > 0) rocks(t, dt); if (t.thunder && (thunder -= dt) < 0) { thunder = rnd(14, 38); sky = 1; ui(S_THUNDER, .5f, rnd(.8f, 1.1f)); }
        if (t.strikes > 0) nextStrike = tmin(nextStrike, 10 / t.strikes); if (t.strikes > 0 && (nextStrike -= dt) < 0) { nextStrike = rnd(4, 10) / t.strikes; vec3 p = V(rnd() * WORLD, 0, rnd() * WORLD); if (rnd() < .65f) p = me.pos + dirFrom(rnd(0, 2 * PI), 0) * rnd(0, 18); p = canon(p); p.y = A().w.height(p.x, p.z); strikes.push_back({ p, -STRIKE_WARN, rnd32(g_rng) | 1 }); }   // most of them come down near you
        for (size_t i = 0; i < strikes.size();) { Strike& s = strikes[i]; float was = s.t; s.t += dt;
            if (s.t < 0) { vec3 q = delta(me.pos, s.pos); float hd = sqrtf(q.x * q.x + q.z * q.z), pr = clampf(1 + s.t / STRIKE_WARN, 0, 1); if (!me.dead) { if (hd < STRIKE_R) statik = tmax(statik, clampf(1 + s.t / STRIKE_WARN * .6f, .3f, 1)); if (fabsf(q.y) < 30) { float nr = 1 - clampf(hd / (STRIKE_R * 2.2f), 0, 1); nr = nr * nr * (3 - 2 * nr); zap = tmax(zap, powf(pr, 2.2f) * nr); } }   // the picture washes out and fizzes the closer it is, exactly like in multiplayer64
                if (hd < STRIKE_R && (crackT -= dt) < 0) { crackT = rnd(.05f, .16f) * (1 - pr * .5f); ui(S_CRACKLE, .25f + .35f * pr, rnd(.8f, 1.3f)); } if (rnd() < dt * 14) { vec3 p = s.pos + dirFrom(rnd(0, 2 * PI), 0) * (sqrtf(rnd()) * STRIKE_R); p.y = A().w.height(p.x, p.z) + .05f; for (int k = 0; k < 3; k++) puff(p, V(rnd(-.4f, .4f), rnd(1, 3), rnd(-.4f, .4f)), rnd(.1f, .3f), .05f, .02f, V(.55f, .65f, 1.1f), 0, -1); snd(S_CRACKLE, p, .55f, 7, rnd(.8f, 1.3f)); } }   // the warning: sparks crawling over the ground
            else if (was < 0) { float L = len(delta(s.pos, eye())); sky = tmax(sky, clampf(1.3f - L / 260, .35f, 1.0f)); snd(S_ZAP, s.pos, 2, 30); snd(S_THUNDER, s.pos, 1.6f, 120, rnd(.9f, 1.1f)); for (int k = 0; k < 24; k++) puff(s.pos + V(0, .1f, 0), V(rnd(-6, 6), rnd(2, 9), rnd(-6, 6)), rnd(.3f, 1), .05f, .02f, V(.9f, .95f, 1.3f), 0, 9); noise(s.pos, 25);
                for (auto& f : A().foes) { vec3 q = delta(f.pos, s.pos); if (!f.dead && q.x * q.x + q.z * q.z < STRIKE_R * STRIKE_R) hurtFoe(f, 200, V(0, 0, 1)); } vec3 q = delta(me.pos, s.pos); if (q.x * q.x + q.z * q.z < STRIKE_R * STRIKE_R) hurtMe(70); }
            if (s.t > .5f) { strikes[i] = strikes.back(); strikes.pop_back(); } else i++; } }

    void update(float dt, const Input& in) {
        if (msgT > 0) msgT -= dt; if (runDoor(dt)) return;   // frozen
        time += dt; Area& a = A(); const World& w = a.w; right = V(cosf(me.yaw), 0, sinf(me.yaw)); me.hurt = tmax(0.0f, me.hurt - dt * 2.1f);
        me.sick = damp(me.sick, me.dead ? 1.0f : clampf((36 - me.hp) / 30, 0, 1), 3, dt); if (me.tv > 0) me.tv -= dt; else if (me.sick > .3f && (me.tvNext -= dt) < 0) { me.tv = rnd(.10f, .45f); me.tvNext = rnd(1.8f, 6.0f) * (1.4f - me.sick * .7f); ui(S_SNOW, .10f, rnd(.9f, 1.2f)); }
        age(dt); weather(dt); updateShots(dt); updateFoes(dt); updateDrones(dt);
        if (me.dead) { me.deadT += dt; me.low = tmin(1.55f, me.low + dt * 3.5f); if (me.deadT > 1.2f && (in.fireHit || in.use || in.jump)) leave(cur, viaDoor); return; }
        // walking
        if (in.crouch) me.crouch = true; else me.crouch = false; me.low = damp(me.low, me.crouch ? 1.0f : 0.0f, 14, dt); vec3 f = dirFrom(me.yaw, 0), wish = f * in.fwd + right * in.side; float l = len(wish); if (l > 1) wish = wish * (1 / l); float wire = a.dark() ? 0 : w.wireNear(me.pos), sp = RUN_SPEED * (me.crouch ? .45f : 1) * (me.zoom ? .5f : 1) * (1 - .75f * wire); wish = wish * sp;
        float k = me.grounded ? 11.0f : 1.6f; me.vel.x = damp(me.vel.x, wish.x, k, dt); me.vel.z = damp(me.vel.z, wish.z, k, dt); if (in.jump && me.grounded) { me.vel.y = 5.2f; me.grounded = false; } me.vel.y -= 9.81f * dt; int parts = 1 + (int)(len(me.vel) * dt / .2f); for (int i = 0; i < parts; i++) { me.pos = me.pos + me.vel * (dt / parts); w.collide(me.pos, .34f); }
        float fl = w.floorAt(me.pos + V(0, .3f, 0)); bool was = me.grounded; if (me.pos.y <= fl || (was && me.vel.y <= 0 && me.pos.y - fl < .45f)) { if (!was && me.vel.y < -5) snd(S_STEP0, me.pos, .8f, 6, .7f); me.pos.y = fl; me.vel.y = 0; me.grounded = true; } else me.grounded = false; if (a.dark() && me.pos.y > a.high - EYE - .2f) { me.pos.y = a.high - EYE - .2f; me.vel.y = tmin(me.vel.y, 0.0f); } me.pos = canon(me.pos);
        float hs = len(V(me.vel.x, 0, me.vel.z)); me.bobA = damp(me.bobA, me.grounded ? clampf(hs / 9, 0, 1) * .75f : 0, 9, dt); float b0 = me.bobT; me.bobT += dt * 2 * PI * lerpf(.95f, 1.35f, hs / 12) * (hs > .6f ? 1 : 0); if (me.grounded && hs > 1 && floorf(b0 / PI) != floorf(me.bobT / PI)) ui(S_STEP0 + (int)(rnd() * 2.99f), me.crouch ? .08f : .2f, rnd(.9f, 1.1f));
        // your gun
        me.cool -= dt; me.animT += dt; me.kick = tmax(0.0f, me.kick - dt * 7); float rk = me.recoil * (1 - expf(-dt * 18)); me.recoil -= rk; me.pitch = clampf(me.pitch + rk * .8f, -1.5f, 1.5f); me.draw = tmin(1.0f, me.draw + dt * 4.5f);
        if (in.pick >= 0 && in.pick < HANDS_N && me.gear[in.pick].id >= 0) me.next = in.pick; if (in.wheel) for (int k = 1; k < HANDS_N; k++) { int q = (me.next + (in.wheel > 0 ? HANDS_N - k : k)) % HANDS_N; if (me.gear[q].id >= 0) { me.next = q; break; } }
        if (me.cool < .1f && (me.next != me.hand || me.gear[me.hand].id != me.w)) { me.hand = me.next; me.w = me.gear[me.hand].id; me.draw = 0; me.clip = 0; me.reload = 0; me.zoom = false; me.cool = .22f; ui(S_MAGOUT, .25f, 1.3f); } else if (me.gear[me.hand].id != me.w) { me.w = -1; me.reload = 0; me.clip = 0; }   // it was taken away in the inventory
        if (me.w < 0) me.zoom = false; else {
            const WpnDef& d = WPN[me.w]; me.zoom = in.zoom && sniper(me.w) && !me.reload; if (me.reload > 0) { me.reload -= dt; if (me.reload <= 0) { me.reload = 0; me.clip = 0; mag() += me.bag.use(AMMO[me.w], d.mag - mag()); ui(S_MAGIN, .4f); } }
            else if (d.mag && me.cool <= 0 && !bagOpen && mag() < d.mag && (in.reload || !mag()) && spare() > 0) { me.reload = d.reload; me.clip = 2; me.animT = 0; ui(S_MAGOUT, .4f); }
            else if (me.cool <= 0 && (in.fireHit || (d.autoFire && in.fire))) { if (!d.mag || mag() > 0) fire(); else if (in.fireHit) { ui(S_DRY, .4f); me.cool = .15f; } } }
        if (in.heal) healBest(); if (bagOpen) { if (looting >= 0 && len(delta(a.foes[looting].pos, me.pos)) > 2.8f) closeBag(); return; }
        if (in.use) { int i = -1, k = closest(i); if (k == NEAR_DOOR) leave(a.doors[i].to, a.doors[i].toDoor); if (k == NEAR_ITEM) pickUp(a.items[i]); if (k == NEAR_BODY) openBag(i); } }
};

// ------------------------------------------------------------------ making worlds
static const int IN_MANY[3] = { 9, 18, 25 }, OUT_MANY[3] = { 4, 5, 6 };   // how many enemies a new building of each size gets
static std::vector<vec3> taken(const WorldD& d, int z) { std::vector<vec3> at; for (auto& l : d.links) for (int e = 0; e < 2; e++) if (l.z[e] == z) at.push_back(V(l.x[e], 0, l.y[e])); for (auto& o : d.zones[z].obs) if (o.kind == OB_BUILDING) at.push_back(V(o.x, 0, o.z)); return at; }
// joins two zones by a tunnel: a hut in each, on flat ground away from everything else
static void addLink(WorldD& d, int a, int b, u32& r) {
    LinkD l; l.z[0] = a; l.z[1] = b; l.seed = rnd32(r); float was = WORLD; World* w = new World(); for (int e = 0; e < 2; e++) { const ZoneD& z = d.zones[l.z[e]]; setWorldSize((float)z.size); w->generate(z.seed); vec3 p = Game::flatSpot(*w, taken(d, l.z[e]), 5, r); l.x[e] = p.x; l.y[e] = p.z; l.yaw[e] = (rnd32(r) & 3) * PI * .5f; } delete w; setWorldSize(was); d.links.push_back(l); }
static void startIn(WorldD& d, int z, u32& r) {   // somewhere flat, looking at the closest building or hut
    float was = WORLD; World* w = new World(); setWorldSize((float)d.zones[z].size); w->generate(d.zones[z].seed); std::vector<vec3> at = taken(d, z); float bd = -1e9f; vec3 best = V(0, 0, 0); for (int k = 0; k < 400; k++) { vec3 q = V(rnd01(r) * WORLD, 0, rnd01(r) * WORLD); float m = 62; for (auto& o : at) m = tmin(m, len(delta(o, q))); if (w->normal(q.x, q.z).y < .93f) m -= 30; if (m > bd) { bd = m; best = q; } }
    d.startZone = z; d.sx = floorf(best.x); d.sz = floorf(best.z); d.syaw = 0; float n = 1e9f; for (auto& o : at) { vec3 q = delta(o, best); if (len(q) < n) { n = len(q); d.syaw = yawOf(q); } } delete w; setWorldSize(was); }
// what there is before anybody has touched the editor: four zones of murk in a ring, three guarded buildings in each
static WorldD defaultWorld() {
    WorldD d; d.themes.push_back(ThemeD()); d.themes.push_back(ThemeD()); d.themes[1].name = "rock hail"; d.themes[1].hail = 1; u32 r = 1234567u; const float was = WORLD; static const int LOOT[12] = { W_REVOLVER, W_LAUNCHER, W_RIFLE, W_SMG, W_REVOLVER, W_RAIL, W_SMG, W_ROCKET, W_THERMO, W_RAIL, W_LAUNCHER, W_ROCKET }; static const float GX[4] = { 40, 300, 300, 40 }, GY[4] = { 60, 60, 240, 240 };
    for (int i = 0; i < 4; i++) { ZoneD z; z.name = fmt("zone %d", i + 1); z.seed = 1234567u * 131u + i * 7919u + 17u; z.gx = GX[i]; z.gy = GY[i]; z.theme = i == 2; d.zones.push_back(z); } for (int i = 0; i < 4; i++) addLink(d, i, (i + 1) % 4, r);
    World* w = new World(); setWorldSize(256); for (int i = 0; i < 4; i++) { w->generate(d.zones[i].seed); for (int b = 0; b < 3; b++) { vec3 p = Game::flatSpot(*w, taken(d, i), 13, r); ObD o; o.x = p.x; o.z = p.z; o.yaw = (rnd32(r) & 3) * PI * .5f; o.size = b; o.guards = OUT_MANY[b]; o.inside = IN_MANY[b] + i; o.gun = LOOT[i * 3 + b]; o.seed = rnd32(r); d.zones[i].obs.push_back(o); } } delete w; setWorldSize(was); startIn(d, 0, r); return d; }
