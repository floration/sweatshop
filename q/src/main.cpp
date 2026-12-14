// q: screenshot grabber + contact sheet maker for the sweatshop games.
// Reads a script (snap.txt), launches each game from a sandbox copy, drives it with keys/mouse,
// grabs its window, then tiles the chosen pictures into labelled contact sheets.
// Win32 + GDI+ only (both ship with Windows).
#define NOMINMAX
#include <windows.h>
#include <objidl.h>
#include <algorithm>
namespace Gdiplus { using std::min; using std::max; }
#include <gdiplus.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <sstream>

using namespace Gdiplus;

static CLSID g_png;
static std::string g_id = "x";
static PROCESS_INFORMATION g_pi = {};
static HWND g_wnd = 0;
static std::string g_exe, g_args, g_title;

static std::wstring W(const std::string& s) {
    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, 0, 0);
    std::wstring w(n ? n - 1 : 0, L'\0');
    if (n) MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, &w[0], n);
    return w;
}
static std::string trim(std::string s) {
    size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
    return a == std::string::npos ? "" : s.substr(a, b - a + 1);
}
static void mkdirs(const std::string& path) {
    for (size_t i = 0; i < path.size(); i++)
        if (path[i] == '/' || path[i] == '\\') CreateDirectoryA(path.substr(0, i).c_str(), 0);
}
static bool pngClsid() {
    UINT n = 0, sz = 0; GetImageEncodersSize(&n, &sz); if (!sz) return false;
    std::vector<BYTE> buf(sz); ImageCodecInfo* ci = (ImageCodecInfo*)buf.data(); GetImageEncoders(n, sz, ci);
    for (UINT i = 0; i < n; i++) if (!wcscmp(ci[i].MimeType, L"image/png")) { g_png = ci[i].Clsid; return true; }
    return false;
}

