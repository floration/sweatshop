// glsl.h - a small GLSL compiler: source text in, SPIR-V out. No tools or libraries needed, so graphs compile on any PC.
// One pass, no syntax tree: expressions are written out as they are read. What it does not know is listed in nodes\NODES.txt.
#pragma once
#include "base.h"
#include <map>
#include <string>
#include <unordered_map>

namespace glsl {
struct Error {
    std::string what;
    int line;
};
typedef std::vector<u32> Code;
enum { T_VOID, T_BOOL, T_INT, T_UINT, T_FLOAT, T_SAMPLER };
enum { SC_UNIFORMCONST = 0, SC_INPUT = 1, SC_UNIFORM = 2, SC_OUTPUT = 3, SC_PRIVATE = 6, SC_FUNCTION = 7, SC_PUSH = 9 };

struct Ty {
    int b, n, c, arr; // base, components, columns, how many in an array (0: not one)
    bool operator==(const Ty& o) const { return b == o.b && n == o.n && c == o.c && arr == o.arr; }
    bool operator!=(const Ty& o) const { return !(*this == o); }
    bool scalar() const { return n == 1 && c == 1 && !arr; }
    bool vec() const { return n > 1 && c == 1 && !arr; }
    bool mat() const { return c > 1 && !arr; }
};
static Ty ty(int b, int n = 1, int c = 1, int arr = 0) {
    Ty t = { b, n, c, arr };
    return t;
}
struct Tok {
    char k; // i name, n whole number, u unsigned, f float, p sign, e end
    std::string s;
    int line;
};
inline bool idc(char c) { return isalnum((u8)c) || c == '_'; }

inline std::vector<Tok> lex(const std::string& src) {
    std::vector<Tok> out;
    int line = 1;
    size_t i = 0, n = src.size();
    static const char* const P3[] = { "<<=", ">>=" };
    static const char* const P2[] = { "++", "--", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<", ">>", "<=", ">=", "==", "!=", "&&", "||", "^^" };
    while (i < n) {
        char c = src[i];
        if (c == '\n') {
            line++;
            i++;
        } else if (isspace((u8)c))
            i++;
        else if (c == '/' && i + 1 < n && src[i + 1] == '/')
            while (i < n && src[i] != '\n') i++;
        else if (c == '/' && i + 1 < n && src[i + 1] == '*') {
            i += 2;
            while (i + 1 < n && !(src[i] == '*' && src[i + 1] == '/')) line += src[i++] == '\n';
            i += 2;
        } else if (c == '#') { // directives were dealt with before; #version and #extension mean nothing here
            while (i < n && src[i] != '\n') i++;
        } else if (isalpha((u8)c) || c == '_') {
            size_t a = i;
            while (i < n && idc(src[i])) i++;
            out.push_back({ 'i', src.substr(a, i - a), line });
        } else if (isdigit((u8)c) || (c == '.' && i + 1 < n && isdigit((u8)src[i + 1]))) {
            size_t a = i;
            char k = 'n';
            if (c == '0' && i + 1 < n && (src[i + 1] == 'x' || src[i + 1] == 'X')) {
                i += 2;
                while (i < n && isxdigit((u8)src[i])) i++;
            } else {
                while (i < n && isdigit((u8)src[i])) i++;
                if (i < n && src[i] == '.') {
                    k = 'f';
                    i++;
                    while (i < n && isdigit((u8)src[i])) i++;
                }
                if (i < n && (src[i] == 'e' || src[i] == 'E')) {
                    k = 'f';
                    i++;
                    if (i < n && (src[i] == '+' || src[i] == '-')) i++;
                    while (i < n && isdigit((u8)src[i])) i++;
                }
            }
            std::string s = src.substr(a, i - a);
            if (i < n && (src[i] == 'u' || src[i] == 'U')) {
                k = 'u';
                i++;
            } else if (i < n && (src[i] == 'f' || src[i] == 'F')) {
                k = 'f';
                i++;
            }
            out.push_back({ k, s, line });
        } else {
            std::string s(1, c);
            for (const char* p : P2)
                if (!src.compare(i, 2, p)) s = p;
            for (const char* p : P3)
                if (!src.compare(i, 3, p)) s = p;
            i += s.size();
            out.push_back({ 'p', s, line });
        }
    }
    out.push_back({ 'e', "the end of the file", line });
    return out;
}

// ---- #define and friends. Works on text, so that comments and layout stay as they were for exported files.
struct Macro {
    bool fn;
    std::vector<std::string> par;
    std::string body;
};
struct Preproc {
    std::map<std::string, Macro> m;

    std::string expand(const std::string& s, int depth = 0) {
        if (depth > 24) return s;
        std::string o;
        size_t i = 0, n = s.size();
        while (i < n) {
            if (s[i] == '/' && i + 1 < n && s[i + 1] == '/') {
                while (i < n && s[i] != '\n') o += s[i++];
                continue;
            }
            if (s[i] == '/' && i + 1 < n && s[i + 1] == '*') {
                size_t e = s.find("*/", i + 2);
                e = e == std::string::npos ? n : e + 2;
                o.append(s, i, e - i);
                i = e;
                continue;
            }
            if (isdigit((u8)s[i])) {
                while (i < n && (idc(s[i]) || s[i] == '.')) o += s[i++];
                continue;
            }
            if (!isalpha((u8)s[i]) && s[i] != '_') {
                o += s[i++];
                continue;
            }
            size_t a = i;
            while (i < n && idc(s[i])) i++;
            std::string id = s.substr(a, i - a);
            auto it = m.find(id);
            if (it == m.end()) {
                o += id;
                continue;
            }
            const Macro mc = it->second;
            if (!mc.fn) {
                m.erase(id); // a macro is not expanded inside itself
                o += expand(mc.body, depth + 1);
                m[id] = mc;
                continue;
            }
            size_t j = i;
            while (j < n && isspace((u8)s[j])) j++;
            if (j >= n || s[j] != '(') {
                o += id;
                continue;
            }
            std::vector<std::string> arg(1);
            int d = 0;
            for (; j < n; j++) {
                char c = s[j];
                if (c == '(' && d++ == 0) continue;
                if (c == ')' && --d == 0) break;
                if (c == ',' && d == 1) arg.push_back("");
                else arg.back() += c;
            }
            i = j + 1;
            for (std::string& x : arg) {
                x = expand(x, depth + 1);
                while (!x.empty() && isspace((u8)x[0])) x.erase(0, 1);
                while (!x.empty() && isspace((u8)x.back())) x.pop_back();
            }
            std::string b;
            for (size_t k = 0; k < mc.body.size();) {
                if (isalpha((u8)mc.body[k]) || mc.body[k] == '_') {
                    size_t q = k;
                    while (k < mc.body.size() && idc(mc.body[k])) k++;
                    std::string w = mc.body.substr(q, k - q);
                    for (size_t z = 0; z < mc.par.size() && z < arg.size(); z++)
                        if (mc.par[z] == w) {
                            w = arg[z];
                            break;
                        }
                    b += w;
                } else if (mc.body[k] == '#' && k + 1 < mc.body.size() && mc.body[k + 1] == '#') {
                    while (!b.empty() && isspace((u8)b.back())) b.pop_back();
                    k += 2;
                    while (k < mc.body.size() && isspace((u8)mc.body[k])) k++;
                } else
                    b += mc.body[k++];
            }
            m.erase(id);
            o += expand(b, depth + 1);
            m[id] = mc;
        }
        return o;
    }
    std::string run(const std::string& src) {
        std::string o, part;
        std::vector<int> on(1, 1); // 1 reading, 0 skipping, 2 skipping for good
        auto live = [&]() {
            for (int v : on)
                if (v != 1) return false;
            return true;
        };
        auto flush = [&]() {
            o += expand(part);
            part.clear();
        };
        size_t i = 0;
        while (i < src.size()) {
            size_t e = src.find('\n', i);
            if (e == std::string::npos) e = src.size();
            std::string ln = src.substr(i, e - i);
            i = e + 1;
            size_t q = ln.find_first_not_of(" \t\r");
            if (q == std::string::npos || ln[q] != '#') {
                if (live()) part += ln;
                part += '\n';
                continue;
            }
            while (!ln.empty() && (ln.back() == '\\' || ln.back() == '\r')) {
                bool more = ln.back() == '\\';
                ln.pop_back();
                if (!more || i >= src.size()) continue;
                e = src.find('\n', i);
                if (e == std::string::npos) e = src.size();
                ln += " " + src.substr(i, e - i);
                i = e + 1;
                part += '\n';
            }
            for (size_t c = ln.find("//"); c != std::string::npos; c = ln.find("//")) ln.erase(c);
            for (size_t c = ln.find("/*"); c != std::string::npos; c = ln.find("/*")) {
                size_t z = ln.find("*/", c);
                ln.erase(c, z == std::string::npos ? z : z + 2 - c);
            }
            size_t p = q + 1;
            auto word = [&]() {
                while (p < ln.size() && isspace((u8)ln[p])) p++;
                size_t a = p;
                while (p < ln.size() && idc(ln[p])) p++;
                return ln.substr(a, p - a);
            };
            std::string d = word();
            if (d == "ifdef" || d == "ifndef") on.push_back((m.count(word()) != 0) == (d == "ifdef"));
            else if (d == "if") {
                std::string r = p < ln.size() ? ln.substr(p) : "";
                bool neg = r.find('!') != std::string::npos;
                size_t df = r.find("defined");
                bool v;
                if (df != std::string::npos) {
                    p = ln.find("defined") + 7;
                    while (p < ln.size() && !idc(ln[p])) p++;
                    v = (m.count(word()) != 0) != neg;
                } else
                    v = atoi(expand(r).c_str()) != 0;
                on.push_back(v);
            } else if (d == "else") {
                if (on.size() > 1) on.back() = !on.back();
            } else if (d == "endif") {
                if (on.size() > 1) on.pop_back();
            } else if (live() && d == "define") {
                flush();
                std::string name = word();
                Macro mc;
                mc.fn = p < ln.size() && ln[p] == '(';
                if (mc.fn) {
                    size_t z = ln.find(')', p);
                    std::string w;
                    for (p++; p <= z && p < ln.size(); p++) {
                        if (idc(ln[p])) w += ln[p];
                        else if (!w.empty()) {
                            mc.par.push_back(w);
                            w.clear();
                        }
                    }
                    p = z + 1;
                }
                mc.body = p < ln.size() ? ln.substr(p) : "";
                while (!mc.body.empty() && isspace((u8)mc.body[0])) mc.body.erase(0, 1);
                while (!mc.body.empty() && isspace((u8)mc.body.back())) mc.body.pop_back();
                m[name] = mc;
            } else if (live() && d == "undef") {
                flush();
                m.erase(word());
            }
            part += '\n';
        }
        flush();
        return o;
    }
};

// ---- the compiler
struct Compiler {
    struct E { // a value, or a place that can be read and written
        Ty t, bt; // its type; for a place the type before a swizzle
        u32 id;
        bool lv, ro;
        int sc;
        std::vector<u32> ix;
        u8 sw[4];
        int nsw;
    };
    struct Sym {
        E e;
        bool konst; // e is a plain constant value
    };
    struct Param {
        Ty t;
        int dir; // 0 in, 1 out, 2 inout
    };
    struct Fn {
        u32 id;
        Ty ret;
        std::vector<Param> p;
    };
    std::vector<Tok> tk;
    size_t at;
    bool vertex;
    u32 next = 1, glslSet = 0;
    Code names, decor, types, funcs, prologue, mainVars;
    Code *cur = 0, *vars = 0;
    int flow = 0; // counts calls, lookups and blocks written
    bool dead = false, inMain = false;
    Ty retT;
    std::vector<u32> iface, brk, cont;
    std::map<std::vector<u32>, u32> uniq; // types and constants, each only once
    std::unordered_map<u32, u32> bits; // the value of number constants
    std::unordered_map<u32, Ty> consts;
    std::vector<std::unordered_map<std::string, Sym>> scope;
    std::unordered_map<std::string, std::vector<Fn>> fns;
    u32 mainId = 0;

    [[noreturn]] void fail(const std::string& w) {
        Error e = { w, tk.empty() ? 0 : tk[at < tk.size() ? at : tk.size() - 1].line };
        throw e;
    }
    // ---- writing
    static void put(Code& o, u32 op, std::initializer_list<u32> a, const u32* more = 0, size_t n = 0) {
        o.push_back((u32)(1 + a.size() + n) << 16 | op);
        o.insert(o.end(), a.begin(), a.end());
        if (n) o.insert(o.end(), more, more + n);
    }
    static void putStr(std::vector<u32>& o, const char* s) {
        size_t n = strlen(s) + 1, w = (n + 3) / 4, a = o.size();
        o.resize(a + w, 0);
        memcpy(&o[a], s, n);
    }
    void live() { // code after a return or break still needs a block to stand in
        if (!dead) return;
        label(next++);
    }
    void label(u32 id) {
        put(*cur, 248, { id });
        dead = false;
        flow++;
    }
    void branch(u32 to) {
        if (!dead) put(*cur, 249, { to });
        dead = true;
    }
    u32 emit(u32 op, u32 type, std::initializer_list<u32> a, const u32* more = 0, size_t n = 0) {
        live();
        u32 id = next++;
        cur->push_back((u32)(3 + a.size() + n) << 16 | op);
        cur->push_back(type);
        cur->push_back(id);
        cur->insert(cur->end(), a.begin(), a.end());
        if (n) cur->insert(cur->end(), more, more + n);
        return id;
    }
    u32 once(u32 op, const std::vector<u32>& a, bool typed) { // types: op result args. constants: op type result args
        std::vector<u32> k(1, op);
        k.insert(k.end(), a.begin(), a.end());
        auto it = uniq.find(k);
        if (it != uniq.end()) return it->second;
        u32 id = next++;
        types.push_back((u32)(2 + a.size()) << 16 | op);
        size_t i = 0;
        if (typed) types.push_back(a[i++]);
        types.push_back(id);
        for (; i < a.size(); i++) types.push_back(a[i]);
        uniq[k] = id;
        return id;
    }
    u32 tid(Ty t) {
        if (t.arr) {
            Ty e = t;
            e.arr = 0;
            u32 et = tid(e), len = cu((u32)t.arr);
            return once(28, { et, len }, false);
        }
        if (t.b == T_SAMPLER) {
            u32 im = once(25, { tid(ty(T_FLOAT)), 1, 0, 0, 0, 1, 0 }, false);
            return once(27, { im }, false);
        }
        if (t.c > 1) return once(24, { tid(ty(t.b, t.n)), (u32)t.c }, false);
        if (t.n > 1) return once(23, { tid(ty(t.b)), (u32)t.n }, false);
        switch (t.b) {
        case T_VOID: return once(19, {}, false);
        case T_BOOL: return once(20, {}, false);
        case T_INT: return once(21, { 32, 1 }, false);
        case T_UINT: return once(21, { 32, 0 }, false);
        }
        return once(22, { 32 }, false);
    }
    u32 ptr(int sc, Ty t) { return once(32, { (u32)sc, tid(t) }, false); }
    u32 num(int b, u32 v) {
        u32 id = b == T_BOOL ? once(v ? 41 : 42, { tid(ty(T_BOOL)) }, true) : once(43, { tid(ty(b)), v }, true);
        bits[id] = v;
        consts[id] = ty(b);
        return id;
    }
    u32 cf(float f) {
        u32 v;
        memcpy(&v, &f, 4);
        return num(T_FLOAT, v);
    }
    u32 ci(int v) { return num(T_INT, (u32)v); }
    u32 cu(u32 v) {
        u32 id = once(43, { once(21, { 32, 0 }, false), v }, true);
        bits[id] = v;
        consts[id] = ty(T_UINT);
        return id;
    }
    static float asF(u32 v) {
        float f;
        memcpy(&f, &v, 4);
        return f;
    }
    // ---- values
    static E val(u32 id, Ty t) {
        E e = {};
        e.id = id;
        e.t = e.bt = t;
        return e;
    }
    static E place(u32 id, Ty t, int sc, bool ro = false) {
        E e = val(id, t);
        e.lv = true;
        e.sc = sc;
        e.ro = ro;
        return e;
    }
    u32 chain(const E& e, Ty t, u32 last = 0) {
        std::vector<u32> x = e.ix;
        if (last) x.push_back(last);
        return x.empty() ? e.id : emit(65, ptr(e.sc, t), { e.id }, x.data(), x.size());
    }
    E load(const E& e) {
        if (!e.lv) return e;
        if (e.nsw == 1) return val(emit(61, tid(e.t), { chain(e, e.t, ci(e.sw[0])) }), e.t);
        u32 v = emit(61, tid(e.bt), { chain(e, e.bt) });
        if (!e.nsw) return val(v, e.t);
        u32 s[4] = { e.sw[0], e.sw[1], e.sw[2], e.sw[3] };
        return val(emit(79, tid(e.t), { v, v }, s, e.nsw), e.t);
    }
    void store(const E& to, u32 v) {
        if (!to.lv || to.ro) fail("this cannot be changed");
        live();
        if (!to.nsw) {
            u32 p = chain(to, to.bt);
            put(*cur, 62, { p, v });
        } else if (to.nsw == 1) {
            u32 p = chain(to, to.t, ci(to.sw[0]));
            put(*cur, 62, { p, v });
        } else {
            u32 p = chain(to, to.bt), old = emit(61, tid(to.bt), { p }), s[4];
            for (int i = 0; i < to.bt.n; i++) {
                s[i] = i;
                for (int j = 0; j < to.nsw; j++)
                    if (to.sw[j] == i) s[i] = to.bt.n + j;
            }
            u32 n = emit(79, tid(to.bt), { old, v }, s, to.bt.n);
            put(*cur, 62, { p, n });
        }
    }
    E variable(Ty t) {
        u32 p = ptr(SC_FUNCTION, t), id = next++;
        put(*vars, 59, { p, id, SC_FUNCTION });
        return place(id, t, SC_FUNCTION);
    }
    bool isConst(const E& e) { return !e.lv && consts.count(e.id); }
    E build(Ty t, const std::vector<u32>& c) { // vectors, matrices and arrays out of their parts
        bool k = true;
        for (u32 i : c) k = k && consts.count(i);
        if (!k) return val(emit(80, tid(t), {}, c.data(), c.size()), t);
        std::vector<u32> a(1, tid(t));
        a.insert(a.end(), c.begin(), c.end());
        u32 id = once(44, a, true);
        consts[id] = t;
        return val(id, t);
    }
    E splat(const E& e, int n) {
        if (n == 1) return e;
        return build(ty(e.t.b, n), std::vector<u32>(n, e.id));
    }
    E conv(const E& x, int to) {
        E e = load(x);
        if (e.t.b == to) return e;
        if (e.t.arr || e.t.b == T_VOID || e.t.b == T_SAMPLER || to == T_SAMPLER) fail("these types do not fit together");
        Ty t = e.t;
        t.b = to;
        auto b = bits.find(e.id);
        if (b != bits.end() && e.t.scalar()) { // a number that is known already
            u32 v = b->second;
            double d = e.t.b == T_FLOAT ? asF(v) : e.t.b == T_INT ? (double)(int)v : (double)v;
            if (to == T_FLOAT) return val(cf((float)d), t);
            if (to == T_INT) return val(ci(e.t.b == T_FLOAT ? (int)d : (int)v), t);
            if (to == T_UINT) return val(cu(e.t.b == T_FLOAT ? (u32)(i64)d : v), t);
            return val(num(T_BOOL, d != 0), t);
        }
        if (e.t.c > 1) fail("matrices are always float");
        u32 r = tid(t);
        if (e.t.b == T_BOOL) {
            E a = splat(val(to == T_FLOAT ? cf(1) : to == T_INT ? ci(1) : cu(1), ty(to)), t.n), z = splat(val(to == T_FLOAT ? cf(0) : to == T_INT ? ci(0) : cu(0), ty(to)), t.n);
            return val(emit(169, r, { e.id, a.id, z.id }), t);
        }
        if (to == T_BOOL) {
            E z = splat(val(e.t.b == T_FLOAT ? cf(0) : e.t.b == T_INT ? ci(0) : cu(0), ty(e.t.b)), t.n);
            return val(emit(e.t.b == T_FLOAT ? 183 : 171, r, { e.id, z.id }), t);
        }
        u32 op = to == T_FLOAT ? (e.t.b == T_INT ? 111 : 112) : e.t.b == T_FLOAT ? (to == T_INT ? 110 : 109) : 124;
        return val(emit(op, r, { e.id }), t);
    }
    E as(const E& x, Ty t) { // what GLSL converts without being asked
        if (x.t == t) return load(x);
        if (x.t.n != t.n || x.t.c != t.c || x.t.arr != t.arr || x.t.arr || x.t.b == T_BOOL || t.b == T_BOOL || t.b < x.t.b) fail("expected " + name(t) + ", got " + name(x.t));
        return conv(x, t.b);
    }
    static std::string name(Ty t) {
        static const char* const B[] = { "void", "bool", "int", "uint", "float", "sampler2D" };
        static const char* const V[] = { "", "bvec", "ivec", "uvec", "vec", "" };
        std::string s = t.c > 1 ? "mat" + std::to_string(t.c) : t.n > 1 ? V[t.b] + std::to_string(t.n) : B[t.b];
        return t.arr ? s + "[" + std::to_string(t.arr) + "]" : s;
    }
    E part(const E& v, int i) {
        Ty t = v.t.c > 1 ? ty(v.t.b, v.t.n) : ty(v.t.b);
        if (v.t.scalar()) return v;
        return val(emit(81, tid(t), { v.id, (u32)i }), t);
    }
    E ext(u32 op, Ty t, std::initializer_list<u32> a) {
        u32 x[2] = { glslSet, op };
        live();
        u32 id = next++;
        cur->push_back((u32)(5 + a.size()) << 16 | 12);
        cur->push_back(tid(t));
        cur->push_back(id);
        cur->push_back(x[0]);
        cur->push_back(x[1]);
        cur->insert(cur->end(), a.begin(), a.end());
        return val(id, t);
    }
    // ---- reading
    const Tok& peek(int k = 0) { return tk[at + k < tk.size() ? at + k : tk.size() - 1]; }
    bool is(const char* s) { return tk[at].k != 'e' && tk[at].s == s; }
    bool eat(const char* s) {
        if (!is(s)) return false;
        at++;
        return true;
    }
    void need(const char* s) {
        if (!eat(s)) fail(std::string("expected ") + s + " but found " + tk[at].s);
    }
    std::string ident() {
        if (tk[at].k != 'i') fail("expected a name but found " + tk[at].s);
        return tk[at++].s;
    }
    static bool typeName(const std::string& s, Ty& t) {
        static const std::unordered_map<std::string, Ty> M = {
            { "void", ty(T_VOID) }, { "bool", ty(T_BOOL) }, { "int", ty(T_INT) }, { "uint", ty(T_UINT) }, { "float", ty(T_FLOAT) }, { "sampler2D", ty(T_SAMPLER) },
            { "vec2", ty(T_FLOAT, 2) }, { "vec3", ty(T_FLOAT, 3) }, { "vec4", ty(T_FLOAT, 4) }, { "ivec2", ty(T_INT, 2) }, { "ivec3", ty(T_INT, 3) }, { "ivec4", ty(T_INT, 4) },
            { "uvec2", ty(T_UINT, 2) }, { "uvec3", ty(T_UINT, 3) }, { "uvec4", ty(T_UINT, 4) }, { "bvec2", ty(T_BOOL, 2) }, { "bvec3", ty(T_BOOL, 3) }, { "bvec4", ty(T_BOOL, 4) },
            { "mat2", ty(T_FLOAT, 2, 2) }, { "mat3", ty(T_FLOAT, 3, 3) }, { "mat4", ty(T_FLOAT, 4, 4) } };
        auto it = M.find(s);
        if (it == M.end()) return false;
        t = it->second;
        return true;
    }
    int constInt() {
        E e = load(ternary());
        auto b = bits.find(e.id);
        if (b == bits.end() || (e.t.b != T_INT && e.t.b != T_UINT)) fail("the size of an array must be a fixed whole number");
        return (int)b->second;
    }
    Ty type(bool* open = 0) { // with an array size right after the name, if there is one
        Ty t;
        if (tk[at].k != 'i' || !typeName(tk[at].s, t)) fail("expected a type but found " + tk[at].s);
        at++;
        dims(t, open);
        return t;
    }
    void dims(Ty& t, bool* open = 0) {
        if (!eat("[")) return;
        if (t.arr) fail("arrays of arrays are not supported");
        if (is("]")) {
            if (!open) fail("this array needs a size");
            *open = true;
        } else
            t.arr = constInt();
        need("]");
        if (is("[")) fail("arrays of arrays are not supported");
    }
    Sym* find(const std::string& s) {
        for (size_t i = scope.size(); i-- > 0;) {
            auto it = scope[i].find(s);
            if (it != scope[i].end()) return &it->second;
        }
        return 0;
    }
    // ---- expressions
    E construct(Ty t, bool open) {
        need("(");
        std::vector<E> a;
        while (!is(")")) {
            a.push_back(load(assign()));
            if (!eat(",")) break;
        }
        need(")");
        if (t.arr || open) {
            Ty e = t;
            e.arr = 0;
            t.arr = open ? (int)a.size() : t.arr;
            if ((int)a.size() != t.arr) fail("this array has " + std::to_string(t.arr) + " places but gets " + std::to_string(a.size()) + " values");
            std::vector<u32> c;
            for (E& x : a) c.push_back(as(x, e).id);
            return build(t, c);
        }
        if (a.empty()) fail(name(t) + "() needs a value");
        if (t.scalar()) return conv(part(conv(a[0], t.b), 0), t.b);
        if (t.c > 1) {
            std::vector<u32> cols;
            if (a.size() == 1 && a[0].t.c > 1) { // a matrix out of another
                for (int c = 0; c < t.c; c++) {
                    std::vector<u32> r;
                    E s = c < a[0].t.c ? part(a[0], c) : a[0];
                    for (int i = 0; i < t.n; i++) r.push_back(c < a[0].t.c && i < a[0].t.n ? part(s, i).id : cf(i == c ? 1.0f : 0.0f));
                    cols.push_back(build(ty(T_FLOAT, t.n), r).id);
                }
                return build(t, cols);
            }
            std::vector<u32> f;
            for (E& x : a) {
                E v = conv(x, T_FLOAT);
                for (int i = 0; i < v.t.n; i++) f.push_back(part(v, i).id);
            }
            if (a.size() == 1 && a[0].t.scalar()) {
                u32 d = f[0];
                f.clear();
                for (int i = 0; i < t.c * t.n; i++) f.push_back(i / t.n == i % t.n ? d : cf(0));
            }
            if ((int)f.size() != t.c * t.n) fail(name(t) + "() needs " + std::to_string(t.c * t.n) + " numbers, got " + std::to_string(f.size()));
            for (int c = 0; c < t.c; c++) cols.push_back(build(ty(T_FLOAT, t.n), std::vector<u32>(f.begin() + c * t.n, f.begin() + (c + 1) * t.n)).id);
            return build(t, cols);
        }
        if (a.size() == 1 && a[0].t.scalar()) return splat(conv(a[0], t.b), t.n);
        if (a.size() == 1 && a[0].t.vec() && a[0].t.n == t.n) return conv(a[0], t.b);
        std::vector<u32> c;
        for (E& x : a) {
            if (x.t.arr || x.t.c > 1) fail("a vector cannot be made out of " + name(x.t));
            E v = conv(x, t.b);
            for (int i = 0; i < v.t.n && (int)c.size() < t.n; i++) c.push_back(part(v, i).id);
        }
        if ((int)c.size() != t.n) fail(name(t) + "() needs " + std::to_string(t.n) + " numbers, got " + std::to_string(c.size()));
        return build(t, c);
    }
    E call(const std::string& f) {
        need("(");
        std::vector<E> a;
        while (!is(")")) {
            a.push_back(assign());
            if (!eat(",")) break;
        }
        need(")");
        auto it = fns.find(f);
        if (it == fns.end()) return builtin(f, a);
        const Fn* best = 0;
        int score = -1;
        for (const Fn& q : it->second) {
            if (q.p.size() != a.size()) continue;
            int s = 0;
            bool ok = true;
            for (size_t i = 0; i < a.size() && ok; i++) {
                Ty x = a[i].t, y = q.p[i].t;
                if (x == y) s += 4;
                else ok = !q.p[i].dir && x.n == y.n && x.c == y.c && x.arr == y.arr && !x.arr && x.b >= T_INT && y.b > x.b && y.b <= T_FLOAT;
            }
            if (ok && s > score) {
                best = &q;
                score = s;
            }
        }
        if (!best) {
            std::string s;
            for (E& x : a) s += (s.empty() ? "" : ", ") + name(x.t);
            fail(f + "(" + s + ") does not match any function with that name");
        }
        const Fn fn = *best;
        std::vector<u32> x;
        std::vector<std::pair<E, E>> back;
        for (size_t i = 0; i < a.size(); i++) {
            if (!fn.p[i].dir) {
                x.push_back(as(a[i], fn.p[i].t).id);
                continue;
            }
            E v = variable(fn.p[i].t);
            if (!a[i].lv || a[i].ro) fail("an out parameter needs a variable");
            if (fn.p[i].dir == 2) store(v, load(a[i]).id);
            back.push_back({ a[i], v });
            x.push_back(v.id);
        }
        u32 r = emit(57, tid(fn.ret), { fn.id }, x.data(), x.size());
        flow++;
        for (auto& b : back) store(b.first, load(b.second).id);
        return val(r, fn.ret);
    }
    E builtin(const std::string& f, std::vector<E>& a) {
        size_t n = a.size();
        auto want = [&](size_t k) {
            if (n != k) fail(f + "() takes " + std::to_string(k) + " values, got " + std::to_string(n));
        };
        for (E& x : a) x = load(x);
        int top = 0, w = 1;
        for (E& x : a) {
            if (x.t.arr) fail(f + "() cannot take an array");
            top = tmax(top, x.t.b);
            if (x.t.c == 1) w = tmax(w, x.t.n);
        }
        auto level = [&](int b) { // all to one base type, single numbers spread out
            for (E& x : a) {
                if (x.t.n != w && x.t.n != 1) fail(f + "(): the vectors have different sizes");
                x = conv(x, b);
                if (x.t.n < w) x = splat(x, w);
            }
        };
        static const std::unordered_map<std::string, int> ONE = { { "round", 1 }, { "roundEven", 2 }, { "trunc", 3 }, { "floor", 8 }, { "ceil", 9 }, { "fract", 10 }, { "radians", 11 }, { "degrees", 12 }, { "sin", 13 }, { "cos", 14 }, { "tan", 15 },
                                                                   { "asin", 16 }, { "acos", 17 }, { "sinh", 19 }, { "cosh", 20 }, { "tanh", 21 }, { "asinh", 22 }, { "acosh", 23 }, { "atanh", 24 }, { "exp", 27 }, { "log", 28 }, { "exp2", 29 }, { "log2", 30 }, { "sqrt", 31 },
                                                                   { "inversesqrt", 32 }, { "normalize", 69 } };
        auto o = ONE.find(f);
        if (o != ONE.end()) {
            want(1);
            level(T_FLOAT);
            return ext(o->second, a[0].t, { a[0].id });
        }
        if (f == "atan") {
            level(T_FLOAT);
            if (n == 2) return ext(25, a[0].t, { a[0].id, a[1].id });
            want(1);
            return ext(18, a[0].t, { a[0].id });
        }
        if (f == "abs" || f == "sign") {
            want(1);
            if (top == T_INT) return ext(f == "abs" ? 5 : 7, a[0].t, { a[0].id });
            level(T_FLOAT);
            return ext(f == "abs" ? 4 : 6, a[0].t, { a[0].id });
        }
        if (f == "min" || f == "max") {
            want(2);
            level(tmax(top, (int)T_INT));
            int k = top == T_FLOAT ? 0 : top == T_UINT ? 1 : 2;
            return ext((f == "min" ? 37 : 40) + k, a[0].t, { a[0].id, a[1].id });
        }
        if (f == "clamp") {
            want(3);
            level(tmax(top, (int)T_INT));
            return ext(43 + (top == T_FLOAT ? 0 : top == T_UINT ? 1 : 2), a[0].t, { a[0].id, a[1].id, a[2].id });
        }
        if (f == "mix") {
            want(3);
            if (a[2].t.b == T_BOOL) {
                E c = a[2];
                a.pop_back();
                level(top == T_BOOL ? T_BOOL : tmax(a[0].t.b, a[1].t.b));
                if (c.t.n < w) c = splat(c, w);
                return val(emit(169, tid(a[0].t), { c.id, a[1].id, a[0].id }), a[0].t);
            }
            level(T_FLOAT);
            return ext(46, a[0].t, { a[0].id, a[1].id, a[2].id });
        }
        static const std::unordered_map<std::string, int> TWO = { { "pow", 26 }, { "step", 48 }, { "reflect", 71 } };
        auto o2 = TWO.find(f);
        if (o2 != TWO.end()) {
            want(2);
            level(T_FLOAT);
            return ext(o2->second, a[0].t, { a[0].id, a[1].id });
        }
        if (f == "smoothstep" || f == "fma" || f == "faceforward") {
            want(3);
            level(T_FLOAT);
            return ext(f == "smoothstep" ? 49 : f == "fma" ? 50 : 70, a[0].t, { a[0].id, a[1].id, a[2].id });
        }
        if (f == "refract") {
            want(3);
            E k = conv(a[2], T_FLOAT);
            a.pop_back();
            level(T_FLOAT);
            return ext(72, a[0].t, { a[0].id, a[1].id, k.id });
        }
        if (f == "mod") {
            want(2);
            level(T_FLOAT);
            return val(emit(141, tid(a[0].t), { a[0].id, a[1].id }), a[0].t);
        }
        if (f == "dot") {
            want(2);
            level(T_FLOAT);
            return val(emit(w == 1 ? 133 : 148, tid(ty(T_FLOAT)), { a[0].id, a[1].id }), ty(T_FLOAT));
        }
        if (f == "length") {
            want(1);
            level(T_FLOAT);
            return ext(66, ty(T_FLOAT), { a[0].id });
        }
        if (f == "distance") {
            want(2);
            level(T_FLOAT);
            return ext(67, ty(T_FLOAT), { a[0].id, a[1].id });
        }
        if (f == "cross") {
            want(2);
            if (w != 3) fail("cross() needs two vec3");
            level(T_FLOAT);
            return ext(68, a[0].t, { a[0].id, a[1].id });
        }
        static const char* const REL[] = { "lessThan", "greaterThan", "lessThanEqual", "greaterThanEqual", "equal", "notEqual" };
        for (int i = 0; i < 6; i++)
            if (f == REL[i]) {
                want(2);
                level(tmax(top, (int)T_BOOL));
                static const char* const OPS[] = { "<", ">", "<=", ">=", "==", "!=" };
                return compare(OPS[i], a[0], a[1]);
            }
        if (f == "any" || f == "all") {
            want(1);
            if (a[0].t.b != T_BOOL) fail(f + "() needs a bvec");
            return w == 1 ? a[0] : val(emit(f == "any" ? 154 : 155, tid(ty(T_BOOL)), { a[0].id }), ty(T_BOOL));
        }
        if (f == "not") {
            want(1);
            return val(emit(168, tid(a[0].t), { a[0].id }), a[0].t);
        }
        if (f == "isnan" || f == "isinf") {
            want(1);
            Ty t = ty(T_BOOL, a[0].t.n);
            return val(emit(f == "isnan" ? 156 : 157, tid(t), { a[0].id }), t);
        }
        if (f == "floatBitsToInt" || f == "floatBitsToUint" || f == "intBitsToFloat" || f == "uintBitsToFloat") {
            want(1);
            if (f[0] == 'f') level(T_FLOAT);
            Ty t = ty(f == "floatBitsToInt" ? T_INT : f == "floatBitsToUint" ? T_UINT : T_FLOAT, a[0].t.n);
            return val(emit(124, tid(t), { a[0].id }), t);
        }
        if (f == "bitCount" || f == "bitfieldReverse") {
            want(1);
            Ty t = f[3] == 'C' ? ty(T_INT, a[0].t.n) : a[0].t;
            return val(emit(f[3] == 'C' ? 205 : 204, tid(t), { a[0].id }), t);
        }
        if (f == "transpose") {
            want(1);
            return val(emit(84, tid(a[0].t), { a[0].id }), a[0].t);
        }
        if (f == "determinant" || f == "inverse") {
            want(1);
            return ext(f[0] == 'd' ? 33 : 34, f[0] == 'd' ? ty(T_FLOAT) : a[0].t, { a[0].id });
        }
        if (f == "dFdx" || f == "dFdy" || f == "fwidth") {
            want(1);
            level(T_FLOAT);
            return val(emit(f == "dFdx" ? 207 : f == "dFdy" ? 208 : 209, tid(a[0].t), { a[0].id }), a[0].t);
        }
        if (f == "texture" || f == "textureLod") {
            if (n < 2 || a[0].t.b != T_SAMPLER) fail(f + "() needs a sampler and a place");
            E uv = as(a[1], ty(T_FLOAT, 2));
            E lod = f == "texture" ? val(cf(0), ty(T_FLOAT)) : as(a[2], ty(T_FLOAT)); // every picture here has a single level
            flow++;
            return val(emit(88, tid(ty(T_FLOAT, 4)), { a[0].id, uv.id, 2, lod.id }), ty(T_FLOAT, 4));
        }
        fail("there is no function called " + f);
    }
    E primary() {
        const Tok t = tk[at];
        if (t.k == 'n' || t.k == 'u') {
            at++;
            u32 v = (u32)strtoul(t.s.c_str(), 0, 0);
            return t.k == 'u' ? val(cu(v), ty(T_UINT)) : val(ci((int)v), ty(T_INT));
        }
        if (t.k == 'f') {
            at++;
            return val(cf((float)strtod(t.s.c_str(), 0)), ty(T_FLOAT));
        }
        if (eat("(")) {
            E e = expr();
            need(")");
            return e;
        }
        if (t.k != 'i') fail("did not expect " + t.s + " here");
        if (t.s == "true" || t.s == "false") {
            at++;
            return val(num(T_BOOL, t.s == "true"), ty(T_BOOL));
        }
        Ty x;
        if (typeName(t.s, x)) {
            bool open = false;
            x = type(&open);
            return construct(x, open);
        }
        at++;
        Sym* s = find(t.s);
        if (is("(") && !s) return call(t.s);
        if (is("(")) fail(t.s + " is a variable here, not a function");
        if (!s) {
            at--;
            fail("nothing here is called " + t.s);
        }
        return s->e;
    }
    E postfix() {
        E e = primary();
        for (;;) {
            if (eat(".")) {
                std::string s = ident();
                if (s == "length" && e.t.arr) {
                    need("(");
                    need(")");
                    e = val(ci(e.t.arr), ty(T_INT));
                    continue;
                }
                if (e.t.arr || e.t.c > 1 || s.size() > 4) fail("." + s + " does not fit " + name(e.t));
                u8 q[4];
                for (size_t i = 0; i < s.size(); i++) {
                    static const char* const SETS[3] = { "xyzw", "rgba", "stpq" };
                    int k = -1;
                    for (const char* z : SETS)
                        if (const char* w = strchr(z, s[i])) k = (int)(w - z);
                    if (k < 0 || k >= e.t.n) fail("." + s + " does not fit " + name(e.t));
                    q[i] = (u8)k;
                }
                Ty t = ty(e.t.b, (int)s.size());
                if (e.t.scalar()) {
                    E v = load(e);
                    e = splat(v, t.n);
                } else if (e.lv) {
                    for (size_t i = 0; i < s.size(); i++) q[i] = e.nsw ? e.sw[q[i]] : q[i];
                    memcpy(e.sw, q, 4);
                    e.nsw = (int)s.size();
                    e.t = t;
                } else if (t.n == 1)
                    e = part(e, q[0]);
                else {
                    u32 w[4] = { q[0], q[1], q[2], q[3] };
                    e = val(emit(79, tid(t), { e.id, e.id }, w, t.n), t);
                }
            } else if (eat("[")) {
                E i = load(expr());
                need("]");
                if (!i.t.scalar() || (i.t.b != T_INT && i.t.b != T_UINT)) fail("an index must be a whole number");
                Ty t = e.t;
                if (t.arr) t.arr = 0;
                else if (t.c > 1) t = ty(t.b, t.n);
                else if (t.n > 1) t = ty(t.b);
                else fail(name(e.t) + " has no parts to pick from");
                auto k = bits.find(i.id);
                if (k != bits.end() && (int)k->second >= (e.t.arr ? e.t.arr : e.t.c > 1 ? e.t.c : e.t.n)) fail("the index is past the end");
                if (e.lv && !e.nsw) {
                    e.ix.push_back(i.id);
                    e.t = e.bt = t;
                    continue;
                }
                E v = load(e);
                if (k != bits.end()) e = val(emit(81, tid(t), { v.id, k->second }), t);
                else if (v.t.vec()) e = val(emit(77, tid(t), { v.id, i.id }), t);
                else {
                    E p = variable(v.t);
                    store(p, v.id);
                    p.ix.push_back(i.id);
                    p.t = p.bt = t;
                    e = load(p);
                }
            } else if (is("++") || is("--")) {
                E old = load(e), one = val(old.t.b == T_FLOAT ? cf(1) : old.t.b == T_INT ? ci(1) : cu(1), ty(old.t.b));
                store(e, arith(is("++") ? "+" : "-", old, one).id);
                at++;
                e = old;
            } else
                return e;
        }
    }
    E unary() {
        if (eat("+")) return load(unary());
        if (eat("-")) {
            E e = load(unary());
            auto b = bits.find(e.id);
            if (b != bits.end()) {
                if (e.t.b == T_FLOAT) return val(cf(-asF(b->second)), e.t);
                if (e.t.b == T_INT) return val(ci((int)(0u - b->second)), e.t);
            }
            if (e.t.b < T_INT || e.t.arr) fail("- does not work on " + name(e.t));
            if (e.t.c > 1) return arith("*", e, val(cf(-1), ty(T_FLOAT)));
            return val(emit(e.t.b == T_FLOAT ? 127 : 126, tid(e.t), { e.id }), e.t);
        }
        if (eat("!")) {
            E e = load(unary());
            if (e.t != ty(T_BOOL)) fail("! needs a bool");
            return val(emit(168, tid(e.t), { e.id }), e.t);
        }
        if (eat("~")) {
            E e = load(unary());
            if (e.t.b != T_INT && e.t.b != T_UINT) fail("~ needs a whole number");
            return val(emit(200, tid(e.t), { e.id }), e.t);
        }
        if (is("++") || is("--")) {
            bool up = is("++");
            at++;
            E e = unary(), old = load(e), one = val(old.t.b == T_FLOAT ? cf(1) : old.t.b == T_INT ? ci(1) : cu(1), ty(old.t.b));
            store(e, arith(up ? "+" : "-", old, one).id);
            return e;
        }
        return postfix();
    }
    E compare(const std::string& op, const E& a, const E& b) { // both of the same type already; one answer for each component
        Ty t = ty(T_BOOL, a.t.n);
        u32 c;
        int f = a.t.b == T_FLOAT ? 0 : a.t.b == T_INT ? 1 : 2;
        static const u32 LT[3] = { 184, 177, 176 }, GT[3] = { 186, 173, 172 }, LE[3] = { 188, 179, 178 }, GE[3] = { 190, 175, 174 };
        if (op == "==") c = a.t.b == T_BOOL ? 164 : f ? 170 : 180;
        else if (op == "!=") c = a.t.b == T_BOOL ? 165 : f ? 171 : 183;
        else {
            if (a.t.b == T_BOOL) fail(op + " does not work on bool");
            c = op == "<" ? LT[f] : op == ">" ? GT[f] : op == "<=" ? LE[f] : GE[f];
        }
        return val(emit(c, tid(t), { a.id, b.id }), t);
    }
    E arith(const std::string& op, E a, E b) {
        a = load(a);
        b = load(b);
        if (a.t.arr || b.t.arr || a.t.b == T_SAMPLER || b.t.b == T_SAMPLER || a.t.b == T_VOID || b.t.b == T_VOID) fail(op + " does not work on " + name(a.t) + " and " + name(b.t));
        char o = op[0];
        if (op == "==" || op == "!=") {
            if (a.t.n != b.t.n || a.t.c != 1 || b.t.c != 1 || (a.t.b == T_BOOL) != (b.t.b == T_BOOL)) fail(op + " cannot compare " + name(a.t) + " with " + name(b.t));
            int k = tmax(a.t.b, b.t.b);
            E r = compare(op, conv(a, k), conv(b, k));
            if (r.t.n == 1) return r;
            return val(emit(op == "==" ? 155 : 154, tid(ty(T_BOOL)), { r.id }), ty(T_BOOL));
        }
        if (a.t.b == T_BOOL || b.t.b == T_BOOL) fail(op + " does not work on bool");
        if (op == "<<" || op == ">>") {
            if (a.t.b == T_FLOAT || b.t.b == T_FLOAT) fail(op + " needs whole numbers");
            if (b.t.n < a.t.n) b = splat(b, a.t.n);
            auto x = bits.find(a.id), y = bits.find(b.id);
            if (o == '<' && x != bits.end() && y != bits.end()) return val(num(a.t.b, x->second << (y->second & 31)), a.t);
            return val(emit(o == '<' ? 196 : a.t.b == T_INT ? 195 : 194, tid(a.t), { a.id, b.id }), a.t);
        }
        int k = tmax(a.t.b, b.t.b);
        a = conv(a, k);
        b = conv(b, k);
        if (op == "<" || op == ">" || op == "<=" || op == ">=") {
            if (!a.t.scalar() || !b.t.scalar()) fail(op + " compares single numbers, not " + name(a.t) + " and " + name(b.t));
            return compare(op, a, b);
        }
        if (o == '&' || o == '|' || o == '^' || o == '%') {
            if (k == T_FLOAT) fail(op + " needs whole numbers");
            int n = tmax(a.t.n, b.t.n);
            if (a.t.n < n) a = splat(a, n);
            if (b.t.n < n) b = splat(b, n);
            return val(emit(o == '&' ? 199 : o == '|' ? 197 : o == '^' ? 198 : k == T_INT ? 138 : 137, tid(a.t), { a.id, b.id }), a.t);
        }
        if (a.t.c > 1 || b.t.c > 1) {
            if (o == '*') {
                if (a.t.c > 1 && b.t.scalar()) return val(emit(143, tid(a.t), { a.id, b.id }), a.t);
                if (b.t.c > 1 && a.t.scalar()) return val(emit(143, tid(b.t), { b.id, a.id }), b.t);
                if (a.t.c > 1 && b.t.c > 1 && a.t.c == b.t.n) {
                    Ty t = ty(T_FLOAT, a.t.n, b.t.c);
                    return val(emit(146, tid(t), { a.id, b.id }), t);
                }
                if (a.t.c > 1 && b.t.c == 1 && a.t.c == b.t.n) return val(emit(145, tid(ty(T_FLOAT, a.t.n)), { a.id, b.id }), ty(T_FLOAT, a.t.n));
                if (b.t.c > 1 && a.t.c == 1 && b.t.n == a.t.n) return val(emit(144, tid(ty(T_FLOAT, b.t.c)), { a.id, b.id }), ty(T_FLOAT, b.t.c));
            } else if (a.t == b.t || a.t.scalar() || b.t.scalar()) {
                Ty t = a.t.c > 1 ? a.t : b.t;
                std::vector<u32> c;
                for (int i = 0; i < t.c; i++) c.push_back(arith(op, a.t.c > 1 ? part(a, i) : a, b.t.c > 1 ? part(b, i) : b).id);
                return build(t, c);
            }
            fail(op + " does not work on " + name(a.t) + " and " + name(b.t));
        }
        int n = tmax(a.t.n, b.t.n);
        if ((a.t.n != n && a.t.n != 1) || (b.t.n != n && b.t.n != 1)) fail(op + " does not work on " + name(a.t) + " and " + name(b.t));
        auto x = bits.find(a.id), y = bits.find(b.id);
        if (n == 1 && x != bits.end() && y != bits.end()) { // both known: work it out now
            if (k == T_FLOAT) {
                float p = asF(x->second), q = asF(y->second);
                if (o != '/' || q != 0) return val(cf(o == '+' ? p + q : o == '-' ? p - q : o == '*' ? p * q : p / q), a.t);
            } else if (o != '/' || y->second) {
                u32 p = x->second, q = y->second;
                return val(num(k, o == '+' ? p + q : o == '-' ? p - q : o == '*' ? p * q : k == T_INT ? (u32)((int)p / (int)q) : p / q), a.t);
            }
        }
        if (k == T_FLOAT && o == '*' && a.t.n != b.t.n) {
            E &v = a.t.n > 1 ? a : b, &s = a.t.n > 1 ? b : a;
            return val(emit(142, tid(v.t), { v.id, s.id }), v.t);
        }
        if (a.t.n < n) a = splat(a, n);
        if (b.t.n < n) b = splat(b, n);
        bool fl = k == T_FLOAT;
        u32 c = o == '+' ? (fl ? 129 : 128) : o == '-' ? (fl ? 131 : 130) : o == '*' ? (fl ? 133 : 132) : fl ? 136 : k == T_INT ? 135 : 134;
        return val(emit(c, tid(a.t), { a.id, b.id }), a.t);
    }
    static int level(const std::string& s) {
        static const std::unordered_map<std::string, int> M = { { "||", 1 }, { "^^", 2 }, { "&&", 3 }, { "|", 4 }, { "^", 5 }, { "&", 6 }, { "==", 7 }, { "!=", 7 }, { "<", 8 }, { ">", 8 }, { "<=", 8 }, { ">=", 8 }, { "<<", 9 }, { ">>", 9 }, { "+", 10 }, { "-", 10 }, { "*", 11 }, { "/", 11 }, { "%", 11 } };
        auto it = M.find(s);
        return it == M.end() ? 0 : it->second;
    }
    template <class F> int capture(Code& c, F f) { // write into c instead; says how many calls and blocks came up
        Code* was = cur;
        int n = flow;
        bool d = dead;
        dead = false;
        cur = &c;
        f();
        cur = was;
        dead = d;
        return flow - n;
    }
    void append(const Code& c) { cur->insert(cur->end(), c.begin(), c.end()); }
    E binary(int lo) {
        E a = unary();
        for (;;) {
            if (tk[at].k != 'p') return a;
            std::string op = tk[at].s;
            int l = level(op);
            if (!l || l < lo) return a;
            at++;
            if (op == "&&" || op == "||" || op == "^^") {
                a = load(a);
                E b;
                Code c;
                live();
                int n = capture(c, [&]() { b = load(binary(l + 1)); });
                if (a.t != ty(T_BOOL) || b.t != ty(T_BOOL)) fail(op + " needs two bools");
                u32 t = tid(ty(T_BOOL));
                if (!n || op == "^^") {
                    append(c);
                    a = val(emit(op == "&&" ? 167 : op == "||" ? 166 : 165, t, { a.id, b.id }), a.t);
                    continue;
                }
                E v = variable(a.t); // the right side does something bigger: only when it is needed
                store(v, a.id);
                u32 go = next++, end = next++;
                put(*cur, 247, { end, 0 });
                put(*cur, 250, { a.id, op == "&&" ? go : end, op == "&&" ? end : go });
                label(go);
                append(c);
                store(v, b.id);
                branch(end);
                label(end);
                a = load(v);
            } else {
                a = load(a);
                E b = binary(l + 1);
                a = arith(op, a, b);
            }
        }
    }
    E ternary() {
        E c = binary(1);
        if (!eat("?")) return c;
        c = load(c);
        if (c.t != ty(T_BOOL)) fail("the part before ? must be a bool");
        E a, b;
        Code ca, cb;
        live();
        int n = capture(ca, [&]() { a = load(assign()); });
        need(":");
        n += capture(cb, [&]() { b = load(assign()); });
        if (a.t != b.t) {
            if (a.t.n != b.t.n || a.t.c != b.t.c || a.t.arr || b.t.arr) fail("the two sides of : are " + name(a.t) + " and " + name(b.t));
            Ty t = a.t;
            t.b = tmax(a.t.b, b.t.b);
            capture(ca, [&]() { a = as(a, t); });
            capture(cb, [&]() { b = as(b, t); });
        }
        if (!n && ca.size() + cb.size() < 400 && !a.t.arr && a.t.c == 1) {
            append(ca);
            append(cb);
            E k = c;
            if (a.t.n > 1) k = splat(c, a.t.n);
            return val(emit(169, tid(a.t), { k.id, a.id, b.id }), a.t);
        }
        E v = variable(a.t);
        u32 yes = next++, no = next++, end = next++;
        put(*cur, 247, { end, 0 });
        put(*cur, 250, { c.id, yes, no });
        label(yes);
        append(ca);
        store(v, a.id);
        branch(end);
        label(no);
        append(cb);
        store(v, b.id);
        branch(end);
        label(end);
        return load(v);
    }
    E assign() {
        E a = ternary();
        if (tk[at].k != 'p') return a;
        const std::string op = tk[at].s;
        if (op == "=") {
            at++;
            E b = as(assign(), a.t);
            store(a, b.id);
            return b;
        }
        if (op.size() < 2 || op.back() != '=' || op == "==" || op == "!=" || op == "<=" || op == ">=") return a;
        at++;
        E b = load(assign()), r = arith(op.substr(0, op.size() - 1), load(a), b);
        r = as(r, a.t);
        store(a, r.id);
        return r;
    }
    E expr() {
        E e = assign();
        while (eat(",")) e = assign();
        return e;
    }
    E condition() {
        E e = load(expr());
        if (e.t != ty(T_BOOL)) fail("this must be a bool, not " + name(e.t));
        return e;
    }
    // ---- statements
    bool startsType() {
        Ty t;
        if (is("const") || is("highp") || is("mediump") || is("lowp") || is("precise")) return true;
        return tk[at].k == 'i' && typeName(tk[at].s, t) && (peek(1).k == 'i' || (peek(1).s == "[" && bracketThenName()));
    }
    bool bracketThenName() { // float[3] a  but not  float[3](...)
        size_t i = at + 2;
        while (i < tk.size() && tk[i].s != "]" && tk[i].k != 'e') i++;
        return i + 1 < tk.size() && tk[i + 1].k == 'i';
    }
    bool qualifiers() { // true if const
        bool k = false;
        for (;; at++) {
            if (is("const")) k = true;
            else if (!is("highp") && !is("mediump") && !is("lowp") && !is("precise")) return k;
        }
    }
    void declare() {
        bool k = qualifiers(), open = false;
        Ty base = type(&open);
        do {
            std::string n = ident();
            Ty t = base;
            bool op = open;
            dims(t, &op);
            Sym s = {};
            if (eat("=")) {
                E v = load(assign());
                if (op) t.arr = v.t.arr;
                v = as(v, t);
                if (k && isConst(v) && !t.arr) {
                    s.konst = true;
                    s.e = v;
                    scope.back()[n] = s;
                    continue;
                }
                s.e = variable(t);
                store(s.e, v.id);
                s.e.ro = k;
            } else {
                if (op) fail("this array needs a size");
                if (k) fail("a const needs a value");
                if (t.b == T_VOID) fail("a variable cannot be void");
                s.e = variable(t);
            }
            scope.back()[n] = s;
        } while (eat(","));
        need(";");
    }
    void simple() { // one statement that does not open a block of its own
        if (startsType()) declare();
        else {
            expr();
            need(";");
        }
    }
    void statement() {
        if (eat(";")) return;
        if (eat("{")) {
            scope.push_back({});
            while (!is("}")) {
                if (tk[at].k == 'e') fail("a } is missing");
                statement();
            }
            at++;
            scope.pop_back();
            return;
        }
        if (eat("if")) {
            need("(");
            E c = condition();
            need(")");
            live();
            u32 yes = next++, no = next++, end = next++;
            size_t sm = cur->size();
            put(*cur, 247, { end, 0 });
            put(*cur, 250, { c.id, yes, no });
            label(yes);
            scope.push_back({});
            statement();
            scope.pop_back();
            branch(end);
            if (eat("else")) {
                label(no);
                scope.push_back({});
                statement();
                scope.pop_back();
                branch(end);
            } else
                (*cur)[sm + 6] = end; // nothing to do otherwise
            label(end);
            return;
        }
        if (is("for") || is("while") || is("do")) {
            loop();
            return;
        }
        if (eat("break")) {
            need(";");
            if (brk.empty()) fail("break outside of a loop");
            branch(brk.back());
            return;
        }
        if (eat("continue")) {
            need(";");
            if (cont.empty()) fail("continue outside of a loop");
            branch(cont.back());
            return;
        }
        if (eat("return")) {
            if (is(";")) {
                if (retT.b != T_VOID) fail("this function has to return " + name(retT));
                live();
                put(*cur, 253, {});
            } else {
                E e = as(expr(), retT);
                live();
                put(*cur, 254, { e.id });
            }
            need(";");
            dead = true;
            return;
        }
        if (is("switch") || is("struct") || is("discard")) fail(tk[at].s + " is not supported");
        simple();
    }
    void loop() {
        u32 head = next++, body = next++, step = next++, end = next++;
        scope.push_back({});
        size_t inc = 0;
        if (eat("do")) {
            live();
            branch(head);
            label(head);
            put(*cur, 246, { end, step, 0 });
            put(*cur, 249, { body });
            label(body);
            brk.push_back(end);
            cont.push_back(step);
            statement();
            brk.pop_back();
            cont.pop_back();
            branch(step);
            need("while");
            need("(");
            label(step);
            E c = condition();
            need(")");
            need(";");
            put(*cur, 250, { c.id, head, end });
            dead = true;
            label(end);
            scope.pop_back();
            return;
        }
        bool isFor = is("for");
        at++;
        need("(");
        if (isFor && !eat(";")) simple();
        live();
        branch(head);
        label(head);
        u32 test = next++;
        put(*cur, 246, { end, step, 0 });
        put(*cur, 249, { test });
        dead = true;
        label(test);
        if (isFor && is(";")) put(*cur, 249, { body });
        else {
            E c = condition();
            put(*cur, 250, { c.id, body, end });
        }
        dead = true;
        if (isFor) {
            need(";");
            inc = at;
            for (int d = 0; !(d == 0 && is(")")); at++) { // the step comes after the body: remember where it stands
                if (tk[at].k == 'e') fail("a ) is missing");
                if (is("(")) d++;
                if (is(")")) d--;
            }
        }
        need(")");
        label(body);
        brk.push_back(end);
        cont.push_back(step);
        scope.push_back({});
        statement();
        scope.pop_back();
        brk.pop_back();
        cont.pop_back();
        branch(step);
        label(step);
        if (isFor) {
            size_t was = at;
            at = inc;
            if (!is(")")) expr();
            at = was;
        }
        branch(head);
        label(end);
        scope.pop_back();
    }
    // ---- the outside of functions
    static int size140(Ty t) { return t.c > 1 ? 16 * t.c : t.n == 1 ? 4 : t.n == 2 ? 8 : t.n == 3 ? 12 : 16; }
    static int align140(Ty t) { return t.c > 1 || t.n > 2 ? 16 : t.n == 2 ? 8 : 4; }
    void globalVar(u32 id, Ty t, int sc) {
        u32 p = ptr(sc, t);
        put(types, 59, { p, id, (u32)sc });
        if (sc == SC_INPUT || sc == SC_OUTPUT) iface.push_back(id);
    }
    void builtinVar(const char* n, Ty t, int sc, u32 which) {
        for (size_t i = 0; i + 1 < tk.size(); i++)
            if (tk[i].s == n) {
                u32 id = next++;
                globalVar(id, t, sc);
                put(decor, 71, { id, 11, which });
                Sym s = {};
                s.e = place(id, t, sc, sc == SC_INPUT);
                scope[0][n] = s;
                return;
            }
    }
    void top() {
        int set = -1, binding = -1, location = -1, dir = 0; // dir: 1 in, 2 out, 3 uniform
        bool push = false, flat = false, k = false;
        for (;;) {
            if (eat("layout")) {
                need("(");
                while (!is(")")) {
                    std::string n = ident();
                    int v = 0;
                    if (eat("=")) v = constInt();
                    if (n == "set") set = v;
                    else if (n == "binding") binding = v;
                    else if (n == "location") location = v;
                    else if (n == "push_constant") push = true;
                    if (!eat(",")) break;
                }
                need(")");
            } else if (eat("in")) dir = 1;
            else if (eat("out")) dir = 2;
            else if (eat("uniform")) dir = 3;
            else if (eat("flat")) flat = true;
            else if (is("const")) {
                k = true;
                at++;
            } else if (is("highp") || is("mediump") || is("lowp") || is("noperspective") || is("smooth")) at++;
            else break;
        }
        if (eat("precision")) {
            while (!eat(";")) at++;
            return;
        }
        if (eat(";")) return;
        if (is("struct")) fail("struct is not supported");
        if (dir == 3 && peek(1).s == "{") { // a block of settings
            at += 2;
            std::vector<u32> mem;
            std::vector<std::pair<std::string, Ty>> list;
            std::vector<int> offs;
            int off = 0;
            while (!eat("}")) {
                qualifiers();
                Ty t = type();
                do {
                    Ty m = t;
                    std::string n = ident();
                    dims(m);
                    if (m.arr) fail("no arrays in uniform blocks");
                    int al = align140(m);
                    off = (off + al - 1) / al * al;
                    list.push_back({ n, m });
                    offs.push_back(off);
                    off += size140(m);
                    mem.push_back(tid(m));
                } while (eat(","));
                need(";");
            }
            u32 st = next++, var = next++;
            types.push_back((u32)(2 + mem.size()) << 16 | 30);
            types.push_back(st);
            types.insert(types.end(), mem.begin(), mem.end());
            int sc = push ? SC_PUSH : SC_UNIFORM;
            u32 p = next++;
            put(types, 32, { p, (u32)sc, st });
            put(types, 59, { p, var, (u32)sc });
            put(decor, 71, { st, 2 });
            for (size_t i = 0; i < list.size(); i++) {
                put(decor, 72, { st, (u32)i, 35, (u32)offs[i] });
                if (list[i].second.c > 1) {
                    put(decor, 72, { st, (u32)i, 5 });
                    put(decor, 72, { st, (u32)i, 7, 16 });
                }
                Sym s = {};
                s.e = place(var, list[i].second, sc, true);
                s.e.ix.push_back(ci((int)i));
                scope[0][list[i].first] = s;
            }
            if (!push) {
                put(decor, 71, { var, 34, (u32)tmax(set, 0) });
                put(decor, 71, { var, 33, (u32)tmax(binding, 0) });
            }
            if (tk[at].k == 'i') fail("blocks with a name of their own are not supported");
            need(";");
            return;
        }
        bool open = false;
        Ty t = type(&open);
        std::string n = ident();
        if (is("(")) {
            function(t, n);
            return;
        }
        for (;;) {
            Ty v = t;
            bool op = open;
            dims(v, &op);
            Sym s = {};
            if (dir) {
                u32 id = next++;
                int sc = dir == 1 ? SC_INPUT : dir == 2 ? SC_OUTPUT : SC_UNIFORMCONST;
                if (dir == 3 && v.b != T_SAMPLER) fail("a uniform must be in a block or be a sampler2D");
                globalVar(id, v, sc);
                if (dir == 3) {
                    put(decor, 71, { id, 34, (u32)tmax(set, 0) });
                    put(decor, 71, { id, 33, (u32)tmax(binding, 0) });
                } else
                    put(decor, 71, { id, 30, (u32)tmax(location, 0) });
                if (flat) put(decor, 71, { id, 14 });
                s.e = place(id, v, sc, dir != 2);
            } else {
                E init = {};
                bool has = eat("=");
                if (has) {
                    cur = &prologue; // what is not a plain constant is worked out at the start of main
                    vars = &mainVars;
                    init = load(assign());
                    if (op) v.arr = init.t.arr;
                    init = as(init, v);
                }
                if (k && !has) fail("a const needs a value");
                if (has && k && isConst(init) && !v.arr) {
                    s.konst = true;
                    s.e = init;
                } else {
                    u32 id = next++;
                    u32 p = ptr(SC_PRIVATE, v);
                    bool fixed = has && isConst(init);
                    if (fixed) put(types, 59, { p, id, SC_PRIVATE, init.id });
                    else put(types, 59, { p, id, SC_PRIVATE });
                    s.e = place(id, v, SC_PRIVATE);
                    if (has && !fixed) store(s.e, init.id);
                    s.e.ro = k;
                }
                cur = 0;
                vars = 0;
            }
            scope[0][n] = s;
            if (!eat(",")) break;
            n = ident();
        }
        need(";");
    }
    void function(Ty ret, const std::string& n) {
        need("(");
        Fn f;
        f.ret = ret;
        std::vector<std::string> names_;
        if (is("void") && peek(1).s == ")") at++;
        while (!is(")")) {
            Param p = {};
            for (;; at++) {
                if (is("in") || is("const") || is("highp") || is("mediump") || is("lowp")) continue;
                if (is("out")) p.dir = 1;
                else if (is("inout")) p.dir = 2;
                else break;
            }
            p.t = type();
            std::string q = tk[at].k == 'i' ? ident() : "";
            dims(p.t);
            f.p.push_back(p);
            names_.push_back(q);
            if (!eat(",")) break;
        }
        need(")");
        if (scope[0].count(n)) fail(n + " is already the name of something else");
        u32 id = 0;
        for (Fn& o : fns[n]) {
            bool same = o.p.size() == f.p.size();
            for (size_t i = 0; same && i < f.p.size(); i++) same = o.p[i].t == f.p[i].t;
            if (same) id = o.id;
        }
        if (!id) {
            f.id = id = next++;
            fns[n].push_back(f);
        }
        if (eat(";")) return;
        std::vector<u32> pt(1, tid(ret));
        for (Param& p : f.p) pt.push_back(p.dir ? ptr(SC_FUNCTION, p.t) : tid(p.t));
        u32 ft = once(33, pt, false);
        put(funcs, 54, { tid(ret), id, 0, ft });
        Code code, v;
        inMain = n == "main";
        cur = &code;
        vars = &v;
        dead = false;
        retT = ret;
        scope.push_back({});
        for (size_t i = 0; i < f.p.size(); i++) {
            u32 pid = next++;
            put(funcs, 55, { pt[i + 1], pid });
            Sym s = {};
            if (f.p[i].dir) s.e = place(pid, f.p[i].t, SC_FUNCTION);
            else if (!names_[i].empty()) {
                s.e = variable(f.p[i].t);
                store(s.e, pid);
            }
            if (!names_[i].empty()) scope.back()[names_[i]] = s;
        }
        if (!is("{")) fail("expected { but found " + tk[at].s);
        at++;
        while (!is("}")) {
            if (tk[at].k == 'e') fail("a } is missing");
            statement();
        }
        at++;
        scope.pop_back();
        if (!dead) put(code, ret.b == T_VOID ? 253 : 255, {});
        put(funcs, 248, { next++ });
        if (inMain) {
            mainId = id;
            funcs.insert(funcs.end(), mainVars.begin(), mainVars.end());
        }
        funcs.insert(funcs.end(), v.begin(), v.end());
        if (inMain) funcs.insert(funcs.end(), prologue.begin(), prologue.end());
        funcs.insert(funcs.end(), code.begin(), code.end());
        put(funcs, 56, {});
        cur = vars = 0;
    }
    Code run(const std::string& src, bool vert) {
        vertex = vert;
        Preproc pp;
        tk = lex(pp.run(src));
        at = 0;
        glslSet = next++;
        scope.assign(1, {});
        if (vert) {
            builtinVar("gl_Position", ty(T_FLOAT, 4), SC_OUTPUT, 0);
            builtinVar("gl_VertexIndex", ty(T_INT), SC_INPUT, 42);
            builtinVar("gl_InstanceIndex", ty(T_INT), SC_INPUT, 43);
        } else
            builtinVar("gl_FragCoord", ty(T_FLOAT, 4), SC_INPUT, 15);
        while (tk[at].k != 'e') top();
        if (!mainId) fail("there is no main()");
        Code o = { 0x07230203, 0x00010300, 0, 0, 0 };
        put(o, 17, { 1 });
        Code s;
        putStr(s, "GLSL.std.450");
        put(o, 11, { glslSet }, s.data(), s.size());
        put(o, 14, { 0, 1 });
        s.clear();
        putStr(s, "main");
        s.insert(s.end(), iface.begin(), iface.end());
        put(o, 15, { vert ? 0u : 4u, mainId }, s.data(), s.size());
        if (!vert) put(o, 16, { mainId, 7 });
        o.insert(o.end(), decor.begin(), decor.end());
        o.insert(o.end(), types.begin(), types.end());
        o.insert(o.end(), funcs.begin(), funcs.end());
        o[3] = next;
        return o;
    }
};
// Empty on failure, with the reason in err.
inline Code compile(const std::string& src, bool vert, Error& err) {
    err.what.clear();
    err.line = 0;
    try {
        Compiler c;
        return c.run(src, vert);
    } catch (Error& e) {
        err = e;
    }
    return Code();
}
}
