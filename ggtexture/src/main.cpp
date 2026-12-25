// ggtexture - a composable, tileable game texture maker. Windows, Vulkan, no libraries.
#include "test.h"

static int g_scale = 0;   // 0: picked from the window height
static int uiScale(int h) { return g_scale ? g_scale : h >= 1900 ? 2 : 1; }

static LRESULT CALLBACK wndProc(HWND w, UINT m, WPARAM a, LPARAM l) {
    Input& in = ui.in; RECT r; GetClientRect(w, &r); int k = uiScale(r.bottom);
    auto pos = [&]() { in.mx = GET_X_LPARAM(l) / k; in.my = GET_Y_LPARAM(l) / k; A.wantFrame = true; };
    switch (m) {
    case WM_DESTROY: PostQuitMessage(0); return 0;
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: ValidateRect(w, 0); A.wantFrame = true; return 0;
    case WM_SIZE: A.wantFrame = true; A.fit = true; return 0;
    case WM_GETMINMAXINFO: ((MINMAXINFO*)l)->ptMinTrackSize = { 1180, 700 }; return 0;
    case WM_MOUSEMOVE: pos(); return 0;
    case WM_LBUTTONDOWN: pos(); in.down = in.press = true; SetCapture(w); return 0;
    case WM_LBUTTONUP: pos(); if (in.down) in.release = true; in.down = false; if (!in.rdown) ReleaseCapture(); return 0;
    case WM_RBUTTONDOWN: case WM_MBUTTONDOWN: pos(); in.rdown = in.rpress = true; SetCapture(w); return 0;
    case WM_RBUTTONUP: case WM_MBUTTONUP: pos(); in.rdown = false; if (!in.down) ReleaseCapture(); return 0;
    case WM_CAPTURECHANGED: if ((HWND)l != w) { if (in.down) in.release = true; in.down = in.rdown = false; A.wantFrame = true; } return 0;
    case WM_MOUSEWHEEL: { static int acc = 0; acc += GET_WHEEL_DELTA_WPARAM(a); in.wheel += acc / WHEEL_DELTA; acc %= WHEEL_DELTA; A.wantFrame = true; return 0; }
    case WM_KEYUP: case WM_SYSKEYUP: in.held[a & 255] = false; return 0;
    case WM_KILLFOCUS: memset(in.held, 0, sizeof in.held); return 0;
    case WM_KEYDOWN: case WM_SYSKEYDOWN: in.held[a & 255] = true; if ((GetKeyState(VK_CONTROL) & 0x8000) && (a == VK_OEM_PLUS || a == VK_OEM_MINUS)) { g_scale = a == VK_OEM_PLUS ? 2 : 1; A.fit = true; } in.keys.push_back((int)a); A.wantFrame = true; if (m == WM_KEYDOWN || a == VK_MENU) return 0; break;
    case WM_CHAR: if (a < 128) in.chars.push_back((char)a); A.wantFrame = true; return 0;
    case WM_SYSCOMMAND: if ((a & 0xFFF0) == SC_KEYMENU) return 0; break;
    }
    return DefWindowProcW(w, m, a, l);
}

// self tests only: a crash is written to the log and ends with a positive exit code, which build.bat can see
static LONG WINAPI crashLog(EXCEPTION_POINTERS* e) {
    char* base = (char*)GetModuleHandleW(0); LOG("FAIL  crashed: code %08X at exe+%llX", (unsigned)e->ExceptionRecord->ExceptionCode, (unsigned long long)((char*)e->ExceptionRecord->ExceptionAddress - base));
    void* st[24]; int n = CaptureStackBackTrace(0, 24, st, 0); for (int i = 0; i < n; i++) LOG("      from exe+%llX", (unsigned long long)((char*)st[i] - base)); ExitProcess(3);
}

