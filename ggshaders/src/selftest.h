// selftest.h - runs only with --test. No window, no real mouse: clicks are made up, pictures go to test_results.
#pragma once
#include "app.h"

static int g_bad = 0;
#define CHECK(ok, ...)                                                                                                           \
    do {                                                                                                                         \
        if (!(ok)) {                                                                                                             \
            g_bad++;                                                                                                             \
            LOG("FAILED: " __VA_ARGS__);                                                                                         \
        }                                                                                                                        \
    } while (0)

struct Tester {
    std::string out;
    Input in;
    const u8* px = 0;
    void frame(float dt = 1 / 60.0f) {
        A.step(in, dt);
        A.prepare();
        px = A.r.grab(A.ui.v, [&](VkCommandBuffer c, int res) { return A.draw(c, res); });
        in.pressed = in.released = in.dbl = in.rpressed = in.mpressed = false;
        in.wheel = 0;
        in.chars.clear();
        in.keys.clear();
    }
    void settle(int most = 40) { // until everything on show is built and drawn
        for (int i = 0; i < most; i++) {
            frame();
            A.w.drain();
        }
    }
    void shot(const char* n) {
        std::vector<u8> p(px, px + (size_t)A.W * A.H * 4);
        CHECK(savePng(out + n + ".png", A.W, A.H, p.data(), false), "%s not written", n);
    }
    void move(float x, float y) {
        in.x = x;
        in.y = y;
        frame();
    }
    void press() {
        in.down = in.pressed = true;
        frame();
    }
    void let() {
        in.down = false;
        in.released = true;
        frame();
    }
    void click(float x, float y) {
        move(x, y);
        press();
        let();
    }
    void drag(float x0, float y0, float x1, float y1) {
        move(x0, y0);
        press();
        for (int i = 1; i <= 6; i++) move(lerpf(x0, x1, i / 6.0f), lerpf(y0, y1, i / 6.0f));
        let();
    }
    void key(int c, bool ctrl = false, bool shift = false) {
        in.keys.push_back(c);
        in.ctrl = ctrl;
        in.shift = shift;
        frame();
        in.ctrl = in.shift = false;
    }
    void type(const char* s) {
        for (; *s; s++) {
            in.chars.push_back((u8)*s);
            frame();
        }
    }
};
static float spread(const Pixels& p) { // 0 for a picture of one color
    float lo = 1e9f, hi = -1e9f;
    for (size_t i = 0; i < p.size(); i += 4) {
        float v = p[i] + p[i + 1] + p[i + 2] + p[i + 3] * .5f;
        lo = tmin(lo, v);
        hi = tmax(hi, v);
    }
    return hi - lo;
}
static bool wild(const Pixels& p) {
    for (float f : p)
        if (!(fabsf(f) < 6e4f)) return true;
    return false;
}
static void contact(const std::string& name, const std::vector<Item>& items, int tw, int th, int cols, int rows) {
    std::vector<Pixels> f;
    int page = 0, blank = 0, odd = 0;
    auto flush = [&]() {
        if (f.empty()) return;
        Pixels px;
        int w, h;
        sheet(f, tw, th, cols, px, w, h);
        savePng(g_dir + "test_results\\" + name + std::to_string(page++) + ".png", w, h, bytes(px, true).data(), false);
        f.clear();
    };
    for (size_t i = 0; i < items.size(); i++) {
        Graph g = A.graphOf(items[i]);
        A.bring(g);
        ProgramP p = programOf(A.r, g);
        if (i % (cols * rows) == 0) LOG("sheet %s%d", name.c_str(), page);
        LOG("  %d,%d %s [%s]", (int)(i % (cols * rows)) / cols + 1, (int)(i % cols) + 1, items[i].key.c_str(), items[i].name.c_str());
        Pixels px((size_t)tw * th * 4, 0);
        CHECK(p->state == PG_READY, "%s: %s", items[i].key.c_str(), p->sh.error.c_str());
        if (p->state == PG_READY) {
            Shot s = A.shotOf(g, p, 2.85f, -1, 0);
            s.tile = tw > 200 ? 256 : 128;
            Film fi(A.r, s, tw, th);
            LARGE_INTEGER a, b, q;
            QueryPerformanceCounter(&a);
            fi.take(2.85f, remembers(p->sh) ? 90 : 0, 1 / 60.0f, px);
            QueryPerformanceCounter(&b);
            QueryPerformanceFrequency(&q);
            double ms = (b.QuadPart - a.QuadPart) * 1000.0 / q.QuadPart / (remembers(p->sh) ? 91 : 1);
            if (ms > 40) LOG("    slow: %.0f ms", ms);
            if (wild(px)) odd++, LOG("    HAS NUMBERS THAT ARE NONE");
            if (spread(px) < .02f) blank++, LOG("    IS EMPTY");
        }
        A.r.bury(p);
        f.push_back(px);
        if ((int)f.size() == cols * rows) flush();
    }
    flush();
    LOG("%s: %d, %d empty, %d with broken numbers", name.c_str(), (int)items.size(), blank, odd);
    CHECK(!odd, "%d have broken numbers", odd);
}

