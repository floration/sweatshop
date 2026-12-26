// game.h - the time trial around the coin: menu, countdown, ghosts, camera, effects and HUD
#pragma once
#include "mesh.h"
#include "audio.h"

static const u32 INK = 0x2B2A4C, PAPER = 0xF8F1E0, RED = 0xE4513D, TEAL = 0x2F9FA8, GOLD = 0xF6C95A;
struct Sample { vec3 p, f, u; float roll, prog; };
struct Run { float time = 0; std::vector<Sample> s; int hits = 0, resets = 0, shots = 0; float top = 0; };
static const float TICK = 1.0f / 240;
static Sample sampleOf(const Craft& c) { Sample q; q.p = c.pos; q.f = c.f; q.u = c.u; q.roll = c.roll; q.prog = c.prog; return q; }
static Run botRun(const Track& T, int mode, bool lay = true) { Run r; Craft c; c.start(T, mode); int k = 0; while (c.prog < T.L && c.t < 200) { if (k++ % 8 == 0) r.s.push_back(sampleOf(c)); Input in = botDrive(c, T); in.low &= lay; c.tick(T, in, TICK); r.top = tmax(r.top, c.v); for (Event& e : c.ev) r.shots += e.e == E_SHOOT; c.ev.clear(); } r.s.push_back(sampleOf(c)); r.time = c.prog >= T.L ? c.t : 0; r.hits = c.hits; r.resets = c.resets; return r; }

struct Spark { vec3 p, v; float life, max, size; u32 c; };
enum State { MENU, COUNT, RACE, DONE };

struct Game {
    Track T; Run bot[MODES], best[MODES], cur; Craft c; int mode = 1, state = MENU; float count = 0, now = 0, doneT = 0, delta = 0, shake = 0, hint = 0, flash = 0; bool record = false, haveDelta = false, mixed = false; int ticks = 0; Audio* A = 0; std::string path;
    vec3 camD = { 0, 0, -1 }, prevPos = { 0, 0, 0 }; float camY = 0, fov = 1; bool snap = true; std::vector<vec3> trail; std::vector<Spark> sparks; size_t gi = 0;

    void init(Audio* a) { A = a; T.build(COIN); for (int i = 0; i < MODES; i++) bot[i] = botRun(T, i); select(1); }
    void snd(int id, float g, float rate = 1) { if (A) A->play(id, g, rate); }
    void reset() { c.start(T, mode); cur = Run(); ticks = 0; trail.clear(); sparks.clear(); snap = true; prevPos = c.pos; gi = 0; haveDelta = record = mixed = false; flash = 0; }
    void select(int m) { mode = (m + MODES) % MODES; state = MENU; reset(); }
    void go() { reset(); state = COUNT; count = 1.8f; hint = 12; }
    void swap(int m) { if (m == mode) return; mode = c.mode = m; if (state == RACE) mixed = true; gi = 0; snd(S_UI, 0.4f); }      // changes the grip on the move, to compare; such a run is not kept
    const Run& rival() const { return best[mode].time > 0 ? best[mode] : bot[mode]; }

    static const u32 MAGIC = 0x52435732;
    void load() { FILE* f = fopen(path.c_str(), "rb"); if (!f) return; u32 m = 0; if (fread(&m, 4, 1, f) == 1 && m == MAGIC) for (int i = 0; i < MODES; i++) { float L = 0, t = 0; u32 n = 0; if (fread(&L, 4, 1, f) != 1 || fread(&t, 4, 1, f) != 1 || fread(&n, 4, 1, f) != 1 || n > 200000) break; std::vector<Sample> s(n); if (n && fread(s.data(), sizeof(Sample), n, f) != n) break; if (fabsf(L - T.L) < 0.01f && t > 0 && n > 1) { best[i].time = t; best[i].s = s; } } fclose(f); }
    void save() { if (path.empty()) return; FILE* f = fopen(path.c_str(), "wb"); if (!f) return; u32 m = MAGIC; fwrite(&m, 4, 1, f); for (int i = 0; i < MODES; i++) { u32 n = (u32)best[i].s.size(); fwrite(&T.L, 4, 1, f); fwrite(&best[i].time, 4, 1, f); fwrite(&n, 4, 1, f); if (n) fwrite(best[i].s.data(), sizeof(Sample), n, f); } fclose(f); }

