// Shared bits: strings, files, settings, hashing, a small JSON reader and HTTP over WinHTTP.
#pragma once
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#include <windows.h>
#include <windowsx.h>
#include <winhttp.h>
#include <bcrypt.h>
#include <shellapi.h>
#include <shlobj.h>
#include <mmsystem.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <condition_variable>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <vector>
using std::min; using std::max;
#include <objidl.h>
#include <gdiplus.h>
#undef small        // Windows' rpcndr.h makes it mean char

typedef std::string Str;
typedef std::wstring WStr;

static WStr wide(const Str& s) {
  if (s.empty()) return L"";
  int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), 0, 0);
  WStr w(n, 0); MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], n); return w;
}
static Str utf8(const WStr& w) {
  if (w.empty()) return "";
  int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), 0, 0, 0, 0);
  Str s(n, 0); WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), &s[0], n, 0, 0); return s;
}
static Str lower(Str s) { for (char& c : s) if (c >= 'A' && c <= 'Z') c += 32; return s; }
static Str trim(const Str& s) {
  size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
  return a == Str::npos ? "" : s.substr(a, b - a + 1);
}
static bool endsWith(const Str& s, const Str& e) { return s.size() >= e.size() && !s.compare(s.size() - e.size(), e.size(), e); }
static bool startsWith(const Str& s, const Str& e) { return !s.compare(0, e.size(), e); }
static Str baseName(const Str& p) { size_t i = p.rfind('/'); return i == Str::npos ? p : p.substr(i + 1); }
static Str extOf(const Str& p) { Str b = baseName(p); size_t i = b.rfind('.'); return i == Str::npos ? "" : lower(b.substr(i + 1)); }
static Str replaceAll(Str s, const Str& a, const Str& b) {
  for (size_t i = 0; (i = s.find(a, i)) != Str::npos; i += b.size()) s.replace(i, a.size(), b);
  return s;
}

// ---- files ----
static bool readFile(const WStr& p, Str& out) {
  HANDLE f = CreateFileW(p.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, 0, OPEN_EXISTING, 0, 0);
  if (f == INVALID_HANDLE_VALUE) return false;
  LARGE_INTEGER sz; GetFileSizeEx(f, &sz); out.resize((size_t)sz.QuadPart);
  size_t at = 0; DWORD n = 0; bool ok = true;
  while (at < out.size()) {
    if (!ReadFile(f, &out[at], (DWORD)min<size_t>(out.size() - at, 1 << 24), &n, 0) || !n) { ok = false; break; }
    at += n;
  }
  CloseHandle(f); return ok;
}
static void makeDirs(const WStr& p) { SHCreateDirectoryExW(0, p.c_str(), 0); }
static WStr dirOf(const WStr& p) { size_t i = p.find_last_of(L"\\/"); return i == WStr::npos ? L"." : p.substr(0, i); }
// Written next to the target first, then swapped in, so a crash or a full disk never leaves half a file.
static bool writeFile(const WStr& p, const Str& d) {
  makeDirs(dirOf(p));
  WStr t = p + L".part";
  HANDLE f = CreateFileW(t.c_str(), GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0);
  if (f == INVALID_HANDLE_VALUE) return false;
  size_t at = 0; DWORD n = 0; bool ok = true;
  while (at < d.size() && ok) { ok = WriteFile(f, d.data() + at, (DWORD)min<size_t>(d.size() - at, 1 << 24), &n, 0) && n; at += n; }
  CloseHandle(f);
  if (ok) ok = MoveFileExW(t.c_str(), p.c_str(), MOVEFILE_REPLACE_EXISTING) != 0;
  if (!ok) DeleteFileW(t.c_str());
  return ok;
}
static bool exists(const WStr& p) { return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES; }
static WStr winPath(const Str& p) { WStr w = wide(p); for (wchar_t& c : w) if (c == '/') c = '\\'; return w; }
static WStr exePath() { WStr b(32768, 0); b.resize(GetModuleFileNameW(0, &b[0], (DWORD)b.size())); return b; }
static WStr g_home;                                   // everything the launcher keeps lives in here
static WStr homePath(const Str& p) { return g_home + L"\\" + winPath(p); }
static void initHome() {
  wchar_t env[1024]; if (!g_home.empty()) return;
  if (GetEnvironmentVariableW(L"SWEATSHOP_HOME", env, 1024)) g_home = env;
  else { wchar_t b[MAX_PATH] = L"."; SHGetFolderPathW(0, CSIDL_LOCAL_APPDATA, 0, 0, b); g_home = WStr(b) + L"\\Sweatshop"; }
  makeDirs(g_home);
}

