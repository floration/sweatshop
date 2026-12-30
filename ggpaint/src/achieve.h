#pragma once
// goochie: "add achievements in the window tabs, have achievement unlocked popups with the light yellow background like
// help popups ... the achievement icons should be 1bit monochrome".
// What you've done is counted in g_achS (state.h, saved in ggpaint.ini); every achievement here reads those counts.
// When one is reached it unlocks, and a light yellow "Achievement unlocked!" popup shows over the canvas for a few
// seconds (one at a time, queued). Achievements in the menu bar opens the list of them all, with your progress.
// Icons: 16 x 16, 1 bit ('#' on, '.' off), drawn in one colour (black, or grey while locked) at 2x.

typedef std::array<std::string, 16> AchIcon;
struct Achievement { std::string id, name, desc; AchIcon icon; std::function<int()> prog; std::function<int()> goal; };

static AchIcon achIcon(std::initializer_list<const char*> rows) { AchIcon a; int i = 0; for (const char* r : rows) if (i < 16) a[i++] = r; for (; i < 16; i++) a[i] = "................"; return a; }
// the palette icon with 1..5 bars under it (16 / 32 / 64 / 128 / 256 colours)
static AchIcon achPalette(int bars) {
    AchIcon a = achIcon({ "................", "....######......", "..##......##....", ".#..##......#...", ".#..##..##...#..", "#.......##...#..",
                          "#.##.........#..", "#.##.....##..#..", "#........##.#...", ".#....###..#....", ".#...#...##.....", "..###...........", "................" });
    std::string r = "................"; for (int b = 0; b < bars; b++) { r[1 + b * 3] = '#'; r[2 + b * 3] = '#'; }
    a[13] = r; a[14] = r;
    return a;
}

