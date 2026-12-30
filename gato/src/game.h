// game.h - the player's side: keys, mouse and gamepad to what the cat wants, the camera behind it, sounds, the card with the keys and the pause menu.
#pragma once
#include "town.h"
#include "moves.h"
#include "coats.h"
#include "ui.h"
#include "audio.h"

struct Input { bool key[256] = {}, hit[256] = {}, ld = false, rd = false, lh = false, rh = false; int wheel = 0; float rx = 0, ry = 0, mx = 0, my = 0; };
struct Pad { bool on = false; float lx = 0, ly = 0, rx = 0, ry = 0, lt = 0, rt = 0; u32 b = 0, was = 0; bool hit(u32 m) const { return (b & m) && !(was & m); } };
enum { PB_UP = 1, PB_DOWN = 2, PB_LEFT = 4, PB_RIGHT = 8, PB_START = 16, PB_BACK = 32, PB_L3 = 64, PB_R3 = 128, PB_LB = 256, PB_RB = 512, PB_A = 0x1000, PB_B = 0x2000, PB_X = 0x4000, PB_Y = 0x8000 };

struct Game {
    Town town; Solid world; CatModel model; Cat cat; FrameIn fi; Input in; Pad pad; Ui ui; Audio* snd = 0; Renderer* ren = 0; u32 groundIx = 0;
    float yaw = 0, pitch = .24f, dist = 1.55f, distNow = 1.55f, time = 0, hintA = 0, padIdle = 0; vec3 tgt = { 0,0,0 }; bool paused = false, hints = true, quit = false, isFull = false, wantFull = false, freeCam = false, noUi = false; int coat = 0, sel = 0; float sens = .5f, vol = .8f; char savePath[MAX_PATH + 32] = "";
    bool capture() const { return !paused; }
    void init() {
        if (!model.load()) fatal("The cat inside the exe is damaged."); town.build(); groundIx = town.groundIx; world.land = landH; world.build(town.b.tri); cat.init(&model, &world); spawn();
    }
    void spawn() { cat.place(V(-4.6f, .2f, 5.2f), 2.55f); yaw = 2.55f; pitch = .24f; tgt = cat.P + V(0, .24f, 0); distNow = dist; }
    void load() { FILE* f = fopen(savePath, "r"); if (!f) return; int c = 0, h = 1; float s = .5f, v = .8f, d = 1.55f; if (fscanf(f, "gato %d %f %f %f %d", &c, &s, &v, &d, &h) == 5) { coat = (int)clampf((float)c, 0, NCOATS - 1); sens = clampf(s, 0, 1); vol = clampf(v, 0, 1); dist = distNow = clampf(d, .7f, 4); hints = h != 0; } fclose(f); }
    void save() const { FILE* f = fopen(savePath, "w"); if (!f) return; fprintf(f, "gato %d %f %f %f %d\n", coat, sens, vol, dist, hints ? 1 : 0); fclose(f); }
    void play(int id, float g, float r = 1) { if (snd) snd->play(id, g, r); }

