// game.h - play state: picking and dragging glass, rotating, stirring, pouring; ripples, melting ice, candles, gates;
// the eyes (sensors) and the win check; then drawing the bench, the glass and the HUD over the traced light.
#pragma once
#include "world.h"
#include "levels.h"
#include "font.h"
#include "audio.h"

struct Input { float mx = 0, my = 0, wheel = 0; bool lmb = false, rmb = false, lp = false, rp = false, shift = false; bool key[256] = {}, kp[256] = {}; };
enum { MODE_MENU, MODE_PLAY };
struct Drip { v2 p, v; int tank; };

static const c3 needPure[7] = { {1,1,1}, {1,0,0}, {0,1,0}, {0,0,1}, {1,1,0}, {1,0,1}, {0,1,1} };
static bool colorOk(c3 m, int need) {
    if (!need) return true; c3 t = needPure[need]; float d = m.r * t.r + m.g * t.g + m.b * t.b, lm = sqrtf(m.r * m.r + m.g * m.g + m.b * m.b), lt = sqrtf(t.r * t.r + t.g * t.g + t.b * t.b);
    return d / (lm * lt + 1e-6f) >= 0.88f;
}
static const float SHIMMER_THR = 0.55f, LIGHT_GAIN = 0.5f, WIN_HOLD = 1.2f;

struct Game {
    World w, title; int mode = MODE_MENU, cur = 0, unlocked = 1; u32 solvedMask = 0;
    float time = 0, winT = 0, solvedT = 0, fade = 0; bool solved = false, quit = false, showHelp = true;
    int hover = -1, drag = -1, dragMode = 0, hoverBtn = -1, hoverCard = -1; v2 dragOff = { 0, 0 }; float rotA0 = 0, rotM0 = 0, stirT = 0, rotAcc = 0;
    float ox = 0, oy = 0, ppu = 1, uiS = 2; int W = 1, H = 1;
    std::vector<c3> pv; std::vector<Drip> drips; Audio* au = nullptr; char savePath[512] = "caustica.sav";

