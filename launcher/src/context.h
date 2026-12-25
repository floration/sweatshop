// What is it, really? Takes a pixel of the frozen picture and works back to the draw, shape and copy that made it (from the
// probe's capture), then to the object in the game's memory that stands there, named with the game's own source.
#pragma once
#include "types.h"
#define VK_NO_PROTOTYPES
#include <vulkan/vulkan_core.h>
#include <atomic>
#include <emmintrin.h>
#include <cstdarg>

static Str fmt(const char* f, ...) { char b[1024]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); return b; }
static Str num(double v) { if (v != v) return "nan"; Str s = fmt(fabs(v) >= 1e6 || (v && fabs(v) < 1e-3) ? "%.4g" : "%.4f", v); if (s.find('.') != Str::npos && s.find('e') == Str::npos) { while (s.back() == '0') s.pop_back(); if (s.back() == '.') s.pop_back(); } return s == "-0" ? "0" : s; }

// ---- the probe's capture ----
struct Capture {
  Str data; Json j; const char* blob = 0; size_t blobN = 0; bool ok = false;
  void load(const WStr& p) { ok = false; j = Json(); if (!readFile(p, data) || data.size() < 16 || memcmp(data.data(), "SWCAP001", 8)) return; uint64_t n; memcpy(&n, &data[8], 8); if (n > data.size() - 16 || !parseJson(data.substr(16, (size_t)n), j)) return; blob = data.data() + 16 + n; blobN = data.size() - 16 - (size_t)n; ok = j["draws"].t == Json::Arr; }
  void clear() { ok = false; data.clear(); data.shrink_to_fit(); j = Json(); }
  const uint32_t* image(const Json& im) const { size_t at = (size_t)im["at"].n, n = (size_t)(im["w"].n * im["h"].n * 16); return at + n <= blobN ? (const uint32_t*)(blob + at) : 0; }
  const uint8_t* buf(int i, size_t off, size_t n) const { auto& b = j["buffers"].a; if (i < 0 || i >= (int)b.size()) return 0; size_t at = (size_t)b[i].a[0].n, sz = (size_t)b[i].a[1].n; return off + n <= sz && at + off + n <= blobN ? (const uint8_t*)blob + at + off : 0; }
};
struct Src { Str file, text; };                     // the game's own source, from the repo
struct Source { std::vector<Src> files; std::map<Str, Str> shaders; Types types; bool ready = false; std::mutex m; const Str* text(const Str& end) const { for (auto& f : files) if (endsWith(f.file, end)) return &f.text; return 0; } };

static Str shaderHash(const Str& inc) {             // the .inc files hold the compiled shader as numbers: the same hash the probe makes
  uint64_t h = 14695981039346656037ull; int n = 0; size_t br = inc.find('{'); const char* p = inc.c_str() + (br == Str::npos ? 0 : br); while (*p) { if (isdigit((unsigned char)*p)) { char* q; uint32_t v = (uint32_t)strtoul(p, &q, 0); h = (h ^ v) * 1099511628211ull; n++; p = q; while (isalnum((unsigned char)*p)) p++; } else if (p[0] == '/' && p[1] == '/') while (*p && *p != '\n') p++; else p++; }
  return n > 5 ? fmt("%016llx", (unsigned long long)h) : "";
}
static std::map<int, Str> glslInputs(const Str& s) { std::map<int, Str> o; for (size_t i = 0; (i = s.find("layout", i)) != Str::npos; i++) { size_t e = s.find(';', i); if (e == Str::npos) break; Str l = s.substr(i, e - i); int loc; size_t k = l.find("location"); if (k == Str::npos || sscanf(l.c_str() + k, "location%*[ =]%d", &loc) != 1) continue; size_t p = l.find(')'); if (p == Str::npos) continue; Str r = " " + l.substr(p + 1); if (r.find(" in ") == Str::npos) continue; size_t q = r.size(); while (q && Types::idc(r[q - 1])) q--; o[loc] = r.substr(q); } return o; }
struct PushVar { Str type, name; int off, n; };
static std::vector<PushVar> glslPush(const Str& s) {
  std::vector<PushVar> o; size_t i = s.find("push_constant"); if (i == Str::npos) return o; size_t a = s.find('{', i), b = s.find('}', a); if (b == Str::npos) return o; std::map<Str, Str> d; Str t = Types::clean(s.substr(a + 1, b - a - 1), d); int at = 0;
  for (size_t p = 0; p < t.size();) { size_t e = t.find(';', p); if (e == Str::npos) break; Str l = trim(t.substr(p, e - p)); p = e + 1; if (startsWith(l, "layout")) { int v; size_t k = l.find("offset"); if (k != Str::npos && sscanf(l.c_str() + k, "offset%*[ =]%d", &v) == 1) at = v; l = trim(l.substr(l.find(')') + 1)); } size_t sp = l.find(' '); if (sp == Str::npos) break; Str ty = l.substr(0, sp); int n = ty == "mat4" ? 16 : ty == "vec4" || ty == "ivec4" || ty == "uvec4" ? 4 : ty == "vec3" || ty == "ivec3" ? 3 : ty == "vec2" || ty == "ivec2" || ty == "uvec2" ? 2 : ty == "float" || ty == "int" || ty == "uint" ? 1 : 0; if (!n) break; int al = n >= 3 ? 16 : n * 4;
    Str rest = l.substr(sp); for (size_t q = 0; q < rest.size();) { size_t z = rest.find(',', q); if (z == Str::npos) z = rest.size(); Str nm = trim(rest.substr(q, z - q)); q = z + 1; int c = 1; size_t br = nm.find('['); if (br != Str::npos) { c = atoi(nm.c_str() + br + 1); nm = trim(nm.substr(0, br)); if (c < 1) return o; } at = (at + al - 1) / al * al; for (int k = 0; k < c; k++) { o.push_back({ty, c > 1 ? nm + fmt("[%d]", k) : nm, at, n}); at += n * 4; } } }
  return o;
}
// one vertex attribute as numbers
static int readAttr(uint32_t f, const uint8_t* p, double* v) {
  auto F = [&](int n) { for (int i = 0; i < n; i++) { float x; memcpy(&x, p + i * 4, 4); v[i] = x; } return n; }; auto half = [](uint16_t h) { int e = h >> 10 & 31, m = h & 1023; double x = !e ? m / 16777216.0 : e == 31 ? 65504 : ldexp(1024 + m, e - 25); return h >> 15 ? -x : x; };
  switch (f) { case VK_FORMAT_R32_SFLOAT: return F(1); case VK_FORMAT_R32G32_SFLOAT: return F(2); case VK_FORMAT_R32G32B32_SFLOAT: return F(3); case VK_FORMAT_R32G32B32A32_SFLOAT: return F(4);
    case VK_FORMAT_R32_UINT: case VK_FORMAT_R32G32_UINT: case VK_FORMAT_R32G32B32A32_UINT: { int n = f == VK_FORMAT_R32_UINT ? 1 : f == VK_FORMAT_R32G32_UINT ? 2 : 4; for (int i = 0; i < n; i++) { uint32_t x; memcpy(&x, p + i * 4, 4); v[i] = x; } return n; } case VK_FORMAT_R32_SINT: case VK_FORMAT_R32G32_SINT: { int n = f == VK_FORMAT_R32_SINT ? 1 : 2; for (int i = 0; i < n; i++) { int x; memcpy(&x, p + i * 4, 4); v[i] = x; } return n; }
    case VK_FORMAT_R8G8B8A8_UNORM: for (int i = 0; i < 4; i++) v[i] = p[i] / 255.0; return 4; case VK_FORMAT_B8G8R8A8_UNORM: { for (int i = 0; i < 4; i++) v[i] = p[i < 3 ? 2 - i : 3] / 255.0; return 4; } case VK_FORMAT_R8G8B8A8_SNORM: for (int i = 0; i < 4; i++) v[i] = max(-1.0, (int8_t)p[i] / 127.0); return 4; case VK_FORMAT_R8G8B8A8_UINT: for (int i = 0; i < 4; i++) v[i] = p[i]; return 4;
    case VK_FORMAT_R16G16_SFLOAT: case VK_FORMAT_R16G16B16A16_SFLOAT: { int n = f == VK_FORMAT_R16G16_SFLOAT ? 2 : 4; for (int i = 0; i < n; i++) { uint16_t x; memcpy(&x, p + i * 2, 2); v[i] = half(x); } return n; } case VK_FORMAT_R16G16_UNORM: case VK_FORMAT_R16G16B16A16_UNORM: { int n = f == VK_FORMAT_R16G16_UNORM ? 2 : 4; for (int i = 0; i < n; i++) { uint16_t x; memcpy(&x, p + i * 2, 2); v[i] = x / 65535.0; } return n; } case VK_FORMAT_R16G16_SNORM: case VK_FORMAT_R16G16B16A16_SNORM: { int n = f == VK_FORMAT_R16G16_SNORM ? 2 : 4; for (int i = 0; i < n; i++) { int16_t x; memcpy(&x, p + i * 2, 2); v[i] = max(-1.0, x / 32767.0); } return n; } }
  return 0;
}
static Str vec(const double* v, int n) { Str o = n > 1 ? "(" : ""; for (int i = 0; i < n; i++) o += (i ? ", " : "") + num(v[i]); return o + (n > 1 ? ")" : ""); }

