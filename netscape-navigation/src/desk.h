// desk.h - DoorWays 97: windows, the Navigator, chat, mail, games, and things that go wrong
#pragma once
#include "helper.h"
#include <shellapi.h>
#include <array>
#include <deque>

static double g_now = 0; static float g_dt = 0; static bool g_online = false, g_exit = false, g_test = false, g_timing = false; static Rng DR(1);
struct Win { str title; const char* icon = "windowicon"; int x = -1, y = 0, w = 300, h = 200; bool mini = false, dead = false, sizable = false, maxed = false, closeOnly = false; Box old = {}; u32 barA = 0x000080, barB = 0x1084D0; /* the title bar while it is in front */ virtual ~Win() {} virtual void run(Box c, bool act) = 0; virtual float spin() const { return 0; } /* how far the whole window is turned, see spunWin() */ };
static int g_ptrY = -1;                                     // how low the pointer is, for a window it is not over. -1: nobody knows
static int g_spunX = 0, g_spunY = 0;                      // a turned window is painted at 0, 0: this is where it really is
static std::vector<std::unique_ptr<Win>> WINS, NEWW; static Win* g_front = nullptr; static Win* g_wd = nullptr; static int g_wdMode = 0, g_wdx = 0, g_wdy = 0;
static const int BAR = 30;   // the height of the task bar
// back onto the screen, and not larger than it. A window that can not be resized keeps its size; modeTick() finds a screen for it
static void fitWin(Win* w) { if (w->maxed) { w->x = w->y = 0; w->w = SW; w->h = SH - BAR; return; } if (w->sizable) { w->w = std::min(w->w, SW - 8); w->h = std::min(w->h, SH - BAR - 4); } w->x = clampv(w->x, 0, std::max(0, SW - w->w)); w->y = clampv(w->y, 0, std::max(0, SH - BAR - w->h)); }
// on the small screens windows go to the left of Binny's corner, or he would sit on their buttons
static void besideHelper(Win* w) { if (SW < 1024 && !w->maxed) w->x = std::min(w->x, std::max(4, SW - 136 - w->w)); }
template <class T> static T* openW(T* w) { if (w->sizable) { w->w = std::min(w->w, SW - 8); w->h = std::min(w->h, SH - BAR - 4); } if (w->x < 0) { static int k = 0; k = (k + 1) % 8; w->x = clampv((SW - w->w) / 2 - 60 + k * 22, 4, std::max(4, SW - w->w - 4)); w->y = clampv((SH - 30 - w->h) / 2 - 50 + k * 18, 2, std::max(2, SH - 32 - w->h)); besideHelper(w); } fitWin(w); NEWW.emplace_back(w); g_front = w; return w; }
template <class T> static T* findW() { for (auto* L : { &WINS, &NEWW }) for (auto& w : *L) if (!w->dead) if (T* t = dynamic_cast<T*>(w.get())) return t; return nullptr; }
template <class T> static int countW() { int n = 0; for (auto* L : { &WINS, &NEWW }) for (auto& w : *L) if (!w->dead && dynamic_cast<T*>(w.get())) n++; return n; }
template <class T> static T* showW() { T* t = findW<T>(); if (!t) return openW(new T); t->mini = false; g_front = t; return t; }

struct MenuItem { str s; std::function<void()> f; const char* icon = nullptr; };   // "-" is a line between two groups
static struct { bool open = false, fresh = false, big = false; int x = 0, y = 0, w = 0, h = 0; std::vector<MenuItem> it; } MENU;   // big: the menu of the DOORS button, with pictures and the name of the system up its side
static int g_bigRow = 34;                                   // how high one row of the DOORS menu is: as high as all of them fit
static bool smallMenu() { return g_bigRow < 32; }           // no room for the large pictures
static int menuRow(const MenuItem& m) { return m.s == "-" ? 8 : !MENU.big ? 18 : g_bigRow; }
static void sizeBigMenu(const std::vector<MenuItem>& v) {
    int rows = 0, lines = 0; for (auto& i : v) (i.s == "-" ? lines : rows)++;
    g_bigRow = clampv((SH - BAR - 6 - lines * 8) / std::max(1, rows), 14, 34);
    if (smallMenu()) g_bigRow = std::min(g_bigRow, 24);
}
static void openMenu(int x, int y, std::vector<MenuItem> v, bool up = false) { MENU.big = up; if (up) sizeBigMenu(v); int w = 90, h = 6; for (auto& i : v) { w = std::max(w, textW(UI(), i.s) + (up ? 92 : 40)); h += menuRow(i); } MENU.x = clampv(x, 0, SW - w); MENU.y = clampv(up ? y - h : y, 0, SH - h); MENU.w = w; MENU.h = h; MENU.it = std::move(v); MENU.open = MENU.fresh = true; }
static void drawMenu() {
    const int side = MENU.big ? 24 : 0; bevel(MENU.x, MENU.y, MENU.w, MENU.h, false); int y = MENU.y + 3; for (auto& m : MENU.it) { const int h = menuRow(m); const Box b = { MENU.x + 3 + side, y, MENU.w - 6 - side, h }; y += h; if (m.s == "-") { groove(b.x + 1, b.y + 3, b.w - 2); continue; } const bool o = hot(b) && m.f; if (o) fillB(b.x, b.y, b.w, b.h, U_SEL);
        if (MENU.big) { const bool tiny = smallMenu(); if (m.icon && tiny) put98(tiny98(m.icon), 16, b.x + 6, b.y + (h - 16) / 2); else if (m.icon) drawIco(m.icon, b.x + 4, b.y + (h - 32) / 2, 1); ut(b.x + (tiny ? 30 : 44), b.y + (h - 12) / 2, m.s, o ? 0xFFFFFF : U_INK); } else if (m.f) ut(b.x + 17, b.y + 3, m.s, o ? 0xFFFFFF : U_INK); else { ut(b.x + 18, b.y + 4, m.s, U_HI); ut(b.x + 17, b.y + 3, m.s, U_LO); } }
    if (!side) return; static std::vector<u32> t; static int tw = 0, t1 = 0; Face& F = face(TF_UI, 24, true); if (t.empty()) { t1 = textW(F, "DoorWays"); tw = t1 + textW(face(TF_UI, 24), "97") + 2; t.assign((size_t)tw * 24, 0); Surf s = { t.data(), tw, 24, { 0, 0, tw, 24 } }, *o = SF; SF = &s; text(F, 0, 0, "DoorWays", 0xFFFFFF); text(face(TF_UI, 24), t1 + 2, 0, "97", 0xC0C0C0); SF = o; }
    const Box s = { MENU.x + 3, MENU.y + 3, 21, MENU.h - 6 }; static const int BY[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 }; for (int j = 0; j < s.h; j++) for (int i = 0; i < s.w; i++) { const int up = s.h - 1 - j; const float k = 1.15f - up / 210.f; dot1(s.x + i, s.y + j, k * 16 > BY[(j & 3) * 4 + (i & 3)] + .5f ? 0x0000FF : 0x000080); const int u = up - 7, v = i + 1; if (u >= 0 && u < tw && v < 24 && t[(size_t)v * tw + u]) dot1(s.x + i, s.y + j, t[(size_t)v * tw + u]); }
}
// a word in a menu bar; the menu drops down below it
static bool barWord(int x, int y, const char* s, int& next) { const Box b = { x, y, textW(UI(), s) + 14, 18 }; next = x + b.w; const bool h = hot(b); if (h) { fillB(b.x, b.y, b.w, 1, U_HI); fillB(b.x, b.y, 1, b.h, U_HI); fillB(b.x, b.y + b.h - 1, b.w, 1, U_LO); fillB(b.x + b.w - 1, b.y, 1, b.h, U_LO); } ut(x + 7, y + 3, s); fillB(x + 7, y + 14, UI().g[(int)s[0]].adv - 1, 1, U_INK); return h && IN_.press; }
// the left side of a folder: sky, a picture and what this is
static void sidePane(Box b, const char* icon, const str& title, const str& what) {
    ClipTo k(b); for (int j = 0; j < b.h; j++) for (int i = 0; i < b.w; i++) { const float n = .5f + .25f * sinf(i * .045f + j * .03f + 1) + .25f * sinf(i * .021f - j * .052f + 2.4f), e = hypotf(i / 150.f, j / 115.f), d = sat(e * 1.05f + (n - .5f) * .7f * sat(1.7f - e)); dot1(b.x + i, b.y + j, mixu(0x8FC0F0, 0xFFFFFF, floorf(d * 12 + ((i + j) & 1) * .5f) / 12)); }
    drawIco(icon, b.x + 14, b.y + 14, 1); Face& F = face(TF_VERDANA, 17, true); int y = b.y + 54; for (auto& l : wrapText(F, title, b.w - 20)) { text(F, b.x + 14, y, l, 0); y += 19; } y += 5; for (int i = 0; i < b.w; i++) dot1(b.x + i, y, mixu(0x808080, 0xFFFFFF, i / (float)b.w)); y += 12; for (auto& l : wrapText(face(TF_VERDANA, 11), what, b.w - 26)) { text(face(TF_VERDANA, 11), b.x + 14, y, l, 0); y += 14; }
}
static struct { str s; double until = 0; } TOAST;
static void toast(const str& s) { TOAST.s = s; TOAST.until = g_now + 5000; }

static void browse(const str& u); static void startGame(const Game1& g); static void openDownload(const str& slug);
// text with addresses in it that can be clicked; returns the height
static bool isUrl(const str& t) { return t.size() > 8 && (t.compare(0, 4, "www.") == 0 || t.compare(0, 5, "home.") == 0 || t.compare(0, 8, "members.") == 0); }
static int linkText(int x, int y, int w, const str& s, u32 col, bool draw, str* go) {
    int X = x, Y = y; for (auto& t0 : split(s, ' ')) { str t = t0; Face& F = UI(); int tw = textW(F, t); if (X > x && X + tw > x + w) { X = x; Y += 15; } while (tw > w && t.size() > 4) { str a = t; while (textW(F, a) > w) a.pop_back(); if (draw) ut(X, Y, a, isUrl(t0) ? 0x0000D0 : col); if (isUrl(t0) && draw && hot({ X, Y, textW(F, a), 14 }) && IN_.press && go) *go = t0; t = t.substr(a.size()); tw = textW(F, t); X = x; Y += 15; }
        if (draw) { bool u = isUrl(t0); ut(X, Y, t, u ? 0x0000D0 : col); if (u) { fillB(X, Y + 11, tw, 1, 0x0000D0); if (hot({ X, Y, tw, 14 })) { g_cursor = 1; if (IN_.press && go) *go = t0; } } } X += tw + F.g[' '].adv; } return Y + 15 - y;
}

