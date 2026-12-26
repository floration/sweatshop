// ggcrop: open videos, put them in order, set the start and end frame of each, export them as one without re-encoding.
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "media.h"
#include "decode.h"
#include "encode.h"
#include <shellapi.h>
#include <commdlg.h>
#include <windowsx.h>
#include <cstdio>

static const unsigned char kFont[] = {
#include "font_nokia.inc"
};

enum { WM_PIC = WM_APP + 1, WM_LOADED, WM_SAVED };
enum { cBack = 0x191919, cStrip = 0x2c2c2c, cSel = 0x77746b, cInk = 0xe9e5da, cDim = 0x8d8a82, cRed = 0xd23b2f, cBtn = 0x3a3a38, cBtnHot = 0x4b4a47 };
enum { kSlot = 118, kGap = 4, kThumb = 27 };    // blocks never change size: 10 of them, the + and the margins are exactly 1280 wide
enum { hPlayhead, hStart, hEnd, hPlay, hExport, hPan, hDiscord, hAdd, hScroll, hClip = 100, hRemove = 100000 };    // what the mouse is on

static std::wstring fileOf(const std::wstring& p) { return p.substr(p.find_last_of(L"\\/") + 1); }

// one block on the strip
struct Clip {
    std::shared_ptr<Movie> m; int S = 0, E = 0, cur = 0; double v0 = 0, v1 = 1; std::vector<int> keys;
    std::shared_ptr<Pic> thumb; int thumbAt = -1;       // a small picture of the start frame
};

// area average, for the small pictures
static std::shared_ptr<Pic> shrink(const Pic& p, int h) {
    auto q = std::make_shared<Pic>(); q->h = std::min(h, p.h); q->w = std::max(1, (int)((double)p.w * q->h / p.h + .5)); q->px.resize((size_t)q->w * q->h);
    for (int y = 0; y < q->h; y++) for (int x = 0; x < q->w; x++) {
        int x0 = (int)((int64_t)x * p.w / q->w), x1 = std::max(x0 + 1, (int)((int64_t)(x + 1) * p.w / q->w)), y0 = (int)((int64_t)y * p.h / q->h), y1 = std::max(y0 + 1, (int)((int64_t)(y + 1) * p.h / q->h)); uint32_t r = 0, g = 0, b = 0, n = (x1 - x0) * (y1 - y0);
        for (int j = y0; j < y1; j++) for (int i = x0; i < x1; i++) { uint32_t c = p.px[(size_t)j * p.w + i]; r += c >> 16 & 255; g += c >> 8 & 255; b += c & 255; }
        q->px[(size_t)y * q->w + x] = r / n << 16 | g / n << 8 | b / n;
    }
    return q;
}
static std::shared_ptr<Pic> grab(const Movie& m, int f, int h) {
    for (int gpu = 0; gpu < 2; gpu++) {
        VideoDec d(m); if (!d.open(gpu != 0)) continue; int want = m.vt().vis0 + f; d.next = keyFor(m.vt(), want); double w, hh; shownSize(m.vt(), w, hh);
        Ref<IMFSample> s; int r, g; while ((g = d.step(s, r)) == 0 || (g == 1 && r < want)) {}
        if (g != 1) continue; auto p = std::make_shared<Pic>(); if (samplePic(s.p, d.d.type.p, std::max(1, (int)(w * h / hh + .5)), h, turns(m.vt()), *p)) return p;
    }
    return 0;
}

struct App {
    HWND wnd = 0; int W = 1280, H = 720, sc = 1; bool mute = false;
    HDC dc = 0; HBITMAP bmp = 0, oldBmp = 0; uint32_t* bits = 0; int bw = 0, bh = 0;
    HFONT font[2] = {}; int adv[2][128] = {};
    std::vector<Clip> clips; int act = -1;      // act: the selected one. Its values live in the members below, stash() puts them back
    std::shared_ptr<Movie> m; std::unique_ptr<Player> pl, ahead; int aheadFor = -1;     // ahead: the next clip, made ready while this one plays
    struct Job { std::wstring path; int at; bool show; }; std::deque<Job> jobs; std::vector<Clip> fresh; std::wstring loadErr;
    std::thread loader, saver; bool busyLoad = false, saving = false;
    std::atomic<int> permille{ 0 }, pass{ 0 }; bool discord = false, encodes = false; FitInfo fit_; int64_t limit = kDiscordLimit; std::atomic<bool> cancel{ false }; bool saveOk = false; std::wstring outPath, saveErr, why, savingWhy;
    int cur = 0, S = 0, E = 0, sel = 0;     // sel: what the arrow keys move. 0 playhead, 1 start, 2 end
    double v0 = 0, v1 = 1;                  // visible part of the timeline, in frames
    int drag = -1, hot = -1, pressX = 0, grabX = 0, floatX = 0; bool moving = false; double panAt = 0; std::wstring note; bool bad = false;
    int scroll = 0, dragX = 0, clip0 = 0, clip1 = 1 << 30;      // scroll: how far the strip is moved, in pixels. clip0, clip1: nothing is drawn left or right of these
    RECT rView{}, rStrip{}, rBar{}, rAdd{}, rLine{}, rPlay{}, rExport{}, rDiscord{};

