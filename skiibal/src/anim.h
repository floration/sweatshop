// anim.h - how everyone moves. Nothing is keyframed: a pose is a handful of springs pulled about by what's really going on (the
// drift, the turn, how soon the ground arrives, how hard it hit), so it overshoots, settles and blends on its own. The game steps
// the springs, models.h draws what they say, and bullets hit the pose that's drawn. Included by game.h.
#pragma once

struct FootRig { vec3 o, R, U, F; };
// a foot (and its ski) standing on n, pointing along fwd, tips up by pitch, tipped over towards its right by edge
static FootRig footAt(vec3 at, vec3 n, vec3 fwd, float pitch, float edge) {
    vec3 f = norm(fwd - n * dot(fwd, n)), r = cross(n, f), f2 = f * cosf(pitch) + n * sinf(pitch), u = n * cosf(pitch) - f * sinf(pitch), U = u * cosf(edge) + r * sinf(edge); FootRig q = { at, cross(U, f2), U, f2 }; return q;
}
static FootRig mixFoot(const FootRig& a, const FootRig& b, float k) {
    vec3 F = norm(mix(a.F, b.F, k) + V(1e-5f, 0, 0)), u = mix(a.U, b.U, k), U = norm(u - F * dot(u, F) + V(0, 1e-5f, 0)); FootRig q = { mix(a.o, b.o, k), cross(U, F), U, F }; return q;
}
static float onPlane(vec3 n, vec3 d) { return -(n.x * d.x + n.z * d.z) / tmax(n.y, 0.2f); }   // how much higher the slope is, d away

// ---------------------------------------------------------------- you
struct PlayerAnim {
    Spr air, drift, lift, yaw, pitch, edge, side, split, plow, crouch, grab, lean, duck;      // your legs (and how far your head leans)
    Spr gx, gy, gz, gp, gw, gr, raise, saw;                                                   // the gun: position, pitch, yaw, roll, coming up after a switch
    Spr calm, load, shove;                                                                    // carried low when nothing's happening, pulled in for a charged jump, pushed back by whatever's pouring out of it
    float lastVy, lastYaw, lastPitch, lastRec, boltMax, skate, skateK, swapT, flash, idleT, lastU, lastRel, lastSpin; int lastW, fromW, brass; bool was, on;
};
static PlayerAnim PA = {};
static const float SWAPOUT = 0.075f;   // how long the old gun takes to drop out of sight before the new one comes up
// the bolt, 0..1 through its throw (0: not being worked), and what it's made of: the hand goes over, lifts the handle, hauls it back, slams it home, turns it down
static float boltU() { return P.weapon == W_RIFLE && P.boltT > 0 && PA.boltMax > 0 ? clampf(1 - P.boltT / PA.boltMax, 0, 1) : 0.0f; }
static float boltHand(float u) { return smooth(0.02f, 0.17f, u) * (1 - smooth(0.85f, 0.995f, u)); }
static float boltLift(float u) { return smooth(0.16f, 0.27f, u) * (1 - smooth(0.74f, 0.84f, u)); }
static float boltBack(float u) { const float a = clampf((u - 0.27f) / 0.15f, 0, 1), b = clampf((u - 0.55f) / 0.15f, 0, 1); return (1 - (1 - a) * (1 - a) * (1 - a)) * (1 - b * b); }
// empties thrown clear of the gun. They live by the gun, in metres right, up and ahead of your eye, so they leave the port wherever it's drawn
struct Brass { vec3 p, v; float t, a, w; }; static Brass BRASS[24] = {};
static void ejectBrass(vec3 v, float w) { Brass& b = BRASS[PA.brass++ % 24]; b.p = g_port; b.v = v; b.t = 0.7f; b.a = 0; b.w = w; }

