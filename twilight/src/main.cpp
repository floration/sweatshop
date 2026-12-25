// main.cpp - window, input, files, the main loop, and the --shots self-test.
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <windows.h>
#include <commdlg.h>
#include <objbase.h>
#include <wincodec.h>
#include "editors.h"

static HWND g_wnd; static std::string g_dir; static FILE* g_log; static bool g_shots = false, g_quit = false, g_focus = true, g_captured = false; static int g_fails = 0; static float g_rawX = 0, g_rawY = 0; static bool g_full = false; static WINDOWPLACEMENT g_place = { sizeof(WINDOWPLACEMENT) };

void logf_(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); if (!strncmp(b, "CHECK FAIL", 10)) g_fails++; if (g_log) { fprintf(g_log, "%s\n", b); fflush(g_log); } }
void fatal(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); LOG("FATAL: %s", b); if (!g_shots) MessageBoxA(g_wnd, b, "TWILIGHT", MB_ICONERROR); ExitProcess(1); }

static bool readFile(const std::string& p, std::string& o) { FILE* f = fopen(p.c_str(), "rb"); if (!f) return false; fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET); o.resize(n > 0 ? n : 0); size_t r = n > 0 ? fread(&o[0], 1, n, f) : 0; fclose(f); return r == o.size(); }
static bool writeFile(const std::string& p, const std::string& s) { FILE* f = fopen(p.c_str(), "wb"); if (!f) return false; bool ok = fwrite(s.data(), 1, s.size(), f) == s.size(); ok = fclose(f) == 0 && ok; return ok; }
static std::string projPath() { return g_dir + "twilight_project.twp"; }
static bool saveProject() {   // written beside the old file first, so a crash or a full disk can't lose both
    std::string s = saveString(), tmp = projPath() + ".tmp"; if (!writeFile(tmp, s)) { DeleteFileA(tmp.c_str()); return false; } std::string bak = g_dir + "twilight_project.bak"; CopyFileA(projPath().c_str(), bak.c_str(), FALSE); return MoveFileExA(tmp.c_str(), projPath().c_str(), MOVEFILE_REPLACE_EXISTING) != 0;
}
static bool savePicture(const char* name, int w, int h, const u8* rgba) { CreateDirectoryA((g_dir + "export").c_str(), 0); std::string n; for (const char* c = name; *c; c++) n += isalnum((u8)*c) || *c == ' ' || *c == '-' ? *c : '_'; if (n.empty()) n = "image"; return writePngFile((g_dir + "export\\" + n + ".png").c_str(), w, h, rgba); }
static bool loadPicture(u8* px) {
    if (g_shots) return false; wchar_t path[1024] = L""; OPENFILENAMEW o = {}; o.lStructSize = sizeof o; o.hwndOwner = g_wnd; o.lpstrFilter = L"Pictures\0*.png;*.jpg;*.jpeg;*.bmp;*.gif;*.tif;*.tiff\0All files\0*.*\0"; o.lpstrFile = path; o.nMaxFile = 1024; o.Flags = OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR; bool got = GetOpenFileNameW(&o) != 0; memset(U.down, 0, sizeof U.down); memset(U.key, 0, sizeof U.key); if (!got) return false;
    IWICImagingFactory* f = 0; IWICBitmapDecoder* d = 0; IWICBitmapFrameDecode* fr = 0; IWICFormatConverter* c = 0; IWICBitmapScaler* s = 0; bool ok = false; if (SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, 0, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&f))) && SUCCEEDED(f->CreateDecoderFromFilename(path, 0, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &d)) && SUCCEEDED(d->GetFrame(0, &fr)) && SUCCEEDED(f->CreateBitmapScaler(&s)) && SUCCEEDED(s->Initialize(fr, 64, 64, WICBitmapInterpolationModeFant)) && SUCCEEDED(f->CreateFormatConverter(&c)) && SUCCEEDED(c->Initialize(s, GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, 0, 0, WICBitmapPaletteTypeCustom))) ok = SUCCEEDED(c->CopyPixels(0, 256, 64 * 64 * 4, px));
    if (c) c->Release(); if (s) s->Release(); if (fr) fr->Release(); if (d) d->Release(); if (f) f->Release(); if (!ok) E.say("That picture could not be read"); return ok;
}

