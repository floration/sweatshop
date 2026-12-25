// gfx.h - the screen of the 1997 computer, text, bevels, and the pool that rolls ggeocities gifs in the background
#pragma once
#include "geo/gen.h"
typedef std::string str;
static double nowMs() { static LARGE_INTEGER f = [] { LARGE_INTEGER q; QueryPerformanceFrequency(&q); return q; }(); LARGE_INTEGER c; QueryPerformanceCounter(&c); return c.QuadPart * 1000.0 / f.QuadPart; }
static u64 hashStr(const str& s) { u64 h = 1469598103934665603ull; for (char c : s) h = (h ^ (u8)c) * 1099511628211ull; return h ^ (h >> 29); }
static str lower(str s) { for (char& c : s) c = (char)tolower((u8)c); return s; }
static str upper(str s) { for (char& c : s) c = (char)toupper((u8)c); return s; }
static str num(long long v) { return std::to_string(v); }
static bool has(const str& s, const char* k) { return s.find(k) != str::npos; }
static str swapAll(str s, const str& a, const str& b) { size_t p = 0; while ((p = s.find(a, p)) != str::npos) { s.replace(p, a.size(), b); p += b.size(); } return s; }

// The desktop can have three sizes, all 4 : 3. Only setMode() changes them; whoever keeps a picture of the screen has to look at SW and SH again.
struct Mode { int w, h; }; static const Mode MODES[] = { { 640, 480 }, { 800, 600 }, { 1024, 768 } }; static const int NMODE = 3;
static int SW = 1024, SH = 768; static double g_modeAt = -1e9;   // when it was changed the last time
static std::vector<u32> g_scr((size_t)SW * SH);
struct Box { int x, y, w, h; bool in(int a, int b) const { return a >= x && b >= y && a < x + w && b < y + h; } };
struct Surf { u32* p; int w, h; Box c; };                       // what is being drawn on: the screen, or the little screen of a game
static Surf S0 = { g_scr.data(), SW, SH, { 0, 0, SW, SH } }, * SF = &S0;
static void setMode(int i) { SW = MODES[i].w; SH = MODES[i].h; g_scr.assign((size_t)SW * SH, 0); S0 = { g_scr.data(), SW, SH, { 0, 0, SW, SH } }; SF = &S0; }
static Box meet(Box a, Box b) { int x0 = std::max(a.x, b.x), y0 = std::max(a.y, b.y), x1 = std::min(a.x + a.w, b.x + b.w), y1 = std::min(a.y + a.h, b.y + b.h); return { x0, y0, std::max(0, x1 - x0), std::max(0, y1 - y0) }; }
struct ClipTo { Box old; ClipTo(Box b) : old(SF->c) { SF->c = meet(old, b); } ~ClipTo() { SF->c = old; } };
static float lumu(u32 c) { return ((c >> 16 & 255) * .3f + (c >> 8 & 255) * .59f + (c & 255) * .11f) / 255; }
static u32 toU(C4 c) { c = satc(c); return (u32)(c.r * 255 + .5f) << 16 | (u32)(c.g * 255 + .5f) << 8 | (u32)(c.b * 255 + .5f); }
static void fillB(int x, int y, int w, int h, u32 c) { Box b = meet({ x, y, w, h }, SF->c); for (int j = b.y; j < b.y + b.h; j++) std::fill_n(SF->p + (size_t)j * SF->w + b.x, b.w, c); }
static void dot1(int x, int y, u32 c) { if (SF->c.in(x, y)) SF->p[(size_t)y * SF->w + x] = c; }
static void lineB(int x, int y, int w, int h, u32 c) { fillB(x, y, w, 1, c); fillB(x, y + h - 1, w, 1, c); fillB(x, y, 1, h, c); fillB(x + w - 1, y, 1, h, c); }
static void gradB(int x, int y, int w, int h, u32 a, u32 b) { for (int i = 0; i < w; i++) fillB(x + i, y, 1, h, mixu(a, b, (float)i / std::max(1, w - 1))); }
static void ditherB(int x, int y, int w, int h, u32 c) { for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++) if ((i + j) & 1) dot1(i, j, c); }
static const u32 U_FACE = 0xC0C0C0, U_HI = 0xFFFFFF, U_LO = 0x808080, U_DK = 0x000000, U_INK = 0x000000, U_SEL = 0x000080, U_PAPER = 0xFFFFFF, U_SOFT = 0xDFDFDF, U_TIP = 0xFFFFE1;   // the colors of 1997
static void bevel(int x, int y, int w, int h, bool in, u32 f = U_FACE, bool fill = true) {
    if (fill) fillB(x, y, w, h, f); u32 a = in ? U_LO : U_HI, b = in ? U_HI : U_DK, a2 = in ? U_DK : f == U_FACE ? U_SOFT : f, b2 = in ? U_SOFT : U_LO;
    fillB(x, y, w, 1, a); fillB(x, y, 1, h, a); fillB(x, y + h - 1, w, 1, b); fillB(x + w - 1, y, 1, h, b); fillB(x + 1, y + 1, w - 2, 1, a2); fillB(x + 1, y + 1, 1, h - 2, a2); fillB(x + 1, y + h - 2, w - 2, 1, b2); fillB(x + w - 2, y + 1, 1, h - 2, b2);
}
static void sink(int x, int y, int w, int h) { fillB(x, y, w, 1, U_LO); fillB(x, y, 1, h, U_LO); fillB(x, y + h - 1, w, 1, U_HI); fillB(x + w - 1, y, 1, h, U_HI); }   // the thin hollow of a status bar
static void groove(int x, int y, int w) { fillB(x, y, w, 1, U_LO); fillB(x, y + 1, w, 1, U_HI); } static void grooveV(int x, int y, int h) { fillB(x, y, 1, h, U_LO); fillB(x + 1, y, 1, h, U_HI); }
static void grip(int x, int y, int h) { fillB(x, y, 3, h, U_FACE); fillB(x, y, 3, 1, U_HI); fillB(x, y, 1, h, U_HI); fillB(x + 2, y, 1, h, U_LO); fillB(x, y + h - 1, 3, 1, U_LO); }
#include "icons98.h"

