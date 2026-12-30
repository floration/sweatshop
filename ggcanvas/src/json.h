// json.h - reading and writing JSON, base64, and pictures as PNG in memory. For the AI connector
#pragma once
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
// Both halves of the program read this one, and base.h has the same names
typedef uint8_t u8; typedef uint32_t u32;

struct Js {   // one JSON value. k: the names of an object, a: its values, or the items of a list
    enum T { NUL, BOOL, NUM, STR, ARR, OBJ } t = NUL; bool b = false; double n = 0; std::string s; std::vector<std::string> k; std::vector<Js> a;
    Js() {} Js(bool v) : t(BOOL), b(v) {} Js(double v) : t(NUM), n(v) {} Js(int v) : t(NUM), n(v) {} Js(const char* v) : t(STR), s(v) {} Js(const std::string& v) : t(STR), s(v) {}
    bool is(T x) const { return t == x; }
    const Js* find(const char* name) const { if (t == OBJ) for (size_t i = 0; i < k.size(); i++) if (k[i] == name) return &a[i]; return nullptr; }
    const Js& at(const char* name) const { static const Js none; const Js* q = find(name); return q ? *q : none; }
    Js& set(const std::string& name, const Js& v) { t = OBJ; for (size_t i = 0; i < k.size(); i++) if (k[i] == name) { a[i] = v; return *this; } k.push_back(name); a.push_back(v); return *this; }
    Js& add(const Js& v) { t = ARR; a.push_back(v); return *this; }
    std::string str(const std::string& d = "") const { return t == STR ? s : d; }
    size_t size() const { return a.size(); }
};
static Js jObj() { Js j; j.t = Js::OBJ; return j; }
static Js jArr() { Js j; j.t = Js::ARR; return j; }

static size_t utf8At(const std::string& s, size_t i) {   // length of the character there, 0 if it is broken
    const u8 c = s[i]; const size_t n = c < 0x80 ? 1 : c >= 0xC2 && c < 0xE0 ? 2 : c >= 0xE0 && c < 0xF0 ? 3 : c >= 0xF0 && c < 0xF5 ? 4 : 0; if (!n || i + n > s.size()) return 0; for (size_t k = 1; k < n; k++) if (((u8)s[i + k] & 0xC0) != 0x80) return 0;
    if (n == 3 && ((c == 0xE0 && (u8)s[i + 1] < 0xA0) || (c == 0xED && (u8)s[i + 1] > 0x9F))) return 0; if (n == 4 && ((c == 0xF0 && (u8)s[i + 1] < 0x90) || (c == 0xF4 && (u8)s[i + 1] > 0x8F))) return 0; return n;
}
static void jPutStr(std::string& o, const std::string& s) {
    o += '"'; for (size_t i = 0; i < s.size();) { const u8 c = s[i]; if (c == '"' || c == '\\') { o += '\\'; o += (char)c; i++; } else if (c < 32) { char b[8]; if (c == '\n') o += "\\n"; else if (c == '\r') o += "\\r"; else if (c == '\t') o += "\\t"; else { snprintf(b, sizeof b, "\\u%04x", c); o += b; } i++; } else { const size_t n = utf8At(s, i); if (!n) { o += '?'; i++; } else { o.append(s, i, n); i += n; } } } o += '"';
}
static void jPut(std::string& o, const Js& j) {   // on one line, as MCP over a pipe wants it
    switch (j.t) {
    case Js::NUL: o += "null"; break; case Js::BOOL: o += j.b ? "true" : "false"; break; case Js::STR: jPutStr(o, j.s); break;
    case Js::NUM: { if (!(fabs(j.n) < 1e300)) { o += "null"; break; } char b[40]; if (j.n == floor(j.n) && fabs(j.n) < 9e15) snprintf(b, sizeof b, "%.0f", j.n == 0 ? 0. : j.n); else for (int p = 6; p < 18; p++) { snprintf(b, sizeof b, "%.*g", p, j.n); if (strtod(b, 0) == j.n) break; } o += b; break; }
    case Js::ARR: o += '['; for (size_t i = 0; i < j.a.size(); i++) { if (i) o += ','; jPut(o, j.a[i]); } o += ']'; break;
    case Js::OBJ: o += '{'; for (size_t i = 0; i < j.a.size(); i++) { if (i) o += ','; jPutStr(o, j.k[i]); o += ':'; jPut(o, j.a[i]); } o += '}'; break;
    }
}
static std::string jText(const Js& j) { std::string s; jPut(s, j); return s; }

