// The window on Linux. A window manager has the last word about its size and place and answers a little later, so a
// change we ask for counts at once, and what is reported afterwards corrects it.
#pragma once
#include "../screen.h"
#include "system.h"
#include "x11.h"
#include "icon.inc"
#include <sys/ipc.h>
#include <sys/shm.h>

class Window {
    static constexpr double OURS = 0.7;     // for so many seconds after a request, changes are the answer to it
    static constexpr double HOLD = 0.15;    // and for so long an answer that doesn't fit may belong to the request before

    WindowEvents* on = nullptr;
    X11 x;
    uint32_t win = 0, gc = 0;
    Point pos;                  // the client area's corner on the screen
    Size size = {400, 300}, heldSize;
    Rect extents;               // how thick the frame is on each side
    bool frameKnown = false, mapped = false, maxed = false, dirty = true, posKnown = true, closed = false, held = false, refit = false;
    double placedAt = -10, changedAt = -10, shownAt = -10;
    uint16_t placeNumber = 0;
    Size hintsFor;
    uint32_t shapes[3] = {};
    int shape = 0;
    Point pointerAt;
    bool pointerKnown = false, anyDrag = false;
    Point dragTo;

    std::vector<Rect> monitors, areas;

    // the picture: in memory shared with the server when that works, or sent through the socket
    std::vector<uint32_t> plain;
    uint32_t* bits = nullptr;
    size_t capacity = 0;
    int bw = 0, bh = 0, shm = 0;
    uint32_t segment = 0;
    bool underway = false;

public:
    Size least;                 // smallest client size

    bool create(WindowEvents* events, bool = false) {
        on = events;
        if (!x.connect()) {
            fprintf(stderr, "ggimage: there is no X server to show a window on (on Wayland that is XWayland)\n");
            return false;
        }
        readMonitors();
        Rect a = work();
        pos = {(a.l + a.r - size.w) / 2, (a.t + a.b - size.h) / 2};
        win = x.newId();
        X11::Request r(1, x.depth);
        r.u32(win); r.u32(x.root);
        r.u16(pos.x); r.u16(pos.y); r.u16(size.w); r.u16(size.h); r.u16(0); r.u16(1);
        r.u32(x.visual);
        r.u32(1 | 1 << 3 | 1 << 4 | 1 << 11 | 1 << 13);
        r.u32(0);               // no background, so nothing flickers
        r.u32(0);               // border
        r.u32(1);               // what is there stays at the top left when the size changes
        // buttons, motion with a button down, expose, structure, property
        r.u32(4 | 8 | 0x2000 | 0x8000 | 0x20000 | 0x400000);
        r.u32(x.colormap);
        x.send(r);
        gc = x.newId();
        X11::Request g(55);
        g.u32(gc); g.u32(win); g.u32(1 << 16); g.u32(0);
        x.send(g);
        // changes of the desktop: work area, monitors
        X11::Request w(2);
        w.u32(x.root); w.u32(1 << 11); w.u32(0x400000 | 0x20000);
        x.send(w);
        uint32_t wantsKeys[9] = {1, 1};
        x.property(win, X11::aHints, X11::aHints, 32, wantsKeys, 9);
        x.property(win, X11::aClass, X11::aString, 8, "ggimage\0ggimage", 16);
        uint32_t close = x.atom("WM_DELETE_WINDOW");
        x.property(win, x.atom("WM_PROTOCOLS"), X11::aAtom, 32, &close, 1);
        // each size: width, height, pixels
        std::vector<uint32_t> icon;
        for (int n : {16, 32, 48, 64, 128}) {
            int from = n == 16 || n == 48 ? 16 : 32, z = n / from;
            icon.insert(icon.end(), 2, (uint32_t)n);
            for (int i = 0; i < n * n; i++) icon.push_back((from == 16 ? kIcon16 : kIcon32)[i / n / z * from + i % n / z]);
        }
        x.property(win, x.atom("_NET_WM_ICON"), X11::aCardinal, 32, icon.data(), icon.size());
        shm = x.extension("MIT-SHM");
        askForFrame();
        return x.fd >= 0;
    }
    void show() {
        sendHints();
        X11::Request r(8);
        r.u32(win);
        x.send(r);
        shownAt = placedAt = seconds();
    }
    void run() { while (step(-1)) {} }

