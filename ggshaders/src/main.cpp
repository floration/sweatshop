// main.cpp - ggshaders: a catalog of shaders and effects, a board of nodes to build new ones, and Vulkan code as the result.
#include "selftest.h"
#include <windowsx.h>

static FILE* g_log;
static bool g_test;
static std::mutex g_logLock;
void logf_(const char* fmt, ...) {
    if (!g_log) return;
    std::lock_guard<std::mutex> l(g_logLock);
    va_list a;
    va_start(a, fmt);
    vfprintf(g_log, fmt, a);
    va_end(a);
    fputc('\n', g_log);
    fflush(g_log);
}
void fatal(const char* fmt, ...) {
    char b[2048];
    va_list a;
    va_start(a, fmt);
    vsnprintf(b, sizeof b, fmt, a);
    va_end(a);
    LOG("FATAL: %s", b);
    if (!g_test) MessageBoxA(0, b, "ggshaders", MB_ICONERROR);
    ExitProcess(3);
}
static std::string resource(int id) {
    HRSRC h = FindResourceA(0, MAKEINTRESOURCEA(id), MAKEINTRESOURCEA(10));
    if (!h) fatal("Something is missing in the exe (%d)", id);
    std::string s((const char*)LockResource(LoadResource(0, h)), SizeofResource(0, h));
    replaceAll(s, "\r", "");
    return s;
}
static double now_() {
    LARGE_INTEGER a, f;
    QueryPerformanceCounter(&a);
    QueryPerformanceFrequency(&f);
    return (double)a.QuadPart / f.QuadPart;
}