// Our own compiler against the one of the Vulkan SDK: both have to give the same picture
static std::string findGlslc() {
    char b[MAX_PATH];
    if (GetEnvironmentVariableA("VULKAN_SDK", b, MAX_PATH) && there(std::string(b) + "\\Bin\\glslc.exe")) return std::string(b) + "\\Bin\\glslc.exe";
    WIN32_FIND_DATAA d;
    std::string got;
    HANDLE h = FindFirstFileA("C:\\VulkanSDK\\*", &d);
    if (h == INVALID_HANDLE_VALUE) return got;
    do {
        std::string p = std::string("C:\\VulkanSDK\\") + d.cFileName + "\\Bin\\glslc.exe";
        if (d.cFileName[0] != '.' && there(p)) got = p;
    } while (FindNextFileA(h, &d));
    FindClose(h);
    return got;
}
static glsl::Code withGlslc(const std::string& exe, const std::string& text, bool vert) {
    std::string in = g_dir + "test_results\\cmp" + (vert ? ".vert" : ".frag"), to = in + ".spv", o;
    writeFile(in, text);
    DeleteFileW(wide(to).c_str());
    std::string cmd = "\"" + exe + "\" --target-env=vulkan1.3 -o \"" + to + "\" \"" + in + "\"";
    STARTUPINFOA si = {};
    si.cb = sizeof si;
    PROCESS_INFORMATION pi;
    glsl::Code c;
    if (!CreateProcessA(0, &cmd[0], 0, 0, FALSE, CREATE_NO_WINDOW, 0, 0, &si, &pi)) return c;
    WaitForSingleObject(pi.hProcess, INFINITE);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    if (readFile(to, o)) {
        c.resize(o.size() / 4);
        memcpy(c.data(), o.data(), c.size() * 4);
    }
    return c;
}
static void compare(const std::vector<Item>& items, int every) {
    std::string exe = findGlslc();
    if (exe.empty()) {
        LOG("no glslc: nothing compared");
        return;
    }
    int n = 0, bad = 0;
    for (size_t i = 0; i < items.size(); i += every) {
        Graph g = A.graphOf(items[i]);
        A.bring(g);
        ProgramP p = programOf(A.r, g), q = std::make_shared<Program>();
        if (p->state != PG_READY) continue;
        q->sh = p->sh;
        q->state = PG_READY;
        for (Pass& s : q->sh.pass) {
            s.cv = withGlslc(exe, forPreview(s.vert), true);
            s.cf = withGlslc(exe, forPreview(s.frag), false);
            VkPipeline k = s.cv.empty() || s.cf.empty() ? VK_NULL_HANDLE : A.r.makePipe(s.cv.data(), s.cv.size() * 4, s.cf.data(), s.cf.size() * 4, s.kind);
            if (!k) q->state = PG_BAD;
            q->pipe.push_back(k);
        }
        CHECK(q->state == PG_READY, "glslc did not take %s", items[i].key.c_str());
        if (q->state == PG_READY) {
            Pixels a, b;
            for (int v = 0; v < 2; v++) {
                Shot s = A.shotOf(g, v ? q : p, 2.7f, -1, 0);
                s.tile = 128;
                Film f(A.r, s, 160, 100);
                f.take(2.7f, remembers(p->sh) ? 6 : 0, 1 / 60.0f, v ? b : a);
            }
            double sum = 0;
            int far_ = 0;
            for (size_t c = 0; c < a.size(); c++) {
                float d = fabsf(a[c] - b[c]);
                sum += tmin(d, 1.0f);
                far_ += d > .1f;
            }
            sum /= a.size();
            if (sum > .004 || far_ > (int)a.size() / 100) bad++, LOG("DIFFERS %s: mean %.4f, %d far off", items[i].key.c_str(), sum, far_);
            n++;
        }
        A.r.bury(p);
        A.r.bury(q);
    }
    LOG("compared %d with glslc, %d differ", n, bad);
    CHECK(!bad, "%d differ from glslc", bad);
}

