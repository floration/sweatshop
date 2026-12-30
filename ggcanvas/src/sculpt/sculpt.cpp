// sculpt.cpp - clay, stone, ice and sand that behave like clay, stone, ice and sand. This was a program of its own, ggsculpt, and is
// now the sculpting mode of ggcanvas: pen and mouse, files, and one turn of the main loop at a time.
// It is compiled apart from the painting side. Both have an App, a UI and a font, so everything here is in the namespace clay.
#define VK_NO_PROTOTYPES
#define VK_USE_PLATFORM_WIN32_KHR
#include <windows.h>
#include <windowsx.h>
#include <commdlg.h>
#include <shellapi.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <initializer_list>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>
#include "vulkan/vk_platform.h"
#include "vulkan/vulkan_core.h"
#include "vulkan/vulkan_win32.h"
#include "sculpt.h"

namespace clay {
#define fatal baseFatal
#include "../base.h"
#undef fatal
// While the mode is starting an error only means that there is no sculpting on this computer. Later on it ends the program, after
// the painting has been put aside.
struct Fail { std::string why; }; static bool g_starting = false; static void (*g_keep)() = 0;
static void fatal(const char* f, ...) { char s[2048]; va_list a; va_start(a, f); vsnprintf(s, sizeof s, f, a); va_end(a); LOG("FATAL: %s", s); if (g_starting) throw Fail{ s }; if (g_keep) g_keep(); if (!g_quiet) MessageBoxA(0, s, "ggcanvas", MB_ICONERROR); ExitProcess(1); }
#include "test.h"

static App* A; static UI* U; static HWND g_w, g_top; static bool g_run = true, g_failed = false; static std::string g_why; enum { D_NONE, D_WORK, D_ORBIT, D_PAN, D_LAMP }; static int g_drag = D_NONE; static v2 g_from; static float g_pen = -1; static double g_last = 0; static std::string g_dropped, g_painting;

static void folder(char* out, const char* sub) { GetModuleFileNameA(0, out, MAX_PATH); char* p = strrchr(out, '\\'); if (p) p[1] = 0; strcat(out, sub); }
static bool lose() { return !A->p.modified || MessageBoxA(g_top, "This sculpture has changes that are not saved. Leave it?", "ggcanvas", MB_OKCANCEL | MB_ICONQUESTION) == IDOK; }
static bool ask(bool save, const char* sub, const char* filter, const char* ext, const char* start, char* nm) {
    char dir[MAX_PATH + 64]; folder(dir, sub); CreateDirectoryA(dir, 0); SYSTEMTIME t; GetLocalTime(&t); nm[0] = 0; if (save) snprintf(nm, MAX_PATH, "%s_%04d%02d%02d_%02d%02d%02d", start, t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond); OPENFILENAMEA o = { sizeof o }; o.hwndOwner = g_top; o.lpstrFilter = filter; o.lpstrFile = nm; o.nMaxFile = MAX_PATH; o.lpstrInitialDir = dir; o.lpstrDefExt = ext; o.Flags = OFN_NOCHANGEDIR | OFN_PATHMUSTEXIST | (save ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST); return (save ? GetSaveFileNameA(&o) : GetOpenFileNameA(&o)) != 0; }
static void show(const char* s) { U->say("%s", s); U->build(); A->frame(U->v, true); }
static void saveIt() { char nm[MAX_PATH + 8]; if (!ask(true, "pieces", "ggsculpt piece\0*.ggsculpt\0", "ggsculpt", "piece", nm)) return; show("Saving..."); U->say(A->save(nm) ? "Saved" : "Could not save there. Is the disk full?"); }
static void openPath(const char* f) { if (!lose()) return; if (A->openFile(f)) { U->say("Opened"); if (A->page >= P_SHOW) A->page = P_WORK; } else U->say("That file is not a piece this version can open"); }
static void openIt() { char nm[MAX_PATH + 8]; if (ask(false, "pieces", "ggsculpt piece\0*.ggsculpt\0", "ggsculpt", "", nm)) openPath(nm); }
static void stlIt() { char nm[MAX_PATH + 8]; if (!ask(true, "pieces", "STL mesh\0*.stl\0", "stl", "piece", nm)) return; show("Writing the mesh, this can take a minute..."); size_t n = 0; const bool ok = A->p.exportStl(nm, n); if (ok) U->say("Exported %.1f million triangles, in mm", n / 1e6); else U->say("Could not export there"); }
static void pump() { MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { if (m.message == WM_QUIT) g_run = false; TranslateMessage(&m); DispatchMessageA(&m); } }
static void photoIt() {
    char nm[MAX_PATH + 8]; if (!ask(true, "photos", "PNG picture\0*.png\0JPG picture\0*.jpg\0", "png", "photo", nm)) return; static const int L[4] = { 1920, 2880, 3840, 7680 }, R[4] = { 300, 800, 2000, 5000 }; const float as = A->look().aspect ? ASPECT[A->look().aspect].a : (float)A->W / A->H; const int l = L[U->photoSize], w = as >= 1 ? l : (int)(l * as + .5f), h = as >= 1 ? (int)(l / as + .5f) : l; U->live = true; U->stopLive = false; U->liveStep = "Taking the picture. The title bar shows how far it is"; U->livePart = 0; show("Taking the picture");
    std::vector<u8> px = A->photo(w, h, R[U->photoRays], [](float f) { char b[80]; snprintf(b, 80, "ggcanvas - taking the picture, %.0f%%, Esc stops it", f * 100); SetWindowTextA(g_top, b); pump(); return g_run && !U->stopLive; }); SetWindowTextA(g_top, "ggcanvas"); U->live = false; if (px.empty()) U->say(U->stopLive ? "Stopped" : "Not enough graphics memory for that size"); else U->say(writePic(nm, px.data(), w, h) ? "Saved, %d x %d pixels" : "Could not save there", w, h);
}
static void job(int j) {
    Piece& p = A->p; UI& u = *U; const int m = p.mainMat; if (j == UI::JOB_DIP) { A->hand.dip(A->hand.coat.kind == 2 ? u.foot : -9); u.say(A->hand.coat.kind == 2 ? "Dipped. Glaze is only powder until it is fired" : "Coated"); return; } if (j == UI::JOB_FIRE && !isClay(m)) { u.say("Only clay goes in the kiln"); return; } if (j == UI::JOB_MELT && m != M_ICE && m != M_SNOW) { u.say("Nothing here melts at room temperature"); return; } if (j == UI::JOB_DRY && !isClay(m) && m != M_SAND) { u.say("There is nothing to dry"); return; }
    show(j == UI::JOB_FIRE ? "In the kiln..." : j == UI::JOB_DRY ? "Drying..." : "Time passes..."); if (j == UI::JOB_DRY) { const double was = p.wetness; p.dry(u.dryH, u.covered); u.say("From %.0f%% to %.0f%% wet", was * 100, p.wetness * 100); } if (j == UI::JOB_FIRE) u.say("%s", p.fire(u.kiln).c_str()); if (j == UI::JOB_WEATHER) { p.weather(u.years); p.fallOff(); p.weigh(true); u.say("%.0f years later", u.years); } if (j == UI::JOB_MELT) { p.melt(u.minutes); p.fallOff(); p.weigh(true); u.say("%.0f minutes later", u.minutes); } if (j == UI::JOB_SETTLE) { const double s = p.settle(); if (s > .01) u.say("%.1f cm3 of sand slid down", s); else u.say("Nothing here is loose enough to slide"); }
}
struct Stop {};
static void showIt(int i, bool watch) {
    if (!lose()) return; App& a = *A; UI& u = *U; a.page = watch ? P_WORK : P_STUDIO; Maker k(a); u.live = true; u.stopLive = false; u.liveStep = SHOW[i].name; u.livePart = 0; double last = 0; const bool own = a.benchLight; a.benchLight = false; bool whole = true;
    k.pulse = [&](const char* s, float f, bool key_) { const double n = nowSec(); if (!watch && n - last < .12 && !key_) return; if (watch && n - last < .016 && !key_) return; u.liveStep = s; u.livePart = f; pump(); if (!g_run || u.stopLive) throw Stop(); if (IsIconic(g_top)) return; const int turns = watch && key_ ? 30 : 1; for (int j = 0; j < turns; j++) { u.build(); a.frame(u.v, true); if (turns > 1) pump(); if (u.stopLive || !g_run) throw Stop(); } last = nowSec(); };
    try { k.make(i); } catch (Stop&) { whole = false; } a.benchLight = own; u.live = false; a.hand.around = 1; a.page = whole ? P_STUDIO : P_WORK; a.p.weigh(true); a.touchAll(); u.lampSel = 0; u.say(whole ? "%s. Turn it around with the right button, or change the light" : "It is yours now", SHOW[i].name);
}
static float pressure() { return A->hand.press * (g_pen >= 0 ? g_pen : 1); }
static void press(v2 p) {
    U->m = p; U->down = true; if (U->live || U->panelAt(p)) { U->click = true; return; } const Hit h = A->under(p, A->hand.s().v[SIZE]);
    if (A->page == P_STUDIO) { if (U->focusPick) { if (h.t != 0) { A->studio.focus = dot(h.p - A->cam.p, A->cam.f); U->say("In focus at %.0f mm", A->studio.focus); } U->focusPick = false; return; } g_drag = GetKeyState(VK_SHIFT) < 0 && A->studio.nlamp ? D_LAMP : D_ORBIT; g_from = p; return; }
    if (A->page != P_WORK) { g_drag = D_ORBIT; g_from = p; return; } const Way w = A->hand.def().way; if (w == W_WIRE) { U->wiring = true; U->wireA = p; g_drag = D_WORK; return; } if (h.t == 0 || (h.t < 0 && w != W_ADD)) { g_drag = D_ORBIT; g_from = p; return; } g_drag = D_WORK; g_last = nowSec(); A->hand.begin(h, pressure());
    if (w != W_ADD && w != W_COAT && w != W_RINSE && A->hand.hit > A->hand.def().cap + .08f) { const char* mat = MAT[h.mat()].name; if (isClay(h.mat()) && h.heat() < 500) U->say("This clay is too dry for that. Wet it, or use a harder tool"); else U->say("%s is too hard for the %s", mat, A->hand.def().name); }
}
static Hit handHit(v2 p) { // pulling moves in the plane of the screen, everything else stays on the surface
    if (A->hand.def().way == W_GRAB && A->hand.on) { const v3 d = A->rayAt(p), f = A->cam.f; Hit h = {}; h.t = dot(A->hand.last - A->cam.p, f) / tmax(.05f, dot(d, f)); h.p = A->cam.p + d * h.t; h.n = A->hand.lastN; return h; } return A->under(p, A->hand.s().v[SIZE]); }
static void moved(v2 p) {
    const v2 d = p - g_from; U->m = p; if (g_drag == D_ORBIT) { A->view.az -= d.x * .32f; A->view.el = clampv(A->view.el + d.y * .28f, -2.0f, 88.0f); g_from = p; } if (g_drag == D_PAN) { const float k = 2 * A->view.dist * A->cam.tx / A->W; A->view.at = A->view.at - A->cam.r * (d.x * k) + A->cam.u * (d.y * k); A->view.at.y = clampv(A->view.at.y, -50.0f, 600.0f); g_from = p; } if (g_drag == D_LAMP) { Lamp& l = A->studio.lamp[clampv(U->lampSel, 0, 7)]; l.az += d.x * .35f; if (l.az > 180) l.az -= 360; if (l.az < -180) l.az += 360; l.el = clampv(l.el - d.y * .3f, -10.0f, 90.0f); g_from = p; }
    if (g_drag == D_WORK && A->hand.on) { const double n = nowSec(); A->hand.move(handHit(p), pressure(), (float)clampv(n - g_last, 0.0, .1)); g_last = n; } }
static void released() {
    U->down = false; if (U->wiring) { U->wiring = false; const v2 q = U->m, d = q - U->wireA; if (len(d) > 12) { A->hand.wire(A->cam.p, A->cam.p + A->rayAt(U->wireA) * 500, A->cam.p + A->rayAt(q) * 500); const double off = A->p.fallOff(); A->p.weigh(); if (off > .02) U->say("%.1f cm3 came off", off); else U->say("Cut through, but nothing came loose"); } g_drag = D_NONE; return; }
    if (A->hand.on) { const bool loose = A->hand.def().way == W_ADD && A->hand.def().extra == M_SAND + 1 && A->hand.s().v[WATER] < .2f; if (loose) { A->hand.end(); A->p.settle(); } else if (A->hand.end() && !isClay(-1)) { const double off = A->p.fallOff(); if (off > .05) { U->say("%.1f cm3 came off", off); A->p.weigh(); } } } g_drag = D_NONE; }
static void key(WPARAM k, bool ctrl) {
    if (k == VK_ESCAPE) { if (U->live) U->stopLive = true; U->help = false; U->focusPick = false; if (A->page == P_NEW || A->page == P_SHOW) A->page = P_WORK; return; } if (U->live) return; float& sz = A->hand.s().v[SIZE];
    if (ctrl) { if (k == 'Z') U->say("No undo, like in real life. Fill it, sand it, or make it part of the piece"); if (k == 'S') U->wantSave = true; if (k == 'O') U->wantOpen = true; if (k == 'P') U->wantPhoto = true; if (k == 'N') A->page = P_NEW; if (k == VK_OEM_PLUS || k == VK_ADD) { U->user = tmin(2.0f, U->user + .1f); U->fonts(); } if (k == VK_OEM_MINUS || k == VK_SUBTRACT) { U->user = tmax(.7f, U->user - .1f); U->fonts(); } return; }
    if (k == VK_F2 && !A->hand.on) U->wantPaint = true; if (k == VK_F1) U->help = !U->help; if (k >= '1' && k <= '6') { U->drawer = (int)(k - '1'); A->page = P_WORK; } if (k == 'W') { A->hand.spin = !A->hand.spin; U->say(A->hand.spin ? "The wheel is turning" : "The wheel stands still"); } if (k == 'M') { A->hand.mirror = !A->hand.mirror; U->say(A->hand.mirror ? "Mirrored" : "Not mirrored"); } if (k == 'F') { A->view.at = { 0, A->pieceH * .48f, 0 }; A->view.dist = A->pieceH * 3.8f + 120; } if (k == VK_TAB) U->bare = !U->bare; if (k == VK_OEM_4) sz = tmax(KNOB[SIZE].lo, sz / 1.12f); if (k == VK_OEM_6) sz = tmin(KNOB[SIZE].hi, sz * 1.12f); }
static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM a, LPARAM l) {
    if (!A || !U) return DefWindowProcA(w, m, a, l); v2 p = { (float)GET_X_LPARAM(l), (float)GET_Y_LPARAM(l) }; switch (m) {
    case WM_POINTERDOWN: case WM_POINTERUPDATE: case WM_POINTERUP: { POINTER_PEN_INFO pi; if (!GetPointerPenInfo(GET_POINTERID_WPARAM(a), &pi)) break; POINT q = pi.pointerInfo.ptPixelLocation; ScreenToClient(w, &q); p = { (float)q.x, (float)q.y }; g_pen = (pi.penMask & PEN_MASK_PRESSURE) ? tmax(.03f, pi.pressure / 1024.0f) * 1.4f : 1.0f; if (m == WM_POINTERDOWN) { SetFocus(w); if (pi.penFlags & PEN_FLAG_BARREL) { g_drag = D_ORBIT; g_from = p; } else press(p); } else if (m == WM_POINTERUP) { released(); g_pen = -1; } else moved(p); return 0; }
    case WM_LBUTTONDOWN: SetFocus(w); SetCapture(w); g_pen = -1; press(p); return 0; case WM_LBUTTONUP: released(); ReleaseCapture(); return 0; case WM_MOUSEMOVE: moved(p); return 0;
    case WM_RBUTTONDOWN: case WM_MBUTTONDOWN: if (!U->live && !A->hand.on && !U->panelAt(p)) { SetCapture(w); g_drag = m == WM_RBUTTONDOWN ? D_ORBIT : D_PAN; g_from = p; } return 0; case WM_RBUTTONUP: case WM_MBUTTONUP: if (g_drag == D_ORBIT || g_drag == D_PAN) { g_drag = D_NONE; ReleaseCapture(); } return 0; case WM_CAPTURECHANGED: if (A->hand.on) released(); U->down = false; g_drag = D_NONE; return 0;
    case WM_MOUSEWHEEL: { const float d = GET_WHEEL_DELTA_WPARAM(a) / 120.0f; if (U->live) return 0; float* v = A->hand.s().v; if (U->panelAt(U->m)) U->wheel += d; else if (GetKeyState(VK_MENU) < 0) v[TWIST] = clampv(v[TWIST] + d * 7.5f, -90.0f, 90.0f); else if (GET_KEYSTATE_WPARAM(a) & MK_SHIFT) v[SIZE] = clampv(v[SIZE] * powf(1.1f, d), KNOB[SIZE].lo, KNOB[SIZE].hi); else if (GET_KEYSTATE_WPARAM(a) & MK_CONTROL) A->hand.press = clampv(A->hand.press + d * .05f, .05f, 1.5f); else if (!A->hand.on) A->view.dist = clampv(A->view.dist * powf(.9f, d), 25.0f, 5000.0f); return 0; }
    case WM_KEYDOWN: key(a, GetKeyState(VK_CONTROL) < 0); return 0; case WM_KILLFOCUS: if (A->hand.on) released(); return 0;
    case WM_SIZE: if (LOWORD(l) && HIWORD(l)) { const bool f = U->W != LOWORD(l) || U->H != HIWORD(l); U->W = A->W = LOWORD(l); U->H = A->H = HIWORD(l); A->g.dirty = true; if (f) { U->fonts(); A->havePick = false; } } return 0;
    case WM_SETCURSOR: if (LOWORD(l) == HTCLIENT) { SetCursor(LoadCursorA(0, U->panelAt(U->m) ? (LPCSTR)IDC_ARROW : (LPCSTR)IDC_CROSS)); return TRUE; } break;
    case WM_DROPFILES: { char f[MAX_PATH] = ""; if (DragQueryFileA((HDROP)a, 0, f, MAX_PATH) && !U->live) g_dropped = f; DragFinish((HDROP)a); return 0; } case WM_ERASEBKGND: return 1; }
    return DefWindowProcA(w, m, a, l);
}
static bool begin(HWND parent, HINSTANCE hi, float user, bool test) {
    WNDCLASSA wc = {}; wc.style = CS_HREDRAW | CS_VREDRAW; wc.lpfnWndProc = proc; wc.hInstance = hi; wc.lpszClassName = "ggcanvas_sculpt"; wc.hCursor = LoadCursorA(0, (LPCSTR)IDC_ARROW); RegisterClassA(&wc); RECT c; GetClientRect(parent, &c); g_top = parent; g_w = CreateWindowA("ggcanvas_sculpt", "", WS_CHILD | WS_CLIPSIBLINGS, 0, 0, tmax(1L, c.right), tmax(1L, c.bottom), parent, 0, hi, 0);
    g_starting = true; try { if (!g_w) fatal("Could not make a window"); App* a = new App; a->g.check = test; a->g.init(g_w, hi); UI* u = new UI(*a); a->W = u->W = tmax(1L, c.right); a->H = u->H = tmax(1L, c.bottom); u->user = user; u->fonts(); u->thumbs(); a->newPiece(a->fresh); A = a; U = u; } catch (Fail& f) { g_why = f.why; g_failed = true; } g_starting = false; if (g_failed) return false;
    DragAcceptFiles(g_w, TRUE); U->say("F1 lists the controls. Examples shows what can be done here"); return true;
}
static void turnOnce() {
    App* a = A; UI* u = U; if (g_drag == D_WORK && a->hand.on && nowSec() - g_last > .03) moved(u->m); u->build(); a->frame(u->v, true); if (a->N >= a->most) Sleep(4);
    if (a->p.overflow) { u->say(a->p.overflow & 1 ? "Out of graphics memory for this piece. Save it, and use larger cells next time" : "That was too large to do in one go"); a->p.overflow = 0; } if (u->wantNew) { u->wantNew = false; if (lose()) { a->newPiece(a->fresh); a->page = P_WORK; u->say("%s", MAT[a->fresh.mat].about); } } if (u->wantJob) { const int j = u->wantJob; u->wantJob = 0; job(j); } if (u->wantSave) { u->wantSave = false; saveIt(); } if (u->wantOpen) { u->wantOpen = false; openIt(); } if (u->wantStl) { u->wantStl = false; stlIt(); } if (u->wantPhoto) { u->wantPhoto = false; photoIt(); } if (u->wantShow >= 0) { const int i = u->wantShow; u->wantShow = -1; showIt(i, false); } if (u->wantWatch >= 0) { const int i = u->wantWatch; u->wantWatch = -1; showIt(i, true); }
    if (!g_dropped.empty()) { const std::string f = std::move(g_dropped); g_dropped.clear(); if (hasExt(f.c_str(), ".ggcanvas")) g_painting = f; else openPath(f.c_str()); }
}
} // namespace clay

