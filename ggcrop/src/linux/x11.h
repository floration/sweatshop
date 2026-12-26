// Talks to the X server (on Wayland that is XWayland) directly over its socket, so ggcrop needs no library for its window.
// Requests are written, events come back in packets of 32 bytes.
#pragma once
#include <algorithm>
#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <initializer_list>
#include <string>
#include <vector>
#include <fcntl.h>
#include <netdb.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

struct X11 {
    struct Packet {
        uint8_t h[32];
        std::vector<uint8_t> more;

        uint32_t u32(int at) const { uint32_t v; memcpy(&v, h + at, 4); return v; }
        uint16_t u16(int at) const { uint16_t v; memcpy(&v, h + at, 2); return v; }
        int16_t i16(int at) const { return (int16_t)u16(at); }
        int type() const { return h[0] & 0x7f; }
    };
    struct Request {
        std::vector<uint8_t> b;

        Request(int op, int data = 0) { u8(op); u8(data); u16(0); }
        void put(const void* p, size_t n) { b.insert(b.end(), (const uint8_t*)p, (const uint8_t*)p + n); }
        void u8(int v) { b.push_back((uint8_t)v); }
        void u16(int v) { uint16_t x = (uint16_t)v; put(&x, 2); }
        void u32(uint32_t v) { put(&v, 4); }
        void text(const std::string& s) { put(s.data(), s.size()); }
    };
    enum { aAtom = 4, aCardinal = 6, aString = 31, aResources = 23, aHints = 40, aSizeHints = 41, aClass = 67 };

    int fd = -1;
    uint32_t root = 0, window = 0, visual = 0, gc = 0;
    int depth = 0, scale = 1;
    // atoms, in the order of kAtoms
    uint32_t protocols = 0, deleteWindow = 0, netName = 0, utf8 = 0, netIcon = 0, dndAware = 0, dndPosition = 0, dndStatus = 0, dndDrop = 0, dndFinished = 0, dndSelection = 0, dndCopy = 0, uriList = 0, dropped = 0;

    ~X11() { close(); }
    void close() { if (fd >= 0) ::close(fd); fd = -1; }
    bool on() const { return fd >= 0; }

    // ---------------------------------------------------------------- packets

    uint16_t send(Request& r) {
        while (r.b.size() & 3) r.b.push_back(0);
        uint16_t length = (uint16_t)(r.b.size() / 4);
        memcpy(&r.b[2], &length, 2);
        writeAll(r.b.data(), r.b.size());
        return ++sequence;
    }
    // the next event, waits for it. False = the connection is gone
    bool next(Packet& p) {
        if (!early.empty()) { p = std::move(early.front()); early.pop_front(); return true; }
        return receive(p);
    }
    bool pending() const {
        if (!early.empty()) return true;
        pollfd f = { fd, POLLIN, 0 };
        return fd >= 0 && poll(&f, 1, 0) > 0;
    }
    bool ask(Request& r, Packet& p) {
        uint16_t mine = send(r);
        while (receive(p)) {
            if (p.type() == 1 && p.h[0] == 1 && p.u16(2) == mine) return true;
            if (p.h[0] == 0 && p.u16(2) == mine) return false;
            if (p.h[0] > 1) early.push_back(p);
        }
        return false;
    }

    // ---------------------------------------------------------------- connecting

    bool connect() {
        const char* name = getenv("DISPLAY");
        const char* colon = name ? strrchr(name, ':') : 0;
        if (!colon) return false;
        std::string host(name, colon);
        int number = atoi(colon + 1), screen = 0;
        if (const char* dot = strchr(colon, '.')) screen = atoi(dot + 1);
        if (host.empty() || host == "unix") openLocal(number); else openRemote(host, number);
        if (fd < 0) return false;
        if (!hello(number, screen)) { close(); return false; }
        static const char* const kAtoms[] = { "WM_PROTOCOLS", "WM_DELETE_WINDOW", "_NET_WM_NAME", "UTF8_STRING", "_NET_WM_ICON", "XdndAware", "XdndPosition", "XdndStatus", "XdndDrop", "XdndFinished", "XdndSelection", "XdndActionCopy", "text/uri-list", "GGCROP_DROP" };
        uint32_t* to[] = { &protocols, &deleteWindow, &netName, &utf8, &netIcon, &dndAware, &dndPosition, &dndStatus, &dndDrop, &dndFinished, &dndSelection, &dndCopy, &uriList, &dropped };
        for (int i = 0; i < 14; i++) *to[i] = atom(kAtoms[i]);
        readKeys();
        readScale();
        return on();
    }

