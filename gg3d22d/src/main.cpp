// gg3d22d - native shell.
// A Win32 window that hosts the UI (web/, embedded as resources) in the WebView2 runtime that ships with
// Windows, plus a tiny loopback HTTP server that serves the UI and does the file work: folder dialog,
// writing baked files, settings. No SDK or loader DLL needed; webview.h talks to the runtime directly.
#ifndef UNICODE
#define UNICODE
#define _UNICODE
#endif
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <shlwapi.h>
#include <bcrypt.h>
#include <dwmapi.h>
#include <wincrypt.h>
#include <winhttp.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <vector>
#include "webview.h"
#include "files.h"

static HWND g_wnd;
static bool g_test = false;
static std::wstring g_part;             // which self test part to run
static std::wstring report() { return L"test_results\\selftest_" + g_part + L".txt"; }
static std::wstring g_data;             // settings and browser profile
static std::wstring g_outRoot;          // folder the user picked
static std::mutex g_mx;                 // guards g_outRoot
static std::string g_token, g_host;
static std::atomic<int> g_exit{0};
static WebView g_web;
static COLORREF g_bg = RGB(20, 20, 23);
enum { WM_PICK = WM_APP + 1, WM_SHOT, WM_DONE, WM_FRAME };

// ------------------------------------------------------------------ small helpers
static std::wstring wide(const std::string& s) {
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    std::wstring w(n, 0); MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], n); return w;
}
static std::string utf8(const std::wstring& w) {
    int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    std::string s(n, 0); WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), &s[0], n, nullptr, nullptr); return s;
}
static std::string jsonStr(const std::string& s) {
    std::string o = "\"";
    for (char c : s) { if (c == '"' || c == '\\') { o += '\\'; o += c; } else if ((unsigned char)c < 32) o += ' '; else o += c; }
    return o + "\"";
}
static bool readFile(const std::wstring& p, std::string& out) {
    HANDLE h = CreateFileW(p.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER sz; GetFileSizeEx(h, &sz); out.resize((size_t)sz.QuadPart);
    size_t at = 0; bool ok = true;
    while (at < out.size()) { DWORD n = 0; if (!ReadFile(h, &out[at], (DWORD)std::min<size_t>(out.size() - at, 1u << 26), &n, nullptr) || !n) { ok = false; break; } at += n; }
    CloseHandle(h); return ok;
}
static bool writeFile(const std::wstring& p, const std::string& d) {
    HANDLE h = CreateFileW(p.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    size_t at = 0; bool ok = true;
    while (at < d.size()) { DWORD n = 0; if (!WriteFile(h, d.data() + at, (DWORD)std::min<size_t>(d.size() - at, 1u << 26), &n, nullptr) || !n) { ok = false; break; } at += n; }
    CloseHandle(h); return ok;
}
static std::string unescape(const std::string& s) {
    std::string o;
    auto hex = [](char c) { return c >= '0' && c <= '9' ? c - '0' : (c | 32) >= 'a' && (c | 32) <= 'f' ? (c | 32) - 'a' + 10 : -1; };
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == '%' && i + 2 < s.size() && hex(s[i + 1]) >= 0 && hex(s[i + 2]) >= 0) { o += (char)(hex(s[i + 1]) * 16 + hex(s[i + 2])); i += 2; }
        else o += s[i];
    }
    return o;
}
static std::string query(const std::string& q, const std::string& key) {
    size_t i = 0;
    while (i < q.size()) {
        size_t e = q.find('&', i); if (e == std::string::npos) e = q.size();
        if (q.compare(i, key.size() + 1, key + "=") == 0) return unescape(q.substr(i + key.size() + 1, e - i - key.size() - 1));
        i = e + 1;
    }
    return "";
}
// Splits a relative path and refuses anything that could leave the output folder.
static bool safeParts(const std::string& rel, std::vector<std::wstring>& parts) {
    std::string cur; parts.clear();
    for (size_t i = 0; i <= rel.size(); i++) {
        char c = i < rel.size() ? rel[i] : '/';
        if (c == '/') {
            if (cur.empty()) { if (i == rel.size()) break; return false; }
            if (cur.back() == '.' || cur.back() == ' ') return false; // covers "." and ".."
            parts.push_back(wide(cur)); cur.clear();
        } else if ((unsigned char)c < 32 || strchr("\\:*?\"<>|", c)) return false;
        else cur += c;
    }
    return true;
}