// ---- window finding / driving ----
struct FindCtx { DWORD pid; const char* title; HWND best; int area; };
static BOOL CALLBACK enumProc(HWND h, LPARAM lp) {
    FindCtx* c = (FindCtx*)lp;
    if (!IsWindowVisible(h) || GetWindow(h, GW_OWNER)) return TRUE;
    DWORD pid = 0; GetWindowThreadProcessId(h, &pid);
    char t[256] = {}; GetWindowTextA(h, t, 255);
    bool ok = c->title && *c->title ? strstr(t, c->title) != 0 : pid == c->pid;
    if (!ok) return TRUE;
    RECT r; GetClientRect(h, &r); int a = r.right * r.bottom;
    if (a > c->area) { c->area = a; c->best = h; }
    return TRUE;
}
static HWND findWindow(DWORD pid, const char* title, int ms) {
    for (int t = 0; t < ms; t += 100) {
        FindCtx c = { pid, title, 0, 0 }; EnumWindows(enumProc, (LPARAM)&c);
        if (c.best && c.area > 100 * 100) return c.best;
        Sleep(100);
    }
    return 0;
}
static void foreground(HWND h, bool park = true) {
    if (!h) return;
    if (!park && GetForegroundWindow() == h) return;
    ShowWindow(h, SW_RESTORE);
    RECT wr; GetWindowRect(h, &wr);
    SetWindowPos(h, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOSIZE | SWP_SHOWWINDOW);
    DWORD me = GetCurrentThreadId(), fg = GetWindowThreadProcessId(GetForegroundWindow(), 0);
    AttachThreadInput(me, fg, TRUE);
    INPUT in[2] = {}; in[0].type = in[1].type = INPUT_KEYBOARD; in[0].ki.wVk = in[1].ki.wVk = VK_F24; in[1].ki.dwFlags = KEYEVENTF_KEYUP;
    SendInput(2, in, sizeof(INPUT));
    SetForegroundWindow(h); BringWindowToTop(h); SetFocus(h);
    AttachThreadInput(me, fg, FALSE);
    if (!park) return;
    // park the cursor inside the window so focus-follows-mouse style games are happy
    RECT cr; GetClientRect(h, &cr); POINT p = { cr.right / 2, cr.bottom / 2 }; ClientToScreen(h, &p); SetCursorPos(p.x, p.y);
}
static WORD vkOf(const std::string& n) {
    struct { const char* n; WORD v; } T[] = {
        {"SPACE", VK_SPACE}, {"ENTER", VK_RETURN}, {"ESC", VK_ESCAPE}, {"TAB", VK_TAB}, {"UP", VK_UP}, {"DOWN", VK_DOWN},
        {"LEFT", VK_LEFT}, {"RIGHT", VK_RIGHT}, {"SHIFT", VK_SHIFT}, {"CTRL", VK_CONTROL}, {"BACK", VK_BACK}, {"DEL", VK_DELETE},
        {"F1", VK_F1}, {"F2", VK_F2}, {"F3", VK_F3}, {"F4", VK_F4}, {"F5", VK_F5}};
    for (auto& t : T) if (n == t.n) return t.v;
    if (n.size() == 1) { char c = (char)toupper((unsigned char)n[0]); if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) return (WORD)c; }
    return 0;
}
static bool ours() { // only ever send input to the game's own window
    if (!g_wnd || !IsWindow(g_wnd)) return false;
    foreground(g_wnd, false);
    if (GetForegroundWindow() != g_wnd) { printf("  [%s] game is not in front, input skipped\n", g_id.c_str()); return false; }
    return true;
}
static void keyEv(WORD vk, bool up) {
    if (!up && !ours()) return;
    INPUT in = {}; in.type = INPUT_KEYBOARD; in.ki.wVk = vk; in.ki.wScan = (WORD)MapVirtualKeyA(vk, MAPVK_VK_TO_VSC);
    if (up) in.ki.dwFlags |= KEYEVENTF_KEYUP;
    if (vk == VK_UP || vk == VK_DOWN || vk == VK_LEFT || vk == VK_RIGHT || vk == VK_DELETE) in.ki.dwFlags |= KEYEVENTF_EXTENDEDKEY;
    SendInput(1, &in, sizeof in);
}
static POINT clientPt(float fx, float fy) {
    RECT cr; GetClientRect(g_wnd, &cr); POINT p = { (LONG)(fx * cr.right), (LONG)(fy * cr.bottom) }; ClientToScreen(g_wnd, &p); return p;
}
static void mouseBtn(bool right, bool up) {
    if (!up && !ours()) return;
    INPUT in = {}; in.type = INPUT_MOUSE;
    in.mi.dwFlags = right ? (up ? MOUSEEVENTF_RIGHTUP : MOUSEEVENTF_RIGHTDOWN) : (up ? MOUSEEVENTF_LEFTUP : MOUSEEVENTF_LEFTDOWN);
    SendInput(1, &in, sizeof in);
}
static void moveTo(float fx, float fy) {
    POINT p = clientPt(fx, fy);
    POINT c; GetCursorPos(&c);
    INPUT in = {}; in.type = INPUT_MOUSE; in.mi.dwFlags = MOUSEEVENTF_MOVE; in.mi.dx = p.x - c.x; in.mi.dy = p.y - c.y;
    SetCursorPos(p.x, p.y); SendInput(1, &in, sizeof in);
}
static void killGame() {
    if (g_pi.hProcess) { TerminateProcess(g_pi.hProcess, 0); WaitForSingleObject(g_pi.hProcess, 3000); CloseHandle(g_pi.hProcess); CloseHandle(g_pi.hThread); }
    g_pi = {}; g_wnd = 0;
}
static bool launch() {
    killGame();
    std::string dir = g_exe; size_t s = dir.find_last_of("/\\"); dir = s == std::string::npos ? "." : dir.substr(0, s);
    char full[MAX_PATH]; GetFullPathNameA(g_exe.c_str(), MAX_PATH, full, 0);
    char fdir[MAX_PATH]; GetFullPathNameA(dir.c_str(), MAX_PATH, fdir, 0);
    std::string cmd = std::string("\"") + full + "\" " + g_args;
    STARTUPINFOA si = { sizeof si };
    std::vector<char> cb(cmd.begin(), cmd.end()); cb.push_back(0);
    if (!CreateProcessA(0, cb.data(), 0, 0, FALSE, 0, 0, fdir, &si, &g_pi)) { printf("  [%s] could not start %s\n", g_id.c_str(), full); return false; }
    WaitForInputIdle(g_pi.hProcess, 5000);
    g_wnd = findWindow(g_pi.dwProcessId, g_title.c_str(), 20000);
    if (!g_wnd) { printf("  [%s] no window\n", g_id.c_str()); return false; }
    Sleep(300); foreground(g_wnd);
    return true;
}
static void shot(const std::string& name) {
    if (!g_wnd || !IsWindow(g_wnd)) {
        DWORD code = 0; if (g_pi.hProcess) GetExitCodeProcess(g_pi.hProcess, &code);
        if (code == STILL_ACTIVE) g_wnd = findWindow(g_pi.dwProcessId, g_title.c_str(), 3000);
        if (!g_wnd) { printf("  [%s] shot %s: no window (process exit code %lu)\n", g_id.c_str(), name.c_str(), code); return; }
    }
    foreground(g_wnd); Sleep(120);
    if (GetForegroundWindow() != g_wnd) printf("  [%s] warning: not foreground\n", g_id.c_str());
    RECT cr; GetClientRect(g_wnd, &cr); POINT p = { 0, 0 }; ClientToScreen(g_wnd, &p);
    int w = cr.right, h = cr.bottom;
    int sw = GetSystemMetrics(SM_CXVIRTUALSCREEN), sh = GetSystemMetrics(SM_CYVIRTUALSCREEN);
    w = std::min(w, sw - (int)p.x); h = std::min(h, sh - (int)p.y);
    if (w <= 0 || h <= 0) return;
    HDC sdc = GetDC(0), mdc = CreateCompatibleDC(sdc);
    HBITMAP bm = CreateCompatibleBitmap(sdc, w, h); HGDIOBJ old = SelectObject(mdc, bm);
    BitBlt(mdc, 0, 0, w, h, sdc, p.x, p.y, SRCCOPY | CAPTUREBLT);
    SelectObject(mdc, old);
    std::string path = "obj/shots/" + g_id + "_" + name + ".png"; mkdirs(path);
    { Bitmap b(bm, 0); b.Save(W(path).c_str(), &g_png, 0); }
    DeleteObject(bm); DeleteDC(mdc); ReleaseDC(0, sdc);
    printf("  [%s] %s (%dx%d)\n", g_id.c_str(), path.c_str(), w, h);
}