static void capture(bool on) { if (on == g_captured || g_shots) return; g_captured = on; if (on) { RECT r; GetClientRect(g_wnd, &r); POINT p = { 0, 0 }; ClientToScreen(g_wnd, &p); OffsetRect(&r, p.x, p.y); ClipCursor(&r); while (ShowCursor(FALSE) >= 0) {} } else { ClipCursor(0); while (ShowCursor(TRUE) < 0) {} } }
// While the pointer is hidden it stays inside the window. Checked every frame: Windows drops the lock whenever another window pops up.
static void keepPointer(HWND w, bool hidden) { static bool on = false; if (GetForegroundWindow() != w || IsIconic(w)) hidden = false; if (!hidden) { if (on) ClipCursor(0); on = false; return; } RECT r, c; GetClientRect(w, &r); MapWindowPoints(w, 0, (POINT*)&r, 2); if (!on || !GetClipCursor(&c) || !EqualRect(&c, &r)) ClipCursor(&r); on = true; }
static void clearInput() { memset(U.down, 0, sizeof U.down); memset(U.key, 0, sizeof U.key); }
static void fullscreen() { LONG st = GetWindowLongA(g_wnd, GWL_STYLE); if (!g_full) { MONITORINFO m = { sizeof m }; GetWindowPlacement(g_wnd, &g_place); GetMonitorInfoA(MonitorFromWindow(g_wnd, MONITOR_DEFAULTTONEAREST), &m); SetWindowLongA(g_wnd, GWL_STYLE, st & ~WS_OVERLAPPEDWINDOW); SetWindowPos(g_wnd, HWND_TOP, m.rcMonitor.left, m.rcMonitor.top, m.rcMonitor.right - m.rcMonitor.left, m.rcMonitor.bottom - m.rcMonitor.top, SWP_FRAMECHANGED); } else { SetWindowLongA(g_wnd, GWL_STYLE, st | WS_OVERLAPPEDWINDOW); SetWindowPlacement(g_wnd, &g_place); SetWindowPos(g_wnd, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED); } g_full = !g_full; }

static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    auto btn = [&](int b, bool d) { if (d) { U.hit[b] = U.down[b] = true; SetCapture(w); } else { if (U.down[b]) U.up[b] = true; U.down[b] = false; if (!U.down[0] && !U.down[1] && !U.down[2]) ReleaseCapture(); } };
    switch (m) {
    case WM_CLOSE: if (!g_shots && (E.unsaved || E.pend)) { capture(false); int r = MessageBoxA(w, "Save your project before closing?", "TWILIGHT", MB_YESNOCANCEL | MB_ICONQUESTION); clearInput(); if (r == IDCANCEL) return 0; if (r == IDYES && !saveProject()) { MessageBoxA(w, "The project could not be saved next to twilight.exe. Nothing was closed.", "TWILIGHT", MB_ICONERROR); return 0; } } g_quit = true; return 0;
    case WM_SIZE: R.dirty = true; return 0;
    case WM_ERASEBKGND: return 1;
    case WM_ACTIVATE: g_focus = LOWORD(wp) != WA_INACTIVE; if (!g_focus) { clearInput(); if (GM.on && !GM.title && !g_shots) GM.paused = true; capture(false); } return 0;
    case WM_MOUSEMOVE: { float s = (float)tmax(1, R.scale), x = floorf((short)LOWORD(lp) / s), y = floorf((short)HIWORD(lp) / s); U.dx += x - U.mx; U.dy += y - U.my; U.mx = x; U.my = y; return 0; }
    case WM_LBUTTONDOWN: btn(0, true); return 0; case WM_LBUTTONUP: btn(0, false); return 0; case WM_RBUTTONDOWN: btn(1, true); return 0; case WM_RBUTTONUP: btn(1, false); return 0; case WM_MBUTTONDOWN: btn(2, true); return 0; case WM_MBUTTONUP: btn(2, false); return 0;
    case WM_MOUSEWHEEL: U.wheel += GET_WHEEL_DELTA_WPARAM(wp) / 120.f; return 0;
    case WM_CHAR: if (wp < 128) U.chars += (char)wp; return 0;
    case WM_SYSKEYDOWN: if (wp == VK_F4) break; if (wp == VK_RETURN && !(lp & (1 << 30))) fullscreen(); if (wp < 256) U.key[wp] = true; return 0;
    case WM_SYSCHAR: return 0;
    case WM_KEYDOWN: if (wp < 256) { if (!(lp & (1 << 30))) U.khit[wp] = true; U.key[wp] = true; } return 0;
    case WM_KEYUP: case WM_SYSKEYUP: if (wp < 256) U.key[wp] = false; return 0;
    case WM_INPUT: { RAWINPUT ri; UINT n = sizeof ri; if (GetRawInputData((HRAWINPUT)lp, RID_INPUT, &ri, &n, sizeof(RAWINPUTHEADER)) != (UINT)-1 && ri.header.dwType == RIM_TYPEMOUSE && !(ri.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE)) { g_rawX += ri.data.mouse.lLastX; g_rawY += ri.data.mouse.lLastY; } break; }
    case WM_SETCURSOR: if (LOWORD(lp) == HTCLIENT) { SetCursor(g_captured ? 0 : LoadCursorA(0, IDC_ARROW)); return 1; } break;
    }
    return DefWindowProcA(w, m, wp, lp);
}

