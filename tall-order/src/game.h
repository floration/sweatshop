// game.h - the diner: tables, customers, hazards, the waiter, the crash, the money and the screens.
// +z is the street, -z the kitchen. The pile itself is stack.h.
#pragma once
#include "ui.h"
#include "audio.h"
#include "people.h"

enum { ST_TITLE, ST_PLAY, ST_END }; enum { T_EAT, T_READY, T_EMPTY };
static const float SHIFT = 300, REACH = 1.55f, TOPY = 0.743f, DISHC[D_N] = { 3, 2, 1, 1.5f, 1, 1, 2 };
static const float LX[5] = { -6.85f, -3.4f, 0, 3.4f, 6.85f }, LZ[3] = { -2.95f, .85f, 4.72f };
static float tipFor(int n) { return .25f * n + .045f * n * n; }   // five plates pay a bit, thirty pay the rent

struct Cust { Look L; int chair = 0; float seed = 0, gasp = 0, clap = 0, duck = 0; Pose P; bool init = false; vec3 head = { 0, 1.3f, 0 }; };
struct Chair { int table = 0, who = -1; float ang = 0, off = 0, vel = 0; int st = 0; float t = 0; vec3 c = { 0, 0, 0 }; vec3 out() const { return flatDir(ang); } vec3 at() const { return c + out() * (who < 0 ? .70f : .80f + off); } };   // st: 0 in, 1 about to, 2 out, 3 coming back
struct TDish { Item it; vec3 p; };
struct Table { vec3 c; int st = T_EAT; float t = 0; std::vector<TDish> d; };
struct Walker { Look L; vec3 p = { 0, 0, 0 }; float yaw = 0, sp = 0, ph = 0, wait = 0, gasp = 0, clap = 0, block = 0, seed = 0; std::vector<vec3> path; Pose P; bool init = false; vec3 head = { 0, 1.5f, 0 }; };
struct Body { Item it; vec3 p, v; M34 R; vec3 w; bool rest = false; float t = 0; int hits = 0; };
struct Shard { vec3 p, v; M34 R; vec3 w; u32 c; float s, t; bool rest; };
struct Fly { Item it; M34 from; float t = 0; };
struct Dropped { Stack s; vec3 from, to; float t = 0; };
struct Floaty { std::string s; float t = 0; u32 c; };

struct Game {
    Renderer* r = 0; Audio* au = 0; FrameIn fi; UI ui; Input in; Rng rn; int st = ST_TITLE; bool paused = false, quit = false, wantFull = false, isFull = false, mute = false; char savePath[600] = ""; float volS = .8f, volM = .5f, sens = .5f; int drag = 0;
    std::vector<Table> tab; std::vector<Chair> chr; std::vector<Cust> cust; std::vector<Walker> wk; std::vector<Body> body; std::vector<Shard> shard; std::vector<Fly> fly; std::vector<Dropped> drop; std::vector<Floaty> msg; Look me, chef; Pose meP; bool meInit = false; vec3 chefHead = { 0, 0, 0 };
    Stack pile; Carrier leg; float yaw = 0, camYaw = 0, camPitch = 0, wantTilt[2] = {}, acc = 0, time = 0, left = SHIFT, doorA = 0, doorV = 0, danger = 0, calm = 1, clinkT = 0, takeT = 0, hazT = 4, crashT = 9, applause = 0, clapT = 0, bumpT = 0, stepPh = 0, camD = 3, shake = 0; int sel = 0, selTab = -1; bool nearDrop = false, brace = false, wasDanger = false; std::vector<M34> fr; vec3 eye = { 0, 2, 4 }, camAt = { 0, 1, 0 }; int wake = 0;
    float tips = 0, broke = 0; int nBroke = 0, tallest = 0, trips = 0, carried = 0, crashes = 0, bumps = 0; float bestPay = 0; int bestTall = 0; bool newPay = false, newTall = false; float bannerT = 0; std::string banner; int lastLoss = 0; float lossT = 0;
    // the bot, for the title screen and the tests
    bool bot = true; int botGoal = 12; std::vector<vec3> bpath; int bTable = -1; bool bKitchen = false; Wrist bw; float bPause = 0, bStuck = 0, bSkill = 1; vec3 bLast = { 0, 0, 0 };

    void snd(int id, float g = .5f, float rate = 1, float pan = 0) { if (au && !mute) au->play(id, st == ST_TITLE ? g * .35f : g, rate, pan); }
    void sndAt(int id, vec3 p, float g = .5f, float rate = 1) { vec3 d = p - eye; vec3 R = V(-cosf(camYaw), 0, sinf(camYaw)); float l = len(d); snd(id, g * 3.2f / (2.2f + l), rate, clampf(dot(d, R) / (l + 1), -.7f, .7f)); }
    void say(const std::string& s, u32 c) { msg.push_back({ s, 0, c }); if (msg.size() > 4) msg.erase(msg.begin()); }

