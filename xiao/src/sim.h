// sim.h - the fight itself, 60 fixed steps a second, no drawing. Lengths are about meters (a fighter is 1.8 high), speeds are per frame.
#pragma once
#include "moves.h"

struct Stats { float walk, run, dash, airMax, airAcc, grav, fall, jump, djump, weight, taken; };
static const Stats STATS[4] = {   // weight resists knockback, taken multiplies the damage
    { .130f, .265f, .340f, .210f, .030f, .032f, .40f, .500f, .460f,  80, 1.12f },     // rogue: fast, fragile
    { .085f, .165f, .215f, .150f, .020f, .036f, .44f, .515f, .450f, 122,  .85f },     // knight: slow, sturdy
    { .100f, .200f, .255f, .220f, .034f, .026f, .32f, .455f, .440f,  95, 1.00f },     // mystic: the lightest on its feet, steers best
    { .110f, .225f, .300f, .180f, .026f, .033f, .40f, .495f, .450f, 104,  .95f } };   // brawler
static const float FALL_G = 1.3f, HIT_G = .6f;   // gravity pulls harder on the way down than on the way up, and less on somebody who was just launched
struct Plat { float x, y, hw; };
static const float STAGE_W = 8.5f, STAGE_D = 4.0f, BLAST_X = 19, BLAST_T = 15, BLAST_B = -11, BODY_R = .3f, BODY_H = 1.7f;
static const Plat PLATS[4] = { { 0, 0, STAGE_W }, { -5.0f, 2.35f, 1.9f }, { 4.7f, 3.25f, 1.9f }, { -.3f, 5.3f, 1.8f } };   // the solid ground and exactly three platforms to jump through

enum { B_JUMP = 1, B_ATK = 2, B_SPC = 4, B_SWAP = 8, B_DODGE = 16, B_DASH = 32 }; static const int NB = 6;
struct In { float x = 0, y = 0; u32 b = 0; };
struct Loadout { int who = 0, el[2] = { 0, 1 }; Tune tune[BASE_SLOTS] = {}; };   // a class and two of the four elements
enum { S_FREE, S_SQUAT, S_DASH, S_ATK, S_LAND, S_ROLL, S_DODGE, S_HIT, S_DEAD };
enum { EV_HIT, EV_SWING, EV_JUMP, EV_LAND, EV_DASH, EV_SWAP, EV_KO, EV_DODGE, EV_WALL, EV_SHOT, EV_ARMOR }; struct Ev { int type, who, elem; float x, y, power, angle; };

struct Fighter {
    Loadout lo; Move base[2][BASE_SLOTS]; int cur, face, st, t, dur, plat, jumps, walls, lag, stun, inv, pounding; bool ground, run, crouch, fast, dodged, recovered, connected, pend, tumble, drop, shortHop, gusted, armor, chase; float x, y, vx, vy, kx, ky, pct, px, py, lx, ly, chx, chy; const Move* mv; int set, slot, ael, xk; u32 hits, used[3], was; int buf[NB], tapDir, tapT, combo, airT, hitKind; float stride, gnd; Pose shown, from; int blend;
    const Stats& s() const { return STATS[lo.who]; } const Body& b() const { return BODY[lo.who]; }
    int elem() const { return st != S_ATK ? 0 : ael; }   // every attack carries the element that was up when it began
    int xkind() const { return xk ? EXI[(xk - 1) / 2][(xk - 1) & 1].kind : -1; } const float* xv() const { return DB.n.ex[(xk - 1) / 2][(xk - 1) & 1].v; }
    void prepare() { for (int k = 0; k < 2; k++) for (int i = 0; i < BASE_SLOTS; i++) base[k][i] = resolve(DB.mv[lo.who][i], lo.tune[i], lo.el[k] + 1, lo.tune[i].ex[k]); }   // the same eight moves, once for each of the two elements
};
// something an extra has sent out: a blade of air, a rock, a vine, a ball of flame, or an explosion that stays where it is
struct Shot { int on, owner, elem, t, life, face, stun, lag; bool blast, done; float x, y, vx, vy, g, r; Hit h; };