namespace sculpt {
using namespace clay;
bool started() { return A && U; }
void focus() { if (started()) SetFocus(g_w); }
void fit() { if (!started()) return; RECT c; GetClientRect(g_top, &c); if (c.right > 0 && c.bottom > 0) MoveWindow(g_w, 0, 0, c.right, c.bottom, FALSE); }
bool open(HWND parent, HINSTANCE hi, float size, bool test, void (*keep)(), std::string& why) {
    g_quiet = test;
    if (!started() && (g_failed || !begin(parent, hi, size, test))) { why = g_why; return false; } g_keep = keep; if (fabsf(U->user - size) > .001f) { U->user = size; U->fonts(); } U->wantPaint = false; U->m = { -99, -99 }; fit(); ShowWindow(g_w, SW_SHOW); focus(); return true; }
void hide() { if (!started()) return; if (A->hand.on || U->wiring) released(); g_drag = D_NONE; U->down = U->click = false; if (GetCapture() == g_w) ReleaseCapture(); vkDeviceWaitIdle(A->g.dev); ShowWindow(g_w, SW_HIDE); }
bool frame() { turnOnce(); return g_run; }
bool wantsPaint() { const bool k = U->wantPaint; U->wantPaint = false; return k; }
float uiSize() { return U->user; }
bool canLeave() { if (!started()) return true; if (U->live) U->stopLive = true; return lose(); }
void quit() { g_run = false; }
void openFile(const char* path) { g_dropped = path; }
std::string takePainting() { const std::string f = std::move(g_painting); g_painting.clear(); return f; }
bool changed() { return started() && A->p.modified; }
int complaints() { return started() ? A->g.complaints : 0; }
HWND window() { return g_w; }
double volume() { A->p.weigh(true); return A->p.cm3(); }
bool picture(const char* path) { A->g.wait(); const std::vector<u8> o = A->g.grab(); return writePic(path, o.data(), A->g.out.w, A->g.out.h); }
int test(HINSTANCE hi, const char* words) {
    g_quiet = true; CreateDirectoryA("test_results", 0); g_log = fopen("test_results/sculpt.log", "w"); if (!g_log) return 1; WNDCLASSA wc = {}; wc.lpfnWndProc = DefWindowProcA; wc.hInstance = hi; wc.lpszClassName = "ggcanvas_test"; RegisterClassA(&wc); HWND w = CreateWindowA("ggcanvas_test", "", WS_POPUP, 0, 0, 1600, 900, 0, 0, hi, 0);
    SetUnhandledExceptionFilter([](EXCEPTION_POINTERS* e) -> LONG { LOG(" FAIL  crashed: code %08lx at ggcanvas.exe+%llx", e->ExceptionRecord->ExceptionCode, (unsigned long long)((char*)e->ExceptionRecord->ExceptionAddress - (char*)GetModuleHandleA(0))); return EXCEPTION_EXECUTE_HANDLER; });
    if (!begin(w, hi, 1, true)) { LOG(" FAIL  could not start: %s", g_why.c_str()); fclose(g_log); return 1; } Test t(*A, *U); const int f = t.go(words); fclose(g_log); vkDeviceWaitIdle(A->g.dev); return f;
}
} // namespace sculpt