// ------------------------------------------------------------------ message boxes
#ifdef _MSC_VER
#pragma optimize("s", on)   // small instead of fast, up to the games: these windows only have buttons and text
#endif
struct MsgWin : Win {
    str body; std::vector<MenuItem> btn; std::vector<str> ln;
    MsgWin(const str& t, const str& b, const char* m, std::vector<MenuItem> v) : body(b), btn(std::move(v)) { title = t; icon = m; closeOnly = true; if (btn.empty()) btn.push_back({ "OK", nullptr }); ln = wrapText(UI(), b, 290); w = 400; h = 88 + std::max(48, (int)ln.size() * 16) + 26; }
    void run(Box c, bool act) override { drawIco(icon, c.x + 22, c.y + 16, 1); int y = c.y + 18; for (auto& l : ln) { ut(c.x + 74, y, l); y += 16; } int n = (int)btn.size(), x = c.x + (c.w - n * 104 + 8) / 2; for (int i = 0; i < n; i++) if (button(x + i * 104, c.y + c.h - 36, 96, 24, btn[i].s) || (act && i == 0 && keyHit(VK_RETURN))) { dead = true; auto f = btn[i].f; if (f) f(); return; } }
};
static void msg(const str& t, const str& b, const char* m = "exclaim", std::vector<MenuItem> v = {}) { openW(new MsgWin(t, b, m, std::move(v))); if (!strcmp(m, "stopsign") || !strcmp(m, "bomb") || !strcmp(m, "warning")) sErr(); else sDing(); }
static void letter(int i) {
    if (GS.piece[i]) { msg("STARLA.TXT", "You already have this letter. It is still " + str(1, SEVEN[i]) + ".", "scroll"); return; } GS.piece[i] = true; int n = pieces(); saveState(); helperEvent("letter", str(1, SEVEN[i])); msg("STARLA.TXT", "You found a letter: " + str(1, SEVEN[i]) + "\n\nIt has been written into STARLA.TXT on your desktop. " + (n < 7 ? "That makes " + num(n) + " of 7." : "That is all seven. Go to www.the-end.net."), "scroll"); sKey();
}
static void deliver(const str& from, const str& subj, const str& body) { GS.mail.insert(GS.mail.begin(), { from, subj, body }); sMail(); toast("New mail from " + from); helperEvent("mail", from); }

// ------------------------------------------------------------------ keeping pictures
#include "images.h"
static void keepPic(const PicP& p) { if (!p) return; if (GS.gifs.size() >= 200) { msg("Page Maker", "Your disk is full of pictures. Throw one away in the Page Maker first.", "floppy"); return; } GS.gifs.push_back(p->r); GS.onPage.push_back(GS.gifs.size() <= 60); saveState(); if (GS.downs.size() < 300) downPic(p); toast("Kept! It is on your home page now."); helperEvent("keep", ""); sChat(); }
static void savePic(const PicP& p, bool down) { auto g = POOL.ready(p); if (!g) return; std::wstring d = g_dir + L"\\gifs"; CreateDirectoryW(d.c_str(), 0); str n = lower(swapAll(KD_NAMES[p->r[R_KIND]], " ", "_")); for (char& c : n) if (!isalnum((u8)c) && c != '_') c = '_'; for (int i = 1; i < 10000; i++) { const str name = n + "_" + num(i) + extOf(p->r); std::wstring f = d + L"\\" + widen(name); if (GetFileAttributesW(f.c_str()) != INVALID_FILE_ATTRIBUTES) continue; if (writeFile(f, g->file)) { if (down) downPic(p); toast("Saved as gifs\\" + name); } else msg("Save", "The disk said no.", "floppy"); return; } }
static void picMenu(const PicP& p) { const MenuItem get = { "Download", [p] { if (downPic(p)) sDing(); } }; if (p && p->photo) { openMenu(IN_.mx, IN_.my, { get, { "Save as a real file", [p] { savePic(p, true); } } }); return; } openMenu(IN_.mx, IN_.my, { get, { "Keep for my home page", [p] { keepPic(p); } }, { "Save as a real file", [p] { savePic(p, true); } }, { "Use as wallpaper", [p] { GS.paper = p->r; GS.hasPaper = true; saveState(); } } }); }

// ------------------------------------------------------------------ the Navigator
struct AdWin : Win { PicP p; str url; AdWin() { title = pick("CONGRATULATIONS|Message from a friend|You have won|Important|Please read|A special offer", DR); icon = "newburst"; p = adPic(DR, url, true); if (DR.ch(.5f)) title = siteOf(url).title; w = std::max(170, p->w + 24); h = p->h + 44; x = 20 + DR.i(std::max(1, SW - w - 40)); y = 20 + DR.i(std::max(1, SH - h - 80)); }
    void run(Box c, bool) override { fillB(c.x, c.y, c.w, c.h, 0xFFFFFF); int X = c.x + (c.w - p->w) / 2, Y = c.y + (c.h - p->h) / 2; drawPic(p, X, Y, g_now); if (hot({ X, Y, p->w, p->h })) { g_cursor = 1; if (IN_.press) { dead = true; browse(url); } if (IN_.rpress) picMenu(p); } } };
struct SrcWin : Win { std::vector<str> ln; int sc = 0; SrcWin(const Doc& d) { title = "Source of: " + d.url; icon = "magnifier"; w = 640; h = 480; sizable = true; for (auto& l : split(htmlOf(d), '\n')) { if (l.empty()) continue; size_t sp = l.find_first_not_of(' '); str pad(sp == str::npos ? 0 : sp, ' '); for (auto& q : wrapText(face(TF_COURIER, 14), l.substr(pad.size()), 570 - (int)pad.size() * 8)) ln.push_back(pad + q); } }
    void run(Box c, bool act) override { fillB(c.x, c.y, c.w, c.h, 0xFFFFFF); if (hot(c)) sc -= IN_.wheel * 60; if (act) { if (keyHit(VK_NEXT)) sc += c.h; if (keyHit(VK_PRIOR)) sc -= c.h; } int H = (int)ln.size() * 16 + 8; scrollbar({ c.x + c.w - 16, c.y, 16, c.h }, H, sc, this); ClipTo k({ c.x, c.y, c.w - 16, c.h }); for (int i = std::max(0, sc / 16 - 1); i < (int)ln.size() && i * 16 - sc < c.h; i++) text(face(TF_COURIER, 14), c.x + 6, c.y + 4 + i * 16 - sc, ln[i], has(ln[i], "<!--") || has(ln[i], "-->") ? 0x207020 : ln[i].find('<') != str::npos ? 0x000080 : 0x101010); } };
