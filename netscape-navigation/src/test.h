// test.h - "doorways97.exe --test": reads the whole web, plays the games, and leaves pictures in test_results\. No window, no sound.
#pragma once
#include "desk.h"
#ifdef _MSC_VER
#pragma optimize("s", on)   // small instead of fast: players never run this
#endif
static FILE* g_log; static int g_bad = 0;
static void LOGT(const char* f, ...) { va_list a; va_start(a, f); vfprintf(g_log, f, a); fputc('\n', g_log); fflush(g_log); va_end(a); }
static void check(bool ok, const str& s) { if (!ok) { g_bad++; LOGT("FAIL %s", s.c_str()); } }
static void forget() { std::lock_guard<std::mutex> l(POOL.m); for (auto& j : POOL.jobs) j->queued = false; POOL.jobs.clear(); }
static void allText(const std::vector<Blk>& v, str& t, std::vector<str>& links) { for (auto& b : v) { for (auto& n : b.in) { t += (n.pre ? swapAll(swapAll(n.s, "{", "("), "<", "(") : n.s) + " "; if (!n.href.empty()) links.push_back(n.href); } for (auto& r : b.rows) for (auto& c : r) allText(c.b, t, links); } }
static double T_ = 0;
static void frames(int n, float dt = 1 / 30.f) { for (int i = 0; i < n; i++) { T_ += dt * 1000; desktop(T_); } }
static void shot(const char* n) { frames(2); POOL.wait(); frames(3, .01f); writePng(L"test_results\\" + widen(n) + L".png", g_scr.data(), SW, SH); }
static void docShot(const char* n, DocP d, const str& u, int maxH = 1500) {
    View v; v.set(d); v.layout(880 - 16); int H = clampv(v.H, 300, maxH); std::vector<u32> px((size_t)880 * H); Surf s = { px.data(), 880, H, { 0, 0, 880, H } }; Surf* old = SF; POOL.wait(); SF = &s; IN_ = Inp(); v.run({ 0, 0, 880, H }, false, 1234, true); SF = old; writePng(L"test_results\\page_" + widen(n) + L".png", px.data(), 880, H); LOGT("%-12s %-46s %4d tall, %d pictures", n, u.c_str(), v.H, (int)v.pics.size());
}
static void pageShot(const char* n, const str& u, int maxH = 1500) { docShot(n, makeDoc(u), u, maxH); }
// ------------------------------------------------------------------ the web
static void linkedPics(const std::vector<Blk>& v, std::vector<std::pair<PicP, str>>& o) { for (auto& b : v) { for (auto& n : b.in) if (n.pic && !n.href.empty() && n.href.compare(0, 4, "act:") && !has(n.href, "/files/")) o.push_back({ n.pic, n.href }); for (auto& r : b.rows) for (auto& c : r) linkedPics(c.b, o); } }
// a picture that leads to another site must be about that site, and say its name
static bool fits(const PicP& p, const str& href) {
    const Site s = siteOf(href); int want = s.motif; if (has(href, "www.webring.net/ring/")) want = motifId(split(TOPICS[atoi(href.substr(21).c_str())].motifs, ',')[0]);
    if (const Hood* h = has(href, "www.ggeocities.com/") ? hoodAt(href.substr(19)) : nullptr) want = motifId(h->icon);   // a street has its own sign
    const int k = p->r[R_KIND]; const bool name = k == KD_BUTTON ? upper(p->r.text) == upper(s.b1) : k == KD_BANNER || k == KD_POSTER || k == KD_POPUP ? has(upper(s.title), upper(p->r.text).c_str()) : true;
    return p->r[R_MOTIF] == want && name;
}
static void walkWeb() {   // read the web without looking at the pictures
    const double t0 = nowMs(); std::vector<str> q; std::map<str, int> seen;
    for (auto& s : SPECIALS) q.push_back(s.url);
    for (auto& w : webSites()) { q.push_back(w.url); if (w.blog()) { q.push_back(w.url + "/notes.html"); for (size_t i = 0; i < w.posts.size(); i++) q.push_back(postUrl(w, (int)i)); } if (w.game) for (size_t i = 1; i < w.posts.size(); i++) q.push_back(gamePageUrl(w, (int)i)); }
    for (auto& z : zoneSites()) q.push_back(z.url); for (auto& h : HOODS) q.push_back(str("www.ggeocities.com/") + h.key);
    q.push_back(MY_URL); for (int i = 0; i < threadCount(); i++) q.push_back("www.forumz.net/t/" + num(i));
    for (int t = 0; t < NTOPIC; t++) for (int i = 0; i < 3; i++) q.push_back(lowUrl(t, i));
    int n = 0, dead = 0, pics = 0, wrong = 0; size_t nl = 0;
    for (size_t i = 0; i < q.size() && n < 2400; i++) {
        const str u = q[i]; if (seen[u]++) continue;
        DocP d = makeDoc(u); n++; dead += d->error; check(!d->b.empty(), "empty page " + u);
        str t; std::vector<str> L; allText(d->b, t, L); nl += L.size();
        const size_t c = t.find('{'); check(c == str::npos, "raw braces on " + u + ": " + (c == str::npos ? "" : t.substr(c, 40)));
        for (const char* k : { "</b>", "<b>", "<br>", "</i>", "<i>", "<small>" }) check(!has(t, k), str("raw tag on ") + u);
        std::vector<std::pair<PicP, str>> P; linkedPics(d->b, P); const str home = siteOf(u).root;
        for (auto& p : P) if (siteOf(p.second).root != home) { pics++; if (!fits(p.first, p.second) && ++wrong < 20) check(false, "on " + u + " a picture of " + MOTIFS[p.first->r[R_MOTIF]].name + " saying " + p.first->r.text + " leads to " + p.second); }
        View v; v.set(d); v.layout(864); check(v.H > 30 &&v.H < 14000, "odd height " + num(v.H) + " of " + u);
        if (q.size() < 6000) for (auto& l : L) if (l.compare(0, 4, "act:") && !has(l, ".exe") && (!has(l, "photo.html") || l.size() % 9 == 0)) q.push_back(l);   // not every photo
        if (d->error) check(has(u, "the-end"), "dead link " + u);
        forget();
    }
    check(!wrong && pics > 2000, num(wrong) + " of " + num(pics) + " linked pictures do not match their site");
    LOGT("read %d pages with %d links, %d dead, in %.1f s; %d linked pictures, %d wrong", n, (int)nl, dead, (nowMs() - t0) / 1000, pics, wrong);
}
// every page of a homemade site, also the ones behind the splash page and the big photos
static std::vector<str> pagesOf(const Site& s, bool photos = true) {
    std::vector<str> v = { s.root }; if (s.lay == LAY_SPLASH && !s.web) v.push_back(s.root + "/main.html");
    for (auto& q : subsOf(s)) if (q.standard != ST_BOOK) v.push_back(s.root + "/" + q.file);
    if (photos && hasSub(s, "gallery.html")) for (int i = 0; i < (int)albumOf(s).size(); i++) v.push_back(photoUrl(s, i));
    return v;
}
// Every wish before a caption has to be known to the camera, and every name in the lists has to exist
static void lifeTest() {
    int captions = 0, lines = 0; std::map<str, int> said;
    auto look = [&](const str& section, int kind) {
        const auto& v = rowsOf(section); check(v.size() >= 5, "photos.txt: " + section + " has only " + num((int)v.size()) + " captions");
        for (auto& r : v) { Recipe q; q[R_KIND] = kind; str c = r.t; captions++; check(camOrder(q, c), "photos.txt: a wish in: " + r.t); check(!said[c]++, "twice in photos.txt: " + c); }
    };
    for (int k = KD_CAM; k < KD_SMILE; k++) look(str("photo ") + KD_NAMES[k], k);
    look("photo any", KD_CAM); check(rowsOf("gif comments").size() >= 20, "gif comments");
    for (auto& r : rowsOf("gif comments")) check(has(r.t + r.reply, "{m}") || r.t.size() > 10, "gif comment " + r.t);
    for (auto& q : split(LIKED, '|')) check(motifId(split(q, '=')[0]) >= 0, "LIKED: " + q);
    for (auto& t : TOPICS) for (auto& c : split(topicCams(t.name), ',')) check(c.empty() || camKindOf(c) >= 0, str("topicCams: ") + t.name + ": " + c);
    for (auto& p : people()) { check(p.lines.size() >= PERSON_N && p.young < p.old && !p.cams.empty(), "people.txt: " + p.job); for (auto& c : p.cams) check(camKindOf(c) >= 0, "people.txt: " + p.job + " photographs " + c); }
    for (auto& b : BODIES) { check(motifId(b.icon) >= 0, str("BODIES: icon ") + b.icon); if (*b.section) check((int)rowsOf(b.section).size() >= b.n, str("life.txt: ") + b.section); lines += (int)rowsOf(b.section).size(); }
    for (auto& b : STANDARD) check(motifId(b.icon) >= 0, str("STANDARD: icon ") + b.icon);
    for (const char* k : { "hello me", "closing", "counter hello", "awards line", "badge words", "button hello", "gallery hello", "links hello", "guestbook hello", "shop slogan", "club about", "club minutes", "town", "want", "band line", "band songs", "masthead", "headlines", "splash", "dear", "yours" }) check(rowsOf(k).size() >= 3, str("life.txt: ") + k);
    // how often does one meet the same sentence? Every sentence counts once for each site
    std::map<str, int> met, lay, kind, looks; int sites = 0;
    for (int t = 0; t < NTOPIC; t++) for (int i = 1; i < RINGN; i += 5) {
        const Site s = siteOf(lowUrl(t, i)); sites++; lay[num(s.lay)]++; kind[num(s.kind)]++; if (hasSub(s, "gallery.html")) looks[num(galleryLook(s))]++;
        std::set<str> here; std::function<void(const std::vector<Blk>&)> walk = [&](const std::vector<Blk>& v) { for (auto& b : v) { for (auto& n : b.in) if (n.s.size() > 34) here.insert(n.s); for (auto& r : b.rows) for (auto& c : r) walk(c.b); } };
        for (auto& u : pagesOf(s, false)) { walk(makeDoc(u)->b); forget(); }
        for (auto& q : here) met[q]++;
    }
    std::vector<std::pair<int, str>> most; int all = 0; for (auto& q : met) { most.push_back({ q.second, q.first }); all += q.second; } std::sort(most.rbegin(), most.rend());
    auto list = [](std::map<str, int>& m) { str o; for (auto& q : m) o += " " + q.first + ":" + num(q.second); return o; };
    LOGT("%d captions, %d people, %d lines for pages. %d sites, layouts%s", captions, (int)people().size(), lines, sites, list(lay).c_str());
    LOGT("kinds%s, galleries%s", list(kind).c_str(), list(looks).c_str());
    LOGT("%d long sentences, %d different ones. The most common:", all, (int)met.size()); for (int i = 0; i < 25 && i < (int)most.size(); i++) LOGT("  %3d of %d sites: %s", most[i].first, sites, most[i].second.c_str());
}
// one picture of every layout, every page of BODIES and every gallery
static void siteShots() {
    std::set<int> lay, body, look, kind;
    for (int i = 0; i < RINGN; i++) for (int t = 0; t < NTOPIC; t++) {
        const str u = lowUrl(t, i); const Site s = siteOf(u); if (s.web) continue; const str home = homeOf(s);
        if (lay.insert(s.lay).second) { pageShot(("lay" + num(s.lay)).c_str(), u, 2200); pageShot(("lay" + num(s.lay) + "_sub").c_str(), s.root + "/" + subsOf(s)[0].file, 1600); }
        if (kind.insert(s.kind).second) { if (s.kind >= SK_BODY) { body.insert(s.kind - SK_BODY); pageShot((str("body_") + BODIES[s.kind - SK_BODY].file).c_str(), home, 2200); } else pageShot(("kind" + num(s.kind)).c_str(), home, 2200); }
        for (auto& q : subsOf(s)) if (q.body >= 0 && body.insert(q.body).second) pageShot((str("body_") + q.file).c_str(), s.root + "/" + q.file, 2200);
        if (hasSub(s, "gallery.html") && look.insert(galleryLook(s)).second) pageShot(("gallery" + num(galleryLook(s))).c_str(), subUrl(s, ST_GALLERY), 2600);
    }
    check(lay.size() == LAY_N && body.size() == BY_N && look.size() == GA_N, "every layout, page and gallery is somewhere in the rings");
}
// The letters under the blogs belong to their post, and a guest may only write about what really is on the site
static void lettersAndGuests() {
    int letters = 0, answers = 0;
    std::map<str, int> said;
    for (auto& w : webSites()) if (w.blog()) {
        check(guestLines(w.url).size() >= 6, "guests of " + w.url);
        for (auto& p : w.posts) {
            check(p.letters.size() >= 6 && !p.letters[0].answer, w.url + ": letters under " + p.title);
            for (auto& l : p.letters) { letters++; answers += l.answer; check(!l.who.empty() && !l.t.empty(), w.url + ": an empty letter"); if (l.t.size() > 25) check(!said[l.t]++, "said twice: " + l.t); }
        }
    }
    // one answer for each row of the list it belongs to
    auto rows = [](const char* section, const char* list) { const size_t a = guestLines(section).size(), b = split(list, '|').size(); check(a == b, str("guestbooks.txt: ") + section + " has " + num((int)a) + " lines for " + num((int)b) + " rows"); };
    for (auto& t : TOPICS) rows(t.name, t.facts);
    rows("about", ABOUT); rows("diary", DIARY); rows("poems", POEMS); rows("shop", PRODUCTS); rows("top", TOP_THINGS); rows("rules", CLUB_RULES); rows("museum", MUSEUM_FIGS); rows("opening", OPENINGS);
    for (const char* k : { "meeting", "construction", "research", "files", "background", "music", "counter", "button", "ring", "job", "place", "anything", "home.compuswerve.net/~starla97" }) check(guestLines(k).size() >= 2, str("guestbooks.txt: ") + k);

    auto bare = [](const str& s) { str o; for (char c : lower(s)) if (c > ' ') o += c; return o; };
    int sites = 0, guests = 0, quoting = 0, idle = 0, lost = 0;
    std::vector<str> urls;
    for (int t = 0; t < NTOPIC; t++) for (int i = 0; i < RINGN; i += 3) urls.push_back(lowUrl(t, i));
    for (auto& w : webSites()) if (w.blog()) urls.push_back(w.url);
    g_plainVoice = true;                                   // what they write about, not how they spell it
    struct Voices { ~Voices() { g_plainVoice = false; } } back;
    for (auto& u : urls) {
        const Site s = siteOf(u); sites++;
        str t; std::vector<str> L, all;
        for (auto& k : pagesOf(s)) { allText(makeDoc(k)->b, t, L); forget(); }
        t = bare(t);
        const auto v = guestsOf(s); check(v.size() >= 9, "only " + num((int)v.size()) + " guests on " + u);
        for (auto& g : v) {
            guests++; idle += g.what.empty(); quoting += g.what.size() > 1;
            check(!has(g.t, "{"), "a gap in: " + g.t);
            check(std::find(all.begin(), all.end(), g.t) == all.end(), "twice on " + u + ": " + g.t); all.push_back(g.t);
            if (g.what.size() > 1 && !has(t, bare(g.what).c_str()) && ++lost < 20) check(false, "not on " + u + ": " + g.what);
        }
    }
    check(!lost, num(lost) + " guests write about things that are not there"); check(idle * 5 <= guests, "most guests write about the site");
    LOGT("%d letters, %d of them answers. %d guests on %d sites: %d quote something that is there, %d write about the page, %d only say hello", letters, answers, guests, sites, quoting, guests - quoting - idle, idle);
}
static void gameSites();
#include "test_voice.h"
static void writtenSites() {  // web\*.txt, and what is made of it
    voiceTest(); lifeTest(); lettersAndGuests();
    str disk; std::vector<str> files; WIN32_FIND_DATAA fd; HANDLE h = FindFirstFileA("web\\*.txt", &fd); if (h != INVALID_HANDLE_VALUE) { do files.push_back(fd.cFileName); while (FindNextFileA(h, &fd)); FindClose(h); } std::sort(files.begin(), files.end());
    for (auto& f : files) if (FILE* q = fopen(("web\\" + f).c_str(), "rb")) { char b[4096]; size_t k; while ((k = fread(b, 1, sizeof b, q)) > 0) disk.append(b, k); fclose(q); disk += "\n"; }
    disk = swapAll(disk, "\r", ""); const str in = webText(); check(in == disk && in.size() > 50000, "the text in the exe is the text in the folder"); for (char c : in) if ((u8)c > 126 || ((u8)c < 32 && c != '\n')) { check(false, "only plain letters in web\\*.txt"); break; }
    int blogs = 0, ads = 0, games = 0, posts = 0, words = 0;
    for (auto& w : webSites()) {
        (w.ad ? ads : w.game ? games : blogs)++; bool topic = false, trend = false; for (auto& t : TOPICS) topic |= w.topic == t.name; for (int i = 0; i < NWEB; i++) trend |= w.trend == TR[i].name;
        check(topic && trend, w.url + " has a topic and a style that exist"); for (auto& m : split(w.motifs, ',')) check(motifId(m) >= 0, w.url + ": motif " + m);
        check(!w.title.empty() && !w.b1.empty() && !w.b2.empty() && !w.line.empty() && !w.owner.empty() && !w.posts.empty() && (!w.blog() || !w.intro.empty()), w.url + " is complete");
        if (w.game) { check(w.posts.size() >= 3 && !w.icon.empty() && w.title.size() <= 26, w.url + " is a site of a game"); for (auto& p : w.posts) for (auto& l : split(p.body, '\n')) if (l.compare(0, 2, "@ ") == 0) check(shotPic(trim(split(l.substr(2), '|')[0])) != nullptr, "a picture for " + l); }
        int most = 0; for (auto& p : w.posts) most = std::max(most, wordsIn(p.body)); check(!w.blog() || most > 600, w.url + " has a really long post, not " + num(most) + " words");
        for (auto& p : w.posts) { posts += w.blog(); const int n = wordsIn(p.body); words += n; check(!w.blog() || n > 200, w.url + ": too short: " + p.title); for (auto& l : split(p.body, '\n')) check(l[0] != '|' || l.size() < 78, w.url + ": too wide: " + l); }
    }
    LOGT("written by hand: %d blogs with %d posts, %d companies, %d games, %d words", blogs, posts, ads, games, words); gameSites();
    Rng g(12); int bad = 0; for (int i = 0; i < 400; i++) { str u; PicP p = adPic(g, u, i & 1); bad += !fits(p, u); forget(); } check(!bad, num(bad) + " of 400 ads do not match");
    // the sheet: button, banner, and the name of the place they lead to
    auto d = std::make_shared<Doc>(); d->title = "sheet"; Pg p(d); Rng r(5); p.left().beg(-100, 3); for (int i = 0; i < 24; i++) { const str u = i < 8 ? webPick(r, true).url : i < 14 ? webPick(r, false).url : i < 18 ? str(SPECIALS[r.i(12)].url) : lowUrl(r.i(NTOPIC), r.i(RINGN)); if (i) p.row(); p.cell(100).pic(linkPic(KD_BUTTON, u), u); p.cell(480).pic(linkPic(KD_BANNER, u), u); p.cell(0).t("<b>" + siteOf(u).title + "</b><br><small>" + u + "</small>"); } p.end(); docShot("sheet", d, "buttons and banners", 2200);
    pageShot("blog", "www.scanlinemonk.net", 2600); pageShot("blog2", "www.crumbtray.com", 2600); pageShot("post", "www.scanlinemonk.net/log/1", 3600); pageShot("post2", "www.thermalpaste.org/log/4", 4600); pageShot("post3", "www.palette256.com/log/4", 4600); { int n = 0; for (int kind : { SK_HOME, SK_SHOP, SK_CLUB, SK_BUILD }) for (int t = 5; t < NTOPIC; t++) if (siteOf(lowUrl(t, kind)).kind == kind) { pageShot(("guests" + num(n)).c_str(), lowUrl(t, kind) + "/guestbook.html"); pageShot(("guests" + num(n++) + "_home").c_str(), lowUrl(t, kind), 2000); break; } pageShot("guests_blog", "www.humfilter.net/guestbook.html"); }
    pageShot("ad", "www.downloadmoreram.net"); pageShot("ad2", "www.singlegnomes.com"); pageShot("notes", lowUrl(31, 2) + "/notes.html", 2600);
}
// Every word in the lists of smileys.h has to lead to a face, a scene or a picture that exists, and a typed code to its face
static void smileTest() {
    auto known = [](const char* list) { for (auto& m : split(list, '|')) check(m == MOODS[moodId(m)].name, "a mood called " + m); };
    for (auto& f : FEELS) known(f.moods);
    known(ANYHOW);
    for (auto& s : SCENES98) check(s.scene < fieldCount(iconRec(0, 32, KD_M_SCENE), R_LAYOUT), str("a scene for ") + s.words);
    for (auto& b : BOARDS) check(iconThing(b.icon) >= 0, str("a picture of ") + b.icon);
    std::vector<str> said; for (int i = 0; i < threadCount(); i++) for (auto& q : threadOf(num(i)).v) said.push_back(q.t);
    for (int i = 0; i < threadCount(); i++) check(iconThing(titleThing(threadTitle(i), i)) >= 0, "a picture for " + threadTitle(i));
    check(typedMood(":)") >= 0 && typedMood(":-(") == moodId("sad") && typedMood("10:30") < 0 && typedMood("and") < 0, "typed smileys are understood");
    int with = 0, all = 0; const double t0 = nowMs();
    for (int i = 0; i < 40; i++) {
        auto d = std::make_shared<Doc>(); Pg p(d); say98(p, said[DR.i((int)said.size())], i, FORUM_SMILES, .6f, .1f); all++;
        for (auto& b : d->b) for (auto& n : b.in) if (n.k == IN_PIC) { with++; check(n.pic->g && n.pic->w == n.pic->g->w && n.pic->w < 200 && n.pic->h < 100, "a smiley knows its size"); break; }
    }
    check(with > 8 && with < 36, num(with) + " of " + num(all) + " replies have a smiley");
    auto d = std::make_shared<Doc>(); Pg p(d); smileText(p, "hello :) and :rofl: bye", FORUM_SMILES); int pics = 0; for (auto& b : d->b) for (auto& n : b.in) pics += n.k == IN_PIC; check(pics == 2, "typed codes turn into faces");
    LOGT("%d of %d replies have a smiley, drawn in %.0f ms", with, all, nowMs() - t0);
}
static void key(int k) { IN_.keys.push_back(k); if (k == VK_SPACE) IN_.ch += ' '; }
// every icon, large: test_results\icons.png, icons2.png, icons_small.png. And each one must keep to the 16 colors
static void iconSheets() {
    auto okay = [](const u32* p, int n, const char* s) { static const u32 P[] = { IK, IW, IS, ID, IR, IM, IY, IO, IG, IE, IB, IN9, IC, IT, IP, IU, INO }; bool ok = true; int ink = 0; for (int i = 0; i < n; i++) { ok &= std::find(P, P + 17, p[i]) != P + 17; ink += p[i] != INO; } check(ok && ink > n / 8, str("icon in 16 colors: ") + s); };
    const int n = (int)(sizeof SET98 / sizeof *SET98), m = (int)(sizeof TINY98 / sizeof *TINY98); auto sheet = [&](const wchar_t* f, int cell, int cols, int from, int to, bool tiny) { const int rows = (to - from + cols - 1) / cols, W = cell * cols, H = cell * rows; std::vector<u32> z((size_t)W * H, tiny ? 0xC0C0C0 : 0x008080); Surf s = { z.data(), W, H, { 0, 0, W, H } }, *o = SF; SF = &s; for (int i = from; i < to; i++) { const int X = (i - from) % cols * cell + 4, Y = (i - from) / cols * cell + 4; if (tiny) { put98(tiny98(TINY98[i].n), 16, X, Y, 6); okay(tiny98(TINY98[i].n), 256, TINY98[i].n); } else { put98(ico98(SET98[i].n), 32, X, Y, 6); okay(ico98(SET98[i].n), 1024, SET98[i].n); } } SF = o; writePng(f, z.data(), W, H); };
    sheet(L"test_results\\icons.png", 200, 6, 0, 18, false); sheet(L"test_results\\icons2.png", 200, 6, 18, n, false); sheet(L"test_results\\icons_small.png", 104, 8, 0, m, true); for (auto& i : icons()) check(ico98(i.m) != nullptr, str("no icon ") + i.m); for (auto& c : cats()) check(ico98(c.icon) != nullptr, str("no icon ") + c.icon);
}
static void crop(const char* n, int x, int y, int w, int h, int z) { std::vector<u32> q((size_t)w * z * h * z); for (int j = 0; j < h * z; j++) for (int i = 0; i < w * z; i++) q[(size_t)j * w * z + i] = g_scr[(size_t)(y + j / z) * SW + x + i / z]; writePng(L"test_results\\" + widen(n) + L".png", q.data(), w * z, h * z); }
// ------------------------------------------------------------------ the television
typedef std::vector<u32> Px;
static void savePart(const char* n, const Px& o, u32 W, int x, int y, int w, int h, int z) { Px q((size_t)w * z * h * z); for (int j = 0; j < h * z; j++) for (int i = 0; i < w * z; i++) q[(size_t)j * w * z + i] = o[(size_t)(y + j / z) * W + x + i / z]; writePng(L"test_results\\" + widen(n) + L".png", q.data(), w * z, h * z); }
static Px tv(const Px& p, u32 W, u32 H, int n = 6) { Px o; for (int i = 0; i < n; i++) { g_crtNow += 1 / 60.; o = vkrShot(p.data(), W, H); } return o; }   // after a few frames, so that the phosphor has settled
static double lum(u32 c) { auto l = [](u32 v) { double x = (v & 255) / 255.; return x <= .04045 ? x / 12.92 : pow((x + .055) / 1.055, 2.4); }; return l(c >> 16) * .2126 + l(c >> 8) * .7152 + l(c) * .0722; }
struct Rgb { double c[3]; double l() const { return c[0] * .2126 + c[1] * .7152 + c[2] * .0722; } Rgb operator-(const Rgb& o) const { return { { c[0] - o.c[0], c[1] - o.c[1], c[2] - o.c[2] } }; } };
static Rgb area(const Px& o, u32 W, int x, int y, int w, int h) { Rgb a = {}; for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++) for (int c = 0; c < 3; c++) a.c[c] += lum((o[(size_t)j * W + i] >> (16 - c * 8) & 255) * 0x10101) / (w * h); return a; }
static float halfOf(uint16_t h) { const int e = h >> 10 & 31, m = h & 1023; const float f = e == 31 ? 1e9f : e ? ldexpf(1024.f + m, e - 25) : ldexpf((float)m, -24); return h & 0x8000 ? -f : f; }
// HDR, and what the light of the screen does to everything around it
static void lightTests(const Px& desk, const Px& white, const Px& black) {
    const u32 W = 1920, H = 1080; g_crtCable = false; auto fill = [](u32 a, u32 b) { Px p((size_t)SW * SH); for (int y = 0; y < SH; y++) for (int x = 0; x < SW; x++) p[(size_t)y * SW + x] = x < SW / 2 ? a : b; return p; };
    struct Spot { const char* n; int x, y, w, h; }; static const Spot SP[] = { { "left bezel", 268, 420, 16, 240 }, { "right bezel", 1634, 420, 16, 240 }, { "top bezel", 800, 24, 320, 8 }, { "bottom bezel", 800, 1048, 320, 10 }, { "left wall", 10, 700, 50, 250 }, { "right wall", 1862, 700, 50, 250 }, { "upper wall", 10, 300, 50, 300 } }; const int NS = 7;
    { const Px off = tv(black, W, H, 60); static const struct { u32 a, b; const char* n; } T[] = { { 0xFFFFFF, 0xFFFFFF, "white" }, { 0x808080, 0x808080, "gray" }, { 0xFF0000, 0xFF0000, "red" }, { 0x00FF00, 0x00FF00, "green" }, { 0x0000FF, 0x0000FF, "blue" }, { 0xFF0000, 0x0000FF, "red and blue" } }; Rgb d[6][NS];
      for (int t = 0; t < 6; t++) { auto o = tv(fill(T[t].a, T[t].b), W, H, 60); str s; for (int i = 0; i < NS; i++) { d[t][i] = area(o, W, SP[i].x, SP[i].y, SP[i].w, SP[i].h) - area(off, W, SP[i].x, SP[i].y, SP[i].w, SP[i].h); char b[96]; snprintf(b, sizeof b, "  %s %.0f/%.0f/%.0f", SP[i].n, d[t][i].c[0] * 1000, d[t][i].c[1] * 1000, d[t][i].c[2] * 1000); s += b; } LOGT("a %s screen adds, in thousandths:%s", T[t].n, s.c_str()); savePart(("light_" + swapAll(T[t].n, " ", "_")).c_str(), o, W, 0, 0, W, H, 1); }
      for (int i = 0; i < NS; i++) { const str n = SP[i].n; check(d[0][i].l() > d[1][i].l() * 1.5 && d[1][i].l() > 0, "a brighter screen gives more light at the " + n); check(d[2][i].c[0] > 3 * std::max(d[2][i].c[1], d[2][i].c[2]), "red light at the " + n); if (i < 4) check(d[4][i].c[2] > 2 * std::max(d[4][i].c[0], d[4][i].c[1]), "blue light at the " + n); check(d[0][i].l() > .003, "the screen lights the " + n); }
      check(d[5][0].c[0] > 5 * d[5][0].c[2] && d[5][1].c[2] > 3 * d[5][1].c[0], "each side has the color of what is next to it"); auto left = [&](int i) { const double r = d[5][i].c[0] / d[2][i].c[0], b = d[5][i].c[2] / d[4][i].c[2]; return r / (r + b); }; LOGT("of the light on them, the left wall gets %.0f%% from the left half and the right wall %.0f%%", left(4) * 100, left(5) * 100); check(left(4) > .5 && left(5) < .45, "both walls are lit from their own side"); }
    // the reflection of the room is on the glass, over whatever the screen shows, and the cabinet is over both
    { auto a = tv(black, W, H, 60); g_crtParts = CRT_SCREEN | CRT_FRAME; auto b = tv(black, W, H, 60); g_crtParts = CRT_ALL; auto win = area(a, W, 1300, 200, 60, 100), mid = area(a, W, 900, 600, 100, 100), none = area(b, W, 1300, 200, 60, 100), rim = area(a, W, 268, 420, 16, 240) - area(b, W, 268, 420, 16, 240); LOGT("a black screen: %.4f where the window is reflected, %.4f elsewhere, %.4f without the glass", win.l(), mid.l(), none.l()); check(win.l() > mid.l() * 1.5 && none.l() < .002 && fabs(rim.l()) < .002, "the reflections belong to the glass"); }
    // a hard cut from black to white: nothing around the screen may jump or flicker
    { tv(black, W, H, 90); double was[2] = {}, step[2] = {}, end[2] = {}; std::vector<double> v[2]; const int S2[2] = { 0, 5 }; for (int i = 0; i < 60; i++) { auto o = tv(white, W, H, 1); for (int k = 0; k < 2; k++) v[k].push_back(area(o, W, SP[S2[k]].x, SP[S2[k]].y, SP[S2[k]].w, SP[S2[k]].h).l()); } bool up = true; for (int k = 0; k < 2; k++) { end[k] = v[k].back() - v[k][0]; was[k] = v[k][0]; for (double x : v[k]) { up &= x > was[k] - .004; step[k] = std::max(step[k], (x - was[k]) / end[k]); was[k] = x; } }
      double lo[2] = { 9, 9 }, hi_[2] = {}; for (int i = 0; i < 60; i++) { auto o = tv(i & 1 ? white : black, W, H, 1); if (i > 40) for (int k = 0; k < 2; k++) { double x = area(o, W, SP[S2[k]].x, SP[S2[k]].y, SP[S2[k]].w, SP[S2[k]].h).l(); lo[k] = std::min(lo[k], x); hi_[k] = std::max(hi_[k], x); } } LOGT("a hard cut: the bezel follows in steps of at most %.0f%%, the wall %.0f%%. A picture that flashes 30 times a second moves them by %.1f%% and %.1f%% of that", step[0] * 100, step[1] * 100, (hi_[0] - lo[0]) / end[0] * 100, (hi_[1] - lo[1]) / end[1] * 100); check(up && step[0] < .5 && step[1] < .3 && (hi_[1] - lo[1]) / end[1] < .2, "the light around the screen is smooth"); }
    { const long long l0 = C.lights, b0 = C.bakes; for (int i = 0; i < 240; i++) { g_crtNow += 1 / 240.; vkrShot(desk.data(), W, H); } LOGT("240 pictures in one second: the light was worked out %d times, the cabinet %d times", (int)(C.lights - l0), (int)(C.bakes - b0)); check(C.lights - l0 <= 81 && C.lights - l0 >= 40 && C.bakes == b0, "no needless work on the light"); }
    // HDR: the same picture in linear light, where 1 is 80 nits
    { auto sdr = tv(desk, W, H, 60); const VkFormat old = V.fmt; const HdrInfo oi = V.hdr; V.hdr.on = true; V.hdr.white = 200; V.hdr.peak = 1000; vkrFormat(VK_FORMAT_R16G16B16A16_SFLOAT); std::vector<uint16_t> h; auto px = [&](size_t i, int c) { return (double)halfOf(h[i * 4 + c]); };
      g_crt = false; vkrShot(desk.data(), SW, SH, &h); double worst = 0; for (size_t i = 0; i < desk.size(); i++) for (int c = 0; c < 3; c++) worst = std::max(worst, fabs(px(i, c) - 2.5 * lum((desk[i] >> (16 - c * 8) & 255) * 0x10101))); g_crt = true; check(worst < .01, "flat HDR: the white of the desktop is the white of Windows"); C.held = false; for (int i = 0; i < 60; i++) { g_crtNow += 1 / 60.; vkrShot(desk.data(), W, H, &h); }
      double top = 0, low = 0, diff = 0, bright = 0; bool fine = true; for (size_t i = 0; i < sdr.size(); i++) for (int c = 0; c < 3; c++) { const double a = px(i, c), s = lum((sdr[i] >> (16 - c * 8) & 255) * 0x10101); fine &= a < 1000; top = std::max(top, a); low = std::min(low, a); bright += a > 2.5; if (s < .7) diff += fabs(a / 2.5 - s) / sdr.size() / 3; } LOGT("HDR with white at 200 nits: brightest %.0f nits, lowest %.4f, %.3f%% above white, differs from SDR by %.4f; flat is off by %.4f", top * 80, low, bright / sdr.size() / 3 * 100, diff, worst); check(fine && low >= 0 && top > 2.5 && top <= 12.6 && diff < .01, "HDR shows the same picture, with more room at the top"); V.hdr = oi; vkrFormat(old); C.held = false; }
    // what it costs
    { static const u32 Z[3][2] = { { 1280, 960 }, { 1920, 1080 }, { 3840, 2160 } }; static const char* const QN[] = { "", "low", "medium", "high" }; for (int z = 0; z < 3; z++) { double all[4] = {}; for (int q = 1; q < 4; q++) { g_crtQual = q; tv(desk, 640, 480, 2); tv(desk, Z[z][0], Z[z][1], 2); const double bake = C.ms[CM_BAKE]; double ms[CM_N] = {}; Px o; for (int i = 0; i < 40; i++) { o = tv(desk, Z[z][0], Z[z][1], 1); if (i >= 10) for (int k = 0; k < CM_N; k++) ms[k] += C.ms[k] / 30; } str s; for (int k = 1; k < CM_N; k++) { char b[64]; snprintf(b, sizeof b, ", %s %.2f", CM_NAME[k], ms[k]); s += b; all[q] += ms[k]; } LOGT("%4d x %4d %-6s %.2f ms on the graphics card%s; once: %.1f", Z[z][0], Z[z][1], QN[q], all[q], s.c_str(), bake); if (z == 1) savePart((str("quality_") + QN[q]).c_str(), o, W, 240, 640, 480, 400, 3); } if (V.tick > 0) check(all[1] < all[3] && all[3] < 6, "low is cheaper than high, and high is affordable"); } }
    g_crtQual = 3; g_crtCable = true;
}
// The hard cases: very dark, very bright, very colorful, very contrasty, very fast, and windows of odd shapes
static void sceneTests(const Px& desk, const Px& white, const Px& black) {
    const u32 W = 1920, H = 1080; g_crt = true; { auto o = vkrShot(white.data(), W, H); check(area(o, W, 80, 300, 100, 100).l() > .01, "the television is on for the scenes"); } auto make = [](auto f) { Px p((size_t)SW * SH); for (int y = 0; y < SH; y++) for (int x = 0; x < SW; x++) p[(size_t)y * SW + x] = f(x, y); return p; }; auto hue = [](float h, float v, float s) { u32 c = 0; for (int i = 0; i < 3; i++) { float a = fabsf(fmodf(h * 6 + (i == 0 ? 0.f : i == 1 ? 4.f : 2.f), 6.f) - 3) - 1; c = c << 8 | (u32)(255 * v * (1 - s + s * clampv(a, 0.f, 1.f))); } return c; };
    struct Scene { const char* n; Px p; }; std::vector<Scene> S; Rng r(5); Px stars = black; for (int i = 0; i < 260; i++) stars[(size_t)(r.i(SH)) * SW + r.i(SW)] = 0x010101 * (60 + r.i(196)); for (int y = 520; y < SH; y++) for (int x = 0; x < SW; x++) if (y > 640 + 60 * sinf(x * .011f)) stars[(size_t)y * SW + x] = 0x06080C;
    S.push_back({ "dark", stars }); S.push_back({ "bright", make([](int x, int y) { return y % 24 > 9 && y % 24 < 17 && x % 220 < 180 && (x / 4 + y / 24) % 3 == 0 ? 0x303030u : 0xFFFFFFu; }) });
    S.push_back({ "color", make([&](int x, int y) { return hue(x / (float)SW, y < SH / 2 ? 1.f : 1 - (y - SH / 2) / (float)(SH / 2), y < SH / 2 ? y / (float)(SH / 2) : 1.f); }) });
    S.push_back({ "contrast", make([](int x, int y) { return x < 340 ? ((x / 32 + y / 32) & 1 ? 0xFFFFFFu : 0u) : x < 680 ? (x > 420 && x < 600 && y > 250 && y < 500 ? 0xFFFFFFu : 0u) : y < 256 ? (x & 1 ? 0xFFFFFFu : 0u) : y < 512 ? (y & 1 ? 0xFFFFFFu : 0u) : ((x ^ y) & 1 ? 0xFFFFFFu : 0u); }) });
    S.push_back({ "ramp", make([](int x, int y) { u32 g = y < SH / 2 ? x / 4 : x / 32; return g * 0x10101; }) }); S.push_back({ "patches", make([&](int x, int y) { static const u32 C[] = { 0xFF0000, 0x00FF00, 0x0000FF, 0xFFFF00, 0x00FFFF, 0xFF00FF, 0xFFFFFF, 0x000000 }; return C[(x * 6 / SW + y * 4 / SH * 3) % 8]; }) });
    for (auto& s : S) { C.held = false; auto o = tv(s.p, W, H, 40); const str n = str("scene_") + s.n; savePart(n.c_str(), o, W, 0, 0, W, H, 1); savePart((n + "_tl").c_str(), o, W, 230, 0, 400, 260, 3); savePart((n + "_tr").c_str(), o, W, 1340, 0, 400, 260, 3); savePart((n + "_br").c_str(), o, W, 1500, 860, 420, 220, 3); savePart((n + "_mid").c_str(), o, W, 860, 440, 200, 130, 6); }
    // nothing may be infinite, not a number or below black, and no single dot of the cabinet may sparkle
    { const VkFormat old = V.fmt; const HdrInfo oi = V.hdr; V.hdr.on = true; V.hdr.white = 80; V.hdr.peak = 1000; vkrFormat(VK_FORMAT_R16G16B16A16_SFLOAT); std::vector<uint16_t> h; for (auto& s : S) { for (int i = 0; i < 20; i++) { g_crtNow += 1 / 60.; vkrShot(s.p.data(), W, H, &h); } float top = 0, low = 0; bool nan = false; auto L = [&](int x, int y) { const uint16_t* q = &h[((size_t)y * W + x) * 4]; return halfOf(q[0]) + halfOf(q[1]) + halfOf(q[2]); }; int hot = 0, hx = 0, hy = 0; for (int y = 1; y < (int)H - 1; y++) for (int x = 1; x < (int)W - 1; x++) { const uint16_t* q = &h[((size_t)y * W + x) * 4]; for (int c = 0; c < 3; c++) { const float a = halfOf(q[c]); nan |= a >= 1e8f || a <= -1e8f; top = std::max(top, a); low = std::min(low, a); } if (x < 262 || x > 1660) { const float a = L(x, y), b = std::max({ L(x - 1, y), L(x + 1, y), L(x, y - 1), L(x, y + 1) }); if (a > b * 1.6f + .06f) { hot++; hx = x; hy = y; } } } LOGT("scene %-8s brightest %.2f, darkest %.4f, %d sparkling dots (%d, %d)", s.n, top, low, hot, hx, hy); check(!nan && low >= 0, str("numbers of the scene ") + s.n); check(hot < 60, str("sparkles in ") + s.n); } V.hdr = oi; vkrFormat(old); C.held = false; }
    // large, soft patterns that are not in the picture: a gray field, averaged over 24 x 24 dots, may only change slowly
    { static const u32 Z[][2] = { { 1280, 960 }, { 1366, 768 }, { 1600, 900 }, { 1920, 1080 }, { 2560, 1440 }, { 3440, 1440 }, { 1001, 701 }, { 640, 480 }, { 400, 300 }, { 1080, 1920 } }; g_crtCable = false; for (auto& z : Z) { const int w = z[0], h = z[1]; str s; double most = 0; for (int m = 0; m < 3; m++) { g_crtMask = m; for (u32 g : { 0x30u, 0x90u, 0xFFu }) { auto o = tv(Px((size_t)SW * SH, g * 0x10101), w, h, 12); float ox, oy, pw, ph; fitPicture(w, h, ox, oy, pw, ph); const int B = 24, nx = (int)(pw * .8f) / B, ny = (int)(ph * .28f) / B, x0 = (int)(ox + pw * .1f), y0 = (int)(oy + ph * .36f); double worst = 0; std::vector<double> a((size_t)nx * ny); for (int j = 0; j < ny; j++) for (int i = 0; i < nx; i++) { a[j * nx + i] = area(o, w, x0 + i * B, y0 + j * B, B, B).l(); if (i) worst = std::max(worst, fabs(a[j * nx + i] / a[j * nx + i - 1] - 1)); if (j) worst = std::max(worst, fabs(a[j * nx + i] / a[(j - 1) * nx + i] - 1)); } char b[24]; snprintf(b, sizeof b, " %.1f", worst * 100); s += b; most = std::max(most, worst); if (m == 1 && g == 0x90 && (w == 1366 || h == 1920 || w == 400)) savePart(("size_" + num(w)).c_str(), tv(desk, w, h), w, 0, 0, w, h, 1); } } LOGT("%d x %d: steps in a gray field in percent, dots, stripes, slots:%s", w, h, s.c_str()); check(most < .06, "false patterns at " + num(w) + " x " + num(h)); } g_crtMask = 1; g_crtCable = true; }
    // fast cuts between all of them: what is left of the bright one in the dark one, and what the room does meanwhile
    { tv(white, W, H, 60); str s; for (int i = 0; i < 8; i++) { auto o = tv(stars, W, H, 1); if (i == 0) { savePart("button", o, W, 1710, 830, 130, 110, 8); auto big = tv(desk, 3840, 2160, 60); savePart("led_4k", big, 3840, 3470, 1770, 150, 120, 8); auto low = tv(desk, 1676, 1257, 60); savePart("led_window", low, 1676, 1440, 1177, 120, 80, 8); tv(white, W, H, 60); } if (i == 2) { const Rgb q = area(o, W, 860, 440, 200, 130); check(q.c[1] < 1.35 * std::max(q.c[0], q.c[2]), "the dark after a white picture is not green"); } if (i == 2) savePart("cut_3", o, W, 0, 0, W, H, 1); char b[40]; snprintf(b, sizeof b, " %.4f", area(o, W, 860, 440, 200, 130).l()); s += b; } LOGT("a cut from white to dark, the middle of the screen in the next pictures:%s", s.c_str()); double last = 0, step = 0; for (int i = 0; i < 90; i++) { auto o = tv(S[(i / 3) % S.size()].p, W, H, 1); const double a = area(o, W, 1862, 700, 50, 250).l(); if (i > 6) step = std::max(step, fabs(a / last - 1)); last = a; } LOGT("20 cuts a second: the wall changes by at most %.1f%% from picture to picture", step * 100); check(step < .06, "the room stays calm"); }
}
// Where on the desktop does the mouse think it is, when it points at a dot that lights up in the window?
static void mouseTest(u32 W, u32 H, const str& where) {
    const Px black((size_t)SW * SH, 0);
    for (int k = 0; k < 5; k++) {
        const int dx = (k == 0 ? 512 : k & 1 ? 40 : 980) * SW / 1024, dy = (k == 0 ? 384 : k < 3 ? 30 : 735) * SH / 768;
        Px dot = black;
        for (int y = -2; y <= 2; y++) for (int x = -2; x <= 2; x++) dot[(size_t)(dy + y) * SW + dx + x] = 0xFFFFFF;
        C.held = false; const auto on = tv(dot, W, H, 1);
        C.held = false; const auto off = tv(black, W, H, 1);
        double sx = 0, sy = 0, sum = 0;
        for (u32 y = 0; y < H; y++) for (u32 x = 0; x < W; x++) {
            const double l = lum(on[(size_t)y * W + x]) - lum(off[(size_t)y * W + x]);
            if (l > .1) { sx += l * x; sy += l * y; sum += l; }
        }
        int x = (int)(sx / std::max(sum, 1e-9) + .5), y = (int)(sy / std::max(sum, 1e-9) + .5);
        toPic((float)W, (float)H, x, y);
        check(sum > 0 && abs(x - dx) <= 2 && abs(y - dy) <= 2, "the mouse is where it looks at " + where + ": " + num(x) + " " + num(y) + " and not " + num(dx) + " " + num(dy));
    }
}
// Every setting of the television at both ends: it must do something, stay a picture, and bake only when it has to.
// test_results\settings_1.png and _2.png show them in the order of the table, lowest and highest next to each other.
static void settingsTest(const Px& desk, const Px& white) {
    const u32 W = 1280, H = 960; const int TW = 240, TH = 180, COLS = 8, ROWS = 6;
    const VkFormat oldFormat = V.fmt; const HdrInfo oldHdr = V.hdr;
    V.hdr.on = true; V.hdr.white = 80; V.hdr.peak = 1000; vkrFormat(VK_FORMAT_R16G16B16A16_SFLOAT);
    TV = TvParams();

    // the same moment and the same chance every time, just after a white picture, so that only the setting can make a difference.
    // The left side is black: that is where the last faint glow can be seen
    std::vector<uint16_t> h;
    Px after = desk;
    for (int y = 0; y < SH; y++) for (int x = 0; x < 200; x++) after[(size_t)y * SW + x] = y < 12 && x & 16 ? 0xFFFFFF : 0;   // and stripes in the first lines, to see them bend
    auto look = [&] {
        g_crtNow = 200; C.held = false; C.rng = Rng(9797);
        for (int i = 0; i < 7; i++) { g_crtNow += 1 / 60.; vkrShot(i < 3 ? white.data() : after.data(), W, H, &h); }
        std::vector<float> o((size_t)W * H * 3);
        for (size_t i = 0; i < (size_t)W * H; i++) for (int c = 0; c < 3; c++) o[i * 3 + c] = halfOf(h[i * 4 + c]);
        return o;
    };
    std::vector<Px> sheet(2, Px((size_t)TW * COLS * TH * ROWS, 0));
    auto paste = [&](const std::vector<float>& a, int n) {
        Px& s = sheet[n / (COLS * ROWS)]; n %= COLS * ROWS;
        const int f = W / TW;                              // 5.3 rounded down: the edges are cut off a little
        for (int y = 0; y < TH; y++) for (int x = 0; x < TW; x++) {
            u32 q = 0;
            for (int c = 0; c < 3; c++) {
                float v = 0;
                for (int j = 0; j < f; j++) for (int i = 0; i < f; i++) v += a[((size_t)(y * f + j + 30) * W + x * f + i + 40) * 3 + c] / (f * f);
                q = q << 8 | (u32)(255 * powf(sat(v), 1 / 2.2f) + .5f);
            }
            s[(size_t)(n / COLS * TH + y) * TW * COLS + n % COLS * TW + x] = q;
        }
    };
    const auto normal = look();
    check(look() == normal, "the same moment gives the same picture");
    int n = 0; str line;
    for (auto& p : TV_LIST) for (int end = 0; end < 2; end++, n++) {
        const float v = end ? p.high : p.low;
        if (C.bakedFor != crtBakeKey()) look();             // the setting before this one was baked: back to the normal pictures first
        const long long bakes = C.bakes;
        p.value() = v;
        const auto a = look();
        double diff = 0; bool fine = true;
        for (size_t i = 0; i < a.size(); i++) { fine &= a[i] >= 0 && a[i] < 1e8f; diff += fabsf(a[i] - normal[i]) / a.size(); }
        char b[96]; snprintf(b, sizeof b, "  %s %s %.5f", p.name, end ? "high" : "low", diff); line += b;
        if (n % 6 == 5 || n == TV_COUNT * 2 - 1) { LOGT("changes:%s", line.c_str()); line.clear(); }
        const bool same = v == p.normal;
        check(fine, str("a real picture with ") + p.name + (end ? " high" : " low"));
        check(same ? diff == 0 : diff > 1e-6, str(p.name) + " does something");
        check((C.bakes > bakes) == (p.kind != LIVE && !(same && end == 0)) || same, str(p.name) + " bakes only when it has to");
        paste(a, n);
        p.value() = p.normal;
    }
    check(look() == normal, "everything back to normal is normal");
    for (int all = 0; all < 2; all++) {                    // all of them at once
        for (auto& p : TV_LIST) p.value() = p.kind == SWITCH ? 1 : all ? p.high : p.low;
        bool fine = true;
        for (float a : look()) fine &= a >= 0 && a < 1e8f;
        check(fine, "a real picture with everything at its limit");
    }
    TV = TvParams(); V.hdr = oldHdr; vkrFormat(oldFormat); C.held = false;
    for (int i = 0; i < 2; i++) writePng(i ? L"test_results\\settings_2.png" : L"test_results\\settings_1.png", sheet[i].data(), TW * COLS, TH * ROWS);

    // three televisions somebody could make with it
    { TV.yellowing = 1.6f; TV.scratches = 3; TV.dust = 1.2f; TV.dirt = .6f; TV.smears = 1.5f; TV.noise = .03f; TV.ghost = .06f; savePart("set_attic", tv(desk, 1920, 1080), 1920, 0, 0, 1920, 1080, 1);
      TV = TvParams(); TV.lamp = 0; TV.window = .1f; TV.exposure = 1.2f; savePart("set_night", tv(desk, 1920, 1080), 1920, 0, 0, 1920, 1080, 1);
      TV = TvParams(); TV.tube_radius = 25; TV.corner_radius = .015f; TV.glass_reflection = .2f; TV.yellowing = TV.dust = TV.scratches = TV.dirt = 0; TV.smears = 0; savePart("set_new", tv(desk, 1920, 1080), 1920, 0, 0, 1920, 1080, 1); TV = TvParams();
      savePart("set_normal", tv(desk, 1920, 1080), 1920, 0, 0, 1920, 1080, 1); }
    for (float r : { 4.f, 30.f }) { TV.tube_radius = r; mouseTest(1280, 960, "radius " + num((int)r)); }
    TV = TvParams();

    // tv.txt
    TvParams a; int k = 0;
    for (auto& p : TV_LIST) if (++k % 3) p.value(a) = p.kind == SWITCH ? 0 : strtof(tvNumber(p, p.low + (p.high - p.low) * .37f).c_str(), nullptr);
    const TvParams b = tvRead(tvWrite(a)), d = tvRead(tvWrite(TvParams())), normals;
    check(!memcmp(&a, &b, sizeof a), "tv.txt brings every setting back");
    check(!memcmp(&d, &normals, sizeof d), "a fresh tv.txt is normal");
    const TvParams odd = tvRead("noise = 0,02\r\n ghost=99 (what)\nlamp = -3\nbloom = nan\nwobble = much\nturbo = 1\n# yoke = 0.02\nshow_glass = 0");
    check(fabsf(odd.noise - .02f) < 1e-6f && odd.ghost == .10f && odd.lamp == 0 && odd.bloom == 0 && odd.wobble == normals.wobble && odd.yoke == normals.yoke && odd.show_glass == 0, "tv.txt with mistakes in it");
    const std::wstring path = L"test_results\\tv.txt";
    DeleteFileW(path.c_str());
    tvOpen(path); check(g_tvFile.stamp.dwLowDateTime != 0, "tv.txt is made at the first start");
    Sleep(30); { const str s = "lamp = 0.5\n"; writeFile(path, std::vector<u8>(s.begin(), s.end())); }
    tvWatch(1e9); check(TV.lamp == .5f, "a change of tv.txt is seen at once");
    TV = TvParams(); tvSave(); g_tvFile.path.clear();
}
// The window with the sliders, used with the mouse
static void tubeWindowTest() {
    for (auto& w : WINS) w->dead = true;
    frames(2);
    TubeWin* t = showW<TubeWin>(); t->x = 200; t->y = 120; frames(2);
    auto mouse = [](int x, int y, bool down) { IN_.press = down && !IN_.down; IN_.down = down; IN_.mx = x; IN_.my = y; frames(1); };
    const int x0 = t->x + 4 + TubeWin::LIST + 20 + 178, y0 = t->y + 24 + 10 + 14;
    for (int g = 0; g < TG_N; g++) {
        mouse(t->x + 40, t->y + 24 + 8 + 4 + g * 20 + 10, true); mouse(t->x + 40, t->y + 46 + g * 20, false);
        check(t->group == g, str("the page ") + TV_GROUPS[g]);
        int rows = 0; for (auto& p : TV_LIST) rows += p.group == g;
        check(rows > 0 && 10 + rows * TubeWin::ROW <= t->h - 28 - 58, str("everything fits on the page ") + TV_GROUPS[g]);
        for (auto& p : TV_LIST) {
            check(textW(UIB(), p.label) < 174, str("the label fits: ") + p.label);
            check(textW(UI(), p.what) + 8 < t->w - 36, str("the explanation fits: ") + p.name);
        }
        mouse(x0 - 60, y0, false); shot(("tube_" + num(g)).c_str());
    }
    t->group = TG_CABLE; mouse(x0 + 5, y0, false);
    mouse(x0 + 60, y0, true); mouse(x0 + 400, y0 + 200, true); check(TV.noise == .040f, "a slider goes to its end and no further");
    mouse(x0 + 80, y0, true); mouse(x0 + 80, y0, false); check(TV.noise > .015f && TV.noise < .025f, "a slider follows the mouse");
    mouse(x0 - 60, y0, false); IN_.rpress = true; frames(1); check(TV.noise == TvParams().noise, "a right click makes it normal");
    TV.ghost = .1f; TV.lamp = 0; t->reset(TG_CABLE); check(TV.ghost == TvParams().ghost && TV.lamp == 0, "one page back to normal");
    t->reset(-1); check(TV.lamp == 1, "everything back to normal");
    t->dead = true; frames(2);
}
// ------------------------------------------------------------------ the three sizes of the desktop
static void setRes(int r) { GS.res = r; frames(3); }
static str modeName(int r) { return num(MODES[r].w); }
// Everything that opens has to fit, or the monitor has to switch to a size where it does. Pictures: res_640_*.png and so on
static void deskSizes() {
    auto shut = [] { for (auto& w : WINS) w->dead = true; MENU.open = false; frames(3); };
    auto inside = [](const str& what) {
        for (auto& w : WINS) if (!w->mini && !w->dead)
            check(w->x >= 0 && w->y >= 0 && w->x + w->w <= SW && w->y + w->h <= SH - BAR, what + ", \"" + w->title + "\" is on the screen at " + num(SW));
    };
    const int was = GS.res; const bool online = g_online; g_online = true;
    for (int r = 0; r < NMODE; r++) {
        shut(); setRes(r); bnQuiet(); const str n = "res_" + modeName(r) + "_"; auto pic = [&](const char* s) { shot((n + s).c_str()); };
        check(SW == MODES[r].w && SH == MODES[r].h && (int)g_scr.size() == SW * SH, "the desktop is " + modeName(r) + " wide");
        IN_.mx = SW / 2; IN_.my = SH / 2; pic("desk");
        IN_.mx = 30; IN_.my = SH - 14; IN_.press = true; frames(1); check(MENU.open && MENU.y >= 0 && MENU.y + MENU.h <= SH - BAR, "the DOORS menu fits at " + num(SW)); IN_.mx = 80; IN_.my = SH - BAR - 60; pic("doors"); shut();
        browse("www.yeehaw.com"); frames(2); inside("the Navigator"); pic("nav");
        for (const char* u : { "www.forumz.net/t/30", "www.ggeocities.com", "www.shareware-barn.com", "home.compuswerve.net/~starla97" }) { findW<Nav>()->go(u); str f = u; f = f.substr(f.find('.') + 1, 5); pic(f.c_str()); } shut();
        for (int t = 0; t < 3; t++) { showW<DisplayWin>()->tab = t; frames(2); inside("Display"); check(SW == MODES[r].w, "Display needs no larger screen"); pic(("display" + num(t)).c_str()); } shut();
        showW<TubeWin>(); frames(2); inside("the sliders"); showW<MouseWin>(); frames(2); inside("Mouse"); pic("mouse"); shut();
        showW<ChatWin>(); frames(2); inside("Chat"); pic("chat"); showW<MailWin>(); showW<PageWin>(); showW<FilesWin>(); showW<NoteWin>(); showW<SetWin>(); frames(2); inside("a program"); pic("many"); check(SW == MODES[r].w, "no program needs a larger screen"); shut();
        for (int i = 0; i < 6; i++) { openW(new AdWin); openW(new ImWin); } frames(2); inside("a message"); shut();
        // the games: where one is too large for the desktop, the monitor switches, and back when it is closed or put away
        const char* const G[] = { "Apple Eater", "Minefinder", "Spider Solitaire", "Plomp Season", "shareware" };
        for (int g = 0; g < 5; g++) {
            if (g < 4) { for (auto& i : icons()) if (!strcmp(i.s, G[g])) i.f(); } else openW(new GameWin(gameOf("super_frog_world.exe")));
            frames(4); if (g == 1) { findW<MineWin>()->size(2); frames(3); } inside(G[g]); if (g > 1) check(SW >= 800, str(G[g]) + " gets a screen it fits on"); if (g == 1 || g == 2) pic(g == 1 ? "mine" : "spider");
            Win* w = nullptr; for (auto& q : WINS) if (!q->mini) w = q.get(); if (w && g > 1) { w->mini = true; frames(3); check(SW == MODES[r].w, str(G[g]) + " put away: the desktop is as before"); w->mini = false; frames(3); inside(G[g]); }
            if (g == 1) findW<MineWin>()->size(0); shut(); check(SW == MODES[r].w, str("back to normal after ") + G[g]);
        }
        Nav* v = showW<Nav>(); frames(2); v->old = { v->x, v->y, v->w, v->h }; v->maxed = true; fitWin(v); setRes((r + 1) % NMODE); check(v->w == SW && v->h == SH - BAR, "a full window stays full"); setRes(r); shut();
        const double boot = g_boot; g_boot = g_now - 2900; T_ += 1; desktop(T_); writePng(L"test_results\\" + widen(n + "bios") + L".png", g_scr.data(), SW, SH); g_boot = g_now - 4000; T_ += 1; desktop(T_); writePng(L"test_results\\" + widen(n + "boot") + L".png", g_scr.data(), SW, SH); g_boot = boot; frames(1);
        infect(5); frames(40); pic("virus"); VIR.kind = 0; bnQuiet(); frames(2);
    }
    g_online = online; setRes(was); shut();
}
// What a gray field looks like next to the dots of the desktop: the light of every window dot in the middle, sorted by where in its group it lies.
// Brightness has to be highest on the middle of the row; red, green and blue on the middle of the first, second and last third of the column
static void lockTest(int w, int h, int res) {
    const Px o = tv(Px((size_t)SW * SH, 0x909090), w, h, 12); float ox, oy, pw, ph; fitPicture(w, h, ox, oy, pw, ph);
    const int share = crtShare(ph / SH); double c[3] = {}, s[3] = {}, lc = 0, ls = 0, all[3] = {};
    for (int y = h / 2 - h / 4; y < h / 2 + h / 4; y++) for (int x = w / 2 - h / 4; x < w / 2 + h / 4; x++) {
        float a, b; onPic(w, h, x, y, a, b); const double u = (a * .5 + .5) * SW / share, v = (b * .5 + .5) * SH / share; const u32 q = o[(size_t)y * w + x]; double l = 0;
        const double side = g_crtMask == 0 && (int)floor(v) & 1 ? -1 : 1;      // the dots of every other row are moved by half a group
        for (int k = 0; k < 3; k++) { const double e = lum((q >> (16 - k * 8) & 255) * 0x10101); all[k] += e; l += e / 3; c[k] += e * side * cos(u * 2 * PI_); s[k] += e * side * sin(u * 2 * PI_); }
        lc += l * cos(v * 2 * PI_); ls += l * sin(v * 2 * PI_);
    }
    auto place = [](double co, double si) { double a = atan2(si, co) / (2 * PI_); return a < 0 ? a + 1 : a; }; double at[4], deep = hypot(lc, ls) * 2 / ((all[0] + all[1] + all[2]) / 3), tint = 9;
    for (int k = 0; k < 3; k++) { at[k] = place(c[k], s[k]); tint = std::min(tint, hypot(c[k], s[k]) * 2 / all[k]); } at[3] = place(lc, ls);
    LOGT("%4d x %4d, desktop %4d, mask %d: %.2f window dots for a dot of the desktop, %d share a line and a group; red at %.2f, green %.2f, blue %.2f of the column, %.0f%% deep; lines at %.2f of the row, %.0f%% deep", w, h, MODES[res].w, g_crtMask, ph / SH, share, at[0], at[1], at[2], tint * 100, at[3], deep * 100);
    const str n = " at " + num(w) + " x " + num(h) + ", desktop " + num(SW) + ", mask " + num(g_crtMask); for (int k = 0; k < 3; k++) check(fabs(at[k] - (k + .5) / 3) < .05, "the colors sit on the dots of the desktop" + n);
    check(fabs(at[3] - .5) < .04 && deep > .03, "the lines sit on the rows of the desktop" + n); check(tint > .1, "the mask can be seen" + n);
}
// A picture of the desktop with a pointer on it, the way the game does it
static Px withPointer(Px p, int kind, int x, int y) {
    Surf s = { p.data(), SW, SH, { 0, 0, SW, SH } }, *const o = SF; const int was = g_cursor;
    SF = &s; g_cursor = kind; curShow(x, y, false); g_cursor = was; SF = o;
    return p;
}
// The pointer: can it be outside the picture after intoPic(), and does one that is inside stay where it is
static void holdTest(int w, int h) {
    int out = 0, moved = 0, n = 0; double far_ = 0; float ox, oy, sw, sh; fitPicture(w, h, ox, oy, sw, sh);
    for (int y = 0; y < h; y += 7) for (int x = 0; x < w; x += 7) { int a = x, b = y; const bool in = inPic(w, h, x, y); intoPic(w, h, a, b); n++; out += !inPic(w, h, a, b); if (in) moved += a != x || b != y; else if (x >= ox && y >= oy && x < ox + sw && y < oy + sh) far_ = std::max(far_, (double)hypot(a - x, b - y)); }
    LOGT("pointer in %d x %d, radius %.1f: %d of %d places were still outside, %d moved without need, the round corners push it by up to %.0f dots", w, h, TV.tube_radius, out, n, moved, far_);
    check(!out && !moved, "the pointer stays on the glass at " + num(w) + " x " + num(h));
}
// The clock of the desktop, and the light in the room that goes with it. Pictures: day_03.png and so on
static void dayTest() {
    for (auto& w : WINS) w->dead = true; frames(2); check(g_clockShift == 0 && osSeconds() == g_clockFixed, "the clock starts with the real time");
    auto click = [](int x, int y) { IN_.mx = x; IN_.my = y; IN_.press = IN_.down = true; frames(1); IN_.down = false; frames(1); };
    click(SW - 40, SH - 14); frames(1); ClockWin* c = findW<ClockWin>(); check(c != nullptr, "a click on the time opens the clock"); if (!c) return; const int x = c->x + 4, y = c->y + 24; bnQuiet(); shot("clock"); crop("clock_big", c->x, c->y, c->w, c->h, 2);
    click(x + 158 + 60 + 116 + 10, y + 54 + 11); check(osSeconds() / 60 == 20 * 60 + 42 && fabsf(g_crtHour - 20.7f) < .01f, "one hour later, on the wall too"); click(x + 158 + 60 + 10, y + 82 + 11); check(osSeconds() / 60 == 20 * 60 + 41, "one minute earlier");
    for (int i = 0; i < 4; i++) click(x + 158 + 60 + 116 + 10, y + 54 + 11); check(osSeconds() / 3600 == 0, "after 11 PM comes 12 AM");
    IN_.mx = x + 100; IN_.my = y + 170; IN_.press = IN_.down = true; frames(1); IN_.mx = x + 14 + 182; IN_.down = true; frames(1); const int noon = osSeconds(); IN_.mx = x + 900; frames(1); const int late = osSeconds(); IN_.mx = x - 900; frames(1); const int early = osSeconds(); IN_.down = false; frames(1); check(abs(noon - 43200) < 900 && late / 3600 == 23 && early / 60 < 5, "the day can be pulled from one end to the other");
    { const int keep = g_clockShift; std::wstring od = g_dir; const State a = GS; g_dir = L"test_results"; g_quiet = false; g_saveNow = true; saveState(); g_quiet = true; g_clockShift = 0; loadState(); g_dir = od; g_saveNow = false; check(g_clockShift == keep, "the time that was set is remembered"); GS = a; }
    click(x + 158 + 40, y + 116 + 12); check(g_clockShift == 0, "back to the real time"); c->dead = true; frames(2);
    browse("www.yeehaw.com"); frames(4); struct Seen { double all, red; } s[24] = {}; g_crtCable = false; const int W = 1707, H = 960; const int hours[] = { 3, 6, 7, 9, 13, 16, 18, 20, 23 };
    for (int h : hours) { osSetTime(h * 3600); frames(2); const Px o = tv(g_scr, W, H, 60); savePart(("day_" + str(h < 10 ? "0" : "") + num(h)).c_str(), o, W, 0, 0, W, H, 1); if (h == 13 || h == 18) savePart(("day_corner_" + num(h)).c_str(), o, W, 1340, 0, 320, 180, 4); const Rgb a = area(o, W, 1520, 720, 100, 24), g = area(o, W, 700, 300, 100, 100); s[h] = { a.l(), a.c[0] / std::max(1e-4, (double)a.c[2]) }; LOGT("%2d:00  cabinet %.3f, red over blue %.2f, screen %.3f, %s", h, a.l(), s[h].red, g.l(), dayNow().lamp ? "lamp on" : "lamp off"); }
    check(s[13].all > s[20].all && s[20].all > s[3].all * 2, "noon is brighter than the evening, and the evening than the night"); check(s[18].red > s[13].red * 1.5 && s[3].red < s[20].red, "the evening sun is orange, the night is blue");
    // steps between two pictures while the clock runs
    double worst = 0; int at = 0; float was[3] = {}; for (int m = 0; m <= 1440; m += 3) { const Daylight d = dayAt(m / 60.f); double t = 0; for (int k = 0; k < 3; k++) { if (m) t += fabs(d.sky[k] - was[k]); was[k] = d.sky[k]; } if (t > worst) worst = t, at = m; } LOGT("the light of the window changes by at most %.2f in three minutes, at %d:%02d", worst, at / 60, at % 60); check(worst < .8, "the day has no jumps");
    g_clockShift = 0; frames(2); for (auto& w : WINS) w->dead = true; frames(2); g_crtCable = true;
}
static void modeTests() {
    dayTest();
    // the window of a new start: it fits on the screen, and the whole cabinet fits into it
    for (auto& s : { POINT{ 1366, 728 }, POINT{ 1280, 984 }, POINT{ 1920, 1040 }, POINT{ 2560, 1400 }, POINT{ 3440, 1400 }, POINT{ 3840, 2120 }, POINT{ 1080, 1880 } }) {
        int w, h; startSize(s.x, s.y, true, w, h); CrtMoment f = {}; f.w = (float)w; f.h = (float)h; f.quality = 3; Rng g(1); const CrtMat m = crtMaterial(f, g); LOGT("on a screen with %d x %d the game starts with %d x %d; the cabinet takes %.0f%% of the width", (int)s.x, (int)s.y, w, h, m.cab[0] / m.qual[2] * 100);
        check(w <= s.x - 20 && h <= s.y - 50 && h > 500, "the first window fits on the screen"); check(m.cab[3] == 1 && m.cab[0] > TUBE_ASP + .459f && m.cab[0] < m.qual[2] - .01f, "the whole cabinet is in the first window");
        if (s.x == 1920) { const Px o = tv(g_scr, w, h, 30); savePart("first_window", o, w, 0, 0, w, h, 1); }
    }
    const bool cable = g_crtCable; const int mask = g_crtMask, was = GS.res; static const u32 Z[][2] = { { 1280, 960 }, { 1676, 1257 }, { 1920, 1080 }, { 2560, 1440 }, { 3840, 2160 } };
    for (float r : { 4.f, 5.8f, 30.f }) { TV.tube_radius = r; for (auto& z : Z) holdTest(z[0], z[1]); holdTest(500, 900); g_crt = false; holdTest(1280, 960); g_crt = true; } TV = TvParams();
    for (int r = 0; r < NMODE; r++) {
        for (auto& w : WINS) w->dead = true; setRes(r); browse("www.yeehaw.com"); showW<DisplayWin>()->tab = 2; frames(2); { Win* d = findW<DisplayWin>(); d->x = SW - d->w - 10; d->y = SH - BAR - d->h; } IN_.mx = IN_.my = 5; frames(3); POOL.wait(); frames(2); const Px desk = g_scr;
        g_crt = false; check(vkrShot(desk.data(), SW, SH) == desk, "flat changes nothing at " + num(SW)); g_crt = true; for (auto& z : Z) if (z[0] != 1676) mouseTest(z[0], z[1], num(z[0]) + ", desktop " + num(SW));
        for (int m = 0; m < 3; m++) {
            g_crtMask = m; g_crtCable = false; for (auto& z : Z) lockTest(z[0], z[1], r); g_crtCable = true;
            for (auto& z : Z) { if (z[0] != 2560 && z[0] != 3840 && !(z[0] == 1676 && r == 0)) continue;
                float ox, oy, sw, sh; fitPicture(z[0], z[1], ox, oy, sw, sh); const str n = "tube_" + modeName(r) + "_" + num(m) + "_" + num(z[0]); const int cx = (int)(ox + sw * .20f), cy = (int)(oy + sh * .30f);
                int px = cx, py = cy; toPic(z[0], z[1], px, py); const Px o = tv(withPointer(desk, CU_ARROW, px, py), z[0], z[1]);
                savePart((n + "_zoom").c_str(), o, z[0], cx - 60, cy - 40, 200, 130, 6); if (m == 1) savePart(n.c_str(), o, z[0], 0, 0, z[0], z[1], 1); }
        }
        g_crtMask = mask; g_crtCable = cable;
        // back and forth while pictures are on their way to the monitor
        for (int i = 0; i < 6; i++) { setRes((r + i) % NMODE); g_crt = i != 3; for (int k = 0; k < 3; k++) if (vkrReady()) vkrFrame(g_scr.data()); } vkDeviceWaitIdle(V.dev); g_crt = true;
    }
    for (auto& w : WINS) w->dead = true; setRes(was); g_crtMask = mask; g_crtCable = cable; g_crt = true; g_crtQual = 3;
}
// The power button: where it is, and what the tube does. Pictures: power_off_0100.png = 100 ms after the click
static bool g_onlyPower = false;                           // "power" in obj\autotest
static void buttonTest(int w, int h) {
    const str n = " at " + num(w) + " x " + num(h);
    const Spot s = powerSpot(w, h);
    const int bx = (int)((s.x0 + s.x1) / 2), by = (int)((s.y0 + s.y1) / 2);
    check(s.x1 < w && s.y1 < h && onPower(w, h, bx, by) && !onPower(w, h, bx, by - (int)(s.y1 - s.y0) * 2), "the button can be clicked" + n);
}
// The pointer on the tube: it has to be seen where the hand put it, through the round glass, and nothing of it may lie on the cabinet.
// Pictures: pointer_1707_0.png (the middle) to _4.png, on the real desktop
static void tubePointerTest(const Px& desk, int w, int h, bool pictures) {
    const Px black(desk.size(), 0); const bool cable = g_crtCable; g_crtCable = false;
    float ox, oy, sw, sh; fitPicture(w, h, ox, oy, sw, sh);
    const Px none = tv(black, w, h, 40); const CurImg m = curImg(CU_ARROW, 0, 0, false);
    double worst = 0, ms = 0; int over = 0;
    static const float AT[][2] = { { .5f, .5f }, { 1.1f, .5f }, { -.1f, .3f }, { .4f, 1.1f }, { .93f, .06f } };   // of the picture; outside is the edge
    for (int k = 0; k < 5; k++) {
        int x = (int)(ox + sw * AT[k][0]), y = (int)(oy + sh * AT[k][1]); intoPic(w, h, x, y); const int hx = x, hy = y;
        if (k == 1) x -= (int)(8 * sw / SW); if (k == 3) y -= (int)(10 * sh / SH);   // so that there is something left to see
        toPic(w, h, x, y);
        const double t = nowMs(); const Px p = withPointer(black, CU_ARROW, x, y); ms += nowMs() - t;
        const Px o = tv(p, w, h, 40);
        double sum = 0, sx = 0, sy = 0, wx = 0, wy = 0; int n = 0;   // the middle of the light, seen and wanted
        for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
            const double d = lum(o[(size_t)j * w + i]) - lum(none[(size_t)j * w + i]); if (d < .08) continue;
            bool touches = false; for (int q = 0; q < 9; q++) touches |= inPic(w, h, i - 2 + q % 3 * 2, j - 2 + q / 3 * 2);
            if (!touches) { over++; continue; }
            float a, b; onPic(w, h, i, j, a, b); sum += d; sx += d * (a * .5 + .5) * SW; sy += d * (b * .5 + .5) * SH;
        }
        for (int j = 0; j < CUS; j++) for (int i = 0; i < CUS; i++) if ((m.p[j * CUS + i] & 0xFFFFFF) && x + i - m.hx < SW && y + j - m.hy < SH) { n++; wx += x + i - m.hx + .5; wy += y + j - m.hy + .5; }
        const double off = sum > 0 && n ? hypot(sx / sum - wx / n, sy / sum - wy / n) : 99; worst = std::max(worst, off);
        if (pictures) { g_crtCable = cable; const Px q = tv(withPointer(desk, CU_ARROW, x, y), w, h, 30); savePart(("pointer_" + num(w) + "_" + num(k)).c_str(), q, w, clampv(hx - 70, 0, w - 160), clampv(hy - 50, 0, h - 110), 160, 110, 6); g_crtCable = false; }
    }
    g_crtCable = cable;
    LOGT("pointer on the tube of %d x %d: at most %.2f dots of the desktop beside its place, %d dots of light on the cabinet, painted in %.3f ms", w, h, worst, over, ms / 5);
    check(worst < 1 && !over, "the pointer is on the tube, where the hand put it, at " + num(w) + " x " + num(h));
}
static void powerTest(const Px& desk) {
    for (auto& z : { POINT{ 1280, 720 }, POINT{ 1707, 960 }, POINT{ 3840, 2160 }, POINT{ 500, 900 } }) tubePointerTest(desk, z.x, z.y, z.x == 1707);
    check(osCursor(CU_ARROW, 0, 0, false, 1.2f) == osCursor(CU_ARROW, 0, 0, false, 1.2f), "Windows gets every pointer once");
    for (auto& z : { POINT{ 1280, 720 }, POINT{ 1707, 960 }, POINT{ 1920, 1080 }, POINT{ 3840, 2160 }, POINT{ 1000, 750 }, POINT{ 500, 900 } }) buttonTest(z.x, z.y);
    const int W = 1707, H = 960;
    const Spot s = powerSpot(W, H);
    const Px before = tv(desk, W, H, 60);
    float ox, oy, sw, sh; fitPicture(W, H, ox, oy, sw, sh);
    const int cx = (int)(ox + sw / 2), cy = (int)(oy + sh / 2), ledX = (int)(s.x0 + s.x1) / 2, ledY = (int)(s.y0 + s.y1) / 2 + (int)(.088f * sh / 2);
    auto middle = [&](const Px& o) { return area(o, W, cx - 4, cy - 4, 8, 8).l(); };
    auto upper = [&](const Px& o) { return area(o, W, cx - 200, cy - 300, 400, 100).l(); };
    auto led = [&](const Px& o) { return area(o, W, ledX - 3, ledY - 3, 6, 6).l(); };
    auto run = [&](const char* name, std::initializer_list<int> at) {   // pictures so many ms after the click
        const double t0 = g_crtNow; Px o; std::vector<Px> all;
        powerPress(t0);
        for (int ms : at) {
            while (g_crtNow < t0 + ms / 1000. - 1e-6) o = tv(desk, W, H, 1);
            char b[64]; snprintf(b, sizeof b, "%s_%04d", name, ms); savePart(b, o, W, 0, 0, W, H, 1); all.push_back(o);
            if (ms >= 200 && ms <= 2000 && tvOff()) savePart((str(b) + "_spot").c_str(), o, W, cx - 100, cy - 60, 200, 120, 4);
            LOGT("%s after %4d ms: middle %.4f, above it %.4f, power light %.3f", name, ms, middle(o), upper(o), led(o));
        }
        return all;
    };
    const auto off = run("power_off", { 34, 67, 100, 150, 200, 300, 500, 1000, 1500, 2000, 3000, 5200 });
    check(tvOff() && upper(off[3]) < upper(before) * .25 && middle(off[3]) > .7, "the picture falls together to something bright");
    check(middle(off[6]) > .7 && middle(off[11]) < .01 && upper(off[11]) < .02, "a spot stays for a moment, then it is dark");
    check(led(before) > led(off[11]) * 2, "the power light goes out");
    const auto on = run("power_on", { 200, 700, 1300, 2000, 3000, 4500, 12200 });
    check(!tvOff() && middle(on[0]) < .02 && led(on[0]) > led(off[11]) * 2, "at first only the power light is on");
    check(upper(on[2]) < upper(on[3]) && upper(on[3]) < upper(on[5]), "the picture comes slowly");
    double diff = 0; for (size_t i = 0; i < before.size(); i++) diff = std::max(diff, fabs(lum(before[i]) - lum(on[6][i])));
    LOGT("switched off and on again, a dot differs by at most %.3f", diff);
    check(fabs(upper(on[6]) / upper(before) - 1) < .02, "then it is as it was");
    // off and on again at once: the cathodes are still hot
    run("power_quick", { 500 }); const auto quick = run("power_again", { 800 }); check(upper(quick[0]) > upper(before) * .8, "a hot tube is back at once");
    // and off while it is still warming up
    POWER.heat = 0; POWER.at = g_crtNow; for (int i = 0; i < 20; i++) tv(desk, W, H, 1); run("power_cold", { 200 }); check(POWER.level < .2, "a cold tube has no bright spot");
    POWER.on = true; POWER.at = -1e9; POWER.heat = POWER.level = 1; tv(desk, W, H, 30);
}
static void television(HINSTANCE hi,bool scenes = false, bool settings = false, bool modes = false) {
    WNDCLASSW wc = {}; wc.lpfnWndProc = DefWindowProcW; wc.hInstance = hi; wc.lpszClassName = L"doorways97_test"; RegisterClassW(&wc); HWND hw = CreateWindowW(L"doorways97_test", L"", WS_OVERLAPPEDWINDOW, 0, 0, 1280, 960, 0, 0, hi, 0); { const double a = nowMs(); vkrInit(hi, hw); LOGT("the graphics card is ready after %.0f ms", nowMs() - a); }
    for (int f = 0; f < 2; f++) { g_crt = !f; double wait = 0, show = 0, worst = 0, gpu = 0; int n = 0; for (int i = 0; i < 120; i++) { double a = nowMs(); if (!vkrReady()) continue; double b = nowMs(); vkrFrame(g_scr.data()); double c = nowMs(); vkQueueWaitIdle(V.q); gpu += nowMs() - c; n++; wait += b - a; show += c - b; worst = std::max(worst, c - b); Sleep(3); } vkDeviceWaitIdle(V.dev); n = std::max(1, n); LOGT("showing a picture (%s): mode %s, %.2f ms after painting, worst %.2f ms; the graphics card needs %.2f ms; %.2f ms of waiting before the mouse is read (%d pictures)", f ? "flat" : "television", V.mode == VK_PRESENT_MODE_MAILBOX_KHR ? "mailbox" : V.mode == VK_PRESENT_MODE_IMMEDIATE_KHR ? "immediate" : "fifo", show / n, worst, gpu / n, wait / n, n); }
    // somebody drags the edge of the window, switches the television off and on, and lets go
    { int shown = 0; for (int i = 0; i < 40; i++) { g_crt = i % 13 != 5; SetWindowPos(hw, 0, 0, 0, 500 + i * 23, 900 - i * 13, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE); V.dirty = true; for (int k = 0; k < 2; k++) if (vkrReady()) { vkrFrame(g_scr.data()); shown++; } } vkDeviceWaitIdle(V.dev); const long long b = C.bakes; g_crt = true; for (int i = 0; i < 40; i++) { if (vkrReady()) vkrFrame(g_scr.data()); Sleep(10); } vkDeviceWaitIdle(V.dev); LOGT("dragging the window: %d pictures, and %d good ones of the cabinet afterwards", shown, (int)(C.bakes - b)); check(shown >= 60 && C.baked == std::max(2, C.q), "the window can be dragged"); }
    g_crtQual = 3; g_crtNow = 100; const Px desk = g_scr; const Px white((size_t)SW * SH, 0xFFFFFF), black((size_t)SW * SH, 0);
    auto usual = [] { g_crt = true; g_crtMask = 1; g_crtCable = true; g_crtQual = 3; };   // the desktop sets these from what is chosen in Display
    usual(); if (g_onlyPower || !(modes || scenes || settings)) { powerTest(desk); usual(); g_crtNow = 150; if (g_onlyPower) { g_crtNow = -1; return; } }
    GS.qual = 3; if (modes || !(scenes || settings)) { modeTests(); usual(); g_crtNow = 200; if (modes) { g_crtNow = -1; return; } }
    settingsTest(desk, white); tubeWindowTest(); usual(); g_crtNow = 300; if (settings) { g_crtNow = -1; return; }
    sceneTests(desk, white, black); if (scenes) { g_crtNow = -1; return; }
    // flat is the untouched picture
    { g_crt = false; auto o = vkrShot(desk.data(), SW, SH); check(o == desk, "the flat monitor changes nothing"); g_crt = true; }
    static const struct { u32 w, h; const char* n; } S[] = { { 1280, 960, "crt" }, { 1920, 1080, "crt_1080" }, { 3840, 2160, "crt_4k" }, { 800, 600, "crt_small" }, { 2560, 1080, "crt_wide" } };
    for (auto& s : S) { auto o = tv(desk, s.w, s.h); savePart(s.n, o, s.w, 0, 0, s.w, s.h, 1); mouseTest(s.w, s.h, s.n); }
    // the three parts stand on their own
    { const char* const N[] = { "part_screen", "part_glass", "part_frame" }; for (int i = 0; i < 3; i++) { g_crtParts = 1 << i; auto o = tv(desk, 1920, 1080, 2); savePart(N[i], o, 1920, 0, 0, 1920, 1080, 1); } g_crtParts = CRT_ALL; }
    { auto o = tv(desk, 1920, 1080); savePart("crt_zoom", o, 1920, 420, 40, 320, 200, 4); savePart("crt_corner", o, 1920, 240, 860, 320, 220, 4); const int was = g_crtMask; for (int k = 0; k < 3; k++) { g_crtMask = k; auto a = tv(desk, 1920, 1080); savePart(("mask_" + num(k)).c_str(), a, 1920, 440, 60, 240, 150, 5); a = tv(desk, 3840, 2160); savePart(("mask_4k_" + num(k)).c_str(), a, 3840, 1000, 130, 240, 150, 5); } g_crtMask = was; }
    // mask, beam and glow must keep the brightness of a gray field: the lines may not make the picture darker, and no color may win
    { for (u32 g : { 0x40u, 0x80u, 0xC0u }) { Px a((size_t)SW * SH, g * 0x10101); double q[3][3] = {}; const u32 SZ[3][2] = { { 1280, 960 }, { 1920, 1080 }, { 3840, 2160 } }; str s; for (int z = 0; z < 3; z++) { auto o = tv(a, SZ[z][0], SZ[z][1]); const int W = SZ[z][0], H = SZ[z][1]; for (int y = H / 2 - 48; y < H / 2 + 48; y++) for (int x = W / 2 - 48; x < W / 2 + 48; x++) for (int c = 0; c < 3; c++) q[z][c] += lum((o[(size_t)y * W + x] >> (16 - c * 8) & 255) * 0x10101) / (96 * 96); s += " " + num((long long)(q[z][0] * 1000)) + "/" + num((long long)(q[z][1] * 1000)) + "/" + num((long long)(q[z][2] * 1000)); check(fabs(q[z][0] / q[z][1] - 1) < .05 && fabs(q[z][2] / q[z][1] - 1) < .05, "gray stays gray"); } check(fabs(q[0][1] / q[2][1] - 1) < .08 && fabs(q[1][1] / q[2][1] - 1) < .08, "the same brightness in every window"); LOGT("gray %02X at three sizes, red/green/blue in thousandths:%s", g, s.c_str()); } }
    { auto o = tv(white, 1920, 1080), z = tv(black, 1920, 1080, 90); savePart("crt_white", o, 1920, 0, 0, 1920, 1080, 1); savePart("crt_black", z, 1920, 0, 0, 1920, 1080, 1); double a = 0, b = 0; for (int y = 400; y < 700; y++) for (int x = 800; x < 1100; x++) { a += lum(o[y * 1920 + x]) / 90000; b += lum(z[y * 1920 + x]) / 90000; } LOGT("television: white is %.2f, black is %.4f of full light, contrast %.0f : 1", a, b, a / b); check(a > .6 && b < .02, "white is white and black is black"); }
    // the phosphor: a white field is switched off. How much light is left later, at 60 and at 240 pictures a second
    { auto mid = [&](const Px& o) { double a = 0; for (int y = 400; y < 560; y++) for (int x = 560; x < 720; x++) a += lum(o[(size_t)y * 1280 + x]) / 25600; return a; }; g_crtCable = false; const double off = mid(tv(black, 1280, 960, 90)); double left[2][3];
      for (int k = 0; k < 2; k++) { const int hz = k ? 240 : 60; const double on = mid(tv(white, 1280, 960)) - off; int j = 0; for (int i = 1; i <= hz / 2; i++) { g_crtNow += 1. / hz; auto o = vkrShot(black.data(), 1280, 960); if (i == hz / 60 || i == hz / 20 || i == hz / 2) left[k][j++] = (mid(o) - off) / on; } LOGT("phosphor at %d pictures a second: %.1f%% left after 17 ms, %.2f%% after 50 ms, %.3f%% after half a second", hz, left[k][0] * 100, left[k][1] * 100, left[k][2] * 100); }
      check(left[0][0] > .03 && left[0][0] < .5 && left[0][2] < .001 && fabs(left[0][0] - left[1][0]) < .05, "the phosphor fades, and equally fast on every monitor"); }
    // the instability: everybody should feel it, nobody should see it
    { Px gray((size_t)SW * SH, 0x909090); tv(gray, 1280, 960); double lo = 9, hi_ = 0, rms[2] = {}; for (int c = 0; c < 2; c++) { g_crtCable = c; Px last; for (int i = 0; i < 40; i++) { g_crtNow += .05; auto o = vkrShot(gray.data(), 1280, 960); double a = 0, d = 0; for (int y = 400; y < 560; y++) for (int x = 560; x < 720; x++) { const size_t q = (size_t)y * 1280 + x; a += lum(o[q]) / 25600; if (i) d += pow(((o[q] >> 8 & 255) - (double)(last[q] >> 8 & 255)) / 255, 2) / 25600; } lo = std::min(lo, a); hi_ = std::max(hi_, a); rms[c] += sqrt(d) / 39; last = std::move(o); } }
      LOGT("television: a gray field wanders by %.2f%%; from one picture to the next a dot changes by %.2f%% with a good cable and %.2f%% with the cheap one", (hi_ / lo - 1) * 100, rms[0] * 100, rms[1] * 100); check(hi_ / lo < 1.03 && hi_ / lo > 1.001 && rms[1] > rms[0] && rms[1] < .03, "the faults are subtle"); g_crtCable = true; }
    // a hand-sized look at the faults: a moving window, and the corner where the guns miss
    { Px a = black, b = black; for (int y = 300; y < 420; y++) for (int x = 0; x < 160; x++) { a[(size_t)y * SW + 400 + x] = 0xFFFFFF; b[(size_t)y * SW + 440 + x] = 0xFFFFFF; } tv(a, 1920, 1080); auto o = tv(b, 1920, 1080, 1); savePart("crt_trail", o, 1920, 740, 380, 320, 200, 4); Px g = black; for (int y = 0; y < SH; y++) for (int x = 0; x < SW; x++) if (x % 32 == 0 || y % 32 == 0 || x == SW - 1 || y == SH - 1) g[(size_t)y * SW + x] = 0xFFFFFF; auto q = tv(g, 1920, 1080); savePart("crt_grid", q, 1920, 0, 0, 1920, 1080, 1); savePart("crt_guns", q, 1920, 290, 30, 240, 150, 5); savePart("crt_guns_mid", q, 1920, 840, 465, 240, 150, 5); }
    lightTests(desk, white, black); g_crtQual = 0; C.q = 3; g_crtNow = -1;
}
// The boot picture must stay for BOOT_MS, whatever is clicked and however badly the computer hangs
static void bootTest() {
    auto run = [](double ms) { for (double t = 0; t < ms; t += 20) desktop(T_ += 20); };
    auto pictureMs = [&](bool rude) {   // how long it is seen, with a hang counted as one short frame
        double seen = 0;
        for (int i = 0; i < 1000; i++) {
            if (rude && i % 20 == 5) { IN_.press = true; IN_.keys.push_back(VK_SPACE); }
            if (rude && i == 30) T_ += 9000;
            desktop(T_ += 20);
            if (g_cursor != CU_NONE) break;                  // no pointer until the desktop is there
            seen += 20;
        }
        return seen;
    };
    g_boot = g_now = T_ = 0; run(1500); shot("boot1");
    g_bootOk = false; run(2400); check(g_now - g_boot < BIOS_MS, "the BIOS waits for the boot picture");
    g_bootOk = true; run(900); shot("boot2");
    g_boot = g_now - BIOS_MS; const double calm = pictureMs(false);
    g_boot = g_now; IN_.press = true; desktop(T_ += 20); check(g_now - g_boot >= BIOS_MS, "a click skips the BIOS");
    const double rude = pictureMs(true);
    LOGT("the boot picture stays for %.1f s, and for %.1f s with clicks, keys and a hang of 9 s", calm / 1000, rude / 1000);
    check(calm >= BOOT_MS - 100 && rude >= BOOT_MS - 200, "the boot picture is gone too fast");
}
#include "test_bios.h"
#include "test_talk.h"
#include "test_sick.h"
#include "test_sound.h"
#include "test_bag.h"
#include "test_hoover.h"
#include "test_room.h"
#include "test_leaders.h"
#include "test_simp.h"
#include "test_epen.h"
#include "test_quarter.h"
static Win* openGame(const str& icon); static void closeAll();   // test_shots.h
#include "test_calc.h"
#include "test_jugo.h"
#include "test_glizzy.h"
#include "test_shots.h"
#include "test_mong.h"
#include "test_cards.h"
#include "test_mouse.h"
#include "test_wagon.h"
#include "test_wagon_score.h"
#include "test_hoover_times.h"
#include "test_achieve.h"
#include "test_music.h"
#include "test_zone.h"
#include "kombover_art.h"
// A crash writes down where it was; obj\doorways97.map tells which function that is (Rva+Base, the base is 140000000)
static LONG WINAPI crashed(EXCEPTION_POINTERS* e) {
    void* at[24]; const int n = RtlCaptureStackBackTrace(0, 24, at, nullptr); const u64 base = (u64)GetModuleHandleW(0);
    str l; char q[32]; for (int i = 0; i < n; i++) { snprintf(q, 32, "%llx ", (u64)at[i] - base + 0x140000000ull); l += q; }
    LOGT("FAIL CRASH %08lx at %llx, called from %s", e->ExceptionRecord->ExceptionCode, (u64)e->ExceptionRecord->ExceptionAddress - base + 0x140000000ull, l.c_str());
    ExitProcess(3);
}
static int runTest(HINSTANCE hi) {
    SetUnhandledExceptionFilter(crashed);
    CreateDirectoryA("test_results", 0); g_log = fopen("test_results\\test.log", "w"); if (!g_log) return 1; g_test = true; double t0 = nowMs(); g_clockFixed = 19 * 3600 + 42 * 60; GS.res = NMODE - 1;   // the size most of these tests were written for
    GS.hell = GS.booby = 1;                                 // the calculator has said it all
    bool modes = false, look = false, tube_ = false, scenes = false, settings = false, web_ = false, sites_ = false, sick = false; if (FILE* f = fopen("obj\\autotest", "r")) { char b[64] = {}; fread(b, 1, 63, f); fclose(f); web_ = strstr(b, "web") != nullptr; sites_ = strstr(b, "sites") != nullptr; sick = strstr(b, "sick") != nullptr; look = strstr(b, "look") != nullptr; scenes = strstr(b, "scenes") != nullptr; settings = strstr(b, "settings") != nullptr; modes = strstr(b, "modes") != nullptr; g_onlyPower = strstr(b, "power") != nullptr; tube_ = g_onlyPower || scenes || settings || modes || strstr(b, "crt");
        const bool bag = strstr(b, "bag") != nullptr,hoover = strstr(b, "hoover") != nullptr, room = strstr(b, "room") != nullptr, shots = strstr(b, "shots") != nullptr, music = strstr(b, "music") != nullptr;
        const bool leaders = strstr(b, "leaders") != nullptr, cards = strstr(b, "cards") != nullptr, wagon = strstr(b, "wagon") != nullptr, achieve_ = strstr(b, "achieve") != nullptr; ACH.quiet = true;
        const bool simp = strstr(b, "simp") != nullptr;      // "simp": SimpCity 2027
        const bool epen = strstr(b, "epen") != nullptr;      // "epen": Epenstein3D
        const bool quarter = strstr(b, "quarter") != nullptr;   // "quarter": After-Life
        const bool times = strstr(b, "clean") != nullptr;   // "clean": how long Hoover! takes for a low, a normal, a high and a tool assisted player
        const bool mouse = strstr(b, "mouse") != nullptr;    // "mouse": the Mouse window and the pointer trails
        const bool record_ = strstr(b, "record") != nullptr;   // "record": whether the top ten of The Wagon Queen can be beaten
        const bool bios = strstr(b, "bios") != nullptr;      // "bios": the setup behind F1, and turning the computer off
        const bool calc = strstr(b, "calc") != nullptr;      // "calc": the Calculator, Boobies and the images
        const bool beak = strstr(b, "beak") != nullptr;      // "beak": only the title of Boobies and the calculator's icons
        const bool jugo_ = strstr(b, "jugo") != nullptr;     // "jugo": his five games
        const bool mong_ = strstr(b, "mong") != nullptr;     // "mong": the argument
        const bool glizzy_ = strstr(b, "glizzy") != nullptr;   // "glizzy": Glizzy's World, played by two bots
        if (!strncmp(b, "zone", 4)) {                        // "zone": the sites written by hand, see test_zone.h
            while (!g_bootOk) Sleep(10); str only = trim(swapAll(swapAll(str(b + 4), "\n", ""), "\r", "")); POOL.start(8); g_boot = -9999; GS.started = true; GS.nick = "usb_wizard"; T_ = 1500; frames(20, .2f); while (!g_bnOk) Sleep(10); frames(20); bnQuiet();
            zoneTest(); zoneShots(only); if (only.empty()) demoTest(); POOL.stop(); LOGT("%s, only the streets, %.1f s", g_bad ? "NOT GOOD" : "ALL GOOD", (nowMs() - t0) / 1000); fclose(g_log); return g_bad ? 1 : 0;
        }
        if (strstr(b, "brain")) {                            // "brain": everybody you can talk with, and the windows for it
            while (!g_bootOk) Sleep(10); POOL.start(8); g_boot = -9999; GS.started = true; GS.nick = "usb_wizard"; T_ = 1500; frames(20, .2f); while (!g_bnOk) Sleep(10); frames(20); bnQuiet();
            hearTest(); brainTest(); chatTest(); brainShots(); POOL.stop(); LOGT("%s, only the people, %.1f s", g_bad ? "NOT GOOD" : "ALL GOOD", (nowMs() - t0) / 1000); fclose(g_log); return g_bad ? 1 : 0;
        }
        if (strstr(b, "kombover")) { komboverArt(); LOGT("%s, only the two pictures of Mortal Kombover", g_bad ? "NOT GOOD" : "ALL GOOD"); fclose(g_log); return g_bad ? 1 : 0; }
        if (strstr(b, "jugoart")) { jugoArt(); LOGT("%s, only Jugo", g_bad ? "NOT GOOD" : "ALL GOOD"); fclose(g_log); return g_bad ? 1 : 0; }      // "jugoart": pictures of him, of her, and of the packs
        if (glizzy_ || mong_ || jugo_ || beak || calc || quarter || epen || simp || bios || record_ || mouse || times || bag || hoover || room || leaders || cards || wagon || achieve_ || shots || music) {   // "bag", "hoover", "room" or "leaders" in obj\autotest: only that game. "shots": new pictures for the sites of the games
            while (!g_bootOk) Sleep(10);
            POOL.start(8); g_boot = -9999; GS.started = true; GS.nick = "usb_wizard"; T_ = 1500; frames(20, .2f); while (!g_bnOk) Sleep(10); frames(40);
            iconSheets(); if (mong_) { mongTest(); helpLinks(); calcIcons(); GS.res = 0; frames(3); IN_.mx = 30; IN_.my = SH - 14; IN_.press = true; frames(1); shot("mong_doors"); MENU.open = false; GS.res = NMODE - 1; frames(3); } if (jugo_) jugoTest(); if (glizzy_) { glizzyTest(); calcIcons(); } if (beak) { calcIcons(); boobyTitle(); } if (calc) calcTests(); if (quarter) quarterTest(); if (epen) epenTest(); if (simp) simpTest(); if (bios) { biosTest(); byeTest(hi, true); } if (record_) wagonScores(); if (mouse) mouseWindowTest(); if (bag) bagTest(); if (hoover) hooverTest(); if (times) hooverTimes(); if (room) roomTest(); if (leaders) leadersTest(); if (cards) cardsTest(); if (wagon) wagonTest(); if (achieve_) achieveTest(); if (music) musicTest(); if (shots) { takeShots(); GS.res = NMODE - 1; frames(3); helpLinks(); gameSites(); } shot("game_desk"); POOL.stop();
            LOGT("%s, only games, %.1f s", g_bad ? "NOT GOOD" : "ALL GOOD", (nowMs() - t0) / 1000); fclose(g_log); return g_bad ? 1 : 0;
        }
        const bool sound = strstr(b, "sound") != nullptr; if (sound || strstr(b, "all")) soundTest();
        if (sound) { LOGT("%s, only the sound, %.1f s", g_bad ? "NOT GOOD" : "ALL GOOD", (nowMs() - t0) / 1000); fclose(g_log); return g_bad ? 1 : 0; } }
    if (tube_) {   // "crt" in obj\autotest: only the television
        while (!g_bootOk) Sleep(10); POOL.start(8); g_boot = -9999; GS.started = true; GS.nick = "usb_wizard"; T_ = 1500; frames(20, .2f); while (!g_bnOk) Sleep(10); frames(40); bnQuiet(); if (modes) deskSizes(); g_online = true; browse("www.hamster2000.com"); IN_.mx = 600; IN_.my = 500; frames(60); if (Nav* n = findW<Nav>()) { n->x = 120; n->y = 20; n->w = 720; n->h = 560; } showW<DisplayWin>()->tab = 2; WINS.back()->x = 470; WINS.back()->y = 210; frames(3); POOL.wait(); shot("tv_desk"); television(hi, scenes, settings, modes); POOL.stop(); LOGT("%s, only the television, %.1f s", g_bad ? "NOT GOOD" : "ALL GOOD", (nowMs() - t0) / 1000); fclose(g_log); return g_bad ? 1 : 0;
    }
    if (sick) {   // "sick" in obj\autotest: only Binny's stomach and Hateris
        while (!g_bootOk) Sleep(10);
        POOL.start(8); g_boot = -9999; GS.started = true; GS.nick = "usb_wizard"; T_ = 1500; frames(20, .2f); while (!g_bnOk) Sleep(10); frames(40);
        iconSheets(); sickTest(); haterisTest(); POOL.stop();
        LOGT("%s, only the sick trash can, %.1f s", g_bad ? "NOT GOOD" : "ALL GOOD", (nowMs() - t0) / 1000); fclose(g_log); return g_bad ? 1 : 0;
    }
    if (look) {   // "look" in obj\autotest: only the icons and the windows, in a few seconds
        while (!g_bootOk) Sleep(10); LOGT("the boot picture is painted in %.0f ms", g_bootMs); { const auto big = LG::shrink(g_bootPic, LGW, LGH), small_ = LG::shrink(g_bootPic, 640, 480); writePng(L"test_results\\boot_1024.png", big.data(), LGW, LGH); writePng(L"test_results\\boot_640.png", small_.data(), 640, 480); }
        POOL.start(8); g_boot = -9999; GS.started = true; GS.nick = "usb_wizard"; T_ = 1500; frames(20, .2f); while (!g_bnOk) Sleep(10); frames(40); iconSheets(); shot("desk"); bnQuiet(); auto shut = [] { for (auto& w : WINS) w->dead = true; frames(2); };
        IN_.mx = 30; IN_.my = SH - 14; IN_.press = true; frames(1); IN_.mx = 80; IN_.my = SH - BAR - 60; shot("doors"); crop("doors_big", 0, SH - 516, 260, 516, 3); MENU.open = false; g_online = true; browse("www.forumz.net"); shot("nav"); crop("nav_folders", 116, 245, 300, 240, 4); Nav* n = findW<Nav>(); n->go("www.yeehaw.com"); n->step(-1); frames(2); IN_.mx = n->x + 4 + 100; IN_.my = n->y + 24 + 45; shot("nav2"); crop("nav_big", n->x, n->y, 512, 130, 4); IN_.mx = n->x + 100; IN_.my = n->y + 24 + 10; IN_.press = true; frames(1); shot("nav_menu"); MENU.open = false; shut();
        SetWin* s = showW<SetWin>(); frames(2); s->sel = 0; shot("panel"); crop("panel_big", s->x, s->y, s->w, s->h, 2); shut(); for (const char* g : { "super_frog_world.exe", "pizza_invaders.exe", "duck_breaker.exe", "hungry_snail.exe", "castle_skull.exe", "turbo_banana.exe", "starla.exe" }) GS.games.push_back(gameOf(g)); GS.games[1].beat = 1; showW<FilesWin>()->sel = 1; frames(3); POOL.wait(); shot("files"); shut(); msg("Forumz", "Your post was empty. It is still better than most.", "pencil"); frames(1); WINS.back()->x = 200; WINS.back()->y = 60; msg("super_frog_world.exe", "This was not a game.\n\nIt will get bored in a moment.", "bomb"); showW<MailWin>(); frames(2); showW<ChatWin>(); frames(2); WINS.back()->x = 500; WINS.back()->y = 30; shot("windows"); shut();
        { playGame("bomb"); frames(2); showW<ChatWin>(); msg("Forumz", "Look at the buttons.", "pencil"); frames(2); int y = 20; for (auto& w : WINS) { w->x = 700 - w->w; w->y = y; y += 40; } frames(1); crop("title_bars", 500, 16, 206, 110, 5); shut(); }
        showW<DisplayWin>(); shot("panel_display"); POOL.stop(); LOGT("%s, only looked, %.1f s", g_bad ? "NOT GOOD" : "ALL GOOD", (nowMs() - t0) / 1000); fclose(g_log); return g_bad ? 1 : 0;
    } LOGT("%d fonts, %d styles, %d motifs, %d topics, %d ring pages", (int)g_fonts.size(), NWEB, NMOTIF, NTOPIC, (int)ring().size()); { str b = trim(swapAll(swapAll(g_badList, "wantedposter", ""), "postmark", "")); check(b.empty(), "style names " + b); }
    while (!g_bootOk) Sleep(10); LOGT("the boot picture is painted in %.0f ms", g_bootMs);
    for (int t = 0; t < NTOPIC; t++) { for (auto& m : split(TOPICS[t].motifs, ',')) check(motifId(m) >= 0, "motif " + m); for (auto& s : split(TOPICS[t].trends, ',')) { bool ok = false; for (int i = 0; i < NWEB; i++) ok |= TR[i].name == s; check(ok, "style " + s); } check(split(TOPICS[t].facts, '|').size() >= 6, str("facts of ") + TOPICS[t].name); }
    { int n = 0; EnumResourceNamesW(0, L"ZFONT", [](HMODULE, LPCWSTR, LPWSTR, LONG_PTR p) -> BOOL { ++*(int*)p; return TRUE; }, (LONG_PTR)&n); check(n == 66, "66 lettering fonts are packed, not " + num(n)); }
    if (sites_) { POOL.start(8); lifeTest(); siteShots(); POOL.stop(); LOGT("%s, only the homemade sites, %.1f s", g_bad ? "NOT GOOD" : "ALL GOOD", (nowMs() - t0) / 1000); fclose(g_log); return g_bad ? 1 : 0; }   // "sites" in obj\autotest
    talkTest(); walkWeb(); POOL.start(8); if (web_) voiceShots(); writtenSites(); POOL.wait(); POOL.stop();
    if (web_) { POOL.start(8); g_boot = -9999; GS.started = true; GS.nick = "usb_wizard"; T_ = 1500; frames(20, .2f); while (!g_bnOk) Sleep(10); frames(40); bnQuiet(); pageShot("yeehaw", "www.yeehaw.com", 2600); pageShot("search3", "www.yeehaw.com/search?q=thermal+paste"); pageShot("forumz", "www.forumz.net"); pageShot("board", "www.forumz.net/board/3"); pageShot("barn", "www.shareware-barn.com"); pageShot("letters", "www.scanlinemonk.net/log/2", 4600); pageShot("guests", lowUrl(5, 0) + "/guestbook.html"); pageShot("guests2", lowUrl(12, 1) + "/guestbook.html"); smileTest(); pageShot("thread", "www.forumz.net/t/30", 2600); pageShot("thread2", "www.forumz.net/t/300112", 2600); pageShot("board4", "www.forumz.net/board/4?p=3"); pageShot("starlat", "www.forumz.net/t/starla"); talkShots(); pageShot("geo", "www.ggeocities.com"); int got = 0; for (int t = 0; t < NTOPIC && got < 3; t++) for (int i = 0; i < RINGN && got < 3; i++) if (siteOf(lowUrl(t * 7 % NTOPIC, i)).kind == SK_NOTES) { pageShot(("k10_" + num(got++)).c_str(), lowUrl(t * 7 % NTOPIC, i), 2600); break; } for (int i = 0; i < 4; i++) pageShot(("new" + num(i)).c_str(), lowUrl(30 + i * 4, 3), 2600); g_online = true; for (int i = 0; i < 6; i++) openW(new AdWin); showW<ChatWin>(); frames(3); shot("ads"); POOL.stop(); LOGT("%s, only the web, %.1f s", g_bad ? "NOT GOOD" : "ALL GOOD", (nowMs() - t0) / 1000); fclose(g_log); return g_bad ? 1 : 0; }   // "web" in obj\autotest
    // every kind of game must be possible to win
    for (int t = 0; t < GT_N; t++) { int win[2] = {}, N = t == GT_MAZE ? 16 : 24; float sum = 0; for (int s = 0; s < N; s++) for (int l = 1; l <= 2; l++) { Rng g(s * 7 + t * 1000 + 1); str sl = swapAll(swapAll(pick(GAME_NAMES[t], g), "{X}", pick(STARS, g)), " ", "_") + ".exe"; Game1 q = gameOf(sl); check(q.type == t, "wrong game type for " + sl); Play p(q); p.bot = 1; int go = 0; for (int tr = 0; tr < 6 && p.st != GS_NAG; tr++) { p.go(l); go++; for (int i = 0; i < 60 * 260 && p.st == GS_PLAY; i++) p.step(1 / 60.f); } if (p.st == GS_NAG) { win[l - 1]++; if (l == 1) sum += p.tst; } (void)go; forget(); } static const char* const GN[] = { "jump", "shoot", "brick", "snake", "maze", "drive" }; LOGT("%-6s bot wins level 1: %d of %d, level 2: %d of %d", GN[t], win[0], N, win[1], N); check(win[0] >= N * 3 / 4, str("too hard: ") + GN[t]); }
    memset(HELD, 0, sizeof HELD); LOGT("games done at %.1f s", (nowMs() - t0) / 1000); POOL.start(8); bootTest(); g_boot = -9999; GS.started = false; shot("hello"); GS.started = true; GS.nick = "usb_wizard"; if (auto* h = findW<HelloWin>()) h->dead = true; frames(3); frames(40, .2f); frames(80, .2f); while (!g_bnOk) Sleep(10); LOGT("Binny ready at %.1f s", (nowMs() - t0) / 1000); frames(60); shot("desk");
    biosTest(); byeTest(hi, false); iconSheets();
    { auto zoom = [](const char* n) { std::vector<u32> z(640 * 240); for (int y = 0; y < 240; y++) for (int x = 0; x < 640; x++) z[(size_t)y * 640 + x] = g_scr[(size_t)(SH - 60 + y / 4) * SW + x / 4]; writePng(L"test_results\\" + widen(n) + L".png", z.data(), 640, 240); }; zoom("doors_shut"); IN_.mx = 30; IN_.my = SH - 14; IN_.press = true; frames(1); check(MENU.open, "the DOORS button opens its menu"); shot("doors"); zoom("doors_open"); MENU.open = false; }
    { GS.metBinny = 1; bnQuiet(); std::vector<u32> sh((size_t)7 * 340 * 440); for (int m = 0; m < 7; m++) { BN.next = g_now + 1e6; IN_.mx = 300 + m * 100; IN_.my = 730 - m * 90; frames(30); bnMood(m, 1e6); for (int i = 0; i < 30; i++) { BN.blink = g_now + 9e5; frames(1); } for (int y = 0; y < 440; y++) for (int x = 0; x < 340; x++) sh[(size_t)y * 2380 + m * 340 + x] = g_scr[(size_t)(SH - BAR - 220 + y / 2) * SW + SW - 170 + x / 2]; } writePng(L"test_results\\binny_moods.png", sh.data(), 2380, 440); { auto snap = [&](int m) { for (int y = 0; y < 440; y++) for (int x = 0; x < 340; x++) sh[(size_t)y * 2380 + m * 340 + x] = g_scr[(size_t)(SH - BAR - 220 + y / 2) * SW + SW - 170 + x / 2]; }; bnMood(0, 1e6); IN_.mx = 940; IN_.my = 640; frames(30); snap(0); BN.x -= 110; IN_.mx = 1020; frames(40); for (int y = 0; y < 440; y++) for (int x = 0; x < 340; x++) sh[(size_t)y * 2380 + 340 + x] = g_scr[(size_t)(SH - BAR - 220 + y / 2) * SW + SW - 280 + x / 2]; BN.x += 110; IN_.mx = 500; IN_.my = 500; BN.eat = g_now; BN.ex = 700; BN.ey = 500; BN.fed.clear(); frames(17); snap(2); frames(9); snap(3); frames(40); BN.rattle = g_now; frames(6); snap(4); frames(30); BN.duck = g_now; infect(5); BN.blink = g_now + 9e5; frames(30); snap(5); VIR.kind = 0; BN.duck = -9999; bnQuiet(); frames(20); bnMood(BM_HAPPY, 1e6); BN.lift = 14; BN.blink = 0; frames(1); snap(6); writePng(L"test_results\\binny_poses.png", sh.data(), 2380, 440); double b0 = nowMs(); for (int i = 0; i < 100; i++) { B3Pose q; q.yaw = i * .01f; b3render(q); } LOGT("one Binny takes %.2f ms", (nowMs() - b0) / 100); } BN.blink = 0; bnTip(); helperEvent("trash", "level_2.exe"); BN.ex = 400; BN.ey = 300; frames(12); shot("binny_eat"); frames(60); check(BN.say >= 0, "Binny comments on his food"); bnSay("tip", BN_TIPS[0].s, BM_HAPPY, { { "Get help using the computer", "tip" }, { "Just use the computer without help", "no" } }); frames(60); shot("binny_tip"); bnQuiet(); helperEvent("poke", ""); frames(4); bnQuiet(); }
    { IN_.mx = IN_.my = 300; for (auto& i : icons()) if (!strcmp(i.s, "Apple Eater")) i.f(); frames(12); AppleWin* a = findW<AppleWin>(); check(a != nullptr, "Apple Eater opens"); std::vector<u32> z; int zw = 0, zh = 0, zn = 0; auto snap = [&] { frames(3); zw = a->w; zh = a->h; z.resize((size_t)zw * 3 * zh * 2); int ox = zn % 3 * zw, oy = zn / 3 * zh; zn++; for (int y = 0; y < zh; y++) for (int x = 0; x < zw; x++) z[(size_t)(oy + y) * zw * 3 + ox + x] = g_scr[(size_t)(a->y + y) * SW + a->x + x]; };
        shot("apple"); snap(); key(VK_RETURN); frames(5); check(a->st == AS_MENU, "Apple Eater has a menu"); snap(); key(VK_RETURN); frames(40); key(VK_UP); frames(1); snap(); int cap = 0; while (a->st == AS_PLAY && a->eaten < 12 && cap++ < 9000) frames(1); frames(30); snap(); while (a->st == AS_PLAY && cap++ < 9000) frames(1); check(a->eaten == APPLES && a->score == APPLES * 5 && GS.appleTop == a->score, "the row fills up and the snake eats itself"); LOGT("Apple Eater: %d apples, %.1f s", a->eaten, cap / 30.f); frames(1); snap(); while (a->st == AS_BITE && cap++ < 9999) frames(1); frames(15); snap(); writePng(L"test_results\\apple_all.png", z.data(), zw * 3, zh * 2);
        key(VK_SPACE); frames(2); key(VK_SPACE); frames(20); check(a->st == AS_PLAY, "a second game starts"); key(VK_LEFT); frames(8); check(a->st == AS_BITE && has(a->why, "neck"), "turning around bites the neck"); a->dead = true; bnQuiet(); frames(2); }
    { for (auto& i : icons()) if (!strcmp(i.s, "Minefinder")) i.f(); frames(3); MineWin* m = findW<MineWin>(); check(m != nullptr, "Minefinder opens"); std::vector<u32> z((size_t)1000 * 380); int ox = 0; auto snap = [&] { frames(1); for (int y = 0; y < m->h && y < 380; y++) for (int x = 0; x < m->w; x++) z[(size_t)y * 1000 + ox + x] = g_scr[(size_t)(m->y + y) * SW + m->x + x]; ox += 250; };
        auto aim = [&](int a, int b) { IN_.mx = m->x + 4 + 9 + a * 24 + 12; IN_.my = m->y + 24 + 70 + b * 24 + 12; }; auto hit = [&](int a, int b) { aim(a, b); IN_.press = IN_.down = true; frames(2); IN_.down = false; frames(1); };
        m->mx = 6; m->my = 2; aim(1, 7); IN_.rpress = true; frames(1); check(m->fx == 1 && m->fy == 7, "a flag can be planted"); aim(3, 4); IN_.press = IN_.down = true; frames(2); check(m->hold && !m->over, "nothing happens before the button is let go"); snap(); hit(1, 7); check(!m->over, "a flag is safe to click"); hit(1, 5); check(m->over && !m->won && m->cx == 1 && m->cy == 5, "one click ends it"); frames(4); snap(); frames(60); check(m->told, "the mine is shown"); snap(); hit(6, 2); check(!m->won, "no second click"); key(VK_F2); frames(1); check(!m->over, "F2 makes a new field"); hit(m->mx, m->my); check(m->won, "the mine can be found"); frames(40); snap(); check(GS.minePlays[0] == 2 && GS.mineFound[0] == 1, "finds are counted"); writePng(L"test_results\\mine_all.png", z.data(), 1000, 380);
        int n[3] = {}; for (int i = 0; i < 81 * 400; i++) { m->fresh(); n[m->mx == 4 && m->my == 4]++; n[2] += m->mx < 0 || m->mx > 8 || m->my < 0 || m->my > 8; } check(!n[2] && n[1] > 300 && n[1] < 500, "the mine is anywhere"); bnQuiet(); m->size(2); frames(20); m->mx = 21; m->my = 6; hit(4, 11); frames(60); shot("mine_expert"); m->size(0); m->dead = true; bnQuiet(); frames(2); }
    // Spider Solitaire: the rules by a simple player, then the window by hand
    { int wins = 0; for (int s = 0; s < 300; s++) { Rng r(s + 1); Cards k; k.deal(r); int idle = 0; for (int st = 0; st < 3000 && idle < 60 && k.done() < 52; st++) { bool did = false; for (int i : { 6, 7, 8, 9, 10, 11, 12, 1 }) if (!did && !k.p[i].empty()) { int h_ = k.home(i); if (h_ >= 0) did = k.move(i, (int)k.p[i].size() - 1, h_); } for (int i = 12; i >= 6 && !did; i--) { int j = 0; while (j < (int)k.p[i].size() && !Cards::up(k.p[i][j])) j++; if (j < (int)k.p[i].size() && (j || Cards::rank(k.p[i][j]) != 12)) for (int q = 6; q < 13 && !did; q++) did = k.move(i, j, q); } if (!did && !k.p[1].empty()) for (int q = 6; q < 13 && !did; q++) did = k.move(1, (int)k.p[1].size() - 1, q); if (did) idle = 0; else { idle++; if (!k.draw()) break; } int n = 0; bool ok = true; u64 seen = 0; for (auto& p : k.p) for (u8 c : p) { n++; ok &= !(seen >> (c & 63) & 1); seen |= 1ull << (c & 63); } if (n != 52 || !ok) { check(false, "a card went missing"); break; } } wins += k.done() == 52; } LOGT("Spider Solitaire: a simple player wins %d of 300 deals", wins); check(wins > 15, "Klondike can be won"); }
    { for (auto& i : icons()) if (!strcmp(i.s, "Spider Solitaire")) i.f(); frames(3); POOL.wait(); SpiderWin* m = findW<SpiderWin>(); check(m != nullptr, "Spider Solitaire opens"); IN_.mx = 5; IN_.my = 600; frames(4); for (auto& n : KOK) n = 0; auto at = [&](int a, int b) { IN_.mx = m->x + 4 + a; IN_.my = m->y + 44 + b; }; auto& K = m->k;
        for (int i = 0; i < 30; i++) { m->next = 9; at(SpiderWin::px(0) + 30, 60); IN_.press = true; IN_.down = true; frames(1); IN_.down = false; frames(1); } check(K.p[0].size() == 19 && K.p[1].size() == 5, "24 cards in the stock, around and around"); while (K.undo()) {} check(K.p[0].size() == 24, "undo goes all the way back");
        for (auto& p : K.p) p.clear(); K.p[6] = { 5, 64 + 12, 64 + 13 + 11, 64 + 10 }; K.p[7] = { 7, 64 + 39 + 12 }; K.p[8] = { 64 + 26 + 11 }; K.p[9] = { 64 + 0 }; K.p[1] = { 64 + 1 }; m->sp.clear(); m->next = 99; at(SpiderWin::px(8) + 20, 130); IN_.press = IN_.down = true; frames(1); check(m->from == 8, "a card can be picked up"); at(SpiderWin::px(7) + 25, 170); IN_.down = true; frames(3); IN_.down = false; frames(1); check(K.p[7].size() == 3 && K.p[8].empty(), "black queen onto red king"); at(SpiderWin::px(6) + 20, 134); IN_.press = IN_.down = true; frames(1); check(m->from == 6 && m->idx == 1, "a whole run is picked up"); at(SpiderWin::px(8) + 24, 150); IN_.down = true; frames(2); IN_.down = false; frames(1); check(K.p[8].size() == 3 && K.p[6].size() == 1 && Cards::up(K.p[6][0]), "a run with a king moves to an empty place and the next card turns over");
        at(SpiderWin::px(9) + 20, 150); IN_.press = IN_.dbl = IN_.down = true; frames(1); IN_.down = false; frames(1); check(K.p[9].empty() && K.done() == 1, "double click sends an ace home"); IN_.rpress = true; frames(1); check(K.done() == 2, "right click sends everything home that can go");
        m->deal(); for (int i = 0; i < 9; i++) K.draw(); for (int st = 0; st < 40; st++) { bool did = false; for (int i = 6; i < 13 && !did; i++) for (int j = 0; j < (int)K.p[i].size() && !did; j++) if (Cards::up(K.p[i][j])) { for (int q = 6; q < 13 && !did; q++) if (j) did = K.move(i, j, q); break; } if (!did) { int h_ = K.p[1].empty() ? -1 : K.home(1); if (h_ >= 0) K.move(1, (int)K.p[1].size() - 1, h_); else K.draw(); } } IN_.mx = 5; IN_.my = 600; m->sp.clear(); static const float SP[][6] = { { 120, 330, .4f, 11.5f, 1, 1 }, { 300, 390, 2.6f, 7, 0, 2 }, { 440, 300, -1.2f, 9.8f, 2, 3 }, { 520, 420, 3.6f, 6, 1, 4 }, { 230, 250, .9f, 11.8f, 0, 5 } }; for (auto& q : SP) { Spi s = {}; s.x = q[0]; s.y = q[1]; s.a = q[2]; s.r = q[3]; s.kind = (int)q[4]; s.walk = q[5]; s.tx = 900; s.ty = 200; s.stop = 9; s.notice = 9; if (q[5] == 5) s.rear = 9; m->sp.push_back(s); } m->next = 99; frames(1); shot("spider");
        { const int z = 3, zw = 330, zh = 240; std::vector<u32> b((size_t)zw * z * zh * z); for (int y = 0; y < zh * z; y++) for (int x = 0; x < zw * z; x++) b[(size_t)y * zw * z + x] = g_scr[(size_t)(m->y + 44 + 215 + y / z) * SW + m->x + 4 + 80 + x / z]; writePng(L"test_results\\spider_zoom.png", b.data(), zw * z, zh * z); }
        // how long does a hand that never moves live, and one that runs away
        // The hand that runs notices a spider after a fifth of a second, and flicks to the emptiest place it can reach without crossing one. Late in the game there are 48 cards home.
        for (int run = 0; run < 3; run++) { const float stop = run == 2 ? 60.f : 240.f; float sum = 0; int bites = 0; for (int i = 0; i < 40; i++) { m->deal(); if (run == 2) K.p[2].assign(48, 64); float hx = 290, hy = 250, tx = hx, ty = hy, late = 0; while (!m->bitten && m->t < stop) {
                if (run) { bool fear = false; for (auto& s : m->sp) fear |= hypotf(hx - s.x, hy - s.y) < (s.hunt > 0 || s.rear > 0 ? 160 : 80); late = fear ? late + 1 / 60.f : 0; const float left = hypotf(tx - hx, ty - hy);
                    if (late > .2f && left < 5) { late = 0; float best = -1e9f; for (int q = 0; q < 63; q++) { const float x = 30.f + q % 9 * 65, y = 30.f + q / 9 * 72, l = std::max(1.f, hypotf(x - hx, y - hy)); float v = 1e9f; for (auto& s : m->sp) { const float u = clampv(((s.x - hx) * (x - hx) + (s.y - hy) * (y - hy)) / (l * l), 0.f, 1.f), way = hypotf(hx + (x - hx) * u - s.x, hy + (y - hy) * u - s.y); v = std::min(v, hypotf(x - s.x, y - s.y) - (way < 35 ? 400 : 0)); } if (v > best) { best = v; tx = x; ty = y; } } }
                    else if (left > 0) { const float go = std::min(1.f, 1100 / 60.f / left); hx += (tx - hx) * go; hy += (ty - hy) * go; } }
                m->crawl(1 / 60.f, (int)hx, (int)hy); } bites += m->bitten; sum += m->t; }
            static const char* const H[] = { "sits still", "flicks away", "flicks away late in the game" }; LOGT("spiders: a hand that %s is bitten %d of 40 times within %.0f s, after %.0f s on average", H[run], bites, stop, sum / 40); check(run == 0 ? bites > 30 : run == 1 ? sum / 40 > 150 : sum / 40 > 25, "the spiders are fair"); }
        {
 }
        m->deal(); m->sp.clear(); Spi s = {}; s.x = 300; s.y = 240; s.a = 0; s.r = 11; s.tx = 900; s.ty = 240; s.stop = 9; s.notice = 0; m->sp.push_back(s); m->next = 99; at(380, 240); int cap = 0; while (!m->bitten && cap++ < 900) { at(380, 240); frames(1); } check(m->bitten && GS.spi[2] >= 1, "a spider hunts the cursor and bites"); at(20, 470); frames(2); check(g_cursor == CU_BITTEN, "the pointer stays swollen"); frames(45); shot("spider_bite"); key(VK_RETURN); frames(2); check(!m->bitten, "a new cursor"); IN_.mx = 5; IN_.my = 600;
        // out of the window: they follow
        auto hunter = [&](float x, float y) { m->deal(); m->next = 99; Spi h = {}; h.x = x; h.y = y; h.a = 3.1f; h.r = 11; h.tx = 900; h.ty = 240; h.hunt = 1; h.notice = 9; m->sp.push_back(h); };
        hunter(90, 300); at(60, 80); frames(2); check(m->sp[0].loose <= 0, "nobody breaks out while the cursor is on the table"); hunter(90, 300); IN_.mx = 70; IN_.my = 640; frames(24); check(m->sp.size() == 1 && m->sp[0].loose > 0 && m->sp[0].x < 0 && m->holes.size() == 1, "a chasing spider breaks out of the window"); shot("spider_loose"); for (int i = 0; i < 300 && !m->bitten; i++) frames(1); check(m->bitten, "and bites on the desktop"); frames(60); shot("spider_loose_bite"); key(VK_RETURN); frames(2);
        hunter(90, 300); Win* other = showW<MouseWin>(); other->x = 420; other->y = 300; int ran = 0; for (; ran < 900 && !m->bitten && (m->sp[0].loose > 0 || m->sp[0].back || !ran); ran++) { float a = ran * .05f; IN_.mx = 512 + (int)(480 * cosf(a)); IN_.my = 370 + (int)(340 * sinf(a)); if (Box{ m->x + 4, m->y + 44, SpiderWin::FW, SpiderWin::FH }.in(IN_.mx, IN_.my)) IN_.my = 730; frames(1); } LOGT("a loose spider is home again after %.1f s", ran / 30.f); check(!m->bitten && ran > 180 && ran < 900 && m->sp.size() == 1, "a fast hand gets away, also with another window in front, and the spider goes home"); other->dead = true; g_front = m; IN_.mx = 5; IN_.my = 600; frames(2);
        // it does not let go of a cursor that stays close, and the end of the game is worse than the beginning
        hunter(290, 250); m->sp[0].hunt = 1; for (int i = 0; i < 360; i++) { Spi& h = m->sp[0]; const float a = i / 20.f; m->crawl(1 / 60.f, (int)(h.x + 80 * cosf(a)), (int)(h.y + 80 * sinf(a))); } check(m->sp.size() == 1 && m->sp[0].hunt > 0, "a spider close to the cursor keeps hunting"); m->sp[0].x = 60; m->sp[0].y = 60; for (int i = 0; i < 60; i++) m->crawl(1 / 60.f, 560, 460); check(m->sp[0].hunt <= 0, "and gives up when the cursor is far away");
        { int many[3] = {}; float live[3] = {}; const int homes[3] = { 0, 26, 48 }; for (int g = 0; g < 3; g++) { for (int r = 0; r < 20; r++) { m->deal(); K.p[2].assign(homes[g], 64); while (m->t < 60) { m->crawl(1 / 60.f, -1, -1); many[g] = std::max(many[g], (int)m->sp.size()); } m->deal(); K.p[2].assign(homes[g], 64); while (!m->bitten && m->t < 240) m->crawl(1 / 60.f, 290, 250); live[g] += m->t / 20; } LOGT("spiders: %d cards home, up to %d spiders, a still hand lives %.1f s", homes[g], many[g], live[g]); } check(many[0] < many[1] && many[1] < many[2] && live[2] < live[0], "more spiders and angrier ones near the end"); }
        { double a0 = nowMs(), worst = 0; int moves = 0; for (int i = 0; i < 30; i++) { double b = nowMs(); m->deal(true); worst = std::max(worst, nowMs() - b); Cards c = K; const int n = c.finish(); check(n > 0 && c.done() == 52 && K.done() == 0 && K.p[0].size() == 24, "the dev deal can be won"); moves += n; } LOGT("a winnable deal takes about %d moves and is found in %.0f ms, at worst %.0f", moves / 30, (nowMs() - a0) / 30, worst); }
        m->deal(); for (auto& p : K.p) p.clear(); m->next = 99; for (int i = 0; i < 8; i++) { Spi h = {}; h.x = 40.f + i * 70; h.y = i & 1 ? 60.f + i * 20 : 470.f - i * 30; h.r = 6.f + i * .8f; h.kind = i % 3; h.tx = 900; h.ty = 200; if (i == 7) { h.x = -150; h.loose = 3; } m->sp.push_back(h); } for (int i = 0; i < 4; i++) for (int j = 0; j < 13; j++) K.p[2 + i].push_back((u8)(64 + i * 13 + j)); K.p[6] = { K.p[5].back() }; K.p[5].pop_back(); m->tidy(); check(m->won && GS.spi[1] == 1, "a full table wins"); for (int i = 0; i < 700; i++) { frames(1); int n = 0, o = 0; for (auto& e : m->sp) { n += e.flat; o += e.flat && e.out; } if (n >= 5 && o >= 1 && o < n) break; } shot("spider_win"); frames(2500);
        { int o = 0, back = 0, wild = 0; for (auto& e : m->sp) { o += e.out; back += cosf(e.roll) < -.9f; const float X = m->x + 4 + e.x, Y = m->y + 44 + e.y; wild += X < 0 || X > SW || Y < 0 || Y > SH - BAR || hypotf(e.vx, e.vy) > 30; } LOGT("dead spiders: %d of %d were knocked out of the window, %d lie on their backs, %d are not at rest", o, (int)m->sp.size(), back, wild); check(o >= 1 && back == 8 && !wild, "dead spiders come to rest on their backs, some of them outside"); }
        {   // the poses, large: falling over, then rolling, then at rest in both directions
            const int z = 5, cw = 64, ch = 60; std::vector<u32> keep = g_scr, b((size_t)cw * 8 * z * ch * 3 * z); fillB(0, 0, SW, SH, 0x3F6E72); for (int kd = 0; kd < 3; kd++) for (int i = 0; i < 8; i++) { Spi e = {}; e.r = 11.5f - kd * 1.6f; e.kind = kd; e.x = 32.f + i * cw; e.y = 32.f + kd * ch; e.dead = 9; e.flat = true; e.curl = std::min(1.f, i / 4.f); e.roll = i < 6 ? i * PI_ / 3 : PI_; e.a = i < 6 ? i * .9f : i == 6 ? 0 : PI_; e.low = i > 5; drawDead(e, 0, 0); }
            for (int y = 0; y < ch * 3 * z; y++) for (int x = 0; x < cw * 8 * z; x++) b[(size_t)y * cw * 8 * z + x] = g_scr[(size_t)(y / z) * SW + x / z]; writePng(L"test_results\\spider_dead.png", b.data(), cw * 8 * z, ch * 3 * z); g_scr = keep; }
        { Spi* o = nullptr; for (auto& e : m->sp) if (e.out) o = &e; if (o) { const int X = m->x + 4 + (int)o->x, Y = m->y + 44 + (int)o->y; const float was = o->x; IN_.mx = X < 512 ? X - 60 : X + 60; IN_.my = Y; frames(1); IN_.mx = X; IN_.my = Y; frames(3); check(fabsf(o->x - was) > 3, "a fast mouse knocks a dead spider away"); } frames(150); IN_.mx = 5; IN_.my = 600; frames(60); } check(m->flown == 52, "all cards jump off"); { int n = 0; for (auto& e : m->sp) n += e.flat; check(n == 8 && m->sp.size() == 8, "every spider is squashed, also the one that was out on the desktop: " + num(n)); } shot("spider_squashed"); m->dead = true; bnQuiet(); frames(2); }
    // Plomp Season: the models, the meadow, and a season played by a bot
    { double a = nowMs(); for (auto& i : icons()) if (!strcmp(i.s, "Plomp Season")) i.f(); frames(3); PlompWin* m = findW<PlompWin>(); check(m != nullptr, "Plomp Season opens"); shot("plomp_load"); while (!PA.ready()) Sleep(10); LOGT("Plomp Season draws its pictures in %.1f s", (nowMs() - a) / 1000); writePng(L"test_results\\plomp_meadow.png", PA.w.c.data(), PWW, PVH);
        { const int n = PA.s[0][0][0].n, W = n * 5, H = n * 4 + 130; std::vector<u32> b((size_t)W * H, 0x6C9CC8); for (int k = 0; k < PKINDS; k++) for (int r = 0; r < 4; r++) { const PSpr& s = PA.s[k][0][r == 3 ? PSN : r * 3]; for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) if (s.a[y * n + x]) b[(size_t)(r * n + y) * W + k * n + x] = s.c[y * n + x]; const PSpr& q = PA.s[k][1 + (r & 1)][0]; if (r < 2) for (int y = 0; y < q.n; y++) for (int x = 0; x < q.n; x++) if (q.a[y * q.n + x]) b[(size_t)(n * 4 + y) * W + k * n + r * 120 + x] = q.c[y * q.n + x]; } writePng(L"test_results\\plomp_cast.png", b.data(), W, H); }
        IN_.mx = 5; IN_.my = 700; frames(120); shot("plomp_title"); key(VK_RETURN); frames(1); check(m->st == PS_PLAY, "a season starts"); auto aim = [&](int x, int y) { IN_.mx = m->x + 4 + x; IN_.my = m->y + 44 + y; }; aim(360, 60); m->next = 99; m->snail = 99; for (int i = 0; i < PSHOTS + 2; i++) { IN_.press = true; frames(1); } check(m->shots == PSHOTS && !m->ammo, "seven gumballs and no more"); IN_.rpress = true; frames(1); check(m->ammo == PSHOTS, "right click fills them up"); frames(20); m->next = 0;
        auto fire = [&](Plomp& p) { int x = PlompWin::SX(p.x, PZ[p.z]) - (int)m->cam, y = PlompWin::SY(p.y, PZ[p.z]); if (x < 5 || x > PVW - 5 || y < 5 || y > PVH - 5) return false; aim(x, y); IN_.press = true; frames(1); return true; };
        { m->v.clear(); m->spawn(PK_SNAIL, 0); Plomp& s = m->v[0]; s.x = 0; m->cam = 360; m->score = 50; m->next = 99; fire(s); check(m->score == 30, "the postman costs 20"); m->v.clear(); m->spawn(PK_MURF, 1); m->v[0].x = 0; m->v[0].base = 3.4f; m->v[0].y = 3.4f; fire(m->v[0]); check(m->score == 40, "a Plomp in the middle is worth 10"); m->next = 0; m->score = m->hits = m->shots = 0; }
        int cap = 0, wait = 0; bool pic = false; while (m->st == PS_PLAY && cap++ < 9000) { IN_.mx = m->x + 364; if (!m->ammo) { IN_.rpress = true; frames(1); wait = 14; continue; } if (wait-- > 0) { frames(1); continue; } bool did = false; for (auto& p : m->v) if (!p.st && p.k != PK_SNAIL && fire(p)) { did = true; break; } wait = did ? 11 : 0; if (!did) frames(1); if (!pic && m->left < 45 && m->v.size() > 6) { pic = true; shot("plomp_play"); } if (cap == 900) m->cam = 40; if (cap == 1500) m->cam = 700; } check(m->st == PS_OVER && m->hits > 25, "a season can be played to the end"); LOGT("Plomp Season: the bot gets %d points, %d of %d shots hit", m->score, m->hits, m->shots); check(GS.plompTop == m->score, "the best score is kept"); frames(40); shot("plomp_over");
        m->start(); m->cam = 0; auto look = [&](int mat) { for (int y = 60; y < 400; y++) for (int x = 20; x < PWW - 20; x++) if (PA.w.m[y * PWW + x] == mat && PA.w.m[(y + 5) * PWW + x + 3] == mat && PA.w.m[(y + 5) * PWW + x] == mat) { m->cam = (float)clampv(x - 360, 0, PWW - PVW); aim(x - (int)m->cam, y + 3); return true; } return false; }; m->next = 99; for (int mat : { PW_POT, PW_FACE, PW_BLOCK }) { m->v.clear(); m->ammo = PSHOTS; m->lock = 0; check(look(mat), "the meadow has everything in it"); for (int i = 0; i < 3; i++) { int mx = IN_.mx, my = IN_.my; IN_.press = true; frames(1); IN_.mx = mx; IN_.my = my; } if (mat == PW_POT) check(m->v.size() >= 4, "the lid comes off the teapot"); if (mat == PW_FACE) check(m->panic > 0, "the clock doubles the points"); if (mat == PW_BLOCK) check(m->score == 30, "the blocks are worth something"); } m->dead = true; bnQuiet(); IN_.mx = 5; IN_.my = 600; frames(2); }
    sickTest(); haterisTest(); bagTest(); hooverTest(); roomTest(); leadersTest(); simpTest(); epenTest(); quarterTest(); cardsTest(); wagonTest(); musicTest(); helpLinks();
    // the mouse pointers
    mouseWindowTest();
    { const int z = 4, cw = 34 * z, W = cw * 9, H = cw * NMOUSE; std::vector<u32> b((size_t)W * H); Surf s = { b.data(), W, H, { 0, 0, W, H } }, *o = SF; SF = &s; for (int l = 0; l < NMOUSE; l++) { fillB(0, l * cw, W, cw, 0x5E8A80); for (int k = 0; k < 9; k++) { int kind = k < 7 ? k : CU_WAIT; CurImg m = curImg(kind, l, k == 7 ? 6 : k == 8 ? 8 : 2, false); check(kind == CU_WAIT || m.p[m.hy * CUS + m.hx], "the pointer points with ink"); check(osCursor(kind, l, 2, false, 2.41f) != LoadCursor(0, IDC_ARROW), "Windows takes the pointer"); m.hx = m.hy = 0; drawCur(m, k * cw + z, l * cw + z, z); } } SF = o; writePng(L"test_results\\cursors.png", b.data(), W, H);
      SetWin* w = showW<SetWin>(); GS.trails = 1; for (int i = 0; i < 14; i++) { IN_.mx = 200 + i * 34; IN_.my = 560 + (int)(40 * sinf(i * .5f)); frames(1); } check(g_cursor == CU_ARROW, "a plain arrow on the desktop"); writePng(L"test_results\\mouse_trails.png", g_scr.data(), SW, SH); GS.trails = 0; w->dead = true; frames(2); }
    // the Control Panel, its categories, and every screen saver
    { bnQuiet(); IN_.mx = 5; IN_.my = 700; auto shut = [] { for (auto& w : WINS) w->dead = true; frames(2); }; auto click = [](int x, int y, bool dbl = false) { IN_.mx = x; IN_.my = y; IN_.press = IN_.down = true; IN_.dbl = dbl; frames(1); IN_.down = false; frames(1); }; SetWin* s = showW<SetWin>(); frames(3); shot("panel"); for (int i = 0; i < (int)cats().size(); i++) { g_front = s; frames(1); const size_t n = WINS.size(); click(s->x + 212 + i % 4 * 102, s->y + 60 + i / 4 * 88, true); frames(2); check(WINS.size() == n + 1 && WINS.back()->title == cats()[i].name, str("the Control Panel opens ") + cats()[i].name); shot(("panel_" + lower(cats()[i].name)).c_str()); WINS.back()->dead = true; frames(1); } check(GS.saver == 1 && GS.svWait == 1, "a new computer waits one minute"); shut();
      auto ready = [](SaverRun& r) { for (int i = 0; i < 900 && !(r.j && r.j->ready); i++) { Sleep(10); frames(1, .001f); } return r.j && r.j->ready; }; const int tw = 256, th = 192; std::vector<u32> z((size_t)tw * 6 * th * 6); double slow = 0; for (int k = 0; k < SV_KINDS; k++) { Rng g(k + 3); Recipe r = rollSaver(g, k); check(r[R_KIND] == KD_SAVER + k, "the right saver is rolled"); double t0 = nowMs(); saverStart(r); check(ready(SV.run), str("starts: ") + KD_NAMES[KD_SAVER + k]); slow = std::max(slow, nowMs() - t0); for (int i = 0; i < 60; i++) { Sleep(15); frames(1, .015f); } check(SV.on && g_cursor == CU_NONE, "the saver has the screen"); for (int y = 0; y < th; y++) for (int x = 0; x < tw; x++) z[(size_t)(k / 6 * th + y) * tw * 6 + k % 6 * tw + x] = g_scr[(size_t)y * 4 * SW + x * 4]; SV.on = false; SV.run.stop(); } writePng(L"test_results\\savers.png", z.data(), tw * 6, th * 6); LOGT("%d screen savers, the slowest starts in %.0f ms", SV_KINDS, slow);
      DisplayWin* d = showW<DisplayWin>(); frames(2); const int px = d->x + 12, py = d->y + 54; for (int i = 0; i < 2; i++) { click(px + 40, py + 12 + 4 + (i ? 11 : 7) * 16); check(GS.saver == 2 && GS.svRec[R_KIND] == KD_SAVER + (i ? 9 : 5), "a saver can be picked from the list"); } ready(d->pre); Sleep(300); shot("display_saver"); click(px + 300, py + 300); IN_.ch = "hello gary"; frames(1); check(GS.svRec.text == "HELLO GARY", "the marquee says what you type"); check(GS.svText == "hello gary", "the words box takes typing"); ready(d->pre); for (int i = 0; i < 120; i++) { Sleep(15); frames(1, .015f); } shot("display_words"); const int L0 = GS.svRec[R_LAYOUT]; click(px + 184 + 60 + 26 + 186 + 10, py + 195); check(GS.svRec[R_LAYOUT] == (L0 + 1) % 4, "the version can be changed"); click(px + 150 + 184 + 60, py + d->h - 28 - 38 - 60); check(SV.on, "the Test button starts the saver"); const int mx = IN_.mx; ready(SV.run); for (int i = 0; i < 60; i++) { Sleep(15); frames(1, .02f); } check(SV.on, "it keeps running while nothing happens"); shot("saver_full"); IN_.mx = mx + 40; frames(1); check(!SV.on, "moving the mouse ends it"); for (int t : { 0, 2 }) { d->tab = t; shot(t ? "display_monitor" : "display_wall"); } click(px + 124 + 24 + 160 + 6, py + 275 + 6); check(GS.mask == 2, "the mask can be changed"); click(px + 124 + 24 + 6, py + 299 + 6); check(!GS.cable, "a better cable can be had"); click(px + 124 + 44 + 92 + 6, py + 214 + 6); frames(2); check(GS.res == 1 && SW == 800, "the size of the desktop can be changed"); GS.res = 2; frames(3); d->x = px - 12; d->y = py - 54; frames(1);
      g_svTest = true; frames(3); frames(290, .2f); check(!SV.on, "nothing happens before the minute is over"); frames(20, .2f); check(SV.on, "after one quiet minute the saver starts"); frames(5, .2f); IN_.keys.push_back(VK_RETURN); IN_.press = true; const size_t nw = WINS.size(); frames(1); check(!SV.on && WINS.size() == nw, "a key ends it and does nothing else"); frames(290, .2f); check(!SV.on, "and the minute starts again"); g_away = true; frames(60, .2f); check(!SV.on, "no saver while you are in another program"); g_away = false; g_svTest = false; GS.svWait = 5; d->tab = 1; shut(); bnQuiet(); }
    // how long the mouse waits for the painter
    { auto time_ = [](const char* n) { frames(5); POOL.wait(); g_timing = true; double worst = 0, sum = 0; for (int i = 0; i < 200; i++) { IN_.mx = 300 + i; IN_.my = 300 + i / 2; double a = nowMs(); T_ += 4; desktop(T_); a = nowMs() - a; sum += a; worst = std::max(worst, a); } g_timing = false; Sleep(60); LOGT("painting %-18s %.2f ms, worst %.2f ms", n, sum / 200, worst); check(sum / 200 < 6, str("slow: ") + n); }; auto shut = [] { for (auto& w : WINS) w->dead = true; frames(2); }; GS.binny = 1; time_("the desktop"); showW<SpiderWin>(); time_("Spider Solitaire"); shut(); showW<AppleWin>(); time_("Apple Eater"); shut(); { auto* m = showW<MineWin>(); m->size(2); time_("Minefinder"); m->size(0); } shut(); { auto* m = showW<PlompWin>(); frames(3); m->start(); for (int i = 0; i < 9; i++) m->spawn(i & 3, 0); time_("Plomp Season"); } shut(); g_online = true; browse("www.ggeocities.com"); time_("a web page"); shut(); g_online = false; { Roll o; o.kind = KD_TILE; o.trend = trendId("rave"); o.size = 2; Rng g(77); GS.paper = rollPic(g, o)->r; GS.hasPaper = true; time_("loud wallpaper"); GS.hasPaper = false; } frames(3); }
    check(GS.mail.size() >= 2, "first mails");
    // long lists: every page number leads somewhere, and 3 to 10 of them stand on each side
    { auto links = [](const str& u, str& t) { std::vector<str> L; DocP d = makeDoc(u); check(!d->error, "no such page: " + u); allText(d->b, t, L); return L; }; auto all = [&](const str& base, int tot) { for (int p : { 1, 2, tot / 2, tot - 1, tot, tot + 50 }) { str t; auto L = links(pageUrl(base, p), t); const int pg = clampv(p, 1, tot), R = clampv(tot / 10, 3, 10); check(t.find("[" + num(pg) + "]") != str::npos && t.find(num(pg) + " of " + num(tot)) != str::npos,"the page number shows on " + base + " " + num(p)); for (int k = std::max(1, pg - R); k <= std::min(tot, pg + R); k++) check(k == pg || std::find(L.begin(), L.end(), pageUrl(base, k)) != L.end(), "page " + num(k) + " is linked from " + base + " " + num(p)); check(pg == tot || std::find(L.begin(), L.end(), pageUrl(base, tot)) != L.end(), "the last page is linked from " + base); check(pg + R + 1 >= tot || std::find(L.begin(), L.end(), pageUrl(base, pg + R + 1)) == L.end(), "not too many numbers on " + base); } };
      for (int b = 0; b < 8; b++) all("www.forumz.net/board/" + num(b), pagesFor(900 + b * 377, 16)); all("www.shareware-barn.com", 214); all("www.ebarn.com", 640); all("www.ggeocities.com/frogplaza", 90); int many = 0; for (int i = 0; i < 60; i++) { str u = "www.forumz.net/t/" + num(300100 + i); int n = threadPages(u); many += n > 1; if (n > 1) all(u, n); } check(many > 20, "long threads have pages"); }
    pageShot("board9", "www.forumz.net/board/5?p=60"); pageShot("thread3", "www.forumz.net/t/300103?p=2"); pageShot("barn7", "www.shareware-barn.com/?p=70"); pageShot("street", "www.ggeocities.com/frogplaza?p=30"); pageShot("search2", "www.yeehaw.com/search?q=hamster&p=2"); pageShot("ebarn9", "www.ebarn.com/?p=320");
    pageShot("yeehaw", "www.yeehaw.com"); pageShot("search", "www.yeehaw.com/search?q=hamster"); pageShot("forumz", "www.forumz.net"); pageShot("board", "www.forumz.net/board/3"); pageShot("thread", "www.forumz.net/t/2"); pageShot("thread2", "www.forumz.net/t/300112"); pageShot("starlat", "www.forumz.net/t/starla"); pageShot("barn", "www.shareware-barn.com"); pageShot("toaster", "www.ratemytoaster.com/rate/4?you=8"); pageShot("ebarn", "www.ebarn.com"); pageShot("quiz", "www.quizbarn.com/q/4/4/77"); pageShot("quizq", "www.quizbarn.com/q/4/1/2"); pageShot("hamster", "www.runninghamster.com"); pageShot("secret", "www.runninghamster.com/secret.html"); pageShot("oracle", "www.ask-the-oracle.com/?q=where+is+starla"); pageShot("warez", "www.warez-attic.net"); pageShot("ringc", "www.webring.net"); pageShot("button", "www.bigredbutton.com/3"); pageShot("cam", "www.coffee-cam.edu"); pageShot("ggsoft", "www.ggsoft.com"); pageShot("starla", "home.compuswerve.net/~starla97"); pageShot("end", "www.the-end.net"); pageShot("404", "www.the-end.net/x"); GS.ended = true; pageShot("last", "www.the-end.net/last.html"); GS.ended = false; pageShot("geo", "www.ggeocities.com");
    static const int KK[] = { SK_HOME, SK_SHOP, SK_DIARY, SK_POEMS, SK_TOP, SK_BUILD, SK_FILES, SK_CLUB, SK_TRUTH, SK_MUSEUM, SK_NOTES }; for (int k : KK) { int got = 0; for (int t = k * 3; t < k * 3 + NTOPIC && got < (k ? 1 : 5); t++) for (int i = 0; i < RINGN && got < (k ? 1 : 5); i++) { str u = lowUrl(t % NTOPIC, i); if (siteOf(u).kind == k) { char b[32]; snprintf(b, 32, "k%d_%d", k, got++); pageShot(b, u); t++; break; } } } { str u = lowUrl(5, 3); for (const char* s : { "about", "gallery", "links", "guestbook", "diary", "poems", "files" }) pageShot((str("sub_") + s).c_str(), u + "/" + s + ".html"); }
    // use the computer
    browse("www.yeehaw.com"); frames(60); shot("dial"); frames(160); check(g_online, "the modem connects"); Nav* n = findW<Nav>(); check(n && n->url() == "www.yeehaw.com", "home page after dialing"); for (int i = 0; i < 25; i++) { n->go("act:random"); frames(1); forget(); } n->step(-1); check(n->hi == (int)n->hist.size() - 2, "back works"); n->go("some words", true); check(has(n->url(), "search?q=some+words"), "words are searched"); n->go("www.forumz.net/t/4"); n->v.d->fields[0] = "i have the same problem with a goose"; n->go("act:post"); frames(300, .1f); check(GS.posts["www.forumz.net/t/4"].size() >= 2, "bots answer posts"); shot("nav");
    n->go("home.compuswerve.net/~starla97/guestbook.html"); n->v.d->fields[0] = "hello starla"; size_t m0 = GS.mail.size(); n->go("act:sign"); frames(2); check(GS.mail.size() == m0 + 1 && GS.mail[0].from == "starla97", "starla answers"); for (int i : { 0, 1, 2, 3, 6 }) n->go("act:piece:" + num(i)); frames(2); for (auto& w : WINS) if (dynamic_cast<MsgWin*>(w.get())) w->dead = true; frames(2); ChatWin* c = showW<ChatWin>(); frames(60, .2f); chatSay(0, "has anyone seen starla"); chatSay(0, "why is it so quiet"); frames(40, .15f); check(GS.piece[5], "the lobby gives its letter"); for (auto& w : WINS) if (dynamic_cast<MsgWin*>(w.get())) w->dead = true; g_front = c; shot("chat"); c->dead = true;
    { Rng g(5); static const int K[] = { KD_WORD, KD_ICON3D, KD_FACE, KD_SIG, KD_STICKER, KD_BLINKIE, KD_PICTURE, KD_BADGE }; for (int i = 0; i < 14; i++) { Roll o; o.kind = K[i % 8]; o.text = "USB ZONE"; keepPic(rollPic(g, o)); } } GS.guests.push_back("cool_goose\tnice page, too many gifs, add more"); GS.pageTitle = "USB WIZARD ZONE"; showW<PageWin>(); shot("maker"); findW<PageWin>()->dead = true; pageShot("mine", MY_URL); MailWin* mw = showW<MailWin>(); frames(2); mw->show((int)GS.mail.size() - 2); shot("mail"); mw->dead = true; showW<NoteWin>(); showW<SetWin>(); if (auto* s = findW<SetWin>()) { s->x = 560; s->y = 420; } shot("notes"); findW<NoteWin>()->dead = findW<SetWin>()->dead = true;
    openDownload("super_frog_world.exe"); openDownload("free_pizza_screensaver.exe"); frames(200, .1f); check(GS.games.size() == 2, "downloads finish"); showW<FilesWin>(); shot("files"); for (auto& w : WINS) if (!dynamic_cast<Nav*>(w.get())) w->dead = true; frames(2); static const char* const GG[] = { "super_frog_world.exe", "pizza_invaders.exe", "duck_breaker.exe", "hungry_snail.exe", "castle_skull.exe", "turbo_banana.exe", "starla.exe" }; for (int i = 0; i < 7; i++) { GameWin* g = new GameWin(gameOf(GG[i])); check(g->g.g.type == (i == 6 ? GT_MAZE : i), str("type of ") + GG[i]); openW(g); frames(2); POOL.wait(); if (i == 0) shot("game_title"); g->g.bot = 1; g->g.go(1); frames(i == 0 ? 200 : i == 3 ? 500 : 280); str nm = "game" + num(i); shot(nm.c_str()); if (i == 6) { for (int k = 0; k < 9000 && g->g.st != GS_NAG; k++) { if (g->g.st == GS_DEAD) g->g.go(1); frames(1); } check(GS.piece[4], "winning starla.exe gives its letter"); check(pieces() == 7, "seven letters"); for (auto& w : WINS) if (dynamic_cast<MsgWin*>(w.get())) w->dead = true; g_front = g; shot("game_nag"); g->g.serial = "1337-gary-9"; key(VK_RETURN); frames(1); check(g->g.lvl == 2 && GS.serial, "the serial number opens level 2"); } g->dead = true; frames(2); } memset(HELD, 0, sizeof HELD);
    n->go("www.the-end.net"); n->v.d->fields[0] = "goodbye"; n->go("act:end"); check(GS.ended && has(n->url(), "last.html"), "the last page opens"); for (int k = 1; k <= 5; k++) { infect(k); frames(150); str nm = "virus" + num(k); shot(nm.c_str()); frames(200, .1f); check(!VIR.kind, "viruses leave"); } for (auto& w : WINS) if (!dynamic_cast<Nav*>(w.get())) w->dead = true; { Roll o; o.kind = KD_TILE; o.trend = trendId("rave"); o.size = 2; Rng g(77); GS.paper = rollPic(g, o)->r; GS.hasPaper = true; } n->go(lowUrl(5, 2)); n->w = 760; n->h = 600; ImWin* im = openW(new ImWin); g_front = im; for (int i = 0; i < 2; i++) openW(new AdWin); shot("busy");
    { State a = GS; auto seen = g_visited; a.hush.push_back("tab\there"); a.spiBack = 5; a.wgBest = 777; a.simp = { 3, 1, 4, 1, 5 }; a.epBest = 91; a.epDone = 2; a.epPlays = 6;a.wgGraves = { { 640, "Kevin", "a bee", "IT WAS HIS\tBEE" } }; GS = a; std::wstring od = g_dir; g_dir = L"test_results"; g_quiet = false; g_saveNow = true; saveState(); g_quiet = true; GS = State(); g_visited.clear(); loadState(); g_dir = od; bool same = GS.nick == a.nick && GS.gifs.size() == a.gifs.size() && GS.mail.size() == a.mail.size() && GS.mail[0].body == a.mail[0].body && GS.games.size() == a.games.size() && GS.posts == a.posts && GS.books == a.books && GS.hush == a.hush && GS.marks == a.marks && GS.guests == a.guests && GS.ended && GS.serial && GS.hasPaper && GS.metBinny == a.metBinny && GS.appleTop == a.appleTop && GS.appleLvl == a.appleLvl && !memcmp(GS.minePlays, a.minePlays, sizeof a.minePlays) && !memcmp(GS.mineFound, a.mineFound, sizeof a.mineFound) && !memcmp(GS.spi, a.spi, sizeof a.spi) && GS.spiBack == a.spiBack && GS.wgBest == a.wgBest && GS.simp == a.simp && GS.epBest == a.epBest && GS.epDone == a.epDone && GS.epPlays == a.epPlays &&GS.wgGraves.size() == a.wgGraves.size() && GS.wgGraves.back().line == a.wgGraves.back().line && GS.wgGraves.back().mile == a.wgGraves.back().mile && GS.plompTop == a.plompTop && GS.sick == a.sick && GS.hateris == a.hateris && GS.hateTop == a.hateTop && GS.hateLines == a.hateLines && GS.hatePlays == a.hatePlays && GS.bagTop == a.bagTop && GS.bagRank == a.bagRank && GS.bagPlays == a.bagPlays && GS.hvBest == a.hvBest && GS.hvDone == a.hvDone && GS.hvPlays == a.hvPlays && GS.rmBest == a.rmBest && GS.rmDone == a.rmDone && GS.rmPlays == a.rmPlays && GS.wlWon == a.wlWon && GS.wlLost == a.wlLost &&GS.saver == 2 && GS.svWait == 5 && GS.mask == a.mask && GS.cable == a.cable && GS.qual == a.qual && GS.hdr == a.hdr && GS.res == a.res && GS.keepIn == a.keepIn && GS.svText == a.svText && sameRec(GS.svRec, a.svRec) && GS.mailNo == a.mailNo && !memcmp(GS.piece, a.piece, 7) && g_visited.size() == seen.size(); for (size_t i = 0; same && i < a.gifs.size(); i++) same = !memcmp(GS.gifs[i].v, a.gifs[i].v, sizeof a.gifs[i].v) && GS.gifs[i].text == a.gifs[i].text; check(same, "a saved computer comes back the same"); }
    for (auto& w : WINS) w->dead = true; GS.hasPaper = false; frames(2); deskSizes(); browse("www.hamster2000.com"); frames(60); television(hi); POOL.stop(); LOGT("%s, %d problems, %.1f s", g_bad ? "NOT GOOD" : "ALL GOOD", g_bad, (nowMs() - t0) / 1000); fclose(g_log); return g_bad ? 1 : 0;
}