    // ---------------------------------------------------------------- the window

    void create(int w, int h, int minW, int minH, const std::vector<uint32_t>& icon) {
        window = newId();
        Request r(1, depth);
        r.u32(window); r.u32(root);
        r.u16(0); r.u16(0); r.u16(w); r.u16(h); r.u16(0); r.u16(1);
        r.u32(visual);
        r.u32(1 | 1 << 3 | 1 << 4 | 1 << 11 | 1 << 13);
        r.u32(0);               // no background, so nothing flickers
        r.u32(0);               // border
        r.u32(1);               // what is there stays at the top left when the size changes
        // keys, buttons, enter, leave, motion, expose, size, focus
        r.u32(1 | 2 | 4 | 8 | 0x10 | 0x20 | 0x40 | 0x8000 | 0x20000 | 0x200000);
        r.u32(colormap);
        send(r);
        gc = newId();
        Request g(55);
        g.u32(gc); g.u32(window); g.u32(0);
        send(g);

        std::vector<uint32_t> hints(18);
        hints[0] = 16 | 8;      // smallest size, size
        hints[3] = w; hints[4] = h; hints[5] = minW; hints[6] = minH;
        property(aHints, aSizeHints, 32, hints.data(), hints.size());
        const uint32_t wantsKeys[9] = { 1, 1 };
        property(35, 35, 32, wantsKeys, 9);
        property(aClass, aString, 8, "ggcrop\0ggcrop", 14);
        property(protocols, aAtom, 32, &deleteWindow, 1);
        property(netIcon, aCardinal, 32, icon.data(), icon.size());
        uint32_t dndVersion = 5;
        property(dndAware, aAtom, 32, &dndVersion, 1);
    }
    void show() { Request r(8); r.u32(window); send(r); }
    void title(const std::string& s) {
        property(39, aString, 8, s.data(), s.size());
        property(netName, utf8, 8, s.data(), s.size());
    }
    void resize(int w, int h) { Request r(12); r.u32(window); r.u16(4 | 8); r.u16(0); r.u32(w); r.u32(h); send(r); }
    void cursor(bool beam) {
        if (beam && !beamCursor) {
            uint32_t font = newId();
            beamCursor = newId();
            Request f(45);
            f.u32(font); f.u16(6); f.u16(0); f.text("cursor");
            send(f);
            Request c(94);
            c.u32(beamCursor); c.u32(font); c.u32(font); c.u16(152); c.u16(153);
            for (int v : { 0, 0, 0, 65535, 65535, 65535 }) c.u16(v);
            send(c);
        }
        Request r(2);
        r.u32(window); r.u32(1 << 14); r.u32(beam ? beamCursor : 0);
        send(r);
    }
    // rows of 0x00RRGGBB, in pieces because a request can't be bigger than 256 KB
    void draw(const uint32_t* px, int w, int h) {
        int most = std::max(1, (int)((maxRequest - 24) / 4 / w));
        for (int y = 0; y < h; y += most) {
            int rows = std::min(most, h - y);
            Request r(72, 2);
            r.u32(window); r.u32(gc); r.u16(w); r.u16(rows); r.u16(0); r.u16(y); r.u8(0); r.u8(depth); r.u16(0);
            r.put(px + (size_t)y * w, (size_t)w * rows * 4);
            send(r);
        }
    }

    // ---------------------------------------------------------------- keys

    // level: 0 plain, 1 with Shift. The active keyboard layout is in the event's state
    uint32_t keysym(int code, int state, int level) const {
        if (code < minKey || !perKey) return 0;
        auto at = [&](int column) -> uint32_t { size_t i = (size_t)(code - minKey) * perKey + column; return column < perKey && i < keysyms.size() ? keysyms[i] : 0; };
        int group = (state >> 13 & 3) * 2;
        uint32_t s = at(group + level);
        if (!s && level) s = at(group);
        return s ? s : at(level) ? at(level) : at(0);
    }
    // on a Cyrillic or Greek keyboard: the Latin letter of the same key
    uint32_t latin(int code, int state) const {
        uint32_t s = keysym(code, state, 0);
        for (int g = 0; g < 4 && s > 0xff && s < 0xfe00; g++) s = keysym(code, g << 13, 0);
        return s;
    }
    void readKeys() {
        Request r(101);
        r.u8(minKey); r.u8(maxKey - minKey + 1); r.u16(0);
        Packet p;
        if (!ask(r, p)) return;
        perKey = p.h[1];
        keysyms.resize(p.more.size() / 4);
        memcpy(keysyms.data(), p.more.data(), keysyms.size() * 4);
    }

