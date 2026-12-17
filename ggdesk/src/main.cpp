// ggdesk: a borderless see-through layer that fills the whole primary screen (under the taskbar too), stays
// behind every other window, hides the normal desktop icons and lists everything on the desktop in one white
// column. Top right: an options cog and a close X. Win+D is taken over to minimize everything down to ggdesk.
// Raw Win32 + GDI, no libraries. Default text is goochie's MS Sans Serif, baked into the exe.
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
#include <commdlg.h>
#include <string>
#include <vector>
#include <algorithm>
#include <stdint.h>

static const uint8_t FONT_TTF[] = {
#include "font_mssans.inc"
};

static const int MENU_QUIT = 1, MENU_REFRESH = 2, MENU_OPTIONS = 3, MENU_OPENFOLDER = 4;
static const wchar_t* RUNKEY = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
static const wchar_t* CFGKEY = L"Software\\ggdesk";

struct Item { std::wstring name, path; bool dir; };

// settings, kept in HKCU\Software\ggdesk. face "" = the built-in MS Sans Serif
struct Settings {
  std::wstring face; int size = 16; bool aa = false, taskbar = false;
  COLORREF text = RGB(255, 255, 255), hi = RGB(0, 0, 0);   // text colour, hover highlight colour
};
static const int HI_ALPHA = 120;   // how solid the hover highlight is (0-255)
static Settings g_set;

static HINSTANCE g_inst;
static HWND g_wnd, g_opts;
static HFONT g_font, g_uiFont;
static HICON g_iconBig, g_iconSmall;
static int g_lineH = 22;
static std::vector<Item> g_items;
static int g_scroll = 0, g_hover = -1, g_hoverBtn = 0;   // g_hoverBtn: 1 close X, 2 options cog
static std::wstring g_dirs[2];
static HANDLE g_watch[2] = {INVALID_HANDLE_VALUE, INVALID_HANDLE_VALUE};
static std::wstring g_face;   // family name inside the baked TTF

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

static int lineH() { return g_lineH; }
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

// ---- settings in the registry ----
static void loadSettings() {
  HKEY k; if (RegOpenKeyExW(HKEY_CURRENT_USER, CFGKEY, 0, KEY_READ, &k) != ERROR_SUCCESS) return;
  wchar_t buf[128] = {0}; DWORD n = sizeof buf - sizeof(wchar_t), t = 0;
  if (RegQueryValueExW(k, L"Face", nullptr, &t, (BYTE*)buf, &n) == ERROR_SUCCESS && t == REG_SZ) g_set.face = buf;
  auto dw = [&](const wchar_t* name, DWORD def) {
    DWORD v = def, sz = sizeof v, ty = 0;
    if (RegQueryValueExW(k, name, nullptr, &ty, (BYTE*)&v, &sz) != ERROR_SUCCESS || ty != REG_DWORD) v = def;
    return v;
  };
  g_set.size = (int)dw(L"Size", 16);
  if (g_set.size < 6 || g_set.size > 200) g_set.size = 16;
  g_set.aa = dw(L"Antialias", 0) != 0;
  g_set.taskbar = dw(L"TaskbarIcon", 0) != 0;
  g_set.text = dw(L"TextColor", RGB(255, 255, 255)) & 0xFFFFFF;
  g_set.hi = dw(L"HighlightColor", RGB(0, 0, 0)) & 0xFFFFFF;
  RegCloseKey(k);
}

static void saveSettings() {
  HKEY k; if (RegCreateKeyExW(HKEY_CURRENT_USER, CFGKEY, 0, nullptr, 0, KEY_SET_VALUE, nullptr, &k, nullptr) != ERROR_SUCCESS) return;
  RegSetValueExW(k, L"Face", 0, REG_SZ, (const BYTE*)g_set.face.c_str(), (DWORD)((g_set.face.size() + 1) * sizeof(wchar_t)));
  DWORD v = (DWORD)g_set.size; RegSetValueExW(k, L"Size", 0, REG_DWORD, (const BYTE*)&v, sizeof v);
  v = g_set.aa; RegSetValueExW(k, L"Antialias", 0, REG_DWORD, (const BYTE*)&v, sizeof v);
  v = g_set.taskbar; RegSetValueExW(k, L"TaskbarIcon", 0, REG_DWORD, (const BYTE*)&v, sizeof v);
  v = g_set.text; RegSetValueExW(k, L"TextColor", 0, REG_DWORD, (const BYTE*)&v, sizeof v);
  v = g_set.hi; RegSetValueExW(k, L"HighlightColor", 0, REG_DWORD, (const BYTE*)&v, sizeof v);
  RegCloseKey(k);
}

