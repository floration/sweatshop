// score.h - reads the public domain sheet music in music\scores (LilyPond files) well enough to play it, and makes MIDI files of it.
// Only the self-test uses this: the word `music` in obj\autotest writes music\Classical\*.mid. The game itself just plays the .mid files.
// LilyPond is a language for printing music, so most of what stands in a score is about ink. This keeps pitch, time, loudness,
// repeats, ties, ornaments and the pedal, and steps over the rest.
#pragma once
#include "midifile.h"
#include <set>

struct LyTok { enum K { END, WORD, CMD, STR, NUM, SYM, SCM } k = END; std::string s; int n = 0, pos = 0, lang = 0; bool bol = false; double def = 1; };
struct LyPitch { int step = 0, alter = 0, oct = 0; };        // oct 0: the octave below middle C
struct LyNote {
    double t = 0, len = 0; int key = 0, track = 0, vel = 0, accent = 0, tremolo = 0, arp = -1, ornament = 0;
    double gate = .96, graceAt = -1, graceLen = 0; int graceCount = 0; bool tie = false, dead = false, appog = false;
};
enum { ORN_NONE, ORN_TRILL, ORN_PRALL, ORN_MORDENT, ORN_TURN };
struct LyOptions {
    double bpm = 0, pedal = 0, cut = 0; bool norepeat = false, appog = false, oneTempo = false, even = false;
    std::vector<int> prog, vol; std::vector<std::pair<double, double>> tempos; int triangle = -1; std::string use;
};

class Score {
public:
    std::vector<LyNote> notes; std::map<std::string, int> unknown; std::vector<std::string> trackName; std::vector<double> trackEnd;

    void load(const std::string& text) { tokenize(text); defaults(); define(); }
    void play(const LyOptions& opt) {
        o = opt; int at = -1;
        if (!o.use.empty()) { at = (int)T.size(); tokenize(o.use); }
        else for (int s : scores) { at = at < 0 ? s : at; for (int j = s, d = 0; j < (int)T.size(); j++) { if (is(j, "{")) d++; if (is(j, "}") && !--d) break; if (cmd(j, "midi")) { at = s; break; } } }
        if (at < 0) return;
        St s; int i = at;
        if (!o.use.empty()) while (T[i].k != LyTok::END) item(i, s);
        else { i++; while (T[i].k != LyTok::END && !is(i, "}")) item(i, s); }
        finish();
    }
    MidiOut write(const std::string& title, const std::string& composer) const;

private:
    struct Rel { bool on = false; LyPitch p; };
    struct St {
        double t = 0, scale = 1; Rel rel; int trans = 0, track = -1, group = -1, mute = 0; bool grace = false;
        std::vector<int> last; double lastT = 0, lastLen = 0; std::vector<int> chord;
    };
    struct Def { int pos, at, end; };                        // end: where its text is over, so that a = { \a ... } means the a before
    struct Dyn { double t; int where; int kind; double v; };  // kind 0: a level, 1 and -1: hairpin, 2: its end, 3: an accent
    struct Key { double t; int track, sharps; };
    struct Ped { double t; int where; bool down; };
    LyOptions o; std::vector<LyTok> T; std::map<std::string, std::vector<Def>> defs; std::vector<int> scores;
    std::vector<Dyn> dyns; std::vector<Key> keys; std::vector<Ped> peds; std::vector<std::pair<double, double>> tempos, fermatas; std::map<double, std::pair<int, int>> times;
    std::vector<int> trackGroup; std::map<std::string, int> byName; int groups = 0, depth = 0;

    bool is(int i, const char* s) const { return i < (int)T.size() && T[i].k == LyTok::SYM && T[i].s == s; }
    bool cmd(int i, const char* s) const { return i < (int)T.size() && T[i].k == LyTok::CMD && T[i].s == s; }
    bool kind(int i, LyTok::K k) const { return i < (int)T.size() && T[i].k == k; }

