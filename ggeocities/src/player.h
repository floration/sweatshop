// player.h - screensavers for real: the full screen window, and .scr files (a copy of this program with the recipe stuck to its end)
#pragma once
#include "gen.h"
// a picture, and every text that was drawn in it
static Gif makeGif(const Recipe& r, int weight = 0, int cores = 1) { Words w; w.e = &r.edits; Gif g; { WordsOn on(&w); g = makeGifOf(r, weight, cores); } g.words = edList(w); Recipe q = r; q.edits.clear(); const std::string k = recKey(q); g.bare = crc32((const u8*)k.data(), k.size()); return g; }

static double nowMs() { static LARGE_INTEGER f = [] { LARGE_INTEGER q; QueryPerformanceFrequency(&q); return q; }(); LARGE_INTEGER c; QueryPerformanceCounter(&c); return c.QuadPart * 1000.0 / f.QuadPart; }

struct Screen {   // one running screensaver with its monitor and its few colors
    std::unique_ptr<Saver> s; Quant q; Recipe r; int W = 0, H = 0, tick = 0; std::vector<u32> px; double last = -1; Words words;
    void open(const Recipe& c, int w, int h, int cores) { r = c; words = Words(); words.e = &r.edits; WordsOn on(&words); W = w; H = h; s = newSaver(r, W, H, cores, true); q.setup(r, Quant::sample(r)); s->advance(.5f); }
    void frame(double now) { words.e = &r.edits; WordsOn on(&words); float dt = last < 0 ? 0 : (float)clampv((now - last) / 1000, 0., .1); last = now; s->advance(dt); s->draw(); px = s->cv; monitor(px, W, H, r[R_SCR], tick++); q.apply(px, W); }
};

// ------------------------------------------------------------------ .scr files
static const char SCR_TAG[] = "GGEOSCR1";
static std::vector<u8> packRecipe(const Recipe& r) {
    std::vector<u8> o; auto num = [&](u32 v) { for (int k = 0; k < 32; k += 8) o.push_back((u8)(v >> k)); }; auto str = [&](const std::string& s) { num((u32)s.size()); o.insert(o.end(), s.begin(), s.end()); };
    num(R_N); for (int v : r.v) num((u32)v); str(r.text); str(r.text2); str(g_fonts.empty() ? "" : g_fonts[r[R_FONT]].name); if (!r.edits.empty()) { num((u32)r.edits.size()); for (auto& q : r.edits) { num(q.typed); str(q.a); str(q.b); } } u32 n = (u32)o.size(), c = crc32(o.data(), n); num(c); num(n); o.insert(o.end(), SCR_TAG, SCR_TAG + 8); return o;
}
static bool unpackRecipe(const std::vector<u8>& d, Recipe& r) {   // d ends where the file ends; the font travels by name because the list differs between PCs
    size_t N = d.size(); if (N < 16 || memcmp(&d[N - 8], SCR_TAG, 8)) return false; auto num = [&](size_t p) { return (u32)(d[p] | d[p + 1] << 8 | d[p + 2] << 16 | (u32)d[p + 3] << 24); }; size_t n = num(N - 12); if (n + 16 > N) return false; size_t p = N - 16 - n, e = N - 16; if (crc32(&d[p], n) != num(e) || num(p) != R_N) return false; p += 4;
    if (p + R_N * 4 > e) return false; for (int& v : r.v) { v = (int)num(p); p += 4; } std::string f; for (std::string* s : { &r.text, &r.text2, &f }) { if (p + 4 > e) return false; u32 k = num(p); p += 4; if (p + k > e) return false; s->assign((const char*)&d[p], k); p += k; }
    r.cw = r.ch = 0; r.edits.clear(); if (p + 4 <= e) { u32 k = num(p); p += 4; for (; k && p + 4 <= e; k--) { Edit1 q; q.typed = num(p) != 0; p += 4; for (std::string* s : { &q.a, &q.b }) { if (p + 4 > e) return false; const u32 z = num(p); p += 4; if (p + z > e) return false; s->assign((const char*)d.data() + p, z); p += z; } r.edits.push_back(q); } }
    int id = fontId(f); r[R_FONT] = id < 0 ? std::max(0, fontId("arialblack")) : id; r[R_KIND] = clampv(r[R_KIND], (int)KD_SAVER, KD_CAM - 1); r[R_TREND] = clampv(r[R_TREND], 0, NWEB - 1); for (int k = 0; k < R_N; k++) r[k] = clampv(r[k], 0, fieldCount(r, k) - 1); return true;
}
static std::vector<u8> readTail(const std::wstring& f, size_t n) { std::vector<u8> d; FILE* h = _wfopen(f.c_str(), L"rb"); if (!h) return d; _fseeki64(h, 0, SEEK_END); long long z = _ftelli64(h); n = (size_t)std::min<long long>(z, (long long)n); _fseeki64(h, z - (long long)n, SEEK_SET); d.resize(n); if (fread(d.data(), 1, n, h) != n) d.clear(); fclose(h); return d; }
static bool isScr(const std::wstring& f) { std::vector<u8> d = readTail(f, 8); return d.size() == 8 && !memcmp(d.data(), SCR_TAG, 8); }
static bool scrRecipe(const std::wstring& f, Recipe& r) { return unpackRecipe(readTail(f, 65536), r); }
static bool writeScr(const std::wstring& exe, const std::wstring& out, const Recipe& r) { std::vector<u8> d = readTail(exe, (size_t)1 << 30), t = packRecipe(r); if (d.size() < 100000) return false; d.insert(d.end(), t.begin(), t.end()); return writeFile(out, d); }