static int achN(const char* k) { auto it = g_achS.n.find(k); return it == g_achS.n.end() ? 0 : it->second; }
static const std::vector<Achievement>& achList() {
    static std::vector<Achievement> v;
    if (!v.empty()) return v;
    auto C = [](const char* k) { return [k]() { return achN(k); }; };
    auto G = [](int g) { return [g]() { return g; }; };
    v.push_back({ "first", "First Mark", "Put something on the canvas.", achIcon({ "................", ".............##.", "............#..#", "...........#..#.", "..........#..#..",
        ".........#..#...", "........#..#....", ".......#..#.....", "......#..#......", ".....#..#.......", "....####........", "....###.........", "....##..........", "................", "..#.#.#.#.#.#...", "................" }), C("strokes"), G(1) });
    v.push_back({ "strokes1000", "Prolific", "Make 1000 strokes, clicks and splats.", achIcon({ "................", "..##........##..", ".#..#......#..#.", "#....#....#....#", "......#..#......", ".......##.......",
        "................", "..##........##..", ".#..#......#..#.", "#....#....#....#", "......#..#......", ".......##.......", "................", "##############..", "................", "................" }), C("strokes"), G(1000) });
    v.push_back({ "tools20", "Toolbox Tourist", "Use 20 different tools.", achIcon({ "................", "......####......", ".....#....#.....", ".....#....#.....", "################", "#..............#",
        "#..............#", "#.....####.....#", "######....######", "#.....####.....#", "#..............#", "#..............#", "#..............#", "################", "................", "................" }),
        []() { return (int)g_achS.tools.size(); }, G(20) });
    v.push_back({ "alltools", "Jack of All Trades", "Use every single tool.", achIcon({ "##............##", "###..........###", ".###........###.", "..###......###..", "...###....###...", "....###..###....",
        ".....######.....", "......####......", "......####......", ".....######.....", "....###..###....", "...###....###...", "..###......###..", ".###........###.", "###..........###", "##............##" }),
        []() { return (int)g_achS.tools.size(); }, []() { return (int)toolButtons().size(); } });
    v.push_back({ "bomb1", "Kaboom", "Set off the bomb.", achIcon({ "..........#..#..", "...........##...", "..........#..#..", ".........#......", "......####......", "....########....",
        "...##########...", "..####..######..", "..###..#######..", "..#############.", "..############..", "..############..", "...##########...", "....########....", "......####......", "................" }), C("bombs"), G(1) });
    v.push_back({ "bomb50", "Demolition Expert", "Set off the bomb 50 times.", achIcon({ "#......#.......#", ".#.....#......#.", "..#....#.....#..", "...#...#....#...", "....#.###..#....", ".....#####.#....",
        "..############..", "....#######.....", "...#.#####.#....", "..#...###...#...", ".#.....#.....#..", "#......#......#.", ".......#........", "................", "##.##.##.##.##..", "................" }), C("bombs"), G(50) });
    const int TIERS[5] = { 16, 32, 64, 128, 256 }; const char* TN[5] = { "Crayon Box", "Paint Set", "Colourist", "Spectrum", "Every Colour Under the Sun" };
    for (int t = 0; t < 5; t++) { int goal = TIERS[t];
        v.push_back({ fmt("cols%d", goal), TN[t], fmt("Paint with %d different colours.", goal), achPalette(t + 1), []() { return (int)g_achS.cols.size(); }, [goal]() { return goal; } }); }
    v.push_back({ "pats", "Pattern Collector", "Paint with every pattern.", achIcon({ "################", "#.#.#.#.#.#.#.##", "##.#.#.#.#.#.#.#", "#.#.#.#.#.#.#.##", "##.#.#.#.#.#.#.#", "#.#.#.#.#.#.#.##",
        "##.#.#.#.#.#.#.#", "#.#.#.#.#.#.#.##", "##.#.#.#.#.#.#.#", "#.#.#.#.#.#.#.##", "##.#.#.#.#.#.#.#", "#.#.#.#.#.#.#.##", "##.#.#.#.#.#.#.#", "#.#.#.#.#.#.#.##", "##.#.#.#.#.#.#.#", "################" }),
        []() { return (int)g_achS.pats.size(); }, G(NPATTERNS - 1) });
    v.push_back({ "fx10", "Shader Curious", "Paint with 10 different shaders.", achIcon({ "................", ".......#........", ".......#........", "......###.......", "#....#####....#.", ".##..#####..##..",
        "...#########....", "....#######.....", "...#########....", ".##..#####..##..", "#....#####....#.", "......###.......", ".......#........", ".......#........", "................", "................" }),
        []() { return (int)g_achS.fxs.size(); }, G(10) });
    v.push_back({ "fxall", "Shader Sorcerer", "Paint with every shader.", achIcon({ "...#.......#....", "...#.......#....", ".#####...#####..", "...#.......#....", "...#..##...#....", "......##........",
        ".....####.......", "..##########....", ".....####.......", "......##........", "......##..#.....", "..........#.....", "...#....#####...", "...#......#.....", ".#####....#.....", "...#............" }),
        []() { return (int)g_achS.fxs.size(); }, G(FX_COUNT) });
    v.push_back({ "layers16", "Layer Cake", "Have 16 layers in one picture.", achIcon({ "................", ".......##.......", ".....##..##.....", "...##......##...", ".##..........##.", "...##......##...",
        ".#...##..##...#.", "..##...##...##..", "....##....##....", ".#....####....#.", "..##........##..", "....##....##....", "......####......", "................", "................", "................" }), C("maxlayers"), G(16) });
    v.push_back({ "undo100", "Second Thoughts", "Undo 100 times.", achIcon({ "................", "....#...........", "...##...........", "..#######.......", ".########.......", "..#######.##....",
        "...##.......#...", "....#........#..", ".............#..", ".............#..", ".............#..", "............#...", "..........##....", "...########.....", "................", "................" }), C("undos"), G(100) });
    v.push_back({ "save1", "Signed and Dated", "Save a picture.", achIcon({ "##############..", "#..#######..#.#.", "#..#######..#..#", "#..#######.....#", "#..............#", "#..............#",
        "#.############.#", "#.#..........#.#", "#.#.######...#.#", "#.#..........#.#", "#.#.#######..#.#", "#.#..........#.#", "#.############.#", "################", "................", "................" }), C("saves"), G(1) });
    v.push_back({ "gif1", "Moving Picture", "Save an animated GIF.", achIcon({ "################", "#.#.#.#.#.#.#.##", "################", "#..............#", "#.###.....###..#", "#.#.#.....#.#..#",
        "#.###.....###..#", "#..#.......#...#", "#.###.....###..#", "#..............#", "################", "#.#.#.#.#.#.#.##", "################", "................", "................", "................" }), C("gifs"), G(1) });
    v.push_back({ "dither1", "Old School", "Save a picture with a dither.", achIcon({ "################", "################", "#.##############", "##############.#", "#.#.###.#.###.#.", "#.#.#.#.#.#.#.#.",
        ".#.#.#.#.#.#.#.#", "#.#.#.#.#.#.#.#.", "#...#.#...#...#.", "..#.....#...#...", "#.......#.......", "....#.......#...", "................", "...#.......#....", "................", "................" }), C("dithers"), G(1) });
    v.push_back({ "trees25", "Arborist", "Plant 25 trees.", achIcon({ "......####......", "....########....", "...##########...", "..############..", "..############..", ".##############.",
        ".##############.", "..############..", "...####..####...", ".....######.....", ".......##.......", ".......##.......", ".......##.......", "......####......", "....########....", "................" }), C("trees"), G(25) });
    v.push_back({ "termites10", "Infestation", "Let 10 termite colonies loose.", achIcon({ "....#......#....", ".....#....#.....", "......####......", ".....######.....", "..#..######..#..", "...#.######.#...",
        "....########....", ".....######.....", "...#.######.#...", "..#..######..#..", ".....######.....", "...#.######.#...", "..#..######..#..", "......####......", ".......##.......", "................" }), C("colonies"), G(10) });
    v.push_back({ "pops10", "Party Pooper", "Pop 10 balloons.", achIcon({ "..#....#....#...", "...#...#...#....", "#...#.....#...#.", ".#...........#..", "......####......", ".....#....#.....",
        "####.#....#.####", ".....#....#.....", "......#..#......", ".......##.......", ".#.....#.....#..", "#......#......#.", ".......#........", "......#.........", ".......#........", "........#......." }), C("pops"), G(10) });
    v.push_back({ "exorcist", "Exorcist", "Draw with every sigil of the possessed marker.", achIcon({ "................", "................", "....########....", "..##........##..", ".#....####....#.", "#....######....#",
        "#...###..###...#", "#...###..###...#", "#....######....#", ".#....####....#.", "..##........##..", "....########....", "................", "................", "................", "................" }),
        []() { return (int)g_achS.poss.size(); }, G(6) });
    v.push_back({ "zoom", "Pixel Peeper", "Zoom all the way in.", achIcon({ "....#####.......", "..##.....##.....", ".#.........#....", ".#..#.#.#..#....", "#...........#...", "#...#.#.#...#...",
        "#...........#...", ".#..#.#.#..#....", ".#.........#....", "..##.....###....", "....#####.###...", "...........###..", "............###.", ".............###", "..............##", "................" }), C("zoommax"), G(1) });
    v.push_back({ "night", "Night Owl", "Paint between midnight and 4 am.", achIcon({ "................", ".....####.......", "...###.........#", "..###......#....", ".###............", ".###.....#......",
        "###.............", "###.............", "###.............", ".###...........#", ".####.........#.", "..#####.....##..", "...##########...", ".....######.....", "................", "................" }), C("night"), G(1) });
    v.push_back({ "dev", "Behind the Curtain", "Open Dev mode.", achIcon({ "................", "................", "....#......#....", "...#........#...", "..#..........#..", ".#....#..#....#.",
        "#....#....#....#", ".#....#..#....#.", "..#..........#..", "...#........#...", "....#......#....", "................", "......####......", "................", "................", "................" }), C("dev"), G(1) });
    return v;
}

