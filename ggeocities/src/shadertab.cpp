// shadertab.cpp - the shader editor as a tab: a child window with Vulkan in it, and shaders drawn into memory for the demos.
#define VK_NO_PROTOTYPES
#define VK_USE_PLATFORM_WIN32_KHR
#include <windows.h>
#include <windowsx.h>
#include <objbase.h>
#include <shellapi.h>
#include <shobjidl.h>
#include <wincodec.h>
#include "vulkan/vk_platform.h"
#include "vulkan/vulkan_core.h"
#include "vulkan/vulkan_win32.h"
#include <ctype.h>
#include <math.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <condition_variable>
#include <deque>
#include <functional>
#include <initializer_list>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <stdexcept>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include "shadertab.h"

// Everything of the editor lives in this namespace; the headers it needs from outside are all above, so its own #includes of them do nothing here
namespace ggs {
#include "ggs/app.h"
static std::string g_logText;
static std::mutex g_logLock;
void logf_(const char* fmt, ...) {
    char b[2048];
    va_list a;
    va_start(a, fmt);
    vsnprintf(b, sizeof b, fmt, a);
    va_end(a);
    std::lock_guard<std::mutex> l(g_logLock);
    if (g_logText.size() < 200000) g_logText += std::string(b) + "\n";
}
void fatal(const char* fmt, ...) { // the rest of the program goes on without the shaders
    char b[2048];
    va_list a;
    va_start(a, fmt);
    vsnprintf(b, sizeof b, fmt, a);
    va_end(a);
    throw std::runtime_error(b);
}
static std::string resource(int id) {
    HRSRC h = FindResourceA(0, MAKEINTRESOURCEA(id), MAKEINTRESOURCEA(10));
    if (!h) fatal("Something is missing in the exe (%d)", id);
    std::string s((const char*)LockResource(LoadResource(0, h)), SizeofResource(0, h));
    replaceAll(s, "\r", "");
    return s;
}
static double now_() {
    LARGE_INTEGER a, f;
    QueryPerformanceCounter(&a);
    QueryPerformanceFrequency(&f);
    return (double)a.QuadPart / f.QuadPart;
}
static HWND g_wnd;
static Input g_in;
static bool g_sized = true, g_ready = false, g_dead = false, g_tab = false;
static std::string g_error;
static float g_k = 1;
static double g_last = 0, g_fpsT = 0;
static int g_frames = 0;

static void dropped(HDROP d) {
    wchar_t p[2048];
    const UINT n = DragQueryFileW(d, 0xffffffff, 0, 0);
    for (UINT i = 0; i < n; i++)
        if (DragQueryFileW(d, i, p, 2048)) A.dropFile(utf8(p));
    DragFinish(d);
}
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    auto let = [&] {
        if (!g_in.down && !g_in.rdown && !g_in.mdown) ReleaseCapture();
    };
    auto at = [&] {
        g_in.x = (float)GET_X_LPARAM(lp);
        g_in.y = (float)GET_Y_LPARAM(lp);
    };
    switch (m) {
    case WM_SIZE: g_sized = true; return 0;
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: ValidateRect(h, 0); return 0;
    case WM_MOUSEMOVE: {
        at();
        TRACKMOUSEEVENT t = { sizeof t, TME_LEAVE, h, 0 };
        TrackMouseEvent(&t);
        return 0;
    }
    case WM_MOUSELEAVE:
        if (!g_in.down && !g_in.rdown && !g_in.mdown) g_in.x = g_in.y = -1;
        return 0;
    case WM_LBUTTONDBLCLK: g_in.dbl = true; // and it is a press as well
    case WM_LBUTTONDOWN:
        at();
        SetFocus(h);
        g_in.down = g_in.pressed = true;
        SetCapture(h);
        return 0;
    case WM_LBUTTONUP:
        g_in.down = false;
        g_in.released = true;
        let();
        return 0;
    case WM_RBUTTONDBLCLK:
    case WM_RBUTTONDOWN:
        at();
        SetFocus(h);
        g_in.rdown = g_in.rpressed = true;
        SetCapture(h);
        return 0;
    case WM_RBUTTONUP:
        g_in.rdown = false;
        let();
        return 0;
    case WM_MBUTTONDBLCLK:
    case WM_MBUTTONDOWN:
        g_in.mdown = g_in.mpressed = true;
        SetCapture(h);
        return 0;
    case WM_MBUTTONUP:
        g_in.mdown = false;
        let();
        return 0;
    case WM_CAPTURECHANGED:
        if ((HWND)lp != h) {
            if (g_in.down) g_in.released = true;
            g_in.down = g_in.rdown = g_in.mdown = false;
        }
        return 0;
    case WM_MOUSEWHEEL: g_in.wheel += GET_WHEEL_DELTA_WPARAM(wp) / 120.0f; return 0;
    case WM_CHAR: g_in.chars.push_back((int)wp); return 0;
    case WM_DROPFILES:
        if (g_ready) dropped((HDROP)wp);
        return 0;
    case WM_KEYDOWN:
        if ((lp & 0x40000000) && wp != 'Z' && wp != 'Y') return 0; // held down: only undo repeats
        g_in.keys.push_back((int)wp);
        return 0;
    }
    return DefWindowProcW(h, m, wp, lp);
}
static void clearInput() {
    g_in.pressed = g_in.released = g_in.rpressed = g_in.mpressed = g_in.dbl = false;
    g_in.wheel = 0;
    g_in.chars.clear();
    g_in.keys.clear();
}
static bool broke(const std::exception& e) { // something went wrong with the graphics card: no more of it
    g_dead = true;
    g_ready = false;
    g_error = e.what();
    LOG("stopped: %s", e.what());
    if (g_wnd) ShowWindow(g_wnd, SW_HIDE);
    return false;
}
static void start(HWND parent, HINSTANCE hi, const std::wstring& dir, bool validate) {
    g_dir = utf8(dir) + "\\shaderlab\\";
    for (int i = 0; i < LIB_N; i++) A.libText[i] = resource(100 + i);
    A.docs = resource(200);
    A.effects = resource(201);
    g_runtime = resource(202);
    A.example = resource(203);
    if (parent) {
        folder(g_dir);
        WNDCLASSW wc = {};
        wc.style = CS_DBLCLKS;
        wc.lpfnWndProc = proc;
        wc.hInstance = hi;
        wc.hCursor = LoadCursorW(0, (LPCWSTR)IDC_ARROW);
        wc.lpszClassName = L"ggeocities_shaders";
        RegisterClassW(&wc);
        g_wnd = CreateWindowExW(WS_EX_ACCEPTFILES, L"ggeocities_shaders", L"", WS_CHILD | WS_CLIPSIBLINGS, 0, 0, 64, 64, parent, 0, hi, 0);
        if (!g_wnd) fatal("Could not open a window for the shaders");
    }
    A.r.init(g_wnd, hi, validate);
    A.start();
    LARGE_INTEGER q;
    QueryPerformanceCounter(&q);
    A.luck = parent ? (u32)q.QuadPart | 1 : 12345u;
    std::string t;
    Graph first;
    if (parent && readFile(g_dir + "session.ggs", t) && first.read(t) && (!first.n.empty() || !first.props.empty())) A.g = first;
    else {
        if (!g_presets.empty()) makePreset(g_presets[0], A.g);
    }
    A.stageWas = -2;
    A.w.start(&A.r, tmax(1, tmin(3, (int)std::thread::hardware_concurrency() / 4)));
}

