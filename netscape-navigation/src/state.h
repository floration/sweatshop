// state.h - everything that is remembered between visits, and its save file
#pragma once
#include "doc.h"
#include "words.h"

struct Mail { str from, subj, body; bool read = false; };
struct Game1 { str slug, name; int type = 0, motif = 0, virus = 0, beat = 0; u64 seed = 0; int kb = 0; };
struct WgGrave { int mile = 0; str name, cause, line; };   // a tombstone in The Wagon Queen
struct AchSave { long long when = 0; int n = 0; };         // an achievement: when it was earned (0: not yet), how far along it is
struct Folk { int met = 0, mood = 0, tales = 0; std::map<str, str> you; };   // somebody you have talked with: how often, how much they like you, and what they know about you. See brain.h
struct Letter { str to, subj, body; bool nudge = false; double t = 0; };     // on its way to somebody, who will answer at t. nudge: you have not answered them. See mailer.h
struct Down { str name, shot; Recipe r; };                 // a picture in Images\downloads. shot: it is a screenshot of that game, otherwise the recipe makes it
static const int WG_GRAVES = 12;  // so many of them are remembered
static const int SPI_BACKS = 16;  // how many card backs Spider Solitaire has: cardbacks.h
static struct State {
    int spiBack = 0;               // the one that was chosen
    std::map<str, AchSave> ach;    // by the names in achieve_list.h
    str nick = "NEW USER"; std::vector<Recipe> gifs; std::vector<u8> onPage; str pageTitle = "My Home Page", pageText = "Welcome to my page! It is new."; int pageTrend = 0, pagePaper = 1; double hits = 3; std::vector<str> guests;
    std::vector<std::pair<str, str>> marks; std::map<str, std::vector<str>> posts, books; std::vector<Game1> games; std::vector<Mail> mail; bool piece[7] = {}; bool ended = false, serial = false, started = false; int speed = 1, vol = 6, music = 1, crt = 1, pages = 0, wall = 0; Recipe paper; bool hasPaper = false; int mailNo = 0, binny = 1, metBinny = 0, appleTop = 0, appleLvl = 5, mineLvl = 0, minePlays[3] = {}, mineFound[3] = {}, spi[3] = {}, plompTop = 0, mouse = 0, trails = 0; std::vector<str> hush;
    std::map<str, Folk> folk; std::vector<Mail> sent; std::vector<Letter> letters;   // by name or address; what you have written; what is on its way
    int mask = 1, cable = 1, qual = 0, hdr = 1;   // the television: 0 dots, 1 stripes, 2 slots; whether the signal is as bad as its cable; quality, 0 finds out by itself; HDR where the monitor has it
    int res = 0, keepIn = 1;   // the size of the desktop, a row of MODES; whether the pointer has to stay on the glass
    int trailLen = 2;          // how long the pointer trail is, a place in TRAILS; whether there is one at all is trails
    int sick = 0, hateris = 0, hateTop = 0, hateLines = 0, hatePlays = 0;   // how often Binny has thrown up; whether Hateris came out, and how it went
    long long bagTop = 0; int bagRank = 0, bagPlays = 0;   // Face Baguette
    int hvBest = 0, hvDone = 0, hvPlays = 0;                 // Hoover!: the best time in seconds, how many days were finished, how many begun
    int rmBest = 0, rmDone = 0, rmPlays = 0;                 // Room: the same
    int hell = 0, booby = 0;                                 // what the calculator has given away: Room and Boobies are on the desktop
    int bbOcean = 1, bbBest = 0, bbTop = 0;                  // Boobies: the ocean that is next, the last one that was emptied, the best score
    int jugo[5] = {}, jugoDone = 0;                          // Jugo: the best score of each game, how often the last one was finished
    int gzBest = 0, gzDone = 0, gzFar = 0;                   // Glizzy's World: the most rizz left after nine holes, how often they were finished, how many holes were played at the most
    std::vector<Down> downs;
    int epBest = 0, epDone = 0, epPlays = 0;                // Epenstein3D: the same
    int mongTop = 0, mongWon = 0;                            // Mong: the most answers in one argument, how many were won
    int wlWon = 0, wlLost = 0;                              // World Leaders
    int wgBest = 0, wgRuns = 0, wgWins = 0; std::vector<WgGrave> wgGraves;   // The Wagon Queen; the last stones that were put up beside the road
    std::vector<int> simp;                                   // SimpCity 2027: the whole town, see ScTown::pack()
    std::vector<int> quarter;                                // After-Life: the day, the weeks, then six numbers for each day, see QuarterWin::keepWeek()
    std::vector<int> desk;                                   // After-Life: what was done to his desk this week, see QuarterWin::keepDesk()
    struct Bios { int cpu = 1, quick = 0, friends = 0, order = 0, toaster = 0; } bios;   // what was chosen behind F1: bios.h
    int saver = 1, svWait = 1; str svText; Recipe svRec;   // saver: 0 none, 1 a different one every time, 2 the one in svRec; svWait in minutes
} GS;
static const char SEVEN[8] = "GOODBYE";
static const char* const MY_URL = "www.ggeocities.com/lobby/1337";
static int pieces() { int n = 0; for (bool b : GS.piece) n += b; return n; }
static std::wstring g_dir;

