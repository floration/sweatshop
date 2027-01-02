#pragma once
// Playing with other PCs, over UDP. One PC hosts, up to seven others join it. This file only moves messages: everything that is
// pushed into a Chan comes out at the other end once and in the same order, however many packets are lost on the way. Every packet
// says how far the other side has been understood; whatever hasn't been confirmed after a moment is sent again.
// What is in the messages is in match.h.
#include <winsock2.h>
#include <ws2tcpip.h>
#include <deque>
#include <map>
#include <random>
#ifdef _MSC_VER
#include <natupnp.h>
#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "oleaut32.lib")
#endif
#undef PURE   // a Windows word, and a color here
typedef std::vector<u8> Bytes;
static const int NET_PORT = 47620, NET_MTU = 1200; static const u32 NET_MAGIC = 0x454C4F4D, NET_VERSION = 12;   // "MOLE"
static int g_port = NET_PORT;   // where this PC hosts

struct Writer { Bytes b; template <class T> void put(T v) { size_t n = b.size(); b.resize(n + sizeof v); memcpy(&b[n], &v, sizeof v); } void str(const char* s) { u8 n = (u8)tmin(strlen(s), (size_t)15); put(n); b.insert(b.end(), (const u8*)s, (const u8*)s + n); } };
// reading never goes past the end: then everything is 0 and bad is set
struct Reader {
    const u8* p; size_t n, at = 0; bool bad = false; Reader(const u8* d, size_t k) : p(d), n(k) {}
    template <class T> T get() { T v = T(); if (bad || at + sizeof v > n) { bad = true; return v; } memcpy(&v, p + at, sizeof v); at += sizeof v; return v; }
    void str(char* o) { int k = get<u8>(); if (k > 15) bad = true; for (int i = 0; i < 16; i++) { char c = i < k && !bad ? (char)get<u8>() : 0; o[i] = c && (c < 32 || c > 126) ? '?' : c; } o[15] = 0; }
};
static double netNow() { static LARGE_INTEGER f = {}; LARGE_INTEGER t; if (!f.QuadPart) QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t); return (double)t.QuadPart / f.QuadPart; }

static SOCKET g_sock = INVALID_SOCKET; static int g_netLoss = 0; static double g_netLag = 0;   // for the self-test: percent of packets lost, and seconds of delay
struct Late { double at; sockaddr_in to; Bytes b; }; static std::deque<Late> g_late; static size_t g_netSent;
static void netRaw(const sockaddr_in& to, const Bytes& b) { sendto(g_sock, (const char*)b.data(), (int)b.size(), 0, (const sockaddr*)&to, sizeof to); g_netSent += b.size() + 28; }
static void netSend(const sockaddr_in& to, const Bytes& b) {
    if (g_netLoss) { static uint32_t r = 77 + GetTickCount(); if ((int)(xrand(r) % 100) < g_netLoss) return; } if (g_netLag > 0) { g_late.push_back({ netNow() + g_netLag, to, b }); return; } netRaw(to, b);
}
static void netFlush() { double t = netNow(); while (!g_late.empty() && g_late.front().at <= t) { netRaw(g_late.front().to, g_late.front().b); g_late.pop_front(); } }
static bool netOpen(int port, bool onlyHere) {   // port 0: any
    static bool on = false; if (!on) { WSADATA d; on = !WSAStartup(0x202, &d); } g_sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP); if (g_sock == INVALID_SOCKET) return false;
    sockaddr_in a = {}; a.sin_family = AF_INET; a.sin_port = htons((u_short)port); a.sin_addr.s_addr = htonl(onlyHere ? INADDR_LOOPBACK : INADDR_ANY); if ((port || onlyHere) && bind(g_sock, (sockaddr*)&a, sizeof a)) { closesocket(g_sock); g_sock = INVALID_SOCKET; return false; }
    u_long y = 1; ioctlsocket(g_sock, FIONBIO, &y); int big = 1 << 20; setsockopt(g_sock, SOL_SOCKET, SO_RCVBUF, (char*)&big, sizeof big); BOOL b = TRUE; setsockopt(g_sock, SOL_SOCKET, SO_BROADCAST, (char*)&b, sizeof b);
    BOOL no = FALSE; DWORD got = 0; WSAIoctl(g_sock, _WSAIOW(IOC_VENDOR, 12), &no, sizeof no, 0, 0, &got, 0, 0);   // somebody who is gone must not make the next read fail
    return true;
}
static void netShut() { if (g_sock != INVALID_SOCKET) { for (auto& l : g_late) netRaw(l.to, l.b); closesocket(g_sock); } g_late.clear(); g_sock = INVALID_SOCKET; }
static bool sameAddr(const sockaddr_in& a, const sockaddr_in& b) { return a.sin_port == b.sin_port && a.sin_addr.s_addr == b.sin_addr.s_addr; }
static bool netFind(const char* where, sockaddr_in& a) {   // "1.2.3.4", "1.2.3.4:5000" or a name
    char h[128]; snprintf(h, sizeof h, "%s", where); int port = NET_PORT; if (char* c = strchr(h, ':')) { *c = 0; port = atoi(c + 1); } a = {}; a.sin_family = AF_INET; a.sin_port = htons((u_short)port); if (!h[0]) return false; if (inet_pton(AF_INET, h, &a.sin_addr) == 1) return true;
    addrinfo hint = {}, *r = 0; hint.ai_family = AF_INET; if (getaddrinfo(h, 0, &hint, &r) || !r) return false; a.sin_addr = ((sockaddr_in*)r->ai_addr)->sin_addr; freeaddrinfo(r); return true;
}
static std::string netMyAddress() {
    char h[256]; addrinfo hint = {}, *r = 0; hint.ai_family = AF_INET; std::string s; if (gethostname(h, sizeof h) || getaddrinfo(h, 0, &hint, &r)) return s;
    for (addrinfo* a = r; a && s.size() < 30; a = a->ai_next) { char ip[32] = ""; inet_ntop(AF_INET, &((sockaddr_in*)a->ai_addr)->sin_addr, ip, sizeof ip); if (strncmp(ip, "169.254", 7)) s += (s.empty() ? "" : " or ") + std::string(ip); } freeaddrinfo(r); return s;
}

