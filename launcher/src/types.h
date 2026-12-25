// Reads struct definitions out of a game's C++ source and works out where each field sits in memory, so raw bytes from
// the running game can be shown under the names they have in the code. It isn't a compiler: a struct with anything it
// can't size for certain is left out rather than guessed.
#pragma once
#include "base.h"

struct Type;
struct Field { Str name; int off = 0; const Type* t = 0; std::vector<int> dims; int count() const { int n = 1; for (int d : dims) n *= d; return n; } };
struct Type {
  enum K { Bad, Bool, I8, U8, I16, U16, I32, U32, I64, U64, F32, F64, Char, Enum, Ptr, CStr, String, Vector, Opaque, Struct } k = Bad;
  Str name; int size = 0, align = 1; const Type* el = 0; std::vector<Field> f; std::map<int, Str> names; Str file, text; int line = 0; bool fits = true;
  bool scalar() const { return k != Struct && k != Vector && k != String && k != Opaque && k != Bad; }
};
struct Types {
  struct Raw { Str body, base, file, text; int line; int state = 0; };
  std::map<Str, Raw> raw; std::map<Str, Str> alias, consts; std::map<Str, std::unique_ptr<Type>> done; std::vector<std::unique_ptr<Type>> made; std::map<Str, std::pair<const Type*, Str>> enums; bool gnu = false;
  struct Global { Str name, type; int n; }; std::vector<Global> globals; Str scope;      // scope: whose fields are being laid out, so its own nested types are found first
  std::vector<const Type*> structs;       // everything that could be laid out

