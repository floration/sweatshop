// lib.h - the library of nodes. Reads .glsl files with "//#" lines (see nodes\NODES.txt), and turns the effect tables of the other
// projects (ggtext's screen looks, the fonts' text effects, ggpaint's shader paints) into the same thing.
#pragma once
#include "glsl.h"
#include <functional>
#include <memory>
#include <set>

enum { K_NUM, K_COL, K_POS };
enum { IN_VALUE, IN_FIELD, IN_PIC };
enum { KN_SLIDER, KN_COLOR, KN_CHOICE, KN_TOGGLE };
enum { USE_PICTURE, USE_SCREEN, USE_SURFACE, USE_SKY, USE_SPRITE, USE_N };
enum { S_NONE, S_SCREEN, S_SURFACE, S_SKY, S_PARTICLES, S_SCENE, S_IMAGE, S_WORD, S_BACK };

struct Port {
    std::string id, label;
    int kind, how;
    float def[4];
    bool disc; // with nothing plugged in it is a round shape
};
struct Knob {
    std::string id, label;
    int type;
    float lo, hi, step, def[3];
    std::vector<std::string> opts;
};
struct NodeDef {
    std::string key, fn, name, group, from, about; // key: module.id, how files refer to it
    int use, special, mod, history, line;
    std::vector<Port> in, out;
    std::vector<Knob> kn;
    std::vector<int> args; // in the order of the function: an input as i, a knob as -1 - i
    std::string error;
};
struct Chunk { // one function or constant
    std::string name, text;
    std::vector<std::string> uses;
    std::set<std::string> calls; // those with a ( behind them
    bool fn;
};
struct Module {
    std::string name, file;
    std::vector<Chunk> ch;
    std::unordered_map<std::string, std::vector<int>> by;
};

static bool identStart(char c) { return isalpha((u8)c) || c == '_'; }
// Calls f(name, start, length) for every name in GLSL text that is not a comment or behind a dot
template <class F> static void eachName(const std::string& s, F f) {
    for (size_t i = 0; i < s.size();) {
        if (s[i] == '/' && i + 1 < s.size() && s[i + 1] == '/') {
            while (i < s.size() && s[i] != '\n') i++;
        } else if (s[i] == '/' && i + 1 < s.size() && s[i + 1] == '*') {
            size_t e = s.find("*/", i + 2);
            i = e == std::string::npos ? s.size() : e + 2;
        } else if (isdigit((u8)s[i])) {
            while (i < s.size() && (glsl::idc(s[i]) || s[i] == '.')) i++;
        } else if (identStart(s[i])) {
            size_t a = i;
            while (i < s.size() && glsl::idc(s[i])) i++;
            size_t b = a;
            while (b > 0 && s[b - 1] == ' ') b--;
            if (b == 0 || s[b - 1] != '.') f(s.substr(a, i - a), a, i - a);
        } else
            i++;
    }
}
static std::string renamed(const std::string& s, const std::unordered_map<std::string, std::string>& m) {
    std::string o;
    size_t last = 0;
    eachName(s, [&](const std::string& n, size_t a, size_t l) {
        auto it = m.find(n);
        if (it == m.end()) return;
        o.append(s, last, a - last);
        o += it->second;
        last = a + l;
    });
    return o.append(s, last, std::string::npos);
}

struct Library {
    std::vector<std::unique_ptr<Module>> mods;
    std::vector<std::unique_ptr<NodeDef>> defs;
    std::unordered_map<std::string, NodeDef*> byKey;
    std::vector<std::string> errors;
    int core = 0;

