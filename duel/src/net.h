// Two-player UDP. Each side runs its own player and is believed about where it is (state, 62.5 times a second);
// shots are judged by the shooter against what they see, and the hit is sent to the victim, who applies it and
// reports its own death. Events (shots, hits, deaths, pickups) ride in every packet until the other side acks them.
#pragma once

static const int NET_PORT = 27960;
static const uint32_t NET_MAGIC = 0x4C455544;  // "DUEL"
enum { PT_HELLO = 1, PT_WELCOME, PT_STATE, PT_BYE };
enum { NM_OFF, NM_HOST, NM_JOIN };

static SOCKET gSock = INVALID_SOCKET;
static int gNetMode = NM_OFF;
static bool gConnected = false;
static sockaddr_in gPeer;
static double gLastRecv = 0, gLastHello = 0, gPeerTime = 0, gPeerTimeAt = 0;
static float gPing = 0;
static char gNetStatus[128] = "";
static char gLocalIPs[128] = "";

struct OutEv { uint32_t seq; uint8_t type, len; uint8_t d[48]; };
static std::vector<OutEv> gOut;
static uint32_t gEvSeq = 0, gEvRecv = 0;

#pragma pack(push, 1)
struct NetState { float pos[3], vel[3], yaw, pitch; int16_t health, armor; uint8_t alive, weapon, laser, ground; char name[16]; };
struct PktHead { uint32_t magic; uint8_t type, nev; uint16_t ver; uint32_t ack; double t, echo; };
#pragma pack(pop)

static bool netLive() { return gConnected && P[1].kind == PK_REMOTE; }
static void netEvent(int type, const void* d, int len) {
  if (!netLive() || len > 48) return;
  OutEv e; e.seq = ++gEvSeq; e.type = (uint8_t)type; e.len = (uint8_t)len; memcpy(e.d, d, len);
  gOut.push_back(e);
}
struct EvDmg { int16_t dmg; uint8_t at; float dir[3]; };
struct EvDied { uint8_t bySelf, at; };
static void netSendDamage(int dmg, V3 dir, int at) { EvDmg e; e.dmg = (int16_t)dmg; e.at = (uint8_t)at; memcpy(e.dir, &dir, 12); netEvent(EV_DMG, &e, sizeof e); }
static void netSendDied(bool bySelf, int at) { EvDied e; e.bySelf = bySelf ? 1 : 0; e.at = (uint8_t)at; netEvent(EV_DIED, &e, sizeof e); }

static void sendRaw(uint8_t type);
static void netClose() {
  if (gConnected) for (int i = 0; i < 3; i++) sendRaw(PT_BYE);
  if (gSock != INVALID_SOCKET) closesocket(gSock);
  gSock = INVALID_SOCKET;
  gNetMode = NM_OFF;
  gConnected = false;
  gOut.clear();
}

static void findLocalIPs() {
  gLocalIPs[0] = 0;
  char host[256];
  if (gethostname(host, sizeof host) != 0) return;
  addrinfo hints = {}, *res = 0;
  hints.ai_family = AF_INET;
  if (getaddrinfo(host, 0, &hints, &res) != 0) return;
  for (addrinfo* a = res; a; a = a->ai_next) {
    char ip[64];
    inet_ntop(AF_INET, &((sockaddr_in*)a->ai_addr)->sin_addr, ip, sizeof ip);
    if (strlen(gLocalIPs) + strlen(ip) + 3 < sizeof gLocalIPs) { if (gLocalIPs[0]) strcat(gLocalIPs, "  "); strcat(gLocalIPs, ip); }
  }
  freeaddrinfo(res);
}

static bool netOpen(int port) {
  gSock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
  if (gSock == INVALID_SOCKET) return false;
  u_long nb = 1; ioctlsocket(gSock, FIONBIO, &nb);
  sockaddr_in a = {}; a.sin_family = AF_INET; a.sin_port = htons((u_short)port); a.sin_addr.s_addr = INADDR_ANY;
  if (bind(gSock, (sockaddr*)&a, sizeof a) != 0) { closesocket(gSock); gSock = INVALID_SOCKET; return false; }
  return true;
}

