#pragma once
// A match in the archipelago: who is in it, who got whom, and keeping up to eight PCs together.
//   Every PC works out its own player, and the host the bots as well: nobody waits for the network to move, dig or shoot.
//   30 times a second everybody sends the host a Part: where they are, their shots in the air, and what they did (Op). The host
//   puts all parts into one Bundle, adds what only it decides (Ev: who died, who starts where, the score) and sends it to everybody.
//   The ground is never sent. It is what it was at the start, minus the digging in the bundles, plus what grew back (growBack),
//   which depends on nothing but the pictures of the players in the bundle. So it comes out the same everywhere.
//   Whoever shoots decides on their own PC whether they hit, by what they see. The host counts the health.
// A bot match is the same thing with nobody listening.
#include "net.h"
enum { EV_JOIN, EV_LEAVE, EV_KILL, EV_SPAWN, EV_OVER, EV_MATCH, EV_HEART, EV_HEARTBACK, EV_ITEM, EV_ITEMBACK, EV_STYLE, EVS }; struct Ev { u8 k = 0, a = 0, b = 0, c = 0; u16 x = 0, y = 0; char name[16] = ""; };
struct Bundle { u8 in = 0; Part p[PLAYERS]; u8 hp[PLAYERS] = {}; std::vector<Ev> ev; };
enum { NET_OFF, NET_HOST, NET_JOINING, NET_CLIENT }; enum { C_PART = 1, C_HASH, C_STYLE }; enum { H_HELLO = 1, H_DUG, H_BUNDLE, H_BYE, H_LEVEL };
struct Peer { sockaddr_in a = {}; u32 nonce = 0; Chan c; int slot = -1; bool dead = false, wait = true; char name[16] = ""; u8 style = 0; std::deque<Part> q; };   // style: the one they want
struct Seen { sockaddr_in a; char name[16]; int map, players; double heard; };   // a game on this network
static int g_net = NET_OFF, g_limit = 20, g_bots = 0, g_over = 0, g_winner = -1; static std::vector<Peer> g_peers; static std::deque<Bytes> g_bundles; static bool g_wait = true, g_joined = false, g_onlyHere = false; static char g_why[96] = "", g_selfName[16] = "";
static std::vector<Ev> g_evq; static std::vector<Seen> g_seen; static sockaddr_in g_hostAt; static int g_room;   // for so many frames one place is kept free for somebody who has asked to come in
static bool g_live = false;   // a match is running here, as a host, as a guest or with bots
static u32 g_nonce, g_frames; static double g_asked, g_began; static size_t g_bundleMax;
struct Feed { char s[64]; int t, who; }; static std::deque<Feed> g_feed;
static void feed(int who, const std::string& s) { Feed f = { "", 300, who }; snprintf(f.s, sizeof f.s, "%s", s.c_str()); g_feed.push_back(f); if (g_feed.size() > 5) g_feed.pop_front(); }
static bool isHost() { return g_net != NET_CLIENT; }
static bool g_dedicated = false, g_takeTurns = false;   // server.h: a host that doesn't play, so that all eight places are free; the maps take turns
static bool isMe(int i) { return i == g_self && !g_dedicated; }
static u32 g_secret[4];   // for cookie()
// Whoever wants to join has to send this number back first. Otherwise anybody could have a match sent to a stranger, by asking in their name
static u32 cookie(const sockaddr_in& a, u32 nonce) { u64 h = 14695981039346656037ull; for (u32 v : { g_secret[0], (u32)a.sin_addr.s_addr, (u32)a.sin_port, g_secret[1], nonce, g_secret[2], g_secret[3] }) { h = (h ^ v) * 0x9E3779B97F4A7C15ull; h ^= h >> 29; } h *= 0xBF58476D1CE4E5B9ull; return (u32)(h >> 32); }
static View viewOf(const Part& q) { return { (q.x >> 4) + q.cx, q.cy }; }