    const NodeDef* find(const std::string& key) const {
        auto it = byKey.find(key);
        return it == byKey.end() ? 0 : it->second;
    }
    // Cut the text of a file into its functions and constants
    static void cut(const std::string& src, Module& m) {
        size_t i = 0, n = src.size(), from = 0;
        int depth = 0, par = 0;
        bool init = false, code = false;
        auto end = [&](size_t e) {
            std::string t = src.substr(from, e - from);
            from = e;
            code = init = false;
            std::string bare;
            for (size_t k = 0; k < t.size();) { // without comments, to look at
                if (t[k] == '/' && k + 1 < t.size() && t[k + 1] == '/') {
                    while (k < t.size() && t[k] != '\n') k++;
                } else if (t[k] == '/' && k + 1 < t.size() && t[k + 1] == '*') {
                    size_t z = t.find("*/", k);
                    k = z == std::string::npos ? t.size() : z + 2;
                } else
                    bare += t[k++];
            }
            bare = trim(bare);
            if (bare.empty() || bare == ";") return;
            std::vector<std::string> w = words(bare.substr(0, 400));
            if (w[0] == "uniform" || w[0] == "in" || w[0] == "out" || w[0] == "layout" || w[0] == "precision") return;
            bool fn = bare.back() == '}';
            size_t eq = bare.find('='), br = bare.find('(');
            if (!fn && br != std::string::npos && (eq == std::string::npos || br < eq)) return; // a function only announced
            Chunk c;
            size_t q = fn ? br : eq == std::string::npos ? bare.size() - 1 : eq;
            if (q == std::string::npos) return;
            std::string head = trim(bare.substr(0, q));
            size_t sb = head.rfind('[');
            if (sb != std::string::npos && !head.empty() && head.back() == ']') head = trim(head.substr(0, sb));
            size_t z = head.size();
            while (z > 0 && glsl::idc(head[z - 1])) z--;
            c.name = head.substr(z);
            size_t a = t.find_first_not_of("\r\n");
            c.text = a == std::string::npos ? t : t.substr(a);
            while (!c.text.empty() && isspace((u8)c.text.back())) c.text.pop_back();
            std::set<std::string> u;
            c.fn = fn;
            eachName(c.text, [&](const std::string& s, size_t x, size_t l) {
                u.insert(s);
                for (x += l; x < c.text.size() && isspace((u8)c.text[x]); x++) {}
                if (x < c.text.size() && c.text[x] == '(') c.calls.insert(s);
            });
            u.erase(c.name);
            c.uses.assign(u.begin(), u.end());
            m.by[c.name].push_back((int)m.ch.size());
            if (!fn) { // const float A = 1.0, B = 2.0;
                int dp = 0;
                for (size_t k = 0; k + 1 < bare.size(); k++) {
                    if (strchr("([{", bare[k])) dp++;
                    if (strchr(")]}", bare[k])) dp--;
                    if (bare[k] != ',' || dp) continue;
                    size_t x = k + 1;
                    while (x < bare.size() && isspace((u8)bare[x])) x++;
                    size_t y = x;
                    while (y < bare.size() && glsl::idc(bare[y])) y++;
                    if (y > x) m.by[bare.substr(x, y - x)].push_back((int)m.ch.size());
                }
            }
            m.ch.push_back(c);
        };
        while (i < n) {
            char c = src[i];
            if (c == '/' && i + 1 < n && src[i + 1] == '/') {
                if (!src.compare(i, 3, "//#") && !code) { // a comment before a "//#" line belongs to nobody
                    while (i < n && src[i] != '\n') i++;
                    from = i;
                } else
                    while (i < n && src[i] != '\n') i++;
                continue;
            }
            if (c == '/' && i + 1 < n && src[i + 1] == '*') {
                size_t e = src.find("*/", i + 2);
                i = e == std::string::npos ? n : e + 2;
                continue;
            }
            if (!isspace((u8)c)) code = true;
            if (c == '(' || c == '[') par++;
            if (c == ')' || c == ']') par--;
            if (c == '=' && !depth && !par) init = true;
            if (c == '{') depth++;
            if (c == '}' && --depth == 0 && !init) {
                end(++i);
                continue;
            }
            if (c == ';' && !depth && !par) {
                end(++i);
                continue;
            }
            i++;
        }
    }
    static std::string labelOf(std::string s) {
        for (char& c : s)
            if (c == '_') c = ' ';
        if (!s.empty()) s[0] = (char)toupper((u8)s[0]);
        return s;
    }
    void add(const std::string& file, const std::string& raw) {
        std::unique_ptr<Module> m(new Module);
        m->file = file;
        m->name = "user" + std::to_string(mods.size());
        std::vector<std::unique_ptr<NodeDef>> nd;
        NodeDef* d = 0;
        std::vector<std::string> ln = split(raw, '\n');
        auto bad = [&](size_t i, const std::string& w) { errors.push_back(file + ", line " + std::to_string(i + 1) + ": " + w); };
        for (size_t i = 0; i < ln.size(); i++) {
            size_t a = ln[i].find_first_not_of(" \t");
            if (a == std::string::npos || ln[i].compare(a, 3, "//#")) continue;
            std::string s = trim(ln[i].substr(a + 3));
            std::vector<std::string> w = words(s);
            if (w.empty()) continue;
            if (w[0] == "module") {
                if (w.size() > 1) m->name = w[1];
                continue;
            }
            if (w[0] == "node") {
                std::vector<std::string> q = split(s.substr(4), '|');
                for (std::string& x : q) x = trim(x);
                q.resize(4);
                nd.push_back(std::unique_ptr<NodeDef>(new NodeDef()));
                d = nd.back().get();
                d->fn = q[0];
                d->name = q[1].empty() ? q[0] : q[1];
                d->group = q[2].empty() ? "Mine" : q[2];
                d->from = q[3];
                d->use = USE_PICTURE;
                d->special = S_NONE;
                d->history = 0;
                d->line = (int)i + 1;
                Port o = { "", "", K_COL, IN_VALUE, {}, false };
                d->out.push_back(o);
                continue;
            }
            if (!d) {
                bad(i, "this line belongs to no node");
                continue;
            }
            if (w[0] == "about") d->about = trim(s.substr(5));
            else if (w[0] == "special" && w.size() > 1) d->special = atoi(w[1].c_str());
            else if (w[0] == "use" && w.size() > 1) {
                static const char* const U[] = { "picture", "screen", "surface", "sky", "sprite" };
                for (int k = 0; k < USE_N; k++)
                    if (w[1] == U[k]) d->use = k;
            } else if (w[0] == "history") {
                d->history = w.size() > 1 ? tmax(1, atoi(w[1].c_str())) : 1;
            } else if (w[0] == "in" && w.size() > 2) {
                Port p = { w[1], labelOf(w[1]), K_NUM, IN_VALUE, { 0, 0, 0, 1 }, false };
                std::string k = w[2];
                size_t dot_ = k.find('.');
                if (dot_ != std::string::npos) {
                    p.how = IN_FIELD;
                    k = k.substr(dot_ + 1);
                }
                p.kind = k == "color" ? K_COL : k == "position" ? K_POS : K_NUM;
                if (k == "picture") {
                    p.kind = K_COL;
                    p.how = IN_PIC;
                }
                for (size_t z = 3; z < w.size() && z < 7; z++) {
                    if (w[z] == "disc") p.disc = true;
                    else p.def[z - 3] = strtof(w[z].c_str(), 0);
                }
                if (p.how == IN_VALUE) d->args.push_back((int)d->in.size());
                d->in.push_back(p);
            } else if (w[0] == "out" && w.size() > 2) {
                Port p = { w[1], labelOf(w[1]), w[2] == "color" ? K_COL : w[2] == "position" ? K_POS : K_NUM, IN_VALUE, {}, false };
                d->out.push_back(p);
            } else if ((w[0] == "knob" && w.size() > 5) || (w[0] == "color" && w.size() > 5) || (w[0] == "choice" && w.size() > 3) || (w[0] == "toggle" && w.size() > 3)) {
                Knob k = { w[1], labelOf(w[2]), KN_SLIDER, 0, 1, .01f, {}, {} };
                if (w[0] == "knob") {
                    k.lo = strtof(w[3].c_str(), 0);
                    k.hi = strtof(w[4].c_str(), 0);
                    k.def[0] = strtof(w[5].c_str(), 0);
                    float r = k.hi - k.lo;
                    k.step = w.size() > 6 ? strtof(w[6].c_str(), 0) : r > 400 ? 1.0f : r > 40 ? .1f : r > 2 ? .01f : .001f;
                    if (k.step <= 0) k.step = .001f;
                } else if (w[0] == "color") {
                    k.type = KN_COLOR;
                    for (int z = 0; z < 3; z++) k.def[z] = strtof(w[3 + z].c_str(), 0);
                } else {
                    k.type = w[0] == "choice" ? KN_CHOICE : KN_TOGGLE;
                    k.step = 1;
                    if (k.type == KN_CHOICE) {
                        k.opts = split(w[3], '|');
                        for (std::string& o : k.opts) o = labelOf(o);
                        k.hi = (float)k.opts.size() - 1;
                    }
                    size_t z = k.type == KN_CHOICE ? 4 : 3;
                    k.def[0] = w.size() > z ? strtof(w[z].c_str(), 0) : 0;
                }
                d->args.push_back(-1 - (int)d->kn.size());
                d->kn.push_back(k);
            } else
                bad(i, "not understood: " + s);
        }
        glsl::Preproc pp;
        cut(pp.run(raw), *m);
        int mi = (int)mods.size();
        for (auto& n : nd) {
            n->mod = mi;
            n->key = m->name + "." + n->fn;
            if (n->special == S_WORD) n->out[0].kind = K_NUM;
            if (!n->special) {
                auto it = m->by.find(n->fn);
                if (it == m->by.end()) {
                    bad(n->line - 1, "there is no function called " + n->fn);
                    continue;
                }
                const std::string& t = m->ch[it->second[0]].text;
                size_t at = std::string::npos;
                eachName(t, [&](const std::string& s, size_t a, size_t) {
                    if (at == std::string::npos && (s == "float" || s == "vec3" || s == "vec4")) {
                        at = a;
                        n->out[0].kind = s == "float" ? K_NUM : s == "vec3" ? K_POS : K_COL;
                    }
                });
            }
            auto was = byKey.find(n->key);
            if (was != byKey.end()) bad(n->line - 1, "there are two nodes called " + n->key);
            byKey[n->key] = n.get();
            defs.push_back(std::move(n));
        }
        mods.push_back(std::move(m));
    }

