// game.h - the time trial around the four craft: menu, countdown, ghosts, camera, effects and HUD
#pragma once
#include "mesh.h"
#include "audio.h"

static const char* NAMES[KINDS] = { "Tether Pod", "Coin", "Gravity Marble", "Wind Wing" };
static const char* ABOUT[KINDS] = { "No steering. Hook a post, swing, let go.", "Leaning is the only way to turn.", "You fall wherever you look.", "No engine. Dive, climb, ride the wind." };
static const char* KEYS1[KINDS] = { "Hold A or D: hook a post left or right", "A D: lean     W: roll     S: brake", "Mouse or arrows: look, and that way is down", "A D: bank     S: nose up     W: nose down" };
static const char* KEYS2[KINDS] = { "Then hold both: reel in for speed", "Stand up again before you are flat", "Look into the bend before you reach it", "White streaks push. Air beside a wake lifts" };
static const u32 INK = 0x2B2A4C, PAPER = 0xF8F1E0, RED = 0xE4513D, TEAL = 0x2F9FA8;

struct Sample { vec3 p, f, u; float roll, prog; };
struct Run { float time = 0; std::vector<Sample> s; int hits = 0, resets = 0; float top = 0; };
static const float TICK = 1.0f / 240;
static Sample sampleOf(const Craft& c) { Sample q; q.p = c.pos; q.f = c.f; q.u = c.u; q.roll = c.roll; q.prog = c.prog; return q; }
static Run botRun(const Track& T, float limit = 240) { Run r; Craft c; c.start(T); int k = 0; while (c.prog < T.L && c.t < limit) { if (k++ % 8 == 0) r.s.push_back(sampleOf(c)); c.tick(T, botDrive(c, T), TICK); r.top = tmax(r.top, c.speed()); c.ev.clear(); } r.s.push_back(sampleOf(c)); r.time = c.prog >= T.L ? c.t + c.penalty : 0; r.hits = c.hits; r.resets = c.resets; return r; }

struct Spark { vec3 p, v; float life, max, size; u32 c; bool grav; };
enum State { MENU, COUNT, RACE, DONE };

struct Game {
    Track T[KINDS]; Run bot[KINDS], best[KINDS], cur; Craft c; int kind = 0, state = MENU; float count = 0, now = 0, doneT = 0, delta = 0, shake = 0, hint = 0; bool record = false, newWorld = true, haveDelta = false; int ticks = 0; Audio* A = 0; std::string path;
    vec3 camD = { 0, 0, -1 }, camP = { 0, 0, 0 }, camU = { 0, 1, 0 }; bool snap = true; float fov = 1; std::vector<vec3> trail; std::vector<Spark> sparks; vec3 prevPos = { 0, 0, 0 }; size_t gi = 0;

    void init(Audio* a) { A = a; for (int i = 0; i < KINDS; i++) { T[i].build(i); bot[i] = botRun(T[i]); } select(0); }
    void snd(int id, float g, float rate = 1) { if (A) A->play(id, g, rate); }
    void reset() { c.start(T[kind]); if (kind == WING) c.place(T[kind], 0, true); cur = Run(); ticks = 0; trail.clear(); sparks.clear(); snap = true; prevPos = c.pos; gi = 0; haveDelta = false; record = false; }
    void select(int k) { kind = (k + KINDS) % KINDS; state = MENU; newWorld = true; reset(); }
    void go() { reset(); state = COUNT; count = 1.8f; hint = 9; }
    const Run& rival() const { return best[kind].time > 0 ? best[kind] : bot[kind]; }

    void load() { FILE* f = fopen(path.c_str(), "rb"); if (!f) return; u32 magic = 0; if (fread(&magic, 4, 1, f) == 1 && magic == 0x52435731) for (int i = 0; i < KINDS; i++) { float L = 0, t = 0; u32 n = 0; if (fread(&L, 4, 1, f) != 1 || fread(&t, 4, 1, f) != 1 || fread(&n, 4, 1, f) != 1 || n > 200000) break; std::vector<Sample> s(n); if (n && fread(s.data(), sizeof(Sample), n, f) != n) break; if (fabsf(L - T[i].L) < 0.01f && t > 0 && n > 1) { best[i].time = t; best[i].s = s; } } fclose(f); }      // a time from a course that has changed since is dropped
    void save() { if (path.empty()) return; FILE* f = fopen(path.c_str(), "wb"); if (!f) return; u32 magic = 0x52435731; fwrite(&magic, 4, 1, f); for (int i = 0; i < KINDS; i++) { u32 n = (u32)best[i].s.size(); fwrite(&T[i].L, 4, 1, f); fwrite(&best[i].time, 4, 1, f); fwrite(&n, 4, 1, f); if (n) fwrite(best[i].s.data(), sizeof(Sample), n, f); } fclose(f); }

