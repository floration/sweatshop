// ggcrop: open a video, set the start and end frame, export the cut without re-encoding.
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
#include "font_determination.inc"
};

enum { WM_PIC = WM_APP + 1, WM_LOADED, WM_SAVED };
enum { cBack = 0x191919, cStrip = 0x2c2c2c, cSel = 0x77746b, cInk = 0xe9e5da, cDim = 0x8d8a82, cRed = 0xd23b2f, cBtn = 0x3a3a38, cBtnHot = 0x4b4a47 };

struct App {
    HWND wnd = 0; int W = 1100, H = 720, sc = 1; bool mute = false;
    HDC dc = 0; HBITMAP bmp = 0, oldBmp = 0; uint32_t* bits = 0; int bw = 0, bh = 0;
    HFONT font[2] = {}; int adv[2][128] = {};
    std::shared_ptr<Movie> m; std::unique_ptr<Player> pl;
    std::thread loader, saver; std::shared_ptr<Movie> loading; bool busyLoad = false, saving = false;
    std::atomic<int> permille{ 0 }, pass{ 0 }; bool discord = false; FitInfo fit_; int64_t limit = kDiscordLimit; std::atomic<bool> cancel{ false }; bool saveOk = false; std::wstring outPath, saveErr;
    int cur = 0, S = 0, E = 0, sel = 0;     // sel: what the arrow keys move. 0 playhead, 1 start, 2 end
    double v0 = 0, v1 = 1;                  // visible part of the timeline, in frames
    int drag = -1, hot = -1; double panAt = 0; std::wstring note; bool bad = false;
    RECT rView{}, rLine{}, rPlay{}, rExport{}, rDiscord{};