// ---- the frozen game's memory ----
struct Region { uint64_t at; size_t n; bool image; };
struct Memory {
  std::vector<Region> r; std::atomic<bool>* stop = 0; size_t total = 0; std::map<uint64_t, Str> pages; HANDLE p = 0; bool gnu = false;
  ~Memory() { if (p) CloseHandle(p); }
  bool open(DWORD pid) {
    p = OpenProcess(PROCESS_VM_READ | PROCESS_QUERY_INFORMATION, FALSE, pid); if (!p) return false; MEMORY_BASIC_INFORMATION m; uint64_t a = 0x10000;
    while (VirtualQueryEx(p, (void*)a, &m, sizeof m) == sizeof m) { uint64_t b = (uint64_t)m.BaseAddress, n = m.RegionSize; DWORD pr = m.Protect; bool rw = (pr & 0xFF) == PAGE_READWRITE || (pr & 0xFF) == PAGE_WRITECOPY || (pr & 0xFF) == PAGE_EXECUTE_READWRITE;
      if (m.State == MEM_COMMIT && rw && !(pr & (PAGE_GUARD | PAGE_WRITECOMBINE | PAGE_NOCACHE)) && m.Type != MEM_MAPPED && total < (3ull << 30)) { r.push_back({b, (size_t)n, m.Type == MEM_IMAGE}); total += (size_t)n; } if (b + n <= a) break; a = b + n; if (a >= 0x7FFFFFFF0000ull) break; }
    return true;
  }
  bool read(uint64_t a, void* o, size_t n) {
    uint8_t* d = (uint8_t*)o; while (n) { uint64_t pg = a & ~0xFFFull; size_t in = (size_t)(a - pg), k = min<size_t>(n, 4096 - in); auto i = pages.find(pg); if (i == pages.end()) { if (pages.size() > 60000) pages.clear(); Str s(4096, 0); SIZE_T got = 0; if (a < 0x10000 || a > 0x7FFFFFFFFFFFull || !ReadProcessMemory(p, (void*)pg, &s[0], 4096, &got) || got != 4096) s.clear(); i = pages.emplace(pg, s).first; } if (i->second.empty()) return false; memcpy(d, &i->second[in], k); d += k; a += k; n -= k; } return true;
  }
  template <class T> bool get(uint64_t a, T& v) { return read(a, &v, sizeof v); }
  bool isImage(uint64_t a) const { for (auto& x : r) if (a >= x.at && a < x.at + x.n) return x.image; return false; }
  bool readable(uint64_t a) { char c; return read(a, &c, 1); }
  // walks all of it in blocks; f gets the address and the bytes, 16 of which overlap the next block
  void scan(const std::function<void(uint64_t, const uint8_t*, size_t)>& f) { std::vector<uint8_t> b(4 << 20); for (auto& g : r) for (size_t at = 0; at < g.n;) { if (stop && *stop) return; size_t n = min(b.size(), g.n - at); SIZE_T got = 0; if (ReadProcessMemory(p, (void*)(g.at + at), b.data(), n, &got) && got > 32) f(g.at + at, b.data(), got); if (n < b.size()) break; at += n - 16; } }
};

// Does this address hold a sensible T? Returns -1 if it can't, otherwise how much there was to go on.
static double judge(Memory& m, const Type* t, uint64_t a, int depth = 0) {
  auto modest = [](long long v) { return v > -2000000 && v < 2000000; };
  switch (t->k) {
  case Type::Bool: { uint8_t v; if (!m.get(a, v) || v > 1) return -1; return v * 0.5; }
  case Type::F32: { float v; if (!m.get(a, v)) return -1; if (v == 0) return 0; float x = fabsf(v); if (x < 1e-30f) return -3; return x == x && ((x < 1e8f && x > 1e-12f) || x == 1e9f || x == 1e10f || x == 1e30f) ? 0.4 : -1; }
  case Type::F64: { double v; if (!m.get(a, v)) return -1; if (v == 0) return 0; double x = fabs(v); return x == x && x < 1e300 && x > 1e-15 ? 0.8 : -1; }
  case Type::U32: { uint32_t v; if (!m.get(a, v)) return -1; float x; memcpy(&x, &v, 4); return !v ? 0 : fabsf(x) > 1e-3f && fabsf(x) < 1e3f && v > 0x30000000 ? -0.9 : 0.3; }      // most likely a float, so probably not this type
  case Type::I32: { int v; if (!m.get(a, v)) return -1; return !v ? 0 : modest(v) ? 0.6 : v == INT_MIN || v == INT_MAX || v == -1 ? 0 : -0.01; }
  case Type::Enum: { long long v = 0; if (!m.read(a, &v, t->size)) return -1; if (t->size == 4) v = (int)v; return t->names.count((int)v) || !v ? 1 : -1; }
  case Type::CStr: { uint64_t p; if (!m.get(a, p)) return -1; if (!p) return 0; char s[4]; if (!m.read(p, s, 4)) return -1; for (int i = 0; i < 4 && s[i]; i++) if ((unsigned char)s[i] < 9) return -1; return 2; }
  case Type::Ptr: { uint64_t p; if (!m.get(a, p)) return -1; return !p ? 0 : p > 0xFFFF && p < 0x7FFFFFFFFFFFull ? 0.5 : -1; }
  case Type::String: { uint64_t q[4]; if (!m.read(a, q, 32)) return -1; if (m.gnu) { if (q[1] > 1 << 24 || q[0] < 0x10000) return -1; if (q[0] == a + 16) return q[1] <= 15 ? 2 : -1; return q[2] >= q[1] && q[2] < 1 << 26 && m.readable(q[0]) ? 2 : -1; } if (q[3] < 15 || q[3] > 1 << 26 || q[2] > q[3]) return -1; return q[3] > 15 && !m.readable(q[0]) ? -1 : 2; }
  case Type::Vector: { uint64_t q[3]; if (!m.read(a, q, 24)) return -1; if (!q[0]) return q[1] || q[2] ? -1 : 0; if (q[1] < q[0] || q[2] < q[1] || q[2] - q[0] > 1ull << 32 || q[0] < 0x10000 || q[2] > 0x7FFFFFFFFFFFull || !m.readable(q[0])) return -1; if (t->el && t->el->size && (q[1] - q[0]) % t->el->size) return -1; if (depth < 2 && t->el && t->el->k == Type::Struct && q[1] > q[0]) { double s = judge(m, t->el, q[0], depth + 1); if (s < 0) return -1; return 3 + min(3.0, s * 0.3); } return 3; }
  case Type::Struct: { double s = 0; for (auto& f : t->f) { int n = f.count(), step = n > 64 ? n / 64 : 1; double fs = 0; for (int i = 0; i < n; i += step) { double x = judge(m, f.t, a + f.off + (uint64_t)i * f.t->size, depth); if (x <= -1) return -1; fs += x; if (n > 1) fs = min(fs, 4.0); } s += fs; } return max(0.0, s); }
  default: { uint8_t b; return m.read(a, &b, 1) ? 0 : -1; }
  }
}
// For a struct that holds a whole game: how much of it makes sense, letting a few fields be odd. 0 when too much doesn't.
// A float like 1e-45 is really a small whole number, so one of those settles it.
static double judgeBig(Memory& m, const Type* t, uint64_t a) {
  double good = 0; int bad = 0, n = 0, live = 0; for (auto& f : t->f) { int c = f.count(); double q = 0; for (int i = 0; i < c && q >= 0; i += c > 16 ? c / 16 : 1) { double x = judge(m, f.t, a + f.off + (uint64_t)i * f.t->size); if (x <= -3) return 0; q = x < 0 ? -1 : min(6.0, q + x); } n++; if (q < 0) { if (++bad > 1 + (int)t->f.size() / 12) return 0; if (f.t->k == Type::Vector || f.t->k == Type::String) return 0; } else { good += q; live += q > 0; } } if (live < max(4, n / 4)) return 0; return good * (1 - 3.0 * bad / max(1, n));
}
static bool isVec(const Type* t) { if (t->k != Type::Struct || t->f.size() < 2 || t->f.size() > 4 || t->size > 32) return false; for (auto& f : t->f) if ((f.t->k != Type::F32 && f.t->k != Type::F64) || !f.dims.empty() || f.name.size() > 1) return false; return true; }
static Str show(Memory& m, const Type* t, uint64_t a, int ind, int depth, int full);
static Str one(Memory& m, const Type* t, uint64_t a, int ind, int depth, int full) {
  switch (t->k) {
  case Type::Bool: { uint8_t v = 0; m.get(a, v); return v ? "true" : "false"; } case Type::Char: { char v = 0; m.get(a, v); return isprint((unsigned char)v) ? fmt("'%c'", v) : fmt("%d", v); }
  case Type::I8: { int8_t v = 0; m.get(a, v); return fmt("%d", v); } case Type::U8: { uint8_t v = 0; m.get(a, v); return fmt("%d", v); } case Type::I16: { int16_t v = 0; m.get(a, v); return fmt("%d", v); } case Type::U16: { uint16_t v = 0; m.get(a, v); return fmt("%d", v); }
  case Type::I32: { int v = 0; m.get(a, v); return fmt("%d", v); } case Type::U32: { uint32_t v = 0; m.get(a, v); return v > 0xFFFF ? fmt("%u (0x%08X)", v, v) : fmt("%u", v); } case Type::I64: { long long v = 0; m.get(a, v); return fmt("%lld", v); } case Type::U64: { unsigned long long v = 0; m.get(a, v); return fmt("%llu", v); }
  case Type::F32: { float v = 0; m.get(a, v); return num(v); } case Type::F64: { double v = 0; m.get(a, v); return num(v); } case Type::Enum: { int v = 0; m.read(a, &v, t->size); auto i = t->names.find(v); return i == t->names.end() ? fmt("%d", v) : i->second + fmt(" (%d)", v); }
  case Type::Ptr: { uint64_t v = 0; m.get(a, v); return v ? fmt("0x%llX", (unsigned long long)v) : "null"; } case Type::CStr: { uint64_t v = 0; m.get(a, v); if (!v) return "null"; Str s; char c; while (s.size() < 200 && m.get(v + s.size(), c) && c) s += c; return "\"" + s + "\""; }
  case Type::String: { uint64_t q[4] = {}; m.read(a, q, 32); uint64_t p = m.gnu ? q[0] : q[3] > 15 ? q[0] : a, n = min<uint64_t>(m.gnu ? q[1] : q[2], 400); Str s((size_t)n, 0); if (n && !m.read(p, &s[0], (size_t)n)) s = "?"; return "\"" + replaceAll(s, "\n", "\\n") + "\""; }
  case Type::Vector: { uint64_t q[3] = {}; m.read(a, q, 24); if (!t->el || !t->el->size) return fmt("%llu bytes", (unsigned long long)(q[1] - q[0])); uint64_t n = (q[1] - q[0]) / t->el->size; Str o = fmt("%llu items", (unsigned long long)n); if (!n || depth > 2) return o; uint64_t lim = t->el->k == Type::Struct && !isVec(t->el) ? (uint64_t)full : 24; if (t->el->k == Type::Struct && !isVec(t->el)) { for (uint64_t i = 0; i < n && i < lim; i++) o += "\n" + Str(ind + 2, ' ') + fmt("[%llu] ", (unsigned long long)i) + show(m, t->el, q[0] + i * t->el->size, ind + 4, depth + 1, 1); } else { o += ": "; for (uint64_t i = 0; i < n && i < lim; i++) o += (i ? ", " : "") + one(m, t->el, q[0] + i * t->el->size, ind, depth + 1, full); } if (n > lim) o += " ..."; return o; }
  case Type::Struct: return show(m, t, a, ind, depth + 1, full); default: return "(" + t->name + ")";
  }
}
static Str show(Memory& m, const Type* t, uint64_t a, int ind, int depth, int full) {
  if (isVec(t)) { double v[4]; int n = 0; for (auto& f : t->f) { if (f.t->k == Type::F32) { float x = 0; m.get(a + f.off, x); v[n++] = x; } else { v[n] = 0; m.get(a + f.off, v[n]); n++; } } return vec(v, n); }
  if (depth > 4 || (m.stop && *m.stop)) return "{...}"; Str o = t->name;
  for (auto& f : t->f) { o += "\n" + Str(ind + 2, ' ') + f.name; int n = f.count(); if (f.dims.empty()) { o += " = " + one(m, f.t, a + f.off, ind + 2, depth, full); continue; }
    if (f.t->k == Type::Char && f.dims.size() == 1) { Str s((size_t)n, 0); m.read(a + f.off, &s[0], n); o += " = \"" + Str(s.c_str()) + "\""; continue; }
    o += fmt("[%d]", n) + " = "; bool st = f.t->k == Type::Struct && !isVec(f.t); int lim = st ? min(n, 6) : min(n, 32); for (int i = 0; i < lim; i++) o += (st ? "\n" + Str(ind + 4, ' ') + fmt("[%d] ", i) : i ? Str(", ") : Str()) + one(m, f.t, a + f.off + (uint64_t)i * f.t->size, ind + 4, depth + 1, full); if (lim < n) o += " ..."; }
  if (!t->fits) o += "\n" + Str(ind + 2, ' ') + "(the rest holds things the launcher can't lay out)"; return o;
}

