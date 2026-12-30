// tabtest.h - the self test of the Shaders tab: no window, pictures into the test folder. Included by shadertab.cpp.
#pragma once
static int g_failed = 0;
static void must(bool ok, const std::string& what) {
    logf_("%s shaders: %s", ok ? "  ok " : " BAD ", what.c_str());
    if (!ok) g_failed++;
}
static void frames(int n, const Input& i = Input()) {
    for (int k = 0; k < n; k++) {
        A.step(i, 1 / 30.0f);
        A.prepare(8);
        if (k + 1 < n) A.r.now([&](VkCommandBuffer c) { A.draw(c, (int)Renderer::FIF); });
        A.r.count++;
        A.r.sweep();
    }
}
static void snap(const std::string& file) {
    A.w.drain();
    frames(3);
    A.prepare(40);
    const u8* p = A.r.grab(A.ui.v, [&](VkCommandBuffer c, int res) { return A.draw(c, res); });
    pictureOf(file, A.r.W, A.r.H, p);
}
static void tapAt(float x, float y) {
    Input i;
    i.x = x, i.y = y;
    frames(1, i);
    i.down = i.pressed = true;
    frames(1, i);
    i.down = i.pressed = false;
    i.released = true;
    frames(1, i);
}
static bool propSheet(const std::string& file, int cols, int cell, const std::vector<Graph>& gs, float time, const Eye* eye = 0) {
    const int rows = ((int)gs.size() + cols - 1) / cols, W = cols * cell, H = rows * cell;
    std::vector<u8> big((size_t)W * H * 4, 40);
    ProgramP p = programOf(A.r, Graph());
    if (p->state != PG_READY) return false;
    for (size_t i = 0; i < gs.size(); i++) {
        Shot s = A.shotOf(gs[i], p, time, -1, eye);
        Pixels px;
        {
            Film f(A.r, s, cell - 4, cell - 4);
            f.take(time, 0, 0, px);
        }
        std::vector<u8> b = bytes(px, true);
        for (int y = 0; y < cell - 4; y++) memcpy(&big[(((size_t)i / cols * cell + y + 2) * W + i % cols * cell + 2) * 4], &b[(size_t)y * (cell - 4) * 4], (cell - 4) * 4);
    }
    A.r.bury(p);
    return savePng(file, W, H, big.data(), false);
}
static bool tabTest(const std::string& out, bool full) {
    g_failed = 0;
    start(0, GetModuleHandleW(0), wide(out + "nothing"), true);
    g_ready = true;
    must(g_lib.errors.empty(), "the library reads without errors (" + std::to_string(g_lib.defs.size()) + " nodes, " + std::to_string(g_presets.size()) + " effects)");
    { // props are written and read back
        Graph g;
        u32 s = 9;
        for (int k = 0; k < 12; k++) {
            g.props.push_back(Prop());
            for (int i = 0; i < PV_N; i++) g.props.back().v[i] = roundf(lerpf(PROP_SETS[i].lo, PROP_SETS[i].type == PT_CHOICE ? 9 : PROP_SETS[i].hi, rnd01(s)) * 50) / 50;
        }
        Graph q;
        bool same = q.read(g.write()) && q.props.size() == g.props.size();
        for (size_t k = 0; k < q.props.size() && same; k++)
            for (int i = 0; i < PV_N; i++) same = same && fabsf(q.props[k].v[i] - g.props[k].v[i]) < 1e-3f;
        must(same, "props read back as they were written");
    }
    A.r.sizeWindow(1600, 914);
    A.size(1600, 914, 1);
    A.closeGroups();
    { // every shape, every material, every way to line them up
        std::vector<Graph> gs;
        for (int i = 0; i < PS_SHAPES; i++) {
            Graph g;
            g.props.push_back(Prop());
            Prop& p = g.props[0];
            p.v[PV_SHAPE] = (float)i;
            p.v[PV_MAT] = i % 3 == 2 ? 1.0f : 0.0f;
            const vec3 c = hsv(i / (float)PS_SHAPES, .75f, .9f);
            p.v[PV_R] = c.x, p.v[PV_G] = c.y, p.v[PV_B] = c.z;
            A.sit(p);
            gs.push_back(g);
        }
        Eye e = eyeFor(ST_FLOOR, false);
        e.zoom = 1.25f;
        must(propSheet(out + "sh_shapes.png", 6, 240, gs, .8f, &e), "all " + std::to_string(PS_SHAPES) + " shapes draw");
        gs.clear();
        for (int i = 0; i < PROP_MAT_N; i++) {
            Graph g;
            g.props.push_back(Prop());
            g.props[0].v[PV_SHAPE] = i % 2 ? PS_TEAPOT : PS_KNOT;
            g.props[0].v[PV_MAT] = (float)i;
            gs.push_back(g);
        }
        must(propSheet(out + "sh_mats.png", 5, 240, gs, .8f, &e), "all " + std::to_string(PROP_MAT_N) + " materials draw");
        gs.clear();
        for (int i = 0; i < PL_N; i++) {
            Graph g;
            g.props.push_back(Prop());
            Prop& p = g.props[0];
            p.v[PV_LAYOUT] = (float)i, p.v[PV_COUNT] = 15, p.v[PV_SIZE] = .25f, p.v[PV_GAP] = .6f, p.v[PV_SHAPE] = PS_CUBE, p.v[PV_TWIST] = 8;
            gs.push_back(g);
        }
        must(propSheet(out + "sh_layouts.png", 5, 240, gs, .8f), "every way to line them up draws");
        gs.clear();
        for (int i = 0; i < 20; i++) {
            A.luck = 1000 + i * 77777;
            A.rollScene();
            gs.push_back(Graph());
            gs.back().props = A.g.props;
        }
        must(propSheet(out + "sh_scenes.png", 5, 300, gs, 2.4f), "20 rolled scenes draw");
    }
    A.g.props.clear();
    A.panel = 0;
    frames(2);
    snap(out + "sh_tab.png");
    must(A.prog && A.prog->state == PG_READY && A.error.empty(), "the first effect builds");
    A.luck = 424243;
    A.rollScene();
    snap(out + "sh_props.png");
    { // a prop is taken by hand
        const FrameUbo f = Renderer::frameOf(A.shotOf(A.g, A.prog, A.fx, A.stage, &A.eye), (int)A.vw, (int)A.vh, 0);
        A.g.props.clear();
        A.g.props.push_back(Prop());
        A.ps = -1;
        A.play = false;
        snap(out + "sh_oneprop.png");
        (void)f;
        Input i;
        i.x = A.vx + A.vw * .5f, i.y = A.vy + A.vh * .5f;
        frames(1, i);
        i.down = i.pressed = true;
        frames(1, i);
        i.pressed = false;
        i.x += 80;
        frames(2, i);
        i.down = false;
        i.released = true;
        frames(1, i);
        must(A.ps == 0 && A.g.props[0].v[PV_X] > .1f, "clicking a prop picks it, dragging moves it");
        const float far_ = A.eye.yaw;
        i = Input();
        i.x = A.vx + 8, i.y = A.vy + 8;
        frames(1, i);
        i.down = i.pressed = true;
        frames(1, i);
        i.pressed = false;
        i.x += 50;
        frames(1, i);
        must(A.eye.yaw != far_, "dragging beside it turns the picture");
        i.down = false;
        i.released = true;
        frames(1, i);
        A.play = true;
    }
    { // the empty board with only props
        Graph only;
        only.props.push_back(Prop());
        only.props[0].v[PV_SHAPE] = PS_DUCK, only.props[0].v[PV_R] = .98f, only.props[0].v[PV_G] = .8f, only.props[0].v[PV_B] = .1f;
        A.sit(only.props[0]);
        A.open(only);
        snap(out + "sh_only.png");
        must(A.prog && A.prog->state == PG_READY, "props work on an empty board");
        A.back(A.undo, A.redo);
    }
    A.g.props.clear();
    A.panel = 1;
    snap(out + "sh_noprops.png");
    A.panel = 0;
    A.sel.clear();
    { // the select box of the stage opens and picks
        const float x = A.vx + 6 + 132 + 42 + 40, y = A.vy + A.vh + 4 + 4 + 9;
        tapAt(x, y);
        const bool open = !A.ui.dd.id.empty();
        snap(out + "sh_select.png");
        const float py = A.ui.dd.y;
        tapAt(x, clampf(py, 0, 5000) + 1 + 15 * 7 + 6);
        frames(1);
        must(open && A.ui.dd.id.empty(), "the stage list opens and closes");
        A.stage = -1;
    }
    A.tab = TAB_NODES;
    snap(out + "sh_nodes.png");
    A.tab = TAB_FX;
    A.menu = false;
    A.askMenu(700, 600);
    snap(out + "sh_menu.png");
    A.menu = false;
    A.xport = true;
    snap(out + "sh_export.png");
    A.rollScene();
    snap(out + "sh_export2.png");
    A.xport = false;
    { // the exports of an effect with props around it
        folder(out + "nothing"), folder(g_dir);
        auto size = [](const std::string& f) {
            std::string t;
            return readFile(f, t) ? t.size() : (size_t)0;
        };
        A.xsize = 0;
        const std::string id = identName(A.g.name), dir = g_dir + "exports\\";
        must(A.doExport(XP_VULKAN) && size(dir + id + "\\" + id + ".h") > 20000 && size(dir + id + "\\ggfx.h") > 20000, "the Vulkan effect is written");
        must(A.doExport(XP_PNG) && size(dir + id + ".png") > 20000, "the picture is written");
        must(A.doExport(XP_SHEET) && size(dir + id + "_6x6.png") > 20000, "the sprite sheet is written");
        A.xsec = 1;
        must(A.doExport(XP_FRAMES) && size(dir + id + "_frames\\0029.png") > 20000, "the frames are written");
        A.xsize = 2;
    }
    A.r.sizeWindow(1120, 675);
    A.size(1120, 675, 1);
    A.panel = 1;
    A.rollScene();
    snap(out + "sh_small.png");
    { // the demos draw effects into their own small pictures
        std::vector<unsigned> px(320 * 200);
        int r = 0;
        const std::string n = g_presets[0].name;
        for (int i = 0; i < 600 && !(r = paintInto(n, 1, 320, 200, px.data())); i++) Sleep(20);
        unsigned lo = ~0u, hi = 0;
        for (unsigned c : px) lo = tmin(lo, c), hi = tmax(hi, c);
        must(r == 1 && lo != hi, "an effect draws into a demo");
        must(paintInto("there is no such thing", 1, 320, 200, px.data()) == -1, "an effect that is gone is said to be gone");
        LARGE_INTEGER a, b, f;
        QueryPerformanceFrequency(&f);
        QueryPerformanceCounter(&a);
        for (int i = 0; i < 30; i++) paintInto(n, 1 + i / 30.0f, 320, 200, px.data());
        QueryPerformanceCounter(&b);
        logf_("an effect for a demo takes %.1f ms", (b.QuadPart - a.QuadPart) * 1000.0 / f.QuadPart / 30);
    }
    if (full) { // every ready-made effect builds
        int bad = 0;
        for (const Preset& p : g_presets) {
            Graph g;
            std::string err;
            makePreset(p, g, &err);
            ProgramP q = programOf(A.r, g);
            if (q->state != PG_READY || !err.empty()) bad++, logf_("%s: %s %s", p.name.c_str(), err.c_str(), q->sh.error.c_str());
            A.r.bury(q);
        }
        must(!bad, "all ready-made effects build");
    }
    A.w.drain();
    must(g_vkErrors == 0, "the validation layer has nothing to say (" + std::to_string(g_vkErrors) + ")");
    return !g_failed;
}
