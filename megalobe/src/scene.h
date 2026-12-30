// scene.h - what gets drawn: camera, daylight, everything that moves, the HUD, the map and the menus.
#pragma once
#include "audio.h"
#include "ui.h"

enum Page { PG_PLAY, PG_TITLE, PG_PAUSE, PG_SET, PG_SHOP, PG_KEYS, PG_MAP, PG_DEV, PG_MAKE };
struct Settings { int sens = 5, vol = 7, scale = 10, fov = 62, sway = 1, clock = 0, shadows = 1, lens = 1; };
static const char* const LENS_NAME[] = { "PLAIN", "LOOMING", "TOWERING" };
static const float LENS_K[] = { 0, 1, 1.8f };
static const char* const SWAY_NAME[] = { "LIKE REAL TOWERS", "STRONG", "QUEASY", "TERRIFYING" };
static const float SWAY_K[] = { .7f, 1.5f, 3, 5 };
static const char* const CLOCK_NAME[] = { "RUNNING", "MORNING", "NOON", "EVENING", "DUSK", "NIGHT" };
static const float CLOCK_AT[] = { -1, 8.4f, 12.8f, 17.4f, 18.7f, 23 };

struct Scene {
    Game& G; City& C; Ui ui; Settings set;
    int page = PG_TITLE, back = PG_TITLE, sel = 0;
    vec3 eye = { 0, 0, 0 }; float ey = 0, ep = 0, er = 0, follow = 0; vec3 swayWas = { 0, 0, 0 }; float swayV = 0, titleA = 0, titleR = 1100; Page lastPage = PG_TITLE; vec3 lastEye = { 0, 0, 0 };
    std::vector<Prop> beacon, extra; struct Orbit { vec3 c; float r, w, a; }; std::vector<Orbit> heli, flock; float planeX = 0, blimpR = 1;
    std::vector<Line> drones; float jetNear = 0; // small ones, back and forth. The rest of what flies is in sky.h
    float lensDeg = 0, lensHaze = 1, rushV = 0, tilt = 0, off_ = 0; vec3 offN = { 0, 0, 0 }, asideV = { 0, 0, 0 }; // see lens(); swinging; and off_: arms stretched, away from the wall
    bool cut = true; float adapt = 1; std::vector<std::pair<float, float>> pins;
    Scene(Game& g) : G(g), C(g.C) {}

    float fade = 0; // how far one sees in the downtown without an end, 0: as far as the air lets one
    void adopt(Scene& o, vec3 d) { std::swap(beacon, o.beacon); std::swap(drones, o.drones); std::swap(flock, o.flock); eye -= d; lastEye -= d; extra.clear(); } // see Game::adopt
    void newPiece() { // small things in the air, every block has its own
        heli.clear(); flock.clear(); drones.clear(); std::vector<std::vector<Orbit>> f(GZ); std::vector<std::vector<Line>> l(GZ);
        spread(GZ, [&](int j) { for (int i = 0; i < GX; i++) {
            u32 r = hs3(C.wi(i), C.wj(j), 403) | 1; const float X = (float)i * CELL, Z = (float)j * CELL;
            if (rnd01(r) < .05f) { Orbit o = { V(X + CELL * rnd01(r), 14 + 90 * rnd01(r), Z + CELL * rnd01(r)), 18 + 26 * rnd01(r), 0, 6 * rnd01(r) }; o.w = (rnd01(r) < .5f ? -1 : 1) * 9 / o.r; bool ok = true; for (int k = 0; k < 20 && ok; k++) ok = !C.solidAt(o.c + V(cosf(k * .314f) * o.r, 0, sinf(k * .314f) * o.r)); if (ok) f[j].push_back(o); }
            r = hs3(C.wi(i), C.wj(j), 404) | 1;
            for (int n = 0; n < 2; n++) { const bool az = rnd01(r) < .5f; const float c = (az ? X : Z) + (rnd01(r) < .5f ? -3 : 3), s = (az ? Z : X) + 20, L = 120 + 230 * rnd01(r), y = 9.5f + 26 * rnd01(r) * rnd01(r), v = 7 + 6 * rnd01(r); if (rnd01(r) > .35f) continue; Line q = { az ? V(c, y, s) : V(s, y, c), az ? V(c, y, s + L) : V(s + L, y, c), v }; if (clear(q.a, q.b, 1, 3)) l[j].push_back(q); }
        } });
        for (int j = 0; j < GZ; j++) flock.insert(flock.end(), f[j].begin(), f[j].end()), drones.insert(drones.end(), l[j].begin(), l[j].end());
    }
    void newCity() { // things that depend on what was built
        beacon.clear(); heli.clear(); cut = true;
        for (const Mass& m : C.mass) if (m.kind == K_SOLID && m.bld && m.x1 - m.x0 <= 4 && m.z1 - m.z0 <= 4 && m.y1 > 900 && m.y1 - m.y0 > 16) { Prop p = { M_BEACON, (m.x0 + m.x1) * .125f, m.y1 * VX, (m.z0 + m.z1) * .125f, 0, (int)m.bld, 0xffffff }; beacon.push_back(p); }
        for (const Pad& q : C.pad) if (C.bld[q.bld].size) for (int k = 0; k < 2; k++) { Prop p = { M_BEACON, q.p.x + (k ? 7.f : -7.f), q.p.y, q.p.z + (k ? 7.f : -7.f), 0, q.bld, 0xffffff }; beacon.push_back(p); }
        if (C.endless) { newPiece(); return; }
        u32 r = C.seed * 77 + 5;
        for (int n = 0; n < 900 && heli.size() < 16; n++) { Orbit o = { V(300 + (CITY_X - 600) * rnd01(r), 120 + 1500 * rnd01(r) * rnd01(r), 300 + (CITY_Z - 600) * rnd01(r)), 120 + 300 * rnd01(r), 0, 6 * rnd01(r) }; o.w = (rnd01(r) < .5f ? -1 : 1) * 38 / o.r; bool ok = true; for (int k = 0; k < 90 && ok; k++) for (int q = 0; q < 3 && ok; q++) ok = !C.solidAt(o.c + V(cosf(k * .0698f) * (o.r + 14 * (q - 1)), 0, sinf(k * .0698f) * (o.r + 14 * (q - 1)))); if (ok) heli.push_back(o); }
        C.lap("helicopters"); routes(r);
        std::vector<const Bld*> high_; for (const Bld& b : C.bld) if (b.H > 2500) high_.push_back(&b);
        float best = 0; for (float x = I0 * CELL + 200; x < (I0 + DGX) * CELL - 100; x += 50) { float d = 1e9f; for (const Bld* b : high_) d = tmin(d, fabsf(b->cx - x) - b->hx); if (d > best && d < 350) best = d, planeX = x; }
        titleA = 0; float far_ = -1; const vec3 mid = V(HWY_X, 700, (C.strad0 + 2.5f) * CELL); // somewhere with a view of the big one
        for (int k = 0; k < 24; k++) for (float R = 900; R < 1700; R += 200) { const float a = k * PI / 12; const vec3 e = mid + V(sinf(a) * R, -420, cosf(a) * R); const float out_ = GX < 40 || GZ < 40 ? 900.f : 0; if (e.z < -out_ || e.z > CITY_Z + out_ || e.x < -out_ || e.x > CITY_X + out_) continue; float t = 0; const vec3 d = norm(mid - e); while (t < R - 250 && !C.solidAt(e + d * t) && !C.solidAt(e + V(0, -30, 0))) t += 6; const vec3 si = cross(d, UP); const float q = t - fabsf(R - 1300) * .3f + 60 * cosf(a - .5f) + (clear(e, e + d * (R - 330), 60, 12) ? 700 : 0) + (clear(e + si * 60, e + si * 160 + d * 200, 30, 12) ? 150 : 0) + (clear(e - si * 60, e - si * 160 + d * 200, 30, 12) ? 150 : 0); if (q > far_) far_ = q, titleA = a, titleR = R; }
        C.lap("title"); LOG("      ms: %s", C.lap.s.c_str());
    }
    bool clear(vec3 a, vec3 b, float R, float step) const { return G.sky.clear(a, b, R, step); }
    void routes(u32& r) { // where everything that flies can go without hitting anything
        flock.clear(); drones.clear(); const int more = tmax(1, tmin(8, GX * GZ / 6000));
        for (int n = 0; n < 1500 * more && flock.size() < (size_t)150 * more; n++) { Orbit o = { V(CITY_X * rnd01(r), 14 + 90 * rnd01(r), CITY_Z * rnd01(r)), 18 + 26 * rnd01(r), 0, 6 * rnd01(r) }; o.w = (rnd01(r) < .5f ? -1 : 1) * 9 / o.r; bool ok = true; for (int k = 0; k < 20 && ok; k++) ok = !C.solidAt(o.c + V(cosf(k * .314f) * o.r, 0, sinf(k * .314f) * o.r)); if (ok) flock.push_back(o); } C.lap("birds");
        choose(r, 6000 * more, (size_t)900 * more, drones, [&](u32& r) { const bool az = rnd01(r) < .5f; const float c = floorf(rnd01(r) * (az ? GX : GZ)) * CELL + (rnd01(r) < .5f ? -3 : 3), s = floorf(rnd01(r) * ((az ? GZ : GX) - 4)) * CELL + 20, L = 120 + 230 * rnd01(r), y = 9.5f + 26 * rnd01(r) * rnd01(r); Line l = { az ? V(c, y, s) : V(s, y, c), az ? V(c, y, s + L) : V(s + L, y, c), 7 + 6 * rnd01(r) }; return l; }, [&](const Line& l) { return clear(l.a, l.b, 1, 3); });
        C.lap("drones"); G.sky.plan(r); G.sweep(); G.lay(); C.lap("jobs");
    }
    void apply() { G.swayK = SWAY_K[set.sway]; if (set.clock) { G.tod = CLOCK_AT[set.clock]; G.dayLen = 1e9f; } else G.dayLen = 1500; }

