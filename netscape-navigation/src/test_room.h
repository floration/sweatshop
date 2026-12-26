// test_room.h - part of the self test: Room. Somebody finds the exit from many places, nothing else reacts, and the window is tried at every size
#pragma once

static void roomRules(RoomLevel& L) {
    LOGT("the room: %d walls, %d boxes, %d obstacles", (int)L.quads.size(), (int)L.boxes.size(), (int)L.obs.size());
    const int N = 24; int out = 0; float secs = 0, first = 0;
    for (int s = 0; s < N; s++) {                            // the first time from the start, then from anywhere
        RoomGame g(&L); RmBot b; int wrong = 0; Rng r(s * 17 + 3); if (s) do { g.x = r.r(1, RX - 1); g.y = r.r(1, RY - 1); g.yaw = r.r(0, TAU); } while (L.room[L.cell(g.x, g.y)] < .5f || L.wet(g.x, g.y));
        g.z = L.floorAt(g.x, g.y, 1.3f); const float x = g.x, y = g.y;
        while (g.st == RoomGame::PLAY && g.clock < 60) { b.drive(g); g.step(1 / 30.f); g.ev.clear(); wrong += g.x != g.x || g.x < 0 || g.y < 0 || g.x > RX + 2 || g.y > RY; }
        check(!wrong, "it stays in the room"); if (g.st == RoomGame::AWAY) { out++; secs += g.clock; if (!s) first = g.clock; } else LOGT("   lost at %.1f %.1f %.1f, came from %.1f %.1f, door %.1f", g.x, g.y, g.z, x, y, g.door);
    }
    LOGT("Room: %d of %d leave, after %.1f s, from the start %.1f s (par %d)", out, N, out ? secs / out : 0, first, RoomWin::PAR); check(out == N, "the room can be left from everywhere"); check(first > 4 && first < RoomWin::PAR, "par is fair");
    // the use key does nothing anywhere, except at the exit
    int did = 0; const size_t quads = L.quads.size(); RoomGame g(&L); for (float y = 1; y < RY; y += 1) for (float x = 1; x < RX - 2.5f; x += 1) for (int a = 0; a < 4; a++) { g.x = x; g.y = y; g.z = L.floorAt(x, y, 1.3f); g.yaw = a * PI_ / 2; g.vx = g.vy = 0; g.use = true; g.ev.clear(); g.step(1 / 60.f); did += g.opening; }
    check(!did && L.quads.size() == quads && g.door == 0, "nothing but the exit does anything");
}
// the pictures, large: the chair all the way around, his face, the envelope
static void roomCast(const RmArt& A) {
    const int n = 112, W = n * RmArt::HEAT, H = n * 6; std::vector<u32> b((size_t)W * H); Surf s = { b.data(), W, H, { 0, 0, W, H } }, *o = SF; SF = &s; fillB(0, 0, W, H, 0x6C6858);
    auto put = [&](const HvSpr& q, int i, int j) { if (q.n > 0) RoomWin::stamp(q.n > n ? HooverWin::shrink(q, n) : q, i * n, j * n); };
    for (int d = 0; d < RmArt::DIRS; d++) put(A.chair[d], d, 0); for (int i = 0; i < RmArt::HEAT; i++) { for (int l = 0; l < RmArt::LOOKS; l++) put(A.face_[i][l], i, 1 + l); put(A.grin[i], i, 4); } put(A.envelope, 0, 5);
    SF = o; writePng(L"test_results\\room_cast.png", b.data(), W, H);
}
// the title once more, three times as large as the largest one, to see whether his hands are hands
static void roomClose(const RmArt& A) {
    std::atomic<int> done{ 0 }; const int H = 1020; BShot s; RmTitle{ A.words, H * 4 / 3, H, 30 }.make(s, done); auto cut = [&](const wchar_t* f, float u0, float v0, float u1, float v1) {
        const int x0 = (int)(u0 * s.w), y0 = (int)(v0 * s.h), w = (int)((u1 - u0) * s.w), h = (int)((v1 - v0) * s.h); std::vector<u32> b((size_t)w * h); for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) b[(size_t)y * w + x] = s.c[(size_t)(y0 + y) * s.w + x0 + x]; writePng(f, b.data(), w, h); };
    // and the empty chair, from the front, the side and behind
    const int n = 420; std::vector<u32> b((size_t)n * 3 * n); Surf q = { b.data(), n * 3, n, { 0, 0, n * 3, n } }, *was = SF; SF = &q; fillB(0, 0, n * 3, n, 0x807870);
    for (int i = 0; i < 3; i++) { const float a = -.6f + i * 1.25f; RoomWin::stamp(hvSprite(n, [](V3 p) { return rmChair(p); }, { sinf(a), -cosf(a), .32f }, { 0, 0, 1 }, { 0, 0, .45f }, 1.22f, [&](int m, V3 p, V3 nn) { return rmSkin(m, p, nn, &A.words, 0); }, 2), i * n, 0); }
    SF = was; writePng(L"test_results\\room_lawnchair.png", b.data(), n * 3, n);
    cut(L"test_results\\room_man.png", .12f, .14f, .72f, .97f); cut(L"test_results\\room_hands.png", .24f, .42f, .62f, .70f);
}
static void roomTest() {
    const int was = GS.res; GS.binny = 1; for (auto& w : WINS) w->dead = true; frames(2); bnQuiet();
    for (int r = NMODE - 1; r >= 0; r--) {
        GS.res = r; frames(4); for (auto& i : icons()) if (!strcmp(i.m, "room")) i.f(); frames(3); RoomWin* w = findW<RoomWin>(); check(w != nullptr, "Room opens"); if (!w) return;
        const str n = "room_" + num(MODES[r].w); if (r == NMODE - 1) shot("room_load"); while (!w->art->ok) Sleep(10); LOGT("Room at %d: %d x %d, painted in %.1f s, steps %d of %d", SW, w->w, w->h, w->art->ms / 1000, (int)w->art->done, w->art->all);
        check(w->art->done == w->art->all, "the progress bar ends at the end"); check(SW == MODES[r].w && w->x >= 0 && w->y >= 0 && w->x + w->w <= SW && w->y + w->h <= SH - BAR, "it fits on the desktop"); check(textW(w->printFace(), RM_PRINT) < w->VW, "the small print fits");
        IN_.mx = 5; IN_.my = 5; auto pic = [&](const str& s) { frames(1); crop(s.c_str(), w->x + 4, w->y + 44, w->VW, w->VH, 1); }; frames(4); pic(n + "_title");
        if (r == NMODE - 1) { roomRules(w->art->room); roomCast(*w->art); roomClose(*w->art); }
        key(VK_RETURN); frames(12); check(w->page == RoomWin::GAME && w->melt >= 0, "Enter starts it, the title melts away"); if (r == NMODE - 1) pic("room_melt"); frames(100); pic(n + "_play");
        RoomGame& b = *w->g; const float y0 = b.yaw; HELD[VK_LEFT] = true; frames(10); check(b.yaw > y0 + .4f, "the left key turns left"); HELD[VK_LEFT] = false;
        const float xa = b.x, ya = b.y; HELD[VK_UP] = true; frames(10); check(hypotf(b.x - xa, b.y - ya) > .3f, "the up key walks"); HELD[VK_UP] = false; key(VK_SPACE); frames(2); check(!b.opening && w->sayT > 0, "nothing happens here, and it says so");
        if (r == NMODE - 1) {
            struct At { const char* n; float x, y, a; }; static const At V[] = { { "start", 2, 2, 42 }, { "chair", 3.4f, 2.6f, 22 }, { "coffee", 11, 7, 35 }, { "stage", 17, 14.5f, 38 }, { "door", 26, 11, 0 }, { "south", 14.8f, 4, -90 }, { "north", 12, 17, 100 }, { "west", 8, 12, 178 }, { "back", 28, 3, 140 }, { "cartons", 6, 8, 160 } };
            for (auto& q : V) { b.x = q.x; b.y = q.y; b.z = b.L->floorAt(q.x, q.y, 1.3f); b.yaw = q.a * PI_ / 180; b.vx = b.vy = b.turn = 0; b.ev.clear(); w->sayT = 0; pic(str("room_") + q.n); }
            b.clock = 95; pic("room_late");
            g_timing = true; { double sum = 0; for (int i = 0; i < 100; i++) { const double a = nowMs(); T_ += 8; b.yaw += .05f; desktop(T_); sum += nowMs() - a; } LOGT("painting Room %.2f ms", sum / 100); check(sum / 100 < 9, "slow: Room"); } g_timing = false; Sleep(60);
            Win* o = showW<MineWin>(); frames(3); const double c0 = b.clock; frames(10); check(b.clock == c0, "it waits while another window is in front"); shot("room_pause"); o->dead = true; frames(2);
        }
        b.clock = 12; b.x = RX - 1; b.y = RoomLevel::DOOR_Y; b.z = 0; b.yaw = 0; b.vx = b.vy = b.turn = 0; const int done = GS.rmDone; frames(2); check(b.seen, "it says how the exit opens"); key(VK_SPACE); frames(50); check(b.opening && b.door >= 1, "the exit opens"); if (r == NMODE - 1) pic("room_open");
        HELD[VK_UP] = true; for (int i = 0; i < 90 && w->page == RoomWin::GAME; i++) frames(1); HELD[VK_UP] = false; check(w->page == RoomWin::TALLY && GS.rmDone == done + 1 && GS.rmBest > 0, "the exit ends it, and the best time is kept");
        frames(200); pic(n + "_tally"); key(VK_RETURN); frames(100); check(w->page == RoomWin::THANKS, "thank you for playing"); pic(n + "_thanks"); frames(20);
        IN_.mx = w->link.x + 20; IN_.my = w->link.y + 8; frames(1); check(g_cursor == CU_HAND, "the address is a link"); IN_.press = true; g_online = true; frames(2); Nav* v = findW<Nav>(); check(v && v->url() == gameUrl("room"), "it leads to the site of the game"); if (v) v->dead = true;
        g_online = false; IN_.mx = IN_.my = 5; w->dead = true; frames(2); bnQuiet();
    }
    GS.res = was; frames(3); memset(HELD, 0, sizeof HELD);
}
