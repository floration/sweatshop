// game.h - you, what you drive, the lifts, and the job: a courier in a city where the other end of an address can be five kilometers up.
#pragma once
#include "sky.h"

struct Input { float x = 0, z = 0, dyaw = 0, dpitch = 0; bool up = false, down = false, run = false, use = false, back = false, drop = false, callCar = false, callHeli = false, view = false, jump = false, lights = false, web = false, webEdge = false, zip = false, enter = false; int digit = -1; float wheel = 0; };
enum Mode { FOOT, DRIVE, FLY, RIDE }; // RIDE: somebody else is at the controls
struct Veh {
    int mesh = M_SEDAN; u32 tint = 0xffffff; vec3 pos = { 0, 0, 0 }, vel = { 0, 0, 0 }; float yaw = 0, pitch = 0, roll = 0, spin = 0, turn = 0, steer = 0; int who = 0; vec3 lean = { 0, 0, 0 }; bool down = true, guest = false; int mine = -1; // mine: which of the things one owns
    float air = 0, aimY = 0, aimP = 0, rate = 0; bool burn = false; // of a jet: its speed through the air, where one wants the nose to go, how fast it turns
    bool heli() const { return mesh == M_HELI; } bool jet() const { return mesh == M_JET && !guest; } bool wings() const { return mesh == M_HELI || mesh == M_JET || mesh == M_FLYCAR; }
};
static vec3 turned(vec3 v, float yaw, float pitch, float roll) { float c = cosf(roll), s = sinf(roll); v = V(v.x * c - v.y * s, v.x * s + v.y * c, v.z); c = cosf(pitch); s = sinf(pitch); v = V(v.x, v.y * c - v.z * s, v.y * s + v.z * c); return rotY(v, yaw); } // as mesh.vert does it
struct Job { Spot a, b; float pay = 0, par = 0; std::string what, from, to; };
// not E_FAIL: that is a macro in windows.h (0x80004005)
enum Ev { E_STEP, E_LAND, E_CRASH, E_DOOR, E_CASH, E_PICK, E_HORN, E_CHUTE, E_DING, E_NOPE, E_CALL, E_UI, E_WEB, E_SLIDE, E_BOOM, E_PLUCK, E_KICK, E_HAT, E_BOUNCE, E_BARK, E_WINGS, E_SPRAY, E_N };

struct Game {
    City& C;
    Traffic T;
    Sky sky;
    Game(City& c) : C(c), sky(c) {}
    double t = 0;
    float swayK = 1.5f; // how much the towers make of it
    float tod = 9.2f, wind = .7f, dayLen = 1500; // hours; how hard it blows; seconds a day lasts
    // you
    Mode mode = FOOT; vec3 pos = { 0, 0, 0 }, vel = { 0, 0, 0 }; float yaw = 0, pitch = 0; bool ground = false, chute = false; int who = 0; vec3 lean = { 0, 0, 0 }; float stepT = 0, fallTop = 0; int inLift = -1;
    std::vector<Veh> veh; int cur = -1; bool first = false; float camYaw = 0, camPitch = 0, camIdle = 0, hp = 1;
    // work
    std::vector<Job> offer; Job job; bool have = false, carry = false; float jobT = 0, fragile = 1; int money = 0, done = 0, up[4] = {}; float highest = 0; std::string msg; float msgT = 0; std::vector<int> ev; u32 r = 4711;
    void say(const std::string& s, float secs = 4) { msg = s; msgT = secs; }
    // nothing is given away: a car or a helicopter of one's own has to be earned. Until then there are parked cars, and helicopters on roofs
    static const int OWN = 6; bool owns[OWN] = {};
    static int price(int i) { static const int P[OWN] = { 400, 3500, 1800, 1000, 6000, 12000 }; return P[i]; }
    static const char* ownName(int i) { static const char* const N[OWN] = { "CAR", "HELICOPTER", "SUPER CAR", "HOVERBIKE", "FLYING CAR", "JET" }; return N[i]; }
    static int ownMesh(int i) { static const int M[OWN] = { M_SPORT, M_HELI, M_SUPER, M_BIKE, M_FLYCAR, M_JET }; return M[i]; }
    static u32 ownTint(int i) { static const u32 K[OWN] = { 0xc8301c, 0xe8b030, 0xe8c818, 0x18a048, 0x1868d8, 0xd8dce0 }; return K[i]; }
    static bool ownFlies(int i) { return i == 1 || i > 3; }
    bool dev[2] = {}; // dev mode: every vehicle, everything upgraded. What was really bought stays as it is underneath
    bool has(int i) const { return owns[i] || dev[0]; }
    int lv(int i) const { return dev[1] ? 3 : up[i]; }
    bool purchase(int i) { if (has(i) || money < price(i)) return false; money -= price(i); owns[i] = true; last[ownFlies(i)] = i; ev.push_back(E_CASH); return true; }
    int last[2] = { -1, -1 }; double calledT[2] = { -1e9, -1e9 }; // what C and H brought last
    struct Stand { vec3 p; int bld; double gone; int mesh; float yaw; u32 tint; }; std::vector<Stand> stand; // where something to fly waits. gone: when it was taken
    // roofs one got to without flying there
    std::vector<u8> seen; std::vector<int> had; std::vector<float> crown; bool flew = false; int zone = -1; float zoneT = 0; // had: from the save file
    int roofs() const { int n = 0; for (float y : crown) n += y > 0; return n; }
    int found() const { int n = 0; for (u8 s : seen) n += s; return n; }
    static int zoneAt(const City& C, vec3 p) { if (p.x > AIR_X - 40 && p.x < AIR_X + AIR_W && p.z > AIR_Z0 && p.z < AIR_Z1) return 5; if (p.y > 1190) for (const City::Strip& s : C.sky2) if (fabsf(p.x - s.x) < 42 && p.z > s.z0 && p.z < s.z1 && p.y < 1260) return 6; if (p.x < 0 || p.z < 0 || p.x > CITY_X || p.z > CITY_Z) return 7; if (p.y < 200) { const int q = City::quarterOf(tmin(GX - 1, (int)(p.x / CELL)), tmin(GZ - 1, (int)(p.z / CELL))); if (q >= 0) return 8 + q; } return C.zoneOf(tmin(GX - 1, (int)(p.x / CELL)), tmin(GZ - 1, (int)(p.z / CELL))); }
    static const char* zoneName(int z) { static const char* const N[] = { "DOWNTOWN", "WESTSIDE HOMES", "THE WORKS", "NORTH MARKET", "SOUTH OFFICES", "AIRPORT", "SKYPORT", "OUT OF TOWN" }; return z >= 8 ? City::quarterAt(z - 8).name : N[z]; }

    static const char* upName(int i) { static const char* const N[] = { "RUNNING SHOES", "ENGINES ON WHEELS", "ENGINES IN THE AIR", "EXPRESS LIFT PASS" }; return N[i]; }
    int upCost(int i) const { return (i == 2 ? 400 : i == 3 ? 300 : 200) * (up[i] + 1) * (up[i] + 1); }
    bool buy(int i) { if (lv(i) >= 3 || money < upCost(i)) return false; money -= upCost(i); up[i]++; ev.push_back(E_CASH); return true; }

    // ---- where things are, in words
    static std::string nth(int n) { const char* e = n % 100 / 10 == 1 ? "TH" : n % 10 == 1 ? "ST" : n % 10 == 2 ? "ND" : n % 10 == 3 ? "RD" : "TH"; return std::to_string(n) + e; }
    static std::string street(vec3 p) {
        static const char* const AV[DGX + 1] = { "WEST EDGE", "ALDER", "BIRCH", "CEDAR", "DOGWOOD", "ELM", "FIR", "GUM", "HICKORY", "IRONWOOD", "JUNIPER", "KAPOK", "LAUREL", "MAPLE", "NUTMEG", "OAK", "PECAN", "QUINCE", "REDBUD", "SPRUCE", "TUPELO", "UMBRA", "VINE", "WALNUT", "YEW", "EAST EDGE" };
        const int i = tmax(0, tmin(GX, ifloor(p.x / CELL + .5f))), j = tmax(0, tmin(GZ, ifloor(p.z / CELL + .5f)));
        if (p.x > AIR_X - 40 && p.z > AIR_Z0 && p.z < AIR_Z1) return "AIRPORT TERMINAL";
        const int d = i - I0; return (d < 0 ? "WEST " + nth(-d) : d > DGX ? "EAST " + nth(d - DGX) : std::string(AV[d])) + " & " + nth(j + 1);
    }
    std::string spotName(const Spot& s) const {
        if (!s.bld) return street(s.p) + (s.kind == 3 ? ", FLOOR " + std::to_string(s.floor) : "");
        const Bld& b = C.bld[s.bld]; std::string n = b.name.empty() ? "ROOF AT " + street(V(b.cx, 0, b.cz)) : b.name; for (char& c : n) if (c >= 'a' && c <= 'z') c -= 32;
        return n + ", FLOOR " + std::to_string(s.floor);
    }
    vec3 spotAt(const Spot& s) const { return s.p + C.off(s.bld, s.p.y); }

    // ---- lifts: where the cabin is, and its walls
    vec3 cab(int i) const { const Lift& l = C.lift[i]; return V(l.x, l.y, l.z) + C.off(l.bld, l.y); }
    int atStop(const Lift& l) const { for (size_t k = 0; k < l.stop.size(); k++) if (fabsf(l.y - l.stop[k]) < .02f) return (int)k; return -1; }
    bool cabSolid(vec3 p) const {
        for (size_t i = 0; i < C.lift.size(); i++) {
            const Lift& l = C.lift[i]; if (fabsf(p.x - l.x) > 24 || fabsf(p.z - l.z) > 24 || p.y < l.y - 1 || p.y > l.y + 6) continue;
            const vec3 d = p - cab((int)i); if (fabsf(d.x) > 2.25f || fabsf(d.z) > 2 || d.y < -.25f || d.y > 4.25f) continue;
            if (d.y < 0 || d.y > 3.75f) return true;
            const int st = atStop(l); const float z = d.z * l.dir; // +2 is the outside
            if (fabsf(d.x) > 2 || (z > 1.75f && st != 0) || (z < -1.75f && st <= 0)) return true;
        }
        return false;
    }
    bool solid(vec3 p, int* w = 0) const { return C.solidAt(p, w) || cabSolid(p); }
    bool blocked(vec3 p, float R = .28f, float H = 1.75f) const { for (float y = .06f; y < H; y += .24f) for (int k = 0; k < 5; k++) if (solid(p + V(k == 4 ? 0 : k & 1 ? R : -R, y, k == 4 ? 0 : k & 2 ? R : -R))) return true; return false; }
    bool footing(vec3 p, int* w, float R = .26f) const { for (int k = 0; k < 5; k++) if (solid(p + V(k == 4 ? 0 : k & 1 ? R : -R, -.04f, k == 4 ? 0 : k & 2 ? R : -R), w)) return true; return false; }

