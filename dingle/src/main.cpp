// The Dingle - a survey. Win32 + raw Vulkan, no libraries.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include "game.h"

static Renderer R; static Canvas C; static Audio A; static Game G; static Input INP;
static HWND hwnd; static bool active = true, fullscreen = false, resized = false; static WINDOWPLACEMENT prevPlace = { sizeof prevPlace };

static void toggleFullscreen() {
    DWORD st = GetWindowLong(hwnd, GWL_STYLE);
    if (!fullscreen) {
        MONITORINFO mi = { sizeof mi };
        if (GetWindowPlacement(hwnd, &prevPlace) && GetMonitorInfo(MonitorFromWindow(hwnd, MONITOR_DEFAULTTOPRIMARY), &mi)) {
            SetWindowLong(hwnd, GWL_STYLE, st & ~WS_OVERLAPPEDWINDOW);
            SetWindowPos(hwnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
        }
    } else {
        SetWindowLong(hwnd, GWL_STYLE, st | WS_OVERLAPPEDWINDOW);
        SetWindowPlacement(hwnd, &prevPlace);
        SetWindowPos(hwnd, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
    }
    fullscreen = !fullscreen;
}

static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_CLOSE: PostQuitMessage(0); return 0;
    case WM_SIZE: resized = true; return 0;
    case WM_ACTIVATE: active = LOWORD(w) != WA_INACTIVE; if (!active) { memset(INP.down, 0, sizeof INP.down); INP.lmb = INP.rmb = false; } return 0;
    case WM_KEYDOWN: case WM_SYSKEYDOWN:
        if (w == VK_F11 || (w == VK_RETURN && (GetKeyState(VK_MENU) & 0x8000))) { if (!(l & (1 << 30))) toggleFullscreen(); return 0; }
        if (w < 256) { if (!INP.down[w]) INP.hit[w] = true; INP.down[w] = true; }
        if (m == WM_SYSKEYDOWN && w == VK_F4) PostQuitMessage(0);
        return 0;
    case WM_KEYUP: case WM_SYSKEYUP: if (w < 256) INP.down[w] = false; return 0;
    case WM_LBUTTONDOWN: INP.lmb = true; INP.lmbHit = true; SetCapture(h); return 0;
    case WM_LBUTTONUP: INP.lmb = false; ReleaseCapture(); return 0;
    case WM_RBUTTONDOWN: INP.rmb = true; return 0;
    case WM_RBUTTONUP: INP.rmb = false; return 0;
    case WM_INPUT: {
        RAWINPUT ri; UINT sz = sizeof ri;
        if (GetRawInputData((HRAWINPUT)l, RID_INPUT, &ri, &sz, sizeof(RAWINPUTHEADER)) != (UINT)-1 && ri.header.dwType == RIM_TYPEMOUSE && !(ri.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE)) {
            INP.mdx += (float)ri.data.mouse.lLastX; INP.mdy += (float)ri.data.mouse.lLastY;
        }
        break;
    }
    case WM_SETCURSOR: if (LOWORD(l) == HTCLIENT && active && !G.paused) { SetCursor(0); return TRUE; } break;
    }
    return DefWindowProcW(h, m, w, l);
}

