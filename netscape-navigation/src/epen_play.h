// epen_play.h - the rules of Epenstein3D: a house on a grid of 64 x 64, its doors, the people in it, and one bottle.
// x goes east, y goes SOUTH (like a map on paper), one cell is one unit. An angle of 0 looks east, and it grows to the right.
#pragma once
#include "epen_words.h"

static const int EN = 64;                                    // the house is so many cells wide and deep
enum { EW_BLUE, EW_GRAY, EW_WOOD, EW_BRICK, EW_BASES };      // what a room is built of
enum { ED_PLAIN, ED_PORTRAIT, ED_BANNER, ED_WINDOW, ED_ALL };   // and what hangs on the wall
enum { EP_PALM, EP_VASE, EP_ARMOR, EP_TABLE, EP_LAMP, EP_PROPS };   // what stands around. The lamp hangs, so one can walk below it
enum { EE_DOOR, EE_SHUT, EE_WALL, EE_PORTRAIT, EE_TALK, EE_OIL, EE_CALL, EE_FOUND };   // what the window has to say something about

struct EpRoom { int x, y, w, h; int base; bool hall; bool has(float a, float b) const { return a >= x && b >= y && a < x + w && b < y + h; } };
struct EpDoor { int x, y; bool tall; float open = 0, left = 0; bool opening = false, used = false; };   // tall: the door leaf runs north to south, one walks through it east or west
struct EpProp { float x, y; int kind; };
struct EpBottle { float x, y; int kind; bool gone = false; };
struct EpWho { float x, y, yaw; int kind, room; float tx, ty, wait, walked = 0, talk = 0; bool moves = false; int asked = 0; };   // kind: a place in EP_CAST (epen_people.h), servants first

struct EpHouse {
    std::vector<EpRoom> rooms; std::vector<EpDoor> doors; std::vector<EpProp> props;
    u8 wall[EN * EN];                                        // 0: free. 1 + base * ED_ALL + picture: a wall. 200: a door
    short door[EN * EN]; u8 block[EN * EN];                  // which door it is, or -1. block: something stands there
    static int at(int x, int y) { return y * EN + x; }
    bool solid(int x, int y) const { return x < 0 || y < 0 || x >= EN || y >= EN || (wall[at(x, y)] && wall[at(x, y)] != 200); }
    int roomAt(float x, float y) const { for (size_t i = 0; i < rooms.size(); i++) if (rooms[i].has(x, y)) return (int)i; return -1; }

    // Cut in two again and again, until nothing is left but rooms. Large pieces get a corridor between their halves
    void cut(Rng& r, int x, int y, int w, int h) {
        const bool across = w == h ? r.ch(.5f) : w > h; const int n = across ? w : h;
        if (n >= 19) {
            const int a = n / 2 - 1 + r.i(5) - 2; const EpRoom hall = across ? EpRoom{ x + a + 1, y, 2, h, 0, true } : EpRoom{ x, y + a + 1, w, 2, 0, true }; rooms.push_back(hall);
            if (across) { cut(r, x, y, a, h); cut(r, x + a + 4, y, w - a - 4, h); } else { cut(r, x, y, w, a); cut(r, x, y + a + 4, w, h - a - 4); }
        } else if (n >= 8) {
            const int a = clampv(n / 2 + r.i(3) - 1, 3, n - 4);
            if (across) { cut(r, x, y, a, h); cut(r, x + a + 1, y, w - a - 1, h); } else { cut(r, x, y, w, a); cut(r, x, y + a + 1, w, h - a - 1); }
        } else rooms.push_back({ x, y, w, h, 0, false });
    }
    struct Link { int a, b; std::vector<int> cells; bool tall; };
    void hang(int c, bool tall) { EpDoor d; d.x = c % EN; d.y = c / EN; d.tall = tall; door[c] = (short)doors.size(); wall[c] = 200; doors.push_back(d); }
    bool nearDoor(int x, int y, int far_) const { for (int j = -far_; j <= far_; j++) for (int i = -far_; i <= far_; i++) { const int a = x + i, b = y + j; if (a >= 0 && b >= 0 && a < EN && b < EN && door[at(a, b)] >= 0) return true; } return false; }