    // ---- text to tokens ----
    void tokenize(const std::string& x) {
        size_t p = 0; bool bol = true, chord = false; if (!T.empty() && T.back().k == LyTok::END && o.use.empty()) T.pop_back();
        auto add = [&](LyTok::K k, const std::string& s, int n = 0) { LyTok t; t.k = k; t.s = s; t.n = n; t.pos = (int)T.size(); t.bol = bol; T.push_back(t); bol = false; };
        auto str = [&] { std::string s; p++; while (p < x.size() && x[p] != '"') { if (x[p] == '\\' && p + 1 < x.size()) p++; s += x[p++]; } p++; return s; };
        while (p < x.size()) {
            const char c = x[p];
            if (c == '\n') { bol = true; p++; continue; }
            if ((unsigned char)c <= ' ' || (unsigned char)c >= 128) { p++; continue; }
            if (c == '%') { if (x.compare(p, 2, "%{") == 0) { p = x.find("%}", p); if (p == std::string::npos) break; p += 2; } else { p = x.find('\n', p); if (p == std::string::npos) break; } continue; }
            if (c == '"') { add(LyTok::STR, str()); continue; }
            if (c == '#' || c == '$') {                      // a piece of Scheme: up to the end of the word, or of the brackets
                p++; std::string s; while (p < x.size() && strchr("'`#", x[p])) s += x[p++];
                if (p < x.size() && x[p] == '"') { add(LyTok::SCM, str()); continue; }
                if (p < x.size() && x[p] == ' ') p++;
                if (p < x.size() && x[p] == '(') {
                    int d = 0;
                    while (p < x.size()) {
                        if (x[p] == '"') { s += str(); continue; }
                        if (x[p] == ';') { while (p < x.size() && x[p] != '\n') p++; continue; }
                        if (x[p] == '#' && x[p + 1] == '\\') { p += 3; continue; }
                        if (x[p] == '(') d++; if (x[p] == ')') d--;
                        s += x[p++]; if (!d) break;
                    }
                } else while (p < x.size() && (unsigned char)x[p] > ' ' && !strchr("{}\"\\", x[p])) s += x[p++];
                add(LyTok::SCM, s); continue;
            }
            if (c == '\\') {
                p++; std::string s; if (p >= x.size()) break;
                if (x[p] == '\\') { p++; add(LyTok::SYM, "\\\\"); continue; }
                if (!isalpha((unsigned char)x[p])) { s = x[p++]; add(LyTok::CMD, s); continue; }
                while (p < x.size() && (isalpha((unsigned char)x[p]) || (x[p] == '-' && p + 1 < x.size() && isalpha((unsigned char)x[p + 1])))) s += x[p++];
                add(LyTok::CMD, s); continue;
            }
            if (isalpha((unsigned char)c)) { std::string s; while (p < x.size() && isalpha((unsigned char)x[p])) s += x[p++]; add(LyTok::WORD, s); continue; }
            if (isdigit((unsigned char)c)) { int n = 0; while (p < x.size() && isdigit((unsigned char)x[p])) n = n * 10 + x[p++] - '0'; add(LyTok::NUM, "", n); continue; }
            const bool sign = !T.empty() && T.back().k == LyTok::SYM && (T.back().s == "-" || T.back().s == "^" || T.back().s == "_") && x[p - 1] == T.back().s[0];
            if (c == '<') { if (x[p + 1] == '<') { p += 2; add(LyTok::SYM, "<<"); } else { p++; chord = true; add(LyTok::SYM, "<"); } continue; }
            if (c == '>') { if (!chord && !sign && x[p + 1] == '>') { p += 2; add(LyTok::SYM, ">>"); } else { p++; if (!sign) chord = false; add(LyTok::SYM, ">"); } continue; }
            p++; add(LyTok::SYM, std::string(1, c));
        }
        bol = true; add(LyTok::END, "");
        int lang = 0;
        for (size_t i = 0; i < T.size(); i++) {
            if (i + 1 < T.size() && T[i].k == LyTok::CMD && (T[i].s == "include" || T[i].s == "language")) { const std::string& s = T[i + 1].s; lang = s.find("english") == 0 ? 1 : s.find("deutsch") == 0 ? 2 : s.find("italiano") == 0 ? 3 : lang; }
            T[i].lang = lang;
        }
    }
    static bool pitchName(const std::string& s, int lang, LyPitch& p) {
        if (s.empty() || !islower((unsigned char)s[0])) return false;
        size_t i = 1; p = {}; std::string r;
        if (lang == 3) {
            static const char* const N[] = { "do", "re", "mi", "fa", "sol", "la", "si" }; int k = -1;
            for (int q = 0; q < 7; q++) if (s.find(N[q]) == 0) k = q;
            if (k < 0) return false;
            p.step = k; r = s.substr(strlen(N[k]));
            for (char c : r) if (c == 'd') p.alter++; else if (c == 'b') p.alter--; else return false;
            return true;
        }
        static const char L[] = "cdefgab"; const char c = s[0]; const char* f = strchr(L, c);
        if (lang == 2 && c == 'h') p.step = 6; else if (!f) return false; else p.step = (int)(f - L);
        r = s.substr(i); if (lang == 2 && c == 'b') p.alter = -1;
        if (lang == 1) { for (char q : r) if (q == 's') p.alter++; else if (q == 'f') p.alter--; else if (q == 'x') p.alter += 2; else return false; return true; }
        if ((c == 'a' || c == 'e') && !r.empty() && r[0] == 's') { p.alter = -1; r = r.substr(1); }
        while (!r.empty()) { if (r.compare(0, 2, "is") == 0) p.alter++; else if (r.compare(0, 2, "es") == 0) p.alter--; else return false; r = r.substr(2); }
        return true;
    }
    bool noteAt(int i, LyPitch& p) const { return kind(i, LyTok::WORD) && pitchName(T[i].s, T[i].lang, p); }
    static bool isRest(const std::string& s) { return s == "r" || s == "R" || s == "s"; }
    // A length, if one is written here
    bool length(int& i, double& d) const {
        bool got = false;
        if (cmd(i, "breve")) { d = 8; i++; got = true; } else if (cmd(i, "longa")) { d = 16; i++; got = true; }
        else if (kind(i, LyTok::NUM) && T[i].n > 0) { d = 4.0 / T[i].n; i++; got = true; } else return false;
        for (double add = d / 2; is(i, "."); i++, add /= 2) d += add;
        while (is(i, "*") && kind(i + 1, LyTok::NUM)) { d *= T[i + 1].n; i += 2; if (is(i, "/") && kind(i + 1, LyTok::NUM)) { d /= T[i + 1].n; i += 2; } }
        return got;
    }
    // A note without a length takes the one before it in the text, wherever it is played
    void defaults() {
        double last = 1; LyPitch p;
        for (int i = 0; i < (int)T.size(); i++) {
            int j = i + 1;
            if (kind(i, LyTok::WORD) && (isRest(T[i].s) || T[i].s == "q" || noteAt(i, p))) { while (is(j, "'") || is(j, ",") || is(j, "!") || is(j, "?")) j++; }
            else if (!is(i, ">")) continue;
            length(j, last); T[i].def = last;
        }
    }
    void define() {
        int d = 0; const int n = (int)T.size();
        for (int i = 0; i < n; i++) {
            if (cmd(i, "parallelMusic") && kind(i + 1, LyTok::SCM) && is(i + 2, "{") && !d) { i = parallel(i); continue; }
            if (cmd(i, "score") && is(i + 1, "{") && !d) scores.push_back(i + 1);
            if (!d && kind(i, LyTok::WORD) && T[i].bol && is(i + 1, "=")) {
                int e = i + 2, b = 0; while (e < n && !is(e, "{") && !is(e, "<<") && !(T[e].bol && e > i + 2)) e++;
                if (is(e, "{") || is(e, "<<")) do { if (is(e, "{") || is(e, "<<")) b++; if (is(e, "}") || is(e, ">>")) b--; e++; } while (b > 0 && e < n);
                defs[T[i].s].push_back({ T[i].pos, i + 2, T[std::min(e, n - 1)].pos });
            }
            if (is(i, "{") || is(i, "<<")) d++;
            if (is(i, "}") || is(i, ">>")) d--;
        }
    }
    // Bars that belong to several voices in turn
    int parallel(int i) {
        std::vector<std::string> names; std::string w;
        for (char c : T[i + 1].s + " ") if (isalpha((unsigned char)c)) w += c; else if (!w.empty()) { names.push_back(w); w.clear(); }
        std::vector<std::vector<LyTok>> v(names.size()); size_t k = 0; int d = 0, j = i + 2; const int pos = T[i].pos;
        for (; T[j].k != LyTok::END; j++) {
            if (is(j, "{") || is(j, "<<")) { if (d++ == 0) continue; }
            if (is(j, "}") || is(j, ">>")) if (--d == 0) break;
            if (!v.empty()) v[k].push_back(T[j]);
            if (d == 1 && is(j, "|")) k = (k + 1) % names.size();
        }
        LyTok open, close; open.k = close.k = LyTok::SYM; open.s = "{"; close.s = "}"; LyTok stop;
        for (size_t q = 0; q < names.size(); q++) { defs[names[q]].push_back({ pos, (int)T.size(), T[j].pos }); T.push_back(open); T.insert(T.end(), v[q].begin(), v[q].end()); T.push_back(close); T.push_back(stop); }
        return j;
    }
    int lookup(const std::string& n, int pos) const {
        const auto f = defs.find(n); if (f == defs.end()) return -1;
        int at = f->second.front().at; for (const Def& d : f->second) if (d.end <= pos) at = d.at;
        return at;
    }

