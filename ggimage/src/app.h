// The window: what each mouse button does, zoom steps, and how big the window is.
#pragma once
#include "resample.h"
#include <windowsx.h>

const double MAX_ZOOM = 64;
const int MIN_SIDE = 32;             // zooming out stops when the longer side gets this small
const UINT WM_REFIT = WM_APP + 1;

// ---- zoom steps

// Lanczos3: four notches double the size, always passing exactly through 100% and "fits the screen"
inline double nextZoom(double z, int dir, double fit, double lowest) {
    double best = 0;
    auto consider = [&](double s) {
        if (dir > 0 ? s > z * 1.000001 && (!best || s < best) : s < z / 1.000001 && s > best) best = s;
    };
    for (int k = -80; k <= 24; k++) {
        double s = std::pow(2.0, k / 4.0);
        if (k != 0 && std::fabs(std::log2(s / fit)) < 0.06) continue;  // no tiny hop next to the fitting size
        consider(s);
    }
    consider(fit);
    if (!best) return z;
    if (dir > 0) return std::max(z, std::min(best, MAX_ZOOM));
    return std::min(z, std::max(best, lowest));
}

// Pixel perfect: 3 means 3x, 1 means 1x, -3 means 1/3. There is no 0, -1 or anything in between
inline double stepZoom(int s) { return s > 0 ? s : 1.0 / -s; }
inline int nearestStep(double z) {
    if (z >= 1) return (int)std::floor(z + 0.5);
    int n = (int)std::floor(1 / z + 0.5);
    return n <= 1 ? 1 : -n;
}
inline int nextStep(int s, int dir) {
    if (dir > 0) return s == -2 ? 1 : s + 1;
    return s == 1 ? -2 : s - 1;
}

struct App {
    HWND wnd = nullptr;
    Loader loader;
    int index = -1;
    ImagePtr img;

    bool pixel = false;
    double zoom = 1;    // used by Lanczos3
    int step = 1;       // used by pixel perfect
    View view;

    int cw = 1, ch = 1;  // client size
    HDC mem = nullptr;
    HBITMAP dib = nullptr;
    uint32_t* bits = nullptr;
    int bw = 0, bh = 0;
    bool dirty = true;

    POINT home = {};           // where the middle of the window belongs
    bool handSized = false;    // someone dragged the window's edge: leave its size alone until the next image
    bool placing = false, inMove = false, wasMax = false, refit = false;
    SIZE moveStart = {};

    bool left = false, right = false, panning = false;
    POINT down = {}, panFrom = {};
    int wheel = 0;
    bool testing = false;
    POINT testCursor = {};

    // ---- measures

    POINT cursor() const {
        POINT p = testCursor;
        if (!testing) GetCursorPos(&p);
        return p;
    }
    DWORD style() const { return (DWORD)GetWindowLongW(wnd, GWL_STYLE) & ~(WS_MAXIMIZE | WS_MINIMIZE); }
    RECT frame() const {
        RECT r = {};
        AdjustWindowRectExForDpi(&r, style(), FALSE, (DWORD)GetWindowLongW(wnd, GWL_EXSTYLE), GetDpiForWindow(wnd));
        return r;
    }
    RECT workArea() const {
        MONITORINFO mi = {sizeof mi};
        GetMonitorInfoW(MonitorFromWindow(wnd, MONITOR_DEFAULTTONEAREST), &mi);
        return mi.rcWork;
    }
    // a maximized window hangs over the work area by its invisible border
    RECT maximizedRect() const {
        UINT dpi = GetDpiForWindow(wnd);
        int b = GetSystemMetricsForDpi(SM_CXFRAME, dpi) + GetSystemMetricsForDpi(SM_CXPADDEDBORDER, dpi);
        RECT r = workArea();
        InflateRect(&r, b, b);
        return r;
    }
    SIZE maxClient() const {
        RECT r = maximizedRect(), f = frame();
        return {(r.right - r.left) - (f.right - f.left), (r.bottom - r.top) - (f.bottom - f.top)};
    }
    SIZE minClient() const {
        int dpi = (int)GetDpiForWindow(wnd);
        return {MulDiv(200, dpi, 96), MulDiv(120, dpi, 96)};
    }
    double fitZoom() const {
        SIZE m = maxClient();
        return std::min(1.0, std::min((double)m.cx / img->w, (double)m.cy / img->h));
    }
    int fitStep() const {
        SIZE m = maxClient();
        int n = 1;
        while ((img->w + n - 1) / n > m.cx || (img->h + n - 1) / n > m.cy) n++;
        return n == 1 ? 1 : -n;
    }
    double lowestZoom() const { return std::min(fitZoom(), std::min(1.0, (double)MIN_SIDE / std::max(img->w, img->h))); }
    int lowestStep() const {
        int n = std::max(1, std::max(img->w, img->h) / MIN_SIDE);
        return std::min(fitStep(), n == 1 ? 1 : -n);
    }
    double currentZoom() const { return pixel ? stepZoom(step) : zoom; }
    void measure() {
        if (pixel) {
            view.dw = step > 0 ? img->w * step : (img->w - step - 1) / -step;
            view.dh = step > 0 ? img->h * step : (img->h - step - 1) / -step;
        } else {
            view.dw = std::max(1, (int)std::floor(img->w * zoom + 0.5));
            view.dh = std::max(1, (int)std::floor(img->h * zoom + 0.5));
        }
    }
    bool canPan() const { return view.dw > cw || view.dh > ch; }

