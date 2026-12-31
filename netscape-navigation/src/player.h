// player.h - the Music folder and the Music Player. All songs are .mid files packed into the program (music\ in the source), one packet for
// every genre, played by synth.h. A packet is opened when one of its songs is played
#pragma once
#include "musiclib.h"

// ------------------------------------------------------------------ the songs, and which one comes next
#ifdef _MSC_VER
#pragma optimize("s", on)   // small instead of fast: nothing in here has to hurry
#endif
struct Track { str folder, genre, file, title; double len = 0, level = 0; bool demo = false; int piece = 0, kb = 0; std::vector<u8> mid; };   // piece: where it is packed (musiclib.h). mid: only when it is somebody's own file
static str clockText(double s) { const int v = (int)std::max(0.0, s); char b[24]; snprintf(b, sizeof b, "%02d:%02d", v / 60, v % 60); return b; }
struct Jukebox {
    enum { CONTINUE, SHUFFLE, PROGRAM, REPEAT, MODES_ };
    struct Genre { str folder, name; int n = 0; };
    std::vector<Track> lib; std::vector<Genre> genres; std::vector<str> discs;   // genres from A to Z. The first disc is everything
    std::vector<int> list, prog; int disc = 0, genre = -1, cur = -1, mode = CONTINUE; bool left = false;   // list: the tracks of this genre, or of the whole disc (-1), from genre to genre. cur: a place in lib
    int opened = -1; std::vector<MusicFile> piece;          // the genre that was unpacked last
    const Song* song = nullptr; std::deque<std::unique_ptr<Song>> kept; std::unique_ptr<GmSet> set; Rng dice{ 1997 };
    void open() {
        if (!lib.empty()) return;
        dice = Rng(DR.next()); const std::vector<u8> d = packedPiece(L"MUSIC", L"ZTEXT", 0); str f[10]; int k = 0;
        for (u8 c : d) {
            if (c != '\t' && c != '\n') { f[k] += (char)c; continue; }
            if (c == '\t' && k < 9) { k++; continue; }
            Track t; t.piece = atoi(f[0].c_str()); t.folder = f[1]; t.genre = f[2]; t.file = f[3]; t.len = atoi(f[6].c_str()) / 1000.0; t.level = atof(f[7].c_str()); t.demo = f[8] == "1"; t.kb = atoi(f[9].c_str()); t.title = t.demo ? f[4] : f[5] + " - " + f[4]; lib.push_back(std::move(t)); for (auto& q : f) q.clear(); k = 0;
        }
        mine(); std::stable_sort(lib.begin(), lib.end(), [](const Track& a, const Track& b) { return a.genre != b.genre ? a.genre < b.genre : a.title < b.title; });
        for (auto& t : lib) { if (genres.empty() || genres.back().name != t.genre) genres.push_back({ t.folder, t.genre, 0 }); genres.back().n++; if (std::find(discs.begin(), discs.end(), t.folder) == discs.end()) discs.push_back(t.folder); }
        std::sort(discs.begin(), discs.end()); discs.insert(discs.begin(), "Everything"); insert(0);
    }
    std::vector<u8> midi(int k) {                            // the .mid file of a song
        const Track& t = lib[k]; if (!t.mid.empty()) return t.mid;
        if (opened != t.piece) { opened = t.piece; piece = MusicPack().unpack(packedPiece(L"MUSIC", L"ZTEXT", (u32)t.piece)); }
        for (auto& f : piece) if (f.file == t.file) { MidiOut m = f.mid; return m.bytes(); }
        return {};
    }
    Song read(int k) { const std::vector<u8> d = midi(k); return readMidi(d.data(), d.size()); }
    std::vector<int> of(int d, int g) const { std::vector<int> v; for (int k = 0; k < (int)lib.size(); k++) if (g >= 0 ? lib[k].genre == genres[g].name : !d || lib[k].folder == discs[d]) v.push_back(k); return v; }   // the songs of a genre, or of a disc
    std::vector<int> kinds(int d) const { std::vector<int> v; for (int k = 0; k < (int)genres.size(); k++) if (!d || genres[k].folder == discs[d]) v.push_back(k); return v; }   // the genres on a disc
    // .mid files that somebody has put into music\ next to the program
    void mine() {
        if (g_test) return;
        const std::wstring dir = g_dir + L"\\music\\"; WIN32_FIND_DATAW q; HANDLE h = FindFirstFileW((dir + L"*.mid").c_str(), &q); if (h == INVALID_HANDLE_VALUE) return;
        do {
            FILE* f = _wfopen((dir + q.cFileName).c_str(), L"rb"); if (!f) continue;
            Track t; t.mid.resize(std::min<size_t>(q.nFileSizeLow, 8 << 20)); t.mid.resize(fread(t.mid.data(), 1, t.mid.size(), f)); fclose(f); const Song s = readMidi(t.mid.data(), t.mid.size()); if (!s.ok) continue;
            for (const wchar_t* c = q.cFileName; *c; c++) t.file += *c < 127 ? (char)*c : '_';
            t.folder = t.genre = "My Own"; t.kb = (int)t.mid.size() / 1024 + 1; t.title = s.title.empty() ? t.file.substr(0, t.file.size() - 4) : s.title; t.len = s.len; lib.push_back(std::move(t));
        } while (lib.size() < 6000 && FindNextFileW(h, &q));
        FindClose(h);
    }
    void insert(int i, int g = -1) { disc = clampv(i, 0, (int)discs.size() - 1); genre = g; prog.clear(); list = of(disc, g); }
    str called() const { return genre >= 0 ? genres[genre].name : all(disc); }
    str all(int d) const { return d ? "All of " + discs[d] : "All genres"; }
    int place() const { for (size_t i = 0; i < list.size(); i++) if (list[i] == cur) return (int)i; return -1; }
    bool on() const { return song && g_box.play; }
    double pos() const { const double q = g_box.seek; return !song ? 0 : g_box.next.load() ? 0 : q >= 0 ? q : g_box.pos.load(); }
    double len() const { return song ? song->len : cur >= 0 ? lib[cur].len : 0; }
    void choose(int k) {                                    // puts it in, and does not start it
        stop(); song = nullptr; cur = k;
    }
    void play(int k) {
        if (k < 0 || k >= (int)lib.size()) return;
        if (!set) { set.reset(new GmSet); set->load(); g_box.set = set.get(); }
        kept.emplace_back(new Song(read(k))); if (kept.size() > 6) kept.pop_front();   // the sound thread has long left the old ones
        if (lib[k].level <= 0) lib[k].level = songLevel(*kept.back(), *set);   // one of your own: listen to it first
        kept.back()->gain = (float)lib[k].level; song = kept.back().get(); cur = k; g_box.seek = -1; g_box.next = song; g_box.play = true;
    }
    void toggle() { if (on()) g_box.play = false; else if (song) g_box.play = true; else play(cur >= 0 ? cur : first()); }
    void stop() { g_box.play = false; if (song) g_box.seek = 0.0; }
    void seek(double s) { if (song) g_box.seek = clampv(s, 0.0, std::max(0.0, song->len - .1)); }
    int first() { return mode == PROGRAM && !prog.empty() ? prog[0] : mode == SHUFFLE && list.size() > 1 ? list[dice.i((int)list.size())] : list.empty() ? -1 : list[0]; }
    int after(int dir) {
        const std::vector<int>& l = mode == PROGRAM && !prog.empty() ? prog : list; const int n = (int)l.size(); if (!n) return -1;
        if (mode == SHUFFLE && dir > 0 && n > 1) { int k; do k = l[dice.i(n)]; while (k == cur); return k; }
        const auto it = std::find(l.begin(), l.end(), cur); return it == l.end() ? l[0] : l[((int)(it - l.begin()) + dir + n) % n];
    }
    void step(int dir) { if (dir < 0 && pos() > 3) { seek(0); return; } const int k = after(dir); if (on()) play(k); else choose(k); }
    void tick() {                                           // once per picture: when a song has ended, the next one
        if (!song || g_box.done.load() != song || !g_box.play) return;
        if (mode == REPEAT) { play(cur); return; }
        if (mode == PROGRAM && !prog.empty() && cur == prog.back()) { stop(); return; }
        play(after(1));
    }
    void save(int k) {
        if (k < 0) return;
        const std::wstring d = g_dir + L"\\midi"; CreateDirectoryW(d.c_str(), 0);
        if (writeFile(d + L"\\" + widen(lib[k].file), midi(k))) toast("Saved as midi\\" + lib[k].file); else msg("Save", "The disk said no.", "floppy");
    }
};
static Jukebox JUKE;

