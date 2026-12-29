// diggy - flatten an island to fill a hole. Raw C++17 + Vulkan + Win32, no libraries.
#define Vtx DVtx      // ggscapes has a Vtx of its own in models.cpp
#include "world.h"
#include "sound.h"

static FILE* g_log; static bool g_focus = true, g_full, g_captured, g_keys[256], g_prev[256]; static int g_wheel; static float g_mx, g_my; static HWND g_wnd; static WINDOWPLACEMENT g_wp = { sizeof(WINDOWPLACEMENT) }; static char g_dir[MAX_PATH];
void logf_(const char* fmt, ...) { if (!g_log) return; va_list a; va_start(a, fmt); vfprintf(g_log, fmt, a); va_end(a); fputc('\n', g_log); fflush(g_log); }
void fatal(const char* fmt, ...) { char b[1024]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); LOG("FATAL: %s", b); MessageBoxA(g_wnd, b, "diggy", MB_OK | MB_ICONERROR); ExitProcess(1); }
static bool edge(int k) { return g_keys[k] && !g_prev[k]; }

struct Dig { const char* name; float price, vol, r, wait; bool rock; float size; };      // size: of the machine, 0 for hand tools
static const Dig DIGS[] = { { "bare hands", 0, .03f, .9f, .4f, false, 0 }, { "trowel", 15, .08f, .9f, .38f, false, 0 }, { "spade", 60, .24f, 1.0f, .5f, false, 0 }, { "huge shovel", 250, .65f, 1.4f, .55f, false, 0 },
    { "mini digger", 1500, 3, 2.1f, .75f, true, 1 }, { "excavator", 9000, 12, 3.4f, .8f, true, 1 }, { "giant excavator", 55000, 45, 5.6f, .8f, true, 2 }, { "island eater", 200000, 160, 10, .65f, true, 3.4f } };
struct Haul { const char* name; float price, cap; };
static const Haul HAULS[] = { { "pockets", 0, .12f }, { "bucket", 20, .5f }, { "wheelbarrow", 120, 2.5f }, { "cart", 500, 10 }, { "dump truck", 4000, 60 }, { "monster truck", 30000, 400 }, { "dirt cannon", 120000, 1e9f } };
struct Extra { const char* name; float price; const char* what; };
static const Extra EXTRAS[] = { { "pickaxe", 50, "hand tools can dig rock" }, { "axe", 40, "cut trees, sell wood" }, { "chainsaw", 600, "cut trees fast" }, { "running shoes", 100, "walk faster" }, { "rocket shoes", 2500, "a lot faster" } };
enum { X_PICK, X_AXE, X_SAW, X_SHOES, X_ROCKET }; static const int ND = 8, NH = 7, NX = 5; static const float PAY = 10;
static const vec3 GUY = { 4.6f, FLOORY, 3.4f };

struct Bit { vec3 p, v; float life, s; vec3 c; }; struct Falling { int m; vec3 p; float yaw, s, t; };
struct SaveHead { u32 magic, objs; double filled, money; int dig, digOwn, haul, extras, goodsN; float load, goods, x, z, yaw; };

struct Game {
    World W; Sound S; double money = 0, filled = 0; int dig = 0, digOwn = 0, haul = 0, extras = 0, goodsN = 0; float load = 0, goods = 0; vec3 pos = V(0, FLOORY, 9), cart = V(2, FLOORY, 14); float vy = 0, yaw = 0, pitch = -.1f, cartYaw = 0, wait = 0, swing = 0, time = 0, msgT = 0, bob = 0, pourSnd = 0; bool ground = true, shop = false, paused = false, won = false, chopping = false; std::string msg; int sure = 0;
    std::vector<Bit> bits; std::vector<Falling> falls; vec3 cam, F, R, U; bool aimHit = false; vec3 aim; int aimObj = -1; std::string path; float curX = 0, curY = 0;
    bool has(int x) const { return extras >> x & 1; } bool machine() const { return DIGS[dig].size > 0; }
    void say(const std::string& s, float t = 3) { msg = s; msgT = t; }
    void save() { FILE* f = fopen(path.c_str(), "wb"); if (!f) return; SaveHead h = { 0x44494731, (u32)W.obj.size(), filled, money, dig, digOwn, haul, extras, goodsN, load, goods, pos.x, pos.z, yaw }; fwrite(&h, sizeof h, 1, f); fwrite(W.H.data(), 4, W.H.size(), f); for (Obj& o : W.obj) { u8 a = o.alive; fwrite(&a, 1, 1, f); } fclose(f); }
    void loadSave() {
        FILE* f = fopen(path.c_str(), "rb"); if (!f) return; SaveHead h; std::vector<float> H(W.H.size()); std::vector<u8> a(W.obj.size()); if (fread(&h, sizeof h, 1, f) == 1 && h.magic == 0x44494731 && h.objs == W.obj.size() && fread(H.data(), 4, H.size(), f) == H.size() && fread(a.data(), 1, a.size(), f) == a.size()) {
            W.H = H; for (size_t i = 0; i < a.size(); i++) W.obj[i].alive = a[i] != 0; filled = h.filled; money = h.money; dig = (int)clampf(h.dig, 0, ND - 1); digOwn = (int)clampf(h.digOwn, 0, ND - 1); haul = (int)clampf(h.haul, 0, NH - 1); extras = h.extras; goodsN = h.goodsN; load = h.load; goods = h.goods; pos = V(h.x, 0, h.z); if (len(pos) < 4) pos = V(0, 0, 9); pos.y = W.at(pos.x, pos.z); yaw = h.yaw; cart = pos + V(3, 0, 3); won = filled >= W.need; } fclose(f);
    }
    void restart() { W.H = W.H0; for (Obj& o : W.obj) { o.alive = true; o.hp = o.kind == K_BOULDER ? 6.f : 4.f; } W.emitAll(); money = filled = 0; dig = digOwn = haul = extras = goodsN = 0; load = goods = 0; pos = V(0, FLOORY, 9); cart = V(2, FLOORY, 14); yaw = 0; pitch = -.1f; vy = 0; won = false; bits.clear(); falls.clear(); }
    void puff(vec3 p, int n, float sp, float s, vec3 c) { for (int i = 0; i < n && bits.size() < 1500; i++) bits.push_back({ p + V(rnd(-s, s), .1f, rnd(-s, s)) * 2, V(rnd(-sp, sp), rnd(sp * .6f, sp * 1.8f), rnd(-sp, sp)), rnd(.5f, 1.1f), s * rnd(.5f, 1.3f), c * rnd(.8f, 1.2f) }); }
    void fell(Obj& o, bool quiet = false) { o.alive = false; W.emitObj(o); goods += MODELS[o.m].worth * o.s; goodsN++; if (o.kind == K_TREE && falls.size() < 6) falls.push_back({ o.m, V(o.x, W.at(o.x, o.z), o.z), o.yaw, o.s, 0 }); else puff(V(o.x, W.at(o.x, o.z) + .5f, o.z), 14, 2.5f, .12f, V(.45f, .43f, .4f)); if (!quiet) S.play(S_CHOP); }
    void deposit(float v) { filled += v; money += v * PAY; if (!won && filled >= W.need) { won = true; say("The hole is full. The island is gone. He says thanks.", 20); S.play(S_BUY); } }