    void build(Rng& r) {
        cut(r, 1, 1, EN - 2, EN - 2); std::fill_n(wall, EN * EN, (u8)1); std::fill_n(door, EN * EN, (short)-1); std::fill_n(block, EN * EN, (u8)0);
        std::vector<short> own((size_t)EN * EN, -1);
        for (size_t i = 0; i < rooms.size(); i++) { EpRoom& q = rooms[i]; q.base = q.hall ? EW_BLUE : r.ch(.5f) ? EW_BLUE : 1 + r.i(EW_BASES - 1); for (int y = q.y; y < q.y + q.h; y++) for (int x = q.x; x < q.x + q.w; x++) { wall[at(x, y)] = 0; own[at(x, y)] = (short)i; } }
        // every wall that two rooms share could have a door
        std::map<std::pair<int, int>, Link> links;
        for (int y = 1; y < EN - 1; y++) for (int x = 1; x < EN - 1; x++) for (int t = 0; t < 2; t++) {
            const int c = at(x, y), s = t ? 1 : EN; if (own[c] >= 0) continue; const int a = own[c - s], b = own[c + s]; if (a < 0 || b < 0 || a == b || own[c - (t ? EN : 1)] >= 0 || own[c + (t ? EN : 1)] >= 0) continue;
            Link& l = links[{ std::min(a, b), std::max(a, b) }]; l.a = a; l.b = b; l.tall = t != 0; l.cells.push_back(c);
        }
        std::vector<Link> all; for (auto& l : links) all.push_back(l.second); for (size_t i = all.size(); i > 1; i--) std::swap(all[i - 1], all[r.i((int)i)]);
        std::vector<int> group(rooms.size()); for (size_t i = 0; i < group.size(); i++) group[i] = (int)i;
        for (auto& l : all) {                                // enough doors to reach everything, and then more
            const bool need = group[l.a] != group[l.b]; if (!need && !r.ch(.45f)) continue;
            const int c = l.cells[l.cells.size() / 2 + (l.cells.size() > 3 ? r.i(3) - 1 : 0)]; if (!need && nearDoor(c % EN, c / EN, 1)) continue; hang(c, l.tall);
            const int from = group[l.a], to = group[l.b]; for (int& g : group) if (g == from) g = to;
        }
        // the walls take after the rooms beside them, and now and then something hangs there
        for (int y = 0; y < EN; y++) for (int x = 0; x < EN; x++) {
            const int c = at(x, y); if (!wall[c] || wall[c] == 200) continue; int base = EW_BLUE, free_ = 0; for (int s : { 1, -1, EN, -EN }) { const int q = c + s; if (q < 0 || q >= EN * EN) continue; if (own[q] >= 0) { free_++; if (!rooms[own[q]].hall) base = rooms[own[q]].base; } }
            const bool edge = !x || !y || x == EN - 1 || y == EN - 1; int pic = ED_PLAIN; if (free_ && !nearDoor(x, y, 1)) { if (edge) pic = r.ch(.30f) ? ED_WINDOW : ED_PLAIN; else if (r.ch(.13f)) pic = r.ch(.6f) ? ED_PORTRAIT : ED_BANNER; }
            wall[c] = (u8)(1 + base * ED_ALL + pic);
        }
        // furniture, only where it is in nobody's way
        for (auto& q : rooms) {
            if (q.hall) { for (int i = 3; i < std::max(q.w, q.h) - 1; i += 6) props.push_back(q.w > q.h ? EpProp{ q.x + i + .5f, q.y + 1.f, EP_LAMP } : EpProp{ q.x + 1.f, q.y + i + .5f, EP_LAMP }); continue; }
            const int kind = r.i(3); for (int i = 0; i < 4; i++) { const int x = i & 1 ? q.x + q.w - 1 : q.x, y = i & 2 ? q.y + q.h - 1 : q.y; if (r.ch(.55f) && q.w > 3 && q.h > 3 && !nearDoor(x, y, 1)) put(x, y, kind); }
            if (q.w >= 5 && q.h >= 5 && r.ch(.5f)) put(q.x + q.w / 2, q.y + q.h / 2, EP_TABLE); else props.push_back({ q.x + q.w * .5f, q.y + q.h * .5f, EP_LAMP });
        }
    }
    void put(int x, int y, int kind) { block[at(x, y)] = 1; props.push_back({ x + .5f, y + .5f, kind }); }

