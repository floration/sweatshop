// Talks to the X server (on Wayland that is XWayland) directly over its socket, so no library is needed for the window.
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
#include <map>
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
        bool sent() const { return h[0] & 0x80; }       // by another program, not by the server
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
    enum { aAtom = 4, aCardinal = 6, aString = 31, aResources = 23, aHints = 35, aNormalHints = 40, aSizeHints = 41, aName = 39, aClass = 67 };

    int fd = -1;
    uint32_t root = 0, visual = 0, colormap = 0;
    int depth = 0, screenW = 0, screenH = 0;
    size_t maxRequest = 65536;

    ~X11() { close(); }
    void close() { if (fd >= 0) ::close(fd); fd = -1; }

    // ---------------------------------------------------------------- packets

    // its number, answers and events carry that
    uint16_t send(Request& r) {
        while (r.b.size() & 3) r.b.push_back(0);
        uint16_t length = (uint16_t)(r.b.size() / 4);
        memcpy(&r.b[2], &length, 2);
        if (!writeAll(r.b.data(), r.b.size())) close();
        return ++sequence;
    }
    // the next event, waits for it. False = the connection is gone
    bool next(Packet& p) {
        if (!early.empty()) { p = std::move(early.front()); early.pop_front(); return true; }
        return receive(p);
    }
    // wait: milliseconds, -1 = as long as it takes
    bool pending(int wait = 0) const {
        if (!early.empty()) return true;
        pollfd f = {fd, POLLIN, 0};
        return fd >= 0 && poll(&f, 1, wait) > 0;
    }
    bool ask(Request& r, Packet& p) {
        uint16_t mine = send(r);
        while (receive(p)) {
            if (p.h[0] == 1 && p.u16(2) == mine) return true;
            if (p.h[0] == 0 && p.u16(2) == mine) return false;
            if (p.h[0] > 1) early.push_back(p);
        }
        return false;
    }
    // everything sent so far has happened. False if the request numbered `about` went wrong
    bool sync(int about = -1) {
        Request r(43);
        uint16_t mine = send(r);
        Packet p;
        bool fine = true;
        while (receive(p)) {
            if (p.h[0] == 1 && p.u16(2) == mine) return fine;
            if (p.h[0] == 0 && p.u16(2) == about) fine = false;
            if (p.h[0] > 1) early.push_back(p);
        }
        return false;
    }

    // ---------------------------------------------------------------- connecting

    bool connect() {
        const char* name = getenv("DISPLAY");
        const char* colon = name ? strrchr(name, ':') : nullptr;
        if (!colon) return false;
        std::string host(name, colon);
        int number = atoi(colon + 1), screen = 0;
        if (const char* dot = strchr(colon, '.')) screen = atoi(dot + 1);
        if (host.empty() || host == "unix") openLocal(number); else openRemote(host, number);
        if (fd >= 0 && !hello(number, screen)) close();
        return fd >= 0;
    }

    // ---------------------------------------------------------------- small things

    uint32_t newId() { return idBase | ++ids; }
    uint32_t atom(const std::string& name) {
        uint32_t& a = atoms[name];
        if (a) return a;
        Request r(16);
        r.u16((int)name.size()); r.u16(0); r.text(name);
        Packet p;
        return a = ask(r, p) ? p.u32(8) : 0;
    }
    // the number its requests start with, 0 = there is no such extension
    int extension(const std::string& name) {
        Request r(98);
        r.u16((int)name.size()); r.u16(0); r.text(name);
        Packet p;
        return ask(r, p) && p.h[8] ? p.h[9] : 0;
    }
    void property(uint32_t win, uint32_t name, uint32_t type, int bits, const void* d, size_t count) {
        Request r(18, 0);
        r.u32(win); r.u32(name); r.u32(type); r.u8(bits); r.u8(0); r.u16(0); r.u32((uint32_t)count);
        r.put(d, count * bits / 8);
        send(r);
    }
    std::string read(uint32_t win, uint32_t property) {
        std::string s;
        for (uint32_t at = 0; s.size() < 1 << 24;) {
            Request r(20);
            r.u32(win); r.u32(property); r.u32(0); r.u32(at); r.u32(65536);
            Packet p;
            if (!ask(r, p) || !p.h[1]) return s;
            size_t n = std::min<size_t>((size_t)p.u32(16) * (p.h[1] / 8), p.more.size());
            s.append((const char*)p.more.data(), n);
            if (!p.u32(12) || !n) return s;
            at += (uint32_t)n / 4;
        }
        return s;
    }
    std::vector<uint32_t> numbers(uint32_t win, uint32_t property) {
        std::string s = read(win, property);
        std::vector<uint32_t> v(s.size() / 4);
        if (!v.empty()) memcpy(v.data(), s.data(), v.size() * 4);
        return v;
    }
    // A message about win. Those for the window manager go to the root window
    void tell(uint32_t to, uint32_t win, uint32_t type, std::initializer_list<uint32_t> data) {
        Request r(25);
        r.u32(to); r.u32(to == root ? 0x180000 : 0);
        r.u8(33); r.u8(32); r.u16(0); r.u32(win); r.u32(type);
        size_t n = 0;
        for (uint32_t v : data) { r.u32(v); n++; }
        for (; n < 5; n++) r.u32(0);
        send(r);
    }
    // where a window's top left corner is on the screen
    bool originOf(uint32_t win, int& x, int& y) {
        Request r(40);
        r.u32(win); r.u32(root); r.u16(0); r.u16(0);
        Packet p;
        if (!ask(r, p)) return false;
        x = p.i16(12);
        y = p.i16(14);
        return true;
    }
    bool pointer(int& x, int& y) {
        Request r(38);
        r.u32(root);
        Packet p;
        if (!ask(r, p)) return false;
        x = p.i16(16);
        y = p.i16(18);
        return true;
    }
    uint32_t cursor(int shape) {
        if (!cursorFont) {
            cursorFont = newId();
            Request f(45);
            f.u32(cursorFont); f.u16(6); f.u16(0); f.text("cursor");
            send(f);
        }
        uint32_t id = newId();
        Request c(94);
        c.u32(id); c.u32(cursorFont); c.u32(cursorFont); c.u16(shape); c.u16(shape + 1);
        for (int v : {0, 0, 0, 65535, 65535, 65535}) c.u16(v);
        send(c);
        return id;
    }