    void sounds() {
        for (Cat::Ev& e : cat.ev) { const float q = cat.r.f(.92f, 1.08f), v = cat.r.f(); const bool up = cat.P.y > .2f; switch (e.id) {
            case E_STEP: play((up ? S_WOOD : S_STEP) + (int)(v * (up ? 1.99f : 2.99f)), .20f * e.g, q); break; case E_JUMP: play(S_JUMP, .25f * e.g, q); break; case E_LAND: play(S_LAND, .38f * e.g, q); play(S_BELL, .035f * e.g, q); break; case E_SCRATCH: play(S_SCRATCH + (v < .5f), .34f * e.g, q); break; case E_SWIPE: play(S_SWIPE, .22f, q); break;
            case E_MEOW: play(S_MEOW + (int)(v * 2.99f), .42f, q); break; case E_HISS: play(S_HISS, .34f, q); break; case E_EARS: play(S_EARS, .18f, q); if (v < .3f) play(S_BELL, .03f, q); break; case E_LICK: play(S_LICK, .16f, q); break; case E_PULL: play(S_SCRATCH + (v < .5f), .16f, 1.3f); break; case E_KNEAD: play(S_STEP, .10f, q * .8f); break; case E_YAWN: play(S_YAWN, .16f, q); break; } }
        cat.ev.clear(); if (snd) { const int a = cat.act; const float t = cat.actT; snd->vol = vol; snd->purr = a == A_CURL && t > 1 ? 1.f : a == A_KNEAD ? 1.f : a == A_GROOM ? .5f : a == A_LIE && t > 6 ? .5f : a == A_ROLL ? .5f : 0; }
    }
    Ctl control() {
        Ctl c; if (paused) return c; const bool* k = in.key; const bool* h = in.hit; float x = (k['D'] || k[VK_RIGHT] ? 1.f : 0) - (k['A'] || k[VK_LEFT] ? 1.f : 0), z = (k['W'] || k[VK_UP] ? 1.f : 0) - (k['S'] || k[VK_DOWN] ? 1.f : 0); if (pad.on) { x += pad.lx; z += pad.ly; } float l = sqrtf(x * x + z * z); if (l > 1) { x /= l; z /= l; }
        vec3 f = V(sinf(yaw), 0, cosf(yaw)), r = V(-f.z, 0, f.x); c.move = f * z + r * x; c.run = k[VK_SHIFT] || pad.rt > .4f; c.sneak = k[VK_CONTROL] || (pad.b & PB_B); c.jump = h[VK_SPACE] || pad.hit(PB_A); c.aim = in.rd || pad.lt > .4f; c.swipe = (in.lh && !c.aim) || pad.hit(PB_X); c.meow = h['T'] || pad.hit(PB_Y);
        static const struct { int act, key; u32 b; } M[] = { { A_SIT, 'X', PB_UP }, { A_LIE, 'C', PB_DOWN }, { A_CURL, 'Z', PB_LEFT }, { A_STRETCH, 'Q', PB_RB }, { A_SCRATCH, 'E', PB_LB }, { A_GROOM, 'F', PB_R3 }, { A_ROLL, 'R', PB_RIGHT }, { A_ARCH, 'G', PB_L3 }, { A_KNEAD, 'V', PB_BACK } }; for (auto& m : M) { c.hold[m.act] = k[m.key] || (pad.b & m.b); c.hit[m.act] = h[m.key] || pad.hit(m.b); }
        c.look = true; c.lookYaw = yaw; c.lookPitch = pitch - .22f; return c;
    }
    void camera(float dt) {
        const float s = .0006f + .0034f * sens; if (!paused) { yaw = wrapAngle(yaw - in.rx * s); pitch += in.ry * s; if (pad.on) { const float w = 1.2f + 3.2f * sens; yaw = wrapAngle(yaw - pad.rx * fabsf(pad.rx) * w * dt); pitch -= pad.ry * fabsf(pad.ry) * w * .7f * dt; padIdle = fabsf(pad.rx) + fabsf(pad.ry) > .1f ? 0 : padIdle + dt; float d = wrapAngle(cat.yaw - yaw); if (padIdle > .8f && cat.speed > .4f && fabsf(d) < 2.2f && fabsf(pad.lx) + fabsf(pad.ly) > .3f) yaw = wrapAngle(yaw + d * (1 - expf(-1.3f * dt))); } if (in.wheel) dist = clampf(dist * powf(.88f, (float)in.wheel), .7f, 4.0f); } pitch = clampf(pitch, -.35f, 1.25f);
        // follow: tight sideways, soft up and down, so that jumps and steps don't shake the picture
        const bool low = cat.act == A_CURL || cat.act == A_LIE || cat.act == A_ROLL; vec3 g = cat.P + V(0, low ? .15f : .25f, 0) + cat.fwd() * .05f; tgt.x = ease(tgt.x, g.x, 16, dt); tgt.z = ease(tgt.z, g.z, 16, dt); tgt.y = ease(tgt.y, g.y, cat.ground ? 9.f : 6.f, dt); if (len(tgt - g) > 1.2f) tgt = g + norm(tgt - g) * 1.2f;
        vec3 f = V(sinf(yaw) * cosf(pitch), -sinf(pitch), cosf(yaw) * cosf(pitch)), r = norm(cross(f, V(0, 1, 0))), u = cross(r, f); const float want = dist * (1 + .10f * smooth(2, 5, cat.speed)); float hit = want; for (int i = 0; i < 5; i++) { static const float O[5][2] = { {0,0},{1,1},{-1,1},{1,-1},{-1,-1} }; vec3 o = tgt + r * (O[i][0] * .05f) + u * (O[i][1] * .035f); hit = tmin(hit, world.ray(o, -f, want + .1f) - .07f); } hit = tmax(hit, .22f); distNow = hit < distNow ? ease(distNow, hit, 30, dt) : ease(distNow, hit, 5, dt); if (distNow > hit + .06f) distNow = hit + .06f;
        vec3 e = tgt - f * distNow; e.y = tmax(e.y, landH(e.x, e.z) + .06f); fi.look(e, tgt + V(0, .02f, 0)); fi.fov = .82f + .07f * smooth(2.5f, 5.5f, cat.speed);
    }
    void card() {
        static const char* L[][2] = { { "W A S D", "walk" }, { "SHIFT", "run" }, { "CTRL", "sneak" }, { "SPACE", "jump, climb" }, { "LMB", "swipe" }, { "hold RMB", "wiggle, let go to pounce" }, { "E", "scratch (tree, post, ear)" }, { "Q", "stretch" }, { "R", "roll over" }, { "F", "groom" }, { "X  C  Z", "sit, lie down, curl up" }, { "V", "knead" }, { "G", "arch and hiss" }, { "T", "meow" }, { "H", "hide this" } }; const int n = 15, k = ui.k; const float lh = 14.0f * k, w = 240.0f * k, h = n * lh + 15 * k, x = 10.0f * k - (1 - hintA) * (w + 20 * k), y = 10.0f * k; if (hintA < .01f) return;
        ui.board(x, y, w, h, CREAM); for (int i = 0; i < n; i++) { float ty = y + 9 * k + i * lh; ui.text(x + 70 * k, ty, L[i][0], REDC, 0, 2); ui.text(x + 78 * k, ty, L[i][1], INK); }
    }
    void menu() {
        const int k = ui.k; const float w = 210.0f * k, rh = 25.0f * k, x = 24.0f * k, h = 7 * rh + 44 * k, y = floorf((ui.H - h) / 2); ui.board(x, y, w, h, CREAM, 7); ui.text(x + w / 2, y + 12 * k, "GATO", REDC, 2 * k, 1); static const char* N[7] = { "RESUME", "COAT", "MOUSE", "VOLUME", "FULL SCREEN", "KEYS", "QUIT" };
        int step = (in.hit[VK_RIGHT] || in.hit['D'] || pad.hit(PB_RIGHT)) - (in.hit[VK_LEFT] || in.hit['A'] || pad.hit(PB_LEFT)); if (in.hit[VK_DOWN] || in.hit['S'] || pad.hit(PB_DOWN)) sel = (sel + 1) % 7; if (in.hit[VK_UP] || in.hit['W'] || pad.hit(PB_UP)) sel = (sel + 6) % 7; bool go = in.hit[VK_RETURN] || in.hit[VK_SPACE] || pad.hit(PB_A);
        for (int i = 0; i < 7; i++) {
            const float ry = y + 38 * k + i * rh, bx = x + 9 * k, bw = w - 18 * k, bh = rh - 4 * k; const bool ov = ui.over(bx, ry, bw, bh); if (ov && (in.mx != lastX || in.my != lastY || in.lh)) sel = i; const bool on = sel == i; ui.round(bx, ry, bw, bh, on ? GOLDC : HEX(0xf6b4ff)); const float ty = ry + floorf((bh - 9 * k) / 2); const bool val = i >= 1 && i <= 3; ui.text(val ? bx + 9 * k : x + w / 2, ty, i == 5 ? (hints ? "HIDE KEYS" : "SHOW KEYS") : i == 4 && isFull ? "WINDOW" : N[i], INK, 0, val ? 0 : 1); bool click = ov && in.lh, act = click || (on && go);
            if (i == 1) { const float cx = bx + bw - 62 * k; ui.text(cx, ty, COATS[coat].name, REDC, 0, 1); ui.text(bx + bw - 117 * k, ty, "<", INK); ui.text(bx + bw - 7 * k, ty, ">", INK, 0, 2); int s = on ? step : 0; if (click) s = in.mx < cx ? -1 : 1; else if (on && go) s = 1; if (s) { coat = (coat + s + NCOATS) % NCOATS; play(S_CLICK, .3f); } }
            else if (val) { float& v = i == 2 ? sens : vol; const float sx = bx + bw - 114 * k, sw = 104.0f * k, sy = ry + bh / 2; if (click) drag = i; if (drag == i) { if (in.ld) v = clampf((in.mx - sx) / sw, 0, 1); else { drag = 0; play(S_CLICK, .3f); } } if (on && step) { v = clampf(v + step * .1f, 0, 1); play(S_CLICK, .3f); } ui.round(sx, sy - 2 * k, sw, 4.0f * k, HEX(0xa29bff), 2); ui.round(sx, sy - 2 * k, sw * v, 4.0f * k, REDC, 2); ui.round(sx + sw * v - 5 * k, sy - 5 * k, 10.0f * k, 10.0f * k, REDC, 5); }
            else if (act) { play(S_CLICK, .3f); if (i == 0) { paused = false; } if (i == 4) wantFull = true; if (i == 5) hints = !hints; if (i == 6) quit = true; }
        } lastX = in.mx; lastY = in.my;
    }
    float lastX = 0, lastY = 0; int drag = 0;
    void update(float dt, float W, float H) {
        time += dt; if (in.hit[VK_ESCAPE] || pad.hit(PB_START)) { paused = !paused; sel = 0; drag = 0; in.lh = false; save(); } if (!paused && in.hit['H']) { hints = !hints; save(); }
        Ctl c = control(); int n = tmax(1, (int)ceilf(dt / (1 / 100.0f))); for (int i = 0; i < n; i++) { cat.update(c, dt / n); c.jump = c.swipe = c.meow = false; memset(c.hit, 0, sizeof c.hit); } sounds(); if (!freeCam) camera(dt);
        fi.time = time; cat.dress(); fi.skin = cat.flesh.out; wear(fi.coat, COATS[coat], model, cat.shown); fi.focus = cat.P + V(fi.f.x, 0, fi.f.z) * 2.2f; fi.W = W; fi.H = H; fi.ui.clear(); ui.v = &fi.ui; ui.W = W; ui.H = H; ui.k = tmax(1, (int)(H / 360)); ui.mx = in.mx; ui.my = in.my; hintA = ease(hintA, hints && !paused ? 1.f : 0.f, 9, dt); if (!noUi) { card(); if (paused) menu(); }
        memset(in.hit, 0, sizeof in.hit); in.lh = in.rh = false; in.rx = in.ry = 0; in.wheel = 0; pad.was = pad.b;
    }
};