static HWND g_wnd;
static Input g_in;
static bool g_sized = true, g_focus = true;
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    auto let = [&] {
        if (!g_in.down && !g_in.rdown && !g_in.mdown) ReleaseCapture();
    };
    switch (m) {
    case WM_DESTROY: PostQuitMessage(0); return 0;
    case WM_SIZE: g_sized = true; return 0;
    case WM_ACTIVATE: g_focus = LOWORD(wp) != WA_INACTIVE; return 0;
    case WM_ERASEBKGND: return 1;
    case WM_GETMINMAXINFO: {
        MINMAXINFO* i = (MINMAXINFO*)lp;
        i->ptMinTrackSize.x = tmin((int)(1116 * A.k), GetSystemMetrics(SM_CXSCREEN));
        i->ptMinTrackSize.y = tmin((int)(680 * A.k), GetSystemMetrics(SM_CYSCREEN));
        return 0;
    }
    case WM_DPICHANGED: {
        RECT* r = (RECT*)lp;
        SetWindowPos(h, 0, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE);
        g_sized = true;
        return 0;
    }
    case WM_MOUSEMOVE:
        g_in.x = (float)GET_X_LPARAM(lp);
        g_in.y = (float)GET_Y_LPARAM(lp);
        return 0;
    case WM_LBUTTONDBLCLK: g_in.dbl = true; // and it is a press as well
    case WM_LBUTTONDOWN:
        g_in.down = g_in.pressed = true;
        SetCapture(h);
        return 0;
    case WM_LBUTTONUP:
        g_in.down = false;
        g_in.released = true;
        let();
        return 0;
    case WM_RBUTTONDBLCLK:
    case WM_RBUTTONDOWN:
        g_in.rdown = g_in.rpressed = true;
        SetCapture(h);
        return 0;
    case WM_RBUTTONUP:
        g_in.rdown = false;
        let();
        return 0;
    case WM_MBUTTONDBLCLK:
    case WM_MBUTTONDOWN:
        g_in.mdown = g_in.mpressed = true;
        SetCapture(h);
        return 0;
    case WM_MBUTTONUP:
        g_in.mdown = false;
        let();
        return 0;
    case WM_CAPTURECHANGED:
        if ((HWND)lp != h) {
            if (g_in.down) g_in.released = true;
            g_in.down = g_in.rdown = g_in.mdown = false;
        }
        return 0;
    case WM_MOUSEWHEEL: g_in.wheel += GET_WHEEL_DELTA_WPARAM(wp) / 120.0f; return 0;
    case WM_CHAR: g_in.chars.push_back((int)wp); return 0;
    case WM_DROPFILES: {
        HDROP d = (HDROP)wp;
        wchar_t p[2048];
        UINT n = DragQueryFileW(d, 0xffffffff, 0, 0);
        for (UINT i = 0; i < n; i++)
            if (DragQueryFileW(d, i, p, 2048)) A.dropFile(utf8(p));
        DragFinish(d);
        return 0;
    }
    case WM_KEYDOWN:
        if ((lp & 0x40000000) && wp != 'Z' && wp != 'Y') return 0; // held down: only undo repeats
        g_in.keys.push_back((int)wp);
        return 0;
    }
    return DefWindowProcW(h, m, wp, lp);
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    wchar_t me[MAX_PATH];
    GetModuleFileNameW(0, me, MAX_PATH);
    g_dir = utf8(me);
    g_dir.resize(g_dir.find_last_of('\\') + 1);
    for (int i = 0; i < LIB_N; i++) A.libText[i] = resource(100 + i);
    A.docs = resource(200);
    A.effects = resource(201);
    g_runtime = resource(202);
    A.example = resource(203);
    std::string args = cmd ? cmd : "", t;
    size_t ta = args.find("--test");
    if (ta != std::string::npos) {
        g_test = true;
        folder(g_dir + "test_results");
        g_log = _wfopen(wide(g_dir + "test_results\\ggshaders.log").c_str(), L"w");
        int bad = selfTest(args.substr(ta + 6));
        fflush(0);
        ExitProcess(bad ? 1 : 0);
    }
    bool validate = args.find("--validate") != std::string::npos;
    if (validate) g_log = _wfopen(wide(g_dir + "ggshaders.log").c_str(), L"w");
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    WNDCLASSW wc = {};
    wc.style = CS_DBLCLKS;
    wc.lpfnWndProc = proc;
    wc.hInstance = hi;
    wc.hCursor = LoadCursor(0, IDC_ARROW);
    wc.hIcon = LoadIcon(0, IDI_APPLICATION);
    wc.lpszClassName = L"ggshaders";
    RegisterClassW(&wc);
    float dpi = GetDpiForSystem() / 96.0f;
    RECT wa;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    int ww = tmin((int)(1600 * dpi), (int)(wa.right - wa.left)), wh = tmin((int)(940 * dpi), (int)(wa.bottom - wa.top));
    g_wnd = CreateWindowExW(WS_EX_ACCEPTFILES, L"ggshaders", L"ggshaders", WS_OVERLAPPEDWINDOW, wa.left + (wa.right - wa.left - ww) / 2, wa.top + (wa.bottom - wa.top - wh) / 2, ww, wh, 0, 0, hi, 0);
    if (!g_wnd) fatal("Could not open a window");
    A.r.init(g_wnd, hi, validate);
    A.start();
    Graph first;
    if (readFile(g_dir + "session.ggs", t) && first.read(t) && !first.n.empty()) A.g = first;
    else if (!g_presets.empty()) makePreset(g_presets[0], A.g);
    A.stageWas = -2;
    A.w.start(&A.r, tmax(1, tmin(3, (int)std::thread::hardware_concurrency() / 4)));
    ShowWindow(g_wnd, SW_SHOW);
    double last = now_(), fpsT = last;
    int frames = 0;
    for (;;) {
        g_in.pressed = g_in.released = g_in.rpressed = g_in.mpressed = g_in.dbl = false;
        g_in.wheel = 0;
        g_in.chars.clear();
        g_in.keys.clear();
        MSG m;
        while (PeekMessageW(&m, 0, 0, 0, PM_REMOVE)) {
            if (m.message == WM_QUIT) goto quit;
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
        if (g_sized || A.r.dirty) {
            RECT rc;
            GetClientRect(g_wnd, &rc);
            if (rc.right < 16 || rc.bottom < 16 || !A.r.makeSwap()) {
                Sleep(60);
                continue;
            }
            g_sized = false;
            A.size(A.r.W, A.r.H, tmax(1.0f, floorf(GetDpiForWindow(g_wnd) / 96.0f * 4 + .5f) / 4));
        }
        double n = now_();
        float dt = tmin((float)(n - last), .1f);
        last = n;
        if (++frames && n - fpsT > .5) {
            A.fps = (float)(frames / (n - fpsT));
            frames = 0;
            fpsT = n;
        }
        g_in.ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
        g_in.shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
        A.step(g_in, dt);
        if (A.xasked >= 0) {
            SetCursor(LoadCursor(0, IDC_WAIT));
            A.doExport(A.xasked);
            A.xasked = -1;
        }
        A.prepare();
        A.r.draw(A.ui.v, [&](VkCommandBuffer c, int res) { return A.draw(c, res); });
        if (!g_focus) Sleep(60);
    }
quit:
    writeFile(g_dir + "session.ggs", A.g.write());
    A.w.stop();
    vkDeviceWaitIdle(A.r.dev);
    LOG("validation errors: %d", g_vkErrors);
    fflush(0);
    ExitProcess(0);
}
