// test_wagon.h - part of the self test: The Wagon Queen. The tables, hundreds of vacations by a sensible driver, the buffet, and one
// vacation in the window.
#pragma once

// Every text has to fit on a screen of 40 x 24 letters, with its answers
static void wagonWords() {
    auto lines = [](const str& s, int cols) { return (int)hiWrap(swapAll(swapAll(s, "{N}", "The Exchange Student"), "{K}", "Kevin's Friend"), cols).size(); }; int n = 0;
    auto one = [&](const WgEvent& e) {
        int rows = lines(e.text, 36); const bool plain = !*e.opts[0].label; if (!plain) for (auto& o : e.opts) rows += lines(o.label, 33); n++; check(plain || 72 + rows * 8 + 6 + 16 <= WG_H, str("fits on the page: ") + e.text);
        for (auto& o : e.opts) {
            int all = 0; for (auto& r : o.out) { all += r.chance; check(lines(r.text, 34) <= 8, str("fits: ") + r.text); if (WgTrip::cost(o.label)) check(o.out.size() > 0, "a price"); for (auto& w : split(r.does, ' ')) check(w.empty() || w == "!" || (strchr("hdm$sputgwi", w[0]) && atoi(w.c_str() + 1)), str("a word that does something: ") + r.does); }
            check(all == 100 || o.out[0].chance == 0, str("the chances add up: ") + o.label + " / " + e.text);
        }
    };
    for (auto& s : WG_STOPS) check(strlen(s.name) <= 38 && lines(s.line, 34) <= 8 && lines(s.look, 34) <= 8, str("fits: ") + s.name);
    for (auto& w : WG_SHOP) check(strlen(w.name) <= 16 && lines(w.say, 38) <= 2, str("fits in the shop: ") + w.name);
    for (int c = 33; c < 127; c++) { int dots = 0; for (u8 row : HI_FONT[c - 32]) dots += row; check(dots > 0, str("a letter: ") + (char)c); }
    for (auto& e : WG_EVENTS) one(e); for (auto& e : WG_CROSS) one(e); one(WG_EMPTY); one(WG_NIGHT); LOGT("The Wagon Queen: %d things can happen, %d stops", n, WG_NSTOP);
}
// Somebody with common sense: buys what is needed, answers one of the better answers, goes to the buffet when the snacks are low
struct WgBot {
    WgTrip t; int stones = 0, stops = 0, nights = 0;
    void shop() {
        static const int WANT[WG_WARES] = { 45, 30, 30, 20, 1 }; const int order[] = { WS_GAS, WS_SNACKS, WS_UNDERWEAR, WS_PATIENCE, WS_TIRES };
        for (int w : order) { const int want = w == WS_GAS ? std::min(60, (int)((WG_ALL - t.miles) / 13) + 6) : w == WS_PATIENCE ? std::min(45, (int)((WG_ALL - t.miles) / 40) + 5) : WANT[w]; while (t.owned(w) + WG_SHOP[w].step / 2 < want && t.cash - t.price(w) >= (w == WS_GAS ? 0 : 36) && t.buy(w)) {} }
    }
    static float worth(const WgTrip& t, const WgOut& o) { float v = 0; for (auto& w : split(o.does, ' ')) if (!w.empty() && w != "!") { const int n = atoi(w.c_str() + 1); switch (w[0]) { case 'h': v -= n * 2.f; break; case 'd': v += n * .06f; break; case 'm': v += n * (t.morale < 40 ? 1.6f : .8f); break; case '$': v += n * .12f; break; case 's': v += n * .15f; break; case 'p': v += n * .5f; break; case 'u': v += n * .6f; break; case 't': v += n * 6; break; case 'g': v += n * .5f; break; case 'w': v += n * .2f; break; case 'i': v -= n == WI_DYSENTERY ? 14 : 6; } } return v; }
    void go(int job, u64 seed) {
        t.start(job, { "A", "B", "C", "D" }, {}, seed); shop(); t.leave(); int cap = 0;
        while (!t.over && cap++ < 2000) {
            if (t.notes.empty()) { if (t.here >= 0) { t.leave(); continue; } int sick = 0; for (int i = 1; i < WG_FAMILY; i++) sick += t.who[i].alive && t.who[i].hp < 35; if (sick && t.snacks > 6 && t.hour < 17) { t.rest(); continue; } t.drive(); continue; }
            const WgNote n = t.notes.front();
            if (n.kind != WgNote::ASK) { t.notes.pop_front(); stones += n.kind == WgNote::STONE; if (n.kind == WgNote::STOP) { stops++; if (WG_STOPS[n.stop].price) shop(); if (WG_STOPS[n.stop].buffet && t.snacks < 25 && t.cash >= 6) { t.cash -= 6; WgBuffet b(seed + n.stop); b.lb = 22; b.n[WF_SHRIMP] = seed % 3 == 0; b.finish(t); } } continue; }
            if (n.ev == &WG_NIGHT) nights++; int best = 0; float top = -1e9f;
            for (int i = 0; i < (int)n.ev->opts.size(); i++) { const WgOpt& o = n.ev->opts[i]; if (!t.can(o)) continue; float v = 0; for (auto& r : o.out) v += r.chance / 100.f * (worth(t, r) - (strchr(r.does, '!') ? 6 : 0)); if (o.out[0].chance == 0) v = -(t.feet - 1.6f) / 3.4f * 30 + 3; v += t.g.r(0, 3); if (v > top) { top = v; best = i; } }
            t.answer(best);
        }
        check(t.over, "a vacation ends");
    }
};
static void wagonTrips() {
    const int N = 400; float rate[3] = {};
    for (int job = 0; job < WG_NJOB; job++) {
        int won = 0, dead = 0, days = 0, points = 0, turned = 0, second = 0; float far_ = 0, morale = 0; int cash = 0, hours = 0;
        for (int i = 0; i < N; i++) {
            WgBot b; b.go(job, 1000 + i * 7 + job); if (b.t.won) { won++; days += b.t.day; points += b.t.score(); dead += 4 - b.t.alive(); morale += b.t.morale; cash += b.t.cash; hours += b.t.hours; check(b.stops == WG_NSTOP - 2 && b.stones >= 1, "every stop, and the old stones"); } else { far_ += b.t.miles; turned += b.t.alive() > 0; }
            if (b.t.won) { check(b.t.score() < WG_TOP[0].points, "nobody beats Clark"); second += b.t.score() > WG_TOP[1].points; }
            check(b.t.cash >= 0 && b.t.gas >= 0 && b.t.snacks >= 0 && b.t.underwear >= 0 && b.t.miles <= WG_ALL, "nothing is less than nothing");
        }
        const int w = std::max(1, won); rate[job] = won * 100.f / N; LOGT("   %s: %d of %d vacations get there, in %.1f days (%.0f hours), %.2f die, morale %.0f, $%d left, %d points; the others turn around after %.0f miles (%d of them with somebody left)", WG_JOBS[job].name, won, N, days / (float)w, hours / (float)w, dead / (float)w, morale / w, cash / w, points / w, far_ / std::max(1, N - won), turned);
        LOGT("      %d of %d are better than the second place", second, N); check(second > N / 5 && second < N * 3 / 5, "the second place is there for a good trip, with every job");
    }
    // This driver knows the chances behind every answer, which nobody else does. So a dentist may always get there
    check(rate[0] > 75 && rate[1] > 45 && rate[1] < rate[0] && rate[2] > 15 && rate[2] < rate[1] - 5, "a dentist has it easy, an inventor does not");
    // nobody can get stuck without money
    WgTrip t; t.start(2, { "A", "B", "C", "D" }, {}, 3); t.cash = 0; t.leave(); int cap = 0; while (!t.over && cap++ < 3000) { if (t.notes.empty()) { if (t.here >= 0) t.leave(); else t.drive(); continue; } const WgNote n = t.notes.front(); if (n.kind != WgNote::ASK) { t.notes.pop_front(); continue; } int k = -1; for (int i = 0; i < (int)n.ev->opts.size(); i++) if (t.can(n.ev->opts[i])) k = i; check(k >= 0, str("a way out without money: ") + n.ev->text); if (k < 0) break; t.answer(k); } check(t.over, "also a poor vacation ends"); LOGT("   without a dollar it ends after %.0f miles", t.miles);
}
static void wagonBuffet() {                                  // a hand that looks before it grabs, and one that does not
    for (int kind = 0; kind < 2; kind++) {
        float lb = 0; int bad = 0, caught = 0; const int N = 60; for (int i = 0; i < N; i++) {
            WgBuffet b(i + 50); Rng g(i); float hx = 140, hy = 100, wait = 0;
            while (!b.done()) {
                wait -= 1 / 60.f; float best = 1e9f, tx = hx, ty = hy; for (auto& q : b.v) { if (kind && WG_FOODS[q.food].bad) continue; const float x = q.x + b.speed(q.row) * .15f, y = b.rowY(q.row) - 8.f; if (x < 10 || x > WB_W - 10) continue; const float d = hypotf(x - hx, y - hy) - (kind ? WG_FOODS[q.food].lb * 25 : 0); if (d < best) { best = d; tx = x; ty = y; } }
                const float d = std::max(1.f, hypotf(tx - hx, ty - hy)), go = std::min(1.f, 5.5f / d); hx += (tx - hx) * go; hy += (ty - hy) * go; const bool near_ = d < 10, safe = !kind || b.man == WgBuffet::READS; bool grab = false; if (near_ && safe && wait <= 0) { grab = true; wait = .45f; } b.step(1 / 60.f, hx, hy, grab);
            }
            lb += b.lb; bad += b.bad(); caught += b.caught; }
        LOGT("   the buffet: a hand that %s takes %.1f lb, %.1f green things, and is seen %.1f times", kind ? "looks" : "does not look", lb / N, bad / (float)N, caught / (float)N); check(kind ? caught <= N / 4 && lb / N > 15 : bad > N * 2 && caught > N * 2, "it pays to look");
    }
}
// The robbery: somebody who runs straight to the keys, and somebody who looks where the light is
static void wagonRobbery() {
    const int ALL = WgRob::COLS * WgRob::ROWS, KEY = WgRob::find('K'), DOOR = WgRob::find('D');
    for (auto& row : WR_MAP) check(strlen(row) == WgRob::COLS, "a row of the store");
    const auto reach = WgRob::way(WgRob::find('S')); check(reach[KEY] < WgRob::FAR_OFF && reach[DOOR] < WgRob::FAR_OFF, "one can get to the keys and to the door");
    for (int kind = 0; kind < 3; kind++) {                      // 2: does not move at all
        int out = 0, shot_ = 0; float secs = 0; const int N = 100;
        for (int i = 0; i < N; i++) {
            WgRob b(500 + i); PV d = { 0, 0 }; int f = 0;
            for (; b.state == WgRob::PLAYS && f < 60 * 120; f++) {
                if (kind < 2 && f % 6 == 0) {
                    const int here = WgRob::at(b.dad), goal = b.keys ? DOOR : KEY; std::vector<float> cost(ALL, 1), dist(ALL, 1e9f); std::vector<int> from(ALL, -1); std::vector<bool> done_(ALL);
                    if (kind) for (auto& m : b.man) {
                        const auto w = WgRob::way(WgRob::at(m.p));
                        for (int q = 0; q < ALL; q++) { if (WgRob::sees(m, WgRob::mid(q))) cost[q] += 40; if (w[q] < 6) cost[q] += (6 - w[q]) * 5.f; }
                    }
                    dist[here] = 0;
                    for (;;) { int q = -1; for (int k = 0; k < ALL; k++) if (!done_[k] && dist[k] < 1e8f && (q < 0 || dist[k] < dist[q])) q = k; if (q < 0) break; done_[q] = true; for (int n : WgRob::around(q)) if (dist[q] + cost[n] < dist[n]) { dist[n] = dist[q] + cost[n]; from[n] = q; } }
                    int q = goal; while (q != here && from[q] != here && from[q] >= 0) q = from[q];
                    if (kind && cost[q] > cost[here] + 8) { q = here; float least = cost[here]; for (int n : WgRob::around(here)) if (cost[n] < least) { least = cost[n]; q = n; } }   // rather wait, or go back
                    d = b.toward(WgRob::mid(q));
                }
                b.step(1 / 60.f, d.x, d.y); if (!WgRob::openAt(b.dad.x, b.dad.y)) { check(false, "Dad is in a shelf"); break; }
            }
            out += b.state == WgRob::AWAY; shot_ += b.state == WgRob::SHOT; if (b.state == WgRob::AWAY) secs += f / 60.f;
        }
        LOGT("   the robbery: somebody who %s gets out %d times of %d (after %.0f seconds), and is shot %d times", kind == 0 ? "runs" : kind == 1 ? "looks" : "stands still", out, N, secs / std::max(1, out), shot_);
        check(kind == 0 ? out < 60 && out > 3 : kind == 1 ? out > 65 : out == 0 && shot_ > 60, "it pays to stay out of the light");
    }
}
static void wagonTest() {
    const int was = GS.res; GS.res = NMODE - 1; frames(3); closeAll(); GS.binny = 1; wagonWords(); wagonTrips(); wagonBuffet(); wagonRobbery();
    WagonWin* w = (WagonWin*)openGame("wagon"); check(w != nullptr, "The Wagon Queen opens"); if (!w) return;
    auto pic = [&](const str& s) { frames(1); crop(("wagon_" + s).c_str(), w->at_.x, w->at_.y, WG_W * 2, WG_H * 2, 1); }; auto enter = [&] { frames(12); key(VK_RETURN); frames(1); }; auto type_ = [&](const str& s) { IN_.ch = s; frames(1); };
    frames(20); pic("title"); type_("2"); check(w->page == WagonWin::LEARN, "one can learn about the trip"); frames(4); pic("learn"); for (int i = 0; i < WG_NLEARN; i++) enter(); check(w->page == WagonWin::TITLE, "and goes back"); frames(9);
    { const int best = GS.wgBest; GS.wgBest = 5000; type_("3"); check(w->page == WagonWin::TOPTEN, "the top ten"); pic("top"); GS.wgBest = best; enter(); frames(9); type_("4"); check(WagonWin::mute() && w->page == WagonWin::TITLE, "the sound is off"); type_("4"); check(!WagonWin::mute(), "and on"); }
    frames(9); type_("1"); check(w->page == WagonWin::JOB, "first the job"); pic("job"); frames(10); type_("2"); check(w->page == WagonWin::NAMES && w->start_ == 1, "a substitute teacher"); type_("Zoe"); check(w->names[0] == "Zoe", "typing replaces the name"); pic("names"); for (int i = 0; i < 4; i++) { frames(9); key(VK_RETURN); frames(1); }
    check(w->page == WagonWin::SHOP && w->t.who[1].name == "Zoe", "then the shop"); WgTrip& t = w->t; const int had = t.cash; for (int i = 0; i < 9; i++) type_("1"); key(VK_LEFT); frames(1); check(t.owned(WS_GAS) == 40 && t.cash == had - 8 * t.price(WS_GAS), "one can put something back"); for (int i = 0; i < 6; i++) { type_("2"); type_("3"); if (i < 4) type_("4"); } type_("5"); pic("shop"); key(VK_SPACE); frames(2); check(w->page == WagonWin::LOADING, "then everything goes into the car"); frames(10); pic("loading"); crop("wagon_zoom_dad", w->at_.x + 440, w->at_.y + 200, 120, 120, 5); crop("wagon_zoom_neighbor", w->at_.x + 100, w->at_.y + 150, 180, 160, 4); frames(100); check(w->page == WagonWin::STOP, "then the driveway"); pic("stop0");
    // every page behind the menu
    w->to(WagonWin::FAMILY); t.who[2].ill = WI_DYSENTERY; t.who[3].hp = 25; pic("family"); w->to(WagonWin::PACE); pic("pace"); w->to(WagonWin::SUPPLIES); pic("supplies"); t.miles = 700; w->to(WagonWin::MAP); w->time = 0; pic("map"); t.miles = 0; w->to(WagonWin::STOP); t.who[2].ill = 0; t.who[3].hp = 100;
    // all the pictures of the stops, and the country in between
    // and four of them on each sheet, to show around
    const int PW = WG_W * 2, PH = WG_H * 2, GAP = 8, AW = PW * 2 + GAP, AH = PH * 2 + GAP; std::vector<u32> sheet((size_t)AW * AH);
    auto onSheet = [&](int i) {
        const int ox = i % 2 * (PW + GAP), oy = i / 2 % 2 * (PH + GAP);
        for (int y = 0; y < PH; y++) std::copy_n(&g_scr[(size_t)(w->at_.y + y) * SW + w->at_.x], PW, &sheet[(size_t)(oy + y) * AW + ox]);
        if (i % 4 == 3) writePng((L"test_results\\wagon_stops" + std::to_wstring(i / 4 + 1) + L".png").c_str(), sheet.data(), AW, AH);
    };
    const WgTrip keep = t; for (int i = 0; i < WG_NSTOP; i++) { t = keep; t.miles = (float)WG_STOPS[i].mile; t.here = i; t.hour = 13; w->time = 3.3f; WgNote n; n.kind = WgNote::STOP; n.stop = i; t.notes = { n }; w->to(WagonWin::NOTE); const double t0 = nowMs(); frames(1); const double ms = nowMs() - t0; check(ms < 60, "slow: the picture of a stop, " + num((int)ms) + " ms"); pic("at" + num(i)); onSheet(i); }
    t = keep; t.miles = 180; t.here = 1; w->ate = false; w->to(WagonWin::STOP); frames(1); pic("stop1"); w->tell(WG_STOPS[1].look); pic("look");
    static const int AT[] = { 90, 600, 1100, 1500, 1950, 700 }; for (int i = 0; i < 6; i++) { t = keep; t.here = -1; t.miles = (float)AT[i]; t.next = 4; t.hour = i == 5 ? 23 : i == 1 ? 20 : 12; w->to(WagonWin::ROAD); w->scroll = 1000.f + AT[i] * 7; frames(5); w->bark = { { "Are we there yet?", 2 + i % 3, 0 } }; pic("road" + num(i)); w->bark.clear(); }
    // a question, a stone, a death with its stone, the way back, and the end
    t = keep; t.here = -1; t.miles = 1400; t.next = 8; t.ask(&WG_EVENTS[0]); w->go(); pic("ask"); frames(10); type_("2"); check(w->page == WagonWin::RESULT, "an answer has a result"); pic("result"); t = keep; t.miles = 960; t.here = 5; t.next = 6; t.notes.clear(); t.leave(); w->go(); check(w->page == WagonWin::NOTE, "the water is in the way"); pic("ford"); frames(10); type_("1"); check(w->afloat, "into the water"); frames(40); pic("afloat"); t = keep; t.here = -1; t.miles = 580; t.next = 4; t.hurt(2, 200); w->go(); check(w->page == WagonWin::NOTE, "somebody has died"); pic("died"); enter(); check(w->page == WagonWin::EPITAPH, "and gets a stone"); type_("he had the window seat"); frames(3); pic("stone"); const size_t stones = GS.wgGraves.size(); enter(); check(GS.wgGraves.size() == stones + 1 && GS.wgGraves.back().line == "HE HAD THE WINDOW SEAT" && GS.wgGraves.back().mile == 580, "the stone stays");
    { WgTrip n; n.start(0, { "A", "B", "C", "D" }, GS.wgGraves, 9); n.miles = 570; n.next = 4; n.here = -1; n.gas = 30; n.snacks = 30; n.patience = 30; n.drive(); bool seen = false; for (auto& q : n.notes) seen |= q.kind == WgNote::STONE && q.stone.line == "HE HAD THE WINDOW SEAT"; check(seen, "the next family passes it"); }
    t = keep; t.here = -1; t.next = 7; t.miles = 1233; t.mood(-200); t.check_(); w->go(); frames(9); pic("turned"); enter(); check(w->page == WagonWin::EPITAPH && w->ofTrip, "a stone for the vacation"); enter(); check(w->page == WagonWin::POINTS && GS.wgGraves.back().name == "The Vacation", "not there yet"); pic("lost"); frames(40); bnQuiet();
    t = keep; t.miles = 1999; t.next = WG_NSTOP - 1; t.here = -1; t.hour = 12; const int wins = GS.wgWins; t.drive(); w->go();
    for (int i = 0; i < 6 && w->page == WagonWin::NOTE; i++) enter();   // somebody can fall ill in the very last hour
    check(w->page == WagonWin::THERE, "the picture of Gravyland"); pic("there"); enter(); check(w->page == WagonWin::POINTS && t.won && GS.wgWins == wins + 1 && GS.wgBest == t.score(), "Gravyland"); pic("won"); bnQuiet();
    // the buffet with the mouse
    t = keep; t.here = 1; w->ate = false; w->to(WagonWin::STOP); frames(6); type_("9"); check(w->page == WagonWin::BUFFET, "into the buffet"); frames(40); w->b->man = WgBuffet::LOOKS; w->b->wait = 9; pic("buffet_look"); w->b->man = WgBuffet::READS; w->b->wait = 99; int cap = 0; while (w->page == WagonWin::BUFFET && w->b->lb < 5 && cap++ < 300) { for (auto& q : w->b->v) if (!WG_FOODS[q.food].bad && q.x > 20 && q.x < WB_W - 20) { IN_.mx = w->at_.x + (int)(q.x + w->b->speed(q.row) / 30) * 2; IN_.my = w->at_.y + (w->b->rowY(q.row) - 8) * 2; break; } IN_.press = true; frames(1); if (w->b && w->b->lb > 2 && w->b->held >= 0 && cap > 0) { pic("buffet"); } } check(w->b && w->b->lb >= 5, "food can be grabbed"); if (w->b) w->b->t = 29.9f; IN_.press = false; frames(4); check(w->page == WagonWin::RESULT && t.snacks >= keep.snacks + 4, "and goes into the pockets"); pic("pockets"); IN_.mx = IN_.my = 5;
    // the robbery: it begins after one has arrived, with the keys and the door, and with the light
    auto store = [&] {
        t = keep; t.here = 1; t.next = 2; t.miles = 180; t.robAt = 1; t.notes.clear(); w->go(); check(w->page == WagonWin::HOLDUP && t.robAt < 0, "a robbery"); frames(12);
    };
    store(); pic("holdup"); enter(); check(w->page == WagonWin::ROBBERY, "it begins"); { const float x = w->rob->dad.x; HELD[VK_RIGHT] = true; frames(6); HELD[VK_RIGHT] = false; check(w->rob->dad.x > x + 8, "the right key walks"); }
    for (auto& m : w->rob->man) m.wait = 99;
    w->rob->dad = WgRob::mid(3 * WgRob::COLS + 5); w->rob->man[0].dx = -1; w->rob->man[0].dy = 0; pic("robbery"); crop("wagon_zoom_robbery", w->at_.x + 200, w->at_.y + 60, 260, 200, 3);
    w->rob->dad = WgRob::mid(WgRob::find('K')); frames(1); check(w->rob->keys, "the keys"); w->rob->dad = WgRob::mid(WgRob::find('D')); const float had2 = t.snacks; frames(2); check(w->page == WagonWin::RESULT && !t.over && t.snacks > had2 + 3, "out of the door"); pic("survived");
    store(); enter(); w->rob->man[1].p = { w->rob->dad.x + 40, w->rob->dad.y }; w->rob->man[1].dx = -1; w->rob->man[1].dy = 0; w->rob->man[1].wait = 9; frames(18); pic("spotted"); for (int i = 0; i < 120 && w->rob && w->rob->state != WgRob::SHOT; i++) frames(1); frames(5); pic("shot"); frames(40);
    check(w->page == WagonWin::NOTE && t.over && !t.alive() && !t.who[0].alive, "they do not like witnesses"); pic("quiet"); enter(); check(w->page == WagonWin::EPITAPH && w->ofTrip, "one stone for all of them"); pic("stone_rob"); enter(); check(w->page == WagonWin::POINTS && !t.won, "and it is over"); pic("lost_rob"); frames(40); bnQuiet();
    // the photo at The Hole, from every place
    for (int i = 0; i < WG_NEDGE; i++) {
        t = keep; t.here = WagonWin::HOLE; t.next = 8; t.miles = 1340; t.notes.clear(); w->posed = false; w->to(WagonWin::STOP); frames(6); if (!i) pic("stop7"); type_("8"); check(w->page == WagonWin::EDGE, "how close?"); w->sel = i; frames(6); pic("edge" + num(i)); const float mood = t.morale; type_(num(i + 1));
        if (i) { check(w->page == WagonWin::BEG && !t.over, "the family begs him"); frames(8); type_("1"); check(w->page == WagonWin::EDGE && w->sel == i && !w->posed, "he listens"); frames(8); type_(num(i + 1)); }
        for (int k = 0; k < (int)WG_BEG[i].size(); k++) { check(w->page == WagonWin::BEG && w->begged == k && hiWrap(w->plea, 34).size() <= 5, "and they beg again"); frames(8); pic("beg" + num(i) + num(k)); type_("2"); }
        if (i < WG_NEDGE - 1) { check(w->page == WagonWin::PHOTO && !t.over && t.morale != mood, "a photo"); frames(6); pic("photo" + num(i)); enter(); check(w->page == WagonWin::STOP && w->posed, "and back"); continue; }
        check(w->page == WagonWin::NOTE && t.over && !t.who[0].alive && t.alive() == 4, "Dad falls into the hole"); frames(12); pic("fall0"); frames(42); pic("fall1"); frames(50); pic("fall2"); enter(); check(w->page == WagonWin::EPITAPH, "a stone for Dad"); pic("stone_dad"); enter(); check(w->page == WagonWin::POINTS && !t.won, "game over"); frames(40); bnQuiet();
    }
    // a whole vacation, in the window, by somebody who presses Enter and 1
    w->begin(); w->leaveHome(); while (t.buy(WS_GAS) && t.owned(WS_GAS) < 55) {} for (int i = 0; i < 8; i++) { t.buy(WS_SNACKS); t.buy(WS_PATIENCE); } w->to(WagonWin::STOP); int steps = 0; u32 pages = 0;
    while (w->page != WagonWin::POINTS && steps++ < 30000) { pages |= 1u << w->page; if (w->page == WagonWin::BUFFET && w->b) w->b->t = 99; if (w->page == WagonWin::ROBBERY && w->rob) { w->rob->keys = true; w->rob->dad = WgRob::mid(WgRob::find('D')); } if (w->page == WagonWin::SHOP) key(VK_SPACE); else if (w->page == WagonWin::STOP) IN_.ch = "1"; else if (w->page != WagonWin::ROAD) key(VK_RETURN); frames(1); }
    LOGT("   a vacation with one finger: %.0f miles, %.0f seconds", t.miles, steps / 30.f); check(w->page == WagonWin::POINTS && pages >> WagonWin::ROAD & 1 && pages >> WagonWin::NOTE & 1, "it can be played to the end"); shot("wagon_desk");
    g_timing = true; { t = keep; t.here = -1; t.miles = 1100; t.next = 6; w->to(WagonWin::ROAD); double sum = 0; for (int i = 0; i < 60; i++) { const double t0 = nowMs(); T_ += 8; desktop(T_); sum += nowMs() - t0; } LOGT("painting The Wagon Queen %.2f ms", sum / 60); check(sum / 60 < 8, "slow: The Wagon Queen"); } g_timing = false; Sleep(60);
    closeAll(); for (int r = NMODE - 2; r >= 0; r--) { GS.res = r; frames(4); playGame("wagon"); frames(4); w = findW<WagonWin>(); check(w && w->x >= 0 && w->y >= 0 && w->x + w->w <= SW && w->y + w->h <= SH - BAR, "The Wagon Queen fits on the desktop"); closeAll(); } GS.res = was; frames(3);
}
