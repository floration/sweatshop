// shells.h - how a homemade site is put together: where the title is, where the menu is, and what is around the text. Part of site.h.
//
// openPage() draws everything above and beside the text and leaves the writer inside of it, closePage() ends it.
// A shell with a menu of its own sets p.navDone; for the others the page calls nav() where it wants the links.
#pragma once

struct Frame1 { Site s; DocP d; Pg p; Rng g; Frame1(const Site& q, const str& url, const str& title) : s(q), d(blank(q, url, title)), p(d), g(hashStr(url) ^ 0x51) { p.paper = (int)q.panel; } };

static bool narrow(const Site& s) { return s.lay == LAY_FRAMES || s.lay == LAY_RIGHT || s.lay == LAY_PORTAL || s.lay == LAY_LETTER; }
static bool pictureless(const Site& s) { return s.lay == LAY_TERM || s.lay == LAY_PAPER || s.lay == LAY_LETTER; }   // no word art and no dividers
static PicP dividerOf(const Site& s) {
    if (pictureless(s)) return nullptr;
    static const int SLIM[] = { 3, 5, 3 }; Rng h(s.seed + 21); return art(h, KD_DIVIDER, s, "", "", narrow(s) ? SLIM[h.i(3)] : h.i(5));
}
static bool isHere(const Site& s, const SubPage& q) { return s.path == q.file || (s.path == "photo.html" && q.standard == ST_GALLERY); }
static str homeOf(const Site& s) { return s.lay == LAY_SPLASH ? s.root + "/main.html" : s.root; }

// ------------------------------------------------------------------ menus
static void nav(Pg& p, const Site& s, Rng& g, bool side) {
    if (p.navDone) return;
    const auto& v = subsOf(s); auto url = [&](const SubPage& q) { return s.root + "/" + q.file; };
    if (side) { for (auto& q : v) { if (q.label.size() < 17) p.pic(art(g, KD_BUTTON, s, q.label, "", 2), url(q)); else p.t("<b>{" + url(q) + "|" + q.label + "}</b>"); p.br(); } return; }
    static const char* const OPEN[] = { "[ ", "", "~ ", "", ":: " }, *BETWEEN[] = { " | ", "   ", " ~ ", " - ", " :: " }, *CLOSE[] = { " ]", "", " ~", "", " ::" };
    const int look = (int)(s.seed / 5 % 6); p.center();
    if (look < 3 && decorated(s)) {                        // -=[ me ]=-  -=[ my cat ]=-
        const Deco d = decoOf(s.seed); const bool pairs = d.left.find_first_of("[(") != str::npos;   // or one between two:  ~*~ me ~*~ my cat ~*~
        for (size_t i = 0; i < v.size(); i++) { if (pairs || !i) p.raw(d.left + " "); p.a(url(v[i]), v[i].label); p.raw(" " + (pairs || i + 1 == v.size() ? d.right : d.left) + (pairs ? "   " : " ")); }
        p.br(); return;
    }
    if (look == 5) { for (auto& q : v) { p.pic(iconPic(q.icon.c_str(), 24), url(q)); p.raw(" "); p.a(url(q), q.label); p.raw("   "); } p.br(); return; }
    p.raw(OPEN[look]); for (size_t i = 0; i < v.size(); i++) { p.a(url(v[i]), v[i].label); p.raw(i + 1 < v.size() ? BETWEEN[look] : CLOSE[look]); } p.br();
}
static void sideMenu(Frame1& f) {                          // the column of FRAMES and RIGHT
    Pg& p = f.p; const Site& s = f.s; p.left();
    p.pic(iconPic(MOTIFS[s.motif].name, 48), homeOf(s)).br(); p.t("<b>{" + homeOf(s) + "|Home}</b>").br(); p.gap(6);
    for (auto& q : subsOf(s)) { p.t(isHere(s, q) ? "<b>> " + q.label + "</b>" : "{" + s.root + "/" + q.file + "|" + q.label + "}"); p.br(); p.gap(5); }
    p.gap(8); p.t("<small>" + lineOn(s, "closing", 1) + "</small>").br();
}
static void iconRow(Frame1& f, int px, int each) {
    Pg& p = f.p; const auto& v = subsOf(f.s); p.center().beg(-98, 4);
    for (size_t i = 0; i < v.size(); i++) { if (i && i % each == 0) p.row(); const str u = f.s.root + "/" + v[i].file; p.cell(0, -1, 1).pic(iconPic(v[i].icon.c_str(), px), u).br(); p.t("<small>" + str(isHere(f.s, v[i]) ? "<b>" + v[i].label + "</b>" : "{" + u + "|" + v[i].label + "}") + "</small>"); }
    for (size_t i = v.size(); i % each; i++) p.cell(0).t(" "); p.end();
}
static void quilt(Frame1& f) {                             // GRID: every page is a patch in a color of the palette
    Pg& p = f.p; const Site& s = f.s; const auto& v = subsOf(s); const C4* c = PALS[s.pal].c; p.center().beg(-94, 12, 3, s.acc);
    for (size_t i = 0; i < v.size(); i++) {
        if (i && i % 3 == 0) p.row(); const u32 bg = mixu(s.panel, toU(c[(i * 2 + 1) % 5]), .3f); const str u = s.root + "/" + v[i].file;
        p.cell(0, (int)bg, 1).pic(iconPic(v[i].icon.c_str(), i % 4 == 1 ? 60 : 40), u).br(); p.t("<b>{" + u + "|" + v[i].label + "}</b>");
    }
    for (size_t i = v.size(); i % 3; i++) p.cell(0, (int)mixu(s.panel, toU(c[i % 5]), .3f), 1).t(" "); p.end();
}