// every place inside a struct where a point could be: x, y, z in a row, or a point type
struct Spot { const Type* t; int off; Str name; int flat; };      // flat: 0 x y z, 1 x z on the ground, 2 x y
static bool notPlace(const Str& name) { Str n = lower(name); for (const char* k : {"col", "tint", "nrm", "norm", "dir", "vel", "uv", "scale", "size", "axis", "light", "sun", "fwd", "right", "accel", "force", "rgb", "spin", "omega", "cam", "eye", "look", "aim", "contact", "hit"}) if (n.find(k) != Str::npos) return true; return n == "n" || n == "c" || n == "v" || n == "d"; }
static void spots(const Type* t, const Type* in, int base, const Str& pre, std::vector<Spot>& o, int depth = 0) {
  if (depth > 3) return; for (size_t i = 0; i < in->f.size(); i++) { auto& f = in->f[i]; if (!f.dims.empty() || notPlace(f.name)) continue; if (f.t->k == Type::Struct) { if (isVec(f.t) && f.name.size() == 1 && strchr("xyzXYZ", f.name[0])) continue; if (isVec(f.t) && f.t->f[0].t->k == Type::F32) o.push_back({t, base + f.off, pre + f.name, f.t->f.size() == 2 ? 2 : 0}); else if (!isVec(f.t)) spots(t, f.t, base + f.off, pre + f.name + ".", o, depth + 1); }
    if (f.t->k == Type::F32 && lower(f.name) == "x" && i + 1 < in->f.size() && in->f[i + 1].t->k == Type::F32) { Str n = lower(in->f[i + 1].name); bool xyz = n == "y" && i + 2 < in->f.size() && lower(in->f[i + 2].name) == "z" && in->f[i + 2].t->k == Type::F32; if (xyz) o.push_back({t, base + f.off, pre + "x, y, z", 0}); else if (n == "z" || n == "y") o.push_back({t, base + f.off, pre + "x, " + n, n == "z" ? 1 : 2}); } }
}

