// pose.h - how the clay soldier moves. Every body is thirteen kinds of sculpted lump (src/clay_soldier.inc) hung on a posed skeleton: a proper
// walk and run with the feet rolling from heel to toe, jumps, landings, leaning, breathing, hands that hold what they hold, swinging coat tails.
// Like any claymation it is shot on twos: the limbs step from pose to pose, while where a man stands and where he aims stay perfectly smooth.
#pragma once
#include "game.h"

static float g_poseT = 0;                                   // the scene's clock, for breathing and flapping
static bool g_bat = false;                                  // freight: everybody carries a baseball bat
static bool g_gl = false;                                   // spires: everybody carries the grenade launcher
static bool g_railgun = false;                              // potark: everybody carries the rail gun
static bool g_rpg = false;                              // skiibal: everybody carries a rocket launcher
static bool g_disc = false;                                 // moons: everybody throws frisbees
static bool g_fist = false;                                 // punchbowl: floating boxing gloves, and the toxic pool
static bool g_cage = false;                                 // panoptik: the white room, laser cages, empty hands
static bool g_ring = false;                                 // bullseye: a race over pads in a void, empty hands
static bool g_dark = false;                                // blackout: no light but the muzzle flashes
static float g_tilt = 0;                                  // the ski run tilted back down the hill
static const float FOREARM = .25f, ANKLE = .075f;           // elbow to wrist, ankle to the sole

// Two-bone reach: elbow or knee position for a limb from a toward c, bending toward pole.
static vec3 bend(vec3 a, vec3& c, float l1, float l2, vec3 pole) { vec3 d = c - a; float L = len(d), mx = (l1 + l2) * 0.999f; vec3 u = norm(d); if (L > mx) { c = a + u * mx; L = mx; } L = tmax(L, fabsf(l1 - l2) + .01f); float x = (l1 * l1 - l2 * l2 + L * L) / (2 * L), h = sqrtf(tmax(0.0f, l1 * l1 - x * x)); vec3 p = norm(pole - u * dot(pole, u)); return a + u * x + p * h; }
// A limb hanging from a to b. Only right ones are sculpted, side -1 turns it into a left one
static Xf limb(vec3 a, vec3 b, vec3 front, float side = 1) { Xf m; m.y = norm(a - b); m.x = norm(cross(m.y, -front)); m.z = cross(m.x, m.y); m.x = m.x * side; m.t = a; return m; }
static void scaleXf(Xf& m, float s) { m.x = m.x * s; m.y = m.y * s; m.z = m.z * s; }
static void pitchXf(Xf& m, float a) { vec3 x = m.x; m.y = rotAxis(m.y, x, a); m.z = rotAxis(m.z, x, a); }   // + lifts the front (-z)

struct Pose { Xf part[24]; int mesh[24]; int n; vec3 eyeL, eyeR, eyeFwd, muzzle, foot[2]; void add(int m, const Xf& x) { if (n < 24) { mesh[n] = m; part[n++] = x; } } };

// The same parts for bodies that aren't posed by poseSoldier (ragdolls, the snow angels): an open hand past the elbow e, a boot past the knee k, a coat tail off the pelvis
static void hangArm(Pose& o, float sd, vec3 sh, vec3 e, vec3 h, vec3 front) { o.add(M_UARM, limb(sh, e, front, sd)); Xf L = limb(e, h, front, sd); o.add(M_LARM, L); L.t = e - L.y * FOREARM; o.add(M_PALM, L); }
static void hangLeg(Pose& o, float sd, vec3 hip, vec3 k, vec3 f, vec3 front, float droop) { o.add(M_THIGH, limb(hip, k, front, sd)); o.add(M_SHIN, limb(k, f, front, sd)); Xf B = limb(k, f, front); B.t = k - B.y * .44f; pitchXf(B, -droop); B.x = B.x * sd; o.add(M_BOOT, B); }
static void coatTail(Pose& o, float sd, const Xf& P, float swing) { Xf C = P; C.t = mul(P, V(0, .055f, .118f)); pitchXf(C, -swing); C.x = C.x * sd; o.add(M_CLOAK, C); }