// ---- contact sheet ----
struct Tile { std::string id, path, label, caption; };
static void drawSheet(const std::string& out, int cols, const std::string& title, const std::vector<Tile>& tiles) {
    const int TW = 576, TH = 324, LAB = 58, GAP = 18, HEAD = 84;
    int rows = ((int)tiles.size() + cols - 1) / cols;
    int Wd = cols * TW + (cols + 1) * GAP, Ht = HEAD + rows * (TH + LAB + GAP) + GAP;
    Bitmap canvas(Wd, Ht, PixelFormat24bppRGB);
    Graphics g(&canvas);
    g.SetInterpolationMode(InterpolationModeHighQualityBicubic); g.SetPixelOffsetMode(PixelOffsetModeHalf);
    g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
    SolidBrush bg(Color(255, 14, 13, 18)); g.FillRectangle(&bg, 0, 0, Wd, Ht);
    PrivateFontCollection pfc; pfc.AddFontFile(L"assets/determination.ttf");
    FontFamily fam; int found = 0; pfc.GetFamilies(1, &fam, &found);
    FontFamily* ff = found ? &fam : (FontFamily*)FontFamily::GenericMonospace();
    Font big(ff, 52, FontStyleRegular, UnitPixel), name(ff, 30, FontStyleRegular, UnitPixel), cap(ff, 19, FontStyleRegular, UnitPixel);
    SolidBrush white(Color(255, 240, 238, 232)), grey(Color(255, 150, 146, 160)), card(Color(255, 26, 25, 32)), missing(Color(255, 60, 20, 24));
    g.DrawString(W(title).c_str(), -1, &big, PointF((REAL)GAP, 14.0f), &white);
    for (size_t i = 0; i < tiles.size(); i++) {
        const Tile& t = tiles[i];
        int cx = GAP + (int)(i % cols) * (TW + GAP), cy = HEAD + (int)(i / cols) * (TH + LAB + GAP);
        g.FillRectangle(&card, cx, cy, TW, TH + LAB);
        Bitmap src(W(t.path).c_str());
        if (src.GetLastStatus() == Ok && src.GetWidth() > 0) {
            REAL sw = (REAL)src.GetWidth(), sh = (REAL)src.GetHeight(), want = (REAL)TW / TH;
            REAL cw = sw, ch = sh; if (sw / sh > want) cw = sh * want; else ch = sw / want;
            g.DrawImage(&src, RectF((REAL)cx, (REAL)cy, (REAL)TW, (REAL)TH), (sw - cw) / 2, (sh - ch) / 2, cw, ch, UnitPixel);
            std::string keep = "shots/" + t.id + ".png"; mkdirs(keep); src.Save(W(keep).c_str(), &g_png, 0);
        } else {
            g.FillRectangle(&missing, cx, cy, TW, TH);
            printf("  sheet: missing %s\n", t.path.c_str());
        }
        g.DrawString(W(t.label).c_str(), -1, &name, PointF((REAL)cx + 10, (REAL)(cy + TH + 2)), &white);
        g.DrawString(W(t.caption).c_str(), -1, &cap, PointF((REAL)cx + 11, (REAL)(cy + TH + 34)), &grey);
    }
    mkdirs(out);
    if (out.size() > 4 && out.substr(out.size() - 4) == ".jpg") { // small enough for a Discord attachment
        UINT n = 0, sz = 0; GetImageEncodersSize(&n, &sz); std::vector<BYTE> buf(sz); ImageCodecInfo* ci = (ImageCodecInfo*)buf.data(); GetImageEncoders(n, sz, ci);
        CLSID jpg = g_png; for (UINT i = 0; i < n; i++) if (!wcscmp(ci[i].MimeType, L"image/jpeg")) jpg = ci[i].Clsid;
        EncoderParameters ep; ULONG q = 88; ep.Count = 1; ep.Parameter[0].Guid = EncoderQuality; ep.Parameter[0].Type = EncoderParameterValueTypeLong; ep.Parameter[0].NumberOfValues = 1; ep.Parameter[0].Value = &q;
        canvas.Save(W(out).c_str(), &jpg, &ep);
    } else canvas.Save(W(out).c_str(), &g_png, 0);
    printf("sheet %s (%dx%d, %d tiles)\n", out.c_str(), Wd, Ht, (int)tiles.size());
}

