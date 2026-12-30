// gen.h - a graph of nodes, how it is saved, and how it becomes GLSL: one shader for each result and each buffer in between.
#pragma once
#include "font_trace.h"
#include "lib.h"
#include "props.h"
#include <algorithm>
#include <array>

struct Link {
    int node = 0, out = 0; // node 0: nothing plugged in
};
struct Node {
    int id = 0;
    std::string key;
    const NodeDef* def = 0;
    float x = 0, y = 0;
    std::vector<std::array<float, 4>> in; // values of inputs with nothing plugged in
    std::vector<Link> from;
    std::vector<std::array<float, 3>> kn;
    std::string text;               // a word, or the name of a picture
    std::vector<std::string> lost; // lines of a node this library does not have, kept as they are
};
struct Graph {
    std::string name = "untitled";
    std::vector<Node> n;
    int next = 1;
    int stage = -1; // what the picture shows it in front of; -1: whatever suits it
    std::vector<Prop> props; // things standing in the picture
    bool anyProp() const {
        for (const Prop& p : props)
            if (p.copies()) return true;
        return false;
    }

    Node* find(int id) {
        for (Node& q : n)
            if (q.id == id) return &q;
        return 0;
    }
    const Node* find(int id) const { return const_cast<Graph*>(this)->find(id); }
    static void reset(Node& q) {
        if (!q.def) return;
        q.in.clear();
        q.kn.clear();
        q.from.assign(q.def->in.size(), Link());
        for (const Port& p : q.def->in) q.in.push_back({ p.def[0], p.def[1], p.def[2], p.def[3] });
        for (const Knob& k : q.def->kn) q.kn.push_back({ k.def[0], k.def[1], k.def[2] });
        if (q.def->special == S_WORD && q.text.empty()) q.text = "word";
    }
    int add(const std::string& key, float x, float y) {
        Node q;
        q.id = next++;
        q.key = key;
        q.def = g_lib.find(key);
        q.x = x;
        q.y = y;
        reset(q);
        n.push_back(q);
        return q.id;
    }
    void before(int a, std::set<int>& seen, bool past) const { // everything a is made of. past: also what it shows of the last frame
        const Node* q = find(a);
        if (!q || !q->def || !seen.insert(a).second || (q->def->special == S_BACK && !past)) return;
        for (const Link& l : q->from)
            if (l.node) before(l.node, seen, past);
    }
    bool dependsOn(int a, int b) const {
        std::set<int> s;
        before(a, s, false);
        return s.count(b) != 0;
    }
    bool connect(int from, int out, int to, int in) {
        Node *a = find(from), *b = find(to);
        if (!a || !b || !a->def || !b->def || in < 0 || in >= (int)b->from.size() || out >= (int)a->def->out.size()) return false;
        if (a->def->special >= S_SCREEN && a->def->special <= S_PARTICLES) return false;
        if (b->def->special != S_BACK && dependsOn(from, to)) return false;
        b->from[in].node = from;
        b->from[in].out = out;
        return true;
    }
    bool wire(int from, int to, const char* port, int out = 0) {
        Node* b = find(to);
        if (b && b->def)
            for (size_t i = 0; i < b->def->in.size(); i++)
                if (b->def->in[i].id == port) return connect(from, out, to, (int)i);
        LOG("no input %s", port);
        return false;
    }
    bool set(int id, const char* what, float a, float b = 0, float c = 0, float d = 1) {
        Node* q = find(id);
        if (!q || !q->def) return false;
        for (size_t i = 0; i < q->def->kn.size(); i++)
            if (q->def->kn[i].id == what) {
                q->kn[i] = { a, b, c };
                return true;
            }
        for (size_t i = 0; i < q->def->in.size(); i++)
            if (q->def->in[i].id == what) {
                q->in[i] = { a, b, c, d };
                return true;
            }
        LOG("%s has no %s", q->key.c_str(), what);
        return false;
    }
    void remove(int id) {
        for (size_t i = 0; i < n.size(); i++)
            if (n[i].id == id) n.erase(n.begin() + i--);
        for (Node& q : n)
            for (Link& l : q.from)
                if (l.node == id) l = Link();
    }
    int result(int special) const {
        for (const Node& q : n)
            if (q.def && q.def->special == special) return q.id;
        return 0;
    }
    bool anyResult() const { return result(S_SCREEN) || result(S_SURFACE) || result(S_SKY) || result(S_PARTICLES); }

