// FLIE - build aeroplanes from parts, fly them with real physics, earn money and research to unlock more.
// Raw Win32 + Vulkan + waveOut, no libraries beyond the Khronos header that declares the Vulkan API.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include "sim.h"
#include "career.h"
#include "ui.h"
#include "audio.h"

static FILE* g_log; static HWND g_wnd; static bool g_quiet; static char g_dir[MAX_PATH], g_data[MAX_PATH];
void logf_(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); if (g_log) { fprintf(g_log, "%s\n", b); fflush(g_log); } }
void fatal(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); LOG("FATAL: %s", b); if (!g_quiet) MessageBoxA(g_wnd, b, "FLIE", MB_ICONERROR | MB_OK); ExitProcess(1); }

// ------------------------------------------------------------------ settings
struct Config { int volume, music, fullscreen, vsync, lines, outlines, dither, assist, invert; float sens; };
static Config cfg = { 80, 45, 1, 1, 540, 1, 1, 1, 0, 1.0f };
static void chooseDataDir() {
    snprintf(g_data, MAX_PATH, "%s", g_dir); char p[MAX_PATH]; snprintf(p, MAX_PATH, "%sflie.cfg", g_dir); FILE* f = fopen(p, "a"); if (f) { fclose(f); return; }
    const char* ad = getenv("APPDATA"); if (!ad || !*ad) return; snprintf(g_data, MAX_PATH, "%s\\Flie\\", ad); CreateDirectoryA(g_data, 0);
}
static void cfgPath(char* o) { snprintf(o, MAX_PATH, "%sflie.cfg", g_data); }
static void savePath(char* o, bool sb) { snprintf(o, MAX_PATH, "%s%s", g_data, sb ? "flie_sandbox.sav" : "flie.sav"); }
static void loadCfg() {
    char p[MAX_PATH]; cfgPath(p); FILE* f = fopen(p, "r"); if (!f) return; char l[200], k[64], v[128];
    while (fgets(l, sizeof l, f)) if (sscanf(l, "%63s %127[^\r\n]", k, v) == 2) {
#define I(x) if (!strcmp(k, #x)) cfg.x = atoi(v);
        I(volume) I(music) I(fullscreen) I(vsync) I(lines) I(outlines) I(dither) I(assist) I(invert) if (!strcmp(k, "sens")) cfg.sens = (float)atof(v);
#undef I
    }
    fclose(f); cfg.volume = (int)clampf((float)cfg.volume, 0, 100); cfg.music = (int)clampf((float)cfg.music, 0, 100); cfg.sens = clampf(cfg.sens, .2f, 3); if (cfg.lines != 360 && cfg.lines != 720) cfg.lines = 540;
    cfg.fullscreen &= 1; cfg.vsync &= 1; cfg.outlines &= 1; cfg.dither &= 1; cfg.assist &= 1; cfg.invert &= 1;
}
static void saveCfg() { if (g_quiet) return; char p[MAX_PATH]; cfgPath(p); FILE* f = fopen(p, "w"); if (!f) return; fprintf(f, "volume %d\nmusic %d\nfullscreen %d\nvsync %d\nlines %d\noutlines %d\ndither %d\nassist %d\ninvert %d\nsens %.2f\n", cfg.volume, cfg.music, cfg.fullscreen, cfg.vsync, cfg.lines, cfg.outlines, cfg.dither, cfg.assist, cfg.invert, cfg.sens); fclose(f); }

// ------------------------------------------------------------------ input
static bool g_key[256], g_hit[256], g_mb[3], g_mbHit[3], g_mbUp[3], g_focus = true, g_quit, g_resized; static float g_mx, g_my; static int g_wheel; static POINT g_cursor; static std::string g_chars;
static void clearInput() { memset(g_key, 0, sizeof g_key); g_mb[0] = g_mb[1] = g_mb[2] = false; }
static LRESULT CALLBACK wndProc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    switch (m) {
    case WM_CLOSE: g_quit = true; return 0;
    case WM_SIZE: g_resized = true; return 0;
    case WM_SETFOCUS: g_focus = true; return 0;
    case WM_KILLFOCUS: g_focus = false; clearInput(); return 0;
    case WM_ERASEBKGND: return 1;
    case WM_SYSCOMMAND: if ((wp & 0xfff0) == SC_KEYMENU || (wp & 0xfff0) == SC_SCREENSAVE) return 0; break;
    case WM_CHAR: if (wp >= 32 && wp < 127) g_chars += (char)wp; return 0;
    case WM_KEYDOWN: case WM_SYSKEYDOWN: { if (m == WM_SYSKEYDOWN && wp == VK_F4) { g_quit = true; return 0; } int k = (int)wp & 255; if (!(lp & (1 << 30))) g_hit[k] = true; g_key[k] = true; if (m == WM_SYSKEYDOWN && wp == VK_RETURN) { g_hit[VK_RETURN] = false; if (!(lp & (1 << 30))) g_hit[VK_F11] = true; } return 0; }
    case WM_KEYUP: case WM_SYSKEYUP: g_key[wp & 255] = false; return 0;
    case WM_LBUTTONDOWN: g_mb[0] = g_mbHit[0] = true; SetCapture(w); return 0; case WM_LBUTTONUP: g_mb[0] = false; g_mbUp[0] = true; ReleaseCapture(); return 0;
    case WM_RBUTTONDOWN: g_mb[1] = g_mbHit[1] = true; SetCapture(w); return 0; case WM_RBUTTONUP: g_mb[1] = false; g_mbUp[1] = true; ReleaseCapture(); return 0;
    case WM_MBUTTONDOWN: g_mb[2] = g_mbHit[2] = true; return 0; case WM_MBUTTONUP: g_mb[2] = false; return 0;
    case WM_MOUSEWHEEL: g_wheel += GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA; return 0;
    case WM_MOUSEMOVE: { POINT p = { (short)LOWORD(lp), (short)HIWORD(lp) }; g_cursor = p; return 0; }
    case WM_INPUT: { RAWINPUT r; UINT n = sizeof r; if (GetRawInputData((HRAWINPUT)lp, RID_INPUT, &r, &n, sizeof(RAWINPUTHEADER)) != (UINT)-1 && r.header.dwType == RIM_TYPEMOUSE && g_focus && !(r.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE)) { g_mx += r.data.mouse.lLastX; g_my += r.data.mouse.lLastY; } break; }
    }
    return DefWindowProcA(w, m, wp, lp);
}
static bool g_fsTouched;
static void setFullscreen(bool on) {
    static WINDOWPLACEMENT old = { sizeof(WINDOWPLACEMENT) }; static bool cur = false, have = false; g_fsTouched = true;
    if (on && !cur) have = GetWindowPlacement(g_wnd, &old) != 0; if (on == cur) return; cur = on;
    if (on) { MONITORINFO mi = { sizeof mi }; GetMonitorInfoA(MonitorFromWindow(g_wnd, MONITOR_DEFAULTTONEAREST), &mi); RECT r = mi.rcMonitor; SetWindowLongPtrA(g_wnd, GWL_STYLE, WS_POPUP | WS_VISIBLE); SetWindowPos(g_wnd, HWND_TOP, r.left, r.top, r.right - r.left, r.bottom - r.top, SWP_FRAMECHANGED); }
    else { SetWindowLongPtrA(g_wnd, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE); if (have) SetWindowPlacement(g_wnd, &old); SetWindowPos(g_wnd, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_FRAMECHANGED); }
}
// a joystick, if one is plugged in: X/Y stick, Z throttle, R twist rudder
struct Joy { bool ok; float x, y, z, r; bool b1, b2; int probe; };
static Joy g_joy;
static void pollJoy() {
    if (!g_joy.ok && (g_joy.probe++ % 120) != 0) return;
    JOYINFOEX ji; memset(&ji, 0, sizeof ji); ji.dwSize = sizeof ji; ji.dwFlags = JOY_RETURNALL; JOYCAPSA jc; if (joyGetPosEx(JOYSTICKID1, &ji) != JOYERR_NOERROR || joyGetDevCapsA(JOYSTICKID1, &jc, sizeof jc) != JOYERR_NOERROR) { g_joy.ok = false; return; }
    auto ax = [](DWORD v, UINT lo, UINT hi) { float t = (v - (float)lo) / tmax(1.0f, (float)(hi - lo)) * 2 - 1; return fabsf(t) < 0.06f ? 0.0f : t; };
    g_joy.ok = true; g_joy.x = ax(ji.dwXpos, jc.wXmin, jc.wXmax); g_joy.y = ax(ji.dwYpos, jc.wYmin, jc.wYmax); g_joy.z = (jc.wCaps & JOYCAPS_HASZ) ? (1 - (ax(ji.dwZpos, jc.wZmin, jc.wZmax) + 1) * 0.5f) : -1; g_joy.r = (jc.wCaps & JOYCAPS_HASR) ? ax(ji.dwRpos, jc.wRmin, jc.wRmax) : 0; g_joy.b1 = (ji.dwButtons & 1) != 0; g_joy.b2 = (ji.dwButtons & 2) != 0;
}

// ------------------------------------------------------------------ globals
static Renderer R; static Audio A; static World WD; static FrameDesc F; static Career CR; static Ui U;
enum State { ST_TITLE, ST_HANGAR, ST_BUILD, ST_FLIGHT, ST_RESULT };
static int g_state = ST_TITLE; static float g_time; static bool g_settings, g_help;
static std::vector<Vtx> g_tmp;
struct Cam { vec3 p, f, r, u; float tx, ty; };
static Cam g_cam;
static std::string money(long long v) { char b[32]; snprintf(b, sizeof b, "%lld", v < 0 ? -v : v); std::string s(b), o; int n = (int)s.size(); for (int i = 0; i < n; i++) { o += s[i]; if ((n - i - 1) % 3 == 0 && i < n - 1) o += ','; } return (v < 0 ? "-$" : "$") + o; }
static void saveCareer() { if (g_quiet) return; char p[MAX_PATH]; savePath(p, CR.sandbox); CR.save(p); }

static void setCam(vec3 p, vec3 f, vec3 up, float fovY) {
    f = norm(f); vec3 r = cross(f, up); if (len(r) < 1e-4f) r = cross(f, V(0, 0, 1)); r = norm(r); vec3 u = cross(r, f);
    g_cam.p = p; g_cam.f = f; g_cam.r = r; g_cam.u = u; g_cam.ty = tanf(fovY * 0.5f); g_cam.tx = g_cam.ty * R.W / (float)R.H;
    F.cam = p; F.f = f; F.r = r; F.u = u; F.tx = g_cam.tx; F.ty = g_cam.ty;
}
static bool project(vec3 w, float* sx, float* sy) { vec3 d = w - g_cam.p; float z = dot(d, g_cam.f); if (z < 0.2f) return false; *sx = (dot(d, g_cam.r) / (z * g_cam.tx) * 0.5f + 0.5f) * R.W; *sy = (0.5f - dot(d, g_cam.u) / (z * g_cam.ty) * 0.5f) * R.H; return true; }
static void setEnv(float alt) {
    float hi = smooth(3000, 14000, alt);
    F.sun = norm(V(0.42f, 0.6f, -0.38f)); F.sunCol = V(1.0f, 0.95f, 0.84f) * 1.25f; F.skyTop = mix(V(0.26f, 0.5f, 0.86f), V(0.06f, 0.14f, 0.38f), hi); F.fogCol = mix(V(0.7f, 0.79f, 0.88f), V(0.62f, 0.72f, 0.86f), hi);
    F.amb = 0.55f; F.ground = V(0.33f, 0.36f, 0.24f); F.fogD = 21000 + hi * 20000; F.night = 0; F.clouds = 0.45f; F.shadowK = 0.8f;
    F.fade = 0; F.outline = cfg.outlines ? 1.0f : 0.0f; F.vignette = 0.35f; F.sat = 1.08f; F.flash = 0; F.flashCol = V(1, 1, 1); F.dither = cfg.dither; F.irisR = 3; F.irisX = F.irisY = 0.5f;
}
static void drawCraft(const Craft& c, const Anim& an, vec3 cm, quat q, vec3 com, int sel = -1, float pulse = 0) {
    g_tmp.clear(); buildCraftMesh(c, an, g_tmp, sel, pulse);
    for (Vtx v : g_tmp) { vec3 p = cm + qrot(q, V(v.x, v.y, v.z) - com); vec3 n = qrot(q, V(v.nx, v.ny, v.nz) * (1 / 127.0f)); v.x = p.x; v.y = p.y; v.z = p.z; v.nx = (i8)(clampf(n.x, -1, 1) * 127); v.ny = (i8)(clampf(n.y, -1, 1) * 127); v.nz = (i8)(clampf(n.z, -1, 1) * 127); F.dyn.push_back(v); }
}
static void pushV(vec3 p, vec3 n, vec3 c, int m, float ex = 0) { Vtx v; v.x = p.x; v.y = p.y; v.z = p.z; v.nx = (i8)(n.x * 127); v.ny = (i8)(n.y * 127); v.nz = (i8)(n.z * 127); v.pad = (i8)(clampf(ex, -1, 1) * 127); v.r = (u8)(clampf(c.x, 0, 1) * 255); v.g = (u8)(clampf(c.y, 0, 1) * 255); v.b = (u8)(clampf(c.z, 0, 1) * 255); v.m = (u8)m; F.dyn.push_back(v); }
static void billboard(vec3 p, float s, vec3 c, int m, float op = 1) {   // a little octagon facing the camera
    static const float CS[9][2] = { {1, 0}, {0.7071f, 0.7071f}, {0, 1}, {-0.7071f, 0.7071f}, {-1, 0}, {-0.7071f, -0.7071f}, {0, -1}, {0.7071f, -0.7071f}, {1, 0} };
    vec3 r = g_cam.r * s, u = g_cam.u * s, n = -g_cam.f; for (int i = 0; i < 8; i++) { pushV(p, n, c, m, op); pushV(p + r * CS[i][0] + u * CS[i][1], n, c, m, op); pushV(p + r * CS[i + 1][0] + u * CS[i + 1][1], n, c, m, op); }
}

// ------------------------------------------------------------------ particles
struct Puff { vec3 p, v; float life, max, size, grow; int type; vec3 col; };
static std::vector<Puff> g_puffs;
static void puff(vec3 p, vec3 v, float life, float size, float grow, int type, vec3 col) { if (g_puffs.size() > 3000) return; Puff q = { p, v, life, life, size, grow, type, col }; g_puffs.push_back(q); }
static void updatePuffs(float dt) {
    for (size_t i = 0; i < g_puffs.size();) { Puff& q = g_puffs[i]; q.life -= dt; if (q.life <= 0) { g_puffs[i] = g_puffs.back(); g_puffs.pop_back(); continue; }
        if (q.type == 3) { q.v.y -= 9.81f * dt; float g = WD.ground(q.p.x, q.p.z).h; if (q.p.y < g + 0.2f && q.v.y < 0) { q.v.y *= -0.3f; q.v.x *= 0.6f; q.v.z *= 0.6f; q.p.y = g + 0.2f; } }
        else { q.v = q.v * expf(-dt * 1.2f); if (q.type == 1) q.v.y += 3 * dt; else q.v.y += 0.6f * dt; }
        q.p += q.v * dt; q.size += q.grow * dt; i++; }
}
static void drawPuffs() {
    for (Puff& q : g_puffs) { float t = q.life / q.max; vec3 d = q.p - g_cam.p; if (dot(d, d) > 4000 * 4000) continue;
        if (q.type == 1) billboard(q.p, q.size, mix(V(1, 0.85f, 0.4f), V(0.9f, 0.3f, 0.1f), 1 - t), 5);
        else if (q.type == 3) billboard(q.p, q.size, q.col, 16);
        else billboard(q.p, q.size, q.col, 15, t * (q.type == 2 ? 0.6f : 0.85f)); }
}

