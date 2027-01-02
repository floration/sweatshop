#pragma once
// The hotkeys and the settings, and their two menus. Part of main.cpp. Everything one can do in a match is an action with up to two keys,
// buttons of the mouse or ways to turn its wheel. They are kept in moles_settings.txt next to the exe, one thing per line.
enum { A_LEFT, A_RIGHT, A_JUMP, A_EAT, A_SHOOT, A_WEAPON, A_NEXT = A_WEAPON + WEAPONS, A_PREV, A_SCORE, ACTS };
static const char* const ACT_NAME[ACTS] = { "Left", "Right", "Jump", "Eat", "Shoot", "Shotgun", "Rocket", "Grenade", "Railgun", "Laser", "Next weapon", "Previous weapon", "Score" };
static const char* const ACT_ID[ACTS] = { "left", "right", "jump", "eat", "shoot", "weapon1", "weapon2", "weapon3", "weapon4", "weapon5", "next", "previous", "score" };   // in the file
enum { K_WHEELUP = 256, K_WHEELDOWN };   // after the codes of Windows, in which the buttons of the mouse are keys too
static const int KEY0[ACTS][2] = { { 'A', VK_LEFT }, { 'D', VK_RIGHT }, { 'W', VK_UP }, { VK_RBUTTON, VK_SPACE }, { VK_LBUTTON, 0 }, { '1', 0 }, { '2', 0 }, { '3', 0 }, { '4', 0 }, { '5', 0 }, { K_WHEELDOWN, 0 }, { K_WHEELUP, 0 }, { VK_TAB, 0 } };
static int g_keys[ACTS][2]; static int g_bind = -1;   // g_bind: waiting for a key for this action * 2 + which of the two
static bool g_clickOld = false;   // the button that is being held closed a menu, and must not fire the weapon as well
static void keysReset() { memcpy(g_keys, KEY0, sizeof KEY0); }
static bool mouseKey(int k) { return k == VK_LBUTTON || k == VK_RBUTTON || k == VK_MBUTTON || k == VK_XBUTTON1 || k == VK_XBUTTON2; }
static bool usable(int k) { return k && !(g_clickOld && mouseKey(k)); }
static bool held(int a) { for (int k : g_keys[a]) if (k < 256 && usable(k) && g_down[k]) return true; return false; }
static int pressed(int a) { int n = 0; for (int k : g_keys[a]) if (usable(k)) n += k == K_WHEELUP ? tmax(0, -g_wheel) : k == K_WHEELDOWN ? tmax(0, g_wheel) : (int)g_hit[k]; return n; }   // how often since the last frame
static std::string keyName(int k) {
    static const struct { int k; const char* s; } N[] = { { VK_LBUTTON, "Left mouse" }, { VK_RBUTTON, "Right mouse" }, { VK_MBUTTON, "Middle mouse" }, { VK_XBUTTON1, "Mouse 4" }, { VK_XBUTTON2, "Mouse 5" }, { K_WHEELUP, "Wheel up" }, { K_WHEELDOWN, "Wheel down" }, { VK_SPACE, "Space" }, { VK_TAB, "Tab" }, { VK_RETURN, "Enter" }, { VK_SHIFT, "Shift" }, { VK_CONTROL, "Ctrl" }, { VK_CAPITAL, "Caps Lock" }, { VK_LEFT, "Left arrow" }, { VK_RIGHT, "Right arrow" }, { VK_UP, "Up arrow" }, { VK_DOWN, "Down arrow" },
        { VK_PRIOR, "Page up" }, { VK_NEXT, "Page down" }, { VK_HOME, "Home" }, { VK_END, "End" }, { VK_INSERT, "Insert" }, { VK_PAUSE, "Pause" }, { VK_SCROLL, "Scroll Lock" }, { VK_NUMLOCK, "Num Lock" }, { VK_MULTIPLY, "Num *" }, { VK_ADD, "Num +" }, { VK_SUBTRACT, "Num -" }, { VK_DECIMAL, "Num ." }, { VK_DIVIDE, "Num /" } };
    if (!k) return "-"; for (auto& n : N) if (n.k == k) return n.s; if (k >= VK_NUMPAD0 && k <= VK_NUMPAD9) return fmt("Num %d", k - VK_NUMPAD0); if (k >= VK_F1 && k <= VK_F24) return fmt("F%d", k - VK_F1 + 1);
    u32 c = MapVirtualKeyA(k, 2) & 0x7FFFFFFF; return c > 32 && c < 127 ? std::string(1, (char)c) : fmt("Key %d", k);   // 2: the letter that is on it
}
static std::string keysOf(int a) { std::string s; for (int k : g_keys[a]) if (k) s += (s.empty() ? "" : ", ") + keyName(k); return s.empty() ? "-" : s; }
static void bindKey(int slot, int k) {   // takes it away from whatever it did before
    if (k) for (auto& a : g_keys) for (int& o : a) if (o == k) o = 0; g_keys[slot / 2][slot % 2] = k;
}
static std::string g_setPath;
static void settings(bool save) {
    if (g_setPath.empty()) return; FILE* f = fopen(g_setPath.c_str(), save ? "wb" : "rb"); if (!f) return;
    if (save) { fprintf(f, "vsync %d\nmusic %d\nsound %d\n", (int)V.vsync, (int)(A.music * 100 + .5f), (int)(A.sound * 100 + .5f)); fprintf(f, "style %s\n", STYLE_ID[g_style]); for (int a = 0; a < ACTS; a++) fprintf(f, "%s %d %d\n", ACT_ID[a], g_keys[a][0], g_keys[a][1]); }
    else { char l[128], id[32]; while (fgets(l, sizeof l, f)) { char word[32]; if (sscanf(l, "style %31s", word) == 1) { for (int i = 0; i < STYLES; i++) if (!strcmp(word, STYLE_ID[i])) g_style = i; continue; } int a = 0, b = 0, n = sscanf(l, "%31s %d %d", id, &a, &b); if (n < 2) continue; if (!strcmp(id, "vsync")) V.vsync = a != 0; if (!strcmp(id, "music")) A.music = tclamp(a, 0, 100) / 100.f; if (!strcmp(id, "sound")) A.sound = tclamp(a, 0, 100) / 100.f; auto ok = [](int k) { return k > 0 && k <= K_WHEELDOWN && k != VK_ESCAPE && k != VK_F11 ? k : 0; }; for (int i = 0; i < ACTS; i++) if (n == 3 && !strcmp(id, ACT_ID[i])) { g_keys[i][0] = ok(a); g_keys[i][1] = ok(b); } } }
    fclose(f);
}
static void closeMenu() { g_bind = -1; g_drag = -1; g_field = -1; settings(true); netSettings(true); g_mode = g_back2; }
static void openMenu(int m) { g_back2 = g_mode; g_mode = m; g_bind = -1; g_field = -1; }
static void panel(const char* title) { barBox(110, 8, W - 220, 344); textC(W / 2, 18, title, TK(7), 2); }
static void drawKeys(float time) {
    panel("Hotkeys"); if (g_bind >= 0) {   // the next key it is, whatever it is
        int k = 0; if (g_wheel) k = g_wheel < 0 ? K_WHEELUP : K_WHEELDOWN; for (int i = 1; i < 256 && !k; i++) if (g_hit[i] && i != VK_ESCAPE && i != VK_F11) k = i; if (k) { bindKey(g_bind, k == VK_DELETE || k == VK_BACK ? 0 : k); g_bind = -1; g_lmbHit = false; sfx(S_CLICK); settings(true); } }
    int y = 44; for (int a = 0; a < ACTS; a++, y += 19) { text(136, y + 4, ACT_NAME[a], TK(7)); for (int i = 0; i < 2; i++) { bool on = g_bind == a * 2 + i; if (buttonAt(276 + i * 118, y, 112, on ? fmodf(time, .8f) < .5f ? "Press a key" : "" : keyName(g_keys[a][i]).c_str(), 18)) g_bind = a * 2 + i; } }
    textC(W / 2, 297, g_bind >= 0 ? "Esc leaves it as it is, Delete clears it" : "Click one to change it. Esc and F11 stay what they are", TK(6));
    if (buttonAt(W / 2 - 148, 318, 144, "Back to the defaults")) { keysReset(); g_bind = -1; settings(true); } if (buttonAt(W / 2 + 4, 318, 144, "Back")) closeMenu();
}
static void drawSettings(float time) {
    panel("Settings"); { const bool away = g_lmbHit; text(160, 45, "Name", TK(7)); typeField(0, 290, 38, 190, g_selfName, "Your name", time); if (away && g_lmbHit) g_field = -1; }   // the name counts from the next game on
    text(160, 71, "Centipede", TK(7)); const int pick = (int)buttonAt(454, 64, 26, ">") - (int)buttonAt(290, 64, 26, "<"); uiDraw(UI_PLATE, 318, 64, 134, 22); textC(385, 71, STYLE[g_style], UI_TEXT); if (pick) { g_style = (g_style + STYLES + pick) % STYLES; settings(true); }
    // what that looks like, in your color, walking on the spot
    { Crawler b = {}; b.gait = 1; b.walk = time * 50; for (int i = 0; i < SEGS; i++) { float x = i * SEG; b.s[i] = { 362 - x, 272 + sinf(x * .075f - time * 1.5f) * 2.6f * tmin(1.f, x / 20), 0, 0, 0, -1, 1 }; } g_hue = HUE_PAL[g_self]; drawBody(g_style, b, 0, 0, false, sinf(time * .8f) * .25f, 0, 0, 0, 0, fmodf(time, 3.2f) < .1f, false, time); g_hue = SPIDER_PAL; }
    textC(W / 2, 226, "Everybody in the match sees you like this", TK(6)); text(160, 97, "Vsync", TK(7)); if (buttonAt(290, 90, 190, V.vsync ? "On" : "Off")) { V.vsync = !V.vsync; V.redo = true; settings(true); }
    auto line = [](int id, int y, const char* s, volatile float& v) { float n = v * 100; text(160, y - 5, s, TK(7)); if (slider(id, 290, y, 150, n, 100, SPIDER_PAL[10])) v = n / 100; text(452, y - 5, fmt("%d%%", (int)(n + .5f)).c_str(), TK(7)); };
    line(50, 130, "Music", A.music); line(51, 160, "Sound", A.sound); static bool was = false; bool now = g_drag == 51; if (was && !now) sfx(S_BOOM, .7f); was = now;   // to hear how loud that is
    textC(W / 2, 200, V.vsync ? "Without vsync the picture is a little more direct, but can tear" : V.tear || !V.ok ? "Pictures are shown at once, and can tear" : "This PC can't show pictures without vsync", TK(6)); if (button(318, "Back")) closeMenu();
}
