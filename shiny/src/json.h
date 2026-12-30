// json.h - just enough JSON for the AI connector: a value, a careful reader and a writer. And base64, for pictures and for the stored key.
#pragma once
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>

struct Js {
    enum Kind { NUL, BOOL, NUM, STR, ARR, OBJ }; Kind k = NUL; bool b = false; double n = 0; std::string s; std::vector<std::string> key; std::vector<Js> a;   // key runs beside a for an object
    Js() {} Js(bool v) : k(BOOL), b(v) {} Js(double v) : k(NUM), n(v) {} Js(int v) : k(NUM), n(v) {} Js(const char* v) : k(STR), s(v) {} Js(const std::string& v) : k(STR), s(v) {}
    static Js arr() { Js j; j.k = ARR; return j; } static Js obj() { Js j; j.k = OBJ; return j; }
    Js& set(const std::string& name, const Js& v) { k = OBJ; for (size_t i = 0; i < key.size(); i++) if (key[i] == name) { a[i] = v; return *this; } key.push_back(name); a.push_back(v); return *this; }
    Js& add(const Js& v) { k = ARR; a.push_back(v); return *this; }
    const Js& operator[](const char* name) const { static const Js none; if (k == OBJ) for (size_t i = 0; i < key.size(); i++) if (key[i] == name) return a[i]; return none; }
    bool has(const char* name) const { return (*this)[name].k != NUL; }
    std::string str(const char* other = "") const { if (k == STR) return s; if (k == NUM || k == BOOL) return dump(); return other; }
    double num(double other = 0) const { if (k == NUM) return n; if (k == STR) { char* e; const double v = strtod(s.c_str(), &e); if (e != s.c_str() && v == v) return v; } return other; }   // small models like to send numbers as words
    bool yes(bool other = false) const { if (k == BOOL) return b; if (k == NUM) return n != 0; if (k == STR) return s == "true" || s == "yes" || s == "on" || s == "1"; return other; }
    static void quote(const std::string& t, std::string& o) {
        o += '"'; for (size_t i = 0; i < t.size(); i++) { const unsigned char c = (unsigned char)t[i]; if (c == '"') o += "\\\""; else if (c == '\\') o += "\\\\"; else if (c == '\n') o += "\\n"; else if (c == '\r') o += "\\r"; else if (c == '\t') o += "\\t"; else if (c < 32) { char q[8]; snprintf(q, sizeof q, "\\u%04x", c); o += q; }
            else if (c < 128) o += (char)c; else { /* only whole UTF-8 letters go out */ const int more = c >= 0xf0 && c < 0xf5 ? 3 : c >= 0xe0 ? 2 : c >= 0xc2 && c < 0xe0 ? 1 : 0; bool ok = more > 0 && c < 0xf5 && i + more < t.size() + 0; for (int q = 1; ok && q <= more; q++) ok = ((unsigned char)t[i + q] & 0xc0) == 0x80; if (!ok) { o += '?'; continue; } o.append(t, i, more + 1); i += more; } } o += '"';
    }
    void dump(std::string& o) const {
        char q[40]; switch (k) { case NUL: o += "null"; break; case BOOL: o += b ? "true" : "false"; break; case NUM: if (n == floor(n) && fabs(n) < 9e15) snprintf(q, sizeof q, "%lld", (long long)n); else if (n != n || fabs(n) > 1e300) snprintf(q, sizeof q, "0"); else snprintf(q, sizeof q, "%.10g", n); o += q; break; case STR: quote(s, o); break;
        case ARR: o += '['; for (size_t i = 0; i < a.size(); i++) { if (i) o += ','; a[i].dump(o); } o += ']'; break; case OBJ: o += '{'; for (size_t i = 0; i < a.size(); i++) { if (i) o += ','; quote(key[i], o); o += ':'; a[i].dump(o); } o += '}'; break; }
    }
    std::string dump() const { std::string o; dump(o); return o; }
};