// ---- shaders for the demos: a few programs are kept, the one nobody asked for the longest goes
struct Kept {
    std::string name;
    Graph g;
    ProgramP p;
    std::unique_ptr<Film> film;
    int w = 0, h = 0;
    float last = -1;
    u64 used = 0;
};
static std::vector<std::unique_ptr<Kept>> g_kept;
static u64 g_uses = 0;
static void letKept(size_t i) {
    g_kept[i]->film.reset();
    if (g_kept[i]->p) A.r.bury(g_kept[i]->p);
    g_kept.erase(g_kept.begin() + i);
}
static const char* const BOARD_NAME = "What is on the board";
static std::map<std::string, std::string> g_given;
static Graph graphNamed(const std::string& n) {
    if (n == BOARD_NAME) return A.g;
    Graph q;
    auto own = g_given.find(n);
    if (own != g_given.end()) {
        if (!q.read(own->second)) q = Graph();
        return q;
    }
    for (const Preset& p : g_presets)
        if (p.name == n) {
            makePreset(p, q);
            return q;
        }
    for (const Item& i : A.items[TAB_SAVED])
        if (i.name == n) return A.graphOf(i);
    return q;
}
static int paintInto(const std::string& name, float time, int w, int h, unsigned* px) {
    Kept* k = 0;
    for (size_t i = 0; i < g_kept.size(); i++)
        if (g_kept[i]->name == name) {
            if (name == BOARD_NAME && g_kept[i]->g.write() != A.g.write()) {
                if (shapeOf(g_kept[i]->g) != shapeOf(A.g)) {
                    letKept(i--);
                    continue;
                }
                g_kept[i]->g = A.g; // only settings changed
            }
            k = g_kept[i].get();
        }
    if (!k) {
        if (g_kept.size() >= 8) {
            size_t old = 0;
            for (size_t i = 1; i < g_kept.size(); i++)
                if (g_kept[i]->used < g_kept[old]->used) old = i;
            letKept(old);
        }
        g_kept.push_back(std::make_unique<Kept>());
        k = g_kept.back().get();
        k->name = name;
        k->g = graphNamed(name);
        if (k->g.n.empty() && k->g.props.empty()) {
            k->p = std::make_shared<Program>();
            k->p->state = PG_BAD;
        } else {
            k->p = std::make_shared<Program>();
            A.w.add(k->p, k->g, true);
        }
    }
    k->used = ++g_uses;
    if (k->p->state == PG_WAIT) return 0;
    if (k->p->state == PG_BAD) return -1;
    A.bring(k->g);
    const bool mem = remembers(k->p->sh);
    if (!k->film || k->w != w || k->h != h || (mem && (time < k->last || time > k->last + 1))) {
        k->film.reset();
        k->film = std::make_unique<Film>(A.r, A.shotOf(k->g, k->p, time, -1, 0), w, h);
        k->w = w;
        k->h = h;
        k->last = -1;
    }
    Shot s = A.shotOf(k->g, k->p, time, -1, 0);
    k->film->s = s;
    Pixels o;
    const int steps = !mem ? 0 : k->last < 0 ? 40 : tmax(0, tmin(6, (int)((time - k->last) * 60) - 1));
    k->film->take(time, steps, 1 / 60.0f, o);
    k->last = time;
    const float back[3] = { .02f, .02f, .05f };
    for (int i = 0; i < w * h; i++) {
        unsigned c = 0;
        const float a = clampf(o[i * 4 + 3], 0, 1);
        for (int q = 0; q < 3; q++) c = c << 8 | (unsigned)(clampf(o[i * 4 + q] + back[q] * (1 - a), 0, 1) * 255 + .5f);
        px[i] = c;
    }
    return 1;
}
static void pictureOf(const std::string& file, int w, int h, const u8* p) {
    std::vector<u8> t(p, p + (size_t)w * h * 4);
    savePng(file, w, h, t.data(), false);
}
#include "ggs/tabtest.h"
} // namespace ggs