    // A tilt shift makes a city look like a toy: nothing but a thin slice of it is sharp, as if it were right in front of the lens. This does the
    // opposite. Everything stays sharp; below a giant the lens gets wider the more it fills the view, so its edges race away to one point; from
    // far off it gets longer, so what stands behind piles up; and the air is thicker, so that every kilometer shows.
    void lens(float dt) {
        const float k = LENS_K[set.lens]; float over = 0, away = 1e9f;
        for (int i : C.bigs) { const Bld& b = C.bld[i]; if (b.size > 3) continue; const float dx = tmax(0.f, fabsf(eye.x - b.cx) - b.hx), dz = tmax(0.f, fabsf(eye.z - b.cz) - b.hz), d = sqrtf(dx * dx + dz * dz); if (b.size == 3) away = tmin(away, d); const vec3 to = norm(V(b.cx - eye.x, 0, b.cz - eye.z)); over = tmax(over, smooth(.75f, 1.45f, atan2f(b.H - eye.y, d + 25)) * smooth(-.3f, .5f, dot(to, dirFrom(ey, 0)) + ep)); }
        const float wide = over * smooth(-.05f, .75f, ep) * 13, narrow = G.mode >= FLY ? smooth(700, 3200, away) * 9 : 0, want = page == PG_TITLE || back == PG_TITLE ? 0 : k * (wide - narrow);
        const float rush = G.mode == FOOT && !G.ground && G.webbed && page != PG_TITLE ? smooth(16, 58, len(G.vel)) * 13 : page != PG_TITLE && G.mode != FOOT && G.mode != RIDE ? smooth(45, 480, len(G.veh[G.cur].vel)) * 26 + smooth(480, 1900, len(G.veh[G.cur].vel)) * 14 : 0; rushV = cut ? rush : damp(rushV, rush, 3, dt);
        lensDeg = cut ? want : damp(lensDeg, want, 1.5f, dt); lensHaze = 1 + .22f * k;
    }
    void camera(float dt, float t) { place(dt, t); lens(dt); }
    // Fins and piers stand out from many walls: whoever climbs right beside one leans away from it, so that both hands and the eye have room.
    vec3 aside() const {
        if (!G.cling) return V(0, 0, 0); const vec3 n = G.clingN, s = cross(n * -1.f, UP);
        auto room = [&](float way) { float q = .02f; for (; q < .74f; q += .04f) for (int k = 0; k < 4; k++) if (C.solidAt(G.pos + UP * (k & 1 ? 1.5f : 1.75f) + n * (k & 2 ? .5f : .05f) + s * (way * q))) return q - .02f; return q; };
        const float l = room(-1), r = room(1), w = .36f; return s * (l < w && l <= r ? tmin(w - l, (r - l) * .5f) : r < w ? -tmin(w - r, (l - r) * .5f) : 0.f);
    }
    void place(float dt, float t) {
        er = 0;
        if (page == PG_TITLE || (back == PG_TITLE && page != PG_PLAY)) { const float a = titleA + .05f * sinf(t * .05f); const vec3 m = V(HWY_X, 0, (C.strad0 + 2.5f) * CELL); eye = m + V(sinf(a) * titleR, 280, cosf(a) * titleR); const vec3 d = V(HWY_X, 280 + titleR * .42f, m.z) - eye; ey = yawOf(d) - .12f; ep = atan2f(d.y, len(flat(d))); return; }
        if (G.mode == FOOT) { const vec3 lean = aside(); asideV = cut ? lean : asideV + (lean - asideV) * (1 - expf(-12 * dt)); eye = G.pos + V(0, 1.65f, 0); if (G.cling || !C.solidAt(eye + asideV)) eye += asideV; { float free_ = 0; if (G.cling) { offN = G.clingN; while (free_ < .5f && !C.solidAt(eye + offN * (free_ + .3f))) free_ += .05f; } off_ = cut ? free_ : damp(off_, free_, 9, dt); if (!G.cling && off_ > 0 && C.solidAt(eye + offN * (off_ + .15f))) off_ = 0; eye += offN * off_; } ey = G.yaw; ep = G.pitch; const float lean_ = G.web ? clampf(dot(norm(G.webEnd() - eye), cross(dirFrom(ey, 0), UP)) * .22f, -.16f, .16f) : 0; tilt = cut ? lean_ : damp(tilt, lean_, 4, dt); er = tilt; if (G.trip.state == 3) eye.y += .004f * sinf(t * 31) * sinf(t * 3); }
        else {
            const Veh& v = G.veh[G.cur]; if (v.guest || v.jet()) { seat(v, t); sway(dt); return; } const bool h = v.heli() || G.mode == FLY, big = v.mesh == M_BUS || v.mesh == M_TRUCK;
            follow = h ? v.yaw : wrapAngle(v.yaw - wrapAngle(v.yaw - follow) * expf(-7 * dt)); if (fabsf(wrapAngle(v.yaw - follow)) > 1.2f) follow = v.yaw;
            if (G.first && !v.heli() && !big) { eye = v.pos + turned(v.mesh == M_BIKE ? V(0, 1.78f, .12f) : V(-.35f, 1.15f, -.2f), v.yaw, v.pitch, v.roll); ey = v.yaw + G.camYaw; ep = v.pitch * cosf(G.camYaw) + G.camPitch - (v.mesh == M_BIKE ? .14f : .02f); er = v.roll * cosf(G.camYaw); }
            else if (G.first) { eye = v.pos + rotY(V(h ? 0 : -.35f, h ? 1.7f : 2.3f, h ? -1.6f : -4), v.yaw); ey = v.yaw + G.camYaw; ep = v.pitch * .7f + G.camPitch; er = v.roll * .5f; }
            else { ey = follow + G.camYaw; ep = -.13f + (h ? .03f : 0) + G.camPitch; const vec3 a = v.pos + V(0, h ? 5.2f : big ? 3.2f : 1.7f, 0), d = -dirFrom(ey, ep); const float D = h ? 14.f : big ? 14.f : 6.6f; float q = .6f; while (q < D && !C.solidAt(a + d * (q + .5f))) q += .3f; eye = a + d * tmin(q, D); if (eye.y < .4f) eye.y = .4f; }
        }
        sway(dt);
    }
    // In the jet the eye goes ahead of the nose: one looks at where it will be. A passenger looks around freely
    static float girth(const RideId& r) { return r.kind == R_TRAIN ? -3.25f : r.kind == R_BLIMP ? -2.75f : r.kind == R_LINER ? -.5f : 0; } // where the cabin sits in what one rides in, up from where it does in a plane
    static bool pod(const RideId& r) { return r.kind == R_TAXI || (r.kind == R_OWN && !r.i); }
    void seat(const Veh& v, float t) {
        if (G.first) {
            const bool j = v.jet(); vec3 q = j ? V(0, 2.75f, v.super() ? -5.9f : -3.4f) : v.mesh == M_FLYCAR ? V(.35f, 1.15f, -.2f) : pod(G.rid) ? V(0, 1.5f, -.6f) : V(-1.5f, 5.125f + girth(G.rid), -4); const vec3 c = V(0, j ? 2.1f : 0.f, 0); eye = v.pos + c + turned(q - c, v.yaw, v.pitch, v.roll);
            const float a = j ? wrapAngle(v.aimY - v.yaw) * .5f : G.camYaw; ey = v.yaw + a; ep = clampf((v.pitch + (j ? (v.aimP - v.pitch) * .5f : 0)) * cosf(a) + (j ? 0 : G.camPitch), -1.5f, 1.5f); er = v.roll * cosf(a); if (v.burn) eye.y += .006f * sinf(t * 97); return;
        }
        ey = v.jet() ? v.aimY : v.yaw + G.camYaw; ep = v.jet() ? clampf(v.aimP * .9f - .10f, -1.45f, 1.4f) : clampf(G.camPitch - .12f, -1.45f, 1.4f); er = v.jet() ? v.roll * .12f : 0; static const float D_[] = { 11, 46, 42, 24, 62, 11 }; const float D = v.super() && v.jet() ? 26.f : v.jet() ? 19.f : G.rid.kind == R_OWN && G.rid.i ? 46.f : D_[tmax(0, G.rid.kind)];
        const vec3 a = v.pos + V(0, v.jet() ? D * .19f : D * .12f, 0), d = -dirFrom(ey, ep); float q = .6f; while (q < D && !C.solidAt(a + d * (q + .5f))) q += .4f; eye = a + d * tmin(q, D); if (eye.y < .4f) eye.y = .4f; if (v.burn) eye += V(sinf(t * 71), sinf(t * 83), 0) * .03f;
    }
    void sway(float dt) { // one feels it when the floor goes away sideways
        const int b = G.mode == FOOT ? (G.inLift >= 0 ? C.lift[G.inLift].bld : G.ground ? G.who : 0) : G.veh[G.cur].down ? G.veh[G.cur].who : 0;
        const vec3 o = C.off(b, eye.y), sv = (o - swayWas) * (1 / tmax(dt, .001f)); swayWas = o; if (len(sv) < 30) { swayV = damp(swayV, len(sv), 3, dt); if (b) er += clampf(dot(sv, cross(dirFrom(ey, 0), UP)) * .006f, -.05f, .05f); }
    }

    // ---- light and air
    static void put(float* o, vec3 c, float w) { o[0] = c.x; o[1] = c.y; o[2] = c.z; o[3] = w; }
    void air(FrameU& u, float t) {
        const float a = (G.tod - 6.2f) / 12.4f * PI; const vec3 sun = norm(V(cosf(a) * .9f, sinf(a), .38f + .1f * cosf(a)));
        const float h = sun.y, day = smooth(-.10f, .16f, h), low = smooth(-.16f, .02f, h) * (1 - smooth(.10f, .42f, h)), night = 1 - smooth(-.08f, .12f, h);
        const vec3 moon = norm(V(-sun.x, tmax(-sun.y, .35f), -sun.z + .3f));
        const vec3 L = h > .015f ? sun : moon; const float up = smooth(.015f, .10f, h);
        put(u.sun, L, night); put(u.sunC, h > .015f ? mix(V(1.0f, .42f, .16f), V(1.0f, .93f, .82f), smooth(.02f, .45f, h)) * (3.4f * up) : V(.35f, .45f, .7f) * (.07f * (1 - smooth(-.12f, .015f, h))), 0);
        const vec3 zd = V(.115f, .245f, .56f), hd = V(.56f, .70f, .86f), zn = V(.004f, .006f, .014f), hn = V(.016f, .017f, .026f), zl = V(.10f, .15f, .32f), hl = V(.78f, .42f, .26f);
        { // the eye gets used to the shade
            float open_ = 1; if (eye.x > 0 && eye.z > 0 && eye.x < CITY_X && eye.z < CITY_Z) { const int i = tmin(City::SX - 1, (int)(eye.x / (24 * City::SK))), k = tmin(City::SZ - 1, (int)(eye.z / (24 * City::SK))), j = tmin(City::SY - 1, (int)(sqrtf(tmax(0.f, eye.y) / SKY_H) * (City::SY - 1) + .5f)); open_ = C.sky[((size_t)k * City::SY + j) * City::SX + i] / 255.f; }
            bool lit = true; for (float q = 5; q < 2600 && lit; q *= 1.12f) { const vec3 p = eye + L * q; const int i = ifloor(p.x / 8), k = ifloor(p.z / 8); if (i >= 0 && k >= 0 && i < City::HX && k < City::HZ) lit = p.y > C.top[k * City::HX + i]; }
            const bool in_ = G.room && page != PG_TITLE && back != PG_TITLE; const float want = in_ ? lerpf(.62f, 1.25f, day) : lerpf(1, (lit ? 1.f : 1.28f) + .35f * (1 - open_), day);
            memset(u.gate, 0, sizeof u.gate); memset(u.room0, 0, sizeof u.room0); const City::Gate& g = C.gate; if (g.m >= 0 && g.gap > 0) { const Mass& q = C.mass[g.m]; const City::Bank B = City::bankOf(q); u.gate[0] = (float)(q.x0 + B.x); u.gate[1] = (float)(q.y0 + g.row * 16); u.gate[2] = (float)(q.z0 + B.z); u.gate[3] = (float)(g.k * 8 + g.gap); }
            u.grid[0] = (float)GX; u.grid[1] = (float)GZ; u.grid[2] = HWY_X; u.grid[3] = SKY_H; C.focus = eye; u.hall[0] = HALL_Z0; u.hall[1] = HALL_Z1; u.hall[2] = u.hall[3] = 0;
            if (C.endless) { const float w = clampf(tmin(tmin(eye.x, eye.z), tmin(CITY_X - eye.x, CITY_Z - eye.z)) - 60, 300, 3800); fade = fade <= 0 || w < fade ? w : tmin(w, fade + 15); u.hall[3] = fade; }
            if (in_) { const Mass& q = C.mass[G.room]; const float s = (float)City::shellOf(q); const vec3 o = C.off(q.bld, eye.y) - eye; put(u.room0, V((q.x0 + s) * VX, q.y0 * VX, (q.z0 + s) * VX) + o, 1); put(u.room1, V((q.x1 - s) * VX, q.y1 * VX, (q.z1 - s) * VX) + o, 1); } adapt = cut ? want : damp(adapt, want, 1.6f, 1 / 60.f);
        }
        const vec3 zen = mix(mix(zn, zd, day), zl * (.35f + .65f * day), low * .8f), hor = mix(mix(hn, hd, day), hl * (.25f + .75f * day), low * .8f);
        put(u.zen, zen, (float)fmod(C.wx(), 340)); put(u.hor, hor, (float)fmod(C.wz(), 340)); put(u.amb, (zen * .55f + hor * .72f + V(.10f, .07f, .03f) * day) * 1.45f + V(.010f, .009f, .011f) * night, 0); put(u.bounce, (hor + V(.25f, .18f, .08f) * day) * (.34f + .06f * day) + V(.016f, .011f, .007f) * night, 0); put(u.glow, mix(V(1, .85f, .6f) * .55f, V(1, .42f, .14f) * .9f, low) * smooth(-.14f, .02f, h), 0);
        put(u.disc, sun, 0); u.cam[3] = (float)fmod(t, 3600.0); u.cloud[0] = 1550; u.cloud[1] = 520; u.cloud[2] = .56f; u.cloud[3] = 0;
        // after 117 km all the noise in the clouds begins again
        u.windv[0] = (float)fmod(G.t * 7 + C.wx(), 117000); u.windv[1] = (float)fmod(G.t * 4 + C.wz(), 117000); u.windv[2] = lerpf(1.7f, .62f, day) * adapt; u.windv[3] = lerpf(1.0f, 1.25f, low) * lensHaze;
        if (G.storm > 0 && page != PG_TITLE && back != PG_TITLE) { // the last job
            const float s = G.storm; auto gray = [&](float* c, float k) { const float g = (c[0] + c[1] + c[2]) / 3; for (int i = 0; i < 3; i++) c[i] = lerpf(c[i], (i == 2 ? 1.12f : .96f) * g * k, .85f * s); }; for (int i = 0; i < 3; i++) u.sunC[i] *= 1 - .8f * s, u.glow[i] *= 1 - .8f * s; gray(u.zen, .8f); gray(u.hor, .7f); gray(u.amb, .85f); u.cloud[2] = lerpf(.56f, .86f, s); u.windv[3] *= 1 + 1.1f * s;
        }
        memset(u.headP, 0, sizeof u.headP); memset(u.headD, 0, sizeof u.headD);
        if (page != PG_TITLE && back != PG_TITLE) {
            if (G.mode != FOOT && night > .05f) { const Veh& v = G.veh[G.cur]; const bool h = v.wings() && !v.guest && G.mode == FLY; for (int k = 0; k < 2 && !v.guest; k++) { const vec3 p = v.pos + rotY(V(h ? 0 : k ? .7f : -.7f, .75f, v.super() ? -12.f : v.jet() ? -8.f : -2.3f), v.yaw) - eye, d = dirFrom(v.yaw, h ? -.55f : -.07f); if (h && k) break; put(u.headP[k], p, (h ? 900 : 70) * night); put(u.headD[k], d, h ? .90f : .80f); } }
            else if (G.mode == FOOT && night > .05f && G.pos.y > 30) { put(u.headP[0], V(0, -.3f, 0), 5 * night); put(u.headD[0], dirFrom(ey, ep), .78f); }
        }
    }

