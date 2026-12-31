// test_jugo.h - part of the self test: pictures of Jugo. He has no game yet. Word: jugo
#pragma once
#include "jugo_art.h"

static void jugoTest() {
    using namespace jugo; const double t0 = nowMs(); auto onto = [](std::vector<u32>& d, int W, const Canvas& c, int X, int Y, int z) {      // with few colors, as in 1996
        const int H = (int)d.size() / W; for (int y = 0; y < c.h * z; y++) for (int x = 0; x < c.w * z; x++) { const int u = x / z, v = y / z; const size_t i = (size_t)v * c.w + u; if (c.a[i] <= 0 || X + x < 0 || Y + y < 0 || X + x >= W || Y + y >= H) continue; u32& q = d[(size_t)(Y + y) * W + X + x]; const C3 o = mix(rgb(q), c.c[i], c.a[i]); const float k = (((u + v) & 1) - .5f) * .5f; auto f = [&](float a) { return (u32)(clampv((int)floorf(sat(a) * 31 + .5f + k), 0, 31) * 255 / 31); }; q = f(o.r) << 16 | f(o.g) << 8 | f(o.b); } };
    auto whole = [](float s, const Pose& p) { Canvas c((int)(440 * s), (int)(570 * s), s, -5, -5); drawJugo(c, p); return c; };
    Pose stand; stand.elbow = { 380, 362 }; stand.hand = { 364, 296 }; Pose swig; swig.face = GULP; swig.drink = true; swig.elbow = { 392, 322 }; swig.hand = { 292, 205 }; swig.bottle = -2.10f;
    const int W = 1500, H = 1180; std::vector<u32> d((size_t)W * H, 0xF4EEDC); const Canvas big = whole(1, stand); onto(d, W, big, 10, 10, 2);
    static const Look* F[] = { &SHOUT, &DRUNK, &SHOCK, &SULK }; for (int i = 0; i < 4; i++) { Canvas c(290, 300, .9f, 48, -5); head(c, *F[i]); onto(d, W, c, 905 + i % 2 * 295, 10 + i / 2 * 290, 1); }
    onto(d, W, whole(.95f, swig), 880, 590, 1); int x = 1290; for (float s : { .25f, .17f }) { onto(d, W, whole(s, stand), x, 640 + (s < .2f ? 330 : 0), 2); }
    writePng(L"test_results\\jugo_sheet.png", d.data(), W, H);
    auto close = [&](const wchar_t* n, const Pose& p, float x0, float y0, float w, float h, float s) { Canvas c((int)(w * s), (int)(h * s), s, x0, y0); drawJugo(c, p); std::vector<u32> o((size_t)c.w * c.h, 0xF4EEDC); onto(o, c.w, c, 0, 0, 1); writePng((std::wstring(L"test_results\\") + n + L".png").c_str(), o.data(), c.w, c.h); };
    close(L"jugo_head", stand, 50, 0, 320, 290, 3.4f); close(L"jugo_hands", stand, 60, 250, 350, 230, 3.2f); close(L"jugo_swig", swig, 100, 30, 320, 330, 3); close(L"jugo_feet", stand, 50, 420, 320, 135, 3.4f);
    LOGT("Jugo: %.0f ms for all his pictures", nowMs() - t0);
}