// ------------------------------------------------------------------ the full screen
static bool g_svDone = false, g_svChild = false; static double g_svSince = 0; static POINT g_svMouse = { -99999, 0 };
static LRESULT CALLBACK svProc(HWND w, UINT m, WPARAM a, LPARAM l) {
    if (!g_svChild) { bool settled = nowMs() - g_svSince > 400; switch (m) {
        case WM_MOUSEMOVE: { POINT p; GetCursorPos(&p); if (!settled || g_svMouse.x == -99999) g_svMouse = p; else if (abs(p.x - g_svMouse.x) > 6 || abs(p.y - g_svMouse.y) > 6) g_svDone = true; return 0; }
        case WM_KEYDOWN: case WM_SYSKEYDOWN: case WM_LBUTTONDOWN: case WM_RBUTTONDOWN: case WM_MBUTTONDOWN: case WM_MOUSEWHEEL: if (settled) g_svDone = true; return 0;
        case WM_ACTIVATE: if (LOWORD(a) == WA_INACTIVE && settled) g_svDone = true; return 0; case WM_SETCURSOR: SetCursor(0); return TRUE; case WM_SYSCOMMAND: if ((a & 0xFFF0) == SC_SCREENSAVE || (a & 0xFFF0) == SC_CLOSE) return 0; break; } }
    if (m == WM_DESTROY) { g_svDone = true; return 0; } if (m == WM_ERASEBKGND) { RECT r; GetClientRect(w, &r); FillRect((HDC)a, &r, (HBRUSH)GetStockObject(BLACK_BRUSH)); return 1; } return DefWindowProcW(w, m, a, l);
}
static BOOL CALLBACK svMon(HMONITOR, HDC, LPRECT r, LPARAM l) { ((std::vector<RECT>*)l)->push_back(*r); return TRUE; }
static void svShow(HWND w, const Screen& s, const std::vector<RECT>& at_, int k) {
    HDC dc = GetDC(w); BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = s.W; bi.bmiHeader.biHeight = -s.H; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; SetStretchBltMode(dc, COLORONCOLOR);
    for (size_t i = 0; i < at_.size(); i++) { const RECT& r = at_[i]; int rw = r.right - r.left, rh = r.bottom - r.top, dw = s.W * k, dh = s.H * k; if (i) { float f = std::min((float)rw / s.W, (float)rh / s.H); if (f > 1) f = floorf(f); dw = (int)(s.W * f); dh = (int)(s.H * f); } int q = SaveDC(dc); IntersectClipRect(dc, r.left, r.top, r.right, r.bottom); StretchDIBits(dc, r.left + (rw - dw) / 2, r.top + (rh - dh) / 2, dw, dh, 0, 0, s.W, s.H, s.px.data(), &bi, DIB_RGB_COLORS, SRCCOPY); RestoreDC(dc, q); } ReleaseDC(w, dc);
}
static void runSaver(const Recipe& r, HWND parent = 0, HWND owner = 0) {   // parent: the little monitor in the Windows settings
    static bool reg = false; HINSTANCE inst = GetModuleHandleW(0); if (!reg) { WNDCLASSW wc = {}; wc.lpfnWndProc = svProc; wc.hInstance = inst; wc.lpszClassName = L"ggeosaver"; wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH); RegisterClassW(&wc); reg = true; }
    g_svDone = false; g_svChild = parent != 0; g_svSince = nowMs(); g_svMouse.x = -99999; std::vector<RECT> mon; HWND w; int k = 1, W, H;
    if (parent) { RECT c; GetClientRect(parent, &c); W = std::max(16, (int)c.right); H = std::max(12, (int)c.bottom); mon.push_back(c); w = CreateWindowExW(0, L"ggeosaver", L"", WS_CHILD | WS_VISIBLE, 0, 0, W, H, parent, 0, inst, 0); }
    else {
        EnumDisplayMonitors(0, 0, svMon, (LPARAM)&mon); if (mon.empty()) return; for (size_t i = 0; i < mon.size(); i++) if (!mon[i].left && !mon[i].top) std::swap(mon[0], mon[i]); RECT v = mon[0]; for (auto& m : mon) { v.left = std::min(v.left, m.left); v.top = std::min(v.top, m.top); v.right = std::max(v.right, m.right); v.bottom = std::max(v.bottom, m.bottom); }
        int pw = mon[0].right - mon[0].left, ph = mon[0].bottom - mon[0].top; k = std::max(1, (int)((float)ph / LINES[r[R_RES]] + .5f)); W = (pw + k - 1) / k; H = (ph + k - 1) / k; for (auto& m : mon) OffsetRect(&m, -v.left, -v.top); w = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW, L"ggeosaver", L"screensaver", WS_POPUP | WS_VISIBLE, v.left, v.top, v.right - v.left, v.bottom - v.top, owner, 0, inst, 0);
    }
    if (!w) return; if (!parent) { SetForegroundWindow(w); SetFocus(w); UpdateWindow(w); ShowCursor(FALSE); RECT wr; GetWindowRect(w, &wr); ClipCursor(&wr); }
    { Screen s; int hw = (int)std::thread::hardware_concurrency(); s.open(r, W, H, parent ? 2 : clampv(hw / 2, 1, 8)); g_svSince = nowMs(); MSG m;
        while (!g_svDone) { while (PeekMessageW(&m, 0, 0, 0, PM_REMOVE)) { if (m.message == WM_QUIT) { PostQuitMessage((int)m.wParam); g_svDone = true; break; } TranslateMessage(&m); DispatchMessageW(&m); } if (g_svDone || (parent && !IsWindow(parent))) break; double t0 = nowMs(); s.frame(t0); svShow(w, s, mon, k); double el = nowMs() - t0; Sleep((DWORD)clampv((parent ? 40 : 16) - el, 1., 40.)); } }
    if (!parent) { ClipCursor(0); ShowCursor(TRUE); } if (IsWindow(w)) DestroyWindow(w); g_svDone = false;
}