static str enc(const str& s) { str o; for (char c : s) { if (c == '\n') o += "\\n"; else if (c == '\\') o += "\\\\"; else if (c == '\t') o += "\\t"; else o += c; } return o; }
static str dec(const str& s) { str o; for (size_t i = 0; i < s.size(); i++) if (s[i] == '\\' && i + 1 < s.size()) { i++; o += s[i] == 'n' ? '\n' : s[i] == 't' ? '\t' : s[i]; } else o += s[i]; return o; }
static str recStr(const Recipe& r) { str o = enc(r.text) + "\t" + enc(r.text2); for (int v : r.v) o += "\t" + num(v); return o; }
static std::vector<str> tabs(const str& s) { std::vector<str> o(1); for (char c : s) if (c == '\t') o.push_back(""); else o.back() += c; return o; }
static bool recOf(const std::vector<str>& f, size_t a, Recipe& r) { if (f.size() < a + 2 + R_AMT) return false; r.text = dec(f[a]); r.text2 = dec(f[a + 1]); for (int i = 0; i < R_N; i++) r.v[i] = a + 2 + i < f.size() ? atoi(f[a + 2 + i].c_str()) : 0;   // saves from before the screen savers have fewer numbers
 r.v[R_KIND] = clampv(r.v[R_KIND], 0, KD_COUNT - 1); r.v[R_TREND] = clampv(r.v[R_TREND], 0, NTREND - 1); for (int i = 0; i < R_N; i++) r.v[i] = clampv(r.v[i], 0, std::max(1, fieldCount(r, i)) - 1); return true; }
