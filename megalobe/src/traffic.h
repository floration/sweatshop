// traffic.h - who else is on the road. City cars go from crossing to crossing, keep to the right, wait at the lights and behind each
// other, buses stop, and everybody pulls over for a siren. The interstate and the roads up in the air are routes: lines with lanes, on
// which one drives from one end to the other and overtakes. People walk up and down their block; parked cars wait along the curbs.
#pragma once
#include "models.h"

static const int DX[4] = { 0, 1, 0, -1 }, DZ[4] = { -1, 0, 1, 0 }; // north, east, south, west
static u32 carColor(u32 h) {
    static const u32 C[] = { 0xe8e8e4, 0xe8e8e4, 0x20242a, 0x20242a, 0x8c9196, 0xa8adb0, 0x8a1c18, 0x1f3f78, 0x31503c, 0xc8a03a, 0x5a2f20, 0x3a6f86 };
    return C[h % 12];
}
static int carKind(u32 h) { h %= 100; return h < 42 ? M_SEDAN : h < 57 ? M_PICKUP : h < 70 ? M_VAN : h < 80 ? M_SPORT : h < 81 ? M_BIKE : h < 82 ? M_SUPER : h < 87 ? M_BUS : h < 97 ? M_TAXI : h < 99 ? M_POLICE : M_AMBULANCE; }
static u32 carTint(int mesh, u32 h) { static const u32 LOUD_[] = { 0xe8c818, 0xe05010, 0x18a048, 0xc81818, 0x1868d8, 0xf0f0ec }; return mesh == M_SUPER || mesh == M_BIKE ? LOUD_[h % 6] : mesh == M_TAXI ? 0xf0b020 : mesh == M_POLICE || mesh == M_AMBULANCE ? 0xf0f0ec : mesh == M_BUS && h % 3 ? 0x1f6a78 : carColor(h); }
static float halfLen(int mesh) { return mesh == M_TRUCK ? 8.f : mesh == M_BUS ? 5.8f : mesh == M_LIMO ? 3.9f : 2.4f; }
static u32 faded(u32 h) { static const u32 C[] = { 0x8a8478, 0x7a5a50, 0x5a6a72, 0x8a7a50, 0x6a6e62, 0x9a928a }; return C[h % 6]; }

struct RoadCar { int mesh; u32 tint; int i, j, d, nd; float s, v; vec3 pos; float yaw; bool brake, siren; float pull, wait; };
struct RouteCar { int mesh; u32 tint; float s, v, off, pref; vec3 pos; float yaw, pitch; bool brake; };
struct Parked { int mesh; u32 tint; vec3 pos; float yaw; };
struct Walker { vec3 pos; float yaw; int mesh; u32 tint; };

struct Path { // a line through points, with rounded corners
    std::vector<vec3> p; std::vector<float> at; float L = 0;
    void set(const std::vector<vec3>& q, bool back) { p = q; if (back) std::reverse(p.begin(), p.end()); at.assign(1, 0); L = 0; for (size_t i = 1; i < p.size(); i++) L += len(p[i] - p[i - 1]), at.push_back(L); }
    void place(float s, float off, vec3& pos, float& yaw, float& pitch) const { // off: how far to the right of it
        size_t k = 0; while (k + 2 < p.size() && s >= at[k + 1]) k++;
        const vec3 d = norm(p[k + 1] - p[k]), f = norm(flat(d)), r = cross(f, UP); const float R = 9;
        for (int e = 0; e < 2; e++) { // near the corner behind, or the one ahead
            const size_t c = k + e; if (c == 0 || c + 1 >= p.size() || fabsf(s - at[c]) > R) continue;
            const vec3 a = norm(flat(p[c] - p[c - 1])), b = norm(flat(p[c + 1] - p[c])); if (dot(a, b) > .5f) continue;
            const vec3 ra = cross(a, UP) * off, rb = cross(b, UP) * off, A = p[c] - a * R + ra, M = p[c] + ra + rb, B = p[c] + b * R + rb; const float u = clampf((s - at[c] + R) / (2 * R), 0, 1);
            pos = A * ((1 - u) * (1 - u)) + M * (2 * u * (1 - u)) + B * (u * u); yaw = yawOf((M - A) * (1 - u) + (B - M) * u); pitch = 0; return;
        }
        pos = p[k] + d * (s - at[k]) + r * off; yaw = yawOf(f); pitch = asinf(clampf(d.y, -1, 1));
    }
};
struct Stream { int route, lane; float off, top; Path path; std::vector<RouteCar> q; }; // cars in the order they drive in

