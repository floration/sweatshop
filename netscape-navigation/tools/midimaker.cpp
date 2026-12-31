// midimaker.cpp - a little program that build.bat runs before it builds the game.
//   midimaker make   writes every .mid file in music\ again, from the scores and the song texts, composes the rest, measures how loud
//                    everything is and looks for mistakes
//   midimaker pack   puts all .mid files of music\ and the composed songs into obj\z\music.raw, which goes into the exe
// The composed songs (src\compose.h) are never written to music\: they come out the same every time. Their texts are in obj\composed.
#include "../src/score.h"
#include "../src/compose.h"
#include "../src/musiclib.h"
#define NOMINMAX
#include <windows.h>
#include "../src/synth.h"
#include <atomic>
#include <cstdarg>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <thread>
namespace fs = std::filesystem; typedef std::string str; typedef std::vector<uint8_t> Bytes;
static FILE* g_log; static int g_bad = 0;
static void say(const char* f, ...) { va_list a; va_start(a, f); char b[2048]; vsnprintf(b, sizeof b, f, a); va_end(a); puts(b); if (g_log) { fputs(b, g_log); fputc('\n', g_log); } }
static void bad(const str& s) { g_bad++; say("MUSIC FAIL %s", s.c_str()); }
static Bytes readBytes(const fs::path& p) { std::ifstream f(p, std::ios::binary); return Bytes((std::istreambuf_iterator<char>(f)), {}); }
static str readText(const fs::path& p) { const Bytes b = readBytes(p); str o; for (char c : b) if (c != '\r') o += c; return o; }
static void writeBytes(const fs::path& p, const Bytes& b) { fs::create_directories(p.parent_path()); std::ofstream f(p, std::ios::binary); f.write((const char*)b.data(), (std::streamsize)b.size()); if (!f) bad("can not write " + p.string()); }
static std::vector<str> cut(const str& s, char d) { std::vector<str> v; str c; for (char k : s) if (k == d) { v.push_back(c); c.clear(); } else c += k; v.push_back(c); return v; }
static str trim(str s) { while (!s.empty() && (unsigned char)s.back() <= ' ') s.pop_back(); size_t i = 0; while (i < s.size() && (unsigned char)s[i] <= ' ') i++; return s.substr(i); }
static str mmss(double s) { char b[24]; snprintf(b, sizeof b, "%d:%02d", (int)s / 60, (int)s % 60); return b; }
static std::vector<fs::path> texts(const char* dir) { std::vector<fs::path> v; for (auto& f : fs::directory_iterator(dir)) if (f.path().extension() == ".txt" && f.path().stem() != "README") v.push_back(f.path()); std::sort(v.begin(), v.end()); return v; }
// on at most 8 threads, and only when nobody else wants the computer
template <class F> static void each(int n, F work) {
    std::atomic<int> next{ 0 }; std::vector<std::thread> t; const int k = std::clamp((int)std::thread::hardware_concurrency() / 2, 1, 8);
    for (int i = 0; i < k; i++) t.emplace_back([&] { SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST); for (int j; (j = next++) < n;) work(j); }); for (auto& x : t) x.join();
}