    // smaller than the window: in the middle. Bigger: never a gap at an edge
    void settleView() {
        auto axis = [](int o, int d, int c) { return d <= c ? (c - d) / 2 : std::max(c - d, std::min(0, o)); };
        view.ox = axis(view.ox, view.dw, cw);
        view.oy = axis(view.oy, view.dh, ch);
        dirty = true;
        InvalidateRect(wnd, nullptr, FALSE);
    }

    // ---- the window's size

    void readClient() {
        RECT r;
        GetClientRect(wnd, &r);
        cw = std::max(1, (int)r.right);
        ch = std::max(1, (int)r.bottom);
    }

    // Makes the window as big as the image, at most as big as a maximized one. at = where the image's
    // top left corner should end up on screen, or null for the usual place.
    void fitWindow(const POINT* at, bool keepCursorInside) {
        POINT origin = {0, 0};
        if (IsZoomed(wnd) || IsIconic(wnd) || (handSized && at)) {
            ClientToScreen(wnd, &origin);
        } else {
            SIZE hi = maxClient(), lo = minClient();
            SIZE c = {std::min<LONG>(hi.cx, std::max<LONG>(lo.cx, view.dw)), std::min<LONG>(hi.cy, std::max<LONG>(lo.cy, view.dh))};
            RECT f = frame(), big = maximizedRect(), work = workArea();
            LONG W = c.cx + f.right - f.left, H = c.cy + f.bottom - f.top;
            LONG x = home.x - W / 2, y = home.y - H / 2;
            if (at) {
                RECT now;
                GetWindowRect(wnd, &now);
                x = view.dw <= c.cx ? at->x + (view.dw - c.cx) / 2 + f.left : (now.left + now.right - W) / 2;
                y = view.dh <= c.cy ? at->y + (view.dh - c.cy) / 2 + f.top : (now.top + now.bottom - H) / 2;
            }
            x = std::max(big.left, std::min(big.right - W, x));
            y = std::min(big.bottom - H, std::max(work.top, y));
            if (keepCursorInside) {  // or the next click would land on whatever is behind the window
                POINT p = cursor();
                const LONG m = 6;
                LONG l = x - f.left, t = y - f.top;
                l = std::min(p.x - m, std::max(p.x + m - c.cx, l));
                t = std::min(p.y - m, std::max(p.y + m - c.cy, t));
                x = l + f.left;
                y = t + f.top;
            }
            placing = true;
            SetWindowPos(wnd, nullptr, x, y, W, H, SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOCOPYBITS);
            placing = false;
            readClient();
            ClientToScreen(wnd, &origin);
        }
        if (at) {
            view.ox = at->x - origin.x;
            view.oy = at->y - origin.y;
        }
        settleView();
        title();
        UpdateWindow(wnd);
    }

    void title() {
        const std::wstring& path = loader.files[index];
        size_t cut = path.rfind(L'\\');
        std::wstring folder = path.substr(0, cut);
        std::wstring name = path.substr(cut + 1) + L" in " + folder.substr(folder.rfind(L'\\') + 1);
        wchar_t rest[160], z[40];
        if (pixel && step < 0) swprintf(z, 40, L"1/%dx pixel perfect", -step);
        else if (pixel) swprintf(z, 40, L"%dx pixel perfect", step);
        else swprintf(z, 40, zoom < 0.1 ? L"%.1f%% lanczos3" : L"%.0f%% lanczos3", zoom * 100);
        swprintf(rest, 160, L", image %d/%d, %dx%d, %ls", index + 1, (int)loader.files.size(), img->w, img->h, z);
        SetWindowTextW(wnd, (name + rest).c_str());
    }

    // ---- what the mouse does