    void tick(const Input& player) {
        now += TICK; prevPos = c.pos; shake = damp(shake, 0, 7, TICK); flash = damp(flash, 0, 2.2f, TICK); if (state == COUNT) { float a = count; count -= TICK; if (floorf(a / 0.6f) != floorf(count / 0.6f) || a == 1.8f) snd(count > 0 ? S_BEEP : S_GO, 0.35f); if (count <= 0) state = RACE; return; }
        Input in = state == RACE ? player : botDrive(c, T); if (state == RACE && ticks % 8 == 0) cur.s.push_back(sampleOf(c)); ticks++; c.tick(T, in, TICK); if (state == RACE) hint -= TICK; else if (state == DONE) doneT += TICK;
        if (ticks % 4 == 0) { trail.push_back(c.pos); if (trail.size() > 80) trail.erase(trail.begin()); }
        for (const Event& e : c.ev) event(e); c.ev.clear(); effects();
        for (size_t i = 0; i < sparks.size();) { Spark& s = sparks[i]; s.life -= TICK; s.v.y -= 20 * TICK; s.p += s.v * TICK; if (s.life <= 0) { sparks[i] = sparks.back(); sparks.pop_back(); } else i++; }
        if (state == RACE) {
            const Run& g = rival(); while (gi + 1 < g.s.size() && g.s[gi].prog < c.prog) gi++; if (gi > 0 && gi < g.s.size()) { float a = g.s[gi - 1].prog, b = g.s[gi].prog, k = b > a ? clampf((c.prog - a) / (b - a), 0, 1) : 1; delta = c.t - (gi - 1 + k) * 8 * TICK; haveDelta = c.t > 2; }
            if (c.prog >= T.L) { cur.s.push_back(sampleOf(c)); cur.time = c.t; delta = cur.time - g.time; record = !mixed && (best[mode].time <= 0 || cur.time < best[mode].time); if (record) { best[mode] = cur; save(); } state = DONE; doneT = 0; snd(S_WIN, 0.45f); }
        }
        if (state == MENU && c.t > 200) reset();
    }
    void burst(vec3 p, int n, float v, u32 col, float size = 0.14f, float carry = 0.35f) { for (int i = 0; i < n && sparks.size() < 400; i++) { Spark s; s.p = p; s.v = V(rnd(-1, 1), rnd(0, 1.2f), rnd(-1, 1)) * v + c.vel * carry; s.max = s.life = rnd(0.25f, 0.7f); s.size = size; s.c = col; sparks.push_back(s); } }
    void event(const Event& e) {
        float g = state == MENU ? 0.0f : 1.0f; switch (e.e) {
        case E_LAY: snd(S_CLANK, 0.16f * g, 1.4f); break;
        case E_SHOOT: snd(S_CHIME, 0.4f * g * e.k, 0.7f + 0.5f * e.k); snd(S_SPLASH, 0.22f * g * e.k, 1.7f); flash = e.k; burst(e.p + UP * 0.2f, (int)(26 * e.k), 7, GOLD, 0.16f, 0); break;
        case E_HIT: snd(S_THUD, g * (0.25f + 0.6f * e.k), 1.1f - 0.3f * e.k); shake = tmax(shake, e.k); burst(e.p + UP * 0.4f, 6 + (int)(20 * e.k), 7, PAPER); break;
        case E_RATTLE: snd(S_CLATTER, 0.4f * g, 1.6f); burst(e.p, 10, 4, PAPER); break; case E_LAND: snd(S_THUD, 0.6f * e.k * g, 1.3f); shake = tmax(shake, e.k * 0.5f); burst(e.p, 8, 5, PAPER); break;
        case E_RESET: snap = true; trail.clear(); snd(S_BAD, 0.25f * g, 0.8f); break; }
    }
    u32 heat() const { return c.charge >= 1 ? (fmodf(now, 0.12f) < 0.06f ? PAPER : RED) : c.charge > 0.5f ? 0xF08A3C : GOLD; }
    void effects() {
        if (ticks % 4) return; if (c.laid && !c.air) burst(c.pos + UP * 0.1f, 1 + (int)(c.charge * 2.5f), 2 + 3 * c.charge, heat(), 0.10f + 0.06f * c.charge, 0.5f); else if (!c.air && fabsf(c.slip) > 0.22f && c.v > 12) burst(c.pos + UP * 0.1f, 1, 2, PAPER, 0.10f);
        if (A) { bool on = state != MENU; A->humK = 0; A->ringK = on && !c.air ? (0.010f + 0.022f * c.low) * clampf(c.v / 10, 0, 1) : 0; A->ringF = 380 + c.v * 16 + 620 * c.charge * c.low; A->hissK = !on ? 0 : clampf(c.v / 60, 0, 1) * 0.3f + (c.air ? 0 : clampf(fabsf(c.slip) * c.v / 25, 0, 1) * 0.55f); A->hissC = clampf(0.03f + c.v * 0.004f, 0.03f, 0.4f); }
    }
    void quiet() { if (A) A->humK = A->ringK = A->hissK = 0; }

