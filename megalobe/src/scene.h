// scene.h - what gets drawn: camera, daylight, everything that moves, the HUD, the map and the menus.
#pragma once
#include "audio.h"
#include "ui.h"

enum Page { PG_PLAY, PG_TITLE, PG_PAUSE, PG_SET, PG_SHOP, PG_KEYS, PG_MAP };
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
    std::vector<Prop> beacon; struct Orbit { vec3 c; float r, w, a; }; std::vector<Orbit> heli, flock; float planeX = 0, blimpR = 1;
    struct Line { vec3 a, b; float v; }; std::vector<Line> drones, taxis; // back and forth, or one after the other
    struct Pose { vec3 p; float yaw, pitch; }; std::vector<Pose> fly[4]; float jetLag = 0, jetNear = 0; // what jets (0 lands, 1 takes off) and liners (2, 3: one for each runway of the skyport) do, two times a second
    float lensDeg = 0, lensHaze = 1, rushV = 0, tilt = 0, off_ = 0; vec3 offN = { 0, 0, 0 }, asideV = { 0, 0, 0 }; // see lens(); swinging; and off_: arms stretched, away from the wall
    bool cut = true; float adapt = 1; std::vector<std::pair<float, float>> pins;
    Scene(Game& g) : G(g), C(g.C) {}

    void newCity() { // things that depend on what was built
        beacon.clear(); heli.clear(); cut = true;
        for (const Mass& m : C.mass) if (m.kind == K_SOLID && m.bld && m.x1 - m.x0 <= 4 && m.z1 - m.z0 <= 4 && m.y1 > 900 && m.y1 - m.y0 > 16) { Prop p = { M_BEACON, (m.x0 + m.x1) * .125f, m.y1 * VX, (m.z0 + m.z1) * .125f, 0, (int)m.bld, 0xffffff }; beacon.push_back(p); }
        for (const Pad& q : C.pad) if (C.bld[q.bld].size) for (int k = 0; k < 2; k++) { Prop p = { M_BEACON, q.p.x + (k ? 7.f : -7.f), q.p.y, q.p.z + (k ? 7.f : -7.f), 0, q.bld, 0xffffff }; beacon.push_back(p); }
        u32 r = C.seed * 77 + 5;
        for (int n = 0; n < 900 && heli.size() < 16; n++) { Orbit o = { V(300 + (CITY_X - 600) * rnd01(r), 120 + 1500 * rnd01(r) * rnd01(r), 300 + (CITY_Z - 600) * rnd01(r)), 120 + 300 * rnd01(r), 0, 6 * rnd01(r) }; o.w = (rnd01(r) < .5f ? -1 : 1) * 38 / o.r; bool ok = true; for (int k = 0; k < 90 && ok; k++) for (int q = 0; q < 3 && ok; q++) ok = !C.solidAt(o.c + V(cosf(k * .0698f) * (o.r + 14 * (q - 1)), 0, sinf(k * .0698f) * (o.r + 14 * (q - 1)))); if (ok) heli.push_back(o); }
        routes(r);
        float best = 0; for (float x = I0 * CELL + 200; x < I0 * CELL + 2300; x += 50) { float d = 1e9f; for (const Bld& b : C.bld) if (b.H > 2500) d = tmin(d, fabsf(b.cx - x) - b.hx); if (d > best && d < 350) best = d, planeX = x; }
        titleA = 0; float far_ = -1; const vec3 mid = V(HWY_X, 700, (C.strad0 + 2.5f) * CELL); // somewhere with a view of the big one
        for (int k = 0; k < 24; k++) for (float R = 900; R < 1700; R += 200) { const float a = k * PI / 12; const vec3 e = mid + V(sinf(a) * R, -420, cosf(a) * R); if (e.z < 0 || e.z > CITY_Z || e.x < 0 || e.x > CITY_X) continue; float t = 0; const vec3 d = norm(mid - e); while (t < R - 250 && !C.solidAt(e + d * t) && !C.solidAt(e + V(0, -30, 0))) t += 6; const vec3 si = cross(d, UP); const float q = t - fabsf(R - 1300) * .3f + 60 * cosf(a - .5f) + (clear(e, e + d * (R - 330), 60, 12) ? 700 : 0) + (clear(e + si * 60, e + si * 160 + d * 200, 30, 12) ? 150 : 0) + (clear(e - si * 60, e - si * 160 + d * 200, 30, 12) ? 150 : 0); if (q > far_) far_ = q, titleA = a, titleR = R; }
    }
    bool clear(vec3 a, vec3 b, float R, float step) const { // room for something R wide all the way?
        const vec3 d = b - a; const float L = len(d); const vec3 f = d * (1 / tmax(L, .01f)), s = fabsf(f.y) > .9f ? V(1, 0, 0) : norm(cross(f, UP));
        for (float q = 0; q <= L; q += step) for (int k = -1; k <= 1; k++) if (C.solidAt(a + f * q + s * (k * R)) || C.solidAt(a + f * q + s * (k * R) + V(0, R * .4f, 0))) return false;
        return true;
    }
    static void trip(std::vector<Pose>& o, const std::vector<vec3>& p, const std::vector<float>& v) { // through the points p, with speed v[i] at p[i]. A place for every half second
        o.clear(); Path w; w.set(p, false); float s = 0; size_t k = 0;
        for (int n = 0; n < 1600 && s < w.L; n++) { while (k + 2 < p.size() && s > w.at[k + 1]) k++; const float u = clampf((s - w.at[k]) / tmax(.1f, w.at[k + 1] - w.at[k]), 0, 1); Pose q; w.place(s, 0, q.p, q.yaw, q.pitch); o.push_back(q); s += tmax(2.0f, sqrtf(lerpf(v[k] * v[k], v[k + 1] * v[k + 1], u))) * .5f; }
    }
    static Pose at(const std::vector<Pose>& f, float t) { const float q = t * 2; const size_t i = tmin(f.size() - 2, (size_t)tmax(0.f, q)); const float u = clampf(q - i, 0, 1); Pose a = f[i], b = f[i + 1]; a.p = mix(a.p, b.p, u); a.yaw += wrapAngle(b.yaw - a.yaw) * u; a.pitch = lerpf(a.pitch, b.pitch, u); return a; }
    void routes(u32& r) { // where everything that flies can go without hitting anything
        flock.clear(); drones.clear(); taxis.clear();
        for (int n = 0; n < 1500 && flock.size() < 150; n++) { Orbit o = { V(CITY_X * rnd01(r), 14 + 90 * rnd01(r), CITY_Z * rnd01(r)), 18 + 26 * rnd01(r), 0, 6 * rnd01(r) }; o.w = (rnd01(r) < .5f ? -1 : 1) * 9 / o.r; bool ok = true; for (int k = 0; k < 20 && ok; k++) ok = !C.solidAt(o.c + V(cosf(k * .314f) * o.r, 0, sinf(k * .314f) * o.r)); if (ok) flock.push_back(o); }
        for (int n = 0; n < 6000 && drones.size() < 900; n++) { const bool az = rnd01(r) < .5f; const float c = floorf(rnd01(r) * (az ? GX : GZ)) * CELL + (rnd01(r) < .5f ? -3 : 3), s = floorf(rnd01(r) * ((az ? GZ : GX) - 4)) * CELL + 20, L = 120 + 230 * rnd01(r), y = 9.5f + 26 * rnd01(r) * rnd01(r); Line l = { az ? V(c, y, s) : V(s, y, c), az ? V(c, y, s + L) : V(s + L, y, c), 7 + 6 * rnd01(r) }; if (clear(l.a, l.b, 1, 3)) drones.push_back(l); }
        for (int n = 0; n < 900 && taxis.size() < 18; n++) { const bool az = rnd01(r) < .6f; const float c = (3 + floorf(rnd01(r) * ((az ? GX : GZ) - 6))) * CELL, y = 105 + 620 * rnd01(r) * rnd01(r); Line l = { az ? V(c, y, -400) : V(-400, y, c), az ? V(c, y, CITY_Z + 400) : V(CITY_X + 200, y, c), 34 + 12 * rnd01(r) }; bool ok = clear(l.a, l.b, 26, 9); for (const Line& o : taxis) ok &= fabsf(o.a.y - y) > 14; if (ok) { if (rnd01(r) < .5f) std::swap(l.a, l.b); taxis.push_back(l); } }
        blimpR = 1; for (float k : { 1.f, .9f, 1.1f, .8f, 1.2f, 1.35f }) { bool ok = true; for (int q = 0; q < 180 && ok; q++) ok = !C.solidAt(V(HWY_X + cosf(q * .0349f) * 1010 * k, 980, J0 * CELL + 1900 + sinf(q * .0349f) * 1500 * k)); if (ok) { blimpR = k; break; } }
        const float X = AIR_X, r0 = X + 760, r1 = X + 1180, g = .25f, tx = X + 555, h0 = AIR_Z0 + 235, h1 = AIR_Z0 + 535, c1 = AIR_Z0 + 900; // a landing on the far runway, and a start from the near one
        trip(fly[0], { V(r1, 520, AIR_Z1 + 9000), V(r1, g + 12, AIR_Z1 - 50), V(r1, g, AIR_Z1 - 450), V(r1, g, c1 + 300), V(r1, g, c1), V(tx, g, c1), V(tx, g, h1), V(X + 440, g, h1) }, { 110, 78, 70, 16, 10, 11, 9, 5 });
        trip(fly[1], { V(X + 440, g, h0), V(tx, g, h0), V(tx, g, AIR_Z1 - 30), V(r0, g, AIR_Z1 - 30), V(r0, g, AIR_Z1 - 160), V(r0, g, AIR_Z0 + 1500), V(r0, 60, AIR_Z0 + 1050), V(r0, 1500, AIR_Z0 - 8000) }, { 4, 8, 13, 9, 6, 84, 92, 150 });
        float far_ = -1; for (float lag = 0; lag < 150; lag += 5) { float near_ = 1e9f; for (float u = 0; u < 150; u += 1) for (float a = u; a * 2 < fly[0].size() - 1; a += 150) for (float b = u + lag; b * 2 < fly[1].size() - 1; b += 150) near_ = tmin(near_, len(at(fly[0], a).p - at(fly[1], b).p)); if (near_ > far_) far_ = near_, jetLag = lag; } LOG("airport: jets stay %.0f m apart", far_);
        for (int k = 0; k < 2; k++) { // in from one side, down, and out again on whichever side is free
            fly[2 + k].clear(); if (k >= (int)C.sky2.size()) continue; const City::Strip& q = C.sky2[k]; const vec3 pad = V(q.x - 18, C.skyY, floorf((q.z0 + q.z1) / 2) - 40), up_ = pad + V(0, 46, 0); std::vector<vec3> way;
            for (int n = 0; n < 48 && way.size() < 2; n++) { const float a = (n & 1 ? PI : 0) + ((n >> 1) & 1 ? -1 : 1) * (n >> 2) * .11f; const vec3 e = up_ + V(sinf(a) * 4200, 420, cosf(a) * 4200); if (clear(up_, e, 30, 11)) way.push_back(e); }
            if (way.empty()) { LOG("skyport: no way in to runway %d", k); continue; } const vec3 in_ = way[0], out_ = way.back(); const float y0 = yawOf(flat(up_ - in_)), y1 = yawOf(flat(out_ - up_)); std::vector<Pose>& f = fly[2 + k];
            auto put = [&](vec3 p, float yaw, float pitch) { Pose o = { p, yaw, pitch }; f.push_back(o); };
            for (int n = 0; n < 100; n++) { const float u = 1 - n / 100.f; put(up_ + (in_ - up_) * (u * u), y0, .10f * (1 - u)); } for (int n = 0; n < 24; n++) put(mix(up_, pad, smooth(0, 1, n / 24.f)), y0, 0); for (int n = 0; n < 70; n++) put(pad, y0, 0); for (int n = 0; n < 24; n++) put(mix(pad, up_, smooth(0, 1, n / 24.f)), y0 + wrapAngle(y1 - y0) * smooth(.3f, 1, n / 24.f), 0); for (int n = 0; n <= 100; n++) { const float u = n / 100.f; put(up_ + (out_ - up_) * (u * u), y1, -.08f * (1 - u)); }
        }
    }
    void apply() { G.swayK = SWAY_K[set.sway]; if (set.clock) { G.tod = CLOCK_AT[set.clock]; G.dayLen = 1e9f; } else G.dayLen = 1500; }

    // A tilt shift makes a city look like a toy: nothing but a thin slice of it is sharp, as if it were right in front of the lens. This does the
    // opposite. Everything stays sharp; below a giant the lens gets wider the more it fills the view, so its edges race away to one point; from
    // far off it gets longer, so what stands behind piles up; and the air is thicker, so that every kilometer shows.
    void lens(float dt) {
        const float k = LENS_K[set.lens]; float over = 0, away = 1e9f;
        for (const Bld& b : C.bld) { if (b.size < 1 || b.size > 3) continue; const float dx = tmax(0.f, fabsf(eye.x - b.cx) - b.hx), dz = tmax(0.f, fabsf(eye.z - b.cz) - b.hz), d = sqrtf(dx * dx + dz * dz); if (b.size == 3) away = tmin(away, d); const vec3 to = norm(V(b.cx - eye.x, 0, b.cz - eye.z)); over = tmax(over, smooth(.75f, 1.45f, atan2f(b.H - eye.y, d + 25)) * smooth(-.3f, .5f, dot(to, dirFrom(ey, 0)) + ep)); }
        const float wide = over * smooth(-.05f, .75f, ep) * 13, narrow = G.mode == FLY ? smooth(700, 3200, away) * 9 : 0, want = page == PG_TITLE || back == PG_TITLE ? 0 : k * (wide - narrow);
        const float rush = G.mode == FOOT && !G.ground && G.webbed && page != PG_TITLE ? smooth(16, 58, len(G.vel)) * 13 : 0; rushV = cut ? rush : damp(rushV, rush, 3, dt);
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
            const Veh& v = G.veh[G.cur]; const bool h = v.heli(), big = v.mesh == M_BUS || v.mesh == M_TRUCK;
            follow = h ? v.yaw : wrapAngle(v.yaw - wrapAngle(v.yaw - follow) * expf(-7 * dt)); if (fabsf(wrapAngle(v.yaw - follow)) > 1.2f) follow = v.yaw;
            if (G.first) { eye = v.pos + rotY(V(h ? 0 : -.35f, h ? 1.7f : big ? 2.3f : 1.15f, h ? -1.6f : big ? -4 : -.2f), v.yaw); ey = v.yaw + G.camYaw; ep = v.pitch * .7f + G.camPitch; er = v.roll * .5f; }
            else { ey = follow + G.camYaw; ep = -.13f + (h ? .03f : 0) + G.camPitch; const vec3 a = v.pos + V(0, h ? 5.2f : big ? 3.2f : 1.7f, 0), d = -dirFrom(ey, ep); const float D = h ? 14.f : big ? 14.f : 6.6f; float q = .6f; while (q < D && !C.solidAt(a + d * (q + .5f))) q += .3f; eye = a + d * tmin(q, D); if (eye.y < .4f) eye.y = .4f; }
        }
        // one feels it when the floor goes away sideways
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
            float open_ = 1; if (eye.x > 0 && eye.z > 0 && eye.x < CITY_X && eye.z < CITY_Z) { const int i = tmin(City::SX - 1, (int)(eye.x / 24)), k = tmin(City::SZ - 1, (int)(eye.z / 24)), j = tmin(City::SY - 1, (int)(sqrtf(tmax(0.f, eye.y) / 5600) * (City::SY - 1) + .5f)); open_ = C.sky[((size_t)k * City::SY + j) * City::SX + i] / 255.f; }
            bool lit = true; for (float q = 5; q < 2600 && lit; q *= 1.12f) { const vec3 p = eye + L * q; const int i = ifloor(p.x / 8), k = ifloor(p.z / 8); if (i >= 0 && k >= 0 && i < City::HX && k < City::HZ) lit = p.y > C.top[k * City::HX + i]; }
            const bool in_ = G.room && page != PG_TITLE && back != PG_TITLE; const float want = in_ ? lerpf(.62f, 1.25f, day) : lerpf(1, (lit ? 1.f : 1.28f) + .35f * (1 - open_), day);
            memset(u.gate, 0, sizeof u.gate); memset(u.room0, 0, sizeof u.room0); const City::Gate& g = C.gate; if (g.m >= 0 && g.gap > 0) { const Mass& q = C.mass[g.m]; const City::Bank B = City::bankOf(q); u.gate[0] = (float)(q.x0 + B.x); u.gate[1] = (float)(q.y0 + g.row * 16); u.gate[2] = (float)(q.z0 + B.z); u.gate[3] = (float)(g.k * 8 + g.gap); }
            if (in_) { const Mass& q = C.mass[G.room]; const float s = (float)City::shellOf(q); const vec3 o = C.off(q.bld, eye.y) - eye; put(u.room0, V((q.x0 + s) * VX, q.y0 * VX, (q.z0 + s) * VX) + o, 1); put(u.room1, V((q.x1 - s) * VX, q.y1 * VX, (q.z1 - s) * VX) + o, 1); } adapt = cut ? want : damp(adapt, want, 1.6f, 1 / 60.f);
        }
        const vec3 zen = mix(mix(zn, zd, day), zl * (.35f + .65f * day), low * .8f), hor = mix(mix(hn, hd, day), hl * (.25f + .75f * day), low * .8f);
        put(u.zen, zen, 0); put(u.hor, hor, 0); put(u.amb, (zen * .55f + hor * .72f + V(.10f, .07f, .03f) * day) * 1.45f + V(.010f, .009f, .011f) * night, 0); put(u.bounce, (hor + V(.25f, .18f, .08f) * day) * (.34f + .06f * day) + V(.016f, .011f, .007f) * night, 0); put(u.glow, mix(V(1, .85f, .6f) * .55f, V(1, .42f, .14f) * .9f, low) * smooth(-.14f, .02f, h), 0);
        put(u.disc, sun, 0); u.cam[3] = (float)fmod(t, 3600.0); u.cloud[0] = 1550; u.cloud[1] = 520; u.cloud[2] = .56f; u.cloud[3] = 0;
        u.windv[0] = (float)fmod(G.t * 7, 90000); u.windv[1] = (float)fmod(G.t * 4, 90000); u.windv[2] = lerpf(1.7f, .62f, day) * adapt; u.windv[3] = lerpf(1.0f, 1.25f, low) * lensHaze;
        memset(u.headP, 0, sizeof u.headP); memset(u.headD, 0, sizeof u.headD);
        if (page != PG_TITLE && back != PG_TITLE) {
            if (G.mode != FOOT && night > .05f) { const Veh& v = G.veh[G.cur]; for (int k = 0; k < 2; k++) { const vec3 p = v.pos + rotY(V(v.heli() ? 0 : k ? .7f : -.7f, .75f, -2.3f), v.yaw) - eye, d = dirFrom(v.yaw, v.heli() ? -.55f : -.07f); if (v.heli() && k) break; put(u.headP[k], p, (v.heli() ? 900 : 70) * night); put(u.headD[k], d, v.heli() ? .90f : .80f); } }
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
    void alive(float t) { // what goes on whether one is there or not. t repeats itself for nobody, so all of this is only sums
        for (const Prop& p : C.smoke) { // smoke, steam
            const vec3 q = V(p.x, p.y, p.z); const float S = p.yaw, d = len(q - eye); if (d > 1800 + 900 * S) continue; const int n = d > 2500 ? 7 : 12; const float life = 14 + 5 * S;
            for (int k = 0; k < n; k++) { const float u = fmodf(t / life + k / (float)n + p.x * .01f, 1), a = k * 2.4f + p.z, w = u * u * 34 * S, g = (.30f + 1.5f * u) * (S > 5 ? 1.7f : .75f) * S * (1 - smooth(.72f, 1, u)); if (g < .05f) continue; const float c = S < 3 ? .62f : .90f; add(M_PUFF, q + C.off(p.bld, p.y) + V(w * .85f + sinf(a) * u * 6 * S, (u * (2 - u)) * 40 * S, w * .4f + cosf(a) * u * 6 * S), a + t * .05f, V(c, c, c * .98f), .5f, 0, 0, g); }
        }
        for (const Prop& p : C.crane) if (len(V(p.x, p.y, p.z) - eye) < 4000) add(M_CRANE, V(p.x, p.y, p.z), p.yaw + 1.3f * sinf(t * .045f + p.x), V(1, 1, 1), .6f);
        for (size_t i = 0; i < C.gondola.size(); i++) { const City::Gondola& g = C.gondola[i]; const float lo = g.y0 + 4, hi = g.y1 - 16, y = lerpf(lo, hi, .5f + .5f * sinf(t * .8f / tmax(30.f, hi - lo) + i * 1.7f)); const vec3 q = V(g.x, y, g.z); if (len(q - eye) > 1100) continue; const vec3 o = V(g.face == 0 ? -1.f : g.face == 1 ? 1.f : 0, 0, g.face == 2 ? -1.f : g.face == 3 ? 1.f : 0); add(M_GONDOLA, q + o * .15f + C.off(g.bld, y), yawOf(o * -1), V(.9f, .45f, .10f), .5f); }
        for (int s = 0; s < 2; s++) for (int k = 0; k < 5; k++) { // trains. They stop at every platform
            const float u = fmodf(t / 38 + k * 2 + s * .5f, 10), n = floorf(u), x = 440 - 576 + 576 * (n + smooth(0, .70f, u - n)); const float d = s ? -1.f : 1.f, X = s ? 4912 - x : x;
            for (int c = 0; c < 8; c++) { const vec3 p = V(X + (c - 3.5f) * 17.9f, 62, JX * CELL + d * 2.6f); if (p.x > 197 && p.x < (GX - 2) * CELL - 5 && len(p - eye) < 5000) add(M_TRAIN, p, yawOf(V(d, 0, 0)), V(1, 1, 1), .5f); }
        }
        for (size_t i = 0; i < drones.size(); i++) { const Line& l = drones[i]; if (len(l.a - eye) > 620) continue; const float L = len(l.b - l.a), u = fmodf(t * l.v + i * 37.f, 2 * L), q = u < L ? u : 2 * L - u; const vec3 p = mix(l.a, l.b, q / L); if (len(p - eye) < 260) add(M_DRONE, p + V(0, .25f * sinf(t * 2 + i), 0), yawOf((l.b - l.a) * (u < L ? 1 : -1)), V(1, 1, 1), .5f, -.12f); }
        for (size_t i = 0; i < taxis.size(); i++) { const Line& l = taxis[i]; const float L = len(l.b - l.a); const int n = (int)(L / 260); for (int k = 0; k < n; k++) { const float q = fmodf(t * l.v + 260.f * k + 90 * hf(k, (u32)i, 3), n * 260.f); if (q > L) continue; const vec3 p = mix(l.a, l.b, q / L); if (len(p - eye) < 2600) add(M_AIRTAXI, p, yawOf(l.b - l.a), rgb(k % 3 ? 0xf0b020 : k % 2 ? 0xe4e2da : 0x2a5a8a), .5f, -.06f); } }
        for (size_t i = 0; i < flock.size(); i++) { const Orbit& o = flock[i]; if (len(o.c - eye) > 520) continue; for (int k = 0; k < 9; k++) { const float a = o.a + t * o.w + .16f * k * (o.w > 0 ? -1 : 1), s = o.w > 0 ? 1.f : -1.f, R = o.r + 3 * sinf(k * 2.1f + t * .4f); add(((int)(t * 6 + k * 1.7f) & 1) ? M_BIRD_B : M_BIRD, o.c + V(cosf(a) * R, sinf(k * 5.f + t * .7f) * 1.6f, sinf(a) * R), yawOf(V(-sinf(a) * s, 0, cosf(a) * s)), i % 3 ? V(.55f, .56f, .60f) : V(.12f, .12f, .13f), .5f, 0, -.35f * s); } }
        jetNear = 0; auto jet = [&](int mesh, const Pose& p, u32 c) { const float d = len(p.p - eye); if (d < 11000) add(mesh, p.p, p.yaw, rgb(c), .5f, p.pitch); jetNear = tmax(jetNear, 1 - smooth(30, 1300, d)); };
        for (int k = 0; k < 2; k++) for (float a = fmodf(t + (k ? jetLag : 0), 150); a * 2 < (float)fly[k].size() - 1; a += 150) { static const u32 K[3] = { 0xb03a24, 0x2a5a8a, 0x1f6a78 }; jet(P_JET, at(fly[k], a), K[(int)(a / 150 + k) % 3]); }
        for (int k = 2; k < 4; k++) if (fly[k].size() > 2) { const float all = fly[k].size() * .5f; jet(M_LINER, at(fly[k], fmodf(t + k * 70, all)), k & 1 ? 0xd07a20 : 0x2a5a8a); }
        if (eye.y > 1000 && eye.y < 1500) for (const City::Strip& s : C.sky2) for (int k = 0; k < 40; k++) { // passengers
            const float v = 1.1f + .5f * hf(k, 1, 1), L = 90, b = s.z0 + 12 + (s.z1 - s.z0 - 120) * hf(k, 2, 2), u = fmodf(t * v + 200 * hf(k, 3, 3), 2 * L); const vec3 p = V(s.x + 8 + 11 * hf(k, 4, 4), C.skyY, b + (u < L ? u : 2 * L - u)); if (len(p - eye) < 260) add((k & 1 ? M_LADY : M_MAN) + ifloor(fmodf(t * v * 1.7f + k * .3f, 2)) + 1, p, u < L ? PI : 0, rgb(carColor(hs(k))), .5f); }
    }
    void things(float t) {
        const float low = eye.y; const int ci = ifloor(eye.x / CELL), cj = ifloor(eye.z / CELL); const Traffic& T = G.T;
        static const float FAR_[P_KINDS] = { 700, 420, 110, 160, 130, 260, 1100, 1100, 1100, 900, 130, 180, 1500, 900, 900, 900, 900, 900, 900, 220, 9000 };
        if (low < 1300) for (int j = tmax(0, cj - 14); j <= tmin(GZ - 1, cj + 14); j++) for (int i = tmax(0, ci - 14); i <= tmin(GX - 1, ci + 14); i++) {
            const vec3 m = V((i + .5f) * CELL, 0, (j + .5f) * CELL); const float d0 = len(m - eye) - 68;
            for (const Prop& p : C.prop[j][i]) { if (d0 > FAR_[p.mesh]) continue; vec3 c = V(1, 1, 1); if (p.mesh == P_SIGNAL) c = rgb(T.lamp(ifloor(p.x / CELL + .5f), ifloor(p.z / CELL + .5f), fabsf(fabsf(p.yaw) - PI / 2) < .1f ? 1 : 0)); else if (p.tint != 0xffffff) c = rgb(p.tint); add(p.mesh, V(p.x, p.y, p.z), p.yaw, c); }
            if (d0 < 650) for (const Parked& p : T.parked[j][i]) if (p.mesh >= 0) add(p.mesh, p.pos, p.yaw, rgb(p.tint));
            if (d0 < 230) for (int k = 0; k < Traffic::CROWD; k++) { Walker w; if (T.walker(i, j, k, w)) add(w.mesh, w.pos, w.yaw, rgb(w.tint), .5f); }
        }
        for (const Prop& p : C.high) { const vec3 q = V(p.x, p.y, p.z); if (len(q - eye) < FAR_[p.mesh]) add(p.mesh, q + C.off(p.bld, p.y), p.yaw, rgb(p.tint), p.bld ? .6f : 1); }
        for (const RoadCar& c : T.car) if (len(c.pos - eye) < 2200) add(c.mesh, c.pos, c.yaw, rgb(c.tint), .5f, 0, 0, 1, c.siren || c.brake);
        for (const Stream& f : T.flow) for (const RouteCar& c : f.q) if (len(c.pos - eye) < 3600) add(c.mesh, c.pos, c.yaw, rgb(c.tint), .5f, c.pitch, 0, 1, c.brake);
        for (size_t i = 0; i < G.stand.size(); i++) { const Game::Stand& s = G.stand[i]; if (G.t - s.gone < 300) continue; const vec3 p = s.p + C.off(s.bld, s.p.y); if (len(p - eye) < 2500) copter(p, Game::standYaw((int)i), 0, 0, Game::standTint((int)i), .6f, s.bld ? .6f : 1); }
        alive(t);
        for (size_t i = 0; i < G.veh.size(); i++) { const Veh& v = G.veh[i]; if (v.mesh < 0) continue; const bool own = G.mode != FOOT && G.cur == (int)i && back != PG_TITLE; if (own && G.first) continue; if (v.heli()) copter(v.pos, v.yaw, v.pitch, v.roll, v.tint, v.turn, own ? 0.f : .5f); else add(v.mesh, v.pos, v.yaw, rgb(v.tint), own ? 0.f : v.who ? .6f : 1.f, v.pitch, v.roll); }
        for (size_t i = 0; i < C.lift.size(); i++) { const vec3 p = G.cab((int)i); if (len(p - eye) < 2500) add(M_CAB, p, C.lift[i].dir > 0 ? PI : 0, V(1, 1, 1), G.inLift == (int)i ? 0.f : .5f); }
        for (const Prop& p : beacon) add(M_BEACON, V(p.x, p.y, p.z) + C.off(p.bld, p.y), 0, V(1, 1, 1), .5f, 0, 0, clampf(len(V(p.x, p.y, p.z) - eye) / 900, .5f, 4));
        for (const Orbit& o : heli) { const float a = o.a + t * o.w, s = o.w > 0 ? 1.f : -1.f; const vec3 p = o.c + V(cosf(a) * o.r, 0, sinf(a) * o.r), d = V(-sinf(a) * s, 0, cosf(a) * s); copter(p, yawOf(d), -.12f, -.2f * s, 0x9c2f22, t * 34, .5f); }
        { const float a = t * .012f; const vec3 c = V(HWY_X, 980 + 14 * sinf(t * .1f), J0 * CELL + 1900); add(M_BLIMP, c + V(cosf(a) * 1010, 0, sinf(a) * 1500) * blimpR, yawOf(V(-sinf(a) * 1010, 0, cosf(a) * 1500)), V(1, 1, 1), .6f); }
        for (int k = 0; k < 2; k++) { const float z = fmodf(t * 150 + k * 9000.f, 18000) - 7000; add(M_PLANE, V(planeX + k * 30, 2900 + k * 900.f, k ? z : 3800 - z), k ? PI : 0, V(1, 1, 1), .5f); }
        if (page == PG_TITLE || back == PG_TITLE) return;
        const float gl = .6f + .25f * sinf(t * 3); if (!G.have) for (const Job& j : G.offer) add(M_PINPOST, G.spotAt(j.a), t * .5f, V(1, .50f, .06f) * gl, 0); else add(M_PINPOST, G.spotAt(G.job.b), t * .5f, V(.08f, .8f, .62f) * gl, 0);
        { // the ways up
            const vec3 blue = V(.02f, .20f, .9f) * (gl + .2f), m = G.me(); for (const Lift& l : C.lift) { const vec3 p = V(l.x, l.stop[0], l.z + l.dir * 3.4f) + C.off(l.bld, l.stop[0]); if (len(p - eye) < 900) add(M_PINPOST, p, t * .5f, blue, 0); }
            if (G.mode != FLY) for (size_t i = 1; i < C.bld.size(); i++) { const Bld& q = C.bld[i]; if (fabsf(m.x - q.cx) > q.hx + 70 || fabsf(m.z - q.cz) > q.hz + 70) continue; const Game::Hoist& h = G.hoist((int)i); if (h.state != 1) continue; if (G.ring == (int)i && G.mode == FOOT) continue; if (m.y < 30 && !h.door) add(M_PINPOST, h.g, t * .5f, blue, 0, 0, 0, .4f); if (fabsf(m.y - h.r.y) < 30) add(M_PINPOST, h.r + C.off((int)i, h.r.y), t * .5f, blue, 0, 0, 0, .4f); }
            if (G.mode != FLY && m.y < 30 && !G.room) for (const City::Entry& e : C.entry) if (C.mass[e.m].bld && fabsf(e.p.x - m.x) < 60 && fabsf(e.p.z - m.z) < 60 && len(flat(e.p - eye)) > 3.2f) add(M_PINPOST, e.p, t * .5f, blue, 0, 0, 0, .34f);
        }
        if (G.mode == FOOT) hands();
        if (!G.have) for (const Job& j : G.offer) add(M_PARCEL, G.spotAt(j.a) + V(0, .1f + .1f * sinf(t * 2), 0), t, V(1, 1, 1), 0, 0, 0, 1.4f);
        if (G.mode == FOOT && G.chute) add(M_CHUTE, G.pos + V(0, 6.2f, 0), G.yaw, V(1, 1, 1), 0);
        if (G.mode == FOOT && G.carry) add(M_CARRY, eye + dirFrom(ey, ep) * .66f - cross(cross(dirFrom(ey, 0), UP), dirFrom(ey, ep)) * (.52f - .012f * sinf(G.stepT * 3)), ey, V(1, 1, 1), 0, ep, 0, .32f);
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
    void pin(vec3 p, u32 c, const std::string& name, float pay = 0, const std::string& tag = "") {
        float x, y; const bool in = project(p + V(0, 3, 0), x, y); const vec3 d = p - G.me(); const float far_ = len(d); if (far_ < 6) return;
        for (int k = 0; k < 7; k++) { // side by side: the nearest free place, left or right
            const float X = x + 205.f * ((k + 1) / 2) * (k & 1 ? 1 : -1); bool free_ = k == 0 || (X > 120 && X < ui.W - 220);
            for (auto& q : pins) free_ &= fabsf(q.first - X) >= 200 || fabsf(q.second - y) >= 75;
            if (free_) { x = X; break; }
        }
        pins.push_back({ x, y });
        ui.diamond(x, y, 13, hexC(U_INK, .8f)); ui.diamond(x, y, 9, hexC(c)); ui.text(x, y + 18, (dist(far_) + (pay > 0 ? "  $" + std::to_string((int)pay) : "")).c_str(), 2, hexC(U_PAPER), 1);
        if (!tag.empty()) ui.text(x, y + 41, tag.c_str(), 2, hexC(c), 1); else if (fabsf(d.y) > 25) { char b[40]; snprintf(b, sizeof b, d.y > 0 ? "%d FLOORS UP" : "%d FLOORS DOWN", (int)(fabsf(d.y) / 4)); ui.text(x, y + 41, b, 2, hexC(c), 1); }
        if (in && !name.empty() && fabsf(x - ui.W / 2) < 150 && fabsf(y - 540) < 150) ui.text(x, y - 40, name.c_str(), 2, hexC(U_PAPER), 1);
    }
    void ways(vec3 p) { // which lift to take
        if (G.mode == FLY || G.inLift >= 0) return; Game::Way w; bool any = false;
        if (G.have) { any = G.way(G.job.b, p, w); if (!any && fabsf(p.y - G.spotAt(G.job.b).y) < 4) return; }
        else for (const Job& j : G.offer) if (!any && len(flat(G.spotAt(j.a) - p)) < 200) any = G.way(j.a, p, w);
        if (!any && G.room) { if (p.y < 3) pin(G.bankFront(G.room, p.y), U_BLUE, "", 0, "ELEVATORS"); return; }
        if (!any && p.y < 60) { float bd = G.found() ? 250.f : 1e9f; for (size_t i = 0; i < C.lift.size(); i++) { const Lift& l = C.lift[i]; if (l.stop[0] > 3 || G.seen[l.bld]) continue; const vec3 q = V(l.x, l.stop[0], l.z + l.dir * 3.4f); const float d = len(q - p); if (d < bd) bd = d, any = true, w = { q, (int)i, 0, (int)l.stop.size() - 1, (int)(l.stop.back() / 4) }; } }
        if (any) pin(w.p, U_BLUE, "", 0, (w.lift == -2 ? "WAY IN, FLOOR " : w.lift < 0 ? "ELEVATOR TO FLOOR " : "LIFT TO FLOOR ") + std::to_string(w.floor));
    }
    void hud() {
        const vec3 p = G.me(); const float W = ui.W; pins.clear();
        if (!G.trip.state) { if (!G.have) for (const Job& j : G.offer) pin(G.spotAt(j.a), U_AMBER, j.what + " TO " + j.to, j.pay); else pin(G.spotAt(G.job.b), U_TEAL, G.job.to); ways(p); }
        // compass
        for (int k = 0; k < 24; k++) { const float a = wrapAngle(k * PI / 12 - ey); if (fabsf(a) > .8f) continue; const float x = W / 2 + a * 420; static const char* const N[4] = { "N", "E", "S", "W" }; if (k % 6 == 0) ui.text(x, 26, N[k / 6], 3, hexC(U_PAPER), 1); else ui.rect(x - 1.5f, 34, 3, k % 3 ? 9.f : 16.f, hexC(U_PAPER, .65f)); }
        ui.tri(W / 2 - 7, 62, W / 2 + 7, 62, W / 2, 53, hexC(U_AMBER));
        // money and work
        ui.textf(44, 36, 5, hexC(U_PAPER), 0, "$%d", G.money);
        if (G.have) { ui.text(44, 98, G.job.what.c_str(), 3, hexC(U_TEAL)); ui.textf(44, 134, 2, hexC(U_PAPER), 0, "TO %s", G.job.to.c_str()); const float left = G.job.par * 1.6f - G.jobT; ui.rect(44, 164, 300, 8, hexC(U_INK, .55f)); ui.rect(44, 164, 300 * clampf(left / (G.job.par * 1.6f), 0, 1), 8, hexC(left > G.job.par * .6f ? U_TEAL : U_AMBER)); ui.textf(44, 184, 2, hexC(U_PAPER, .85f), 0, "PAYS $%d   TIP $%d", (int)(G.job.pay * G.fragile), (int)(clampf(1.6f - G.jobT / G.job.par, 0, 1) * G.job.pay * .8f)); }
        else ui.text(44, 98, G.offer.empty() ? "NO PARCELS" : "PARCELS ARE WAITING", 2, hexC(U_AMBER));
        // how high: the whole of the tallest one on a line, you next to it
        { const float x = W - 60, y0 = 960, y1 = 190, top = 5400; ui.rect(x, y1, 3, y0 - y1, hexC(U_PAPER, .55f)); for (int f = 0; f <= 1300; f += 100) { const float y = y0 - f * 4 / top * (y0 - y1); ui.rect(x - (f % 500 ? 8 : 16), y - 1, f % 500 ? 8.f : 16.f, 2, hexC(U_PAPER, .55f)); }
          const float y = y0 - clampf(p.y / top, 0, 1) * (y0 - y1); ui.tri(x + 6, y, x + 22, y - 9, x + 22, y + 9, hexC(U_AMBER)); const int f = (int)(p.y / 4) + 1; ui.textf(x - 26, y - 24, 3, hexC(U_PAPER), 2, f < 2 ? "STREET" : "FLOOR %d", f); if (f > 1) ui.textf(x - 26, y + 9, 2, hexC(U_PAPER, .8f), 2, "%d M", (int)p.y); }
        if (G.mode != FOOT) { const Veh& v = G.veh[G.cur]; ui.textf(44, 966, 7, hexC(U_PAPER), 0, "%d", (int)(len(v.vel) * 2.237f)); ui.text(44, 1040, "MPH", 2, hexC(U_PAPER, .8f)); if (G.hp < .98f) { ui.rect(110, 1046, 200, 8, hexC(U_INK, .55f)); ui.rect(110, 1046, 200 * G.hp, 8, hexC(G.hp < .35f ? U_RED : U_PAPER)); } }
        // the lean of whatever one stands on or flies next to
        const int b = C.nearBig(p, 60); if (b && p.y > 60) { const Bld& q = C.bld[b]; const vec3 o = C.off(b, tmin(p.y, q.H)); std::string n = q.name; ui.text(W / 2, 966, n.c_str(), 3, hexC(U_PAPER), 1); ui.textf(W / 2, 1002, 2, hexC(U_PAPER, .85f), 1, "LEANS %.1f M HERE, %.1f M AT THE TOP", len(o), len(C.off(b, q.H)));
            const float s = 90, x = W / 2; ui.rect(x - s, 1038, 2 * s, 3, hexC(U_PAPER, .5f)); ui.rect(x - 1.5f, 1032, 3, 15, hexC(U_PAPER, .5f)); ui.diamond(x + clampf(dot(o, cr) / tmax(.2f, q.amp * 1.5f * G.swayK), -1, 1) * s, 1039.5f, 8, hexC(U_AMBER)); }
        const bool roam = G.mode == FOOT && !G.room && G.inLift < 0; if (G.trip.state) cabin();
        else if (!G.hint.empty()) ui.text(W / 2, 906, G.hint.c_str(), 3, hexC(U_PAPER), 1); else if (G.cling && G.webUse < 12) ui.text(W / 2, 906, "W CLIMB   SPACE LEAP OFF   CTRL LET GO", 3, hexC(U_PAPER), 1); else if (roam && G.webUse < 4) ui.text(W / 2, 906, "HOLD LEFT MOUSE TO SWING   RIGHT MOUSE PULLS YOU THERE", 3, hexC(U_PAPER), 1);
        if (G.msgT > 0) ui.text(W / 2, 250, G.msg.c_str(), 4, hexC(U_AMBER, clampf(G.msgT, 0, 1)), 1);
        if (roam) { vec3 h; const bool can = C.ray(eye, dirFrom(ey, ep), 150, h) && len(h - eye) > 2.5f; ui.diamond(W / 2, 540, can ? 6.f : 4.f, hexC(U_INK, .7f)); ui.diamond(W / 2, 540, can ? 4.5f : 2.5f, hexC(can ? U_BLUE : U_PAPER)); } // blue: a thread would reach
        else if (G.mode == FOOT && !G.trip.state) ui.rect(W / 2 - 2, 538, 4, 4, hexC(U_PAPER, .8f));
        if (G.blink > 0) ui.rect(0, 0, W, 1080, hexC(0, clampf(G.blink * 1.4f, 0, 1)));
    }
    void cabin() { // picking a floor, and watching them go by
        const Game::Trip& q = G.trip; const float x = ui.W / 2, w = 740; ui.rect(x - w / 2, 300, w, q.state == 1 ? 420.f : 250.f, hexC(U_INK, .86f)); ui.rect(x - w / 2, 300, w, 5, hexC(U_BLUE)); char b[48];
        if (q.state > 1) { const int f = q.state == 2 ? q.from : G.passing(); const bool up = q.goal > q.from; ui.textf(x, 360, 14, hexC(U_PAPER), 1, "%d", f + 1); for (int k = 0; k < 2; k++) { const float s = k ? 1.f : -1.f, y = 415, h = up ? -22.f : 22.f; ui.tri(x + s * 230 - 20, y - h / 2, x + s * 230 + 20, y - h / 2, x + s * 230, y + h / 2, hexC(U_AMBER)); } if (q.goal > q.top) snprintf(b, sizeof b, "TO THE ROOF"); else snprintf(b, sizeof b, "TO FLOOR %d", q.goal + 1); ui.text(x, 505, b, 3, hexC(U_AMBER), 1); return; }
        ui.text(x, 326, q.pick > q.top ? "TOP OF THE BUILDING" : q.pick == 0 ? "LOBBY" : kindName(q.pick), 3, hexC(U_AMBER), 1); if (q.pick > q.top) ui.text(x, 380, "ROOF", 14, hexC(U_PAPER), 1); else ui.textf(x, 380, 14, hexC(U_PAPER), 1, "%d", q.pick + 1);
        const float y = 520, a = x - w / 2 + 40, l = w - 80, most = (float)tmax(1, q.top + (q.roof ? 1 : 0)); ui.rect(a, y, l, 6, hexC(U_PAPER, .3f)); ui.diamond(a + l * tmin(1.f, ((C.mass[q.m].y0 >> 4) + q.row) / most), y + 3, 8, hexC(U_PAPER, .7f)); ui.diamond(a + l * clampf(q.pick / most, 0, 1), y + 3, 12, hexC(U_BLUE)); ui.text(a, y + 20, "1", 2, hexC(U_PAPER, .8f)); ui.textf(a + l, y + 20, 2, hexC(U_PAPER, .8f), 2, q.roof ? "%d AND THE ROOF" : "%d", q.top + 1);
        ui.text(x, 598, "TYPE A NUMBER, OR W S AND A D", 3, hexC(U_PAPER), 1); ui.text(x, 650, "E GO   Q STAY HERE", 3, hexC(U_PAPER), 1);
    }
    int kindAt = -1; const char* kindWas = "";
    const char* kindName(int F) { static const char* const N[] = { "OPEN OFFICE", "OFFICES", "APARTMENTS", "LOBBY", "EMPTY FLOOR", "MACHINES", "SERVERS", "CANTEEN", "GARDEN", "SHOPS" }; const int id = F + G.trip.m * 4096; if (id != kindAt) { int m = 0, r = 0; kindAt = id; kindWas = G.findFloor(G.trip.m, F, m, r) ? N[City::roomKind(C.mass[m], r)] : ""; } return kindWas; }
    void map() {
        const float W = ui.W; ui.rect(0, 0, W, 1080, hexC(U_INK, .93f)); const float s = 980 / CITY_Z, ox = W / 2 - (AIR_X + AIR_W) * s / 2, oy = 50; auto X = [&](float x) { return ox + x * s; }; auto Y = [&](float z) { return oy + z * s; };
        ui.rect(X(0), Y(0), CITY_X * s, CITY_Z * s, hexC(0x2a3038)); for (int j = 0; j < GZ; j++) for (int i = 0; i < GX; i++) if (C.own[j][i] == -1) ui.rect(X(i * CELL + 9.f), Y(j * CELL + 9.f), 78 * s, 78 * s, hexC(C.layer[j][i] == G_PARK ? 0x4e6b3a : C.layer[j][i] == G_LAWN ? 0x3d4a38 : C.layer[j][i] == G_WORKS ? 0x443e3a : 0x3a414a));
        ui.rect(X(AIR_X), Y(AIR_Z0), AIR_W * s, (AIR_Z1 - AIR_Z0) * s, hexC(0x343b38)); for (int k = 0; k < 2; k++) ui.rect(X(AIR_X + 730 + 420 * k), Y(AIR_Z0), 60 * s, (AIR_Z1 - AIR_Z0) * s, hexC(0x7a828a)); ui.rect(X(AIR_X + 140), Y(JX * CELL - 420), 60 * s, 840 * s, hexC(0x8fb0b8));
        for (size_t i = 1; i < C.bld.size(); i++) { const Bld& b = C.bld[i]; if (b.size == 7) continue; const float q = clampf(b.H / 300, 0, 1); static const u32 K[7] = { 0, 0x8fb0b8, 0xe0a050, 0xff7a3c, 0x8a6a6a, 0x7490a0, 0x6a7a8a }; Col c = b.size ? hexC(K[b.size]) : Col{ .27f + .30f * q, .30f + .30f * q, .33f + .30f * q, 1 }; ui.rect(X(b.cx - b.hx), Y(b.cz - b.hz), b.hx * 2 * s, b.hz * 2 * s, c); }
        for (size_t k = C.route.size(); k-- > 0;) { const City::Route& w = C.route[k]; const float y = w.p[0].y; for (size_t i = 0; i + 1 < w.p.size(); i++) ui.line(X(clampf(w.p[i].x, 0, AIR_X + 200)), Y(clampf(w.p[i].z, 0, CITY_Z)), X(clampf(w.p[i + 1].x, 0, AIR_X + 200)), Y(clampf(w.p[i + 1].z, 0, CITY_Z)), w.lanes > 2 ? 8.f : 3.f, hexC(w.lanes > 2 ? 0xc9c4b4 : y > 70 ? 0xffc890 : y > 40 ? 0xa8b8c8 : 0x8a949e)); } // the higher the brighter
        for (const City::Strip& q : C.sky2) ui.rect(X(q.x - 40), Y(q.z0), 80 * s, (q.z1 - q.z0) * s, hexC(0xf4f0e4));
        if (C.sky2.size() == 2) ui.text(X(C.sky2[1].x) + 14, Y(C.sky2[1].z0) - 6, "SKYPORT", 2, hexC(0xf4f0e4));
        std::vector<const Bld*> named[2]; for (size_t i = 1; i < C.bld.size(); i++) { const Bld& b = C.bld[i]; if (b.size >= 2 && b.size <= 4) named[b.cx > HWY_X].push_back(&b); }
        for (int e = 0; e < 2; e++) { std::vector<const Bld*>& l = named[e]; std::sort(l.begin(), l.end(), [](const Bld* a, const Bld* b) { return a->cz < b->cz; }); float last = 30; const float x = e ? ox + (AIR_X + AIR_W) * s + 40 : ox - 40; const int m = (int)l.size(); for (int i = 0; i < m; i++) { const Bld& b = *l[i]; const float yy = tmin(tmax(Y(b.cz), last + 26), 1050 - 26.f * (m - 1 - i)); last = yy; ui.text(x, yy - 9, (b.name + (b.size == 4 ? "" : "  " + std::to_string(b.floors))).c_str(), 2, hexC(b.size == 3 ? U_AMBER : U_PAPER), e ? 0 : 2); ui.line(e ? x - 8 : x + 8, yy, X(b.cx), Y(b.cz), 1.5f, hexC(U_PAPER, .25f)); } }
        static const float ZN[4][2] = { { I0 * .5f, 1.2f }, { I0 + DGX + I0 * .5f, 1.2f }, { I0 + DGX * .5f, 1.2f }, { I0 + DGX * .5f, GZ - 1.2f } }; for (int k = 0; k < 4; k++) ui.text(X(ZN[k][0] * CELL), Y(ZN[k][1] * CELL) - 9, Game::zoneName(k + 1), 2, hexC(U_PAPER, .9f), 1); ui.text(X(AIR_X + AIR_W / 2), Y(AIR_Z0) - 26, "AIRPORT", 2, hexC(U_PAPER, .9f), 1);
        for (const Lift& l : C.lift) if (l.stop[0] < 3) ui.diamond(X(l.x), Y(l.z), 7, hexC(U_INK)), ui.diamond(X(l.x), Y(l.z), 5, hexC(U_BLUE)); ui.text(X(0), 1046, "BLUE: GLASS LIFTS. EVERY BUILDING WITH A LIT DOOR HAS ELEVATORS INSIDE", 2, hexC(U_BLUE));
        auto dot_ = [&](vec3 p, u32 c) { ui.diamond(X(p.x), Y(p.z), 11, hexC(U_INK)); ui.diamond(X(p.x), Y(p.z), 8, hexC(c)); }; if (!G.have) for (const Job& j : G.offer) dot_(G.spotAt(j.a), U_AMBER); else dot_(G.spotAt(G.job.b), U_TEAL);
        const vec3 p = G.me(); const float a = G.mode == FOOT ? G.yaw : G.veh[G.cur].yaw, x = X(p.x), y = Y(p.z); auto P = [&](float q, float r, float& u, float& v) { u = x + sinf(a + q) * r; v = y - cosf(a + q) * r; }; float A[6]; P(0, 16, A[0], A[1]); P(2.5f, 13, A[2], A[3]); P(-2.5f, 13, A[4], A[5]); ui.tri(A[0], A[1], A[2], A[3], A[4], A[5], hexC(0xffffff)); ui.text(W / 2, 14, G.street(p).c_str(), 3, hexC(U_AMBER), 1);
    }

    // ---- menus
    struct Item { std::string name, value; int id; };
    enum { I_START, I_NEW, I_SHOP, I_SET, I_KEYS, I_QUIT, I_TITLE, I_BACK, I_SENS, I_VOL, I_SCALE, I_FOV, I_SWAY, I_CLOCK, I_SHADOW, I_LENS, I_FULL, I_OWN, I_OWN2, I_UP };
    std::vector<Item> items() const {
        std::vector<Item> m; auto add_ = [&](const char* n, int id, std::string v = "") { Item i = { n, v, id }; m.push_back(i); };
        if (page == PG_TITLE) add_("ENTER THE CITY", I_START), add_("BUILD ANOTHER CITY", I_NEW), add_("SETTINGS", I_SET), add_("CONTROLS", I_KEYS), add_("QUIT", I_QUIT);
        if (page == PG_PAUSE) add_("CARRY ON", I_START), add_("UPGRADES", I_SHOP), add_("SETTINGS", I_SET), add_("CONTROLS", I_KEYS), add_("BACK TO THE TITLE", I_TITLE);
        if (page == PG_SHOP) { for (int i = 0; i < 2; i++) add_(i ? "YOUR OWN HELICOPTER" : "YOUR OWN CAR", I_OWN + i, G.owns[i] ? (i ? "H BRINGS IT" : "C BRINGS IT") : "$" + std::to_string(Game::price(i))); for (int i = 0; i < 4; i++) add_(Game::upName(i), I_UP + i, G.up[i] >= 3 ? "BEST THERE IS" : "$" + std::to_string(G.upCost(i)) + "   " + std::to_string(G.up[i]) + "/3"); add_("BACK", I_BACK); }
        if (page == PG_SET) add_("MOUSE SPEED", I_SENS, std::to_string(set.sens)), add_("VOLUME", I_VOL, std::to_string(set.vol)), add_("PICTURE", I_SCALE, std::to_string(set.scale * 10) + "%"), add_("FIELD OF VIEW", I_FOV, std::to_string(set.fov)), add_("LENS", I_LENS, LENS_NAME[set.lens]), add_("SWAY", I_SWAY, SWAY_NAME[set.sway]), add_("TIME OF DAY", I_CLOCK, CLOCK_NAME[set.clock]), add_("SHADOWS", I_SHADOW, set.shadows ? "ON" : "OFF"), add_("FULL SCREEN", I_FULL, ""), add_("BACK", I_BACK);
        if (page == PG_KEYS) add_("BACK", I_BACK);
        return m;
    }
    float rowY(int i) const { return (page == PG_KEYS ? 930.f : page == PG_SET ? 400.f : 470.f) + i * 58.f; }
    int rowAt(float x, float y, int n) const { for (int i = 0; i < n; i++) if (x > 90 && x < 1100 && y > rowY(i) - 15 && y < rowY(i) + 43) return i; return -1; }
    void go(int p) { page = p; sel = 0; }
    void turn(int id, int d) {
        auto step = [&](int& v, int a, int b, int s = 1) { v = tmax(a, tmin(b, v + d * s)); };
        if (id == I_SENS) step(set.sens, 1, 15); if (id == I_VOL) step(set.vol, 0, 10); if (id == I_SCALE) step(set.scale, 4, 15); if (id == I_FOV) step(set.fov, 45, 90, 3); if (id == I_SWAY) set.sway = (set.sway + d + 4) % 4; if (id == I_CLOCK) set.clock = (set.clock + d + 6) % 6; if (id == I_LENS) set.lens = (set.lens + d + 3) % 3; if (id == I_SHADOW) set.shadows ^= 1; apply();
    }
    void menu() {
        const float W = ui.W; if (page != PG_TITLE) ui.rect(0, 0, W, 1080, hexC(U_INK, .62f)); else { const size_t n = ui.v->size(); ui.rect(0, 0, 1100, 1080, hexC(U_INK, .66f)); for (size_t i = n; i < ui.v->size(); i++) if ((*ui.v)[i].x > 1) (*ui.v)[i].a = 0; }
        const char* const T_[] = { "", "MEGALOBE", "PAUSED", "SETTINGS", "UPGRADES", "CONTROLS", "" }; ui.text(100, page == PG_KEYS ? 70.f : 190.f, T_[page], page == PG_TITLE ? 16.f : 12.f, hexC(U_PAPER));
        if (page == PG_TITLE) ui.textf(104, 400, 3, hexC(U_AMBER), 0, G.done ? "%d DELIVERIES   $%d   HIGHEST FLOOR %d" : "3604 BLOCKS AND 1310 FLOORS", G.done, G.money, (int)(G.highest / 4) + 1); if (page == PG_SHOP) ui.textf(104, 340, 4, hexC(U_AMBER), 0, "$%d", G.money); if (page == PG_PAUSE) ui.textf(104, 370, 3, hexC(U_AMBER), 0, "$%d   %d DELIVERIES   ROOFS CLIMBED %d OF %d", G.money, G.done, G.found(), G.roofs());
        if (page == PG_KEYS) { static const char* const K[][2] = { { "WASD", "WALK, DRIVE, FLY" }, { "MOUSE", "LOOK, TURN THE HELICOPTER" }, { "SHIFT", "RUN, FLY FASTER" }, { "SPACE", "JUMP, HANDBRAKE, CLIMB" }, { "SPACE IN THE AIR", "PARACHUTE, LEAP OFF A THREAD OR A WALL" }, { "LEFT MOUSE", "HOLD TO SWING, LET GO TO FLY ON" }, { "RIGHT MOUSE", "PULLS YOU TO WHERE YOU LOOK" }, { "W INTO A WALL", "JUMP AT IT AND CLIMB. CTRL LETS GO" }, { "CTRL", "DESCEND" }, { "E", "GET IN OR OUT, LIFTS, ELEVATORS, WINDOWS" }, { "0-9 IN AN ELEVATOR", "THE FLOOR. ALSO W S, A D AND THE WHEEL" }, { "Q", "LIFT DOWN" }, { "C", "HAVE YOUR CAR BROUGHT, ONCE YOU OWN ONE" }, { "H", "HAVE YOUR HELICOPTER BROUGHT, LIKEWISE" }, { "V", "CHANGE THE VIEW" }, { "M", "MAP" }, { "G", "DROP THE JOB" }, { "F11", "FULL SCREEN" } }; float y = 215; for (auto& k : K) ui.text(104, y, k[0], 3, hexC(U_AMBER)), ui.text(520, y, k[1], 3, hexC(U_PAPER)), y += 38; }
        const std::vector<Item> m = items(); for (int i = 0; i < (int)m.size(); i++) { const bool on = i == sel; const float y = rowY(i); if (on) ui.rect(100, y - 13, 6, 54, hexC(U_AMBER)); ui.text(124, y, m[i].name.c_str(), 3, hexC(on ? U_AMBER : U_PAPER)); if (!m[i].value.empty()) ui.text(620, y, ((on && page == PG_SET ? "< " : "") + m[i].value + (on && page == PG_SET ? " >" : "")).c_str(), 3, hexC(on ? U_AMBER : U_PAPER)); }
    }

    void frame(FrameDesc& f, int W, int H, float dt, float t, bool noUi = false) {
        camera(dt, t); render(f, W, H, t, noUi);
    }
    void render(FrameDesc& f, int W, int H, float t, bool noUi) { // from eye, ey, ep, er
        cf = dirFrom(ey, ep); cr = norm(cross(cf, UP)); if (fabsf(ep) > 1.56f) cr = cross(dirFrom(ey, 0), UP); cu = cross(cr, cf); if (er) { const vec3 a = cr * cosf(er) + cu * sinf(er); cu = cu * cosf(er) - cr * sinf(er); cr = a; }
        f.cam = eye; f.r = cr; f.u = cu; f.f = cf; f.fov = clampf(set.fov + lensDeg + rushV, 10, 110) * PI / 180; f.shadows = set.shadows != 0; cty = tanf(f.fov / 2); ctx = cty * W / H; f.cut = cut || len(eye - lastEye) > 60; cut = false; lastEye = eye;
        air(f.u_, t); f.draw.clear(); out = &f.draw; things(t); f.bld.resize(C.bld.size()); for (size_t i = 0; i < C.bld.size(); i++) { const City::Sway& s = C.now[i]; BldU b = { { tmax(1.f, C.bld[i].H), 0, 0, 0 }, { s.ax, s.az, s.bx, s.bz } }; f.bld[i] = b; }
        ui.begin(f.ui, W, H); if (noUi) return; if (page == PG_PLAY) hud(); else if (page == PG_MAP) map(); else menu();
    }
    void wait(FrameDesc& f, int W, int H) { ui.begin(f.ui, W, H); ui.rect(0, 0, ui.W, 1080, hexC(U_INK)); ui.text(ui.W / 2, 500, "BUILDING THE CITY", 6, hexC(U_PAPER), 1); }
};