    // how many cells it is from here to everywhere, through all the doors. -1: one cannot get there
    std::vector<int> steps(int x, int y) const {
        std::vector<int> d((size_t)EN * EN, -1), q = { at(x, y) }; d[q[0]] = 0;
        for (size_t i = 0; i < q.size(); i++) for (int s : { 1, -1, EN, -EN }) { const int c = q[i] + s; if (c < 0 || c >= EN * EN || d[c] >= 0 || block[c] || (wall[c] && wall[c] != 200)) continue; d[c] = d[q[i]] + 1; q.push_back(c); }
        return d;
    }
};

struct EpGame {
    static constexpr float DT = 1 / 120.f, BODY = .27f, REACH = 1.45f; static const int SERVANTS = 4, MODELS = 15, OILS = 34;   // SERVANTS, MODELS: how many different ones there are
    EpHouse h; Rng r; std::vector<EpWho> who; std::vector<EpBottle> oil; std::vector<int> ev; bool found = false; int bottle = 0;
    float x = 2, y = 2, yaw = 0, vx = 0, vy = 0, turn = 0, bob = 0, pace = 0, spun = 0, call = 0; double clock = 0; int score = 0, opened = 0, asked = 0, par = 0;
    int ahead = 0, side = 0, steer = 0; bool run_ = false, use = false, fire = false; int talker = -1, took = -1;

    explicit EpGame(u64 seed) : r(seed) {
        h.build(r); const int home = pickRoom(true); const EpRoom& q = h.rooms[home]; x = q.x + q.w / 2 + .5f; y = q.y + q.h / 2 + .5f; yaw = q.w > q.h ? 0 : PI_ / 2;
        const auto d = h.steps((int)x, (int)y); int most = 1; for (int v : d) most = std::max(most, v);
        // the bottle is far away, but not always at the very end
        int bx = 0, by = 0; for (int i = 0; i < 4000; i++) { const int k = pickRoom(false); spot(k, bx, by); if (d[EpHouse::at(bx, by)] > most * .55f) break; }
        par = 20 + (int)(d[EpHouse::at(bx, by)] * 1.1f); std::vector<int> taken = { EpHouse::at(bx, by) }; bottle = 0; oil.push_back({ bx + .5f, by + .5f, EP_BABY });
        for (int i = 0; i < OILS; i++) { int a, b; spot(pickRoom(false), a, b); if (std::find(taken.begin(), taken.end(), EpHouse::at(a, b)) != taken.end()) continue; taken.push_back(EpHouse::at(a, b)); const int v = r.i(16); oil.push_back({ a + .5f, b + .5f, v < 5 ? 0 : v < 9 ? 1 : v < 12 ? 2 : v < 15 ? 3 : 4 }); }
        for (int i = 0; i < (int)h.rooms.size(); i++) {      // somebody in most of the rooms, and nobody where he starts
            for (int k = 0; k < (h.rooms[i].hall || h.rooms[i].w * h.rooms[i].h > 30 ? 2 : 1); k++) if (i != home && r.ch(.62f)) somebody(i);
        }
    }
    std::vector<int> deck; int model() {                     // dealt like cards, so all of them are at home before anybody is there twice
        if (deck.empty()) { for (int i = 0; i < MODELS; i++) deck.push_back(i); for (int i = MODELS - 1; i > 0; i--) std::swap(deck[i], deck[r.i(i + 1)]); } const int k = deck.back(); deck.pop_back(); return k;
    }
    void somebody(int i) {
        {   int a, b; spot(i, a, b); EpWho w = {}; w.x = a + .5f; w.y = b + .5f; w.yaw = r.r(0, TAU); w.room = i; w.kind = r.ch(.5f) ? r.i(SERVANTS) : SERVANTS + model(); w.tx = w.x; w.ty = w.y; w.wait = r.r(1, 6); who.push_back(w);
        }
    }
    int pickRoom(bool hall) { for (;;) { const int i = r.i((int)h.rooms.size()); if (h.rooms[i].hall == hall) return i; } }
    void spot(int room, int& a, int& b) { const EpRoom& q = h.rooms[room]; for (int i = 0; i < 200; i++) { a = q.x + r.i(q.w); b = q.y + r.i(q.h); if (!h.block[EpHouse::at(a, b)]) return; } }
    void tell(int e) { if (ev.size() < 40 || e == EE_FOUND) ev.push_back(e); }

