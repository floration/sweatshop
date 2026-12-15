// car - sphere-based vehicle physics prototype.
// Modules (each only reads the ones above it):
//   world.h              test lot, colliders, ground queries, cones
//   sphere_body.h        the one physics body: a rolling ball (movement, collisions, momentum, velocity)
//   vehicle_controller.h car handling on top of the ball: heading, grip model, drifting, steering
//   vehicle_rig.h        the visual Car04 model posed from the ball + controller (never feeds back)
//   camera.h, effects.h, debug_viz.h, audio.h, menu.h (F1 tuning over tweak.h)
#include "debug_viz.h"
#include "audio.h"
#include "menu.h"

static SphereBody g_ball; static VehicleController g_ctrl; static VisualRig g_rig; static ChaseCam g_cam3; static Effects g_fxs; static DebugState g_dbgs;
static float g_timeScale = 1.0f, g_slowmo = 0;
static float g_driftChain = 0, g_driftTimer = 0, g_driftBank = 0, g_driftTotal = 0, g_bankShowT = 0; static bool g_driftCrashed = false;
static float g_physAcc = 0;
static const float PHYS_DT = 1.0f / 240.0f;

// ---------------------------------------------------------------- spawn / reset
static float g_wreckT = 0;                     // > 0 while the car is a fireball, counting down to the respawn
static int g_wrecks = 0;
struct SafePt { V3 p; float yaw, t; };
static std::vector<SafePt> g_safe; static float g_safeAcc = 0, g_takeoffT = -100, g_clock = 0; static bool g_wasAir = false;
static void spawnAt(V3 p, float yaw) {
    g_ball = SphereBody(); g_ball.p = v3(p.x, g_sp.radius + 0.05f, p.z); g_ball.v = v3(0, 0, 0);
    g_ctrl = VehicleController(); g_ctrl.yaw = yaw;
    g_rig = VisualRig(); g_cam3.init = false;
    g_driftChain = 0; g_driftTimer = 0; g_wreckT = 0; g_wasAir = false;
}
static void resetCar() { spawnAt(v3(0, 0, 4), 0); g_safe.clear(); }
// respawn on flat ground about a second before the jump that killed you, facing the same way
static void respawnAfterWreck() {
    const SafePt* best = 0;
    for (auto& s : g_safe) if (s.t <= g_takeoffT - 1.0f) best = &s;
    if (!best && !g_safe.empty()) best = &g_safe.front();
    if (best) { SafePt s = *best; spawnAt(s.p, s.yaw); } else spawnAt(v3(0, 0, 4), 0);
}
static void trackSafePoints(float dt) {
    g_clock += dt;
    if (g_ctrl.inAir && !g_wasAir) g_takeoffT = g_clock;
    g_wasAir = g_ctrl.inAir;
    g_safeAcc += dt;
    bool flat = g_ctrl.t.grounded && !g_ctrl.inAir && !g_ctrl.tumbling && g_ball.groundN.y > 0.995f && g_ball.p.y < g_sp.radius + 0.15f;
    if (flat && g_safeAcc > 0.2f) {
        g_safeAcc = 0; g_safe.push_back({ g_ball.p, g_ctrl.yaw, g_clock });
        if (g_safe.size() > 300) g_safe.erase(g_safe.begin(), g_safe.begin() + 100);
    }
}

// ---------------------------------------------------------------- gamepad (XInput loaded at runtime)
struct XGamepad { WORD wButtons; BYTE bLeftTrigger, bRightTrigger; SHORT sThumbLX, sThumbLY, sThumbRX, sThumbRY; };
struct XState { DWORD dwPacketNumber; XGamepad Gamepad; };
typedef DWORD(WINAPI* XInputGetState_t)(DWORD, XState*);
static XInputGetState_t g_xget = 0; static WORD g_padPrev = 0; static bool g_padOk = false;
static void padInit() {
    const char* dlls[] = { "xinput1_4.dll", "xinput1_3.dll", "xinput9_1_0.dll" };
    for (auto d : dlls) { HMODULE m = LoadLibraryA(d); if (m) { g_xget = (XInputGetState_t)(void*)GetProcAddress(m, "XInputGetState"); if (g_xget) return; } }
}
static bool padRead(XGamepad& g) {
    if (!g_xget) return false; XState s = {}; if (g_xget(0, &s) != 0) return false; g = s.Gamepad; return true;
}