    static std::string num(float v) {
        char b[40];
        snprintf(b, sizeof b, "%.6g", v);
        return b;
    }
    static std::string writeNode(const Node& q) {
        std::string o = "node " + std::to_string(q.id) + " " + q.key + " " + num(floorf(q.x)) + " " + num(floorf(q.y)) + "\n";
        for (const std::string& l : q.lost) o += l + "\n";
        if (!q.text.empty()) o += "  text " + q.text + "\n";
        if (!q.def) return o;
        for (size_t i = 0; i < q.def->in.size(); i++) {
            const Port& p = q.def->in[i];
            if (q.from[i].node) o += "  from " + p.id + " " + std::to_string(q.from[i].node) + " " + std::to_string(q.from[i].out) + "\n";
            if (memcmp(q.in[i].data(), p.def, 16)) {
                o += "  in " + p.id;
                for (int k = 0; k < (p.kind == K_NUM ? 1 : 4); k++) o += " " + num(q.in[i][k]);
                o += "\n";
            }
        }
        for (size_t i = 0; i < q.def->kn.size(); i++) {
            const Knob& k = q.def->kn[i];
            if (!memcmp(q.kn[i].data(), k.def, k.type == KN_COLOR ? 12 : 4)) continue;
            o += "  set " + k.id;
            for (int c = 0; c < (k.type == KN_COLOR ? 3 : 1); c++) o += " " + num(q.kn[i][c]);
            o += "\n";
        }
        return o;
    }
    std::string write() const {
        std::string o = "ggshaders 1\nname " + name + "\n" + (stage < 0 ? "" : "stage " + std::to_string(stage) + "\n");
        for (const Prop& p : props) o += p.write();
        for (const Node& q : n) o += writeNode(q);
        return o;
    }
    bool read(const std::string& s) {
        *this = Graph();
        std::vector<std::string> ln = split(s, '\n');
        if (ln.empty() || ln[0].compare(0, 9, "ggshaders")) return false;
        for (const std::string& raw : ln) {
            std::string l = trim(raw);
            std::vector<std::string> w = words(l);
            if (w.empty()) continue;
            if (w[0] == "name") name = trim(l.substr(4));
            if (w[0] == "stage" && w.size() > 1) stage = (int)clampf((float)atoi(w[1].c_str()), -1, 6);
            if (w[0] == "prop") {
                if ((int)props.size() < MAX_PROPS) {
                    props.push_back(Prop());
                    props.back().read(w);
                }
                continue;
            }
            if (w[0] == "node" && w.size() > 4) {
                Node q;
                q.id = atoi(w[1].c_str());
                q.key = w[2];
                q.def = g_lib.find(q.key);
                q.x = strtof(w[3].c_str(), 0);
                q.y = strtof(w[4].c_str(), 0);
                reset(q);
                next = tmax(next, q.id + 1);
                n.push_back(q);
                continue;
            }
            if (n.empty() || w[0] == "name" || w[0] == "stage" || w[0] == "ggshaders") continue;
            Node& q = n.back();
            if (w[0] == "text") {
                q.text = trim(l.substr(4));
                continue;
            }
            if (!q.def) {
                q.lost.push_back("  " + l);
                continue;
            }
            if (w.size() < 3) continue;
            for (size_t i = 0; i < q.def->in.size(); i++)
                if (q.def->in[i].id == w[1]) {
                    if (w[0] == "from") {
                        q.from[i].node = atoi(w[2].c_str());
                        q.from[i].out = w.size() > 3 ? atoi(w[3].c_str()) : 0;
                    } else if (w[0] == "in")
                        for (size_t k = 2; k < w.size() && k < 6; k++) q.in[i][k - 2] = strtof(w[k].c_str(), 0);
                }
            if (w[0] == "set")
                for (size_t i = 0; i < q.def->kn.size(); i++)
                    if (q.def->kn[i].id == w[1])
                        for (size_t k = 2; k < w.size() && k < 5; k++) q.kn[i][k - 2] = strtof(w[k].c_str(), 0);
        }
        for (Node& q : n) // links to nowhere
            for (Link& l : q.from) {
                const Node* a = l.node ? find(l.node) : 0;
                if (l.node && (!a || (a->def && l.out >= (int)a->def->out.size()))) l = Link();
            }
        return true;
    }
};

enum { TX_SCENE, TX_DIST, TX_NOW, TX_LAST, TX_IMAGE };
enum { PS_BUFFER, PS_SKY, PS_SURFACE, PS_PARTICLES, PS_SCREEN };
enum { MAX_TEX = 12 };
struct TexRef {
    int kind, pass; // pass: whose picture
    std::string file;
    bool operator==(const TexRef& o) const { return kind == o.kind && pass == o.pass && file == o.file; }
};
struct Pass {
    int kind = PS_BUFFER, node = 0, out = 0, steps = 1;
    bool tile = false, twice = false, open = false; // tile: a square that repeats. twice: last frame's picture is kept. open: being written
    std::string name, vert, frag;
    std::vector<TexRef> tex;
    glsl::Code cv, cf;
};
struct Uni { // a number of the graph that the shader reads
    std::string name, label;
    int node, idx, comps, off;
    bool input;
    float lo, hi;
};
struct Shader {
    std::vector<Pass> pass;
    std::vector<int> order; // buffers, in the order they have to be drawn
    std::vector<Uni> un;
    int size = 16;
    std::string error;
    int errorNode = 0;
    bool scene = false; // looks at what is behind it
    u64 hash = 0;
    int find(int kind, int from = 0) const {
        for (size_t i = from; i < pass.size(); i++)
            if (pass[i].kind == kind) return (int)i;
        return -1;
    }
    void fill(const Graph& g, u8* to) const {
        for (const Uni& u : un) {
            const Node* q = g.find(u.node);
            if (!q || !q->def) continue;
            float v[4] = { 0, 0, 0, 1 };
            if (u.input && u.idx < (int)q->in.size()) memcpy(v, q->in[u.idx].data(), 16);
            if (!u.input && u.idx < (int)q->kn.size()) memcpy(v, q->kn[u.idx].data(), 12);
            memcpy(to + u.off, v, u.comps * 4);
        }
    }
};
static float (*g_imageAspect)(const std::string&) = 0;

struct Gen {
    const Graph& g;
    Shader& s;
    struct Val {
        std::string e;
        int kind;
    };
    struct Ctx {
        std::string body;
        std::set<int> done;
    };
    struct Work { // the shader being written
        int pass;
        bool tile;
        std::set<std::string> have, used;
        std::string text;
    };
    Work* w = 0;
    std::vector<int> stack;
    std::map<std::string, int> bufs;
    Gen(const Graph& g_, Shader& s_) : g(g_), s(s_) {}

