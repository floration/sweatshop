// gallery.h - ten ways to show an album (album.h), and the page of one big picture. Part of site.h.
#pragma once

enum { GA_TABLE, GA_STORY, GA_ZIGZAG, GA_POLAROID, GA_SLIDES, GA_ALBUMS, GA_FILES, GA_CONTACT, GA_RANKING, GA_WALL, GA_N };
static int galleryLook(const Site& s) { Rng g(s.seed + 801); return g.i(GA_N); }
static str photoUrl(const Site& s, int i) { return s.root + "/photo.html?n=" + num(i + 1); }
static str fileName(const Site& s, const Shot& q, int i) {   // what the camera calls it, or the owner
    char b[40]; const int c = cameraOf(s).cam, n = (int)(s.seed / 19 % 700) + i * 3 + 1;
    if (q.gif) return swapAll(q.thing, " ", "_") + (i % 2 ? "2.gif" : ".gif");
    snprintf(b, sizeof b, c == 0 ? "DSC%05d.JPG" : c == 1 ? "MVC-%03dF.JPG" : c == 7 ? "scan%d.jpg" : c == 10 ? "video%02d.bmp" : "PIC%04d.JPG", n); return b;
}
static int columns(const Site& s, int most) { return s.lay == LAY_LETTER ? std::min(most, 2) : narrow(s) ? std::max(2, most - 1) : most; }

static void shotCell(Frame1& f, const std::vector<Shot>& v, int i, int size, bool small_ = true) {
    f.p.center().pic(shotPicOf(v[i], size), photoUrl(f.s, i)).br(); f.p.t(small_ ? "<small>" + v[i].cap + "</small>" : v[i].cap);
}
static void photoTable(Frame1& f, const std::vector<Shot>& v, int a, int b, int cols, int size, int pad = 8, int bw = 0, int bg = -1) {
    Pg& p = f.p; p.center().beg(-98, pad, bw, f.s.acc);
    for (int i = a; i < b; i++) { if (i > a && (i - a) % cols == 0) p.row(); p.cell(0, bg, 1); shotCell(f, v, i, size); }
    for (int i = b - a; i % cols; i++) p.cell(0, bg).t(" "); p.end();
}

