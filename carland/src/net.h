// net.h - driving together. One player hosts, up to seven more join over UDP (the same network, or an address). The world is
// a pure function of its seed, so nobody has to send it: guests grow the host's world themselves and everyone just says
// where their car is, twenty times a second. The host passes that on, keeps the clock and the weather, and waypoints and
// races are shared. Nothing opens a socket until somebody picks HOST or JOIN. Included by main.cpp.
#pragma once
#include <winsock2.h>
#include <ws2tcpip.h>
#ifdef _MSC_VER
#pragma comment(lib, "ws2_32.lib")
#endif
static const int NET_PORT = 27964, NET_MAX = 8; static const u32 NET_MAGIC = 0x31444C43;   // "CLD1"
enum NetMsg { NM_JOIN = 1, NM_WELCOME, NM_FULL, NM_STATE, NM_WORLD, NM_WAY, NM_RACE, NM_BYE, NM_PING };
#pragma pack(push, 1)
struct NetHead { u32 magic; u8 type, from; };
struct NetJoin { NetHead h; char name[16]; };
struct NetWelcome { NetHead h; u8 id; u32 seed; double x, z; float y, yaw; };
struct NetState { NetHead h; u32 seq; char name[16]; u8 car, up[UP_COUNT], flags, gear; float paint[3], hp; double x, z; float y, q[4], v[3], steer, rpm; int raceX, raceZ; };   // flags: 1 braking, 2 siren, 4 nitro, 8 wrecked, 16 racing
struct NetWorld { NetHead h; float tod, left, wet, snow, flood; u8 kind; };
struct NetWay { NetHead h; double x, z; char name[32]; };
struct NetRace { NetHead h; int ci, cj; float cd; };
#pragma pack(pop)
struct Peer { bool on; sockaddr_in at; float quiet; u32 seq; char name[16]; NetState st; bool fresh; float age; };
static bool netNum(float v) { return v > -1e6f && v < 1e6f; } static bool netNum(double v) { return v > -1e8 && v < 1e8; }

