// midimaker.cpp - a little program that build.bat runs before it builds the game.
//   midimaker make   writes every .mid file in music\ again, from the scores and the song texts, and looks for mistakes
//   midimaker pack   puts all .mid files of music\ into obj\z\music.raw, which goes into the exe
#include "../src/score.h"
#include "../src/songs.h"
#include "../src/musiclib.h"
#define NOMINMAX
#include <windows.h>
#include "../src/synth.h"
#include <cstdarg>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
namespace fs = std::filesystem; typedef std::string str; typedef std::vector<uint8_t> Bytes;
static FILE* g_log; static int g_bad = 0;
static void say(const char* f, ...) { va_list a; va_start(a, f); char b[2048]; vsnprintf(b, sizeof b, f, a); va_end(a); puts(b); if (g_log) { fputs(b, g_log); fputc('\n', g_log); } }
static void bad(const str& s) { g_bad++; say("MUSIC FAIL %s", s.c_str()); }
static str readText(const fs::path& p) { std::ifstream f(p, std::ios::binary); str s((std::istreambuf_iterator<char>(f)), {}), o; for (char c : s) if (c != '\r') o += c; return o; }
static void writeBytes(const fs::path& p, const Bytes& b) { fs::create_directories(p.parent_path()); std::ofstream f(p, std::ios::binary); f.write((const char*)b.data(), (std::streamsize)b.size()); if (!f) bad("can not write " + p.string()); }
static std::vector<str> cut(const str& s, char d) { std::vector<str> v; str c; for (char k : s) if (k == d) { v.push_back(c); c.clear(); } else c += k; v.push_back(c); return v; }
static str trim(str s) { while (!s.empty() && (unsigned char)s.back() <= ' ') s.pop_back(); size_t i = 0; while (i < s.size() && (unsigned char)s[i] <= ' ') i++; return s.substr(i); }
static str mmss(double s) { char b[24]; snprintf(b, sizeof b, "%d:%02d", (int)s / 60, (int)s % 60); return b; }

