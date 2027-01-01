// The few pieces of Win32 that ggcrop is written against, on Linux: files, clocks, one window and its messages.
// Everything above this knows only one system.
#pragma once
#include <algorithm>
#include <atomic>
#include <cerrno>
#include <climits>
#include <clocale>
#include <cmath>
#include <csignal>
#include <cstdio>
#include <cwchar>
#include <cwctype>
#include <mutex>
#include <sys/ioctl.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <time.h>
#include "x11.h"

typedef int BOOL, LONG, HRESULT;
typedef uint32_t DWORD, UINT, UINT32;
typedef uint16_t WORD;
typedef uint8_t BYTE;
typedef uint64_t ULONGLONG;
typedef int64_t LONGLONG;
typedef intptr_t LONG_PTR, LPARAM, LRESULT;
typedef uintptr_t WPARAM, UINT_PTR;
typedef void* HANDLE, * HINSTANCE, * HICON, * HCURSOR;
typedef wchar_t* PWSTR, * LPWSTR;
typedef const wchar_t* LPCWSTR;
struct RECT { LONG left, top, right, bottom; };
struct POINT { LONG x, y; };
union LARGE_INTEGER { LONGLONG QuadPart; };

#define WINAPI
#define CALLBACK
#define TRUE 1
#define FALSE 0
#define MAX_PATH 4096
#define LOWORD(v) ((WORD)((uintptr_t)(v) & 0xffff))
#define HIWORD(v) ((WORD)((uintptr_t)(v) >> 16 & 0xffff))
#define GET_X_LPARAM(l) ((int)(short)LOWORD(l))
#define GET_Y_LPARAM(l) ((int)(short)HIWORD(l))
#define GET_WHEEL_DELTA_WPARAM(w) ((short)HIWORD(w))
#define MAKELPARAM(a, b) ((LPARAM)(uint32_t)((uint16_t)(a) | (uint32_t)(uint16_t)(b) << 16))
#define MAKEWPARAM(a, b) ((WPARAM)MAKELPARAM(a, b))
#define INVALID_HANDLE_VALUE ((HANDLE)(intptr_t)-1)

// ---------------------------------------------------------------- text

// File names are bytes here. Those that are no UTF-8 go through as 0xDC80 to 0xDCFF
inline std::string narrow(const std::wstring& s) {
    std::string r;
    for (wchar_t w : s) {
        uint32_t c = (uint32_t)w;
        if (c < 0x80) r += (char)c;
        else if (c >= 0xDC80 && c <= 0xDCFF) r += (char)(c - 0xDC00);
        else if (c < 0x800) { r += (char)(0xC0 | c >> 6); r += (char)(0x80 | (c & 63)); }
        else if (c < 0x10000) { r += (char)(0xE0 | c >> 12); r += (char)(0x80 | (c >> 6 & 63)); r += (char)(0x80 | (c & 63)); }
        else { r += (char)(0xF0 | c >> 18); r += (char)(0x80 | (c >> 12 & 63)); r += (char)(0x80 | (c >> 6 & 63)); r += (char)(0x80 | (c & 63)); }
    }
    return r;
}
inline std::wstring widen(const std::string& s) {
    std::wstring r;
    for (size_t i = 0; i < s.size();) {
        uint8_t c = (uint8_t)s[i];
        int more = c < 0x80 ? 0 : c >= 0xC2 && c < 0xE0 ? 1 : c >= 0xE0 && c < 0xF0 ? 2 : c >= 0xF0 && c < 0xF5 ? 3 : -1;
        uint32_t v = more > 0 ? c & (0x3f >> more) : c;
        bool ok = more >= 0 && i + more < s.size();
        for (int k = 1; ok && k <= more; k++) {
            ok = ((uint8_t)s[i + k] & 0xC0) == 0x80;
            v = v << 6 | ((uint8_t)s[i + k] & 63);
        }
        r += (wchar_t)(ok ? v : 0xDC00 + c);
        i += ok ? more + 1 : 1;
    }
    return r;
}
inline bool& backslashPaths() { static bool on = false; return on; }        // the self test writes its paths the Windows way
inline std::string pathOf(LPCWSTR w) {
    std::string s = narrow(w);
    if (backslashPaths()) std::replace(s.begin(), s.end(), '\\', '/');
    return s;
}