// the wire: sockets and who's connected, with nothing of the game in it (the self test runs a second one as the other player)
struct NetLink {
    SOCKET s = INVALID_SOCKET; bool host = false, joined = false, joining = false; int me = 0; Peer peer[NET_MAX]; sockaddr_in hostAt; float joinT = 0, joinAge = 0, beat = 0; char name[16]; u32 seq = 0, seed = 0; NetWelcome welcome; bool gotWelcome = false, refused = false, lost = false; NetWorld world; bool gotWorld = false; NetWay way; bool gotWay = false; NetRace race; bool gotRace = false;
    bool on() const { return s != INVALID_SOCKET; }
    bool open(int port, bool local) {
        static bool wsa = false; if (!wsa) { WSADATA d; if (WSAStartup(MAKEWORD(2, 2), &d)) return false; wsa = true; } close(false); s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP); if (s == INVALID_SOCKET) return false;
        sockaddr_in a; memset(&a, 0, sizeof a); a.sin_family = AF_INET; a.sin_port = htons((u_short)port); a.sin_addr.s_addr = htonl(local ? INADDR_LOOPBACK : INADDR_ANY); if (bind(s, (sockaddr*)&a, sizeof a)) { closesocket(s); s = INVALID_SOCKET; return false; }
        u_long nb = 1; ioctlsocket(s, FIONBIO, &nb); BOOL yes = TRUE; setsockopt(s, SOL_SOCKET, SO_BROADCAST, (char*)&yes, sizeof yes); BOOL no = FALSE; DWORD got; WSAIoctl(s, _WSAIOW(IOC_VENDOR, 12), &no, sizeof no, 0, 0, &got, 0, 0);   /* or a guest that vanished makes every later read fail */
        for (Peer& p : peer) p = Peer(); host = joined = joining = gotWelcome = refused = lost = gotWorld = gotWay = gotRace = false; me = 0; return true; }
    template <class T> void head(T& m, int type) { m.h.magic = NET_MAGIC; m.h.type = (u8)type; m.h.from = (u8)me; }
    template <class T> void to(const sockaddr_in& a, const T& m) { sendto(s, (const char*)&m, sizeof m, 0, (const sockaddr*)&a, sizeof a); }
    template <class T> void all(const T& m, int except = -1) { if (!on()) return; if (!host) { if (joined) to(hostAt, m); return; } for (int i = 1; i < NET_MAX; i++) if (peer[i].on && i != except) to(peer[i].at, m); }
    void close(bool bye = true) { if (s == INVALID_SOCKET) return; if (bye) { NetHead h = { NET_MAGIC, NM_BYE, (u8)me }; all(h); } closesocket(s); s = INVALID_SOCKET; host = joined = joining = false; }
    bool hostOn(int port, bool local, u32 sd) { if (!open(port, local)) return false; host = joined = true; seed = sd; me = 0; return true; }
    bool join(const char* addr, int port, bool local) {
        if (!open(0, local)) return false; memset(&hostAt, 0, sizeof hostAt); hostAt.sin_family = AF_INET; hostAt.sin_port = htons((u_short)port); if (!addr || !*addr) hostAt.sin_addr.s_addr = INADDR_BROADCAST; else if (inet_pton(AF_INET, addr, &hostAt.sin_addr) != 1) { close(false); return false; } joining = true; joinT = joinAge = 0; return true; }
    int who(const sockaddr_in& a) const { for (int i = 1; i < NET_MAX; i++) if (peer[i].on && peer[i].at.sin_addr.s_addr == a.sin_addr.s_addr && peer[i].at.sin_port == a.sin_port) return i; return -1; }
    void drop(int i) { peer[i].on = false; if (host) { NetHead h = { NET_MAGIC, NM_BYE, (u8)i }; all(h, i); } }
    void pump(float dt, double hx, double hz, float hy, float hyaw) {   // hx..: where a new guest should appear
        if (!on()) return; if (joining) { joinAge += dt; joinT -= dt; if (joinT <= 0) { joinT = 0.5f; NetJoin j; memset(&j, 0, sizeof j); head(j, NM_JOIN); memcpy(j.name, name, 16); to(hostAt, j); } }
        beat -= dt; if (joined && beat <= 0) { beat = 1; NetHead h = { NET_MAGIC, NM_PING, (u8)me }; all(h); }   // still here, even while a world is loading or the game is paused
        for (int i = 0; i < NET_MAX; i++) if (peer[i].on) { peer[i].quiet += dt; peer[i].age += dt; if (peer[i].quiet > 8) { if (!host && i == 0) lost = true; drop(i); } }
        char b[1024]; for (int n = 0; n < 400; n++) {
            sockaddr_in a; int al = sizeof a, r = recvfrom(s, b, sizeof b, 0, (sockaddr*)&a, &al); if (r <= 0) break; if (r < (int)sizeof(NetHead)) continue; NetHead h; memcpy(&h, b, sizeof h); if (h.magic != NET_MAGIC) continue; int from;
            if (host) {
                from = who(a); if (h.type == NM_JOIN && r == sizeof(NetJoin)) {
                    if (from < 0) for (int i = 1; i < NET_MAX && from < 0; i++) if (!peer[i].on) { from = i; peer[i] = Peer(); peer[i].on = true; peer[i].at = a; memcpy(peer[i].name, b + sizeof(NetHead), 16); peer[i].name[15] = 0; }
                    if (from < 0) { NetHead f = { NET_MAGIC, NM_FULL, 0 }; to(a, f); continue; } NetWelcome w; memset(&w, 0, sizeof w); head(w, NM_WELCOME); w.id = (u8)from; w.seed = seed; w.x = hx; w.z = hz; w.y = hy; w.yaw = hyaw; to(a, w); continue; }
                if (from < 0) continue; peer[from].quiet = 0; if (h.from != from) continue;   // you only speak for yourself
            } else {
                if (h.type == NM_FULL && joining) { refused = true; joining = false; continue; } if (h.type == NM_WELCOME && joining && r == sizeof(NetWelcome)) { memcpy(&welcome, b, sizeof welcome); if (welcome.id < 1 || welcome.id >= NET_MAX || !netNum(welcome.x) || !netNum(welcome.z) || !netNum(welcome.y) || !netNum(welcome.yaw)) continue; hostAt = a; me = welcome.id; seed = welcome.seed; joining = false; joined = gotWelcome = true; peer[0] = Peer(); peer[0].on = true; continue; }
                if (!joined || a.sin_addr.s_addr != hostAt.sin_addr.s_addr || a.sin_port != hostAt.sin_port) continue; peer[0].quiet = 0; from = h.from; if (from >= NET_MAX || from == me) { if (h.type == NM_BYE && from == me) lost = true; continue; }
            }
            if (h.type == NM_BYE) { if (!host && from == 0) lost = true; drop(from); continue; }
            if (h.type == NM_STATE && r == sizeof(NetState)) { NetState t; memcpy(&t, b, sizeof t); bool ok = t.car < NCARS && netNum(t.x) && netNum(t.z) && netNum(t.y) && netNum(t.hp) && netNum(t.steer) && netNum(t.rpm); for (float f : t.q) ok = ok && f >= -1.01f && f <= 1.01f; for (float f : t.v) ok = ok && f > -200 && f < 200; for (float f : t.paint) ok = ok && f >= 0 && f <= 1; for (u8 u : t.up) ok = ok && u <= 3; if (!ok) continue;
                Peer& p = peer[from]; if (!p.on) { p = Peer(); p.on = true; } p.quiet = 0; if (p.fresh && (int)(t.seq - p.seq) <= 0) continue; t.name[15] = 0; for (char* q = t.name; *q; q++) if (*q < 32 || *q > 126) *q = '?'; p.seq = t.seq; p.st = t; p.fresh = true; p.age = 0; memcpy(p.name, t.name, 16); if (host) all(t, from); }
            else if (h.type == NM_WORLD && !host && from == 0 && r == sizeof(NetWorld)) { NetWorld t; memcpy(&t, b, sizeof t); if (t.kind < WX_COUNT && t.tod >= 0 && t.tod < 24.01f && t.wet >= 0 && t.wet <= 1 && t.snow >= 0 && t.snow <= 1 && t.flood >= 0 && t.flood <= 1) { world = t; gotWorld = true; } }
            else if (h.type == NM_WAY && r == sizeof(NetWay)) { NetWay t; memcpy(&t, b, sizeof t); t.name[31] = 0; for (char* q = t.name; *q; q++) if (*q < 32 || *q > 126) *q = '?'; if (netNum(t.x) && netNum(t.z)) { way = t; gotWay = true; if (host) all(t, from); } }
            else if (h.type == NM_RACE && r == sizeof(NetRace)) { NetRace t; memcpy(&t, b, sizeof t); if (abs(t.ci) < 1000000 && abs(t.cj) < 1000000 && t.cd > 0 && t.cd < 30) { race = t; gotRace = true; if (host) all(t, from); } }
        }
    }
};

