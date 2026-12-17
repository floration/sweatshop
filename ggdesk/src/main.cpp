// ggdesk: a borderless blue backdrop that fills the whole primary screen (under the taskbar too), stays behind
// every other window, and lists everything on the desktop in one white column.
// Raw Win32 + GDI, no libraries. Text is goochie's Determination font, baked into the exe.
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <shlobj.h>
#include <shellapi.h>
#include <string>
#include <vector>
#include <algorithm>
#include <stdint.h>

static const uint8_t FONT_TTF[] = {
#include "font_mssans.inc"
};

static const int MENU_QUIT = 1, MENU_REFRESH = 2, MENU_AUTOSTART = 3, MENU_OPENFOLDER = 4;
static const wchar_t* RUNKEY = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";

struct Item { std::wstring name, path; bool dir; };

static HWND g_wnd;
static HFONT g_font;
static const int FONT_PX = 16;      // goochie's MS Sans Serif, 16px, no anti-aliasing, 1px 1px black shadow
static std::vector<Item> g_items;
static int g_scroll = 0, g_hover = -1;
static std::wstring g_dirs[2];
static HANDLE g_watch[2] = {INVALID_HANDLE_VALUE, INVALID_HANDLE_VALUE};

static std::wstring knownFolder(REFKNOWNFOLDERID id) {
  PWSTR p = nullptr; std::wstring s;
  if (SUCCEEDED(SHGetKnownFolderPath(id, 0, nullptr, &p)) && p) s = p;
  if (p) CoTaskMemFree(p);
  return s;
}

static bool endsWithI(const std::wstring& s, const wchar_t* suf) {
  size_t n = wcslen(suf);
  return s.size() > n && _wcsicmp(s.c_str() + s.size() - n, suf) == 0;
}

