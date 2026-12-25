// test_sick.h - part of the self test: Binny is clicked until he throws up, three times, and Hateris is played by a bot
#pragma once
#include <set>

// The computer starts in the size that was saved, so nobody has moved him yet: he must be on the screen in all of them
static void cornerTest() {
    const int was = GS.res; GS.binny = 1;
    for (int r = 0; r < NMODE; r++) {
        GS.res = r; setMode(r); BN.in = -1; BN.x = 1024 - 84; BN.y = 768 - 90;
        frames(40); bnQuiet(); IN_.mx = 300; IN_.my = 200; frames(20);
        const Px with = g_scr; GS.binny = 0; frames(1); int seen = 0; for (size_t i = 0; i < with.size(); i++) seen += with[i] != g_scr[i]; GS.binny = 1;
        LOGT("Binny at a start with %d x %d: at %.0f, %.0f, %d dots of him can be seen", SW, SH, BN.x, BN.y, seen);
        check(BN.x < SW - 50 && BN.y < SH - BAR - 50 && seen > 8000, "Binny is on the screen at a start with " + num(SW));
        if (!r) { frames(2); shot("binny_start_640"); }
    }
    GS.res = was; setMode(was); BN.in = -1; frames(40); bnQuiet(); frames(2);
}
static void sickTest() {
    cornerTest();
    for (auto& w : WINS) w->dead = true;
    GS.binny = 1; GS.sick = GS.hateris = 0; GS.metBinny = 1; bnQuiet(); BN.duck = -9999; frames(3);
    const size_t before = icons().size();
    const float homeX = BN.x, homeY = BN.y;
    auto click = [](int pause) { IN_.mx = (int)BN.x; IN_.my = (int)BN.y; IN_.press = IN_.down = true; frames(1); IN_.down = false; frames(1); if (pause) frames(pause); };
    auto away = [] { IN_.mx = 420; IN_.my = 300; };
    // a click a second is what a normal person does
    for (int i = 0; i < 25; i++) click(30);
    check(!throwingUp() && JK.v.empty(), "slow clicks do not make him sick");
    while (!JKART.ok) Sleep(10);
    LOGT("the trash is painted in %.0f ms", JKART.ms);
    {   // every thing in four positions, large
        const int z = 3, n = JK_SIZE * z, W = n * JK_KINDS, H = n * 4; Px b((size_t)W * H, 0x008080);
        for (int k = 0; k < JK_KINDS; k++) for (int r = 0; r < 4; r++) { const JkPic& p = JKART.pic[(size_t)k * JK_TURNS + r * 3]; int ink = 0; for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) { const int q = y / z * JK_SIZE + x / z; if (p.a[q]) { b[(size_t)(r * n + y) * W + k * n + x] = p.c[q]; ink++; } } check(ink > n * n / 40, "trash can be seen: " + num(k) + " " + num(r)); }
        writePng(L"test_results\\sick_trash.png", b.data(), W, H);
    }
    {   // the banana peel in all of its positions
        const int z = 4, n = JK_SIZE * z; Px b((size_t)n * 6 * n * 2, 0x008080);
        for (int r = 0; r < JK_TURNS; r++) { const JkPic& p = JKART.pic[(size_t)JK_BANANA * JK_TURNS + r]; for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) { const int q = y / z * JK_SIZE + x / z; if (p.a[q]) b[(size_t)(r / 6 * n + y) * n * 6 + r % 6 * n + x] = p.c[q]; } }
        writePng(L"test_results\\sick_banana.png", b.data(), n * 6, n * 2);
    }
    for (int turn = 1; turn <= 3; turn++) {
        int n = 0; while (!throwingUp() && n < 60) { click(4); n++; if (turn == 1 && n == 7) { away(); shot("sick_1_green"); } }
        check(throwingUp() && n >= 8 && n < 30, "fast clicks make him sick"); LOGT("sick after %d fast clicks", n);
        away(); int pics = 0; double most = 0; const double t0 = g_now;
        for (int i = 0; i < 400 && (throwingUp() || SICK.fly >= 0); i++) {
            const double a = nowMs(); frames(1); most = std::max(most, nowMs() - a);
            static const int AT[] = { 800, 1350, 1900, 2700, 3500, 3900 };
            if (turn == 1 && i == 38) crop("sick_face", SW - 300, SH - 300, 300, 290, 3);
            if (turn != 2 && pics < 6 && g_now - t0 > AT[pics]) { writePng((L"test_results\\sick_" + widen(num(turn) + "_" + num(AT[pics]))+ L".png").c_str(), g_scr.data(), SW, SH); pics++; }
        }
        LOGT("Binny threw up %d things and %d drops of slime in %.1f s, the slowest frame took %.1f ms", (int)JK.v.size(), (int)JK.goo.size(), (g_now - t0) / 1000, most);
        check(!throwingUp() && GS.sick == turn && JK.v.size() >= 12 && JK.goo.size() >= 20, "he throws up");
        { int foil = 0, own = 0; for (auto& a : JK.v) { foil += a.kind == JK_CONDOM; if (a.born > t0) for (int k : JK_MEAL[turn - 1]) if (k == a.kind) { own++; break; } } LOGT("%d things of this meal, %d condoms", own, foil); check(foil == (turn == 3) && own >= 12, "other trash every time, and one condom with the last"); }
        check(!JK.goo.empty() && JK.goo.back().color == turn - 1, "a new color every time: green, blue, red");
        check(icons().size() == before + (turn == 3) && (GS.hateris != 0) == (turn == 3), "the game comes out the third time: " + num(turn));
        frames(100); shot(("sick_" + num(turn) + "_after").c_str()); if (turn == 3) { crop("sick_pile", 400, SH - 260, 512, 250, 2); }
        int out = 0, awake = 0; for (auto& a : JK.v) { out += a.x < 0 || a.x > SW || a.y > SH - BAR || a.y < 0; awake += !a.asleep; }
        LOGT("afterwards %d are out of the screen and %d still move", out, awake); check(!out, "trash stays on the screen");
        if (turn == 1) {   // a fast mouse kicks it
            Junk* j = nullptr; for (auto& a : JK.v) if (a.x > 200) j = &a;
            if (j) { const float x = j->x; const int y = (int)j->y; IN_.mx = (int)x - 80; IN_.my = y; frames(1); IN_.mx = (int)x + 10; IN_.my = y; frames(1); check(!j->asleep && fabsf(j->vx) > 50, "a fast mouse kicks the trash"); away(); }
        }
    }
    check(BN.say >= 0 && !BN.opt.empty() && BN.opt[0].act == "hateris", "he offers the game");
    g_timing = true; { double sum = 0; for (int i = 0; i < 60; i++) { const double a = nowMs(); T_ += 8; desktop(T_); sum += nowMs() - a; } LOGT("painting the mess %.2f ms", sum / 60); check(sum / 60 < 6, "slow: the mess"); } g_timing = false; Sleep(60);
    away(); frames(400); shot("sick_cleaning"); frames(900); check(JK.v.empty() && JK.goo.empty(), "in the end he puts everything back: " + num((int)JK.v.size()) + " and " + num((int)JK.goo.size()) + " left");
    {   // now that the game is out nothing makes him sick, and he has something to say about it
        std::set<str> said, known(SICK_NEVER, SICK_NEVER + SICK_NEVERS); int other = 0; float most = 0;
        for (int i = 0; i < 5000 && (int)said.size() < SICK_NEVERS; i++) {
            click(3); if (throwingUp()) break; most = std::max(most, SICK.green);
            if (known.count(BN.text)) { if (said.insert(BN.text).second && said.size() == 1) { away(); frames(130); shot("sick_never"); crop("sick_never_big", SW - 280, SH - 250, 280, 230, 2); SICK.full = SICK_AT; } } else if (!said.empty()) other++;
        }
        LOGT("he said %d of %d lines about not being sick, and something else %d times", (int)said.size(), SICK_NEVERS, other);
        check(!throwingUp() && JK.v.empty() && GS.sick == 3 && most < .05f, "he cannot be made sick again"); check((int)known.size() == SICK_NEVERS && (int)said.size() == SICK_NEVERS && !other, "every line comes up");
        away(); str longest; for (auto& s : known) if (s.size() > longest.size()) longest = s;
        const int r = GS.res; GS.res = 0; frames(3); bnSay("x", longest, BM_SMUG); frames(150); shot("sick_never_640"); GS.res = r; bnQuiet(); frames(3); SICK.full = 0;
    }
    // on the smallest desktop, and from the left side
    const int was = GS.res; GS.res = 0; frames(3); BN.x = 70; frames(3); GS.sick = GS.hateris = 0;
    for (int i = 0; i < 40 && !throwingUp(); i++) click(3);
    IN_.mx = 420; IN_.my = 200; frames(75); shot("sick_640_left"); while (throwingUp()) frames(1); frames(60); GS.res = was; frames(3); BN.x = homeX; BN.y = homeY; JK.v.clear(); JK.goo.clear(); GS.hateris = 1; GS.sick = 3; bnQuiet(); frames(2);
}

