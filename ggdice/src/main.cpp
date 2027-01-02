// ggdice - a studio for making shiny board game dice. Windows, Vulkan, no libraries.
#include "test.h"

static int uiScale(int h) { return h >= 1900 ? 2 : 1; }
static bool g_boot = false;   // the graphics driver is still translating the shaders, on a thread of its own, so that the window stays alive
static void bootText(HWND w) { PAINTSTRUCT ps; HDC dc = BeginPaint(w, &ps); RECT r; GetClientRect(w, &r); FillRect(dc, &r, (HBRUSH)GetStockObject(BLACK_BRUSH)); SetBkMode(dc, TRANSPARENT); SetTextColor(dc, RGB(207, 184, 142)); DrawTextW(dc, L"Lighting the furnace... (this takes a while, but only the very first time)", -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE); EndPaint(w, &ps); }
static LRESULT CALLBACK wndProc(HWND w, UINT m, WPARAM a, LPARAM l) {
    if (g_boot) { if (m == WM_PAINT) { bootText(w); return 0; } if (m == WM_SIZE) { InvalidateRect(w, 0, FALSE); return 0; } if (m == WM_DESTROY) ExitProcess(0); if (m == WM_GETMINMAXINFO) { ((MINMAXINFO*)l)->ptMinTrackSize = { 1240, 800 }; return 0; } return DefWindowProcW(w, m, a, l); }
    Input& in = ui.in; RECT r; GetClientRect(w, &r); int k = uiScale(r.bottom); auto pos = [&]() { in.mx = GET_X_LPARAM(l) / k; in.my = GET_Y_LPARAM(l) / k; A.wantFrame = true; };
    switch (m) {
    case WM_DESTROY: PostQuitMessage(0); return 0;
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: ValidateRect(w, 0); A.wantFrame = true; return 0;
    case WM_SIZE: A.wantFrame = true; return 0;
    case WM_GETMINMAXINFO: ((MINMAXINFO*)l)->ptMinTrackSize = { 1240, 800 }; return 0;
    case WM_MOUSEMOVE: pos(); return 0;
    case WM_LBUTTONDOWN: pos(); in.down = in.press = true; SetCapture(w); return 0;
    case WM_LBUTTONUP: pos(); if (in.down) in.release = true; in.down = false; if (!in.rdown) ReleaseCapture(); return 0;
    case WM_RBUTTONDOWN: case WM_MBUTTONDOWN: pos(); in.rdown = in.rpress = true; SetCapture(w); return 0;
    case WM_RBUTTONUP: case WM_MBUTTONUP: pos(); in.rdown = false; if (!in.down) ReleaseCapture(); return 0;
    case WM_CAPTURECHANGED: if ((HWND)l != w) { if (in.down) in.release = true; in.down = in.rdown = false; A.wantFrame = true; } return 0;
    case WM_MOUSEWHEEL: { static int acc = 0; acc += GET_WHEEL_DELTA_WPARAM(a); in.wheel += acc / WHEEL_DELTA; acc %= WHEEL_DELTA; A.wantFrame = true; return 0; }
    case WM_KEYDOWN: in.keys.push_back((int)a); A.wantFrame = true; return 0;
    case WM_CHAR: if (a < 128) in.chars.push_back((char)a); A.wantFrame = true; return 0;
    case WM_DROPFILES: { wchar_t b[1024]; if (DragQueryFileW((HDROP)a, 0, b, 1024)) openPath(narrow(b)); DragFinish((HDROP)a); return 0; }
    case WM_SYSCOMMAND: if ((a & 0xFFF0) == SC_KEYMENU) return 0; break;
    }
    return DefWindowProcW(w, m, a, l);
}
int WINAPI WinMain(HINSTANCE inst, HINSTANCE, LPSTR cmd, int) {
    timeBeginPeriod(1);   // waiting for the graphics card otherwise rounds every frame up to the 15.6 ms tick of Windows
    bool test = strstr(cmd, "--test") != nullptr, win = strstr(cmd, "--wintest") != nullptr; if (test || win) { SetPriorityClass(GetCurrentProcess(), IDLE_PRIORITY_CLASS); CreateDirectoryW(L"test_results", 0); g_log = fopen(win ? "test_results\\window.log" : "test_results\\test.log", "w"); A.noShell = true; }
    if (!loadFonts()) LOG("a UI font did not load"); if (test) return runTest();
    typedef BOOL(WINAPI * DpiFn)(HANDLE); if (DpiFn f = (DpiFn)(void*)GetProcAddress(GetModuleHandleA("user32.dll"), "SetProcessDpiAwarenessContext")) f((HANDLE)-4);
    WNDCLASSW wc = {}; wc.lpfnWndProc = wndProc; wc.hInstance = inst; wc.hCursor = LoadCursorW(0, (LPCWSTR)IDC_ARROW); wc.hIcon = LoadIconW(0, (LPCWSTR)IDI_APPLICATION); wc.lpszClassName = L"ggdice"; RegisterClassW(&wc);
    RECT wa; SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0); int w = std::min(1680, (int)(wa.right - wa.left)), h = std::min(980, (int)(wa.bottom - wa.top)); HWND hw = CreateWindowW(L"ggdice", L"ggdice", WS_OVERLAPPEDWINDOW, wa.left + (wa.right - wa.left - w) / 2, wa.top + (wa.bottom - wa.top - h) / 2, w, h, 0, 0, inst, 0); A.hwnd = hw;
    g_boot = true; if (!win) { ShowWindow(hw, SW_SHOW); UpdateWindow(hw); }
    if (win) V.cacheFile = "test_results\\shaders.bin"; else { findHome(); if (!A.home.empty()) V.cacheFile = A.home + "shaders.bin"; }
    bool up = false; { std::atomic<bool> there{ false }; std::thread bt([&] { up = vkInit(hw); there = true; }); MSG bm; while (!there) if (MsgWaitForMultipleObjects(0, 0, FALSE, 15, QS_ALLINPUT) != WAIT_TIMEOUT) while (PeekMessageW(&bm, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&bm); DispatchMessageW(&bm); } bt.join(); g_boot = false; }
    if (!up) { MessageBoxA(hw, ("ggdice needs Vulkan.\n\n" + g_vkErr).c_str(), "ggdice", MB_ICONERROR); return 1; }
    studioInit(); A.rng = Rng(GetTickCount()); srand(GetTickCount()); DragAcceptFiles(hw, TRUE); if (!win) { S.start(); ShowWindow(hw, SW_SHOW); int ac = 0; LPWSTR* av = CommandLineToArgvW(GetCommandLineW(), &ac); if (av && ac > 1) openPath(narrow(av[1])); if (av) LocalFree(av); } MSG msg; int frames = 0;
    for (;;) {
        if (win) { A.wantFrame = true; frames++; if (frames == 15) SetWindowPos(hw, 0, 0, 0, 1300, 820, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE); if (frames == 25) PostMessageW(hw, WM_KEYDOWN, VK_SPACE, 0); if (frames == 40) { check(vkLate(true) && V.late, "the full shader follows"); check(A.w.running || A.showRoll, "the window takes keys"); check(V.ok && !V.imgs.empty() && V.ext.width < 1300 && g_vkErr.empty(), "the swapchain follows a resize"); LOG("gpu %.1f ms a frame, level %d", A.ms, A.level); LOG(g_bad ? "WINDOW TEST FAILED" : "WINDOW TEST PASSED"); break; } }
        // sleeps once the picture is clean and nothing moves; a click and its release always land in separate frames
        // things that move by themselves get 30 pictures a second, and none while somebody works in another window
        auto due = [&]() { if (!V.full && (V.lateDone || nowMs() - A.lastT > 500)) return true; return A.live && GetForegroundWindow() == hw && nowMs() - A.lastT >= 32; }; if (!appBusy() && !A.wantFrame && !due()) MsgWaitForMultipleObjects(0, 0, FALSE, A.live && GetForegroundWindow() == hw ? (DWORD)clampf(33 - (float)(nowMs() - A.lastT), 1, 33) : !V.full ? 100 : A.status.empty() ? 1000 : 250, QS_ALLINPUT);
        bool quit = false; while (PeekMessageW(&msg, 0, 0, 0, PM_REMOVE)) { if (msg.message == WM_QUIT) { quit = true; break; } TranslateMessage(&msg); DispatchMessageW(&msg); if (ui.in.press || ui.in.release || ui.in.rpress) break; } if (quit) break;
        if (IsIconic(hw)) { Sleep(30); continue; } if (!A.status.empty() && nowMs() - A.statusT > 6000) { A.status.clear(); A.wantFrame = true; } if (!A.wantFrame && !appBusy() && !due()) continue;
        Input& in = ui.in; in.shift = GetKeyState(VK_SHIFT) < 0; in.ctrl = GetKeyState(VK_CONTROL) < 0; RECT r; GetClientRect(hw, &r); bool acted = in.press || in.release || !in.keys.empty() || in.wheel; bool ok = r.right > 0 && r.bottom > 0 && appFrame(r.right, r.bottom, uiScale(r.bottom)); A.wantFrame = acted || !ok; in.press = in.release = in.rpress = false; in.wheel = 0; in.keys.clear(); in.chars.clear();
        if (A.quit) break; if (!ok) { if (!g_vkErr.empty()) { MessageBoxA(hw, g_vkErr.c_str(), "ggdice", MB_ICONERROR); return 1; } Sleep(10); }
    }
    opt::save(); keptSave(); if (!V.lateDone) TerminateProcess(GetCurrentProcess(), g_bad ? 1 : 0);   // the driver is still at work on the shader and cannot be interrupted
    vkDeviceWaitIdle(V.dev); S.end(); return g_bad ? 1 : 0;
}
