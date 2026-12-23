// net.h - playing with other PCs. One of them hosts: it collects everybody's commands and hands them out in bundles, one for every tick.
// Each PC works the whole match out for itself, so a match with 300 units costs a few hundred bytes a second. TCP, port 47600; games on
// the same network find each other by a shout on UDP 47601.
#pragma once
#include <winsock2.h>
#include <ws2tcpip.h>
#include <deque>
#include <thread>
#include <natupnp.h>
#include "bot.h"

static const int NET_PORT = 47600, NET_VERSION = 1;
static const u32 NET_MAGIC = 0x4452504f; // OPRD

enum { SL_CLOSED, SL_OPEN, SL_HUMAN, SL_BOT };
struct Lobby { // what everybody in the waiting room sees
    int kind[PLAYERS], team[PLAYERS], skill[PLAYERS], theme;
    u32 seed;
    char name[PLAYERS][24];
    void clear() {
        memset(this, 0, sizeof *this);
        for (int i = 0; i < PLAYERS; i++) team[i] = i, skill[i] = 1;
    }
    void check() { // it may have come over a wire
        auto in = [](int& v, int hi) { v = v < 0 || v > hi ? 0 : v; };
        for (int i = 0; i < PLAYERS; i++) {
            in(kind[i], SL_BOT), in(team[i], PLAYERS - 1), in(skill[i], SKILLS - 1);
            name[i][23] = 0;
            for (char* c = name[i]; *c; c++)
                if ((u8)*c < 32 || (u8)*c > 126) *c = '?';
        }
        in(theme, NTHEME - 1);
    }
    int players() const {
        int n = 0;
        for (int k : kind) n += k == SL_HUMAN || k == SL_BOT;
        return n;
    }
    int sides() const {
        int m = 0, n = 0;
        for (int i = 0; i < PLAYERS; i++)
            if (kind[i] == SL_HUMAN || kind[i] == SL_BOT) m |= 1 << team[i];
        for (; m; m >>= 1) n += m & 1;
        return n;
    }
    Setup setup() const {
        Setup s;
        memset(&s, 0, sizeof s);
        s.theme = theme, s.seed = seed;
        int n = 0;
        for (int i = 0; i < PLAYERS; i++) s.in[i] = kind[i] == SL_HUMAN || kind[i] == SL_BOT, s.bot[i] = kind[i] == SL_BOT, s.team[i] = team[i], s.skill[i] = skill[i], n += s.in[i];
        // start places go round the world: enemies far apart, friends side by side
        static const int FAR_[4] = { 0, 2, 1, 3 };
        if (n <= 2) {
            int k = 0;
            for (int i = 0; i < PLAYERS; i++)
                if (s.in[i]) s.place[i] = FAR_[k++];
        } else {
            int k = 0;
            for (int t = 0; t < PLAYERS; t++)
                for (int i = 0; i < PLAYERS; i++)
                    if (s.in[i] && s.team[i] == t) s.place[i] = k++;
        }
        return s;
    }
};

struct Bytes {
    std::vector<u8> b;
    size_t at = 0;
    bool bad = false;
    void put(const void* p, size_t n) { b.insert(b.end(), (const u8*)p, (const u8*)p + n); }
    template <class T> void put(const T& v) { put(&v, sizeof v); }
    void get(void* p, size_t n) {
        if (bad || at + n > b.size()) {
            bad = true;
            memset(p, 0, n);
            return;
        }
        memcpy(p, b.data() + at, n);
        at += n;
    }
    template <class T> T get() {
        T v;
        get(&v, sizeof v);
        return v;
    }
    void put(const Cmd& c) {
        put(c.player), put(c.type), put(c.k), put(c.more), put(c.p), put(c.t);
        put((u16)tmin(c.ids.size(), (size_t)400));
        for (size_t i = 0; i < c.ids.size() && i < 400; i++) put(c.ids[i]);
    }
    Cmd cmd() {
        Cmd c;
        c.player = get<u8>(), c.type = get<u8>(), c.k = get<u8>(), c.more = get<u8>(), c.p = get<vec3>(), c.t = get<u32>();
        int n = get<u16>();
        if (n > 400) bad = true, n = 0;
        for (int i = 0; i < n && !bad; i++) c.ids.push_back(get<u32>());
        return c;
    }
};