static float gpSettings[2] = { 0.15f, 1.0f };   // stick deadzone, stick curve
static void registerInputTweaks() {
    const char* P = "STEERING";
    tw(P, "stick deadzone", &gpSettings[0], 0, 0.5f, 0.01f, "Gamepad stick deadzone.");
    tw(P, "stick curve", &gpSettings[1], 0.5f, 3, 0.05f, "Gamepad steering curve: 1 linear, higher = finer near centre.");
}

// ---------------------------------------------------------------- HUD
static void drawHud(float dt) {
    const CarTelemetry& t = g_ctrl.t;
    // speed + state, bottom right
    float x = UIW - 120, y = UIH - 44;
    uiFrame(x - 6, y - 6, 120, 44, C_PANEL, rgba(1, 1, 1, 0.12f));
    char b[64]; snprintf(b, sizeof b, "%3.0f", fabsf(t.speed) * 3.6f);
    uiText(x, y, "KM/H", C_DIM); uiTextR(x + 108, y, C_WHITE, b);
    int st = carState(t); uiText(x, y + 14, STATE_NAMES[st], STATE_COLS[st]);
    uiBar(x, y + 28, 108, 4, fabsf(t.speed) / std::max(g_cp.topSpeed, 1.0f), rgba(0.4f, 0.7f, 1.0f, 0.9f));
    if (t.drifting || g_driftTimer > 0) { snprintf(b, sizeof b, "%+.0f", t.beta / DEG); uiTextR(x + 108, y + 14, C_ORG, b); }
    // drift chain, top centre
    if (g_driftChain > 1) { snprintf(b, sizeof b, "DRIFT  %.0f", g_driftChain); uiTextC(UIW * 0.5f, 18, C_ORG, b); uiBar(UIW * 0.5f - 40, 32, 80, 3, g_driftTimer / 1.5f, C_ORG); }
    if (g_bankShowT > 0) { g_bankShowT -= dt; snprintf(b, sizeof b, g_driftCrashed ? "CRASHED  -%.0f" : "+%.0f", g_driftBank); uiTextC(UIW * 0.5f, 40, g_driftCrashed ? C_RED : C_YEL, b); }
    if (g_ctrl.trickTimer > 0) {
        if (g_ctrl.flips > 1) snprintf(b, sizeof b, "FLIP x%d!", g_ctrl.flips); else snprintf(b, sizeof b, "FLIP!");
        uiTextC(UIW * 0.5f, 56, C_YEL, b);
    }
    if (g_fxs.flash > 0) uiRect(0, 0, UIW, UIH, rgba(1.0f, 0.75f, 0.4f, g_fxs.flash * g_fxs.flash * 0.55f));
    if (g_ctrl.tumbling || g_wreckT > 0) uiTextC(UIW * 0.5f, 56, C_RED, "WRECKED");
    if (g_wreckT > 0) { snprintf(b, sizeof b, "RESPAWN IN %.1f", g_wreckT); uiTextC(UIW * 0.5f, 70, C_DIM, b); }
    if (g_driftTotal > 0) { snprintf(b, sizeof b, "SCORE %.0f", g_driftTotal); uiTextR(UIW - 8, UIH - 60, C_DIM, b); }
    if (g_slowmo > 0.5f || fabsf(g_timeScale - 1) > 0.01f) { snprintf(b, sizeof b, "TIME x%.2f", g_slowmo > 0.5f ? 0.25f : g_timeScale); uiText(8, UIH - 58, b, C_YEL); }
    if (!g_menu.open) {
        uiText(8, UIH - 30, "WASD/ARROWS DRIVE  SPACE HANDBRAKE  R RESET  C CAMERA", C_DIM);
        uiText(8, UIH - 17, "F1 TUNING  F2 VECTORS  F3 SPHERE  F4 TRAIL  M SLOW-MO", C_DIM);
        if (g_padOk) uiText(8, UIH - 43, "PAD: RT GAS  LT BRAKE  A HANDBRAKE  Y RESET  BACK CAMERA", C_DIM);
    }
    // labels next to the debug arrows
    if (g_dbg.vectors > 0.5f && t.speed > 1 && !g_menu.open) {
        float ux, uy; V3 p = g_rig.pos + v3(0, 1.55f, 0) + fwdOf(g_ctrl.yaw + t.beta * 0.5f) * (2.6f * g_dbg.scale);
        if (projectUI(g_pc, p, ux, uy)) { snprintf(b, sizeof b, "%.1f", t.beta / DEG); uiText(ux + 4, uy - 4, b, C_YEL); }
    }
}