// ------------------------------------------------------------------ the game's side of it
static NetLink g_net; static bool g_netType; static Save g_homeSave; static std::unordered_set<u64> g_homeSeen; static char g_netAddr[24]; static int g_netSel; static float g_sendT, g_worldT, g_raceT, g_raceOffer; static NetRace g_offer;
static const char* myName() { static char n[16]; if (!n[0]) { snprintf(n, sizeof n, "DRIVER %d", (int)(GetTickCount() % 900) + 100); } return n; }   // never the PC's or the person's name: that would be telling strangers
static int netCount() { int n = 0; for (int i = 0; i < NET_MAX; i++) if (g_net.peer[i].on && g_net.peer[i].fresh) n++; return n; }
// a guest's own save keeps its own world: only what they earn and own comes home with them
static void carryHome() { storeCond(); Save& h = g_homeSave; h.money = SV.money; h.car = SV.car; for (int i = 0; i < NCARS; i++) h.cars[i] = SV.cars[i]; h.driven = SV.driven; h.wins = SV.wins; h.events = SV.events; h.rep = SV.rep; for (int i = 0; i < 3; i++) h.winK[i] = SV.winK[i]; h.escapes = SV.escapes; h.busts = SV.busts; h.smashed = SV.smashed; h.bestStars = SV.bestStars; h.chal = SV.chal; h.hours = SV.hours; for (int i = 0; i < NJOB; i++) h.jobs[i] = SV.jobs[i]; h.restored = SV.restored; }
static void guestSave() { carryHome(); Save away = SV; std::unordered_set<u64> seen = WLD.explored; bool live = g_condLive; SV = g_homeSave; WLD.explored = g_homeSeen; g_condLive = g_guest = false; writeSave(); SV = away; WLD.explored = seen; g_condLive = live; g_guest = true; }   // writeSave calls this for a guest
static void newWorld(u32 seed); static void beginLoad(double x, double z, float yaw, int after, float y); static void savePos();
static void netVisit() {   // the host said yes: grow their world and turn up beside them
    const NetWelcome& w = g_net.welcome; savePos(); writeSave(); g_homeSave = SV; g_homeSeen = WLD.explored; Save mine = SV; newWorld(w.seed); SV.money = mine.money; SV.car = mine.car; for (int i = 0; i < NCARS; i++) SV.cars[i] = mine.cars[i]; SV.driven = mine.driven; SV.wins = mine.wins; SV.events = mine.events; SV.rep = mine.rep; for (int i = 0; i < 3; i++) SV.winK[i] = mine.winK[i]; SV.escapes = mine.escapes; SV.busts = mine.busts; SV.smashed = mine.smashed; SV.bestStars = mine.bestStars; SV.chal = mine.chal; SV.hours = mine.hours; for (int i = 0; i < NJOB; i++) SV.jobs[i] = mine.jobs[i]; SV.restored = mine.restored;
    g_guest = true; g_cruise = false; float a = w.yaw; beginLoad(w.x - sinf(a) * 9.0 * w.id, w.z + cosf(a) * 9.0 * w.id, a, ST_DRIVE, w.y); toast("JOINED", "you're in their world now", CYAN, 1, 3.5f); }
