// leaders_play.h - World Leaders, the rules: the city, how a pile flies, what it breaks, and how the other leader aims and types.
// No window and no sound in here, so the self test can play thousands of rounds. The window is in leaders.h.
#pragma once

static const int WL_W = 640, WL_H = 400, WL_STREET = 382;    // the screen, and where the houses stand
static const int WL_TALL = 35;                               // a leader without the hat
static const int WL_HOLE = 15, WL_BIGHOLE = 42;              // how much one pile takes away, and how much a hit does
// the colors of that time
static const u32 WL_BLUE = 0x0000AA, WL_POOP = 0xAA5500, WL_LIGHT = 0xFFAA55, WL_YELLOW = 0xFFFF55, WL_GRAY = 0xAAAAAA, WL_DARK = 0x555555;

struct WlMan { int x = 0, y = 0; bool there = true; };       // x: his middle, y: the roof under his shoes

// ------------------------------------------------------------------ the city
struct WlCity {
    u64 bits[WL_H][WL_W / 64] = {};                          // one bit for each dot: is there still a house
    std::vector<u32> paint = std::vector<u32>((size_t)WL_W * WL_H);        // what the houses look like
    std::vector<u8> dirt = std::vector<u8>((size_t)WL_W * WL_H);           // 0 clean, 1 brown, 2 the light bits in it
    struct House { int x, w, top; }; std::vector<House> houses;
    WlMan man[2]; int wind = 0; bool changed = true;

    static bool on(int x, int y) { return x >= 0 && y >= 0 && x < WL_W && y < WL_H; }
    bool solid(int x, int y) const { return on(x, y) && bits[y][x >> 6] >> (x & 63) & 1; }
    void set(int x, int y, bool b) {
        if (!on(x, y)) return;
        const u64 m = 1ull << (x & 63);
        if (b) bits[y][x >> 6] |= m; else bits[y][x >> 6] &= ~m;
    }
    void build(Rng& g) {
        memset(bits, 0, sizeof bits); std::fill(dirt.begin(), dirt.end(), (u8)0); houses.clear(); changed = true;
        static const u32 C[] = { 0xAA0000, 0x00AAAA, WL_GRAY };
        const int shape = g.i(6);                            // climbing, falling, a valley, or most often a hill
        for (int x = 2; x < WL_W - 2;) {
            int w = 38 + g.i(36); if (WL_W - 2 - (x + w) < 38) w = WL_W - 2 - x;
            w = std::min(w, 84);
            const float at = (x + w / 2) / (float)WL_W, k = shape == 0 ? at : shape == 1 ? 1 - at : shape == 2 ? fabsf(at * 2 - 1) : 1 - fabsf(at * 2 - 1);
            const int h = 45 + (int)(k * 95) + g.i(90), top = WL_STREET - h; const u32 c = C[g.i(3)];
            for (int j = top; j < WL_STREET; j++) for (int i = x; i < x + w; i++) { set(i, j, true); paint[(size_t)j * WL_W + i] = c; }
            for (int i = x + 4; i + 3 < x + w - 1; i += 10) for (int j = top + 4; j + 6 < WL_STREET - 3; j += 15) {
                const u32 light = g.ch(.76f) ? WL_YELLOW : WL_DARK;
                for (int b = 0; b < 6; b++) for (int a = 0; a < 4; a++) paint[(size_t)(j + b) * WL_W + i + a] = light;
            }
            houses.push_back({ x, w, top }); x += w + 2;
        }
        for (int s = 0; s < 2; s++) {
            const int k = 1 + g.i(2); const House& h = houses[s ? houses.size() - 1 - k : k];
            man[s] = { h.x + h.w / 2, h.top, true };
        }
        wind = g.i(21) - 10; if (g.ch(.3f)) wind += wind > 0 ? 5 : -5;
    }