    // ---- the tables of other projects, as text in our own form
    static std::string ident(const std::string& s) {
        std::string o;
        for (char c : lower(s)) o += isalnum((u8)c) ? c : '_';
        return o;
    }
    static std::string looks(std::string src) { // ggtext\src\looks.glsl
        std::string head = "//# module looks\n#define uRes res\n#define uTime time\n#define uPx K_dot\n";
        replaceAll(src, "return texture(uScene, f / uRes).rgb;", "return scene(vec3((f.x - res.x * 0.5) / res.y, 0.5 - f.y / res.y, 0.0)).rgb;");
        replaceAll(src, "return texture(uHist, f / uRes).rgb;", "return last(vec2((f.x - res.x * 0.5) / res.y, 0.5 - f.y / res.y)).rgb;");
        std::string tail;
        for (const std::string& l : split(src, '\n')) {
            if (l.compare(0, 4, "//@ ")) continue;
            std::vector<std::string> q = split(trim(l.substr(4)), '|');
            if (q.size() < 5) continue;
            tail += "\n//# node lk_" + q[0] + " | " + q[1] + " | " + q[2] + " | " + q[4] + "\n//# about " + q[1] + ", a look for the finished picture.\n//# use screen\n//# in scene field.color\n";
            if (q[3].find('H') != std::string::npos) tail += "//# history\n";
            tail += "//# knob dot Pixel_size 1 8 1 1\n//# knob amount Amount 0 1 1\n";
            tail += "vec4 lk_" + q[0] + "(vec3 p, float dot, float amount) {\n    vec4 a = scene(p);\n    vec3 c = look_" + q[0] + "(vec2(p.x * res.y + res.x * 0.5, (0.5 - p.y) * res.y));\n    return vec4(mix(a.rgb, c, amount), a.a);\n}\n";
        }
        return head + src + tail;
    }
    static std::string shapes(const std::string& src) { // the fonts' effects: anything around, in or on a shape
        std::string head = "//# module onshape\n"
                           "#define uPx (px * 2.0)\n#define uW K_wide\n#define uN 1\n"
                           "float sd(vec2 p) { return shape(vec3((p - vec2(K_wide * 0.5, 0.5)) * 0.5, 0.0)) * 2.0; }\n"
                           "vec4 letter(int i) { return vec4(0.0, K_wide, 0.0, 0.0); }\n"
                           "float ltr(int i, vec2 p) { return i == 0 ? sd(p) : -0.28; }\n";
        std::string tail;
        std::set<std::string> seen;
        for (const std::string& l : split(src, '\n')) {
            if (l.compare(0, 4, "//@ ")) continue;
            std::vector<std::string> q = split(trim(l.substr(4)), '|');
            if (q.size() < 3 || !seen.insert(q[0]).second) continue;
            tail += "\n//# node on_" + q[0] + " | " + q[1] + " | On a shape: " + lower(q[2]) + " | fonts\n//# about " + q[1] + ", drawn on whatever shape is plugged in.\n//# use picture\n//# in shape field.number disc\n"
                    "//# knob wide Width 0.5 8 1 0.05\n//# knob speed Speed 0 3 1\n//# knob start Start_time 0 20 0\n"
                    "vec4 on_" + q[0] + "(vec3 p, float wide, float speed, float start) { return fx_" + q[0] + "(p.xy * 2.0 + vec2(wide * 0.5, 0.5), time * speed + start); }\n";
        }
        return head + src + tail;
    }
    static std::string paints(const std::string& src) { // ggpaint\shaders\fx.glsl: every "if (id == 7) { // Name: what" becomes a function
        size_t p2 = src.find("FXFN vec3 fxShade2"), p1 = src.find("FXFN vec3 fxShade(");
        if (p2 == std::string::npos || p1 == std::string::npos) return "//# module paints\n";
        size_t cm = src.rfind("// Pages 2", p2);
        std::string o = "//# module paints\n" + src.substr(0, cm == std::string::npos ? p2 : cm), tail;
        for (size_t i = src.find("if (id == ", p2); i != std::string::npos; i = src.find("if (id == ", i + 1)) {
            int id = atoi(src.c_str() + i + 10);
            size_t b = src.find('{', i), nl = src.find('\n', i), c = src.find("//", b);
            if (b == std::string::npos || b > nl) continue;
            std::string name = "Paint " + std::to_string(id), about = "One of ggpaint's shader paints.";
            if (c != std::string::npos && c < nl) {
                std::string t = trim(src.substr(c + 2, nl - c - 2));
                size_t k = t.find(':'), pr = t.find(" (");
                name = trim(t.substr(0, tmin(k, pr)));
                about = k == std::string::npos ? name : trim(t.substr(k + 1));
                if (!about.empty()) about[0] = (char)toupper((u8)about[0]);
                if (!about.empty() && about.back() != '.') about += ".";
                replaceAll(about, "colour", "color");
                replaceAll(about, "grey", "gray");
            }
            size_t e = b;
            for (int d = 0; e < src.size(); e++) {
                if (src[e] == '{') d++;
                if (src[e] == '}' && --d == 0) break;
            }
            std::string body = src.substr(nl, e - nl), fn = "paint_" + std::to_string(id);
            replaceAll(body, "fxColor2(s, seed)", "second");
            bool late = i < p1;
            o += "vec3 " + fn + "(vec2 p, float t, vec3 base, float s, float seed, vec3 second) {\n    float tw = t * FX_W;\n" +
                 (late ? "    float tq = t, L = base.x * 0.3 + base.y * 0.59 + base.z * 0.11;\n" : "") + trim(body) + "\n}\n";
            replaceAll(name, "|", "/");
            tail += "\n//# node p_" + std::to_string(id) + " | " + name + " | Paints | ggpaint\n//# about " + about + "\n//# use picture\n//# in color color 1 0.45 0.2 1\n//# in second color 0.12 0.2 0.5 1\n"
                    "//# knob rows Pixels_high 16 720 160 1\n//# knob speed Speed 0 3 1\n//# knob turn Turn -3.1416 3.1416 0\n"
                    "vec4 p_" + std::to_string(id) + "(vec3 p, vec4 color, vec4 second, float rows, float speed, float turn_) {\n"
                    "    vec2 q = turn(p.xy, turn_), f = floor(vec2(q.x + 4.0, 4.0 - q.y) * rows);\n"
                    "    float t = mod(time * speed, FX_LOOP);\n"
                    "    return vec4(clamp(" + fn + "(f, " + (late ? "fxStep(t, 60.0) / 60.0" : "t") + ", color.rgb, mod(floor(f.x / 4.0), 256.0), 77.0, second.rgb), 0.0, 1.0), 1.0) * color.a;\n}\n";
        }
        return o + tail;
    }