    // ---- small things to step over ----
    void block(int& i) const { int d = 0; do { if (is(i, "{")) d++; if (is(i, "}")) d--; i++; } while (d > 0 && T[i].k != LyTok::END); }
    void markup(int& i) const {
        while (T[i].k == LyTok::CMD || T[i].k == LyTok::SCM) { const bool alone = T[i].s == "musicglyph" || T[i].s == "char"; i++; if (alone) { if (kind(i, LyTok::SCM)) i++; return; } }
        if (is(i, "{")) block(i); else if (kind(i, LyTok::STR) || kind(i, LyTok::WORD)) i++;
    }
    void path(int& i) const { if (kind(i, LyTok::WORD)) { i++; while (is(i, ".") && kind(i + 1, LyTok::WORD)) i += 2; } }
    void value(int& i) const {
        if (is(i, "-")) i++;
        if (cmd(i, "markup")) { i++; markup(i); } else if (is(i, "{")) block(i); else { const bool n = kind(i, LyTok::NUM); i++; if (n && is(i, ".") && kind(i + 1, LyTok::NUM)) i += 2; }
    }
    void setting(int& i) const { path(i); while (kind(i, LyTok::SCM) && !is(i, "=")) i++; if (is(i, "=")) { i++; value(i); } }

    // ---- playing ----
    int newTrack(const std::string& n, int group) { trackName.push_back(n); trackEnd.push_back(0); trackGroup.push_back(group); return (int)trackName.size() - 1; }
    static int semis(const LyPitch& p) { static const int B[] = { 0, 2, 4, 5, 7, 9, 11 }; return B[p.step] + p.alter + 12 * p.oct; }
    LyPitch pitch(int& i, St& s, bool absolute = false) const {
        LyPitch p; noteAt(i, p); i++; int up = 0;
        while (is(i, "'") || is(i, ",")) { up += is(i, "'") ? 1 : -1; i++; }
        while (is(i, "!") || is(i, "?")) i++;
        if (s.rel.on && !absolute) { const int d = p.step - s.rel.p.step; p.oct = s.rel.p.oct + (d > 3 ? -1 : d < -3 ? 1 : 0) + up; s.rel.p = p; } else p.oct = up;
        return p;
    }
    int where(const St& s) const { return s.group >= 0 ? -1 - s.group : s.track; }
    void sound(St& s, const std::vector<int>& k, double len, int trem) {
        if (s.track < 0) s.track = newTrack("", s.group);
        s.last.clear(); s.lastT = s.t; s.lastLen = len;
        if (!s.mute) for (int key : k) { LyNote n; n.t = s.t; n.len = len; n.key = key; n.track = s.track; n.tremolo = trem; s.last.push_back((int)notes.size()); notes.push_back(n); }
        move(s, len);
    }
    void move(St& s, double len) { s.t += len; if (!s.mute && !s.grace && s.track >= 0) trackEnd[s.track] = std::max(trackEnd[s.track], s.t); }
    int tremolo(int& i) const { if (!is(i, ":")) return 0; i++; if (kind(i, LyTok::NUM)) return T[i++].n; return 32; }
    void sequence(int& i, St& s) { i++; while (T[i].k != LyTok::END && !is(i, "}")) item(i, s); i++; }
    void together(int& i, St& s, const char* stop) {
        i++; const double t0 = s.t; double end = t0;
        while (T[i].k != LyTok::END && !is(i, stop)) { St e = s; e.t = t0; item(i, e); end = std::max(end, e.t); s.rel = e.rel; s.last = e.last; s.lastT = e.lastT; s.lastLen = e.lastLen; s.chord = e.chord; if (s.track < 0 && e.track >= 0 && trackName[e.track].empty()) s.track = e.track; }
        i++; s.t = end;
    }
    void silent(int& i, const St& s) { St m = s; m.mute++; item(i, m); }
    void repeat(int& i, St& s) {
        const std::string how = T[i].s; i++; const int n = kind(i, LyTok::NUM) ? std::max(1, T[i++].n) : 1, body = i;
        const Rel r0 = s.rel; St m = s; m.mute++; item(i, m); std::vector<std::pair<int, Rel>> alts;
        if (cmd(i, "alternative") && is(i + 1, "{")) { i += 2; while (T[i].k != LyTok::END && !is(i, "}")) { alts.push_back({ i, m.rel }); item(i, m); } i++; }
        const bool once = o.norepeat && how == "volta";
        for (int k = once ? n - 1 : 0; k < n; k++) {
            int j = body; s.rel = r0; item(j, s); if (alts.empty()) continue;
            const int a = std::max(0, k - (n - (int)alts.size())); j = alts[std::min(a, (int)alts.size() - 1)].first; s.rel = alts[std::min(a, (int)alts.size() - 1)].second; item(j, s);
        }
        s.rel = m.rel;
    }
    void context(int& i, St& s) {
        const std::string what = T[i].s; std::string name; i++;
        if (is(i, "=")) { name = T[i + 1].s; i += 2; }
        while (cmd(i, "with")) { i++; if (is(i, "{")) block(i); else i++; }
        St c = s;
        if (what == "Lyrics" || what == "ChordNames" || what == "FretBoards" || what == "FiguredBass" || what == "RhythmicStaff") c.mute++;
        else if (what == "PianoStaff" || what == "GrandStaff") { c.group = groups++; c.track = -1; }
        else if (what == "Dynamics") c.track = newTrack("Dynamics", c.group);
        else if (what == "Staff" || what == "DrumStaff" || what == "TabStaff") {
            const auto f = byName.find(name);
            if (name.empty() && !fresh && c.track >= 0) {}   // \context Staff without a name is the staff it already stands in
            else if (!name.empty() && f != byName.end()) c.track = f->second;
            else { c.track = newTrack(name.empty() ? "Staff" : name, c.group); if (!name.empty()) byName[name] = c.track; }
        }
        if (!is(i, "}") && !is(i, ">>")) item(i, c);
        s.t = c.t; s.rel = c.rel; if (c.track == s.track) { s.last = c.last; s.lastT = c.lastT; s.lastLen = c.lastLen; }
    }
    bool fresh = false; std::string keep;                    // keep: only this one of the tagged parts
    void graces(int& i, St& s, double at, bool appog) {
        St g = s; g.t = 0; g.grace = true; const size_t from = notes.size(); item(i, g); s.rel = g.rel;
        int count = 0; double seen = -1; for (size_t k = from; k < notes.size(); k++) if (notes[k].t != seen) { seen = notes[k].t; count++; }
        for (size_t k = from; k < notes.size(); k++) { notes[k].graceAt = at; notes[k].graceLen = g.t; notes[k].graceCount = count; notes[k].appog = appog; }
    }
    static double level(const std::string& s) {
        static const std::map<std::string, double> L = { { "pppp", 24 }, { "ppp", 30 }, { "pp", 40 }, { "p", 52 }, { "mp", 62 }, { "mf", 74 }, { "f", 90 }, { "ff", 106 }, { "fff", 118 }, { "ffff", 124 } };
        const auto f = L.find(s); return f == L.end() ? 0 : f->second;
    }
    void dynamic(const St& s, int kindOf, double v) { if (!s.mute && !s.grace) dyns.push_back({ s.lastT, where(s), kindOf, v }); }
    template <class F> void onLast(const St& s, F f) { if (!s.mute) for (int k : s.last) f(notes[k]); }

