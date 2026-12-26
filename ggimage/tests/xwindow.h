// Linux: the real window on a real X server that nobody sees (Xvfb), with a window manager. A second connection plays the
// mouse and looks at what is on the screen. tools/linux_test.sh starts this.
#pragma once
#include "common.h"

struct Robot {
    X11 x;
    int xtest = 0;

    bool open() { return x.connect() && (xtest = x.extension("XTEST")); }
    void fake(int type, int detail, int px = 0, int py = 0) {
        X11::Request r(xtest, 2);
        r.u8(type); r.u8(detail); r.u16(0); r.u32(0); r.u32(type == 6 ? x.root : 0); r.u32(0); r.u32(0); r.u16(px); r.u16(py); r.u32(0); r.u32(0);
        x.send(r);
    }
    void move(int px, int py) { fake(6, 0, px, py); }
    void press(int b) { fake(4, b); }
    void let(int b) { fake(5, b); }
    std::vector<uint32_t> look(int l, int t, int w, int h) {
        std::vector<uint32_t> px;
        for (int y = 0; y < h; y += 256) {
            int n = std::min(256, h - y);
            X11::Request r(73, 2);
            r.u32(x.root); r.u16(l); r.u16(t + y); r.u16(w); r.u16(n); r.u32(~0u);
            X11::Packet p;
            if (!x.ask(r, p) || p.more.size() < (size_t)w * n * 4) return {};
            size_t at = px.size();
            px.resize(at + (size_t)w * n);
            memcpy(&px[at], p.more.data(), (size_t)w * n * 4);
        }
        for (auto& v : px) v |= 0xff000000;
        return px;
    }
    bool geometry(uint32_t win, Point& at, Size& s) {
        X11::Request r(14);
        r.u32(win);
        X11::Packet p;
        if (!x.ask(r, p)) return false;
        s = {p.u16(16), p.u16(18)};
        return x.originOf(win, at.x, at.y);
    }
};

struct XWindowTest {
    App& app = *new App;
    Robot robot;
    bool managed = false;
    Pictures pics;

    void pump(int wait) { for (double end = seconds() + wait / 1000.0; seconds() < end;) if (!app.win.step(10)) return; }
    std::string shown() { const std::string& p = app.loader.files[app.index]; return p.substr(p.rfind(kSlash) + 1); }
    void move(int px, int py) { Point o = app.win.origin(); robot.move(o.x + px, o.y + py); pump(20); }
    void click(int b) { robot.press(b); robot.let(b); robot.x.sync(); pump(300); }
    void next() { click(1); }
    void back() { click(3); }
    void wheel(int n) { for (int i = 0; i < std::abs(n); i++) { robot.press(n > 0 ? 4 : 5); robot.let(n > 0 ? 4 : 5); } robot.x.sync(); pump(400); }

    // The server's opinion about the window, and every pixel on the screen
    void agrees(const char* what, const char* file = nullptr) {
        Point at;
        Size s;
        pump(300);
        bool there = robot.geometry(app.win.id(), at, s);
        Point o = app.win.origin();
        std::vector<uint32_t> want((size_t)app.cw * app.ch);
        app.paint({want.data(), app.cw, app.ch});
        int l = std::max(0, at.x), t = std::max(0, at.y), r = std::min(robot.x.screenW, at.x + s.w), b = std::min(robot.x.screenH, at.y + s.h);
        auto px = robot.look(l, t, r - l, b - t);
        size_t wrong = 0;
        if (s.w == app.cw && s.h == app.ch) for (int y = t; y < b && !px.empty(); y++) for (int k = l; k < r; k++) wrong += px[(size_t)(y - t) * (r - l) + (k - l)] != want[(size_t)(y - at.y) * s.w + (k - at.x)];
        CHECK(there && s.w == app.cw && s.h == app.ch && o.x == at.x && o.y == at.y && !px.empty() && !wrong, "%s: %d x %d at %d,%d (it thinks %d x %d at %d,%d), %d pixels wrong", what, s.w, s.h, at.x, at.y, app.cw, app.ch, o.x, o.y, px.empty() ? -1 : (int)wrong);
        if (file) { auto all = robot.look(0, 0, robot.x.screenW, robot.x.screenH); if (!all.empty()) savePng(fs::path("test_results") / file, all.data(), robot.x.screenW, robot.x.screenH); }
    }
    void state(int how) {   // maximized: 1 yes, 0 no
        X11& x = robot.x;
        x.tell(x.root, app.win.id(), x.atom("_NET_WM_STATE"), {(uint32_t)how, x.atom("_NET_WM_STATE_MAXIMIZED_HORZ"), x.atom("_NET_WM_STATE_MAXIMIZED_VERT"), 1, 0});
        x.sync();
        pump(900);
    }
    void configure(int mask, std::initializer_list<int> v) {
        X11::Request c(12);
        c.u32(app.win.id()); c.u16(mask); c.u16(0);
        for (int k : v) c.u32((uint32_t)k);
        robot.x.send(c);
        robot.x.sync();
        pump(500);
    }

