// lgv - lightning gun vampire. No menu: you start in the game. Everybody is a cylinder on a big flat plane under a
// black sky. Hold fire to beam; 90% of the damage you deal comes back to you as health. 5 second respawns.
// Everything (movement, damage, networking) runs in fixed 1 ms ticks: 1000 Hz simulation, 1000 Hz input packets,
// 1000 Hz snapshots. Rendering is uncapped: one fullscreen ray-traced triangle plus a HUD, prerecorded command
// buffers, immediate present.
//
// Networking: the first copy on a PC hosts a UDP server on port 28960 and plays a bot. Anyone who starts it with the
// host's address (lgv.exe 1.2.3.4, or "connect 1.2.3.4" in lgv.cfg) joins; the bot leaves while real people are on.
// Clients move themselves (instant feel) and the server checks beams against where the shooter actually saw people
// (lag compensation from a 1 second per-tick position history).
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <mmsystem.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <math.h>
#include <vector>
#include <atomic>
#define VK_NO_PROTOTYPES
#include <vulkan/vk_platform.h>
#include <vulkan/vulkan_core.h>
#include <vulkan/vulkan_win32.h>
#include "shaders_spv.h"

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
template <class T> static inline T tmin(T a, T b) { return a < b ? a : b; }
template <class T> static inline T tmax(T a, T b) { return a > b ? a : b; }

// ---------------------------------------------------------------------------------------------------------------
// Rules
static const int MAXP = 8, BOT_SLOT = 7;
static const float DT = 0.001f;                 // 1 ms ticks
static const float PR = 0.5f, PH = 1.8f, EYE = 1.6f;
static const float GRAV = 25.f, JUMPV = 8.4f, MAXSPD = 10.f, GACC = 10.f, AACC = 1.f, FRICT = 6.f, STOPSPD = 3.1f;
static const float LG_RANGE = 30.f;
static const int HPMAX = 100000;                // milli-hp
static const int LG_DMG = 120;                  // milli-hp per ms = 120 hp/s
static const int VAMP_PCT = 90;
static const int RESPAWN_MS = 5000;
static const float WORLD = 200.f;
static const u16 DEFAULT_PORT = 28960;
enum { B_FWD = 1, B_BACK = 2, B_LEFT = 4, B_RIGHT = 8, B_JUMP = 16, B_FIRE = 32 };

struct Player {
  bool active, bot, alive, firing, hitting, hurt, onGround, remote;
  float p[3], v[3], yaw, pitch;
  int hp, respawn, score, deaths;
  u8 spawnId, buttons;
  sockaddr_in addr; u32 lastHeard, lastSeq, viewTick, ack;
  float bStrafe, bTimer, bJump, bDist;
};
static Player P[MAXP];
static float hist[1024][MAXP][3];
static u32 gTick = 0;
static int my = 0;
static u32 rngS = 0x9E3779B9u;
static float frand() { rngS ^= rngS << 13; rngS ^= rngS >> 17; rngS ^= rngS << 5; return (rngS & 0xFFFFFF) / 16777216.f; }
static float wrapA(float a) { while (a > 3.14159265f) a -= 6.2831853f; while (a < -3.14159265f) a += 6.2831853f; return a; }

static void aimDir(float yaw, float pitch, float f[3]) {
  float cp = cosf(pitch);
  f[0] = cp * sinf(yaw); f[1] = sinf(pitch); f[2] = cp * cosf(yaw);
}

static void movePlayer(Player& pl, u8 b, float yaw) {
  float fx = sinf(yaw), fz = cosf(yaw), rx = -fz, rz = fx;
  float wx = 0, wz = 0;
  if (b & B_FWD) { wx += fx; wz += fz; }
  if (b & B_BACK) { wx -= fx; wz -= fz; }
  if (b & B_RIGHT) { wx += rx; wz += rz; }
  if (b & B_LEFT) { wx -= rx; wz -= rz; }
  float wl = sqrtf(wx * wx + wz * wz);
  if (wl > 0) { wx /= wl; wz /= wl; }
  if (pl.onGround) {
    if (b & B_JUMP) { pl.v[1] = JUMPV; pl.onGround = false; }   // no friction on the jump tick: bunny hops keep speed
    else {
      float sp = sqrtf(pl.v[0] * pl.v[0] + pl.v[2] * pl.v[2]);
      if (sp > 0) {
        float ns = sp - tmax(sp, STOPSPD) * FRICT * DT;
        if (ns < 0) ns = 0;
        pl.v[0] *= ns / sp; pl.v[2] *= ns / sp;
      }
    }
  }
  if (wl > 0) {
    float cur = pl.v[0] * wx + pl.v[2] * wz, add = MAXSPD - cur;
    if (add > 0) {
      float as = (pl.onGround ? GACC : AACC) * DT * MAXSPD;
      if (as > add) as = add;
      pl.v[0] += as * wx; pl.v[2] += as * wz;
    }
  }
  if (!pl.onGround) pl.v[1] -= GRAV * DT;
  for (int i = 0; i < 3; i++) pl.p[i] += pl.v[i] * DT;
  if (pl.p[1] <= 0) { pl.p[1] = 0; if (pl.v[1] < 0) pl.v[1] = 0; pl.onGround = true; }
  else pl.onGround = false;
  for (int i = 0; i < 3; i += 2) {
    if (pl.p[i] > WORLD) { pl.p[i] = WORLD; pl.v[i] = 0; }
    if (pl.p[i] < -WORLD) { pl.p[i] = -WORLD; pl.v[i] = 0; }
  }
}

static float hitCyl(const float o[3], const float d[3], const float c[3]) {
  float ox = o[0] - c[0], oz = o[2] - c[2];
  float a = d[0] * d[0] + d[2] * d[2], b = ox * d[0] + oz * d[2], cc = ox * ox + oz * oz - PR * PR;
  float h = b * b - a * cc;
  if (h < 0) return -1;
  if (a > 1e-9f) {
    float t = (-b - sqrtf(h)) / a;
    float y = o[1] + d[1] * t - c[1];
    if (t > 0 && y >= 0 && y <= PH) return t;
  }
  if (fabsf(d[1]) > 1e-9f) {
    float t = (c[1] + PH - o[1]) / d[1];
    float px = ox + d[0] * t, pz = oz + d[2] * t;
    if (t > 0 && px * px + pz * pz <= PR * PR) return t;
  }
  return -1;
}

// Nearest thing a beam from o along d touches within LG range. who: player slot, -2 ground, -1 nothing.
static float traceBeam(const float o[3], const float d[3], int skip, float pos[MAXP][3], const bool live[MAXP], int* who) {
  float best = LG_RANGE; *who = -1;
  if (d[1] < -1e-6f) { float t = -o[1] / d[1]; if (t < best) { best = t; *who = -2; } }
  for (int s = 0; s < MAXP; s++) {
    if (s == skip || !live[s]) continue;
    float t = hitCyl(o, d, pos[s]);
    if (t > 0 && t < best) { best = t; *who = s; }
  }
  return best;
}

// ---------------------------------------------------------------------------------------------------------------
// Input and window state
static HWND hwnd;
static bool running = true, captured = false, minimized = false, fullscreen = true;
static bool keys[256], lmb = false;
static float gYaw = 0, gPitch = 0, sens = 2.0f;
static RECT winRect = {100, 100, 1380, 820};
static char cfgConnect[128] = "";
static u16 port = DEFAULT_PORT;
static double sensShownUntil = 0;

static void saveCfg() {
  FILE* f = fopen("lgv.cfg", "w");
  if (!f) return;
  fprintf(f, "sens %.2f\n", sens);
  fprintf(f, "port %u\n", port);
  if (cfgConnect[0]) fprintf(f, "connect %s\n", cfgConnect);
  else fprintf(f, "// connect 192.168.1.10\n");
  fclose(f);
}
static void loadCfg() {
  FILE* f = fopen("lgv.cfg", "r");
  if (!f) { saveCfg(); return; }
  char line[256];
  while (fgets(line, sizeof line, f)) {
    char k[32], v[128];
    if (sscanf(line, "%31s %127s", k, v) != 2) continue;
    if (!strcmp(k, "sens")) sens = (float)atof(v);
    else if (!strcmp(k, "port")) port = (u16)atoi(v);
    else if (!strcmp(k, "connect")) strncpy(cfgConnect, v, sizeof cfgConnect - 1);
  }
  fclose(f);
  if (sens <= 0) sens = 2.0f;
  if (!port) port = DEFAULT_PORT;
}

static u8 sampleButtons() {
  if (!captured) return 0;
  u8 b = 0;
  if (keys['W']) b |= B_FWD;
  if (keys['S']) b |= B_BACK;
  if (keys['A']) b |= B_LEFT;
  if (keys['D']) b |= B_RIGHT;
  if (keys[VK_SPACE]) b |= B_JUMP;
  if (lmb) b |= B_FIRE;
  return b;
}

static LARGE_INTEGER qpf;
static double nowMs() { LARGE_INTEGER c; QueryPerformanceCounter(&c); return (double)c.QuadPart * 1000.0 / (double)qpf.QuadPart; }

