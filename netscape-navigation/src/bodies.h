// bodies.h - how each of the BODIES of subs.h looks. The words are in web\life.txt under the name in the row. Part of site.h.
// Every one writes into the page it is given, so it can be a whole site or only one page of it.
#pragma once

static u32 shade(const Site& s, float k) { return mixu(s.panel, s.fg, k); }
static void photoLine(Frame1& f, const str& subject, int i, int size) {   // a photo with its caption, in the middle
    const Shot q = oneShot(f.s, subject, i, hashStr(f.s.path) % 97); f.p.center().pic(camPic(q.r, q.tall, size)).br(); f.p.t("<small><i>" + q.cap + "</i></small>").br(); f.p.gap(8);
}

static void bodyFaq(Frame1& f, const Body& b) {
    Pg& p = f.p; const Site& s = f.s; const int look = (int)(s.seed / 3 % 3); p.left();
    if (look == 0) { p.t("<b>Contents</b>").br(); for (int i = 0; i < b.n; i++) p.t("<small>" + num(i + 1) + ". " + rowOn(s, b.section, i).part[0] + "</small>").br(); p.p().hr(); }
    for (int i = 0; i < b.n; i++) {
        const Row r = rowOn(s, b.section, i);
        if (look == 2) { p.beg(-100, 8, 1, s.acc).cell(34, (int)shade(s, .2f), 1).h("Q", 20); p.cell(0, (int)shade(s, .08f)).t("<b>" + r.part[0] + "</b>"); p.row().cell(34, -1, 1).h("A", 20); p.cell(0).t(r.part[1]); p.end().gap(8); }
        else { p.t("<b>" + (look ? str("Q: ") : num(i + 1) + ". ") + r.part[0] + "</b>").br(); p.t((look ? "A: " : "") + r.part[1]); p.p(); }
    }
    p.t("<small>Version " + num(1 + (int)(s.seed / 7 % 9)) + "." + num((int)(s.seed / 77 % 10)) + ". Please do not ask question " + num(b.n + 1) + ".</small>").br();
}
static void bodyFamily(Frame1& f, const Body& b) {
    Pg& p = f.p; const Site& s = f.s; static const char* const SEEN[] = { "portrait", "family sofa", "school photo", "group photo", "selfie", "dog", "birthday" }; const bool grid = s.seed / 3 % 2 && !narrow(s);
    photoLine(f, "family sofa", 0, narrow(s) ? 2 : 3); p.center().beg(-98, 8, grid ? 0 : 1, s.acc);
    for (int i = 0; i < b.n; i++) {
        const Row r = rowOn(s, b.section, i); const bool dog = has(r.part[0], "dog"); Rng g(s.seed * 7 + i); Recipe q = camRecipe(s, camKindOf(dog ? "dog" : has(r.part[0], "fish") || has(r.part[0], "parrot") ? "living room" : SEEN[i % 3 == 0 ? 0 : g.i(2)]), s.seed * 7 + i);
        if (!dog) q[R_PEOPLE] = has(r.part[0], "twins") ? 3 : 2; const PicP pic = camPic(q, true, 0);
        if (grid) { if (i && i % 3 == 0) p.row(); p.cell(0, -1, 1).pic(pic).br(); p.t("<b>" + r.part[0] + "</b><br><small>" + r.part[1] + "</small>"); }
        else { if (i) p.row(); p.cell(138, -1, 1).pic(pic); p.cell(0).h(r.part[0], 20); p.t(r.part[1]); }
    }
    p.end();
}
static void bodyQuotes(Frame1& f, const Body& b) {
    Pg& p = f.p; const Site& s = f.s; const bool big = s.seed / 3 % 2;
    for (int i = 0; i < b.n; i++) { const Row r = rowOn(s, b.section, i); if (big) p.center().t("<big><i>" + r.part[0] + "</i></big>").br(), p.t("- " + r.part[1]); else { p.left().beg(-100, 10).cell(8, (int)s.acc).t(" "); p.cell(0, (int)shade(s, .07f)).t(r.part[0] + "<br><small>" + r.part[1] + "</small>"); p.end(); } p.gap(big ? 18 : 8); }
}
static void bodyRules(Frame1& f, const Body& b) {
    Pg& p = f.p; const Site& s = f.s; p.left().beg(-96, 6);
    for (int i = 0; i < b.n; i++) { if (i) p.row(); p.cell(54, -1, 2).h(num(i + 1) + ".", 24); p.cell(0).t(rowOn(s, b.section, i).t); } p.end().p();
    p.center().t("<b>Rule " + num(b.n + 1) + " was removed. We do not talk about rule " + num(b.n + 1) + ".</b>").br();
}
static void bodyPoll(Frame1& f, const Body& b, const str& url) {
    Pg& p = f.p; const Site& s = f.s; const int you = atoi(queryOf(url, "v").c_str());   // 12: question 1, answer 2
    for (int k = 0; k < b.n; k++) {
        const Row r = rowOn(s, b.section, k); const bool done = you / 10 == k + 1; Rng g(s.seed + k); int vote[4], all = 0; for (int& v : vote) v = 2 + g.i(60); if (done) vote[clampv(you % 10, 1, 4) - 1]++; for (int v : vote) all += v;
        p.center().beg(-90, 8, 2, s.acc).cell(0, (int)shade(s, .1f)); p.left().h(r.part[0], 20);
        for (int i = 0; i < 4; i++) {
            if (!done) { p.t("( ) {" + s.root + "/poll.html?v=" + num((k + 1) * 10 + i + 1) + "|" + r.part[1 + i] + "}").br(); continue; }
            const int pc = vote[i] * 100 / all; p.t(r.part[1 + i] + " <b>" + num(pc) + "%</b>" + (you % 10 == i + 1 ? " <small>(you)</small>" : "")).br(); p.beg(8 + pc * 3, 5).cell(0, (int)s.link).t("<small> </small>"); p.end();
        }
        p.t("<small>" + num(all) + " people have voted" + (done ? ". Thank you! Nothing is going to change." : "") + "</small>"); p.end().p();
    }
}
static void bodyWay(Frame1& f, const Body& b) {
    Pg& p = f.p; const Site& s = f.s; p.left().t("You would like to visit me in " + placeOf(s) + "? It is not difficult."); p.p();
    for (int i = 0; i < b.n; i++) { p.t("<b>" + num(i + 1) + ".</b> " + rowOn(s, b.section, i).t).br(); p.gap(5); }
    static const char* const MAPS[3][8] = {
        { "          N", "   ______ | ______", "  |church|o|bakery|", "  '------' | '-----'", " ==========+=========== not this way", "           |   (dog)", "   river ~~~~~~~~~~~~", "           X  <- me" },
        { " you", "  |", "  +----[ gas ]----+", "  |               |", "  |   (big tree,  |", "  |    is gone)   +---- sea (wrong)", "  |               |", "  +------?--------X me" },
        { "  /\\  /\\      ___", " /  \\/  \\    |ME |", "/  hill  \\___|___|", "    |          |", "    '--.  .----'", "        ||  <- here somebody waves", "========''=============", " bus stop (no bus)" } };
    p.p().t("<b>Map</b> (not to scale, not to anything):").br(); p.beg(-100, 10, 1, s.acc).cell(0, (int)shade(s, .08f)); for (auto* l : MAPS[s.seed / 3 % 3]) p.code(l).br(); p.end();
}
static void bodyWish(Frame1& f, const Body& b) {
    Pg& p = f.p; const Site& s = f.s; Rng g(s.seed + 31); p.left();
    for (int i = 0; i < b.n; i++) { const Row r = rowOn(s, b.section, i); const bool got = g.ch(.2f); p.code(got ? "[x] " : "[ ] "); p.t("<b>" + r.part[0] + "</b>" + (r.part[1].empty() ? "" : " <small>(" + r.part[1] + ")</small>") + (got ? " <i>GOT IT! thank you " + pick(FIRST, g) + "</i>" : "")).br(); p.gap(6); }
    p.p().center().t("Send to: <b>" + s.owner + "</b>, " + placeOf(s)).br();
}
static void bodyEvents(Frame1& f, const Body& b) {
    Pg& p = f.p; const Site& s = f.s; Rng g(s.seed + 32); static const char* const MON[] = { "JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC" }; int m = g.i(5); p.center().beg(-98, 8, 1, s.acc);
    for (int i = 0; i < b.n; i++) { const Row r = rowOn(s, b.section, i); if (i) p.row(); p.cell(64, (int)shade(s, .2f), 1).t("<small>" + str(MON[(m += g.i(3)) % 12]) + "</small><br>"); p.h(num(1 + g.i(28)), 26); p.cell(0).t("<b>" + r.part[0] + "</b><br>" + r.part[1] + (g.ch(.2f) ? " <blink><b>CANCELLED</b></blink>" : "")); } p.end();
}
static void bodyRants(Frame1& f, const Body& b) {
    Pg& p = f.p; const Site& s = f.s; Rng g(s.seed + 33); p.left();
    for (int i = 0; i < b.n; i++) { const Row r = rowOn(s, b.section, i); p.h(r.part[0], 22); p.t(r.part[1]).br(); p.t("<small>Anger: "); for (int k = 0, n = 2 + g.i(4); k < n; k++) p.pic(iconPic("angryface", 24)); p.t("</small>").br(); p.p(); }
    p.center().t("I feel better now.").br();
}
static void bodyHall(Frame1& f, const Body& b) {
    Pg& p = f.p; const Site& s = f.s; p.center().beg(-98, 10); static const char* const CUP[] = { "trophy", "crown", "rosette", "star" };
    for (int i = 0; i < b.n; i++) { const Row r = rowOn(s, b.section, i); if (i && i % 2 == 0) p.row(); p.cell(0, (int)shade(s, i % 4 == 0 || i % 4 == 3 ? .1f : .04f), 1).pic(iconPic(CUP[(s.seed + i) % 4], 48)).br(); p.t("<small>" + upper(r.part[0]) + "</small>").br(); p.t(r.part[1]); } p.end();
}
static void bodyThanks(Frame1& f, const Body& b) {
    Pg& p = f.p; const Site& s = f.s; p.center().t("My thanks go to").br(); p.p();
    for (int i = 0; i < b.n; i++) { p.t(rowOn(s, b.section, i).t).br(); p.gap(8); if (i == b.n / 2) p.t("<small>* * *</small>").br(), p.gap(8); } p.t("and to you, for reading this far.").br();
}
static void bodyLost(Frame1& f, const Body& b) {
    Pg& p = f.p; const Site& s = f.s; const int cols = narrow(s) ? 1 : 2; static const char* const PIN[] = { "FFF2A0", "D8F0C8", "F8D8D8", "D8E8F8" }; p.center().beg(-98, 12);
    for (int i = 0; i < b.n; i++) { const Row r = rowOn(s, b.section, i); if (i && i % cols == 0) p.row(); p.cell(0, -1, 1); p.beg(-96, 10, 1, 0x806840).cell(0, (int)strtoul(PIN[(s.seed + i) % 4], 0, 16), 1); const u32 was = p.col; p.col = 0x202020; p.h(r.part[0], 22); p.t(r.part[1]); for (int k = 2; k < 5; k++) if (!r.part[k].empty()) p.t(" " + r.part[k]); p.end(); p.col = was; }
    for (int i = b.n; i % cols; i++) p.cell(0).t(" "); p.end();
}
static void bodyTrip(Frame1& f, const Body& b) {            // each day is a photo and what it says
    Pg& p = f.p; const Site& s = f.s; static const char* const DAYS[] = { "road trip", "hotel room", "landmark", "food", "city", "beach", "museum", "mountains", "boats", "night street", "zoo", "fairground", "plane window", "sunset", "accident" };
    static const char* const DAY[] = { "We left at 4 in the morning. Nobody had asked for that.", "Rain.", "A very good day. Nobody has said \"we should have\".", "We looked for a parking spot and then it was evening.", "{f} was not feeling well. It was the shrimp.", "We went the wrong way, and it was nicer there.", "Today we did not speak until lunch.", "I bought a hat.", "{f} knew a shortcut.", "We have found the hotel from the brochure. It is the one on the other side of the street.", "Everything was closed because of a holiday that nobody could explain to us.", "On the way back. {f} is asleep, {h} is driving, I am writing this on a napkin." };
    Rng g(s.seed + 34); int day = 1; const int n0 = (int)(s.seed / 3 % cnt(DAY)); p.left();
    for (int i = 0; i < b.n; i++) {
        const Shot q = oneShot(s, i ? DAYS[siteOrder(s.seed + 35, cnt(DAYS), i)] : "road trip", 0, 40 + i); const PicP pic = camPic(q.r, q.tall, narrow(s) ? 1 : 2);
        p.left().h("Day " + num(day), 22); day += 1 + g.i(2); p.beg(-100, 6).cell(pic->w + 14).pic(pic).br(); p.t("<small><i>" + q.cap + "</i></small>"); p.cell(0).t(fillRow(s, { i == b.n - 1 ? DAY[11] : i ? DAY[1 + (n0 + i * 2) % 10] : DAY[0], "" }, 900 + i).t); p.end().gap(8);
    }
    p.center().t("Miles: <b>" + num(400 + g.i(4000)) + "</b>. Arguments: <b>" + num(3 + g.i(40)) + "</b>.").br();
}
static void bodyPet(Frame1& f, const Body& b) {
    Pg& p = f.p; const Site& s = f.s; const bool dog = s.seed / 3 % 2; photoLine(f, dog ? "dog" : "cat", 0, narrow(s) ? 2 : 3); p.left().t("<b>Name:</b> " + petOf(s) + "<br><b>Job:</b> " + (dog ? "dog" : "cat") + "<br><b>Boss of:</b> " + s.owner).br(); p.p();
    for (int i = 0; i < b.n; i++) { p.t(rowOn(s, b.section, i).t).br(); p.gap(8); if (i == 3) photoLine(f, dog ? "dog" : "cat", 1, 1), p.left(); }
}
static void bodyCam(Frame1& f, const Body& b) {
    Pg& p = f.p; const Site& s = f.s; static const char* const SEES[] = { "computer", "living room", "cat", "night street", "accident", "computer", "selfie" }; const u64 t = (u64)(nowMs() / 60000); Rng g(s.seed + t); Shot q; q.kind = camKindOf(SEES[g.i(cnt(SEES))]); q.r = camRecipe(s, q.kind, s.seed + t); q.r[R_CAM] = 12; q.r[R_GOOF] = 0;
    p.center().beg(360, 14, 2, s.acc).cell(0, 0x101010, 1).pic(camPic(q.r, false, 3)).br(); p.t("<c=60FF60><small>LIVE - picture " + num((long long)(t % 100000)) + "</small></c>"); p.end().p(); p.t(rowOn(s, b.section, 0).t).br(); p.p(); p.t("<small>Press Reload for a new one. If it is dark, I am in bed. If it is very dark, so is the camera.</small>").br();
}
static void bodyBand(Frame1& f, const Body& b) {
    Pg& p = f.p; const Site& s = f.s; Rng g(s.seed + 36); static const char* const PLAYS = "drums|bass|guitar|guitar (the other one)|trumpet|keyboard|triangle|voice|stands next to us|accordion|drives the van|cowbell";
    photoLine(f, "band", 0, narrow(s) ? 2 : 3); p.center().t("<b>" + lineOn(s, "band line") + "</b>").br(); p.p().left().h("Who we are", 20); const int who = 3 + g.i(3); for (int i = 0; i < who; i++) p.t("<b>" + split(FIRST, '|')[siteOrder(s.seed + 37, 90, i)] + "</b>: " + split(PLAYS, '|')[siteOrder(s.seed + 38, 12, i)]).br();
    p.p().h("Where we played", 20); p.beg(-100, 5, 1, s.acc); for (int i = 0; i < b.n; i++) { const Row r = rowOn(s, b.section, i); if (i) p.row(); p.cell(0, (int)shade(s, i % 2 ? .04f : .1f)).t("<b>" + r.part[0] + "</b>"); p.cell(-55, (int)shade(s, i % 2 ? .04f : .1f)).t(r.part[1]); } p.end().p();
    p.h("Our tape", 20); for (int i = 0; i < 6; i++) { const Row r = rowOn(s, "band songs", i); p.t(num(i + 1) + ". " + r.part[0] + " <small>" + r.part[1] + "</small>").br(); } p.p().center().btn("ORDER THE TAPE", "act:order"); p.br();
}
static void bodyTown(Frame1& f, const Body& b) {
    Pg& p = f.p; const Site& s = f.s; static const char* const VIEW[] = { "sunset", "city", "flowers", "road trip" }; photoLine(f, VIEW[s.seed / 3 % 4], 0, narrow(s) ? 2 : 3); p.left(); for (int i = 0; i < 3; i++) { p.t(rowOn(s, "town", i).t); p.p(); }
    p.h("What to see", 20); for (int i = 0; i < b.n; i++) { const Row r = rowOn(s, b.section, i); p.beg(-100, 5).cell(58, -1, 1).pic(iconPic(pick("windmill|lighthouse|house|castle|moai|tree|bonsai|anchor", f.g).c_str(), 40)); p.cell(0).t("<b>" + r.part[0] + "</b><br>" + r.part[1]); p.end(); }
}
static void bodyClass(Frame1& f, const Body& b) {
    Pg& p = f.p; const Site& s = f.s; static const u32 CRAYON[] = { 0xC03020, 0x2050C0, 0x208030, 0xA04090, 0xC07010, 0x107878 }; photoLine(f, "school photo", 1, narrow(s) ? 2 : 3);
    p.left().t("We talked about " + lower(s.T().name) + " for two weeks. Then everybody was allowed to type one sentence.").br(); p.p().beg(-98, 9);
    for (int i = 0; i < b.n; i++) { const Row r = rowOn(s, b.section, i); if (i && i % 2 == 0) p.row(); p.cell(0, 0xFFFDF0); const int was = p.f; const u32 ink = p.col; p.f = TF_COMIC; p.col = CRAYON[(s.seed + i) % 6]; p.t(r.part[1] + "<br><small>" + r.part[0] + "</small>"); p.f = was; p.col = ink; }
    p.end().p(); p.center().t("<i>Mrs. " + familyOf(s) + ", Room 9</i>").br();
}
static void bodySwap(Frame1& f, const Body& b) {
    Pg& p = f.p; const Site& s = f.s; p.center().beg(-100, 10, 1, s.acc); p.cell(-58, (int)shade(s, .08f)).h("I HAVE", 24); for (int i = 0; i < b.n; i++) { const Row r = rowOn(s, b.section, i); p.t("<b>" + r.part[0] + "</b>" + (r.part[1].empty() ? "" : "<br><small>" + r.part[1] + "</small>")).br(); p.gap(6); }
    p.cell(0).h("I WANT", 24); for (int i = 0; i < 5; i++) { p.t("- " + rowOn(s, "want", i).t).br(); p.gap(5); } p.end().p(); photoLine(f, "for sale", 0, 1);
}
static void bodyShrine(Frame1& f, const Body& b) {
    Pg& p = f.p; const Site& s = f.s; const PicP c = iconPic("candle", 48); p.center().pic(c).raw(" "); p.pic(art(f.g, KD_PICTURE, s, "", "", 3, true)).raw(" "); p.pic(c).br(); p.p();
    for (int i = 0; i < b.n; i++) { p.t("<i>" + rowOn(s, b.section, i).t + "</i>").br(); p.gap(12); } for (int i = 0; i < 5; i++) p.pic(iconPic("rose", 32)).raw(" "); p.br();
}
static void bodyTeam(Frame1& f, const Body& b) {
    Pg& p = f.p; const Site& s = f.s; photoLine(f, "group photo", 0, narrow(s) ? 2 : 3); p.center().t("Season 96/97. We are number <b>" + num(9 + (int)(s.seed / 3 % 6)) + "</b> of " + num(8 + (int)(s.seed / 3 % 6)) + ".").br(); p.p().beg(-96, 6, 1, s.acc);
    for (int i = 0; i < b.n; i++) { const Row r = rowOn(s, b.section, i); if (i) p.row(); p.cell(90, (int)shade(s, .16f), 1).t("<big><b>" + r.part[0] + "</b></big>"); p.cell(0, (int)shade(s, i % 2 ? .03f : .08f)).t(r.part[1]); } p.end();
}
static void bodyCv(Frame1& f, const Body& b) {
    Pg& p = f.p; const Site& s = f.s; const Shot q = oneShot(s, "portrait", 0, 3); const PicP pic = camPic(q.r, true, 2); p.left().beg(-100, 6).cell(0).h(s.owner + " " + familyOf(s), 28); p.t(placeOf(s) + "<br>" + num(ageOf(s)) + " years old<br>At the moment: " + jobOf(s)); p.cell(pic->w + 12).pic(pic); p.end().hr();
    std::vector<std::pair<int, Row>> v; for (int i = 0; i < b.n; i++) { const Row r = rowOn(s, b.section, i); v.push_back({ r.no, r }); } std::sort(v.begin(), v.end(), [](auto& x, auto& y) { return x.first < y.first; });   // the years in their order
    p.beg(-100, 6); bool first = true; for (auto& q2 : v) { if (!first) p.row(); first = false; p.cell(118).t("<b>" + q2.second.part[0] + "</b>"); p.cell(0).t(q2.second.part[1]); } p.end();
}
static void bodyLetter(Frame1& f, const Body& b) {
    Pg& p = f.p; const Site& s = f.s; std::vector<Row> v; for (int i = 0; i < b.n; i++) v.push_back(rowOn(s, b.section, i)); std::sort(v.begin(), v.end(), [](const Row& x, const Row& y) { return x.no < y.no; });
    p.center().beg(-92, 18, 1, s.acc).cell(0, (int)shade(s, .06f)); p.left(); for (auto& r : v) { p.t(r.t); p.p(); } p.right().t("<i>" + s.owner + " " + familyOf(s) + "</i>"); p.end();
}
static void bodyNovel(Frame1& f, const Body& b) {
    Pg& p = f.p; const Site& s = f.s; std::vector<Row> v; for (int i = 0; i < b.n; i++) v.push_back(rowOn(s, b.section, i)); std::sort(v.begin(), v.end(), [](const Row& x, const Row& y) { return x.no < y.no; });
    p.center().t("by <b>" + s.owner + " " + familyOf(s) + "</b><br><small>(c) 1997, all rights, even the small ones</small>").br(); p.p().left(); for (auto& r : v) { p.h(r.part[0], 22); p.t(r.part[1]); p.p(); }
}
static void bodyHotlist(Frame1& f, const Body& b) {
    Pg& p = f.p; const Site& s = f.s; Rng g(s.seed + 39); std::set<str> had = { s.root }; p.left();
    for (int k = 0; k < b.n; k++) { p.h(rowOn(s, b.section, k).t, 20); for (int i = 0; i < 6; i++) { const str u = i ? randUrl(g) : lowUrl(s.topic, g.i(RINGN)); if (!had.insert(u).second) continue; p.t("{" + u + "|" + siteOf(u).title + "} "); for (int q = 0, n = 1 + g.i(5); q < n; q++) p.t("*"); p.br(); } p.p(); }
    p.t("<small>* is good, ***** is bad. I started it the wrong way round and now I can not go back.</small>").br();
}
static void drawBody(Frame1& f, int id, const str& url) {
    const Body& b = BODIES[id];
    switch (id) {
    case BY_FAQ: return bodyFaq(f, b); case BY_FAMILY: return bodyFamily(f, b); case BY_QUOTES: return bodyQuotes(f, b); case BY_RULES: return bodyRules(f, b); case BY_POLL: return bodyPoll(f, b, url);
    case BY_WAY: return bodyWay(f, b); case BY_WISH: return bodyWish(f, b); case BY_EVENTS: return bodyEvents(f, b); case BY_RANTS: return bodyRants(f, b); case BY_HALL: return bodyHall(f, b);
    case BY_THANKS: return bodyThanks(f, b); case BY_LOST: return bodyLost(f, b); case BY_TRIP: return bodyTrip(f, b); case BY_PET: return bodyPet(f, b); case BY_CAM: return bodyCam(f, b);
    case BY_BAND: return bodyBand(f, b); case BY_TOWN: return bodyTown(f, b); case BY_CLASS: return bodyClass(f, b); case BY_SWAP: return bodySwap(f, b); case BY_SHRINE: return bodyShrine(f, b);
    case BY_TEAM: return bodyTeam(f, b); case BY_CV: return bodyCv(f, b); case BY_LETTER: return bodyLetter(f, b); case BY_NOVEL: return bodyNovel(f, b); case BY_HOTLIST: return bodyHotlist(f, b);
    }
}
