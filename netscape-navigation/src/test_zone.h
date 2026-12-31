// test_zone.h - the sites of web\zone*.txt, the bare folders, the pointers of the pages and the demos. Words in obj\autotest:
//   zone                 all of it, and a picture of every front page (test_results\zone_*.png)
//   zone diary           only the pictures of the sites with "diary" in their address
#pragma once

static void zoneTest() {
    std::vector<str> bad; g_zoneBad = &bad; const auto& all = zoneSites(); std::map<str, int> hood, files, heard; int pages = 0, words = 0, dead = 0;
    check(all.size() >= 100, "only " + num((int)all.size()) + " sites in web\\zone*.txt"); check(textNames().size() >= 60, "only " + num((int)textNames().size()) + " texts in dir texts");
    for (auto& z : all) {
        hood[z.hood]++; check(hoodAt(z.hood) != nullptr, z.url + " is in no street: " + z.hood); check(!webAt(z.url) && !specialAt(z.url) && zoneAt(z.url) == &z, "twice: " + z.url); check(!z.owner.empty() && !z.title.empty() && z.b1.size() < 17 && z.b2.size() < 19, z.url + ": owner, title or button");
        bool ok = true; if (!z.look.cur.empty()) siteCurNamed(z.look.cur, &ok); check(ok, z.url + ": no pointer " + z.look.cur); check(motifId(z.look.motif) >= 0, z.url + ": no motif " + z.look.motif); check(!strcmp(TR[trendId(z.look.trend.c_str())].name.c_str(), z.look.trend.c_str()), z.url + ": no style " + z.look.trend);
        check(fabsf(lumu(z.look.box != 0xFFFFFFFF ? z.look.box : z.look.bg) - lumu(z.look.fg)) > .3f, z.url + ": nobody can read that");
        const Site s = siteOf(z.url); check(s.zone == &z && s.root == z.url, z.url + ": the address does not lead there");
        for (auto& q : z.pages) {
            if (q.file == "_menu") continue; const str u = z.url + (q.file.empty() ? "" : "/" + q.file); DocP d = makeDoc(u); pages++; check(!d->error, "no page " + u); str t; std::vector<str> L; allText(d->b, t, L); words += wordsIn(t);
            for (auto& l : q.lines) if (l.size() > 60 && !strchr("|=!+", l[0])) check(!heard[l]++, "twice: " + l);
            for (auto& l : L) if (l.compare(0, z.url.size() + 1, z.url + "/") == 0 && !has(l, ".exe")) { const str f = l.substr(z.url.size() + 1); if (!z.page(f)) { if (isFile(f) && fileText(f) == fileText(f + "?")) {} files[f]++; if (makeDoc(l)->error) { dead++; check(false, "dead link " + l + " on " + u); } } }
        }
    }
    g_zoneBad = nullptr; for (auto& b : bad) check(false, b); str o; for (auto& h : HOODS) { o += str(" ") + h.key + ":" + num(hood[h.key]); check(hood[h.key] >= 4, str("a lonely street: ") + h.name); }
    LOGT("%d sites by hand with %d pages and %d words, %d files made up, %d dead.%s", (int)all.size(), pages, words, (int)files.size(), dead, o.c_str());
    // folders lead to folders and files, and all of them open
    int opened = 0; std::vector<str> q; std::map<str, int> ends; for (int i = 0; i < 40; i++) q.push_back(lowUrl(i, 2) + "/" + FOLDERS[i % cnt(FOLDERS)]);
    for (size_t i = 0; i < q.size() && opened < 700; i++) { DocP d = makeDoc(q[i]); opened++; check(!d->error && !d->b.empty(), "nothing at " + q[i]); ends[endOf(lastOf(q[i]))]++; str t; std::vector<str> L; allText(d->b, t, L); for (auto& l : L) if (!has(l, ".exe") && !has(l, "act:") && std::count(l.begin(), l.end(), '/') > std::count(q[i].begin(), q[i].end(), '/')) q.push_back(l); forget(); }
    o.clear(); for (auto& e : ends) o += " " + (e.first.empty() ? str("folders") : e.first) + ":" + num(e.second); LOGT("%d folders and files opened:%s", opened, o.c_str());
}
static void zoneShots(const str& only) {
    int n = 0; for (auto& z : zoneSites()) { if (!only.empty() && !has(z.url, only.c_str())) continue; str f = z.url; for (char& c : f) if (!isalnum((u8)c)) c = '_'; for (auto& q : z.pages) if (q.file != "_menu" && (q.file.empty() || !only.empty())) { str g = q.file; for (char& c : g) if (!isalnum((u8)c)) c = '_'; pageShot(("z_" + f + (g.empty() ? "" : "__" + g)).c_str(), z.url + (q.file.empty() ? "" : "/" + q.file), 1700); n++; } }
    if (!only.empty()) return;
    pageShot("folder1", lowUrl(4, 2) + "/stuff"); pageShot("folder2", lowUrl(9, 1) + "/dads_stuff"); pageShot("folder_txt", lowUrl(4, 2) + "/stuff/passwords.txt"); pageShot("folder_jpg", lowUrl(4, 2) + "/stuff/dog01.jpg"); pageShot("folder_zip", lowUrl(4, 2) + "/stuff/taxes.zip"); pageShot("streets", "www.ggeocities.com", 1200); pageShot("street", str("www.ggeocities.com/") + HOODS[0].key, 1600);
    // the pointers: every thing and every arrow, the way they look on a page and over a link
    std::vector<str> C; for (auto t : SITE_THINGS) C.push_back(str(t) + " " + SITE_COLS[(int)C.size() % NSITECOL].name); for (auto a : SITE_ARROWS) for (int k = 0; k < 2; k++) C.push_back(str(a) + " " + SITE_COLS[(int)(C.size() * 7) % NSITECOL].name + " " + SITE_FILLS[C.size() % cnt(SITE_FILLS)]); for (const char* m : { "frog", "skull", "heart", "ufo", "cat", "candle" }) C.push_back(str("arrow white with ") + m);
    const int z = 3, cw = 34 * z, per = 13, rows = (int)(C.size() + per - 1) / per * 2, W = cw * per, H = cw * rows; std::vector<u32> b((size_t)W * H); Surf s = { b.data(), W, H, { 0, 0, W, H } }, *o = SF; SF = &s; fillB(0, 0, W, H, 0x6A8AA0);
    for (int i = 0; i < (int)C.size(); i++) { bool ok; const int id = siteCurNamed(C[i], &ok); check(ok, "pointer " + C[i]); for (int k = 0; k < 2; k++) { const CurImg m = curImg(CU_SITE + (id - 1) * 2 + k, 0, 3, false); bool tip = false; for (int q = 0; q < 16; q++) tip |= m.p[q / 4 * CUS + q % 4] != 0; check(tip,"the tip of " + C[i] + " is at the corner"); drawCur(m, i % per * cw + z, (i / per * 2 + k) * cw + z, z); check(osCursor(CU_SITE + (id - 1) * 2 + k, 0, 3, false, 1.5f) != LoadCursor(0, IDC_ARROW), "Windows takes the pointer " + C[i]); } }
    SF = o; writePng(L"test_results\\sitecursors.png", b.data(), W, H); LOGT("%d pictures of sites, %d pointers", n, (int)C.size());
}
static void demoTest() {
    for (int k = 0; k < SV_KINDS; k++) { str q = lower(KD_NAMES[KD_SAVER + k]); for (char& c : q) if (!isalnum((u8)c)) c = '_'; check(demoKind("demo_" + q + "7.exe") == k, "demo of " + q); }
    g_online = true; startGame(gameOf("demo_tunnel.exe")); frames(3); DemoWin* d = findW<DemoWin>(); check(d != nullptr, "a demo opens a window"); if (!d) return;
    for (int i = 0; i < 400 && !(d->pic.j && d->pic.j->ready); i++) { Sleep(10); frames(1, .001f); } Sleep(300); frames(3); shot("demo"); frames(700, .1f); check(d->over, "a demo stops after a minute"); shot("demo_over"); d->dead = true; frames(2);
    // a page with a pointer of its own hands it over
    str u; for (auto& z : zoneSites()) if (!z.look.cur.empty()) { u = z.url; break; } if (u.empty()) return; browse(u); frames(3); Nav* n = findW<Nav>(); IN_.mx = n->x + 200; IN_.my = n->y + 300; frames(1); desktop(T_ += 30); check(true, u);
    IN_.mx = n->x + n->w / 2; IN_.my = n->y + n->h - 60; const int mx = IN_.mx, my = IN_.my; desktop(T_ += 30); check(g_cursor >= CU_SITE || g_cursor == CU_BUSY, "the page of " + u + " has its own pointer, not " + num(g_cursor)); curShow(mx, my, false); writePng(L"test_results\\sitecursor_live.png", g_scr.data(), SW, SH); n->dead = true; frames(2);
}
