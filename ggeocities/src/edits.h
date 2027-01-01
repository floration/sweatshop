// edits.h - every text a picture draws passes through ed(), which writes it down and puts your own words in its place. Nothing is rolled again for it. Included by draw.h before the fonts.
#pragma once

struct Edit1 { std::string a, b; bool typed = false; bool operator==(const Edit1& o) const { return a == o.a && b == o.b && typed == o.typed; } };   // typed: the picture also shows the beginning of it, letter by letter
typedef std::vector<Edit1> Edits;
struct Words { const Edits* e = nullptr; std::vector<std::string> seen; std::map<std::string, int> id, made; int raw = 0; };   // made: pieces of something that was already looked up
static thread_local Words* g_w = nullptr;
struct WordsOn { Words* was; WordsOn(Words* w) : was(g_w) { g_w = w; } ~WordsOn() { g_w = was; } };
struct Raw { Words* w; Raw() : w(g_w) { if (w) w->raw++; } ~Raw() { if (w) w->raw--; } };   // while one of these lives, texts are only measured
static bool edWorth(const std::string& s) { int n = 0; for (char c : s) n += isalnum((unsigned char)c) != 0; return n > 1 || (n == 1 && s.size() > 2); }
namespace edw { static std::string ed(const std::string& full) {
    Words* w = g_w; if (!w || w->raw || full.size() < 2 || full.size() > 400) return full; const size_t a = full.find_first_not_of(' '); if (a == std::string::npos) return full; const size_t z = full.find_last_not_of(' ') + 1; const std::string s = full.substr(a, z - a); if (s.size() < 2 || w->made.count(s)) return full;   // the spaces around it stay, many of them hold a column
    if (w->seen.size() < 900 && !w->id.count(s) && edWorth(s)) { w->id[s] = (int)w->seen.size(); w->seen.push_back(s); }
    if (w->e && !w->e->empty()) {
        for (auto& q : *w->e) if (q.a == s) { const std::string o = q.b.empty() ? " " : q.b; if (!w->id.count(o)) w->made[o]; return full.substr(0, a) + o + full.substr(z); }
        for (auto& q : *w->e) if (q.typed && s.size() < q.a.size() && !q.a.compare(0, s.size(), s)) { const std::string o = q.b.substr(0, (s.size() * q.b.size() + q.a.size() / 2) / q.a.size()); return o.empty() ? " " : o; }
    }
    return full;
} }
static std::string edLook(const std::string& s) { if (!g_w || g_w->raw || !g_w->e || g_w->e->empty()) return s; const size_t a = s.find_first_not_of(' '); if (a == std::string::npos) return s; const size_t z = s.find_last_not_of(' ') + 1; const std::string c = s.substr(a, z - a); if (c.size() < 2 || g_w->made.count(c)) return s; for (auto& q : *g_w->e) if (q.a == c) return s.substr(0, a) + (q.b.empty() ? " " : q.b) + s.substr(z); return s; }   // for measuring: nothing is written down, or every try at a line would be on the list
using namespace edw;   // in here because the tune editor is a namespace called ed
static const std::string& edMade(const std::string& s) { if (g_w && !g_w->raw && s.size() > 1 && !g_w->id.count(s) && g_w->made.size() < 4000) g_w->made[s]; return s; }
// what is worth a line in the editor: no half typed words, and no counter that runs through forty numbers
struct Seen { std::string s; bool typed = false; };
static std::vector<Seen> edList(const Words& w) {
    std::vector<Seen> o, nums; const std::vector<std::string>& v = w.seen; std::vector<u8> dead(v.size(), 0), typed(v.size(), 0); std::map<std::string, int> pat; std::vector<int> ix(v.size()); for (size_t i = 0; i < v.size(); i++) ix[i] = (int)i; std::sort(ix.begin(), ix.end(), [&](int a, int b) { return v[a] < v[b]; });
    for (size_t i = 0; i < ix.size();) { size_t j = i; while (j + 1 < ix.size()) { const std::string &p = v[ix[j]], &q = v[ix[j + 1]]; if (q.size() <= p.size() || q.size() > p.size() + 4 || q.compare(0, p.size(), p)) break; j++; } if (j - i >= 3) { for (size_t k = i; k < j; k++) dead[ix[k]] = 1; typed[ix[j]] = 1; } i = j + 1; }
    for (size_t i = 0; i < v.size(); i++) { if (dead[i]) continue; std::string p; int al = 0; for (char c : v[i]) { al += isalpha((unsigned char)c) != 0; const bool d = isdigit((unsigned char)c) != 0; if (d && !p.empty() && p.back() == '#') continue; p += d ? '#' : c; } if (p.find('#') != std::string::npos && ++pat[p] > 12) continue; (al ? o : nums).push_back({ v[i], typed[i] != 0 }); }
    o.insert(o.end(), nums.begin(), nums.end()); if (o.size() > 200) o.resize(200); return o;
}
static std::string edPrint(const std::string& s) { std::string o; for (char c : s) o += (unsigned char)c < 32 || (unsigned char)c > 126 ? ' ' : c; return o; }