    // ---------------------------------------------------------------- picture
    static vec3 dirDamp(vec3 a, vec3 b, float k, float dt) { return norm(mix(b, a, expf(-k * dt)) + V(1e-5f, 0, 0)); }
    void camera(FrameDesc& f, vec3 p, float dt, int W, int H) {      // looks mostly where the coin is going, not where it points, so a slide shows as a slide
        if (snap) dt = 1000; vec3 go = c.v > 4 ? norm(norm(flat(c.vel)) * 0.62f + c.f * 0.38f) : c.f; camD = dirDamp(camD, go, 7, dt); camY = damp(camY, p.y, c.air ? 5.0f : 14.0f, dt); vec3 b = V(p.x, camY, p.z), want = b - camD * (9.2f + 1.6f * flash) + UP * 4.6f, at = b + camD * 9 + UP * 0.6f;
        if (state == MENU) { float a = now * 0.16f; want = p + V(sinf(a), 0, cosf(a)) * 12 + UP * 5; at = p - norm(cross(p - want, UP)) * 3.2f; } if (shake > 0.01f) want += V(sinf(now * 91), sinf(now * 77), sinf(now * 63)) * (shake * 0.3f);
        snap = false; fov = damp(fov, 0.62f + clampf(c.v / 60, 0, 1) * 0.24f + 0.10f * flash, 6, dt); f.cam = want; f.f = norm(at - want); f.r = norm(cross(f.f, UP)); f.u = cross(f.r, f.f); f.ty = fov; f.tx = fov * W / H;
    }
    void puff(Builder& B, vec3 p, float r, u32 c, const FrameDesc& f) { vec3 x = f.r * r, y = f.u * r; B.quad(p - x - y, p + x - y, p + x + y, p - x + y, UP, c, M_INK); }
    void ribbon(Builder& B, const std::vector<vec3>& p, float w, u32 col, float tone) { for (size_t i = 0; i + 1 < p.size(); i++) { float a = i / (float)p.size(), b = (i + 1) / (float)p.size(); vec3 d = p[i + 1] - p[i], side = len(d) > 1e-3f ? norm(cross(flat(d), UP)) : V(0, 0, 0); B.quadN(p[i] - side * (w * a), p[i] + side * (w * a), p[i + 1] + side * (w * b), p[i + 1] - side * (w * b), UP, UP, UP, UP, col, M_TONE, tone * a, 0, tone * a, 0); } }