struct Later { double t; str url, line; }; static std::vector<Later> LATER;
static const float SPEEDS[3] = { 45e3f, 160e3f, 4e6f }; static const char* const SPEED_NAMES[3] = { "28.8k modem", "56k modem", "T1 line (at the office)" };
struct Nav : Win {
    View v; std::vector<str> hist; int hi = -1; str addr; bool edit = false; double popAt = 0, t0 = 0; int pops = 0; PicP globe;
    Nav() { title = "Navigator"; icon = "globe"; w = 900; h = 690; x = 100; y = 8; sizable = true; globe = iconPic("globe", 24, 12); }
    void source() { if (v.d) openW(new SrcWin(*v.d)); }
    void halt() { v.stop(); pops = 0; }
    void keep() { bool in = false; for (auto& m : GS.marks) in |= m.second == url(); if (!in && v.d) { GS.marks.push_back({ v.d->title, url() }); saveState(); toast("Page kept. Find it under Kept pages."); } }
    void words(Box c) {   // the menu bar
        grip(c.x + 2, c.y + 3, 18); int bx = c.x + 9; const int y = c.y + 3; const bool any = hi >= 0; auto fn = [&](bool on, std::function<void()> f) { return on ? f : std::function<void()>(); };
        int at = bx; if (barWord(bx, y, "File", bx)) openMenu(at, y + 18, { { "Open a random page", [this] { go("act:random"); } }, { "-" }, { "Close", [this] { dead = true; } } });
        at = bx; if (barWord(bx, y, "View", bx)) openMenu(at, y + 18, { { "Reload", fn(any, [this] { load(url()); }) }, { "Stop", fn(v.loading, [this] { halt(); }) }, { "-" }, { "Source", fn(any, [this] { source(); }) } });
        at = bx; if (barWord(bx, y, "Go", bx)) { std::vector<MenuItem> m = { { "Back", fn(hi > 0, [this] { step(-1); }) }, { "Forward", fn(hi + 1 < (int)hist.size(), [this] { step(1); }) }, { "Home", [this] { go("www.yeehaw.com"); } }, { "-" } }; int n = 0; for (int i = hi; i >= 0 && n < 8; i--, n++) { const int d = i - hi; m.push_back({ fitText(UI(), hist[i], 260), [this, d] { step(d); } }); } if (!n) m.pop_back(); openMenu(at, y + 18, m); }
        at = bx; if (barWord(bx, y, "Kept pages", bx)) { std::vector<MenuItem> m = { { "Keep this page", fn(any, [this] { keep(); }) }, { "Forget the newest one", fn(!GS.marks.empty(), [] { if (!GS.marks.empty()) GS.marks.pop_back(); }) }, { "-" } }; for (size_t i = GS.marks.size(); i-- > 0 && (int)m.size() < std::min(29, (SH - 130) / 18);) { str u = GS.marks[i].second; m.push_back({ fitText(UI(), GS.marks[i].first, 260), [u] { browse(u); } }); } if (GS.marks.empty()) m.push_back({ "(nothing kept yet)", nullptr }); openMenu(at, y + 18, m); }
        at = bx; if (barWord(bx, y, "Help", bx)) openMenu(at, y + 18, { { "Ask the oracle", [this] { go("www.ask-the-oracle.com"); } }, { "Read the forums", [this] { go("www.forumz.net"); } }, { "-" }, { "About Navigator", [] { msg("About Navigator", "Navigator 4.0 for DoorWays 97\n\nThis program knows where everything is. It will not say how.", "globe"); } } });
        Box gb = { c.x + c.w - 42, c.y, 42, 24 }; fillB(gb.x, gb.y, gb.w, gb.h, 0); fillB(gb.x - 2, gb.y, 1, gb.h, U_LO); fillB(gb.x - 1, gb.y, 1, gb.h, U_HI); if (auto g = POOL.ready(globe)) blit(*g, v.loading ? frameOf(*g, g_now) : 0, gb.x + 9, gb.y);
    }
    const str& url() const { static const str e; return hi < 0 ? e : hist[hi]; }
    void load(const str& u) { DocP d = makeDoc(u); v.set(d); addr = u; edit = false; t0 = g_now; title = d->title + " - Navigator"; g_visited[u]++; GS.pages++; pops = std::min(d->popups, 6); popAt = g_now + 900; helperEvent(d->error ? "404" : "page", u); }
    void turnTo(const str& u) { if (hi < 0 || u == url()) { refresh(); return; } hist[hi] = u; load(u); }   // another page of the same list, without a step in the history
    void refresh() { auto g = v.got; int sc = v.sc; v.set(makeDoc(url())); v.got = g; v.sc = sc; }
    void go(str u, bool raw = false);
    void act_(const str& a);
    void step(int d) { int k = clampv(hi + d, 0, (int)hist.size() - 1); if (k != hi && hi >= 0) { hi = k; load(hist[hi]); } }
    void run(Box c, bool act) override {
        static const char* const L[] = { "Back", "Forward", "Home", "Reload", "Stop", "Random", "Source", "Keep page" }; static const char* const TB[] = { "tb_back", "tb_forward", "tb_home", "tb_reload", "tb_stop", "tb_random", "tb_source", "tb_keep" }; words(c); groove(c.x, c.y + 24, c.w); grip(c.x + 2, c.y + 28, 38); groove(c.x, c.y + 68, c.w); grip(c.x + 2, c.y + 72, 20); const int by = c.y + 27; int bx = c.x + 8;
        for (int i = 0; i < 8; i++) { if (i == 2 || i == 5) { grooveV(bx + 2, by + 1, 38); bx += 6; } int bw = i == 7 ? 64 : 56; bool on = i == 0 ? hi > 0 : i == 1 ? hi + 1 < (int)hist.size() : i == 4 ? v.loading : i == 2 || i == 5 || hi >= 0; Box b = { bx, by, bw, 40 }; bool ov = on && hot(b); if (ov) { fillB(b.x, b.y, b.w, 1, IN_.down ? U_LO : U_HI); fillB(b.x, b.y, 1, b.h, IN_.down ? U_LO : U_HI); fillB(b.x, b.y + b.h - 1, b.w, 1, IN_.down ? U_HI : U_LO); fillB(b.x + b.w - 1, b.y, 1, b.h, IN_.down ? U_HI : U_LO); } const int o = ov && IN_.down; tool98(TB[i], bx + (bw - 20) / 2 + o, by + 4 + o, on, ov); int tw = textW(UI(), L[i]), tx = bx + (bw - tw) / 2 + o; if (!on) ut(tx + 1, by + 27, L[i], U_HI); ut(tx, by + 26 + o, L[i], on ? U_INK : U_LO);
            if (ov && IN_.press) { sClick(); switch (i) { case 0: step(-1); break; case 1: step(1); break; case 2: go("www.yeehaw.com"); break; case 3: load(url()); break; case 4: halt(); break; case 5: go("act:random"); break; case 6: source(); break; case 7: keep(); break; } } bx += bw + 2; }
        int y = c.y + 71; ut(c.x + 10, y + 5, "Address"); Box ab = { c.x + 58, y, c.w - 58 - 50, 22 }; if (hot(ab)) { g_cursor = 2; if (IN_.press) { if (!edit) addr = ""; edit = true; v.focus = -1; } } else if (IN_.press && hot(c)) { if (edit) addr = url(); edit = false; } if (act && edit) { typeIn(addr, 160); if (keyHit(VK_RETURN)) { str a = addr; go(a, true); } else if (keyHit(VK_ESCAPE)) { edit = false; addr = url(); } } bevel(ab.x, ab.y, ab.w, ab.h, true, U_PAPER); put98(tiny98("page"), 16, ab.x + 4, ab.y + 3); { ClipTo k({ ab.x + 22, ab.y + 2, ab.w - 24, ab.h - 4 }); const str s = (edit ? "" : "http://") + addr + (edit ? "" : "/"); const int tw = textW(UI(), s), tx = ab.x + 24 - std::max(0, tw + 6 - (ab.w - 26)); ut(tx, ab.y + 5, s); if (act && edit && fmod(g_now, 1000) < 500) fillB(tx + tw, ab.y + 4, 1, 14, U_INK); } if (button(ab.x + ab.w + 4, y, 42, 22, "Go") && !addr.empty()) go(addr, true);
        Box vb = { c.x + 2, c.y + 98, c.w - 4, c.h - 98 - 24 }; bevel(vb.x - 2, vb.y - 2, vb.w + 4, vb.h + 4, true); if (g_online || g_test) v.download(SPEEDS[GS.speed] * g_dt); str cl = v.run(vb, act && !edit, g_now, g_test); if (v.d && v.d->mouse && g_cursor <= 1 && hot({ vb.x, vb.y, vb.w - 16, vb.h })) g_cursor = CU_SITE + (v.d->mouse - 1) * 2 + g_cursor; if (v.ctx) picMenu(v.ctx); else if (IN_.rpress && hot(vb)) openMenu(IN_.mx, IN_.my, { { "Back", [this] { step(-1); } }, { "Reload", [this] { if (hi >= 0) load(url()); } }, { "View source", [this] { if (v.d) openW(new SrcWin(*v.d)); } } });
        if (act && !edit && v.focus < 0 && keyHit(VK_BACK)) step(-1); if (act && keyHit(VK_F5) && hi >= 0) load(url()); int sy = c.y + c.h - 20; sink(c.x, sy, c.w - 160, 20); str st = !v.hover.empty() ? (v.hover.compare(0, 4, "act:") ? "http://" + v.hover + "/" : "javascript:oh_no()") : v.loading ? "Loading pictures... " + num((int)(v.have / 1024)) + " KB of " + num((int)(v.need / 1024)) + " KB" : hi < 0 ? "Type an address, or press Random." : "Document: Done"; ut(c.x + 6, sy + 5, fitText(UI(), st, c.w - 176)); sink(c.x + c.w - 158, sy, 158, 20); if (v.loading && v.need > 0) for (int i = 0; i < 18 * v.have / v.need; i++) fillB(c.x + c.w - 153 + i * 8, sy + 5, 6, 10, U_SEL);
        if (pops > 0 && g_now > popAt && countW<AdWin>() < 8) { pops--; popAt = g_now + 700; openW(new AdWin); g_front = this; } if (!cl.empty()) { sClick(); go(cl); }
    }
};
struct DialWin : Win {
    str want; float t = 0; bool rush = false, first = true; DialWin(const str& u) : want(u) { title = "Connect to the internet"; icon = "modem"; w = 400; h = 240; } ~DialWin() { if (!g_online) hush(); }
    void run(Box c, bool act) override {
        if (first) { first = false; sDial(); } t += g_dt * (rush ? 4 : 1); static const struct { float t; const char* s; } L[] = { { 0, "Picking up the phone..." }, { .75f, "Dialing 555-0199..." }, { 1.8f, "It is ringing..." }, { 2.6f, "Somebody answered. It is a machine." }, { 3.6f, "They are screaming at each other." }, { 4.6f, "They have agreed on 7 out of 8 bits." }, { 5.3f, "Checking your name and password..." } }; drawIco("computer", c.x + 20, c.y + 14); drawIco("globe", c.x + c.w - 80, c.y + 14); for (int i = 0; i < 16; i++) { bool on = fmod(g_now / 60 + 16 - i, 8) < 3; fillB(c.x + 92 + i * 13, c.y + 42 + (int)(6 * sin(i + g_now / 120)), 6, 6, on ? 0x208030 : U_LO); }
        int y = c.y + 88; for (auto& l : L) if (t >= l.t) { ut(c.x + 20, y, l.s); y += 13; } if (button(c.x + 60, c.y + c.h - 30, 120, 24, "Hurry up", !rush)) { rush = true; hush(); sfx(3000, 1100, .8f, .12f, WV_NOISE); } if (button(c.x + 210, c.y + c.h - 30, 120, 24, "Hang up") || (act && keyHit(VK_ESCAPE))) { hush(); dead = true; return; } if (t > 5.9f) { g_online = true; dead = true; sDing(); helperEvent("online", ""); browse(want.empty() ? "www.yeehaw.com" : want); }
    }
};
static void Nav_dial(const str& u) { if (auto* d = findW<DialWin>()) { d->want = u; g_front = d; } else openW(new DialWin(u)); }
void Nav::go(str u, bool raw) {
    if (!raw && u.compare(0, 4, "act:") == 0) { act_(u.substr(4)); return; } u = cleanUrl(u); if (u.empty()) return; if (raw && (!has(u, ".") || has(u, " "))) u = "www.yeehaw.com/search?q=" + swapAll(u, " ", "+"); if (u.size() > 4 && u.compare(u.size() - 4, 4, ".exe") == 0 && has(u, "/")) { openDownload(lastOf(u)); return; }
    if (!g_online) { Nav_dial(u); return; } hist.resize(hi + 1); hist.push_back(u); hi++; if (hist.size() > 300) { hist.erase(hist.begin()); hi--; } load(u);
}
static void playGame(const str& icon);                       // the button on the site of a game, see below
void Nav::act_(const str& a) {
    auto F = [&]() -> str { return v.d && !v.d->fields.empty() ? trim(v.d->fields[clampv(v.focus, 0, (int)v.d->fields.size() - 1)]) : ""; }; auto plus = [](str s) { s = swapAll(swapAll(s, "&", " "), "=", " "); return swapAll(trim(s), " ", "+"); };
    if (a == "random") { str u = randUrl(DR); for (int i = 0; i < 12 && g_visited.count(u); i++) u = randUrl(DR); go(u); }   // somewhere new, as long as there is something new
    else if (a.compare(0, 5, "ring:") == 0) go(lowUrl(clampv(atoi(a.c_str() + 5), 0, NTOPIC - 1), DR.i(RINGN))); else if (a.compare(0, 6, "piece:") == 0) letter(clampv(atoi(a.c_str() + 6), 0, 6));
    else if (a == "search") { if (!F().empty()) go("www.yeehaw.com/search?q=" + plus(F())); } else if (a == "ask") { if (!F().empty()) go("www.ask-the-oracle.com/?q=" + plus(F())); }
    else if (a.compare(0, 6, "smile:") == 0) { if (v.d && !v.d->fields.empty()) { str& t = v.d->fields[0]; t += str(t.empty() || t.back() == ' ' ? "" : " ") + MOODS[clampv(atoi(a.c_str() + 6), 0, NMOOD - 1)].code + " "; v.focus = 0; } }
    else if (a == "mail") msg("Mail", pick("Your letter was sent. It came back. It says hi.|This mailbox is full. It has been full since 1996.|The webmaster read your letter and moved to another town.|Mail sent! Please allow 6 to 8 weeks for the electricity.", DR), "envelope");
    else if (a == "order") msg("Order received", pick("Thank you! Your order will arrive in 6 to 8 weeks, or it will not.|Your card was declined. You did not enter a card. It was declined anyway.|Thank you! Please stand near your door until Thursday.|We are out of these. We will send you something that weighs the same.", DR), "gift");
    else if (a.compare(0, 5, "play:") == 0) playGame(a.substr(5));
    else if (a == "bid") msg("eBarn", pick("You are the highest bidder! For 4 seconds. You were.|Congratulations, you own it now. There is no way to give it back.|Gary has outbid you. Gary always does.|The seller wants to know what you plan to do with it.", DR), "pricetag");
    else if (a == "sign") { str t = F(); if (t.empty()) { msg("Guestbook", "You signed with nothing. Bold, but please write something.", "pencil"); return; } str root = siteOf(url()).root; auto& b = GS.books[root]; b.push_back(GS.nick + "\t" + swapAll(t, "\t", " ")); saveState(); turnTo(noQuery(url())); toast("Signed. Somebody will be very happy."); if (root == "home.compuswerve.net/~starla97" && b.size() == 1) deliver("starla97", "you signed!!", "hi " + GS.nick + "!!<br><br>nobody ever signs. this mail sends itself when somebody does, i set it up before the phone line went away.<br><br>i left something in my attic for people who sign: {home.compuswerve.net/~starla97/attic.html|the attic}<br><br>*~ starla ~*"); }
    else if (a == "post") { str t = F(); if (t.empty()) { msg("Forumz", "Your post was empty. It is still better than most.", "pencil"); return; } const str u = noQuery(url()); t = swapAll(t, "\t", " "); bool newHere = true; for (auto& q : GS.posts) for (auto& l : q.second) newHere &= l.compare(0, 3, "ME\t") != 0; GS.posts[u].push_back("ME\t" + t); saveState(); turnTo(pageUrl(u, threadPages(u))); v.sc = 1 << 28; double w_ = g_now; for (auto& l : forumAnswers(u, t, newHere, DR)) { w_ += 4000 + DR.i(9000); LATER.push_back({ w_, u, l }); } }
    else if (a == "end") { str t = upper(swapAll(F(), " ", "")); if (t == SEVEN) { GS.ended = true; saveState(); helperEvent("end", ""); sKey(); go("www.the-end.net/last.html"); } else msg("the end", t.empty() ? "seven letters. you typed none." : "that is not it. " + num(pieces()) + " of 7 letters are in your STARLA.TXT.", "lock"); }
}
static void browse(const str& u) { Nav* n = showW<Nav>(); n->go(u); }

