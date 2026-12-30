// sky.h - everything that flies or runs by itself and takes passengers: lanes of air taxis, the planes of the airport, the liners of the
// skyport, the train, the blimp, and air taxis that go where one tells them. All of it is only sums: where something is follows from the time.
#pragma once
#include "traffic.h"

struct Pose { vec3 p; float yaw, pitch; };
struct Line { vec3 a, b; float v; };
enum RideKind { R_TAXI, R_PLANE, R_LINER, R_TRAIN, R_BLIMP, R_OWN };
struct RideId { int kind = -1, i = 0, k = 0, c = 0; double start = 0; bool operator==(const RideId& o) const { return kind == o.kind && i == o.i && k == o.k && c == o.c && fabs(start - o.start) < .1; } };
struct Look3 { int mesh; u32 tint; float R; }; // R: how large it is, for getting on and off

struct Sky {
    const City& C;
    std::vector<Line> taxis; std::vector<Pose> fly[5]; float jetLag = 0, blimpR = 1; // what planes (0 lands, 1 takes off, 4 goes sightseeing) and liners (2, 3: one for each runway of the skyport) do, two times a second
    std::vector<Pose> own; // wherever the hired one goes
    struct Stop { vec3 p; float yaw; std::string name; }; std::vector<Stop> stops; // where air taxis wait
    Sky(const City& c) : C(c) {}

    bool clear(vec3 a, vec3 b, float R, float step) const { // room for something R wide all the way?
        const vec3 d = b - a; const float L = len(d); const vec3 f = d * (1 / tmax(L, .01f)), s = fabsf(f.y) > .9f ? V(1, 0, 0) : norm(cross(f, UP));
        for (float q = 0; q <= L; q += step) for (int k = -1; k <= 1; k++) if (C.solidAt(a + f * q + s * (k * R)) || C.solidAt(a + f * q + s * (k * R) + V(0, R * .4f, 0))) return false;
        return true;
    }
    static void trip(std::vector<Pose>& o, const std::vector<vec3>& p, const std::vector<float>& v) { // through the points p, with speed v[i] at p[i]. A place for every half second
        o.clear(); Path w; w.set(p, false); float s = 0; size_t k = 0;
        for (int n = 0; n < 4000 && s < w.L; n++) { while (k + 2 < p.size() && s > w.at[k + 1]) k++; const float u = clampf((s - w.at[k]) / tmax(.1f, w.at[k + 1] - w.at[k]), 0, 1); Pose q; w.place(s, 0, q.p, q.yaw, q.pitch); o.push_back(q); s += tmax(2.0f, sqrtf(lerpf(v[k] * v[k], v[k + 1] * v[k + 1], u))) * .5f; }
    }
    static Pose at(const std::vector<Pose>& f, float t) { const float q = t * 2; const size_t i = tmin(f.size() - 2, (size_t)tmax(0.f, q)); const float u = clampf(q - i, 0, 1); Pose a = f[i], b = f[i + 1]; a.p = mix(a.p, b.p, u); a.yaw += wrapAngle(b.yaw - a.yaw) * u; a.pitch = lerpf(a.pitch, b.pitch, u); return a; }