// ---- settings: key=value lines ----
struct Settings {
  std::map<Str, Str> v; std::mutex m;
  static void parse(const Str& t, std::map<Str, Str>& out) {
    size_t i = 0;
    while (i < t.size()) {
      size_t e = t.find('\n', i); if (e == Str::npos) e = t.size();
      Str l = trim(t.substr(i, e - i)); i = e + 1;
      size_t q = l.find('='); if (l.empty() || l[0] == '#' || q == Str::npos) continue;
      out[trim(l.substr(0, q))] = trim(l.substr(q + 1));
    }
  }
  void load() { Str t; if (readFile(homePath("settings.txt"), t)) parse(t, v); }
  void save() {
    Str t; { std::lock_guard<std::mutex> l(m); for (auto& k : v) t += k.first + "=" + k.second + "\n"; }
    writeFile(homePath("settings.txt"), t);
  }
  Str get(const Str& k, const Str& d = "") { std::lock_guard<std::mutex> l(m); auto i = v.find(k); return i == v.end() ? d : i->second; }
  void set(const Str& k, const Str& x) { { std::lock_guard<std::mutex> l(m); if (x.empty()) v.erase(k); else v[k] = x; } save(); }
};
static Settings g_set;

// ---- git blob hash: what GitHub calls a file's sha, so a local file can be compared with the one online ----
static Str gitSha(const char* d, size_t n) {
  BCRYPT_ALG_HANDLE a = 0; BCRYPT_HASH_HANDLE h = 0; UCHAR out[20] = {};
  char head[64]; int hn = snprintf(head, sizeof head, "blob %llu", (unsigned long long)n) + 1;
  if (BCryptOpenAlgorithmProvider(&a, BCRYPT_SHA1_ALGORITHM, 0, 0) < 0) return "";
  bool ok = BCryptCreateHash(a, &h, 0, 0, 0, 0, 0) >= 0 && BCryptHashData(h, (PUCHAR)head, hn, 0) >= 0;
  for (size_t at = 0; ok && at < n; at += 1 << 24) ok = BCryptHashData(h, (PUCHAR)d + at, (ULONG)min<size_t>(n - at, 1 << 24), 0) >= 0;
  ok = ok && BCryptFinishHash(h, out, 20, 0) >= 0;
  if (h) BCryptDestroyHash(h);
  BCryptCloseAlgorithmProvider(a, 0);
  if (!ok) return "";
  Str s; char b[3]; for (int i = 0; i < 20; i++) { snprintf(b, 3, "%02x", out[i]); s += b; }
  return s;
}