    void init(Audio* a) { au = a; B_title(title); loadSave(); }
    void loadSave() { FILE* f = fopen(savePath, "rb"); if (!f) return; int u = 1; unsigned m = 0; if (fscanf(f, "%d %u", &u, &m) == 2) { unlocked = tmax(1, tmin(u, NUM_LEVELS)); solvedMask = m; } fclose(f); }
    void save() { FILE* f = fopen(savePath, "wb"); if (!f) return; fprintf(f, "%d %u\n", unlocked, solvedMask); fclose(f); }
    void load(int i) {
        cur = i; w = World(); LEVELS[i].build(w); mode = MODE_PLAY; solved = false; winT = solvedT = 0; hover = drag = -1; drips.clear(); fade = 0;
        w.build(); pv.assign(w.probes.size(), C(0, 0, 0));
    }
    void layout(int ww, int hh) {
        W = ww; H = hh; ppu = tmin(W / BW, H / BH); ox = (W - BW * ppu) * 0.5f; oy = (H - BH * ppu) * 0.5f; uiS = tmax(2.0f, floorf(H / 360.0f));
    }
    v2 S(v2 p) const { return P(ox + p.x * ppu, oy + p.y * ppu); }
    v2 toW(float x, float y) const { return P((x - ox) / ppu, (y - oy) / ppu); }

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
            if (o.kind == K_SHUTTER && o.link >= 0 && W_.objs[o.link].latched && o.open < 1) {
                if (o.open == 0 && sounds && au) { au->noise(300, 1.2f, 0.3f); au->bell(147, 0.2f); }
                o.open = tmin(1.0f, o.open + dt * 0.8f);
            }
        }
        for (size_t i = 0; i < drips.size();) {
            Drip& d = drips[i]; d.v.y += 22 * dt; d.p += d.v * dt; bool kill = d.p.y > BH;
            if (d.tank >= 0) { Obj& t = W_.objs[d.tank]; float sy = t.pos.y - t.level; if (d.p.y >= sy) { kill = true; stir(t, d.p.x, 0.5f); if (sounds && au && rnd() < 0.6f) au->plip(rnd(900, 1500), 0.08f, (d.p.x / BW) * 2 - 1); } }
            if (kill) { drips[i] = drips.back(); drips.pop_back(); } else i++;
        }
    }
    void evaluate(World& W_, float dt, bool sounds) {
        int goals = 0, okc = 0, si = 0;
        for (auto& o : W_.objs) {
            if (o.probe < 0 || o.probe >= (int)pv.size()) { if (o.kind == K_SENSOR) { o.ok = false; o.lux = 0; } continue; }
            c3 m = pv[o.probe]; float lux = (m.r + m.g + m.b) / 3;
            if (o.kind != K_SENSOR) { o.lux = lux; continue; }
            o.flick = damp(o.flick, fabsf(lux - o.prevLux) / tmax(dt, 1e-3f) / (lux + 0.15f), 2.5f, dt); o.prevLux = lux; o.meas = m; o.lux = lux;
            bool ok; if (o.flags & F_DARK) ok = lux < o.thr; else { ok = lux >= o.thr && colorOk(m, o.need); if (o.flags & F_SHIMMER) ok = ok && o.flick >= SHIMMER_THR; }
            if (ok && !o.ok && sounds && au) { static const float notes[] = { 523.3f, 659.3f, 784.0f, 987.8f, 1174.7f }; au->bell(notes[si % 5], 0.16f, (o.pos.x / BW) * 2 - 1); o.pulse = 1; }
            o.ok = ok; o.okT = ok ? o.okT + dt : 0; if (o.okT > 0.4f) o.latched = true;
            if (!(o.flags & F_NOGOAL)) { goals++; if (ok) okc++; } si++;
        }
        if (mode == MODE_PLAY && &W_ == &w) {
            if (goals && okc == goals) winT += dt; else winT = tmax(0.0f, winT - dt * 2);
            if (!solved && winT >= WIN_HOLD) {
                solved = true; solvedT = 0; solvedMask |= 1u << cur; unlocked = tmax(unlocked, tmin(NUM_LEVELS, cur + 2)); save();
                if (sounds && au) { const float a[] = { 523.3f, 659.3f, 784.0f, 1046.5f, 1318.5f }; for (int k = 0; k < 5; k++) au->bell(a[k], 0.14f, -0.6f + k * 0.3f); }
            }
        }
    }
    // one simulation tick without drawing (the self-test drives this)
    void tick(float dt) { time += dt; simWorld(w, dt, false); w.build(); View v = { 0, 0, 1, 0, false }; w.traceAll(v, nullptr, pv); evaluate(w, dt, false); }

    // ------------------------------------------------------------ interaction
    int pick(v2 m) {
        int best = -1; float bd = 1e9f;
        for (int i = 0; i < (int)w.objs.size(); i++) {
            const Obj& o = w.objs[i]; if (!(o.flags & (F_MOVE | F_ROT | F_LEVEL | F_STIR | F_SWAP | F_TOGGLE))) continue;
            v2 lp = rotv(m - o.pos, -o.ang); bool in = false; float d = len(m - o.pos);
            switch (o.kind) {
            case K_LENS: in = fabsf(lp.x) < (o.c > 0 ? o.b * 0.5f : o.b + 0.1f) + 0.35f && fabsf(lp.y) < o.a * 0.5f + 0.2f; break;
            case K_PRISM: in = len(lp) < o.a * 0.62f; break;
            case K_RECT: in = fabsf(lp.x) < o.a * 0.5f + 0.3f && fabsf(lp.y) < o.b * 0.5f + 0.3f; break;
            case K_BALL: in = len(lp) < o.a + 0.25f; break;
            case K_LAMP: in = lp.x > -1.1f && lp.x < 0.4f && fabsf(lp.y) < o.a * 0.5f + 0.35f; break;
            case K_TANK: in = fabsf(m.x - o.pos.x) < o.a * 0.5f + 0.2f && m.y < o.pos.y + 0.2f && m.y > o.pos.y - o.b; d = 50; break;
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
        if (in.lp) for (auto& o : w.objs) if (o.kind == K_TANK && (o.flags & F_SWAP)) { if (fabsf(m.x - o.pos.x) < 1.6f && m.y > o.pos.y + 0.1f && m.y < o.pos.y + 0.9f) { o.liquid = o.liquid == MT_WATER ? MT_OIL : (o.liquid == MT_OIL ? MT_SYRUP : MT_WATER); o.mat = o.liquid; if (au) au->noise(700, 0.5f, 0.25f); } }
    }

    // ------------------------------------------------------------ frame
    void frame(const Input& in, float dt, FrameDesc& fd) {
        time += dt; fade = tmin(1.0f, fade + dt * 2.5f); fd.clear(); layout(W, H);
        fd.time = time; fd.ox = ox; fd.oy = oy; fd.ppu = ppu; fd.boardW = BW; fd.exposure = 1.7f; fd.fade = 0.25f + 0.75f * smooth(0, 1, fade); fd.vignette = 0.9f; fd.tint = C(0.03f, 0.036f, 0.048f); fd.grid = 0.5f;
        View v = { ox, oy, ppu, LIGHT_GAIN, true };
        if (mode == MODE_MENU) {
            if (in.kp[VK_ESCAPE]) quit = true;
            simWorld(title, dt, false); title.build(); std::vector<c3> tp; title.traceAll(v, &fd.rays, tp);
            fd.exposure = 1.35f; drawWorld(title, fd, false); drawMenu(in, fd); return;
        }
        if (in.kp[VK_ESCAPE]) { mode = MODE_MENU; fade = 0; if (au) au->click(800, 0.08f); return; }
        if (in.kp['R']) { load(cur); if (au) au->noise(500, 0.4f, 0.15f); return; }
        if (in.kp['H']) showHelp = !showHelp;
        if (in.kp['N'] && cur + 1 < unlocked) { load(cur + 1); return; }
        if (in.kp['P'] && cur > 0) { load(cur - 1); return; }
        hudButtons(in);
        if (solved) { solvedT += dt; if (solvedT > 0.6f && ((in.lp && hoverBtn < 0) || in.kp[VK_RETURN] || in.kp[VK_SPACE])) { if (cur + 1 < NUM_LEVELS) load(cur + 1); else { mode = MODE_MENU; fade = 0; } return; } }
        interact(in, dt);
        simWorld(w, dt, true);
        w.build(); w.traceAll(v, &fd.rays, pv);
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
        default: fill = C(0.075f, 0.08f, 0.1f); fa = 1; edge = C(0.2f, 0.22f, 0.27f); ea = 1; break;
        }
    }
    void drawWorld(World& W_, FrameDesc& fd, bool play) {
        std::vector<LV>& U = fd.ui; std::vector<LV>& G = fd.glow; std::vector<std::vector<SV>> sh; float px = tmax(1.0f, ppu / 40.0f);
        // rails for the hovered/dragged thing
        int sel = drag >= 0 ? drag : hover;
        if (play && sel >= 0 && (W_.objs[sel].flags & F_MOVE)) { const Obj& o = W_.objs[sel]; c3 rc = C(0.6f, 0.8f, 1.0f);
            if (o.bmin.x == o.bmax.x || o.bmin.y == o.bmax.y) { line(U, S(o.bmin), S(o.bmax), 2 * px, rc, 0.25f); disc(U, S(o.bmin), 3 * px, rc, 0.4f, 10); disc(U, S(o.bmax), 3 * px, rc, 0.4f, 10); }
            else { v2 a = o.bmin, b = P(o.bmax.x, o.bmin.y), c = o.bmax, d = P(o.bmin.x, o.bmax.y); dashed(U, a, b, px, rc, 0.18f); dashed(U, b, c, px, rc, 0.18f); dashed(U, c, d, px, rc, 0.18f); dashed(U, d, a, px, rc, 0.18f); } }
        // gate links
        for (auto& o : W_.objs) if (o.kind == K_SHUTTER && o.link >= 0) dashed(U, W_.objs[o.link].pos, o.pos, px, C(0.9f, 0.7f, 0.2f), o.open > 0 ? 0.1f : 0.22f, 0.3f);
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
                default: {
                    if (!W_.shape(i, sh)) break; c3 fc, ec; float fa, ea; matStyle(o.mat, fc, fa, ec, ea);
                    if (o.kind == K_RECT && o.mat == MT_FILTER) { c3 s = specRGB((o.lo + o.hi) * 0.5f); float mx = tmax(s.r, tmax(s.g, s.b)); fc = s * (1.0f / mx); ec = mixc(fc, C(1, 1, 1), 0.4f); fa = 0.45f; ea = 0.9f; }
                    if (o.kind == K_SHUTTER) { fc = C(0.09f, 0.08f, 0.06f); ec = C(0.55f, 0.42f, 0.12f); }
                    for (auto& c : sh) {
                        if (o.kind == K_ARC || o.kind == K_FIBER) bandFill(U, c, fc, fa); else polyFill(U, c, fc, fa);
                        float e = ea * (0.75f + 0.25f * o.hover); polyLine(U, c, (o.mat == MT_WALL ? 1.5f : 1.6f + o.hover) * px, mixc(ec, C(1, 1, 1), o.hover * 0.5f), e);
                    }
                    if (o.kind == K_SHUTTER) { float w2 = o.a * 0.5f, h2 = o.b * 0.5f, dx = o.open * (o.a + 0.1f); for (float s = -w2 + 0.15f; s < w2; s += 0.5f) rectW(U, o, s + dx, -h2, s + dx + 0.22f, h2, C(0.7f, 0.52f, 0.1f), 0.55f); }
                    if (o.kind == K_RECT && o.mat == MT_MIRROR) { float w2 = o.a * 0.5f; line(U, S(xf(o, P(-w2, -o.b * 0.5f))), S(xf(o, P(w2, -o.b * 0.5f))), 1.2f * px, C(1, 1, 1), 0.9f); line(U, S(xf(o, P(-w2, o.b * 0.5f))), S(xf(o, P(w2, o.b * 0.5f))), 1.2f * px, C(1, 1, 1), 0.9f); }
                    if (o.kind == K_RECT && o.mat == MT_WALL) { float w2 = o.a * 0.5f, h2 = o.b * 0.5f; line(U, S(xf(o, P(-w2, -h2 + 0.04f))), S(xf(o, P(w2, -h2 + 0.04f))), px, C(0.3f, 0.33f, 0.4f), 0.8f); }
                    if (o.kind == K_ICE) { float f = sqrtf(1 - o.melt); for (int k = 0; k < 4; k++) { u32 hh = (u32)(i * 97 + k * 13); v2 a = P((hashf(hh) - 0.5f) * o.a * f * 0.8f, -o.b * f * hashf(hh + 1)), b = a + dirOf(hashf(hh + 2) * 6.28f) * (0.3f + 0.4f * hashf(hh + 3)) * f; line(U, S(xf(o, a)), S(xf(o, b)), px, C(1, 1, 1), 0.35f); }
                        if (o.lux >= o.thr && o.melt < 1) glowDisc(G, S(xf(o, P(0, -o.b * f * 0.5f))), o.a * f * ppu * 0.6f, C(0.15f, 0.12f, 0.05f) * (0.7f + 0.3f * sinf(time * 9))); }
                    if (play && (o.flags & (F_MOVE | F_ROT)) && o.hover > 0.01f) {
                        v2 c = S(o.pos); disc(U, c, 3 * px, C(1, 1, 1), 0.7f * o.hover, 12);
                        if (o.flags & F_ROT) { float r = (o.kind == K_LENS ? o.a * 0.5f : (o.kind == K_PRISM ? o.a * 0.6f : tmax(o.a, o.b) * 0.5f)) * ppu + 10 * px; ring(U, c, r, 1.5f * px, C(0.7f, 0.85f, 1.0f), 0.35f * o.hover, o.ang - 0.5f, o.ang + 0.5f, 30); ring(U, c, r, 1.5f * px, C(0.7f, 0.85f, 1.0f), 0.35f * o.hover, o.ang + PI - 0.5f, o.ang + PI + 0.5f, 30); }
                    }
                    if (play && o.kind != K_RECT && o.mat != MT_WALL && (o.flags & (F_MOVE | F_ROT)) && o.hover > 0.5f && drag < 0) {
                        const char* nm = o.kind == K_LENS ? (o.c > 0 ? "LENS" : "SPREADING LENS") : (o.kind == K_PRISM ? "FLINT PRISM" : matName[o.mat]); text(U, S(o.pos).x, S(o.pos).y + (o.kind == K_LENS ? o.a * 0.5f : 1.3f) * ppu + 6 * px, uiS * 0.67f, nm, C(0.8f, 0.9f, 1), 0.8f, 1);
                    }
                    if (play && o.kind == K_RECT && o.mat != MT_WALL && o.hover > 0.5f && drag < 0) { const char* nm = o.mat == MT_FILTER ? (o.lo >= 590 ? "RED FILTER" : (o.lo >= 505 ? "YELLOW FILTER" : (o.lo >= 480 ? "GREEN FILTER" : "BLUE FILTER"))) : matName[o.mat]; text(U, S(o.pos).x, S(o.pos).y + (tmax(o.a, o.b) * 0.5f + 0.4f) * ppu, uiS * 0.67f, nm, C(0.8f, 0.9f, 1), 0.8f, 1); }
                } break;
                }
            }
        for (auto& d : drips) { v2 p = S(d.p); disc(U, p, 2.2f * px, C(0.75f, 0.9f, 1.0f), 0.8f, 8); }
    }
    void drawLamp(FrameDesc& fd, Obj& o, float px) {
        std::vector<LV>& U = fd.ui; float hw = (o.lampType == L_LASER ? 0.22f : o.a * 0.5f + 0.15f), dep = o.lampType == L_LASER ? 1.1f : 0.7f; c3 body = C(0.16f, 0.17f, 0.2f);
        rectW(U, o, -dep, -hw, 0, hw, body, 1); rectW(U, o, -dep, -hw, -dep + 0.12f, hw, C(0.26f, 0.27f, 0.32f), 1);
        c3 ap = o.lam > 0 ? specRGB(o.lam) * 0.6f : C(1.0f, 0.95f, 0.8f); float mx = tmax(ap.r, tmax(ap.g, ap.b)); ap = ap * (1.0f / mx);
        line(U, S(xf(o, P(-0.02f, -hw + 0.05f))), S(xf(o, P(-0.02f, hw - 0.05f))), 3 * px, o.on ? ap : C(0.2f, 0.2f, 0.2f), 1);
        if (o.on) glowDisc(fd.glow, S(xf(o, P(-0.05f, 0))), (hw + 0.4f) * ppu, ap * 0.25f);
        for (float s = -hw + 0.15f; s < hw - 0.1f; s += 0.3f) line(U, S(xf(o, P(-dep + 0.2f, s))), S(xf(o, P(-0.15f, s))), px, C(0.08f, 0.08f, 0.1f), 0.9f);
        if (o.flags & (F_MOVE | F_ROT)) { line(U, S(xf(o, P(-dep, -hw))), S(xf(o, P(0, -hw))), (1 + o.hover) * px, C(0.7f, 0.85f, 1), 0.5f + 0.5f * o.hover); line(U, S(xf(o, P(-dep, hw))), S(xf(o, P(0, hw))), (1 + o.hover) * px, C(0.7f, 0.85f, 1), 0.5f + 0.5f * o.hover); }
    }
    void drawSensor(FrameDesc& fd, Obj& o, float px) {
        std::vector<LV>& U = fd.ui; v2 c = S(o.pos); float r = o.pr * ppu * 1.15f; c3 nc = needCol[o.need]; bool dark = (o.flags & F_DARK) != 0, key = (o.flags & F_NOGOAL) != 0;
        if (o.flags & F_SHIMMER) nc = C(1.0f, 0.55f, 0.25f);
        float frac = dark ? 0 : clampf(o.lux / o.thr, 0, 1); if (o.flags & F_SHIMMER) frac = tmin(frac, clampf(o.flick / SHIMMER_THR, 0, 1));
        if (key) { v2 q[4] = { c + P(0, -r * 1.3f), c + P(r * 1.3f, 0), c + P(0, r * 1.3f), c + P(-r * 1.3f, 0) }; for (int k = 0; k < 4; k++) line(U, q[k], q[(k + 1) % 4], 3 * px, o.latched ? C(1, 0.8f, 0.3f) : C(0.6f, 0.5f, 0.3f), 0.9f); }
        disc(U, c, r, C(0.02f, 0.025f, 0.035f), 0.55f, 32);
        ring(U, c, r, 3 * px, C(0.05f, 0.06f, 0.08f), 0.9f);
        ring(U, c, r, 2 * px, nc * 0.55f, 0.9f);
        if (frac > 0 && !o.ok) ring(U, c, r, 2.5f * px, nc, 0.95f, -PI / 2, -PI / 2 + 2 * PI * frac, 48);
        if (o.ok && !dark) { float p = 0.7f + 0.3f * sinf(time * 5 + o.pos.x); glowDisc(fd.glow, c, r * (2.4f + o.pulse * 2), nc * (0.35f * p + o.pulse * 0.5f)); ring(U, c, r, 2.5f * px, mixc(nc, C(1, 1, 1), 0.4f), 1); }
        // the eye itself
        float open = o.ok ? 1.0f : 0.25f + 0.5f * frac; if (dark) open = o.ok ? 0.15f : 1.0f;
        if (o.flags & F_SHIMMER) {
            float wig = o.ok ? sinf(time * 14) * 0.25f : sinf(time * 1.5f) * 0.05f; v2 d = dirOf(wig), n = perp(d); c3 fcol = o.ok ? C(1.0f, 0.62f, 0.3f) : C(0.55f, 0.38f, 0.25f);
            for (int k = 0; k < 16; k++) { float a0 = 2 * PI * k / 16, a1 = 2 * PI * (k + 1) / 16; tri(U, c, c + d * (cosf(a0) * r * 0.55f) + n * (sinf(a0) * r * 0.3f), c + d * (cosf(a1) * r * 0.55f) + n * (sinf(a1) * r * 0.3f), fcol, 0.95f); }
            v2 tb = c - d * (r * 0.5f); tri(U, tb, tb - d * (r * 0.4f) + n * (r * 0.3f), tb - d * (r * 0.4f) - n * (r * 0.3f), fcol, 0.95f); disc(U, c + d * (r * 0.3f) - n * (r * 0.08f), 1.5f * px, C(0, 0, 0), 1, 6);
        } else {
            for (int k = 0; k < 20; k++) { float a0 = PI * k / 20, a1 = PI * (k + 1) / 20; float y0 = sinf(a0) * r * 0.45f * open, y1 = sinf(a1) * r * 0.45f * open;
                v2 p0 = c + P(-cosf(a0) * r * 0.75f, 0), p1 = c + P(-cosf(a1) * r * 0.75f, 0); tri(U, p0 + P(0, -y0), p1 + P(0, -y1), p1 + P(0, y1), C(0.85f, 0.88f, 0.92f), 0.9f); tri(U, p0 + P(0, -y0), p1 + P(0, y1), p0 + P(0, y0), C(0.85f, 0.88f, 0.92f), 0.9f); }
            if (open > 0.2f) disc(U, c, r * 0.3f * tmin(1.0f, open * 1.2f), o.ok ? nc : nc * 0.5f, 1, 16);
            if (open > 0.2f) disc(U, c, r * 0.12f * tmin(1.0f, open * 1.2f), C(0, 0, 0), 1, 10);
            if (dark) line(U, c + P(-r * 0.8f, r * 0.8f), c + P(r * 0.8f, -r * 0.8f), 2.5f * px, o.ok ? C(0.5f, 0.55f, 0.7f) : C(1, 0.25f, 0.2f), 0.95f);
        }
        const char* lab = dark ? "DARK" : (o.flags & F_SHIMMER ? "SHIMMER" : (o.need ? needName[o.need] : (key ? "KEY" : nullptr)));
        if (lab) { float sm = tmax(2.0f, floorf(uiS * 0.67f + 0.5f)); text(U, c.x, o.pos.y > 15 ? c.y - r - 5 * px - 7 * sm : c.y + r + 5 * px, uiS * 0.67f, lab, mixc(nc, C(1, 1, 1), 0.3f), 0.85f, 1); }
    }
    void drawTank(FrameDesc& fd, World& W_, int i, float px) {
        Obj& o = W_.objs[i]; std::vector<LV>& U = fd.ui; float w2 = o.a * 0.5f; v2 bl = P(o.pos.x - w2, o.pos.y), br = P(o.pos.x + w2, o.pos.y);
        c3 lc = o.liquid == MT_OIL ? C(0.95f, 0.62f, 0.15f) : (o.liquid == MT_SYRUP ? C(0.85f, 0.45f, 1.0f) : C(0.25f, 0.55f, 0.95f)); float la = o.liquid == MT_WATER ? 0.2f : 0.28f;
        if (o.level > 0.02f) {
            for (int k = 0; k + 1 < WAVE_N; k++) { float x0 = o.pos.x - w2 + o.a * k / (WAVE_N - 1), x1 = o.pos.x - w2 + o.a * (k + 1) / (WAVE_N - 1); float y0 = o.pos.y - tmax(0.02f, o.level + o.wh[k]), y1 = o.pos.y - tmax(0.02f, o.level + o.wh[k + 1]);
                v2 a = S(P(x0, y0)), b = S(P(x1, y1)), c = S(P(x1, o.pos.y)), d = S(P(x0, o.pos.y)); tri(U, a, b, c, lc, la); tri(U, a, c, d, lc, la); line(U, a, b, 1.6f * px, mixc(lc, C(1, 1, 1), 0.6f), 0.75f); }
        }
        if (o.b < BH - 0.5f) { c3 gc = C(0.7f, 0.85f, 0.95f); float gl = 0.55f; line(U, S(bl), S(br), 2 * px, gc, gl); line(U, S(bl), S(bl + P(0, -o.b)), 2 * px, gc, gl); line(U, S(br), S(br + P(0, -o.b)), 2 * px, gc, gl);
            for (float y = 1; y < o.b; y += 1) { line(U, S(bl + P(0, -y)), S(bl + P(0.25f, -y)), px, gc, 0.35f); } }
        if (o.flags & F_LEVEL) { float sy = o.pos.y - o.level; v2 h = S(P(o.pos.x + w2 + 0.15f, sy)); float s = (7 + 3 * o.hover) * px; c3 hc = C(0.6f, 0.85f, 1); tri(U, h, h + P(s, -s * 0.7f), h + P(s, s * 0.7f), hc, 0.6f + 0.4f * o.hover);
            if (o.hover > 0.5f) { char b[48]; snprintf(b, sizeof b, "DRAG THE WATERLINE  %.1f", o.level); text(U, h.x + s + 6 * px, h.y - 3.5f * uiS * 0.67f, uiS * 0.67f, b, hc, 0.85f); } }
        if ((o.flags & F_STIR) && o.hover > 0.5f && o.b < BH - 0.5f) text(U, S(P(o.pos.x, o.pos.y - o.b)).x, S(P(o.pos.x, o.pos.y - o.b)).y - 10 * px, uiS * 0.67f, "CLICK THE WATER TO STIR", C(0.6f, 0.85f, 1), 0.85f, 1);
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
        if (!o.lit) text(U, S(o.pos).x, S(o.pos).y + 6 * px, uiS * 0.67f, "CANDLE", C(0.95f, 0.75f, 0.4f), 0.7f, 1);
    }

    // ------------------------------------------------------------ hud + menu
    struct Btn { float x0, y0, x1, y1; const char* label; };
    Btn btns[2];
    void hudButtons(const Input& in) {
        float s = uiS, h = 7 * s + 12 * s / 3, wd = textW("RESET", s) + 8 * s; float y = 10 * s / 3; float x = W - 10 * s / 3;
        const char* l[2] = { "MENU", "RESET" }; hoverBtn = -1;
        for (int i = 0; i < 2; i++) { float ww = textW(l[i], s) + 8 * s; btns[i] = { x - ww, y, x, y + h, l[i] }; x -= ww + 3 * s; (void)wd;
            if (in.mx >= btns[i].x0 && in.mx <= btns[i].x1 && in.my >= btns[i].y0 && in.my <= btns[i].y1) hoverBtn = i; }
        if (in.lp && hoverBtn == 0) { mode = MODE_MENU; fade = 0; if (au) au->click(800, 0.08f); }
        if (in.lp && hoverBtn == 1) { load(cur); if (au) au->noise(500, 0.4f, 0.15f); }
    }
    void drawHud(const Input& in, FrameDesc& fd) {
        std::vector<LV>& U = fd.ui; float s = uiS; char b[160];
        if (mode != MODE_PLAY) return;
        for (int i = 0; i < 2; i++) { Btn& B = btns[i]; bool hv = hoverBtn == i; quad(U, B.x0, B.y0, B.x1, B.y1, hv ? C(0.2f, 0.3f, 0.4f) : C(0.05f, 0.06f, 0.08f), 0.85f); line(U, P(B.x0, B.y1), P(B.x1, B.y1), s * 0.67f, C(0.5f, 0.75f, 1), hv ? 1 : 0.4f); text(U, (B.x0 + B.x1) * 0.5f, B.y0 + 6 * s / 3, s, B.label, C(0.85f, 0.93f, 1), 1, 1); }
        snprintf(b, sizeof b, "%02d", cur + 1); text(U, 12 * s / 3, 10 * s / 3, s * 2, b, C(0.55f, 0.8f, 1), 1);
        text(U, 12 * s / 3 + textW(b, s * 2) + 4 * s, 10 * s / 3 + 3.5f * s, s, LEVELS[cur].name, C(0.92f, 0.96f, 1), 1);
        int goals = 0, okc = 0; for (auto& o : w.objs) if (o.kind == K_SENSOR && !(o.flags & F_NOGOAL)) { goals++; if (o.ok) okc++; }
        snprintf(b, sizeof b, "EYES OPEN %d/%d", okc, goals); text(U, 12 * s / 3 + textW("00", s * 2) + 4 * s, 10 * s / 3 + 3.5f * s + 10 * s, s * 0.67f, b, okc == goals ? C(1, 0.9f, 0.5f) : C(0.6f, 0.7f, 0.8f), 0.9f);
        float bw = W * 0.2f, bx = (W - bw) * 0.5f, by = 6 * s / 3, f = clampf(winT / WIN_HOLD, 0, 1);
        if (f > 0 || solved) { quad(U, bx, by, bx + bw, by + s, C(0.05f, 0.06f, 0.08f), 0.8f); quad(U, bx, by, bx + bw * (solved ? 1 : f), by + s, C(1, 0.9f, 0.55f), 0.95f); }
        if (showHelp) {
            float sm = tmax(2.0f, floorf(s * 0.67f + 0.5f)), cy = H - 7 * sm - 2 * s;
            text(U, W * 0.5f, cy - 10 * sm, s * 0.67f, LEVELS[cur].hint, C(0.75f, 0.85f, 0.95f), 0.9f, 1);
            text(U, W * 0.5f, cy, s * 0.67f, "LEFT-DRAG MOVE   RIGHT-DRAG / WHEEL / Q E TURN   SHIFT FINE   R RESET   H HIDE HELP   ESC MENU", C(0.45f, 0.55f, 0.65f), 0.8f, 1);
        }
        if (solved) {
            float a = clampf(solvedT * 2, 0, 1); quad(U, 0, H * 0.4f, (float)W, H * 0.6f, C(0, 0.01f, 0.02f), 0.55f * a);
            glowDisc(fd.glow, P(W * 0.5f, H * 0.47f), W * 0.25f, C(0.25f, 0.2f, 0.1f) * a);
            text(U, W * 0.5f, H * 0.43f, s * 3, cur + 1 < NUM_LEVELS ? "LIGHT CAUGHT" : "EVERY EYE IS OPEN", C(1, 0.93f, 0.7f), a, 1);
            text(U, W * 0.5f, H * 0.43f + 30 * s, s, cur + 1 < NUM_LEVELS ? "CLICK FOR THE NEXT BENCH" : "THANK YOU FOR PLAYING. CLICK FOR THE MENU", C(0.75f, 0.85f, 1), a * (0.6f + 0.4f * sinf(time * 3)), 1);
        }
        (void)in;
    }
    void drawMenu(const Input& in, FrameDesc& fd) {
        std::vector<LV>& U = fd.ui; float s = uiS;
        quad(U, 0, 0, (float)W, (float)H, C(0, 0.005f, 0.015f), 0.35f);
        float ty = H * 0.13f; glowDisc(fd.glow, P(W * 0.5f, ty + 10 * s), W * 0.3f, C(0.08f, 0.12f, 0.18f));
        text(U, W * 0.5f, ty, s * 4, "CAUSTICA", C(0.9f, 0.97f, 1), 1, 1);
        text(U, W * 0.5f, ty + 36 * s, s, "A PUZZLE BENCH OF GLASS, WATER AND LIGHT", C(0.6f, 0.8f, 0.95f), 0.9f, 1);
        int cols = 4; float cw = W * 0.19f, ch = 22 * s, gx = 4 * s, gy = 4 * s, x0 = (W - (cols * cw + (cols - 1) * gx)) * 0.5f, y0 = H * 0.38f; hoverCard = -1;
        for (int i = 0; i < NUM_LEVELS; i++) {
            float x = x0 + (i % cols) * (cw + gx), y = y0 + (i / cols) * (ch + gy); bool lock = i >= unlocked, hv = !lock && in.mx >= x && in.mx <= x + cw && in.my >= y && in.my <= y + ch, done = (solvedMask >> i) & 1;
            if (hv) hoverCard = i;
            quad(U, x, y, x + cw, y + ch, hv ? C(0.12f, 0.2f, 0.3f) : C(0.03f, 0.04f, 0.06f), lock ? 0.6f : 0.85f);
            line(U, P(x, y + ch), P(x + cw, y + ch), s * 0.67f, done ? C(1, 0.85f, 0.4f) : C(0.4f, 0.65f, 1), lock ? 0.2f : (hv ? 1 : 0.6f));
            char b[16]; snprintf(b, sizeof b, "%02d", i + 1); text(U, x + 4 * s, y + (ch - 14 * s) * 0.5f, s * 2, b, lock ? C(0.25f, 0.3f, 0.35f) : C(0.55f, 0.8f, 1), 1);
            text(U, x + 4 * s + textW("00", s * 2) + 4 * s, y + (ch - 7 * s) * 0.5f, s, lock ? "LOCKED" : LEVELS[i].name, lock ? C(0.3f, 0.33f, 0.38f) : C(0.92f, 0.96f, 1), 1);
            if (done) disc(U, P(x + cw - 6 * s, y + ch * 0.5f), 2 * s, C(1, 0.85f, 0.4f), 1, 12);
        }
        if (in.lp && hoverCard >= 0) { load(hoverCard); if (au) au->bell(659.3f, 0.12f); }
        text(U, W * 0.5f, H - 9 * tmax(2.0f, floorf(s * 0.67f + 0.5f)) - 2 * s, s * 0.67f, "F11 FULLSCREEN    ESC QUIT    EVERY RAY YOU SEE IS TRACED THROUGH THE GLASS", C(0.45f, 0.55f, 0.65f), 0.85f, 1);
    }
};