static void gallery(Frame1& f, const str& url) {
    Pg& p = f.p; const Site& s = f.s; const auto& v = albumOf(s); const int n = (int)v.size(), look = galleryLook(s); Rng h(s.seed + 802);
    p.t("<i>" + lineOn(s, "gallery hello") + "</i>").br(); p.p();
    switch (look) {
    case GA_TABLE: photoTable(f, v, 0, n, columns(s, 3), columns(s, 3) == 3 ? 0 : 1); break;
    case GA_STORY:                                         // one under the other, with room to talk
        for (int i = 0; i < n; i++) { p.center().pic(shotPicOf(v[i], narrow(s) ? 2 : 3), photoUrl(s, i)).br(); p.t(v[i].cap).br(); p.gap(18); } break;
    case GA_ZIGZAG:
        for (int i = 0; i < n; i++) {
            const PicP q = shotPicOf(v[i], narrow(s) ? 1 : 2); auto words = [&] { p.cell(0).gap(12); p.t(v[i].cap); }; p.left().beg(-100, 8);
            if (i % 2) words(); p.cell(q->w + 16).pic(q, photoUrl(s, i)); if (i % 2 == 0) words(); p.end();
        } break;
    case GA_POLAROID: {                                    // white frames on the table, not all in a row
        const int cols = columns(s, 3); p.center().beg(-100, 5);
        for (int i = 0; i < n; i++) {
            if (i && i % cols == 0) p.row(); p.cell(0, -1, 1); if ((i + i / cols) % 2) p.gap(12 + h.i(10));
            const PicP q = shotPicOf(v[i], 1); p.beg(std::max(q->w + 18, 140), 9, 1, 0xB8B8B0).cell(0, 0xFBFAF4, 1); p.pic(q, photoUrl(s, i)).br(); const int was = p.f; const u32 ink = p.col; p.f = TF_COMIC; p.col = 0x303048; p.t("<small>" + v[i].cap + "</small>"); p.f = was; p.end(); p.col = ink;
        } p.end(); break;
    }
    case GA_SLIDES: {                                      // one a page, please press the button
        const int pg = pageNo(url, n), i = pg - 1; p.center().beg(narrow(s) ? 360 : 440, 14, 0).cell(0, 0x181818, 1); p.pic(shotPicOf(v[i], narrow(s) ? 3 : 4)).br(); p.end();
        p.gap(6).t(v[i].cap).br(); p.gap(6); if (pg > 1) p.btn("<< Back", pageUrl(s.root + "/" + s.path, pg - 1)); p.raw("  "); if (pg < n) p.btn("Next slide >>", pageUrl(s.root + "/" + s.path, pg + 1)); else p.t("<b>That was the last one. You may turn on the light.</b>");
        p.br(); p.t("<small>Slide " + num(pg) + " of " + num(n) + "</small>").br(); break;
    }
    case GA_ALBUMS: {                                      // three boxes with names on them
        static const char* const NAMES = "The good ones|Summer|Not summer|People I know|Before the haircut|At home|With the old camera|Do not show Mom|Miscellaneous|The rest|Three days in June|Somebody else's film";
        const int at = atoi(queryOf(url, "album").c_str()), each = (n + 2) / 3; const auto w = split(NAMES, '|');
        if (at >= 1 && at <= 3 && (at - 1) * each < n) { p.h(w[siteOrder(s.seed + 803, (int)w.size(), at - 1)], 20); photoTable(f, v, (at - 1) * each, std::min(n, at * each), 2, 1); p.p().center().t("{" + s.root + "/" + s.path + "|All albums}").br(); break; }
        p.center().beg(-94, 12, 1, s.acc); for (int k = 0; k < 3; k++) { const int a = k * each; if (a >= n) break; int cover = a; while (cover < std::min(n, a + each) - 1 && v[cover].gif) cover++; const str u = s.root + "/" + s.path + "?album=" + num(k + 1); if (k) p.row(); p.cell(200, -1, 1).pic(shotPicOf(v[cover], 1), u); p.cell(0).h("{" + u + "|" + w[siteOrder(s.seed + 803, (int)w.size(), k)] + "}", 22); p.t(num(std::min(n, a + each) - a) + " pictures. This one: <i>" + v[cover].cap + "</i>"); } p.end(); break;
    }
    case GA_FILES: {                                       // like the camera left them
        const u32 dark = mixu(s.panel, s.fg, .12f); p.center().beg(-100, 5, 1, s.acc); for (const char* t : { "", "Name", "Size", "Remarks" }) p.cell(!*t ? 142 : *t == 'S' ? 56 : *t == 'N' ? 118 : 0, (int)dark).t(str("<b>") + (*t ? t : "Look") + "</b>");
        for (int i = 0; i < n; i++) { Rng k(s.seed + i); p.row().cell(142, -1, 1).pic(shotPicOf(v[i], 0), photoUrl(s, i)); p.cell(118).t("<small>{" + photoUrl(s, i) + "|" + fileName(s, v[i], i) + "}</small>"); p.cell(56).t("<small>" + num(v[i].gif ? 4 + k.i(30) : 31 + k.i(60)) + " KB</small>"); p.cell(0).t("<small>" + v[i].cap + "</small>"); }
        p.end(); break;
    }
    case GA_CONTACT: {                                     // a sheet of small ones, and what they are is written below
        const int cols = columns(s, 4); p.center().beg(cols * 144, 6).cell(0, 0x101010); p.beg(-100, 4);
        for (int i = 0; i < n; i++) { if (i && i % cols == 0) p.row(); p.cell(0, -1, 1).pic(shotPicOf(v[i], 0), photoUrl(s, i)).br(); p.t("<small><c=" + str((s.seed >> i) & 3 ? "E0C060" : "FF5040") + ">" + num(i + 1) + ((s.seed >> i) & 3 ? "" : " X") + "</c></small>"); }
        for (int i = n; i % cols; i++) p.cell(0).t(" "); p.end(); p.end().p(); p.left(); for (int i = 0; i < n; i++) p.t("<b>" + num(i + 1) + "</b> " + v[i].cap).br(); break;
    }
    case GA_RANKING: {
        const int k = std::min(n, 8); p.h("My " + num(k) + " best pictures, the worst one first", 20);
        for (int i = k - 1; i >= 0; i--) { p.center().h("Number " + num(i + 1), 18 + (k - i) * 2); p.pic(shotPicOf(v[i], i ? 1 + (i < 3) : narrow(s) ? 3 : 4), photoUrl(s, i)).br(); p.t(v[i].cap).br(); p.gap(14); }
        if (n > k) { p.h("Those that did not make it", 18); photoTable(f, v, k, n, columns(s, 4), 0, 4); } break;
    }
    default: {                                             // GA_WALL: in frames, as if there were a hallway
        static const u32 WOOD[] = { 0x5A3A20, 0xB08838, 0x202020, 0x7A2A20, 0xD8D0C0 }; const int cols = columns(s, 3); p.center().beg(-100, 7);
        for (int i = 0; i < n; i++) { if (i && i % cols == 0) p.row(); p.cell(0, -1, 1); const PicP q = shotPicOf(v[i], i % 5 == 0 && !v[i].tall ? 1 : 0); p.beg(q->w + 22 + (i % 5 ? 0 : 6), 5, i % 3 + 4, WOOD[h.i(5)]).cell(0, 0xF4F0E4, 1).pic(q, photoUrl(s, i)); p.end().gap(4); p.t("<small>" + v[i].cap + "</small>").br(); p.gap(8); }
        p.end();
    }
    }
    p.center();
}
// photo.html?n=3
static void bigPhoto(Frame1& f, const str& url) {
    Pg& p = f.p; const Site& s = f.s; const auto& v = albumOf(s); const int n = (int)v.size(), i = clampv(atoi(queryOf(url, "n").c_str()), 1, n) - 1;
    p.center().pic(shotPicOf(v[i], narrow(s) ? 3 : 4)).br(); p.gap(8).t(v[i].cap).br();
    p.gap(6).t("<small>" + fileName(s, v[i], i) + (v[i].gif ? "" : str(", taken with: ") + dg::CAMS[cameraOf(s).cam].name) + "</small>").br(); p.gap(6);
    str go; if (i > 0) go = "{" + photoUrl(s, i - 1) + "|<< the one before}   "; go += "{" + subUrl(s, ST_GALLERY) + "|all of them}"; if (i + 1 < n) go += "   {" + photoUrl(s, i + 1) + "|the next one >>}"; p.t(go).br();
}
