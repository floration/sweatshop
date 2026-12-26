// test_bios.h - part of the self test: the setup program behind F1, and turning the computer off. "bios" in obj\autotest: only these.
// Pictures: bios_*.png, bye_*.png, and with "bios" also bye_tube_*.png, how it looks on the television
#pragma once

static void screenPic(const char* n) { writePng(L"test_results\\" + widen(n) + L".png", g_scr.data(), SW, SH); }
static void biosTest() {
    const float bx = BN.x, by = BN.y;                      // the screen changes its size a few times. Binny goes back to where he was, or he stands in front of the next test
    const auto was = GS.bios; const int res = GS.res, vol = GS.vol, speed = GS.speed, binny = GS.binny, shift = g_clockShift;
    auto run = [](double ms) { for (double t = 0; t < ms; t += 20) desktop(T_ += 20); };
    auto press = [](int k) { IN_.keys.push_back(k); desktop(T_ += 20); };
    auto start = [&] { g_boot = g_now = T_ += 20; }; auto change = [&](int downs, int rights) { while (downs--) press(VK_DOWN); while (rights--) press(VK_RIGHT); };
    start(); run(2900); screenPic("bios_post");
    press(VK_F1); check(SETUP.on && SW == 640 && g_cursor == CU_NONE, "F1 opens the setup"); run(400); screenPic("bios_main");
    static const char* const N[] = { "standard", "features", "heat", "health", "disks" };
    for (int i = 0; i < 5; i++) { press(VK_RETURN); check(SETUP.page == i + 1, "a page of the setup"); run(i == 4 ? 4200 : 60); screenPic((str("bios_") + N[i]).c_str()); for (auto& r : SETUP.rows()) { check(35 + (int)(r.v ? r.opts[*r.v] : r.fixed).size() < 78 && (int)strlen(r.help) < 76, str("fits: ") + r.name); for (auto& o : r.opts) check(35 + (int)o.size() < 78, "fits: " + o); } press(VK_ESCAPE); press(VK_DOWN); }
    check(SETUP.item == 0, "around and around"); press(VK_RETURN); change(0, 3); change(2, 1); press(VK_ESCAPE);            // three hours later, the next size
    press(VK_DOWN); press(VK_RETURN); change(0, 1); change(1, 2); change(1, 1); change(1, 1); press(VK_ESCAPE);            // everything on
    press(VK_DOWN); press(VK_RETURN); while (SETUP.d.b.cpu != BIOS_NCPU - 1) press(VK_RIGHT); screenPic("bios_hot"); press(VK_ESCAPE);
    check(GS.bios.quick == was.quick && g_clockShift == shift, "nothing counts before it is saved");
    press(VK_RIGHT); check(SETUP.item >= Setup::LEFT, "the right column"); SETUP.item = 6; press(VK_RETURN); IN_.ch = "hello"; desktop(T_ += 20); check(SETUP.typed == "hello", "a password can be typed"); screenPic("bios_password"); press(VK_RETURN); check(SETUP.ask == Setup::REMARK, "a remark"); press(VK_RETURN);
    press(VK_F10); check(SETUP.ask == Setup::SAVE, "F10"); screenPic("bios_save"); press('N'); check(SETUP.on, "no"); press(VK_F10); press('Y');
    check(!SETUP.on && GS.bios.quick != was.quick && GS.res == (res + 1) % NMODE && SW == MODES[GS.res].w && dayWrap(g_clockShift - shift) == 3 * 3600, "saved");
    check(booting() && g_now - g_boot < 100, "the computer starts again"); run(1150); screenPic("bios_post2");
    IN_.press = true; desktop(T_ += 20); IN_.keys.push_back(VK_F1); desktop(T_ += 20); check(SETUP.on, "F1 also works while the door is shown"); press(VK_ESCAPE); press('Y'); check(!SETUP.on, "out without saving");
    int n = 0; for (; n < 1000 && booting(); n++) desktop(T_ += 20); LOGT("after the setup the computer needs %.1f s to the desktop", n * .02);
    check(n < 1000, "and it gets to the desktop");
    GS.bios = was; GS.res = res; GS.vol = vol; GS.speed = speed; GS.binny = binny; g_clockShift = shift; g_boot = -99999; setMode(res); BN.x = bx; BN.y = by; frames(3);
}
static void byeTest(HINSTANCE hi, bool tube) {
    for (auto& w : WINS) w->dead = true; frames(2); GS.binny = 1;
    showW<ChatWin>(); frames(1); showW<FilesWin>(); frames(1); showW<SetWin>()->mini = true; frames(1); playGame("apple"); frames(1); showW<NoteWin>(); IN_.mx = 420; IN_.my = 300; frames(20);
    const int all = (int)WINS.size(); check(all == 5, "five windows"); int left = all, shots = 0; bool one = true, glass = true, seen = false; double last = 0, words = 0, off = 0, end = 0; const double t0 = T_;
    quitAll(); quitAll();
    for (int i = 0; i < 2000 && !g_exit; i++) {
        IN_.press = i % 7 == 0; IN_.keys.push_back(VK_RETURN); desktop(T_ += 20);    // somebody is impatient
        const int n = (int)WINS.size();
        if (n != left) { one &= n == left - 1; left = n; last = T_; if (shots++ == 1 || !n) screenPic(n ? "bye_closing" : "bye_empty"); }
        if (BYE.step < BYE.WORDS) glass &= g_cursor == CU_WAIT; else if (!seen) { seen = true; words = T_; screenPic("bye_words"); }
        if (wentOff() && !off) { off = T_; check(tvOff(), "the monitor is off"); }
        end = T_;
    }
    LOGT("turning it off: %d windows closed after %.1f s, the words %.0f ms later, off after %.1f s more, the end %.1f s after that", all, (last - t0) / 1000, words - last, (off - words) / 1000, (end - off) / 1000);
    check(!left && one && glass, "the windows close one after the other, with an hourglass"); check(fabs(words - last - BYE_QUIET) < 60, "half a second of nothing"); check(g_exit && off > words && end > off, "and it ends"); check(SW == 640, "the words have their own size");
    const Px o = g_scr; g_exit = false; BYE = {}; POWER.on = true; POWER.at = -1e9; POWER.heat = POWER.level = 1; g_speakers = true;
    if (tube) {
        WNDCLASSW wc = {}; wc.lpfnWndProc = DefWindowProcW; wc.hInstance = hi; wc.lpszClassName = L"doorways97_test"; RegisterClassW(&wc);
        vkrInit(hi, CreateWindowW(L"doorways97_test", L"", WS_OVERLAPPEDWINDOW, 0, 0, 1280, 960, 0, 0, hi, 0)); g_crt = true; g_crtMask = 1; g_crtQual = 3; g_crtNow = 100;
        savePart("bye_tube_words", tv(o, 1707, 960, 60), 1707, 0, 0, 1707, 960, 1); SETUP.open(); SETUP.draw(); savePart("bye_tube_bios", tv(g_scr, 1707, 960, 60), 1707, 0, 0, 1707, 960, 1); SETUP.on = false; g_crtNow = -1;
    }
    setMode(GS.res); frames(3);
}