static void netResetSession() { gPeerName[0] = 0; gOut.clear(); gEvSeq = 0; gEvRecv = 0; gPeerTime = 0; gPeerTimeAt = 0; }

static bool netHost() {
  netClose();
  if (!netOpen(NET_PORT)) { snprintf(gNetStatus, sizeof gNetStatus, "Could not open UDP port %d (already in use?)", NET_PORT); return false; }
  gNetMode = NM_HOST;
  findLocalIPs();
  netResetSession();
  snprintf(gNetStatus, sizeof gNetStatus, "Hosting on port %d, waiting for an opponent", NET_PORT);
  return true;
}
static bool netJoin(const char* ip) {
  netClose();
  sockaddr_in a = {}; a.sin_family = AF_INET; a.sin_port = htons(NET_PORT);
  if (inet_pton(AF_INET, ip, &a.sin_addr) != 1) { snprintf(gNetStatus, sizeof gNetStatus, "Bad address: %s", ip); return false; }
  if (!netOpen(0)) { snprintf(gNetStatus, sizeof gNetStatus, "Could not open a UDP socket"); return false; }
  gNetMode = NM_JOIN;
  gPeer = a;
  gLastHello = 0;
  gLastRecv = gNow;
  netResetSession();
  snprintf(gNetStatus, sizeof gNetStatus, "Connecting to %s ...", ip);
  return true;
}

static void sendRaw(uint8_t type) {
  if (gSock == INVALID_SOCKET) return;
  uint8_t buf[1400];
  PktHead h = {NET_MAGIC, type, 0, 1, gEvRecv, gNow, gPeerTimeAt > 0 ? gPeerTime + (gNow - gPeerTimeAt) : 0.0};
  size_t at = sizeof h;
  if (type == PT_STATE) {
    const Player& p = P[0];
    NetState s;
    memcpy(s.pos, &p.pos, 12); memcpy(s.vel, &p.vel, 12);
    s.yaw = p.yaw; s.pitch = p.pitch; s.health = (int16_t)p.health; s.armor = (int16_t)p.armorItem;
    s.alive = p.alive; s.weapon = (uint8_t)p.weapon; s.laser = p.laserOn; s.ground = (p.onGround ? 1 : 0) | (p.ducked ? 2 : 0);
    memset(s.name, 0, sizeof s.name); memcpy(s.name, gName, strnlen(gName, 15));
    memcpy(buf + at, &s, sizeof s); at += sizeof s;
    for (auto& e : gOut) {
      if (at + 6 + e.len > sizeof buf || h.nev >= 40) break;
      memcpy(buf + at, &e.seq, 4); buf[at + 4] = e.type; buf[at + 5] = e.len; memcpy(buf + at + 6, e.d, e.len);
      at += 6 + e.len; h.nev++;
    }
  }
  memcpy(buf, &h, sizeof h);
  sendto(gSock, (const char*)buf, (int)at, 0, (sockaddr*)&gPeer, sizeof gPeer);
}

static void onConnected() {
  gConnected = true;
  P[1].kind = PK_REMOTE;
  P[1].alive = false;
  netResetSession();
  resetMatch();
  centerMsg("OPPONENT CONNECTED - FIGHT!");
  sndFrag();
}
static void onDisconnected(const char* why);

