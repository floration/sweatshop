// Linux: the real window on a real X server that nobody sees (Xvfb). A second connection plays mouse, keyboard and file
// manager, and looks at what is on the screen. tools/linux_test.sh starts this.
#pragma once
#include "window.h"

struct Robot {
    X11 x;
    int xtest = 0;

    bool open() {
        if (!x.connect()) return false;
        X11::Request r(98);
        r.u16(5); r.u16(0); r.text("XTEST");
        X11::Packet p;
        if (!x.ask(r, p) || !p.h[8]) return false;
        xtest = p.h[9];
        return true;
    }
    void fake(int type, int detail, int px = 0, int py = 0) {
        X11::Request r(xtest, 2);
        r.u8(type); r.u8(detail); r.u16(0); r.u32(0); r.u32(type == 6 ? x.root : 0); r.u32(0); r.u32(0); r.u16(px); r.u16(py); r.u32(0); r.u32(0);
        x.send(r);
        pump(30);
    }
    void move(int px, int py) { fake(6, 0, px, py); }
    void button(int b, bool down) { fake(down ? 4 : 5, b); }
    void click(int px, int py, int b = 1) { move(px, py); button(b, true); button(b, false); }
    void key(uint32_t sym, int hold = 0) {
        int code = 0, other = 0;
        for (int c = 255; c >= 8; c--) { if (x.keysym(c, 0, 0) == sym) code = c; if (hold && x.keysym(c, 0, 0) == (uint32_t)hold) other = c; }
        check(code != 0, "the keyboard has key %x", sym);
        if (hold) fake(2, other);
        fake(2, code);
        fake(3, code);
        if (hold) fake(3, other);
    }
    // what is really on the screen
    std::vector<uint32_t> look(int w, int h) {
        X11::Request r(73, 2);
        r.u32(x.root); r.u16(0); r.u16(0); r.u16(w); r.u16(h); r.u32(~0u);
        X11::Packet p;
        std::vector<uint32_t> px;
        if (!x.ask(r, p) || p.more.size() < (size_t)w * h * 4) return px;
        px.resize((size_t)w * h);
        memcpy(px.data(), p.more.data(), px.size() * 4);
        for (auto& v : px) v &= 0xffffff;
        return px;
    }
    // drags files over the window and lets go, the way a file manager does
    void drop(uint32_t to, const std::string& list, int px, int py) {
        x.create(10, 10, 1, 1, { 0, 0 });
        X11::Request own(22);
        own.u32(x.window); own.u32(x.dndSelection); own.u32(0);
        x.send(own);
        x.tell(to, x.dndPosition, { x.window, 0, (uint32_t)(px << 16 | py), 0, x.dndCopy });
        pump(50);
        x.tell(to, x.dndDrop, { x.window, 0, 0, 0, 0 });
        bool accepted = false, finished = false;
        waitFor([&] {
            while (x.pending()) {
                X11::Packet p;
                if (!x.next(p)) return true;
                if (p.type() == 33 && p.u32(8) == x.dndStatus) accepted = p.u32(16) & 1;
                if (p.type() == 33 && p.u32(8) == x.dndFinished) finished = true;
                if (p.type() != 30) continue;
                X11::Request data(18);
                data.u32(p.u32(12)); data.u32(p.u32(24)); data.u32(p.u32(20)); data.u8(8); data.u8(0); data.u16(0); data.u32((uint32_t)list.size()); data.text(list);
                x.send(data);
                X11::Request note(25);
                note.u32(p.u32(12)); note.u32(0);
                note.u8(31); note.u8(0); note.u16(0); note.u32(p.u32(4)); note.u32(p.u32(12)); note.u32(p.u32(16)); note.u32(p.u32(20)); note.u32(p.u32(24)); note.u32(0); note.u32(0);
                x.send(note);
            }
            return finished;
        }, 3000);
        check(accepted && finished, "takes a drop the way it should (accepted %d, finished %d)", accepted, finished);
    }
};

