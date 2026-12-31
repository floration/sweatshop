// jugo_play.h - the rules of Jugo's five games, without any picture or sound. Each game is a Game with step(); what happens is told in ev.
// The pictures are in jugo_stage.h, the window in jugo.h. Everything that decides how hard it is stands at the top of its game.
#pragma once
#include "gfx.h"

namespace jg {
enum Press { LEFT = 1, RIGHT = 2, UP = 4, DOWN = 8, ACT = 16 };
struct In { int hit = 0, held = 0; };                       // what was pressed just now, and what is held
enum What { GOT, HOP, BUMP, DIE, SPLASH, WARN, HONK, FUEL, WIN, STEP, WAKE, SNORE, THROW, CLEAR, TURN, SAFE, JUMP, DUCK, CARRY, LAND };
struct Ev { What w; float x = 0, y = 0; int n = 0; };
static const int NEED = 1000;                               // so many points in each of the first four open the last one
static const int LIVES = 3, PER_LIFE = 100;

struct Game {
    Rng g; float t = 0; int lives = LIVES, score = 0, got = 0, why = 0; bool down = false, won = false; std::vector<Ev> ev;
    explicit Game(u64 seed) : g(seed) {}
    virtual ~Game() {}
    virtual void step(float dt, In in) = 0;                 // not while he is down
    virtual void again() = 0;                               // the next life begins
    virtual float part() const = 0;                         // how much of the way is done, 0 to 1
    void tell(What w, float x = 0, float y = 0, int n = 0) { ev.push_back({ w, x, y, n }); }
    void item(int points, float x = 0, float y = 0) { got++; score += points; tell(GOT, x, y, points); }
    void die(int reason) { if (down || won) return; down = true; why = reason; lives--; tell(DIE, 0, 0, reason); }
    void finish() { if (won) return; won = true; score += PER_LIFE * lives; tell(WIN); }
    void revive() { down = false; ev.clear(); again(); }
};

// ------------------------------------------------------------------ 1. the Yugo 45. x: -1 to 1 is the road, z: meters
struct Road : Game {
    static constexpr float LEN = 2600, CRUISE = 33, FAST = 41, SLOW = 19, STEER = 1.75f, TANK = 27, AHEAD = 170, UNCLE_V = 22, TRUCK_V = 13; static const int PACK = 30;
    enum Kind { GOAT, HOLE, UNCLE, TRUCK, ITEM, CAN }; enum Why { BY_GOAT, BY_UNCLE, BY_TRUCK, NO_FUEL };
    struct Thing { Kind k; float z, x, v = 0, at = 0; bool on = false, done = false; }; std::vector<Thing> things;      // at: where he is when it begins to drive
    float z = 0, x = .5f, v = 0, fuel = 1, bump = 0, lean = 0, paid = 0; int broken = 0;
    static float bend(float z) { const float k = smooth(60, 260, z) * (1 - smooth(LEN - 160, LEN - 30, z)); return k * (.75f * sinf(z * .0105f) + .55f * sinf(z * .0231f + 1.3f)); }
    static float hill(float z) { return 5.5f * sinf(z * .0113f) + 2.6f * sinf(z * .027f + 2); }
    explicit Road(u64 seed) : Game(seed) {
        float q = 95; int n = 0; while (q < LEN - 90) {     // one event after the other, closer together later
            const float hard = q / LEN; const int k = n++ % 7;
            if (k == 3 || (k == 6 && hard > .35f)) {         // an uncle comes towards us on our side, he is overtaking a truck
                const float meet_ = q + 60; const float s = (meet_ - AHEAD * CRUISE / (CRUISE + UNCLE_V)); things.push_back({ UNCLE, s + AHEAD, .5f, -UNCLE_V, s }); const float when = AHEAD / (CRUISE + UNCLE_V) + 1.15f; things.push_back({ TRUCK, s + when * (CRUISE + TRUCK_V), -.5f, -TRUCK_V, s }); q += 135;
            } else if (k == 1 || k == 5) { const float side = g.ch(.5f) ? .5f : -.5f; for (int i = 0; i < 3; i++) things.push_back({ ITEM, q + i * 9.f, side }); if (hard > .2f) things.push_back({ HOLE, q + 9, -side }); q += 46; }
            else if (k == 2) { things.push_back({ HOLE, q, g.r(-.6f, .6f) }); if (hard > .3f) things.push_back({ HOLE, q + 17, g.r(-.6f, .6f) }); things.push_back({ ITEM, q + 34, g.ch(.5f) ? .5f : -.5f }); q += 48; }
            else { const bool walks = g.ch(.35f + .5f * hard); const float side = g.ch(.5f) ? 1.f : -1.f; things.push_back({ GOAT, q, walks ? side * 1.1f : side * g.r(.1f, .6f), walks ? -side * g.r(.28f, .5f) : 0 }); if (hard > .45f) things.push_back({ GOAT, q + 3, side * 1.25f }); q += 44 - 10 * hard; things.push_back({ ITEM, q - 18, -side * .5f }); }
        }
        for (float c = 330; c < LEN - 60; c += 300) things.push_back({ CAN, c + g.r(-20, 20), g.ch(.5f) ? .5f : -.5f });
    }
    static float wide(Kind k) { return k == GOAT ? .36f : k == HOLE ? .36f : k == UNCLE || k == TRUCK ? .50f : .48f; }
    void step(float dt, In in) override {
        t += dt; const int way = ((in.held & RIGHT) != 0) - ((in.held & LEFT) != 0); lean += (way - lean) * std::min(1.f, dt * 9); bump = std::max(0.f, bump - dt);
        const bool gravel = fabsf(x) > 1; const float want = fuel <= 0 ? 0 : gravel ? 15.f : in.held & UP ? FAST : in.held & DOWN ? SLOW : CRUISE; v += clampv(want - v, -dt * (fuel <= 0 ? 14.f : 26.f), dt * 15);
        x = clampv(x + lean * STEER * dt * std::min(1.f, v / 20) - bend(z) * v * v * .00026f * dt, -1.35f, 1.35f); const float z0 = z; z += v * dt; if (fuel > 0) { fuel -= dt / TANK * (in.held & UP ? 1.25f : 1.f); if (fuel <= 0) { fuel = 0; tell(FUEL, 0, 0, 0); } } else if (v < .5f) { die(NO_FUEL); return; }
        paid += z - z0; while (paid >= 10) { paid -= 10; score++; }
        for (auto& q : things) {
            if (q.done) continue; if (!q.on && (q.v == 0 || (q.at ? z > q.at : q.z - z < 78))) { q.on = true; if (q.k == UNCLE) tell(HONK); }
            const float was = q.z - z0; if (q.on && q.v != 0) { if (q.k == GOAT) q.x = clampv(q.x + q.v * dt, -1.3f, 1.3f); else q.z += q.v * dt; }
            const float is = q.z - z; if (is < -30) { q.done = true; continue; } if (was < 1.4f || is > 1.6f) continue; if (fabsf(q.x - x) > wide(q.k)) continue; if (is < -4) continue;
            switch (q.k) {
            case ITEM: q.done = true; item(PACK, q.x); break;
            case CAN: q.done = true; fuel = std::min(1.f, fuel + .5f); tell(FUEL, 0, 0, 1); break;
            case HOLE: q.done = true; v *= .45f; bump = .6f; fuel = std::max(.02f, fuel - .05f); broken++; tell(BUMP, q.x); break;
            default: die(q.k == GOAT ? BY_GOAT : q.k == UNCLE ? BY_UNCLE : BY_TRUCK); return;
            }
        }
        if (z >= LEN) finish();
    }
    void again() override { for (auto& q : things) if (q.k != ITEM && q.k != CAN && q.z > z - 20 && q.z < z + 75) q.done = true; v = 8; x = .5f; lean = 0; fuel = std::max(fuel, .55f); }
    float part() const override { return sat(z / LEN); }
};

// ------------------------------------------------------------------ 3. the air mattresses. Rows go out into the bay, x: 1 is half a mattress and a bit
struct Bay : Game {
    static const int ROWS = 37, EACH = 12, ITEM_ = 60; static constexpr float APART = 1.5f, REACH = .58f, HOP_T = .36f, SKI_V = 4.6f, SKI_WARN = 1.25f;
    enum Why { WET, SANK, BY_SKI };
    struct Mat { bool is = false, item = false; float sunk = 0; int color = 0; }; struct Row { Mat m[3]; float amp = 0, w = 0, ph = 0; bool raft = false; }; std::vector<Row> rows;
    int row = 0, on = 1, best = 0, home = 0; float x = 0, off = 0; bool air = false; float airT = 0, fromX = 0, toX = 0; int fromRow = 0, toRow = 0, face = 0;
    struct Ski { bool on = false; int row = 0; float x = 0, dir = 1, wait = 0; } ski; float skiIn = 6;
    explicit Bay(u64 seed) : Game(seed) {
        rows.resize(ROWS); int gift = 0; for (int i = 0; i < ROWS; i++) {
            Row& r = rows[i]; r.raft = i % EACH == 0; const float hard = i / (float)ROWS; if (r.raft) { for (auto& m : r.m) m.is = true; continue; }
            r.amp = g.r(.35f, .6f) + .55f * hard; r.w = (g.r(.55f, .8f) + .65f * hard) * (g.ch(.5f) ? 1 : -1); r.ph = g.r(0, TAU); const int hole = g.ch(.15f + .4f * hard) ? g.i(3) : -1; for (int k = 0; k < 3; k++) { r.m[k].is = k != hole; r.m[k].color = g.i(4); }
            if (i % 2 || g.ch(.15f)) { int k = g.i(3); while (!r.m[k].is) k = (k + 1) % 3; r.m[k].item = true; gift++; }
        }
    }
    float slide(int r) const { const Row& q = rows[r]; return q.amp * sinf(q.w * t + q.ph); }
    float at(int r, int k) const { return (k - 1) * APART + slide(r); }
    float stay(int r) const { return 3.2f - 1.2f * r / ROWS; }      // so long a mattress carries him
    int under(int r, float px) const { if (rows[r].raft) return fabsf(px) < 2.6f ? clampv((int)floorf(px / APART + 1.5f), 0, 2) : -1; for (int k = 0; k < 3; k++) if (rows[r].m[k].is && fabsf(at(r, k) - px) < REACH && rows[r].m[k].sunk < stay(r)) return k; return -1; }
    void land() {
        air = false; const int k = under(toRow, toX); row = toRow; x = toX; if (k < 0) { tell(SPLASH, x, (float)row); die(WET); return; }
        on = k; off = rows[row].raft ? x : x - at(row, k); tell(LAND); Mat& m = rows[row].m[k]; if (m.item) { m.item = false; item(ITEM_, x, (float)row); } if (row > best) { score += 10 * (row - best); best = row; } if (rows[row].raft && row > home) { home = row; if (row < ROWS - 1) tell(SAFE); } if (row == ROWS - 1) finish();
    }
    void step(float dt, In in) override {
        t += dt; for (int r = 0; r < ROWS; r++) for (int k = 0; k < 3; k++) { Mat& m = rows[r].m[k]; if (rows[r].raft) continue; const bool here = !air && r == row && k == on; m.sunk = here ? m.sunk + dt : std::max(0.f, m.sunk - dt * .7f); }
        if (air) { airT += dt / HOP_T; x = mixf(fromX, toX, sat(airT)); if (airT >= 1) { land(); if (down || won) return; } }
        else {
            x = rows[row].raft ? off : at(row, on) + off; if (!rows[row].raft && rows[row].m[on].sunk >= stay(row)) { tell(SPLASH, x, (float)row); die(SANK); return; }
            const int way = in.hit & UP ? 0 : in.hit & LEFT ? 1 : in.hit & RIGHT ? 2 : in.hit & DOWN ? 3 : -1; if (way >= 0 && !(way == 3 && row == 0)) { air = true; airT = 0; face = way; fromRow = toRow = row; fromX = toX = x; if (way == 0) toRow++; if (way == 3) toRow--; if (way == 1) toX -= APART; if (way == 2) toX += APART; tell(HOP); }
        }
        if (!ski.on) { skiIn -= dt; if (skiIn <= 0 && row > 2) { const int r = std::min(ROWS - 2, row + g.i(2)); if (rows[r].raft) skiIn = .4f; else { ski = { true, r, 0, g.ch(.5f) ? 1.f : -1.f, SKI_WARN }; ski.x = -ski.dir * 3.6f; tell(WARN, ski.dir); } } }
        else if (ski.wait > 0) ski.wait -= dt;
        else { ski.x += ski.dir * SKI_V * dt; if (fabsf(ski.x) > 5) { ski.on = false; skiIn = g.r(2.6f, 4.2f) - 1.6f * row / ROWS; } if (!air && row == ski.row && fabsf(ski.x - x) < .52f) { die(BY_SKI); return; } }
    }
    void again() override { row = home; on = 1; off = x = 0; air = false; ski.on = false; skiIn = 4; for (auto& r : rows) for (auto& m : r.m) m.sunk = 0; }
    float part() const override { return best / (float)(ROWS - 1); }
};

// ------------------------------------------------------------------ 5. the big cheese. Three lanes; things come from behind us, so d counts from the camera to him
struct Cheese : Game {
    static constexpr float LEN = 1000, SEEN = 14, JUMP_T = .60f, DUCK_T = .50f, SHIFT = 8.5f; static const int ITEM_ = 15;
    enum Kind { ROCK, COW, LOG, WASH, PLATE }; enum Why { BY_ROCK, BY_COW, BY_LOG, BY_WASH };
    struct Thing { Kind k; float z; int lane; bool done = false; float high = 0; }; std::vector<Thing> things; float z = 0, x = 0, jump = 0, duck = 0; int lane = 0;
    float speed() const { return 9.5f + 4.8f * sat(z / LEN) ; }
    float height() const { return jump > 0 ? sinf(PI_ * (1 - jump / JUMP_T)) : 0; }
    explicit Cheese(u64 seed) : Game(seed) {
        float q = 32; int before = -1; while (q < LEN - 25) {
            const float hard = q / LEN; int k = g.i(6); if (k == before) k = (k + 1) % 6; before = k; const int free = g.i(3) - 1; const float v = 9.5f + 4.8f * hard;
            if (k < 2) { for (int l = -1; l <= 1; l++) if (l != free) things.push_back({ g.ch(.45f) ? COW : ROCK, q, l }); things.push_back({ PLATE, q, free }); }
            else if (k == 2) { things.push_back({ LOG, q, 0 }); if (g.ch(.6f)) things.push_back({ PLATE, q, free, false, 1 }); }
            else if (k == 3) { things.push_back({ WASH, q, 0 }); things.push_back({ PLATE, q + 2.5f, free }); }
            else if (k == 4) { for (int i = 0; i < 3; i++) things.push_back({ PLATE, q + i * 3.2f, free }); things.push_back({ COW, q + 3.2f, free == 0 ? (g.ch(.5f) ? 1 : -1) : 0 }); q += 5; }
            else { things.push_back({ ROCK, q, free }); things.push_back({ PLATE, q, free == 1 ? -1 : free + 1 }); }
            q += v * (1.42f - .52f * hard);
        }
    }
    void step(float dt, In in) override {
        t += dt; const float z0 = z; z += speed() * dt; score += (int)(z / 4) - (int)(z0 / 4); jump = std::max(0.f, jump - dt); duck = std::max(0.f, duck - dt);
        if (in.hit & LEFT && lane > -1) { lane--; tell(HOP); } if (in.hit & RIGHT && lane < 1) { lane++; tell(HOP); } if (in.hit & UP && jump <= .08f) { jump = JUMP_T; duck = 0; tell(JUMP); } if (in.hit & DOWN && jump <= .15f) { duck = DUCK_T; jump = 0; tell(DUCK); } if (in.held & DOWN && duck > 0) duck = std::max(duck, .1f);
        x += clampv(lane - x, -dt * SHIFT, dt * SHIFT); const float h = height();
        for (auto& q : things) {
            if (q.done || q.z > z || q.z < z0 - 1) continue; q.done = q.k == PLATE; const bool same = q.k == LOG || q.k == WASH || fabsf(q.lane - x) < .55f; if (!same) continue;
            if (q.k == PLATE) { if ((h > .3f) == (q.high > 0) || (q.high == 0 && h < .75f)) item(ITEM_, (float)q.lane); continue; }
            const bool safe = q.k == WASH ? duck > 0 : q.k == COW ? false : h > .28f; if (!safe) { die(q.k); return; }
        }
        if (z >= LEN) finish();
    }
    void again() override { for (auto& q : things) if (q.k != PLATE && q.z > z - 3 && q.z < z + 17) q.done = true, q.z = -99; lane = 0; x = jump = duck = 0; }
    float part() const override { return sat(z / LEN); }
};

// ------------------------------------------------------------------ 6. the cellar of his mother-in-law. Rooms are at odd places of the grid
struct Cellar : Game {
    static const int ITEM_ = 40, FRESH = 100; static constexpr float WALK = .26f, SPIN = .22f; static constexpr int SIZE[3] = { 9, 11, 13 }, GIFTS[3] = { 4, 5, 6 }; static constexpr float LOOK_[3] = { 7, 8, 9 }, SPARE[3] = { 13, 14, 15 };
    enum Why { SHE_CAME };
    int level = 0, n = 9, px = 1, py = 1, dir = 1, ox = 1, oy = 1, odir = 1, exitX = 0, exitY = 0, shortest = 0; std::vector<u8> wall; struct Gift { int x, y, kind; bool done; }; std::vector<Gift> gifts; float move = 0, turn = 0, map = 0, left = 0, all = 0, bonus = 0; std::vector<int> way;      // way: the cells from here to the door
    static int dx(int d) { return d == 1 ? 1 : d == 3 ? -1 : 0; } static int dy(int d) { return d == 0 ? -1 : d == 2 ? 1 : 0; }
    bool solid(int x, int y) const { return x < 0 || y < 0 || x >= n || y >= n || wall[(size_t)y * n + x]; }
    std::vector<int> path(int x, int y, int tx, int ty) const {
        std::vector<int> from((size_t)n * n, -1), q = { y * n + x }; from[q[0]] = q[0]; for (size_t i = 0; i < q.size(); i++) for (int d = 0; d < 4; d++) { const int a = q[i] % n + dx(d), b = q[i] / n + dy(d); if (!solid(a, b) && from[(size_t)b * n + a] < 0) { from[(size_t)b * n + a] = q[i]; q.push_back(b * n + a); } }
        std::vector<int> o; int c = ty * n + tx; if (from[c] < 0) return o; while (c != y * n + x) { o.push_back(c); c = from[c]; } std::reverse(o.begin(), o.end()); return o;
    }
    void build() {
        n = SIZE[level]; wall.assign((size_t)n * n, 1); std::vector<int> st = { n + 1 }; wall[n + 1] = 0;
        while (!st.empty()) { const int c = st.back(), x = c % n, y = c / n; int d[4], k = 0; for (int i = 0; i < 4; i++) { const int a = x + 2 * dx(i), b = y + 2 * dy(i); if (a > 0 && b > 0 && a < n && b < n && wall[(size_t)b * n + a]) d[k++] = i; } if (!k) { st.pop_back(); continue; } const int e = d[g.i(k)]; wall[(size_t)(y + dy(e)) * n + x + dx(e)] = 0; const int to = (y + 2 * dy(e)) * n + x + 2 * dx(e); wall[to] = 0; st.push_back(to); }
        for (int i = 0, k = 0; i < 200 && k < level + 1; i++) { const int x = 1 + g.i(n - 2), y = 1 + g.i(n - 2); if (!wall[(size_t)y * n + x] || (x & 1) == (y & 1)) continue; wall[(size_t)y * n + x] = 0; k++; }      // a few ways around
        px = ox = 1; py = oy = 1; dir = odir = solid(2, 1) ? 2 : 1; size_t far_ = 0; for (int y = 1; y < n; y += 2) for (int x = 1; x < n; x += 2) { const size_t l = path(1, 1, x, y).size(); if (l > far_) far_ = l, exitX = x, exitY = y; } shortest = (int)far_;
        gifts.clear(); for (int i = 0; i < 400 && (int)gifts.size() < GIFTS[level]; i++) { const int x = 1 + 2 * g.i(n / 2), y = 1 + 2 * g.i(n / 2); bool ok = (x != 1 || y != 1) && (x != exitX || y != exitY); for (auto& q : gifts) ok &= q.x != x || q.y != y; if (ok) gifts.push_back({ x, y, (int)gifts.size() & 1, false }); } fresh();
    }
    void fresh() { map = LOOK_[level]; all = left = SPARE[level] + shortest * .62f; move = turn = 0; way = path(px, py, exitX, exitY); }
    explicit Cellar(u64 seed) : Game(seed) { build(); }
    void step(float dt, In in) override {
        t += dt; if (map > 0) { map -= dt; if (in.hit & ACT) map = 0; return; }
        left -= dt; if (left <= 0) { left = 0; die(SHE_CAME); return; } const int b = (int)(left * 2); if (b != (int)((left + dt) * 2) && (left < 8 || b % 4 == 0)) tell(STEP, 0, 0, left < 8);
        if (move > 0) { move = std::max(0.f, move - dt / WALK); if (move <= 0) { ox = px; oy = py; for (auto& q : gifts) if (!q.done && q.x == px && q.y == py) { q.done = true; item(ITEM_); } if (px == exitX && py == exitY) { score += FRESH +(int)left * 4; tell(CLEAR); if (++level > 2) { level = 2; finish(); } else build(); } } return; }
        if (turn > 0) { turn = std::max(0.f, turn - dt / SPIN); if (turn <= 0) odir = dir; return; }
        const int k = in.hit | (in.held & UP); if (k & LEFT) { odir = dir; dir = (dir + 3) % 4; turn = 1; tell(TURN); } else if (k & RIGHT) { odir = dir; dir = (dir + 1) % 4; turn = 1; tell(TURN); } else if (k & DOWN) { odir = dir; dir = (dir + 2) % 4; turn = 1; tell(TURN); }
        else if (k & UP) { if (solid(px + dx(dir), py + dy(dir))) { if (in.hit & UP) tell(BUMP); } else { ox = px; oy = py; px += dx(dir); py += dy(dir); move = 1; tell(HOP); } }
    }
    void again() override { px = ox = py = oy = 1; dir = odir = solid(2, 1) ? 2 : 1; fresh(); }
    float part() const override { return won ? 1 : level / 3.f; }
};

// ------------------------------------------------------------------ 9. customs. Three places, five lanes. The guards sleep, one by one. He may only move while all of them do
struct Customs : Game {
    static const int STAGES = 3, LANES = 5, PER = 60, OVER = 150; static constexpr int ROWS_[3] = { 13, 16, 19 }, GUARDS[3] = { 2, 3, 3 }, CARTONS[3] = { 5, 6, 7 }, DOGS[3] = { 0, 1, 2 }; static constexpr float SHIFT_[3] = { 60, 75, 90 }, STEP_T = .24f, HEAVY = .022f, GRACE = .16f, MEAT_T = 5;
    enum Cell : u8 { FREE, BOX, CARTON, TIN }; enum Why { SEEN_, BITTEN, LAMP, SHIFT_ENDS }; enum Mood { SLEEP, STIR, LOOK };
    struct Guard { float row, side; Mood m = SLEEP; float left = 2, age = 0; }; struct Dog { int row; float x, dir, eat = 0; }; struct Meat { bool on = false; int row = 0, lane = 0; float t = 0; } meat;
    int stage = 0, rows = 13, row = 0, lane = 2, fromRow = 0, fromLane = 2, carry = 0, food = 2; float move = 0, moveT = 1, time = 60, caughtBy = 0; std::vector<u8> cell; std::vector<Guard> guards; std::vector<Dog> dogs; bool lamp = false; float lampT = 0, lampX = 0, lampY = 0;
    u8& at(int r, int l) { return cell[(size_t)r * LANES + l]; } u8 cellAt(int r, int l) const { return r < 0 || l < 0 || l >= LANES || r >= rows ? (u8)FREE : cell[(size_t)r * LANES + l]; }
    bool hidden() const { return cellAt(row + 1, lane) == BOX || cellAt(row, lane - 1) == BOX || cellAt(row, lane + 1) == BOX || cellAt(row - 1, lane) == BOX; }      // next to a crate nobody sees him
    bool asleep() const { for (auto& q : guards) if (q.m != SLEEP) return false; return true; } bool looked() const { for (auto& q : guards) if (q.m == LOOK) return true; return false; }
    float x() const { return mixf((float)lane, (float)fromLane, move); } float y() const { return mixf((float)row, (float)fromRow, move); }
    bool open_() const {                                    // whether there is a way through the crates
        std::vector<int> q = { 2 }; std::vector<u8> s((size_t)rows * LANES, 0); s[2] = 1; for (size_t i = 0; i < q.size(); i++) { const int r = q[i] / LANES, l = q[i] % LANES; if (r == rows - 1) return true; for (int d = 0; d < 4; d++) { const int a = r + (d == 0) - (d == 1), b = l + (d == 2) - (d == 3); if (a < 0 || b < 0 || a >= rows || b >= LANES || s[(size_t)a * LANES + b] || cellAt(a, b) == BOX) continue; s[(size_t)a * LANES + b] = 1; q.push_back(a * LANES + b); } } return false;
    }
    void build() {
        rows = ROWS_[stage]; do { cell.assign((size_t)rows * LANES, FREE); for (int r = 2; r < rows - 1; r++) { const bool dogRow = isDogRow(r); if (dogRow) continue; if (r % 2 == 0) { at(r, g.i(LANES)) = BOX; if (g.ch(.4f)) at(r, g.i(LANES)) = BOX; } if (g.ch(.22f + .13f * stage)) { const int l = g.i(LANES); if (at(r, l) == FREE) at(r, l) = TIN; } } } while (!open_());
        for (int i = 0, k = 0; i < 900 && k < CARTONS[stage]; i++) { const int r = 1 + (k * (rows - 3) / CARTONS[stage]) + g.i(2), l = g.i(LANES); if (at(r, l) != FREE || (cellAt(r + 1, l) == BOX && cellAt(r - 1, l) == BOX)) continue; at(r, l) = CARTON; k++; }
        row = fromRow = 0; lane = fromLane = 2; move = 0; carry = 0; food = 2; time = SHIFT_[stage]; meat.on = false; guards.clear(); for (int i = 0; i < GUARDS[stage]; i++) guards.push_back({ 2.5f + i * (rows - 5.f) / std::max(1, GUARDS[stage] - 1), i & 1 ? 1.f : -1.f, SLEEP, 2.4f + i * 1.3f }); dogs.clear(); for (int i = 0; i < DOGS[stage]; i++) dogs.push_back({ dogRow(i), g.r(0, 4), g.ch(.5f) ? 1.f : -1.f }); lamp = stage > 0; lampT = 0; lampAt();
    }
    int dogRow(int i) const { return stage == 1 ? 9 : i ? 13 : 6; } bool isDogRow(int r) const { for (int i = 0; i < DOGS[stage]; i++) if (dogRow(i) == r) return true; return false; }
    void lampAt() { const float s = .55f + .12f * stage; lampX = 2 + 2.6f * sinf(lampT * s * 1.31f + .5f); lampY = rows * .56f + rows * .34f * sinf(lampT * s * .43f + 1.2f); }
    explicit Customs(u64 seed) : Game(seed) { build(); }
    void wakeAll() { for (auto& q : guards) if (q.m == SLEEP) { q.m = STIR; q.age = 0; q.left = .55f; } tell(WAKE); }
    void step(float dt, In in) override {
        t += dt; time -= dt; if (time <= 0) { time = 0; die(SHIFT_ENDS); return; }
        for (auto& q : guards) { q.age += dt; q.left -= dt; if (q.left > 0) continue; q.age = 0; if (q.m == SLEEP) { q.m = STIR; q.left = .75f - .08f * stage; tell(WAKE); } else if (q.m == STIR) { q.m = LOOK; q.left = g.r(.8f, 1.5f); } else { q.m = SLEEP; q.left = g.r(2.4f, 5.2f) - .3f * stage; tell(SNORE); } }
        if (lamp) { lampT += dt; lampAt(); } if (meat.on) { meat.t -= dt; if (meat.t <= 0) meat.on = false; }
        for (auto& d : dogs) { if (d.eat > 0) { d.eat -= dt; continue; } if (meat.on && abs(meat.row - d.row) <= 2) { const float to = (float)meat.lane; d.dir = to < d.x ? -1.f : 1.f; d.x += clampv(to - d.x, -dt * 3, dt * 3); if (fabsf(to - d.x) < .1f) { d.eat = MEAT_T; meat.on = false; tell(GOT, 0, 0, 0); } continue; } d.x += d.dir * dt * (1.15f + .25f * stage); if (d.x < 0) d.x = 0, d.dir = 1; if (d.x > 4) d.x = 4, d.dir = -1; }
        if (move > 0) {
            move = std::max(0.f, move - dt / moveT); if (move <= 0) { fromRow = row; fromLane = lane; u8& c = at(row, lane); if (c == CARTON) { c = FREE; carry++; tell(CARRY); } if (c == TIN) { c = FREE; wakeAll(); tell(BUMP); }
                if (row == rows - 1) { got += carry; score += carry * PER + OVER; tell(CLEAR, 0, 0, carry); if (++stage >= STAGES) { stage = STAGES - 1; finish(); } else build(); return; } }
        } else {
            int r = row, l = lane; if (in.hit & UP || (!(in.hit & 15) && in.held & UP)) r++; else if (in.hit & DOWN) r--; else if (in.hit & LEFT) l--; else if (in.hit & RIGHT) l++; if (in.hit & ACT && food > 0 && !dogs.empty()) { food--; int to = row + 1; for (auto& d : dogs) if (d.row >= row && d.row - row <= 4) { to = d.row; break; } meat = { true, std::min(rows - 1, to), lane, 7 }; tell(THROW); }
            if ((r != row || l != lane) && r >= 0 && l >= 0 && l < LANES) { if (cellAt(r, l) == BOX) { if (in.hit & 15) tell(TURN); } else { fromRow = row; fromLane = lane; row = r; lane = l; move = 1; moveT = STEP_T + HEAVY * carry; tell(HOP); } }
        }
        const bool safe = hidden(); if (move > 0 && !safe) for (auto& q : guards) if (q.m == LOOK && q.age > GRACE) { caughtBy = (float)(&q - guards.data()); die(SEEN_); return; }
        if (lamp && !safe && hypotf(x() - lampX, (y() - lampY)) < .72f) { die(LAMP); return; } for (auto& d : dogs) if (d.eat <= 0 && fabsf(y() - d.row) < .55f && fabsf(d.x - x()) < .62f) { die(BITTEN); return; }
    }
    void again() override { build(); }
    float part() const override { return won ? 1 : (stage + y() / rows) / STAGES; }
};
static const int GAMES = 5;
static std::unique_ptr<Game> make(int i, u64 seed) { switch (i) { case 0: return std::make_unique<Road>(seed); case 1: return std::make_unique<Bay>(seed); case 2: return std::make_unique<Cheese>(seed); case 3: return std::make_unique<Cellar>(seed); } return std::make_unique<Customs>(seed); }
}