    // ---- ways up. The towers have glass lifts on the outside; everything large enough has a lobby and elevators, to every floor and to the roof.
    // The few that have no room for a door have a blue ring at their wall instead, straight to the roof
    struct Hoist { int state = 0; vec3 g = { 0, 0, 0 }, r = { 0, 0, 0 }; bool door = false; }; // state 0: not looked at yet, 1: there is one, 2: none. r: without the sway. door: g is an entrance
    std::vector<Hoist> hoists; std::vector<u8> glass;
    const Hoist& hoist(int b) {
        Hoist& h = hoists[b]; if (h.state) return h;
        h.state = 2; const Bld& q = C.bld[b]; if (!b || glass[b] || q.size == 7 || q.floors < 3) return h;
        const vec3 o = C.off(b, q.H); bool top = false, low = false;
        for (float d = 0; d < tmax(q.hx, q.hz) && !top; d += 2) for (int k = 0; k < 12 && !top; k++) { // as near to the middle of the roof as there is room
            const vec3 p = V(q.cx + cosf(k * .5236f) * d, q.H + .25f, q.cz + sinf(k * .5236f) * d); if (fabsf(p.x - q.cx) > q.hx - 2 || fabsf(p.z - q.cz) > q.hz - 2) continue;
            const float y = C.floorAt(p.x + o.x, p.z + o.z, q.H + 1.4f, 2); if (fabsf(y - p.y) > .3f || blocked(V(p.x + o.x, y + .05f, p.z + o.z), .8f, 2.6f)) continue;
            bool shut = false; for (float R = .25f; R < .8f && !shut; R += .25f) shut = blocked(V(p.x + o.x, y + .05f, p.z + o.z), R, 2.6f);
            if (shut) continue;
            h.r = V(p.x, y, p.z); top = true;
        }
        for (const City::Entry& e : C.entry) if (!low && (int)C.mass[e.m].bld == b) h.g = e.p, low = h.door = true;
        for (int pass = 0; pass < 2 && !low; pass++) for (int s = 0; s < 5 && !low; s++) for (int k = 0; k < 4 && !low; k++) { // at the middle of a wall, on a street if it has one
            const float a = (s & 1 ? 1 : -1) * (float)((s + 1) / 2) * 4; if (fabsf(a) > (k < 2 ? q.hz : q.hx) - 1) continue;
            const vec3 p = k < 2 ? V(q.cx + (k ? 1 : -1) * (q.hx + 1.6f), .25f, q.cz + a) : V(q.cx + a, .25f, q.cz + (k & 1 ? 1 : -1) * (q.hz + 1.6f));
            const float u = fmodf(k < 2 ? p.x : p.z, CELL); if (!pass && u > 10 && u < CELL - 10) continue;
            const float y = C.floorAt(p.x, p.z, 1.4f, 2); if (fabsf(y - .25f) > .3f || blocked(V(p.x, y + .05f, p.z), .5f, 2)) continue;
            h.g = V(p.x, y, p.z); low = true;
        }
        if (top && low) h.state = 1; return h;
    }
    bool reach(const Spot& s) { // without a helicopter
        if (s.kind != 2) return true; if (!s.bld || glass[s.bld]) return false; const Hoist& h = hoist(s.bld); return h.state == 1 && fabsf(h.r.y - s.p.y) < 1;
    }
    struct Way { vec3 p; int lift, from, to, floor; }; // lift -1: an elevator, -2: an entrance
    vec3 bankFront(int m, float y) const { const Mass& q = C.mass[m]; const int row = tmax(0, tmin(City::rowsIn(q) - 1, ifloor((y + .3f) * 4 - q.y0) >> 4)); const vec3 p = C.bankAt(m, City::bankOf(q).w * .5f, 19, row); return p + C.off(q.bld, p.y); }
    bool wayIn(const Spot& s, vec3 at, Way& w) const { // through a door, to the elevator, to a floor
        const vec3 q = spotAt(s); const int b = s.bld; const bool in_ = room && (b ? (int)C.mass[room].bld == b : room == s.m), level = fabsf(at.y - q.y) < 3; if (level && (in_ || s.kind != 3)) return false;
        if (in_) { w = { bankFront(room, at.y), -1, 0, 1, s.floor }; return true; }
        if (b && at.y > 8 && hoists[b].state == 1 && fabsf(hoists[b].r.y - at.y) < 3) { w = { hoists[b].r + C.off(b, hoists[b].r.y), -1, 0, 1, s.floor }; return true; }
        float bd = 1e9f; for (const City::Entry& e : C.entry) if (b ? (int)C.mass[e.m].bld == b : e.m == s.m) { const float d = len(e.p - at); if (d < bd) bd = d, w = { e.p, -2, 0, 1, s.floor }; } return bd < 1e8f;
    }
    bool way(const Spot& s, vec3 at, Way& w) const { // where to go first to get up there
        if (s.kind == 3) return wayIn(s, at, w);
        const vec3 q = spotAt(s); if (!s.kind || !s.bld || fabsf(at.y - q.y) < 4) return false;
        int b = s.bld; float level = q.y; vec3 near_ = q;
        if (!glass[b] && C.bld[b].size != 7) { const Hoist& h = hoists[b]; if (h.state != 1 || fabsf(h.r.y - s.p.y) > 1) return false; if (h.door) return wayIn(s, at, w); w = { h.g, -1, 0, 1, C.bld[b].floors }; return true; }
        for (int n = 0; n < 8; n++) {
            int best = -1, k_ = 0; float bd = 1e9f;
            for (size_t i = 0; i < C.lift.size(); i++) { const Lift& l = C.lift[i]; if (glass[b] && l.bld != b) continue; for (size_t k = 1; k < l.stop.size(); k++) if (fabsf(l.stop[k] - level) < 3) { const float d = len(flat(V(l.x, 0, l.z) - near_)); if (d < bd) bd = d, best = (int)i, k_ = (int)k; } }
            if (best < 0) return false; const Lift& l = C.lift[best]; int m = 0; for (int k = 1; k < k_; k++) if (fabsf(l.stop[k] - at.y) < 3 && len(flat(at - V(l.x, 0, l.z))) < 250) m = k;
            w = { V(l.x, l.stop[m], l.z + (m ? 0 : l.dir * 3.4f)) + C.off(l.bld, l.stop[m]), best, m, k_, (int)(l.stop[k_] / 4) };
            if (m || l.stop[0] < 3 || (fabsf(l.stop[0] - at.y) < 3 && len(flat(at - w.p)) < 250)) return true;
            level = l.stop[0]; near_ = V(l.x, 0, l.z); b = l.bld;
        }
        return false;
    }
    int ring = 0; bool ringUp = false; // the elevator one stands at
    bool elevator(const Input& in) {
        ring = 0; if (!ground || inLift >= 0 || room) return false;
        if (pos.y < 2) { float nd = 2; for (size_t i = 1; i < C.bld.size(); i++) { const Bld& q = C.bld[i]; if (fabsf(pos.x - q.cx) > q.hx + 4 || fabsf(pos.z - q.cz) > q.hz + 4) continue; const Hoist& h = hoist((int)i); if (h.state == 1 && !h.door && len(h.g - pos) < nd) nd = len(h.g - pos), ring = (int)i, ringUp = true; } }
        else if (who > 0 && who < (int)hoists.size()) { const Hoist& h = hoist(who); if (h.state == 1 && len(h.r + C.off(who, h.r.y) - pos) < 2) ring = who, ringUp = false; }
        if (!ring) return false; const vec3 at = ringUp ? hoists[ring].g : hoists[ring].r + C.off(ring, hoists[ring].r.y); for (const Veh& v : veh) if (v.mesh >= 0 && len(v.pos - pos) < tmax(3.4f, len(at - pos))) { ring = 0; return false; } // what one came with goes first
        hint = ringUp ? "E ELEVATOR TO THE ROOF, FLOOR " + std::to_string(C.bld[ring].floors) : "E ELEVATOR DOWN"; if (!in.use) return true;
        const Hoist& h = hoists[ring]; if (h.door) { int m = 0, row = 0; if (!findFloor(C.rooms[ring][0], 1 << 20, m, row)) return true; trip = Trip(); board(m, row, 0, 7, 5); panel(m, row, 0); trip.pick = 0; blink = .7f; ev.push_back(E_SLIDE); return true; } // into the cabin on the top floor
        pos = (ringUp ? h.r + C.off(ring, h.r.y) : h.g) + V(0, .01f, 0); vel = V(0, 0, 0); ground = true; attach(pos, ringUp ? ring : 0, who, lean); blink = 1; ev.push_back(E_DING); return true;
    }

    // ---- inside. The door of whatever elevator is near opens; in the cabin one picks any floor of the building
    struct Trip { int state = 0, m = 0, row = 0, k = 0, pick = 0, top = 0, tm = 0, tr = 0, from = 0, goal = 0; bool roof = false, typed = false; float t = 0, all = 1, rep = 0; } trip; // state 1: choosing, 2: the door closes, 3: on its way. Floors count from 0, the roof is top + 1
    int room = 0, cabK = -1; float gateT = 0; // the mass one is inside of, the cabin one stands in, how far its door is open
    static bool rowOk(const Mass& q, int row) { return row >= 0 && row < City::rowsIn(q) && !(q.y0 == 0 && row && row < City::tallOf(q)); }
    vec3 before(int m, int row, int k) const { const vec3 p = C.bankAt(m, k * 14 + 7.f, 18, row); return p + C.off(C.mass[m].bld, p.y) + V(0, .02f, 0); } // on the floor in front of a door
    bool findFloor(int from, int F, int& m, int& row) const { // the part of the building that has floor F, or the next one that exists
        std::vector<int> one(1, from); const int b = C.mass[from].bld; const std::vector<int>& l = b ? C.rooms[b] : one; int bd = 1 << 30; m = 0;
        for (size_t i = 0; i <= l.size(); i++) { const int j = i ? l[i - 1] : from; const Mass& q = C.mass[j]; const int f0 = q.y0 >> 4, rows = City::rowsIn(q); int r = tmax(0, tmin(rows - 1, F - f0)); if (!rowOk(q, r)) r = r * 2 < City::tallOf(q) || City::tallOf(q) >= rows ? 0 : City::tallOf(q); const int d = abs(f0 + r - F); if (d >= bd || blocked(before(j, r, 0))) continue; bd = d; m = j; row = r; }
        return m != 0;
    }
    void board(int m, int row, int k, float a, float b) { const Mass& q = C.mass[m]; vec3 p = C.bankAt(m, k * 14 + a, b, row); pos = p + C.off(q.bld, p.y) + V(0, .01f, 0); vel = V(0, 0, 0); ground = true; attach(pos, q.bld, who, lean); room = m; }
    void panel(int m, int row, int k) {
        trip.state = 1; trip.m = m; trip.row = row; trip.k = k; trip.typed = false; trip.rep = .3f; const int here = (C.mass[m].y0 >> 4) + row, b = C.mass[m].bld; int a = 0, r = 0; trip.top = findFloor(m, 1 << 20, a, r) ? (C.mass[a].y0 >> 4) + r : here; trip.roof = b && !glass[b] && hoist(b).state == 1;
        trip.pick = here < trip.top ? trip.top : 0; const Spot* s = have ? &job.b : 0; if (!have) for (const Job& j : offer) if (j.a.kind && (b ? j.a.bld == b : j.a.m == m)) s = &j.a;
        if (s && s->kind && (b ? s->bld == b : s->m == m)) { const int f = s->kind == 3 ? s->floor - 1 : trip.roof ? trip.top + 1 : tmin(trip.top, (int)(s->p.y / 4)); if (f != here) trip.pick = f; }
    }
    int passing() const { return trip.from + (int)((trip.goal - trip.from) * smooth(0, 1, 1 - trip.t / trip.all)); }
    void indoor(float dt, const Input& in) {
        City::Gate& g = C.gate; const int was = room; room = mode == FOOT && inLift < 0 ? C.indoors(pos + V(0, .3f, 0)) : 0; cabK = -1; bool open_ = false, hold = false; int row = 0, k = 0; float a = 0, b = 0; if (room != was) stuck = 0;
        if (room) {
            const Mass& q = C.mass[room]; const City::Bank B = City::bankOf(q); C.bankFrom(room, pos, a, b); row = tmax(0, ifloor((pos.y + .3f) * 4 - q.y0) >> 4); k = tmax(0, tmin(B.n - 1, ifloor(a / 14))); if (rowOk(q, row) && a >= 0 && a < B.w && b >= 0 && b < 12) cabK = k;
            open_ = rowOk(q, row) && a > -7 && a < B.w + 7 && b >= 0 && b < 25; hold = b > 11 && b < 14.6f;
        }
        if (trip.state && cabK < 0) trip.state = 0;
        if (trip.state > 1) open_ = hold = false;
        const bool same = g.m == room && g.row == row && g.k == k; if (open_ && !same && (gateT <= 0 || g.m != room || g.row != row)) { g.m = room; g.row = row; g.k = k; gateT = 0; }
        const float w = gateT; gateT = clampf(gateT + (open_ && g.k == k ? 7 : hold ? 0 : -6) * dt, 0, 3); if (w <= 0 && gateT > 0) ev.push_back(E_SLIDE); g.gap = (int)(gateT + .5f); if (!g.gap && gateT <= 0 && !open_) g.m = -1;
        if (cabK < 0) return;
        if (!trip.state) { hint = "E PICK A FLOOR"; if (in.use) panel(room, row, k), ev.push_back(E_UI); return; }
        if (trip.state == 1) {
            const int most = trip.top + (trip.roof ? 1 : 0), was_ = trip.pick, d = (in.z > .1f) - (in.z < -.1f) + 10 * ((in.x > .1f) - (in.x < -.1f)); if (!d) trip.rep = 0; else if (trip.rep <= 0) { trip.pick += d; trip.typed = false; trip.rep = held++ ? .07f : .3f; } else trip.rep -= dt; if (!d) held = 0;
            if (in.wheel) trip.pick += (int)in.wheel, trip.typed = false; if (in.digit >= 0) { const int n = (trip.typed ? (trip.pick + 1) * 10 : 0) + in.digit; trip.pick = tmax(0, n) - 1; trip.typed = true; } trip.pick = tmax(trip.typed ? -1 : 0, tmin(most, trip.pick)); if (trip.pick != was_) ev.push_back(E_UI);
            if (in.back) { trip.state = 0; return; } if (!in.use && !in.enter) return;
            const int here = (C.mass[room].y0 >> 4) + row; trip.pick = tmax(0, trip.pick); trip.from = here; trip.goal = trip.pick; trip.tm = 0; if (trip.pick <= trip.top) { if (!findFloor(room, trip.pick, trip.tm, trip.tr)) { ev.push_back(E_NOPE); return; } trip.goal = (C.mass[trip.tm].y0 >> 4) + trip.tr; if (trip.goal == here) { trip.state = 0; ev.push_back(E_NOPE); return; } } trip.state = 2; ev.push_back(E_SLIDE); return;
        }
        if (trip.state == 2) { if (gateT > 0) return; trip.state = 3; trip.t = trip.all = clampf(2 + abs(trip.goal - trip.from) / 140.f, 2, 9.5f) * (1 - .15f * lv(3)); if (trip.tm) { const City::Bank A = City::bankOf(C.mass[room]), Z = City::bankOf(C.mass[trip.tm]); yaw = wrapAngle(yaw + City::faceYaw(Z.f) - City::faceYaw(A.f)); int kz = tmin(k, Z.n - 1); if (blocked(before(trip.tm, trip.tr, kz))) kz = 0; board(trip.tm, trip.tr, kz, clampf(a - k * 14, 3.4f, 10.6f), clampf(b, 3.4f, 10.6f)); } return; }
        trip.t -= dt; if (trip.t > 0) return; trip.state = 0; ev.push_back(E_DING);
        if (!trip.tm) { const int b_ = C.mass[room].bld; const Hoist& h = hoist(b_); pos = h.r + C.off(b_, h.r.y) + V(0, .01f, 0); vel = V(0, 0, 0); ground = true; attach(pos, b_, who, lean); room = 0; cabK = -1; blink = 1; }
    }
    int held = 0;
    bool inner(Spot& s, vec3 near_, float reach_) { // somewhere on some floor of a building that is not too far away
        for (int n = 0; n < 60 && !C.entry.empty(); n++) {
            const City::Entry& e = C.entry[(size_t)(rnd01(r) * (C.entry.size() - .01f))]; if (n < 50 && len(flat(e.p - near_)) > reach_) continue; const int b = C.mass[e.m].bld; const std::vector<int>& l = C.rooms[b]; const int m = b ? l[(size_t)(rnd01(r) * rnd01(r) * (l.size() - .01f))] : e.m; const Mass& q = C.mass[m]; const int row = (int)(rnd01(r) * (City::rowsIn(q) - .01f)), sh = City::shellOf(q) + 3; if (!rowOk(q, row)) continue;
            for (int k = 0; k < 10; k++) { const vec3 p = V((q.x0 + sh + rnd01(r) * (q.x1 - q.x0 - 2 * sh)) * VX, (q.y0 + row * 16 + 1) * VX, (q.z0 + sh + rnd01(r) * (q.z1 - q.z0 - 2 * sh)) * VX); const vec3 w = p + C.off(b, p.y); float a, c; C.bankFrom(m, w, a, c); if (blocked(w + V(0, .05f, 0), .5f) || (a > -2 && a < City::bankOf(q).w + 2 && c > -2 && c < 16)) continue; s.p = p; s.bld = b; s.floor = (q.y0 >> 4) + row + 1; s.kind = 3; s.m = m; return true; }
        }
        return false;
    }