// ------------------------------------------------------------------ letters with soft edges, and what the player is made of
struct SoftFace { int h = 0, asc = 0; struct G { int w = 0, ox = 0, adv = 0; std::vector<u8> a; } g[128]; };
static const SoftFace& softFace(int px) {
    static std::map<int, SoftFace> had; auto it = had.find(px); if (it != had.end()) return it->second;
    SoftFace& q = had[px]; HDC dc = CreateCompatibleDC(0); HFONT f = CreateFontW(-px, 0, 0, 0, 700, 0, 0, 0, ANSI_CHARSET, OUT_TT_PRECIS, 0, ANTIALIASED_QUALITY, 0, L"Trebuchet MS"); HGDIOBJ of = SelectObject(dc, f); TEXTMETRICW tm; GetTextMetricsW(dc, &tm);
    const int W = px * 3 + 16, H = tm.tmHeight; q.h = H; q.asc = tm.tmAscent; BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = W; bi.bmiHeader.biHeight = -H; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; void* bits = 0; HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, 0, 0); HGDIOBJ ob = SelectObject(dc, bm); SetTextColor(dc, 0xFFFFFF); SetBkMode(dc, TRANSPARENT);
    for (int c = 32; c < 127; c++) { memset(bits, 0, (size_t)W * H * 4); const wchar_t wc = (wchar_t)c; TextOutW(dc, 6, 0, &wc, 1); GdiFlush(); SIZE z; GetTextExtentPoint32W(dc, &wc, 1, &z); const u32* p = (const u32*)bits; int a = W, b = -1; for (int i = 0; i < W * H; i++) if (p[i] & 0xFF00) { a = std::min(a, i % W); b = std::max(b, i % W); } auto& g = q.g[c]; g.adv = z.cx; if (b < 0) continue; g.w = b - a + 1; g.ox = a - 6; for (int y = 0; y < H; y++) for (int x = a; x <= b; x++) g.a.push_back((u8)(p[y * W + x] >> 8)); }
    SelectObject(dc, ob); SelectObject(dc, of); DeleteObject(bm); DeleteObject(f); DeleteDC(dc); return q;
}
static int softW(int px, const str& s) { const SoftFace& f = softFace(px); int w = 0; for (char c : s) if (c >= 32 && c < 127) w += f.g[(int)c].adv; return w; }
static str softFit(int px, str s, int w) { if (softW(px, s) <= w) return s; while (!s.empty() && softW(px, s + "...") > w) s.pop_back(); return s + "..."; }
static void softRaw(int px, int x, int y, const str& s, u32 col) {
    const SoftFace& f = softFace(px); const Box cl = SF->c;
    for (char c : s) { if (c < 32 || c >= 127) continue; const auto& g = f.g[(int)c]; for (int j = 0; j < f.h && g.w; j++) for (int i = 0; i < g.w; i++) if (const u8 a = g.a[(size_t)j * g.w + i]) if (cl.in(x + g.ox + i, y + j)) { u32& d = SF->p[(size_t)(y + j) * SF->w + x + g.ox + i]; d = mixu(d, col, a / 255.f); } x += g.adv; }
}
// white with a hard black shadow, like on the machine under the television
static void soft(int px, int x, int y, const str& s, u32 col = 0xF0F0F0, bool shadow = true) { if (shadow) { if (px > 13) softRaw(px, x + 2, y + 2, s, 0); softRaw(px, x + 1, y + 1, s, 0); } softRaw(px, x, y, s, col); }
static void softMid(int px, Box b, const str& s, u32 col = 0xF0F0F0, bool shadow = true) { soft(px, b.x + (b.w - softW(px, s)) / 2, b.y + (b.h - softFace(px).h) / 2, s, col, shadow); }