// ------------------------------------------------------------------ games and what is inside them
static struct { int kind = 0; double t0 = 0, until = 0, next = 0; std::vector<PicP> pics; } VIR;
static void infect(int k) { VIR.kind = k; VIR.t0 = g_now; VIR.until = g_now + 24000; VIR.next = g_now; VIR.pics.clear(); Rng g(DR.next()); if (k == 3) for (int i = 0; i < 9; i++) VIR.pics.push_back(iconPic(MOTIFS[g.i(NMOTIF)].name, 90, 8)); helperEvent("virus", num(k)); sErr(); }
struct GameWin : Win {
    Play g; bool gaveStar = false; GameWin(const Game1& q) : g(q) { title = q.name + "  [UNREGISTERED]"; icon = "joystick"; w = 648; h = 508; } ~GameWin() { memset(HELD, 0, sizeof HELD); }
    void run(Box c, bool act) override {
        if (act || g_test) { int before = g.st; if (act) { g.space = HELD[VK_SPACE]; if (g.st == GS_NAG && g.lvl == 1) { if (GS.serial && g.serial.empty()) g.serial = "1337-GARY-9"; if (keyHit(VK_SPACE)) { IN_.ch.clear(); g.plays++; g.go(1); } else if (keyHit(VK_RETURN)) { if (upper(trim(g.serial)) == "1337-GARY-9") { GS.serial = true; saveState(); sKey(); g.go(2); } else { g.msg = g.serial.empty() ? "Your order was sent. Wait 6 to 8 weeks." : "Wrong number. Did you check the attics?"; sErr(); } } else typeIn(g.serial, 16); } else if (keyHit(VK_SPACE)) { if (g.st == GS_NAG) g.go(1); else g.spaceHit = true; IN_.ch.clear(); } if (IN_.press && hot(c) && g.st != GS_NAG) g.spaceHit = true; } float left_ = std::min(g_dt, .1f); while (left_ > 0) { float s = std::min(left_, 1 / 60.f); g.step(s); left_ -= s; } if (g.st == GS_NAG && before != GS_NAG) { for (auto& q : GS.games) if (q.slug == g.g.slug) q.beat = std::max(q.beat, g.lvl); saveState(); if (g.g.slug == "starla.exe" && !GS.piece[4]) letter(4); } if (g.lvl == 2) title = g.g.name; }
        g.draw(); Box b = meet({ c.x, c.y, 640, 480 }, SF->c); for (int y = b.y; y < b.y + b.h; y++) { const u32* s = &g.px[(size_t)((y - c.y) / 2) * GW]; u32* d = SF->p + (size_t)y * SF->w; for (int x = b.x; x < b.x + b.w; x++) d[x] = s[(x - c.x) / 2]; } if (!act) { ditherB(c.x, c.y, 640, 480, 0); int tw = textW(face(TF_UI, 24), "PAUSED"); text(face(TF_UI, 24), c.x + 320 - tw / 2, c.y + 220, "PAUSED", 0xFFFFFF); }
    }
};
#include "achieve.h"
#include "gamehelp.h"
#ifdef _MSC_VER
#pragma optimize("", on)
#endif
#include "apple.h"
#include "mine.h"
#include "spider.h"
#include "cursor.h"
#include "plomp.h"
#include "hateris.h"
#include "baguette.h"
#include "hoover.h"
#include "room.h"
#include "epen.h"
#include "leaders.h"
#include "mong.h"
#include "wagon.h"
#include "simp.h"
#include "booby.h"
#include "jugo.h"
#include "glizzy.h"
#include "quarter.h"
static void iconArrives(const char* slug, int x, int y, std::function<void()> then);   // see below
#include "calc.h"
static bool playing() { return findW<GlizzyWin>() || findW<MongWin>() || findW<BoobyWin>() || findW<JugoWin>() || findW<EpWin>() || findW<QuarterWin>() || findW<SimpWin>() || findW<WagonWin>() || findW<LeadersWin>() || findW<BagWin>() || findW<HooverWin>() || findW<RoomWin>() || findW<GameWin>() || findW<AppleWin>() || findW<MineWin>() || findW<SpiderWin>() || findW<PlompWin>() || findW<HaterisWin>(); }
static void openDemo(const Game1& g);                       // demo.h
static bool isDemo(const str& slug) { return slug.compare(0, 5, "demo_") == 0; }
static void startGame(const Game1& g) {
    helperEvent("game", g.slug); if (isDemo(g.slug)) { openDemo(g); return; } if (g.virus) { static const char* const W[] = { "", "It has turned your screen around so you can see the other side.", "It says your monitor is too warm.", "It brought friends.", "It has some offers for you.", "It frightened your icons." }; infect(g.virus); msg(g.slug, "This was not a game. " + str(W[g.virus]) + "\n\nIt will get bored in a moment.", "bomb"); return; } openW(new GameWin(g));
}
struct DlWin : Win {
    Game1 g; float got = 0; bool done = false; DlWin(const Game1& q) : g(q) { title = "Saving " + q.slug; icon = "downloadicon"; w = 400; h = 190; } void run(Box c, bool act) override {
        float tot = g.kb * 1024.f; if (!done) { if (g_online) got += SPEEDS[GS.speed] * 2.f * g_dt; if (got >= tot) { got = tot; done = true; bool in = false; for (auto& q : GS.games) in |= q.slug == g.slug; if (!in) GS.games.push_back(g); saveState(); sDing(); helperEvent("download", g.slug); } } drawIco("folder", c.x + 28, c.y + 14, 1); ut(c.x + 76, c.y + 16, fitText(UIB(), g.slug, 290), U_INK, true); ut(c.x + 76, c.y + 34, done ? "Finished. Nobody has checked it." : num((int)(got / 1024)) + " KB of " + num(g.kb) + " KB from a stranger"); bevel(c.x + 14, c.y + 72, c.w - 28, 20, true, U_PAPER); for (int i = 0; i < (int)((c.w - 36) / 10 * got / tot); i++) fillB(c.x + 18 + i * 10, c.y + 76, 8, 12, U_SEL);
        if (button(c.x + 80, c.y + c.h - 36, 110, 24, "Run it", done) || (done && act && keyHit(VK_RETURN))) { dead = true; startGame(g); return; } if (button(c.x + 210, c.y + c.h - 36, 110, 24, done ? "Close" : "Cancel")) dead = true;
    }
};
static void openDownload(const str& slug) { if (!g_online) { Nav_dial(""); return; } openW(new DlWin(gameOf(slug))); }
struct FilesWin : Win {
    int sc = 0, sel = -1; double last = -9999; FilesWin() { title = "My Files"; icon = "folder"; w = 640; h = 420; sizable = true; } void run(Box c, bool) override {
        Box a = { c.x + 2, c.y + 2, c.w - 4, c.h - 40 }; bevel(a.x, a.y, a.w, a.h, true, U_PAPER); const int sn = (int)GS.games.size(); const bool one = sel >= 0 && sel < sn; sidePane({ a.x + 2, a.y + 2, 150, a.h - 4 }, "folder", "My Files", one ? GS.games[sel].slug + "\n\n" + num(GS.games[sel].kb) + " KB\n" + (GS.games[sel].beat ? "Level 1 is done." : "Nobody has checked it.") : sn ? "Select an item to view its description." : "There is nothing to select."); Box in = { a.x + 152, a.y + 2, a.w - 170, a.h - 4 }; int cols = std::max(1, in.w / 104), n = (int)GS.games.size(); if (hot(a)) sc -= IN_.wheel * 60; scrollbar({ a.x + a.w - 18, a.y + 2, 16, a.h - 4 }, (n + cols - 1) / cols * 96 + 10, sc, this);
        { ClipTo k(in); if (!n) { ut(in.x + 16, in.y + 20, "Nothing here yet. The web is full of games:"); ut(in.x + 16, in.y + 38, "try www.shareware-barn.com"); } for (int i = 0; i < n; i++) { int X = in.x + 4 + i % cols * 104, Y = in.y + 8 + i / cols * 96 - sc; if (Y > in.y + in.h || Y < in.y - 96) continue; const Game1& g = GS.games[i]; if (g.virus) drawIco("bomb", X + 20, Y - 6, 2, sel == i); else exeIco(g.motif, X + 20, Y - 6, 2, sel == i); auto l = wrapText(UI(), swapAll(g.slug, "_", " "), 98); for (int k2 = 0; k2 < 2 && k2 < (int)l.size(); k2++) { str s = k2 == 0 && l.size() > 1 ? l[0] : fitText(UI(), l[k2], 98); int tw = textW(UI(), s); if (sel == i) fillB(X + 51 - tw / 2, Y + 58 + k2 * 13, tw + 3, 13, U_SEL); ut(X + 52 - tw / 2, Y + 59 + k2 * 13, s, sel == i ? 0xFFFFFF : U_INK); } if (g.beat) drawIco("trophy", X + 68, Y + 26, 1); if (IN_.press && hot({ X, Y, 100, 80 })) { if (sel == i && g_now - last < 500) startGame(g); sel = i; last = g_now; } } }
        bool on = sel >= 0 && sel < n; if (button(c.x + 6, c.y + c.h - 32, 100, 24, "Run", on)) startGame(GS.games[sel]); if (button(c.x + 112, c.y + c.h - 32, 100, 24, "Throw away", on)) { helperEvent("trash", GS.games[sel].slug); GS.games.erase(GS.games.begin() + sel); sel = -1; saveState(); } if (button(c.x + 218, c.y + c.h - 32, 170, 24, "Open saved gifs folder")) { std::wstring d = g_dir + L"\\gifs"; CreateDirectoryW(d.c_str(), 0); if (!g_test) ShellExecuteW(0, L"open", d.c_str(), 0, 0, SW_SHOWNORMAL); } ut(c.x + 398, c.y + c.h - 26, num(n) + " files");
    }
};

