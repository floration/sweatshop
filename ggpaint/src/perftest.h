#pragma once
// goochie: "check if other shit could benefit from using gpu instead of cpu". Times everything that could be slow on a big
// (4K) picture, using the real tools. Developer only: put "time" in obj\perf (next to obj\autotest) and build; the numbers go
// to test_results\selftest.log as "perf" lines.
static void perfPicture(int W, int H, int shaders) {   // blocks of colour; shaders: every block in a different shader paint
    docNew(W, H, HEX(0xFFFFFF)); afterDocChange(); Layer& L = activeLayer();
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        int k = x / 60 + y / 60 * 7; size_t i = (size_t)y * W + x; L.col[i] = RGBA(60 + k * 37 % 190, 60 + k * 71 % 190, 60 + k * 113 % 190, 255);
        if (shaders) L.fx[i] = (u32)(1 + k % FX_COUNT) | (u32)((x + y) / 4 & 255) << 8 | 77u << 16;
    }
    layerTouch(L, mkRect(0, 0, W, H)); frames(3);
}
struct PerfSum { double sum = 0, top = 0; int n = 0; void add(double ms) { sum += ms; top = tmax(top, ms); n++; } double avg() const { return n ? sum / n : 0; } };
// hold the tool down and drag it about for n frames
static void perfTool(const char* name, int tool, std::function<void()> set, int n = 45, float reach = 0.35f) {
    if (TS.btn >= 0) TS.btn = -1;
    deselect(); setTool(tool); if (set) set();
    const float cx = g_doc.w * .5f, cy = g_doc.h * .5f; PerfSum app, up; double t0 = platTime();
    toolDown(0, cx, cy, false); double down = (platTime() - t0) * 1000;
    for (int i = 1; i <= n; i++) {
        float a = i * 0.13f, r = i / (float)n * reach; platPump();
        t0 = platTime(); toolMove(cx + cosf(a) * r * g_doc.w, cy + sinf(a) * r * g_doc.h); appUpdate(); app.add((platTime() - t0) * 1000);
        vkFrame(g_ui.data(), UW, UH, g_ubo, g_doc, false); up.add(V.cpuMs);
    }
    t0 = platTime(); toolUp(0, cx + reach * g_doc.w * .5f, cy); double rel = (platTime() - t0) * 1000;
    LOG("perf %-26s press %7.1f  frame %7.2f (worst %7.2f)  send %6.2f (worst %6.2f)  let go %7.1f ms", name, down, app.avg(), app.top, up.avg(), up.top, rel);
    for (int i = 0; i < 400 && (g_act.on || !g_bombs.empty()); i++) { finishPending(); appUpdate(); }
    if (g_act.on) actCancel();
}
template<class F> static void perfOnce(const char* name, F f, int n = 1) { double t0 = platTime(); for (int i = 0; i < n; i++) f(); LOG("perf %-26s %8.2f ms", name, (platTime() - t0) * 1000 / n); }
static void perfScreen(const char* name) { PerfSum c, u, g; for (int i = 0; i < 20; i++) { platPump(); double t0 = platTime(); appUpdate(); c.add((platTime() - t0) * 1000); vkFrame(g_ui.data(), UW, UH, g_ubo, g_doc, false); if (i > 2) { u.add(V.cpuMs); g.add(V.gpuMs); } } LOG("perf screen: %-32s app %6.2f  send %6.2f  graphics card %6.2f ms", name, c.avg(), u.avg(), g.avg()); }

