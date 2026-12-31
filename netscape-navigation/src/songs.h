// songs.h - turns the short song texts in music\songs into MIDI files. How such a text is written stands in music\songs\README.txt.
// Only tools\midimaker.cpp uses this.
#pragma once
#include "midifile.h"
#include <set>
#include <sstream>

struct DemoSong {
    std::string folder, genre, title; std::vector<std::string> wrong; std::vector<uint8_t> file; double bpm = 120;
    int held = 0, harsh = 0; std::map<std::string, int> where;   // long melody notes, and those that rub against the chord
};
class SongText {
public:
    struct Chord { int root = 0, bass = -1; std::vector<int> iv; };                 // iv: semitones above the root
    std::vector<DemoSong> songs;
    void read(const std::string& all) {
        std::istringstream in(all); std::string l; int row = 0;
        while (std::getline(in, l)) {
            row++; while (!l.empty() && (unsigned char)l.back() <= ' ') l.pop_back();
            if (l.empty() || l[0] == ';') continue;
            if (l[0] == '#') { finish(); begin(l.substr(1)); continue; }
            if (!open) continue;
            now = l; line(l);
        }
        finish();
    }

private:
    struct Inst { std::string name; int prog = 0, vol = 96, pan = 64, oct = 0, gate = 92, echo = 0, vib = 0; bool duck = false, glides = false; int track = 0, ch = 0; };
    struct Pat { char kind = 0; int inst = -1; std::string s; std::vector<std::pair<int, std::string>> drums; };
    struct Part { int bars = 0; std::string chords; std::vector<std::string> pats; int up = 0, from = 100, to = 100; bool fill = false, roll = false, crash = false, stop = false; };
    bool open = false; std::string now; DemoSong song; double bpm = 120, swing = 0; int kit = 0, perBeat = 4, perBar = 16, key = 9, swingOf = 1; bool noEnd = false; std::vector<int> scale;
    std::vector<Inst> inst; std::map<std::string, std::vector<std::vector<Chord>>> prog; std::map<std::string, Pat> pat; std::vector<Part> parts; std::string lastDrum;
    void bad(const std::string& s) { song.wrong.push_back(s + (now.empty() ? "" : ": " + now)); }
    static std::string trimmed(std::string s) { while (!s.empty() && (unsigned char)s.back() <= ' ') s.pop_back(); size_t i = 0; while (i < s.size() && (unsigned char)s[i] <= ' ') i++; return s.substr(i); }
    static std::vector<std::string> words(const std::string& s) { std::istringstream in(s); std::vector<std::string> v; std::string w; while (in >> w) v.push_back(w); return v; }
    static std::string afterWords(const std::string& s, int n) { size_t p = 0; while (n--) { while (p < s.size() && s[p] == ' ') p++; while (p < s.size() && s[p] != ' ') p++; } return s.substr(p); }
    static int noteOf(const std::string& s, size_t& i) { static const char* const L = "CDEFGAB"; static const int V[] = { 0, 2, 4, 5, 7, 9, 11 }; const char* f = i < s.size() ? strchr(L, s[i]) : nullptr; if (!f || !*f) return -1; int n = V[f - L]; i++; while (i < s.size() && (s[i] == '#' || s[i] == 'b')) n += s[i++] == '#' ? 1 : -1; return (n + 12) % 12; }