#include "player.h"

// ------------------------------------------------------------------ chat
#include "chat.h"

// ------------------------------------------------------------------ mail
struct MailWin : Win {
    int sel = -1, sc = 0; View v; size_t n = 0; MailWin() { title = "DoorWays Mail"; icon = "envelope"; w = 700; h = 500; sizable = true; } void show(int i) { sel = i; Mail& m = GS.mail[i]; m.read = true; auto d = std::make_shared<Doc>(); d->bg = 0xFFFFFF; d->fam = TF_ARIAL; d->px = 14; Pg p(d); p.t("<b>From:</b> " + m.from + "<br><b>To:</b> " + GS.nick + "<br><b>Subject:</b> " + m.subj); p.hr(); p.t(m.body); v.set(d); } void run(Box c, bool act) override {
        if (GS.mail.size() != n) { if (sel >= 0) sel += (int)(GS.mail.size() - n); n = GS.mail.size(); if (sel >= (int)n) sel = -1; } Box a = { c.x + 4, c.y + 4, c.w - 8, 164 }; bevel(a.x, a.y, a.w, a.h, true, U_PAPER); if (hot(a)) sc -= IN_.wheel * 40; scrollbar({ a.x + a.w - 18, a.y + 2, 16, a.h - 4 }, (int)n * 19 + 4, sc, this); { ClipTo k({ a.x + 2, a.y + 2, a.w - 20, a.h - 4 }); for (int i = 0; i < (int)n; i++) { int y = a.y + 4 + i * 19 - sc; const Mail m = GS.mail[i]; if (i == sel) fillB(a.x + 2, y - 1, a.w - 20, 19, U_SEL); u32 co = i == sel ? 0xFFFFFF : U_INK; if (!m.read) fillB(a.x + 7, y + 6, 6, 6, 0xD03020); ut(a.x + 20, y + 3, fitText(UIB(), m.from, 180), co, !m.read); ut(a.x + 220, y + 3, fitText(UIB(), m.subj, a.w - 250), co, !m.read); if (IN_.press && hot({ a.x + 2, y, a.w - 20, 19 })) { show(i); sClick(); } } }
        Box b = { c.x + 6, c.y + 176, c.w - 12, c.h - 212 }; bevel(b.x - 2, b.y - 2, b.w + 4, b.h + 4, true, U_PAPER); if (sel >= 0) { str g = v.run(b, act, g_now, true); if (!g.empty()) browse(g); } else ut(b.x + 14, b.y + 14, n ? "Click a letter to read it." : "No mail. Not even from Mom."); if (button(c.x + 6, c.y + c.h - 28, 110, 24, "Throw away", sel >= 0)) { helperEvent("trash", GS.mail[sel].subj); GS.mail.erase(GS.mail.begin() + sel); sel = -1; n = GS.mail.size(); saveState(); }
    }
};

// ------------------------------------------------------------------ your own page
struct PageWin : Win {
    int focus = 0, sc = 0; PageWin() { title = "Page Maker"; icon = "paintpalette"; w = 720; h = 540; sizable = true; } void run(Box c, bool act) override {
        str* S[] = { &GS.nick, &GS.pageTitle, &GS.pageText }; static const char* const L[] = { "Your name", "Page title", "Your text" }; for (int i = 0; i < 3; i++) { ut(c.x + 8, c.y + 14 + i * 30, L[i]); Box b = { c.x + 90, c.y + 6 + i * 30, c.w - 100, 25 }; if (hot(b)) { g_cursor = 2; if (IN_.press) focus = i; } if (act && focus == i) { typeIn(*S[i], i == 0 ? 18 : i == 1 ? 40 : 600); if (keyHit(VK_TAB)) focus = (i + 1) % 3; } fieldBox(b.x, b.y, b.w, b.h, *S[i], act && focus == i, g_now); }
        int y = c.y + 100; ut(c.x + 8, y + 6, "Style"); if (button(c.x + 90, y, 26, 24, "<")) GS.pageTrend = (GS.pageTrend + NWEB - 1) % NWEB; bevel(c.x + 118, y, 150, 24, true, U_PAPER); { str t = TR[clampv(GS.pageTrend, 0, NWEB - 1)].name; ut(c.x + 193 - textW(UI(), t) / 2, y + 6, t); } if (button(c.x + 270, y, 26, 24, ">")) GS.pageTrend = (GS.pageTrend + 1) % NWEB; if (button(c.x + 306, y, 130, 24, GS.pagePaper ? "Background: loud" : "Background: none")) GS.pagePaper ^= 1; if (button(c.x + c.w - 170, y, 160, 24, "SHOW ME MY PAGE")) browse(MY_URL);
        int n = (int)GS.gifs.size(), up = 0; for (u8 b : GS.onPage) up += b; ut(c.x + 8, y + 36, num(n) + " kept pictures, " + num(up) + " on the page. Click: on or off. Right-click: more."); Box a = { c.x + 6, y + 52, c.w - 12, c.h - 180 }; bevel(a.x, a.y, a.w, a.h, true, U_PAPER); int cols = std::max(1, (a.w - 24) / 112); if (hot(a)) sc -= IN_.wheel * 60; scrollbar({ a.x + a.w - 18, a.y + 2, 16, a.h - 4 }, (n + cols - 1) / cols * 100 + 8, sc, this);
        { ClipTo k({ a.x + 2, a.y + 2, a.w - 20, a.h - 4 }); if (!n) { ut(a.x + 20, a.y + 24, "Nothing yet. Right-click any picture on the web and keep it."); ut(a.x + 20, a.y + 42, "Nobody will mind. That is how all of these pages were made."); } for (int i = 0; i < n; i++) { int X = a.x + 6 + i % cols * 112, Y = a.y + 6 + i / cols * 100 - sc; if (Y > a.y + a.h || Y < a.y - 100) continue; PicP p = POOL.get(GS.gifs[i]); bevel(X, Y, 108, 96, GS.onPage[i] != 0, GS.onPage[i] ? 0xFFFFFF : U_FACE); float z = std::min(1.f, std::min(98.f / p->w, 78.f / p->h)); int pw = std::max(1, (int)(p->w * z)), ph = std::max(1, (int)(p->h * z)); if (auto g = POOL.ready(p)) blitTo(*g, frameOf(*g, g_now), X + 54 - pw / 2, Y + 42 - ph / 2, pw, ph); if (GS.onPage[i]) ut(X + 4, Y + 82, "ON PAGE", 0x208030, true); if (hot({ X, Y, 108, 96 })) { if (IN_.press) { GS.onPage[i] ^= 1; sClick(); } if (IN_.rpress) { openMenu(IN_.mx, IN_.my, { { "Throw away", [i] { if (i < (int)GS.gifs.size()) { helperEvent("trash", "a picture"); GS.gifs.erase(GS.gifs.begin() + i); GS.onPage.erase(GS.onPage.begin() + i); saveState(); } } }, { "Move to the front", [i] { if (i < (int)GS.gifs.size()) { std::rotate(GS.gifs.begin(), GS.gifs.begin() + i, GS.gifs.begin() + i + 1); std::rotate(GS.onPage.begin(), GS.onPage.begin() + i, GS.onPage.begin() + i + 1); } } }, { "Save as a real file", [p] { savePic(p, false); } }, { "Use as wallpaper", [p] { GS.paper = p->r; GS.hasPaper = true; } } }); } } } }
        ut(c.x + 8, c.y + c.h - 20, "Visitors so far: " + num((long long)GS.hits) + ". More pictures bring more people. It should not work, but it does.");
    }
};

// ------------------------------------------------------------------ notes, control panel, hello
struct NoteWin : Win { NoteWin() { title = "STARLA.TXT - Notes"; icon = "guestbook"; w = 520; h = 400; } void run(Box c, bool) override { bevel(c.x, c.y, c.w, c.h, true, U_PAPER); Face& F = face(TF_COURIER, 14); int y = c.y + 10; static const char* const L[] = { "the hamster never stops. read that page the way", "a webmaster reads it (Source)", "one is on my own page, just take it", "sign my guestbook. i always answer", "ask the oracle about me", "win my game. it is on my page too", "say my name in #lobby", "the last server says it has no other pages. ask", "for one anyway, and look at the end of the line" }; static const int P[] = { 0, -1, 1, 2, 3, 4, 5, 6, -1 }, Q[] = { 0, 0, 1, 2, 3, 4, 5, 6, 6 }; text(F, c.x + 12, y, "where i left the letters (in order!!)", 0x303060); y += 26; for (int i = 0; i < 9; i++) { if (P[i] >= 0) { bool g = GS.piece[P[i]]; text(face(TF_COURIER, 14, true), c.x + 12, y, str("[") + (g ? SEVEN[P[i]] : ' ') + "]", g ? 0xC02090 : 0x909090); } text(F, c.x + 46, y, L[i], GS.piece[Q[i]] ? 0xA0A0A0 : 0x202020); y += P[i] < 0 || i == 2 || i == 3 || i == 4 || i == 5 || i == 6 ? 24 : 17; } str s; for (int i = 0; i < 7; i++) s += str(1, GS.piece[i] ? SEVEN[i] : '_') + " "; int tw = textW(face(TF_COURIER, 32, true), s); text(face(TF_COURIER, 32, true), c.x + (c.w - tw) / 2, y + 8, s, 0xC02090); text(F, c.x + 12, c.y + c.h - 44, "the door: www.the-end.net", 0x303060); text(F, c.x + 12, c.y + c.h - 24, "*~ starla ~*", 0x303060); } };
#ifdef _MSC_VER
#pragma optimize("", on)
#endif
#include "saver.h"
#include "demo.h"
struct HelloWin : Win { str n; HelloWin() { title = "Welcome to DoorWays 97"; icon = "computer"; w = 440; h = 220; } void run(Box c, bool act) override { drawIco("computer", c.x + 18, c.y + 20); ut(c.x + 96, c.y + 22, "This is your new computer.", U_INK, true); ut(c.x + 96, c.y + 44, "What should people on the internet call you?"); if (act) typeIn(n, 18); fieldBox(c.x + 96, c.y + 66, 240, 25, n, act, g_now); ut(c.x + 96, c.y + 104, "You can not be Gary. We have one."); bool ok = !trim(n).empty(); if (button(c.x + 96, c.y + c.h - 40, 140, 26, "Come in", ok) || (ok && act && keyHit(VK_RETURN))) { GS.nick = trim(n); if (lower(GS.nick) == "gary") GS.nick = "not_gary"; GS.started = true; saveState(); dead = true; toast("Double-click the Navigator."); } } };