namespace cdi {
static const u32 PURPLE = 0x35188C, TEAL = 0x209080, OCHRE = 0xC8A820, BLUE = 0x2830B0, COAL = 0x383838, BLACK = 0x080808;
static const int T = 41;                                     // one tile, with its lines
// gray tiles, darker on the left. The lines cross at ox, oy
static void tiles(Box b, int ox, int oy) {
    for (int x = b.x; x < b.x + b.w; x++) {
        const u32 face_ = mixu(0x585C5A, 0xACACAC, (x - b.x) / (float)b.w); const int u = imod(x - ox, T); if (u == T - 1) { fillB(x, b.y, 1, b.h, 0x0C0C0C); continue; }
        fillB(x, b.y, 1, b.h, u ? face_ : mixu(face_, 0xFFFFFF, .5f));
    }
    for (int y = b.y; y < b.y + b.h; y++) { const int v = imod(y - oy, T); if (v == T - 1) fillB(b.x, y, b.w, 1, 0x0C0C0C); if (!v) for (int x = b.x; x < b.x + b.w; x++) if (imod(x - ox, T) != T - 1) dot1(x, y, mixu(mixu(0x585C5A, 0xACACAC, (x - b.x) / (float)b.w), 0xFFFFFF, .5f)); }
}
static void metal(Box b, bool in) {
    gradB(b.x, b.y, b.w, b.h, in ? 0x3C3C3C : 0x707070, in ? 0x686868 : 0xA4A4A4); const u32 hi = in ? 0x101010 : 0xD8D8D8, lo = in ? 0xB0B0B0 : 0x101010;
    fillB(b.x, b.y, b.w, 1, hi); fillB(b.x, b.y, 1, b.h, hi); fillB(b.x, b.y + b.h - 1, b.w, 1, lo); fillB(b.x + b.w - 1, b.y, 1, b.h, lo);
}
enum { S_PLAY, S_PAUSE, S_STOP, S_PREV, S_NEXT, S_BACK, S_FORE, S_EJECT, S_REC, S_DOWN };
static void sign(int k, int cx, int cy, int z, u32 col) {   // z: half of its height
    auto tri = [&](int x, int dir) { for (int i = 0; i < z * 3 / 2; i++) { const int h = z - i * 2 / 3; fillB(dir > 0 ? x + i : x + z * 3 / 2 - 1 - i, cy - h, 1, h * 2 + 1, col); } }; const int w = z * 3 / 2;
    if (k == S_PLAY) for (int i = 0; i < z * 2 + 2; i++) { const int h = z - i * z / (z * 2 + 2); fillB(cx - z - 1 + i, cy - h, 1, h * 2 + 1, col); }
    if (k == S_PAUSE) { fillB(cx - z + 1, cy - z, z - 2, z * 2 + 1, col); fillB(cx + 2, cy - z, z - 2, z * 2 + 1, col); }
    if (k == S_STOP) fillB(cx - z + 1, cy - z + 1, z * 2 - 1, z * 2 - 1, col);
    if (k == S_BACK || k == S_PREV) { tri(cx - w, -1); tri(cx, -1); } if (k == S_FORE || k == S_NEXT) { tri(cx - w, 1); tri(cx, 1); }
    if (k == S_PREV) fillB(cx - w - 3, cy - z, 2, z * 2 + 1, col); if (k == S_NEXT) fillB(cx + w + 1, cy - z, 2, z * 2 + 1, col);
    if (k == S_EJECT) { for (int i = 0; i < z; i++) fillB(cx - i - 1, cy - z + i, i * 2 + 2, 1, col); fillB(cx - z, cy + 2, z * 2, 3, col); }
    if (k == S_REC) for (int j = -z; j <= z; j++) for (int i = -z; i <= z; i++) if (i * i + j * j <= z * z + z / 2) dot1(cx + i, cy + j, col);
    if (k == S_DOWN) for (int i = 0; i < z; i++) fillB(cx - z + i, cy - z / 2 + i, (z - i) * 2, 1, col);
}
}