// ------------------------------------------------------------------ text. The interface uses Dialtone, drawn below; web pages use what every PC had.
enum { TF_UI, TF_TIMES, TF_ARIAL, TF_COMIC, TF_COURIER, TF_VERDANA, TF_GEORGIA, TF_IMPACT };
struct Gly { int w = 0, h = 0, ox = 0, adv = 0; std::vector<u8> b; };
struct Face { int h = 12, asc = 9; Gly g[128]; };
#include "font_dialtone.h"
static Face makeUi(int k, bool bold) {
    Face f; f.h = 12 * k; f.asc = 9 * k; for (int c = 32; c < 127; c++) {
        auto rows = std::vector<str>(1); for (const char* p = DIALTONE[c - 32]; *p; p++) if (*p == '/') rows.push_back(""); else rows.back() += *p; int w = 0; for (auto& r : rows) w = std::max(w, (int)r.size());
        Gly& g = f.g[c]; int bw = w + (bold ? 1 : 0); g.w = bw * k; g.h = 12 * k; g.adv = (w + 1 + (bold ? 1 : 0)) * k; g.b.assign((size_t)g.w * g.h, 0);
        for (int y = 0; y < (int)rows.size(); y++) for (int x = 0; x < (int)rows[y].size(); x++) if (rows[y][x] == 'X') for (int e = 0; e < (bold ? 2 : 1); e++) for (int j = 0; j < k; j++) for (int i = 0; i < k; i++) g.b[(size_t)((y + 2) * k + j) * g.w + (x + e) * k + i] = 1;
    } return f;
}
static Face& face(int fam, int px, bool b = false, bool i = false) {
    static std::map<int, std::unique_ptr<Face>> C; int key = fam << 12 | px << 2 | (b ? 2 : 0) | (i ? 1 : 0); auto& q = C[key]; if (q) return *q; q.reset(new Face); if (fam == TF_UI) { *q = makeUi(std::max(1, px / 12), b); return *q; }
    static const wchar_t* FN[] = { L"", L"Times New Roman", L"Arial", L"Comic Sans MS", L"Courier New", L"Verdana", L"Georgia", L"Impact" };
    HDC dc = CreateCompatibleDC(0); HFONT f = CreateFontW(-px, 0, 0, 0, b ? 700 : 400, i, 0, 0, ANSI_CHARSET, OUT_TT_PRECIS, 0, NONANTIALIASED_QUALITY, 0, FN[fam]); HGDIOBJ of = SelectObject(dc, f); TEXTMETRICW tm; GetTextMetricsW(dc, &tm); int W = tm.tmMaxCharWidth + 24, H = tm.tmHeight; W = std::min(W, px * 4 + 24); q->h = H; q->asc = tm.tmAscent;
    BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = W; bi.bmiHeader.biHeight = -H; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; void* bits = 0; HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, 0, 0); HGDIOBJ ob = SelectObject(dc, bm); SetTextColor(dc, 0xFFFFFF); SetBkMode(dc, TRANSPARENT);
    for (int c = 32; c < 127; c++) { memset(bits, 0, (size_t)W * H * 4); wchar_t wc = (wchar_t)c; TextOutW(dc, 8, 0, &wc, 1); GdiFlush(); SIZE z; GetTextExtentPoint32W(dc, &wc, 1, &z); const u32* p = (const u32*)bits; int x0 = W, x1 = -1; for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if (p[y * W + x] & 0xFF00) { x0 = std::min(x0, x); x1 = std::max(x1, x); } Gly& g = q->g[c]; g.adv = z.cx; if (x1 < 0) continue; g.w = x1 - x0 + 1; g.h = H; g.ox = x0 - 8; for (int y = 0; y < H; y++) for (int x = x0; x <= x1; x++) g.b.push_back((p[y * W + x] & 0xFF00) != 0); }
    SelectObject(dc, ob); SelectObject(dc, of); DeleteObject(bm); DeleteObject(f); DeleteDC(dc); return *q;
}
static int textW(Face& f, const str& s) { int w = 0; for (char c : s) if (c >= 32 && c < 127) w += f.g[(int)c].adv; return w; }
static int text(Face& f, int x, int y, const str& s, u32 col) {
    Box cl = SF->c; if (y >= cl.y + cl.h || y + f.h <= cl.y) return x + textW(f, s);
    for (char c : s) { if (c < 32 || c >= 127) continue; const Gly& g = f.g[(int)c]; int X = x + g.ox; if (X < cl.x + cl.w && X + g.w > cl.x) for (int j = 0; j < g.h; j++) { int Y = y + j; if (Y < cl.y || Y >= cl.y + cl.h) continue; const u8* b = &g.b[(size_t)j * g.w]; for (int i = 0; i < g.w; i++) if (b[i]) { int q = X + i; if (q >= cl.x && q < cl.x + cl.w) SF->p[(size_t)Y * SF->w + q] = col; } } x += g.adv; } return x;
}
static Face& UI() { return face(TF_UI, 12); } static Face& UIB() { return face(TF_UI, 12, true); }
static int ut(int x, int y, const str& s, u32 c = U_INK, bool b = false) { return text(b ? UIB() : UI(), x, y, s, c); }
static str fitText(Face& f, str s, int w) { if (textW(f, s) <= w) return s; while (!s.empty() && textW(f, s + "...") > w) s.pop_back(); return s + "..."; }
static std::vector<str> wrapText(Face& f, const str& s, int w) { std::vector<str> o; for (auto& para : split(swapAll(s, "\n", "\n "), '\n')) { str l; for (auto& k : split(para, ' ')) { str t = l.empty() ? k : l + " " + k; if (textW(f, t) > w && !l.empty()) { o.push_back(l); l = k; } else l = t; } o.push_back(l); } return o; }