// ------------------------------------------------------------------ things that happen by themselves
static struct { double mail = 0, guest = 0, im = 0, save = 0, drop = 0; bool dropped = false; } CLK;
static void world() {
    if (GS.started && GS.mailNo < NMAIL && g_now > CLK.mail) { const MailT& m = MAILS[GS.mailNo]; if (GS.mailNo < 2 || g_online) { deliver(m.from, m.subj, fillIn(swapAll(m.body, "NEW USER", GS.nick), DR)); GS.mailNo++; } CLK.mail = g_now + (GS.mailNo < 2 ? 14000 : 80000 + DR.i(100000)); }
    int up = 0; for (u8 b : GS.onPage) up += b; if (up) { GS.hits += g_dt * (.02 + .012 * std::min(up, 40)); if (!CLK.guest) CLK.guest = g_now + 30000; if (g_now > CLK.guest) { CLK.guest = g_now + 50000 + DR.i(90000); std::vector<int> on; for (size_t i = 0; i < GS.gifs.size(); i++) if (GS.onPage[i]) on.push_back((int)i); str s = pick(BUILDER_GUEST, DR); size_t p; while ((p = s.find("{M}")) != str::npos) { const Recipe& r = GS.gifs[on[DR.i((int)on.size())]]; s.replace(p, 3, *extOf(r) && extOf(r)[1] == 'j' ? KD_NAMES[r[R_KIND]] : MOTIFS[r[R_MOTIF]].name); } GS.guests.push_back(handle(DR) + "\t" + swapAll(fillIn(s, DR), "{TITLE}", GS.pageTitle)); if (GS.guests.size() > 100) GS.guests.erase(GS.guests.begin()); toast("Somebody signed your guestbook"); } }
    for (size_t i = 0; i < LATER.size();) if (g_now > LATER[i].t) { Later l = LATER[i]; LATER.erase(LATER.begin() + i); GS.posts[l.url].push_back(l.line); Nav* n = findW<Nav>(); if (n && noQuery(n->url()) == l.url) { n->refresh(); sChat(); const int tot = threadPages(l.url); if (pageNo(n->url(), tot) < tot) toast("Somebody answered you on page " + num(tot)); } else toast("Somebody answered you on Forumz"); } else i++;
    { ChatWin* c = findW<ChatWin>(); chatWatch(c && g_online ? c->room : -1); }
    if (g_online) { if (!CLK.im) CLK.im = g_now + 70000; if (g_now > CLK.im) { CLK.im = g_now + 90000 + DR.i(150000); if (countW<ImWin>() < 2 && !playing()) { Win* f = WINS.empty() ? nullptr : WINS.back().get(); openW(new ImWin); g_front = f; sChat(); } } if (!CLK.drop) CLK.drop = g_now + 1000. * (900 + DR.i(900)); if (!CLK.dropped && g_now > CLK.drop && !playing()) { CLK.dropped = true; g_online = false; helperEvent("offline", ""); msg("Connection lost", "Somebody in your house picked up the phone.\n\n\"Hello? Hello? It is making the noise again.\"", "phone", { { "Dial again", [] { Nav* n = findW<Nav>(); Nav_dial(n ? n->url() : ""); } }, { "Fine", nullptr } }); } }
    if (VIR.kind == 4 && g_now > VIR.next && g_now < VIR.until - 6000) { VIR.next = g_now + 800; if (countW<AdWin>() < 12) openW(new AdWin); } if (VIR.kind && g_now > VIR.until) { VIR.kind = 0; toast("It got bored and left."); } if (g_now > CLK.save) { if (CLK.save) saveState(); CLK.save = g_now + 30000; }
}
struct Ico { const char *m, *s; std::function<void()> f; };
static void trash() { if (!GS.binny) { helperEvent("poke", ""); return; } msg("Trash", "Binny remembers:\n\n" + pick("- 3 drafts of a letter to Debbie\n- level 2|- a screensaver of a toaster\n- your first password (it was \"password\")|- the manual\n- the other manual\n- a photo of the manual|- a list called \"people who are Gary\"\n- it is one name", DR), "trashcan"); }
// every icon there can be, in its order. Navigator and Mail stay in front: the number of new letters is painted on the second
static const std::vector<Ico>& allIcons() { static const std::vector<Ico> v = { { "globe", "Navigator", [] { if (!findW<Nav>()) browse("www.yeehaw.com"); else showW<Nav>(); } }, { "envelope", "Mail", [] { showW<MailWin>(); } }, { "speechbubble", "Chat", [] { showW<ChatWin>(); if (!g_online) Nav_dial(""); } }, { "paintpalette", "Page Maker", [] { showW<PageWin>(); } }, { "folder", "My Files", [] { showW<FilesWin>(); } }, { "images", "Images", [] { showW<ImagesWin>(); } }, { "music", "Music", [] { showW<MusicWin>(); } }, { "cdplayer", "Music Player", [] { showW<PlayerWin>(); } }, { "guestbook", "STARLA.TXT", [] { showW<NoteWin>(); } }, { "calc", "Calculator", [] { showW<CalcWin>(); } }, { "gear", "Control Panel", [] { showW<SetWin>(); } }, { "trashcan", "Trash", trash }, { "trophy", "Achievements", [] { showW<AchWin>(); } },{ "apple", "Apple Eater", [] { showW<AppleWin>(); } }, { "bomb", "Minefinder", [] { showW<MineWin>(); } }, { "spider", "Spider Solitaire", [] { showW<SpiderWin>(); } }, { "target", "Plomp Season", [] { showW<PlompWin>(); } }, { "baguette", "3D Pinball Face Baguette", [] { showW<BagWin>(); } }, { "hoover", "Hoover!", [] { showW<HooverWin>(); } }, { "room", "Room", [] { showW<RoomWin>(); } }, { "leaders", "World Leaders", [] { showW<LeadersWin>(); } }, { "mong", "Mong", [] { showW<MongWin>(); } },{ "wagon", "The Wagon Queen", [] { showW<WagonWin>(); } }, { "simp", "SimpCity 2027", [] { showW<SimpWin>(); } }, { "epen", "Epenstein3D", [] { showW<EpWin>(); } }, { "quarter", "After-Life", [] { showW<QuarterWin>(); } }, { "jugo", "Jugo", [] { showW<JugoWin>(); } }, { "glizzy", "Glizzy's World", [] { showW<GlizzyWin>(); } },{ "booby", "Boobies", [] { showW<BoobyWin>(); } }, { "hateris", "Hateris", [] { showW<HaterisWin>(); } } };
    return v;
}
// some have to be found first: Binny gives Hateris back, the calculator gives Room and Boobies
static bool iconFound(const char* m) { return !strcmp(m, "hateris") ? GS.hateris != 0 : !strcmp(m, "room") ? GS.hell != 0 : !strcmp(m, "booby") ? GS.booby != 0 : true; }
static const std::vector<Ico>& icons() {
    static std::vector<Ico> v; static int was = -1; const int now = (GS.hateris != 0) + (GS.hell != 0) * 2 + (GS.booby != 0) * 4;
    if (now != was) { was = now; v.clear(); for (auto& i : allIcons()) if (iconFound(i.m)) v.push_back(i); }
    return v;
}
static void playGame(const str& icon) {
    for (auto& i : icons()) if (icon == i.m) { i.f(); return; }
    if (icon == "room") { msg("Not found", "This room is not on your computer yet.\n\nIt is where the calculator says it is. Type 7734 and turn the calculator on its head.", "calc"); return; }
    if (icon == "booby") { msg("Not found", "These birds are not on your computer yet.\n\nType 5318008 into the calculator and turn it on its head.", "calc"); return; }
    msg("Not found", "This game is not on your computer. It is in somebody on your computer.\n\nHe is standing at the bottom right and he looks full.", "trashcan");
}
static void iconLabel(int cx, int y, const str& s, bool on) {   // a long name has two lines
    for (auto& l : wrapText(UI(), s, 92)) { const int tw = textW(UI(), l); if (on || GS.hasPaper) fillB(cx - 2 - tw / 2, y, tw + 4, 15, on ? U_SEL : 0x008080); ut(cx - tw / 2, y + 2, l, 0xFFFFFF); y += 13; }
}
static int g_icoFly = -1;                                 // the icon that is still in the air, see sick.h
// where an icon of the desktop is. They are 32 dots wide; on the finest screen each dot is 2 x 2
static void iconAt(int i, int& x, int& y) { const int ch = SH >= 768 ? 96 : 62, rows = (SH - BAR - 12) / ch; x = 12 + i / rows * 88; y = 12 + i % rows * ch; }
// a new icon flies out of the calculator to its place on the desktop; then: what happens when it is there
static struct { str slug; double t0 = 0; int x = 0, y = 0; std::function<void()> then; } NEWICO;
static const double NEWICO_MS = 1100;
static int newIcon() { if (!NEWICO.slug.empty()) { const auto& v = icons(); for (size_t i = 0; i < v.size(); i++) if (NEWICO.slug == v[i].m) return (int)i; } return -1; }
static void iconLands() { const int i = newIcon(); if (i < 0) { NEWICO.slug.clear(); return; } sfx(180, 60, .18f, .3f, WV_NOISE); toast(str("New on your desktop: ") + icons()[i].s); NEWICO.slug.clear(); auto f = std::move(NEWICO.then); NEWICO.then = nullptr; if (f) f(); }
static void iconArrives(const char* slug, int x, int y, std::function<void()> then) { if (!NEWICO.slug.empty()) iconLands(); NEWICO.slug = slug; NEWICO.t0 = g_now; NEWICO.x = x; NEWICO.y = y; NEWICO.then = std::move(then); sfx(300, 1400, .5f, .14f, WV_FM); }
static void newIconDraw() {
    if (NEWICO.slug.empty()) return; const double k = (g_now - NEWICO.t0) / NEWICO_MS; if (k >= 1) { iconLands(); return; } const int i = newIcon(); if (i < 0) return;
    int ix, iy; iconAt(i, ix, iy); const bool big = SH >= 768; const int z = big ? 2 : 1; const float q = smooth(0, 1, (float)k);
    drawIco(NEWICO.slug.c_str(), (int)mixf(NEWICO.x - 16.f * z, ix + (big ? 10.f : 26.f), q), (int)(mixf(NEWICO.y - 16.f * z, iy - (big ? 4.f : 0.f), q) - SH * .22f * sinf(q * PI_)), z);
}