// ------------------------------------------------------------------ the scores
static std::map<str, str> composers() { std::map<str, str> m; for (auto& l : cut(readText("music/scores/list.txt"), '\n')) if (l.compare(0, 3, "in ") == 0) { const size_t b = l.find('|'); for (auto& w : cut(l.substr(b + 1), ',')) m[trim(w)] = trim(l.substr(3, b - 3)); } return m; }   // who belongs to which genre
static void classical() {
    struct Entry { str file, who, title; LyOptions o; }; std::vector<Entry> all; const auto genre = composers();
    for (auto& line : cut(readText("music/scores/list.txt"), '\n')) {
        const str l = trim(line); if (l.empty() || l[0] == '#' || l.compare(0, 3, "in ") == 0) continue;
        if (l.compare(0, 4, "use ") == 0) { if (!all.empty()) all.back().o.use = l.substr(4); continue; }
        const auto p = cut(l, '|'); if (p.size() < 4) { bad("list.txt: " + l); continue; }
        Entry e; e.file = trim(p[0]); e.who = trim(p[1]); e.title = trim(p[2]); if (!genre.count(e.who)) bad("list.txt: no genre for " + e.who);
        for (auto& w : cut(trim(p[3]), ' ')) {
            const size_t q = w.find('='); const str k = w.substr(0, q), v = q == str::npos ? "" : w.substr(q + 1);
            if (k == "bpm") e.o.bpm = atof(v.c_str()); else if (k == "pedal") e.o.pedal = atof(v.c_str()); else if (k == "cut") e.o.cut = atof(v.c_str()); else if (k == "triangle") e.o.triangle = atoi(v.c_str());
            else if (k == "norepeat") e.o.norepeat = true; else if (k == "appog") e.o.appog = true; else if (k == "onetempo") e.o.oneTempo = true; else if (k == "even") e.o.even = true;
            else if (k == "prog" || k == "vol") for (auto& d : cut(v, ',')) (k == "prog" ? e.o.prog : e.o.vol).push_back(atoi(d.c_str()));
            else if (k == "tempo") for (auto& t : cut(v, ',')) e.o.tempos.push_back({ atof(t.c_str()), atof(t.substr(t.find(':') + 1).c_str()) });
            else if (!k.empty()) bad("list.txt does not know " + k);
        }
        all.push_back(e);
    }
    size_t bytes = 0;
    for (auto& e : all) {
        Score s; s.load(readText("music/scores/" + e.file + ".ly")); s.play(e.o); if (s.notes.empty()) { bad("no notes in " + e.file); continue; }
        const Bytes b = s.write(e.title, e.who).bytes(); bytes += b.size(); writeBytes("music/Classical/" + e.who + " - " + e.title + ".mid", b);
        const Song g = readMidi(b.data(), b.size()); str t, u; int low = 127, high = 0; double most = 0, least = 1e9; for (auto& n : s.notes) { low = std::min(low, n.key); high = std::max(high, n.key); }
        for (size_t i = 0; i < s.trackName.size(); i++) { int c = 0; for (auto& n : s.notes) c += n.track == (int)i; char q[96]; snprintf(q, sizeof q, " %s:%d/%.6g", s.trackName[i].c_str(), c, s.trackEnd[i]); t += q; if (c) { most = std::max(most, s.trackEnd[i]); least = std::min(least, s.trackEnd[i]); } }
        for (auto& w : s.unknown) u += " " + w.first + "x" + std::to_string(w.second);
        say("%-22s %5d notes %s %6d bytes keys %d-%d |%s%s", e.file.c_str(), g.notes, mmss(g.len).c_str(), (int)b.size(), low, high, t.c_str(), u.empty() ? "" : (" | UNKNOWN" + u).c_str());
        if (!g.ok || g.notes != (int)s.notes.size()) bad(e.file + ": the file can not be read again");
        if (low < 21 || high > 108) bad(e.file + ": notes outside of the keyboard");
        if (most - least > 1.01) bad(e.file + ": the staffs are not equally long");
    }
    say("classical: %d files, %d KB", (int)all.size(), (int)(bytes / 1024));
}

// ------------------------------------------------------------------ the first song of every genre, made by hand
static void demos() {
    std::set<str> made; size_t bytes = 0; double shortest = 1e9, longest = 0; int count = 0;
    for (auto& p : texts("music/songs")) {
        SongText t; t.read(readText(p));
        for (auto& s : t.songs) {
            for (auto& w : s.wrong) bad(s.genre + ": " + w);
            if (s.file.empty()) continue;
            const str name = "music/" + s.folder + "/" + s.genre + " - " + s.title + ".mid"; if (!made.insert(s.genre).second) bad("twice: " + s.genre);
            writeBytes(name, s.file); const Song g = readMidi(s.file.data(), s.file.size()); bytes += s.file.size(); count++; shortest = std::min(shortest, g.len); longest = std::max(longest, g.len);
            int now = 0; for (auto& e : g.ev) if ((e.st & 0xF0) == 0x90) now += e.b ? 1 : -1;
            if (s.harsh * 12 > s.held) { str w; for (auto& x : s.where) w += " " + x.first + ","; say("  rubs: %s, %d of %d long notes:%s", s.genre.c_str(), s.harsh, s.held, w.c_str()); }
            if (!g.ok || g.len < 50 || g.len > 200) bad(s.genre + " is " + mmss(g.len) + " long"); if (now) bad(s.genre + ": notes that never end");
        }
    }
    say("songs made by hand: %d files, %d KB, from %s to %s", count, (int)(bytes / 1024), mmss(shortest).c_str(), mmss(longest).c_str());
}