// ---- JSON ----
struct Json {
  enum T { Null, Bool, Num, String, Arr, Obj } t = Null;
  Str s; double n = 0; std::vector<Json> a; std::vector<Str> k;    // for Obj, k[i] names a[i]
  const Json& operator[](const char* key) const { static Json z; for (size_t i = 0; i < k.size(); i++) if (k[i] == key) return a[i]; return z; }
};
struct JsonReader {
  const char *p, *e; bool ok = true; int depth = 0;
  JsonReader(const Str& s) : p(s.data()), e(s.data() + s.size()) {}
  void ws() { while (p < e && (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t')) p++; }
  Str str() {
    Str o; p++;
    while (p < e && *p != '"') {
      if (*p != '\\') { o += *p++; continue; }
      if (++p >= e) break;
      char c = *p++;
      if (c == 'n') o += '\n'; else if (c == 't') o += '\t'; else if (c == 'r') o += '\r'; else if (c == 'b' || c == 'f') o += ' ';
      else if (c == 'u' && e - p >= 4) {
        auto hex = [&] { unsigned v = (unsigned)strtoul(Str(p, 4).c_str(), 0, 16); p += 4; return v; };
        WStr w(1, (wchar_t)hex());
        if ((w[0] & 0xFC00) == 0xD800 && e - p >= 6 && p[0] == '\\' && p[1] == 'u') { p += 2; w += (wchar_t)hex(); }
        o += utf8(w);
      } else o += c;
    }
    if (p >= e) ok = false; else p++;
    return o;
  }
  Json val() {
    Json j; ws(); if (p >= e || depth > 60) { ok = false; return j; }
    if (*p == '"') { j.t = Json::String; j.s = str(); }
    else if (*p == '{' || *p == '[') {
      bool ob = *p == '{'; char end = ob ? '}' : ']'; j.t = ob ? Json::Obj : Json::Arr; p++; depth++; ws();
      if (p < e && *p == end) { p++; depth--; return j; }
      while (ok) {
        ws();
        if (ob) { if (p >= e || *p != '"') { ok = false; break; } j.k.push_back(str()); ws(); if (p >= e || *p != ':') { ok = false; break; } p++; }
        j.a.push_back(val()); ws();
        if (p < e && *p == ',') { p++; continue; }
        if (p < e && *p == end) { p++; break; }
        ok = false;
      }
      depth--;
    }
    else if (*p == 't') { j.t = Json::Bool; j.n = 1; p += 4; } else if (*p == 'f') { j.t = Json::Bool; p += 5; } else if (*p == 'n') p += 4;
    else { j.t = Json::Num; char* q; j.n = strtod(p, &q); if (q == p) ok = false; p = q; }
    if (p > e) ok = false;
    return j;
  }
};
static bool parseJson(const Str& s, Json& j) { JsonReader r(s); j = r.val(); return r.ok; }
static Str jsonEsc(const Str& s) {
  Str o; char b[8];
  for (unsigned char c : s) {
    if (c == '"' || c == '\\') { o += '\\'; o += c; } else if (c == '\n') o += "\\n";
    else if (c < 32) { snprintf(b, 8, "\\u%04x", c); o += b; } else o += c;
  }
  return o;
}

// ---- HTTP ----
struct Reply { int status = 0; Str body, error, retryAfter; bool ok() const { return status >= 200 && status < 300; } };
// SWEATSHOP_TEST_SITE sends everything meant for GitHub to a stand-in on this PC instead (tools/fake_site.py).
static Reply http(const Str& method, const Str& where, const Str& headers = "", const Str& body = "", std::function<bool(size_t)> progress = nullptr) {
  Reply r;
  static HINTERNET ses = [] {
    HINTERNET s = WinHttpOpen(L"SweatshopLauncher/1.0", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, 0, 0, 0);
    if (!s) s = WinHttpOpen(L"SweatshopLauncher/1.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, 0, 0, 0);
    DWORD dec = 3; WinHttpSetOption(s, 118 /*DECOMPRESSION: gzip, deflate*/, &dec, sizeof dec);
    DWORD tls = 0x800 | 0x2000; if (!WinHttpSetOption(s, WINHTTP_OPTION_SECURE_PROTOCOLS, &tls, sizeof tls)) { tls = 0x800; WinHttpSetOption(s, WINHTTP_OPTION_SECURE_PROTOCOLS, &tls, sizeof tls); }
    WinHttpSetTimeouts(s, 10000, 10000, 60000, 30000);
    return s;
  }();
  Str url = where; if (const char* t = getenv("SWEATSHOP_TEST_SITE")) for (const char* h : {"https://api.github.com", "https://raw.githubusercontent.com", "https://github.com"}) if (startsWith(url, h)) { url = t + url.substr(strlen(h)); break; }
  WStr u = wide(url); wchar_t host[256] = {}, path[4096] = {}; URL_COMPONENTS c = {}; c.dwStructSize = sizeof c;
  c.lpszHostName = host; c.dwHostNameLength = 256; c.lpszUrlPath = path; c.dwUrlPathLength = 4096;
  if (!WinHttpCrackUrl(u.c_str(), 0, 0, &c)) { r.error = "That isn't a web address"; return r; }
  HINTERNET con = WinHttpConnect(ses, host, c.nPort, 0);
  HINTERNET q = con ? WinHttpOpenRequest(con, wide(method).c_str(), path, 0, 0, 0, c.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0) : 0;
  WStr h = wide(headers);
  bool ok = q && WinHttpSendRequest(q, h.empty() ? 0 : h.c_str(), (DWORD)-1, body.empty() ? 0 : (void*)body.data(), (DWORD)body.size(), (DWORD)body.size(), 0) && WinHttpReceiveResponse(q, 0);
  if (ok) {
    DWORD st = 0, n = sizeof st;
    WinHttpQueryHeaders(q, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, 0, &st, &n, 0);
    wchar_t ra[64] = {}; n = sizeof ra - 2; if (WinHttpQueryHeaders(q, WINHTTP_QUERY_RETRY_AFTER, 0, ra, &n, 0)) r.retryAfter = utf8(ra);
    char buf[65536]; DWORD got = 0;
    while ((ok = WinHttpReadData(q, buf, sizeof buf, &got) != 0) && got) {
      r.body.append(buf, got);
      if (progress && !progress(r.body.size())) { r.error = "Stopped"; ok = false; break; }
    }
    if (ok) r.status = (int)st;
  }
  if (!ok && r.error.empty()) { DWORD e = GetLastError(); r.error = e == 12007 || e == 12029 ? "No internet connection" : e == 12002 ? "The connection timed out" : "The connection failed (" + std::to_string(e) + ")"; }
  if (q) WinHttpCloseHandle(q);
  if (con) WinHttpCloseHandle(con);
  return r;
}
static Str urlPath(const Str& p) {
  Str o; char b[4];
  for (unsigned char c : p) if (isalnum(c) || strchr("/-_.~", c)) o += c; else { snprintf(b, 4, "%%%02X", c); o += b; }
  return o;
}