// ------------------------------------------------------------------ autopilot (title flyby and the self-test)
struct AP { float alt, hdg, kmh; int phase; float iP; bool full; };
static float ctrlScale(const Plane& P) { float vs = tmax(P.an.stallKmh / 3.6f, 10.0f); float k = 1.6f * vs / tmax(P.tas, 1.0f); return clampf(k * k, 0.12f, 1.0f); }
static void autopilot(Plane& P, AP& ap, float dt) {
    float vs = tmax(P.an.stallKmh / 3.6f, 8.0f); float V2 = P.tas; float sc = ctrlScale(P);
    float hdgErr = wrapAngle(ap.hdg - P.heading()); float pitch = P.pitchAng(), bank = P.bank();
    float pitchRateUp = -P.w.x, rollRateR = -P.w.z, yawRateR = P.w.y; float pitchT = 0, bankT = 0;
    bool tail = false; for (const WheelS& w : P.wheels) if (w.type == G_TAIL || w.type == G_SKID) tail = true;
    float rest = 0, lo = 0; P.restAttitude(&rest, &lo);
    P.brake = 0;
    if (ap.phase == 0) { P.throttle = 1; P.flapsT = P.an.flaps ? 0.34f : 0; if (V2 < vs * 1.15f) pitchT = tail ? (V2 > vs * 0.55f ? rest * 0.35f : rest) : rest; else pitchT = tail ? rest + 0.04f : 0.15f; if (P.agl > 6 && !P.onGround) ap.phase = 1; }
    if (ap.phase == 1) { P.throttle = 1; pitchT = clampf(0.05f + (V2 - 1.45f * vs) * 0.015f, -0.05f, 0.3f); if (P.agl > 25) P.gearT = 1; if (P.agl > 90) P.flapsT = 0; if (P.alt > ap.alt - 60) ap.phase = 2; }
    if (ap.phase == 2) { pitchT = clampf((ap.alt - P.alt) * 0.004f - P.vs * 0.03f + 0.02f, -0.25f, 0.25f); if (ap.kmh > 0) P.throttle = clampf(0.55f + (ap.kmh - V2 * 3.6f) * 0.02f, 0.05f, 1); else P.throttle = 1; }
    float err = pitchT - pitch; if (!P.onGround) ap.iP = clampf(ap.iP + err * dt * 0.6f, -0.6f, 0.6f);
    P.pitch = clampf((err * 3.0f - pitchRateUp * 1.2f) * sc + ap.iP, -1, 1);
    if (!P.onGround && P.agl > 30) bankT = clampf(hdgErr * 1.2f, -0.5f, 0.5f);
    P.roll = clampf(((bankT - bank) * 2.0f - rollRateR * 0.6f) * sc, -1, 1);
    if (P.onGround) P.yaw = clampf(hdgErr * 4 - yawRateR * 1.5f, -1, 1); else P.yaw = clampf((P.beta * 3 - yawRateR * 0.4f) * sc, -1, 1);
}
static void runSim(Plane& P, int steps, float dt) { for (int i = 0; i < steps; i++) P.step(WD, dt); }

// ------------------------------------------------------------------ the flight
enum CamMode { CAM_CHASE, CAM_COCKPIT, CAM_FLYBY };
struct Flight {
    Plane P; int active; bool test; int start; float cost, payload; std::vector<Ring> rings; int ringI; bool hopUp; u32 toured; float speedT, doneT, endT, msgT, crashT; bool done, ended; char banner[96], sub[96]; Col bannerCol;
    int cam; float camYaw, camPitch, camDist, lookYaw, lookPitch; vec3 flyPos, camVel; bool paused; float alertT; float time; vec3 lastPos; bool landedMsg; int pauseSel; vec3 chaseDir;
};
static Flight FL;
static float payloadOf(int act) { if (act >= 0 && act < NMISSIONS) return MISSIONS[act].payload; if (act >= 100 && act < 103 && CR.con[act - 100].valid) return CR.con[act - 100].payload; return 0; }
static const char* activeName(int act) { static char b[64]; if (act >= 0 && act < NMISSIONS) return MISSIONS[act].name; if (act >= 100 && act < 103) { snprintf(b, sizeof b, "CHARTER TO %s", FIELDS[CR.con[act - 100].target].name); return b; } return "FREE FLIGHT"; }
static int targetOf(int act) { if (act >= 0 && act < NMISSIONS) return MISSIONS[act].type == M_HOP ? MISSIONS[act].start : MISSIONS[act].target; if (act >= 100 && act < 103) return CR.con[act - 100].target; return -1; }
static void banner(const char* a, const char* b, Col c) { snprintf(FL.banner, sizeof FL.banner, "%s", a); snprintf(FL.sub, sizeof FL.sub, "%s", b ? b : ""); FL.bannerCol = c; FL.msgT = 4.5f; }

static int g_result;   // 0 recovered at a field, 1 recovered off-field, 2 crashed, 3 bailed out, 4 test
static long long g_resMoney, g_resRefund; static int g_resRP; static char g_resWhy[96]; static bool g_resDone;
static void startFlight(bool test, int fieldOverride) {
    float pay = payloadOf(CR.active); Analysis a = analyse(CR.cur, pay);
    memset(FL.banner, 0, sizeof FL.banner); FL.active = test && !CR.sandbox ? -1 : CR.active; if (test) FL.active = CR.sandbox ? CR.active : -1;
    FL.test = test; FL.cost = (test || CR.sandbox) ? 0 : a.cost; FL.payload = FL.active >= 0 ? pay : 0;
    if (!test && !CR.sandbox) CR.money -= (int)FL.cost;
    FL.P.setup(CR.cur, FL.payload);
    int st = fieldOverride >= 0 ? fieldOverride : 0; if (FL.active >= 0 && FL.active < NMISSIONS) st = MISSIONS[FL.active].start; if (FL.active >= 100) st = 0; FL.start = st;
    float len0 = 0; for (const Part& p : CR.cur.parts) len0 = tmax(len0, p.pos.z);
    if (FL.active >= 0 && FL.active < NMISSIONS && MISSIONS[FL.active].air) { const Field& f = FIELDS[st]; vec3 at = fieldPos(f) + fieldDir(f) * -3000 + V(0, MISSIONS[FL.active].airAlt, 0); FL.P.placeInAir(at, f.hdg, MISSIONS[FL.active].airKmh / 3.6f); }
    else { const Field& f = FIELDS[st]; vec3 at = fieldPos(f) - fieldDir(f) * (f.len * 0.5f - 30 - len0); FL.P.placeOnGround(WD, at, f.hdg); }
    FL.rings.clear(); FL.ringI = 0; if (FL.active >= 0 && FL.active < NMISSIONS && MISSIONS[FL.active].type == M_RINGS) FL.rings = ringsFor(FL.active, WD);
    FL.hopUp = false; FL.toured = 0; FL.speedT = 0; FL.done = false; FL.ended = false; FL.doneT = 0; FL.endT = 0; FL.msgT = 0; FL.crashT = 0; FL.paused = false; FL.alertT = 0; FL.time = 0; FL.landedMsg = false; FL.pauseSel = 0;
    FL.cam = CAM_CHASE; FL.camYaw = FL.P.heading(); FL.camPitch = 0.12f; FL.camDist = tmax(a.span, 6.0f) * 1.1f + 8; FL.lookYaw = FL.lookPitch = 0; FL.lastPos = FL.P.pos; FL.chaseDir = FL.P.fwd();
    g_puffs.clear(); g_state = ST_FLIGHT; if (!test) CR.flights++;
    banner(activeName(FL.active), FL.test ? "TEST FLIGHT - NOTHING TO LOSE, NOTHING TO GAIN" : FIELDS[st].name, CREAM);
    LOG("flight: %s, craft %s, %.0f kg, payload %.0f, cost %.0f", activeName(FL.active), CR.cur.name, FL.P.mass, FL.payload, FL.cost);
}
static void completeObjective() {
    if (FL.done) return; FL.done = true; FL.doneT = 0; int act = FL.active; int rew = 0, rp = 0;
    if (act >= 0 && act < NMISSIONS) { rew = MISSIONS[act].reward; rp = MISSIONS[act].rp; CR.done |= (u64)1 << act; }
    else if (act >= 100) { rew = CR.con[act - 100].reward; rp = CR.con[act - 100].rp; CR.makeContract(act - 100); }
    if (CR.sandbox) rew = rp = 0;
    CR.money += rew; CR.rp += rp; g_resMoney += rew; g_resRP += rp; g_resDone = true; if (CR.active == act) CR.active = -1;
    char b[96]; if (rew || rp) snprintf(b, sizeof b, "+%s   +%d RP", money(rew).c_str(), rp); else snprintf(b, sizeof b, "OBJECTIVE COMPLETE");
    banner("MISSION COMPLETE", b, GOLD); A.ui(S_SUCCESS, 0.7f); saveCareer(); LOG("objective complete: %s +%d +%d", activeName(act), rew, rp);
}
static void endFlight() {
    if (FL.ended) return; FL.ended = true; Plane& P = FL.P; int fld = WD.fieldNear(P.pos);
    if (FL.test) { g_result = 4; g_resRefund = 0; }
    else if (P.state == FL_CRASHED) { g_result = 2; g_resRefund = 0; CR.crashes++; }
    else if (!P.onGround || P.tas > 3) { g_result = 3; g_resRefund = 0; }
    else if (fld >= 0) { g_result = 0; g_resRefund = (long long)FL.cost; CR.visited |= 1u << fld; }
    else { g_result = 1; g_resRefund = (long long)(FL.cost * 0.75f); }
    snprintf(g_resWhy, sizeof g_resWhy, "%s", P.state == FL_CRASHED ? P.crashWhy : g_result == 3 ? "YOU BAILED OUT. THE AIRCRAFT WAS LOST." : g_result == 0 ? FIELDS[fld].name : "LANDED IN A FIELD");
    CR.money += (int)g_resRefund; if (!CR.sandbox && CR.money < 1500 && g_result >= 2) { CR.money += 2500; }
    saveCareer(); g_state = ST_RESULT; A.flight = 0; A.horn = 0;
}

// ------------------------------------------------------------------ the workshop
struct Builder { int sel, cat, popup, hoverDef, startField; float yaw, pitch, dist; std::vector<Craft> undo; bool dirty, naming; char msg[120]; float msgT; quat dq; vec3 dpos, dcom; Analysis an; float camFocusZ; };
static Builder B;
static vec3 apronSpot() { const Field& f = FIELDS[0]; vec3 d = fieldDir(f), s = V(-d.z, 0, d.x); return fieldPos(f) + s * (15 + 70 - 15) - d * (f.len * 0.5f * 0.35f) + d * 40; }
static void builderRefresh() {
    float pay = payloadOf(CR.active); B.an = analyse(CR.cur, pay); Plane tp; tp.setup(CR.cur, pay); float th, lo; tp.restAttitude(&th, &lo);
    float hdg = FIELDS[0].hdg + PI * 0.5f; B.dq = qnorm(headingQ(hdg) * qaxis(V(1, 0, 0), -th)); vec3 at = apronSpot(); B.dpos = V(at.x, FIELDS[0].h + 0.06f - lo, at.z); B.dcom = tp.com; B.dirty = false;
}
static void pushUndo() { B.undo.push_back(CR.cur); if (B.undo.size() > 40) B.undo.erase(B.undo.begin()); }
static void bmsg(const char* m) { snprintf(B.msg, sizeof B.msg, "%s", m); B.msgT = 3; }
static vec3 partAnchor(const Part& p, bool left) {
    const PartDef& D = DEFS[p.def]; vec3 v;
    switch (D.kind) { case K_WING: case K_HTAIL: return surfPoint(p, 0.6f, 0.4f, left); case K_VTAIL: v = surfPoint(p, 0.5f, 0.5f, false); break; case K_ENGINE: v = p.pos - V(0, 0, D.L * 0.3f); break; case K_GEAR: v = p.pos - V(0, p.a * 0.7f, 0); break; case K_TANK: v = p.pos - V(0, 0, D.L * 0.5f); break; default: v = p.pos - V(0, 0, p.a * 0.5f); }
    if (left) v.x = -v.x; return v;
}
static vec3 bodyToBuilder(vec3 b) { return B.dpos + qrot(B.dq, b - B.dcom); }
static void addPart(int def) {
    pushUndo(); const PartDef& D = DEFS[def]; Part p = makePart(def, V(0, 0, 0));
    float front = -1e9f, rear = 1e9f, bot = 0, top = 0; int nf = 0; float wz = 0, wc = 1.5f; bool haveW = false;
    for (const Part& q : CR.cur.parts) { int k = DEFS[q.def].kind; if (k == K_FUSE || k == K_COCKPIT || k == K_CARGO) { front = tmax(front, q.pos.z); rear = tmin(rear, q.pos.z - q.a); bot = tmin(bot, q.pos.y - q.e * 0.5f); top = tmax(top, q.pos.y + q.e * 0.5f); nf++; } if (k == K_WING && !haveW) { wz = q.pos.z; wc = q.b; haveW = true; } }
    if (!nf) { front = 1; rear = 1; bot = -0.45f; top = 0.45f; }
    if (!haveW) wz = front - (front - rear) * 0.3f;
    switch (D.kind) {
    case K_FUSE: case K_COCKPIT: case K_CARGO: p.pos = V(0, 0, nf ? rear : 1.0f); break;
    case K_ENGINE: p.pos = V(0, 0, (nf ? front : 1) + (D.eng == E_ROCKET ? 0 : D.L)); if (D.eng == E_ROCKET) p.pos.z = (nf ? rear : 0); break;
    case K_WING: p.pos = V(0, 0, wz); break;
    case K_HTAIL: p.pos = V(0, 0.05f, rear + p.b + 0.2f); break;
    case K_VTAIL: p.pos = V(0, top * 0.6f, rear + p.b + 0.3f); break;
    case K_GEAR: if (D.gear == G_MAIN) p.pos = V(0.8f, bot, wz + 0.3f); else if (D.gear == G_NOSE) p.pos = V(0, bot, front - 0.6f); else p.pos = V(0, bot * 0.8f, rear + 0.5f); break;
    case K_TANK: p.pos = V(0, 0, wz - wc * 0.15f + D.L * 0.5f); break;
    }
    CR.cur.parts.push_back(p); B.sel = (int)CR.cur.parts.size() - 1; B.dirty = true; A.ui(S_CLICK2, 0.4f);
}
static void loadPlanIntoWorkshop(int i) { pushUndo(); CR.cur = planCraft(i); B.sel = -1; B.dirty = true; bmsg("PLANS LOADED. LAUNCH, OR MAKE IT YOUR OWN."); A.ui(S_CLICK2, 0.5f); }

// ------------------------------------------------------------------ map colours
static Col g_mapCol[96][96];
static void buildMap() {
    for (int j = 0; j < 96; j++) for (int i = 0; i < 96; i++) { float x = -WORLD + (i + 0.5f) * (2 * WORLD / 96), z = -WORLD + (j + 0.5f) * (2 * WORLD / 96); World::Ground g = WD.ground(x, z); float h = WD.height(x, z);
        Col c; if (g.surf == SF_WATER) c = C(0.12f, 0.3f + clampf(h / 200, -0.1f, 0.0f), 0.45f + clampf(h / 300, -0.15f, 0)); else if (h > 1500) c = C(0.9f, 0.92f, 0.95f); else if (h > 900) c = C(0.55f, 0.52f, 0.42f); else { float k = h / 900; c = C(0.32f + k * 0.25f, 0.5f - k * 0.05f, 0.24f + k * 0.08f); }
        g_mapCol[j][i] = c; }
}

// ------------------------------------------------------------------ title flyby
static Plane g_demo; static AP g_demoAP; static float g_demoT; static int g_demoPlan = 4;
static void resetDemo() { Craft c = planCraft(g_demoPlan); g_demo.setup(c, 0); g_demo.placeInAir(V(-900, 420, 600), 0.3f, 110); g_demoAP.alt = 420; g_demoAP.hdg = 0.3f; g_demoAP.kmh = 360; g_demoAP.phase = 2; g_demoAP.iP = 0; g_demoT = 0; }