    // ---- everything that is a model
    std::vector<Draw>* out = 0;
    void add(int mesh, vec3 p, float yaw, vec3 tint = { 1, 1, 1 }, float still = 1, float pitch = 0, float roll = 0, float scale = 1, float glow = 0) { const vec3 q = p - eye; Draw d = { mesh, { { q.x, q.y, q.z, yaw }, { pitch, roll, scale, glow }, { tint.x, tint.y, tint.z, still } } }; out->push_back(d); }
    static vec3 rgb(u32 c) { return V(powf((c >> 16 & 255) / 255.f, 2.2f), powf((c >> 8 & 255) / 255.f, 2.2f), powf((c & 255) / 255.f, 2.2f)); }
    void copter(vec3 p, float yaw, float pitch, float roll, u32 tint, float turn, float still) {
        add(M_HELI, p, yaw, rgb(tint), still, pitch, roll);
        auto at = [&](vec3 v) { float c = cosf(roll), s = sinf(roll); v = V(v.x * c - v.y * s, v.x * s + v.y * c, v.z); c = cosf(pitch); s = sinf(pitch); v = V(v.x, v.y * c - v.z * s, v.y * s + v.z * c); return p + rotY(v, yaw); };
        add(M_ROTOR, at(V(0, 3.4f, 0)), yaw + turn, V(1, 1, 1), 0, pitch, roll); add(M_TROTOR, at(V(.3f, 1.9f, 7.6f)), yaw, V(1, 1, 1), 0, pitch + turn * 3, roll);
    }
    void vehicle(int mesh, vec3 p, float yaw, float pitch, float roll, u32 tint, float still, float turn = 0, const Veh* v = 0, bool manned = false) {
        if (mesh == M_HELI) { copter(p, yaw, pitch, roll, tint, turn, still); return; }
        const bool sj = mesh == M_SJET; if (mesh != M_JET && !sj) { add(mesh, p, yaw, rgb(tint), still, pitch, roll); if (mesh == M_BIKE && manned) add(M_RIDER, p, yaw, rgb(tint), still, pitch, roll); return; }
        const vec3 c = V(0, 2.1f, 0), o = p + c - turned(c, yaw, pitch, roll); add(mesh, o, yaw, rgb(tint), still, pitch, roll); if (!v || v->down || v->air < 50) add(sj ? M_SGEAR : M_GEAR, o, yaw, V(1, 1, 1), still, pitch, roll);
        if (sj && v && manned && v->spin > .5f) for (int k = 0; k < 2; k++) for (int c_ = 0; c_ < 2; c_++) { // a long flame with a white hot one inside
            const float s = (v->burn ? 1.45f + .35f * smooth(300, 1700, v->air) : .75f + .35f * smooth(40, 800, v->air)) * (1 + .08f * sinf(turn * 40 + k * 2)) * (c_ ? .55f : 1.f); add(M_FLAME, o + turned(V(k ? 3.f : -3.f, 2.125f, 10.3f), yaw, pitch, roll), yaw, c_ ? V(1.f, .95f, .85f) * (v->burn ? 4.f : 1.5f) : v->burn ? V(.55f, .45f, 1.f) * 2.6f : V(.30f, .45f, 1.f) * .9f, 0, pitch, roll, s); }
        else if (v && manned && v->spin > .5f) for (int k = 0; k < 2; k++) { const float s = (v->burn ? 1.5f : .55f + .25f * smooth(20, 250, v->air)) * (1 + .10f * sinf(turn * 40 + k * 2)); add(M_FLAME, o + turned(V(k ? .625f : -.625f, 2.19f, 6.6f), yaw, pitch, roll), yaw, v->burn ? V(1.f, .42f, .16f) * 2.4f : V(.35f, .50f, 1.f) * .9f, 0, pitch, roll, s * (v->burn ? .95f : .85f)); }
    }
    void inside_(const Veh& v) { // of what one sits in
        const vec3 one = V(1, 1, 1); if (v.jet()) { const vec3 c = V(0, 2.1f, 0); add(M_PIT, v.pos + c - turned(c - V(0, 0, v.super() ? -2.5f : 0.f), v.yaw, v.pitch, v.roll), v.yaw, one, 0, v.pitch, v.roll); return; }
        if (v.guest && v.mesh != M_FLYCAR) { const bool p = pod(G.rid); add(p ? M_POD : M_CABIN, v.pos + (p ? V(0, 0, 0) : turned(V(0, girth(G.rid), 0), v.yaw, v.pitch, v.roll)), v.yaw, one, 0, v.pitch, v.roll); return; }
        if (v.mesh == M_BIKE) add(M_BIKE, v.pos, v.yaw, rgb(v.tint), 0, v.pitch, v.roll); else if (!v.heli() && v.mesh != M_BUS && v.mesh != M_TRUCK) add(M_DASH, v.pos, v.yaw, one, 0, v.pitch, v.roll);
    }
    void alive(float t) { // what goes on whether one is there or not. t repeats itself for nobody, so all of this is only sums
        const double wx = C.wx(), wz = C.wz(); // whoever counts from where they are, counts from the middle of the world
        for (const Prop& p : C.smoke) { // smoke, steam
            const vec3 q = V(p.x, p.y, p.z); const float S = p.yaw, d = len(q - eye); if (d > 1800 + 900 * S) continue; const int n = d > 2500 ? 7 : 12; const float life = 14 + 5 * S;
            for (int k = 0; k < n; k++) { const float u = (float)fmod(t / life + k / (float)n + (p.x + wx) * .01 + 1e6, 1), a = k * 2.4f + (float)fmod(p.z + wz, 2 * 3.14159265358979), w = u * u * 34 * S, g = (.30f + 1.5f * u) * (S > 5 ? 1.7f : .75f) * S * (1 - smooth(.72f, 1, u)); if (g < .05f) continue; const float c = S < 3 ? .62f : .90f; add(M_PUFF, q + C.off(p.bld, p.y) + V(w * .85f + sinf(a) * u * 6 * S, (u * (2 - u)) * 40 * S, w * .4f + cosf(a) * u * 6 * S), a + t * .05f, V(c, c, c * .98f), .5f, 0, 0, g); }
        }
        for (const Prop& p : C.crane) if (len(V(p.x, p.y, p.z) - eye) < 4000) add(M_CRANE, V(p.x, p.y, p.z), p.yaw + 1.3f * (float)sin(t * .045 + p.x + wx), V(1, 1, 1), .6f);
        for (size_t i = 0; i < C.gondola.size(); i++) { const City::Gondola& g = C.gondola[i]; const float lo = g.y0 + 4, hi = g.y1 - 16, y = lerpf(lo, hi, .5f + .5f * (float)sin(t * .8 / tmax(30.f, hi - lo) + (C.endless ? g.x + g.z + wx + wz : i * 1.7))); const vec3 q = V(g.x, y, g.z); if (len(q - eye) > 1100) continue; const vec3 o = V(g.face == 0 ? -1.f : g.face == 1 ? 1.f : 0, 0, g.face == 2 ? -1.f : g.face == 3 ? 1.f : 0); add(M_GONDOLA, q + o * .15f + C.off(g.bld, y), yawOf(o * -1), V(.9f, .45f, .10f), .5f); }
        jetNear = 0; static const float SEEN[] = { 2600, 11000, 11000, 5000, 1e9f }; G.sky.each(G.t, [&](const RideId& d, const Pose& p) { // taxis, planes, trains, the blimp
            if (G.mode == RIDE && d == G.rid) return; const float q = len(p.p - eye); if (d.kind == R_PLANE || d.kind == R_LINER) jetNear = tmax(jetNear, 1 - smooth(30, 1300, q)); if (q > SEEN[d.kind]) return; const Look3 l = Sky::look(d); add(l.mesh, p.p, p.yaw, rgb(l.tint), .5f, p.pitch); });
        for (size_t i = 0; i < G.sky.stops.size(); i++) if (G.cabHere((int)i) && len(G.sky.stops[i].p - eye) < 2600) add(M_AIRTAXI, G.sky.stops[i].p, G.sky.stops[i].yaw, rgb(0xf0b020)); if (G.tourHere()) add(P_JET, G.sky.fly[4][0].p, G.sky.fly[4][0].yaw, rgb(0xd07a20));
        for (size_t i = 0; i < drones.size(); i++) { const Line& l = drones[i]; if (len(l.a - eye) > 620) continue; const float L = len(l.b - l.a), u = fmodf(t * l.v + (C.endless ? l.v * 977.f : i * 37.f), 2 * L), q = u < L ? u : 2 * L - u; const vec3 p = mix(l.a, l.b, q / L); if (len(p - eye) < 260) add(M_DRONE, p + V(0, .25f * sinf(t * 2 + i), 0), yawOf((l.b - l.a) * (u < L ? 1 : -1)), V(1, 1, 1), .5f, -.12f); }
        for (size_t i = 0; i < flock.size(); i++) { const Orbit& o = flock[i]; if (len(o.c - eye) > 520) continue; for (int k = 0; k < 9; k++) { const float a = o.a + t * o.w + .16f * k * (o.w > 0 ? -1 : 1), s = o.w > 0 ? 1.f : -1.f, R = o.r + 3 * sinf(k * 2.1f + t * .4f); add(((int)(t * 6 + k * 1.7f) & 1) ? M_BIRD_B : M_BIRD, o.c + V(cosf(a) * R, sinf(k * 5.f + t * .7f) * 1.6f, sinf(a) * R), yawOf(V(-sinf(a) * s, 0, cosf(a) * s)), (C.endless ? (int)(o.r * 8) : (int)i) % 3 ? V(.55f, .56f, .60f) : V(.12f, .12f, .13f), .5f, 0, -.35f * s); } }
        if (eye.y > C.skyY - 202 && eye.y < C.skyY + 298) for (const City::Strip& s : C.sky2) for (int k = 0; k < 40; k++) { // passengers
            const float v = 1.1f + .5f * hf(k, 1, 1), L = 90, b = s.z0 + 12 + (s.z1 - s.z0 - 120) * hf(k, 2, 2), u = fmodf(t * v + 200 * hf(k, 3, 3), 2 * L); const vec3 p = V(s.x + 8 + 11 * hf(k, 4, 4), C.skyY, b + (u < L ? u : 2 * L - u)); if (len(p - eye) < 260) add((k & 1 ? M_LADY : M_MAN) + ifloor(fmodf(t * v * 1.7f + k * .3f, 2)) + 1, p, u < L ? PI : 0, rgb(carColor(hs(k))), .5f); }
    }
    enum { Q_STAND_ = Models::Q_STAND, Q_SIT_ = Models::Q_SIT, Q_CHEER_ = Models::Q_CHEER, Q_POINT_ = Models::Q_POINT, Q_SPRAY_ = Models::Q_SPRAY, Q_GUITAR_ = Models::Q_GUITAR };
#include "life.inl"
    void things(float t) {
        const float low = eye.y; const int ci = ifloor(eye.x / CELL), cj = ifloor(eye.z / CELL); const Traffic& T = G.T;
        static const float FAR_[P_KINDS] = { 700, 420, 110, 160, 130, 260, 1100, 1100, 1100, 900, 130, 180, 1500, 900, 900, 900, 900, 900, 900, 220, 9000, 260, 160, 500, 220, 420, 350, 220, 700, 500, 200, 450, 220, 450, 300, 300, 320 };
        if (low < 1300) for (int j = tmax(0, cj - 14); j <= tmin(GZ - 1, cj + 14); j++) for (int i = tmax(0, ci - 14); i <= tmin(GX - 1, ci + 14); i++) {
            const vec3 m = V((i + .5f) * CELL, 0, (j + .5f) * CELL); const float d0 = len(m - eye) - 68;
            for (const Prop& p : C.prop[j][i]) { if (d0 > FAR_[p.mesh]) continue; vec3 c = V(1, 1, 1); if (p.mesh == P_SIGNAL) c = rgb(T.lamp(ifloor(p.x / CELL + .5f), ifloor(p.z / CELL + .5f), fabsf(fabsf(p.yaw) - PI / 2) < .1f ? 1 : 0)); else if (p.tint != 0xffffff) c = rgb(p.tint); add(p.mesh, V(p.x, p.y, p.z), p.yaw, c); }
            if (d0 < 650) for (const Parked& p : T.parked[j][i]) if (p.mesh >= 0) add(p.mesh, p.pos, p.yaw, rgb(p.tint));
            if (d0 < 230) for (int k = 0; k < T.CROWD; k++) { Walker w; if (T.walker(i, j, k, w)) add(w.mesh, w.pos, w.yaw, rgb(w.tint), .5f); }
        }
        for (const Prop& p : C.high) { const vec3 q = V(p.x, p.y, p.z); if (len(q - eye) < FAR_[p.mesh]) add(p.mesh, q + C.off(p.bld, p.y), p.yaw, rgb(p.tint), p.bld ? .6f : 1); }
        for (const RoadCar& c : T.car) if (len(c.pos - eye) < 2200) { add(c.mesh, c.pos, c.yaw, rgb(c.tint), .5f, 0, 0, 1, c.siren || c.brake); if (c.mesh == M_BIKE) add(M_RIDER, c.pos, c.yaw, rgb(c.tint), .5f); }
        for (const Stream& f : T.flow) for (const RouteCar& c : f.q) if (len(c.pos - eye) < 3600) { add(c.mesh, c.pos, c.yaw, rgb(c.tint), .5f, c.pitch, 0, 1, c.brake); if (c.mesh == M_BIKE) add(M_RIDER, c.pos, c.yaw, rgb(c.tint), .5f, c.pitch); }
        for (size_t i = 0; i < G.stand.size(); i++) { const Game::Stand& s = G.stand[i]; if (G.t - s.gone < 300) continue; const vec3 p = s.p + C.off(s.bld, s.p.y); if (len(p - eye) < 2500) vehicle(s.mesh, p, s.yaw, 0, 0, s.tint, s.bld ? .6f : 1, .6f); }
        alive(t); living(t); for (const Prop& p : extra) add(p.mesh, V(p.x, p.y, p.z), p.yaw, rgb(p.tint));
        for (size_t i = 0; i < G.veh.size(); i++) { const Veh& v = G.veh[i]; if (v.mesh < 0) continue; const bool own = G.mode != FOOT && G.cur == (int)i && back != PG_TITLE; if (own && G.first) { inside_(v); continue; } if (v.guest) add(v.mesh, v.pos, v.yaw, rgb(v.tint), 0, v.pitch, v.roll); else vehicle(v.mesh, v.pos, v.yaw, v.pitch, v.roll, v.tint, own ? 0.f : v.wings() ? .5f : v.who ? .6f : 1.f, v.heli() ? v.turn : t, &v, own); }
        for (size_t i = 0; i < C.lift.size(); i++) { const vec3 p = G.cab((int)i); if (len(p - eye) < 2500) add(M_CAB, p, C.lift[i].dir > 0 ? PI : 0, V(1, 1, 1), G.inLift == (int)i ? 0.f : .5f); }
        for (const Prop& p : beacon) add(M_BEACON, V(p.x, p.y, p.z) + C.off(p.bld, p.y), 0, V(1, 1, 1), .5f, 0, 0, clampf(len(V(p.x, p.y, p.z) - eye) / 900, .5f, 4));
        for (const Orbit& o : heli) { const float a = o.a + t * o.w, s = o.w > 0 ? 1.f : -1.f; const vec3 p = o.c + V(cosf(a) * o.r, 0, sinf(a) * o.r), d = V(-sinf(a) * s, 0, cosf(a) * s); copter(p, yawOf(d), -.12f, -.2f * s, 0x9c2f22, t * 34, .5f); }
        if (!C.endless) for (int k = 0; k < 2; k++) { const float z = fmodf(t * 150 + k * 9000.f, 18000) - 7000; add(M_PLANE, V(planeX + k * 30, 2900 + k * 900.f, k ? z : 3800 - z), k ? PI : 0, V(1, 1, 1), .5f); }
        if (page == PG_TITLE || back == PG_TITLE) return;
        const float gl = .6f + .25f * sinf(t * 3); jobs(t, gl);
        { // the ways up
            const vec3 blue = V(.02f, .20f, .9f) * (gl + .2f), m = G.me(); for (const Lift& l : C.lift) { const vec3 p = V(l.x, l.stop[0], l.z + l.dir * 3.4f) + C.off(l.bld, l.stop[0]); if (len(p - eye) < 900) add(M_PINPOST, p, t * .5f, blue, 0); }
            for (size_t i = 0; i < G.sky.stops.size(); i++) if (G.cabHere((int)i) && G.mode < FLY && len(G.sky.stops[i].p - eye) < 900 && len(G.sky.stops[i].p - eye) > 45) add(M_PINPOST, G.sky.stops[i].p, t * .5f, V(1.f, .50f, .03f) * (gl * lerpf(.10f, .8f, smooth(20, 160, len(G.sky.stops[i].p - eye)))), 0, 0, 0, 2.3f);
            if (G.mode < FLY) C.homes(m, 70, [&](int i) { const Game::Hoist& h = G.hoist(i); if (h.state != 1) return; if (G.ring == i && G.mode == FOOT) return; if (m.y < 30 && !h.door) add(M_PINPOST, h.g, t * .5f, blue, 0, 0, 0, .4f); if (fabsf(m.y - h.r.y) < 30) add(M_PINPOST, h.r + C.off(i, h.r.y), t * .5f, blue, 0, 0, 0, .4f); });
            if (G.mode < FLY && m.y < 30 && !G.room) for (const City::Entry& e : C.entry) if (fabsf(e.p.x - m.x) < 60 && fabsf(e.p.z - m.z) < 60 && C.mass[e.m].bld && len(flat(e.p - eye)) > 3.2f) add(M_PINPOST, e.p, t * .5f, blue, 0, 0, 0, .34f);
        }
        if (G.mode == FOOT) hands();
        if (G.mode == FOOT && G.chute) add(M_CHUTE, G.pos + V(0, 6.2f, 0), G.yaw, V(1, 1, 1), 0);
        if (G.mode == FOOT && G.on == Game::J_FIRST && !G.web && !G.zip && !G.cling && !G.chute) add(M_CARRY, eye + dirFrom(ey, ep) * .66f - cross(cross(dirFrom(ey, 0), UP), dirFrom(ey, ep)) * (.52f - .012f * sinf(G.stepT * 3)), ey, V(1, 1, 1), 0, ep, 0, .32f);
    }