static int useWindow() {
    logFile = _wfopen(L"test_results\\xwindow.log", L"w");
    if (!logFile) return 2;
    static App a;
    static Robot robot;
    if (!exists(kClip)) makeClip(kClip);
    if (!check(robot.open(), "a second connection to the X server") || !check(a.create(true), "opens the window")) return 1;
    pump(300);
    auto same = [&](const char* what, const wchar_t* file) {
        a.redraw();
        pump(200);
        auto px = robot.look(a.W, a.H);
        size_t wrong = px.size() ? 0 : 1;
        for (size_t i = 0; i < px.size(); i++) wrong += px[i] != (a.g.px[i] & 0xffffff);
        check(!wrong, "%s is on the screen (%d pixels wrong of %dx%d)", what, (int)wrong, a.W, a.H);
        if (px.size()) savePng(file, px.data(), a.W, a.H);
    };
    same("the empty window", L"test_results\\x_empty.png");
    check(a.wnd->x.read(a.wnd->x.window, a.wnd->x.netName) == "ggcrop", "the title is right");
    check(a.wnd->x.read(a.wnd->x.window, a.wnd->x.netIcon).size() == sizeof kIconPixels, "it has its icons");

    char here[4096];
    if (!getcwd(here, sizeof here)) return 1;
    std::string clip = std::string("file://") + here + "/test_results/cl%69p.mp4\r\n";
    robot.drop(a.wnd->x.window, clip + clip, 300, 300);
    settle(a);
    if (!check(a.count() == 2 && a.player && a.player->picture(), "dropped files open (%d)", a.count())) return 1;
    robot.drop(a.wnd->x.window, clip, a.blockRect(1).left, a.blockRect(1).midY());
    settle(a);
    check(a.count() == 3 && a.active == 0, "or go between two blocks");
    robot.click(a.crossRect(a.blockRect(1)).midX(), a.crossRect(a.blockRect(1)).midY());
    check(a.count() == 2, "a click on the x removes one (%d left)", a.count());

    int y = a.rLine.midY();
    robot.move(a.xOf(100) + 1, y);
    robot.button(1, true);
    check(a.clip().cur == 100, "pressing the timeline goes there (%d)", a.clip().cur);
    robot.move(a.xOf(50) + 1, y);
    robot.move(a.xOf(50) + 1, 5);
    robot.button(1, false);
    settle(a);
    check(a.clip().cur == 50 && a.drag == App::hNone && shownNumber(a) == 50, "dragging too, even outside of it (%d)", a.clip().cur);
    same("the clip", L"test_results\\x_clip.png");

    robot.key('i');
    robot.key(0xff53);
    robot.key(0xff53, 0xffe1);
    check(a.clip().first == 50 && a.clip().cur == 61, "I, the arrows and Shift work (start %d, at %d)", a.clip().first, a.clip().cur);
    robot.key('o');
    check(a.clip().last == 61, "O sets the end (%d)", a.clip().last);
    robot.click(a.limitRect().midX(), a.limitRect().midY());
    check(a.typing && a.wnd->beam, "a click into the number starts typing, with a text cursor");
    for (uint32_t k : { (uint32_t)'1', (uint32_t)'2', 0xff08u, (uint32_t)'.', (uint32_t)'5', 0xff0du }) robot.key(k);
    check(!a.typing && a.limit == 1500000, "typing sets the limit (%lld)", (long long)a.limit);
    double width = a.clip().viewR - a.clip().viewL;
    robot.click(a.xOf(100), y, 4);
    check(a.clip().viewR - a.clip().viewL < width, "the wheel zooms");
    {
        SoundOut out;
        bool opened = out.open(48000);
        double start = msNow();
        int pieces = 0;
        std::string clock;
        for (int next = 0; opened && next < 5;) {
            while (int16_t* o = out.room()) { memset(o, 0, out.n * 4); out.send(); pieces++; }
            int64_t at = out.heard();
            if (msNow() - start > (next + 1) * 300) { next++; clock += std::to_string(at * 1000 / 48000) + " "; }
            out.wait();
        }
        say("  info    300 600 900 1200 1500 ms after the start it has played %sms, %d pieces of %d ms went in", clock.c_str(), pieces, out.n / 48);    }
    double begin = msNow(), want = 212 * kFrame;
    int pictures = 0, seen = -1;
    robot.click(a.rPlay.midX(), a.rPlay.midY());
    waitFor([&] {
        int n = shownNumber(a);
        pictures += n != seen;
        seen = n;
        return !a.player->playing;
    }, 12000);
    double took = (msNow() - begin) / 1000;
    check(a.active == 1 && a.clip().cur == a.clip().last && fabs(took - want) < .8, "Play runs through both clips, with sound (%.2f s of %.2f, %d of 212 pictures)", took, want, pictures);
    InFile pcm;
    double loudest = 0, quiet = 1;
    int beeps = 0;
    if (pcm.open(L"test_results\\heard.pcm")) {
        std::vector<int16_t> d((size_t)pcm.size / 2);
        pcm.read(0, d.data(), d.size() * 2);
        for (int16_t v : d) {
            loudest = std::max(loudest, fabs(v / 32768.));
            if (abs(v) < 10000) { quiet += 1 / 96000.; continue; }
            beeps += quiet > .1;
            quiet = 0;
        }
    }
    check(beeps >= 9 && beeps <= 11, "the sound went out (%d beeps, %.1f s of the last clip)", beeps, pcm.size / 192000.);

    a.wnd->x.resize(1500, 800);
    pump(300);
    settle(a);
    check(a.W == 1500 && a.H == 800, "follows a new size (%dx%d)", a.W, a.H);
    same("all of it", L"test_results\\x_big.png");

    DeleteFileW(kCutOut);
    robot.click(a.rExport.midX(), a.rExport.midY());
    settle(a);
    Movie k;
    check(openMovie(k, kCutOut) && k.frames() == 212, "exports (%d frames, %ls)", k.frames(), a.note.c_str());
    k.file.close();
    DeleteFileW(kCutOut);

    robot.x.tell(a.wnd->x.window, a.wnd->x.protocols, { a.wnd->x.deleteWindow, 0, 0, 0, 0 });
    MSG m;
    for (double end = msNow() + 2000; msNow() < end && !a.wnd->quit; Sleep(1)) while (PeekMessageW(&m, 0, 0, 0, PM_REMOVE)) DispatchMessageW(&m);
    check(a.wnd->quit, "closes when asked to");
    say(failures ? "%d FAILED" : "ALL OK", failures);
    fclose(logFile);
    return failures ? 1 : 0;
}