// ------------------------------------------------------------------ folder dialog (UI thread)
static std::wstring pickFolder() {
    std::wstring res; IFileOpenDialog* d = nullptr;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&d)))) return res;
    DWORD o = 0; d->GetOptions(&o); d->SetOptions(o | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM);
    d->SetTitle(L"Where should baked files go?");
    IShellItem* it = nullptr;
    if (SUCCEEDED(d->Show(IsWindowVisible(g_wnd) ? g_wnd : nullptr)) && SUCCEEDED(d->GetResult(&it))) {
        PWSTR p = nullptr; if (SUCCEEDED(it->GetDisplayName(SIGDN_FILESYSPATH, &p))) { res = p; CoTaskMemFree(p); }
        it->Release();
    }
    d->Release(); return res;
}

// ------------------------------------------------------------------ HTTP
struct Request { std::string method, path, query, body, token, host; std::map<std::string, std::string> h; };
static bool recvAll(SOCKET s, Request& r, unsigned long long most = 2ull << 30) {
    std::string buf; char tmp[65536]; size_t head;
    while ((head = buf.find("\r\n\r\n")) == std::string::npos) {
        int n = recv(s, tmp, sizeof tmp, 0); if (n <= 0 || buf.size() > (1u << 20)) return false; buf.append(tmp, n);
    }
    size_t a = buf.find(' '), b = buf.find(' ', a + 1); if (a == std::string::npos || b == std::string::npos || b > head) return false;
    r.method = buf.substr(0, a); std::string t = buf.substr(a + 1, b - a - 1);
    size_t q = t.find('?'); r.path = t.substr(0, q); if (q != std::string::npos) r.query = t.substr(q + 1);
    unsigned long long len = 0; size_t i = buf.find("\r\n") + 2;
    while (i < head + 2) {
        size_t e = buf.find("\r\n", i), c = buf.find(':', i);
        if (c != std::string::npos && c < e) {
            std::string k = buf.substr(i, c - i); for (char& ch : k) ch = (char)tolower((unsigned char)ch);
            size_t v = c + 1; while (v < e && buf[v] == ' ') v++;
            std::string val = buf.substr(v, e - v);
            if (k == "content-length") len = strtoull(val.c_str(), nullptr, 10);
            else if (k == "x-token") r.token = val; else if (k == "host") r.host = val; else r.h[k] = val;
        }
        i = e + 2;
    }
    if (len > most) return false;
    r.body = buf.substr(head + 4); r.body.reserve((size_t)len);
    while (r.body.size() < len) { int n = recv(s, tmp, sizeof tmp, 0); if (n <= 0) return false; r.body.append(tmp, n); }
    return true;
}
static void reply(SOCKET s, int code, const char* type, const char* data, size_t n) {
    char h[256]; int k = snprintf(h, sizeof h, "HTTP/1.1 %d %s\r\nContent-Type: %s\r\nContent-Length: %zu\r\nCache-Control: no-store\r\nX-Content-Type-Options: nosniff\r\nConnection: close\r\n\r\n", code, code == 200 ? "OK" : "Error", type, n);
    send(s, h, k, 0);
    while (n) { int m = send(s, data, (int)std::min<size_t>(n, 1u << 20), 0); if (m <= 0) return; data += m; n -= m; }
}
static void reply(SOCKET s, int code, const std::string& t, const char* type = "text/plain; charset=utf-8") { reply(s, code, type, t.data(), t.size()); }

static int CALLBACK addFont(const LOGFONTW* f, const TEXTMETRICW*, DWORD type, LPARAM l) {
    if (f->lfFaceName[0] != L'@' && type != RASTER_FONTTYPE) ((std::set<std::wstring>*)l)->insert(f->lfFaceName); // browsers cannot draw old .fon fonts
    return 1;
}
static std::string installedFonts() {
    std::set<std::wstring> names; LOGFONTW q{}; q.lfCharSet = DEFAULT_CHARSET;
    HDC dc = GetDC(nullptr); EnumFontFamiliesExW(dc, &q, (FONTENUMPROCW)addFont, (LPARAM)&names, 0); ReleaseDC(nullptr, dc);
    std::string o = "["; for (const std::wstring& n : names) { if (o.size() > 1) o += ','; o += jsonStr(utf8(n)); }
    return o + "]";
}

