// room_play.h - the rules of Room: one can walk, and one can open the exit. There is nothing else to do in here.
#pragma once
#include "room_level.h"

enum { RE_DOOR, RE_NOTHING, RE_NEAR, RE_SPLASH, RE_LAND, RE_EXIT, RE_ALL };   // what the window has to make a noise about

struct RoomGame {
    static constexpr float DT = 1 / 120.f, BODY = .32f, EYE = 1.45f, REACH = 2.2f;   // REACH: from how far away the exit can be opened
    enum { PLAY, AWAY }; int st = PLAY;
    RoomLevel* L; std::vector<int> ev;
    // the player
    float x = RoomLevel::START_X, y = RoomLevel::START_Y, z = 0, vx = 0, vy = 0, vz = 0, yaw = .72f, turn = 0, bob = 0, pace = 0, sink = 0;
    // what the keys say
    int ahead = 0, side = 0, steer = 0; bool run_ = false, use = false;
    double clock = 0;                                        // after an hour a float would be a minute off
    float spun = 0, door = 0, grin = 0; bool opening = false, seen = false, wasWet = false;

    explicit RoomGame(RoomLevel* l) : L(l) { L->open(L->door, 0); }
    void tell(int e) { if (ev.size() < 40 || e == RE_EXIT) ev.push_back(e); }
    float toDoor() const { return hypotf(RX + .5f - x, RoomLevel::DOOR_Y - y); }

    // moves somebody, who is r wide, out of whatever is in the way
    void push(float& a, float& b, float h, float r) const {
        for (int k = 0; k < 2; k++) for (auto& o : L->obs) {
            if (o.top <= h + RSTEP) continue;
            V2 n; const float d = hvObDist(o, a, b, n);
            if (d < r) { a += n.x * (r - d); b += n.y * (r - d); }
        }
    }
    void walk() {
        const float speed = run_ ? 6.6f : 4.1f, slant = ahead && side ? .75f : 1.f, k = std::min(1.f, 11 * DT);
        turn += (steer * (run_ ? 3.4f : 2.5f) - turn) * std::min(1.f, 14 * DT); yaw += turn * DT;
        const float c = cosf(yaw), s = sinf(yaw);
        vx += ((ahead * c + side * s) * speed * slant - vx) * k; vy += ((ahead * s - side * c) * speed * slant - vy) * k;
        x += vx * DT; y += vy * DT; push(x, y, z, BODY);
        // stairs up, edges down
        const float f = L->floorAt(x, y, z);
        if (f > z) { sink = std::max(sink, f - z); z = f; vz = 0; }
        else if (f < z) { vz -= 14 * DT; z += vz * DT; if (z <= f) { if (vz < -2.5f) tell(RE_LAND); z = f; vz = 0; } }
        sink -= sink * std::min(1.f, 12 * DT); pace = hypotf(vx, vy); bob += pace * DT * 1.75f;
        const bool wet = z < -.2f && L->wet(x, y); if (wet && !wasWet) tell(RE_SPLASH); wasWet = wet;
        if (!seen && !opening && toDoor() < REACH) { seen = true; tell(RE_NEAR); }
        if (door >= 1 && x > RX + .8f) { st = AWAY; tell(RE_EXIT); }
    }
    void touch() {                                           // the use key. The exit is the only thing that answers
        if (!use) return; use = false;
        const bool facing = (RX + .5f - x) * cosf(yaw) + (RoomLevel::DOOR_Y - y) * sinf(yaw) > 0;
        if (!opening && facing && toDoor() < REACH) { opening = true; grin = 3; tell(RE_DOOR); } else if (!opening) tell(RE_NOTHING);
    }
    void tick() {
        clock += DT; grin = std::max(0.f, grin - DT); walk(); touch();
        if (opening && door < 1) { door = std::min(1.f, door + DT * .7f); L->open(L->door, door); }
    }
    void step(float dt) { spun += dt; while (spun >= DT) { spun -= DT; if (st != AWAY) tick(); } }
};

// ------------------------------------------------------------------ somebody who wants to go home, for the tests
struct RmBot {
    std::vector<int> from, path;
    bool route(const RoomGame& G, float tx, float ty) {      // to a place, around whatever stands there, and around the coffee
        const RoomLevel& L = *G.L; const int n = L.GX * L.GY, goal = L.cell(tx, ty);
        from.assign(n, -1); path.clear(); std::vector<int> q = { L.cell(G.x, G.y) }; from[q[0]] = q[0];
        for (size_t i = 0; i < q.size() && from[goal] < 0; i++) for (int s : { 1, -1, L.GX, -L.GX }) {
            const int c = q[i] + s; if (c < 0 || c >= n || from[c] >= 0 || abs(c % L.GX - q[i] % L.GX) > 1) continue;
            const bool narrow = L.room[c] < RoomGame::BODY + .02f && L.room[c] <= L.room[q[i]], pool = L.ground[c] < -.1f && L.ground[q[i]] > -.1f;
            if (c != goal && (narrow || pool || L.ground[c] - L.ground[q[i]] > RSTEP)) continue;
            from[c] = q[i]; q.push_back(c);
        }
        if (from[goal] < 0) return false;
        for (int c = goal; ; c = from[c]) { path.push_back(c); if (c == from[c]) return true; }
    }
    static float off(float to, float yaw) { float a = to - yaw; while (a > PI_) a -= TAU; while (a < -PI_) a += TAU; return a; }
    void drive(RoomGame& G) {
        G.ahead = G.side = G.steer = 0; G.use = false; if (G.st != RoomGame::PLAY) return;
        const float Y = RoomLevel::DOOR_Y; auto aim = [&](float a, float dead) { G.steer = a > dead ? 1 : a < -dead ? -1 : 0; };
        if (!G.opening && hypotf(G.x - RX, G.y - Y) < 1.3f) { aim(off(0, G.yaw), .1f); G.use = !G.steer; return; }
        if (G.opening && G.door < 1) return;
        const float tx = G.opening ? RX + 1 : RX - .4f; if (!route(G, tx, Y)) return;
        const V2 to = path.size() < 5 ? V2{ tx, Y } : G.L->mid(path[path.size() - 4]);
        const float a = off(atan2f(to.y - G.y, to.x - G.x), G.yaw); aim(a, .12f); if (fabsf(a) < .8f) G.ahead = 1;
    }
};
