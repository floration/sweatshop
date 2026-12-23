// test_smooth.h - part of struct Test: a shaky hand, and the brush that is dragged behind it.
// One stroke through the same calls as the real mouse, 125 events a second and a frame every other one. Returns where the brush went.
std::vector<v2> shaky(const std::vector<v2>& path, float speed, float shake, bool letGo = true) {
    std::vector<v2> went; double now = 100; const float DT = 1 / 125.0f; float L = 0; for (size_t i = 1; i < path.size(); i++) L += len(path[i] - path[i - 1]); const int n = (int)(L / speed / DT); auto on = [&](float d) { size_t i = 1; while (i + 1 < path.size() && d > len(path[i] - path[i - 1])) { d -= len(path[i] - path[i - 1]); i++; } const v2 e = path[i] - path[i - 1]; return path[i - 1] + e * tmin(1.0f, d / len(e)); };
    auto hand = [&](int k) { const float t = k * DT; return on(L * k / n) + v2{ sinf(t * 41) + .6f * sinf(t * 67 + 1), sinf(t * 47 + 2) + .6f * sinf(t * 59) } * (k > 0 && k < n ? shake * .7f : 0); };
    ui.handDown(hand(0), .55f, 0, now); for (int k = 1; k <= n; k++) { now += DT; ui.handMove(hand(k), .55f, now, DT); went.push_back(a.st.prev); if (k & 1) a.frame(2 * DT, {}, false); } ui.m = ui.toScreen(hand(n)); if (letGo) { ui.handUp(.55f, .01f); went.push_back(a.st.prev); settle(); } return went;
}
void smoothing() {
    LOG("-- a steadier hand"); a.vk.sheetS = .5f; a.setGrid(g_Z, a.vk.blockFor(g_Z), false); a.hand = 1; a.type = OIL; const float W = SHAPEW[0], H = SHAPEH[0]; const v2 A_ = { 120, 160 }, B_ = { W - 120, 160 };
    auto rough = [&](const std::vector<v2>& w) { double q = 0; int n = 0; for (v2 p : w) if (p.x > 250 && p.x < W - 250) { q += (p.y - 160) * (p.y - 160); n++; } return sqrt(q / tmax(1, n)); }; double r[4]; const float amt[4] = { 0, .25f, .6f, 1 };
    fresh(0, 0); for (int i = 0; i < 4; i++) { paint(OIL, { 10 }, T_ROUND, 3, 1); ui.smooth.amount = amt[i]; const auto w = shaky({ A_, B_ }, 220, 9); r[i] = rough(w); ok(len(w.back() - B_) < 2.5f, "smoothing %.0f%%: the hand trembles, the line by %.2f mm, and it ends where the hand let go (%.1f mm off)", amt[i] * 100, r[i] * .2, len(w.back() - B_) * .2); }
    ok(r[1] < r[0] * .75 && r[2] < r[1] * .5 && r[3] < r[0] * .12, "the more of it, the calmer the line");
    // it trails while the hand moves, and arrives when the hand waits
    ui.smooth.amount = .6f; paint(OIL, { 5 }, T_ROUND, 3, 1); shaky({ A_, B_ }, 220, 0, false); const float gap = len(B_ - ui.smooth.at); double t = ui.smooth.t; for (int i = 0; i < 90; i++) { t += 1 / 60.0; ui.handWait(t); a.frame(1 / 60.0f, {}, false); } const float left_ = len(B_ - ui.smooth.at); ui.handUp(.55f, 1); settle(); ok(gap > 15 && left_ < 1, "the brush is %.0f mm behind a moving hand, and %.2f mm once it waits", gap * .2, left_ * .2);
    // a click is still a dot, and tools that are pressed on go right where the hand is
    { fresh(0, 0); paint(OIL, { 5 }, T_ROUND, 5, 1); ui.handDown({ 300, 200 }, .6f, 0, 10); ui.handUp(.6f, .1f); settle(); read(); ok(sum(1, 1, 270, 170, 330, 230) + sum(7, 1, 270, 170, 330, 230) > 5, "a click still leaves a dot"); a.setTool(T_TAPE); ui.handDown({ 300, 200 }, .6f, 0, 20); ok(!ui.smooth.on, "tape is not dragged behind"); ui.handUp(.6f, .1f); a.setTool(T_FAN); a.setKind(K_TAP); ui.handDown({ 400, 200 }, .6f, 0, 30); ok(!ui.smooth.on, "nor are taps"); ui.handUp(.6f, .1f); settle(); a.setKind(0); }
    // side by side: the same shaky signature without and with
    fresh(3, 0); std::vector<v2> loop; for (int i = 0; i <= 160; i++) { const float u = i / 160.0f, q = u * 6.2832f * 4; loop.push_back({ 130 + u * (W - 260) + 45 * sinf(q), -60 * cosf(q) }); } for (int k = 0; k < 2; k++) { std::vector<v2> p = loop; for (v2& e : p) e.y += H * (k ? .72f : .27f); paint(OIL, { k ? 10 : 5 }, T_ROUND, 3, 1); ui.smooth.amount = k ? .45f : 0; shaky(p, 260, 7); } png("160_smoothing_off_and_on");
    // while it is being dragged: the brush, the thread and the hand
    ui.fit(); paint(OIL, { 12 }, T_FLAT, 8, 1); ui.smooth.amount = .7f; shaky({ { 140, H * .5f }, { W * .62f, H * .5f } }, 260, 4, false); shot("161_smoothing_drag"); ui.handUp(.55f, .01f); settle();
    ui.smooth.amount = 0; a.hand = 0; a.vk.sheetS = 1; a.setGrid(g_Z, a.vk.blockFor(g_Z), false); ui.fit();
}