struct Shot { std::wstring path; HANDLE done; };
#include "ai.h"
#include "aitest.h"
static void api(SOCKET s, Request& r) {
    std::string cmd = r.path.substr(5);
    std::wstring root; { std::lock_guard<std::mutex> l(g_mx); root = g_outRoot; }
    if (cmd == "info") return reply(s, 200, "{\"outRoot\":" + jsonStr(utf8(root)) + ",\"test\":" + jsonStr(utf8(g_part)) + "}", "application/json");
    if (cmd == "settings") {
        if (r.method == "POST") { writeFile(g_data + L"\\settings.json", r.body); return reply(s, 200, "ok"); }
        std::string t; readFile(g_data + L"\\settings.json", t); return reply(s, 200, t, "application/json");
    }
    if (cmd == "store") { // touch-ups and look presets: one small JSON file per name
        std::string n = query(r.query, "name"); if (n.empty() || n.size() > 20 || n.find_first_not_of("abcdefghijklmnopqrstuvwxyz") != std::string::npos) return reply(s, 400, "Bad name");
        std::wstring p = g_data + L"\\store_" + wide(n) + L".json";
        if (r.method == "POST") return writeFile(p, r.body) ? reply(s, 200, "ok") : reply(s, 500, "Could not write the settings folder");
        std::string t; readFile(p, t); return reply(s, 200, t, "application/json");
    }
    if (cmd.compare(0, 3, "ai/") == 0) return aiApi(s, r, cmd.substr(3));
    if (cmd == "fonts") return reply(s, 200, installedFonts(), "application/json");
    if (cmd == "font") { // the one font the user loaded from a file
        if (r.method == "POST") return writeFile(g_data + L"\\userfont.bin", r.body) ? reply(s, 200, "ok") : reply(s, 500, "Could not write the settings folder");
        std::string d; if (!readFile(g_data + L"\\userfont.bin", d)) return reply(s, 404, "No font");
        return reply(s, 200, d, "application/octet-stream");
    }
    if (r.method != "POST") return reply(s, 405, "POST only");
    if (cmd == "frame") { PostMessageW(g_wnd, WM_FRAME, query(r.query, "dark") == "1", (LPARAM)strtoul(query(r.query, "bg").c_str(), nullptr, 16)); return reply(s, 200, "ok"); }
    if (cmd == "pick") {
        std::wstring p; SendMessageW(g_wnd, WM_PICK, 0, (LPARAM)&p);
        if (!p.empty()) { { std::lock_guard<std::mutex> l(g_mx); g_outRoot = p; } writeFile(g_data + L"\\outdir.txt", utf8(p)); }
        return reply(s, 200, "{\"path\":" + jsonStr(utf8(p)) + "}", "application/json");
    }
    if (cmd == "write" || cmd == "open") {
        std::vector<std::wstring> parts;
        if (root.empty()) return reply(s, 400, "No output folder chosen");
        if (!safeParts(query(r.query, "path"), parts) || (cmd == "write" && parts.empty())) return reply(s, 400, "Bad path");
        std::wstring p = root;
        for (size_t i = 0; i < parts.size(); i++) { p += (p.back() == L'\\' ? L"" : L"\\") + parts[i]; if (cmd == "write" && i + 1 < parts.size()) CreateDirectoryW(p.c_str(), nullptr); }
        if (cmd == "open") { DWORD at = GetFileAttributesW(p.c_str()); if (at == INVALID_FILE_ATTRIBUTES || !(at & FILE_ATTRIBUTE_DIRECTORY)) return reply(s, 404, "Folder not found"); ShellExecuteW(nullptr, L"explore", p.c_str(), nullptr, nullptr, SW_SHOWNORMAL); return reply(s, 200, "ok"); }
        if (!writeFile(p, r.body)) return reply(s, 500, "Could not write " + utf8(p) + " (error " + std::to_string(GetLastError()) + ")");
        return reply(s, 200, "ok");
    }
    if (g_test && cmd == "test/shot") {
        std::vector<std::wstring> parts; if (!safeParts(query(r.query, "name"), parts) || parts.size() != 1) return reply(s, 400, "Bad name");
        Shot j{L"test_results\\" + parts[0] + L".png", CreateEventW(nullptr, TRUE, FALSE, nullptr)};
        PostMessageW(g_wnd, WM_SHOT, 0, (LPARAM)&j); WaitForSingleObject(j.done, INFINITE); CloseHandle(j.done); return reply(s, 200, "ok");
    }
    if (g_test && aiTest(s, r, cmd)) return;
    if (g_test && cmd == "test/done") {
        writeFile(report(), r.body); reply(s, 200, "ok");
        g_exit = query(r.query, "fails") == "0" ? 0 : 1; PostMessageW(g_wnd, WM_DONE, 0, 0); return;
    }
    reply(s, 404, "Unknown command");
}
static void serve(SOCKET s) {
    Request r;
    if (recvAll(s, r)) {
        // the Host check stops DNS rebinding; the token stops other web pages and programs that only guess the port
        if (r.host != g_host) reply(s, 403, "Forbidden");
        else if (r.path.compare(0, 5, "/api/") == 0) { if (r.token != g_token) reply(s, 403, "Forbidden"); else api(s, r); }
        else if (g_test && r.path.compare(0, 10, "/test/llm/") == 0) fakeModel(s, r);
        else if (g_test && r.path.compare(0, 6, "/test/") == 0) {
            std::vector<std::wstring> parts; std::string d;
            if (safeParts(r.path.substr(6), parts) && parts.size() == 1 && readFile(parts[0] == L"weapon.glb" ? L"..\\re\\models\\hydraulic_spreader_etx_1.glb" : L"..\\experiments\\uploads\\" + parts[0], d)) reply(s, 200, d, "application/octet-stream");
            else reply(s, 404, "Not found");
        } else {
            const EmbeddedFile* f = nullptr; std::string p = r.path == "/" ? "/index.html" : r.path;
            for (const EmbeddedFile& e : FILES) if (p == e.path) f = &e;
            HRSRC h = f ? FindResourceW(nullptr, MAKEINTRESOURCEW(f->id), MAKEINTRESOURCEW(10)) : nullptr;
            if (h) reply(s, 200, f->type, (const char*)LockResource(LoadResource(nullptr, h)), SizeofResource(nullptr, h));
            else reply(s, 404, "Not found");
        }
    }
    shutdown(s, SD_SEND); char t[256]; while (recv(s, t, sizeof t, 0) > 0) {} closesocket(s);
}
static bool startServer(std::wstring& url) {
    WSADATA w; if (WSAStartup(MAKEWORD(2, 2), &w)) return false;
    SOCKET l = socket(AF_INET, SOCK_STREAM, 0); sockaddr_in a{}; a.sin_family = AF_INET; a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    int n = sizeof a;
    if (l == INVALID_SOCKET || bind(l, (sockaddr*)&a, n) || listen(l, SOMAXCONN) || getsockname(l, (sockaddr*)&a, &n)) return false;
    unsigned char rnd[16]; if (BCryptGenRandom(nullptr, rnd, sizeof rnd, BCRYPT_USE_SYSTEM_PREFERRED_RNG) < 0) return false;
    for (unsigned char c : rnd) { char h[3]; snprintf(h, 3, "%02x", c); g_token += h; }
    g_host = "127.0.0.1:" + std::to_string(ntohs(a.sin_port));
    url = wide("http://" + g_host + "/?k=" + g_token);
    std::thread([l] { for (;;) { SOCKET s = accept(l, nullptr, nullptr); if (s != INVALID_SOCKET) std::thread(serve, s).detach(); else Sleep(10); } }).detach();
    return true;
}

