// fonttests.h - part of the self test: every screen with words on it in every font, and a few ways to dress them.
#pragma once

static void fontTests(Renderer& R, Game& G) {
    FrameDesc fd; const float dt = 1.0f / 60; char nm[40]; G.botOn = true; const Settings keep = G.set; G.buildLevel(0); G.lv = 0; G.goTitle();
    for (int f = 0; f < NFONT; f++) for (int c = 33; c < 127; c++) if (fonts()[f].g[c].fill.empty()) LOG("  %s has nothing inside for '%c'", fonts()[f].name, c);
    auto play = [&](float until) { for (int i = 0; i < 60 * 60 && G.jumpT < until && (G.ph == P_LEDGE || G.ph == P_FREE); i++) { Input b = G.botInput(); G.update(dt, b); G.render(fd, dt); if (i % 60 == 0) pump(); } };
    auto each = [&](const char* what) { for (int f = 0; f < NFONT; f++) { G.set.type.font = f; snprintf(nm, sizeof nm, "f_%s_%d", what, f); shot(R, G, fd, nm); LOG("  %s: %d vertices of text", nm, (int)fd.txt.size()); } G.set.type = Type(); };
    each("title"); G.menu = MN_TEXT; each("menu"); G.menu = MN_SETTINGS; each("settings"); G.menu = MN_MAIN;
    G.startJump(); for (int i = 0; i < 20; i++) G.render(fd, dt); G.set.hints = true; each("edge"); G.set.hints = false;
    play(16); each("hud"); G.physShow = true; each("phys"); G.physShow = false; G.menu = MN_TEXT; each("pause"); G.menu = MN_NONE;
    const Type T[6] = { { 1, 6, 16, 9, 1, 1, 0 }, { 2, 4, 9, 0, 2, 2, 0 }, { 3, 8, 0, 14, 2, 2, 1 }, { 4, 12, 14, 0, 0, 0, 1 }, { 5, 19, 15, -1, 0, 0, 0 }, { 3, -1, -1, 0, 1, 2, 0 } };
    for (int i = 0; i < 6; i++) { G.set.type = T[i]; snprintf(nm, sizeof nm, "f_dress_%d", i); shot(R, G, fd, nm); } G.set.type = Type();
    for (int i = 0; i < 60 * 240 && G.ph != P_RESULTS; i++) { Input b = G.botInput(); G.update(dt, b); G.render(fd, dt); if (i % 60 == 0) pump(); } Input none; memset(&none, 0, sizeof none); for (int i = 0; i < 60 * 8; i++) G.update(dt, none); each("results");
    G.goTitle(); G.menu = MN_TEXT; for (int i = 0; i < 6; i++) { G.set.type = T[i]; snprintf(nm, sizeof nm, "f_logo_%d", i); shot(R, G, fd, nm); }
    // the menu itself: every row to the right all the way round comes back to where it was
    G.set.type = Type(); for (int row = 0; row < 7; row++) { G.textSel = row; int n = row == 0 ? NFONT : row < 3 || row == 6 ? NPAINT + 1 : row == 5 ? Type::FAT + 1 : 2 * Type::FAR_ + 1; for (int i = 0; i < n; i++) { Input in; memset(&in, 0, sizeof in); in.right = true; G.updateMenu(in); } const Type a = G.set.type, b; if (memcmp(&a, &b, sizeof a)) LOG("  ROW %d DOES NOT COME BACK", row); G.set.type = Type(); }
    G.menu = MN_MAIN; G.openText(); G.toggleOptions(); LOG("  F1 in the text menu goes back to %d (%d)", (int)G.menu, (int)MN_MAIN); 
    // the same in a full HD window
    RECT rc = { 0, 0, 1920, 1080 }; AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE); SetWindowPos(g_wnd, 0, 0, 0, rc.right - rc.left, rc.bottom - rc.top, SWP_NOZORDER | SWP_NOACTIVATE); for (int i = 0; i < 6; i++) { pump(); G.render(fd, dt); R.draw(fd); }
    LOG("  in a bigger window: %d x %d, one is %d", R.W, R.H, R.scale); G.menu = MN_MAIN; each("hd_title"); G.menu = MN_OPT; G.optSel = 1; each("hd_options"); G.menu = MN_TEXT; each("hd_menu"); G.startJump(); play(12); each("hd_hud"); G.set = keep;
}