// by name the way people sort: numbers by their value, upper and lower case the same
enum { LINGUISTIC_IGNORECASE = 0x10, SORT_DIGITSASNUMBERS = 8, CSTR_LESS_THAN = 1, CSTR_EQUAL, CSTR_GREATER_THAN };
#define LOCALE_NAME_USER_DEFAULT 0
inline int CompareStringEx(LPCWSTR, DWORD, LPCWSTR a, int, LPCWSTR b, int, void*, void*, LPARAM) {
    auto digit = [](wchar_t c) { return c >= L'0' && c <= L'9'; };
    while (*a && *b) {
        if (digit(*a) && digit(*b)) {
            while (*a == L'0') a++;
            while (*b == L'0') b++;
            size_t n = 0, m = 0;
            while (digit(a[n])) n++;
            while (digit(b[m])) m++;
            int d = n != m ? (n < m ? -1 : 1) : wcsncmp(a, b, n);
            if (d) return d < 0 ? CSTR_LESS_THAN : CSTR_GREATER_THAN;
            a += n;
            b += m;
            continue;
        }
        wint_t x = towlower(*a++), y = towlower(*b++);
        if (x != y) return x < y ? CSTR_LESS_THAN : CSTR_GREATER_THAN;
    }
    return *a ? CSTR_GREATER_THAN : *b ? CSTR_LESS_THAN : CSTR_EQUAL;
}

// ---------------------------------------------------------------- files

enum : DWORD { GENERIC_READ = 1, GENERIC_WRITE = 2, FILE_SHARE_READ = 1, FILE_SHARE_WRITE = 2, FILE_SHARE_DELETE = 4, OPEN_EXISTING = 3, CREATE_ALWAYS = 2, FILE_ATTRIBUTE_NORMAL = 128, INVALID_FILE_ATTRIBUTES = ~0u, MOVEFILE_COPY_ALLOWED = 2 };
struct OVERLAPPED { DWORD Offset, OffsetHigh; };

inline HANDLE CreateFileW(LPCWSTR path, DWORD access, DWORD, void*, DWORD, DWORD, HANDLE) {
    int flags = access == GENERIC_READ ? O_RDONLY : O_WRONLY | O_CREAT | O_TRUNC;
    return (HANDLE)(intptr_t)open(pathOf(path).c_str(), flags | O_CLOEXEC, 0666);
}
inline BOOL CloseHandle(HANDLE h) { return close((int)(intptr_t)h) == 0; }
inline BOOL GetFileSizeEx(HANDLE h, LARGE_INTEGER* n) { struct stat s; n->QuadPart = fstat((int)(intptr_t)h, &s) || !S_ISREG(s.st_mode) ? 0 : s.st_size; return TRUE; }
inline BOOL ReadFile(HANDLE h, void* d, DWORD n, DWORD* got, OVERLAPPED* o) {
    ssize_t k;
    do k = pread((int)(intptr_t)h, d, n, (off_t)((uint64_t)o->OffsetHigh << 32 | o->Offset)); while (k < 0 && errno == EINTR);
    *got = k < 0 ? 0 : (DWORD)k;
    return k >= 0;
}
inline BOOL WriteFile(HANDLE h, const void* d, DWORD n, DWORD* wrote, void*) {
    *wrote = 0;
    while (*wrote < n) {
        ssize_t k = write((int)(intptr_t)h, (const char*)d + *wrote, n - *wrote);
        if (k < 0 && errno == EINTR) continue;
        if (k <= 0) return FALSE;
        *wrote += (DWORD)k;
    }
    return TRUE;
}
inline BOOL DeleteFileW(LPCWSTR path) { return unlink(pathOf(path).c_str()) == 0; }
inline DWORD GetFileAttributesW(LPCWSTR path) { struct stat s; return lstat(pathOf(path).c_str(), &s) ? INVALID_FILE_ATTRIBUTES : FILE_ATTRIBUTE_NORMAL; }
inline BOOL CreateDirectoryW(LPCWSTR path, void*) { return mkdir(pathOf(path).c_str(), 0777) == 0; }
inline FILE* _wfopen(LPCWSTR path, LPCWSTR mode) { return fopen(pathOf(path).c_str(), narrow(mode).c_str()); }