    // ---- where one of them is
    static int lane(const Line& l) { return (int)(len(l.b - l.a) / 260); }
    // Downtown without an end: a lane above every border between tiles, where nothing large stands. i: which border, times two, plus one for those that
    // run east; k: which taxi, counted from the middle of the world. So a taxi stays the same one, whatever piece of the city is there
    static const int GAP = 224;
    struct Lane { double at, w; float across, y; int dir; };
    Lane laneOf(int i, double T) const { const int axis = i & 1, m = (i - axis) / 2; const u32 h = hs3(m, axis, 402); Lane l; l.dir = h & 4 ? 1 : -1; l.at = l.dir * T * 34; l.w = axis ? C.wx() : C.wz(); l.across = (float)((m - (axis ? C.tj : C.ti)) * TILE * CELL); l.y = 330.f + 30 * axis + 60 * (h & 3); return l; }
    bool pose(const RideId& d, double T, Pose& o) const {
        if (C.endless) {
            if (d.kind == R_OWN && !d.i) { const double a = T - d.start; if (own.size() < 2 || a * 2 >= (double)own.size() - 1) return false; o = at(own, (float)a); return true; }
            if (d.kind != R_TAXI) return false; const Lane l = laneOf(d.i, T); const float u = (float)(d.k * (double)GAP + l.at + 90 * hf(d.k, d.i, 3) - l.w); if (d.i & 1) o.p = V(u, l.y, l.across), o.yaw = l.dir * PI / 2; else o.p = V(l.across, l.y, u), o.yaw = l.dir > 0 ? PI : 0; o.pitch = -.06f; return true;
        }
        if (d.kind == R_TAXI) { const Line& l = taxis[d.i]; const int n = lane(l); if (n < 1) return false; const float q = (float)fmod(T * l.v + 260. * d.k + 90 * hf(d.k, d.i, 3), n * 260.); o.p = mix(l.a, l.b, q / len(l.b - l.a)); o.yaw = yawOf(l.b - l.a); o.pitch = -.06f; return true; }
        if (d.kind == R_PLANE || d.kind == R_OWN) { const std::vector<Pose>& f = d.kind == R_OWN ? (d.i ? fly[4] : own) : fly[d.i]; const double a = T - d.start; if (f.size() < 2 || a * 2 >= (double)f.size() - 1) return false; o = at(f, (float)a); return true; }
        if (d.kind == R_LINER) { const std::vector<Pose>& f = fly[2 + d.k]; if (f.size() < 3) return false; o = at(f, (float)fmod(T + (2 + d.k) * 70, f.size() * .5)); return true; }
        if (d.kind == R_TRAIN) { const float u = (float)fmod(T / 38 + d.k * 2 + d.i * .5, RAILS + 2.), n = floorf(u), x = 440 - 576 + 576 * (n + smooth(0, .70f, u - n)), s = d.i ? -1.f : 1.f, X = d.i ? 880 + 576 * (RAILS - 1) - x : x; if (!RAILS) return false; o.p = V(X + (d.c - 3.5f) * 17.9f, 62, JX * CELL + s * 2.6f); o.yaw = yawOf(V(s, 0, 0)); o.pitch = 0; return o.p.x > 197 && o.p.x < (GX - 2) * CELL - 5; }
        if (d.kind == R_BLIMP) { const float a = (float)fmod(T * .012, 2. * PI); o.p = V(HWY_X + cosf(a) * 1010 * blimpR, 980 + 14 * sinf((float)fmod(T * .1, 2. * PI)), JX * CELL - 404 + sinf(a) * 1500 * blimpR); o.yaw = yawOf(V(-sinf(a) * 1010, 0, cosf(a) * 1500)); o.pitch = 0; return true; }
        return false;
    }
    static Look3 look(const RideId& d) {
        static const u32 K[3] = { 0xb03a24, 0x2a5a8a, 0x1f6a78 };
        if (d.kind == R_TAXI) { if (d.k % 5 == 4) return { M_FLYCAR, carTint(M_SUPER, hs3(d.i, d.k, 9)), 5 }; return { M_AIRTAXI, d.k % 3 ? 0xf0b020u : d.k % 2 ? 0xe4e2dau : 0x2a5a8au, 6 }; }
        if (d.kind == R_PLANE) return { P_JET, K[(int)(fabs(d.start) / 150 + d.i) % 3], 20 };
        if (d.kind == R_LINER) return { M_LINER, d.k ? 0xd07a20u : 0x2a5a8au, 18 };
        if (d.kind == R_TRAIN) return { M_TRAIN, 0xffffff, 9 };
        if (d.kind == R_BLIMP) return { M_BLIMP, 0xffffff, 26 };
        return d.i ? Look3{ P_JET, 0xd07a20, 20 } : Look3{ M_AIRTAXI, 0xf0b020, 6 };
    }
    static const char* name(const RideId& d) { static const char* const N[] = { "AIR TAXI", "PLANE", "SKYLINER", "TRAIN", "BLIMP", "AIR TAXI" }; return d.kind == R_OWN && d.i ? "PLANE" : d.kind == R_TAXI && d.k % 5 == 4 ? "FLYING CAR" : N[d.kind]; }
    template <class F> void each(double T, F f) const { // all that is under way right now, except hired ones
        Pose q; RideId d; if (C.endless) { d.kind = R_TAXI; for (int axis = 0; axis < 2; axis++) for (int m = 0; m <= SPAN; m++) { d.i = (m + (axis ? C.tj : C.ti)) * 2 + axis; const Lane l = laneOf(d.i, T); const int a = (int)floor((l.w - l.at - 90) / GAP), b = (int)ceil((l.w + CITY_X - l.at) / GAP); for (d.k = a; d.k <= b; d.k++) if (pose(d, T, q)) f(d, q); } return; }
        for (d.kind = R_TAXI, d.i = 0; d.i < (int)taxis.size(); d.i++) { const int n = lane(taxis[d.i]); for (d.k = 0; d.k < n; d.k++) if (pose(d, T, q)) f(d, q); }
        d = RideId(); d.kind = R_PLANE; for (d.i = 0; d.i < 2; d.i++) { const double lag = d.i ? jetLag : 0, w = floor((T + lag) / 150); for (int n = 0; n < 6; n++) { d.start = (w - n) * 150 - lag; if (pose(d, T, q)) f(d, q); } }
        d = RideId(); d.kind = R_LINER; for (d.k = 0; d.k < 2; d.k++) if (pose(d, T, q)) f(d, q);
        d = RideId(); d.kind = R_TRAIN; for (d.i = 0; d.i < 2; d.i++) for (d.k = 0; d.k < (RAILS + 2) / 2; d.k++) for (d.c = 0; d.c < 8; d.c++) if (pose(d, T, q)) f(d, q);
        d = RideId(); d.kind = R_BLIMP; if (pose(d, T, q)) f(d, q);
    }
    float linerWait(int k, double T, bool& here) const { // seconds until it leaves (here), or until it comes
        const std::vector<Pose>& f = fly[2 + k]; if (f.size() < 3) return -1; const float all = f.size() * .5f, a = (float)fmod(T + (2 + k) * 70, all); here = a > 62 && a < 97; return here ? 97 - a : a <= 62 ? 62 - a : all - a + 62;
    }