// A bot that tries every place and every turn, and minds holes more than anything
static void hateBot(HatePit& p) {
    HatePit best; double top = -1e18; bool any = false; HatePit t = p;
    for (int r = 0; r < 4; r++) {
        for (int x = -3; x < HatePit::BW; x++) {
            HatePit q = t; if (!q.fits(q.cur, x, q.py)) continue; q.px = x; q.py = q.landing(); q.lock(); const int n = (int)q.full.size(); q.clear();
            // it likes low places, rows and columns without many changes between full and empty, and rows that are nearly done
            int side = 0, down = 0; double near_ = 0;
            for (int b = 0; b < HatePit::BH; b++) { int in = 0; bool was = true; for (int a = 0; a < HatePit::BW; a++) { const bool f = q.cell[b][a] != 0; in += f; side += f != was; was = f; } side += !was; if (in == 0) side -= 2; near_ += pow(in / (double)HatePit::BW, 4); }
            for (int a = 0; a < HatePit::BW; a++) { bool was = false; for (int b = 0; b < HatePit::BH; b++) { const bool f = q.cell[b][a] != 0; down += f != was; was = f; } }
            const double v = (q.over ? -1e9 : 0) + n * 40. + near_ * 8 - (HatePit::BH - q.py) * 4.5 - side * 1.6 - down * 4. - q.holes() * 3.; if (v > top) { top = v; best = q; any = true; }
        }
        if (!t.turn()) break;
    }
    if (any) p = best; else p.over = true;
}
static void haterisTest() {
    Rng g(11); int rows = 0, pieces = 0, some = 0, gaps = 0; const int N = 60;
    for (int i = 0; i < 4000; i++) { const Dumb d = Dumb::roll(g); gaps += Dumb::gap(d.m); check(d.turned().turned().turned().turned().m == d.m && Dumb::cells(d.turned().m) == Dumb::cells(d.m), "four turns are none"); }
    check(gaps == 4000, "every piece has a gap");
    for (int i = 0; i < N; i++) { HatePit p; p.start(g); while (!p.over && p.pieces < 500) { hateBot(p); if (!p.over) p.spawn(g); } rows += p.lines; pieces += p.pieces; some += p.lines > 0; }
    LOGT("Hateris: a careful bot fills %.1f rows with %.0f pieces a game, and at least one in %d of %d games", rows / (double)N, pieces / (double)N, some, N);
    check(some > N / 2, "a row is possible");    GS.hateris = 1; IN_.mx = 5; IN_.my = 500; for (auto& i : icons()) if (!strcmp(i.s, "Hateris")) i.f(); frames(3);
    HaterisWin* w = findW<HaterisWin>(); check(w != nullptr, "Hateris opens"); if (!w) return;
    shot("hateris_title"); for (int i = 1; i <= 3; i++) { frames(80); crop(("hateris_ad_" + num(i)).c_str(), w->x, w->y, w->w, w->h, 2); } key(VK_RETURN); frames(2); check(w->st == HaterisWin::PLAY, "Enter starts it");
    const int x0 = w->pit.px; key(VK_LEFT); frames(1); check(w->pit.px == x0 - 1, "left"); key(VK_RIGHT); key(VK_RIGHT); frames(1); check(w->pit.px == x0 + 1, "right, twice"); const u16 m = w->pit.cur.m; key(VK_UP); frames(1); check(w->pit.cur.m != m, "up turns");
    key('P'); frames(1); const int y0 = w->pit.py; frames(60); check(w->pit.py == y0, "a pause is a pause"); shot("hateris_pause"); key('P'); frames(1); key(VK_SPACE); frames(1); check(w->pit.pieces == 2, "Space drops it");
    for (int i = 0; i < 9 && w->st == HaterisWin::PLAY; i++) { HatePit& p = w->pit; const Dumb nx = p.next; hateBot(p); if (p.over) break; w->piece(); (void)nx; } frames(12); shot("hateris_play"); crop("hateris_big", w->x, w->y, w->w, w->h, 2);
    // a row that only needs what is falling
    for (int x = 0; x < HatePit::BW; x++) w->pit.cell[HatePit::BH - 1][x] = (u8)(1 + x % 7); w->pit.score = w->pit.lines = 0; key(VK_SPACE); frames(2); check(w->st == HaterisWin::FLASH, "a full row flashes"); shot("hateris_row"); frames(20); check(w->pit.lines == 1 && w->pit.score == 100, "and is gone");
    int cap = 0; while (w->st != HaterisWin::OVER && cap++ < 400) { if (w->st == HaterisWin::PLAY) key(VK_SPACE); frames(1); } frames(45); check(w->st == HaterisWin::OVER && GS.hateTop >= 100, "it ends, and the best score is kept"); shot("hateris_over");
    key(VK_RETURN); frames(1); check(w->st == HaterisWin::PLAY && !w->pit.score, "again"); w->dead = true; bnQuiet(); frames(2);
    const int was = GS.res; GS.res = 0; frames(3); w = showW<HaterisWin>(); frames(3); check(SW == 640 && w->x >= 0 && w->y >= 0 && w->y + w->h <= SH - BAR, "Hateris fits on the smallest desktop"); shot("hateris_title_640"); crop("hateris_ad_640", w->x, w->y, w->w, w->h, 2); w->fresh(); frames(20); shot("hateris_640"); w->dead = true; frames(2); GS.res = was; frames(3);
}
