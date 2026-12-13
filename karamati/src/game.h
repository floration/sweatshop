// game.h - the sticky ball, the endless world around it, and everything drawn each frame.
// The world has no edges and no end: things are spawned in a ring ahead of you, sized around your own size, and
// dropped once they are far behind or too small to matter. Everything you touch that is smaller than you sticks.
#pragma once
#include "catalog.h"
#include "render.h"
#include "font.h"

static const double K_GROW = 0.3;     // how much of a thing's volume becomes ball
static const float PICK = 1.0f;       // things whose biggest side is under PICK ball radii stick
static const float CORE = 0.84f;      // the candy core is drawn smaller than the ball; the stuck things make up the rest

struct Obj { int type; u32 seed; vec3 pos; float yaw, scale; vec3 vel; float phase, noPick, wanderT, walkYaw, spin; bool air, idle; };
struct Stuck { int type; u32 seed; float scale; Xf local; float dist; };
struct Bit { vec3 p, v; float life, size; vec3 col; };
struct Popup { std::string text; vec3 col; float t; };
struct Input { float steer, throttle; bool boost; };
struct Zone { u32 gA, gB, top, hor; };
static const Zone ZONES[] = {
    { 0x9BE8A8, 0xCBF5C4, 0x6EC8FF, 0xFFE4F2 }, { 0xFFC8A0, 0xFFE6CC, 0x9A8CFF, 0xFFF0D8 }, { 0xC8B0FF, 0xE6DAFF, 0xFF8CC8, 0xFFF0FA },
    { 0xFFE680, 0xFFF4C0, 0x5ED0E8, 0xF0FFF4 }, { 0xFFA8D0, 0xFFD6E8, 0x7A6CFF, 0xFFE8F8 }, { 0x8CE0E0, 0xCFF5F0, 0xFF9A6C, 0xFFF4E0 },
    { 0x6A58B0, 0x8470C8, 0x1A1050, 0x8A6AC0 }, { 0x4A70B0, 0x6A90D0, 0x101838, 0x7080C8 } };
static const int NZONE_DAY = 6;
static const char* QUIPS[] = { "look at you go!", "it's getting chunky!", "bigger! BIGGER!", "the neighbours are worried.", "mum would be so proud.",
    "lumpy, sticky glory!", "nothing is safe.", "keep on rollin'!", "that's a lot of stuff!", "is it lunch yet?", "the world feels smaller.",
    "roll-tastic!", "unstoppable!", "squish squash!", "everything must go!", "what a beautiful mess." };

static std::string fmtNum(double v) {   // 1234567 -> "1,234,567"
    char b[64]; snprintf(b, sizeof b, "%.0f", v); std::string s = b, o; int n = (int)s.size();
    for (int i = 0; i < n; i++) { o += s[i]; int left = n - 1 - i; if (left > 0 && left % 3 == 0) o += ','; } return o;
}
static std::string fmtSize(double d) {
    char b[96];
    if (d < 0.01) snprintf(b, sizeof b, "%d mm", (int)(d * 1000 + 0.5));
    else if (d < 1) { int mm = (int)(d * 1000 + 0.5); snprintf(b, sizeof b, "%d cm %d mm", mm / 10, mm % 10); }
    else if (d < 1000) { int cm = (int)(d * 100 + 0.5); snprintf(b, sizeof b, "%d m %d cm", cm / 100, cm % 100); }
    else if (d < 1e6) { int m = (int)(d + 0.5); snprintf(b, sizeof b, "%d km %d m", m / 1000, m % 1000); }
    else if (d < 1.5e11 * 0.3) return fmtNum(d / 1000) + " km";
    else if (d < 9.46e15 * 0.1) snprintf(b, sizeof b, "%.2f AU", d / 1.496e11);
    else { double ly = d / 9.4607e15; if (ly < 1e3) snprintf(b, sizeof b, "%.2f light years", ly); else if (ly < 1e6) snprintf(b, sizeof b, "%.1f thousand ly", ly / 1e3); else if (ly < 1e9) snprintf(b, sizeof b, "%.1f million ly", ly / 1e6); else if (ly < 1e12) snprintf(b, sizeof b, "%.1f billion ly", ly / 1e9); else snprintf(b, sizeof b, "%.2e ly", ly); }
    return b;
}
static double milestone(int i) { static const double m[3] = { 2, 5, 10 }; return m[i % 3] * pow(10.0, i / 3) * 0.1; }

struct Game {
    Audio* au = 0;
    int lastHit = -1, hitFrames = 0; float contactT = -100; vec3 contactN = { 1, 0, 0 };
    vec3 pos, vel; Xf R; double vol; float r, rPrev, heading, camYaw, boostT, boostCd, stunT, shake, rollDist, time, dist, bannerT, zoneBlend, popTimer, bestD, hintT;
    int things, mileIdx, zone, prevZone, popNote; std::string banner, banner2;
    std::vector<Obj> objs; std::vector<Stuck> stuck; std::vector<Bit> bits; std::vector<Popup> pops;
    enum Mode { TITLE, PLAY, PAUSE } mode = TITLE; bool autoplay = true; float modeT = 0;
    vec3 camPos, camF, camR, camU;