// ------------------------------------------------------------------ HUD instruments
static void dialFace(float cx, float cy, float r, const char* label, float alpha) {
    U.disc(cx, cy, r + 2, C(0.25f, 0.22f, 0.16f, alpha)); U.disc(cx, cy, r, C(0.06f, 0.065f, 0.07f, alpha)); U.ring(cx, cy, r - 1, r, C(0.5f, 0.45f, 0.32f, alpha));
    U.textf(cx, cy + r * 0.42f, C(0.7f, 0.68f, 0.6f, alpha), 1, 1, "%s", label);
}
static void ticks(float cx, float cy, float r, float a0, float a1, int n, int major, float alpha) { for (int i = 0; i <= n; i++) { float a = lerpf(a0, a1, i / (float)n); bool mj = i % major == 0; float r0 = r * (mj ? 0.78f : 0.86f); U.line(cx + sinf(a) * r0, cy - cosf(a) * r0, cx + sinf(a) * (r - 2), cy - cosf(a) * (r - 2), mj ? 1.6f : 1.0f, C(0.9f, 0.88f, 0.8f, alpha)); } }
static void needle(float cx, float cy, float r, float a, Col c, float w = 2) { U.line(cx, cy, cx + sinf(a) * r, cy - cosf(a) * r, w, c); U.line(cx, cy, cx - sinf(a) * r * 0.18f, cy + cosf(a) * r * 0.18f, w * 1.5f, c); U.disc(cx, cy, w * 1.4f, C(0.2f, 0.2f, 0.2f, c.a), 8); }
static void attitude(float cx, float cy, float r, float pitch, float bank, float alpha) {
    // sky above the horizon line, ground below: drawn as small cells so the circle stays round
    float ca = cosf(bank), sa = sinf(bank); float off = clampf(pitch / (40 * DEG), -1.2f, 1.2f) * r;
    int RN = 7, SN = 40; for (int ri = 0; ri < RN; ri++) for (int si = 0; si < SN; si++) {
        float r0 = r * ri / RN, r1 = r * (ri + 1) / RN, a0 = si * 2 * PI / SN, a1 = (si + 1) * 2 * PI / SN; float rm = (r0 + r1) * 0.5f, am = (a0 + a1) * 0.5f; float px = cosf(am) * rm, py = sinf(am) * rm;
        float yy = -(px * sa) + py * ca;   // screen y in the horizon's frame (positive = below)
        bool sky = yy + off < 0; Col c = sky ? C(0.25f, 0.5f, 0.85f, alpha) : C(0.45f, 0.3f, 0.16f, alpha);
        U.quad(cx + cosf(a0) * r0, cy + sinf(a0) * r0, cx + cosf(a0) * r1, cy + sinf(a0) * r1, cx + cosf(a1) * r1, cy + sinf(a1) * r1, cx + cosf(a1) * r0, cy + sinf(a1) * r0, c); }
    for (int k = -2; k <= 2; k++) { if (!k) continue; float o = off + k * (10 * DEG) / (40 * DEG) * r; float hw = r * (k % 2 ? 0.2f : 0.35f); float x0 = -hw, x1 = hw; float ax = cx + (x0 * ca - o * -sa) * 0, ay = 0; (void)ax; (void)ay;
        vec3 p0 = V(x0 * ca - (-o) * sa * 0 + 0, 0, 0); (void)p0; float X0 = cx + x0 * ca + o * sa, Y0 = cy + x0 * sa - o * ca * -1, X1 = cx + x1 * ca + o * sa, Y1 = cy + x1 * sa - o * ca * -1;
        if (fabsf(o) < r * 0.85f) U.line(X0, Y0, X1, Y1, 1, C(1, 1, 1, alpha * 0.8f)); }
    { float X0 = cx - r * ca + off * sa, Y0 = cy - r * sa + off * ca, X1 = cx + r * ca + off * sa, Y1 = cy + r * sa + off * ca; (void)X0; (void)Y0; (void)X1; (void)Y1; }
    U.line(cx - r * 0.55f, cy, cx - r * 0.18f, cy, 2, C(1, 0.8f, 0.2f, alpha)); U.line(cx + r * 0.18f, cy, cx + r * 0.55f, cy, 2, C(1, 0.8f, 0.2f, alpha)); U.disc(cx, cy, 2, C(1, 0.8f, 0.2f, alpha), 8);
    U.ring(cx, cy, r - 1, r + 1, C(0.5f, 0.45f, 0.32f, alpha));
    float ba = -bank; U.tri(cx + sinf(ba) * (r - 2), cy - cosf(ba) * (r - 2), cx + sinf(ba - 0.12f) * (r - 9), cy - cosf(ba - 0.12f) * (r - 9), cx + sinf(ba + 0.12f) * (r - 9), cy - cosf(ba + 0.12f) * (r - 9), C(1, 1, 1, alpha));
}
static void drawInstruments(Plane& P, bool cockpit) {
    float a = cockpit ? 1.0f : 0.78f; float r = clampf(R.H * 0.075f, 22, 52); float gap = r * 2.35f; int nd = 6; float total = gap * nd + r * 2.6f; float x0 = (R.W - total) * 0.5f + r * 1.15f, cy = R.H - r - 8;
    if (cockpit) { U.rect(0, cy - r - 10, (float)R.W, (float)R.H, C(0.13f, 0.12f, 0.11f, 1)); U.rect(0, cy - r - 10, (float)R.W, 2, C(0.3f, 0.27f, 0.2f, 1)); }
    else U.panel(x0 - r * 1.25f, cy - r - 7, total + 4, r * 2 + 14, C(0.05f, 0.05f, 0.06f, 0.55f), C(0.4f, 0.36f, 0.26f, 0.8f));
    const PartDef* E0 = P.engs.empty() ? 0 : &DEFS[P.engs[0].def]; bool jet = E0 && E0->eng != E_PROP;
    float vmax = jet ? 1600 : (P.an.power > 900 ? 800 : P.an.power > 300 ? 700 : P.an.power > 80 ? 350 : 200);
    // 1 airspeed
    float cx = x0; dialFace(cx, cy, r, "KM/H", a); ticks(cx, cy, r, -2.4f, 2.4f, 16, 2, a); float ias = P.ias * 3.6f; needle(cx, cy, r * 0.85f, lerpf(-2.4f, 2.4f, clampf(ias / vmax, 0, 1)), C(1, 1, 1, a)); U.textf(cx, cy - r * 0.55f, C(1, 0.9f, 0.5f, a), 1, 1, "%d", (int)ias);
    { float vs = P.an.stallKmh; float s0 = lerpf(-2.4f, 2.4f, clampf(vs / vmax, 0, 1)); U.line(cx + sinf(s0) * r * 0.95f, cy - cosf(s0) * r * 0.95f, cx + sinf(s0) * r * 0.7f, cy - cosf(s0) * r * 0.7f, 2, C(1, 0.3f, 0.2f, a)); }
    // 2 attitude
    cx += gap; attitude(cx, cy, r, P.pitchAng(), P.bank(), a);
    // 3 altimeter: long hand 1000 m a turn, short hand 10 km
    cx += gap; dialFace(cx, cy, r, "ALT M", a); ticks(cx, cy, r, 0, 2 * PI * 0.999f, 10, 1, a); float alt = P.alt; needle(cx, cy, r * 0.55f, alt / 10000 * 2 * PI, C(0.9f, 0.85f, 0.7f, a), 3); needle(cx, cy, r * 0.88f, fmodf(alt, 1000) / 1000 * 2 * PI, C(1, 1, 1, a)); U.textf(cx, cy - r * 0.55f, C(1, 0.9f, 0.5f, a), 1, 1, "%d", (int)alt);
    // 4 vertical speed
    cx += gap; dialFace(cx, cy, r, "M/S", a); float vrange = jet ? 60 : 20; ticks(cx, cy, r, -2.6f - PI * 0.5f + PI, 2.6f - PI * 0.5f + PI, 8, 2, a); needle(cx, cy, r * 0.85f, -PI * 0.5f + clampf(P.vs / vrange, -1, 1) * 2.6f, C(1, 1, 1, a)); U.textf(cx + r * 0.1f, cy - r * 0.55f, C(1, 0.9f, 0.5f, a), 1, 1, "%+.0f", P.vs);
    // 5 heading
    cx += gap; dialFace(cx, cy, r, "", a); float hd = P.heading(); const char* card[4] = { "N", "E", "S", "W" };
    for (int i = 0; i < 36; i++) { float an = i * 10 * DEG - hd; float r0 = r * (i % 3 == 0 ? 0.8f : 0.88f); U.line(cx + sinf(an) * r0, cy - cosf(an) * r0, cx + sinf(an) * (r - 2), cy - cosf(an) * (r - 2), 1, C(0.9f, 0.9f, 0.85f, a)); if (i % 9 == 0) U.textf(cx + sinf(an) * r * 0.58f, cy - cosf(an) * r * 0.58f - 3, i == 0 ? C(1, 0.5f, 0.3f, a) : C(1, 1, 1, a), 1, 1, "%s", card[i / 9]); }
    U.tri(cx, cy - r + 1, cx - 4, cy - r - 5, cx + 4, cy - r - 5, C(1, 0.8f, 0.2f, a)); { int hdeg = ((int)(hd / DEG) + 360) % 360; U.textf(cx, cy - 3, C(1, 0.9f, 0.5f, a), 1, 1, "%03d", hdeg); }
    // 6 engine
    cx += gap; if (E0 && E0->eng == E_PROP) { dialFace(cx, cy, r, "RPM", a); ticks(cx, cy, r, -2.4f, 2.4f, 10, 2, a); float rpm = P.engs[0].rpm; needle(cx, cy, r * 0.85f, lerpf(-2.4f, 2.4f, clampf(rpm / (E0->rpmMax * 1.1f), 0, 1)), P.engs[0].dead ? RED : C(1, 1, 1, a)); U.textf(cx, cy - r * 0.55f, C(1, 0.9f, 0.5f, a), 1, 1, "%d", (int)rpm); }
    else if (E0 && E0->eng == E_JET) { dialFace(cx, cy, r, "RPM %", a); ticks(cx, cy, r, -2.4f, 2.4f, 10, 2, a); needle(cx, cy, r * 0.85f, lerpf(-2.4f, 2.4f, clampf(P.engs[0].spool, 0, 1)), C(1, 1, 1, a)); U.textf(cx, cy - r * 0.55f, C(1, 0.9f, 0.5f, a), 1, 1, "%d", (int)(P.engs[0].spool * 100)); }
    else if (E0) { dialFace(cx, cy, r, "CHAMBERS", a); for (int k = 0; k < 4; k++) { bool on = P.engs[0].rpm > (k + 0.5f) / 4; U.disc(cx - r * 0.45f + k * r * 0.3f, cy - r * 0.1f, r * 0.11f, on ? C(1, 0.5f, 0.1f, a) : C(0.25f, 0.2f, 0.2f, a), 10); } }
    else dialFace(cx, cy, r, "GLIDER", a);
    // levers and lamps to the right
    float lx = cx + r * 1.35f, ly = cy - r; float bh = r * 2;
    U.rect(lx, ly, 6, bh, C(0.15f, 0.15f, 0.15f, a)); U.rect(lx, ly + bh * (1 - P.throttle), 6, bh * P.throttle, C(0.9f, 0.75f, 0.2f, a)); U.text(lx - 1, ly + bh + 2, "T", C(0.8f, 0.8f, 0.7f, a));
    float ff = P.fuelCap > 0 ? P.fuel / P.fuelCap : 0; U.rect(lx + 10, ly, 6, bh, C(0.15f, 0.15f, 0.15f, a)); U.rect(lx + 10, ly + bh * (1 - ff), 6, bh * ff, ff < 0.15f ? C(1, 0.3f, 0.2f, a) : C(0.4f, 0.85f, 0.4f, a)); U.text(lx + 9, ly + bh + 2, "F", C(0.8f, 0.8f, 0.7f, a));
    if (P.an.flaps) { U.rect(lx + 20, ly, 6, bh, C(0.15f, 0.15f, 0.15f, a)); U.rect(lx + 20, ly, 6, bh * P.flaps, C(0.5f, 0.75f, 1, a)); U.text(lx + 19, ly + bh + 2, "P", C(0.8f, 0.8f, 0.7f, a)); }
    float tz = clampf(P.trim / 0.5f, -1, 1); U.rect(lx + 30, ly, 4, bh, C(0.15f, 0.15f, 0.15f, a)); U.rect(lx + 28, ly + bh * 0.5f - tz * bh * 0.5f - 1, 8, 3, C(1, 1, 1, a));
    if (P.hasRetract()) { Col gc = P.gear < 0.02f ? C(0.3f, 1, 0.3f, a) : P.gear > 0.98f ? C(0.3f, 0.3f, 0.3f, a) : C(1, 0.3f, 0.2f, a); for (int k = 0; k < 3; k++) U.disc(lx + 44 + (k == 1 ? 0 : k == 0 ? -5 : 5), ly + 6 + (k == 1 ? 0 : 7), 3, gc, 8); U.text(lx + 38, ly + 20, "GEAR", C(0.8f, 0.8f, 0.7f, a)); }
    if (P.brake > 0.1f) U.text(lx + 38, ly + 32, "BRAKE", C(1, 0.4f, 0.3f, a));
}

// ------------------------------------------------------------------ frame: title / hangar / workshop / flight / result
static int g_tab = 0, g_msel = 0, g_tsel = 0; static bool g_newConfirm; static bool g_haveSave;
static void uiBegin() { U.v = &F.ui; U.W = R.W; U.H = R.H; U.mx = g_cursor.x / (float)R.scale; U.my = g_cursor.y / (float)R.scale; U.click = g_mbHit[0]; U.down = g_mb[0]; U.rclick = g_mbHit[1]; U.hot = 0; }
static void drawSettings() {
    float w = 300, h = 250, x = (R.W - w) / 2, y = (R.H - h) / 2; U.panel(x, y, w, h); U.text(x + 12, y + 10, "SETTINGS", GOLD, 2);
    struct Row { const char* n; char v[32]; int id; } rows[10]; int n = 0;
    auto add = [&](const char* nm, int id, const char* fmt, ...) { va_list a; va_start(a, fmt); vsnprintf(rows[n].v, 32, fmt, a); va_end(a); rows[n].n = nm; rows[n].id = id; n++; };
    add("VOLUME", 0, "%d", cfg.volume); add("RADIO MUSIC", 1, "%d", cfg.music); add("PIXEL SIZE", 2, "%s", cfg.lines == 360 ? "CHUNKY" : cfg.lines == 540 ? "MEDIUM" : "FINE"); add("FULLSCREEN", 3, "%s", cfg.fullscreen ? "ON" : "OFF"); add("VSYNC", 4, "%s", cfg.vsync ? "ON" : "OFF");
    add("INK OUTLINES", 5, "%s", cfg.outlines ? "ON" : "OFF"); add("DITHER", 6, "%s", cfg.dither ? "ON" : "OFF"); add("CONTROL ASSIST", 7, "%s", cfg.assist ? "ON" : "OFF"); add("INVERT PITCH", 8, "%s", cfg.invert ? "ON" : "OFF"); add("MOUSE LOOK", 9, "%.1f", cfg.sens);
    for (int i = 0; i < n; i++) { float ry = y + 34 + i * 19; U.text(x + 14, ry + 4, rows[i].n, CREAM); U.textf(x + w - 82, ry + 4, AMBER, 1, 1, "%s", rows[i].v);
        int d = 0; if (U.button(x + w - 124, ry, 18, 15, "<")) d = -1; if (U.button(x + w - 40, ry, 18, 15, ">")) d = 1;
        if (d) { A.ui(S_CLICK, 0.4f); switch (rows[i].id) { case 0: cfg.volume = (int)clampf((float)cfg.volume + d * 10, 0, 100); A.volume = cfg.volume / 100.0f; break; case 1: cfg.music = (int)clampf((float)cfg.music + d * 10, 0, 100); A.musicVol = cfg.music / 100.0f; break;
            case 2: cfg.lines = d > 0 ? (cfg.lines == 360 ? 540 : 720) : (cfg.lines == 720 ? 540 : 360); R.targetLines = cfg.lines; R.dirty = true; break; case 3: cfg.fullscreen ^= 1; setFullscreen(cfg.fullscreen != 0); break; case 4: cfg.vsync ^= 1; R.vsync = cfg.vsync != 0; break;
            case 5: cfg.outlines ^= 1; break; case 6: cfg.dither ^= 1; break; case 7: cfg.assist ^= 1; break; case 8: cfg.invert ^= 1; break; case 9: cfg.sens = clampf(cfg.sens + d * 0.2f, 0.2f, 3); break; } saveCfg(); } }
    if (U.button(x + w / 2 - 40, y + h - 24, 80, 16, "BACK") || g_hit[VK_ESCAPE]) { g_settings = false; g_hit[VK_ESCAPE] = false; A.ui(S_CLICK, 0.4f); }
}
static const char* CONTROLS[] = {
    "W S / UP DOWN ........ PITCH (S = NOSE UP)", "A D / LEFT RIGHT ..... ROLL", "Q E .................. RUDDER, AND STEERING ON THE GROUND", "R F / SHIFT CTRL ..... THROTTLE   (Z IDLE, X FULL)",
    "B / SPACE ............ WHEEL BRAKES", "G .................... GEAR UP / DOWN", "[ ] .................. FLAPS UP / DOWN", ", . / HOME END ....... ELEVATOR TRIM",
    "C .................... CAMERA: CHASE, COCKPIT, FLYBY", "RIGHT MOUSE DRAG ..... LOOK AROUND   WHEEL: ZOOM", "M .................... MAP", "ENTER ................ END THE FLIGHT ONCE STOPPED", "ESC .................. PAUSE", "A JOYSTICK WORKS TOO: STICK, THROTTLE, TWIST RUDDER" };
static void drawHelp(float x, float y) { for (size_t i = 0; i < sizeof CONTROLS / sizeof CONTROLS[0]; i++) U.text(x, y + i * 11, CONTROLS[i], CREAM); }

static void sceneBackdrop(float t, const Craft* c) {   // the craft parked on the apron at Home Field, camera slowly orbiting
    if (c && B.dirty) builderRefresh(); vec3 ctr = B.dpos + V(0, 1.0f, 0);
    float yaw = t * 0.08f + 0.6f; float d = tmax(B.an.span, 8.0f) * 1.05f + 6; vec3 p = ctr + V(sinf(yaw) * d, d * 0.28f + 1.5f, cosf(yaw) * d);
    setCam(p, ctr - p, V(0, 1, 0), 50 * DEG); setEnv(p.y); F.shadowC = B.dpos; F.shadowR = tmax(B.an.span, 10.0f) * 0.9f;
    if (c) { Anim an = restAnim(); drawCraft(*c, an, B.dpos, B.dq, B.dcom); }
}

