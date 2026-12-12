// player.h - skating physics: rolling, jumping, grinding any rail polyline, wallriding, vents, ramps, spins and the combo.
#pragma once
#include "world.h"

enum { ST_GROUND, ST_AIR, ST_GRIND, ST_WALL };
static const char* stName[4] = { "ROLLING", "AIR", "GRIND", "WALLRIDE" };
struct Player {
    V3 p, v; float yaw, speed; int st;
    Rail rail; float gs, gdir, gspeed, gtime, gdist; V3 gtan;   // grind: distance along the rail, direction (+1/-1)
    float buffer, ignoreT; int ignoreId;                        // grind/wall input buffer, rail we just left
    V3 wn, wt; Obj wobj; float wspeed, wtime, wallIgnoreT; int wallIgnoreId;   // wallride: wall normal, travel tangent
    float groundVy; bool onRamp, boosted; float ventCool;
    float spin;                                                 // yaw turned by input since leaving the ground/rail/wall
    V3 camOff; float dip, roll, pitch, yawOff;
    float bal, balV, balT;                                      // THPS2 balance meter for grinds (left/right) and manuals (up/down): -1..1, past that you bail
    int manual, manQueued; float mtime;                         // 0 none, 1 MANUAL, 2 NOSE MANUAL; queued in the air, starts on landing
    int lastDir; float lastDirT;                                // last up(+1)/down(-1) press, for the up->down / down->up input
} P;
enum { MAN_NONE, MAN_MANUAL, MAN_NOSE };
static const char* manName[3] = { "", "MANUAL", "NOSE MANUAL" };
struct Combo { int mult, pts; std::vector<std::string> tricks; bool active; } C;
static int g_score = 0, g_best = 0, g_lastSpin = 0; static char g_popup[96]; static float g_popupT = 0; static char g_trickFlash[32]; static float g_trickFlashT = 0;
static std::vector<Obj> g_near; static std::vector<Rail> g_rails, g_nearPaths;
static int g_candidate = -1; static bool g_wallCandidate = false;
static const float RADIUS = 0.3f, EYE = 1.55f;

static void resetCombo() { C.mult = 1; C.pts = 0; C.tricks.clear(); C.active = false; }
static void addTrick(const char* name, int pts) {
    C.active = true; C.mult++; C.pts += pts; C.tricks.push_back(name); if (C.tricks.size() > 40) C.tricks.erase(C.tricks.begin());
    snprintf(g_trickFlash, sizeof g_trickFlash, "%s", name); g_trickFlashT = 1.0f;
}
static void bankCombo() {
    if (C.active && C.pts > 0) { int s = C.pts * C.mult; g_score += s; g_best = std::max(g_best, s); snprintf(g_popup, sizeof g_popup, "+%d   (%d x%d)", s, C.pts, C.mult); g_popupT = 2.5f; }
    resetCombo();
}
static int spinHalfTurns() { return (int)((fabsf(P.spin) + 0.5236f) / PI); }   // 30 degrees of slack
static void commitSpin() {
    int n = spinHalfTurns(); if (n >= 1) { char b[16]; snprintf(b, sizeof b, "%d", n * 180); addTrick(b, 100 * n); g_lastSpin = std::max(g_lastSpin, n * 180); }
    P.spin = 0;
}
static void respawn() {
    P = Player(); P.p = g_lv[g_cur].spawn; P.yaw = g_lv[g_cur].spawnYaw; P.st = ST_GROUND; resetCombo();
}