static void handleEvent(uint8_t type, const uint8_t* d, int len) {
  Player& r = P[1];
  switch (type) {
    case EV_PROJ: {
      if (len < (int)sizeof(EvProj)) break;
      EvProj e; memcpy(&e, d, sizeof e);
      V3 pos, vel; memcpy(&pos, e.pos, 12); memcpy(&vel, e.vel, 12);
      spawnProj(1, e.kind, pos, vel, e.id, false);
      if (e.kind == PJ_ROCKET) sndRocket(pos); else if (e.kind == PJ_GRENADE) sndGrenade(pos); else if (e.kind == PJ_BOLT) sndRail(pos); else sndPlasma(pos);
      r.flashT = 0.06f;
      break;
    }
    case EV_EXPLODE: {
      if (len < (int)sizeof(EvExplode)) break;
      EvExplode e; memcpy(&e, d, sizeof e);
      for (auto& pr : gProj) if (pr.on && pr.owner == 1 && pr.id == e.id) { memcpy(&pr.pos, e.pos, 12); explodeProj(pr, -1); }
      break;
    }
    case EV_RAIL: {
      if (len < (int)sizeof(EvRail)) break;
      EvRail e; memcpy(&e, d, sizeof e);
      V3 a, b; memcpy(&a, e.a, 12); memcpy(&b, e.b, 12);
      railFx(a, b, r.col);
      sndRail(a);
      break;
    }
    case EV_SHOT: {
      if (len < (int)sizeof(EvShot)) break;
      EvShot e; memcpy(&e, d, sizeof e);
      V3 o, f; memcpy(&o, e.o, 12); memcpy(&f, e.d, 12);
      shotgunPellets(1, o, f, e.seed, false);
      sndShotgun(o);
      break;
    }
    case EV_DMG: {
      if (len < (int)sizeof(EvDmg)) break;
      EvDmg e; memcpy(&e, d, sizeof e);
      V3 dir; memcpy(&dir, e.dir, 12);
      applyDamage(0, 1, e.dmg, dir, e.at);
      break;
    }
    case EV_DIED: {
      if (len < (int)sizeof(EvDied)) break;
      EvDied e; memcpy(&e, d, sizeof e);
      r.deaths++;
      char buf[96];
      if (!e.bySelf) { P[0].frags++; snprintf(buf, sizeof buf, "YOU mogged ENEMY (%s)", AT_NAME[e.at % AT_N]); centerMsg("YOU MOGGED THEM"); sndFrag(); }
      else { r.frags--; snprintf(buf, sizeof buf, "ENEMY blew itself up"); }
      feed(buf);
      gibFx(r.pos, r.vel);
      sndDeath(r.pos);
      dropArmor(1);
      r.alive = false;
      break;
    }
    case EV_ITEM: {
      if (len < 1 || d[0] >= gItems.size()) break;
      if (gItems[d[0]].up) takeItem(d[0], 1);
      break;
    }
    case EV_SND: {
      if (len < 1) break;
      if (d[0] == 0) sndJump(r.pos); else if (d[0] == 1) sndPad(r.pos);
      else if (d[0] == 3) { sndPistol(r.pos); r.flashT = 0.06f; }  // the remote's pistol shot (no tracer to draw)
      else if (d[0] == 4) { r.regen = true; sndRegen(r.pos); }      // the remote started regenerating health
      else if (d[0] == 5) r.regen = false;                         // ... and stopped
      else sndSpawn(r.netPos);
      break;
    }
  }
}