    // ---- threads. One swings from them, is pulled along by them, and sticks to walls
    bool web = false, zip = false, cling = false, webbed = false, webSide = false; vec3 webA = { 0, 0, 0 }, webN = { 0, 0, 0 }, clingN = { 0, 0, 1 }; int webB = 0, webUse = 0; float webL = 0, webT = 1, webLow = 0, zipT = 0, zipD = 0, zipStall = 0, webStall = 0, wallV = 0, climbed = 0;
    vec3 webEnd() const { return webA + C.off(webB, webA.y); }
    void hook(vec3 at, int b, vec3 n) { if (n.y < -.5f) n = facing(at - pos); webA = at - C.off(b, at.y); webB = b; webN = n; webbed = true; { const vec3 d = at - pos; const float s = dot(d, cross(dirFrom(yaw, 0), UP)); webSide = fabsf(s) < .12f * len(d) ? !webSide : s > 0; } webT = 0; webUse++; cling = chute = false; wallV = 0; ev.push_back(E_WEB); }
    bool findHold(vec3& best, int& who_, vec3& n) const { // what one aims at, or whatever is high up and ahead
        const vec3 e = pos + V(0, 1.5f, 0); vec3 h, sd; int w = 0; if (C.ray(e, dirFrom(yaw, pitch), 120, h, &w, &sd) && h.y > pos.y + 7 && len(h - e) > 6) { best = h; who_ = w; n = sd; return true; }
        float top = -1e9f; static const float EL[5] = { .32f, .55f, .78f, 1.02f, 1.28f }, AZ[9] = { 0, .28f, -.28f, .56f, -.56f, .9f, -.9f, 1.3f, -1.3f };
        for (float el : EL) for (float az : AZ) { if (!C.ray(e, dirFrom(yaw + az, el), 125, h, &w, &sd) || h.y < pos.y + 8) continue; const vec3 d = h - e; const float L = len(d), s = tmin(d.y, 45.f) + 22 * cosf(az) - fabsf(L - 46) * .55f; if (s > top) top = s, best = h, who_ = w, n = sd; }
        return top > -1e8f;
    }
    void letGo(float up_) { web = false; webT = 0; vel = vel * 1.06f + UP * up_; }
    void threads(float dt, const Input& in) {
        webT += dt; if (room || inLift >= 0 || trip.state || hail >= 0) { web = zip = false; return; } vec3 h, n; int b = 0;
        if (in.zip) { const vec3 e = pos + V(0, 1.5f, 0); snag = RideId(); if (aimRide(e, dirFrom(yaw, pitch), snag, h)) { hook(h, 0, norm(e - h)); web = false; zip = true; ground = false; zipT = 0; } else if (C.ray(e, dirFrom(yaw, pitch), 150, h, &b, &n) && len(h - e) > 2.5f) { hook(h, b, n); web = false; zip = true; ground = false; zipT = zipStall = 0; zipD = len(h - e); } else ev.push_back(E_NOPE); }
        if (web && !in.web) letGo(3); if (zip || web || !in.web || webT < .2f || (!in.webEdge && (ground || cling))) return;
        if (!findHold(h, b, n)) { const vec3 wn = facing(dirFrom(yaw, 0)); if (!cling && wallAt(pos, wn, 3) < 3 && tall(wn, 3.3f)) { pos = pos - wn * wallAt(pos, wn, 3); webT = 0; stick(wn); wallV = 14; ev.push_back(E_WEB); return; } if (in.webEdge) say("NOTHING HIGH ENOUGH TO HOLD ON TO", 2), ev.push_back(E_NOPE); webT = 0; return; }
        if (cling) vel = clingN * 4 + UP * 2; hook(h, b, n); web = true; webL = len(h - pos - V(0, 1.3f, 0)); if (ground) vel = vel * 1.2f + UP * 8, ground = false; { const vec3 g = dirFrom(yaw, 0); const float v = dot(vel, g); if (v < 17 && in.z >= 0) vel += g * tmin(9.f, 17 - v); } low(); // it always gets going
    }
    void low() { const float y = C.floorAt(pos.x + vel.x * .5f, pos.z + vel.z * .5f, pos.y + .5f, 40); webLow = y < -1e8f ? tmax(0.f, pos.y - 40) : y; }
    vec3 swing(float dt, vec3 w) { // gives how far the thread pulls one in
        if (webT > .25f && (int)(webT * 6) != (int)((webT - dt) * 6)) low(); const vec3 d = webEnd() - pos - V(0, 1.3f, 0); const float L = tmax(.1f, len(d)); const vec3 n = d * (1 / L); vel.y -= 20 * dt; vel += w * (15 * dt); const float sp = len(vel); if (sp > 62) vel = vel * (62 / sp);
        const float want = tmax(6.f, webEnd().y - webLow - 4.2f); webL = webL > want ? tmax(want, webL - 34 * dt) : webL; webL = tmax(6.f, webL - 1.5f * dt); vec3 pull = V(0, 0, 0); if (L > webL) { const float out = -dot(vel, n); if (out > 0) vel += n * out; pull = n * tmin(L - webL, 34 * dt); }
        const bool past = vel.y > 0 && dot(flat(d), flat(vel)) < 0; if (d.y < 1 || (past && (n.y < .70f || (webT > .5f && vel.y < 2.5f && n.y < .97f)))) letGo(5); return pull; // at the end of the arc
    }
    float wallAt(vec3 p, vec3 n, float most) const { for (float s = 0; s < most; s += .08f) if (blocked(p - n * (s + .08f))) return s; return most; }
    bool mantle(vec3 p, vec3 n) { // over the edge, onto a roof
        for (float s = .4f; s < 1.9f; s += .25f) { const vec3 q = p - n * s; const float y = C.floorAt(q.x, q.z, p.y + 1.2f, 2.4f); if (y < -1e8f) continue; const vec3 f = V(q.x, y + .01f, q.z); if (blocked(f)) continue; bool roofed = false; for (float h = 2; h < 5 && !roofed; h += .5f) roofed = solid(f + V(0, h, 0)); if (roofed) continue; pos = f; vel = V(0, 0, 0); cling = false; ground = true; int w = 0; footing(pos, &w); attach(pos, w, who, lean); ev.push_back(E_LAND); return true; }
        return false;
    }
    void stick(vec3 n) { cling = true; web = zip = chute = false; webbed = true; clingN = n; int w = 0; for (float h = .2f; h < 1.8f && !w; h += .25f) for (float s = .3f; s < 1.4f && !w; s += .2f) solid(pos - n * s + V(0, h, 0), &w); attach(pos, w, who, lean); vel = V(0, 0, 0); ground = false; }
    bool tall(vec3 n, float most = 1.3f) const { int c = 0; for (float h : { .3f, 1.0f, 1.7f, 2.5f }) { bool s = false; for (float q = .3f; q < most && !s; q += .2f) s = C.solidAt(pos - n * q + V(0, h, 0)) != 0; c += s; } return c >= 3; }
    static vec3 facing(vec3 f) { return fabsf(f.x) > fabsf(f.z) ? V(f.x > 0 ? -1.f : 1.f, 0, 0) : V(0, 0, f.z > 0 ? -1.f : 1.f); } // the side of a wall one looks at
    void climb(float dt, const Input& in) {
        if (who) ride(pos, who, lean); const vec3 n = clingN, side = cross(n * -1.f, UP); if (in.down) { cling = false; vel = V(0, 0, 0); return; }
        if (in.jump) { const vec3 d = dirFrom(yaw, 0); cling = false; vel = n * 6 + UP * 8 + (dot(d, n) > -.2f ? d * 9 : V(0, 0, 0)); ev.push_back(E_STEP); return; }
        const float s = (in.run ? 8.5f : 4.8f) * (1 + .22f * lv(0)), sx = dot(cross(dirFrom(yaw, 0), UP), side) < 0 ? -1.f : 1.f; wallV = tmax(0.f, wallV - 22 * dt); vec3 m = (UP * (in.z * s + (in.z >= 0 ? wallV : 0)) + side * (in.x * s * .8f * sx)) * dt; const int c = tmax(1, (int)ceilf(len(m) / .12f)); m = m * (1.f / c); const vec3 p0 = pos;
        for (int i = 0; i < c && len(m) > 1e-5f; i++) {
            vec3 q = pos + m; if (blocked(q)) { bool ok = false; for (float o = .1f; o < 2.4f && !ok; o += .1f) if (!blocked(q + n * o)) q += n * o, ok = true; if (!ok) { wallV = 0; break; } }
            const float w = wallAt(q, n, .9f); if (w < .9f) pos = q - n * w; else { if (m.y > 0 && mantle(q, n)) return; if (wallAt(q, n, 3.4f) >= 3.4f) break; pos = q; }
            if (m.y < 0) { int w_ = 0; if (footing(pos, &w_)) { cling = false; ground = true; vel = V(0, 0, 0); attach(pos, w_, who, lean); return; } }
        }
        climbed += len(pos - p0); if (climbed > 1.1f) climbed = 0, ev.push_back(E_STEP); lean = C.off(who, pos.y); vel = V(0, 0, 0);
    }
    bool window(vec3& to) const { // through the one in front of one, in or out
        const vec3 d = cling ? clingN * -1.f : facing(dirFrom(yaw, 0)) * -1.f; float g = 0; for (float s = .2f; s < (cling ? 3.4f : 2.4f) && !g; s += .1f) { const int q = C.solidAt(pos + d * s + V(0, 1.25f, 0)); if (q == GLASS) g = s; else if (q) return false; } if (!g) return false;
        for (float s = g + .3f; s < g + 5; s += .25f) { vec3 p = pos + d * s; const int m = C.indoors(p + V(0, 1, 0)); if (cling != (m != 0)) continue; if (cling) { const Mass& q = C.mass[m]; const int row = ifloor((pos.y + 1) * 4 - q.y0) >> 4; if (!rowOk(q, row)) return false; p.y = (q.y0 + row * 16 + 1) * VX + .01f; } if (blocked(p)) continue; if (cling && !C.solidAt(p - V(0, .15f, 0))) continue; if (!cling) { const float w = wallAt(p, d, 2.5f); if (w >= 2.5f) return false; p = p - d * w; } to = p; return true; } return false;
    }