  static bool idc(char c) { return isalnum((unsigned char)c) || c == '_'; }
  static size_t match(const Str& s, size_t i, char a, char b) { int d = 0; for (; i < s.size(); i++) { if (s[i] == a) d++; else if (s[i] == b && !--d) return i; } return Str::npos; }
  // comments, strings and preprocessor lines become spaces; everything else keeps its place
  static Str clean(const Str& s, std::map<Str, Str>& defs) {
    Str o = s; size_t i = 0, n = s.size(); bool start = true;
    while (i < n) {
      if (s[i] == '/' && i + 1 < n && s[i + 1] == '/') { while (i < n && s[i] != '\n') o[i++] = ' '; }
      else if (s[i] == '/' && i + 1 < n && s[i + 1] == '*') { while (i < n && !(s[i] == '*' && i + 1 < n && s[i + 1] == '/')) { if (s[i] != '\n') o[i] = ' '; i++; } for (int k = 0; k < 2 && i < n; k++) o[i++] = ' '; }
      else if (s[i] == 'R' && i + 1 < n && s[i + 1] == '"' && (!i || !idc(s[i - 1]))) { size_t p = s.find('(', i); if (p == Str::npos) break; Str e = ")" + s.substr(i + 2, p - i - 2) + "\""; size_t q = s.find(e, p); if (q == Str::npos) break; for (; i < q + e.size(); i++) if (s[i] != '\n') o[i] = ' '; }
      else if (s[i] == '"' || (s[i] == '\'' && (!i || !isalnum((unsigned char)s[i - 1])))) { char q = s[i]; o[i++] = ' '; while (i < n && s[i] != q && s[i] != '\n') { if (s[i] == '\\' && i + 1 < n) o[i++] = ' '; o[i++] = ' '; } if (i < n && s[i] == q) o[i++] = ' '; }
      else if (s[i] == '#' && start) { size_t b = i; while (i < n && (s[i] != '\n' || (i && s[i - 1] == '\\'))) { if (s[i] != '\n') o[i] = ' '; i++; } char nm[128], v[128]; if (sscanf(s.substr(b, min<size_t>(i - b, 250)).c_str(), "#define %127[A-Za-z0-9_] %127[^\n/]", nm, v) == 2) defs[nm] = trim(v); }
      else { if (s[i] == '\n') start = true; else if (s[i] != ' ' && s[i] != '\t' && s[i] != '\r') start = false; i++; }
    }
    return o;
  }
  void addSource(const Str& file, const Str& src) {
    Str s = clean(src, consts); std::vector<size_t> nl; for (size_t i = 0; i < s.size(); i++) if (s[i] == '\n') nl.push_back(i);
    auto line = [&](size_t p) { return (int)(std::lower_bound(nl.begin(), nl.end(), p) - nl.begin()) + 1; };
    std::vector<std::pair<size_t, Str>> in; auto full = [&](size_t at, const Str& n) { while (!in.empty() && in.back().first < at) in.pop_back(); return in.empty() ? n : in.back().second + "::" + n; };
    for (size_t i = 0; i < s.size();) {
      if (!idc(s[i])) { i++; continue; } size_t b = i; while (i < s.size() && idc(s[i])) i++; Str w = s.substr(b, i - b);
      if (w == "struct" || w == "class") {
        size_t p = i; while (p < s.size() && isspace((unsigned char)s[p])) p++; if (!s.compare(p, 7, "alignas")) { p = match(s, p, '(', ')'); if (p == Str::npos) return; p++; while (p < s.size() && isspace((unsigned char)s[p])) p++; }
        size_t q = p; while (q < s.size() && idc(s[q])) q++; Str nm = s.substr(p, q - p); size_t br = s.find_first_of("{;(),>*&=", q); if (nm.empty() || br == Str::npos || s[br] != '{') continue;
        size_t e = match(s, br, '{', '}'); if (e == Str::npos) return; Str head = s.substr(q, br - q); size_t c = head.find(':'); Str key = full(b, nm); if (raw.count(key)) { i = br + 1; continue; } in.push_back({e, key});
        Raw r; r.body = s.substr(br + 1, e - br - 1); if (c != Str::npos) { r.base = trim(head.substr(c + 1)); if (startsWith(r.base, "public ")) r.base = trim(r.base.substr(7)); } r.file = file; r.line = line(b); size_t te = src.find('\n', e); r.text = src.substr(b, min<size_t>((te == Str::npos ? src.size() : te) - b, 3000)); raw[key] = r; if (key != nm && !raw.count(nm)) raw[nm] = r; i = br + 1;
      } else if (w == "enum") {
        size_t br = s.find_first_of("{;", i); if (br == Str::npos || s[br] != '{') continue; size_t e = s.find('}', br); if (e == Str::npos) return; Str head = s.substr(i, br - i); size_t c = head.find(':'); Str under = c == Str::npos ? "" : trim(head.substr(c + 1)); head = trim(head.substr(0, c)); if (startsWith(head, "class ")) head = trim(head.substr(6)); if (startsWith(head, "struct ")) head = trim(head.substr(7));
        auto t = std::unique_ptr<Type>(new Type); t->k = Type::Enum; t->name = head; t->size = t->align = under == "u8" || under == "uint8_t" || under == "unsigned char" || under == "char" || under == "signed char" ? 1 : under == "u16" || under == "uint16_t" || under == "short" ? 2 : 4; long long v = 0; Str body = s.substr(br + 1, e - br - 1);
        for (size_t a = 0; a < body.size();) { size_t z = body.find(',', a); if (z == Str::npos) z = body.size(); Str one = body.substr(a, z - a); a = z + 1; size_t eq = one.find('='); Str nm = trim(one.substr(0, eq)); if (nm.empty()) continue; if (eq != Str::npos) { long long x; if (!eval(one.substr(eq + 1), x)) x = v; v = x; } t->names[(int)v] = nm; consts[nm] = std::to_string(v); v++; }
        if (!head.empty()) { Str key = full(b, head); if (key != head && !done.count(head)) done[head].reset(new Type(*t)); if (!done.count(key)) done[key] = std::move(t); } i = e + 1;
      } else if (w == "typedef" || w == "using") {
        size_t e = s.find(';', i); if (e == Str::npos) return; Str d = trim(s.substr(i, e - i)); if (d.find_first_of("{(") != Str::npos) continue;
        if (w == "using") { size_t q = d.find('='); if (q != Str::npos) alias[trim(d.substr(0, q))] = trim(d.substr(q + 1)); } else { size_t q = d.size(); while (q && idc(d[q - 1])) q--; if (q) for (Str rest = d; !rest.empty();) { alias[trim(d.substr(q))] = trim(d.substr(0, q)); break; } }
        i = e + 1;
      } else if (w == "static" || w == "extern" || w == "inline") {      // static std::vector<Proj> g_proj;
        full(b, ""); if (!in.empty()) continue; size_t e = s.find_first_of(";({=", i); if (e == Str::npos) return; if (s[e] == '(' || e - i > 200) continue; Str d = trim(s.substr(i, e - i)); if (startsWith(d, "const") || startsWith(d, "struct ")) continue; int an = 0; size_t q = 0; for (; q < d.size(); q++) { if (d[q] == '<') an++; if (d[q] == '>') an--; if ((d[q] == ' ' || d[q] == '\n') && !an) break; }
        Str ty = d.substr(0, q), rest = q < d.size() ? d.substr(q) : ""; for (size_t a = 0; a < rest.size();) { size_t z = rest.find(',', a); if (z == Str::npos) z = rest.size(); Str one = trim(rest.substr(a, z - a)); a = z + 1; size_t br = one.find('['); long long n = 1; if (br != Str::npos) { size_t cb = one.find(']', br); if (cb == Str::npos || !eval(one.substr(br + 1, cb - br - 1), n)) n = 0; one = trim(one.substr(0, br)); } if (!one.empty() && std::all_of(one.begin(), one.end(), idc) && globals.size() < 5000) globals.push_back({one, ty, (int)n}); }
      } else if (w == "const" || w == "constexpr") {       // static const int N = 8, M = 4;
        size_t e = s.find_first_of(";{(", i); if (e == Str::npos || s[e] != ';') continue; Str d = s.substr(i, e - i); size_t a = d.find('='); if (a == Str::npos || d.find('[') != Str::npos || a > 80) continue; size_t c = 0;
        while (c < d.size()) { size_t z = d.find(',', c); if (z == Str::npos) z = d.size(); Str one = d.substr(c, z - c); c = z + 1; size_t q = one.find('='); if (q == Str::npos) continue; Str l = trim(one.substr(0, q)); size_t k = l.size(); while (k && idc(l[k - 1])) k--; if (!consts.count(l.substr(k))) consts[l.substr(k)] = trim(one.substr(q + 1)); }
      }
    }
  }
  bool eval(const Str& e, long long& v, int depth = 0) {
    if (depth > 12) return false; Str s; for (char c : e) if (!isspace((unsigned char)c)) s += c; if (s.empty() || s.size() > 200) return false; size_t i = 0;
    std::function<bool(long long&, int)> ex = [&](long long& r, int prec) -> bool {
      if (i >= s.size()) return false;
      if (s[i] == '(') { i++; if (!ex(r, 0) || i >= s.size() || s[i] != ')') return false; i++; } else if (s[i] == '-') { i++; if (!ex(r, 9)) return false; r = -r; }
      else if (isdigit((unsigned char)s[i])) { char* q; r = (long long)strtoull(s.c_str() + i, &q, 0); i = q - s.c_str(); while (i < s.size() && strchr("uUlL", s[i])) i++; if (i < s.size() && (s[i] == '.' || idc(s[i]))) return false; }
      else if (idc(s[i])) { size_t b = i; while (i < s.size() && idc(s[i])) i++; auto k = consts.find(s.substr(b, i - b)); if (k == consts.end() || !eval(k->second, r, depth + 1)) return false; } else return false;
      while (i < s.size()) { int p; char o = s[i]; if (o == '*' || o == '/' || o == '%') p = 5; else if (o == '+' || o == '-') p = 4; else if (o == '<' && i + 1 < s.size() && s[i + 1] == '<') p = 3; else if (o == '|') p = 1; else break; if (p <= prec) break; i += p == 3 ? 2 : 1; long long y; if (!ex(y, p)) return false; if ((o == '/' || o == '%') && !y) return false; r = o == '*' ? r * y : o == '/' ? r / y : o == '%' ? r % y : o == '+' ? r + y : o == '-' ? r - y : o == '|' ? r | y : r << y; }
      return true; };
    return ex(v, 0) && i == s.size();
  }
  const Type* basic(Type::K k, int sz, const char* n) { Str key = Str("#") + n; auto& t = done[key]; if (!t) { t.reset(new Type); t->k = k; t->size = t->align = sz; t->name = n; } return t.get(); }
  const Type* wrap(Type::K k, int sz, const Type* el, const Str& n, int al = 8) { auto t = std::unique_ptr<Type>(new Type); t->k = k; t->size = sz; t->align = al; t->el = el; t->name = n; made.push_back(std::move(t)); return made.back().get(); }
  const Type* find(Str n, int depth = 0) {
    n = trim(n); if (depth > 20 || n.empty()) return 0;
    for (const char* q : {"const ", "volatile ", "struct ", "class ", "enum ", "mutable ", "typename ", "inline "}) if (startsWith(n, q)) return find(n.substr(strlen(q)), depth + 1); if (endsWith(n, " const")) n = trim(n.substr(0, n.size() - 6));
    if (n.back() == '*' || n.back() == '&') { Str in = trim(n.substr(0, n.size() - 1)); if (startsWith(in, "const ")) in = trim(in.substr(6)); if (endsWith(in, " const")) in = trim(in.substr(0, in.size() - 6)); return in == "char" ? basic(Type::CStr, 8, "const char*") : basic(Type::Ptr, 8, (in + "*").c_str()); }
    static const std::map<Str, std::pair<Type::K, int>> b = {{"bool", {Type::Bool, 1}}, {"char", {Type::Char, 1}}, {"signed char", {Type::I8, 1}}, {"unsigned char", {Type::U8, 1}}, {"u8", {Type::U8, 1}}, {"i8", {Type::I8, 1}}, {"s8", {Type::I8, 1}}, {"uint8_t", {Type::U8, 1}}, {"int8_t", {Type::I8, 1}}, {"BYTE", {Type::U8, 1}}, {"short", {Type::I16, 2}}, {"unsigned short", {Type::U16, 2}}, {"u16", {Type::U16, 2}}, {"i16", {Type::I16, 2}}, {"s16", {Type::I16, 2}}, {"uint16_t", {Type::U16, 2}}, {"int16_t", {Type::I16, 2}}, {"wchar_t", {Type::U16, 2}},
      {"int", {Type::I32, 4}}, {"i32", {Type::I32, 4}}, {"s32", {Type::I32, 4}}, {"int32_t", {Type::I32, 4}}, {"long", {Type::I32, 4}}, {"unsigned", {Type::U32, 4}}, {"unsigned int", {Type::U32, 4}}, {"unsigned long", {Type::U32, 4}}, {"u32", {Type::U32, 4}}, {"uint32_t", {Type::U32, 4}}, {"DWORD", {Type::U32, 4}}, {"UINT", {Type::U32, 4}}, {"BOOL", {Type::I32, 4}}, {"VkFormat", {Type::I32, 4}}, {"float", {Type::F32, 4}}, {"f32", {Type::F32, 4}}, {"double", {Type::F64, 8}}, {"f64", {Type::F64, 8}},
      {"long long", {Type::I64, 8}}, {"i64", {Type::I64, 8}}, {"s64", {Type::I64, 8}}, {"int64_t", {Type::I64, 8}}, {"unsigned long long", {Type::U64, 8}}, {"u64", {Type::U64, 8}}, {"uint64_t", {Type::U64, 8}}, {"size_t", {Type::U64, 8}}, {"uintptr_t", {Type::U64, 8}}, {"VkDeviceSize", {Type::U64, 8}}, {"HWND", {Type::Ptr, 8}}, {"HANDLE", {Type::Ptr, 8}}, {"HDC", {Type::Ptr, 8}}, {"HFONT", {Type::Ptr, 8}}, {"HMODULE", {Type::Ptr, 8}}, {"HWAVEOUT", {Type::Ptr, 8}}, {"HBITMAP", {Type::Ptr, 8}}};
    auto i = b.find(n); if (i != b.end()) return basic(i->second.first, i->second.second, i->first.c_str());
    if (!scope.empty() && n.find("::") == Str::npos && n.find('<') == Str::npos) for (Str sc = scope;;) { Str k = sc + "::" + n; if (raw.count(k)) return layout(k, depth); auto e = done.find(k); if (e != done.end() && e->second->k == Type::Enum) return e->second.get(); size_t c = sc.rfind("::"); if (c == Str::npos) break; sc = sc.substr(0, c); }
    if (raw.count(n)) return layout(n, depth); auto e = done.find(n); if (e != done.end()) return e->second->k == Type::Bad || !e->second->fits ? 0 : e->second.get();
    if (alias.count(n) && alias[n] != n) return find(alias[n], depth + 1);
    Str m = startsWith(n, "std::") ? n.substr(5) : n; if (m == "string") return wrap(Type::String, 32, 0, "std::string"); if (m == "mutex" || m == "recursive_mutex") return wrap(Type::Opaque, gnu ? 8 : 80, 0, n); if (m == "thread") return wrap(Type::Opaque, gnu ? 8 : 16, 0, n); if (m == "wstring") return wrap(Type::Opaque, 32, 0, n); size_t lt = m.find('<');
    if (lt != Str::npos && m.back() == '>') {
      Str g = m.substr(0, lt), in = m.substr(lt + 1, m.size() - lt - 2); std::vector<Str> arg; int d = 0; Str cur; for (char c : in) { if (c == '<' || c == '(') d++; if (c == '>' || c == ')') d--; if (c == ',' && !d) { arg.push_back(cur); cur.clear(); } else cur += c; } arg.push_back(cur);
      if (g == "vector") { if (trim(arg[0]) == "bool") return wrap(Type::Opaque, gnu ? 40 : 32, 0, n); return wrap(Type::Vector, 24, find(arg[0], depth + 1), n); } if (g == "unique_ptr") return arg.size() == 1 ? basic(Type::Ptr, 8, (trim(arg[0]) + "*").c_str()) : 0; if (g == "shared_ptr") return wrap(Type::Opaque, 16, 0, n); if (g == "atomic") return find(arg[0], depth + 1);
      if (g == "map" || g == "set") return wrap(Type::Opaque, gnu ? 48 : 16, 0, n); if (g == "unordered_map" || g == "unordered_set") return wrap(Type::Opaque, gnu ? 56 : 64, 0, n); if (g == "deque") return wrap(Type::Opaque, gnu ? 80 : 40, 0, n); if (g == "function") return wrap(Type::Opaque, gnu ? 32 : 64, 0, n);
      if ((g == "pair" && arg.size() == 2) || (g == "array" && arg.size() == 2)) { auto t = std::unique_ptr<Type>(new Type); t->k = Type::Struct; t->name = n; const Type* a = find(arg[0], depth + 1); if (!a) return 0; if (g == "array") { long long c; if (!eval(arg[1], c) || c < 1 || c > 1 << 24) return 0; Field f; f.name = "v"; f.t = a; f.dims = {(int)c}; t->f.push_back(f); t->size = a->size * (int)c; t->align = a->align; } else { const Type* b2 = find(arg[1], depth + 1); if (!b2) return 0; Field f; f.name = "first"; f.t = a; t->f.push_back(f); f.name = "second"; f.t = b2; f.off = (a->size + b2->align - 1) / b2->align * b2->align; t->f.push_back(f); t->align = max(a->align, b2->align); t->size = (f.off + b2->size + t->align - 1) / t->align * t->align; } made.push_back(std::move(t)); return made.back().get(); }
    }
    if (startsWith(n, "Vk") && n.find("Info") == Str::npos && n.find("Flags") == Str::npos) { for (const char* h : {"VkBuffer", "VkImage", "VkImageView", "VkDeviceMemory", "VkPipeline", "VkPipelineLayout", "VkDescriptorSet", "VkSampler", "VkFence", "VkSemaphore", "VkCommandBuffer", "VkCommandPool", "VkDevice", "VkInstance", "VkPhysicalDevice", "VkQueue", "VkSurfaceKHR", "VkSwapchainKHR", "VkRenderPass", "VkFramebuffer", "VkDescriptorPool", "VkDescriptorSetLayout", "VkShaderModule"}) if (n == h) return basic(Type::Ptr, 8, "pointer"); }
    return 0;
  }
  const Type* layout(const Str& n, int depth) { Str keep = scope; scope = n; const Type* t = layout2(n, depth); scope = keep; return t; }
  const Type* layout2(const Str& n, int depth) {
    Raw& r = raw[n]; auto& slot = done[n]; if (r.state == 2) return slot && slot->k == Type::Struct && slot->fits ? slot.get() : 0; if (r.state == 1) return 0; r.state = 1;
    auto t = std::unique_ptr<Type>(new Type); t->k = Type::Struct; t->name = n; t->file = r.file; t->line = r.line; t->text = r.text; bool ok = true; int at = 0;
    if (!r.base.empty()) { const Type* b = r.base.find(',') == Str::npos ? find(r.base, depth + 1) : 0; if (!b || b->k != Type::Struct) ok = false; else { t->f = b->f; at = b->size; t->align = b->align; } }
    const Str& s = r.body; size_t i = 0;
    while (ok && i < s.size()) {
      size_t b = i; int an = 0; bool fn = false, eq = false; Str st;      // one member declaration
      for (; i < s.size(); i++) {
        char c = s[i]; if (c == '<' && !eq) an++; if (c == '>' && !eq) an--;
        if (c == '=' && !an && !fn) { if (st.find("operator") == Str::npos) eq = true; }
        if (c == '(' ) { if (!eq && trim(st).compare(0, 7, "alignas") != 0) fn = true; size_t e = match(s, i, '(', ')'); if (e == Str::npos) { ok = false; break; } st += s.substr(i, e - i + 1); i = e; continue; }
        if (c == '{') { size_t e = match(s, i, '{', '}'); if (e == Str::npos) { ok = false; break; } Str h = trim(st); if (fn) { i = e + 1; st.clear(); break; } bool nested = startsWith(h, "struct") || startsWith(h, "class") || startsWith(h, "enum"); if (startsWith(h, "union")) { ok = false; break; }
          if (nested) { size_t z = s.find(';', e); if (z == Str::npos) { ok = false; break; } Str after = trim(s.substr(e + 1, z - e - 1)); size_t k = h.find_first_of(" \t\n"); Str nm = k == Str::npos ? "" : trim(h.substr(k)); nm = trim(nm.substr(0, nm.find(':'))); if (startsWith(nm, "class ")) nm = trim(nm.substr(6)); i = z; if (after.empty()) { st.clear(); i++; break; } if (nm.empty() && startsWith(h, "enum")) nm = "int"; if (nm.empty()) { ok = false; break; } st = nm + " " + after; i++; break; }
          i = e; st += "{}"; eq = true; continue; }
        if (c == ';') { i++; break; }
        if (c == ':' && !an && !eq && !fn) { if (i + 1 < s.size() && s[i + 1] == ':') { st += "::"; i++; continue; } Str h = trim(st); if (h == "public" || h == "private" || h == "protected") { st.clear(); continue; } ok = false; break; }   // bit fields
        st += c == '\n' || c == '\t' || c == '\r' ? ' ' : c;
      }
      if (i == b) i++; st = trim(st); if (!ok || st.empty() || (fn && !eq)) { if (startsWith(st, "virtual")) ok = false; continue; }
      if (startsWith(st, "static ") || startsWith(st, "using ") || startsWith(st, "typedef ") || startsWith(st, "friend ") || startsWith(st, "constexpr ")) continue; int al = 0;
      if (startsWith(st, "alignas")) { size_t e = match(st, 0, '(', ')'); long long v; if (e == Str::npos || !eval(st.substr(8, e - 8), v)) { ok = false; break; } al = (int)v; st = trim(st.substr(e + 1)); }
      // split into the type and its declarators
      std::vector<Str> ds; int d = 0; Str cur; for (char c : st) { if (strchr("<([{", c)) d++; if (strchr(">)]}", c)) d--; if (c == ',' && !d) { ds.push_back(cur); cur.clear(); } else cur += c; } ds.push_back(cur);
      Str ty; for (size_t k = 0; k < ds.size() && ok; k++) {
        Str x = ds[k]; size_t q = x.find('='); if (q != Str::npos) x = x.substr(0, q); q = x.find('{'); if (q != Str::npos) x = x.substr(0, q); x = trim(x); std::vector<int> dims; size_t sq = x.find('['); 
        if (sq != Str::npos) { for (size_t p = sq; p != Str::npos && p < x.size(); p = x.find('[', p + 1)) { size_t e = x.find(']', p); long long v; if (e == Str::npos || !eval(x.substr(p + 1, e - p - 1), v) || v < 1 || v > 1 << 26) { ok = false; break; } dims.push_back((int)v); } x = trim(x.substr(0, sq)); }
        size_t p = x.size(); while (p && idc(x[p - 1])) p--; Str nm = x.substr(p), pre = trim(x.substr(0, p)); if (!k) ty = pre; Str full = k ? ty + pre : pre; if (k) { Str bt = ty; while (!bt.empty() && (bt.back() == '*' || bt.back() == ' ')) bt.pop_back(); full = bt + pre; }
        const Type* ft = ok ? find(full, depth + 1) : 0; if (!ft || nm.empty() || !ft->size) { ok = false; break; } Field f; f.name = nm; f.t = ft; f.dims = dims; int a = max(al, ft->align); at = (at + a - 1) / a * a; f.off = at; long long bytes = (long long)ft->size * f.count(); if (at + bytes > 1 << 28) { ok = false; break; } at += (int)bytes; t->align = max(t->align, a); t->f.push_back(f);
      }
    }
    r.state = 2; if (t->f.empty()) { t->k = Type::Bad; slot = std::move(t); return 0; }
    t->fits = ok; t->size = (at + t->align - 1) / t->align * t->align; slot = std::move(t); structs.push_back(slot.get()); return ok ? slot.get() : 0;      // what comes before a field that can't be sized is still right
  }
  const Type* pointee(const Type* t) { if (t->k != Type::Ptr || t->name.size() < 2 || t->name.back() != '*') return 0; const Type* p = find(t->name.substr(0, t->name.size() - 1)); return p && p->k == Type::Struct ? p : 0; }
  void finish() { std::vector<Str> n; for (auto& r : raw) n.push_back(r.first); for (auto& x : n) find(x); }
};
