// drive.h - what an AI has its hands on while it works the program: a pointer of its own, a clock of its own, the keys it holds, and a
// list of every control on the screen. Painting (ui.h) and sculpting (sculpt/ui.h) are compiled apart and share this one.
// All of it belongs to the main thread, except for the atomics.
#pragma once
#include <windows.h>
#include <atomic>
#include <deque>
#include <string>
#include <vector>

namespace drive {
// ---- every control there is. The interface is drawn new all the time, so one extra round with rec on writes down what it is made of ----
struct Wid {
    char kind; std::string name, value, tip, panel; float x, y, w, h; bool on;      // kind: b button, c check box, s slider, a an area to click or drag in
    float x0 = 0, len = 0, ky = 0, lo = 0, hi = 1, curve = 1, f = 0;                // sliders: where the knob runs, and what its ends stand for
    float top = 0, bottom = 1e9f, unit = 0;                                          // in a panel that scrolls: what can be seen of it, and pixels to a notch of the wheel
};
inline std::vector<Wid> wid; inline bool rec = false; inline std::string panel, group, alias; inline float top = 0, bottom = 1e9f, unit = 0, lo = 0, hi = 1, curve = 1;
inline Wid& add(char kind, float x, float y, float w, float h, const char* name, const char* value = "", bool on = false, const char* tip = 0) {
    Wid q; q.kind = kind; q.name = alias.empty() ? name : alias; q.value = alias.empty() || *value ? value : name; q.tip = tip ? tip : ""; q.panel = group.empty() ? panel : panel + ", " + group; q.x = x; q.y = y; q.w = w; q.h = h; q.on = on; q.top = top; q.bottom = bottom; q.unit = unit; alias.clear(); wid.push_back(q); return wid.back(); }
// The next control is written down under this name, because what stands on it changes or it has no writing at all
inline void as(const char* name) { if (rec) alias = name; }

// ---- at work ----
inline bool on = false;                                   // a tool is running: the real mouse and keyboard wait, except for Esc and Space
inline std::atomic<bool> stop{ false }, halt{ false };    // stop ends the tool that runs, halt a long job like a video
inline std::atomic<int> busy{ 0 };                        // 1 a tool, 2 a long job
inline bool paused = false, leave = false; inline int speed = 0; // leave: the window was closed meanwhile. speed: natural, fast, fastest
inline double t = 0;                                      // seconds, 1/60 more with every step, however long that really takes
inline float rate = 1; inline double due = 0, shown = 0;  // steps in 1/60 of a real second
inline bool shift = false, ctrl = false, alt = false;
inline bool held(int k) { return on ? (k == VK_SHIFT ? shift : k == VK_CONTROL ? ctrl : k == VK_MENU ? alt : false) : GetKeyState(k) < 0; }
inline double now(double real) { return on ? t : real; }

// ---- what is shown ----
inline float gx = -1, gy = -1; inline bool down = false, plain = false; inline double seen = -99; // seen: when it last did something. plain: a picture without the pointer
inline std::string step, who; inline int at = 0, of = 0;  // at of of: how far this step is
struct Line { int kind; std::string text; }; inline std::deque<Line> log; inline unsigned rev = 0; // kind: 0 a step, 1 what the AI says, 2 went wrong, 3 a call begins
inline void note(int kind, const std::string& s) { log.push_back({ kind, s }); if (log.size() > 500) log.pop_front(); rev++; }

inline bool window = false, wantWindow = false;           // the AI window (aiwin.h): is it open, and was its button pressed

// What the window hears while a tool runs. True: it is not for the program
inline bool takes(UINT m, WPARAM k) {
    if (!on) return false; if (m == WM_KEYDOWN) { if (k == VK_ESCAPE) stop = true; if (k == VK_SPACE) { paused = !paused; note(0, paused ? "Paused by the user" : "Goes on"); } if (k == VK_F3) wantWindow = true; }
    return (m >= WM_MOUSEFIRST && m <= WM_MOUSELAST) || m == WM_KEYDOWN || m == WM_KEYUP || m == WM_CHAR || m == WM_POINTERDOWN || m == WM_POINTERUPDATE || m == WM_POINTERUP || m == WM_KILLFOCUS || m == WM_CAPTURECHANGED; }

// ---- files. A tool knows the path already, so no window has to open. ----
inline std::string path, refuse; inline bool may = false, force = false; // may: the AI said that unsaved work can go. force: the next question about it is answered already
// 1: the path is given, 0: ask the user, -1: an AI pressed the button, and has to use the tool instead
inline int given(char* nm, size_t n, const char* tool) { if (!path.empty()) { snprintf(nm, n, "%s", path.c_str()); path.clear(); return 1; } if (on) { refuse = std::string("This opens a file window, and only the user can work that. Use ") + tool; return -1; } return 0; }
// Can what is not saved be thrown away? 1 yes, 0 no, -1 ask the user
inline int letGo(bool changed, const char* what) { const bool f = force; force = false; if (!changed || f) return 1; if (!on) return -1; if (may) return 1; refuse = std::string("The ") + what + " has changes that are not saved. Save it first with save_file, or ask the user and pass discard: true"; return 0; }

// ---- the two halves of the program. 0 paints, 1 sculpts. ----
struct Hands {
    void (*press)(float x, float y, int button) = 0; void (*move)(float x, float y) = 0; void (*release)(int button) = 0; void (*wheel)(float x, float y, float notches) = 0; void (*key)(int vk) = 0;
    void (*turn)(float dt, bool show) = 0;    // one step of the program
    void (*read)() = 0;                       // the interface once more, with rec on
};
inline Hands hands[2]; inline int mode = 0; inline void (*poll)() = 0; // poll: answers questions while a long job runs
}
