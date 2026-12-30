#pragma once
// X11 (Linux / BSD): build with build.sh. Uses Xlib for the window and input, dlopen for Vulkan.
// The window asks the WM for no decorations (ggpaint draws its own title bar) and moves itself with _NET_WM_MOVERESIZE.
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <X11/keysym.h>
#include <X11/cursorfont.h>
#include <dlfcn.h>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

static Display* g_dpy = 0;
static Window g_win = 0;
static Atom g_wmDelete, g_wmState, g_wmMaxH, g_wmMaxV, g_moveResize;
static bool g_alive = false;
static int g_cursor = -1, g_mods = 0, g_xw = 1280, g_xh = 720;
static double g_t0 = 0;
static XIC g_xic = 0;
static Time g_lastClick[3] = { 0, 0, 0 };

static double nowSec() { timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts); return ts.tv_sec + ts.tv_nsec * 1e-9; }
static int platMods() { return g_platModsFake >= 0 ? g_platModsFake : g_mods; }
static void platUnminimize() {}

static int mapKeysym(KeySym k) {
    switch (k) {
    case XK_BackSpace: return K_BACK; case XK_Tab: return K_TAB; case XK_Return: case XK_KP_Enter: return K_ENTER; case XK_Escape: return K_ESC; case XK_space: return K_SPACE;
    case XK_Left: return K_LEFT; case XK_Right: return K_RIGHT; case XK_Up: return K_UP; case XK_Down: return K_DOWN;
    case XK_Delete: return K_DEL; case XK_Home: return K_HOME; case XK_End: return K_END; case XK_Prior: return K_PGUP; case XK_Next: return K_PGDN; case XK_Insert: return K_INS;
    case XK_plus: case XK_equal: case XK_KP_Add: return K_PLUS; case XK_minus: case XK_KP_Subtract: return K_MINUS;
    case XK_bracketleft: return K_LBRACKET; case XK_bracketright: return K_RBRACKET;
    case XK_Shift_L: case XK_Shift_R: return K_SHIFT; case XK_Control_L: case XK_Control_R: return K_CTRL; case XK_Alt_L: case XK_Alt_R: return K_ALT;
    }
    if (k >= XK_F1 && k <= XK_F12) return K_F1 + (int)(k - XK_F1);
    if (k >= XK_a && k <= XK_z) return (int)('A' + (k - XK_a));
    if (k >= XK_A && k <= XK_Z) return (int)k;
    if (k >= XK_0 && k <= XK_9) return (int)k;
    return K_NONE;
}