struct Pt { double p[3]; double r; Str why; bool flat; };
struct Found { const Type* t = 0; uint64_t at = 0; Str spot, near_, path; double score = 0, dist = 0, near1 = 0; uint64_t vec = 0; bool global = false; long long index = -1, count = 0; };
// Looks through the game's memory for objects standing at one of these points.
static std::vector<Found> findObjects(Memory& m, const Types& ty, const std::vector<Pt>& pts, const std::set<int>& notSize) {
  std::vector<Spot> sp; for (auto* t : ty.structs) if (t->fits && !startsWith(t->name, "Frame") && !startsWith(t->name, "Cam") && !isVec(t) && t->size >= 16 && t->size < 200000 && !notSize.count(t->size)) spots(t, t, 0, "", sp);
  struct HitAt { uint64_t a; int pt; float d; bool flat; }; std::vector<HitAt> hits; std::vector<Found> out; if (sp.empty() || pts.empty()) return out; bool anyFlat = false; for (auto& s : sp) anyFlat |= s.flat;
  m.scan([&](uint64_t at, const uint8_t* b, size_t n) {
    const float* f = (const float*)b; size_t c = n / 4 - 3;
    for (size_t k = 0; k < pts.size(); k++) {
      const Pt& p = pts[k]; const float r = (float)p.r, x = (float)p.p[0], y = (float)p.p[1], z = (float)p.p[2]; const __m128 lo = _mm_set1_ps(x - r), hi = _mm_set1_ps(x + r);
      for (size_t i = 0; i + 4 <= c; i += 4) {
        __m128 v = _mm_loadu_ps(f + i); int m4 = _mm_movemask_ps(_mm_and_ps(_mm_cmpge_ps(v, lo), _mm_cmple_ps(v, hi))); if (!m4) continue;
        for (int e = 0; e < 4; e++) if (m4 >> e & 1 && hits.size() < 400000) {
          const float* q = f + i + e; if (!q[0] && !q[1]) continue; float dx = q[0] - x, dy = q[1] - y, dz = q[2] - z;
          if (!p.flat && fabsf(dy) <= r && fabsf(dz) <= r) hits.push_back({at + (i + e) * 4, (int)k, sqrtf(dx * dx + dy * dy + dz * dz), false});
          float d1 = p.flat ? dy : q[1] - z; if (anyFlat && fabsf(d1) <= r * 0.5f && fabsf(dx) <= r * 0.5f) hits.push_back({at + (i + e) * 4, (int)k, sqrtf(dx * dx + d1 * d1), true}); } } }
  });
  std::sort(hits.begin(), hits.end(), [&](const HitAt& a, const HitAt& b) { return a.d / pts[a.pt].r < b.d / pts[b.pt].r; }); if (hits.size() > 6000) hits.resize(6000);
  std::map<std::pair<uint64_t, const Type*>, Found> best;
  for (auto& h : hits) for (auto& s : sp) { if ((s.flat != 0) != h.flat || (s.flat == 1 && pts[h.pt].flat)) continue; uint64_t a = h.a - s.off; if (a % s.t->align || a < 0x10000) continue; double q = judge(m, s.t, a); if (q < 1) continue; double near1 = 1 - h.d / pts[h.pt].r; if (h.flat && h.d > pts[h.pt].r * 0.3) continue; Found f; f.t = s.t; f.at = a; f.spot = s.name; f.near_ = pts[h.pt].why; f.dist = h.d; f.near1 = near1; f.score = min(q, 14.0) * 0.35 + near1 * 4 + (h.d < 1e-4 ? 3 : 0) - (h.flat ? 1.5 : 0) + (h.pt == 0 ? 1 : 0); auto& o = best[{a, s.t}]; if (!o.t || f.score > o.score) o = f; }
  for (auto& b : best) out.push_back(b.second); std::sort(out.begin(), out.end(), [](const Found& a, const Found& b) { return a.score > b.score; }); if (out.size() > 400) out.resize(400);
  // an object is far more believable when a std::vector somewhere holds it at a whole index
  std::vector<std::pair<uint64_t, int>> by; for (size_t i = 0; i < out.size(); i++) by.push_back({out[i].at, (int)i}); std::sort(by.begin(), by.end());
  if (!by.empty()) m.scan([&](uint64_t at, const uint8_t* b, size_t n) { const uint64_t* q = (const uint64_t*)b; for (size_t i = 0; i + 2 < n / 8; i++) { uint64_t s = q[i], e = q[i + 1]; if (s < 0x10000 || s > by.back().first || e <= by.front().first || e <= s || q[i + 2] < e || q[i + 2] - s > 1ull << 32) continue; for (auto k = std::lower_bound(by.begin(), by.end(), std::make_pair(s, -1)); k != by.end() && k->first < e; ++k) { Found& f = out[k->second]; if (f.index < 0 && (e - s) % f.t->size == 0 && (f.at - s) % f.t->size == 0) { uint64_t c = (e - s) / f.t->size; bool ok = true; for (uint64_t x = 0; x < min<uint64_t>(c, 4); x++) ok &= judge(m, f.t, s + (c - 1) * x / 3 * f.t->size) >= 0; if (ok) { f.index = (long long)((f.at - s) / f.t->size); f.count = (long long)c; f.score += 5; f.vec = at + i * 8; f.global = m.isImage(f.vec); } } } } });
  for (auto& f : out) if (f.index < 0) { double up = judge(m, f.t, f.at + f.t->size), dn = judge(m, f.t, f.at - f.t->size); if (up > 0.5 || dn > 0.5) f.score += 1; }
  std::sort(out.begin(), out.end(), [](const Found& a, const Found& b) { return a.score > b.score; });
  // a mesh or a cloud of points has something near everywhere, which says little about any one of them
  std::map<uint64_t, int> crowd; for (auto& f : out) if (f.vec) crowd[f.vec]++; for (auto& f : out) if (f.vec && crowd[f.vec] > 6 && f.dist > 1e-3) f.score -= min(6.0, crowd[f.vec] * 0.5);
  // the same type in many separate lists is a template, like the parts of every model: its places are the model's own, not the world's
  std::map<const Type*, std::set<uint64_t>> lists; for (auto& f : out) if (f.vec) lists[f.t].insert(f.vec); for (auto& f : out) if (f.vec && lists[f.t].size() > 3 && f.dist > 1e-4) f.score -= 5;
  std::sort(out.begin(), out.end(), [](const Found& a, const Found& b) { return a.score > b.score; });
  std::vector<Found> keep; for (auto& f : out) { bool dup = false; for (auto& k : keep) dup |= f.at < k.at + k.t->size && k.at < f.at + f.t->size; if (!dup) keep.push_back(f); if (keep.size() >= 12) break; } return keep;
}
// The structs that hold the whole game: big, with lists or text in them, and only one real copy in memory.
static std::vector<Found> findState(Memory& m, const Types& ty) {
  struct Want { const Type* t; std::vector<std::pair<int, bool>> keys; }; std::vector<Want> w; std::vector<Found> out;
  for (auto* t : ty.structs) { if (t->size < 200 || isVec(t)) continue; Str n = lower(t->name); bool named = false; for (const char* k : {"game", "app", "world", "state", "sim", "shop", "level", "run", "save", "persist", "scene", "editor", "career", "match"}) named |= n.find(k) != Str::npos; if ((!named && t->size < 1500) || n.find("def") != Str::npos || n.find("audio") != Str::npos || n.find("render") != Str::npos || n.find("frame") != Str::npos) continue; Want k; k.t = t; for (auto& f : t->f) if (f.dims.empty() && (f.t->k == Type::Vector || f.t->k == Type::String)) k.keys.push_back({f.off, f.t->k == Type::String}); if (!k.keys.empty()) w.push_back(k); }
  std::map<const Type*, Found> best; if (w.empty()) return out;
  m.scan([&](uint64_t at, const uint8_t* b, size_t n) { const uint64_t* q = (const uint64_t*)b; for (size_t i = 0; i + 4 < n / 8; i++) { bool v = q[i] > 0xFFFF && q[i + 1] >= q[i] && q[i + 2] >= q[i + 1] && q[i + 2] < 0x7FFFFFFFFFFFull && q[i + 2] - q[i] < 1ull << 32; bool s = m.gnu ? q[i] == at + i * 8 + 16 : q[i + 3] == 15 && q[i + 2] <= 15; if (!v && !s) continue;
      for (auto& k : w) for (size_t e = 0; e < min<size_t>(3, k.keys.size()); e++) {      // the first few, because an empty vector is all zeros and says nothing
        if (k.keys[e].second ? !s : !v) continue; uint64_t a = at + i * 8 - k.keys[e].first; if (a % k.t->align) continue; if (best.count(k.t) && best[k.t].at == a) continue; double x = judgeBig(m, k.t, a); if (x < 12) continue; auto& f = best[k.t]; f.count++; if (!f.t || x > f.score) { f.t = k.t; f.at = a; f.score = x; } } } });
  for (auto& b : best) out.push_back(b.second); std::sort(out.begin(), out.end(), [](const Found& a, const Found& b) { return a.score > b.score; }); if (out.size() > 4) out.resize(4); return out;
}