// The disk can be slow, so a thread of its own writes the file; the last save, when the computer is turned off, waits for it.
static bool g_saveNow = false;
static void writeSave(str o) {
    static std::mutex disk, q; static std::condition_variable cv; static str next; static bool have = false, up = false; auto put = [](const str& s) { std::wstring f = g_dir + L"\\doorways97.sav", t = f + L".tmp"; if (writeFile(t, std::vector<u8>(s.begin(), s.end()))) MoveFileExW(t.c_str(), f.c_str(), MOVEFILE_REPLACE_EXISTING); };
    if (g_saveNow) { { std::lock_guard<std::mutex> l(q); have = false; } std::lock_guard<std::mutex> d(disk); put(o); return; }
    { std::lock_guard<std::mutex> l(q); next = std::move(o); have = true; } if (!up) { up = true; std::thread([put] { for (;;) { { std::unique_lock<std::mutex> l(q); cv.wait(l, [] { return have; }); } std::lock_guard<std::mutex> d(disk); str s; { std::lock_guard<std::mutex> l(q); if (!have) continue; have = false; s.swap(next); } put(s); } }).detach(); } cv.notify_one();
}
static void saveState() {
    if (g_quiet) return; str o = "netnav 1\n"; auto L = [&](const str& k, const str& v) { o += k + "\t" + v + "\n"; }; L("nick", enc(GS.nick)); L("title", enc(GS.pageTitle)); L("text", enc(GS.pageText));
    L("nums", num(GS.pageTrend) + "\t" + num(GS.pagePaper) + "\t" + num((long long)GS.hits) + "\t" + num(GS.ended) + "\t" + num(GS.serial) + "\t" + num(GS.speed) + "\t" + num(GS.vol) + "\t" + num(GS.music) + "\t" + num(GS.crt) + "\t" + num(GS.pages) + "\t" + num(GS.mailNo) + "\t" + num(GS.started) + "\t" + num(GS.binny) + "\t" + num(GS.metBinny)); L("apple", num(GS.appleTop) + "\t" + num(GS.appleLvl)); { str m = num(GS.mineLvl); for (int i = 0; i < 3; i++) m += "\t" + num(GS.minePlays[i]) + "\t" + num(GS.mineFound[i]); L("mine", m); } L("plomp", num(GS.plompTop)); L("mouse", num(GS.mouse) + "\t" + num(GS.trails) + "\t" + num(GS.keepIn) + "\t" + num(GS.trailLen)); L("tube", num(GS.mask) + "\t" + num(GS.cable) + "\t" + num(GS.qual) + "\t" + num(GS.hdr) + "\t" + num(GS.res)); L("clock", num((int)g_clockShift)); L("saver", num(GS.saver) + "\t" + num(GS.svWait) + "\t" + enc(GS.svText)); if (GS.saver == 2) L("saverpic", recStr(GS.svRec)); L("spider", num(GS.spi[0]) + "\t" + num(GS.spi[1]) + "\t" + num(GS.spi[2]) + "\t" + num(GS.spiBack)); for (auto& h : GS.hush) L("hush", enc(h)); str p; for (bool b : GS.piece) p += b ? '1' : '0'; L("piece", p); if (GS.hasPaper) L("paper", recStr(GS.paper));
    L("hateris", num(GS.sick) + "\t" + num(GS.hateris) + "\t" + num(GS.hateTop) + "\t" + num(GS.hateLines) + "\t" + num(GS.hatePlays));
    L("baguette", num(GS.bagTop) + "\t" + num(GS.bagRank) + "\t" + num(GS.bagPlays));
    L("hoover1", num(GS.hvBest) + "\t" + num(GS.hvDone) + "\t" + num(GS.hvPlays));
    L("room", num(GS.rmBest) + "\t" + num(GS.rmDone) + "\t" + num(GS.rmPlays));
    L("calc", num(GS.hell) + "\t" + num(GS.booby));
    L("boobies", num(GS.bbOcean) + "\t" + num(GS.bbBest) + "\t" + num(GS.bbTop));
    { str m = num(GS.jugoDone); for (int i : GS.jugo) m += "\t" + num(i); L("jugo", m); }
    L("glizzy", num(GS.gzBest) + "\t" + num(GS.gzDone) + "\t" + num(GS.gzFar));
    for (auto& d : GS.downs) L("down", enc(d.name) + "\t" + enc(d.shot) + "\t" + recStr(d.r));
    L("epen", num(GS.epBest) + "\t" + num(GS.epDone) + "\t" + num(GS.epPlays));
    L("mong", num(GS.mongTop) + "\t" + num(GS.mongWon));
    L("leaders", num(GS.wlWon) + "\t" + num(GS.wlLost));
    L("wagon", num(GS.wgBest) + "\t" + num(GS.wgRuns) + "\t" + num(GS.wgWins));
    if (!GS.simp.empty()) { str v; for (int i : GS.simp) v += (v.empty() ? "" : "\t") + num(i); L("simp", v); }
    if (!GS.quarter.empty()) { str v; for (int i : GS.quarter) v += (v.empty() ? "" : "\t") + num(i); L("quarter", v); }
    if (!GS.desk.empty()) { str v; for (int i : GS.desk) v += (v.empty() ? "" : "\t") + num(i); L("desk", v); }
    L("bios", num(GS.bios.cpu) + "\t" + num(GS.bios.quick) + "\t" + num(GS.bios.friends) + "\t" + num(GS.bios.order) + "\t" + num(GS.bios.toaster));
    int folks = 0; for (auto& q : GS.folk) if (q.second.met && folks++ < 400) { str v = enc(q.first) + "\t" + num(q.second.met) + "\t" + num(q.second.mood) + "\t" + num(q.second.tales); for (auto& y : q.second.you) v += "\t" + enc(y.first) + "\t" + enc(y.second); L("folk", v); }
    for (auto& m : GS.sent) L("sent", enc(m.from) + "\t" + enc(m.subj) + "\t" + enc(m.body)); for (auto& m : GS.letters) L("letter", enc(m.to) + "\t" + enc(m.subj) + "\t" + enc(m.body) + "\t" + num(m.nudge));
    for (auto& a : GS.ach) L("achieved", enc(a.first) + "\t" + num(a.second.when) + "\t" + num(a.second.n));
    for (auto& g : GS.wgGraves) L("grave", num(g.mile) + "\t" + enc(g.name) + "\t" + enc(g.cause) + "\t" + enc(g.line));
    for (size_t i = 0; i < GS.gifs.size(); i++) L("gif", num(GS.onPage[i]) + "\t" + recStr(GS.gifs[i])); for (auto& g : GS.guests) L("guest", enc(g)); for (auto& m : GS.marks) L("mark", enc(m.first) + "\t" + enc(m.second)); for (auto& q : GS.posts) for (auto& s : q.second) L("post", enc(q.first) + "\t" + enc(s)); for (auto& q : GS.books) for (auto& s : q.second) L("book", enc(q.first) + "\t" + enc(s));
    for (auto& g : GS.games) L("game", enc(g.slug) + "\t" + num(g.beat)); for (auto& m : GS.mail) L("mail", num(m.read) + "\t" + enc(m.from) + "\t" + enc(m.subj) + "\t" + enc(m.body)); int n = 0; for (auto& v : g_visited) if (n++ < 3000) L("seen", enc(v.first));
    writeSave(std::move(o));
}
static Game1 gameOf(const str& slug);
static void loadState() {
    // The game used to be called Netscape Navigation: a computer from then is still in netnav.sav, and the first line of the file never changed.
    FILE* h = _wfopen((g_dir + L"\\doorways97.sav").c_str(), L"rb"); if (!h) h = _wfopen((g_dir + L"\\netnav.sav").c_str(), L"rb"); if (!h) return; str s; char b[8192]; size_t n; while ((n = fread(b, 1, sizeof b, h)) > 0) s.append(b, n); fclose(h); if (s.compare(0, 8, "netnav 1")) return;
    for (auto& l : split(s, '\n')) {
        auto f = tabs(l); if (f.size() < 2) continue; const str& k = f[0]; auto N = [&](size_t i) { return i < f.size() ? atoi(f[i].c_str()) : 0; };
        if (k == "nick") GS.nick = dec(f[1]); else if (k == "title") GS.pageTitle = dec(f[1]); else if (k == "text") GS.pageText = dec(f[1]); else if (k == "nums") { GS.pageTrend = clampv(N(1), 0, NWEB - 1); GS.pagePaper = N(2); GS.hits = N(3); GS.ended = N(4); GS.serial = N(5); GS.speed = clampv(N(6), 0, 2); GS.vol = clampv(N(7), 0, 10); GS.music = N(8); GS.crt = N(9); GS.pages = N(10); GS.mailNo = N(11); GS.started = N(12); if (f.size() > 14) { GS.binny = N(13); GS.metBinny = N(14); } } else if (k == "apple") { GS.appleTop = std::max(0, N(1)); GS.appleLvl = clampv(N(2), 1, 9); } else if (k == "mine") { GS.mineLvl = clampv(N(1), 0, 2); for (int i = 0; i < 3; i++) { GS.minePlays[i] = std::max(0, N(2 + i * 2)); GS.mineFound[i] = std::max(0, N(3 + i * 2)); } } else if (k == "spider") { for (int i = 0; i < 3; i++) GS.spi[i] = std::max(0, N(1 + i)); GS.spiBack = clampv(N(4), 0, SPI_BACKS - 1); } else if (k == "plomp") GS.plompTop = std::max(0, N(1)); else if (k == "mouse") { GS.mouse = clampv(N(1), 0, 3); GS.trails = N(2) != 0; if (f.size() > 3) GS.keepIn = N(3) != 0; if (f.size() > 4) GS.trailLen = clampv(N(4), 0, 4); } else if (k == "hush") GS.hush.push_back(dec(f[1]));
        else if (k == "hateris") { GS.sick = std::max(0, N(1)); GS.hateris = N(2) != 0; GS.hateTop = std::max(0, N(3)); GS.hateLines = std::max(0, N(4)); GS.hatePlays = std::max(0, N(5)); }
        else if (k == "baguette") { GS.bagTop = std::max(0ll, atoll(f[1].c_str())); GS.bagRank = clampv(N(2), 0, 9); GS.bagPlays = std::max(0, N(3)); }
        else if (k == "hoover" || k == "hoover1") { GS.hvBest = k == "hoover" ? 0 : std::max(0, N(1)); GS.hvDone   /* "hoover": a time from when every kitchen was a different one */ = std::max(0, N(2)); GS.hvPlays = std::max(0, N(3)); }
        else if (k == "room") { GS.rmBest = std::max(0, N(1)); GS.rmDone = std::max(0, N(2)); GS.rmPlays = std::max(0, N(3)); }
        else if (k == "folk" && f.size() > 4) { Folk q; q.met = std::max(0, N(2)); q.mood = clampv(N(3), -9, 6); q.tales = std::max(0, N(4)); for (size_t i = 5; i + 1 < f.size(); i += 2) q.you[dec(f[i])] = dec(f[i + 1]); GS.folk[dec(f[1])] = q; }
        else if (k == "sent" && f.size() > 3) GS.sent.push_back({ dec(f[1]), dec(f[2]), dec(f[3]), true });
        else if (k == "letter" && f.size() > 4) GS.letters.push_back({ dec(f[1]), dec(f[2]), dec(f[3]), N(4) != 0, 0 });
        else if (k == "calc") { GS.hell = N(1) != 0; GS.booby = N(2) != 0; }
        else if (k == "boobies") { GS.bbOcean = clampv(N(1), 1, 9999); GS.bbBest = std::max(0, N(2)); GS.bbTop = std::max(0, N(3)); }
        else if (k == "jugo") { GS.jugoDone = std::max(0, N(1)); for (int i = 0; i < 5; i++) GS.jugo[i] = std::max(0, N(2 + i)); }
        else if (k == "glizzy") { GS.gzBest = std::max(0, N(1)); GS.gzDone = std::max(0, N(2)); GS.gzFar = clampv(N(3), 0, 9); }
        else if (k == "down") { Down d; if (f.size() > 3 && recOf(f, 3, d.r)) { d.name = dec(f[1]); d.shot = dec(f[2]); GS.downs.push_back(d); } }
        else if (k == "epen") { GS.epBest = std::max(0, N(1)); GS.epDone = std::max(0, N(2)); GS.epPlays = std::max(0, N(3)); }
        else if (k == "mong") { GS.mongTop = clampv(N(1), 0, 100); GS.mongWon = std::max(0, N(2)); }
        else if (k == "leaders"){ GS.wlWon = std::max(0, N(1)); GS.wlLost = std::max(0, N(2)); }
        else if (k == "wagon") { GS.wgBest = std::max(0, N(1)); GS.wgRuns = std::max(0, N(2)); GS.wgWins = std::max(0, N(3)); }
        else if (k == "simp") { GS.simp.clear(); for (size_t i = 1; i < f.size(); i++) GS.simp.push_back(N(i)); }
        else if (k == "quarter") { GS.quarter.clear(); for (size_t i = 1; i < f.size() && i < 64; i++) GS.quarter.push_back(std::max(0, N(i))); }
        else if (k == "desk") { GS.desk.clear(); for (size_t i = 1; i < f.size() && i < 9000; i++) GS.desk.push_back(N(i)); }
        else if (k == "grave"&& f.size() > 4 && (int)GS.wgGraves.size() < WG_GRAVES) GS.wgGraves.push_back({ clampv(N(1), 0, 2000), dec(f[2]), dec(f[3]), dec(f[4]) });
        else if (k == "achieved" && f.size() > 3) GS.ach[dec(f[1])] = { std::max(0ll, atoll(f[2].c_str())), std::max(0, N(3)) };
        else if (k == "bios") GS.bios = { clampv(N(1), 0, 5), N(2) != 0, N(3) != 0, clampv(N(4), 0, 2), N(5) != 0 };
        else if (k == "clock") g_clockShift = dayWrap(N(1));
        else if (k == "tube") { GS.mask = clampv(N(1), 0, 2); GS.cable = N(2) != 0; if (f.size() > 4) { GS.qual = clampv(N(3), 0, 3); GS.hdr = N(4) != 0; } if (f.size() > 5) GS.res = clampv(N(5), 0, NMODE - 1); } else if (k == "saver") { GS.saver = clampv(N(1), 0, 2); if (GS.saver == 2) GS.saver = 1; GS.svWait = clampv(N(2), 1, 60); if (f.size() > 3) GS.svText = dec(f[3]); } else if (k == "saverpic") { if (recOf(f, 1, GS.svRec) && svKind(GS.svRec[R_KIND]) && GS.svRec[R_TREND] < NWEB) GS.saver = 2; }
        else if (k == "piece") for (int i = 0; i < 7 && i < (int)f[1].size(); i++) GS.piece[i] = f[1][i] == '1'; else if (k == "paper") GS.hasPaper = recOf(f, 1, GS.paper); else if (k == "gif") { Recipe r; if (recOf(f, 2, r)) { GS.gifs.push_back(r); GS.onPage.push_back((u8)N(1)); } }
        else if (k == "guest") GS.guests.push_back(dec(f[1])); else if (k == "seen") g_visited[dec(f[1])] = 1; else if (k == "game") { Game1 g = gameOf(dec(f[1])); g.beat = N(2); GS.games.push_back(g); } else if (f.size() > 2 && k == "mark") GS.marks.push_back({ dec(f[1]), dec(f[2]) }); else if (f.size() > 2 && k == "post") GS.posts[dec(f[1])].push_back(dec(f[2])); else if (f.size() > 2 && k == "book") GS.books[dec(f[1])].push_back(dec(f[2])); else if (f.size() > 4 && k == "mail") GS.mail.push_back({ dec(f[2]), dec(f[3]), dec(f[4]), N(1) != 0 });
    }
}