// ------------------------------------------------------------------ fallback without WebView2: Edge in app mode
static void openInEdge(const std::wstring& url) {
    ShowWindow(g_wnd, SW_HIDE);
    wchar_t exe[MAX_PATH]; DWORD n = sizeof exe;
    if (RegGetValueW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\App Paths\\msedge.exe", nullptr, RRF_RT_REG_SZ, nullptr, exe, &n) == ERROR_SUCCESS) {
        std::wstring cmd = std::wstring(L"\"") + exe + L"\" --app=\"" + url + L"\" --no-first-run --window-size=1440,900 --user-data-dir=\"" + g_data + L"\\edge\"";
        STARTUPINFOW si{sizeof si}; PROCESS_INFORMATION pi{};
        if (CreateProcessW(nullptr, &cmd[0], nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) {
            CloseHandle(pi.hThread); HANDLE h = pi.hProcess;
            std::thread([h] { WaitForSingleObject(h, INFINITE); PostMessageW(g_wnd, WM_DONE, 0, 0); }).detach(); return;
        }
    }
    ShellExecuteW(nullptr, L"open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    MessageBoxW(nullptr, L"gg3d22d is open in your browser.\n\nKeep this message open while you work. Press OK to quit.", L"gg3d22d", MB_OK);
    PostMessageW(g_wnd, WM_DONE, 0, 0);
}

static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_SIZE: if (w != SIZE_MINIMIZED) g_web.resize(h); return 0;
    case WM_MOVE: g_web.moved(); return 0;
    case WM_SETFOCUS: g_web.focus(); return 0;
    case WM_ERASEBKGND: { RECT r; GetClientRect(h, &r); HBRUSH b = CreateSolidBrush(g_bg); FillRect((HDC)w, &r, b); DeleteObject(b); return 1; }
    case WM_DPICHANGED: { RECT* r = (RECT*)l; SetWindowPos(h, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE); return 0; }
    case WM_GETMINMAXINFO: ((MINMAXINFO*)l)->ptMinTrackSize = {980, 600}; return 0;
    case WM_FRAME: { // follow the theme: dark or light title bar (attribute 20), and the color shown while resizing
        g_bg = RGB((l >> 16) & 255, (l >> 8) & 255, l & 255); BOOL dark = w != 0;
        DwmSetWindowAttribute(h, 20, &dark, sizeof dark);
        { DWORD square = 1; DwmSetWindowAttribute(h, 33, &square, sizeof square); } // Windows 11: no rounded window corners
        SetWindowPos(h, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED); return 0;
    }
    case WM_PICK: *(std::wstring*)l = pickFolder(); return 0;
    case WM_SHOT: { Shot* j = (Shot*)l; HANDLE e = j->done; g_web.capture(j->path, [e] { SetEvent(e); }); return 0; }
    case WM_TIMER: g_exit = 3; writeFile(report(), "FAIL  timed out\n"); DestroyWindow(h); return 0;
    case WM_DONE: DestroyWindow(h); return 0;
    case WM_DESTROY: g_web.close(); PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR cmd, int show) {
    if (const wchar_t* t = wcsstr(cmd, L"--selftest=")) { for (t += 11; *t >= L'a' && *t <= L'z'; t++) g_part += *t; g_test = true; }
    typedef BOOL(WINAPI * SetDpi)(HANDLE);
    if (SetDpi f = (SetDpi)(void*)GetProcAddress(GetModuleHandleW(L"user32.dll"), "SetProcessDpiAwarenessContext")) f((HANDLE)-4);
    if (FAILED(OleInitialize(nullptr))) return 2;
    if (g_test) { // everything stays inside the project folder
        wchar_t d[MAX_PATH]; GetCurrentDirectoryW(MAX_PATH, d); g_data = std::wstring(d) + L"\\obj\\test_data_" + g_part; g_outRoot = std::wstring(d) + L"\\obj\\test_bake";
        CreateDirectoryW(L"obj", nullptr); CreateDirectoryW(L"test_results", nullptr); CreateDirectoryW(g_outRoot.c_str(), nullptr);
    } else {
        PWSTR p = nullptr; SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &p); g_data = std::wstring(p ? p : L".") + L"\\gg3d22d"; CoTaskMemFree(p);
        std::string o; if (readFile(g_data + L"\\outdir.txt", o)) { std::wstring d = wide(o); if (!d.empty() && PathIsDirectoryW(d.c_str())) g_outRoot = d; }
    }
    CreateDirectoryW(g_data.c_str(), nullptr);
    if (wcsstr(cmd, L"--mcp")) return runBridge(); // started by an AI program; no window of its own
    aiLoad(); if (g_test) { g_aiOn = false; aiSave(); }

    std::wstring url;
    if (!startServer(url)) { if (!g_test) MessageBoxW(nullptr, L"Could not start the local server.", L"gg3d22d", MB_ICONERROR); return 2; }
    if (g_aiOn) aiStart();
    WNDCLASSW wc{}; wc.lpfnWndProc = proc; wc.hInstance = inst; wc.hCursor = LoadCursorW(nullptr, IDC_ARROW); wc.lpszClassName = L"gg3d22d"; wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1));
    RegisterClassW(&wc);
    if (g_test) { // parked off screen and never activated
        g_wnd = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"gg3d22d", L"gg3d22d self test", WS_POPUP, -20000, -20000, 1440, 900, nullptr, nullptr, inst, nullptr);
        ShowWindow(g_wnd, SW_SHOWNOACTIVATE); SetTimer(g_wnd, 1, 60000, nullptr);
    } else {
        RECT wa; SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
        int W = std::min<int>(1500, wa.right - wa.left - 40), H = std::min<int>(960, wa.bottom - wa.top - 40);
        g_wnd = CreateWindowExW(0, L"gg3d22d", L"gg3d22d", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, (wa.left + wa.right - W) / 2, (wa.top + wa.bottom - H) / 2, W, H, nullptr, nullptr, inst, nullptr);
        ShowWindow(g_wnd, show);
    }
    auto failed = [url](const std::string& why) {
        if (g_test) { writeFile(report(), "FAIL  " + why + "\n"); g_exit = 2; PostMessageW(g_wnd, WM_DONE, 0, 0); }
        else openInEdge(url);
    };
    g_web.open(g_wnd, g_data + L"\\webview", url, failed);
    MSG m; while (GetMessageW(&m, nullptr, 0, 0) > 0) { TranslateMessage(&m); DispatchMessageW(&m); }
    aiStop();
    ExitProcess(g_exit);
}