// ------------------------------------------------------------------ gifs
struct Pic { Recipe r; int w = 0, h = 0; str alt; std::shared_ptr<Gif> g; bool queued = false; };
typedef std::shared_ptr<Pic> PicP;
static struct Pool {
    std::mutex m; std::condition_variable cv; std::vector<PicP> jobs; std::vector<std::thread> th; bool quit = false; int busy = 0; std::map<u64, PicP> all;
    void start(int n) { quit = false; for (int i = 0; i < n; i++) th.emplace_back([this] { SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST); for (;;) { PicP p; { std::unique_lock<std::mutex> l(m); cv.wait(l, [this] { return quit || !jobs.empty(); }); if (quit) return; p = jobs.back(); jobs.pop_back(); busy++; } auto g = std::make_shared<Gif>(makeGif(p->r, 0)); { std::lock_guard<std::mutex> l(m); p->g = g; p->queued = false; busy--; } } }); }
    void stop() { { std::lock_guard<std::mutex> l(m); quit = true; } cv.notify_all(); for (auto& t : th) t.join(); th.clear(); }
    PicP get(const Recipe& r) {
        u64 k = hashStr(r.text + "|" + r.text2); for (int v : r.v) k = (k ^ (u64)(v + 7)) * 1099511628211ull; k ^= k >> 31; std::lock_guard<std::mutex> l(m); auto& q = all[k]; if (!q) { q = std::make_shared<Pic>(); q->r = r; Size s = recipeSize(r); q->w = s.w; q->h = s.h; } PicP o = q; if (!o->g && !o->queued) { o->queued = true; jobs.push_back(o); cv.notify_one(); }
        if (all.size() > 700) for (auto it = all.begin(); it != all.end() && all.size() > 450;) if (it->second.use_count() == 1) it = all.erase(it); else ++it; return o;
    }
    void hurry(const std::vector<PicP>& v) {   // a new page: its pictures first, top ones soonest, and forget the ones nobody looks at any more
        std::lock_guard<std::mutex> l(m); std::vector<PicP> keep; for (auto& j : jobs) { if (std::find(v.begin(), v.end(), j) != v.end()) continue; if (j.use_count() > 2) keep.push_back(j); else j->queued = false; }
        for (size_t i = v.size(); i-- > 0;) { const PicP& p = v[i]; if (p->g || (p->queued && std::find(jobs.begin(), jobs.end(), p) == jobs.end()) || std::find(keep.begin(), keep.end(), p) != keep.end()) continue; p->queued = true; keep.push_back(p); } jobs = keep; cv.notify_all();
    }
    std::shared_ptr<Gif> ready(const PicP& p) { std::lock_guard<std::mutex> l(m); return p->g; }
    void wait() { for (;;) { { std::lock_guard<std::mutex> l(m); if (jobs.empty() && !busy) return; } Sleep(5); } }
} POOL;
static int frameOf(const Gif& g, double ms) { return g.fr.size() < 2 ? 0 : (int)(fmod(ms, g.delay * 10.0 * g.fr.size()) / (g.delay * 10.0)) % (int)g.fr.size(); }
static void blit(const Gif& g, int fr, int x, int y, int rows = 1 << 20, bool flip = false) {
    const auto& f = g.fr[fr]; Box b = meet({ x, y, g.w, std::min(g.h, rows) }, SF->c); for (int j = b.y; j < b.y + b.h; j++) { const u8* s = &f[(size_t)(j - y) * g.w]; u32* d = SF->p + (size_t)j * SF->w; for (int i = b.x; i < b.x + b.w; i++) { int k = s[flip ? g.w - 1 - (i - x) : i - x]; if (k != g.trans && k < (int)g.pal.size()) d[i] = g.pal[k]; } }
}
static void blitTo(const Gif& g, int fr, int x, int y, int w, int h, bool flip = false) {
    const auto& f = g.fr[fr]; Box b = meet({ x, y, w, h }, SF->c); for (int j = b.y; j < b.y + b.h; j++) { const u8* s = &f[(size_t)((j - y) * g.h / h) * g.w]; for (int i = b.x; i < b.x + b.w; i++) { int q = (i - x) * g.w / w, k = s[flip ? g.w - 1 - q : q]; if (k != g.trans && k < (int)g.pal.size()) SF->p[(size_t)j * SF->w + i] = g.pal[k]; } }
}
static void tileGif(const Gif& g, int fr, Box a, int ox, int oy) { ClipTo c(a); int x0 = a.x - imod(ox, g.w), y0 = a.y - imod(oy, g.h); for (int y = y0; y < a.y + a.h; y += g.h) for (int x = x0; x < a.x + a.w; x += g.w) blit(g, fr, x, y); }