// ------------------------------------------------------------------ the player
struct PlayerWin : Win {
    enum { NOTHING, LIST_DISC, LIST_GENRE, LIST_TRACK, PAD };   // what lies on top of it
    bool tiny = false, live = true; int over = NOTHING, sc = 0, padPage = 0; double seekAt = 0, drag = -1; Box home = {};
    PlayerWin() { title = "Music Player"; icon = "cdplayer"; barA = cdi::PURPLE; barB = 0x8468D8; size(); JUKE.open(); if (JUKE.cur < 0) JUKE.cur = JUKE.first(); }
    ~PlayerWin() { JUKE.stop(); }
    void size() { w = 8 + (tiny ? 368 : 492); h = 28 + (tiny ? 163 : 398); }
    bool hit(Box b) const { return live && hot(b); }
    bool metalButton(Box b, bool held = false) const { cdi::metal(b, held || (hit(b) && IN_.down)); return hit(b) && IN_.press; }
    bool word(Box b, const str& s, bool held) { const bool p = metalButton(b, held); const int o = held || (hit(b) && IN_.down); softMid(13, { b.x + o, b.y - 1 + o, b.w, b.h }, s, held ? 0xFFFFFF : 0xE8E8E8); return p; }
    bool key98(Box b, int sign_, bool held = false, u32 col = 0x080808, int z = 6) {
        const bool p = metalButton(b, held); const int o = held || (hit(b) && IN_.down), cx = b.x + b.w / 2 + o, cy = b.y + b.h / 2 + o;
        if (!held) cdi::sign(sign_, cx + 1, cy + 1, z, 0xC4C4C4);
        cdi::sign(sign_, cx, cy, z, col); return p;
    }
    // << and >>: a click is 5 seconds, and it keeps winding while the button is down
    void wind(Box b, int dir) { if (key98(b, dir < 0 ? cdi::S_BACK : cdi::S_FORE)) { JUKE.seek(JUKE.pos() + dir * 5); seekAt = g_now + 350; } else if (hit(b) && IN_.down && g_now > seekAt && seekAt > 0) { JUKE.seek(JUKE.pos() + dir * 2); seekAt = g_now + 110; } }
    void transport(Box b, int s) {
        using namespace cdi; if (s == S_BACK) { wind(b, -1); return; } if (s == S_FORE) { wind(b, 1); return; }
        const bool on = JUKE.on(), idle = !JUKE.song || (!on && JUKE.pos() < .01); const bool held = s == S_PLAY ? on : s == S_PAUSE ? !on && !idle : s == S_STOP ? idle : false;
        if (!key98(b, s, held, s == S_REC ? 0xB01010 : 0x080808, s == S_PLAY && b.w > 60 ? 8 : 6)) return;
        if (s == S_PLAY) JUKE.toggle(); if (s == S_PAUSE && !idle) JUKE.toggle(); if (s == S_STOP) JUKE.stop(); if (s == S_PREV) JUKE.step(-1); if (s == S_NEXT) JUKE.step(1); if (s == S_REC) JUKE.save(JUKE.cur);
        if (s == S_EJECT) openMenu(b.x, b.y + b.h, discMenu());
    }
    std::vector<MenuItem> discMenu() { std::vector<MenuItem> m; for (int i = 0; i < (int)JUKE.discs.size(); i++) m.push_back({ JUKE.discs[i] + (i == JUKE.disc ? "  (in)" : ""), [i, this] { putIn(i); } }); return m; }
    void putIn(int i, int g = -1) { const bool was = JUKE.on(); JUKE.insert(i, g); padPage = 0; const int k = JUKE.first(); if (was) JUKE.play(k); else JUKE.choose(k); }
    void setMode(int m) { JUKE.mode = m; if (m == Jukebox::PROGRAM) { over = tiny ? NOTHING : PAD; padPage = 0; } }
    void menus(Box c) {
        gradB(c.x, c.y, c.w, 20, 0x2C2E2D, 0x545454); fillB(c.x, c.y + 19, c.w, 1, 0); static const char* const N[] = { "Disc", "View", "Options", "Help" }; int x = c.x + 4;
        for (int i = 0; i < 4; i++) {
            const Box b = { x, c.y + 1, softW(13, N[i]) + 16, 18 }; x += b.w; const bool h = hit(b); if (h) fillB(b.x, b.y, b.w, b.h, cdi::TEAL); soft(13, b.x + 8, b.y, N[i]); if (!h || !IN_.press) continue;
            std::vector<MenuItem> m; auto tick = [](bool on, const str& s) { return (on ? "* " : "   ") + s; };
            if (i == 0) { m = discMenu(); m.push_back({ "-" }); m.push_back({ "Save as a real .mid file", [] { JUKE.save(JUKE.cur); } }); m.push_back({ "Exit", [this] { dead = true; } }); }
            if (i == 1) { m.push_back({ tick(!tiny, "All of it"), [this] { shape(false); } }); m.push_back({ tick(tiny, "Only the wave"), [this] { shape(true); } }); m.push_back({ "-" }); m.push_back({ "Track numbers", [this] { shape(false); over = PAD; } }); m.push_back({ "Music folder", [] { openMusicFolder(); } }); }
            if (i == 2) { static const char* const M[] = { "Continue", "Shuffle", "Program", "Repeat this one" }; for (int k = 0; k < 4; k++) m.push_back({ tick(JUKE.mode == k, M[k]), [this, k] { setMode(k); } }); m.push_back({ tick(JUKE.left, "Time that is left"), [] { JUKE.left ^= 1; } }); m.push_back({ "-" }); static const char* const R[] = { "Dome", "Hall", "Church", "Studio", "Direct" }; for (int k = 0; k < NROOMKIND; k++) m.push_back({ tick(g_box.room == k, R[k]), [k] { g_box.room = k; } }); }
            if (i == 3) { m.push_back({ "What is playing?", [] { about(); } }); m.push_back({ "Who is playing it?", [] { band(); } }); }
            openMenu(b.x, b.y + b.h, m);
        }
    }
    static void openMusicFolder();
    static void about() { if (JUKE.cur < 0) return; const Track& t = JUKE.lib[JUKE.cur]; msg("Music Player", t.title + "\n" + t.genre + "\n\n" + (t.folder == "My Own" ? "You brought this one yourself. It is not our fault." : t.demo ? "A demo song, written for this computer. It shows what " + t.genre + " would sound like if nobody could afford a synthesizer." : "The composer has been dead for so long that this is free. Please do not thank them, they can not hear you either."), "music"); }
    static void band() { msg("Music Player", !JUKE.set ? "Nobody yet. Press Play and they will come in." : JUKE.set->real ? "The 128 people who live on your sound card. They came with the computer. They are not paid.\n\nThe drummer is channel 10. Do not make eye contact." : "The usual band is not on this computer, so four waves and a box of noise are filling in. They are doing their best.", "music"); }
    void shape(bool t) { over = NOTHING; if (t == tiny) return; tiny = t; size(); fitWin(this); }
    void panel(int x, int y, int cols, int rows, u32 c) { fillB(x + 1, y + 1, cols * cdi::T - 2, rows * cdi::T - 2, c); }
    void scope(Box b) {
        fillB(b.x, b.y, b.w, b.h, 0x000000); const unsigned end = g_box.waveAt.load(std::memory_order_acquire); const int n = MusicBox::SCOPE, step = 3, mid = b.y + b.h / 2; const bool on = JUKE.on();
        // the picture starts where the wave goes up through the middle, or it would jump about
        unsigned at = end - b.w * step - 900; for (int i = 0; i < 800; i++) if (g_box.wave[(at + i) % n] < 0 && g_box.wave[(at + i + 1) % n] >= 0) { at += i; break; }
        int was = mid; for (int x = 0; x < b.w; x++) { float v = 0; if (on) for (int k = 0; k < step; k++) v += g_box.wave[(at + x * step + k) % n] / step; const int y = clampv(mid - (int)(v * b.h * 1.1f), b.y + 1, b.y + b.h - 2); if (!x) was = y; const int a = std::min(y, was), z = std::max(y, was); fillB(b.x + x, a, 1, z - a + 1, 0x20E020); was = y; }
    }
    void timeBox(Box b, const char* s, double t) { char q[32]; snprintf(q, sizeof q, "%.2f sec.", t); softMid(11, { b.x, b.y + 4, b.w, 14 }, s, 0xF0F0F0, false); softMid(11, { b.x, b.y + 19, b.w, 14 }, q, 0xF0F0F0, false); }
    void waves(int x, int y, int side, int mid) { panel(x, y, side, 1, cdi::COAL); timeBox({ x, y, side * cdi::T, cdi::T }, "Position:", drag >= 0 ? drag : JUKE.pos()); panel(x + side * cdi::T, y, mid, 1, 0); scope({ x + side * cdi::T + 1, y + 1, mid * cdi::T - 2, cdi::T - 2 }); panel(x + (side + mid) * cdi::T, y, side, 1, cdi::COAL); timeBox({ x + (side + mid) * cdi::T, y, side * cdi::T, cdi::T }, "Length:", JUKE.len()); }
    void slider(Box b) {
        const double len = std::max(.1, JUKE.len()); const int run = b.w - 12, cy = b.y + b.h / 2; if (hit(b) && IN_.press && JUKE.song) { g_drag = this; drag = 0; }
        if (drag >= 0 && g_drag == this) drag = clampv((IN_.mx - b.x - 6) / (double)run, 0.0, 1.0) * len; if (drag >= 0 && (!IN_.down || g_drag != this)) { JUKE.seek(drag); drag = -1; }
        fillB(b.x, cy - 2, b.w, 4, 0x0C0C0C); fillB(b.x, cy + 2, b.w, 1, 0xD8D8D8); fillB(b.x + b.w - 1, cy - 2, 1, 5, 0xD8D8D8); const int x = b.x + (int)(clampv((drag >= 0 ? drag : JUKE.pos()) / len, 0.0, 1.0) * run); fillB(b.x + 1, cy - 1, std::max(0, x - b.x - 1), 2, cdi::TEAL); cdi::metal({ x, cy - 11, 12, 22 }, drag >= 0);
    }
    // a name, a black box with what is in it, and a button for the rest
    void field(int x, int y, const char* name, const str& s, const str& code, int list) {
        soft(13, x + 74 - softW(13, name), y + 2, name); const Box b = { x + 80, y, 10 * cdi::T - 80 - 8, 22 }; fillB(b.x, b.y, b.w, b.h, list ? cdi::BLACK : 0x505050); fillB(b.x, b.y, b.w, 1, 0); fillB(b.x, b.y, 1, b.h, 0); fillB(b.x, b.y + b.h - 1, b.w, 1, 0x909090); fillB(b.x + b.w - 1, b.y, 1, b.h, 0x909090);
        const int cw = softW(13, code), room = b.w - (list ? 24 : 6); soft(13, b.x + 6, b.y + 2, softFit(13, s, room - cw - 16), 0xF0F0F0, false); soft(13, b.x + room - cw - 6, b.y + 2, code, 0xF0F0F0, false); if (!list) return;
        const Box d = { b.x + b.w - 21, b.y + 1, 20, 20 }; if (key98(d, cdi::S_DOWN, false, 0x080808, 5) || (hit(b) && IN_.press)) { over = list; sc = 1 << 28; IN_.press = false; home = b; }
    }
    void pull(Box c) {                                       // the list that falls out of a field. v: discs, genres (-1: all of them) or tracks, whichever it is
        const int what = over; std::vector<int> v; if (what == LIST_TRACK) v = JUKE.list; else if (what == LIST_GENRE) { v = JUKE.kinds(JUKE.disc); v.insert(v.begin(), -1); } else for (int i = 0; i < (int)JUKE.discs.size(); i++) v.push_back(i);
        const int now = what == LIST_TRACK ? JUKE.cur : what == LIST_GENRE ? JUKE.genre : JUKE.disc, row = 18, n = (int)v.size(), down = c.y + c.h - home.y - home.h - 4, up = home.y - c.y - 24, need = n * row + 4; const bool above = need > down && up > down; const int hh = std::min(need, (above ? up : down) / row * row + 4); const Box b = { home.x, above ? home.y - hh : home.y + home.h, home.w, hh };
        fillB(b.x, b.y, b.w, b.h, cdi::BLACK); lineB(b.x, b.y, b.w, b.h, 0xC0C0C0); const int most = std::max(0, need - hh); if (sc == 1 << 28) { sc = 0; for (int i = 0; i < n; i++) if (v[i] == now) { sc = (i - 3) * row; break; } } sc -= IN_.wheel * row * 2;
        const Box bar = { b.x + b.w - 17, b.y + 1, 16, b.h - 2 }; if (most) { const int th = std::max(20, bar.h * hh / need), run = bar.h - th; if (hot(bar) && IN_.press) g_drag = &sc; if (g_drag == &sc) sc = (int)((long long)(IN_.my - bar.y - th / 2) * most / std::max(1, run)); } sc = clampv(sc, 0, most); sc = sc / row * row;
        { ClipTo k({ b.x + 1, b.y + 2, b.w - (most ? 18 : 2), b.h - 4 }); for (int i = sc / row; i < n && i * row - sc < hh; i++) { const Box r = { b.x + 1, b.y + 2 + i * row - sc, b.w - 2, row }; const bool o = hot(r); if (o) fillB(r.x, r.y, r.w, r.h, cdi::BLUE); str left, right;
            if (what == LIST_TRACK) { const Track& t = JUKE.lib[v[i]]; left = JUKE.genre < 0 ? t.genre + ": " + t.title : t.title; right = clockText(t.len); } else if (what == LIST_GENRE) { left = v[i] < 0 ? JUKE.all(JUKE.disc) : JUKE.genres[v[i]].name; right = v[i] < 0 ? num((int)JUKE.of(JUKE.disc, -1).size()) : num(JUKE.genres[v[i]].n); } else { left = JUKE.discs[v[i]]; right = num((int)JUKE.kinds(v[i]).size()) + (JUKE.kinds(v[i]).size() == 1 ? " genre" : " genres"); }
            const int rw = softW(13, right); soft(13, r.x + 5, r.y, softFit(13, left, b.w - 40 - rw), o ? 0xFFFFFF : v[i] == now ? 0x70E0D0 : 0xD0D0D0, false); soft(13, b.x + b.w - 24 - rw, r.y, right, 0x909090, false);
            if (o && IN_.press) { const int k2 = v[i]; over = NOTHING; if (what == LIST_DISC) putIn(k2); else if (what == LIST_GENRE) putIn(JUKE.disc, k2); else if (JUKE.on()) JUKE.play(k2); else JUKE.choose(k2); return; } } }
        if (most) { fillB(bar.x, bar.y, bar.w, bar.h, 0x303030); const int th = std::max(20, bar.h * hh / need); cdi::metal({ bar.x, bar.y + (bar.h - th) * sc / most, bar.w, th }, g_drag == &sc); }
        if (IN_.press && !hot(b)) over = NOTHING;
    }
    // the tiles with the numbers. In PROGRAM they put a track on the list, otherwise they play it
    void pad(int x, int y) {
        using namespace cdi; const int per = 38, n = (int)JUKE.list.size(), pages = std::max(1, (n + per - 1) / per); const bool prog = JUKE.mode == Jukebox::PROGRAM; if (IN_.wheel) padPage = clampv(padPage - (IN_.wheel > 0 ? 1 : -1), 0, pages - 1); padPage %= pages; tiles({ x, y, 10 * T, 4 * T }, x, y);
        for (int i = 0; i < 40; i++) {
            const Box b = { x + i % 10 * T, y + i / 10 * T, T, T }; const int k = padPage * per + i; const bool o = hot({ b.x + 1, b.y + 1, T - 2, T - 2 }), go = o && IN_.press;
            if (i == 39) { panel(b.x, b.y, 1, 1, o ? 0x3C48D8 : BLUE); softMid(13, { b.x, b.y - 1, T, T }, "EXIT"); if (go) over = NOTHING; continue; }
            if (i == 38) { if (pages > 1) { for (int d = 0; d < 3; d++) fillB(b.x + 11 + d * 7, b.y + 19, 3, 3, 0x080808); if (go) padPage++; } else if (prog && !JUKE.prog.empty()) { panel(b.x, b.y, 1, 1, OCHRE); softMid(11, { b.x, b.y, T, T }, "CLEAR"); if (go) JUKE.prog.clear(); } continue; }
            if (k >= n) { fillB(b.x + 19, b.y + 19, 3, 3, 0x080808); continue; }
            const int t = JUKE.list[k]; const auto it = std::find(JUKE.prog.begin(), JUKE.prog.end(), t); const bool in = prog && it != JUKE.prog.end(); panel(b.x, b.y, 1, 1, in ? TEAL : t == JUKE.cur ? PURPLE : o ? 0x303030 : BLACK); softMid(k < 999 ? 17 : 13, { b.x, b.y - 1, T, T }, num(k + 1), 0xF0F0F0, in); if (in) soft(11, b.x + 3, b.y + 1, num(it - JUKE.prog.begin() + 1), 0xF0E060);
            if (o) hint = (JUKE.genre < 0 ? JUKE.lib[t].genre + ": " : "") + JUKE.lib[t].title;
            if (go && !prog) { over = NOTHING; JUKE.play(t); return; }
            if (go) { if (in) JUKE.prog.erase(it); else JUKE.prog.push_back(t); }
        }
    }
    str hint;                                                // the name of the track under the mouse
    void run(Box c, bool act) override {
        using namespace cdi; const bool all = hot(c); if (all) g_cursor = CU_CONE; if (!IN_.down) seekAt = 0; if (act) { if (keyHit(VK_SPACE)) JUKE.toggle(); if (keyHit(VK_RIGHT)) JUKE.step(1); if (keyHit(VK_LEFT)) JUKE.step(-1); if (keyHit(VK_ESCAPE)) over = NOTHING; IN_.ch.clear(); }
        const int was = over; live = over == NOTHING; const int gx = c.x + (tiny ? 20 : T), gy = c.y + (tiny ? 30 : 34); tiles({ c.x, c.y + 20, c.w, c.h - 20 }, gx, gy); menus(c);
        if (tiny) { waves(gx, gy, 2, 4); slider({ gx, gy + T + 2, 8 * T, T - 4 }); panel(gx, gy + 2 * T, 8, 1, OCHRE); static const int S[] = { S_BACK, S_FORE, S_PLAY, S_STOP, S_REC }; const int bw = (8 * T - 2) / 5; for (int i = 0; i < 5; i++) transport({ gx + 1 + i * bw, gy + 2 * T + 6, bw, T - 12 }, S[i]); return; }
        const int cur = JUKE.cur, at = JUKE.place(); const Track none, & t = cur >= 0 ? JUKE.lib[cur] : none; const bool prog = over == PAD && JUKE.mode == Jukebox::PROGRAM;
        // the display
        panel(gx, gy, 2, 1, PURPLE); panel(gx + 2 * T, gy, 2, 1, PURPLE); panel(gx + 4 * T, gy, 2, 1, PURPLE); { auto big = [&](int right, const str& s) { soft(24, right - softW(24, s), gy + 5, s); }; const double p = drag >= 0 ? drag : JUKE.pos(); const int s = (int)(JUKE.left ? std::max(0.0, JUKE.len() - p) + .999 : p); char q[8]; snprintf(q, 8, "%02d", at + 1); if (at < 99) { soft(11, gx + 5, gy + 22, "TRACK"); big(gx + 2 * T - 6, q); } else { soft(11, gx + 5, gy + 1, "TRACK"); soft(24, gx + 2 * T - 6 - softW(24, q), gy + 10, q); } big(gx + 3 * T + 8, (JUKE.left ? "-" : "") + num(s / 60)); soft(13, gx + 4 * T - 5 - softW(13, "MIN"), gy + 19, "MIN"); snprintf(q, 8, "%02d", s % 60); big(gx + 5 * T + 6, q); soft(13, gx + 6 * T - 5 - softW(13, "SEC"), gy + 19, "SEC"); }
        if (hit({ gx, gy, 2 * T, T }) && IN_.press) { over = PAD; padPage = std::max(0, at) / 38; }
        static const char* const MN[] = { "CONTINUE", "SHUFFLE", "PROGRAM", "REPEAT" }; panel(gx, gy + T, 6, 1, TEAL); str left = MN[JUKE.mode]; if (over == PAD) left = !hint.empty() ? hint : prog && JUKE.prog.empty() ? "CHOOSE YOUR TRACKS" : left; hint.clear(); soft(15, gx + 8, gy + T + 17, softFit(15, left, 6 * T - 76)); { const str r = JUKE.on() ? "PLAY" : JUKE.song && JUKE.pos() > .01 ? "PAUSE" : "STOP"; soft(15, gx + 6 * T - 10 - softW(15, r), gy + T + 17, r); }
        // the buttons of the disc player
        panel(gx + 6 * T, gy, 4, 2, OCHRE); { const int x = gx + 6 * T + 1, W = 4 * T - 2; transport({ x, gy + 9, W / 2, 28 }, S_PLAY); transport({ x + W / 2, gy + 9, W / 4, 28 }, S_PAUSE); transport({ x + W / 2 + W / 4, gy + 9, W - W / 2 - W / 4, 28 }, S_STOP); static const int S[] = { S_PREV, S_BACK, S_FORE, S_NEXT, S_EJECT }; for (int i = 0; i < 5; i++) { const int a = W * i / 5, b = W * (i + 1) / 5; transport({ x + a, gy + 45, b - a, 28 }, S[i]); } }
        waves(gx, gy + 2 * T, 2, 6); slider({ gx, gy + 3 * T + 2, 10 * T, T - 4 });
        panel(gx, gy + 4 * T, 10, 2, COAL); const int fy = gy + 4 * T + 5; field(gx, fy, "Folder:", JUKE.discs[JUKE.disc], "<D:>", LIST_DISC); field(gx, fy + 25, "Genre:", JUKE.genre < 0 && cur >= 0 ? t.genre : JUKE.called(), num((int)JUKE.list.size()) + (JUKE.list.size() == 1 ? " track" : " tracks"), LIST_GENRE); { char q[16]; snprintf(q, 16, "<%02d>", at + 1); field(gx, fy + 50, "Track:", t.title, q, LIST_TRACK); }
        const int bw = 2 * T; panel(gx, gy + 6 * T, 10, 1, TEAL); panel(gx, gy + 7 * T, 10, 1, COAL); for (int i = 0; i < 5; i++) { const Box a = { gx + i * bw + 2, gy + 6 * T + 9, bw - 4, 23 }; if (word(a, i < 4 ? MN[i] : "TIME", i < 4 ? JUKE.mode == i : JUKE.left)) { if (i < 4) setMode(i); else JUKE.left ^= 1; } if (word({ a.x, a.y + T, a.w, a.h }, ROOMKIND[i].name, g_box.room == i)) g_box.room = i; }
        { double sum = 0; for (int k : JUKE.list) sum += JUKE.lib[k].len; const int y = c.y + c.h - 22; fillB(c.x, y, c.w, 22, COAL); fillB(c.x, y, c.w, 1, 0); for (int i = 0; i < 2; i++) { const Box b = { c.x + 3 + i * (c.w / 2 - 1), y + 3, c.w / 2 - 5, 17 }; fillB(b.x, b.y, b.w, b.h, BLACK); fillB(b.x, b.y + b.h - 1, b.w, 1, 0x909090); fillB(b.x + b.w - 1, b.y, 1, b.h, 0x909090); soft(12, b.x + 6, b.y, i ? "Track: " + clockText(JUKE.len()) + " m:s" : sum < 6000 ? "Total Play: " + clockText(sum) + " m:s" : "Total Play: " + clockText(sum / 60) + " h:m", 0xD0D0D0, false); } }
        if (over != was) return;                             // the click that opened it is not for it
        if (over == PAD) pad(gx, gy + 3 * T); else if (over) pull(c);
        if (over == PAD && IN_.press && all && !hot({ gx, gy + 3 * T, 10 * T, 4 * T })) over = NOTHING;
    }
};

