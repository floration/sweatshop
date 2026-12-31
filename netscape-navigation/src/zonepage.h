// zonepage.h - draws the pages of zone.h. Part of site.h. The text says what comes next, line after line; here is what every kind of line looks like.
// The self test calls every page, and zoneBad() collects the words nobody knows.
#pragma once

static std::vector<str>* g_zoneBad = nullptr;              // the self test listens here
static void zoneBad(const ZoneSite& z, const str& what) { if (g_zoneBad) g_zoneBad->push_back(z.url + ": " + what); }

struct ZoneDraw {
    const ZoneSite& z; const Site& s; DocP d; Pg p; Rng g; str bullet; int deep = 0; bool linked = false;
    ZoneDraw(const ZoneSite& a, const Site& b, DocP q) : z(a), s(b), d(q), p(q), g(q->seed ^ 0x2071) { p.said = true; p.paper = (int)paper(); }

    // ------------------------------------------------------------------ colors, addresses
    u32 paper() const { return z.look.box != 0xFFFFFFFF ? z.look.box : z.look.bg; }
    u32 tone(float k) const { return mixu(paper(), z.look.fg, k); }
    str full(const str& a) {                               // a page of this site, or somewhere else
        if (a.empty() || a == "index.html") { linked = true; return z.url; } if (a == "?") return randUrl(g); if (a == "mail") return "act:mail";
        for (const char* k : { "www.", "home.", "members.", "act:" }) if (a.compare(0, strlen(k), k) == 0) return a;
        return z.url + "/" + a;
    }
    str links(const str& t) {                              // {page.html|label} becomes {www.site.com/page.html|label}
        str o; const str q = swapAll(t, "{ME}", GS.nick); size_t at = 0;
        while (at < q.size()) { const size_t a = q.find('{', at), m = a == str::npos ? a : q.find('|', a), e = a == str::npos ? a : q.find('}', a); if (e == str::npos || m == str::npos || m > e) break; o += q.substr(at, a - at) + "{" + full(q.substr(a + 1, m - a - 1)) + q.substr(m, e - m + 1); at = e + 1; }
        return o + q.substr(at);
    }
    void typed(const str& l) {                             // preformatted, and still with links in it
        size_t at = 0; while (true) {
            const size_t a = l.find('{', at), m = a == str::npos ? a : l.find('|', a), e = a == str::npos ? a : l.find('}', a); const str to = e == str::npos || m == str::npos || m > e ? "" : l.substr(a + 1, m - a - 1);
            if (to.empty() || (to != "?" && to.find('.') == str::npos && to.compare(0, 4, "act:"))) { p.code(l.substr(at)); return; }
            if (a > at) p.code(l.substr(at, a - at)); p.href = full(to); p.code(l.substr(m + 1, e - m - 1)); p.href.clear(); at = e + 1; if (at >= l.size()) return;
        }
    }
    void typed(const std::vector<str>& v) { for (auto& l : v) typed(l), p.br(); }

    // ------------------------------------------------------------------ pictures
    int motif(const str& n) { const int m = motifId(n); if (m < 0) zoneBad(z, "no motif " + n); return std::max(0, m); }
    PicP gif(int kind, const str& what, const str& words = "", int size = -1) {
        Roll o; o.kind = kind; o.trend = trendId(z.look.trend.c_str()); o.motif = o.motif2 = motif(what.empty() ? z.look.motif : what); o.own = true; o.text = words; o.size = size; o.pal = s.pal; return rollPic(g, o);
    }
    PicP letters(int kind, const str& w) { Roll o; o.kind = kind; o.trend = trendId(z.look.trend.c_str()); o.pal = s.pal; o.motif = motif(z.look.motif); o.text = w; o.size = kind == KD_WORD3D ? w.size() > 9 ? 6 : 2 : w.size() > 18 ? 1 : w.size() > 10 ? 3 : 4; return rollPic(g, o); }