    // ---- laid out once for every city
    void none() { taxis.clear(); stops.clear(); own.clear(); for (auto& f : fly) f.clear(); }
    void plan(u32& r) {
        taxis.clear();
        for (int n = 0; n < 900 && taxis.size() < 18; n++) { const bool az = rnd01(r) < .6f; const float c = (3 + floorf(rnd01(r) * ((az ? GX : GZ) - 6))) * CELL, y = 105 + 620 * rnd01(r) * rnd01(r); Line l = { az ? V(c, y, -400) : V(-400, y, c), az ? V(c, y, CITY_Z + 400) : V(CITY_X + 200, y, c), 34 + 12 * rnd01(r) }; bool ok = clear(l.a, l.b, 26, 9); for (const Line& o : taxis) ok &= fabsf(o.a.y - y) > 14; if (ok) { if (rnd01(r) < .5f) std::swap(l.a, l.b); taxis.push_back(l); } }
        for (int n = 0; n < 400 && taxis.size() < 8; n++) { const bool az = n & 1; const float c = (3 + floorf(rnd01(r) * ((az ? GX : GZ) - 6))) * CELL, y = 700 + 12.f * n; Line l = { az ? V(c, y, -400) : V(-400, y, c), az ? V(c, y, CITY_Z + 400) : V(CITY_X + 200, y, c), 40 }; bool ok = clear(l.a, l.b, 26, 9); for (const Line& o : taxis) ok &= fabsf(o.a.y - y) > 14; if (ok) taxis.push_back(l); } // a city this full of towers: over most of them
        C.lap("taxis"); blimpR = 1; for (float k : { 1.f, .9f, 1.1f, .8f, 1.2f, 1.35f, .7f, 1.5f, 1.7f, 2.f, 2.4f, 2.8f, 3.3f }) { bool ok = true; for (int q = 0; q < 180 && ok; q++) ok = !C.solidAt(V(HWY_X + cosf(q * .0349f) * 1010 * k, 980, JX * CELL - 404 + sinf(q * .0349f) * 1500 * k)); if (ok) { blimpR = k; break; } }
        const float X = AIR_X, r0 = X + 760, r1 = X + 1180, g = .25f, tx = X + 555, h0 = AIR_Z0 + 235, h1 = AIR_Z0 + 535, c1 = AIR_Z0 + 900; // a landing on the far runway, and a start from the near one
        trip(fly[0], { V(r1, 520, AIR_Z1 + 9000), V(r1, g + 12, AIR_Z1 - 50), V(r1, g, AIR_Z1 - 450), V(r1, g, c1 + 300), V(r1, g, c1), V(tx, g, c1), V(tx, g, h1), V(X + 440, g, h1) }, { 110, 78, 70, 16, 10, 11, 9, 5 });
        trip(fly[1], { V(X + 440, g, h0), V(tx, g, h0), V(tx, g, AIR_Z1 - 30), V(r0, g, AIR_Z1 - 30), V(r0, g, AIR_Z1 - 160), V(r0, g, AIR_Z0 + 1500), V(r0, 60, AIR_Z0 + 1050), V(r0, 1500, AIR_Z0 - 8000) }, { 4, 8, 13, 9, 6, 84, 92, 150 });
        float far_ = -1; for (float lag = 0; lag < 150; lag += 5) { float near_ = 1e9f; for (float u = 0; u < 150; u += 1) for (float a = u; a * 2 < fly[0].size() - 1; a += 150) for (float b = u + lag; b * 2 < fly[1].size() - 1; b += 150) near_ = tmin(near_, len(at(fly[0], a).p - at(fly[1], b).p)); if (near_ > far_) far_ = near_, jetLag = lag; } LOG("airport: jets stay %.0f m apart", far_); C.lap("airport");
        for (int k = 0; k < 2; k++) { // in from one side, down, and out again on whichever side is free
            fly[2 + k].clear(); if (k >= (int)C.sky2.size()) continue; const City::Strip& q = C.sky2[k]; const vec3 pad = V(q.x - 18, C.skyY, floorf((q.z0 + q.z1) / 2) - 40), up_ = pad + V(0, 46, 0); std::vector<vec3> way;
            for (int n = 0; n < 48 && way.size() < 2; n++) { const float a = (n & 1 ? PI : 0) + ((n >> 1) & 1 ? -1 : 1) * (n >> 2) * .11f; const vec3 e = up_ + V(sinf(a) * 4200, 420, cosf(a) * 4200); if (clear(up_, e, 30, 11)) way.push_back(e); }
            if (way.empty()) { LOG("skyport: no way in to runway %d", k); continue; } const vec3 in_ = way[0], out_ = way.back(); const float y0 = yawOf(flat(up_ - in_)), y1 = yawOf(flat(out_ - up_)); std::vector<Pose>& f = fly[2 + k];
            auto put = [&](vec3 p, float yaw, float pitch) { Pose o = { p, yaw, pitch }; f.push_back(o); };
            for (int n = 0; n < 100; n++) { const float u = 1 - n / 100.f; put(up_ + (in_ - up_) * (u * u), y0, .10f * (1 - u)); } for (int n = 0; n < 24; n++) put(mix(up_, pad, smooth(0, 1, n / 24.f)), y0, 0); for (int n = 0; n < 70; n++) put(pad, y0, 0); for (int n = 0; n < 24; n++) put(mix(pad, up_, smooth(0, 1, n / 24.f)), y0 + wrapAngle(y1 - y0) * smooth(.3f, 1, n / 24.f), 0); for (int n = 0; n <= 100; n++) { const float u = n / 100.f; put(up_ + (out_ - up_) * (u * u), y1, -.08f * (1 - u)); }
        }
        C.lap("liners"); tour(); C.lap("tour"); halts(); C.lap("stops");
    }

