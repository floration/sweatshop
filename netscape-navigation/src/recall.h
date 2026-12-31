// recall.h - the second and third part of the brain: what everybody knows. Part of brain.h.
//
// The library: every sentence people have ever said about something on this web (facts about the subjects, arguments in the forum, talk in the
// rooms) is indexed once. find() gives the ones that fit best to some words, by tf-idf: a word that is rare counts more than one that is everywhere.
// The graph: web\graph.txt, "gary | is afraid of | geese". Whoever is asked about gary knows the lines that begin with him, and between
// two things there may be a way: gary owes 9 dollars, and 9 dollars belong to debbie.
#pragma once
#include <unordered_map>

// ------------------------------------------------------------------ the library
static str stemOf(str w) {
    if (const size_t a = w.find('\''); a != str::npos) w = w.substr(0, a);
    auto cut = [&](const char* e, size_t keep) { const size_t n = strlen(e); if (w.size() >= n + keep && w.compare(w.size() - n, n, e) == 0) { w.resize(w.size() - n); return true; } return false; };
    if (cut("ies", 3)) return w + "y";
    if (w.size() > 3 && w.back() == 's' && w[w.size() - 2] != 's') w.pop_back();
    if (cut("ing", 4) || cut("ed", 4)) if (w.size() > 3 && w[w.size() - 1] == w[w.size() - 2]) w.pop_back();
    return w;
}
static bool isStop(const str& w) {
    static const std::set<str> s = [] { std::set<str> o; for (auto& w : split("a an the and or but if then than so as at by for from in into of off on out to up with about over under is are was were be been being am do does did done have has had having will would can could should may might must not no yes i you he she it we they me him her us them my your his its our their mine yours this that these those there here what who whom which when where why how all any some every each both few more most other such only own same too very just also ever never always now again once please ok okay oh well yeah hey hi hello get got go goes going went come came say says said tell told know knows knew think thinks thought want wants make makes made one two thing things something anything nothing somebody anybody nobody everybody really still even much many lot like likes liked good bad time day way because let see look new people right us thank thanks lol haha tonight today", ' ')) o.insert(w); return o; }();
    return w.size() < 3 || s.count(w) || isdigit((u8)w[0]);
}
struct Library {
    struct Doc { str t; int topic; bool answer; float len; };   // answer: somebody said it to somebody, so it is found by what came before it
    std::vector<Doc> docs; std::unordered_map<str, std::vector<std::pair<int, float>>> where;   // the lines a word is in, and how often
    std::unordered_map<str, float> idf;
    void add(const str& key, const str& t, int topic, bool answer) {
        if (has(t, "{") || has(t, "}") || t.size() < 12 || t.size() > (answer ? 110u : 170u)) return;
        if (answer && (has(t, "{") || t.compare(0, 3, "he ") == 0 || t.compare(0, 4, "she ") == 0 || has(t, "signed it"))) return;   // about somebody nobody here knows
        std::map<str, float> n; for (auto& w : wordsOf(key)) if (!isStop(w)) n[stemOf(w)] += 1;
        if (n.empty()) return;
        for (auto& k : n) where[k.first].push_back({ (int)docs.size(), k.second });
        docs.push_back({ t, topic, answer, 0 });
    }
    void talk(const Talk& t, int topic) {
        const TalkLine* last = nullptr;
        for (auto& l : t.v) {
            if (l.kind != TK_SAY) { last = nullptr; continue; }
            if (last && last->who != l.who) add(last->t + " " + (last == &t.v[0] ? t.name : str()), asChat(l.t), topic, true);
            last = &l;
        }
    }
    Library() {
        for (int i = 0; i < NTOPIC; i++) {
            const str n = str(" ") + TOPICS[i].name;
            for (auto& f : split(TOPICS[i].facts, '|')) add(f + n, asChat(f), i, false);
            for (auto& t : talks(str("topic ") + TOPICS[i].name)) { if (!t.v.empty() && t.v[0].kind == TK_SAY) add(t.v[0].t + n, asChat(t.v[0].t), i, false); talk(t, i); }
        }
        for (auto& s : talkSections()) if (s.head.compare(0, 5, "room ") == 0 || s.head.compare(0, 7, "thread ") == 0) for (auto& t : talks(s.head)) talk(t, -1);
        for (auto& w : where) { const float f = idf[w.first] = logf(1 + docs.size() / (float)w.second.size()); for (auto& p : w.second) { p.second *= f; docs[p.first].len += p.second * p.second; } }
        for (auto& d : docs) d.len = sqrtf(d.len);
    }
    struct Hit { float score; int doc; };
    std::vector<Hit> find(const Words& q, int topic = -1, float extra = 0) const {   // extra: a bonus for lines about this subject
        std::map<str, float> n; float len = 0; for (auto& w : q) if (!isStop(w)) n[stemOf(w)] += 1;
        std::unordered_map<int, float> sum;
        for (auto& k : n) {
            const auto it = where.find(k.first); const float f = it == where.end() ? 6.f : idf.at(k.first); len += k.second * k.second * f * f;   // a word nobody knows makes everything else less sure
            if (it != where.end()) for (auto& p : it->second) sum[p.first] += p.second * k.second * f;
        }
        std::vector<Hit> v; len = sqrtf(std::max(.01f, len));
        for (auto& s : sum) { const float c = s.second / (len * docs[s.first].len) + (extra > 0 && docs[s.first].topic == topic ? extra : 0); if (c > .12f) v.push_back({ c, s.first }); }
        std::sort(v.begin(), v.end(), [](const Hit& a, const Hit& b) { return a.score != b.score ? a.score > b.score : a.doc < b.doc; });
        if (v.size() > 24) v.resize(24);
        return v;
    }
};
static const Library& library() { static const Library l; return l; }

