#pragma once
// A small JSON value: parse and write. Used by the AI connector (ainet.h, ai.h).
#include "base.h"

struct JV {
    enum T : u8 { NUL, BOOL, NUM, STR, ARR, OBJ } t = NUL;
    bool b = false; double n = 0;
    std::string s;                  // a string's text, or a parsed number exactly as it was written (request ids go back unchanged)
    std::vector<std::string> k;     // an object's keys; its values are in a, in the same order
    std::vector<JV> a;
    JV() {}
    JV(bool v) : t(BOOL), b(v) {}
    JV(int v) : t(NUM), n(v) {}
    JV(double v) : t(NUM), n(v) {}
    JV(const char* v) : t(STR), s(v) {}
    JV(const std::string& v) : t(STR), s(v) {}
    static JV obj() { JV v; v.t = OBJ; return v; }
    static JV arr() { JV v; v.t = ARR; return v; }
    JV& set(const std::string& key, const JV& v) {
        t = OBJ; for (size_t i = 0; i < k.size(); i++) if (k[i] == key) { a[i] = v; return *this; }
        k.push_back(key); a.push_back(v); return *this;
    }
    JV& push(const JV& v) { t = ARR; a.push_back(v); return *this; }
    const JV& operator[](const char* key) const {
        static const JV none; if (t == OBJ) for (size_t i = 0; i < k.size(); i++) if (k[i] == key) return a[i];
        return none;
    }
    bool has(const char* key) const { return (*this)[key].t != NUL; }
    bool isNum() const { return t == NUM; }
    bool isStr() const { return t == STR; }
    std::string str(const std::string& def = "") const { return t == STR ? s : def; }
    static void quote(const std::string& v, std::string& o) {
        o += '"';
        for (size_t i = 0; i < v.size();) {
            u8 c = (u8)v[i];
            if (c < 0x80) {
                if (c == '"' || c == '\\') { o += '\\'; o += (char)c; } else if (c == '\n') o += "\\n"; else if (c == '\r') o += "\\r"; else if (c == '\t') o += "\\t";
                else if (c < 32 || c == 127) { char b[8]; snprintf(b, sizeof b, "\\u%04x", c); o += b; } else o += (char)c;
                i++; continue;
            }
            size_t len = c >= 0xF0 && c < 0xF5 ? 4 : c >= 0xE0 ? 3 : c >= 0xC2 && c < 0xE0 ? 2 : 0; bool ok = len && c < 0xF5 && i + len <= v.size();
            for (size_t j = 1; ok && j < len; j++) ok = ((u8)v[i + j] & 0xC0) == 0x80;
            if (ok) { o.append(v, i, len); i += len; } else { o += '?'; i++; }   // never send broken UTF-8
        }
        o += '"';
    }
    void write(std::string& o) const {
        switch (t) {
        case NUL: o += "null"; break;
        case BOOL: o += b ? "true" : "false"; break;
        case NUM:
            if (!s.empty()) o += s;
            else if (!std::isfinite(n)) o += "0";
            else { char c[40]; if (n == floor(n) && fabs(n) < 1e15) snprintf(c, sizeof c, "%.0f", n); else snprintf(c, sizeof c, "%.6g", n); o += c; }
            break;
        case STR: quote(s, o); break;
        case ARR: o += '['; for (size_t i = 0; i < a.size(); i++) { if (i) o += ','; a[i].write(o); } o += ']'; break;
        case OBJ: o += '{'; for (size_t i = 0; i < a.size(); i++) { if (i) o += ','; quote(k[i], o); o += ':'; a[i].write(o); } o += '}'; break;
        }
    }
    std::string dump() const { std::string o; write(o); return o; }
};