// ------------------------------------------------------------------ one picture of the whole desktop
static int g_isel = -1; static double g_ilast = -9999;
// the buttons in a title bar, 16 x 14 like they were
enum { TB_CLOSE, TB_MAX, TB_RESTORE, TB_MIN };
static const int TB_W = 16, TB_H = 14;
static void titleSign(int kind, int x, int y, u32 c) {
    auto sheet = [&](int sx, int sy, int w, int h) { lineB(x + sx, y + sy, w, h, c); fillB(x + sx, y + sy, w, 2, c); };
    if (kind == TB_CLOSE) for (int i = 0; i < 7; i++) { fillB(x + 4 + i, y + 3 + i, 2, 1, c); fillB(x + 10 - i, y + 3 + i, 2, 1, c); }
    if (kind == TB_MAX) sheet(3, 2, 9, 9);
    if (kind == TB_RESTORE) { sheet(5, 2, 6, 6); fillB(x + 3, y + 5, 6, 6, U_FACE); sheet(3, 5, 6, 6); }
    if (kind == TB_MIN) fillB(x + 4, y + 9, 6, 2, c);
}
static bool titleButton(int x, int y, int kind, bool on = true) {
    const bool hit = button(x, y, TB_W, TB_H, "", on), down = on && IN_.down && hot({ x, y, TB_W, TB_H });
    if (!on) titleSign(kind, x + 1, y + 1, U_HI);
    titleSign(kind, x + down, y + down, on ? U_INK : U_LO);
    return hit;
}
static void chrome(Win* w, bool act) {
    bevel(w->x, w->y, w->w, w->h, false); fillB(w->x, w->y, w->w - 1, 1, U_SOFT); fillB(w->x, w->y, 1, w->h - 1, U_SOFT); fillB(w->x + 1, w->y + 1, w->w - 3, 1, U_HI); fillB(w->x + 1, w->y + 1, 1, w->h - 3, U_HI); 
    const Box bar = { w->x + 4, w->y + 4, w->w - 8, 18 };
    gradB(bar.x, bar.y, bar.w, bar.h, act ? w->barA : 0x808080, act ? w->barB : 0xB5B5B5);
    put98(tiny98(w->icon), 16, bar.x + 2, bar.y + 1);
    // from the right: close, a gap of 2, then maximize and minimize side by side. A window with a fixed size has a gray maximize
    const int by = bar.y + 2, closeX = bar.x + bar.w - 2 - TB_W, maxX = closeX - 2 - TB_W, minX = maxX - TB_W;
    const int left = w->closeOnly ? closeX : minX;
    ut(bar.x + 21, w->y + 7, fitText(UIB(), w->title, left - bar.x - 25), act ? 0xFFFFFF : U_FACE, true);
    if (titleButton(closeX, by, TB_CLOSE)) { w->dead = true; sClick(); return; }
    if (!w->closeOnly && titleButton(maxX, by, w->maxed ? TB_RESTORE : TB_MAX, w->sizable)) { if (w->maxed) { w->x = w->old.x; w->y = w->old.y; w->w = w->old.w; w->h = w->old.h; } else { w->old = { w->x, w->y, w->w, w->h }; w->x = w->y = 0; w->w = SW; w->h = SH - BAR; } w->maxed ^= 1; fitWin(w); return; }
    if (!w->closeOnly && titleButton(minX, by, TB_MIN)) { w->mini = true; return; }
    const Box t = { bar.x, bar.y, left - bar.x, bar.h };     // where it can be dragged
    if (IN_.press && hot(t) && !w->maxed) { g_wd = w; g_wdMode = 0; g_wdx = IN_.mx - w->x; g_wdy = IN_.my - w->y; } if (w->sizable && !w->maxed && hot({ w->x + w->w - 13, w->y + w->h - 13, 13, 13 })) g_cursor = CU_SIZE; if (w->sizable && !w->maxed && IN_.press && hot({ w->x + w->w - 13, w->y + w->h - 13, 13, 13 })) { g_wd = w; g_wdMode = 1; g_wdx = w->x + w->w - IN_.mx; g_wdy = w->y + w->h - IN_.my; IN_.press = false; }
}
// A window that is not upright: it is painted at 0, 0 on a sheet of its own, and the sheet is put on the screen with a turn. When it
// stands on its head the mouse is turned over for it too, so every button works. While it turns there is no mouse.
static void spunWin(Win* w, bool act, float angle, const Inp& full, bool mine) {
    static std::vector<u32> sheet; const int W = w->w, H = w->h, X = w->x, Y = w->y; sheet.assign((size_t)W * H, U_FACE); const bool over = fabsf(angle - PI_) < .001f, menuWas = MENU.open;
    Surf s = { sheet.data(), W, H, { 0, 0, W, H } }, *was = SF; const Inp in = IN_; if (over && mine) { IN_.mx = W - 1 - (full.mx - X); IN_.my = H - 1 - (full.my - Y); } else { IN_.mx = IN_.my = -1; IN_.press = IN_.rpress = IN_.dbl = false; }
    SF = &s; w->x = w->y = 0; g_spunX = X; g_spunY = Y; chrome(w, act); if (!w->dead && !w->mini) { const Box c = { 4, 24, W - 8, H - 28 }; ClipTo k(c); w->run(c, act); } SF = was; w->x = X; w->y = Y; g_spunX = g_spunY = 0;
    const str typed = IN_.ch; IN_ = in; IN_.ch = typed; if (full.press && g_wd == w) { g_wdx = full.mx - X; g_wdy = full.my - Y; } if (!menuWas && MENU.open && MENU.fresh) { MENU.x = clampv(full.mx, 0, std::max(0, SW - MENU.w)); MENU.y = clampv(full.my, 0, std::max(0, SH - MENU.h)); }
    if (w->mini) return; const float cs = cosf(angle), sn = sinf(angle), cx = X + W * .5f, cy = Y + H * .5f; const int r = (int)(hypotf((float)W, (float)H) / 2) + 2; const Box b = meet({ (int)cx - r, (int)cy - r, 2 * r, 2 * r }, SF->c);
    for (int y = b.y; y < b.y + b.h; y++) for (int x = b.x; x < b.x + b.w; x++) { const float u = x + .5f - cx, v = y + .5f - cy; const int a = (int)floorf(u * cs + v * sn + W * .5f), e = (int)floorf(v * cs - u * sn + H * .5f); if (a >= 0 && e >= 0 && a < W && e < H) SF->p[(size_t)y * SF->w + x] = sheet[(size_t)e * W + a]; }
}
// the door on the DOORS button: closed, or open while its menu is
static void doorIcon(int x, int y, bool open) {
    static const char* const A[2][16] = {
        { "KKKKKKKKKKK", "KLLLLLLLLLK", "KLDDDBDDDDK", "KLDBLBDBLDK", "KLDBLBDBLDK", "KLDBLBDBLDK", "KLBLLBBLLDK", "KLBBBBBBBDK", "KLBBBBBBYYK", "KLDDDBDDYOK", "KLDBLBDBLDK", "KLDBLBDBLDK", "KLDBLBDBLDK", "KLBLLBBLLDK", "KLDDDDDDDDK", "KKKKKKKKKKK" },
        { "KKKKKKKKKKK", "KLKWWWWWWWK", "KLLKWWWWWWK", "KLBLKWWWWWK", "KLBBDKWWWWK", "KLBBDKWWWWK", "KLBBDKWWWWK", "KLBBDKWWWWK", "KLBYYKWWWWK", "KLBYOKWWWWK", "KLBBDKWWWWK", "KLBBDKWWWCK", "KLBDKWWWCCK", "KLDKWWWCCCK", "KDKWWWCCCCK", "KKKKKKKKKKK" } };
    for (int j = 0; j < 16; j++) for (int i = 0; i < 11; i++) { char c = A[open][j][i]; dot1(x + i, y + j, c == 'K' ? IK : c == 'L' ? IC : c == 'B' ? IB : c == 'D' ? IN9 : c == 'Y' ? IY : c == 'O' ? IO : c == 'C' ? IY : (i + j) & 1 ? IY : IW); }
}
#include "bios.h"
#include "shutdown.h"
static void post() {   // what a virus does to the finished picture
    if (!VIR.kind) return; float t = (float)(g_now - VIR.t0) / 1000; if (VIR.kind == 1) std::reverse(g_scr.begin(), g_scr.end()); if (VIR.kind == 2) { static std::vector<u32> c; c = g_scr; float e = std::min(t, (float)(VIR.until - g_now) / 1000 * 4); for (int x = 0; x < SW; x++) { int o = (int)std::max(0.f, (e * 14 - 10) * (hashf(x / 6, 3, 9) * .8f + .2f + .25f * sinf(x * .02f + t))); if (o > 0) for (int y = 0; y < SH; y++) g_scr[(size_t)y * SW + x] = c[(size_t)std::max(0, y - std::min(o, y * 2 / 3)) * SW + x]; } }
    if (VIR.kind == 3) for (int i = 0; i < 18 && !VIR.pics.empty(); i++) { float a = t * (.4f + .06f * i) + i; drawPic(VIR.pics[i % VIR.pics.size()], (int)(SW / 2 - 45 + (SW / 2 - 82) * sinf(a * 1.1f + i)), (int)(SH / 2 - 64 + (SH / 2 - 84) * cosf(a * .9f + i * 2)) - (int)(50 * fabsf(sinf(t * 5 + i))), g_now + i * 100); }
}
static void lastCursor() {   // when nothing under the mouse asked for a special one
    if (leaving()) { g_cursor = CU_WAIT; return; }
    if (g_wd && g_wdMode) g_cursor = CU_SIZE; if (g_cursor != CU_ARROW) return; if (auto* s = findW<SpiderWin>()) if (s->bitten) { g_cursor = CU_BITTEN; return; }
    for (auto& w : WINS) { if (w->mini || w->dead) continue; auto* n = dynamic_cast<Nav*>(w.get()); auto* d = dynamic_cast<DlWin*>(w.get()); if ((n && n->v.loading && g_online) || (d && !d->done && g_online) || dynamic_cast<DialWin*>(w.get())) { g_cursor = CU_BUSY; return; } }
}
// The desktop has the size chosen in Display. A game that does not fit switches the monitor to a larger one for as long as it is open, as games did.
static int modeWanted() { int r = clampv(GS.res, 0, NMODE - 1); for (auto* L : { &WINS, &NEWW }) for (auto& w : *L) if (!w->dead && !w->mini && !w->sizable) while (r < NMODE - 1 && (w->w > MODES[r].w || w->h > MODES[r].h - BAR)) r++; return r; }
static void helperMoved(int dx, int dy);
static void modeTick() {   // at the end of a frame: the next one is painted in the new size, and until then the screen is black
    if (SV.on) return; const int r = modeWanted(), w0 = SW, h0 = SH; if (MODES[r].w == SW) return; setMode(r); g_modeAt = g_now; MENU.open = false; g_wd = nullptr; g_drag = nullptr;
    IN_.mx = IN_.mx * SW / w0; IN_.my = IN_.my * SH / h0; for (auto* L : { &WINS, &NEWW }) for (auto& w : *L) { besideHelper(w.get()); fitWin(w.get()); } helperMoved(SW - w0, SH - h0); sfx(170, 60, .06f, .22f, WV_NOISE);   // the relay in the monitor
}
static void desktop(double now) {
    const int rawX = IN_.mx, rawY = IN_.my;
    g_dt = clampv((float)(now - g_now) / 1000, 0.f, .25f); g_now = now; g_crtHour = osSeconds() / 3600.f; saverTick(); g_cursor = 0; g_vol = GS.vol * .1f; g_crt = GS.crt != 0; g_crtMask = GS.mask; g_crtCable = GS.cable != 0; if (g_crtQual != GS.qual) { g_crtQual = GS.qual; C.seen = 0; C.slow = 0; if (!g_crtQual) C.q = 3; } if (g_hdr != (GS.hdr != 0)) { g_hdr = GS.hdr != 0; V.look = V.dirty = true; } if (VIR.kind == 1 && IN_.mx >= 0) { IN_.mx = SW - 1 - IN_.mx; IN_.my = SH - 1 - IN_.my; } if (booting()) { IN_ = Inp(); g_cursor = CU_NONE; return; }
    if (byeTick()) return;
    if (!leaving()) { if (!GS.started && !findW<HelloWin>()) openW(new HelloWin); world(); }
    if (g_quiet && !g_test) return;
    for (auto& w : NEWW) WINS.push_back(std::move(w)); NEWW.clear(); const Inp full = IN_; g_ptrY = full.my; bool menu = MENU.open && !MENU.fresh; if (!full.down) { g_drag = nullptr; g_wd = nullptr; }
    auto winAt = [&](int x, int y) -> Win* { if (y >= SH - BAR) return nullptr; for (size_t i = WINS.size(); i-- > 0;) { Win* w = WINS[i].get(); if (!w->mini && !w->dead && Box{ w->x, w->y, w->w, w->h }.in(x, y)) return w; } return nullptr; }; bool hb = !menu && !g_drag && !g_wd && helperHit(full.mx, full.my); Win* over = menu || hb || full.mx < 0 ? nullptr : winAt(full.mx, full.my); if (over && (full.press || full.rpress)) g_front = over;
    if (g_front) { for (size_t i = 0; i < WINS.size(); i++) if (WINS[i].get() == g_front) { std::rotate(WINS.begin() + i, WINS.begin() + i + 1, WINS.end()); break; } g_front = nullptr; } Win* top = nullptr; for (auto& w : WINS) if (!w->mini) top = w.get(); if (g_wd && full.down) { if (g_wdMode) { g_wd->w = clampv(full.mx + g_wdx - g_wd->x, 420, SW); g_wd->h = clampv(full.my + g_wdy - g_wd->y, 300, SH - BAR); } else { g_wd->x = clampv(full.mx - g_wdx, 60 - g_wd->w, SW - 60); g_wd->y = clampv(full.my - g_wdy, 0, SH - BAR - (g_wd->spin() != 0 ? g_wd->h : 24)); } }
    SpiderWin* const web = leaving() ? nullptr : findW<SpiderWin>(); if (web && !web->dead) web->stalk(g_away ? 0 : std::min(g_dt, .05f), full.mx, full.my, over == web && Box{ web->x + 4, web->y + 44, SpiderWin::FW, SpiderWin::FH }.in(full.mx, full.my));
    auto mask = [&](bool on) { IN_.mx = on ? full.mx : -1; IN_.my = on ? full.my : -1; IN_.press = on && full.press; IN_.rpress = on && full.rpress; IN_.dbl = on && full.dbl; IN_.wheel = on ? full.wheel : 0; IN_.down = full.down; };
    // wallpaper and icons
    fillB(0, 0, SW, SH, 0x008080); const PicP wp = GS.hasPaper ? POOL.get(GS.paper) : nullptr; if (wp) { if (auto g = POOL.ready(wp)) { if (g->trans >= 0 || g->w < 300) tileGif(*g, frameOf(*g, now), { 0, 0, SW, SH }, 0, 0); else blitTo(*g, frameOf(*g, now), 0, 0, SW, SH); } }    mask(!over && !menu && !hb && full.my < SH - BAR); if (IN_.press) g_isel = -1; const auto& ic = icons(); const int big = SH >= 768, lab = big ? 61 : 34;
    for (int i = 0; i < (int)ic.size(); i++) { if (i == g_icoFly || i == newIcon()) continue; int ix, iy; iconAt(i, ix, iy); float X = (float)ix, Y = (float)iy; if (VIR.kind == 5) { float t = (float)(now - VIR.t0) / 1000; X = SW / 2 - 32 + (SW / 2 - 82) * sinf(t * (.5f + i * .07f) + i * 2); Y = SH / 2 - 54 + (SH / 2 - 84) * cosf(t * (.6f + i * .05f) + i); } int x = (int)X, y = (int)Y; drawIco(ic[i].m, x + (big ? 10 : 26), y - (big ? 4 : 0), big ? 2 : 1, g_isel == i); iconLabel(x + 42, y + lab, ic[i].s, g_isel == i); if (i == 1) { int n = 0; for (auto& m : GS.mail) n += !m.read; if (n) { const int bx = x + (big ? 60 : 50); fillB(bx, y - 4, 18, 15, IR); str s = num(n); ut(bx + 9 - textW(UIB(), s) / 2, y - 2, s, 0xFFFFFF, true); } } if (IN_.press && hot({ x, y, 84, big ? 80 : 52 })) { if (IN_.dbl || (g_isel == i && now - g_ilast < 500)) { sClick(); ic[i].f(); } g_isel = i; g_ilast = now; } }
    if (IN_.rpress) openMenu(full.mx, full.my, { { "Roll new wallpaper", rollWall }, { "Plain wallpaper", [] { GS.hasPaper = false; } }, { "Display", [] { showW<DisplayWin>(); } }, { "Control Panel", [] { showW<SetWin>(); } } });
    // windows, back to front
    for (size_t i = 0; i < WINS.size(); i++) { Win* w = WINS[i].get(); if (w->mini || w->dead) continue; bool act = w == top; const bool mine = (w == over && !menu) || (act && g_drag); mask(mine); if (const float turn = w->spin()) { const int low = SH - BAR - w->h; /* its title bar is at the bottom now */ if (w->y > low) w->y = std::max(low, w->y - 12); spunWin(w, act, turn, full, mine); continue; } chrome(w, act); if (w->dead || w->mini) continue; Box c = { w->x + 4, w->y + 24, w->w - 8, w->h - 28 }; { ClipTo k(c); w->run(c, act); } if (w->sizable && !w->maxed) for (int k = 0; k < 3; k++) for (int j = 0; j <= k * 4 + 3; j++) for (int e = 0; e < 3; e++) { const int a = j + e; if (a <= k * 4 + 3) dot1(w->x + w->w - 4 - j, w->y + w->h - 4 - (k * 4 + 3) + a, e < 2 ? U_LO : U_HI); } }
    // task bar
    mask(!menu && !hb); bevel(0, SH - BAR, SW, BAR, false); const bool dm = MENU.open && MENU.big, dc = button(4, SH - BAR + 4, 72, 22, "", true, dm); doorIcon(13, SH - BAR + 7, dm); ut(32, SH - BAR + 10, "DOORS", U_INK, true); if (dc) { sClick(); std::vector<MenuItem> m; for (auto& q : ic) { if (!strcmp(q.m, "gear") || !strcmp(q.m, "apple")) m.push_back({ "-" }); m.push_back({ q.s, q.f, q.m }); } m.push_back({ "-" }); m.push_back({ "Turn off the computer", quitAll, "power" }); openMenu(4, SH - BAR, m, true); } { int n = (int)WINS.size(), bw = std::min(150, (SW - 80 - 190) / std::max(1, n)), x = 80; std::vector<Win*> o; for (auto& w : WINS) o.push_back(w.get()); std::sort(o.begin(), o.end()); for (Win* w : o) { const bool bc = button(x, SH - BAR + 4, bw - 3, 22, "", true, w == top); const int o = w == top; put98(tiny98(w->icon), 16, x + 4 + o, SH - BAR + 7 + o); ut(x + 23 + o, SH - BAR + 9 + o, fitText(w == top ? UIB() : UI(), w->title, bw - 32), U_INK, w == top); if (bc) { if (w == top) w->mini = true; else { w->mini = false; g_front = w; } } x += bw; } }
    sink(SW - 184, SH - BAR + 4, 180, 22); fillB(SW - 174, SH - BAR + 11, 8, 8, g_online ? (fmod(now, 300) < 150 ? IG : IE) : IM); ut(SW - 160, SH - BAR + 9, g_online ? "online" : "offline"); { const str cb = timeText(osSeconds()) + " 1997"; const int cw = textW(UI(), cb); ut(SW - 12 - cw, SH - BAR + 9, cb); if (IN_.press && hot({ SW - 18 - cw, SH - BAR + 4, cw + 12, 22 })) { sClick(); showW<ClockWin>(); } } if (now < TOAST.until) { int tw = textW(UI(), TOAST.s) + 24; int tx = SW - tw - (GS.binny ? 146 : 6); fillB(tx, SH - BAR - 32, tw, 26, U_TIP); lineB(tx, SH - BAR - 32, tw, 26, 0); ut(tx + 12, SH - BAR - 25, TOAST.s); }
    IN_ = full; trashDraw(0); helperDraw(now, hb); trashDraw(1); newIconDraw(); if (menu) { int hit = -1, ry = MENU.y + 3; for (int i = 0; i < (int)MENU.it.size(); i++) { const int rh = menuRow(MENU.it[i]); if (hot({ MENU.x + 3, ry, MENU.w - 6, rh })) hit = i; ry += rh; } if (full.press || full.rpress) { MENU.open = false; if (hit >= 0) { sClick(); auto f = MENU.it[hit].f; if (f) f(); } } } if (MENU.open) { drawMenu(); MENU.fresh = false; }
    if (web && !web->dead) web->drawLoose();
    achieveSync(now); achievePopup(now, SV.on);
    for (size_t i = 0; i < WINS.size();) if (WINS[i]->dead) { if (g_front == WINS[i].get()) g_front = nullptr; if (g_wd == WINS[i].get()) g_wd = nullptr; g_drag = nullptr; WINS.erase(WINS.begin() + i); } else i++;
    { u64 t = 0; if (GS.music) { for (auto& w : WINS) if (!w->mini) { if (auto* n = dynamic_cast<Nav*>(w.get())) if (n->v.d && g_online) t = n->v.d->tune; } for (auto& w : WINS) if (!w->mini) if (auto* g = dynamic_cast<GameWin*>(w.get())) t = g->g.st == GS_PLAY || g->g.st == GS_TITLE ? g->g.g.seed | 1 : 0; for (auto& w : WINS) if (!w->mini) if (auto* p = dynamic_cast<PlompWin*>(w.get())) t = p->st == PS_LOAD ? 0 : 90210; for (auto& w : WINS) if (!w->mini) if (auto* q = dynamic_cast<DemoWin*>(w.get())) t = q->tune(); for (auto& w : WINS) if (!w->mini) if (auto* h = dynamic_cast<HaterisWin*>(w.get())) t = h->st == HaterisWin::PLAY && !h->paused && h == top ? 1989 : 0; for (auto& w : WINS) if (!w->mini) if (auto* s = dynamic_cast<SimpWin*>(w.get())) t = s->page == SimpWin::LOAD || s != top ? 0 : 2027;   /* top may be closed by now: only compare it */ if (gameFront()) t = 0; } JUKE.tick(); if (JUKE.on()) t = 0; /* one song at a time */ g_tune = t; } post(); lastCursor(); if (rawX >= 0) curTrails(rawX, rawY, g_cursor, GS.mouse, now, VIR.kind == 1); saverShow(); IN_ = Inp(); IN_.mx = full.mx; IN_.my = full.my; IN_.down = full.down; modeTick();
}
#include "binny.h"