static void titleFrame(float dt) {
    g_demoT += dt; AP& ap = g_demoAP; ap.hdg = wrapAngle(ap.hdg + dt * 0.08f); for (int i = 0; i < 8; i++) { autopilot(g_demo, ap, dt / 8); g_demo.step(WD, dt / 8); } if (g_demo.state != FL_FLYING || g_demoT > 240) { g_demoPlan = (g_demoPlan + 3) % NPLANS; if (g_demoPlan == 0 || g_demoPlan == 8) g_demoPlan = 4; resetDemo(); }
    Plane& P = g_demo; vec3 side = P.right(); vec3 cp = P.pos + side * 22 + V(0, 4, 0) - P.fwd() * 10; setCam(cp, P.pos - cp, V(0, 1, 0), 45 * DEG); setEnv(cp.y); F.shadowC = P.pos; F.shadowR = 20;
    Anim an = restAnim(); an.ail = P.roll; an.elev = P.pitch; an.rud = P.yaw; an.gear = P.gear; for (size_t e = 0; e < P.engs.size() && e < 8; e++) { an.prop[e] = -P.engs[e].propAng; an.rpm[e] = P.engs[e].rpm; an.burner[e] = P.engs[e].burning; }
    drawCraft(P.craft, an, P.pos, P.q, P.com);
    A.flight = 1; A.engType = 1; A.engRpm = P.engs.empty() ? 0 : P.engs[0].rpm; A.engThr = P.throttle * 0.6f; A.engCyl = 12; A.engCount = 1; A.engBlades = 3; A.wind = P.tas * 0.6f; A.music = 0.0f; A.inside = 0;
    uiBegin(); float cx = R.W * 0.5f; int k = R.W >= 700 ? 8 : 6;
    U.text(cx - Ui::width("FLIE", k) / 2, R.H * 0.12f, "FLIE", CREAM, k, 0);
    U.textf(cx, R.H * 0.12f + 8 * k + 6, AMBER, 1, 1, "BUILD FLYING MACHINES. FLY THEM. TRY NOT TO DIE.");
    float bw = 170, by = R.H * 0.5f; if (g_settings) { drawSettings(); return; }
    if (g_haveSave) { if (U.button(cx - bw / 2, by, bw, 18, "CONTINUE CAREER")) { char p[MAX_PATH]; savePath(p, false); CR.load(p, false); g_state = ST_HANGAR; g_tab = 0; B.dirty = true; A.ui(S_CLICK2, 0.5f); } by += 22; }
    if (U.button(cx - bw / 2, by, bw, 18, g_newConfirm ? "SURE? ERASES CAREER" : "NEW CAREER", true, g_newConfirm, RED)) { if (g_haveSave && !g_newConfirm) g_newConfirm = true; else { CR.fresh(false); saveCareer(); g_haveSave = true; g_newConfirm = false; g_state = ST_HANGAR; g_tab = 0; B.dirty = true; A.ui(S_CLICK2, 0.5f); } } by += 22;
    if (U.button(cx - bw / 2, by, bw, 18, "SANDBOX: EVERYTHING UNLOCKED")) { char p[MAX_PATH]; savePath(p, true); if (!CR.load(p, true)) CR.fresh(true); CR.sandbox = true; g_state = ST_HANGAR; g_tab = 0; B.dirty = true; A.ui(S_CLICK2, 0.5f); } by += 22;
    if (U.button(cx - bw / 2, by, bw, 18, "SETTINGS")) { g_settings = true; A.ui(S_CLICK, 0.4f); } by += 22;
    if (U.button(cx - bw / 2, by, bw, 18, "QUIT")) g_quit = true;
    U.textf(R.W - 6, R.H - 12, GREY, 1, 2, "%s FLYING OVERHEAD", PLANS[g_demoPlan].name);
}

static void hangarTop(const char* title) {
    U.rect(0, 0, (float)R.W, 30, C(0.07f, 0.075f, 0.08f, 0.92f)); U.rect(0, 30, (float)R.W, 1, RIM); U.text(8, 7, title, CREAM, 2);
    U.textf(R.W - 8, 5, CR.sandbox ? GREY : GOLD, 1, 2, "%s", CR.sandbox ? "SANDBOX" : money(CR.money).c_str()); U.textf(R.W - 8, 17, SKY, 1, 2, "%d RP", CR.rp);
}
static void hangarFrame(float dt) {
    sceneBackdrop(g_time, &CR.cur); A.flight = 0; A.music = 1;
    uiBegin(); hangarTop("FLIE AERO WORKS");
    const char* tabs[4] = { "MISSIONS", "RESEARCH", "WORKSHOP", "MAIN MENU" }; float tx = 8;
    for (int i = 0; i < 4; i++) { float w = (float)Ui::width(tabs[i]) + 20; if (U.button(tx, 36, w, 17, tabs[i], true, g_tab == i)) { A.ui(S_CLICK, 0.4f); if (i == 2) { g_state = ST_BUILD; B.sel = -1; B.dirty = true; } else if (i == 3) { saveCareer(); g_state = ST_TITLE; resetDemo(); } else g_tab = i; } tx += w + 4; }
    if (g_settings) { drawSettings(); return; }
    if (g_hit[VK_ESCAPE]) { saveCareer(); g_state = ST_TITLE; resetDemo(); return; }
    if (g_tab == 0) {
        // the list
        float lx = 8, ly = 60, lw = tmin(230.0f, R.W * 0.36f), lh = R.H - 68.0f; U.panel(lx, ly, lw, lh); U.text(lx + 8, ly + 6, "MISSIONS", GOLD);
        std::vector<int> ids; for (int i = 0; i < NMISSIONS; i++) if (CR.missionOpen(i) || CR.missionDone(i)) ids.push_back(i); for (int k = 0; k < 3; k++) if (CR.con[k].valid) ids.push_back(100 + k);
        float ry = ly + 18; bool chHead = false;
        for (int id : ids) { if (id >= 100 && !chHead) { ry += 4; U.text(lx + 8, ry, "CHARTERS", GOLD); ry += 12; chHead = true; } if (ry > ly + lh - 16) break;
            bool dn = id < 100 && CR.missionDone(id); bool act = CR.active == id; char lb[64]; if (id < 100) snprintf(lb, sizeof lb, "%s", MISSIONS[id].name); else snprintf(lb, sizeof lb, "%s  %.0f KG", FIELDS[CR.con[id - 100].target].name, CR.con[id - 100].payload);
            bool ov = U.over(lx + 4, ry - 2, lw - 8, 12); if (g_msel == id) U.rect(lx + 4, ry - 2, lw - 8, 12, C(0.4f, 0.32f, 0.12f, 0.6f)); else if (ov) U.rect(lx + 4, ry - 2, lw - 8, 12, C(1, 1, 1, 0.08f));
            U.text(lx + 10, ry, lb, dn ? GREY : act ? GREEN : CREAM); if (dn) U.text(lx + lw - 40, ry, "DONE", GREY); else if (act) U.text(lx + lw - 50, ry, "ACTIVE", GREEN);
            if (ov && U.click) { g_msel = id; A.ui(S_CLICK, 0.3f); } ry += 13; }
        // the details
        float dx = lx + lw + 8, dw = R.W - dx - 8, dh = tmin(lh, 220.0f); U.panel(dx, ly, dw, dh); int id = g_msel; bool valid = (id >= 0 && id < NMISSIONS && (CR.missionOpen(id) || CR.missionDone(id))) || (id >= 100 && id < 103 && CR.con[id - 100].valid);
        if (!valid) { U.para(dx + 10, ly + 10, dw - 20, "Pick a mission on the left. Accept it, then fit out an aeroplane in the WORKSHOP and launch. Missions pay money and research points (RP); research unlocks new parts and the plans of famous aircraft.\n\nCrash and the aeroplane is gone. Land at an airfield and it's recovered in full.", CREAM, 1, 11); }
        else {
            float y = ly + 8; char brief[300]; int rew, rp; float pay; int tgt; int st = 0;
            if (id < 100) { const Mission& m = MISSIONS[id]; U.text(dx + 10, y, m.name, GOLD, 2); snprintf(brief, sizeof brief, "%s", m.brief); rew = m.reward; rp = m.rp; pay = m.payload; tgt = m.target; st = m.start; }
            else { const Contract& c = CR.con[id - 100]; U.text(dx + 10, y, "CHARTER", GOLD, 2); snprintf(brief, sizeof brief, "A paying customer needs %.0f kg flown from Home Field to %s, %.1f km away. Land there and roll to a stop.", c.payload, FIELDS[c.target].name, len(fieldPos(FIELDS[c.target]) - fieldPos(FIELDS[0])) / 1000); rew = c.reward; rp = c.rp; pay = c.payload; tgt = c.target; }
            y += 22; y = U.para(dx + 10, y, dw - 20, brief, CREAM, 1, 11) + 6;
            U.textf(dx + 10, y, CREAM, 1, 0, "STARTS AT: %s", FIELDS[st].name); y += 11; if (tgt >= 0) { U.textf(dx + 10, y, CREAM, 1, 0, "DESTINATION: %s (%s)", FIELDS[tgt].name, FIELDS[tgt].mat == 3 ? "PAVED" : FIELDS[tgt].mat == 4 ? "GRASS" : "GRAVEL"); y += 11; }
            if (pay > 0) { U.textf(dx + 10, y, CREAM, 1, 0, "PAYLOAD: %.0f KG%s", pay, pay > 80 ? "  (NEEDS A CARGO HOLD)" : "  (FITS IN THE COCKPIT)"); y += 11; }
            U.textf(dx + 10, y + 4, GOLD, 1, 0, "REWARD: %s   %d RP", CR.sandbox ? "-" : money(rew).c_str(), rp); y += 22;
            bool dn = id < 100 && CR.missionDone(id);
            if (dn) U.text(dx + 10, y, "COMPLETED.", GREY);
            else if (CR.active == id) { if (U.button(dx + 10, y, 110, 17, "TO THE WORKSHOP", true, true, GREEN)) { g_state = ST_BUILD; B.sel = -1; B.dirty = true; A.ui(S_CLICK, 0.4f); } if (U.button(dx + 126, y, 80, 17, "ABANDON")) { CR.active = -1; B.dirty = true; saveCareer(); A.ui(S_CLICK, 0.4f); } }
            else if (U.button(dx + 10, y, 110, 17, "ACCEPT")) { CR.active = id; B.dirty = true; saveCareer(); A.ui(S_CLICK2, 0.5f); }
        }
        if (R.H - 68 > dh + 30) { float sy = ly + dh + 6; U.panel(dx, sy, dw, tmin(70.0f, R.H - sy - 8)); U.textf(dx + 10, sy + 8, CREAM, 1, 0, "FLIGHTS %d   CRASHES %d   MISSIONS %d/%d   AIRFIELDS VISITED %d/%d", CR.flights, CR.crashes, [&]() { int n = 0; for (int i = 0; i < NMISSIONS; i++) n += CR.missionDone(i); return n; }(), NMISSIONS, [&]() { int n = 0; for (int i = 0; i < NFIELDS; i++) n += (CR.visited >> i) & 1; return n; }(), NFIELDS);
            U.textf(dx + 10, sy + 22, GREY, 1, 0, "CURRENT DESIGN: %s", CR.cur.name); }
    } else if (g_tab == 1) {
        // the tech tree
        static const char* SHORT[11] = { "PIONEER", "BIPLANES", "LIGHT A/C", "FLAPS", "MONOCOQUE", "RADIALS", "V12", "LAMINAR", "TURBOJET", "SWEPT", "ROCKETRY" };
        static const float POS[11][2] = { {0, 1.5f}, {1, 0.5f}, {1, 2.5f}, {2, 2.5f}, {3, 1.5f}, {4, 0.5f}, {4, 2.5f}, {5, 2.5f}, {5, 0.5f}, {6, 1.5f}, {7, 1.5f} };
        float top = 62, avail = R.H - top - 120; float cw = tmin(92.0f, (R.W - 16) / 8.0f - 6), ch = 30, gx = (R.W - 16 - cw) / 7.0f, gy = tmin(avail / 3.2f, 48.0f);
        auto nodeXY = [&](int i, float* x, float* y) { *x = 8 + POS[i][0] * gx; *y = top + POS[i][1] * gy; };
        for (int i = 0; i < NTECH; i++) for (int k = 0; k < 2; k++) { int r2 = TECHS[i].req[k]; if (r2 < 0) continue; float x0, y0, x1, y1; nodeXY(r2, &x0, &y0); nodeXY(i, &x1, &y1); Col c = CR.has(r2) ? C(0.7f, 0.6f, 0.35f, 0.9f) : C(0.35f, 0.35f, 0.35f, 0.9f); float mx = (x0 + cw + x1) * 0.5f;
            U.line(x0 + cw, y0 + ch / 2, mx, y0 + ch / 2, 2, c); U.line(mx, y0 + ch / 2, mx, y1 + ch / 2, 2, c); U.line(mx, y1 + ch / 2, x1, y1 + ch / 2, 2, c); }
        for (int i = 0; i < NTECH; i++) { float x, y; nodeXY(i, &x, &y); bool own = CR.has(i), open = CR.techOpen(i); Col rim = own ? GREEN : open ? AMBER : C(0.35f, 0.35f, 0.35f, 1); Col body = g_tsel == i ? C(0.3f, 0.25f, 0.12f, 0.95f) : C(0.08f, 0.09f, 0.1f, 0.95f);
            U.panel(x, y, cw, ch, body, rim); U.textf(x + cw / 2, y + 6, own ? GREEN : open ? CREAM : GREY, 1, 1, "%s", SHORT[i]); if (own) U.textf(x + cw / 2, y + 17, GREEN, 1, 1, "OWNED"); else U.textf(x + cw / 2, y + 17, open && CR.rp >= TECHS[i].cost ? GOLD : GREY, 1, 1, "%d RP", TECHS[i].cost);
            if (U.over(x, y, cw, ch) && U.click) { g_tsel = i; A.ui(S_CLICK, 0.3f); } }
        // the details
        float dy = R.H - 112.0f; U.panel(8, dy, R.W - 16.0f, 104); int t = g_tsel; U.text(18, dy + 8, TECHS[t].name, GOLD, 2); U.para(18, dy + 28, R.W * 0.45f, TECHS[t].desc, CREAM, 1, 11);
        std::string parts; for (int d = 0; d < NDEFS; d++) if (DEFS[d].tech == t) { if (!parts.empty()) parts += ", "; parts += DEFS[d].name; } U.para(R.W * 0.5f, dy + 8, R.W * 0.5f - 24, ("PARTS: " + parts).c_str(), CREAM, 1, 10);
        float by = dy + 78; if (CR.has(t)) U.text(18, by + 4, "RESEARCHED.", GREEN);
        else if (!CR.techOpen(t)) U.text(18, by + 4, "RESEARCH THE TECHNOLOGIES BEFORE IT FIRST.", GREY);
        else { char lb[48]; snprintf(lb, sizeof lb, "RESEARCH  %d RP", TECHS[t].cost); if (U.button(18, by, 130, 17, lb, CR.rp >= TECHS[t].cost)) { CR.rp -= TECHS[t].cost; CR.tech |= 1u << t; A.ui(S_RESEARCH, 0.6f); saveCareer(); LOG("researched %s", TECHS[t].name); } if (CR.rp < TECHS[t].cost) U.textf(156, by + 4, GREY, 1, 0, "YOU HAVE %d RP. FLY MISSIONS AND CHARTERS TO EARN MORE.", CR.rp); }
    }
}