static void netLeave(const char* why) {
    bool was = g_net.on(); g_net.close(); for (size_t i = 0; i < g_ag.size();) { if (g_ag[i].role == ROLE_NET) { g_ag[i] = g_ag.back(); g_ag.pop_back(); } else i++; } g_raceOffer = 0;
    if (g_guest) { carryHome(); writeSave(); Save home = g_homeSave; std::unordered_set<u64> seen = g_homeSeen; newWorld(home.seed); SV = home; WLD.explored = seen; g_guest = false; g_tod = SV.tod; g_paused = false; beginLoad(SV.px, SV.pz, SV.yaw, ST_DRIVE, SV.py); rebuildKnown(); } if (was && why) toast("TRIP OVER", why, GREY, 1, 3.5f); }
static Agent* netCar(int id) { for (Agent& a : g_ag) if (a.role == ROLE_NET && a.tag == id) return &a; return 0; }
static void netSend() {
    NetState t; memset(&t, 0, sizeof t); g_net.head(t, NM_STATE); t.seq = ++g_net.seq; memcpy(t.name, g_net.name, 16); const Car& c = g_pc; t.car = (u8)c.id; for (int i = 0; i < UP_COUNT; i++) t.up[i] = (u8)clampf((float)c.tune.up[i], 0, 3); t.flags = (c.braking ? 1 : 0) | (g_siren ? 2 : 0) | (c.nitroOn ? 4 : 0) | (g_wreckT > 0 ? 8 : 0) | (g_race.on ? 16 : 0); t.gear = (u8)tmax(0, c.gear); t.paint[0] = clampf(c.paint.x, 0, 1); t.paint[1] = clampf(c.paint.y, 0, 1); t.paint[2] = clampf(c.paint.z, 0, 1); t.hp = c.hp; t.x = wX(c.p.x); t.z = wZ(c.p.z); t.y = c.p.y; t.q[0] = c.vq.x; t.q[1] = c.vq.y; t.q[2] = c.vq.z; t.q[3] = c.vq.w; t.v[0] = clampf(c.v.x, -199, 199); t.v[1] = clampf(c.v.y, -199, 199); t.v[2] = clampf(c.v.z, -199, 199); t.steer = c.steer; t.rpm = c.rpm; if (g_race.on) { t.raceX = g_race.d.poi.ci; t.raceZ = g_race.d.poi.cj; } g_net.all(t); }
