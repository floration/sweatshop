// preset.h - the ready-made effects (nodes\effects.txt), how a graph is laid out on the board, and a small example around any node.
#pragma once
#include "gen.h"

static const float NODE_W = 172, NODE_T = 21, NODE_R = 17, NODE_PIC = 56; // width, title, a row, the picture, in design pixels
static float nodeH(const NodeDef* d) {
    if (!d) return NODE_T + 24;
    return NODE_T + 8 + tmax(d->in.size() * NODE_R, NODE_PIC + (d->out.size() > 1 && !(d->special >= S_SCREEN && d->special <= S_PARTICLES) ? d->out.size() * NODE_R : 0.0f));
}
static bool isResult(const NodeDef* d) { return d && d->special >= S_SCREEN && d->special <= S_PARTICLES; }

static void layout(Graph& g) { // results on the right, everything before them in columns to the left
    std::map<int, int> col;
    std::function<void(int, int)> walk = [&](int id, int c) {
        auto it = col.find(id);
        if ((it != col.end() && it->second >= c) || c > 60) return;
        col[id] = c;
        const Node* q = g.find(id);
        if (q && q->def && q->def->special != S_BACK)
            for (const Link& l : q->from)
                if (l.node) walk(l.node, c + 1);
    };
    for (const Node& q : g.n)
        if (isResult(q.def)) walk(q.id, 0);
    for (const Node& q : g.n)
        if (!col.count(q.id)) walk(q.id, 1);
    int most = 0;
    for (auto& c : col) most = tmax(most, c.second);
    std::map<int, float> mid;
    for (int c = 0; c <= most; c++) {
        std::vector<std::pair<float, int>> o;
        for (const Node& q : g.n)
            if (col[q.id] == c) {
                float s = 0, k = 0; // as high as the inputs it goes into
                for (const Node& t : g.n)
                    for (size_t i = 0; i < t.from.size(); i++)
                        if (t.from[i].node == q.id && mid.count(t.id)) s += mid[t.id] + i * NODE_R - t.from.size() * NODE_R * .5f, k++;
                o.push_back({ k ? s / k : 1e3f * o.size(), q.id });
            }
        std::sort(o.begin(), o.end());
        float total = 0, want = 0;
        for (auto& p : o) total += nodeH(g.find(p.second)->def) + 26, want += p.first;
        float y = (c ? want / tmax((size_t)1, o.size()) : 0) - total * .5f;
        for (auto& p : o) {
            Node* q = g.find(p.second);
            q->x = floorf(-c * (NODE_W + 58));
            q->y = floorf(y);
            mid[q->id] = y + nodeH(q->def) * .5f;
            y += nodeH(q->def) + 26;
        }
    }
}