// An arm from the shoulder a. The hand closes round `grip`, a bar that runs along `along` (the thumb at its -along end); `back` is which way the wrist lies from there
static void arm(Pose& o, float sd, vec3 a, vec3 grip, vec3 back, vec3 along, int mesh, vec3 pole) {
    Xf H; H.y = norm(back); H.z = norm(along - H.y * dot(along, H.y)); H.x = cross(H.y, H.z); vec3 w = grip - rot(H, V(-.025f * sd, -.088f, 0)), e = bend(a, w, .28f, FOREARM, pole);
    vec3 in = (a + w) * .5f - e - norm(pole) * .04f; H.t = w; H.x = H.x * sd; o.add(M_UARM, limb(a, e, in, sd)); o.add(M_LARM, limb(e, w, in, sd)); o.add(mesh, H);
}
static void leg(Pose& o, float sd, vec3 hip, vec3 ankle, const Xf& boot, vec3 pole) {
    vec3 k = bend(hip, ankle, .43f, .44f, pole), f = k - (hip + ankle) * .5f + norm(pole) * .06f; o.add(M_THIGH, limb(hip, k, f, sd)); o.add(M_SHIN, limb(k, ankle, f, sd)); Xf B = boot; B.x = B.x * sd; B.t = ankle; o.add(M_BOOT, B);
}