// never replaces a file that is there
inline BOOL MoveFileExW(LPCWSTR a, LPCWSTR b, DWORD flags) {
    std::string from = pathOf(a), to = pathOf(b);
#ifdef SYS_renameat2
    if (!syscall(SYS_renameat2, AT_FDCWD, from.c_str(), AT_FDCWD, to.c_str(), 1)) return TRUE;
    if (errno == EEXIST) return FALSE;
#endif
    if (!link(from.c_str(), to.c_str())) { unlink(from.c_str()); return TRUE; }
    if (errno == EEXIST) return FALSE;
    if (errno != EXDEV) {               // a file system without links
        struct stat s;
        if (!lstat(to.c_str(), &s)) return FALSE;
        if (!rename(from.c_str(), to.c_str())) return TRUE;
    }
    if (errno != EXDEV || !(flags & MOVEFILE_COPY_ALLOWED)) return FALSE;
    int in = open(from.c_str(), O_RDONLY | O_CLOEXEC), out = open(to.c_str(), O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0666);
    std::vector<char> buf(1 << 20);
    ssize_t n = -1;
    if (in >= 0 && out >= 0) while ((n = read(in, buf.data(), buf.size())) > 0) {
        DWORD wrote;
        if (!WriteFile((HANDLE)(intptr_t)out, buf.data(), (DWORD)n, &wrote, 0)) { n = -1; break; }
    }
    if (in >= 0) close(in);
    if (out >= 0 && close(out)) n = -1;
    if (n < 0) { if (out >= 0) unlink(to.c_str()); return FALSE; }
    unlink(from.c_str());
    return TRUE;
}
// /tmp often lives in memory, exports can be bigger than that
inline DWORD GetTempPathW(DWORD, wchar_t* dir) {
    const char* own = getenv("TMPDIR");
    std::wstring s = widen(own && *own ? own : !access("/var/tmp", W_OK) ? "/var/tmp" : "/tmp");
    if (s.size() + 2 > MAX_PATH) s = L"/tmp";
    wcscpy(dir, (s + L"/").c_str());
    return (DWORD)s.size() + 1;
}
inline UINT GetTempFileNameW(LPCWSTR dir, LPCWSTR prefix, UINT, wchar_t* name) {
    std::string s = pathOf(dir) + narrow(prefix) + "XXXXXX";
    int f = mkstemp(&s[0]);
    if (f < 0 || s.size() >= MAX_PATH) return 0;
    close(f);
    wcscpy(name, widen(s).c_str());
    return 1;
}

// ---------------------------------------------------------------- time and threads

inline int64_t nanoseconds() { timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1000000000ll + t.tv_nsec; }
inline BOOL QueryPerformanceCounter(LARGE_INTEGER* t) { t->QuadPart = nanoseconds(); return TRUE; }
inline BOOL QueryPerformanceFrequency(LARGE_INTEGER* f) { f->QuadPart = 1000000000; return TRUE; }
inline ULONGLONG GetTickCount64() { return (ULONGLONG)(nanoseconds() / 1000000); }
inline void Sleep(DWORD ms) { usleep(ms * 1000); }
inline void timeBeginPeriod(UINT) {}
inline void timeEndPeriod(UINT) {}
inline int MulDiv(int a, int b, int c) { return c ? (int)llround((double)a * b / c) : -1; }

