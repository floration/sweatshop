// ggmap - a grid based level editor for Quake style games. Windows, Vulkan, no libraries.
#define NOMINMAX
#include <winsock2.h>   /* has to come before windows.h */
#include "test.h"

static int g_scale = 0;   // 0: picked from the window height
static int uiScale(int h) { return g_scale ? g_scale : h >= 1900 ? 2 : 1; }
static bool g_hidden = false, g_ask = false; static POINT g_back = {};

// A hidden pointer never leaves the window. Checked every frame, because other programs can drop the lock.
static bool inFront() { return !g_hidden && GetForegroundWindow() == A.hwnd && !IsIconic(A.hwnd); }
static void keepPointer(bool hide) {
    static bool on = false; HWND w = A.hwnd; if (!inFront()) hide = false; if (!hide) { if (on) { ClipCursor(0); if (inFront()) SetCursorPos(g_back.x, g_back.y); SetCursor(LoadCursorW(0, (LPCWSTR)IDC_ARROW)); } on = false; return; }
    RECT r, c; GetClientRect(w, &r); MapWindowPoints(w, 0, (POINT*)&r, 2); POINT m = { (r.left + r.right) / 2, (r.top + r.bottom) / 2 }, p; if (!on) { if (!GetCursorPos(&g_back) || !PtInRect(&r, g_back)) g_back = m; } if (!on || !GetClipCursor(&c) || !EqualRect(&c, &r)) ClipCursor(&r); on = true; SetCursor(0); if (!GetCursorPos(&p) || p.x != m.x || p.y != m.y) SetCursorPos(m.x, m.y);
}

static LRESULT CALLBACK wndProc(HWND w, UINT m, WPARAM a, LPARAM l) {
    Input& in = ui.in; RECT r; GetClientRect(w, &r); int k = uiScale(r.bottom); bool cap = captured();
    auto pos = [&]() { if (!cap) { in.mx = GET_X_LPARAM(l) / k; in.my = GET_Y_LPARAM(l) / k; } A.wantFrame = true; };
    switch (m) {
    case WM_APP: A.wantFrame = true; return 0;   // the worker finished something
    case WM_CLOSE: g_ask = true; A.wantFrame = true; return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: ValidateRect(w, 0); A.wantFrame = true; return 0;
    case WM_SIZE: A.wantFrame = true; return 0;
    case WM_GETMINMAXINFO: ((MINMAXINFO*)l)->ptMinTrackSize = { 1236, 760 }; return 0;
    case WM_SETCURSOR: if (LOWORD(l) == HTCLIENT) { SetCursor(cap && inFront() ? 0 : LoadCursorW(0, (LPCWSTR)IDC_ARROW)); return TRUE; } break;
    case WM_MOUSEACTIVATE: if (cap && LOWORD(l) == HTCLIENT) return MA_ACTIVATEANDEAT; break;
    case WM_INPUT: { RAWINPUT ri; UINT n = sizeof ri; if (cap && inFront() && GetRawInputData((HRAWINPUT)l, RID_INPUT, &ri, &n, sizeof(RAWINPUTHEADER)) != (UINT)-1 && ri.header.dwType == RIM_TYPEMOUSE && !(ri.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE)) { in.dx += ri.data.mouse.lLastX; in.dy += ri.data.mouse.lLastY; } break; }
    case WM_MOUSEMOVE: pos(); return 0;
    case WM_LBUTTONDOWN: pos(); in.down = in.press = true; SetCapture(w); return 0;
    case WM_LBUTTONUP: pos(); if (in.down) in.release = true; in.down = false; if (!in.rdown && !in.mdown) ReleaseCapture(); return 0;
    case WM_RBUTTONDOWN: pos(); in.rdown = in.rpress = true; SetCapture(w); return 0;
    case WM_RBUTTONUP: pos(); in.rdown = false; in.rrelease = true; if (!in.down && !in.mdown) ReleaseCapture(); return 0;
    case WM_MBUTTONDOWN: pos(); in.mdown = true; SetCapture(w); return 0;
    case WM_MBUTTONUP: pos(); in.mdown = false; if (!in.down && !in.rdown) ReleaseCapture(); return 0;
    case WM_CAPTURECHANGED: if ((HWND)l != w) { if (in.down) in.release = true; in.down = in.rdown = in.mdown = false; A.wantFrame = true; } return 0;
    case WM_MOUSEWHEEL: { static int acc = 0; acc += GET_WHEEL_DELTA_WPARAM(a); in.wheel += acc / WHEEL_DELTA; acc %= WHEEL_DELTA; A.wantFrame = true; return 0; }
    case WM_KEYUP: case WM_SYSKEYUP: in.held[a & 255] = false; A.wantFrame = true; return 0;
    case WM_KILLFOCUS: memset(in.held, 0, sizeof in.held); keepPointer(false); A.wantFrame = true; return 0;
    case WM_KEYDOWN: case WM_SYSKEYDOWN: {
        if (m == WM_SYSKEYDOWN && a == VK_F4) break; bool rep = (l & (1 << 30)) != 0; in.held[a & 255] = true; A.wantFrame = true; bool step = a == VK_LEFT || a == VK_RIGHT || a == VK_UP || a == VK_DOWN || a == VK_PRIOR || a == VK_NEXT; if (GetKeyState(VK_CONTROL) < 0 && (a == VK_OEM_PLUS || a == VK_OEM_MINUS)) { g_scale = a == VK_OEM_PLUS ? 2 : 1; return 0; } if (!rep || step) in.keys.push_back((int)a); return 0; }
    case WM_SYSCHAR: return 0;
    case WM_CHAR: if (a < 128) in.chars.push_back((char)a); A.wantFrame = true; return 0;
    case WM_DROPFILES: { HDROP h = (HDROP)a; wchar_t b[2048]; UINT n = DragQueryFileW(h, ~0u, 0, 0); std::vector<std::string> fs; for (UINT i = 0; i < n && i < 16; i++) if (DragQueryFileW(h, i, b, 2048)) fs.push_back(narrow(b)); DragFinish(h); for (auto& f : fs) dropFile(f); A.wantFrame = true; return 0; }
    case WM_SYSCOMMAND: if ((a & 0xFFF0) == SC_KEYMENU) return 0; break;
    }
    return DefWindowProcW(w, m, a, l);
}