    // ---- once around the tallest one and back
    vec3 mid = { 0, 0, 0 }; float ringR = 0, ringY = 0;
    void tour() {
        mid = V(HWY_X, 0, (C.strad0 + 2.5f) * CELL);
        for (float y : { 1700.f, 2100.f, 2500.f, 1400.f, 3000.f, 3500.f, 4000.f }) for (float R = 420; R < 1500; R += 60) { bool ok = true; for (int k = 0; k < 160 && ok; k++) { const float a = k * PI / 80; for (int e = -1; e <= 1 && ok; e++) ok = !C.solidAt(mid + V(sinf(a) * (R + e * 45), y, cosf(a) * (R + e * 45))) && !C.solidAt(mid + V(sinf(a) * (R + e * 45), y - 60, cosf(a) * (R + e * 45))); } if (ok) { ringR = R; ringY = y; if (lay()) return; } }
        ringR = 700; ringY = 5700; for (const Bld& b : C.bld) ringY = tmax(ringY, b.H + 460); if (ringY > 9000) { fly[4].clear(); LOG("sightseeing: none, the towers are too high for that plane"); return; } lay(); // above all of it
    }
    bool lay() {
        const float X = AIR_X, r0 = X + 760, r1 = X + 1180, g = .25f, Z = JX * CELL; std::vector<vec3> k; k.push_back(V(r0, 60, AIR_Z0 + 60)); k.push_back(V(r0, 420, AIR_Z0 - 1500)); k.push_back(V(r0 - 700, ringY * .45f, AIR_Z0 - 3000)); k.push_back(V(r0 - 2200, ringY * .75f, AIR_Z0 - 3500)); // out over the country, up, and in from the north
        const float R = ringR; k.push_back(V(mid.x + R + 900, ringY, tmin(AIR_Z0 - 2300, mid.z - R - 900))); for (int q = -1; q < 16; q++) { const float a = -q * PI / 8; k.push_back(V(mid.x + sinf(a) * R, ringY, mid.z - cosf(a) * R)); } // to the left, all around it
        for (int q = 16; q < 25; q++) { const float a = -q * PI / 8; k.push_back(V(mid.x + sinf(a) * R, ringY, mid.z - cosf(a) * R)); }
        k.push_back(V(mid.x + 1500, ringY * .8f, mid.z + R + 700)); k.push_back(V(r1 - 1500, ringY * .5f, AIR_Z1 + 4600)); k.push_back(V(r1 - 250, ringY * .32f, AIR_Z1 + 4900)); k.push_back(V(r1, 250, AIR_Z1 + 2700)); k.push_back(V(r1, 90, AIR_Z1 + 900)); k.push_back(V(r1, g + 10, AIR_Z1 - 60));
        std::vector<vec3> p = { V(X + 490, g, Z), V(r0, g, Z), V(r0, g, AIR_Z0 + 560) }; std::vector<float> v = { 4, 8, 84 };
        for (size_t i = 0; i + 1 < k.size(); i++) { const vec3 a = k[i ? i - 1 : 0], b = k[i], c = k[i + 1], d = k[tmin(k.size() - 1, i + 2)]; const float la = powf(len(b - a) + 1, .5f), lb = powf(len(c - b) + 1, .5f), lc = powf(len(d - c) + 1, .5f); const int m = tmax(2, (int)(len(c - b) / 60)); for (int q = 0; q < m; q++) { // a centripetal spline: no loops where the points are close together
                const float t0 = 0, t1 = t0 + la, t2 = t1 + lb, t3 = t2 + lc, t = lerpf(t1, t2, q / (float)m); const vec3 A1 = a * ((t1 - t) / (t1 - t0)) + b * ((t - t0) / (t1 - t0)), A2 = b * ((t2 - t) / (t2 - t1)) + c * ((t - t1) / (t2 - t1)), A3 = c * ((t3 - t) / (t3 - t2)) + d * ((t - t2) / (t3 - t2)), B1 = A1 * ((t2 - t) / (t2 - t0)) + A2 * ((t - t0) / (t2 - t0)), B2 = A2 * ((t3 - t) / (t3 - t1)) + A3 * ((t - t1) / (t3 - t1)); p.push_back(B1 * ((t2 - t) / (t2 - t1)) + B2 * ((t - t1) / (t2 - t1))); v.push_back(i < 1 ? 105.f : i + 3 >= k.size() ? 95.f : 135.f); } }
        for (vec3 q : { V(r1, g + 10, AIR_Z1 - 60), V(r1, g, AIR_Z1 - 380), V(r1, g, Z + 160), V(r1, g, Z), V(X + 800, g, Z), V(X + 640, g, Z), V(X + 490, g, Z) }) p.push_back(q); for (float q : { 78.f, 70.f, 14.f, 9.f, 14.f, 12.f, 3.f }) v.push_back(q);
        trip(fly[4], p, v); std::vector<Pose> f = fly[4]; for (int i = 2; i + 2 < (int)f.size(); i++) if (f[i].p.y > 30) { float y = 0, h = 0; for (int e = -2; e <= 2; e++) y += wrapAngle(fly[4][i + e].yaw - f[i].yaw) * .2f, h += fly[4][i + e].pitch * .2f; f[i].yaw += y; f[i].pitch = h; } fly[4] = f;
        int bad = 0; for (const Pose& q : fly[4]) if (q.p.y > 12) for (float s : { -20.f, 0.f, 20.f }) bad += C.solidAt(q.p + cross(dirFrom(q.yaw, 0), UP) * s) != 0; if (bad) { fly[4].clear(); return false; } LOG("sightseeing: %.0f s, around the tallest one %.0f m away and %.0f m up", fly[4].size() * .5f, ringR, ringY); return true;
    }
    float tourLag(double T) const { // how long to wait at the gate so that nobody is in the way
        float best = -1, at_ = 0; for (float w = 6; w < 48; w += 3) { float near_ = 1e9f; for (float a = 0; a * 2 < fly[4].size() - 1; a += 1) { const Pose q = at(fly[4], a); if (q.p.x < AIR_X) continue; for (int i = 0; i < 2; i++) { const double lag = i ? jetLag : 0, S = T + w + a + lag; for (float b = (float)fmod(S, 150.); b * 2 < fly[i].size() - 1; b += 150) near_ = tmin(near_, len(at(fly[i], b).p - q.p)); } } near_ = tmin(near_, 160.f) - w * .5f; if (near_ > best) best = near_, at_ = w; } return at_;
    }

