// The window on Windows.
#pragma once
#include "../screen.h"
#include "system.h"
#include <windowsx.h>

class Window {
    static const UINT WM_UNMAXIMIZED = WM_APP + 1;
    WindowEvents* on = nullptr;
    HDC mem = nullptr;
    HBITMAP dib = nullptr;
    uint32_t* bits = nullptr;
    int bw = 0, bh = 0, wheelRest = 0;
    bool wasMax = false, unmax = false, inMove = false, captured = false;
    SIZE moveStart = {};

public:
    HWND wnd = nullptr;
    Size least;                 // smallest client size

    bool create(WindowEvents* events, bool maximized = false) {
        on = events;
        WNDCLASSW wc = {};
        wc.lpfnWndProc = proc;
        wc.hInstance = GetModuleHandleW(nullptr);
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.lpszClassName = L"ggimage";
        RegisterClassW(&wc);
        // on the screen the pointer is on
        POINT p = {};
        GetCursorPos(&p);
        MONITORINFO mi = {sizeof mi};
        GetMonitorInfoW(MonitorFromPoint(p, MONITOR_DEFAULTTOPRIMARY), &mi);
        RECT r = mi.rcWork;
        CreateWindowExW(0, L"ggimage", L"ggimage", WS_OVERLAPPEDWINDOW | (maximized ? WS_MAXIMIZE : 0), (r.left + r.right) / 2 - 200, (r.top + r.bottom) / 2 - 150, 400, 300, nullptr, nullptr, wc.hInstance, this);
        if (wnd) icons();
        return wnd != nullptr;
    }
    // for the title bar and the taskbar, in the sizes of the monitor it is on
    void icons() {
        for (int big : {0, 1}) {
            int n = GetSystemMetricsForDpi(big ? SM_CXICON : SM_CXSMICON, GetDpiForWindow(wnd));
            SendMessageW(wnd, WM_SETICON, big ? ICON_BIG : ICON_SMALL, (LPARAM)LoadImageW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(1), IMAGE_ICON, n, n, LR_SHARED));
        }
    }
    void show() { ShowWindow(wnd, SW_SHOWNORMAL); SetForegroundWindow(wnd); }
    void run() { MSG m; while (GetMessageW(&m, nullptr, 0, 0) > 0) DispatchMessageW(&m); }

    // ---- where and how big
    bool stuck() const { return IsZoomed(wnd) || IsIconic(wnd); }       // maximized: has no size of its own
    Size client() const { RECT r; GetClientRect(wnd, &r); return {std::max(1, (int)r.right), std::max(1, (int)r.bottom)}; }
    Point origin() const { POINT p = {}; ClientToScreen(wnd, &p); return {p.x, p.y}; }
    Point cursor() const { POINT p = {}; GetCursorPos(&p); return {p.x, p.y}; }
    double scale() const { return GetDpiForWindow(wnd) / 96.0; }
    // how far title bar and borders reach over the client area: l and t are negative
    Rect frame() const {
        RECT r = {};
        AdjustWindowRectExForDpi(&r, (DWORD)GetWindowLongW(wnd, GWL_STYLE) & ~(WS_MAXIMIZE | WS_MINIMIZE), FALSE, (DWORD)GetWindowLongW(wnd, GWL_EXSTYLE), GetDpiForWindow(wnd));
        return {r.left, r.top, r.right, r.bottom};
    }
    Rect work() const {
        MONITORINFO mi = {sizeof mi};
        GetMonitorInfoW(MonitorFromWindow(wnd, MONITOR_DEFAULTTONEAREST), &mi);
        return {mi.rcWork.left, mi.rcWork.top, mi.rcWork.right, mi.rcWork.bottom};
    }
    // a maximized window hangs over the work area by its invisible border
    Rect maximized() const {
        UINT dpi = GetDpiForWindow(wnd);
        int b = GetSystemMetricsForDpi(SM_CXFRAME, dpi) + GetSystemMetricsForDpi(SM_CXPADDEDBORDER, dpi);
        Rect r = work();
        return {r.l - b, r.t - b, r.r + b, r.b + b};
    }
    Rect outer() const { RECT r; GetWindowRect(wnd, &r); return {r.left, r.top, r.right, r.bottom}; }
    void place(const Rect& r) { SetWindowPos(wnd, nullptr, r.l, r.t, r.w(), r.h(), SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOCOPYBITS); }

    // ---- what it shows
    void title(const std::string& s) { SetWindowTextW(wnd, widen(s).c_str()); }
    void redraw() { InvalidateRect(wnd, nullptr, FALSE); }
    void redrawNow() { UpdateWindow(wnd); }
    void busy(bool b) { SetCursor(LoadCursorW(nullptr, b ? IDC_WAIT : IDC_ARROW)); }
    void grabbing(bool b) { SetCursor(LoadCursorW(nullptr, b ? IDC_SIZEALL : IDC_ARROW)); }

    // A picture of the client's size to draw into, null if there is no memory
    bool canvas(Target& t) {
        Size c = client();
        if (!dib || bw != c.w || bh != c.h) {
            if (!mem) mem = CreateCompatibleDC(nullptr);
            BITMAPINFO bi = {};
            bi.bmiHeader.biSize = sizeof bi.bmiHeader;
            bi.bmiHeader.biWidth = c.w;
            bi.bmiHeader.biHeight = -c.h;
            bi.bmiHeader.biPlanes = 1;
            bi.bmiHeader.biBitCount = 32;
            void* p = nullptr;
            HBITMAP fresh = CreateDIBSection(nullptr, &bi, DIB_RGB_COLORS, &p, nullptr, 0);
            if (!fresh) return false;
            SelectObject(mem, fresh);
            if (dib) DeleteObject(dib);
            dib = fresh;
            bits = (uint32_t*)p;
            bw = c.w;
            bh = c.h;
        }
        GdiFlush();
        t = {bits, bw, bh};
        return true;
    }