    // ---------------------------------------------------------------- files dropped on the window

    // from the screen to the window
    bool translate(int& x, int& y) {
        Request r(40);
        r.u32(root); r.u32(window); r.u16(x); r.u16(y);
        Packet p;
        if (!ask(r, p)) return false;
        x = p.i16(12);
        y = p.i16(14);
        return true;
    }
    void tell(uint32_t to, uint32_t type, std::initializer_list<uint32_t> data) {
        Request r(25);
        r.u32(to); r.u32(0);
        r.u8(33); r.u8(32); r.u16(0); r.u32(to); r.u32(type);
        for (uint32_t v : data) r.u32(v);
        send(r);
    }
    void askForDrop(uint32_t time) { Request r(24); r.u32(window); r.u32(dndSelection); r.u32(uriList); r.u32(dropped); r.u32(time); send(r); }
    std::string read(uint32_t win, uint32_t property) {
        std::string s;
        for (uint32_t at = 0;;) {
            Request r(20);
            r.u32(win); r.u32(property); r.u32(0); r.u32(at); r.u32(65536);
            Packet p;
            if (!ask(r, p) || !p.h[1]) return s;
            size_t n = std::min<size_t>((size_t)p.u32(16) * (p.h[1] / 8), p.more.size());
            s.append((const char*)p.more.data(), n);
            if (!p.u32(12) || !n) return s;
            at += (uint32_t)n / 4;
        }
    }

private:
    uint32_t idBase = 0, ids = 0, colormap = 0, beamCursor = 0;
    uint16_t sequence = 0;
    size_t maxRequest = 65536;
    int minKey = 8, maxKey = 255, perKey = 0;
    std::vector<uint32_t> keysyms;
    std::deque<Packet> early;           // events that came while we waited for an answer

    uint32_t newId() { return idBase | ++ids; }

    bool writeAll(const uint8_t* p, size_t n) {
        while (n && fd >= 0) {
            ssize_t k = ::send(fd, p, n, MSG_NOSIGNAL);
            if (k < 0 && errno == EINTR) continue;
            if (k <= 0) return false;
            p += k;
            n -= k;
        }
        return n == 0;
    }
    bool readAll(void* d, size_t n) {
        uint8_t* p = (uint8_t*)d;
        while (n) {
            ssize_t k = ::read(fd, p, n);
            if (k < 0 && errno == EINTR) continue;
            if (k <= 0) return false;
            p += k;
            n -= k;
        }
        return true;
    }
    bool receive(Packet& p) {
        p.more.clear();
        if (fd < 0 || !readAll(p.h, 32)) return false;
        if (p.h[0] != 1 && p.type() != 35) return true;
        p.more.resize((size_t)p.u32(4) * 4);
        return readAll(p.more.data(), p.more.size());
    }
    void property(uint32_t name, uint32_t type, int bits, const void* d, size_t count) {
        Request r(18, 0);
        r.u32(window); r.u32(name); r.u32(type); r.u8(bits); r.u8(0); r.u16(0); r.u32((uint32_t)count);
        r.put(d, count * bits / 8);
        send(r);
    }
    uint32_t atom(const std::string& name) {
        Request r(16);
        r.u16((int)name.size()); r.u16(0); r.text(name);
        Packet p;
        return ask(r, p) ? p.u32(8) : 0;
    }