    void begin(const std::string& head) {
        *this = SongText(std::move(songs)); open = true; now = head; size_t a = head.find('|'), b = head.find('|', a + 1);
        if (a == std::string::npos || b == std::string::npos) { bad("the first line needs a folder, a genre and a title"); return; }
        song.folder = trimmed(head.substr(0, a)); song.genre = trimmed(head.substr(a + 1, b - a - 1)); song.title = trimmed(head.substr(b + 1)); scale = { 0, 2, 3, 5, 7, 8, 10 };
    }
    explicit SongText(std::vector<DemoSong>&& v) : songs(std::move(v)) {}
public:
    SongText() {}
    // ---- also used by compose.h
    static const std::map<std::string, std::vector<int>>& modes() {
        static const std::map<std::string, std::vector<int>> M = { { "", { 0, 2, 4, 5, 7, 9, 11 } }, { "m", { 0, 2, 3, 5, 7, 8, 10 } }, { "dor", { 0, 2, 3, 5, 7, 9, 10 } }, { "phr", { 0, 1, 3, 5, 7, 8, 10 } }, { "lyd", { 0, 2, 4, 6, 7, 9, 11 } }, { "mix", { 0, 2, 4, 5, 7, 9, 10 } },
            { "hm", { 0, 2, 3, 5, 7, 8, 11 } }, { "hij", { 0, 1, 4, 5, 7, 8, 10 } }, { "woe", { 0, 3, 5, 6, 7, 10, 11 } }, { "in", { 0, 1, 5, 7, 8 } }, { "pel", { 0, 1, 3, 7, 8 } }, { "pen", { 0, 2, 4, 7, 9 } }, { "mpen", { 0, 3, 5, 7, 10 } } };
        return M;
    }
    static bool chord(const std::string& s, Chord& c) {
        static const std::map<std::string, std::vector<int>> Q = { { "", { 0, 4, 7 } }, { "m", { 0, 3, 7 } }, { "5", { 0, 7 } }, { "7", { 0, 4, 7, 10 } }, { "m7", { 0, 3, 7, 10 } }, { "maj7", { 0, 4, 7, 11 } }, { "6", { 0, 4, 7, 9 } }, { "m6", { 0, 3, 7, 9 } },
            { "9", { 0, 4, 7, 10, 14 } }, { "m9", { 0, 3, 7, 10, 14 } }, { "maj9", { 0, 4, 7, 11, 14 } }, { "add9", { 0, 4, 7, 14 } }, { "madd9", { 0, 3, 7, 14 } }, { "m11", { 0, 3, 7, 10, 14, 17 } }, { "11", { 0, 7, 10, 14, 17 } }, { "13", { 0, 4, 10, 14, 21 } },
            { "sus2", { 0, 2, 7 } }, { "sus4", { 0, 5, 7 } }, { "7sus4", { 0, 5, 7, 10 } }, { "dim", { 0, 3, 6 } }, { "dim7", { 0, 3, 6, 9 } }, { "m7b5", { 0, 3, 6, 10 } }, { "aug", { 0, 4, 8 } }, { "7#9", { 0, 4, 7, 10, 15 } }, { "7b9", { 0, 4, 7, 10, 13 } }, { "maj7#11", { 0, 4, 7, 11, 18 } }, { "69", { 0, 4, 7, 9, 14 } } };
        size_t i = 0; c.root = noteOf(s, i); if (c.root < 0) return false;
        const size_t sl = s.find('/', i); const auto q = Q.find(s.substr(i, sl == std::string::npos ? sl : sl - i)); if (q == Q.end()) return false;
        c.iv = q->second; if (sl != std::string::npos) { size_t k = sl + 1; c.bass = noteOf(s, k); if (c.bass < 0) return false; }
        return true;
    }
    static std::string unfold(const std::string& s) {        // (x.)4 is x.x.x.x.
        std::string o; for (size_t i = 0; i < s.size(); i++) {
            if (s[i] == ' ' || s[i] == '|') continue;
            if (s[i] == '<' || s[i] == '>') {                // 7< is the same as <7: with nothing to play behind it, it belongs to the note before it
                size_t k = i; while (k < s.size() && (s[k] == '<' || s[k] == '>')) k++;
                if (k >= s.size() || strchr("-.*)| ", s[k])) { size_t p = o.size(); while (p && strchr("-.*", o[p - 1])) p--; if (p) o.insert(p - 1, 1, s[i]); continue; }
            }
            if (s[i] != '(') { o += s[i]; continue; }
            const size_t e = s.find(')', i); if (e == std::string::npos || e + 1 >= s.size()) return o;
            const std::string in = unfold(s.substr(i + 1, e - i - 1)); for (int k = s[e + 1] - '0'; k > 0; k--) o += in;
            i = e + 1;
        }
        return o;
    }
private:
    static int drumKey(const std::string& s) {
        static const std::map<std::string, int> K = { { "kk", 36 }, { "kd", 35 }, { "sn", 38 }, { "se", 40 }, { "cl", 39 }, { "rm", 37 }, { "hh", 42 }, { "hp", 44 }, { "oh", 46 }, { "cr", 49 }, { "rd", 51 }, { "be", 53 }, { "sp", 55 }, { "ch", 52 }, { "ft", 41 },
            { "lt", 45 }, { "mt", 47 }, { "ht", 50 }, { "tb", 54 }, { "cb", 56 }, { "vs", 58 }, { "bh", 60 }, { "bl", 61 }, { "cm", 62 }, { "co", 63 }, { "cg", 64 }, { "ti", 65 }, { "tl", 66 }, { "ag", 67 }, { "al", 68 }, { "cs", 69 }, { "ma", 70 }, { "wh", 71 }, { "wd", 72 },
            { "gu", 73 }, { "gl", 74 }, { "cv", 75 }, { "wb", 76 }, { "wl", 77 }, { "cu", 78 }, { "cq", 79 }, { "tm", 80 }, { "tr", 81 }, { "sh", 82 }, { "jb", 83 } };
        const auto f = K.find(s); return f == K.end() ? -1 : f->second;
    }
    void drumLines(Pat& p, const std::string& s) { for (auto& w : words(s)) { const size_t e = w.find('='); const int k = e == std::string::npos ? -1 : drumKey(w.substr(0, e)); if (k < 0) { bad("unknown drum " + w); continue; } p.drums.push_back({ k, unfold(w.substr(e + 1)) }); } }
    void line(const std::string& l) {
        const auto w = words(l); const char c = w[0][0];
        if (w[0].size() != 1) return bad("not understood");
        if (c == '@') {
            if (w.size() < 3) return bad("speed and key");
            bpm = atof(w[1].c_str()); size_t i = 0; key = noteOf(w[2], i); const std::string m = w[2].substr(i);
            const auto f = modes().find(m); if (key < 0 || f == modes().end()) return bad("unknown key"); scale = f->second;
            for (size_t k = 3; k < w.size(); k++) { const size_t e = w[k].find('='); const std::string n = w[k].substr(0, e); const int v = e == std::string::npos ? 0 : atoi(w[k].c_str() + e + 1);
                if (n == "kit") kit = v; else if (n == "sw") { swing = v / 100.0; swingOf = 1; } else if (n == "sw8") { swing = v / 100.0; swingOf = 2; } else if (n == "beat") { perBeat = v; perBar = v * 4; } else if (n == "bar") perBar = v; else if (n == "noend") noEnd = true; else bad("unknown word " + n); }
            return;
        }
        if (c == 'i') {
            if (w.size() < 3) return bad("name and program"); Inst n; n.name = w[1]; n.prog = atoi(w[2].c_str());
            for (size_t k = 3; k < w.size(); k++) { const std::string& s = w[k]; const int v = atoi(s.c_str() + 1);
                if (s == "duck") n.duck = true; else if (s[0] == 'v') n.vol = v; else if (s[0] == 'p') n.pan = v; else if (s[0] == 'o') n.oct = v; else if (s[0] == 'g') n.gate = v; else if (s[0] == 'e') n.echo = v; else if (s[0] == 'w') n.vib = v; else bad("unknown word " + s); }
            if (n.prog < 0 || n.prog > 127) bad("no such instrument"); inst.push_back(n); return;
        }
        if (c == 'c') {
            if (w.size() < 3) return bad("name and chords"); std::vector<std::vector<Chord>> v(1);
            for (size_t k = 2; k < w.size(); k++) { if (w[k] == "|") { v.emplace_back(); continue; } if (w[k] == "%") { if (v.size() > 1) v.back() = v[v.size() - 2]; continue; } Chord q; if (!chord(w[k], q)) return bad("unknown chord " + w[k]); v.back().push_back(q); }
            for (auto& b : v) if (b.empty()) return bad("an empty bar"); prog[w[1]] = v; return;
        }
        if (c == 'd') { if (w.size() < 3) return bad("name and drums"); lastDrum = w[1]; Pat p; p.kind = 'd'; drumLines(p, afterWords(l, 2)); pat[w[1]] = p; return; }
        if (c == '+') { if (!lastDrum.empty()) drumLines(pat[lastDrum], afterWords(l, 1)); return; }
        if (c == 'b' || c == 'h' || c == 'a' || c == 'm') {
            if (w.size() < 4) return bad("name, instrument and steps"); Pat p; p.kind = c; for (size_t k = 0; k < inst.size(); k++) if (inst[k].name == w[2]) p.inst = (int)k; if (p.inst < 0) return bad("no instrument " + w[2]);
            p.s = unfold(afterWords(l, 3)); if (l.find('|') != std::string::npos) { std::string bar; int nth = 1; for (char x : afterWords(l, 3) + "|") if (x == '|') { const int k = (int)steps(unfold(bar)).size(); if (k != perBar) bad("bar " + std::to_string(nth) + " has " + std::to_string(k) + " steps"); nth++; bar.clear(); } else bar += x; }
            if (p.s.find('~') != std::string::npos) inst[p.inst].glides = true;
            if (pat.count(w[1])) return bad("this name is taken"); pat[w[1]] = p; return;
        }
        if (c == 's') {
            if (w.size() < 3) return bad("bars and chords"); Part p; p.bars = atoi(w[1].c_str()); p.chords = w[2]; if (!prog.count(w[2])) return bad("no chords " + w[2]);
            for (size_t k = 3; k < w.size(); k++) { const std::string& s = w[k];
                if (s == "fill") p.fill = true; else if (s == "roll") p.roll = true; else if (s == "crash") p.crash = true; else if (s == "stop") p.stop = true; else if (s == "fade") p.to = 15; else if (s == "rise") p.from = 45;
                else if ((s[0] == '+' || s[0] == '-') && s.size() > 1 && isdigit((unsigned char)s[1])) p.up = atoi(s.c_str()); else if (pat.count(s)) p.pats.push_back(s); else bad("no pattern " + s); }
            if (p.bars < 1) return bad("how many bars"); parts.push_back(p); return;
        }
        bad("not understood");
    }