// ---- counting ----
static bool g_achPopups = true;            // off during the self test, except where it tests them
static std::vector<int> g_achQueue; static double g_achShowStart = 0;
static const double ACH_SHOW = 5.0;        // seconds each popup stays
static void achCheck() {
    if (!g_achTrack || g_aiActing) return;
    bool any = false; auto& L = achList();
    for (int i = 0; i < (int)L.size(); i++) {
        if (g_achS.got.count(L[i].id) || L[i].prog() < L[i].goal()) continue;
        g_achS.got.insert(L[i].id); any = true;
        if (g_achPopups) g_achQueue.push_back(i);
    }
    if (any) saveConfig();
}
static void achAdd(const char* k, int d = 1) { if (!g_achTrack || g_aiActing) return; g_achS.n[k] += d; achCheck(); }
static void achMax(const char* k, int v) { if (!g_achTrack || g_aiActing) return; int& x = g_achS.n[k]; if (v > x) { x = v; achCheck(); } }
// a press on the canvas with the current tool: which tool, which colour / pattern / shader it paints with
static void achToolUsed(int tool, int mode, int btn) {
    if (!g_achTrack || g_aiActing) return;
    if (tool == T_POSSESSED) g_achS.poss.insert(g_possMode);
    if (tool == T_TREE) g_achS.n["trees"]++;
    if (tool == T_TERMITES) g_achS.n["colonies"]++;
    if (tool == T_BOMB) g_achS.n["bombs"]++;
    if (TOOL_ICONS[tool]) g_achS.tools.insert(tool * 4 + (tool == T_FIRE ? tclamp(mode, 0, 2) : 0));
    g_achS.n["strokes"]++;
    bool paints = tool != T_PICKER && tool != T_ZOOM && tool != T_RECTSEL && tool != T_FREESEL && tool != T_ELLSEL && tool != T_POLYSEL && tool != T_ERASER;
    if (paints) {
        u32 c = btn == 1 ? g_bg : g_fg; if (CA(c) && g_achS.cols.size() < 300) g_achS.cols.insert(c & 0xFFFFFF);   /* 256 is the top tier */
        if (g_pattern > 0) g_achS.pats.insert(g_pattern);
        if (g_fx > 0) g_achS.fxs.insert(g_fx);
    }
    time_t now = time(nullptr); struct tm* lt = localtime(&now); if (lt && lt->tm_hour < 4) g_achS.n["night"] = 1;
    achCheck();
}
static void achTick() {   // things that are just true at the moment: how many layers, how far zoomed in
    if (!g_achTrack || g_aiActing) return;
    static int seenL = 0; static float seenZ = 0; const int L = (int)g_doc.layers.size(); const bool newL = L != seenL, newZ = g_zoom != seenZ; seenL = L; seenZ = g_zoom;
    if (g_aiActed) { g_aiActed = false; return; }   // the AI added those layers or zoomed in
    if (newL && L > achN("maxlayers")) achMax("maxlayers", L);
    if (newZ && g_zoom >=ZOOMS[sizeof ZOOMS / sizeof ZOOMS[0] - 1] - 1e-3f && !achN("zoommax")) achMax("zoommax", 1);
}