struct Chan {
    struct Out { u32 seq; double sent; Bytes b; }; std::deque<Out> out; u32 next = 0, want = 0; std::map<u32, Bytes> early; double heard = 0;
    void push(const Bytes& b) { out.push_back({ next++, 0, b }); }
    void send(const sockaddr_in& to) {   // at least one packet, so that the other side hears what has arrived
        double t = netNow(); size_t i = 0; for (int k = 0; k < 8; k++) {
            Writer w; w.put(NET_MAGIC); w.put((u8)'D'); w.put(want); bool any = false;
            for (; i < out.size(); i++) { Out& o = out[i]; if (o.seq - out[0].seq > 1500) { i = out.size(); break; } if (o.sent && t - o.sent < .05) continue; if (any && w.b.size() + o.b.size() + 6 > (size_t)NET_MTU) break; o.sent = t; w.put(o.seq); w.put((u16)o.b.size()); w.b.insert(w.b.end(), o.b.begin(), o.b.end()); any = true; }
            if (!any && k) break; netSend(to, w.b); if (i >= out.size()) break;
        }
    }
    template <class F> void read(Reader& r, F f) {   // f(message), in order
        heard = netNow(); u32 ack = r.get<u32>(); if (r.bad) return; while (!out.empty() && (int)(ack - out.front().seq) > 0) out.pop_front();
        while (r.at < r.n) { u32 s = r.get<u32>(); int n = r.get<u16>(); if (r.bad || r.at + n > r.n) { r.bad = true; return; } if ((int)(s - want) >= 0 && s - want < 1600) early.emplace(s, Bytes(r.p + r.at, r.p + r.at + n)); r.at += n; }
        for (auto e = early.find(want); e != early.end(); e = early.find(want)) { Bytes b; b.swap(e->second); early.erase(e); want++; f(b); }
    }
};

// Asks the router to let people from the internet in, the way Windows has for that (UPnP). Only when the host presses the button
static std::atomic<int> g_router{ 0 }; static char g_outside[64] = "";   // 0 not asked, 1 asking, 2 open, 3 no; the address on the internet
#ifdef _MSC_VER
template <class F> static bool withRouter(F f) {
    bool ok = false; CoInitializeEx(0, COINIT_APARTMENTTHREADED); IUPnPNAT* nat = 0;
    if (SUCCEEDED(CoCreateInstance(__uuidof(UPnPNAT), 0, CLSCTX_ALL, __uuidof(IUPnPNAT), (void**)&nat)) && nat) { IStaticPortMappingCollection* l = 0; if (SUCCEEDED(nat->get_StaticPortMappingCollection(&l)) && l) { ok = f(l); l->Release(); } nat->Release(); }
    CoUninitialize(); return ok;
}
static void openRouter() {
    if (g_router == 1 || g_router == 2) return; g_router = 1; std::string ip = netMyAddress(); ip = ip.substr(0, ip.find(' '));
    std::thread([ip] { bool ok = withRouter([&](IStaticPortMappingCollection* l) {
        IStaticPortMapping* m = 0; std::wstring w(ip.begin(), ip.end()); BSTR udp = SysAllocString(L"UDP"), who = SysAllocString(w.c_str()), what = SysAllocString(L"Moles"), ext = 0; bool in = SUCCEEDED(l->Add(NET_PORT, udp, NET_PORT, who, VARIANT_TRUE, what, &m)) && m;
        if (in) { if (SUCCEEDED(m->get_ExternalIPAddress(&ext)) && ext) WideCharToMultiByte(CP_ACP, 0, ext, -1, g_outside, sizeof g_outside - 1, 0, 0); m->Release(); } SysFreeString(udp); SysFreeString(who); SysFreeString(what); SysFreeString(ext); return in; }); g_router = ok ? 2 : 3; }).detach();
}
static void closeRouter() { if (g_router != 2) return; g_router = 0; std::thread t([] { withRouter([](IStaticPortMappingCollection* l) { BSTR udp = SysAllocString(L"UDP"); l->Remove(NET_PORT, udp); SysFreeString(udp); return true; }); }); t.join(); }
#else
static void openRouter() { g_router = 3; }
static void closeRouter() {}
#endif