// ---- balance (THPS2 style): the needle keeps tipping further the further it leans, plus some wobble that grows
// the longer you hold it; push the other way to bring it back. Returns true when it tips past the end (bail).
static Rng g_balRng = { 777 };
static void startBalance() { P.bal = (g_balRng.f() < 0.5f ? -1 : 1) * g_balRng.r(0.03f, 0.12f); P.balV = g_balRng.r(-0.25f, 0.25f); P.balT = 0; }
static bool balanceStep(float h, float input) {
    float k = PV(P_BALANCE); P.balT += h;
    if (k <= 0) { P.bal *= expf(-3 * h); P.balV = 0; return false; }
    float diff = k * (1.0f + P.balT * 0.12f);
    P.balV += P.bal * 3.0f * diff * h;                                  // tipping: the further off, the faster it falls
    P.balV += (g_balRng.f() - 0.5f) * 9.0f * diff * h;                  // wobble
    P.balV += input * 4.5f * h;                                         // the player pushing the needle
    P.balV *= expf(-1.2f * h);
    P.bal += P.balV * h;
    return fabsf(P.bal) >= 1.0f;
}
static void bail(const char* what) {
    C.active = false; C.pts = 0; C.mult = 1; C.tricks.clear();
    snprintf(g_popup, sizeof g_popup, "BAILED %s", what); g_popupT = 2.0f;
    P.dip = 0.35f; P.manual = MAN_NONE; P.manQueued = 0; P.bal = 0; P.balV = 0;
}
static void endManual() {   // leaving a manual cleanly (ollie or rolling off an edge): the combo carries on
    if (!P.manual) return;
    C.pts += (int)(P.mtime * 60); P.manual = MAN_NONE; P.bal = 0; P.balV = 0;
}
static void startManual(int kind) {
    P.manual = kind; P.manQueued = 0; P.mtime = 0; startBalance(); addTrick(manName[kind], 100);
}

static float rampH(const Obj& o, float lx) { return o.y1 * clampf((lx + o.hl) / (2 * o.hl), 0, 1); }
static float supportHeight(V3 p, float maxTop, bool* onRamp = nullptr) {
    float h = 0; bool ramp = false;
    for (auto& o : g_near) {
        if (o.kind == K_RAIL || o.kind == K_VENT) continue;
        V3 ax, az; axes(o, ax, az); V3 d = v3(p.x - o.cx, 0, p.z - o.cz); float lx = dot(d, ax), lz = dot(d, az);
        if (fabsf(lx) > o.hl || fabsf(lz) > o.hw) continue;
        if (o.kind == K_RAMP) { float hr = rampH(o, lx); if (hr <= maxTop + 0.35f && hr > h) { h = hr; ramp = true; } }
        else if (o.y1 <= maxTop && o.y1 > h) { h = o.y1; ramp = false; }
    }
    if (onRamp) *onRamp = ramp;
    return h;
}
static void collideWalls(float h) {   // pushes the player out of any box side the feet are below the top of
    for (auto& o : g_near) {
        if (o.kind == K_VENT) continue;
        V3 ax, az; axes(o, ax, az); V3 d = v3(P.p.x - o.cx, 0, P.p.z - o.cz);
        float lx = dot(d, ax), lz = dot(d, az), ex = o.hl + RADIUS, ez = o.hw + RADIUS;
        if (fabsf(lx) >= ex || fabsf(lz) >= ez) continue;
        float top = o.kind == K_RAMP ? rampH(o, lx) : o.y1;
        if (top <= P.p.y + (o.kind == K_RAMP ? 0.37f : 0.02f)) continue;
        float px = ex - fabsf(lx), pz = ez - fabsf(lz); V3 n;
        if (px < pz) { n = ax * (lx < 0 ? -1.0f : 1.0f); P.p = P.p + n * px; } else { n = az * (lz < 0 ? -1.0f : 1.0f); P.p = P.p + n * pz; }
        float vn = dot(P.v, n); if (vn < 0) P.v = P.v - n * vn;
        if (P.st == ST_GROUND) { float fn = dot(fwdOf(P.yaw), n); if (fn < 0) P.speed = std::max(0.0f, P.speed + fn * 40.0f * h); }   // scrape: head-on stops fast, grazing barely slows
    }
}

