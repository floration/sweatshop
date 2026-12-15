// OPERATION COPULATION - an astrophotography business simulator.
// Raw C++17 + Vulkan (loaded at runtime) + Win32. No external libraries.
#include "vk.h"
#include "screens2.h"
#include <windowsx.h>

static FILE* g_log = 0;
void logf_(const char* f, ...) { if (!g_log) return; va_list ap; va_start(ap, f); vfprintf(g_log, f, ap); va_end(ap); fputc('\n', g_log); fflush(g_log); }
void fatal(const char* f, ...) {
    char b[2048]; va_list ap; va_start(ap, f); vsnprintf(b, sizeof b, f, ap); va_end(ap);
    if (g_log) { fprintf(g_log, "FATAL: %s\n", b); fflush(g_log); }
    MessageBoxA(0, b, "Operation Copulation", MB_ICONERROR); ExitProcess(1);
}

static const int CW = 960, CH = 540;
static Canvas g_canvas; static Game g_game; static Presenter g_vk; static HWND g_hwnd; static bool g_quit = false, g_full = false; static WINDOWPLACEMENT g_wp = { sizeof(WINDOWPLACEMENT) };

// ------------------------------------------------------------ PNG writer (stored deflate, for the self-test screenshots)
static u32 crcTab[256];
static u32 crc32b(const u8* d, size_t n, u32 c = 0xFFFFFFFFu) { if (!crcTab[1]) for (u32 i = 0; i < 256; i++) { u32 k = i; for (int j = 0; j < 8; j++) k = k & 1 ? 0xEDB88320u ^ (k >> 1) : k >> 1; crcTab[i] = k; } for (size_t i = 0; i < n; i++) c = crcTab[(c ^ d[i]) & 255] ^ (c >> 8); return c; }
static void savePNG(const char* path, int w, int h, const u32* px) {
    std::vector<u8> raw; raw.reserve((w * 3 + 1) * h);
    for (int y = 0; y < h; y++) { raw.push_back(0); for (int x = 0; x < w; x++) { u32 c = px[y * w + x]; raw.push_back((u8)(c >> 16)); raw.push_back((u8)(c >> 8)); raw.push_back((u8)c); } }
    std::vector<u8> z = { 0x78, 0x01 };
    size_t pos = 0; while (pos < raw.size()) { size_t n = tmin((size_t)65535, raw.size() - pos); z.push_back(pos + n == raw.size() ? 1 : 0); z.push_back((u8)n); z.push_back((u8)(n >> 8)); z.push_back((u8)~n); z.push_back((u8)(~n >> 8)); z.insert(z.end(), raw.begin() + pos, raw.begin() + pos + n); pos += n; }
    u32 a = 1, b = 0; for (u8 v : raw) { a = (a + v) % 65521; b = (b + a) % 65521; } u32 ad = (b << 16) | a;
    z.push_back((u8)(ad >> 24)); z.push_back((u8)(ad >> 16)); z.push_back((u8)(ad >> 8)); z.push_back((u8)ad);
    FILE* f = fopen(path, "wb"); if (!f) return;
    auto be = [&](u32 v) { u8 q[4] = { (u8)(v >> 24), (u8)(v >> 16), (u8)(v >> 8), (u8)v }; fwrite(q, 1, 4, f); };
    auto chunk = [&](const char* t, const std::vector<u8>& d) { be((u32)d.size()); std::vector<u8> c(t, t + 4); c.insert(c.end(), d.begin(), d.end()); fwrite(c.data(), 1, c.size(), f); be(crc32b(c.data(), c.size()) ^ 0xFFFFFFFFu); };
    const u8 sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 }; fwrite(sig, 1, 8, f);
    std::vector<u8> ih = { (u8)(w >> 24), (u8)(w >> 16), (u8)(w >> 8), (u8)w, (u8)(h >> 24), (u8)(h >> 16), (u8)(h >> 8), (u8)h, 8, 2, 0, 0, 0 };
    chunk("IHDR", ih); chunk("IDAT", z); chunk("IEND", {});
    fclose(f);
}