// ---- parts and bundles as bytes ----
static void putPart(Writer& w, const Part& p) {
    w.put(p.seq); w.put(p.life); w.put(p.flags); w.put(p.dig); w.put(p.x); w.put(p.aim); w.put(p.y); w.put(p.vx); w.put(p.vy); w.put(p.cx); w.put(p.cy); int n = tmin((int)p.shots.size(), 40); w.put((u8)n);
    for (int i = 0; i < n; i++) { const ShotW& s = p.shots[i]; w.put(s.id); w.put(s.kind); w.put(s.x); w.put(s.y); w.put(s.ang); w.put(s.fuse); } n = tmin((int)p.ops.size(), 120); w.put((u8)n);
    for (int i = 0; i < n; i++) { const Op& o = p.ops[i]; w.put(o.k); if (o.k == OP_DROWN) continue; w.put(o.ax); w.put(o.ay); if (o.k <= OP_BORE) { w.put(o.bx); w.put(o.by); } for (int j = 0; j < opRays(o.k); j++) { w.put(o.px[j]); w.put(o.py[j]); } if (opDug(o.k)) w.put(o.dug); if (opHits(o.k)) { w.put(o.n); for (int j = 0; j < o.n; j++) { w.put(o.who[j]); w.put(o.dmg[j]); } } }
}
static Part getPart(Reader& r) {
    Part p; p.seq = r.get<u16>(); p.life = r.get<u8>(); p.flags = r.get<u8>(); p.dig = r.get<u8>(); p.x = r.get<u16>(); p.aim = r.get<u16>(); p.y = r.get<short>(); p.vx = r.get<short>(); p.vy = r.get<short>(); p.cx = r.get<short>(); p.cy = r.get<short>(); int n = r.get<u8>(); if (n > 40) r.bad = true;
    for (int i = 0; i < n && !r.bad; i++) { ShotW s; s.id = r.get<u8>(); s.kind = r.get<u8>(); s.x = r.get<u16>(); s.y = r.get<short>(); s.ang = r.get<u8>(); s.fuse = r.get<u8>(); if (s.kind != W_GRENADE) s.kind = W_ROCKET; p.shots.push_back(s); } n = r.get<u8>(); if (n > 120) r.bad = true;
    for (int i = 0; i < n && !r.bad; i++) { Op o; o.k = r.get<u8>(); if (o.k >= OPS) { r.bad = true; break; } if (o.k != OP_DROWN) { o.ax = r.get<u16>(); o.ay = r.get<u16>(); if (o.k <= OP_BORE) { o.bx = r.get<u16>(); o.by = r.get<u16>(); } const short far_ = (short)((int)tmax(RAIL_WAY, PELLET_WAY) * 16 + 16); for (int j = 0; j < opRays(o.k); j++) { o.px[j] = tclamp(r.get<short>(), (short)-far_, far_); o.py[j] = tclamp(r.get<short>(), (short)-far_, far_); } if (opDug(o.k)) o.dug = r.get<u8>(); if (opHits(o.k)) { o.n = r.get<u8>(); if (o.n > PLAYERS) { r.bad = true; break; } for (int j = 0; j < o.n; j++) { o.who[j] = r.get<u8>() % PLAYERS; o.dmg[j] = tmin(r.get<u8>(), (u8)HEALTH); } } } p.ops.push_back(o); }
    return p;
}
static Bytes packBundle(const Bundle& b) {
    Writer w; w.put((u8)H_BUNDLE); w.put(b.in); for (int i = 0; i < PLAYERS; i++) if (b.in >> i & 1) { w.put(b.hp[i]); putPart(w, b.p[i]); }
    w.put((u8)b.ev.size()); for (auto& e : b.ev) { w.put(e.k); w.put(e.a); w.put(e.b); w.put(e.c); w.put(e.x); w.put(e.y); if (e.k == EV_JOIN) w.str(e.name); } return w.b;
}
static bool readBundle(Reader& r, Bundle& b) {
    b.in = r.get<u8>(); for (int i = 0; i < PLAYERS; i++) if (b.in >> i & 1) { b.hp[i] = r.get<u8>(); b.p[i] = getPart(r); }
    int n = r.get<u8>(); for (int i = 0; i < n && !r.bad; i++) { Ev e; e.k = r.get<u8>(); e.a = r.get<u8>(); e.b = r.get<u8>(); e.c = r.get<u8>(); e.x = r.get<u16>(); e.y = r.get<u16>(); if (e.k == EV_JOIN) r.str(e.name); if (e.k != EV_MATCH && e.a >= PLAYERS) r.bad = true; b.ev.push_back(e); } return !r.bad;
}
static Part makePart(int i) {   // of somebody who is worked out here
    Pl& p = g_pl[i]; Mole& m = p.m; Part q; q.life = p.life; q.flags = (m.dig >= 0 ? PF_EAT : 0) | (m.dead ? PF_DEAD : 0) | (m.face > 0 ? PF_RIGHT : 0); q.dig = (u8)(int)(tmax(m.dig, 0.f) * 32); q.x = w16(m.x); q.y = (short)tclamp(m.y * 8, -32000.f, 32000.f); q.vx = (short)tclamp(m.vx * 256, -32000.f, 32000.f); q.vy = (short)tclamp(m.vy * 256, -32000.f, 32000.f);
    q.aim = (u16)(int)(p.bot && p.kick < .2f ? p.b.a / TAU * 65536 : (p.bot ? p.b.sa : p.aim) / TAU * 65536); if (isMe(i)) { p.camX = g_camX; p.camY = g_camY; } q.cx = (short)tclamp(fl(p.camX) - fl(m.x), -3000, 3000); q.cy = (short)fl(p.camY);
    for (auto& s : g_proj) if (s.owner == i) { ShotW z; z.id = (u8)s.id; z.kind = (u8)s.kind; z.x = w16(s.x); z.y = (short)tclamp(s.y * 8, -32000.f, 32000.f); z.ang = (u8)(int)((s.kind == W_GRENADE ? s.rot : atan2f(s.vy, s.vx)) / TAU * 256); z.fuse = (u8)tclamp(s.fuse, 0, 255); q.shots.push_back(z); }
    q.ops.swap(p.ops); return q;
}