    void look() {
        F = dirFrom(yaw, pitch); R = norm(cross(F, UP)); U = cross(R, F); const Dig& d = DIGS[dig]; float reach = 3.4f, far_ = 3.4f; cam = pos + UP * (1.65f + sinf(bob * 2) * .035f); aimObj = -1; aimHit = false;
        if (machine() && !fallingIn()) { float k = dig == 4 ? .75f : d.size; cam = pos + UP * (5.5f * k) - F * (9 * k); cam.y = tmax(cam.y, W.at(cam.x, cam.z) + 1); reach = (dig == 4 ? 4.5f : 8.5f * d.size); far_ = 26 * k + 12; }
        for (float t = .3f; t < far_; t += .1f) {
            vec3 q = cam + F * t; float g = W.at(q.x, q.z); if (!machine()) { for (int i = 0; i < (int)W.obj.size(); i++) { const Obj& o = W.obj[i]; if (!o.alive || o.kind == K_DECO) continue; float r = o.kind == K_TREE ? .45f : o.kind == K_BOULDER ? 1.3f * o.s : .4f, dx = o.x - q.x, dz = o.z - q.z; if (dx * dx + dz * dz < r * r && q.y < g + (o.kind == K_LOOT ? .5f : MODELS[o.m].top * o.s) && q.y > g - .3f) { aimObj = i; aim = q; return; } } }
            if (q.y <= g) { aim = q; aimHit = true; break; } }
        if (machine()) { if (!aimHit) aim = pos + flat(F) * reach; vec3 e = flat(aim - pos); float l = len(e), lo = reach * .45f; vec3 n = l > .1f ? e * (1 / l) : dirFrom(yaw, 0); l = clampf(l, lo, reach); aim = pos + n * l; aim.y = W.at(aim.x, aim.z); aimHit = true; }
    }
    bool fallingIn() const { return pos.y < FLOORY - .6f && pos.x * pos.x + pos.z * pos.z < 4; }
    void act() {
        const Dig& d = DIGS[dig]; chopping = false;
        if (aimObj >= 0) {
            Obj& o = W.obj[aimObj]; if (o.kind == K_LOOT) { fell(o, true); S.play(S_COIN, .7f); wait = .25f; return; }
            bool tree = o.kind == K_TREE; if (tree ? !(has(X_AXE) || has(X_SAW)) : !has(X_PICK)) { say(tree ? "You need an axe for that. He sells them." : "You need a pickaxe for that. He sells them."); wait = .4f; return; }
            chopping = true; swing = 1; wait = tree && has(X_SAW) ? .15f : .5f; o.hp -= 1; S.play(S_CHOP, .8f); puff(aim, 6, 1.5f, .04f, tree ? V(.7f, .5f, .3f) : V(.5f, .5f, .5f)); if (o.hp <= 0) fell(o); return;
        }
        if (!aimHit) return; float room = HAULS[haul].cap - load; if (room < .001f) { say(haul ? "Full. Take it to the hole." : "Your pockets are full. Take it to the hole."); S.play(S_NO, .5f); wait = .6f; return; }
        int why; float got = W.dig(aim, d.r, tmin(d.vol, room), d.rock || has(X_PICK), why); wait = d.wait; if (got <= 0) { say(why == 2 ? "That is rock. You need a pickaxe." : "It is already flat here."); S.play(S_NO, .4f); wait = .5f; return; }
        swing = 1; S.play(machine() ? S_ENGINE : S_DIG); if (machine()) S.play(S_DIG); vec3 dirt = W.rock[W.cellId(aim.x, aim.z)] ? V(.42f, .39f, .37f) : V(.5f, .32f, .18f); puff(aim, machine() ? 26 : 8, machine() ? 3.5f : 1.5f, machine() ? .16f * d.size : .05f, dirt);
        if (machine()) for (Obj& o : W.obj) if (o.alive && (o.x - aim.x) * (o.x - aim.x) + (o.z - aim.z) * (o.z - aim.z) < d.r * d.r) fell(o, true);
        if (haul == NH - 1) { deposit(got); for (int i = 0; i < 18 && bits.size() < 1500; i++) { float T = rnd(1.6f, 2.3f); vec3 a = aim + V(rnd(-1, 1), 1, rnd(-1, 1)), v = (V(rnd(-.6f, .6f), FLOORY - 1, rnd(-.6f, .6f)) - a) * (1 / T); v.y += 9 * T / 2; bits.push_back({ a, v, T, rnd(.15f, .5f), dirt }); } } else load += got;
    }
    void update(float dt) {
        time += dt; msgT -= dt; wait -= dt; swing = tmax(0.f, swing - dt * 3.2f);
        for (size_t i = 0; i < bits.size();) { Bit& b = bits[i]; b.life -= dt; b.v.y -= 9 * dt; b.p += b.v * dt; if (b.life <= 0) { b = bits.back(); bits.pop_back(); } else i++; }
        for (size_t i = 0; i < falls.size();) { falls[i].t += dt; if (falls[i].t > 2) falls.erase(falls.begin() + i); else i++; }
        if (shop || paused) { look(); return; }
        yaw = wrapAngle(yaw + g_mx * .0022f); pitch = clampf(pitch - g_my * .0022f, -1.5f, 1.5f); auto k = [](int a, int b) { return (float)(g_keys[a] || g_keys[b]); };
        vec3 f = dirFrom(yaw, 0), r = cross(f, UP), m = f * (k('W', VK_UP) - k('S', VK_DOWN)) + r * (k('D', VK_RIGHT) - k('A', VK_LEFT)); float l = len(m), sp = (has(X_ROCKET) ? 15.f : has(X_SHOES) ? 7.5f : 5.0f); if (g_keys[VK_SHIFT]) sp *= 1.35f; if (machine()) sp = tmax(sp, dig == 7 ? 14.f : 9.f);
        if (fallingIn()) { vy -= 20 * dt; pos.y += vy * dt; pos.x *= .9f; pos.z *= .9f; if (pos.y < tmax(-50.f, FLOORY + .2f - (float)(1 - filled / W.need) * W.depth)) { pos = V(0, FLOORY, 6); vy = 0; say("He fished you out. \"Dirt goes in there, not you.\"", 5); } }
        else {
            bool dropping = pos.y < FLOORY - .01f && pos.x * pos.x + pos.z * pos.z < HOLE_R * HOLE_R; if (l > .01f && !dropping) { m = m * (sp * dt / tmax(1.f, l)); int parts = (int)(len(m) / .2f) + 1; for (int p = 0; p < parts; p++) for (int ax = 0; ax < 2; ax++) { vec3 q = pos; if (ax) q.z += m.z / parts; else q.x += m.x / parts; float h = W.at(q.x, q.z), h0 = W.at(pos.x, pos.z); if (h < -1.0f && h < h0) continue; float st = m.x * m.x + m.z * m.z > 0 ? fabsf(ax ? m.z : m.x) / parts : 0; if (h - pos.y > .5f && h - h0 > st * 3.2f) continue; pos.x = q.x; pos.z = q.z; if (ground && h - pos.y < .6f) pos.y = tmax(pos.y - .4f, h); else pos.y = tmax(pos.y, h); } if (ground && !machine()) bob += dt * sp * 1.1f; }
            float g = W.at(pos.x, pos.z), hd = sqrtf(pos.x * pos.x + pos.z * pos.z); float top = FLOORY - (float)(1 - filled / W.need) * W.depth; if (hd < HOLE_R - .1f && top < FLOORY - 1 && !machine()) g = top;
            if (ground && g_keys[VK_SPACE] && !machine()) { vy = 6.2f; ground = false; } if (!ground || pos.y > g + .5f) { vy -= 18 * dt; pos.y += vy * dt; ground = false; } if (pos.y <= g) { pos.y = g; vy = 0; ground = true; }
            if (W.lava[W.cellId(pos.x, pos.z)] && W.H0[W.cellId(pos.x, pos.z)] - W.H[W.cellId(pos.x, pos.z)] < .05f && pos.y < g + .3f) { pos = V(0, FLOORY, 7); vy = 0; say("That was lava. He dragged you out and is not impressed.", 5); }
        }
        vec3 e = flat(pos - cart); float el = len(e), gap = haul == 5 ? 13.f : haul == 4 ? 8.f : 3.f; if (machine()) gap += 4 * DIGS[dig].size; if (el > gap) { cart += e * ((el - gap) / el); cartYaw = yawOf(e); } if (len(flat(cart)) < 4) cart += flat(cart) * .1f + V(.1f, 0, 0); cart.y = W.at(cart.x, cart.z);
        int step = g_wheel > 0 ? 1 : g_wheel < 0 ? -1 : 0; for (int i = 0; i < ND; i++) if (edge('1' + i)) { if (i <= digOwn) dig = i; } if (step) dig = (int)clampf((float)(dig + step), 0, (float)digOwn);
        look(); float gd = len(flat(pos - GUY)), hd = len(flat(pos)), big = machine() ? 6 * DIGS[dig].size : 0; pourSnd -= dt;
        if (g_keys['E'] && load > 0) { if (hd < 6 + big) { float v = tmin(load, tmax(.3f, HAULS[haul].cap) * dt); load -= v; if (load < 1e-4f) load = 0; deposit(v); if (pourSnd <= 0) { pourSnd = .16f; S.play(S_POUR); S.play(S_COIN, .35f); } vec3 a = norm(flat(pos)) * 1.3f; if (bits.size() < 1400) bits.push_back({ V(a.x, FLOORY + .9f, a.z), V(-a.x * 1.2f + rnd(-.3f, .3f), .5f, -a.z * 1.2f + rnd(-.3f, .3f)), 2.5f, rnd(.06f, .16f), V(.5f, .32f, .18f) }); } else if (edge('E')) say("Carry it to the hole in the middle first."); }
        if (edge('F')) { if (gd < 5 + big) { shop = true; if (goodsN) { char b[100]; snprintf(b, sizeof b, "He buys your rocks and wood for %.0f bucks.", goods); say(b, 5); money += goods; goods = 0; goodsN = 0; S.play(S_COIN); } } else say("The guy by the hole buys and sells."); }
        if (g_keys[VK_LBUTTON] && wait <= 0) act();
    }