// ---- grinding
static int findGrind(float* outS) {
    float best = 1e9f, bs = 0; int bi = -1; float range = PV(P_LOCK); V3 vh = flat(P.v);
    for (int ri = 0; ri < (int)g_rails.size(); ri++) {
        const Rail& r = g_rails[ri]; if (P.ignoreT > 0 && r.id == P.ignoreId) continue;
        size_t n = r.p.size(), segs = r.closed ? n : n - 1;
        for (size_t i = 0; i < segs; i++) {
            V3 a = r.p[i], b = r.p[(i + 1) % n], d = b - a; float L2 = d.x * d.x + d.z * d.z; if (L2 < 1e-4f) continue;
            float u = clampf(((P.p.x - a.x) * d.x + (P.p.z - a.z) * d.z) / L2, 0, 1); V3 q = a + d * u;
            float dh = sqrtf((P.p.x - q.x) * (P.p.x - q.x) + (P.p.z - q.z) * (P.p.z - q.z)), dy = q.y - P.p.y;
            if (dh > range || dy < -2.0f || dy > 1.2f) continue;
            float s = r.cum[i] + u * (r.cum[i + 1] - r.cum[i]);
            if (!r.closed && (s < 0.05f || s > r.len - 0.05f)) {   // at the very end only lock when moving onto the rail
                V3 dn = norm(flat(d)); if (dot(vh, dn) * (s < 0.05f ? 1 : -1) <= 0.5f) continue;
            }
            float score = dh + fabsf(dy) * 0.5f;
            if (score < best) { best = score; bi = ri; bs = s; }
        }
    }
    if (bi >= 0 && outS) *outS = bs;
    return bi;
}
static void startGrind(int ri, float s) {
    commitSpin();
    P.rail = g_rails[ri]; V3 pos, T; evalRail(P.rail, s, pos, T);
    V3 vh = flat(P.v), Th = norm(flat(T)); float along = dot(vh, Th), spd = len(vh);
    P.gdir = fabsf(along) > 0.3f ? (along > 0 ? 1.0f : -1.0f) : (dot(fwdOf(P.yaw), Th) >= 0 ? 1.0f : -1.0f);
    P.camOff = P.camOff + (P.p - pos); P.p = pos;
    P.gs = s; P.gspeed = std::max(spd, 2.0f); P.gtime = 0; P.gdist = 0; P.st = ST_GRIND; P.buffer = 0; P.v = v3(0, 0, 0); P.gtan = T;
    P.dip = std::min(0.12f, P.dip + 0.08f); P.manQueued = 0; startBalance();
    addTrick(railName[P.rail.kind], 100);
}
static void endGrind(float vy, float side) {
    V3 pos, T; evalRail(P.rail, P.gs, pos, T); V3 dir = T * P.gdir;
    V3 sidev = norm(v3(dir.z, 0, -dir.x));   // right of travel direction
    P.v = dir * P.gspeed + sidev * side + v3(0, vy, 0);
    C.pts += (int)(P.gdist * 10);
    P.st = ST_AIR; P.ignoreId = P.rail.id; P.ignoreT = 0.3f; P.spin = 0;
}

// ---- wallriding
struct WallHit { Obj o; V3 n, t; float gap; };
static bool findWall(WallHit* out) {
    float best = 1e9f; bool found = false; V3 vh = flat(P.v);
    for (auto& o : g_near) {
        if (!solidBox(o.kind) || o.y1 < P.p.y + 1.0f) continue;
        if (P.wallIgnoreT > 0 && o.id == P.wallIgnoreId) continue;
        V3 ax, az; axes(o, ax, az); V3 d = v3(P.p.x - o.cx, 0, P.p.z - o.cz); float lx = dot(d, ax), lz = dot(d, az);
        struct F { V3 n; float ln, hn, lt, ht; } f[4] = { { ax, lx, o.hl, lz, o.hw }, { ax * -1, -lx, o.hl, lz, o.hw }, { az, lz, o.hw, lx, o.hl }, { az * -1, -lz, o.hw, lx, o.hl } };
        for (auto& fc : f) {
            float gap = fc.ln - fc.hn; if (gap < -0.05f || gap > RADIUS + 1.0f || fabsf(fc.lt) > fc.ht) continue;
            V3 vt = vh - fc.n * dot(vh, fc.n); if (len(vt) < 2.0f) continue;
            if (gap < best) { best = gap; found = true; if (out) { out->o = o; out->n = fc.n; out->t = norm(vt); out->gap = gap; } }
        }
    }
    return found;
}
static void startWall(const WallHit& w) {
    commitSpin();
    P.st = ST_WALL; P.wn = w.n; P.wt = w.t; P.wspeed = len(flat(P.v)); P.v.y = std::max(P.v.y, 3.0f);
    P.p = P.p + w.n * (RADIUS + 0.02f - w.gap); P.wobj = w.o; P.wtime = 0; P.buffer = 0; P.manQueued = 0;
    addTrick("WALLRIDE", 150);
}
static void endWall(float out, float vy) {
    P.v = P.wt * P.wspeed + P.wn * out; P.v.y = vy;
    P.st = ST_AIR; P.wallIgnoreId = P.wobj.id; P.wallIgnoreT = 0.4f; P.spin = 0; C.pts += (int)(P.wtime * 100);
}