// one frame of play: simulation, picture, HUD, menus. Returns false when it should end.
static bool playFrame(Frame& f, float dt) {
    bool wasTitle = GM.title; if (U.khit[VK_ESCAPE]) { if (GM.title) return false; GM.paused = !GM.paused; } if (!GM.paused && !GM.title && !GM.state) GM.look(g_rawX, g_rawY); float left = tmin(dt, .1f); while (left > 1e-5f && GM.goNext < 0) { float s = tmin(left, 1 / 60.f); GM.update(s); left -= s; for (bool& b : U.khit) b = false; }
    if (GM.goNext >= 0) { int n = GM.goNext; GM.start(n); } GM.build(f); Rect c = { 0, 0, (float)R.W, (float)R.H }; int act = 0; bool menu = GM.paused || GM.title; auto scr = [&](const char* n) { for (size_t i = 0; i < P.screens.size(); i++) if (P.screens[i].name == n) return (int)i; return -1; };
    if (GM.title) { int i = scr("Title card"); if (i >= 0) act = drawScreen(P.screens[i], c, true, U.time); else GM.title = false; } else if (GM.s.hud >= 0 && GM.s.hud < (int)P.screens.size()) { int a = drawScreen(P.screens[GM.s.hud], c, GM.paused, U.time); if (GM.paused) act = a; }
    if (GM.state && !GM.title) { TextStyle t; t.font = F_SDF + 8; t.size = 26; t.align = 1; t.spacing = .8f; float a = clampf(GM.endT, 0, 1); G.rect(0, c.h * .4f, c.w, c.h * .2f, C(0, 0, 0, (int)(170 * a))); G.styled(c.w / 2, c.h * .47f, GM.state == 1 ? "THE END" : "LIGHTS OUT", t, c.h / 360, U.time, a); }
    if (GM.paused) { G.rect(0, 0, c.w, c.h, C(0, 0, 0, 120)); int i = scr("Pause menu"); if (i >= 0) { int a = drawScreen(P.screens[i], c, true, U.time); if (a) act = a; } else { TextStyle t; t.align = 1; G.styled(c.w / 2, c.h / 2, "Paused. Esc to carry on, F5 to leave", t, 1, U.time); } }
    switch (act) { case 1: GM.paused = GM.title = false; break; case 2: GM.start(GM.scene); break; case 3: GM.start((GM.scene + 1) % (int)P.scenes.size()); break; case 4: return false; case 5: GM.s.post.color = GM.s.post.color > .5f ? 0.f : 1.f; break; } if (wasTitle && !GM.title) { GM.time = 0; GM.fade = 1; GM.invuln = 1; } capture(!GM.paused && !GM.title && g_focus && GM.on); (void)menu; return true;
}
static void beginInput() { U.dx = U.dy = U.wheel = 0; memset(U.hit, 0, sizeof U.hit); memset(U.up, 0, sizeof U.up); memset(U.khit, 0, sizeof U.khit); U.chars.clear(); g_rawX = g_rawY = 0; }
static void pump() { MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { if (m.message == WM_QUIT) g_quit = true; TranslateMessage(&m); DispatchMessageA(&m); } }

