// test_hoover.h - part of the self test: Hoover!. A patient bot cleans the kitchen, and the window is tried by hand at every size
#pragma once

static void hooverRules(const HvKitchen& K) {
    int n = 0, seen = 0; for (int i = 0; i < HGX * HGY; i++) { n += K.reach[i]; seen += K.open[i]; } LOGT("the kitchen: %d walls, %d obstacles, %.1f m2 can be cleaned, %.1f m2 can be driven on", (int)K.quads.size(), (int)K.obs.size(), n * HCELL * HCELL, seen * HCELL * HCELL);
    check(n * HCELL * HCELL > 18, "most of the floor can be reached");
    std::vector<float> all; int e[HE_ORANGE + 1] = {};
    // the same level every time, also what turns up later, no matter where he is
    { HvGame a(&K), b(&K); a.start(); b.start(); check(a.dust == b.dust && a.total == b.total, "always the same dirt"); b.gas = true; b.steer = 1; bool same = true;
      for (int i = 0; i < 60 * 70; i++) { a.items.resize(std::min(a.items.size(), (size_t)3)); b.items.resize(std::min(b.items.size(), (size_t)3)); a.step(1 / 60.f); b.step(1 / 60.f); same &= a.drops == b.drops; } check(same && a.rains == 1 && b.rains == 1 && a.drops > 5, "and the same things at the same time"); }
    const int DAYS = 2;
    for (int s = 0; s < DAYS; s++) {
        HvGame b(&K); HvBot bot; b.start(); if (s) { b.x = 1.2f; b.y = 3.9f; } float fast = 0; int out = 0, was = 1000 - b.permille(); bool back = false; float half = 0, most = 0;
        while (b.st == HvGame::PLAY && b.clock < 1500) {
            bot.drive(b, 1 / 30.f); b.step(1 / 30.f); for (auto& q : b.ev) e[q.what]++; b.ev.clear(); fast = std::max(fast, hypotf(b.vx, b.vy)); out += b.x < HBODY - .01f || b.y < HBODY - .01f || b.x > HROOM_X - HBODY + .01f || b.y > HROOM_Y - HBODY + .01f || b.x != b.x || (b.z <= 0 && K.gap(b.x, b.y) < HBODY - .03f);
            if (!half && b.permille() >= 500) half = b.clock; if (!most && b.permille() >= 950) most = b.clock; const int p = 1000 - b.permille(); back |= p > was + 8; was = p;
        }
        if (b.st != HvGame::WIN) { b.seek(); LOGT("   game %d stops at %.1f%%: %d left, he is at %.2f %.2f, dirt at %.2f %.2f", s, b.permille() / 10.f, b.left, b.x, b.y, b.rest.x, b.rest.y); }
        LOGT("   day %d: half after %.0f s, 95%% after %.0f, done after %.0f, fastest %.1f m/s, left the floor %d times", s, half, most, b.clock, fast, out); check(b.st == HvGame::WIN, "100% can be reached"); check(!out, "it stays in the kitchen"); check(!back, "the percentage does not jump back"); check(b.crumbs.empty() && b.socks.empty(), "100% means everything"); all.push_back(b.clock);
    }
    std::sort(all.begin(), all.end()); LOGT("Hoover!: %.0f to %.0f s; a game: %.0f bumps, %.0f crumbs, %.1f items, %.1f times full, %.1f emptied, %.1f new bags, %.1f socks, %.1f rains", all[0], all.back(), e[HE_BUMP] / 2., e[HE_CRUMB] / 2., e[HE_ITEM] / 2., e[HE_FULL] / 2., e[HE_EMPTY] / 2., e[HE_BAG] / 2., e[HE_FREE] / 2., e[HE_RAIN] / 2.);
    check(e[HE_FREE] >= 3 * DAYS && e[HE_ITEM] && e[HE_RAIN], "socks, items and crumbs from above happen");
    // a hop gets it off the ground, and it comes down again; a full bag never stops it
    { HvGame b(&K); b.start(); b.use(HI_SPRING); float top = 0; for (int i = 0; i < 60; i++) { b.step(1 / 60.f); top = std::max(top, b.z); } LOGT("a hop is %.2f m high", top); check(top > .1f && b.z == 0, "it hops and lands"); b.bag = 1; check(b.suck() > .2f, "a full bag still sucks a little"); }
}
static void hooverTest() {
    const int was = GS.res; GS.binny = 1; for (auto& w : WINS) w->dead = true; frames(2); bnQuiet();
    for (int r = NMODE - 1; r >= 0; r--) {
        GS.res = r; frames(4); for (auto& i : icons()) if (!strcmp(i.m, "hoover")) i.f(); frames(3); HooverWin* w = findW<HooverWin>(); check(w != nullptr, "Hoover! opens"); if (!w) return;
        const str n = "hoover_" + num(MODES[r].w); if (r == NMODE - 1) shot("hoover_load"); while (!w->art->ok) Sleep(10); LOGT("Hoover! at %d: %d x %d, painted in %.1f s, steps %d of %d", SW, w->w, w->h, w->art->ms / 1000, (int)w->art->done, w->art->all);
        check(SW == MODES[r].w && w->x >= 0 && w->y >= 0 && w->x + w->w <= SW && w->y + w->h <= SH - BAR, "it fits on the desktop"); IN_.mx = 5; IN_.my = 5; frames(4); shot((n + "_title").c_str());
        if (r == NMODE - 1) hooverRules(w->art->room);
        key(VK_RETURN); frames(3); check(w->g && w->g->st == HvGame::PLAY, "Enter starts it"); shot((n + "_play").c_str()); HvGame& b = *w->g; const float x0 = b.x; HELD[VK_UP] = true; frames(25); check(fabsf(b.x - x0) > .3f, "the up key drives"); HELD[VK_LEFT] = true; const float y0 = b.yaw; frames(10); check(b.yaw > y0 + .3f, "the left key turns left"); HELD[VK_LEFT] = HELD[VK_UP] = false;
        HvBot bot; for (int i = 0; i < 30 * 40; i++) { bot.drive(b, 1 / 30.f); b.step(1 / 30.f); } b.ev.clear(); w->sayT = 0; frames(1); shot((n + "_busy").c_str());
        if (r == NMODE - 1) {
            struct At { const char* n; float x, y, a; }; static const At L[] = { { "north", 3.2f, 3.0f, 90 }, { "south", 3.6f, 3.6f, 260 }, { "west", 5.0f, 3.4f, 178 }, { "east", 3.6f, 3.4f, -10 }, { "under", 3.1f, 1.95f, 40 }, { "table", 4.9f, 2.7f, 208 }, { "door", 4.6f, 1.7f, -70 }, { "corner", 1.2f, 3.9f, 135 } };
            for (auto& q : L) { b.x = q.x; b.y = q.y; b.yaw = q.a * PI_ / 180; b.vx = b.vy = b.turn = 0; b.ev.clear(); w->sayT = 0; frames(1); crop((str("hoover_") + q.n).c_str(), w->x + 4, w->y + 44, w->VW, w->VH, 1); }
            // everything that lies around, in front of it
            b.x = 4.9f; b.y = 3.2f; b.yaw = PI_; b.items.clear(); for (int i = 0; i < 3; i++) b.items.push_back({ 4.1f, 2.95f + i * .25f, (float)i, i }); if (!b.socks.empty()) b.socks[0] = { 4.35f, 3.5f }; b.ox = 4.3f; b.oy = 2.9f; b.ovx = b.ovy = 0; b.bag = .92f; b.turbo = 5; frames(1); crop("hoover_items", w->x + 4, w->y + 44, w->VW, w->VH, 1);
            g_timing = true; { double sum = 0; for (int i = 0; i < 100; i++) { const double a = nowMs(); T_ += 8; b.yaw += .05f; desktop(T_); sum += nowMs() - a; } LOGT("painting Hoover! %.2f ms", sum / 100); check(sum / 100 < 9, "slow: Hoover!"); } g_timing = false; Sleep(60);
            Win* o = showW<MouseWin>(); frames(3); const float c0 = b.clock; frames(10); check(b.clock == c0, "it waits while another window is in front"); shot("hoover_pause"); o->dead = true; frames(2);
            b.use(HI_SPRING); b.have[HI_BAG] = 1; key('D'); frames(1); check(b.bag < .1f, "D changes the bag"); 
            for (int i = 0; i < 30 * 1500 && b.permille() < 975; i++) { bot.drive(b, 1 / 30.f); b.step(1 / 30.f); } b.ev.clear(); frames(12); shot("hoover_last"); while (b.st == HvGame::PLAY && b.clock < 2500) { bot.drive(b, 1 / 30.f); b.step(1 / 30.f); }
            const int days = GS.hvDone; frames(2); check(b.st == HvGame::WIN && GS.hvDone == days + 1 && GS.hvBest > 0, "100% ends the day, and the best time is kept"); frames(90); shot("hoover_win"); b.x = 5.05f; b.y = 1.45f; b.yaw = -PI_ / 2; w->winT = 0; frames(1); crop("hoover_mat", w->x + 4, w->y + 44, w->VW, w->VH, 1); w->winT = 3; key(VK_RETURN); frames(3); check(w->nag && w->g->st == HvGame::WIN, "it says thanks, and wants money"); key(VK_RETURN); frames(1); check(w->nag, "for at least a second");
            frames(40); shot("hoover_order"); key(VK_RETURN); frames(3); check(!w->nag && w->g->st == HvGame::PLAY && w->g->clock < 1, "Enter: the same kitchen again");
        }
        // the page with the order has to fit at every size
        w->g->clock = 251; w->g->st = HvGame::WIN; w->winT = 0; frames(2); w->winT = w->CHEER; frames(2); check(w->nag, "the money comes up by itself"); frames(40); w->winT = 1.3f; crop((n + "_order").c_str(), w->x, w->y, w->w, w->h, 1);
        w->dead = true; frames(2); bnQuiet();
    }
    GS.res = was; frames(3); memset(HELD, 0, sizeof HELD);
}