    // ---- riding along. The thread catches whatever flies past, what stands still is boarded with E, and air taxis for hire go where one wants
    RideId rid, snag; int hail = -1, hailPick = 0, cabFrom = -1, cabTo = -1; float hailRep = 0; std::string leg;
    bool aimRide(vec3 e, vec3 d, RideId& id, vec3& at_) const {
        float best = 175; bool any = false; sky.each(t, [&](const RideId& i, const Pose& q) { const vec3 v = q.p - e; const float a = dot(v, d); if (a < 5 || a > best) return; const float R = Sky::look(i).R; const vec3 c = q.p + UP * middle(i); if (len(c - e - d * dot(c - e, d)) > R * .9f + a * .03f) return; vec3 h; if (C.ray(e, norm(c - e), len(c - e) - 3, h)) return; best = a; id = i; at_ = c; any = true; }); return any;
    }
    static float middle(const RideId& i) { return i.kind == R_TAXI ? 1.f : i.kind == R_TRAIN ? 1.8f : i.kind == R_BLIMP ? 3.f : 4.f; }
    void tow(float dt, const Input& in) { // pulled along behind something that moves
        Pose q; if (!sky.pose(snag, t, q)) { zip = false; snag = RideId(); return; } const vec3 to = q.p + UP * middle(snag), go = (to - webA) * (1 / tmax(dt, .001f)); vec3 d = to - V(0, 1.2f, 0) - pos; const float L = len(d); webA = to; zipT += dt; vel = d * (tmin(70.f, 14 + zipT * 90) / tmax(L, .1f)) + (len(go) < 260 ? go : V(0, 0, 0)); ground = false; who = 0;
        if (L < 4) { const RideId id = snag; zip = false; snag = RideId(); board(id); return; } const vec3 p = pos + vel * dt; if (in.jump || zipT > 9 || blocked(p)) { zip = false; snag = RideId(); webT = 0; if (len(vel) > 60) vel = vel * (60 / len(vel)); return; } pos = p;
    }
    void board(const RideId& id) {
        const Look3 l = Sky::look(id); Pose q; const double T = id.kind == R_OWN ? tmax(t, id.start) : t; if (!sky.pose(id, T, q)) return; Veh v; v.mesh = l.mesh; v.tint = l.tint; v.pos = q.p; v.yaw = q.yaw; v.pitch = q.pitch; v.guest = true; v.down = false;
        cur = addVeh(v); mode = RIDE; rid = id; rideT = t; camYaw = camPitch = 0; chute = web = zip = cling = webbed = false; hp = 1; room = 0; hail = -1; ev.push_back(E_DOOR); if (id.kind != R_OWN) say(std::string("ON BOARD THE ") + Sky::name(id), 3);
    }
    void passenger(Veh& v, float dt) {
        Pose q; if (rid.kind == R_OWN && rid.start > t) { sky.pose(rid,rid.start, q); v.pos = q.p; v.vel = V(0, 0, 0); return; }
        if (!sky.pose(rid,t, q)) { // the end of the line
            if (rid.kind == R_PLANE && rid.i == 1) { rid.i = 0; rid.start = t - 12; blink = 1; say("AND BACK TO THE AIRPORT", 5); if (!sky.pose(rid,t, q)) return; } // nobody wants to live where these go
            else if (rid.kind == R_TRAIN) { rid.i ^= 1; bool ok = false; for (int k = 0; k < 40 && !ok; k++) { rid.k = k % 5; rid.c = k / 5; ok = sky.pose(rid,t, q); } blink = 1; if (!ok) { bail(); return; } }
            else { say(rid.kind == R_OWN && !rid.i ? "THIS IS IT. MIND THE FANS" : "WELCOME BACK", 4); bail(); return; }
        }
        const vec3 d = q.p - v.pos; if (len(d) > 400 * dt + 3) blink = 1, v.yaw = q.yaw; else v.vel = d * (1 / tmax(dt, .001f)); const float w = wrapAngle(q.yaw - v.yaw) / tmax(dt, .001f); v.roll = damp(v.roll, rid.kind == R_TRAIN || rid.kind == R_BLIMP ? 0 : -clampf(w * len(v.vel) * .011f, -.42f, .42f), 1.4f, dt); v.pos = q.p; v.yaw = q.yaw; v.pitch = q.pitch;
    }
    void bail() { // off it: beside it when it stands, into the open air when it does not
        Veh v = veh[cur]; const float R = Sky::look(rid).R; const bool still = len(v.vel) < 7; bool ok = false; vec3 p;
        if (still) for (float o = R * .35f + 1; o < R + 6 && !ok; o += 1) for (int k = 0; k < 12 && !ok; k++) { p = v.pos + rotY(V(k & 1 ? o : -o, 0, (k / 2) * 2.f - 4), v.yaw); int w = 0; const float y = C.floorAt(p.x, p.z, v.pos.y + 2.5f, 5, &w); if (y < -1e8f) continue; p.y = y + .02f; ok = !blocked(p); }
        const bool on = ok; for (float o = 3; o < 30 && !ok; o += 3) for (int k = 0; k < 8 && !ok; k++) { p = v.pos + V(cosf(k * .785f) * (o - 3), -o * .7f, sinf(k * .785f) * (o - 3)); ok = !blocked(p); }
        pos = ok ? p : v.pos; vel = on ? V(0, 0, 0) : v.vel * .7f; if (len(vel) > 55) vel = vel * (55 / len(vel)); ground = false; who = 0; lean = V(0, 0, 0); yaw = wrapAngle(v.yaw + camYaw); pitch = 0; veh[cur].mesh = -1; cur = -1; mode = FOOT; if (pos.y > 20) flew = true; webbed = chute = false; rid = RideId(); ev.push_back(E_DOOR);
    }
    bool cabHere(int i) const { return !(mode == RIDE && rid.kind == R_OWN && !rid.i && (i == cabFrom || i == cabTo)); }
    int fare(int a, int b) const { return 4 + (int)(len(sky.stops[a].p - sky.stops[b].p) / 400); }
    void hire(float dt, const Input& in) { // where to?
        const int n = (int)sky.stops.size(); if (len(sky.stops[hail].p - pos) > 9 || in.back) { hail = -1; return; } const int d = (in.z < -.1f || in.x > .1f) - (in.z > .1f || in.x < -.1f); int m = -(int)in.wheel; if (!d) hailRep = 0, held = 0; else if (hailRep <= 0) m += d, hailRep = held++ ? .11f : .32f; else hailRep -= dt;
        for (; m; m += m > 0 ? -1 : 1) { do hailPick = (hailPick + (m > 0 ? 1 : n - 1)) % n; while (hailPick == hail); ev.push_back(E_UI); } if (!in.use && !in.enter) return;
        const int f = fare(hail, hailPick); if (money < f) { say("THE FARE IS $" + std::to_string(f), 2); ev.push_back(E_NOPE); return; } if (!sky.route(sky.stops[hail].p, sky.stops[hailPick].p)) { say("NO WAY THROUGH TODAY", 3); ev.push_back(E_NOPE); return; }
        money -= f; cabFrom = hail; cabTo = hailPick; leg = "TO " + sky.stops[hailPick].name; RideId id; id.kind = R_OWN; id.start = t; board(id); say(leg, 4);
    }
    void hailAt(int i) { hail = i; const int n = (int)sky.stops.size(); hailPick = (i + 1) % n; hailRep = .3f; const Spot* s = have ? &job.b : offer.empty() ? 0 : &offer[0].a; if (!s) return; float bd = 1e9f; for (int k = 0; k < n; k++) { const float d = len(sky.stops[k].p - spotAt(*s)); if (k != i && d < bd) bd = d, hailPick = k; } } // the one closest to where there is something to do
    bool tourHere() const { return sky.fly[4].size() > 2 && !(mode == RIDE && rid.kind == R_OWN && rid.i); }

    // ---- beginning
    void begin() {
        rid = snag = RideId(); hail = -1; room = 0; cabK = -1; gateT = 0; trip = Trip(); C.gate = City::Gate(); web = zip = cling = webbed = false; webT = 1;
        hoists.assign(C.bld.size(), Hoist()); glass.assign(C.bld.size(), 0); for (const Lift& l : C.lift) glass[l.bld] = 1;
        C.tick(t, 1); T.start(C, 5200); sweep(); veh.clear(); cur = -1; mode = FOOT; have = carry = chute = false; vel = V(0, 0, 0); weather(0); C.tick(t, wind * swayK);
        const float z = (C.strad0 + 7) * CELL; pos = V((HC + 1) * CELL + 8.5f, .25f, z + 40); // a few blocks south of the one that stands over the road
        yaw = -.35f; pitch = .32f; who = 0; lean = V(0, 0, 0); flew = false; zone = -1;
        if (blocked(pos)) unstick();
        if (seen.size() != C.bld.size()) seen.assign(C.bld.size(), 0);
        crown.assign(C.bld.size(), 0); for (const Spot& s : C.spot) if (s.bld && s.kind == 1) crown[s.bld] = tmax(crown[s.bld], s.p.y); // as high as a lift goes
        for (size_t i = 1; i < C.bld.size(); i++) { const int z_ = C.bld[i].size; if (!glass[i] && ((z_ >= 1 && z_ <= 3) || z_ == 5) && hoist((int)i).state == 1) crown[i] = hoists[i].r.y; }
        if (!done && !found()) say("EVERY LIT DOOR IS OPEN", 8);
        stand.clear(); for (const Pad& p : C.pad) for (const Spot& s : C.spot) if (s.kind == 1 && s.bld == p.bld && fabsf(s.p.y - p.p.y) < 1) { wait(p.p, p.bld, stand.size() % 4 == 2 ? M_FLYCAR : M_HELI, (stand.size() * 7 % 4) * PI / 2); break; }
        for (const City::Strip& s : C.sky2) { for (float q : { s.z0 + 90, (s.z0 + s.z1) / 2 + 130, s.z1 - 70 }) wait(V(s.x + 30, C.skyY, q), 0, M_HELI, PI / 2); wait(V(s.x + 27, C.skyY, s.z0 + 118), 0, M_JET, -PI / 2); wait(V(s.x + 30, C.skyY, s.z1 - 92), 0, M_FLYCAR, -PI / 2); }
        for (int k = 0; k < 3; k++) wait(V(AIR_X + 330 + 26 * k, .25f, JX * CELL + 560), 0, M_HELI, 0); for (int k = 0; k < 2; k++) wait(V(AIR_X + 480, .25f, JX * CELL - 560 + 30 * k), 0, M_JET, PI / 2), wait(V(AIR_X + 420 + 9 * k, .25f, JX * CELL + 560), 0, k ? M_BIKE : M_FLYCAR, 0);
        for (int i = HC; i < HC + 2; i++) for (int j = C.strad0 + 6; j < C.strad0 + 8; j++) { std::vector<Prop>& q = C.prop[j][i]; q.erase(std::remove_if(q.begin(), q.end(), [&](const Prop& p) { return (p.mesh == P_SHELTER || p.mesh == P_CART || p.mesh == P_PLANTER || (p.mesh >= P_TREE && p.mesh <= P_TREE_C)) && fabsf(p.x - pos.x) < 12 && p.z < z + 60 && p.z > z - 40; }), q.end()); } // a clear view to begin with
        offers();
    }
    void wait(vec3 p, int b, int mesh, float yaw_) { static const u32 K[] = { 0x2a5a8a, 0xd8d6cc, 0x9c2f22, 0x31503c, 0x20242a }, J[] = { 0xc8ccd0, 0x4a5560, 0x7a8088 }; const u32 n = (u32)stand.size(); Stand h = { p, b, -1e9, mesh, yaw_, mesh == M_HELI ? K[n % 5] : mesh == M_JET ? J[n % 3] : carTint(M_SUPER, hs(n)) }; stand.push_back(h); }
    void unstick() { for (float d = 1; d < 60; d += 1) for (int k = 0; k < 12; k++) { vec3 p = pos + V(cosf(k * .5236f) * d, .3f, sinf(k * .5236f) * d); if (!blocked(p)) { pos = p; return; } } }
    void offers() {
        offer.clear();
        static const char* const W[] = { "A LEGAL ENVELOPE", "NOODLES, STILL HOT", "A WEDDING CAKE", "ONE SHOE", "BLOOD SAMPLES", "A CAT IN A BOX", "ELEVATOR PARTS", "SPARE KEYS", "A TUBA", "TWELVE EGGS", "A HARD DRIVE", "WINDOW CLEANER", "A BIRTHDAY CARD", "FRESH BREAD", "A FERN", "BATTERIES" };
        for (int n = 0; n < 400 && offer.size() < 3; n++) {
            Job j; const int k = (int)offer.size();
            auto any = [&] { return C.spot[(size_t)(rnd01(r) * (C.spot.size() - .01f))]; };
            j.a = any(); j.b = any(); // one along the streets, one up a tower, one from wherever
            if (k == 1 && n % 2) inner(j.b, j.a.p, 1500); if (k == 2) { if (n % 3 == 1) inner(j.a, pos, 600); if (n % 3) inner(j.b, j.a.p, 1500); } // someone's desk
            const float da = len(flat(j.a.p - pos)), dd = len(flat(j.a.p - j.b.p));
            if (n < 300 && (da > 700 || dd < 250 || dd > 2200)) continue;
            if (j.a.bld == j.b.bld && j.a.bld) continue;
            if (k == 0 && (j.a.kind || j.b.kind)) continue;
            if (k == 1 && (j.a.kind || (j.b.kind != 1 && j.b.kind != 3))) { if (n < 330) continue; }
            if (k == 2 && !j.b.kind) continue;
            if (!has(1) && (!reach(j.a) || !reach(j.b))) continue; // nothing one could not get to
            if (j.a.kind == 0 && blocked(j.a.p + V(0, .05f, 0))) continue;
            if (j.b.kind == 0 && blocked(j.b.p + V(0, .05f, 0))) continue;
            const float up_ = fabsf(j.b.p.y - j.a.p.y); j.pay = floorf(18 + dd * .035f + up_ * .055f + (j.a.kind ? 25 : 0)); j.par = 50 + dd / 9 + up_ / 14 + (j.a.kind ? 60 : 0) + (j.b.kind ? 40 : 0);
            j.what = W[(int)(rnd01(r) * 15.99f)]; j.from = spotName(j.a); j.to = spotName(j.b); offer.push_back(j);
        }
    }

