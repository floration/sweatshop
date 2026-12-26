// test_mouse.h - part of the self test: the Mouse window of the Control Panel, and the pointer trails
#pragma once

static void mouseWindowTest() {
    const State keep = GS;
    // a pointer that goes round, then stands still. Returns how many dots of the desktop the trail covers
    auto wave = [](int len, const char* name) {
        closeAll(); GS.trails = len >= 0; GS.trailLen = std::max(0, len); frames(20);
        const Px before = g_scr;
        for (int i = 0; i < 30; i++) { IN_.mx = SW / 2 - 200 + i * 14; IN_.my = SH / 2 + (int)(70 * sinf(i * .22f)); frames(1); }
        auto changed = [&] { int n = 0; for (int i = (SH / 2 - 110) * SW; i < (SH / 2 + 110) * SW; i++) n += before[i] != g_scr[i]; return n; };   // not the task bar and what pops up there
        const int n = changed();
        const Px now = withPointer(g_scr, g_cursor, IN_.mx, IN_.my);
        if (name) writePng((L"test_results\\" + widen(name) + L".png").c_str(), now.data(), SW, SH);
        const int x = IN_.mx, y = IN_.my; for (int i = 0; i < 40; i++) { IN_.mx = x; IN_.my = y; frames(1); }
        check(!changed(), "the trail is gone when the mouse stands still");
        return n;
    };
    GS.binny = 0;
    for (int r = 0; r < NMODE; r++) {
        GS.res = r; closeAll(); frames(3); bnQuiet();
        const str size = num(SW);
        int was = wave(-1, nullptr); check(!was, "no trail when it is off");
        for (int i = 0; i < NTRAIL; i++) { const int n = wave(i, i == 0 || i == NTRAIL - 1 ? ("trail_" + size + "_" + num(i)).c_str() : nullptr); LOGT("trail %d at %s: %d dots", i, size.c_str(), n); check(n > was + 200, "every notch makes the trail longer"); was = n; }
        // the window
        closeAll(); GS.trails = 0; GS.trailLen = 2;
        MouseWin* w = showW<MouseWin>(); frames(2); const int x = w->x + 4 + 16, y = w->y + 24 + 186; const Box b = MouseWin::groove(x, y);
        check(w->y >= 0 && w->y + w->h <= SH - BAR, "the Mouse window fits at " + size);
        IN_.mx = IN_.my = 2; frames(1); crop(("mouse_" + size + "_off").c_str(), w->x, w->y, w->w, w->h, 1);
        IN_.mx = x + 6; IN_.my = y + 6; IN_.press = IN_.down = true; frames(1); IN_.down = false; frames(1); check(GS.trails == 1 && GS.trailLen == 2, "the check box turns it on");
        IN_.mx = b.x + b.w / 2; IN_.my = b.y + 8; IN_.press = IN_.down = true; frames(1); check(GS.trailLen == 2, "the middle is the middle");
        IN_.mx = b.x + b.w + 300; IN_.down = true; frames(1); check(GS.trailLen == NTRAIL - 1, "pulled to Long");
        IN_.mx = b.x - 300; IN_.down = true; frames(1); check(GS.trailLen == 0, "pulled to Short");
        IN_.mx = b.x + b.w - 4; IN_.down = true; frames(1); IN_.down = false; frames(1); IN_.mx = b.x; frames(1); check(GS.trailLen == NTRAIL - 1, "it stays where it was let go");
        IN_.mx = IN_.my = 2; frames(12); crop(("mouse_" + size + "_on").c_str(), w->x, w->y, w->w, w->h, 1);
    }
    closeAll(); GS = keep; frames(3);
}