    // ---- text, one pixel = one or two screen pixels, never smoothed
    void fonts() {
        static bool added = false; if (!added) { DWORD n; AddFontMemResourceEx((void*)kFont, sizeof kFont, 0, &n); added = true; }
        for (int f = 0; f < 2; f++) {
            if (font[f]) DeleteObject(font[f]);
            font[f] = CreateFontW(-12 * sc * (f + 1), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_ONLY_PRECIS, 0, NONANTIALIASED_QUALITY, 0, L"Determination");
            HDC d = CreateCompatibleDC(0); SelectObject(d, font[f]); MAT2 id = { {0,1},{0,0},{0,0},{0,1} };
            for (int c = 32; c < 127; c++) { GLYPHMETRICS g = {}; GetGlyphOutlineW(d, c, GGO_METRICS, &g, 0, 0, &id); adv[f][c] = c == 32 ? g.gmCellIncX : std::max<int>(g.gmCellIncX, g.gmptGlyphOrigin.x + g.gmBlackBoxX + sc * (f + 1)); }
            DeleteDC(d);
        }
    }
    int charW(int f, wchar_t c) { if (c < 127) return adv[f][c]; SelectObject(dc, font[f]); SIZE s; GetTextExtentPoint32W(dc, &c, 1, &s); return s.cx; }
    int textW(int f, const std::wstring& s) { int w = 0; for (wchar_t c : s) w += charW(f, c); return w; }
    void text(int f, int x, int y, const std::wstring& s, uint32_t c) {
        SelectObject(dc, font[f]); SetBkMode(dc, TRANSPARENT); SetTextColor(dc, RGB(c >> 16, c >> 8 & 255, c & 255));
        for (wchar_t ch : s) { TextOutW(dc, x, y, &ch, 1); x += charW(f, ch); }
    }
    std::wstring fit(int f, std::wstring s, int w) { if (textW(f, s) <= w) return s; while (!s.empty() && textW(f, s + L"...") > w) s.pop_back(); return s + L"..."; }
    void rect(int x0, int y0, int x1, int y1, uint32_t c) {
        x0 = std::max(0, x0); y0 = std::max(0, y0); x1 = std::min(bw, x1); y1 = std::min(bh, y1);
        for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) bits[(size_t)y * bw + x] = c;
    }

    // ---- layout
    void layout() {
        int g = 16 * sc;
        rView = { 0, 0, W, H - 132 * sc };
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
        if (pl) { RECT r = picRect(); pl->view(r.right - r.left, r.bottom - r.top); }
    }
    RECT picRect() {
        double w, h; shownSize(m->vt(), w, h); int vw = rView.right, vh = rView.bottom;
        double k = std::min(vw / w, vh / h); int pw = std::max(2, (int)(w * k + .5)), ph = std::max(2, (int)(h * k + .5));
        int x = (vw - pw) / 2, y = (vh - ph) / 2; return { x, y, x + pw, y + ph };
    }
    int xOf(double f) { return rLine.left + (int)floor((f - v0) / (v1 - v0) * (rLine.right - rLine.left) + .5); }
    double fOf(int x) { return v0 + (double)(x - rLine.left) / (rLine.right - rLine.left) * (v1 - v0); }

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
    void render() {
        GdiFlush(); rect(0, 0, W, H, cBack);
        if (!m) {
            std::wstring s = busyLoad ? L"Reading..." : !note.empty() ? note : L"Drop a video here";
            text(1, (W - textW(1, s)) / 2 > 0 && textW(1, s) < W ? (W - textW(1, s)) / 2 : 16 * sc, H / 2 - 14 * sc, textW(1, s) < W ? s : fit(1, s, W - 32 * sc), bad ? cRed : cInk);
            if (!busyLoad) { s = bad ? L"Drop another video or click to pick one" : L"or click to pick one. mp4, mov, m4v, mkv, webm"; text(0, (W - textW(0, s)) / 2, H / 2 + 20 * sc, s, cDim); }
            GdiFlush(); return;
        }
        rect(0, 0, rView.right, rView.bottom, 0x000000);
        RECT r = picRect(); auto p = pl->pic();
        if (p) {
            BITMAPINFO bi = {}; bi.bmiHeader = { sizeof(BITMAPINFOHEADER), p->w, -p->h, 1, 32, BI_RGB };
            StretchDIBits(dc, r.left, r.top, r.right - r.left, r.bottom - r.top, 0, 0, p->w, p->h, p->px.data(), &bi, DIB_RGB_COLORS, SRCCOPY);
        }
        if (pl->dead) { std::wstring s = L"Windows has no decoder for this video, so no picture. Cutting still works."; rect(0, 0, rView.right, 24 * sc, cBack); text(0, 16 * sc, 5 * sc, fit(0, s, W - 32 * sc), cInk); }
        GdiFlush();

        // times
        int ty = H - 124 * sc; wchar_t b[96];
        auto stamp = [&](int f) { swprintf(b, 96, L"%ls  f%d", clock(m->timeOf(f)).c_str(), f); return std::wstring(b); };
        std::wstring a = L"Start " + stamp(S), z = L"End " + stamp(E), c = stamp(cur);
        text(0, rLine.left, ty, a, sel == 1 ? cInk : cDim); text(0, rLine.right - textW(0, z), ty, z, sel == 2 ? cInk : cDim);
        if (textW(0, a) + textW(0, z) + textW(0, c) + 60 * sc < rLine.right - rLine.left) text(0, (W - textW(0, c)) / 2, ty, c, sel == 0 ? cInk : cDim);
        GdiFlush();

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
        if (S >= v0 - 1e-6 && S <= v1) { int x = xOf(S); rect(x - hw, rLine.top - 4 * sc, x, rLine.bottom + 4 * sc, sel == 1 || hot == 1 ? 0xffffff : cInk); }
        if (E + 1 >= v0 && E + 1 <= v1 + 1e-6) { int x = xOf(E + 1); rect(x, rLine.top - 4 * sc, x + hw, rLine.bottom + 4 * sc, sel == 2 || hot == 2 ? 0xffffff : cInk); }
        if (cur + .5 >= v0 && cur + .5 <= v1) { int x = xOf(cur + .5); rect(x - sc, rLine.top - 4 * sc, x + sc, rLine.bottom + 4 * sc, cRed); }
        if (v1 - v0 < m->frames() - .5) {   // zoomed in: where we are in the whole file
            double k = (double)(rLine.right - rLine.left) / m->frames(); int y = rLine.bottom + 7 * sc;
            rect(rLine.left, y, rLine.right, y + 2 * sc, cStrip); rect(rLine.left + (int)(v0 * k), y, std::max(rLine.left + (int)(v0 * k) + 2 * sc, rLine.left + (int)(v1 * k)), y + 2 * sc, cDim);
        }

        button(rPlay, pl->playing ? L"Stop" : L"Play", hot == 3, true);
        for (int k = 0; k < 2; k++) {
            const RECT& q = k ? rDiscord : rExport;
            if (saving && discord == (k == 1)) {        // the button that was pressed turns into progress and Cancel
                rect(q.left, q.top, q.right, q.bottom, cBtn); rect(q.left, q.top, q.left + (q.right - q.left) * permille / 1000, q.bottom, cSel);
                GdiFlush(); std::wstring s = L"Cancel"; text(0, (q.left + q.right - textW(0, s)) / 2, q.top + 7 * sc, s, cInk); GdiFlush();
            } else button(q, k ? L"Save for Discord" : L"Export", hot == (k ? 6 : 4), !saving);
        }
        int x = rPlay.right + 16 * sc, y = rPlay.top + 7 * sc; std::wstring len = L"Length " + clock(m->timeOf(E + 1 > m->frames() - 1 ? m->frames() : E + 1) - m->timeOf(S));
        swprintf(b, 96, L"  %d frame%ls", E - S + 1, E == S ? L"" : L"s"); len += b;
        std::wstring say = note; if (saving && discord) { if (pass < 2) say = L"Encoding"; else { swprintf(b, 96, L"Fitting the size, pass %d", (int)pass); say = b; } }
        int end = rDiscord.left - 16 * sc, nx = x + textW(0, len) + 24 * sc;
        if (!say.empty() && nx + textW(0, say) > end) nx = x; else text(0, x, y, fit(0, len, end - x), cInk);     // no room for both: the news wins
        if (!say.empty()) text(0, nx, y, fit(0, say, end - nx), bad ? cRed : cDim);
        GdiFlush();
    }
    void redraw() { InvalidateRect(wnd, 0, 0); }

    // ---- actions
    void open(const std::wstring& p) {
        if (busyLoad || saving) return;
        pl.reset(); m.reset(); note.clear(); bad = false; drag = -1; busyLoad = true; loading = std::make_shared<Movie>();
        if (loader.joinable()) loader.join();
        loader = std::thread([this, p] { try { if (!openMovie(*loading, p) && loading->err.empty()) loading->err = L"Can't read this file."; } catch (...) { loading->err = L"This file is damaged."; } PostMessageW(wnd, WM_LOADED, 0, 0); });
        redraw();
    }
    void loaded() {
        loader.join(); busyLoad = false;
        if (!loading->err.empty()) { note = loading->err; bad = true; loading.reset(); SetWindowTextW(wnd, L"ggcrop"); redraw(); return; }
        m = loading; loading.reset(); S = cur = 0; E = m->frames() - 1; sel = 0; v0 = 0; v1 = m->frames();
        keys.clear(); for (int i = 0; i < m->frames(); i++) if (m->frame(i).key) keys.push_back(i);
        pl.reset(new Player(m, wnd, mute)); layout(); pl->show(0);
        SetWindowTextW(wnd, (m->path.substr(m->path.find_last_of(L"\\/") + 1) + L" - ggcrop").c_str()); redraw();
    }
    void pick() {
        wchar_t f[32768] = L""; OPENFILENAMEW o = { sizeof o }; o.hwndOwner = wnd; o.lpstrFile = f; o.nMaxFile = 32768; o.Flags = OFN_FILEMUSTEXIST | OFN_HIDEREADONLY | OFN_NOCHANGEDIR;
        o.lpstrFilter = L"Video\0*.mp4;*.mov;*.m4v;*.mkv;*.webm\0All files\0*.*\0"; if (GetOpenFileNameW(&o)) open(f);
    }
    void halt() { if (pl && pl->playing) { pl->stop(); } }
    void go(int f, int what) {
        if (!m) return;
        halt(); f = std::max(0, std::min(m->frames() - 1, f));
        if (what == 1) S = f = std::min(f, E); if (what == 2) E = f = std::max(f, S);
        cur = f; sel = what; if (what) note.clear();
        double at = what == 2 ? f + 1 : f, w = v1 - v0;     // keep it in sight
        if (drag < 0 && (at < v0 || at + (what != 2) > v1)) { v0 = at - w / 2; clampView(); }
        pl->show(cur); redraw();
    }
    void clampView() { double w = std::min<double>(v1 - v0, m->frames()); v0 = std::max(0.0, std::min(m->frames() - w, v0)); v1 = v0 + w; }
    void zoom(double k, int x) { double f = fOf(x), w = std::max(std::min(12.0, (double)m->frames()), std::min<double>(m->frames(), (v1 - v0) * k)), t = (f - v0) / (v1 - v0); v0 = f - t * w; v1 = v0 + w; clampView(); redraw(); }
    void togglePlay() {
        if (!m) return;
        if (pl->playing) { halt(); redraw(); return; }
        if (cur == E || cur == m->frames() - 1) cur = S <= E && cur == E ? S : 0;     // at the end: start over
        int stop = cur <= E ? E : m->frames() - 1; playEnd = stop; sel = 0; pl->play(m->timeOf(cur), m->timeOf(stop + 1)); redraw();
    }
    int playEnd = 0; std::vector<int> keys;
    void tick() {
        if (saving) redraw();
        if (!pl || !pl->playing) return;
        double t = pl->now(); int f = std::min(m->frameAt(t), playEnd);
        if (t >= pl->until) { halt(); f = playEnd; redraw(); }
        if (f != cur) { cur = f; pl->show(f); if (cur >= v1 && drag < 0) { double w = v1 - v0; v0 = cur; v1 = v0 + w; clampView(); } redraw(); }
    }
    void save(bool forDiscord = false) {
        if (!m || saving) return;
        halt(); size_t sl = m->path.find_last_of(L"\\/"), dot = m->path.find_last_of(L'.');
        if (dot == std::wstring::npos || (sl != std::wstring::npos && dot < sl)) dot = m->path.size();
        discord = forDiscord; std::wstring base = m->path.substr(0, dot) + (discord ? L"_discord" : L"_cut"), ext = discord || m->mkv || dot == m->path.size() ? L".mp4" : m->path.substr(dot);
        outPath = base + ext; for (int i = 2; GetFileAttributesW(outPath.c_str()) != INVALID_FILE_ATTRIBUTES; i++) outPath = base + std::to_wstring(i) + ext;
        saving = true; cancel = false; permille = 0; pass = 0; fit_ = FitInfo(); note.clear(); bad = false; saveErr.clear(); int s = S, e = E;
        saver = std::thread([this, s, e] { CoInitializeEx(0, COINIT_MULTITHREADED); if (discord) SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
            try { saveOk = discord ? exportFit(*m, s, e, outPath, limit, permille, pass, cancel, saveErr, fit_) : exportCut(*m, s, e, outPath, permille, cancel, saveErr); } catch (...) { saveOk = false; saveErr = L"Export failed."; }
            CoUninitialize(); PostMessageW(wnd, WM_SAVED, 0, 0); });
        redraw();
    }
    void saved() { saver.join(); saving = false; bad = !saveOk && !cancel; note = saveOk ? L"Saved " + outPath.substr(outPath.find_last_of(L"\\/") + 1) : saveErr;
        if (saveOk && discord) { wchar_t b[96]; bool mb = fit_.size >= 1000000; swprintf(b, 96, mb ? L", %.1f MB%ls" : L", %.0f KB%ls", mb ? ceil(fit_.size / 1e5) / 10 : ceil(fit_.size / 1e3), fit_.mutedAudio ? L", no sound: Windows can't decode it" : L""); note += b; }
        redraw();
    }

    int hit(int x, int y) {
        POINT p = { x, y }; if (!m) return -1;
        if (PtInRect(&rPlay, p)) return 3; if (PtInRect(&rExport, p)) return 4; if (PtInRect(&rDiscord, p)) return 6;
        if (y >= rLine.top - 8 * sc && y < rLine.bottom + 8 * sc) {
            int a = abs(x - (xOf(S) - 3 * sc)), b = abs(x - (xOf(E + 1) + 3 * sc)), g = 8 * sc;
            if (a <= g && a <= b) return 1; if (b <= g) return 2;
            if (x >= rLine.left - g && x <= rLine.right + g) return 0;
        }
        return -1;
    }
    void dragTo(int x) {
        if (drag == 5) { double w = v1 - v0, f = fOf(x); v0 += panAt - f; v1 = v0 + w; clampView(); redraw(); return; }
        if (x < rLine.left || x > rLine.right) { double w = v1 - v0, by = w * .03; if (w < m->frames() - .5) { v0 += x < rLine.left ? -by : by; v1 = v0 + w; clampView(); } }
        double f = fOf(std::max<int>(rLine.left, std::min<int>(rLine.right, x)));
        if (drag == 0) go((int)floor(f), 0); if (drag == 1) go((int)floor(f + .5), 1); if (drag == 2) go((int)floor(f + .5) - 1, 2);
    }
    void key(WPARAM k) {
        bool sh = GetKeyState(VK_SHIFT) < 0, ct = GetKeyState(VK_CONTROL) < 0; int st = sh ? 10 : 1;
        if (ct && k == 'O') { pick(); return; }
        if (!m) return;
        int at = sel == 1 ? S : sel == 2 ? E : cur;
        switch (k) {
        case VK_LEFT: go(at - st, sel); break;
        case VK_RIGHT: go(at + st, sel); break;
        case VK_HOME: go(S, 0); break;
        case VK_END: go(E, 0); break;
        case VK_SPACE: togglePlay(); break;
        case 'I': { int c = cur; if (c > E) E = m->frames() - 1; go(c, 1); sel = 0; break; }
        case 'O': { int c = cur; if (c < S) S = 0; go(c, 2); sel = 0; break; }
        case VK_RETURN: save(); break;
        case VK_ESCAPE: if (saving) cancel = true; else { halt(); redraw(); } break;
        }
    }
    LRESULT proc(UINT msg, WPARAM w, LPARAM l) {
        int x = GET_X_LPARAM(l), y = GET_Y_LPARAM(l);
        switch (msg) {
        case WM_SIZE: if (w != SIZE_MINIMIZED && LOWORD(l) && HIWORD(l)) { W = LOWORD(l); H = HIWORD(l); layout(); redraw(); } return 0;
        case WM_DPICHANGED: { sc = std::max(1, (HIWORD(w) + 48) / 96); fonts(); RECT* r = (RECT*)l; SetWindowPos(wnd, 0, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE); layout(); redraw(); return 0; }
        case WM_GETMINMAXINFO: ((MINMAXINFO*)l)->ptMinTrackSize = { 640 * sc, 420 * sc }; return 0;
        case WM_ERASEBKGND: return 1;
        case WM_PAINT: { PAINTSTRUCT ps; HDC d = BeginPaint(wnd, &ps); render(); BitBlt(d, 0, 0, W, H, dc, 0, 0, SRCCOPY); EndPaint(wnd, &ps); return 0; }
        case WM_LBUTTONDOWN:
            if (!m) { if (!busyLoad) pick(); return 0; }
            { int h = hit(x, y); if (h == 3) togglePlay(); else if (h == 4 || h == 6) { if (!saving) save(h == 6); else if (discord == (h == 6)) cancel = true; } else if (h >= 0) { SetCapture(wnd); drag = h; if (h == 0) dragTo(x); else go(h == 1 ? S : E, h); } }
            return 0;
        case WM_MBUTTONDOWN: if (m && hit(x, y) >= 0) { SetCapture(wnd); drag = 5; panAt = fOf(x); } return 0;
        case WM_MOUSEMOVE: if (drag >= 0) dragTo(x); else { int h = hit(x, y); if (h != hot) { hot = h; redraw(); } } return 0;
        case WM_LBUTTONUP: case WM_MBUTTONUP: if (drag >= 0) { drag = -1; ReleaseCapture(); } return 0;
        case WM_CAPTURECHANGED: drag = -1; return 0;
        case WM_MOUSEWHEEL: if (m) { POINT p = { x, y }; ScreenToClient(wnd, &p); zoom(pow(0.8, GET_WHEEL_DELTA_WPARAM(w) / 120.0), std::max<int>(rLine.left, std::min<int>(rLine.right, p.x))); } return 0;
        case WM_KEYDOWN: key(w); return 0;
        case WM_DROPFILES: { std::vector<wchar_t> f(32768); if (DragQueryFileW((HDROP)w, 0, f.data(), (UINT)f.size())) open(f.data()); DragFinish((HDROP)w); return 0; }
        case WM_TIMER: tick(); return 0;
        case WM_PIC: redraw(); return 0;
        case WM_LOADED: loaded(); return 0;
        case WM_SAVED: saved(); return 0;
        case WM_DESTROY: cancel = true; if (saver.joinable()) saver.join(); if (loader.joinable()) loader.join(); pl.reset(); PostQuitMessage(0); return 0;
        }
        return DefWindowProcW(wnd, msg, w, l);
    }
    static LRESULT CALLBACK wp(HWND h, UINT m, WPARAM w, LPARAM l) {
        App* a = (App*)GetWindowLongPtrW(h, GWLP_USERDATA);
        if (m == WM_NCCREATE) { a = (App*)((CREATESTRUCTW*)l)->lpCreateParams; a->wnd = h; SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)a); }
        return a ? a->proc(m, w, l) : DefWindowProcW(h, m, w, l);
    }
    bool create(bool visible) {
        HINSTANCE in = GetModuleHandleW(0); WNDCLASSW c = {}; c.lpfnWndProc = wp; c.hInstance = in; c.lpszClassName = L"ggcrop"; c.hCursor = LoadCursorW(0, (LPCWSTR)IDC_ARROW); c.hIcon = LoadIconW(0, (LPCWSTR)IDI_APPLICATION); RegisterClassW(&c);
        HDC d = GetDC(0); if (visible) sc = std::max(1, (GetDeviceCaps(d, LOGPIXELSX) + 48) / 96); ReleaseDC(0, d); fonts();
        RECT r = { 0, 0, 1100 * sc, 720 * sc }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, 0);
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
    if (n > 1) app.open(av[1]);
    MSG m; while (GetMessageW(&m, 0, 0, 0) > 0) { TranslateMessage(&m); DispatchMessageW(&m); }
    timeEndPeriod(1);
    return 0;
}