enum { COINIT_MULTITHREADED = 0, THREAD_PRIORITY_BELOW_NORMAL = -1 };
inline HRESULT CoInitializeEx(void*, DWORD) { return 0; }
inline void CoUninitialize() {}
inline HANDLE GetCurrentThread() { return 0; }
// programs that this thread starts get it too
inline BOOL SetThreadPriority(HANDLE, int) { return setpriority(PRIO_PROCESS, (id_t)syscall(SYS_gettid), 5) == 0; }

// ---------------------------------------------------------------- messages

enum : UINT {
    WM_DESTROY = 0x02, WM_SIZE = 0x05, WM_KILLFOCUS = 0x08, WM_PAINT = 0x0F, WM_CLOSE = 0x10, WM_ERASEBKGND = 0x14, WM_SETCURSOR = 0x20, WM_GETMINMAXINFO = 0x24, WM_NCCREATE = 0x81,
    WM_KEYDOWN = 0x100, WM_CHAR = 0x102, WM_TIMER = 0x113, WM_MOUSEMOVE = 0x200, WM_LBUTTONDOWN, WM_LBUTTONUP, WM_MBUTTONDOWN = 0x207, WM_MBUTTONUP, WM_MOUSEWHEEL = 0x20A,
    WM_CAPTURECHANGED = 0x215, WM_DROPFILES = 0x233, WM_MOUSELEAVE = 0x2A3, WM_DPICHANGED = 0x2E0, WM_APP = 0x8000
};
enum { VK_RETURN = 13, VK_SHIFT = 16, VK_CONTROL = 17, VK_ESCAPE = 27, VK_SPACE = 32, VK_END = 35, VK_HOME, VK_LEFT, VK_RIGHT = 39, VK_DELETE = 46 };
enum { MK_CONTROL = 8, SIZE_MINIMIZED = 1, HTCLIENT = 1, GWLP_USERDATA = -21, PM_REMOVE = 1, LOGPIXELSX = 88, IMAGE_ICON = 1, SM_CXICON = 11, SM_CXSMICON = 49, SW_SHOWDEFAULT = 10, SRCCOPY = 0, TME_LEAVE = 2 };
enum { SWP_NOMOVE = 2, SWP_NOZORDER = 4, SWP_NOACTIVATE = 16, WS_OVERLAPPEDWINDOW = 0, WS_EX_ACCEPTFILES = 16, CW_USEDEFAULT = 0 };
#define IDC_ARROW ((LPCWSTR)32512)
#define IDC_IBEAM ((LPCWSTR)32513)
#define MAKEINTRESOURCEW(i) ((LPCWSTR)(uintptr_t)(i))

struct Bitmap { uint32_t* px; int w, h; };          // what is drawn into
typedef Bitmap* HDC;
struct Window;
typedef Window* HWND;
typedef LRESULT (*WNDPROC)(HWND, UINT, WPARAM, LPARAM);
struct MSG { HWND hwnd; UINT message; WPARAM wParam; LPARAM lParam; };
struct PAINTSTRUCT { HDC hdc; };
struct MINMAXINFO { POINT ptMinTrackSize; };
struct CREATESTRUCTW { void* lpCreateParams; };
struct TRACKMOUSEEVENT { DWORD cbSize, dwFlags; HWND hwndTrack; DWORD dwHoverTime; };
struct WNDCLASSEXW { UINT cbSize, style; WNDPROC lpfnWndProc; HINSTANCE hInstance; HICON hIcon, hIconSm; HCURSOR hCursor; LPCWSTR lpszClassName; };
struct Drop { std::vector<std::wstring> files; POINT at; };
typedef Drop* HDROP;