struct JsRead {
    const char* p; const char* e; bool bad = false; int left = 2000000;   // left: a limit on values, so that a small text can not fill the memory
    void ws() { while (p < e && (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t')) p++; }
    bool lit(const char* w) { const size_t n = strlen(w); if ((size_t)(e - p) < n || memcmp(p, w, n)) { bad = true; return false; } p += n; return true; }
    int hex4() { if (e - p < 4) { bad = true; return 0; } int v = 0; for (int i = 0; i < 4; i++) { const char c = *p++; const int d = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; if (d < 0) { bad = true; return 0; } v = v * 16 + d; } return v; }
    static void utf8(std::string& s, u32 c) { if (c < 0x80) s += (char)c; else if (c < 0x800) { s += (char)(0xC0 | c >> 6); s += (char)(0x80 | (c & 63)); } else if (c < 0x10000) { s += (char)(0xE0 | c >> 12); s += (char)(0x80 | (c >> 6 & 63)); s += (char)(0x80 | (c & 63)); } else { s += (char)(0xF0 | c >> 18); s += (char)(0x80 | (c >> 12 & 63)); s += (char)(0x80 | (c >> 6 & 63)); s += (char)(0x80 | (c & 63)); } }
    std::string str() {
        std::string s; if (p >= e || *p != '"') { bad = true; return s; } p++; while (p < e && *p != '"') { char c = *p++; if ((u8)c < 32) { bad = true; return s; } if (c != '\\') { s += c; continue; } if (p >= e) break; c = *p++; switch (c) { case 'n': s += '\n'; break; case 't': s += '\t'; break; case 'r': s += '\r'; break; case 'b': s += '\b'; break; case 'f': s += '\f'; break; case '"': case '\\': case '/': s += c; break;
            case 'u': { u32 u = hex4(); if (u >= 0xD800 && u < 0xDC00) { if (e - p >= 6 && p[0] == '\\' && p[1] == 'u') { p += 2; const u32 v = hex4(); u = v >= 0xDC00 && v < 0xE000 ? 0x10000 + ((u - 0xD800) << 10) + (v - 0xDC00) : '?'; } else u = '?'; } else if (u >= 0xDC00 && u < 0xE000) u = '?'; utf8(s, u); break; } default: bad = true; } if (bad) return s; } if (p >= e) bad = true; else p++; return s;
    }
    Js val(int depth) {
        Js j; ws(); if (bad || depth > 60 || p >= e || --left < 0) { bad = true; return j; } const char c = *p;
        if (c == '{') { j.t = Js::OBJ; p++; ws(); if (p < e && *p == '}') { p++; return j; } while (!bad) { ws(); std::string k = str(); ws(); if (bad || p >= e || *p != ':') { bad = true; break; } p++; Js v = val(depth + 1); if (bad) break; j.k.push_back(k); j.a.push_back(std::move(v)); ws(); if (p < e && *p == ',') { p++; continue; } if (p < e && *p == '}') { p++; break; } bad = true; } return j; }
        if (c == '[') { j.t = Js::ARR; p++; ws(); if (p < e && *p == ']') { p++; return j; } while (!bad) { Js v = val(depth + 1); if (bad) break; j.a.push_back(std::move(v)); ws(); if (p < e && *p == ',') { p++; continue; } if (p < e && *p == ']') { p++; break; } bad = true; } return j; }
        if (c == '"') { j.t = Js::STR; j.s = str(); return j; } if (c == 't') { j.t = Js::BOOL; j.b = true; lit("true"); return j; } if (c == 'f') { j.t = Js::BOOL; lit("false"); return j; } if (c == 'n') { lit("null"); return j; }
        if (c != '-' && !(c >= '0' && c <= '9')) { bad = true; return j; } std::string t; while (p < e && (strchr("+-.eE", *p) || (*p >= '0' && *p <= '9')) && *p && t.size() < 64) t += *p++; char* end = nullptr; j.t = Js::NUM; j.n = strtod(t.c_str(), &end); if (end != t.c_str() + t.size() || !(fabs(j.n) < 1e300)) bad = true; return j;
    }
};
static bool jParse(const std::string& s, Js& out) { JsRead r{ s.data(), s.data() + s.size() }; if (s.size() > 2 && (u8)s[0] == 0xEF && (u8)s[1] == 0xBB) r.p += 3; out = r.val(0); r.ws(); return !r.bad && r.p == r.e; }

static std::string base64(const std::vector<u8>& d) { static const char* C = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"; std::string s; s.reserve(d.size() * 4 / 3 + 4); for (size_t i = 0; i < d.size(); i += 3) { const u32 v = d[i] << 16 | (i + 1 < d.size() ? d[i + 1] : 0) << 8 | (i + 2 < d.size() ? d[i + 2] : 0); s += C[v >> 18]; s += C[v >> 12 & 63]; s += i + 1 < d.size() ? C[v >> 6 & 63] : '='; s += i + 2 < d.size() ? C[v & 63] : '='; } return s; }