// ---- guns. Everything here is in the gun's own space (tools/clay_weapons.py): the top of the grip at the origin, the muzzle toward -z
static const vec3 WRIST_R = { .016f, -.050f, .112f }, WRIST_L = { -.022f, -.072f, .085f }, WRIST_P = { -.050f, -.088f, .085f };   // where the sculpted hands' wrists are
static int gunMesh(const Player& p) { return g_rpg || p.weapon == W_ROCKET ? M_RPG : g_gl ? M_LAUNCHER : g_railgun || p.weapon == W_RAIL ? M_RAIL : p.weapon == W_RIFLE ? M_RIFLE : p.weapon == W_MP5 ? M_SMG : p.weapon == W_REVOLVER ? M_REVOLVER : M_PISTOL; }
static bool isGear(int m) { return m == M_RIFLE || m == M_PISTOL || m == M_SMG || m == M_LAUNCHER || m == M_RPG || m == M_BAT || m == M_KNIFE || (m >= M_BOLT && m <= M_GREN); }   // cold in a thermal scope, but for the barrels
struct GunKit { int n, mesh[4]; Xf part[4], R, L; bool support; void add(int m, const Xf& x) { mesh[n] = m; part[n++] = x; } };   // the gun's pieces and both hands. support: the left hand is folded round the right one, otherwise it's palm up under something
static Xf shift(const Xf& G, vec3 d) { Xf x = G; x.t = mul(G, d); return x; }
static void gunKit(const Player& p, const Xf& G, GunKit& k, bool third) {
    int m = gunMesh(p); bool rel = p.reloadT > 0; float r = rel ? clampf(1 - p.reloadT / tmax(.01f, WPN[p.weapon].reload), 0, 1) : 1; k.n = 0; k.support = m == M_PISTOL || m == M_REVOLVER; k.R = G; k.add(m, G);
    vec3 fore = m == M_RIFLE ? V(0, .0100f, third ? -.31f : -.40f) : m == M_SMG ? V(0, .0320f, -.225f) : m == M_LAUNCHER ? V(0, .0075f, third ? -.33f : -.39f) : m == M_RPG ? V(0, .0110f, third ? -.32f : -.40f) : V(0, .0020f, third ? -.32f : -.40f); k.L = k.support ? G : shift(G, fore);
    auto e01 = [](float a, float b, float x) { return smooth(a, b, x); };
    float drop = r < .26f ? powf(clampf((r - .10f) / .16f, 0, 1), 2) * .42f : (1 - e01(.42f, .66f, r)) * .30f; bool mag = !rel || r < .26f || r > .42f;   // the empty magazine falls out, the next one comes up in the left hand
    if (m == M_RIFLE) {   // working the bolt: the handle up, back, forward and down, with the right hand on its knob
        float u = p.boltT > .12f && p.boltT < .7f ? sinf((p.boltT - .12f) / .58f * PI) : 0, a = smooth(0, .35f, u) * 1.1f, c = cosf(a), s = sinf(a); Xf B; B.x = rot(G, V(c, s, 0)); B.y = rot(G, V(-s, c, 0)); B.z = G.z; B.t = mul(G, V(0, .036f, .058f + .080f * smooth(.25f, 1, u))); k.add(M_BOLT, B);
        float on = smooth(.12f, .25f, p.boltT) * (1 - smooth(.58f, .7f, p.boltT)); if (on > 0) { vec3 fist = V(.002f, -.052f, .008f), at = mix(mul(G, fist), mul(B, V(.060f, -.024f, .012f)), on); float t = .90f * on, ct = cosf(t), st = sinf(t); k.R.x = rot(G, V(ct, st, 0)); k.R.y = rot(G, V(-st, ct, 0)); k.R.t = at - rot(k.R, fist); }   // the fist turns over to close round the knob, elbow out
        if (rel) { float q = e01(.05f, .25f, r) * (1 - e01(.70f, .90f, r)); k.L = shift(G, mix(fore, V(0, -.050f - .10f * sinf(r * PI * 5) * sinf(r * PI * 5), -.150f), q)); } }
    else if (m == M_SMG) {
        if (mag) k.add(M_SMAG, shift(G, V(0, -drop, -drop * .22f)));
        if (rel) { vec3 at = V(0, -.1690f - drop, -.134f - drop * .22f), low = V(-.06f, -.44f, -.10f); k.L = shift(G, r < .30f ? mix(fore, low, e01(.02f, .28f, r)) : r < .42f ? mix(low, V(0, -.469f, -.20f), e01(.30f, .42f, r)) : mix(at, fore, e01(.70f, .90f, r))); } }
    else if (m == M_PISTOL) {
        bool empty = p.ammo[W_PISTOL] <= 0 && r < .80f + (rel ? 0.0f : 1.0f); k.add(M_PSLIDE, shift(G, V(0, 0, .034f * (empty ? 1.0f : smooth(.40f, .75f, p.kickAnim)))));   // it kicks back with every shot and stays back after the last
        vec3 d = V(0, -drop * .94f, drop * .342f); if (mag) k.add(M_PMAG, shift(G, d));
        if (rel) { vec3 at = V(0, -.107f, .061f) + d; if (r < .30f) k.L = shift(G, V(-.07f, -.34f, .06f) * e01(.02f, .28f, r)); else if (r < .82f) { k.support = false; k.L = shift(G, at + V(-.05f, -.34f, .04f) * e01(.68f, .82f, r)); } else k.L = shift(G, V(-.07f, -.34f, .06f) * (1 - e01(.82f, .97f, r))); } }
    else if (m == M_REVOLVER) {   // the cylinder turns with every shot; reloading, it swings out to the left and the left hand feeds it
        float o = rel ? e01(.08f, .20f, r) * (1 - e01(.80f, .90f, r)) : 0, a = o * 1.5f, c = cosf(a), s = sinf(a), sp = -p.kickAnim * PI / 3 + o * r * 9; vec3 h = V(-.010f, .004f, -.036f); Xf B = G; B.x = rot(G, V(cosf(sp), sinf(sp), 0)); B.y = rot(G, V(-sinf(sp), cosf(sp), 0)); B.t = mul(G, h + V(.010f * c - .026f * s, .010f * s + .026f * c, 0)); k.add(M_RCYL, B);
        if (rel) { vec3 at = V(-.058f, -.030f - .05f * fabsf(sinf(r * PI * 6)), -.030f); if (r < .22f) k.L = shift(G, V(-.07f, -.34f, .06f) * e01(.02f, .20f, r)); else if (r < .82f) { k.support = false; k.L = shift(G, at + V(-.05f, -.34f, .04f) * (1 - e01(.22f, .34f, r) + e01(.70f, .82f, r))); } else k.L = shift(G, V(-.07f, -.34f, .06f) * (1 - e01(.82f, .97f, r))); } }
}
// An arm from the shoulder a to a wrist that's already decided
static void armTo(Pose& o, float sd, vec3 a, vec3 w, vec3 pole) { vec3 e = bend(a, w, .28f, FOREARM, pole), in = (a + w) * .5f - e - norm(pole) * .04f; o.add(M_UARM, limb(a, e, in, sd)); o.add(M_LARM, limb(e, w, in, sd)); }