static void netPoll() {
  if (gSock == INVALID_SOCKET) return;
  uint8_t buf[2048];
  for (;;) {
    sockaddr_in from; int fl = sizeof from;
    int n = recvfrom(gSock, (char*)buf, sizeof buf, 0, (sockaddr*)&from, &fl);
    if (n <= 0) break;
    if (n < (int)sizeof(PktHead)) continue;
    PktHead h; memcpy(&h, buf, sizeof h);
    if (h.magic != NET_MAGIC) continue;
    bool fromPeer = gConnected && from.sin_addr.s_addr == gPeer.sin_addr.s_addr && from.sin_port == gPeer.sin_port;
    if (gNetMode == NM_HOST) {
      if (h.type == PT_HELLO) {
        if (!gConnected) { gPeer = from; onConnected(); fromPeer = true; }
        if (fromPeer) { gLastRecv = gNow; sendRaw(PT_WELCOME); }
        continue;
      }
    } else if (gNetMode == NM_JOIN) {
      bool fromHost = from.sin_addr.s_addr == gPeer.sin_addr.s_addr && from.sin_port == gPeer.sin_port;
      if (!fromHost) continue;
      if (!gConnected && (h.type == PT_WELCOME || h.type == PT_STATE)) onConnected();
      fromPeer = true;
    }
    if (!fromPeer) continue;
    gLastRecv = gNow;
    if (h.type == PT_BYE) { onDisconnected("Opponent left"); return; }
    if (h.t > gPeerTime) { gPeerTime = h.t; gPeerTimeAt = gNow; }
    if (h.echo > 0) { float rtt = (float)(gNow - h.echo) * 1000.0f; if (rtt >= 0 && rtt < 5000) gPing += (rtt - gPing) * 0.1f; }
    // acked events can go
    size_t k = 0;
    for (size_t i = 0; i < gOut.size(); i++) if (gOut[i].seq > h.ack) gOut[k++] = gOut[i];
    gOut.resize(k);
    if (h.type != PT_STATE || n < (int)(sizeof h + sizeof(NetState))) continue;
    NetState s; memcpy(&s, buf + sizeof h, sizeof s);
    s.name[15] = 0;
    for (int c = 0; c < 15 && s.name[c]; c++) if (s.name[c] < 32 || s.name[c] > 126) s.name[c] = '?';
    memcpy(gPeerName, s.name, 16);
    Player& r = P[1];
    bool wasAlive = r.alive;
    memcpy(&r.netPos, s.pos, 12); memcpy(&r.netVel, s.vel, 12);
    r.netT = gNow;
    r.yaw = s.yaw; r.pitch = s.pitch; r.health = s.health; (void)s.armor;  // (the remote's armour is tracked here from its EV_ITEM pickups and its death)
    r.weapon = s.weapon % NW; r.laserOn = s.laser != 0; r.onGround = (s.ground & 1) != 0; r.ducked = (s.ground & 2) != 0;
    r.vel = r.netVel;
    if (s.alive && !wasAlive) {
      r.alive = true;
      r.pos = r.prevPos = r.netPos;
      sndSpawn(r.pos);
      for (int q = 0; q < 16; q++) part(PT_SPARK, r.pos + V3{frand2() * 16, frand2() * 16, -20}, {0, 0, 150 + frand() * 200}, 0.6f, 1.8f, r.col[0], r.col[1], r.col[2]);
    }
    size_t at = sizeof h + sizeof s;
    for (int e = 0; e < h.nev; e++) {
      if (at + 6 > (size_t)n) break;
      uint32_t seq; memcpy(&seq, buf + at, 4);
      uint8_t type = buf[at + 4], ln = buf[at + 5];
      if (at + 6 + ln > (size_t)n) break;
      if (seq == gEvRecv + 1) { gEvRecv = seq; handleEvent(type, buf + at + 6, ln); }
      at += 6 + ln;
    }
    if (!s.alive) r.alive = false;
  }
}

static void netTick() {
  if (gSock == INVALID_SOCKET) return;
  if (gNetMode == NM_JOIN && !gConnected) {
    if (gNow - gLastHello > 0.25) { gLastHello = gNow; sendRaw(PT_HELLO); }
    if (gNow - gLastRecv > 10) onDisconnected("No answer from the host");
    return;
  }
  if (!gConnected) return;
  sendRaw(PT_STATE);
  if (gNow - gLastRecv > 6) onDisconnected("Connection timed out");
}

// the remote player is drawn where it said it was, nudged forward by its velocity for the packet's age
static void remoteTick() {
  Player& r = P[1];
  if (r.kind != PK_REMOTE) return;
  float age = (float)minf((float)(gNow - r.netT), 0.1f);
  r.pos = r.netPos + r.netVel * age;
}