static const uint32_t kIconPixels[] = {
#include "icon.inc"
};

// The one window there is. Without a display it still takes messages, that is how the self test uses it
struct Window {
    X11 x;
    bool lookedForDisplay = false, input = true;    // input: off while a dialog is open
    WNDPROC proc = 0;
    LONG_PTR user = 0;
    int w = 0, h = 0, state = 0;                    // state: Shift, Ctrl and so on, as in the last event
    POINT mouse = {};
    bool beam = false, quit = false;
    std::atomic<bool> dirty{ false };
    int64_t period = 0, nextTick = 0;               // of the timer
    uint32_t dropFrom = 0;
    int dropX = 0, dropY = 0;

    std::mutex mu;
    std::deque<MSG> queue;
    int wake[2] = { -1, -1 };                       // a pipe that ends the waiting

    Window() { if (pipe2(wake, O_CLOEXEC | O_NONBLOCK)) wake[0] = wake[1] = -1; }

    X11& display() {
        if (!lookedForDisplay) x.connect();
        lookedForDisplay = true;
        return x;
    }
    void post(UINT m, WPARAM wp = 0, LPARAM lp = 0) {
        std::lock_guard<std::mutex> l(mu);
        if (m == WM_MOUSEMOVE && !queue.empty() && queue.back().message == m) queue.pop_back();
        queue.push_back({ this, m, wp, lp });
        if (write(wake[1], "", 1) < 0) {}           // full is fine too
    }
    bool next(MSG& m, bool wait) {
        for (;;) {
            while (x.pending()) {
                X11::Packet p;
                if (x.next(p)) take(p);
                else { x.close(); post(WM_CLOSE); }
            }
            {
                std::lock_guard<std::mutex> l(mu);
                if (!queue.empty()) { m = queue.front(); queue.pop_front(); return true; }
            }
            if (quit) return false;
            int64_t now = nanoseconds();
            if (dirty.exchange(false)) { m = { this, WM_PAINT, 0, 0 }; return true; }
            if (period && now >= nextTick) { nextTick = now + period; m = { this, WM_TIMER, 1, 0 }; return true; }
            if (!wait) return false;
            pollfd f[2] = { { wake[0], POLLIN, 0 }, { x.fd, POLLIN, 0 } };
            poll(f, 2, period ? (int)((nextTick - now) / 1000000) + 1 : -1);
            char drop[64];
            while (read(wake[0], drop, sizeof drop) > 0) {}
        }
    }

private:
    void take(const X11::Packet& p) {
        LPARAM at = MAKELPARAM(p.i16(24), p.i16(26));
        switch (p.type()) {
        case 2: state = p.u16(28); if (input) key(p.h[1]); break;
        case 3: state = p.u16(28); break;
        case 4: case 5: state = p.u16(28); button(p.h[1], p.type() == 4, at); break;
        case 6: case 7:
            state = p.u16(28);
            mouse = { p.i16(24), p.i16(26) };
            if (!input) break;
            post(WM_SETCURSOR, 0, HTCLIENT);
            post(WM_MOUSEMOVE, 0, at);
            break;
        case 8: post(WM_MOUSELEAVE); break;
        case 10: post(WM_KILLFOCUS); break;
        case 12: dirty = true; break;
        case 22:
            if (p.u16(20) == w && p.u16(22) == h) break;
            w = p.u16(20);
            h = p.u16(22);
            post(WM_SIZE, 0, MAKELPARAM(w, h));
            break;
        case 31: takeDrop(p.u32(20)); break;
        case 33: message(p); break;
        case 34: x.readKeys(); break;
        }
    }
    void button(int b, bool down, LPARAM at) {
        mouse = { GET_X_LPARAM(at), GET_Y_LPARAM(at) };
        if (!input && down) return;
        if (b == 1) post(down ? WM_LBUTTONDOWN : WM_LBUTTONUP, 0, at);
        if (b == 2) post(down ? WM_MBUTTONDOWN : WM_MBUTTONUP, 0, at);
        if (down && (b == 4 || b == 5)) post(WM_MOUSEWHEEL, MAKEWPARAM(state & 4 ? MK_CONTROL : 0, b == 4 ? 120 : -120), at);
    }
    void key(int code) {
        static const struct { uint32_t sym; int vk; } kKeys[] = {
            { 0xff51, VK_LEFT }, { 0xff53, VK_RIGHT }, { 0xff50, VK_HOME }, { 0xff57, VK_END }, { 0xff0d, VK_RETURN }, { 0xff8d, VK_RETURN }, { 0xff1b, VK_ESCAPE }, { 0xffff, VK_DELETE },
            { 0xff96, VK_LEFT }, { 0xff98, VK_RIGHT }, { 0xff95, VK_HOME }, { 0xff9c, VK_END }, { 0xff9f, VK_DELETE }, { 0x20, VK_SPACE } };
        bool numLock = state & 0x10, shift = state & 1;
        uint32_t s = x.latin(code, state), pad = x.keysym(code, state, 1);
        bool digitPad = numLock && !shift && pad >= 0xffaa && pad <= 0xffb9;       // the number keys next to the arrows
        if (!digitPad) {
            for (auto& k : kKeys) if (k.sym == s) post(WM_KEYDOWN, k.vk);
            if (s >= 'a' && s <= 'z') post(WM_KEYDOWN, s - 32);
        }
        if (state & (4 | 8)) return;                // Ctrl and Alt: no text
        uint32_t c = digitPad ? pad : x.keysym(code, state, shift);
        if (c >= 0xffb0 && c <= 0xffb9) c = '0' + c - 0xffb0;
        if (c == 0xffae || c == 0xffac) c = '.';
        if (c == 0xff08) c = '\b';
        if (c == '\b' || (c >= 0x20 && c < 0x7f)) post(WM_CHAR, c);
    }