static void basics() {
    int plugs = 0;
    for (const Preset& p : g_presets) {
        Graph g;
        std::string e;
        CHECK(makePreset(p, g, &e), "%s", e.c_str());
        Graph h;
        CHECK(h.read(g.write()) && h.write() == g.write(), "%s is not the same after saving", p.name.c_str());
        CHECK(shapeOf(h) == shapeOf(g), "%s has other shaders after saving", p.name.c_str());
        for (const Node& n : g.n)
            for (const Link& l : n.from) plugs += l.node != 0;
    }
    LOG("%d ready-made effects, %d wires", (int)g_presets.size(), plugs);
    Graph c;
    int a = c.add("core.blur", 0, 0), b = c.add("core.blur", 0, 0);
    CHECK(c.connect(a, 0, b, 0) && !c.connect(b, 0, a, 0), "a circle was allowed");
}

static void uiTest(Tester& t) {
    t.settle();
    t.shot("ui_start");
    // the menu, by the right button
    size_t n = A.g.n.size();
    float mx = A.ax + A.aw * .5f, my = A.ay + 30;
    t.move(mx, my);
    t.in.rpressed = t.in.rdown = true;
    t.frame();
    t.in.rdown = false;
    t.frame();
    CHECK(A.menu, "a right click did not open the menu");
    t.frame();
    t.type("halo");
    t.shot("ui_menu");
    t.key(VK_RETURN);
    CHECK(A.g.n.size() == n + 1, "the menu added no node");
    CHECK(!A.menu, "the menu stayed open");
    t.frame();
    // undo and redo
    t.key('Z', true);
    CHECK(A.g.n.size() == n, "undo did not take the node away");
    t.key('Y', true);
    CHECK(A.g.n.size() == n + 1, "redo did not bring it back");
    t.key(VK_DELETE);
    // a new graph; pull a plug out, and put it back
    A.open(App::blank());
    t.settle(12);
    int res = A.g.result(S_SCREEN);
    Node* q = A.g.find(res);
    int from = q->from[0].node;
    float x0, y0, x1, y1;
    App::inAt(*q, 0, x1, y1);
    App::outAt(*A.g.find(from), 0, x0, y0);
    float ix = A.sx(x1), iy = A.sy(y1), ox = A.sx(x0), oy = A.sy(y0);
    t.drag(ix, iy, ix, A.ay + A.ah - 20);
    t.key(VK_ESCAPE);
    t.frame();
    CHECK(!A.g.find(res)->from[0].node, "the wire did not come out");
    t.drag(ox, oy, ix, iy);
    CHECK(A.g.find(res)->from[0].node == from, "the wire did not go in");
    // moving a node
    float was = A.g.find(res)->x;
    t.drag(A.sx(A.g.find(res)->x + 60), A.sy(A.g.find(res)->y + 8), A.sx(A.g.find(res)->x + 90), A.sy(A.g.find(res)->y + 30));
    CHECK(A.g.find(res)->x > was + 10, "the node did not move");
    CHECK(A.sel.count(res), "the node was not chosen");
    t.shot("ui_node");
    // a setting, by the mouse
    A.sel = { A.g.n[0].id };
    std::string before = A.g.write();
    t.frame();
    t.drag(A.W - 200.0f, 260, A.W - 60.0f, 260);
    t.drag(A.W - 200.0f, 320, A.W - 60.0f, 320);
    CHECK(A.g.write() != before, "no setting moved");
    // catalog: open an effect, add a node
    t.click(60, 190);
    t.settle(30);
    CHECK(A.g.name != "untitled", "a click in the catalog opened nothing");
    A.tab = TAB_NODES;
    t.settle(20);
    n = A.g.n.size();
    t.click(60, 190);
    CHECK(A.g.n.size() == n + 1, "a click in the catalog added nothing");
    t.settle(20);
    t.shot("ui_nodes");
    A.tab = TAB_FX;
    // looking at a single node, the code, the export window
    A.peek = A.g.n[0].id;
    t.settle(12);
    t.shot("ui_peek");
    A.peek = 0;
    A.code = true;
    t.settle(12);
    t.shot("ui_code");
    A.code = false;
    A.xport = true;
    A.xk = XP_SHEET;
    t.settle(4);
    t.shot("ui_export");
    A.xport = false;
    A.find_ = "fire";
    t.settle(30);
    t.shot("ui_search");
    A.find_.clear();
    // small and large windows, and a screen with more dots
    A.size(1116, 680, 1);
    A.r.sizeWindow(1116, 680);
    t.settle(10);
    t.shot("ui_small");
    A.size(2400, 1410, 1.5f);
    A.r.sizeWindow(2400, 1410);
    t.settle(10);
    t.shot("ui_large");
    A.size(1600, 940, 1);
    A.r.sizeWindow(1600, 940);
    // saving, and a node of one's own that is changed while the program runs
    A.g.name = "self test";
    A.save();
    CHECK(there(g_dir + "saved\\self test.ggs"), "not saved");
    folder(g_dir + "nodes");
    writeFile(g_dir + "nodes\\mine.glsl", A.example);
    A.watchT = -9;
    t.settle(3);
    std::string key;
    for (auto& d : g_lib.defs)
        if (d->mod >= LIB_N) key = d->key;
    CHECK(!key.empty(), "the example node was not read");
    CHECK(g_lib.errors.empty(), "the example node: %s", g_lib.errors.empty() ? "" : g_lib.errors[0].c_str());
    if (!key.empty()) {
        A.open(demo(*g_lib.find(key)));
        t.settle(20);
        CHECK(A.error.empty(), "the example node: %s", A.error.c_str());
        t.shot("ui_own");
        std::string b = A.example;
        replaceAll(b, "return vec4(", "return nothing(");
        writeFile(g_dir + "nodes\\mine.glsl", b);
        A.watchT = -9;
        t.settle(20);
        CHECK(!A.error.empty(), "a broken node was not noticed");
        t.shot("ui_broken");
    }
    DeleteFileW(wide(g_dir + "nodes\\mine.glsl").c_str());
    A.watchT = -9;
    t.settle(3);
}
static void exportTest(Tester& t) {
    static const char* const E[] = { "Campfire", "Lava ball", "Rain on glass", "Scan pulse", "Light trails", "Sunset" };
    for (const char* e : E)
        for (const Preset& p : g_presets) {
            if (p.name != e) continue;
            Graph g;
            makePreset(p, g);
            A.open(g);
            t.settle(8);
            CHECK(A.doExport(XP_VULKAN), "%s: %s", e, A.say_.c_str());
            LOG("%s", A.say_.c_str());
            ProgramP q = programOf(A.r, g); // the same picture for the harness to compare its own with
            Shot s = A.shotOf(g, q, 3, ST_NONE, 0);
            s.turn = 0;
            struct {
                int w, h, warm;
                float dt;
                FrameUbo f;
            } head = { 480, 300, remembers(q->sh) ? 20 : 0, 1 / 60.0f, Renderer::frameOf(s, 480, 300, 0) };
            Buffers b;
            View v = {};
            Pixels px;
            A.r.sizeView(v, 480, 300);
            A.r.take(s, b, v, head.warm, head.dt, px);
            std::string raw((const char*)&head, sizeof head);
            raw.append((const char*)px.data(), px.size() * 4);
            writeFile(g_dir + "test_results\\ref_" + identName(p.name) + ".raw", raw);
            A.r.bury(b);
            A.r.bury(v);
            A.r.bury(q);
        }
    auto kind = [&](const char* name, int k, int size) {
        for (const Preset& p : g_presets)
            if (p.name == name) {
                Graph g;
                makePreset(p, g);
                A.open(g);
            }
        t.settle(8);
        A.xk = k;
        A.xsize = size;
        A.xcols = 0;
        A.xsec = 1;
        CHECK(A.doExport(k), "%s: %s", name, A.say_.c_str());
        LOG("%s", A.say_.c_str());
    };
    kind("Campfire", XP_PNG, 0);
    kind("Campfire", XP_SHEET, 2);
    kind("Healing glow", XP_FRAMES, 0);
    kind("Lava ball", XP_MAPS, 1);
    kind("Burning word", XP_PNG, 0);
}