enum { NM_HELLO, NM_LOBBY, NM_START, NM_LOADED, NM_GO, NM_CMDS, NM_TICK, NM_SUM, NM_CHAT, NM_FULL, NM_DESYNC, NM_PING };
struct Peer {
    SOCKET s;
    std::vector<u8> in, out;
    int slot;
    bool ready, loaded, dead;
    char name[24];
    int tick;     // how far it has got
    double heard; // seconds, when it last said something
    double pinged;
    int ping;
};
struct Found { // a game on this network
    char ip[32], name[24];
    int theme, players;
    double heard;
};
enum { NET_OFF, NET_HOST, NET_JOINING, NET_CLIENT };

struct Net {
    int mode = NET_OFF, mySlot = 0;
    bool started = false, running = false, lost = false, desync = false;
    SOCKET ls = INVALID_SOCKET, us = INVALID_SOCKET;
    std::vector<Peer> peers; // a client has one: the host
    Lobby lob;
    char why[160] = {};
    char myName[24] = {};
    std::deque<std::vector<Cmd>> ticks; // to be worked out
    std::vector<Cmd> waiting;           // host: for the next bundle
    std::deque<std::vector<Cmd>> mine;  // host: its own are held back a little, so that it has no head start
    int sent = 0;
    std::vector<std::pair<int, u32>> sums;
    struct Said {
        char text[160];
        int slot;
    };
    std::vector<Said> chat;
    std::vector<Found> found;
    double shouted = -9;
    char outside[64] = {}; // the address on the internet, if the router told
    std::atomic<int> router{ 0 }; // 0 not asked, 1 asking, 2 open, 3 no

    static double now() {
        static LARGE_INTEGER f = {};
        LARGE_INTEGER t;
        if (!f.QuadPart) QueryPerformanceFrequency(&f);
        QueryPerformanceCounter(&t);
        return (double)t.QuadPart / f.QuadPart;
    }
    static void wsa() {
        static bool on = false;
        WSADATA d;
        if (!on) WSAStartup(0x202, &d), on = true;
    }
    static void loose(SOCKET s) {
        u_long y = 1;
        BOOL b = TRUE;
        ioctlsocket(s, FIONBIO, &y);
        setsockopt(s, IPPROTO_TCP, TCP_NODELAY, (char*)&b, sizeof b);
    }
    static void shut(SOCKET& s) {
        if (s != INVALID_SOCKET) closesocket(s);
        s = INVALID_SOCKET;
    }
    void stop() {
        for (Peer& p : peers) flush(p), shutdown(p.s, SD_SEND), shut(p.s);
        peers.clear();
        shut(ls), shut(us);
        mode = NET_OFF;
        started = running = lost = desync = false;
        ticks.clear(), waiting.clear(), mine.clear(), sums.clear(), chat.clear();
        sent = 0;
    }
    bool host(const char* name, bool onlyHere = false, int port = NET_PORT) {
        wsa();
        stop();
        why[0] = 0;
        snprintf(myName, sizeof myName, "%s", name);
        ls = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        sockaddr_in a = {};
        a.sin_family = AF_INET, a.sin_port = htons((u_short)port), a.sin_addr.s_addr = htonl(onlyHere ? INADDR_LOOPBACK : INADDR_ANY);
        if (ls == INVALID_SOCKET || bind(ls, (sockaddr*)&a, sizeof a) || listen(ls, 8)) {
            snprintf(why, sizeof why, "Port %d is in use. Is another game being hosted on this PC?", port);
            shut(ls);
            return false;
        }
        loose(ls);
        if (!onlyHere) {
            us = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
            BOOL y = TRUE;
            setsockopt(us, SOL_SOCKET, SO_REUSEADDR, (char*)&y, sizeof y);
            a.sin_port = htons((u_short)(port + 1));
            if (bind(us, (sockaddr*)&a, sizeof a)) shut(us);
            else loose(us);
        }
        mode = NET_HOST, mySlot = 0;
        return true;
    }
    bool join(const char* where, const char* name) {
        wsa();
        stop();
        why[0] = 0;
        snprintf(myName, sizeof myName, "%s", name);
        char h[128];
        snprintf(h, sizeof h, "%s", where);
        int port = NET_PORT;
        if (char* c = strchr(h, ':')) *c = 0, port = atoi(c + 1);
        sockaddr_in a = {};
        a.sin_family = AF_INET, a.sin_port = htons((u_short)port);
        if (inet_pton(AF_INET, h, &a.sin_addr) != 1) {
            addrinfo hint = {}, *r = 0;
            hint.ai_family = AF_INET;
            if (!h[0] || getaddrinfo(h, 0, &hint, &r) || !r) {
                snprintf(why, sizeof why, "There is no address \"%s\".", h);
                return false;
            }
            a.sin_addr = ((sockaddr_in*)r->ai_addr)->sin_addr;
            freeaddrinfo(r);
        }
        SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        loose(s);
        if (connect(s, (sockaddr*)&a, sizeof a) && WSAGetLastError() != WSAEWOULDBLOCK) {
            snprintf(why, sizeof why, "Could not reach %s.", h);
            shut(s);
            return false;
        }
        addPeer(s);
        mode = NET_JOINING;
        return true;
    }
    Peer& addPeer(SOCKET s) {
        Peer p = {};
        p.s = s, p.slot = -1, p.heard = p.pinged = now();
        peers.push_back(p);
        return peers.back();
    }