    void item(int& i, St& s) {
        struct Guard { int& d; Guard(int& x) : d(x) { d++; } ~Guard() { d--; } } g(depth);
        const LyTok k = T[i]; if (depth > 200) { i++; return; }
        if (k.k == LyTok::CMD) return command(i, s);
        if (k.k == LyTok::WORD) {
            LyPitch p; double d = k.def;
            if (isRest(k.s)) { i++; length(i, d); s.last.clear(); s.lastT = s.t; s.lastLen = d * s.scale; move(s, d * s.scale); return; }
            if (k.s == "q") { i++; length(i, d); const int tr = tremolo(i); sound(s, s.chord, d * s.scale, tr); return; }
            if (!noteAt(i, p)) { i++; return; }
            p = pitch(i, s); length(i, d); const int tr = tremolo(i); sound(s, { 48 + semis(p) + s.trans }, d * s.scale, tr); return;
        }
        if (k.k != LyTok::SYM) { i++; return; }
        if (k.s == "{") return sequence(i, s);
        if (k.s == "<<") return together(i, s, ">>");
        if (k.s == "<") {
            i++; std::vector<int> keys_; std::vector<bool> tied; Rel first; bool any = false; LyPitch p;
            while (T[i].k != LyTok::END && !is(i, ">")) {
                if (noteAt(i, p)) { p = pitch(i, s); keys_.push_back(48 + semis(p) + s.trans); tied.push_back(false); if (!any) first = s.rel; any = true; continue; }
                if (is(i, "~") && any) tied.back() = true;
                if (cmd(i, "tweak")) { command(i, s); continue; }
                i++;
            }
            double d = T[i].def; i++; if (any) s.rel = first; length(i, d); const int tr = tremolo(i); s.chord = keys_; sound(s, keys_, d * s.scale, tr);
            if (!s.mute) for (size_t q = 0; q < s.last.size(); q++) if (tied[q]) notes[s.last[q]].tie = true;
            return;
        }
        i++;
        if (k.s == "~") onLast(s, [](LyNote& n) { n.tie = true; });
        if (k.s == "-" || k.s == "^" || k.s == "_") {
            if (kind(i, LyTok::NUM) || kind(i, LyTok::STR)) { i++; return; }
            if (!kind(i, LyTok::SYM)) return;
            const std::string a = T[i].s; static const std::string signs = ".>^_!+|-"; if (a.size() != 1 || signs.find(a) == std::string::npos) return;
            i++;
            onLast(s, [&](LyNote& n) { if (a == ".") n.gate = .5; else if (a == "!" || a == "|") n.gate = .3; else if (a == "_") n.gate = .8; else if (a == "-") n.gate = 1; else if (a == ">") n.accent += 14; else if (a == "^") { n.accent += 20; n.gate = .85; } });
        }
    }
    void scaled(int& i, St& s, double f) { const double was = s.scale; s.scale *= f; item(i, s); s.scale = was; }
    void command(int& i, St& s) {
        const LyTok k = T[i++]; const std::string& c = k.s; double d = 1; LyPitch p;
        const int var = lookup(c, k.pos); if (var >= 0) { int j = var; item(j, s); return; }
        if (level(c) > 0) return dynamic(s, 0, level(c));
        if (c == "<" || c == "cresc") return dynamic(s, 1, 0);
        if (c == ">" || c == "decresc" || c == "dim") return dynamic(s, -1, 0);
        if (c == "!" || c == "endcresc" || c == "enddecresc") return dynamic(s, 2, 0);
        if (c == "sf" || c == "sfz" || c == "fz" || c == "rfz" || c == "sff" || c == "sffz") return onLast(s, [](LyNote& n) { n.accent += 20; });
        if (c == "fp" || c == "sfp") { onLast(s, [](LyNote& n) { n.accent += 34; }); return dynamic(s, 0, 52); }
        if (c == "rest") { onLast(s, [](LyNote& n) { n.dead = true; }); s.last.clear(); return; }
        if (c == "new" || c == "context") { if (!kind(i, LyTok::WORD)) return; fresh = c == "new"; return context(i, s); }
        if (c == "relative") { const Rel was = s.rel; Rel r; r.on = true; r.p = { 0, 0, 1 }; if (noteAt(i, p)) { St a; r.p = pitch(i, a, true); } s.rel = r; item(i, s); s.rel = was; return; }
        if (c == "transpose") { St a; const LyPitch x = pitch(i, a, true), y = pitch(i, a, true); const int was = s.trans; s.trans += semis(y) - semis(x); item(i, s); s.trans = was; return; }
        if (c == "transposition") { St a; if (noteAt(i, p)) s.trans += semis(pitch(i, a, true)) - 12; return; }
        if (c == "times" || c == "tuplet") {
            const double a = T[i].n, b = std::max(1, T[i + 2].n); i += 3; if (c == "tuplet") length(i, d);
            return scaled(i, s, c == "times" ? a / b : b / std::max(1.0, a));
        }
        if (c == "scaleDurations") {
            double a = 1, b = 1; if (kind(i, LyTok::SCM)) { if (sscanf(T[i].s.c_str(), "'(%lf . %lf", &a, &b) != 2) unknown["scaleDurations " + T[i].s]++; i++; } else { a = T[i].n; b = T[i + 2].n; i += 3; }
            return scaled(i, s, a / b);
        }
        if (c == "repeat") return repeat(i, s);
        if (c == "simultaneous") { if (is(i, "{")) together(i, s, "}"); else item(i, s); return; }
        if (c == "partcombine" || c == "partCombine") { const double t0 = s.t; St a = s, b = s; item(i, a); b.rel = a.rel; b.t = t0; item(i, b); s.t = std::max(a.t, b.t); s.rel = b.rel; return; }
        if (c == "grace" || c == "acciaccatura" || c == "slashedGrace") return graces(i, s, s.t, false);
        if (c == "appoggiatura") return graces(i, s, s.t, o.appog);
        if (c == "afterGrace") { if (kind(i, LyTok::NUM)) i += 3; item(i, s); while (T[i].k == LyTok::SYM && !is(i, "{")) item(i, s); const St keep = s; graces(i, s, s.t, false); s.last = keep.last; return; }
        if (c == "trill" || c == "startTrillSpan") return onLast(s, [](LyNote& n) { n.ornament = ORN_TRILL; });
        if (c == "prall") return onLast(s, [](LyNote& n) { n.ornament = ORN_PRALL; });
        if (c == "mordent" || c == "prallmordent") return onLast(s, [](LyNote& n) { n.ornament = ORN_MORDENT; });
        if (c == "turn" || c == "reverseturn") return onLast(s, [](LyNote& n) { n.ornament = ORN_TURN; });
        if (c == "arpeggio") { if (s.mute) return; std::vector<int> v = s.last; std::sort(v.begin(), v.end(), [&](int a, int b) { return notes[a].key < notes[b].key; }); for (size_t q = 0; q < v.size(); q++) notes[v[q]].arp = (int)q; return; }
        if (c == "staccato") return onLast(s, [](LyNote& n) { n.gate = .5; });
        if (c == "staccatissimo") return onLast(s, [](LyNote& n) { n.gate = .3; });
        if (c == "accent") return onLast(s, [](LyNote& n) { n.accent += 14; });
        if (c == "marcato") return onLast(s, [](LyNote& n) { n.accent += 20; });
        if (c == "fermata") { if (!s.mute && !s.grace) fermatas.push_back({ s.lastT, s.lastLen }); return; }
        if (c == "sustainOn" || c == "sustainOff" || c == "sustainDown" || c == "sustainUp") { if (!s.mute) peds.push_back({ s.lastT, where(s), c == "sustainOn" || c == "sustainDown" }); return; }
        if (c == "skip") { length(i, d); s.last.clear(); s.lastT = s.t; s.lastLen = d * s.scale; return move(s, d * s.scale); }
        if (c == "partial") { length(i, d); return; }
        if (c == "tempo") {
            if (cmd(i, "markup")) { i++; markup(i); } else if (kind(i, LyTok::STR) || kind(i, LyTok::WORD)) i++;
            int j = i; if (length(j, d) && is(j, "=") && kind(j + 1, LyTok::NUM)) { const double b = T[j + 1].n * d; i = j + 2; if (is(i, "-") && kind(i + 1, LyTok::NUM)) i += 2; if (!s.mute && !s.grace) tempos.push_back({ s.t, b }); }
            return;
        }
        if (c == "time") { if (kind(i, LyTok::SCM)) i++; if (kind(i, LyTok::NUM)) { if (!s.mute) times[s.t] = { T[i].n, T[i + 2].n }; i += 3; } return; }
        if (c == "key") {
            if (!noteAt(i, p)) return; St a; p = pitch(i, a, true); static const int F[] = { 0, 2, 4, -1, 1, 3, 5 }; int sharps = F[p.step] + 7 * p.alter; const std::string m = kind(i, LyTok::CMD) ? T[i++].s : "";
            sharps -= m == "minor" ? 3 : m == "dorian" ? 2 : m == "phrygian" ? 4 : m == "lydian" ? -1 : m == "mixolydian" ? 1 : 0;
            if (!s.mute) keys.push_back({ s.t, s.track, sharps }); return;
        }
        if (c == "set" || c == "override") return setting(i);
        if (c == "revert" || c == "unset" || c == "omit" || c == "hide") { path(i); while (kind(i, LyTok::SCM) && !T[i].s.empty() && T[i].s[0] == '\'') i++; return; }
        if (c == "tweak") { const bool named = kind(i, LyTok::WORD); path(i); if (kind(i, LyTok::SCM) && (!named || T[i].s[0] == '\'')) i++; return value(i); }
        if (c == "shape") { value(i); return path(i); }
        if (c == "markup" || c == "markuplist") return markup(i);
        if (c == "clef" || c == "bar" || c == "include" || c == "language" || c == "version" || c == "ottava" || c == "barNumberCheck") { i++; return; }
        if (c == "accidentalStyle") { if (kind(i, LyTok::STR)) i++; else path(i); return; }
        if (c == "mark") { if (cmd(i, "markup")) { i++; markup(i); } else i++; return; }
        if (c == "change") { path(i); if (is(i, "=")) i += 2; return; }
        if (c == "with" || c == "header" || c == "paper" || c == "layout" || c == "midi" || c == "chordmode" || c == "lyricmode" || c == "figuremode" || c == "drummode") { if (is(i, "{")) block(i); else i++; return; }
        if (c == "addlyrics") { if (is(i, "{")) block(i); else silent(i, s); return; }
        if (c == "lyricsto") { i++; return silent(i, s); }
        if (c == "ifemidi") { silent(i, s); return item(i, s); }   // print it like this, or play it like that
        if (c == "keepWithTag") { const std::string was = keep; if (kind(i, LyTok::SCM)) keep = T[i++].s; item(i, s); keep = was; return; }
        if (c == "tag" && kind(i, LyTok::SCM) && !keep.empty() && T[i].s != keep) { i++; St m = s; m.mute++; item(i, m); s.rel = m.rel; return; }
        if (c == "after") { length(i, d); silent(i, s); return item(i, s); }
        if (c == "pitchedTrill") { item(i, s); while (T[i].k != LyTok::END && T[i].k != LyTok::WORD) item(i, s); St m = s; m.mute++; item(i, m); return; }
        if (c == "compressMusic") { double a = 1, b = 1; if (kind(i, LyTok::SCM)) { sscanf(T[i].s.c_str(), "'(%lf . %lf", &a, &b); i++; } return scaled(i, s, a / b); }
        if (c == "overrideProperty") { path(i); while (kind(i, LyTok::SCM)) i++; return; }
        if (c == "tupletSpan") { length(i, d); return; }
        if (c == "applyMusic" || c == "tag" || c == "removeWithTag") { if (kind(i, LyTok::SCM)) i++; return item(i, s); }
        if (c == "nomidi" || c == "withmidi" || c == "iftop" || c == "unfoldRepeats" || c == "sequential") return item(i, s);
        static const std::set<std::string> INK = { "(", ")", "[", "]", "once", "temporary", "stemUp", "stemDown", "stemNeutral", "slurUp", "slurDown", "slurNeutral", "tieUp", "tieDown", "tieNeutral", "phrasingSlurUp", "phrasingSlurDown",
            "phrasingSlurNeutral", "break", "noBreak", "pageBreak", "noPageBreak", "voiceOne", "voiceTwo", "voiceThree", "voiceFour", "oneVoice", "startTextSpan", "stopTextSpan", "dynamicUp", "dynamicDown", "dynamicNeutral",
            "autoBeamOff", "autoBeamOn", "stopTrillSpan", "tenuto", "portato", "laissezVibrer", "shiftOn", "shiftOff", "shiftOnn", "shiftOnnn", "numericTimeSignature", "defaultTimeSignature", "newSpacingSection", "arpeggioArrowUp",
            "arpeggioArrowDown", "arpeggioNormal", "tiny", "small", "normalsize", "mergeDifferentlyHeadedOn", "mergeDifferentlyHeadedOff", "mergeDifferentlyDottedOn", "mergeDifferentlyDottedOff", "compressFullBarRests",
            "expandFullBarRests", "tupletUp", "tupletDown", "tupletNeutral", "dotsUp", "dotsDown", "dotsNeutral", "germanChords", "breathe", "crescTextCresc", "dimTextDim", "dimTextDecresc", "crescHairpin", "dimHairpin", "default",
            "hideNotes", "unHideNotes", "null", "unaCorda", "treCorde", "tutti", "espressivo", "upbow", "downbow", "parenthesize", "cadenzaOn", "cadenzaOff", "startGroup", "stopGroup", "noBeam", "glissando", "sostenutoOn", "sostenutoOff", "~",
            "fermataMarkup", "repeatTie", "crossStaff", "setTextCresc", "setTextDim", "articulate" };
        if (!INK.count(c)) unknown["\\" + c]++;
    }

