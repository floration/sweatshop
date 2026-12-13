// Minimal UDP over Winsock: one non-blocking socket, byte writer/reader for packets.
#pragma once
#include "base.h"

static SOCKET g_sock = INVALID_SOCKET;
static bool g_wsa = false;
static const uint16_t NET_PORT = 47123;
static const uint32_t NET_MAGIC = 0x324E4C52;  // "RLN2" (older versions can't play together)

static bool netOpen(uint16_t port) {
  if (!g_wsa) { WSADATA wd; if (WSAStartup(MAKEWORD(2, 2), &wd) != 0) return false; g_wsa = true; }
  if (g_sock != INVALID_SOCKET) { closesocket(g_sock); g_sock = INVALID_SOCKET; }
  g_sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
  if (g_sock == INVALID_SOCKET) return false;
  sockaddr_in a = {}; a.sin_family = AF_INET; a.sin_port = htons(port); a.sin_addr.s_addr = INADDR_ANY;
  if (bind(g_sock, (sockaddr*)&a, sizeof a) != 0) { closesocket(g_sock); g_sock = INVALID_SOCKET; return false; }
  u_long nb = 1; ioctlsocket(g_sock, FIONBIO, &nb);
  int big = 1 << 20; setsockopt(g_sock, SOL_SOCKET, SO_RCVBUF, (const char*)&big, sizeof big);
  return true;
}
static void netClose() { if (g_sock != INVALID_SOCKET) { closesocket(g_sock); g_sock = INVALID_SOCKET; } }
static int netRecv(uint8_t* buf, int cap, sockaddr_in* from) {
  if (g_sock == INVALID_SOCKET) return -1;
  int fl = sizeof(sockaddr_in);
  int n = recvfrom(g_sock, (char*)buf, cap, 0, (sockaddr*)from, &fl);
  return n;
}
static void netSend(const sockaddr_in& to, const void* d, int n) {
  if (g_sock != INVALID_SOCKET) sendto(g_sock, (const char*)d, n, 0, (const sockaddr*)&to, sizeof to);
}
static bool netResolve(const char* host, uint16_t port, sockaddr_in* out) {
  if (!g_wsa) { WSADATA wd; if (WSAStartup(MAKEWORD(2, 2), &wd) != 0) return false; g_wsa = true; }
  addrinfo hints = {}, *res = 0;
  hints.ai_family = AF_INET; hints.ai_socktype = SOCK_DGRAM;
  if (getaddrinfo(host, 0, &hints, &res) != 0 || !res) return false;
  *out = *(sockaddr_in*)res->ai_addr; out->sin_port = htons(port);
  freeaddrinfo(res);
  return true;
}
static inline bool sameAddr(const sockaddr_in& a, const sockaddr_in& b) { return a.sin_addr.s_addr == b.sin_addr.s_addr && a.sin_port == b.sin_port; }
// local IPv4 addresses, for the host screen
static void netLocalIps(char* out, int cap) {
  out[0] = 0;
  if (!g_wsa) { WSADATA wd; if (WSAStartup(MAKEWORD(2, 2), &wd) != 0) return; g_wsa = true; }
  char hn[256]; if (gethostname(hn, sizeof hn) != 0) return;
  addrinfo hints = {}, *res = 0; hints.ai_family = AF_INET;
  if (getaddrinfo(hn, 0, &hints, &res) != 0) return;
  for (addrinfo* p = res; p; p = p->ai_next) {
    char ip[64]; inet_ntop(AF_INET, &((sockaddr_in*)p->ai_addr)->sin_addr, ip, sizeof ip);
    if (strlen(out) + strlen(ip) + 3 < (size_t)cap) { if (out[0]) strcat(out, "  "); strcat(out, ip); }
  }
  freeaddrinfo(res);
}

struct Wr {
  uint8_t b[1400]; int n = 0; bool full = false;
  bool room(int k) const { return n + k <= (int)sizeof(b); }
  void raw(const void* p, int k) { if (!room(k)) { full = true; return; } memcpy(b + n, p, k); n += k; }
  void u8(uint8_t v) { raw(&v, 1); }
  void u16(uint16_t v) { raw(&v, 2); }
  void i16(int16_t v) { raw(&v, 2); }
  void u32(uint32_t v) { raw(&v, 4); }
  void f32(float v) { raw(&v, 4); }
};
struct Rd {
  const uint8_t* b; int n, p = 0; bool ok = true;
  Rd(const uint8_t* d, int len) : b(d), n(len) {}
  void raw(void* o, int k) { if (p + k > n) { ok = false; memset(o, 0, k); return; } memcpy(o, b + p, k); p += k; }
  uint8_t u8() { uint8_t v; raw(&v, 1); return v; }
  uint16_t u16() { uint16_t v; raw(&v, 2); return v; }
  int16_t i16() { int16_t v; raw(&v, 2); return v; }
  uint32_t u32() { uint32_t v; raw(&v, 4); return v; }
  float f32() { float v; raw(&v, 4); return v; }
};