// The way from a big struct down to an object inside it: Game.enemies[3].
static bool locate(Memory& m, Types& ty, const Type* t, uint64_t base, const Found& f, Str& path, int depth, int& budget) {
  if (t == f.t && base == f.at) return true; if (depth > 4 || t->k != Type::Struct || --budget < 0) return false;
  for (auto& x : t->f) {
    int n = x.count(); uint64_t a = base + x.off; const Str keep = path; auto in = [&](const Type* e, uint64_t at, const Str& more) { path = keep + "." + x.name + more; if (locate(m, ty, e, at, f, path, depth + 1, budget)) return true; path = keep; return false; };
    if (x.t->k == Type::Struct && f.at >= a && f.at < a + (uint64_t)n * x.t->size) { uint64_t i = (f.at - a) / x.t->size; if (in(x.t, a + i * x.t->size, x.dims.empty() ? "" : fmt("[%llu]", (unsigned long long)i))) return true; }
    if (n > 256) continue; for (int k = 0; k < n; k++) { Str idx = x.dims.empty() ? "" : fmt("[%d]", k);
      if (x.t->k == Type::Vector && x.t->el && x.t->el->size) { uint64_t q[2]; if (!m.read(a + k * 24ull, q, 16) || q[1] < q[0]) continue; const Type* e = x.t->el; uint64_t c = (q[1] - q[0]) / e->size;
        if (e->k == Type::Struct) { if (f.at >= q[0] && f.at < q[1]) { uint64_t i = (f.at - q[0]) / e->size; if (in(e, q[0] + i * e->size, idx + fmt("[%llu]", (unsigned long long)i))) return true; } else for (uint64_t i = 0; i < c && i < 2000 && budget > 0; i++) if (in(e, q[0] + i * e->size, idx + fmt("[%llu]", (unsigned long long)i))) return true; }
        else if (const Type* p = ty.pointee(e)) for (uint64_t i = 0; i < c && i < 2000 && budget > 0; i++) { uint64_t o; if (m.get(q[0] + i * 8, o) && o && in(p, o, idx + fmt("[%llu]", (unsigned long long)i))) return true; } }
      else if (x.t->k == Type::Ptr) if (const Type* p = ty.pointee(x.t)) { uint64_t o; if (m.get(a + k * 8ull, o) && o && in(p, o, idx)) return true; } }
  }
  return false;
}
// An object in a plain array doesn't say what holds it, so try every struct that has such an array around it.
static bool holder(Memory& m, Types& ty, const Found& f, Found& out) {
  double best = 0; std::function<void(const Type*, const Type*, int, int)> go = [&](const Type* top, const Type* t, int off, int depth) {
    for (auto& x : t->f) { if (x.t->k != Type::Struct) continue; if (x.t == f.t) { int n = min(x.count(), 8192); for (int i = 0; i < n; i++) { uint64_t a = f.at - off - x.off - (uint64_t)i * x.t->size; if (a % top->align || a < 0x10000) continue; double q = judgeBig(m, top, a); if (q > best) { best = q; out = Found(); out.t = top; out.at = a; out.score = q; } } } else if (depth < 2 && x.dims.empty()) go(top, x.t, off + x.off, depth + 1); } };
  // the vector's own address says where the struct with that field would start
  if (f.vec) for (auto* t : ty.structs) for (auto& x : t->f) if (x.t->k == Type::Vector && x.t->el == f.t) for (int i = 0; i < min(x.count(), 256); i++) { uint64_t a = f.vec - x.off - i * 24; if (a % t->align || a < 0x10000) continue; double q = judgeBig(m, t, a); if (q > best) { best = q; out = Found(); out.t = t; out.at = a; out.score = q; } }
  if (best > 3) return true;
  double self = judge(m, f.t, f.at); for (auto* t : ty.structs) if (t != f.t && t->size > f.t->size && !isVec(t)) go(t, t, 0, 0); return best > self + 3;
}

// Games keep all their models in one buffer with a table of where each begins. Finding the drawn piece in that table gives its number, and
// the source's own list of names (an enum) turns the number into a name.
static Str modelName(Memory& m, const Types& ty, uint32_t first, uint32_t count) {
  std::vector<uint64_t> hits; m.scan([&](uint64_t at, const uint8_t* b, size_t n) { const uint32_t* q = (const uint32_t*)b; const __m128i want = _mm_set1_epi32((int)count); for (size_t i = 0; i + 5 <= n / 4; i += 4) { int k = _mm_movemask_ps(_mm_castsi128_ps(_mm_cmpeq_epi32(_mm_loadu_si128((const __m128i*)(q + i + 1)), want))); for (int e = 0; k && e < 4; e++) if (k >> e & 1 && q[i + e] == first && hits.size() < 3000) hits.push_back(at + (i + e) * 4); } });
  int bestN = 0, bestI = -1; for (uint64_t a : hits) for (int st = 8; st <= 96; st += 4) {
    auto get = [&](long long k, uint32_t* v) { return m.read(a + k * st, v, 8); }; uint32_t v[2], w[2]; long long lo = 0, hi = 0; uint32_t f = first; while (lo > -4096 && f && get(lo - 1, v) && v[0] <= f && v[0] + v[1] == f && (v[1] || lo > -64)) { lo--; f = v[0]; } if (f) continue; f = first + count; while (hi < 4096 && get(hi + 1, w) && w[0] == f && w[1] && w[1] < 1u << 26) { hi++; f += w[1]; }
    int n = (int)(hi - lo + 1); if (n > bestN) { bestN = n; bestI = (int)-lo; } }
  if (bestI < 0 || bestN < 3) return ""; const Type* e = 0; int score = 0; for (auto& d : ty.done) if (d.second->k == Type::Enum && d.second->names.count(bestI)) { int top = d.second->names.rbegin()->first, s = (top == bestN || top == bestN - 1 ? 4 : top >= bestN - 1 ? 1 : 0); Str l = lower(d.first); if (l.find("mesh") != Str::npos || l.find("model") != Str::npos) s += 5; if (s > score) { score = s; e = d.second.get(); } }
  return e && score >= 3 ? e->names.at(bestI) : fmt("number %d of %d", bestI, bestN);
}