    // ---- the MIDI file ----
    struct Step { char c = '.'; bool accent = false, soft = false, glide = false; int oct = 0, semi = 0; };
    std::vector<Step> steps(const std::string& s) const {
        std::vector<Step> v; Step n;
        for (char c : s) {
            if (c == '^') n.accent = true; else if (c == '_') n.soft = true; else if (c == '~') n.glide = true; else if (c == '>') n.oct++; else if (c == '<') n.oct--; else if (c == '+') n.semi++; else if (c == '=') n.semi--;
            else { n.c = c; v.push_back(n); n = Step(); if (c == '*') while (v.size() % perBar) { Step h; h.c = '-'; v.push_back(h); } }
        }
        for (auto& q : v) if (q.c == '*') q.c = '-';
        return v;
    }
    double at(double step) const {                           // in quarter notes, with the swing in it
        const double whole = std::floor(step / swingOf); const bool late = ((long long)whole & 1) != 0; return (step + (late ? swing * swingOf : 0)) / perBeat;
    }
    const Chord& chordAt(const Part& p, int step) const { const auto& v = prog.find(p.chords)->second; const auto& b = v[step / perBar % v.size()]; return b[(size_t)(step % perBar) * b.size() / perBar]; }
    static int near_(int pc, int low) { return low + ((pc - low) % 12 + 12) % 12; }
    int bassKey(const Chord& c, const Step& s) const {
        const int root = near_(c.bass >= 0 && s.c == '1' ? c.bass : c.root, 28); const bool third = c.iv.size() > 1 && c.iv[1] == 3, dim = std::find(c.iv.begin(), c.iv.end(), 6) != c.iv.end(); int d = 0;
        switch (s.c) { case '0': d = -5; break; case '1': break; case '2': d = 2; break; case '3': d = third ? 3 : 4; break; case '4': d = 5; break; case '5': d = dim ? 6 : 7; break; case '6': d = third ? 8 : 9; break; case '7': d = std::find(c.iv.begin(), c.iv.end(), 11) != c.iv.end() ? 11 : 10; break; case '8': d = 12; break; case '9': d = 14; break; default: return -1; }
        return root + d + s.semi + 12 * s.oct;
    }
    int scaleKey(const Step& s) const {
        int d = s.c >= '1' && s.c <= '9' ? s.c - '1' : s.c >= 'a' && s.c <= 'g' ? s.c - 'a' + 9 : -1; if (d < 0) return -1;
        const int n = (int)scale.size(); return near_(key, 55) + scale[d % n] + 12 * (d / n + s.oct) + s.semi;
    }
    std::vector<int> voicing(const Chord& c, int middle, std::vector<int>& was) const {   // the inversion that is closest to the chord before
        std::vector<int> best; double cost = 1e9;
        for (int inv = 0; inv < (int)c.iv.size(); inv++) for (int o = -2; o <= 1; o++) {
            std::vector<int> v; for (size_t i = 0; i < c.iv.size(); i++) v.push_back(near_(c.root, middle - 6) + 12 * o + c.iv[i] + ((int)i < inv ? 12 : 0)); std::sort(v.begin(), v.end());
            double m = 0, k = 0; for (int q : v) m += q; m /= v.size(); k = std::fabs(m - middle) * (was.empty() ? 1 : .35);
            if (!was.empty()) { double w = 0; for (int q : was) w += q; k += std::fabs(m - w / was.size()); for (int q : v) k -= std::count(was.begin(), was.end(), q) * .8; }
            if (k < cost) { cost = k; best = v; }
        }
        was = best; return best;
    }
    static int jitter(int a, int b) { unsigned h = (unsigned)(a & 31) * 2654435761u ^ (unsigned)b * 40503u; h ^= h >> 13; h *= 1274126177u; return (int)(h >> 16 & 7) - 3; }