    // ---- the story: who waits, what they lend, where to go
    int faceKey = -1, faceWho = -1, faceBld = 0; vec3 faceP = { 0, 0, 0 }; double faceTill = -1;
    void person(int who, vec3 p, float t, bool calls) { const vec3 d = G.me() - p; const float L = len(d); if (len(p - eye) > 500) return; add(crew(Game::whoLook(who), calls && L > 7 && L < 60 && fmodf(t, 3.2f) < 1.5f ? Q_CHEER_ : Q_STAND_), p, yawOf(L > .5f ? flat(d) : V(0, 0, 1)), rgb(Game::whoTint(who)), .5f); }
    void place_(vec3 p, float t, vec3 c, float R) { if (len(p - G.me()) > 24) add(M_PINPOST, p, t * .5f, c, 0); else add(M_RING, p + V(0, .06f, 0), 0, c, 0, PI / 2, 0, R); } // from close by only a ring on the ground: nobody's face is behind it
    void jobs(float t, float gl) {
        const vec3 amber = V(1, .50f, .06f) * gl, teal = V(.08f, .8f, .62f) * gl, one = V(1, 1, 1);
        for (int m = 0; m < (int)G.plan.size(); m++) if (G.waits(m)) { const Game::Plan& P = G.plan[m]; const Game::Mission& M = Game::mission(m); place_(P.p, t, amber, 1.1f); person(M.who, P.p, t, true); if (M.mesh >= 0 && len(P.v.pos - eye) < 1500) vehicle(M.mesh, P.v.pos, P.v.yaw, 0, 0, M.tint, 1, .6f); }
        if (G.t > faceTill) faceWho = -1;
        if (G.on >= 0) {
            const Game::Step& s = G.now_(); const Game::Plan& P = G.plan[G.on]; const bool last_ = G.at + 1 == (int)P.step.size(); vec3 to;
            if (s.face >= 0) { const int key = G.on * 100 + G.at + (int)(C.seed & 1023) * 10000; if (key != faceKey) { faceKey = key; faceP = s.at.p; faceBld = s.at.bld; if (s.at.kind == 2) { vec3 q; const vec3 o = C.off(s.at.bld, s.at.p.y); if (G.beside(s.at.p + o, 4.5f, q)) faceP = q - o; } } faceWho = s.face; faceTill = !s.car || last_ ? G.t + 14 : G.t + .05; }
            if (G.jv >= 0 && s.car && !G.inJob()) place_(G.veh[G.jv].pos, t, amber, 3.4f);
            if (s.kind == Game::ST_GO || s.kind == Game::ST_HOLD) { to = G.spotAt(s.at); place_(to, t, teal, s.kind == Game::ST_HOLD ? tmin(s.R, 3.f) : s.car ? 4.f : 1.8f); }
            if (s.kind == Game::ST_RINGS) for (int k = tmin((int)s.ring.size() - 1, G.ringAt + 2); k >= G.ringAt; k--) { const vec3 a = s.ring[tmax(0, k - 1)], b = s.ring[tmin((int)s.ring.size() - 1, k + 1)], d = norm(G.on == Game::J_GROUND ? flat(b - a) : b - a); for (int up_ = 0; up_ < (G.on == Game::J_GROUND ? 3 : 1); up_++) add(M_RING, s.ring[k] + V(0, up_ * Game::STACK, 0),yawOf(d), k == G.ringAt ? teal * 1.6f : V(.9f, .5f, .1f) * (k == G.ringAt + 1 ? .35f : .15f), 0, asinf(clampf(d.y, -1, 1)), 0, s.R); }
            if (s.kind == Game::ST_FOLLOW) { const Pose q = G.leadPose(); add(M_FLYCAR, q.p, q.yaw, rgb(0x101216), .3f, q.pitch); }
            for (const Game::Chaser& c : G.chaser) { const vec3 f = dirFrom(c.yaw, 0); add(M_FLYCAR, c.p, c.yaw, rgb(0x101216), .3f, -clampf(dot(c.v, f) * .003f, 0, .3f)); if (fmodf(t, .5f) < .25f) add(M_BEACON, c.p + V(0, 1.7f, 0), 0, one, .3f, 0, 0, .6f); }
            if (G.on == Game::J_STORM) { const Game::Step& h = P.step[1]; add(M_VALVE, G.spotAt(h.at), G.at == 1 ? G.prog * .9f : G.at > 1 ? 36.f : 0.f, one, .6f); }
            if (G.on == Game::J_PLUMB && G.at == 1 && G.mode == FOOT && !G.web && !G.zip) { // a weight on a string: it hangs straight while the floor does not
                const vec3 H = eye + cf * .62f + cr * .10f - cu * .02f, arm = norm(cf * .75f + cu * .55f - cr * .25f); const vec3 o = C.off(G.who, G.pos.y); const vec3 d = norm(V(-o.x * .004f + .02f * sinf(t * 1.7f), -1, -o.z * .004f + .02f * cosf(t * 1.3f)));
                add(M_FIST, H, yawOf(arm), one, 0, asinf(clampf(arm.y, -1, 1)) - PI / 2); add(M_WEB, H, yawOf(d), one, 0, asinf(clampf(d.y, -1, 1)), 0, .5f); add(M_BALL, H + d * .56f, 0, rgb(0xb08a3c), 0, 0, 0, .4f); }
        }
        if (faceWho >= 0) person(faceWho, faceP + C.off(faceBld, faceP.y), t, true);
        if (G.storm > .08f && !G.room && C.clearAbove(eye, 40)) { // rain
            const vec3 fall = norm(V(.34f, -1, .18f)); const int n = (int)(220 * G.storm); for (int k = 0; k < n; k++) { auto wrap = [](float a, float s) { return a - floorf(a / s) * s; }; const float S = 15, f = t * 26 * (1 + .3f * hf(k, 4, 4)); const vec3 p = V(wrap(S * hf(k, 1, 1) + fall.x * f - eye.x, S) - S / 2, wrap(S * hf(k, 2, 2) + fall.y * f - eye.y, S) - S / 2, wrap(S * hf(k, 3, 3) + fall.z * f - eye.z, S) - S / 2); if (len(p) < 1.2f) continue; add(M_WEB, eye + p, yawOf(fall), V(.45f, .50f, .56f), 0, asinf(fall.y), 0, .55f); }
        }
    }