struct Sim {
    Fighter f[2]; Shot sh[8] = {}; std::vector<Ev> ev; int frame = 0;
    void ev_(int type, const Fighter& a, float power = 0, float angle = 0) { ev.push_back({ type, (int)(&a - f), a.elem(), a.x, a.y, power, angle }); }
    void spawn(Fighter& a, float x, float y, int face) { const Loadout lo = a.lo; const int cur = a.cur; a = Fighter(); a.lo = lo; a.cur = cur; a.prepare(); a.x = x; a.y = y; a.face = face; a.plat = -1; a.jumps = 1; a.ground = y <= 0; if (a.ground) a.plat = 0; a.gnd = a.ground ? 1.f : 0.f; a.shown = a.from = stance(a); a.blend = 99; }
    void start(const Loadout& a, const Loadout& b) { f[0].lo = a; f[1].lo = b; f[0].cur = f[1].cur = 0; spawn(f[0], -3.2f, 0, 1); spawn(f[1], 3.2f, 0, -1); memset(sh, 0, sizeof sh); ev.clear(); frame = 0; }

    // ---- poses
    static Pose stance(const Fighter& a) {
        Pose p = a.ground ? GUARD : FALL_P; if (a.ground) { switch (a.lo.who) {
            case ROGUE: p.v[SPINE] = 20; p.v[LEGF] = 44; p.v[KNEF] = 62; p.v[LEGB] = -14; p.v[KNEB] = 52; p.v[ARMF] = 40; p.v[ELBF] = 60; p.v[ARMB] = -30; p.v[ELBB] = 50; break;
            case KNIGHT: p.v[SPINE] = 0; p.v[LEGF] = 22; p.v[KNEF] = 18; p.v[LEGB] = -22; p.v[KNEB] = 12; p.v[ARMF] = 34; p.v[ELBF] = 70; p.v[ARMB] = 14; p.v[ELBB] = 80; break;
            case MYSTIC: p.v[SPINE] = -2; p.v[LEGF] = 14; p.v[KNEF] = 14; p.v[LEGB] = -10; p.v[KNEB] = 14; p.v[ARMF] = 76; p.v[ELBF] = 24; p.v[ARMB] = -10; p.v[ELBB] = 110; break;
            default: p.v[SPINE] = 16; p.v[LEGF] = 36; p.v[KNEF] = 44; p.v[LEGB] = -24; p.v[KNEB] = 34; p.v[ARMF] = 48; p.v[ELBF] = 100; p.v[ARMB] = 30; p.v[ELBB] = 116; } }
        return p;
    }
    static Pose want(const Fighter& a, int frame) {
        Pose p = stance(a); const float br = sinf(frame * .09f + a.lo.who);
        switch (a.st) {
        case S_FREE: case S_DASH:
            if (!a.ground) { if (a.airT < 14 && a.jumps == 0 && a.vy > 0) { p = mix(DJUMP_P, RISE_P, a.airT / 14.f); p.v[ROT] = a.lo.who == ROGUE || a.lo.who == MYSTIC ? 360 * smooth01(a.airT / 14.f) : 0; } else p = mix(RISE_P, FALL_P, smooth01((.10f - a.vy) / .2f)); p.v[WPN] = stance(a).v[WPN]; return p; }
            if (a.crouch) { p = CROUCH_P; p.v[WPN] = stance(a).v[WPN]; p.v[SPINE] += br * 1.5f; return p; }
            if (fabsf(a.vx) > .02f || a.st == S_DASH) {
                const float sp = clampf(fabsf(a.vx) / .22f, .35f, 1.15f), c = sinf(a.stride), c2 = cosf(a.stride), back = a.vx * a.face < -.01f ? -1.f : 1.f; Pose r = p; r.v[ROT] = 4 + 12 * sp * back; r.v[SPINE] = 6 + 8 * sp; r.v[HEAD] = -6 * sp; r.v[TWIST] = c * 22 * sp; r.v[YAW] = 0;
                r.v[LEGF] = 14 + c * 54 * sp; r.v[KNEF] = 16 + 78 * sp * clampf(c2 * back * .8f + .35f, 0, 1); r.v[LEGB] = 14 - c * 54 * sp; r.v[KNEB] = 16 + 78 * sp * clampf(-c2 * back * .8f + .35f, 0, 1); r.v[ARMF] = 4 - c * 62 * sp; r.v[ELBF] = 50 + 36 * sp; r.v[ARMB] = 4 + c * 62 * sp; r.v[ELBB] = 50 + 36 * sp; r.v[PY] = fabsf(c2) * .07f * sp;
                if (a.st == S_DASH && a.t < 5) { r.v[ROT] += 14; } return r; }
            p.v[SPINE] += br * 2; p.v[ARMF] += br * 3; p.v[ARMB] -= br * 3; p.v[KNEF] += br * 2; p.v[KNEB] += br * 2; return p;
        case S_SQUAT: p = SQUAT_P; break; case S_LAND: p = mix(SQUAT_P, p, smooth01(a.t / (float)tmax(1, a.dur))); break;
        case S_ROLL: { p = TUCK; const float u = clampf(a.t / 22.f, 0, 1); p.v[ROT] = (a.vx * a.face >= 0 ? 360.f : -360.f) * smooth01(u); break; }
        case S_DODGE: p = DODGE_P; break;
        case S_HIT: if (a.tumble) { p = TUMBLE_P; if (a.ground) p = LYING_P; else p.v[ROT] = -70 - (a.stun > 0 ? a.t * 11.f : 0); } else { p = a.hitKind & 1 ? HURT2_P : HURT_P; if (!a.ground) { p.v[LEGF] = 50; p.v[KNEF] = 60; p.v[LEGB] = -10; p.v[KNEB] = 70; } } break;
        case S_ATK: p = poseAt(*a.mv, (float)a.t, p); return p;
        }
        p.v[WPN] = stance(a).v[WPN]; return p;
    }
    void pose(Fighter& a) { a.gnd = approach(a.gnd, a.ground ? 1.f : 0.f, a.ground ? .5f : .25f); const Pose w = want(a, frame); const float n = a.st == S_ATK ? 2.f : a.st == S_HIT ? 1.f : 4.f; a.blend++; const float k = clampf(a.blend / n, 0, 1); a.shown = k >= 1 ? w : mix(nearTo(a.from, w), w, k); }
    void go(Fighter& a, int st) { a.st = st; a.t = 0; a.from = a.shown; a.blend = 0; if (st != S_ATK) a.mv = 0; }