// the big loops give the very same picture whether one core does it all or several share it (part of the normal self-test)
static void parTests() {
    { perfPicture(300, 200, 0); Bomb b; b.x = 100; b.y = 100; b.t = 0; b.R = 60; b.L = g_doc.layers[g_doc.active]; b.seed = 5; g_bombs.push_back(b); perfPicture(300, 200, 0); auto was = activeLayer().col; for (int i = 0; i < 400; i++) bombsUpdate(1.0 / 60); check(g_bombs.empty() && activeLayer().col == was, "bomb: a lit one doesn't go off in the next picture"); }
    const float X = 380, Y = 260; auto keepSm = g_smooth; g_smooth = true; g_fg = HEX(0xE02060); g_bg = HEX(0x2040E0); g_fx = 0;
    auto drag = [&](int tool, float x1, float y1, float frame = 0) {
        setTool(tool); toolDown(0, X, Y, false);
        for (int i = 1; i <= 6; i++) { toolMove(X + (x1 - X) * i / 6, Y + (y1 - Y) * i / 6); if (frame > 0) twirlFrame(frame); }
        toolUp(0, x1, y1); for (int i = 0; i < 5 && g_act.on; i++) finishPending();
    };
    auto same = [&](const char* name, std::function<void()> f) {
        std::vector<u32> c[2], x[2], c0, bc[2], bx[2]; std::vector<int> e[2];
        for (int k = 0; k < 2; k++) {
            deselect(); g_parOff = false; perfPicture(760, 520, 1); g_rndS8 = 77; g_rndSF = 1234; g_nnPhase = 0; g_parOff = k == 0; c0 = activeLayer().col; bc[k] = c0; bx[k] = activeLayer().fx;
            f(); c[k] = activeLayer().col; x[k] = activeLayer().fx; e[k] = g_sel.edges;
        }
        if (c[0] != c[1] || x[0] != x[1] || e[0] != e[1]) {   // say what's different
            int nc = 0, nx = 0; size_t f1 = 0; for (size_t i = 0; i < c[0].size() && i < c[1].size(); i++) { if (c[0][i] != c[1][i]) { if (!nc) f1 = i; nc++; } nx += x[0][i] != x[1][i]; }
            IRect bb; for (size_t i = 0; i < c[0].size() && i < c[1].size(); i++) if (c[0][i] != c[1][i] || x[0][i] != x[1][i]) bb.add((int)(i % g_doc.w), (int)(i / g_doc.w));
            LOG("%s: before the tool ran: colors %s, shaders %s; the difference is in %d,%d to %d,%d; layers %d, selection %d, balloons %d", name, bc[0] == bc[1] ? "same" : "DIFFERENT", bx[0] == bx[1] ? "same" : "DIFFERENT", bb.x0, bb.y0, bb.x1, bb.y1, (int)g_doc.layers.size(), (int)g_sel.on, (int)g_doc.balloons.size());
            LOG("%s differs: %d and %d pixels, colors in %d (first %d, %d: %08x %08x), shaders in %d, selection outline %s", name, (int)c[0].size(), (int)c[1].size(), nc, (int)(f1 % g_doc.w), (int)(f1 / g_doc.w), c[0][f1], c[1][f1], nx, e[0] == e[1] ? "same" : "too");
        }
        g_parOff = false; int n = 0; for (size_t i = 0; i < c0.size() && i < c[0].size(); i++) n += c[0][i] != c0[i];
        check(c[0] == c[1] && x[0] == x[1] && e[0] == e[1], fmt("several cores: %s is the same as with one (%d pixels changed)", name, n).c_str());
        check(n > 500, fmt("several cores: %s really did something", name).c_str());
    };
    same("crosshatch", [&]() { g_brushSize = 200; g_brushHatch = 2; drag(T_BRUSH, 500, 300); g_brushHatch = 0; g_brushSize = 4; });
    same("rectangle", [&]() { g_lineWidth = 8; g_fillStyle = 1; drag(T_RECT, 700, 500); });
    same("ellipse", [&]() { drag(T_ELLIPSE, 40, 500); });
    same("thought bubble", [&]() { g_bubbleStyle = 1; drag(T_BUBBLE, 740, 510); });
    same("shout bubble", [&]() { g_bubbleStyle = 2; drag(T_BUBBLE, 20, 20); g_bubbleStyle = 0; });
    same("gradient", [&]() { drag(T_GRADIENT, 600, 400); });
    same("fill", [&]() { g_tolerance = 255; g_doc.layers[g_doc.active]->fx.assign(760 * 520, 0); drag(T_FILL, X, Y); g_tolerance = 0; });
    same("twirl", [&]() { g_twirlSize = 400; drag(T_TWIRL, X + 1, Y, 0.05f); });
    same("laser", [&]() { g_laserSize = 20; g_laserWalls = 0; drag(T_LASER, 500, 90); });
    same("god ray", [&]() { g_raySize = 400; g_rayNextW = 300; g_rayNextSeed = 5; drag(T_RAYS, X, Y); });
    same("neon sign", [&]() { g_neonSize = 40; drag(T_NEON, 650, 120); });
    same("lightning", [&]() { g_boltSize = 20; g_boltBranch = 3; drag(T_LIGHTNING, 30, 480); });
    same("red arrow with its ring", [&]() { g_arrowSize = 40; g_arrowCircle = 1; g_arrowRadius = 90; g_arrowRing = 20; drag(T_ARROW, 600, 200); g_arrowCircle = 0; });
    same("bomb", [&]() { Bomb b; b.x = X; b.y = Y; b.t = 0; b.R = 150; b.L = g_doc.layers[g_doc.active]; b.seed = 99; bombExplode(b); g_parts.clear(); g_blasts.clear(); });
    same("turned selection", [&]() { drag(T_RECTSEL, 700, 480); selLift(false, 0); selRotateBegin(); selRotateTo(0.7f); selRotateTo(0.3f); });
    same("rotated and scaled picture", [&]() { docRotate(true); docScale(400, 700); docScale(520, 760); docRotate(false); });
    deselect();
    // a gif, packed ten frames at a time: the same file, byte for byte
    perfPicture(200, 140, 1); std::vector<u8> g1, g2; g_parOff = true; gifEncode(g_doc, g1, 0, 12); g_parOff = false; gifEncode(g_doc, g2, 0, 12);
    check(g1 == g2 && g1.size() > 5000, fmt("several cores: a saved gif is the same as with one (%d bytes)", (int)g1.size()).c_str());
    g_smooth = keepSm; setTool(T_PENCIL);
}
static void perfTests() {
    const int W = 3840, H = 2160; V.perf = true; g_smooth = true; g_fg = HEX(0xE02060); g_bg = HEX(0x2040E0);
    perfPicture(W, H, 0); LOG("perf picture %dx%d, window %dx%d, times in ms", W, H, g_winW, g_winH);
    perfScreen("plain 4K picture");
    perfTool("pencil", T_PENCIL, 0);
    perfTool("brush 200", T_BRUSH, []() { g_brushSize = 200; });
    perfTool("brush 200 + shader", T_BRUSH, []() { g_brushSize = 200; g_fx = 5; }); g_fx = 0;
    perfTool("brush 200 crosshatch", T_BRUSH, []() { g_brushSize = 200; g_brushHatch = 2; }); g_brushHatch = 0;
    perfTool("eraser 200", T_ERASER, []() { g_eraserSize = 200; });
    perfTool("clone 200", T_STAMP, []() { g_brushSize = 200; TS.cloneSet = true; TS.cloneX = 300; TS.cloneY = 300; }); g_brushSize = 4;
    perfTool("marker 200", T_MARKER, []() { g_markerSize = 200; });
    perfTool("spray 200", T_AIRBRUSH, []() { g_airSize = 200; });
    perfTool("possessed 120", T_POSSESSED, []() { g_possSize = 120; g_possMode = 5; g_possReach = 2; });
    perfTool("line 40", T_LINE, []() { g_lineWidth = 40; });
    perfTool("rectangle filled", T_RECT, []() { g_lineWidth = 8; g_fillStyle = 1; });
    perfTool("ellipse filled", T_ELLIPSE, []() { g_lineWidth = 8; g_fillStyle = 1; });
    perfTool("thought bubble", T_BUBBLE, []() { g_lineWidth = 8; g_fillStyle = 1; g_bubbleStyle = 1; });
    perfTool("shout bubble", T_BUBBLE, []() { g_bubbleStyle = 2; }); g_bubbleStyle = 0;
    perfTool("gradient", T_GRADIENT, 0);
    perfTool("fill", T_FILL, []() { g_tolerance = 255; }, 3); g_tolerance = 0;
    perfTool("twirl 600", T_TWIRL, []() { g_twirlSize = 600; });
    perfTool("drain 200", T_DRAIN, []() { g_drainSize = 200; });
    perfTool("pixel sort", T_PIXSORT, 0);
    perfTool("tree 600", T_TREE, []() { g_treeSize = 600; });
    perfTool("grass 120 lush", T_GRASS, []() { g_grassSize = 120; g_grassDensity = 3; });
    perfTool("drift car 300", T_DRIFT, []() { g_driftSize = 300; });
    perfTool("paintball 200", T_PAINTBALL, []() { g_pbSize = 200; g_pbMode = 1; });
    perfTool("blowtorch 200", T_FIRE, []() { g_fireMode = 0; g_torchSize = 200; });
    perfTool("flames 124", T_FIRE, []() { g_fireMode = 1; g_flameSize = 124; });
    perfTool("lava 200", T_FIRE, []() { g_fireMode = 2; g_lavaSize = 200; }, 90);
    perfTool("termites 40", T_TERMITES, []() { g_termiteSize = 40; g_termiteCount = 40; });
    perfTool("laser 40", T_LASER, []() { g_laserSize = 40; g_laserWalls = 0; });
    perfTool("god ray 400", T_RAYS, []() { g_raySize = 400; }, 3);
    perfTool("heartbeat wire 24", T_WIRE, []() { g_wireSize = 24; g_wireBeat = 200; });
    perfTool("neon 60", T_NEON, []() { g_neonSize = 60; });
    perfTool("neon 6", T_NEON, []() { g_neonSize = 6; });
    perfTool("lightning 30", T_LIGHTNING, []() { g_boltSize = 30; g_boltBranch = 3; });
    perfTool("red arrow 80 + ring", T_ARROW, []() { g_arrowSize = 80; g_arrowCircle = 1; g_arrowRadius = 300; g_arrowRing = 40; }); g_arrowCircle = 0;
    // bombs: waiting (drawn over the picture), then the bang
    {
        perfPicture(W, H, 0); setTool(T_BOMB); g_bombSize = 600; for (int i = 0; i < 6; i++) bombAt(400.f + i * 600, 1000); PerfSum c; for (int i = 0; i < 20; i++) { double t0 = platTime(); appUpdate(); c.add((platTime() - t0) * 1000); }
        LOG("perf bombs: 6 big piles waiting: frame %.2f ms", c.avg()); Bomb b = g_bombs[0]; g_bombs.clear(); perfOnce("bomb 600 going off", [&]() { bombExplode(b); }); g_parts.clear(); g_blasts.clear();
    }
    // selections
    perfPicture(W, H, 0); setTool(T_RECTSEL);
    { double t0 = platTime(); toolDown(0, 500, 300, false); toolMove(3300, 1900); toolUp(0, 3300, 1900); LOG("perf select 2800 x 1600: %.1f ms", (platTime() - t0) * 1000); }
    { double t0 = platTime(); toolDown(0, 1500, 900, false); double lift = (platTime() - t0) * 1000; PerfSum m, u; for (int i = 0; i < 20; i++) { t0 = platTime(); toolMove(1500.f + i * 9, 900.f + i * 5); appUpdate(); m.add((platTime() - t0) * 1000); vkFrame(g_ui.data(), UW, UH, g_ubo, g_doc, false); u.add(V.cpuMs); } toolUp(0, 1700, 1000);
      LOG("perf selection move: pick up %.1f, frame %.2f (worst %.2f), send %.2f ms", lift, m.avg(), m.top, u.avg()); }
    { selRotateBegin(); PerfSum m, u; for (int i = 1; i < 15; i++) { double t0 = platTime(); selRotateTo(i * 0.0174533f * 3); appUpdate(); m.add((platTime() - t0) * 1000); vkFrame(g_ui.data(), UW, UH, g_ubo, g_doc, false); u.add(V.cpuMs); } LOG("perf selection rotate: frame %.2f (worst %.2f), send %.2f ms", m.avg(), m.top, u.avg()); }
    perfOnce("selection flip", []() { selTransform(0); }); perfOnce("selection put down", []() { deselect(); });
    {   // a selection with a very ragged edge
        selSetBox(0, 0, W, H); for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) g_sel.m[(size_t)y * W + x] = (x / 9 + y / 9) & 1 ? 255 : 0; selBuildEdges(); LOG("perf ragged selection: %d edges", (int)(g_sel.edges.size() / 3)); perfScreen("ragged selection"); deselect();
    }
    // whole picture operations
    perfOnce("flip", []() { docFlip(true); }); perfOnce("rotate", []() { docRotate(true); }); perfOnce("rotate back", []() { docRotate(false); });
    perfOnce("scale to half", []() { docScale(1920, 1080); }); perfOnce("undo", []() { doUndo(); }); perfOnce("duplicate layer", []() { docDupLayer(); }); perfOnce("merge down", []() { docMergeDown(); });
    // what the screen costs the graphics card
    perfPicture(W, H, 1); perfScreen("every shader at once");
    for (int i = 0; i < 7; i++) docDupLayer(); frames(20); perfScreen("8 layers of shaders");
    for (int i = 0; i < 24; i++) docDupLayer(); frames(40); perfScreen("32 layers of shaders");
    perfPicture(W, H, 0); { Layer& L = activeLayer(); for (size_t i = 0; i < L.fx.size(); i++) if (i / W % 120 < 60) L.fx[i] = grassPack(L.col[i], 60 - (int)(i / W % 120), 0); layerTouch(L, mkRect(0, 0, W, H)); frames(3); perfScreen("grass everywhere"); }
    // the interface on a 4K screen at 100% (not shown, only made)
    { uiResize(3840, 2160); doLayout(); perfOnce("interface at 4K: drawing", []() { drawAll(); }, 20); std::vector<u32> cp(g_ui.size()); perfOnce("interface at 4K: copying", [&]() { memcpy(cp.data(), g_ui.data(), g_ui.size() * 4); }, 20); g_winW = 0; frames(2); }
    // exports
    perfPicture(1920, 1080, 1); std::vector<u32> f; std::string e;
    perfOnce("png: flatten 1080p shaders", [&]() { flatten(g_doc, f, 0); }); perfOnce("gif: one frame, threaded", [&]() { flatten(g_doc, f, 0.3f); }, 4);
    perfOnce("save png 1080p", [&]() { saveImageFile("test_results/perf.png", g_doc, 0, e); }); perfOnce("save ggp 1080p", [&]() { saveImageFile("test_results/perf.ggp", g_doc, 0, e); });
    int k = g_gifFps; g_gifFps = 12; perfOnce("save gif 1080p 48 frames", [&]() { saveImageFile("test_results/perf.gif", g_doc, 0, e); }); g_gifFps = k;
    { DitherSet s; s.mode = 2; s.pal = 2; flatten(g_doc, f, 0); perfOnce("dither 1080p", [&]() { ditherFlat(f, 1920, 1080, s); }); }
    remove("test_results/perf.png"); remove("test_results/perf.ggp"); remove("test_results/perf.gif");
    V.perf = false;
}