    // ---- from what is written to what is heard ----
    double bpmAt(double t) const { double b = o.bpm > 0 ? o.bpm : 100; for (const auto& q : tempos) if (q.first <= t + 1e-6) b = q.second; return b; }
    int sharpsAt(double t, int track) const { int s = 0; for (const Key& k : keys) if (k.t <= t + 1e-6 && (k.track == track || k.track < 0)) s = k.sharps; return s; }
    int neighbour(int key, int sharps, int dir) const {      // the next note of the scale
        static const int MAJ[] = { 1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 0, 1 }; const int tonic = ((sharps * 7) % 12 + 12) % 12;
        for (int k = key + dir;; k += dir) if (MAJ[((k - tonic) % 12 + 12) % 12]) return k;
    }
    typedef std::vector<std::pair<double, double>> Curve;
    Curve curve(int track) const {
        std::vector<Dyn> v; const int g = trackGroup[track] >= 0 ? -1 - trackGroup[track] : track;
        for (const Dyn& d : dyns) if (d.where == g) v.push_back(d);
        std::stable_sort(v.begin(), v.end(), [](const Dyn& a, const Dyn& b) { return a.t != b.t ? a.t < b.t : (a.kind == 2 ? 0 : a.kind == 0 ? 1 : 2) < (b.kind == 2 ? 0 : b.kind == 0 ? 1 : 2); });
        Curve c = { { 0, 72 } }; double cur = 72; int hair = 0;
        for (size_t i = 0; i < v.size(); i++) {
            const Dyn& d = v[i];
            if (d.kind == 0) { if (!hair) c.push_back({ d.t, cur }); c.push_back({ d.t, cur = d.v }); hair = 0; }
            else if (d.kind == 2) { if (!hair) continue; double to = std::clamp(cur + hair * 18, 30.0, 118.0); for (size_t j = i + 1; j < v.size() && v[j].t <= d.t + 1; j++) if (v[j].kind == 0) { to = v[j].v; break; } c.push_back({ d.t, cur = to }); hair = 0; }
            else { if (hair) { cur = std::clamp(cur + hair * 14, 30.0, 118.0); } c.push_back({ d.t, cur }); hair = d.kind; }
        }
        if (hair) c.push_back({ c.back().first + 12, std::clamp(cur + hair * 18, 30.0, 118.0) });
        return c;
    }
    static double read(const Curve& c, double t) {
        size_t i = 0; while (i + 1 < c.size() && c[i + 1].first <= t + 1e-6) i++;
        if (i + 1 >= c.size()) return c[i].second;
        const double w = c[i + 1].first - c[i].first; return w < 1e-6 ? c[i].second : c[i].second + (c[i + 1].second - c[i].second) * (t - c[i].first) / w;
    }
    void finish() {
        if (o.bpm > 0) { if (o.oneTempo) tempos.clear(); else tempos.erase(std::remove_if(tempos.begin(), tempos.end(), [](const std::pair<double, double>& p) { return p.first < 1e-6; }), tempos.end()); }
        for (const auto& t : o.tempos) tempos.push_back(t);
        std::stable_sort(tempos.begin(), tempos.end(), [](const std::pair<double, double>& a, const std::pair<double, double>& b) { return a.first < b.first; });
        std::stable_sort(keys.begin(), keys.end(), [](const Key& a, const Key& b) { return a.t < b.t; });
        if (o.even) dyns.clear();
        auto sweep = [&] { notes.erase(std::remove_if(notes.begin(), notes.end(), [](const LyNote& n) { return n.dead; }), notes.end()); };
        auto sorted = [&] { std::stable_sort(notes.begin(), notes.end(), [](const LyNote& a, const LyNote& b) { return a.track != b.track ? a.track < b.track : a.t < b.t; }); };
        sweep();
        std::vector<LyNote> g; for (LyNote& n : notes) if (n.graceAt >= 0) { g.push_back(n); n.dead = true; } sweep(); sorted();
        for (size_t i = 0; i < notes.size(); i++) {          // ties
            LyNote& n = notes[i]; if (n.dead) continue;
            for (size_t j = i + 1; n.tie && j < notes.size() && notes[j].track == n.track && notes[j].t <= n.t + n.len + .01; j++)
                if (!notes[j].dead && notes[j].key == n.key && std::fabs(notes[j].t - n.t - n.len) < .01) { n.len += notes[j].len; n.tie = notes[j].tie; n.gate = notes[j].gate; notes[j].dead = true; }
        }
        sweep();
        std::vector<Curve> cv; for (size_t i = 0; i < trackName.size(); i++) cv.push_back(curve((int)i));
        for (LyNote& n : notes) n.vel = (int)std::lround(std::clamp(read(cv[n.track], n.t) + n.accent, 18.0, 126.0));
        for (const LyNote& q : g) {                          // the little notes before the big one
            LyNote n = q; const double sec = 60 / bpmAt(q.graceAt); double all = std::min(q.graceLen, q.graceCount * .085 / sec), start = q.graceAt - all;
            if (q.appog) { double main = 1e9; for (const LyNote& m : notes) if (m.track == q.track && std::fabs(m.t - q.graceAt) < 1e-6) main = std::min(main, m.len); all = std::min(q.graceLen, main < 1e8 ? main / 2 : q.graceLen); start = q.graceAt; }
            const double f = q.graceLen > 0 ? all / q.graceLen : 0; n.t = start + q.t * f; n.len = q.len * f; n.graceAt = -1; n.vel = (int)std::clamp(read(cv[n.track], q.graceAt) - (q.appog ? 0 : 8), 18.0, 120.0);
            if (q.appog && q.t < 1e-9) for (LyNote& m : notes) if (m.track == q.track && std::fabs(m.t - q.graceAt) < 1e-6 && m.ornament >= 0) { m.t += all; m.len -= all; m.ornament |= 64; }
            notes.push_back(n);
        }
        std::vector<LyNote> extra;
        for (LyNote& n : notes) {
            const double sec = 60 / bpmAt(n.t); const int orn = n.ornament & 15;
            if (n.tremolo > 0) {
                const double step = 4.0 / n.tremolo; const int k = (int)std::lround(n.len / step); if (k < 2) continue;
                for (int q = 1; q < k; q++) { LyNote m = n; m.tremolo = 0; m.t = n.t + q * n.len / k; m.len = n.len / k; m.vel = n.vel - (q & 1 ? 6 : 0); extra.push_back(m); }
                n.len /= k; continue;
            }
            if (n.arp > 0) { const double d = std::min(n.arp * .035 / sec, n.len * .5); n.t += d; n.len -= d; }
            if (orn == ORN_NONE) continue;
            const int sh = sharpsAt(n.t, n.track), up = neighbour(n.key, sh, 1), low = n.key - 1; const double fast = .075 / sec; std::vector<int> v;
            if (orn == ORN_TRILL) { int k = std::max(3, (int)(n.len / fast)); if (!(k & 1)) k--; for (int q = 0; q < k; q++) v.push_back(q & 1 ? up : n.key); }
            if (orn == ORN_PRALL) v = { n.key, up, n.key };
            if (orn == ORN_MORDENT) v = { n.key, low, n.key };
            if (orn == ORN_TURN) v = { up, n.key, low, n.key };
            const double each = orn == ORN_TRILL ? n.len / v.size() : std::min(fast, n.len / (v.size() + 1)); const LyNote was = n;
            for (size_t q = 0; q < v.size(); q++) { LyNote m = was; m.ornament = 0; m.key = v[q]; m.t = was.t + q * each; m.len = q + 1 < v.size() ? each : was.t + was.len - m.t; m.gate = q + 1 < v.size() ? 1 : was.gate; if (!q) n = m; else extra.push_back(m); }
        }
        notes.insert(notes.end(), extra.begin(), extra.end());
        if (o.cut > 0) for (LyNote& n : notes) { if (n.t >= o.cut - 1e-6) n.dead = true; n.len = std::min(n.len, o.cut - n.t); } sweep();
        double first = 0; for (const LyNote& n : notes) first = std::min(first, n.t);
        if (first < 0) { for (LyNote& n : notes) n.t -= first; for (auto& t : tempos) if (t.first > 0) t.first -= first; for (auto& f : fermatas) f.first -= first; for (auto& p : peds) p.t -= first; }
        for (LyNote& n : notes) n.len = std::max(.04, n.len * n.gate); sorted();
        for (size_t i = 0; i < notes.size(); i++) for (size_t j = i + 1; j < notes.size() && notes[j].track == notes[i].track && !notes[i].dead; j++) {   // one key can not be struck twice at once
            if (notes[j].t >= notes[i].t + notes[i].len) { if (notes[j].t > notes[i].t + 64) break; continue; }
            if (notes[j].key != notes[i].key || notes[j].dead) continue;
            if (notes[j].t - notes[i].t < .01) { notes[i].len = std::max(notes[i].len, notes[j].len); notes[i].vel = std::max(notes[i].vel, notes[j].vel); notes[j].dead = true; } else notes[i].len = notes[j].t - notes[i].t;
        }
        sweep();
    }
};

