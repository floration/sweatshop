// stacktest.h - the pile on its own: does it rest, can it be carried, can a bad lean be saved
#pragma once
#include "stack.h"

// shove 60 piles into a bad lean, then either do nothing or fight it. Returns how many are still whole.
static int shoveRun(bool skilled, bool scan = false) {
    int ok = 0; Rng r; r.s = 555; const float dt = 1 / 240.0f; for (int k = 0; k < 60; k++) { Stack s; sortedPile(s, 18 + k % 9, r); Wrist w; if (scan) { w.kp = SKP; w.kd = SKD; w.dial = SDI; } else { w.kp = 0.5f; w.kd = 0.9f; w.dial = 1.5f; } float a = r.f(0, 6.28f), zero[2] = {}, none[2] = {}, push = 0.5f + 0.022f * k; bool fell = false;
        for (int i = 0; i < 240 * 6 && !fell; i++) { float p = i < 72 ? push : 0; if (skilled) w.step(s, none, dt); float ac[2] = { cosf(a) * p, sinf(a) * p }; trayFollow(s, skilled ? w.out : zero, dt); fell = s.step(dt, ac[0], ac[1], 0) >= 0; } ok += !fell; } return ok;
}
static int stackTests(bool scan = false) {
    int bad = 0; auto want = [&](const char* w, bool c) { LOG("test %s: %s", c ? "ok  " : "FAIL", w); bad += !c; }; const float dt = 1 / 240.0f;
    if (scan) for (float sw : { 0.0f, 1.5f }) for (float kp : { 0.3f, 0.7f, 1.2f }) for (float kd : { 0.6f, 1.2f, 2.0f }) for (float ff : { 1.0f }) { SDI = sw; SKP = kp; SKD = kd; SFF = ff; std::string o; for (int n : { 10, 15, 30 }) { Rng r; r.s = 31; float l = 0, p1 = 0; for (int k = 0; k < 12; k++) { Stack s; float p; if (n == 30) sortedPile(s, n, r); else sensiblePile(s, n, r); l += carryRun(s, true, Carrier::WALK, false, &p) == n; p1 += p; } o += fmt(" %2.0f/12 %.2f", l, p1 / 12); } LOG("dial %.2f kp %.1f kd %.2f ff %.1f: %s  shoved %d/60", sw, kp, kd, ff, o.c_str(), shoveRun(true, true)); }
    if (scan) { SKP = 0.8f; SKD = 0.06f; SFF = 1; SDI = 0; }
    // 1: standing still for 30 seconds
    for (int n : { 5, 15, 30 }) { Rng r; r.s = 77 + n; int fell = 0; float drift = 0, buzz = 0; for (int k = 0; k < 20; k++) { Stack s; sortedPile(s, n, r); for (int i = 0; i < 240 * 6 && s.n(); i++) { int f = s.step(dt, 0, 0, 0); if (f >= 0) s.it.resize(f); } if (s.n() < n) { fell++; continue; } std::vector<M34> a, b; s.frames(V(0, 0, 0), a); for (int i = 0; i < 240 * 30 && s.n(); i++) { int f = s.step(dt, 0, 0, 0); if (f >= 0) s.it.resize(f); if (s.n() == n) for (Item& q : s.it) buzz = tmax(buzz, fabsf(q.w[0]) + fabsf(q.w[1])); } if (s.n() < n) { fell++; continue; } s.frames(V(0, 0, 0), b); drift = tmax(drift, len(a[n].t - b[n].t)); }
        LOG("rest %2d: %d of 20 fell, top moved %.2f mm in 30 s, fastest wobble %.4f rad/s", n, fell, drift * 1000, buzz); want("a resting pile stays put", fell == 0 && drift < 0.002f); }
    // 2: the same route with 5, 10, 15 and 30, held flat and held well
    float rate[2][4][3]; const int NS[4] = { 5, 10, 15, 30 }; const char* HOW[3] = { "walk", "hurry", "walk+bump" };
    for (int sk = 0; sk < 2; sk++) for (int a = 0; a < 4; a++) { std::string o; for (int h = 0; h < 3; h++) { int whole = 0; float left = 0, pk = 0; Rng r; r.s = 9001 + a; for (int k = 0; k < 30; k++) { Stack s; if (NS[a] == 30) sortedPile(s, NS[a], r); else sensiblePile(s, NS[a], r); float p; int l = carryRun(s, sk != 0, h == 1 ? Carrier::HURRY : Carrier::WALK, h == 2, &p); whole += l == NS[a]; left += l; pk += p; } rate[sk][a][h] = whole / 30.0f; o += fmt("  %s %3d%% (%.0f left, strain %.2f)", HOW[h], (int)(whole * 100 / 30), left / 30, pk / 30); } LOG("carry %2d %s:%s", NS[a], sk ? "held well" : "held flat", o.c_str()); }
    want("5 is easy even with a flat tray", rate[0][0][0] > 0.9f); want("15 with a flat tray often goes wrong", rate[0][2][1] < 0.7f); want("15 held well gets there", rate[1][2][0] > 0.8f); want("30 held flat is hopeless in a hurry", rate[0][3][1] < 0.1f); want("30 held well is possible", rate[1][3][0] > 0.3f);
    // 3: can it be saved
    int s0 = shoveRun(false), s1 = shoveRun(true); LOG("shoved: %d of 60 survive a flat tray, %d of 60 a good wrist", s0, s1); want("tilting saves piles that would have gone", s0 < 50 && s1 - s0 >= 5); return bad;
}
