// net.h - UDP on plain Winsock, two players. Pose goes out unreliably 30 times a second; everything that must arrive
// (footsteps, shots, pings, round changes) rides along in every packet until the other side acknowledges it.
#pragma once
#include <winsock2.h>
#include <ws2tcpip.h>
#include "base.h"

static bool g_netLoopback = false;   // the self test binds to 127.0.0.1 only, so no firewall prompt
static const int NET_PORT = 27631; static const u32 NET_MAGIC = 0x52414548u; static const u8 NET_VERSION = 1;

struct Msg {   // bounds-checked byte stream, used both ways; everything that arrives off the wire goes through this
    u8 d[1400]; int n, rd; bool bad;
    Msg() { n = rd = 0; bad = false; }
    void raw(const void* p, int k) { if (n + k > (int)sizeof d) { bad = true; return; } memcpy(d + n, p, k); n += k; }
    void w8(int v) { u8 x = (u8)v; raw(&x, 1); } void w16(int v) { u16 x = (u16)v; raw(&x, 2); } void w32(u32 v) { raw(&v, 4); } void wf(float v) { raw(&v, 4); } void wv(vec3 v) { raw(&v, 12); }
    void get(void* p, int k) { if (rd + k > n) { bad = true; memset(p, 0, k); return; } memcpy(p, d + rd, k); rd += k; }
    int r8() { u8 x; get(&x, 1); return x; } int r16() { u16 x; get(&x, 2); return x; } u32 r32() { u32 x; get(&x, 4); return x; }
    float rf() { float x; get(&x, 4); if (!(fabsf(x) < 1e6f)) { bad = true; x = 0; } return x; } vec3 rv() { vec3 v; v.x = rf(); v.y = rf(); v.z = rf(); return v; }
    void wstr(const char* s) { int k = tmin((int)strlen(s), 15); w8(k); raw(s, k); }
    void rstr(char* out) { int k = r8(); if (k > 15) { bad = true; k = 0; } get(out, k); out[k] = 0; for (int i = 0; i < k; i++) if (out[i] < 32 || out[i] > 126) out[i] = '?'; }
};

enum PktType { P_HELLO = 1, P_WELCOME, P_DATA, P_BYE, P_REFUSE };
struct Event { u32 id; u8 len; u8 d[48]; };
struct Link {   // one reliable-event channel
    sockaddr_in addr; bool used; u32 nextOut, lastIn; std::vector<Event> out; double lastRecv;
    void reset() { used = false; nextOut = 1; lastIn = 0; out.clear(); lastRecv = 0; memset(&addr, 0, sizeof addr); }
    void push(const Msg& m) { Event e; if (m.n > 48 || m.bad) return; e.id = nextOut++; e.len = (u8)m.n; memcpy(e.d, m.d, m.n); if (out.size() < 800) out.push_back(e); }
    void ack(u32 id) { size_t k = 0; while (k < out.size() && out[k].id <= id) k++; out.erase(out.begin(), out.begin() + k); }
    void writeEvents(Msg& m) { int at = m.n, c = 0; m.w8(0); for (size_t i = 0; i < out.size() && m.n + out[i].len + 5 < 1300 && c < 80; i++, c++) { m.w32(out[i].id); m.w8(out[i].len); m.raw(out[i].d, out[i].len); } m.d[at] = (u8)c; }
    template<class F> void readEvents(Msg& m, F f) { int c = m.r8(); for (int i = 0; i < c && !m.bad; i++) { u32 id = m.r32(); int l = m.r8(); if (l > 48) { m.bad = true; return; } Msg e; m.get(e.d, l); e.n = l; if (m.bad) return; if (id == lastIn + 1) { lastIn = id; f(e); } } }
};
struct Socket {
    SOCKET s; bool open; Socket() { s = INVALID_SOCKET; open = false; }
    bool start(int port, bool loopbackOnly = false) { close(); s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP); if (s == INVALID_SOCKET) return false; u_long nb = 1; ioctlsocket(s, FIONBIO, &nb); DWORD off = 0, got; WSAIoctl(s, 0x9800000C /*SIO_UDP_CONNRESET*/, &off, sizeof off, 0, 0, &got, 0, 0);
        sockaddr_in a = {}; a.sin_family = AF_INET; a.sin_port = htons((u16)port); a.sin_addr.s_addr = loopbackOnly ? htonl(INADDR_LOOPBACK) : INADDR_ANY; if (bind(s, (sockaddr*)&a, sizeof a)) { close(); return false; } open = true; return true; }
    void close() { if (s != INVALID_SOCKET) closesocket(s); s = INVALID_SOCKET; open = false; }
    void send(const sockaddr_in& to, const Msg& m) { if (open && !m.bad) sendto(s, (const char*)m.d, m.n, 0, (const sockaddr*)&to, sizeof to); }
    bool recv(sockaddr_in& from, Msg& m) { int l = sizeof from; m.rd = 0; m.bad = false; if (!open) return false; int k = recvfrom(s, (char*)m.d, sizeof m.d, 0, (sockaddr*)&from, &l); if (k <= 0) return false; m.n = k; return true; }
};
static inline bool sameAddr(const sockaddr_in& a, const sockaddr_in& b) { return a.sin_addr.s_addr == b.sin_addr.s_addr && a.sin_port == b.sin_port; }
static inline bool resolveHost(const char* text, sockaddr_in& out) {   // "1.2.3.4", "1.2.3.4:27631" or a host name
    char h[128]; snprintf(h, sizeof h, "%s", text); int port = NET_PORT; char* c = strchr(h, ':'); if (c) { *c = 0; port = atoi(c + 1); } addrinfo hint = {}, *res = 0; hint.ai_family = AF_INET; hint.ai_socktype = SOCK_DGRAM;
    if (!h[0] || getaddrinfo(h, 0, &hint, &res) || !res) return false; out = *(sockaddr_in*)res->ai_addr; out.sin_port = htons((u16)port); freeaddrinfo(res); return true;
}
static inline double nowSec() { static LARGE_INTEGER f = {}; if (!f.QuadPart) QueryPerformanceFrequency(&f); LARGE_INTEGER t; QueryPerformanceCounter(&t); return (double)t.QuadPart / (double)f.QuadPart; }