// ---- from a pixel to a shape ----
struct Shape { int draw = -1; uint32_t prim = 0, inst = 0; float z = 0; int img = -1, w = 0, h = 0; std::vector<uint8_t> mask; int x0 = 0, y0 = 0, x1 = 0, y1 = 0, area = 0; std::set<uint32_t> prims; int level = 0; Str summary, detail; };
struct Picture { const Capture* c; double ox, oy, ow, oh, sw, sh; };      // where the game's picture sits in its window
static bool toImage(const Capture& c, const Json& im, double fx, double fy, int fw, int fh, int& x, int& y) {   // window pixel -> picture pixel
  auto& s = c.j["swap"].a; auto& o = c.j["out"].a; double sx = fx / fw * s[0].n, sy = fy / fh * s[1].n; double w = im["w"].n, h = im["h"].n;
  if (w == s[0].n && h == s[1].n) { x = (int)sx; y = (int)sy; } else { x = (int)floor((sx - o[0].n) / o[2].n * w); y = (int)floor((sy - o[1].n) / o[3].n * h); } return x >= 0 && y >= 0 && x < w && y < h;
}
static void toWindow(const Capture& c, const Json& im, double x, double y, int fw, int fh, double& fx, double& fy) { auto& s = c.j["swap"].a; auto& o = c.j["out"].a; double w = im["w"].n, h = im["h"].n; if (w != s[0].n || h != s[1].n) { x = o[0].n + x / w * o[2].n; y = o[1].n + y / h * o[3].n; } fx = x / s[0].n * fw; fy = y / s[1].n * fh; }
struct Verts {                                       // reads the vertices of one draw
  const Capture& c; const Json &d, &p; int kind; long long first = 0, voff = 0; int topo;
  Verts(const Capture& cc, const Json& dd) : c(cc), d(dd), p(cc.j["pipes"].a[(size_t)dd["pipe"].n]), kind((int)dd["kind"].n), topo((int)p["topo"].n) {
    if (kind == 0) first = (long long)d["a"].a[2].n; else if (kind == 1) { first = (long long)d["a"].a[2].n; voff = (int)(uint32_t)d["a"].a[3].n; } else if (d["a"].a[0].n == 1) { auto* q = c.buf((int)d["ind"].a[0].n, (size_t)d["ind"].a[1].n, 20); if (q) { uint32_t v[5]; memcpy(v, q, 20); first = v[2]; if (kind == 3) voff = (int)v[3]; } } }
  bool index(uint32_t prim, int k, uint32_t& o) const { long long i; if (topo == 3) i = prim * 3ll + k; else if (topo == 4) i = prim + (prim & 1 && k < 2 ? 1 - k : k); else if (topo == 5) i = k ? prim + k : 0; else if (topo == 1) i = prim * 2ll + min(k, 1); else if (topo == 2) i = prim + min(k, 1); else if (topo == 0) i = prim; else return false; i += first;
    if (kind & 1) { int t = (int)d["ib"].a[2].n; size_t sz = t == 1 ? 4 : 2; auto* q = c.buf((int)d["ib"].a[0].n, (size_t)d["ib"].a[1].n + (size_t)i * sz, sz); if (!q) return false; uint32_t v = 0; memcpy(&v, q, sz); o = (uint32_t)(v + voff); } else o = (uint32_t)i; return true; }
  int attr(const Json& at, uint32_t vert, uint32_t inst, double* v, bool* perInst = 0) const { for (auto& b : p["binds"].a) if (b.a[0].n == at.a[1].n) { bool r = b.a[2].n == 1; if (perInst) *perInst = r; auto& vb = d["vb"].a[(size_t)at.a[1].n]; auto* q = c.buf((int)vb.a[0].n, (size_t)(vb.a[1].n + b.a[1].n * (r ? inst : vert) + at.a[3].n), 1); if (!q || !c.buf((int)vb.a[0].n, (size_t)(vb.a[1].n + b.a[1].n * (r ? inst : vert) + at.a[3].n), 4)) return 0; return readAttr((uint32_t)at.a[2].n, q, v); } return 0; }
  const Json* pos() const { const Json* best = 0; for (auto& a : p["attrs"].a) { int f = (int)a.a[2].n; if (f != VK_FORMAT_R32G32_SFLOAT && f != VK_FORMAT_R32G32B32_SFLOAT && f != VK_FORMAT_R32G32B32A32_SFLOAT && f != VK_FORMAT_R16G16B16A16_SFLOAT && f != VK_FORMAT_R16G16_SFLOAT) continue; bool vr = false; for (auto& b : p["binds"].a) if (b.a[0].n == a.a[1].n) vr = b.a[2].n == 0; if (vr && (!best || a.a[0].n < best->a[0].n)) best = &a; } return best; }
};
static bool hitTest(const Capture& c, double fx, double fy, int fw, int fh, bool world, Shape& s) {
  s = Shape(); auto& im = c.j["images"].a; for (size_t i = 0; i < im.size(); i++) { if ((im[i]["world"].n != 0) != world) continue; int x, y; if (!toImage(c, im[i], fx, fy, fw, fh, x, y)) continue; auto* p = c.image(im[i]); if (!p) continue; p += ((size_t)y * (int)im[i]["w"].n + x) * 4; if (p[0] && (int)p[0] - 1 > s.draw) { s.draw = (int)p[0] - 1; s.prim = p[1]; s.inst = p[2]; memcpy(&s.z, p + 3, 4); s.img = (int)i; } }
  if (s.draw >= (int)c.j["draws"].a.size()) s.draw = -1; return s.draw >= 0;
}
static bool inTri(const double* q, double x, double y) { double a = (q[2] - q[0]) * (y - q[1]) - (q[3] - q[1]) * (x - q[0]), b = (q[4] - q[2]) * (y - q[3]) - (q[5] - q[3]) * (x - q[2]), c = (q[0] - q[4]) * (y - q[5]) - (q[1] - q[5]) * (x - q[4]); return (a >= 0 && b >= 0 && c >= 0) || (a <= 0 && b <= 0 && c <= 0); }
static bool triXY(const Verts& v, const Json& pa, uint32_t t, double* q) { for (int k = 0; k < 3; k++) { uint32_t i; double p[4]; if (!v.index(t, k, i) || v.attr(pa, i, 0, p) < 2) return false; q[k * 2] = p[0]; q[k * 2 + 1] = p[1]; } return true; }
// Flat games put everything in one draw, back to front, so the top picture hides what's under it. The corner positions are all there though:
// work out how they map to pixels, then list what else lies under the click.
static std::vector<std::shared_ptr<Shape>> under(const Capture& c, const Shape& top, int x, int y) {
  std::vector<std::shared_ptr<Shape>> o; const Json& d = c.j["draws"].a[top.draw]; Verts v(c, d); const Json* pa = v.pos(); if (!pa || v.topo != 3 || v.kind > 1 || d["a"].a[1].n > 1 || v.p["depth"].n) return o; for (auto& b : v.p["binds"].a) if (b.a[2].n == 1) return o;
  const Json& im = c.j["images"].a[top.img]; int w = (int)im["w"].n, h = (int)im["h"].n; auto* px = c.image(im); std::vector<std::pair<double, double>> res = {{w, h}}; { const Str& s = d["push"].s; std::vector<float> f; for (size_t i = 0; i + 8 <= s.size(); i += 8) { uint32_t u = 0; for (int k = 3; k >= 0; k--) u = u << 8 | (uint32_t)strtoul(s.substr(i + k * 2, 2).c_str(), 0, 16); float q; memcpy(&q, &u, 4); f.push_back(q); } for (size_t i = 0; i + 1 < f.size(); i++) if (f[i] > 60 && f[i] < 9000 && f[i + 1] > 60 && f[i + 1] < 9000) res.push_back({f[i], f[i + 1]}); }
  struct Map { double sx, ox, sy, oy; } best = {}; double got = 0; std::vector<Map> maps = {{1.0 / w, 0, 1.0 / h, 0}, {2.0 / w, -1, 2.0 / h, -1}, {2.0 / w, -1, -2.0 / h, 1}}; for (auto& r : res) maps.push_back({r.first / w, 0, r.second / h, 0});
  for (auto& m : maps) { int n = 0, in = 0; for (int j = 0; j < 24; j++) for (int i = 0; i < 24; i++) { int X = (int)((i + 0.5) * w / 24), Y = (int)((j + 0.5) * h / 24); auto* p = px + ((size_t)Y * w + X) * 4; double q[6]; if ((int)p[0] != top.draw + 1 || !triXY(v, *pa, p[1], q)) continue; n++; in += inTri(q, (X + 0.5) * m.sx + m.ox, (Y + 0.5) * m.sy + m.oy); } if (n > 3 && in > n * 0.9 && in > got) { got = in; best = m; } }
  if (!got) return o; double cx = (x + 0.5) * best.sx + best.ox, cy = (y + 0.5) * best.sy + best.oy; std::set<uint32_t> used(top.prims.begin(), top.prims.end()); double q[6], r[6];
  for (int64_t t = (int64_t)top.prim - 1; t >= 0 && o.size() < 5 && t > (int64_t)top.prim - 400000; t--) {
    if (used.count((uint32_t)t) || !triXY(v, *pa, (uint32_t)t, q) || !inTri(q, cx, cy) || fabs((q[2] - q[0]) * (q[5] - q[1]) - (q[3] - q[1]) * (q[4] - q[0])) < 1e-9) continue;
    auto s = std::make_shared<Shape>(); s->draw = top.draw; s->prim = (uint32_t)t; s->img = top.img; s->w = w; s->h = h; s->mask.assign((size_t)w * h, 0); s->x0 = w; s->y0 = h; s->x1 = s->y1 = -1; s->prims.insert((uint32_t)t);
    std::set<std::pair<float, float>> corner; auto addC = [&](const double* k) { for (int e = 0; e < 3; e++) corner.insert({(float)k[e * 2], (float)k[e * 2 + 1]}); }; addC(q);
    for (int dir : {-1, 1}) for (int64_t u = t + dir, miss = 0; u >= 0 && miss < 8 && u < t + 4000 && u > t - 4000; u += dir) { if (!triXY(v, *pa, (uint32_t)u, r)) break; int share = 0; for (int e = 0; e < 3; e++) share += (int)corner.count({(float)r[e * 2], (float)r[e * 2 + 1]}); if (share) { s->prims.insert((uint32_t)u); addC(r); miss = 0; } else miss++; }
    for (uint32_t u : s->prims) { used.insert(u); if (!triXY(v, *pa, u, r)) continue; auto X = [&](double a) { return (a - best.ox) / best.sx; }; auto Y = [&](double a) { return (a - best.oy) / best.sy; }; double xs[3] = {X(r[0]), X(r[2]), X(r[4])}, ys[3] = {Y(r[1]), Y(r[3]), Y(r[5])}; int x0 = (int)max(0.0, floor(min(xs[0], min(xs[1], xs[2])))), x1 = (int)min(w - 1.0, ceil(max(xs[0], max(xs[1], xs[2])))), y0 = (int)max(0.0, floor(min(ys[0], min(ys[1], ys[2])))), y1 = (int)min(h - 1.0, ceil(max(ys[0], max(ys[1], ys[2]))));
      for (int j = y0; j <= y1; j++) for (int i = x0; i <= x1; i++) if (!s->mask[(size_t)j * w + i] && inTri(r, (i + 0.5) * best.sx + best.ox, (j + 0.5) * best.sy + best.oy)) { s->mask[(size_t)j * w + i] = 1; s->area++; s->x0 = min(s->x0, i); s->x1 = max(s->x1, i); s->y0 = min(s->y0, j); s->y1 = max(s->y1, j); } }
    if (s->area > 1) o.push_back(s);
  }
  return o;
}
// level 0: the connected shape (or the whole copy, when the game draws copies); 1: a run of shapes side by side, like a line of text; 2: everything in the draw
static void growShape(const Capture& c, Shape& s, int level) {
  s.level = level; const Json& d = c.j["draws"].a[s.draw]; Verts v(c, d); const Json& im = c.j["images"].a[s.img]; s.w = (int)im["w"].n; s.h = (int)im["h"].n; auto* px = c.image(im); size_t n = (size_t)s.w * s.h; s.mask.assign(n, 0); s.prims.clear(); bool copies = v.kind < 2 ? d["a"].a[1].n > 1 : false; if (!copies) { bool r = false; for (auto& b : v.p["binds"].a) r |= b.a[2].n == 1; copies = r; }
  const Json* pa = v.pos(); bool byPrim = level < 2 && !copies && pa && (v.topo == 3 || v.topo == 4);
  if (byPrim) {
    // triangles that share a corner position belong together
    std::set<uint32_t> seen; for (size_t i = 0; i < n; i++) if ((int)px[i * 4] == s.draw + 1) seen.insert(px[i * 4 + 1]); uint32_t lo = s.prim > 60000 ? s.prim - 60000 : 0, hi = s.prim + 60000; struct Key { float a[3]; bool operator<(const Key& o) const { return memcmp(a, o.a, 12) < 0; } }; std::map<Key, int> corner; std::vector<int> up; std::vector<uint32_t> ids; std::vector<double> box; auto root = [&](int i) { while (up[i] != i) i = up[i] = up[up[i]]; return i; };
    for (uint32_t t : seen) { if (t < lo || t > hi) continue; for (uint32_t u : {t, t ^ 1u}) { if (u != t && (seen.count(u) || v.topo != 3)) continue; int me = (int)up.size(); double bb[4] = {1e30, 1e30, -1e30, -1e30}; Key ks[3]; bool ok = true; for (int k = 0; k < 3 && ok; k++) { uint32_t ix; double q[4] = {}; ok = v.index(u, k, ix) && v.attr(*pa, ix, 0, q) >= 2; ks[k] = {{(float)q[0], (float)q[1], (float)q[2]}}; bb[0] = min(bb[0], q[0]); bb[1] = min(bb[1], q[1]); bb[2] = max(bb[2], q[0]); bb[3] = max(bb[3], q[1]); } if (!ok) continue; up.push_back(me); ids.push_back(u); box.insert(box.end(), bb, bb + 4); for (auto& k : ks) { auto i = corner.find(k); if (i == corner.end()) corner[k] = me; else up[root(me)] = root(i->second); } } }
    int mine = -1; for (size_t i = 0; i < ids.size(); i++) if (ids[i] == s.prim) mine = root((int)i);
    if (mine >= 0) {
      std::set<int> in = {mine}; if (level == 1) { std::map<int, std::vector<double>> bb; for (size_t i = 0; i < ids.size(); i++) { int r = root((int)i); auto& b = bb[r]; if (b.empty()) b = {1e30, 1e30, -1e30, -1e30}; for (int k = 0; k < 2; k++) { b[k] = min(b[k], box[i * 4 + k]); b[k + 2] = max(b[k + 2], box[i * 4 + k + 2]); } } bool more = true; double hh = bb[mine][3] - bb[mine][1]; while (more) { more = false; for (auto& b : bb) if (!in.count(b.first)) for (int k : in) { auto &p = bb[k], &q = b.second; double h2 = q[3] - q[1]; if (h2 < hh * 2.2 && q[3] > p[1] && q[1] < p[3] && q[0] - p[2] < hh * 1.1 && p[0] - q[2] < hh * 1.1) { in.insert(b.first); more = true; break; } } } }
      for (size_t i = 0; i < ids.size(); i++) if (in.count(root((int)i))) s.prims.insert(ids[i]); }
    if (s.prims.empty()) s.prims.insert(s.prim);
  }
  s.x0 = s.w; s.y0 = s.h; s.x1 = s.y1 = -1; s.area = 0;
  for (int y = 0; y < s.h; y++) for (int x = 0; x < s.w; x++) { size_t i = (size_t)y * s.w + x; auto* p = px + i * 4; if ((int)p[0] != s.draw + 1 || (byPrim ? !s.prims.count(p[1]) : level < 2 && copies && p[2] != s.inst)) continue; s.mask[i] = 1; s.area++; s.x0 = min(s.x0, x); s.x1 = max(s.x1, x); s.y0 = min(s.y0, y); s.y1 = max(s.y1, y); }
}

