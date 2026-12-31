// homes.h - the front page of a homemade site and the pages behind it. Part of site.h.
//
// openPage() and closePage() of shells.h draw what is around the text; everything here only writes the text. What a site has at all is
// decided in subs.h, its words are in web\life.txt, web\people.txt and words.h. Whatever a guest may mention comes from onSite() and rowOn().
#pragma once

static void line_(Frame1& f) { if (typedLines(f.s)) decoLine(f.p, f.s); else if (const PicP q = dividerOf(f.s)) f.p.center().pic(q).br(); else f.p.hr(); }
static str fig(int n) { return "<i>Fig. " + num(n) + ".</i> "; }

// ------------------------------------------------------------------ pieces of a front page
static void homeFacts(Frame1& f, int from, int n) {        // five ways to know something
    Pg& p = f.p; const Site& s = f.s; const int look = pictureless(s) ? 1 + (int)(s.seed / 23 % 2) : (int)(s.seed / 23 % 5);
    if (look == 0) return facts(p, s, f.g, from, n);
    if (look == 4) { const PicP q = art(f.g, KD_PICTURE, s); p.left().beg(-100, 6).cell(q->w + 14).pic(q).cell(0); for (int i = 0; i < n; i++) p.t(factOn(s, from + i)).br(), p.gap(8); p.end(); return; }
    static const char* const HEAD = "Did you know|What I know|The facts|Listen|Things nobody asks me|For beginners|Important"; Rng h(s.seed + 910);
    if (look == 3) { for (int i = 0; i < n; i++) { if (i % 2) p.right(); else p.left(); p.h(factOn(s, from + i), i ? 17 : 24); p.gap(8); } p.left(); return; }   // only the words, and they are large
    p.left().h(pick(HEAD, h), 20);
    for (int i = 0; i < n; i++) p.t((look == 1 ? str("- ") : "<b>" + num(i + 1) + ".</b> ") + factOn(s, from + i)).br(), p.gap(7);
}
static void homeNews(Frame1& f) {
    Pg& p = f.p; const Site& s = f.s; Rng g(s.seed + 911); const auto all = split(UPDATES, '|');
    p.left().h(pick("What's new|News|Updates|What happened since the last time|Changes|Log|Lately", g), 20);
    std::vector<str> u; int month = 11 + g.i(2), day = 28 - g.i(9);
    for (int i = 0, n = 2 + g.i(4); i < n; i++) {
        u.push_back("<b>" + num(month) + "/" + num(day) + "/97</b> " + fillIn(all[siteOrder(s.seed + 912, (int)all.size(), i)], g, &s));
        if ((day -= 1 + g.i(12)) < 1) day += 28, month--;
    }
    if (pictureless(s)) for (auto& q : u) p.t(q).br(); else bullets(p, art(f.g, KD_BULLET, s, "", "", 1), u);
}
static void homePhoto(Frame1& f, int nth = 0) {            // one of the album, or one of their life if there is no album
    Pg& p = f.p; const Site& s = f.s; Rng g(s.seed + 913 + nth);
    if (hasSub(s, "gallery.html")) {
        const auto& v = albumOf(s); int n = 0;
        for (int i = 0; i < (int)v.size(); i++) if (!v[i].gif && n++ == nth) {
            p.center().pic(shotPicOf(v[i], narrow(s) ? 2 : 2 + g.i(2)), photoUrl(s, i)).br(); p.t("<small>" + v[i].cap + "</small>").br(); p.gap(8); return;
        }
    }
    const auto& life = personOf(s).cams; if (!life.empty()) photoLine(f, life[g.i((int)life.size())], 0, 2);
}
static void homeQuote(Frame1& f) { const Row r = rowOn(f.s, "quotes", 15); f.p.center().t("<i>" + r.part[0] + "</i>").br(); f.p.t("<small>" + r.part[1] + "</small>").br(); f.p.gap(8); }

// what stands under every front page, but nobody has all of it and everybody has another order
static void homeEnd(Frame1& f) {
    Pg& p = f.p; const Site& s = f.s; Rng& g = f.g; Rng h(s.seed + 920); const bool quiet = pictureless(s); enum { E_AWARDS, E_BUTTONS, E_MINE, E_COUNTER, E_N };
    p.center().p();
    for (int i = 0; i < E_N; i++) switch (siteOrder(s.seed + 921, E_N, i)) {
    case E_AWARDS:
        if (quiet || !h.ch(.35f)) break;
        for (int k = 0, n = 1 + h.i(3); k < n; k++) p.pic(art(g, KD_BADGE, s, rowsOf("badge words")[siteOrder(s.seed + 922, (int)rowsOf("badge words").size(), k)].t)).raw(" ");
        p.br(); p.t("<small>" + lineOn(s, "awards line") + "</small>").br(); p.gap(8); break;
    case E_BUTTONS: if (!g_flat && s.kind != SK_BUILD && (!quiet || h.ch(.4f))) buttons(p, s, g, 2 + h.i(7)), p.gap(6); break;
    case E_MINE: if (hasButton(s)) myButton(p, s), p.gap(6); break;
    case E_COUNTER:
        p.center().t(lineOn(s, "counter hello")).br();
        if (quiet) p.t("<b>" + num(1000 + (int)(s.seed / 29 % 88000)) + "</b>").br(); else p.pic(art(g, KD_COUNTER, s, "", "", 1)).br();
        p.gap(6); break;
    }
    ringStrip(p, s, g);
    if (showsFolder(s)) { const str d = folderOf(s); p.gap(4).t("<small>{" + s.root + "/" + d + "|/" + d + "/}</small>").br(); }   // forgotten there
    if (siteVoice(s).on() && h.ch(.6f)) { p.gap(6); if (typedLines(s)) decoLine(p, s, 60); byHand(p, "<b>" + sceneOn(s, "bye") + "</b>"); p.br(); if (typedLines(s)) decoLine(p, s, 60); }
    p.gap(4).t("<small>" + lineOn(s, "closing") + " (c) 1997 " + s.owner + ". Mail: {act:mail|" + lower(s.owner) + "@" + s.root.substr(0, s.root.find('/')) + "}</small>");
}