    // Handles what has come in and draws once. wait: milliseconds for the first event. False = closed
    bool step(int wait) {
        if (dirty && mapped && !x.pending()) draw();
        double due = nextDue();
        if (due > 0) { int ms = std::max(0, (int)((due - seconds()) * 1000) + 1); wait = wait < 0 ? ms : std::min(wait, ms); }
        X11::Packet p;
        bool some = x.pending(wait);
        if (some) do {
            if (!x.next(p)) return false;
            // only the last of many small movements counts
            if (p.type() != 6 && anyDrag) { anyDrag = false; on->drag(dragTo); }
            event(p);
        } while (!closed && x.pending());
        if (anyDrag) { anyDrag = false; on->drag(dragTo); }
        timers();
        return !closed && x.fd >= 0;
    }

    // ---- where and how big
    bool stuck() const { return maxed; }
    Size client() const { return size; }
    Point origin() { findOut(); return pos; }
    Point cursor() {
        if (!pointerKnown) x.pointer(pointerAt.x, pointerAt.y);
        return pointerAt;
    }
    double scale() {
        std::string s = "\n" + x.read(x.root, X11::aResources);
        size_t at = s.find("\nXft.dpi:");
        double dpi = at == s.npos ? 96 : atof(s.c_str() + at + 9);
        return dpi >= 48 && dpi <= 960 ? dpi / 96 : 1;
    }
    Rect frame() const { return {-extents.l, -extents.t, extents.r, extents.b}; }
    Rect outer() { Point o = origin(); return {o.x - extents.l, o.y - extents.t, o.x + size.w + extents.r, o.y + size.h + extents.b}; }
    Rect work() {
        // the monitor that the middle of the window is on, before there is one: the pointer
        Point c = {pos.x + size.w / 2, pos.y + size.h / 2};
        if (!win) c = cursor();
        Rect m = monitors[0];
        int64_t best = INT64_MAX;
        for (const Rect& r : monitors) {
            int64_t dx = std::max({r.l - c.x, c.x - r.r + 1, 0}), dy = std::max({r.t - c.y, c.y - r.b + 1, 0});
            if (dx + dy < best) { best = dx + dy; m = r; }
        }
        Rect result = m;
        int64_t most = 0;
        for (const Rect& a : areas) {
            Rect k = {std::max(a.l, m.l), std::max(a.t, m.t), std::min(a.r, m.r), std::min(a.b, m.b)};
            int64_t s = k.w() > 0 && k.h() > 0 ? (int64_t)k.w() * k.h() : 0;
            if (s > most) { most = s; result = k; }
        }
        return result;
    }
    Rect maximized() { return work(); }
    void place(const Rect& r) {
        Point p = {r.l + extents.l, r.t + extents.t};
        Size s = {std::max(1, r.w() - extents.l - extents.r), std::max(1, r.h() - extents.t - extents.b)};
        if (!held && s.w == size.w && s.h == size.h && p.x == pos.x && p.y == pos.y) return;
        pos = p;
        size = s;
        posKnown = true;
        held = false;
        if (!mapped) sendHints();
        X11::Request c(12);
        c.u32(win); c.u16(15); c.u16(0); c.u32((uint32_t)p.x); c.u32((uint32_t)p.y); c.u32((uint32_t)s.w); c.u32((uint32_t)s.h);
        placeNumber = x.send(c);
        placedAt = seconds();
        dirty = true;
    }

    // ---- what it shows
    void title(const std::string& s) {
        std::string t = clean(s);
        for (uint32_t name : {(uint32_t)X11::aName, x.atom("_NET_WM_NAME")}) x.property(win, name, x.atom("UTF8_STRING"), 8, t.data(), t.size());
    }
    void redraw() { dirty = true; }
    void redrawNow() {}         // when there is nothing else to do, see step()
    void busy(bool b) { look(b ? 1 : 0); }
    void grabbing(bool b) { look(b ? 2 : 0); }