    bool closeUp = false; // for a picture of the fist
    vec3 palm(int k) const { const vec3 n = G.clingN, s = cross(n * -1.f, UP); const float up_ = 1.62f + .13f * sinf(G.climbed / 1.1f * 2 * PI + k * PI);
        for (float w = .24f; w > .05f; w -= .06f) { const vec3 b = G.pos + asideV + s * (k ? w : -w) + UP * up_ + n * .4f; auto deep = [&](vec3 p) { float q = 0; while (q < 1.1f &&!C.solidAt(p - n * q)) q += .02f; return q; }; const float q = deep(b), a = deep(b + s * .07f), c = deep(b - s * .07f), d = tmin(q, tmin(a, c)); if (d > .03f && tmax(q, tmax(a, c)) < 1.1f) return b - n * (d - .02f); }
        return V(0, -1e6f, 0); } // nothing within reach: that hand hangs down
    void hands() { // the thread and the fist around it, or both hands on the wall
        const vec3 one = V(1, 1, 1);
        if (G.web || G.zip) {
            const vec3 A = G.webEnd(), H = eye + cf * .56f + cr * (closeUp ? 0 : G.webSide ? .20f : -.20f) - cu * (closeUp ? 0 : .07f), d = A - H; const float L = len(d); if (L < .5f) return; const vec3 u = d * (1 / L); const float y = yawOf(u), p = asinf(clampf(u.y, -1, 1));
            const vec3 arm = norm(u * .35f + cu * .6f + cf * .5f + cr * (closeUp ? 0 : G.webSide ? -.18f : .18f)); // the elbow stays out of sight
            add(G.webSide ? M_FIST : M_FIST_L, H, yawOf(arm), one, 0, asinf(clampf(arm.y, -1, 1)) - PI / 2); for (float s = .12f; s < L; s += .93f) add(M_WEB, H + u * tmin(s, L - .96f), y, one, 0, p);
            add(M_SPLAT, A + G.webN * .02f, fabsf(G.webN.y) > .5f ? 0 : yawOf(G.webN * -1.f), one, .5f, G.webN.y > .5f ? -PI / 2 : G.webN.y < -.5f ? PI / 2 : 0);
        } else if (G.cling) for (int k = 0; k < 2; k++) {
            const vec3 h = palm(k); if (h.y > -1e5f) add(k ? M_PALM : M_PALM_L, h, yawOf(G.clingN * -1.f), one, 0);
        }
    }