    float startR() const { return 0.05f; }
    void reset() {
        pos = V(0, startR(), 0); vel = V(0, 0, 0); R = xfIdent(); r = rPrev = startR(); vol = (double)r * r * r; heading = camYaw = 0; boostT = boostCd = stunT = shake = rollDist = 0;
        time = 0; dist = 0; bannerT = 0; things = 0; mileIdx = 0; while (milestone(mileIdx) <= 2 * r + 1e-6) mileIdx++; zone = prevZone = 0; zoneBlend = 1; popTimer = 9; popNote = 0; hintT = 0;
        objs.clear(); stuck.clear(); bits.clear(); pops.clear(); banner.clear();
        fill();
    }
    vec3 fwd() const { return V(sinf(heading), 0, cosf(heading)); }

    // ---------------- spawning
    int pickType(float target, float& scale) {
        static std::vector<int> cand; cand.clear();
        for (size_t i = 0; i < g_types.size(); i++) if (fabsf(logf(g_types[i].size / target)) < 0.8f) cand.push_back((int)i);
        if (!cand.empty()) { int t = cand[rndi((int)cand.size())]; scale = g_types[t].size * rnd(0.85f, 1.18f); return t; }
        int t = rndi((int)g_types.size()); scale = target * rnd(0.85f, 1.18f); return t;
    }
    void spawnGroup(float dmin, float dmax, bool front) {
        float a = front ? heading + (rnd() + rnd() + rnd() - 1.5f) * 1.6f : rnd(0, 2 * PI), d = rnd(dmin, dmax);
        vec3 c = pos + V(sinf(a), 0, cosf(a)) * d; c.y = 0;
        float u = rnd(), lr = u < 0.8f ? rnd(-3.4f, -0.05f) : rnd(0.05f, 1.9f), target = r * powf(2.0f, lr);
        float scale; int t = pickType(target, scale); const ObjType& T = g_types[t];
        int n = 1; if (scale < r * 0.45f) n = 1 + rndi(5); else if (scale < r) n = 1 + rndi(3); if (T.flags & F_WALK) n = 2 + rndi(3); if (T.flags & F_FLOAT) n = 1;
        float spread = scale * 1.6f * sqrtf((float)n) + scale;
        bool line = rnd() < 0.25f; float la = rnd(0, 2 * PI);
        for (int i = 0; i < n; i++) {
            Obj o; o.type = t; o.seed = rnd32(g_rng); o.scale = scale * rnd(0.9f, 1.1f); o.yaw = rnd(0, 2 * PI); o.vel = V(0, 0, 0); o.phase = rnd(0, 10); o.noPick = 0; o.wanderT = rnd(0, 3); o.walkYaw = rnd(0, 2 * PI); o.spin = 0; o.air = false; o.idle = false;
            vec3 off = line ? V(cosf(la), 0, sinf(la)) * ((i - n * 0.5f) * scale * 1.5f) : V(rnd(-1, 1), 0, rnd(-1, 1)) * spread;
            o.pos = c + off; o.pos.y = (T.flags & F_FLOAT) ? o.scale * rnd(0.1f, 0.6f) : 0;
            if (line) o.yaw = la;
            vec3 dd = o.pos - pos; dd.y = 0; if (len(dd) < r * 2.5f + o.scale) continue;
            objs.push_back(o);
        }
    }
    int relevantCount() const { int n = 0; float R2 = r * 44 * r * 44; for (const Obj& o : objs) { if (o.scale < r * 0.06f) continue; vec3 d = o.pos - pos; if (d.x * d.x + d.z * d.z < R2) n++; } return n; }
    int TARGET() const { return 640; }
    void fill() { for (int k = 0; k < 2000 && relevantCount() < TARGET(); k++) spawnGroup(r * 2.5f, r * 42, false); }

    // ---------------- feedback
    void popup(const std::string& s, vec3 c) { Popup p; p.text = s; p.col = c; p.t = 0; pops.push_back(p); if (pops.size() > 5) pops.erase(pops.begin()); }
    static std::string nameOf(const Obj& o) {
        const ObjType& T = g_types[o.type]; float k = o.scale / T.size; std::string pre;
        if (k > 1e12f) pre = "omniversal "; else if (k > 1e6f) pre = "cosmic "; else if (k > 1000) pre = "colossal "; else if (k > 30) pre = "giant "; else if (k > 3) pre = "big "; else if (k < 0.33f) pre = "teeny ";
        return pre + T.name;
    }
    void sfx(int id, float g, float rate = 1, float pan = 0) { if (au && mode != TITLE) au->play(id, g, rate, pan); }