    // ---- standing on something that sways: go where it goes
    void ride(vec3& p, int w, vec3& before) { const vec3 o = C.off(w, p.y); if (w) p += o - before; before = o; }
    void attach(vec3 p, int w, int& to, vec3& before) { to = w; before = C.off(w, p.y); }

    void lifts(float dt, const Input& in) {
        inLift = -1;
        for (size_t i = 0; i < C.lift.size(); i++) {
            Lift& l = C.lift[i]; const float a = l.vmax / 4.5f, d = l.stop[l.to] - l.y; const float vm = l.vmax * (1 + .35f * lv(3));
            const vec3 c = cab((int)i); bool in_ = mode == FOOT && fabsf(pos.x - c.x) < 2.1f && fabsf(pos.z - c.z) < 1.9f && pos.y > l.y - .3f && pos.y < l.y + 1.5f;
            if (aboard == (int)i) { if (mode != FOOT || len(pos - c) > 8 || fabsf(d) <= .01f) aboard = -1; else in_ = true; } // nobody falls out of one that moves, however much the tower leans
            if (in_ && fabsf(d) > .01f) { aboard = (int)i; pos.x = clampf(pos.x, c.x - 1.6f, c.x + 1.6f); pos.z = clampf(pos.z, c.z - 1.35f, c.z + 1.35f); }
            if (in_) inLift = (int)i;
            if (fabsf(d) > .01f) {
                const float want = tmin(vm, sqrtf(2 * a * fabsf(d)) + .05f) * (d > 0 ? 1 : -1); l.v = toward(l.v, want, a * dt * (fabsf(want) < fabsf(l.v) ? 3 : 1)); float s = l.v * dt; if (fabsf(s) >= fabsf(d)) { s = d; l.v = 0; if (in_) ev.push_back(E_DING); }
                if (d > 0 && s < 0) s = 0; l.y += s; if (fabsf(l.stop[l.to] - l.y) < .012f) l.y = l.stop[l.to], l.v = 0;
                if (in_) { pos.y = l.y; vel.y = 0; ground = true; }
            }
            if (in_ && atStop(l) >= 0) { if (in.use && l.to + 1 < (int)l.stop.size()) l.to++, ev.push_back(E_DOOR); else if ((in.back || (in.use && l.to + 1 == (int)l.stop.size())) && l.to > 0) l.to = in.back ? l.to - 1 : 0, ev.push_back(E_DOOR); }
        }
    }
    int liftNear(int& stop) const { // one that could be called from here
        for (size_t i = 0; i < C.lift.size(); i++) { const Lift& l = C.lift[i]; if (fabsf(pos.x - l.x) > 34 || fabsf(pos.z - l.z) > 34) continue; for (size_t k = 0; k < l.stop.size(); k++) { const vec3 p = V(l.x, l.stop[k], l.z) + C.off(l.bld, l.stop[k]); if (fabsf(p.y - pos.y) < 3 && fabsf(p.x - pos.x) < 6 && fabsf(p.z - pos.z) < 8 && l.to != (int)k) { stop = (int)k; return (int)i; } } }
        return -1;
    }

    // ---- on foot
    void foot(float dt, const Input& in) {
        yaw = wrapAngle(yaw + in.dyaw); pitch = clampf(pitch + in.dpitch, -1.54f, 1.54f); threads(dt, in); if (zip && snag.kind >= 0) { tow(dt, in); return; } if (cling) { climb(dt, in); return; }
        if (who && ground) ride(pos, who, lean); else if (inLift >= 0) { vec3 b = liftLean; const vec3 o = C.off(C.lift[inLift].bld, C.lift[inLift].y); if (liftWas == inLift) pos += V(o.x - b.x, 0, o.z - b.z); liftLean = o; }
        liftWas = inLift; if (inLift >= 0) liftLean = C.off(C.lift[inLift].bld, C.lift[inLift].y);
        const vec3 f = dirFrom(yaw, 0), rt = cross(f, UP); vec3 w = f * in.z + rt * in.x; if (len(w) > 1) w = norm(w);
        const float sp = (in.run ? 9.5f : 4.8f) * (1 + .22f * lv(0));
        vec3 pull = V(0, 0, 0);
        if (web) { pull = swing(dt, w); if (in.jump && web) letGo(9), ev.push_back(E_STEP); }
        else if (zip) { zipT += dt; const vec3 d = webEnd() + webN * .5f - V(0, webN.y > .5f ? 0.f : 1.1f, 0) - pos; const float L = len(d); if (L < 1 || zipT > zipD / 50 + .7f || zipStall > .1f || in.jump) { zip = false; webT = 0; if (in.jump) vel = vel * .7f + UP * 6; else if (webN.y > .5f) vel = V(0, 0, 0); else if (!mantle(pos, webN) && wallAt(pos, webN, 2) < 2) { const vec3 v = webN; stick(v); return; } else vel = vel * .3f; } else vel = d * (tmin(52.f, 14 + zipT * 180) / L); }
        else if (chute) { const vec3 g = f * (11 + 5 * in.z) + rt * (in.x * 3); const float k = smooth(0, 3000, pos.y) * wind * 3; vel = mix(V(g.x + k * sinf((float)t * .3f), in.z > 0 ? -6.5f : in.z < 0 ? -3.2f : -4.6f, g.z + k * cosf((float)t * .23f)), vel, expf(-2 * dt)); if (in.jump) chute = false; }
        else { const float k = ground ? 14 : 1.6f, hs_ = len(flat(vel)); if (!ground && webbed && hs_ > sp) { vel += w * (11 * dt); const float q = len(flat(vel)), c = tmin(q, hs_ * (1 - .04f * dt)) / tmax(q, .01f); vel.x *= c; vel.z *= c; } else { vel.x = damp(vel.x, w.x * sp, k, dt); vel.z = damp(vel.z, w.z * sp, k, dt); } vel.y = tmax(vel.y - 20 * dt, -62.0f); if (ground && in.jump) { vel.y = 7.4f; ground = false; ev.push_back(E_STEP); } else if (!ground && in.jump && vel.y < -4) { chute = true; ev.push_back(E_CHUTE); } }
        vec3 m = vel * dt + pull; const vec3 from_ = pos, v0 = vel; const float go = len(m); const int n = tmax(1, (int)ceilf(tmax(tmax(fabsf(m.x), fabsf(m.z)), fabsf(m.y)) / .20f)); m = m * (1.0f / n); const float fall = vel.y; bool was = ground; ground = false;
        for (int i = 0; i < n; i++) {
            for (int a = 0; a < 2; a++) { // sideways, and up steps of half a meter
                vec3 p = pos; (a ? p.z : p.x) += a ? m.z : m.x; if (!blocked(p)) { pos = p; continue; }
                bool ok = false; if (was || chute || web || zip) for (float h = .26f; h < .6f && !ok; h += .25f) { vec3 q = p; q.y += h; if (!blocked(q)) { pos = q; pos.y -= 0; ok = true; } }
                if (!ok) (a ? vel.z : vel.x) = 0;
            }
            vec3 p = pos; p.y += m.y;
            if (m.y > 0) { if (blocked(p)) vel.y = 0; else pos = p; }
            else { int w_ = 0; if (footing(p, &w_)) { // set down on top of the voxel
                    float y = floorf((p.y - .04f) * 4) / 4 + .25f; if (cabUnder(p)) y = cabFloor; if (y > pos.y + .05f) y = pos.y; pos.y = y; ground = true; vel.y = 0; attach(pos, w_, who, lean); break; } pos = p; }
        }
        if (zip) zipStall = len(pos - from_) < go * .25f ? zipStall + dt : 0;
        if (web) { webStall = webT > .3f && len(pos - from_) < 3 * dt ? webStall + dt : 0; if (webStall > .35f) { webStall = 0; letGo(3); const vec3 b = dirFrom(yaw, 0); if (blocked(pos + b * .4f)) vel += b * -5.f; } } // hangs still
        if (!ground && !zip && !chute && !room && in.z > 0 && !in.down && (vel.x != v0.x || vel.z != v0.z)) { const vec3 wn = facing(f); if (dot(f, wn) < -.55f && wallAt(pos, wn, .3f) < .3f && tall(wn)) { const float v = clampf(len(flat(v0)) * .6f + tmax(0.f, v0.y), 0, 26); stick(wn); wallV = v; return; } } // up the wall one ran into
        if (was && !ground && vel.y <= 0 && !chute && !web && !zip) { vec3 p = pos; for (float h = .05f; h < .55f; h += .05f) { p.y = pos.y - h; int w_ = 0; if (footing(p, &w_)) { pos.y = cabUnder(p) ? cabFloor : floorf((p.y - .04f) * 4) / 4 + .25f; ground = true; vel.y = 0; attach(pos, w_, who, lean); break; } } }
        if (ground) { if (!was && fall < -3) ev.push_back(E_LAND); if (!was && !chute && !webbed && fall < -21) { hurt("YOU FELL. IT IS A LONG WAY DOWN HERE"); return; } chute = false; if (!web && !zip) webbed = false; stepT += len(flat(vel)) * dt; if (stepT > (in.run ? 2.4f : 1.7f)) stepT = 0, ev.push_back(E_STEP); }
        if (blocked(pos)) { stuck += dt; if (stuck > .25f) { pos.y += .25f; stuck = 0; } } else stuck = 0;
    }
    float stuck = 0; int liftWas = -1, aboard = -1; vec3 liftLean = { 0, 0, 0 }; float cabFloor = 0;
    bool cabUnder(vec3 p) { for (size_t i = 0; i < C.lift.size(); i++) { const Lift& l = C.lift[i]; if (fabsf(p.x - l.x) > 24 || fabsf(p.z - l.z) > 24) continue; const vec3 c = cab((int)i); if (fabsf(p.x - c.x) < 2.5f && fabsf(p.z - c.z) < 2.25f && fabsf(p.y - l.y) < .5f) { cabFloor = l.y; return true; } } return false; }
    void hurt(const char* why) { // wake up on the nearest sidewalk
        ev.push_back(E_CRASH); say(why, 6); money = tmax(0, money - 25); mode = FOOT; cur = -1; chute = web = zip = cling = webbed = false; room = 0; hail = -1; rid = snag = RideId(); trip = Trip(); vel = V(0, 0, 0); hp = 1;
        const Spot* b = 0; for (const Spot& s : C.spot) if (!s.kind && (!b || len(flat(s.p - pos)) < len(flat(b->p - pos)))) b = &s;
        if (b) pos = b->p; pos.y = .25f; who = 0; lean = V(0, 0, 0); pitch = 0; blink = 1; if (blocked(pos)) unstick(); if (carry) { have = carry = false; offers(); }
    }
    float blink = 0;