    // ---- starting things
    bool take(Fighter& a, int bit) { int i = 0; while (!(bit >> i & 1)) i++; if (a.buf[i] > 0) { a.buf[i] = 0; return true; } return false; } bool has(const Fighter& a, int bit) { int i = 0; while (!(bit >> i & 1)) i++; return a.buf[i] > 0; }
    bool attack(Fighter& a, const In& in, int bit, bool cancel) {
        int slot; const bool side = fabsf(in.x) > .35f; if (bit == B_SPC) slot = in.y < -.5f ? SL_POUND : SL_RECOVERY; else if (a.ground) slot = in.y < -.5f ? SL_DOWN : side ? SL_SIDE : SL_NEUTRAL; else slot = in.y > .5f ? SL_UAIR : in.y < -.5f ? SL_DAIR : side ? (in.x * a.face > 0 ? SL_FAIR : SL_BAIR) : SL_NAIR;
        const int set = bit == B_ATK ? a.cur : 2; if (slot == SL_RECOVERY && a.recovered) return false; if (cancel && (!(a.mv->chain >> slot & 1) || (a.used[set] >> slot & 1))) return false; take(a, bit);   // in one string every move only once per element, so switching the element opens all of them again
        if (!cancel) a.used[0] = a.used[1] = a.used[2] = 0; a.used[set] |= 1u << slot; if ((a.ground || slot == SL_RECOVERY) && side) a.face = in.x > 0 ? 1 : -1;
        if (slot == SL_RECOVERY) a.recovered = true; begin(a, set, slot); a.crouch = a.run = false; ev_(EV_SWING, a, a.mv->hit[0].dmg); return true;
    }
    void begin(Fighter& a, int set, int slot) {   // set 0 and 1: the base moves in the first or second element. set 2: the recovery or ground pound of the element that is up
        a.set = set; a.slot = slot; go(a, S_ATK); const int k = set < 2 ? set : a.cur, ex = set < 2 ? a.lo.tune[slot].ex[k] : 0; a.mv = set < 2 ? &a.base[k][slot] : &DB.mv[4 + a.lo.el[k]][slot]; a.ael = a.lo.el[k] + 1; a.xk = ex ? a.lo.el[k] * 2 + ex : 0;
        a.hits = 0; a.connected = false; a.chase = false; a.pounding = slot == SL_POUND; a.armor = a.xkind() == XK_ARMOR;
    }
    // ---- what the extras do
    void shoot(Fighter& a, float x, float y, vec3 dir, bool blast) {
        const int e = (a.xk - 1) / 2; const float* v = a.xv(); for (Shot& s : sh) if (!s.on) { s = Shot(); s.on = 1; s.owner = (int)(&a - f); s.elem = e + 1; s.life = tmax(1, iround(v[X_LIFE])); s.face = fabsf(dir.x) > .2f ? (dir.x > 0 ? 1 : -1) : a.face; s.blast = blast; s.x = x; s.y = y; s.r = tmax(.05f, v[X_SIZE]);
            if (!blast) { s.vx = dir.x * v[X_SPEED]; s.vy = dir.y * v[X_SPEED]; if (e == 1) { s.vy += v[X_SPEED] * .75f; s.g = .013f; } }   // only the rock is thrown in an arc
            s.h = { 0, 1, SH_CIRCLE, 1, 0, 0, 0, s.r, s.r, 0, v[X_DMG], v[X_KB], v[X_GROW], v[X_ANGLE] }; s.stun = clampi(iround(v[X_STUN]), 1, 120); s.lag = clampi(iround(3 + v[X_DMG] * .55f), 3, 13); ev.push_back({ EV_SHOT, s.owner, s.elem, x, y, blast ? 1.f : 0.f, 0 }); return; }
    }
    void extras(Fighter& a, const Move& m) {
        const Hit& h = m.hit[0]; const float K = a.b().size; vec3 dir = V3(a.face * h.x, h.y - .9f); const float l = len(dir); if (l < .3f) dir = V3((float)a.face, 0); else dir = dir * (1 / l);   // out the way the move strikes
        { const float an = floorf(atan2f(dir.y, dir.x) / (PI / 4) + .5f) * (PI / 4); dir = V3(cosf(an), sinf(an)); if (fabsf(dir.x) < .01f) dir.x = 0; if (fabsf(dir.y) < .01f) dir.y = 0; }   // one of eight directions, so a punch at chest height shoots level
        if (a.ground && dir.y < 0) dir = V3(dir.x < -.2f ? -1.f : dir.x > .2f ? 1.f : (float)a.face, 0); const int kind = a.xkind(); const float* v = a.xv();
        if (a.t == m.windup) {
            if (kind == XK_GUST && !a.gusted) { a.gusted = !a.ground; a.vx = dir.x * v[X_SPEED]; if (fabsf(dir.y) > .3f) { a.vy = dir.y * v[X_SPEED]; a.ky = 0; a.fast = false; if (a.ground && a.vy > 0) leave(a); } ev_(EV_DASH, a); }
            if (kind == XK_SHOT) shoot(a, a.x + a.face * h.x * K, tmax(a.y + h.y * K, a.y + .3f), dir, false); }
        if (kind == XK_BLAST && a.t == m.windup + m.active - 1) shoot(a, a.x + a.face * h.x * K, a.y + h.y * K, dir, true);
    }
    void leave(Fighter& a) { a.ground = false; a.plat = -1; a.airT = 0; }
    void jump(Fighter& a, const In& in) { a.vy = a.s().jump * (a.shortHop ? .70f : 1); a.vx = clampf(a.vx, -a.s().airMax * 1.25f, a.s().airMax * 1.25f); if (fabsf(in.x) > .3f) a.vx = lerpf(a.vx, in.x * a.s().airMax, .5f); leave(a); a.fast = false; go(a, S_FREE); ev_(EV_JUMP, a); }
    int wall(const Fighter& a) { if (a.ground || a.y > -.25f || a.y < -STAGE_D - .6f) return 0; const float d = fabsf(a.x) - STAGE_W - BODY_R; return d < .14f && d > -.05f ? (a.x > 0 ? 1 : -1) : 0; }
    bool act(Fighter& a, const In& in, bool cancel) {   // everything that can be done from a free stance, or out of a move that hit
        if (take(a, B_SWAP)) { a.cur ^= 1; ev_(EV_SWAP, a); }
        if (!cancel && has(a, B_DODGE)) { if (a.ground) { take(a, B_DODGE); const int d = fabsf(in.x) > .3f ? (in.x > 0 ? 1 : -1) : -a.face; go(a, S_ROLL); a.vx = d * .24f; a.crouch = a.run = false; ev_(EV_DODGE, a); return true; }
            if (!a.dodged) { take(a, B_DODGE); a.dodged = true; go(a, S_DODGE); const float l = sqrtf(in.x * in.x + in.y * in.y); a.vx = l > .3f ? in.x / l * .26f : 0; a.vy = l > .3f ? in.y / l * .26f : 0; a.kx = a.ky = 0; a.fast = false; ev_(EV_DODGE, a); return true; } }
        if (has(a, B_JUMP) && (!cancel || (a.mv->chain & C_JUMP))) {
            if (a.ground) { take(a, B_JUMP); if (in.y < -.5f && a.plat > 0) { leave(a); a.y -= .05f; a.vy = -.08f; a.drop = true; go(a, S_FREE); return true; } a.shortHop = false; go(a, S_SQUAT); a.crouch = false; return true; }
            if (const int w = wall(a)) if (a.walls < 3) { take(a, B_JUMP); a.walls++; a.vx = w * .24f; a.vy = a.s().jump * .95f; a.kx = a.ky = 0; a.face = w; a.fast = false; a.airT = 0; go(a, S_FREE); a.shown = a.from = WALL_P; ev_(EV_WALL, a); return true; }
            if (a.jumps > 0) { take(a, B_JUMP); a.jumps--; a.vy = a.s().djump; a.ky = tmin(a.ky, 0.f); if (fabsf(in.x) > .3f) { a.vx = in.x * a.s().airMax; a.face = in.x > 0 ? 1 : -1; } a.fast = false; a.airT = 0; go(a, S_FREE); ev_(EV_JUMP, a); return true; } }
        for (int b : { B_SPC, B_ATK }) if (has(a, b) && attack(a, in, b, cancel)) return true;
        if (a.ground && has(a, B_DASH) && (!cancel || (a.mv->chain & C_DASH))) { take(a, B_DASH); if (fabsf(in.x) > .3f) a.face = in.x > 0 ? 1 : -1; go(a, S_DASH); a.vx = a.face * a.s().dash; a.run = true; a.crouch = false; ev_(EV_DASH, a); return true; }
        return false;
    }
    // ---- moving through the stage
    void touchdown(Fighter& a, int plat) {
        const float speed = a.vy + a.ky; a.ground = true; a.plat = plat; a.y = PLATS[plat].y; a.jumps = 1; a.walls = 0; a.fast = a.dodged = a.recovered = a.drop = a.gusted = false; a.vy = 0;
        if (a.st == S_HIT) { if (a.tumble && a.stun > 6 && speed < -.20f) { a.ground = false; a.plat = -1; a.ky = -a.ky * .5f; a.vy = -speed * .25f; a.kx *= .8f; ev_(EV_LAND, a, .5f); return; } a.ky = 0; ev_(EV_LAND, a, .3f); return; }
        a.ky = 0; a.airT = 0; if (a.st == S_ATK) { if (a.pounding && a.t < a.mv->windup + a.mv->active) { if (a.t >= a.mv->windup) { a.t = a.mv->windup + a.mv->active; a.pounding = 0; ev_(EV_LAND, a, 1); } return; } if (!airSlot(a.slot)) return; const int d = a.mv->land; go(a, S_LAND); a.dur = d; ev_(EV_LAND, a, .3f); return; }
        const int d = a.st == S_DODGE ? 10 : 3; go(a, S_LAND); a.dur = d; ev_(EV_LAND, a, .2f);
    }
    void moveBody(Fighter& a) {
        const float ox = a.x, oy = a.y; a.x += a.vx + a.kx; if (!a.ground) a.y += a.vy + a.ky;
        if (a.ground) { const Plat& p = PLATS[a.plat]; if (fabsf(a.x - p.x) > p.hw + .12f) { if (a.st == S_ATK || a.st == S_ROLL || a.st == S_LAND || a.st == S_SQUAT) { a.x = p.x + (a.x > p.x ? 1 : -1) * (p.hw + .12f); a.vx = 0; } else { leave(a); a.vx = clampf(a.vx, -a.s().airMax * 1.3f, a.s().airMax * 1.3f); if (a.st == S_DASH) go(a, S_FREE); } } return; }
        a.airT++; for (int i = 0; i < 4; i++) { const Plat& p = PLATS[i]; if (fabsf(a.x - p.x) <= p.hw + .12f && oy >= p.y - .0005f && a.y <= p.y && a.vy + a.ky <= 0) { if (i && (a.pounding && a.st == S_ATK && a.t < a.mv->windup)) continue; touchdown(a, i); return; } }
        if (fabsf(a.x) < STAGE_W + BODY_R && a.y < -.0005f && a.y + BODY_H > -STAGE_D) { if (fabsf(ox) >= STAGE_W + BODY_R - .001f || a.y > -.3f) { a.x = (a.x > 0 ? 1 : -1) * (STAGE_W + BODY_R); a.vx = 0; if (a.st == S_HIT) a.kx *= -.6f; else a.kx = 0; } else if (oy + BODY_H <= -STAGE_D + .01f) { a.y = -STAGE_D - BODY_H; a.vy = tmin(a.vy, 0.f); a.ky = -fabsf(a.ky) * .4f; } else a.x = (a.x > 0 ? 1 : -1) * (STAGE_W + BODY_R); }
    }
    void air(Fighter& a, const In& in, float ctl) {
        const Stats& s = a.s(); if (ctl > 0) { const float to = in.x * s.airMax; if (fabsf(in.x) > .2f) { if (fabsf(a.vx) < fabsf(to) || a.vx * to < 0) a.vx = approach(a.vx, to, s.airAcc * ctl * (a.vx * to < 0 ? 2.2f : 1)); else a.vx = approach(a.vx, to, .004f); } else a.vx = approach(a.vx, 0, .006f); }   // turning around in the air brakes more than twice as hard as speeding up
        if (in.y < -.6f && a.py >= -.6f && a.vy < .02f && ctl > 0) a.fast = true; a.vy = tmax(a.vy - s.grav * (a.vy < 0 ? FALL_G : 1), -s.fall * (a.fast ? 1.55f : 1)); if (a.fast) a.vy = -s.fall * 1.55f;
    }
    void decay(Fighter& a) { const float l = sqrtf(a.kx * a.kx + a.ky * a.ky), d = a.ground ? .016f : .0075f; if (l <= d) a.kx = a.ky = 0; else { a.kx *= (l - d) / l; a.ky *= (l - d) / l; } }

