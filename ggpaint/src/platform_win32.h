#pragma once
// Win32: a borderless window (the title bar is drawn by ggpaint) that still snaps, resizes and maximizes.
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <shellapi.h>

static HWND g_hwnd = 0;
static HINSTANCE g_hinst = 0;
static bool g_alive = false;
static int g_cursor = CUR_ARROW;
static LARGE_INTEGER g_qpf, g_qp0;

static std::wstring widen(const std::string& s) {
    if (s.empty()) return std::wstring();
    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), 0, 0);
    std::wstring w(n, 0); MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), &w[0], n); return w;
}
static std::string narrow(const wchar_t* w) {
    int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, 0, 0, 0, 0); if (n <= 1) return std::string();
    std::string s(n - 1, 0); WideCharToMultiByte(CP_UTF8, 0, w, -1, &s[0], n, 0, 0); return s;
}

static int platMods() {
    int m = 0;
    if (g_platModsFake >= 0) return g_platModsFake;
    if (g_platIgnoreInput) return 0;  // the self-test: real Shift / Ctrl held down mustn't change what it does
    if (GetKeyState(VK_SHIFT) & 0x8000) m |= MOD_SHIFT;
    if (GetKeyState(VK_CONTROL) & 0x8000) m |= MOD_CTRL;
    if (GetKeyState(VK_MENU) & 0x8000) m |= MOD_ALT;
    return m;
}

static int mapVK(WPARAM vk) {
    switch (vk) {
    case VK_BACK: return K_BACK; case VK_TAB: return K_TAB; case VK_RETURN: return K_ENTER; case VK_ESCAPE: return K_ESC; case VK_SPACE: return K_SPACE;
    case VK_LEFT: return K_LEFT; case VK_RIGHT: return K_RIGHT; case VK_UP: return K_UP; case VK_DOWN: return K_DOWN;
    case VK_DELETE: return K_DEL; case VK_HOME: return K_HOME; case VK_END: return K_END; case VK_PRIOR: return K_PGUP; case VK_NEXT: return K_PGDN; case VK_INSERT: return K_INS;
    case VK_OEM_PLUS: case VK_ADD: return K_PLUS; case VK_OEM_MINUS: case VK_SUBTRACT: return K_MINUS;
    case VK_OEM_4: return K_LBRACKET; case VK_OEM_6: return K_RBRACKET;
    case VK_SHIFT: return K_SHIFT; case VK_CONTROL: return K_CTRL; case VK_MENU: return K_ALT;
    }
    if (vk >= VK_F1 && vk <= VK_F12) return K_F1 + (int)(vk - VK_F1);
    if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9')) return (int)vk;
    if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9) return '0' + (int)(vk - VK_NUMPAD0);
    return K_NONE;
}

static int frameThickness() {
    UINT dpi = 96;
    HMODULE u = GetModuleHandleA("user32.dll");
    typedef UINT(WINAPI * GDFW)(HWND); GDFW gdfw = u ? (GDFW)GetProcAddress(u, "GetDpiForWindow") : 0;
    if (gdfw && g_hwnd) dpi = gdfw(g_hwnd);
    typedef int(WINAPI * GSMFD)(int, UINT); GSMFD gs = u ? (GSMFD)GetProcAddress(u, "GetSystemMetricsForDpi") : 0;
    if (gs) return gs(SM_CXFRAME, dpi) + gs(SM_CXPADDEDBORDER, dpi);
    return GetSystemMetrics(SM_CXFRAME) + GetSystemMetrics(SM_CXPADDEDBORDER);
}

