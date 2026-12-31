// test_mong.h - part of the self test: Mong. Word mong: people of different skill play it, then the window is played to both of its ends.
#pragma once

static void mongPlayers() {
    static const MongHand WHO[] = { { "somebody's aunt", .36f, .060f, 9 }, { "a normal player", .29f, .045f, 7 }, { "a good one", .25f, .034f, 5 }, { "the best in town", .21f, .026f, 4 } };
    for (float grow : { MongGame::GROW - .0015f, MongGame::GROW, MongGame::GROW + .0015f }) for (auto& p : WHO) {
        const int N = 400; std::vector<int> left; for (int i = 0; i < N; i++) left.push_back(p.play(100 + i, grow)); std::sort(left.begin(), left.end()); const int won = (int)std::count(left.begin(), left.end(), 0);
        LOGT("Mong at %.4f: %-17s has %3d cool left on average, %3d in the best of ten games, and wins %d of %d", grow, p.name, left[N / 2], left[N / 10], won, N);
        if (grow == MongGame::GROW) { if (&p == WHO + 1) check(!won && left[N / 2] < 85, "a normal player gets somewhere, but does not win"); if (&p == WHO + 3) check(won > 0 && won < N / 10, "it can be won, but hardly ever"); }
    }
    LOGT("Mong: %.2f s from side to side at the start, %.2f s at the end", 320 / MongGame::V0, 320 / (MongGame::V0 * powf(MongGame::GROW, 199)));
}
static void mongTest() {
    mongPlayers(); const int top = GS.mongTop, wins = GS.mongWon, res = GS.res; GS.mongTop = GS.mongWon = 0;
    for (auto* rows : { MG_HEAD, MG_KO }) for (int i = 0; i < MG_FH; i++) check((int)strlen(rows[i]) == (rows == MG_HEAD ? MG_FW : MG_KW), "row " + num(i) + " of a head is as wide as the others"); for (auto* r : MG_YOU) check(strlen(r) == MG_YW, "so are yours");
    {   // all the faces on one sheet
        const int VW = MongWin::VW, VH = MongWin::VH, W = VW * 3, H = VH * 2; std::vector<u32> b((size_t)W * H, 0x202020), one((size_t)VW * VH); Surf s = { one.data(), VW, VH, { 0, 0, VW, VH } }, *was = SF;
        for (int f = 0; f < 6; f++) { SF = &s; fillB(0, 0, VW, VH, 0); if (f < 5) MongWin::him(f, 0); else for (int k = 0; k < 6; k++) MongWin::small_(k / 2, k & 1, 30 + k % 3 * 200, 20 + k / 3 * 190, 12); SF = was; for (int y = 0; y < VH; y++) std::copy_n(&one[(size_t)y * VW], VW, &b[(size_t)(f / 3 * VH + y) * W + f % 3 * VW]); } writePng(L"test_results\\mong_faces.png", b.data(), W, H);
    }
    for (int r = 0; r < NMODE; r++) {
        GS.res = r; frames(4); closeAll(); auto* w = (MongWin*)openGame("mong"); check(w && w->x >= 0 && w->y >= 0 && w->x + w->w <= SW && w->y + w->h <= SH - BAR, "Mong fits on the desktop"); if (!w) return; if (r < NMODE - 1) continue;
        auto pic = [&](const char* n) { frames(1); crop(n, w->at_.x, w->at_.y, MongWin::VW, MongWin::VH, 1); }; auto toBall = [&](float off = 0) { IN_.mx = w->at_.x + 100; IN_.my = w->at_.y + MongWin::BAR_H + (int)(w->g->vx < 0 ? w->g->landing() + off : 187.f); };
        frames(30); pic("mong_intro1"); frames(41); pic("mong_intro2"); frames(20); pic("mong_intro3"); key(VK_SPACE); frames(2); check(w->page == MongWin::GAME && w->g->st == MongGame::SERVE, "any key starts it");
        // the head stays in the picture, wherever the mouse is
        for (int to : { -5000, 0, SH - 1, 5000 }) { IN_.mx = w->at_.x + 50; IN_.my = to; frames(1); const float p = w->g->py; check(p >= MongGame::PH / 2.f && p <= MongGame::H - MongGame::PH / 2.f, "no head outside of the window"); if (to == SH - 1) pic("mong_low"); }
        bool seen[MG_FACES] = {}, shown[4] = {}; int n = 0; float was = 0; bool slower = false; for (; n < 60000 && w->g->st < MongGame::LOST; n++) {
            toBall((n / 7 % 5 - 2) * 8.f); frames(1, 1 / 60.f); seen[w->face_] = true; slower |= w->g->speed < was; was = w->g->speed; const int f = w->face_; if (w->g->st == MongGame::PLAY && w->faceT > .1f && w->faceT < .22f && f != MG_IDLE && !shown[f] && w->g->cool < 97 - 28 * f) { shown[f] = true; static const char* const P[] = { "", "mong_hit", "mong_shock", "mong_angry" }; pic(P[f]); } check(g_cursor == CU_NONE || w->g->st >= MongGame::LOST || !w->at_.in(IN_.mx, IN_.my), "no pointer in the way"); }
        check(w->g->st == MongGame::WON && w->g->cool == 0 && GS.mongWon == 1 && GS.mongTop == 100, "100 answers win it"); check(seen[0] && seen[1] && seen[2] && seen[3], "he makes all of his faces"); check(!slower, "every bounce is faster"); LOGT("Mong: won after %.0f s", n / 60.f); frames(20); pic("mong_won"); frames(8); shot("mong_desk");
        frames(30); IN_.press = true; IN_.mx = w->at_.x + 100; IN_.my = w->at_.y + 200; frames(2); check(w->g->st == MongGame::SERVE && w->g->cool == 100, "again"); IN_.my = w->at_.y + 40; frames(200); check(w->g->st == MongGame::LOST || w->g->cool < 100, "it goes on"); for (int i = 0; i < 3000 && w->g->st != MongGame::LOST; i++) { IN_.my = w->at_.y + (w->g->landing() > 187 ? 30 : 380); frames(1); } check(w->g->st == MongGame::LOST, "one that is missed ends it"); frames(35); pic("mong_lost");
        frames(10); key(VK_RETURN); frames(3); key('P'); frames(2); const float held = w->g->t; check(w->paused, "P pauses"); frames(20); check(w->g->t == held, "and nothing moves"); pic("mong_paused"); key('P'); frames(2); check(!w->paused, "and goes on");
        MENU.open = true; const float m0 = w->g->t; frames(5); check(w->g->t == m0, "a menu stops it"); MENU.open = false;
    }
    closeAll(); GS.mongTop = top; GS.mongWon = wins; GS.res = res; frames(3);
}