static void classical() {
    struct Entry { str file, who, title; LyOptions o; }; std::vector<Entry> all;
    for (auto& line : cut(readText("music/scores/list.txt"), '\n')) {
        const str l = trim(line); if (l.empty() || l[0] == '#') continue;
        if (l.compare(0, 4, "use ") == 0) { if (!all.empty()) all.back().o.use = l.substr(4); continue; }
        const auto p = cut(l, '|'); if (p.size() < 4) { bad("list.txt: " + l); continue; }
        Entry e; e.file = trim(p[0]); e.who = trim(p[1]); e.title = trim(p[2]);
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
static void demos() {
    std::set<str> made; size_t bytes = 0; double shortest = 1e9, longest = 0; int count = 0;
    std::vector<fs::path> files; for (auto& f : fs::directory_iterator("music/songs")) if (f.path().extension() == ".txt" && f.path().stem() != "README") files.push_back(f.path());
    std::sort(files.begin(), files.end());
    for (auto& p : files) {
        SongText t; t.read(readText(p));
        for (auto& s : t.songs) {
            for (auto& w : s.wrong) bad(s.genre + ": " + w);
            if (s.file.empty()) continue;
            const str name = "music/" + s.folder + "/" + s.genre + " - " + s.title + ".mid"; if (!made.insert(name).second) bad("twice: " + name);
            writeBytes(name, s.file); const Song g = readMidi(s.file.data(), s.file.size()); bytes += s.file.size(); count++; shortest = std::min(shortest, g.len); longest = std::max(longest, g.len);
            int now = 0, most = 0; for (auto& e : g.ev) if ((e.st & 0xF0) == 0x90) { now += e.b ? 1 : -1; most = std::max(most, now); }
            say("%-22s %-22s %5d notes %s %6d bytes, at most %d at once", s.folder.c_str(), s.genre.c_str(), g.notes, mmss(g.len).c_str(), (int)s.file.size(), most);
            if (s.harsh * 12 > s.held) { str w; for (auto& x : s.where) w += " " + x.first + ","; say("  rubs: %s, %d of %d long notes:%s", s.genre.c_str(), s.harsh, s.held, w.c_str()); }
            if (!g.ok || g.len < 50 || g.len > 200) bad(s.genre + " is " + mmss(g.len) + " long"); if (now) bad(s.genre + ": notes that never end");
        }
    }
    say("demo songs: %d files, %d KB, from %s to %s", count, (int)(bytes / 1024), mmss(shortest).c_str(), mmss(longest).c_str());
}
static std::vector<fs::path> midis() { std::vector<fs::path> v; for (auto& f : fs::recursive_directory_iterator("music")) if (f.path().extension() == ".mid") v.push_back(f.path()); std::sort(v.begin(), v.end()); return v; }
// how loud each song has to be played, into music\loudness.txt
static void loudness() {
    GmSet set; set.load(); if (!set.real) { say("no gm.dls here, the loudness stays as it was"); return; }
    str o; double low = 99, high = 0; for (auto& p : midis()) { std::ifstream in(p, std::ios::binary); const Bytes b((std::istreambuf_iterator<char>(in)), {}); const Song g = readMidi(b.data(), b.size()); if (!g.ok) continue; const float v = songLevel(g, set); char q[16]; snprintf(q, sizeof q, "%.2f\t", v); o += q + p.filename().string() + "\n"; low = std::min<double>(low, v); high = std::max<double>(high, v); }
    writeBytes("music/loudness.txt", Bytes(o.begin(), o.end())); say("loudness: played %.2f to %.2f times as loud", low, high);
}
static void pack() {
    std::vector<MusicFile> all; const std::vector<fs::path> files = midis();
    std::map<str, double> level; for (auto& l : cut(readText("music/loudness.txt"), '\n')) { const size_t t = l.find('\t'); if (t != str::npos) level[l.substr(t + 1)] = atof(l.c_str()); }
    for (auto& p : files) {
        std::ifstream in(p, std::ios::binary); const Bytes b((std::istreambuf_iterator<char>(in)), {}); MusicFile f; const Song g = readMidi(b.data(), b.size());
        if (!g.ok || !loadTracks(b, f.mid)) { bad("not a MIDI file: " + p.string()); continue; }
        f.folder = p.parent_path().filename().string(); f.file = p.filename().string(); f.title = g.title.empty() ? p.stem().string() : g.title; f.by = g.author; f.len = g.len; f.demo = f.folder != "Classical"; f.level = level[f.file]; all.push_back(std::move(f));
    }
    const Bytes raw = MusicPack().pack(all); const auto again = MusicPack().unpack(raw); size_t notes = 0;
    for (size_t i = 0; i < all.size(); i++) {                // what comes out must be what went in
        const Bytes a = all[i].mid.bytes(); MidiOut m; const bool ok = i < again.size() && again[i].file == all[i].file; if (ok) m = again[i].mid;
        const Bytes b = m.bytes(); const Song x = readMidi(a.data(), a.size()), y = readMidi(b.data(), b.size()); notes += x.notes;
        if (!ok || x.notes != y.notes || x.ev.size() != y.ev.size() || std::fabs(x.len - y.len) > .01) bad("changed by packing: " + all[i].file);
    }
    fs::create_directories("obj/z"); writeBytes("obj/z/music.raw", raw); say("music: %d MIDI files with %d notes, %d KB before packing", (int)all.size(), (int)notes, (int)(raw.size() / 1024));
}
int main(int n, char** v) {
    const str what = n > 1 ? v[1] : "pack";
    if (what == "make") { g_log = fopen("obj/music.log", "w"); classical(); demos(); loudness(); say("%s", g_bad ? "MUSIC FAIL" : "MUSIC GOOD"); if (g_log) fclose(g_log); return 0; }
    pack(); return g_bad ? 1 : 0;
}