namespace shadertab {
bool open(HWND parent, HINSTANCE inst, const std::wstring& dir, const Glyphs& g) {
    if (ggs::g_ready) return true;
    if (ggs::g_dead) return false;
    static_assert(sizeof(Glyphs) == sizeof(ggs::Trace::Pix), "the letters");
    memcpy(&ggs::g_pix, &g, sizeof g);
    try {
        ggs::start(parent, inst, dir, false);
        ggs::g_ready = true;
    } catch (const std::exception& e) {
        return ggs::broke(e);
    }
    return true;
}
bool ready() { return ggs::g_ready; }
const std::string& error() { return ggs::g_error; }
void place(int x, int y, int w, int h, int k) {
    if (!ggs::g_wnd) return;
    if (ggs::g_k != k) ggs::g_sized = true;
    ggs::g_k = (float)k;
    RECT r;
    GetWindowRect(ggs::g_wnd, &r);
    POINT p = { r.left, r.top };
    ScreenToClient(GetParent(ggs::g_wnd), &p);
    if (p.x != x || p.y != y || r.right - r.left != w || r.bottom - r.top != h) SetWindowPos(ggs::g_wnd, 0, x, y, ggs::tmax(16, w), ggs::tmax(16, h), SWP_NOZORDER | SWP_NOACTIVATE);
}
void show(bool on) {
    if (!ggs::g_wnd || (IsWindowVisible(ggs::g_wnd) != 0) == on) return;
    ggs::clearInput();
    ggs::g_in.down = ggs::g_in.rdown = ggs::g_in.mdown = false;
    ggs::g_last = 0;
    ShowWindow(ggs::g_wnd, on ? SW_SHOW : SW_HIDE);
    SetFocus(on ? ggs::g_wnd : GetParent(ggs::g_wnd));
}
void frame() {
    using namespace ggs;
    if (!g_ready || !g_wnd) return;
    try {
        if (g_sized || A.r.dirty) {
            RECT rc;
            GetClientRect(g_wnd, &rc);
            if (rc.right < 16 || rc.bottom < 16 || !A.r.makeSwap()) {
                Sleep(40);
                clearInput();
                return;
            }
            g_sized = false;
            A.size(A.r.W, A.r.H, g_k);
        }
        const double n = now_();
        const float dt = g_last > 0 ? tmin((float)(n - g_last), .1f) : .016f;
        g_last = n;
        g_frames++;
        if (n - g_fpsT > .5) {
            A.fps = (float)(g_frames / (n - g_fpsT));
            g_frames = 0;
            g_fpsT = n;
        }
        g_in.ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
        g_in.shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
        A.step(g_in, dt);
        clearInput();
        if (A.wantTab) A.wantTab = 0, g_tab = true;
        if (A.xasked >= 0) {
            SetCursor(LoadCursorW(0, (LPCWSTR)IDC_WAIT));
            A.doExport(A.xasked);
            A.xasked = -1;
        }
        A.prepare();
        A.r.draw(A.ui.v, [&](VkCommandBuffer c, int res) { return A.draw(c, res); });
    } catch (const std::exception& e) {
        broke(e);
    }
}
bool wantsTab() {
    const bool t = ggs::g_tab;
    ggs::g_tab = false;
    return t;
}
std::vector<std::string> effects() {
    std::vector<std::string> o;
    if (!ggs::g_ready) return o;
    o.push_back(ggs::BOARD_NAME);
    for (const ggs::Preset& p : ggs::g_presets) o.push_back(p.name);
    for (const ggs::Item& i : ggs::A.items[ggs::TAB_SAVED]) o.push_back(i.name);
    return o;
}
int paint(const std::string& effect, float time, int w, int h, unsigned* px) {
    if (!ggs::g_ready) return -1;
    try {
        return ggs::paintInto(effect, time, w, h, px);
    } catch (const std::exception& e) {
        ggs::broke(e);
        return -1;
    }
}
void give(const std::string& name, const std::string& graph) { ggs::g_given.emplace(name, graph); }
std::string textOf(const std::string& effect) {
    if (!ggs::g_ready || effect.empty()) return "";
    const ggs::Graph g = ggs::graphNamed(effect);
    return g.n.empty() && g.props.empty() ? "" : g.write();
}
void shape(int k, std::vector<float>& v) {
    using namespace ggs;
    std::vector<PropV> s;
    const float T = 2 * PI;
    g_fine = .4f;
    PropMesh m(s);
    auto block = [&](vec3 h) {
        auto c = [&](int i) { return V(i & 1 ? h.x : -h.x, i & 2 ? h.y : -h.y, i & 4 ? h.z : -h.z); };
        for (const auto& q : { std::array<int, 4>{ 0, 1, 3, 2 }, std::array<int, 4>{ 4, 5, 7, 6 }, std::array<int, 4>{ 0, 1, 5, 4 }, std::array<int, 4>{ 2, 3, 7, 6 }, std::array<int, 4>{ 0, 2, 6, 4 }, std::array<int, 4>{ 1, 3, 7, 5 } }) m.quad(c(q[0]), c(q[1]), c(q[2]), c(q[3]), V(0, 0, 0));
    };
    auto knot = [&](float u) {
        const float t = u * T, r = .55f + .22f * cosf(3 * t);
        return V(r * cosf(2 * t), r * sinf(2 * t), .34f * sinf(3 * t));
    };
    switch (k) { // the first six are not in propShape: the renderer makes them in the finest grain
    case 0: m.ball(V(0, 0, 0), V(1, 1, 1)); break;
    case 1: block(V(.8f, .8f, .8f)); break;
    case 2: m.grid(64, 30, [&](float u, float w) { return V(-cosf(u * T) * (.72f - .32f * cosf(w * T)), -.32f * sinf(w * T), sinf(u * T) * (.72f - .32f * cosf(w * T))); }); break;
    case 3:
        m.grid(180, 20, [&](float u, float w) {
            const vec3 p = knot(u), t = norm(knot(u + .001f) - knot(u - .001f)), n = norm(cross(t, V(0, 0, 1))), b = cross(t, n);
            return p + n * (.17f * cosf(w * T)) - b * (.17f * sinf(w * T));
        });
        break;
    case 4: m.lathe({ { 0, -.95f }, { .55f, -.95f }, { .55f, .95f }, { 0, .95f } }, 48); break;
    case 5: block(V(1, .07f, 1)); break;
    default: propShape(k, s);
    }
    g_fine = 1;
    for (const PropV& q : s)
        for (float f : { q.p.x, q.p.y, q.p.z, q.n.x, q.n.y, q.n.z, q.u, q.v }) v.push_back(f);
}
void close() {
    using namespace ggs;
    if (!g_ready) return;
    g_ready = false;
    try {
        if (g_wnd) writeFile(g_dir + "session.ggs", A.g.write());
        A.w.stop();
        while (!g_kept.empty()) letKept(0);
        vkDeviceWaitIdle(A.r.dev);
    } catch (const std::exception&) {
    }
}
bool test(const std::wstring& out, const Glyphs& g, std::string& log, bool full) {
    bool ok = false;
    memcpy(&ggs::g_pix, &g, sizeof g);
    try {
        ok = ggs::tabTest(ggs::utf8(out) + "\\", full);
    } catch (const std::exception& e) {
        ggs::LOG("FATAL: %s", e.what());
    }
    std::lock_guard<std::mutex> l(ggs::g_logLock);
    log = ggs::g_logText;
    return ok;
}
}