static void netCars(float dt) {   // everybody else's car, carried along its last known course and eased onto the next one
    for (int i = 0; i < NET_MAX; i++) { Peer& p = g_net.peer[i]; Agent* a = netCar(i); if (!p.on || !p.fresh) { if (a) { size_t k = a - g_ag.data(); g_ag[k] = g_ag.back(); g_ag.pop_back(); } continue; }
        const NetState& t = p.st; vec3 col = V(t.paint[0], t.paint[1], t.paint[2]); if (len2d((float)(t.x - pWX()), (float)(t.z - pWZ())) > 900) { if (a) { size_t k = a - g_ag.data(); g_ag[k] = g_ag.back(); g_ag.pop_back(); } continue; }
        vec3 v = V(t.v[0], t.v[1], t.v[2]), at = toLocal(t.x, t.y, t.z) + v * tmin(p.age, 0.4f); quat q = { t.q[3], t.q[0], t.q[1], t.q[2] }; if (q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w < 0.5f) q = qyaw(0); q = qnorm(q); bool snap = false;
        Tune tn; for (int u = 0; u < UP_COUNT; u++) tn.up[u] = t.up[u]; if (!a || a->car.id != t.car || memcmp(a->car.tune.up, tn.up, sizeof tn.up) || len(a->car.paint - col) > 0.01f) { if (!a) { Agent n = Agent(); n.role = ROLE_NET; n.tag = i; g_ag.push_back(n); a = &g_ag.back(); } a->car.init(t.car, tn, col); a->model = modelFor(t.car, col, tn); settleCar(a->car); snap = true; }
        Car& c = a->car; snprintf(a->name, sizeof a->name, "%s", p.name); if (len(c.p - at) > 14) snap = true; float k = snap ? 1 : 1 - expf(-dt * 14); c.p = mix(c.p, at, k); c.v = v; float dq = c.vq.x * q.x + c.vq.y * q.y + c.vq.z * q.z + c.vq.w * q.w, sg = dq < 0 ? -1.0f : 1.0f; quat r = { lerpf(c.vq.w, q.w * sg, k), lerpf(c.vq.x, q.x * sg, k), lerpf(c.vq.y, q.y * sg, k), lerpf(c.vq.z, q.z * sg, k) }; c.vq = c.q = snap ? q : qnorm(r);
        vec3 f = c.fwd(); c.yaw = atan2f(-f.x, -f.z); c.w = V(0, 0, 0); c.steer = clampf(t.steer, -0.8f, 0.8f); c.rpm = clampf(t.rpm, 800, 12000); c.gear = t.gear; c.braking = t.flags & 1; c.nitroOn = (t.flags & 4) != 0; c.nitro = 1; c.hp = clampf(t.hp, 1, 100); c.grounded = true; for (int w = 0; w < 4; w++) { c.wheelRot[w] += dot(v, f) / c.st.wheelR * dt; c.contact[w] = true; c.slip[w] = 0; } if (c.st.trL > 0) trailerStep(c, WLD, g_ox, g_oz, tmax(dt, 1e-4f));
        a->siren = (t.flags & 2) != 0 && hasSiren(c.id); a->burnT = t.flags & 8 ? 1.0f : 0.0f; bool rc = g_race.on && (t.flags & 16) && t.raceX == g_race.d.poi.ci && t.raceZ == g_race.d.poi.cj; if (rc && !a->netRace) { a->path = g_race.d.path; a->idx = a->drv.idx = a->path.nearest(t.x, t.z, 0, (int)a->path.p.size()); a->lastS = a->path.s[a->idx]; a->lap = 0; a->prog = -10; a->finished = false; a->finishT = 0; a->cpN = 0; } if (!rc && !(a->finished && g_race.on)) a->netRace = false; else a->netRace = true; } }