    void pick(size_t i) {
        Obj o = objs[i]; objs[i] = objs.back(); objs.pop_back();
        const ObjType& T = g_types[o.type];
        Xf ori = xfYaw(o.yaw, V(0, 0, 0));
        vec3 cen = o.pos + V(0, T.height * 0.5f * o.scale, 0);
        vec3 dir = norm(cen - pos);
        float dd = r * CORE * 0.97f + o.scale * 0.12f;
        Xf W = ori; W.x = W.x * o.scale; W.y = W.y * o.scale; W.z = W.z * o.scale;
        W.t = pos + dir * dd - rot(W, V(0, T.height * 0.5f, 0));
        Stuck s; s.type = o.type; s.seed = o.seed; s.scale = o.scale; s.dist = dd;
        s.local.x = rotT(R, W.x); s.local.y = rotT(R, W.y); s.local.z = rotT(R, W.z); s.local.t = rotT(R, W.t - pos);
        stuck.push_back(s);
        vol += K_GROW * (double)o.scale * o.scale * o.scale; things++;
        // music: chained pickups climb the scale
        static const int PENTA[5] = { 0, 2, 4, 7, 9 };
        if (popTimer > 0.7f) popNote = 0; else popNote = tmin(popNote + 1, 12); popTimer = 0;
        float semi = PENTA[popNote % 5] + 12.0f * (popNote / 5) - 5 + (o.scale > r * 0.5f ? -12 : 0);
        float rate = powf(2.0f, semi / 12.0f) * 1.0f; float pan = clampf(dot(cen - camPos, camR) / (r * 4), -0.8f, 0.8f);
        sfx(o.scale > r * 0.55f ? S_GULP : S_POP, 0.5f, rate, pan);
        if (T.snd != S_POP && T.snd != S_THUD) sfx(T.snd, 0.45f, rnd(0.9f, 1.15f), pan);
        for (int k = 0; k < 6; k++) { Bit b; b.p = cen; b.v = (V(rnd(-1, 1), rnd(0.3f, 1.4f), rnd(-1, 1))) * (r * 3); b.life = rnd(0.4f, 0.8f); b.size = r * rnd(0.05f, 0.1f); b.col = rgb(PALETTE[rndi(NPAL)]); bits.push_back(b); }
        popup(nameOf(o), partColor(1, o.seed));
    }
    void knockOff(int n, vec3 away) {
        for (int k = 0; k < n && !stuck.empty(); k++) {
            int i = (int)stuck.size() - 1 - rndi(tmin(30, (int)stuck.size())); Stuck s = stuck[i]; stuck.erase(stuck.begin() + i);
            vec3 c = pos + rot(R, s.local.t + V(0, 0, 0)); vec3 out = norm(c - pos);
            Obj o; o.type = s.type; o.seed = s.seed; o.scale = s.scale; o.yaw = rnd(0, 2 * PI); o.pos = c; o.pos.y = tmax(c.y, 0.0f);
            o.vel = (norm(out + away) * 3.5f + V(0, 5, 0)) * r * rnd(0.7f, 1.2f); o.phase = 0; o.noPick = 1.2f; o.wanderT = 1; o.walkYaw = 0; o.spin = rnd(-12, 12); o.air = true; o.idle = false;
            objs.push_back(o);
            vol -= K_GROW * 0.8 * (double)s.scale * s.scale * s.scale; double mn = (double)startR() * startR() * startR(); if (vol < mn) vol = mn;
            sfx(S_PLINK, 0.25f, rnd(0.8f, 1.3f));
        }
    }

