// picker.h - part of main.cpp: the font window. Every name is written in its own font; clicking one shows it in the document.
#pragma once
#include <map>

enum { PK_COLL = 101, PK_CUT, PK_FIND, PK_SIZE, PK_LIST, PK_DEFAULT };
struct PickItem { int gen; std::wstring name, from; };          // gen: number in fontgen::list(), or -1 for an installed font
struct PickPrev { HANDLE res = nullptr; HFONT font = nullptr; };
static struct Picker {
    HWND dlg = nullptr, coll, cut, find, size, list, def, ok, cancel; bool done = false, good = false, filling = false;
    std::vector<PickItem> items; std::vector<PickItem> sys; std::map<int, PickPrev> prev; std::map<std::wstring, HFONT> sysPrev; RECT sample = {};
} PK;

static int CALLBACK enumSys(const LOGFONTW* lf, const TEXTMETRICW*, DWORD, LPARAM) {
    if (lf->lfFaceName[0] != L'@') PK.sys.push_back({ -1, lf->lfFaceName, lf->lfCharSet == SYMBOL_CHARSET ? L"symbols" : (lf->lfPitchAndFamily & 3) == FIXED_PITCH ? L"installed, fixed width" : L"installed" });
    return 1;
}
static HFONT pickFont(const PickItem& it) {                     // a small version of the font with just the letters of its name
    const int px = S_(21); std::wstring face;
    if (it.gen < 0) {
        auto f = PK.sysPrev.find(it.name); if (f != PK.sysPrev.end()) return f->second;
        return PK.sysPrev[it.name] = CreateFontW(-px, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, it.from == L"symbols" ? L"Segoe UI" : it.name.c_str());
    }
    int cut = fontgen::list()[it.gen].kind == fontgen::SMITH ? g_set.cut : 0; PickPrev& p = PK.prev[it.gen * 8 + cut];
    if (!p.font) {
        char fam[32]; snprintf(fam, sizeof fam, "ggp%d_%d", it.gen, cut); p.res = addFontBytes(genBytes(it.gen, cut, (it.name + L" AEHMRSagest0258").c_str(), fam));
        if (p.res) { face.assign(fam, fam + strlen(fam)); int c = pixelCells(face.c_str()); p.font = CreateFontW(-snapPx(px, c), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, c ? NONANTIALIASED_QUALITY : CLEARTYPE_QUALITY, 0, face.c_str()); }
        else p.font = CreateFontW(-px, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    }
    return p.font;
}
static bool sameFont(const PickItem& i) {
    if (g_set.gen.empty()) return i.gen < 0 && lstrcmpiW(i.name.c_str(), g_set.face.c_str()) == 0;
    if (i.gen < 0 || i.name != g_set.gen) return false;
    const std::string& g = fontgen::list()[i.gen].group; return std::wstring(g.begin(), g.end()) == g_set.genGroup;
}
static void pickFill() {
    PK.filling = true; int c = (int)SendMessageW(PK.coll, CB_GETCURSEL, 0, 0), ng = (int)fontgen::groups().size();   // All, the groups, Installed
    std::wstring f = editText(PK.find); CharLowerW(&f[0]); PK.items.clear();
    auto fits = [&](const PickItem& i) { if (f.empty()) return true; std::wstring n = i.name + L" " + i.from; CharLowerW(&n[0]); return n.find(f) != std::wstring::npos; };
    for (int g = 0; g < ng; g++) if (c == 0 || c == g + 1) { const fontgen::Group& G = fontgen::groups()[g]; for (int i = G.first; i < G.first + G.count; i++) { const fontgen::Entry& e = fontgen::list()[i]; PickItem it{ i, std::wstring(e.name.begin(), e.name.end()), std::wstring(e.group.begin(), e.group.end()) }; if (genPresent(i) && fits(it)) PK.items.push_back(it); } }
    if (c == 0 || c == ng + 1) for (auto& s : PK.sys) if (fits(s)) PK.items.push_back(s);
    SendMessageW(PK.list, WM_SETREDRAW, FALSE, 0); SendMessageW(PK.list, LB_RESETCONTENT, 0, 0); int sel = -1;
    for (size_t i = 0; i < PK.items.size(); i++) { SendMessageW(PK.list, LB_ADDSTRING, 0, (LPARAM)L""); if (sel < 0 && sameFont(PK.items[i])) sel = (int)i; }
    SendMessageW(PK.list, LB_SETCURSEL, sel, 0); if (sel > 2) SendMessageW(PK.list, LB_SETTOPINDEX, sel - 2, 0);
    SendMessageW(PK.list, WM_SETREDRAW, TRUE, 0); InvalidateRect(PK.list, nullptr, TRUE); PK.filling = false;
}
static void fontChanged() { makeFonts(); clampTop(); ensureVisible(); refresh(); }
static void pickApply() {
    int s = (int)SendMessageW(PK.list, LB_GETCURSEL, 0, 0); if (s < 0 || s >= (int)PK.items.size()) return;
    const PickItem& i = PK.items[s]; bool smith = i.gen >= 0 && fontgen::list()[i.gen].kind == fontgen::SMITH; int cut = g_set.cut;
    if (i.gen < 0) { int keep = g_set.cut; dropGen(); g_set.cut = keep; g_set.face = i.name; }
    else { HCURSOR o = SetCursor(LoadCursor(nullptr, IDC_WAIT)); if (!useGen(i.gen, cut)) MessageBeep(MB_ICONWARNING); SetCursor(o); }
    EnableWindow(PK.cut, smith); fontChanged(); InvalidateRect(PK.dlg, nullptr, FALSE); UpdateWindow(g_hwnd);
}
static LRESULT CALLBACK PickProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    Theme T = theme();
    switch (m) {
    case WM_MEASUREITEM: ((MEASUREITEMSTRUCT*)l)->itemHeight = S_(36); return TRUE;
    case WM_DRAWITEM: {
        DRAWITEMSTRUCT* d = (DRAWITEMSTRUCT*)l; if (d->itemID >= PK.items.size()) return TRUE;
        const PickItem& it = PK.items[d->itemID]; RECT r = d->rcItem; bool on = (d->itemState & ODS_SELECTED) != 0;
        fillRect(d->hDC, r.left, r.top, r.right, r.bottom, on ? T.btnOn : T.editBg); SetBkMode(d->hDC, TRANSPARENT);
        HGDIOBJ o = SelectObject(d->hDC, g_uiFont); SetTextColor(d->hDC, on ? T.btnOnFg : T.gutFg); SIZE z; GetTextExtentPoint32W(d->hDC, it.from.c_str(), (int)it.from.size(), &z);
        RECT q = { r.left, r.top, r.right - S_(10), r.bottom }; DrawTextW(d->hDC, it.from.c_str(), -1, &q, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        SelectObject(d->hDC, pickFont(it)); SetTextColor(d->hDC, on ? T.btnOnFg : T.fg);
        TEXTMETRICW tm; GetTextMetricsW(d->hDC, &tm); RECT n = { r.left + S_(10), r.top, r.right - z.cx - S_(24), r.bottom };
        ExtTextOutW(d->hDC, n.left, (r.top + r.bottom - tm.tmHeight) / 2, ETO_CLIPPED, &n, it.name.c_str(), (UINT)it.name.size(), nullptr);
        SelectObject(d->hDC, o); return TRUE;
    }
    case WM_ERASEBKGND: { RECT r; GetClientRect(h, &r); fillRect((HDC)w, 0, 0, r.right, r.bottom, T.stBg); return 1; }
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps); RECT r = PK.sample; fillRect(dc, r.left, r.top, r.right, r.bottom, T.bg); FrameRect(dc, &r, brushOf(T.border));
        HGDIOBJ o = SelectObject(dc, g_font); SetBkMode(dc, TRANSPARENT); SetTextColor(dc, T.fg); InflateRect(&r, -S_(10), -S_(6));
        DrawTextW(dc, L"The quick brown fox jumps over the lazy dog. 0123456789", -1, &r, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX); SelectObject(dc, o); EndPaint(h, &ps); return 0;
    }
    case WM_CTLCOLOREDIT: case WM_CTLCOLORLISTBOX: SetTextColor((HDC)w, T.fg); SetBkColor((HDC)w, T.editBg); return (LRESULT)brushOf(T.editBg);
    case WM_CTLCOLORSTATIC: case WM_CTLCOLORBTN: SetTextColor((HDC)w, T.stFg); SetBkColor((HDC)w, T.stBg); return (LRESULT)brushOf(T.stBg);
    case WM_TIMER: KillTimer(h, 1); pickApply(); return 0;
    case WM_COMMAND:
        if (PK.filling) return 0;
        switch (LOWORD(w)) {
        case PK_COLL: if (HIWORD(w) == CBN_SELCHANGE) pickFill(); return 0;
        case PK_FIND: if (HIWORD(w) == EN_CHANGE) pickFill(); return 0;
        case PK_CUT: if (HIWORD(w) == CBN_SELCHANGE) { g_set.cut = (int)SendMessageW(PK.cut, CB_GETCURSEL, 0, 0); InvalidateRect(PK.list, nullptr, FALSE); pickApply(); } return 0;
        case PK_SIZE: if (HIWORD(w) == CBN_SELCHANGE) { wchar_t b[16] = {}; SendMessageW(PK.size, CB_GETLBTEXT, SendMessageW(PK.size, CB_GETCURSEL, 0, 0), (LPARAM)b); g_set.fontPt = std::max(6, _wtoi(b)); g_zoom = 100; fontChanged(); InvalidateRect(h, nullptr, FALSE); } return 0;
        case PK_LIST: if (HIWORD(w) == LBN_SELCHANGE) SetTimer(h, 1, 70, nullptr); else if (HIWORD(w) == LBN_DBLCLK) { pickApply(); PK.good = PK.done = true; } return 0;
        case PK_DEFAULT: dropGen(); g_set.face = L"Consolas"; g_set.fontPt = 11; g_zoom = 100; fontChanged(); SendMessageW(PK.list, LB_SETCURSEL, (WPARAM)-1, 0); InvalidateRect(h, nullptr, FALSE); return 0;
        case IDOK: { bool wait = KillTimer(h, 1) != 0; if (wait) pickApply(); PK.good = PK.done = true; return 0; }
        case IDCANCEL: PK.done = true; return 0;
        }
        break;
    case WM_CLOSE: PK.done = true; return 0;
    }
    return DefWindowProcW(h, m, w, l);
}
static void pickOpen(bool show) {
    HINSTANCE hi = GetModuleHandleW(nullptr); static bool reg = false;
    if (!reg) { WNDCLASSW wc = {}; wc.lpfnWndProc = PickProc; wc.hInstance = hi; wc.hCursor = LoadCursor(nullptr, IDC_ARROW); wc.lpszClassName = L"ggFonts"; RegisterClassW(&wc); reg = true; }
    const int W = S_(620), H = S_(560), M = S_(12); DWORD st = WS_CAPTION | WS_SYSMENU | WS_POPUP | WS_CLIPCHILDREN;
    RECT pr; GetWindowRect(g_hwnd, &pr); RECT r = { 0, 0, W, H }; AdjustWindowRect(&r, st, FALSE); int ww = r.right - r.left, wh = r.bottom - r.top;
    PK.done = PK.good = false; PK.sample = { M, H - S_(114), W - M, H - S_(52) };
    // off to the right side, so the document behind it stays in view
    MONITORINFO mi = { sizeof mi }; GetMonitorInfoW(MonitorFromWindow(g_hwnd, MONITOR_DEFAULTTONEAREST), &mi);
    int x = std::max((int)mi.rcWork.left, std::min((int)mi.rcWork.right - ww, (int)pr.right - ww / 2)), y = std::max((int)mi.rcWork.top, std::min((int)mi.rcWork.bottom - wh, (int)(pr.top + pr.bottom - wh) / 2));
    if (!show) x = -20000;      // self test
    PK.dlg = CreateWindowExW(WS_EX_DLGMODALFRAME, L"ggFonts", L"Fonts", st, x, y, ww, wh, g_hwnd, nullptr, hi, nullptr);
    auto mk = [&](const wchar_t* cls, const wchar_t* txt, DWORD s, int x, int y, int w, int h, int id) { HWND c = CreateWindowExW(0, cls, txt, WS_CHILD | WS_VISIBLE | WS_TABSTOP | s, x, y, w, h, PK.dlg, (HMENU)(INT_PTR)id, hi, nullptr); SendMessageW(c, WM_SETFONT, (WPARAM)g_uiFont, TRUE); return c; };
    PK.find = mk(L"EDIT", L"", WS_BORDER | ES_AUTOHSCROLL, M, M, S_(170), S_(24), PK_FIND); SendMessageW(PK.find, 0x1501, TRUE, (LPARAM)L"Search");
    PK.coll = mk(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL, M + S_(180), M, S_(200), S_(420), PK_COLL);
    PK.cut = mk(L"COMBOBOX", L"", CBS_DROPDOWNLIST, M + S_(390), M, S_(120), S_(200), PK_CUT);
    PK.size = mk(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL, M + S_(520), M, W - 2 * M - S_(520), S_(400), PK_SIZE);
    PK.filling = true; PK.list = mk(L"LISTBOX", L"", WS_BORDER | WS_VSCROLL | LBS_OWNERDRAWFIXED | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT, M, M + S_(34), W - 2 * M, H - S_(172), PK_LIST);
    PK.def = mk(L"BUTTON", L"Default font", 0, M, H - S_(42), S_(110), S_(30), PK_DEFAULT);
    PK.ok = mk(L"BUTTON", L"OK", BS_DEFPUSHBUTTON, W - M - S_(178), H - S_(42), S_(84), S_(30), IDOK); PK.cancel = mk(L"BUTTON", L"Cancel", 0, W - M - S_(84), H - S_(42), S_(84), S_(30), IDCANCEL);
    if (isDark()) {
        BOOL v = TRUE; auto pAttr = (HRESULT(WINAPI*)(HWND, DWORD, LPCVOID, DWORD))lazyProc(L"dwmapi.dll", "DwmSetWindowAttribute"); if (pAttr) pAttr(PK.dlg, 20, &v, sizeof v);
        auto pTheme = (HRESULT(WINAPI*)(HWND, LPCWSTR, LPCWSTR))lazyProc(L"uxtheme.dll", "SetWindowTheme");
        if (pTheme) { for (HWND c : { PK.coll, PK.cut, PK.size }) pTheme(c, L"DarkMode_CFD", nullptr); for (HWND c : { PK.list, PK.def, PK.ok, PK.cancel }) pTheme(c, L"DarkMode_Explorer", nullptr); }
    }
    PK.sys.clear(); { HDC dc = GetDC(nullptr); LOGFONTW lf = {}; lf.lfCharSet = DEFAULT_CHARSET; EnumFontFamiliesExW(dc, &lf, enumSys, 0, 0); ReleaseDC(nullptr, dc); }
    std::sort(PK.sys.begin(), PK.sys.end(), [](const PickItem& a, const PickItem& b) { return lstrcmpiW(a.name.c_str(), b.name.c_str()) < 0; });
    PK.sys.erase(std::unique(PK.sys.begin(), PK.sys.end(), [](const PickItem& a, const PickItem& b) { return a.name == b.name; }), PK.sys.end());
    auto add = [](HWND c, const std::wstring& s) { SendMessageW(c, CB_ADDSTRING, 0, (LPARAM)s.c_str()); };
    add(PK.coll, L"All fonts"); int gi = 0, at = 1;
    for (auto& g : fontgen::groups()) { add(PK.coll, std::wstring(g.name.begin(), g.name.end()) + L"  (" + std::to_wstring(g.count) + L")"); gi++; if (!g_set.gen.empty()) for (int i = g.first; i < g.first + g.count; i++) { auto& e = fontgen::list()[i]; if (std::wstring(e.name.begin(), e.name.end()) == g_set.gen && std::wstring(e.group.begin(), e.group.end()) == g_set.genGroup) at = gi; } }
    add(PK.coll, L"Installed on this PC  (" + std::to_wstring(PK.sys.size()) + L")"); SendMessageW(PK.coll, CB_SETCURSEL, at, 0);
    for (const char* c : fontgen::CUTS) add(PK.cut, std::wstring(c, c + strlen(c))); SendMessageW(PK.cut, CB_SETCURSEL, g_set.cut, 0);
    int k = 0, best = 0; for (int s : { 6, 7, 8, 9, 10, 11, 12, 14, 16, 18, 20, 22, 24, 28, 32, 36, 48, 60, 72 }) { add(PK.size, std::to_wstring(s) + L" pt"); if (s <= g_set.fontPt) best = k; k++; } SendMessageW(PK.size, CB_SETCURSEL, best, 0);
    pickFill(); int s = (int)SendMessageW(PK.list, LB_GETCURSEL, 0, 0); EnableWindow(PK.cut, s >= 0 && PK.items[s].gen >= 0 && fontgen::list()[PK.items[s].gen].kind == fontgen::SMITH);
    if (show) { EnableWindow(g_hwnd, FALSE); ShowWindow(PK.dlg, SW_SHOW); SetFocus(PK.list); }
}
static void pickClose() {
    HWND d = PK.dlg; PK.dlg = nullptr; DestroyWindow(d);
    for (auto& p : PK.prev) { if (p.second.font) DeleteObject(p.second.font); if (p.second.res) RemoveFontMemResourceEx(p.second.res); }
    for (auto& p : PK.sysPrev) DeleteObject(p.second);
    PK.prev.clear(); PK.sysPrev.clear(); PK.items.clear(); PK.sys.clear();
}
static void chooseFont() {
    Settings was = g_set; int zoom = g_zoom; int index = -1;
    pickOpen(true); if (!was.gen.empty()) { int n = (int)fontgen::list().size(); for (int i = 0; i < n; i++) { auto& e = fontgen::list()[i]; if (std::wstring(e.name.begin(), e.name.end()) == was.gen && std::wstring(e.group.begin(), e.group.end()) == was.genGroup) index = i; } }
    MSG msg;
    while (!PK.done && GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (msg.message == WM_KEYDOWN && msg.hwnd == PK.find && (msg.wParam == VK_UP || msg.wParam == VK_DOWN || msg.wParam == VK_PRIOR || msg.wParam == VK_NEXT)) { SendMessageW(PK.list, msg.message, msg.wParam, msg.lParam); continue; }
        if (!IsDialogMessageW(PK.dlg, &msg)) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    }
    if (!PK.done) PostQuitMessage(0);
    EnableWindow(g_hwnd, TRUE); bool good = PK.good; pickClose(); SetForegroundWindow(g_hwnd);
    if (good) saveGenFont();
    else if (g_set.gen != was.gen || g_set.genGroup != was.genGroup || g_set.cut != was.cut || g_set.face != was.face || g_set.fontPt != was.fontPt || zoom != g_zoom) {
        g_set.face = was.face; g_set.fontPt = was.fontPt; g_zoom = zoom; if (index >= 0) { if (useGen(index, was.cut)) saveGenFont(); } else { dropGen(); g_set.cut = was.cut; } fontChanged();
    }
    saveSettings(); refresh();
}