    // ---------------------------------------------------------------- pictures
    typedef std::vector<DVtx> Out;
    static void quad(Out& o, vec3 a, vec3 b, vec3 c, vec3 d, vec3 n, vec3 col, int m) { o.push_back(mk(a, n, col, m)); o.push_back(mk(b, n, col, m)); o.push_back(mk(c, n, col, m)); o.push_back(mk(a, n, col, m)); o.push_back(mk(c, n, col, m)); o.push_back(mk(d, n, col, m)); }
    static void box(Out& o, vec3 c, vec3 x, vec3 y, vec3 z, vec3 col, int m = 0) { vec3 A[3] = { x, y, z }; for (int i = 0; i < 3; i++) for (int s = -1; s < 2; s += 2) { vec3 n = A[i] * (float)s, u = A[(i + 1) % 3], v = A[(i + 2) % 3], p = c + n; quad(o, p - u - v, p + u - v, p + u + v, p - u + v, norm(n), col, m); } }
    static void ball(Out& o, vec3 c, vec3 x, vec3 y, vec3 z, vec3 col) { const int A = 14, B = 8; auto P = [&](int i, int j, vec3& n) { float a = i * 2 * PI / A, b = j * PI / B; float q = sinf(b); vec3 d = x * (cosf(a) * q) + y * cosf(b) + z * (sinf(a) * q); n = norm(x * (cosf(a) * q / dot(x, x)) + y * (cosf(b) / dot(y, y)) + z * (sinf(a) * q / dot(z, z))); return c + d; };
        for (int i = 0; i < A; i++) for (int j = 0; j < B; j++) { vec3 n[4], p[4] = { P(i, j, n[0]), P(i + 1, j, n[1]), P(i + 1, j + 1, n[2]), P(i, j + 1, n[3]) }; int q[6] = { 0, 1, 2, 0, 2, 3 }; for (int k : q) o.push_back(mk(p[k], n[k], col, 0)); } }
    static void tube(Out& o, vec3 a, vec3 b, float ra, float rb, vec3 col, bool caps = true) { vec3 d = norm(b - a), x = norm(cross(d, fabsf(d.y) > .9f ? V(1, 0, 0) : UP)), y = cross(d, x); for (int i = 0; i < 12; i++) { float s = i * PI / 6, t = (i + 1) * PI / 6; vec3 n = x * cosf(s) + y * sinf(s), m = x * cosf(t) + y * sinf(t); o.push_back(mk(a + n * ra, n, col, 0)); o.push_back(mk(a + m * ra, m, col, 0)); o.push_back(mk(b + m * rb, m, col, 0)); o.push_back(mk(a + n * ra, n, col, 0)); o.push_back(mk(b + m * rb, m, col, 0)); o.push_back(mk(b + n * rb, n, col, 0)); if (caps) for (int e = 0; e < 2; e++) { vec3 c = e ? b : a, q = e ? d : -d; float r = e ? rb : ra; o.push_back(mk(c, q, col, 0)); o.push_back(mk(c + n * r, q, col, 0)); o.push_back(mk(c + m * r, q, col, 0)); } } }
    static void model(Out& o, const std::vector<MV>& m, vec3 p, float yaw, float s, float tilt = 0) { size_t n = o.size(); o.resize(n + m.size()); if (!m.empty()) World::put(m, p, yaw, s, tilt, &o[n]); }

