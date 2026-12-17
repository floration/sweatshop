// ggdesk: a borderless see-through layer that fills the whole primary screen (under the taskbar too), stays
// behind every other window, hides the normal desktop icons and shows columns of files and folders over the
// wallpaper. Each column has an editable title and lists the contents of one or more folders, merged.
// Top right: an options cog and a close X. Win+D is taken over to minimize everything down to ggdesk.
// Raw Win32 + GDI, no libraries. Default text is goochie's MS Sans Serif, baked into the exe.
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <shlobj.h>
#include <shellapi.h>
#include <commdlg.h>
#include <string>
#include <vector>
#include <algorithm>
#include <stdint.h>
#include <stdlib.h>

static const uint8_t FONT_TTF[] = {
#include "font_mssans.inc"
};

static const wchar_t* RUNKEY = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
static const wchar_t* CFGKEY = L"Software\\ggdesk";

struct Item {
  std::wstring name, path, ext;   // ext: first 3 letters of the extension, upper case
  bool dir;
  uint64_t size = 0, mtime = 0;   // bytes, last-write FILETIME
};
// colour rule: "file if size larger than / older than <value unit>, colour it"
struct Rule {
  int type = 0;      // 0 size larger than, 1 older than
  double value = 1;
  int unit = 1;      // size: 0 KB 1 MB 2 GB; age: 0 minutes 1 hours 2 days
  COLORREF color = RGB(255, 80, 80);
};
static const wchar_t* SIZE_UNITS[3] = {L"KB", L"MB", L"GB"};
static const wchar_t* AGE_UNITS[3] = {L"minutes", L"hours", L"days"};
struct Column {
  std::wstring title;
  std::vector<std::wstring> folders;   // contents of all of these, merged
  std::vector<Rule> rules;             // last matching rule wins
  int maxW = 320;                      // column width limit in px; longer names end in "..."
  std::vector<Item> items;
  int scroll = 0;
  int x = 0, w = 0;                    // laid out each redraw
};

// settings, kept in HKCU\Software\ggdesk. face "" = the built-in MS Sans Serif
struct Settings {
  std::wstring face = L"Consolas"; int size = 16; bool aa = true;
  bool tray = true;       // icon in the notification area
  bool taskbar = false;   // button on the taskbar
  int extSize = 0;   // extension label size in px, 0 = auto (fits the row)
  COLORREF text = RGB(255, 255, 255), hi = RGB(0, 0, 0);   // text colour, hover highlight colour
};
static const int HI_ALPHA = 120;   // how solid the hover highlight is (0-255)
static Settings g_set;

static HINSTANCE g_inst;
static HWND g_wnd, g_opts, g_colWnd, g_renameEdit;
static HFONT g_font, g_uiFont, g_extFont;   // g_extFont: small monospace for the extension boxes
static int g_boxSide = 16;                   // extension box width (also the slot the names start after)
static int g_extH = 16;                      // extension box height
static HICON g_iconBig, g_iconSmall;
static int g_lineH = 22;
static std::vector<Column> g_cols;
static int g_hoverCol = -1, g_hoverItem = -1, g_hoverBtn = 0;   // item -2 = the title; btn 1 close X, 2 cog
static int g_selCol = -1; static std::wstring g_selPath;          // selected item (kept by path across rescans)
static const int SEL_ALPHA_ACTIVE = 170, SEL_ALPHA_INACTIVE = 80;
static bool g_active;   // ggdesk is the active window (tracked from WM_ACTIVATE)
static bool isActive() { return g_active; }
static std::vector<HANDLE> g_watch;
static std::wstring g_face;   // family name inside the baked TTF
static int g_renameCol = -1, g_editCol = -1;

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