    void message(const X11::Packet& p) {
        uint32_t type = p.u32(8), from = p.u32(12);
        if (type == x.protocols && from == x.deleteWindow) { if (input) post(WM_CLOSE); }
        else if (type == x.dndPosition) {
            dropX = (int)(p.u32(20) >> 16);
            dropY = (int)(p.u32(20) & 0xffff);
            x.tell(from, x.dndStatus, { x.window, 3, 0, 0, x.dndCopy });
        }
        else if (type == x.dndDrop) { dropFrom = from; x.askForDrop(p.u32(20)); }
    }
    static int hex(char c) { return c >= '0' && c <= '9' ? c - '0' : (c | 32) >= 'a' && (c | 32) <= 'f' ? (c | 32) - 'a' + 10 : -1; }
    void takeDrop(uint32_t property) {
        std::string list = property ? x.read(x.window, property) : "";
        x.tell(dropFrom, x.dndFinished, { x.window, !list.empty(), list.empty() ? 0 : x.dndCopy, 0, 0 });
        Drop* d = new Drop;
        x.translate(dropX, dropY);
        d->at = { dropX, dropY };
        for (size_t at = 0, end; at < list.size(); at = end + 1) {
            end = std::min(list.find('\n', at), list.size());
            std::string line = list.substr(at, end - at), path;
            if (line.compare(0, 7, "file://")) continue;
            size_t slash = line.find('/', 7);       // in front of it may be the name of this computer
            while (!line.empty() && line.back() == '\r') line.pop_back();
            for (size_t i = slash; i < line.size(); i++) {
                bool coded = line[i] == '%' && i + 2 < line.size() && hex(line[i + 1]) >= 0 && hex(line[i + 2]) >= 0;
                path += coded ? (char)(hex(line[i + 1]) << 4 | hex(line[i + 2])) : line[i];
                if (coded) i += 2;
            }
            if (!path.empty()) d->files.push_back(widen(path));
        }
        if (d->files.empty()) delete d; else post(WM_DROPFILES, (WPARAM)d);
    }
};
inline Window& theWindow() { static Window& w = *new Window; return w; }