    void guy(Out& o) {
        vec3 to = norm(flat(pos - GUY) + V(.001f, 0, 0)), f = to, r = cross(f, UP), g = GUY; float br = sinf(time * 1.7f) * .008f; auto P = [&](float x, float y, float z) { return g + r * x + UP * y + f * z; }; vec3 skin = V(.78f, .55f, .42f), pants = V(.72f, .64f, .47f), shirt = V(.83f, .25f, .22f), hat = V(.88f, .76f, .46f), dark = V(.2f, .15f, .12f);
        for (int s = -1; s < 2; s += 2) { ball(o, P(s * .13f, .06f, .06f), r * .075f, UP * .07f, f * .16f, dark); tube(o, P(s * .13f, .08f, 0), P(s * .11f, .85f, 0), .075f, .115f, pants); tube(o, P(s * .24f, 1.40f, 0), P(s * .37f, 1.12f, -.06f), .07f, .06f, shirt); ball(o, P(s * .24f, 1.40f, 0), r * .085f, UP * .085f, f * .085f, shirt); ball(o, P(s * .37f, 1.12f, -.06f), r * .055f, UP * .055f, f * .055f, skin); tube(o, P(s * .37f, 1.12f, -.06f), P(s * .21f, .88f, .07f), .05f, .042f, skin); ball(o, P(s * .19f, .84f, .07f), r * .05f, UP * .09f, f * .06f, pants * .93f); // hands in his pockets
            ball(o, P(s * .125f, 1.68f, 0), r * .025f, UP * .04f, f * .03f, skin); ball(o, P(s * .05f, 1.71f, .112f), r * .018f, UP * .02f, f * .012f, V(.97f, .97f, .95f)); ball(o, P(s * .05f, 1.708f, .122f), r * .009f, UP * .011f, f * .007f, dark); ball(o, P(s * .05f, 1.742f, .115f), r * .03f, UP * .008f, f * .012f, dark); ball(o, P(s * .032f, 1.635f, .125f), r * .045f, UP * .018f, f * .02f, dark); }
        ball(o, P(0, 1.17f + br, .02f), r * .235f, UP * .34f, f * (.185f + br), shirt); ball(o, P(0, .92f, 0), r * .2f, UP * .13f, f * .15f, pants); tube(o, P(0, 1.42f, 0), P(0, 1.58f, .01f), .065f, .06f, skin); ball(o, P(0, 1.69f, 0), r * .12f, UP * .15f, f * .13f, skin); ball(o, P(0, 1.672f, .135f), r * .025f, UP * .035f, f * .03f, skin * .95f);
        tube(o, P(0, 1.775f, 0), P(0, 1.795f, 0), .30f, .28f, hat); tube(o, P(0, 1.79f, 0), P(0, 1.93f, 0), .145f, .115f, hat); tube(o, P(0, 1.79f, 0), P(0, 1.825f, 0), .15f, .145f, shirt, false);
    }
    void barrow(Out& o, vec3 p, vec3 f, float fill) {      // p: on the ground under the tray
        vec3 r = cross(f, UP), green = V(.18f, .42f, .25f), wood = V(.6f, .42f, .25f), blk = V(.1f, .1f, .1f), c = p + UP * .52f; quad(o, c - r * .25f - f * .32f, c + r * .25f - f * .32f, c + r * .25f + f * .3f, c - r * .25f + f * .3f, UP, green, 0); vec3 a = c + UP * .28f; vec3 lo[4] = { c - r * .25f - f * .32f, c + r * .25f - f * .32f, c + r * .25f + f * .3f, c - r * .25f + f * .3f }, hi[4] = { a - r * .36f - f * .42f, a + r * .36f - f * .42f, a + r * .36f + f * .55f, a - r * .36f + f * .55f }; vec3 nn[4] = { -f, r, f, -r };
        for (int i = 0; i < 4; i++) { int j = (i + 1) % 4; quad(o, lo[i], lo[j], hi[j], hi[i], nn[i], green, 0); tube(o, hi[i], hi[j], .014f, .014f, green * .7f); } for (int s = -1; s < 2; s += 2) { tube(o, p + r * (s * .30f) - f * 1.05f + UP * .78f, p + r * (s * .08f) + f * .68f + UP * .2f, .022f, .022f, wood); tube(o, p + r * (s * .30f) - f * 1.05f + UP * .78f, p + r * (s * .285f) - f * .9f + UP * .73f, .03f, .03f, blk); tube(o, p + r * (s * .22f) - f * .3f + UP * .5f, p + r * (s * .24f) - f * .42f + UP * .02f, .017f, .017f, blk); }
        tube(o, p + r * -.05f + f * .68f + UP * .2f, p + r * .05f + f * .68f + UP * .2f, .2f, .2f, blk); if (fill > .02f) ball(o, a + UP * (-.12f) + f * .05f, r * .31f, UP * (.05f + .28f * fill), f * .42f, V(.48f, .31f, .18f));
    }
    void held(Out& o) {
        float s = swing * swing, wob = sinf(bob) * .02f; auto P = [&](float x, float y, float z) { return cam + R * (x + wob) + U * (y - fabsf(wob)) + F * z; }; vec3 wood = V(.58f, .4f, .24f), steel = V(.55f, .58f, .6f);
        if (chopping && swing > 0) { bool tree = has(X_AXE) || has(X_SAW); if (tree && has(X_SAW)) { box(o, P(.3f, -.32f, .8f), R * .09f, U * .09f, F * .16f, V(.85f, .3f, .12f)); box(o, P(.3f, -.32f, 1.25f), R * .012f, U * .05f, F * .33f, steel); return; } vec3 a = P(.35f, -.5f, .7f), b = P(.25f - .2f * s, .1f + .1f * s, .9f + .4f * s), d = norm(b - a), q = norm(cross(R, d)); tube(o, a, b, .02f, .018f, wood); box(o, b - q * .06f, R * .015f, d * .07f, q * .13f, steel); return; }
        if (dig == 0) return; float len_ = dig == 1 ? .25f : 1.05f, w = dig == 1 ? .045f : dig == 2 ? .11f : .2f; vec3 tip = P(.32f - .1f * s, -.42f - .25f * s, 1.0f + .55f * s), h = dig == 1 ? P(.36f, -.36f, .72f) : P(.42f, -.12f + .12f * s, .52f), d = norm(tip - h), side = norm(cross(d, U)), nn = cross(side, d); if (dig > 1) h = tip - d * len_ * .7f; tube(o, h, tip, .018f, .016f, dig == 1 ? V(.75f, .2f, .15f) : wood);
        vec3 e = tip + d * (w * 2.4f); quad(o, tip - side * w, tip + side * w, e + side * w * .85f, e - side * w * .85f, nn, steel, 0); vec3 pt = e + d * w * .6f; o.push_back(mk(e - side * w * .85f, nn, steel, 0)); o.push_back(mk(e + side * w * .85f, nn, steel, 0)); o.push_back(mk(pt, nn, steel, 0)); tube(o, tip - d * .02f, tip + d * w * 1.2f, .024f, .012f, steel * .85f); if (swing > .1f) ball(o, tip + d * w * 1.3f + nn * .03f, side * w * .8f, nn * w * .35f, d * w, V(.48f, .31f, .18f));
    }
    void draw(FrameDesc& fd, Ui& ui, int w, int h) {
        Out& o = fd.dyn; o.clear(); fd.cam = cam; fd.r = R; fd.u = U; fd.f = F; fd.ty = tanf(.61f); fd.tx = fd.ty * w / h; fd.time = time; fd.fogK = .0022f; fd.clouds = 0; fd.fog = V(.72f, .84f, .90f); fd.ink = V(0, 0, 0);
        box(o, cam, V(1900, 0, 0), V(0, 1900, 0), V(0, 0, 1900), V(1, 1, 1), MT_SKY); { const float g[4] = { -1600, -4, 4, 1600 }; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) if (i != 1 || j != 1) quad(o, V(g[i], 0, g[j]), V(g[i + 1], 0, g[j]), V(g[i + 1], 0, g[j + 1]), V(g[i], 0, g[j + 1]), UP, V(0, 0, 0), MT_SEA); } // no sea inside the hole
        float left = (float)tmax(0., 1 - filled / W.need) * W.depth, bot = tmin(left, 60.f); const int M = 40; for (int i = 0; i < M; i++) { float a = i * 2 * PI / M, b = (i + 1) * 2 * PI / M; vec3 p = V(cosf(a), 0, sinf(a)), q = V(cosf(b), 0, sinf(b)), c = V(0, FLOORY + .05f, 0); vec3 st = (i % 4 < 2) ? V(.62f, .58f, .52f) : V(.54f, .51f, .47f); quad(o, c + p * HOLE_R, c + q * HOLE_R, c + q * 3.4f, c + p * 3.4f, UP, st, 0); quad(o, c + p * 3.4f, c + q * 3.4f, c + q * 3.4f - UP * .3f, c + p * 3.4f - UP * .3f, p, st, 0);
            for (int k = 0; k < 14; k++) { float y0 = -bot * k / 14 * (k / 14.f), y1 = -bot * (k + 1) / 14 * ((k + 1) / 14.f); vec3 c0 = V(.42f, .31f, .22f) * expf(y0 * .13f), c1 = V(.42f, .31f, .22f) * expf(y1 * .13f); vec3 A = c + p * HOLE_R + UP * y0, B = c + q * HOLE_R + UP * y0, C2 = c + q * HOLE_R + UP * y1, D = c + p * HOLE_R + UP * y1; DVtx v[4] = { mk(A, p, c0, 5), mk(B, q, c0, 5), mk(C2, q, c1, 5), mk(D, p, c1, 5) }; int ix[6] = { 0, 1, 2, 0, 2, 3 }; for (int e : ix) o.push_back(v[e]); }
            vec3 bc = left < 60 ? V(.45f, .30f, .18f) * expf(-left * .13f) : V(0, 0, 0); vec3 z = c - UP * bot; DVtx v[3] = { mk(z, UP, bc, 5), mk(z + p * HOLE_R, UP, bc, 5), mk(z + q * HOLE_R, UP, bc, 5) }; for (DVtx& e : v) o.push_back(e); }
        guy(o); for (const Falling& f : falls) { float a = tmin(1.5f, f.t * f.t * 1.3f); model(o, W.mesh[f.m], f.p - UP * tmax(0.f, f.t - 1.6f) * 3, f.yaw, f.s, a); } for (const Bit& b : bits) { float a = b.life * 7; vec3 x = V(cosf(a), 0, sinf(a)) * b.s, y = V(-sinf(a) * .5f, .8f, cosf(a) * .5f) * b.s; box(o, b.p, x * .6f, y * .6f, norm(cross(x, y)) * b.s * .6f, b.c); }
        float fill = haul < NH - 1 ? load / HAULS[haul].cap : 0; vec3 f = dirFrom(yaw, 0), dirt = V(.48f, .31f, .18f), cf = dirFrom(cartYaw, 0), cr = cross(cf, UP);
        if (machine()) { float ay = yawOf(flat(aim - pos)); vec3 fw = dirFrom(ay, 0); model(o, dig == 4 ? W.mini : W.digger, pos + fw * (sinf(swing * PI) * .35f * DIGS[dig].size), ay, DIGS[dig].size, 0); float r = DIGS[dig].r; for (int i = 0; i < 36; i++) { float a = i * PI / 18, b = a + PI / 30; vec3 p = aim + V(cosf(a), 0, sinf(a)) * r, q = aim + V(cosf(b), 0, sinf(b)) * r; p.y = W.at(p.x, p.z) + .12f; q.y = W.at(q.x, q.z) + .12f; vec3 u = norm(flat(p - aim)) * .12f; quad(o, p, q, q + u, p + u, UP, V(1, .95f, .7f), MT_RAW); } }
        if (haul == 2) { if (machine()) barrow(o, cart, cf, fill); else { vec3 p = pos + f * 1.55f; p.y = tmax(pos.y - .1f, W.at(p.x, p.z)); barrow(o, p, f, fill); } }
        else if (haul == 1 && !machine()) { vec3 p = cam - R * .42f + F * .85f - UP * .72f; vec3 c = V(.35f, .5f, .62f); tube(o, p, p + UP * .28f, .12f, .16f, c, false); tube(o, p, p + UP * .01f, .12f, .12f, c); if (fill > .02f) ball(o, p + UP * (.05f + .2f * fill), V(.14f, 0, 0), V(0, .07f, 0), V(0, 0, .14f), dirt); for (int i = 0; i < 10; i++) { float a = i * PI / 10, b = (i + 1) * PI / 10; tube(o, p + UP * (.27f + .16f * sinf(a)) + R * (cosf(a) * .16f), p + UP * (.27f + .16f * sinf(b)) + R * (cosf(b) * .16f), .007f, .007f, V(.7f, .7f, .7f), false); } }
        else if (haul == 3) { vec3 p = cart + UP * .95f, wood = V(.62f, .43f, .26f); box(o, p - UP * .3f, cr * .8f, UP * .05f, cf * 1.3f, wood); for (int s = -1; s < 2; s += 2) { box(o, p + cr * (.8f * s), cr * .04f, UP * .35f, cf * 1.3f, wood * .9f); box(o, p + cf * (1.3f * s), cr * .8f, UP * .35f, cf * .04f, wood * .8f); for (int e = -1; e < 2; e += 2) { vec3 q = cart + UP * .42f + cr * (.9f * s) + cf * (.8f * e); tube(o, q, q + cr * (.1f * s), .42f, .42f, V(.25f, .18f, .12f)); tube(o, q, q + cr * (.14f * s), .1f, .08f, V(.5f, .5f, .5f)); } } tube(o, p + cf * 1.3f - UP * .3f, p + cf * 2.6f - UP * .1f, .04f, .04f, wood); if (fill > .02f) ball(o, p - UP * .2f, cr * .72f, UP * (.1f + .7f * fill), cf * 1.2f, dirt); }
        else if (haul == 4 || haul == 5) model(o, W.truck, cart, cartYaw, haul == 5 ? 1.9f : 1);
        if (!machine() && !shop) held(o); hud(fd, ui, w, h);
    }
    static Col ink(float a = 1) { return C(.98f, .96f, .9f, a); }
    void tx(Ui& u, float x, float y, float h, const std::string& s, Col c = ink(), int al = 0) { u.text(x + 2, y + 2, s.c_str(), h, C(0, 0, 0, .55f * c.a), al); u.text(x, y, s.c_str(), h, c, al); }
    static std::string num(double v) { char b[40]; snprintf(b, sizeof b, "%.0f", floor(v)); std::string s = b; for (int i = (int)s.size() - 3; i > 0; i -= 3) s.insert(i, ","); return s; }
    static std::string vol(float v) { char b[40]; if (v < 10) snprintf(b, sizeof b, "%.2f", v); else return num(v); return b; }
    void hud(FrameDesc& fd, Ui& u, int w, int h) {
        u.begin(fd.ui, w, h); float W_ = u.W; double part = tmin(1., filled / W.need); char b[200]; tx(u, 50, 46, 40, num(money) + " bucks"); if (haul < NH - 1) { u.rect(50, 108, 320, 16, C(0, 0, 0, .4f)); u.rect(50, 108, 320 * clampf(load / HAULS[haul].cap, 0, 1), 16, C(.72f, .47f, .26f)); tx(u, 50, 138, 20, std::string(HAULS[haul].name) + ": " + vol(load) + " / " + vol(HAULS[haul].cap) + " m3"); } else tx(u, 50, 108, 20, "dirt cannon: straight into the hole"); if (goodsN) { snprintf(b, sizeof b, "%d things to sell", goodsN); tx(u, 50, 172, 20, b); }
        tx(u, W_ - 50, 46, 30, "hole: " + num((1 - part) * W.depth) + " m deep", ink(), 2); u.rect(W_ - 450, 92, 400, 16, C(0, 0, 0, .4f)); u.rect(W_ - 450, 92, (float)(400 * part), 16, C(.55f, .8f, .35f)); snprintf(b, sizeof b, "%.3f percent full", part * 100); tx(u, W_ - 50, 122, 20, b, ink(.85f), 2); tx(u, W_ - 50, 1010, 24, DIGS[dig].name, ink(), 2);
        if (msgT > 0 && !msg.empty()) tx(u, W_ / 2, 880, 28, msg, ink(clampf(msgT, 0, 1)), 1);
        if (shop) { store(u); return; } if (paused) { u.rect(0, 0, W_, 1080, C(0, 0, 0, .5f)); tx(u, W_ / 2, 330, 80, "diggy", ink(), 1); tx(u, W_ / 2, 500, 30, "click to play", ink(), 1); const char* t[] = { "WASD walk   Space jump   Shift run", "left mouse: dig, pick up, chop", "E: pour into the hole   F: shop with the guy", "mouse wheel: change digging tool   M: sound", sure ? "press N again to really start over" : "N: start over   Q: save and quit" }; for (int i = 0; i < 5; i++) tx(u, W_ / 2, 600 + i * 46.f, 22, t[i], ink(.9f), 1); return; }
        if (!machine()) { u.disc(W_ / 2, 540, 4, C(0, 0, 0, .5f)); u.disc(W_ / 2, 540, 2.6f, ink()); } float big = machine() ? 6 * DIGS[dig].size : 0; const char* hint = 0; if (aimObj >= 0) hint = W.obj[aimObj].kind == K_LOOT ? "pick up" : W.obj[aimObj].kind == K_TREE ? "chop" : "break"; else if (load > 0 && len(flat(pos)) < 6 + big) hint = "hold E: pour it in"; else if (len(flat(pos - GUY)) < 5 + big) hint = "F: talk to the guy"; if (hint) tx(u, W_ / 2, 600, 24, hint, ink(.95f), 1);
        if (time < 14 && filled == 0) tx(u, W_ / 2, 240, 30, "\"Fill my hole. I pay 10 bucks a cubic meter.\"", ink(clampf(14 - time, 0, 1)), 1);
    }
    // the shop: three columns. Returns what the mouse is on when asked with buy
    void store(Ui& u, bool buy = false) {
        float W_ = u.W, x0 = W_ / 2 - 840; if (!buy) { u.rect(x0 - 40, 180, 1760, 660, C(.13f, .10f, .07f, .88f)); tx(u, x0, 214, 36, "The guy's stuff"); tx(u, x0 + 1680, 214, 24, "F: leave", ink(.8f), 2); }
        for (int c = 0; c < 3; c++) { float x = x0 + c * 570; if (!buy) tx(u, x, 290, 24, c == 0 ? "digging" : c == 1 ? "carrying" : "other", C(.95f, .75f, .4f)); int n = c == 0 ? ND - 1 : c == 1 ? NH - 1 : NX;
            for (int i = 0; i < n; i++) { float y = 340 + i * 66.f; const char* nm = c == 0 ? DIGS[i + 1].name : c == 1 ? HAULS[i + 1].name : EXTRAS[i].name; float pr = c == 0 ? DIGS[i + 1].price : c == 1 ? HAULS[i + 1].price : EXTRAS[i].price; bool own = c == 0 ? digOwn > i : c == 1 ? haul > i : has(i), on = curX > x - 10 && curX < x + 530 && curY > y - 8 && curY < y + 52;
                if (buy) { if (!on || own) continue; if (money < pr) { say("You cannot afford that."); S.play(S_NO); return; } money -= pr; S.play(S_BUY); if (c == 0) dig = digOwn = i + 1; else if (c == 1) { haul = i + 1; if (haul == NH - 1) { deposit(load); load = 0; } } else extras |= 1 << i; save(); return; }
                u.rect(x - 10, y - 8, 540, 60, on && !own ? C(1, .9f, .7f, .18f) : C(1, 1, 1, .05f)); Col k = own ? ink(.4f) : money >= pr ? ink() : C(.9f, .5f, .42f); tx(u, x, y, 22, nm, k); tx(u, x + 515, y, 22, own ? "yours" : num(pr), k, 2); std::string s = c == 0 ? vol(DIGS[i + 1].vol) + " m3 a scoop" : c == 1 ? (i == NH - 2 ? std::string("no more carrying") : "holds " + vol(HAULS[i + 1].cap) + " m3") : EXTRAS[i].what; tx(u, x, y + 30, 14, s, ink(own ? .3f : .65f)); } }
    }
};
static Game G; static Renderer Rn;