    // ---- driving
    bool shell(const Veh& v, vec3 p, float yaw_, vec3* at = 0) const { // does the body touch anything?
        const bool big = v.mesh == M_BUS || v.mesh == M_TRUCK; const float L = big ? 5.6f : 2.2f, W = big ? 1.2f : .92f;
        for (int y = 0; y < 2; y++) for (int k = 0; k < 10; k++) { static const float U[10][2] = { { -1, -1 }, { 0, -1 }, { 1, -1 }, { -1, -.4f }, { 1, -.4f }, { -1, .4f }, { 1, .4f }, { -1, 1 }, { 0, 1 }, { 1, 1 } }; const vec3 q = p + rotY(V(U[k][0] * W, .72f + .5f * y, U[k][1] * L), yaw_); if (C.solidAt(q)) { if (at) *at = q; return true; } }
        return false;
    }
    void drive(Veh& v, float dt, const Input& in, bool own) {
        const vec3 f = dirFrom(v.yaw, 0), rt = cross(f, UP); if (v.who && v.down) ride(v.pos, v.who, v.lean);
        float a = dot(v.vel, f), s = dot(v.vel, rt); const bool bike = v.mesh == M_BIKE, fast = v.mesh == M_SUPER; const float top = (v.mesh == M_BUS ? 26 : fast ? 108 : bike ? 74 : v.mesh == M_SPORT || v.mesh == M_FLYCAR ? 64 : v.mesh == M_TRUCK ? 30 : 46) * (1 + .15f * lv(1)), pow_ = (fast ? 29 : bike ? 21 : v.mesh == M_SPORT || v.mesh == M_FLYCAR ? 13 : 8.5f) * (1 + .2f * lv(1)); const bool hand = own && in.up && !bike && v.mesh != M_FLYCAR;
        if (bike && own && in.jump && v.down) v.vel.y = 13, v.down = false, ev.push_back(E_WEB); // it leaps
        if (v.down) {
            const float g = own ? in.z : 0; if (g > 0) a += (a < 0 ? 20 : pow_ * (1 - tmax(0.0f, a) / top)) * g * dt; else if (g < 0) a += (a > .5f ? -19 : -6 * (1 + a / 11)) * dt * -g; a -= a * (own ? .05f + (g == 0 ? .22f : 0) : 1.2f) * dt; if (g == 0 && fabsf(a) < .2f) a = 0; if (hand) a = toward(a, 0, 7 * dt);
            s *= expf(-(hand ? 1.5f : 7.5f) * dt); v.steer = damp(v.steer, own ? in.x : 0, 9, dt); const float grip = tmin(fabsf(a) / 5.5f, 1.0f) * 1.0f / (1 + fabsf(a) / 30); v.yaw = wrapAngle(v.yaw + v.steer * (hand ? 2.6f : 1.9f) * grip * (a < 0 ? -1 : 1) * dt);
            v.vel = f * a + rt * s + V(0, v.vel.y, 0);
        }
        vec3 m = V(v.vel.x, 0, v.vel.z) * dt; const int n = tmax(1, (int)ceilf(len(m) / .4f)); m = m * (1.0f / n); const bool stuck_ = shell(v, v.pos, v.yaw);
        for (int i = 0; i < n; i++) {
            vec3 p = v.pos + m; if (stuck_ || !shell(v, p, v.yaw)) { v.pos = p; continue; }
            vec3 px = v.pos + V(m.x, 0, 0), pz = v.pos + V(0, 0, m.z); const float hit = len(flat(v.vel)); vec3 was = v.vel;
            if (!shell(v, px, v.yaw)) v.pos = px, v.vel.z *= -.2f, m.z = 0; else if (!shell(v, pz, v.yaw)) v.pos = pz, v.vel.x *= -.2f, m.x = 0; else { v.vel = V(-v.vel.x * .3f, v.vel.y, -v.vel.z * .3f); m = V(0, 0, 0); }
            const float d = len(was - v.vel); if (own && d > 5) { ev.push_back(E_CRASH); bump(d / 60); } (void)hit;
        }
        if (stuck_ && own) v.pos.y += .5f * dt;
        // four wheels look for the ground
        float y[4], sum = 0; int on = 0, w = 0; const float L = v.mesh == M_BUS ? 3.6f : 1.4f; for (int k = 0; k < 4; k++) { const vec3 q = v.pos + rotY(V(k & 1 ? .8f : -.8f, 0, k & 2 ? L : -L), v.yaw); int w_ = 0; y[k] = C.floorAt(q.x, q.z, v.pos.y + .75f, 1.3f, &w_); if (y[k] > -1e8f) sum += y[k], on++, w = w_; }
        if (on >= 2 && v.vel.y < 2) {
            for (float& q : y) if (q < -1e8f) q = sum / on; const float h = sum / on, was = v.vel.y; if (!v.down && was < (bike ? -24 : -9) && own) { ev.push_back(E_CRASH); bump(-was / 50); if (was < -30) { hurt("THE CAR DID NOT SURVIVE THAT"); return; } }
            v.pos.y = v.pos.y > h + .3f && !v.down ? h : damp(v.pos.y, h, 16, dt); v.vel.y = 0; v.down = true; if (w != v.who) attach(v.pos, w, v.who, v.lean); v.pitch = damp(v.pitch, atanf((y[0] + y[1] - y[2] - y[3]) / (4 * L)), 10, dt); v.roll = damp(v.roll, atanf((y[1] + y[3] - y[0] - y[2]) / 3.2f) + v.steer * tmin(fabsf(a), 20.f) * .0035f, 10, dt);
        } else { v.down = false; v.who = 0; v.vel.y -= 20 * dt; v.vel.y = tmax(v.vel.y, -70.f); float d = -v.vel.y * dt; const float g = C.floorAt(v.pos.x, v.pos.z, v.pos.y + .3f, d + .5f); if (g > -1e8f && d > 0 && v.pos.y - d < g) v.pos.y = g + .01f; else v.pos.y -= d; v.pitch = damp(v.pitch, -.25f, .6f, dt); }
        if (own) for (auto& c : T.car) push(v, c.pos, c.yaw, 2.2f, &c.v); // others are in the way too
        if (own) for (auto& f : T.flow) for (auto& c : f.q) if (fabsf(c.pos.z - v.pos.z) < 14 && fabsf(c.pos.x - v.pos.x) < 14) push(v, c.pos, c.yaw, halfLen(c.mesh), &c.v);
        if (own) { const int i = ifloor(v.pos.x / CELL), j = ifloor(v.pos.z / CELL); for (int b = j; b <= j + 1; b++) for (int q = i; q <= i + 1; q++) if (q >= 0 && b >= 0 && q < GX && b < GZ) for (auto& c : T.parked[b][q]) if (c.mesh >= 0) push(v, c.pos, c.yaw, 2.2f, 0); }
    }
    void push(Veh& v, vec3 p, float yaw_, float half_, float* speed) {
        const vec3 d = v.pos - p; if (fabsf(d.x) > 12 || fabsf(d.z) > 12 || fabsf(d.y) > 2.2f) return; const vec3 q = rotY(d, -yaw_); const float ox = 1.9f - fabsf(q.x), oz = half_ + 1.8f - fabsf(q.z); if (ox <= 0 || oz <= 0) return;
        const vec3 n = rotY(ox < oz ? V(q.x > 0 ? 1.f : -1.f, 0, 0) : V(0, 0, q.z > 0 ? 1.f : -1.f), yaw_); v.pos += n * tmin(ox, oz); const float in = -dot(v.vel, n); if (in > 0) { v.vel += n * (in * 1.25f); if (in > 5) ev.push_back(E_CRASH), bump(in / 70); } if (speed) *speed *= .5f;
    }
    void bump(float d) { hp = tmax(0.0f, hp - d); if (carry) fragile = tmax(.4f, fragile - d * .8f); }