static void scanColumn(Column& c) {
  c.items.clear();
  for (auto& d : c.folders) {
    if (d.empty()) continue;
    WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW((d + L"\\*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) continue;
    do {
      std::wstring n = fd.cFileName;
      if (n == L"." || n == L"..") continue;
      if (fd.dwFileAttributes & (FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM)) continue;
      Item it; it.path = d + L"\\" + n; it.dir = (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
      it.size = (uint64_t)fd.nFileSizeHigh << 32 | fd.nFileSizeLow;
      it.mtime = (uint64_t)fd.ftLastWriteTime.dwHighDateTime << 32 | fd.ftLastWriteTime.dwLowDateTime;
      if (!it.dir) {
        size_t dot = n.rfind(L'.');
        if (dot != std::wstring::npos && dot > 0 && dot + 1 < n.size())
          for (size_t q = dot + 1; q < n.size() && it.ext.size() < 3; q++) it.ext += (wchar_t)towupper(n[q]);
      }
      if (!it.dir && (endsWithI(n, L".lnk") || endsWithI(n, L".url"))) n.resize(n.size() - 4);
      it.name = n + (it.dir ? L"\\" : L"");
      c.items.push_back(it);
    } while (FindNextFileW(h, &fd));
    FindClose(h);
  }
  std::sort(c.items.begin(), c.items.end(), [](const Item& a, const Item& b) {
    if (a.dir != b.dir) return a.dir;
    return _wcsicmp(a.name.c_str(), b.name.c_str()) < 0;
  });
}
static void scanAll() { for (auto& c : g_cols) scanColumn(c); }

static uint64_t nowFT() { FILETIME f; GetSystemTimeAsFileTime(&f); return (uint64_t)f.dwHighDateTime << 32 | f.dwLowDateTime; }
static bool ruleMatches(const Rule& r, const Item& it, uint64_t now) {
  if (it.dir) return false;   // files only
  if (r.type == 0) {
    double lim = r.value * (r.unit == 0 ? 1024.0 : r.unit == 1 ? 1048576.0 : 1073741824.0);
    return (double)it.size > lim;
  }
  double secs = r.value * (r.unit == 0 ? 60.0 : r.unit == 1 ? 3600.0 : 86400.0);
  return now > it.mtime && (double)(now - it.mtime) / 1e7 > secs;
}
static bool ruleColor(const Column& c, const Item& it, uint64_t now, COLORREF* out) {
  bool hit = false;
  for (auto& r : c.rules) if (ruleMatches(r, it, now)) { *out = r.color; hit = true; }
  return hit;
}
static std::wstring ruleText(const Rule& r) {
  wchar_t b[96];
  swprintf(b, 96, L"%s %g %s", r.type == 0 ? L"Size larger than" : L"Older than", r.value,
           (r.type == 0 ? SIZE_UNITS : AGE_UNITS)[std::max(0, std::min(2, r.unit))]);
  return b;
}
// saved as "type:value:unit:colour" joined with ';'
static std::wstring rulesToStr(const std::vector<Rule>& rs) {
  std::wstring s;
  for (auto& r : rs) {
    wchar_t b[64]; swprintf(b, 64, L"%d:%g:%d:%u", r.type, r.value, r.unit, (unsigned)r.color);
    if (!s.empty()) s += L";";
    s += b;
  }
  return s;
}
static std::vector<Rule> rulesFromStr(const std::wstring& s) {
  std::vector<Rule> rs; size_t p = 0;
  while (p < s.size()) {
    size_t q = s.find(L';', p); if (q == std::wstring::npos) q = s.size();
    Rule r; int t = 0, u = 0; double v = 0; unsigned col = 0;
    if (swscanf(s.substr(p, q - p).c_str(), L"%d:%lf:%d:%u", &t, &v, &u, &col) == 4 && v >= 0) {
      r.type = t ? 1 : 0; r.value = v; r.unit = std::max(0, std::min(2, u)); r.color = col & 0xFFFFFF;
      rs.push_back(r);
    }
    p = q + 1;
  }
  return rs;
}

// one change notification per distinct folder; any of them firing rescans everything
static void watchStart() {
  for (HANDLE h : g_watch) FindCloseChangeNotification(h);
  g_watch.clear();
  std::vector<std::wstring> seen;
  for (auto& c : g_cols)
    for (auto& f : c.folders) {
      bool dup = false;
      for (auto& s : seen) if (!_wcsicmp(s.c_str(), f.c_str())) dup = true;
      if (dup || f.empty()) continue;
      seen.push_back(f);
      HANDLE h = FindFirstChangeNotificationW(f.c_str(), FALSE,
        FILE_NOTIFY_CHANGE_FILE_NAME | FILE_NOTIFY_CHANGE_DIR_NAME | FILE_NOTIFY_CHANGE_ATTRIBUTES);
      if (h != INVALID_HANDLE_VALUE) g_watch.push_back(h);
    }
}

static bool watchFired() {
  bool f = false;
  for (HANDLE h : g_watch)
    if (WaitForSingleObject(h, 0) == WAIT_OBJECT_0) { f = true; FindNextChangeNotification(h); }
  return f;
}

static int lineH() { return g_lineH; }
static int margin() { return 10; }
static int titleH() { return g_lineH + 4; }
static int itemsTop() { return margin() + titleH() + 4; }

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

// ---- settings and columns in the registry ----
static std::wstring regStr(HKEY k, const wchar_t* name, bool* ok = nullptr) {
  DWORD t = 0, n = 0;
  if (ok) *ok = false;
  if (RegQueryValueExW(k, name, nullptr, &t, nullptr, &n) != ERROR_SUCCESS || t != REG_SZ) return L"";
  std::wstring s(n / sizeof(wchar_t) + 1, L'\0');
  if (RegQueryValueExW(k, name, nullptr, &t, (BYTE*)&s[0], &n) != ERROR_SUCCESS) return L"";
  s.resize(wcslen(s.c_str()));
  if (ok) *ok = true;
  return s;
}
static DWORD regDw(HKEY k, const wchar_t* name, DWORD def) {
  DWORD v = def, sz = sizeof v, ty = 0;
  if (RegQueryValueExW(k, name, nullptr, &ty, (BYTE*)&v, &sz) != ERROR_SUCCESS || ty != REG_DWORD) v = def;
  return v;
}
static void regSetStr(HKEY k, const wchar_t* name, const std::wstring& s) {
  RegSetValueExW(k, name, 0, REG_SZ, (const BYTE*)s.c_str(), (DWORD)((s.size() + 1) * sizeof(wchar_t)));
}
static void regSetDw(HKEY k, const wchar_t* name, DWORD v) { RegSetValueExW(k, name, 0, REG_DWORD, (const BYTE*)&v, sizeof v); }

static void defaultColumns() {
  g_cols.clear();
  Column c; c.title = L"Desktop"; c.maxW = 400;
  std::wstring a = knownFolder(FOLDERID_Desktop), b = knownFolder(FOLDERID_PublicDesktop);
  if (!a.empty()) c.folders.push_back(a);
  if (!b.empty() && _wcsicmp(a.c_str(), b.c_str())) c.folders.push_back(b);
  g_cols.push_back(c);
}

static void loadSettings() {
  HKEY k;
  if (RegOpenKeyExW(HKEY_CURRENT_USER, CFGKEY, 0, KEY_READ, &k) != ERROR_SUCCESS) { defaultColumns(); return; }
  bool hasFace = false;
  std::wstring f0 = regStr(k, L"Face", &hasFace);
  if (hasFace) g_set.face = f0;
  g_set.size = (int)regDw(k, L"Size", 16);
  if (g_set.size < 6 || g_set.size > 200) g_set.size = 16;
  g_set.aa = regDw(k, L"Antialias", 1) != 0;
  if (regDw(k, L"Version", 1) < 2) {   // older saves: move once to the new default font (AA Consolas 16px)
    g_set.face = L"Consolas"; g_set.size = 16; g_set.aa = true;
  }
  g_set.extSize = (int)regDw(k, L"ExtSize", 0);
  if (g_set.extSize < 0 || g_set.extSize > 200) g_set.extSize = 0;
  g_set.taskbar = regDw(k, L"TaskbarIcon", 0) != 0;
  g_set.tray = regDw(k, L"TrayIcon", 1) != 0;
  g_set.text = regDw(k, L"TextColor", RGB(255, 255, 255)) & 0xFFFFFF;
  g_set.hi = regDw(k, L"HighlightColor", RGB(0, 0, 0)) & 0xFFFFFF;
  DWORD n = regDw(k, L"ColumnCount", 0xFFFFFFFF);
  if (n == 0xFFFFFFFF || n > 64) defaultColumns();
  else {
    g_cols.clear();
    for (DWORD i = 0; i < n; i++) {
      Column c; wchar_t nm[48];
      swprintf(nm, 48, L"Column%uTitle", i); c.title = regStr(k, nm);
      swprintf(nm, 48, L"Column%uWidth", i); c.maxW = (int)regDw(k, nm, 320);
      swprintf(nm, 48, L"Column%uFolders", i);
      std::wstring f = regStr(k, nm);   // '|'-separated (no path can contain '|')
      size_t p = 0;
      while (p <= f.size()) {
        size_t q = f.find(L'|', p); if (q == std::wstring::npos) q = f.size();
        if (q > p) c.folders.push_back(f.substr(p, q - p));
        p = q + 1;
      }
      swprintf(nm, 48, L"Column%uRules", i); c.rules = rulesFromStr(regStr(k, nm));
      if (c.maxW < 40 || c.maxW > 4000) c.maxW = 320;
      g_cols.push_back(c);
    }
  }
  RegCloseKey(k);
}

static void saveSettings() {
  HKEY k; if (RegCreateKeyExW(HKEY_CURRENT_USER, CFGKEY, 0, nullptr, 0, KEY_SET_VALUE, nullptr, &k, nullptr) != ERROR_SUCCESS) return;
  regSetStr(k, L"Face", g_set.face);
  regSetDw(k, L"Size", (DWORD)g_set.size);
  regSetDw(k, L"Antialias", g_set.aa);
  regSetDw(k, L"ExtSize", (DWORD)g_set.extSize);
  regSetDw(k, L"TaskbarIcon", g_set.taskbar);
  regSetDw(k, L"TrayIcon", g_set.tray);
  regSetDw(k, L"Version", 2);
  regSetDw(k, L"TextColor", g_set.text);
  regSetDw(k, L"HighlightColor", g_set.hi);
  regSetDw(k, L"ColumnCount", (DWORD)g_cols.size());
  for (size_t i = 0; i < g_cols.size(); i++) {
    wchar_t nm[48]; std::wstring f;
    for (auto& d : g_cols[i].folders) { if (!f.empty()) f += L"|"; f += d; }
    swprintf(nm, 48, L"Column%uTitle", (unsigned)i); regSetStr(k, nm, g_cols[i].title);
    swprintf(nm, 48, L"Column%uWidth", (unsigned)i); regSetDw(k, nm, (DWORD)g_cols[i].maxW);
    swprintf(nm, 48, L"Column%uFolders", (unsigned)i); regSetStr(k, nm, f);
    swprintf(nm, 48, L"Column%uRules", (unsigned)i); regSetStr(k, nm, rulesToStr(g_cols[i].rules));
  }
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

// ---- column layout and hit testing ----
// Each column is as wide as its widest name (or title), up to its max width, then a 1px line marks its edge.
static void layoutColumns() {
  HDC dc = GetDC(nullptr); HGDIOBJ o = SelectObject(dc, g_font);
  int x = margin();
  for (auto& c : g_cols) {
    SIZE sz = {};
    GetTextExtentPoint32W(dc, c.title.c_str(), (int)c.title.size(), &sz);
    int need = sz.cx;
    for (auto& it : c.items) {
      if (need >= c.maxW) break;
      GetTextExtentPoint32W(dc, it.name.c_str(), (int)it.name.size(), &sz);
      if (sz.cx > need) need = sz.cx;
    }
    if (c.items.empty()) { GetTextExtentPoint32W(dc, L"(empty)", 7, &sz); if (sz.cx > need) need = sz.cx; }
    (void)need;
    c.x = x; c.w = c.maxW;   // fixed width, set by dragging the column's right edge (or in its settings)
    x += c.w + 1 + margin();
  }
  SelectObject(dc, o); ReleaseDC(nullptr, dc);
}

static void clampScroll(Column& c) {
  int h = GetSystemMetrics(SM_CYSCREEN);
  int mx = (int)c.items.size() * lineH() - (h - itemsTop() - margin());
  if (c.scroll > mx) c.scroll = mx;
  if (c.scroll < 0) c.scroll = 0;
}
static void clampAll() { for (auto& c : g_cols) clampScroll(c); }

// column whose (invisible) right edge is under the pointer, give or take 4px, or -1
static int g_dragCol = -1, g_dragOff = 0;
static int edgeAt(int x, int y) {
  if (y < margin() - 2 || y >= GetSystemMetrics(SM_CYSCREEN) - margin()) return -1;
  for (int i = 0; i < (int)g_cols.size(); i++)
    if (abs(x - (g_cols[i].x + g_cols[i].w)) <= 4) return i;
  return -1;
}

// returns the column under x (or -1); item gets -2 for the title, -1 for nothing, else the row
static int hitTest(int x, int y, int* item) {
  *item = -1;
  for (int i = 0; i < (int)g_cols.size(); i++) {
    Column& c = g_cols[i];
    if (x < c.x - 4 || x >= c.x + c.w) continue;
    if (y >= margin() - 2 && y < margin() + titleH()) *item = -2;
    else if (y >= itemsTop()) {
      int r = (y - itemsTop() + c.scroll) / lineH();
      if (r >= 0 && r < (int)c.items.size()) *item = r;
    }
    return i;
  }
  return -1;
}

// The window is a per-pixel-alpha layered window: the wallpaper shows through everywhere except the text
// (with a solid black shadow 1px down-right so it reads on any wallpaper), the lines, the buttons and the
// hover bar. Empty space is alpha 1 (invisible) so it still catches the mouse.
static void redraw() {
  if (!g_wnd) return;
  layoutColumns();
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
  HBRUSH white = (HBRUSH)GetStockObject(WHITE_BRUSH);
  int lh = lineH(), m = margin(), top = itemsTop();
  const UINT DT = DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS | DT_LEFT | DT_TOP;
  // hover effects only while ggdesk is the active window; the selection always shows (dimmer when inactive)
  bool active = isActive();
  RECT hov = {0, 0, 0, 0}, sel = {0, 0, 0, 0};
  // extension boxes are drawn in a second pass (solid fill, no shadow): box rect, clip rect, letters
  struct ExtBox { RECT box, clip; const std::wstring* s; };
  std::vector<ExtBox> exts;
  // names coloured by a column rule: a per-pixel palette index (0 = the normal text colour)
  std::vector<uint8_t> colIdx; std::vector<COLORREF> pal(1, g_set.text);
  uint64_t now = nowFT();
  for (int ci = 0; ci < (int)g_cols.size(); ci++) {
    Column& c = g_cols[ci];
    int textR = c.x + c.w - 4;   // names stop short of the boundary line
    // title, a 1px underline, then the boundary line down the column's right edge
    RECT tr = {c.x, m + 2, textR, m + titleH()};
    if (active && g_hoverCol == ci && g_hoverItem == -2) {
      SIZE sz = {}; GetTextExtentPoint32W(dc, c.title.c_str(), (int)c.title.size(), &sz);
      hov = {c.x - 3, m - 1, std::min<int>(c.x + sz.cx + 4, c.x + c.w - 1), m + titleH() - 1};
    }
    DrawTextW(dc, c.title.c_str(), (int)c.title.size(), &tr, DT);
    RECT ul = {c.x, m + titleH(), c.x + c.w, m + titleH() + 1}; FillRect(dc, &ul, white);
    // items, clipped below the title so scrolled rows slide under it
    IntersectClipRect(dc, c.x - 4, top, c.x + c.w, h);
    for (int i = 0; i < (int)c.items.size(); i++) {
      int y = top + i * lh - c.scroll;
      if (y + lh < top) continue;
      if (y > h) break;
      const std::wstring& t = c.items[i].name;
      bool isHov = active && g_hoverCol == ci && g_hoverItem == i;
      bool isSel = g_selCol == ci && c.items[i].path == g_selPath;
      if (isHov || isSel) {
        SIZE sz = {}; GetTextExtentPoint32W(dc, t.c_str(), (int)t.size(), &sz);
        RECT r = {c.x - 3, std::max(y, top), std::min<int>(c.x + g_boxSide + 5 + sz.cx + 4, c.x + c.w - 1), y + lh};
        if (isHov) hov = r;
        if (isSel) sel = r;
      }
      // extension in a filled box (fixed width so names line up), centred on the name's line, then the name
      int bs = g_boxSide;
      if (!c.items[i].ext.empty()) {
        int by = y + 3 + (lh - 6 - g_extH) / 2;
        ExtBox e; e.box = {c.x, by, c.x + bs, by + g_extH};
        e.clip = {c.x - 4, top, c.x + c.w, h}; e.s = &c.items[i].ext;
        exts.push_back(e);
      }
      RECT r = {c.x + bs + 5, y + 3, textR, y + lh};
      DrawTextW(dc, t.c_str(), (int)t.size(), &r, DT);
      COLORREF rc_;
      if (!c.rules.empty() && ruleColor(c, c.items[i], now, &rc_) && rc_ != g_set.text) {
        size_t pi = 0;
        for (size_t q = 1; q < pal.size(); q++) if (pal[q] == rc_) pi = q;
        if (!pi && pal.size() < 255) { pal.push_back(rc_); pi = pal.size() - 1; }
        if (pi) {
          if (colIdx.empty()) colIdx.assign((size_t)w * h, 0);
          int x0 = std::max(0, c.x + bs + 4), x1 = std::min(w, textR + 2);
          int y0 = std::max(std::max(0, top), y), y1 = std::min(h, y + lh);
          for (int yy = y0; yy < y1; yy++)
            if (x1 > x0) memset(&colIdx[(size_t)yy * w + x0], (int)pi, (size_t)(x1 - x0));
        }
      }
    }
    if (c.items.empty()) {
      const wchar_t* msg = c.folders.empty() ? L"(no folders)" : L"(empty)";
      RECT r = {c.x, top + 3, textR, top + lh};
      DrawTextW(dc, msg, -1, &r, DT);
    }
    SelectClipRgn(dc, nullptr);
  }
  // close X: two 2px-thick diagonals. options: a pixel cog. Both shadowed like the text.
  RECT xr = closeRect(), orc = optsRect();
  if (active && g_hoverBtn == 1) hov = xr;
  if (active && g_hoverBtn == 2) hov = orc;
  int selA = active ? SEL_ALPHA_ACTIVE : SEL_ALPHA_INACTIVE;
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
  std::vector<uint8_t> cov((size_t)w * h);   // coverage: 0/255 without AA, grey levels with it
  for (size_t i = 0; i < cov.size(); i++) cov[i] = (uint8_t)(px[i] & 0xFF);
  // second pass: the extension letters alone, plus a mask of where the (clipped) boxes are
  std::vector<uint8_t> extMask;
  if (!exts.empty()) {
    extMask.assign((size_t)w * h, 0);
    memset(bits, 0, (size_t)w * h * 4);
    HGDIOBJ of2 = SelectObject(dc, g_extFont);
    for (auto& e : exts) {
      RECT r; if (!IntersectRect(&r, &e.box, &e.clip)) continue;
      r.left = std::max<LONG>(r.left, 0); r.top = std::max<LONG>(r.top, 0);
      r.right = std::min<LONG>(r.right, w); r.bottom = std::min<LONG>(r.bottom, h);
      for (int yy = r.top; yy < r.bottom; yy++) memset(&extMask[(size_t)yy * w + r.left], 1, std::max<LONG>(0, r.right - r.left));
      IntersectClipRect(dc, e.clip.left, e.clip.top, e.clip.right, e.clip.bottom);
      RECT in = {e.box.left + 2, e.box.top + 2, e.box.right - 2, e.box.bottom - 2};
      DrawTextW(dc, e.s->c_str(), (int)e.s->size(), &in, DT_SINGLELINE | DT_NOPREFIX | DT_CENTER | DT_VCENTER);
      SelectClipRgn(dc, nullptr);
    }
    SelectObject(dc, of2);
    GdiFlush();
  }
  // box fill = the text colour, letters = black or white, whichever reads on it
  int fr = GetRValue(g_set.text), fg = GetGValue(g_set.text), fb = GetBValue(g_set.text);
  int lv = (fr * 299 + fg * 587 + fb * 114) / 1000 > 140 ? 0 : 255;
  int tr_ = GetRValue(g_set.text), tg = GetGValue(g_set.text), tb = GetBValue(g_set.text);
  int hr = GetRValue(g_set.hi), hg = GetGValue(g_set.hi), hb = GetBValue(g_set.hi);
  for (int y = 0; y < h; y++)
    for (int x = 0; x < w; x++) {
      size_t i = (size_t)y * w + x;
      if (!extMask.empty() && extMask[i]) {
        int e = px[i] & 0xFF;
        int r = (fr * (255 - e) + lv * e) / 255, g = (fg * (255 - e) + lv * e) / 255, bl = (fb * (255 - e) + lv * e) / 255;
        px[i] = 0xFF000000u | (uint32_t)r << 16 | (uint32_t)g << 8 | (uint32_t)bl;
        continue;
      }
      int c = cov[i];
      int sh = (x >= 1 && y >= 1) ? cov[i - w - 1] : 0;
      bool inSel = x >= sel.left && x < sel.right && y >= sel.top && y < sel.bottom;
      bool inHov = x >= hov.left && x < hov.right && y >= hov.top && y < hov.bottom;
      bool inHi = inSel || inHov;
      int b = inSel ? std::max(selA, inHov ? HI_ALPHA : 0) : inHov ? HI_ALPHA : 1;
      // layers, bottom up, all premultiplied: highlight (or nearly clear), black shadow, coloured text
      int ua = sh + (255 - sh) * b / 255;
      int k = inHi ? (255 - sh) * b / 255 : 0;
      int ur = hr * k / 255, ug = hg * k / 255, ub = hb * k / 255;
      int a = c + (255 - c) * ua / 255;
      int cr = tr_, cg = tg, cb = tb;
      if (!colIdx.empty() && colIdx[i]) { COLORREF q = pal[colIdx[i]]; cr = GetRValue(q); cg = GetGValue(q); cb = GetBValue(q); }
      int r = (cr * c + (255 - c) * ur) / 255, g = (cg * c + (255 - c) * ug) / 255, bl = (cb * c + (255 - c) * ub) / 255;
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

// Notification-area icon on/off. Left click = Win+D (everything down to ggdesk), right click = the ggdesk menu.
static const UINT WM_TRAY = WM_APP + 3;
static bool g_trayOn;
static void applyTray() {
  NOTIFYICONDATAW nd = {sizeof nd};
  nd.hWnd = g_wnd; nd.uID = 1;
  if (g_set.tray && !g_trayOn) {
    nd.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    nd.uCallbackMessage = WM_TRAY; nd.hIcon = g_iconSmall;
    wcscpy_s(nd.szTip, L"ggdesk");
    g_trayOn = Shell_NotifyIconW(NIM_ADD, &nd) != FALSE;
  } else if (!g_set.tray && g_trayOn) {
    Shell_NotifyIconW(NIM_DELETE, &nd);
    g_trayOn = false;
  }
}

static void applySettings() {
  if (g_font) DeleteObject(g_font);
  g_font = makeFont(g_set.size);
  HDC dc = GetDC(nullptr); HGDIOBJ o = SelectObject(dc, g_font);
  TEXTMETRICW tm = {}; GetTextMetricsW(dc, &tm);
  SelectObject(dc, o); ReleaseDC(nullptr, dc);
  g_lineH = (tm.tmHeight > 0 ? tm.tmHeight : g_set.size) + 6;
  // extension box: "WWW" in small monospace with 2px padding all round. Auto size = the biggest whose box is
  // no taller than the name text; a set size is used as is.
  int textH = std::max(8, g_lineH - 6);
  if (g_extFont) DeleteObject(g_extFont);
  g_extFont = nullptr;
  auto mkExt = [](int px) {
    return CreateFontW(-px, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                       g_set.aa ? ANTIALIASED_QUALITY : NONANTIALIASED_QUALITY, FIXED_PITCH | FF_MODERN, L"Consolas");
  };
  auto measure = [](HFONT f, int* tw, int* th) {
    HDC d2 = GetDC(nullptr); HGDIOBJ o2 = SelectObject(d2, f);
    SIZE sz = {}; GetTextExtentPoint32W(d2, L"WWW", 3, &sz);
    TEXTMETRICW t2 = {}; GetTextMetricsW(d2, &t2);
    SelectObject(d2, o2); ReleaseDC(nullptr, d2);
    *tw = sz.cx; *th = t2.tmHeight;
  };
  int tw = 0, th = 0;
  if (g_set.extSize > 0) {
    g_extFont = mkExt(g_set.extSize);
    measure(g_extFont, &tw, &th);
  } else {
    for (int px = textH; px >= 5; px--) {
      HFONT f = mkExt(px);
      measure(f, &tw, &th);
      if (th + 4 <= textH || px == 5) { g_extFont = f; break; }
      DeleteObject(f);
    }
  }
  g_boxSide = tw + 4;
  g_extH = th + 4;
  g_lineH = std::max(g_lineH, g_extH + 6);   // a big extension size makes the rows taller instead of overlapping
  clampAll();
  applyTaskbar();
  applyTray();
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
static const UINT WM_SHOWDESK = WM_APP + 1, WM_RENAMEDONE = WM_APP + 2;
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
  SetForegroundWindow(g_wnd);   // you're now "on" ggdesk, so it's the active window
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

static void refresh() { scanAll(); clampAll(); g_hoverItem = -1; redraw(); }

static void columnsChanged() {
  g_hoverCol = g_hoverItem = -1;
  scanAll(); watchStart(); clampAll(); redraw(); saveSettings();
}

static std::wstring newColumnName() {
  for (int n = 1;; n++) {
    std::wstring s = n == 1 ? L"New Column" : L"New Column " + std::to_wstring(n);
    bool used = false;
    for (auto& c : g_cols) if (!_wcsicmp(c.title.c_str(), s.c_str())) used = true;
    if (!used) return s;
  }
}

// ---- renaming a title in place: a plain edit box popped up exactly over the title ----
static WNDPROC g_editOld;
static void endRename(bool keep) {
  if (!g_renameEdit) return;
  HWND e = g_renameEdit; g_renameEdit = nullptr;
  if (keep && g_renameCol >= 0 && g_renameCol < (int)g_cols.size()) {
    int n = GetWindowTextLengthW(e);
    std::wstring t(n + 1, L'\0'); GetWindowTextW(e, &t[0], n + 1); t.resize(n);
    if (!t.empty()) g_cols[g_renameCol].title = t;
  }
  g_renameCol = -1;
  DestroyWindow(e);
  redraw(); saveSettings();
}
static LRESULT CALLBACK editProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
  if (msg == WM_KEYDOWN && wp == VK_RETURN) { endRename(true); return 0; }
  if (msg == WM_KEYDOWN && wp == VK_ESCAPE) { endRename(false); return 0; }
  if (msg == WM_CHAR && (wp == L'\r' || wp == 27)) return 0;
  if (msg == WM_KILLFOCUS) PostMessageW(g_wnd, WM_RENAMEDONE, 0, 0);
  return CallWindowProcW(g_editOld, h, msg, wp, lp);
}
static void startRename(int ci) {
  endRename(true);
  if (ci < 0 || ci >= (int)g_cols.size()) return;
  Column& c = g_cols[ci];
  g_renameCol = ci;
  int w = std::max(c.w, 160);
  g_renameEdit = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_TOPMOST, L"EDIT", c.title.c_str(),
                                 WS_POPUP | WS_BORDER | ES_AUTOHSCROLL, c.x - 3, margin() - 2, w + 6, titleH() + 4,
                                 nullptr, nullptr, g_inst, nullptr);
  if (!g_renameEdit) return;
  SendMessageW(g_renameEdit, WM_SETFONT, (WPARAM)g_font, TRUE);
  g_editOld = (WNDPROC)SetWindowLongPtrW(g_renameEdit, GWLP_WNDPROC, (LONG_PTR)editProc);
  ShowWindow(g_renameEdit, SW_SHOW);
  SetForegroundWindow(g_renameEdit);
  SetFocus(g_renameEdit);
  SendMessageW(g_renameEdit, EM_SETSEL, 0, -1);
}

// ---- shared bits for the two dialogs ----
static HWND mkCtl(HWND parent, const wchar_t* cls, const wchar_t* txt, DWORD st, int x, int y, int w, int h, int id, DWORD ex = 0) {
  HWND c = CreateWindowExW(ex, cls, txt, WS_CHILD | WS_VISIBLE | st, x, y, w, h, parent, (HMENU)(INT_PTR)id, g_inst, nullptr);
  SendMessageW(c, WM_SETFONT, (WPARAM)g_uiFont, TRUE);
  return c;
}
static HWND openDialog(const wchar_t* cls, const wchar_t* title, int cw, int ch) {
  DWORD st = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
  RECT r = {0, 0, cw, ch}; AdjustWindowRect(&r, st, FALSE);
  int w = r.right - r.left, hh = r.bottom - r.top;
  int x = (GetSystemMetrics(SM_CXSCREEN) - w) / 2, y = (GetSystemMetrics(SM_CYSCREEN) - hh) / 2;
  HWND h = CreateWindowExW(0, cls, title, st, x, y, w, hh, nullptr, nullptr, g_inst, nullptr);
  if (h) { ShowWindow(h, SW_SHOW); SetForegroundWindow(h); }
  return h;
}

// ---- column settings window: title, which folders it merges, max width ----
enum { IDC_TITLE = 201, IDC_FOLDERS, IDC_ADD, IDC_REMOVE, IDC_WIDTH, IDC_OK, IDC_CANCEL,
       IDC_RULES, IDC_RADD, IDC_RDEL, IDC_RTYPE, IDC_RVAL, IDC_RUNIT, IDC_RCOL };
static HWND g_ccTitle, g_ccList, g_ccWidth, g_ccRules, g_ccRType, g_ccRVal, g_ccRUnit;
static std::vector<Rule> g_ccRuleList;      // the rules being edited
static COLORREF g_ccRColor = RGB(255, 80, 80);
static const int COL_W = 460, COL_H = 430;
static const RECT RULE_SWATCH = {406, 357, 436, 377};
static void ccFillUnits(int type, int sel) {
  SendMessageW(g_ccRUnit, CB_RESETCONTENT, 0, 0);
  for (int i = 0; i < 3; i++) SendMessageW(g_ccRUnit, CB_ADDSTRING, 0, (LPARAM)(type == 0 ? SIZE_UNITS : AGE_UNITS)[i]);
  SendMessageW(g_ccRUnit, CB_SETCURSEL, sel, 0);
}
static bool pickColor(HWND owner, COLORREF& c);
static void drawSwatch(HDC dc, RECT r, COLORREF c);

static LRESULT CALLBACK colProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
  switch (msg) {
  case WM_CREATE: {
    Column& c = g_cols[g_editCol];
    mkCtl(h, L"STATIC", L"Title:", 0, 12, 15, 60, 16, 0);
    g_ccTitle = mkCtl(h, L"EDIT", c.title.c_str(), ES_AUTOHSCROLL | WS_TABSTOP, 110, 12, COL_W - 122, 20, IDC_TITLE, WS_EX_CLIENTEDGE);
    mkCtl(h, L"STATIC", L"Folders (merged into this column):", 0, 12, 44, 300, 16, 0);
    g_ccList = mkCtl(h, L"LISTBOX", L"", WS_VSCROLL | WS_HSCROLL | LBS_NOINTEGRALHEIGHT | LBS_NOTIFY | WS_TABSTOP,
                     12, 62, COL_W - 120, 130, IDC_FOLDERS, WS_EX_CLIENTEDGE);
    for (auto& f : c.folders) SendMessageW(g_ccList, LB_ADDSTRING, 0, (LPARAM)f.c_str());
    SendMessageW(g_ccList, LB_SETHORIZONTALEXTENT, 1200, 0);
    mkCtl(h, L"BUTTON", L"Add...", BS_PUSHBUTTON | WS_TABSTOP, COL_W - 100, 62, 88, 24, IDC_ADD);
    mkCtl(h, L"BUTTON", L"Remove", BS_PUSHBUTTON | WS_TABSTOP, COL_W - 100, 92, 88, 24, IDC_REMOVE);
    mkCtl(h, L"STATIC", L"Width (px):", 0, 12, 207, 96, 16, 0);
    g_ccWidth = mkCtl(h, L"EDIT", std::to_wstring(c.maxW).c_str(), ES_NUMBER | WS_TABSTOP, 110, 204, 60, 20, IDC_WIDTH, WS_EX_CLIENTEDGE);
    // colour rules: a list, plus one row to build a new rule: File if [type] [value] [unit] [colour]
    mkCtl(h, L"STATIC", L"Colour rules (files only, the last match wins):", 0, 12, 238, 320, 16, 0);
    g_ccRuleList = c.rules;
    g_ccRules = mkCtl(h, L"LISTBOX", L"", WS_VSCROLL | LBS_NOINTEGRALHEIGHT | LBS_NOTIFY | LBS_OWNERDRAWFIXED | LBS_HASSTRINGS | WS_TABSTOP,
                      12, 256, COL_W - 120, 90, IDC_RULES, WS_EX_CLIENTEDGE);
    for (auto& r : g_ccRuleList) SendMessageW(g_ccRules, LB_ADDSTRING, 0, (LPARAM)ruleText(r).c_str());
    mkCtl(h, L"BUTTON", L"Add rule", BS_PUSHBUTTON | WS_TABSTOP, COL_W - 100, 256, 88, 24, IDC_RADD);
    mkCtl(h, L"BUTTON", L"Remove rule", BS_PUSHBUTTON | WS_TABSTOP, COL_W - 100, 286, 88, 24, IDC_RDEL);
    mkCtl(h, L"STATIC", L"File if", 0, 12, 359, 40, 16, 0);
    g_ccRType = mkCtl(h, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 54, 356, 128, 200, IDC_RTYPE);
    SendMessageW(g_ccRType, CB_ADDSTRING, 0, (LPARAM)L"size larger than");
    SendMessageW(g_ccRType, CB_ADDSTRING, 0, (LPARAM)L"older than");
    SendMessageW(g_ccRType, CB_SETCURSEL, 0, 0);
    g_ccRVal = mkCtl(h, L"EDIT", L"10", ES_AUTOHSCROLL | WS_TABSTOP, 188, 356, 54, 20, IDC_RVAL, WS_EX_CLIENTEDGE);
    g_ccRUnit = mkCtl(h, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 248, 356, 76, 200, IDC_RUNIT);
    ccFillUnits(0, 1);
    mkCtl(h, L"BUTTON", L"Colour...", BS_PUSHBUTTON | WS_TABSTOP, 330, 355, 70, 24, IDC_RCOL);
    mkCtl(h, L"BUTTON", L"OK", BS_DEFPUSHBUTTON | WS_TABSTOP, COL_W - 184, COL_H - 36, 80, 24, IDC_OK);
    mkCtl(h, L"BUTTON", L"Cancel", BS_PUSHBUTTON | WS_TABSTOP, COL_W - 92, COL_H - 36, 80, 24, IDC_CANCEL);
    return 0;
  }
  case WM_COMMAND: {
    int id = LOWORD(wp);
    if (id == IDC_ADD) {
      BROWSEINFOW bi = {}; bi.hwndOwner = h; bi.lpszTitle = L"Pick a folder to show in this column";
      bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
      PIDLIST_ABSOLUTE pidl = SHBrowseForFolderW(&bi);
      if (pidl) {
        wchar_t path[MAX_PATH * 2] = {0};
        if (SHGetPathFromIDListW(pidl, path) && path[0]) {
          if (SendMessageW(g_ccList, LB_FINDSTRINGEXACT, (WPARAM)-1, (LPARAM)path) == LB_ERR)
            SendMessageW(g_ccList, LB_ADDSTRING, 0, (LPARAM)path);
        }
        CoTaskMemFree(pidl);
      }
    } else if (id == IDC_REMOVE) {
      int i = (int)SendMessageW(g_ccList, LB_GETCURSEL, 0, 0);
      if (i >= 0) SendMessageW(g_ccList, LB_DELETESTRING, i, 0);
    } else if (id == IDC_RTYPE && HIWORD(wp) == CBN_SELCHANGE) {
      int t = (int)SendMessageW(g_ccRType, CB_GETCURSEL, 0, 0);
      ccFillUnits(t, t == 0 ? 1 : 2);   // MB for sizes, days for ages
    } else if (id == IDC_RCOL) {
      if (pickColor(h, g_ccRColor)) { RECT s = RULE_SWATCH; InvalidateRect(h, &s, FALSE); }
    } else if (id == IDC_RADD) {
      wchar_t vb[32] = {0}; GetWindowTextW(g_ccRVal, vb, 32);
      Rule r;
      r.type = (int)SendMessageW(g_ccRType, CB_GETCURSEL, 0, 0) == 1 ? 1 : 0;
      r.value = _wtof(vb); if (r.value < 0) r.value = 0;
      r.unit = std::max(0, (int)SendMessageW(g_ccRUnit, CB_GETCURSEL, 0, 0));
      r.color = g_ccRColor;
      g_ccRuleList.push_back(r);
      SendMessageW(g_ccRules, LB_ADDSTRING, 0, (LPARAM)ruleText(r).c_str());
    } else if (id == IDC_RDEL) {
      int i = (int)SendMessageW(g_ccRules, LB_GETCURSEL, 0, 0);
      if (i >= 0 && i < (int)g_ccRuleList.size()) {
        g_ccRuleList.erase(g_ccRuleList.begin() + i);
        SendMessageW(g_ccRules, LB_DELETESTRING, i, 0);
      }
    } else if (id == IDC_RULES && HIWORD(wp) == LBN_SELCHANGE) {
      // picking a rule loads it into the row below, handy for making a similar one
      int i = (int)SendMessageW(g_ccRules, LB_GETCURSEL, 0, 0);
      if (i >= 0 && i < (int)g_ccRuleList.size()) {
        const Rule& r = g_ccRuleList[i];
        SendMessageW(g_ccRType, CB_SETCURSEL, r.type, 0);
        ccFillUnits(r.type, r.unit);
        wchar_t vb[32]; swprintf(vb, 32, L"%g", r.value); SetWindowTextW(g_ccRVal, vb);
        g_ccRColor = r.color; RECT s = RULE_SWATCH; InvalidateRect(h, &s, FALSE);
      }
    } else if (id == IDC_OK || id == IDOK) {
      if (g_editCol >= 0 && g_editCol < (int)g_cols.size()) {
        Column& c = g_cols[g_editCol];
        int n = GetWindowTextLengthW(g_ccTitle);
        std::wstring t(n + 1, L'\0'); GetWindowTextW(g_ccTitle, &t[0], n + 1); t.resize(n);
        if (!t.empty()) c.title = t;
        c.folders.clear();
        int cnt = (int)SendMessageW(g_ccList, LB_GETCOUNT, 0, 0);
        for (int i = 0; i < cnt; i++) {
          int len = (int)SendMessageW(g_ccList, LB_GETTEXTLEN, i, 0);
          std::wstring f(len + 1, L'\0'); SendMessageW(g_ccList, LB_GETTEXT, i, (LPARAM)&f[0]); f.resize(len);
          c.folders.push_back(f);
        }
        wchar_t wb[16] = {0}; GetWindowTextW(g_ccWidth, wb, 16);
        int v = _wtoi(wb); if (v >= 40 && v <= 4000) c.maxW = v;
        c.rules = g_ccRuleList;
        c.scroll = 0;
        columnsChanged();
      }
      DestroyWindow(h);
    } else if (id == IDC_CANCEL || id == IDCANCEL) DestroyWindow(h);
    return 0;
  }
  case WM_CTLCOLORSTATIC: SetBkColor((HDC)wp, GetSysColor(COLOR_BTNFACE)); return (LRESULT)GetSysColorBrush(COLOR_BTNFACE);
  case WM_MEASUREITEM: {
    MEASUREITEMSTRUCT* mi = (MEASUREITEMSTRUCT*)lp;
    if (mi->CtlID == IDC_RULES) { mi->itemHeight = 18; return TRUE; }
    break;
  }
  case WM_DRAWITEM: {
    // each rule: a colour swatch, then its text
    DRAWITEMSTRUCT* di = (DRAWITEMSTRUCT*)lp;
    if (di->CtlID != IDC_RULES) break;
    bool sel = (di->itemState & ODS_SELECTED) != 0;
    FillRect(di->hDC, &di->rcItem, GetSysColorBrush(sel ? COLOR_HIGHLIGHT : COLOR_WINDOW));
    if (di->itemID < g_ccRuleList.size()) {
      const Rule& r = g_ccRuleList[di->itemID];
      RECT sw = {di->rcItem.left + 3, di->rcItem.top + 3, di->rcItem.left + 27, di->rcItem.bottom - 3};
      drawSwatch(di->hDC, sw, r.color);
      HGDIOBJ o = SelectObject(di->hDC, g_uiFont);
      SetBkMode(di->hDC, TRANSPARENT);
      SetTextColor(di->hDC, GetSysColor(sel ? COLOR_HIGHLIGHTTEXT : COLOR_WINDOWTEXT));
      RECT tr = di->rcItem; tr.left += 33;
      std::wstring t = ruleText(r);
      DrawTextW(di->hDC, t.c_str(), (int)t.size(), &tr, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
      SelectObject(di->hDC, o);
    }
    if (di->itemState & ODS_FOCUS) DrawFocusRect(di->hDC, &di->rcItem);
    return TRUE;
  }
  case WM_PAINT: {
    PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps);
    drawSwatch(dc, RULE_SWATCH, g_ccRColor);
    EndPaint(h, &ps);
    return 0;
  }
  case WM_DESTROY: g_colWnd = nullptr; g_editCol = -1; return 0;
  }
  return DefWindowProcW(h, msg, wp, lp);
}

static void openColumnSettings(int ci) {
  if (ci < 0 || ci >= (int)g_cols.size()) return;
  if (g_colWnd) DestroyWindow(g_colWnd);
  g_editCol = ci;
  g_colWnd = openDialog(L"ggdesk_col", (L"Column settings - " + g_cols[ci].title).c_str(), COL_W, COL_H);
}

// ---- options window ----
enum { ID_FONT = 101, ID_SIZE, ID_AA, ID_TASKBAR, ID_BOOT, ID_OK, ID_TEXTCOL, ID_HICOL, ID_EXTSIZE, ID_TRAY };
static HWND g_cFont, g_cSize, g_cAA, g_cTaskbar, g_cBoot, g_cExt, g_cTray;
static const int OPT_W = 380, OPT_H = 394;
static const RECT PREVIEW = {12, 238, OPT_W - 12, OPT_H - 48};
static const RECT SWATCH_TEXT = {130, 179, 160, 199}, SWATCH_HI = {326, 179, 356, 199};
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
  SendMessageW(g_cExt, CB_RESETCONTENT, 0, 0);
  SendMessageW(g_cExt, CB_ADDSTRING, 0, (LPARAM)L"Auto");
  for (int s : SIZES) SendMessageW(g_cExt, CB_ADDSTRING, 0, (LPARAM)std::to_wstring(s).c_str());
  SetWindowTextW(g_cExt, g_set.extSize > 0 ? std::to_wstring(g_set.extSize).c_str() : L"Auto");
  Button_SetCheck(g_cAA, g_set.aa ? BST_CHECKED : BST_UNCHECKED);
  Button_SetCheck(g_cTaskbar, g_set.taskbar ? BST_CHECKED : BST_UNCHECKED);
  Button_SetCheck(g_cTray, g_set.tray ? BST_CHECKED : BST_UNCHECKED);
  Button_SetCheck(g_cBoot, autostartOn() ? BST_CHECKED : BST_UNCHECKED);
}

static void optsChanged() {
  if (g_opts) { RECT r = PREVIEW; InvalidateRect(g_opts, &r, FALSE); }
  applySettings();
}

static LRESULT CALLBACK optsProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
  switch (msg) {
  case WM_CREATE: {
    mkCtl(h, L"STATIC", L"Font:", 0, 12, 15, 60, 16, 0);
    g_cFont = mkCtl(h, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 80, 12, OPT_W - 92, 320, ID_FONT);
    mkCtl(h, L"STATIC", L"Size (px):", 0, 12, 47, 66, 16, 0);
    g_cSize = mkCtl(h, L"COMBOBOX", L"", CBS_DROPDOWN | WS_VSCROLL | WS_TABSTOP, 80, 44, 80, 260, ID_SIZE);
    mkCtl(h, L"STATIC", L"Extension (px):", 0, 186, 47, 90, 16, 0);
    g_cExt = mkCtl(h, L"COMBOBOX", L"", CBS_DROPDOWN | WS_VSCROLL | WS_TABSTOP, 278, 44, 80, 260, ID_EXTSIZE);
    g_cAA = mkCtl(h, L"BUTTON", L"Anti-aliasing", BS_AUTOCHECKBOX | WS_TABSTOP, 12, 78, 300, 20, ID_AA);
    g_cTray = mkCtl(h, L"BUTTON", L"Show taskbar icon (notification area)", BS_AUTOCHECKBOX | WS_TABSTOP, 12, 102, 300, 20, ID_TRAY);
    g_cTaskbar = mkCtl(h, L"BUTTON", L"Show on taskbar", BS_AUTOCHECKBOX | WS_TABSTOP, 12, 126, 300, 20, ID_TASKBAR);
    g_cBoot = mkCtl(h, L"BUTTON", L"Start at boot", BS_AUTOCHECKBOX | WS_TABSTOP, 12, 150, 300, 20, ID_BOOT);
    mkCtl(h, L"BUTTON", L"Text colour...", BS_PUSHBUTTON | WS_TABSTOP, 12, 177, 110, 24, ID_TEXTCOL);
    mkCtl(h, L"BUTTON", L"Highlight colour...", BS_PUSHBUTTON | WS_TABSTOP, 190, 177, 128, 24, ID_HICOL);
    mkCtl(h, L"STATIC", L"Preview:", 0, 12, 218, 100, 16, 0);
    mkCtl(h, L"BUTTON", L"OK", BS_DEFPUSHBUTTON | WS_TABSTOP, OPT_W - 92, OPT_H - 36, 80, 24, ID_OK);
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
    } else if (id == ID_EXTSIZE && (code == CBN_SELCHANGE || code == CBN_EDITCHANGE)) {
      // "Auto" (or anything that isn't a number) = fit the row
      wchar_t buf[16] = {0};
      int i = (int)SendMessageW(g_cExt, CB_GETCURSEL, 0, 0);
      if (code == CBN_SELCHANGE && i >= 0) SendMessageW(g_cExt, CB_GETLBTEXT, i, (LPARAM)buf);
      else GetWindowTextW(g_cExt, buf, 16);
      int v = _wtoi(buf);
      if (v < 4 || v > 200) v = 0;
      if (v != g_set.extSize) { g_set.extSize = v; optsChanged(); }
    } else if (id == ID_SIZE && (code == CBN_SELCHANGE || code == CBN_EDITCHANGE)) {
      wchar_t buf[16] = {0};
      int i = (int)SendMessageW(g_cSize, CB_GETCURSEL, 0, 0);
      if (code == CBN_SELCHANGE && i >= 0) SendMessageW(g_cSize, CB_GETLBTEXT, i, (LPARAM)buf);
      else GetWindowTextW(g_cSize, buf, 16);
      int v = _wtoi(buf);
      if (v >= 6 && v <= 200 && v != g_set.size) { g_set.size = v; optsChanged(); }
    } else if (id == ID_AA && code == BN_CLICKED) {
      g_set.aa = Button_GetCheck(g_cAA) == BST_CHECKED; optsChanged();
    } else if (id == ID_TRAY && code == BN_CLICKED) {
      g_set.tray = Button_GetCheck(g_cTray) == BST_CHECKED; optsChanged();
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
    if (!g_cols.empty())
      for (size_t i = 0; i < g_cols[0].items.size() && lines.size() < 3; i++) lines.push_back(g_cols[0].items[i].name);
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
  g_opts = openDialog(L"ggdesk_opts", L"ggdesk options", OPT_W, OPT_H);
}

// ---- main window ----
enum { MENU_QUIT = 1, MENU_REFRESH, MENU_OPTIONS, MENU_NEWCOL, MENU_RENAME, MENU_COLSET, MENU_DELCOL };

// The real Explorer right-click menu for a file or folder (Open with, Send to, Cut, Copy, Delete, Properties,
// whatever shell extensions add...). IContextMenu2/3 are kept while it's up so submenus can draw themselves.
static IContextMenu2* g_ctx2;
static IContextMenu3* g_ctx3;
static void shellMenu(HWND h, const std::wstring& path, POINT pt) {
  PIDLIST_ABSOLUTE pidl = nullptr;
  if (FAILED(SHParseDisplayName(path.c_str(), nullptr, &pidl, 0, nullptr)) || !pidl) return;
  IShellFolder* parent = nullptr; PCUITEMID_CHILD child = nullptr;
  if (SUCCEEDED(SHBindToParent(pidl, __uuidof(IShellFolder), (void**)&parent, &child))) {
    IContextMenu* cm = nullptr;
    if (SUCCEEDED(parent->GetUIObjectOf(h, 1, &child, __uuidof(IContextMenu), nullptr, (void**)&cm)) && cm) {
      HMENU m = CreatePopupMenu();
      const UINT FIRST = 1, LAST = 0x7FFF;
      if (SUCCEEDED(cm->QueryContextMenu(m, 0, FIRST, LAST, CMF_NORMAL | (GetKeyState(VK_SHIFT) < 0 ? CMF_EXTENDEDVERBS : 0)))) {
        cm->QueryInterface(__uuidof(IContextMenu2), (void**)&g_ctx2);
        cm->QueryInterface(__uuidof(IContextMenu3), (void**)&g_ctx3);
        SetForegroundWindow(h);
        int cmd = TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, h, nullptr);
        if (g_ctx3) { g_ctx3->Release(); g_ctx3 = nullptr; }
        if (g_ctx2) { g_ctx2->Release(); g_ctx2 = nullptr; }
        if (cmd >= (int)FIRST) {
          AllowSetForegroundWindow(ASFW_ANY);
          CMINVOKECOMMANDINFOEX ci = {sizeof ci};
          ci.fMask = CMIC_MASK_UNICODE | CMIC_MASK_PTINVOKE;
          if (GetKeyState(VK_CONTROL) < 0) ci.fMask |= CMIC_MASK_CONTROL_DOWN;
          if (GetKeyState(VK_SHIFT) < 0) ci.fMask |= CMIC_MASK_SHIFT_DOWN;
          ci.hwnd = h;
          ci.lpVerb = MAKEINTRESOURCEA(cmd - FIRST); ci.lpVerbW = MAKEINTRESOURCEW(cmd - FIRST);
          ci.nShow = SW_SHOWNORMAL; ci.ptInvoke = pt;
          cm->InvokeCommand((CMINVOKECOMMANDINFO*)&ci);
        }
      }
      DestroyMenu(m);
      cm->Release();
    }
    parent->Release();
  }
  CoTaskMemFree(pidl);
}

static void openItem(const Item& it) {
  // ggdesk never takes focus, so hand the right to come to the front over to whatever it opens
  AllowSetForegroundWindow(ASFW_ANY);
  SHELLEXECUTEINFOW se = {sizeof se};
  se.fMask = SEE_MASK_ASYNCOK; se.hwnd = g_wnd; se.lpFile = it.path.c_str(); se.nShow = SW_SHOWNORMAL;
  if (!ShellExecuteExW(&se)) { se.lpVerb = L"openas"; ShellExecuteExW(&se); }   // nothing associated: "open with"
}

static void ggMenu(HWND h, int ci, bool onTitle);
static UINT g_msgTaskbarCreated;

static LRESULT CALLBACK wndProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
  // while a shell context menu is open, let it draw and fill its own submenus (Send to, Open with, ...)
  if (g_ctx3 || g_ctx2) {
    if (msg == WM_INITMENUPOPUP || msg == WM_DRAWITEM || msg == WM_MEASUREITEM || msg == WM_MENUCHAR) {
      LRESULT r = 0;
      if (g_ctx3 && SUCCEEDED(g_ctx3->HandleMenuMsg2(msg, wp, lp, &r))) return msg == WM_MENUCHAR ? r : (msg == WM_INITMENUPOPUP ? 0 : TRUE);
      if (g_ctx2 && SUCCEEDED(g_ctx2->HandleMenuMsg(msg, wp, lp))) return msg == WM_INITMENUPOPUP ? 0 : TRUE;
    }
  }
  switch (msg) {
  case WM_WINDOWPOSCHANGING: {
    // never let anything (clicks, alt-tab, the shell) lift it above another window
    WINDOWPOS* p = (WINDOWPOS*)lp;
    p->hwndInsertAfter = HWND_BOTTOM; p->flags &= ~SWP_NOZORDER;
    return 0;
  }
  // a click activates ggdesk (it still stays at the bottom) and the same click goes through to select/open
  case WM_MOUSEACTIVATE: return MA_ACTIVATE;
  case WM_ACTIVATE:
    g_active = LOWORD(wp) != WA_INACTIVE;
    redraw();
    break;   // DefWindowProc gives it keyboard focus
  case WM_KEYDOWN: {
    // keyboard while active: up/down move the selection in its column, Enter opens it, F5 refreshes
    if (wp == VK_F5) { refresh(); return 0; }
    if (g_selCol < 0 || g_selCol >= (int)g_cols.size()) return 0;
    Column& c = g_cols[g_selCol];
    int cur = -1;
    for (int i = 0; i < (int)c.items.size(); i++) if (c.items[i].path == g_selPath) cur = i;
    if (wp == VK_RETURN && cur >= 0) { openItem(c.items[cur]); return 0; }
    int n = (int)c.items.size(), nx = cur;
    if (wp == VK_UP) nx = cur < 0 ? 0 : cur - 1;
    else if (wp == VK_DOWN) nx = cur + 1;
    else if (wp == VK_HOME) nx = 0;
    else if (wp == VK_END) nx = n - 1;
    else return 0;
    if (n == 0) return 0;
    nx = std::max(0, std::min(n - 1, nx));
    g_selPath = c.items[nx].path;
    // keep it in view
    int vis = GetSystemMetrics(SM_CYSCREEN) - itemsTop() - margin();
    if (nx * lineH() < c.scroll) c.scroll = nx * lineH();
    if ((nx + 1) * lineH() > c.scroll + vis) c.scroll = (nx + 1) * lineH() - vis;
    clampScroll(c); redraw();
    return 0;
  }
  case WM_ERASEBKGND: return 1;
  case WM_SYSCOMMAND:
    if ((wp & 0xFFF0) == SC_MINIMIZE || (wp & 0xFFF0) == SC_MAXIMIZE || (wp & 0xFFF0) == SC_CLOSE) return 0;
    break;
  case WM_TIMER:
    if (watchFired()) refresh();
    else {
      // "older than" rules change colour as time passes: redraw once a minute when there are any
      static int ticks;
      if (++ticks >= 120) {
        ticks = 0;
        bool age = false;
        for (auto& c : g_cols) for (auto& r : c.rules) if (r.type == 1) age = true;
        if (age) redraw();
      }
    }
    hideIcons();
    if (!IsWindowVisible(h) || IsIconic(h)) ShowWindow(h, SW_SHOWNOACTIVATE);
    SetWindowPos(h, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    return 0;
  case WM_DISPLAYCHANGE: case WM_DPICHANGED: case WM_SETTINGCHANGE:
    layout(); clampAll(); redraw(); return 0;
  case WM_MOUSEWHEEL: {
    // the wheel scrolls whichever column the pointer is over (wheel coordinates are screen-based)
    POINT p = {GET_X_LPARAM(lp), GET_Y_LPARAM(lp)}; ScreenToClient(h, &p);
    int it; int ci = hitTest(p.x, p.y, &it);
    if (ci >= 0) {
      g_cols[ci].scroll -= GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA * lineH() * 3;
      clampScroll(g_cols[ci]); redraw();
    }
    return 0;
  }
  case WM_SHOWDESK: showDesktop(); return 0;
  case WM_RENAMEDONE: endRename(true); return 0;
  case WM_LBUTTONUP: {
    if (g_dragCol >= 0) { ReleaseCapture(); return 0; }   // ends the resize (WM_CAPTURECHANGED saves)
    int b = hitButton(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
    if (b == 1) DestroyWindow(h);
    else if (b == 2) openOptions();
    return 0;
  }
  // goochie: no hover effects at all (g_hover* stay -1/0, so redraw never draws one)
  // Column resize: the invisible right edge of each column shows a resize cursor and can be dragged.
  case WM_SETCURSOR:
    if (LOWORD(lp) == HTCLIENT) {
      POINT p; GetCursorPos(&p); ScreenToClient(h, &p);
      if (g_dragCol >= 0 || edgeAt(p.x, p.y) >= 0) { SetCursor(LoadCursor(nullptr, IDC_SIZEWE)); return TRUE; }
    }
    break;
  case WM_MOUSEMOVE:
    if (g_dragCol >= 0 && g_dragCol < (int)g_cols.size()) {
      int nw = std::max(40, std::min(4000, GET_X_LPARAM(lp) - g_dragOff - g_cols[g_dragCol].x));
      if (nw != g_cols[g_dragCol].maxW) { g_cols[g_dragCol].maxW = nw; redraw(); }
    }
    return 0;
  case WM_CAPTURECHANGED:
    if (g_dragCol >= 0) { g_dragCol = -1; saveSettings(); }
    return 0;
  case WM_LBUTTONDOWN: {
    int ex = edgeAt(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
    if (ex >= 0) {
      g_dragCol = ex; g_dragOff = GET_X_LPARAM(lp) - (g_cols[ex].x + g_cols[ex].w);
      SetCapture(h);
      return 0;
    }
  }
  // fall through: an ordinary click
  {
    // double-click detection done by hand: a never-activated layered window can miss WM_LBUTTONDBLCLK
    static DWORD lastT; static POINT lastP; static int lastC = -1, lastI = -1;
    int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
    if (hitButton(x, y)) { lastC = -1; return 0; }
    int it; int ci = hitTest(x, y, &it);
    DWORD t = GetMessageTime();
    bool dbl = ci >= 0 && it != -1 && ci == lastC && it == lastI && t - lastT <= GetDoubleClickTime() &&
               abs(x - lastP.x) <= GetSystemMetrics(SM_CXDOUBLECLK) && abs(y - lastP.y) <= GetSystemMetrics(SM_CYDOUBLECLK);
    // a single click selects an item; clicking empty space clears the selection
    if (ci >= 0 && it >= 0) { g_selCol = ci; g_selPath = g_cols[ci].items[it].path; }
    else if (it != -2) { g_selCol = -1; g_selPath.clear(); }
    redraw();
    if (dbl) {
      lastC = -1;
      if (it == -2) startRename(ci);
      else openItem(g_cols[ci].items[it]);
    } else { lastC = ci; lastI = it; lastT = t; lastP = {x, y}; }
    return 0;
  }
  case WM_RBUTTONUP: {
    int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp), it;
    int ci = hitTest(x, y, &it);
    if (ci >= 0 && it >= 0) {
      // on a file or folder: select it and show Windows' own menu for it
      g_selCol = ci; g_selPath = g_cols[ci].items[it].path; redraw();
      POINT sp; GetCursorPos(&sp);
      shellMenu(h, g_selPath, sp);
      refresh();
      return 0;
    }
    ggMenu(h, ci, ci >= 0 && it == -2);
    return 0;
  }
  case WM_CLOSE: return 0;  // always open: only the X or the menu quits it
  case WM_ENDSESSION: if (wp) showIcons(); return 0;
  case WM_TRAY:
    if (lp == WM_LBUTTONUP) showDesktop();
    else if (lp == WM_RBUTTONUP) ggMenu(h, -1, false);
    return 0;
  case WM_DESTROY:
    endRename(true);
    if (g_opts) DestroyWindow(g_opts);
    if (g_colWnd) DestroyWindow(g_colWnd);
    g_set.tray = false; applyTray();   // (not saved: only drops the icon)
    showIcons(); PostQuitMessage(0); return 0;
  }
  if (msg == g_msgTaskbarCreated && g_msgTaskbarCreated) { g_trayOn = false; applyTray(); return 0; }   // Explorer restarted
  return DefWindowProcW(h, msg, wp, lp);
}

// the ggdesk menu: on a column title, on empty space, or from the notification-area icon (ci -1)
static void ggMenu(HWND h, int ci, bool onTitle) {
    HMENU m = CreatePopupMenu();
    if (onTitle) {
      AppendMenuW(m, MF_STRING, MENU_RENAME, L"Rename");
      AppendMenuW(m, MF_STRING, MENU_COLSET, L"Settings...");
      AppendMenuW(m, MF_STRING, MENU_DELCOL, L"Delete column");
      AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
      AppendMenuW(m, MF_STRING, MENU_NEWCOL, L"New column");
    } else {
      AppendMenuW(m, MF_STRING, MENU_NEWCOL, L"New column");
      AppendMenuW(m, MF_STRING, MENU_REFRESH, L"Refresh");
      AppendMenuW(m, MF_STRING, MENU_OPTIONS, L"Options...");
      AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
      AppendMenuW(m, MF_STRING, MENU_QUIT, L"Quit ggdesk");
    }
    POINT pt; GetCursorPos(&pt);
    SetForegroundWindow(h);
    int c = TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, h, nullptr);
    PostMessageW(h, WM_NULL, 0, 0);   // lets a menu opened from the notification icon close properly
    DestroyMenu(m);
    if (c == MENU_QUIT) DestroyWindow(h);
    else if (c == MENU_REFRESH) refresh();
    else if (c == MENU_OPTIONS) openOptions();
    else if (c == MENU_RENAME) startRename(ci);
    else if (c == MENU_COLSET) openColumnSettings(ci);
    else if (c == MENU_NEWCOL) {
      Column nc; nc.title = newColumnName();
      // dropped in after the clicked column, or at the end
      int at = ci >= 0 ? ci + 1 : (int)g_cols.size();
      g_cols.insert(g_cols.begin() + at, nc);
      columnsChanged();
      openColumnSettings(at);
    } else if (c == MENU_DELCOL && ci >= 0) {
      if (g_colWnd) DestroyWindow(g_colWnd);
      g_cols.erase(g_cols.begin() + ci);
      columnsChanged();
    }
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
  g_iconBig = makeIcon(32); g_iconSmall = makeIcon(16);
  g_msgTaskbarCreated = RegisterWindowMessageW(L"TaskbarCreated");

  WNDCLASSEXW wc = {sizeof wc};
  wc.lpfnWndProc = wndProc; wc.hInstance = inst;
  wc.hCursor = LoadCursor(nullptr, IDC_ARROW); wc.lpszClassName = L"ggdesk";
  wc.hIcon = g_iconBig; wc.hIconSm = g_iconSmall;
  RegisterClassExW(&wc);
  WNDCLASSEXW oc = {sizeof oc};
  oc.lpfnWndProc = optsProc; oc.hInstance = inst; oc.hCursor = LoadCursor(nullptr, IDC_ARROW);
  oc.hbrBackground = GetSysColorBrush(COLOR_BTNFACE); oc.lpszClassName = L"ggdesk_opts";
  oc.hIcon = g_iconBig; oc.hIconSm = g_iconSmall;
  RegisterClassExW(&oc);
  oc.lpfnWndProc = colProc; oc.lpszClassName = L"ggdesk_col";
  RegisterClassExW(&oc);
  // popup (no title bar) + never takes focus + per-pixel alpha. Taskbar button is a setting (applyTaskbar).
  g_wnd = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_LAYERED, L"ggdesk", L"ggdesk", WS_POPUP,
                          0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), nullptr, nullptr, inst, nullptr);
  if (!g_wnd) return 1;
  SendMessageW(g_wnd, WM_SETICON, ICON_BIG, (LPARAM)g_iconBig);
  SendMessageW(g_wnd, WM_SETICON, ICON_SMALL, (LPARAM)g_iconSmall);
  scanAll(); watchStart();
  layout();
  ShowWindow(g_wnd, SW_SHOWNOACTIVATE);
  applySettings();
  hideIcons();
  SetTimer(g_wnd, 1, 500, nullptr);
  g_kbHook = SetWindowsHookExW(WH_KEYBOARD_LL, kbProc, inst, 0);

  MSG msg;
  while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
    if (g_opts && IsDialogMessageW(g_opts, &msg)) continue;
    if (g_colWnd && IsDialogMessageW(g_colWnd, &msg)) continue;
    TranslateMessage(&msg); DispatchMessageW(&msg);
  }
  if (g_kbHook) UnhookWindowsHookEx(g_kbHook);
  for (HANDLE w : g_watch) FindCloseChangeNotification(w);
  if (g_font) DeleteObject(g_font);
  if (g_uiFont) DeleteObject(g_uiFont);
  CoUninitialize();
  if (mtx) { ReleaseMutex(mtx); CloseHandle(mtx); }
  return 0;
}