// ------------------------------------------------------------------ the other eleven
struct Written { str folder, genre, title, text; Bytes file; int tries = 0; };
static std::vector<Written> compose_(bool loud) {
    std::vector<compose::Source> src; std::map<str, str> folder; for (auto& p : texts("music/songs")) for (auto& s : compose::readSources(readText(p))) src.push_back(s);
    for (auto& s : src) folder[s.genre] = s.folder; std::map<str, compose::Style> style; std::vector<str> wrong;
    for (auto& p : texts("music/styles")) for (auto& s : compose::readStyles(readText(p), p.stem().string(), wrong)) { if (style.count(s.genre)) bad("music/styles: twice " + s.genre); if (!folder.count(s.genre)) bad("music/styles: no song for " + s.genre); if (s.titles.size() != 11) bad(s.genre + " has " + std::to_string(s.titles.size()) + " titles"); style[s.genre] = s; }
    for (auto& w : wrong) bad("music/styles: " + w);
    const compose::Pool pool = compose::makePool(src); struct Job { const compose::Source* s; const compose::Style* y; int n; }; std::vector<Job> jobs; std::set<str> names;
    for (auto& s : src) { const auto y = style.find(s.genre); if (y == style.end()) { bad("music/styles has no line for " + s.genre); continue; } names.insert(s.genre + s.title); for (int k = 1; k <= (int)y->second.titles.size(); k++) { if (!names.insert(s.genre + y->second.titles[k - 1]).second) bad(s.genre + " has this title twice: " + y->second.titles[k - 1]); jobs.push_back({ &s, &y->second, k }); } }
    std::vector<Written> all(jobs.size()); std::vector<DemoSong> songs(jobs.size());
    each((int)jobs.size(), [&](int i) { Written& w = all[i]; const Job& j = jobs[i]; songs[i] = compose::make(*j.s, *j.y, pool, j.n, w.text, &w.tries); w.folder = j.s->folder; w.genre = j.s->genre; w.title = j.y->titles[j.n - 1]; w.file = songs[i].file; });
    int tries = 0, rubs = 0, most = 0; double shortest = 1e9, longest = 0, sum = 0; std::map<str, str> dump; std::set<Bytes> seen; std::map<str, int> hard;
    for (size_t i = 0; i < all.size(); i++) {
        const Written& w = all[i]; const DemoSong& d = songs[i]; const str who = w.genre + " - " + w.title; for (auto& x : d.wrong) bad(who + ": " + x); dump[w.folder] += w.text + "\n"; tries += w.tries; most = std::max(most, w.tries); if (w.tries > 15) hard[w.genre]++;
        if (w.file.empty()) { bad("no song came out: " + who); continue; }
        const Song g = readMidi(w.file.data(), w.file.size()); shortest = std::min(shortest, g.len); longest = std::max(longest, g.len); sum += g.len; int now = 0; for (auto& e : g.ev) if ((e.st & 0xF0) == 0x90) now += e.b ? 1 : -1;
        if (!g.ok || g.len < 50 || g.len > 200) bad(who + " is " + mmss(g.len) + " long"); if (now) bad(who + ": notes that never end"); if (d.harsh * 14 > d.held) { rubs++; if (loud) say("  rubs: %s, %d of %d long notes", who.c_str(), d.harsh, d.held); }
        Bytes notes; for (auto& e : g.ev) if ((e.st & 0xF0) == 0x90 && e.b && (e.st & 15) != 9) notes.push_back(e.a); if (!seen.insert(notes).second) bad("the same notes as another song: " + who);
    }
    say("composed: %d songs for %d genres, from %s to %s, %.1f hours, %.1f tries each and at most %d, %d of them rub", (int)all.size(), (int)style.size(), mmss(shortest).c_str(), mmss(longest).c_str(), sum / 3600, tries / std::max(1.0, (double)all.size()), most, rubs);
    if (loud) { str h; for (auto& x : hard) h += " " + x.first + " " + std::to_string(x.second) + ","; if (!h.empty()) say("  many tries:%s", h.c_str()); for (auto& x : dump) writeBytes("obj/composed/" + x.first + ".txt", Bytes(x.second.begin(), x.second.end())); }
    return all;
}