    // Shows the first readable image from i on, going in direction dir. False if there is none
    bool show(int i, int dir, bool keepCursorInside) {
        int n = (int)loader.files.size();
        HCURSOR old = SetCursor(LoadCursorW(nullptr, IDC_WAIT));
        ImagePtr found;
        for (int tries = 0; tries < n && !found; tries++, i += dir) {
            i = ((i % n) + n) % n;
            found = loader.get(i);
            if (found) break;
        }
        SetCursor(old);
        if (!found) return false;
        img = found;
        index = i;
        loader.settle(index, *img);
        handSized = false;
        if (pixel) step = fitStep(); else zoom = fitZoom();
        measure();
        view.ox = view.oy = 0;
        fitWindow(nullptr, keepCursorInside);
        return true;
    }

    // Changes the size but keeps the spot under the pointer where it is
    template <class F> void rescale(F change) {
        RECT c;
        POINT origin = {0, 0}, p = cursor();
        ClientToScreen(wnd, &origin);
        GetClientRect(wnd, &c);
        double mx = std::max(0L, std::min(c.right, p.x - origin.x)), my = std::max(0L, std::min(c.bottom, p.y - origin.y));
        double fx = std::max(0.0, std::min(1.0, (mx - view.ox) / view.dw)), fy = std::max(0.0, std::min(1.0, (my - view.oy) / view.dh));
        change();
        measure();
        POINT at = {(LONG)std::floor(origin.x + mx - fx * view.dw + 0.5), (LONG)std::floor(origin.y + my - fy * view.dh + 0.5)};
        fitWindow(&at, true);
    }
    void notch(int dir) {
        if (pixel) {
            int s = std::max(lowestStep(), std::min((int)MAX_ZOOM, nextStep(step, dir)));
            if (s != step) rescale([&] { step = s; });
        } else {
            double z = nextZoom(zoom, dir, fitZoom(), lowestZoom());
            if (z != zoom) rescale([&] { zoom = z; });
        }
    }
    void toggleFilter() {
        rescale([&] {
            if (pixel) zoom = stepZoom(step);
            else step = std::max(lowestStep(), std::min((int)MAX_ZOOM, nearestStep(zoom)));
            pixel = !pixel;
        });
    }

    // ---- drawing

    void render() {
        if (bw != cw || bh != ch || !dib) {
            if (!mem) mem = CreateCompatibleDC(nullptr);
            BITMAPINFO bi = {};
            bi.bmiHeader.biSize = sizeof bi.bmiHeader;
            bi.bmiHeader.biWidth = cw;
            bi.bmiHeader.biHeight = -ch;
            bi.bmiHeader.biPlanes = 1;
            bi.bmiHeader.biBitCount = 32;
            void* p = nullptr;
            HBITMAP fresh = CreateDIBSection(nullptr, &bi, DIB_RGB_COLORS, &p, nullptr, 0);
            if (!fresh) return;
            SelectObject(mem, fresh);
            if (dib) DeleteObject(dib);
            dib = fresh;
            bits = (uint32_t*)p;
            bw = cw;
            bh = ch;
            dirty = true;
        }
        if (!dirty || !img) return;
        dirty = false;
        GdiFlush();
        Target t = {bits, bw, bh};
        if (pixel) drawPixels(*img, view, step, t);
        else if (view.dw == img->w && view.dh == img->h) drawPixels(*img, view, 1, t);  // 100%: Lanczos changes nothing
        else drawLanczos(*img, view, t);
    }