struct Preset {
    std::string name, group, about;
    std::vector<std::string> lines;
};
static std::vector<Preset> g_presets;
static void readPresets(std::string t) {
    replaceAll(t, "\r", "");
    g_presets.clear();
    for (const std::string& raw : split(t, '\n')) {
        std::string l = trim(raw);
        if (l.empty() || l[0] == '#') continue;
        if (l[0] == '=') {
            std::vector<std::string> q = split(l.substr(1), '|');
            q.resize(3);
            g_presets.push_back({ trim(q[0]), trim(q[1]), trim(q[2]), {} });
        } else if (!g_presets.empty())
            g_presets.back().lines.push_back(l);
    }
}
static bool makePreset(const Preset& p, Graph& g, std::string* err = 0) {
    g = Graph();
    g.name = p.name;
    std::map<std::string, int> id;
    bool ok = true;
    auto bad = [&](const std::string& w) {
        if (err) *err += p.name + ": " + w + "\n";
        ok = false;
    };
    for (const std::string& l : p.lines) {
        std::vector<std::string> w = words(l);
        if (w.size() < 2) continue;
        if (w[0] == "stage") {
            g.stage = atoi(w[1].c_str());
            continue;
        }
        if (!g_lib.find(w[1])) bad("no node " + w[1]);
        id[w[0]] = g.add(w[1], 0, 0);
    }
    for (const std::string& l : p.lines) {
        std::vector<std::string> w = words(l);
        Node* q = w.size() > 1 && w[0] != "stage" ? g.find(id[w[0]]) : 0;
        if (!q || !q->def) continue;
        for (size_t i = 2; i < w.size(); i++) {
            size_t e = w[i].find('=');
            std::string k = w[i].substr(0, e), v = e == std::string::npos ? "" : w[i].substr(e + 1);
            if (k == "text") {
                q->text = v;
                replaceAll(q->text, "_", " ");
            } else if (!v.empty() && v[0] == '@') {
                std::vector<std::string> r = split(v.substr(1), '.');
                int from = id.count(r[0]) ? id[r[0]] : 0, out = 0;
                const Node* a = g.find(from);
                if (a && a->def && r.size() > 1) {
                    out = -1;
                    for (size_t o = 1; o < a->def->out.size(); o++)
                        if (a->def->out[o].id == r[1]) out = (int)o;
                }
                if (!a || out < 0 || !g.wire(from, q->id, k.c_str(), out)) bad("cannot plug " + v + " into " + w[0] + "." + k);
            } else {
                float f[4] = { 0, 0, 0, 1 };
                std::vector<std::string> n = split(v, ',');
                for (size_t c = 0; c < n.size() && c < 4; c++) f[c] = strtof(n[c].c_str(), 0);
                if (!g.set(q->id, k.c_str(), f[0], f[1], f[2], f[3])) bad(w[0] + " has no " + k);
            }
        }
    }
    layout(g);
    return ok;
}
// Everything a material has to say goes to the inputs of the same name
static void plugAll(Graph& g, int from, int to) {
    const NodeDef* a = g.find(from)->def;
    g.wire(from, to, "color", 0);
    for (size_t o = 1; o < a->out.size(); o++)
        for (const Port& p : g.find(to)->def->in)
            if (p.id == a->out[o].id) g.wire(from, to, p.id.c_str(), (int)o);
}
static bool solid(const NodeDef& d) { return d.group == "Solid shapes" && d.out[0].kind == K_NUM; }
static bool flat(const NodeDef& d) { return d.group == "Shapes" && d.out[0].kind == K_NUM && d.fn != "mask"; }
// Put node id on show: the right result for it, and something in between if it needs that to be seen
static void show(Graph& g, int id) {
    const NodeDef& d = *g.find(id)->def;
    if (isResult(&d)) return;
    if (solid(d)) {
        int l = g.add("core.look", 0, 0), r = g.add("core.out_screen", 0, 0);
        g.wire(id, l, "shape");
        g.wire(l, r, "color");
        return;
    }
    if (flat(d)) {
        int l = g.add("core.fill", 0, 0), r = g.add("core.out_screen", 0, 0);
        g.wire(id, l, "shape");
        g.wire(l, r, "color");
        return;
    }
    static const char* const R[] = { "core.out_screen", "core.out_screen", "core.out_surface", "core.out_sky", "core.out_particles" };
    int r = g.add(R[d.use], 0, 0);
    plugAll(g, id, r);
    if (d.use == USE_SPRITE) {
        g.set(r, "count", 16);
        g.set(r, "size", .6f);
        g.set(r, "life", 2.4f);
        g.set(r, "speed", .5f);
        g.set(r, "spread", .8f);
        g.set(r, "area", 1);
        g.set(r, "gravity", 0);
    }
}
// A graph that shows what a node does: with something to work on where it needs that
static Graph demo(const NodeDef& d) {
    Graph g;
    g.name = d.name;
    int id = g.add(d.key, 0, 0), numbers = 0, colors = 0, pic = 0;
    if (isResult(&d)) {
        if (d.special == S_PARTICLES) {
            int s = g.add("core.disc", 0, 0), f = g.add("core.fill", 0, 0);
            g.wire(s, f, "shape");
            g.wire(f, id, "color");
        }
        layout(g);
        return g;
    }
    const bool threeD = d.group == "Solid shapes";
    const std::vector<Port> in = d.in; // adding nodes may move things about
    for (const Port& p : in) {
        if (p.kind == K_POS || (p.id == "scene" && p.kind == K_COL)) continue;
        if (d.use == USE_SURFACE || p.id == "at_" || d.from == "ggpaint" || p.id == "when" || p.id == "strength" || p.id == "amount" || p.id == "mask_" || p.id == "hills" || p.id == "behind" || p.id == "back") continue;
        if (p.disc) {
            int s = g.add("core.word", 0, 0);
            g.find(s)->text = "ag";
            g.set(s, "size", .42f);
            g.set(s, "weight", .2f);
            g.wire(s, id, p.id.c_str());
        } else if (p.kind == K_NUM) {
            const char* k = threeD ? (p.id == "thick" ? "core.clouds" : numbers ? "core.ball" : "core.cube") : p.id == "shape" || (d.group == "Shapes" && !numbers) ? "core.star" : d.group == "Shapes" && p.id == "b" ? "core.disc" : "core.clouds";
            int s = g.add(k, 0, 0);
            if (d.fn == "join" && numbers) g.set(s, "size", .22f);
            g.wire(s, id, p.id.c_str());
            numbers++;
        } else if (!threeD && d.fn != "fill") {
            int s;
            if (d.group == "Warp" || d.group == "Simulations" || p.how == IN_PIC || d.fn == "river") {
                s = pic ? pic : g.add("core.checker", 0, 0);
                pic = s;
                g.set(s, "a", .95f, .6f, .25f, 1);
                g.set(s, "b", .08f, .2f, .3f, 1);
                g.set(s, "scale", 7);
                if (d.group == "Simulations" || p.id == "light") {
                    s = g.add("core.around", 0, 0);
                    int f = g.add("core.fill", 0, 0), c = g.add("core.disc", 0, 0);
                    g.set(c, "size", .2f);
                    g.wire(c, f, "shape");
                    g.wire(f, s, "from");
                    g.set(s, "n", 3);
                    g.set(s, "spin", 2);
                    g.remove(pic);
                    pic = s;
                }
            } else {
                s = g.add(colors ? "core.fade_" : "core.scene", 0, 0);
                if (colors) g.set(s, "how", 1);
            }
            g.wire(s, id, p.id.c_str());
            colors++;
        } else if (threeD)
            continue;
    }
    if (d.group == "Warp" && (d.fn == "twist" || d.fn == "spin3" || d.fn == "again3")) { // these are for solid things
        g = Graph();
        g.name = d.name;
        id = g.add(d.key, 0, 0);
        int c = g.add("core.cube", 0, 0), l = g.add("core.look", 0, 0), r = g.add("core.out_screen", 0, 0);
        if (d.fn == "again3") g.set(c, "w", .5f), g.set(c, "h", .5f), g.set(c, "d", .5f), g.set(id, "gap", .8f), g.set(id, "n", 1);
        g.wire(c, id, "from");
        g.wire(id, l, "shape");
        g.wire(l, r, "color");
    } else if (d.out[0].kind == K_POS && !isResult(&d) && d.key.compare(0, 5, "core.") == 0 && d.fn != "slope") { // a place: lay a pattern there
        int c = g.add("core.checker", 0, 0), r = g.add("core.out_screen", 0, 0);
        if (d.fn == "spot") g.set(c, "scale", 2);
        g.wire(id, c, "at");
        g.wire(c, r, "color");
    } else if (d.fn == "foam") { // it has no end: show the piece of it that is inside a ball
        int b = g.add("core.ball", 0, 0), j = g.add("core.join", 0, 0);
        g.set(b, "size", .9f);
        g.set(j, "how", 1);
        g.wire(id, j, "a");
        g.wire(b, j, "b");
        show(g, j);
    } else
        show(g, id);
    if (d.use == USE_SURFACE && (d.key.compare(0, 5, "mats.") == 0 || d.key.compare(0, 6, "stuff.") == 0)) g.set(g.result(S_SURFACE), "shape", 1); // these are laid on from the sides, which suits a cube best
    if (d.fn == "word") g.find(id)->text = "word";
    layout(g);
    return g;
}
// What to stand an effect in front of when nobody has chosen
static int stageFor(const Graph& g, bool looks) {
    if (g.anyProp() && !g.result(S_SKY) && !looks) return g.result(S_SCREEN) ? 0 : 6;
    if (g.result(S_SURFACE) || g.result(S_PARTICLES)) {
        if (!g.result(S_SKY) && !looks) return 4;
    }
    if (!looks) return 0;
    for (const Node& n : g.n) {
        if (!n.def || !n.def->special) {
            const std::string s = n.def ? n.def->group : "";
            if (s == "Air and light" || s == "Depth" || s == "Sky") return 3;
            if (s == "Lens" || s == "Blur and glow" || s == "Film and tape" || (n.def && n.def->fn == "rain_streaks")) return 2;
        }
    }
    return 1;
}
