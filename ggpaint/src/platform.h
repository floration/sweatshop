#pragma once
// The thin OS layer. Everything above it (UI, painting, Vulkan composite) is platform independent.
// Implementations: platform_win32.h (Windows) and platform_x11.h (Linux / BSD with X11).
#include "base.h"

enum Key {
    K_NONE = 0, K_BACK = 8, K_TAB = 9, K_ENTER = 13, K_ESC = 27, K_SPACE = 32,
    K_LEFT = 256, K_RIGHT, K_UP, K_DOWN, K_DEL, K_HOME, K_END, K_PGUP, K_PGDN, K_INS,
    K_F1, K_F2, K_F3, K_F4, K_F5, K_F6, K_F7, K_F8, K_F9, K_F10, K_F11, K_F12,
    K_PLUS, K_MINUS, K_LBRACKET, K_RBRACKET, K_SHIFT, K_CTRL, K_ALT
};
enum { MOD_SHIFT = 1, MOD_CTRL = 2, MOD_ALT = 4 };
enum CursorKind { CUR_ARROW, CUR_CROSS, CUR_HAND, CUR_IBEAM, CUR_MOVE, CUR_SIZEWE, CUR_SIZENS, CUR_NONE, CUR_SIZENWSE, CUR_SIZENESW };

// ---- implemented by the app (app.h) ----
static void appMouseMove(int x, int y);
static void appMouseButton(int button, bool down, int x, int y, bool dbl);   // 0 left, 1 right, 2 middle
static void appWheel(float dy, float dx, int x, int y);
static void appKey(int key, bool down, int mods);
static void appChar(u32 cp);
static void appDropFile(const std::string& path);
static void appCloseRequest();
static int appHitTest(int x, int y);   // 0 client, 1 caption (drag to move)

static bool g_platIgnoreInput = false;   // set by the self-test: real mouse / keyboard input is dropped
// the AI connector (ai.h): the modifier keys it holds down (-1: use the real ones), and the real mouse / keyboard passes by it first
static int g_platModsFake = -1;
enum { RI_MOVE, RI_DOWN, RI_UP, RI_WHEEL, RI_KEY, RI_CHAR };
static bool appRealInput(int kind, int a, int x, int y);   // a: button or key; true = dealt with
static void platUnminimize();   // back on screen without taking the keyboard away from what you're doing

// ---- implemented by the platform ----
struct DirEntry { std::string name; bool dir; };
static bool platInit(int w, int h, const char* title);
static bool platPump();                       // false once the window is gone
static void platQuit();
static double platTime();
static void platWindowSize(int& w, int& h);
static int platDpi();
static void platSetTitle(const std::string& s);
static void platSetCursor(int c);
static void platMinimize();
static void platToggleMaximize();
static bool platIsMaximized();
static int platMods();
static FILE* platFopen(const std::string& path, const char* mode);
static bool platListDir(const std::string& dir, std::vector<DirEntry>& out);   // dir "" = roots / drives
static std::string platHomeDir();
static std::string platConfigDir();
static std::string platPathSep();
static bool platClipboardSetImage(const u32* rgba, int w, int h);
static bool platClipboardGetImage(std::vector<u32>& rgba, int& w, int& h);
static std::vector<std::string> platFontDirs();   // folders that hold the installed fonts
static bool platClipboardSetText(const std::string& utf8);
static bool platClipboardGetText(std::string& utf8);
static void platSleep(int ms);
static u32 platClipboardSeq();
// vulkan glue
static void* platVulkanLib();
static void* platVulkanSym(void* lib, const char* name);
static const char* platSurfaceExt();
static bool platCreateSurface(void* instance, void* getProc, void* outSurface);

#ifdef _WIN32
#include "platform_win32.h"
#else
#include "platform_x11.h"
#endif
