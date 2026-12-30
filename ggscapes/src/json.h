// json.h - just enough JSON for talking to AI programs: reading, writing, and looking things up without ever crashing on what is missing.
#pragma once
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>

struct Json {
    enum Type { NUL, BOOL, NUM, STR, ARR, OBJ } t = NUL;
    double n = 0; // also 0 or 1 for a BOOL
    std::string s;
    std::vector<std::string> k; // names of what is in an object, in the order they came
    std::vector<Json> a;

    Json() {}
    Json(const char* v) : t(STR), s(v) {}
    Json(const std::string& v) : t(STR), s(v) {}
    Json(bool v) : t(BOOL), n(v) {}
    Json(int v) : t(NUM), n(v) {}
    Json(unsigned v) : t(NUM), n(v) {}
    Json(float v) : t(NUM), n(v) {}
    Json(double v) : t(NUM), n(v) {}
    static Json arr() {
        Json j;
        j.t = ARR;
        return j;
    }
    static Json obj() {
        Json j;
        j.t = OBJ;
        return j;
    }
    Json& set(const std::string& name, const Json& v) {
        t = OBJ;
        for (size_t i = 0; i < k.size(); i++)
            if (k[i] == name) {
                a[i] = v;
                return *this;
            }
        k.push_back(name);
        a.push_back(v);
        return *this;
    }
    Json& add(const Json& v) {
        t = ARR;
        a.push_back(v);
        return *this;
    }
    static const Json& none() {
        static const Json z;
        return z;
    }
    const Json& operator[](const char* name) const {
        if (t == OBJ)
            for (size_t i = 0; i < k.size(); i++)
                if (k[i] == name) return a[i];
        return none();
    }
    const Json& at(size_t i) const { return i < a.size() ? a[i] : none(); }
    Json* get(const char* name) {
        for (size_t i = 0; t == OBJ && i < k.size(); i++)
            if (k[i] == name) return &a[i];
        return 0;
    }
    bool has(const char* name) const { return (*this)[name].t != NUL; }
    bool isNum() const { return t == NUM; }
    double num(double def = 0) const { // small models like to put numbers into quotes
        if (t == NUM || t == BOOL) return n;
        if (t != STR) return def;
        char* e = 0;
        const double v = strtod(s.c_str(), &e);
        return e != s.c_str() ? v : def;
    }
    bool flag(bool def = false) const {
        if (t == BOOL || t == NUM) return n != 0;
        if (t == STR) return s == "true" || s == "yes" || s == "on" || s == "1";
        return def;
    }
    std::string str(const std::string& def = "") const { return t == STR ? s : t == NUL ? def : dump(); }

    static void quote(const std::string& v, std::string& o) {
        o += '"';
        for (char c : v) {
            const unsigned char u = (unsigned char)c;
            if (c == '"' || c == '\\') o += '\\', o += c;
            else if (c == '\n') o += "\\n";
            else if (c == '\r') o += "\\r";
            else if (c == '\t') o += "\\t";
            else if (u < 32) {
                char b[8];
                snprintf(b, sizeof b, "\\u%04x", u);
                o += b;
            } else o += c;
        }
        o += '"';
    }
    void write(std::string& o) const {
        char b[40];
        if (t == NUL) o += "null";
        else if (t == BOOL) o += n != 0 ? "true" : "false";
        else if (t == NUM) {
            if (!(fabs(n) < 1e300)) o += "null";
            else if (n == floor(n) && fabs(n) < 1e15) snprintf(b, sizeof b, "%.0f", n), o += b;
            else snprintf(b, sizeof b, "%.7g", n), o += b;
        } else if (t == STR) quote(s, o);
        else {
            o += t == ARR ? '[' : '{';
            for (size_t i = 0; i < a.size(); i++) {
                if (i) o += ',';
                if (t == OBJ) quote(k[i], o), o += ':';
                a[i].write(o);
            }
            o += t == ARR ? ']' : '}';
        }
    }
    std::string dump() const {
        std::string o;
        write(o);
        return o;
    }