int WINAPI WinMain(HINSTANCE inst, HINSTANCE, LPSTR cmd, int) {
    bool cd = strstr(cmd, "--cdcheck") != nullptr, test = cd || strstr(cmd, "--test") != nullptr, win = strstr(cmd, "--wintest") != nullptr; wchar_t ex[1024]; GetModuleFileNameW(0, ex, 1024); std::string dir = narrow(ex); dir = dir.substr(0, dir.find_last_of('\\')); A.dir = dir; CoInitializeEx(0, COINIT_APARTMENTTHREADED);
    int an = 0; LPWSTR* av = CommandLineToArgvW(GetCommandLineW(), &an); std::string file; int port = 0; bool mcp = false, letIn = false; for (int i = 1; av && i < an; i++) { const std::string s = narrow(av[i]); if (s == "--mcp") mcp = true; else if (s == "--ai") letIn = true; else if (s.compare(0, 7, "--port=") == 0) port = atoi(s.c_str() + 7); else if (s.compare(0, 2, "--") && file.empty()) file = s; } if (av) LocalFree(av);
    if (mcp) { std::vector<u8> d; if (readFile(dir + "\\ggmap.cfg", d)) { const std::string s((char*)d.data(), d.size()); for (size_t p = 0; p < s.size();) { const size_t e = std::min(s.size(), s.find('\n', p)); const std::string l = s.substr(p, e - p); p = e + 1; if (l.compare(0, 3, "ai ") == 0) aiConfigLine(l); } } return runMcp(port ? port : g_ai.port); }
    if (test || win) { SetPriorityClass(GetCurrentProcess(), IDLE_PRIORITY_CLASS); CreateDirectoryW(L"test_results", 0); A.noShell = true; g_hidden = true; g_log = fopen(cd ? "test_results\\cdcheck.log" : win ? "test_results\\window.log" : "test_results\\test.log", "w"); A.dir = dir + "\\test_results"; }
    if (!loadPixFont()) LOG("FAIL the UI font did not load"); if (test) { int r = cd ? runCdCheck() : runTest(); genStop(); return r; }
    typedef BOOL(WINAPI * DpiFn)(HANDLE); if (DpiFn f = (DpiFn)(void*)GetProcAddress(GetModuleHandleA("user32.dll"), "SetProcessDpiAwarenessContext")) f((HANDLE)-4);
    WNDCLASSW wc = {}; wc.lpfnWndProc = wndProc; wc.hInstance = inst; wc.hIcon = LoadIconW(0, (LPCWSTR)IDI_APPLICATION); wc.lpszClassName = L"ggmap"; RegisterClassW(&wc);
    RECT wa; SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0); int w = std::min(1680, (int)(wa.right - wa.left)), h = std::min(1000, (int)(wa.bottom - wa.top)); HWND hw = CreateWindowW(L"ggmap", L"ggmap", WS_OVERLAPPEDWINDOW, wa.left + (wa.right - wa.left - w) / 2, wa.top + (wa.bottom - wa.top - h) / 2, w, h, 0, 0, inst, 0); A.hwnd = hw;
    if (!vkInit(hw)) { if (win) { LOG("FAIL vulkan: %s", g_vkErr.c_str()); return 1; } MessageBoxA(hw, ("ggmap needs Vulkan.\n\n" + g_vkErr).c_str(), "ggmap", MB_ICONERROR); return 1; }
    appInit(); if (!win) { RAWINPUTDEVICE rd = { 1, 2, 0, hw }; RegisterRawInputDevices(&rd, 1, sizeof rd); DragAcceptFiles(hw, TRUE); ShowWindow(hw, SW_SHOW); if (!file.empty()) openDoc(file); if (port) g_ai.port = port; if ((g_ai.on || letIn) && !aiServe()) say("AI programs can not connect: %s", g_aiErr.c_str()); }
    MSG msg; int frames = 0; double last = nowMs(); std::string title;
    for (;;) {
        if (win) { A.wantFrame = true; frames++; if (frames == 15) SetWindowPos(hw, 0, 0, 0, 1300, 800, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE); if (frames == 25) { PostMessageW(hw, WM_KEYDOWN, '2', 0); PostMessageW(hw, WM_KEYUP, '2', 0); } if (frames == 40) { check(A.mode == SM_FACE, "the window takes keys"); check(V.ok && !V.imgs.empty() && V.ext.width < 1300 && g_vkErr.empty(), "the swapchain follows a resize"); LOG(g_bad ? "WINDOW TEST FAILED" : "WINDOW TEST PASSED"); break; } }
        static double drawn = 0; const bool drift = !win && skyMoves() && inFront(); const int due = std::max(0, 33 - (int)(nowMs() - drawn));   // a moving sky gets 30 pictures a second
        if (!win && !(wantsFrames() && inFront()) && !A.wantFrame && !(drift && !due)) MsgWaitForMultipleObjects(0, 0, FALSE, drift ? due : A.status.empty() ? 1000 : 250, QS_ALLINPUT);
        if (drift && nowMs() - drawn >= 32) A.wantFrame = true;
        genPoll(); aiPoll();
        // a click and its release always land in separate frames
        bool quit = false; while (PeekMessageW(&msg, 0, 0, 0, PM_REMOVE)) { if (msg.message == WM_QUIT) { quit = true; break; } TranslateMessage(&msg); DispatchMessageW(&msg); if (ui.in.press || ui.in.release || ui.in.rpress) break; } if (quit) break;
        if (g_ask) { g_ask = false; if (okToDrop()) { saveConfig(); keepPointer(false); DestroyWindow(hw); continue; } }
        if (IsIconic(hw)) { keepPointer(false); Sleep(30); continue; } if (!A.status.empty() && nowMs() - A.statusT > 5000) A.wantFrame = true;
        double now = nowMs(); keepPointer(captured()); if (!A.wantFrame && !(wantsFrames() && inFront())) { last = now; continue; } double dt = std::min(.1, (now - last) / 1000); last = drawn = now; A.wantFrame = false; Input& in = ui.in; if (!win) { in.shift = GetKeyState(VK_SHIFT) < 0; in.ctrl = GetKeyState(VK_CONTROL) < 0; in.alt = GetKeyState(VK_MENU) < 0; }
        RECT r; GetClientRect(hw, &r); bool clicked = in.press || in.release || !in.keys.empty() || in.wheel; bool ok = r.right > 0 && r.bottom > 0 && appFrame(r.right, r.bottom, uiScale(r.bottom), dt); in.press = in.release = in.rpress = in.rrelease = false; in.wheel = in.dx = in.dy = 0; in.keys.clear(); in.chars.clear(); if (clicked || !ok) A.wantFrame = true; keepPointer(captured());
        if (!ok) { if (!g_vkErr.empty()) { aiStop(); chatEnd(); genStop(); if (win) { LOG("FAIL %s", g_vkErr.c_str()); return 1; } std::string g = ggmText(false, V3()); writeFile(A.dir + "\\autosave.ggmap", g.data(), g.size()); keepPointer(false); MessageBoxA(hw, (g_vkErr + "\n\nThe map was kept in autosave.ggmap.").c_str(), "ggmap", MB_ICONERROR); return 1; } Sleep(10); }
        std::string t = (A.path.empty() ? "untitled" : leaf(A.path)) + (g_unsaved ? " *" : "") + " - ggmap"; if (t != title) { title = t; SetWindowTextW(hw, widen(t).c_str()); }
    }
    aiStop(); chatEnd(); genStop(); vkDeviceWaitIdle(V.dev); return g_bad ? 1 : 0;
}