    void render(FrameDesc& f, float alpha, float dt, int W, int H) {
        const Theme& th = THEMES[COIN]; f.dyn.clear(); f.time = now; f.fog = hexV(th.fog); f.ink = hexV(th.ink); f.fogK = th.fogK; f.clouds = th.clouds; vec3 p = mix(prevPos, c.pos, alpha); camera(f, p, dt, W, H); Builder B(f.dyn); B.sky(f.cam, th.sky);
        Look l; l.pos = p; l.f = c.f; l.u = c.u; l.roll = c.roll; craftMesh(B, COIN, l, th.craft, th.craft2, false);
        if (state == RACE || state == COUNT) { const Run& g = rival(); float t = state == RACE ? c.t / (8 * TICK) : 0; size_t i = (size_t)t; if (i + 1 < g.s.size()) { const Sample &a = g.s[i], &b = g.s[i + 1]; float k = t - i; Look q; q.pos = mix(a.p, b.p, k); q.f = norm(mix(a.f, b.f, k)); q.u = norm(mix(a.u, b.u, k)); q.roll = lerpf(a.roll, b.roll, k); if (len(q.pos - p) > 2.5f) craftMesh(B, COIN, q, INK, INK, true); } }
        { Frame w = T.at(c.s); vec3 h = c.f, rt = cross(h, UP), g = p; float a = sinf(c.lean + c.wob); g += rt * (a * Craft::RAD); g.y = w.p.y + 0.07f; B.shadow(g, h * 1.5f, rt * (0.25f + fabsf(a) * 1.5f), 0.7f, INK); }
        { std::vector<vec3> q = trail; if (!q.empty()) q.push_back(p); for (vec3& x : q) x.y += 0.12f; ribbon(B, q, 0.32f + 0.45f * c.low + 0.5f * flash, c.laid ? heat() : th.craft, 0.6f); }
        for (const Spark& s : sparks) puff(B, s.p, s.size * (s.life / s.max + 0.2f), s.c, f); hud(f, W, H);
    }