    // ------------------------------------------------------------------ "! command words"
    void command(const str& line) {
        const size_t sp = line.find(' '); const str c = line.substr(0, sp), a = sp == str::npos ? "" : trim(line.substr(sp + 1)); auto w = split(a, ' '); auto part = cells(a, '|'); for (auto& q : part) q = trim(q); part.resize(4);
        auto n = [&](size_t i, int other) { return i < w.size() ? atoi(w[i].c_str()) : other; };
        if (c == "center") p.center(); else if (c == "left") p.left(); else if (c == "right") p.right();
        else if (c == "gap") p.gap(n(0, 20)); else if (c == "hr") p.hr(n(0, 0)); else if (c == "br") p.br();
        else if (c == "line") p.center().pic(gif(KD_DIVIDER, "", "", n(0, 1))).br();
        else if (c == "ink") p.col = a.empty() ? z.look.fg : (u32)strtoul(a.c_str(), 0, 16);
        else if (c == "font") { p.f = family(w[0]); p.px = n(1, z.look.size); }
        else if (c == "big") p.h(links(a.substr(a.find(' ') + 1)), n(0, 40));
        else if (c == "blink") p.t("<blink>" + links(a) + "</blink>").br();
        else if (c == "marq") p.marq(a, p.col);
        else if (c == "word") p.pic(letters(KD_WORD, a)).br(); else if (c == "word3d") p.pic(letters(KD_WORD3D, a)).br();
        else if (c == "pic") picture(w, part[1]);
        else if (c == "row") { const int px = n(2, 32); if (kindPx(px) < 0) zoneBad(z, "no icons of " + num(px)); const PicP q = iconPic(MOTIFS[motif(w[0])].name, px); for (int i = 0; i < n(1, 9); i++) p.pic(q).raw(" "); p.br(); }
        else if (c == "cam") camera(part);
        else if (c == "ascii") { if (!typeArtKnown(a)) zoneBad(z, "no drawing " + a); typeOut(p, typeDrawing(a)); }
        else if (c == "asciipic") typeOut(p, typePicture(MOTIFS[motif(w[0])].name, n(1, 60), lumu(paper()) < .45f));
        else if (c == "fig") typeOut(p, typeWord(part[0], atoi(part[1].c_str())));
        else if (c == "banner") p.pic(linkPic(KD_BANNER, full(a)), full(a)).br(); else if (c == "button") p.pic(linkPic(KD_BUTTON, full(a)), full(a)).raw(" ");
        else if (c == "buttons") { std::set<str> had = { z.url }; for (int i = 0; i < n(0, 5); i++) { const str u = randUrl(g); if (had.insert(u).second) p.pic(linkPic(KD_BUTTON, u), u).raw(" "); } p.br(); }
        else if (c == "me") p.pic(linkPic(KD_BUTTON, z.url), z.url).br();
        else if (c == "btn") p.btn(part[0], full(part[1])).raw("  ");
        else if (c == "count") p.pic(gif(KD_COUNTER, "", "", 1)).br();
        else if (c == "award") p.pic(gif(KD_BADGE, part[1], part[0])).raw(" ");
        else if (c == "loading") p.pic(gif(KD_LOADER, "")).br();
        else if (c == "build") { static const char* const M[] = { "digger", "barricade", "cone", "hammer", "warning", "siren" }; for (int i = 0; i < n(0, 5); i++) p.pic(iconPic(M[(i + (int)(z.url.size())) % 6], 48)).raw(" "); p.br(); }
        else if (c == "gone") { p.beg(n(0, 160), 6, 1, 0x808080).cell(0, 0xE8E8E8).t("<c=404040><small>[X] " + (w.size() > 2 ? a.substr(w[0].size() + w[1].size() + 2) : str("image")) + "</small></c>"); for (int i = 0; i < n(1, 0); i++) p.br(); p.end(); }   // a picture that is not there any more
        else if (c == "field") p.field(n(0, 240));
        else if (c == "sign") sign(a);
        else if (c == "mail") p.t("{act:mail|" + (a.empty() ? "Write to me" : a) + "}").br();
        else if (c == "exe") { const str slug = w[0], u = z.url + "/files/" + slug; p.beg(-96, 6, 1, tone(.4f)).cell(64, (int)tone(.06f), 1).pic(iconPic(MOTIFS[gameOf(slug).motif].name, 48), u); p.cell(0, (int)tone(.06f)).t("<b>{" + u + "|" + slug + "}</b> <small>(" + num(gameOf(slug).kb) + " KB)</small><br>" + links(part[1])); p.end().gap(6); }
        else if (c == "ring") ring_(a);
        else if (c == "popups") d->popups = n(0, 1); else if (c == "comment") d->comment = a; else if (c == "bullet") bullet = a;
        else zoneBad(z, "what is ! " + c);
    }
    static int kindPx(int px) { const auto& v = kindSizes(KD_ICON); for (int i = 0; i < (int)v.size(); i++) if (v[i].w == px) return i; return -1; }
    void picture(const std::vector<str>& w, const str& to) {   // ! pic icon frog 60 | page.html
        static const std::map<str, int> K = { { "icon", KD_ICON }, { "solid", KD_ICON3D }, { "sticker", KD_STICKER }, { "picture", KD_PICTURE }, { "poster", KD_POSTER }, { "badge", KD_BADGE }, { "stamp", KD_STAMP }, { "face", KD_AVATAR }, { "card", KD_CARD } };
        auto it = K.find(w.empty() ? "" : w[0]); if (it == K.end() || w.size() < 2) { zoneBad(z, "! pic " + (w.empty() ? "" : w[0])); return; } const int px = w.size() > 2 ? atoi(w[2].c_str()) : 0; const str u = to.empty() ? "" : full(to);
        if (it->second == KD_ICON) { if (px && kindPx(px) < 0) zoneBad(z, "no icons of " + num(px)); p.pic(iconPic(MOTIFS[motif(w[1])].name, px ? px : 60), u); } else p.pic(gif(it->second, w[1], "", w.size() > 2 && isdigit((u8)w[2][0]) ? px : it->second == KD_ICON3D ? 6 : -1), u);
        p.raw(" ");
    }
    void camera(const std::vector<str>& q) {               // ! cam subject | caption | size 0 to 4 | wishes like in photos.txt
        const int kind = camKindOf(q[0]); if (kind < 0) zoneBad(z, "the camera does not know " + q[0]); Recipe r = camRecipe(s, std::max<int>(kind, KD_CAM), hashStr(z.url + q[1] + q[3]));
        r[R_GOOF] = 0; if (!q[3].empty()) { str order = q[3] + ": x"; if (!camOrder(r, order)) zoneBad(z, "a wish in " + q[3]); }
        p.pic(camPic(r, false, q[2].empty() ? 2 : atoi(q[2].c_str())), "", 1).br(); if (!q[1].empty()) p.t("<small>" + links(q[1]) + "</small>").br(); p.gap(6);
    }
    void sign(const str& label) {
        p.field(280); p.raw(" "); p.btn(label.empty() ? "Sign" : label, "act:sign"); p.br(); p.gap(8);
        const auto it = GS.books.find(z.url); if (it != GS.books.end()) for (size_t i = it->second.size(); i-- > 0;) { const auto q = tabs(it->second[i]); guest(q[0], q.size() > 1 ? q[1] : ""); }
    }
    void guest(const str& who, const str& what) { p.left().beg(-100, 5).cell(130).t("<b>" + who + "</b>"); p.cell(0, (int)tone(.07f)).t(what); p.end().gap(3); }
    void ring_(const str& name) {                          // the neighbors from the same street
        std::vector<const ZoneSite*> v; int me = 0; for (auto& q : zoneSites()) if (q.hood == z.hood) { if (&q == &z) me = (int)v.size(); v.push_back(&q); } const int n = (int)v.size();
        p.center().t("<small>" + (name.empty() ? "This page is part of a ring" : name) + "</small><br>[ {" + v[(me + n - 1) % n]->url + "|<< Prev} | {" + v[g.i(n)]->url + "|Random} | {" + v[(me + 1) % n]->url + "|Next >>} ]").br();
    }