    void fail(const std::string& e, int node) {
        if (!s.error.empty()) return;
        s.error = e;
        s.errorNode = node;
    }
    static std::string plain(std::string f) {
        while (!f.empty() && f.back() == '_') f.pop_back();
        return f;
    }
    static std::string base(const Node& n) { return plain(n.def->fn) + "_" + std::to_string(n.id); }
    std::string uni(const Node& n, bool input, int idx) {
        std::string id = input ? n.def->in[idx].id : n.def->kn[idx].id, name = base(n) + "_" + id;
        for (Uni& u : s.un)
            if (u.name == name) return name;
        Uni u = { name, n.def->name + ": " + (input ? n.def->in[idx].label : n.def->kn[idx].label), n.id, idx, 1, 0, input, 0, 1 };
        if (input) u.comps = n.def->in[idx].kind == K_NUM ? 1 : 4;
        else {
            u.comps = n.def->kn[idx].type == KN_COLOR ? 4 : 1;
            u.lo = n.def->kn[idx].lo;
            u.hi = n.def->kn[idx].hi;
        }
        s.un.push_back(u);
        return name;
    }
    std::string knob(const Node& n, int i) { return uni(n, false, i) + (n.def->kn[i].type == KN_COLOR ? ".rgb" : ""); }
    std::string knob(const Node& n, const char* id) {
        for (size_t i = 0; i < n.def->kn.size(); i++)
            if (n.def->kn[i].id == id) return knob(n, (int)i);
        return "0.0";
    }
    static std::string conv(const Val& v, int to) {
        if (v.kind == to) return v.e;
        if (to == K_COL) return v.kind == K_NUM ? "vec4(vec3(" + v.e + "), 1.0)" : "vec4(" + v.e + ", 1.0)";
        if (to == K_POS) return v.kind == K_NUM ? "vec3(" + v.e + ")" : v.e + ".rgb";
        core("luma");
        return v.kind == K_POS ? v.e + ".x" : "luma(" + v.e + ".rgb)";
    }
    static Gen*& self() {
        static thread_local Gen* s = 0;
        return s;
    }
    static void core(const char* fn) {
        Gen& q = *self();
        Library::Need o;
        g_lib.need(*g_lib.mods[g_lib.core], fn, {}, "", o, q.w->have);
        q.take(o);
    }
    void take(Library::Need& o) {
        for (auto& p : o.parts) w->text += p.second + "\n";
        w->used.insert(o.used.begin(), o.used.end());
    }
    int tex(const TexRef& t) {
        std::vector<TexRef>& l = s.pass[w->pass].tex;
        for (size_t i = 0; i < l.size(); i++)
            if (l[i] == t) return (int)i;
        l.push_back(t);
        return (int)l.size() - 1;
    }
    bool first(const std::string& name) { return w->have.insert(name).second; }
    static const char* gl(int kind) { return kind == K_NUM ? "float" : kind == K_COL ? "vec4" : "vec3"; }

