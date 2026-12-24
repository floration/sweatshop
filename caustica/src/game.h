// game.h - play state: picking and dragging glass, rotating, stirring, pouring; ripples, melting ice, candles, gates,
// glowing crystals, burning rope, sand that fuses into glass, relay mirrors, sweeping lamps; the eyes (sensors) and the
// win check; the sandbox; then drawing the bench, the glass, the HUD and the chapter menu over the traced light.
#pragma once
#include "world.h"
#include "levels.h"
#include "font.h"
#include "audio.h"
#include <string>

struct Input { float mx = 0, my = 0, wheel = 0; bool lmb = false, rmb = false, lp = false, rp = false, shift = false; bool key[256] = {}, kp[256] = {}; char typed[32] = {}; int nTyped = 0; };
enum { MODE_MENU, MODE_PLAY, MODE_EDIT };
struct Drip { v2 p, v; int tank; };

static const float SHIMMER_THR = 0.55f, LIGHT_GAIN = 0.5f, WIN_HOLD = 1.2f;
static const int PAL_N = 22;
static const char* PAL[PAL_N] = { "LAMP", "LASER", "SPOT", "LENS", "SPREADER", "PRISM", "MIRROR", "CURVE", "HALF-SILVER", "BALL",
    "BLOCK", "FROST", "FILTER", "LUMINA", "RUBY", "MIRAGE", "TANK", "EYE", "CANDLE", "SAND", "BUBBLE", "SCREEN" };

struct Game {
    World w, title; int mode = MODE_MENU, cur = 0, unlocked = 1, menuTab = 0; std::vector<char> done; bool sandbox = false;
    float time = 0, winT = 0, solvedT = 0, fade = 0; bool solved = false, quit = false, showHelp = true;
    int hover = -1, drag = -1, dragMode = 0, hoverBtn = -1, hoverCard = -1; v2 dragOff = { 0, 0 }; float rotA0 = 0, rotM0 = 0, stirT = 0, rotAcc = 0;
    float ox = 0, oy = 0, ppu = 1, uiS = 2; int W = 1, H = 1;
    std::vector<c3> pv; std::vector<Drip> drips; Audio* au = nullptr; char savePath[512] = "caustica.sav";
    // hand-made benches (editor.h fills these in): custom = playing one, testing = playing the one open in the editor
    bool custom = false, testing = false; std::string cname, chint; float padL = 0, padR = 0, padT = 0, padB = 0;
    virtual ~Game() {}
    virtual void reloadCustom() {}
    virtual void leaveCustom() {}
    virtual void customSolved() {}
    virtual void editCurrent() {}
    virtual void mineTab(const Input&, FrameDesc&, float) {}

    void init(Audio* a) { au = a; B_title(title); loadSave(); }
    // the save is "unlocked mask" (the first 32 benches, as older versions wrote it) and then one 0/1 per bench
    void loadSave() {
        done.assign(NUM_LEVELS, 0); FILE* f = fopen(savePath, "rb"); if (!f) return; int u = 1; unsigned m = 0;
        if (fscanf(f, "%d %u", &u, &m) == 2) {
            unlocked = tmax(1, tmin(u, NUM_LEVELS)); for (int i = 0; i < 32 && i < NUM_LEVELS; i++) done[i] = (m >> i) & 1;
            char b[256]; if (fscanf(f, "%255s", b) == 1) for (int i = 0; b[i] && i < NUM_LEVELS; i++) if (b[i] == '1') done[i] = 1;
        }
        fclose(f);
    }
    void save() {
        FILE* f = fopen(savePath, "wb"); if (!f) return; unsigned m = 0; for (int i = 0; i < 32 && i < NUM_LEVELS; i++) if (done[i]) m |= 1u << i;
        fprintf(f, "%d %u\n", unlocked, m); for (int i = 0; i < NUM_LEVELS; i++) fputc(done[i] ? '1' : '0', f); fputc('\n', f); fclose(f);
    }
    bool isSolved(int i) const { return i >= 0 && i < (int)done.size() && done[i]; }
    // a bench opens when at most one bench before it in its chapter is unsolved, so one hard bench never blocks a chapter
    bool isOpen(int i) const {
        if (i < 0 || i >= NUM_LEVELS) return false; if (i < unlocked || isSolved(i)) return true;
        int left = 0; for (int k = i - 1; k >= 0 && LEVELS[k].chapter == LEVELS[i].chapter; k--) if (!isSolved(k)) left++; return left <= 1;
    }
    void reset() { solved = false; winT = solvedT = 0; hover = drag = -1; drips.clear(); fade = 0; mode = MODE_PLAY; w.build(); pv.assign(w.probes.size(), C(0, 0, 0)); }
    void load(int i) { cur = i; sandbox = custom = testing = false; w = World(); LEVELS[i].build(w); reset(); }
    void loadSandbox() { sandbox = true; custom = testing = false; w = World(); B_sandbox(w); reset(); }
    void restart() { if (custom) reloadCustom(); else if (sandbox) loadSandbox(); else load(cur); }
    void layout(int ww, int hh) {   // in the editor the bench shrinks to make room for the panels around it
        W = ww; H = hh; bool e = mode == MODE_EDIT; float l = e ? padL : 0, t = e ? padT : 0, aw = W - l - (e ? padR : 0), ah = H - t - (e ? padB : 0);
        ppu = tmin(aw / BW, ah / BH); ox = l + (aw - BW * ppu) * 0.5f; oy = t + (ah - BH * ppu) * 0.5f; uiS = tmax(2.0f, floorf(H / 360.0f));
    }
    v2 S(v2 p) const { return P(ox + p.x * ppu, oy + p.y * ppu); }
    v2 toW(float x, float y) const { return P((x - ox) / ppu, (y - oy) / ppu); }
    float smallS() const { return tmax(2.0f, floorf(uiS * 0.67f + 0.5f)); }