    // ---------------- simulation
    void autopilot(Input& in) {
        in.steer = 0; in.throttle = 1; in.boost = false; vec3 f = fwd(); float best = 1e30f; vec3 goal = pos + f * r * 5; bool danger = false; float dangerSide = 0;
        for (const Obj& o : objs) {
            vec3 d = o.pos - pos; d.y = 0; float dl = len(d); if (dl > r * 16 || dl < 1e-6f) continue; float ca = dot(d * (1 / dl), f);
            if (o.scale < r * PICK * 0.95f) { if (ca < 0.2f) continue; float score = dl * (1.6f - ca) / tmax(o.scale / r, 0.05f); if (score < best) { best = score; goal = o.pos; } }
            else if (dl < r * 3.5f + o.scale && ca > 0.6f) { danger = true; dangerSide = dot(d, V(f.z, 0, -f.x)) > 0 ? 1.0f : -1.0f; }
        }
        vec3 g = goal - pos; float want = atan2f(g.x, g.z); float diff = wrapAngle(want - heading); in.steer = clampf(diff * 2.5f, -1, 1);
        if (fabsf(diff) > 0.7f && len(g) < r * 5) in.throttle = -0.8f;   // slow down to turn, or it orbits its target forever
        if (popTimer > 6) { in.steer = sinf(time * 0.3f) * 0.6f; in.throttle = 1; }
        if (time - contactT < 0.6f) { float away = atan2f(contactN.x, contactN.z); in.steer = clampf(wrapAngle(away - heading) * 3, -1, 1); in.throttle = 0.5f; }
        if (danger) in.steer = dangerSide > 0 ? -1.0f : 1.0f;
        if (stunT > 0) in.throttle = -1;
    }
    void update(float dt, Input in) {
        time += dt; modeT += dt; popTimer += dt; hintT += dt;
        if (mode == PAUSE) return;
        if (autoplay) autopilot(in);
        // ball
        float turn = 2.3f * (stunT > 0 ? 0.35f : 1.0f); heading = wrapAngle(heading + in.steer * turn * dt);
        if (in.boost && boostCd <= 0) { boostT = 0.55f; boostCd = 2.0f; sfx(S_WHOOSH, 0.6f); }
        boostT -= dt; boostCd -= dt; stunT -= dt; shake = tmax(0.0f, shake - dt * 2);
        vec3 f = fwd(); float th = clampf(in.throttle, -1, 1);
        float sp = r * (th >= 0 ? lerpf(2.7f, 5.4f, th) : lerpf(2.7f, 0.3f, -th)); if (boostT > 0) sp = r * 10;
        float k = stunT > 0 ? 0.5f : (boostT > 0 ? 6.0f : 3.0f); float a = 1 - expf(-k * dt);
        if (stunT <= 0) { vel.x += (f.x * sp - vel.x) * a; vel.z += (f.z * sp - vel.z) * a; } else { vel.x *= 1 - a * 0.3f; vel.z *= 1 - a * 0.3f; }
        vel.y -= r * 30 * dt; pos += vel * dt;
        if (pos.y < r) { pos.y = r; vel.y = vel.y < -r * 3 ? -vel.y * 0.3f : 0; }
        vec3 hv = V(vel.x, 0, vel.z); float hs = len(hv);
        if (hs > 1e-9f) { vec3 ax = norm(cross(V(0, 1, 0), hv)); float ang = hs * dt / r; R.x = rotAxis(R.x, ax, ang); R.y = rotAxis(R.y, ax, ang); R.z = rotAxis(R.z, ax, ang); orthonormalize(R); }
        dist += hs * dt; rollDist += hs * dt;
        float rt = (float)cbrt(vol); r = r + (rt - r) * (1 - expf(-5 * dt));
        // camera follows the heading lazily
        camYaw = camYaw + wrapAngle(heading - camYaw) * (1 - expf(-3.2f * dt));
        // things
        float far2 = (r * 52) * (r * 52); float tiny = r * 0.02f; float g = r * 25;
        for (size_t i = 0; i < objs.size();) {
            Obj& o = objs[i]; const ObjType& T = g_types[o.type];
            vec3 d = o.pos - pos; float h2 = d.x * d.x + d.z * d.z;
            if (h2 > far2 || (o.scale < tiny && h2 > r * r * 9)) { objs[i] = objs.back(); objs.pop_back(); continue; }
            o.noPick -= dt; o.phase += dt;
            if (o.air) { o.vel.y -= g * dt; o.pos += o.vel * dt; o.yaw += o.spin * dt; if (o.pos.y <= 0) { o.pos.y = 0; o.air = false; o.vel = V(0, 0, 0); } }
            else if (T.flags & F_WALK) {
                bool canPick = o.scale < r * PICK; float spd;
                if (canPick && h2 < r * r * 49) { o.walkYaw = atan2f(d.x, d.z); spd = tmin(o.scale * 3.0f, r * 1.7f); o.idle = false; }
                else { o.wanderT -= dt; if (o.wanderT < 0) { o.wanderT = rnd(1, 4); o.walkYaw = rnd(0, 2 * PI); o.idle = rnd() < 0.3f; } spd = o.idle ? 0 : o.scale * 0.7f; }
                vec3 md = V(sinf(o.walkYaw), 0, cosf(o.walkYaw)); o.pos += md * (spd * dt);
                float want = (T.flags & F_FACEZ) ? atan2f(md.x, md.z) : atan2f(-md.z, md.x); o.yaw = o.yaw + wrapAngle(want - o.yaw) * (1 - expf(-8 * dt));
                if (spd > 0) o.spin += dt * spd / o.scale * 6; // walk cycle
            }
            if (T.flags & F_SPIN) o.yaw += dt * 0.2f;
            // touch: sphere against the thing's upright box
            vec3 lc = pos - o.pos; float cy = cosf(o.yaw), sy = sinf(o.yaw);
            vec3 ax = V(cy, 0, -sy), az = V(sy, 0, cy); float lx = dot(lc, ax), lz = dot(lc, az), ly = lc.y;
            float hx = T.hx * o.scale, hz = T.hz * o.scale, hh = T.height * o.scale;
            float qy = clampf(ly, 0, hh), tp = lerpf(1.0f, T.taper, qy / tmax(hh, 1e-20f)); hx *= tp; hz *= tp;   // cones and lumps narrow toward the top
            float qx = clampf(lx, -hx, hx), qz = clampf(lz, -hz, hz);
            vec3 dl = V(lx - qx, ly - qy, lz - qz); float dd = len(dl);
            if (dd < r) {
                if (o.scale < r * PICK && o.noPick <= 0) { pick(i); continue; }
                if (o.scale >= r * PICK) {
                    lastHit = o.type; hitFrames++; contactT = time;
                    vec3 nl = dd > 1e-9f ? dl * (1 / dd) : V(1, 0, 0); vec3 n = ax * nl.x + V(0, nl.y, 0) + az * nl.z;
                    if (n.y > 0.7f) { pos += n * (r - dd); if (vel.y < 0) vel.y = 0; }
                    else { vec3 nh = norm(V(n.x, 0, n.z)); contactN = nh; pos += nh * (r - dd + r * 0.01f); float vn = dot(vel, nh);
                        if (vn < 0) { vel -= nh * (vn * 1.6f); float hit = -vn / r;
                            if (hit > 1.2f) { sfx(o.scale > r * 4 ? S_THUD : S_BOING, clampf(hit / 6, 0.2f, 0.8f), rnd(0.9f, 1.1f)); stunT = 0.25f; shake = tmin(1.0f, hit / 8); if (T.snd == S_MOO || T.snd == S_YELP || T.snd == S_MEOW) sfx(T.snd, 0.4f); }
                            if (hit > 3.2f) knockOff(1 + (int)((hit - 3) / 2), nh); } }
                }
            }
            i++;
        }
        // stuck things ride outward with the growing ball, but slower, so they slowly sink into the core
        float dr = r - rPrev; rPrev = r;
        for (size_t i = 0; i < stuck.size();) { Stuck& s = stuck[i];
            if (dr != 0) { float lt = len(s.local.t); if (lt > 1e-20f) { float m = dr * 0.7f; s.local.t = s.local.t * ((lt + m) / lt); s.dist += m; } }
            if (s.dist + s.scale * 0.5f < r * CORE * 0.98f) { stuck[i] = stuck.back(); stuck.pop_back(); } else i++; }
        if (stuck.size() > 1100) stuck.erase(stuck.begin(), stuck.begin() + (stuck.size() - 1100));
        // keep the world full ahead
        for (int k = 0; k < 40 && relevantCount() < TARGET(); k++) spawnGroup(r * 34, r * 46, true);
        for (size_t i = 0; i < bits.size();) { Bit& b = bits[i]; b.life -= dt; b.v.y -= r * 12 * dt; b.p += b.v * dt; if (b.life <= 0) { bits[i] = bits.back(); bits.pop_back(); } else i++; }
        for (Popup& p : pops) p.t += dt; while (!pops.empty() && pops[0].t > 3.5f) pops.erase(pops.begin());
        // milestones
        if (2 * r >= milestone(mileIdx)) {
            double m = milestone(mileIdx); mileIdx++;
            static const char* WOW[] = { "WOWEE!", "OH MY!", "HOORAY!", "YAHOO!", "SUPER!", "GOOD GRIEF!", "HOT DOG!", "ZOWIE!" };
            banner = std::string(WOW[rndi(8)]) + " " + fmtSize(m) + "!"; banner2 = QUIPS[rndi(sizeof QUIPS / sizeof QUIPS[0])]; bannerT = 0.0001f;
            prevZone = zone; zone = (2 * r > 2e7f) ? NZONE_DAY + (mileIdx & 1) : mileIdx % NZONE_DAY; zoneBlend = 0; sfx(S_FANFARE, 0.6f);
        }
        if (bannerT > 0) { bannerT += dt; if (bannerT > 4) bannerT = 0; }
        zoneBlend = tmin(1.0f, zoneBlend + dt / 2.5f);
        if (mode == PLAY && 2 * r > bestD) bestD = 2 * r;
        if (au) { au->roll = mode == PLAY ? clampf(hs / (r * 6), 0, 1) : 0; au->rollPitch = 1; }
        // keep the numbers small: shift the whole world back under the ball now and then
        if (fabsf(pos.x) > r * 1500 || fabsf(pos.z) > r * 1500) {
            float L = logf(r * 2.5f) / logf(4.0f), s0 = powf(4.0f, floorf(L)), P = 32 * s0;
            vec3 off = V(floorf(pos.x / P) * P, 0, floorf(pos.z / P) * P);
            pos -= off; for (Obj& o : objs) o.pos -= off; for (Bit& b : bits) b.p -= off;
        }
    }

