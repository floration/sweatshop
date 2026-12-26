// test_leaders.h - part of the self test: World Leaders. The font, the other leader's aim in many cities, how he types, and one whole
// round in the window, won and lost.
#pragma once

static void leadersAim() {
    const int N = 150; int hit[5] = {}, odd = 0, own = 0; float off[5] = {}, secs = 0, quick = 99, slow = 0, ms = 0; int throws = 0; Rng g(77);
    for (int c = 0; c < N; c++) {
        auto city = std::make_unique<WlCity>(); city->build(g); WlAim::Try last = {};
        check(city->houses.size() >= 8 && city->man[0].x < 260 && city->man[1].x > 380 && city->stands(0) && city->stands(1) && !city->body(1, (float)city->man[0].x, (float)city->man[0].y), "two leaders on two roofs");
        for (int nth = 1; nth <= 4; nth++) {
            const double t0 = nowMs(); WlAim a; a.think(*city, 999); ms += (float)(nowMs() - t0); const WlAim::Try* was = nth > 1 ? &last : nullptr; const auto t = a.choose(nth, was, g); WlHand h; h.plan(t, was, g);
            // what he types has to be the numbers he wanted
            str s[2]; int f = 0; for (auto& k : h.keys) if (k.c == '\n') f++; else if (k.c == '\b') s[f].pop_back(); else s[f] += k.c;
            odd += f != 2 || atoi(s[0].c_str()) != t.a || atoi(s[1].c_str()) != t.v; const float q = h.seconds(); secs += q; quick = std::min(quick, q); slow = std::max(slow, q); throws++;
            WlShot shot_(*city, 1, t.a, t.v); const int e = shot_.fly(*city); own += e == WL_MAN1; hit[nth] += e == WL_MAN0; off[nth] += e == WL_MAN0 ? 0 : city->away(0, shot_.x, shot_.y); last = t;
            if (e == WL_HOUSE) { city->blast((int)shot_.x, (int)shot_.y, WL_HOLE, g); while (!city->stands(0)) city->man[0].y++; }
        }
    }
    LOGT("World Leaders: of %d first throws %d hit, second %d, third %d, fourth %d; the first ones miss by %.0f dots, the second by %.0f", N, hit[1], hit[2], hit[3], hit[4], off[1] / N, off[2] / N);
    LOGT("   he types for %.1f s (%.1f to %.1f), and needs %.0f ms for his thoughts", secs / throws, quick, slow, ms / throws);
    check(!hit[1] && !hit[2], "the first two always miss"); check(hit[3] > N * 8 / 10 && hit[3] < N * 97 / 100, "the third hits nine times out of ten"); check(hit[4] == N, "the fourth always hits"); check(!odd, "he types what he wanted"); check(!own, "he does not hit himself");
    check(off[1] / N > 30 && off[1] / N < 90 && off[2] / N > 5 && off[2] / N < 26, "first a bit off, then very close");
}
static void leadersTest() {
    const int was = GS.res; GS.binny = 1; for (auto& w : WINS) w->dead = true; frames(2); bnQuiet(); IN_.mx = IN_.my = 5;
    { Face& F = face(TF_DOS, 16); bool same = F.h == 16; for (int c = 33; c < 127; c++) same &= F.g[c].adv == 8; LOGT("the DOS font \"%s\": %d high, %d wide", narrow(g_dosFont).c_str(), F.h, F.g['A'].adv); check(!g_dosFont.empty() && same, "80 x 25 letters of 8 x 16"); }
    { const int z = 4, n = (int)wlCast().size(), W = WlFigure::W * z * n, H = WlFigure::H * z * 3; std::vector<u32> b((size_t)W * H, WL_BLUE); for (int k = 0; k < n; k++) for (int p = 0; p < 3; p++) { const WlFigure f(wlCast()[k], p); for (int y = 0; y < f.H * z; y++) for (int x = 0; x < f.W * z; x++) if (const u32 c = f.p[y / z * f.W + x / z]) b[(size_t)(p * f.H * z + y) * W + k * f.W * z + x] = c & 0xFFFFFF; check(strlen(wlCast()[k].name) <= 16, "a name fits"); } writePng(L"test_results\\leaders_cast.png", b.data(), W, H); }
    leadersAim();
    for (int r = NMODE - 1; r >= 0; r--) {
        GS.res = r; frames(4); playGame("leaders"); frames(4); LeadersWin* w = findW<LeadersWin>(); check(w != nullptr, "World Leaders opens"); if (!w) return;
        check(w->x >= 0 && w->y >= 0 && w->x + w->w <= SW && w->y + w->h <= SH - BAR, "it fits on the desktop"); if (r < NMODE - 1) { w->dead = true; frames(3); continue; }
        auto pic = [&](const char* s) { frames(1); crop(s, w->at_.x, w->at_.y, WL_W, WL_H, 1); };
        frames(12); pic("leaders_1"); frames(3); pic("leaders_1b"); key(VK_SPACE); frames(2); check(w->page == LeadersWin::STARS, "any key goes on"); pic("leaders_2"); frames(9); pic("leaders_2b"); key(VK_SPACE); frames(2); key(VK_RETURN); frames(1);
        frames(12); key(VK_SPACE); frames(2); check(w->page == LeadersWin::GAME && w->turn == 0, "the one on the left begins");
        auto type_ = [&](const str& s) { IN_.ch = s; frames(1); key(VK_RETURN); frames(1); }; auto wait = [&](auto until) { int n = 0; while (!until() && n++ < 3000) frames(1); return until(); };
        // a miss, then he answers, until he has won
        w->city.wind = 5; IN_.ch = "7x5\b2"; frames(1); check(w->num_[0] == "72", "only digits, and Backspace"); pic("leaders_3"); key(VK_RETURN); frames(1); type_("30"); check(w->phase == LeadersWin::FLY, "it flies"); frames(6); pic("leaders_throw");
        for (int n = 1; n <= 4 && w->winner < 0; n++) {
            check(wait([&] { return w->turn == 1 && w->phase == LeadersWin::ASK && w->field == 1 && w->num_[1].size() > 1; }), "he types"); if (n < 3) pic(("leaders_he" + num(n)).c_str());
            check(wait([&] { return w->phase == LeadersWin::BOOM; }), "his throw ends somewhere"); frames(5); if (n < 3) pic(("leaders_boom" + num(n)).c_str()); if (w->winner >= 0) break;
            check(wait([&] { return w->turn == 0 && w->phase == LeadersWin::ASK; }), "then it is our turn"); if (n < 3) pic(("leaders_hole" + num(n)).c_str()); type_("80"); type_("20");
        }
        check(w->winner == 1, "he wins if nobody stops him"); pic("leaders_big"); frames(8); pic("leaders_big2"); check(wait([&] { return w->phase == LeadersWin::WON; }) && w->wins[1] == 1 && GS.wlLost > 0, "a hit ends the round"); frames(10); pic("leaders_lost"); frames(6); pic("leaders_lost2");
        frames(60); key(VK_SPACE); frames(2); check(w->phase == LeadersWin::ASK && w->winner < 0 && w->wins[1] == 1, "a new city, the score stays");
        // and one that we win
        int a = 0, v = 0; for (int i = 25; i < 85 && !v; i++) for (int j = 30; j < 140 && !v; j++) { WlShot s(w->city, 0, i, j); if (s.fly(w->city) == WL_MAN1) { a = i; v = j; } } check(v > 0, "he can be hit"); type_(num(a)); type_(num(v));
        check(wait([&] { return w->phase == LeadersWin::WON; }) && w->winner == 0 && w->wins[0] == 1 && GS.wlWon > 0, "a hit wins"); frames(20); pic("leaders_won"); shot("leaders_desk");
        // straight up comes back
        frames(40); key(VK_SPACE); frames(2); w->city.wind = 0; w->city.man[0].x = std::max(w->city.man[0].x, 40); for (int j = 0; j < 20; j++) type_(""); check(w->phase == LeadersWin::ASK && w->field == 0, "it needs a number"); type_("90"); type_("0"); check(wait([&] { return w->phase != LeadersWin::FLY; }), "a throw without power ends too");
        g_timing = true; { double sum = 0; for (int i = 0; i < 100; i++) { const double t0 = nowMs(); T_ += 8; desktop(T_); sum += nowMs() - t0; } LOGT("painting World Leaders %.2f ms", sum / 100); check(sum / 100 < 6, "slow: World Leaders"); } g_timing = false; Sleep(60);
        w->dead = true; frames(2); bnQuiet();
    }
    GS.res = was; frames(3); memset(HELD, 0, sizeof HELD);
}