static void land(float floor, bool onRamp) {
    P.p.y = floor; P.dip = std::min(0.35f, P.dip + -P.v.y * 0.025f);
    commitSpin();
    if (P.manQueued) startManual(P.manQueued); else bankCombo();   // landing into a manual keeps the combo going
    V3 vh = flat(P.v); float s = len(vh);
    if (s > 0.5f) {   // land facing roughly the way you travel: keep it. Way off (e.g. a 180): revert, the view swings round
        float hd = headingOf(vh), diff = wrapAngle(P.yaw - hd);
        if (fabsf(diff) > 1.0f) { P.yawOff += diff; P.yaw = hd; s *= 0.85f; }
    }
    P.speed = s;
    if (P.boosted && !onRamp) { P.speed = std::min(P.speed, PV(P_PUSH)); P.boosted = false; }
    P.st = ST_GROUND; P.v.y = 0; P.groundVy = 0; P.onRamp = onRamp;
}
static void checkVent() {
    if (P.ventCool > 0) return;
    if (!(P.st == ST_GROUND || (P.st == ST_AIR && P.p.y < 0.6f && P.v.y <= 0.5f))) return;
    for (auto& o : g_near) {
        if (o.kind != K_VENT) continue;
        V3 ax, az; axes(o, ax, az); V3 d = v3(P.p.x - o.cx, 0, P.p.z - o.cz);
        if (fabsf(dot(d, ax)) > o.hl + 0.1f || fabsf(dot(d, az)) > o.hw + 0.1f) continue;
        if (P.st == ST_GROUND) { endManual(); P.v = fwdOf(P.yaw) * P.speed; }
        P.v.y = sqrtf(2 * PV(P_GRAV) * PV(P_VENT)); P.st = ST_AIR; P.spin = 0; P.ventCool = 0.5f; P.buffer = 0;
        addTrick("VENT", 50); return;
    }
}

