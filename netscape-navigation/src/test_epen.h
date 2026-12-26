// test_epen.h - part of the self test: Epenstein3D. Many houses are built and walked through, everybody is looked at up close, and the window is tried at every size
#pragma once

static void epenRules() {
    const int N = 150; int rooms = 0, doors = 0, people = 0, bad = 0, r0 = 999, d0 = 999; for (int s = 1; s <= N; s++) {
        EpGame g(s); const auto d = g.h.steps((int)g.x, (int)g.y); rooms += (int)g.h.rooms.size(); doors += (int)g.h.doors.size(); people += (int)g.who.size(); { int seen_ = 0; for (auto& w : g.who) seen_ |= 1 << w.kind; bad += (seen_ >> EpGame::SERVANTS) != (1 << EpGame::MODELS) - 1; } r0 = std::min(r0, (int)g.h.rooms.size()); d0 = std::min(d0, (int)g.h.doors.size());
        for (auto& q : g.h.rooms) for (int y = q.y; y < q.y + q.h; y++) for (int x = q.x; x < q.x + q.w; x++) if (!g.h.block[EpHouse::at(x, y)] && d[EpHouse::at(x, y)] < 0) bad++; for (auto& o : g.h.doors) bad += d[EpHouse::at(o.x, o.y)] < 0; for (auto& o : g.oil) bad += d[EpHouse::at((int)o.x, (int)o.y)] < 0;
    }
    LOGT("Epenstein3D: a house has %.0f rooms (at least %d), %.0f doors (at least %d), %.0f people", rooms / (float)N, r0, doors / (float)N, d0, people / (float)N); check(!bad, "every corner of every house can be reached, and every model is in it"); check(r0 >= 60 && d0 >= 70, "the house is huge");
    int found = 0, stuck = 0; float secs = 0, par = 0, most = 0; const int M = 40; for (int s = 1; s <= M; s++) {
        EpGame g(s * 7); EpBot b; int in = 0; while (!g.found && g.clock < 240) { b.drive(g, 1 / 30.f); g.step(1 / 30.f); g.ev.clear(); in += g.h.solid((int)g.x, (int)g.y) || g.x != g.x; for (auto& w : g.who) in += g.h.solid((int)w.x, (int)w.y); }
        stuck += in; if (g.found) { found++; secs += (float)g.clock; par += g.par; most = std::max(most, (float)g.clock / g.par); } else LOGT("   house %d: lost at %.1f %.1f", s * 7, g.x, g.y);
    }
    LOGT("Epenstein3D: %d of %d find the bottle when they know where it is, after %.0f s (par %.0f, at worst %.2f of it)", found, M, secs / std::max(1, found), par / std::max(1, found), most); check(found == M, "the bottle can always be found"); check(!stuck, "nobody is inside of a wall"); check(most < 1, "par is possible");
}
static void epenCast(const EpArt& A) {                       // everybody from five sides, then what stands around
    const int n = 104, W = n * 15, H = n * (EpArt::WHO + 2); std::vector<u32> b((size_t)W * H); Surf s = { b.data(), W, H, { 0, 0, W, H } }, *o = SF; SF = &s; fillB(0, 0, W, H, 0x707070);
    for (int i = 0; i < EpArt::WHO; i++) for (int d = 0; d < EpArt::DIRS; d++) for (int k = 0; k < EpArt::STEPS; k++) RoomWin::stamp(A.who[i][d][k], (d * 3 + k) * n, i * n);
    for (int i = 0; i < EP_PROPS; i++) RoomWin::stamp(A.prop[i], i * n, EpArt::WHO * n); for (int i = 0; i < EP_OILS; i++) RoomWin::stamp(A.oil[i], (i + 6) * n, EpArt::WHO * n); for (int i = 0; i < 4; i++) RoomWin::stamp(A.face_[i], i * n, (EpArt::WHO + 1) * n); RoomWin::stamp(A.held, 5 * n, H - A.held.n);
    SF = o; writePng(L"test_results\\epen_cast.png", b.data(), W, H);
    const int TW = ET * ET_COUNT, Z = 2; std::vector<u32> t((size_t)TW * ET * 2 * Z * Z); for (int y = 0; y < ET * 2 * Z; y++) for (int x = 0; x < TW * Z; x++) t[(size_t)y * TW * Z + x] = A.walls.t[x / Z / ET][y / Z / ET][(size_t)(y / Z % ET) * ET + x / Z % ET]; writePng(L"test_results\\epen_walls.png", t.data(), TW * Z, ET * 2 * Z);
}
// the title once more, three times as large, to see whether hands are hands; and the hand of the player
static void epenClose(const EpArt& A) {
    std::atomic<int> done{ 0 }; const int H = 990; BShot s; EpTitle(A.words, H * 4 / 3, H).make(s, done); writePng(L"test_results\\epen_large.png", s.c.data(), s.w, s.h);
    auto cut = [&](const wchar_t* f, float u0, float v0, float u1, float v1) { const int x0 = (int)(u0 * s.w), y0 = (int)(v0 * s.h), w = (int)((u1 - u0) * s.w), h = (int)((v1 - v0) * s.h); std::vector<u32> b((size_t)w * h); for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) b[(size_t)y * w + x] = s.c[(size_t)(y0 + y) * s.w + x0 + x]; writePng(f, b.data(), w, h); }; cut(L"test_results\\epen_host.png", 0, .30f, .34f, 1); cut(L"test_results\\epen_lady.png", .48f, .40f, .72f, .95f);
    { const int N = 440; std::vector<u32> b((size_t)N * N * 3, 0x606060); for (int i = 0; i < 3; i++) { const EpFace e = { i == 2 ? 0.f : (float)i, i == 2 ? .30f : .42f, i == 2 }; const HvSpr q = hvSprite(N, [e](V3 p) { return epHead(p, e); }, { i == 1 ? -.75f : 0.f, -1, .02f }, { 0, 0, 1 }, { 0, 0, .02f }, 1.22f, [](int m, V3 p, V3 n) { return epSkin(m, p, n, nullptr); }, 2); for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) if (q.c[(size_t)y * N + x] >> 24) b[(size_t)y * N * 3 + i * N + x] = q.c[(size_t)y * N + x] & 0xFFFFFF; } writePng(L"test_results\\epen_face.png", b.data(), N * 3, N); }
    {   // the ten with a name, large, from the front and from the side
        const int N = 380, from = EpArt::WHO - EP_NAMED; for (int half = 0; half < 2; half++) { std::vector<u32> b((size_t)N * N * 10, 0x707070); for (int i = 0; i < 10; i++) { const EpLook* L = &EP_CAST[from + half * 5 + i % 5]; const EpBody m{ *L, .4f }; const float a = i < 5 ? .25f : 2.2f; const HvSpr q = hvSprite(N, [&](V3 p) { return m.map(p); }, { sinf(a), -cosf(a), .05f }, { 0, 0, 1 }, { 0, 0, EpArt::TALL / 2 - .02f }, EpArt::TALL, [L](int k, V3 p, V3 n) { return epSkin(k, p, n, L); }, 2); for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) if (q.c[(size_t)y * N + x] >> 24) b[((size_t)(i / 5) * N + y) * N * 5 + (i % 5) * N + x] = q.c[(size_t)y * N + x] & 0xFFFFFF; } writePng(half ? L"test_results\\epen_models2.png" : L"test_results\\epen_models1.png", b.data(), N * 5, N * 2); }
    }
    const HvSpr q = hvSprite(500, epHeld, { -.10f, 1, .62f }, { 0, 0, 1 }, EP_HELD_MID, EP_HELD_SIZE, [](int m, V3 p, V3 n) { return epSkin(m, p, n, nullptr); }, 2); std::vector<u32> b((size_t)500 * 500); for (size_t i = 0; i < b.size(); i++) b[i] = q.c[i] >> 24 ? q.c[i] & 0xFFFFFF : 0x606060; writePng(L"test_results\\epen_held.png", b.data(), 500, 500);
}
static void epenTest() {
    const int was = GS.res; GS.binny = 1; for (auto& w : WINS) w->dead = true; frames(2); bnQuiet();
    for (int r = NMODE - 1; r >= 0; r--) {
        GS.res = r; frames(4); for (auto& i : icons()) if (!strcmp(i.m, "epen")) i.f(); frames(3); EpWin* w = findW<EpWin>(); check(w != nullptr, "Epenstein3D opens"); if (!w) return;
        const str n = "epen_" + num(MODES[r].w); if (r == NMODE - 1) shot("epen_load"); while (!w->art->ok) Sleep(10); LOGT("Epenstein3D at %d: %d x %d, painted in %.1f s, steps %d of %d", SW, w->w, w->h, w->art->ms / 1000, (int)w->art->done, w->art->all);
        check(w->art->done == w->art->all, "the progress bar ends at the end"); check(SW == MODES[r].w && w->x >= 0 && w->y >= 0 && w->x + w->w <= SW && w->y + w->h <= SH - BAR, "it fits on the desktop"); IN_.mx = IN_.my = 5; auto pic = [&](const str& s) { frames(1); crop(s.c_str(), w->x + 4, w->y + 44, w->VW, w->VH, 1); }; frames(4); pic(n + "_title");
        if (r == NMODE - 1) { epenRules(); epenCast(*w->art); epenClose(*w->art); }
        key(VK_RETURN); frames(12); if (r == NMODE - 1) pic("epen_fizz"); frames(40); check(w->page == EpWin::STORY, "Enter shows the story"); pic(n + "_story"); key(VK_RETURN); frames(60); check(w->page == EpWin::GAME, "and then it starts"); w->begin(5); frames(60); pic(n + "_play");
        EpGame& b = *w->g; const float a0 = b.yaw; HELD[VK_LEFT] = true; frames(10); check(b.yaw < a0 - .4f, "the left key turns left"); HELD[VK_LEFT] = false; const float xa = b.x, ya = b.y; HELD[VK_UP] = true; frames(8); check(hypotf(b.x - xa, b.y - ya) > .2f, "the up key walks"); HELD[VK_UP] = false;
        // in front of a door, of a servant and of a model
        { const EpDoor& d = b.h.doors[3]; b.x = d.x + .5f - (d.tall ? 1.3f : 0); b.y = d.y + .5f - (d.tall ? 0 : 1.3f); b.yaw = d.tall ? 0 : PI_ / 2; b.vx = b.vy = b.turn = 0; frames(1); if (r == NMODE - 1) pic("epen_shut"); key(VK_SPACE); frames(2); check(d.opening && b.opened == 1, "Space opens the door"); frames(9); pic(n + "_door"); frames(14); if (r == NMODE - 1) pic("epen_open"); }
        for (int m = 0; m < 2; m++) for (size_t i = 0; i < b.who.size(); i++) { EpWho& q = b.who[i]; if ((q.kind >= EpGame::SERVANTS) != (m == 1)) continue; const EpRoom& R = b.h.rooms[q.room]; if (R.w < 5 || R.h < 5) continue; if (m) q.kind = EpArt::WHO - EP_NAMED + r * 3; q.x = R.x + R.w * .5f + 1; q.y = R.y + R.h * .5f - 1; b.x = q.x - 1.3f; b.y = q.y + .2f; b.yaw = -.1f; b.vx = b.vy = b.turn = 0; q.wait = 9; key(VK_SPACE); frames(3); check(!w->by.empty() && w->sayT > 0, "they answer"); pic(n + (m ? "_model" : "_servant")); break; }
        if (r == NMODE - 1) {
            int k = 0; for (size_t i = 0; i < b.h.rooms.size() && k < 8; i += 6) { const EpRoom& R = b.h.rooms[i]; b.x = R.x + .5f; b.y = R.y + R.h - .5f; while (b.shut((int)b.x, (int)b.y)) b.x += 1; b.yaw = R.hall && R.w > R.h ? 0 : -.75f; if (R.hall && R.h > R.w) b.yaw = -PI_ / 2; b.vx = b.vy = b.turn = 0; w->sayT = 0; pic("epen_room" + num(k++)); }
            { const EpBottle& o = b.oil[0]; const EpRoom& R = b.h.rooms[b.h.roomAt(o.x, o.y)]; const float cx = R.x + R.w / 2.f, cy = R.y + R.h / 2.f, l = std::max(.01f, hypotf(cx - o.x, cy - o.y)); b.x = o.x + (cx - o.x) / l * 1.2f; b.y = o.y + (cy - o.y) / l * 1.2f; b.yaw = atan2f(o.y - b.y, o.x - b.x); w->sayT = 0; pic("epen_bottle"); }
            g_timing = true; { double sum = 0; for (int i = 0; i < 100; i++) { const double a = nowMs(); T_ += 8; b.yaw += .05f; desktop(T_); sum += nowMs() - a; } LOGT("painting Epenstein3D %.2f ms", sum / 100); check(sum / 100 < 9, "slow: Epenstein3D"); } g_timing = false;
            Win* o = showW<MineWin>(); frames(3); const double c0 = b.clock; frames(10); check(b.clock == c0, "it waits while another window is in front"); shot("epen_pause"); o->dead = true; frames(2);
        }
        key(VK_CONTROL); frames(8); check(b.call > 0 && w->sayT > 0, "he calls somebody"); if (r == NMODE - 1) pic("epen_call");
        const int done = GS.epDone; b.clock = 84; for (auto& q : b.oil) if (q.kind == EP_BABY) { b.x = q.x; b.y = q.y; } frames(3); check(b.found && w->page == EpWin::TALLY && GS.epDone == done + 1 && GS.epBest > 0, "the bottle ends it, and the best time is kept"); frames(190); pic(n + "_tally"); key(VK_RETURN); frames(40); check(w->page == EpWin::TITLE, "and back to the title");
        w->dead = true; frames(2); bnQuiet();
    }
    GS.res = was; frames(3); memset(HELD, 0, sizeof HELD);
}