    // ------------------------------------------------------------------ one line after the other
    int family(const str& n) { static const std::map<str, int> F = { { "times", TF_TIMES }, { "comic", TF_COMIC }, { "courier", TF_COURIER }, { "arial", TF_ARIAL }, { "verdana", TF_VERDANA }, { "georgia", TF_GEORGIA }, { "impact", TF_IMPACT } }; auto it = F.find(n); if (it == F.end()) { zoneBad(z, "no font " + n); return TF_TIMES; } return it->second; }
    static bool is(const std::vector<str>& v, size_t i, char c) { return i < v.size() && v[i][0] == c && (v[i].size() < 2 || v[i][1] == ' '); }
    static str rest(const str& l) { return l.size() > 2 ? l.substr(2) : str(); }
    void lines(const std::vector<str>& v) {
        std::vector<std::pair<int, int>> fonts;            // a box does not change the letters outside
        bool beside = false;                               // small pictures and buttons stand next to each other, whatever comes after them begins below
        for (size_t i = 0; i < v.size(); i++) {
            const str& l = v[i]; bool joins = false; for (const char* k : { "! pic ", "! award ", "! btn ", "! button " }) joins |= l.compare(0, strlen(k), k) == 0;
            if (beside && !joins && l != "! br" && l != "||" && l != "]]") p.br(); beside = joins;
            if (l.compare(0, 2, "[[") == 0) {
                auto w = split(l.substr(2), ' '); deep++; fonts.push_back({ p.f, p.px }); if (w[0] == "box") { const u32 c = w.size() > 1 ? (u32)strtoul(w[1].c_str(), 0, 16) : tone(.1f); p.beg(w.size() > 2 ? atoi(w[2].c_str()) : -100, 10, w.size() > 3 ? atoi(w[3].c_str()) : 0, z.look.link).cell(0, (int)c, p.al); if (w.size() > 4) p.col = (u32)strtoul(w[4].c_str(), 0, 16); }
                else if (w[0] == "cols") p.beg(-100, 8).cell(w.size() > 1 ? atoi(w[1].c_str()) : 0); else zoneBad(z, l); continue;
            }
            if (l == "||" || l.compare(0, 3, "|| ") == 0) { if (deep) p.cell(l.size() > 3 ? atoi(l.c_str() + 3) : 0); continue; }
            if (l == "]]") { if (deep) { deep--; p.end().gap(6); p.f = fonts.back().first; p.px = fonts.back().second; fonts.pop_back(); } else zoneBad(z, "]] without [["); continue; }
            if (is(v, i, '!')) { command(trim(rest(l))); continue; }
            if (l.compare(0, 3, "## ") == 0) { p.h(links(l.substr(3)), 19); continue; }
            if (is(v, i, '#')) { p.gap(4).h(links(rest(l)), 28); continue; }
            if (is(v, i, '|')) { TypeArt q; for (; is(v, i, '|'); i++) q.push_back(rest(v[i])); i--; if (p.al == 1) q = squared(q); typed(q); p.gap(6); continue; }
            if (is(v, i, '/')) { for (; is(v, i, '/'); i++) p.t("<i>" + links(rest(v[i])) + "</i>").br(); i--; p.gap(10); continue; }
            if (is(v, i, '-')) { p.beg(-100, 2); bool first = true; for (; is(v, i, '-'); i++) { if (!first) p.row(); first = false; p.cell(26, -1, 2); if (bullet.empty()) p.t("<b>*</b>"); else p.pic(iconPic(MOTIFS[motif(bullet)].name, 24)); p.cell(0).t(links(rest(v[i]))); } i--; p.end().gap(6); continue; }
            if (is(v, i, '>')) { p.beg(-92, 8).cell(0, (int)tone(.07f)).t("<i>" + links(rest(l)) + "</i>"); p.end().gap(6); continue; }
            if (is(v, i, '+')) {
                std::vector<int> wide; for (size_t k = i; is(v, k, '+'); k++) { const auto q = cells(rest(v[k]), ';'); wide.resize(std::max(wide.size(), q.size())); for (size_t n = 0; n < q.size(); n++) wide[n] = std::max(wide[n], (int)trim(q[n]).size()); }
                const int most = *std::max_element(wide.begin(), wide.end()); for (int& n : wide) n = n <= 16 && most > 24 ? n * (p.px * 5 / 8 + 1) + 14 : 0;   // a column of short words does not need half the page
                p.beg(-100, 5, 1, tone(.4f)); bool first = true; for (; is(v, i, '+'); i++) { if (!first) p.row(); size_t at = 0; for (auto& c : cells(rest(v[i]), ';')) p.cell(wide[at++],(int)tone(first ? .16f : .03f)).t((first ? "<b>" : "") + links(trim(c)) + (first ? "</b>" : "")); first = false; } i--; p.end().gap(8); continue; }
            if (is(v, i, ':')) { static const u32 INK[] = { 0xC02020, 0x2040C0, 0x208030, 0xA020A0, 0xA06010, 0x108080 }; for (; is(v, i, ':'); i++) { auto q = split(rest(v[i]), '~'); const str who = trim(q[0]); size_t t = v[i].find('~'); u32 c = INK[hashStr(who) % 6]; if (lumu(paper()) < .5f) c = mixu(c, 0xFFFFFF, .5f); if (t == str::npos) p.t("<i>*** " + links(who) + "</i>").br(); else p.t("<c=" + hex6(c) + "><b><" + who + "></b></c> " + links(trim(v[i].substr(t + 1)))).br(); } i--; p.gap(8); continue; }
            if (is(v, i, '?')) { auto q = cells(rest(l), '|'); q.resize(2); guest(trim(q[0]), links(trim(q[1]))); continue; }
            if (is(v, i, '=')) { entryHead(p); for (; is(v, i, '='); i++) { auto q = cells(rest(v[i]), '|'); q.resize(4); entryRow(p, z.url, { trim(q[0]), trim(q[1]), trim(q[2]), trim(q[3]) }); } i--; p.hr(); continue; }
            p.t(links(l)).br(); p.gap(10);
        }
        while (deep > 0) { deep--; p.end(); zoneBad(z, "[[ without ]]"); }
    }
};
static DocP zonePage(const Site& s, const str& url) {
    const ZoneSite& z = *s.zone; const ZonePage* q = z.page(s.path == "index.html" ? "" : s.path); if (!q || q->file == "_menu") return nullptr; const ZoneLook& k = z.look;
    auto d = std::make_shared<Doc>(); d->url = url; d->title = q->title; d->seed = hashStr(url); d->bg = k.bg; d->fg = k.fg; d->link = k.link; d->vlink = mixu(k.link, k.fg, .45f); d->px = k.size; if (k.music) d->tune = s.seed | 1;
    if (!k.cur.empty()) d->mouse = siteCurNamed(k.cur);
    ZoneDraw w(z, s, d); d->fam = w.p.f = w.family(k.font); if (w.p.px == 16 && (d->fam == TF_ARIAL || d->fam == TF_COURIER)) d->px = w.p.px = 14; else if (w.p.px == 16 && d->fam == TF_VERDANA) d->px = w.p.px = 13;
    if (!k.tile.empty()) {
        Rng h(s.seed + 9); Roll o; o.kind = KD_TILE; o.trend = s.trend; o.size = h.i(3); o.pal = s.pal;
        if (k.tile != "yes") { for (int i = 0; i < B_COUNT; i++) if (k.tile == B_NAMES[i]) o.bg = i; if (o.bg < 0) zoneBad(z, "no background " + k.tile); } d->tile = rollPic(h, o);
    }
    Pg& p = w.p; const bool box = k.box != 0xFFFFFFFF || k.width; if (box) { p.center().beg(k.width ? k.width : -96, 14, k.edge, k.link).cell(0, k.box != 0xFFFFFFFF ? (int)k.box : -1); d->margin = 14; }
    const ZonePage* menu = z.page("_menu"); if (menu) { if (!box) d->margin = 0; p.left().beg(-100, 10).cell(k.side, (int)w.tone(.1f)); w.lines(menu->lines); p.cell(0); }
    w.lines(q->lines);
    if (!q->file.empty() && !menu && !w.linked) p.center().gap(10).t("{" + z.url + "|" + pick("<< back|back to the front|home|return", w.g) + "}").br();
    if (menu) p.end(); if (box) p.end(); return d;
}
// the streets of zone.h, at www.ggeocities.com
static void hoodList(Pg& p, int each = 3) {
    p.beg(-96, 6); for (int i = 0; i < NHOOD; i++) { if (i && i % each == 0) p.row(); const str u = str("www.ggeocities.com/") + HOODS[i].key; p.cell(0).pic(iconPic(HOODS[i].icon, 32), u); p.t(" <b>{" + u + "|" + HOODS[i].name + "}</b><br><small>" + HOODS[i].line + "</small>"); } for (int i = NHOOD; i % each; i++) p.cell(0).t(" "); p.end();
}
static const Hood* hoodAt(const str& key) { for (auto& h : HOODS) if (key == h.key) return &h; return nullptr; }
static void hoodPage(Pg& p, const Hood& h) {
    p.center().pic(iconPic(h.icon, 60)).br(); p.h(h.name, 30); p.t(str("<i>") + h.line + "</i>"); p.p(); p.beg(-94, 6); int n = 0;
    for (auto& z : zoneSites()) if (z.hood == h.key) { if (n++) p.row(); p.cell(100, -1, 1).pic(linkPic(KD_BUTTON, z.url), z.url); p.cell(0).t("<b>{" + z.url + "|" + z.title + "}</b><br><small>" + z.owner + ", " + z.url + "</small>"); }
    p.end().p(); p.center().t("{www.ggeocities.com|All streets}").br();
}