    std::string sceneAt() {
        w->used.insert("sceneAt");
        return "sceneAt";
    }
    std::string image(const Node& n) { // vec4 name(vec2 q)
        std::string f = "img" + std::to_string(n.id);
        if (!first(f)) return f;
        float a = g_imageAspect && !n.text.empty() ? g_imageAspect(n.text) : 1;
        char b[200];
        snprintf(b, sizeof b, "vec4 %s(vec2 q) { return textureLod(tex%d, vec2(q.x / %.5f + 0.5, 0.5 - q.y), 0.0); }\n", f.c_str(), tex({ TX_IMAGE, 0, n.text }), a);
        w->text += b;
        return f;
    }
    std::string word(const Node& n) { // float name(vec3 p)
        std::string f = "word" + std::to_string(n.id), up = f;
        if (!first(f)) return f;
        for (char& c : up) c = (char)toupper((u8)c);
        std::vector<TraceSeg> t = traceWord(n.text);
        if (t.empty()) t.push_back({ 0, 0, 0, 0 });
        if (t.size() > 240) t.resize(240);
        std::string cnt = std::to_string(t.size());
        w->text += "const vec4 " + up + "[" + cnt + "] = vec4[" + cnt + "](";
        for (size_t i = 0; i < t.size(); i++) {
            char b[100];
            snprintf(b, sizeof b, "%s%svec4(%.4f, %.4f, %.4f, %.4f)", i ? "," : "", i % 6 ? " " : "\n    ", t[i].ax, t[i].ay, t[i].bx, t[i].by);
            w->text += b;
        }
        std::string z = knob(n, "size");
        w->text += ");\nfloat " + f + "(vec3 p) { // the strokes of \"" + n.text + "\"\n    vec2 q = p.xy / " + z + ";\n    float d = 1e9;\n    for (int i = 0; i < " + cnt + "; i++) {\n        vec4 s = " + up +
                   "[i];\n        vec2 e = s.zw - s.xy, r = q - s.xy;\n        r -= e * clamp(dot(r, e) / max(dot(e, e), 1e-6), 0.0, 1.0);\n        d = min(d, dot(r, r));\n    }\n    return (" + knob(n, "weight") + " * 0.5 - sqrt(d)) * " + z + ";\n}\n";
        return f;
    }
    // The picture a node was drawn into: vec4 name(vec2 q)
    std::string buffer(int id, int out, bool last) {
        std::string key = std::to_string(id) + "_" + std::to_string(out);
        int p = need(id, out, w->tile);
        if (s.pass[p].open) last = true; // it is being drawn right now
        if (last) s.pass[p].twice = true;
        std::string f = (last ? "was" : "buf") + key;
        if (!first(f)) return f;
        w->text += "vec4 " + f + "(vec2 q) { return textureLod(tex" + std::to_string(tex({ last ? TX_LAST : TX_NOW, p, "" })) + ", uvOf(q), 0.0); }\n";
        return f;
    }
    int need(int id, int out, bool tile) {
        std::string key = std::to_string(id) + "_" + std::to_string(out) + (tile ? "t" : "s");
        auto it = bufs.find(key);
        if (it != bufs.end()) return it->second;
        const Node* n = g.find(id);
        int i = (int)s.pass.size();
        bufs[key] = i;
        s.pass.push_back(Pass());
        Pass p;
        p.node = id;
        p.out = out;
        p.tile = tile;
        p.open = true;
        p.steps = n->def->history ? n->def->history : 1;
        p.twice = n->def->history > 0;
        p.name = "buffer_" + base(*n) + (out ? "_" + std::to_string(out) : "") + (tile ? "_tile" : "");
        s.pass[i] = p;
        Work *was = w, now = { i, tile, {}, {}, "" };
        w = &now;
        Ctx c;
        Val v = eval(c, id, out, true);
        std::string e = conv(v, K_COL);
        s.pass[i].vert = fullscreen();
        s.pass[i].frag = head(true) + body2d() + c.body + "    oColor = " + e + ";\n}\n";
        s.pass[i].open = false;
        s.order.push_back(i);
        w = was;
        return i;
    }
    std::string fieldOf(const Link& l, int kind) { // something plugged in, as a function of the place
        std::string f = "at" + std::to_string(l.node) + "_" + std::to_string(l.out) + (kind == K_NUM ? "n" : kind == K_COL ? "c" : "p");
        if (w->have.count(f)) return f;
        Ctx c;
        Val v = eval(c, l.node, l.out);
        std::string e = conv(v, kind);
        if (first(f)) w->text += std::string(gl(kind)) + " " + f + "(vec3 p) {\n" + c.body + "    return " + e + ";\n}\n";
        return f;
    }
    static bool isScene(const Port& p) { return p.id == "scene" && p.kind == K_COL; }
    std::string field(const Node& n, int i) {
        const Port& p = n.def->in[i];
        if (n.from[i].node) return fieldOf(n.from[i], p.kind);
        if (isScene(p)) return sceneAt();
        std::string f = "own" + std::to_string(n.id) + "_" + p.id;
        if (first(f)) w->text += std::string(gl(p.kind)) + " " + f + "(vec3 p) { return " + (p.disc ? "0.25 - length(p.xy)" : p.kind == K_POS ? "p" : uni(n, true, i)) + "; }\n";
        return f;
    }
    std::string picture(const Node& n, int i) {
        const Port& p = n.def->in[i];
        const Node* a = n.from[i].node ? g.find(n.from[i].node) : 0;
        if ((a && a->def && a->def->special == S_SCENE) || (!a && isScene(p))) {
            sceneAt();
            return "scenePic";
        }
        if (a && a->def && a->def->special == S_IMAGE) return image(*a);
        if (a && a->def) {
            if (a->def->special == S_BACK && a->from[0].node) return buffer(a->from[0].node, a->from[0].out, true);
            return buffer(a->id, n.from[i].out, false);
        }
        std::string f = "own" + std::to_string(n.id) + "_" + p.id;
        if (first(f)) w->text += "vec4 " + f + "(vec2 q) { return " + uni(n, true, i) + "; }\n";
        return f;
    }
    std::string input(Ctx& c, const Node& n, int i) {
        const Port& p = n.def->in[i];
        if (n.from[i].node) return conv(eval(c, n.from[i].node, n.from[i].out), p.kind);
        if (p.kind == K_POS) return "p";
        if (p.disc) return "0.25 - length(p.xy)";
        if (isScene(p)) return sceneAt() + "(p)";
        return uni(n, true, i);
    }
    std::string input(Ctx& c, const Node& n, const char* id) {
        for (size_t i = 0; i < n.def->in.size(); i++)
            if (n.def->in[i].id == id) return input(c, n, (int)i);
        return "0.0";
    }
    Val eval(Ctx& c, int id, int out, bool raw = false) {
        const Node* n = g.find(id);
        if (!n || !n->def) {
            fail(n ? "This library has no node called " + n->key : "A wire leads nowhere", id);
            return { "vec4(0.0)", K_COL };
        }
        const NodeDef& d = *n->def;
        out = out < (int)d.out.size() ? out : 0;
        int kind = d.out[out].kind;
        if (d.special == S_SCENE) return { sceneAt() + "(p)", K_COL };
        if (d.special == S_IMAGE) return { image(*n) + "(p.xy)", K_COL };
        if (d.special == S_WORD) return { word(*n) + "(p)", K_NUM };
        if (d.special == S_BACK) {
            const Link& l = n->from[0];
            if (!l.node) return { "vec4(0.0)", K_COL };
            return { buffer(l.node, l.out, true) + "(p.xy)", K_COL };
        }
        if (d.special) {
            fail(d.name + " is a result: nothing can come out of it", id);
            return { "vec4(0.0)", K_COL };
        }
        if (d.history && !raw) {
            std::string b = buffer(id, out, false) + "(p.xy)";
            return { kind == K_NUM ? b + ".x" : kind == K_POS ? b + ".rgb" : b, kind };
        }
        std::string var = "v" + std::to_string(id);
        Val r = { out ? var + "_" + std::to_string(out) : var, kind };
        if (c.done.count(id)) return r;
        for (int q : stack)
            if (q == id) {
                fail("The wires run in a circle. Use \"Last frame\" to plug something into its own beginning", id);
                return { kind == K_NUM ? "0.0" : kind == K_COL ? "vec4(0.0)" : "vec3(0.0)", kind };
            }
        stack.push_back(id);
        std::string call, extra;
        for (int a : d.args) call += ", " + (a >= 0 ? input(c, *n, a) : knob(*n, -1 - a));
        std::unordered_map<std::string, std::string> inst;
        for (size_t i = 0; i < d.in.size(); i++)
            if (d.in[i].how == IN_FIELD) inst[d.in[i].id] = field(*n, (int)i);
            else if (d.in[i].how == IN_PIC) inst[d.in[i].id] = picture(*n, (int)i);
        if (d.history) inst["last"] = buffer(id, 0, true);
        const Module& m = *g_lib.mods[d.mod];
        for (size_t i = 0; i < d.kn.size(); i++) {
            std::string k = "K_" + d.kn[i].id;
            for (const Chunk& q : m.ch) // only the ones that are looked at, so that the list of settings stays short
                if (std::find(q.uses.begin(), q.uses.end(), k) != q.uses.end()) {
                    inst[k] = knob(*n, (int)i);
                    break;
                }
        }
        Library::Need o;
        g_lib.need(m, d.fn, inst, "N" + std::to_string(id), o, w->have);
        take(o);
        for (size_t i = 1; i < d.out.size(); i++) {
            std::string e = var + "_" + std::to_string(i);
            extra += "    " + std::string(gl(d.out[i].kind)) + " " + e + ";\n";
            call += ", " + e;
        }
        c.body += extra + "    " + gl(d.out[0].kind) + " " + var + " = " + o.call + "(p" + call + "); // " + d.name + "\n";
        c.done.insert(id);
        stack.pop_back();
        return r;
    }