    void openLocal(int number) {
        std::string path = "/tmp/.X11-unix/X" + std::to_string(number);
        for (bool hidden : { true, false }) {           // hidden: Linux' sockets without a file
            sockaddr_un a = {};
            a.sun_family = AF_UNIX;
            memcpy(a.sun_path + hidden, path.data(), path.size());
            fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
            if (fd >= 0 && ::connect(fd, (sockaddr*)&a, (socklen_t)(offsetof(sockaddr_un, sun_path) + hidden + path.size())) == 0) return;
            close();
        }
    }
    void openRemote(const std::string& host, int number) {
        addrinfo want = {}, * list = 0;
        want.ai_socktype = SOCK_STREAM;
        if (getaddrinfo(host.c_str(), std::to_string(6000 + number).c_str(), &want, &list)) return;
        for (addrinfo* a = list; a && fd < 0; a = a->ai_next) {
            fd = socket(a->ai_family, SOCK_STREAM | SOCK_CLOEXEC, 0);
            if (fd >= 0 && ::connect(fd, a->ai_addr, a->ai_addrlen)) close();
        }
        freeaddrinfo(list);
    }
    // the password for this display, out of ~/.Xauthority
    static std::string cookie(int number) {
        std::string path, best;
        if (const char* p = getenv("XAUTHORITY")) path = p;
        else if (const char* home = getenv("HOME")) path = std::string(home) + "/.Xauthority";
        FILE* f = fopen(path.c_str(), "rb");
        if (!f) return best;
        char here[256] = "";
        gethostname(here, 255);
        int rank = -1;
        for (;;) {
            int family = fgetc(f) << 8;
            family |= fgetc(f);
            std::string part[4];            // address, display number, kind, password
            for (auto& s : part) {
                int n = fgetc(f) << 8;
                n |= fgetc(f);
                if (feof(f)) break;
                s.resize(n);
                if (n && fread(&s[0], 1, n, f) != (size_t)n) break;
            }
            if (feof(f)) break;
            if (part[2] != "MIT-MAGIC-COOKIE-1" || (!part[1].empty() && atoi(part[1].c_str()) != number)) continue;
            int r = part[0] == here ? 2 : family == 0xffff ? 1 : 0;
            if (r > rank) { rank = r; best = part[3]; }
        }
        fclose(f);
        return best;
    }
    bool hello(int number, int screen) {
        std::string password = cookie(number), kind = password.empty() ? "" : "MIT-MAGIC-COOKIE-1";
        Request r('l');
        r.b.resize(2);
        r.u16(11); r.u16(0); r.u16((int)kind.size()); r.u16((int)password.size()); r.u16(0);
        for (auto& s : { kind, password }) { r.text(s); while (r.b.size() & 3) r.u8(0); }
        uint8_t head[8];
        if (!writeAll(r.b.data(), r.b.size()) || !readAll(head, 8)) return false;
        std::vector<uint8_t> d((head[6] | head[7] << 8) * 4);
        if (!readAll(d.data(), d.size()) || head[0] != 1 || d.size() < 32) return false;

        auto u16 = [&](size_t at) { return at + 2 <= d.size() ? d[at] | d[at + 1] << 8 : 0; };
        auto u32 = [&](size_t at) { return (uint32_t)u16(at) | (uint32_t)u16(at + 2) << 16; };
        idBase = u32(4);
        maxRequest = (size_t)u16(18) * 4;
        minKey = d[26];
        maxKey = d[27];
        size_t at = 32 + ((u16(16) + 3) & ~3) + d[21] * 8;
        for (int s = 0; s < d[20] && at + 40 <= d.size(); s++) {
            uint32_t thisRoot = u32(at), rootColors = u32(at + 4), rootVisual = u32(at + 32);
            int depths = d[at + 39];
            at += 40;
            if (s == 0 || s == screen) { root = thisRoot; visual = 0; }
            for (int i = 0; i < depths && at + 8 <= d.size(); i++) {
                int bits = d[at], visuals = u16(at + 2);
                at += 8;
                for (int v = 0; v < visuals && at + 24 <= d.size(); v++, at += 24) {
                    bool fits = bits == 24 && d[at + 4] == 4 && u32(at + 8) == 0xff0000 && u32(at + 16) == 0xff;
                    if (root != thisRoot || !fits || (visual && u32(at) != rootVisual)) continue;
                    visual = u32(at);
                    depth = bits;
                    colormap = visual == rootVisual ? rootColors : 0;
                }
            }
        }
        if (!visual) return false;
        if (!colormap) {
            colormap = newId();
            Request c(78);
            c.u32(colormap); c.u32(root); c.u32(visual);
            send(c);
        }
        return true;
    }
    // desktops with enlarged text say so in the resource "Xft.dpi"
    void readScale() {
        std::string s = "\n" + read(root, aResources);
        size_t at = s.find("\nXft.dpi:");
        if (at != std::string::npos) scale = std::max(1, (atoi(s.c_str() + at + 9) + 48) / 96);
    }
};