static HFONT makeFont(int px) {
  std::wstring face = g_set.face.empty() ? (g_face.empty() ? L"MS Sans Serif" : g_face) : g_set.face;
  // grayscale anti-aliasing (not ClearType: its colour fringes look wrong on a see-through layer)
  return CreateFontW(-px, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                     g_set.aa ? ANTIALIASED_QUALITY : NONANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, face.c_str());
}

// ---- top-right buttons ----
static const int BTN = 12, BTN_PAD = 5;
static RECT closeRect() {
  int w = GetSystemMetrics(SM_CXSCREEN), m = margin();
  RECT r = {w - m - BTN - BTN_PAD * 2, m - BTN_PAD, w - m + 1, m + BTN + BTN_PAD};
  return r;
}
static RECT optsRect() {
  RECT r = closeRect(); int d = r.right - r.left + 2;
  r.left -= d; r.right -= d;
  return r;
}
static int hitButton(int x, int y) {
  POINT p = {x, y}; RECT a = closeRect(), b = optsRect();
  if (PtInRect(&a, p)) return 1;
  if (PtInRect(&b, p)) return 2;
  return 0;
}
static const char* COG[BTN] = {
  "....####....",
  ".##.####.##.",
  ".##########.",
  "..###..###..",
  "####....####",
  "###......###",
  "###......###",
  "####....####",
  "..###..###..",
  ".##########.",
  ".##.####.##.",
  "....####....",
};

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
// (white, with a solid black shadow 1px down-right so it reads on any wallpaper), the buttons and the dark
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
  int lh = lineH(), m = margin();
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
    TextOutW(dc, m, y + 3, t.c_str(), (int)t.size());
  }
  if (g_items.empty()) TextOutW(dc, m, m + 3, L"(desktop is empty)", 18);
  // close X: two 2px-thick white diagonals. options: a pixel cog. Both shadowed like the text.
  RECT xr = closeRect(), orc = optsRect();
  if (g_hoverBtn == 1) hov = xr;
  if (g_hoverBtn == 2) hov = orc;
  for (int k = 0; k < BTN; k++)
    for (int t = 0; t < 2; t++) {
      int x0 = xr.left + BTN_PAD + k + t, x1 = xr.left + BTN_PAD + BTN - 2 - k + t, yy = xr.top + BTN_PAD + k;
      SetPixelV(dc, x0, yy, RGB(255, 255, 255)); SetPixelV(dc, x1, yy, RGB(255, 255, 255));
    }
  for (int y = 0; y < BTN; y++)
    for (int x = 0; x < BTN; x++)
      if (COG[y][x] == '#') SetPixelV(dc, orc.left + BTN_PAD + x, orc.top + BTN_PAD + y, RGB(255, 255, 255));
  GdiFlush();
  uint32_t* px = (uint32_t*)bits;
  std::vector<uint8_t> cov((size_t)w * h);   // text coverage: 0/255 without AA, grey levels with it
  for (size_t i = 0; i < cov.size(); i++) cov[i] = (uint8_t)(px[i] & 0xFF);
  int tr = GetRValue(g_set.text), tg = GetGValue(g_set.text), tb = GetBValue(g_set.text);
  int hr = GetRValue(g_set.hi), hg = GetGValue(g_set.hi), hb = GetBValue(g_set.hi);
  for (int y = 0; y < h; y++)
    for (int x = 0; x < w; x++) {
      size_t i = (size_t)y * w + x;
      int c = cov[i];
      int sh = (x >= 1 && y >= 1) ? cov[i - w - 1] : 0;
      bool inHi = x >= hov.left && x < hov.right && y >= hov.top && y < hov.bottom;
      int b = inHi ? HI_ALPHA : 1;
      // layers, bottom up, all premultiplied: highlight (or nearly clear), black shadow, coloured text
      int ua = sh + (255 - sh) * b / 255;
      int k = inHi ? (255 - sh) * b / 255 : 0;       // how much highlight colour survives under the shadow
      int ur = hr * k / 255, ug = hg * k / 255, ub = hb * k / 255;
      int a = c + (255 - c) * ua / 255;
      int r = (tr * c + (255 - c) * ur) / 255, g = (tg * c + (255 - c) * ug) / 255, bl = (tb * c + (255 - c) * ub) / 255;
      px[i] = (uint32_t)a << 24 | (uint32_t)r << 16 | (uint32_t)g << 8 | (uint32_t)bl;
    }
  POINT dst = {rc.left, rc.top}, src = {0, 0}; SIZE sz = {w, h};
  BLENDFUNCTION bf = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
  UpdateLayeredWindow(g_wnd, scr, &dst, &sz, dc, &src, 0, &bf, ULW_ALPHA);
  SelectObject(dc, of); SelectObject(dc, ob); DeleteObject(bm); DeleteDC(dc); ReleaseDC(nullptr, scr);
}