// One foot through a step. u 0..1 from the heel touching down; S half a stride, sf the part of it spent on the ground
struct Step { float along, lift, roll; };
static Step footStep(float u, float S, float sf, float run) {
    Step s; u -= floorf(u);
    if (u < sf) { float q = u / sf, up = clampf((q - .55f) / .45f, 0, 1); s.along = lerpf(S, -S, q); s.lift = .075f * up * up; s.roll = q < .16f ? .38f * (1 - q / .16f) : -.75f * up; }
    else { float q = (u - sf) / (1 - sf), e = q * q * (3 - 2 * q); s.along = lerpf(-S, S, e); s.lift = sinf(PI * powf(q, .72f)) * lerpf(.085f, .27f, run) + .075f * (1 - q) * (1 - q); s.roll = lerpf(-.75f - .55f * run, .38f, e); }
    return s;
}

static void poseSoldier(const World& w, const Player& p, float fall, Pose& o) {
    o.n = 0; float s = p.stanceF, c1 = clampf(s, 0, 1), pr = clampf(s - 1, 0, 1), prone = pr * pr * (3 - 2 * pr), up1 = 1 - prone, live = 1 - fall; Xf R = xfLook(p.pos, p.yaw, 0); vec3 f = dirFrom(p.yaw, 0);
    const vec3 up5 = V(0, .5f, 0); float seed = (float)((p.name[0] * 7 + p.name[1] * 13) & 63), tq = floorf(g_poseT * 8) / 8 + seed;   // breathing is on fours
    if (prone > 0) { vec3 bk = p.pos - f * 1.4f, fw = p.pos + f * .3f; float sl = atan2f(w.below(fw + up5) - w.below(bk + up5), 1.7f) * prone; if (!w.isl.empty()) sl = 0; R.z = rotAxis(R.z, R.x, sl); R.y = rotAxis(R.y, R.x, sl); R.t.y = lerpf(p.pos.y, tmax(w.below(p.pos + up5), p.pos.y - .3f), prone); }
    if (fall > 0) { vec3 d = p.deathDir, ax = norm(cross(V(0, 1, 0), d)); vec3 q = p.pos + d * 1.5f; float sl = clampf(atan2f(w.below(q + up5) - p.pos.y, 1.5f), -.5f, .5f), an = (PI * .5f - sl) * fall * up1; R.x = rotAxis(R.x, ax, an); R.y = rotAxis(R.y, ax, an); R.z = rotAxis(R.z, ax, an); R.t.y += .13f * fall * up1 - .05f * fall * prone; }
    bool onSkis = p.skiing && fall <= 0; Xf RF = R; if (onSkis && g_tilt > 0) RF = xfLook(p.pos, p.skiYaw, 0);   // on skis the feet go where the skis point, side by side, no stride

    // ---- what he's doing
    vec3 vl = V(dot(p.vel, R.x), 0, dot(p.vel, R.z)), lv = V(dot(p.leanV, R.x), 0, dot(p.leanV, R.z)); float sp = len(vl) * live * (onSkis ? 0.0f : 1.0f); vl = sp > .05f ? vl * (1 / len(vl)) : V(0, 0, -1);
    float air = p.airF * up1 * live * (onSkis ? .35f : 1.0f), gnd = 1 - air, land = p.landF * p.landF * (3 - 2 * p.landF) * live * up1, run = smooth(3.8f, 6.8f, sp) * (1 - c1), go = smooth(.15f, 1.6f, sp) * gnd, fwd = -vl.z;
    float cyc = floorf(p.phase / (2 * PI) * 12 + .5f) / 12, sf = lerpf(.62f, .38f, run), es = sp > 5 ? 5 + (sp - 5) * .45f : sp, perM = c1 > .5f ? 3.6f : lerpf(3.3f, 1.9f, smooth(1.5f, 6, sp));   // twelve poses to a stride
    float S = tmin(.5f * sf * sp * 2 * PI / (tmax(es, .1f) * perM), lerpf(.29f, .43f, run)) * (1 - prone), sw = cosf(cyc * 2 * PI) * go, mid = cosf((cyc - sf * .5f) * 4 * PI) * go, br = sinf(tq * 1.7f) * live;

    // ---- hips and spine
    vec3 pel = mix(mix(V(0, .938f, .02f), V(0, .50f, .10f), c1), V(0, .15f, .74f), prone);
    pel.y += up1 * (mid * lerpf(.014f, -.038f, run) - go * lerpf(.018f, .065f, run) * (1 - c1) - .24f * land - .005f * br - (onSkis ? .13f : 0)); pel.x += up1 * (sinf(cyc * 2 * PI) * go * .022f * (1 - run) + .010f * sinf(tq * .53f) * (1 - go)); pel.z += up1 * (.10f * land + (onSkis ? .08f : 0));
    vec3 ln = (lv * .026f + (V(dot(p.vel, R.x), 0, dot(p.vel, R.z)) - lv) * .022f) * (live * gnd * (onSkis ? .25f : 1.0f)); { float l = len(ln); if (l > .30f) ln = ln * (.30f / l); if (ln.z > 0) ln.z *= .5f; }
    vec3 up = norm(mix(mix(V(0, 1, -.07f), V(0, 1, -.30f), c1) + ln + V(0, 0, -.30f * land - .02f * br - .10f * air * smooth(-1, -7, p.vel.y) - (onSkis ? .24f : 0) + .05f * p.kickAnim), V(0, .20f, -1), prone)); if (fall > 0) up = norm(mix(up, V(0.12f, 1, 0.10f), fall * up1));
    bool rifle = g_rpg || g_gl || g_railgun || p.weapon == W_RIFLE || p.weapon == W_ROCKET || p.weapon == W_RAIL; bool empty = g_cage || g_fist || g_disc || g_ring;
    float tw = -.45f * live * (empty ? .1f : g_bat ? .35f : p.weapon == W_RIFLE ? 1.0f : .15f) * (1 - prone * .7f) - sw * lerpf(.10f, .20f, run) * fwd * (empty ? 1.3f : .7f), pw = sw * lerpf(.07f, .16f, run) * fwd;   // bladed toward the target, the shoulders winding against the hips
    Xf T; T.y = up; T.x = norm(V(cosf(tw), 0, sinf(tw)) - up * dot(V(cosf(tw), 0, sinf(tw)), up)); T.z = cross(T.x, T.y); T.t = pel + up * .06f;
    Xf P; P.t = pel; P.y = norm(mix(V(0, 1, 0), up, lerpf(.55f, 1, tmax(prone, fall))) + V(sinf(cyc * 2 * PI) * go * .05f, 0, 0)); P.x = V(cosf(pw), 0, sinf(pw)); P.z = norm(cross(P.x, P.y)); P.x = cross(P.y, P.z); Xf TW = mul(R, T), PW = mul(R, P); o.add(M_PELVIS, PW); o.add(M_TORSO, TW);
    Xf H = xfLook(mul(TW, V(0, .54f, 0)), p.yaw, p.pitch * .9f + .012f * br); if (fall > 0) { H = TW; H.t = mul(TW, V(0, .54f, 0)); H.x = rotAxis(H.x, TW.y, .6f * fall); H.z = rotAxis(H.z, TW.y, .6f * fall); } o.add(M_HEAD, H); o.eyeL = mul(H, V(-.042f, .118f, -.178f)); o.eyeR = mul(H, V(.042f, .118f, -.178f)); o.eyeFwd = -H.z;

    // ---- legs
    float still = (1 - go) * (empty ? .3f : 1.0f), rise = smooth(-3, 3, p.vel.y); bool jet = p.jet && air > .3f; float back[2];
    for (int k = 0; k < 2; k++) {
        float sd = k ? 1.0f : -1.0f; Step st = footStep(cyc + k * .5f, S, sf, run); vec3 hip = mul(PW, V(sd * .095f, -.04f, 0)); float roll = st.roll * fwd * go;
        vec3 ft = V(sd * lerpf(.135f, .085f, run), ANKLE, .02f + (k ? .09f : -.10f) * still) + (vl * st.along + V(0, st.lift, 0)) * go;
        vec3 kneel = V(sd * .15f, ANKLE + (k ? .075f : 0), k ? .34f : -.24f); ft = mix(ft, mix(kneel, ft, go), c1); roll = lerpf(roll, k ? -.95f : 0.0f, c1 * (1 - go)); if (onSkis) { ft = V(sd * .13f, ANKLE, .02f); roll = 0; }
        vec3 fly = jet ? V(sd * .10f, k ? .20f : .30f, k ? .34f : .22f) : mix(k ? V(.14f, .13f, .24f) : V(-.13f, .25f, -.20f), k ? V(.12f, .27f, .36f) : V(-.10f, .50f, -.22f), rise);   // off the ground: a knee driven up on the way up, legs reaching on the way down
        if (!onSkis) { ft = mix(ft, fly, air); roll = lerpf(roll, k ? -1.0f : -.45f, air); }
        vec3 pn = V(sd * (.17f + .05f * sinf(cyc * 2 * PI) * tmin(1.0f, sp)), .09f, 1.52f + .08f * sd * sinf(cyc * 2 * PI) * tmin(1.0f, sp)); ft = mix(ft, pn, prone); roll = lerpf(roll, -PI * .5f, prone); if (fall > 0) { ft = mix(ft, V(sd * .2f, .08f, sd * .12f), fall * up1); roll = lerpf(roll, -.5f, fall); }
        vec3 fw = mul(onSkis ? RF : R, ft); if (fall <= 0 && prone < .5f && p.grounded) { float g = w.below(fw + up5) - p.pos.y; if (fabsf(g) < .45f) fw.y += g * up1; }
        vec3 pole = rot(R, mix(V(sd * (.18f + .10f * land), .1f, -1), V(sd * .6f, -.4f, -.3f), prone)); Xf B = onSkis ? RF : R; float toe = onSkis ? 0.0f : sd * .16f * (1 - run) * up1; B.x = rotAxis(B.x, B.y, -toe); B.z = rotAxis(B.z, B.y, -toe); pitchXf(B, roll); leg(o, sd, hip, fw, B, pole);
        o.foot[k] = fw - V(0, ANKLE - .02f, 0); back[k] = clampf(atan2f(ft.z - pel.z, .8f), 0, .6f) * (1 - c1) * up1;
    }
    // ---- the coat tails: they hang, stream out behind with speed, get kicked by the thigh in front of them, fly up on the way down
    for (int k = 0; k < 2; k++) {
        float sd = k ? 1.0f : -1.0f, wind = clampf(-lv.z * .055f, 0, .62f), flap = sinf(floorf(g_poseT * 14) / 14 * 11 + k * 2 + seed) * (.02f + .10f * wind), a = (.07f + tmax(wind, back[k] * .9f) + flap + air * smooth(1, -9, p.vel.y) * .8f + .25f * land + (onSkis ? .2f : 0)) * live * up1;
        Xf C = PW; C.t = mul(PW, V(0, .055f, .118f)); if (up1 > .5f && fall <= 0) { vec3 u = R.y; C.y = norm(mix(C.y, u, .7f)); C.z = norm(cross(C.x, C.y)); C.x = cross(C.y, C.z); } pitchXf(C, -a); C.x = C.x * sd; o.add(M_CLOAK, C);
    }

    // ---- arms, and what's in them
    vec3 look = dirFrom(p.yaw, p.pitch); Xf G = xfLook(V(0, 0, 0), p.yaw, p.pitch); vec3 sh = H.t + G.x * .085f - V(0, .045f, 0), S_[2] = { mul(TW, V(-.215f, .42f, 0)), mul(TW, V(.215f, .42f, 0)) }; float reload = p.reloadT > 0 ? 1.0f : 0.0f, down = run * .75f + reload * .30f + (1 - clampf(1 - p.switchT * 2, 0, 1)) * .5f;
    vec3 gp = rifle ? sh + look * (.27f - .05f * p.kickAnim) - G.y * .06f : p.weapon == W_MP5 ? sh + look * (.33f - .03f * p.kickAnim) - G.y * .03f : H.t + look * (.46f - .06f * p.kickAnim) + G.x * .03f + G.y * .05f; if (down > 0) { vec3 ax = G.x; G.y = rotAxis(G.y, ax, -down); G.z = rotAxis(G.z, ax, -down); gp = gp - V(0, .22f * down, 0); if (rifle && run > 0) { vec3 a2 = V(0, 1, 0); float q = run * .7f; G.x = rotAxis(G.x, a2, q); G.y = rotAxis(G.y, a2, q); G.z = rotAxis(G.z, a2, q); } }
    if (!empty) gp = gp + R.x * (sw * .022f) + V(0, fabsf(sw) * .014f, 0);   // it rides along with the stride
    G.t = gp; if (fall > 0) { G.t = mul(R, V(.42f, .55f, -.12f)); G.x = R.y * -1; G.y = R.x; G.z = cross(G.x, G.y); } o.muzzle = mul(G, rifle ? V(0, .03f, -1.08f) : V(0, .04f, -.19f));
    auto pole = [&](float sd) { return rot(R, V(sd * .7f, -1, .25f)); };
    if (fall > 0 || (empty && !g_disc)) {
        for (int k = 0; k < 2; k++) { float sd = k ? 1.0f : -1.0f; vec3 a = S_[k];
            if (fall > 0) { vec3 h = mul(TW, V(sd * .48f, .05f + .25f * k, -.12f)); arm(o, sd, a, h, a - h, TW.z, M_PALM, pole(sd)); continue; }
            if (g_fist) {   // punchbowl: fists up in a boxer's guard (the glove floats on its own); a punch throws the right one out
                vec3 h = mul(TW, k ? mix(V(.15f, .40f, -.30f), V(.08f, .44f, -.56f), p.kickAnim) : V(-.13f, .42f, -.34f)) + V(0, .12f * p.guardF + .010f * sinf(tq * 5 + k * 2), 0); vec3 pl = pole(sd); arm(o, sd, a, h, a - h + pl * .22f, TW.x * (sd * .55f) - TW.y * .8f, M_FIST, pl); continue; }
            // panoptik: nothing to hold. The arms pump with the stride and come out for balance off the ground
            float swg = (k ? sw : -sw) * fwd, bent = run * .8f + .15f; vec3 h = mul(TW, V(sd * (.285f - .05f * run), -.14f + .20f * bent + .10f * run * swg, -.05f - .10f * bent - swg * lerpf(.16f, .26f, run))); h = mix(h, mul(TW, V(sd * .52f, .34f + (k ? .06f : .16f), -.10f)), air * .9f); h = mix(h, mul(TW, V(sd * .40f, .06f, -.16f)), land);
            vec3 pl = rot(R, V(sd * (.35f + .4f * air), -.2f, 1)), e = bend(a, h, .28f, FOREARM + .088f, pl); arm(o, sd, a, h, e - h, R.z + R.x * (sd * .25f), run > .5f ? M_FIST : M_PALM, pl); }
        return; }
    if (g_bat) {   // freight: the bat rests up over the right shoulder; a swing sweeps it flat across the front, right to left
        float q = p.kickAnim > 0 ? 1 - p.kickAnim : 0, e = q * q * (3 - 2 * q); vec3 bx = R.x, by = V(0, 1, 0), bz = R.z;   // body axes: right, up, back
        vec3 rest = norm(by * .85f + bz * .45f + bx * .15f), ahead = norm(bz * -1.0f + by * .1f), endD = norm(bx * -1.0f + bz * -.25f - by * .15f), d = p.kickAnim > 0 ? (e < .5f ? norm(mix(rest, ahead, e * 2)) : norm(mix(ahead, endD, e * 2 - 1))) : rest;
        vec3 gp2 = p.kickAnim > 0 ? mix(sh + bx * .12f - V(0, .2f, 0), H.t + look * .35f - bx * .15f - V(0, .3f, 0), e) : sh + bx * .02f - V(0, .24f - .012f * sw, 0) + look * .29f;
        Xf B; B.z = d * -1.0f; vec3 ref = norm(V(.3f, .5f, .8f)); B.y = norm(cross(B.z, ref)); B.x = cross(B.y, B.z); B.t = gp2; o.add(M_BAT, B); o.muzzle = mul(B, V(0, 0, -.8f));
        for (int k = 0; k < 2; k++) { float sd = k ? 1.0f : -1.0f; vec3 h = mul(B, V(0, 0, k ? -.03f : -.13f)), pl = k ? pole(sd) : rot(R, V(-1, -.55f, -.45f)); arm(o, sd, S_[k], h, S_[k] - h + pl * .3f, B.z, M_FIST, pl); }   // the left elbow out in front, clear of the chest plate
        return; }
    if (g_disc) {   // moons: a frisbee held flat by its rim in front of the belly; a throw flings the right arm out to the side. The left one swings free
        vec3 fd = R.z * -1.0f, N = norm(R.y + fd * -.22f + R.x * .10f), in = norm(fd * .60f - R.x * .80f); in = norm(in - N * dot(in, N)); bool gone = p.kickAnim > .55f;
        vec3 h = gone ? S_[1] + fd * .40f + R.x * .22f - V(0, .10f, 0) : S_[1] + fd * (.27f + .02f * sw) + R.x * .05f - V(0, .21f - .008f * br, 0); if (!gone) { Xf D; D.y = N; D.x = in; D.z = cross(D.x, D.y); D.t = h + in * .135f; o.add(M_DISC, D); }
        arm(o, 1, S_[1], h, S_[1] - h + pole(1) * .5f, cross(N, in), gone ? M_PALM : M_FIST, pole(1));
        vec3 a = S_[0], g = mul(TW, V(-.285f + .05f * run, -.08f + .16f * run - .10f * run * sw * fwd, -.08f - .08f * run + sw * fwd * lerpf(.16f, .26f, run))); g = mix(g, mul(TW, V(-.52f, .30f, -.10f)), air * .9f); g = mix(g, mul(TW, V(-.40f, .06f, -.16f)), land);
        vec3 pl = rot(R, V(-(.35f + .4f * air), -.2f, 1)), e = bend(a, g, .28f, FOREARM + .088f, pl); arm(o, -1, a, g, e - g, R.z - R.x * .25f, run > .5f ? M_FIST : M_PALM, pl); return; }
    if (p.weapon == W_KNIFE) {   // a knife in the fist, blade up (gone for a moment after each throw), the other hand out in front
        float q = p.kickAnim > .55f ? 1.0f : 0.0f; Xf K = G; pitchXf(K, .95f); vec3 h = q > 0 ? H.t + look * .46f + G.x * .02f - V(0, .10f, 0) : S_[1] + look * .20f + G.x * .10f + V(0, -.06f + .01f * br, 0); K.t = h + K.z * .085f; scaleXf(K, 1.3f); if (q <= 0) o.add(M_KNIFE, K);
        arm(o, 1, S_[1], h, S_[1] - h + pole(1) * .5f, K.z, q > 0 ? M_PALM : M_FIST, pole(1)); vec3 g = H.t + look * .34f - G.x * .12f - V(0, .20f, 0); arm(o, -1, S_[0], g, S_[0] - g + pole(-1) * .3f, G.y * -1, M_PALM, pole(-1)); return; }
    GunKit k; gunKit(p, G, k, true); for (int i = 0; i < k.n; i++) o.add(k.mesh[i], k.part[i]);   // the hands are sculpted round the grip, so they sit in the gun's own space and only the arms have to find them
    o.add(M_HANDR, k.R); armTo(o, 1, S_[1], mul(k.R, WRIST_R), pole(1)); o.add(k.support ? M_HANDP : M_HANDL, k.L); armTo(o, -1, S_[0], mul(k.L, k.support ? WRIST_P : WRIST_L), pole(-1));
}