static LRESULT CALLBACK ggWndProc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    switch (m) {
    case WM_NCCALCSIZE:
        if (wp) {
            if (IsZoomed(h)) {   // a maximized borderless window hangs over the screen edge by the frame size
                NCCALCSIZE_PARAMS* p = (NCCALCSIZE_PARAMS*)lp; int f = frameThickness();
                p->rgrc[0].left += f; p->rgrc[0].top += f; p->rgrc[0].right -= f; p->rgrc[0].bottom -= f;
            }
            return 0;
        }
        break;
    case WM_NCACTIVATE: return DefWindowProcW(h, m, wp, -1);
    case WM_NCPAINT: return 0;
    case WM_NCHITTEST: {
        POINT pt = { (short)LOWORD(lp), (short)HIWORD(lp) }; ScreenToClient(h, &pt);
        RECT rc; GetClientRect(h, &rc);
        if (!IsZoomed(h)) {
            int b = 5; bool l = pt.x < b, r = pt.x >= rc.right - b, t = pt.y < b, bo = pt.y >= rc.bottom - b;
            if (t && l) return HTTOPLEFT; if (t && r) return HTTOPRIGHT; if (bo && l) return HTBOTTOMLEFT; if (bo && r) return HTBOTTOMRIGHT;
            if (l) return HTLEFT; if (r) return HTRIGHT; if (t) return HTTOP; if (bo) return HTBOTTOM;
        }
        if (appHitTest(pt.x, pt.y) == 1) return HTCAPTION;
        return HTCLIENT;
    }
    case WM_NCLBUTTONDBLCLK: if (wp == HTCAPTION) { platToggleMaximize(); return 0; } break;
    case WM_GETMINMAXINFO: { MINMAXINFO* mi = (MINMAXINFO*)lp; mi->ptMinTrackSize.x = 640; mi->ptMinTrackSize.y = 420; return 0; }
    case WM_CLOSE: appCloseRequest(); return 0;
    case WM_DESTROY: g_alive = false; PostQuitMessage(0); return 0;
    case WM_ERASEBKGND: return 1;
    case WM_SETCURSOR:
        if (LOWORD(lp) == HTCLIENT) {
            LPCSTR id = IDC_ARROW;
            switch (g_cursor) { case CUR_CROSS: id = IDC_CROSS; break; case CUR_HAND: id = IDC_HAND; break; case CUR_IBEAM: id = IDC_IBEAM; break;
                case CUR_MOVE: id = IDC_SIZEALL; break; case CUR_SIZEWE: id = IDC_SIZEWE; break; case CUR_SIZENS: id = IDC_SIZENS; break;
                case CUR_SIZENWSE: id = IDC_SIZENWSE; break; case CUR_SIZENESW: id = IDC_SIZENESW; break; }
            SetCursor(g_cursor == CUR_NONE ? 0 : LoadCursorA(0, id)); return TRUE;
        }
        break;
    case WM_MOUSEMOVE: case WM_LBUTTONDOWN: case WM_RBUTTONDOWN: case WM_MBUTTONDOWN: case WM_LBUTTONDBLCLK: case WM_RBUTTONDBLCLK: case WM_MBUTTONDBLCLK:
    case WM_LBUTTONUP: case WM_RBUTTONUP: case WM_MBUTTONUP: case WM_MOUSEWHEEL: case WM_MOUSEHWHEEL: case WM_KEYDOWN: case WM_KEYUP: case WM_CHAR:
        if (g_platIgnoreInput) return 0;   // the self-test drives the app itself: the real mouse passing over its window mustn't
        break;
    default: break;
    }
    switch (m) {
    case WM_MOUSEMOVE: if (appRealInput(RI_MOVE, 0, (short)LOWORD(lp), (short)HIWORD(lp))) return 0; appMouseMove((short)LOWORD(lp), (short)HIWORD(lp)); return 0;
    case WM_LBUTTONDOWN: case WM_RBUTTONDOWN: case WM_MBUTTONDOWN: case WM_LBUTTONDBLCLK: case WM_RBUTTONDBLCLK: case WM_MBUTTONDBLCLK: {
        int b = (m == WM_LBUTTONDOWN || m == WM_LBUTTONDBLCLK) ? 0 : (m == WM_RBUTTONDOWN || m == WM_RBUTTONDBLCLK) ? 1 : 2;
        bool dbl = m == WM_LBUTTONDBLCLK || m == WM_RBUTTONDBLCLK || m == WM_MBUTTONDBLCLK;
        SetCapture(h); if (appRealInput(RI_DOWN, b, (short)LOWORD(lp), (short)HIWORD(lp))) return 0;
        appMouseButton(b, true, (short)LOWORD(lp), (short)HIWORD(lp), dbl); return 0;
    }
    case WM_LBUTTONUP: case WM_RBUTTONUP: case WM_MBUTTONUP: {
        int b = m == WM_LBUTTONUP ? 0 : m == WM_RBUTTONUP ? 1 : 2;
        if (!(wp & (MK_LBUTTON | MK_RBUTTON | MK_MBUTTON))) ReleaseCapture();
        if (appRealInput(RI_UP, b, (short)LOWORD(lp), (short)HIWORD(lp))) return 0;
        appMouseButton(b, false, (short)LOWORD(lp), (short)HIWORD(lp), false); return 0;
    }
    case WM_MOUSEWHEEL: case WM_MOUSEHWHEEL: {
        POINT pt = { (short)LOWORD(lp), (short)HIWORD(lp) }; ScreenToClient(h, &pt);
        float d = GET_WHEEL_DELTA_WPARAM(wp) / 120.f;
        if (appRealInput(RI_WHEEL, 0, pt.x, pt.y)) return 0;
        if (m == WM_MOUSEWHEEL) appWheel(d, 0, pt.x, pt.y); else appWheel(0, d, pt.x, pt.y);
        return 0;
    }
    case WM_KEYDOWN: case WM_SYSKEYDOWN: {
        if (m == WM_SYSKEYDOWN && wp == VK_F4) break;
        int k = mapVK(wp); if (appRealInput(RI_KEY, k, 0, 0)) return 0;
        if (k) appKey(k, true, platMods());
        if (m == WM_SYSKEYDOWN) return 0;
        return 0;
    }
    case WM_KEYUP: case WM_SYSKEYUP: { int k = mapVK(wp); if (k) appKey(k, false, platMods()); return 0; }
    case WM_SYSCHAR: return 0;
    case WM_CHAR: {
        static wchar_t hi = 0; u32 c = (u32)wp;
        if (c >= 0xD800 && c < 0xDC00) { hi = (wchar_t)c; return 0; }
        if (c >= 0xDC00 && c < 0xE000 && hi) { c = 0x10000 + ((hi - 0xD800) << 10) + (c - 0xDC00); hi = 0; }
        if (appRealInput(RI_CHAR, (int)c, 0, 0)) return 0;
        if (c >= 32 && c != 127) appChar(c);
        return 0;
    }
    case WM_DROPFILES: {
        HDROP d = (HDROP)wp; wchar_t p[MAX_PATH * 2];
        if (DragQueryFileW(d, 0, p, MAX_PATH * 2)) appDropFile(narrow(p));
        DragFinish(d); return 0;
    }
    }
    return DefWindowProcW(h, m, wp, lp);
}