    // ---- writing on the picture
    vec3 cr, cu, cf; float ctx = 1, cty = 1;
    bool project(vec3 p, float& x, float& y) const { const vec3 d = p - eye; const float z = dot(d, cf); x = dot(d, cr) / (fabsf(z) * ctx + 1e-3f); y = -dot(d, cu) / (fabsf(z) * cty + 1e-3f); const bool in = z > .1f && fabsf(x) < .80f && y > -.80f && y < .56f; if (!in) { const float m = tmax(fabsf(x) / .80f, fabsf(y) / .56f); if (z <= .1f || m > 1) { const float k = 1 / tmax(m, 1e-3f); x *= k; y *= k; } } x = (x * .5f + .5f) * ui.W; y = (y * .5f + .5f) * 1080; return in; }
    static std::string dist(float m) { char b[32]; if (m >= 1000) snprintf(b, sizeof b, "%.1f KM", m / 1000); else snprintf(b, sizeof b, "%d M", (int)m); return b; }
    static std::string clockOf(float s) { char b[24]; snprintf(b, sizeof b, "%d:%02d", (int)s / 60, (int)s % 60); return b; }
    void pin(vec3 p, u32 c, const std::string& name, const std::string& tag = "") {
        float x, y; const bool in = project(p + V(0, 3, 0), x, y); const vec3 d = p - G.me(); const float far_ = len(d); if (far_ < 6) return;
        for (int k = 0; k < 7; k++) { // side by side: the nearest free place, left or right
            const float X = x + 205.f * ((k + 1) / 2) * (k & 1 ? 1 : -1); bool free_ = k == 0 || (X > 120 && X < ui.W - 220);
            for (auto& q : pins) free_ &= fabsf(q.first - X) >= 200 || fabsf(q.second - y) >= 75;
            if (free_) { x = X; break; }
        }
        pins.push_back({ x, y });
        ui.diamond(x, y, 13, hexC(U_INK, .8f)); ui.diamond(x, y, 9, hexC(c)); ui.text(x, y + 18, dist(far_).c_str(), 2, hexC(U_PAPER), 1);
        if (!tag.empty()) ui.text(x, y + 41, tag.c_str(), 2, hexC(c), 1); else if (fabsf(d.y) > 25) { char b[40]; snprintf(b, sizeof b, d.y > 0 ? "%d FLOORS UP" : "%d FLOORS DOWN", (int)(fabsf(d.y) / 4)); ui.text(x, y + 41, b, 2, hexC(c), 1); }
        if (in && !name.empty() && fabsf(x - ui.W / 2) < 150 && fabsf(y - 540) < 150) ui.text(x, y - 40, name.c_str(), 2, hexC(U_PAPER), 1);
    }
    void ways(vec3 p) { // which lift to take
        if (G.mode >= FLY || G.inLift >= 0) return; Game::Way w; bool any = false;
        if (G.on >= 0) { if (!G.aiming || G.now_().car) return; any = G.way(G.aim, p, w); if (!any && fabsf(p.y - G.spotAt(G.aim).y) < 4) return; }
        if (!any && G.room) { if (p.y < 3) pin(G.bankFront(G.room, p.y), U_BLUE, "", "ELEVATORS"); return; }
        if (!any && p.y < 60) { float bd = 250; for (size_t i = 0; i < C.lift.size(); i++) { const Lift& l = C.lift[i]; if (l.stop[0] > 3 || G.seen[l.bld]) continue; const vec3 q = V(l.x, l.stop[0], l.z + l.dir * 3.4f); const float d = len(q - p); if (d < bd) bd = d, any = true, w = { q, (int)i, 0, (int)l.stop.size() - 1, (int)(l.stop.back() / 4) }; } }
        if (any) pin(w.p, U_BLUE, "", (w.lift == -2 ? "WAY IN, FLOOR " : w.lift < 0 ? "ELEVATOR TO FLOOR " : "LIFT TO FLOOR ") + std::to_string(w.floor));
    }
    void mark(vec3 p, u32 c, const std::string& name) { // smaller than a pin, and only when it is in the picture
        float x, y; if (!project(p, x, y)) return; for (auto& q : pins) if (fabsf(q.first - x) < 190 && fabsf(q.second - y) < 70) return; pins.push_back({ x, y }); ui.diamond(x, y, 8, hexC(U_INK, .8f)); ui.diamond(x, y, 5.5f, hexC(c)); ui.text(x, y - 32, name.c_str(), 2, hexC(c), 1); ui.text(x, y + 13, dist(len(p - G.me())).c_str(), 2, hexC(U_PAPER, .85f), 1);
    }
    void wheels(vec3 p) { // what is there to drive, fly or ride, the nearest of each kind
        if (G.barred() || G.room || G.inLift >= 0 || G.mode >= FLY) return; struct Near { float d; vec3 p; }; Near n[8]; for (Near& q : n) q.d = 1e9f; auto see = [&](int k, vec3 q, float most) { const float d = len(q - p); if (d > 7 && d < most && d < n[k].d) n[k] = { d, q }; };
        for (const Game::Stand& s : G.stand) if (G.t - s.gone >= 300) see(s.mesh == M_HELI ? 0 : s.mesh == M_FLYCAR ? 1 : s.mesh == M_JET ? 2 : s.mesh == M_SJET ? 7 : 4, s.p + C.off(s.bld, s.p.y) + V(0, 5, 0), s.bld ? 260.f : 700.f);
        const int ci = ifloor(p.x / CELL), cj = ifloor(p.z / CELL); for (int j = tmax(0, cj - 2); j <= tmin(GZ - 1, cj + 2); j++) for (int i = tmax(0, ci - 2); i <= tmin(GX - 1, ci + 2); i++) for (const Parked& o : G.T.parked[j][i]) if (o.mesh == M_SUPER || o.mesh == M_BIKE) see(o.mesh == M_SUPER ? 3 : 4, o.pos + V(0, 3, 0), 170);
        for (size_t i = 0; i < G.sky.stops.size(); i++) if (G.cabHere((int)i)) see(5, G.sky.stops[i].p + V(0, 6, 0), 800); if (G.tourHere()) see(6, G.sky.fly[4][0].p + V(0, 14, 0), 1500);
        static const char* const N[] = { "HELICOPTER", "FLYING CAR", "JET", "SUPER CAR", "HOVERBIKE", "AIR TAXI", "SIGHTSEEING FLIGHT", "SUPER JET" }; for (int k : { 7, 6, 5, 2, 1, 3, 4, 0 }) if (n[k].d < 1e8f) mark(n[k].p, k == 5 || k == 6 ? U_AMBER : U_PAPER, N[k]);
        for (int k = 0; k < 2 && G.zone == 6; k++) { bool here = false; const float w = G.sky.linerWait(k, G.t, here); if (w >= 0) { const City::Strip& s = C.sky2[k]; char b[64]; snprintf(b, sizeof b, here ? "SKYLINER, LEAVES IN %d S" : "SKYLINER IN %d S", (int)w); mark(V(s.x - 18, C.skyY + 12, floorf((s.z0 + s.z1) / 2) - 40), U_AMBER, b); } }
    }
    void halt() { // where shall it go?
        const Sky& K = G.sky; const int n = (int)K.stops.size(); const float x = ui.W / 2, w = 900, y0 = 190, h = 44; ui.rect(x - w / 2, y0, w, 130 + n * h + 60, hexC(U_INK, .88f)); ui.rect(x - w / 2, y0, w, 5, hexC(U_AMBER)); ui.text(x, y0 + 30, "AIR TAXI. WHERE TO?", 4, hexC(U_AMBER), 1);
        const vec3 to = G.aiming ? G.spotAt(G.aim) : V(0, 0, 0); int best = -1; float bd = 1e9f; for (int i = 0; i < n; i++) { const float d = len(K.stops[i].p - to); if (d < bd) bd = d, best = i; }
        for (int i = 0; i < n; i++) { const float y = y0 + 100 + i * h; const bool on = i == G.hailPick, here = i == G.hail; const Col c = hexC(on ? U_AMBER : U_PAPER, here ? .4f : 1); if (on) ui.rect(x - w / 2 + 24, y - 8, 6, 36, hexC(U_AMBER)); ui.text(x - w / 2 + 46, y, K.stops[i].name.c_str(), 3, c); if (here) ui.text(x + w / 2 - 30, y, "YOU ARE HERE", 2, c, 2); else ui.text(x + w / 2 - 30, y, dist(len(K.stops[i].p - K.stops[G.hail].p)).c_str(), 3, c, 2); if (i == best && !here && G.aiming) ui.diamond(x + w / 2 - 230, y + 9, 8, hexC(U_AMBER)); }
        ui.text(x, y0 + 130 + n * h, "W S CHOOSE   E GO   Q STAY", 3, hexC(U_PAPER), 1);
    }
    // ---- the job on the screen
    struct Bar { std::string s; float f; bool bad; }; // f < 0: only the words
    std::vector<Bar> bars() const {
        std::vector<Bar> l; const Game::Step& s = G.now_(); const Game::Mission& M = Game::mission(G.on); const float sp = G.mode == FOOT ? 0 : len(G.veh[G.cur].vel); auto put_ = [&](const std::string& a, float f, bool bad) { Bar b = { a, f < 0 ? f : clampf(f, 0, 1), bad }; l.push_back(b); };
        if (s.kind == Game::ST_RINGS) put_("RING " + std::to_string(G.ringAt + 1) + " OF " + std::to_string(s.ring.size()), -1, false);
        if (s.kind == Game::ST_HOLD) put_("HOLDING STILL", G.prog / s.secs, false); else if (s.kind == Game::ST_STAY) put_("SEARCHING", G.prog / s.secs, false); else if (s.secs > 0) put_("TIME " + clockOf(tmax(0.f, G.left)), G.left / s.secs, G.left < s.secs * .2f);
        if (G.on == Game::J_SEVENTY && G.ringAt > 0) put_(sp < 31.3f ? "TOO SLOW. THE CELLS ARE COOKING" : "THE CELLS ARE COOL", 1 - G.slack, sp < 31.3f); if (G.on == Game::J_GROUND && G.ringAt > 0) { char b[48]; snprintf(b, sizeof b, "%.1f S ON THE GROUND LEFT", tmax(0.f, 8 - G.slack * 8)); put_(b, 1 - G.slack, G.slack > .6f); }
        if (s.kind == Game::ST_FOLLOW) { const float d = len(G.me() - G.leadPose().p); if (G.leadT <= 0) put_("IT WAITS UNTIL YOU ARE IN THE AIR", -1, false); else put_(dist(d) + (d > 450 ? " BEHIND. TOO FAR" : d < 60 ? " BEHIND. TOO CLOSE" : " BEHIND"), 1 - G.slack, d > 450 || d < 60); }
        if (s.kind == Game::ST_LOSE) { put_("OUT OF SIGHT", G.quietT / 8, false); put_("THEY HAVE YOU", G.slack, true); } if (s.kind == Game::ST_SPEED) put_("SPEED OF SOUND", G.inJob() ? G.veh[G.jv].air / 343 : 0.f, false);
        if (G.jv >= 0 && M.hurt < 1) { const float left = 1 - (1 - G.hp) / M.hurt; put_("CONDITION", left, left < .35f); } return l;
    }
    static std::string gift(int m) { const Game::Mission& M = Game::mission(m); return M.own >= 0 ? std::string("YOUR OWN ") + Game::ownName(M.own) : M.upg >= 0 ? Game::upName(M.upg) : ""; }
    void job() {
        if (C.endless) { const float d = len(flat(G.me() - G.startP)); ui.text(44, 36, "ENDLESS DOWNTOWN", 3, hexC(U_PAPER)); ui.text(44, 72, (dist(d) + " FROM WHERE YOU BEGAN").c_str(), 2, hexC(U_AMBER)); ui.text(44, 100, G.street(G.me()).c_str(), 2, hexC(U_PAPER, .85f)); return; }
        if (G.on < 0) { const int n = G.doneJobs(); ui.textf(44, 36, 3, hexC(U_PAPER), 0, "JOBS %d OF %d", n, Game::MISSIONS); int c = 0; for (int m = 0; m < Game::MISSIONS; m++) c += G.waits(m); ui.text(44, 72, c > 1 ? (std::to_string(c) + " PEOPLE WANT TO SEE YOU").c_str() : c ? "SOMEBODY WANTS TO SEE YOU" : n ? "THE CITY IS QUIET. IT IS YOURS" : "", 2, hexC(U_AMBER)); return; }
        const Game::Step& s = G.now_(); ui.text(44, 36, Game::mission(G.on).name, 4, hexC(U_TEAL)); ui.text(44, 86, s.car && !G.inJob() ? "GET INTO YOUR VEHICLE" : s.what.c_str(), 2, hexC(s.car && !G.inJob() ? U_AMBER : U_PAPER)); float y = 118; for (const Bar& b : bars()) { ui.text(44, y, b.s.c_str(), 2, hexC(b.bad ? U_RED : U_PAPER, .95f)); y += 24; if (b.f >= 0) ui.rect(44, y, 300, 8, hexC(U_INK, .55f)), ui.rect(44, y, 300 * b.f, 8, hexC(b.bad ? U_RED : U_TEAL)), y += 20; }
    }
    void jobPins(vec3 p) {
        if (G.on < 0) { for (int m = 0; m < Game::MISSIONS; m++) if (G.waits(m)) pin(G.plan[m].p, U_AMBER, Game::mission(m).name, Game::whoName(Game::mission(m).who)); return; }
        const Game::Step& s = G.now_(); vec3 q; if (s.car && G.jv >= 0 && !G.inJob()) { pin(G.veh[G.jv].pos, U_AMBER, "", "YOUR VEHICLE"); if (s.kind != Game::ST_FOLLOW) return; }
        if (G.target(q)) { const bool near_ = s.kind == Game::ST_CATCH && len(q - p) < 170; pin(q, near_ ? U_BLUE : U_TEAL, "", s.kind == Game::ST_CATCH || s.kind == Game::ST_STAY ? "THE TRAIN" : ""); } for (const Game::Chaser& c : G.chaser) mark(c.p + V(0, 2, 0), U_RED, c.sees ? "SEES YOU" : "");
    }
    void caption() { // who is talking
        if (G.radio.empty() || !G.lost.empty()) return; const Game::Talk& a = G.radio[0]; std::string one = a.s, two;
        if (textW(one.c_str()) * 3.f > ui.W - 700) { size_t cut_ = std::string::npos; const size_t mid = one.size() / 2; for (size_t i = 0; i < one.size(); i++) if (one[i] == ' ' && (cut_ == std::string::npos || (i > mid ? i - mid : mid - i) < (cut_ > mid ? cut_ - mid : mid - cut_))) cut_ = i; if (cut_ != std::string::npos) two = one.substr(cut_ + 1), one.resize(cut_); }
        const float w = tmax(tmax(textW(one.c_str()), textW(two.c_str())) * 3.f, textW(Game::whoName(a.who)) * 2.f) + 60, x = ui.W / 2, h = two.empty() ? 84.f : 120.f, y = 870 - h; ui.rect(x - w / 2, y, w, h, hexC(U_INK, .72f)); ui.rect(x - w / 2, y, 5, h, hexC(Game::whoTint(a.who))); ui.text(x, y + 12, Game::whoName(a.who), 2, hexC(U_AMBER), 1); ui.text(x, y + 42, one.c_str(), 3, hexC(U_PAPER), 1); if (!two.empty()) ui.text(x, y + 78, two.c_str(), 3, hexC(U_PAPER), 1);
    }
    void sheet(int m) { // what the job is, before one takes it
        const Game::Mission& M = Game::mission(m); const Game::Plan& P = G.plan[m]; const float w = 1200, x = ui.W / 2 - w / 2, y0 = 170; ui.rect(0, 0, ui.W, 1080, hexC(U_INK, .35f)); ui.rect(x, y0, w, 700, hexC(U_INK, .93f)); ui.rect(x, y0, w, 6, hexC(U_AMBER)); ui.text(x + 50, y0 + 40, M.name, 6, hexC(U_PAPER)); ui.text(x + w - 50, y0 + 58, Game::whoName(M.who), 3, hexC(U_AMBER), 2);
        float y = y0 + 130; for (const char* s : M.brief) if (s) ui.text(x + 50, y, s, 2, hexC(U_PAPER)), y += 32; y = y0 + 290; auto row = [&](const char* a, const std::string& b, u32 c) { ui.text(x + 50, y, a, 2, hexC(U_AMBER)); ui.text(x + 270, y, b.c_str(), 2, hexC(c)); y += 38; };
        row("YOU GET", M.gear, U_PAPER); for (int k = 0; k < 2; k++) if (M.rule[k]) row(k ? "" : "RULES", M.rule[k], U_PAPER); float secs = 0; for (const Game::Step& s : P.step) if (s.kind != Game::ST_HOLD && s.kind != Game::ST_STAY) secs = tmax(secs, s.secs); if (secs > 0) row("TIME", P.step.size() > 1 ? "AGAINST THE CLOCK, " + clockOf(secs) + " AT MOST FOR ONE PART" : clockOf(secs), U_PAPER); if (M.mesh >= 0) row("DAMAGE", "FAILS AT " + std::to_string((int)(M.hurt * 100 + .5f)) + "%", U_PAPER);
        const bool did = G.cleared >> m & 1; const std::string g = gift(m); if (did) row("BEST", clockOf(G.best[m]), U_TEAL); else if (!g.empty()) row("REWARD", g, U_TEAL); ui.text(x + w / 2, y0 + 640, "E TAKE THE JOB   Q NOT NOW", 3, hexC(U_AMBER), 1);
    }
    void verdict() {
        const float x = ui.W / 2; if (!G.lost.empty()) { ui.rect(0, 0, ui.W, 1080, hexC(U_INK, .55f)); ui.rect(0, 380, ui.W, 300, hexC(U_INK, .85f)); ui.text(x, 420, "THAT WENT WRONG", 7, hexC(U_RED), 1); ui.text(x, 520, G.lost.c_str(), 3, hexC(U_PAPER), 1); ui.text(x, 610, "E TRY AGAIN   G LEAVE THE JOB", 3, hexC(U_AMBER), 1); return; }
        if (G.wonT <= 0 || G.won < 0) return; const float a = clampf(G.wonT, 0, 1); const Game::Mission& M = Game::mission(G.won); const std::string g = gift(G.won); ui.rect(0, 300, ui.W, 210, hexC(U_INK, .72f * a)); ui.text(x, 326, M.name, 6, hexC(U_PAPER, a), 1); ui.textf(x, 402, 3, hexC(U_TEAL, a), 1, "JOB DONE IN %s", clockOf(G.last_).c_str()); if (!g.empty()) ui.textf(x, 452, 3, hexC(U_AMBER, a), 1, "%s%s", g.c_str(), M.own < 0 ? "" : Game::ownFlies(M.own) ? ". H BRINGS IT" : ". C BRINGS IT");
    }
    void hud() {
        const vec3 p = G.me(); const float W = ui.W; pins.clear();
        if (!G.trip.state && G.hail < 0) { jobPins(p); ways(p); wheels(p); }
        // compass
        for (int k = 0; k < 24; k++) { const float a = wrapAngle(k * PI / 12 - ey); if (fabsf(a) > .8f) continue; const float x = W / 2 + a * 420; static const char* const N[4] = { "N", "E", "S", "W" }; if (k % 6 == 0) ui.text(x, 26, N[k / 6], 3, hexC(U_PAPER), 1); else ui.rect(x - 1.5f, 34, 3, k % 3 ? 9.f : 16.f, hexC(U_PAPER, .65f)); }
        ui.tri(W / 2 - 7, 62, W / 2 + 7, 62, W / 2, 53, hexC(U_AMBER));
        job();
        // how high: the whole of the tallest one on a line, you next to it
        { const float x = W - 60, y0 = 960, y1 = 190, top = tmax(5400.f, TOP_H * 1.02f); const int each_ = 100 * (int)ceilf(top / 8000); ui.rect(x, y1, 3, y0 - y1, hexC(U_PAPER, .55f)); for (int f = 0; f <= top / 4 - 40; f += each_) { const float y = y0 - f * 4 / top * (y0 - y1); ui.rect(x - (f % (5 * each_) ? 8 : 16), y - 1, f % (5 * each_) ? 8.f : 16.f, 2, hexC(U_PAPER, .55f)); }
          const float y = y0 - clampf(p.y / top, 0, 1) * (y0 - y1); ui.tri(x + 6, y, x + 22, y - 9, x + 22, y + 9, hexC(U_AMBER)); const int f = (int)(p.y / 4) + 1; ui.textf(x - 26, y - 24, 3, hexC(U_PAPER), 2, f < 2 ? "STREET" : "FLOOR %d", f); if (f > 1) ui.textf(x - 26, y + 9, 2, hexC(U_PAPER, .8f), 2, "%d M", (int)p.y); }
        if (G.mode != FOOT) { const Veh& v = G.veh[G.cur]; ui.textf(44, 966, 7, hexC(U_PAPER), 0, "%d", (int)(len(v.vel) * 2.237f)); ui.text(44, 1040, "MPH", 2, hexC(U_PAPER, .8f)); if (v.jet() && v.air > 240) ui.textf(44, 934, 3, hexC(v.air > 343 ? U_AMBER : U_PAPER), 0, "MACH %.1f", v.air / 343); if (v.guest && G.rid.kind == R_OWN && !G.rid.i) ui.text(44, 934, G.leg.c_str(), 2, hexC(U_AMBER)); if (G.hp < .98f) { ui.rect(110, 1046, 200, 8, hexC(U_INK, .55f)); ui.rect(110, 1046, 200 * G.hp, 8, hexC(G.hp < .35f ? U_RED : U_PAPER)); } }
        // the lean of whatever one stands on or flies next to
        const int b = C.nearBig(p, 60); if (b && p.y > 60) { const Bld& q = C.bld[b]; const vec3 o = C.off(b, tmin(p.y, q.H)); std::string n = q.name; ui.text(W / 2, 966, n.c_str(), 3, hexC(U_PAPER), 1); ui.textf(W / 2, 1002, 2, hexC(U_PAPER, .85f), 1, "LEANS %.1f M HERE, %.1f M AT THE TOP", len(o), len(C.off(b, q.H)));
            const float s = 90, x = W / 2; ui.rect(x - s, 1038, 2 * s, 3, hexC(U_PAPER, .5f)); ui.rect(x - 1.5f, 1032, 3, 15, hexC(U_PAPER, .5f)); ui.diamond(x + clampf(dot(o, cr) / tmax(.2f, q.amp * 1.5f * G.swayK), -1, 1) * s, 1039.5f, 8, hexC(U_AMBER)); }
        const bool roam = G.mode == FOOT && !G.room && G.inLift < 0; if (G.trip.state) cabin(); else if (G.hail >= 0) halt();
        else if (G.card >= 0 || !G.lost.empty()) {} // one thing at a time
        else if (!G.hint.empty()) ui.text(W / 2, 906, G.hint.c_str(), 3, hexC(U_PAPER), 1); else if (G.cling && G.webUse < 12) ui.text(W / 2, 906, "W CLIMB   SPACE LEAP OFF   CTRL LET GO", 3, hexC(U_PAPER), 1); else if (roam && G.webUse < 4 && !(G.on >= 0 && G.now_().kind == Game::ST_HOLD)) ui.text(W / 2, 906, "HOLD LEFT MOUSE TO SWING   RIGHT MOUSE PULLS YOU THERE", 3, hexC(U_PAPER), 1);
        if (G.msgT > 0 && G.hail < 0 && G.lost.empty()) ui.text(W / 2, 250, G.msg.c_str(), 4, hexC(U_AMBER, clampf(G.msgT, 0, 1)), 1);
        if (roam && G.hail < 0) { vec3 h; RideId id; const bool catch_ = G.catching() && G.aimRide(G.pos + V(0, 1.5f, 0), dirFrom(ey, ep), id, h), can = catch_ || (C.ray(eye, dirFrom(ey, ep), 150, h) && len(h - eye) > 2.5f); if (catch_) ui.text(W / 2, 562, (std::string("RIGHT MOUSE: CATCH THE ") + Sky::name(id)).c_str(), 2, hexC(U_BLUE), 1); ui.diamond(W / 2, 540, can ? 6.f : 4.f, hexC(U_INK, .7f)); ui.diamond(W / 2, 540, can ? 4.5f : 2.5f, hexC(can ? U_BLUE : U_PAPER)); } // blue: a thread would reach
        else if (G.mode == FOOT && !G.trip.state) ui.rect(W / 2 - 2, 538, 4, 4, hexC(U_PAPER, .8f));
        if (G.card < 0) caption(); if (G.blink > 0) ui.rect(0, 0, W, 1080, hexC(0, clampf(G.blink * 1.4f, 0, 1))); if (G.card >= 0) sheet(G.card); else verdict();
    }
    void cabin() { // picking a floor, and watching them go by
        const Game::Trip& q = G.trip; const float x = ui.W / 2, w = 740; ui.rect(x - w / 2, 300, w, q.state == 1 ? 420.f : 250.f, hexC(U_INK, .86f)); ui.rect(x - w / 2, 300, w, 5, hexC(U_BLUE)); char b[48];
        if (q.state > 1) { const int f = q.state == 2 ? q.from : G.passing(); const bool up = q.goal > q.from; ui.textf(x, 360, 14, hexC(U_PAPER), 1, "%d", f + 1); for (int k = 0; k < 2; k++) { const float s = k ? 1.f : -1.f, y = 415, h = up ? -22.f : 22.f; ui.tri(x + s * 230 - 20, y - h / 2, x + s * 230 + 20, y - h / 2, x + s * 230, y + h / 2, hexC(U_AMBER)); } if (q.goal > q.top) snprintf(b, sizeof b, "TO THE ROOF"); else snprintf(b, sizeof b, "TO FLOOR %d", q.goal + 1); ui.text(x, 505, b, 3, hexC(U_AMBER), 1); return; }
        ui.text(x, 326, q.pick > q.top ? "TOP OF THE BUILDING" : q.pick == 0 ? "LOBBY" : kindName(q.pick), 3, hexC(U_AMBER), 1); if (q.pick > q.top) ui.text(x, 380, "ROOF", 14, hexC(U_PAPER), 1); else ui.textf(x, 380, 14, hexC(U_PAPER), 1, "%d", q.pick + 1);
        const float y = 520, a = x - w / 2 + 40, l = w - 80, most = (float)tmax(1, q.top + (q.roof ? 1 : 0)); ui.rect(a, y, l, 6, hexC(U_PAPER, .3f)); ui.diamond(a + l * tmin(1.f, ((C.mass[q.m].y0 >> 4) + q.row) / most), y + 3, 8, hexC(U_PAPER, .7f)); ui.diamond(a + l * clampf(q.pick / most, 0, 1), y + 3, 12, hexC(U_BLUE)); ui.text(a, y + 20, "1", 2, hexC(U_PAPER, .8f)); ui.textf(a + l, y + 20, 2, hexC(U_PAPER, .8f), 2, q.roof ? "%d AND THE ROOF" : "%d", q.top + 1);
        ui.text(x, 598, "TYPE A NUMBER, OR W S AND A D", 3, hexC(U_PAPER), 1); ui.text(x, 650, "E GO   Q STAY HERE", 3, hexC(U_PAPER), 1);
    }
    int kindAt = -1; const char* kindWas = "";
    const char* kindName(int F) { static const char* const N[] = { "OPEN OFFICE", "OFFICES", "APARTMENTS", "LOBBY", "EMPTY FLOOR", "MACHINES", "SERVERS", "CANTEEN", "GARDEN", "SHOPS" }; const int id = (int)hs3((u32)F, (u32)G.trip.m, 3); if (id != kindAt) { int m = 0, r = 0; kindAt = id; kindWas = G.findFloor(G.trip.m, F, m, r) ? N[City::roomKind(C.mass[m], r)] : ""; } return kindWas; }
    void map() {
        const float W = ui.W; ui.rect(0, 0, W, 1080, hexC(U_INK, .93f)); const bool on_ = C.endless; const float z0 = on_ ? 0.f : tmin(0.f, AIR_Z0), right = on_ ? CITY_X : AIR_X + AIR_W, s = tmin(980 / (tmax(CITY_Z, AIR_Z1) - z0), (W - 840) / right), ox = W / 2 - right * s / 2, oy = 50 - z0 * s; auto X = [&](float x) { return ox + x * s; }; auto Y = [&](float z) { return oy + z * s; };
        ui.rect(X(0), Y(0), CITY_X * s, CITY_Z * s, hexC(0x2a3038)); const bool coarse = on_ || CELL * s < 9; for (int j = 0; j < GZ; j++) for (int i = 0, n; i < GX; i += n) if (n = 1, C.own[j][i] == -1) { while (coarse && i + n < GX && C.own[j][i + n] == -1 && C.layer[j][i + n] == C.layer[j][i]) n++; ui.rect(X(i * CELL + 9.f), Y(j * CELL + 9.f), (78 + (n - 1) * CELL) * s, 78 * s, hexC(C.layer[j][i] == G_PARK ? 0x4e6b3a : C.layer[j][i] == G_LAWN ? 0x3d4a38 : C.layer[j][i] == G_WORKS ? 0x443e3a : C.layer[j][i] == G_POOR ? 0x6a4030 : C.layer[j][i] == G_RICH ? 0x4a7a50 : C.layer[j][i] == G_STONE ? 0x86703c : 0x3a414a)); }
        if (!on_) { ui.rect(X(AIR_X), Y(AIR_Z0), AIR_W * s, (AIR_Z1 - AIR_Z0) * s, hexC(0x343b38)); for (int k = 0; k < 2; k++) ui.rect(X(AIR_X + 730 + 420 * k), Y(AIR_Z0), 60 * s, (AIR_Z1 - AIR_Z0) * s, hexC(0x7a828a)); ui.rect(X(AIR_X + 140), Y(JX * CELL - 420), 60 * s, 840 * s, hexC(0x8fb0b8)); }
        for (size_t i = 1; i < C.bld.size(); i++) { const Bld& b = C.bld[i]; if (b.size == 7 || (coarse && !b.size && b.hx * s < 1.1f && b.H < 160)) continue; const float q = clampf(b.H / 300, 0, 1); static const u32 K[7] = { 0, 0x8fb0b8, 0xe0a050, 0xff7a3c, 0x8a6a6a, 0x7490a0, 0x6a7a8a }; Col c = b.size ? hexC(K[b.size]) : Col{ .27f + .30f * q, .30f + .30f * q, .33f + .30f * q, 1 }; ui.rect(X(b.cx - b.hx), Y(b.cz - b.hz), b.hx * 2 * s, b.hz * 2 * s, c); }
        for (size_t k = C.route.size(); k-- > 0;) { const City::Route& w = C.route[k]; const float y = w.p[0].y; for (size_t i = 0; i + 1 < w.p.size(); i++) ui.line(X(clampf(w.p[i].x, 0, AIR_X + 200)), Y(clampf(w.p[i].z, 0, CITY_Z)), X(clampf(w.p[i + 1].x, 0, AIR_X + 200)), Y(clampf(w.p[i + 1].z, 0, CITY_Z)), w.lanes > 2 ? 8.f : 3.f, hexC(w.lanes > 2 ? 0xc9c4b4 : y > 70 ? 0xffc890 : y > 40 ? 0xa8b8c8 : 0x8a949e)); } // the higher the brighter
        for (const City::Strip& q : C.sky2) ui.rect(X(q.x - 40), Y(q.z0), 80 * s, (q.z1 - q.z0) * s, hexC(0xf4f0e4));
        if (C.sky2.size() == 2) ui.text(X(C.sky2[1].x) + 14, Y(C.sky2[1].z0) - 6, "SKYPORT", 2, hexC(0xf4f0e4));
        std::vector<const Bld*> named[2]; for (size_t i = 1; i < C.bld.size(); i++) { const Bld& b = C.bld[i]; if (b.size >= 2 && b.size <= 4) named[b.cx > (on_ ? CITY_X / 2 : HWY_X)].push_back(&b); }
        for (int e = 0; e < 2; e++) { std::vector<const Bld*>& l = named[e]; const size_t fit = e ? 35 : 37; const float low = e ? 1000.f : 1050.f; if (l.size() > fit) { std::sort(l.begin(), l.end(), [](const Bld* a, const Bld* b) { return a->H != b->H ? a->H > b->H : a < b; }); l.resize(fit); } std::sort(l.begin(), l.end(), [](const Bld* a, const Bld* b) { return a->cz < b->cz; }); float last = 30; const float x = e ? ox + right * s + 40 : ox - 40; const int m = (int)l.size(); for (int i = 0; i < m; i++) { const Bld& b = *l[i]; const float yy = tmin(tmax(Y(b.cz), last + 26), low - 26.f * (m - 1 - i)); last = yy; ui.text(x, yy - 9, (b.name + (b.size == 4 ? "" : "  " + std::to_string(b.floors))).c_str(), 2, hexC(b.size == 3 ? U_AMBER : U_PAPER), e ? 0 : 2); ui.line(e ? x - 8 : x + 8, yy, X(b.cx), Y(b.cz), 1.5f, hexC(U_PAPER, .25f)); } }
        const float ZN[4][2] = { { I0 * .5f, 1.2f }, { (I0 + DGX + GX) * .5f, 1.2f }, { I0 + DGX * .5f, 1.2f }, { I0 + DGX * .5f, GZ - 1.2f } }; for (int k = 0; k < 4; k++) if (C.rc.deep[k]) ui.text(X(ZN[k][0] * CELL), Y(ZN[k][1] * CELL) - 9, Game::zoneName(C.rc, k + 1), 2, hexC(U_PAPER, .9f), 1); if (!on_) ui.text(X(AIR_X + AIR_W / 2), Y(AIR_Z0) - 26, "AIRPORT", 2, hexC(U_PAPER, .9f), 1);
        for (const Lift& l : C.lift) if (l.stop[0] < 3) ui.diamond(X(l.x), Y(l.z), 7, hexC(U_INK)), ui.diamond(X(l.x), Y(l.z), 5, hexC(U_BLUE)); ui.text(on_ ? X(0) : tmin(X(0), X(AIR_X) - 775), 1046, "BLUE: GLASS LIFTS. EVERY BUILDING WITH A LIT DOOR HAS ELEVATORS INSIDE", 2, hexC(U_BLUE));
        for (const Sky::Stop& s : G.sky.stops) ui.rect(X(s.p.x) - 6, Y(s.p.z) - 6, 12, 12, hexC(U_INK)), ui.rect(X(s.p.x) - 4, Y(s.p.z) - 4, 8, 8, hexC(0xf0b020)); for (const Game::Stand& s : G.stand) if (Veh::isJet(s.mesh)) ui.tri(X(s.p.x) - 7, Y(s.p.z) + 6, X(s.p.x) + 7, Y(s.p.z) + 6, X(s.p.x), Y(s.p.z) - 8, hexC(0xffffff)); if (!on_) ui.text(X(AIR_X), 1020, "YELLOW: AIR TAXIS", 2, hexC(0xf0b020)); ui.text(on_ ? X(CITY_X) + 40 : X(AIR_X), 1046, "WHITE: JETS", 2, hexC(U_PAPER));
        for (int q = 0; q < City::QUARTERS; q++) if (City::there(q)) { const City::Quarter& a = City::quarterAt(q); const float x = X((a.i0 + a.i1) * .5f * CELL), y = Y((a.j0 + a.j1) * .5f * CELL), w = textW(a.name) * 2.f + 12; ui.rect(x - w / 2, y - 12, w, 24, hexC(U_INK, .80f)); ui.text(x, y - 9, a.name, 2, hexC(a.rich ? 0xf0cc70 : 0xff9068), 1); }
        auto dot_ = [&](vec3 p, u32 c) { ui.diamond(X(p.x), Y(p.z), 11, hexC(U_INK)); ui.diamond(X(p.x), Y(p.z), 8, hexC(c)); }; for (int m = 0; m < Game::MISSIONS; m++) if (G.waits(m)) dot_(G.plan[m].p, U_AMBER), ui.text(X(G.plan[m].p.x), Y(G.plan[m].p.z) + 13, Game::whoName(Game::mission(m).who), 2, hexC(U_AMBER), 1); if (G.on >= 0 && G.jv >= 0 && !G.inJob()) dot_(G.veh[G.jv].pos, U_AMBER); { vec3 q; if (G.target(q)) dot_(q, U_TEAL); }
        const vec3 p = G.me(); const float a = G.mode == FOOT ? G.yaw : G.veh[G.cur].yaw, x = X(p.x), y = Y(p.z); auto P = [&](float q, float r, float& u, float& v) { u = x + sinf(a + q) * r; v = y - cosf(a + q) * r; }; float A[6]; P(0, 16, A[0], A[1]); P(2.5f, 13, A[2], A[3]); P(-2.5f, 13, A[4], A[5]); ui.tri(A[0], A[1], A[2], A[3], A[4], A[5], hexC(0xffffff)); ui.text(W / 2, 14, G.street(p).c_str(), 3, hexC(U_AMBER), 1);
    }