// ------------------------------------------------------------ self-test: plays a career through the real game code
static void shot(const char* name) {
    g_in = Input(); frameUI(g_canvas, g_game);
    savePNG(fmt("test_results/%s.png", name).c_str(), CW, CH, g_canvas.px.data());
    LOG("shot %s", name);
}
static void runNight(int site, int target, int expIdx, int frames, int filter = 0) {
    Game& g = g_game;
    // pick a day when the target is up for a while
    for (int k = 0; k < 300 && hoursUp(target, g.day, site, 25) < 3.0f; k++) g.day++;
    beginNight(g, site, target);
    Night& n = g.night;
    n.paX *= 0.08f; n.paY *= 0.08f; n.paDone = true;
    n.focusPos = 0.004f; n.focusDone = true;
    n.plan.expIdx = expIdx; n.plan.untilDone = false; n.plan.count = frames; n.plan.filter = filter; n.plan.nDark = 20; n.plan.nFlat = 20; n.plan.nBias = 30;
    n.tool = NT_FRAME; n.previewDirty = true;
    shot(fmt("n_%s_frame", TARGETS[target].id).c_str());
    n.tool = NT_PLAN; shot(fmt("n_%s_plan", TARGETS[target].id).c_str());
    n.tool = NT_FOCUS; shot(fmt("n_%s_focus", TARGETS[target].id).c_str());
    startImaging(g);
    for (int i = 0; i < 400 && n.phase == OP_RUN; i++) { captureStep(g); if (i == 3) shot(fmt("n_%s_run", TARGETS[target].id).c_str()); }
    LOG("night %s day %d: project %d, frames %d/%d, phase %d", TARGETS[target].id, g.day, n.project, n.framesDone, n.framesPlanned, (int)n.phase);
    if (n.phase == OP_RUN) finishNight(g, "test stop");
    shot(fmt("n_%s_done", TARGETS[target].id).c_str());
    g.tab = TAB_DARK; g.darkProj = n.project; g.needStack = true; g.darkView = 0; n.phase = OP_PICK;
    g.stS = StackSettings(); g.stS.bgExtract = true;
    shot(fmt("d_%s_stack", TARGETS[target].id).c_str());
    g.darkView = 1; shot(fmt("d_%s_loupe", TARGETS[target].id).c_str());
    g.darkView = 2; shot(fmt("d_%s_sub", TARGETS[target].id).c_str());
    const Report& R = g.report;
    LOG("%s: frames %d, SNR %.2f, FWHM %.2f, ecc %.2f, fit %.2f, fill %.2f, colour %d, issues %d", TARGETS[target].name, R.nFrames, R.snr, R.fwhm, R.ecc, R.fit, R.fill, (int)R.color, (int)R.issues.size());
    for (auto& s : R.issues) LOG("   issue: %s", s.c_str());
    for (auto& s : R.notes) LOG("   note: %s", s.c_str());
    g.darkView = 0;
}
static void selfTest() {
    CreateDirectoryA("test_results", 0);
    g_log = fopen("test_results/log.txt", "w");
    g_savePath = "test_results/test.sav";
    Game& g = g_game; genJobs(g);
    shot("00_intro"); g.showIntro = false;
    shot("01_office");
    g.tab = TAB_SHOP; g.shopCat = 1; g.shopSel = 3; shot("02_shop");
    g.tab = TAB_BENCH; g.benchSel = 0; shot("03_bench_barn"); g.benchSel = 4; shot("03_bench_tec"); g.benchSel = 1; shot("03_bench_baht");
    g.tab = TAB_RIG; shot("04_rig");
    g.tab = TAB_OBSERVE; shot("05_pick");
    g.showPhysics = true; shot("06_physics"); g.showPhysics = false;
    // starter kit: moon and Orion from a tripod
    runNight(0, 0, 2, 12);
    runNight(0, 1, 15, 30);
    // trackers and a refractor
    g.money = 100000;
    for (int i = 0; i < NMOUNT; i++) g.ownMount[i] = true; for (int i = 0; i < NOPTIC; i++) g.ownOptic[i] = true; for (int i = 0; i < NCAMERA; i++) g.ownCam[i] = true;
    for (int i = 0; i < NFILTER; i++) g.ownFilter[i] = true; for (int i = 0; i < NACC; i++) g.ownAcc[i] = true;
    for (int i = 0; i < NDIY; i++) { g.diy.built[i] = true; g.diy.bp[i] = g.diy.param[i]; }
    g.diy.bp[0] = 228.5f; g.diy.bp[2] = 4; g.diy.bp[3] = 24; g.diy.bp[4] = 4; g.diy.bp[5] = 1.0f; g.diy.bp[6] = 6; g.diy.bp[1] = 2.5f;
    g.mount = 2; g.optic = 1; g.camera = 0; for (int i = 0; i < NACC; i++) g.accOn[i] = false;
    runNight(1, 3, 18, 24);                 // Pleiades, 135mm on star tracker
    g.mount = 4; g.optic = 3; g.camera = 2; g.accOn[ACC_GUIDER] = true; g.accOn[ACC_FLATTENER] = true; g.accOn[ACC_FLATPANEL] = true; g.accOn[ACC_DEW] = true;
    runNight(2, 5, 20, 30);                 // M42, 72ED + cooled OSC
    runNight(2, 4, 21, 30);                 // M31
    g.mount = 5; g.optic = 7; g.camera = 4; g.accOn[ACC_REDUCER] = true; g.accOn[ACC_WHEEL] = true;
    runNight(3, 8, 22, 30, 0);              // M51, SCT + mono
    g.optic = 6; g.accOn[ACC_REDUCER] = false;
    runNight(0, 10, 24, 24, 6);             // Horsehead in H-alpha from the backyard
    g.optic = 4; g.camera = 3; g.accOn[ACC_COMA] = true;
    runNight(3, 13, 22, 24, 2);             // Veil, Newtonian + dual band
    g.optic = 8; g.camera = 2;
    runNight(4, 12, 20, 24, 0);             // M57 with the RC
    LOG("done");
    fclose(g_log); g_log = 0;
}