    // ---- flying
    vec3 gust(vec3 p) const { const float k = wind * smooth(60, 3500, p.y); const float a = (float)t; return V(sinf(a * .7f + p.y * .002f) + sinf(a * 1.9f) * .5f, sinf(a * 1.3f) * .4f, cosf(a * .6f + p.y * .0017f) + sinf(a * 2.3f) * .4f) * (k * 4.5f); }
    bool hull(vec3 p, float yaw_, bool rotor) const {
        static const float B[][3] = { { 0, 1.5f, -2.6f }, { -.9f, 1.4f, -1.2f }, { .9f, 1.4f, -1.2f }, { -.9f, 1.4f, 1 }, { .9f, 1.4f, 1 }, { 0, 1.9f, 4 }, { 0, 2, 7.6f }, { -1, .5f, -1.8f }, { 1, .5f, -1.8f }, { -1, .5f, 2 }, { 1, .5f, 2 }, { 0, 3.3f, 0 } };
        for (auto& b : B) if (C.solidAt(p + rotY(V(b[0], b[1], b[2]), yaw_))) return true;
        if (rotor) for (int k = 0; k < 8; k++) if (C.solidAt(p + V(cosf(k * PI / 4) * 5, 3.3f, sinf(k * PI / 4) * 5))) return true;
        return false;
    }
    bool hits(const Veh& v, vec3 p, bool rotor) const { // does any of it touch anything?
        static const float F[][3] = { { -1.4f, .5f, -2.4f }, { 1.4f, .5f, -2.4f }, { -1.6f, .9f, -1.2f }, { 1.6f, .9f, -1.2f }, { -1.6f, .9f, 1.2f }, { 1.6f, .9f, 1.2f }, { -1.4f, .5f, 2.4f }, { 1.4f, .5f, 2.4f }, { 0, 1.5f, .2f }, { 0, .6f, -2.5f }, { 0, .8f, 2.5f } };
        static const float J[][3] = { { 0, 2.1f, -7.6f }, { 0, 2.1f, -5 }, { 0, 3.2f, -3.6f }, { -1.5f, 2, -2 }, { 1.5f, 2, -2 }, { -3, 2.1f, 1 }, { 3, 2.1f, 1 }, { -5.2f, 2.1f, 4.4f }, { 5.2f, 2.1f, 4.4f }, { -3, 2.1f, 5 }, { 3, 2.1f, 5 }, { 0, 2.1f, 6.8f }, { -1.7f, 4, 5.8f }, { 1.7f, 4, 5.8f }, { 0, 1.5f, 1 } };
        if (v.heli()) return hull(p, v.yaw, rotor); if (v.mesh == M_FLYCAR) { for (auto& b : F) if (C.solidAt(p + rotY(V(b[0], b[1], b[2]), v.yaw))) return true; return false; }
        const vec3 c = V(0, 2.1f, 0); for (auto& b : J) if (C.solidAt(p + c + turned(V(b[0], b[1], b[2]) - c, v.yaw, v.pitch, v.roll))) return true; return false;
    }
    bool fits(const Veh& v, vec3 p) const { // could it stand here, and leave again?
        if (!v.wings()) return !shell(v, p, v.yaw); if (hits(v, p, true) || !C.clearAbove(p + V(0, 5, 0), 40)) return false; const float a = v.jet() ? 2.f : 1.2f, l = v.jet() ? 4.f : 1.5f; for (int k = 0; k < 4; k++) { const vec3 q = p + rotY(V(k & 1 ? a : -a, 0, k & 2 ? l : -l), v.yaw); if (C.floorAt(q.x, q.z, p.y + .3f, .6f) < -1e8f) return false; } return true;
    }
    // The jet. The nose follows the mouse as fast as it can. With speed the wings carry it, without it hangs on its engines, so it can start from a runway or from a roof
    void soar(Veh& v, float dt, const Input& in, bool own) {
        if (v.who && v.down) carry_(v); v.spin = toward(v.spin, own ? 1.f : 0.f, dt * (own ? .8f : .3f)); v.burn = own && in.run && in.z > 0 && v.spin > .6f;
        if (!own) { v.air = 0; if (v.down) { v.vel = V(0, 0, 0); v.pitch = damp(v.pitch, 0, 6, dt); v.roll = damp(v.roll, 0, 6, dt); return; } v.vel.y -= 14 * dt; v.pitch = damp(v.pitch, -.7f, .5f, dt); v.pos += v.vel * dt; if (hits(v, v.pos, false) || v.pos.y < 0) { v.mesh = -1; ev.push_back(E_CRASH); } return; }
        const float top = (in.run ? 520 : 300) * (1 + .1f * lv(2)), was = v.air; float& a = v.air; const bool ready = v.spin > .6f;
        if (in.z > 0 && ready) a += a < top ? (in.run ? 95 : 48) * (1 - .8f * a / top) * dt : -30 * dt; else if (in.z < 0) a = toward(a, v.down ? -4.f : -9.f, (a > 0 ? 60 : 6) * dt); else a -= a * (v.down ? .16f : .012f) * dt;
        if (was < 343 && a >= 343) ev.push_back(E_BOOM); const float lifted = smooth(28, 72, a); v.aimY = wrapAngle(v.aimY + in.dyaw + (lifted > .3f || v.down ? in.x * .9f * dt : 0)); v.aimP = clampf(v.aimP + in.dpitch, -1.35f, 1.35f);
        const float turn = v.down ? .15f + .8f * tmin(1.f, fabsf(a) / 5) : 1.35f; v.rate = damp(v.rate, clampf(wrapAngle(v.aimY - v.yaw) * 3.2f, -turn, turn), 6, dt); v.yaw = wrapAngle(v.yaw + v.rate * dt); if (!v.down) a -= fabsf(v.rate) * a * .10f * dt;
        if (v.down) {
            v.pitch = damp(v.pitch, a > 58 ? clampf(v.aimP, 0, .22f) : 0, 3, dt); v.roll = damp(v.roll, 0, 6, dt); const bool hop = in.up && ready, wing = a > 66 && v.pitch > .04f; if (hop || wing) { v.down = false; v.who = 0; v.vel = dirFrom(v.yaw, v.pitch) * a + UP * (hop ? 5.f : 3.f); v.pos.y += .05f; }
            else { vec3 m = dirFrom(v.yaw, 0) * (a * dt); const int n = tmax(1, (int)ceilf(len(m) / .8f)); m = m * (1.f / n); for (int i = 0; i < n; i++) { const vec3 p = v.pos + m; if (hits(v, p, false) && !hits(v, v.pos, false)) { crashed(v, fabsf(a)); a *= -.2f; break; } v.pos = p; } int w = 0; const float y = C.floorAt(v.pos.x, v.pos.z, v.pos.y + .6f, 1.3f, &w); if (y < -1e8f) v.down = false, v.vel = dirFrom(v.yaw, 0) * a; else { v.pos.y = damp(v.pos.y, y, 14, dt); v.vel = dirFrom(v.yaw, 0) * a; if (w != v.who) attach(v.pos, w, v.who, v.lean); } }
        } else {
            v.pitch += clampf((v.aimP - v.pitch) * 3.2f, -1.15f, 1.15f) * dt; v.roll = damp(v.roll, clampf(-v.rate * 1.05f, -1.3f, 1.3f) * lifted - in.x * .25f * (1 - lifted), 4, dt); const vec3 f = dirFrom(v.yaw, v.pitch), rt = cross(dirFrom(v.yaw, 0), UP);
            const vec3 want = f * a + UP * ((in.up ? 30.f : in.down ? -sink(v, 45) : 0.f) * (1 - .7f * lifted)) + rt * (in.x * 15 * (1 - lifted)) + gust(v.pos) * .5f; v.vel = mix(want, v.vel, expf(-(1.8f + 2.4f * lifted) * dt));
            vec3 m = v.vel * dt; const int n = tmax(1, (int)ceilf(len(m) / .8f)); m = m * (1.f / n); const bool in_ = hits(v, v.pos, false);
            for (int i = 0; i < n; i++) {
                vec3 p = v.pos + m; int w = 0; const float y = m.y <= 0 ? C.floorAt(p.x, p.z, v.pos.y + .5f, .5f - m.y + .02f, &w) : -1e9f;
                if (y > -1e8f && p.y <= y + .01f) { const float s = -v.vel.y; if (s > 16 || (a > 40 && (fabsf(v.roll) > .7f || v.pitch < -.30f)) || a > 150) { crashed(v, 200); break; } if (s > 9) bump((s - 8) / 40), ev.push_back(E_CRASH); else ev.push_back(E_LAND); v.pos = V(p.x, y, p.z); v.down = true; v.vel = flat(v.vel); attach(v.pos, w, v.who, v.lean); break; }
                if (in_ || !hits(v, p, false)) { v.pos = p; continue; }
                const float s = len(v.vel); v.vel = v.vel * -.4f; crashed(v, s); a = 0; break;
            }
            const float X0 = -9000, X1 = CITY_X + 9000, Z0 = -9000, Z1 = CITY_Z + 9000; const vec3 q = v.pos; v.pos.x = clampf(q.x, X0, X1); v.pos.z = clampf(q.z, Z0, Z1); v.pos.y = tmin(q.y, 9500.f); if (len(flat(v.pos - q)) > .01f) { v.aimY = yawOf(V(CITY_X / 2, 0, CITY_Z / 2) - v.pos); if (msgT <= 0) say("NOTHING OUT HERE. BACK TO THE CITY", 3); }
        }
        if (hp <= 0) { v.mesh = -1; hurt("YOU LOST THE JET"); }
    }
    void crashed(Veh& v, float s) { (void)v; if (s < 2) return; ev.push_back(E_CRASH); bump(s < 16 ? s / 60 : 2); }
    void carry_(Veh& v) { ride(v.pos, v.who, v.lean); }
    void sweep() { for (const Sky::Stop& s : sky.stops) { const int i = ifloor(s.p.x / CELL), j = ifloor(s.p.z / CELL); for (int b = tmax(0, j - 1); b <= tmin(GZ - 1, j + 1); b++) for (int a = tmax(0, i - 1); a <= tmin(GX - 1, i + 1); a++) for (Parked& p : T.parked[b][a]) if (len(p.pos - s.p) < 9) p.mesh = -1; } } // nobody parks where air taxis stand
    float sink(const Veh& v, float most) const { const float y = C.floorAt(v.pos.x, v.pos.z, v.pos.y + .3f, 60); return y < -1e8f ? most : tmin(most, 3 + .4f * tmax(0.f, v.pos.y - y)); } // how fast it may come down here: gently, close to a floor
    void fly(Veh& v, float dt, const Input& in, bool own) {
        const bool fc = v.mesh == M_FLYCAR; if (v.who && v.down) carry_(v);
        v.spin = toward(v.spin, own ? 1.f : 0.f, dt * (own ? .9f : .35f)); v.turn = fmodf(v.turn + v.spin * 34 * dt, 2 * PI);
        const vec3 f = dirFrom(v.yaw, 0), rt = cross(f, UP); const float boost = (1 + .22f * lv(2)) * (own && in.run ? 1.55f : 1); float lift = own ? (in.up ? 1.f : 0) - (in.down ? 1.f : 0) : -1.f;
        if (v.down && (lift <= 0 || v.spin < .7f)) { v.vel = V(0, 0, 0); v.pitch = damp(v.pitch, 0, 6, dt); v.roll = damp(v.roll, 0, 6, dt); return; }
        const float F = fc ? 100.f : 62.f; const vec3 g = own ? gust(v.pos) : V(0, 0, 0), want = (own ? f * (in.z * (in.z > 0 ? F : 26)) + rt * (in.x * 28) : V(0, 0, 0)) * boost + V(0, lift > 0 ? 34 * boost : lift < 0 ? (fc && own ? -sink(v, 40) : -26.f) : 0, 0) + g; v.vel = mix(want, v.vel, expf(-(own ? .95f : .5f) * dt)); v.vel.y = damp(v.vel.y, want.y, .9f, dt); if (!own) v.vel.y = tmax(v.vel.y - 6 * dt, -20.f);
        v.pitch = damp(v.pitch, own ? -in.z * (fc ? .12f : .30f) + (dot(v.vel, f) - F * in.z) * (fc ? -.0015f : .002f) : 0, 2.6f, dt); v.roll = damp(v.roll, own ? -in.x * .32f - clampf(yawV * .16f, -.4f, .4f) : 0, 2.8f, dt);
        vec3 m = v.vel * dt; const int n = tmax(1, (int)ceilf(len(m) / .35f)); m = m * (1.0f / n); const bool in_ = hits(v, v.pos, false); v.down = false;
        for (int i = 0; i < n; i++) {
            vec3 p = v.pos + m; int w = 0;
            if (m.y <= 0) { const float y = tmax(C.floorAt(p.x + rt.x * 1.05f, p.z + rt.z * 1.05f, v.pos.y + .3f, .3f - m.y + .02f, &w), C.floorAt(p.x - rt.x * 1.05f, p.z - rt.z * 1.05f, v.pos.y + .3f, .3f - m.y + .02f, &w));
                if (y > -1e8f && p.y <= y + .01f) { const float s = -v.vel.y; v.pos = V(p.x, y, p.z); if (own && s > 9) { ev.push_back(E_CRASH); bump((s - 6) / 40); } else if (own && s > .5f) ev.push_back(E_LAND); v.vel = fc ? flat(v.vel) : V(0, 0, 0); v.down = true; v.spin = fc ? 0 : v.spin; attach(v.pos, w, v.who, v.lean); break; } }
            if (in_ || !hits(v, p, own)) { v.pos = p; continue; }
            const float s = len(v.vel); vec3 q = v.pos + V(0, m.y, 0); if (!hits(v, q, own)) v.pos = q; vec3 back = v.vel * -.35f; back.y = v.vel.y * .5f; v.vel = back; if (own && s > 3) { ev.push_back(E_CRASH); bump(s / 75); } break;
        }
        if (own && hp <= 0) { v.mesh = -1; hurt(fc ? "YOU LOST THE FLYING CAR" : "YOU LOST THE HELICOPTER"); }
        if (own) { v.pos.x = clampf(v.pos.x, -2500, CITY_X + 3500); v.pos.z = clampf(v.pos.z, -2500, CITY_Z + 2500); v.pos.y = tmin(v.pos.y, 6800.f); }
    }
    float yawV = 0;