// ---- drawing ----
static void drawAchIcon(int x, int y, const AchIcon& ic, u32 col, int s) {
    for (int r = 0; r < 16; r++) for (int k = 0; k < 16 && k < (int)ic[r].size(); k++) if (ic[r][k] != '.') fillRect(x + k * s, y + r * s, s, s, col);
}
static IRect achPopupRect() {
    if (g_achQueue.empty()) return IRect{};
    const Achievement& A = achList()[g_achQueue.front()];
    g_bold = true; int w1 = textWidth("Achievement unlocked!"); g_bold = false;
    int w = tmax(w1, textWidth(A.name)) + 32 + 28, h = 44;
    return mkRect(LY.view.x1 - w - 8, LY.view.y1 - h - 34, w, h);   // above where toasts go
}
static void drawAchPopup() {
    if (g_achQueue.empty()) return;
    if (g_achShowStart <= 0) g_achShowStart = g_now;
    if (g_now - g_achShowStart > ACH_SHOW) { g_achQueue.erase(g_achQueue.begin()); g_achShowStart = g_achQueue.empty() ? 0 : g_now; if (g_achQueue.empty()) return; }
    const Achievement& A = achList()[g_achQueue.front()];
    IRect r = achPopupRect();
    fillRect(r.x0, r.y0, r.w(), r.h(), HEX(0xFFFFE1)); rectOutline(r.x0, r.y0, r.w(), r.h(), C_DARK);   // the help popups' light yellow
    drawAchIcon(r.x0 + 6, r.y0 + 6, A.icon, C_DARK, 2);
    g_bold = true; drawText(r.x0 + 48, r.y0 + 9, "Achievement unlocked!", C_TEXT); g_bold = false;
    drawText(r.x0 + 48, r.y0 + 25, A.name, C_TEXT);
}