inline LRESULT SendMessageW(HWND w, UINT m, WPARAM wp, LPARAM lp) { return w->proc(w, m, wp, lp); }
inline BOOL PostMessageW(HWND w, UINT m, WPARAM wp, LPARAM lp) { w->post(m, wp, lp); return TRUE; }
inline BOOL GetMessageW(MSG* m, HWND, UINT, UINT) { return theWindow().next(*m, true); }
inline BOOL PeekMessageW(MSG* m, HWND, UINT, UINT, UINT) { return theWindow().next(*m, false); }
inline BOOL TranslateMessage(const MSG*) { return FALSE; }
inline LRESULT DispatchMessageW(const MSG* m) { return SendMessageW(m->hwnd, m->message, m->wParam, m->lParam); }
inline void PostQuitMessage(int) { theWindow().quit = true; }
inline BOOL DestroyWindow(HWND w) { SendMessageW(w, WM_DESTROY, 0, 0); w->x.close(); return TRUE; }
inline LRESULT DefWindowProcW(HWND w, UINT m, WPARAM, LPARAM) { if (m == WM_CLOSE) DestroyWindow(w); return m == WM_NCCREATE; }

// ---------------------------------------------------------------- the window

inline HINSTANCE GetModuleHandleW(LPCWSTR) { return 0; }
inline HANDLE LoadImageW(HINSTANCE, LPCWSTR, UINT, int, int, UINT) { return 0; }
inline int GetSystemMetrics(int) { return 0; }
inline void RegisterClassExW(const WNDCLASSEXW* c) { theWindow().proc = c->lpfnWndProc; }
inline HDC GetDC(HWND) { return 0; }
inline int ReleaseDC(HWND, HDC) { return 1; }
inline int GetDeviceCaps(HDC, int) { return theWindow().display().scale * 96; }
inline BOOL AdjustWindowRect(RECT*, DWORD, BOOL) { return TRUE; }
inline LONG_PTR GetWindowLongPtrW(HWND w, int) { return w->user; }
inline LONG_PTR SetWindowLongPtrW(HWND w, int, LONG_PTR v) { std::swap(w->user, v); return v; }
// only a window that takes dropped files goes on the screen, the self test's does not
inline HWND CreateWindowExW(DWORD ex, LPCWSTR, LPCWSTR title, DWORD, int, int, int w, int h, HWND, void*, HINSTANCE, void* param) {
    Window& win = theWindow();
    bool visible = ex & WS_EX_ACCEPTFILES;
    if (visible && !win.display().on()) { fputs("ggcrop: there is no X display to open a window on (DISPLAY). On Wayland this needs XWayland.\n", stderr); return 0; }
    win.w = w;
    win.h = h;
    CREATESTRUCTW c = { param };
    MINMAXINFO least = {};
    SendMessageW(&win, WM_NCCREATE, 0, (LPARAM)&c);
    SendMessageW(&win, WM_GETMINMAXINFO, 0, (LPARAM)&least);
    if (!visible) return &win;
    win.x.create(w, h, least.ptMinTrackSize.x, least.ptMinTrackSize.y, std::vector<uint32_t>(std::begin(kIconPixels), std::end(kIconPixels)));
    win.x.title(narrow(title));
    return &win;
}
inline BOOL ShowWindow(HWND w, int) { w->x.show(); return TRUE; }
inline BOOL SetWindowTextW(HWND w, LPCWSTR s) { if (w->x.on()) w->x.title(narrow(s)); return TRUE; }
inline BOOL GetClientRect(HWND w, RECT* r) { *r = { 0, 0, w->w, w->h }; return TRUE; }
inline BOOL SetWindowPos(HWND w, HWND, int, int, int cx, int cy, UINT) {
    if (w->x.on()) { w->x.resize(cx, cy); return TRUE; }
    w->w = cx;
    w->h = cy;
    SendMessageW(w, WM_SIZE, 0, MAKELPARAM(cx, cy));
    return TRUE;
}
inline BOOL InvalidateRect(HWND w, const RECT*, BOOL) { w->dirty = true; return TRUE; }
inline HDC BeginPaint(HWND, PAINTSTRUCT* p) { return p->hdc = 0; }
inline BOOL EndPaint(HWND, const PAINTSTRUCT*) { return TRUE; }
inline BOOL BitBlt(HDC, int, int, int, int, HDC from, int, int, DWORD) {
    Window& w = theWindow();
    if (w.x.on() && w.x.window) w.x.draw(from->px, from->w, from->h);
    return TRUE;
}
inline UINT_PTR SetTimer(HWND w, UINT_PTR id, UINT ms, void*) { w->period = ms * 1000000ll; w->nextTick = nanoseconds() + w->period; return id; }
inline BOOL KillTimer(HWND w, UINT_PTR) { w->period = 0; return TRUE; }

