// test_under.h - part of struct Test: wet paint under wet paint, and what brings it back up.
double redUp(int x0, int y0, int x1, int y1) { double r = 0, all = 0; for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) { r += at(x, y, 1, 1); all += at(x, y, 5, 2); } return all > 0 ? r / all : 0; }
double mean(int l, int c, int x0, int y0, int x1, int y1) { return sum(l, c, x0, y0, x1, y1) / ((x1 - x0) * (y1 - y0)); }
// Mist and drops from the air land on top of what is there, wet or dry, thick or thin
void sprayedOver() {
    LOG("-- sprayed over paint"); a.vk.sheetS = .5f; a.setGrid(g_Z, a.vk.blockFor(g_Z), false); a.hand = 1; a.follow = true; const int cy = (int)(SHAPEH[0] / 2);
    auto far_ = [](RGB p, RGB q) { return sqrtf((p.r - q.r) * (p.r - q.r) + (p.g - q.g) * (p.g - q.g) + (p.b - q.b) * (p.b - q.b)); };
    auto spray = [&](int type, int tool, float body, bool dry, const char* pic) {
        // how much of the way to the look of the same spray on white paint the red coat goes: 1 is all of it
        auto one = [&](int under) { a.body = body; fresh(0, 0); for (int i = 0; i < 3; i++) { paint(type, { under }, T_FLAT, 14, 1.2f); stroke({ { 180, cy - 40 + i * 40.0f }, { 560, cy - 40 + i * 40.0f } }, .5f); } if (dry) wait(86400 * 200.0); const RGB was = col(300, cy - 8, 420, cy + 8); paint(type, { 17 }, tool, 18, 1); for (int i = 0; i < 2; i++) stroke({ { 180, cy * 1.0f }, { 560, cy * 1.0f } }, .6f); run(.1); struct R { RGB was, now; }; return R{ was, col(300, cy - 8, 420, cy + 8) }; };
        const auto r = one(5); if (pic) png(pic); const float all = far_(r.was, one(17).now); return 1 - far_(r.now, one(17).now) / all; };
    for (int tool : { T_AIRBRUSH, T_SPATTER }) for (int type : { OIL, ACRYLIC, GOUACHE }) for (float body : { 0.0f, .9f }) for (int dry = 0; dry < 2; dry++) { const float k = spray(type, tool, body, dry, 0); if (tool == T_AIRBRUSH) ok(k > .6f, "airbrush, %s, impasto %.1f, %s: covers %.0f%%", TYPE[type].name, body, dry ? "dry" : "wet", k * 100); else LOG("       spatter, %s, impasto %.1f, %s: covers %.0f%%", TYPE[type].name, body, dry ? "dry" : "wet", k * 100); }
    // one picture to look at: white and blue mist and black drops on wet red, and nothing of the red is lost by it
    a.body = .5f; fresh(0, 0); for (int i = 0; i < 6; i++) { paint(OIL, { 5 }, T_FLAT, 14, 1.2f); stroke({ { 100, cy - 100 + i * 40.0f }, { 660, cy - 100 + i * 40.0f } }, .5f); } settle(); const double r0 = total(1, 1) + total(FUND + 1, 1);
    paint(OIL, { 0 }, T_AIRBRUSH, 12, 1); stroke({ { 140, cy - 70.0f }, { 380, cy + 60.0f }, { 620, cy - 70.0f } }, .6f); settle(); const double r1 = total(1, 1) + total(FUND + 1, 1); paint(OIL, { 17 }, T_AIRBRUSH, 12, 1); stroke({ { 140, cy + 70.0f }, { 380, cy - 60.0f }, { 620, cy + 70.0f } }, .6f); paint(OIL, { 31 }, T_SPATTER, 20, 1); stroke({ { 560, cy - 20.0f }, { 640, cy + 20.0f } }, .7f); run(.1); png("145_airbrush_on_wet"); ok(r0 > 0 && fabs(r1 / r0 - 1) < .01, "the red under the mist is all still there (%.4f)", r1 / r0);
    // a wet wash is too runny to carry it
    a.body = 0; fresh(4, 0); paint(WATERCOLOR, { 5 }, T_HAKE, 30, 1, .9f); stroke({ { 180, cy * 1.0f }, { 560, cy * 1.0f } }, .6f); settle(); read(); const double u0 = sum(FUND + 5, 2); paint(WATERCOLOR, { 17 }, T_AIRBRUSH, 18, 1, .9f); stroke({ { 180, cy * 1.0f }, { 560, cy * 1.0f } }, .6f); settle(); read(); const double u1 = sum(FUND + 5, 2); ok(u0 + u1 < 1, "in a wet wash the mist blends in as before (%.1f buried)", u1);
    a.hand = 0; a.body = 0; a.setTool(T_FLAT); a.vk.sheetS = 1; a.setGrid(g_Z, a.vk.blockFor(g_Z), false);
}
void underneath() {
    sprayedOver(); LOG("-- wet under wet"); a.vk.sheetS = .5f; a.setGrid(g_Z, a.vk.blockFor(g_Z), false); a.hand = 0; const float H = SHAPEH[0]; const int cy = (int)(H / 2), X0 = 280, X1 = 420, RED = 5; a.follow = true; const int U0 = FUND + 4, U1 = FUND + 5, UR = FUND + 1;
    // a thick red coat, and a white one laid over it with a light hand, both wet
    auto coats = [&]() { a.body = .9f; fresh(0, 0); for (int i = 0; i < 3; i++) { paint(OIL, { RED }, T_FLAT, 14, 1.2f); stroke({ { 180, cy - 40 + i * 40.0f }, { 560, cy - 40 + i * 40.0f } }, .5f); } for (int i = 0; i < 3; i++) { paint(OIL, { 0 }, T_FLAT, 14, 1.3f); stroke({ { 180, cy - 40 + i * 40.0f }, { 560, cy - 40 + i * 40.0f } }, .35f); } };
    auto allRed = [&]() { return total(1, 1) + total(UR, 1); };
    paint(OIL, { RED }, T_FLAT, 14, 1.2f); a.redip = true; coats(); read(); const double top0 = redUp(X0, cy - 30, X1, cy + 30), hid = mean(U1, 2, X0, cy - 30, X1, cy + 30); const RGB c0 = col(X0, cy - 30, X1, cy + 30); png("140_white_over_red");
    ok(a.vk.underOn && hid > 15, "the covered coat is remembered (%.0f um of red pigment below, %.0f%% red on top)", hid, top0 * 100);
    // the handle: lightly it opens the white and shows the red, firmly it brings the red up with it
    auto line = [&](float P) { coats(); a.setTool(T_COMB); a.setKind(1); a.size[T_COMB] = 3; const double r0 = allRed(); read(); const double was = mean(U1, 2, X0, cy - 2, X1, cy + 2); stroke({ { 230, H / 2 }, { 500, H / 2 } }, P); const double r1 = allRed(); read(); a.setKind(0); png(P < .5f ? "141_drawn_lightly" : "142_drawn_firmly"); struct R { double up, below, red; RGB c; }; return R{ redUp(X0, cy - 26, X1, cy + 26), mean(U1, 2, X0, cy - 2, X1, cy + 2) / was, r1 / r0, col(X0, cy - 1, X1, cy + 2) }; };
    const auto l0 = line(.3f), l1 = line(.95f); ok(l0.below > .95 && l0.c.r > l0.c.g * 3, "a line drawn lightly shows the red (%.2f %.2f %.2f, was %.2f %.2f %.2f) and leaves it there (%.0f%%)", l0.c.r, l0.c.g, l0.c.b, c0.r, c0.g, c0.b, l0.below * 100);
    ok(l1.below < .15 && l1.up > l0.up + .08, "drawn firmly it digs the red up: %.0f%% of the paint around it, %.0f%% when light", l1.up * 100, l0.up * 100); ok(fabs(l0.red - 1) < .01 && fabs(l1.red - 1) < .01, "and loses none of it (%.4f, %.4f)", l0.red, l1.red);
    // scraped down with the knife
    auto scraped = [&]() { a.setTool(T_KNIFE); a.setKind(K_SCRAPE); a.size[T_KNIFE] = 16; for (int i = 0; i < 2; i++) stroke({ { 230, H / 2 }, { 500, H / 2 } }, .95f); a.setKind(K_SPREAD); read(); double s = 0; for (int y = cy - 15; y < cy + 15; y++) for (int x = X0; x < X1; x++) s += solid(x, y); return s / (30 * (X1 - X0)); };
    coats(); read(); double full = 0; for (int y = cy - 15; y < cy + 15; y++) for (int x = X0; x < X1; x++) full += solid(x, y) / (30 * (X1 - X0)); const double left = scraped(); png("143_scraped"); ok(left < full * .25, "the knife scrapes both coats off, %.0f um to %.0f", full, left);
    // a heavy brush works them into each other
    auto brushed = [&](float P) { coats(); a.redip = false; a.setTool(T_FILBERT); a.size[T_FILBERT] = 12; a.wash(1); run(.1); for (int i = 0; i < 4; i++) stroke({ { 230, H / 2 }, { 500, H / 2 } }, P); a.redip = true; read(); return redUp(X0, cy - 10, X1, cy + 10); }; const double b0 = brushed(.3f), b1 = brushed(1); ok(b1 > b0 + .15, "a brush pressed hard mixes in the coat below (%.0f%% red, with a light hand %.0f%%)", b1 * 100, b0 * 100); png("144_worked_together");
    // it goes into the file, and to the computer's memory and back
    coats(); read(); const double h0 = sum(U1, 2); ok(a.save("test_results/under.ggcanvas") && a.open("test_results/under.ggcanvas"), "saved and opened"); run(.2); read(); const double h1 = sum(U1, 2); ok(h0 > 0 && fabs(h1 / h0 - 1) < .01, "with the coat below (%.0f, %.0f)", h0, h1); const double after = scraped(); ok(after < full * .25, "which still comes off (%.0f um left)", after); DeleteFileA("test_results/under.ggcanvas");
    // a day changes little, months set it
    coats(); wait(86400 * .5); read(); const double d0 = sum(U1, 2); wait(86400 * 150.0); read(); const double d1 = sum(U1, 2) + sum(U0, 2); const double dry = scraped(); ok(d0 > h0 * .8, "after half a day it is still wet (%.0f%%)", d0 / h0 * 100); ok(d1 <= 0 && dry > full * .5, "after five months it has set, more than a millimeter thick, and the knife does nothing (%.0f of %.0f um, %.0f wet)", dry, full, d1);
    a.body = 0; a.setTool(T_FLAT); a.vk.sheetS = 1; a.setGrid(g_Z, a.vk.blockFor(g_Z), false);
}