    LRESULT message(HWND h, UINT m, WPARAM w, LPARAM l) {
        switch (m) {
        case WM_ERASEBKGND: return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC dc = BeginPaint(h, &ps);
            render();
            if (dib) BitBlt(dc, 0, 0, bw, bh, mem, 0, 0, SRCCOPY);
            EndPaint(h, &ps);
            return 0;
        }
        case WM_GETMINMAXINFO: {
            RECT f = frame();
            SIZE c = minClient();
            ((MINMAXINFO*)l)->ptMinTrackSize = {c.cx + f.right - f.left, c.cy + f.bottom - f.top};
            return 0;
        }
        case WM_SIZE:
            if (w == SIZE_MINIMIZED) return 0;
            if (w == SIZE_MAXIMIZED) wasMax = true;
            else if (wasMax) {
                wasMax = false;
                refit = true;
                PostMessageW(h, WM_REFIT, 0, 0);
            }
            readClient();
            if (img && !placing) settleView();
            return 0;
        case WM_ENTERSIZEMOVE: {
            RECT r;
            GetWindowRect(h, &r);
            moveStart = {r.right - r.left, r.bottom - r.top};
            inMove = true;
            return 0;
        }
        case WM_EXITSIZEMOVE: {
            inMove = false;
            if (IsZoomed(h)) return 0;
            RECT r;
            GetWindowRect(h, &r);
            home = {(r.left + r.right) / 2, (r.top + r.bottom) / 2};
            if (refit) PostMessageW(h, WM_REFIT, 0, 0);
            else if (r.right - r.left != moveStart.cx || r.bottom - r.top != moveStart.cy) handSized = true;
            return 0;
        }
        case WM_REFIT:  // no longer maximized: back to the size of the image being shown now
            if (!refit || inMove || !img) return 0;
            refit = false;
            handSized = false;
            fitWindow(nullptr, false);
            return 0;
        case WM_DPICHANGED: {
            const RECT* r = (const RECT*)l;
            SetWindowPos(h, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE);
            return 0;
        }

        case WM_LBUTTONDOWN:
            left = true;
            panning = false;
            down = {GET_X_LPARAM(l), GET_Y_LPARAM(l)};
            panFrom = {view.ox, view.oy};
            SetCapture(h);
            return 0;
        case WM_MOUSEMOVE: {
            if (!left) return 0;
            int dx = GET_X_LPARAM(l) - down.x, dy = GET_Y_LPARAM(l) - down.y;
            if (!panning && canPan() && std::max(abs(dx), abs(dy)) > 5) {
                panning = true;
                SetCursor(LoadCursorW(nullptr, IDC_SIZEALL));
            }
            if (panning) {
                view.ox = panFrom.x + dx;
                view.oy = panFrom.y + dy;
                settleView();
                UpdateWindow(h);
            }
            return 0;
        }
        case WM_LBUTTONUP: {
            bool click = left && !panning;
            left = panning = false;
            ReleaseCapture();
            if (click) show(index - 1, -1, true);
            return 0;
        }
        case WM_CAPTURECHANGED:
            left = panning = false;
            return 0;
        case WM_RBUTTONDOWN:
            right = true;
            return 0;
        case WM_RBUTTONUP:
            if (right && !left) show(index + 1, 1, true);
            right = false;
            return 0;
        case WM_MBUTTONDOWN:
            if (!left) toggleFilter();
            return 0;
        case WM_MOUSEWHEEL: {
            int d = GET_WHEEL_DELTA_WPARAM(w);
            if (left) return 0;
            if ((d > 0) != (wheel > 0)) wheel = 0;
            wheel += d;
            for (; wheel >= WHEEL_DELTA; wheel -= WHEEL_DELTA) notch(1);
            for (; wheel <= -WHEEL_DELTA; wheel += WHEEL_DELTA) notch(-1);
            return 0;
        }
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        }
        return DefWindowProcW(h, m, w, l);
    }

    static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
        App* a = (App*)GetWindowLongPtrW(h, GWLP_USERDATA);
        if (m == WM_NCCREATE) {
            a = (App*)((CREATESTRUCTW*)l)->lpCreateParams;
            a->wnd = h;
            SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)a);
        }
        return a ? a->message(h, m, w, l) : DefWindowProcW(h, m, w, l);
    }

    // Not visible yet
    bool create(DWORD extraStyle = 0) {
        WNDCLASSW wc = {};
        wc.lpfnWndProc = proc;
        wc.hInstance = GetModuleHandleW(nullptr);
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
        wc.lpszClassName = L"ggimage";
        RegisterClassW(&wc);
        // starts on the screen the pointer is on
        MONITORINFO mi = {sizeof mi};
        GetMonitorInfoW(MonitorFromPoint(cursor(), MONITOR_DEFAULTTOPRIMARY), &mi);
        RECT r = mi.rcWork;
        home = {(r.left + r.right) / 2, (r.top + r.bottom) / 2};
        CreateWindowExW(0, L"ggimage", L"ggimage", WS_OVERLAPPEDWINDOW | extraStyle, home.x - 200, home.y - 150, 400, 300, nullptr, nullptr, wc.hInstance, this);
        if (wnd) readClient();
        return wnd != nullptr;
    }
};

// Empty when cancelled
inline std::wstring pickFolder() {
    Com<IFileOpenDialog> dlg;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(dlg.put())))) return L"";
    DWORD o = 0;
    dlg->GetOptions(&o);
    dlg->SetOptions(o | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM);
    dlg->SetTitle(L"Pick a folder with images");
    Com<IShellItem> item;
    PWSTR path = nullptr;
    if (dlg->Show(nullptr) != S_OK || FAILED(dlg->GetResult(item.put())) || FAILED(item->GetDisplayName(SIGDN_FILESYSPATH, &path))) return L"";
    std::wstring s = path;
    CoTaskMemFree(path);
    return s;
}
