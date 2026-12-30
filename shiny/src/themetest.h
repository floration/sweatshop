// themetest.h - every theme on every kind of screen, six screens to a sheet (xs_...png), and the selector in the settings worked by mouse. Included by main.cpp.
#pragma once

static void themeTests(bool light) {
    g_showThemes = true; idle(3); if (!light) {   // the selector does what it says
        g_ov = OV_SET; idle(2); const float x = U.W / 2 - 505 + 404, y = 128 + 88 + 23, tw = (566 - 24) / 3.f; int bad = 0; for (int i = NTHEME - 1; i >= 0; i--) { clickAt(x + (i % 3) * (tw + 12) + tw / 2, y + (i / 3) * 100 + 44); idle(2); if (cfg.theme != i || g_st != i) { bad++; LOG("  FAILED: the theme %s cannot be picked", THEMES[i].name); } }
        clickAt(x + 2 * (tw + 12) + tw / 2, y + 300 + 66); idle(2); if (!cfg.light || g_dark) { bad++; LOG("  FAILED: the light button"); } clickAt(x + 2 * (tw + 12) + tw / 2, y + 300 + 22); idle(2); if (cfg.light || !g_dark) { bad++; LOG("  FAILED: the dark button"); } const int was = cfg.camp; clickAt(x + 200, y + 402 + 45); idle(2); if (cfg.camp == was) { bad++; LOG("  FAILED: the Summer Camp button"); } cfg.camp = 1; g_ov = OV_NONE; idle(2); LOG("theme selector: %d broken", bad);
    }
    cfg.light = light; int friends = 0; for (int i = 0; i < NMADE; i++) if (!strcmp(FOLKS[i].id, "fbchevron")) friends = i + 1; SV.jobs = 3; const Order work = makeOrder(T_NEW); static const Shop sv = SV;
    for (int t = 0; t < NTHEME; t++) {
        cfg.theme = t; char b[64]; int k = 0; auto snap = [&](int set) { snprintf(b, sizeof b, "x_%c_%02d_%d_%d", light ? 'l' : 'd', t, set, k++); shot(b); }; auto to = [&](int sc) { g_ov = OV_NONE; g_next = -1; g_fade = 0; g_sc = sc; g_camSnap = true; g_prevStep = -1; };
        SV = sv; SV.money = 640; to(SC_SHOP); idle(8); snap(0); g_ov = OV_SET; idle(4); snap(0); g_ov = OV_UP; idle(4); snap(0);
        to(SC_SHOP); labOpen(SC_SHOP); g_sc = SC_LAB; LB.mode = LM_JEWEL; JW.folk = 0; idle(4); jewelType(JT_RING); useReady(0); idle(10); snap(0); nailOpen(SC_SHOP); to(SC_NAILS); nbIdle(6); snap(0); beginJob(work); to(SC_WORK); O.cur = t % O.n; for (int i = 0; i < O.cur; i++) O.score[i] = 50.f + 14 * (i % 4); idle(12); snap(0);
        k = 0; to(SC_TITLE); idle(6); snap(1); beginJob(work); for (int i = 0; i < O.n; i++) O.score[i] = 50.f + 14 * (i % 4); O.cur = O.n; jobDone(); to(SC_PAY); g_payT = 9; idle(4); snap(1);
        labOpen(SC_SHOP); to(SC_LAB); LB.mode = LM_ONE; idle(10); snap(1); LB.mode = LM_CUTS; idle(6); snap(1); LB.mode = LM_JEWEL; idle(6); clickAt(34 + 132, rowAt(&g_theme) + 34); idle(1); snap(1); LIST.open = false; takeFolk(friends); g_camSnap = true; idle(10); if (g_st != ST_CAMP) LOG("  FAILED: a friendship bracelet does not put on Summer Camp"); snap(1); JW.folk = 0; idle(1); if (g_st != t) LOG("  FAILED: %s does not come back after a friendship bracelet", THEMES[t].name);
    }
}
static void themeSheet(const std::string& name) {   // x_d_03_0_4: the fifth of six screens
    static std::vector<u8> s; const int w = R.W / 2, h = R.H / 2, W = w * 2, H = h * 3, k = name[name.size() - 1] - '0'; s.resize((size_t)W * H * 4); for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) for (int c = 0; c < 4; c++) { const u8* p = R.readback.p + ((size_t)y * 2 * R.W + x * 2) * 4 + c; s[((size_t)(y + k / 2 * h) * W + x + (k & 1) * w) * 4 + c] = (u8)((p[0] + p[4] + p[R.W * 4] + p[R.W * 4 + 4]) / 4); }
    if (k == 5) Renderer::savePng((g_shotDir + "xs" + name.substr(1, name.size() - 3) + ".png").c_str(), s.data(), W, H);
}
