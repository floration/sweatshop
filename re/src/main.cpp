// re - a PS1 / 1998-survival-horror rendering engine and scene maker.
// Window, input, the main loop, and the --shots self test. See DESIGN.md for the architecture.
#define NOMINMAX
#include "editor.h"
#include <shellapi.h>

static FILE* g_log = 0;
void logf_(const char* fmt, ...) { char b[1024]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); if (g_log) { fprintf(g_log, "%s\n", b); fflush(g_log); } OutputDebugStringA(b); OutputDebugStringA("\n"); }
void fatal(const char* fmt, ...) { char b[1024]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); LOG("FATAL %s", b); MessageBoxA(0, b, "re", MB_ICONERROR); exit(1); }

static Engine g_E; static Game g_G; static Editor g_Ed; static Presenter g_P; static Canvas g_cv;
static int g_mode = 0, g_rawX = 0, g_rawY = 0; static bool g_quitOnEsc = false, g_running = true; static HWND g_hwnd;

static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_KEYDOWN: case WM_SYSKEYDOWN: if (!(l & (1 << 30))) g_in.hit[w & 255] = true; g_in.down[w & 255] = true; if (w == VK_F10 || w == VK_MENU) return 0; break;
    case WM_KEYUP: case WM_SYSKEYUP: g_in.down[w & 255] = false; if (w == VK_F10 || w == VK_MENU) return 0; break;
    case WM_KILLFOCUS: memset(g_in.down, 0, sizeof g_in.down); g_in.lb = g_in.rb = g_in.mb = false; break;
    case WM_LBUTTONDOWN: g_in.lb = g_in.lbHit = true; SetCapture(h); return 0;
    case WM_LBUTTONUP: g_in.lb = false; g_in.lbUp = true; ReleaseCapture(); return 0;
    case WM_RBUTTONDOWN: g_in.rb = g_in.rbHit = true; SetCapture(h); return 0;
    case WM_RBUTTONUP: g_in.rb = false; ReleaseCapture(); return 0;
    case WM_MBUTTONDOWN: g_in.mb = true; SetCapture(h); return 0;
    case WM_MBUTTONUP: g_in.mb = false; ReleaseCapture(); return 0;
    case WM_MOUSEMOVE: g_rawX = (short)LOWORD(l); g_rawY = (short)HIWORD(l); return 0;
    case WM_MOUSEWHEEL: g_in.wheel += GET_WHEEL_DELTA_WPARAM(w) / 120; return 0;
    case WM_SIZE: g_P.dirty = true; return 0;
    case WM_DROPFILES: { char f[MAX_PATH]; if (DragQueryFileA((HDROP)w, 0, f, MAX_PATH)) { Scene n; if (n.load(f)) { if (g_Ed.dirty) g_Ed.save(); g_E.sc = n; g_E.rebuild(); g_E.loadBgs(); g_Ed.opened(); g_mode = 0; g_Ed.say(std::string("opened ") + f); } else g_Ed.say("not a scene: " + n.err); } DragFinish((HDROP)w); return 0; }
    case WM_CLOSE: if (g_Ed.dirty) g_Ed.save(); g_running = false; DestroyWindow(h); return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcA(h, m, w, l);
}

static void startPlay(P2 at, float yaw) { P2 p = g_E.sc.nearestWalkable(at); g_G.E = &g_E; g_G.start(V(p.x, 0, p.z), yaw); g_mode = 1; }