    // ------------------------------------------------------------ simulation
    void waveStep(Obj& o, float dt) {
        const float c = 1.7f, dx = o.a / (WAVE_N - 1); int n = tmax(1, (int)ceilf(dt * c / dx * 2.5f)); float h = dt / n;
        for (int s = 0; s < n; s++) {
            for (int i = 0; i < WAVE_N; i++) { float l = o.wh[i > 0 ? i - 1 : 1] + o.wh[i < WAVE_N - 1 ? i + 1 : WAVE_N - 2] - 2 * o.wh[i]; o.wv[i] += (c * c * l / (dx * dx) - 0.35f * o.wv[i]) * h; }
            if (o.wind > 0) for (int i = 0; i < WAVE_N; i++) { float x = i * dx; o.wv[i] += o.wind * (sinf(x * 1.9f - time * 2.3f) + 0.7f * sinf(x * 3.3f + time * 3.1f + 1.3f) + 0.5f * sinf(x * 0.8f - time * 1.1f)) * 0.35f * h; }
            float mean = 0; for (int i = 0; i < WAVE_N; i++) { o.wh[i] += o.wv[i] * h; mean += o.wh[i]; } mean /= WAVE_N;
            for (int i = 0; i < WAVE_N; i++) o.wh[i] = clampf(o.wh[i] - mean, -0.6f, 0.6f);
        }
    }
    void stir(Obj& o, float x, float k = 2.2f) {
        float dx = o.a / (WAVE_N - 1); for (int i = 0; i < WAVE_N; i++) { float xi = o.pos.x - o.a * 0.5f + i * dx, g = expf(-(xi - x) * (xi - x) / 0.09f); o.wv[i] -= k * 1.6f * g; }
    }
    void simWorld(World& W_, float dt, bool sounds) {
        for (auto& o : W_.objs) if (o.kind == K_TANK) waveStep(o, dt);
        for (int i = 0; i < (int)W_.objs.size(); i++) {
            Obj& o = W_.objs[i];
            if (o.kind == K_ICE && o.melt < 1 && !o.lit) {   // a second of focused light starts the thaw; then it finishes on its own
                if (o.lux >= o.thr) o.heat += dt; else o.heat = tmax(0.0f, o.heat - dt * 0.5f);
                if (o.heat >= 1.0f) { o.lit = true; if (sounds && au) { au->noise(2500, 0.35f, 0.2f); au->bell(880, 0.12f); } }
            }
            if (o.kind == K_ICE && o.melt < 1 && o.lit) {
                float dm = dt * o.meltRate * (o.lux >= o.thr ? 2.0f : 1.0f); dm = tmin(dm, 1 - o.melt); o.melt += dm;
                if (o.link >= 0) { Obj& t = W_.objs[o.link]; t.level = tmin(t.b - 0.1f, t.level + dm * o.waterPerMelt);
                    if (rnd() < dt * 7) { Drip d; d.p = P(clampf(o.pos.x + rnd(-0.6f, 0.6f), t.pos.x - t.a * 0.5f + 0.3f, t.pos.x + t.a * 0.5f - 0.3f), o.pos.y + 0.75f); d.v = P(0, 0); d.tank = o.link; drips.push_back(d); } }
                if (o.melt >= 0.999f) { o.melt = 1; if (sounds && au) { au->bell(330, 0.2f); au->bell(495, 0.15f); } }
            }
            if (o.kind == K_CANDLE && !o.lit) {
                if (o.lux >= o.thr) o.heat += dt; else o.heat = tmax(0.0f, o.heat - dt * 0.5f);
                if (o.heat > 0.7f) { o.lit = true; if (sounds && au) { au->noise(900, 0.6f, 0.35f); au->bell(220, 0.25f); } }
            }
            if (o.kind == K_SHUTTER && o.link >= 0 && !(o.flags & F_RELAY) && W_.objs[o.link].latched && o.open < 1) {
                if (o.open == 0 && sounds && au) { au->noise(300, 1.2f, 0.3f); au->bell(147, 0.2f); }
                o.open = tmin(1.0f, o.open + dt * 0.8f);
            }
            if ((o.flags & F_RELAY) && o.link >= 0) {
                bool on = W_.objs[o.link].ok;
                if (o.kind == K_SHUTTER) o.open = clampf(o.open + (on ? dt : -dt) * 2.0f, 0, 1);
                else { float tg = on ? o.flipAng : o.baseAng, d = wrapAngle(tg - o.ang), st = 3.0f * dt; if (fabsf(d) > 1e-4f && fabsf(d) <= st && sounds && au) au->click(700, 0.08f); o.ang = wrapAngle(o.ang + clampf(d, -st, st)); }
            }
            if (o.sweepAmp > 0) o.ang = o.baseAng + o.sweepAmp * sinf(time * 2 * PI / o.sweepPer);
            if (o.kind == K_FLUOR) o.glow = damp(o.glow, glowTarget(o.absorbed), 5, dt);
            if (o.kind == K_ROPE) {
                if (!o.burnt) {
                    if (o.lux >= o.thr) o.heat += dt; else o.heat = tmax(0.0f, o.heat - dt * 0.5f);
                    if (o.heat >= 1.0f) { o.burnt = true; o.vy = 0; if (sounds && au) { au->noise(1800, 0.4f, 0.3f); au->bell(392, 0.15f); } }
                } else if (o.hang >= 0 && o.hang < (int)W_.objs.size() && !o.falling) {
                    Obj& h = W_.objs[o.hang]; o.vy += 26 * dt; h.pos.y += o.vy * dt;
                    if (h.pos.y >= o.fallTo) { h.pos.y = o.fallTo; o.falling = true; if (sounds && au) { au->noise(400, 0.5f, 0.35f); au->bell(196, 0.2f); } }
                }
            }
            if (o.kind == K_SAND) {
                if (o.lux >= o.thr) o.heat += dt; else o.heat = tmax(0.0f, o.heat - dt * 0.5f);
                if (o.heat >= 1.5f) { meltSand(o); if (sounds && au) { au->noise(3000, 0.5f, 0.25f); au->bell(1046.5f, 0.15f); au->bell(1568, 0.1f); } }
            }
            if (o.glowT > 0) o.glowT = tmax(0.0f, o.glowT - dt * 0.7f);
        }
        for (size_t i = 0; i < drips.size();) {
            Drip& d = drips[i]; d.v.y += 22 * dt; d.p += d.v * dt; bool kill = d.p.y > BH;
            if (d.tank >= 0 && d.tank < (int)W_.objs.size()) { Obj& t = W_.objs[d.tank]; float sy = t.pos.y - t.level; if (d.p.y >= sy) { kill = true; stir(t, d.p.x, 0.5f); if (sounds && au && rnd() < 0.6f) au->plip(rnd(900, 1500), 0.08f, (d.p.x / BW) * 2 - 1); } }
            if (kill) { drips[i] = drips.back(); drips.pop_back(); } else i++;
        }
    }
    // traces a world and hands every crystal the light it swallowed
    void traceWorld(World& W_, const View& v, std::vector<LV>* lines, std::vector<c3>& probes) {
        std::vector<float> ab; W_.traceAll(v, lines, probes, 0, &ab);
        for (int i = 0; i < (int)W_.objs.size() && i < (int)ab.size(); i++) W_.objs[i].absorbed = ab[i];
    }
    void evaluate(World& W_, float dt, bool sounds) {
        int goals = 0, okc = 0, si = 0;
        for (auto& o : W_.objs) {
            if (o.probe < 0 || o.probe >= (int)pv.size()) { if (o.kind == K_SENSOR) { o.ok = false; o.lux = 0; } else o.lux = 0; continue; }
            c3 m = pv[o.probe]; float lux = (m.r + m.g + m.b) / 3;
            if (o.kind != K_SENSOR) { o.lux = lux; continue; }
            o.flick = damp(o.flick, fabsf(lux - o.prevLux) / tmax(dt, 1e-3f) / (lux + 0.15f), 2.5f, dt); o.prevLux = lux; o.meas = m; o.lux = lux;
            bool ok; if (o.flags & F_DARK) ok = lux < o.thr;
            else { ok = lux >= o.thr && colorOk(m, o.need); if (o.flags & F_GENTLE) ok = ok && lux <= o.thrHi; if (o.flags & F_SHIMMER) ok = ok && o.flick >= SHIMMER_THR; }
            if ((o.flags & F_LATCH) && o.latched) ok = true;
            if (ok && !o.ok && sounds && au) { static const float notes[] = { 523.3f, 659.3f, 784.0f, 987.8f, 1174.7f }; au->bell(notes[si % 5], 0.16f, (o.pos.x / BW) * 2 - 1); o.pulse = 1; }
            o.ok = ok; o.okT = ok ? o.okT + dt : 0; if (o.okT > 0.4f || ((o.flags & F_LATCH) && ok)) o.latched = true;
            if (!(o.flags & F_NOGOAL)) { goals++; if (ok) okc++; } si++;
        }
        if (mode == MODE_PLAY && &W_ == &w && !sandbox) {
            if (goals && okc == goals) winT += dt; else winT = tmax(0.0f, winT - dt * 2);
            if (!solved && winT >= WIN_HOLD) {
                solved = true; solvedT = 0; if (custom) customSolved(); else { done[cur] = 1; save(); }
                if (sounds && au) { const float a[] = { 523.3f, 659.3f, 784.0f, 1046.5f, 1318.5f }; for (int k = 0; k < 5; k++) au->bell(a[k], 0.14f, -0.6f + k * 0.3f); }
            }
        }
    }
    // one simulation tick without drawing (the self-test drives this)
    void tick(float dt) { time += dt; simWorld(w, dt, false); w.build(); View v = { 0, 0, 1, 0, false }; traceWorld(w, v, nullptr, pv); evaluate(w, dt, false); }

    // ------------------------------------------------------------ interaction
    int pick(v2 m, bool all = false) {   // all: the editor may grab anything, a player only what the bench lets move
        int best = -1; float bd = 1e9f;
        for (int i = 0; i < (int)w.objs.size(); i++) {
            const Obj& o = w.objs[i]; if (!all && !(o.flags & (F_MOVE | F_ROT | F_LEVEL | F_STIR | F_SWAP | F_TOGGLE))) continue;
            v2 lp = rotv(m - o.pos, -o.ang); bool in = false; float d = len(m - o.pos);
            switch (o.kind) {
            case K_LENS: in = fabsf(lp.x) < (o.c > 0 ? o.b * 0.5f : o.b + 0.1f) + 0.35f && fabsf(lp.y) < o.a * 0.5f + 0.2f; break;
            case K_PRISM: in = len(lp) < o.a * 0.62f; break;
            case K_SENSOR: in = d < o.pr + 0.3f; d *= 0.5f; break;
            case K_ICE: in = fabsf(m.x - o.pos.x) < o.a * 0.5f + 0.1f && m.y < o.pos.y + 0.1f && m.y > o.pos.y - o.b - 0.1f; break;
            case K_ROPE: in = fabsf(m.x - o.pos.x) < 0.4f && m.y > o.pos.y - 0.2f && m.y < o.pos.y + o.a; break;
            case K_FIBER: d = 1e9f; for (size_t k = 0; k + 1 < o.path.size(); k++) { v2 a = xf(o, o.path[k]), s = xf(o, o.path[k + 1]) - a; float t = clampf(dot(m - a, s) / tmax(dot(s, s), 1e-6f), 0, 1); d = tmin(d, len(m - a - s * t)); } in = d < o.b + 0.35f; break;
            case K_SHUTTER: case K_RECT: case K_GRIN: in = fabsf(lp.x) < o.a * 0.5f + 0.3f && fabsf(lp.y) < o.b * 0.5f + 0.3f; break;
            case K_BALL: in = len(lp) < o.a + 0.25f; break;
            case K_FLUOR: in = len(lp) < o.a + 0.3f; break;
            case K_ARC: in = lp.x > -0.7f && lp.x < 0.6f && fabsf(lp.y) < o.a * sinf(o.b) + 0.2f; break;
            case K_LAMP: in = lp.x > -1.1f && lp.x < 0.4f && fabsf(lp.y) < (o.lampType == L_BEAM ? o.a * 0.5f : 0.2f) + 0.35f; break;
            case K_TANK: in = fabsf(m.x - o.pos.x) < o.a * 0.5f + 0.2f && m.y < o.pos.y + 0.2f && m.y > o.pos.y - o.b; d = 50; break;
            case K_CANDLE: in = fabsf(m.x - o.pos.x) < 0.5f && m.y < o.pos.y + 0.2f && m.y > o.pos.y - o.a - 0.6f; break;
            case K_SAND: in = fabsf(m.x - o.pos.x) < o.a && m.y < o.pos.y + 0.2f && m.y > o.pos.y - o.b - 0.3f; break;
            default: in = d < 1; break;
            }
            if (in && d < bd) { bd = d; best = i; }
        }
        return best;
    }
    void clampObj(Obj& o) {
        if (o.flags & F_MOVE) { o.pos.x = clampf(o.pos.x, o.bmin.x, o.bmax.x); o.pos.y = clampf(o.pos.y, o.bmin.y, o.bmax.y); }
        if (o.amin > -1e8f) o.ang = clampf(o.ang, o.amin, o.amax);
    }
    void rotateBy(Obj& o, float da) {
        o.ang = wrapAngle(o.ang + da); clampObj(o); rotAcc += fabsf(da); if (rotAcc > 4 * DEG) { rotAcc = 0; if (au) au->click(2400, 0.04f); }
    }
    void interact(const Input& in, float dt) {
        v2 m = toW(in.mx, in.my);
        if (drag < 0) hover = hoverBtn >= 0 ? -1 : pick(m);
        if (in.lp && hoverBtn < 0 && hover >= 0 && drag < 0) {
            Obj& o = w.objs[hover];
            if (o.kind == K_TANK) {
                float sy = o.pos.y - o.level;
                if ((o.flags & F_LEVEL) && fabsf(m.y - sy) < 0.6f) { drag = hover; dragMode = 2; if (au) au->click(900, 0.06f); }
                else if ((o.flags & F_MOVE) && m.y > o.pos.y - 0.7f) { drag = hover; dragMode = 0; dragOff = o.pos - m; if (au) au->click(1600, 0.07f); }
                else if ((o.flags & F_STIR) && m.y > sy) { drag = hover; dragMode = 3; stirT = 0; }
            } else if (o.kind == K_LAMP && (o.flags & F_TOGGLE)) { o.on = !o.on; if (au) au->click(1200, 0.1f); }
            else if (o.flags & F_MOVE) { drag = hover; dragMode = 0; dragOff = o.pos - m; if (au) au->click(1600, 0.07f); }
            else if (o.flags & F_ROT) { drag = hover; dragMode = 1; rotA0 = o.ang; rotM0 = atan2f(m.y - o.pos.y, m.x - o.pos.x); }
        }
        if (in.rp && drag < 0 && hover >= 0 && (w.objs[hover].flags & F_ROT)) { Obj& o = w.objs[hover]; drag = hover; dragMode = 1; rotA0 = o.ang; rotM0 = atan2f(m.y - o.pos.y, m.x - o.pos.x); }
        if (drag >= 0) {
            Obj& o = w.objs[drag];
            if (dragMode == 0) { if (!in.lmb) { drag = -1; if (au) au->click(1100, 0.06f); } else { o.pos = m + dragOff; clampObj(o); } }
            else if (dragMode == 1) {
                if (!in.lmb && !in.rmb) drag = -1;
                else { float a = rotA0 + wrapAngle(atan2f(m.y - o.pos.y, m.x - o.pos.x) - rotM0); if (in.shift) a = floorf(a / (5 * DEG) + 0.5f) * 5 * DEG; float da = wrapAngle(a - o.ang); rotateBy(o, da); }
            }
            else if (dragMode == 2) { if (!in.lmb) drag = -1; else { float nl = clampf(o.pos.y - m.y, o.lmin, o.lmax); if (fabsf(nl - o.level) > 0.05f && au && rnd() < 0.3f) au->plip(600 + nl * 120, 0.05f); o.level = nl; } }
            else if (dragMode == 3) { if (!in.lmb) drag = -1; else { stirT -= dt; if (stirT <= 0) { stir(o, m.x); stirT = 0.18f; if (au) au->noise(1400, 0.25f, 0.18f, (m.x / BW) * 2 - 1); } } }
        }
        int tgt = drag >= 0 && dragMode != 2 && dragMode != 3 ? drag : hover;
        if (tgt >= 0 && (w.objs[tgt].flags & F_ROT)) {
            Obj& o = w.objs[tgt]; float step = in.shift ? 0.5f : 3.0f;
            if (in.wheel != 0) rotateBy(o, in.wheel * step * DEG);
            float sp = (in.shift ? 8.0f : 45.0f) * DEG * dt; if (in.key['Q']) rotateBy(o, -sp); if (in.key['E']) rotateBy(o, sp);
        }
        // pour buttons under swappable tanks
        if (in.lp && hoverBtn < 0) for (auto& o : w.objs) if (o.kind == K_TANK && (o.flags & F_SWAP)) { if (fabsf(m.x - o.pos.x) < 1.6f && m.y > o.pos.y + 0.1f && m.y < o.pos.y + 0.9f) { o.liquid = o.liquid == MT_WATER ? MT_OIL : (o.liquid == MT_OIL ? MT_SYRUP : MT_WATER); o.mat = o.liquid; if (au) au->noise(700, 0.5f, 0.25f); } }
    }