static bool joinRace() { Poi p; { GraphCache gc; if (!poiAt(g_offer.ci, g_offer.cj, p) || p.type != POI_RACE) return false; } if (!buildRace(p, g_card)) return false; if (g_job.on) jobEnd(0); float cd = g_offer.cd - (20 - g_raceOffer); if (cd < 0.5f) return false; g_raceOffer = 0; startRace(); g_race.cd = cd; return true; }
static void netUpdate(float dt) {
    if (!g_net.on()) return; g_net.pump(dt, pWX(), pWZ(), g_pc.p.y, yawOf(g_pc.fwd()));
    if (g_net.refused) { netLeave("that trip is full"); g_net.refused = false; return; } if (g_net.joining && g_net.joinAge > 8) { g_net.close(false); toast("NOBODY ANSWERED", "is the other player hosting?", RED, 1, 3.5f); return; } if (g_net.lost) { g_net.lost = false; netLeave("lost the host"); return; }
    if (g_net.gotWelcome) { g_net.gotWelcome = false; netVisit(); return; } if (!g_net.joined || g_state == ST_LOADING || g_state == ST_TITLE) return;
    static int had; int now = netCount(); if (now != had) { if (now > had) toast("SOMEONE'S HERE", "another driver is on the road", CYAN, 0, 2.6f); else toast("A DRIVER LEFT", "", GREY, 0, 2); had = now; }
    g_sendT -= dt; if (g_sendT <= 0) { g_sendT = 0.05f; netSend(); } netCars(dt);
    if (g_net.host) { g_worldT -= dt; if (g_worldT <= 0) { g_worldT = 1; NetWorld w; memset(&w, 0, sizeof w); g_net.head(w, NM_WORLD); w.tod = g_tod; w.kind = (u8)g_wx.kind; w.left = g_wx.left; w.wet = g_gnd.wet; w.snow = g_gnd.snow; w.flood = g_gnd.flood; g_net.all(w); } }
    else if (g_net.gotWorld) { g_net.gotWorld = false; const NetWorld& w = g_net.world; float d = w.tod - g_tod; if (fabsf(d) > 0.05f) g_tod = w.tod; g_wx.kind = w.kind; g_wx.left = 60; g_wx.forced = true; g_gnd.wet = w.wet; g_gnd.snow = w.snow; g_gnd.flood = w.flood; }
    if (g_net.gotWay) { g_net.gotWay = false; const NetWay& w = g_net.way; char nm[33]; snprintf(nm, sizeof nm, "%s", w.name); if (!g_job.on && !g_race.on) { setWaypoint(w.x, w.z, nm); toast("NEW STOP ON THE TRIP", nm, GOLD, 0, 2.6f); } }
    if (g_net.gotRace) { g_net.gotRace = false; if (!g_race.on) { if (g_raceOffer <= 0) { toast("RACE!", "press ENTER to line up with them", ORANGE, 1, 4); A.ui(S_CHECK, 0.5f); } g_offer = g_net.race; g_raceOffer = 20; } else if (g_race.phase == 0 && g_net.race.ci == g_race.d.poi.ci && g_net.race.cj == g_race.d.poi.cj) g_race.cd = tmin(g_race.cd, g_net.race.cd); }
    if (g_raceOffer > 0) { g_raceOffer -= dt; if (g_offer.cd - (20 - g_raceOffer) < 0.5f) g_raceOffer = 0; } }