    // ---- menus
    struct Item { std::string name, value; int id; };
    enum { I_START, I_NEW, I_SHOP, I_SET, I_KEYS, I_QUIT, I_TITLE, I_BACK, I_SENS, I_VOL, I_SCALE, I_FOV, I_SWAY, I_CLOCK, I_SHADOW, I_LENS, I_FULL, I_DEV, I_DEV0, I_DEV1, I_OVER, I_MAKE, I_SEED, I_ANY, I_PLAIN, I_BUILD, I_ENDLESS, I_JOB, I_TAB = 900, I_DIAL = 1000 }; bool sure = false; // sure: asked once whether to start over
#include "creator.inl"
    std::vector<Item> items() const {
        std::vector<Item> m; auto add_ = [&](const char* n, int id, std::string v = "") { Item i = { n, v, id }; m.push_back(i); };
        if (page == PG_TITLE) add_("ENTER THE CITY", I_START), add_("BUILD ANOTHER CITY", I_NEW), add_("CITY CREATOR", I_MAKE), add_("ENDLESS DOWNTOWN", I_ENDLESS), add_("SETTINGS", I_SET), add_("CONTROLS", I_KEYS), add_("QUIT", I_QUIT); if (page == PG_MAKE) creatorItems(m);
        if (page == PG_PAUSE) { add_("CARRY ON", I_START); if (!C.endless) add_("JOBS", I_SHOP, std::to_string(G.doneJobs()) + " OF " + std::to_string(Game::MISSIONS)); }
        if (page == PG_PAUSE) add_("SETTINGS", I_SET), add_("CONTROLS", I_KEYS), add_("DEV MODE", I_DEV, G.dev[0] || G.dev[1] ? "ON" : ""), add_("BACK TO THE TITLE", I_TITLE);
        if (page == PG_DEV) add_("EVERY VEHICLE", I_DEV0, G.dev[0] ? "ON" : "OFF"), add_("EVERYTHING UPGRADED", I_DEV1, G.dev[1] ? "ON" : "OFF"), add_("BACK", I_BACK);
        if (page == PG_SHOP) { for (int i = 0; i < Game::MISSIONS; i++) { const bool did = G.cleared >> i & 1, open_ = G.unlocked(i); const std::string g = gift(i); add_(did || open_ ? Game::mission(i).name : "...", I_JOB + i, G.on == i ? "YOU ARE ON IT" : did ? "DONE IN " + clockOf(G.best[i]) + (g.empty() ? "" : "   " + g) : open_ ? std::string(Game::whoName(Game::mission(i).who)) + " IS WAITING" : i < (int)G.plan.size() && !G.plan[i].ok ? "NOT IN THIS CITY" : "NOT YET"); } add_("START THE STORY OVER", I_OVER, sure ? "SURE? ONCE MORE" : ""); add_("BACK", I_BACK); }
        if (page == PG_SET) add_("MOUSE SPEED", I_SENS, std::to_string(set.sens)), add_("VOLUME", I_VOL, std::to_string(set.vol)), add_("PICTURE", I_SCALE, std::to_string(set.scale * 10) + "%"), add_("FIELD OF VIEW", I_FOV, std::to_string(set.fov)), add_("LENS", I_LENS, LENS_NAME[set.lens]), add_("SWAY", I_SWAY, SWAY_NAME[set.sway]), add_("TIME OF DAY", I_CLOCK, CLOCK_NAME[set.clock]), add_("SHADOWS", I_SHADOW, set.shadows ? "ON" : "OFF"), add_("FULL SCREEN", I_FULL, ""), add_("BACK", I_BACK);
        if (page == PG_KEYS) add_("BACK", I_BACK);
        return m;
    }
    float rowY(int i) const { return (page == PG_KEYS ? 1000.f : page == PG_SET ? 400.f : page == PG_SHOP || page == PG_MAKE ? 372.f : 470.f) + i * (page == PG_SHOP || page == PG_MAKE ? 44.f : 58.f); }
    int rowAt(float x, float y, int n) const { const bool thin = page == PG_SHOP || page == PG_MAKE; const float a = thin ? 9.f : 14.f, b = thin ? 34.f : 40.f; for (int i = 0; i < n; i++) if (x > 90 && x < 1100 && y > rowY(i) - a && y < rowY(i) + b) return i; return -1; }
    void go(int p) { page = p; sel = 0; sure = false; }
    void turn(int id, int d) {
        if (id >= I_DIAL) { const int k = id - I_DIAL; setDial(k, dial(draft, k) + d * rangeOf(k).step); return; } if (id == I_SEED) { draftSeed = d < 0 && draftSeed < 2 ? 1 : tmin(999999u, draftSeed + d); return; }
        auto step = [&](int& v, int a, int b, int s = 1) { v = tmax(a, tmin(b, v + d * s)); };
        if (id == I_SENS) step(set.sens, 1, 15); if (id == I_VOL) step(set.vol, 0, 10); if (id == I_SCALE) step(set.scale, 4, 15); if (id == I_FOV) step(set.fov, 45, 90, 3); if (id == I_SWAY) set.sway = (set.sway + d + 4) % 4; if (id == I_CLOCK) set.clock = (set.clock + d + 6) % 6; if (id == I_LENS) set.lens = (set.lens + d + 3) % 3; if (id == I_SHADOW) set.shadows ^= 1; if (id == I_DEV0 || id == I_DEV1) G.dev[id - I_DEV0] ^= true; apply();
    }
    void menu() {
        const float W = ui.W; if (page != PG_TITLE) ui.rect(0, 0, W, 1080, hexC(U_INK, page == PG_MAKE ? .84f : .62f)); else { const size_t n = ui.v->size(); ui.rect(0, 0, 1100, 1080, hexC(U_INK, .66f)); for (size_t i = n; i < ui.v->size(); i++) if ((*ui.v)[i].x > 1) (*ui.v)[i].a = 0; }
        const char* const T_[] = { "", "MEGALOBE", "PAUSED", "SETTINGS", "JOBS", "CONTROLS", "", "DEV MODE", "CITY CREATOR" }; if (page == PG_MAKE) { static const char* const TB[] = { "PUT A CITY TOGETHER, THEN BUILD IT", "DOWNTOWN", "WESTERN ZONE", "EASTERN ZONE", "NORTHERN ZONE", "SOUTHERN ZONE", "HEIGHTS", "EVERYTHING ELSE" }; ui.text(104, 322, TB[tab], 3, hexC(U_AMBER)); ui.text(104, 1030, "TYPE A NUMBER, DRAG IT, OR HOLD LEFT AND RIGHT", 2, hexC(U_PAPER, .7f)); creatorPlan(); } if (page == PG_DEV) ui.text(104, 370, "C AND H BRING VEHICLES, AGAIN FOR THE NEXT. YOUR OWN PROGRESS STAYS AS IT IS", 3, hexC(U_AMBER)); ui.text(100, page == PG_KEYS ? 70.f : 190.f, T_[page], page == PG_TITLE ? 16.f : page == PG_MAKE ? 10.f : 12.f, hexC(U_PAPER));
        if (page == PG_TITLE) { if (G.cleared) ui.textf(104, 400, 3, hexC(U_AMBER), 0, "%d OF %d JOBS DONE   HIGHEST FLOOR %d", G.doneJobs(), (int)Game::MISSIONS, (int)(G.highest / 4) + 1); else { int most = 0; for (const Bld& b : C.bld) most = tmax(most, b.floors); ui.textf(104, 400, 3, hexC(U_AMBER), 0, "%d BLOCKS AND %d FLOORS", GX * GZ, most); } if (!note.empty()) ui.text(104, 434, note.c_str(), 2, hexC(U_PAPER)); } if (page == PG_SHOP) ui.text(104, 326, "ENTER TAKES YOU TO WHOEVER GIVES IT. DONE ONES CAN BE DONE AGAIN", 2, hexC(U_AMBER)); if (page == PG_PAUSE) { if (G.on >= 0) ui.textf(104, 370, 3, hexC(U_AMBER), 0, "ON A JOB: %s", Game::mission(G.on).name); else if (C.endless) ui.textf(104, 370, 3, hexC(U_AMBER), 0, "ENDLESS DOWNTOWN   ROOFS CLIMBED %d", G.tops); else ui.textf(104, 370, 3, hexC(U_AMBER), 0, "ROOFS CLIMBED %d OF %d", G.found(), G.roofs()); }
        if (page == PG_KEYS) { static const char* const K[][2] = { { "WASD", "WALK, DRIVE, FLY" }, { "MOUSE", "LOOK. STEERS WHATEVER FLIES" }, { "SHIFT", "RUN, FLY FASTER, AFTERBURNER" }, { "SPACE", "JUMP, HANDBRAKE, TAKE OFF AND CLIMB" }, { "SPACE IN THE AIR", "PARACHUTE, LEAP OFF A THREAD OR A WALL" }, { "LEFT MOUSE", "HOLD TO SWING, LET GO TO FLY ON" }, { "RIGHT MOUSE", "PULLS YOU TO WHERE YOU LOOK. CATCHES AIR TAXIS TOO" }, { "W AND S IN A JET", "FASTER, AND SLOWER UNTIL IT HOVERS" }, { "W INTO A WALL", "JUMP AT IT AND CLIMB. CTRL LETS GO" }, { "CTRL", "DESCEND" }, { "E", "GET IN, ON OR OUT. LIFTS, ELEVATORS, WINDOWS" }, { "0-9 IN AN ELEVATOR", "THE FLOOR. ALSO W S, A D AND THE WHEEL" }, { "Q", "LIFT DOWN" }, { "C", "BRINGS WHAT YOU OWN ON WHEELS. AGAIN: THE NEXT" }, { "H", "BRINGS WHAT YOU OWN WITH WINGS. AGAIN: THE NEXT" }, { "V", "CHANGE THE VIEW" }, { "M", "MAP" }, { "J", "ALL JOBS" }, { "G", "LEAVE THE JOB" },{ "F11", "FULL SCREEN" } }; float y = 215; for (auto& k : K) ui.text(104, y, k[0], 3, hexC(U_AMBER)), ui.text(520, y, k[1], 3, hexC(U_PAPER)), y += 37; }
        const std::vector<Item> m = items(); for (int i = 0; i < (int)m.size(); i++) { const bool on = i == sel; const float y = rowY(i); if (page == PG_MAKE) creatorRow(m[i], y, on); if (on) ui.rect(100, y - (page == PG_MAKE ? 8 : 13), 6, page == PG_MAKE ? 42.f : 54.f, hexC(U_AMBER)); ui.text(124, y, m[i].name.c_str(), 3, hexC(on ? U_AMBER : U_PAPER)); if (!m[i].value.empty()) ui.text(620, y, ((on && page == PG_SET ? "< " : "") + m[i].value + (on && page == PG_SET ? " >" : "")).c_str(), 3, hexC(on ? U_AMBER : U_PAPER)); }
    }