struct JsReader {   // refuses anything that is not JSON, and anything nested absurdly deep
    const char *p, *e; bool ok = true;
    void space() { while (p < e && (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r')) p++; }
    bool word(const char* w) { const size_t n = strlen(w); if ((size_t)(e - p) < n || memcmp(p, w, n)) return false; p += n; return true; }
    unsigned hex4() { unsigned v = 0; if (e - p < 4) { ok = false; return 0; } for (int i = 0; i < 4; i++) { const char c = *p++; v = v * 16 + (c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : (ok = false, 0)); } return v; }
    static void utf8(unsigned c, std::string& o) { if (c < 0x80) o += (char)c; else if (c < 0x800) { o += (char)(0xc0 | c >> 6); o += (char)(0x80 | (c & 63)); } else if (c < 0x10000) { o += (char)(0xe0 | c >> 12); o += (char)(0x80 | (c >> 6 & 63)); o += (char)(0x80 | (c & 63)); } else { o += (char)(0xf0 | c >> 18); o += (char)(0x80 | (c >> 12 & 63)); o += (char)(0x80 | (c >> 6 & 63)); o += (char)(0x80 | (c & 63)); } }
    std::string text() {
        std::string o; if (p >= e || *p != '"') { ok = false; return o; } p++; while (ok) { if (p >= e) { ok = false; break; } const char c = *p++; if (c == '"') return o; if ((unsigned char)c < 32) { ok = false; break; } if (c != '\\') { o += c; continue; } if (p >= e) { ok = false; break; }
            const char q = *p++; switch (q) { case '"': case '\\': case '/': o += q; break; case 'n': o += '\n'; break; case 't': o += '\t'; break; case 'r': o += '\r'; break; case 'b': o += '\b'; break; case 'f': o += '\f'; break; case 'u': { unsigned v = hex4(); if (v >= 0xd800 && v < 0xdc00 && e - p >= 6 && p[0] == '\\' && p[1] == 'u') { p += 2; const unsigned l = hex4(); v = l >= 0xdc00 && l < 0xe000 ? 0x10000 + ((v - 0xd800) << 10) + (l - 0xdc00) : 0xfffd; } if (v >= 0xd800 && v < 0xe000) v = 0xfffd; utf8(v, o); break; } default: ok = false; } } return o;
    }
    Js value(int deep) {
        Js j; space(); if (p >= e || deep > 40) { ok = false; return j; } const char c = *p; if (c == '"') { j.k = Js::STR; j.s = text(); return j; } if (word("true")) return Js(true); if (word("false")) return Js(false); if (word("null")) return j;
        if (c == '[') { p++; j.k = Js::ARR; space(); if (p < e && *p == ']') { p++; return j; } while (ok) { j.a.push_back(value(deep + 1)); space(); if (p < e && *p == ',') { p++; continue; } if (p < e && *p == ']') { p++; return j; } ok = false; } return j; }
        if (c == '{') { p++; j.k = Js::OBJ; space(); if (p < e && *p == '}') { p++; return j; } while (ok) { space(); const std::string name = text(); space(); if (!ok || p >= e || *p != ':') { ok = false; break; } p++; const Js v = value(deep + 1); j.set(name, v); space(); if (p < e && *p == ',') { p++; continue; } if (p < e && *p == '}') { p++; return j; } ok = false; } return j; }
        if (c == '-' || (c >= '0' && c <= '9')) { const char* q = p; std::string t; while (q < e && (strchr("+-.eE", *q) ? *q != 0 : *q >= '0' && *q <= '9')) t += *q++; char* z; const double v = strtod(t.c_str(), &z); if (*z || t.empty()) { ok = false; return j; } p = q; return Js(v); } ok = false; return j;
    }
};
static bool readJs(const std::string& t, Js& out) { JsReader r; r.p = t.data(); r.e = t.data() + t.size(); out = r.value(0); r.space(); return r.ok && r.p == r.e; }

static std::string base64(const std::string& d) {
    static const char T[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"; std::string o; o.reserve(d.size() * 4 / 3 + 4); for (size_t i = 0; i < d.size(); i += 3) { const unsigned a = (unsigned char)d[i], b = i + 1 < d.size() ? (unsigned char)d[i + 1] : 0, c = i + 2 < d.size() ? (unsigned char)d[i + 2] : 0, v = a << 16 | b << 8 | c; o += T[v >> 18]; o += T[v >> 12 & 63]; o += i + 1 < d.size() ? T[v >> 6 & 63] : '='; o += i + 2 < d.size() ? T[v & 63] : '='; } return o;
}
static std::string unbase64(const std::string& t) {
    std::string o; unsigned v = 0; int n = 0; for (char c : t) { const int d = c >= 'A' && c <= 'Z' ? c - 'A' : c >= 'a' && c <= 'z' ? c - 'a' + 26 : c >= '0' && c <= '9' ? c - '0' + 52 : c == '+' ? 62 : c == '/' ? 63 : -1; if (d < 0) continue; v = v << 6 | d; n += 6; if (n >= 8) { n -= 8; o += (char)(v >> n & 255); } } return o;
}