    void finish() {
        if (!open) return; open = false; now.clear(); song.bpm = bpm;
        if (parts.empty() || !song.wrong.empty()) { if (parts.empty()) bad("no parts"); songs.push_back(song); return; }
        MidiOut m; m.track(song.title); m.meta(0, 0, 1, song.genre); m.tempo(0, bpm); m.timeSig(0, std::max(1, perBar / perBeat), 4);
        int ch = 0; for (auto& n : inst) {
            n.track = m.track(n.name); n.ch = ch++; if (ch == 9) ch++; if (n.ch > 15) { bad("too many instruments"); n.ch = 15; }
            m.ev(n.track, 0, 0xC0 | n.ch, n.prog); m.ev(n.track, 0, 0xB0 | n.ch, 7, n.vol); m.ev(n.track, 0, 0xB0 | n.ch, 10, n.pan); if (n.vib) m.ev(n.track, 0, 0xB0 | n.ch, 1, n.vib);
            if (n.glides) { m.ev(n.track, 0, 0xB0 | n.ch, 101, 0); m.ev(n.track, .01, 0xB0 | n.ch, 100, 0); m.ev(n.track, .02, 0xB0 | n.ch, 6, 12); }
        }
        const int drums = m.track("drums"); if (kit) m.ev(drums, 0, 0xC9, kit);
        std::vector<std::vector<int>> was(inst.size()); std::vector<int> last(inst.size(), -1); std::vector<double> kicks; int from = 0;
        const double limit = perBeat;                        // steps in a quarter note
        for (const Part& p : parts) {
            const int n = p.bars * perBar, quiet = p.stop ? n - perBeat : n; auto loud = [&](int i) { return (p.from + (p.to - p.from) * (double)i / n) / 100; };
            for (const std::string& name : p.pats) {
                const Pat& q = pat[name];
                if (q.kind == 'd') {
                    const int cut = p.fill ? n - perBeat * 2 : n;
                    for (const auto& d : q.drums) { const int L = (int)d.second.size(); if (!L || (L % perBar && perBar % L)) { bad("drums " + name + " have " + std::to_string(L) + " steps"); continue; }
                        for (int i = 0; i < std::min(cut, quiet); i++) {
                            const char c = d.second[i % L]; if (c == '.' || c == '-') continue; const double t = at(from + i), st = 1.0 / perBeat; int v = c == 'X' ? 122 : c == 'x' ? 98 : c == 'o' ? 64 : c == ',' ? 38 : 90;
                            v = (int)(v * loud(i)); if (d.first == 36 || d.first == 35) kicks.push_back(t);
                            if (c == 'f') { m.note(drums, 9, t, st * .2, d.first, v / 2); m.note(drums, 9, t + .04, st * .5, d.first, v); continue; }
                            if (c >= '2' && c <= '8') { for (int k = 0; k < c - '0'; k++) m.note(drums, 9, t + st * k / (c - '0'), st / (c - '0') * .8, d.first, v - 14 + 14 * k / (c - '0')); continue; }
                            if (!strchr("xXo,", c)) { bad(std::string("a drum can not play ") + c); break; }
                            m.note(drums, 9, t, st * .5, d.first, v + jitter(i, d.first));
                        } }
                    continue;
                }
                const Inst& in = inst[q.inst]; const auto s = steps(q.s); const int L = (int)s.size(); if (!L || (L % perBar && perBar % L)) { bad("pattern " + name + " has " + std::to_string(L) + " steps"); continue; }
                for (int i = 0; i < quiet; i++) {
                    const Step& k = s[i % L]; if (k.c == '.') continue; const Chord& c = chordAt(p, i); if (k.c == '-' && (q.kind != 'h' || !i || &c == &chordAt(p, i - 1))) continue;
                    Step src = k; if (k.c == '-') { int b = i; while (b > 0 && s[b % L].c == '-') b--; src = s[b % L]; if (src.c == '-' || src.c == '.') continue; }   // the chord has changed under a held one
                    int len = 1; while (i + len < quiet && s[(i + len) % L].c == '-' && (q.kind != 'h' || &chordAt(p, i + len) == &c)) len++;
                    const double t = at(from + i), beats = std::max(.03, (at(from + i + len) - t) * in.gate / 100.0); std::vector<int> keys;
                    if (q.kind == 'h') { if (!strchr("xXo", src.c)) { bad("pattern " + name + ": a chord can not play " + src.c); break; } keys = voicing(c, 60 + 12 * in.oct, was[q.inst]); if (src.c == 'X') src.accent = true; if (src.c == 'o') src.soft = true; for (int& x : keys) x += 12 * src.oct; }
                    else if (q.kind == 'a') { const int d = src.c - '1', sz = (int)c.iv.size(); if (d < 0 || d > 8) { bad("pattern " + name + ": an arpeggio can not play " + src.c); break; } keys = { near_(c.root, 55) + 12 * in.oct + c.iv[d % sz] + 12 * (d / sz + src.oct) + src.semi }; }
                    else { const int key_ = q.kind == 'b' ? bassKey(c, src) : scaleKey(src); if (key_ < 0) { bad("pattern " + name + " can not play " + src.c); break; } keys = { key_ + 12 * in.oct }; }
                    const int v = (int)((src.accent ? 118 : src.soft ? 66 : 96) * loud(i)) + jitter(i, q.inst);
                    if (src.glide && last[q.inst] >= 0 && keys.size() == 1) {
                        const double d = std::clamp(last[q.inst] - (keys[0] + p.up), -12, 12), time = std::min(beats * .7, .5);
                        for (int g = 0; g <= 8; g++) m.bend(in.track, in.ch, t + time * g / 8, d * (1 - g / 8.0), 12);
                    }
                    for (int& x : keys) { x += p.up; if (x < 12 || x > 115) { bad("pattern " + name + " leaves the keyboard"); break; } m.note(in.track, in.ch, t, beats, x, v); }
                    if (q.kind == 'm' && len > 2 && i % perBeat == 0) {   // a long note half a tone above one of the chord hurts
                        song.held++; for (int x : c.iv) if (((keys[0] - p.up - c.root - x) % 12 + 12) % 12 == 1 && std::none_of(c.iv.begin(), c.iv.end(), [&](int y) { return ((keys[0] - p.up - c.root - y) % 12 + 12) % 12 == 0; })) { song.harsh++; song.where[name + " bar " + std::to_string(i / perBar % std::max(1, L / perBar) + 1)]++; break; }
                    }
                    if (in.echo) for (int e = 1; e <= 2; e++) for (int x : keys) m.note(in.track, in.ch, t + e * in.echo / limit, beats * .9, x, (int)(v * (e == 1 ? .5 : .27)));
                    if (keys.size() == 1) last[q.inst] = keys[0];
                }
            }
            if (p.crash) m.note(drums, 9, at(from), 1, 49, (int)(104 * loud(0)));
            if (p.fill) { static const int F[] = { 38, 38, 50, 50, 47, 47, 41, 41 }; for (int i = 0; i < 8; i++) m.note(drums, 9, at(from + n) - 2 + i * .25, .2, F[i], 84 + i * 4); }
            if (p.roll) for (int i = 0; i < n; i++) { const double x = (double)i / n; const int every = x < .5 ? perBeat : x < .75 ? std::max(1, perBeat / 2) : 1; if (i % every == 0) for (int k = 0; k < (x > .9 ? 2 : 1); k++) m.note(drums, 9, at(from + i) + k * .125, .1, 38, (int)(40 + 80 * x)); }
            from += n;
        }
        if (parts.back().to == 100 && !noEnd) {              // one last chord
            const Part& p = parts.back(); const Chord& c = prog[p.chords][0][0]; const double t = at(from); std::set<int> done;
            for (const std::string& name : p.pats) { const Pat& q = pat[name]; if (q.kind == 'd') { if (done.insert(-1).second) { m.note(drums, 9, t, .5, 36, 104); m.note(drums, 9, t, 2, 49, 96); } continue; }
                if (!done.insert(q.inst).second) continue; const Inst& in = inst[q.inst]; Step s; s.c = '1';
                if (q.kind == 'b') m.note(in.track, in.ch, t, 3, bassKey(c, s) + 12 * in.oct + p.up, 100); else if (q.kind == 'h') { for (int x : voicing(c, 60 + 12 * in.oct, was[q.inst])) m.note(in.track, in.ch, t, 3, x + p.up, 92); } }
        }
        std::sort(kicks.begin(), kicks.end());
        for (const auto& n : inst) if (n.duck) {             // it makes room for every kick, the way a compressor would
            double free_ = -1; for (size_t i = 0; i < kicks.size(); i++) { const double k = kicks[i]; if (k < free_) continue; static const int V[] = { 24, 48, 76, 102, 127 }; for (int g = 0; g < 5; g++) { const double t = k + g * .13; if (i + 1 < kicks.size() && t >= kicks[i + 1] - .01 && g) break; m.ev(n.track, t, 0xB0 | n.ch, 11, V[g]); } free_ = k + .2; }
        }
        for (auto& tr : m.tracks) clean(tr);
        song.file = m.bytes(); songs.push_back(song);
    }
    // Echoes and rolls may strike a key that is still down: the older note ends there
    static void clean(std::vector<MidiEv>& v) {
        struct N { uint32_t a, b; int st, key, vel; }; std::map<int, std::vector<uint32_t>> on; std::vector<N> notes; std::vector<MidiEv> rest;
        for (size_t i = 0; i < v.size(); i++) if ((v[i].st & 0xF0) == 0x90) { notes.push_back({ v[i].tick, v[i + 1].tick, v[i].st, v[i].a, v[i].b }); i++; } else rest.push_back(v[i]);
        std::stable_sort(notes.begin(), notes.end(), [](const N& a, const N& b) { return a.key != b.key ? a.key < b.key : a.a != b.a ? a.a < b.a : a.vel > b.vel; });
        for (size_t i = 0; i < notes.size(); i++) { if (i && notes[i - 1].key == notes[i].key && notes[i - 1].a == notes[i].a) { notes.erase(notes.begin() + i); i--; continue; } if (i && notes[i - 1].key == notes[i].key && notes[i - 1].b > notes[i].a) notes[i - 1].b = notes[i].a; }
        for (const N& n : notes) { rest.push_back({ n.a, (uint8_t)n.st, (uint8_t)n.key, (uint8_t)n.vel, {} }); rest.push_back({ n.b, (uint8_t)n.st, (uint8_t)n.key, 0, {} }); }
        v = rest;
    }
};