    // ---- a new evening
    void serve(Table& t, int ti) {
        t.d.clear(); static const u32 GL[5] = { 0xfaf1dc, 0xfaf1dc, 0xe9bd6a, 0xb4b878, 0xe0a07c }; u32 tint = HEX(GL[rn.i(5)]), amber = HEX(rn.f() < .6f ? 0xf0a040 : 0xc8b890);
        auto put = [&](int k, float a, float rad) { TDish d; d.it.kind = k; d.it.tint = k >= D_TUMBLER ? amber : tint; d.it.yaw = rn.f(0, 6.28f); d.it.food = k <= D_SIDE ? 1 + rn.i(3) : 0; d.p = t.c + flatDir(a) * rad + V(0, TOPY, 0); t.d.push_back(d); };
        for (const Chair& c : chr) if (c.table == ti && c.who >= 0) { float q = rn.f(); put(q < .55f ? D_PLATE : q < .78f ? D_PLATTER : D_BOWL, c.ang, .315f); if (rn.f() < .60f) { q = rn.f(); put(q < .45f ? D_SIDE : q < .60f ? D_BOWL : D_CUP, c.ang + PI / 4, .37f); } if (rn.f() < .5f) put(rn.f() < .7f ? D_TUMBLER : D_SUNDAE, c.ang + PI / 4 + .02f, .165f); }
        t.st = T_EAT;
    }
    void finish(Table& t) { t.st = T_READY; t.t = 0; for (TDish& d : t.d) if (d.it.food && rn.f() > .24f) d.it.food = 0; }
    void newShift(u32 seed) {
        rn.s = seed | 1; tab.clear(); chr.clear(); cust.clear(); wk.clear(); body.clear(); shard.clear(); fly.clear(); drop.clear(); msg.clear(); pile.clear(); for (float& t : wantTilt) t = 0; pile.tilt[0] = pile.tilt[1] = pile.tiltV[0] = pile.tiltV[1] = 0;
        int deck[P_JOGGER], dealt = 0; for (int i = 0; i < P_JOGGER; i++) deck[i] = i; Rng pr; pr.s = seed * 31 + 7; auto deal = [&]() { if (dealt % P_JOGGER == 0) for (int i = P_JOGGER - 1; i > 0; i--) std::swap(deck[i], deck[pr.i(i + 1)]); int w = deck[dealt % P_JOGGER]; return randomLook(pr, w, dealt++ >= P_JOGGER); };
        for (int i = 0; i < 8; i++) { Table t; t.c = V(-5.1f + (i & 3) * 3.4f, 0, i < 4 ? -1.2f : 2.9f); int full = 0; for (int k = 0; k < 4; k++) { Chair c; c.table = i; c.c = t.c; c.ang = PI / 4 + k * PI / 2; if (rn.f() < .74f || (k == 3 && full < 2)) { full++; c.who = (int)cust.size(); Cust u; u.L = deal(); u.chair = (int)chr.size(); u.seed = rn.f(0, 100); cust.push_back(u); } chr.push_back(c); } tab.push_back(t); }
        for (int i = 0; i < 8; i++) { serve(tab[i], i); tab[i].t = rn.f(8, 48); } for (int k = 0; k < 3; k++) { int i = (k * 3 + rn.i(8)) % 8; while (tab[i].st == T_READY) i = (i + 1) % 8; finish(tab[i]); }
        for (int i = 0; i < 3; i++) { Walker w; w.L = randomLook(pr, P_JOGGER + i, false); w.p = V(LX[1 + i], 0, LZ[1 + (i & 1)]); w.seed = rn.f(0, 100); wk.push_back(w); }
        me = lookOf(P_WAITER); chef = lookOf(P_CHEF);
        leg = Carrier(); leg.place(0, -2.3f); yaw = camYaw = 0; handOff(); leg.h[0] = leg.p[0] + hx; leg.h[1] = leg.p[1] + hz; left = SHIFT; tips = broke = 0; nBroke = tallest = trips = carried = crashes = bumps = 0; danger = 0; calm = 1; crashT = 9; applause = 0; hazT = 6; newPay = newTall = false; banner.clear(); bannerT = 9; lossT = 9; sel = 0; selTab = -1; bpath.clear(); bTable = -1; bKitchen = false; bw = Wrist(); bw.kp = .5f; bw.kd = .9f; bw.dial = 1.5f; bPause = .5f; bStuck = 0; meInit = false; camPitch = 0; doorA = doorV = 0; acc = 0; turnV = 0;
    }
    float hx = 0, hz = 0; void handOff() { vec3 f = flatDir(yaw), R = V(-f.z, 0, f.x); hx = R.x * .40f + f.x * .24f; hz = R.z * .40f + f.z * .24f; }
    float handY() const { return 1.26f + .012f * sinf(leg.ph * 2) * tmin(1.0f, sqrtf(leg.v[0] * leg.v[0] + leg.v[1] * leg.v[1])); }
    vec3 trayAt() const { return V(leg.h[0], handY(), leg.h[1]); }
    void init(Renderer* rr, Audio* a) { r = rr; au = a; rn.s = 20261229; load(); newShift(rn.s); st = ST_TITLE; bot = true; botGoal = 14; }
    void load() { if (!savePath[0]) return; FILE* f = fopen(savePath, "r"); if (!f) return; if (fscanf(f, "%f %d %f %f %f", &bestPay, &bestTall, &volS, &volM, &sens) < 5) LOG("save file is odd, using what could be read"); fclose(f); volS = clampf(volS, 0, 1); volM = clampf(volM, 0, 1); sens = clampf(sens, 0, 1); }
    void save() { if (!savePath[0]) return; FILE* f = fopen(savePath, "w"); if (!f) return; fprintf(f, "%.2f %d %.3f %.3f %.3f\n", bestPay, bestTall, volS, volM, sens); fclose(f); }
    bool capture() const { return st == ST_PLAY && !paused; }