// ------------------------------------------------------------------ front pages
static void homeTop(Frame1& f, const str& hello_) { welcomeSign(f.p, f.s); f.p.center().t(hello_).br(); if (!f.p.navDone) { f.p.gap(4); nav(f.p, f.s, f.g, false); line_(f); } else f.p.gap(8); }

static void homeShop(Frame1& f) {
    Pg& p = f.p; const Site& s = f.s; Rng& g = f.g; homeTop(f, "<i>" + lineOn(s, "shop slogan") + "</i>");
    p.left().t("Welcome to <b>" + s.title + "</b>, the leading solution for all of your " + pickC(s.T().things, g) + " needs. " + factOn(s, 0)); p.p();
    auto price = [&](int i) { return "only $" + num(priceOf(s, i)) + ".95"; }; auto name = [&](int i) { return "<b>" + cap(onSite(s, ON_PRODUCT, PRODUCTS, i).t) + "</b>"; };
    switch (s.seed / 23 % 3) {
    case 0:                                                // a shelf
        p.center().beg(-96, 8, 1, s.acc);
        for (int i = 0; i < 6; i++) { if (i && i % 2 == 0) p.row(); p.cell(0, (int)s.panel, 1).pic(art(g, KD_ICON, s, "", "", 8, true)).br(); p.t(name(i) + "<br>" + price(i)).br(); p.btn("ORDER", "act:order"); }
        p.end(); break;
    case 1:                                                // a price list
        p.center().beg(-96, 6, 1, s.acc);
        for (int i = 0; i < 6; i++) { const int bg = (int)shade(s, i % 2 ? .04f : .12f); if (i) p.row(); p.cell(60, bg, 1).pic(art(g, KD_ICON, s, "", "", 1, true)); p.cell(0, bg).t(name(i)); p.cell(110, bg, 2).t("<b>$" + num(priceOf(s, i)) + ".95</b>"); p.cell(90, bg, 1).btn("ORDER", "act:order"); }
        p.end(); break;
    default:                                               // one big offer, and the rest in one breath
        p.center().h("OFFER OF THE WEEK", 26); p.pic(art(g, KD_ICON3D, s, "", "", 6, true)).br(); p.t("<big>" + name(0) + "</big><br>" + price(0)).br(); p.btn("ORDER NOW", "act:order"); p.br(); p.p().left().h("Also in the shop", 20);
        for (int i = 1; i < 6; i++) p.t("- " + name(i) + ", " + price(i) + " "), p.a("act:order", "order"), p.br(), p.gap(4);
    }
    if (!narrow(s)) { str u; const PicP ad = adPic(g, u); p.p().center().t("<small>Our sponsor. We owe them money.</small>").br().pic(ad, u).br(); }
    f.d->popups = g.i(2);
}
static void homeBuild(Frame1& f) {
    Pg& p = f.p; const Site& s = f.s; Rng& g = f.g; const int c = trendId("construction"); p.center().gap(8);
    for (int i = 0; i < 9; i++) {
        static const int KS[] = { KD_STICKER, KD_ICON3D, KD_ICON, KD_ICON, KD_WORD, KD_BADGE }; Roll o; o.kind = KS[g.i(6)]; o.trend = c;
        o.motif = motifId(pickC("digger,barricade,cone,siren,hammer,pointhand,warning", g).c_str()); o.text = pick("UNDER CONSTRUCTION|COMING SOON|DIG DIG DIG|HARD HAT AREA|ALMOST DONE", g); p.pic(rollPic(g, o)).raw(" "); if (i % 3 == 2) p.br();
    }
    p.p().h("This page is under construction!!!", 26);
    p.t("Expected opening: <b>" + onSite(s, ON_OPENING, OPENINGS, 0).t + "</b><br><br>I am building the best page about " + lower(s.T().name) + " ever. So far I have this.<br><br>"); p.pic(art(g, KD_LOADER, s)).br(2);
    p.t("Meanwhile you can look at {" + randUrl(g) + "|my cousin's page}." + (p.navDone ? "" : " These rooms are already open:")).br(); nav(p, s, g, false);
}
static void homeTop10(Frame1& f) {
    Pg& p = f.p; const Site& s = f.s; Rng& g = f.g; homeTop(f, "<b>" + s.owner + "'s TOP 10 " + upper(s.T().name) + "</b>"); const bool table = s.seed / 23 % 2; p.left(); if (table) p.beg(-98, 6);
    for (int i = 10; i > 0; i--) {
        const str what = cap(onSite(s, ON_TOP, TOP_THINGS, i).t), more = i % 2 ? factOn(s, i / 2) : "";
        if (table) { if (i < 10) p.row(); const int bg = (int)shade(s, i % 2 ? .04f : .1f); p.cell(64, bg, 1).h(num(i), 22 + (10 - i) * 2); p.cell(0, bg).t("<b>" + what + "</b>"); if (!more.empty()) p.t("<br><small>" + more + "</small>"); continue; }
        p.t("<b><big>" + num(i) + ".</big> " + what + "</b>").raw(" "); if (i % 3 == 1 && !pictureless(s)) p.pic(art(g, KD_ICON, s, "", "", 0)); p.br(); if (!more.empty()) p.t("<small>" + more + "</small>").br();
    }
    if (table) p.end();
}
static void homeTruth(Frame1& f) {
    Pg& p = f.p; const Site& s = f.s; Rng& g = f.g; p.center().gap(6).t("<blink><b>" + str(pick("READ THIS BEFORE THEY TAKE IT DOWN|THEY ALREADY KNOW THAT YOU ARE HERE|PRINT THIS. THEN EAT IT.|DO NOT READ THIS AT WORK|I HAVE SAID TOO MUCH, SO HERE IS THE REST", g)) + "</b></blink>").br(2);
    static const char* const DARK = "Ask yourself who paid for the {t}. I did, and I still do not know.|It is all in the phone book, if you only read every second line.|I called the number on the box. A man said \"hello\". Think about that.|The {n} on the photo has no shadow. Neither does the photo.|{f} knew. {f} moved to another street, and now {f} does not know.|There are 11 of them in {L} alone, and every one of them faces north.|They changed the shape in 1986 and told nobody. I have the old shape in a drawer.|The library had one book about this. HAD.|Why is there a hole in every {n}? And when there is none: WHERE DID THEY PUT IT?|I have written to the president. I got a pen.";
    const auto dark = split(DARK, '|'); p.left();
    for (int i = 0; i < 6; i++) {
        if (i & 1) p.t("<b><big>" + upper(factOn(s, i / 2)) + "</big></b>"); else p.t(fillRow(s, { dark[siteOrder(s.seed + 930, (int)dark.size(), i)], "" }, 930 + i).t); p.p();
        if (i == 1 && !pictureless(s)) { p.center().pic(art(g, KD_POSTER, s, shout(s, g))).raw(" "); if (!narrow(s)) p.pic(art(g, KD_POSTER, s, "THE TRUTH")); p.br(2); p.left(); }
    }
    nav(p, s, g, false);
}
static void homeMuseum(Frame1& f) {
    Pg& p = f.p; const Site& s = f.s; Rng& g = f.g; homeTop(f, "Admission: free. Please do not touch the " + pickC(s.T().things, g) + "."); auto what = [&](int i) { return cap(onSite(s, ON_FIG, MUSEUM_FIGS, i).t); };
    if (s.seed / 23 % 2) {                                 // one room after the other
        static const char* const ROOMS[] = { "Room 1: The early years", "Room 2: The better years", "Room 3: It smells in here", "Room 4: The exit (do not use)" };
        for (int i = 0; i < 8; i++) { if (i % 2 == 0) p.left().h(ROOMS[i / 2], 20); const PicP q = art(g, i % 3 ? KD_ICON3D : KD_PICTURE, s, "", "", -1, true); p.left().beg(-100, 6).cell(q->w + 14).pic(q); p.cell(0).t(fig(i + 1) + what(i)); p.end(); }
        return;
    }
    p.beg(-96, 10); for (int i = 0; i < 8; i++) { if (i && i % 2 == 0) p.row(); p.cell(0, -1, 1).pic(art(g, i % 2 ? KD_ICON3D : KD_PICTURE, s, "", "", -1, true)).br(); p.t("<small>" + fig(i + 1) + what(i) + "</small>"); } p.end();
}
static void homeClub(Frame1& f) {
    Pg& p = f.p; const Site& s = f.s; Rng& g = f.g; homeTop(f, "<i>" + lineOn(s, "club about") + "</i>"); const int first = (int)(s.seed / 23 % 3);
    for (int k = 0; k < 3; k++) switch ((first + k) % 3) {
    case 0: { const PicP b = art(g, KD_BADGE, s, s.title); p.left().beg(0, 6).cell(b->w + 16).pic(b); p.cell(0).t("Our next meeting is on <b>" + onSite(s, ON_DAY, CLUB_DAYS, 0).t + "</b> in " + onSite(s, ON_ROOM, CLUB_ROOMS, 0).t + ". " + fillIn(pick("Bring your own {n}.|Please do not bring the {n} again.|There will be soup.|Dogs are welcome, husbands on request.|We start on time. We end when the light goes out.", g), g, &s)); p.end(); break; }
    case 1: { p.left().h("Rules", 20); std::vector<str> r; for (int i = 0; i < CLUB_RULE_N; i++) r.push_back(cap(onSite(s, ON_RULE, CLUB_RULES, i).t)); bullets(p, art(g, KD_BULLET, s, "", "", 1), r); p.gap(8); break; }
    default: p.left().h("From the last minutes", 20); for (int i = 0; i < CLUB_MIN_N; i++) p.t("- " + lineOn(s, "club minutes", i)).br(), p.gap(5); p.gap(4);
    }
}
static void homeFiles(Frame1& f) {
    Pg& p = f.p; const Site& s = f.s; homeTop(f, "<b>FREE DOWNLOADS!!!</b> " + pick("All files were checked by eye.|Nearly all of them start.|I have tested them on my brother's computer. He needs a new computer.|One of them is the good one.", f.g));
    p.center().beg(-98, 6, 1, s.acc); for (int i = 0; i < 6; i++) gameRow(p, f.g, s.root, fileOn(s, i), s.panel); p.end(); f.d->popups = 1;
}
static void homeNotes(Frame1& f) {
    Pg& p = f.p; const Site& s = f.s; Rng& g = f.g; homeTop(f, "<i>" + fillIn(pick(NOTE_INTRO, g), g, &s) + "</i>"); p.left().t(lineOn(s, "hello me") + " " + onSite(s, ON_ABOUT, ABOUT, ABOUT_N).t); p.p();
    if (!pictureless(s)) { p.center().pic(art(g, KD_PICTURE, s, "", "", -1, true)).br(); p.t("<small><i>" + fillIn(pick("The {n}, before.|My {n} at 4 a.m.|{t}, seen from below|The setup. Do not touch it.|Exhibit A", g), g, &s) + "</i></small>"); p.p(); }
    const int all = notesOf(s); noteEntry(p, s, all); line_(f); noteEntry(p, s, all - 1); p.center().t("<b>{" + subUrl(s, ST_PAPERS) + "|All " + num(all) + " entries >>}</b>").br();
}
static void homePaper(Frame1& f) {                         // a homepage that believes it is a newspaper
    Pg& p = f.p; const Site& s = f.s; const int n = factsHome(s); p.center().h(lineOn(s, "headlines"), 30); p.left().t("<b>" + placeOf(s) + ".</b> " + factOn(s, 0)); p.p(); homePhoto(f); p.beg(-100, 10);
    for (int i = 1; i < n; i++) { p.cell(0).h(lineOn(s, "headlines", i), 18); p.t(factOn(s, i)); } p.cell(0, (int)shade(s, .08f)).h("THE EDITOR", 18); p.t(lineOn(s, "hello me") + " " + onSite(s, ON_ABOUT, ABOUT, ABOUT_N).t); p.end().p(); homeNews(f);
}
// a drawing for the subject, if somebody has typed one, or its clipart in letters
static void homeTyped(Frame1& f, int salt, int wide) {
    static const char* const ANY[] = { "goose", "cat", "cow", "robot", "ghost", "computer", "mug", "owl", "fish", "skull", "mushroom", "snail", "rocket", "cactus", "penguin", "spider", "alien", "frog", "wizard", "whale", "flower", "cassette", "floppy", "teapot", "castle", "cake", "guitar", "house", "beetle", "old phone", "television", "octopus", "duck pond", "bus", "telescope" };
    Pg& p = f.p; const Site& s = f.s; Rng g(s.seed + 1300 + salt); const str key = lower(s.key()), m = MOTIFS[s.motif].name; p.center();
    if (salt == 0 && typeArtKnown(key)) typeOut(p, typeDrawing(key)); else if (salt == 0 && typeArtKnown(m)) typeOut(p, typeDrawing(m)); else if (salt % 2 == 0) typeOut(p, typePicture(m, wide, lumu(s.panel) < .45f)); else typeOut(p, typeDrawing(ANY[g.i(cnt(ANY))]));
    p.gap(8);
}
// How a page begins. Only some people begin with themselves
enum { OP_FACT = 3, OP_NEWS = 7, OP_QUOTE = 8 };
static int opening(Frame1& f, const str& me) {
    Pg& p = f.p; const Site& s = f.s; Rng h(s.seed + 942); const int look = h.i(10); const bool pics = !pictureless(s);
    auto top = [&](const str& t) { homeTop(f, t); p.left().gap(4); };
    switch (look) {
    case 0: case 1: top("<i>" + hello(s, f.g) + "</i>"); p.t(me); break;
    case 2: top("<i>" + hello(s, f.g) + "</i>"); homePhoto(f, 3); break;
    case OP_FACT: top(""); p.center().h(factOn(s, factsHome(s) + factsAbout(s)), 30); break;
    case 4: top(""); homeTyped(f, 0, 54); p.center().t(hello(s, f.g)).br(); break;
    case 5: top(""); p.beg(-80, 10).cell(0).t("<i>" + onSite(s, ON_DIARY, DIARY, 5).t + "</i>"); p.end(); break;
    case 6: top(""); p.center().t("<i>" + swapAll(onSite(s, ON_POEM, POEMS, 3).t, " / ", "<br>") + "</i>").br(); break;
    case OP_NEWS: top("<b>" + lineOn(s, "headlines") + "</b>"); homeNews(f); break;
    case OP_QUOTE: top(""); homeQuote(f); break;
    default: welcomeSign(p, s); if (pics) { p.center().pic(art(f.g, KD_PICTURE, s, "", "", 3, true)).br(); } p.center().t(hello(s, f.g)).br(); nav(p, s, f.g, false);
    }
    p.left().p(); return look;
}
static void homeAscii(Frame1& f) {                         // somebody who does not trust pictures
    Pg& p = f.p; const Site& s = f.s; Rng h(s.seed + 943); const str word = upper(s.key()).substr(0, 11); p.center(); typeOut(p, typeWord(word, h.i(NTYPEWORD), 74)); p.gap(10);
    if (!p.navDone) nav(p, s, f.g, false); p.gap(10);
    static const char* const SAY = "Drawn by hand with the keyboard. No pictures were loaded.|This page is 4 KB. Your page is not.|Please use a font where every letter is equally wide. We are all equal here.|I started with a smiley and could not stop.|The G key is worn out, so this one has fewer.|Took 3 evenings. Mom asked what I was typing. All of it, I said.|Print it. Hang it up. Step back 2 meters.|If it looks broken, you are standing wrong.";
    const auto say = split(SAY, '|'); const int n = 2 + h.i(3);
    for (int i = 0; i < n; i++) { homeTyped(f, i, 46 + h.i(30)); p.center().t("<small>" + say[siteOrder(s.seed + 944, (int)say.size(), i)] + "</small>").br(); p.gap(18); }
}
static void homeOne(Frame1& f) {                           // one picture, one line, and nobody explains it
    Pg& p = f.p; const Site& s = f.s; Rng h(s.seed + 945); f.d->bg = h.ch(.5f) ? 0x000000 : h.ch(.5f) ? 0xFFFFFF : s.panel; f.d->fg = p.col = lumu(f.d->bg) < .5f ? 0xD0D0D0 : 0x202020; f.d->link = f.d->vlink = p.col; p.center().gap(60);
    static const char* const LINE = "it was like this when I got here|do not scroll down|thank you for coming|this is the whole page|you are early|more is not coming|I look at this when the phone does not ring|please do not mail me about it|this one stays|he does not know that he is on the internet|be quiet|found, not made|I took everything else down|one is enough|yes";
    const auto say = split(LINE, '|'); const str to = s.root + "/" + subsOf(s)[h.i((int)subsOf(s).size())].file;
    switch (h.i(4)) {
    case 0: { const auto& life = personOf(s).cams; p.pic(camPic(camRecipe(s, std::max<int>(KD_CAM, camKindOf(life[h.i((int)life.size())])), s.seed + 946), false, 4), to); break; }
    case 1: p.pic(art(h, KD_ICON3D, s, "", "", 6, true), to); break;
    case 2: typeOut(p, typePicture(MOTIFS[s.motif].name, 60, lumu(f.d->bg) < .45f)); break;
    default: p.pic(art(h, KD_ICON, s, "", "", 9, true), to);
    }
    p.br(); p.gap(16); p.a(to, say[h.i((int)say.size())]); p.gap(80);
}
static str demoSlug(Rng& g) { str n = KD_NAMES[KD_SAVER + g.i(KD_CAM - KD_SAVER)]; for (char& c : n) if (!isalnum((u8)c)) c = '_'; return "demo_" + lower(n) + (g.ch(.4f) ? num(2 + g.i(8)) : "") + ".exe"; }
static void homeDemos(Frame1& f) {                         // programs that show what the machine can do, and what the author can do
    Pg& p = f.p; const Site& s = f.s; Rng h(s.seed + 947); homeTop(f, "<b>" + pick("64 KB. No excuses.|Coded at night, shown to nobody, until now.|Your computer can do this. It never told you.|Third place at a party with four entries.", h) + "</b>"); p.left();
    static const char* const ABOUT_ = "Runs for one minute. The full version does not stop.|My mother says it is very colorful.|Needs a fast computer or a slow evening.|There is music, but not yet.|I wrote this instead of going to the wedding.|Look at the middle. Then look at the wall.|The colors are from memory.|The math is wrong and that is why it looks good.|Do not run two of them.";
    const auto say = split(ABOUT_, '|'); std::set<str> had;
    for (int i = 0; i < 12 && had.size() < 5; i++) { const str q = demoSlug(h); if (!had.insert(q).second) continue; const str u = s.root + "/files/" + q; p.t("<b><big>{" + u + "|" + q + "}</big></b> <small>(" + num(gameOf(q).kb) + " KB)</small>").br(); p.t(say[siteOrder(s.seed + 948, (int)say.size(), i)]).br(); p.gap(12); }
}
static void homePerson(Frame1& f) {                      // everybody else: who I am, what I know, and what else there is, in some order
    Pg& p = f.p; const Site& s = f.s; Rng& g = f.g; Rng h(s.seed + 940); const bool letter = s.lay == LAY_LETTER || s.lay == LAY_TERM; const str me = lineOn(s, "hello me") + " " + onSite(s, ON_ABOUT, ABOUT, ABOUT_N).t;
    if (!pictureless(s) && h.ch(.2f)) p.marq(upper(hello(s, g)) + "   ***   " + fillIn(pick(UPDATES, g), g, &s), s.link);
    int began = -1; if (letter) { p.left().t(me); p.p(); p.t(hello(s, g)); p.p(); } else began = opening(f, me);
    if (s.kind == SK_DIARY) { p.left().h("From my diary", 20); for (int i = 0; i < 3; i++) p.t(onSite(s, ON_DIARY, DIARY, i).t), p.p(); p.t("{" + subUrl(s, ST_DIARY) + "|More of my days >>}").br(); }
    if (s.kind == SK_POEMS) { p.center().t("<i>" + swapAll(onSite(s, ON_POEM, POEMS, 0).t, " / ", "<br>") + "</i>").br(); p.p().t("{" + subUrl(s, ST_POEMS) + "|I have written more >>}").br(); p.p(); }
    if (s.kind >= SK_BODY) { homeFacts(f, 0, factsHome(s)); p.p(); drawBody(f, s.kind - SK_BODY, s.root); p.p(); if (h.ch(.3f) && began != OP_NEWS) homeNews(f); return; }
    const bool photo = h.ch(.5f) && s.lay != LAY_TERM, news = h.ch(.45f) && began != OP_NEWS, quote = h.ch(.25f) && began != OP_QUOTE;
    for (int i = 0; i < 4; i++) switch (siteOrder(s.seed + 941, 4, i)) {
    case 0: homeFacts(f, 0, factsHome(s)); p.gap(6); break;
    case 1: if (photo) homePhoto(f); break;
    case 2: if (news) homeNews(f), p.gap(6); break;
    case 3: if (quote) homeQuote(f); break;
    }
}
static DocP splashPage(const Site& s, const str& url) {    // a door in front of the page, because the others have one
    Frame1 f(s, url, s.title); Pg& p = f.p; Rng h(s.seed + 950); const int look = h.i(3);
    if (look) { Roll o; o.kind = KD_TILE; o.trend = s.trend; o.size = h.i(4); f.d->tile = rollPic(h, o); }
    if (hasMusic(s)) f.d->tune = s.seed | 1;
    p.center().gap(24); if (look == 1) p.beg(560, 24, 3, s.acc).cell(0, (int)s.panel, 1); else if (look == 2) p.beg(420, 18).cell(0, (int)s.panel, 1);
    titleArt(f); p.gap(10); const str in = homeOf(s); p.pic(art(h, h.ch(.5f) ? KD_ICON3D : KD_PICTURE, s, "", "", 6, true), in).br(); p.gap(8).t(lineOn(s, "splash")).br(); p.gap(14);
    if (h.ch(.5f)) { p.btn(" ENTER ", in); p.raw("     "); p.btn(" LEAVE ", randUrl(h)); } else p.t("<big><b>{" + in + "|[ ENTER ]}</b></big>     {" + randUrl(h) + "|[ no thank you ]}");
    p.br(); p.gap(12).t("<small>" + lineOn(s, "closing", 2) + "</small>"); if (look) p.end(); return f.d;
}
static DocP homePage(const Site& s, const str& url) {
    if (s.kind == SK_INDEX) return homeFolder(s, url);
    if (s.kind == SK_ONE) { Frame1 f(s, url, s.title); homeOne(f); return f.d; }
    if (s.lay == LAY_SPLASH && s.path.empty()) return splashPage(s, url);
    Frame1 f(s, url, s.title); Pg& p = f.p; openPage(f);
    const bool person = s.kind == SK_HOME || s.kind == SK_DIARY || s.kind == SK_POEMS || s.kind >= SK_BODY, side = person && s.lay == LAY_SIDE;
    if (side) { p.left().beg(-100, 6).cell(136, -1, 1); nav(p, s, f.g, true); p.gap(8).pic(art(f.g, KD_COUNTER, s, "", "", 2)); p.cell(0); p.navDone = true; }
    switch (s.kind) {
    case SK_SHOP: homeShop(f); break; case SK_BUILD: homeBuild(f); break; case SK_TOP: homeTop10(f); break; case SK_TRUTH: homeTruth(f); break; case SK_MUSEUM: homeMuseum(f); break;
    case SK_CLUB: homeClub(f); break; case SK_FILES: homeFiles(f); break; case SK_NOTES: homeNotes(f); break; case SK_ASCII: homeAscii(f); break; case SK_DEMOS: homeDemos(f); break;
    default: if (s.lay == LAY_PAPER && s.kind == SK_HOME) homePaper(f); else homePerson(f);
    }
    if (side) p.end(); homeEnd(f); closePage(f); return f.d;
}