static void updateDriftScore(float dt) {
    const CarTelemetry& t = g_ctrl.t;
    float imp = len(g_ball.lastImpulse);
    if (t.drifting && t.speed > 8 && t.grounded) {
        g_driftChain += dt * t.speed * fabsf(t.beta) / DEG * 0.12f; g_driftTimer = 1.5f;
    } else if (g_driftTimer > 0) {
        g_driftTimer -= dt;
        if (g_driftTimer <= 0 && g_driftChain < 10) g_driftChain = 0;   // tiny wiggles don't count
        if (g_driftTimer <= 0 && g_driftChain >= 10) { g_driftBank = g_driftChain; g_driftTotal += g_driftChain; g_driftChain = 0; g_bankShowT = 1.6f; g_driftCrashed = false; }
    }
    if (imp > 4 && g_driftChain > 1) { g_driftBank = g_driftChain; g_driftChain = 0; g_driftTimer = 0; g_bankShowT = 1.6f; g_driftCrashed = true; }
}

// ---------------------------------------------------------------- scripted run for --shots
struct ShotReq { float t; const char* name; int cam; bool vectors, sphere, trail, menu; int menuPage; };
static const ShotReq g_shotList[] = {
    { 2.6f, "01_launch_chase", 0, true, false, false, false, 0 },
    { 4.2f, "02_drift_entry", 0, true, false, false, false, 0 },
    { 5.4f, "03_drift_held", 0, true, false, true, false, 0 },
    { 6.2f, "04_drift_topdown", 2, true, false, true, false, 0 },
    { 6.8f, "05_sphere_view", 3, true, true, false, false, 0 },
    { 9.6f, "06_push_corner", 0, true, false, true, false, 0 },
    { 11.8f, "07_hood", 1, false, false, false, false, 0 },
    { 12.3f, "08_menu_grip", 0, true, false, false, true, 1 },
    { 12.4f, "09_menu_flips", 0, true, false, false, true, 4 },
    { 14.0f, "10_corkscrew_takeoff", 0, false, false, false, false, 0 },
    { 14.5f, "11_corkscrew_air", 0, false, false, false, false, 0 },
    { 15.0f, "12_corkscrew_air2", 0, false, false, false, false, 0 },
    { 18.5f, "13_backflip_a", 0, false, false, false, false, 0 },
    { 19.0f, "14_backflip_b", 0, false, false, false, false, 0 },
    { 19.5f, "15_backflip_c", 0, false, false, false, false, 0 },
    { 21.0f, "16_after_backflip", 0, false, false, false, false, 0 },
    { 23.3f, "17_washer_air", 0, false, false, false, false, 0 },
    { 24.2f, "18_washer_air2", 0, false, false, false, false, 0 },
    { 25.5f, "19_washer_after", 0, false, false, false, false, 0 },
    { 26.0f, "20_park_overview", 2, false, false, false, false, 0 },
    { 29.3f, "21_boom_a", 0, false, false, false, false, 0 },
    { 29.6f, "22_boom_b", 0, false, false, false, false, 0 },
    { 30.45f, "23_boom_c", 0, false, false, false, false, 0 },
    { 30.8f, "24_boom_d", 0, false, false, false, false, 0 },
    { 31.6f, "24_boom_orbit", 3, false, false, false, false, 0 },
    { 33.5f, "25_respawned", 0, false, false, false, false, 0 },
};
static void scriptTeleport(float x, float z, float speed) {
    resetCar(); g_ball.p = v3(x, g_sp.radius + 0.05f, z); g_ball.v = v3(0, 0, -speed);
}
static void scriptInput(float tm, CarInput& in) {
    const CarTelemetry& t = g_ctrl.t;
    in = {}; in.analogSteer = true;
    // ramp park runs: teleport into a lane at speed and floor it
    static int stage = 0;
    if (tm >= 12.5f && stage == 0) { stage = 1; scriptTeleport(195, 250, 30); }
    if (tm >= 17.0f && stage == 1) { stage = 2; scriptTeleport(170, 250, 30); }
    if (tm >= 22.0f && stage == 2) { stage = 3; scriptTeleport(240, 110, 28); }
    if (tm >= 26.5f && stage == 3) { stage = 4; scriptTeleport(170, 250, 19); }   // too slow for the curl: crash
    if (tm >= 28.75f && tm < 30.0f) { in.brake = 1; in.steer = 1; return; }       // and mess up the flip on purpose
    if (tm >= 12.5f) { in.throttle = tm > 26.5f && tm < 27.5f ? 0.3f : 1.0f; return; }
    if (tm < 3.2f) { in.throttle = 1; }
    else if (tm < 3.7f) { in.throttle = 1; in.steer = 1; in.handbrake = tm < 3.5f ? 1.0f : 0.0f; }
    else if (tm < 7.0f) {   // hold the arcade drift: throttle on, a little steer in, then neutral
        in.throttle = 1; in.steer = tm < 5.5f ? 0.4f : 0.0f;
    } else if (tm < 8.0f) { in.throttle = 0.6f; in.steer = -1; (void)t; }   // countersteer out
    else if (tm < 10.0f) { in.throttle = 1; in.steer = 1; }   // full lock at speed: pushing too hard
    else if (tm < 11.0f) { in.throttle = 0; in.steer = 1; in.brake = 0.4f; }
    else { in.brake = 1; }
}