    // ---- getting around: every aisle is a line in LX or LZ
    std::vector<vec3> route(vec3 a, vec3 b) {
        std::vector<vec3> o; auto lane = [](float x) { float q = LX[0]; for (float l : LX) if (fabsf(l - x) < fabsf(q - x)) q = l; return q; }; bool ka = a.z < -RZ + .3f, kb = b.z < -RZ + .3f; if (ka && kb) { o.push_back(b); return o; } vec3 s = a, e = b; if (ka) { o.push_back(V(0, 0, LZ[0])); s = o.back(); } if (kb) e = V(0, 0, LZ[0]);
        float x0 = lane(s.x), x1 = lane(e.x); if (fabsf(x0 - s.x) > .05f) o.push_back(V(x0, 0, s.z)); if (x0 != x1) { float z = LZ[0]; for (float l : LZ) if (fabsf(l - s.z) + fabsf(l - e.z) < fabsf(z - s.z) + fabsf(z - e.z) - .01f) z = l; o.push_back(V(x0, 0, z)); o.push_back(V(x1, 0, z)); } o.push_back(V(x1, 0, e.z)); o.push_back(e); if (kb) o.push_back(b); return o;
    }
    // ---- things to bump into. Returns how hard.
    float collide(float* p, float* v, float rad) {
        float hit = 0; auto push = [&](float nx, float nz, float d) { p[0] += nx * d; p[1] += nz * d; float q = v[0] * nx + v[1] * nz; if (q < 0) { v[0] -= nx * q; v[1] -= nz * q; hit = tmax(hit, -q); } }; auto circle = [&](float x, float z, float R) { float dx = p[0] - x, dz = p[1] - z, l = sqrtf(dx * dx + dz * dz), d = R + rad - l; if (d > 0 && l > 1e-4f) push(dx / l, dz / l, d); }; auto box = [&](float x0, float z0, float x1, float z1) { float cx = clampf(p[0], x0, x1), cz = clampf(p[1], z0, z1), dx = p[0] - cx, dz = p[1] - cz, l = sqrtf(dx * dx + dz * dz); if (l > 1e-4f) { if (l < rad) push(dx / l, dz / l, rad - l); } else { float d[4] = { p[0] - x0, x1 - p[0], p[1] - z0, z1 - p[1] }; int k = 0; for (int i = 1; i < 4; i++) if (d[i] < d[k]) k = i; push(k == 0 ? -1.f : k == 1 ? 1.f : 0, k == 2 ? -1.f : k == 3 ? 1.f : 0, d[k] + rad); } };
        for (const Table& t : tab) circle(t.c.x, t.c.z, .52f); for (const Chair& c : chr) { vec3 q = c.at(); circle(q.x, q.z, c.who >= 0 ? .25f : .21f); } for (int i = 0; i < 6; i++) circle(2.35f + i * .85f, -3.92f, .17f); box(1.85f, -4.86f, 7.1f, -4.18f); box(-7.2f, -5.3f, -6.2f, -4.6f); circle(-7.1f, 5.1f, .25f); circle(7.1f, 5.1f, .25f); circle(-1.75f, -5.2f, .24f);
        box(2.10f, -9.7f, 3.2f, -8.85f); box(-RX - 1, -RZ - .22f, -DOORW, -RZ + .02f); box(DOORW, -RZ - .22f, RX + 1, -RZ + .02f); box(-1.80f, -8.8f, 1.80f, -7.95f); box(-3.2f, -9.7f, -2.05f, -8.15f);
        if (p[1] > -RZ) { if (p[0] < -RX + rad) push(1, 0, -RX + rad - p[0]); if (p[0] > RX - rad) push(-1, 0, p[0] - RX + rad); if (p[1] > RZ - rad) push(0, -1, p[1] - RZ + rad); } else { if (p[0] < -KX + rad) push(1, 0, -KX + rad - p[0]); if (p[0] > KX - rad) push(-1, 0, p[0] - KX + rad); } return hit;
    }
    // ---- the crash
    void smash(const Body& b, vec3 at) {
        int n = b.it.kind == D_PLATTER ? 9 : b.it.kind <= D_BOWL ? 7 : 5; u32 c = b.it.tint; for (int i = 0; i < n; i++) { Shard s; float a = rn.f(0, 6.28f), v = rn.f(.5f, 2.3f); s.p = at + V(cosf(a) * .04f, .02f, sinf(a) * .04f); s.v = V(cosf(a) * v + b.v.x * .35f, rn.f(.8f, 3.0f), sinf(a) * v + b.v.z * .35f); s.R = rotAxis(norm(V(rn.f(-1, 1), rn.f(-1, 1), rn.f(-1, 1))), rn.f(0, 6)); s.w = V(rn.f(-14, 14), rn.f(-14, 14), rn.f(-14, 14)); s.c = c; s.s = rn.f(.55f, 1.35f) * (b.it.kind == D_PLATTER ? 1.35f : b.it.kind >= D_CUP ? .7f : 1); s.t = 0; s.rest = false; if (shard.size() < 900) shard.push_back(s); }
        sndAt(b.it.kind >= D_TUMBLER ? S_GLASS : rn.f() < .5f ? S_BREAK : S_BREAK2, at, .75f, rn.f(.88f, 1.18f) * (b.it.kind == D_PLATTER ? .85f : 1)); nBroke++; broke += DISHC[b.it.kind];
    }
    float turnV = 0;   // how fast the body turns; the tray swings with it, so it speeds up and slows down gently
    void release(int k) {   // dish k and everything on it leaves the pile
        int n = pile.n(); if (n - k >= tmax(5, n * 2 / 5)) k = 0;   // that much weight going over takes the rest along
        int lost = n - k; vec3 v = V(leg.hv[0], 0, leg.hv[1]); float vx = 0, vz = 0; pile.frames(trayAt(), fr); for (int i = 0; i < n; i++) { const Item& t = pile.it[i]; if (i >= k) { Body b; b.it = t; b.p = fr[i].t + fr[i].y * (DISH[t.kind].h * .5f); b.R = fr[i]; b.R.t = V(0, 0, 0); b.v = v + V(vx + t.sv[0] + t.f[0] * .9f, 0, vz + t.sv[1] + t.f[1] * .9f) + V(rn.f(-.12f, .12f), rn.f(-.05f, .15f), rn.f(-.12f, .12f)); b.w = V(t.w[1] + t.f[1] * 2.2f + rn.f(-.6f, .6f), rn.f(-1, 1), -t.w[0] - t.f[0] * 2.2f + rn.f(-.6f, .6f)); body.push_back(b); } vx += pile.upOf(i) * t.w[0]; vz += pile.upOf(i) * t.w[1]; }
        pile.it.resize(k); lastLoss = lost; lossT = 0; crashT = 0; shake = tmin(1.0f, lost * .08f); if (k == 0 && lost >= 4) { crashes++; applause = 4.2f; static const char* B[6] = { "TAKE A BOW", "OPA!", "SHOWTIME", "THERE GO THE DISHES", "NOBODY SAW THAT", "ORDER DOWN!" }; banner = B[rn.i(6)]; bannerT = 0; msg.clear(); } else if (lost) say(fmt("-%d", lost), RUST);
        for (Cust& c : cust) if (len(c.head - trayAt()) < 5.5f) c.gasp = rn.f(.7f, 1.3f); for (Walker& w : wk) if (len(w.head - trayAt()) < 5) w.gasp = 1; sndAt(S_GASP + rn.i(2), trayAt(), .4f + .03f * tmin(lost, 15)); if (st == ST_PLAY) wake++;
    }
    void stepBodies(float dt) {
        for (Body& b : body) {
            b.t += dt; if (b.rest) continue; const DishDef& d = DISH[b.it.kind]; b.v.y -= GRAV * dt; b.p = b.p + b.v * dt; float w = len(b.w); if (w > 1e-3f) b.R = rotAxis(b.w * (1 / w), w * dt) * b.R; b.R.x = norm(b.R.x); b.R.y = norm(b.R.y - b.R.x * dot(b.R.x, b.R.y)); b.R.z = cross(b.R.x, b.R.y);
            float ty = b.R.y.y, ext = d.R * sqrtf(tmax(0.0f, 1 - ty * ty)) + d.h * .5f * fabsf(ty), fl = 0; for (const Table& t : tab) { float dx = b.p.x - t.c.x, dz = b.p.z - t.c.z; if (dx * dx + dz * dz < .27f && b.p.y > .62f) fl = TOPY; } if (b.p.x > 1.85f && b.p.z < -4.15f && b.p.z > -4.9f && b.p.y > .85f) fl = .99f;
            auto head = [&](vec3 h, float& gasp) { vec3 q = b.p - h; float l = len(q), m = .17f + d.R * .55f; if (l < m && l > 1e-3f) { vec3 n = q * (1 / l); float vn = dot(b.v, n); b.p = h + n * m; if (vn < 0) { b.v = b.v - n * (vn * 1.35f); b.w = b.w + cross(n, b.v) * 2; gasp = 1.4f; if (b.hits++ < 2) { sndAt(S_OOF, h, .5f, rn.f(.9f, 1.3f)); sndAt(S_PUT, h, .35f, 1.1f); } } } }; for (Cust& c : cust) head(c.head, c.gasp); for (Walker& k : wk) head(k.head, k.gasp);
            if (b.p.z > -RZ) { if (fabsf(b.p.x) > RX - .1f) { b.p.x = clampf(b.p.x, -RX + .1f, RX - .1f); b.v.x *= -.4f; } if (b.p.z > RZ - .1f) { b.p.z = RZ - .1f; b.v.z *= -.4f; } }
            if (b.p.y - ext < fl) { b.p.y = fl + ext; float vy = -b.v.y; bool lucky = ((b.it.yaw * 1000) - floorf(b.it.yaw * 1000)) < .07f && b.it.kind <= D_CUP; if (vy > d.tough && !lucky) { smash(b, V(b.p.x, fl + .01f, b.p.z)); b.t = 1e9f; continue; } if (vy > .4f) sndAt(S_CLINK + rn.i(3), b.p, .3f, .9f); b.v.y = vy > .35f ? vy * .28f : 0; b.v.x *= .86f; b.v.z *= .86f; vec3 up = V(0, ty < 0 ? -1.f : 1.f, 0), ax = cross(b.R.y, up); b.w = b.w * .80f + ax * 1.5f; if (len(b.v) < .08f && fabsf(ty) > .97f && len(b.w) < .9f) { b.rest = true; b.R.y = up; b.R.x = norm(b.R.x - up * dot(b.R.x, up)); b.R.z = cross(b.R.x, b.R.y); b.p.y = fl + d.h * .5f; nBroke++; broke += DISHC[b.it.kind] * .5f; } }
            if (b.t > 12) b.rest = true;
        }
        for (size_t i = 0; i < body.size();) if (body[i].t > 16) { body[i] = body.back(); body.pop_back(); } else i++;
        for (size_t i = 0; i < shard.size();) { Shard& s = shard[i]; s.t += dt; if (!s.rest) { s.v.y -= GRAV * dt; s.p = s.p + s.v * dt; float w = len(s.w); if (w > .01f) s.R = rotAxis(s.w * (1 / w), w * dt) * s.R; if (s.p.y < .004f) { s.p.y = .004f; if (s.v.y < -.5f) { s.v.y *= -.32f; s.v.x *= .6f; s.v.z *= .6f; s.w = s.w * .55f; } else { s.rest = true; vec3 y = V(0, s.R.y.y < 0 ? -1.f : 1.f, 0); s.R.y = y; s.R.x = norm(V(s.R.x.x, 0, s.R.x.z + .001f)); s.R.z = cross(s.R.x, y); } } } if (s.t > 22) { shard[i] = shard.back(); shard.pop_back(); } else i++; }
    }
    // ---- customers and hazards
    void stepRoom(float dt) {
        bool on = st != ST_END; for (int i = 0; i < 8 && on; i++) { Table& t = tab[i]; if (t.st == T_READY) { t.t += dt; continue; } t.t -= dt; if (t.t > 0) continue; if (t.st == T_EAT) { finish(t); sndAt(S_TICK, t.c + V(0, .8f, 0), .5f); } else { serve(t, i); t.t = rn.f(20, 40); sndAt(S_BELL, V(0, 1.2f, -8), .35f); } }
        // somebody near the waiter is about to get up
        hazT -= dt; if (hazT <= 0 && on) { hazT = rn.f(3.2f, 6.5f); int best = -1; float bs = 1e9f; vec3 q = V(leg.p[0] + leg.v[0] * 1.1f, 0, leg.p[1] + leg.v[1] * 1.1f); for (size_t i = 0; i < chr.size(); i++) { Chair& c = chr[i]; if (c.who < 0 || c.st) continue; vec3 a = c.at() + c.out() * .4f; float s = len(a - q) + rn.f(0, 2.2f); if (len(c.at() - V(leg.p[0], 0, leg.p[1])) < .75f) s += 9; if (s < bs) { bs = s; best = (int)i; } } if (best >= 0) { chr[best].st = 1; chr[best].t = 0; sndAt(S_SCRAPE, chr[best].at(), .55f, rn.f(.85f, 1.15f)); } }
        for (Chair& c : chr) if (c.st) { c.t += dt; float to = 0; if (c.st == 1) { to = .035f * sinf(c.t * 34) * smooth(0, .3f, c.t); if (c.t > 1.05f) { c.st = 2; c.t = 0; sndAt(S_SCRAPE, c.at(), .8f, 1.25f); } } else if (c.st == 2) { to = .58f; if (c.t > 2.8f) { c.st = 3; c.t = 0; } } else { to = 0; if (c.t > 1.2f) { c.st = 0; c.off = 0; } } float k = c.st == 2 ? 11.f : c.st == 1 ? 40.f : 4.f; float o = c.off; c.off += (to - c.off) * tmin(1.0f, dt * k); c.vel = (c.off - o) / dt; } else c.vel = 0;
        for (Walker& w : wk) {
            w.gasp -= dt; w.clap -= dt; vec3 q = V(leg.p[0], 0, leg.p[1]); if (w.wait > 0 || applause > 0) { w.wait -= dt; w.sp = approach(w.sp, 0, 5 * dt); } else if (w.path.empty()) { vec3 to; int k = rn.i(5); if (k == 0) to = V(-6.0f, 0, -4.1f); else if (k == 1) to = V(0, 0, 4.7f); else if (k == 2) to = V(LX[1 + rn.i(3)], 0, LZ[rn.i(3)]); else { const Table& t = tab[rn.i(8)]; to = V(t.c.x + (rn.f() < .5f ? -1.4f : 1.4f), 0, t.c.z); } w.path = route(w.p, to); }
            else { vec3 d = w.path[0] - w.p; d.y = 0; float l = len(d); if (l < .15f) { w.path.erase(w.path.begin()); if (w.path.empty()) w.wait = rn.f(.8f, 4.5f); } else { vec3 u = d * (1 / l), m = q - w.p; bool bl = len(m) < .85f && dot(m, u) > .3f; for (Walker& o : wk) if (&o != &w && len(o.p - w.p) < .7f && dot(o.p - w.p, u) > .25f && &o < &w) bl = true; w.block = bl ? w.block + dt : tmax(0.0f, w.block - dt); if (w.block > 1.6f) { w.path.clear(); w.block = 0; w.wait = .2f; continue; } w.sp = approach(w.sp, bl ? .12f : 1.05f, 3 * dt); w.p = w.p + u * (w.sp * dt); w.yaw += wrapAngle(atan2f(u.x, u.z) - w.yaw) * tmin(1.0f, dt * 7); } }
            for (Walker& o : wk) if (&o != &w) { vec3 m = w.p - o.p; m.y = 0; float l2 = len(m); if (l2 < .62f) { vec3 n = l2 > .02f ? m * (1 / l2) : V(1, 0, 0); w.p = w.p + (n + V(-n.z, 0, n.x) * .6f) * ((.62f - l2) * tmin(1.0f, dt * 6)); } }   // nobody walks through anybody
            float a = w.ph; w.ph += w.sp * dt * 5.2f; if (floorf(a / PI) != floorf(w.ph / PI)) sndAt(S_STEP2, w.p, .16f, rn.f(.9f, 1.2f));
            float dx = leg.p[0] - w.p.x, dz = leg.p[1] - w.p.z, l = sqrtf(dx * dx + dz * dz); if (l < .52f && l > 1e-3f) { float nx = dx / l, nz = dz / l, d = .52f - l; leg.p[0] += nx * d * .7f; leg.p[1] += nz * d * .7f; w.p.x -= nx * d * .3f; w.p.z -= nz * d * .3f; vec3 f = flatDir(w.yaw) * w.sp; float rel = (leg.v[0] - f.x) * nx + (leg.v[1] - f.z) * nz; if (rel < 0) { leg.v[0] -= nx * rel * 1.05f; leg.v[1] -= nz * rel * 1.05f; bump(-rel); if (-rel > .5f) { w.gasp = 1; w.wait = tmax(w.wait, .5f); } } }
        }
        doorV += (-doorA * 26 - doorV * 2.6f) * dt; float dz = leg.p[1] + RZ + .06f; if (fabsf(leg.p[0]) < DOORW && fabsf(dz) < .95f) { float side = leg.v[1] < -.05f ? 1.f : leg.v[1] > .05f ? -1.f : (doorA >= 0 ? 1.f : -1.f), to = side * 1.45f * smooth(.95f, .35f, fabsf(dz)); if (fabsf(to) > fabsf(doorA) || to * doorA < 0) { if (fabsf(doorA) < .15f) sndAt(S_DOOR, V(0, 1, -RZ), .5f); doorV = (to - doorA) * 10; } } doorA = clampf(doorA + doorV * dt, -1.6f, 1.6f);
        applause = tmax(0.0f, applause - dt); if (applause > 0) { clapT -= dt; if (clapT <= 0) { clapT = rn.f(.008f, .030f) * (applause < 1 ? 2.5f : 1); sndAt(S_CLAP + rn.i(3), V(rn.f(-6, 6), 1, rn.f(-3, 4)), .55f * smooth(0, 1.2f, applause) * smooth(4.2f, 3.4f, applause), rn.f(.85f, 1.2f)); } }
    }
    void bump(float how) { if (how < .35f || bumpT > 0) return; bumpT = .35f; bumps++; snd(S_BUMP, clampf(how * .35f, .15f, .7f)); shake = tmax(shake, how * .12f); }
    // ---- taking and setting down
    int tableNear() const { int b = -1; float bd = REACH; for (int i = 0; i < (int)tab.size(); i++) if (tab[i].st == T_READY && !tab[i].d.empty()) { float dx = tab[i].c.x - leg.p[0], dz = tab[i].c.z - leg.p[1], d = sqrtf(dx * dx + dz * dz); if (d < bd) { bd = d; b = i; } } return b; }
    bool take() {
        if (takeT > 0) return false; if (nearDrop && pile.n() && fly.empty()) { setDown(); return true; } if (selTab < 0 || pile.n() + (int)fly.size() >= Stack::MAXN - 2) return false; Table& t = tab[selTab]; sel = clampi(sel, (int)t.d.size()); TDish d = t.d[sel]; t.d.erase(t.d.begin() + sel); Fly f; f.it = d.it; for (float& s : f.it.s) s = rn.f(-.007f, .007f); f.from = Stack::frameOf(d.p, 0, 0, d.it.yaw); fly.push_back(f); takeT = .20f; sndAt(S_CLINK + rn.i(3), d.p, .35f, rn.f(.8f, 1)); if (t.d.empty()) { t.st = T_EMPTY; t.t = rn.f(7, 15); } pickBig(); return true;
    }
    static int clampi(int a, int n) { return n < 1 ? 0 : a < 0 ? 0 : a >= n ? n - 1 : a; }
    void pickBig() { if (selTab < 0) return; const Table& t = tab[selTab]; sel = 0; for (int i = 1; i < (int)t.d.size(); i++) if (t.d[i].it.kind < t.d[sel].it.kind) sel = i; }
    void setDown() {
        int n = pile.n(); float pay = tipFor(n); tips += pay; carried += n; trips++; if (n > tallest) tallest = n; Dropped d; d.s = pile; d.from = trayAt(); int slot = 0; for (int k = 0; k < 3; k++) { bool u = false; for (Dropped& o : drop) if (fabsf(o.to.x - (-1.05f + k * 1.05f)) < .1f && o.t < 9) u = true; if (!u) { slot = k; break; } } d.to = V(-1.05f + slot * 1.05f, .91f, -8.30f); for (Dropped& o : drop) if (fabsf(o.to.x - d.to.x) < .1f) o.t = tmax(o.t, 9.0f); for (int q = 0; q < 2; q++) d.s.tilt[q] = d.s.tiltV[q] = 0; drop.push_back(d); pile.clear(); snd(S_SET, .8f); if (st == ST_PLAY) snd(S_CASH, .55f);
        static const char* N[7] = { "", "NICE ARMFUL", "SHOW-OFF", "TALL ORDER!", "RIDICULOUS!", "SOMEBODY STOP YOU!", "LIVING LEGEND!" }; int k = tmin(6, n / 5); if (st == ST_PLAY) { say(fmt("+$%.2f", pay), OLIVE); if (k) { banner = N[k]; bannerT = 0; } } takeT = .5f;
    }
    // ---- one step of 1/240 s: legs, wrist, pile
    void stepMe(float dt, float wx, float wz) {
        leg.load = pile.height(); handOff(); leg.step(dt, wx, wz, hx, hz); float v0[2] = { leg.v[0], leg.v[1] }; float h = collide(leg.p, leg.v, .27f); for (Chair& c : chr) if (c.vel > .4f) { vec3 d = V(leg.p[0], 0, leg.p[1]) - c.at(); if (len(d) < .56f) { vec3 o = c.out(); leg.v[0] += o.x * c.vel * dt * 9; leg.v[1] += o.z * c.vel * dt * 9; h = tmax(h, c.vel); } } (void)v0; if (h > .35f) bump(h);
        float ac[2] = { leg.a[0] * SOAK, leg.a[1] * SOAK }, want[2]; pile.stiff = brace ? 1.7f : 1; pile.damp = brace ? 2.6f : .35f; if (bot) { bw.step(pile, ac, dt); for (int q = 0; q < 2; q++) want[q] = bw.out[q] * bSkill; } else { vec3 f = flatDir(camYaw), R = V(-f.z, 0, f.x); want[0] = R.x * wantTilt[0] + f.x * wantTilt[1]; want[1] = R.z * wantTilt[0] + f.z * wantTilt[1]; }
        trayFollow(pile, want, dt); int k = pile.step(dt, ac[0], ac[1], leg.ay); if (k >= 0) release(k);
    }
    void botThink(float dt, float& wx, float& wz) {
        wx = wz = 0; brace = false; vec3 me3 = V(leg.p[0], 0, leg.p[1]); int have = pile.n() + (int)fly.size(); if (bPause > 0) { bPause -= dt; return; }
        if (bpath.empty()) {
            if (bKitchen) { if (nearDrop && have) { if (fly.empty()) take(); bPause = 1.0f; return; } bKitchen = false; }
            if (bTable >= 0 && selTab == bTable && have < botGoal) { take(); return; } bTable = -1; if (!fly.empty()) return; float bs = 1e9f; for (int i = 0; i < 8; i++) if (tab[i].st == T_READY && !tab[i].d.empty()) { float d = len(tab[i].c - me3) + rn.f(0, 1); if (d < bs) { bs = d; bTable = i; } }
            if (have >= botGoal || (bTable < 0 && have)) { bTable = -1; bKitchen = true; bpath = route(me3, V(0, 0, -7.35f)); } else if (bTable >= 0) { vec3 c = tab[bTable].c; bpath = route(me3, V(c.x + (me3.x < c.x ? -1.28f : 1.28f), 0, c.z)); } else return;
        }
        vec3 d = bpath[0] - me3; float l = len(d), left2 = l; for (size_t i = 0; i + 1 < bpath.size(); i++) { vec3 a = bpath[i + 1] - bpath[i]; if (len(a) > .05f && dot(norm(a), norm(d)) > .95f) left2 += len(a); else break; } if (l < .14f) { bpath.erase(bpath.begin()); bStuck = 0; return; } float cap = have > 16 ? 1.2f : Carrier::WALK, sp = tmin(cap, sqrtf(2 * .75f * Carrier::STOP / (1 + 1.1f * leg.load) * left2)); wx = d.x / l * sp; wz = d.z / l * sp;
        for (Walker& w : wk) { vec3 m = w.p - me3; if (len(m) < 1.3f && dot(m, d) > 0) { wx *= .35f; wz *= .35f; } } if (len(me3 - bLast) < .25f * dt) bStuck += dt; else bStuck = tmax(0.0f, bStuck - dt * 2); bLast = me3; if (bStuck > 2.5f) { bStuck = 0; bpath.insert(bpath.begin(), me3 + V(rn.f(-.7f, .7f), 0, rn.f(-.7f, .7f))); }
    }
    void sim(float dt, float wx, float wz) {
        time += dt; if (st == ST_PLAY) { float a = left; left = tmax(0.0f, left - dt); if (a > 30 && left <= 30) { banner = "LAST CALL"; bannerT = 0; snd(S_BELL, .5f); } if (left <= 0 && a > 0) endShift(); }
        takeT -= dt; bumpT -= dt; crashT += dt; bannerT += dt; lossT += dt; shake = tmax(0.0f, shake - dt * 1.6f); stepRoom(dt); acc += dt; const float h = 1 / 240.0f; float ph = leg.ph; while (acc >= h) { acc -= h; stepMe(h, wx, wz); for (Dropped& d : drop) if (d.t < 9) { int k = d.s.step(h, 0, 0, 0); if (k > 0) d.s.it.resize(k); } } stepBodies(dt);
        if (floorf(ph / PI) != floorf(leg.ph / PI)) snd(((int)(leg.ph / PI) & 1) ? S_STEP : S_STEP2, .20f, rn.f(.92f, 1.08f)); float sp = sqrtf(leg.v[0] * leg.v[0] + leg.v[1] * leg.v[1]); if (bot) { float to = sp > .25f ? clampf(wrapAngle(atan2f(leg.v[0], leg.v[1]) - yaw) * 3, -1.5f, 1.5f) : 0; turnV = approach(turnV, to, dt * 2.5f); yaw += turnV * dt; }
        for (size_t i = 0; i < fly.size();) { Fly& f = fly[i]; f.t += dt; if (f.t > .30f) { pile.add(f.it); if (pile.n() > 1) for (int q = 0; q < 2; q++) pile.it.back().w[q] += rn.f(-.05f, .05f); snd(S_PUT, .30f + .01f * pile.n(), rn.f(.92f, 1.1f) * (f.it.kind == D_PLATTER ? .8f : f.it.kind >= D_CUP ? 1.25f : 1)); fly.erase(fly.begin() + i); } else i++; }
        for (size_t i = 0; i < drop.size();) { drop[i].t += dt; if (drop[i].t > 10.2f) drop.erase(drop.begin() + i); else i++; }
        float dn = pile.n() >= 3 ? pile.danger : 0; danger += (dn - danger) * tmin(1.0f, dt * (dn > danger ? 9.0f : 2.5f)); calm += ((applause > 0 ? 1.25f : 1 - .93f * smooth(.60f, .95f, danger) * smooth(3, 9, (float)pile.n())) - calm) * tmin(1.0f, dt * 5); if (crashT < .7f) calm = tmin(calm, .15f);
        if (danger > .93f && !wasDanger && pile.n() > 5) { wasDanger = true; sndAt(S_GASP + rn.i(2), trayAt(), .35f); } if (danger < .6f) wasDanger = false; if (pile.n() > 1) { clinkT -= dt * clampf(pile.clat * 26, 0, 30); if (clinkT <= 0 && pile.clat > .012f) { clinkT = rn.f(.6f, 1.4f); snd(S_CLINK + rn.i(3), clampf(.05f + pile.clat * .55f, 0, .34f), rn.f(.85f, 1.25f)); } }
        nearDrop = leg.p[1] < -6.95f && fabsf(leg.p[0]) < 2.1f; int nt = tableNear(); if (nt != selTab) { selTab = nt; pickBig(); }
        for (Cust& c : cust) { c.gasp -= dt; if (applause > 0) c.clap = .3f; else c.clap -= dt; } poses(dt);
    }
    void endShift() { st = ST_END; float pay = tips - broke; if (pay > bestPay) { bestPay = pay; newPay = true; } if (tallest > bestTall) { bestTall = tallest; newTall = true; } snd(S_END, .6f); save(); in.lh = false; }

