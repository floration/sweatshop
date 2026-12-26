// test_room.h - part of the self test: Room. A patient bot leaves the room again and again, and the window is tried at every size
#pragma once

static void roomRules(RoomLevel& L) {
    LOGT("the room: %d walls, %d boxes, %d obstacles", (int)L.quads.size(), (int)L.boxes.size(), (int)L.obs.size());
    // everything stands on the floor, and nothing stands in something else
    RoomGame a(&L, 1, 2);
    for (auto& m : a.mobs) { V2 n; float d = 9; for (auto& o : L.obs) if (o.top > m.z + RSTEP) d = std::min(d, hvObDist(o, m.x, m.y, n)); check(d > RM_KIND[m.kind].r * .7f, str(RM_KIND[m.kind].name) + " stands in the wall at " + num((int)(m.x * 10)) + " " + num((int)(m.y * 10))); }
    for (auto& t : a.things) { V2 n; float d = 9; for (auto& o : L.obs) if (o.top > .1f && fabsf(o.top - t.z) > .05f && o.top != 1.2f && t.z < .5f) d = std::min(d, hvObDist(o, t.x, t.y, n)); check(d > .15f && !(L.wet(t.x, t.y) && t.z < -.1f), "an item is stuck at " + num((int)(t.x * 10)) + " " + num((int)(t.y * 10))); }
    int e[RE_ALL] = {};
    for (int skill = 0; skill < 3; skill++) {
        int out = 0, died = 0, lost = 0; float secs = 0, hp = 0; std::map<str, int> by;
        for (int s = 0; s < 8; s++) {
            RoomGame g(&L, s * 17 + 3, skill); RmBot b; int wrong = 0;
            while (g.st == RoomGame::PLAY && g.clock < 900) { b.drive(g, 1 / 30.f); g.step(1 / 30.f); for (auto& q : g.ev) e[q.what]++; g.ev.clear(); wrong += g.x != g.x || g.x < 0 || g.y < -2.4f || g.x > RX + 2 || g.y > RY; }
            check(!wrong, "it stays in the room"); if (g.st == RoomGame::AWAY) { out++; secs += g.clock; hp += g.hp; } else if (g.st == RoomGame::DEAD) { died++; by[g.killer]++; } else { lost++; LOGT("   lost at %.1f %.1f %.1f, key %d, door %.1f, hp %d, %d left, on the way to %.1f %.1f, %d steps", g.x, g.y, g.z, g.key, g.door, g.hp, g.total - g.kills, b.goalX, b.goalY, (int)b.path.size()); }
        }
        str who; for (auto& q : by) who += ", " + num(q.second) + " by " + q.first; LOGT("Room, skill %d: %d of 8 leave, after %.0f s with %.0f%% health; %d killed%s", skill, out, out ? secs / out : 0, out ? hp / out : 0, died, who.c_str()); check(!lost, "nobody gets lost"); check(out >= (skill == 0 ? 7 : skill == 1 ? 4 : 1), "the room can be left");
    }
    LOGT("   nails %d, staples %d, woken %d, broken %d, hurt %d, bulbs %d, hangers %d, bites %d, charges %d, booms %d, burnt %d", e[RE_NAIL], e[RE_STAPLE], e[RE_WAKE], e[RE_DEATH], e[RE_OUCH], e[RE_BULB], e[RE_HANGER], e[RE_BITE], e[RE_CHARGE], e[RE_BOOM], e[RE_BURN]);
    check(e[RE_BULB] && e[RE_HANGER] && e[RE_BITE] && e[RE_CHARGE] && e[RE_BOOM] && e[RE_SWING] >= 0, "all of the furniture does something");
}
// the cast, large: every pose from the front, then all the way around
static void roomCast(const RmArt& A) {
    const int n = 96, W = n * 13, H = n * (RM_KINDS + 1); std::vector<u32> b((size_t)W * H); Surf s = { b.data(), W, H, { 0, 0, W, H } }, *o = SF; SF = &s; fillB(0, 0, W, H, 0x6C6858);
    auto put = [&](const HvSpr& q, int i, int j) { if (q.n > 0) RoomWin::stamp(HooverWin::shrink(q, n), i * n, j * n); };
    for (int k = 0; k < RM_KINDS; k++) { for (int p = 0; p < 8; p++) put(A.mob[k][p][0], p, k); for (int d = 0; d < 5; d++) put(A.mob[k][RmArt::P_WALK1][d], 8 + d, k); }
    int i = 0; for (int k = 0; k < RI_ALL; k++) put(A.item[k], i++, RM_KINDS); put(A.keg, i++, RM_KINDS); put(A.gun[0], i++, RM_KINDS); put(A.gun[1], i++, RM_KINDS); put(A.bulb, i++, RM_KINDS); put(A.hanger[1], i++, RM_KINDS); put(A.envelope, i++, RM_KINDS);
    SF = o; writePng(L"test_results\\room_cast.png", b.data(), W, H);
}
static void roomTest() {
    const int was = GS.res; GS.binny = 1; for (auto& w : WINS) w->dead = true; frames(2); bnQuiet();
    for (int r = NMODE - 1; r >= 0; r--) {
        GS.res = r; frames(4); for (auto& i : icons()) if (!strcmp(i.m, "room")) i.f(); frames(3); RoomWin* w = findW<RoomWin>(); check(w != nullptr, "Room opens"); if (!w) return;
        const str n = "room_" + num(MODES[r].w); if (r == NMODE - 1) shot("room_load"); while (!w->art->ok) Sleep(10); LOGT("Room at %d: %d x %d, painted in %.1f s, steps %d of %d", SW, w->w, w->h, w->art->ms / 1000, (int)w->art->done, w->art->all);
        check(SW == MODES[r].w && w->x >= 0 && w->y >= 0 && w->x + w->w <= SW && w->y + w->h <= SH - BAR, "it fits on the desktop"); IN_.mx = 5; IN_.my = 5; auto pic = [&](const str& s) { frames(1); crop(s.c_str(), w->x + 4, w->y + 44, w->VW, w->VH, 1); }; frames(4); pic(n + "_title");
        key(VK_RETURN); frames(12); check(w->page == RoomWin::SKILL && w->melt >= 0, "the title melts away"); if (r == NMODE - 1) pic("room_melt"); frames(100); pic(n + "_skill");
        if (r == NMODE - 1) { roomRules(w->art->room); roomCast(*w->art); }
        w->skill = 1; key(VK_RETURN); frames(100); check(w->g && w->g->st == RoomGame::PLAY, "Enter starts it"); pic(n + "_play"); RoomGame& b = *w->g; const float y0 = b.yaw; HELD[VK_LEFT] = true; frames(10); check(b.yaw > y0 + .4f, "the left key turns left"); HELD[VK_LEFT] = false; const float xa = b.x, ya = b.y; HELD[VK_UP] = true; frames(10); check(hypotf(b.x - xa, b.y - ya) > .3f, "the up key walks"); HELD[VK_UP] = false; const int n0 = b.nails; HELD[VK_CONTROL] = true; frames(20); HELD[VK_CONTROL] = false; check(b.nails < n0, "Ctrl shoots");
        RmBot bot; for (int i = 0; i < 30 * 12; i++) { bot.drive(b, 1 / 30.f); b.step(1 / 30.f); } b.ev.clear(); w->sayT = 0; pic(n + "_busy");
        if (r == NMODE - 1) {
            struct At { const char* n; float x, y, a; }; static const At V[] = { { "start", 2, 2, 42 }, { "coffee", 11, 7, 35 }, { "stage", 17, 14.5f, 38 }, { "door", 26, 11, 0 }, { "south", 14.8f, 4, -90 }, { "north", 12, 17, 100 }, { "west", 8, 12, 178 }, { "wardrobe", 24.5f, 17.5f, 40 }, { "back", 28, 3, 140 }, { "cartons", 6, 8, 160 } };
            b.god = true; for (auto& q : V) { b.x = q.x; b.y = q.y; b.z = b.L->floorAt(q.x, q.y, 1.3f); b.yaw = q.a * PI_ / 180; b.vx = b.vy = b.turn = 0; for (auto& m : b.mobs) if (m.st != RmMob::DEAD) m.st = RmMob::ASLEEP; b.ev.clear(); b.red = b.gold = b.flash = 0; w->sayT = 0; pic(str("room_") + q.n); }
            // everybody in one picture, with something to shoot
            b.x = 3; b.y = 6; b.z = 0; b.yaw = 0; b.mobs.clear(); for (int k = 0; k < 4; k++) { RmMob m = {}; m.kind = k; m.x = 6.2f + k * .5f + (k > 1); m.y = 7.6f - k * 1.15f; m.yaw = PI_; m.hp = RM_KIND[k].hp; m.st = RmMob::PAIN; b.mobs.push_back(m); } b.shots = { { 5, 6.4f, 1.2f, -.1f, 0, 0, true, 0 }, { 4.8f, 5.2f, 1.2f, -.1f, 0, 0, false, 0 } }; b.stapler = true; b.staples = 12; b.gun = 1; b.key = true; b.hp = 63; b.flash = .2f; pic("room_all"); b.gun = 0; b.flash = .2f; b.hp = 18; b.red = .4f; pic("room_nails"); b.booms.push_back({ 7, 6, 0, .2f }); b.flash = b.red = 0; pic("room_boom");
            g_timing = true; { double sum = 0; for (int i = 0; i < 100; i++) { const double a = nowMs(); T_ += 8; b.yaw += .05f; desktop(T_); sum += nowMs() - a; } LOGT("painting Room %.2f ms", sum / 100); check(sum / 100 < 9, "slow: Room"); } g_timing = false; Sleep(60);
            Win* o = showW<MineWin>(); frames(3); const float c0 = b.clock; frames(10); check(b.clock == c0, "it waits while another window is in front"); shot("room_pause"); o->dead = true; frames(2);
            // the closet, a cheat, the end of somebody, and the way out
            b.mobs.clear(); b.x = 14.8f; b.y = 1.2f; b.yaw = -PI_ / 2; key(VK_SPACE); frames(70); check(b.secretOpen && b.secret >= 1, "the painting opens"); w->sayT = 0; pic("room_secret"); IN_.ch = "landlord"; b.key = false; frames(1); check(b.key, "the landlord has a key"); b.god = false; b.hp = 1; b.hurt(50, "the sofa"); frames(70); pic("room_dead"); check(b.st == RoomGame::DEAD, "one can die"); key(VK_RETURN); frames(100); check(w->g->st == RoomGame::PLAY && w->g->hp == 100, "and try again");
        }
        RoomGame& e = *w->g; e.mobs.clear(); e.key = true; e.x = RX - 1; e.y = 11; e.z = 0; e.yaw = 0; const int done = GS.rmDone; key(VK_SPACE); frames(50); if (r == NMODE - 1) pic("room_open"); HELD[VK_UP] = true; for (int i = 0; i < 90 && w->page == RoomWin::GAME; i++) frames(1); HELD[VK_UP] = false; check(w->page == RoomWin::TALLY && GS.rmDone == done + 1 && GS.rmBest > 0, "the exit ends it, and the best time is kept");
        frames(200); pic(n + "_tally"); key(VK_RETURN); frames(100); check(w->page == RoomWin::THANKS, "thank you for playing"); pic(n + "_thanks"); frames(20); IN_.mx = w->link.x + 20; IN_.my = w->link.y + 8; frames(1); check(g_cursor == CU_HAND, "the address is a link"); IN_.press = true; g_online = true; frames(2); Nav* v = findW<Nav>(); check(v && v->url() == gameUrl("room"), "it leads to the site of the game"); if (v) v->dead = true;
        g_online = false; IN_.mx = IN_.my = 5; w->dead = true; frames(2); bnQuiet();
    }
    GS.res = was; frames(3); memset(HELD, 0, sizeof HELD);
}