    bool canvas(Target& t) {
        size_t need = (size_t)size.w * size.h;
        if (underway) { x.sync(); underway = false; }       // the server still reads the last one
        if (need > capacity || !bits) {
            release();
            capacity = need + need / 4;
            if (!share(capacity * 4)) {
                try { plain.resize(capacity); } catch (const std::bad_alloc&) { capacity = 0; return false; }
                bits = plain.data();
            }
        }
        bw = size.w;
        bh = size.h;
        t = {bits, bw, bh};
        return true;
    }
    void present() {
        if (segment) {
            X11::Request r(shm, 3);
            r.u32(win); r.u32(gc);
            r.u16(bw); r.u16(bh); r.u16(0); r.u16(0); r.u16(bw); r.u16(bh); r.u16(0); r.u16(0);
            r.u8(x.depth); r.u8(2); r.u8(0); r.u8(0); r.u32(segment); r.u32(0);
            x.send(r);
            underway = true;
            return;
        }
        // in pieces, because a request can't be bigger than 256 KB
        int most = std::max(1, (int)((x.maxRequest - 24) / 4 / (size_t)bw)), wide = (int)std::min<size_t>((size_t)bw, (x.maxRequest - 24) / 4);
        for (int y = 0; y < bh; y += most) for (int l = 0; l < bw; l += wide) {
            int rows = std::min(most, bh - y), n = std::min(wide, bw - l);
            X11::Request r(72, 2);
            r.b.reserve((size_t)n * rows * 4 + 24);
            r.u32(win); r.u32(gc); r.u16(n); r.u16(rows); r.u16(l); r.u16(y); r.u8(0); r.u8(x.depth); r.u16(0);
            for (int k = 0; k < rows; k++) r.put(bits + (size_t)(y + k) * bw + l, (size_t)n * 4);
            x.send(r);
        }
    }

    uint32_t id() const { return win; }
    bool shared() const { return segment != 0; }

private:
    void draw() {
        dirty = false;
        Target t;
        if (!canvas(t)) return;
        on->paint(t);
        present();
    }

    // ---------------------------------------------------------------- events

    void event(const X11::Packet& p) {
        switch (p.type()) {
        case 4: case 5: {       // button down, up
            if (p.u32(12) != win) return;
            pointerAt = {p.i16(20), p.i16(22)};
            pointerKnown = true;
            Point at = {p.i16(24), p.i16(26)};
            int b = p.h[1];
            if (b >= 1 && b <= 3) {
                Button k = b == 1 ? LeftButton : b == 2 ? MiddleButton : RightButton;
                if (p.type() == 4) on->press(k, at); else on->release(k, at);
            }
            if (p.type() == 4 && (b == 4 || b == 5)) on->wheel(b == 4 ? 1 : -1);
            break;
        }
        case 6:
            pointerAt = {p.i16(20), p.i16(22)};
            pointerKnown = true;
            dragTo = {p.i16(24), p.i16(26)};
            anyDrag = true;
            break;
        case 12: dirty = true; break;
        case 18: if (p.u32(8) == win) { mapped = false; on->cancel(); } break;
        case 19: if (p.u32(8) == win) { mapped = true; dirty = true; } break;
        case 22:
            if (p.u32(8) == win) configured(p);
            else if (p.u32(8) == x.root) { x.screenW = p.u16(20); x.screenH = p.u16(22); readMonitors(); }
            break;
        case 28: propertyChanged(p.u32(4), p.u32(8)); break;
        case 33: if (p.u32(12) == x.atom("WM_DELETE_WINDOW")) closed = true; break;
        case 17: if (p.u32(8) == win) closed = true; break;
        }
    }