    // ------------------------------------------------------------ sandbox
    void spawn(int id, v2 m, v2 mouse) {
        Obj o; bool floor = false; m.x = clampf(m.x, 1.5f, 30.5f); m.y = clampf(m.y, 1.5f, 16);
        switch (id) {
        case 0: o = mkLamp(m.x, m.y, 0, L_BEAM, 1.2f, 1.5f); break;
        case 1: o = mkLamp(m.x, m.y, 0, L_LASER, 0, 6, 640); break;
        case 2: o = mkLamp(m.x, m.y, 0, L_CONE, 40, 1.5f); break;
        case 3: o = mkLens(m.x, m.y, 0, 3.6f, 0.9f); break;
        case 4: o = mkLens(m.x, m.y, 0, 3.0f, 0.5f, -1); break;
        case 5: o = mkPrism(m.x, m.y, 0, 2.4f); break;
        case 6: o = mkRect(m.x, m.y, 2.4f, 0.16f, 45, MT_MIRROR); break;
        case 7: o = mkArc(m.x, m.y, 0, 8, 0.35f); break;
        case 8: o = mkRect(m.x, m.y, 2.0f, 0.1f, 45, MT_SPLIT); break;
        case 9: o.kind = K_BALL; o.mat = MT_GLASS; o.pos = m; o.a = 1.0f; break;
        case 10: o = mkRect(m.x, m.y, 2.4f, 1.2f, 0, MT_GLASS); break;
        case 11: o = mkRect(m.x, m.y, 2.4f, 0.2f, 90, MT_FROST); break;
        case 12: o = mkFilter(m.x, m.y, 600, 700); break;
        case 13: o = mkCrystal(m.x, m.y, false); break;
        case 14: o = mkCrystal(m.x, m.y, true); break;
        case 15: o = mkGrin(m.x, m.y, 0, 6, 2); break;
        case 16: o = mkTank(clampf(m.x, 4.5f, 27.5f), 17.2f, 8, 5, 2.5f, MT_WATER); o.flags = F_LEVEL | F_STIR | F_MOVE; o.bmin = P(4.5f, 17.2f); o.bmax = P(27.5f, 17.2f); floor = true; break;
        case 17: o = mkSensor(m.x, m.y, NEED_ANY, 0.3f); o.flags = F_MOVE; o.bmin = P(0.5f, 0.5f); o.bmax = P(31.5f, 17); floor = true; break;
        case 18: o = mkCandle(m.x, 17.2f, 1.4f, 3.0f); floor = true; break;
        case 19: o = mkSand(m.x, 17.2f, 1.1f, 0.8f, 1.0f, 2.0f); floor = true; break;
        case 20: o.kind = K_BALL; o.mat = MT_AIR; o.pos = m; o.a = 0.9f; break;
        default: o = mkRect(m.x, m.y, 2.4f, 0.5f, 0, MT_WALL); break;
        }
        if (!floor) { o.flags |= F_MOVE | F_ROT; o.bmin = P(0.5f, 0.5f); o.bmax = P(31.5f, 17); }
        else if (id == 18 || id == 19) { o.flags |= F_MOVE; o.bmin = P(1, 17.2f); o.bmax = P(31, 17.2f); }
        w.objs.push_back(o); int k = (int)w.objs.size() - 1; hover = drag = k; dragMode = 0; dragOff = o.pos - mouse;
        if (au) au->click(1600, 0.08f);
    }
    void removeObj(int k) {
        if (k < 0 || k >= (int)w.objs.size()) return; w.objs.erase(w.objs.begin() + k);
        for (auto& o : w.objs) { if (o.link == k) o.link = -1; else if (o.link > k) o.link--; if (o.hang == k) o.hang = -1; else if (o.hang > k) o.hang--; }
        for (auto& d : drips) { if (d.tank == k) d.tank = -1; else if (d.tank > k) d.tank--; }
        hover = drag = -1; if (au) au->noise(600, 0.3f, 0.2f);
    }
    void sandboxKeys(const Input& in) {
        if (drag >= 0 || hover < 0) return; Obj& o = w.objs[hover];
        if (in.kp['X'] || in.kp[VK_DELETE]) { removeObj(hover); return; }
        if (in.kp['T'] && o.kind == K_LAMP) { o.on = !o.on; if (au) au->click(1200, 0.1f); }
        if (in.kp['C']) {
            if (o.kind == K_LAMP) { const float l[4] = { 0, 640, 532, 450 }; int k = 0; for (int i = 0; i < 4; i++) if (fabsf(o.lam - l[i]) < 1) k = i; o.lam = l[(k + 1) % 4]; }
            else if (o.kind == K_RECT && o.mat == MT_FILTER) { const float lo[4] = { 600, 495, 400, 515 }, hi[4] = { 700, 570, 490, 700 }; int k = 0; for (int i = 0; i < 4; i++) if (fabsf(o.lo - lo[i]) < 1) k = i; k = (k + 1) % 4; o.lo = lo[k]; o.hi = hi[k]; }
            else if (o.kind == K_SENSOR) o.need = (o.need + 1) % NEED_COUNT;
            else if (o.kind == K_FLUOR) { bool ruby = o.emitLam < 600; o.emitLam = ruby ? 640.0f : 530.0f; o.absorbBelow = ruby ? 580.0f : 490.0f; }
            else if (o.kind == K_TANK) { o.liquid = o.liquid == MT_WATER ? MT_OIL : (o.liquid == MT_OIL ? MT_SYRUP : MT_WATER); o.mat = o.liquid; }
            if (au) au->click(1800, 0.08f);
        }
    }

    // ------------------------------------------------------------ frame
    void toMenu() { mode = MODE_MENU; fade = 0; if (custom) menuTab = NUM_CHAPTERS + 1; else if (!sandbox && cur >= 0 && cur < NUM_LEVELS) menuTab = LEVELS[cur].chapter; else menuTab = NUM_CHAPTERS; if (au) au->click(800, 0.08f); }
    void frame(const Input& in, float dt, FrameDesc& fd) {
        time += dt; fade = tmin(1.0f, fade + dt * 2.5f); fd.clear(); layout(W, H);
        fd.time = time; fd.ox = ox; fd.oy = oy; fd.ppu = ppu; fd.boardW = BW; fd.exposure = 1.7f; fd.fade = 0.25f + 0.75f * smooth(0, 1, fade); fd.vignette = 0.9f; fd.tint = C(0.03f, 0.036f, 0.048f); fd.grid = 0.5f;
        View v = { ox, oy, ppu, LIGHT_GAIN, true };
        if (mode == MODE_MENU) {
            if (in.kp[VK_ESCAPE]) quit = true;
            simWorld(title, dt, false); title.build(); std::vector<c3> tp; title.traceAll(v, &fd.rays, tp);
            fd.exposure = 1.35f; drawWorld(title, fd, false); drawMenu(in, fd); return;
        }
        if (in.kp[VK_ESCAPE]) { if (custom) leaveCustom(); else toMenu(); return; }
        if (in.kp['R']) { restart(); if (au) au->noise(500, 0.4f, 0.15f); return; }
        if (in.kp['H']) showHelp = !showHelp;
        if (!sandbox && !custom && in.kp['N'] && isOpen(cur + 1)) { load(cur + 1); return; }
        if (!sandbox && !custom && in.kp['P'] && cur > 0) { load(cur - 1); return; }
        hudButtons(in); if (mode != MODE_PLAY) return;
        if (solved) { solvedT += dt; if (solvedT > 0.6f && ((in.lp && hoverBtn < 0) || in.kp[VK_RETURN] || in.kp[VK_SPACE])) { if (custom) leaveCustom(); else if (cur + 1 < NUM_LEVELS) load(cur + 1); else toMenu(); return; } }
        if (sandbox) sandboxKeys(in);
        interact(in, dt);
        simWorld(w, dt, true);
        w.build(); traceWorld(w, v, &fd.rays, pv);
        evaluate(w, dt, true);
        drawWorld(w, fd, true); drawHud(in, fd);
    }