    // ---- where everybody's arms and legs are
    static void ease(Pose& a, const Pose& b, float k, bool& init) { if (!init) { a = b; init = true; return; } auto f = [&](float& x, float y) { x += (y - x) * k; }; auto g = [&](vec3& x, vec3 y) { x = x + (y - x) * k; }; f(a.hip, b.hip); f(a.leanF, b.leanF); f(a.leanS, b.leanS); f(a.twist, b.twist); g(a.look, b.look); f(a.lid, b.lid); f(a.brow, b.brow); f(a.nod, b.nod); a.legYaw += wrapAngle(b.legYaw - a.legYaw) * k; for (int s = 0; s < 2; s++) { g(a.h[s].p, b.h[s].p); g(a.h[s].F, b.h[s].F); g(a.h[s].N, b.h[s].N); a.h[s].fork = b.h[s].fork; a.foot[s] = b.foot[s]; } a.mouth = b.mouth; }
    static float blink(float t, float seed) { float q = fmodf(t + seed * 7.3f, 3.1f + fmodf(seed, 1.7f)); return q < .14f ? sinf(q / .14f * PI) : 0; }
    void walkLegs(Pose& p, vec3 at, float yaw2, float legYaw, float ph, float sp, float sz) { vec3 d = flatDir(yaw2 + legYaw), side = V(-d.z, 0, d.x); float A = tmin(.30f, sp * .20f); for (int s = 0; s < 2; s++) { float a = ph + (s ? PI : 0); p.foot[s] = at + side * ((s ? -.085f : .085f) * sz) + d * (cosf(a) * A) + V(0, .06f * sz + tmax(0.0f, sinf(a)) * -0.0f + tmax(0.0f, -sinf(a)) * .11f * tmin(1.0f, sp), 0); } p.hip = .845f + .018f * fabsf(sinf(ph)) * tmin(1.0f, sp); p.legYaw = legYaw; }
    void clapHands(Pose& p, const M34& root, float hipY, float ph) { float o = .035f + .085f * fabsf(sinf(ph)); for (int s = 0; s < 2; s++) { float x = s ? 1.f : -1.f; p.h[s].p = mpt(root, V(x * o, hipY + .27f, .27f)); p.h[s].F = mdir(root, norm(V(-x * .15f, .75f, .60f))); p.h[s].N = mdir(root, V(-x, 0, 0)); p.h[s].fork = HAND_FLAT; } }
    static void cheekHands(Pose& p, float z, vec3 at, float ya) { M34 H = PeopleDraw::headOf(z, at, ya, p); for (int s = 0; s < 2; s++) { float x = s ? 1.f : -1.f; p.h[s].p = mpt(H, V(x * .134f, .070f, .040f)); p.h[s].F = norm(mdir(H, V(-x * .10f, 1, .10f))); p.h[s].N = norm(mdir(H, V(-x, 0, -.15f))); p.h[s].fork = HAND_FLAT; } }
    void poses(float dt) {
        vec3 tray = trayAt(); float H = pile.height(); vec3 mid = tray + V(0, H * .55f, 0); if (crashT < 2 && !body.empty()) mid = body[0].p; bool scary = danger > .72f && pile.n() > 4;
        for (Cust& c : cust) {
            const Chair& ch = chr[c.chair]; const Table& t = tab[ch.table]; vec3 at = ch.at(); float ya = ch.ang + PI; M34 root = mT(at.x, 0, at.z) * mRY(ya); Pose p; p.hip = .555f; float tt = time + c.seed; float d = len(V(mid.x - at.x, 0, mid.z - at.z)), z = c.L.size; bool shy = d < 1.9f && scary, stare = (pile.n() > 6 && d < 5.5f) || scary || crashT < 3; p.look = stare ? mid : t.c + V(.25f * sinf(tt * .31f), .9f + .2f * sinf(tt * .23f), .25f * cosf(tt * .27f)); if (!stare && fmodf(tt, 9) > 5.5f) { const Chair& o = chr[(c.chair & ~3) + ((c.chair + 1 + (int)(tt / 9)) & 3)]; p.look = o.at() + V(0, 1.25f, 0); }
            for (int s = 0; s < 2; s++) { float x = s ? 1.f : -1.f; p.foot[s] = mpt(root, V(x * .10f, .06f * z, .27f - .05f * s)); bool lap = t.st != T_EMPTY; p.h[s].p = mpt(root, lap ? V(x * .14f, .672f, tmax(.20f, .17f + .14f * BELLY[c.L.who])) : V(x * .17f, .785f, .37f + .01f * sinf(tt + s))); p.h[s].F = mdir(root, norm(V(-x * .35f, -.05f, 1))); p.h[s].N = V(0, -1, 0); } p.lid = blink(time, c.seed) + .08f; p.leanF = .06f + .02f * sinf(tt * 1.3f); p.mouth = 2;
            if (ch.off > .3f) { p.leanF = -.10f; for (int s = 0; s < 2; s++) { p.h[s].p = mpt(root, V((s ? 1.f : -1.f) * .13f, .675f, tmax(.27f, .17f + .15f * BELLY[c.L.who]))); } p.look = V(leg.p[0], 1.5f, leg.p[1]); }
            else if (ch.st == 1) { p.leanF = .18f; p.brow = .5f; }
            else if (t.st == T_EAT) {   // the fork goes from the plate to where this person's mouth is; whoever stares forgets to eat
                float q = stare ? .1f : fmodf(tt * .32f, 1); float up = smooth(.35f, .55f, q) * smooth(.95f, .78f, q); p.leanF = .13f; vec3 plate = mpt(root, V(-.02f + .03f * sinf(tt * 9) * (1 - up), .785f, .47f)); if (!stare) p.look = up > .3f ? mpt(root, V(0, 1.24f * z, 3)) : plate;
                vec3 mouth = mpt(PeopleDraw::headOf(z, at, ya, p), V(0, .100f, .116f)), X = norm(mixv(norm(V(.80f, -.55f, .15f)), norm(V(.75f, .10f, -.62f)), up)), v = norm(mixv(V(0, -1, 0), V(0, -.85f, .5f), up)), N = norm(v - X * dot(v, X)), F = mdir(root, cross(N, X)); X = mdir(root, X); N = mdir(root, N); vec3 tip = mixv(plate, mouth, up) + flatDir(ya) * (.05f * sinf(up * PI)); p.h[0].fork = 1; p.h[0].F = F; p.h[0].N = N; p.h[0].p = tip - (X * .168f + F * .064f + N * .026f) * z; p.mouth = up > .6f ? 1 : q < .3f && fmodf(tt * 3, 1) < .5f ? 2 : 0; }
            else if (t.st == T_READY) { if (t.t > 14 && fmodf(tt, 6) < 2.2f) { p.h[1].p = mpt(root, V(.27f, 1.30f, .16f)); float w = sinf(tt * 9) * .35f; p.h[1].F = mdir(root, norm(V(w, 1, 0))); p.h[1].N = mdir(root, V(0, 0, 1)); p.look = V(leg.p[0], 1.5f, leg.p[1]); p.mouth = 1; } else p.mouth = fmodf(tt, 5) < 2 ? 0 : 2; } else p.mouth = 0;
            if (shy || c.gasp > 0) { p.mouth = 1; p.brow = 1; p.lid = 0; vec3 aw = at - mid; aw.y = 0; M34 inv = root; float lx = dot(aw, inv.x), lz = dot(aw, inv.z), l = sqrtf(lx * lx + lz * lz) + .01f, k = shy ? .30f : .10f; p.leanS = -lx / l * k; p.leanF = tmin(.25f, lz / l * k); if (c.gasp > 0) cheekHands(p, z, at, ya); }
            else if (c.clap > 0) { clapHands(p, root, p.hip, time * 15 + c.seed); p.mouth = 0; p.brow = .4f; p.look = V(leg.p[0], 1.5f, leg.p[1]); }
            ease(c.P, p, c.clap > 0 ? .5f : tmin(1.0f, dt * 9), c.init); vec3 up = V(0, 1, 0); M34 B = root * mT(0, p.hip, 0) * mRZ(c.P.leanS) * mRX(c.P.leanF); c.head = mpt(B, up * .64f);
        }
        for (Walker& w : wk) { Pose p; M34 root = mT(w.p.x, 0, w.p.z) * mRY(w.yaw); walkLegs(p, w.p, w.yaw, 0, w.ph, w.sp, w.L.size); float d = len(V(mid.x - w.p.x, 0, mid.z - w.p.z)), sw = tmin(1.0f, w.sp); bool stare = (pile.n() > 6 && d < 5) || scary; p.look = stare ? mid : w.p + flatDir(w.yaw + .5f * sinf(time * .4f + w.seed)) * 3 + V(0, 1.45f, 0); for (int s = 0; s < 2; s++) { float x = s ? 1.f : -1.f, a = cosf(w.ph + (s ? 0 : PI)) * .17f * sw; p.h[s].p = mpt(root, V(x * .27f, p.hip - .02f + fabsf(a) * .2f, .03f + a)); p.h[s].F = mdir(root, norm(V(0, -1, .25f + a))); p.h[s].N = mdir(root, V(-x, 0, 0)); } p.lid = blink(time, w.seed) + .08f; p.leanF = .05f * sw; if (w.gasp > 0 || (d < 1.8f && scary)) { p.mouth = 1; p.brow = 1; p.lid = 0; cheekHands(p, w.L.size, w.p, w.yaw); } else if (applause > 0) { clapHands(p, root, p.hip, time * 15 + w.seed); p.look = V(leg.p[0], 1.5f, leg.p[1]); } ease(w.P, p, applause > 0 ? .5f : tmin(1.0f, dt * 12), w.init); w.head = V(w.p.x, w.P.hip + .64f, w.p.z); }
        // the waiter
        vec3 at = V(leg.p[0], 0, leg.p[1]); M34 root = mT(at.x, 0, at.z) * mRY(yaw); Pose p; float sp = sqrtf(leg.v[0] * leg.v[0] + leg.v[1] * leg.v[1]), ly = sp > .15f ? wrapAngle(atan2f(leg.v[0], leg.v[1]) - yaw) : 0, sgn = 1; if (ly > PI * .62f) { ly -= PI; sgn = -1; } if (ly < -PI * .62f) { ly += PI; sgn = -1; } walkLegs(p, at, yaw, ly, leg.ph * sgn, sp, 1); if (brace) p.hip -= .07f;
        M34 T = Stack::frameOf(tray, pile.tilt[0], pile.tilt[1], 0); vec3 f = flatDir(yaw), R = V(-f.z, 0, f.x), F = norm(f * .75f + R * .65f); F = norm(F - T.y * dot(F, T.y)); p.h[0].N = T.y; p.h[0].F = F; p.h[0].p = tray - T.y * .032f - F * .055f; p.h[0].fork = HAND_FLAT; float tx = dot(V(pile.tilt[0], 0, pile.tilt[1]), R), tf = dot(V(pile.tilt[0], 0, pile.tilt[1]), f); float out = .5f + smooth(.4f, 1, danger) * .5f;
        p.h[1].p = mpt(root, V(.30f + .13f * out, p.hip + .10f + .26f * out - tx * .6f, .06f + .10f * cosf(leg.ph) * tmin(1.0f, sp) * (1 - out))); p.h[1].F = mdir(root, norm(V(1, -.25f + .5f * out, .15f))); p.h[1].N = V(0, -1, 0); p.look = danger > .5f && pile.n() > 2 ? tray + V(0, H * .8f, 0) + f * .1f : at + f * 3 + V(0, 1.3f, 0); p.leanS = tx * .5f + (pile.n() ? -.03f : 0); p.leanF = .04f + tf * .4f + sp * .02f; p.lid = blink(time, 3.3f) + .05f; p.brow = smooth(.5f, .95f, danger); p.mouth = danger > .85f || crashT < 1.6f ? 1 : 2;
        if (crashT < 2.2f && !pile.n() && applause > 0) { p.h[1].p = mpt(root, V(.44f, p.hip + .22f, .12f)); p.h[1].F = mdir(root, norm(V(.9f, .35f, .3f))); p.h[1].N = V(0, 1, 0); } else if (applause > 0 && !pile.n()) { p.leanF = .34f * smooth(0, .6f, applause) * smooth(2.4f, 1.8f, applause); p.mouth = 0; }
        ease(meP, p, tmin(1.0f, dt * 14), meInit); meP.h[0] = p.h[0]; for (int s = 0; s < 2; s++) meP.foot[s] = p.foot[s];
    }
#include "draw.h"
#include "screens.h"
};