static void physicsStep(float h, float turnAD, float spinQE, bool brake, bool push, float upDown) {
    float g = PV(P_GRAV), turn = PV(P_TURN) * PI / 180.0f;
    if (P.ignoreT > 0) P.ignoreT -= h; if (P.wallIgnoreT > 0) P.wallIgnoreT -= h; if (P.ventCool > 0) P.ventCool -= h;
    if (P.st == ST_GRIND) {
        V3 pos, T; evalRail(P.rail, P.gs, pos, T);
        P.gspeed += -g * PV(P_RAILGRAV) * T.y * P.gdir * h;                                   // rollercoaster: downhill speeds you up
        if (P.gspeed > 1.0f) P.gspeed = std::max(1.0f, P.gspeed - PV(P_GFRIC) * h - (brake ? PV(P_SPEED) / PV(P_BRAKE) * 0.5f * h : 0));
        if (P.gspeed < 0) { P.gdir = -P.gdir; P.gspeed = -P.gspeed; }                        // didn't make the hill: roll back
        P.gs += P.gdir * P.gspeed * h; P.gtime += h; P.gdist += P.gspeed * h;
        if (!P.rail.closed && (P.gs < 0 || P.gs > P.rail.len)) { P.gs = clampf(P.gs, 0, P.rail.len); evalRail(P.rail, P.gs, P.p, P.gtan); endGrind(1.5f, 0); return; }
        evalRail(P.rail, P.gs, P.p, P.gtan);
        V3 dir = flat(P.gtan * P.gdir); if (len(dir) > 0.1f) P.yaw += wrapAngle(headingOf(dir) - P.yaw) * std::min(1.0f, 12.0f * h);
        if (balanceStep(h, turnAD)) {   // fell off to the side you were leaning
            V3 d3 = P.gtan * P.gdir, side = norm(v3(d3.z, 0, -d3.x)) * (P.bal > 0 ? 1.0f : -1.0f);
            P.v = flat(d3) * (P.gspeed * 0.4f) + side * 2.5f + v3(0, 1.0f, 0);
            P.st = ST_AIR; P.ignoreId = P.rail.id; P.ignoreT = 0.6f; P.spin = 0; P.buffer = 0;
            bail("GRIND");
        }
        return;
    }
    if (P.st == ST_WALL) {
        P.wtime += h; P.v.y -= g * PV(P_WALLGRAV) * h;
        P.p = P.p + P.wt * (P.wspeed * h); P.p.y += P.v.y * h;
        P.yaw += wrapAngle(headingOf(P.wt) - P.yaw) * std::min(1.0f, 10.0f * h);
        const Obj& o = P.wobj; V3 ax, az; axes(o, ax, az); V3 d = v3(P.p.x - o.cx, 0, P.p.z - o.cz);
        bool alongAx = fabsf(dot(P.wn, ax)) > 0.5f; float lt = alongAx ? dot(d, az) : dot(d, ax), ht = alongAx ? o.hw : o.hl;
        bool onWall = fabsf(lt) <= ht + 0.2f && P.p.y < o.y1 - 0.1f;
        bool onTop = false; float floor = supportHeight(P.p, P.p.y + 0.02f, &onTop);
        if (P.p.y <= floor && P.v.y <= 0) { land(floor, onTop); return; }
        if (!onWall || P.wtime > PV(P_WALLTIME)) endWall(1.5f, P.v.y);
        return;
    }
    if (P.st == ST_GROUND) {
        P.yaw += turn * turnAD * h;
        if (P.manual) {   // W/S are the balance keys now, not push/brake
            brake = push = false; P.mtime += h;
            if (balanceStep(h, upDown)) { bail(P.manual == MAN_NOSE ? "NOSE MANUAL" : "MANUAL"); P.speed *= 0.35f; }
        }
        float target = push ? PV(P_PUSH) : PV(P_SPEED);
        if (brake) P.speed = std::max(0.0f, P.speed - PV(P_SPEED) / PV(P_BRAKE) * h);
        else if (P.onRamp) { float rt = PV(P_SPEED) * PV(P_RAMPBOOST); if (P.speed < rt) P.speed = std::min(rt, P.speed + 30.0f * h); P.boosted = true; }
        else if (P.boosted) { P.speed = std::min(P.speed, PV(P_PUSH)); P.boosted = false; }   // rolled off the ramp back onto the ground
        else if (P.speed < target) P.speed = std::min(target, P.speed + PV(P_SPEED) / PV(P_ACCEL) * h);
        else P.speed = std::max(target, P.speed - PV(P_ROLLFRIC) * h);
        V3 f = fwdOf(P.yaw); P.v = f * P.speed; P.v.y = 0;
        P.p = P.p + P.v * h;
        collideWalls(h);
        bool onRamp = false; float floor = supportHeight(P.p, P.p.y + 0.05f, &onRamp);
        if (floor < P.p.y - 0.08f) { endManual(); P.st = ST_AIR; P.v = fwdOf(P.yaw) * P.speed; P.v.y = std::max(0.0f, P.groundVy); P.spin = 0; P.onRamp = false; }
        else { P.groundVy = onRamp ? clampf((floor - P.p.y) / h, -P.speed, P.speed * 0.8f) : 0; P.p.y = floor; P.onRamp = onRamp; }
        checkVent();
        return;
    }
    // air
    float dy = turn * (turnAD + spinQE * PV(P_SPINMULT)) * h; P.yaw += dy; P.spin += dy;
    float a = turn * turnAD * h * PV(P_AIRSTEER), ca = cosf(a), sa = sinf(a);
    float vx = P.v.x * ca + P.v.z * sa, vz = -P.v.x * sa + P.v.z * ca; P.v.x = vx; P.v.z = vz;
    P.v.y -= g * h;
    float prevY = P.p.y;
    P.p = P.p + P.v * h;
    bool onRamp = false; float floor = supportHeight(P.p, prevY + 0.02f, &onRamp);
    if (P.p.y <= floor && P.v.y <= 0) { land(floor, onRamp); return; }
    collideWalls(h);
    checkVent();
}