    // ---- which functions a node needs. inst: names that differ for every node (its inputs and knobs), and what they are called.
    // Everything that touches one of those is written once per node, with tag behind its name.
    struct Need {
        std::string call; // what the node's own function is called now
        std::vector<std::pair<std::string, std::string>> parts; // unique name, text; each after the ones it needs
        std::set<std::string> used; // names that belong to nobody here: time, px, texDepth ...
    };
    void need(const Module& m, const std::string& fn, const std::unordered_map<std::string, std::string>& inst, const std::string& tag, Need& o, std::set<std::string>& have) const {
        std::unordered_map<std::string, int> mark; // 0 being looked at, 1 the same for all, 2 its own
        std::string pre = &m == mods[core].get() ? "" : m.name + "_";
        // a variable may be called like some function of the file: only a call means the function
        auto means = [](const Module& w, const Chunk& c, const std::string& u) {
            auto it = w.by.find(u);
            return it != w.by.end() && (!w.ch[it->second[0]].fn || c.calls.count(u));
        };
        std::function<int(const std::string&)> touch = [&](const std::string& n) -> int {
            auto k = mark.find(n);
            if (k != mark.end()) return k->second;
            auto it = m.by.find(n);
            if (it == m.by.end()) return inst.count(n) ? 2 : 0;
            mark[n] = 1;
            int own = 1;
            for (int c : it->second)
                for (const std::string& u : m.ch[c].uses)
                    if (inst.count(u) || (means(m, m.ch[c], u) && touch(u) == 2)) own = 2;
            return mark[n] = own;
        };
        std::set<std::string> done;
        std::function<void(const std::string&)> write = [&](const std::string& n) {
            if (!done.insert(n).second) return;
            auto it = m.by.find(n);
            if (it == m.by.end()) return;
            for (int c : it->second)
                for (const std::string& u : m.ch[c].uses)
                    if (u != n && !inst.count(u) && means(m, m.ch[c], u)) write(u);
            for (int c : it->second) {
                const Chunk& k = m.ch[c];
                std::unordered_map<std::string, std::string> map;
                for (const std::string& u : k.uses) {
                    auto q = inst.find(u);
                    if (q != inst.end()) map[u] = q->second;
                    else if (means(m, k, u)) map[u] = pre + u + (touch(u) == 2 ? tag : "");
                    else {
                        o.used.insert(u);
                        if (&m != mods[core].get() && means(*mods[core], k, u)) need(*mods[core], u, {}, "", o, have);
                    }
                }
                map[n] = map[k.name] = pre + n + (touch(n) == 2 ? tag : "");
                if (n != k.name) map[k.name] = pre + k.name + (touch(k.name) == 2 ? tag : "");
                std::string key = m.name + "#" + std::to_string(c) + (touch(n) == 2 ? tag : "");
                if (have.insert(key).second) o.parts.push_back({ key, renamed(k.text, map) });
            }
        };
        write(fn);
        o.call = pre + fn + (touch(fn) == 2 ? tag : "");
    }
};
static Library g_lib;
static const char* const LIB_FILES[] = { "core", "effects", "screen", "materials", "stuff", "grounds", "skies", "lab", "looks", "fx_text", "paints" }; // core has to be the first
static const int LIB_N = sizeof LIB_FILES / sizeof *LIB_FILES;
static void addLibFile(int i, std::string t) {
    replaceAll(t, "\r", "");
    std::string n = LIB_FILES[i];
    if (n == "looks") t = Library::looks(t);
    if (n == "fx_text") t = Library::shapes(t);
    if (n == "paints") t = Library::paints(t);
    g_lib.add(n + ".glsl", t);
}