    void configured(const X11::Packet& p) {
        double now = seconds();
        // from before our last request
        if (now - placedAt < OURS && (int16_t)(p.u16(2) - placeNumber) < 0) return;
        changedAt = now;
        Size s = {std::max(1, (int)p.u16(20)), std::max(1, (int)p.u16(22))};
        if (now - placedAt < HOLD && (s.w != size.w || s.h != size.h)) { held = true; heldSize = s; return; }
        Point before = pos;
        if (p.sent()) { pos = {p.i16(16), p.i16(18)}; posKnown = true; }
        else posKnown = false;              // then the place is measured from its frame
        held = false;
        accept(s, before);
    }
    void accept(Size s, Point before) {
        bool other = s.w != size.w || s.h != size.h, ours = seconds() - placedAt < OURS;
        size = s;
        if (other) { dirty = true; on->resized(); }
        if (ours || maxed || refit) return;
        findOut();
        if (other || pos.x != before.x || pos.y != before.y) on->moved(other);
    }
    void findOut() {
        if (posKnown || seconds() - placedAt < HOLD) return;
        posKnown = true;
        x.originOf(win, pos.x, pos.y);
    }
    double nextDue() const {
        double t = 0;
        auto at = [&](double v) { t = t ? std::min(t, v) : v; };
        if (held) at(placedAt + HOLD);
        if (refit) at(changedAt + 0.25);
        return t;
    }
    void timers() {
        double now = seconds();
        if (held && now >= placedAt + HOLD) { held = false; posKnown = false; accept(heldSize, pos); }
        // not while it is still being dragged away from the top of the screen
        if (refit && now >= changedAt + 0.25) { refit = false; if (!maxed) on->refit(); }
    }

    void propertyChanged(uint32_t w, uint32_t name) {
        if (w == x.root) {
            for (const char* n : {"_NET_WORKAREA", "_NET_CURRENT_DESKTOP"}) if (name == x.atom(n)) { readAreas(); return; }
            return;
        }
        if (w != win) return;
        if (name == x.atom("_NET_FRAME_EXTENTS")) {
            Rect old = extents;
            readFrame();
            bool other = old.l != extents.l || old.t != extents.t || old.r != extents.r || old.b != extents.b;
            // only now we learn how big the frame is, so the first fit was a guess
            if (other && !maxed && seconds() - shownAt < 1) { refit = true; changedAt = seconds(); }
        }
        if (name == x.atom("_NET_WM_STATE")) {
            bool h = false, v = false, full = false, was = maxed;
            for (uint32_t a : x.numbers(win, name)) {
                h |= a == x.atom("_NET_WM_STATE_MAXIMIZED_HORZ");
                v |= a == x.atom("_NET_WM_STATE_MAXIMIZED_VERT");
                full |= a == x.atom("_NET_WM_STATE_FULLSCREEN");
            }
            maxed = (h && v) || full;
            if (maxed) refit = held = false;
            if (was && !maxed) { refit = true; changedAt = seconds(); }
        }
    }

    // ---------------------------------------------------------------- the desktop

