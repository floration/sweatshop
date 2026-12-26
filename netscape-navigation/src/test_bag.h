// test_bag.h - part of the self test: Face Baguette. The table at every size, games played by a bot, and the window by hand
#pragma once

static void bagBalance() {
    static const char* const NAMES[] = { "eyes", "nose", "mustache", "slings", "walls", "posts", "cheese", "cheese sets", "fed", "spat", "too fast", "lanes", "OUI", "tabac", "new cigarettes", "out of cigarettes", "launches","drains", "saved", "jobs", "extra balls", "tilts", "over", "rolls", "beret", "wire", "wire ends", "drops", "unrolls" };
    for (float skill : { .35f, 1.f }) {
        const int N = 60; double sum = 0, secs = 0; int n[E_ALL] = {}, stuck = 0, out = 0, rank = 0; float fast = 0; std::vector<long long> all;
        for (int i = 0; i < N; i++) {
            BagGame b(i * 7 + 3); b.start(); float hold = 0; int cap = 0;
            while (b.st != BagGame::OVER && cap++ < 60 * 1200) {
                bagBot(b, 1 / 60.f, hold, skill); b.step(1 / 60.f); fast = std::max(fast, hypotf(b.vx, b.vy)); for (auto& e : b.ev) n[e.what]++; b.ev.clear();
                if (b.st == BagGame::WIRE) continue; out += b.x < 0 || b.x > 20 || b.z < -.01f || b.z > 3 || b.y < 0 || b.y > 41 || b.x != b.x || (b.st == BagGame::PLAY && b.x > LANE_X + .3f && b.y > 12);
            }
            if (cap > 60 * 600) LOGT("   game %d takes %d s: fed %d times, ball at %.1f %.1f", i, cap / 60, b.fed, b.x, b.y);
            sum += (double)b.score; secs += cap / 60.; stuck += b.stuck; rank += b.rank; all.push_back(b.score);
        }
        std::sort(all.begin(), all.end()); str l; for (int i = 0; i < E_ALL; i++) { char q[64]; snprintf(q, 64, "%s %.1f, ", NAMES[i], n[i] / (double)N); l += q; }
        LOGT("Face Baguette, skill %.2f: %.0f points on average (%lld to %lld), %.0f s a game, rank %.1f, stuck %.2f, fastest %.0f, %d times out of the table\n   a game: %s", skill, sum / N, all[0], all.back(), secs / N, rank / (double)N, stuck / (double)N, fast, out, l.c_str());
        check(!out, "the ball stays on the table"); check(stuck / (double)N < 1.5, "the ball gets stuck: " + num(stuck)); if (skill == 1) { check(n[E_EYE] && n[E_NOSE] && n[E_STACHE] && n[E_SLING] && n[E_CHEESES] && n[E_FEED] && n[E_OUI] && n[E_SMOKE] && n[E_JOB] && n[E_EXTRA] && n[E_DECK] && n[E_WIRE], "everything on the table can be hit"); check(secs / N > 40, "a game lasts a while"); }
    }
    // the cork: how far each strength goes
    str l; for (float p : { .05f, .2f, .4f, .6f, .8f, 1.f }) { BagGame b(5); b.start(); b.pull = p; b.step(.2f); b.pull = p; b.letGo(); float top = 99; for (int i = 0; i < 240; i++) { b.step(1 / 60.f); top = std::min(top, b.y); } char q[48]; snprintf(q, 48, "%.2f to %.1f%s, ", p, top, b.st == BagGame::LANE ? " and back" : ""); l += q; } LOGT("the cork: %s", l.c_str());
    // straight up each ramp: how fast it has to be, and where it comes out
    for (int s = 0; s < 2; s++) {
        l.clear(); float need = 0;
        for (float v = 10; v < 56; v += 3) {
            BagGame b(5); b.start(); b.st = BagGame::PLAY; b.x = s ? 16.1f : 2.8f; b.y = 21.5f; b.vy = -v; bool got = false, end = false;
            for (int i = 0; i < 300 && !end; i++) { b.step(1 / 60.f); for (auto& e : b.ev) { got |= e.what == (s ? E_WIRE : E_DECK); end |= e.what == E_WIREEND; } b.ev.clear(); }
            if (got && need == 0) need = v; if (s && got) check(end && fabsf(b.x - 3.33f) < .9f && b.y > 27, "the wire ends in the left lane");
        }
        LOGT("the %s ramp needs a speed of %.0f", s ? "right" : "left", need); check(need > 15 && need < 45, "a baguette can shoot the ball up the ramp");
    }
    // a ball that falls on the mustache must not stay there
    { double sum = 0; float worst = 0; const int N = 400; Rng r(9);
      for (int i = 0; i < N; i++) {
          BagGame b(i + 1); b.start(); b.st = BagGame::PLAY; b.x = r.r(5.6f, bMir(5.6f)); b.y = 18.9f; if (fabsf(b.x - FACE_X) < 2.2f) b.y = 19.55f; b.vx = r.r(-6, 6); b.vy = r.r(0, 8); float t = 0;
          while (t < 9 && b.st == BagGame::PLAY && b.y > 16.2f && b.y < 21.6f && fabsf(b.x - FACE_X) < 5.2f) { b.step(1 / 240.f); t += 1 / 240.f; } sum += t; worst = std::max(worst, t);
      }
      LOGT("on the mustache for %.2f s on average, %.2f s at most", sum / N, worst); check(sum / N < .5 && worst < 2.5f, "the ball stays on the mustache"); }
    // the ball rolls down to a baguette, which moves a little later each time: what does it hit first?
    int shots[E_ALL] = {};
    for (int s = 0; s < 2; s++) for (float slow : { 1.f, 6.f }) {
        l.clear();
        for (int late = 0; late < 60; late++) {
            BagGame b(5); b.start(); b.st = BagGame::PLAY; b.saver = 0; b.x = s ? bMir(5.0f) : 5.0f; b.y = 33.2f; b.vx = (s ? -1 : 1) * slow; b.vy = 2; char got = '.'; bool shot_ = false;
            for (int i = 0; i < 960 && got == '.'; i++) {
                b.flip[s] = i >= late * 5; b.step(1 / 480.f); shot_ |= b.y < 30; if (shot_ && b.y > 33) break;
                for (auto& e : b.ev) { const char* k = e.what == E_DECK ? "D" : e.what == E_WIRE ? "W" : e.what == E_FEED || e.what == E_TOOFAST ? "m" : e.what == E_NOSE ? "n" : e.what == E_EYE ? "e" : e.what == E_STACHE ? "s" : e.what == E_CHEESE ? "c" : e.what == E_TABAC ? "t" : nullptr; if (k && shot_ && got == '.') { got = *k; shots[e.what]++; } }
                b.ev.clear();
            }
            l += got;
        }
        LOGT("shots of the %s baguette, speed %.0f: %s", s ? "right" : "left", slow, l.c_str());
    }
    check(shots[E_DECK] >= 3 && shots[E_WIRE] >= 3, "both ramps can be aimed at: " + num(shots[E_DECK]) + ", " + num(shots[E_WIRE]));
    l.clear(); int into[4] = {}; l.clear(); for (int i = 40; i <= 100; i += 2) { BagGame b(5); b.start(); b.pull = i / 100.f; b.letGo(); int k = 3; for (int f = 0; f < 200 && k == 3; f++) { b.step(1 / 60.f); for (int q = 0; q < 3; q++) if (b.lane[q]) k = q; } into[k]++; l += "OUI-"[k]; } LOGT("the cork from 40 to 100 percent goes through %s", l.c_str()); check(into[0] && into[1] && into[2], "a careful shot reaches every letter");
}
static void bagTest() {
    bagBalance(); const int was = GS.res; GS.binny = 1; for (auto& w : WINS) w->dead = true; frames(2); bnQuiet();
    for (int r = NMODE - 1; r >= 0; r--) {
        GS.res = r; frames(4); for (auto& i : icons()) if (!strcmp(i.m, "baguette")) i.f(); frames(3); BagWin* w = findW<BagWin>(); check(w != nullptr, "Face Baguette opens"); if (!w) return;
        const str n = "bag_" + num(MODES[r].w); if (r == NMODE - 1) shot("bag_load"); while (!w->art->ok) Sleep(10); LOGT("Face Baguette at %d: %d x %d, painted in %.1f s", SW, w->w, w->h, w->art->ms / 1000);
        check(SW == MODES[r].w && w->x >= 0 && w->y >= 0 && w->x + w->w <= SW && w->y + w->h <= SH - BAR, "it fits on the desktop"); IN_.mx = 5; IN_.my = 5; frames(40); shot((n + "_title").c_str()); crop((n + "_sign").c_str(), w->x + 4 + w->VW + 10, w->y + 44 + 9, w->art->tw, w->art->th, 3);
        crop((n + "_big").c_str(), w->x + 4, w->y + 44, w->VW, w->VH * 2 / 3, 2);
        crop((n + "_belt").c_str(), w->x + 4 + w->VW / 7, w->y + 44 + w->VH * 5 / 6, w->VW * 5 / 7, w->VH / 6, 3);
        crop((n + "_ramps").c_str(), w->x + 4 + w->VW / 7, w->y + 44 + w->VH / 7, w->VW * 5 / 7, w->VH / 4, 3);
        writePng(L"test_results\\" + widen(n) + L"_table.png", w->art->base.c.data(), w->VW, w->VH);
        key(VK_RETURN); frames(2); check(w->b.st == BagGame::LANE, "Enter starts it"); HELD[VK_SPACE] = true; frames(26); check(w->b.pull > .7f, "Space pulls the cork"); if (r == 0) shot((n + "_cork").c_str()); HELD[VK_SPACE] = false; frames(1); check(w->b.vy < -20, "and shoots"); frames(20); shot((n + "_play").c_str());
        if (r == NMODE - 1) {
            BagGame& b = w->b; HELD[VK_LEFT] = true; frames(6); check(b.ang[0] < 0 && b.ang[1] > 0, "the left key moves the left baguette"); HELD[VK_LEFT] = false; HELD[VK_RIGHT] = true; frames(6); check(b.ang[1] < 0 && b.ang[0] > 0, "the right one the right"); HELD[VK_RIGHT] = false;
            b.x = 9.3f; b.y = 33; b.vx = b.vy = 0; b.st = BagGame::PLAY; HELD[VK_LEFT] = HELD[VK_RIGHT] = true; b.down[0] = b.down[2] = true; b.lane[1] = true; b.cig = 3; b.rank = 4; b.mult = 3; b.lit[G_EYEL] = b.lit[G_NOSE] = b.lit[G_SLINGR] = 9; b.whip[0] = .33f; b.saver = 0; frames(4); shot("bag_busy"); HELD[VK_LEFT] = HELD[VK_RIGHT] = false;
            for (float& q : b.lit) q = 0; b.st = BagGame::PLAY; b.cig = CIGS - 1; b.noCig = true; b.x = MOUTH_AT.x; b.y = MOUTH_AT.y - .2f; b.vx = 0; b.vy = 2; b.eatPause = 0; frames(4); check(b.st == BagGame::EATEN, "the mouth eats the ball"); shot("bag_eaten"); frames(60);
            // on both wires, and on the beret
            for (int s = 0; s < 3; s++) {
                b.cig = 1; b.noCig = false; b.balls = 3; b.eatPause = 9; if (s < 2) b.mount(s, 12, 0), b.ws = bWire(s).all * (s ? .35f : .42f); else { b.st = BagGame::PLAY; b.x = 8.6f; b.y = 8.6f; b.z = DECK_Z; b.vx = 3; b.vy = 0; } frames(1);
                crop(("bag_wire" + num(s)).c_str(), w->x + 4 + w->VW / 10, w->y + 44, w->VW * 8 / 10, w->VH * 2 / 3, 2); if (!s) shot("bag_wire");
            }
            b.st = BagGame::PLAY; b.x = 4.6f; b.y = 17.2f; b.z = 0; b.vx = -8; b.vy = -12; b.whip[0] = .36f; b.whip[1] = .10f; frames(1);
            check(b.stachePic(0) == 2, "the mustache unrolls"); crop("bag_whip", w->x + 4 + w->VW / 10, w->y + 44, w->VW * 8 / 10, w->VH * 2 / 3, 2);
            g_timing = true; { double sum = 0; for (int i = 0; i < 100; i++) { const double a = nowMs(); T_ += 8; desktop(T_); sum += nowMs() - a; } LOGT("painting Face Baguette %.2f ms", sum / 100); check(sum / 100 < 8, "slow: Face Baguette"); } g_timing = false; Sleep(60);
            b.st = BagGame::PLAY; b.x = 7; b.y = 26; b.vx = b.vy = 0; for (int i = 0; i < 5; i++) key(VK_UP); frames(1); check(b.tilt, "pushing him too often is a tilt");
            Win* o = showW<MouseWin>(); frames(3); const float y0 = b.y; frames(10); check(b.y == y0, "it waits while another window is in front"); shot("bag_pause"); o->dead = true; frames(2);
            b.balls = 1; b.extra = 0; b.saver = 0; b.score = 123456; b.st = BagGame::PLAY; b.x = 9.3f; b.y = 39; b.vy = 5; frames(150); check(b.st == BagGame::OVER && GS.bagTop >= 123456, "the last ball ends it, and the best score is kept"); shot("bag_over");
        }
        w->dead = true; frames(2); bnQuiet();
    }
    GS.res = was; frames(3); memset(HELD, 0, sizeof HELD);
}