private:
    uint32_t idBase = 0, ids = 0, cursorFont = 0;
    uint16_t sequence = 0;
    std::map<std::string, uint32_t> atoms;
    std::deque<Packet> early;           // events that came while we waited for an answer

    bool writeAll(const uint8_t* p, size_t n) {
        while (n && fd >= 0) {
            ssize_t k = ::send(fd, p, n, MSG_NOSIGNAL);
            if (k < 0 && errno == EINTR) continue;
            if (k <= 0) return false;
            p += k;
            n -= (size_t)k;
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
            n -= (size_t)k;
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

    void openLocal(int number) {
        std::string path = "/tmp/.X11-unix/X" + std::to_string(number);
        for (bool hidden : {true, false}) {             // hidden: Linux' sockets without a file
            sockaddr_un a = {};
            a.sun_family = AF_UNIX;
            memcpy(a.sun_path + hidden, path.data(), path.size());
            fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
            if (fd >= 0 && ::connect(fd, (sockaddr*)&a, (socklen_t)(offsetof(sockaddr_un, sun_path) + hidden + path.size())) == 0) return;
            close();
        }
    }
    void openRemote(const std::string& host, int number) {
        addrinfo want = {}, * list = nullptr;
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
                s.resize((size_t)n);
                if (n && fread(&s[0], 1, (size_t)n, f) != (size_t)n) break;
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
        for (auto& s : {kind, password}) { r.text(s); while (r.b.size() & 3) r.u8(0); }
        uint8_t head[8];
        if (!writeAll(r.b.data(), r.b.size()) || !readAll(head, 8)) return false;
        std::vector<uint8_t> d((size_t)(head[6] | head[7] << 8) * 4);
        if (!readAll(d.data(), d.size()) || head[0] != 1 || d.size() < 32) return false;

        auto u16 = [&](size_t at) { return at + 2 <= d.size() ? d[at] | d[at + 1] << 8 : 0; };
        auto u32 = [&](size_t at) { return (uint32_t)u16(at) | (uint32_t)u16(at + 2) << 16; };
        idBase = u32(4);
        maxRequest = (size_t)u16(18) * 4;
        size_t at = 32 + (size_t)((u16(16) + 3) & ~3) + d[21] * 8;
        for (int s = 0; s < d[20] && at + 40 <= d.size(); s++) {
            uint32_t thisRoot = u32(at), rootColors = u32(at + 4), rootVisual = u32(at + 32);
            int depths = d[at + 39];
            if (s == 0 || s == screen) { root = thisRoot; visual = 0; screenW = u16(at + 20); screenH = u16(at + 22); }
            at += 40;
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
};