struct Traffic {
    const City* C = 0;
    std::vector<RoadCar> car;
    std::vector<Stream> flow;
    Field<std::vector<Parked>> parked;
    static inline int WIN = 52; // in a city wider than 105 blocks cars drive only so far around whoever looks; those left behind go on in front
    static bool vast() { return GX > 2 * WIN + 1 || GZ > 2 * WIN + 1; }
    bool beyond(const RoadCar& c) const { return abs(c.i - ifloor(C->focus.x / CELL)) > WIN || abs(c.j - ifloor(C->focus.z / CELL)) > WIN; }
    void renew(RoadCar& c) { // somewhere else, not right in front of anybody
        const int fi = ifloor(C->focus.x / CELL), fj = ifloor(C->focus.z / CELL), a0 = tmax(0, fi - WIN), a1 = tmin(GX, fi + WIN), b0 = tmax(0, fj - WIN), b1 = tmin(GZ, fj + WIN); if (a1 <= a0 || b1 <= b0) return;
        for (int n = 0; n < 30; n++) { const int i = a0 + (int)(rnd01(r) * (a1 - a0 + .999f)), j = b0 + (int)(rnd01(r) * (b1 - b0 + .999f)), d = (int)(rnd01(r) * 3.999f); if ((n < 20 && abs(i - fi) < 12 && abs(j - fj) < 12) || !open(i, j, d)) continue; c.i = i; c.j = j; c.d = d; c.s = 8 + 78 * rnd01(r); c.pull = c.wait = 0; c.nd = turnAt(i + DX[d], j + DZ[d], d); return; }
    }
    std::vector<int> head, next;
    double t = 0;
    u32 r = 77;
    int honk = 0, changes = 0; // someone had to brake for the player; how many went into another lane so far