// ------------------------------------------------------------------ the pages behind it
static str whoSigned(Rng& g) { return g.ch(.6f) ? handle(g) : pick(FIRST, g); }

static void aboutPage(Frame1& f) {
    Pg& p = f.p; const Site& s = f.s; Rng& g = f.g; PicP a; const bool real = !s.web;
    if (real) a = camPic(oneShot(s, "portrait", 0, 7).r, true, 1); else { Roll o; o.kind = KD_FACE; o.size = 3; a = rollPic(g, o); }
    const str no = pick("lukewarm soup|the sea|Mondays|stairs|the color of the bathroom|people who whistle|that one song|long goodbyes|wet bread|being photographed|the neighbor's gate|zippers", g);
    const str card = "<b>Name:</b> " + s.owner + (real ? " " + familyOf(s) : "") + "<br><b>Age:</b> " + num(ageOf(s)) + (real ? "<br><b>Job:</b> " + jobOf(s) : "") + "<br><b>Lives in:</b> " + placeOf(s) + "<br><b>Likes:</b> " + lower(s.T().name) + ", " + lower(TOPICS[g.i(NTOPIC)].name) + "<br><b>Dislikes:</b> " + no;
    const int look = (int)(s.seed / 37 % 3);
    if (look == 0) { p.left().beg(-100, 8).cell(a->w + 16).pic(a).br().t("<small>" + pick("me (left)|me, on a good day|me, looking at something|this is my face", g) + "</small>"); p.cell(0).t(card); p.end().p(); }
    if (look == 1) { p.center().pic(a).br(); p.t(card).br(); p.p().left(); }
    if (look == 2) { p.left().beg(-100, 8).cell(0, (int)shade(s, .08f)).t(card); p.cell(a->w + 16).pic(a); p.end().p(); }
    if (real) for (int i = 0; i < personLines(s); i++) { p.left().t(personLine(s, i).t); p.p(); }
    for (int i = 0; i < ABOUT_N; i++) { p.left().t(onSite(s, ON_ABOUT, ABOUT, i).t); p.p(); }
    homeFacts(f, factsHome(s), factsAbout(s));
}
static void linksPage(Frame1& f) {
    static const char* const REMARK = "very good|I found this at 3 am|he copied my background|my ex|not safe for horses|it has a frog|I do not understand it but I go there every day|loading... still|made by a real doctor|the music is loud|my mom's page, be nice|do NOT click the owl|bring a sweater|I am in one of the pictures|we do not speak, but the page is good|read it to the end, then read it again|she answers her mail|better in the morning|I cried, and I was at work|has not changed since June, and why should it|they owe me 20 dollars|for people who like it slow|my dentist showed me this|scroll down until it gets strange|a bit much, like its owner|I go there when it rains|nobody else likes it";
    Pg& p = f.p; const Site& s = f.s; Rng& g = f.g; const auto remarks = split(REMARK, '|'); p.t(lineOn(s, "links hello")); p.p(); std::vector<str> u; std::set<str> had = { s.root };
    for (int i = 0; i < 14; i++) { const str q = i < 4 ? lowUrl(s.topic, g.i(RINGN)) : randUrl(g); if (had.insert(siteOf(q).root).second) u.push_back(q); }
    const int look = pictureless(s) ? 2 : (int)(s.seed / 41 % 3); 
    auto say = [&](int i) -> str {                         // some get a remark, some are quoted, and most speak for themselves
        const Site to = siteOf(u[i]); Rng h(s.seed * 7 + i);
        if (h.ch(.3f)) return " - " + remarks[siteOrder(s.seed + 960, (int)remarks.size(), i)];
        if (factsHome(to) && h.ch(.35f)) return " - it says there: <i>" + factOn(to, 0) + "</i>";
        return look == 1 ? " about " + lower(to.T().name) : "";
    };
 const PicP b = art(g, KD_BULLET, s, "", "", 1); p.left(); if (look == 1) p.beg(-100, 6);
    for (int i = 0; i < (int)u.size(); i++) {
        const str a = "{" + u[i] + "|" + siteOf(u[i]).title + "}";
        if (look == 1) { if (i) p.row(); p.cell(100).pic(linkPic(KD_BUTTON, u[i]), u[i]); p.cell(0).t("<b>" + a + "</b><br><small>" + say(i) + "</small>"); continue; }
        if (look == 0) p.pic(b).raw(" "); else p.t("<b>" + num(i + 1) + ".</b> "); p.t(a + say(i)).br(); p.gap(3);
    }
    if (look == 1) p.end(); else if (!pictureless(s)) { p.p(); buttons(p, s, g, 6); }
}
static void bookPage(Frame1& f, const str& url) {
    Pg& p = f.p; const Site& s = f.s; const SmileSet smiles = smileSet(s.seed, f.d->px); const int look = (int)(s.seed / 43 % 3);
    p.t(lineOn(s, "guestbook hello")).br(); p.field(narrow(s) ? 260 : 330); p.raw(" "); p.btn("Sign the guestbook", "act:sign"); p.br(); smileBar(p, smiles); p.p().left();
    int nth = 0; auto entry = [&](str who, const str& said, bool me, const str& re_ = "") {
        const str t = me ? said : speakAs(who, said), re = speak(siteVoice(s), re_);   // the guest in their voice, the quote in the owner's
        const u64 h = hashStr(who); if (!me && !g_plainVoice && h % 7 == 0 && who.size() < 12) { const Deco d = decoOf(h); who = d.left + who + d.right; }
        struct Own { Pg& p; ~Own() { p.said = false; } } own{ p }; p.said = true;
        auto words = [&] { if (!re.empty()) p.t("<small><i>> " + re + "</i></small>").br(); say98(p, t, hashStr(who + t), smiles, me ? 0.f : .5f, .12f); };
        if (look == 1) { p.beg(-100, 7, 1, s.acc).cell(110, (int)shade(s, .14f)).t("<b>" + who + "</b>"); p.cell(0, (int)shade(s, nth++ % 2 ? .03f : .07f)); words(); p.end().gap(4); return; }
        if (look == 2) { words(); p.br(); p.t("<small>- " + who + "</small>").br(); p.gap(12); return; }
        p.t("<b>" + who + "</b> wrote:").br(); words(); p.br(); p.hr();
    };
    const auto it = GS.books.find(s.root); const int mine = it == GS.books.end() ? 0 : (int)it->second.size(); const auto v = guestsOf(s); Rng bk(s.seed + 78);
    const int n = mine + std::min((int)v.size(), 9 + bk.i(40)), tot = pagesFor(n, 10), pg = pageNo(url, tot);
    for (int i = pg * 10 - 10; i < std::min(n, pg * 10); i++) {
        if (i < mine) { const auto q = tabs(it->second[mine - 1 - i]); entry(q[0], q.size() > 1 ? q[1] : "", true); continue; }
        Rng e(s.seed * 31 + i - mine); const str who = whoSigned(e); entry(who, v[i - mine].t, false, v[i - mine].re);
    }
    pager(p, pg, tot, s.root + "/" + s.path);
}
static void diaryPage(Frame1& f) {
    static const char* const MONTHS[] = { "January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December" };
    Pg& p = f.p; const Site& s = f.s; Rng& g = f.g; int month = 2 + g.i(10), day = 6 + g.i(22); const bool table = s.seed / 47 % 2; p.left(); if (table) p.beg(-100, 8);
    for (int i = 0; i < DIARY_N; i++) {
        const str date = str(MONTHS[month]) + " " + num(day), mood = pick("damp|heroic|loud|seasick|medium|like a Tuesday|victorious|beige|short|warm on one side|suspicious|good, thank you|buttoned", g), t = onSite(s, ON_DIARY, DIARY, i).t;
        if ((day -= 1 + g.i(4)) < 1) day += 30, month--;
        if (table) { if (i) p.row(); p.cell(110, (int)shade(s, .12f)).t("<b>" + date + "</b><br><small>" + mood + "</small>"); p.cell(0, (int)shade(s, .03f)).t(t); continue; }
        p.t("<b>" + date + ", 1997</b> <small>mood: " + mood + "</small>").br(); p.t(t); p.p(); if ((i == 2 || i == 5) && !pictureless(s)) homePhoto(f, i == 2 ? 1 : 2), p.left();
    }
    if (table) p.end();
}
static void poemPage(Frame1& f) {
    Pg& p = f.p; const Site& s = f.s; Rng& g = f.g; const int look = (int)(s.seed / 53 % 3);
    for (int i = 0; i < POEM_N; i++) {
        const str t = "<i>" + swapAll(onSite(s, ON_POEM, POEMS, i).t, " / ", "<br>") + "</i>", by = "<small>" + s.owner + ", " + num(1 + g.i(4)) + " a.m.</small>";
        if (look == 1) { p.center().beg(320, 18, 1, s.acc).cell(0, (int)shade(s, .06f), 1).t(t + "<br><br>" + by); p.end().gap(14); continue; }
        if (look == 2 && i % 2) p.right(); else if (look == 2) p.left(); else p.center(); p.t(t).br(); p.t(by).br(2); if (look == 0 && i < POEM_N - 1 && !pictureless(s)) p.pic(art(g, KD_ICON, s, "", "", 0)).br(2);
    }
    p.center();
}
static void notesPage(Frame1& f, const str& url) {
    Pg& p = f.p; const Site& s = f.s; const int all = notesOf(s), tot = pagesFor(all, 3), pg = pageNo(url, tot); if (pg == 1) p.t(fillIn(pick(NOTE_INTRO, f.g), f.g, &s)); p.p();
    for (int i = 0, n = all - (pg - 1) * 3; i < 3 && n > 0; i++, n--) { if (i) line_(f); noteEntry(p, s, n); } pager(p, pg, tot, s.root + "/" + s.path);
}
static DocP subPage(const Site& s, const str& url) {
    const int standard = standardAt(s.path), body = bodyAt(s.path); const bool photo = s.path == "photo.html"; if (standard < 0 && body < 0 && !photo) return nullptr;
    Frame1 f(s, url, s.title); Pg& p = f.p; Rng& g = f.g; str label = photo ? "Photo" : split(standard >= 0 ? STANDARD[standard].labels : BODIES[body].labels, '|')[0]; for (auto& q : subsOf(s)) if (q.file == s.path) label = q.label;
    f.d->title = label + " - " + s.title; openPage(f, !photo || s.lay >= LAY_FRAMES); if (!photo) { if (s.seed / 59 % 3) line_(f); p.center().h(label, 26); }
    if (photo) bigPhoto(f, url); else if (body >= 0) drawBody(f, body, url); else switch (standard) {
    case ST_ABOUT: aboutPage(f); break; case ST_GALLERY: gallery(f, url); break; case ST_LINKS: linksPage(f); break; case ST_BOOK: bookPage(f, url); break; case ST_DIARY: diaryPage(f); break; case ST_POEMS: poemPage(f); break; case ST_PAPERS: notesPage(f, url); break;
    case ST_FILES: p.beg(-98, 6, 1, s.acc); for (int i = 0; i < 4; i++) gameRow(p, g, s.root, fileOn(s, i), s.panel); p.end(); break;
    }
    static const char* const BACK = "Back to the main page|Home|<< back|To the front door|Take me home|Return|Start again"; Rng h(s.seed + 970); p.center().p();
    if (!p.navDone && h.ch(.5f)) p.pic(art(g, KD_ICON, s, "", "", 4), homeOf(s)).br(); if (!photo) p.t("{" + homeOf(s) + "|" + pick(BACK, h) + "}"); closePage(f); return f.d;
}