static void animPlayer(float dt, const Input& in) {
    PlayerAnim& A = PA; if (!A.on) { A.on = true; A.lastVy = P.vel.y; A.lastYaw = P.lookYaw; A.lastPitch = P.lookPitch; A.lastW = P.weapon; A.was = P.ground; A.raise.x = 1; A.swapT = 1; }
    const bool up = P.crashT <= 0 && !P.dead, air = !P.ground && up, gnd = P.ground && up; const float sp = len(P.vel), spK = tmin(1.0f, sp / 16), t = P.aliveT;
    const vec3 n = groundN(P.pos.x, P.pos.z), fh = V(sinf(P.heading), 0, cosf(P.heading)), right = V(fh.z, 0, -fh.x); const float st = gnd && !P.grind ? in.steer * spK : 0;
    // how soon the ground gets here: the legs reach out for it just before it does
    const float h = tmax(0.0f, P.pos.y - groundH(P.pos.x, P.pos.z)), closing = -dot(P.vel, n), tl = closing > 0.5f ? h * n.y / closing : 9.0f, ready = air ? 1 - smooth(0.10f, 0.36f, tl) : 0.0f, out = air ? smooth(0.04f, 0.26f, P.airT) : 0.0f;
    const bool fl = air && (fabsf(P.flipV) > 1.5f || fabsf(wrapAngle(P.flip)) > 0.5f), gr = air && in.grab && P.airT > 0.08f && !P.stomp;
    const float slope = atanf(onPlane(n, fh)), d = air ? clampf(in.airIn * 0.75f + dot(P.vel, right) / tmax(4.0f, T_AIRDRIFT) * 0.45f, -1.15f, 1.15f) * (1 - 0.6f * ready) : 0.0f, ad = fabsf(d);
    A.air.to(air || !up ? 1.0f : 0.0f, air ? 20.0f : 26.0f, 0.9f, dt); A.drift.to(d, 9, 0.5f, dt); A.lean.to(d * 0.085f, 7, 0.75f, dt); A.grab.to(gr ? 1.0f : 0.0f, 13, 0.7f, dt);
    // knees up once you're off the lip, right up in a flip or a grab, straight down for a stomp
    A.lift.to(!up ? 0.25f : air ? out * (P.stomp ? 0.0f : gr ? 0.60f : fl ? 0.50f : 0.30f + 0.12f * ad) * (1 - 0.9f * ready) : 0.0f, 13, 0.55f, dt);
    // the skis: swung round towards where you're drifting and tipped on edge, with your feet kicked out the other side
    A.yaw.to(air ? (gr ? 0.12f : d * 0.60f) : !up ? 0.5f * sinf(t * 9) : P.grind ? 0.14f * sinf(t * 3.1f) : st * 0.10f, 11, 0.45f, dt); A.edge.to(air ? d * 0.60f : st * 0.55f, 13, 0.55f, dt);
    A.side.to(air ? -d * 0.34f : -st * 0.20f, 10, 0.50f, dt); A.split.to(air ? d * 0.12f + 0.035f * sinf(t * 11) : !up ? 0.5f * sinf(t * 7) : st * 0.17f, 12, 0.5f, dt);
    A.pitch.to(!up ? 0.4f : P.stomp ? slope : lerpf(clampf(P.vel.y * 0.03f, -0.12f, 0.25f) + 0.16f + (gr ? 0.18f : 0.0f), slope, ready), 11, 0.55f, dt); A.plow.to(gnd && in.brake && !P.grind ? 1.0f : 0.0f, 14, 0.7f, dt);
    const float ch = P.charging ? clampf(P.jumpCharge / tmax(0.01f, T_JUMPCHARGE), 0, 1) : 0.0f, dv = P.vel.y - A.lastVy; A.lastVy = P.vel.y;
    if (gnd && !A.was) A.crouch.v += clampf(dv * 0.40f, 0, 4.5f); else A.crouch.v += clampf(dv, -1, 1) * 0.10f;   // the legs take the landing, and every bump
    A.crouch.to(gnd ? 0.10f + 0.07f * fabsf(st) + 0.10f * A.plow.x + 0.24f * ch + (P.grind ? 0.12f : 0.0f) + 0.05f * tmin(1.0f, sp / 35) : 0.03f, 13, 0.45f, dt); A.crouch.x = clampf(A.crouch.x, -0.04f, 0.42f); A.duck.to(ch * 0.15f, 17, 0.6f, dt);
    const bool sk = gnd && !P.grind && !in.brake && sp < T_SKATESPD; A.skateK += ((sk ? 1.0f : 0.0f) - A.skateK) * tmin(1.0f, dt * 6); A.skate += dt * 6.5f;

    // the gun has weight: it trails behind the mouse, floats when you drop, slams down when you land and hangs back from a drift
    float dy = wrapAngle(P.lookYaw - A.lastYaw), dp = P.lookPitch - A.lastPitch; A.lastYaw = P.lookYaw; A.lastPitch = P.lookPitch; if (fabsf(dy) > 0.5f) dy = 0; if (fabsf(dp) > 0.5f) dp = 0;
    A.gw.v -= dy * 2.6f; A.gx.v -= dy * 0.35f; A.gp.v -= dp * 2.2f; A.gy.v -= dp * 0.30f; A.gr.v += dy * 1.6f;
    A.gy.v -= clampf(dv, -12, 12) * 0.075f; A.gp.v += clampf(dv, -12, 12) * 0.12f; if (gnd && !A.was) A.gr.v += (h01((int)(t * 391), 9, 31) < 0.5f ? -1.0f : 1.0f) * clampf(dv, 0, 12) * 0.16f;
    const int w = P.weapon; const bool shot = P.recoil > A.lastRec + (w == W_MINI ? 0.02f : 0.15f); A.lastRec = P.recoil; A.flash *= expf(-dt * 34);
    if (shot && w != W_FLAME && w != W_SAW) { const float k = tmin(1.4f, P.recoil), side = h01((int)(t * 977), 5, 77) - 0.5f; A.flash = 1;
        if (w == W_MINI) { A.gp.v += 0.16f * k; A.gz.v -= 0.20f * k; A.gr.v += side * 0.8f * k; }
        else { A.gp.v += 3.4f * k; A.gz.v -= 1.5f * k; A.gr.v += (side + (side > 0 ? 0.4f : -0.4f)) * 3.4f * k; A.gw.v += side * 1.1f * k; } }
    // swapping: the old one drops away, then the new one whips up from wherever that kind of gun hangs. Heavy ones take their time and swing past
    if (w != A.lastW) { A.fromW = A.lastW; A.swapT = A.swapT < SWAPOUT ? SWAPOUT : 0.0f; A.lastW = w; A.raise.x = 1; A.raise.v = 0; }
    A.swapT = tmin(9.0f, A.swapT + dt); static const float RF[5] = { 25, 19, 21, 24, 21 }, RD[5] = { 0.60f, 0.66f, 0.62f, 0.56f, 0.55f };
    if (A.swapT >= SWAPOUT) A.raise.to(0, RF[w], RD[w], dt); else A.raise.x = 1;
    // the bolt hits its stops, and a magazine (or a rocket) goes in with a thump
    { const float u = boltU(); auto at = [&](float a) { return u > 0 && A.lastU < a && u >= a; };
      if (at(0.20f)) A.gr.v -= 1.1f; if (at(0.40f)) { A.gz.v -= 0.55f; A.gp.v += 0.9f; ejectBrass(V(1.15f + 0.4f * h01((int)(t * 613), 3, 9), 1.35f, -0.25f), 26); } if (at(0.69f)) { A.gz.v += 0.70f; A.gp.v -= 0.9f; } if (at(0.82f)) A.gr.v += 1.2f; A.lastU = u; }
    { const float RT = w == W_RIFLE ? RELOAD_T : WD[w].reload, r = P.reloadT > 0 && RT > 0 ? clampf(1 - P.reloadT / RT, 0.001f, 1) : 0.0f; auto at = [&](float a) { return r > 0 && A.lastRel < a && r >= a; };
      if (at(0.10f)) { A.gp.v -= 0.8f; A.gy.v -= 0.25f; A.gr.v += 0.9f; } if (at(w == W_RPG ? 0.75f : 0.66f)) { A.gy.v += w == W_RPG ? 0.2f : 0.60f; A.gz.v -= w == W_RPG ? 1.0f : 0.1f; A.gp.v += 1.5f; A.gr.v -= 1.2f; } if (w == W_RIFLE && at(0.92f)) { A.gz.v += 0.5f; A.gp.v -= 0.7f; } A.lastRel = r; }
    // the minigun's motor twists it in your hands as it spins up and lets go as it winds down
    if (w == W_MINI) { A.gr.v += clampf(P.mgSpin - A.lastSpin, -0.05f, 0.05f) * 5.5f; const int n = (int)(P.mgBarrel * 0.9549f); if (P.boltT > 0 && P.mgSpin > 0.9f && n != (int)((P.mgBarrel - P.mgSpin * dt * 45) * 0.9549f) && (n & 1)) ejectBrass(V(1.0f + 0.7f * h01(n, 4, 8), 0.7f + 0.7f * h01(n, 6, 2), -0.4f), 30); } A.lastSpin = P.mgSpin;
    const bool pour = (w == W_FLAME && P.recoil > 0.1f && !P.overheat) || (w == W_MINI && P.boltT > 0 && P.mgSpin > 0.9f); A.shove.to(pour ? 1.0f : 0.0f, 16, 0.5f, dt);
    for (auto& b : BRASS) if (b.t > 0) { b.t -= dt; b.v.y -= 6.5f * dt; b.p += b.v * dt; b.a += b.w * dt; }
    // nobody about and nothing fired for a while: you carry it low. The moment anything happens it's back up
    const bool busy = P.recoil > 0.03f || P.boltT > 0 || P.reloadT > 0 || P.switchT > 0 || P.zoom > 0.03f || P.mgSpin > 0.02f || g_atWar || w == W_SAW || !up || in.fire; A.idleT = busy ? 0.0f : A.idleT + dt;
    A.calm.to(A.idleT > 2.2f ? 1.0f : 0.0f, A.idleT > 2.2f ? 5.0f : 24.0f, 0.85f, dt); A.load.to(ch, 17, 0.6f, dt);
    const float hang = air && !gr && !fl && !P.stomp ? out * (1 - ready) : 0.0f;   // weightless over the top of a jump, tucked for the landing
    A.gx.to(-d * 0.035f - st * 0.024f + hang * 0.006f * sinf(t * 2.3f), 11, 0.45f, dt); A.gy.to((gr ? -0.03f : fl ? -0.025f : 0.0f) + hang * (0.014f + 0.007f * sinf(t * 3.1f)) - 0.030f * ready - 0.028f * A.load.x - 0.012f * A.plow.x, 13, 0.38f, dt); A.gz.to((fl || P.stomp ? -0.05f : 0.0f) - 0.022f * A.shove.x - 0.03f * A.load.x, 14, 0.5f, dt);
    A.gp.to((P.stomp ? 0.16f : gr ? 0.10f : fl ? clampf(P.flipV * 0.018f, -0.12f, 0.12f) : 0.05f * hang) + 0.05f * ready - 0.07f * A.load.x - 0.06f * A.plow.x, 14, 0.40f, dt); A.gw.to(d * 0.05f + st * 0.03f, 13, 0.45f, dt); A.gr.to(d * 0.24f + st * 0.17f + (gr ? 0.30f : 0.0f) + 0.05f * hang * sinf(t * 1.9f) - 0.05f * A.load.x, 10, 0.42f, dt);
    A.gx.x = clampf(A.gx.x, -0.12f, 0.12f); A.gy.x = clampf(A.gy.x, -0.14f, 0.10f); A.gp.x = clampf(A.gp.x, -0.35f, 0.35f); A.gw.x = clampf(A.gw.x, -0.25f, 0.25f); A.gr.x = clampf(A.gr.x, -0.7f, 0.7f);
    A.gz.x = clampf(A.gz.x, -0.12f, 0.06f); A.saw.to(P.weapon == W_SAW && P.sawRev > 0.55f ? 1.0f : 0.0f, 15, 0.6f, dt);
    if (P.boltT <= 0) A.boltMax = 0; else if (P.boltT > A.boltMax) A.boltMax = P.boltT;
    A.was = P.ground;
}
// the snow you see is flatter between its corners than the snow you ride: lift the ski till all of it is on top
static void seatSki(FootRig& f, float sc) {
    float d = 0; for (int j = 0; j < 5; j++) { const vec3 p = f.o + f.F * ((-0.75f + 0.42f * j) * sc); d = tmax(d, meshH(p.x, p.z) + 0.030f - p.y); }
    f.o.y += tmin(d, 0.22f * sc);
}
struct BodyPose { vec3 o, R, U, F, hip; float c; FootRig ft[2]; };
static BodyPose playerPose() {
    const PlayerAnim& A = PA; BodyPose q; vec3 F, R, U; playerBasis(F, R, U); { const float a = A.drift.x * 0.20f; const vec3 r0 = R; R = r0 * cosf(a) - U * sinf(a); U = U * cosf(a) + r0 * sinf(a); }
    q.F = F; q.R = R; q.U = U; q.c = A.crouch.x; q.o = P.pos + V(0, 0.92f, 0) - U * 0.90f;   // you turn over round your waist, where the camera does, not round your boots
    q.hip = q.o + U * (0.90f - q.c) - F * 0.06f + R * (A.drift.x * 0.10f);
    const float yaw = P.heading + P.residYaw, k = clampf(A.air.x, 0, 1); const vec3 fh = V(sinf(yaw), 0, cosf(yaw)), rh = V(fh.z, 0, -fh.x), up = V(0, 1, 0); vec3 n = groundN(P.pos.x, P.pos.z); if (P.grind) { vec3 v = norm(P.vel); n = norm(up - v * v.y); }
    for (int i = 0; i < 2; i++) {
        const float s = i ? 1.0f : -1.0f, step = sinf(A.skate + (i ? PI : 0.0f)) * A.skateK, y = A.yaw.x - s * 0.19f * A.plow.x + s * 0.32f * A.skateK - s * 0.34f * A.grab.x;
        // your feet stay side by side across the skis, whichever way the skis point
        const float w = s * ((P.grind ? 0.10f : 0.14f) + 0.15f * A.plow.x + 0.06f * fabsf(A.edge.x) - 0.04f * A.grab.x), ahead = s * A.split.x * 0.5f, cy = cosf(A.yaw.x), sy = sinf(A.yaw.x);
        const float x = w * cy + ahead * sy + A.side.x + s * 0.12f * tmax(0.0f, step), z = 0.10f - w * sy + ahead * cy - 0.10f * step;
        vec3 g = rh * x + fh * (z + 0.10f); g.y = onPlane(n, g) + 0.02f + 0.03f * A.plow.x + 0.10f * tmax(0.0f, -step);
        FootRig a = footAt(P.pos + g, n, fh * cosf(y) + rh * sinf(y), 0, A.edge.x - s * 0.20f * A.plow.x);
        if (!P.grind && k < 0.99f) seatSki(a, 1);
        const FootRig b = footAt(q.o + R * x + F * (z + A.lift.x * 0.75f) + U * (0.02f + A.lift.x * (1 + s * A.drift.x * 0.22f) + (i ? 0.08f * A.grab.x : 0.0f)), U, F * cosf(y) + R * sinf(y), A.pitch.x + s * A.split.x * 0.35f, A.edge.x);
        q.ft[i] = mixFoot(a, b, k);
    }
    return q;
}