    bool shut(int a, int b) const { if (h.solid(a, b) || h.block[EpHouse::at(a, b)]) return true; const int d = h.door[EpHouse::at(a, b)]; return d >= 0 && h.doors[d].open < .85f; }
    // moves somebody, who is as wide as r2 twice, out of the walls
    void push(float& a, float& b, float r2) const {
        for (int j = (int)b - 1; j <= (int)b + 1; j++) for (int i = (int)a - 1; i <= (int)a + 1; i++) {
            if (!shut(i, j)) continue; const float px = clampv(a, (float)i, i + 1.f), py = clampv(b, (float)j, j + 1.f), dx = a - px, dy = b - py, d = hypotf(dx, dy); if (d >= r2 || d < 1e-5f) continue; a += dx / d * (r2 - d); b += dy / d * (r2 - d);
        }
    }
    void walk() {
        const float speed = run_ ? 6.2f : 3.9f, slant = ahead && side ? .75f : 1.f, k = std::min(1.f, 12 * DT), c = cosf(yaw), s = sinf(yaw);
        turn += (steer * (run_ ? 3.6f : 2.6f) - turn) * std::min(1.f, 15 * DT); yaw += turn * DT;
        vx += ((ahead * c - side * s) * speed * slant - vx) * k; vy += ((ahead * s + side * c) * speed * slant - vy) * k; const float ox = x, oy = y;
        x += vx * DT; push(x, y, BODY); y += vy * DT; push(x, y, BODY); pace = hypotf(x - ox, y - oy) / DT; bob += pace * DT * 1.1f;
    }
    void people() {
        for (auto& w : who) {
            const float dx = w.x - x, dy = w.y - y, d = hypotf(dx, dy); if (d < .55f && d > 1e-3f) { w.x += dx / d * (.55f - d); w.y += dy / d * (.55f - d); push(w.x, w.y, .25f); }   // they make room for him
            if (w.talk > 0) { w.talk -= DT; w.moves = false; w.yaw = atan2f(y - w.y, x - w.x); continue; }
            if (w.wait > 0) { w.wait -= DT; w.moves = false; if (w.wait <= 0) { int a, b; spot(w.room, a, b); w.tx = a + .5f; w.ty = b + .5f; if (w.kind >= SERVANTS && r.ch(.6f)) { w.tx = w.x; w.ty = w.y; w.yaw += r.r(-1.6f, 1.6f); w.wait = r.r(2, 7); } } continue; }
            const float gx = w.tx - w.x, gy = w.ty - w.y, g = hypotf(gx, gy); w.moves = true; if (g < .08f) { w.wait = r.r(2, 8); continue; }
            const float step = std::min(g, .85f * DT), ax = w.x, ay = w.y; w.yaw = atan2f(gy, gx); w.x += gx / g * step; w.y += gy / g * step; push(w.x, w.y, .25f); const float went = hypotf(w.x - ax, w.y - ay); w.walked += went; if (went < step * .3f) w.wait = r.r(1, 4);
        }
    }
    bool inDoor(const EpDoor& d) const { auto in = [&](float a, float b) { return a > d.x - .3f && a < d.x + 1.3f && b > d.y - .3f && b < d.y + 1.3f; }; if (in(x, y)) return true; for (auto& w : who) if (in(w.x, w.y)) return true; return false; }
    void touch() {                                           // the use key: whoever or whatever is nearest in front of him
        use = false; const float c = cosf(yaw), s = sinf(yaw); int near_ = -1; float best = 1.9f;
        for (size_t i = 0; i < who.size(); i++) { const float dx = who[i].x - x, dy = who[i].y - y, f = dx * c + dy * s, o = fabsf(dy * c - dx * s); if (f > 0 && f < best && o < .5f && clear(who[i].x, who[i].y)) { best = f; near_ = (int)i; } }
        // somebody who is already talking to him does not keep him from a door behind them
        if (near_ >= 0 && who[near_].talk > 0) for (float t = .1f; t < REACH; t += .05f) { const int q = EpHouse::at((int)(x + c * t), (int)(y + s * t)); if (h.door[q] >= 0 && !h.doors[h.door[q]].opening) { near_ = -1; break; } if (h.wall[q]) break; }
        for (float t = .1f; t < REACH; t += .05f) {
            const int a = (int)(x + c * t), b = (int)(y + s * t); if (near_ >= 0 && t > best) break; const int q = EpHouse::at(a, b), d = h.door[q];
            if (d >= 0) { EpDoor& o = h.doors[d]; if (o.opening && t < .5f) continue; o.opening = !o.opening; o.left = 5; if (o.opening && !o.used) { o.used = true; opened++; } tell(o.opening ? EE_DOOR : EE_SHUT); return; }
            if (h.solid(a, b)) { if (near_ >= 0) break; tell((h.wall[q] - 1) % ED_ALL == ED_PORTRAIT ? EE_PORTRAIT : EE_WALL); return; }
        }
        if (near_ >= 0) { EpWho& w = who[near_]; w.talk = 4.5f; w.wait = std::max(w.wait, 1.f); talker = near_; if (!w.asked++) asked++; tell(EE_TALK); }
    }
    bool clear(float a, float b) const { const float l = hypotf(a - x, b - y); for (float t = .1f; t < l; t += .1f) if (h.solid((int)(x + (a - x) * t / l), (int)(y + (b - y) * t / l))) return false; return true; }
    void tick() {
        clock += DT; call = std::max(0.f, call - DT); walk(); people(); if (use) touch(); if (fire) { fire = false; if (call <= 0) { call = 1.8f; tell(EE_CALL); } }
        for (auto& d : h.doors) {                            // they shut themselves. That is half of the problem
            if (d.opening) { d.open = std::min(1.f, d.open + DT * 1.6f); if (d.open >= 1) { d.left -= DT; if (d.left <= 0) { if (inDoor(d)) d.left = 1; else { d.opening = false; if (hypotf(d.x + .5f - x, d.y + .5f - y) < 9) tell(EE_SHUT); } } } }
            else if (d.open > 0) { if (inDoor(d)) { d.opening = true; d.left = 2; } else d.open = std::max(0.f, d.open - DT * 1.6f); }
        }
        for (size_t i = 0; i < oil.size(); i++) if (!oil[i].gone && hypotf(oil[i].x - x, oil[i].y - y) < .5f) { oil[i].gone = true; took = oil[i].kind; score += EP_OIL[took].score; if (took == EP_BABY) { found = true; tell(EE_FOUND); return; } tell(EE_OIL); }
    }
    void step(float dt) { spun += dt; while (spun >= DT) { spun -= DT; if (!found) tick(); } }
    // which way the bottle is, as somebody with a compass would say it
    bool sameRoom() const { const int a = h.roomAt(x, y); return a >= 0 && a == h.roomAt(oil[bottle].x, oil[bottle].y); }
    str toBottle() const { static const char* const W[] = { "East", "Southeast", "South", "Southwest", "West", "Northwest", "North", "Northeast" }; const float a = atan2f(oil[bottle].y - y, oil[bottle].x - x); return W[((int)roundf(a / (PI_ / 4)) + 16) & 7]; }
};