    void run() {
        CHECK(pics.write(), "test images written");
        bool ok = robot.open();
        CHECK(ok, "a second connection to the X server");
        if (!ok) return;
        managed = !robot.x.numbers(robot.x.root, robot.x.atom("_NET_SUPPORTING_WM_CHECK")).empty();
        SAY("      screen %d x %d, %s window manager", robot.x.screenW, robot.x.screenH, managed ? "with a" : "no");
        std::string problem = app.open("obj/images");
        CHECK(problem.empty(), "opens the folder %s", problem.c_str());
        if (!problem.empty()) return;
        app.win.show();
        pump(1200);
        Rect f = app.win.frame(), work = app.win.work();
        SAY("      frame %d %d %d %d, work area %d,%d to %d,%d, pictures %s", -f.l, -f.t, f.r, f.b, work.l, work.t, work.r, work.b, app.win.shared() ? "in shared memory" : "through the socket");
        CHECK(!managed || f.t < 0, "knows its frame");
        agrees("1.png", "x1_start.png");
        X11& x = robot.x;
        size_t files = app.loader.files.size();
        std::string want = "1.png in images, image 1/" + std::to_string(files) + ", 48x32, 100% lanczos3";
        CHECK(x.read(app.win.id(), x.atom("_NET_WM_NAME")) == want, "title: %s", x.read(app.win.id(), x.atom("_NET_WM_NAME")).c_str());

        move(app.cw / 2, app.ch / 2);
        next();
        CHECK(shown() == "2.png", "left click: %s", shown().c_str());
        agrees("2.png");
        Size m = app.maxClient();
        CHECK(app.cw == std::min(700, m.w) && app.ch == std::min(400, m.h), "window as big as the image");
        move(690, 390);
        next();
        CHECK(shown() == "10.png" && (app.cw == m.w || app.ch == m.h), "the huge one: %.2f%% in %d x %d of %d x %d", app.zoom * 100, app.cw, app.ch, m.w, m.h);
        agrees("10.png", "x2_huge.png");
        back();
        CHECK(shown() == "2.png", "right click: back over the broken one");
        agrees("2.png again");

        move(200, 100);
        Point p, o = app.win.origin();
        robot.x.pointer(p.x, p.y);
        double ux = (p.x - o.x - app.view.ox) / (double)app.view.dw;
        wheel(4);
        o = app.win.origin();
        double now = (p.x - o.x - app.view.ox) / (double)app.view.dw;
        CHECK(app.zoom == 2, "four notches: %.0f%%, the spot under the pointer moved %.1f pixels", app.zoom * 100, (now - ux) * app.view.dw);
        agrees("200%");
        wheel(1);
        agrees("238%", "x3_zoomed.png");
        click(2);
        CHECK(app.pixel && app.step == 2, "middle click: %dx", app.step);
        agrees("2x");
        wheel(2);
        CHECK(app.step == 4, "two notches more: %dx", app.step);
        View v = app.view;
        o = app.win.origin();
        robot.move(o.x + 300, o.y + 200);
        robot.press(1);
        for (int i = 1; i <= 40; i++) robot.move(o.x + 300 - i * 2, o.y + 200 - i);
        robot.let(1);
        robot.x.sync();
        pump(300);
        CHECK(app.view.ox == std::max(app.cw - v.dw, v.ox - 80) && app.view.oy == std::max(app.ch - v.dh, v.oy - 40) && shown() == "2.png", "dragged by %d,%d", app.view.ox - v.ox, app.view.oy - v.oy);
        agrees("dragged");

        // many notches at once
        for (int i = 0; i < 200; i++) { robot.press(i % 40 < 20 ? 4 : 5); robot.let(i % 40 < 20 ? 4 : 5); }
        robot.x.sync();
        double begin = seconds();
        while (robot.x.sync() && app.win.step(200)) if (seconds() - begin > 20 || !app.win.step(0)) break; else if (seconds() - begin > 3) break;
        agrees("after 200 fast notches");
        click(2);
        back();
        next();

        if (managed) {
            state(1);
            CHECK(app.win.stuck() && app.cw >= m.w && app.ch >= m.h, "maximized: %d x %d, computed %d x %d", app.cw, app.ch, m.w, m.h);
            agrees("maximized", "x4_maximized.png");
            move(400, 300);
            next();
            CHECK(app.win.stuck() && shown() == "10.png", "stays maximized for the next image");
            back();
            state(0);
            CHECK(!app.win.stuck() && app.cw == std::min(700, m.w) && app.ch == std::min(400, m.h), "and has the image's size afterwards: %d x %d", app.cw, app.ch);
            agrees("not maximized any more");
        }

        // by hand, that is long after anything the viewer asked for
        pump(800);
        configure(1 | 2, {100, 120});
        Point home = app.home;
        agrees("moved by hand");
        CHECK(!app.handSized && std::abs(home.x - (app.win.outer().l + app.win.outer().r) / 2) < 3, "that is its place now");
        configure(4 | 8, {900, 500});
        CHECK(app.handSized && app.cw == 900 && app.ch == 500, "sized by hand: %d x %d", app.cw, app.ch);
        agrees("sized by hand");
        move(400, 300);
        wheel(1);
        CHECK(app.cw == 900 && app.ch == 500, "keeps that when zooming");
        back();
        CHECK(!app.handSized && app.cw == app.win.least.w, "until the next image");
        agrees("next image");

        double t = seconds();
        app.show(3, 1, false);
        pump(300);
        t = seconds();
        for (int i = 0; i < 20; i++) { app.win.redraw(); app.win.step(0); }
        robot.x.sync();
        SAY("      drawing 35 megapixels: %.1f ms", (seconds() - t) / 20 * 1000);
        srand(1);
        for (int i = 0; i < 150; i++) { int k = rand() % 10, b = k < 4 ? 3 : k < 6 ? 1 : k < 9 ? 4 + rand() % 2 : 2; robot.press(b); robot.let(b); if (i % 7 == 0) { pump(150); move(rand() % app.cw, rand() % app.ch); } }
        robot.x.sync();
        pump(5000);
        agrees("after 150 random clicks and notches");

        x.tell(app.win.id(), app.win.id(), x.atom("WM_PROTOCOLS"), {x.atom("WM_DELETE_WINDOW"), 0});
        x.sync();
        bool open = true;
        for (double end = seconds() + 2; open && seconds() < end;) open = app.win.step(10);
        CHECK(!open, "closes when asked to");
    }
};