#include "selftest.h"

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    g_shots = strstr(cmd, "--shots") != 0; const char* pt = strstr(cmd, "--part="); int part = pt ? atoi(pt + 7) : -1; char path[MAX_PATH]; GetModuleFileNameA(0, path, MAX_PATH); g_dir = path; g_dir = g_dir.substr(0, g_dir.find_last_of("\\/") + 1); if (g_shots && part < 0) return runParts(path); g_log = fopen((g_dir + (g_shots ? partLog(part) : "twilight.log")).c_str(), "w"); CoInitializeEx(0, COINIT_APARTMENTTHREADED);
    if (HMODULE u = GetModuleHandleA("user32.dll")) { typedef BOOL(WINAPI* F)(HANDLE); if (F fn = (F)(void*)GetProcAddress(u, "SetProcessDpiAwarenessContext")) fn((HANDLE)-4); }
    WNDCLASSA wc = {}; wc.lpfnWndProc = proc; wc.hInstance = hi; wc.lpszClassName = "twilight"; wc.hCursor = LoadCursorA(0, IDC_ARROW); RegisterClassA(&wc); DWORD st = g_shots ? WS_POPUP : WS_OVERLAPPEDWINDOW; g_wnd = CreateWindowExA(g_shots ? WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW : 0, "twilight", "TWILIGHT", st, g_shots ? GetSystemMetrics(SM_XVIRTUALSCREEN) + GetSystemMetrics(SM_CXVIRTUALSCREEN) + 200 : CW_USEDEFAULT, g_shots ? 0 : CW_USEDEFAULT, g_shots ? 1920 : 1600, g_shots ? 1080 : 900, 0, 0, hi, 0); if (!g_wnd) fatal("Could not open a window");
    RAWINPUTDEVICE rd = { 1, 2, 0, g_wnd }; RegisterRawInputDevices(&rd, 1, sizeof rd); buildPrims(); initFontDefaults(); R.init(g_wnd, hi, !g_shots, 540); stockProject(); static Frame f; memset(&f.u, 0, sizeof f.u);
    if (g_shots) { bakeAll(); E.reset(); selfTest(f, part); R.shutdown(); if (g_log) fclose(g_log); return g_fails ? 1 : 0; }
    std::string s; bool had = readFile(projPath(), s); if (had && !loadString(s)) { CopyFileA(projPath().c_str(), (projPath() + ".unreadable").c_str(), FALSE); E.say("The saved project was damaged. A copy was kept, and this is the stock one"); LOG("project file rejected"); } bakeAll(); E.sc = P.start; E.reset(); A.init(); ShowWindow(g_wnd, SW_SHOWMAXIMIZED); GM.start(P.start, true);
    LARGE_INTEGER q, a, b; QueryPerformanceFrequency(&q); QueryPerformanceCounter(&a); while (!g_quit) {
        beginInput(); pump(); if (g_quit) break; if (IsIconic(g_wnd)) { Sleep(30); QueryPerformanceCounter(&a); continue; } QueryPerformanceCounter(&b); float dt = clampf((float)((b.QuadPart - a.QuadPart) / (double)q.QuadPart), .0001f, .25f); a = b; U.time += dt; if (U.time > 3600) U.time -= 3600; U.begin(); G.begin(&f.ui);
        if (U.khit[VK_F11]) fullscreen(); if (U.khit[VK_F12]) { SYSTEMTIME t; GetLocalTime(&t); CreateDirectoryA((g_dir + "export").c_str(), 0); snprintf(R.shotPath, sizeof R.shotPath, "%sexport\\shot_%04d%02d%02d_%02d%02d%02d.png", g_dir.c_str(), t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond); }
        if (GM.on) { bool stay = playFrame(f, dt); if (U.khit[VK_F5]) stay = false; if (!stay) { GM.stop(); capture(false); E.tab = TAB_SCENE; } }
        else { bool f5 = U.khit[VK_F5]; int ask = E.run(f, dt); if (f5) ask = Editor::ASK_PLAY; if (ask == Editor::ASK_PLAY) GM.start(E.sc); if (ask == Editor::ASK_SAVE) { if (saveProject()) { if (E.pend) E.commit(); E.unsaved = false; E.say("Saved"); } else E.say("Could not save next to twilight.exe"); } if (ask == Editor::ASK_LOAD) { std::string t; if (!readFile(projPath(), t)) E.say("Nothing saved yet"); else { if (E.pend) E.commit(); if (loadString(t)) { bakeAll(); E.commit(); E.clampAll(); E.unsaved = false; E.say("Back to the last save. Undo returns your changes"); } else E.say("The saved project could not be read"); } } if (ask == Editor::ASK_NEW) { if (E.pend) E.commit(); stockProject(); bakeAll(); E.commit(); E.clampAll(); E.say("Stock project. Undo brings yours back"); } }
        keepPointer(g_wnd, g_captured); R.draw(f);
    }
    capture(false); A.shutdown(); R.shutdown(); if (g_log) fclose(g_log); return 0;
}