// ---- headless self test: bakes every camera and renders frames into test_results\ ----
static void runShots() {
    CreateDirectoryA("test_results", 0); Scene& sc = g_E.sc; LOG("scene %s: %d rooms, %d faces, %d cameras, %d lights", sc.path.c_str(), (int)sc.rooms.size(), (int)sc.faces.size(), (int)sc.cams.size(), (int)sc.lights.size());
    for (size_t i = 0; i < sc.cams.size(); i++) { DWORD t0 = GetTickCount(); Background bg = bakeCamera(sc, sc.cams[i]); saveBackground(bg, bgPath(sc, sc.cams[i])); LOG("baked %s in %u ms", sc.cams[i].name.c_str(), (unsigned)(GetTickCount() - t0)); }
    g_E.loadBgs(); g_G.E = &g_E; Canvas cv; char fn[256];
    for (size_t i = 0; i < sc.cams.size(); i++) {
        const Cam& c = sc.cams[i]; P2 at;
        if (!c.zone.empty()) { float x = 0, z = 0; for (auto& p : c.zone) { x += p.x; z += p.z; } at = P(x / c.zone.size(), z / c.zone.size()); }
        else { vec3 d = norm(c.tgt - c.pos); float t = d.y < -.05f ? -c.pos.y / d.y : 4; at = P(c.pos.x + d.x * t, c.pos.z + d.z * t); }
        at = sc.nearestWalkable(at);
        for (int k = 0; k < 64; k++) {   // nudge until the camera can actually see the test figure
            P2 q = k ? sc.nearestWalkable(P(at.x + cosf(k * 2.4f) * (.3f + k * .05f), at.z + sinf(k * 2.4f) * (.3f + k * .05f))) : at; vec3 ch = V(q.x, 1.2f, q.z), d = ch - c.pos; float dl = len(d);
            psx::Gte gg = g_E.camGte((int)i); float px, py, pz; if (!sc.bvh.occluded(c.pos, d * (1 / dl), dl - .3f) && gg.project(ch, px, py, pz) && px > 40 && px < 280 && py > 40 && py < 200) { at = q; break; }
        }
        g_G.start(V(at.x, 0, at.z), atan2f(c.pos.x - at.x, -(c.pos.z - at.z)) + .6f); g_G.cam = (int)i; g_G.camLocked = true; g_G.update(1 / 30.0f); g_G.help = false;
        g_G.render(cv); snprintf(fn, sizeof fn, "test_results/play_%s.png", c.name.c_str()); writePng(fn, cv.px.data(), cv.w, cv.h, 2);
        if (i == 0) {
            g_G.realtime = true; g_G.render(cv); writePng("test_results/realtime.png", cv.px.data(), cv.w, cv.h, 2); g_G.realtime = false;
            g_G.showMask = true; g_G.render(cv); writePng("test_results/mask.png", cv.px.data(), cv.w, cv.h, 2); g_G.showMask = false;
            psx::Settings keep = psx::S; psx::S.affine = false; psx::S.snap = false; psx::S.dither = false; psx::S.rgb555 = false; psx::S.otSort = false; psx::S.maskMode = 2;
            g_G.realtime = true; g_G.render(cv); writePng("test_results/realtime_modern.png", cv.px.data(), cv.w, cv.h, 2); g_G.realtime = false; psx::S = keep;
            g_G.help = true; g_G.render(cv); writePng("test_results/help.png", cv.px.data(), cv.w, cv.h, 2); g_G.help = false;
            g_G.showVram = true; g_G.render(cv); writePng("test_results/vram.png", cv.px.data(), cv.w, cv.h, 1); g_G.showVram = false;
        }
    }
    // walk test: from the spawn, hold forward for 4 seconds, turning a little
    startPlay(sc.spawn, sc.spawnYaw); g_G.camLocked = false; g_G.cam = g_G.pickCamera(-1); int camsSeen = 1, lastCam = g_G.cam;
    for (int f = 0; f < 240; f++) { memset(g_in.hit, 0, sizeof g_in.hit); g_in.down[VK_UP] = true; g_in.down[VK_SHIFT] = f > 60; g_in.down[VK_RIGHT] = (f / 40) % 3 == 1; g_G.update(1 / 30.0f); if (g_G.cam != lastCam) { camsSeen++; lastCam = g_G.cam; LOG("walk: frame %d camera -> %s at %.2f %.2f", f, sc.cams[g_G.cam].name.c_str(), g_G.pos.x, g_G.pos.z); } }
    memset(g_in.down, 0, sizeof g_in.down); g_G.render(cv); writePng("test_results/walk_end.png", cv.px.data(), cv.w, cv.h, 2);
    LOG("walk: ended at %.2f %.2f after %d camera(s)", g_G.pos.x, g_G.pos.z, camsSeen);
    // fire test
    g_in.down[VK_SPACE] = true; g_in.hit['F'] = true; g_G.update(1 / 30.0f); g_in.hit['F'] = false; g_G.update(1 / 30.0f); g_G.render(cv); writePng("test_results/fire.png", cv.px.data(), cv.w, cv.h, 2); memset(g_in.down, 0, sizeof g_in.down);
    // editor
    g_Ed.E = &g_E; g_Ed.W = 640; g_Ed.H = 400; g_Ed.mapW = 640 - 336; g_Ed.opened(); g_in.mx = 150; g_in.my = 200; g_Ed.frame(cv, 1280, 800, 1 / 60.0f); writePng("test_results/editor.png", cv.px.data(), cv.w, cv.h, 2);
    LOG("shots done");
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR, int) {
    { char exe[MAX_PATH]; GetModuleFileNameA(0, exe, MAX_PATH); char* s = strrchr(exe, '\\'); if (s) { *s = 0; SetCurrentDirectoryA(exe); } }
    int argc = 0; LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc); std::string scenePath = "scenes\\sample.scn"; bool shots = false, play = false;
    for (int i = 1; i < argc; i++) { std::wstring a = argv[i]; std::string s(a.begin(), a.end()); if (s == "--shots") shots = true; else if (s == "--play") play = true; else scenePath = s; }
    if (shots) { CreateDirectoryA("test_results", 0); g_log = fopen("test_results/log.txt", "w"); } else g_log = fopen("re_log.txt", "w");
    CoInitializeEx(0, COINIT_APARTMENTTHREADED); loadPixFont(12); g_E.init();
    if (!g_E.sc.load(scenePath) && scenePath == "scenes\\sample.scn") {   // run from a lone exe: write the built-in sample next to it
        static const u8 SAMPLE[] = {
#include "sample_scn.inc"
        };
        CreateDirectoryA("scenes", 0); FILE* f = fopen("scenes\\sample.scn", "wb"); if (f) { fwrite(SAMPLE, 1, sizeof SAMPLE, f); fclose(f); } g_E.sc.load(scenePath);
    }
    if (g_E.sc.rooms.empty() && !g_E.sc.load(scenePath)) { if (shots) { LOG("cannot load %s", scenePath.c_str()); return 1; } fatal("Could not open the scene %s", scenePath.c_str()); }
    g_E.rebuild(); g_E.loadBgs(); g_G.E = &g_E; g_Ed.E = &g_E;
    if (shots) { runShots(); if (g_log) fclose(g_log); return 0; }

    WNDCLASSA wc = {}; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.lpszClassName = "re_wnd"; wc.hIcon = LoadIcon(0, IDI_APPLICATION); RegisterClassA(&wc);
    RECT wr = { 0, 0, 1280, 960 }; int sw = GetSystemMetrics(SM_CXSCREEN), shh = GetSystemMetrics(SM_CYSCREEN); if (shh < 1040) { wr.right = 960; wr.bottom = 720; }
    AdjustWindowRect(&wr, WS_OVERLAPPEDWINDOW, FALSE); int ww = wr.right - wr.left, wh = wr.bottom - wr.top;
    g_hwnd = CreateWindowA("re_wnd", "re - PS1 scene maker", WS_OVERLAPPEDWINDOW | WS_VISIBLE, (sw - ww) / 2, tmax(0, (shh - wh) / 2 - 20), ww, wh, 0, 0, hi, 0);
    DragAcceptFiles(g_hwnd, TRUE); g_P.init(g_hwnd, hi); g_Ed.opened();
    { bool stale = false; for (int i = 0; i < (int)g_E.sc.cams.size(); i++) if (!g_E.fresh(i)) stale = true; if (stale) g_Ed.startBake(false, false); }   // first run: bake what is missing
    if (play) { g_quitOnEsc = true; startPlay(g_E.sc.spawn, g_E.sc.spawnYaw); }
    LARGE_INTEGER fq, t0, t1; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&t0); double acc = 0;
    while (g_running) {
        MSG msg; while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { if (msg.message == WM_QUIT) g_running = false; TranslateMessage(&msg); DispatchMessageA(&msg); } if (!g_running) break;
        QueryPerformanceCounter(&t1); float dt = (float)((t1.QuadPart - t0.QuadPart) / (double)fq.QuadPart); t0 = t1; dt = tmin(dt, .1f);
        RECT rc; GetClientRect(g_hwnd, &rc); int cw = tmax(1, (int)rc.right), ch = tmax(1, (int)rc.bottom);
        if (g_cv.w) { int s, ox, oy; g_P.placement(cw, ch, g_cv.w, g_cv.h, s, ox, oy); g_in.mx = (g_rawX - ox) / s; g_in.my = (g_rawY - oy) / s; }
        if (g_mode == 0) {
            if (IsIconic(g_hwnd)) { Sleep(30); continue; }
            g_Ed.frame(g_cv, cw, ch, dt);
            if (g_Ed.wantPlay) { g_Ed.wantPlay = false; if (g_Ed.playFromMouse) startPlay(g_Ed.playFrom, g_E.sc.spawnYaw); else startPlay(g_E.sc.spawn, g_E.sc.spawnYaw); }
        } else {
            // the game runs at 30 frames a second, like the original
            acc += dt; if (acc < 1 / 30.0 - .002) { Sleep(1); goto pump; } acc = tmin(acc - 1 / 30.0, 1 / 30.0);
            if (hit(VK_ESCAPE)) { if (g_quitOnEsc) { g_running = false; break; } g_mode = 0; g_Ed.say("back in the editor"); }
            else { g_G.update(1 / 30.0f); g_G.render(g_cv); }
            if (hit(VK_F12)) { CreateDirectoryA("test_results", 0); char fn[128]; snprintf(fn, sizeof fn, "test_results/shot_%u.png", (unsigned)GetTickCount()); writePng(fn, g_cv.px.data(), g_cv.w, g_cv.h, 3); g_G.say("screenshot saved"); }
        }
        if (g_cv.w) g_P.present(g_cv.px.data(), g_cv.w, g_cv.h);
        memset(g_in.hit, 0, sizeof g_in.hit); g_in.wheel = 0; g_in.lbHit = g_in.rbHit = g_in.lbUp = false;
        continue;
    pump:;
    }
    if (g_Ed.worker.joinable()) g_Ed.worker.join();
    if (g_log) fclose(g_log); return 0;
}