int main(int argc, char** argv) {
    SetProcessDPIAware();
    GdiplusStartupInput gsi; ULONG_PTR tok; GdiplusStartup(&tok, &gsi, 0);
    if (!pngClsid()) { printf("no png encoder\n"); return 1; }
    const char* script = argc > 1 ? argv[1] : "snap.txt";
    bool sheetsOnly = argc > 2 && !strcmp(argv[2], "sheets");
    std::string only = argc > 2 && strcmp(argv[2], "sheets") ? argv[2] : "";
    FILE* f = fopen(script, "rb"); if (!f) { printf("no script %s\n", script); return 1; }
    std::vector<std::string> lines; char buf[2048];
    while (fgets(buf, sizeof buf, f)) lines.push_back(trim(buf));
    fclose(f);
    bool skip = false, inSheet = false; std::string sheetOut, sheetTitle; int sheetCols = 3; std::vector<Tile> tiles;
    for (auto& ln : lines) {
        if (ln.empty() || ln[0] == '#') continue;
        std::istringstream ss(ln); std::string cmd; ss >> cmd;
        std::string rest; std::getline(ss, rest); rest = trim(rest);
        if (cmd == "sheet") { std::istringstream rs(rest); rs >> sheetOut >> sheetCols; std::getline(rs, sheetTitle); sheetTitle = trim(sheetTitle); tiles.clear(); inSheet = true; continue; }
        if (cmd == "tile") {
            Tile t; std::vector<std::string> parts; size_t a = 0;
            while (true) { size_t b = rest.find('|', a); parts.push_back(trim(rest.substr(a, b == std::string::npos ? std::string::npos : b - a))); if (b == std::string::npos) break; a = b + 1; }
            while (parts.size() < 4) parts.push_back("");
            t.id = parts[0]; t.path = parts[1]; t.label = parts[2]; t.caption = parts[3]; tiles.push_back(t); continue;
        }
        if (cmd == "del") { DeleteFileA(rest.c_str()); continue; }
        if (cmd == "endsheet") { if (inSheet) drawSheet(sheetOut, sheetCols, sheetTitle, tiles); inSheet = false; continue; }
        if (cmd == "game") {
            killGame();
            std::istringstream rs(rest); std::string src; rs >> g_id >> src;
            skip = sheetsOnly || (!only.empty() && ("," + only + ",").find("," + g_id + ",") == std::string::npos);
            if (skip) continue;
            printf("game %s\n", g_id.c_str());
            g_exe = "obj/run/" + g_id + "/" + g_id + ".exe"; mkdirs(g_exe);
            if (src != "-" && !CopyFileA(src.c_str(), g_exe.c_str(), FALSE)) printf("  could not copy %s (%lu)\n", src.c_str(), GetLastError());
            g_args.clear(); g_title.clear();
            continue;
        }
        if (skip) continue;
        if (cmd == "exe") { g_exe = rest; continue; }
        if (cmd == "copy") { std::istringstream rs(rest); std::string a, b; rs >> a >> b; std::string d = "obj/run/" + g_id + "/" + b; mkdirs(d); CopyFileA(a.c_str(), d.c_str(), FALSE); continue; }
        if (cmd == "args") { // {up} expands to the absolute path of the folder above this one, with forward slashes
            char up[MAX_PATH]; GetFullPathNameA("..", MAX_PATH, up, 0); std::string u = up; for (auto& c : u) if (c == '\\') c = '/';
            g_args = rest; size_t k; while ((k = g_args.find("{up}")) != std::string::npos) g_args.replace(k, 4, u);
            continue;
        }
        if (cmd == "title") { g_title = rest; continue; }
        if (cmd == "launch") { launch(); continue; }
        if (cmd == "run") { // run and wait: run <timeout ms> <cmdline...>
            std::istringstream rs(rest); int ms = 60000; rs >> ms; std::string c; std::getline(rs, c); c = trim(c);
            std::string dir = "obj/run/" + g_id; char fdir[MAX_PATH]; GetFullPathNameA(dir.c_str(), MAX_PATH, fdir, 0);
            STARTUPINFOA si = { sizeof si }; PROCESS_INFORMATION pi = {};
            std::vector<char> cb(c.begin(), c.end()); cb.push_back(0);
            if (CreateProcessA(0, cb.data(), 0, 0, FALSE, 0, 0, fdir, &si, &pi)) {
                if (WaitForSingleObject(pi.hProcess, ms) == WAIT_TIMEOUT) { TerminateProcess(pi.hProcess, 0); printf("  [%s] run timed out\n", g_id.c_str()); }
                CloseHandle(pi.hProcess); CloseHandle(pi.hThread);
            } else printf("  [%s] run failed: %s\n", g_id.c_str(), c.c_str());
            continue;
        }
        if (cmd == "conv") { // conv <image> <name>: re-save any image the game wrote itself as obj/shots/<id>_<name>.png
            std::istringstream rs(rest); std::string a, b; rs >> a >> b;
            Bitmap src(W(a).c_str());
            if (src.GetLastStatus() == Ok) { std::string p = "obj/shots/" + g_id + "_" + b + ".png"; mkdirs(p); src.Save(W(p).c_str(), &g_png, 0); printf("  [%s] %s\n", g_id.c_str(), p.c_str()); }
            else printf("  [%s] could not read %s\n", g_id.c_str(), a.c_str());
            continue;
        }
        if (cmd == "wait") { Sleep(atoi(rest.c_str())); continue; }
        if (cmd == "focus") { foreground(g_wnd); continue; }
        if (cmd == "key") { std::istringstream rs(rest); std::string k; int ms = 60; rs >> k >> ms; WORD v = vkOf(k); keyEv(v, false); Sleep(ms); keyEv(v, true); Sleep(60); continue; }
        if (cmd == "down") { keyEv(vkOf(rest), false); continue; }
        if (cmd == "up") { keyEv(vkOf(rest), true); continue; }
        if (cmd == "move") { std::istringstream rs(rest); float x, y; rs >> x >> y; moveTo(x, y); continue; }
        if (cmd == "click" || cmd == "rclick") { std::istringstream rs(rest); float x, y; rs >> x >> y; moveTo(x, y); Sleep(50); mouseBtn(cmd == "rclick", false); Sleep(70); mouseBtn(cmd == "rclick", true); Sleep(80); continue; }
        if (cmd == "mdown") { mouseBtn(false, false); continue; }
        if (cmd == "mup") { mouseBtn(false, true); continue; }
        if (cmd == "path") { // path <ms> x0 y0 x1 y1 ... : sweep the cursor through points over ms
            std::istringstream rs(rest); int ms; rs >> ms; std::vector<float> v; float t; while (rs >> t) v.push_back(t);
            int n = (int)v.size() / 2; if (n < 2) continue; int steps = std::max(1, ms / 10);
            for (int s = 0; s <= steps; s++) { float u = (float)s / steps * (n - 1); int i = std::min((int)u, n - 2); float k = u - i;
                moveTo(v[i * 2] + (v[i * 2 + 2] - v[i * 2]) * k, v[i * 2 + 1] + (v[i * 2 + 3] - v[i * 2 + 1]) * k); Sleep(10); }
            continue;
        }
        if (cmd == "circle") { // circle <ms> cx cy r turns
            std::istringstream rs(rest); int ms; float cx, cy, r, turns = 1; rs >> ms >> cx >> cy >> r >> turns; int steps = std::max(1, ms / 10);
            RECT cr; GetClientRect(g_wnd, &cr); float asp = cr.bottom ? (float)cr.right / cr.bottom : 1.0f;
            for (int s = 0; s <= steps; s++) { float a = 6.2831853f * turns * s / steps; moveTo(cx + cosf(a) * r / asp, cy + sinf(a) * r); Sleep(10); }
            continue;
        }
        if (cmd == "shot") { shot(rest); continue; }
        if (cmd == "kill") { killGame(); continue; }
        printf("  unknown command: %s\n", cmd.c_str());
    }
    killGame();
    GdiplusShutdown(tok);
    return 0;
}