// ---- what a bundle does, the same on every PC ----
static void clearPl(int i) { Pl& p = g_pl[i]; p = Pl(); g_proj.erase(std::remove_if(g_proj.begin(), g_proj.end(), [&](const Proj& q) { return q.owner == i; }), g_proj.end()); }
static const float DROP_TOP = 70;   // they fall in from that far above the top of the map
static float viewTop(float y) { return tclamp(y - H / 2, 0.f, (float)WH - H); }
static int dropTicks(float from, float to) { int n = 0; for (float v = 2; from < to && n < 600; n++) { v = tmin(v + DROP_G, DROP_V); from += v; } return n; }   // how long the fall takes
static void startAt(int i, float x, float y, int life, bool drop) {   // drop: falls in from above the map, and x, y is where it lands. The camera goes down with it
    Pl& p = g_pl[i]; const float from = drop ? -DROP_TOP : y; p.drop = drop ? y : 0; p.boost = 0; if (p.mine) x = nearX(x, p.m.x); Mole m = {}; m.x = x; m.y = from; m.vy = drop ? 2.f : 0; m.hp = HEALTH; m.dig = -1; m.face = 1; p.m = m; p.life = (u8)life; p.gone = false; p.deadT = 0; p.safe = SAFE + (drop ? dropTicks(from, y) : 0); p.stun = 0; p.idle = 99; p.fx = p.tx = x; p.fy = p.ty = from; p.bt = 9; layBody(p.body, x, from, 1); if (drop) for (int k = 1; k < SEGS; k++) { Seg& q = p.body.s[k]; q.x = x - k * .4f; q.y = from - k * SEG; q.vy = 2; }   // head first
    u16 seq = p.last.seq; p.last = Part(); p.last.seq = seq; p.last.life = p.life; p.last.x = w16(x); p.last.y = (short)(y * 8); p.last.cx = -W / 2; p.last.cy = (short)tclamp(fl(y) - H / 2, 0, WH - H);   // the same on every PC: what grows back depends on it
    if (p.mine) { p.b = Brain(); p.b.foe = -1; p.camX = x - W / 2; p.camY = viewTop(from); } if (isMe(i)) { g_camX = p.camX; g_camY = p.camY; g_deadT = 0; }
}
static u32 g_mapHash;
static u32 mapHash() { u32 h = 2166136261u; for (int y = 0; y < LAKE; y++) for (int w = 1; w <= WW / 64; w++) { u64 v = g_orig.r[y][w]; h = (h ^ (u32)v) * 16777619u; h = (h ^ (u32)(v >> 32)) * 16777619u; } return h; }
static u32 g_madeSeed, g_madeLevel; static int g_madeMap = -1;   // the map that is in memory
// Painted levels. Everybody in a match gets them from the host, and the message that starts a match names them by their hash
static std::deque<Level> g_kept; static Bytes g_getting; static bool g_noLevel = false; static const size_t LEVEL_MOST = 1000000, LEVEL_BIT = 1100;
static u32 keepLevel(const Level& l) { u32 h = levelHash(l); for (auto& k : g_kept) if (levelHash(k) == h) return h; g_kept.push_back(l); if (g_kept.size() > 6) g_kept.pop_front(); return h; }
static bool useLevel(u32 h) { if (levelHash(g_level) == h) return true; for (auto& k : g_kept) if (levelHash(k) == h) { g_level = k; return true; } return false; }
static int mapIndex(int m) { return m == OWNMAP ? m : m % ISLEMAPS; }
static const char* mapName(int m) { return m != OWNMAP ? ISLEMAP[m].name : g_level.name[0] ? g_level.name : "Unnamed level"; }
static uint32_t mapSeed(int m) { return m == OWNMAP ? g_level.seed : ISLEMAP[m].seed; }
static void clearMatch();
static void loadIsles(int map, uint32_t seed) {
    const bool own = map == OWNMAP; u32 lv = own ? levelHash(g_level) : 0; g_isleMap = map; if (g_madeMap == map && g_madeSeed == seed && g_madeLevel == lv) { g_solid = g_orig; if (!g_headless) g_burn.clear(); } else { g_isleSoil = own ? g_level.soil : ISLEMAP[map].soil; g_isleSky = own ? g_level.sky : ISLEMAP[map].sky; g_isleTint = own ? g_level.tint : g_isleSky; useDeco(own ? g_level.deco : ISLEMAP[map].deco); genIsles(seed); g_madeMap = map; g_madeSeed = seed; g_madeLevel = lv; g_mapHash = mapHash(); }
    clearMatch();
}
static void clearMatch() {
    g_rng = (GetTickCount() * 48271u) | 1; g_proj.clear(); g_bits.clear(); g_booms.clear(); g_beams.clear(); g_nails.clear(); g_rays.clear(); g_flashes.clear(); g_puffs.clear(); g_gibs.clear(); g_shake = 0; g_heartOn = true; g_heartT = 0; for (auto& q : g_items) { q.on = true; q.t = 0; }
}
static void applyEv(const Ev& e) {
    static const char* const DID[WEAPONS] = { " shot ", " rocketed ", " blew up ", " railed ", " lasered " }; Pl& p = g_pl[e.a % PLAYERS]; const std::string n = p.name;
    switch (e.k) {
    case EV_HEART: {   // b: how much health that was. 0: somebody who had it all took it away from the others
        g_heartOn = false; g_heartT = HEART_BACK; sfxAt(S_HEAL, 1, e.b ? 1 : .6f, g_heart.x, g_heart.y); if (!inSight(g_heart.x, g_heart.y)) break; float x = nearX(g_heart.x, g_camX + W / 2); g_flashes.push_back({ x, g_heart.y, 0, e.b ? FL_HEART : FL_DENIED });
        for (int i = 0; i < 26; i++) g_bits.push_back({ x + rnd(-7, 7), g_heart.y + rnd(-7, 7), rnd(-1.7f, 1.7f), rnd(-2.4f, .6f), 30 + (int)rnd(0, 40), SPIDER_PAL[7 + i % 5], i % 3 ? 1 : 2 }); break; }
    case EV_HEARTBACK: g_heartOn = true; g_heartT = 0; sfxAt(S_HEAL, .5f, 1.5f, g_heart.x, g_heart.y); break;
    case EV_ITEM: {   // c: which one; b: the health somebody got from the vial, or how many spurs they have now
        if (e.c >= g_items.size()) break; Item& q = g_items[e.c]; bool heal = q.kind == IT_HEAL; q.on = false; q.t = heal ? HEAL_BACK : SPEED_BACK; if (!heal) p.boost = tmin((int)e.b, BOOST_MAX); sfxAt(heal ? S_HEAL : S_ROPE, 1, heal ? 1.3f : .8f, q.x, q.y); if (!inSight(q.x, q.y)) break;
        float x = nearX(q.x, g_camX + W / 2); const u32* S = heal ? SPIDER_PAL : HUE_PAL[2]; g_flashes.push_back({ x, q.y, 0, heal ? FL_HEAL : FL_SPEED }); for (int i = 0; i < 20; i++) g_bits.push_back({ x + rnd(-6, 6), q.y + rnd(-8, 8), rnd(-1.5f, 1.5f), rnd(-2.2f, .5f), 26 + (int)rnd(0, 34), S[7 + i % 5], i % 3 ? 1 : 2 }); break; }
    case EV_ITEMBACK: if (e.c < g_items.size()) { Item& q = g_items[e.c]; q.on = true; q.t = 0; sfxAt(S_HEAL, .4f, 1.8f, q.x, q.y); } break;
    case EV_JOIN: { bool mine = e.b ? isHost() : isMe(e.a); clearPl(e.a); p.in = true; p.bot = e.b != 0; p.mine = mine; p.m.dead = true; p.how = BY_NOTHING; p.deadT = 999; p.style = e.c; snprintf(p.name, sizeof p.name, "%s", e.name); if (!p.bot && e.a != g_self) feed(e.a, n.empty() ? std::string(p.name) + " is here" : std::string(p.name) + " is here instead of " + n); break; }
    case EV_STYLE: p.style = e.c; break;
    case EV_LEAVE: if (!p.bot) feed(e.a, n + " has left"); clearPl(e.a); break;
    case EV_KILL: {
        Pl* k = e.b < PLAYERS && e.b != e.a ? &g_pl[e.b] : 0; bool sank = p.m.dead && p.how == BY_LAKE; if (e.c == BY_LAKE) { if (!sank) splash(p.m.x, speedOf(p.m)); } else gib(p, e.x / 1.f, (float)e.y);
        p.m.dead = true; p.m.hp = 0; p.m.dig = -1; p.how = e.c; p.gone = true; p.boost = 0; p.drop = 0; p.deadT = 0; p.deaths++; if (k) k->frags++; else p.frags--; feed(k ? e.b : e.a, k ? std::string(k->name) + DID[tmin((int)e.c, WEAPONS - 1)] + n : n + " drowned");
        if (e.a == g_self) say(k ? fmt("%s got you", k->name).c_str() : "Drowned"); else if (e.b == g_self) { say(fmt("You got %s", n.c_str()).c_str()); sfx(S_WIN, .35f, 1.5f); } break; }
    case EV_SPAWN: startAt(e.a, e.x, e.y, e.b, true); break;
    case EV_OVER: g_winner = e.a; g_over = 480; sfx(S_WIN, .8f); break;
    case EV_MATCH: if (e.a == OWNMAP && !useLevel(e.x | (u32)e.y << 16)) { g_noLevel = true; break; } loadIsles(mapIndex(e.a), mapSeed(mapIndex(e.a))); g_limit = tmax(1, (int)e.b); g_over = 0; g_winner = -1; for (auto& q : g_pl) if (q.in) { q.m.dead = true; q.how = BY_NOTHING; q.gone = true; q.deadT = 999; q.frags = q.deaths = 0; q.ops.clear(); q.shots.clear(); } break;
    }
}
// A guest's own digging is done at once on their screen, long before it comes back from the host. So they keep two grounds: g_truth, which
// only knows the bundles, and g_solid, which is the same plus their own digging that is still on the way (g_mine).
static Mask g_truth; static bool g_truthOk = false; static u16 g_seq; static std::deque<std::pair<u16, std::vector<Op>>> g_mine;
static void applyBundle(const Bundle& b) {
    bool guest = !isHost(); if (guest) { if (g_truthOk) g_solid = g_truth; g_truthOk = true; }
    for (int i = 0; i < PLAYERS; i++) if (b.in >> i & 1) {
        Pl& p = g_pl[i]; if (!p.in) continue; const Part& q = b.p[i]; for (auto& o : q.ops) doOp(p, o, !p.mine); p.last = q; Mole& m = p.m; if (!m.dead && !p.gone) { if (b.hp[i] < m.hp) { m.flash = 10; if (i == g_self) { sfx(S_HURT, .8f); g_shake = tmax(g_shake, 5.f); } } m.hp = b.hp[i]; }
        if (p.mine) continue;
        std::vector<Flying> was; was.swap(p.shots); for (auto& s : q.shots) { Flying f; f.w = s; f.tx = s.x / 16.f; f.ty = s.y / 8.f; f.x = f.tx; f.y = f.ty; for (auto& o : was) if (o.w.id == s.id) { f.x = nearX(o.tx, f.tx); f.y = o.ty; } p.shots.push_back(f); }
        if (q.life != p.life) continue; p.fx = m.x; p.fy = m.y; p.tx = nearX(q.x / 16.f, m.x); p.ty = q.y / 8.f; if (fabsf(p.tx - m.x) + fabsf(p.ty - m.y) > 150) { p.fx = m.x = p.tx; p.fy = m.y = p.ty; } p.bt = 0; m.vx = q.vx / 256.f; m.vy = q.vy / 256.f; p.aim = q.aim / 65536.f * TAU; if (p.aim > PI) p.aim -= TAU; m.face = q.flags & PF_RIGHT ? 1 : -1; m.dig = q.flags & PF_EAT ? q.dig / 32.f : -1;
        if (q.flags & PF_DEAD && !m.dead) { m.dead = true; p.how = BY_LAKE; }   // it says so before the host does
    }
    for (auto& e : b.ev) applyEv(e);
    View v[PLAYERS]; int n = 0; for (auto& p : g_pl) if (p.in && (p.last.cx || p.last.cy || p.last.x)) v[n++] = viewOf(p.last); growBack(v, n); g_frames++; if (!guest) return;
    g_truth = g_solid; u16 heard = b.p[g_self].seq; if (b.in >> g_self & 1) while (!g_mine.empty() && (short)(g_mine.front().first - heard) <= 0) g_mine.pop_front(); for (auto& m : g_mine) for (auto& o : m.second) doOp(g_pl[g_self], o, false);
}