struct JParse {
    const std::string& s; size_t i = 0; bool ok = true;
    JParse(const std::string& src) : s(src) {}
    void ws() { while (i < s.size() && (s[i] == ' ' || s[i] == '\t' || s[i] == '\n' || s[i] == '\r')) i++; }
    bool lit(const char* w) { size_t n = strlen(w); if (s.compare(i, n, w) == 0) { i += n; return true; } ok = false; return false; }
    static void utf8(std::string& o, u32 c) {
        if (c < 0x80) o += (char)c;
        else if (c < 0x800) { o += (char)(0xC0 | c >> 6); o += (char)(0x80 | (c & 63)); }
        else if (c < 0x10000) { o += (char)(0xE0 | c >> 12); o += (char)(0x80 | (c >> 6 & 63)); o += (char)(0x80 | (c & 63)); }
        else { o += (char)(0xF0 | c >> 18); o += (char)(0x80 | (c >> 12 & 63)); o += (char)(0x80 | (c >> 6 & 63)); o += (char)(0x80 | (c & 63)); }
    }
    u32 hex4() {
        u32 v = 0; for (int j = 0; j < 4; j++, i++) {
            char c = i < s.size() ? s[i] : 'x'; int d = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
            if (d < 0) { ok = false; return 0; } v = v << 4 | (u32)d;
        }
        return v;
    }
    std::string string() {
        std::string o; i++;
        while (ok) {
            if (i >= s.size()) { ok = false; break; }
            char c = s[i++];
            if (c == '"') return o;
            if ((u8)c < 32) { ok = false; break; }
            if (c != '\\') { o += c; continue; }
            if (i >= s.size()) { ok = false; break; }
            c = s[i++];
            switch (c) {
            case 'n': o += '\n'; break; case 't': o += '\t'; break; case 'r': o += '\r'; break; case 'b': o += '\b'; break; case 'f': o += '\f'; break;
            case '"': case '\\': case '/': o += c; break;
            case 'u': {
                u32 u = hex4();
                if (u >= 0xD800 && u < 0xDC00 && s.compare(i, 2, "\\u") == 0) { i += 2; u32 lo = hex4(); if (lo >= 0xDC00 && lo < 0xE000) u = 0x10000 + ((u - 0xD800) << 10) + (lo - 0xDC00); else u = '?'; }
                else if (u >= 0xD800 && u < 0xE000) u = '?';
                utf8(o, u); break;
            }
            default: ok = false;
            }
        }
        return o;
    }
    JV value(int depth) {
        JV v; ws(); if (i >= s.size() || depth > 64) { ok = false; return v; }
        char c = s[i];
        if (c == '{') {
            v.t = JV::OBJ; i++; ws(); if (i < s.size() && s[i] == '}') { i++; return v; }
            while (ok) {
                ws(); if (i >= s.size() || s[i] != '"') { ok = false; break; }
                std::string key = string(); ws(); if (!ok || i >= s.size() || s[i] != ':') { ok = false; break; }
                i++; JV e = value(depth + 1); if (!ok) break;
                v.k.push_back(key); v.a.push_back(std::move(e)); ws();
                if (i < s.size() && s[i] == ',') { i++; continue; }
                if (i < s.size() && s[i] == '}') { i++; break; }
                ok = false;
            }
        } else if (c == '[') {
            v.t = JV::ARR; i++; ws(); if (i < s.size() && s[i] == ']') { i++; return v; }
            while (ok) {
                JV e = value(depth + 1); if (!ok) break;
                v.a.push_back(std::move(e)); ws();
                if (i < s.size() && s[i] == ',') { i++; continue; }
                if (i < s.size() && s[i] == ']') { i++; break; }
                ok = false;
            }
        } else if (c == '"') { v.t = JV::STR; v.s = string(); }
        else if (c == 't') { if (lit("true")) v = JV(true); }
        else if (c == 'f') { if (lit("false")) v = JV(false); }
        else if (c == 'n') lit("null");
        else if (c == '-' || (c >= '0' && c <= '9')) {
            size_t a = i; while (i < s.size() && (strchr("+-.eE", s[i]) || (s[i] >= '0' && s[i] <= '9'))) i++;
            v.t = JV::NUM; v.s = s.substr(a, i - a); char* end = 0; v.n = strtod(v.s.c_str(), &end); if (*end || !std::isfinite(v.n)) ok = false;
        } else ok = false;
        return v;
    }
};
static bool jsonParse(const std::string& s, JV& out) { JParse p(s); out = p.value(0); p.ws(); return p.ok && p.i == s.size(); }

static std::string base64(const u8* d, size_t n) {
    static const char* A = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string o; o.reserve((n + 2) / 3 * 4);
    for (size_t i = 0; i < n; i += 3) {
        u32 v = (u32)d[i] << 16 | (i + 1 < n ? (u32)d[i + 1] << 8 : 0) | (i + 2 < n ? d[i + 2] : 0);
        o += A[v >> 18]; o += A[v >> 12 & 63]; o += i + 1 < n ? A[v >> 6 & 63] : '='; o += i + 2 < n ? A[v & 63] : '=';
    }
    return o;
}
static bool unbase64(const std::string& s, std::vector<u8>& out) {
    out.clear(); u32 v = 0; int bits = 0;
    for (char c : s) {
        if (c == '=') break;
        int d = c >= 'A' && c <= 'Z' ? c - 'A' : c >= 'a' && c <= 'z' ? c - 'a' + 26 : c >= '0' && c <= '9' ? c - '0' + 52 : c == '+' || c == '-' ? 62 : c == '/' || c == '_' ? 63 : -1;
        if (d < 0) return false;
        v = v << 6 | (u32)d; bits += 6; if (bits >= 8) { bits -= 8; out.push_back((u8)(v >> bits)); }
    }
    return true;
}
