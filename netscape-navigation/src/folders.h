// folders.h - what one finds on a server when nobody has written a page: "Index of /stuff", and the files in there. Part of site.h.
//
// Every address that begins with one of the names in FOLDERS, or ends like a file, has something. The same address always has the same.
// The texts are in web\zonefiles.txt:
//   ~~~ dir texts
//   passwords.txt ~ first line / second line / / after an empty one
// The name decides what it is: a name that is on the list has its text, any other gets one of them.
#pragma once

static const char* const FOLDERS[] = { "stuff", "old", "private", "pub", "tmp", "backup", "misc", "upload", "old_site", "new", "new2", "pics", "files", "warez", "music", "do_not_open", "temp", "archive", "work", "test", "zips", "logs", "dads_stuff", "homework", "scans" };
static const char* const FILE_ENDS[] = { "txt", "log", "nfo", "bak", "doc", "jpg", "gif", "exe", "mid", "wav", "zip", "dat" };
static str lastOf(const str& path) { const size_t a = path.rfind('/'); return a == str::npos ? path : path.substr(a + 1); }
static str endOf(const str& file) { const size_t a = file.rfind('.'); return a == str::npos ? str() : file.substr(a + 1); }
static bool isFolder(const str& w) { for (auto f : FOLDERS) if (w == f) return true; return false; }
static bool isFile(const str& f) { const str e = endOf(f); for (auto q : FILE_ENDS) if (e == q) return true; return false; }
static str folderOf(const Site& s) { Rng g(s.seed + 1201); return FOLDERS[g.i(cnt(FOLDERS))]; }   // the one this site has lying around
static bool showsFolder(const Site& s) { return s.seed / 61 % 5 == 0; }

struct Entry { str file, date, size, words; };
static str entryKind(const str& f) {
    if (f.back() == '/') return "[DIR]"; const str e = endOf(f);
    return e == "jpg" || e == "gif" ? "[IMG]" : e == "mid" || e == "wav" ? "[SND]" : e == "exe" ? "[EXE]" : e == "zip" ? "[ZIP]" : e == "html" || e == "htm" || e == "txt" || e == "log" || e == "nfo" ? "[TXT]" : "[   ]";
}
static str padded(str s, size_t n) { if (s.size() > n) s = s.substr(0, n - 2) + ".."; s.resize(n, ' '); return s; }
static str padLeft(const str& s, size_t n) { return s.size() >= n ? s : str(n - s.size(), ' ') + s; }
static void entryRow(Pg& p, const str& root, const Entry& e) {
    const str name = padded(e.file, 24); size_t used = name.find_last_not_of(' ') + 1; p.code(entryKind(e.file) + " "); const str to = root + "/" + (e.file.back() == '/' ? e.file.substr(0, e.file.size() - 1) : e.file);
    p.href = to; p.code(name.substr(0, used)); p.href.clear(); p.code(name.substr(used) + " " + padded(e.date, 16) + " " + padLeft(e.size, 6) + (e.words.empty() ? "" : "  " + e.words)).br();
}
static void entryHead(Pg& p) { p.code("      Name                     Last modified      Size  Description").br(); p.hr(); }
static DocP bareDoc(const str& url, const str& title) { auto d = std::make_shared<Doc>(); d->url = url; d->title = title; d->bg = 0xFFFFFF; d->fg = 0; d->seed = hashStr(url); return d; }