    void tick(const Input& player) {
        now += TICK; prevPos = c.pos; shake = damp(shake, 0, 7, TICK); if (state == COUNT) { float a = count; count -= TICK; if (floorf(a / 0.6f) != floorf(count / 0.6f) || a == 1.8f) snd(count > 0 ? S_BEEP : S_GO, 0.35f); if (count <= 0) state = RACE; return; }
        const Track& K = T[kind]; Input in = state == RACE ? player : botDrive(c, K); if (state == RACE && ticks % 8 == 0) cur.s.push_back(sampleOf(c)); ticks++; c.tick(K, in, TICK); if (state == RACE) hint -= TICK; else if (state == DONE) doneT += TICK;
        if (ticks % 4 == 0) { trail.push_back(c.pos); if (trail.size() > 70) trail.erase(trail.begin()); }
        for (const Event& e : c.ev) event(e); c.ev.clear(); effects();
        for (size_t i = 0; i < sparks.size();) { Spark& s = sparks[i]; s.life -= TICK; if (s.grav) s.v.y -= 20 * TICK; s.p += s.v * TICK; if (s.life <= 0) { sparks[i] = sparks.back(); sparks.pop_back(); } else i++; }
        if (state == RACE) {
            const Run& g = rival(); while (gi + 1 < g.s.size() && g.s[gi].prog < c.prog) gi++; if (gi > 0 && gi < g.s.size()) { float a = g.s[gi - 1].prog, b = g.s[gi].prog, k = b > a ? clampf((c.prog - a) / (b - a), 0, 1) : 1; delta = c.t - (gi - 1 + k) * 8 * TICK; haveDelta = c.t > 2; }
            if (c.prog >= K.L) { cur.s.push_back(sampleOf(c)); cur.time = c.t + c.penalty; delta = cur.time - g.time; record = best[kind].time <= 0 || cur.time < best[kind].time; if (record) { best[kind] = cur; save(); } state = DONE; doneT = 0; snd(S_WIN, 0.45f); }
        }
        if (state == MENU && c.t > 200) reset();
    }
    void burst(vec3 p, int n, float v, u32 col, bool grav, float size = 0.16f) { for (int i = 0; i < n && sparks.size() < 400; i++) { Spark s; s.p = p; s.v = V(rnd(-1, 1), rnd(-0.2f, 1.2f), rnd(-1, 1)) * v + c.vel * 0.35f; s.max = s.life = rnd(0.25f, 0.7f); s.size = size; s.c = col; s.grav = grav; sparks.push_back(s); } }
    void event(const Event& e) {
        float g = state == MENU ? 0.0f : 1.0f; switch (e.e) {
        case E_HOOK: snd(S_CLANK, 0.32f * g); break; case E_LET: snd(S_TWANG, 0.30f * g * e.k, 0.8f + 0.5f * e.k); break;
        case E_HIT: snd(S_THUD, g * (0.25f + 0.6f * e.k), 1.1f - 0.3f * e.k); shake = tmax(shake, e.k); burst(e.p + UP * 0.4f, 6 + (int)(20 * e.k), 7, PAPER, kind != MARBLE); break;
        case E_FALL: snd(S_CLATTER, 0.55f * g); burst(e.p, 10, 4, 0xE8AE2E, true); break; case E_LAND: snd(S_THUD, 0.6f * e.k * g, 1.3f); shake = tmax(shake, e.k * 0.5f); burst(e.p, 8, 5, PAPER, true); break;
        case E_SPLASH: snd(S_SPLASH, 0.6f * g * e.k); burst(e.p, 24, 9, PAPER, true, 0.3f); break; case E_MISS: snd(S_BAD, 0.4f * g); break; case E_GATE: if (kind == WING) snd(S_CHIME, 0.25f * g); break;
        case E_RESET: snap = true; trail.clear(); snd(S_BAD, 0.25f * g, 0.8f); break; }
    }
    void effects() {
        if (ticks % 6) return; const Track& K = T[kind]; if (kind == TETHER) { Frame w = K.at(c.s); if (fabsf(dot(c.pos - w.p, w.r)) > K.hw - 1.4f && c.speed() > 8) burst(c.pos + UP * 0.5f, 2, 4, 0xF6C95A, true, 0.12f); if (c.reel && c.taut) burst(c.pos + UP, 1, 2, PAPER, false, 0.10f); }
        if (kind == COIN && !c.air && c.down <= 0 && fabsf(c.lean) > 1.0f) burst(c.pos + UP * 0.1f, 2, 3, 0xF6C95A, true, 0.12f);
        if (kind == WING && c.pos.y < 4) burst(V(c.pos.x, 0.3f, c.pos.z), 3, 5, PAPER, true, 0.25f);
        if (A) { bool on = state != MENU; float sp = c.speed(); A->humK = on && kind == TETHER ? 0.05f + (c.taut ? 0.07f : 0) : 0; A->humF = 50 + sp * 1.6f + (c.reel ? 40 : 0); A->ringK = on && kind == COIN && !c.air && c.down <= 0 ? 0.012f + 0.035f * fabsf(sinf(c.lean)) : 0; A->ringF = 380 + sp * 22 + 500 * fabsf(c.lean); A->hissK = !on ? 0 : kind == WING ? clampf(sp / 60, 0, 1) * 0.9f + c.jet * 0.5f : kind == MARBLE ? (c.touch > 0 ? 0.55f : 0.12f) * clampf(sp / 40, 0, 1) : clampf(sp / 60, 0, 1) * 0.35f; A->hissC = clampf(0.03f + sp * 0.004f, 0.03f, 0.4f); }
    }
    void quiet() { if (A) A->humK = A->ringK = A->hissK = 0; }

