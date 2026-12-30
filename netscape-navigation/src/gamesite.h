// gamesite.h - the sites of the games on the desktop. Their text is in web\games.txt (web.h explains how it is written), the
// screenshots are in assets\shots: the self test takes them with the word shots, and tools\pack.ps1 puts them into the exe.
#pragma once

// A screenshot: width and height (2 bytes each), the number of colors, the colors, and one byte for each dot
static PicP shotPic(const str& name) {
    static std::map<str, PicP> had; PicP& p = had[name]; if (p) return p;
    const std::vector<u8> d = packed(widen(upper(name)).c_str(), L"ZSHOT"); if (d.size() < 5) return nullptr;
    const int w = d[0] | d[1] << 8, h = d[2] | d[3] << 8, n = d[4]; if (d.size() != 5 + (size_t)n * 3 + (size_t)w * h) return nullptr;
    Frames f(1, std::vector<u32>((size_t)w * h)); const u8 *pal = &d[5], *s = pal + n * 3;
    for (size_t i = 0; i < f[0].size(); i++) { const u8* c = pal + std::min<int>(s[i], n - 1) * 3; f[0][i] = 0xFF000000 | c[0] << 16 | c[1] << 8 | c[2]; }
    p = std::make_shared<Pic>(); p->alt = name; p->r[R_KIND] = KD_PICTURE; p->w = w; p->h = h; p->photo = true; p->g = std::make_shared<Gif>(encodeGif(f, w, h, 10, n, PM_ADAPT, 0)); return p;
}
static str gamePageUrl(const WebSite& w, int i) { return i ? w.url + "/" + w.posts[i].date + ".html" : w.url; }
// the buttons of the other games
static void otherGames(Pg& p, const WebSite* but) { p.center(); for (auto& s : webSites()) if (s.game && &s != but) { p.pic(linkPic(KD_BUTTON, s.url), s.url); p.raw(" "); } p.br(); }

static DocP gamePage(const Site& s, const str& url) {
    const WebSite& w = *s.web; const int n = (int)w.posts.size(); int at_ = s.path.empty() ? 0 : -1; for (int i = 0; i < n; i++) if (s.path == w.posts[i].date + ".html") at_ = i; if (at_ < 0) return notFound(url);
    const WebPost& q = w.posts[at_]; const u32 code = mixu(s.panel, s.fg, .1f), head = mixu(s.panel, s.fg, .2f); Frame1 f(s, url, at_ ? q.title + " - " + s.title : s.title); Pg& p = f.p; Rng& g = f.g; openPage(f);
    const bool side = s.seed & 1; const char* const HOME = "Front door";
    if (side) { p.left().beg(-100, 6).cell(140, (int)code, 1); for (int i = 0; i < n; i++) { p.t(i == at_ ? "<b>" + str(i ? cap(q.date) : HOME) + "</b>" : "{" + gamePageUrl(w, i) + "|" + (i ? cap(w.posts[i].date) : str(HOME)) + "}"); p.br(2); } p.pic(art(g, KD_ICON, s, "", "", 4, true)).br(); p.t("<small>Mood of the webmaster: " + q.mood + "</small>"); p.cell(0); }
    else { p.center().raw("[ "); for (int i = 0; i < n; i++) { const str t = i ? cap(w.posts[i].date) : str(HOME); p.t(i == at_ ? "<b>" + t + "</b>" : "{" + gamePageUrl(w, i) + "|" + t + "}"); p.raw(i + 1 < n ? " | " : " ]"); } p.br(); p.pic(dividerOf(s)).br(); }
    p.left().h(q.title, 26);
    // the text, with the screenshots where they belong
    str part; auto flush = [&] { if (!part.empty()) webBody(p, part, code, s.fg, s.acc, head); part.clear(); };
    for (auto& l : split(q.body, '\n')) {
        if (l.compare(0, 2, "@ ") != 0) { part += l + "\n"; continue; }
        flush(); auto v = split(l.substr(2), '|'); v.resize(2); p.center().beg(0, 6, 2, s.acc).cell(0, 0x000000, 1).pic(shotPic(trim(v[0]))); p.end().t("<small><i>" + trim(v[1]) + "</i></small>"); p.p().left();
    }
    flush(); p.center();
    if (!at_) { p.gap(4).btn("PLAY " + upper(s.title), "act:play:" + w.icon); p.br(); p.t("<small>(it does not have to be downloaded)</small>"); p.p(); }
    if (side) p.end();
    p.center().pic(dividerOf(s)).br(); p.t("<b>Other games that are on your computer</b>"); p.br(); otherGames(p, &w); p.t("Everything else is in {www.shareware-barn.com|the Shareware Barn}.").p(); if (at_) p.t("{" + w.url + "|Back to the front door}").p();
    p.t("You are player number"); p.br(); p.pic(art(g, KD_COUNTER, s, "", "", 1)); p.br(); p.t("<small>(c) 1997 " + w.owner + ". All rights reserved, also the left ones.</small>"); closePage(f); return f.d;
}