    // ---------------- drawing
    FrameDesc* F = 0; int W = 1, H = 1;
    void inst(int prim, const Xf& w, vec3 c, int kind = 0, vec3 c2 = V(0, 0, 0), float alpha = 1) {
        Inst I; vec3 t = w.t - camPos;
        I.r[0] = w.x.x; I.r[1] = w.y.x; I.r[2] = w.z.x; I.r[3] = t.x; I.r[4] = w.x.y; I.r[5] = w.y.y; I.r[6] = w.z.y; I.r[7] = t.y; I.r[8] = w.x.z; I.r[9] = w.y.z; I.r[10] = w.z.z; I.r[11] = t.z;
        I.col[0] = c.x; I.col[1] = c.y; I.col[2] = c.z; I.col[3] = alpha; I.prm[0] = (float)kind; I.prm[1] = c2.x; I.prm[2] = c2.y; I.prm[3] = c2.z;
        if (kind == 1) F->ground.push_back(I); else if (kind == 2) F->shadows.push_back(I); else F->opaque[prim].push_back(I);
    }
    void drawType(int type, u32 seed, const Xf& w) { for (const Part& p : g_types[type].parts) inst(p.prim, mul(w, p.xf), partColor(p.col, seed)); }
    void shadow(vec3 p, float rad, float a) { Xf m = xfIdent(); m.x = V(rad * 2, 0, 0); m.y = V(0, rad * 0.01f, 0); m.z = V(0, 0, rad * 2); m.t = V(p.x, 0, p.z); inst(PR_CYL, m, V(0, 0, 0), 2, V(0, 0, 0), a); }
    static Xf scaled(Xf m, float sx, float sy, float sz) { m.x = m.x * sx; m.y = m.y * sy; m.z = m.z * sz; return m; }
    void drawPip() {   // the little pusher behind the ball
        vec3 f = fwd(); float h = r * 0.8f; vec3 base = pos - f * (r * 1.02f + h * 0.18f); base.y = 0;
        float yaw = atan2f(f.x, f.z); Xf o = xfYaw(yaw, base); float ph = rollDist / (h * 0.35f); float bob = fabsf(sinf(ph)) * h * 0.05f;
        auto P2 = [&](int prim, vec3 at, vec3 sz, u32 col) { Xf m = o; m.t = mul(o, at * h); m = scaled(m, sz.x * h, sz.y * h, sz.z * h); inst(prim, m, rgb(col)); };
        P2(PR_SPHERE, V(0, 0.42f + bob / h, 0), V(0.42f, 0.5f, 0.38f), 0x7CE06A);
        P2(PR_SPHERE, V(0, 0.82f + bob / h, 0.03f), V(0.5f, 0.46f, 0.46f), 0x7CE06A);
        P2(PR_SPHERE, V(-0.1f, 0.88f + bob / h, 0.22f), V(0.14f, 0.18f, 0.08f), 0xFFFFFF); P2(PR_SPHERE, V(0.1f, 0.88f + bob / h, 0.22f), V(0.14f, 0.18f, 0.08f), 0xFFFFFF);
        P2(PR_SPHERE, V(-0.1f, 0.88f + bob / h, 0.26f), V(0.07f, 0.09f, 0.04f), INK); P2(PR_SPHERE, V(0.1f, 0.88f + bob / h, 0.26f), V(0.07f, 0.09f, 0.04f), INK);
        P2(PR_CYL, V(0, 1.12f + bob / h, 0), V(0.03f, 0.2f, 0.03f), INK); P2(PR_SPHERE, V(0, 1.24f + bob / h, 0), V(0.1f, 0.1f, 0.1f), 0xFF6FA8);
        P2(PR_SPHERE, V(-0.22f, 0.5f + bob / h, 0.22f), V(0.13f, 0.13f, 0.13f), 0x7CE06A); P2(PR_SPHERE, V(0.22f, 0.5f + bob / h, 0.22f), V(0.13f, 0.13f, 0.13f), 0x7CE06A);
        for (int s = -1; s <= 1; s += 2) { float fz = sinf(ph + (s > 0 ? PI : 0)) * 0.16f; float fy = tmax(0.0f, cosf(ph + (s > 0 ? PI : 0))) * 0.08f; P2(PR_CUBE, V(s * 0.12f, 0.05f + fy, fz), V(0.14f, 0.1f, 0.24f), 0xFF9A3D); }
        shadow(base, h * 0.3f, 0.35f);
    }
    void buildFrame(FrameDesc& f, int w, int h) {
        F = &f; W = w; H = h; f.clear();
        // camera
        float sh = shake * shake; vec3 cf = V(sinf(camYaw), 0, cosf(camYaw)); float dist_ = r * 6.4f, hgt = r * 2.7f;
        if (mode == TITLE) { float a = time * 0.12f; cf = V(sinf(camYaw + 0.6f * sinf(a)), 0, cosf(camYaw + 0.6f * sinf(a))); dist_ = r * 7.5f; hgt = r * 3.2f; }
        camPos = pos - cf * dist_ + V(0, hgt, 0) + V(rnd(-1, 1), rnd(-1, 1), rnd(-1, 1)) * (r * 0.08f * sh);
        if (camPos.y < r * 0.3f) camPos.y = r * 0.3f;
        vec3 look = pos + cf * (r * 1.6f) + V(0, r * 0.55f, 0);
        camF = norm(look - camPos); camR = norm(cross(camF, V(0, 1, 0))); camU = cross(camR, camF);
        f.camR = camR; f.camU = camU; f.camF = camF; f.tanY = tanf(31.0f * PI / 180); f.tanX = f.tanY * (float)w / (float)h; f.zn = r * 0.05f; f.zf = r * 120;
        f.camWorld = camPos; f.time = time;
        float fogEnd = r * 40; f.fogEnd = fogEnd; f.outline = 0.0012f;
        float L = logf(r * 2.5f) / logf(4.0f); f.patScale = powf(4.0f, floorf(L)); f.patBlend = smooth(0.0f, 1.0f, L - floorf(L));
        const Zone& z0 = ZONES[prevZone], &z1 = ZONES[zone]; float zb = smooth(0, 1, zoneBlend);
        vec3 gA = mix(rgb(z0.gA), rgb(z1.gA), zb), gB = mix(rgb(z0.gB), rgb(z1.gB), zb), top = mix(rgb(z0.top), rgb(z1.top), zb), hor = mix(rgb(z0.hor), rgb(z1.hor), zb);
        f.fogCol[0] = hor.x; f.fogCol[1] = hor.y; f.fogCol[2] = hor.z; f.skyTop[0] = top.x; f.skyTop[1] = top.y; f.skyTop[2] = top.z; f.skyHor[0] = hor.x; f.skyHor[1] = hor.y; f.skyHor[2] = hor.z;
        f.sunDir = norm(V(0.45f, 0.35f, -0.8f));
        { Xf g = xfIdent(); float s = r * 250; g.x = V(s, 0, 0); g.z = V(0, 0, s); g.t = V(camPos.x, 0, camPos.z); inst(PR_PLANE, g, gA, 1, gB); }
        // ball, stuck things, pusher
        { Xf b = R; b.x = b.x * (r * 2 * CORE); b.y = b.y * (r * 2 * CORE); b.z = b.z * (r * 2 * CORE); b.t = pos; inst(PR_SPHERE, b, rgb(0xFF6FA8), 3, rgb(0xFFF2A0)); }
        for (const Stuck& s : stuck) { Xf w2; w2.x = rot(R, s.local.x); w2.y = rot(R, s.local.y); w2.z = rot(R, s.local.z); w2.t = pos + rot(R, s.local.t); if (s.dist + s.scale * 0.5f < r * CORE * 1.02f) continue; drawType(s.type, s.seed, w2); }
        shadow(pos, r * 1.15f, 0.45f);
        if (mode != TITLE || true) drawPip();
        // the world
        float cull = fogEnd * 1.02f;
        for (const Obj& o : objs) {
            vec3 rel = o.pos - camPos; float d = len(rel); if (d > cull + o.scale) continue; if (dot(rel, camF) < -o.scale * 2) continue;
            if (o.scale < r * 0.012f && d > r * 6) continue;
            const ObjType& T = g_types[o.type]; Xf w2 = xfYaw(o.yaw, o.pos); float sy = 1, sxz = 1, lift = 0;
            if (T.flags & F_BOB) { float b = sinf(o.phase * 2.6f + o.seed % 7) * 0.05f; sy = 1 + b; sxz = 1 - b * 0.5f; }
            if (T.flags & F_WALK) { float c = fabsf(sinf(o.spin)); if (T.flags & F_HOP) lift = c * T.height * o.scale * 0.6f; else { sy = 1 + c * 0.07f; sxz = 1 - c * 0.03f; } }
            if (T.flags & F_FLOAT) lift = sinf(o.phase * 0.8f + o.seed % 5) * o.scale * 0.04f;
            w2.t.y += lift; w2 = scaled(w2, o.scale * sxz, o.scale * sy, o.scale * sxz);
            drawType(o.type, o.seed, w2);
            if (d < fogEnd) shadow(o.pos, T.footR * o.scale * 1.1f, (T.flags & F_FLOAT) ? 0.18f : 0.35f);
        }
        for (const Bit& b : bits) { Xf m = xfEuler(b.life * 700, b.life * 500, 0); m = scaled(m, b.size, b.size, b.size); m.t = b.p; inst(PR_CUBE, m, b.col); }
        buildUI(f);
    }