int WINAPI WinMain(HINSTANCE inst, HINSTANCE, LPSTR cmd, int) {
    bool test = strstr(cmd, "--test") != nullptr; wchar_t ex[1024]; GetModuleFileNameW(0, ex, 1024); std::string dir = narrow(ex); dir = dir.substr(0, dir.find_last_of('\\')); A.dir = dir;
    bool win = strstr(cmd, "--wintest") != nullptr; if (win) { test = false; A.noShell = true; g_log = fopen("test_results\\window.log", "w"); }
    if (test) { SetPriorityClass(GetCurrentProcess(), IDLE_PRIORITY_CLASS); CreateDirectoryW(L"test_results", 0); g_log = fopen("test_results\\test.log", "w"); }
    if (test || win) SetUnhandledExceptionFilter(crashLog);
    if (!loadPixFont()) LOG("the UI font did not load"); if (!test) loadUserFonts(dir + "\\fonts"); if (test) return runTest();
    typedef BOOL(WINAPI * DpiFn)(HANDLE); if (DpiFn f = (DpiFn)(void*)GetProcAddress(GetModuleHandleA("user32.dll"), "SetProcessDpiAwarenessContext")) f((HANDLE)-4);
    WNDCLASSW wc = {}; wc.lpfnWndProc = wndProc; wc.hInstance = inst; wc.hCursor = LoadCursorW(0, (LPCWSTR)IDC_ARROW); wc.hIcon = LoadIconW(0, (LPCWSTR)IDI_APPLICATION); wc.lpszClassName = L"ggtexture"; RegisterClassW(&wc);
    RECT wa; SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0); int w = std::min(1600, (int)(wa.right - wa.left)), h = std::min(960, (int)(wa.bottom - wa.top)); HWND hw = CreateWindowW(L"ggtexture", L"ggtexture", WS_OVERLAPPEDWINDOW, wa.left + (wa.right - wa.left - w) / 2, wa.top + (wa.bottom - wa.top - h) / 2, w, h, 0, 0, inst, 0); A.hwnd = hw;
    if (!vkInit(hw)) { MessageBoxA(hw, ("ggtexture needs Vulkan.\n\n" + g_vkErr).c_str(), "ggtexture", MB_ICONERROR); return 1; }
    appInit(0, freshSeed()); if (!win) ShowWindow(hw, SW_SHOW); MSG msg; int frames = 0;
    for (;;) {
        if (win) {   // self test of the real window and swapchain, never shown: resize it, send it messages, then close it
            A.wantFrame = true; frames++; if (frames == 15) SetWindowPos(hw, 0, 0, 0, 1300, 760, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE); if (frames == 25) { PostMessageW(hw, WM_KEYDOWN, '2', 0); PostMessageW(hw, WM_KEYUP, '2', 0); } if (frames == 30) { PostMessageW(hw, WM_KEYDOWN, '4', 0); PostMessageW(hw, WM_KEYUP, '4', 0); }
            if (frames >= 40 && (!appBusy() || frames == 200)) { check(A.mode == MO_ROOM, "the window takes keys"); check(V.ok && !V.imgs.empty() && V.ext.width < 1300 && g_vkErr.empty(), "the swapchain follows a resize"); check(!appBusy(), "a whole set renders in the window"); LOG(g_bad ? "WINDOW TEST FAILED" : "WINDOW TEST PASSED"); break; }
        }
        // idle until something happens; a click and its release always land in separate frames
        bool busy = appBusy() || A.wantFrame; if (!busy) MsgWaitForMultipleObjects(0, 0, FALSE, A.status.empty() ? 1000 : 250, QS_ALLINPUT);
        bool quit = false; while (PeekMessageW(&msg, 0, 0, 0, PM_REMOVE)) { if (msg.message == WM_QUIT) { quit = true; break; } TranslateMessage(&msg); DispatchMessageW(&msg); if (ui.in.press || ui.in.release || ui.in.rpress) break; } if (quit) break;
        if (IsIconic(hw)) { Sleep(30); continue; } if (!A.status.empty() && nowMs() - A.statusT > 6000 && A.exAt < 0) { A.status.clear(); A.wantFrame = true; }
        if (!A.wantFrame && !appBusy()) continue; A.wantFrame = false; Input& in = ui.in; in.shift = GetKeyState(VK_SHIFT) < 0; in.ctrl = GetKeyState(VK_CONTROL) < 0; in.alt = GetKeyState(VK_MENU) < 0;
        RECT r; GetClientRect(hw, &r); bool clicked = in.press || in.release || !in.keys.empty() || in.wheel; bool ok = r.right > 0 && r.bottom > 0 && appFrame(r.right, r.bottom, uiScale(r.bottom)); in.press = in.release = in.rpress = false; in.wheel = 0; in.keys.clear(); in.chars.clear(); if (clicked || !ok) A.wantFrame = true;
        if (!ok) { if (!g_vkErr.empty()) { MessageBoxA(hw, g_vkErr.c_str(), "ggtexture", MB_ICONERROR); return 1; } Sleep(10); }
    }
    vkDeviceWaitIdle(V.dev); return g_bad ? 1 : 0;
}