private:
    static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
        Window* a = (Window*)GetWindowLongPtrW(h, GWLP_USERDATA);
        if (m == WM_NCCREATE) {
            a = (Window*)((CREATESTRUCTW*)l)->lpCreateParams;
            a->wnd = h;
            SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)a);
        }
        return a ? a->message(m, w, l) : DefWindowProcW(h, m, w, l);
    }
    LRESULT message(UINT m, WPARAM w, LPARAM l) {
        Point p = {GET_X_LPARAM(l), GET_Y_LPARAM(l)};
        switch (m) {
        case WM_ERASEBKGND: return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC dc = BeginPaint(wnd, &ps);
            Target t;
            if (canvas(t)) { on->paint(t); BitBlt(dc, 0, 0, bw, bh, mem, 0, 0, SRCCOPY); }
            EndPaint(wnd, &ps);
            return 0;
        }
        case WM_GETMINMAXINFO: {
            Rect f = frame();
            ((MINMAXINFO*)l)->ptMinTrackSize = {least.w + f.w(), least.h + f.h()};
            return 0;
        }
        case WM_SIZE:
            if (w == SIZE_MINIMIZED) return 0;
            if (w == SIZE_MAXIMIZED) { wasMax = true; unmax = false; }
            else if (wasMax) { wasMax = false; unmax = true; PostMessageW(wnd, WM_UNMAXIMIZED, 0, 0); }
            on->resized();
            return 0;
        case WM_ENTERSIZEMOVE: {
            RECT r;
            GetWindowRect(wnd, &r);
            moveStart = {r.right - r.left, r.bottom - r.top};
            inMove = true;
            return 0;
        }
        case WM_EXITSIZEMOVE: {
            inMove = false;
            if (IsZoomed(wnd)) return 0;
            RECT r;
            GetWindowRect(wnd, &r);
            on->moved(!unmax && (r.right - r.left != moveStart.cx || r.bottom - r.top != moveStart.cy));
            if (unmax) PostMessageW(wnd, WM_UNMAXIMIZED, 0, 0);
            return 0;
        }
        case WM_UNMAXIMIZED:    // later when the title bar is being dragged
            if (unmax && !inMove) { unmax = false; on->refit(); }
            return 0;
        case WM_DPICHANGED: {
            icons();
            const RECT* r = (const RECT*)l;
            SetWindowPos(wnd, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE);
            return 0;
        }
        case WM_LBUTTONDOWN: captured = true; SetCapture(wnd); on->press(LeftButton, p); return 0;
        case WM_LBUTTONUP:
            if (captured) { captured = false; ReleaseCapture(); on->release(LeftButton, p); }
            return 0;
        case WM_CAPTURECHANGED: if (captured) { captured = false; on->cancel(); } return 0;
        case WM_MBUTTONDOWN: on->press(MiddleButton, p); return 0;
        case WM_RBUTTONDOWN: on->press(RightButton, p); return 0;
        case WM_RBUTTONUP: on->release(RightButton, p); return 0;
        case WM_MOUSEMOVE: on->drag(p); return 0;
        case WM_MOUSEWHEEL: {
            // some wheels send notches in small parts
            int d = GET_WHEEL_DELTA_WPARAM(w);
            if ((d > 0) != (wheelRest > 0)) wheelRest = 0;
            wheelRest += d;
            int n = wheelRest / WHEEL_DELTA;
            wheelRest -= n * WHEEL_DELTA;
            if (n) on->wheel(n);
            return 0;
        }
        case WM_DESTROY: PostQuitMessage(0); return 0;
        }
        return DefWindowProcW(wnd, m, w, l);
    }
};