// ---- putting it into words ----
static Str shaderName(const Source& src, const Str& h) { auto i = src.shaders.find(h); return i == src.shaders.end() ? "" : i->second; }
static void describe(const Capture& c, const Source& src, Shape& s, std::vector<Pt>& pts, std::set<int>& strides) {
  const Json& d = c.j["draws"].a[s.draw]; Verts v(c, d); Str vs = shaderName(src, v.p["vs"].s), fs = shaderName(src, v.p["fs"].s), o; std::map<int, Str> in; std::vector<PushVar> pv; if (auto* t = vs.empty() ? 0 : src.text("shaders/" + vs)) { in = glslInputs(*t); pv = glslPush(*t); }
  static const char* tn[] = {"points", "lines", "line strip", "triangles", "triangle strip", "triangle fan"}; auto& a = d["a"].a; o += "Draw " + std::to_string(s.draw + 1) + " of " + std::to_string(c.j["draws"].a.size()) + " in the frame" + (vs.empty() ? "" : ", shaders " + vs + " and " + (fs.empty() ? "?" : fs)) + "\n";
  o += fmt("  %s, %s, drawn into a %dx%d picture", v.topo < 6 ? tn[v.topo] : "shape", v.kind < 2 ? fmt("%.0f %s, %.0f copies", a[0].n, v.kind ? "indices" : "vertices", a[1].n).c_str() : "size read from a GPU buffer", (int)d["w"].n, (int)d["h"].n) + "\n"; o += fmt("  Clicked triangle %u, copy %u, depth %g", s.prim, s.inst, s.z) + "\n";
  std::vector<std::pair<Str, std::vector<double>>> inst; for (auto& p : c.j["pipes"].a) for (auto& b : p["binds"].a) strides.insert((int)b.a[1].n);
  uint32_t ix[3]; bool have = v.index(s.prim, 0, ix[0]) && v.index(s.prim, 1, ix[1]) && v.index(s.prim, 2, ix[2]); Str vt, it;
  for (auto& at : v.p["attrs"].a) { int loc = (int)at.a[0].n; Str nm = in.count(loc) ? in[loc] : "input " + std::to_string(loc); bool per = false; double q[4]; int n = v.attr(at, have ? ix[0] : 0, s.inst, q, &per); if (!n) continue; if (per) { it += "    " + nm + " = " + vec(q, n) + "\n"; inst.push_back({nm, std::vector<double>(q, q + n)}); } else if (have) { vt += "    " + nm + " = " + vec(q, n); for (int k = 1; k < 3; k++) { n = v.attr(at, ix[k], s.inst, q); vt += "  " + vec(q, n); } vt += "\n"; } }
  if (!it.empty()) o += "  This copy's data:\n" + it; if (!vt.empty()) o += "  The triangle's three corners:\n" + vt;
  // the shape's own box, in the coordinates the game gave the GPU
  const Json* pa = v.pos(); double lo[3] = {1e30, 1e30, 1e30}, hi[3] = {-1e30, -1e30, -1e30}; int pn = 0; auto eat = [&](uint32_t t) { for (int k = 0; k < 3; k++) { uint32_t i; double q[4] = {}; if (!v.index(t, k, i) || !(pn = max(pn, v.attr(*pa, i, s.inst, q)))) return; for (int e = 0; e < 3; e++) { lo[e] = min(lo[e], q[e]); hi[e] = max(hi[e], q[e]); } } };
  if (pa) { if (!s.prims.empty()) for (uint32_t t : s.prims) eat(t); else if (v.kind < 2 && inst.size()) { uint32_t cnt = (uint32_t)min(60000.0, a[0].n / (v.topo == 3 ? 3 : 1)); for (uint32_t t = 0; t < cnt; t++) eat(t); } }
  bool box = lo[0] <= hi[0]; if (box) o += "  Shape spans " + vec(lo, min(pn, 3)) + " to " + vec(hi, min(pn, 3)) + (s.prims.empty() ? "" : fmt(", %d triangles in view", (int)s.prims.size())) + "\n";
  std::vector<uint8_t> pb; { const Str& h = d["push"].s; for (size_t i = 0; i + 1 < h.size(); i += 2) pb.push_back((uint8_t)strtoul(h.substr(i, 2).c_str(), 0, 16)); } std::vector<std::pair<Str, std::vector<double>>> off, whole;
  auto pf = [&](int at, bool in_) { if (at + 4 > (int)pb.size()) return 0.0; if (in_) { int x; memcpy(&x, &pb[at], 4); return (double)x; } float x; memcpy(&x, &pb[at], 4); return (double)x; };
  if (!pv.empty()) { o += "  Settings for the whole draw:\n"; for (auto& p : pv) { if (p.off + p.n * 4 > (int)pb.size()) break; double q[16]; bool ii = p.type[0] == 'i' || p.type[0] == 'u'; for (int k = 0; k < p.n; k++) q[k] = pf(p.off + k * 4, ii); if (p.n == 16) { bool proj = q[3] || q[7] || q[11]; for (int k = 0; k < 4; k++) { if (!proj) whole.push_back({p.name, std::vector<double>(q + k * 4, q + k * 4 + 4)}); o += (k ? Str(p.name.size() + 7, ' ') : "    " + p.name + " = ") + vec(q + k * 4, 4) + "\n"; } } else { o += "    " + p.name + " = " + vec(q, p.n) + "\n"; if (p.n >= 3 && !ii) { off.push_back({p.name, {q[0], q[1], q[2]}}); whole.push_back({p.name, std::vector<double>(q, q + p.n)}); } } } }
  // data the vertex shader pulls out of storage buffers by copy number
  for (auto& st : v.p["strides"].a) for (auto& b : d["bufs"].a) if (b.a[0].n == st.a[0].n && b.a[1].n == st.a[1].n) { int sz = (int)st.a[2].n; auto* q = c.buf((int)b.a[2].n, (size_t)(b.a[3].n + (double)sz * s.inst), sz); if (!q || sz > 512) continue; strides.insert(sz); const Type* like = 0; for (auto* t : src.types.structs) if (t->fits && t->size == sz && (lower(t->name).find("inst") != Str::npos || (!like && lower(t->file).find("render") != Str::npos))) { like = t; if (lower(t->name).find("inst") != Str::npos) break; }
    o += fmt("  Entry %u of storage buffer (set %d, binding %d), %d bytes", s.inst, (int)st.a[0].n, (int)st.a[1].n, sz); if (like) { o += ", " + like->name + " in " + like->file; for (auto& f : like->f) { o += "\n    " + f.name + " = "; int n = f.count() * f.t->size / 4; bool fl = f.t->k == Type::F32 || isVec(f.t); for (int k = 0; k < min(n, 16); k++) { float x; uint32_t u; memcpy(&x, q + f.off + k * 4, 4); memcpy(&u, q + f.off + k * 4, 4); o += (k ? ", " : "") + (fl ? num(x) : fmt("%d", (int)u)); } } } o += like ? "\n  The same as plain numbers:\n    " : ":\n    "; std::vector<double> f; for (int k = 0; k + 4 <= sz; k += 4) { float x; uint32_t u; memcpy(&x, q + k, 4); memcpy(&u, q + k, 4); bool fl = u == 0 || (fabsf(x) > 1e-6f && fabsf(x) < 1e8f); o += (k ? ", " : "") + (fl ? num(x) : fmt("0x%X", u)); f.push_back(fl ? x : 0); } o += "\n"; for (size_t k = 0; k + 3 < f.size(); k += 4) inst.push_back({fmt("entry+%d", (int)k * 4), {f[k], f[k + 1], f[k + 2], f[k + 3]}}); }
  // where in the game's world could that be?
  auto add = [&](double x, double y, double z, double r, const Str& why, bool flat) { if (!(fabs(x) + fabs(y) + fabs(z) > 1e-6) || !(fabs(x) < 1e7 && fabs(y) < 1e7 && fabs(z) < 1e7)) return; for (auto& p : pts) if (fabs(p.p[0] - x) + fabs(p.p[1] - y) + fabs(p.p[2] - z) < 1e-6) return; if (pts.size() < 24) pts.push_back({{x, y, z}, r, why, flat}); };
  struct Base { double p[3]; double r; Str why; bool flat; }; std::vector<Base> bs; double ext = box ? max(hi[0] - lo[0], max(hi[1] - lo[1], pn >= 3 ? hi[2] - lo[2] : 0)) : 1;
  // a position hidden in a matrix, by rows or by columns, or a plain one; either from this copy's data or from the draw's settings
  auto dig = [&](const std::vector<std::pair<Str, std::vector<double>>>& in, const Str& who) {
    for (size_t i = 0; i + 2 < in.size(); i++) if (in[i].second.size() == 4 && in[i + 1].second.size() == 4 && in[i + 2].second.size() == 4) {
      auto &A = in[i].second, &B = in[i + 1].second, &C = in[i + 2].second; double sc = 0, pos[3] = {A[3], B[3], C[3]}; for (int k = 0; k < 3; k++) sc = max(sc, sqrt(A[k] * A[k] + B[k] * B[k] + C[k] * C[k])); if (i + 3 < in.size() && in[i + 3].second.size() == 4 && in[i + 3].second[3] == 1 && !A[3] && !B[3] && !C[3]) for (int k = 0; k < 3; k++) pos[k] = in[i + 3].second[k];
      if (fabs(pos[0]) + fabs(pos[1]) + fabs(pos[2]) > 1e-3 && sc > 1e-6 && sc < 1e4) { bs.push_back({{pos[0], pos[1], pos[2]}, max(0.05, min(50.0, sc * ext * 1.2)), who + "'s position (" + in[i].first + ")", false}); return; } }
    int n = 0; for (auto& e : in) if (e.second.size() >= 3 && n < 4) { Str l = lower(e.first); if (l.find("col") != Str::npos || l.find("tint") != Str::npos || l.find("nrm") != Str::npos || l.find("sun") != Str::npos || l.find("res") != Str::npos || l.find("fog") != Str::npos || l == "c" || l == "n") continue; double r = e.second.size() == 4 && e.second[3] > 0 && e.second[3] < 100 ? e.second[3] * 1.5 : 1; bs.push_back({{e.second[0], e.second[1], e.second[2]}, max(0.05, r), who + "'s " + e.first, false}); n++; } };
  if (!inst.empty()) dig(inst, "the copy"); else if (box && pn >= 3) { double r = max(0.05, min(30.0, 0.75 * sqrt(pow(hi[0] - lo[0], 2) + pow(hi[1] - lo[1], 2) + pow(hi[2] - lo[2], 2)))); double m[3]; for (int k = 0; k < 3; k++) m[k] = (lo[k] + hi[k]) / 2; bs.push_back({{m[0], m[1], m[2]}, r, "the middle of the shape", false}); bs.push_back({{m[0], lo[1], m[2]}, r, "the foot of the shape", false}); }
  else if (box && pn == 2) { double r = max(1e-3, 0.5 * max(hi[0] - lo[0], hi[1] - lo[1])); bs.push_back({{(lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2, 0}, r, "the middle of the shape", true}); bs.push_back({{lo[0], lo[1], 0}, r * 0.3, "the corner of the shape", true}); }
  if (inst.empty() && pn != 2) dig(whole, "the draw");
  // menus and such are drawn on top without depth; nothing in the world stands where they are
  bool deep = false; for (auto& p : c.j["pipes"].a) deep |= p["depth"].n != 0; if (deep && !v.p["depth"].n && inst.empty()) bs.clear();
  for (auto& b : bs) add(b.p[0], b.p[1], b.p[2], b.r, b.why, b.flat); for (auto& f : off) { Str l = lower(f.first); if (l.find("cam") != Str::npos || l.find("eye") != Str::npos || l.find("org") != Str::npos || l.find("pos") != Str::npos) for (auto& b : bs) if (!b.flat) add(b.p[0] + f.second[0], b.p[1] + f.second[1], b.p[2] + f.second[2], b.r, b.why + " + " + f.first, false); }
  s.detail = o; s.summary = vs.empty() ? fmt("draw %d", s.draw + 1) : fs.substr(0, fs.find('.')) + fmt(" shader, draw %d", s.draw + 1) + (inst.empty() ? "" : fmt(", copy %u", s.inst));
}
static Str vectorNames(const Types& ty, const Found& f, bool onlyGlobal = false) {
  std::set<Str> n; const Type* t = f.t; auto holds = [&](const Str& d) { size_t a = d.find("vector<"); return a != Str::npos && trim(d.substr(a + 7, d.rfind('>') - a - 7)) == t->name; };
  if (f.vec) { if (f.global) for (auto& g : ty.globals) if (holds(g.type)) n.insert(g.name); if (n.empty() && !onlyGlobal) for (auto* s : ty.structs) for (auto& x : s->f) if (x.t->k == Type::Vector && x.t->el == t) n.insert(s->name + "." + x.name); }
  else for (auto& g : ty.globals) if (g.type == t->name) n.insert(g.name);
  Str o; for (auto& x : n) o += (o.empty() ? "" : " or ") + x; return n.size() > 3 ? "" : o;
}
static Str describeObject(Memory& m, const Types& ty, const Found& f, Str* brief) {
  Str list = f.path.empty() ? vectorNames(ty, f) : "", o = f.t->name + (f.path.empty() ? "" : ", " + f.path) + (f.index >= 0 ? fmt(" number %lld of %lld", f.index, f.count) + (list.empty() ? "" : " in " + list) : list.empty() ? "" : ", in " + list) + fmt(", at 0x%llX\n", (unsigned long long)f.at); o += "  Its " + f.spot + " is " + num(f.dist) + " from " + f.near_ + "\n  Defined in " + f.t->file + ":" + std::to_string(f.t->line) + "\n  " + show(m, f.t, f.at, 2, 0, 4) + "\n  In the source:\n"; Str src = f.t->text; if (src.size() > 1500) src = src.substr(0, 1500) + " ..."; o += "    " + replaceAll(replaceAll(src, "\r", ""), "\n", "\n    ") + "\n";
  if (brief) { *brief = f.t->name + (!f.path.empty() ? " " + f.path : f.index >= 0 ? " " + (list.empty() ? "#" : list + "[") + std::to_string(f.index) + (list.empty() ? "" : "]") : list.empty() ? "" : " " + list) + (f.t->size > 400 ? ", its " + f.spot : ""); int n = 0; for (auto& x : f.t->f) if (n < 6 && x.dims.empty() && (x.t->scalar() || x.t->k == Type::String || isVec(x.t)) && x.t->k != Type::Ptr) { *brief += (n ? ", " : " { ") + x.name + " " + one(m, x.t, f.at + x.off, 0, 0, 0); n++; } if (n) *brief += " }"; if (f.dist > 0.02) *brief += " (its place is " + num(floor(f.dist * 100 + 0.5) / 100) + " away from the shape)"; } return o;
}