static void netStopHost() { if (g_net.on() && g_net.host) g_net.close(); }   // the host has gone off to another world
static bool netOn() { return g_net.on() && g_net.joined; } static int netId() { return g_net.me; }
static void netRaceOn(float dt) { if (!g_net.on() || !g_net.joined || !g_race.on || g_race.phase) return; g_raceT -= dt; if (g_raceT > 0) return; g_raceT = 0.4f; NetRace r; g_net.head(r, NM_RACE); r.ci = g_race.d.poi.ci; r.cj = g_race.d.poi.cj; r.cd = clampf(g_race.cd, 0.1f, 29); g_net.all(r); }
static void shareWaypoint() { if (!g_net.on() || !g_net.joined || !SV.hasWp) return; NetWay w; memset(&w, 0, sizeof w); g_net.head(w, NM_WAY); w.x = SV.wpx; w.z = SV.wpz; snprintf(w.name, sizeof w.name, "%.31s", SV.wpName); g_net.all(w); }
static void drawNames() { for (const Agent& a : g_ag) if (a.role == ROLE_NET) { vec3 r = a.car.p + V(0, CARS[a.car.id].hgt + 0.5f, 0) - g_camL; float z = dot(r, F.f); if (z < 1 || z > 600) continue; float x = U.W * 0.5f * (1 + dot(r, F.r) / (z * F.tx)), y = U.H * 0.5f * (1 - dot(r, F.u) / (z * F.ty)); if (x < 0 || x > U.W || y < 0 || y > U.H) continue; char b[48], d[20]; distStr(d, sizeof d, z); snprintf(b, sizeof b, z > 40 ? "%s  %s" : "%s", a.name, d); U.label(x, y - 12.0f * S1, b, WHITE, S1, CYAN); } }
static bool netPage(float x, float y, float w) {   // the MULTIPLAYER page. True when closed
    U.text(x, y - 40.0f * S1, "MULTIPLAYER", WHITE, 3 * S1); bool on = g_net.on(); char v[40]; std::string vals[4]; const char* n[4]; int k = 0;
    if (g_netType) {   // typing an address
        for (int c = 0; c < 10; c++) if ((g_hit['0' + c] || g_hit[VK_NUMPAD0 + c]) && strlen(g_netAddr) < 15) { char q[2] = { (char)('0' + c), 0 }; strcat(g_netAddr, q); } if ((g_hit[VK_OEM_PERIOD] || g_hit[VK_DECIMAL]) && strlen(g_netAddr) < 15) strcat(g_netAddr, "."); if (g_hit[VK_BACK] && g_netAddr[0]) g_netAddr[strlen(g_netAddr) - 1] = 0;
        U.text(x, y, "THE HOST'S ADDRESS:", GREY, S1); snprintf(v, sizeof v, "%s%s", g_netAddr, fmodf(g_t, 1) < 0.5f ? "_" : ""); U.text(x, y + 20.0f * S1, v, ORANGE, 3 * S1); U.text(x, y + 66.0f * S1, "ENTER JOIN    ESC BACK", GREY, S1); if (g_hit[VK_ESCAPE]) { g_netType = false; g_hit[VK_ESCAPE] = false; }
        if (g_hit[VK_RETURN]) { g_hit[VK_RETURN] = false; g_netType = false; memset(g_net.name, 0, 16); snprintf(g_net.name, 16, "%s", myName()); if (!g_net.join(g_netAddr, NET_PORT, false)) toast("THAT ISN'T AN ADDRESS", "like 192.168.1.20", RED, 0, 2.5f); } return false; }
    if (!on) { n[k] = "HOST A TRIP"; k++; n[k] = "FIND ONE ON THIS NETWORK"; k++; n[k] = "JOIN AN ADDRESS"; k++; } else { n[k] = g_net.host ? "STOP HOSTING" : g_net.joining ? "STOP LOOKING" : "LEAVE THE TRIP"; k++; } n[k] = "BACK"; k++; if (g_netSel >= k) g_netSel = 0;
    int c = menu(n, vals, k, g_netSel, x, y, w, 32.0f * S1, true, 0, 0, 0); float ty = y + k * 32.0f * S1 + 10.0f * S1;
    if (!on) U.para(x, ty, w, "drive the same endless world together: up to 8 cars. Guests keep their own cars and money. Over the internet the host has to forward UDP port 27964", GREY, S1, 14.0f * S1);
    else if (g_net.joining) U.text(x, ty, "LOOKING...", GOLD, 2 * S1); else { snprintf(v, sizeof v, "%d OTHER%s HERE", netCount(), netCount() == 1 ? "" : "S"); U.text(x, ty, v, GOLD, 2 * S1); int q = 0; for (int i = 0; i < NET_MAX; i++) if (g_net.peer[i].on && g_net.peer[i].fresh) U.textf(x, ty + 26.0f * S1 + 14.0f * S1 * q++, GREY, S1, 0, "%s   %s", g_net.peer[i].name, CARS[g_net.peer[i].st.car].name); }
    if (menuBack() || c == k - 1) return true; if (c < 0) return false; memset(g_net.name, 0, 16); snprintf(g_net.name, 16, "%s", myName());
    if (on) { netLeave(g_net.joining ? 0 : "you left"); return true; } if (c == 0) { if (g_net.hostOn(NET_PORT, false, SV.seed)) toast("HOSTING", "others can join now", CYAN, 1, 3); else toast("CAN'T HOST", "something else is using the port", RED, 0, 2.5f); } else if (c == 1) { if (!g_net.join("", NET_PORT, false)) toast("NO NETWORK", "", RED, 0, 2); } else g_netType = true; return false; }