    // is this dot, with a pile around it, on him
    bool body(int s, float x, float y) const {
        const float dx = fabsf(x - man[s].x), dy = y - (man[s].y - WL_TALL);
        return man[s].there && dy > -4 && dy < WL_TALL + 2 && dx <= (dy < 12 ? 10 : 12);
    }
    // how far it is from him, 0 for a hit
    float away(int s, float x, float y) const {
        const float dx = std::max(0.f, fabsf(x - man[s].x) - 12), dy = std::max(0.f, std::max(man[s].y - WL_TALL - y, y - man[s].y));
        return hypotf(dx, dy);
    }
    void stain(int x, int y, u8 c, bool sky) { if (on(x, y) && (sky || solid(x, y))) { dirt[(size_t)y * WL_W + x] = c; changed = true; } }
    void blob(int x, int y, int r, Rng& g, bool sky) {
        auto lump = [&](int cx, int cy, int q, u8 c) { for (int j = -q; j <= q; j++) for (int i = -q; i <= q; i++) if (i * i + j * j <= q * q + 1) stain(cx + i, cy + j, c, sky); };
        if (r < 2) { lump(x, y, r, 1); return; }
        for (int k = 3 + g.i(3); k > 0; k--) lump(x + g.i(r * 3) - r * 3 / 2, y + g.i(r * 2) - r, 1 + g.i(r), 1);   // lumps that hang together
        lump(x, y, r, 1); lump(x - r / 2, y - r / 2, r > 3 ? 1 : 0, 2);
        for (int k = r + g.i(5); k > 0; k--) { const float a = g.r(0, TAU), d = r * g.r(1.7f, 3.4f); stain(x + (int)(d * cosf(a)), y + (int)(d * sinf(a)), 1, sky); }
        for (int k = g.i(3); k > 0; k--) {                   // and some of it runs down
            const int u = x + g.i(r * 2) - r, wide = 1 + (r > 2), n = r + g.i(r * 3 + 4);
            for (int j = 0; j < n; j++) for (int i = 0; i < wide; i++) stain(u + i, y + j, 1, sky);
        }
    }
    // the hole, and what sticks to its edge
    void blast(int cx, int cy, int r, Rng& g) {
        const int seed = (int)g.next();
        for (int y = cy - r * 2; y <= cy + r * 2; y++) for (int x = cx - r * 2; x <= cx + r * 2; x++) {
            if (!on(x, y)) continue;
            const float d = hypotf((float)x - cx, (float)y - cy);
            if (d <= r) { set(x, y, false); dirt[(size_t)y * WL_W + x] = 0; continue; }
            const int ray = (int)((atan2f((float)y - cy, (float)x - cx) + PI_) * 5);
            if (d <= r * (1.12f + .42f * hashf(ray, 1, seed))) stain(x, y, hashf(x, y, seed) < .07f ? 2 : 1, false);
        }
        changed = true;
    }
    bool stands(int s) const {
        if (man[s].y >= WL_STREET) return true;
        int n = 0; for (int i = -7; i <= 7; i++) n += solid(man[s].x + i, man[s].y);
        return n >= 3;
    }
};

// ------------------------------------------------------------------ a pile in the air
enum { WL_FLIES, WL_GONE, WL_HOUSE, WL_MAN0, WL_MAN1 };
struct WlShot {
    float x0 = 0, y0 = 0, vx = 0, vy = 0, pull = 0, dt = .05f, x = 0, y = 0; int n = 0, who = 0;
    WlShot() {}
    // angle 0 is straight at the other one, 90 is up
    WlShot(const WlCity& c, int s, int angle, int speed) : who(s) {
        const float a = angle * PI_ / 180; vx = speed * cosf(a) * (s ? -1 : 1); vy = speed * sinf(a); pull = c.wind / 5.f;
        x = x0 = c.man[s].x + (vx < 0 ? -14.f : 14.f); y = y0 = c.man[s].y - WL_TALL - 5.f; dt = 2 / std::max(40.f, (float)speed);
    }
    int step(const WlCity& c) {
        const float t = ++n * dt; x = x0 + 1.12f * (vx * t + .5f * pull * t * t); y = y0 + 1.12f * (.5f * 9.8f * t * t - vy * t);
        if (x < -8 || x > WL_W + 8) return WL_GONE;
        for (int s = 0; s < 2; s++) if (c.body(s, x, y) && (s != who || vy < 9.8f * t)) return WL_MAN0 + s;   // his own only when it comes down again
        if (y >= WL_STREET) return WL_HOUSE;
        const int X = (int)x, Y = (int)y;
        return c.solid(X, Y) || c.solid(X - 3, Y) || c.solid(X + 3, Y) || c.solid(X, Y - 3) || c.solid(X, Y + 3) ? WL_HOUSE : WL_FLIES;
    }
    int fly(const WlCity& c) { int r; do r = step(c); while (r == WL_FLIES && n < 20000); return r; }
};