    // ---- messages
    void send(Peer& p, int type, const Bytes& b) {
        u32 n = (u32)b.b.size() + 1;
        u8 h[5] = { (u8)n, (u8)(n >> 8), (u8)(n >> 16), (u8)(n >> 24), (u8)type };
        p.out.insert(p.out.end(), h, h + 5);
        p.out.insert(p.out.end(), b.b.begin(), b.b.end());
    }
    void all(int type, const Bytes& b) {
        for (Peer& p : peers)
            if (p.ready || mode == NET_CLIENT) send(p, type, b);
    }
    void flush(Peer& p) {
        while (!p.out.empty() && !p.dead) {
            int n = ::send(p.s, (const char*)p.out.data(), (int)tmin(p.out.size(), (size_t)65536), 0);
            if (n > 0) p.out.erase(p.out.begin(), p.out.begin() + n);
            else {
                int e = WSAGetLastError();
                if (e != WSAEWOULDBLOCK && e != WSAENOTCONN) p.dead = true;
                break;
            }
        }
        if (p.out.size() > 8 << 20) p.dead = true;
    }
    void lobbyChanged() { // host: tell everybody
        if (mode != NET_HOST) return;
        for (Peer& p : peers)
            if (p.ready) {
                Bytes b;
                b.put(lob), b.put(p.slot);
                send(p, NM_LOBBY, b);
            }
    }
    void say(const char* t) {
        Said q = {};
        q.slot = mySlot;
        snprintf(q.text, sizeof q.text, "%s", t);
        Bytes b;
        b.put(q);
        if (mode == NET_HOST) chat.push_back(q);
        all(NM_CHAT, b);
    }
    void start() { // host
        Bytes b;
        b.put(lob);
        all(NM_START, b);
        started = true, running = false, sent = 0;
        for (Peer& p : peers) p.loaded = false, p.tick = 0;
        loaded = desync = false;
        gone.clear();
        mine.clear(), ticks.clear(), waiting.clear(), sums.clear();
    }
    void over() { // host: back to the waiting room, for another one
        if (mode != NET_HOST) return;
        started = running = false;
        for (int i = 1; i < PLAYERS; i++)
            if (lob.kind[i] == SL_HUMAN) {
                bool there = false;
                for (Peer& p : peers) there |= p.ready && p.slot == i;
                if (!there) lob.kind[i] = SL_OPEN, lob.name[i][0] = 0;
            }
        lobbyChanged();
    }
    bool loaded = false, fresh = false; // fresh: a client has just been told to start
    void iAmLoaded() {
        loaded = true;
        if (mode == NET_CLIENT) all(NM_LOADED, Bytes());
    }
    // host: is everybody there. Then off it goes
    bool begin() {
        if (running) return true;
        if (mode != NET_HOST) return false;
        for (Peer& p : peers)
            if (p.ready && !p.loaded) return false;
        all(NM_GO, Bytes());
        running = true;
        return true;
    }
    void order(const std::vector<Cmd>& c) { // what the person at this PC wants
        if (mode == NET_HOST) mine.push_back(c);
        else if (!c.empty()) {
            Bytes b;
            b.put((u16)c.size());
            for (const Cmd& q : c) b.put(q);
            all(NM_CMDS, b);
        }
    }
    void bundle() { // host, once a tick
        std::vector<Cmd> c;
        c.swap(waiting);
        while (mine.size() > 2) c.insert(c.end(), mine.front().begin(), mine.front().end()), mine.pop_front();
        Bytes b;
        b.put(sent), b.put((u16)c.size());
        for (const Cmd& q : c) b.put(q);
        all(NM_TICK, b);
        ticks.push_back(c);
        sent++;
    }
    bool everybodyFollows() const { // nobody is more than four seconds behind
        for (const Peer& p : peers)
            if (p.ready && sent - p.tick > 4 * TPS + 24) return false;
        return true;
    }
    void sum(int tick, u32 s) { // every second: do we still agree
        if (mode == NET_HOST) {
            sums.push_back({ tick, s });
            if (sums.size() > 60) sums.erase(sums.begin());
        } else if (mode == NET_CLIENT) {
            Bytes b;
            b.put(tick), b.put(s);
            all(NM_SUM, b);
        }
    }
    void got(Peer& p, int type, Bytes& b) {
        if (mode == NET_HOST) {
            if (type == NM_HELLO) {
                u32 m = b.get<u32>();
                int v = b.get<int>();
                b.get(p.name, 24);
                p.name[23] = 0;
                int s = -1;
                for (int i = PLAYERS - 1; i >= 0; i--)
                    if (lob.kind[i] == SL_OPEN) s = i;
                if (m != NET_MAGIC || v != NET_VERSION || started || s < 0) {
                    Bytes q;
                    q.put((int)(m != NET_MAGIC || v != NET_VERSION ? 1 : started ? 2 : 3));
                    send(p, NM_FULL, q);
                    flush(p);
                    p.dead = true;
                    return;
                }
                p.slot = s, p.ready = true;
                lob.kind[s] = SL_HUMAN;
                memcpy(lob.name[s], p.name, 24);
                lob.check();
                lobbyChanged();
                return;
            }
            if (!p.ready) return;
            if (type == NM_LOADED) p.loaded = true;
            if (type == NM_CMDS) {
                int n = b.get<u16>();
                for (int i = 0; i < n && !b.bad; i++) {
                    Cmd c = b.cmd();
                    if (c.type == C_TOBOT || c.type >= C_COUNT || b.bad) continue;
                    c.player = (u8)p.slot;
                    if (waiting.size() < 600) waiting.push_back(c);
                }
            }
            if (type == NM_SUM) {
                int t = b.get<int>();
                u32 s = b.get<u32>();
                p.tick = tmax(p.tick, t);
                for (auto& q : sums)
                    if (q.first == t && q.second != s && !desync) {
                        desync = true;
                        LOG("tick %d: %s has another match than we do", t, p.name);
                        all(NM_DESYNC, Bytes());
                    }
            }
            if (type == NM_CHAT) {
                Said q = b.get<Said>();
                q.text[159] = 0, q.slot = p.slot;
                chat.push_back(q);
                Bytes o;
                o.put(q);
                all(NM_CHAT, o);
            }
            if (type == NM_PING) {
                double t = b.get<double>();
                p.ping = (int)((now() - t) * 1000);
            }
            return;
        }
        // a client hears the host
        switch (type) {
        case NM_LOBBY:
            lob = b.get<Lobby>(), mySlot = b.get<int>();
            lob.check();
            started = running = false; // the host is back in the waiting room
            if (mySlot < 0 || mySlot >= PLAYERS) mySlot = 0;
            break;
        case NM_START:
            lob = b.get<Lobby>();
            lob.check();
            started = true, running = false, loaded = desync = false;
            fresh = true;
            ticks.clear();
            break;
        case NM_GO: running = true; break;
        case NM_TICK: {
            b.get<int>();
            int n = b.get<u16>();
            std::vector<Cmd> c;
            for (int i = 0; i < n && !b.bad; i++) c.push_back(b.cmd());
            ticks.push_back(c);
            break;
        }
        case NM_CHAT: {
            Said q = b.get<Said>();
            q.text[159] = 0;
            if (q.slot < 0 || q.slot >= PLAYERS) q.slot = 0;
            chat.push_back(q);
            break;
        }
        case NM_FULL: {
            int k = b.get<int>();
            snprintf(why, sizeof why, "%s", k == 1 ? "That game is another version of OPERAND." : k == 2 ? "That match has already begun." : "That game is full.");
            p.dead = true;
            break;
        }
        case NM_DESYNC: desync = true; break;
        case NM_PING: send(p, NM_PING, b); break; // straight back
        }
    }
    std::vector<int> gone; // host: slots of people who left during the match
    void poll() {
        const double t = now();
        if (mode == NET_OFF) return;
        if (ls != INVALID_SOCKET)
            for (;;) {
                SOCKET s = accept(ls, 0, 0);
                if (s == INVALID_SOCKET) break;
                loose(s);
                if (peers.size() >= 12) closesocket(s);
                else addPeer(s);
            }
        if (us != INVALID_SOCKET && mode == NET_HOST) {
            char q[64];
            sockaddr_in a;
            int l = sizeof a;
            while (recvfrom(us, q, sizeof q, 0, (sockaddr*)&a, &l) >= 4 && *(u32*)q == NET_MAGIC) {
                l = sizeof a;
                if (started) continue;
                Bytes b;
                b.put(NET_MAGIC), b.put(myName, 24), b.put(lob.theme), b.put(lob.players());
                sendto(us, (const char*)b.b.data(), (int)b.b.size(), 0, (sockaddr*)&a, l);
                l = sizeof a;
            }
        }
        if (mode == NET_JOINING) {
            Peer& p = peers[0];
            fd_set w, e;
            w.fd_count = e.fd_count = 1, w.fd_array[0] = e.fd_array[0] = p.s;
            timeval z = { 0, 0 };
            select(0, 0, &w, &e, &z);
            if (FD_ISSET(p.s, &w)) {
                mode = NET_CLIENT;
                lob.clear();
                Bytes b;
                b.put(NET_MAGIC), b.put(NET_VERSION), b.put(myName, 24);
                send(p, NM_HELLO, b);
                p.heard = t;
            } else if (FD_ISSET(p.s, &e) || t - p.heard > 8) {
                stop();
                snprintf(why, sizeof why, "Nobody answered there. Is the host waiting, and is port %d open?", NET_PORT);
                return;
            }
        }
        for (size_t i = 0; i < peers.size(); i++) {
            Peer& p = peers[i];
            char buf[16384];
            for (;;) {
                int n = mode == NET_JOINING ? -2 : recv(p.s, buf, sizeof buf, 0);
                if (n > 0) {
                    p.in.insert(p.in.end(), buf, buf + n);
                    p.heard = t;
                    continue;
                }
                if (n == 0 || (n == -1 && WSAGetLastError() != WSAEWOULDBLOCK)) p.dead = true;
                break;
            }
            size_t at = 0;
            while (p.in.size() - at >= 5) {
                u32 n = p.in[at] | p.in[at + 1] << 8 | p.in[at + 2] << 16 | (u32)p.in[at + 3] << 24;
                if (n < 1 || n > 1 << 20) {
                    p.dead = true;
                    break;
                }
                if (p.in.size() - at < 4 + n) break;
                Bytes b;
                b.b.assign(p.in.begin() + at + 5, p.in.begin() + at + 4 + n);
                int type = p.in[at + 4];
                at += 4 + n;
                got(p, type, b);
                if (b.bad) p.dead = true;
            }
            p.in.erase(p.in.begin(), p.in.begin() + tmin(at, p.in.size()));
            if (mode == NET_HOST && p.ready && t - p.pinged > 1) {
                p.pinged = t;
                Bytes b;
                b.put(t);
                send(p, NM_PING, b);
            }
            if (t - p.heard > 15) p.dead = true;
            flush(p);
        }
        for (size_t i = 0; i < peers.size();) {
            if (!peers[i].dead) {
                i++;
                continue;
            }
            Peer p = peers[i];
            shut(p.s);
            peers.erase(peers.begin() + i);
            if (mode == NET_HOST && p.ready) {
                LOG("%s has left", p.name);
                if (started) gone.push_back(p.slot);
                else lob.kind[p.slot] = SL_OPEN, lob.name[p.slot][0] = 0, lobbyChanged();
            } else if (mode != NET_HOST) {
                bool was = started;
                char w[160];
                memcpy(w, why, 160);
                stop();
                lost = true, started = was;
                snprintf(why, sizeof why, "%s", w[0] ? w : "The host has gone.");
                return;
            }
        }
    }
    void kick(int slot) {
        for (Peer& p : peers)
            if (p.slot == slot) p.dead = true;
    }
    // ---- looking for games on this network
    void look(bool on) {
        if (!on) {
            if (mode == NET_OFF) shut(us);
            return;
        }
        wsa();
        const double t = now();
        if (us == INVALID_SOCKET) {
            us = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
            BOOL y = TRUE;
            setsockopt(us, SOL_SOCKET, SO_BROADCAST, (char*)&y, sizeof y);
            loose(us);
        }
        if (t - shouted > 1) {
            shouted = t;
            sockaddr_in a = {};
            a.sin_family = AF_INET, a.sin_port = htons(NET_PORT + 1);
            for (u32 ip : { (u32)INADDR_BROADCAST, (u32)INADDR_LOOPBACK }) {
                a.sin_addr.s_addr = htonl(ip);
                sendto(us, (const char*)&NET_MAGIC, 4, 0, (sockaddr*)&a, sizeof a);
            }
        }
        char q[128];
        sockaddr_in a;
        int l = sizeof a, n;
        while ((n = recvfrom(us, q, sizeof q, 0, (sockaddr*)&a, &l)) > 0) {
            Bytes b;
            b.b.assign(q, q + n);
            Found f = {};
            u32 m = b.get<u32>();
            b.get(f.name, 24), f.theme = b.get<int>(), f.players = b.get<int>();
            f.name[23] = 0, f.heard = t;
            for (char* c = f.name; *c; c++)
                if ((u8)*c < 32 || (u8)*c > 126) *c = '?';
            inet_ntop(AF_INET, &a.sin_addr, f.ip, sizeof f.ip);
            l = sizeof a;
            if (m != NET_MAGIC || b.bad || f.theme < 0 || f.theme >= NTHEME) continue;
            bool old = false;
            for (Found& g : found)
                if (!strcmp(g.ip, f.ip) || (!strcmp(g.name, f.name) && !strcmp(f.ip, "127.0.0.1"))) old = true, f.heard = t, memcpy(g.name, f.name, 24), g.theme = f.theme, g.players = f.players, g.heard = t;
            if (!old && found.size() < 8) found.push_back(f);
        }
        for (size_t i = 0; i < found.size();)
            if (t - found[i].heard > 4) found.erase(found.begin() + i);
            else i++;
    }
    static void myAddress(char* o, int n) {
        wsa();
        o[0] = 0;
        char h[256];
        addrinfo hint = {}, *r = 0;
        hint.ai_family = AF_INET;
        if (gethostname(h, sizeof h) || getaddrinfo(h, 0, &hint, &r)) return;
        for (addrinfo* a = r; a; a = a->ai_next) {
            char ip[32];
            inet_ntop(AF_INET, &((sockaddr_in*)a->ai_addr)->sin_addr, ip, sizeof ip);
            if (!strncmp(ip, "169.254", 7) || (int)strlen(o) + 24 > n) continue;
            snprintf(o + strlen(o), n - strlen(o), "%s%s", o[0] ? "  " : "", ip);
        }
        freeaddrinfo(r);
    }
    // ---- asking the router to let people in, by the way Windows has for that. Only when the host presses the button
    void openRouter() {
        if (router == 1 || router == 2) return;
        router = 1;
        char me[256];
        myAddress(me, sizeof me);
        if (char* c = strchr(me, ' ')) *c = 0;
        std::string ip = me;
        std::thread([this, ip] {
            int ok = 3;
            CoInitializeEx(0, COINIT_APARTMENTTHREADED);
            IUPnPNAT* nat = 0;
            if (SUCCEEDED(CoCreateInstance(__uuidof(UPnPNAT), 0, CLSCTX_ALL, __uuidof(IUPnPNAT), (void**)&nat)) && nat) {
                IStaticPortMappingCollection* l = 0;
                if (SUCCEEDED(nat->get_StaticPortMappingCollection(&l)) && l) {
                    IStaticPortMapping* m = 0;
                    std::wstring w(ip.begin(), ip.end());
                    BSTR tcp = SysAllocString(L"TCP"), who = SysAllocString(w.c_str()), what = SysAllocString(L"OPERAND"), ext = 0;
                    if (SUCCEEDED(l->Add(NET_PORT, tcp, NET_PORT, who, VARIANT_TRUE, what, &m)) && m) {
                        ok = 2;
                        if (SUCCEEDED(m->get_ExternalIPAddress(&ext)) && ext) WideCharToMultiByte(CP_ACP, 0, ext, -1, outside, sizeof outside, 0, 0);
                        m->Release();
                    }
                    SysFreeString(tcp), SysFreeString(who), SysFreeString(what), SysFreeString(ext);
                    l->Release();
                }
                nat->Release();
            }
            CoUninitialize();
            router = ok;
        }).detach();
    }
};