    // ------------------------------------------------------------ drawing
    void polyFill(std::vector<LV>& o, const std::vector<SV>& c, c3 col, float a) {
        v2 cen = P(0, 0); for (auto& s : c) cen += s.p; cen = cen * (1.0f / c.size()); v2 sc = S(cen);
        for (size_t i = 0; i < c.size(); i++) tri(o, sc, S(c[i].p), S(c[(i + 1) % c.size()].p), col, a);
    }
    void bandFill(std::vector<LV>& o, const std::vector<SV>& c, c3 col, float a) {
        int n = (int)c.size(), h = n / 2; for (int i = 0; i + 1 < h; i++) { v2 a0 = S(c[i].p), a1 = S(c[i + 1].p), b0 = S(c[n - 1 - i].p), b1 = S(c[n - 2 - i].p); tri(o, a0, a1, b1, col, a); tri(o, a0, b1, b0, col, a); }
    }
    void polyLine(std::vector<LV>& o, const std::vector<SV>& c, float wpx, c3 col, float a) { for (size_t i = 0; i < c.size(); i++) line(o, S(c[i].p), S(c[(i + 1) % c.size()].p), wpx, col, a); }
    void dashed(std::vector<LV>& o, v2 a, v2 b, float wpx, c3 col, float al, float dash = 0.25f) {
        float L = len(b - a); int n = (int)(L / dash); for (int i = 0; i < n; i += 2) line(o, S(lerpv(a, b, (float)i / n)), S(lerpv(a, b, (float)(i + 1) / n)), wpx, col, al);
    }
    void rectW(std::vector<LV>& o, const Obj& ob, float x0, float y0, float x1, float y1, c3 col, float a) {   // rect in the object's local frame
        v2 p0 = S(xf(ob, P(x0, y0))), p1 = S(xf(ob, P(x1, y0))), p2 = S(xf(ob, P(x1, y1))), p3 = S(xf(ob, P(x0, y1))); tri(o, p0, p1, p2, col, a); tri(o, p0, p2, p3, col, a);
    }
    static void matStyle(int m, c3& fill, float& fa, c3& edge, float& ea) {
        switch (m) {
        case MT_GLASS: fill = C(0.55f, 0.8f, 1.0f); fa = 0.1f; edge = C(0.78f, 0.93f, 1.0f); ea = 0.85f; break;
        case MT_FLINT: fill = C(0.78f, 0.7f, 1.0f); fa = 0.14f; edge = C(0.92f, 0.86f, 1.0f); ea = 0.9f; break;
        case MT_ICE: fill = C(0.8f, 0.95f, 1.0f); fa = 0.3f; edge = C(0.92f, 1.0f, 1.0f); ea = 0.9f; break;
        case MT_MIRROR: fill = C(0.74f, 0.78f, 0.84f); fa = 0.97f; edge = C(1, 1, 1); ea = 1; break;
        case MT_SPLIT: fill = C(0.65f, 0.7f, 0.8f); fa = 0.55f; edge = C(0.95f, 0.95f, 1.0f); ea = 0.9f; break;
        case MT_FROST: fill = C(0.9f, 0.95f, 1.0f); fa = 0.32f; edge = C(0.95f, 1, 1); ea = 0.8f; break;
        case MT_FLUOR: fill = C(0.3f, 0.9f, 0.45f); fa = 0.3f; edge = C(0.7f, 1.0f, 0.75f); ea = 0.9f; break;
        case MT_AIR: fill = C(0.85f, 0.95f, 1.0f); fa = 0.1f; edge = C(0.92f, 0.98f, 1.0f); ea = 0.95f; break;
        case MT_SUGAR: fill = C(1.0f, 0.85f, 0.6f); fa = 0.06f; edge = C(1.0f, 0.9f, 0.72f); ea = 0.8f; break;
        default: fill = C(0.075f, 0.08f, 0.1f); fa = 1; edge = C(0.2f, 0.22f, 0.27f); ea = 1; break;
        }
    }
    const char* partName(const Obj& o) const {
        switch (o.kind) {
        case K_LENS: if (o.mat == MT_AIR) return o.c > 0 ? "FAT AIR LENS" : "PINCHED AIR LENS"; return o.c > 0 ? "LENS" : "SPREADING LENS";
        case K_PRISM: return "FLINT PRISM";
        case K_ARC: return "CURVED MIRROR";
        case K_BALL: return o.mat == MT_AIR ? "AIR BUBBLE" : "GLASS BALL";
        case K_FLUOR: return o.emitLam > 600 ? "RUBY" : "LUMINA CRYSTAL";
        case K_GRIN: return "MIRAGE GLASS";
        case K_RECT: if (o.mat == MT_FILTER) return o.lo < 450 && o.hi > 520 ? "CYAN FILTER" : o.lo >= 590 ? "RED FILTER" : (o.lo >= 505 ? "YELLOW FILTER" : (o.lo >= 480 ? "GREEN FILTER" : "BLUE FILTER")); if (o.mat == MT_GLASS) return "GLASS BLOCK"; return matName[o.mat];
        }
        return matName[o.mat];
    }
    void drawWorld(World& W_, FrameDesc& fd, bool play) {
        std::vector<LV>& U = fd.ui; std::vector<LV>& G = fd.glow; std::vector<std::vector<SV>> sh; float px = tmax(1.0f, ppu / 40.0f);
        // rails for the hovered/dragged thing
        int sel = drag >= 0 ? drag : hover;
        if (play && !sandbox && sel >= 0 && sel < (int)W_.objs.size() && (W_.objs[sel].flags & F_MOVE)) { const Obj& o = W_.objs[sel]; c3 rc = C(0.6f, 0.8f, 1.0f);
            if (o.bmin.x == o.bmax.x || o.bmin.y == o.bmax.y) { line(U, S(o.bmin), S(o.bmax), 2 * px, rc, 0.25f); disc(U, S(o.bmin), 3 * px, rc, 0.4f, 10); disc(U, S(o.bmax), 3 * px, rc, 0.4f, 10); }
            else { v2 a = o.bmin, b = P(o.bmax.x, o.bmin.y), c = o.bmax, d = P(o.bmin.x, o.bmax.y); dashed(U, a, b, px, rc, 0.18f); dashed(U, b, c, px, rc, 0.18f); dashed(U, c, d, px, rc, 0.18f); dashed(U, d, a, px, rc, 0.18f); } }
        // gate and relay links
        for (auto& o : W_.objs) if (o.link >= 0 && o.link < (int)W_.objs.size() && (o.kind == K_SHUTTER || (o.flags & F_RELAY))) {
            bool relay = (o.flags & F_RELAY) != 0, on = W_.objs[o.link].ok; c3 lc = relay ? C(0.3f, 0.85f, 1.0f) : C(0.9f, 0.7f, 0.2f);
            dashed(U, W_.objs[o.link].pos, o.pos, px, lc, relay ? (on ? 0.4f : 0.18f) : (o.open > 0 ? 0.1f : 0.22f), 0.3f); }
        for (int i = 0; i < (int)W_.objs.size(); i++) { Obj& o = W_.objs[i]; bool hv = play && (i == sel); o.hover = damp(o.hover, hv ? 1.0f : 0.0f, 12, 1 / 60.0f); o.pulse = tmax(0.0f, o.pulse - 1 / 60.0f); }
        for (int pass = 0; pass < 3; pass++)
            for (int i = 0; i < (int)W_.objs.size(); i++) {
                Obj& o = W_.objs[i];
                bool walls = (o.kind == K_RECT && o.mat == MT_WALL) || o.kind == K_SHUTTER, top = o.kind == K_SENSOR || o.kind == K_LAMP;
                if (pass != (walls ? 0 : (top ? 2 : 1))) continue;
                switch (o.kind) {
                case K_SENSOR: drawSensor(fd, o, px); break;
                case K_LAMP: drawLamp(fd, o, px); break;
                case K_TANK: drawTank(fd, W_, i, px); break;
                case K_CANDLE: drawCandle(fd, W_, i, px); break;
                case K_ROPE: drawRope(fd, W_, i, px); break;
                default: {
                    if (!W_.shape(i, sh)) break; c3 fc, ec; float fa, ea; matStyle(o.mat, fc, fa, ec, ea);
                    if (o.kind == K_RECT && o.mat == MT_FILTER) { c3 s = specRGB((o.lo + o.hi) * 0.5f); float mx = tmax(s.r, tmax(s.g, s.b)); fc = s * (1.0f / mx); ec = mixc(fc, C(1, 1, 1), 0.4f); fa = 0.45f; ea = 0.9f; }
                    if (o.kind == K_SHUTTER) { fc = C(0.09f, 0.08f, 0.06f); ec = C(0.55f, 0.42f, 0.12f); }
                    if (o.kind == K_FLUOR) { c3 s = o.emitLam > 600 ? C(1.0f, 0.22f, 0.25f) : C(0.3f, 1.0f, 0.4f); fc = s; ec = mixc(s, C(1, 1, 1), 0.45f); fa = 0.28f + 0.12f * tmin(o.glow, 3.0f); }
                    if (o.kind == K_RECT && o.mat == MT_WALL && (o.flags & F_MOVE)) { fc = C(0.15f, 0.17f, 0.22f); ec = C(0.6f, 0.75f, 0.95f); }
                    if (o.kind == K_SAND) { fc = C(0.58f, 0.47f, 0.3f); ec = C(0.78f, 0.66f, 0.44f); fa = 1; ea = 0.9f; }
                    for (auto& c : sh) {
                        if (o.kind == K_ARC || o.kind == K_FIBER) bandFill(U, c, fc, fa); else polyFill(U, c, fc, fa);
                        float e = ea * (0.75f + 0.25f * o.hover); polyLine(U, c, (o.mat == MT_WALL ? 1.5f : 1.6f + o.hover) * px, mixc(ec, C(1, 1, 1), o.hover * 0.5f), e);
                    }
                    if (o.kind == K_SHUTTER) { float w2 = o.a * 0.5f, h2 = o.b * 0.5f, dx = o.open * (o.a + 0.1f); for (float s = -w2 + 0.15f; s < w2; s += 0.5f) rectW(U, o, s + dx, -h2, s + dx + 0.22f, h2, C(0.7f, 0.52f, 0.1f), 0.55f); }
                    if (o.kind == K_RECT && o.mat == MT_MIRROR) { float w2 = o.a * 0.5f; c3 mc = (o.flags & F_RELAY) ? C(0.5f, 0.9f, 1.0f) : C(1, 1, 1); line(U, S(xf(o, P(-w2, -o.b * 0.5f))), S(xf(o, P(w2, -o.b * 0.5f))), 1.2f * px, mc, 0.9f); line(U, S(xf(o, P(-w2, o.b * 0.5f))), S(xf(o, P(w2, o.b * 0.5f))), 1.2f * px, mc, 0.9f);
                        if (o.flags & F_RELAY) { disc(U, S(o.pos), 4 * px, C(0.1f, 0.12f, 0.16f), 1, 12); ring(U, S(o.pos), 4 * px, 1.5f * px, C(0.3f, 0.85f, 1.0f), 0.9f); } }
                    if (o.sweepAmp > 0) { disc(U, S(o.pos), 4 * px, C(0.1f, 0.12f, 0.16f), 1, 12); ring(U, S(o.pos), 4 * px, 1.5f * px, C(1.0f, 0.8f, 0.4f), 0.95f); }
                    if (o.kind == K_RECT && o.mat == MT_WALL) { float w2 = o.a * 0.5f, h2 = o.b * 0.5f; line(U, S(xf(o, P(-w2, -h2 + 0.04f))), S(xf(o, P(w2, -h2 + 0.04f))), px, C(0.3f, 0.33f, 0.4f), 0.8f); }
                    if (o.kind == K_ICE) { float f = sqrtf(1 - o.melt); for (int k = 0; k < 4; k++) { u32 hh = (u32)(i * 97 + k * 13); v2 a = P((hashf(hh) - 0.5f) * o.a * f * 0.8f, -o.b * f * hashf(hh + 1)), b = a + dirOf(hashf(hh + 2) * 6.28f) * (0.3f + 0.4f * hashf(hh + 3)) * f; line(U, S(xf(o, a)), S(xf(o, b)), px, C(1, 1, 1), 0.35f); }
                        if (o.lux >= o.thr && o.melt < 1) glowDisc(G, S(xf(o, P(0, -o.b * f * 0.5f))), o.a * f * ppu * 0.6f, C(0.15f, 0.12f, 0.05f) * (0.7f + 0.3f * sinf(time * 9))); }
                    if (o.kind == K_FLUOR) {
                        c3 s = specRGB(o.emitLam); float mx = tmax(s.r, tmax(s.g, s.b)); s = s * (1.0f / mx); float g = tmin(o.glow, 4.0f);
                        if (g > 0.02f) { glowDisc(G, S(o.pos), (o.a + 0.5f + 0.4f * g) * ppu, s * (0.1f * g)); glowDisc(G, S(o.pos), o.a * ppu, s * (0.12f * g)); }
                        for (int k = 0; k < 3; k++) { float t = (30 + 120 * k) * DEG + o.ang; line(U, S(o.pos), S(o.pos + dirOf(t) * (o.a * 0.85f)), px, mixc(s, C(1, 1, 1), 0.5f), 0.35f + 0.1f * g); }
                    }
                    if (o.kind == K_GRIN) {   // denser toward the bottom of the block: draw the gradient as bands
                        float w2 = o.a * 0.5f, h2 = o.b * 0.5f; const int NB = 8;
                        for (int k = 0; k < NB; k++) rectW(U, o, -w2, -h2 + o.b * k / NB, w2, -h2 + o.b * (k + 1) / NB, C(1.0f, 0.8f, 0.5f), 0.02f + 0.03f * k);
                        line(U, S(xf(o, P(-w2, h2 - 0.05f))), S(xf(o, P(w2, h2 - 0.05f))), 2 * px, C(1.0f, 0.75f, 0.45f), 0.7f);
                    }
                    if (o.kind == K_SAND) {
                        for (int k = 0; k < 18; k++) { u32 hh = (u32)(i * 131 + k * 17); float x = (hashf(hh) * 2 - 1) * o.a * 0.85f, top = o.b * 0.5f * (1 + cosf(PI * x / o.a)), y = -top * hashf(hh + 1) * 0.9f; disc(U, S(xf(o, P(x, y))), px, C(0.85f, 0.75f, 0.52f), 0.8f, 5); }
                        float hf = clampf(o.heat / 1.5f, 0, 1); if (hf > 0) glowDisc(G, S(xf(o, P(0, -o.b * 0.6f))), (0.5f + 0.7f * hf) * ppu, C(0.6f, 0.25f, 0.05f) * hf * (0.8f + 0.2f * sinf(time * 17)));
                        if (play && !sandbox) text(U, S(o.pos).x, S(o.pos).y + 6 * px, uiS * 0.67f, "SAND", C(0.85f, 0.72f, 0.5f), 0.7f, 1);
                    }
                    if (o.kind == K_BALL && o.glowT > 0) glowDisc(G, S(o.pos), (o.a + 1.5f) * ppu, C(0.6f, 0.35f, 0.1f) * o.glowT);
                    if (play && (o.flags & (F_MOVE | F_ROT)) && o.hover > 0.01f) {
                        v2 c = S(o.pos); disc(U, c, 3 * px, C(1, 1, 1), 0.7f * o.hover, 12);
                        if (o.flags & F_ROT) { float r = (o.kind == K_LENS ? o.a * 0.5f : (o.kind == K_PRISM ? o.a * 0.6f : (o.kind == K_ARC ? o.a * sinf(o.b) : (o.kind == K_FLUOR || o.kind == K_BALL ? o.a : tmax(o.a, o.b) * 0.5f)))) * ppu + 10 * px;
                            ring(U, c, r, 1.5f * px, C(0.7f, 0.85f, 1.0f), 0.35f * o.hover, o.ang - 0.5f, o.ang + 0.5f, 30); ring(U, c, r, 1.5f * px, C(0.7f, 0.85f, 1.0f), 0.35f * o.hover, o.ang + PI - 0.5f, o.ang + PI + 0.5f, 30); }
                    }
                    if (play && o.mat != MT_WALL && (o.flags & (F_MOVE | F_ROT)) && o.hover > 0.5f && drag < 0) {
                        float off = o.kind == K_LENS ? o.a * 0.5f + 0.3f : (o.kind == K_RECT || o.kind == K_GRIN ? tmax(o.a, o.b) * 0.5f + 0.4f : (o.kind == K_ARC ? o.a * sinf(o.b) + 0.4f : 1.3f));
                        text(U, S(o.pos).x, S(o.pos).y + off * ppu, uiS * 0.67f, partName(o), C(0.8f, 0.9f, 1), 0.8f, 1);
                    }
                } break;
                }
            }
        for (auto& d : drips) { v2 p = S(d.p); disc(U, p, 2.2f * px, C(0.75f, 0.9f, 1.0f), 0.8f, 8); }
    }
    void drawLamp(FrameDesc& fd, Obj& o, float px) {
        std::vector<LV>& U = fd.ui; float hw = (o.lampType == L_BEAM ? o.a * 0.5f + 0.15f : 0.22f), dep = o.lampType == L_LASER ? 1.1f : 0.7f; c3 body = C(0.16f, 0.17f, 0.2f);
        rectW(U, o, -dep, -hw, 0, hw, body, 1); rectW(U, o, -dep, -hw, -dep + 0.12f, hw, C(0.26f, 0.27f, 0.32f), 1);
        c3 ap = o.lam > 0 ? specRGB(o.lam) * 0.6f : C(1.0f, 0.95f, 0.8f); float mx = tmax(ap.r, tmax(ap.g, ap.b)); ap = ap * (1.0f / mx);
        line(U, S(xf(o, P(-0.02f, -hw + 0.05f))), S(xf(o, P(-0.02f, hw - 0.05f))), 3 * px, o.on ? ap : C(0.2f, 0.2f, 0.2f), 1);
        if (o.on) glowDisc(fd.glow, S(xf(o, P(-0.05f, 0))), (hw + 0.4f) * ppu, ap * 0.25f);
        for (float s = -hw + 0.15f; s < hw - 0.1f; s += 0.3f) line(U, S(xf(o, P(-dep + 0.2f, s))), S(xf(o, P(-0.15f, s))), px, C(0.08f, 0.08f, 0.1f), 0.9f);
        if (o.flags & (F_MOVE | F_ROT)) { line(U, S(xf(o, P(-dep, -hw))), S(xf(o, P(0, -hw))), (1 + o.hover) * px, C(0.7f, 0.85f, 1), 0.5f + 0.5f * o.hover); line(U, S(xf(o, P(-dep, hw))), S(xf(o, P(0, hw))), (1 + o.hover) * px, C(0.7f, 0.85f, 1), 0.5f + 0.5f * o.hover); }
        if (o.sweepAmp > 0) { v2 c = S(o.pos); float r = 1.6f * ppu; ring(U, c, r, px, C(1.0f, 0.85f, 0.5f), 0.25f, o.baseAng - o.sweepAmp, o.baseAng + o.sweepAmp, 40); }
    }
    void drawRope(FrameDesc& fd, World& W_, int i, float px) {
        Obj& o = W_.objs[i]; std::vector<LV>& U = fd.ui; c3 rc = C(0.72f, 0.56f, 0.34f); float hf = clampf(o.heat, 0, 1);
        line(U, S(o.pos + P(-0.4f, 0)), S(o.pos + P(0.4f, 0)), 3 * px, C(0.35f, 0.37f, 0.42f), 1);
        if (!o.burnt) {
            v2 a = o.pos, b = o.pos + P(0, o.a); line(U, S(a), S(b), 2.5f * px, rc, 1);
            for (float t = 0.1f; t < o.a; t += 0.22f) line(U, S(a + P(-0.06f, t)), S(a + P(0.06f, t + 0.1f)), px, C(0.45f, 0.33f, 0.18f), 0.9f);
            if (hf > 0) { v2 m = S(o.pos + P(0, o.a * 0.5f)); glowDisc(fd.glow, m, (0.3f + 0.4f * hf) * ppu, C(0.7f, 0.3f, 0.05f) * hf); disc(U, m, 2.5f * px, mixc(rc, C(1, 0.5f, 0.1f), hf), 1, 8); }
            if (o.hover < 0.5f) text(U, S(b).x + 6 * px, S(o.pos + P(0, o.a * 0.5f)).y - 3.5f * uiS * 0.67f, uiS * 0.67f, "ROPE", rc, 0.7f);
        } else {
            v2 a = o.pos; line(U, S(a), S(a + P(0.05f, 0.45f)), 2.5f * px, rc, 1); line(U, S(a + P(0.05f, 0.45f)), S(a + P(-0.05f, 0.6f)), 1.5f * px, C(0.2f, 0.15f, 0.1f), 1);
        }
    }
    void drawSensor(FrameDesc& fd, Obj& o, float px) {
        std::vector<LV>& U = fd.ui; v2 c = S(o.pos); float r = o.pr * ppu * 1.15f; c3 nc = needCol[o.need]; bool dark = (o.flags & F_DARK) != 0, key = (o.flags & F_NOGOAL) != 0, gentle = (o.flags & F_GENTLE) != 0, latch = (o.flags & F_LATCH) != 0;
        if (o.flags & F_SHIMMER) nc = C(1.0f, 0.55f, 0.25f);
        if (gentle) nc = C(0.75f, 0.6f, 1.0f);
        if (latch) nc = C(1.0f, 0.85f, 0.45f);
        bool glare = gentle && o.lux > o.thrHi;
        float frac = dark ? 0 : clampf(o.lux / o.thr, 0, 1); if (o.flags & F_SHIMMER) frac = tmin(frac, clampf(o.flick / SHIMMER_THR, 0, 1));
        if (key) { v2 q[4] = { c + P(0, -r * 1.3f), c + P(r * 1.3f, 0), c + P(0, r * 1.3f), c + P(-r * 1.3f, 0) }; for (int k = 0; k < 4; k++) line(U, q[k], q[(k + 1) % 4], 3 * px, o.latched || o.ok ? C(1, 0.8f, 0.3f) : C(0.6f, 0.5f, 0.3f), 0.9f); }
        if (latch) { for (int k = 0; k < 8; k++) { float t = k * PI / 4 + time * 0.3f; line(U, c + dirOf(t) * (r * 1.25f), c + dirOf(t) * (r * 1.5f), 2 * px, o.latched ? nc : nc * 0.45f, 0.9f); } }
        disc(U, c, r, C(0.02f, 0.025f, 0.035f), 0.55f, 32);
        ring(U, c, r, 3 * px, C(0.05f, 0.06f, 0.08f), 0.9f);
        ring(U, c, r, 2 * px, nc * 0.55f, 0.9f);
        if (glare) ring(U, c, r * 1.35f, 2 * px, C(1, 0.25f, 0.2f), 0.6f + 0.35f * sinf(time * 12));
        if (frac > 0 && !o.ok) ring(U, c, r, 2.5f * px, glare ? C(1, 0.3f, 0.25f) : nc, 0.95f, -PI / 2, -PI / 2 + 2 * PI * frac, 48);
        if (o.ok && !dark) { float p = 0.7f + 0.3f * sinf(time * 5 + o.pos.x); glowDisc(fd.glow, c, r * (2.4f + o.pulse * 2), nc * (0.35f * p + o.pulse * 0.5f)); ring(U, c, r, 2.5f * px, mixc(nc, C(1, 1, 1), 0.4f), 1); }
        // the eye itself
        float open = o.ok ? 1.0f : 0.25f + 0.5f * frac; if (dark) open = o.ok ? 0.15f : 1.0f; if (glare) open = 0.1f;
        if (o.flags & F_SHIMMER) {
            float wig = o.ok ? sinf(time * 14) * 0.25f : sinf(time * 1.5f) * 0.05f; v2 d = dirOf(wig), n = perp(d); c3 fcol = o.ok ? C(1.0f, 0.62f, 0.3f) : C(0.55f, 0.38f, 0.25f);
            for (int k = 0; k < 16; k++) { float a0 = 2 * PI * k / 16, a1 = 2 * PI * (k + 1) / 16; tri(U, c, c + d * (cosf(a0) * r * 0.55f) + n * (sinf(a0) * r * 0.3f), c + d * (cosf(a1) * r * 0.55f) + n * (sinf(a1) * r * 0.3f), fcol, 0.95f); }
            v2 tb = c - d * (r * 0.5f); tri(U, tb, tb - d * (r * 0.4f) + n * (r * 0.3f), tb - d * (r * 0.4f) - n * (r * 0.3f), fcol, 0.95f); disc(U, c + d * (r * 0.3f) - n * (r * 0.08f), 1.5f * px, C(0, 0, 0), 1, 6);
        } else {
            for (int k = 0; k < 20; k++) { float a0 = PI * k / 20, a1 = PI * (k + 1) / 20; float y0 = sinf(a0) * r * 0.45f * open, y1 = sinf(a1) * r * 0.45f * open;
                v2 p0 = c + P(-cosf(a0) * r * 0.75f, 0), p1 = c + P(-cosf(a1) * r * 0.75f, 0); tri(U, p0 + P(0, -y0), p1 + P(0, -y1), p1 + P(0, y1), C(0.85f, 0.88f, 0.92f), 0.9f); tri(U, p0 + P(0, -y0), p1 + P(0, y1), p0 + P(0, y0), C(0.85f, 0.88f, 0.92f), 0.9f); }
            c3 iris = o.need == NEED_WHITE ? C(0.85f, 0.9f, 1.0f) : nc;
            if (open > 0.2f) disc(U, c, r * 0.3f * tmin(1.0f, open * 1.2f), o.ok ? iris : iris * 0.5f, 1, 16);
            if (open > 0.2f) disc(U, c, r * 0.12f * tmin(1.0f, open * 1.2f), C(0, 0, 0), 1, 10);
            if (dark) line(U, c + P(-r * 0.8f, r * 0.8f), c + P(r * 0.8f, -r * 0.8f), 2.5f * px, o.ok ? C(0.5f, 0.55f, 0.7f) : C(1, 0.25f, 0.2f), 0.95f);
        }
        char lb[32]; const char* lab = dark ? "DARK" : (o.flags & F_SHIMMER ? "SHIMMER" : (gentle ? (glare ? "TOO BRIGHT" : "GENTLE") : nullptr));
        if (!lab) { if (latch) { snprintf(lb, sizeof lb, "LATCH%s%s", o.need ? " " : "", o.need ? needName[o.need] : ""); lab = lb; } else lab = o.need ? needName[o.need] : (key ? "KEY" : nullptr); }
        if (lab) { float sm = smallS(); text(U, c.x, o.pos.y > 15 ? c.y - r - 5 * px - 7 * sm : c.y + r + 5 * px, uiS * 0.67f, lab, mixc(nc, C(1, 1, 1), 0.3f), 0.85f, 1); }
    }
    void drawTank(FrameDesc& fd, World& W_, int i, float px) {
        Obj& o = W_.objs[i]; std::vector<LV>& U = fd.ui; float w2 = o.a * 0.5f; v2 bl = P(o.pos.x - w2, o.pos.y), br = P(o.pos.x + w2, o.pos.y);
        c3 lc = o.liquid == MT_OIL ? C(0.95f, 0.62f, 0.15f) : (o.liquid == MT_SYRUP ? C(0.85f, 0.45f, 1.0f) : C(0.25f, 0.55f, 0.95f)); float la = o.liquid == MT_WATER ? 0.2f : 0.28f;
        if (o.level > 0.02f) {
            for (int k = 0; k + 1 < WAVE_N; k++) { float x0 = o.pos.x - w2 + o.a * k / (WAVE_N - 1), x1 = o.pos.x - w2 + o.a * (k + 1) / (WAVE_N - 1); float y0 = o.pos.y - tmax(0.02f, o.level + o.wh[k]), y1 = o.pos.y - tmax(0.02f, o.level + o.wh[k + 1]);
                v2 a = S(P(x0, y0)), b = S(P(x1, y1)), c = S(P(x1, o.pos.y)), d = S(P(x0, o.pos.y)); tri(U, a, b, c, lc, la); tri(U, a, c, d, lc, la); line(U, a, b, 1.6f * px, mixc(lc, C(1, 1, 1), 0.6f), 0.75f); }
        }
        if (o.b < BH - 0.5f) { c3 gc = C(0.7f, 0.85f, 0.95f); float gl = 0.55f + 0.3f * o.hover * ((o.flags & F_MOVE) ? 1 : 0); line(U, S(bl), S(br), 2 * px, gc, gl); line(U, S(bl), S(bl + P(0, -o.b)), 2 * px, gc, gl); line(U, S(br), S(br + P(0, -o.b)), 2 * px, gc, gl);
            for (float y = 1; y < o.b; y += 1) { line(U, S(bl + P(0, -y)), S(bl + P(0.25f, -y)), px, gc, 0.35f); } }
        if (o.flags & F_LEVEL) { float sy = o.pos.y - o.level; v2 h = S(P(o.pos.x + w2 + 0.15f, sy)); float s = (7 + 3 * o.hover) * px; c3 hc = C(0.6f, 0.85f, 1); tri(U, h, h + P(s, -s * 0.7f), h + P(s, s * 0.7f), hc, 0.6f + 0.4f * o.hover);
            if (o.hover > 0.5f) { char b[48]; snprintf(b, sizeof b, "DRAG THE WATERLINE  %.1f", o.level); text(U, h.x + s + 6 * px, h.y - 3.5f * uiS * 0.67f, uiS * 0.67f, b, hc, 0.85f); } }
        if ((o.flags & F_STIR) && o.hover > 0.5f && o.b < BH - 0.5f) text(U, S(P(o.pos.x, o.pos.y - o.b)).x, S(P(o.pos.x, o.pos.y - o.b)).y - 10 * px, uiS * 0.67f, (o.flags & F_MOVE) ? "CLICK THE WATER TO STIR, DRAG THE BASE TO MOVE" : "CLICK THE WATER TO STIR", C(0.6f, 0.85f, 1), 0.85f, 1);
        if (o.flags & F_SWAP) { v2 c = S(P(o.pos.x, o.pos.y + 0.5f)); char b[48]; snprintf(b, sizeof b, "< %s >", matName[o.liquid]); text(U, c.x, c.y - 3.5f * uiS * 0.67f, uiS * 0.67f, b, lc, 0.95f, 1); }
    }
    void drawCandle(FrameDesc& fd, World& W_, int i, float px) {
        Obj& o = W_.objs[i]; std::vector<LV>& U = fd.ui;
        rectW(U, o, -0.2f, -o.a, 0.2f, 0, C(0.86f, 0.8f, 0.66f), 1); rectW(U, o, 0.08f, -o.a, 0.2f, 0, C(0.7f, 0.64f, 0.5f), 1);
        for (int k = 0; k < 3; k++) rectW(U, o, -0.2f + k * 0.13f, -o.a, -0.12f + k * 0.13f, -o.a + 0.15f + 0.12f * hashf(i * 7 + k), C(0.95f, 0.92f, 0.8f), 1);
        v2 wk0 = S(xf(o, P(0, -o.a))), wk1 = S(xf(o, P(0.03f, -o.a - 0.22f))); float heat = clampf(o.heat / 0.7f, 0, 1);
        line(U, wk0, wk1, 2 * px, o.lit || heat > 0 ? mixc(C(0.15f, 0.1f, 0.05f), C(1, 0.4f, 0.1f), o.lit ? 1 : heat) : C(0.12f, 0.1f, 0.08f), 1);
        if (!o.lit && heat > 0) glowDisc(fd.glow, wk1, (0.3f + 0.3f * heat) * ppu, C(0.5f, 0.18f, 0.03f) * heat);
        if (o.lit) {
            float f = 1 + 0.08f * sinf(time * 13) + 0.05f * sinf(time * 23 + 1); v2 fb = S(xf(o, P(0, -o.a - 0.25f))), ft = S(xf(o, P(0.04f * sinf(time * 7), -o.a - 0.25f - 0.55f * f)));
            glowDisc(fd.glow, (fb + ft) * 0.5f, 1.4f * ppu * f, C(0.55f, 0.28f, 0.07f)); glowDisc(fd.glow, (fb + ft) * 0.5f, 0.45f * ppu, C(0.8f, 0.6f, 0.3f));
            float w2 = 0.13f * ppu; tri(U, ft, fb + P(-w2, 0), fb + P(w2, 0), C(1.0f, 0.75f, 0.3f), 0.95f); disc(U, fb, w2, C(1.0f, 0.75f, 0.3f), 0.95f, 12); disc(U, fb + P(0, -w2 * 0.3f), w2 * 0.5f, C(1, 0.97f, 0.85f), 1, 10);
        }
        if (!o.lit && !sandbox) text(U, S(o.pos).x, S(o.pos).y + 6 * px, uiS * 0.67f, "CANDLE", C(0.95f, 0.75f, 0.4f), 0.7f, 1);
    }