static str fileText(const str& name) {
    static std::map<str, str> named; static std::vector<str> all;
    if (all.empty()) for (auto& l : guestLines("dir texts")) { const size_t c = l.find(" ~ "); if (c == str::npos) continue; named[trim(l.substr(0, c))] = l.substr(c + 3); all.push_back(l.substr(c + 3)); }
    auto it = named.find(name); return it != named.end() ? it->second : all.empty() ? str("(empty)") : all[hashStr(name) % all.size()];
}
static const std::vector<str>& textNames() { static std::vector<str> v; if (v.empty()) for (auto& l : guestLines("dir texts")) { const size_t c = l.find(" ~ "); if (c != str::npos) v.push_back(trim(l.substr(0, c))); } return v; }
static void typedText(Pg& p, const str& t, size_t wide = 76) {   // the way a text file looks in the browser. " / " is a new line
    for (auto& raw : cells(swapAll(swapAll(t, " / / ", " /  / "), " / ", "\n"), '\n')) { str l; for (auto& w : split(trim(raw), ' ')) { if (!l.empty() && l.size() + 1 + w.size() > wide) { p.code(l).br(); l.clear(); } l += (l.empty() ? "" : " ") + w; } p.code(l.empty() ? " " : l).br(); }
}
static str fileDate(Rng& g) { static const char* const M[] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" }; char b[32]; snprintf(b, sizeof b, "%02d-%s-9%d %02d:%02d", 1 + g.i(28), M[g.i(12)], g.ch(.7f) ? 7 : 6, g.i(24), g.i(60)); return b; }
static str fileSize(const str& f, Rng& g) { const str e = endOf(f); if (f.back() == '/') return "-"; if (e == "exe") return num(gameOf(f).kb) + "k"; if (e == "jpg" || e == "gif") return num(4 + g.i(60)) + "k"; if (e == "zip" || e == "wav") return g.ch(.2f) ? "1.4M" : num(40 + g.i(900)) + "k"; return num(1 + g.i(9)) + "k"; }

// what lies in a folder nobody has described
static std::vector<Entry> folderList(const Site& s, const str& path) {
    Rng g(hashStr(s.root + "/" + path) + 5); std::vector<str> f; const int depth = path.empty() ? 0 : 1 + (int)std::count(path.begin(), path.end(), '/');
    auto add = [&](const str& n) { if (std::find(f.begin(), f.end(), n) == f.end()) f.push_back(n); };
    if (depth < 4) for (int i = 0, n = g.i(depth ? 3 : 4); i < n; i++) add(str(FOLDERS[g.i(cnt(FOLDERS))]) + "/");
    const auto& T = textNames(); for (int i = 0, n = 2 + g.i(5); i < n && !T.empty(); i++) add(T[g.i((int)T.size())]);
    static const char* const SHOTS = "dog|cat|me|car|party|holiday|kitchen|dsc|scan|untitled|new|new_new|mom|the_lake|proof|ex|garage|before|after|blurry";
    const str shot = pick(SHOTS, g); if (g.ch(.75f)) for (int i = 1, n = 1 + g.i(6); i <= n; i++) add(shot + (i < 10 ? "0" : "") + num(i) + ".jpg");
    for (int i = 0, n = g.i(4); i < n; i++) { str m = MOTIFS[g.ch(.4f) ? s.motif : g.i(NMOTIF)].name; for (char& c : m) if (!isalnum((u8)c)) c = '_'; add(m + (g.ch(.3f) ? num(g.i(9)) : "") + ".gif"); }
    if (g.ch(.5f)) add(gameSlug(g, -1, g.ch(.35f))); if (g.ch(.3f)) add(pick("track|untitled|love|final|final2|organ|sadsong|hold_music", g) + num(1 + g.i(9)) + ".mid"); if (g.ch(.35f)) add(pick("everything|do_not_delete|photos|book|proof|taxes|my_novel|sounds", g) + ".zip"); if (g.ch(.18f)) add(pick("noise|laugh|door|grandma|mystery", g) + ".wav");
    std::sort(f.begin(), f.end(), [](const str& a, const str& b) { const bool x = a.back() == '/', y = b.back() == '/'; return x != y ? x : a < b; });
    std::vector<Entry> o; for (auto& n : f) o.push_back({ n, fileDate(g), fileSize(n, g), g.ch(.07f) ? pick("do not open|the good one|ask first|broken|not mine|???|keep!!|is this yours|loud", g) : "" }); return o;
}
static DocP folderPage(const Site& s, const str& url, const std::vector<Entry>& list, const str& note = "") {
    const str path = s.path; auto d = bareDoc(url, "Index of /" + path); Pg p(d); Rng g(s.seed + 1202); p.said = true;
    p.h("Index of /" + path, 28); p.gap(6); entryHead(p);
    if (!path.empty()) { p.code("[<--] "); const size_t a = path.rfind('/'); p.href = a == str::npos ? s.root : s.root + "/" + path.substr(0, a); p.code("Parent Directory"); p.href.clear(); p.br(); }
    const str base = s.root + (path.empty() ? "" : "/" + path); for (auto& e : list) entryRow(p, base, e);
    p.hr(); if (!note.empty()) { p.t(note).br(); } p.t("<i>" + pick("Apache-ish 0.9|Server: Doris|Barn/1.1 (Wood)|a computer under a desk", g) + " at " + s.root + " Port 80</i>"); return d;
}
static DocP filePage(const Site& s, const str& url, const str& file) {
    auto d = bareDoc(url, file); Pg p(d); p.said = true; const str e = endOf(file), stem = lower(file.substr(0, file.rfind('.'))); const u64 h = hashStr(url); Rng g(h);
    if (e == "jpg") {                                      // the name says what is on it, if the camera knows the word
        int kind = -1; for (int k = KD_CAM; k < KD_SMILE && kind < 0; k++) if (has(stem, swapAll(KD_NAMES[k], " ", "_").c_str())) kind = k;
        static const struct { const char* w; int k; } MORE[] = { { "me", KD_C_PORTRAIT }, { "mom", KD_C_PORTRAIT }, { "ex", KD_C_PORTRAIT }, { "car", KD_C_CAR }, { "garage", KD_C_CAR }, { "holiday", KD_C_BEACH } };
        if (kind < 0) for (auto& m : MORE) if (stem.compare(0, strlen(m.w), m.w) == 0) { kind = m.k; break; }
        if (kind < 0) kind = has(stem, "party") ? camKindOf("house party") : has(stem, "lake") ? camKindOf("boats") : has(stem, "kitchen") ? camKindOf("food") : KD_CAM + g.i(KD_SMILE - KD_CAM);
        Recipe r = camRecipe(s, kind, h); if (has(stem, "blurry")) r[R_GOOF] = 1; p.pic(camPic(r, g.ch(.2f), 4)); return d;
    }
    if (e == "gif") { str w = stem; while (!w.empty() && isdigit((u8)w.back())) w.pop_back(); int m = -1; for (int i = 0; i < NMOTIF && m < 0; i++) { str q = MOTIFS[i].name; for (char& c : q) if (!isalnum((u8)c)) c = '_'; if (q == w) m = i; } Roll o; o.kind = g.ch(.5f) ? KD_ICON : g.ch(.5f) ? KD_ICON3D : KD_PICTURE; o.motif = o.motif2 = m < 0 ? g.i(NMOTIF) : m; o.own = true; if (o.kind == KD_ICON) o.size = 9; p.pic(rollPic(g, o)); return d; }
    if (e == "mid" || e == "wav") { d->bg = 0xC0C0C0; d->tune = h | 1; p.center().gap(40).beg(300, 12, 2, 0x808080).cell(0, 0x000000, 1); p.t("<c=40E060><b>" + file + "</b></c>").br(); p.t("<c=40E060><blink>PLAYING</blink></c>").br(2); p.t("<c=208030>|> || [] <<</c>"); p.end().p(); p.t("<small>There is no way to turn it down from here.</small>"); return d; }
    if (e == "zip" || e == "dat") {
        str junk = "PK"; for (int i = 0; i < 900; i++) junk += g.ch(.12f) ? ' ' : (char)(33 + g.i(90)); for (char& c : junk) if (c == '{' || c == '}' || c == '<' || c == '/') c = '~'; typedText(p, junk, 90); p.gap(8);
        p.t("<small>Your browser does not know what this is, so it has shown you all of it.</small>"); return d;
    }
    typedText(p, swapAll(fileText(file), "{ME}", GS.nick)); return d;
}
static DocP homeFolder(const Site& s, const str& url) {    // the front page of an SK_INDEX: the pages of the site lie between everything else
    Site q = s; q.path.clear(); auto v = folderList(q, ""); Rng g(s.seed + 1203); std::vector<Entry> own; for (auto& p : subsOf(s)) own.push_back({ p.file, fileDate(g), num(2 + g.i(20)) + "k", "" });
    v.insert(std::find_if(v.begin(), v.end(), [](const Entry& e) { return e.file.back() != '/'; }), own.begin(), own.end());
    return folderPage(q, url, v, pick("(index.html is coming)|(my brother deleted the front page)|(there is no front page. this is the page.)|(please close the door)||", g));
}
// nullptr: this address is not a folder and not a file
static DocP folderDoc(const Site& s, const str& url) {
    if (s.path.empty()) return nullptr; const str last = lastOf(s.path), top = s.path.substr(0, s.path.find('/'));
    if (isFile(last)) return filePage(s, url, last);
    if (!isFolder(top) || std::count(s.path.begin(), s.path.end(), '/') > 5) return nullptr;
    if ((last == "private" || last == "do_not_open") && hashStr(url) % 2) { auto d = bareDoc(url, "403 Forbidden"); Pg p(d); p.said = true; p.h("403 Forbidden", 32); p.t("You do not have permission to look into /" + s.path + "."); p.p(); p.t("Somebody has written this down: you, the time, and how your mouse was moving."); p.p(); p.hr(); p.t("<i>" + s.owner + " at " + s.root + "</i>  -  {" + s.root + "|I am sorry}"); return d; }
    return folderPage(s, url, folderList(s, s.path));
}