    // ---------------------------------------------------------------- picture
    static vec3 dirDamp(vec3 a, vec3 b, float k, float dt) { return norm(mix(b, a, expf(-k * dt)) + V(1e-5f, 0, 0)); }
    void camera(FrameDesc& f, vec3 p, float dt, int W, int H) {
        const Track& K = T[kind]; vec3 want, at, up = UP; float sp = c.speed(); if (snap) dt = 1000;
        if (kind == TETHER) { camD = dirDamp(camD, sp > 1 ? norm(flat(c.vel)) : K.at(c.s).t, 5, dt); want = p - camD * 13.5f + UP * 8.5f; at = p + camD * 9; }
        else if (kind == COIN) { camD = dirDamp(camD, flat(c.f), 7, dt); want = p - camD * 9.5f + UP * 4.4f; at = p + camD * 7 + UP * 1.2f; up = norm(UP + cross(camD, UP) * (0.16f * sinf(c.lean))); }
        else if (kind == MARBLE) { camD = dirDamp(camD, c.f, 22, dt); up = c.u; want = p - camD * 8.5f + c.u * 2.4f; int i = c.idx; float s = K.locate(want, i); Frame w = K.at(s); vec3 o = want - w.p; o -= w.t * dot(o, w.t); float d = len(o), lim = K.hw - 1.0f; if (d > lim && c.outT <= 0) want -= o * ((d - lim) / d); at = p + camD * 10; }
        else { camD = dirDamp(camD, c.f, 6, dt); want = p - camD * 12.5f + UP * 3.6f; at = p + camD * 12; vec3 rt = norm(cross(camD, UP)); up = norm(UP * cosf(c.bank * 0.4f) + rt * sinf(c.bank * 0.4f)); if (want.y < 2) want.y = 2; }
        if (state == MENU) { float a = now * 0.16f; if (kind != MARBLE) { vec3 o = V(sinf(a), 0, cosf(a)); want = p + o * (kind == COIN ? 12.0f : 21.0f) + UP * (kind == COIN ? 5.0f : 9.0f); at = p; up = UP; vec3 rt = norm(cross(at - want, UP)); at -= rt * (kind == COIN ? 3.2f : 6.0f); } }
        if (shake > 0.01f) { want += V(sinf(now * 91), sinf(now * 77), sinf(now * 63)) * (shake * 0.35f); }
        camP = want; camU = dt > 1 || kind != MARBLE ? up : dirDamp(camU, up, 14, dt); snap = false; fov = damp(fov, 0.62f + clampf(sp / 60, 0, 1) * 0.24f, 4, dt);
        f.cam = camP; f.f = norm(at - camP); f.r = norm(cross(f.f, camU)); f.u = cross(f.r, f.f); f.ty = fov; f.tx = fov * W / H;
    }
    void puff(Builder& B, vec3 p, float r, u32 c, const FrameDesc& f) { vec3 x = f.r * r, y = f.u * r; B.quad(p - x - y, p + x - y, p + x + y, p - x + y, UP, c, M_INK); }
    void ribbon(Builder& B, const std::vector<vec3>& p, vec3 side, float w, u32 col, float tone) { for (size_t i = 0; i + 1 < p.size(); i++) { float a = i / (float)p.size(), b = (i + 1) / (float)p.size(); vec3 n = UP; B.quadN(p[i] - side * (w * a), p[i] + side * (w * a), p[i + 1] + side * (w * b), p[i + 1] - side * (w * b), n, n, n, n, col, M_TONE, tone * a, 0, tone * a, 0); } }
    Look lookOf(const Sample& a, const Sample& b, float k) { Look l; l.pos = mix(a.p, b.p, k); l.f = norm(mix(a.f, b.f, k)); l.u = norm(mix(a.u, b.u, k)); l.roll = lerpf(a.roll, b.roll, k); l.sa = cross(l.f, l.u); l.sb = l.u; l.sc = cross(l.sa, l.sb); return l; }