static void scan() {
  g_items.clear();
  for (auto& d : g_dirs) {
    if (d.empty()) continue;
    WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW((d + L"\\*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) continue;
    do {
      std::wstring n = fd.cFileName;
      if (n == L"." || n == L"..") continue;
      if (fd.dwFileAttributes & (FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM)) continue;
      Item it; it.path = d + L"\\" + n; it.dir = (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
      if (!it.dir && (endsWithI(n, L".lnk") || endsWithI(n, L".url"))) n.resize(n.size() - 4);
      it.name = n;
      g_items.push_back(it);
    } while (FindNextFileW(h, &fd));
    FindClose(h);
  }
  std::sort(g_items.begin(), g_items.end(), [](const Item& a, const Item& b) {
    if (a.dir != b.dir) return a.dir;
    return _wcsicmp(a.name.c_str(), b.name.c_str()) < 0;
  });
}

static void watchStart() {
  for (int i = 0; i < 2; i++) {
    if (g_watch[i] != INVALID_HANDLE_VALUE) FindCloseChangeNotification(g_watch[i]);
    g_watch[i] = INVALID_HANDLE_VALUE;
    if (!g_dirs[i].empty())
      g_watch[i] = FindFirstChangeNotificationW(g_dirs[i].c_str(), FALSE,
        FILE_NOTIFY_CHANGE_FILE_NAME | FILE_NOTIFY_CHANGE_DIR_NAME | FILE_NOTIFY_CHANGE_ATTRIBUTES);
  }
}

static bool watchFired() {
  bool f = false;
  for (int i = 0; i < 2; i++)
    if (g_watch[i] != INVALID_HANDLE_VALUE && WaitForSingleObject(g_watch[i], 0) == WAIT_OBJECT_0) {
      f = true; FindNextChangeNotification(g_watch[i]);
    }
  return f;
}

static int lineH() { return FONT_PX + 6; }
static int margin() { return 10; }

static std::wstring ttfFamily() {
  const uint8_t* d = FONT_TTF; size_t N = sizeof FONT_TTF;
  if (N < 12) return L"";
  auto be16 = [&](size_t o) { return o + 2 <= N ? (uint32_t)(d[o] << 8 | d[o + 1]) : 0u; };
  auto be32 = [&](size_t o) { return be16(o) << 16 | be16(o + 2); };
  std::wstring face; uint32_t nt = be16(4);
  for (uint32_t i = 0; i < nt; i++) {
    size_t r = 12 + 16 * i; if (r + 16 > N || memcmp(d + r, "name", 4)) continue;
    size_t t = be32(r + 8); uint32_t cnt = be16(t + 2), so = be16(t + 4);
    for (uint32_t k = 0; k < cnt; k++) {
      size_t e = t + 6 + 12 * k; uint32_t plat = be16(e), nid = be16(e + 6), ln = be16(e + 8), of = be16(e + 10);
      if (nid != 1) continue; size_t s = t + so + of; if (s + ln > N) continue;
      if (plat == 3 || plat == 0) { face.clear(); for (uint32_t q = 0; q + 1 < ln; q += 2) face += (wchar_t)be16(s + q); return face; }
    }
  }
  return face;
}

static std::wstring g_face;

static HFONT makeFont() {
  const wchar_t* face = g_face.empty() ? L"MS Sans Serif" : g_face.c_str();
  return CreateFontW(-FONT_PX, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                     NONANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, face);
}

static void layout() {
  int w = GetSystemMetrics(SM_CXSCREEN), h = GetSystemMetrics(SM_CYSCREEN);
  if (g_font) DeleteObject(g_font);
  g_font = makeFont();
  SetWindowPos(g_wnd, HWND_BOTTOM, 0, 0, w, h, SWP_NOACTIVATE | SWP_SHOWWINDOW);
}

static const int X_SIZE = 12, X_PAD = 5;
static bool g_hoverX;
static RECT closeRect() {
  int w = GetSystemMetrics(SM_CXSCREEN), m = margin();
  RECT r = {w - m - X_SIZE - X_PAD * 2, m - X_PAD, w - m + 1, m + X_SIZE + X_PAD};
  return r;
}
static bool inClose(int x, int y) { RECT r = closeRect(); POINT p = {x, y}; return PtInRect(&r, p) != 0; }

static int contentH() { return margin() * 2 + (int)g_items.size() * lineH(); }

static void clampScroll() {
  RECT rc; GetClientRect(g_wnd, &rc);
  int mx = contentH() - (rc.bottom - rc.top);
  if (g_scroll > mx) g_scroll = mx;
  if (g_scroll < 0) g_scroll = 0;
}

static int hitItem(int y) {
  int i = (y + g_scroll - margin()) / lineH();
  if (y + g_scroll - margin() < 0 || i < 0 || i >= (int)g_items.size()) return -1;
  return i;
}

// The window is a per-pixel-alpha layered window: the wallpaper shows through everywhere except the text
// (white, with a solid black shadow one font pixel down-right so it reads on any wallpaper) and the dark
// hover bar. Empty space is alpha 1 (invisible) so it still catches the mouse.
static void redraw() {
  if (!g_wnd) return;
  RECT rc; GetWindowRect(g_wnd, &rc);
  int w = rc.right - rc.left, h = rc.bottom - rc.top;
  if (w <= 0 || h <= 0) return;
  HDC scr = GetDC(nullptr), dc = CreateCompatibleDC(scr);
  BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = w; bi.bmiHeader.biHeight = -h;
  bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
  void* bits = nullptr; HBITMAP bm = CreateDIBSection(scr, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
  if (!bm || !bits) { if (bm) DeleteObject(bm); DeleteDC(dc); ReleaseDC(nullptr, scr); return; }
  HGDIOBJ ob = SelectObject(dc, bm), of = SelectObject(dc, g_font);
  SetBkMode(dc, TRANSPARENT); SetTextColor(dc, RGB(255, 255, 255));
  int lh = lineH(), m = margin(), s = 1;
  RECT hov = {0, 0, 0, 0};
  for (int i = 0; i < (int)g_items.size(); i++) {
    int y = m + i * lh - g_scroll;
    if (y + lh < 0) continue;
    if (y > h) break;
    std::wstring t = g_items[i].name;
    if (g_items[i].dir) t += L"\\";
    if (i == g_hover) {
      SIZE sz = {}; GetTextExtentPoint32W(dc, t.c_str(), (int)t.size(), &sz);
      hov = {m - 3, y, m + sz.cx + 4, y + lh};
    }
    TextOutW(dc, m, y + 2, t.c_str(), (int)t.size());
  }
  if (g_items.empty()) TextOutW(dc, m, m + 2, L"(desktop is empty)", 18);
  // close X, top right: two 2px-thick white diagonals, shadowed like the text
  RECT xr = closeRect();
  if (g_hoverX) hov = xr;
  for (int k = 0; k < X_SIZE; k++)
    for (int t = 0; t < 2; t++) {
      int x0 = xr.left + X_PAD + k + t, x1 = xr.left + X_PAD + X_SIZE - 1 - k + t, yy = xr.top + X_PAD + k;
      SetPixelV(dc, x0, yy, RGB(255, 255, 255)); SetPixelV(dc, x1 - 1, yy, RGB(255, 255, 255));
    }
  GdiFlush();
  uint32_t* px = (uint32_t*)bits;
  std::vector<uint8_t> mask((size_t)w * h);
  for (size_t i = 0; i < mask.size(); i++) mask[i] = (px[i] & 0xFF) > 127;
  for (int y = 0; y < h; y++)
    for (int x = 0; x < w; x++) {
      uint32_t& p = px[(size_t)y * w + x];
      if (mask[(size_t)y * w + x]) { p = 0xFFFFFFFF; continue; }
      if (x >= s && y >= s && mask[(size_t)(y - s) * w + x - s]) { p = 0xFF000000; continue; }
      if (x >= hov.left && x < hov.right && y >= hov.top && y < hov.bottom) { p = 0x78000000; continue; }
      p = 0x01000000;
    }
  POINT dst = {rc.left, rc.top}, src = {0, 0}; SIZE sz = {w, h};
  BLENDFUNCTION bf = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
  UpdateLayeredWindow(g_wnd, scr, &dst, &sz, dc, &src, 0, &bf, ULW_ALPHA);
  SelectObject(dc, of); SelectObject(dc, ob); DeleteObject(bm); DeleteDC(dc); ReleaseDC(nullptr, scr);
}

// Desktop icons live in a SysListView32 under SHELLDLL_DefView (inside Progman, or a WorkerW once the
// wallpaper slideshow / Win+Tab has split it off). Hidden while ggdesk runs, shown again when it quits.
static HWND g_iconView;
static BOOL CALLBACK findDefView(HWND top, LPARAM lp) {
  HWND dv = FindWindowExW(top, nullptr, L"SHELLDLL_DefView", nullptr);
  if (dv) { *(HWND*)lp = FindWindowExW(dv, nullptr, L"SysListView32", nullptr); return FALSE; }
  return TRUE;
}
static HWND iconView() {
  HWND lv = nullptr;
  EnumWindows(findDefView, (LPARAM)&lv);
  return lv;
}
static void hideIcons() {
  HWND lv = iconView();   // Explorer restarts make a new one, so look it up again each time
  if (lv) { g_iconView = lv; if (IsWindowVisible(lv)) ShowWindow(lv, SW_HIDE); }
}
static void showIcons() {
  HWND lv = iconView();
  if (!lv) lv = g_iconView;
  if (lv && IsWindow(lv)) ShowWindow(lv, SW_SHOW);
}

// Win+D is taken over with a low-level keyboard hook: instead of Explorer's "show desktop" (which raises the
// desktop over ggdesk), ggdesk minimizes every normal app window itself so ggdesk is what you see. Pressing
// it again restores them, like the real one.
static const UINT WM_SHOWDESK = WM_APP + 1;
static HHOOK g_kbHook;
static std::vector<HWND> g_minimized;
static bool g_dDown;

static bool isAppWindow(HWND h) {
  if (h == g_wnd || !IsWindowVisible(h) || IsIconic(h)) return false;
  if (GetWindow(h, GW_OWNER)) return false;
  LONG ex = GetWindowLongW(h, GWL_EXSTYLE), st = GetWindowLongW(h, GWL_STYLE);
  if (ex & WS_EX_TOOLWINDOW) return false;
  if (!(st & WS_MINIMIZEBOX) && !(ex & WS_EX_APPWINDOW)) return false;
  wchar_t cls[64] = {0}; GetClassNameW(h, cls, 64);
  if (!wcscmp(cls, L"Shell_TrayWnd") || !wcscmp(cls, L"Shell_SecondaryTrayWnd") || !wcscmp(cls, L"Progman") ||
      !wcscmp(cls, L"WorkerW")) return false;
  // skip cloaked windows (other virtual desktops, suspended UWP apps): DWMWA_CLOAKED = 14
  typedef HRESULT(WINAPI * DwmGet)(HWND, DWORD, PVOID, DWORD);
  static DwmGet dwmGet = (DwmGet)GetProcAddress(LoadLibraryW(L"dwmapi.dll"), "DwmGetWindowAttribute");
  DWORD cloaked = 0;
  if (dwmGet && SUCCEEDED(dwmGet(h, 14, &cloaked, sizeof cloaked)) && cloaked) return false;
  return true;
}
static BOOL CALLBACK collectApp(HWND h, LPARAM) { if (isAppWindow(h)) g_minimized.push_back(h); return TRUE; }

static void showDesktop() {
  bool anyStillDown = false;
  for (HWND h : g_minimized) if (IsWindow(h) && IsIconic(h)) anyStillDown = true;
  if (anyStillDown) {
    // restore bottom-most first so the old top window ends up on top again
    for (auto it = g_minimized.rbegin(); it != g_minimized.rend(); ++it)
      if (IsWindow(*it) && IsIconic(*it)) ShowWindowAsync(*it, SW_RESTORE);
    g_minimized.clear();
    return;
  }
  g_minimized.clear();
  EnumWindows(collectApp, 0);   // top to bottom z-order
  for (HWND h : g_minimized) ShowWindowAsync(h, SW_MINIMIZE);
}

static LRESULT CALLBACK kbProc(int code, WPARAM wp, LPARAM lp) {
  if (code == HC_ACTION) {
    KBDLLHOOKSTRUCT* k = (KBDLLHOOKSTRUCT*)lp;
    if (k->vkCode == 'D' && !(k->flags & LLKHF_INJECTED)) {
      bool down = wp == WM_KEYDOWN || wp == WM_SYSKEYDOWN;
      bool win = (GetAsyncKeyState(VK_LWIN) | GetAsyncKeyState(VK_RWIN)) & 0x8000;
      if (down && win) {
        if (!g_dDown) {
          g_dDown = true;
          // a dummy unassigned key so letting go of Win doesn't pop the Start menu
          INPUT in[2] = {}; in[0].type = in[1].type = INPUT_KEYBOARD;
          in[0].ki.wVk = in[1].ki.wVk = 0xE8; in[1].ki.dwFlags = KEYEVENTF_KEYUP;
          SendInput(2, in, sizeof(INPUT));
          PostMessageW(g_wnd, WM_SHOWDESK, 0, 0);
        }
        return 1;
      }
      if (!down && g_dDown) { g_dDown = false; return 1; }
    }
  }
  return CallNextHookEx(g_kbHook, code, wp, lp);
}

static std::wstring exePath() {
  wchar_t b[MAX_PATH * 2] = {0}; GetModuleFileNameW(nullptr, b, MAX_PATH * 2); return b;
}

static bool autostartOn() {
  HKEY k; if (RegOpenKeyExW(HKEY_CURRENT_USER, RUNKEY, 0, KEY_READ, &k) != ERROR_SUCCESS) return false;
  bool on = RegQueryValueExW(k, L"ggdesk", nullptr, nullptr, nullptr, nullptr) == ERROR_SUCCESS;
  RegCloseKey(k); return on;
}

static void autostartSet(bool on) {
  HKEY k; if (RegOpenKeyExW(HKEY_CURRENT_USER, RUNKEY, 0, KEY_SET_VALUE, &k) != ERROR_SUCCESS) return;
  if (on) {
    std::wstring v = L"\"" + exePath() + L"\"";
    RegSetValueExW(k, L"ggdesk", 0, REG_SZ, (const BYTE*)v.c_str(), (DWORD)((v.size() + 1) * sizeof(wchar_t)));
  } else RegDeleteValueW(k, L"ggdesk");
  RegCloseKey(k);
}

static void refresh() { scan(); clampScroll(); g_hover = -1; redraw(); }

static LRESULT CALLBACK wndProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
  switch (msg) {
  case WM_WINDOWPOSCHANGING: {
    // never let anything (clicks, alt-tab, the shell) lift it above another window
    WINDOWPOS* p = (WINDOWPOS*)lp;
    p->hwndInsertAfter = HWND_BOTTOM; p->flags &= ~SWP_NOZORDER;
    return 0;
  }
  case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
  case WM_ERASEBKGND: return 1;
  case WM_TIMER:
    if (watchFired()) refresh();
    hideIcons();
    if (!IsWindowVisible(h) || IsIconic(h)) ShowWindow(h, SW_SHOWNOACTIVATE);
    SetWindowPos(h, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    return 0;
  case WM_DISPLAYCHANGE: case WM_DPICHANGED: case WM_SETTINGCHANGE:
    layout(); clampScroll(); redraw(); return 0;
  case WM_MOUSEWHEEL:
    g_scroll -= GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA * lineH() * 3;
    clampScroll(); redraw(); return 0;
  case WM_SHOWDESK: showDesktop(); return 0;
  case WM_LBUTTONUP:
    if (inClose(GET_X_LPARAM(lp), GET_Y_LPARAM(lp))) DestroyWindow(h);
    return 0;
  case WM_MOUSEMOVE: {
    bool hx = inClose(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
    int hv = hx ? -1 : hitItem(GET_Y_LPARAM(lp));
    if (hv != g_hover || hx != g_hoverX) { g_hover = hv; g_hoverX = hx; redraw(); }
    TRACKMOUSEEVENT t = {sizeof t, TME_LEAVE, h, 0}; TrackMouseEvent(&t);
    return 0;
  }
  case WM_MOUSELEAVE: if (g_hover != -1 || g_hoverX) { g_hover = -1; g_hoverX = false; redraw(); } return 0;
  case WM_LBUTTONDBLCLK: {
    int i = hitItem(GET_Y_LPARAM(lp));
    if (i >= 0) ShellExecuteW(nullptr, L"open", g_items[i].path.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    return 0;
  }
  case WM_RBUTTONUP: {
    HMENU m = CreatePopupMenu();
    AppendMenuW(m, MF_STRING, MENU_REFRESH, L"Refresh");
    AppendMenuW(m, MF_STRING, MENU_OPENFOLDER, L"Open Desktop folder");
    AppendMenuW(m, MF_STRING | (autostartOn() ? MF_CHECKED : 0), MENU_AUTOSTART, L"Start with Windows");
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(m, MF_STRING, MENU_QUIT, L"Quit ggdesk");
    POINT pt; GetCursorPos(&pt);
    SetForegroundWindow(h);
    int c = TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, h, nullptr);
    DestroyMenu(m);
    if (c == MENU_QUIT) DestroyWindow(h);
    else if (c == MENU_REFRESH) refresh();
    else if (c == MENU_AUTOSTART) autostartSet(!autostartOn());
    else if (c == MENU_OPENFOLDER && !g_dirs[0].empty()) ShellExecuteW(nullptr, L"open", g_dirs[0].c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    return 0;
  }
  case WM_CLOSE: return 0;  // always open: only the right-click menu quits it
  case WM_ENDSESSION: if (wp) showIcons(); return 0;
  case WM_DESTROY: showIcons(); PostQuitMessage(0); return 0;
  }
  return DefWindowProcW(h, msg, wp, lp);
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int) {
  HANDLE mtx = CreateMutexW(nullptr, TRUE, L"ggdesk_single_instance");
  if (GetLastError() == ERROR_ALREADY_EXISTS) return 0;
  SetProcessDPIAware();
  CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

  if (sizeof FONT_TTF > 12) {
    DWORD nf = 0;
    if (AddFontMemResourceEx((void*)FONT_TTF, (DWORD)sizeof FONT_TTF, 0, &nf)) g_face = ttfFamily();
  }
  g_dirs[0] = knownFolder(FOLDERID_Desktop);
  g_dirs[1] = knownFolder(FOLDERID_PublicDesktop);
  if (g_dirs[1] == g_dirs[0]) g_dirs[1].clear();

  WNDCLASSEXW wc = {sizeof wc};
  wc.style = CS_DBLCLKS; wc.lpfnWndProc = wndProc; wc.hInstance = inst;
  wc.hCursor = LoadCursor(nullptr, IDC_ARROW); wc.lpszClassName = L"ggdesk";
  wc.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
  RegisterClassExW(&wc);
  // popup (no title bar) + tool window (no taskbar button, not in alt-tab) + never takes focus
  g_wnd = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_LAYERED, L"ggdesk", L"ggdesk", WS_POPUP,
                          0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), nullptr, nullptr, inst, nullptr);
  if (!g_wnd) return 1;
  scan(); watchStart();
  layout();
  redraw();
  hideIcons();
  ShowWindow(g_wnd, SW_SHOWNOACTIVATE);
  SetTimer(g_wnd, 1, 500, nullptr);
  g_kbHook = SetWindowsHookExW(WH_KEYBOARD_LL, kbProc, inst, 0);

  MSG msg;
  while (GetMessageW(&msg, nullptr, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
  if (g_kbHook) UnhookWindowsHookEx(g_kbHook);
  for (auto w : g_watch) if (w != INVALID_HANDLE_VALUE) FindCloseChangeNotification(w);
  if (g_font) DeleteObject(g_font);
  CoUninitialize();
  if (mtx) { ReleaseMutex(mtx); CloseHandle(mtx); }
  return 0;
}