struct Roll { int kind = KD_ICON, trend = -1, motif = -1, motif2 = -1, size = -1, layout = -1, bg = -1, solid = -1, pal = -1; str text, text2; bool own = false, plain = false; };   // plain: a picture of the motif that anybody can recognize
static PicP rollPic(Rng& g, const Roll& o) {
    RollOpts q; std::fill(q.kinds.begin(), q.kinds.end(), (u8)0); q.kinds[o.kind] = 1; q.mode = kindMode(o.kind); if (o.trend >= 0 && (o.trend >= NWEB) == (q.mode == 1)) { std::fill(q.trends.begin(), q.trends.end(), (u8)0); q.trends[o.trend] = 1; } if (!o.text.empty()) q.words = { upper(o.text) };
    Recipe r = rollRecipe(q, g); if (!o.text2.empty()) r.text2 = upper(o.text2); if (o.size >= 0) r[R_SIZE] = std::min(o.size, fieldCount(r, R_SIZE) - 1); if (o.layout >= 0) r[R_LAYOUT] = std::min(o.layout, fieldCount(r, R_LAYOUT) - 1); if (o.bg >= 0) r[R_BG] = o.bg;
    if (o.motif >= 0 && !fanKind(r)) { r[R_MOTIF] = o.motif; if (o.motif2 >= 0) r[R_MOTIF2] = o.motif2; if (o.kind == KD_ICON3D) r[R_SOLID] = SH_MOTIF; if (o.kind == KD_FACE) { r[R_RENDER] = RN_MOTIF; } if (g.ch(.75f) || o.own) r[R_TINT] = TM_OWN; }
    if (o.pal >= 0) r[R_PAL] = o.pal; if (o.plain) { r[R_LOOK] = F_CLIP; r[R_PIX] = 0; if (r[R_PALM] != PM_WEB) r[R_PALM] = PM_ADAPT; r[R_COLORS] = std::max(r[R_COLORS], at(COLORS, 32)); }
    if (o.solid >= 0) r[R_SOLID] = o.solid; for (int k = 0; k < R_N; k++) r[k] = clampv(r[k], 0, fieldCount(r, k) - 1); return POOL.get(r);
}
static int trendId(const char* n) { for (int i = 0; i < NWEB; i++) if (TR[i].name == n) return i; return 0; }
// a plain little clipart for icons and game sprites: no style, no surprises
static PicP iconPic(const char* motif, int px = 48, int frames = 8, bool spin = false) {
    static std::map<std::pair<str, int>, PicP> had; PicP& hit = had[{ motif, px * 256 + frames * 2 + spin }]; if (hit) return hit;
    Recipe r; r[R_KIND] = KD_ICON; const auto& z = kindSizes(KD_ICON); for (int i = 0; i < (int)z.size(); i++) if (z[i].w == px) r[R_SIZE] = i; int m = motifId(motif); r[R_TREND] = trendId("win95"); r[R_PAL] = TR[r[R_TREND]].pal0; r[R_MOTIF] = r[R_MOTIF2] = std::max(0, m); r[R_FRAMES] = at(FRAMES, frames); r[R_DELAY] = at(DELAYS, 12); r[R_COLORS] = at(COLORS, 64); r[R_SEED] = 5; if (spin) { r[R_KIND] = KD_ICON3D; r[R_SIZE] = 3; r[R_SOLID] = SH_MOTIF; } return hit = POOL.get(r);
}
static void drawPic(const PicP& p, int x, int y, double ms, bool moving = true) { if (!p) return; auto g = POOL.ready(p); if (g) blit(*g, moving ? frameOf(*g, ms) : 0, x, y); }
// the big icons on the desktop and in folders: 32 x 32 dots in 16 colors, shown twice as big
static const int ICO = 64;
static PicP smallPic(const char* motif) { static std::map<str, PicP> had; PicP& hit = had[motif]; if (hit) return hit; Recipe r = iconPic(motif, 32)->r; r[R_COLORS] = at(COLORS, 16); return hit = POOL.get(r); }
static u32 vga(u32 c, bool odd) { static const u32 P[] = { IK, IW, IS, ID, IR, IM, IY, IO, IG, IE, IB, IN9, IC, IT, IP, IU }; int best = 0, bd = 1 << 30, r = (int)(c >> 16 & 255), g = (int)(c >> 8 & 255), b = (int)(c & 255), o = odd ? 22 : -22; r += o; g += o; b += o; for (int i = 0; i < 16; i++) { const int x = r - (int)(P[i] >> 16 & 255), y = g - (int)(P[i] >> 8 & 255), z = b - (int)(P[i] & 255), d = 3 * x * x + 4 * y * y + 2 * z * z; if (d < bd) { bd = d; best = i; } } return P[best]; }
static void drawIco(const char* name, int x, int y, int k = 2, bool sel = false) { put98(ico98(name), 32, x, y, k, sel); }
// a program somebody made at home: a window with its picture in it, squeezed into the 16 colors
static void exeIco(const char* motif, int x, int y, int k, bool sel) {
    static std::map<str, std::vector<u32>> had; auto& v = had[motif]; if (v.empty()) {
        auto g = POOL.ready(smallPic(motif)); Pen98 p; win98(p, 2, 3, 27, 25); if (!g) { put98(p.out, 32, x, y, k, sel); return; }
        const auto& f = g->fr[0]; for (int j = 0; j < 16; j++) for (int i = 0; i < 16; i++) { int n = 0, r = 0, q = 0, b = 0; for (int e = 0; e < 4; e++) { const int c = f[(size_t)(j * 2 + (e >> 1)) * g->w + i * 2 + (e & 1)]; if (c == g->trans || c >= (int)g->pal.size()) continue; n++; r += g->pal[c] >> 16 & 255; q += g->pal[c] >> 8 & 255; b += g->pal[c] & 255; } if (n > 1) p.px(7 + i, 10 + j, vga((u32)(r / n) << 16 | (u32)(q / n) << 8 | (u32)(b / n), (i + j) & 1)); } p.flat(); v.assign(p.out, p.out + 1024); }
    put98(v.data(), 32, x, y, k, sel);
}