// ---------------------------------------------------------------- main
int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmdLine, int) {
    GetModuleFileNameA(0, g_exeDir, MAX_PATH); { char* s = strrchr(g_exeDir, '\\'); if (s) s[1] = 0; }
    bool shots = cmdLine && strstr(cmdLine, "--shots");
    char path[MAX_PATH];
    if (shots) { snprintf(path, sizeof path, "%stest_results", g_exeDir); CreateDirectoryA(path, 0); snprintf(path, sizeof path, "%stest_results\\log.txt", g_exeDir); g_log = fopen(path, "w"); g_offscreen = true; }
    SetProcessDPIAware();
    loadPixFont(12);
    registerCarTweaks(); registerInputTweaks(); registerSphereTweaks(); registerRigTweaks(); registerCamTweaks(); registerFxTweaks(); registerDebugTweaks();
    tw("DEBUG", "time scale", &g_timeScale, 0.05f, 2, 0.05f, "Simulation speed (M toggles 0.25x slow motion).");
    registerAudioTweaks();
    if (!shots) twLoad();
    buildWorld();

    WNDCLASSA wc = {}; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.lpszClassName = "CarProto"; wc.hIcon = LoadIcon(0, IDI_APPLICATION);
    RegisterClassA(&wc);
    RECT r = { 0, 0, 1280, 720 }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    g_hwnd = CreateWindowA("CarProto", "car - sphere vehicle prototype", WS_OVERLAPPEDWINDOW | (shots ? 0 : WS_VISIBLE), CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, 0, 0, hi, 0);
    { MSG msg; while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); } }
    initVulkan(hi, CAR_TEX, CAR_TEX_W, CAR_TEX_H);
    padInit();
    if (!shots) audioStart();
    resetCar();

    LARGE_INTEGER freq, last, now; QueryPerformanceFrequency(&freq); QueryPerformanceCounter(&last);
    float simTime = 0; int shotIdx = 0; float logAcc = 0;
    int lastMX = g_mouseX, lastMY = g_mouseY;
    if (shots && g_log) fprintf(g_log, "t,speed_kmh,beta_deg,alphaF,alphaR,yawrate_deg,steer_deg,state,x,z\n");
    while (!g_quit) {
        MSG msg; while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); }
        if (g_quit) break;
        QueryPerformanceCounter(&now); float dt = (float)(now.QuadPart - last.QuadPart) / freq.QuadPart; last = now; dt = clampf(dt, 0.0f, 1.0f / 20.0f);
        if (shots) { dt = 1.0f / 60.0f; g_ev.clear(); }

        // ---- keys
        for (auto& e : g_ev) {
            if (menuKey(e.vk)) continue;
            if (e.repeat) continue;
            switch (e.vk) {
            case VK_ESCAPE: g_quit = true; break;
            case 'R': resetCar(); break;
            case 'T': resetCones(); fxClear(g_fxs); g_dbgs.trail.clear(); break;
            case 'C': g_cam.mode = (float)(((int)g_cam.mode + 1) % 4); break;
            case 'M': g_slowmo = g_slowmo > 0.5f ? 0.0f : 1.0f; break;
            case VK_F2: g_dbg.vectors = g_dbg.vectors > 0.5f ? 0.0f : 1.0f; g_dbg.forces = g_dbg.vectors; break;
            case VK_F3: g_dbg.sphere = g_dbg.sphere > 0.5f ? 0.0f : 1.0f; break;
            case VK_F4: g_dbg.trail = g_dbg.trail > 0.5f ? 0.0f : 1.0f; if (g_dbg.trail < 0.5f) g_dbgs.trail.clear(); break;
            case VK_F6: g_dbg.panel = g_dbg.panel > 0.5f ? 0.0f : 1.0f; break;
            case VK_F11: toggleFullscreen(); break;
            }
        }
        g_ev.clear();
        // ---- mouse (menu, orbit camera)
        float ux, uy; windowToUI(g_mouseX, g_mouseY, ux, uy);
        int mdx = g_mouseX - lastMX, mdy = g_mouseY - lastMY; lastMX = g_mouseX; lastMY = g_mouseY;
        bool overMenu = g_menu.open && ux < MX + MW + 4;
        menuMouse(ux, uy, g_mouseL, g_mouseLClick, g_wheel);
        if ((int)g_cam.mode == 3 && (g_mouseR || (g_mouseL && !overMenu))) { g_cam3.orbitYaw -= mdx * 0.008f; g_cam3.orbitPitch = clampf(g_cam3.orbitPitch + mdy * 0.006f, -0.2f, 1.45f); }
        if ((int)g_cam.mode == 3 && !overMenu && g_wheel) g_cam.orbitDist = clampf(g_cam.orbitDist - g_wheel * 0.8f, 3, 40);
        g_mouseLClick = false; g_wheel = 0;

        // ---- driver input
        CarInput in = {};
        if (shots) scriptInput(simTime, in);
        else {
            bool menuArrows = g_menu.open;
            bool L = g_down['A'] || (!menuArrows && g_down[VK_LEFT]), Rt = g_down['D'] || (!menuArrows && g_down[VK_RIGHT]);
            bool U = g_down['W'] || (!menuArrows && g_down[VK_UP]), D = g_down['S'] || (!menuArrows && g_down[VK_DOWN]);
            in.throttle = U ? 1.0f : 0.0f; in.brake = D ? 1.0f : 0.0f; in.steer = (L ? 1.0f : 0.0f) - (Rt ? 1.0f : 0.0f);
            in.handbrake = g_down[VK_SPACE] ? 1.0f : 0.0f;
            XGamepad gp; g_padOk = padRead(gp);
            if (g_padOk) {
                float sx = gp.sThumbLX / 32767.0f, dz = gpSettings[0];
                float a = fabsf(sx) < dz ? 0 : (fabsf(sx) - dz) / (1 - dz); a = powf(clampf(a, 0, 1), gpSettings[1]) * sgn(sx);
                float rt = gp.bRightTrigger / 255.0f, lt = gp.bLeftTrigger / 255.0f;
                if (fabsf(a) > 0.01f) { in.steer = -a; in.analogSteer = true; }
                in.throttle = std::max(in.throttle, rt); in.brake = std::max(in.brake, lt);
                if (gp.wButtons & (0x1000 | 0x4000 | 0x0200)) in.handbrake = 1;
                WORD pressed = gp.wButtons & ~g_padPrev;
                if (pressed & 0x8000) resetCar();
                if (pressed & 0x0020) g_cam.mode = (float)(((int)g_cam.mode + 1) % 4);
                if (pressed & 0x0010) g_menu.open = !g_menu.open;
                g_padPrev = gp.wButtons;
            }
        }

        // ---- physics: fixed steps (controller pushes the ball, the ball moves and collides)
        float sdt = dt * (g_slowmo > 0.5f ? 0.25f : g_timeScale);
        g_physAcc += sdt; int steps = 0;
        float frameImpact = 0, frameLanding = 0;
        while (g_physAcc >= PHYS_DT && steps < 40) {
            if (g_wreckT <= 0 && !g_ctrl.wrecked) controllerStep(g_ctrl, g_ball, in, PHYS_DT);
            frameImpact = std::max(frameImpact, len(g_ball.lastImpulse)); frameLanding = std::max(frameLanding, g_ball.landingSpeed);
            g_physAcc -= PHYS_DT; steps++;
        }
        if (steps >= 40) g_physAcc = 0;
        simTime += sdt;
        if (g_ball.p.y < -20) resetCar();
        // ---- bad landing: boom, then respawn before the jump
        if (g_ctrl.wrecked && g_wreckT <= 0) {
            rigUpdate(g_rig, g_ball, g_ctrl, 0.0001f);
            fxExplode(g_fxs, g_rig, g_ball.v);
            g_ball.v = v3(0, 0, 0); g_ball.spin = m3id();
            g_ctrl.t = CarTelemetry(); g_ctrl.drifting = false;   // no more tyre smoke / drift points from a fireball
            g_wreckT = g_cp.respawnDelay; g_wrecks++;
            g_ain.boom = 1;
            if (g_driftChain > 1) { g_driftBank = g_driftChain; g_driftChain = 0; g_driftTimer = 0; g_bankShowT = 1.6f; g_driftCrashed = true; }
        } else if (g_wreckT > 0) {
            g_wreckT -= sdt;
            if (g_wreckT <= 0) respawnAfterWreck();
        } else trackSafePoints(sdt);
        g_ain.engineOn = g_wreckT > 0 ? 0.0f : 1.0f;

        // ---- everything that only watches
        updateCones(sdt, g_ball.p, g_ball.v, g_sp.radius + 0.6f);
        { SphereBody view = g_ball; view.landingSpeed = frameLanding; rigUpdate(g_rig, view, g_ctrl, sdt);
          view.lastImpulse = view.lastImpulse * 0; if (frameImpact > 0) view.lastImpulse = v3(frameImpact, 0, 0); camUpdate(g_cam3, g_rig, g_ctrl, view, dt); }
        fxUpdate(g_fxs, g_rig, g_ctrl, sdt);
        dbgUpdate(g_dbgs, g_ball, g_ctrl, sdt);
        updateDriftScore(sdt);
        if (!shots) {
            float fpk = g_cp.frontPeakSlip * DEG, rpk = g_cp.rearPeakSlip * DEG; const CarTelemetry& t = g_ctrl.t;
            float sk = 0; if (t.grounded && t.speed > 2) sk = std::max(clampf((fabsf(t.alphaR) - rpk) / (rpk * 3), 0, 1), clampf((fabsf(t.alphaF) - fpk) / (fpk * 3), 0, 1) * 0.7f);
            sk = std::max(sk, t.wheelspin * 0.8f); if (t.handbrake > 0.5f && t.speed > 3 && t.grounded) sk = std::max(sk, 0.6f);
            audioFeed(t.vx, t.throttle, t.wheelspin, t.grounded, sk, std::max(frameImpact * 0.08f, frameLanding * 0.05f));
        }

        // ---- shots: set up the view the next shot wants
        if (shots && shotIdx < (int)(sizeof g_shotList / sizeof g_shotList[0])) {
            const ShotReq& s = g_shotList[shotIdx];
            g_cam.mode = (float)s.cam; g_dbg.vectors = g_dbg.forces = s.vectors ? 1.0f : 0.0f; g_dbg.sphere = s.sphere ? 1.0f : 0.0f; g_dbg.trail = s.trail ? 1.0f : 0.0f;
            g_menu.open = s.menu; g_menu.page = s.menuPage;
            if (s.cam == 3) { g_cam3.orbitYaw = g_ctrl.yaw + 1.9f; g_cam3.orbitPitch = 0.3f; g_cam.orbitDist = 6.5f; }
        }

        // ---- draw
        g_opaque.clear(); g_alpha.clear(); g_overlay.clear(); g_uv.clear();
        V3 camPos = v3(g_pc.cam[0], g_pc.cam[1], g_pc.cam[2]);
        drawWorld(camPos);
        fxDraw(g_fxs);
        if (g_wreckT <= 0) {
            rigShadow(g_rig, g_ball);
            if (g_dbg.hideCar < 0.5f) rigDraw(g_rig, g_dbg.sphere > 0.5f ? g_dbg.ghost : 1.0f);
        }
        dbgDraw3D(g_dbgs, g_ball, g_ctrl, g_rig);
        drawHud(dt);
        if (g_dbg.panel > 0.5f) dbgPanel(g_dbgs, g_ctrl, g_ball);
        menuDraw(dt);
        renderFrame();

        if (shots) {
            logAcc += dt;
            if (logAcc >= 0.1f && g_log) { logAcc = 0; const CarTelemetry& t = g_ctrl.t;
                fprintf(g_log, "%.2f,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%s,%.1f,%.1f,y=%.1f,up=%.2f/%.2f/%.2f,w=%.1f,%s%s\n", simTime, t.speed * 3.6f, t.beta / DEG, t.alphaF / DEG, t.alphaR / DEG, t.yawRate / DEG, t.steerAngle / DEG, STATE_NAMES[carState(t)], g_ball.p.x, g_ball.p.z,
                    g_ball.p.y, g_ctrl.body.y.x, g_ctrl.body.y.y, g_ctrl.body.y.z, len(g_ctrl.angVel), g_ctrl.tumbling ? "TUMBLE" : "", g_ctrl.trickTimer > 0 ? " TRICK" : g_wreckT > 0 ? " WRECK" : ""); }
            if (shotIdx < (int)(sizeof g_shotList / sizeof g_shotList[0]) && simTime >= g_shotList[shotIdx].t) {
                snprintf(path, sizeof path, "%stest_results\\%s.png", g_exeDir, g_shotList[shotIdx].name); saveScreenshot(path); shotIdx++;
            }
            if (shotIdx >= (int)(sizeof g_shotList / sizeof g_shotList[0])) break;
        }
    }
    vkDeviceWaitIdle(dev);
    if (!shots) audioStop();
    if (g_log) fclose(g_log);
    return 0;
}