// ------------------------------------------------------------------ somebody who knows the way, for the tests
struct EpBot {
    static float off(float to, float yaw) { float a = to - yaw; while (a > PI_) a -= TAU; while (a < -PI_) a += TAU; return a; }
    std::vector<int> d; int goal = -1; float again = 0;
    void drive(EpGame& G, float dt) {
        G.ahead = G.side = G.steer = 0; again -= dt; const EpBottle& b = G.oil[G.bottle]; if (d.empty()) d = G.h.steps((int)b.x, (int)b.y);
        const int c = EpHouse::at((int)G.x, (int)G.y); int to = c; for (int s : { 1, -1, EN, -EN }) if (d[c + s] >= 0 && d[c + s] < d[to]) to = c + s;
        const float gx = to == c ? b.x : to % EN + .5f, gy = to == c ? b.y : to / EN + .5f, a = off(atan2f(gy - G.y, gx - G.x), G.yaw); G.steer = a > .1f ? 1 : a < -.1f ? -1 : 0; const int q = G.h.door[to];
        if (q >= 0 && G.h.doors[q].open < .85f) { if (fabsf(a) < .3f && !G.h.doors[q].opening && again <= 0) { G.use = true; again = .5f; } return; }
        if (fabsf(a) < .5f) G.ahead = 1;
    }
};
