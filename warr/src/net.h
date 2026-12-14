// net.h - online 1v1 over UDP, deterministic lockstep. Only commands cross the wire: both PCs run the same battle.
// Orders are scheduled a few turns ahead, which matches the game anyway: every order already takes time to arrive.
#pragma once
#include "sim.h"

static const u32 NET_MAGIC = 0x52524157;   // "WARR"
static const int NET_PORT = 27183, TURN_TICKS = 4, TURN_DELAY = 3;
enum PktType { PK_HELLO = 1, PK_SETUP, PK_ARMY, PK_TURN, PK_BYE };

struct NetSetup { u32 seed; u8 era, mapKind, biome, pad; u16 budget; };

struct Net {
    SOCKET sock; sockaddr_in peer; bool havePeer, isHost, wsa; char status[128];
    // lobby
    bool gotSetup; NetSetup setup; bool gotArmy; std::vector<u16> peerArmy; std::vector<u16> myArmy; bool armySent;
    // lockstep
    std::vector<std::vector<Cmd>> local, remote; std::vector<u8> haveRemote; std::vector<u32> localHash, remoteHash; int peerAck, turnsDone; bool desync; double lastRecv, lastSend;
    std::vector<Cmd> pendingLocal;

    void reset() { peerHasArmy = false; havePeer = false; gotSetup = false; gotArmy = false; armySent = false; peerArmy.clear(); myArmy.clear(); local.clear(); remote.clear(); haveRemote.clear(); localHash.clear(); remoteHash.clear(); peerAck = -1; turnsDone = 0; desync = false; lastRecv = lastSend = 0; pendingLocal.clear(); status[0] = 0; }
    Net() : sock(INVALID_SOCKET), isHost(false), wsa(false) { reset(); }
    bool start(bool host, const char* addr) {
        close(); reset(); isHost = host;
        if (!wsa) { WSADATA w; if (WSAStartup(MAKEWORD(2, 2), &w) != 0) { snprintf(status, sizeof status, "WINSOCK FAILED"); return false; } wsa = true; }
        sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP); if (sock == INVALID_SOCKET) { snprintf(status, sizeof status, "NO SOCKET"); return false; }
        u_long nb = 1; ioctlsocket(sock, FIONBIO, &nb);
        sockaddr_in a = {}; a.sin_family = AF_INET; a.sin_addr.s_addr = INADDR_ANY; a.sin_port = htons(host ? NET_PORT : 0);
        if (bind(sock, (sockaddr*)&a, sizeof a) != 0) { snprintf(status, sizeof status, "PORT %d IS BUSY", NET_PORT); close(); return false; }
        if (!host) {
            memset(&peer, 0, sizeof peer); peer.sin_family = AF_INET; peer.sin_port = htons(NET_PORT);
            char h[128]; strncpy(h, addr, sizeof h - 1); h[sizeof h - 1] = 0; char* colon = strchr(h, ':'); if (colon) { *colon = 0; peer.sin_port = htons((u16)atoi(colon + 1)); }
            if (inet_pton(AF_INET, h, &peer.sin_addr) != 1) { addrinfo hints = {}, *res = 0; hints.ai_family = AF_INET; if (getaddrinfo(h, 0, &hints, &res) != 0 || !res) { snprintf(status, sizeof status, "UNKNOWN ADDRESS"); close(); return false; } peer.sin_addr = ((sockaddr_in*)res->ai_addr)->sin_addr; freeaddrinfo(res); }
            havePeer = true; snprintf(status, sizeof status, "CALLING %s ...", addr);
        } else snprintf(status, sizeof status, "WAITING FOR AN OPPONENT ON PORT %d", NET_PORT);
        return true;
    }
    void close() { if (sock != INVALID_SOCKET) { if (havePeer) { u8 b[5]; memcpy(b, &NET_MAGIC, 4); b[4] = PK_BYE; sendto(sock, (char*)b, 5, 0, (sockaddr*)&peer, sizeof peer); } closesocket(sock); } sock = INVALID_SOCKET; }
    void sendRaw(const std::vector<u8>& b) { if (sock == INVALID_SOCKET || !havePeer) return; sendto(sock, (const char*)b.data(), (int)b.size(), 0, (sockaddr*)&peer, sizeof peer); }
    static void put(std::vector<u8>& b, const void* p, size_t n) { const u8* q = (const u8*)p; b.insert(b.end(), q, q + n); }
    std::vector<u8> head(u8 t) { std::vector<u8> b; put(b, &NET_MAGIC, 4); b.push_back(t); return b; }
    static std::string localIPs() {
        char name[256]; std::string out; if (gethostname(name, sizeof name) != 0) return out; addrinfo hints = {}, *res = 0; hints.ai_family = AF_INET;
        if (getaddrinfo(name, 0, &hints, &res) != 0) return out; for (addrinfo* p = res; p; p = p->ai_next) { char s[64]; inet_ntop(AF_INET, &((sockaddr_in*)p->ai_addr)->sin_addr, s, sizeof s); if (!out.empty()) out += "  "; out += s; } freeaddrinfo(res); return out;
    }

    // ---- lobby
    void sendHello() { auto b = head(PK_HELLO); sendRaw(b); }
    void sendSetup() { auto b = head(PK_SETUP); put(b, &setup, sizeof setup); sendRaw(b); }
    void sendArmy() { auto b = head(PK_ARMY); u16 n = (u16)myArmy.size(); put(b, &n, 2); for (u16 d : myArmy) put(b, &d, 2); u8 ack = gotArmy ? 1 : 0; b.push_back(ack); sendRaw(b); }
    bool peerHasArmy;

    // ---- lockstep
    void beginLockstep() { local.assign(TURN_DELAY, std::vector<Cmd>()); remote.assign(TURN_DELAY, std::vector<Cmd>()); haveRemote.assign(TURN_DELAY, 1); localHash.clear(); remoteHash.clear(); peerAck = TURN_DELAY - 1; turnsDone = 0; desync = false; pendingLocal.clear(); }
    // called when turn T starts: our commands gathered so far go to turn T + delay
    void scheduleLocal(int T) { int tt = T + TURN_DELAY; while ((int)local.size() <= tt) local.push_back(std::vector<Cmd>()); local[tt] = pendingLocal; pendingLocal.clear(); }
    bool ready(int T) const { return T < (int)haveRemote.size() && haveRemote[T]; }
    void sendTurns(int hashTurn, u32 h) {
        auto b = head(PK_TURN); int ack = -1; for (int i = 0; i < (int)haveRemote.size() && haveRemote[i]; i++) ack = i; i16 dummy = 0; (void)dummy;
        put(b, &ack, 4); put(b, &hashTurn, 4); put(b, &h, 4);
        int first = tmax(peerAck + 1, 0), last = (int)local.size() - 1; if (last - first > 24) last = first + 24; int cnt = tmax(0, last - first + 1);
        put(b, &first, 4); put(b, &cnt, 4);
        for (int t = first; t <= last; t++) { u8 n = (u8)tmin((size_t)40, local[t].size()); b.push_back(n); for (int i = 0; i < n; i++) put(b, &local[t][i], sizeof(Cmd)); }
        sendRaw(b);
    }
    // returns false if the opponent left
    bool poll(double now) {
        if (sock == INVALID_SOCKET) return false;
        u8 buf[8192]; sockaddr_in from; int fl = sizeof from;
        for (;;) {
            int n = recvfrom(sock, (char*)buf, sizeof buf, 0, (sockaddr*)&from, &fl); if (n <= 0) break; if (n < 5) continue; u32 mg; memcpy(&mg, buf, 4); if (mg != NET_MAGIC) continue;
            if (isHost && !havePeer && buf[4] == PK_HELLO) { peer = from; havePeer = true; snprintf(status, sizeof status, "OPPONENT CONNECTED"); }
            if (havePeer && (from.sin_addr.s_addr != peer.sin_addr.s_addr || from.sin_port != peer.sin_port)) continue;
            lastRecv = now; const u8* p = buf + 5; int left = n - 5;
            switch (buf[4]) {
            case PK_BYE: snprintf(status, sizeof status, "OPPONENT LEFT"); return false;
            case PK_SETUP: if (!isHost && left >= (int)sizeof(NetSetup)) { memcpy(&setup, p, sizeof setup); gotSetup = true; snprintf(status, sizeof status, "CONNECTED"); } break;
            case PK_ARMY: if (left >= 2) { u16 cnt; memcpy(&cnt, p, 2); if (left >= 2 + cnt * 2 + 1) { peerArmy.resize(cnt); for (int i = 0; i < cnt; i++) memcpy(&peerArmy[i], p + 2 + i * 2, 2); gotArmy = true; peerHasArmy = p[2 + cnt * 2] != 0; } } break;
            case PK_TURN: {
                if (left < 20) break; int ack, ht, first, cnt; u32 h; memcpy(&ack, p, 4); memcpy(&ht, p + 4, 4); memcpy(&h, p + 8, 4); memcpy(&first, p + 12, 4); memcpy(&cnt, p + 16, 4); p += 20; left -= 20;
                peerAck = tmax(peerAck, ack);
                if (ht >= 0) { while ((int)remoteHash.size() <= ht) remoteHash.push_back(0); remoteHash[ht] = h | 1; if (ht < (int)localHash.size() && localHash[ht] && localHash[ht] != (h | 1)) desync = true; }
                for (int t = first; t < first + cnt && left > 0; t++) { u8 k = *p++; left--; std::vector<Cmd> v; for (int i = 0; i < k && left >= (int)sizeof(Cmd); i++) { Cmd c; memcpy(&c, p, sizeof c); p += sizeof c; left -= sizeof c; v.push_back(c); }
                    while ((int)remote.size() <= t) { remote.push_back(std::vector<Cmd>()); haveRemote.push_back(0); } if (!haveRemote[t]) { remote[t] = v; haveRemote[t] = 1; } }
            } break;
            }
        }
        return true;
    }
    void noteHash(int T, u32 h) { while ((int)localHash.size() <= T) localHash.push_back(0); localHash[T] = h | 1; if (T < (int)remoteHash.size() && remoteHash[T] && remoteHash[T] != (h | 1)) desync = true; }
};