    // ------------------------------------------------------------ hud + menu
    struct Btn { float x0, y0, x1, y1; const char* label; };
    Btn btns[3]; int nBtn = 2; Btn pal[PAL_N];
    void hudButtons(const Input& in) {
        float s = uiS, h = 7 * s + 12 * s / 3; float y = 10 * s / 3; float x = W - 10 * s / 3;
        const char* l[3] = { testing ? "EDITOR" : "MENU", "RESET", custom ? "EDIT" : "EDIT A COPY" }; hoverBtn = -1; nBtn = testing ? 2 : 3;
        for (int i = 0; i < nBtn; i++) { float ww = textW(l[i], s) + 8 * s; btns[i] = { x - ww, y, x, y + h, l[i] }; x -= ww + 3 * s;
            if (in.mx >= btns[i].x0 && in.mx <= btns[i].x1 && in.my >= btns[i].y0 && in.my <= btns[i].y1) hoverBtn = i; }
        if (sandbox) {
            float sm = smallS(), bw = 0; for (int i = 0; i < PAL_N; i++) bw = tmax(bw, textW(PAL[i], sm)); bw += 6 * sm; float bh = 7 * sm + 5 * sm, py = 36 * s;
            for (int i = 0; i < PAL_N; i++) { pal[i] = { 4 * s, py + i * (bh + sm), 4 * s + bw, py + i * (bh + sm) + bh, PAL[i] };
                if (in.mx >= pal[i].x0 && in.mx <= pal[i].x1 && in.my >= pal[i].y0 && in.my <= pal[i].y1) hoverBtn = 100 + i; }
            if (in.lp && hoverBtn >= 100 && drag < 0) { spawn(hoverBtn - 100, toW(in.mx + bw + 3 * ppu, in.my), toW(in.mx, in.my)); hoverBtn = -1; return; }
        }
        if (in.lp && hoverBtn == 2) { editCurrent(); return; }
        if (in.lp && hoverBtn == 0) { if (testing) leaveCustom(); else toMenu(); }
        if (in.lp && hoverBtn == 1) { restart(); if (au) au->noise(500, 0.4f, 0.15f); }
    }
    void drawHud(const Input& in, FrameDesc& fd) {
        std::vector<LV>& U = fd.ui; float s = uiS; char b[160];
        if (mode != MODE_PLAY) return;
        for (int i = 0; i < nBtn; i++) { Btn& B = btns[i]; bool hv = hoverBtn == i; quad(U, B.x0, B.y0, B.x1, B.y1, hv ? C(0.2f, 0.3f, 0.4f) : C(0.05f, 0.06f, 0.08f), 0.85f); line(U, P(B.x0, B.y1), P(B.x1, B.y1), s * 0.67f, C(0.5f, 0.75f, 1), hv ? 1 : 0.4f); text(U, (B.x0 + B.x1) * 0.5f, B.y0 + 6 * s / 3, s, B.label, C(0.85f, 0.93f, 1), 1, 1); }
        float sm = smallS();
        if (sandbox) {
            text(U, 12 * s / 3, 10 * s / 3, s * 2, "SANDBOX", C(0.55f, 0.8f, 1), 1);
            for (int i = 0; i < PAL_N; i++) { Btn& B = pal[i]; bool hv = hoverBtn == 100 + i; quad(U, B.x0, B.y0, B.x1, B.y1, hv ? C(0.2f, 0.3f, 0.4f) : C(0.04f, 0.05f, 0.07f), 0.85f);
                line(U, P(B.x0, B.y0), P(B.x0, B.y1), sm * 0.5f, C(0.5f, 0.75f, 1), hv ? 1 : 0.35f); text(U, B.x0 + 3 * sm, B.y0 + 2.5f * sm, sm, B.label, C(0.85f, 0.93f, 1), hv ? 1 : 0.85f); }
            if (showHelp) {
                float cy = H - 7 * sm - 2 * s;
                text(U, W * 0.5f, cy - 10 * sm, s * 0.67f, "CLICK A PART ON THE LEFT TO PLACE IT.  X DELETES   T SWITCHES A LAMP   C CHANGES COLOR OR LIQUID", C(0.75f, 0.85f, 0.95f), 0.9f, 1);
                text(U, W * 0.5f, cy, s * 0.67f, "LEFT-DRAG MOVE   RIGHT-DRAG / WHEEL / Q E TURN   SHIFT FINE   R CLEAR   H HIDE HELP   ESC MENU", C(0.45f, 0.55f, 0.65f), 0.8f, 1);
            }
            (void)in; return;
        }
        if (custom) snprintf(b, sizeof b, "#"); else snprintf(b, sizeof b, "%02d", cur + 1);
        float nx = 12 * s / 3 + textW(b, s * 2) + 4 * s; text(U, 12 * s / 3, 10 * s / 3, s * 2, b, C(0.55f, 0.8f, 1), 1);
        text(U, nx, 10 * s / 3 + 3.5f * s, s, custom ? cname.c_str() : LEVELS[cur].name, C(0.92f, 0.96f, 1), 1);
        int goals = 0, okc = 0; for (auto& o : w.objs) if (o.kind == K_SENSOR && !(o.flags & F_NOGOAL)) { goals++; if (o.ok) okc++; }
        if (custom) snprintf(b, sizeof b, "%s   EYES OPEN %d/%d", testing ? "TESTING" : "HAND-MADE BENCH", okc, goals);
        else snprintf(b, sizeof b, "%s %s   EYES OPEN %d/%d", CHAPTER_NUM[LEVELS[cur].chapter], CHAPTER_NAME[LEVELS[cur].chapter], okc, goals);
        text(U, nx, 10 * s / 3 + 3.5f * s + 10 * s, s * 0.67f, b, okc == goals ? C(1, 0.9f, 0.5f) : C(0.6f, 0.7f, 0.8f), 0.9f);
        float bw = W * 0.2f, bx = (W - bw) * 0.5f, by = 6 * s / 3, f = clampf(winT / WIN_HOLD, 0, 1);
        if (f > 0 || solved) { quad(U, bx, by, bx + bw, by + s, C(0.05f, 0.06f, 0.08f), 0.8f); quad(U, bx, by, bx + bw * (solved ? 1 : f), by + s, C(1, 0.9f, 0.55f), 0.95f); }
        if (showHelp) {
            float cy = H - 7 * sm - 2 * s;
            text(U, W * 0.5f, cy - 10 * sm, s * 0.67f, custom ? chint.c_str() : LEVELS[cur].hint, C(0.75f, 0.85f, 0.95f), 0.9f, 1);
            text(U, W * 0.5f, cy, s * 0.67f, testing ? "ESC BACK TO THE EDITOR   R RESET   CTRL-DRAG MOVES AN EYE   C ON AN EYE: ASK FOR HALF THE LIGHT IT SEES NOW" : "LEFT-DRAG MOVE   RIGHT-DRAG / WHEEL / Q E TURN   SHIFT FINE   R RESET   H HIDE HELP   ESC MENU", C(0.45f, 0.55f, 0.65f), 0.8f, 1);
        }
        if (solved) {
            bool last = !custom && cur + 1 >= NUM_LEVELS, chEnd = !custom && !last && LEVELS[cur + 1].chapter != LEVELS[cur].chapter;
            float a = clampf(solvedT * 2, 0, 1); quad(U, 0, H * 0.4f, (float)W, H * 0.6f, C(0, 0.01f, 0.02f), 0.55f * a);
            glowDisc(fd.glow, P(W * 0.5f, H * 0.47f), W * 0.25f, C(0.25f, 0.2f, 0.1f) * a);
            if (chEnd) snprintf(b, sizeof b, "%s COMPLETE", CHAPTER_NAME[LEVELS[cur].chapter]); else snprintf(b, sizeof b, "%s", last ? "EVERY EYE IS OPEN" : "LIGHT CAUGHT");
            text(U, W * 0.5f, H * 0.43f, s * 3, b, C(1, 0.93f, 0.7f), a, 1);
            const char* sub = testing ? "IT CAN BE SOLVED. CLICK TO GO BACK TO THE EDITOR" : custom ? "CLICK FOR THE LIST OF BENCHES" : last ? "THANK YOU FOR PLAYING. CLICK FOR THE MENU" : (chEnd ? "CLICK TO OPEN THE NEXT CHAPTER" : "CLICK FOR THE NEXT BENCH");
            text(U, W * 0.5f, H * 0.43f + 30 * s, s, sub, C(0.75f, 0.85f, 1), a * (0.6f + 0.4f * sinf(time * 3)), 1);
        }
        (void)in;
    }
    void drawMenu(const Input& in, FrameDesc& fd) {
        std::vector<LV>& U = fd.ui; float s = uiS; char b[64];
        quad(U, 0, 0, (float)W, (float)H, C(0, 0.005f, 0.015f), 0.35f);
        float ty = H * 0.09f; glowDisc(fd.glow, P(W * 0.5f, ty + 10 * s), W * 0.3f, C(0.08f, 0.12f, 0.18f));
        text(U, W * 0.5f, ty, s * 4, "CAUSTICA", C(0.9f, 0.97f, 1), 1, 1);
        text(U, W * 0.5f, ty + 36 * s, s, "A PUZZLE BENCH OF GLASS, WATER AND LIGHT", C(0.6f, 0.8f, 0.95f), 0.9f, 1);
        // chapter tabs
        const int NT = NUM_CHAPTERS + 2; char tl[NT][40]; float tw[NT], total = 0, gap = 4 * s;
        for (int t = 0; t < NT; t++) { if (t < NUM_CHAPTERS) snprintf(tl[t], 40, "%s  %s", CHAPTER_NUM[t], CHAPTER_NAME[t]); else snprintf(tl[t], 40, "%s", t == NUM_CHAPTERS ? "SANDBOX" : "MY BENCHES"); tw[t] = textW(tl[t], s) + 12 * s; total += tw[t] + (t ? gap : 0); }
        if (total > W * 0.96f) {   // too narrow for every name: only the open chapter keeps its name
            total = 0; for (int t = 0; t < NT; t++) { if (t < NUM_CHAPTERS && t != menuTab) snprintf(tl[t], 40, "%s", CHAPTER_NUM[t]); tw[t] = textW(tl[t], s) + 12 * s; total += tw[t] + (t ? gap : 0); }
        }
        float tx = (W - total) * 0.5f, tyy = H * 0.27f, th = 7 * s + 10 * s; int hoverTab = -1;
        for (int t = 0; t < NT; t++) {
            bool hv = in.mx >= tx && in.mx <= tx + tw[t] && in.my >= tyy && in.my <= tyy + th, sel = menuTab == t; if (hv) hoverTab = t;
            int done = 0, cnt = 0; for (int i = 0; i < NUM_LEVELS; i++) if (LEVELS[i].chapter == t) { cnt++; if (isSolved(i)) done++; }
            quad(U, tx, tyy, tx + tw[t], tyy + th, sel ? C(0.12f, 0.2f, 0.3f) : (hv ? C(0.08f, 0.12f, 0.18f) : C(0.03f, 0.04f, 0.06f)), 0.9f);
            line(U, P(tx, tyy + th), P(tx + tw[t], tyy + th), s * 0.67f, (t < NUM_CHAPTERS && cnt && done == cnt) ? C(1, 0.85f, 0.4f) : C(0.4f, 0.65f, 1), sel ? 1 : 0.35f);
            text(U, tx + tw[t] * 0.5f, tyy + 5 * s, s, tl[t], sel ? C(0.95f, 0.98f, 1) : C(0.6f, 0.7f, 0.8f), 1, 1);
            tx += tw[t] + gap;
        }
        if (in.lp && hoverTab >= 0 && hoverTab != menuTab) { menuTab = hoverTab; if (au) au->click(1400, 0.08f); }
        float sm = smallS(); hoverCard = -1;
        if (menuTab < NUM_CHAPTERS) {
            text(U, W * 0.5f, tyy + th + 6 * s, s * 0.67f, CHAPTER_BLURB[menuTab], C(0.6f, 0.75f, 0.9f), 0.85f, 1);
            int idx[32], n = 0; for (int i = 0; i < NUM_LEVELS && n < 32; i++) if (LEVELS[i].chapter == menuTab) idx[n++] = i;
            int cols = 4; float cw = W * 0.19f, ch = 22 * s, gx = 4 * s, gy = 4 * s, x0 = (W - (cols * cw + (cols - 1) * gx)) * 0.5f, y0 = H * 0.42f;
            for (int k = 0; k < n; k++) {
                int i = idx[k]; float x = x0 + (k % cols) * (cw + gx), y = y0 + (k / cols) * (ch + gy); bool lock = !isOpen(i), hv = !lock && in.mx >= x && in.mx <= x + cw && in.my >= y && in.my <= y + ch, done = isSolved(i);
                if (hv) hoverCard = i;
                quad(U, x, y, x + cw, y + ch, hv ? C(0.12f, 0.2f, 0.3f) : C(0.03f, 0.04f, 0.06f), lock ? 0.6f : 0.85f);
                line(U, P(x, y + ch), P(x + cw, y + ch), s * 0.67f, done ? C(1, 0.85f, 0.4f) : C(0.4f, 0.65f, 1), lock ? 0.2f : (hv ? 1 : 0.6f));
                snprintf(b, sizeof b, "%02d", i + 1); text(U, x + 4 * s, y + (ch - 14 * s) * 0.5f, s * 2, b, lock ? C(0.25f, 0.3f, 0.35f) : C(0.55f, 0.8f, 1), 1);
                text(U, x + 4 * s + textW("00", s * 2) + 4 * s, y + (ch - 7 * s) * 0.5f, s, lock ? "LOCKED" : LEVELS[i].name, lock ? C(0.3f, 0.33f, 0.38f) : C(0.92f, 0.96f, 1), 1);
                if (done) disc(U, P(x + cw - 6 * s, y + ch * 0.5f), 2 * s, C(1, 0.85f, 0.4f), 1, 12);
            }
            if (in.lp && hoverCard >= 0) { load(hoverCard); if (au) au->bell(659.3f, 0.12f); }
        } else if (menuTab > NUM_CHAPTERS) mineTab(in, fd, tyy + th);
        else {
            text(U, W * 0.5f, tyy + th + 6 * s, s * 0.67f, "AN EMPTY BENCH AND EVERY PART IN THE GAME. NO EYES TO PLEASE.", C(0.6f, 0.75f, 0.9f), 0.85f, 1);
            float cw = W * 0.3f, ch = 30 * s, x = (W - cw) * 0.5f, y = H * 0.45f; bool hv = in.mx >= x && in.mx <= x + cw && in.my >= y && in.my <= y + ch;
            quad(U, x, y, x + cw, y + ch, hv ? C(0.12f, 0.2f, 0.3f) : C(0.03f, 0.04f, 0.06f), 0.9f); line(U, P(x, y + ch), P(x + cw, y + ch), s * 0.67f, C(0.4f, 0.65f, 1), hv ? 1 : 0.6f);
            text(U, x + cw * 0.5f, y + (ch - 14 * s) * 0.5f, s * 2, "OPEN THE SANDBOX", hv ? C(1, 1, 1) : C(0.85f, 0.93f, 1), 1, 1);
            if (in.lp && hv) { loadSandbox(); if (au) au->bell(659.3f, 0.12f); }
        }
        int done = 0; for (int i = 0; i < NUM_LEVELS; i++) if (isSolved(i)) done++;
        snprintf(b, sizeof b, "%d OF %d BENCHES SOLVED", done, NUM_LEVELS); text(U, W * 0.5f, H - 9 * sm - 2 * s - 12 * sm, s * 0.67f, b, C(0.7f, 0.75f, 0.6f), 0.8f, 1);
        text(U, W * 0.5f, H - 9 * sm - 2 * s, s * 0.67f, "F11 FULLSCREEN    ESC QUIT    EVERY RAY YOU SEE IS TRACED THROUGH THE GLASS", C(0.45f, 0.55f, 0.65f), 0.85f, 1);
    }
};