// ---- the list (Achievements in the menu bar) ----
struct AchDialog : Dialog {
    int scroll = 0;
    AchDialog() { title = "Achievements"; w = 560; h = tmin(500, UH - 40); }
    IRect listBox() const { return mkRect(bx() + 10, by() + 28, w - 20, h - 24 - 28 - 44); }
    IRect okBtn() const { IRect f = frame(); return mkRect(f.x1 - 10 - 75, f.y1 - 34, 75, 23); }
    int rowH() const { return 42; }
    int visRows() const { return listBox().h() / rowH(); }
    void drawBody() override {
        auto& L = achList(); int got = 0; for (auto& a : L) if (g_achS.got.count(a.id)) got++;
        drawText(bx() + 12, by() + 9, fmt("%d of %d unlocked", got, (int)L.size()) + (g_achTrack ? "" : "   (tracking paused: tick it again in Options)"), C_TEXT);
        IRect lb = listBox(); fillRect(lb.x0, lb.y0, lb.w(), lb.h(), C_WHITE); bevelSunken(lb.x0, lb.y0, lb.w(), lb.h());
        IRect old = g_clip; setClip(mkRect(lb.x0 + 2, lb.y0 + 2, lb.w() - 4, lb.h() - 4));
        for (int i = scroll; i < (int)L.size() && i < scroll + visRows() + 1; i++) {
            const Achievement& A = L[i]; bool on = g_achS.got.count(A.id) > 0;
            int y = lb.y0 + 2 + (i - scroll) * rowH(), x = lb.x0 + 6;
            if (i > scroll) hline(lb.x0 + 2, y, lb.w() - 4, C_LIGHT);
            drawAchIcon(x, y + 5, A.icon, on ? C_DARK : C_SHADOW, 2);
            if (on) g_bold = true; drawText(x + 42, y + 9, A.name, on ? C_TEXT : C_GRAYTEXT); g_bold = false;
            drawText(x + 42, y + 24, A.desc, on ? C_TEXT : C_GRAYTEXT);
            int p = tmin(A.prog(), A.goal()), g = tmax(1, A.goal()); int bxr = lb.x1 - 112;
            if (on) drawText(bxr + 20, y + 16, "Unlocked", C_TEXT);
            else {
                drawText(bxr, y + 9, fmt("%d / %d", p, g), C_GRAYTEXT);
                rectOutline(bxr, y + 24, 92, 8, C_SHADOW); fillRect(bxr + 1, y + 25, 90 * p / g, 6, C_SELBG);
            }
        }
        g_clip = old;
        if ((int)L.size() > visRows()) {   // scroll position
            int th = tmax(10, lb.h() * visRows() / (int)L.size()), ty = lb.y0 + 2 + (lb.h() - 4 - th) * scroll / tmax(1, (int)L.size() - visRows());
            fillRect(lb.x1 - 8, ty, 5, th, C_SHADOW);
        }
        drawButton(okBtn(), "OK", true, true);
    }
    void wheel(float d) override { scroll = tclamp(scroll - (int)(d * 2), 0, tmax(0, (int)achList().size() - visRows())); }
    void mouseUp(int x, int y, int b) override { if (!b && clickedIn(okBtn(), x, y)) closed = true; }
    void key(int k, int) override {
        if (k == K_ESC || k == K_ENTER) closed = true;
        else if (k == K_DOWN) scroll = tclamp(scroll + 1, 0, tmax(0, (int)achList().size() - visRows()));
        else if (k == K_UP) scroll = tmax(0, scroll - 1);
    }
};