static void setFullscreen(bool on) {
    if (on == g_full) return; g_full = on; DWORD st = GetWindowLongA(g_wnd, GWL_STYLE);
    if (on) { MONITORINFO mi = { sizeof mi }; GetWindowPlacement(g_wnd, &g_wp); GetMonitorInfoA(MonitorFromWindow(g_wnd, MONITOR_DEFAULTTOPRIMARY), &mi); SetWindowLongA(g_wnd, GWL_STYLE, st & ~WS_OVERLAPPEDWINDOW); SetWindowPos(g_wnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED); }
    else { SetWindowLongA(g_wnd, GWL_STYLE, st | WS_OVERLAPPEDWINDOW); SetWindowPlacement(g_wnd, &g_wp); SetWindowPos(g_wnd, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED); }
}
static void keepPointer(bool on) {      // hidden and locked to the window while playing, free in the shop, the menu and other windows
    if (on) { RECT r, c; GetClientRect(g_wnd, &r); MapWindowPoints(g_wnd, 0, (POINT*)&r, 2); GetClipCursor(&c); if (!EqualRect(&r, &c)) ClipCursor(&r); if (!g_captured) { g_captured = true; SetCursor(0); } }
    else if (g_captured) { g_captured = false; ClipCursor(0); SetCursor(LoadCursor(0, IDC_ARROW)); }
}
static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    switch (m) {
    case WM_SETCURSOR: if (g_captured && LOWORD(lp) == HTCLIENT) { SetCursor(0); return TRUE; } break;
    case WM_CLOSE: PostQuitMessage(0); return 0;
    case WM_INPUT: { RAWINPUT ri; UINT n = sizeof ri; if (g_captured && GetRawInputData((HRAWINPUT)lp, RID_INPUT, &ri, &n, sizeof(RAWINPUTHEADER)) != (UINT)-1 && ri.header.dwType == RIM_TYPEMOUSE && !(ri.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE)) { g_mx += ri.data.mouse.lLastX; g_my += ri.data.mouse.lLastY; } break; }
    case WM_MOUSEWHEEL: g_wheel += GET_WHEEL_DELTA_WPARAM(wp); return 0;
    case WM_LBUTTONDOWN: g_keys[VK_LBUTTON] = true; return 0; case WM_LBUTTONUP: g_keys[VK_LBUTTON] = false; return 0;
    case WM_KEYDOWN: case WM_SYSKEYDOWN: if (wp == VK_RETURN && (lp & (1 << 29))) { if (!(lp & (1 << 30))) setFullscreen(!g_full); return 0; } if (wp < 256) g_keys[wp] = true; if (m == WM_SYSKEYDOWN && wp != VK_F4) return 0; break;
    case WM_KEYUP: case WM_SYSKEYUP: if (wp < 256) g_keys[wp] = false; if (m == WM_SYSKEYUP) return 0; break;
    case WM_SETFOCUS: g_focus = true; break;
    case WM_KILLFOCUS: g_focus = false; G.paused = true; keepPointer(false); memset(g_keys, 0, sizeof g_keys); break;
    }
    return DefWindowProcA(h, m, wp, lp);
}
int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR, int) {
    GetModuleFileNameA(0, g_dir, MAX_PATH); { char* s = strrchr(g_dir, '\\'); if (s) s[1] = 0; else g_dir[0] = 0; } g_log = fopen((std::string(g_dir) + "diggy.log").c_str(), "w"); SetProcessDPIAware(); timeBeginPeriod(1);
    WNDCLASSA wc = {}; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.lpszClassName = "diggy"; wc.hIcon = LoadIcon(0, IDI_APPLICATION); wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH); RegisterClassA(&wc);
    RECT rc = { 0, 0, 1280, 720 }; AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE); g_wnd = CreateWindowExA(0, "diggy", "diggy - growing the island...", WS_OVERLAPPEDWINDOW, 60, 60, rc.right - rc.left, rc.bottom - rc.top, 0, 0, hi, 0); ShowWindow(g_wnd, SW_SHOW); UpdateWindow(g_wnd);
    G.W.generate(); G.W.plant(); G.path = std::string(g_dir) + "diggy.sav"; G.loadSave(); G.W.gpu = (u8*)G.W.all.data(); G.W.emitAll(); Rn.init(g_wnd, hi); Rn.setWorld(G.W.all); G.W.gpu = Rn.world.p; std::vector<DVtx>().swap(G.W.all); G.S.init(); SetWindowTextA(g_wnd, "diggy");
    RAWINPUTDEVICE rd = { 1, 2, 0, g_wnd }; RegisterRawInputDevices(&rd, 1, sizeof rd); LARGE_INTEGER fq, t0, t1; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&t0); FrameDesc fd; Ui ui; float saveT = 30; bool run = true; G.look();
    while (run) {
        MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { if (m.message == WM_QUIT) run = false; TranslateMessage(&m); DispatchMessageA(&m); } if (!run) break;
        QueryPerformanceCounter(&t1); float dt = clampf((float)((t1.QuadPart - t0.QuadPart) / (double)fq.QuadPart), 0, .05f); t0 = t1; POINT c; GetCursorPos(&c); ScreenToClient(g_wnd, &c); float k = 1080.f / tmax(Rn.H, 1); G.curX = c.x * k; G.curY = c.y * k;
        if (edge(VK_F11)) setFullscreen(!g_full); if (edge('M')) G.S.volume = G.S.volume > 0 ? 0.f : .7f;
        if (G.paused) { if (edge('Q')) break; if (edge('N')) { if (G.sure++) { G.restart(); G.sure = 0; G.paused = G.shop = false; } } if (edge(VK_LBUTTON) || edge(VK_ESCAPE)) { G.paused = false; G.sure = 0; g_keys[VK_LBUTTON] = false; } }
        else if (G.shop) { if (edge('F') || edge(VK_ESCAPE)) { G.shop = false; g_keys['F'] = false; } else if (edge(VK_LBUTTON)) { ui.W = Rn.W * k; G.store(ui, true); g_keys[VK_LBUTTON] = false; } }
        else if (edge(VK_ESCAPE)) G.paused = true;
        G.update(dt); g_mx = g_my = 0; g_wheel = 0; memcpy(g_prev, g_keys, sizeof g_keys); keepPointer(g_focus && !G.paused && !G.shop); saveT -= dt; if (saveT < 0) { saveT = 30; G.save(); }
        G.draw(fd, ui, Rn.W, Rn.H); Rn.draw(fd); { LARGE_INTEGER t2; QueryPerformanceCounter(&t2); if ((t2.QuadPart - t1.QuadPart) / (double)fq.QuadPart < 1.0 / 300) Sleep(1); }
    }
    G.save(); keepPointer(false); G.S.shutdown(); Rn.shutdown(); if (g_log) fclose(g_log); return 0;
}