inline MidiOut Score::write(const std::string& title, const std::string& composer) const {
    MidiOut m; m.track(title); m.meta(0, 0, 1, composer); m.tempo(0, bpmAt(0));
    for (const auto& t : times) m.timeSig(t.first, t.second.first, t.second.second);
    std::set<double> done;
    for (const auto& t : tempos) if (t.first > 1e-6) m.tempo(t.first, t.second);
    for (const auto& f : fermatas) if (f.second > 0 && f.second < 8 && done.insert(f.first).second) { m.tempo(f.first, bpmAt(f.first) * .5); m.tempo(f.first + f.second, bpmAt(f.first + f.second)); }
    int out = 0; const int count = (int)trackName.size(); std::vector<int> used;
    for (int t = 0; t < count; t++) if (std::any_of(notes.begin(), notes.end(), [&](const LyNote& n) { return n.track == t; })) used.push_back(t);
    for (int t : used) {
        const int n = out++, prog = o.prog.empty() ? 0 : o.prog[std::min(n, (int)o.prog.size() - 1)], vol = o.vol.empty() ? 100 : o.vol[std::min(n, (int)o.vol.size() - 1)]; const bool tri = n == o.triangle; const int ch = tri ? 9 : n % 15 + (n % 15 > 8);
        const int k = m.track(trackName[t]); if (!tri) m.ev(k, 0, 0xC0 | ch, prog);
        const bool piano = trackGroup[t] >= 0 && used.size() < 4;
        m.ev(k, 0, 0xB0 | ch, 7, vol); m.ev(k, 0, 0xB0 | ch, 10, piano || used.size() < 2 ? 64 : 28 + 72 * n / std::max(1, (int)used.size() - 1));
        double end = 0; for (const LyNote& q : notes) if (q.track == t) { m.note(k, ch, q.t, q.len, tri ? 81 : q.key, q.vel); end = std::max(end, q.t + q.len); }
        if (o.pedal > 0) { for (double b = 0; b < end; b += o.pedal) { m.ev(k, b, 0xB0 | ch, 64, 0); m.ev(k, b + .06, 0xB0 | ch, 64, 100); } m.ev(k, end + 1, 0xB0 | ch, 64, 0); }
        else { const int g = trackGroup[t] >= 0 ? -1 - trackGroup[t] : t; bool any = false; for (const Ped& p : peds) if (p.where == g) { m.ev(k, p.down ? p.t + .05 : p.t, 0xB0 | ch, 64, p.down ? 100 : 0); any = true; } if (any) m.ev(k, end + 1, 0xB0 | ch, 64, 0); }
    }
    return m;
}