// ---- the workshop
static void workshopFrame(float dt) {
    if (B.dirty) builderRefresh(); Craft& c = CR.cur; A.flight = 0; A.music = 1;
    // camera orbit (right drag), zoom (wheel)
    uiBegin(); bool overUi = U.mx < 176 || U.mx > R.W - 196 || U.my < 34 || B.popup;
    if (g_mb[1]) { B.yaw += g_mx * 0.005f * cfg.sens; B.pitch = clampf(B.pitch + g_my * 0.004f * cfg.sens, -0.2f, 1.3f); }
    if (!overUi && g_wheel) B.dist = clampf(B.dist * powf(0.88f, (float)g_wheel), 3, 80);
    float span = tmax(B.an.span, 6.0f); if (B.dist <= 0) B.dist = span * 1.2f + 5;
    vec3 ctr = bodyToBuilder(V(0, 0, B.camFocusZ)); vec3 cp = ctr + V(sinf(B.yaw) * cosf(B.pitch), sinf(B.pitch), cosf(B.yaw) * cosf(B.pitch)) * B.dist; cp.y = tmax(cp.y, FIELDS[0].h + 0.5f);
    setCam(cp, ctr - cp, V(0, 1, 0), 50 * DEG); setEnv(cp.y); F.shadowC = B.dpos; F.shadowR = span * 0.9f;
    Anim an = restAnim(); drawCraft(c, an, B.dpos, B.dq, B.dcom, B.sel, 0.5f + 0.5f * sinf(g_time * 6));
    // centre of mass / lift markers
    { float sx, sy; if (project(bodyToBuilder(B.an.com), &sx, &sy)) { U.disc(sx, sy, 6, C(0.05f, 0.05f, 0.05f, 1), 12); U.disc(sx, sy, 5, GOLD, 12); U.quad(sx, sy, sx + 5, sy, sx, sy - 5, sx, sy, INK); U.quad(sx, sy, sx - 5, sy, sx, sy + 5, sx, sy, INK); U.tri(sx, sy, sx + 5, sy, sx, sy - 5, INK); U.tri(sx, sy, sx - 5, sy, sx, sy + 5, INK); }
      if (B.an.wings && project(bodyToBuilder(B.an.col), &sx, &sy)) { U.ring(sx, sy, 4, 6, SKY, 12); U.line(sx, sy + 6, sx, sy + 14, 2, SKY); U.tri(sx - 3, sy + 12, sx + 3, sy + 12, sx, sy + 16, SKY); } }
    // picking parts in the 3D view
    if (!overUi && U.click) { int best = -1; float bd = 16; for (size_t i = 0; i < c.parts.size(); i++) for (int s = 0; s < (mirrored(c.parts[i]) ? 2 : 1); s++) { float sx, sy; if (project(bodyToBuilder(partAnchor(c.parts[i], s == 1)), &sx, &sy)) { float d = sqrtf((sx - U.mx) * (sx - U.mx) + (sy - U.my) * (sy - U.my)); if (d < bd) { bd = d; best = (int)i; } } } B.sel = best; if (best >= 0) A.ui(S_CLICK, 0.3f); }
    // keyboard: move the selected part, delete, undo
    if (B.sel >= (int)c.parts.size()) B.sel = -1;
    if (B.sel >= 0 && !B.naming) { Part& p = c.parts[B.sel]; float st = g_key[VK_SHIFT] ? 0.5f : g_key[VK_CONTROL] ? 0.02f : 0.1f; vec3 mv = V(0, 0, 0);
        if (g_hit[VK_UP] || g_hit['W']) mv.z += st; if (g_hit[VK_DOWN] || g_hit['S']) mv.z -= st; if (g_hit[VK_PRIOR] || g_hit['R']) mv.y += st; if (g_hit[VK_NEXT] || g_hit['F']) mv.y -= st; if (g_hit[VK_RIGHT] || g_hit['D']) mv.x += st; if (g_hit[VK_LEFT] || g_hit['A']) mv.x -= st;
        if (len(mv) > 0) { pushUndo(); int k = DEFS[p.def].kind; if (k == K_FUSE || k == K_COCKPIT || k == K_CARGO) mv.x = 0; p.pos += mv; if (k == K_WING || k == K_HTAIL) p.pos.x = tmax(0.0f, p.pos.x); B.dirty = true; }
        if (g_hit[VK_DELETE] || g_hit[VK_BACK]) { pushUndo(); c.parts.erase(c.parts.begin() + B.sel); B.sel = -1; B.dirty = true; A.ui(S_CLICK, 0.4f); } }
    if (g_key[VK_CONTROL] && g_hit['Z'] && !B.undo.empty()) { CR.cur = B.undo.back(); B.undo.pop_back(); B.dirty = true; B.sel = -1; bmsg("UNDONE."); }
    if (g_hit[VK_ESCAPE]) { if (B.popup) B.popup = 0; else if (B.naming) B.naming = false; else { saveCareer(); g_state = ST_HANGAR; } g_hit[VK_ESCAPE] = false; }
    // name typing
    if (B.naming) { for (char ch : g_chars) { size_t n = strlen(c.name); if (ch >= 'a' && ch <= 'z') ch -= 32; if (((ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') || ch == ' ' || ch == '-') && n < 20) { c.name[n] = ch; c.name[n + 1] = 0; } } if (g_hit[VK_BACK]) { size_t n = strlen(c.name); if (n) c.name[n - 1] = 0; } if (g_hit[VK_RETURN]) B.naming = false; }
    // ---- top bar
    U.rect(0, 0, (float)R.W, 30, C(0.07f, 0.075f, 0.08f, 0.94f)); U.rect(0, 30, (float)R.W, 1, RIM);
    float x = 6; if (U.button(x, 6, 44, 18, "BACK")) { saveCareer(); g_state = ST_HANGAR; A.ui(S_CLICK, 0.4f); } x += 48;
    if (U.button(x, 6, 40, 18, "NEW")) { pushUndo(); c.parts.clear(); snprintf(c.name, sizeof c.name, "NEW DESIGN"); B.sel = -1; B.dirty = true; } x += 44;
    if (U.button(x, 6, 48, 18, "PLANS", true, B.popup == 1)) B.popup = B.popup == 1 ? 0 : 1; x += 52;
    if (U.button(x, 6, 42, 18, "LOAD", true, B.popup == 2)) B.popup = B.popup == 2 ? 0 : 2; x += 46;
    if (U.button(x, 6, 42, 18, "SAVE", true, B.popup == 3)) B.popup = B.popup == 3 ? 0 : 3; x += 46;
    { char nb[48]; snprintf(nb, sizeof nb, "%s%s", c.name, B.naming && fmodf(g_time, 1) < 0.5f ? "_" : ""); float w = (float)tmax(90, Ui::width(nb) + 14); if (U.button(x, 6, w, 18, nb, true, B.naming)) { B.naming = !B.naming; } x += w + 4; }
    float rx = R.W - 6.0f; char lb[64]; bool canPay = CR.sandbox || CR.money >= (int)B.an.cost;
    snprintf(lb, sizeof lb, CR.sandbox ? "FLY" : "LAUNCH %s", money((long long)B.an.cost).c_str()); float lw = (float)Ui::width(lb) + 16; rx -= lw;
    bool launchOk = B.an.cockpits > 0 && B.an.wings > 0 && canPay;
    if (U.button(rx, 6, lw, 18, lb, launchOk, false, GREEN)) { saveCareer(); startFlight(false, B.startField); A.ui(S_CLICK2, 0.5f); return; }
    if (!CR.sandbox) { rx -= 82; if (U.button(rx, 6, 78, 18, "TEST FLIGHT", B.an.cockpits > 0 && B.an.wings > 0)) { saveCareer(); startFlight(true, B.startField); A.ui(S_CLICK2, 0.5f); return; } }
    // ---- left: the catalogue
    static const int CATK[6][2] = { {K_FUSE, K_COCKPIT}, {K_WING, -1}, {K_HTAIL, K_VTAIL}, {K_ENGINE, -1}, {K_GEAR, -1}, {K_TANK, K_CARGO} }; static const char* CATN[6] = { "BODY", "WINGS", "TAIL", "POWER", "GEAR", "TANKS" };
    U.panel(4, 34, 170, R.H - 38.0f); float cy2 = 40; for (int i = 0; i < 6; i++) { if (U.button(8 + (i % 3) * 54, cy2 + (i / 3) * 18, 52, 16, CATN[i], true, B.cat == i)) { B.cat = i; A.ui(S_CLICK, 0.3f); } } cy2 += 40;
    B.hoverDef = -1; for (int d = 0; d < NDEFS; d++) { int k = DEFS[d].kind; if (k != CATK[B.cat][0] && k != CATK[B.cat][1]) continue; if (k == K_CARGO && B.cat != 5) continue; bool ok = CR.partOk(d); if (cy2 > R.H - 70) break;
        bool ov = U.over(8, cy2 - 2, 162, 24); U.rect(8, cy2 - 2, 162, 23, ov ? C(1, 1, 1, 0.1f) : C(0, 0, 0, 0.2f)); U.text(12, cy2, DEFS[d].name, ok ? CREAM : GREY);
        char sub[64]; if (k == K_ENGINE) snprintf(sub, sizeof sub, DEFS[d].eng == E_PROP ? "%.0f KW  %.0f KG" : "%.1f KN  %.0f KG", DEFS[d].eng == E_PROP ? DEFS[d].power : DEFS[d].power / 1000, DEFS[d].mass); else if (k == K_TANK) snprintf(sub, sizeof sub, "%.0f KG FUEL", DEFS[d].cap); else if (k == K_CARGO) snprintf(sub, sizeof sub, "%.0f KG CARGO", DEFS[d].cap); else if (k == K_WING || k == K_HTAIL || k == K_VTAIL) snprintf(sub, sizeof sub, "%s/M2  G LIMIT %.0f", money((long long)DEFS[d].cost).c_str(), DEFS[d].glim); else snprintf(sub, sizeof sub, "%s", money((long long)DEFS[d].cost).c_str());
        U.text(12, cy2 + 10, ok ? sub : TECHS[DEFS[d].tech].name, ok ? GREY : C(0.5f, 0.3f, 0.25f, 1)); if (ov) B.hoverDef = d; if (ov && U.click && ok) { addPart(d); } cy2 += 26; }
    { int d = B.hoverDef >= 0 ? B.hoverDef : (B.sel >= 0 ? c.parts[B.sel].def : -1); if (d >= 0) { U.rect(6, R.H - 66.0f, 166, 60, C(0, 0, 0, 0.35f)); U.para(10, R.H - 62.0f, 158, DEFS[d].desc, CREAM, 1, 10); } }
    // ---- right: numbers, warnings, the selected part
    float px = R.W - 192.0f; U.panel(px, 34, 188, R.H - 38.0f); float yy = 40; const Analysis& a = B.an;
    auto row = [&](const char* k, Col col, const char* fmt, ...) { char b[64]; va_list ap; va_start(ap, fmt); vsnprintf(b, sizeof b, fmt, ap); va_end(ap); U.text(px + 8, yy, k, GREY); U.text(px + 180 - Ui::width(b), yy, b, col); yy += 10; };
    row("COST", CREAM, "%s", money((long long)a.cost).c_str()); row("MASS EMPTY", CREAM, "%.0f KG", a.dry); row("FUEL", CREAM, "%.0f / %.0f KG", a.fuelMass, a.fuelCap); if (payloadOf(CR.active) > 0) row("PAYLOAD", AMBER, "%.0f / %.0f KG", payloadOf(CR.active), a.payloadCap > 0 ? a.payloadCap : 80.0f); row("TAKE-OFF MASS", CREAM, "%.0f KG", a.gross);
    row("WING AREA", CREAM, "%.1f M2", a.wingArea); row("SPAN", CREAM, "%.1f M", a.span); row("WING LOADING", CREAM, "%.0f KG/M2", a.wingLoad);
    if (a.power > 0) row("POWER", CREAM, "%.0f HP", a.power * 1.341f); else row("THRUST", CREAM, "%.1f KN", a.thrustStatic / 1000); row("THRUST/WEIGHT", a.tw < 0.15f ? RED : CREAM, "%.2f", a.tw);
    row("STALL SPEED", CREAM, "%.0f KM/H", a.stallKmh); if (a.flaps) row(" WITH FLAPS", CREAM, "%.0f KM/H", a.stallFlapKmh); row("STATIC MARGIN", a.margin < 0.02f || a.margin > 0.45f ? RED : GREEN, "%.0f%% MAC", a.margin * 100); row("G LIMIT", CREAM, "%.0f G", a.glim);
    yy += 2; for (size_t i = 0; i < a.warn.size() && i < 4; i++) { yy = U.para(px + 8, yy, 174, a.warn[i].c_str(), RED, 1, 10); }
    yy += 4; U.rect(px + 6, yy, 176, 1, RIM); yy += 5;
    if (B.sel >= 0) { Part& p = c.parts[B.sel]; const PartDef& D = DEFS[p.def]; U.text(px + 8, yy, D.name, GOLD); yy += 12;
        struct Prm { const char* n; float* v; float st, lo, hi; const char* u; } prm[10]; int np = 0;
        auto P2 = [&](const char* n, float* v, float st, float lo, float hi, const char* u) { prm[np].n = n; prm[np].v = v; prm[np].st = st; prm[np].lo = lo; prm[np].hi = hi; prm[np].u = u; np++; };
        P2("FWD/AFT", &p.pos.z, 0.1f, -30, 30, "M"); P2("UP/DOWN", &p.pos.y, 0.05f, -5, 5, "M"); if (D.kind != K_FUSE && D.kind != K_COCKPIT && D.kind != K_CARGO) P2("SIDEWAYS", &p.pos.x, 0.1f, 0, 16, "M");
        if (D.kind == K_FUSE || D.kind == K_COCKPIT || D.kind == K_CARGO) { P2("LENGTH", &p.a, 0.1f, 0.4f, 14, "M"); P2("WIDTH", &p.b, 0.05f, 0.4f, 3.5f, "M"); P2("HEIGHT", &p.e, 0.05f, 0.4f, 3.5f, "M"); P2("FRONT SIZE", &p.d, 0.05f, 0.05f, 1.5f, "X"); P2("REAR SIZE", &p.c, 0.05f, 0.05f, 1.5f, "X"); }
        if (D.kind == K_WING || D.kind == K_HTAIL) { P2("SEMI-SPAN", &p.a, 0.1f, 0.3f, 18, "M"); P2("ROOT CHORD", &p.b, 0.05f, 0.3f, 6, "M"); P2("TAPER", &p.c, 0.05f, 0.2f, 1, "X"); P2("DIHEDRAL", &p.d, 1, -10, 15, "DEG"); P2("INCIDENCE", &p.e, 0.5f, -4, 8, "DEG"); P2("SWEEP", &p.f, 1, 0, D.maxSweep, "DEG"); }
        if (D.kind == K_VTAIL) { P2("HEIGHT", &p.a, 0.05f, 0.3f, 5, "M"); P2("ROOT CHORD", &p.b, 0.05f, 0.3f, 5, "M"); P2("TAPER", &p.c, 0.05f, 0.2f, 1, "X"); P2("SWEEP", &p.f, 1, 0, D.maxSweep, "DEG"); }
        if (D.kind == K_GEAR) P2("LEG LENGTH", &p.a, 0.05f, 0.2f, 3, "M");
        for (int i = 0; i < np && yy < R.H - 44; i++) { U.text(px + 8, yy + 3, prm[i].n, GREY); U.textf(px + 126, yy + 3, CREAM, 1, 2, "%.2f %s", *prm[i].v, prm[i].u);
            float k = g_key[VK_SHIFT] ? 5.0f : 1.0f; if (U.button(px + 132, yy, 22, 13, "-")) { pushUndo(); *prm[i].v = clampf(*prm[i].v - prm[i].st * k, prm[i].lo, prm[i].hi); B.dirty = true; } if (U.button(px + 158, yy, 22, 13, "+")) { pushUndo(); *prm[i].v = clampf(*prm[i].v + prm[i].st * k, prm[i].lo, prm[i].hi); B.dirty = true; } yy += 15; }
        if (U.button(px + 8, R.H - 40.0f, 80, 16, "REMOVE", true, false, RED)) { pushUndo(); c.parts.erase(c.parts.begin() + B.sel); B.sel = -1; B.dirty = true; }
    } else { yy = U.para(px + 8, yy, 174, "CLICK A PART TO EDIT IT. ADD PARTS FROM THE LEFT. RIGHT-DRAG TO TURN THE VIEW, WHEEL TO ZOOM. ARROWS + PGUP/PGDN MOVE THE SELECTED PART (SHIFT: FASTER, CTRL: FINER). DEL REMOVES. CTRL+Z UNDOES.", GREY, 1, 10); }
    // paint, fuel, start field
    { float by = R.H - 22.0f; char pb[48]; snprintf(pb, sizeof pb, "PAINT: %s", PAINTS[c.paint % NPAINT].name); if (U.button(px + 6, by, 112, 16, pb)) { c.paint = (c.paint + 1) % NPAINT; A.ui(S_CLICK, 0.3f); }
      char fb[24]; snprintf(fb, sizeof fb, "FUEL %d%%", (int)(c.fuel * 100 + 0.5f)); if (U.button(px + 122, by, 62, 16, fb)) { c.fuel = c.fuel > 0.99f ? 0.25f : c.fuel + 0.25f; B.dirty = true; A.ui(S_CLICK, 0.3f); } }
    if (CR.active < 0) { char sb[64]; snprintf(sb, sizeof sb, "TAKE OFF FROM: %s", FIELDS[B.startField].name); if (U.button(180, R.H - 22.0f, (float)Ui::width(sb) + 16, 16, sb)) { for (int k = 0; k < NFIELDS; k++) { B.startField = (B.startField + 1) % NFIELDS; if (CR.sandbox || (CR.visited >> B.startField & 1)) break; } A.ui(S_CLICK, 0.3f); } }
    else U.textfo(180, R.H - 18.0f, GREEN, 1, 0, "MISSION: %s%s", activeName(CR.active), payloadOf(CR.active) > 0 ? "" : "");
    if (B.msgT > 0) { B.msgT -= dt; U.textfo(R.W * 0.5f, 40, AMBER, 1, 1, "%s", B.msg); }
    // ---- popups
    if (B.popup == 1) { float w = tmin(400.0f, R.W - 20.0f), h = 24 + NPLANS * 30.0f, x0 = (R.W - w) / 2, y0 = 40; U.panel(x0, y0, w, h); U.text(x0 + 10, y0 + 8, "HISTORICAL PLANS", GOLD);
        for (int i = 0; i < NPLANS; i++) { float y = y0 + 22 + i * 30.0f; bool ok = CR.has(PLANS[i].tech); char lb2[64]; snprintf(lb2, sizeof lb2, "%s (%d)", PLANS[i].name, PLANS[i].year); if (U.button(x0 + 8, y, w - 16, 27, "", ok)) { loadPlanIntoWorkshop(i); B.popup = 0; }
            U.text(x0 + 14, y + 4, lb2, ok ? CREAM : GREY); U.text(x0 + 14, y + 15, ok ? PLANS[i].blurb : TECHS[PLANS[i].tech].name, ok ? GREY : C(0.5f, 0.3f, 0.25f, 1)); } }
    if (B.popup == 2 || B.popup == 3) { float w = 260, h = 30 + NSLOTS * 20.0f, x0 = (R.W - w) / 2, y0 = 40; U.panel(x0, y0, w, h); U.text(x0 + 10, y0 + 8, B.popup == 2 ? "LOAD A DESIGN" : "SAVE THIS DESIGN TO...", GOLD);
        for (int i = 0; i < NSLOTS; i++) { char lb2[64]; snprintf(lb2, sizeof lb2, "%d. %s", i + 1, CR.used[i] ? CR.slots[i].name : "(EMPTY)"); if (U.button(x0 + 8, y0 + 24 + i * 20.0f, w - 16, 17, lb2, B.popup == 3 || CR.used[i])) {
            if (B.popup == 2) { pushUndo(); CR.cur = CR.slots[i]; B.sel = -1; B.dirty = true; bmsg("LOADED."); } else { CR.slots[i] = c; CR.used[i] = true; saveCareer(); bmsg("SAVED."); } B.popup = 0; A.ui(S_CLICK2, 0.4f); } } }
}

// ---- flying
static void flightControls(Plane& P, float dt) {
    float sc = cfg.assist ? ctrlScale(P) : 1.0f;
    float pin = (float)((g_key['S'] || g_key[VK_DOWN]) - (g_key['W'] || g_key[VK_UP])); if (cfg.invert) pin = -pin;
    float rin = (float)((g_key['D'] || g_key[VK_RIGHT]) - (g_key['A'] || g_key[VK_LEFT])); float yin = (float)(g_key['E'] - g_key['Q']);
    float tp = pin * sc, tr = rin * tmax(sc, 0.3f), ty = yin * tmax(sc, 0.35f);
    if (g_joy.ok) { if (fabsf(g_joy.y) > 0.01f) tp = g_joy.y * (cfg.invert ? -1 : 1) * (cfg.assist ? tmax(sc, 0.3f) : 1); if (fabsf(g_joy.x) > 0.01f) tr = g_joy.x; if (fabsf(g_joy.r) > 0.01f) ty = g_joy.r; }
    P.pitch = approach(P.pitch, tp, dt * (fabsf(tp) > fabsf(P.pitch) ? 2.5f : 4.0f)); P.roll = approach(P.roll, tr, dt * 4.0f); P.yaw = approach(P.yaw, ty, dt * 3.0f);
    bool rocket = !P.engs.empty() && DEFS[P.engs[0].def].eng == E_ROCKET;
    if (rocket) { if (g_hit['R'] || g_hit[VK_SHIFT]) P.throttle = clampf(floorf(P.throttle * 4 + 0.5f) / 4 + 0.25f, 0, 1); if (g_hit['F'] || g_hit[VK_CONTROL]) P.throttle = clampf(floorf(P.throttle * 4 + 0.5f) / 4 - 0.25f, 0, 1); }
    else { if (g_key['R'] || g_key[VK_SHIFT]) P.throttle = clampf(P.throttle + dt * 0.6f, 0, 1); if (g_key['F'] || g_key[VK_CONTROL]) P.throttle = clampf(P.throttle - dt * 0.6f, 0, 1); }
    if (g_hit['Z']) P.throttle = 0; if (g_hit['X']) P.throttle = 1; if (g_joy.ok && g_joy.z >= 0 && fabsf(g_joy.z - 0.5f) < 0.6f) { static float lastZ = -1; if (fabsf(g_joy.z - lastZ) > 0.01f) { P.throttle = g_joy.z; lastZ = g_joy.z; } }
    P.brake = (g_key['B'] || g_key[VK_SPACE] || (g_joy.ok && g_joy.b2)) ? 1.0f : (P.throttle < 0.02f && P.tas < 0.5f ? 0.6f : 0.0f);
    if (g_hit['G'] && P.hasRetract()) { if (P.onGround && P.gearT < 0.5f) banner("NOT ON THE GROUND", "THE SQUAT SWITCH SAYS NO", RED); else { P.gearT = P.gearT > 0.5f ? 0.0f : 1.0f; A.ui(S_GEAR, 0.5f); } }
    if (P.an.flaps) { if (g_hit[VK_OEM_6]) { P.flapsT = clampf(roundf(P.flapsT * 3) / 3 + 1.0f / 3, 0, 1); A.ui(S_FLAP, 0.4f); } if (g_hit[VK_OEM_4]) { P.flapsT = clampf(roundf(P.flapsT * 3) / 3 - 1.0f / 3, 0, 1); A.ui(S_FLAP, 0.4f); } }
    if (g_key[VK_OEM_COMMA] || g_key[VK_HOME]) P.trim = clampf(P.trim + dt * 0.12f, -0.5f, 0.5f); if (g_key[VK_OEM_PERIOD] || g_key[VK_END]) P.trim = clampf(P.trim - dt * 0.12f, -0.5f, 0.5f);
}
static bool g_map;
static void drawMap(Plane& P) {
    float s = tmin(R.W - 40.0f, R.H - 40.0f), x0 = (R.W - s) / 2, y0 = (R.H - s) / 2; U.panel(x0 - 6, y0 - 6, s + 12, s + 12); float cs = s / 96;
    for (int j = 0; j < 96; j++) for (int i = 0; i < 96; i++) U.rect(x0 + i * cs, y0 + j * cs, cs + 0.5f, cs + 0.5f, g_mapCol[j][i]);
    auto mp = [&](vec3 p, float* mx, float* my) { *mx = x0 + (p.x + WORLD) / (2 * WORLD) * s; *my = y0 + (p.z + WORLD) / (2 * WORLD) * s; };
    for (int i = 0; i < NFIELDS; i++) { float mx, my; mp(fieldPos(FIELDS[i]), &mx, &my); vec3 d = fieldDir(FIELDS[i]); float L = FIELDS[i].len / (2 * WORLD) * s * 0.5f + 2; U.line(mx - d.x * L, my - d.z * L, mx + d.x * L, my + d.z * L, 3, C(0.1f, 0.1f, 0.1f, 1)); U.line(mx - d.x * L, my - d.z * L, mx + d.x * L, my + d.z * L, 1.5f, C(0.95f, 0.95f, 0.9f, 1)); U.textfo(mx + 6, my + 4, (CR.visited >> i & 1) ? CREAM : AMBER, 1, 0, "%s", FIELDS[i].name); }
    for (const Town& t : TOWNS) { float mx, my; mp(V(t.x, 0, t.z), &mx, &my); U.rect(mx - 1.5f, my - 1.5f, 3, 3, C(0.7f, 0.3f, 0.25f, 1)); }
    for (size_t i = 0; i < FL.rings.size(); i++) { float mx, my; mp(FL.rings[i].p, &mx, &my); U.ring(mx, my, 2, 4, (int)i == FL.ringI ? GOLD : (int)i < FL.ringI ? GREY : AMBER, 10); }
    int tg = targetOf(FL.active); if (tg >= 0 && !FL.done) { float mx, my; mp(fieldPos(FIELDS[tg]), &mx, &my); U.ring(mx, my, 6, 8, GOLD, 16); }
    float mx, my; mp(P.pos, &mx, &my); vec3 f = P.fwd(); float fl = sqrtf(f.x * f.x + f.z * f.z) + 1e-4f; float dx = f.x / fl, dz = f.z / fl; U.tri(mx + dx * 8, my + dz * 8, mx - dx * 5 - dz * 5, my - dz * 5 + dx * 5, mx - dx * 5 + dz * 5, my - dz * 5 - dx * 5, C(1, 0.9f, 0.2f, 1));
    U.text(x0 + 4, y0 + 4, "N", CREAM, 2); U.textfo(x0 + s - 4, y0 + s - 12, GREY, 1, 2, "10 KM = %d PX", (int)(10000 / (2 * WORLD) * s));
}
static void flightFrame(float dt) {
    Plane& P = FL.P; uiBegin();
    if (g_hit[VK_ESCAPE]) { if (g_map) g_map = false; else if (g_settings) g_settings = false; else if (g_help) g_help = false; else FL.paused = !FL.paused; A.ui(S_CLICK, 0.3f); }
    bool run = !FL.paused && !g_settings;
    if (run) {
        if (g_hit['M']) g_map = !g_map; if (g_hit['C']) { FL.cam = (FL.cam + 1) % 3; FL.flyPos = V(0, -1e6f, 0); FL.lookYaw = FL.lookPitch = 0; }
        if (P.state == FL_FLYING) flightControls(P, dt);
        int n = (int)ceilf(dt * 240); n = tmax(1, tmin(n, 16)); float sdt = dt / n; bool wasFlying = P.state == FL_FLYING; float hardest = 0; bool touched = false; int tSurf = 0;
        for (int i = 0; i < n; i++) { P.step(WD, sdt); if (P.justTouched) { touched = true; hardest = tmax(hardest, P.touchV); tSurf = P.touchSurf; } }
        FL.time += dt;
        if (touched && hardest > 0.4f) { A.ui(hardest > 2.6f ? S_THUD : S_CHIRP, clampf(hardest * 0.25f, 0.15f, 0.8f)); if (hardest > 2.6f && P.state == FL_FLYING) banner("HARD LANDING", "", AMBER); for (int k = 0; k < 6; k++) puff(P.pos - V(0, 1, 0) + V(rnd(-2, 2), 0, rnd(-2, 2)), V(rnd(-1, 1), rnd(0.5f, 1.5f), rnd(-1, 1)), 1.5f, 0.8f, 1.5f, 2, tSurf == SF_RUNWAY ? V(0.75f, 0.75f, 0.75f) : V(0.6f, 0.52f, 0.38f)); }
        if (P.propStrike) { P.propStrike = false; A.ui(S_CLANK, 0.8f); banner("PROP STRIKE", "THE ENGINE IS WRECKED", RED); }
        if (wasFlying && P.state == FL_CRASHED) { A.ui(S_CRASH, 1.0f); FL.crashT = 0; vec3 v = P.vel * 0.35f; for (int k = 0; k < 60; k++) puff(P.pos + V(rnd(-3, 3), rnd(0, 2), rnd(-3, 3)), v + V(rnd(-8, 8), rnd(2, 14), rnd(-8, 8)), rnd(3, 7), rnd(0.15f, 0.5f), 0, 3, PAINTS[P.craft.paint % NPAINT].top * rnd(0.5f, 1.0f));
            for (int k = 0; k < 30; k++) puff(P.pos + V(rnd(-2, 2), rnd(0, 2), rnd(-2, 2)), V(rnd(-3, 3), rnd(1, 6), rnd(-3, 3)), rnd(0.4f, 1.2f), rnd(0.5f, 1.2f), 0.8f, 1, V(1, 1, 1));
            for (int k = 0; k < 20; k++) puff(P.pos + V(rnd(-2, 2), rnd(0, 2), rnd(-2, 2)), V(rnd(-4, 4), rnd(2, 6), rnd(-4, 4)), rnd(3, 6), rnd(1.0f, 2), 1.0f, 0, V(0.2f, 0.19f, 0.18f));
            if (P.ditched) for (int k = 0; k < 40; k++) puff(P.pos, V(rnd(-6, 6), rnd(4, 14), rnd(-6, 6)), 1.5f, 1.2f, 2, 2, V(0.9f, 0.95f, 1.0f)); banner("CRASHED", P.crashWhy, RED); }
        if (P.state == FL_CRASHED) { FL.crashT += dt; if (!P.ditched && rnd() < dt * 12) { puff(P.pos + V(rnd(-2, 2), 0.5f, rnd(-2, 2)), V(rnd(-0.5f, 0.5f), rnd(2, 4), rnd(-0.5f, 0.5f)), rnd(5, 9), 1.5f, 2.5f, 0, V(0.15f, 0.14f, 0.13f)); if (FL.crashT < 30 && rnd() < 0.5f) puff(P.pos + V(rnd(-1.5f, 1.5f), 0.3f, rnd(-1.5f, 1.5f)), V(0, 2, 0), 0.5f, 0.5f, 0.3f, 1, V(1, 1, 1)); } }
        // engine smoke and trails
        for (size_t e = 0; e < P.engs.size(); e++) { const PartDef& D = DEFS[P.engs[e].def]; vec3 ep = P.toWorld(P.engs[e].r - V(0, 0, D.L));
            if (D.eng == E_ROCKET && P.engs[e].burning) { puff(ep, P.vel * 0.1f + V(rnd(-1, 1), rnd(-1, 1), rnd(-1, 1)), 3.0f, 0.5f, 1.0f, 0, V(0.95f, 0.95f, 0.93f)); }
            else if (D.eng == E_PROP && D.cyl >= 7 && D.power < 200 && P.engs[e].rpm > 300 && rnd() < dt * 8) puff(ep, P.vel * 0.15f, 1.0f, 0.2f, 0.6f, 0, V(0.6f, 0.6f, 0.62f));
            else if (D.eng == E_JET && P.alt > 8000 && P.engs[e].burning) puff(ep, P.vel * 0.05f, 6, 0.6f, 0.8f, 0, V(1, 1, 1));
            if (P.engs[e].dead && P.state == FL_FLYING && rnd() < dt * 15) puff(P.toWorld(P.engs[e].r), P.vel * 0.8f, 2, 0.4f, 1.5f, 0, V(0.2f, 0.2f, 0.2f)); }
        if (P.onGround && P.tas > 8) for (const WheelS& w : P.wheels) if (w.contact && (w.surf == SF_GRASS || w.surf == SF_STRIP || w.surf == SF_GRAVEL || w.surf == SF_ROUGH) && rnd() < dt * 10) puff(P.toWorld(w.r), V(0, 0.5f, 0), 1.2f, 0.4f, 1.5f, 2, V(0.55f, 0.5f, 0.38f));
        updatePuffs(dt);
        // objectives
        int act = FL.active; Mission const* M = act >= 0 && act < NMISSIONS ? &MISSIONS[act] : 0;
        if (P.state == FL_FLYING && !FL.done && act >= 0) {
            int tg = targetOf(act);
            if (M && M->type == M_HOP) { if (!P.onGround && P.agl > M->value) FL.hopUp = true; if (FL.hopUp && P.stopped() && WD.fieldNear(P.pos) == M->start) completeObjective(); }
            if (M && M->type == M_RINGS && FL.ringI < (int)FL.rings.size()) { Ring& r = FL.rings[FL.ringI]; float a0 = dot(FL.lastPos - r.p, r.d), a1 = dot(P.pos - r.p, r.d); vec3 lat = P.pos - r.p - r.d * a1; if (a0 < 0 && a1 >= 0 && len(lat) < r.r) { FL.ringI++; A.ui(S_RING, 0.6f, 1 + FL.ringI * 0.05f); if (FL.ringI == (int)FL.rings.size()) completeObjective(); else { char b[32]; snprintf(b, sizeof b, "RING %d OF %d", FL.ringI, (int)FL.rings.size()); banner(b, "", GOLD); } } }
            if ((M && M->type == M_LAND) || act >= 100) { if (P.stopped() && WD.fieldNear(P.pos) == tg) completeObjective(); }
            if (M && M->type == M_ALT && P.alt >= M->value) completeObjective();
            if (M && M->type == M_MACH && P.mach >= M->value) completeObjective();
            if (M && M->type == M_SPEED) { if (P.tas * 3.6f >= M->value && fabsf(P.pitchAng()) < 10 * DEG) FL.speedT += dt; else FL.speedT = 0; if (FL.speedT > 1.0f) completeObjective(); }
            if (M && M->type == M_TOUR && P.onGround) { for (const WheelS& w : P.wheels) if (w.contact) { int fi = -1; if (WD.runwayAt(P.toWorld(w.r).x, P.toWorld(w.r).z, &fi) >= 0 && !(FL.toured >> fi & 1)) { FL.toured |= 1u << fi; A.ui(S_RING, 0.6f); int n2 = 0; for (int k = 0; k < NFIELDS; k++) n2 += FL.toured >> k & 1; char b[48]; snprintf(b, sizeof b, "%s  %d OF %d", FIELDS[fi].name, n2, NFIELDS); banner(b, "", GOLD); if (n2 == NFIELDS) completeObjective(); } } }
        }
        if (P.state == FL_FLYING && P.stopped()) { int fi = WD.fieldNear(P.pos); if (fi >= 0 && !FL.test && !(CR.visited >> fi & 1)) { CR.visited |= 1u << fi; } }
        FL.lastPos = P.pos; if (FL.msgT > 0) FL.msgT -= dt;
        if (g_hit[VK_RETURN] && ((P.state == FL_FLYING && P.stopped()) || (P.state == FL_CRASHED && FL.crashT > 1.5f))) { endFlight(); return; }
    }
    // ---- camera
    vec3 cp, cf, cu = V(0, 1, 0); float fov = 55 * DEG;
    if (g_mb[1]) { FL.lookYaw += g_mx * 0.004f * cfg.sens; FL.lookPitch = clampf(FL.lookPitch - g_my * 0.004f * cfg.sens, -1.3f, 1.3f); } else if (FL.cam != CAM_COCKPIT || true) { FL.lookYaw = damp(FL.lookYaw, 0, 3, dt); FL.lookPitch = damp(FL.lookPitch, 0, 3, dt); }
    if (g_wheel && !g_map) FL.camDist = clampf(FL.camDist * powf(0.88f, (float)g_wheel), 4, 200);
    if (FL.cam == CAM_COCKPIT && P.state == FL_FLYING) {
        vec3 eye = V(0, 0.7f, 0); for (const Part& p : P.craft.parts) if (DEFS[p.def].kind == K_COCKPIT) { eye = p.pos + V(0, p.e * 0.5f + (DEFS[p.def].look == L_FABRIC ? -0.15f : 0.32f), -p.a * 0.55f); break; }
        cp = P.toWorld(eye); quat lq = P.q * qaxis(V(0, 1, 0), -FL.lookYaw) * qaxis(V(1, 0, 0), -FL.lookPitch); cf = qrot(lq, V(0, 0, 1)); cu = qrot(lq, V(0, 1, 0)); fov = 62 * DEG;
    } else if (FL.cam == CAM_FLYBY) {
        if (len(FL.flyPos - P.pos) > 700 || FL.flyPos.y < -1e5f) { vec3 ahead = P.pos + P.vel * 4 + P.fwd() * 60 + P.right() * 30; float g = WD.ground(ahead.x, ahead.z).h; ahead.y = tmax(ahead.y + 6, g + 3); FL.flyPos = ahead; }
        cp = FL.flyPos; cf = P.pos - cp; fov = clampf(2 * atanf(tmax(P.an.span, 8.0f) * 1.4f / tmax(len(cf), 1.0f)), 6 * DEG, 60 * DEG);
    } else {
        vec3 d = P.tas > 6 && P.state == FL_FLYING ? norm(P.vel) : P.fwd(); if (P.state != FL_FLYING) d = FL.chaseDir; FL.chaseDir = norm(mix(FL.chaseDir, d, 1 - expf(-dt * 2.5f)));
        float yaw = atan2f(FL.chaseDir.x, -FL.chaseDir.z) + FL.lookYaw, pitch = asinf(clampf(FL.chaseDir.y, -1, 1)) * 0.6f - 0.18f + FL.lookPitch * -1;
        if (P.state != FL_FLYING) { yaw += FL.crashT * 0.15f; pitch = -0.45f + FL.lookPitch * -1; }
        vec3 back = V(sinf(yaw) * cosf(pitch), sinf(pitch), -cosf(yaw) * cosf(pitch)); cp = P.pos - back * FL.camDist + V(0, FL.camDist * 0.08f, 0); cf = P.pos + V(0, 0.5f, 0) - cp;
    }
    { float g = WD.ground(cp.x, cp.z).h; if (cp.y < g + 0.6f) cp.y = g + 0.6f; }
    setCam(cp, cf, cu, fov); setEnv(cp.y); F.shadowC = P.pos; F.shadowR = tmax(P.an.span, 8.0f) * 0.8f + 4;
    // ---- scene
    if (P.state != FL_FLYING && !P.ditched) { Anim an = restAnim(); an.gear = P.gear; drawCraft(P.craft, an, P.pos, P.q, P.com); }
    if (P.state == FL_FLYING) { Anim an = restAnim(); an.ail = P.roll; an.elev = clampf(P.pitch + P.trim, -1, 1); an.rud = P.yaw; an.flap = P.flaps; an.gear = P.gear; an.hidePilot = FL.cam == CAM_COCKPIT;
        for (size_t e = 0; e < P.engs.size() && e < 8; e++) { an.prop[e] = DEFS[P.engs[e].def].eng == E_PROP ? -P.engs[e].propAng : P.engs[e].propAng; an.rpm[e] = P.engs[e].rpm; an.burner[e] = P.engs[e].burning; }
        drawCraft(P.craft, an, P.pos, P.q, P.com); }
    drawPuffs();
    for (size_t i = 0; i < FL.rings.size(); i++) { if ((int)i < FL.ringI) continue; Ring& r = FL.rings[i]; vec3 a = norm(cross(r.d, V(0, 1, 0))), b = cross(a, r.d); int N = 28; vec3 col = (int)i == FL.ringI ? V(1, 0.75f, 0.15f) : V(0.9f, 0.4f, 0.1f);
        for (int k = 0; k < N; k++) { float t0 = k * 2 * PI / N, t1 = (k + 1) * 2 * PI / N; vec3 p0 = r.p + (a * cosf(t0) + b * sinf(t0)) * r.r, p1 = r.p + (a * cosf(t1) + b * sinf(t1)) * r.r, q0 = r.p + (a * cosf(t0) + b * sinf(t0)) * (r.r + 2.5f), q1 = r.p + (a * cosf(t1) + b * sinf(t1)) * (r.r + 2.5f);
            vec3 n = r.d; pushV(p0, n, col, 19); pushV(p1, n, col, 19); pushV(q1, n, col, 19); pushV(p0, n, col, 19); pushV(q1, n, col, 19); pushV(q0, n, col, 19); } }
    { int tg = targetOf(FL.active); if (tg >= 0 && !FL.done) { vec3 b0 = fieldPos(FIELDS[tg]) + V(0, 2, 0); vec3 s = norm(cross(g_cam.f, V(0, 1, 0))) * 6; vec3 h = V(0, 900, 0); vec3 col = V(1, 0.8f, 0.2f); pushV(b0 - s, V(0, 1, 0), col, 5); pushV(b0 + s, V(0, 1, 0), col, 5); pushV(b0 + s * 0.2f + h, V(0, 1, 0), col, 5); pushV(b0 - s, V(0, 1, 0), col, 5); pushV(b0 + s * 0.2f + h, V(0, 1, 0), col, 5); pushV(b0 - s * 0.2f + h, V(0, 1, 0), col, 5); } }
    // ---- audio
    if (!P.engs.empty()) { const PartDef& D = DEFS[P.engs[0].def]; A.engType = D.eng == E_PROP ? 1 : D.eng == E_JET ? 2 : 0; A.engRpm = P.engs[0].rpm; A.engThr = P.engs[0].dead ? 0 : P.thrEff; A.engCyl = D.cyl ? D.cyl : 4; A.engCount = (int)P.engs.size(); A.engBlades = D.power < 100 ? 2 : D.power < 900 ? 3 : 4; A.jetSpool = D.eng == E_JET ? P.engs[0].spool : 0; float rk = 0; if (D.eng == E_ROCKET) rk = P.engs[0].rpm; A.rocketK = rk; if (P.engs[0].dead || P.fuel <= 0) { A.engRpm = P.engs[0].rpm * 0.3f; A.engThr = 0; } }
    else A.engType = 0;
    A.flight = (P.state == FL_FLYING && !FL.paused) ? 1.0f : 0.0f; A.wind = P.tas; A.rumble = P.onGround ? P.rumble / tmax(1.0f, (float)P.wheels.size()) : 0; A.scrape = P.scrape; A.horn = (P.stall || (P.maxAlpha > 0.88f && !P.onGround && P.tas > 5)) && P.state == FL_FLYING && !FL.paused ? 1.0f : 0.0f; A.inside = FL.cam == CAM_COCKPIT ? 1.0f : 0.0f; A.music = 0;
    // ---- HUD
    if (P.state == FL_FLYING) {
        float sx, sy; if (P.tas > 5 && project(g_cam.p + norm(P.vel) * 500, &sx, &sy)) { Col c = C(0.5f, 1, 0.5f, 0.9f); U.ring(sx, sy, 3, 4.5f, c, 12); U.rect(sx - 10, sy - 0.5f, 6, 1.5f, c); U.rect(sx + 5, sy - 0.5f, 6, 1.5f, c); U.rect(sx - 0.5f, sy - 9, 1.5f, 5, c); }
        drawInstruments(P, FL.cam == CAM_COCKPIT);
        // the target
        int tg = targetOf(FL.active); vec3 tp; bool have = false; if (FL.active >= 0 && FL.active < NMISSIONS && MISSIONS[FL.active].type == M_RINGS && FL.ringI < (int)FL.rings.size()) { tp = FL.rings[FL.ringI].p; have = true; } else if (tg >= 0 && !FL.done) { tp = fieldPos(FIELDS[tg]) + V(0, 20, 0); have = true; }
        if (have) { float d = len(tp - P.pos); float sx2, sy2; bool on = project(tp, &sx2, &sy2) && sx2 > 10 && sx2 < R.W - 10 && sy2 > 10 && sy2 < R.H - 10;
            if (on) { U.quad(sx2, sy2 - 7, sx2 + 7, sy2, sx2, sy2 + 7, sx2 - 7, sy2, C(1, 0.8f, 0.2f, 0.9f)); U.quad(sx2, sy2 - 4, sx2 + 4, sy2, sx2, sy2 + 4, sx2 - 4, sy2, C(0.1f, 0.1f, 0.1f, 0.9f)); U.textfo(sx2, sy2 + 10, GOLD, 1, 1, d > 2000 ? "%.1f KM" : "%.0f M", d > 2000 ? d / 1000 : d); }
            else { vec3 rel = tp - g_cam.p; float x = dot(rel, g_cam.r), y = dot(rel, g_cam.u); float l = sqrtf(x * x + y * y) + 1e-4f; x /= l; y /= l; float cx = R.W * 0.5f + x * R.W * 0.4f, cy = R.H * 0.42f - y * R.H * 0.32f; U.tri(cx + x * 9, cy - y * 9, cx - y * 6, cy - x * 6, cx + y * 6, cy + x * 6, C(1, 0.8f, 0.2f, 0.9f)); U.textfo(cx, cy + 9, GOLD, 1, 1, "%.1f KM", d / 1000); } }
        // the objective line
        { char ob[128] = ""; int act = FL.active; Mission const* M = act >= 0 && act < NMISSIONS ? &MISSIONS[act] : 0;
            if (FL.done) snprintf(ob, sizeof ob, "DONE. LAND AT ANY AIRFIELD AND STOP TO RECOVER THE AIRCRAFT.");
            else if (!M && act < 0) snprintf(ob, sizeof ob, FL.test ? "TEST FLIGHT" : "FREE FLIGHT. LAND AT AN AIRFIELD TO RECOVER THE AIRCRAFT.");
            else if (act >= 100) snprintf(ob, sizeof ob, "DELIVER %.0f KG TO %s", FL.payload, FIELDS[tg].name);
            else switch (M->type) { case M_HOP: snprintf(ob, sizeof ob, FL.hopUp ? "NOW LAND BACK ON HOME FIELD AND STOP" : "CLIMB ABOVE %.0f M OFF THE GROUND (NOW %.0f)", M->value, P.agl); break; case M_RINGS: snprintf(ob, sizeof ob, "FLY THROUGH THE RINGS: %d OF %d", FL.ringI, (int)FL.rings.size()); break;
                case M_LAND: snprintf(ob, sizeof ob, "LAND AT %s%s", FIELDS[M->target].name, M->payload > 0 ? " WITH THE CARGO" : ""); break; case M_ALT: snprintf(ob, sizeof ob, "CLIMB ABOVE %.0f M (NOW %.0f)", M->value, P.alt); break;
                case M_SPEED: snprintf(ob, sizeof ob, "REACH %.0f KM/H LEVEL (NOW %.0f)", M->value, P.tas * 3.6f); break; case M_MACH: snprintf(ob, sizeof ob, "REACH MACH %.2f (NOW %.2f)", M->value, P.mach); break;
                case M_TOUR: { int n2 = 0; for (int k = 0; k < NFIELDS; k++) n2 += FL.toured >> k & 1; snprintf(ob, sizeof ob, "TOUCH DOWN ON EVERY AIRFIELD: %d OF %d", n2, NFIELDS); break; } }
            U.textfo(8, 8, CREAM, 1, 0, "%s", ob); U.textfo(8, 19, GREY, 1, 0, "MACH %.2f  AOA %.0f  G %.1f  TAS %.0f KM/H  AGL %.0f M", P.mach, P.tas > 10 ? P.aoa / DEG : 0.0f, P.gload, P.tas * 3.6f, P.agl); }
        // alerts
        { const char* al = 0; Col ac = RED; if (P.stall) al = "STALL"; else if (P.overG) al = "OVER-G"; else if (!P.onGround && P.vs < -12 && P.agl < -P.vs * 4 && P.agl < 400) al = "PULL UP"; else if (P.fuelCap > 0 && P.fuel <= 0 && !P.engs.empty()) { al = "OUT OF FUEL"; ac = AMBER; } else if (P.fuelCap > 0 && P.fuel < P.fuelCap * 0.1f) { al = "LOW FUEL"; ac = AMBER; }
            if (al && fmodf(g_time, 0.7f) < 0.45f) U.textfo(R.W * 0.5f, R.H * 0.22f, ac, 2, 1, "%s", al); }
        if (P.stopped() && !FL.paused) { int fi = WD.fieldNear(P.pos); U.textfo(R.W * 0.5f, R.H * 0.3f, CREAM, 1, 1, fi >= 0 ? "STOPPED AT %s. PRESS ENTER TO END THE FLIGHT." : "STOPPED%s. PRESS ENTER TO END THE FLIGHT (OFF-FIELD: 75%% RECOVERED).", fi >= 0 ? FIELDS[fi].name : ""); }
        if (FL.time < 10 && P.onGround && P.throttle < 0.05f && !FL.paused) U.textfo(R.W * 0.5f, R.H * 0.36f, GREY, 1, 1, "THROTTLE UP WITH R OR SHIFT. ESC FOR CONTROLS.");
    } else { if (FL.crashT > 1.5f) U.textfo(R.W * 0.5f, R.H * 0.62f, CREAM, 1, 1, "PRESS ENTER"); }
    if (FL.msgT > 0) { float a = clampf(FL.msgT, 0, 1); U.text(R.W * 0.5f - Ui::width(FL.banner, 3) / 2, R.H * 0.12f, FL.banner, fade(FL.bannerCol, a), 3, 1); U.textfo(R.W * 0.5f, R.H * 0.12f + 28, fade(CREAM, a), 1, 1, "%s", FL.sub); }
    if (g_map) drawMap(P);
    if (g_settings) { drawSettings(); return; }
    if (FL.paused) {
        float w = 330, h = 240, x = (R.W - w) / 2, y = (R.H - h) / 2; U.panel(x, y, w, h); U.text(x + 12, y + 10, "PAUSED", GOLD, 2);
        if (g_help) { drawHelp(x + 12, y + 34); if (U.button(x + w / 2 - 40, y + h - 24, 80, 16, "BACK")) g_help = false; return; }
        float by = y + 36; if (U.button(x + 12, by, 140, 17, "RESUME")) FL.paused = false; by += 21;
        if (U.button(x + 12, by, 140, 17, "CONTROLS")) g_help = true; by += 21;
        if (U.button(x + 12, by, 140, 17, "SETTINGS")) g_settings = true; by += 21;
        if (FL.test || CR.sandbox) { if (U.button(x + 12, by, 140, 17, "RESTART FLIGHT")) { startFlight(FL.test, FL.start); return; } by += 21; }
        const char* endl = FL.test ? "END TEST FLIGHT" : P.state == FL_CRASHED ? "LEAVE THE WRECK" : !P.onGround || P.tas > 3 ? "BAIL OUT (LOSE IT)" : "END FLIGHT"; if (U.button(x + 12, by, 140, 17, endl, true, false, RED)) { endFlight(); return; }
        U.para(x + 166, y + 36, w - 178, FL.test ? "A TEST FLIGHT COSTS NOTHING AND EARNS NOTHING." : "LAND AT AN AIRFIELD AND STOP: THE AIRCRAFT IS RECOVERED IN FULL. OFF-FIELD: 75%. CRASH OR BAIL OUT: LOST.", GREY, 1, 10);
        U.textf(x + 166, y + h - 40, CREAM, 1, 0, "%s", P.craft.name); U.textf(x + 166, y + h - 28, GREY, 1, 0, "VALUE %s", money((long long)FL.cost).c_str());
    }
}
static void resultFrame(float dt) {
    sceneBackdrop(g_time, &CR.cur); A.flight = 0; A.music = 1; uiBegin(); hangarTop("FLIGHT REPORT");
    float w = 360, h = 190, x = (R.W - w) / 2, y = (R.H - h) / 2; U.panel(x, y, w, h);
    const char* head = g_result == 0 ? "RECOVERED" : g_result == 1 ? "LANDED OFF-FIELD" : g_result == 2 ? "CRASHED" : g_result == 3 ? "AIRCRAFT LOST" : "TEST FLIGHT OVER"; Col hc = g_result <= 1 ? GREEN : g_result == 4 ? SKY : RED;
    U.text(x + 14, y + 12, head, hc, 2); float yy = y + 36; U.para(x + 14, yy, w - 28, g_resWhy, CREAM, 1, 11); yy += 24;
    U.textf(x + 14, yy, CREAM, 1, 0, "AIRCRAFT: %s", CR.cur.name); yy += 12; U.textf(x + 14, yy, CREAM, 1, 0, "FLIGHT TIME: %d:%02d", (int)FL.time / 60, (int)FL.time % 60); yy += 16;
    if (g_resDone) { U.textf(x + 14, yy, GOLD, 1, 0, "MISSION REWARD: %s   +%d RP", money(g_resMoney).c_str(), g_resRP); yy += 12; }
    if (g_result != 4 && !CR.sandbox) { U.textf(x + 14, yy, g_resRefund > 0 ? GREEN : RED, 1, 0, "AIRCRAFT %s: %s", g_resRefund > 0 ? "RECOVERED" : "LOST", money(g_resRefund > 0 ? g_resRefund : (long long)FL.cost).c_str()); yy += 12; }
    if (U.button(x + w - 110, y + h - 26, 96, 17, "CONTINUE", true, false, GREEN) || g_hit[VK_RETURN] || g_hit[VK_ESCAPE]) { g_state = ST_HANGAR; g_tab = 0; B.dirty = true; A.ui(S_CLICK, 0.4f); }
}

static void frame(float dt) {
    g_time += dt; F.clear(); F.time = g_time; pollJoy();
    if (g_hit[VK_F11]) { cfg.fullscreen ^= 1; setFullscreen(cfg.fullscreen != 0); saveCfg(); }
    switch (g_state) {
    case ST_TITLE: titleFrame(dt); break;
    case ST_HANGAR: hangarFrame(dt); break;
    case ST_BUILD: workshopFrame(dt); break;
    case ST_FLIGHT: if (FL.cam == CAM_FLYBY && FL.P.state != FL_FLYING) {} flightFrame(dt); if (g_state == ST_FLIGHT) { g_resDone = g_resDone; } break;
    case ST_RESULT: resultFrame(dt); break;
    }
    if (g_state != ST_FLIGHT) { g_resDone = g_state == ST_RESULT ? g_resDone : false; if (g_state != ST_RESULT) { g_resMoney = 0; g_resRP = 0; } }
    if (g_state != ST_FLIGHT && g_state != ST_TITLE) { A.flight = 0; A.horn = 0; }
    // mouse cursor: a little arrow, drawn on top of everything
    if (g_focus && !(g_state == ST_FLIGHT && !FL.paused && !g_map)) { float mx = U.mx, my = U.my; U.tri(mx, my, mx, my + 10, mx + 7, my + 7, INK); U.tri(mx + 1, my + 2, mx + 1, my + 8, mx + 5, my + 6.5f, CREAM); }
    g_chars.clear();
}

// ------------------------------------------------------------------ the self-test (build.bat runs it when obj\autotest exists)
static void shot(const char* name, float dt = 1 / 60.0f, int frames = 2) {
    for (int i = 0; i < frames; i++) { memset(g_hit, 0, sizeof g_hit); g_mbHit[0] = g_mbHit[1] = false; g_wheel = 0; g_mx = g_my = 0; frame(dt); if (i == frames - 1) snprintf(R.shotPath, sizeof R.shotPath, "%stest_results\\%s.png", g_dir, name); R.draw(F); MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageA(&m); } }
}
static void physicsTests() {
    LOG("---- physics: each set of plans takes off from Home Field under autopilot, climbs to 600 m and holds full power");
    for (int i = -1; i < NPLANS; i++) {
        Craft c = i < 0 ? starterCraft() : planCraft(i); Plane P; P.setup(c, 0); const Field& f = FIELDS[i >= 6 ? 5 : 0]; vec3 at = fieldPos(f) - fieldDir(f) * (f.len * 0.5f - 40); P.placeOnGround(WD, at, f.hdg);
        AP ap; ap.alt = f.h + 600; ap.hdg = f.hdg; ap.kmh = 0; ap.phase = 0; ap.iP = 0; float dt = 1 / 240.0f; float tLift = -1, roll = 0; vec3 p0 = P.pos; float maxKmh = 0, t = 0; float clT = -1;
        if (i == 8) { P.placeInAir(fieldPos(f) + V(0, 7000, 0), f.hdg, 420 / 3.6f); ap.alt = 12000; ap.phase = 1; P.throttle = 1; }
        for (int s = 0; s < 240 * 240 && P.state == FL_FLYING; s++) { autopilot(P, ap, dt); P.step(WD, dt); t += dt; if (tLift < 0 && !P.onGround && P.agl > 3) { tLift = t; roll = len(P.pos - p0); } if (clT < 0 && P.alt > ap.alt - 60) clT = t; if (t > 60) maxKmh = tmax(maxKmh, P.tas * 3.6f); }
        { float wz = 0; for (const Part& pp : c.parts) if (DEFS[pp.def].kind == K_WING) { wz = pp.pos.z; break; } LOG("  (wing root LE at z %.2f, com z %.2f, col z %.2f, mac %.2f)", wz, P.an.com.z, P.an.col.z, P.an.mac); }
        LOG("%-22s mass %5.0f kg  cg margin %+4.0f%%  stall %3.0f km/h | lift-off %5.1f s after %4.0f m | at alt %5.1f s | max %4.0f km/h, now %4.0f km/h at %5.0f m, pitch %4.1f bank %4.1f | %s %s",
            c.name, P.an.gross, P.an.margin * 100, P.an.stallKmh, tLift, roll, clT, maxKmh, P.tas * 3.6f, P.alt, P.pitchAng() / DEG, P.bank() / DEG, P.state == FL_FLYING ? "ok" : "CRASHED:", P.state == FL_FLYING ? "" : P.crashWhy);
    }
    LOG("---- physics: high-altitude speed (air start, autopilot holds altitude at full power for 120 s)");
    int hi[5] = { 4, 5, 6, 7, 8 }; float alts[5] = { 5500, 7600, 6000, 2000, 12500 };
    for (int k = 0; k < 5; k++) { Craft c = planCraft(hi[k]); Plane P; P.setup(c, 0); P.placeInAir(V(0, alts[k], 0), 0, 140); AP ap; ap.alt = alts[k]; ap.hdg = 0; ap.kmh = 0; ap.phase = 2; ap.iP = 0; float dt = 1 / 240.0f;
        for (int s = 0; s < 240 * 120 && P.state == FL_FLYING; s++) { autopilot(P, ap, dt); P.step(WD, dt); }
        LOG("%-22s at %5.0f m: %4.0f km/h TAS, mach %.2f, alt now %5.0f, fuel %3.0f%% | %s", c.name, alts[k], P.tas * 3.6f, P.mach, P.alt, P.fuel / tmax(P.fuelCap, 1.0f) * 100, P.state == FL_FLYING ? "ok" : P.crashWhy); }
    LOG("---- physics: stability. Trimmed level flight, then hands off for 30 s");
    for (int i = 0; i < NPLANS; i++) { Craft c = planCraft(i); Plane P; P.setup(c, 0); float v = P.an.stallKmh / 3.6f * 1.8f; P.placeInAir(V(0, 1000, 0), 0, v); AP ap; ap.alt = 1000; ap.hdg = 0; ap.kmh = v * 3.6f; ap.phase = 2; ap.iP = 0; float dt = 1 / 240.0f;
        for (int s = 0; s < 240 * 40 && P.state == FL_FLYING; s++) { autopilot(P, ap, dt); P.step(WD, dt); } float th = P.throttle; P.trim = ap.iP; float p0 = P.pitchAng(), a0 = P.alt;
        for (int s = 0; s < 240 * 30 && P.state == FL_FLYING; s++) { P.pitch = 0; P.roll = 0; P.yaw = 0; P.throttle = th; P.step(WD, dt); }
        LOG("%-22s trim %+.2f: pitch %+5.1f -> %+5.1f deg, bank %+6.1f, alt %+5.0f m, %4.0f km/h | %s", c.name, P.trim, p0 / DEG, P.pitchAng() / DEG, P.bank() / DEG, P.alt - a0, P.tas * 3.6f, P.state == FL_FLYING ? "ok" : P.crashWhy); }
}
static void runTests() {
    LARGE_INTEGER fq, t0, t1; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&t0);
    physicsTests();
    QueryPerformanceCounter(&t1); LOG("physics tests took %.1f s", (t1.QuadPart - t0.QuadPart) / (double)fq.QuadPart);
    // screenshots of every screen
    g_cursor.x = -100; g_cursor.y = -100; resetDemo(); for (int i = 0; i < 120; i++) { memset(g_hit, 0, sizeof g_hit); frame(1 / 60.0f); } shot("01_title");
    CR.fresh(false); CR.money = 48250; CR.rp = 85; CR.tech = 1 | 2 | 4 | 8; CR.done = 7; g_state = ST_HANGAR; g_tab = 0; g_msel = 3; B.dirty = true; shot("02_missions");
    g_tab = 1; g_tsel = 4; shot("03_research");
    CR.sandbox = true; g_state = ST_BUILD; CR.cur = planCraft(4); B.dirty = true; B.sel = 4; B.cat = 1; B.yaw = 2.3f; B.pitch = 0.35f; B.dist = 0; shot("04_workshop");
    CR.cur = planCraft(3); B.dirty = true; B.sel = -1; B.popup = 1; shot("05_workshop_plans"); B.popup = 0;
    // flights
    CR.cur = planCraft(2); CR.active = -1; startFlight(true, 0); shot("06_cub_on_runway", 1 / 60.0f, 3);
    { Plane& P = FL.P; P.placeInAir(V(600, 380, -900), 1.0f, 30); P.gearT = P.gear = 0; FL.cam = CAM_CHASE; FL.chaseDir = P.fwd(); shot("07_cub_flying", 1 / 60.0f, 30); }
    CR.cur = planCraft(4); startFlight(true, 0); { Plane& P = FL.P; P.placeInAir(V(-2000, 900, -3000), 2.2f, 120); FL.chaseDir = P.fwd(); FL.camDist = 18; shot("08_spitfire_chase", 1 / 60.0f, 40); FL.cam = CAM_COCKPIT; shot("09_spitfire_cockpit", 1 / 60.0f, 5); g_map = true; shot("10_map"); g_map = false; }
    CR.cur = planCraft(3); startFlight(true, 0); { Plane& P = FL.P; P.placeInAir(V(-6000, 600, 2000), 4.6f, 75); FL.chaseDir = P.fwd(); FL.camDist = 45; shot("11_dc3", 1 / 60.0f, 40); }
    CR.cur = planCraft(1); startFlight(true, 0); { Plane& P = FL.P; P.placeInAir(V(5000, 900, 4000), 1.2f, 45); FL.chaseDir = P.fwd(); FL.camDist = 14; shot("12_camel", 1 / 60.0f, 40); }
    CR.cur = planCraft(8); CR.active = 15; startFlight(true, 5); { FL.camDist = 16; FL.P.throttle = 1; shot("13_x1", 1 / 60.0f, 90); }
    CR.active = 1; CR.cur = planCraft(0); startFlight(true, 0); { Plane& P = FL.P; if (!FL.rings.empty()) { Ring& r = FL.rings[0]; P.placeInAir(r.p - r.d * 90, atan2f(r.d.x, -r.d.z), 24); } FL.chaseDir = P.fwd(); FL.camDist = 14; shot("14_bleriot_rings", 1 / 60.0f, 40); }
    CR.active = -1; CR.cur = planCraft(6); startFlight(true, 0); { Plane& P = FL.P; P.placeInAir(V(0, WD.height(0, -3000) + 60, -3000), 0.0f, 80); P.vel = V(0, -40, -60); shot("15_crash", 1 / 60.0f, 180); }
    g_result = 2; snprintf(g_resWhy, sizeof g_resWhy, "SLAMMED INTO THE GROUND"); g_state = ST_RESULT; shot("16_result");
    FL.paused = true; g_state = ST_FLIGHT; CR.cur = planCraft(5); startFlight(true, 0); FL.paused = true; shot("17_pause"); g_help = true; shot("18_controls"); g_help = false;
    LOG("tests done");
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    GetModuleFileNameA(0, g_dir, MAX_PATH); { char* s = strrchr(g_dir, '\\'); if (s) s[1] = 0; }
    bool test = strstr(cmd, "--test") != 0; bool windowed = strstr(cmd, "--windowed") != 0 || test;
    chooseDataDir(); char lp[MAX_PATH]; if (test) { CreateDirectoryA((std::string(g_dir) + "test_results").c_str(), 0); snprintf(lp, MAX_PATH, "%stest_results\\log.txt", g_dir); } else snprintf(lp, MAX_PATH, "%sflie.log", g_data); g_log = fopen(lp, "w"); g_quiet = test;
    loadCfg(); int keepFs = cfg.fullscreen; if (windowed) cfg.fullscreen = 0;
    { HMODULE u32 = GetModuleHandleA("user32.dll"); typedef BOOL(WINAPI * DpiFn)(); DpiFn f = u32 ? (DpiFn)GetProcAddress(u32, "SetProcessDPIAware") : 0; if (f) f(); }
    WNDCLASSA wc = {}; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.lpszClassName = "flie"; wc.hIcon = LoadIcon(0, IDI_APPLICATION); RegisterClassA(&wc);
    RECT rc = { 0, 0, test ? 1280 : 1600, test ? 720 : 900 }; AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);
    g_wnd = CreateWindowA("flie", "FLIE", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 60, 60, rc.right - rc.left, rc.bottom - rc.top, 0, 0, hi, 0);
    RAWINPUTDEVICE rid = { 1, 2, 0, g_wnd }; RegisterRawInputDevices(&rid, 1, sizeof rid);
    if (cfg.fullscreen) setFullscreen(true);
    timeBeginPeriod(1); loadPixFont();
    LARGE_INTEGER fq, t0, t1; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&t0); WD.build(); buildMap(); QueryPerformanceCounter(&t1); LOG("world built in %.2f s", (t1.QuadPart - t0.QuadPart) / (double)fq.QuadPart);
    R.init(g_wnd, hi, cfg.vsync != 0, test ? 360 : cfg.lines); R.setWorld(WD.mesh);
    { MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageA(&m); } }
    { char p[MAX_PATH]; savePath(p, false); FILE* f = fopen(p, "r"); g_haveSave = f != 0; if (f) fclose(f); }
    CR.fresh(false); B.startField = 0; B.yaw = 2.4f; B.pitch = 0.3f; B.dist = 0; B.dirty = true; resetDemo();
    if (test) { A.ok = false; A.volume = 0; A.musicVol = 0; runTests(); R.shutdown(); if (g_log) fclose(g_log); return 0; }
    A.init(cfg.volume / 100.0f, cfg.music / 100.0f);
    LARGE_INTEGER last; QueryPerformanceCounter(&last);
    while (!g_quit) {
        memset(g_hit, 0, sizeof g_hit); g_mbHit[0] = g_mbHit[1] = g_mbHit[2] = false; g_mbUp[0] = g_mbUp[1] = g_mbUp[2] = false; g_wheel = 0; g_mx = g_my = 0;
        MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageA(&m); } if (g_quit) break;
        LARGE_INTEGER now; QueryPerformanceCounter(&now); float dt = (float)((now.QuadPart - last.QuadPart) / (double)fq.QuadPart); last = now; dt = clampf(dt, 0.0001f, 0.05f);
        frame(dt);
        if (g_hit[VK_F12]) { SYSTEMTIME st; GetLocalTime(&st); snprintf(R.shotPath, sizeof R.shotPath, "%sflie_%02d%02d%02d.png", g_data, st.wHour, st.wMinute, st.wSecond); }
        if (g_resized) { g_resized = false; R.dirty = true; }
        R.draw(F);
        if (!g_focus) Sleep(10);
    }
    if (g_state == ST_FLIGHT) endFlight(); saveCareer();
    if (windowed && !g_fsTouched) cfg.fullscreen = keepFs; saveCfg(); A.shutdown(); R.shutdown(); timeEndPeriod(1); if (g_log) fclose(g_log); return 0;
}
