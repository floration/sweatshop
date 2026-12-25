// web.h - the sites that are written by hand: the long technical blogs and the companies behind the ads.
// They live in web\*.txt as plain text and are packed into the exe. This reads them and sets their pages.
//
//   === www.address.com          a new site, or more posts for one from an earlier file. Then one "key value" per line:
//   kind blog | ad               title, button FIRST / SECOND, line (the slogan on the banner), motif a,b,c,
//                                trend, topic, owner, colors page text link lines, words (for the search), intro
//   --- 1997-08-14 04:12 | Title | mood      a new post. An ad has one, without a date
//   # heading      | code or drawing, spaces are kept      - bullet      > quote
//   + a table row ; next cell ; next cell      $ something to order | 9.95
//   everything else is a paragraph, with <b> <i> <small> and {address|label}
#pragma once
#include "pack.h"
#include "state.h"

struct WebPost { str date, title, mood, body; };
struct WebSite { str url, title, b1, b2, line, motifs, trend, topic, owner, words, intro; bool ad = false; u32 col[4] = {}; int cols = 0; std::vector<WebPost> posts; };

static std::vector<str> cells(const str& s, char d) { std::vector<str> o(1); for (char c : s) if (c == d) o.push_back(""); else o.back() += c; return o; }   // like split, but an empty cell counts
static str webText() { const std::vector<u8> d = packed(L"WEB", L"ZTEXT"); return str(d.begin(), d.end()); }
static const std::vector<WebSite>& webSites() {
    static std::vector<WebSite> v; if (!v.empty()) return v; size_t at = 0;
    for (auto& l : split(webText(), '\n')) {
        if (l.compare(0, 4, "=== ") == 0) { const str u = trim(l.substr(4)); for (at = 0; at < v.size() && v[at].url != u; at++) {} if (at == v.size()) { v.push_back({}); v[at].url = u; } continue; }
        if (v.empty()) continue;
        WebSite& s = v[at];
        if (l.compare(0, 4, "--- ") == 0) {
            auto q = cells(l.substr(4), '|'); q.resize(3);
            s.posts.push_back({ trim(q[0]), trim(q[1]), trim(q[2]), "" }); continue;
        }
        if (!s.posts.empty()) { s.posts.back().body += l + "\n"; continue; }
        const size_t sp = l.find(' '); if (sp == str::npos) continue;
        const str k = l.substr(0, sp), t = trim(l.substr(sp + 1));
        if (k == "kind") s.ad = t == "ad"; else if (k == "title") s.title = t; else if (k == "line") s.line = t;
        else if (k == "button") { auto q = split(t, '/'); q.resize(2); s.b1 = trim(q[0]); s.b2 = trim(q[1]); }
        else if (k == "motif") s.motifs = t; else if (k == "trend") s.trend = t; else if (k == "topic") s.topic = t;
        else if (k == "owner") s.owner = t; else if (k == "words") s.words = t; else if (k == "intro") s.intro = t;
        else if (k == "colors") for (auto& c : split(t, ' ')) if (s.cols < 4) s.col[s.cols++] = (u32)strtoul(c.c_str(), 0, 16);
    }
    return v;
}
static const WebSite* webAt(const str& root) { static std::map<str, const WebSite*> m; if (m.empty()) for (auto& s : webSites()) m[s.url] = &s; auto it = m.find(root); return it == m.end() ? nullptr : it->second; }
static const WebSite& webPick(Rng& g, bool ad) { std::vector<const WebSite*> c; for (auto& s : webSites()) if (s.ad == ad) c.push_back(&s); return *c[g.i((int)c.size())]; }
static int wordsIn(const str& s) { int n = 0; bool in = false; for (char c : s) { const bool w = c > ' '; n += w && !in; in = w; } return n; }
static str firstPart(const str& body) { for (auto& l : split(body, '\n')) if (l.size() > 60 && !strchr("#|-+>$", l[0])) return l; return ""; }

static str hex6(u32 c) { char b[8]; snprintf(b, sizeof b, "%06X", c & 0xFFFFFF); return b; }
// the text of one post. code: the background of the listings, line: the lines of the tables
static void webBody(Pg& p, const str& body, u32 code, u32 ink, u32 line, u32 head) {
    const auto v = split(body, '\n'); auto rest = [&](size_t i) { return v[i].size() > 2 ? v[i].substr(2) : str(); };
    auto is = [&](size_t i, char c) { return i < v.size() && !v[i].empty() && v[i][0] == c && (v[i].size() < 2 || v[i][1] == ' '); };
    for (size_t i = 0; i < v.size(); i++) {
        if (v[i].empty()) continue;
        p.left();
        if (is(i, '#')) { p.gap(6).h(rest(i), 20); }
        else if (is(i, '|')) {
            p.beg(-100, 8, 1, line).cell(0, code); const u32 was = p.col; p.col = ink;
            for (; is(i, '|'); i++) { p.code(rest(i)); p.br(); }
            p.col = was; p.end().p(); i--;
        } else if (is(i, '+')) {
            p.beg(-100, 5, 1, line); bool first = true;
            for (; is(i, '+'); i++) { if (!first) p.row(); for (auto& c : cells(rest(i), ';')) p.cell(0, first ? (int)head : (int)code).t("<c=" + hex6(ink) + ">" + (first ? "<b>" : "") + trim(c) + (first ? "</b>" : "") + "</c>"); first = false; }
            p.end().p(); i--;
        } else if (is(i, '-')) { p.beg(-100, 2); bool first = true; for (; is(i, '-'); i++) { if (!first) p.row(); first = false; p.cell(26, -1, 2).t("<b>*</b>"); p.cell(0).t(rest(i)); } p.end().p(); i--; }
        else if (is(i, '>')) { p.beg(-92, 8).cell(0).t("<i>" + rest(i) + "</i>"); p.end().p(); }
        else if (is(i, '$')) { p.beg(-96, 6, 1, line); bool first = true; for (; is(i, '$'); i++) { auto q = split(rest(i), '|'); q.resize(2); if (!first) p.row(); first = false; p.cell(0, (int)code).t("<c=" + hex6(ink) + "><b>" + trim(q[0]) + "</b></c>"); p.cell(110, (int)code, 1).t("<c=" + hex6(ink) + "><b>$" + trim(q[1]) + "</b></c>"); p.cell(110, (int)code, 1).btn("ORDER NOW", "act:order"); } p.end().p(); i--; }
        else { p.t(v[i]); p.p(); }
    }
}