// ---- the host ----
static bool openAbove(const Pt& s) { int y0 = tmax(0, fl(viewTop(s.y))), y1 = fl(s.y) - 20; return y1 <= y0 || !g_solid.countBox(fl(s.x) - 9, y0, 19, y1 - y0); }   // nothing in the way of somebody who falls in
static Pt freeSpot() {   // somewhere on top of an island, far from everybody, and under the open sky if there is such a place
    Pt best = { WW / 2.f, 200, 0 }; float bd = -1; if (g_spots.empty()) return best; for (int k = 0; k < 40; k++) { const Pt& s = g_spots[xrand(g_rng) % g_spots.size()]; float d = 1200; for (auto& p : g_pl) if (p.in && !p.gone && !p.m.dead) d = tmin(d, apart(s.x, s.y, p.m.x, p.m.y)); d += rnd(0, 150); if (!openAbove(s)) d *= .1f; if (d > bd) { bd = d; best = s; } } return best;
}
static int freeSlot() { for (int i = 0; i < PLAYERS; i++) if (!g_pl[i].in) { bool taken = false; for (auto& e : g_evq) taken |= e.k == EV_JOIN && e.a == i; for (auto& q : g_peers) taken |= q.slot == i; if (!taken) return i; } return -1; }
static void queueJoin(int slot, bool bot, const char* name, int style) { Ev e; e.k = EV_JOIN; e.a = (u8)slot; e.b = bot; e.c = (u8)style; snprintf(e.name, sizeof e.name, "%s", name && name[0] ? name : HUE_NAME[slot]); g_evq.push_back(e); }
static void queueMatch(int map, int limit, const Level* l = 0) {   // l: a painted level, otherwise the one that is there already
    Ev e; e.k = EV_MATCH; e.a = (u8)map; e.b = (u8)limit; if (map == OWNMAP) { if (!l) l = &g_level; if (packLevel(*l).size() > LEVEL_MOST) { feed(g_self, "That level is too big to send"); return; } u32 h = keepLevel(*l); e.x = (u16)h; e.y = (u16)(h >> 16); } g_evq.push_back(e);
}
static void sendLevel(Peer& q, const Level& l) { Bytes b = packLevel(l); for (size_t at = 0; at < b.size(); at += LEVEL_BIT) { Writer w; w.put((u8)H_LEVEL); w.put((u32)at); w.put((u32)b.size()); w.b.insert(w.b.end(), b.begin() + at, b.begin() + tmin(b.size(), at + LEVEL_BIT)); q.c.push(w.b); } }
static void gotLevel(Reader& r) {   // a piece of one, in order
    u32 at = r.get<u32>(), all = r.get<u32>(); if (r.bad || all > LEVEL_MOST) return; if (!at) g_getting.clear(); if (at != g_getting.size() || at + (r.n - r.at) > all) return; g_getting.insert(g_getting.end(), r.p + r.at, r.p + r.n); if (g_getting.size() < all) return; Level l; if (parseLevel(g_getting, l)) keepLevel(l); g_getting.clear();
}
static void keepBots() {   // as many as wanted, as long as there is room
    if (g_room) g_room--; int people = g_room > 0, bots = 0, last = -1; for (int i = 0; i < PLAYERS; i++) { if (g_pl[i].in && g_pl[i].bot) { bots++; last = i; } else people += g_pl[i].in; } int want = tmin(g_bots, PLAYERS - people); for (auto& q : g_peers) if (q.slot >= 0 && !g_pl[q.slot].in) want--;
    if (bots > want && last >= 0) { Ev e; e.k = EV_LEAVE; e.a = (u8)last; g_evq.push_back(e); } for (; bots < want; bots++) { int s = freeSlot(); if (s < 0) break; queueJoin(s, true, 0, s % STYLES); }   // one of each among the bots
}
static void sendHello(Peer& q) {   // everything a PC has to know to join in: the map, who is there, and every pixel that is dug out right now
    if (g_isleMap == OWNMAP) sendLevel(q, g_level); Writer w; w.put((u8)H_HELLO); w.put((u8)q.slot); w.put((u8)g_isleMap); w.put(g_isleMap == OWNMAP ? levelHash(g_level) : 0u); w.put((u8)g_limit); w.put((short)g_over); w.put((signed char)g_winner); w.put((u8)g_heartOn); { u16 on = 0; for (size_t i = 0; i < g_items.size(); i++) on |= (u16)(g_items[i].on << i); w.put(on); }
    for (auto& p : g_pl) { w.put((u8)p.in); if (!p.in) continue; w.put((u8)p.bot); w.put((u8)p.boost); w.put(p.style); w.str(p.name); w.put((short)p.frags); w.put((short)p.deaths); w.put(p.life); w.put((u8)p.m.dead); w.put((u8)p.how); w.put((u8)tclamp(p.m.hp, 0, 255)); w.put(w16(p.m.x)); w.put((short)(tclamp(p.m.y, -3900.f, 3900.f) * 8)); } q.c.push(w.b);
    Writer d; d.put((u8)H_DUG); for (int y = 0; y < LAKE; y++) { int from = -1; for (int x = 0; x <= WW; x++) { if (!(x & 63) && x < WW && from < 0) { while (x < WW && !(g_orig.r[y][(x >> 6) + 1] & ~g_solid.r[y][(x >> 6) + 1])) x += 64; if (x >= WW) break; } bool dug = x < WW && g_orig.get(x, y) && !g_solid.get(x, y); if (dug && from < 0) from = x; if (!dug && from >= 0) { d.put((u16)y); d.put((u16)from); d.put((u16)(x - from)); from = -1; if (d.b.size() > 1100) { q.c.push(d.b); d = Writer(); d.put((u8)H_DUG); } } } } if (d.b.size() > 1) q.c.push(d.b);
}
static Part pullPart(Peer& q, const Part& old) {   // one of the parts that have come in. They don't come evenly, so two are kept waiting
    Part p = old; p.ops.clear(); if (q.wait) { if (q.q.size() < 2) return p; q.wait = false; } if (q.q.empty()) { q.wait = true; return p; }
    for (int k = q.q.size() > 4 ? 2 : 1; k > 0 && !q.q.empty(); k--) { std::vector<Op> was; was.swap(p.ops); p = q.q.front(); q.q.pop_front(); p.ops.insert(p.ops.begin(), was.begin(), was.end()); } return p;
}
static void hostFrame() {
    keepBots(); Bundle b; for (auto& q : g_peers) if (q.slot >= 0 && !g_pl[q.slot].in) { bool known = false; for (auto& e : g_evq) known |= e.k == EV_JOIN && e.a == q.slot; if (!known) { sendHello(q); queueJoin(q.slot, false, q.name, q.style); } }
    b.ev.swap(g_evq); auto restyle = [&](int i, int want) { if (!g_pl[i].in || g_pl[i].bot || g_pl[i].style == want) return; Ev e; e.k = EV_STYLE; e.a = (u8)i; e.c = (u8)want; b.ev.push_back(e); }; if (!g_dedicated) restyle(g_self, g_style); for (auto& q : g_peers) if (q.slot >= 0) restyle(q.slot, q.style); for (int i = 0; i < PLAYERS; i++) if (g_pl[i].in) { b.in |= 1 << i; if (g_pl[i].mine) b.p[i] = makePart(i); else { b.p[i] = g_pl[i].last; b.p[i].ops.clear(); for (auto& q : g_peers) if (q.slot == i) b.p[i] = pullPart(q, g_pl[i].last); } }
    auto kill = [&](int who, int by, int how, const Op& o) { Pl& v = g_pl[who]; v.gone = true; v.deadT = 0; Ev e; e.k = EV_KILL; e.a = (u8)who; e.b = (u8)by; e.c = (u8)how; e.x = o.ax >> 4; e.y = (u16)tmax(0.f, opY(o)); b.ev.push_back(e); };
    bool fresh = false; for (auto& e : b.ev) fresh |= e.k == EV_MATCH;
    if (!fresh && !g_over) for (int i = 0; i < PLAYERS; i++) if (b.in >> i & 1) for (auto& o : b.p[i].ops) {
        if (o.k == OP_DROWN && !g_pl[i].gone && b.p[i].life == g_pl[i].life) kill(i, 255, BY_LAKE, o);
        if (opHits(o.k)) for (int j = 0; j < o.n; j++) { Pl& v = g_pl[o.who[j]]; if (!v.in || v.gone || v.safe || o.who[j] == i) continue; v.hpHost -= o.dmg[j]; if (v.hpHost <= 0) kill(o.who[j], i, opWeapon(o.k), o); }
    }
    // the heart goes to whoever is closest, also to somebody who can't get any healthier
    if (!g_heartOn) { if (!fresh && g_heartT && --g_heartT <= 0) { Ev e; e.k = EV_HEARTBACK; b.ev.push_back(e); } }
    else if (!fresh && !g_over) {
        int who = -1; float bd = HEART_R; for (int i = 0; i < PLAYERS; i++) { Pl& p = g_pl[i]; if (!p.in || p.gone || p.m.dead || p.drop > 0 || apart(g_heart.x, g_heart.y, p.m.x, p.m.y) > 140) continue; float d = bodyDist(p, g_heart.x, g_heart.y); if (d < bd) { bd = d; who = i; } }
        if (who >= 0) { Pl& p = g_pl[who]; int hp = tmin(HEALTH_MAX, p.hpHost + HEART); Ev e; e.k = EV_HEART; e.a = (u8)who; e.b = (u8)(hp - p.hpHost); p.hpHost = hp; b.ev.push_back(e); }
    }
    // the vials and spurs only to somebody who can use them
    for (size_t k = 0; k < g_items.size() && !fresh; k++) {
        Item& q = g_items[k]; if (!q.on) { if (q.t && --q.t <= 0) { Ev e; e.k = EV_ITEMBACK; e.c = (u8)k; b.ev.push_back(e); } continue; } if (g_over) continue; int who = -1; float bd = HEART_R;
        for (int i = 0; i < PLAYERS; i++) { Pl& p = g_pl[i]; if (!p.in || p.gone || p.m.dead || p.drop > 0 || (q.kind == IT_HEAL ? p.hpHost >= HEALTH : p.boost >= BOOST_MAX) || apart(q.x, q.y, p.m.x, p.m.y) > 140) continue; float d = bodyDist(p, q.x, q.y); if (d < bd) { bd = d; who = i; } }
        if (who < 0) continue; Pl& p = g_pl[who]; Ev e; e.k = EV_ITEM; e.a = (u8)who; e.c = (u8)k; if (q.kind == IT_HEAL) { int hp = tmin(HEALTH, p.hpHost + HEAL); e.b = (u8)(hp - p.hpHost); p.hpHost = hp; } else e.b = (u8)(p.boost + 1); b.ev.push_back(e);
    }
    for (int i = 0; i < PLAYERS; i++) { Pl& p = g_pl[i]; b.hp[i] = (u8)tclamp(p.hpHost, 0, HEALTH_MAX); if (!p.in || !p.gone || fresh) continue; bool leaves = false; for (auto& e : b.ev) leaves |= (e.k == EV_LEAVE || e.k == EV_JOIN) && e.a == i; p.deadT += 2; if (leaves || p.deadT < RESPAWN || (g_over && p.deadT < 9000 && p.how != BY_NOTHING)) continue;
        Pt s = freeSpot(); Ev e; e.k = EV_SPAWN; e.a = (u8)i; e.b = (u8)(p.life + 1); e.x = (u16)wrapX(fl(s.x)); e.y = (u16)fl(s.y); b.ev.push_back(e); p.hpHost = HEALTH; p.gone = false; p.m.dead = false; p.m.x = s.x; p.m.y = s.y; }
    for (auto& e : b.ev) if (e.k == EV_MATCH && e.a == OWNMAP) { u32 h = e.x | (u32)e.y << 16; if (g_isleMap == OWNMAP && levelHash(g_level) == h) continue; for (auto& l : g_kept) if (levelHash(l) == h) { for (auto& q : g_peers) if (q.slot >= 0) sendLevel(q, l); break; } }   // who is here already has the one that is being played
    Bytes w = packBundle(b); g_bundleMax = tmax(g_bundleMax, w.size()); for (auto& q : g_peers) if (q.slot >= 0) q.c.push(w);
    applyBundle(b); if (!g_over && !fresh) for (int i = 0; i < PLAYERS; i++) if (g_pl[i].in && g_pl[i].frags >= g_limit) { Ev e; e.k = EV_OVER; e.a = (u8)i; g_evq.push_back(e); break; }
    if (g_over == 1) { queueMatch(g_takeTurns ? mapIndex(g_isleMap + 1) : g_isleMap, g_limit); g_over = 2; }   // the next one
}