    // ---------------- HUD
    float u = 1;
    void quad(float x0, float y0, float x1, float y1, vec3 c, float a) {
        auto P = [&](float x, float y) { UiV v; v.x = x / W * 2 - 1; v.y = y / H * 2 - 1; v.r = c.x; v.g = c.y; v.b = c.z; v.a = a; F->ui.push_back(v); };
        P(x0, y0); P(x1, y0); P(x1, y1); P(x0, y0); P(x1, y1); P(x0, y1);
    }
    void disc(float cx, float cy, float rad, vec3 c, float a, float inner = 0) {
        const int N = 48; for (int i = 0; i < N; i++) { float a0 = i * 2 * PI / N, a1 = (i + 1) * 2 * PI / N;
            auto P = [&](float x, float y) { UiV v; v.x = x / W * 2 - 1; v.y = y / H * 2 - 1; v.r = c.x; v.g = c.y; v.b = c.z; v.a = a; F->ui.push_back(v); };
            if (inner <= 0) { P(cx, cy); P(cx + cosf(a0) * rad, cy + sinf(a0) * rad); P(cx + cosf(a1) * rad, cy + sinf(a1) * rad); }
            else { float x0 = cx + cosf(a0) * inner, y0 = cy + sinf(a0) * inner, x1 = cx + cosf(a1) * inner, y1 = cy + sinf(a1) * inner, X0 = cx + cosf(a0) * rad, Y0 = cy + sinf(a0) * rad, X1 = cx + cosf(a1) * rad, Y1 = cy + sinf(a1) * rad;
                P(x0, y0); P(X0, Y0); P(X1, Y1); P(x0, y0); P(X1, Y1); P(x1, y1); } }
    }
    static float textW(const std::string& s, float px) { return s.empty() ? 0 : (s.size() * 6 - 1) * px; }
    // wob: letters bounce; rainbow: each letter its own colour
    void text(const std::string& s, float x, float y, float px, vec3 c, float a = 1, float wob = 0, bool rainbow = false) {
        for (int pass = 0; pass < 2; pass++) {
            float cx = x; for (size_t i = 0; i < s.size(); i++) {
                const char* g = glyphRows(s[i]); float oy = wob > 0 ? sinf(time * 6 + i * 0.7f) * wob * px : 0;
                vec3 col = rainbow ? rgb(PALETTE[(i * 5 + 2) % NPAL]) : c;
                if (g) { size_t L = strlen(g); for (int ry = 0; ry < 7; ry++) for (int rx = 0; rx < 5; rx++) { size_t k = ry * 5 + rx; if (k >= L || g[k] != '#') continue;
                    float X = cx + rx * px, Y = y + ry * px + oy;
                    if (pass == 0) { float o = tmax(1.0f, px * 0.4f); quad(X + o, Y + o, X + px + o, Y + px + o, V(0.22f, 0.1f, 0.32f), a * 0.8f); }
                    else quad(X, Y, X + px, Y + px, col, a); } }
                cx += px * 6; }
        }
    }
    void textC(const std::string& s, float cx, float y, float px, vec3 c, float a = 1, float wob = 0, bool rb = false) { text(s, cx - textW(s, px) * 0.5f, y, px, c, a, wob, rb); }
    void buildUI(FrameDesc& f) {
        (void)f; u = H / 720.0f; float px = 4 * u;
        vec3 white = V(1, 1, 1), yel = rgb(0xFFE14D), pink = rgb(0xFF6FA8);
        if (mode == TITLE) {
            float s = 15 * u; textC("KARAMATI", W * 0.5f, H * 0.16f, s, white, 1, 0.6f, true);
            textC("roll up everything. forever.", W * 0.5f, H * 0.16f + s * 9, 4.5f * u, white, 1);
            if (fmodf(time, 1.0f) < 0.7f) textC("press enter to roll!", W * 0.5f, H * 0.7f, 6 * u, yel, 1, 0.25f);
            textC("wasd / arrows: roll and steer    space: zoom    m: music    esc: pause", W * 0.5f, H * 0.82f, 2.6f * u, white, 0.9f);
            if (bestD > 0) textC("biggest ball so far: " + fmtSize(bestD), W * 0.5f, H * 0.88f, 3 * u, yel, 0.95f);
            return;
        }
        double D = 2.0 * r;
        // size, top left
        text("DIAMETER", 26 * u, 24 * u, 2.6f * u, pink);
        text(fmtSize(D), 26 * u, 44 * u, 6.5f * u, white, 1, 0.1f);
        text("THINGS ROLLED  " + fmtNum(things), 26 * u, 100 * u, 2.6f * u, white, 0.95f);
        // the goal ring, top right: your ball inside the next milestone's circle
        { float cx = W - 110 * u, cy = 110 * u, R0 = 80 * u; double nm = milestone(mileIdx), pm = mileIdx > 0 ? milestone(mileIdx - 1) : 0.0;
          float fr = (float)clamp01((D) / nm); float pr = (float)clamp01((D - pm) / (nm - pm));
          disc(cx, cy, R0 + 6 * u, V(0.2f, 0.1f, 0.3f), 0.5f); disc(cx, cy, R0, V(1, 1, 1), 0.95f, R0 - 5 * u);
          disc(cx, cy, R0 * fr, pink, 0.95f); disc(cx - R0 * fr * 0.3f, cy - R0 * fr * 0.3f, R0 * fr * 0.25f, V(1, 0.85f, 0.92f), 0.7f);
          std::string nt = "NEXT " + fmtSize(nm); textC(nt, cx, cy + R0 + 14 * u, 2.4f * u, white);
          quad(cx - R0, cy + R0 + 34 * u, cx + R0, cy + R0 + 40 * u, V(0.2f, 0.1f, 0.3f), 0.6f); quad(cx - R0, cy + R0 + 34 * u, cx - R0 + 2 * R0 * pr, cy + R0 + 40 * u, yel, 1); }
        // pickups, bottom left
        for (size_t i = 0; i < pops.size(); i++) { const Popup& p = pops[pops.size() - 1 - i]; float a = clampf(3.5f - p.t, 0, 1) * (1 - i * 0.12f); float ys = H - 60 * u - i * 34 * u - (p.t < 0.15f ? (0.15f - p.t) * 120 * u : 0);
            text("+ " + p.text, 26 * u, ys, 3.6f * u, mix(p.col, V(1, 1, 1), 0.25f), a); }
        // boost meter
        { float w = 120 * u, x = W * 0.5f - w * 0.5f, y = H - 30 * u; float k = boostCd <= 0 ? 1 : clampf(1 - boostCd / 2.0f, 0, 1);
          quad(x, y, x + w, y + 8 * u, V(0.2f, 0.1f, 0.3f), 0.5f); quad(x, y, x + w * k, y + 8 * u, k >= 1 ? yel : V(0.8f, 0.8f, 0.9f), 0.95f); if (k >= 1) textC("SPACE: ZOOM!", W * 0.5f, y - 18 * u, 2.2f * u, white, 0.8f); }
        // milestone banner
        if (bannerT > 0) { float t = bannerT, a = clampf(t * 4, 0, 1) * clampf((4 - t) * 2, 0, 1); float pop = 1 + 0.25f * expf(-t * 6) * sinf(t * 30);
            textC(banner, W * 0.5f, H * 0.2f, 7.5f * u * pop, yel, a, 0.35f, true); textC(banner2, W * 0.5f, H * 0.2f + 70 * u, 3.6f * u, white, a, 0.15f); }
        if (hintT < 9 && mode == PLAY) { float a = clampf(9 - hintT, 0, 1); textC("roll into things smaller than you to stick them on. bigger things bonk!", W * 0.5f, H * 0.82f, 2.8f * u, white, a); }
        if (mode == PAUSE) { quad(0, 0, (float)W, (float)H, V(0.2f, 0.1f, 0.35f), 0.45f); textC("PAUSED", W * 0.5f, H * 0.35f, 12 * u, white, 1, 0.4f, true);
            textC("esc: keep rolling     q: back to title     m: music", W * 0.5f, H * 0.55f, 3.4f * u, white); }
        (void)px;
    }
    static double clamp01(double x) { return x < 0 ? 0 : (x > 1 ? 1 : x); }
};