    // ---- the frame around it
    static const char* frameBlock() {
        return "layout(set = 0, binding = 0) uniform Frame {\n    vec2 res; float time; float frame;\n    vec3 camPos; float aspect;\n    vec3 camRight; float pxSize;\n    vec3 camUp; float tanHalf;\n"
               "    vec3 camFwd; float zA;\n    vec3 sunDir; float zB;\n};\n@KNOBS@@TEX@"
               "float px = 0.001, gAge = 0.0, gSeed = 0.0;\nvec3 gN = vec3(0.0, 0.0, 1.0), gV = vec3(0.0, 0.0, 1.0), gO = vec3(0.0, 0.0, 1.0);\n";
    }
    static std::string fullscreen() {
        return "#version 450\nvoid main() {\n    gl_Position = vec4(float((gl_VertexIndex << 1) & 2) * 2.0 - 1.0, float(gl_VertexIndex & 2) * 2.0 - 1.0, 0.0, 1.0);\n}\n";
    }
    std::string head(bool frag) {
        std::string o = std::string("#version 450\n") + frameBlock();
        if (frag) o += "layout(location = 0) out vec4 oColor;\n";
        o += w->tile ? "vec2 uvOf(vec2 q) { return vec2(q.x + 0.5, 0.5 - q.y); }\n" : "vec2 uvOf(vec2 q) { return vec2(q.x / aspect + 0.5, 0.5 - q.y); }\n";
        if (w->used.count("sceneAt")) {
            if (w->tile) o += "vec4 sceneAt(vec3 p) { return vec4(0.5, 0.5, 0.5, 1.0); }\nvec4 scenePic(vec2 q) { return vec4(0.5, 0.5, 0.5, 1.0); }\n";
            else {
                s.scene = true;
                std::string t = std::to_string(tex({ TX_SCENE, 0, "" }));
                o += "vec4 scenePic(vec2 q) { return textureLod(tex" + t + ", uvOf(q), 0.0); }\nvec4 sceneAt(vec3 p) { return scenePic(p.xy); }\n";
            }
        }
        if (w->used.count("distAt")) {
            if (w->tile) o += "float distAt(vec2 q) { return 10000.0; }\n";
            else {
                s.scene = true;
                o += "float distAt(vec2 q) { return textureLod(tex" + std::to_string(tex({ TX_DIST, 0, "" })) + ", uvOf(q), 0.0).r; }\n";
            }
        }
        return o + w->text;
    }
    static std::string body2d() {
        return "void main() {\n    px = pxSize;\n    vec3 p = vec3((gl_FragCoord.x - 0.5 * res.x) / res.y, 0.5 - gl_FragCoord.y / res.y, 0.0);\n";
    }
    static const char* distOut() { return "#ifdef PREVIEW\nlayout(location = 1) out vec4 oDist;\n#endif\n"; }
    static const char* place() {
        return "    vec3 d = vW - camPos;\n    float z = dot(d, camFwd);\n    gl_Position = vec4(dot(d, camRight) / (tanHalf * aspect), -dot(d, camUp) / tanHalf, z * zA + zB, z);\n";
    }
    static const char* lighting() {
        return "vec3 room(vec3 d, float r) { // what a surface sees around it: a bright sky, a dark floor and a window\n"
               "    vec3 c = mix(vec3(0.13, 0.12, 0.12), vec3(0.42, 0.5, 0.62), smoothstep(-0.25 - r, 0.35 + r, d.y));\n"
               "    vec3 w = normalize(vec3(-0.6, 0.55, 0.6));\n"
               "    vec2 q = abs(vec2(dot(d, normalize(cross(w, vec3(0.0, 1.0, 0.0)))), dot(d, normalize(cross(cross(w, vec3(0.0, 1.0, 0.0)), w)))));\n"
               "    float e = 0.02 + r * 0.6, k = dot(d, w) > 0.0 ? (1.0 - smoothstep(0.3 - e, 0.3 + e, q.x)) * (1.0 - smoothstep(0.42 - e, 0.42 + e, q.y)) : 0.0;\n"
               "    return c + vec3(1.5, 1.45, 1.35) * k * (1.0 - 0.75 * r);\n}\n"
               "vec3 lit(vec3 c, float rough, float metal) {\n"
               "    c = pow(max(c, 0.0), vec3(2.2));\n    rough = clamp(rough, 0.04, 1.0);\n    metal = clamp(metal, 0.0, 1.0);\n"
               "    vec3 h = normalize(sunDir + gV), f0 = mix(vec3(0.04), c, metal);\n"
               "    float a = rough * rough, a2 = a * a, nl = max(dot(gN, sunDir), 0.0), nv = max(dot(gN, gV), 0.001), nh = max(dot(gN, h), 0.0), vh = max(dot(gV, h), 0.0);\n"
               "    float k = nh * nh * (a2 - 1.0) + 1.0, D = a2 / (3.14159265 * k * k), V = 0.5 / (mix(2.0 * nl * nv, nl + nv, a) + 0.0001);\n"
               "    vec3 F = f0 + (1.0 - f0) * pow(1.0 - vh, 5.0), G = f0 + (max(vec3(1.0 - rough), f0) - f0) * pow(1.0 - nv, 5.0);\n"
               "    vec3 r = (c * (1.0 - metal) / 3.14159265 + D * V * F) * nl * vec3(3.3, 3.1, 2.8);\n"
               "    r += c * (1.0 - metal) * room(gN, 1.0) * 0.8 + room(reflect(-gV, gN), rough) * G;\n"
               "    return pow(max(r, 0.0), vec3(1.0 / 2.2));\n}\n";
    }
    std::string begin(int kind, const Node& n, Work& k, bool tile) {
        Pass p;
        p.kind = kind;
        p.node = n.id;
        p.tile = tile;
        static const char* const N[] = { "buffer", "sky", "surface", "particles", "screen" };
        p.name = N[kind];
        if (kind == PS_PARTICLES) {
            int c = 1;
            for (const Pass& q : s.pass) c += q.kind == kind;
            if (c > 1) p.name += std::to_string(c);
        }
        k.pass = (int)s.pass.size();
        k.tile = tile;
        s.pass.push_back(p);
        w = &k;
        return p.name;
    }
    void screen(const Node& n) {
        Work k = {};
        begin(PS_SCREEN, n, k, false);
        Ctx c;
        std::string e = input(c, n, "color");
        std::string t = head(true) + body2d() + c.body + "    oColor = " + e + ";\n}\n";
        s.pass[k.pass].frag = t;
        s.pass[k.pass].vert = fullscreen();
    }
    void sky(const Node& n) {
        Work k = {};
        begin(PS_SKY, n, k, true);
        Ctx c;
        core("rayDir");
        std::string e = input(c, n, "color");
        std::string t = head(true) + distOut() + "void main() {\n    px = 2.0 * tanHalf / res.y;\n    vec3 p = rayDir(vec2((gl_FragCoord.x - 0.5 * res.x) / res.y, 0.5 - gl_FragCoord.y / res.y));\n    gN = gV = -p;\n" + c.body +
                        "    oColor = vec4((" + e + ").rgb, 1.0);\n#ifdef PREVIEW\n    oDist = vec4(10000.0);\n#endif\n}\n";
        s.pass[k.pass].frag = t;
        s.pass[k.pass].vert = fullscreen();
    }
    void surface(const Node& n) {
        Work k = {}, v = {};
        begin(PS_SURFACE, n, k, true);
        int hi = 0;
        for (size_t i = 0; i < n.def->in.size(); i++)
            if (n.def->in[i].id == "height") hi = (int)i;
        const bool bumpy = n.from[hi].node != 0;
        std::string size = knob(n, "size"), map = knob(n, "map"), relief = knob(n, "relief"), push = knob(n, "push"), H;
        Ctx c;
        if (bumpy) H = field(n, hi);
        std::string col = input(c, n, "color"), rough = input(c, n, "rough"), metal = input(c, n, "metal"), glow = input(c, n, "glow"), see = input(c, n, "see");
        std::string m = "layout(location = 0) in vec3 vP;\nlayout(location = 1) in vec3 vN;\nlayout(location = 2) in vec3 vW;\nlayout(location = 3) in vec3 vO;\n" + std::string(distOut()) + lighting() +
                        "void main() {\n    vec3 p = vP;\n    gO = normalize(vO);\n    gV = normalize(camPos - vW);\n    gN = normalize(vN);\n    if (dot(gN, gV) < 0.0) gN = -gN;\n    px = length(camPos - vW) * 2.0 * tanHalf / (res.y * " + size + ");\n";
        if (bumpy)
            m += "    vec3 dx = dFdx(vW), dy = dFdy(vW), ax = cross(dy, gN), ay = cross(gN, dx); // tilt the normal along the slope of the height\n"
                 "    float h = " + H + "(p), k = dot(dx, ax);\n"
                 "    vec3 slope = (" + H + "(p + dFdx(vP)) - h) * ax + (" + H + "(p + dFdy(vP)) - h) * ay;\n"
                 "    gN = normalize(abs(k) * gN - sign(k) * (" + relief + " * 0.15 + " + push + ") * slope);\n";
        m += c.body + "    vec4 base = " + col + ", shine = " + glow + ";\n    float see = clamp(" + see + ", 0.0, 1.0) * base.a;\n"
             "    oColor = vec4(lit(base.rgb / max(base.a, 0.001), " + rough + ", " + metal + ") * see + shine.rgb, see);\n#ifdef PREVIEW\n    oDist = vec4(length(camPos - vW));\n#endif\n}\n";
        std::string frag = head(true) + m;
        v.pass = k.pass;
        v.tile = true;
        w = &v;
        if (bumpy) H = field(n, hi);
        std::string vm = "layout(push_constant) uniform Object { mat4 model; };\nlayout(location = 0) in vec3 aPos;\nlayout(location = 1) in vec3 aNormal;\nlayout(location = 2) in vec2 aUv;\n"
                         "layout(location = 0) out vec3 vP;\nlayout(location = 1) out vec3 vN;\nlayout(location = 2) out vec3 vW;\nlayout(location = 3) out vec3 vO;\n"
                         "void main() {\n    vec3 p = (" + map + " > 0.5 ? vec3(aUv - 0.5, 0.0) : aPos) / " + size + ", at = aPos;\n    gN = aNormal;\n    gO = " + map + " > 0.5 ? vec3(0.0, 0.0, 1.0) : aNormal;\n" +
                         (bumpy ? "    if (" + push + " > 0.0) at += aNormal * " + H + "(p) * " + push + ";\n" : std::string()) +
                         "    vP = p;\n    vO = gO;\n    vN = mat3(model) * aNormal;\n    vW = (model * vec4(at, 1.0)).xyz;\n" + place() + "}\n";
        s.pass[k.pass].frag = frag;
        s.pass[k.pass].vert = head(false) + vm;
    }
    void particles(const Node& n) {
        Work k = {}, v = {};
        begin(PS_PARTICLES, n, k, true);
        Ctx c;
        std::string e = input(c, n, "color");
        std::string add = knob(n, "add");
        std::string frag = head(true) + "layout(location = 0) in vec4 vA;\nlayout(location = 1) in vec4 vB;\n" + distOut() +
                           "void main() {\n    vec3 p = vec3(vA.xy, 0.0);\n    gAge = vA.z;\n    gSeed = vA.w;\n    px = vB.x;\n" + c.body +
                           "    vec4 k = " + e + " * vB.y;\n    if (" + add + " > 0.5) k.a = 0.0;\n    oColor = k;\n#ifdef PREVIEW\n    oDist = vec4(0.0);\n#endif\n}\n";
        v.pass = k.pass;
        v.tile = true;
        w = &v;
        core("rnd1");
        core("rnd33");
        core("vnoise");
        core("turn");
        auto q = [&](const char* id) { return knob(n, id); };
        std::string m = "layout(push_constant) uniform Object { mat4 model; };\nlayout(location = 0) out vec4 vA; // place on the particle, age, its random number\nlayout(location = 1) out vec4 vB; // size of a pixel, how visible\n"
                        "void main() { // everything follows from the number of the particle and the time\n"
                        "    float s = float(gl_InstanceIndex), life = " + q("life") + ", own, t;\n"
                        "    if (" + q("burst") + " > 0.5) {\n        own = life * (0.5 + 0.5 * rnd1(s + 0.5));\n        t = time / (life * 1.15);\n        s += floor(t) * 0.37;\n        t = fract(t) * life * 1.15 / own;\n"
                        "    } else {\n        own = life * (0.7 + 0.6 * rnd1(s + 0.5));\n        t = time / own + rnd1(s + 0.25) * 31.0;\n        s += floor(t) * 0.37;\n        t = fract(t);\n    }\n"
                        "    vec3 r = rnd33(vec3(s * 8.0, 7.0, 1.0)), r2 = rnd33(vec3(s * 8.0, 9.0, 2.0)), r3 = rnd33(vec3(s * 8.0, 11.0, 3.0));\n"
                        "    float up = 1.0 - 2.0 * " + q("spread") + " * r.x, flat_ = sqrt(max(1.0 - up * up, 0.0)), a = r.y * 6.2831853, T = min(t, 1.0) * own, k = " + q("drag") + ";\n"
                        "    vec3 v = vec3(cos(a) * flat_, up, sin(a) * flat_) * " + q("speed") + " * (0.45 + 0.55 * r.z);\n"
                        "    float far = k > 0.001 ? (1.0 - exp(-k * T)) / k : T;\n"
                        "    vec3 o = normalize(r2 * 2.0 - 1.0 + 0.0001) * pow(r3.x, 0.3333) * " + q("area") + ", c = o + v * far - vec3(0.0, " + q("gravity") + " * 0.5 * T * T / (1.0 + k * T * 0.5), 0.0);\n"
                        "    vec3 n = c * 1.3 + vec3(0.0, -T * 0.6, r3.y * 2.0);\n"
                        "    c += (vec3(vnoise(n), vnoise(n + 17.3), vnoise(n + 41.7)) - 0.5) * 2.0 * " + q("wind") + " * T * 0.6;\n"
                        "    vec3 w = (model * vec4(c, 1.0)).xyz, vel = mat3(model) * (v * exp(-k * T) - vec3(0.0, " + q("gravity") + " * T / (1.0 + k * T), 0.0));\n"
                        "    float size = " + q("size") + " * (0.6 + 0.8 * r3.z) * mix(1.0, " + q("grow") + ", min(t, 1.0)), st = " + q("stretch") + ";\n"
                        "    int i = gl_VertexIndex % 6;\n"
                        "    vec2 u = vec2(i == 1 || i == 2 || i == 4 ? 0.5 : -0.5, i == 2 || i == 4 || i == 5 ? 0.5 : -0.5), e = u;\n"
                        "    vec2 f = vec2(dot(vel, camRight), dot(vel, camUp));\n"
                        "    float fl = length(f);\n"
                        "    if (st > 0.0 && fl > 0.0001) {\n        e.y *= 1.0 + st * fl * 0.35 / max(size, 0.01) * 0.3;\n        e = vec2(e.x * f.y + e.y * f.x, e.y * f.y - e.x * f.x) / fl;\n"
                        "    } else\n        e = turn(e, " + q("spin") + " * ((r3.y - 0.5) * 6.0 * T + r3.x * 6.2831853));\n"
                        "    vec3 vW = w + (camRight * e.x + camUp * e.y) * size;\n" + place() +
                        "    float fd = " + q("fade") + ";\n    vA = vec4(u, min(t, 1.0), fract(r2.z * 7.13));\n"
                        "    vB = vec4(max(z, 0.01) * 2.0 * tanHalf / (res.y * max(size, 0.0001)), smoothstep(0.0, 0.06, t) * (1.0 - smoothstep(1.0 - fd, 1.0, t) * step(0.001, fd)), 0.0, 0.0);\n"
                        "    if (t > 1.0 || size <= 0.0) gl_Position = vec4(2.0, 2.0, 2.0, 1.0);\n}\n";
        s.pass[k.pass].frag = frag;
        s.pass[k.pass].vert = head(false) + m;
        w = 0;
    }
    void run() {
        self() = this;
        for (const Node& n : g.n) {
            if (!n.def) {
                fail("This library has no node called " + n.key, n.id);
                continue;
            }
            if (n.def->special == S_SCREEN && n.id == g.result(S_SCREEN)) screen(n);
            if (n.def->special == S_SKY && n.id == g.result(S_SKY)) sky(n);
            if (n.def->special == S_SURFACE && n.id == g.result(S_SURFACE)) surface(n);
            if (n.def->special == S_PARTICLES) particles(n);
        }
        std::stable_sort(s.un.begin(), s.un.end(), [](const Uni& a, const Uni& b) { return a.comps > b.comps; });
        std::string kb = "layout(set = 0, binding = 1) uniform Knobs {\n";
        int off = 0;
        for (Uni& u : s.un) {
            u.off = off;
            off += u.comps * 4;
            kb += std::string("    ") + (u.comps == 4 ? "vec4 " : "float ") + u.name + ";\n";
        }
        if (s.un.empty()) kb += "    vec4 nothing;\n";
        kb += "};\n";
        s.size = tmax(16, (off + 15) / 16 * 16);
        s.hash = 1;
        for (Pass& p : s.pass) {
            std::string t;
            for (size_t i = 0; i < p.tex.size(); i++) t += "layout(set = 0, binding = " + std::to_string(i + 2) + ") uniform sampler2D tex" + std::to_string(i) + ";\n";
            if (p.tex.size() > MAX_TEX) fail("Too many buffers and pictures in one step (12 at most)", p.node);
            for (std::string* x : { &p.vert, &p.frag }) {
                replaceAll(*x, "@KNOBS@", kb);
                replaceAll(*x, "@TEX@", t);
                s.hash = hashOf(*x, s.hash);
            }
            for (const TexRef& q : p.tex) s.hash = hashOf(q.file, s.hash + q.kind * 77 + q.pass * 1001);
        }
        self() = 0;
    }
};
static void generate(const Graph& g, Shader& s) {
    s = Shader();
    Gen(g, s).run();
}
static std::string forPreview(const std::string& t) { return "#version 450\n#define PREVIEW 1\n" + t.substr(t.find('\n') + 1); }
static std::string forExport(const std::string& t) { // without the lines only the preview needs
    std::string o;
    bool skip = false;
    for (const std::string& l : split(t, '\n')) {
        if (l == "#ifdef PREVIEW") skip = true;
        if (!skip) o += l + "\n";
        if (l == "#endif") skip = false;
    }
    while (o.size() > 1 && o[o.size() - 2] == '\n') o.pop_back();
    return o;
}
static bool compileAll(Shader& s, bool preview) {
    if (!s.error.empty()) return false;
    for (Pass& p : s.pass)
        for (int v = 0; v < 2; v++) {
            glsl::Error e;
            std::string t = preview ? forPreview(v ? p.vert : p.frag) : forExport(v ? p.vert : p.frag);
            (v ? p.cv : p.cf) = glsl::compile(t, v != 0, e);
            if (!(v ? p.cv : p.cf).empty()) continue;
            std::vector<std::string> l = split(t, '\n');
            s.error = p.name + ": " + e.what + (e.line > 0 && e.line <= (int)l.size() ? " | " + trim(l[e.line - 1]).substr(0, 160) : "");
            s.errorNode = p.node;
            return false;
        }
    return true;
}
// A small graph that shows one node by itself, the way it is meant to be used
static Graph showNode(const Graph& g, int id, int out = 0) {
    Graph o = g;
    o.props.clear();
    const Node* q = o.find(id);
    if (!q || !q->def) return Graph();
    if (q->def->special >= S_SCREEN && q->def->special <= S_PARTICLES) {
        for (size_t i = 0; i < o.n.size(); i++)
            if (o.n[i].def && o.n[i].def->special >= S_SCREEN && o.n[i].def->special <= S_PARTICLES && o.n[i].id != id) o.n.erase(o.n.begin() + i--);
        return o;
    }
    int use = q->def->use;
    std::set<int> seen;
    std::function<void(int)> look = [&](int k) { // something further back may only make sense on an object, or as a sky
        const Node* a = o.find(k);
        if (!a || !a->def || !seen.insert(k).second) return;
        if (a->def->use >= USE_SURFACE && use < USE_SURFACE) use = a->def->use;
        for (const Link& l : a->from)
            if (l.node) look(l.node);
    };
    look(id);
    for (size_t i = 0; i < o.n.size(); i++)
        if (o.n[i].def && o.n[i].def->special >= S_SCREEN && o.n[i].def->special <= S_PARTICLES) o.n.erase(o.n.begin() + i--);
    static const char* const R[] = { "core.out_screen", "core.out_screen", "core.out_surface", "core.out_sky", "core.out_particles" };
    int r = o.add(R[use], 0, 0);
    o.wire(id, r, "color", out);
    if (use == USE_SPRITE) {
        o.set(r, "count", 16);
        o.set(r, "size", .6f);
        o.set(r, "speed", .5f);
        o.set(r, "spread", .8f);
        o.set(r, "area", 1);
        o.set(r, "gravity", 0);
    }
    std::set<int> keep; // leave out what it does not need
    o.before(r, keep, true);
    for (size_t i = 0; i < o.n.size(); i++)
        if (!keep.count(o.n[i].id)) o.n.erase(o.n.begin() + i--);
    return o;
}