// ---------------------------------------------------------------------------------------------------------------
// Audio: a tiny waveOut synth on its own thread. LG buzz while you fire, a ticking hit tone while you connect,
// a rising blip for a kill and a falling one when you die.
static std::atomic<int> aFire{0}, aHit{0}, aKill{0}, aDeath{0};
static DWORD WINAPI audioThread(void*) {
  SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
  const int SR = 44100, NB = 4, NS = 192;
  WAVEFORMATEX wf = {WAVE_FORMAT_PCM, 1, (DWORD)SR, (DWORD)SR * 2, 2, 16, 0};
  HANDLE ev = CreateEventA(0, FALSE, FALSE, 0);
  HWAVEOUT wo;
  if (waveOutOpen(&wo, WAVE_MAPPER, &wf, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) return 0;
  static short buf[NB][NS];
  WAVEHDR h[NB] = {};
  float fireEnv = 0, hitEnv = 0, ph1 = 0, ph2 = 0, ph3 = 0, killT = 9, deathT = 9, kph = 0;
  int lastKill = 0, lastDeath = 0;
  u32 nz = 1;
  auto fill = [&](short* o) {
    int k = aKill.load(), d = aDeath.load();
    if (k != lastKill) { lastKill = k; killT = 0; }
    if (d != lastDeath) { lastDeath = d; deathT = 0; }
    float fT = aFire.load() ? 1.f : 0.f, hT = aHit.load() ? 1.f : 0.f;
    for (int i = 0; i < NS; i++) {
      fireEnv += (fT - fireEnv) * (fT > fireEnv ? 0.02f : 0.0015f);
      hitEnv += (hT - hitEnv) * 0.01f;
      ph1 += 57.f / SR; if (ph1 > 1) ph1 -= 1;
      ph2 += 113.5f / SR; if (ph2 > 1) ph2 -= 1;
      ph3 += 1250.f / SR; if (ph3 > 1) ph3 -= 1;
      nz = nz * 1664525u + 1013904223u;
      float noise = ((nz >> 9) & 0xFFFF) / 32768.f - 1.f;
      float s = ((ph1 * 2 - 1) * 0.5f + (ph2 * 2 - 1) * 0.3f + noise * 0.25f) * fireEnv * 0.16f;
      static float gate = 0; gate += 1.f / SR; if (gate > 0.065f) gate -= 0.065f;
      s += (ph3 < 0.5f ? 1.f : -1.f) * (gate < 0.018f ? 1.f : 0.f) * hitEnv * 0.05f;
      if (killT < 0.3f) { kph += (700.f + killT * 3000.f) / SR; s += sinf(kph * 6.2831853f) * 0.22f * (1 - killT / 0.3f); killT += 1.f / SR; }
      if (deathT < 0.5f) { kph += (420.f - deathT * 600.f) / SR; s += ((kph - floorf(kph)) * 2 - 1) * 0.18f * (1 - deathT / 0.5f); deathT += 1.f / SR; }
      if (s > 1) s = 1; if (s < -1) s = -1;
      o[i] = (short)(s * 30000);
    }
  };
  for (int i = 0; i < NB; i++) {
    h[i].lpData = (LPSTR)buf[i]; h[i].dwBufferLength = NS * 2;
    waveOutPrepareHeader(wo, &h[i], sizeof(WAVEHDR));
    fill(buf[i]);
    waveOutWrite(wo, &h[i], sizeof(WAVEHDR));
  }
  while (running) {
    WaitForSingleObject(ev, 10);
    for (int i = 0; i < NB; i++)
      if (h[i].dwFlags & WHDR_DONE) { fill(buf[i]); waveOutWrite(wo, &h[i], sizeof(WAVEHDR)); }
  }
  waveOutReset(wo);
  return 0;
}

// ---------------------------------------------------------------------------------------------------------------
// Game: server side (host / offline) and client side
enum Mode { M_HOST, M_JOIN, M_CLIENT };
static Mode mode = M_HOST;
static SOCKET sock = INVALID_SOCKET;
static sockaddr_in srvAddr;
static double joinStart = 0, joinHello = 0, lastSnapMs = 0;
static u32 lastSnapTick = 0, clientSeq = 0;
static int seenSpawn = -1;
static double sendTimes[1024];
static float pingMs = 0;
static char statusLine[160] = "";

static const u32 MAGIC = 0x3156474C;  // "LGV1"
enum { PK_HELLO = 1, PK_WELCOME, PK_FULL, PK_INPUT, PK_SNAP };
#pragma pack(push, 1)
struct PkHello { u8 type; u32 magic; };
struct PkWelcome { u8 type, slot; };
struct PkInput { u8 type, spawnId, buttons, pad; u32 seq, viewTick; float p[3], v[3], yaw, pitch; };
struct SnapEnt { u8 flags, spawnId; u16 hp; int16_t score; u16 respawn; float p[3]; float yaw, pitch; };
struct PkSnap { u8 type, you; u16 pad; u32 tick, ack; SnapEnt e[MAXP]; };
#pragma pack(pop)

static void clearPlayers() { memset(P, 0, sizeof P); memset(hist, 0, sizeof hist); }

static void spawn(int s) {
  Player& pl = P[s];
  float bx = 0, bz = 0, bestD = -1;
  for (int k = 0; k < 12; k++) {
    float x = (frand() * 2 - 1) * 30, z = (frand() * 2 - 1) * 30, md = 1e9f;
    for (int o = 0; o < MAXP; o++)
      if (o != s && P[o].active && P[o].alive) { float dx = P[o].p[0] - x, dz = P[o].p[2] - z; md = tmin(md, dx * dx + dz * dz); }
    if (md > bestD) { bestD = md; bx = x; bz = z; }
  }
  pl.p[0] = bx; pl.p[1] = 0; pl.p[2] = bz;
  pl.v[0] = pl.v[1] = pl.v[2] = 0;
  pl.yaw = atan2f(-bx, -bz); pl.pitch = 0;
  pl.hp = HPMAX; pl.alive = true; pl.onGround = true; pl.respawn = 0; pl.spawnId++;
  pl.firing = pl.hitting = pl.hurt = false;
  if (s == my && mode != M_CLIENT) { gYaw = pl.yaw; gPitch = 0; }
}

static void resetLocalGame() {
  clearPlayers();
  my = 0;
  P[0].active = true;
  spawn(0);
}

static void botThink(Player& b) {
  int tgt = -1; float bd = 1e9f;
  for (int s = 0; s < MAXP; s++) {
    if (s == BOT_SLOT || !P[s].active || !P[s].alive) continue;
    float dx = P[s].p[0] - b.p[0], dz = P[s].p[2] - b.p[2], d = dx * dx + dz * dz;
    if (d < bd) { bd = d; tgt = s; }
  }
  u8 btn = 0;
  float tsec = gTick * 0.001f;
  b.bTimer -= DT;
  if (b.bTimer <= 0) { b.bStrafe = frand() < 0.5f ? -1.f : 1.f; b.bTimer = 0.2f + frand() * 0.9f; b.bDist = 9 + frand() * 10; }
  if (tgt >= 0) {
    Player& t = P[tgt];
    float tx = t.p[0] + t.v[0] * 0.04f - b.p[0], ty = t.p[1] + 0.9f - (b.p[1] + EYE), tz = t.p[2] + t.v[2] * 0.04f - b.p[2];
    float hd = sqrtf(tx * tx + tz * tz);
    float wantY = atan2f(tx, tz) + 0.045f * sinf(tsec * 1.7f) + 0.03f * sinf(tsec * 4.3f + 1.f);
    float wantP = atan2f(ty, hd) + 0.03f * sinf(tsec * 2.1f + 2.f);
    float k = 9.f * DT;
    b.yaw = wrapA(b.yaw + wrapA(wantY - b.yaw) * k);
    b.pitch += (wantP - b.pitch) * k;
    if (hd > b.bDist + 3) btn |= B_FWD;
    else if (hd < b.bDist - 3) btn |= B_BACK;
    btn |= b.bStrafe > 0 ? B_RIGHT : B_LEFT;
    if (hd < LG_RANGE * 0.97f && fabsf(wrapA(atan2f(tx, tz) - b.yaw)) < 0.25f) btn |= B_FIRE;
  } else {
    btn |= B_FWD | (b.bStrafe > 0 ? B_RIGHT : B_LEFT);
    b.yaw = wrapA(b.yaw + 0.3f * DT);
  }
  b.bJump -= DT;
  if (b.bJump <= 0) { btn |= B_JUMP; b.bJump = 0.4f + frand() * 2.5f; }
  b.buttons = btn;
}

static void sendTo(const void* d, int n, const sockaddr_in& a) {
  if (sock != INVALID_SOCKET) sendto(sock, (const char*)d, n, 0, (const sockaddr*)&a, sizeof a);
}

static void serverTick() {
  gTick++;
  // Who's here: the bot only plays when you're alone.
  int humans = 0;
  for (int s = 0; s < MAXP; s++)
    if (P[s].active && !P[s].bot) {
      if (P[s].remote && gTick - P[s].lastHeard > 3000) { P[s].active = false; continue; }
      humans++;
    }
  Player& bot = P[BOT_SLOT];
  if (humans <= 1 && !bot.active) {
    memset(&bot, 0, sizeof bot);
    bot.active = bot.bot = true; bot.bTimer = 0;
    spawn(BOT_SLOT);
  } else if (humans >= 2 && bot.active) bot.active = false;

  // Movement
  for (int s = 0; s < MAXP; s++) {
    Player& pl = P[s];
    pl.hitting = pl.hurt = false;
    if (!pl.active) continue;
    if (!pl.alive) {
      pl.firing = false;
      if (--pl.respawn <= 0) spawn(s);
      continue;
    }
    if (s == my) { pl.buttons = sampleButtons(); pl.yaw = gYaw; pl.pitch = gPitch; movePlayer(pl, pl.buttons, pl.yaw); }
    else if (pl.bot) { botThink(pl); movePlayer(pl, pl.buttons, pl.yaw); }
    // remote humans: position came in with their input packet
    pl.firing = (pl.buttons & B_FIRE) != 0;
  }

  // Beams: everyone hits at once, damage and vamp applied after.
  int dmg[MAXP] = {}, heal[MAXP] = {}, attacker[MAXP];
  for (int s = 0; s < MAXP; s++) attacker[s] = -1;
  float cur[MAXP][3]; bool live[MAXP];
  for (int s = 0; s < MAXP; s++) { memcpy(cur[s], P[s].p, 12); live[s] = P[s].active && P[s].alive; }
  for (int s = 0; s < MAXP; s++) {
    Player& pl = P[s];
    if (!live[s] || !pl.firing) continue;
    float (*pos)[3] = cur, past[MAXP][3];
    if (pl.remote) {
      u32 back = gTick - pl.viewTick;
      if (back > 0 && back < 300) {
        for (int o = 0; o < MAXP; o++) memcpy(past[o], hist[pl.viewTick & 1023][o], 12);
        pos = past;
      }
    }
    float o[3] = {pl.p[0], pl.p[1] + EYE, pl.p[2]}, d[3];
    aimDir(pl.yaw, pl.pitch, d);
    int who;
    traceBeam(o, d, s, pos, live, &who);
    if (who >= 0) {
      int left = P[who].hp - dmg[who];
      int dealt = tmin(LG_DMG, tmax(left, 0));
      dmg[who] += LG_DMG;
      heal[s] += dealt * VAMP_PCT / 100;
      pl.hitting = true; P[who].hurt = true; attacker[who] = s;
    }
  }
  for (int s = 0; s < MAXP; s++) {
    Player& pl = P[s];
    if (!live[s]) continue;
    pl.hp = tmin(HPMAX, pl.hp - dmg[s] + heal[s]);
  }
  for (int s = 0; s < MAXP; s++) {
    Player& pl = P[s];
    if (!live[s] || pl.hp > 0) continue;
    pl.alive = false; pl.hp = 0; pl.respawn = RESPAWN_MS; pl.deaths++;
    if (attacker[s] >= 0) P[attacker[s]].score++;
  }
  for (int s = 0; s < MAXP; s++) memcpy(hist[gTick & 1023][s], P[s].p, 12);

  // Snapshot to every client, every tick.
  if (mode == M_HOST && sock != INVALID_SOCKET) {
    PkSnap sn = {};
    sn.type = PK_SNAP; sn.tick = gTick;
    for (int s = 0; s < MAXP; s++) {
      Player& pl = P[s]; SnapEnt& e = sn.e[s];
      e.flags = (pl.active ? 1 : 0) | (pl.alive ? 2 : 0) | (pl.firing ? 4 : 0) | (pl.hitting ? 8 : 0) | (pl.hurt ? 16 : 0) | (pl.bot ? 32 : 0);
      e.spawnId = pl.spawnId; e.hp = (u16)(pl.hp / 100); e.score = (int16_t)pl.score; e.respawn = (u16)tmax(pl.respawn, 0);
      memcpy(e.p, pl.p, 12); e.yaw = pl.yaw; e.pitch = pl.pitch;
    }
    for (int s = 0; s < MAXP; s++)
      if (P[s].active && P[s].remote) { sn.you = (u8)s; sn.ack = P[s].lastSeq; sendTo(&sn, sizeof sn, P[s].addr); }
  }
}

static void clientTick() {
  gTick++;
  Player& me = P[my];
  u8 b = sampleButtons();
  me.yaw = gYaw; me.pitch = gPitch; me.buttons = b;
  if (me.alive) movePlayer(me, b, gYaw);
  me.firing = me.alive && (b & B_FIRE);
  PkInput in = {};
  in.type = PK_INPUT; in.spawnId = me.spawnId; in.buttons = b; in.seq = ++clientSeq; in.viewTick = lastSnapTick;
  memcpy(in.p, me.p, 12); memcpy(in.v, me.v, 12); in.yaw = gYaw; in.pitch = gPitch;
  sendTimes[clientSeq & 1023] = nowMs();
  sendTo(&in, sizeof in, srvAddr);
}

static bool openSocket(u16 bindPort) {
  sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
  if (sock == INVALID_SOCKET) return false;
  u_long nb = 1; ioctlsocket(sock, FIONBIO, &nb);
  int sz = 1 << 20;
  setsockopt(sock, SOL_SOCKET, SO_RCVBUF, (const char*)&sz, sizeof sz);
  setsockopt(sock, SOL_SOCKET, SO_SNDBUF, (const char*)&sz, sizeof sz);
  BOOL excl = TRUE;
  if (bindPort) setsockopt(sock, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, (const char*)&excl, sizeof excl);
  // Windows reports ICMP "port unreachable" as recv errors on UDP; turn that off.
  DWORD off = 0, ret = 0;
  WSAIoctl(sock, _WSAIOW(IOC_VENDOR, 12), &off, sizeof off, 0, 0, &ret, 0, 0);
  sockaddr_in a = {}; a.sin_family = AF_INET; a.sin_port = htons(bindPort); a.sin_addr.s_addr = INADDR_ANY;
  if (bind(sock, (sockaddr*)&a, sizeof a) != 0) { closesocket(sock); sock = INVALID_SOCKET; return false; }
  return true;
}

static void becomeHost() {
  if (sock != INVALID_SOCKET) { closesocket(sock); sock = INVALID_SOCKET; }
  mode = M_HOST;
  if (openSocket(port)) snprintf(statusLine, sizeof statusLine, "HOSTING ON UDP %u", port);
  else snprintf(statusLine, sizeof statusLine, "OFFLINE (PORT %u BUSY)", port);
  resetLocalGame();
}

static bool startJoin(const char* host) {
  addrinfo hints = {}, *res = 0;
  hints.ai_family = AF_INET; hints.ai_socktype = SOCK_DGRAM;
  char ps[8]; snprintf(ps, sizeof ps, "%u", port);
  char hn[128]; strncpy(hn, host, sizeof hn - 1); hn[127] = 0;
  char* colon = strchr(hn, ':');
  if (colon) { *colon = 0; snprintf(ps, sizeof ps, "%s", colon + 1); }
  if (getaddrinfo(hn, ps, &hints, &res) != 0 || !res) return false;
  memcpy(&srvAddr, res->ai_addr, sizeof srvAddr);
  freeaddrinfo(res);
  if (!openSocket(0)) return false;
  mode = M_JOIN; joinStart = joinHello = -1e9;
  joinStart = nowMs();
  snprintf(statusLine, sizeof statusLine, "JOINING %s ...", host);
  resetLocalGame();   // play the bot while we wait
  return true;
}

static void netPoll(double now) {
  if (sock == INVALID_SOCKET) return;
  if (mode == M_JOIN) {
    if (now - joinHello > 100) { PkHello h = {PK_HELLO, MAGIC}; sendTo(&h, sizeof h, srvAddr); joinHello = now; }
    if (now - joinStart > 2500) { becomeHost(); return; }
  }
  if (mode == M_CLIENT && now - lastSnapMs > 3000) { becomeHost(); snprintf(statusLine, sizeof statusLine, "LOST THE SERVER - HOSTING ON UDP %u", port); return; }
  char buf[1500];
  for (;;) {
    sockaddr_in from; int fl = sizeof from;
    int n = recvfrom(sock, buf, sizeof buf, 0, (sockaddr*)&from, &fl);
    if (n <= 0) break;
    u8 type = (u8)buf[0];
    if (mode == M_HOST) {
      int slot = -1;
      for (int s = 0; s < MAXP; s++)
        if (P[s].active && P[s].remote && P[s].addr.sin_addr.s_addr == from.sin_addr.s_addr && P[s].addr.sin_port == from.sin_port) { slot = s; break; }
      if (type == PK_HELLO && n >= (int)sizeof(PkHello)) {
        PkHello h; memcpy(&h, buf, sizeof h);
        if (h.magic != MAGIC) continue;
        if (slot < 0)
          for (int s = 1; s < BOT_SLOT; s++)
            if (!P[s].active) {
              slot = s; memset(&P[s], 0, sizeof(Player));
              P[s].active = P[s].remote = true; P[s].addr = from; P[s].respawn = 1; P[s].lastHeard = gTick;
              break;
            }
        if (slot < 0) { u8 full = PK_FULL; sendTo(&full, 1, from); continue; }
        P[slot].lastHeard = gTick;
        PkWelcome w = {PK_WELCOME, (u8)slot}; sendTo(&w, sizeof w, from);
      } else if (type == PK_INPUT && slot >= 0 && n >= (int)sizeof(PkInput)) {
        PkInput in; memcpy(&in, buf, sizeof in);
        Player& pl = P[slot];
        if (in.seq <= pl.lastSeq) continue;
        pl.lastSeq = in.seq; pl.lastHeard = gTick;
        pl.buttons = in.buttons; pl.yaw = in.yaw; pl.pitch = in.pitch; pl.viewTick = in.viewTick;
        if (pl.alive && in.spawnId == pl.spawnId) {
          for (int i = 0; i < 3; i++) {
            float x = in.p[i];
            if (!(x == x)) x = 0;
            pl.p[i] = i == 1 ? tmax(0.f, tmin(x, 50.f)) : tmax(-WORLD, tmin(x, WORLD));
            pl.v[i] = in.v[i];
          }
        }
      }
    } else {
      if (from.sin_addr.s_addr != srvAddr.sin_addr.s_addr || from.sin_port != srvAddr.sin_port) continue;
      if (mode == M_JOIN && type == PK_WELCOME && n >= (int)sizeof(PkWelcome)) {
        PkWelcome w; memcpy(&w, buf, sizeof w);
        clearPlayers();
        my = w.slot; mode = M_CLIENT; seenSpawn = -1; lastSnapTick = 0; clientSeq = 0; gTick = 0;
        lastSnapMs = now;
        char ip[64]; inet_ntop(AF_INET, &srvAddr.sin_addr, ip, sizeof ip);
        snprintf(statusLine, sizeof statusLine, "ONLINE @ %s:%u", ip, ntohs(srvAddr.sin_port));
      } else if (mode == M_JOIN && type == PK_FULL) {
        becomeHost(); snprintf(statusLine, sizeof statusLine, "SERVER FULL - HOSTING ON UDP %u", port); return;
      } else if (mode == M_CLIENT && type == PK_SNAP && n >= (int)sizeof(PkSnap)) {
        PkSnap sn; memcpy(&sn, buf, sizeof sn);
        lastSnapMs = now;
        if (sn.tick <= lastSnapTick) continue;
        lastSnapTick = sn.tick;
        if (sn.ack && sn.ack <= clientSeq && clientSeq - sn.ack < 1000) {
          float r = (float)(now - sendTimes[sn.ack & 1023]);
          pingMs = pingMs <= 0 ? r : pingMs + (r - pingMs) * 0.02f;
        }
        for (int s = 0; s < MAXP; s++) {
          SnapEnt& e = sn.e[s]; Player& pl = P[s];
          pl.active = e.flags & 1; pl.alive = (e.flags & 2) != 0; pl.hitting = (e.flags & 8) != 0;
          pl.hurt = (e.flags & 16) != 0; pl.bot = (e.flags & 32) != 0;
          pl.hp = e.hp * 100; pl.score = e.score; pl.respawn = e.respawn;
          if (s == my) {
            if ((int)e.spawnId != seenSpawn) {
              seenSpawn = e.spawnId; pl.spawnId = e.spawnId;
              memcpy(pl.p, e.p, 12); pl.v[0] = pl.v[1] = pl.v[2] = 0; pl.onGround = true;
              gYaw = e.yaw; gPitch = 0;
            }
          } else {
            pl.firing = (e.flags & 4) != 0; pl.spawnId = e.spawnId;
            memcpy(pl.p, e.p, 12); pl.yaw = e.yaw; pl.pitch = e.pitch;
          }
        }
      }
    }
  }
}

// ---------------------------------------------------------------------------------------------------------------
// Vulkan
#define VK_INST(X) \
  X(vkDestroyInstance) X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceQueueFamilyProperties) \
  X(vkGetPhysicalDeviceSurfaceSupportKHR) X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) \
  X(vkGetPhysicalDeviceSurfaceFormatsKHR) X(vkGetPhysicalDeviceSurfacePresentModesKHR) \
  X(vkGetPhysicalDeviceMemoryProperties) X(vkGetPhysicalDeviceProperties) X(vkCreateWin32SurfaceKHR) \
  X(vkCreateDevice) X(vkGetDeviceProcAddr)