static bool platInit(int w, int h, const char* title) {
    g_t0 = nowSec();
    g_dpy = XOpenDisplay(0); if (!g_dpy) return false;
    int s = DefaultScreen(g_dpy);
    g_xw = w; g_xh = h;
    XSetWindowAttributes a = {}; a.background_pixel = BlackPixel(g_dpy, s);
    a.event_mask = ExposureMask | KeyPressMask | KeyReleaseMask | ButtonPressMask | ButtonReleaseMask | PointerMotionMask | StructureNotifyMask | FocusChangeMask;
    g_win = XCreateWindow(g_dpy, RootWindow(g_dpy, s), 0, 0, w, h, 0, CopyFromParent, InputOutput, CopyFromParent, CWBackPixel | CWEventMask, &a);
    XStoreName(g_dpy, g_win, title);
    g_wmDelete = XInternAtom(g_dpy, "WM_DELETE_WINDOW", False); XSetWMProtocols(g_dpy, g_win, &g_wmDelete, 1);
    g_wmState = XInternAtom(g_dpy, "_NET_WM_STATE", False);
    g_wmMaxH = XInternAtom(g_dpy, "_NET_WM_STATE_MAXIMIZED_HORZ", False); g_wmMaxV = XInternAtom(g_dpy, "_NET_WM_STATE_MAXIMIZED_VERT", False);
    g_moveResize = XInternAtom(g_dpy, "_NET_WM_MOVERESIZE", False);
    struct { unsigned long flags, functions, decorations; long input; unsigned long status; } mh = { 2, 0, 0, 0, 0 };
    Atom mwm = XInternAtom(g_dpy, "_MOTIF_WM_HINTS", False);
    XChangeProperty(g_dpy, g_win, mwm, mwm, 32, PropModeReplace, (unsigned char*)&mh, 5);
    XSizeHints* sh = XAllocSizeHints(); sh->flags = PMinSize; sh->min_width = 640; sh->min_height = 420; XSetWMNormalHints(g_dpy, g_win, sh); XFree(sh);
    XIM im = XOpenIM(g_dpy, 0, 0, 0);
    if (im) g_xic = XCreateIC(im, XNInputStyle, XIMPreeditNothing | XIMStatusNothing, XNClientWindow, g_win, XNFocusWindow, g_win, NULL);
    XMapWindow(g_dpy, g_win); XFlush(g_dpy);
    g_alive = true;
    return true;
}
static void updMods(unsigned st) { g_mods = ((st & ShiftMask) ? MOD_SHIFT : 0) | ((st & ControlMask) ? MOD_CTRL : 0) | ((st & Mod1Mask) ? MOD_ALT : 0); }
static bool platPump() {
    while (g_alive && XPending(g_dpy)) {
        XEvent e; XNextEvent(g_dpy, &e);
        if (XFilterEvent(&e, None)) continue;
        switch (e.type) {
        case ClientMessage: if ((Atom)e.xclient.data.l[0] == g_wmDelete) appCloseRequest(); break;
        case ConfigureNotify: g_xw = e.xconfigure.width; g_xh = e.xconfigure.height; break;
        case MotionNotify: updMods(e.xmotion.state); if (!appRealInput(RI_MOVE, 0, e.xmotion.x, e.xmotion.y)) appMouseMove(e.xmotion.x, e.xmotion.y); break;
        case ButtonPress: case ButtonRelease: {
            updMods(e.xbutton.state); bool down = e.type == ButtonPress; unsigned b = e.xbutton.button;
            if (b >= 4 && b <= 7) { if (down) appWheel(b == 4 ? 1.f : b == 5 ? -1.f : 0.f, b == 6 ? -1.f : b == 7 ? 1.f : 0.f, e.xbutton.x, e.xbutton.y); break; }
            int ab = b == 1 ? 0 : b == 3 ? 1 : 2;
            bool dbl = false;
            if (down) { dbl = e.xbutton.time - g_lastClick[ab] < 400; g_lastClick[ab] = dbl ? 0 : e.xbutton.time; }
            if (down && ab == 0 && appHitTest(e.xbutton.x, e.xbutton.y) == 1) {
                if (dbl) { platToggleMaximize(); break; }
                XUngrabPointer(g_dpy, CurrentTime);
                XEvent m = {}; m.xclient.type = ClientMessage; m.xclient.window = g_win; m.xclient.message_type = g_moveResize; m.xclient.format = 32;
                m.xclient.data.l[0] = e.xbutton.x_root; m.xclient.data.l[1] = e.xbutton.y_root; m.xclient.data.l[2] = 8; m.xclient.data.l[3] = 1; m.xclient.data.l[4] = 1;
                XSendEvent(g_dpy, DefaultRootWindow(g_dpy), False, SubstructureRedirectMask | SubstructureNotifyMask, &m);
                break;
            }
            if (!appRealInput(down ? RI_DOWN : RI_UP, ab, e.xbutton.x, e.xbutton.y)) appMouseButton(ab, down,e.xbutton.x, e.xbutton.y, dbl);
            break;
        }
        case KeyPress: case KeyRelease: {
            updMods(e.xkey.state);
            KeySym ks = XLookupKeysym(&e.xkey, 0);
            int k = mapKeysym(ks);
            if (e.type == KeyPress && appRealInput(RI_KEY, k, 0, 0)) break;
            if (k) appKey(k, e.type == KeyPress, g_mods);
            if (e.type == KeyPress && !(g_mods & MOD_CTRL)) {
                char buf[16] = { 0 }; KeySym ks2; int n = 0; Status st;
                if (g_xic) n = Xutf8LookupString(g_xic, &e.xkey, buf, sizeof buf - 1, &ks2, &st); else n = XLookupString(&e.xkey, buf, sizeof buf - 1, &ks2, 0);
                for (int i = 0; i < n;) {   // decode UTF-8
                    u8 c = (u8)buf[i]; u32 cp = c; int len = 1;
                    if (c >= 0xF0) { cp = c & 7; len = 4; } else if (c >= 0xE0) { cp = c & 15; len = 3; } else if (c >= 0xC0) { cp = c & 31; len = 2; }
                    for (int j = 1; j < len && i + j < n; j++) cp = cp << 6 | ((u8)buf[i + j] & 63);
                    i += len; if (cp >= 32 && cp != 127) appChar(cp);
                }
            }
            break;
        }
        }
    }
    return g_alive;
}
static void platQuit() { g_alive = false; if (g_dpy && g_win) { XDestroyWindow(g_dpy, g_win); XFlush(g_dpy); } }
static double platTime() { return nowSec() - g_t0; }
static void platWindowSize(int& w, int& h) { w = g_xw; h = g_xh; }
static int platDpi() {
    if (!g_dpy) return 96;
    char* r = XResourceManagerString(g_dpy);
    if (r) { const char* p = strstr(r, "Xft.dpi:"); if (p) { int d = atoi(p + 8); if (d > 0) return d; } }
    return 96;
}
static void platSetTitle(const std::string& s) { if (g_dpy) XStoreName(g_dpy, g_win, s.c_str()); }
static void platSetCursor(int c) {
    if (c == g_cursor || !g_dpy) return;
    g_cursor = c; unsigned shape = XC_left_ptr;
    switch (c) { case CUR_CROSS: shape = XC_crosshair; break; case CUR_HAND: shape = XC_hand2; break; case CUR_IBEAM: shape = XC_xterm; break;
        case CUR_MOVE: shape = XC_fleur; break; case CUR_SIZEWE: shape = XC_sb_h_double_arrow; break; case CUR_SIZENS: shape = XC_sb_v_double_arrow; break;
        case CUR_SIZENWSE: shape = XC_bottom_right_corner; break; case CUR_SIZENESW: shape = XC_bottom_left_corner; break; }
    Cursor cur = XCreateFontCursor(g_dpy, shape); XDefineCursor(g_dpy, g_win, cur); XFreeCursor(g_dpy, cur);
}
static void platMinimize() { XIconifyWindow(g_dpy, g_win, DefaultScreen(g_dpy)); }
static bool g_xmax = false;
static void platToggleMaximize() {
    g_xmax = !g_xmax;
    XEvent e = {}; e.xclient.type = ClientMessage; e.xclient.window = g_win; e.xclient.message_type = g_wmState; e.xclient.format = 32;
    e.xclient.data.l[0] = g_xmax ? 1 : 0; e.xclient.data.l[1] = (long)g_wmMaxH; e.xclient.data.l[2] = (long)g_wmMaxV; e.xclient.data.l[3] = 1;
    XSendEvent(g_dpy, DefaultRootWindow(g_dpy), False, SubstructureRedirectMask | SubstructureNotifyMask, &e);
}
static bool platIsMaximized() { return g_xmax; }
static FILE* platFopen(const std::string& path, const char* mode) { return fopen(path.c_str(), mode); }
static bool platListDir(const std::string& dir, std::vector<DirEntry>& out) {
    out.clear();
    std::string d = dir.empty() ? std::string("/") : dir;
    DIR* dp = opendir(d.c_str()); if (!dp) return false;
    while (dirent* e = readdir(dp)) {
        std::string n = e->d_name; if (n.empty() || n[0] == '.') continue;
        struct stat st; std::string full = d + (d.back() == '/' ? "" : "/") + n;
        bool isDir = stat(full.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
        out.push_back({ n, isDir });
    }
    closedir(dp);
    return true;
}
static std::string platHomeDir() { const char* h = getenv("HOME"); return h ? h : "/"; }
static std::string platConfigDir() {
    const char* x = getenv("XDG_CONFIG_HOME"); std::string d = x ? std::string(x) : platHomeDir() + "/.config";
    mkdir(d.c_str(), 0755); d += "/ggpaint"; mkdir(d.c_str(), 0755); return d;
}
static std::string platPathSep() { return "/"; }
static void platSleep(int ms) { usleep(ms * 1000); }
static u32 platClipboardSeq() { return 0; }
static bool platClipboardSetImage(const u32*, int, int) { return false; }   // internal clipboard only for now
static bool platClipboardGetImage(std::vector<u32>&, int&, int&) { return false; }
static std::vector<std::string> platFontDirs() {
    std::vector<std::string> v = { "/usr/share/fonts/truetype", "/usr/share/fonts/TTF", "/usr/local/share/fonts" };
    if (const char* h = getenv("HOME")) { v.push_back(std::string(h) + "/.fonts"); v.push_back(std::string(h) + "/.local/share/fonts"); }
    return v;
}
static std::string g_x11ClipText;   // internal clipboard only for now
static bool platClipboardSetText(const std::string& s) { g_x11ClipText = s; return true; }
static bool platClipboardGetText(std::string& s) { s = g_x11ClipText; return true; }
static void* platVulkanLib() { void* l = dlopen("libvulkan.so.1", RTLD_NOW); if (!l) l = dlopen("libvulkan.so", RTLD_NOW); return l; }
static void* platVulkanSym(void* lib, const char* name) { return dlsym(lib, name); }
static const char* platSurfaceExt() { return "VK_KHR_xlib_surface"; }