static bool platInit(int w, int h, const char* title) {
    g_hinst = GetModuleHandleW(0);
    QueryPerformanceFrequency(&g_qpf); QueryPerformanceCounter(&g_qp0);
    HMODULE u = GetModuleHandleA("user32.dll");
    typedef BOOL(WINAPI * SPDAC)(HANDLE); SPDAC sp = u ? (SPDAC)GetProcAddress(u, "SetProcessDpiAwarenessContext") : 0;
    if (!sp || !sp((HANDLE)-4)) SetProcessDPIAware();
    WNDCLASSEXW wc = { sizeof wc }; wc.style = CS_DBLCLKS | CS_OWNDC; wc.lpfnWndProc = ggWndProc; wc.hInstance = g_hinst;
    wc.hCursor = LoadCursorA(0, IDC_ARROW); wc.lpszClassName = L"ggpaint"; wc.hIcon = LoadIconA(0, IDI_APPLICATION);
    RegisterClassExW(&wc);
    int dpi = 96; HDC sdc = GetDC(0); if (sdc) { dpi = GetDeviceCaps(sdc, LOGPIXELSX); ReleaseDC(0, sdc); }
    int sc = tmax(1, (dpi + 24) / 96); w *= sc; h *= sc;
    RECT wa; SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    w = tmin(w, (int)(wa.right - wa.left)); h = tmin(h, (int)(wa.bottom - wa.top));
    int x = wa.left + (wa.right - wa.left - w) / 2, y = wa.top + (wa.bottom - wa.top - h) / 2;
    g_hwnd = CreateWindowExW(WS_EX_APPWINDOW | WS_EX_ACCEPTFILES, L"ggpaint", widen(title).c_str(),
                             WS_POPUP | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_SYSMENU | WS_CLIPCHILDREN, x, y, w, h, 0, 0, g_hinst, 0);
    if (!g_hwnd) return false;
    SetWindowPos(g_hwnd, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
    ShowWindow(g_hwnd, SW_SHOW); UpdateWindow(g_hwnd);
    g_alive = true;
    return true;
}
static bool platPump() {
    MSG msg; const double t0 = platTime();
    while (PeekMessageW(&msg, 0, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT) { g_alive = false; return false; }
        TranslateMessage(&msg); DispatchMessageW(&msg);
        // a slow tool on a big picture: Windows has the next mouse move ready before this one is done, so without a limit
        // this never ended while the mouse kept moving and nothing got drawn. The rest waits for the next frame.
        if (platTime() - t0 > 0.008) break;
    }
    if (g_alive && IsIconic(g_hwnd)) Sleep(30);
    return g_alive;
}
static void platQuit() { if (g_hwnd) DestroyWindow(g_hwnd); }
static double platTime() { LARGE_INTEGER t; QueryPerformanceCounter(&t); return (double)(t.QuadPart - g_qp0.QuadPart) / (double)g_qpf.QuadPart; }
static void platWindowSize(int& w, int& h) { RECT r; GetClientRect(g_hwnd, &r); w = r.right - r.left; h = r.bottom - r.top; }
static int platDpi() {
    HMODULE u = GetModuleHandleA("user32.dll");
    typedef UINT(WINAPI * GDFW)(HWND); GDFW g = u ? (GDFW)GetProcAddress(u, "GetDpiForWindow") : 0;
    if (g && g_hwnd) return (int)g(g_hwnd);
    HDC dc = GetDC(0); int d = dc ? GetDeviceCaps(dc, LOGPIXELSX) : 96; if (dc) ReleaseDC(0, dc); return d;
}
static void platSetTitle(const std::string& s) { SetWindowTextW(g_hwnd, widen(s).c_str()); }
static void platSetCursor(int c) {
    if (c == g_cursor) return;
    g_cursor = c; POINT p; GetCursorPos(&p);
    if (WindowFromPoint(p) == g_hwnd) SendMessageW(g_hwnd, WM_SETCURSOR, (WPARAM)g_hwnd, MAKELPARAM(HTCLIENT, WM_MOUSEMOVE));
}
static void platUnminimize() { if (IsIconic(g_hwnd)) ShowWindow(g_hwnd, SW_SHOWNOACTIVATE); }
static void platMinimize() { ShowWindow(g_hwnd, SW_MINIMIZE); }
static void platToggleMaximize() { ShowWindow(g_hwnd, IsZoomed(g_hwnd) ? SW_RESTORE : SW_MAXIMIZE); }
static bool platIsMaximized() { return IsZoomed(g_hwnd) != 0; }
static FILE* platFopen(const std::string& path, const char* mode) { return _wfopen(widen(path).c_str(), widen(mode).c_str()); }
static bool platListDir(const std::string& dir, std::vector<DirEntry>& out) {
    out.clear();
    if (dir.empty()) {
        DWORD m = GetLogicalDrives();
        for (int i = 0; i < 26; i++) if (m >> i & 1) { char d[4] = { (char)('A' + i), ':', 0, 0 }; out.push_back({ d, true }); }
        return true;
    }
    std::string pat = dir; if (pat.back() != '\\' && pat.back() != '/') pat += "\\"; pat += "*";
    WIN32_FIND_DATAW fd; HANDLE f = FindFirstFileW(widen(pat).c_str(), &fd);
    if (f == INVALID_HANDLE_VALUE) return false;
    do {
        std::string n = narrow(fd.cFileName); if (n == "." || n == "..") continue;
        if (fd.dwFileAttributes & (FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM)) continue;
        out.push_back({ n, (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0 });
    } while (FindNextFileW(f, &fd));
    FindClose(f);
    return true;
}
static std::string platHomeDir() {
    wchar_t b[MAX_PATH]; DWORD n = GetEnvironmentVariableW(L"USERPROFILE", b, MAX_PATH);
    if (n && n < MAX_PATH) { std::string h = narrow(b); std::string pics = h + "\\Pictures"; DWORD a = GetFileAttributesW(widen(pics).c_str()); if (a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY)) return pics; return h; }
    return "C:\\";
}
static std::string platConfigDir() {
    wchar_t b[MAX_PATH]; DWORD n = GetEnvironmentVariableW(L"APPDATA", b, MAX_PATH);
    std::string d = (n && n < MAX_PATH) ? narrow(b) + "\\ggpaint" : std::string(".");
    CreateDirectoryW(widen(d).c_str(), 0);
    return d;
}
static std::string platPathSep() { return "\\"; }
static void platSleep(int ms) { Sleep(ms); }
static u32 platClipboardSeq() { return (u32)GetClipboardSequenceNumber(); }

static std::vector<std::string> platFontDirs() {
    std::vector<std::string> v; wchar_t b[MAX_PATH];
    DWORD n = GetEnvironmentVariableW(L"WINDIR", b, MAX_PATH); v.push_back((n && n < MAX_PATH) ? narrow(b) + "\\Fonts" : std::string("C:\\Windows\\Fonts"));
    n = GetEnvironmentVariableW(L"LOCALAPPDATA", b, MAX_PATH); if (n && n < MAX_PATH) v.push_back(narrow(b) + "\\Microsoft\\Windows\\Fonts");   // fonts installed just for this user
    return v;
}
static bool platClipboardSetText(const std::string& s) {
    if (!OpenClipboard(g_hwnd)) return false;
    EmptyClipboard(); std::wstring w = widen(s);
    HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, (w.size() + 1) * sizeof(wchar_t));
    if (g) { wchar_t* p = (wchar_t*)GlobalLock(g); memcpy(p, w.c_str(), (w.size() + 1) * sizeof(wchar_t)); GlobalUnlock(g); SetClipboardData(CF_UNICODETEXT, g); }
    CloseClipboard(); return g != 0;
}
static bool platClipboardGetText(std::string& out) {
    if (!IsClipboardFormatAvailable(CF_UNICODETEXT) || !OpenClipboard(g_hwnd)) return false;
    bool ok = false; HANDLE g = GetClipboardData(CF_UNICODETEXT);
    if (g) { const wchar_t* p = (const wchar_t*)GlobalLock(g); if (p) { out = narrow(p); ok = true; } GlobalUnlock(g); }
    CloseClipboard(); return ok;
}
static bool platClipboardSetImage(const u32* px, int w, int h) {
    if (!OpenClipboard(g_hwnd)) return false;
    EmptyClipboard();
    size_t sz = sizeof(BITMAPINFOHEADER) + (size_t)w * h * 4;
    HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, sz);
    if (g) {
        u8* p = (u8*)GlobalLock(g);
        BITMAPINFOHEADER bi = {}; bi.biSize = sizeof bi; bi.biWidth = w; bi.biHeight = h; bi.biPlanes = 1; bi.biBitCount = 32; bi.biCompression = BI_RGB;
        memcpy(p, &bi, sizeof bi); u8* d = p + sizeof bi;
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
            u32 c = px[(size_t)(h - 1 - y) * w + x]; u8* o = d + ((size_t)y * w + x) * 4;
            o[0] = (u8)CB(c); o[1] = (u8)CG(c); o[2] = (u8)CR(c); o[3] = (u8)CA(c);
        }
        GlobalUnlock(g); SetClipboardData(CF_DIB, g);
    }
    CloseClipboard();
    return g != 0;
}
static bool platClipboardGetImage(std::vector<u32>& out, int& w, int& h) {
    if (!IsClipboardFormatAvailable(CF_DIB) || !OpenClipboard(g_hwnd)) return false;
    bool ok = false; HANDLE g = GetClipboardData(CF_DIB);
    if (g) {
        u8* p = (u8*)GlobalLock(g); SIZE_T sz = GlobalSize(g);
        if (p && sz >= sizeof(BITMAPINFOHEADER)) {
            BITMAPINFOHEADER bi; memcpy(&bi, p, sizeof bi);
            int bw = bi.biWidth, bh = bi.biHeight; bool topDown = bh < 0; if (bh < 0) bh = -bh;
            int bpp = bi.biBitCount;
            size_t off = bi.biSize + (bi.biCompression == BI_BITFIELDS && bi.biSize == 40 ? 12 : 0);
            if (bpp <= 8) off += (size_t)(bi.biClrUsed ? bi.biClrUsed : (1u << bpp)) * 4;
            size_t stride = (((size_t)bw * bpp + 31) / 32) * 4;
            if ((bpp == 24 || bpp == 32) && bw > 0 && bh > 0 && bw <= 16384 && bh <= 16384 && off + stride * bh <= sz) {
                w = bw; h = bh; out.assign((size_t)w * h, 0); bool anyA = false;
                for (int y = 0; y < h; y++) {
                    const u8* row = p + off + stride * (topDown ? y : h - 1 - y);
                    for (int x = 0; x < w; x++) {
                        const u8* s = row + x * (bpp / 8); int a = bpp == 32 ? s[3] : 255; if (a) anyA = true;
                        out[(size_t)y * w + x] = RGBA(s[2], s[1], s[0], a);
                    }
                }
                if (!anyA) for (auto& c : out) c |= 0xff000000u;
                ok = true;
            }
        }
        GlobalUnlock(g);
    }
    CloseClipboard();
    return ok;
}

static void* platVulkanLib() { return (void*)LoadLibraryA("vulkan-1.dll"); }
static void* platVulkanSym(void* lib, const char* name) { return (void*)GetProcAddress((HMODULE)lib, name); }
static const char* platSurfaceExt() { return "VK_KHR_win32_surface"; }