    // ---- text, one pixel = one or two screen pixels, never smoothed
    void fonts() {
        static bool added = false; if (!added) { DWORD n; AddFontMemResourceEx((void*)kFont, sizeof kFont, 0, &n); added = true; }
        for (int f = 0; f < 2; f++) {
            if (font[f]) DeleteObject(font[f]);
            font[f] = CreateFontW(-8 * sc * (f + 1), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_ONLY_PRECIS, 0, NONANTIALIASED_QUALITY, 0, L"Nokia Cellphone FC");
            HDC d = CreateCompatibleDC(0); SelectObject(d, font[f]); MAT2 id = { {0,1},{0,0},{0,0},{0,1} };
            for (int c = 32; c < 127; c++) { GLYPHMETRICS g = {}; GetGlyphOutlineW(d, c, GGO_METRICS, &g, 0, 0, &id); adv[f][c] = c == 32 ? g.gmCellIncX : std::max<int>(g.gmCellIncX, g.gmptGlyphOrigin.x + g.gmBlackBoxX + sc * (f + 1)); }
            DeleteDC(d);
        }
    }
    int charW(int f, wchar_t c) { if (c < 127) return adv[f][c]; SelectObject(dc, font[f]); SIZE s; GetTextExtentPoint32W(dc, &c, 1, &s); return s.cx; }
    int textW(int f, const std::wstring& s) { int w = 0; for (wchar_t c : s) w += charW(f, c); return w; }
    void text(int f, int x, int y, const std::wstring& s, uint32_t c) {
        y += 3 * sc;    // the letters sit high in their line
        SelectObject(dc, font[f]); SetBkMode(dc, TRANSPARENT); SetTextColor(dc, RGB(c >> 16, c >> 8 & 255, c & 255));
        for (wchar_t ch : s) { TextOutW(dc, x, y, &ch, 1); x += charW(f, ch); }
        GdiFlush();
    }
    std::wstring fit(int f, std::wstring s, int w) { if (textW(f, s) <= w) return s; while (!s.empty() && textW(f, s + L"...") > w) s.pop_back(); return s + L"..."; }
    void rect(int x0, int y0, int x1, int y1, uint32_t c) {
        x0 = std::max(std::max(0, clip0), x0); y0 = std::max(0, y0); x1 = std::min(std::min(bw, clip1), x1); y1 = std::min(bh, y1);
        for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) bits[(size_t)y * bw + x] = c;
    }
    void picture(const Pic& p, int x, int y, int w, int h) {
        BITMAPINFO bi = {}; bi.bmiHeader = { sizeof(BITMAPINFOHEADER), p.w, -p.h, 1, 32, BI_RGB };
        StretchDIBits(dc, x, y, w, h, 0, 0, p.w, p.h, p.px.data(), &bi, DIB_RGB_COLORS, SRCCOPY); GdiFlush();
    }

    void clipTo(int a, int b) { clip0 = a; clip1 = b; SelectClipRgn(dc, 0); if (b < 1 << 30) IntersectClipRect(dc, a, 0, b, bh); }

    // ---- layout
    void layout() {
        int g = 16 * sc;
        rView = { 0, 0, W, H - 216 * sc };
        rAdd = { W - g - 28 * sc, H - 204 * sc, W - g, H - 144 * sc };
        rStrip = { g, rAdd.top, rAdd.left - kGap * sc, rAdd.bottom };
        rBar = { g, H - 139 * sc, W - g, H - 131 * sc }; scrollTo(scroll);
        rLine = { g, H - 100 * sc, W - g, H - 60 * sc };
        int by = H - 44 * sc, bh2 = 28 * sc;
        rPlay = { g, by, g + 64 * sc, by + bh2 };
        rExport = { W - g - 96 * sc, by, W - g, by + bh2 };
        rDiscord = { rExport.left - 8 * sc - 136 * sc, by, rExport.left - 8 * sc, by + bh2 };
        if (bw != W || bh != H) {
            if (bmp) { SelectObject(dc, oldBmp); DeleteObject(bmp); }
            if (!dc) dc = CreateCompatibleDC(0);
            BITMAPINFO bi = {}; bi.bmiHeader = { sizeof(BITMAPINFOHEADER), W, -H, 1, 32, BI_RGB };
            bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, (void**)&bits, 0, 0); oldBmp = (HBITMAP)SelectObject(dc, bmp); bw = W; bh = H;
            SetStretchBltMode(dc, COLORONCOLOR);
        }
        for (Player* p : { pl.get(), ahead.get() }) if (p) { RECT r = picRect(*p->m); p->view(r.right - r.left, r.bottom - r.top); }
    }
    RECT picRect(const Movie& m) {
        double w, h; shownSize(m.vt(), w, h); int vw = rView.right, vh = rView.bottom;
        double k = std::min(vw / w, vh / h); int pw = std::max(2, (int)(w * k + .5)), ph = std::max(2, (int)(h * k + .5));
        int x = (vw - pw) / 2, y = (vh - ph) / 2; return { x, y, x + pw, y + ph };
    }
    int xOf(double f) { return rLine.left + (int)floor((f - v0) / (v1 - v0) * (rLine.right - rLine.left) + .5); }
    double fOf(int x) { return v0 + (double)(x - rLine.left) / (rLine.right - rLine.left) * (v1 - v0); }
    // every block on the strip is equally wide, however long its clip is and however many there are
    int pitch() { return (kSlot + kGap) * sc; }
    RECT blockRect(int i) { int x = rStrip.left + i * pitch() - scroll; return { x, rStrip.top, x + kSlot * sc, rStrip.bottom }; }
    int stripW() { return (int)clips.size() * pitch() - kGap * sc; }
    int maxScroll() { return std::max<int>(0, stripW() - (rStrip.right - rStrip.left)); }
    void scrollTo(int s) { scroll = std::max(0, std::min(maxScroll(), s)); }
    void reveal(int i) { RECT r = blockRect(i); if (r.left < rStrip.left) scrollTo(scroll + r.left - rStrip.left); else if (r.right > rStrip.right) scrollTo(scroll + r.right - rStrip.right); }
    RECT thumbRect() { int w = rBar.right - rBar.left, t = std::max(24 * sc, MulDiv(w, rStrip.right - rStrip.left, std::max(1, stripW()))), x = rBar.left + MulDiv(w - t, scroll, std::max(1, maxScroll())); return { x, rBar.top, x + t, rBar.bottom }; }
    RECT crossRect(const RECT& b) { return { b.right - 16 * sc, b.top, b.right, b.top + 16 * sc }; }

    static std::wstring clock(double s) {
        int64_t ms = llround(s * 1000); if (ms < 0) ms = 0; wchar_t b[64];
        if (ms >= 3600000) swprintf(b, 64, L"%d:%02d:%02d.%03d", (int)(ms / 3600000), (int)(ms / 60000 % 60), (int)(ms / 1000 % 60), (int)(ms % 1000));
        else swprintf(b, 64, L"%02d:%02d.%03d", (int)(ms / 60000), (int)(ms / 1000 % 60), (int)(ms % 1000));
        return b;
    }

    void button(const RECT& r, const std::wstring& s, bool h, bool on) {
        rect(r.left, r.top, r.right, r.bottom, h && on ? cBtnHot : cBtn);
        text(0, (r.left + r.right - textW(0, s)) / 2, (r.top + r.bottom) / 2 - 7 * sc, s, on ? cInk : cDim);
    }
    void block(int i, RECT r) {
        if (r.right <= rStrip.left || r.left >= rStrip.right) return;
        const Clip& c = clips[i]; int bar = 7 * sc, pad = 4 * sc; bool on = i == act;
        rect(r.left, r.top, r.right, r.bottom, on ? cInk : hot == hClip + i || hot == hRemove + i ? cBtnHot : cBtn);
        if (on) rect(r.left + 2 * sc, r.top + 2 * sc, r.right - 2 * sc, r.bottom - 2 * sc, cBtnHot);
        // name, below it the start frame and the length
        int th = kThumb * sc, tx = r.left + pad, right = r.right - pad, ty = r.top + 19 * sc; bool cross = !moving && (hot == hRemove + i || hot == hClip + i);
        text(0, tx, r.top + 3 * sc, fit(0, fileOf(c.m->path), right - tx - (cross ? 14 * sc : 0)), on ? cInk : cDim);
        if (c.thumb) {
            int tw = std::max(1, (int)((double)c.thumb->w * th / c.thumb->h + .5)), lim = 48 * sc, y = ty, h = th;
            if (tw > lim) { h = std::max(1, th * lim / tw); tw = lim; y += (th - h) / 2; }
            picture(*c.thumb, tx, y, tw, h);
        }
        std::wstring len = clock(c.m->endTime(c.E) - c.m->timeOf(c.S)); if (textW(0, len) > right - tx - 50 * sc) len.resize(len.size() - 4);       // hours: no room for milliseconds
        text(0, right - textW(0, len), ty + 7 * sc, len, on ? cInk : cDim);
        // the whole video as a bar, the part that is kept is bright
        int x0 = r.left + pad, n = c.m->frames(), y0 = r.bottom - pad - bar; double k = (double)(right - x0) / n;
        if (right > x0) { rect(x0, y0, right, y0 + bar, cBack); int a = x0 + (int)(c.S * k), b = x0 + (int)ceil((c.E + 1) * k); if (b - a < 2 * sc) { a = std::min(a, right - 2 * sc); b = a + 2 * sc; } rect(a, y0, b, y0 + bar, on ? cInk : cDim); }
        if (cross) { RECT q = crossRect(r); rect(q.left, q.top, q.right, q.bottom, hot == hRemove + i ? cRed : cBack); int s = 6 * sc; for (int j = 0; j < s; j += sc) { int x = q.left + 5 * sc, y = q.top + 5 * sc; rect(x + j, y + j, x + j + sc, y + j + sc, cInk); rect(x + s - sc - j, y + j, x + s - j, y + j + sc, cInk); } }
    }
    void render() {
        GdiFlush(); rect(0, 0, W, H, cBack); stash();
        if (!m) {
            std::wstring s = busyLoad ? L"Reading..." : !note.empty() ? note : L"Drop videos here";
            text(1, (W - textW(1, s)) / 2 > 0 && textW(1, s) < W ? (W - textW(1, s)) / 2 : 16 * sc, H / 2 - 14 * sc, textW(1, s) < W ? s : fit(1, s, W - 32 * sc), bad ? cRed : cInk);
            if (!busyLoad) { s = bad ? L"Drop another video or click to pick one" : L"or click to pick some. mp4, mov, m4v, mkv, webm"; text(0, (W - textW(0, s)) / 2, H / 2 + 20 * sc, s, cDim); }
            return;
        }
        rect(0, 0, rView.right, rView.bottom, 0x000000);
        RECT r = picRect(*m); auto p = pl->pic(); if (!p) p = clips[act].thumb;     // the small one until the first real one is there
        if (p) picture(*p, r.left, r.top, r.right - r.left, r.bottom - r.top);
        if (pl->dead) { std::wstring s = L"Windows has no decoder for this video, so no picture. Cutting still works."; rect(0, 0, rView.right, 24 * sc, cBack); text(0, 16 * sc, 5 * sc, fit(0, s, W - 32 * sc), cInk); }

        // the clips in their order
        clipTo(rStrip.left, rStrip.right);
        for (int i = 0; i < (int)clips.size(); i++) if (!(moving && i == act)) block(i, blockRect(i)); else { RECT q = blockRect(i); rect(q.left, q.top, q.right, q.bottom, cStrip); }
        if (moving) { RECT q = blockRect(act); int w = q.right - q.left; q.left = std::max<int>(rStrip.left, std::min<int>(rStrip.right - w, floatX)); q.right = q.left + w; block(act, q); }
        clipTo(0, 1 << 30);
        if (maxScroll()) { RECT q = thumbRect(); rect(rBar.left, rBar.top, rBar.right, rBar.bottom, cStrip); rect(q.left, q.top, q.right, q.bottom, drag == hScroll || hot == hScroll ? cInk : cSel); }
        rect(rAdd.left, rAdd.top, rAdd.right, rAdd.bottom, hot == hAdd ? cBtnHot : cBtn);
        { int x = (rAdd.left + rAdd.right) / 2, y = (rAdd.top + rAdd.bottom) / 2, a = 5 * sc; if (busyLoad) for (int i = -1; i < 2; i++) rect(x + i * 5 * sc - sc, y - sc, x + i * 5 * sc + sc, y + sc, cInk); else { rect(x - a, y - sc, x + a, y + sc, cInk); rect(x - sc, y - a, x + sc, y + a, cInk); } }

        // times
        int ty = H - 124 * sc; wchar_t b[96];
        auto stamp = [&](int f) { swprintf(b, 96, L"%ls  f%d", clock(m->timeOf(f)).c_str(), f); return std::wstring(b); };
        std::wstring a = L"Start " + stamp(S), z = L"End " + stamp(E), c = stamp(cur);
        text(0, rLine.left, ty, a, sel == 1 ? cInk : cDim); text(0, rLine.right - textW(0, z), ty, z, sel == 2 ? cInk : cDim);
        if (textW(0, a) + textW(0, z) + textW(0, c) + 60 * sc < rLine.right - rLine.left) text(0, (W - textW(0, c)) / 2, ty, c, sel == 0 ? cInk : cDim);

        // timeline
        auto cx = [&](double f) { return std::max<int>(rLine.left, std::min<int>(rLine.right, xOf(f))); };
        rect(rLine.left, rLine.top, rLine.right, rLine.bottom, cStrip);
        rect(cx(S), rLine.top, cx(E + 1), rLine.bottom, cSel);
        double per = (rLine.right - rLine.left) / (v1 - v0);
        if (per >= 6 * sc) for (int f = (int)ceil(v0); f < v1; f++) rect(xOf(f), rLine.bottom - 8 * sc, xOf(f) + 1, rLine.bottom, cBack);
        {   // key frames: small marks along the top, once there is room for them
            auto a0 = std::lower_bound(keys.begin(), keys.end(), (int)ceil(v0)), a1 = std::lower_bound(keys.begin(), keys.end(), (int)ceil(v1));
            if ((a1 - a0) * 5 * sc < rLine.right - rLine.left) for (; a0 < a1; ++a0) rect(xOf(*a0), rLine.top, xOf(*a0) + sc, rLine.top + 7 * sc, cInk);
        }
        int hw = 6 * sc;
        if (S >= v0 - 1e-6 && S <= v1) { int x = xOf(S); rect(x - hw, rLine.top - 4 * sc, x, rLine.bottom + 4 * sc, sel == 1 || hot == hStart ? 0xffffff : cInk); }
        if (E + 1 >= v0 && E + 1 <= v1 + 1e-6) { int x = xOf(E + 1); rect(x, rLine.top - 4 * sc, x + hw, rLine.bottom + 4 * sc, sel == 2 || hot == hEnd ? 0xffffff : cInk); }
        if (cur + .5 >= v0 && cur + .5 <= v1) { int x = xOf(cur + .5); rect(x - sc, rLine.top - 4 * sc, x + sc, rLine.bottom + 4 * sc, cRed); }
        if (v1 - v0 < m->frames() - .5) {   // zoomed in: where we are in the whole file
            double k = (double)(rLine.right - rLine.left) / m->frames(); int y = rLine.bottom + 7 * sc;
            rect(rLine.left, y, rLine.right, y + 2 * sc, cStrip); rect(rLine.left + (int)(v0 * k), y, std::max(rLine.left + (int)(v0 * k) + 2 * sc, rLine.left + (int)(v1 * k)), y + 2 * sc, cDim);
        }

        button(rPlay, pl->playing ? L"Stop" : L"Play", hot == hPlay, true);
        for (int k = 0; k < 2; k++) {
            const RECT& q = k ? rDiscord : rExport;
            if (saving && discord == (k == 1)) {        // the button that was pressed turns into progress and Cancel
                rect(q.left, q.top, q.right, q.bottom, cBtn); rect(q.left, q.top, q.left + (q.right - q.left) * permille / 1000, q.bottom, cSel);
                std::wstring s = L"Cancel"; text(0, (q.left + q.right - textW(0, s)) / 2, q.top + 7 * sc, s, cInk);
            } else button(q, k ? L"Export to 20 MB" : L"Export", hot == (k ? hDiscord : hExport), !saving);
        }
        int x = rPlay.right + 16 * sc, y = rPlay.top + 7 * sc; double sum = 0; int nf = 0; for (auto& c : clips) { sum += c.m->endTime(c.E) - c.m->timeOf(c.S); nf += c.E - c.S + 1; }
        std::wstring len = (clips.size() > 1 ? L"Total " : L"Length ") + clock(sum); swprintf(b, 96, L"  %d frame%ls", nf, nf == 1 ? L"" : L"s"); len += b;
        std::wstring say = note; if (saving && encodes) { if (pass < 2) say = L"Encoding"; else { swprintf(b, 96, L"Fitting the size, pass %d", (int)pass); say = b; } }
        if (say.empty() && !why.empty()) say = L"Export will re-encode: " + why;
        int end = rDiscord.left - 16 * sc, nx = x + textW(0, len) + 24 * sc;
        if (!say.empty() && nx + textW(0, say) > end) nx = x; else text(0, x, y, fit(0, len, end - x), cInk);     // no room for both: the news wins
        if (!say.empty()) text(0, nx, y, fit(0, say, end - nx), bad ? cRed : cDim);
    }
    void redraw() { InvalidateRect(wnd, 0, 0); }

    // ---- clips
    void stash() { if (act < 0) return; Clip& c = clips[act]; c.S = S; c.E = E; c.cur = cur; c.v0 = v0; c.v1 = v1; }
    std::unique_ptr<Player> player(int i, int f) { std::unique_ptr<Player> p(new Player(clips[i].m, wnd, mute)); RECT r = picRect(*clips[i].m); p->view(r.right - r.left, r.bottom - r.top); p->show(f); return p; }
    void select(int i) {
        if (i == act) return;
        halt(); stash(); bool same = act >= 0 && m == clips[i].m; act = i; Clip& c = clips[i]; m = c.m; S = c.S; E = c.E; cur = c.cur; v0 = c.v0; v1 = c.v1; keys = c.keys; sel = 0;
        if (aheadFor == i && ahead) pl = std::move(ahead); else if (!same || !pl) { pl.reset(); pl = player(i, cur); }
        ahead.reset(); aheadFor = -1; reveal(i); pl->show(cur); SetWindowTextW(wnd, (fileOf(m->path) + L" - ggcrop").c_str()); redraw();
    }
    // the order, the number or a start changed
    void changed() { scrollTo(scroll); ahead.reset(); aheadFor = -1; stash(); why.clear(); if (clips.size() > 1 && canJoin(refs(clips), why)) why.clear(); redraw(); }
    static Clips refs(const std::vector<Clip>& c) { Clips r; for (auto& q : c) r.push_back({ q.m.get(), q.S, q.E }); return r; }
    void remove(int i) {
        if (i < 0 || i >= (int)clips.size()) return;
        stash(); drag = -1; moving = false; hot = -1; note.clear(); bad = false; int next = i < act ? act - 1 : act; bool was = i == act; if (was) { halt(); act = -1; } else act = next;
        clips.erase(clips.begin() + i); aheadFor = -1;
        if (was) { if (clips.empty()) clear(); else select(std::min(i, (int)clips.size() - 1)); }
        changed();
    }
    void clear() { act = -1; scroll = 0; clips.clear(); pl.reset(); ahead.reset(); aheadFor = -1; m.reset(); drag = hot = -1; moving = false; note.clear(); why.clear(); bad = false; SetWindowTextW(wnd, L"ggcrop"); redraw(); }
    // at: place on the strip, -1 = the end
    void open(const std::wstring& p, int at = -1) { if (!busyLoad) { note.clear(); bad = false; } jobs.push_back({ p, at, m != 0 }); load(); }
    void open(std::vector<std::wstring> v, int at = -1) {
        std::sort(v.begin(), v.end(), [](const std::wstring& a, const std::wstring& b) { return CompareStringEx(LOCALE_NAME_USER_DEFAULT, LINGUISTIC_IGNORECASE | SORT_DIGITSASNUMBERS, a.c_str(), -1, b.c_str(), -1, 0, 0, 0) == CSTR_LESS_THAN; });
        for (auto& p : v) open(p, at);
    }
    void load() {
        if (busyLoad || jobs.empty()) return;
        busyLoad = true; fresh.clear(); loadErr.clear(); std::wstring p = jobs.front().path; int th = kThumb * sc;
        loader = std::thread([this, p, th] {
            CoInitializeEx(0, COINIT_MULTITHREADED); auto v = std::make_shared<Movie>();
            try {
                if (!openMovie(*v, p)) { loadErr = v->err.empty() ? L"Can't read this file." : v->err; }
                else {
                    std::vector<int> keys; for (int i = 0; i < v->frames(); i++) if (v->frame(i).key) keys.push_back(i);
                    auto parts = v->parts; if (parts.size() < 2) parts = { { 0, v->frames() - 1 } };       // a file joined before comes apart again
                    for (auto& q : parts) { Clip c; c.m = v; c.S = c.cur = q.first; c.E = q.second; c.v1 = v->frames(); c.keys = keys; c.thumb = grab(*v, c.S, th); c.thumbAt = c.S; fresh.push_back(c); }
                }
            } catch (...) { fresh.clear(); loadErr = L"This file is damaged."; }
            CoUninitialize(); PostMessageW(wnd, WM_LOADED, 0, 0); });
        redraw();
    }
    void loaded() {
        loader.join(); busyLoad = false; Job j = jobs.front(); jobs.pop_front();
        if (!loadErr.empty()) { note = m || !jobs.empty() ? fileOf(j.path) + L": " + loadErr : loadErr; bad = true; }
        else {
            stash(); int at = j.at < 0 ? (int)clips.size() : std::min(j.at, (int)clips.size()), n = (int)fresh.size();
            clips.insert(clips.begin() + at, fresh.begin(), fresh.end()); if (act >= at) act += n; if (act < 0) select(at);
            for (auto& q : jobs) if (q.at >= at) q.at += n;
            if (j.show && !moving) reveal(at + n - 1);      // added to what was there: bring it into sight
            changed();
        }
        fresh.clear(); load(); redraw();
    }
    void pick() {
        std::vector<wchar_t> f(65536); OPENFILENAMEW o = { sizeof o }; o.hwndOwner = wnd; o.lpstrFile = f.data(); o.nMaxFile = (DWORD)f.size(); o.Flags = OFN_FILEMUSTEXIST | OFN_HIDEREADONLY | OFN_NOCHANGEDIR | OFN_ALLOWMULTISELECT | OFN_EXPLORER;
        o.lpstrFilter = L"Video\0*.mp4;*.mov;*.m4v;*.mkv;*.webm\0All files\0*.*\0"; if (!GetOpenFileNameW(&o)) return;
        std::wstring dir = f.data(); std::vector<std::wstring> v; for (const wchar_t* q = f.data() + dir.size() + 1; *q; q += wcslen(q) + 1) v.push_back(dir + (dir.back() == L'\\' ? L"" : L"\\") + q);
        if (v.empty()) v.push_back(dir); open(v);
    }

    // ---- actions
    void halt() { if (pl && pl->playing) { pl->stop(); } }
    void go(int f, int what) {
        if (!m) return;
        halt(); f = std::max(0, std::min(m->frames() - 1, f)); int s0 = S;
        if (what == 1) S = f = std::min(f, E); if (what == 2) E = f = std::max(f, S);
        cur = f; sel = what; if (what && !busyLoad) { note.clear(); bad = false; }
        double at = what == 2 ? f + 1 : f, w = v1 - v0;     // keep it in sight
        if (drag < 0 && (at < v0 || at + (what != 2) > v1)) { v0 = at - w / 2; clampView(); }
        pl->show(cur); if (S != s0 && drag < 0) changed(); redraw();
    }
    void clampView() { double w = std::min<double>(v1 - v0, m->frames()); v0 = std::max(0.0, std::min(m->frames() - w, v0)); v1 = v0 + w; }
    void zoom(double k, int x) { double f = fOf(x), w = std::max(std::min(12.0, (double)m->frames()), std::min<double>(m->frames(), (v1 - v0) * k)), t = (f - v0) / (v1 - v0); v0 = f - t * w; v1 = v0 + w; clampView(); redraw(); }
    void togglePlay() {
        if (!m) return;
        if (pl->playing) { halt(); redraw(); return; }
        if (cur == E && act > 0 && act == (int)clips.size() - 1) { select(0); cur = S; }       // at the very end: start over
        else if (cur == E || cur == m->frames() - 1) cur = S <= E && cur == E ? S : 0;
        run();
    }
    void run() { int stop = cur <= E ? E : m->frames() - 1; playEnd = stop; sel = 0; pl->show(cur); pl->play(m->timeOf(cur), m->endTime(stop)); redraw(); }
    int playEnd = 0; std::vector<int> keys;
    void tick() {
        if (saving) redraw(); if (!pl) return;
        if (moving) { int e = 24 * sc, was = scroll; if (dragX < rStrip.left + e) scrollTo(scroll - 5 * sc); if (dragX > rStrip.right - e) scrollTo(scroll + 5 * sc); if (scroll != was) dragTo(dragX); }     // carried to an edge: the strip follows
        if (drag != hStart && clips[act].thumbAt != S) { auto p = pl->pic(); if (p && p->idx == S) { clips[act].thumb = shrink(*p, kThumb * sc); clips[act].thumbAt = S; redraw(); } }
        if (!pl->playing) return;
        double t = pl->now(); int f = std::min(m->frameAt(t), playEnd); bool on = playEnd == E && act + 1 < (int)clips.size();
        if (on && aheadFor != act + 1 && pl->until - t < 1.5) { aheadFor = act + 1; ahead = player(act + 1, clips[act + 1].S); }
        if (t >= pl->until) {
            halt(); f = playEnd; redraw();
            if (on) { cur = f; select(act + 1); cur = S; run(); return; }       // straight on into the next clip
        }
        if (f != cur) { cur = f; pl->show(f); if (cur >= v1 && drag < 0) { double w = v1 - v0; v0 = cur; v1 = v0 + w; clampView(); } redraw(); }
    }
    void save(bool forDiscord = false) {
        if (!m || saving) return;
        halt(); changed(); const std::wstring& src = clips[0].m->path; size_t sl = src.find_last_of(L"\\/"), dot = src.find_last_of(L'.');
        if (dot == std::wstring::npos || (sl != std::wstring::npos && dot < sl)) dot = src.size();
        discord = forDiscord; savingWhy = why; encodes = discord || !why.empty(); std::wstring base = src.substr(0, dot) + (discord ? L"_20mb" : L"_cut"), ext = encodes || clips[0].m->mkv || dot == src.size() ? L".mp4" : src.substr(dot);
        outPath = base + ext; for (int i = 2; GetFileAttributesW(outPath.c_str()) != INVALID_FILE_ATTRIBUTES; i++) outPath = base + std::to_wstring(i) + ext;
        saving = true; cancel = false; permille = 0; pass = 0; fit_ = FitInfo(); note.clear(); bad = false; saveErr.clear();
        saver = std::thread([this, list = clips] { CoInitializeEx(0, COINIT_MULTITHREADED); if (encodes) SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
            try { saveOk = encodes ? exportFit(refs(list), outPath, discord ? limit : 0, permille, pass, cancel, saveErr, fit_) : exportCut(refs(list), outPath, permille, cancel, saveErr); } catch (...) { saveOk = false; saveErr = L"Export failed."; }
            CoUninitialize(); PostMessageW(wnd, WM_SAVED, 0, 0); });
        redraw();
    }
    void saved() { saver.join(); saving = false; bad = !saveOk && !cancel; note = saveOk ? L"Saved " + fileOf(outPath) : saveErr;
        if (saveOk && discord) { wchar_t b[96]; bool mb = fit_.size >= 1000000; swprintf(b, 96, mb ? L", %.1f MB" : L", %.0f KB", mb ? ceil(fit_.size / 1e5) / 10 : ceil(fit_.size / 1e3)); note += b; }
        if (saveOk && encodes && !discord) note += L", re-encoded: " + savingWhy;
        if (saveOk && fit_.mutedAudio) note += L", sound missing: Windows can't decode it";
        redraw();
    }

    int hit(int x, int y) {
        POINT p = { x, y }; if (!m) return -1;
        if (PtInRect(&rPlay, p)) return hPlay; if (PtInRect(&rExport, p)) return hExport; if (PtInRect(&rDiscord, p)) return hDiscord; if (PtInRect(&rAdd, p)) return hAdd;
        if (maxScroll() && y >= rBar.top - 2 * sc && y < rBar.bottom + 2 * sc && x >= rBar.left && x < rBar.right) return hScroll;
        if (y >= rStrip.top && y < rStrip.bottom) { if (x < rStrip.left || x >= rStrip.right) return -1; for (int i = 0; i < (int)clips.size(); i++) { RECT b = blockRect(i), c = crossRect(b); if (PtInRect(&c, p)) return hRemove + i; if (PtInRect(&b, p)) return hClip + i; } return -1; }
        if (y >= rLine.top - 8 * sc && y < rLine.bottom + 8 * sc) {
            int a = abs(x - (xOf(S) - 3 * sc)), b = abs(x - (xOf(E + 1) + 3 * sc)), g = 8 * sc;
            if (a <= g && a <= b) return hStart; if (b <= g) return hEnd;
            if (x >= rLine.left - g && x <= rLine.right + g) return hPlayhead;
        }
        return -1;
    }
    void press(int x, int y) {
        int h = hit(x, y);
        if (h == hPlay) togglePlay(); else if (h == hAdd) pick(); else if (h >= hRemove) remove(h - hRemove);
        else if (h == hExport || h == hDiscord) { if (!saving) save(h == hDiscord); else if (discord == (h == hDiscord)) cancel = true; }
        else if (h == hScroll) { RECT t = thumbRect(); grabX = x >= t.left && x < t.right ? x - t.left : (t.right - t.left) / 2; SetCapture(wnd); drag = h; dragTo(x); }
        else if (h >= hClip) { select(h - hClip); reveal(act); SetCapture(wnd); drag = hClip; moving = false; pressX = x; grabX = x - blockRect(act).left; redraw(); }
        else if (h >= 0) { SetCapture(wnd); drag = h; if (h == hPlayhead) dragTo(x); else go(h == hStart ? S : E, h); }
    }
    void release() { int d = drag; drag = -1; if (moving) hot = -1; bool mv = moving; moving = false; if (mv) reveal(act); if (d == hStart || mv) changed(); redraw(); }
    void dragTo(int x) {
        dragX = x;
        if (drag == hScroll) { RECT t = thumbRect(); int room = rBar.right - rBar.left - (t.right - t.left); if (room > 0) scrollTo(MulDiv(x - grabX - rBar.left, maxScroll(), room)); redraw(); return; }
        if (drag == hClip) {        // carry the block; the others make room
            if (!moving && abs(x - pressX) < 5 * sc) return; if (clips.size() < 2) return;
            if (!moving) halt(); moving = true; floatX = std::max<int>(rStrip.left, std::min<int>(rStrip.right - kSlot * sc, x - grabX)); int to = std::max(0, std::min((int)clips.size() - 1, (floatX + kSlot * sc / 2 - (int)rStrip.left + scroll) / pitch()));
            if (to != act) { stash(); Clip c = clips[act]; clips.erase(clips.begin() + act); clips.insert(clips.begin() + to, c); act = to; aheadFor = -1; }
            redraw(); return;
        }
        if (drag == hPan) { double w = v1 - v0, f = fOf(x); v0 += panAt - f; v1 = v0 + w; clampView(); redraw(); return; }
        if (x < rLine.left || x > rLine.right) { double w = v1 - v0, by = w * .03; if (w < m->frames() - .5) { v0 += x < rLine.left ? -by : by; v1 = v0 + w; clampView(); } }
        double f = fOf(std::max<int>(rLine.left, std::min<int>(rLine.right, x)));
        if (drag == hPlayhead) go((int)floor(f), 0); if (drag == hStart) go((int)floor(f + .5), 1); if (drag == hEnd) go((int)floor(f + .5) - 1, 2);
    }
    void key(WPARAM k) {
        bool sh = GetKeyState(VK_SHIFT) < 0, ct = GetKeyState(VK_CONTROL) < 0; int st = sh ? 10 : 1;
        if (ct && k == 'O') { pick(); return; }
        if (!m || moving) return;
        int at = sel == 1 ? S : sel == 2 ? E : cur;
        switch (k) {
        case VK_LEFT: go(at - st, sel); break;
        case VK_RIGHT: go(at + st, sel); break;
        case VK_HOME: go(S, 0); break;
        case VK_END: go(E, 0); break;
        case VK_SPACE: togglePlay(); break;
        case 'I': { int c = cur; if (c > E) E = m->frames() - 1; go(c, 1); sel = 0; break; }
        case 'O': { int c = cur; if (c < S) S = 0; go(c, 2); sel = 0; changed(); break; }
        case VK_DELETE: remove(act); break;
        case VK_RETURN: save(); break;
        case VK_ESCAPE: if (saving) cancel = true; else { halt(); redraw(); } break;
        }
    }
    void dropped(HDROP d) {
        std::vector<std::wstring> v; UINT n = DragQueryFileW(d, 0xffffffff, 0, 0); for (UINT i = 0; i < n; i++) { std::wstring s(DragQueryFileW(d, i, 0, 0) + 1, 0); DragQueryFileW(d, i, &s[0], (UINT)s.size()); s.pop_back(); v.push_back(s); }
        POINT p; int at = -1; if (DragQueryPoint(d, &p) && m && p.y >= rStrip.top && p.y < rStrip.bottom) at = std::max(0, std::min((int)clips.size(), (int)floor((double)(p.x - rStrip.left + scroll) / pitch() + .5)));
        DragFinish(d); open(v, at);
    }
    LRESULT proc(UINT msg, WPARAM w, LPARAM l) {
        int x = GET_X_LPARAM(l), y = GET_Y_LPARAM(l);
        switch (msg) {
        case WM_SIZE: if (w != SIZE_MINIMIZED && LOWORD(l) && HIWORD(l)) { W = LOWORD(l); H = HIWORD(l); layout(); redraw(); } return 0;
        case WM_DPICHANGED: { sc = std::max(1, (HIWORD(w) + 48) / 96); fonts(); RECT* r = (RECT*)l; SetWindowPos(wnd, 0, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE); layout(); redraw(); return 0; }
        case WM_GETMINMAXINFO: ((MINMAXINFO*)l)->ptMinTrackSize = { 640 * sc, 480 * sc }; return 0;
        case WM_ERASEBKGND: return 1;
        case WM_PAINT: { PAINTSTRUCT ps; HDC d = BeginPaint(wnd, &ps); render(); BitBlt(d, 0, 0, W, H, dc, 0, 0, SRCCOPY); EndPaint(wnd, &ps); return 0; }
        case WM_LBUTTONDOWN: if (!m) { if (!busyLoad) pick(); } else press(x, y); return 0;
        case WM_MBUTTONDOWN: { int h = hit(x, y); if (h == hPlayhead || h == hStart || h == hEnd) { SetCapture(wnd); drag = hPan; panAt = fOf(x); } return 0; }
        case WM_MOUSEMOVE: if (drag >= 0) dragTo(x); else { TRACKMOUSEEVENT t = { sizeof t, TME_LEAVE, wnd, 0 }; TrackMouseEvent(&t); int h = hit(x, y); if (h != hot) { hot = h; redraw(); } } return 0;
        case WM_MOUSELEAVE: if (drag < 0 && hot >= 0) { hot = -1; redraw(); } return 0;
        case WM_LBUTTONUP: case WM_MBUTTONUP: if (drag >= 0) { release(); ReleaseCapture(); } return 0;
        case WM_CAPTURECHANGED: if (drag >= 0) release(); return 0;
        case WM_MOUSEWHEEL: if (m) { POINT p = { x, y }; ScreenToClient(wnd, &p); if (p.y >= rStrip.top && p.y < rBar.bottom + 2 * sc) { scrollTo(scroll - GET_WHEEL_DELTA_WPARAM(w) * pitch() / 120); redraw(); } else zoom(pow(0.8, GET_WHEEL_DELTA_WPARAM(w) / 120.0), std::max<int>(rLine.left, std::min<int>(rLine.right, p.x))); } return 0;
        case WM_KEYDOWN: key(w); return 0;
        case WM_DROPFILES: dropped((HDROP)w); return 0;
        case WM_TIMER: tick(); return 0;
        case WM_PIC: redraw(); return 0;
        case WM_LOADED: loaded(); return 0;
        case WM_SAVED: saved(); return 0;
        case WM_DESTROY: cancel = true; if (saver.joinable()) saver.join(); if (loader.joinable()) loader.join(); pl.reset(); ahead.reset(); PostQuitMessage(0); return 0;
        }
        return DefWindowProcW(wnd, msg, w, l);
    }
    static LRESULT CALLBACK wp(HWND h, UINT m, WPARAM w, LPARAM l) {
        App* a = (App*)GetWindowLongPtrW(h, GWLP_USERDATA);
        if (m == WM_NCCREATE) { a = (App*)((CREATESTRUCTW*)l)->lpCreateParams; a->wnd = h; SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)a); }
        return a ? a->proc(m, w, l) : DefWindowProcW(h, m, w, l);
    }
    bool create(bool visible) {
        HINSTANCE in = GetModuleHandleW(0); WNDCLASSEXW c = { sizeof c }; c.lpfnWndProc = wp; c.hInstance = in; c.lpszClassName = L"ggcrop"; c.hCursor = LoadCursorW(0, (LPCWSTR)IDC_ARROW); 
        auto icon = [&](int id, int m) { return (HICON)LoadImageW(in, MAKEINTRESOURCEW(id), IMAGE_ICON, GetSystemMetrics(m), GetSystemMetrics(m), 0); };
        c.hIcon = icon(1, SM_CXICON); c.hIconSm = icon(2, SM_CXSMICON); RegisterClassExW(&c);
        HDC d = GetDC(0); if (visible) sc = std::max(1, (GetDeviceCaps(d, LOGPIXELSX) + 48) / 96); ReleaseDC(0, d); fonts();
        RECT r = { 0, 0, 1280 * sc, 720 * sc }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, 0);
        CreateWindowExW(visible ? WS_EX_ACCEPTFILES : 0, L"ggcrop", L"ggcrop", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, 0, 0, in, this);
        if (!wnd) return false;
        GetClientRect(wnd, &r); W = r.right; H = r.bottom; layout(); SetTimer(wnd, 1, 8, 0);
        if (visible) ShowWindow(wnd, SW_SHOWDEFAULT);
        return true;
    }
};

#include "test.h"

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    typedef BOOL(WINAPI * Dpi)(HANDLE); HMODULE u = GetModuleHandleW(L"user32.dll");
    if (Dpi f = (Dpi)GetProcAddress(u, "SetProcessDpiAwarenessContext")) f((HANDLE)-4); else SetProcessDPIAware();
    CoInitializeEx(0, COINIT_APARTMENTTHREADED); MFStartup(MF_VERSION, MFSTARTUP_LITE); timeBeginPeriod(1);
    int n = 0; LPWSTR* av = CommandLineToArgvW(GetCommandLineW(), &n);
    if (n > 1 && !wcscmp(av[1], L"--test")) return selfTest();
    static App app; if (!app.create(true)) return 1;
    if (n > 1) app.open(std::vector<std::wstring>(av + 1, av + n));
    MSG m; while (GetMessageW(&m, 0, 0, 0) > 0) { TranslateMessage(&m); DispatchMessageW(&m); }
    timeEndPeriod(1);
    return 0;
}