// ---------------- self-test screenshots (build.bat runs this when selftest.flag exists) ----------------
static uint32_t crcT[256];
static uint32_t crc(const uint8_t* d, size_t n, uint32_t c = 0xffffffffu) {
    if (!crcT[1]) for (uint32_t i = 0; i < 256; i++) { uint32_t x = i; for (int k = 0; k < 8; k++) x = (x & 1) ? 0xedb88320u ^ (x >> 1) : x >> 1; crcT[i] = x; }
    for (size_t i = 0; i < n; i++) c = crcT[(c ^ d[i]) & 255] ^ (c >> 8);
    return c;
}
static void writePng(const char* path, const std::vector<uint8_t>& bgra, int w, int h, int div) {
    int ow = w / div, oh = h / div;
    std::vector<uint8_t> raw; raw.reserve((size_t)(ow * 3 + 1) * oh);
    for (int y = 0; y < oh; y++) {
        raw.push_back(0);
        for (int x = 0; x < ow; x++) {
            int s[3] = { 0, 0, 0 };
            for (int j = 0; j < div; j++) for (int i = 0; i < div; i++) { const uint8_t* p = &bgra[((size_t)(y * div + j) * w + (x * div + i)) * 4]; s[0] += p[2]; s[1] += p[1]; s[2] += p[0]; }
            for (int k = 0; k < 3; k++) raw.push_back((uint8_t)(s[k] / (div * div)));
        }
    }
    std::vector<uint8_t> z; z.push_back(0x78); z.push_back(0x01);
    size_t pos = 0; uint32_t a1 = 1, a2 = 0;
    for (uint8_t b : raw) { a1 = (a1 + b) % 65521; a2 = (a2 + a1) % 65521; }
    while (pos < raw.size()) {
        size_t n = raw.size() - pos; if (n > 65535) n = 65535;
        z.push_back(pos + n == raw.size() ? 1 : 0); z.push_back(n & 255); z.push_back((n >> 8) & 255); z.push_back(~n & 255); z.push_back((~n >> 8) & 255);
        z.insert(z.end(), raw.begin() + pos, raw.begin() + pos + n); pos += n;
    }
    uint32_t ad = (a2 << 16) | a1; z.push_back(ad >> 24); z.push_back(ad >> 16); z.push_back(ad >> 8); z.push_back(ad);
    FILE* f = fopen(path, "wb"); if (!f) return;
    const uint8_t sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 }; fwrite(sig, 1, 8, f);
    auto chunk = [&](const char* t, const std::vector<uint8_t>& d) {
        uint8_t l[4] = { (uint8_t)(d.size() >> 24), (uint8_t)(d.size() >> 16), (uint8_t)(d.size() >> 8), (uint8_t)d.size() }; fwrite(l, 1, 4, f);
        std::vector<uint8_t> td(t, t + 4); td.insert(td.end(), d.begin(), d.end()); fwrite(td.data(), 1, td.size(), f);
        uint32_t c = crc(td.data(), td.size()) ^ 0xffffffffu; uint8_t cb[4] = { (uint8_t)(c >> 24), (uint8_t)(c >> 16), (uint8_t)(c >> 8), (uint8_t)c }; fwrite(cb, 1, 4, f);
    };
    std::vector<uint8_t> ih = { (uint8_t)(ow >> 24), (uint8_t)(ow >> 16), (uint8_t)(ow >> 8), (uint8_t)ow, (uint8_t)(oh >> 24), (uint8_t)(oh >> 16), (uint8_t)(oh >> 8), (uint8_t)oh, 8, 2, 0, 0, 0 };
    chunk("IHDR", ih); chunk("IDAT", z); chunk("IEND", std::vector<uint8_t>());
    fclose(f);
}
static FILE* slog;
static void aimAt(float x, float y, float z) {
    V3 e = G.eye(); float dx = x - e.x, dz = z - e.z, hd = len2(dx, dz);
    G.yaw = (float)atan2(dx, dz); G.pitch = atanf((y + G.curvK() * hd * hd - e.y) / hd);
}
static void standAt(int st, float off = 1.2f) { G.Sv = G.S; G.px = STATIONS[st].x + off; G.pz = STATIONS[st].z; G.py = G.ground(G.px, G.pz); }
static void doReading(int from, int to) {
    standAt(from); float g = G.ground(STATIONS[to].x, STATIONS[to].z);
    aimAt(STATIONS[to].x, g + 1.4f, STATIONS[to].z); G.scopeT = 1; G.takeReading(); G.scopeT = 0;
    fprintf(slog, "  read %s->%s: %s  S=%.3f depth=%.2f  toast='%s'\n", STATIONS[from].name, STATIONS[to].name, G.rd[G.day].empty() ? "-" : dms(G.rd[G.day].back().brg).c_str(), G.S, G.depth(), G.toast.c_str());
}
static void doTriangle() {
    const int* t = TRI[G.day - 1];
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) if (i != j) doReading(t[i], t[j]);
    fprintf(slog, "day %d sum=%s predicted(day3)=%s\n", G.day, dms(G.triSum(G.day)).c_str(), G.prefilled.c_str());
}
static void runShots() {
    CreateDirectoryA("shots", 0);
    slog = fopen("shots/log.txt", "w");
    std::vector<uint8_t> img;
    auto shot = [&](const char* name) {
        G.Sv = G.S;
        for (int k = 0; k < 3; k++) {
            R.waitFrame(); G.fillUniforms(R.ubMap, (float)R.ext.width / R.ext.height); G.uiKey = "#"; G.drawUI(0.016f);
            R.frame(k == 2 ? &img : 0);
        }
        char p[128]; sprintf(p, "shots/%s.png", name); writePng(p, img, R.ext.width, R.ext.height, 1);
        fprintf(slog, "shot %s: pos %.1f %.1f %.1f yaw %.2f S %.2f K %.5f depth %.1f hollis %.1f %.1f vis %d props %d\n", name, G.px, G.py, G.pz, G.yaw, G.S, G.curvK(), G.depth(), G.hx, G.hz, (int)G.hVisible, (int)R.ubMap->counts[0]);
    };
    G.reset(); G.modeT = 3; G.fadeBlack = 0; shot("00_title");
    G.mode = M_LETTER; G.modeT = 3; shot("01_letter");
    G.mode = M_PLAY; G.startDay(1); G.fadeBlack = 0; G.bannerT = 5; shot("02_day1_rim");
    G.bannerT = 0;
    G.px = 0; G.pz = 60; G.py = G.ground(0, 60); aimAt(STATIONS[2].x, G.ground(STATIONS[2].x, STATIONS[2].z) + 1, STATIONS[2].z); G.pitch = -0.05f; shot("03_day1_floor");
    standAt(0); aimAt(STATIONS[1].x, G.ground(STATIONS[1].x, STATIONS[1].z) + 1.4f, STATIONS[1].z); G.scopeT = 1; shot("04_day1_scope_S2"); G.scopeT = 0;
    { float hy = G.ground(G.hx, G.hz); G.px = G.hx + 3.0f; G.pz = G.hz + 2.0f; G.py = G.ground(G.px, G.pz); G.hyaw = -(float)atan2(G.px - G.hx, G.pz - G.hz); aimAt(G.hx, hy + 1.4f, G.hz); shot("05_hollis_close");
      G.px = G.hx + 2.5f; G.pz = G.hz; G.py = G.ground(G.px, G.pz); G.eyeH = 0.35f; G.hyaw = -(float)atan2(G.px - G.hx, G.pz - G.hz); aimAt(G.hx, hy + 0.3f, G.hz); shot("05b_feet"); G.eyeH = 1.62f; }
    doTriangle();
    G.book = B_MINE; G.bookDay = 1; shot("06_book_day1"); G.book = B_NONE;
    G.mode = M_SLEEP; G.sleepT = 0; G.sleepFrom = 1; for (int i = 0; i < 300; i++) G.update(0.016f, INP); shot("07_sleep"); for (int i = 0; i < 300; i++) G.update(0.016f, INP);
    fprintf(slog, "after sleep: mode %d day %d S %.3f stakes %d\n", (int)G.mode, G.day, G.S, (int)G.stakes.size());
    G.mode = M_PLAY; G.fadeBlack = 0;
    shot("08_day2_wake_hut");
    G.px = HUT_X + 0.5f; G.pz = HUT_Z - 1.0f; G.yaw = 1.6f; G.pitch = -0.35f; shot("09_hut_inside");
    doTriangle();
    standAt(2, 2); aimAt(0, G.ground(0, 0), 0); G.pitch = 0.0f; shot("10_day2_from_S3");
    {   // through the scope, the head goes over
        float hy = G.ground(G.hx, G.hz); G.px = G.hx + 18; G.pz = G.hz + 10; G.py = G.ground(G.px, G.pz);
        G.hyaw = -(float)atan2(G.px - G.hx, G.pz - G.hz); G.hTilt = 0.38f; G.hVisible = true;
        aimAt(G.hx, hy + 1.5f, G.hz); G.scopeT = 1; shot("10b_hollis_tilt_scope"); G.scopeT = 0; G.hTilt = 0;
        fprintf(slog, "paces so far %d, legs %d, stride %.3f\n", G.paces, (int)G.legs.size(), G.strideK());
        G.otherInst = true; G.oiX = -62; G.oiZ = 44; G.px = G.oiX + 3; G.pz = G.oiZ - 3; G.py = G.ground(G.px, G.pz);
        G.oiYaw = (float)atan2(G.px - G.oiX, G.pz - G.oiZ); aimAt(G.oiX, G.ground(G.oiX, G.oiZ) + 1.3f, G.oiZ); G.interact(); shot("10c_other_instrument");
    }
    G.book = B_MINE; G.bookDay = 2; shot("11_book_day2"); G.book = B_NONE;
    G.book = B_HIS; G.hisPage = 0; shot("12_his_book"); G.hisPage = 1; shot("13_his_book2"); G.book = B_NONE;
    {   // second run: the book on the table, and the letter, remember the first
        Game::PrevRun keep = G.prev;
        G.prev.have = true; G.prev.runs = 1; G.prev.ending = 0; G.prev.dayReached = 2; G.prev.user = "observer"; G.prev.lookBehind = 14;
        G.prev.sums[1] = "180\xC2\xB0" "00'07\""; G.prev.floors[1] = 29.32f; G.prev.sums[2] = "180\xC2\xB0" "58'12\""; G.prev.floors[2] = 34.35f;
        G.prev.lines = { "Observer turned to look behind: 14 times.", "Observer slept 0 h 00 min.", "Paces, observer: 412.   Paces, other: 413." };
        G.book = B_HIS; G.hisPage = 0; shot("12b_his_book_prev"); G.book = B_NONE;
        Mode m = G.mode; G.mode = M_LETTER; shot("01b_letter_prev"); G.mode = m;
        G.prev = keep;
    }
    if (!G.stakes.empty()) { G.tagIdx = 0; G.book = B_TAG; shot("14_tag"); G.book = B_NONE; }
    G.startDay(3); G.fadeBlack = 0; G.mode = M_PLAY;
    G.book = B_MINE; G.bookDay = 3; shot("15_book_day3_prefilled"); G.book = B_NONE;
    doTriangle();
    G.px = -10; G.pz = -40; G.py = G.ground(G.px, G.pz); G.yaw = 0.3f; G.pitch = 0.05f; shot("16_day3_view");
    {   // he is behind you: face away from him, let the rule place him, then turn round
        G.hVisible = true; G.dayT = 60; G.followCool = 0;
        G.yaw = (float)atan2(G.hx - G.px, G.hz - G.pz) + PI * 0.5f; G.pitch = 0;
        G.updateHollis(0.016f);
        fprintf(slog, "follow: hStation %d at %.1f %.1f dist %.1f\n", G.hStation, G.hx, G.hz, len2(G.hx - G.px, G.hz - G.pz));
        { V3 f = G.fwd(); float bx = G.px - f.x * 21, bz = G.pz - f.z * 21, by = G.ground(bx, bz);
          fprintf(slog, "follow dbg: behind %.1f %.1f los %d onscreen %d hereSeen %d carrying %d\n", bx, bz, (int)G.losClear(G.eye(), bx, by + 1.6f, bz), (int)G.onScreen(bx, by + 1.2f, bz, 25, true),
                  (int)G.onScreen(G.hx, G.ground(G.hx, G.hz) + 1.2f, G.hz, 15), (int)G.carrying); }
        G.yaw += PI; if (G.yaw > PI) G.yaw -= 2 * PI; G.pitch = -0.03f;
        G.updateHollis(0.016f);
        fprintf(slog, "follow: seen %d silence %.1f ledger '%s'\n", (int)G.followSeen, G.silenceT, G.ledger[3].empty() ? "" : G.ledger[3].back().s.c_str());
        shot("16c_behind_you");
        // circle him: the head stays on you
        G.px = G.hx + 6; G.pz = G.hz - 3; G.py = G.ground(G.px, G.pz); G.hHead = (float)wrap180((-(float)atan2(G.px - G.hx, G.pz - G.hz) - G.hyaw) * 180 / PI) * PI / 180;
        aimAt(G.hx, G.ground(G.hx, G.hz) + 1.6f, G.hz); G.scopeT = 0.6f; shot("16d_head_follows"); G.scopeT = 0;
        G.hStation = 1; G.hHead = 0; G.placeHollisAt(1);
    }
    G.startDay(4); G.fadeBlack = 0; G.mode = M_PLAY;
    G.px = 30; G.pz = 50; G.py = G.ground(G.px, G.pz); aimAt(G.hx, G.ground(G.hx, G.hz) + 1.4f, G.hz); shot("17_day4_hollis");
    G.pitch = 0.75f; shot("18_day4_up");
    G.pitch = 0.0f; G.yaw = 2.4f; shot("19_day4_horizon");
    G.book = B_MINE; G.bookDay = 4; shot("20_book_day4"); G.book = B_NONE;
    G.px = 17; G.pz = 12; G.py = G.ground(G.px, G.pz);   // a usual place to finish: on the floor, near the stream
    aimAt(G.hx, G.ground(G.hx, G.hz) + 1.4f, G.hz); G.scopeT = 1; shot("21_day4_scope");
    G.takeReading(); fprintf(slog, "final: ending %d finalT %.2f\n", (int)G.ending, G.finalT);
    while (G.finalT < 6.0f) G.update(0.02f, INP);
    fprintf(slog, "final cam: cam %.1f %.1f %.1f  obs %.1f %.1f  headTarget %.2f  fadeBlack %.2f\n", G.camP.x, G.camP.y, G.camP.z, G.obsX, G.obsZ, G.obsHeadTarget, G.fadeBlack);
    G.fadeBlack = 0; shot("21b_final_view");
    while (G.finalT < 12.2f) G.update(0.02f, INP);
    G.fadeBlack = 0; shot("21c_final_turned");
    fprintf(slog, "final turned: obsHead %.2f finalT %.2f\n", G.obsHead, G.finalT);
    {   // close look at the figure, from where the far camera is, but 3 m off
        V3 keepP = G.camP, keepD = G.camD; float keepH = G.obsHead, keepS = G.scopeT;
        float dx = G.camP.x - G.obsX, dz = G.camP.z - G.obsZ, dl = len2(dx, dz); dx /= dl; dz /= dl;
        G.camP = v3(G.obsX + dx * 3.0f, G.ground(G.obsX + dx * 3.0f, G.obsZ + dz * 3.0f) + 1.2f, G.obsZ + dz * 3.0f);
        G.camD = norm(v3(G.obsX, G.ground(G.obsX, G.obsZ) + 1.5f, G.obsZ) - G.camP); G.scopeT = 0;
        G.obsHead = 0; shot("21d_obs_close"); G.obsHead = keepH; shot("21e_obs_close_turned");
        G.camP = keepP; G.camD = keepD; G.scopeT = keepS;
    }
    while (G.mode == M_PLAY) G.update(0.02f, INP);
    fprintf(slog, "after final: mode %d ending %d\n", (int)G.mode, (int)G.ending);
    G.camOverride = false;
    G.mode = M_ENDING; G.endT = 5; shot("22_end_fixed");
    G.ending = E_UNMEASURED; shot("23_end_unmeasured");
    G.ending = E_LEFT; shot("24_end_left");
    // rim whiteout check: day 2 carrying near rim
    G.reset(); G.mode = M_PLAY; G.startDay(1); G.S = 0.5f; G.fadeBlack = 0; G.px = 0; G.pz = 140; G.yaw = 0; G.pitch = 0; G.py = G.ground(0, 140); shot("25_rim_fog");
    G.paused = true; shot("26_paused");
    {   // walk S1 -> S2 on a shallow day, then back on a deep one: same ground, more paces
        G.paused = false; G.reset(); G.mode = M_PLAY; G.startDay(1); G.fadeBlack = 0;
        auto walk = [&](int from, int to) {
            standAt(from, 0.5f); G.lastAt = from; G.legFrom = -1;
            for (int i = 0; i < 6000 && G.atStation() != to; i++) {
                G.yaw = (float)atan2(STATIONS[to].x - G.px, STATIONS[to].z - G.pz); G.pitch = 0;
                INP.down['W'] = true; G.update(0.02f, INP); memset(INP.hit, 0, sizeof INP.hit);
            }
            INP.down['W'] = false;
            fprintf(slog, "walk %s->%s at S %.2f: arrived %d paces total %d toast '%s' last note '%s'\n", STATIONS[from].name, STATIONS[to].name, G.S, (int)(G.atStation() == to), G.paces, G.toast.c_str(),
                    G.ledger[G.day].empty() ? "" : G.ledger[G.day].back().s.c_str());
        };
        walk(0, 1);
        G.S = G.Sv = 0.85f; walk(1, 0);
    }
    { static Audio meas; meas.initState(); meas.measure(slog); }
    fclose(slog);
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    bool shots = strstr(cmd, "--shots") != 0;
    SetProcessDPIAware();
    WNDCLASSW wc = {}; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.lpszClassName = L"dingle"; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.hIcon = LoadIcon(0, IDI_APPLICATION);
    RegisterClassW(&wc);
    RECT r = { 0, 0, 1280, 720 }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, 0);
    hwnd = CreateWindowW(L"dingle", L"The Dingle", WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, 0, 0, hi, 0);
    RAWINPUTDEVICE rid = { 1, 2, 0, hwnd }; RegisterRawInputDevices(&rid, 1, sizeof rid);
    R.init(hi, hwnd);
    RECT cr; GetClientRect(hwnd, &cr); R.createSwap(cr.right, cr.bottom);
    C.init((uint8_t*)R.uiMap);
    G.R = &R; G.C = &C; G.A = &A;
    g_rng = (uint32_t)GetTickCount() | 1;
    {   // the field book is kept outside the game folder, under the user's local app data
        char b[MAX_PATH] = {}; DWORD n = GetEnvironmentVariableA("LOCALAPPDATA", b, MAX_PATH);
        std::string dir = (n > 0 && n < MAX_PATH) ? std::string(b) + "\\TheDingle" : std::string(".");
        CreateDirectoryA(dir.c_str(), 0);
        G.savePath = dir + "\\fieldbook.txt";
    }
    if (shots) { G.noSave = true; g_rng = 12345; static Audio silent; silent.initState(); G.A = &silent; runShots(); vkDeviceWaitIdle(R.dev); return 0; }
    A.init();
    G.reset();
    LARGE_INTEGER freq, last, now; QueryPerformanceFrequency(&freq); QueryPerformanceCounter(&last);
    bool running = true;
    while (running) {
        MSG msg;
        while (PeekMessageW(&msg, 0, 0, 0, PM_REMOVE)) { if (msg.message == WM_QUIT) running = false; TranslateMessage(&msg); DispatchMessageW(&msg); }
        if (!running) break;
        QueryPerformanceCounter(&now); float dt = (float)(now.QuadPart - last.QuadPart) / freq.QuadPart; last = now; if (dt > 0.05f) dt = 0.05f;
        if (resized) { RECT c2; GetClientRect(hwnd, &c2); if (c2.right > 0 && c2.bottom > 0) { R.resize(c2.right, c2.bottom); resized = false; } }
        if (IsIconic(hwnd)) { Sleep(30); continue; }
        // capture the mouse while playing
        bool capture = active && !G.paused;
        if (capture) { RECT wr; GetClientRect(hwnd, &wr); POINT a = { wr.left, wr.top }, b = { wr.right, wr.bottom }; ClientToScreen(hwnd, &a); ClientToScreen(hwnd, &b); RECT clip = { a.x, a.y, b.x, b.y }; ClipCursor(&clip); }
        else ClipCursor(0);
        if (!active) { INP.mdx = INP.mdy = 0; if (G.mode == M_PLAY && !G.paused && G.finalT < 0) G.paused = true; }
        if ((G.mode == M_TITLE || G.mode == M_ENDING) && INP.hit[VK_ESCAPE]) running = false;
        // keep the frame rate up on slow GPUs by lowering the raymarch resolution
        static float acc = 0; static int frames = 0; acc += dt; frames++;
        if (acc > 2.5f) {
            float avg = acc / frames; acc = 0; frames = 0;
            if (avg > 1.0f / 40 && R.renderScale > 0.3f) { R.renderScale -= 0.08f; resized = true; }
            else if (avg < 1.0f / 75 && R.renderScale < 0.62f) { R.renderScale += 0.04f; resized = true; }
        }
        G.update(dt, INP);
        if (G.quitReq) running = false;
        memset(INP.hit, 0, sizeof INP.hit); INP.mdx = INP.mdy = 0; INP.lmbHit = false;
        R.waitFrame();
        G.fillUniforms(R.ubMap, (float)R.ext.width / R.ext.height);
        G.drawUI(dt);
        if (!R.frame(0)) resized = true;
    }
    ClipCursor(0);
    if (G.mode == M_PLAY || G.mode == M_SLEEP) G.saveRun(0);   // stopping is also an entry
    A.shutdown();
    vkDeviceWaitIdle(R.dev);
    return 0;
}