// ---- the others ----
static void leaveGame(const char* why) {
    if (g_sock != INVALID_SOCKET) { Writer w; w.put(NET_MAGIC); w.put((u8)'B'); w.put(g_nonce); for (int k = 0; k < 3; k++) { if (g_net == NET_CLIENT || g_net == NET_JOINING) netSend(g_hostAt, w.b); for (auto& q : g_peers) { Writer v; v.put(NET_MAGIC); v.put((u8)'B'); v.put(q.nonce); netSend(q.a, v.b); } } } closeRouter(); netShut(); g_peers.clear(); g_bundles.clear(); g_seen.clear(); g_net = NET_OFF; g_joined = false; snprintf(g_why, sizeof g_why, "%s", why);
}
static void gotHello(Reader& r) {
    int slot = r.get<u8>() % PLAYERS, map = mapIndex(r.get<u8>()); u32 lv = r.get<u32>(); int limit = r.get<u8>(), over = r.get<short>(), win = r.get<signed char>(); bool heart = r.get<u8>() != 0; u16 on = r.get<u16>(); if (map == OWNMAP && !useLevel(lv)) { leaveGame("The level of the host didn't arrive in one piece."); return; } g_noLevel = false; g_live = true; for (int i = 0; i < PLAYERS; i++) clearPl(i); g_self = slot; loadIsles(map, mapSeed(map)); g_heartOn = heart; for (size_t i = 0; i < g_items.size(); i++) g_items[i].on = on >> i & 1; g_limit = tmax(1, limit); g_over = over; g_winner = win; g_feed.clear(); g_msgT = 0; g_lap = 0;
    for (auto& p : g_pl) { p.in = r.get<u8>() != 0; if (!p.in) continue; p.bot = r.get<u8>() != 0; int boost = tmin((int)r.get<u8>(), BOOST_MAX); p.style = r.get<u8>(); r.str(p.name); p.frags = r.get<short>(); p.deaths = r.get<short>(); int life = r.get<u8>(); bool dead = r.get<u8>() != 0; int how = r.get<u8>(), hp = r.get<u8>(); float x = r.get<u16>() / 16.f, y = r.get<short>() / 8.f; startAt((int)(&p - g_pl), x, y, life, false); p.boost = boost; p.m.dead = dead; p.how = how; p.m.hp = hp; p.gone = dead; }
    Writer w; w.put((u8)C_HASH); w.put((u8)map); w.put(g_madeLevel); w.put(g_mapHash); g_peers[0].c.push(w.b); g_bundles.clear(); g_mine.clear(); g_seq = 0; g_truthOk = false; g_wait = true; g_joined = true; g_camX = WW / 2; g_camY = 400;
}
static void fromHost(const Bytes& b) {
    Reader r(b.data() + 1, b.size() - 1); switch (b.empty() ? 0 : b[0]) {
    case H_HELLO: gotHello(r); break;
    case H_DUG: while (r.at + 6 <= r.n) { int y = r.get<u16>(), x = r.get<u16>(), n = r.get<u16>(); if (y < LAKE && n && x + n <= WW) carveSpan(y, x, x + n - 1); } break;
    case H_LEVEL: gotLevel(r); break;
    case H_BUNDLE: g_bundles.push_back(b); break;
    case H_BYE: { char s[16]; r.str(s); leaveGame(!strcmp(s, "map") ? "This PC makes a different map than the host. Use the same exe." : "The host has ended the game."); break; } }
}
static void clientFrame() {
    static int asked = -1; if (g_pl[g_self].in && g_pl[g_self].style == g_style) asked = -1; else if (g_pl[g_self].in && asked != g_style) { asked = g_style; Writer w; w.put((u8)C_STYLE); w.put((u8)g_style); g_peers[0].c.push(w.b); }   // picked another one while playing
    if (g_pl[g_self].in) { Writer w; w.put((u8)C_PART); Part q = makePart(g_self); q.seq = ++g_seq; putPart(w, q); g_peers[0].c.push(w.b); g_mine.push_back({ q.seq, q.ops }); }
    if (g_wait) { if (g_bundles.size() < 3) return; g_wait = false; } if (g_bundles.empty()) { g_wait = true; return; }   // they don't come evenly, so a few are kept waiting: a tenth of a second
    int n = g_bundles.size() > 20 ? (int)g_bundles.size() - 3 : g_bundles.size() > 5 ? 2 : 1; while (n-- > 0 && !g_bundles.empty()) { Bytes b; b.swap(g_bundles.front()); g_bundles.pop_front(); Reader r(b.data() + 1, b.size() - 1); Bundle u; if (readBundle(r, u)) applyBundle(u); }
    if (g_noLevel) { g_noLevel = false; leaveGame("The level of the host didn't arrive in one piece."); }
}
static bool hostGame(bool onlyHere = false) { leaveGame(""); if (!netOpen(onlyHere ? NET_PORT + 7 : g_port, onlyHere)) { snprintf(g_why, sizeof g_why, "Port %d is in use. Is a game being hosted on this PC already?", g_port); return false; } std::random_device rd; for (u32& s : g_secret) s = rd(); g_net = NET_HOST; return true; }
static u32 g_cookie;
static bool joinGame(const char* where, bool onlyHere = false) {
    leaveGame(""); g_cookie = 0; if (!netOpen(0, onlyHere)) { snprintf(g_why, sizeof g_why, "No network."); return false; } if (!netFind(where, g_hostAt)) { netShut(); snprintf(g_why, sizeof g_why, "There is no address like that."); return false; } g_net = NET_JOINING; g_nonce = GetTickCount() * 2654435761u + (u32)(size_t)GetCurrentProcessId(); g_asked = 0; g_began = netNow(); return true;
}
// Everything that has come in. Call it often
static void netPoll() {
    if (g_sock == INVALID_SOCKET) return; double t = netNow(); static u8 buf[65536]; sockaddr_in a; int al = sizeof a, n;
    if (g_net == NET_JOINING && t - g_asked > .3) { g_asked = t; Writer w; w.put(NET_MAGIC); w.put((u8)'J'); w.put(NET_VERSION); w.put(g_nonce); w.str(g_selfName); w.put(g_cookie); w.put((u8)g_style); netSend(g_hostAt, w.b); if (t - g_began > 6) { leaveGame("Nobody answered there. Has the host opened UDP port 47620?"); return; } }
    while (g_sock != INVALID_SOCKET && (n = recvfrom(g_sock, (char*)buf, sizeof buf, 0, (sockaddr*)&a, &al)) != SOCKET_ERROR) {
        al = sizeof a; Reader r(buf, n); if (r.get<u32>() != NET_MAGIC) continue; u8 k = r.get<u8>(); if (r.bad) continue;
        if (k == 'I' && g_net == NET_OFF) { Seen s = {}; s.a = a; r.str(s.name); s.map = r.get<u8>() % ISLEMAPS; s.players = r.get<u8>(); s.heard = t; if (r.bad) continue; bool old = false; for (auto& o : g_seen) if (sameAddr(o.a, a)) { o = s; old = true; } if (!old && g_seen.size() < 4) g_seen.push_back(s); }
        if (g_net == NET_HOST) {
            if (n > 8192) continue;   // nobody who plays has that much to say
            if (k == 'Q') { Writer w; w.put(NET_MAGIC); w.put((u8)'I'); w.str(g_dedicated ? g_selfName : g_pl[g_self].name); w.put((u8)g_isleMap); int c = 0; for (auto& p : g_pl) c += p.in && !p.bot; w.put((u8)c); netSend(a, w.b); continue; }
            Peer* q = 0; for (auto& p : g_peers) if (sameAddr(p.a, a)) q = &p;
            if (k == 'J') { u32 ver = r.get<u32>(), nonce = r.get<u32>(); char name[16]; r.str(name); if (r.bad || (q && q->nonce == nonce)) continue; if (ver == NET_VERSION && r.get<u32>() != cookie(a, nonce)) { Writer c; c.put(NET_MAGIC); c.put((u8)'C'); c.put(nonce); c.put(cookie(a, nonce)); netSend(a, c.b); continue; } if (q) { q->dead = true; continue; } Writer w; w.put(NET_MAGIC); w.put((u8)'R'); w.put(nonce); int s = -1; if (ver == NET_VERSION) { s = freeSlot(); if (s < 0) for (auto& p : g_pl) if (p.in && p.bot) { s = -2; g_room = 30; break; } } if (s == -2) continue; if (s < 0) { w.put((u8)(ver != NET_VERSION)); netSend(a, w.b); continue; }   // a bot makes room; they ask again in a moment
                Peer p; p.a = a; p.nonce = nonce; p.slot = s; p.c.heard = t; memcpy(p.name, name, 16); p.style = r.get<u8>(); if (r.bad || p.style >= STYLES) p.style = ST_BONE; g_peers.push_back(p); LOG("somebody joins as number %d", s); continue; }
            if (!q) continue; if (k == 'B') { if (r.get<u32>() == q->nonce) q->dead = true; continue; }
            if (k == 'D') q->c.read(r, [&](const Bytes& b) { Reader m(b.data() + 1, b.size() - 1); int c = b.empty() ? 0 : b[0]; if (c == C_PART) { Part p = getPart(m); if (!m.bad && q->q.size() < 200) q->q.push_back(p); } if (c == C_STYLE) { u8 s = m.get<u8>(); if (!m.bad && s < STYLES) q->style = s; } if (c == C_HASH && m.get<u8>() == g_isleMap && m.get<u32>() == g_madeLevel && m.get<u32>() != g_mapHash) { LOG("number %d has another map", q->slot); Writer w; w.put((u8)H_BYE); w.str("map"); q->c.push(w.b); } });
        } else if ((g_net == NET_JOINING || g_net == NET_CLIENT) && sameAddr(a, g_hostAt)) {
            if (k == 'C') { if (g_net == NET_JOINING && r.get<u32>() == g_nonce) { u32 c = r.get<u32>(); if (!r.bad && c != g_cookie) { g_cookie = c; g_asked = 0; } } continue; }
            if (k == 'R') { if (g_net == NET_JOINING && r.get<u32>() == g_nonce) { leaveGame(r.get<u8>() ? "The host has another version of the game." : "That game is full."); return; } continue; } if (k == 'B') { if (r.get<u32>() == g_nonce) { leaveGame("The host has ended the game."); return; } continue; }
            if (k != 'D') continue; if (g_net == NET_JOINING) { g_net = NET_CLIENT; g_peers.clear(); g_peers.push_back(Peer()); g_peers[0].a = a; g_peers[0].c.heard = t; } std::vector<Bytes> in; g_peers[0].c.read(r, [&](const Bytes& b) { in.push_back(b); }); for (auto& b : in) { if (g_net != NET_CLIENT) return; fromHost(b); }
        }
    }
    for (size_t i = 0; i < g_peers.size();) { Peer& q = g_peers[i]; if (netNow() - q.c.heard > 10 || q.c.out.size() > 1400) q.dead = true; if (!q.dead) { i++; continue; } if (g_net == NET_CLIENT) { leaveGame("The connection to the host is gone."); return; } if (q.slot >= 0) { if (g_pl[q.slot].in) { Ev e; e.k = EV_LEAVE; e.a = (u8)q.slot; g_evq.push_back(e); } g_evq.erase(std::remove_if(g_evq.begin(), g_evq.end(), [&](const Ev& e) { return e.k == EV_JOIN && e.a == q.slot; }), g_evq.end()); } g_peers.erase(g_peers.begin() + i); }
    // while the map is still coming in no match runs here that would answer. Without this the host sends the first pieces over and over and never the rest
    static double said = 0; if (g_net == NET_CLIENT && !g_joined && t - said > 1 / 30.) { said = t; for (auto& q : g_peers) q.c.send(q.a); }
    netFlush();
}
static void lookAround() {   // for games on this network, while the menu is open
    if (g_net != NET_OFF) return; if (g_sock == INVALID_SOCKET && !netOpen(0, false)) return; double t = netNow(); if (t - g_asked > 1) { g_asked = t; Writer w; w.put(NET_MAGIC); w.put((u8)'Q'); sockaddr_in a = {}; a.sin_family = AF_INET; a.sin_port = htons(NET_PORT); for (u32 ip : { (u32)INADDR_BROADCAST, (u32)INADDR_LOOPBACK }) { a.sin_addr.s_addr = htonl(ip); netRaw(a, w.b); } }
    for (size_t i = 0; i < g_seen.size();) if (t - g_seen[i].heard > 4) g_seen.erase(g_seen.begin() + i); else i++;
}