    void render(FrameDesc& f, float alpha, float dt, int W, int H) {
        const Track& K = T[kind]; const Theme& th = THEMES[kind]; f.dyn.clear(); f.time = now; f.fog = hexV(th.fog); f.ink = hexV(th.ink); f.fogK = th.fogK; f.clouds = th.clouds; vec3 p = mix(prevPos, c.pos, alpha); camera(f, p, dt, W, H); Builder B(f.dyn); B.sky(f.cam, th.sky);
        Look l; l.pos = p; l.f = c.f; l.u = c.u; l.roll = c.roll; l.sa = c.sa; l.sb = c.sb; l.sc = c.sc; if (kind == TETHER && c.taut) { vec3 o = norm(flat(K.posts[c.post].p - c.pos)); l.u = norm(UP + o * clampf(c.speed() * 0.014f, 0, 0.5f)); } if (kind == COIN && c.down > 0) { l.u = norm(l.u + V(sinf(now * 60), 0, cosf(now * 60)) * (0.10f * c.down)); }
        vec3 lf = l.f; if (kind == TETHER) lf = norm(lf - l.u * dot(lf, l.u)); l.f = lf; craftMesh(B, kind, l, th.craft, th.craft2, false, kind == WING ? clampf(fabsf(c.bank) * 0.5f, 0, 0.8f) : 0);
        if (state == RACE || state == COUNT) { const Run& g = rival(); float t = state == RACE ? c.t / (8 * TICK) : 0; size_t i = (size_t)t; if (i + 1 < g.s.size()) { Look q = lookOf(g.s[i], g.s[i + 1], t - i); if (len(q.pos - p) > 2.5f) craftMesh(B, kind, q, INK, INK, true); } }
        // shadow or landing mark
        if (kind == TETHER) B.shadow(p + UP * 0.06f, V(2.1f, 0, 0), V(0, 0, 2.1f), 0.75f, INK);
        if (kind == COIN) { Frame w = K.at(c.s); vec3 g = p; g.y = w.p.y + 0.07f; vec3 h = dirFrom(c.yaw, 0), rt = cross(h, UP); float a = sinf(c.lean + c.wob); g += rt * (a * Craft::RAD); g.y = w.p.y + 0.07f; B.shadow(g, h * 1.5f, rt * (0.25f + fabsf(a) * 1.5f), 0.7f, INK); }
        if (kind == WING) { vec3 g = V(p.x, 0.35f, p.z), h = norm(flat(c.f)); float q = 1 + p.y * 0.01f; B.shadow(g, h * (2 * q), cross(h, UP) * (4.4f * q), 0.7f, INK); }
        { vec3 sd = kind == MARBLE ? norm(cross(c.vel, c.u)) : kind == WING ? cross(c.f, c.u) : norm(cross(flat(c.vel) + V(1e-4f, 0, 0), UP)); std::vector<vec3> q = trail; if (!q.empty()) q.push_back(p); vec3 up = UP * (kind == MARBLE ? 0.0f : 0.12f); for (vec3& x : q) x += up; if (kind == WING) { for (int s = -1; s < 2; s += 2) { std::vector<vec3> e = q; for (vec3& x : e) x += sd * (4.3f * s); ribbon(B, e, sd, 0.10f, PAPER, 0.9f); } } else ribbon(B, q, sd, kind == TETHER ? 1.1f : 0.35f, th.craft, 0.55f); }

        if (kind == TETHER) {
            vec3 h = p + UP * 1.5f;
            if (c.post >= 0) { const Post& o = K.posts[c.post]; vec3 q = V(o.p.x, o.corner ? 5.2f : 3.2f, o.p.z); float slack = clampf((len(flat(p - o.p)) - c.rope) * -0.3f, 0, 2); vec3 a = h; for (int i = 1; i <= 8; i++) { float k = i / 8.0f; vec3 b = mix(h, q, k) - UP * (slack * 4 * k * (1 - k)); B.beam(a, b, c.reel ? 0.13f : 0.09f, c.side < 0 ? RED : TEAL, M_INK); a = b; }
                vec3 d = norm(flat(c.vel)); if (state != MENU) for (int i = 1; i < 11; i++) { vec3 a0 = p + d * (2.5f + i * 3.2f) + UP * 0.12f, s = cross(d, UP) * 0.22f; B.quad(a0 - s, a0 + s, a0 + s + d * 1.6f, a0 - s + d * 1.6f, UP, PAPER, M_INK); } }      // where the pod flies if the cable is let go now
            else for (int i = 0; i < 2; i++) if (c.want[i] >= 0 && state != MENU) { const Post& o = K.posts[c.want[i]]; float q = o.corner ? 1 : 0.7f, pl = 1 + 0.08f * sinf(now * 9); B.torus(V(o.p.x, o.corner ? 7.6f : 5.4f, o.p.z), V(1, 0, 0), V(0, 0, 1), 2.6f * q * pl, 0.32f * q, 28, 8, i ? TEAL : RED, M_INK); }
        }
        if (kind == MARBLE) {
            vec3 rt = c.r(), a = p + c.f * 3.6f, tip = a + c.f * 1.9f; for (int k = 0; k < 4; k++) { float q = k * PI / 2 + PI / 4, w = q + PI / 2; vec3 x = a + (rt * cosf(q) + c.u * sinf(q)) * 0.55f, y = a + (rt * cosf(w) + c.u * sinf(w)) * 0.55f; B.tri(x, y, tip, norm(x + y - a * 2), RED); }
            for (int i = 0; i < 34; i++) { u32 h = i * 7919 + 13; float x = rnd01(h) * 2 - 1, y = rnd01(h) * 2 - 1, o = rnd01(h), sp = 26 + 20 * rnd01(h), z = fmodf(o * 60 + now * sp, 60.0f) - 14; vec3 q = p + rt * (x * 7) + c.u * (y * 7) + c.f * z; if (len(q - f.cam) > 3) B.beam(q, q + c.f * 1.3f, 0.025f, PAPER, M_INK); }      // dust falling the way you fall
        }
        if (kind == WING) {
            for (int i = 0; i < 260; i++) { u32 h = i * 104729 + 7; float a = rnd01(h) * 2 * PI, r = sqrtf(rnd01(h)) * Track::RAIL_R * 0.95f, rel = fmodf(rnd01(h) * 420 + now * (52 + 14 * rnd01(h)) - c.s, 420.0f); if (rel < 0) rel += 420; float s = c.s + rel - 60; if (!K.railOn(s) || !K.railOn(s + 6)) continue; Frame w = K.at(s), e = K.at(s + 5.5f); vec3 o = w.r * (cosf(a) * r) + w.u * (sinf(a) * r); vec3 q = w.p + o; if (len(q - f.cam) < 5) continue; B.beam(q, e.p + e.r * (cosf(a) * r) + e.u * (sinf(a) * r), 0.06f, PAPER, M_INK); }
            for (int i = 0; i < Track::PACERS; i++) { float ps = K.pacerS(i, c.t); vec3 q = K.pacerPos(i, ps), e = K.pacerPos(i, ps + 2), g = K.pacerPos(i, ps + 14); if (len(q - p) > 700) continue; Look o; o.pos = q; o.f = norm(e - q); vec3 n = norm(g - e), rt = norm(cross(o.f, UP)); float bk = clampf(dot(n, rt) * 6, -1, 1); o.u = norm(UP * cosf(bk) + rt * sinf(bk)); craftMesh(B, WING, o, i == 0 ? TEAL : i == 1 ? 0xE9A23B : 0x7A4F9A, PAPER, false, 0.2f);
                for (int sd = -1; sd < 2; sd += 2) for (int k = 1; k < 42; k++) { float s = ps - k * 5; vec3 w = K.pacerPos(i, s), wn = K.pacerPos(i, s + 1); vec3 r2 = norm(cross(flat(wn - w), UP)), d = norm(wn - w); float up = fmodf(now * 3 + k * 0.37f, 1.6f) - 0.6f, z = 0.55f * (1 - k / 44.0f) + 0.12f; vec3 m = w + r2 * (7.5f * sd) + UP * up; B.tri(m - r2 * z, m + r2 * z, m + UP * (z * 1.5f), d, i == 0 ? TEAL : i == 1 ? 0xE9A23B : 0x7A4F9A, M_INK); } }      // little arrows in the air beside each wake, where it rises
        }
        for (const Spark& s : sparks) puff(B, s.p, s.size * (s.life / s.max + 0.2f), s.c, f);
        hud(f, W, H);
    }