static int selfTest(const std::string& what) {
    auto has = [&](const char* s) { return what.find(s) != std::string::npos; };
    LOG("test: %s", what.c_str());
    A.r.init(0, 0, true);
    A.start();
    for (const std::string& e : g_lib.errors) CHECK(false, "library: %s", e.c_str());
    LOG("%d nodes", (int)g_lib.defs.size());
    A.size(1600, 940, 1);
    A.r.sizeWindow(1600, 940);
    A.w.start(&A.r, 3);
    Tester t;
    t.out = g_dir + "test_results\\";
    basics();
    if (has("presets")) {
        std::vector<Item> l;
        for (const Item& i : A.items[TAB_FX])
            if (i.kind == 0) l.push_back(i);
        contact("presets", l, 384, 240, 5, 4);
    }
    if (has("sheets")) contact("nodes", A.items[TAB_NODES], 160, 100, 12, 9);
    if (has("compare")) {
        compare(A.items[TAB_FX], 9);
        compare(A.items[TAB_NODES], 7);
    }
    if (has("ui")) {
        Graph g;
        if (!g_presets.empty()) makePreset(g_presets[0], g);
        A.open(g);
        uiTest(t);
    }
    if (has("export") || has("harness")) exportTest(t);
    CHECK(!g_vkErrors, "validation errors: %d", g_vkErrors);
    A.w.stop();
    vkDeviceWaitIdle(A.r.dev);
    LOG("%s", g_bad ? "THERE ARE FAILURES" : "ALL GOOD");
    return g_bad;
}