#define VK_DEV(X) \
  X(vkGetDeviceQueue) X(vkCreateSwapchainKHR) X(vkDestroySwapchainKHR) X(vkGetSwapchainImagesKHR) \
  X(vkCreateImageView) X(vkDestroyImageView) X(vkCreateRenderPass) X(vkCreateFramebuffer) X(vkDestroyFramebuffer) \
  X(vkCreateShaderModule) X(vkDestroyShaderModule) X(vkCreatePipelineLayout) X(vkCreateGraphicsPipelines) \
  X(vkCreateCommandPool) X(vkAllocateCommandBuffers) X(vkCreateSemaphore) X(vkDestroySemaphore) X(vkCreateFence) \
  X(vkWaitForFences) X(vkResetFences) X(vkAcquireNextImageKHR) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) \
  X(vkCmdBeginRenderPass) X(vkCmdEndRenderPass) X(vkCmdBindPipeline) X(vkCmdBindVertexBuffers) X(vkCmdSetViewport) \
  X(vkCmdSetScissor) X(vkCmdPushConstants) X(vkCmdDraw) X(vkCmdDrawIndirect) X(vkQueueSubmit) X(vkQueuePresentKHR) \
  X(vkDeviceWaitIdle) X(vkCreateBuffer) X(vkGetBufferMemoryRequirements) X(vkAllocateMemory) X(vkBindBufferMemory) \
  X(vkMapMemory) X(vkCreateDescriptorSetLayout) X(vkCreateDescriptorPool) X(vkAllocateDescriptorSets) \
  X(vkUpdateDescriptorSets) X(vkCmdBindDescriptorSets)

static PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr;
static PFN_vkCreateInstance vkCreateInstance;
#define VKDECL(f) static PFN_##f f;
VK_INST(VKDECL)
VK_DEV(VKDECL)

static void fatal(const char* m) { MessageBoxA(0, m, "lgv", MB_ICONERROR); ExitProcess(1); }
#define VKC(x) do { if ((x) != VK_SUCCESS) fatal("Vulkan call failed: " #x); } while (0)

struct UBO { float cam[4], rt[4], up[4], fw[4], cyl[8][4], ba[8][4], bb[8][4], info[4]; };
struct HV { float x, y; u32 c; };
static const VkDeviceSize UBO_OFF = 0, IND_OFF = 512, VB_OFF = 1024;
static const int MAXHV = 120000;
static const int MAXIMG = 8;

struct Renderer {
  VkInstance inst; VkSurfaceKHR surf; VkPhysicalDevice pd; VkDevice dev; VkQueue q; u32 qf;
  VkPhysicalDeviceMemoryProperties mp; VkFormat fmt; VkPresentModeKHR pm;
  VkRenderPass rp; VkPipelineLayout plScene, plHud; VkPipeline pScene, pHud; VkDescriptorSetLayout dsl;
  VkCommandPool pool;
  VkSwapchainKHR sc = 0; VkExtent2D ext = {0, 0};
  u32 nimg = 0; VkImage imgs[MAXIMG]; VkImageView views[MAXIMG]; VkFramebuffer fbs[MAXIMG]; VkSemaphore done[MAXIMG];
  struct Frame { VkCommandBuffer cb[MAXIMG]; VkFence fence; VkSemaphore acq; VkBuffer buf; VkDeviceMemory mem; u8* map; VkDescriptorSet ds; u32 hudVer; } fr[2];
  int fi = 0; bool dirty = true;
};
static Renderer R;

static u32 memType(u32 bits, VkMemoryPropertyFlags want) {
  for (u32 i = 0; i < R.mp.memoryTypeCount; i++)
    if ((bits & (1u << i)) && (R.mp.memoryTypes[i].propertyFlags & want) == want) return i;
  fatal("no suitable Vulkan memory type");
  return 0;
}

static VkShaderModule shaderModule(const u32* code, size_t bytes) {
  VkShaderModuleCreateInfo ci = {VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
  ci.codeSize = bytes; ci.pCode = code;
  VkShaderModule m; VKC(vkCreateShaderModule(R.dev, &ci, 0, &m));
  return m;
}

static void recordAll() {
  for (int s = 0; s < 2; s++)
    for (u32 i = 0; i < R.nimg; i++) {
      VkCommandBuffer cb = R.fr[s].cb[i];
      VkCommandBufferBeginInfo bi = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
      VKC(vkBeginCommandBuffer(cb, &bi));
      VkRenderPassBeginInfo rbi = {VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
      rbi.renderPass = R.rp; rbi.framebuffer = R.fbs[i]; rbi.renderArea = {{0, 0}, R.ext};
      vkCmdBeginRenderPass(cb, &rbi, VK_SUBPASS_CONTENTS_INLINE);
      VkViewport v = {0, 0, (float)R.ext.width, (float)R.ext.height, 0, 1};
      VkRect2D sc = {{0, 0}, R.ext};
      vkCmdSetViewport(cb, 0, 1, &v);
      vkCmdSetScissor(cb, 0, 1, &sc);
      vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.pScene);
      vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.plScene, 0, 1, &R.fr[s].ds, 0, 0);
      vkCmdDraw(cb, 3, 1, 0, 0);
      vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.pHud);
      float pc[2] = {(float)R.ext.width, (float)R.ext.height};
      vkCmdPushConstants(cb, R.plHud, VK_SHADER_STAGE_VERTEX_BIT, 0, 8, pc);
      VkDeviceSize off = VB_OFF;
      vkCmdBindVertexBuffers(cb, 0, 1, &R.fr[s].buf, &off);
      vkCmdDrawIndirect(cb, R.fr[s].buf, IND_OFF, 1, 16);
      vkCmdEndRenderPass(cb);
      VKC(vkEndCommandBuffer(cb));
    }
}