// ------------------------------------------------------------------ the one on the right
// He tries every whole number in his head, a few angles at a time while he seems to think. Then he picks one that does what this
// throw has to do: the first misses by a bit, the second by very little, the third hits 9 times out of 10, the fourth always.
struct WlAim {
    struct Try { int a, v, end; float off; }; std::vector<Try> all; int next = LOW; static const int LOW = 22, TOP = 84;
    bool done() const { return next > TOP; }
    void think(const WlCity& c, int angles) {
        for (; angles > 0 && !done(); angles--, next++) for (int v = 24; v <= 140; v++) {
            WlShot s(c, 1, next, v); const int e = s.fly(c); all.push_back({ next, v, e, e == WL_MAN0 ? 0 : c.away(0, s.x, s.y) });
        }
    }
    static float missFrom(int nth) { return nth == 1 ? 32.f : 6.f; }
    static float missTo(int nth) { return nth == 1 ? 85.f : 22.f; }
    // nth: 1 for his first throw. last: what he typed the time before
    Try choose(int nth, const Try* last, Rng& g) const {
        const bool hit = nth > 3 || (nth == 3 && g.ch(.9f)); const Try* best = nullptr; float top = -1e9f;
        for (float wide = 0; wide < 700 && !best; wide += 25) for (auto& t : all) {
            if (hit ? t.end != WL_MAN0 : t.end != WL_HOUSE || t.off < missFrom(nth) || t.off > missTo(nth) + wide) continue;
            float s = g.r(0, 3);                             // people like round numbers, and then they change one of them a little
            if (!last) s += (t.a % 5 == 0) * 4.f + (t.v % 5 == 0) * 4.f + (t.v % 10 == 0) - fabsf(t.a - 52.f) * .06f;
            else s += (t.a == last->a) * 5.f - fabsf((float)t.a - last->a) * .12f - fabsf((float)t.v - last->v) * .05f + (t.a % 5 == 0);
            if (s > top) { top = s; best = &t; }
        }
        if (best) return *best;
        return { 60, 70, WL_HOUSE, 0 };
    }
};
// How he types: looks first, two digits quickly, sometimes the key next to it, sometimes he changes his mind. '\b' takes one back, '\n' is Enter
struct WlHand {
    struct Key { float wait; char c; }; std::vector<Key> keys; size_t at = 0; float t = 0;
    void number(int n, float look, Rng& g) {
        const str s = std::to_string(n); float wait = look;
        if (g.ch(.13f)) {                                    // no, wait
            const str was = std::to_string(clampv(n + (g.ch(.5f) ? 5 : -5), 10, 140)); size_t same = 0;
            while (same < std::min(was.size(), s.size()) && was[same] == s[same]) same++;
            for (char c : was) { keys.push_back({ wait, c }); wait = g.r(.12f, .34f); }
            wait = g.r(.7f, 1.5f); for (size_t i = same; i < was.size(); i++) { keys.push_back({ wait, '\b' }); wait = g.r(.12f, .2f); }
            wait = g.r(.25f, .6f); for (size_t i = same; i < s.size(); i++) { keys.push_back({ wait, s[i] }); wait = g.r(.12f, .34f); }
        } else for (size_t i = 0; i < s.size(); i++) {
            if (g.ch(.08f)) {                                // the wrong one
                const char near_ = s[i] == '9' ? '8' : (char)(s[i] + 1);
                keys.push_back({ wait, near_ }); keys.push_back({ g.r(.3f, .65f), '\b' }); wait = g.r(.14f, .3f);
            }
            keys.push_back({ wait, s[i] }); wait = i && s[i] == s[i - 1] ? g.r(.09f, .15f) : g.r(.13f, .42f);
        }
        keys.push_back({ g.r(.22f, .8f), '\n' });
    }
    void plan(const WlAim::Try& to, const WlAim::Try* last, Rng& g) {
        keys.clear(); at = 0; t = 0;
        number(to.a, last && last->a == to.a ? g.r(.3f, .8f) : g.r(.7f, 1.9f), g); number(to.v, last ? g.r(.6f, 1.8f) : g.r(.4f, 1.2f), g);
    }
    float seconds() const { float s = 0; for (auto& k : keys) s += k.wait; return s; }
    char tick(float dt) {                                    // the key that goes down now, or 0
        if (at >= keys.size()) return 0;
        t += dt; if (t < keys[at].wait) return 0;
        t = 0; return keys[at++].c;
    }
};