// Taskbar button on/off: WS_EX_APPWINDOW gives a button, WS_EX_TOOLWINDOW hides it. The style only takes
// effect while the window is hidden, so it blinks once.
static void applyTaskbar() {
  LONG ex = GetWindowLongW(g_wnd, GWL_EXSTYLE);
  LONG want = (ex & ~(WS_EX_TOOLWINDOW | WS_EX_APPWINDOW)) | (g_set.taskbar ? WS_EX_APPWINDOW : WS_EX_TOOLWINDOW);
  if (want == ex) return;
  ShowWindow(g_wnd, SW_HIDE);
  SetWindowLongW(g_wnd, GWL_EXSTYLE, want);
  ShowWindow(g_wnd, SW_SHOWNOACTIVATE);
}

static void applySettings() {
  if (g_font) DeleteObject(g_font);
  g_font = makeFont(g_set.size);
  HDC dc = GetDC(nullptr); HGDIOBJ o = SelectObject(dc, g_font);
  TEXTMETRICW tm = {}; GetTextMetricsW(dc, &tm);
  SelectObject(dc, o); ReleaseDC(nullptr, dc);
  g_lineH = (tm.tmHeight > 0 ? tm.tmHeight : g_set.size) + 6;
  clampScroll();
  applyTaskbar();
  redraw();
  saveSettings();
}

static void layout() {
  int w = GetSystemMetrics(SM_CXSCREEN), h = GetSystemMetrics(SM_CYSCREEN);
  SetWindowPos(g_wnd, HWND_BOTTOM, 0, 0, w, h, SWP_NOACTIVATE | SWP_SHOWWINDOW);
}