#include "rare.h"   // the machines and the animals, who stand on more (or less) than two feet

// ---------------------------------------------------------------- them
static float bodyYaw(const Enemy& e) { return e.heading + (boardsOn(e.type) ? 1.15f : e.type == F_SKATER ? e.spin : 0.0f); }
static float throwSide(const Enemy& e) { return e.type == E_BLOCKER || e.type == F_SHIELD || e.type == F_FLAG ? -1.0f : 1.0f; }   // (the other hand has the sign)
static float windK(const Enemy& e) { return e.windT > 0 ? clampf(1 - e.windT / (isBoss(e.type) ? 0.7f : 0.45f), 0, 1) : 0.0f; }
static void animEnemy(Enemy& e, float dt) {
    if (ownBody(e.type)) { animRare(e, dt); return; }
    EAnim& A = e.an; const bool boss = isBoss(e.type), yeti = runsOn(e.type), planted = standsBy(e.type); const float sp = len(flatv(e.vel)), spK = tmin(1.0f, sp / 20);
    // where you are from the way he's facing (straight behind him he picks a shoulder and sticks to it)
    const vec3 to = P.pos - e.pos; float rel = wrapAngle(atan2f(to.x, to.z) - bodyYaw(e)); { const float was = A.tw.x + A.hd.x; if (fabsf(rel) > 2.4f && fabsf(was) > 0.3f) rel = was > 0 ? fabsf(rel) : -fabsf(rel); }
    const bool look = len(to) < 90 && (g_atWar || planted || sinf(e.anim * 0.7f + e.id * 1.7f) > 0.1f); const float aim = clampf(rel, -1.30f, 1.30f), side = throwSide(e), wk = windK(e);
    A.fol = tmax(0.0f, A.fol - dt); A.slam = tmax(0.0f, A.slam - dt); A.gait += dt * tmin(11.0f, 2.5f + sp * 0.30f + (e.mode == 2 ? 3.0f : 0.0f)); if (A.gait > 200 * PI) A.gait -= 200 * PI;
    // the body coils up away from the throw and whips through it
    float tw = clampf(rel, -0.30f, 0.30f) * (look ? 1.0f : 0.0f) + A.ln.x * 0.6f, pt = 0.12f + 0.16f * spK, cr = 0.07f + 0.02f * sinf(e.anim * 2.3f + e.id) + 0.32f * fabsf(A.ln.x);
    if (planted) { tw = aim * 0.8f; pt = 0.05f; } if (e.air) { pt = 0.20f; cr = 0.04f; if ((e.id & 3) == 3) tw -= 0.5f; }
    if (e.windT > 0) { tw = aim + (yeti ? 0.0f : side * 0.75f * wk); pt = -0.16f * wk; } else if (A.fol > 0) { tw = aim - (yeti ? 0.0f : side * 0.80f); pt = 0.50f; cr += 0.06f; }
    if (e.mode == 1) { if (e.type == E_SNIPER) { tw = aim; pt = 0.14f; cr = 0.20f; } else { pt = -0.12f; cr = 0.20f + 0.04f * sinf(e.anim * 26); } }   // rearing up for a charge
    if (e.mode == 2) { tw = 0; pt = yeti ? 0.62f : 0.72f; cr = 0.27f; }                                                       // and going: head down
    if (e.mode == 3) { pt = 0.45f; cr = 0.36f + 0.03f * sinf(e.anim * 40); } if (e.mode == 4) { pt = -0.25f; cr = 0; } if (A.slam > 0) { pt = 0.95f; cr = 0.34f; }   // the ground pound: squat, stretch, slam
    if (yeti && e.mode == 0 && A.slam <= 0) pt += 0.14f * spK; if (e.burnT > 0) { tw = 0.8f * sinf(e.anim * 7); pt = 0.25f * sinf(e.anim * 5.3f); } { const float f = e.flinch * (boss ? 0.4f : 1.0f); pt -= 0.55f * f; tw += 0.5f * f * ((e.id & 1) ? 1.0f : -1.0f); }
    if (e.type == F_SHIELD) tw = clampf(wrapAngle(e.ta - bodyYaw(e)), -1.5f, 1.5f);
    if (e.type == F_JUMPER && e.air) { pt = 1.15f; tw = 0; cr = -0.02f; } if (e.type == F_SKATER) { tw = 0; if (e.st == 1) { pt = 0; cr = 0.02f; } } if (e.type == F_CURLER && e.st) { pt = 0.62f; cr = 0.24f; tw *= 0.3f; } if (e.type == F_PUPIL) { cr += 0.12f; tw *= 0.4f; } if (e.type == F_SURFER) cr += 0.16f; if (e.type == F_FISHER) { cr = 0.05f; if (e.st == 1) pt = -0.30f; } if (e.lie > 0.05f) { tw = 0; cr = 0.02f; }
    const float dv = e.vel.y - A.lastVy; A.lastVy = e.vel.y; if (A.was && !e.air) A.cr.v += clampf(dv * 0.40f, 0.6f, 4.0f); else A.cr.v += clampf(dv, -1, 1) * 0.12f; A.was = e.air;   // knees take the landing and the bumps
    const float w = boss ? 0.75f : 1.0f; A.tw.to(tw, (e.windT > 0 ? 13.0f : A.fol > 0 ? 24.0f : 8.0f) * w, 0.62f, dt); A.hd.to(look ? clampf(rel - A.tw.x, -1.05f, 1.05f) : 0.25f * sinf(e.anim * 0.9f + e.id), 9 * w, 0.8f, dt);
    A.pt.to(pt, (A.fol > 0 || A.slam > 0 ? 20.0f : 9.0f) * w, 0.6f, dt); A.cr.to(cr, 12 * w, 0.45f, dt); A.cr.x = clampf(A.cr.x, -0.02f, 0.42f); A.ln.to(e.lean, 10, 0.55f, dt); A.air.to(e.air ? 1.0f : 0.0f, e.air ? 8.0f : 18.0f, 0.7f, dt);
}
// o R U F: his upper body, the way models.h builds one (hips to shoulders). hO hR hU hF: the same for his head. bF bR: the way he's going
struct EPose { vec3 o, R, U, F, hO, hR, hU, hF, bF, bR, n, hip, head, chest; float c, air; FootRig ft[2], brd; };
static EPose enemyPose(const Enemy& e) {
    if (ownBody(e.type)) { EPose q = {}; const FootRig g = rareRig(e); Sph s[MAXSPH]; const int n = rareShapes(e, s); q.o = q.hO = e.pos; q.R = q.hR = q.bR = g.R; q.U = q.hU = q.n = g.U; q.F = q.hF = q.bF = g.F; q.chest = q.head = q.hip = s[0].p; for (int i = 0; i < n; i++) if (s[i].head) { q.head = s[i].p; break; } return q; }   // (just enough to aim at)
    EPose q; const EAnim& A = e.an; const float sc = enScale(e.type), yaw = bodyYaw(e), l = A.ln.x, c = A.cr.x, k = clampf(A.air.x, 0, 1); const bool yeti = runsOn(e.type), planted = standsBy(e.type) || e.type == F_PUPIL; const vec3 Y = V(0, 1, 0);
    q.c = c; q.air = k; q.bF = V(sinf(yaw), 0, cosf(yaw)); q.bR = V(q.bF.z, 0, -q.bF.x); q.n = groundN(e.pos.x, e.pos.z); const float run = yeti ? tmin(1.0f, len(flatv(e.vel)) / 10) * (1 - k) : 0.0f;
    // hips in over the skis on the inside of the turn, shoulders staying nearer level
    q.hip = e.pos + ((Y * cosf(l) - q.bR * sinf(l)) * (0.90f - c) + Y * (0.05f * run * fabsf(sinf(A.gait)))) * sc; q.U = norm(Y + q.bF * A.pt.x - q.bR * (l * 0.40f));
    if (e.lie > 0.01f) { q.hip = mix(q.hip, e.pos + (Y * (0.24f + onPlane(q.n, q.bF * -0.35f)) - q.bF * 0.35f) * sc, e.lie); const vec3 flat = norm(q.bF + Y * (onPlane(q.n, q.bF) + 0.22f)); q.U = norm(mix(q.U, flat, e.lie)); }   // flat on his front
    auto facing = [](float a, vec3 up) { vec3 d = V(sinf(a), 0, cosf(a)); return norm(d - up * dot(d, up)); };
    q.F = facing(yaw + A.tw.x, q.U); q.R = cross(q.U, q.F); q.o = q.hip - q.U * ((0.90f - c) * sc);
    const vec3 neck = q.o + (q.U * (1.47f - c) + q.F * 0.06f) * sc; q.hU = norm(mix(q.U, Y, 0.65f)); q.hF = facing(yaw + A.tw.x + A.hd.x, q.hU); q.hR = cross(q.hU, q.hF); q.hO = neck - (q.hU * (1.47f - c) + q.hF * 0.06f) * sc;
    q.head = q.hO + (q.hU * (1.645f - c) + q.hF * 0.07f) * sc; q.chest = q.o + (q.U * (1.22f - c) + q.F * 0.04f) * sc;
    const float vp = clampf(e.vy * 0.03f, -0.35f, 0.25f), edge = -l * 1.1f;
    if (boardsOn(e.type)) { const vec3 hf = V(sinf(e.heading), 0, cosf(e.heading)); FootRig a = footAt(e.pos, q.n, hf, 0, edge); if (k < 0.99f) seatSki(a, 1); const FootRig b =footAt(e.pos + Y * 0.26f, Y, hf + V(hf.z, 0, -hf.x) * ((e.id & 2) ? 0.45f : -0.45f), vp + 0.12f, edge + 0.25f); q.brd = mixFoot(a, b, k);
        for (int i = 0; i < 2; i++) q.ft[i] = footAt(q.brd.o - q.brd.F * (i ? 0.24f : -0.24f) + q.brd.U * 0.02f, q.brd.U, q.bF, 0, 0); return q; }
    q.brd = footAt(e.pos, q.n, q.bF, 0, 0); const int style = e.type == E_KING ? 0 : (int)(e.id & 3);
    for (int i = 0; i < 2; i++) {
        const float s = i ? 1.0f : -1.0f; float x = s * 0.14f, z = -s * l * 0.22f, y = 0, yw = 0, ptc = 0, ex = s * 0.14f, ez = 0.10f, ey = 0.30f, eyw = 0, ep = vp + 0.15f;
        if (yeti) { const float ph = A.gait + (i ? PI : 0.0f); x = s * 0.172f; z = 0.38f * sinf(ph) * run; y = 0.27f * tmax(0.0f, cosf(ph)) * run; ptc = -0.45f * sinf(ph) * run * (cosf(ph) > 0 ? 1.0f : 0.3f); ex = s * 0.24f; ey = 0.24f; ep = -0.4f; }
        else if (planted) { yw = -s * 0.24f; x = s * 0.24f; }                                                                       // stood in a snowplough
        else if (style == 1) { ex = s * 0.34f; eyw = s * 0.40f; ey = 0.12f; }                                                        // spread eagle
        else if (style == 2) { ez = s * 0.40f; ep = s * 0.55f; ey = 0.20f; } else if (style == 3) { eyw = 0.60f; ey = 0.26f; }       // daffy, shifty (and 0: a tuck)
        if (e.type == F_JUMPER) { ex = s * 0.16f; ez = 0.05f; ey = 0.10f; eyw = s * 0.24f; ep = 0.38f; } else if (e.type == F_PUPIL) { yw = -s * 0.34f; x = s * 0.30f; } else if (e.type == F_SKATER) { const float w = sinf(A.gait * 0.6f + (i ? PI : 0.0f)); x = s * 0.10f; z = 0.22f * w; y = 0.10f * tmax(0.0f, -w); }
        vec3 g = (q.bR * x + q.bF * z) * sc; g.y = onPlane(q.n, g) + y * sc;
        FootRig a = footAt(e.pos + g, q.n, q.bF * cosf(yw) + q.bR * sinf(yw), ptc, yeti ? 0.0f : edge); if (!yeti && k < 0.99f) seatSki(a, sc);
        const FootRig b = footAt(e.pos + (q.bR * ex + q.bF * ez + Y * ey) * sc, Y, q.bF * cosf(eyw) + q.bR * sinf(eyw), ep, edge); q.ft[i] = mixFoot(a, b, k);
        if (e.lie > 0.01f) { vec3 o = q.bF * -1.12f + q.bR * (0.22f * s); o.y = onPlane(q.n, o) + 0.10f; q.ft[i] = mixFoot(q.ft[i], footAt(e.pos + o * sc, q.n, q.bR * s - q.bF * 0.35f, 0, 0), e.lie); }   // legs out behind, skis splayed
    }
    return q;
}
// a ray against the pose he's in right now. Distance or 1e9, and whether it's the head
static float hitEnemy(const Enemy& e, vec3 eye, vec3 dir, float headR, bool& head) {
    if (ownBody(e.type)) return hitRare(e, eye, dir, head);
    const float sc = enScale(e.type); head = false; e.part = 3; if (e.type == F_FISHER && e.st == 1) { const vec3 a = e.pos + V(0, 1.5f, 0), b = P.pos + V(0, 0.9f, 0); for (int i = 1; i < 8; i++) { const float t = raySphere(eye, dir, mix(a, b, i / 9.0f), 0.30f); if (t > 1.5f) { e.part = 5; return t; } } }   // his line
    if (raySphere(eye, dir, e.pos + V(0, 1.0f * sc, 0), 1.7f * sc) < 0) return 1e9f;   // nowhere near him
    const EPose q = enemyPose(e); float bt = 1e9f; const float th = raySphere(eye, dir, q.head, headR * sc); if (th >= 0) { bt = th; head = true; e.part = 0; }
    const vec3 at[3] = { mix(e.pos, q.hip, 0.62f), mix(q.hip, q.chest, 0.15f), q.chest }; static const float BR[3] = { 0.34f, 0.38f, 0.36f };
    for (int k = 0; k < 3; k++) { float t = raySphere(eye, dir, at[k], BR[k] * sc); if (t >= 0 && t < bt - 0.15f) { bt = t; head = false; e.part = k + 1; } }
    return bt;
}
