// test_simp.h - part of the self test: SimpCity 2027. Every text has room in the newspaper, years are played without a window, and one
// game with it: donating, selling, the paper, and the day on which they all leave.
#pragma once

#include "simp_icons.h"
static void simpIcons() {                                   // the ideas for the icon, numbered: large, and as they would be on the desktop
    const int CW = 256, CH = 204, W = CW * 4; for (int k = 0; k * 12 < SIMP_ICON_N; k++) {   // twelve to a picture
        const int H = CH * std::min(3, (SIMP_ICON_N - k * 12 + 3) / 4);
        std::vector<u32> px((size_t)W * H); Surf s = { px.data(), W, H, { 0, 0, W, H } }, *o = SF; SF = &s; fillB(0, 0, W, H, 0x008080);
        for (int i = k * 12; i < std::min(SIMP_ICON_N, k * 12 + 12); i++) {
            Pen98 p; SIMP_ICONS[i].f(p); const int x = i % 4 * CW, y = i % 12 / 4 * CH; const str t = num(i + 1) + ".  " + SIMP_ICONS[i].name;
            put98(p.out, 32, x + 12, y + 30, 5); put98(p.out, 32, x + 182, y + 62, 2); ut(x + 12, y + 10, t, 0xFFFFFF, true);
        }
        SF = o; writePng((L"test_results\\simp_icons" + std::to_wstring(k + 1) + L".png").c_str(), px.data(), W, H);
    }
}
static void simpWords() {
    auto art = scPaintAll(ScTown()); while (!art->ok) Sleep(5); LOGT("SimpCity 2027: twelve portraits take %.0f ms, the title %.0f ms", art->ms, art->titleMs); const auto& F = ScArt::faces();
    { const int N = SC_FACE; std::vector<u32> b((size_t)N * 6 * N * 2); for (int i = 0; i < SC_GIRLS; i++) for (int y = 0; y < N; y++) std::copy_n(&F[i].big[(size_t)y * N], N, &b[(size_t)(i / 6 * N + y) * N * 6 + i % 6 * N]); writePng(L"test_results\\simp_faces.png", b.data(), N * 6, N * 2); for (int k = 0; k < 2; k++) { std::vector<u32> z((size_t)N * 6 * N * 4); for (int y = 0; y < N * 2; y++) for (int x = 0; x < N * 6; x++) z[(size_t)y * N * 6 + x] = b[(size_t)(k * N + y / 2) * N * 6 + x / 2]; writePng(k ? L"test_results\\simp_zoom2.png" : L"test_results\\simp_zoom1.png", z.data(), N * 6, N * 2); } bool same = true; for (auto& f : F) { int lit = 0; for (u32 c : f.big) lit += lumu(c) > .1f; same &= lit > N * N / 5; } check(same, "every streamer has a face"); }
    writePng(L"test_results\\simp_map.png", art->city.px.data(), ScCity::W, ScCity::H);
    { double t0 = nowMs(); art->city.make(ScTown()); LOGT("   the city takes %.0f ms", nowMs() - t0); }
    // every story, once, with the longest names there are
    int n = 0, bad = 0; const str long_ = "WWWWWWWWWWWW"; auto page = [&](const ScIssue& p, const str& what) { ScPage s(p, "usb_wizard_1997", F.data(), &art->city); n++; if (!s.full) { bad++; LOGT("   no room: %s", what.c_str()); } return s; };
    for (int i = 0; i < SC_LEADS; i++) { ScIssue p; p.day = i + 1; p.story = i; p.politics = i % SC_POLN; p.pop = i % SC_POPN; p.weather = i % 12; p.poll = i % 12; p.ad = i * 2; p.paper = i % 5; const ScPage s = page(p, str(SC_LEAD[i].head) + " / " + SC_POLITICS[p.politics].head + " / " + SC_POP[p.pop].head); if (i < 7) writePng((L"test_results\\simp_page" + std::to_wstring(i) + L".png").c_str(), s.px.data(), SC_W, SC_H); }
    for (int k = 1; k < SR_N; k++) for (size_t i = 0; i < scReact(k).size(); i++) { ScIssue p; p.day = 40 + k; p.react = k; p.story = (int)i; p.who = 8; p.amount = k == SR_HOME ? 4 : 1234; p.thing = 11; const ScPage s = page(p, scReact(k)[i].head); if (i == 0) writePng((L"test_results\\simp_react" + std::to_wstring(k) + L".png").c_str(), s.px.data(), SC_W, SC_H); }
    LOGT("   %d newspapers, %d with a text that is too long", n, bad); check(!bad, "every text has room in the newspaper");
    std::map<char, int> lots; for (auto r : SC_PLAN) { check(strlen(r) == SC_LOTS, "a row of the map"); for (const char* c = r; *c; c++) lots[*c]++; } bool all = lots['@'] == 1 && lots['G'] == 1; for (char c : str("0123456789xy")) all &= lots[c] == 1; check(all, "everybody lives somewhere, and only once");
    for (auto& l : lots) { bool there = scGirl(l.first) >= 0; for (auto& q : SC_QUERY) there |= q[0][0] == l.first; check(there, str("the map explains ") + l.first); }
}
static void simpYears() {                                    // somebody who gives away everything, every evening
    ScTown t; Rng g(3); int launches = 0, first = 0, reacts[SR_N] = {}, last = -1, twice = 0; for (int d = 0; d < 700; d++) {
        if (t.money < 60 && t.homeless() < SC_THINGS && g.ch(.5f)) { int i = g.i(SC_THINGS); while (!t.has_(i)) i = (i + 1) % SC_THINGS; t.sell(i); }
        int who = 0; for (int i = 0; i < SC_GIRLS; i++) if (t.given[i] < t.given[who]) who = i; if (g.ch(.8f)) t.give(who, std::min(t.money, 20 + g.i(400))); if (t.ready() && !t.left) { t.left = 1; launches++; if (!first) first = t.day; }
        t.sleep(); reacts[t.paper.react]++; const int id = t.paper.react * 100 + t.paper.story; twice += id == last; last = id; check(t.money >= 0, "no debts"); { ScTown q; check(q.unpack(t.pack()) && q.pack() == t.pack(), "a saved town"); }
    }
    LOGT("   700 days: they left %d times, first on day %d (%s). The paper wrote %d times about the others, %d first, %d big, %d small, %d homes, %d towers, %d sold, %d broke, %d lazy, %d left, %d back", launches, first, scDate(first).c_str(), reacts[0], reacts[1], reacts[2], reacts[3], reacts[4], reacts[5], reacts[6], reacts[7], reacts[8], reacts[9], reacts[10]);
    check(launches >= 2 && first > 25 && first < 120 && reacts[SR_LEFT] == launches && !twice, "they leave one day, and come back"); check(scDate(0) == "Jan 1 2027" && scDate(59) == "Mar 1 2027" && scDate(365 + 59) == "Feb 29 2028", "the calendar");
}
static void simpTest() {
    const int was = GS.res; const auto kept = GS.simp; GS.simp.clear(); GS.binny = 1; for (auto& w : WINS) w->dead = true; frames(2); bnQuiet(); IN_.mx = IN_.my = 5; simpIcons(); simpWords(); simpYears();
    for (int r = NMODE - 1; r >= 0; r--) {
        GS.res = r; frames(4); playGame("simp"); frames(3); SimpWin* w = findW<SimpWin>(); check(w != nullptr, "SimpCity opens"); if (!w) return; while (!w->art->ok) Sleep(5); frames(20); check(w->page == SimpWin::TITLE, "the title"); check(w->x >= 0 && w->y >= 0 && w->x + w->w <= SW && w->y + w->h <= SH - BAR && SW == MODES[r].w, "it fits on the desktop"); if (r < NMODE - 1) { if (!r) shot("simp_640"); w->dead = true; frames(3); continue; }
        auto pic = [&](const char* s) { crop(s, w->at_.x, w->at_.y, SC_W, SC_H, 1); }; auto to = [&](int x, int y) { IN_.mx = w->at_.x + x; IN_.my = w->at_.y + y; }; auto click = [&](int x, int y) { to(x, y); IN_.press = IN_.down = true; frames(1); IN_.down = false; frames(2); };
        pic("simp_title"); crop("simp_title_close", w->at_.x, w->at_.y, 330, SC_H, 3); check(ScArt::title().bulbs.size() > 60, "the bulbs of the billboard"); key(VK_SPACE); frames(2); check(w->page == SimpWin::CITY && w->sheet == SimpWin::NOTE, "a welcome"); pic("simp_hello"); key(VK_RETURN); frames(2); check(w->sheet == SimpWin::NONE, "and it goes away"); frames(20); pic("simp_city");
        click(14, 14); check(has(w->status, "tear down"), "a tool that has nothing to do"); { const float x = w->camX; to(400, 200); IN_.press = IN_.down = true; frames(2); to(340, 200); frames(2); IN_.down = false; frames(2); check(w->camX > x + 50 && w->sheet == SimpWin::NONE, "the map can be dragged"); }
        w->look(16, 14); frames(2); click(400, 260); check(w->sheet == SimpWin::NOTE, "a house tells about itself"); pic("simp_query"); key(VK_ESCAPE); frames(2);
        click(37, 130); check(w->sheet == SimpWin::GIVE, "the heart"); w->who = 4; frames(1); pic("simp_give"); int had = w->t.money; click(16 + 182 + 74 + 30, 310); check(w->t.money == had - 20 && w->t.given[4] == 20, "$20 for a fish"); click(16 + 182 + 2 * 74 + 30, 310); check(w->t.given[4] == 120 && w->t.stage(4) == 1, "she has a house"); frames(14); pic("simp_give2"); click(16 + 182 + 4 * 74 + 30, 310); check(w->t.money == 0 && w->t.stage(4) == 4, "all of it"); frames(8); pic("simp_give3"); click(560, 362); check(w->sheet == SimpWin::NONE, "done");
        click(37, 168); check(w->sheet == SimpWin::SELL, "the pawn shop"); w->sell(7); w->sell(12); frames(1); pic("simp_sell"); check(w->t.money == 880, "a bed and a kidney"); key(VK_ESCAPE); frames(2); click(37, 190); check(w->sheet == SimpWin::BOOKS, "the accounts"); pic("simp_books"); key(VK_ESCAPE); frames(2);
        click(37, 234); check(w->sheet == SimpWin::PAPER && w->t.day == 1 && w->t.paper.react == SR_FIRST, "the first newspaper"); frames(14); pic("simp_paper"); shot("simp_desk"); click(200, 200); frames(2); check(w->sheet == SimpWin::NONE, "one can put it away");
        { int n = 0; while (w->t.day == 1 && n++ < 3000) frames(1); check(w->t.day == 2 && w->sheet == SimpWin::PAPER, "the next morning comes by itself"); LOGT("   a day takes %.0f s", n / 30.f); } frames(20); click(200, 200);
        w->look(14, 14); for (int i = 0; i < SC_GIRLS; i++) { w->t.given[i] = SC_STEP[i % 5]; w->rebuild(i); } frames(2); pic("simp_city2"); writePng(L"test_results\\simp_map2.png", w->art->city.px.data(), ScCity::W, ScCity::H); g_timing = true; { double sum = 0; for (int i = 0; i < 100; i++) { const double t0 = nowMs(); T_ += 8; desktop(T_); sum += nowMs() - t0; } LOGT("painting SimpCity %.2f ms", sum / 100); check(sum / 100 < 9, "slow: SimpCity"); } g_timing = false; Sleep(60);
        for (int i = 0; i < SC_GIRLS; i++) { w->t.given[i] = 900; w->rebuild(i); } w->t.given[2] = 899; w->t.money = 500; w->openGive(2); w->give(5); check(w->t.left == 1 && w->lift >= 0, "all twelve have a tower"); key(VK_ESCAPE); frames(1); int n = 0; while (w->lift >= 0 && n++ < 900) { frames(1); if (n == 75) pic("simp_launch"); if (n == 150) pic("simp_launch2"); } check(w->lift < 0, "they have left"); w->sleep(); check(w->t.paper.react == SR_LEFT, "the paper saw it"); w->sleep(); check(w->t.paper.react == SR_BACK && w->t.season == 2 && !w->t.given[2], "they are back"); w->dead = true; frames(2); bnQuiet();
    }
    GS.simp = kept; GS.res = was; frames(3); memset(HELD, 0, sizeof HELD);
}