    struct Reader {
        const char *p, *e;
        void space() {
            while (p < e && (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r')) p++;
        }
        bool word(const char* w) {
            const size_t l = strlen(w);
            if ((size_t)(e - p) < l || strncmp(p, w, l)) return false;
            p += l;
            return true;
        }
        bool four(unsigned& c) {
            if (e - p < 4) return false;
            c = 0;
            for (int i = 0; i < 4; i++, p++) {
                const char d = *p;
                const int v = d >= '0' && d <= '9' ? d - '0' : d >= 'a' && d <= 'f' ? d - 'a' + 10 : d >= 'A' && d <= 'F' ? d - 'A' + 10 : -1;
                if (v < 0) return false;
                c = c * 16 + v;
            }
            return true;
        }
        static void utf(unsigned c, std::string& o) {
            if (c < 0x80) o += (char)c;
            else if (c < 0x800) o += (char)(0xC0 | c >> 6), o += (char)(0x80 | (c & 63));
            else if (c < 0x10000) o += (char)(0xE0 | c >> 12), o += (char)(0x80 | (c >> 6 & 63)), o += (char)(0x80 | (c & 63));
            else o += (char)(0xF0 | c >> 18), o += (char)(0x80 | (c >> 12 & 63)), o += (char)(0x80 | (c >> 6 & 63)), o += (char)(0x80 | (c & 63));
        }
        bool text(std::string& o) {
            p++;
            while (p < e && *p != '"') {
                if (*p != '\\') {
                    o += *p++;
                    continue;
                }
                if (++p >= e) return false;
                const char c = *p++;
                if (c == 'n') o += '\n';
                else if (c == 't') o += '\t';
                else if (c == 'r') o += '\r';
                else if (c == 'b') o += '\b';
                else if (c == 'f') o += '\f';
                else if (c == 'u') {
                    unsigned u, v;
                    if (!four(u)) return false;
                    if (u >= 0xD800 && u < 0xDC00 && e - p > 6 && p[0] == '\\' && p[1] == 'u') {
                        p += 2;
                        if (!four(v)) return false;
                        u = v >= 0xDC00 && v < 0xE000 ? 0x10000 + ((u - 0xD800) << 10) + (v - 0xDC00) : 0xFFFD;
                    } else if (u >= 0xD800 && u < 0xE000) u = 0xFFFD;
                    utf(u, o);
                } else if (c == '"' || c == '\\' || c == '/') o += c;
                else return false;
            }
            if (p >= e) return false;
            p++;
            return true;
        }
        bool value(Json& j, int deep) {
            space();
            if (p >= e || deep > 60) return false;
            if (*p == '"') return j.t = STR, text(j.s);
            if (*p == '{' || *p == '[') {
                const bool obj_ = *p == '{';
                j.t = obj_ ? OBJ : ARR;
                p++;
                space();
                if (p < e && *p == (obj_ ? '}' : ']')) return p++, true;
                for (;;) {
                    if (obj_) {
                        space();
                        std::string name;
                        if (p >= e || *p != '"' || !text(name)) return false;
                        space();
                        if (p >= e || *p++ != ':') return false;
                        j.k.push_back(name);
                    }
                    j.a.push_back(Json());
                    if (!value(j.a.back(), deep + 1)) return false;
                    space();
                    if (p >= e) return false;
                    const char c = *p++;
                    if (c == ',') continue;
                    return c == (obj_ ? '}' : ']');
                }
            }
            if (word("true")) return j.t = BOOL, j.n = 1, true;
            if (word("false")) return j.t = BOOL, true;
            if (word("null")) return true;
            if (*p != '-' && (*p < '0' || *p > '9')) return false;
            std::string d; // strtod would read past the end
            while (p < e && strchr("+-.0123456789eE", *p) && *p && d.size() < 60) d += *p++;
            char* end = 0;
            j.n = strtod(d.c_str(), &end);
            j.t = NUM;
            return end && !*end;
        }
    };
    static bool parse(const std::string& text, Json& j) {
        j = Json();
        Reader r = { text.data(), text.data() + text.size() };
        if (!r.value(j, 0)) return false;
        r.space();
        return r.p == r.e;
    }
};
static std::string base64(const std::string& d) {
    static const char* const C = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string o;
    o.reserve(d.size() * 4 / 3 + 4);
    for (size_t i = 0; i < d.size(); i += 3) {
        const unsigned a = (unsigned char)d[i], b = i + 1 < d.size() ? (unsigned char)d[i + 1] : 0, c = i + 2 < d.size() ? (unsigned char)d[i + 2] : 0, v = a << 16 | b << 8 | c;
        o += C[v >> 18];
        o += C[v >> 12 & 63];
        o += i + 1 < d.size() ? C[v >> 6 & 63] : '=';
        o += i + 2 < d.size() ? C[v & 63] : '=';
    }
    return o;
}