    bool open(int i, int j, int d) const {
        if (d == 0) return j > 0 && C->open(true, i, j - 1);
        if (d == 2) return j < GZ && C->open(true, i, j);
        if (d == 3) return i > 0 && C->open(false, i - 1, j);
        return i < GX && C->open(false, i, j);
    }
    int edge(int i, int j, int d) const { return (j * (GX + 1) + i) * 4 + d; }
    int turnAt(int i, int j, int d) { // where to go on from here
        int o[4], n = 0;
        for (int k : { d, (d + 1) & 3, (d + 3) & 3 }) if (open(i, j, k)) { o[n++] = k; }
        if (!n) return (d + 2) & 3;
        if (o[0] == d && rnd01(r) < .62f) return d;
        return o[tmin(n - 1, (int)(rnd01(r) * n))];
    }
    static vec3 rightOf(int d) { return cross(V((float)DX[d], 0, (float)DZ[d]), UP); }
    void placeCar(RoadCar& c) const {
        const float side = 1.9f + (c.siren ? -2.1f : 1.1f) * c.pull;
        const vec3 a = V((float)c.i * CELL, 0, (float)c.j * CELL), f = V((float)DX[c.d], 0, (float)DZ[c.d]), rt = rightOf(c.d) * side;
        if (c.s <= 90) { c.pos = a + f * c.s + rt; c.yaw = yawOf(f); return; }
        const vec3 e = a + f * CELL, g = V((float)DX[c.nd], 0, (float)DZ[c.nd]), rg = rightOf(c.nd) * side, A = e - f * 6 + rt, B = e + g * 6 + rg, M = c.nd == c.d ? (A + B) * .5f : c.nd == ((c.d + 2) & 3) ? e + f * 3 : e + rt + rg;
        const float u = clampf((c.s - 90) / 12, 0, 1);
        c.pos = A * ((1 - u) * (1 - u)) + M * (2 * u * (1 - u)) + B * (u * u);
        const vec3 v = (M - A) * (1 - u) + (B - M) * u;
        if (len(v) > .01f) c.yaw = yawOf(v);
    }
    int beat(int i, int j) const { return ((C->wi(i) * 7 + C->wj(j) * 5) % 36 + 36) % 36; }
    void shift(int di, int dj) { // the ground went so many blocks to the west and north under everybody (see Game::adopt)
        const vec3 d = V((float)di * CELL, 0, (float)dj * CELL); for (RoadCar& c : car) { c.i -= di; c.j -= dj; c.pos -= d; for (int n = 0; n < 40 && (c.i < 0 || c.j < 0 || c.i > GX || c.j > GZ || !open(c.i, c.j, c.d)); n++) renew(c); const int ti = c.i + DX[c.d], tj = c.j + DZ[c.d]; if (!open(ti, tj, c.nd)) c.nd = turnAt(ti, tj, c.d); }
        for (size_t i = 0; i < car.size();) if (car[i].i < 0 || car[i].j < 0 || car[i].i > GX || car[i].j > GZ || !open(car[i].i, car[i].j, car[i].d)) car[i] = car.back(), car.pop_back(); else i++;
    }
    bool green(int i, int j, int d) const { float p = (float)fmod(t + beat(i, j), 36); return d & 1 ? p > 18 && p < 32 : p < 14; }
    u32 lamp(int i, int j, int d) const { float p = (float)fmod(t + beat(i, j), 36); if (d & 1) p = fmodf(p + 18, 36); return p < 14 ? 0x20ff60 : p < 17 ? 0xffb020 : 0xff2818; }
    void start(const City& c, int n) {
        C = &c; r = 77 + c.seed * 31; car.clear(); flow.clear(); t = 0; changes = 0;
        const float busy = c.rc.cars / 100.f, longer = CITY_Z / 6528; n = tmin(30000, (int)(n * (tmin(GX, 2 * WIN + 1) * tmin(GZ, 2 * WIN + 1) / 3604.f) * busy)); CROWD = 34 * tmax(100, c.rc.people) / 100;
        head.assign((GX + 1) * (GZ + 1) * 4, -1);
        while ((int)car.size() < n) {
            RoadCar k; k.i = (int)(rnd01(r) * (GX + .999f)); k.j = (int)(rnd01(r) * (GZ + .999f)); k.d = (int)(rnd01(r) * 3.999f);
            if (!open(k.i, k.j, k.d)) continue;
            k.s = 8 + 78 * rnd01(r); k.v = 8; k.brake = k.siren = false; k.pull = k.wait = 0; u32 h = hs((u32)car.size() + 5); k.mesh = carKind(h); if (k.i > I0 + DGX && h % 3 == 0) k.mesh = M_VAN; k.tint = carTint(k.mesh, h >> 8);
            k.nd = turnAt(k.i + DX[k.d], k.j + DZ[k.d], k.d); placeCar(k); car.push_back(k);
        }
        for (size_t i = 0; i < c.route.size(); i++) for (int k = 0; k < c.route[i].lanes * 2; k++) {
            const City::Route& w = c.route[i]; Stream f; f.route = (int)i; f.lane = k / 2; f.off = w.first + 3.5f * f.lane; f.top = w.v * (1.1f - .09f * f.lane); f.path.set(w.p, k & 1);
            const int m = tmax(1, (int)(w.cars * tmin(4.f, busy * longer)) / (2 * w.lanes)); const float gap = f.path.L / m;
            for (int q = 0; q < m; q++) { const u32 h = hs3((u32)i * 64 + k, q, c.seed + 4); RouteCar o; o.mesh = (h >> 4) % 100 < (f.lane > 1 ? 24u : w.lanes > 2 ? 2u : 7u) ? M_TRUCK : carKind(h); if (o.mesh == M_POLICE && h % 7) o.mesh = M_SEDAN; o.tint = carTint(o.mesh, h >> 8); o.s = gap * (q + .55f * rnd01(r)); o.v = f.top * .8f; o.off = 0; o.pref = .88f + .26f * hf(h, 1, 2); o.brake = false; f.path.place(o.s, f.off, o.pos, o.yaw, o.pitch); f.q.push_back(o); }
            flow.push_back(f);
        }
        park(c);
    }
    void park(const City& c) { // those along the curb
        parked.make(GX, GZ); spread(GZ, [&](int j) { for (int i = 0; i < GX; i++) {
            auto& p = parked[j][i]; p.clear(); const int home = City::quarterOf(i, j); const u32 full = (home >= 0 ? (home < 3 ? 48 : 30) : c.zoneOf(i, j) == 0 ? 42 : c.zoneOf(i, j) == 1 ? 30 : 36) * (u32)c.rc.cars / 100;
            for (int k = 0; k < 2; k++) { // along the west and the north side of the block
                if (!c.open(k == 0, i, j)) continue;
                for (int s = 0; s < 2; s++) for (int q = 0; q < 10; q++) {
                    u32 h = hs3(c.wi(i) * 91 + c.wj(j) * 7919, k * 40 + s * 20 + q, c.seed); if (h % 100 > full) continue;
                    const float a = 17.6f + 6.5f * q, u = s ? 5.0f : -5.0f; Parked o; o.mesh = carKind(h >> 7); if (o.mesh == M_BUS || o.mesh == M_POLICE || o.mesh == M_AMBULANCE) o.mesh = M_SEDAN; o.tint = carTint(o.mesh, h >> 15); const u32 d = hs(h) % 100;
                    if (home >= 0 && home < 3) { if (o.mesh == M_SUPER || o.mesh == M_BIKE || o.mesh == M_SPORT) o.mesh = M_SEDAN; if (o.mesh != M_TAXI) o.tint = faded(h >> 15); if (d < 40) o.mesh = M_BEATER; } else if (home >= 3) { if (o.mesh == M_PICKUP || o.mesh == M_VAN || d < 30) o.mesh = M_SPORT, o.tint = carTint(d & 1 ? M_SUPER : M_SEDAN, h >> 15); if (d > 96) o.mesh = M_SUPER, o.tint = carTint(M_SUPER, h >> 15); }
                    if (k == 0) o.pos = V(i * CELL + u, 0, j * CELL + a), o.yaw = s ? 0 : PI; else o.pos = V(i * CELL + a, 0, j * CELL + u), o.yaw = s ? PI / 2 : -PI / 2;
                    p.push_back(o);
                }
            }
            if (c.layer[j][i] == G_LOT && c.own[j][i] != -2) for (int row = 0; row < 8; row++) for (int q = 0; q < 24; q++) { u32 h = hs3(c.wi(i) * 91 + c.wj(j) * 7919, 500 + row * 30 + q, c.seed); if (h % 100 > 55 * (u32)c.rc.cars / 100) continue; Parked o = { h % 5 ? M_SEDAN : M_PICKUP, carColor(h >> 15), V(i * CELL + 14.4f + 2.75f * q, .25f, j * CELL + 10 + 19.0f * (row / 2) + (row & 1 ? 16.2f : 2.9f)), row & 1 ? 0 : PI }; if (!c.solidAt(o.pos + V(0, 1, 0)) && !c.solidAt(o.pos + V(0, 1, 2)) && !c.solidAt(o.pos + V(0, 1, -2))) p.push_back(o); }
        } });
        for (const City::Drive& d : c.drive) { const int i = ifloor(d.p.x / CELL), j = ifloor(d.p.z / CELL); if (i < 0 || j < 0 || i >= GX || j >= GZ) continue; const u32 h = hs3((u32)(d.p.x * 4), (u32)(d.p.z * 4), c.seed); Parked o; o.pos = d.p; o.yaw = d.yaw; o.mesh = d.kind == 1 ? M_LIMO : d.kind == 2 ? M_BEATER : h % 9 == 0 ? M_SUPER : M_SPORT; o.tint = d.kind == 1 ? (h & 1 ? 0x15171b : 0xe8e6e0) : d.kind == 2 ? faded(h) : carTint(M_SUPER, h >> 8); parked[j][i].push_back(o); }
    }
    // the player is in the way at p (reach: how big), or not at all
    void tick(float dt, vec3 p, float reach, bool there) {
        t += dt; honk = 0; if (vast()) for (RoadCar& c : car) if (beyond(c)) renew(c);
        std::fill(head.begin(), head.end(), -1); next.assign(car.size(), -1);
        for (size_t i = 0; i < car.size(); i++) { int e = edge(car[i].i, car[i].j, car[i].d); next[i] = head[e]; head[e] = (int)i; }
        for (size_t i = 0; i < car.size(); i++) {
            RoadCar& c = car[i];
            const float half_ = halfLen(c.mesh); float gap = 200, want = c.mesh == M_BUS ? 11 : 11.5f + 4 * hf((u32)i, 6, 1), pull = 0;
            c.siren = (c.mesh == M_POLICE || c.mesh == M_AMBULANCE) && fmod(t + i % 97, 97) < 45; if (c.siren) want = 23;
            for (int k = head[edge(c.i, c.j, c.d)]; k >= 0; k = next[k]) {
                if (k == (int)i) continue; const RoadCar& o = car[k];
                if (o.siren && o.s < c.s && c.s - o.s < 50 && !c.siren) pull = 1, want = 3;
                if (o.s > c.s && !(c.siren && o.pull > .5f)) gap = tmin(gap, o.s - c.s - half_ - halfLen(o.mesh));
                if (c.siren && o.s > c.s - 6 && o.s - c.s < 45 && o.pull > .5f) pull = 1; // past them in the middle
            }
            const int ti = c.i + DX[c.d], tj = c.j + DZ[c.d];
            if (c.s > 60) for (int k = head[edge(ti, tj, c.nd)]; k >= 0; k = next[k]) if (k != (int)i) gap = tmin(gap, car[k].s + CELL - c.s - half_ - halfLen(car[k].mesh));
            if (!c.siren && c.s < 86 - half_ + 2.4f && !green(ti, tj, c.d)) gap = tmin(gap, 84 - half_ + 2.4f - c.s);
            if (c.s > 78 && c.nd != c.d) want = tmin(want, c.siren ? 10.f : 6.f);
            if (c.mesh == M_BUS && c.s > 40 && c.s < 50 && (c.i * 3 + c.j + c.d) % 3 == 0) { c.wait += dt; if (c.wait < 7) want = tmax(0.0f, (48 - c.s) * .8f), pull = 1; } else if (c.mesh == M_BUS && c.s > 60) c.wait = 0; // people get on
            if (there && fabsf(p.y - c.pos.y) < 3 && fabsf(p.x - c.pos.x) < 30 && fabsf(p.z - c.pos.z) < 30) { const vec3 d = p - c.pos, f = dirFrom(c.yaw, 0); const float a = dot(d, f), s = fabsf(dot(d, cross(f, UP))); if (a > 0 && a < 26 && s < 1.3f + reach) { float g = a - half_ - reach - 1; if (g < 4 && c.v > 1) honk++; gap = tmin(gap, g); } }
            const float safe = tmin(want, sqrtf(tmax(0.0f, gap - 1.2f) * 2 * 4.2f)); c.brake = safe < c.v - .3f; c.pull = toward(c.pull, pull, dt * .9f);
            c.v = safe > c.v ? tmin(safe, c.v + (c.siren ? 6.f : 3.2f) * dt) : tmax(safe, c.v - 9 * dt); c.s += c.v * dt;
            if (c.s >= 102) { c.i = ti; c.j = tj; c.d = c.nd; c.s -= CELL; c.nd = turnAt(c.i + DX[c.d], c.j + DZ[c.d], c.d); }
            placeCar(c);
        }
        for (Stream& f : flow) {
            std::vector<RouteCar>& q = f.q; const size_t n = q.size(); const float L = f.path.L;
            for (size_t i = 0; i < n; i++) { // they stay in order, except for those who change lanes
                RouteCar &c = q[i], &o = q[(i + 1) % n];
                float gap = n < 2 ? 300 : fmodf(o.s - c.s + 2 * L, L) - halfLen(o.mesh) - halfLen(c.mesh);
                if (there && fabsf(p.x - c.pos.x) < 70 && fabsf(p.z - c.pos.z) < 70 && fabsf(p.y - c.pos.y) < 3.5f) { const vec3 d = p - c.pos, w = dirFrom(c.yaw, 0); const float a = dot(d, w); if (a > 0 && fabsf(dot(d, cross(w, UP))) < 1.4f + reach) { const float g = a - 1 - reach - halfLen(c.mesh); if (g < 14 && c.v > 14) honk++; gap = tmin(gap, g); } }
                const float safe = tmin(f.top * c.pref * (c.mesh == M_TRUCK ? .86f : 1), tmin(tmax(0.0f, gap - 4) * .9f, sqrtf(tmax(0.0f, gap - 3) * 2 * 6))); c.brake = safe < c.v - .8f;
                c.v = safe > c.v ? tmin(safe, c.v + 3 * dt) : tmax(safe, c.v - 11 * dt); c.off = toward(c.off, 0, 1.3f * dt);
            }
            for (RouteCar& c : q) { c.s += c.v * dt; if (c.s >= L) c.s -= L; f.path.place(c.s, f.off + c.off, c.pos, c.yaw, c.pitch); }
        }
        if (!flow.empty()) for (int k = 0; k < 10; k++) overtake((size_t)(rnd01(r) * (flow.size() - .01f)));
    }
    void overtake(size_t a) { // somebody in this lane is stuck behind somebody slower and looks for a hole beside them
        Stream& f = flow[a]; if (f.q.size() < 3) return; const size_t i = (size_t)(rnd01(r) * (f.q.size() - .01f)); RouteCar c = f.q[i]; const float L = f.path.L;
        const float ahead = fmodf(f.q[(i + 1) % f.q.size()].s - c.s + 2 * L, L); const bool slow = c.v < f.top * c.pref * .93f && ahead < 45, home = !slow && f.lane == 0 && ahead > 80; if ((!slow && !home) || c.off != 0) return;
        for (size_t b = 0; b < flow.size(); b++) {
            Stream& g = flow[b]; if (g.route != f.route || (b ^ a) & 1 || abs(g.lane - f.lane) != 1 || (home && g.lane < f.lane) || g.q.empty()) continue; // lanes of one direction are two apart in the list
            size_t to = 0; float fwd = 1e9f, back = 1e9f; for (size_t k = 0; k < g.q.size(); k++) { const float d = fmodf(g.q[k].s - c.s + 2 * L, L), e = L - d; if (d < fwd) fwd = d, to = k; back = tmin(back, e); }
            if (fwd < 26 || back < 24) continue;
            c.off = f.off - g.off; g.q.insert(g.q.begin() + to, c); f.q.erase(f.q.begin() + i); changes++; return;
        }
    }
    // person k of a block, right now. Nothing is remembered: they go up and down their side for ever
    int CROWD = 34; // the most there can be on one block
    bool walker(int i, int j, int k, Walker& w) const {
        static const int MANY[5] = { 34, 9, 6, 26, 20 }, MORE[6] = { 16, 14, 22, 5, 24, 11 }; const int home = City::quarterOf(i, j); if (k >= (home >= 0 ? MORE[home] : MANY[C->zoneOf(i, j)]) * C->rc.people / 100) return false;
        const u32 h = hs3(C->wi(i) + C->wj(j) * 64, k, 21); int s = h & 3;
        for (int q = 0; q < 4; q++, s = (s + 1) & 3) if (s == 0 ? C->open(true, i, j) : s == 1 ? C->open(false, i, j) : s == 2 ? C->open(true, i + 1, j) : C->open(false, i, j + 1)) break; else if (q == 3) return false;
        const float v = 1.05f + .6f * hf(h, 1, 1), L = 72, ph = (float)fmod(t * v + hf(h, 2, 2) * 2 * L, 2 * L), a = 12 + (ph < L ? ph : 2 * L - ph), in = 8.0f + 1.6f * hf(h, 3, 3); const bool back = ph >= L;
        w.pos = V(i * CELL + (s == 0 ? in : s == 2 ? CELL - in : a), .25f, j * CELL + (s == 1 ? in : s == 3 ? CELL - in : a)); w.yaw = s & 1 ? (back ? -PI / 2 : PI / 2) : (back ? 0 : PI);
        const bool still = (h >> 10) % 9 == 0; if (still) { w.pos = V(i * CELL + (s == 0 ? in : s == 2 ? CELL - in : 20 + (h >> 14) % 50), .25f, j * CELL + (s == 1 ? in : s == 3 ? CELL - in : 20 + (h >> 14) % 50)); w.yaw = (h >> 20) * .01f; }
        const int d = (h >> 24) % 100, who = d < (home >= 3 ? 40 : 12) ? 3 : d > (home >= 0 && home < 3 ? 60 : 86) ? 2 : (h >> 9 & 1); // coats and hats, hoods, or neither
        const int pose = still ? 0 : ifloor((float)fmod(t * v * 1.7 + hf(h, 4, 4), 2.0)) + 1; w.mesh = !still && (h >> 11) % 17 == 0 ? M_KID + pose : M_CREW + who * 8 + pose; w.tint = carColor(h >> 16) ^ ((h >> 3 & 31) * 0x040201); return true;
    }
};