// ------------------------------------------------------------------ titles
static void titleArt(Frame1& f) {
    Rng h(f.s.seed + 9); h.i(4); f.p.center(); const str t = f.s.title, up = f.s.path.empty() ? "" : homeOf(f.s);
    if (t.size() > 16 || f.s.web) { f.p.pic(linkPic(KD_BANNER, f.s.root), up).br(); return; }   // the banner you clicked to get here
    Roll o; o.kind = h.ch(.2f) ? KD_WORD3D : KD_WORD; o.trend = f.s.trend; o.pal = f.s.pal; o.text = t; o.size = o.kind == KD_WORD3D ? 6 : 7 - h.i(4); if (o.size == 5) o.size = 4;
    Roll m; m.kind = KD_ICON; m.size = 1; m.trend = f.s.trend; m.pal = f.s.pal; m.motif = f.s.motif; m.own = m.plain = true; const PicP side = h.ch(.7f) ? rollPic(h, m) : nullptr;
    if (side) f.p.pic(side).raw(" "); f.p.pic(rollPic(h, o), up); if (side) f.p.raw(" "), f.p.pic(side); f.p.br();
}
static void masthead(Frame1& f) {                          // PAPER
    Pg& p = f.p; const Site& s = f.s; const Row r = rowOn(s, "masthead", 0); const int no = 1 + (int)(s.seed / 17 % 400);
    p.center().hr(); p.h(s.path.empty() ? upper(s.title) : "{" + s.root + "|" + upper(s.title) + "}", s.title.size() > 22 ? 28 : 36);
    p.beg(-100, 3).cell(0).t("<small>" + r.part[0] + "</small>"); p.cell(0, -1, 1).t("<small><b>No. " + num(no) + "</b></small>"); p.cell(0, -1, 2).t("<small>" + r.part[1] + "</small>"); p.end().hr();
    p.center().t("<small>INSIDE: "); const auto& v = subsOf(s);
    for (size_t i = 0; i < v.size(); i++) { p.a(s.root + "/" + v[i].file, v[i].label); p.raw(", page " + num(2 + (int)i * 3) + (i + 1 < v.size() ? "; " : "")); }
    p.t("</small>").hr();
}
static void terminal(Frame1& f) {                          // TERM
    Pg& p = f.p; const Site& s = f.s; const str t = upper(s.title), line(std::min<size_t>(t.size() + 6, 60), '=');
    p.left().code("+" + line + "+").br(); p.code("|   " + t + "   |").br(); p.code("+" + line + "+").br(); p.gap(6);
    p.code("C:\\WEB> dir").br(); if (!s.path.empty()) { p.code("  "); p.a(s.root, "[..] back to the start"); p.br(); }
    int n = 1; for (auto& q : subsOf(s)) { p.code("  " + str(isHere(s, q) ? "*" : " ") + num(n++) + ") "); p.a(s.root + "/" + q.file, q.label); p.br(); }
    p.code("C:\\WEB> type " + upper(s.path.empty() ? "index.txt" : s.path)).br(); p.gap(8);
}