// ------------------------------------------------------------------ the folder
struct MusicWin : Win {
    enum { FOLDERS, GENRES, SONGS };                         // Music, Music\Rock and Music\Rock\Surf Rock
    int level = FOLDERS, in = 0, kind = -1, sel = -1, sc = 0; double last = -9999;   // in: the open folder. kind: the open genre
    MusicWin() { title = "Music"; icon = "music"; w = 640; h = 420; sizable = true; JUKE.open(); }
    void go(int lv, int i, int g = -1) { level = lv; in = i; kind = g; sel = -1; sc = 0; title = "Music"; if (level) title += "\\" + JUKE.discs[in]; if (level == SONGS) title += "\\" + JUKE.genres[kind].name; }
    void up() { const int was = level == SONGS ? kind : in; if (level == SONGS) go(GENRES, in); else go(FOLDERS, 0); const std::vector<int> v = inside(); for (int i = 0; i < (int)v.size(); i++) if (v[i] == was) sel = i; sc = level == GENRES ? std::max(0, sel / 4 - 1) * 72 : 0; }
    void start(int k) { PlayerWin* p = showW<PlayerWin>(); if (JUKE.disc != in || JUKE.genre != kind) JUKE.insert(in, kind); p->over = PlayerWin::NOTHING; JUKE.play(k); }
    std::vector<int> inside() const { std::vector<int> v; if (level == SONGS) return JUKE.of(in, kind); if (level == GENRES) return JUKE.kinds(in); for (int i = 1; i < (int)JUKE.discs.size(); i++) v.push_back(i); return v; }
    void run(Box c, bool act) override {
        const std::vector<int> v = inside(); const bool songs = level == SONGS;
        const int n = (int)v.size(); sel = std::min(sel, n - 1); const bool on = sel >= 0; const Track* t = on && songs ? &JUKE.lib[v[sel]] : nullptr;
        const Box a = { c.x + 2, c.y + 2, c.w - 4, c.h - 40 }; bevel(a.x, a.y, a.w, a.h, true, U_PAPER);
        str what = !level ? "Every kind of music, played by the same 128 instruments." : "Select an item to view its description."; if (t) what = t->title + "\n" + t->genre + "\n\n" + clockText(t->len) + ", " + num(t->kb) + " KB"; else if (on && level) what = JUKE.genres[v[sel]].name + "\n\n" + num(JUKE.genres[v[sel]].n) + " songs"; else if (on) { const int k = (int)JUKE.kinds(v[sel]).size(); what = JUKE.discs[v[sel]] + "\n\n" + num(k) + (k == 1 ? " genre\n" : " genres\n") + num((int)JUKE.of(v[sel], -1).size()) + " songs"; }
        sidePane({ a.x + 2, a.y + 2, 150, a.h - 4 }, "music", !level ? str("Music") : songs ? JUKE.genres[kind].name : JUKE.discs[in], what);
        const Box b = { a.x + 152, a.y + 2, a.w - 170, a.h - 4 }; const int cw = songs ? 108 : 104, ch = songs ? 82 : 72, cols = std::max(1, b.w / cw); if (hot(a)) sc -= IN_.wheel * 60; scrollbar({ a.x + a.w - 18, a.y + 2, 16, a.h - 4 }, (n + cols - 1) / cols * ch + 12, sc, this); int open = -1;
        { ClipTo k(b); for (int i = 0; i < n; i++) {
            const int x = b.x + 4 + i % cols * cw, y = b.y + 10 + i / cols * ch - sc; if (y > b.y + b.h || y < b.y - ch) continue;
            drawIco(songs ? "midi" : "folder", x + cw / 2 - 18, y, 1, sel == i); const str s = !level ? JUKE.discs[v[i]] : !songs ? JUKE.genres[v[i]].name : JUKE.lib[v[i]].demo ? JUKE.lib[v[i]].title + ".mid" : JUKE.lib[v[i]].file; auto l = wrapText(UI(), s, cw - 6); if (l.size() > 3) { l[2] = fitText(UI(), l[2] + " " + l[3], cw - 6); l.resize(3); }
            for (int q = 0; q < (int)l.size(); q++) { const int tw = textW(UI(), l[q]); if (sel == i) fillB(x + (cw - tw) / 2 - 2, y + 35 + q * 13, tw + 3, 13, U_SEL); ut(x + (cw - tw) / 2, y + 36 + q * 13, l[q], sel == i ? 0xFFFFFF : U_INK); }
            if (hot({ x, y, cw - 2, ch - 4 })) { if (IN_.press) { if (sel == i && g_now - last < 500) open = i; sel = i; last = g_now; } if (IN_.rpress && songs) { sel = i; const int k2 = v[i]; openMenu(IN_.mx, IN_.my, { { "Play", [this, k2] { start(k2); } }, { "Save as a real .mid file", [k2] { JUKE.save(k2); } } }); } }
        } }
        const int y = c.y + c.h - 32; if (button(c.x + 6, y, 100, 24, songs ? "Play" : "Open", on) || (on && act && keyHit(VK_RETURN))) open = sel; if (button(c.x + 112, y, 100, 24, "Up", level > 0) || (level && act && keyHit(VK_BACK))) { up(); return; } if (button(c.x + 218, y, 170, 24, "Save as a real .mid file", t != nullptr)) JUKE.save(v[sel]); ut(c.x + 398, y + 6, num(n) + (songs ? " songs" : level ? " genres" : " folders")); if (act) IN_.ch.clear();
        if (open >= 0) { sClick(); if (!level) go(GENRES, v[open]); else if (!songs) go(SONGS, in, v[open]); else start(v[open]); }
    }
};
void PlayerWin::openMusicFolder() { showW<MusicWin>(); }
#ifdef _MSC_VER
#pragma optimize("", on)
#endif