static void oddNames() {
    std::vector<std::string> n = {"b10.png", "b2.png", "B1.png", "a.png", "b02.png", "b2a.png", "b.png", "10.png", "9.png"};
    sortNames(n);
    std::string s;
    for (auto& k : n) s += k + " ";
    CHECK(s == "9.png 10.png a.png b.png B1.png b02.png b2.png b2a.png b10.png ", "order: %s", s.c_str());
    fs::create_directories("obj/odd_linux/folder.png");
    uint32_t red = 0xffff0000;
    for (const char* k : {"-rf.png", "caf\xe9.png", "new\nline.png", "100% %s.png", "heic:x[0].png", ".hidden.png", "back\\slash.png"}) savePng(fs::path("obj/odd_linux") / k, &red, 1, 1);
    auto list = listImages("obj/odd_linux");
    int good = 0;
    for (auto& f : list) good += loadImage(f) != nullptr;
    CHECK(list.size() == 6 && good == 6, "odd names: %d of 6 found, %d open", (int)list.size(), good);
    CHECK(listImages("obj/not there").empty(), "a folder that is gone is empty");
}
static void otherPrograms() {
    SAY("      ImageMagick: %s, ffmpeg: %s", helpers().magick.c_str(), helpers().ffmpeg.c_str());
    if (helpers().ffmpeg.empty()) return;
    // a file under a foreign name goes through ffmpeg
    ImagePtr a = loadImage("obj/images/2.png"), b;
    Buffer f;
    if (a && readFile("obj/images/2.png", f)) b = systemDecode(f.bytes(), "obj/images/2.png", ".jxl");
    bool same = a && b && a->w == b->w && a->h == b->h && !memcmp(a->px.get(), b->px.get(), (size_t)a->pixels() * 4);
    CHECK(same, "a picture through ffmpeg comes back the same");
}
static void useWindow() { XWindowTest& t = *new XWindowTest; t.run(); }