    void frame(FrameDesc& f, int W, int H, float dt, float t, bool noUi = false) {
        camera(dt, t); render(f, W, H, t, noUi);
    }
    void render(FrameDesc& f, int W, int H, float t, bool noUi) { // from eye, ey, ep, er
        cf = dirFrom(ey, ep); cr = norm(cross(cf, UP)); if (fabsf(ep) > 1.56f) cr = cross(dirFrom(ey, 0), UP); cu = cross(cr, cf); if (er) { const vec3 a = cr * cosf(er) + cu * sinf(er); cu = cu * cosf(er) - cr * sinf(er); cr = a; }
        f.cam = eye; f.r = cr; f.u = cu; f.f = cf; f.fov = clampf(set.fov + lensDeg + rushV, 10, 110) * PI / 180; f.shadows = set.shadows != 0; cty = tanf(f.fov / 2); ctx = cty * W / H; f.cut = cut || len(eye - lastEye) > 60 + (G.mode == FLY && G.cur >= 0 ? .07f * len(G.veh[G.cur].vel) : 0); cut = false; lastEye = eye;
        air(f.u_, t); f.draw.clear(); out = &f.draw; things(t); f.bld.resize(C.bld.size()); for (size_t i = 0; i < C.bld.size(); i++) { const City::Sway& s = C.now[i]; BldU b = { { tmax(1.f, C.bld[i].H), 0, 0, 0 }, { s.ax, s.az, s.bx, s.bz } }; f.bld[i] = b; }
        ui.begin(f.ui, W, H); if (noUi) return; if (page == PG_PLAY) hud(); else if (page == PG_MAP) map(); else menu();
    }
    void wait(FrameDesc& f, int W, int H, const Recipe& r) { ui.begin(f.ui, W, H); ui.rect(0, 0, ui.W, 1080, hexC(U_INK)); ui.text(ui.W / 2, 500, "BUILDING THE CITY", 6, hexC(U_PAPER), 1); if (blocksOf(r) > 12000) ui.text(ui.W / 2, 580, "ONE OF THIS SIZE TAKES A WHILE. IT IS STILL WORKING", 3, hexC(U_PAPER, .7f), 1); }
    static int blocksOf(const Recipe& r) { return (r.deep[0] + r.w + r.deep[1]) * (r.deep[2] + r.l + r.deep[3]); }
};