// ---- a tick ----
static void shiftIsles(int maps) {   // moves everything by whole maps, which nobody can see
    float d = (float)maps * WW; g_lap -= d; g_camX += d; g_mx += d; for (auto& p : g_pl) { p.m.x += d; p.camX += d; p.mx += d; p.fx += d; p.tx += d; p.b.gx += d; p.b.lx += d; for (auto& q : p.body.s) q.x += d; for (auto& q : p.shots) { q.x += d; q.tx += d; } }
    for (auto& q : g_proj) q.x += d; for (auto& q : g_bits) q.x += d; for (auto& q : g_booms) q.x += d; for (auto& q : g_beams) q.x += d; for (auto& q : g_nails) q.x += d; for (auto& q : g_flashes) q.x += d; for (auto& q : g_rays) q.x += d; for (auto& q : g_gibs) q.x += d; for (auto& q : g_puffs) q.x += d;
}
static void comeNear(Pl& p, float x) { float d = nearX(p.m.x, x) - p.m.x; if (!d) return; p.m.x += d; p.camX += d; p.mx += d; p.fx += d; p.tx += d; p.b.gx += d; p.b.lx += d; for (auto& q : p.body.s) q.x += d; }   // everybody at the copy of the map that the picture shows
static void follow(const Pl& p, float lookX, float lookY, float& cx, float& cy) {   // the camera looks ahead, but never above the top of the map or below its bottom. It goes down with whoever falls in, a little ahead, but not past where they land
    Mole m = p.m; if (p.drop > 0) { m.y = tmin(m.y + m.vy * 6, p.drop); m.vy = 0; } float tx = m.x + lookX * .35f + m.vx * 14, ty = m.y - 6 + lookY * .35f + m.vy * 11; cx += (tx - W / 2 - cx) * .1f; cy = tclamp(cy + (ty - H / 2 - cy) * .1f, 0.f, (float)WH - H);
}
static void tickIsles(Input in) {
    g_tick++; if (g_msgT) g_msgT--; for (auto& f : g_feed) f.t--; while (!g_feed.empty() && g_feed.front().t <= 0) g_feed.pop_front(); g_mx = in.tx; g_my = in.ty; bool arms = !g_over; if (g_over > 1 || (g_over && !isHost())) g_over--;
    for (int i = 0; i < PLAYERS; i++) { Pl& p = g_pl[i]; if (!p.in) continue; if (p.mine) { Input k = isMe(i) ? in : think(p); tickPl(p, k, arms); if (!isMe(i) && !p.m.dead) follow(p, 0, 0, p.camX, p.camY); } else glidePl(p); heatTick(p); comeNear(p, g_camX + W / 2); }
    tickArms(); gibTick(); fxTick(); g_shake *= .88f; Pl& me = g_pl[g_self]; if (!g_dedicated && (!me.m.dead || me.how == BY_LAKE)) follow(me, in.tx - g_camX - W / 2, in.ty - g_camY - H / 2, g_camX, g_camY); if (me.m.dead) g_deadT++;
    if (g_tick & 1) { if (isHost()) hostFrame(); else clientFrame(); if (g_sock != INVALID_SOCKET) { for (auto& q : g_peers) q.c.send(q.a); netFlush(); } }
    if (!g_dedicated && fabsf(g_pl[g_self].m.x) > WW * 4) shiftIsles(-(int)floorf(g_pl[g_self].m.x / WW));
}
static void newIsles(uint32_t seed) {   // a new match on this PC, with nobody in it but you. Bots come in with the next tick
    g_live = true; loadIsles(g_isleMap, seed); for (int i = 0; i < PLAYERS; i++) clearPl(i); g_self = 0; if (g_dedicated) { g_lap = 0; g_over = 0; g_winner = -1; g_evq.clear(); g_feed.clear(); g_camX = WW / 2.f; g_camY = WH / 2.f; return; } Pl& p = g_pl[0]; p.in = p.mine = true; p.style = (u8)g_style; snprintf(p.name, sizeof p.name, "%s", g_selfName[0] ? g_selfName : HUE_NAME[0]);
    g_lap = 0; g_over = 0; g_winner = -1; g_evq.clear(); g_feed.clear(); g_msgT = 0; Pt s = freeSpot(); startAt(0, s.x, s.y, 1, true); p.hpHost = HEALTH;
}
static void emptyIsles(int map) {   // a map with nobody on it, for the main menu
    g_live = false; loadIsles(map, mapSeed(map)); for (int i = 0; i < PLAYERS; i++) clearPl(i); g_self = 0; g_bots = 0; g_lap = 0; g_over = 0; g_winner = -1; g_evq.clear(); g_feed.clear(); g_msgT = 0;
}