// a pressed button keeps the mouse by itself here
inline HWND SetCapture(HWND) { return 0; }
inline BOOL ReleaseCapture() { return TRUE; }
inline BOOL TrackMouseEvent(TRACKMOUSEEVENT*) { return TRUE; }
inline short GetKeyState(int vk) { return theWindow().state & (vk == VK_SHIFT ? 1 : vk == VK_CONTROL ? 4 : 0) ? -1 : 0; }
// everything is counted from the corner of the window
inline BOOL GetCursorPos(POINT* p) { *p = theWindow().mouse; return TRUE; }
inline BOOL ScreenToClient(HWND, POINT*) { return TRUE; }
inline BOOL ClientToScreen(HWND, POINT*) { return TRUE; }
inline HCURSOR LoadCursorW(HINSTANCE, LPCWSTR id) { return (HCURSOR)id; }
inline HCURSOR SetCursor(HCURSOR c) {
    Window& w = theWindow();
    bool beam = c == (HCURSOR)IDC_IBEAM;
    if (beam != w.beam && w.x.on()) w.x.cursor(beam);
    w.beam = beam;
    return 0;
}

inline UINT DragQueryFileW(HDROP d, UINT i, wchar_t* to, UINT room) {
    if (i == 0xffffffff) return (UINT)d->files.size();
    if (to) { wcsncpy(to, d->files[i].c_str(), room - 1); to[room - 1] = 0; }
    return (UINT)d->files[i].size();
}
inline BOOL DragQueryPoint(HDROP d, POINT* p) { *p = d->at; return TRUE; }
inline void DragFinish(HDROP d) { delete d; }

// ---------------------------------------------------------------- start

inline std::vector<std::wstring>& arguments() { static std::vector<std::wstring> a; return a; }
inline LPCWSTR GetCommandLineW() { return L""; }
inline LPWSTR* CommandLineToArgvW(LPCWSTR, int* n) {
    static std::vector<LPWSTR> list;
    list.clear();
    for (auto& a : arguments()) list.push_back(&a[0]);
    *n = (int)list.size();
    return list.data();
}
inline void startSystem() {
    if (!setlocale(LC_CTYPE, "C.UTF-8")) setlocale(LC_CTYPE, "");
    signal(SIGPIPE, SIG_IGN);           // a program we feed may end early, that is no reason for us to
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int);
int main(int n, char** v) {
    while (true) {                      // 0, 1 and 2 have to be taken, or our pipes get these numbers
        int f = open("/dev/null", O_RDWR);
        if (f > 2 || f < 0) { close(f); break; }
    }
    for (int i = 0; i < n; i++) arguments().push_back(widen(v[i]));
    return wWinMain(0, 0, 0, 0);
}