    // ---------------------------------------------------------------- HUD: slips of paper with ink on them
    static void plate(Ui& u, float x, float y, float w, float h) { u.rect(x + 7, y + 7, w, h, hexC(INK, 0.35f)); u.rect(x, y, w, h, hexC(PAPER)); }
    static std::string clock(float t) { char b[32]; int ms = (int)(t * 100 + 0.5f); snprintf(b, sizeof b, "%d:%02d.%02d", ms / 6000, ms / 100 % 60, ms % 100); return b; }
    void hud(FrameDesc& f, int W, int H) {
        Ui u; u.begin(f.ui, W, H); Col ink = hexC(INK), red = hexC(RED), teal = hexC(TEAL), pale = hexC(0x8C86A0); const Track& K = T[kind]; char b[64];
        if (state == MENU) {
            plate(u, 70, 80, 760, 860); u.rect(70, 80, 760, 16, red); u.text(120, 140, "Raceway", 104, ink); u.text(122, 272, "Four things that move like nothing else", 21, pale); float y = 350;
            for (int i = 0; i < KINDS; i++, y += 108) { bool on = i == kind; if (on) u.rect(70, y - 22, 760, 96, ink); Col k = on ? hexC(PAPER) : ink; u.textf(120, y, 40, k, 0, "%d", i + 1); u.text(180, y, NAMES[i], 40, k); u.text(780, y + 4, best[i].time > 0 ? clock(best[i].time).c_str() : "no time", best[i].time > 0 ? 30.0f : 20.0f, on ? hexC(0xF6C95A) : pale, 2); }
            u.text(120, 800, ABOUT[kind], 24, ink); u.textf(120, 846, 20, pale, 0, "Time to beat  %s", clock(rival().time).c_str()); u.text(120, 888, "Up Down: choose     Enter: race", 20, red); return;
        }
        // time and gap
        plate(u, 50, 44, 372, 148); u.text(76, 66, clock(state == COUNT ? 0 : state == DONE ? cur.time : c.t + c.penalty).c_str(), 58, ink); u.textf(76, 150, 20, pale, 0, "%s %s", best[kind].time > 0 ? "best" : "bot", clock(rival().time).c_str()); if (state == RACE && haveDelta) { float d = delta + c.penalty; u.textf(398, 150, 20, d <= 0 ? teal : red, 2, "%c%.2f", d <= 0 ? '-' : '+', fabsf(d)); }
        // progress
        { float x0 = u.W / 2 - 330, w = 660, y = 62; plate(u, x0 - 26, y - 18, w + 52, 36); u.rect(x0, y - 2, w, 4, pale); for (int i = 0; i <= K.gates; i++) u.rect(x0 + w * i / K.gates - 1.5f, y - 8, 3, 16, pale); if (state == RACE) { const Run& g = rival(); size_t i = (size_t)(c.t / (8 * TICK)); float gp = i < g.s.size() ? g.s[i].prog / K.L : 1; float x = x0 + w * clampf(gp, 0, 1); u.tri(x - 9, y - 16, x + 9, y - 16, x, y, pale); } float x = x0 + w * clampf(c.prog / K.L, 0, 1); u.disc(x, y, 11, red); }
        // speed
        plate(u, 50, 906, 250, 124); u.textf(76, 928, 60, ink, 0, "%d", (int)(c.speed() * 3.6f + 0.5f)); u.text(76, 1003, "km/h", 15, pale);
        float cx = u.W / 2;
        if (kind == TETHER) { plate(u, cx - 190, 930, 380, 100); for (int i = 0; i < 2; i++) { bool on = c.post >= 0 && ((c.side > 0) == (i == 1) || c.reel), can = c.want[i] >= 0; Col k = i ? teal : red; float x = cx + (i ? 20 : -170), y = 950; u.rect(x, y, 150, 60, on ? k : hexC(0xE4DAC4)); if (can && !on) u.rect(x, y + 52, 150, 8, k); u.text(x + 75, y + 18, i ? "right" : "left", 24, on ? hexC(PAPER) : can ? ink : pale, 1); } if (c.reel) u.text(cx, 896, "reeling in", 22, hexC(PAPER), 1); }
        if (kind == COIN) { plate(u, cx - 150, 868, 300, 162); float y = 1006, a = clampf(c.lean + c.wob, -1.5f, 1.5f); u.ring(cx, y, 96, 14, -1.0f, 1.0f, hexC(0xE4DAC4)); u.ring(cx, y, 96, 14, 1.0f, 1.40f, red); u.ring(cx, y, 96, 14, -1.40f, -1.0f, red); u.line(cx, y, cx + sinf(a) * 104, y - cosf(a) * 104, 9, ink); u.disc(cx, y, 13, ink); }
        if (kind == WING) { plate(u, cx - 230, 930, 460, 100); u.textf(cx - 205, 950, 34, ink, 0, "%d m", (int)c.pos.y); u.text(cx - 205, 1000, "height", 15, pale); const char* s = c.stall > 0.1f ? "stall: dive" : c.lift > 1.5f ? "rising air" : c.lift < -1 ? "sinking air" : c.jet > 0.15f ? "wind behind you" : "still air"; u.text(cx + 205, 966, s, 24, c.stall > 0.1f || c.lift < -1 ? red : c.lift > 1.5f || c.jet > 0.15f ? teal : pale, 2); if (c.penalty > 0) u.textf(446, 74, 24, red, 0, "+%d s missed rings", (int)c.penalty); }
        if (kind == MARBLE && c.outT > 0.25f) { plate(u, cx - 200, 930, 400, 80); u.text(cx, 956, "get back inside", 28, red, 1); }
        if (state == COUNT) { snprintf(b, sizeof b, "%d", (int)ceilf(count / 0.6f)); u.text(cx + 8, 308, b, 190, hexC(INK, 0.35f), 1); u.text(cx, 300, b, 190, hexC(PAPER), 1); }
        if ((state == COUNT || hint > 0) && state != DONE) { float w = tmax(Ui::width(KEYS1[kind], 26), Ui::width(KEYS2[kind], 26)) + 80; plate(u, cx - w / 2, 128, w, 112); u.text(cx, 150, KEYS1[kind], 26, ink, 1); u.text(cx, 194, KEYS2[kind], 26, red, 1); }
        if (state == DONE) { float a = smooth(0, 0.3f, doneT), y = lerpf(-340, 270, a); plate(u, cx - 370, y, 740, 330); u.rect(cx - 370, y, 740, 14, record ? teal : red); u.text(cx, y + 50, record ? "new best time" : "finished", 34, record ? teal : ink, 1); u.text(cx, y + 116, clock(cur.time).c_str(), 92, ink, 1); u.textf(cx, y + 232, 24, delta <= 0 ? teal : red, 1, "%c%.2f", delta <= 0 ? '-' : '+', fabsf(delta)); u.text(cx, y + 284, "Enter: again     Esc: menu", 20, pale, 1); }
        else if (state == RACE && hint > 0) { const char* s = "R: restart     T: last gate     Esc: menu"; float w = Ui::width(s, 18) + 48; plate(u, u.W - 50 - w, 978, w, 52); u.text(u.W - 50 - w / 2, 995, s, 18, pale, 1); }
    }
};