// ------------------------------------------------------------------ everything together
struct File { str folder, genre, name; Bytes b; bool demo = true; };
static std::vector<File> everything(const std::vector<Written>& made) {
    std::vector<File> v; const auto genre = composers(); std::vector<fs::path> files; for (auto& f : fs::recursive_directory_iterator("music")) if (f.path().extension() == ".mid") files.push_back(f.path());
    for (auto& p : files) { File f; f.folder = p.parent_path().filename().string(); f.name = p.filename().string(); f.b = readBytes(p); f.genre = f.name.substr(0, f.name.find(" - ")); if (f.folder == "Classical" && genre.count(f.genre)) { f.genre = genre.at(f.genre); f.demo = false; } v.push_back(f); }
    for (auto& w : made) v.push_back({ w.folder, w.genre, w.genre + " - " + w.title + ".mid", w.file, true });
    std::sort(v.begin(), v.end(), [](const File& a, const File& b) { return a.folder != b.folder ? a.folder < b.folder : a.genre != b.genre ? a.genre < b.genre : a.name < b.name; }); return v;
}
// how loud each song has to be played, into music\loudness.txt
static void loudness(const std::vector<File>& all) {
    GmSet set; set.load(); if (!set.real) { say("no gm.dls here, the loudness stays as it was"); return; }
    std::vector<float> v(all.size()); each((int)all.size(), [&](int i) { const Song g = readMidi(all[i].b.data(), all[i].b.size()); if (g.ok) v[i] = songLevel(g, set); });
    str o; float low = 99, high = 0; for (size_t i = 0; i < all.size(); i++) { char q[16]; snprintf(q, sizeof q, "%.2f\t", v[i]); o += q + all[i].name + "\n"; low = std::min(low, v[i]); high = std::max(high, v[i]); }
    writeBytes("music/loudness.txt", Bytes(o.begin(), o.end())); say("loudness: played %.2f to %.2f times as loud", low, high);
}
// changes when anything changes that the packed music is made of
static str keyOf() {
    uint64_t h = 1469598103934665603ull; auto add = [&](const fs::path& p) { for (uint8_t c : readBytes(p)) { h ^= c; h *= 1099511628211ull; } }; for (const char* d : { "music/songs", "music/styles" }) for (auto& p : texts(d)) add(p);
    for (const char* p : { "music/loudness.txt", "music/scores/list.txt", "src/compose.h", "src/songs.h", "src/midifile.h", "src/musiclib.h", "tools/midimaker.cpp" }) add(p);
    std::vector<fs::path> m; for (auto& f : fs::recursive_directory_iterator("music")) if (f.path().extension() == ".mid") m.push_back(f.path()); std::sort(m.begin(), m.end()); for (auto& p : m) add(p); return std::to_string(h);
}
static void pack() {
    const str key = keyOf(); if (fs::exists("obj/z/music.raw") && readText("obj/z/music.key") == key) { say("music: nothing has changed"); return; }
    const std::vector<File> files = everything(compose_(false)); std::map<str, double> level; for (auto& l : cut(readText("music/loudness.txt"), '\n')) { const size_t t = l.find('\t'); if (t != str::npos) level[l.substr(t + 1)] = atof(l.c_str()); }
    std::vector<Bytes> pieces(1); str list; size_t notes = 0; int genres = 0, silent = 0;
    for (size_t i = 0; i < files.size();) {
        std::vector<MusicFile> all; const size_t from = i;
        for (; i < files.size() && files[i].folder == files[from].folder && files[i].genre == files[from].genre; i++) {
            const File& q = files[i]; MusicFile f; const Song g = readMidi(q.b.data(), q.b.size()); if (!g.ok || !loadTracks(q.b, f.mid)) { bad("not a MIDI file: " + q.name); continue; }
            const size_t dash = q.name.find(" - "); const str title = g.title.empty() ? q.name.substr(dash == str::npos ? 0 : dash + 3) : g.title; f.file = q.name; silent += level[q.name] <= 0;
            char n[96]; snprintf(n, sizeof n, "\t%d\t%.2f\t%d\t%d\n", (int)(g.len * 1000), level[q.name], q.demo, (int)(q.b.size() / 1024 + 1)); list += std::to_string(pieces.size()) + "\t" + q.folder + "\t" + q.genre + "\t" + q.name + "\t" + title + "\t" + g.author + n; all.push_back(std::move(f));
        }
        const Bytes raw = MusicPack().pack(all); const auto again = MusicPack().unpack(raw); genres++;
        for (size_t k = 0; k < all.size(); k++) {            // what comes out must be what went in
            const Bytes a = all[k].mid.bytes(); MidiOut m; const bool ok = k < again.size() && again[k].file == all[k].file; if (ok) m = again[k].mid;
            const Bytes b = m.bytes(); const Song x = readMidi(a.data(), a.size()), y = readMidi(b.data(), b.size()); notes += x.notes;
            if (!ok || x.notes != y.notes || x.ev.size() != y.ev.size() || std::fabs(x.len - y.len) > .01) bad("changed by packing: " + all[k].file);
        }
        pieces.push_back(raw);
    }
    if (silent) bad("nobody has measured how loud " + std::to_string(silent) + " songs are: put the word music into obj\\autotest");
    pieces[0].assign(list.begin(), list.end()); Bytes o; auto le = [&](size_t v) { for (int i = 0; i < 4; i++) o.push_back((uint8_t)(v >> 8 * i)); }; le(pieces.size()); for (auto& p : pieces) le(p.size()); for (auto& p : pieces) o.insert(o.end(), p.begin(), p.end());
    writeBytes("obj/z/music.raw", o); if (!g_bad) writeBytes("obj/z/music.key", Bytes(key.begin(), key.end())); say("music: %d MIDI files in %d genres with %d notes, %d KB before packing", (int)files.size(), genres, (int)notes, (int)(o.size() / 1024));
}
int main(int n, char** v) {
    const str what = n > 1 ? v[1] : "pack";
    if (what == "make") { g_log = fopen("obj/music.log", "w"); classical(); demos(); const auto made = compose_(true); if (!g_bad) loudness(everything(made)); say("%s", g_bad ? "MUSIC FAIL" : "MUSIC GOOD"); if (g_log) fclose(g_log); return 0; }
    pack(); return g_bad ? 1 : 0;
}