// ---- app icon (taskbar / options window): a blue tile with a white list on it, drawn at runtime ----
static HICON makeIcon(int size) {
  int s = size / 16;   // 1 at 16px, 2 at 32px
  std::vector<uint32_t> px((size_t)size * size, 0);
  for (int y = s; y < size - s; y++)
    for (int x = s; x < size - s; x++) px[(size_t)y * size + x] = 0xFF0000AA;
  int lens[4] = {9, 7, 8, 5};
  for (int r = 0; r < 4; r++)
    for (int y = 0; y < s; y++)
      for (int x = 0; x < lens[r] * s; x++) {
        int yy = (4 + r * 3) * s + y, xx = 4 * s + x;
        px[(size_t)yy * size + xx] = 0xFFFFFFFF;
        if (yy + s < size - s && xx + s < size - s && px[(size_t)(yy + s) * size + xx + s] != 0xFFFFFFFF)
          px[(size_t)(yy + s) * size + xx + s] = 0xFF000000;
      }
  BITMAPV5HEADER bh = {}; bh.bV5Size = sizeof bh; bh.bV5Width = size; bh.bV5Height = -size; bh.bV5Planes = 1;
  bh.bV5BitCount = 32; bh.bV5Compression = BI_BITFIELDS;
  bh.bV5RedMask = 0x00FF0000; bh.bV5GreenMask = 0x0000FF00; bh.bV5BlueMask = 0x000000FF; bh.bV5AlphaMask = 0xFF000000;
  HDC dc = GetDC(nullptr); void* bits = nullptr;
  HBITMAP col = CreateDIBSection(dc, (BITMAPINFO*)&bh, DIB_RGB_COLORS, &bits, nullptr, 0);
  ReleaseDC(nullptr, dc);
  if (!col || !bits) return LoadIcon(nullptr, IDI_APPLICATION);
  memcpy(bits, px.data(), px.size() * 4);
  HBITMAP mask = CreateBitmap(size, size, 1, 1, nullptr);
  ICONINFO ii = {TRUE, 0, 0, mask, col};
  HICON ic = CreateIconIndirect(&ii);
  DeleteObject(col); DeleteObject(mask);
  return ic ? ic : LoadIcon(nullptr, IDI_APPLICATION);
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

// ---- options window ----
enum { ID_FONT = 101, ID_SIZE, ID_AA, ID_TASKBAR, ID_BOOT, ID_OK, ID_TEXTCOL, ID_HICOL };
static HWND g_cFont, g_cSize, g_cAA, g_cTaskbar, g_cBoot;
static const int OPT_W = 380, OPT_H = 370;
static const RECT PREVIEW = {12, 214, OPT_W - 12, OPT_H - 48};
static const RECT SWATCH_TEXT = {130, 155, 160, 175}, SWATCH_HI = {326, 155, 356, 175};
static COLORREF g_custom[16];

static bool pickColor(HWND owner, COLORREF& c) {
  CHOOSECOLORW cc = {sizeof cc};
  cc.hwndOwner = owner; cc.rgbResult = c; cc.lpCustColors = g_custom; cc.Flags = CC_RGBINIT | CC_FULLOPEN;
  if (!ChooseColorW(&cc)) return false;
  c = cc.rgbResult; return true;
}
static void drawSwatch(HDC dc, RECT r, COLORREF c) {
  HBRUSH b = CreateSolidBrush(c); FillRect(dc, &r, b); DeleteObject(b);
  FrameRect(dc, &r, (HBRUSH)GetStockObject(BLACK_BRUSH));
}
static const int SIZES[] = {8, 9, 10, 11, 12, 13, 14, 15, 16, 18, 20, 22, 24, 26, 28, 32, 36, 40, 48, 56, 64, 72};

static int CALLBACK fontEnum(const LOGFONTW* lf, const TEXTMETRICW*, DWORD, LPARAM lp) {
  if (lf->lfFaceName[0] != L'@') ((std::vector<std::wstring>*)lp)->push_back(lf->lfFaceName);
  return 1;
}

static void optsFill() {
  // font list: the built-in one first, then every installed family
  SendMessageW(g_cFont, CB_RESETCONTENT, 0, 0);
  SendMessageW(g_cFont, CB_ADDSTRING, 0, (LPARAM)L"MS Sans Serif (built in)");
  std::vector<std::wstring> fams;
  HDC dc = GetDC(nullptr); LOGFONTW lf = {}; lf.lfCharSet = DEFAULT_CHARSET;
  EnumFontFamiliesExW(dc, &lf, (FONTENUMPROCW)fontEnum, (LPARAM)&fams, 0);
  ReleaseDC(nullptr, dc);
  std::sort(fams.begin(), fams.end(), [](const std::wstring& a, const std::wstring& b) { return _wcsicmp(a.c_str(), b.c_str()) < 0; });
  fams.erase(std::unique(fams.begin(), fams.end(), [](const std::wstring& a, const std::wstring& b) { return _wcsicmp(a.c_str(), b.c_str()) == 0; }), fams.end());
  int sel = 0;
  for (auto& f : fams) {
    int i = (int)SendMessageW(g_cFont, CB_ADDSTRING, 0, (LPARAM)f.c_str());
    if (!g_set.face.empty() && !_wcsicmp(f.c_str(), g_set.face.c_str())) sel = i;
  }
  SendMessageW(g_cFont, CB_SETCURSEL, sel, 0);
  SendMessageW(g_cSize, CB_RESETCONTENT, 0, 0);
  for (int s : SIZES) SendMessageW(g_cSize, CB_ADDSTRING, 0, (LPARAM)std::to_wstring(s).c_str());
  SetWindowTextW(g_cSize, std::to_wstring(g_set.size).c_str());
  Button_SetCheck(g_cAA, g_set.aa ? BST_CHECKED : BST_UNCHECKED);
  Button_SetCheck(g_cTaskbar, g_set.taskbar ? BST_CHECKED : BST_UNCHECKED);
  Button_SetCheck(g_cBoot, autostartOn() ? BST_CHECKED : BST_UNCHECKED);
}

static void optsChanged() {
  if (g_opts) { RECT r = PREVIEW; InvalidateRect(g_opts, &r, FALSE); }
  applySettings();
}

static LRESULT CALLBACK optsProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
  switch (msg) {
  case WM_CREATE: {
    auto mk = [&](const wchar_t* cls, const wchar_t* txt, DWORD st, int x, int y, int w, int hh, int id) {
      HWND c = CreateWindowExW(0, cls, txt, WS_CHILD | WS_VISIBLE | st, x, y, w, hh, h, (HMENU)(INT_PTR)id, g_inst, nullptr);
      SendMessageW(c, WM_SETFONT, (WPARAM)g_uiFont, TRUE);
      return c;
    };
    mk(L"STATIC", L"Font:", 0, 12, 15, 60, 16, 0);
    g_cFont = mk(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 80, 12, OPT_W - 92, 320, ID_FONT);
    mk(L"STATIC", L"Size (px):", 0, 12, 47, 66, 16, 0);
    g_cSize = mk(L"COMBOBOX", L"", CBS_DROPDOWN | WS_VSCROLL | WS_TABSTOP, 80, 44, 80, 260, ID_SIZE);
    g_cAA = mk(L"BUTTON", L"Anti-aliasing", BS_AUTOCHECKBOX | WS_TABSTOP, 12, 78, 300, 20, ID_AA);
    g_cTaskbar = mk(L"BUTTON", L"Show taskbar icon", BS_AUTOCHECKBOX | WS_TABSTOP, 12, 102, 300, 20, ID_TASKBAR);
    g_cBoot = mk(L"BUTTON", L"Start at boot", BS_AUTOCHECKBOX | WS_TABSTOP, 12, 126, 300, 20, ID_BOOT);
    mk(L"BUTTON", L"Text colour...", BS_PUSHBUTTON | WS_TABSTOP, 12, 153, 110, 24, ID_TEXTCOL);
    mk(L"BUTTON", L"Highlight colour...", BS_PUSHBUTTON | WS_TABSTOP, 190, 153, 128, 24, ID_HICOL);
    mk(L"STATIC", L"Preview:", 0, 12, 194, 100, 16, 0);
    mk(L"BUTTON", L"OK", BS_DEFPUSHBUTTON | WS_TABSTOP, OPT_W - 92, OPT_H - 36, 80, 24, ID_OK);
    optsFill();
    return 0;
  }
  case WM_COMMAND: {
    int id = LOWORD(wp), code = HIWORD(wp);
    if (id == ID_FONT && code == CBN_SELCHANGE) {
      int i = (int)SendMessageW(g_cFont, CB_GETCURSEL, 0, 0);
      if (i <= 0) g_set.face.clear();
      else {
        int n = (int)SendMessageW(g_cFont, CB_GETLBTEXTLEN, i, 0);
        std::wstring f(n + 1, L'\0'); SendMessageW(g_cFont, CB_GETLBTEXT, i, (LPARAM)&f[0]); f.resize(n);
        g_set.face = f;
      }
      optsChanged();
    } else if (id == ID_SIZE && (code == CBN_SELCHANGE || code == CBN_EDITCHANGE)) {
      wchar_t buf[16] = {0};
      int i = (int)SendMessageW(g_cSize, CB_GETCURSEL, 0, 0);
      if (code == CBN_SELCHANGE && i >= 0) SendMessageW(g_cSize, CB_GETLBTEXT, i, (LPARAM)buf);
      else GetWindowTextW(g_cSize, buf, 16);
      int v = _wtoi(buf);
      if (v >= 6 && v <= 200 && v != g_set.size) { g_set.size = v; optsChanged(); }
    } else if (id == ID_AA && code == BN_CLICKED) {
      g_set.aa = Button_GetCheck(g_cAA) == BST_CHECKED; optsChanged();
    } else if (id == ID_TASKBAR && code == BN_CLICKED) {
      g_set.taskbar = Button_GetCheck(g_cTaskbar) == BST_CHECKED; optsChanged();
    } else if (id == ID_BOOT && code == BN_CLICKED) {
      autostartSet(Button_GetCheck(g_cBoot) == BST_CHECKED);
      Button_SetCheck(g_cBoot, autostartOn() ? BST_CHECKED : BST_UNCHECKED);
    } else if ((id == ID_TEXTCOL || id == ID_HICOL) && code == BN_CLICKED) {
      COLORREF& c = id == ID_TEXTCOL ? g_set.text : g_set.hi;
      if (pickColor(h, c)) {
        RECT s = id == ID_TEXTCOL ? SWATCH_TEXT : SWATCH_HI; InvalidateRect(h, &s, FALSE);
        optsChanged();
      }
    } else if (id == ID_OK || id == IDOK || id == IDCANCEL) DestroyWindow(h);
    return 0;
  }
  case WM_PAINT: {
    // preview: the real font as it will look, over a classic teal desktop
    PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps);
    drawSwatch(dc, SWATCH_TEXT, g_set.text);
    drawSwatch(dc, SWATCH_HI, g_set.hi);
    RECT r = PREVIEW;
    HBRUSH bg = CreateSolidBrush(RGB(0, 128, 128)); FillRect(dc, &r, bg); DeleteObject(bg);
    FrameRect(dc, &r, (HBRUSH)GetStockObject(BLACK_BRUSH));
    HRGN clip = CreateRectRgn(r.left + 1, r.top + 1, r.right - 1, r.bottom - 1); SelectClipRgn(dc, clip);
    HGDIOBJ of = SelectObject(dc, g_font);
    SetBkMode(dc, TRANSPARENT);
    std::vector<std::wstring> lines;
    for (size_t i = 0; i < g_items.size() && lines.size() < 3; i++) lines.push_back(g_items[i].name + (g_items[i].dir ? L"\\" : L""));
    const wchar_t* defs[] = {L"My Computer", L"Recycle Bin", L"Projects\\"};
    for (int i = 0; lines.size() < 3; i++) lines.push_back(defs[i]);
    for (size_t i = 0; i < lines.size(); i++) {
      int x = r.left + 10, top = r.top + 8 + (int)i * lineH(), y = top + 3;
      if (i == 1) {
        // the second line shows the hover highlight, blended over the teal like on the real desktop
        SIZE sz = {}; GetTextExtentPoint32W(dc, lines[i].c_str(), (int)lines[i].size(), &sz);
        auto mix = [](int bgc, int hc) { return (hc * HI_ALPHA + bgc * (255 - HI_ALPHA)) / 255; };
        COLORREF hc = RGB(mix(0, GetRValue(g_set.hi)), mix(128, GetGValue(g_set.hi)), mix(128, GetBValue(g_set.hi)));
        RECT hr = {x - 3, top, x + sz.cx + 4, top + lineH()};
        HBRUSH hb = CreateSolidBrush(hc); FillRect(dc, &hr, hb); DeleteObject(hb);
      }
      SetTextColor(dc, RGB(0, 0, 0)); TextOutW(dc, x + 1, y + 1, lines[i].c_str(), (int)lines[i].size());
      SetTextColor(dc, g_set.text); TextOutW(dc, x, y, lines[i].c_str(), (int)lines[i].size());
    }
    SelectObject(dc, of); SelectClipRgn(dc, nullptr); DeleteObject(clip);
    EndPaint(h, &ps);
    return 0;
  }
  case WM_CTLCOLORSTATIC: case WM_CTLCOLORBTN: {
    SetBkColor((HDC)wp, GetSysColor(COLOR_BTNFACE));
    return (LRESULT)GetSysColorBrush(COLOR_BTNFACE);
  }
  case WM_DESTROY: g_opts = nullptr; return 0;
  }
  return DefWindowProcW(h, msg, wp, lp);
}