    // ---- getting in and out, and the rest of the keys
    std::string hint;
    void use(const Input& in, float dt = 0) {
        hint.clear(); int stop = 0;
        if (mode != FOOT) { room = 0; cabK = -1; web = zip = cling = false; Veh& v = veh[cur];
            if (mode == RIDE) { const bool wait_ = rid.kind == R_OWN && rid.start > t, still = wait_ || len(v.vel) < 7; if (in.use || (in.jump && !still)) { bail(); return; } hint = wait_ ? "LEAVES IN " + std::to_string((int)(rid.start - t) + 1) + " S   V FROM THE INSIDE" : still ? "E GET OFF   V FROM THE INSIDE" : t - rideT < 14 ? "SPACE JUMP OUT   V FROM THE INSIDE" : ""; return; }
            if (v.jet()) { if (in.use) { if (!v.down) eject(v); else if (len(v.vel) < 6) leave(); return; } if (v.down && fabsf(v.air) < 3) hint = "W ROLL   SPACE STRAIGHT UP   SHIFT AFTERBURNER"; else if (!v.down && v.air > 60 && v.turn < 9) hint = "S SLOWS DOWN, UNTIL IT HOVERS   CTRL DOWN"; v.turn += v.down ? 0 : dt; return; }
            if (in.use && (v.wings() ? v.down && len(v.vel) < 6 : len(v.vel) < 6)) { leave(); return; } if (v.heli() && v.down) hint = "E GET OUT   SPACE TAKE OFF"; else if (v.mesh == M_FLYCAR && v.down && len(v.vel) < 12) hint = "HOLD SPACE TO TAKE OFF"; else if (v.mesh == M_BIKE && bikeT < 8) { hint = "SPACE LEAPS"; bikeT += dt; } return; }
        if (hail >= 0) { hire(dt, in); return; }
        if (inLift >= 0) { const Lift& l = C.lift[inLift]; if (atStop(l) >= 0) { char b[96]; if (l.to + 1 < (int)l.stop.size()) snprintf(b, sizeof b, l.to ? "E UP TO FLOOR %d   Q DOWN" : "E UP TO FLOOR %d", (int)(l.stop[l.to + 1] / 4)); else snprintf(b, sizeof b, l.to > 1 ? "E ALL THE WAY DOWN   Q ONE STOP DOWN" : "E GO DOWN"); hint = b; } else hint = "FLOOR " + std::to_string((int)(C.lift[inLift].y / 4)); return; }
        indoor(dt, in); if (cabK >= 0 || trip.state) return;
        if ((cling || room) && !(web || zip)) { vec3 to; if (window(to)) { hint = cling ? "E CLIMB IN" : "E CLIMB OUT OF THE WINDOW"; if (in.use) { const vec3 n = facing(to - pos); pos = to; ev.push_back(E_DOOR); if (cling) { cling = false; vel = V(0, 0, 0); ground = true; const int m = C.indoors(pos + V(0, .3f, 0)); attach(pos, m ? (int)C.mass[m].bld : 0, who, lean); webbed = false; } else room = 0, stick(n * -1.f); } return; } }
        if (room || cling) return;
        if (elevator(in)) return;
        float best = 4.6f; int kind = 0, at = -1, bi = 0, bj = 0; // the nearest thing with an engine
        for (size_t i = 0; i < veh.size(); i++) if (veh[i].mesh >= 0) { float d = len(veh[i].pos - pos) - (veh[i].jet() ? 3.f : 0.f); if (d < best) best = d, kind = 1, at = (int)i; }
        const int ci = ifloor(pos.x / CELL), cj = ifloor(pos.z / CELL); for (int b = cj; b <= cj + 1; b++) for (int a = ci; a <= ci + 1; a++) if (a >= 0 && b >= 0 && a < GX && b < GZ) for (size_t i = 0; i < T.parked[b][a].size(); i++) { auto& p = T.parked[b][a][i]; if (p.mesh < 0) continue; float d = len(p.pos - pos); if (d < best - .3f) best = d, kind = 2, at = (int)i, bi = a, bj = b; }
        for (size_t i = 0; i < T.car.size(); i++) { if (T.car[i].v > 5) continue; float d = len(T.car[i].pos - pos); if (d < best - .3f) best = d, kind = 3, at = (int)i; }
        for (size_t i = 0; i < stand.size(); i++) { const Stand& s = stand[i]; if (t - s.gone < 300) continue; const float d = len(s.p + C.off(s.bld, s.p.y) - pos) - (s.mesh == M_JET ? 3.f : 0.f); if (d < tmin(best - .3f, 4.2f)) best = d, kind = 4, at = (int)i; }
        for (size_t i = 0; i < sky.stops.size(); i++) if (cabHere((int)i)) { const float d = len(sky.stops[i].p - pos); if (d < tmin(best - .3f, 5.f)) best = d, kind = 5, at = (int)i; }
        if (kind == 5) { hint = "E TAKE THE AIR TAXI"; if (in.use) hailAt(at), ev.push_back(E_UI); return; }
        if (!kind) { // something large that carries people, standing still
            RideId id; bool any = false; if (tourHere()) { const Pose& q = sky.fly[4][0]; if (len(q.p - pos) < 24) { hint = "E SIGHTSEEING FLIGHT, ONCE AROUND THE CITY"; if (in.use) { id.kind = R_OWN; id.i = 1; id.start = t + sky.tourLag(t); board(id); } return; } }
            float bd = 1e9f; sky.each(t, [&](const RideId& i, const Pose& q) { const float d = len(q.p - pos) - Sky::look(i).R; if (d > 3 || d > bd) return; Pose o; if (sky.pose(i, t + .1, o) && len(o.p - q.p) < .9f) bd = d, id = i, any = true; }); if (any) { hint = std::string("E BOARD THE ") + Sky::name(id); if (in.use) board(id); return; }
        }
        if (kind) {
            const int m_ = kind == 1 ? veh[at].mesh : kind == 4 ? stand[at].mesh : kind == 2 ? T.parked[bj][bi][at].mesh : T.car[at].mesh; hint = m_ == M_HELI ? "E FLY" : m_ == M_JET ? "E FLY THE JET" : m_ == M_FLYCAR ? "E GET INTO THE FLYING CAR" : m_ == M_SUPER ? "E DRIVE THE SUPER CAR" : m_ == M_BIKE ? "E RIDE THE HOVERBIKE" : "E DRIVE"; if (!in.use) return; ev.push_back(E_DOOR);
            if (kind == 4) { Stand& s = stand[at]; Veh v; v.mesh = s.mesh; v.tint = s.tint; v.pos = s.p + C.off(s.bld, s.p.y); v.yaw = s.yaw; attach(v.pos, s.bld, v.who, v.lean); s.gone = t; at = addVeh(v); }
            if (kind == 2) { Parked& p = T.parked[bj][bi][at]; Veh v; v.mesh = p.mesh; v.tint = p.tint; v.pos = p.pos; v.yaw = p.yaw; p.mesh = -1; at = addVeh(v); }
            if (kind == 3) { RoadCar& c = T.car[at]; Veh v; v.mesh = c.mesh; v.tint = c.tint; v.pos = c.pos; v.yaw = c.yaw; for (int k = 0; k < 200; k++) { RoadCar& o = T.car[(size_t)(rnd01(r) * (T.car.size() - .01f))]; if (len(o.pos - pos) > 500) { c.i = o.i; c.j = o.j; c.d = o.d; c.nd = o.nd; c.s = tmax(6.f, o.s - 9); c.v = 0; T.placeCar(c); break; } } at = addVeh(v); }
            cur = at; { Veh& v = veh[cur]; v.aimY = v.yaw; v.aimP = v.pitch; v.air = 0; v.turn = v.jet() ? 0 : v.turn; mode = v.heli() || v.jet() ? FLY : DRIVE; } hp = 1; chute = false; camYaw = 0; camPitch = 0; return;
        }
        if (!ground && !chute && !webbed && !zip && vel.y < -16) hint = "SPACE OPENS THE PARACHUTE";
        const int l = liftNear(stop); if (l >= 0) { hint = "E CALL THE LIFT"; if (in.use) C.lift[l].to = stop, ev.push_back(E_CALL); }
    }
    float bikeT = 0; double rideT = -1e9;    void eject(Veh& v) { pos = v.pos + V(0, 5.5f, 0); vel = v.vel; if (len(vel) > 50) vel = vel * (50 / len(vel)); vel += UP * 16; mode = FOOT; ground = false; who = 0; yaw = v.yaw; pitch = 0; cur = -1; flew = true; webbed = false; ev.push_back(E_CHUTE); v.vel = v.vel * .8f; }
    int addVeh(const Veh& v) { if (veh.size() < 14) { veh.push_back(v); return (int)veh.size() - 1; } int f = 0; float d = -1; for (size_t i = 0; i < veh.size(); i++) { float q = veh[i].mesh < 0 ? 1e9f : len(veh[i].pos - pos); if (q > d) d = q, f = (int)i; } veh[f] = v; return f; }
    void leave() {
        Veh& v = veh[cur]; for (int k = v.jet() ? 6 : 0; k < 10; k++) { static const float S[10][2] = { { -1.9f, 0 }, { 1.9f, 0 }, { -1.9f, 2 }, { 1.9f, 2 }, { 0, -4 }, { 0, 4.5f }, { -2.6f, -2 }, { 2.6f, -2 }, { -2.4f, -4 }, { 2.4f, -4 } }; vec3 p = v.pos + rotY(V(S[k][0], .3f, S[k][1]), v.yaw); if (blocked(p)) continue; pos = p; if (v.wings() && p.y > 20) flew = true; mode = FOOT; vel = V(0, 0, 0); ground = false; who = 0; yaw = v.yaw; pitch = 0; cur = -1; ev.push_back(E_DOOR); return; }
        say("NO ROOM TO GET OUT", 2);
    }
    void call(bool heli) {
        std::vector<int> l; for (int i : { 0, 3, 2, 1, 4, 5 }) if (has(i) && ownFlies(i) == heli) l.push_back(i);
        if (l.empty()) { say(heli ? "YOU OWN NOTHING THAT FLIES. SOME WAITS ON TOWERS WITH A GLASS LIFT" : "YOU HAVE NO CAR. YET", 3); ev.push_back(E_NOPE); return; }
        if (mode != FOOT || !ground || inLift >= 0 || room) { say("STAND SOMEWHERE FIRST", 2); return; }
        size_t at = l.size() - 1; for (size_t i = 0; i < l.size(); i++) if (l[i] == last[heli]) at = i; const bool again = t - calledT[heli] < 10; if (again) at = (at + 1) % l.size(); // once more: the next one
        const int i = l[at], next = l[(at + 1) % l.size()]; Veh v; v.mesh = ownMesh(i); v.tint = ownTint(i); v.mine = i; v.yaw = v.aimY = yaw; if (again) for (auto& o : veh) if (o.mine >= 0 && o.mine == last[heli]) o.mesh = -1; last[heli] = i; calledT[heli] = t;
        for (float d = i == 5 ? 12.f : heli ? 9.f : 5.f; d < 44; d += 2) for (int k = 0; k < 12; k++) {
            const float a = yaw + (k & 1 ? 1 : -1) * (k + 1) / 2 * .5236f; vec3 p = pos + dirFrom(a, 0) * d; int w = 0; const float y = C.floorAt(p.x, p.z, pos.y + 1, 1.8f, &w); if (y < -1e8f || (!heli && w)) continue; p.y = y; v.pos = p; attach(p, w, v.who, v.lean); if (!fits(v, p)) continue;
            bool near_ = false; for (auto& o : veh) near_ |= o.mesh >= 0 && o.mine != i && len(o.pos - p) < (i == 5 || o.mesh == M_JET ? 12 : 6); if (near_) continue;
            for (auto& o : veh) if (o.mine == i) o.mesh = -1; addVeh(v); ev.push_back(E_CALL); say(std::string(ownName(i)) + " DELIVERED" + (next != i ? std::string(". ") + (heli ? "H" : "C") + " AGAIN: " + ownName(next) : ""), 3); return;
        }
        say(std::string("NO ROOM FOR THE ") + ownName(i) + " HERE" + (next != i ? std::string(". ") + (heli ? "H" : "C") + " AGAIN: " + ownName(next) : ""), 3);
    }
    vec3 me() const { return mode == FOOT ? pos : veh[cur].pos; }
    void work(float dt) {
        const vec3 p = me(); const float sp = mode == FOOT ? 0 : len(veh[cur].vel); auto here = [&](const Spot& s) { const vec3 d = p - spotAt(s); return len(flat(d)) < (mode == FOOT ? 3.5f : mode == DRIVE ? 11 : 15) && fabsf(d.y) < 3.5f && sp < 5; };
        if (!have) { for (Job& j : offer) if (here(j.a)) { job = j; have = carry = true; jobT = 0; fragile = 1; hp = tmax(hp, .5f); ev.push_back(E_PICK); say("PICKED UP " + j.what, 4); break; } return; }
        jobT += dt;
        if (carry && here(job.b)) { const float tip = clampf(1.6f - jobT / job.par, 0, 1) * job.pay * .8f; const int m = (int)(job.pay * fragile + tip); money += m; done++; have = carry = false; ev.push_back(E_CASH); char b[120]; snprintf(b, sizeof b, "DELIVERED. $%d%s", m, fragile < .95f ? ", SOME OF IT IN PIECES" : tip > job.pay * .5f ? ", AND QUICK" : ""); say(b, 5); offers(); }
    }
    void weather(float dt) { tod += dt * 24 / dayLen; if (tod >= 24) tod -= 24; const float a = (float)t; wind = clampf(.75f + .40f * sinf(a * .013f + 1) + .30f * sinf(a * .031f) + .22f * sinf(a * .0071f + 2), .25f, 1.6f); }

    void places(float dt, vec3 p) { // which part of town this is, and whether anyone has been up here before
        const int z = zoneAt(C, p); if (z == zone) zoneT = 0; else if ((zoneT += dt) > 1.2f) { if (zone >= 0 && msgT <= 0) say(zoneName(z), 3); zone = z; zoneT = 0; }
        if (mode != FOOT || !ground) return; if (p.y < 4) flew = false; if (flew) return;
        int b = who; if (!b && z == 6) for (size_t i = 1; i < C.bld.size() && !b; i++) if (C.bld[i].size == 7 && C.bld[i].floors == 300) b = (int)i;
        if (!b || b >= (int)crown.size() || seen[b] || crown[b] <= 0 || p.y < crown[b] - 2) return;
        seen[b] = 1; const int m = (int)(15 + crown[b] * (glass[b] || C.bld[b].size == 7 ? .08f : .03f)); money += m; ev.push_back(E_CASH); std::string n = C.bld[b].name; for (char& c : n) if (c >= 'a' && c <= 'z') c -= 32; say("TOP OF " + n + ", FIRST TIME: $" + std::to_string(m), 6);
    }
    void tick(float dt, Input in) {
        t += dt; weather(dt); C.tick(t, wind * swayK); lifts(dt, in); use(in, dt); if (trip.state || hail >= 0) in.x = in.z = 0, in.jump = in.drop = in.callCar = in.callHeli = false; if (in.view) first = !first; if (in.callCar) call(false); if (in.callHeli) call(true); if (in.drop && have) { have = carry = false; say("JOB DROPPED", 2); offers(); }
        if (mode == FOOT) foot(dt, in);
        for (size_t i = 0; i < veh.size(); i++) {
            Veh& v = veh[i]; if (v.mesh < 0) continue; const bool own = mode != FOOT && cur == (int)i;
            if (v.guest) { if (!own) { v.mesh = -1; continue; } camYaw = wrapAngle(camYaw + in.dyaw); camPitch = clampf(camPitch + in.dpitch, -1.3f, 1.3f); passenger(v, dt); if (mode == FOOT) break; continue; }
            if (v.mesh == M_FLYCAR && v.down && own && in.up) { v.spin += 2.6f * dt; if (v.spin > .7f) v.spin = 1, v.down = false, v.who = 0, v.vel.y = 6, v.pos.y += .05f, camYaw = camPitch = 0; }
            if (v.jet()) { soar(v, dt, in, own); if (mode == FOOT && own) break; continue; }
            const bool up_ = v.heli() || (v.mesh == M_FLYCAR && !v.down); if (own) { if (up_) { yawV = damp(yawV, clampf(in.dyaw / tmax(dt, .001f), -3, 3), 5, dt); v.yaw = wrapAngle(v.yaw + in.dyaw); camPitch = clampf(camPitch + in.dpitch, -1.2f, 1.1f); camYaw = 0; } else { camYaw = wrapAngle(camYaw + in.dyaw); camPitch = clampf(camPitch + in.dpitch, -.4f, 1.3f); camIdle = in.dyaw || in.dpitch ? 0 : camIdle + dt; if (camIdle > 1.6f && fabsf(dot(v.vel, dirFrom(v.yaw, 0))) > 4) camYaw = damp(camYaw, 0, 2.5f, dt), camPitch = damp(camPitch, .0f, 1.5f, dt); } }
            if (up_) fly(v, dt, in, own); else drive(v, dt, in, own); if (mode == FOOT && own) break; if (own && v.mesh == M_FLYCAR) mode = v.down ? DRIVE : FLY;
        }
        const vec3 p = me(); T.tick(dt, p, mode == FOOT ? .4f : 1.2f, mode < FLY); places(dt, p); if (T.honk && rnd01(r) < dt * 1.5f) ev.push_back(E_HORN); work(dt); if (msgT > 0) msgT -= dt; blink = tmax(0.0f, blink - dt * .7f); highest = tmax(highest, p.y); if (pos.y < -20 && mode == FOOT) pos.y = 1;
    }
};
inline std::string Sky::street_(vec3 p) { return Game::street(p); }