// ------------------------------------------------------------ window
static void toCanvas(int x, int y) {
    g_in.mx = (int)((x - g_vk.vx) / g_vk.vw * CW); g_in.my = (int)((y - g_vk.vy) / g_vk.vh * CH);
}
static void toggleFull() {
    DWORD st = GetWindowLong(g_hwnd, GWL_STYLE);
    if (!g_full) {
        MONITORINFO mi = { sizeof mi };
        if (GetWindowPlacement(g_hwnd, &g_wp) && GetMonitorInfo(MonitorFromWindow(g_hwnd, MONITOR_DEFAULTTOPRIMARY), &mi)) {
            SetWindowLong(g_hwnd, GWL_STYLE, st & ~WS_OVERLAPPEDWINDOW);
            SetWindowPos(g_hwnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
        }
    } else {
        SetWindowLong(g_hwnd, GWL_STYLE, st | WS_OVERLAPPEDWINDOW); SetWindowPlacement(g_hwnd, &g_wp);
        SetWindowPos(g_hwnd, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
    }
    g_full = !g_full; g_vk.needRecreate = true;
}
static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_CLOSE: g_quit = true; return 0;
    case WM_SIZE: g_vk.needRecreate = true; return 0;
    case WM_MOUSEMOVE: toCanvas(GET_X_LPARAM(l), GET_Y_LPARAM(l)); return 0;
    case WM_LBUTTONDOWN: SetCapture(h); toCanvas(GET_X_LPARAM(l), GET_Y_LPARAM(l)); g_in.down = true; g_in.clicked = true; return 0;
    case WM_LBUTTONUP: ReleaseCapture(); g_in.down = false; g_in.released = true; return 0;
    case WM_RBUTTONDOWN: g_in.rclicked = true; return 0;
    case WM_MOUSEWHEEL: g_in.wheel += GET_WHEEL_DELTA_WPARAM(w) > 0 ? 1 : -1; return 0;
    case WM_KEYDOWN: case WM_SYSKEYDOWN:
        if (w == VK_F11 || (w == VK_RETURN && (GetKeyState(VK_MENU) & 0x8000))) { toggleFull(); return 0; }
        if (w < 256) g_in.kp[w] = true; return 0;
    case WM_SYSCHAR: return 0;
    }
    return DefWindowProcA(h, m, w, l);
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    g_font.init(); g_canvas.init(CW, CH);
    char exe[MAX_PATH]; GetModuleFileNameA(0, exe, MAX_PATH); std::string dir = exe; dir = dir.substr(0, dir.find_last_of("\\/") + 1);
    if (cmd && strstr(cmd, "--shots")) { SetCurrentDirectoryA(dir.c_str()); selfTest(); return 0; }
    g_savePath = dir + "operation-copulation.sav";
    if (!loadGame(g_game)) genJobs(g_game); else if (g_game.jobs.empty()) genJobs(g_game);
    SetProcessDPIAware();
    WNDCLASSA wc = {}; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.lpszClassName = "opcop"; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.hIcon = LoadIcon(0, IDI_APPLICATION);
    RegisterClassA(&wc);
    RECT wa; SystemParametersInfoA(SPI_GETWORKAREA, 0, &wa, 0);
    int sc = tmax(1, tmin((int)((wa.right - wa.left - 40) / CW), (int)((wa.bottom - wa.top - 60) / CH)));
    RECT r = { 0, 0, CW * sc, CH * sc }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, 0);
    int ww = r.right - r.left, wh = r.bottom - r.top;
    g_hwnd = CreateWindowA("opcop", "Operation Copulation", WS_OVERLAPPEDWINDOW, wa.left + (wa.right - wa.left - ww) / 2, wa.top + (wa.bottom - wa.top - wh) / 2, ww, wh, 0, 0, hi, 0);
    ShowWindow(g_hwnd, SW_SHOW);
    if (!(cmd && strstr(cmd, "--windowed"))) toggleFull();   // fullscreen gives a whole-number scale on 1080p/1440p/4K
    g_vk.init(g_hwnd, CW, CH);
    g_audio.start();
    LARGE_INTEGER fq, t0; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&t0);
    while (!g_quit) {
        MSG msg; while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); }
        if (g_quit) break;
        LARGE_INTEGER t1; QueryPerformanceCounter(&t1); g_dt = clampf((float)(t1.QuadPart - t0.QuadPart) / fq.QuadPart, 0.001f, 0.1f); t0 = t1;
        if (IsIconic(g_hwnd)) { Sleep(30); continue; }
        frameUI(g_canvas, g_game);
        g_vk.present(g_canvas.px.data());
        g_in.clicked = g_in.rclicked = g_in.released = false; g_in.wheel = 0; memset(g_in.kp, 0, sizeof g_in.kp);
    }
    saveGame(g_game);
    g_audio.stop();
    return 0;
}