    void step(Fighter& a, In in) {
        const u32 hit = in.b & ~a.was; a.was = in.b; for (int i = 0; i < NB; i++) if (hit >> i & 1) a.buf[i] = 7; else if (a.buf[i] > 0 && !a.lag) a.buf[i]--;
        if (a.tapT > 0) a.tapT--; if (fabsf(in.x) > .7f && fabsf(a.px) <= .7f) { const int d = in.x > 0 ? 1 : -1; if (a.tapDir == d && a.tapT > 0) { a.buf[5] = 3; a.tapT = 0; } else { a.tapDir = d; a.tapT = 13; } }
        if (a.inv > 0) a.inv--; if (a.st == S_DEAD) { if (++a.t > 50) { spawn(a, (&a == f ? -1.5f : 1.5f), 7.5f, &a == f ? 1 : -1); a.inv = 100; } a.px = in.x; a.py = in.y; return; }
        if (a.lag > 0) {   // frozen by the hit; the one who was hit steers the launch now
            if (--a.lag == 0 && a.chase) { a.chase = false; a.kx = a.chx; a.ky = a.chy; if (a.ground) { if (a.ky > .05f) leave(a); else a.ky = 0; } }   // tether: off after the one who was hit
            if (a.lag == 0 && a.pend) { a.pend = false; const float sp = sqrtf(a.lx * a.lx + a.ly * a.ly); if (sp > 1e-5f) { const float ang = atan2f(a.ly, a.lx), il = tmin(1.f, sqrtf(in.x * in.x + in.y * in.y)); float side = (a.lx * in.y - a.ly * in.x) / sp; if (il < .25f) side = 0; const float na = ang + clampf(side, -1, 1) * 18 * RAD; a.kx = cosf(na) * sp; a.ky = sinf(na) * sp; }
                a.vx = a.vy = 0; if (a.ground) { if (a.ky > .05f) leave(a); else { if (a.ky < -.14f) { leave(a); a.y += .02f; a.ky = -a.ky * .8f; } else a.ky = 0; } } }
            a.px = in.x; a.py = in.y; return; }
        const Stats& s = a.s(); a.t++; switch (a.st) {
        case S_FREE: if (act(a, in, false)) break; if (a.ground) {
                a.crouch = in.y < -.5f; const float sp = a.run ? s.run : s.walk; if (fabsf(in.x) < .25f || a.crouch) { a.run = false; a.vx = approach(a.vx, 0, .022f); } else { a.face = in.x > 0 ? 1 : -1; a.vx = approach(a.vx, in.x * sp, .030f); } a.stride += fabsf(a.vx) * 2.1f; } else { if (fabsf(in.x) > .3f) a.face = in.x > 0 ? 1 : -1; air(a, in, 1); } break;
        case S_DASH: if (act(a, in, false)) break; if (fabsf(in.x) > .5f && in.x * a.face < 0) { a.face = -a.face; a.t = 0; a.vx = a.face * s.dash; ev_(EV_DASH, a); } a.stride += fabsf(a.vx) * 1.9f; if (a.t > 11) { a.run = fabsf(in.x) > .5f; go(a, S_FREE); } else a.vx = approach(a.vx, a.face * s.run, .006f); break;
        case S_SQUAT: if (!(in.b & B_JUMP)) a.shortHop = true; a.vx = approach(a.vx, 0, .005f); if (a.t >= 3) jump(a, in); break;
        case S_LAND: a.vx = approach(a.vx, 0, .020f); if (a.t >= a.dur) go(a, S_FREE); break;
        case S_ROLL: a.vx = approach(a.vx, 0, a.t > 15 ? .03f : .002f); if (a.t >= 25) { a.vx = 0; go(a, S_FREE); } break;
        case S_DODGE: if (a.t > 8) { a.vx *= .88f; a.vy *= .88f; } if (a.t > 17) air(a, in, .5f); if (a.t >= 27) go(a, S_FREE); break;
        case S_HIT: if (a.ground) a.vx = 0; else a.vy = tmax(a.vy - s.grav * HIT_G, -s.fall); if (--a.stun <= 0) { a.vx += a.kx * .35f; a.kx *= .65f; go(a, S_FREE); a.combo = 0; a.fast = false; } break;
        case S_ATK: {
            const Move& m = *a.mv; if (a.pounding && !a.ground && a.t >= m.windup + m.active) a.t = m.windup + m.active - 1;
            if (a.connected && a.t >= m.cancel && act(a, in, true)) break; if (a.t >= m.total()) { if (m.windup + m.active + m.recovery <= a.t) { go(a, S_FREE); if (a.ground && fabsf(in.x) < .2f) a.vx *= .5f; } break; }
            if (a.ground) a.vx = approach(a.vx, 0, .014f); else if (a.slot == SL_POUND) { if (a.t < m.windup) { a.vy = tmax(a.vy - s.grav, -s.fall); a.vx *= .9f; } } else air(a, in, a.slot == SL_RECOVERY ? .7f : .9f);
            for (int i = 0; i < m.npush; i++) if (a.t == m.push[i].f || (m.push[i].f == 0 && a.t == 1)) { if (m.push[i].vx != 0) a.vx = a.face * m.push[i].vx; if (m.push[i].vy != 0 || m.push[i].vx == 0) { a.vy = m.push[i].vy; a.ky = 0; a.fast = false; if (a.ground && a.vy > 0) leave(a); } } if (a.xk) extras(a, m); break; }
        }
        decay(a); moveBody(a); a.px = in.x; a.py = in.y;
        if (fabsf(a.x) > BLAST_X || a.y > BLAST_T + 1 || (a.y > BLAST_T && a.st == S_HIT) || a.y < BLAST_B) { ev_(EV_KO, a, 1, atan2f(-a.y, -a.x) / RAD); go(a, S_DEAD); a.pct = 0; a.kx = a.ky = a.vx = a.vy = 0; }
    }
    bool untouchable(const Fighter& a) const { return a.st == S_DEAD || a.inv > 0 || (a.st == S_ROLL && a.t >= 3 && a.t <= 16) || (a.st == S_DODGE && a.t >= 2 && a.t <= 17); }
    static int hurtOf(const Fighter& a, Hurt* o) {
        int n = 0; if (a.st == S_ATK) for (int i = 0; i < a.mv->nhurt; i++) if (a.t >= a.mv->hurt[i].start && a.t < a.mv->hurt[i].end) o[n++] = a.mv->hurt[i]; if (n) return n;
        const int k = a.st == S_HIT && a.tumble && a.ground ? 3 : !a.ground ? 2 : a.crouch || a.st == S_ROLL ? 1 : 0; const Move& m = DB.mv[O_BODY][k]; for (int i = 0; i < m.nhurt; i++) o[n++] = m.hurt[i]; return n;
    }
    struct Contact { bool on; Hit h; int idx; float x, y; int stun, lag, face, elem; float vx, vy; bool ground, shot; };
    Contact contact(const Fighter& a, const Fighter& d) {
        Contact c = {}; if (a.st != S_ATK || a.lag || untouchable(d)) return c; c.stun = a.mv->stun; c.lag = a.mv->lag; c.face = a.face; c.elem = a.elem(); c.vx = a.vx; c.vy = a.vy; c.ground = a.ground; Hurt hu[4]; const int nh = hurtOf(d, hu);
        for (int i = 0; i < a.mv->nhit; i++) { const Hit& h = a.mv->hit[i]; if (a.t < h.start || a.t >= h.end) continue; const int idx = tmin(h.hits - 1, (a.t - h.start) * h.hits / tmax(1, h.end - h.start)); if (a.hits >> (h.group * 8 + idx) & 1) continue; vec3 q[4]; float r; quadOf(h, a.x, a.y, a.face, a.b().size, q, r);
            for (int j = 0; j < nh; j++) { const float k = d.b().size, x = d.x + d.face * hu[j].x * k, y = d.y + hu[j].y * k, w = hu[j].w * k, e = hu[j].h * k; const vec3 b[4] = { V3(x - w, y - e), V3(x + w, y - e), V3(x + w, y + e), V3(x - w, y + e) }; if (!touches(q, r, b)) continue; const vec3 m = (q[0] + q[1] + q[2] + q[3]) * .25f; c.on = true; c.h = h; c.idx = idx; c.x = (clampf(m.x, x - w, x + w) + x) * .5f; c.y = clampf(m.y, y - e, y + e); return c; } }
        return c;
    }
    static float launch(const Hit& h, float pct, float dmg, float weight) { return (((pct / 10 + pct * (dmg + 8) / 36) * (200 / (weight + 100)) * 1.4f + 18) * h.grow / 100 + h.kb) * .0042f; }
    void strike(Fighter& a, Fighter& d, const Contact& c) {
        const Hit& h = c.h; const float dmg = h.dmg / h.hits; const bool last = c.idx == h.hits - 1; if (!c.shot) { a.hits |= 1u << (h.group * 8 + c.idx); a.connected = true; } d.pct = tmin(999.f, d.pct + dmg * d.s().taken); float sp = launch(h, d.pct, h.dmg, d.s().weight), ang = h.angle;
        if (d.st == S_ATK && d.armor && d.t < d.mv->windup + d.mv->active) { d.armor = false; d.lag = tmax(d.lag, c.lag); if (!c.shot) a.lag = tmax(a.lag, c.lag); ev.push_back({ EV_ARMOR, (int)(&d - f), 2, c.x, c.y, .1f, 0 }); return; }   // armor: the damage counts, the rest does not
        float lx = cosf(ang * RAD) * sp * c.face, ly = sinf(ang * RAD) * sp; if (!last) { lx = (c.vx + c.face * .015f); ly = c.ground ? .0f : c.vy + .03f; sp = .06f; }   // the early hits of a flurry only hold the target in place
        if (!c.shot && last && a.st == S_ATK && a.xkind() == XK_TETHER) { a.chase = true; a.chx = lx * a.xv()[X_SPEED]; a.chy = ly * a.xv()[X_SPEED]; }
        d.combo = d.st == S_HIT && d.stun > 0 ? d.combo + 1 : 1; d.hitKind++; d.mv = 0; go(d, S_HIT); d.stun = c.stun; d.lag = c.lag + last; if (!c.shot) a.lag = tmax(a.lag, c.lag); d.pend = true; d.chase = false; d.lx = lx; d.ly = ly; d.tumble = last && sp > .24f; d.face = lx > .01f ? -1 : lx < -.01f ? 1 : -c.face; d.fast = d.crouch = d.run = false; d.pounding = 0;
        ev.push_back({ EV_HIT, (int)(&a - f), c.elem, c.x, c.y, last ? sp : .08f, atan2f(ly, lx) / RAD });
    }
    void tick(const In& i0, const In& i1) {
        frame++; step(f[0], i0); step(f[1], i1); const Contact c0 = contact(f[0], f[1]), c1 = contact(f[1], f[0]);   // both are looked up first, so two fighters can hit each other in the same frame
        if (c0.on) strike(f[0], f[1], c0); if (c1.on) strike(f[1], f[0], c1); for (Shot& s : sh) if (s.on) fly(s); for (Fighter& a : f) pose(a);
    }
    void fly(Shot& s) {
        Fighter& d = f[s.owner ^ 1]; s.t++; s.x += s.vx; s.y += s.vy; s.vy -= s.g; if (s.t > s.life || fabsf(s.x) > BLAST_X || s.y < BLAST_B || s.y > BLAST_T + 2 || (!s.blast && fabsf(s.x) < STAGE_W && s.y < .05f && s.y > -STAGE_D)) { s.on = 0; return; }
        if (s.done || untouchable(d)) return; Hurt hu[4]; const int nh = hurtOf(d, hu); const vec3 q[4] = { V3(s.x, s.y), V3(s.x, s.y), V3(s.x, s.y), V3(s.x, s.y) };
        for (int j = 0; j < nh; j++) { const float k = d.b().size, x = d.x + d.face * hu[j].x * k, y = d.y + hu[j].y * k, w = hu[j].w * k, e = hu[j].h * k; const vec3 b[4] = { V3(x - w, y - e), V3(x + w, y - e), V3(x + w, y + e), V3(x - w, y + e) }; if (!touches(q, s.r, b)) continue;
            Contact c = {}; c.on = c.ground = c.shot = true; c.h = s.h; c.x = (clampf(s.x, x - w, x + w) + x) * .5f; c.y = clampf(s.y, y - e, y + e); c.stun = s.stun; c.lag = s.lag; c.elem = s.elem; c.face = s.blast ? (d.x >= s.x ? 1 : -1) : s.face; strike(f[s.owner], d, c); s.done = true; if (!s.blast) s.on = 0; return; }
    }
};