    // ---- air taxis for hire: a dozen stops, and a way through the towers from any to any other
    static const int U = 48; int NX = 0, NZ = 0;
    std::vector<float> high; // how high things are near every 48 m
    static std::string upper(std::string s) { for (char& c : s) if (c >= 'a' && c <= 'z') c -= 32; return s; }
    void halts() {
        NX = (GX * CELL + 1560) / 48 + 1; NZ = GZ * CELL / 48 + 1; high.assign((size_t)NX * NZ, 0); spread(NZ, [&](int z) { for (int x = 0; x < NX; x++) { float m = 0; for (int b = tmax(0, z * 6 - 5); b < tmin((int)City::HZ, z * 6 + 6); b++) for (int a = tmax(0, x * 6 - 5); a < tmin((int)City::HX, x * 6 + 6); a++) m = tmax(m, C.top[b * City::HX + a]); high[z * NX + x] = m; } }); // a point of this grid is at x * 48
        stops.clear(); auto add = [&](vec3 p, float yaw, const std::string& n) { Stop s = { p, yaw, n }; stops.push_back(s); };
        vec3 found[12]; float how[12]; spread(12, [&](int g) { const int gz = g / 3, gx = g % 3; // near the middles of twelve fields, wherever there is an open lot, park or square under a free sky
            const vec3 m = V((gx + .5f) * CITY_X / 3, 0, (gz + .5f) * CITY_Z / 4); float bd = 1e9f; vec3 best = V(0, 0, 0);
            for (int j = 1; j < GZ - 1; j++) for (int i = 1; i < GX - 1; i++) { const int l = C.layer[j][i]; if (l != G_PARK && l != G_PLAZA && l != G_LOT && l != G_LAWN) continue; const float d = len(V((i + .5f) * CELL, 0, (j + .5f) * CELL) - m); if (d > bd || d > 900) continue;
                for (float u : { 22.f, 74.f, 48.f }) for (float w : { 14.f, 82.f, 48.f }) { const vec3 p = V(i * CELL + u, .25f, j * CELL + w); if (d >= bd || !room(p, i, j)) continue; bd = d; best = p; } }
            found[g] = best; how[g] = bd; });
        for (int g = 0; g < 12; g++) if (how[g] < 1e8f) add(found[g], 0, street_(found[g]));
        for (size_t k = 0; k < C.sky2.size(); k++) { const City::Strip& s = C.sky2[k]; add(V(s.x + 30, C.skyY, floorf((s.z0 + s.z1) / 2) - 130), PI, k ? "SKYPORT, EAST RUNWAY" : "SKYPORT, WEST RUNWAY"); } add(V(AIR_X + 270, .25f, JX * CELL + 560), PI / 2, "AIRPORT");
    }
    bool room(vec3 p, int i, int j) const {
        if (fabsf(C.floorAt(p.x, p.z, 2, 4) - .25f) > .3f) return false; for (int a = -4; a <= 4; a += 2) for (int b = -4; b <= 4; b += 2) for (float y : { .6f, 2.f }) if (C.solidAt(p + V((float)a, y, (float)b))) return false;
        for (int k = 0; k < 5; k++) { const vec3 q = p + V(k & 1 ? 8.f : -8.f, 3, k & 2 ? 8.f : -8.f); if (!C.clearAbove(k == 4 ? p + V(0, 3, 0) : q, 1300)) return false; } for (const Prop& q : C.prop[j][i]) if (fabsf(q.x - p.x) < 7 && fabsf(q.z - p.z) < 7) return false; return true;
    }
    static std::string street_(vec3 p); // see game.h
    bool wall(int x, int z, float y, vec3 a, vec3 b) const { if (x < 0 || z < 0 || x >= NX || z >= NZ) return true; const float X = (float)x * U, Z = (float)z * U; if ((fabsf(X - a.x) < 40 && fabsf(Z - a.z) < 40) || (fabsf(X - b.x) < 40 && fabsf(Z - b.z) < 40)) return false; return high[z * NX + x] > y - 28; }
    bool line(vec3 a, vec3 b, float y, vec3 A, vec3 B) const { const float L = len(b - a); for (float s = 0; s <= L; s += 16) { const vec3 p = mix(a, b, L > 0 ? s / L : 0); if (wall(ifloor(p.x / U + .5f), ifloor(p.z / U + .5f), y, A, B)) return false; } return true; }
    bool route(vec3 a, vec3 b) { // fills own. Straight up, between the towers, straight down
        const float low = !C.sky2.empty() && tmax(a.y, b.y) > C.skyY - 202 ? C.skyY + 88 : 330.f;
        for (float y = low; y < low + 1300; y += 160) {
            const int ax = ifloor(a.x / U + .5f), az = ifloor(a.z / U + .5f), bx = ifloor(b.x / U + .5f), bz = ifloor(b.z / U + .5f), N = NX * NZ; std::vector<float> g(N, 1e9f); std::vector<int> from(N, -1); std::vector<std::pair<float, int>> q; const int s = az * NX + ax, e = bz * NX + bx; if (s == e) return false; g[s] = 0; q.push_back({ 0, s });
            while (!q.empty()) { std::pop_heap(q.begin(), q.end()); const std::pair<float, int> c = q.back(); q.pop_back(); const int i = c.second, x = i % NX, z = i / NX; if (i == e) break; for (int k = 0; k < 9; k++) { const int X = x + k % 3 - 1, Z = z + k / 3 - 1; if (k == 4 || wall(X, Z, y, a, b)) continue; if (wall(X, z, y, a, b) || wall(x, Z, y, a, b)) continue; const int o = Z * NX + X; const float d = g[i] + (X != x && Z != z ? 1.414f : 1.f); if (d >= g[o] - 1e-4f) continue; g[o] = d; from[o] = i; q.push_back({ -d - sqrtf((float)((X - bx) * (X - bx) + (Z - bz) * (Z - bz))), o }); std::push_heap(q.begin(), q.end()); } }
            if (from[e] < 0) continue; std::vector<vec3> w; w.push_back(V(b.x, y, b.z)); for (int i = from[e]; i != s && i >= 0; i = from[i]) w.push_back(V((float)(i % NX) * U, y, (float)(i / NX) * U)); w.push_back(V(a.x, y, a.z)); std::reverse(w.begin(), w.end());
            std::vector<vec3> t(1, w[0]); for (size_t i = 0; i + 1 < w.size();) { size_t j = w.size() - 1; while (j > i + 1 && !line(w[i], w[j], y, a, b)) j--; t.push_back(w[j]); i = j; }
            t.insert(t.begin(), a); t.push_back(b);
            for (int soft : { 7, 4, 2 }) { // corners get round because every place is the mean of those before and after
                std::vector<vec3> o; const float LEG[3] = { 24, 62, 24 }; for (int i = 0; i < 4; i++) o.push_back(a + V(0, i * .3f, 0)); for (size_t i = 0; i + 1 < t.size(); i++) { const float L = len(t[i + 1] - t[i]), v = LEG[i == 0 ? 0 : i + 2 == t.size() ? 2 : 1] * .5f; const int n = tmax(1, (int)ceilf(L / v)); for (int k = 0; k < n; k++) o.push_back(mix(t[i], t[i + 1], k / (float)n)); } for (int i = 0; i < 4; i++) o.push_back(b);
                const int n = (int)o.size(); own.assign(n, Pose()); for (int i = 0; i < n; i++) { const int m = tmin(soft, tmin(i, n - 1 - i)); vec3 c = V(0, 0, 0); float W = 0; for (int k = -m; k <= m; k++) { const float f = (float)(m + 1 - abs(k)); c += o[i + k] * f; W += f; } own[i].p = c * (1 / W); own[i].pitch = 0; }
                int first = -1; for (int i = 0; i < n; i++) { const vec3 d = flat(own[tmin(n - 1, i + 2)].p - own[tmax(0, i - 2)].p); if (len(d) > 6) { own[i].yaw = yawOf(d); own[i].pitch = -.10f * smooth(6, 60, len(d)); if (first < 0) first = i; } else own[i].yaw = i ? own[i - 1].yaw : 0; } for (int i = 0; i < first; i++) own[i].yaw = own[first].yaw;
                bool ok = true; for (int i = 6; i < n - 6 && ok; i++) for (int k = 0; k < 5 && ok; k++) ok = !C.solidAt(own[i].p + V(k == 4 ? 0 : k & 1 ? 5.f : -5.f, 1, k == 4 ? 0 : k & 2 ? 5.f : -5.f)) && !C.solidAt(mix(own[i].p, own[i + 1].p, .5f) + V(0, 1, 0)); if (ok) return true;
            }
        }
        own.clear(); return false;
    }
};