// ------------------------------------------------------------------ the graph
struct Graph {
    struct Node { str name; int topic = -1; std::vector<int> edges; };
    struct Edge { int from, to; str t; };                  // to: -1 if it leads to nothing that has a name. t: the whole sentence
    std::vector<Node> nodes; std::vector<Edge> edges; std::map<str, int> alias;
    Graph() {
        std::vector<std::pair<int, str>> rest;
        for (auto& l : talkList("graph")) {
            auto q = cells(l, '|'); if (q.size() < 3) continue;
            const size_t e = q[0].find('='); const str name = trim(q[0].substr(0, e));
            if (!alias.count(name)) { alias[name] = (int)nodes.size(); nodes.push_back({ name }); }
            const int n = alias[name];
            if (e != str::npos) for (auto& a : split(q[0].substr(e + 1), ',')) if (!alias.count(trim(a))) alias[trim(a)] = n;
            rest.push_back({ n, trim(q[1]) + " | " + trim(q[2]) });
        }
        for (auto& r : rest) {
            const size_t bar = r.second.find(" | "); const auto w = wordsOf(r.second.substr(bar + 3)); int to = -1;
            for (int n : named(w)) if (n != r.first) { to = n; break; }
            const int id = (int)edges.size(); edges.push_back({ r.first, to, nodes[r.first].name + " " + swapAll(r.second, " | ", " ") });
            nodes[r.first].edges.push_back(id); if (to >= 0) nodes[to].edges.push_back(id);
        }
        // every subject of the web is a thing as well, by all of its names
        for (int i = 0; i < NTOPIC; i++) {
            const str name = lower(TOPICS[i].name); int n = -1;
            if (auto it = alias.find(name); it != alias.end()) n = it->second; else { n = (int)nodes.size(); nodes.push_back({ name }); alias[name] = n; }
            if (nodes[n].topic < 0) nodes[n].topic = i;
            auto also = [&](const str& a) { if (a.size() > 2 && !alias.count(a) && !isStop(a) && !isIn(a, "watch|dark|secret|truth|spell|spirit|collect|yard|strike|cook|play|sign|light|run|page|home|party|dream|dreams|rain|free|band|trick|big|blades|edges|holes|waves|contacts|handles|seconds")) alias[a] = n; };
            for (auto& k : split(TOPICS[i].keys, ',')) also(lower(k)), also(lower(k) + "s");
            for (auto& k : split(TOPICS[i].things, ',')) { also(lower(k)); if (lower(k).back() == 's') also(lower(k).substr(0, k.size() - 1)); }
        }
    }
    std::vector<int> named(const Words& w) const {         // the things in a sentence, longest names first
        std::vector<int> v;
        for (size_t i = 0; i < w.size();) {
            size_t n = std::min<size_t>(4, w.size() - i);
            for (; n; n--) if (auto it = alias.find(joined(w, i, i + n)); it != alias.end()) { if (std::find(v.begin(), v.end(), it->second) == v.end()) v.push_back(it->second); break; }
            i += std::max<size_t>(1, n);
        }
        return v;
    }
    // the shortest way from one thing to another, as sentences
    std::vector<str> way(int a, int b, u64 salt) const {
        std::vector<int> by(nodes.size(), -2); std::deque<int> q = { a }; by[a] = -1;
        while (!q.empty() && by[b] == -2) {
            const int n = q.front(); q.pop_front(); const size_t m = nodes[n].edges.size();
            for (size_t k = 0; k < m; k++) { const Edge& e = edges[nodes[n].edges[(k + salt) % m]]; const int to = e.from == n ? e.to : e.from; if (to < 0 || by[to] != -2) continue; by[to] = nodes[n].edges[(k + salt) % m]; q.push_back(to); }
        }
        std::vector<str> v; if (by[b] < 0) return v;
        for (int n = b; n != a;) { const Edge& e = edges[by[n]]; v.insert(v.begin(), e.t); n = e.from == n ? e.to : e.from; }
        return v;
    }
};
static const Graph& graph() { static const Graph g; return g; }