static bool createSwapchain() {
  vkDeviceWaitIdle(R.dev);
  VkSurfaceCapabilitiesKHR caps;
  VKC(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(R.pd, R.surf, &caps));
  VkExtent2D e = caps.currentExtent;
  if (e.width == 0xFFFFFFFF) { RECT rc; GetClientRect(hwnd, &rc); e.width = rc.right; e.height = rc.bottom; }
  if (e.width == 0 || e.height == 0) return false;
  u32 n = tmax(caps.minImageCount + 1, 3u);
  if (caps.maxImageCount && n > caps.maxImageCount) n = caps.maxImageCount;
  if (n > MAXIMG) n = MAXIMG;
  VkCompositeAlphaFlagBitsKHR ca = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
  if (!(caps.supportedCompositeAlpha & ca))
    for (u32 b = 1; b; b <<= 1) if (caps.supportedCompositeAlpha & b) { ca = (VkCompositeAlphaFlagBitsKHR)b; break; }
  VkSwapchainCreateInfoKHR ci = {VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
  ci.surface = R.surf; ci.minImageCount = n; ci.imageFormat = R.fmt; ci.imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
  ci.imageExtent = e; ci.imageArrayLayers = 1; ci.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
  ci.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE; ci.preTransform = caps.currentTransform; ci.compositeAlpha = ca;
  ci.presentMode = R.pm; ci.clipped = VK_TRUE; ci.oldSwapchain = R.sc;
  VkSwapchainKHR ns;
  VKC(vkCreateSwapchainKHR(R.dev, &ci, 0, &ns));
  for (u32 i = 0; i < R.nimg; i++) { vkDestroyFramebuffer(R.dev, R.fbs[i], 0); vkDestroyImageView(R.dev, R.views[i], 0); vkDestroySemaphore(R.dev, R.done[i], 0); }
  if (R.sc) vkDestroySwapchainKHR(R.dev, R.sc, 0);
  R.sc = ns; R.ext = e;
  u32 cnt = 0;
  vkGetSwapchainImagesKHR(R.dev, R.sc, &cnt, 0);
  if (cnt > MAXIMG) fatal("too many swapchain images");
  vkGetSwapchainImagesKHR(R.dev, R.sc, &cnt, R.imgs);
  R.nimg = cnt;
  for (u32 i = 0; i < cnt; i++) {
    VkImageViewCreateInfo vi = {VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    vi.image = R.imgs[i]; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = R.fmt;
    vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    VKC(vkCreateImageView(R.dev, &vi, 0, &R.views[i]));
    VkFramebufferCreateInfo fc = {VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
    fc.renderPass = R.rp; fc.attachmentCount = 1; fc.pAttachments = &R.views[i]; fc.width = e.width; fc.height = e.height; fc.layers = 1;
    VKC(vkCreateFramebuffer(R.dev, &fc, 0, &R.fbs[i]));
    VkSemaphoreCreateInfo si = {VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
    VKC(vkCreateSemaphore(R.dev, &si, 0, &R.done[i]));
  }
  recordAll();
  R.fr[0].hudVer = R.fr[1].hudVer = 0xFFFFFFFF;
  R.dirty = false;
  return true;
}

static VkPipeline makePipeline(const u32* vs, size_t vsz, const u32* fs, size_t fsz, VkPipelineLayout layout, bool hud) {
  VkShaderModule vm = shaderModule(vs, vsz), fm = shaderModule(fs, fsz);
  VkPipelineShaderStageCreateInfo st[2] = {{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO}, {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO}};
  st[0].stage = VK_SHADER_STAGE_VERTEX_BIT; st[0].module = vm; st[0].pName = "main";
  st[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT; st[1].module = fm; st[1].pName = "main";
  VkVertexInputBindingDescription vb = {0, sizeof(HV), VK_VERTEX_INPUT_RATE_VERTEX};
  VkVertexInputAttributeDescription va[2] = {{0, 0, VK_FORMAT_R32G32_SFLOAT, 0}, {1, 0, VK_FORMAT_R8G8B8A8_UNORM, 8}};
  VkPipelineVertexInputStateCreateInfo vii = {VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
  if (hud) { vii.vertexBindingDescriptionCount = 1; vii.pVertexBindingDescriptions = &vb; vii.vertexAttributeDescriptionCount = 2; vii.pVertexAttributeDescriptions = va; }
  VkPipelineInputAssemblyStateCreateInfo ia = {VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
  ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
  VkPipelineViewportStateCreateInfo vp = {VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
  vp.viewportCount = 1; vp.scissorCount = 1;
  VkPipelineRasterizationStateCreateInfo rs = {VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
  rs.polygonMode = VK_POLYGON_MODE_FILL; rs.cullMode = VK_CULL_MODE_NONE; rs.lineWidth = 1;
  VkPipelineMultisampleStateCreateInfo msi = {VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
  msi.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
  VkPipelineColorBlendAttachmentState ba = {};
  ba.colorWriteMask = 0xF;
  VkPipelineColorBlendStateCreateInfo cb = {VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
  cb.attachmentCount = 1; cb.pAttachments = &ba;
  VkDynamicState dyn[2] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
  VkPipelineDynamicStateCreateInfo ds = {VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
  ds.dynamicStateCount = 2; ds.pDynamicStates = dyn;
  VkGraphicsPipelineCreateInfo gp = {VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
  gp.stageCount = 2; gp.pStages = st; gp.pVertexInputState = &vii; gp.pInputAssemblyState = &ia; gp.pViewportState = &vp;
  gp.pRasterizationState = &rs; gp.pMultisampleState = &msi; gp.pColorBlendState = &cb; gp.pDynamicState = &ds;
  gp.layout = layout; gp.renderPass = R.rp;
  VkPipeline p; VKC(vkCreateGraphicsPipelines(R.dev, 0, 1, &gp, 0, &p));
  vkDestroyShaderModule(R.dev, vm, 0); vkDestroyShaderModule(R.dev, fm, 0);
  return p;
}

static void rendererInit(HINSTANCE hi) {
  HMODULE lib = LoadLibraryA("vulkan-1.dll");
  if (!lib) fatal("vulkan-1.dll not found. Install or update your graphics driver.");
  vkGetInstanceProcAddr = (PFN_vkGetInstanceProcAddr)(void*)GetProcAddress(lib, "vkGetInstanceProcAddr");
  vkCreateInstance = (PFN_vkCreateInstance)vkGetInstanceProcAddr(0, "vkCreateInstance");
  const char* iext[] = {"VK_KHR_surface", "VK_KHR_win32_surface"};
  VkApplicationInfo app = {VK_STRUCTURE_TYPE_APPLICATION_INFO};
  app.pApplicationName = "lgv"; app.apiVersion = VK_API_VERSION_1_0;
  VkInstanceCreateInfo ici = {VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
  ici.pApplicationInfo = &app; ici.enabledExtensionCount = 2; ici.ppEnabledExtensionNames = iext;
  if (vkCreateInstance(&ici, 0, &R.inst) != VK_SUCCESS) fatal("Could not create a Vulkan instance.");
#define VKLOADI(f) f = (PFN_##f)vkGetInstanceProcAddr(R.inst, #f); if (!f) fatal("missing Vulkan function " #f);
  VK_INST(VKLOADI)

  VkWin32SurfaceCreateInfoKHR sci = {VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR};
  sci.hinstance = hi; sci.hwnd = hwnd;
  VKC(vkCreateWin32SurfaceKHR(R.inst, &sci, 0, &R.surf));

  u32 n = 0; vkEnumeratePhysicalDevices(R.inst, &n, 0);
  std::vector<VkPhysicalDevice> pds(n); vkEnumeratePhysicalDevices(R.inst, &n, pds.data());
  int bestScore = -1;
  for (auto pd : pds) {
    VkPhysicalDeviceProperties pp; vkGetPhysicalDeviceProperties(pd, &pp);
    u32 qn = 0; vkGetPhysicalDeviceQueueFamilyProperties(pd, &qn, 0);
    std::vector<VkQueueFamilyProperties> qp(qn); vkGetPhysicalDeviceQueueFamilyProperties(pd, &qn, qp.data());
    for (u32 i = 0; i < qn; i++) {
      VkBool32 pres = 0; vkGetPhysicalDeviceSurfaceSupportKHR(pd, i, R.surf, &pres);
      if ((qp[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) && pres) {
        int s = pp.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 2 : 1;
        if (s > bestScore) { bestScore = s; R.pd = pd; R.qf = i; }
        break;
      }
    }
  }
  if (bestScore < 0) fatal("No Vulkan GPU that can draw to a window was found.");
  vkGetPhysicalDeviceMemoryProperties(R.pd, &R.mp);

  float prio = 1;
  VkDeviceQueueCreateInfo qci = {VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
  qci.queueFamilyIndex = R.qf; qci.queueCount = 1; qci.pQueuePriorities = &prio;
  const char* dext[] = {"VK_KHR_swapchain"};
  VkDeviceCreateInfo dci = {VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
  dci.queueCreateInfoCount = 1; dci.pQueueCreateInfos = &qci; dci.enabledExtensionCount = 1; dci.ppEnabledExtensionNames = dext;
  VKC(vkCreateDevice(R.pd, &dci, 0, &R.dev));
  // Device functions straight from the driver: skips the loader trampoline on every call.
#define VKLOADD(f) f = (PFN_##f)vkGetDeviceProcAddr(R.dev, #f); if (!f) fatal("missing Vulkan function " #f);
  VK_DEV(VKLOADD)
  vkGetDeviceQueue(R.dev, R.qf, 0, &R.q);

  u32 fn = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(R.pd, R.surf, &fn, 0);
  std::vector<VkSurfaceFormatKHR> fs(fn); vkGetPhysicalDeviceSurfaceFormatsKHR(R.pd, R.surf, &fn, fs.data());
  R.fmt = fs[0].format == VK_FORMAT_UNDEFINED ? VK_FORMAT_B8G8R8A8_UNORM : fs[0].format;
  for (auto& f : fs) if (f.format == VK_FORMAT_B8G8R8A8_UNORM || f.format == VK_FORMAT_R8G8B8A8_UNORM) { R.fmt = f.format; break; }

  // Present mode: no vsync, ever. Immediate (tearing) first, then mailbox.
  u32 pmn = 0; vkGetPhysicalDeviceSurfacePresentModesKHR(R.pd, R.surf, &pmn, 0);
  std::vector<VkPresentModeKHR> pms(pmn); vkGetPhysicalDeviceSurfacePresentModesKHR(R.pd, R.surf, &pmn, pms.data());
  R.pm = VK_PRESENT_MODE_FIFO_KHR;
  for (auto m : pms) if (m == VK_PRESENT_MODE_MAILBOX_KHR) R.pm = m;
  for (auto m : pms) if (m == VK_PRESENT_MODE_IMMEDIATE_KHR) R.pm = m;

  VkAttachmentDescription ad = {};
  ad.format = R.fmt; ad.samples = VK_SAMPLE_COUNT_1_BIT; ad.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;   // every pixel is drawn
  ad.storeOp = VK_ATTACHMENT_STORE_OP_STORE; ad.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
  ad.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE; ad.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
  ad.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
  VkAttachmentReference c0 = {0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
  VkSubpassDescription sp = {};
  sp.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS; sp.colorAttachmentCount = 1; sp.pColorAttachments = &c0;
  VkSubpassDependency dep = {};
  dep.srcSubpass = VK_SUBPASS_EXTERNAL; dep.dstSubpass = 0;
  dep.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT; dep.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
  dep.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
  VkRenderPassCreateInfo rpi = {VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};
  rpi.attachmentCount = 1; rpi.pAttachments = &ad; rpi.subpassCount = 1; rpi.pSubpasses = &sp;
  rpi.dependencyCount = 1; rpi.pDependencies = &dep;
  VKC(vkCreateRenderPass(R.dev, &rpi, 0, &R.rp));

  VkDescriptorSetLayoutBinding lb = {0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0};
  VkDescriptorSetLayoutCreateInfo dli = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
  dli.bindingCount = 1; dli.pBindings = &lb;
  VKC(vkCreateDescriptorSetLayout(R.dev, &dli, 0, &R.dsl));
  VkPipelineLayoutCreateInfo pli = {VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
  pli.setLayoutCount = 1; pli.pSetLayouts = &R.dsl;
  VKC(vkCreatePipelineLayout(R.dev, &pli, 0, &R.plScene));
  VkPushConstantRange pcr = {VK_SHADER_STAGE_VERTEX_BIT, 0, 8};
  VkPipelineLayoutCreateInfo pli2 = {VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
  pli2.pushConstantRangeCount = 1; pli2.pPushConstantRanges = &pcr;
  VKC(vkCreatePipelineLayout(R.dev, &pli2, 0, &R.plHud));
  R.pScene = makePipeline(spv_scene_vert, sizeof spv_scene_vert, spv_scene_frag, sizeof spv_scene_frag, R.plScene, false);
  R.pHud = makePipeline(spv_hud_vert, sizeof spv_hud_vert, spv_hud_frag, sizeof spv_hud_frag, R.plHud, true);

  VkDescriptorPoolSize ps = {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 2};
  VkDescriptorPoolCreateInfo dpi = {VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
  dpi.maxSets = 2; dpi.poolSizeCount = 1; dpi.pPoolSizes = &ps;
  VkDescriptorPool dpool; VKC(vkCreateDescriptorPool(R.dev, &dpi, 0, &dpool));

  VkCommandPoolCreateInfo cpi = {VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
  cpi.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT; cpi.queueFamilyIndex = R.qf;
  VKC(vkCreateCommandPool(R.dev, &cpi, 0, &R.pool));
  for (auto& f : R.fr) {
    VkCommandBufferAllocateInfo cai = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    cai.commandPool = R.pool; cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; cai.commandBufferCount = MAXIMG;
    VKC(vkAllocateCommandBuffers(R.dev, &cai, f.cb));
    VkFenceCreateInfo fci = {VK_STRUCTURE_TYPE_FENCE_CREATE_INFO}; fci.flags = VK_FENCE_CREATE_SIGNALED_BIT;
    VKC(vkCreateFence(R.dev, &fci, 0, &f.fence));
    VkSemaphoreCreateInfo si = {VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
    VKC(vkCreateSemaphore(R.dev, &si, 0, &f.acq));
    // One host-visible buffer per frame: scene uniforms, the HUD's indirect draw count, the HUD vertices.
    VkBufferCreateInfo bi = {VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    bi.size = VB_OFF + sizeof(HV) * MAXHV;
    bi.usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT;
    VKC(vkCreateBuffer(R.dev, &bi, 0, &f.buf));
    VkMemoryRequirements mr; vkGetBufferMemoryRequirements(R.dev, f.buf, &mr);
    VkMemoryAllocateInfo ai = {VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    ai.allocationSize = mr.size;
    ai.memoryTypeIndex = memType(mr.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    VKC(vkAllocateMemory(R.dev, &ai, 0, &f.mem));
    VKC(vkBindBufferMemory(R.dev, f.buf, f.mem, 0));
    void* m; VKC(vkMapMemory(R.dev, f.mem, 0, VK_WHOLE_SIZE, 0, &m)); f.map = (u8*)m;
    memset(f.map, 0, VB_OFF);
    VkDescriptorSetAllocateInfo dai = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
    dai.descriptorPool = dpool; dai.descriptorSetCount = 1; dai.pSetLayouts = &R.dsl;
    VKC(vkAllocateDescriptorSets(R.dev, &dai, &f.ds));
    VkDescriptorBufferInfo dbi = {f.buf, UBO_OFF, sizeof(UBO)};
    VkWriteDescriptorSet wd = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
    wd.dstSet = f.ds; wd.descriptorCount = 1; wd.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; wd.pBufferInfo = &dbi;
    vkUpdateDescriptorSets(R.dev, 1, &wd, 0, 0);
    f.hudVer = 0xFFFFFFFF;
  }
}

// ---------------------------------------------------------------------------------------------------------------
// HUD: Determination TTF rasterised once with GDI at its 12px base size, drawn as pixel runs (quads) at an integer scale.
static const u8 FONT_TTF[] = {
#include "font_determination.inc"
};
struct PixFont { bool ok; int h, top; int adv[95]; u32 rows[95][32]; };
static PixFont g_pf;
static void loadPixFont(int px) {
  g_pf.ok = false; const u8* d = FONT_TTF; size_t N = sizeof FONT_TTF; if (N < 12) return;
  auto be16 = [&](size_t o) { return o + 2 <= N ? (u32)(d[o] << 8 | d[o + 1]) : 0u; };
  auto be32 = [&](size_t o) { return be16(o) << 16 | be16(o + 2); };
  wchar_t face[64] = {0}; u32 nt = be16(4);
  for (u32 i = 0; i < nt; i++) {
    size_t r = 12 + 16 * i; if (r + 16 > N || memcmp(d + r, "name", 4)) continue;
    size_t t = be32(r + 8); u32 cnt = be16(t + 2), so = be16(t + 4); int best = 0;
    for (u32 k = 0; k < cnt; k++) {
      size_t e = t + 6 + 12 * k; u32 plat = be16(e), nid = be16(e + 6), ln = be16(e + 8), of = be16(e + 10);
      if (nid != 1) continue; size_t s = t + so + of; if (s + ln > N) continue;
      if (plat == 3 || plat == 0) { int m = 0; for (u32 q = 0; q + 1 < ln && m < 63; q += 2) face[m++] = (wchar_t)be16(s + q); face[m] = 0; best = 2; }
      else if (plat == 1 && best < 1) { int m = 0; for (u32 q = 0; q < ln && m < 63; q++) face[m++] = d[s + q]; face[m] = 0; best = 1; }
    }
  }
  if (!face[0]) return;
  DWORD nf = 0; if (!AddFontMemResourceEx((void*)FONT_TTF, (DWORD)N, 0, &nf)) return;
  HFONT f = CreateFontW(-px, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, NONANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, face);
  if (!f) return;
  HDC dc = CreateCompatibleDC(0); BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = 64; bi.bmiHeader.biHeight = -64;
  bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; void* bits = 0;
  HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, 0, 0); if (!bm || !bits) { DeleteDC(dc); DeleteObject(f); return; }
  HGDIOBJ ob = SelectObject(dc, bm), of_ = SelectObject(dc, f);
  SetTextColor(dc, RGB(255, 255, 255)); SetBkColor(dc, RGB(0, 0, 0)); SetBkMode(dc, OPAQUE);
  wchar_t got[64] = {0}; GetTextFaceW(dc, 64, got); TEXTMETRICW tm; GetTextMetricsW(dc, &tm); bool same = !_wcsicmp(got, face);
  g_pf.h = tmin((int)tm.tmHeight, 32); int top = 99, bot = 0;
  for (int c = 0; c < 95; c++) {
    memset(bits, 0, 64 * 64 * 4); wchar_t wc = (wchar_t)(c + 32); TextOutW(dc, 0, 0, &wc, 1); GdiFlush();
    SIZE sz = {}; GetTextExtentPoint32W(dc, &wc, 1, &sz); g_pf.adv[c] = tmin((int)sz.cx, 32);
    const u32* px_ = (const u32*)bits;
    for (int y = 0; y < 32; y++) { u32 m = 0; for (int x = 0; x < 32; x++) if (px_[y * 64 + x] & 0xffffff) m |= 1u << x; g_pf.rows[c][y] = m; if (c == 'H' - 32 && m) { top = tmin(top, y); bot = y; } }
    int right = 0;
    for (int y = 0; y < 32; y++) for (int x = 31; x >= 0; x--) if (g_pf.rows[c][y] >> x & 1) { right = tmax(right, x + 1); break; }
    if (right) g_pf.adv[c] = tmin(tmax(g_pf.adv[c], right + 1), 32);   // wide glyphs (M, W) never run into the next one
  }
  g_pf.top = top; SelectObject(dc, of_); SelectObject(dc, ob); DeleteObject(bm); DeleteObject(f); DeleteDC(dc);
  g_pf.ok = same && top < bot;
}

static std::vector<HV> hud;
static u32 hudVer = 1;
static const u32 WHITE = 0xFFFFFFFF, BLACK = 0xFF000000, YELLOW = 0xFF45FFDB, BLUE = 0xFFFFA020;   // ABGR bytes (R8G8B8A8 little-endian)

static void rect(float x, float y, float w, float h, u32 c) {
  HV a = {x, y, c}, b = {x + w, y, c}, d = {x + w, y + h, c}, e = {x, y + h, c};
  hud.push_back(a); hud.push_back(b); hud.push_back(d); hud.push_back(a); hud.push_back(d); hud.push_back(e);
}
static int textW(const char* s, int k) {
  int w = 0;
  for (const char* p = s; *p; p++) { int ch = (u8)*p - 32; if (ch >= 0 && ch <= 94) w += g_pf.ok ? g_pf.adv[ch] : 6; }
  return w * k;
}
// y = top of the capitals. align 0 left, 1 centre, 2 right.
static void text(float x, float y, int k, int align, u32 c, const char* s) {
  if (!g_pf.ok) return;
  if (align) x -= textW(s, k) / (align == 1 ? 2 : 1);
  x = floorf(x); y = floorf(y);
  for (int pass = 0; pass < 2; pass++) {
    u32 cc = pass ? c : BLACK;
    float ox = x + (pass ? 0 : k), oy = y - g_pf.top * k + (pass ? 0 : k);
    for (const char* p = s; *p; p++) {
      int ch = (u8)*p - 32; if (ch < 0 || ch > 94) continue;
      for (int r = 0; r < g_pf.h; r++) {
        u32 m = g_pf.rows[ch][r];
        for (int i = 0; i < 32 && (m >> i);) {
          if (!(m >> i & 1)) { i++; continue; }
          int e = i; while (e < 32 && (m >> e & 1)) e++;
          rect(ox + i * k, oy + r * k, (float)(e - i) * k, (float)k, cc); i = e;
        }
      }
      ox += g_pf.adv[ch] * k;
    }
  }
}

static char hudKey[1024], hudKeyPrev[1024];
static int fpsShown = 0;

static void buildHud(int W, int H, double now) {
  static u32 lastTick = 0xFFFFFFFF; static int lastW = 0, lastH = 0;
  if (gTick == lastTick && W == lastW && H == lastH) return;   // HUD state only changes on ticks
  lastTick = gTick; lastW = W; lastH = H;
  Player& me = P[my];
  int k = tmax(1, H / 360);
  int hpShown = me.alive ? (me.hp + 999) / 1000 : 0;
  int resp = me.alive ? 0 : (me.respawn + 999) / 1000;
  int humans = 0; for (int s = 0; s < MAXP; s++) if (P[s].active && !P[s].bot) humans++;
  bool sensOn = now < sensShownUntil;
  int n = snprintf(hudKey, sizeof hudKey, "%d %d %d %d %d %d %d %d %d %.1f|%s|", W, H, hpShown, resp, fpsShown, (int)pingMs, humans, (int)mode, sensOn, sens, statusLine);
  for (int s = 0; s < MAXP && n < 900; s++) n += snprintf(hudKey + n, sizeof hudKey - n, "%d:%d:%d ", P[s].active, P[s].score, P[s].bot);
  if (!strcmp(hudKey, hudKeyPrev)) return;
  strcpy(hudKeyPrev, hudKey);
  hud.clear();
  float cx = floorf(W * 0.5f), cy = floorf(H * 0.5f);
  // crosshair
  rect(cx - k, cy - k, 2 * k, 2 * k, WHITE);
  rect(cx - 7 * k, cy - k / 2.f, 3 * k, (float)tmax(1, k / 1), WHITE);
  rect(cx + 4 * k, cy - k / 2.f, 3 * k, (float)tmax(1, k / 1), WHITE);
  rect(cx - k / 2.f, cy - 7 * k, (float)tmax(1, k / 1), 3 * k, WHITE);
  rect(cx - k / 2.f, cy + 4 * k, (float)tmax(1, k / 1), 3 * k, WHITE);
  char b[128];
  // health
  snprintf(b, sizeof b, "%d", hpShown);
  text(12.f * k, H - 12.f * k - 9 * k * 3, k * 3, 0, hpShown > 25 ? WHITE : YELLOW, b);
  text(12.f * k, H - 12.f * k - 9 * k * 3 - 14 * k, k, 0, WHITE, "HEALTH");
  // scores
  float y = 10.f * k;
  for (int s = 0; s < MAXP; s++) {
    if (!P[s].active) continue;
    char nm[16];
    if (s == my) snprintf(nm, sizeof nm, "YOU"); else if (P[s].bot) snprintf(nm, sizeof nm, "BOT"); else snprintf(nm, sizeof nm, "P%d", s + 1);
    snprintf(b, sizeof b, "%-4s %d", nm, P[s].score);
    text(10.f * k, y, k, 0, s == my ? YELLOW : WHITE, b);
    y += 13.f * k;
  }
  // top right: fps, ping, sens
  snprintf(b, sizeof b, "%d FPS", fpsShown);
  text(W - 10.f * k, 10.f * k, k, 2, WHITE, b);
  text(W - 10.f * k, 23.f * k, k, 2, WHITE, "1000 HZ");
  float ry = 36.f * k;
  if (mode == M_CLIENT) { snprintf(b, sizeof b, "PING %d", (int)(pingMs + 0.5f)); text(W - 10.f * k, ry, k, 2, WHITE, b); ry += 13.f * k; }
  if (sensOn) { snprintf(b, sizeof b, "SENS %.1f", sens); text(W - 10.f * k, ry, k, 2, YELLOW, b); }
  // respawn
  if (!me.alive && me.active) { snprintf(b, sizeof b, "RESPAWN %d", resp); text(cx, cy + 20.f * k, k * 2, 1, WHITE, b); }
  // status
  snprintf(b, sizeof b, "%s  -  %s", statusLine, humans >= 2 ? "PLAYERS ONLY" : "VS BOT");
  text(cx, H - 18.f * k, k, 1, WHITE, b);
  if (hud.size() > (size_t)MAXHV) hud.resize(MAXHV - MAXHV % 6);
  hudVer++;
}

// ---------------------------------------------------------------------------------------------------------------
// Frame
static void renderFrame(double now) {
  if (R.dirty || !R.sc) { if (!createSwapchain()) return; }
  auto& f = R.fr[R.fi];
  vkWaitForFences(R.dev, 1, &f.fence, VK_TRUE, UINT64_MAX);
  u32 idx;
  VkResult r = vkAcquireNextImageKHR(R.dev, R.sc, UINT64_MAX, f.acq, 0, &idx);
  if (r == VK_ERROR_OUT_OF_DATE_KHR) { R.dirty = true; return; }
  if (r != VK_SUCCESS && r != VK_SUBOPTIMAL_KHR) return;
  vkResetFences(R.dev, 1, &f.fence);

  // Scene uniforms, from the newest mouse look.
  UBO u = {};
  Player& me = P[my];
  float eye[3] = {me.p[0], me.p[1] + EYE, me.p[2]}, fw[3];
  aimDir(gYaw, gPitch, fw);
  float rt[3] = {-cosf(gYaw), 0, sinf(gYaw)};
  float up[3] = {rt[1] * fw[2] - rt[2] * fw[1], rt[2] * fw[0] - rt[0] * fw[2], rt[0] * fw[1] - rt[1] * fw[0]};
  float aspect = (float)R.ext.width / (float)R.ext.height;
  u.cam[0] = eye[0]; u.cam[1] = eye[1]; u.cam[2] = eye[2]; u.cam[3] = 0.7535541f;   // tan(37 deg): 74 deg vertical FOV
  memcpy(u.rt, rt, 12); u.rt[3] = aspect;
  memcpy(u.up, up, 12); memcpy(u.fw, fw, 12);
  float pos[MAXP][3]; bool live[MAXP];
  for (int s = 0; s < MAXP; s++) { memcpy(pos[s], P[s].p, 12); live[s] = P[s].active && P[s].alive; }
  int nc = 0, nb = 0;
  for (int s = 0; s < MAXP; s++) {
    if (!live[s]) continue;
    if (s != my) { memcpy(u.cyl[nc], pos[s], 12); u.cyl[nc][3] = P[s].hurt ? 2.f : 1.f; nc++; }
    if (!P[s].firing) continue;
    float o[3], d[3], a[3];
    if (s == my) {
      memcpy(o, eye, 12); memcpy(d, fw, 12);
      for (int i = 0; i < 3; i++) a[i] = eye[i] + fw[i] * 0.35f + rt[i] * 0.16f - up[i] * 0.14f;
    } else {
      o[0] = pos[s][0]; o[1] = pos[s][1] + EYE; o[2] = pos[s][2];
      aimDir(P[s].yaw, P[s].pitch, d);
      float hx = sinf(P[s].yaw), hz = cosf(P[s].yaw);
      a[0] = o[0] + hx * 0.6f; a[1] = o[1] - 0.2f; a[2] = o[2] + hz * 0.6f;
    }
    int who; float t = traceBeam(o, d, s, pos, live, &who);
    memcpy(u.ba[nb], a, 12); u.ba[nb][3] = 1;
    for (int i = 0; i < 3; i++) u.bb[nb][i] = o[i] + d[i] * t;
    nb++;
  }
  u.info[0] = (float)nc; u.info[1] = (float)nb;
  memcpy(f.map + UBO_OFF, &u, sizeof u);

  buildHud((int)R.ext.width, (int)R.ext.height, now);
  if (f.hudVer != hudVer) {
    memcpy(f.map + VB_OFF, hud.data(), hud.size() * sizeof(HV));
    VkDrawIndirectCommand dc = {(u32)hud.size(), 1, 0, 0};
    memcpy(f.map + IND_OFF, &dc, sizeof dc);
    f.hudVer = hudVer;
  }

  VkPipelineStageFlags ws = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
  VkSubmitInfo si = {VK_STRUCTURE_TYPE_SUBMIT_INFO};
  si.waitSemaphoreCount = 1; si.pWaitSemaphores = &f.acq; si.pWaitDstStageMask = &ws;
  si.commandBufferCount = 1; si.pCommandBuffers = &f.cb[idx];
  si.signalSemaphoreCount = 1; si.pSignalSemaphores = &R.done[idx];
  VKC(vkQueueSubmit(R.q, 1, &si, f.fence));
  VkPresentInfoKHR pi = {VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
  pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &R.done[idx];
  pi.swapchainCount = 1; pi.pSwapchains = &R.sc; pi.pImageIndices = &idx;
  r = vkQueuePresentKHR(R.q, &pi);
  if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) R.dirty = true;
  R.fi ^= 1;
}

// ---------------------------------------------------------------------------------------------------------------
// Window
static void setCapture(bool on) {
  if (on == captured) return;
  captured = on;
  if (on) {
    RECT rc; GetClientRect(hwnd, &rc);
    POINT a = {rc.left, rc.top}, b = {rc.right, rc.bottom};
    ClientToScreen(hwnd, &a); ClientToScreen(hwnd, &b);
    RECT clip = {a.x, a.y, b.x, b.y};
    ClipCursor(&clip);
    while (ShowCursor(FALSE) >= 0) {}
  } else {
    ClipCursor(0);
    while (ShowCursor(TRUE) < 0) {}
    memset(keys, 0, sizeof keys); lmb = false;
  }
}

static void applyWindowMode() {
  if (fullscreen) {
    GetWindowRect(hwnd, &winRect);
    MONITORINFO mi = {sizeof mi};
    GetMonitorInfo(MonitorFromWindow(hwnd, MONITOR_DEFAULTTOPRIMARY), &mi);
    SetWindowLongPtr(hwnd, GWL_STYLE, WS_POPUP | WS_VISIBLE);
    SetWindowPos(hwnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left,
                 mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_FRAMECHANGED | SWP_SHOWWINDOW);
  } else {
    SetWindowLongPtr(hwnd, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE);
    SetWindowPos(hwnd, HWND_NOTOPMOST, winRect.left, winRect.top, winRect.right - winRect.left, winRect.bottom - winRect.top,
                 SWP_FRAMECHANGED | SWP_SHOWWINDOW);
  }
  R.dirty = true;
  if (captured) { setCapture(false); setCapture(true); }
}

static LRESULT CALLBACK wndProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
  switch (msg) {
  case WM_INPUT: {
    RAWINPUT ri; UINT sz = sizeof ri;
    if (GetRawInputData((HRAWINPUT)lp, RID_INPUT, &ri, &sz, sizeof(RAWINPUTHEADER)) != (UINT)-1 && ri.header.dwType == RIM_TYPEMOUSE) {
      if (captured) {
        if (!(ri.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE)) {
          const float rad = 0.022f * 3.14159265f / 180.f * sens;
          gYaw = wrapA(gYaw - ri.data.mouse.lLastX * rad);
          gPitch -= ri.data.mouse.lLastY * rad;
          if (gPitch > 1.55f) gPitch = 1.55f;
          if (gPitch < -1.55f) gPitch = -1.55f;
        }
        USHORT bf = ri.data.mouse.usButtonFlags;
        if (bf & RI_MOUSE_LEFT_BUTTON_DOWN) lmb = true;
        if (bf & RI_MOUSE_LEFT_BUTTON_UP) lmb = false;
      }
    }
    return DefWindowProc(h, msg, wp, lp);
  }
  case WM_LBUTTONDOWN: if (!captured) setCapture(true); return 0;
  case WM_KEYDOWN: case WM_SYSKEYDOWN:
    if (wp == VK_ESCAPE) setCapture(false);
    else if (wp == VK_F10) running = false;
    else if (wp == VK_F11 || (wp == VK_RETURN && (GetKeyState(VK_MENU) & 0x8000))) { fullscreen = !fullscreen; applyWindowMode(); }
    else if (wp == VK_OEM_MINUS || wp == VK_SUBTRACT) { sens = tmax(0.1f, sens - 0.1f); sensShownUntil = nowMs() + 2000; saveCfg(); }
    else if (wp == VK_OEM_PLUS || wp == VK_ADD) { sens = tmin(20.f, sens + 0.1f); sensShownUntil = nowMs() + 2000; saveCfg(); }
    if (wp < 256) keys[wp] = true;
    if (msg == WM_SYSKEYDOWN && wp != VK_F4) return 0;
    break;
  case WM_KEYUP: case WM_SYSKEYUP: if (wp < 256) keys[wp] = false; return 0;
  case WM_ACTIVATE: if (LOWORD(wp) == WA_INACTIVE) setCapture(false); return 0;
  case WM_KILLFOCUS: setCapture(false); return 0;
  case WM_SIZE: minimized = wp == SIZE_MINIMIZED; R.dirty = true; if (captured) { setCapture(false); setCapture(true); } return 0;
  case WM_ERASEBKGND: return 1;
  case WM_CLOSE: case WM_DESTROY: running = false; return 0;
  }
  return DefWindowProc(h, msg, wp, lp);
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
  {  // run from the exe's folder so lgv.cfg sits next to it
    char path[MAX_PATH]; GetModuleFileNameA(0, path, MAX_PATH);
    char* sl = strrchr(path, '\\'); if (sl) { *sl = 0; SetCurrentDirectoryA(path); }
  }
  QueryPerformanceFrequency(&qpf);
  timeBeginPeriod(1);
  SetPriorityClass(GetCurrentProcess(), HIGH_PRIORITY_CLASS);
  SetProcessDPIAware();
  rngS ^= (u32)GetTickCount() * 2654435761u;
  WSADATA wsa; WSAStartup(MAKEWORD(2, 2), &wsa);
  loadCfg();
  loadPixFont(12);

  WNDCLASSA wc = {};
  wc.style = CS_OWNDC; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.lpszClassName = "lgv";
  wc.hCursor = LoadCursor(0, IDC_ARROW); wc.hIcon = LoadIcon(0, IDI_APPLICATION);
  RegisterClassA(&wc);
  hwnd = CreateWindowA("lgv", "lgv", WS_OVERLAPPEDWINDOW, winRect.left, winRect.top, winRect.right - winRect.left,
                       winRect.bottom - winRect.top, 0, 0, hi, 0);
  RAWINPUTDEVICE rid = {1, 2, 0, hwnd};
  RegisterRawInputDevices(&rid, 1, sizeof rid);
  rendererInit(hi);
  applyWindowMode();
  SetForegroundWindow(hwnd);
  setCapture(true);

  // Network: a host given on the command line (or in lgv.cfg) joins it; otherwise host, and if this PC already
  // hosts (port taken), join that one.
  char arg[128] = "";
  if (cmd) { while (*cmd == ' ') cmd++; sscanf(cmd, "%127s", arg); }
  if (!arg[0] && cfgConnect[0]) strcpy(arg, cfgConnect);
  if (arg[0]) { if (!startJoin(arg)) becomeHost(); }
  else {
    becomeHost();
    if (sock == INVALID_SOCKET && !startJoin("127.0.0.1")) becomeHost();
  }

  CreateThread(0, 0, audioThread, 0, 0, 0);

  double tickClock = nowMs(), fpsT = tickClock;
  int frames = 0, prevScore = 0; bool prevAlive = true;
  while (running) {
    MSG m;
    while (PeekMessage(&m, 0, 0, 0, PM_REMOVE)) DispatchMessage(&m);
    double now = nowMs();
    netPoll(now);
    int steps = 0;
    while (now - tickClock >= 1.0) {
      tickClock += 1.0;
      if (mode == M_CLIENT) clientTick(); else serverTick();
      if (++steps > 250) { tickClock = now; break; }
    }
    Player& me = P[my];
    aFire = me.alive && me.firing; aHit = me.alive && me.hitting;
    if (me.score > prevScore) aKill++;
    prevScore = me.score;
    if (prevAlive && !me.alive && me.active) aDeath++;
    prevAlive = me.alive || !me.active;
    frames++;
    if (now - fpsT >= 500) { fpsShown = (int)(frames * 1000.0 / (now - fpsT) + 0.5); frames = 0; fpsT = now; }
    if (minimized) { Sleep(1); continue; }
    renderFrame(now);
  }
  setCapture(false);
  if (R.dev) vkDeviceWaitIdle(R.dev);
  timeEndPeriod(1);
  return 0;
}