    // ---------------------------------------------------------------- HUD: slips of paper with ink on them
    static void plate(Ui& u, float x, float y, float w, float h) { u.rect(x + 7, y + 7, w, h, hexC(INK, 0.35f)); u.rect(x, y, w, h, hexC(PAPER)); }
    static std::string clock(float t) { char b[32]; int ms = (int)(t * 100 + 0.5f); snprintf(b, sizeof b, "%d:%02d.%02d", ms / 6000, ms / 100 % 60, ms % 100); return b; }
    void hud(FrameDesc& f, int W, int H) {
        Ui u; u.begin(f.ui, W, H); Col ink = hexC(INK), red = hexC(RED), teal = hexC(TEAL), pale = hexC(0x8C86A0); char b[64]; const char *K1 = "W: roll     A D: steer     S: brake", *K2 = "Hold Space in a bend to lay it down. Let go to shoot off";
        if (state == MENU) {
            plate(u, 70, 80, 760, 860); u.rect(70, 80, 760, 16, red); u.text(120, 140, "Raceway", 104, ink); u.text(122, 272, "One coin, three kinds of grip", 21, pale); float y = 370;
            for (int i = 0; i < MODES; i++, y += 108) { bool on = i == mode; if (on) u.rect(70, y - 22, 760, 96, ink); Col k = on ? hexC(PAPER) : ink; u.textf(120, y, 40, k, 0, "%d", i + 1); u.text(180, y, FEELS[i].name, 40, k); u.text(780, y + 4, best[i].time > 0 ? clock(best[i].time).c_str() : "no time", best[i].time > 0 ? 30.0f : 20.0f, on ? hexC(GOLD) : pale, 2); }
            u.text(120, 716, FEELS[mode].about, 24, ink); u.textf(120, 762, 20, pale, 0, "Time to beat  %s", clock(rival().time).c_str()); u.text(120, 832, "Up Down: choose     Enter: race", 20, red); u.text(120, 876, "1 2 3 while racing: change the grip on the move", 18, pale); return;
        }
        plate(u, 50, 44, 372, 148); u.text(76, 66, clock(state == COUNT ? 0 : state == DONE ? cur.time : c.t).c_str(), 58, ink); u.textf(76, 150, 20, pale, 0, "%s %s", best[mode].time > 0 ? "best" : "bot", clock(rival().time).c_str()); if (state == RACE && haveDelta) u.textf(398, 150, 20, delta <= 0 ? teal : red, 2, "%c%.2f", delta <= 0 ? '-' : '+', fabsf(delta));
        { float x0 = u.W / 2 - 330, w = 660, y = 62; plate(u, x0 - 26, y - 18, w + 52, 36); u.rect(x0, y - 2, w, 4, pale); for (int i = 0; i <= T.gates; i++) u.rect(x0 + w * i / T.gates - 1.5f, y - 8, 3, 16, pale); if (state == RACE) { const Run& g = rival(); size_t i = (size_t)(c.t / (8 * TICK)); float gp = i < g.s.size() ? g.s[i].prog / T.L : 1, x = x0 + w * clampf(gp, 0, 1); u.tri(x - 9, y - 16, x + 9, y - 16, x, y, pale); } u.disc(x0 + w * clampf(c.prog / T.L, 0, 1), y, 11, red); }
        plate(u, 50, 906, 300, 124); u.textf(76, 928, 60, ink, 0, "%d", (int)(c.v * 3.6f + 0.5f)); u.text(76, 1003, "km/h", 15, pale); u.text(326, 999, FEELS[mode].name, 20, teal, 2);
        float cx = u.W / 2; { plate(u, cx - 150, 868, 300, 162); float y = 1006, a = clampf(c.lean + c.wob, -1.5f, 1.5f); u.ring(cx, y, 100, 20, -1.35f, 1.35f, hexC(0xE4DAC4)); if (c.charge > 0) u.ring(cx, y, 100, 20, -1.35f, -1.35f + 2.7f * c.charge, hexC(heat())); u.line(cx, y, cx + sinf(a) * 92, y - cosf(a) * 92, 9, ink); u.disc(cx, y, 13, ink); }
        if (state == COUNT) { snprintf(b, sizeof b, "%d", (int)ceilf(count / 0.6f)); u.text(cx + 8, 308, b, 190, hexC(INK, 0.35f), 1); u.text(cx, 300, b, 190, hexC(PAPER), 1); }
        if ((state == COUNT || hint > 0) && state != DONE) { float w = Ui::width(K2, 26) + 80; plate(u, cx - w / 2, 128, w, 112); u.text(cx, 150, K1, 26, ink, 1); u.text(cx, 194, K2, 26, red, 1); }
        if (state == DONE) { float a = smooth(0, 0.3f, doneT), y = lerpf(-340, 270, a); plate(u, cx - 370, y, 740, 330); u.rect(cx - 370, y, 740, 14, record ? teal : red); u.text(cx, y + 50, record ? "new best time" : mixed ? "mixed grip, not kept" : "finished", 34, record ? teal : ink, 1); u.text(cx, y + 116, clock(cur.time).c_str(), 92, ink, 1); u.textf(cx, y + 232, 24, delta <= 0 ? teal : red, 1, "%c%.2f", delta <= 0 ? '-' : '+', fabsf(delta)); u.text(cx, y + 284, "Enter: again     Esc: menu", 20, pale, 1); }
        else if (state == RACE && hint > 0) { const char* s = "1 2 3: grip     R: restart     T: last gate     Esc: menu"; float w = Ui::width(s, 18) + 48; plate(u, u.W - 50 - w, 978, w, 52); u.text(u.W - 50 - w / 2, 995, s, 18, pale, 1); }
    }
};