    void readFrame() {
        auto e = x.numbers(win, x.atom("_NET_FRAME_EXTENTS"));     // left, right, top, bottom
        if (e.size() < 4) return;
        auto sane = [](uint32_t v) { return (int)std::min(v, 500u); };
        extents = {sane(e[0]), sane(e[2]), sane(e[1]), sane(e[3])};
        frameKnown = true;
    }
    void askForFrame() {
        if (x.numbers(x.root, x.atom("_NET_SUPPORTING_WM_CHECK")).empty()) return;
        uint32_t request = x.atom("_NET_REQUEST_FRAME_EXTENTS"), can = x.atom("_NET_SUPPORTED");
        auto all = x.numbers(x.root, can);
        if (std::find(all.begin(), all.end(), request) == all.end()) return;
        x.tell(x.root, win, request, {});
        for (double end = seconds() + 0.25; !frameKnown && seconds() < end;) {
            X11::Packet p;
            if (x.pending(20) && x.next(p) && p.type() == 28 && p.u32(4) == win && p.u32(8) == x.atom("_NET_FRAME_EXTENTS")) readFrame();
        }
    }
    void readMonitors() {
        monitors.clear();
        if (int xinerama = x.extension("XINERAMA")) {
            X11::Request r(xinerama, 5);
            X11::Packet p;
            if (x.ask(r, p)) for (size_t i = 0; i < p.u32(8) && i * 8 + 8 <= p.more.size(); i++) {
                int16_t v[4];
                memcpy(v, &p.more[i * 8], 8);
                if (v[2] && v[3]) monitors.push_back({v[0], v[1], v[0] + (uint16_t)v[2], v[1] + (uint16_t)v[3]});
            }
        }
        if (monitors.empty()) monitors.push_back({0, 0, x.screenW, x.screenH});
        readAreas();
    }
    void readAreas() {
        areas.clear();
        auto desk = x.numbers(x.root, x.atom("_NET_CURRENT_DESKTOP"));
        size_t d = desk.empty() ? 0 : desk[0];
        // GNOME says it for each monitor, the others for all of them together
        auto v = x.numbers(x.root, x.atom("_GTK_WORKAREAS_D" + std::to_string(d)));
        if (v.size() < 4) {
            v = x.numbers(x.root, x.atom("_NET_WORKAREA"));
            if (v.size() < 4) return;
            size_t at = v.size() >= d * 4 + 4 ? d * 4 : 0;
            v = {v[at], v[at + 1], v[at + 2], v[at + 3]};
        }
        for (size_t i = 0; i + 4 <= v.size(); i += 4) areas.push_back({(int)v[i], (int)v[i + 1], (int)(v[i] + v[i + 2]), (int)(v[i + 1] + v[i + 3])});
    }
    void sendHints() {
        std::vector<uint32_t> h(18);
        h[0] = 1 | 4 | 8 | 16 | 512;        // place, size, smallest size, what the place means: the client area's own
        h[1] = (uint32_t)pos.x; h[2] = (uint32_t)pos.y; h[3] = (uint32_t)size.w; h[4] = (uint32_t)size.h;
        h[5] = (uint32_t)least.w; h[6] = (uint32_t)least.h;
        h[17] = 10;
        x.property(win, X11::aNormalHints, X11::aSizeHints, 32, h.data(), h.size());
    }

    // ---------------------------------------------------------------- drawing

    bool share(size_t bytes) {
        if (!shm || bytes > 1u << 30) return false;
        int id = shmget(IPC_PRIVATE, bytes, IPC_CREAT | 0600);
        if (id < 0) { shm = 0; return false; }
        void* p = shmat(id, nullptr, 0);
        if (p == (void*)-1) { shmctl(id, IPC_RMID, nullptr); shm = 0; return false; }
        uint32_t s = x.newId();
        X11::Request r(shm, 1);
        r.u32(s); r.u32((uint32_t)id); r.u8(1); r.u8(0); r.u16(0);
        bool ok = x.sync(x.send(r));        // a server on another PC says no here
        shmctl(id, IPC_RMID, nullptr);      // gone as soon as both have let go
        if (!ok) { shmdt(p); shm = 0; return false; }
        bits = (uint32_t*)p;
        segment = s;
        return true;
    }
    void release() {
        if (segment) {
            X11::Request r(shm, 2);
            r.u32(segment);
            x.send(r);
            shmdt(bits);
            segment = 0;
        }
        std::vector<uint32_t>().swap(plain);
        bits = nullptr;
    }
    void look(int s) {          // 0 arrow, 1 watch, 2 cross of arrows
        if (s == shape) return;
        shape = s;
        if (s && !shapes[s]) shapes[s] = x.cursor(s == 1 ? 150 : 52);
        X11::Request r(2);
        r.u32(win); r.u32(1 << 14); r.u32(shapes[s]);
        x.send(r);
    }
    // names on Linux are any bytes, a title has to be UTF-8
    static std::string clean(const std::string& s) {
        std::string r;
        for (size_t i = 0; i < s.size();) {
            uint8_t c = (uint8_t)s[i];
            size_t n = c < 0x80 ? 1 : c >= 0xc2 && c < 0xe0 ? 2 : c >= 0xe0 && c < 0xf0 ? 3 : c >= 0xf0 && c < 0xf5 ? 4 : 0;
            bool ok = n && i + n <= s.size() && c >= 32 && c != 127;
            for (size_t k = 1; k < n && ok; k++) ok = ((uint8_t)s[i + k] & 0xc0) == 0x80;
            if (ok) { r.append(s, i, n); i += n; } else { r += "\xef\xbf\xbd"; i++; }
        }
        return r;
    }
};