// ------------------------------------------------------------------ the page
static void openPage(Frame1& f, bool art_ = true) {        // wallpaper, the column everything stands in, the title, the menu
    Site& s = f.s; Pg& p = f.p; Rng h(s.seed + 9); const int L = s.lay; const u32 dark = mixu(s.panel, s.fg, .13f);
    if (L != LAY_BARE && L != LAY_FRAMES && L != LAY_RIGHT && !pictureless(s)) { Roll o; o.kind = KD_TILE; o.trend = s.trend; o.size = h.i(4); f.d->tile = rollPic(h, o); f.d->margin = 14; }
    if (hasMusic(s)) f.d->tune = s.seed | 1;
    p.navDone = L >= LAY_FRAMES && L != LAY_SPLASH; p.center();
    switch (L) {
    case LAY_FRAMES: case LAY_RIGHT:
        f.d->margin = 0; p.beg(-100, 8).cell(0, (int)dark, 1); if (art_) titleArt(f); p.end();
        p.beg(-100, 10); if (L == LAY_FRAMES) { p.cell(136, (int)dark); sideMenu(f); } p.cell(0, (int)s.panel); return;
    case LAY_TABS: {
        if (art_) titleArt(f); const auto& v = subsOf(s); p.beg(-98, 5, 1, s.acc); const int each = v.size() > 5 ? 4 : 6;
        p.cell(0, (int)(s.path.empty() ? s.panel : dark), 1).t(s.path.empty() ? str("<b>Home</b>") : "{" + s.root + "|Home}");
        for (size_t i = 0; i < v.size(); i++) { if ((i + 1) % each == 0) p.row(); const bool here = isHere(s, v[i]); p.cell(0, (int)(here ? s.panel : dark), 1).t(here ? "<b>" + v[i].label + "</b>" : "{" + s.root + "/" + v[i].file + "|" + v[i].label + "}"); }
        for (size_t i = v.size() + 1; i % each; i++) p.cell(0, (int)dark).t(" "); p.end(); p.beg(-98, 14, 1, s.acc).cell(0, (int)s.panel); break;
    }
    case LAY_PORTAL: {
        if (art_) titleArt(f); auto bar = [&](const str& t) { p.left().beg(-100, 3).cell(0, (int)s.fg).t("<b><c=" + hex6(s.panel) + ">" + t + "</c></b>"); p.end(); };
        p.beg(-100, 6).cell(140); p.beg(-100, 6, 1, s.acc).cell(0, (int)dark); bar("Menu"); p.t("- {" + s.root + "|Front}").br(); for (auto& q : subsOf(s)) { p.t(isHere(s, q) ? "- <b>" + q.label + "</b>" : "- {" + s.root + "/" + q.file + "|" + q.label + "}"); p.br(); } p.end().gap(8);
        p.beg(-100, 6, 1, s.acc).cell(0, (int)dark); bar("Today"); p.t("<small>" + rowOn(s, "quotes", 11).part[0] + "</small>"); p.end().gap(8);
        Rng q(s.seed + 12); str u = randUrl(q); p.beg(-100, 6, 1, s.acc).cell(0, (int)dark); bar("Neighbor"); p.center().pic(linkPic(KD_BUTTON, u), u); p.end();
        p.cell(0); p.beg(-100, 12, 1, s.acc).cell(0, (int)s.panel); break;
    }
    case LAY_PAPER: f.d->margin = 16; masthead(f); p.beg(-100, 2).cell(0); return;
    case LAY_TERM: f.d->margin = 14; terminal(f); return;
    case LAY_LETTER:
        f.d->margin = 18; f.d->bg = mixu(s.panel, s.fg, .3f); p.beg(470, 24, 1, s.acc).cell(0, (int)s.panel); p.right().t("<small>" + placeOf(s) + ", " + pick("in the evening|Sunday|late|before breakfast|1997", h) + "</small>").br(2);
        p.left().t(s.path.empty() ? "" : "<small>{" + s.root + "|" + s.title + "}</small><br><br>"); if (s.path.empty()) p.h(s.title, 22); p.t(lineOn(s, "dear")).br(2); return;
    case LAY_GRID: if (art_) titleArt(f); if (s.path.empty()) quilt(f); else iconRow(f, 24, 9); p.gap(8); p.beg(-94, 14, 3, s.acc).cell(0, (int)s.panel); break;
    case LAY_ICONS: if (art_) titleArt(f); p.beg(-98, 8).cell(0, (int)s.panel); iconRow(f, s.path.empty() ? 60 : 32, 5); p.gap(6); return;
    case LAY_BARE: if (art_) titleArt(f); return;
    default: p.beg(L == LAY_WIDE ? -96 : 680, 14, L == LAY_BOX ? 2 : 0, s.acc).cell(0, (int)s.panel); if (art_) titleArt(f); return;
    }
    p.center();
}
static void closePage(Frame1& f) {
    Pg& p = f.p; const Site& s = f.s;
    switch (s.lay) {
    case LAY_BARE: return;
    case LAY_RIGHT: p.cell(136, (int)mixu(s.panel, s.fg, .13f)); sideMenu(f); p.end(); return;
    case LAY_PORTAL: p.end(); p.end(); return;
    case LAY_TERM: p.left().gap(8).code("C:\\WEB> "); p.t("<blink>_</blink>"); return;
    case LAY_LETTER: {
        p.left().p().t(lineOn(s, "yours")).br(2); p.h("<i>" + s.owner + "</i>", 24); p.t("P.S. There is more: "); const auto& v = subsOf(s);
        for (size_t i = 0; i < v.size(); i++) p.t("{" + s.root + "/" + v[i].file + "|" + v[i].label + "}" + (i + 1 < v.size() ? ", " : ".")); p.end(); return;
    }
    default: p.end();
    }
}