static void openOptions() {
  if (g_opts) { ShowWindow(g_opts, SW_RESTORE); SetForegroundWindow(g_opts); return; }
  DWORD st = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
  RECT r = {0, 0, OPT_W, OPT_H}; AdjustWindowRect(&r, st, FALSE);
  int w = r.right - r.left, hh = r.bottom - r.top;
  int x = (GetSystemMetrics(SM_CXSCREEN) - w) / 2, y = (GetSystemMetrics(SM_CYSCREEN) - hh) / 2;
  g_opts = CreateWindowExW(0, L"ggdesk_opts", L"ggdesk options", st, x, y, w, hh, nullptr, nullptr, g_inst, nullptr);
  if (!g_opts) return;
  ShowWindow(g_opts, SW_SHOW);
  SetForegroundWindow(g_opts);
}

// ---- main window ----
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
  case WM_SYSCOMMAND:
    if ((wp & 0xFFF0) == SC_MINIMIZE || (wp & 0xFFF0) == SC_MAXIMIZE || (wp & 0xFFF0) == SC_CLOSE) return 0;
    break;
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
  case WM_LBUTTONUP: {
    int b = hitButton(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
    if (b == 1) DestroyWindow(h);
    else if (b == 2) openOptions();
    return 0;
  }
  case WM_MOUSEMOVE: {
    int hb = hitButton(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
    int hv = hb ? -1 : hitItem(GET_Y_LPARAM(lp));
    if (hv != g_hover || hb != g_hoverBtn) { g_hover = hv; g_hoverBtn = hb; redraw(); }
    TRACKMOUSEEVENT t = {sizeof t, TME_LEAVE, h, 0}; TrackMouseEvent(&t);
    return 0;
  }
  case WM_MOUSELEAVE: if (g_hover != -1 || g_hoverBtn) { g_hover = -1; g_hoverBtn = 0; redraw(); } return 0;
  case WM_LBUTTONDOWN: {
    // double-click detection done by hand: a never-activated layered window can miss WM_LBUTTONDBLCLK
    static DWORD lastT; static POINT lastP; static int lastI = -1;
    int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
    if (hitButton(x, y)) { lastI = -1; return 0; }
    int i = hitItem(y);
    DWORD t = GetMessageTime();
    bool dbl = i >= 0 && i == lastI && t - lastT <= GetDoubleClickTime() &&
               abs(x - lastP.x) <= GetSystemMetrics(SM_CXDOUBLECLK) && abs(y - lastP.y) <= GetSystemMetrics(SM_CYDOUBLECLK);
    if (dbl) {
      lastI = -1;
      // ggdesk never takes focus, so hand the right to come to the front over to whatever it opens
      AllowSetForegroundWindow(ASFW_ANY);
      SHELLEXECUTEINFOW se = {sizeof se};
      se.fMask = SEE_MASK_ASYNCOK; se.hwnd = h; se.lpVerb = nullptr; se.lpFile = g_items[i].path.c_str(); se.nShow = SW_SHOWNORMAL;
      if (!ShellExecuteExW(&se)) {
        // no default verb (no app associated): show Windows' "open with" picker
        se.lpVerb = L"openas"; ShellExecuteExW(&se);
      }
    } else { lastI = i; lastT = t; lastP = {x, y}; }
    return 0;
  }
  case WM_RBUTTONUP: {
    HMENU m = CreatePopupMenu();
    AppendMenuW(m, MF_STRING, MENU_REFRESH, L"Refresh");
    AppendMenuW(m, MF_STRING, MENU_OPENFOLDER, L"Open Desktop folder");
    AppendMenuW(m, MF_STRING, MENU_OPTIONS, L"Options...");
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(m, MF_STRING, MENU_QUIT, L"Quit ggdesk");
    POINT pt; GetCursorPos(&pt);
    SetForegroundWindow(h);
    int c = TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, h, nullptr);
    DestroyMenu(m);
    if (c == MENU_QUIT) DestroyWindow(h);
    else if (c == MENU_REFRESH) refresh();
    else if (c == MENU_OPTIONS) openOptions();
    else if (c == MENU_OPENFOLDER && !g_dirs[0].empty()) ShellExecuteW(nullptr, L"open", g_dirs[0].c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    return 0;
  }
  case WM_CLOSE: return 0;  // always open: only the X or the menu quits it
  case WM_ENDSESSION: if (wp) showIcons(); return 0;
  case WM_DESTROY: if (g_opts) DestroyWindow(g_opts); showIcons(); PostQuitMessage(0); return 0;
  }
  return DefWindowProcW(h, msg, wp, lp);
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int) {
  HANDLE mtx = CreateMutexW(nullptr, TRUE, L"ggdesk_single_instance");
  if (GetLastError() == ERROR_ALREADY_EXISTS) return 0;
  g_inst = inst;
  SetProcessDPIAware();
  CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

  if (sizeof FONT_TTF > 12) {
    DWORD nf = 0;
    if (AddFontMemResourceEx((void*)FONT_TTF, (DWORD)sizeof FONT_TTF, 0, &nf)) g_face = ttfFamily();
  }
  g_uiFont = CreateFontW(-11, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                         NONANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, g_face.empty() ? L"MS Sans Serif" : g_face.c_str());
  loadSettings();
  g_dirs[0] = knownFolder(FOLDERID_Desktop);
  g_dirs[1] = knownFolder(FOLDERID_PublicDesktop);
  if (g_dirs[1] == g_dirs[0]) g_dirs[1].clear();
  g_iconBig = makeIcon(32); g_iconSmall = makeIcon(16);

  WNDCLASSEXW wc = {sizeof wc};
  wc.style = 0; wc.lpfnWndProc = wndProc; wc.hInstance = inst;
  wc.hCursor = LoadCursor(nullptr, IDC_ARROW); wc.lpszClassName = L"ggdesk";
  wc.hIcon = g_iconBig; wc.hIconSm = g_iconSmall;
  RegisterClassExW(&wc);
  WNDCLASSEXW oc = {sizeof oc};
  oc.lpfnWndProc = optsProc; oc.hInstance = inst; oc.hCursor = LoadCursor(nullptr, IDC_ARROW);
  oc.hbrBackground = GetSysColorBrush(COLOR_BTNFACE); oc.lpszClassName = L"ggdesk_opts";
  oc.hIcon = g_iconBig; oc.hIconSm = g_iconSmall;
  RegisterClassExW(&oc);
  // popup (no title bar) + never takes focus + per-pixel alpha. Taskbar button is a setting (applyTaskbar).
  g_wnd = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_LAYERED, L"ggdesk", L"ggdesk", WS_POPUP,
                          0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), nullptr, nullptr, inst, nullptr);
  if (!g_wnd) return 1;
  SendMessageW(g_wnd, WM_SETICON, ICON_BIG, (LPARAM)g_iconBig);
  SendMessageW(g_wnd, WM_SETICON, ICON_SMALL, (LPARAM)g_iconSmall);
  scan(); watchStart();
  layout();
  ShowWindow(g_wnd, SW_SHOWNOACTIVATE);
  applySettings();
  hideIcons();
  SetTimer(g_wnd, 1, 500, nullptr);
  g_kbHook = SetWindowsHookExW(WH_KEYBOARD_LL, kbProc, inst, 0);

  MSG msg;
  while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
    if (g_opts && IsDialogMessageW(g_opts, &msg)) continue;
    TranslateMessage(&msg); DispatchMessageW(&msg);
  }
  if (g_kbHook) UnhookWindowsHookEx(g_kbHook);
  for (auto w : g_watch) if (w != INVALID_HANDLE_VALUE) FindCloseChangeNotification(w);
  if (g_font) DeleteObject(g_font);
  if (g_uiFont) DeleteObject(g_uiFont);
  CoUninitialize();
  if (mtx) { ReleaseMutex(mtx); CloseHandle(mtx); }
  return 0;
}