// one frame of skating: input -> substeps -> camera smoothing
static void updateSkater(float dt, float time, bool jumpPressed, bool upPressed, bool downPressed, bool arrowsFree) {
    float turnAD = (g_down['D'] ? 1.0f : 0.0f) - (g_down['A'] ? 1.0f : 0.0f);
    float spinQE = (g_down['E'] ? 1.0f : 0.0f) - (g_down['Q'] ? 1.0f : 0.0f);
    bool upHeld = g_down['W'] || (arrowsFree && g_down[VK_UP]), downHeld = g_down['S'] || (arrowsFree && g_down[VK_DOWN]);
    bool brake = downHeld, push = upHeld; float upDown = (upHeld ? 1.0f : 0.0f) - (downHeld ? 1.0f : 0.0f);
    // in the air: up->down = manual, down->up = nose manual, queued until you land
    if ((upPressed || downPressed) && P.st == ST_AIR) {
        int d = upPressed ? 1 : -1;
        if (P.lastDir == -d && time - P.lastDirT < 0.45f) {
            int kind = d < 0 ? MAN_MANUAL : MAN_NOSE; P.lastDir = 0;
            P.manQueued = kind; snprintf(g_trickFlash, sizeof g_trickFlash, "%s READY", manName[kind]); g_trickFlashT = 0.8f;
        } else { P.lastDir = d; P.lastDirT = time; }
    }
    gather(P.p.x, P.p.z, 1, g_near, g_nearPaths);
    g_rails = g_nearPaths; for (auto& o : g_near) edgesOf(o, g_rails);
    if (jumpPressed) {
        if (P.st == ST_GROUND) { endManual(); P.v = fwdOf(P.yaw) * P.speed; P.v.y = sqrtf(2 * PV(P_GRAV) * PV(P_JUMP)) + std::max(0.0f, P.groundVy); P.st = ST_AIR; P.buffer = 0; P.spin = 0; P.onRamp = false; }
        else if (P.st == ST_AIR) P.buffer = 0.3f;   // grind or wallride: now, or as soon as something is in range
        else if (P.st == ST_GRIND) endGrind(sqrtf(2 * PV(P_GRAV) * PV(P_HOP)), turnAD * 3.0f);
        else if (P.st == ST_WALL) {
            float vy = sqrtf(2 * PV(P_GRAV) * PV(P_JUMP));
            // no turn held: up along the wall, keeping your speed, drifting off it only a hair (0.35 m/s) so you
            // don't scrape into it but are still within grind lock range of the roof edge at the top of the jump
            if (turnAD == 0) endWall(0.35f, vy);
            else endWall(5.0f, vy);                                                      // turn held: kick away from the wall
        }
    }
    int steps = std::max(1, (int)ceilf(dt / (1.0f / 240.0f))); float h = dt / steps;
    for (int i = 0; i < steps; i++) {
        if (P.st == ST_AIR && P.buffer > 0) {
            float s; int ri = findGrind(&s); WallHit w;
            if (ri >= 0) startGrind(ri, s);
            else if (findWall(&w)) startWall(w);
        }
        physicsStep(h, turnAD, spinQE, brake, push, upDown);
    }
    if (P.buffer > 0) P.buffer -= dt;
    if (P.st == ST_GROUND && C.active && !P.manual) bankCombo();
    g_candidate = -1; g_wallCandidate = false;
    if (P.st == ST_AIR) { int i = findGrind(0); if (i >= 0) g_candidate = g_rails[i].id; else g_wallCandidate = findWall(0); }
    float k = expf(-12.0f * dt); P.camOff = P.camOff * k; P.dip *= expf(-7.0f * dt); P.yawOff *= expf(-9.0f * dt);
    float rollT = 0, pitchT = 0;
    if (P.st == ST_GRIND) { rollT = P.bal * 0.35f + sinf(time * 7.0f) * 0.015f; pitchT = asinf(clampf(P.gtan.y * P.gdir, -1, 1)) * 0.7f; }
    else if (P.st == ST_GROUND) {
        rollT = -turnAD * 0.035f * std::min(1.0f, P.speed / 8.0f); if (P.onRamp) pitchT = atanf(P.groundVy / std::max(P.speed, 1.0f)) * 0.6f;
        if (P.manual) pitchT += (P.manual == MAN_MANUAL ? 0.12f : -0.12f) - P.bal * 0.22f;   // tipping forward = nose down
    }
    else if (P.st == ST_WALL) rollT = dot(P.wn, rightOf(P.yaw)) * 0.25f;
    else pitchT = clampf(P.v.y * 0.015f, -0.2f, 0.12f);
    P.roll = lerpf(P.roll, rollT, std::min(1.0f, 8.0f * dt)); P.pitch = lerpf(P.pitch, pitchT, std::min(1.0f, 6.0f * dt));
    if (P.p.y < -50 || !std::isfinite(P.p.x) || !std::isfinite(P.p.y)) respawn();
    if (g_popupT > 0) g_popupT -= dt; if (g_trickFlashT > 0) g_trickFlashT -= dt;
}
