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
//
// games.txt has the sites of the games on the desktop (src\gamesite.h sets them). They have kind game, and
//   game room                    the name of the icon it has on the desktop
//   --- cheats | Title |         a page, at www.address.com/cheats.html. The first one is the front page
//   @ room | what one sees       the picture assets\shots\room.shot, taken by the self test (the word shots)
//
// letters.txt has what readers write under the posts:
//   === www.address.com          then   >>> 2   for the letters under post number 2 (the oldest is 1), and in there
//   name | text                  a letter                > name | text      an answer to the one above it
// guestbooks.txt has what visitors write into guestbooks, see src\guests.h:
//   ~~~ section                  one line for each guest. The section is a subject from words.h, an address, or a part of a site
// threads.txt, forum.txt and chat.txt have conversations, in sections that begin with %%%. src\talk.h explains and reads them
#pragma once
#include "pack.h"
#include "state.h"

struct WebLetter { str who, t; bool answer; };
struct WebPost { str date, title, mood, body; std::vector<WebLetter> letters; };
struct WebSite { str url, title, b1, b2, line, motifs, trend, topic, owner, words, intro; bool ad = false, game = false; str icon; u32 col[4] = {}; int cols = 0; std::vector<WebPost> posts; bool blog() const { return !ad && !game; } };

static std::vector<str> cells(const str& s, char d) { std::vector<str> o(1); for (char c : s) if (c == d) o.push_back(""); else o.back() += c; return o; }   // like split, but an empty cell counts
static str webText() { const std::vector<u8> d = packed(L"WEB", L"ZTEXT"); return str(d.begin(), d.end()); }
static std::map<str, std::vector<str>> g_guestLines;       // filled by webSites
static const std::vector<WebSite>& webSites() {
    static std::vector<WebSite> v; if (!v.empty()) return v; size_t at = 0;
    std::vector<str>* guests = nullptr;                    // the section of a guestbook we are in
    int under = -1;                                        // the post whose letters we are reading
    bool talking = false;                                  // conversations are for talk.h
    for (auto& l : split(webText(), '\n')) {
        if (l.compare(0, 4, "%%% ") == 0 || l.compare(0, 4, "@@@ ") == 0) talking = true;   // @@@: a site of zone.h
        else if (l.compare(0, 4, "=== ") == 0 || l.compare(0, 4, "~~~ ") == 0) talking = false;
        if (talking) continue;
        if (l.compare(0, 4, "~~~ ") == 0) { guests = &g_guestLines[trim(l.substr(4))]; continue; }
        if (l.compare(0, 4, "=== ") == 0) guests = nullptr, under = -1;
        if (guests) { if (!trim(l).empty()) guests->push_back(trim(l)); continue; }
        if (l.compare(0, 4, ">>> ") == 0) { under = atoi(l.c_str() + 4) - 1; continue; }
        if (under >= 0) {
            const bool answer = l.compare(0, 2, "> ") == 0; const size_t bar = l.find(" | ");
            if (bar != str::npos && at < v.size() && under < (int)v[at].posts.size()) v[at].posts[under].letters.push_back({ trim(l.substr(answer ? 2 : 0, bar - (answer ? 2 : 0))), trim(l.substr(bar + 3)), answer });
            continue;
        }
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
        if (k == "kind") s.ad = t == "ad", s.game = t == "game"; else if (k == "game") s.icon = t; else if (k == "title") s.title = t; else if (k == "line") s.line = t;
        else if (k == "button") { auto q = split(t, '/'); q.resize(2); s.b1 = trim(q[0]); s.b2 = trim(q[1]); }
        else if (k == "motif") s.motifs = t; else if (k == "trend") s.trend = t; else if (k == "topic") s.topic = t;
        else if (k == "owner") s.owner = t; else if (k == "words") s.words = t; else if (k == "intro") s.intro = t;
        else if (k == "colors") for (auto& c : split(t, ' ')) if (s.cols < 4) s.col[s.cols++] = (u32)strtoul(c.c_str(), 0, 16);
    }
    return v;
}
static const std::vector<str>& guestLines(const str& section) { static const std::vector<str> none; webSites(); auto it = g_guestLines.find(section); return it == g_guestLines.end() ? none : it->second; }
static const WebSite* webAt(const str& root) { static std::map<str, const WebSite*> m; if (m.empty()) for (auto& s : webSites()) m[s.url] = &s; auto it = m.find(root); return it == m.end() ? nullptr : it->second; }
static const WebSite& webPick(Rng& g, bool ad) { std::vector<const WebSite*> c; for (auto& s : webSites()) if (s.ad == ad && !s.game) c.push_back(&s); return *c[g.i((int)c.size())]; }
static const WebSite* gameSite(const str& icon) { for (auto& s : webSites()) if (s.game && s.icon == icon) return &s; return nullptr; }
static str gameUrl(const str& icon) { const WebSite* s = gameSite(icon); return s ? s->url : "www.shareware-barn.com"; }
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
