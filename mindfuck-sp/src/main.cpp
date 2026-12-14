// MINDFUCK - a single-player island mystery. Raw Win32 + Vulkan + waveOut, in murk's clothes.
// No third-party code beyond the Khronos header that declares the Vulkan API.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <unordered_map>
#include "game.h"

static FILE* g_log; static HWND g_wnd; static bool g_quiet;
void logf_(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); if (g_log) { fprintf(g_log, "%s\n", b); fflush(g_log); } }
void fatal(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); LOG("FATAL: %s", b); if (!g_quiet) MessageBoxA(g_wnd, b, "MINDFUCK", MB_ICONERROR | MB_OK); ExitProcess(1); }

struct Config { float sens; int fov, volume, fullscreen, vsync, lines, invert, grad, poster, dither; };
static Config cfg = { 1.0f, 70, 80, 1, 1, 270, 0, 0, 0, 1 };
static const char* GRAD_NAME[7] = { "mono / blood", "night vision", "sepia", "blood", "cold", "mono", "full colour" };   // 0: mono, blood while something hunts you
static char g_dir[MAX_PATH];
static void cfgPath(char* o) { snprintf(o, MAX_PATH, "%smindfuck.cfg", g_dir); }
static void loadCfg() {
    char p[MAX_PATH]; cfgPath(p); FILE* f = fopen(p, "r"); if (!f) return; char l[200], k[64], v[128];
    while (fgets(l, sizeof l, f)) if (sscanf(l, "%63s %127[^\r\n]", k, v) == 2) {
#define I(x) if (!strcmp(k, #x)) cfg.x = atoi(v);
        I(fov) I(volume) I(fullscreen) I(vsync) I(lines) I(invert) I(grad) I(poster) I(dither) if (!strcmp(k, "sens")) cfg.sens = (float)atof(v);
#undef I
    }
    fclose(f); cfg.sens = clampf(cfg.sens, .05f, 10); cfg.fov = (int)clampf((float)cfg.fov, 50, 100); cfg.volume = (int)clampf((float)cfg.volume, 0, 100); if (cfg.lines != 270 && cfg.lines != 540) cfg.lines = 360; cfg.grad = (int)clampf((float)cfg.grad, 0, 6); cfg.poster = (int)clampf((float)cfg.poster, 0, 16); if (cfg.poster == 1) cfg.poster = 0; cfg.invert &= 1; cfg.dither &= 1;
}
static void saveCfg() { char p[MAX_PATH]; cfgPath(p); FILE* f = fopen(p, "w"); if (!f) return; fprintf(f, "sens %.2f\nfov %d\nvolume %d\nfullscreen %d\nvsync %d\nlines %d\ninvert %d\ngrad %d\nposter %d\ndither %d\n", cfg.sens, cfg.fov, cfg.volume, cfg.fullscreen, cfg.vsync, cfg.lines, cfg.invert, cfg.grad, cfg.poster, cfg.dither); fclose(f); }

// ------------------------------------------------------------------ input
static bool g_key[256], g_hit[256], g_mb[2], g_mbHit[2], g_focus = true, g_captured, g_quit, g_resized; static float g_mx, g_my; static int g_wheel; static POINT g_cursor;
static void clearInput() { memset(g_key, 0, sizeof g_key); g_mb[0] = g_mb[1] = false; g_mx = g_my = 0; }
static void capture(bool on) {
    if (on == g_captured) { if (on) { RECT r; GetClientRect(g_wnd, &r); MapWindowPoints(g_wnd, 0, (POINT*)&r, 2); ClipCursor(&r); } return; } g_captured = on;
    if (on) { RECT r; GetClientRect(g_wnd, &r); MapWindowPoints(g_wnd, 0, (POINT*)&r, 2); ClipCursor(&r); while (ShowCursor(FALSE) >= 0) {} } else { ClipCursor(0); while (ShowCursor(TRUE) < 0) {} } g_mx = g_my = 0;
}
static LRESULT CALLBACK wndProc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    switch (m) {
    case WM_CLOSE: g_quit = true; return 0;
    case WM_SIZE: g_resized = true; return 0;
    case WM_SETFOCUS: g_focus = true; return 0;
    case WM_KILLFOCUS: g_focus = false; clearInput(); return 0;
    case WM_ERASEBKGND: return 1;
    case WM_SYSCOMMAND: if ((wp & 0xfff0) == SC_KEYMENU || (wp & 0xfff0) == SC_SCREENSAVE) return 0; break;
    case WM_KEYDOWN: case WM_SYSKEYDOWN: { if (m == WM_SYSKEYDOWN && wp == VK_F4) { g_quit = true; return 0; } int k = (int)wp & 255; if (!(lp & (1 << 30))) g_hit[k] = true; g_key[k] = true; if (m == WM_SYSKEYDOWN && wp == VK_RETURN) { g_hit[VK_RETURN] = false; g_hit[VK_F11] = true; } return 0; }
    case WM_KEYUP: case WM_SYSKEYUP: g_key[wp & 255] = false; return 0;
    case WM_LBUTTONDOWN: g_mb[0] = g_mbHit[0] = true; SetCapture(w); return 0; case WM_LBUTTONUP: g_mb[0] = false; ReleaseCapture(); return 0;
    case WM_RBUTTONDOWN: g_mb[1] = g_mbHit[1] = true; return 0; case WM_RBUTTONUP: g_mb[1] = false; return 0;
    case WM_MOUSEWHEEL: g_wheel += GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA; return 0;
    case WM_MOUSEMOVE: g_cursor.x = (short)LOWORD(lp); g_cursor.y = (short)HIWORD(lp); return 0;
    case WM_INPUT: { RAWINPUT r; UINT n = sizeof r; if (GetRawInputData((HRAWINPUT)lp, RID_INPUT, &r, &n, sizeof(RAWINPUTHEADER)) != (UINT)-1 && r.header.dwType == RIM_TYPEMOUSE && g_captured && g_focus) {
        if (r.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE) { static int lx = -1, ly; float sx = GetSystemMetrics(SM_CXSCREEN) / 65535.0f, sy = GetSystemMetrics(SM_CYSCREEN) / 65535.0f; if (lx >= 0) { g_mx += (r.data.mouse.lLastX - lx) * sx; g_my += (r.data.mouse.lLastY - ly) * sy; } lx = r.data.mouse.lLastX; ly = r.data.mouse.lLastY; } else { g_mx += r.data.mouse.lLastX; g_my += r.data.mouse.lLastY; } } break; }
    }
    return DefWindowProcA(w, m, wp, lp);
}
static void setFullscreen(bool on) {
    static RECT old = { 80, 80, 80 + 1296, 80 + 759 }; static bool cur = false; if (on && !cur) GetWindowRect(g_wnd, &old); cur = on;
    if (on) { MONITORINFO mi = { sizeof mi }; GetMonitorInfoA(MonitorFromWindow(g_wnd, MONITOR_DEFAULTTONEAREST), &mi); RECT r = mi.rcMonitor; SetWindowLongPtrA(g_wnd, GWL_STYLE, WS_POPUP | WS_VISIBLE); SetWindowPos(g_wnd, HWND_TOP, r.left, r.top, r.right - r.left, r.bottom - r.top, SWP_FRAMECHANGED); }
    else { SetWindowLongPtrA(g_wnd, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE); SetWindowPos(g_wnd, HWND_NOTOPMOST, old.left, old.top, old.right - old.left, old.bottom - old.top, SWP_FRAMECHANGED); }
}

// ------------------------------------------------------------------ the rest of the program
static Renderer R; static Game G; static Audio A; static FrameDesc F;
static bool g_shooting;   // the test-shot run (g_active isn't set there)
static const float GLINT_FAR = 14.0f;   // items start to glint inside this range
static bool g_dbgMenu, g_dbgRings, g_dbgSpider; static int g_dbgSel;   // f1: the debug menu (both reveals start off)
static bool g_menu = true, g_active = false; static int g_page, g_sel; static float g_menuT, g_fps; static bool g_reading, g_journal; static int g_jsel;

static void dynBox(std::vector<Vtx>& out, vec3 c, vec3 hh, float yaw, u32 col, int m) {
    vec3 X = World::rotY(V(1, 0, 0), yaw), Y = V(0, 1, 0), Z = World::rotY(V(0, 0, 1), yaw);
    auto P = [&](float sx, float sy, float sz) { return c + X * (hh.x * sx) + Y * (hh.y * sy) + Z * (hh.z * sz); };
    auto q = [&](vec3 a, vec3 b, vec3 cc, vec3 d, vec3 n) { vec3 p[6] = { a, b, cc, a, cc, d }; for (int i = 0; i < 6; i++) { Vtx v; v.x = p[i].x; v.y = p[i].y; v.z = p[i].z; v.nx = (i8)(n.x * 127); v.ny = (i8)(n.y * 127); v.nz = (i8)(n.z * 127); v.pad = 0; v.r = (u8)(col >> 16); v.g = (u8)(col >> 8); v.b = (u8)col; v.m = (u8)m; out.push_back(v); } };
    q(P(-1, -1, -1), P(-1, -1, 1), P(-1, 1, 1), P(-1, 1, -1), X * -1.0f); q(P(1, -1, 1), P(1, -1, -1), P(1, 1, -1), P(1, 1, 1), X);
    q(P(-1, 1, 1), P(1, 1, 1), P(1, 1, -1), P(-1, 1, -1), Y); q(P(1, -1, -1), P(-1, -1, -1), P(-1, 1, -1), P(1, 1, -1), Z * -1.0f); q(P(-1, -1, 1), P(1, -1, 1), P(1, 1, 1), P(-1, 1, 1), Z);
}
static void drawWatcher(std::vector<Vtx>& o, vec3 p, float yaw) {   // too tall, too thin, a coat to the ankles and a pale blank head
    u32 coat = RGBc(.05f, .05f, .055f), skin = RGBc(.72f, .70f, .64f); float s = 1.12f;
    auto L = [&](float x, float y, float z) { return p + World::rotY(V(x, y, z) * s, yaw); };
    dynBox(o, L(-.11f, .45f, 0), V(.07f, .45f, .08f) * s, yaw, coat, M_MATTE); dynBox(o, L(.11f, .45f, 0), V(.07f, .45f, .08f) * s, yaw, coat, M_MATTE);
    dynBox(o, L(0, 1.15f, 0), V(.26f, .55f, .14f) * s, yaw, coat, M_MATTE); dynBox(o, L(0, 1.62f, 0), V(.30f, .08f, .15f) * s, yaw, coat, M_MATTE);
    dynBox(o, L(-.34f, 1.12f, 0), V(.06f, .52f, .07f) * s, yaw, coat, M_MATTE); dynBox(o, L(.34f, 1.12f, 0), V(.06f, .52f, .07f) * s, yaw, coat, M_MATTE);
    dynBox(o, L(-.34f, .55f, 0), V(.05f, .08f, .05f) * s, yaw, skin, M_MATTE); dynBox(o, L(.34f, .55f, 0), V(.05f, .08f, .05f) * s, yaw, skin, M_MATTE);
    dynBox(o, L(0, 1.78f, 0), V(.05f, .08f, .05f) * s, yaw, skin, M_MATTE); dynBox(o, L(0, 1.98f, 0), V(.11f, .14f, .12f) * s, yaw, skin, M_MATTE);
    dynBox(o, L(0, 2.01f, -.124f), V(.10f, .032f, .006f) * s, yaw, RGBc(.02f, .02f, .02f), M_MATTE);   // dark sockets, so the eyes burn out of them
    u32 eye = RGBc(1, 1, .97f); for (int e = 0; e < 2; e++) dynBox(o, L(e ? .048f : -.048f, 2.01f, -.131f), V(.032f, .019f, .006f) * s, yaw, eye, M_EYE);   // white, glowing, unblinking
}

// ------------------------------------------------------------------ the PSX killers (uploads\Character_Killer*.fbx, baked into src\killers.inc by tools\bake.cpp)
#include "killers.inc"
struct M3 { vec3 c[3]; vec3 operator*(vec3 v) const { return c[0] * v.x + c[1] * v.y + c[2] * v.z; } M3 operator*(const M3& b) const { M3 r; for (int i = 0; i < 3; i++) r.c[i] = (*this) * b.c[i]; return r; } };
static M3 m3I() { M3 r; r.c[0] = V(1, 0, 0); r.c[1] = V(0, 1, 0); r.c[2] = V(0, 0, 1); return r; }
static M3 m3X(float a) { float c = cosf(a), s = sinf(a); M3 r; r.c[0] = V(1, 0, 0); r.c[1] = V(0, c, s); r.c[2] = V(0, -s, c); return r; }   // +a swings a hanging limb forward (-z)
static M3 m3Z(float a) { float c = cosf(a), s = sinf(a); M3 r; r.c[0] = V(c, s, 0); r.c[1] = V(-s, c, 0); r.c[2] = V(0, 0, 1); return r; }
struct KPose { float bob = 0, lean = 0, roll = 0, headRoll = 0, headPitch = 0, legL = 0, legR = 0, kneeL = 0, kneeR = 0, armL = 0, armR = 0, elbowL = 0, elbowR = 0, spreadL = 0, spreadR = 0, fall = 0, yawOff = 0; };
struct KPosed { vec3 P[128]; M3 R[128]; };
static void poseKiller(const KLChar& K, const KPose& kp, KPosed& out) {
    M3 loc[128]; for (int i = 0; i < K.nb; i++) loc[i] = m3I();
    loc[K.key[KB_HIPS]] = m3Z(kp.roll); for (int s : { KB_SPINE, KB_SPINE1, KB_SPINE2 }) loc[K.key[s]] = m3X(-kp.lean / 3);   // lean forward: the top goes to -z
    loc[K.key[KB_HEAD]] = m3Z(kp.headRoll) * m3X(-kp.headPitch);
    loc[K.key[KB_LUPLEG]] = m3X(kp.legL); loc[K.key[KB_LLEG]] = m3X(-kp.kneeL); loc[K.key[KB_RUPLEG]] = m3X(kp.legR); loc[K.key[KB_RLEG]] = m3X(-kp.kneeR);
    loc[K.key[KB_LARM]] = m3Z(-kp.spreadL) * m3X(kp.armL); loc[K.key[KB_LFORE]] = m3X(kp.elbowL); loc[K.key[KB_RARM]] = m3Z(kp.spreadR) * m3X(kp.armR); loc[K.key[KB_RFORE]] = m3X(kp.elbowR);
    auto H = [&](int i) { return V(K.head[i * 3] * .001f, K.head[i * 3 + 1] * .001f, K.head[i * 3 + 2] * .001f); };
    for (int i = 0; i < K.nb; i++) { int p = K.parent[i]; if (p < 0) { out.R[i] = loc[i]; out.P[i] = H(i) + V(0, kp.bob, 0); } else { out.R[i] = out.R[p] * loc[i]; out.P[i] = out.P[p] + out.R[p] * (H(i) - H(p)); } }
}
static vec3 killerPt(const KLChar& K, const KPosed& ps, const KPose& kp, vec3 pos, float yaw, int bone, vec3 local) {   // a bind-space point on 'bone', posed, into the world
    vec3 h = V(K.head[bone * 3] * .001f, K.head[bone * 3 + 1] * .001f, K.head[bone * 3 + 2] * .001f), w = ps.P[bone] + ps.R[bone] * (local - h);
    if (kp.fall > 0) { w = m3X(-kp.fall * 1.5708f) * w; w.y += .13f * kp.fall; }   // pitched forward about the feet, chest on the ground
    return pos + World::rotY(w, yaw + kp.yawOff);
}
static vec3 killerEye(int ci, const KPosed& ps, const KPose& kp, vec3 pos, float yaw, int side) {
    const KLChar& K = KL[ci]; int hb = K.key[KB_HEAD]; vec3 h = V(K.head[hb * 3] * .001f, K.head[hb * 3 + 1] * .001f, K.head[hb * 3 + 2] * .001f);
    return killerPt(K, ps, kp, pos, yaw, hb, h + V((side ? 1 : -1) * K.eye[2] * .001f, K.eye[0] * .001f, K.eye[1] * .001f - .008f)); }
static void drawKiller(std::vector<Vtx>& o, int ci, vec3 pos, float yaw, const KPose& kp, float shade = 1, KPosed* keep = nullptr) {
    const KLChar& K = KL[ci]; KPosed local, &ps = keep ? *keep : local; poseKiller(K, kp, ps);
    M3 fall = m3X(-kp.fall * 1.5708f); float cy = cosf(yaw + kp.yawOff), sy = sinf(yaw + kp.yawOff); vec3 rx = World::rotY(V(1, 0, 0), yaw + kp.yawOff), rz = World::rotY(V(0, 0, 1), yaw + kp.yawOff); (void)cy; (void)sy;
    size_t base = o.size(); o.resize(base + K.ntri * 3); Vtx* vo = &o[base];
    // smooth shading: corners at the same bind position (welded once per character) share one normal, the posed face normals averaged
    static std::vector<int> weld[KL_N]; static int nWeld[KL_N];
    if (weld[ci].empty()) { std::unordered_map<unsigned long long, int> ids; weld[ci].resize(K.ntri * 3);
        for (int i = 0; i < K.ntri * 3; i++) { const short* v = &K.tv[i * 3]; unsigned long long key = (unsigned long long)(u16)v[0] | (unsigned long long)(u16)v[1] << 16 | (unsigned long long)(u16)v[2] << 32;
            auto it = ids.find(key); if (it == ids.end()) it = ids.emplace(key, (int)ids.size()).first; weld[ci][i] = it->second; }
        nWeld[ci] = (int)ids.size(); }
    static std::vector<vec3> W, N; W.resize(K.ntri * 3); N.assign(nWeld[ci], V(0, 0, 0));
    for (int i = 0; i < K.ntri * 3; i++) { int b = K.tb[i]; const short* v = &K.tv[i * 3]; vec3 lv = V(v[0] * .001f, v[1] * .001f, v[2] * .001f), h = V(K.head[b * 3] * .001f, K.head[b * 3 + 1] * .001f, K.head[b * 3 + 2] * .001f);
        vec3 q = ps.P[b] + ps.R[b] * (lv - h); if (kp.fall > 0) { q = fall * q; q.y += .13f * kp.fall; } W[i] = pos + rx * q.x + V(0, q.y, 0) + rz * q.z; }
    for (int t = 0; t < K.ntri; t++) { vec3 n = cross(W[t * 3 + 1] - W[t * 3], W[t * 3 + 2] - W[t * 3]); for (int k = 0; k < 3; k++) N[weld[ci][t * 3 + k]] = N[weld[ci][t * 3 + k]] + n; }   // area-weighted
    for (int t = 0; t < K.ntri; t++) { u32 c = K.tc[t];
        u8 r = (u8)tmin(255.0f, (c >> 16 & 255) * shade), g = (u8)tmin(255.0f, (c >> 8 & 255) * shade), bb = (u8)tmin(255.0f, (c & 255) * shade);
        for (int k = 0; k < 3; k++) { int i = t * 3 + k; vec3 n = N[weld[ci][i]]; float L = len(n); n = L > 1e-12f ? n * (1 / L) : V(0, 1, 0);
            Vtx& v = vo[i]; v.x = W[i].x; v.y = W[i].y; v.z = W[i].z; v.nx = (i8)(n.x * 127); v.ny = (i8)(n.y * 127); v.nz = (i8)(n.z * 127); v.pad = 0; v.r = r; v.g = g; v.b = bb; v.m = M_MATTE; } }
}
static const int ZOMBIE_KILLER = KL_ZOMBIE;   // Character_Monster_05 is the zombie; everyone else waits behind the gate
static KPose zombieKPose(const ZPose& P, float t) {
    KPose k; k.bob = P.bob; k.roll = -P.sway * .4f; k.lean = (P.hunch + (P.hunt ? .12f : .06f)) / .62f; k.headRoll = -P.tilt * 2.2f; k.headPitch = P.hunt ? -.25f : .15f;
    k.legL = -P.sw * .42f; k.legR = P.sw * .42f; k.kneeL = tmax(0.0f, P.sw) * .5f + .05f; k.kneeR = tmax(0.0f, -P.sw) * .5f + .05f;
    if (P.hunt) { k.armL = 1.5f + P.sw * .15f; k.armR = 1.6f - P.sw * .15f; k.elbowL = .15f; k.elbowR = .25f; k.spreadL = k.spreadR = -.12f; }   // reaching for you
    else { k.armL = .12f + sinf(t * .9f) * .04f; k.armR = .05f; k.elbowL = .35f; k.elbowR = .2f; k.spreadL = k.spreadR = .05f; }
    return k; }
static KPosed g_zPosed; static KPose g_zKPose; static bool g_zDrawn;
// everyone else: a crowd on the track behind the clearing's gate, standing still, every one of them turned to face you
static const int CROWD_N = KL_N - 1;
static const float CROWD_XZ[13][2] = { { -1.7f, -2.3f }, { -.5f, -1.8f }, { .8f, -2.5f }, { 1.9f, -2.0f }, { -1.1f, -3.9f }, { .2f, -3.6f }, { 1.4f, -4.2f },   // from the gate's centre (behind it is -z)
    { -2.0f, -5.4f }, { -.6f, -5.6f }, { .7f, -5.9f }, { 2.0f, -5.5f }, { -1.3f, -7.3f }, { 1.1f, -7.6f } };
static_assert(KL_N - 1 <= 13, "more characters than crowd spots");
static int crowdChar(int i) { return i < ZOMBIE_KILLER ? i : i + 1; }
static vec3 crowdPos(int i) { return V(GATE_C.x + CROWD_XZ[i][0], GATE_C.y, GATE_C.z + CROWD_XZ[i][1]); }
static void drawGateCrowd(std::vector<Vtx>& o, float t) {
    if (len(G.pos - GATE_C) > 90) return;
    for (int i = 0; i < CROWD_N; i++) { vec3 p = crowdPos(i); KPose k; float ph = i * 1.7f;
        k.bob = sinf(t * .8f + ph) * .006f; k.lean = .08f + .03f * (i & 1); k.headPitch = .12f + .05f * sinf(t * .3f + ph); k.headRoll = (i % 3 - 1) * .12f;
        k.armL = .05f; k.armR = .05f; k.elbowL = .1f + .05f * (i & 1); k.elbowR = .1f; k.spreadL = k.spreadR = .04f; k.kneeL = k.kneeR = .04f;
        drawKiller(o, crowdChar(i), p, yawOf(G.pos - p), k); }
}
static void dynOBox(std::vector<Vtx>& out, vec3 c, vec3 X, vec3 Y, vec3 Z, vec3 hh, u32 col, int m);
static void drawZombie(std::vector<Vtx>& o, const Zombie& Z, float t) {   // hunched, grey-green, shirt in rags; arms up and reaching when it hunts
    u32 skin = RGBc(.40f, .43f, .34f), shirt = RGBc(.30f, .27f, .21f), pants = RGBc(.15f, .15f, .14f), dark = RGBc(.10f, .03f, .02f);
    float yaw = Z.yaw; vec3 p = Z.pos; (void)t;
    if (Z.state == 3) {   // down: it pitches forward over a second, then lies there
        float f = smooth(0, .9f, Z.deadT); KPose k; k.fall = f; k.lean = .3f * f; k.armL = .2f + 2.6f * f; k.armR = .2f + 1.2f * f; k.spreadL = .5f * f; k.spreadR = .9f * f; k.legR = -.15f * f; k.kneeR = .4f * f; k.headRoll = .5f * f;
        drawKiller(o, ZOMBIE_KILLER, p, yaw, k);
        if (f >= 1) dynBox(o, p + World::rotY(V(.15f, .015f, -1.6f), yaw), V(.45f, .01f, .35f), yaw + .7f, dark, M_MATTE); return; }   // and what came out of it
    ZPose P = G.zPose(); bool hunt = P.hunt; (void)skin; (void)shirt; (void)pants;
    g_zKPose = zombieKPose(P, G.time); drawKiller(o, ZOMBIE_KILLER, p, yaw, g_zKPose, 1, &g_zPosed); g_zDrawn = true;
    {   // no mouth. just the eyes: white while it waits, red once it wants you, and a short smear where they've just been
        vec3 ec = hunt ? V(1, .08f, .04f) : V(.95f, .95f, .92f); u32 eu = RGBc(ec.x, ec.y, ec.z);
        for (int e = 0; e < 2; e++) { vec3 ep = killerEye(ZOMBIE_KILLER, g_zPosed, g_zKPose, p, yaw, e); dynBox(o, ep, V(.024f, .016f, .006f), yaw, eu, M_EYE); G.trail[e][0] = ep;   // the smear starts where the model's eyes are
            for (int k = 0; k + 1 < G.trailN; k++) { vec3 a = G.trail[e][k], b = G.trail[e][k + 1], d = b - a; float L2 = len(d); if (L2 < .004f) continue; float fk = 1 - (k + 1) / (float)G.trailN;
                vec3 Zd = d * (1 / L2), X = cross(Zd, V(0, 1, 0)); if (len(X) < .1f) X = V(1, 0, 0); X = norm(X); vec3 Y = cross(X, Zd); vec3 cc = ec * (.25f + .75f * fk);
                dynOBox(o, (a + b) * .5f, X, Y, Zd, V(.016f * fk + .003f, .012f * fk + .003f, L2 * .5f + .004f), RGBc(cc.x, cc.y, cc.z), M_EYE); } } }
}
static void ring(std::vector<Vtx>& o, vec3 c, float r, float w, u32 col, int dashed) {   // a flat band on the ground, glowing. dashed: 0 solid, 1 dashes, 2 sparse dots
    int n = (int)(r * 5) + 24; if (dashed == 2) n *= 2; auto put = [&](vec3 p) { Vtx v; v.x = p.x; v.y = p.y; v.z = p.z; v.nx = 0; v.ny = 127; v.nz = 0; v.pad = 0; v.r = (u8)(col >> 16); v.g = (u8)(col >> 8); v.b = (u8)col; v.m = M_GLOW; o.push_back(v); };
    for (int i = 0; i < n; i++) { if ((dashed == 1 && (i & 1)) || (dashed == 2 && i % 4)) continue; float a0 = i * 2 * PI / n, a1 = (i + 1) * 2 * PI / n; vec3 d0 = V(cosf(a0), 0, sinf(a0)), d1 = V(cosf(a1), 0, sinf(a1));
        vec3 p0 = c + d0 * (r - w), p1 = c + d0 * r, p2 = c + d1 * r, p3 = c + d1 * (r - w); put(p0); put(p1); put(p2); put(p0); put(p2); put(p3); }
}
static void drawLanding(std::vector<Vtx>& o, float t) {
    drawGateCrowd(o, t);
    if (G.scen != SC_LANDING) return; const Zombie& Z = G.zb; drawZombie(o, Z, t);
    if (!G.haveGun) {   // the pistol, lying on the crates
        u32 gm = RGBc(.16f, .16f, .17f), gg = RGBc(.10f, .09f, .08f); float y = .7f; vec3 g = GUN_SPOT + V(0, .035f, 0);
        dynBox(o, g, V(.11f, .025f, .02f), y, gm, M_METAL); dynBox(o, g + World::rotY(V(.07f, -.005f, .07f), y), V(.03f, .02f, .06f), y + .25f, gg, M_MATTE); }
    {   // the spider: a fat black body and eight bent legs, hanging under the branch tip; shot, it drops with the key
        vec3 p = G.spiderPos(); u32 sc = RGBc(.06f, .05f, .05f), sm = RGBc(.30f, .08f, .05f); float sy = G.spiderDead ? 2.1f : t * .3f;
        if (!G.spiderDead) dynBox(o, (p + SPIDER_SPOT + V(0, .2f, 0)) * .5f + V(0, .05f, 0), V(.004f, (SPIDER_SPOT.y + .18f - p.y) * .5f + .03f, .004f), 0, RGBc(.6f, .6f, .6f), M_MATTE);   // its thread
        bool lying = G.keyLanded(); vec3 b = lying ? KEY_SPOT + V(.25f, .02f, .15f) : p;
        dynBox(o, b + World::rotY(V(0, 0, .05f), sy), V(.06f, .045f, .07f), sy, sc, M_MATTE); dynBox(o, b + World::rotY(V(0, -.005f, -.06f), sy), V(.04f, .03f, .035f), sy, lying ? sm : sc, M_MATTE);
        for (int s = -1; s <= 1; s += 2) for (int k = 0; k < 4; k++) { float tw = G.spiderDead ? 0 : sinf(t * 7 + k * 1.7f + s) * .1f, a = sy + s * (.35f + k * .38f) + tw; vec3 dir = V(sinf(a) * s, 0, -cosf(a) * s) * -1.0f;
            float drop = lying ? .01f : -.05f; dynBox(o, b + dir * .07f + V(0, .02f, 0), V(.06f, .008f, .008f), atan2f(dir.z, dir.x), sc, M_MATTE); dynBox(o, b + dir * .15f + V(0, drop, 0), V(.008f, lying ? .015f : .05f, .008f), 0, sc, M_MATTE); } }
    if (G.spiderDead && !G.haveKey) {   // the key, falling with it and then lying on the path
        vec3 k = G.keyLanded() ? KEY_SPOT : G.spiderPos() - V(0, .05f, 0); u32 km = RGBc(.55f, .55f, .52f);
        k.y += .03f; km = RGBc(.80f, .70f, .42f);
        dynBox(o, k, V(.09f, .012f, .016f), .6f, km, M_METAL); dynBox(o, k + World::rotY(V(-.12f, 0, 0), .6f), V(.04f, .012f, .04f), .6f, km, M_METAL); dynBox(o, k + World::rotY(V(.07f, 0, .028f), .6f), V(.014f, .012f, .014f), .6f, km, M_METAL); dynBox(o, k + World::rotY(V(.03f, 0, .028f), .6f), V(.012f, .012f, .012f), .6f, km, M_METAL); }
    if (G.cardDropped && !G.haveZCard) { vec3 p = G.cardPos(); dynBox(o, p + V(0, .005f, 0), V(.043f, .004f, .027f), Z.yaw + .9f, RGBc(.85f, .84f, .80f), M_MATTE); dynBox(o, p + World::rotY(V(-.012f, .009f, 0), Z.yaw + .9f), V(.012f, .002f, .014f), Z.yaw + .9f, RGBc(.2f, .2f, .22f), M_MATTE); }
    {   // the gate: two chain-link leaves in steel frames, swinging north when the terminal lets them
        vec3 g = GATE_C; float a = smooth(0, 1, G.gateT) * 1.45f; u32 fr = RGBc(.30f, .31f, .30f), mesh = RGBc(.42f, .43f, .42f);
        for (int s = -1; s <= 1; s += 2) { float yaw = s < 0 ? -a : a; vec3 h = g + V(s * 2.45f, 0, 0); auto LP = [&](float x, float y) { return h + World::rotY(V(-s * x, y, 0), yaw); };
            dynBox(o, LP(1.2f, 1.5f), V(1.2f, 1.45f, .015f), yaw, mesh, M_FENCE);
            dynBox(o, LP(1.2f, 2.95f), V(1.22f, .05f, .05f), yaw, fr, M_METAL); dynBox(o, LP(1.2f, .1f), V(1.22f, .05f, .05f), yaw, fr, M_METAL); dynBox(o, LP(1.2f, 1.5f), V(1.22f, .04f, .04f), yaw, fr, M_METAL);
            dynBox(o, LP(.03f, 1.5f), V(.05f, 1.48f, .05f), yaw, fr, M_METAL); dynBox(o, LP(2.37f, 1.5f), V(.05f, 1.48f, .05f), yaw, fr, M_METAL); }
        if (a < .01f) { dynBox(o, g + V(0, 1.45f, .07f), V(.12f, .22f, .03f), 0, RGBc(.25f, .23f, .2f), M_RUST); dynBox(o, g + V(0, 1.18f, .09f), V(.07f, .08f, .04f), 0, RGBc(.35f, .3f, .22f), M_METAL); }   // chain and padlock
    }
    if (Z.state == 3 || !g_dbgRings) return;   // its hearing and smell ranges: debug menu only
    vec3 c = V(Z.pos.x, 30.3f + .07f, Z.pos.z); float pulse = .8f + .2f * sinf(t * 3);
    vec3 am = V(1, .86f, .30f) * (.8f * pulse), rd = V(1, .12f, .06f) * pulse;
    vec3 wt = V(.85f, .88f, .95f) * (.6f * pulse);
    ring(o, c, Z_NOISE, .16f, RGBc(wt.x, wt.y, wt.z), 2); ring(o, c, Z_HEAR, .14f, RGBc(am.x, am.y, am.z), 1); ring(o, c, Z_SMELL, .12f, RGBc(rd.x, rd.y, rd.z), 0);
}

// a box along arbitrary axes (the held pistol follows the camera's pitch, which dynBox can't)
static void dynOBox(std::vector<Vtx>& out, vec3 c, vec3 X, vec3 Y, vec3 Z, vec3 hh, u32 col, int m) {
    auto P = [&](float sx, float sy, float sz) { return c + X * (hh.x * sx) + Y * (hh.y * sy) + Z * (hh.z * sz); };
    auto q = [&](vec3 a, vec3 b, vec3 cc, vec3 d, vec3 n) { vec3 p[6] = { a, b, cc, a, cc, d }; for (int i = 0; i < 6; i++) { Vtx v; v.x = p[i].x; v.y = p[i].y; v.z = p[i].z; v.nx = (i8)(n.x * 127); v.ny = (i8)(n.y * 127); v.nz = (i8)(n.z * 127); v.pad = 0; v.r = (u8)(col >> 16); v.g = (u8)(col >> 8); v.b = (u8)col; v.m = (u8)m; out.push_back(v); } };
    q(P(-1, -1, -1), P(-1, -1, 1), P(-1, 1, 1), P(-1, 1, -1), X * -1.0f); q(P(1, -1, 1), P(1, -1, -1), P(1, 1, -1), P(1, 1, 1), X);
    q(P(-1, 1, 1), P(1, 1, 1), P(1, 1, -1), P(-1, 1, -1), Y); q(P(-1, -1, -1), P(1, -1, -1), P(1, -1, 1), P(-1, -1, 1), Y * -1.0f);
    q(P(1, -1, -1), P(-1, -1, -1), P(-1, 1, -1), P(1, 1, -1), Z * -1.0f); q(P(-1, -1, 1), P(1, -1, 1), P(1, 1, 1), P(-1, 1, 1), Z);
}
// ------------------------------------------------------------------ the pistol: 2D sprites baked from the G17 model (tools\bake.cpp)
#include "sprites.inc"
static int handsAnim() {   // which baked action is playing, from what game.h says the pistol is doing
    switch (G.vm) { case VM_FIRE: return HA_P_FIRE; case VM_FIRE_LAST: return HA_P_FIRE_LAST; case VM_DRY: return G.slideBack ? HA_P_DRY_BACK : HA_P_DRY; case VM_RELOAD: return HA_P_RELOAD; case VM_RAISE: return HA_P_RAISE; default: return G.slideBack ? HA_P_EMPTY : HA_P_IDLE; }
}
static int handsFrame() { const HSAnim& a = HS_ANIMS[handsAnim()]; int f = (int)(G.vmT * a.fps); return a.first + tmin(a.count - 1, tmax(0, f)); }
static float gradC(int gm, float t, int ch) {   // post.frag's gradient(), for sprites that skip the post pass
    static const float GR[6][4][3] = { {}, { {.02f,.03f,.02f}, {.06f,.22f,.08f}, {.30f,.70f,.25f}, {.85f,1,.70f} }, { {.08f,.05f,.03f}, {.35f,.22f,.12f}, {.72f,.56f,.38f}, {.98f,.92f,.80f} },
        { {0,0,0}, {.15f,0,0}, {.85f,.10f,.05f}, {1,.95f,.90f} }, { {.02f,.03f,.08f}, {.10f,.22f,.45f}, {.45f,.70f,.90f}, {.95f,.98f,1} }, {} };
    t = clampf(t, 0, 1); if (gm < 1 || gm > 4) return t; t *= 3; int i = tmin(2, (int)t); return lerpf(GR[gm][i][ch], GR[gm][i + 1][ch], t - i); }
static void drawHands(Ui& u, float W, float H) {
    if (!G.haveGun || G.deadT > 0 || G.ending || G.lostT > 0) return;   // empty-handed: nothing on screen
    const HSFrame& fr = HS_FRAMES[handsFrame()]; if (fr.w <= 0) return;
    float s = H / (float)HS_H, ox = W * .5f - HS_W * .5f * s, oy = 0;
    {   // walking bob, breathing, and a little lag behind the mouse
        static float lagX, lagY, lastYaw = 9, lastPitch; if (lastYaw > 8) { lastYaw = G.yaw; lastPitch = G.pitch; }
        float dy = wrapAngle(G.yaw - lastYaw), dp = G.pitch - lastPitch; lastYaw = G.yaw; lastPitch = G.pitch; if (fabsf(dy) > .25f || fabsf(dp) > .25f) dy = dp = 0;   // a cut, not a flick
        lagX = clampf(lagX * .86f - dy * 60, -10, 10); lagY = clampf(lagY * .86f + dp * 60, -8, 8);
        ox += (sinf(G.bob) * 4 * G.bobA + lagX) * s; oy += (fabsf(cosf(G.bob)) * 3 * G.bobA + sinf(G.time * 1.7f) * .8f + lagY + 1) * s; }
    // light it like the scene: dark in the hut, the torch helps, the muzzle flash lights it up; then the same colour grade the scene gets
    float lf = clampf(F.amb * .9f, .28f, 1.0f); if (F.torch > 0) lf = tmax(lf, .75f); if (G.shotT < .07f) lf = 1.25f;
    Col pc[256]; for (int i = 1; i < 256; i++) { u32 c = HS_PAL[i]; float r = (c >> 16 & 255) / 255.0f * lf, g = (c >> 8 & 255) / 255.0f * lf, b = (c & 255) / 255.0f * lf;
        r = (r - .5f) * F.contrast + .5f; g = (g - .5f) * F.contrast + .5f; b = (b - .5f) * F.contrast + .5f;
        if (F.grad > 0) { float l = clampf(r * .3f + g * .59f + b * .11f, 0, 1); if (F.poster >= 2) { float L = F.poster - 1.0f; l = tmin(floorf(l * L + .5f), L) / L; } r = gradC(F.grad, l, 0); g = gradC(F.grad, l, 1); b = gradC(F.grad, l, 2); }
        pc[i] = C(clampf(r, 0, 1), clampf(g, 0, 1), clampf(b, 0, 1), 1); }
    const u8* p = HS_RLE + fr.off;
    for (int y = 0; y < fr.h; y++) { float y0 = floorf(oy + (fr.y + y) * s), y1 = fr.y + y + 1 >= HS_H ? H : floorf(oy + (fr.y + y + 1) * s); if (y0 >= H) { break; } int x = 0;   // the arms run on past the frame's edges
        while (x < fr.w) { int n = p[0], ci = p[1]; p += 2; if (ci && y1 > y0) { float x0 = floorf(ox + (fr.x + x) * s), x1 = fr.x + x + n >= HS_W ? W : floorf(ox + (fr.x + x + n) * s); if (x1 > x0) u.rect(x0, y0, x1 - x0, y1 - y0, pc[ci]); } x += n; } }
}

// ------------------------------------------------------------------ saving (only at a terminal, with the right card)
static bool g_term; static int g_termSel, g_termPage;
static void savePath(char* o) { snprintf(o, MAX_PATH, "%smindfuck.sav", g_dir); }
static bool haveSave() { char p[MAX_PATH]; savePath(p); SaveData s; FILE* f = fopen(p, "rb"); if (!f) return false; bool ok = fread(&s, sizeof s, 1, f) == 1 && s.magic == SAVE_MAGIC && s.ver == SAVE_VER; fclose(f); return ok; }
static bool writeSave() { char p[MAX_PATH]; savePath(p); SaveData s; G.saveTo(s); FILE* f = fopen(p, "wb"); if (!f) return false; bool ok = fwrite(&s, sizeof s, 1, f) == 1; fclose(f); return ok; }
static bool readSave() { char p[MAX_PATH]; savePath(p); SaveData s; FILE* f = fopen(p, "rb"); if (!f) return false; bool ok = fread(&s, sizeof s, 1, f) == 1; fclose(f); return ok && G.loadFrom(s); }

static void newGame(int sc = SC_ISLAND) { G.start(sc); g_menu = false; g_active = true; g_reading = g_journal = g_term = false; }

static char g_termMsg[96];
static void termAct(int sel) {
    if (sel == 0) { g_termPage = 1; A.ui(S_UI, .3f, 1.6f); }
    if (sel == 1) { if (!G.gateOpen) { G.openGate(); snprintf(g_termMsg, sizeof g_termMsg, "> GATE S2-N: UNLOCKED. OPENING."); } else snprintf(g_termMsg, sizeof g_termMsg, "> GATE S2-N: ALREADY OPEN."); }
    if (sel == 2) { bool ok = writeSave(); SYSTEMTIME st; GetLocalTime(&st); snprintf(g_termMsg, sizeof g_termMsg, ok ? "> STATE WRITTEN %02d:%02d. YOU CAN LOAD IT FROM THE MENU." : "> WRITE FAILED.", st.wHour, st.wMinute); A.ui(ok ? S_CARD : S_DENY, .5f, 1.4f); }
    if (sel == 3) { g_term = false; A.ui(S_CARD, .4f, .8f); }
}
static void drawTerm(Ui& u, int k, float W, float H) {
    float pw = tmin(W - 40.0f * k, 380.0f * k), x = floorf((W - pw) * .5f), y = floorf(H * .08f), ph = floorf(H * .86f); Col dim = fade(PHOS, .45f); const float L = (float)TXT_LH * k;
    u.rect(0, 0, W, H, C(0, 0, 0, .75f)); u.rect(x - 10 * k, y - 10 * k, pw + 20 * k, ph, C(.015f, .05f, .025f, .97f));
    for (float yy = y - 10 * k; yy < y - 10 * k + ph; yy += 2.0f * k) u.rect(x - 10 * k, yy, pw + 20 * k, (float)k, C(0, 0, 0, .25f));   // scanlines
    u.text(x, y, "W-7 MAINTENANCE TERMINAL", PHOS, k); u.text(x, y + L, "CARD W7-114 (M. TELLER) ACCEPTED", dim, k); u.rect(x, y + 2 * L + 1 * k, pw, (float)k, dim);
    if (g_termPage == 1) {   // the log needs the whole screen at this font size
        float lx = 10.0f * k, lw = W - 20.0f * k, ly = 8.0f * k; u.rect(0, 0, W, H, C(.015f, .05f, .025f, 1)); for (float yy = 0; yy < H; yy += 2.0f * k) u.rect(0, yy, W, (float)k, C(0, 0, 0, .25f));
        u.text(lx, ly, "W-7 MAINTENANCE TERMINAL", PHOS, k); u.textf(lx + lw, ly, dim, k, 2, "e / esc  back"); u.rect(lx, ly + L, lw, (float)k, dim);
        u.para(lx, ly + L + 5 * k, lw, GATE_LOG, PHOS, k, (TXT_LH - 1.0f) * k); return; }
    const char* items[4] = { "READ LOG", G.gateOpen ? "GATE S2-N  [OPEN]" : "OPEN GATE S2-N", "SAVE STATE", "LOG OFF" };
    float iy = y + 2 * L + 10 * k, il = L + 3 * k;
    for (int i = 0; i < 4; i++) { bool on = i == g_termSel; float yy = iy + i * il; if (on) u.rect(x - 2 * k, yy - 3 * k, pw * .6f, L + 2.0f * k, fade(PHOS, .25f)); u.textf(x, yy, on ? PHOS : dim, k, 0, "%s %s", on ? ">" : " ", items[i]); }
    if (g_termMsg[0]) u.text(x, iy + 4 * il + 6 * k, g_termMsg, PHOS, k);
    if (fmodf(G.time, 1.0f) < .5f) u.rect(x, iy + 4 * il + 6 * k + L + 4 * k, 6.0f * k, 10.0f * k, PHOS);
    u.textf(x + pw, y + ph - 10 * k - L, dim, k, 2, "up / down, e or enter, esc to log off");
}

static void updateMenu() {
    enum { RESUME, NEW, LAND, CONTINUE, OPTIONS, QUIT };
    Ui u = { &F.ui, R.W, R.H }; int k = R.H >= 700 ? 2 : 1; float W = (float)R.W, H = (float)R.H, x = floorf(W * .075f), y; POINT c = { g_cursor.x / R.scale, g_cursor.y / R.scale }; static POINT lastC; bool moved = c.x != lastC.x || c.y != lastC.y; lastC = c;
    u.rect(0, 0, W, H, C(0, 0, 0, g_active ? .55f : .25f));
    u.text(x, floorf(H * .13f), "MINDFUCK", BONE, 5 * k); u.rect(x, floorf(H * .13f) + 50 * k, 36.0f * 4 * k, (float)k, fade(LAMP, .8f)); u.text(x, floorf(H * .13f) + 56 * k, "relief order 77-b. the boat will come back for you.", ASH, k); y = floorf(H * .13f) + 80 * k;
    char it[16][96]; int id[16], n = 0; auto add = [&](int i, const char* f, ...) { va_list a; va_start(a, f); vsnprintf(it[n], 96, f, a); va_end(a); id[n++] = i; };
    static const char* PX[3] = { "coarse", "normal", "fine" }; int px = cfg.lines == 270 ? 0 : cfg.lines == 540 ? 2 : 1;
    if (g_page == 0) { if (g_active) add(RESUME, "back to it"); add(NEW, g_active && G.scen == SC_ISLAND ? "start the shift over" : "go ashore"); add(LAND, g_active && G.scen == SC_LANDING ? "start the landing over" : "the landing"); { static float chk = 0; static bool has = false; chk -= .016f; if (chk <= 0) { has = haveSave(); chk = 1; } if (has) add(CONTINUE, "load the save (W-7 terminal)"); } add(OPTIONS, "settings"); add(QUIT, "quit"); }
    else { add(101, "mouse speed   < %.2f >", cfg.sens); add(102, "field of view < %d >", cfg.fov); add(103, "volume        < %d >", cfg.volume); add(104, "pixels        < %s >", PX[px]); add(105, "fullscreen    < %s >", cfg.fullscreen ? "yes" : "no"); add(106, "vsync         < %s >", cfg.vsync ? "on" : "off"); add(107, "invert mouse  < %s >", cfg.invert ? "yes" : "no");
        add(108, "colour        < %s >", GRAD_NAME[cfg.grad]); if (cfg.poster) add(109, "posterize     < %d levels >", cfg.poster); else add(109, "posterize     < off >"); add(110, "dither        < %s >", cfg.dither ? "on" : "off"); add(199, "done"); }
    if (g_sel >= n) g_sel = 0; int go = 0, lr = 0; float lh = (TXT_LH + 2.0f) * k;
    for (int i = 0; i < n; i++) if (c.x >= x - 8 && c.x < x + 230 * k && c.y >= y + i * lh - 3 && c.y < y + i * lh + lh - 3) { if (moved && g_sel != i) { g_sel = i; A.ui(S_UI, .12f); } if (g_mbHit[0]) { g_sel = i; go = 1; if (id[i] > 100 && id[i] < 199) { go = 0; lr = c.x < x + 6 * 17 * k ? -1 : 1; } } if (g_mbHit[1] && g_page) lr = -1; }
    if (g_hit[VK_UP] || g_hit['W']) { g_sel = (g_sel + n - 1) % n; A.ui(S_UI, .12f); } if (g_hit[VK_DOWN] || g_hit['S']) { g_sel = (g_sel + 1) % n; A.ui(S_UI, .12f); } if (g_hit[VK_LEFT] || g_hit['A']) lr = -1; if (g_hit[VK_RIGHT] || g_hit['D']) lr = 1; if (g_hit[VK_RETURN] || g_hit[VK_SPACE]) go = 1;
    if (g_hit[VK_ESCAPE]) { if (g_page) { g_page = 0; g_sel = 0; saveCfg(); } else if (g_active) g_menu = false; }
    int s = id[g_sel]; if (go || lr) A.ui(S_UI, .25f, 1.4f);
    if (go) { if (s == RESUME) g_menu = false; if (s == NEW) newGame(SC_ISLAND); if (s == LAND) newGame(SC_LANDING); if (s == CONTINUE) { newGame(SC_LANDING); if (!readSave()) G.say("the save wouldn't load."); g_term = false; } if (s == OPTIONS) { g_page = 1; g_sel = 0; } if (s == QUIT) g_quit = true; if (s == 199) { g_page = 0; g_sel = 0; saveCfg(); } if (s > 100 && s < 199) lr = 1; }
    if (lr) { if (s == 101) cfg.sens = clampf(cfg.sens + lr * .05f, .05f, 10); if (s == 102) cfg.fov = (int)clampf(cfg.fov + lr * 5.0f, 50, 100); if (s == 103) cfg.volume = (int)clampf(cfg.volume + lr * 5.0f, 0, 100);
        if (s == 104) { static const int L[3] = { 270, 360, 540 }; cfg.lines = L[(px + lr + 3) % 3]; R.targetLines = cfg.lines; R.dirty = true; } if (s == 105) { cfg.fullscreen ^= 1; setFullscreen(cfg.fullscreen != 0); } if (s == 106) { cfg.vsync ^= 1; R.vsync = cfg.vsync != 0; } if (s == 107) cfg.invert ^= 1;
        if (s == 108) cfg.grad = (cfg.grad + lr + 7) % 7; if (s == 109) { int v = cfg.poster ? cfg.poster : 1; v += lr; if (v > 16) v = 1; if (v < 1) v = 16; cfg.poster = v == 1 ? 0 : v; } if (s == 110) cfg.dither ^= 1; }
    A.volume = cfg.volume / 100.0f; if (g_sel >= n) g_sel = 0;
    for (int i = 0; i < n; i++) { bool on = i == g_sel; if (on) u.rect(x - 8 * k, y + i * lh + 2 * k, 3.0f * k, 6.0f * k, LAMP); u.text(x, y + i * lh, it[i], on ? BONE : ASH, k); }
    if (g_page == 0) { float L = (float)TXT_LH * k, yy = H - 10 * k - 4 * L; u.text(x, yy, "wasd walk  shift run  ctrl sneak  mouse look", fade(ASH, .8f), k); u.text(x, yy + L, "e use / read  left click fire  r reload", fade(ASH, .8f), k);
        u.text(x, yy + 2 * L, "f torch  tab journal  esc menu  f11 window", fade(ASH, .8f), k); u.text(x, yy + 3 * L, "if something is standing in the fog, don't look away for long.", fade(LAMP, .7f), k); }
}

static void drawNote(Ui& u, int k, int id, float W, float H) {
    const NoteText& n = NOTES[id]; float pw = tmin(W - 30.0f * k, 400.0f * k), x = floorf((W - pw) * .5f), y = 12.0f * k, ph = H - 8.0f * k;
    u.rect(0, 0, W, H, C(0, 0, 0, .6f)); u.rect(x - 10 * k, y - 8 * k, pw + 20 * k, ph, C(.10f, .095f, .085f, .94f)); u.rect(x - 10 * k, y - 8 * k, pw + 20 * k, (float)k, fade(LAMP, .7f));
    u.text(x, y, n.title, AMBER, k); u.para(x, y + 18 * k, pw, n.body, BONE, k, (float)TXT_LH * k);
    u.textf(x + pw, y, fade(ASH, .8f), k, 2, "e / esc  put it down");
}

static void hud(float dt) {
    Ui u = { &F.ui, R.W, R.H }; int k = R.H >= 700 ? 2 : 1; float W = (float)R.W, H = (float)R.H, cx = floorf(W / 2), cy = floorf(H / 2);
    if (G.ending == END_SIT && G.endT > 3.0f) {
        u.rect(0, 0, W, H, C(0, 0, 0, 1)); static const char* L[] = { "RELIEF ORDER 77-B", "", "Operator to proceed to Station THALASSA on arrival", "and resume the 18:00 log.", "", "The boat will come back for you.", "", "", "the island thanks you for your shift.", "shift 213 begins at 18:00." };
        float t = G.endT - 3.0f; for (int i = 0; i < 10; i++) { float a = clampf((t - i * .9f) * 1.5f, 0, 1); if (a <= 0) break; u.textf(cx, H * .18f + i * TXT_LH * k, fade(i >= 8 ? LAMP : BONE, a), k, 1, "%s", L[i]); }
        if (t > 11) u.textf(cx, H * .85f, fade(ASH, .7f), k, 1, "enter"); return; }
    if (G.ending == END_PLUG && G.endT > 2.6f) {
        u.rect(0, 0, W, H, C(0, 0, 0, 1)); float t = G.endT - 2.6f; if (t < 3.5f || fmodf(t, .9f) < .6f) u.textf(cx, cy - 10 * k, fade(BONE, tmin(1.0f, t)), 3 * k, 1, "NO SIGNAL");
        if (t > 4) u.textf(cx, cy + 30 * k, fade(ASH, tmin(1.0f, (t - 4) * .5f)), k, 1, "the island goes quiet. somewhere a boat is tied up at a pier,"); if (t > 5.5f) u.textf(cx, cy + 30 * k + TXT_LH * k, fade(ASH, tmin(1.0f, (t - 5.5f) * .5f)), k, 1, "and nobody is coming to sail it.");
        if (t > 8) u.textf(cx, H * .85f, fade(ASH, .7f), k, 1, "enter"); return; }
    if (G.lostT > 0) { float a = tmin(1.0f, G.lostT); u.rect(0, 0, W, H, C(0, 0, 0, tmin(1.0f, G.lostT * .7f))); if (G.lostT > .3f) { float j = (rnd() - .5f) * 4 * k; u.textf(cx + j, cy - 12 * k, fade(LAMP, a), 3 * k, 1, "LOST TIME"); int hh = (int)G.clock / 60 % 24, mm = (int)G.clock % 60; u.textf(cx, cy + 22 * k, fade(BONE, a), k, 1, "%02d:%02d", hh, mm); } return; }
    if (G.deadT > 0) {   // caught: red, then black, then back at the top of the stairs
        if (G.deadT > 1) { float t = 3 - G.deadT; u.rect(0, 0, W, H, C(.4f, 0, 0, tmin(1.0f, t * 2.5f) * .7f)); u.rect(0, 0, W, H, C(0, 0, 0, clampf((t - .5f) * 1.4f, 0, 1)));
            if (t > .9f) { float j = (rnd() - .5f) * 3 * k; u.textf(cx + j, cy - 10 * k, fade(LAMP,tmin(1.0f, (t - .9f) * 2)), 3 * k, 1, "IT HAD YOU"); } }
        else u.rect(0, 0, W, H, C(0, 0, 0, G.deadT));
        return; }
    if (g_reading && G.lastRead >= 0) { drawNote(u, k, G.lastRead, W, H); return; }
    if (g_term) { drawTerm(u, k, W, H); if (G.fade > 0) u.rect(0, 0, W, H, C(0, 0, 0, G.fade * .5f)); return; }
    if (g_journal) {
        float x = floorf(W * .12f), y = floorf(H * .1f); u.rect(0, 0, W, H, C(0, 0, 0, .65f)); u.text(x, y, "JOURNAL", AMBER, 2 * k); y += 28 * k;
        if (G.journal.empty()) u.text(x, y, "nothing yet. the island keeps its paperwork lying around.", ASH, k);
        for (size_t i = 0; i < G.journal.size(); i++) { bool on = (int)i == g_jsel; if (on) u.rect(x - 8 * k, y + i * TXT_LH * k + 2 * k, 3.0f * k, 6.0f * k, LAMP); u.text(x, y + i * TXT_LH * k, NOTES[G.journal[i]].title, on ? BONE : ASH, k); }
        u.textf(x, H - 10 * k - TXT_LH * k, fade(ASH, .8f), k, 0, "%d of %d found.  up / down, enter to read, tab to close", (int)G.journal.size(), NISLAND);
        u.textf(W - x, floorf(H * .14f) + 4 * k, fade(ASH, .9f), k, 2, "lead: %s", G.lead()); return; }
    drawHands(u, W, H);
    // the eye's furniture: a dot, a clock, a prompt
    u.rect(cx, cy, 1, 1, fade(BONE, .55f));
    for (size_t i = 0; i < G.world.inters.size(); i++) {   // items glint: a slow star twinkle, faint at 10 m, bright up close
        const Inter& I = G.world.inters[i]; int ty = I.type;
        if (!(ty == I_NOTE || ty == I_CARD || ty == I_GUN || ty == I_ZCARD || ty == I_KEY) || !G.interVisible(I)) continue;
        if (ty == I_NOTE && G.read[I.arg]) continue;   // a read note has nothing left to give
        vec3 p = I.pos + V(0, .06f, 0), d = p - F.cam; float z = dot(d, F.f), dist = len(d); if (z < .2f || dist > GLINT_FAR) continue;
        float sx = dot(d, F.r) / z / F.tx, sy = dot(d, F.u) / z / F.ty; if (fabsf(sx) > 1 || fabsf(sy) > 1) continue;
        if (!G.world.sees(F.cam, p)) continue;
        float nr = 1 - clampf((dist - 1.5f) / (GLINT_FAR - 1.5f), 0, 1); nr = sqrtf(nr) * nr;   // 0 at the edge of range, 1 within arm's reach
        float edge = clampf((GLINT_FAR - dist) / 2.0f, 0, 1);
        float ph = G.time * 1.7f + i * 2.39f, tw = .5f + .5f * sinf(ph); tw = tw * tw * tw;   // mostly dim, then a quick flare
        float a = edge * (.18f + .82f * nr) * (.35f + .65f * tw); if (a < .03f) continue;
        float px = floorf(cx + sx * cx), py = floorf(cy - sy * cy), arm = floorf(2.0f + 9.0f * nr * (.3f + .7f * tw)) * k, rot = ph * .35f;
        Col gc = C(1, .97f, .86f, 1);
        u.rect(px - 2 * k, py - 2 * k, 4.0f * k, 4.0f * k, fade(gc, a * .35f));   // soft halo
        u.rect(px - k, py - k, 2.0f * k, 2.0f * k, fade(gc, tmin(1.0f, a * 1.5f)));
        for (int s = 1; s <= (int)(arm / k); s++) { float f = tmin(1.0f, a * 1.3f * (1 - .85f * (float)s / (arm / k + 1))); float o = (float)s * k;
            bool diag = fmodf(rot, 2 * PI) > PI;   // the star turns a little: plus, then cross
            if (!diag) { u.rect(px + o - k * .5f, py - k * .5f, (float)k, (float)k, fade(gc, f)); u.rect(px - o - k * .5f, py - k * .5f, (float)k, (float)k, fade(gc, f)); u.rect(px - k * .5f, py + o - k * .5f, (float)k, (float)k, fade(gc, f)); u.rect(px - k * .5f, py - o - k * .5f, (float)k, (float)k, fade(gc, f)); }
            else if (s <= (int)(arm / k) * 2 / 3) { float q = o * .8f; u.rect(px + q - k * .5f, py + q - k * .5f, (float)k, (float)k, fade(gc, f)); u.rect(px - q - k * .5f, py + q - k * .5f, (float)k, (float)k, fade(gc, f)); u.rect(px + q - k * .5f, py - q - k * .5f, (float)k, (float)k, fade(gc, f)); u.rect(px - q - k * .5f, py - q - k * .5f, (float)k, (float)k, fade(gc, f)); } }
    }
    if (g_dbgSpider && G.scen == SC_LANDING && !G.haveKey) {   // debug menu: circle the spider (then its key) on screen; pinned to the edge, with a pointer, when it's out of view
        vec3 p = G.spiderDead ? (G.keyLanded() ? KEY_SPOT : G.spiderPos()) : G.spiderPos(), d = p - F.cam; float z = dot(d, F.f), dist = len(d);
        float sx = dot(d, F.r) / tmax(fabsf(z), .01f) / F.tx, sy = dot(d, F.u) / tmax(fabsf(z), .01f) / F.ty; bool on = z > 0 && fabsf(sx) < 1 && fabsf(sy) < 1;
        if (!on) { if (z <= 0) { sx = -sx; sy = -sy; if (fabsf(sx) < 1e-3f && fabsf(sy) < 1e-3f) sx = 1; } float m = tmax(fabsf(sx), fabsf(sy)); sx /= m; sy /= m; }
        float mx = 14.0f * k, px = clampf(cx + sx * cx, mx, W - mx), py = clampf(cy - sy * cy, mx, H - 62.0f * k);
        float r = clampf(.35f / tmax(dist, .5f) / F.ty * cy, 6.0f, 22.0f) * k; Col rc = G.spiderDead ? AMBER : LAMP; float pulse = .75f + .25f * sinf(G.time * 5);
        int n = (int)(r * 2.2f) + 12; for (int i = 0; i < n; i++) { float a = i * 2 * PI / n; u.rect(floorf(px + cosf(a) * r), floorf(py + sinf(a) * r), (float)k, (float)k, fade(rc, pulse)); }
        if (!on) { float a = atan2f(-sy, sx); for (int j = 0; j < 4; j++) u.rect(floorf(px + cosf(a) * (r + (2 + j * 2) * k)), floorf(py + sinf(a) * (r + (2 + j * 2) * k)), (float)k, (float)k, fade(rc, pulse)); }
        u.textf(px, py + r + 3 * k, fade(rc, .8f * pulse), k, 1, G.spiderDead ? "key %.0fm" : "spider %.0fm", dist); }
    if (G.lookAt >= 0) { const Inter& I = G.world.inters[G.lookAt]; const char* t = I.prompt; char b[120]; if (I.type == I_NOTE) { snprintf(b, sizeof b, "e  %s  -  %s", t, NOTES[I.arg].title); } else snprintf(b, sizeof b, "e  %s", t); u.textf(cx, cy + 14 * k, BONE, k, 1, "%s", b); }
    int hh = (int)G.clock / 60 % 24, mm = (int)G.clock % 60; static const char* ZN[4] = { "THALASSA", "B1", "B4", "THE LANDING" };
    if (G.scen == SC_LANDING) { static const char* MODE[4] = { "still", "sneak", "walk", "run" }; Col mc = G.noise == NOISE_RUN ? LAMP : G.noise == NOISE_WALK ? AMBER : fade(BONE, .8f);
        u.textf(14.0f * k, H - 22 * k, fade(ASH, .8f), k, 0, "%s", ZN[G.zone()]); float mx2 = 14.0f * k + Ui::width(ZN[G.zone()], k) + 12 * k; u.textf(mx2, H - 22 * k, mc, k, 0, "%s", MODE[G.noise & 3]);
        if (G.torch) u.textf(mx2 + Ui::width("sneak", k) + 12 * k, H - 22 * k, fade(ASH, .8f), k, 0, "torch"); }
    else { char cl[8]; snprintf(cl, sizeof cl, "%02d:%02d", hh, mm); u.text(14.0f * k, H - 22 * k, cl, AMBER, k); u.textf(14.0f * k + Ui::width(cl, k) + 10 * k, H - 22 * k, fade(ASH, .8f), k, 0, "%s%s", ZN[G.zone()], G.torch ? "   torch" : ""); }
    if (G.haveGun) { float bx = W - 14.0f * k; for (int i = GUN_MAX - 1; i >= 0; i--) { bx -= 3.0f * k; u.rect(bx, H - 22.0f * k, 2.0f * k, 9.0f * k, i < G.ammo ? AMBER : fade(ASH, .3f)); }
        u.textf(bx - 6.0f * k, H - 22 * k, G.ammo ? fade(BONE, .8f) : LAMP, k, 2, G.ammo ? "pistol %d/%d" : "empty 0/%d", G.ammo ? G.ammo : GUN_MAX, GUN_MAX); }
    if (G.haveCard) u.rect(W - 22.0f * k, H - 22.0f * k, 7.0f * k, 4.0f * k, fade(LAMP, .8f));
    if (G.msgT > 0) u.textf(cx, H - 46 * k, fade(BONE, tmin(1.0f, G.msgT)), k, 1, "%s", G.msg);
    static float leadT = 8; static std::string lastLead; if (lastLead != G.lead()) { lastLead = G.lead(); leadT = 7; } leadT -= dt; if (leadT > 0 && lastLead[0]) u.textf(14.0f * k, 10.0f * k, fade(ASH, tmin(1.0f, leadT) * .85f), k, 0, "> %s", lastLead.c_str());
    if (g_dbgMenu) {   // f1
        const char* items[4] = { "zombie hearing / smell ranges", "reveal the spider (and its key)", "give me the gun", "refill the magazine" }; bool on[2] = { g_dbgRings, g_dbgSpider };
        char gs[32]; snprintf(gs, sizeof gs, G.haveGun ? "%d / %d" : "none", G.ammo, GUN_MAX);
        float L = (float)TXT_LH * k, pw = 250.0f * k, x = floorf((W - pw) * .5f), y = floorf(H * .22f);
        u.rect(x - 10 * k, y - 8 * k, pw + 20 * k, 7 * L + 16 * k, C(0, 0, 0, .82f)); u.rect(x - 10 * k, y - 8 * k, pw + 20 * k, (float)k, fade(AMBER, .8f));
        u.text(x, y, "DEBUG", AMBER, k); u.textf(x + pw, y, fade(ASH, .8f), k, 2, "f1 / esc  close");
        for (int i = 0; i < 4; i++) { float yy = y + (i + 1.5f) * L; bool sel = i == g_dbgSel; if (sel) u.rect(x - 6 * k, yy + 2 * k, 3.0f * k, 6.0f * k, LAMP);
            u.textf(x, yy, sel ? BONE : ASH, k, 0, "%d  %s", i + 1, items[i]);
            if (i < 2) u.textf(x + pw, yy, on[i] ? PHOS : fade(ASH, .6f), k, 2, on[i] ? "on" : "off");
            else if (i == 2) u.textf(x + pw, yy, G.haveGun ? PHOS : fade(ASH, .6f), k, 2, "%s", G.haveGun ? "have it" : "give");
            else u.textf(x + pw, yy, fade(ASH, .8f), k, 2, "%s", gs); }
        u.text(x, y + 6 * L, "up / down, enter to toggle / use", fade(ASH, .7f), k); }
    if (G.fade > 0) {
        if (G.fadeStyle == 1) {   // 1px black lines: the even rows sweep down from the top, the odd rows (offset 1px) sweep up from the bottom,
                                  // so the two pass through each other without overlapping and fill the screen exactly when they meet the far edge; reversed on the way out
            int Hn = (int)H, rows = (int)ceilf(clampf(G.fade, 0, 1) * Hn);
            if (rows > 0) for (int y = 0; y < Hn; y++) if ((y & 1) ? y >= Hn - rows : y < rows) u.rect(0, (float)y, W, 1, C(0, 0, 0, 1));
        } else u.rect(0, 0, W, H, C(0, 0, 0, G.fade));
    }
}

static void setupFrame(vec3 cam, float yaw, float pitch, float roll) {
    F.cam = cam; vec3 f = dirFrom(yaw, pitch), r = V(cosf(yaw), 0, sinf(yaw)), up = cross(r, f); F.f = f; F.r = r * cosf(roll) + up * sinf(roll); F.u = up * cosf(roll) - r * sinf(roll);
    float ty = tanf(cfg.fov * PI / 360.0f); F.ty = ty; F.tx = ty * R.W / (float)R.H;
    int z = cam.x > 5000 ? ZONE_LAND : cam.x < 1500 ? ZONE_SURF : cam.x < 3250 ? ZONE_B1 : ZONE_B4; F.under = z != ZONE_SURF && z != ZONE_LAND; F.sun = norm(V(-.5f, .35f, -.6f));
    if (z == ZONE_LAND) {   // flat tropical overcast: wet heat, white sky, the sea the colour of slate
        bool hut = cam.x < LAND_X - 4.25f && cam.x > LAND_X - 13 && cam.z < -88 && cam.z > -97 && cam.y > 29 && cam.y < 34;
        F.fogCol = V(.50f, .53f, .51f); F.skyTop = V(.30f, .35f, .38f); F.fogD = 75; F.amb = hut ? .14f : 1.1f; F.night = 0; F.sun = norm(V(.3f, .6f, .4f));
    } else if (z == ZONE_SURF) {
        float dusk = smooth(18 * 60, 21 * 60 + 30, G.clock); if (G.night) dusk = 1.6f;
        float n = clampf(dusk / 1.6f, 0, 1);
        F.fogCol = mix(V(.46f, .47f, .46f), V(.05f, .055f, .065f), n); F.skyTop = mix(V(.29f, .30f, .32f), V(.015f, .015f, .025f), n); F.fogD = lerpf(46, 30, n); F.amb = lerpf(1.0f, .16f, n); F.night = G.night ? 1.0f : 0.0f;
    } else if (z == ZONE_B1) { if (G.power) { F.fogCol = V(.11f, .075f, .04f); F.fogD = 32; F.amb = .16f; } else { F.fogCol = V(.015f, .012f, .01f); F.fogD = 22; F.amb = .04f; } F.skyTop = F.fogCol; F.night = 0; }
    else { F.fogCol = V(.035f, .02f, .045f); F.fogD = 46; F.amb = .2f; F.skyTop = F.fogCol; F.night = 0; }
    F.power = G.power ? 1.0f : 0.0f; F.dread = G.dread; F.glitch = F.flash = F.red = F.black = F.wobble = 0; F.torch = 0; F.torchDir = f;
    F.grad = cfg.grad == 0 ? ((g_active || g_shooting) && G.hunted() ? 3 : 5) : cfg.grad == 6 ? 0 : cfg.grad; F.poster = cfg.poster; F.dither = cfg.dither != 0; F.contrast = 1.05f; F.bright = 0; F.wobble = 0; F.red = 0;
    // lamps
    float t = G.time; bool plugged = G.ending == END_PLUG;
    for (const Lamp& L : G.world.lamps) { bool on = true; float k = 1;
        switch (L.group) { case LG_POWER: on = G.power; break; case LG_EMERG: on = !G.power; k = .75f + .25f * sinf(t * 3 + L.seed * 20); break; case LG_BLINK: on = fmodf(t * .7f + L.seed * .37f, 1.0f) > .55f; break;
        case LG_FLICKER: { u32 h = hash2((int)(t * 9), (int)L.seed * 31, 5); on = (h & 31) != 0; k = .8f + .2f * ((h >> 8) & 255) / 255.0f; } break; default: break; }
        if (plugged) on = false; if (!on) continue; Light l = { L.pos, L.radius, L.col * k }; F.lights.push_back(l); }
}

static void playFrame(float dt) {
    // look
    if (g_hit[VK_F1] && !g_term) { g_dbgMenu = !g_dbgMenu; A.ui(S_UI, .2f, 1.6f); }
    if (g_dbgMenu) {   // f1 debug menu: up / down to pick, enter / e / click / left / right to toggle, f1 or esc to close
        const int n = 4; bool* opt[2] = { &g_dbgRings, &g_dbgSpider };
        auto use = [&](int i) {
            if (i < 2) *opt[i] = !*opt[i];
            else if (i == 2) { if (!G.haveGun) { G.haveGun = true; G.ammo = GUN_MAX; G.slideBack = false; G.say("debug: the pistol, full magazine."); } }   // the draw animation plays on its own
            else { if (!G.haveGun) G.haveGun = true; G.ammo = GUN_MAX; G.slideBack = false; G.say("debug: magazine refilled."); }
            A.ui(S_UI, .25f, 1.4f); };
        if (g_hit[VK_UP] || g_hit['W']) g_dbgSel = (g_dbgSel + n - 1) % n; if (g_hit[VK_DOWN] || g_hit['S']) g_dbgSel = (g_dbgSel + 1) % n;
        for (int i = 0; i < n; i++) if (g_hit['1' + i]) { g_dbgSel = i; use(i); }
        if (g_hit[VK_RETURN] || g_hit['E'] || g_hit[VK_SPACE] || g_hit[VK_LEFT] || g_hit[VK_RIGHT] || g_mbHit[0]) use(g_dbgSel);
        if (g_hit[VK_ESCAPE]) g_dbgMenu = false; g_hit[VK_ESCAPE] = false; g_mbHit[0] = false;
    } else
    if (g_term) {   // the terminal has the keyboard
        int n = 4; if (g_termPage == 1) { if (g_hit['E'] || g_hit[VK_RETURN] || g_hit[VK_ESCAPE] || g_hit[VK_TAB] || g_mbHit[0]) { g_termPage = 0; A.ui(S_UI, .2f); } }
        else { if (g_hit[VK_UP] || g_hit['W']) { g_termSel = (g_termSel + n - 1) % n; A.ui(S_UI, .15f, 1.8f); } if (g_hit[VK_DOWN] || g_hit['S']) { g_termSel = (g_termSel + 1) % n; A.ui(S_UI, .15f, 1.8f); }
            if (g_hit['E'] || g_hit[VK_RETURN] || g_hit[VK_SPACE] || g_mbHit[0]) termAct(g_termSel); else if (g_hit[VK_ESCAPE] || g_hit[VK_TAB]) termAct(3); }
        g_hit[VK_ESCAPE] = false;
    } else
    if (!g_menu && !g_reading && !g_journal && !G.ending && G.lostT <= 0 && G.deadT <= 0) {
        float s = .0022f * cfg.sens; G.yaw = wrapAngle(G.yaw + g_mx * s); G.pitch = clampf(G.pitch - g_my * s * (cfg.invert ? -1 : 1), -1.45f, 1.45f);
        float fw = (g_key['W'] ? 1.f : 0.f) - (g_key['S'] ? 1.f : 0.f), sd = (g_key['D'] ? 1.f : 0.f) - (g_key['A'] ? 1.f : 0.f);
        G.move(dt, fw, sd, false, g_key[VK_SHIFT], g_key[VK_CONTROL] || g_key['C']);
        if (g_hit['F']) { G.torch = !G.torch; A.ui(S_CARD, .35f, .6f); }
        if (G.haveGun && g_mbHit[0]) { G.shoot(); g_mbHit[0] = false; }   // with the pistol in hand, the mouse fires and e uses
        if (g_hit['R']) G.reload();
        if ((g_hit['E'] || g_mbHit[0]) && G.lookAt >= 0) { int id = G.lookAt; G.interact(id); if (G.world.inters[id].type == I_NOTE) g_reading = true; }
        if (g_hit[VK_TAB] && G.scen == SC_ISLAND) { g_journal = true; g_jsel = tmax(0, (int)G.journal.size() - 1); }
    } else if (g_reading) { if (g_hit['E'] || g_hit[VK_ESCAPE] || g_hit[VK_RETURN] || g_mbHit[0] || g_hit[VK_TAB]) { g_reading = false; A.ui(S_PAPER, .3f, 1.3f); g_hit[VK_ESCAPE] = false; g_hit[VK_TAB] = false; } }
    else if (g_journal) { int n = (int)G.journal.size(); if (n) { if (g_hit[VK_UP] || g_hit['W']) g_jsel = (g_jsel + n - 1) % n; if (g_hit[VK_DOWN] || g_hit['S']) g_jsel = (g_jsel + 1) % n; if (g_hit[VK_RETURN] || g_hit['E'] || g_mbHit[0]) { G.lastRead = G.journal[g_jsel]; g_reading = true; g_journal = false; A.ui(S_PAPER, .4f); } } if (g_hit[VK_TAB] || g_hit[VK_ESCAPE]) { g_journal = false; g_hit[VK_ESCAPE] = false; } }
    if (G.ending && g_hit[VK_RETURN] && ((G.ending == END_SIT && G.endT > 14) || (G.ending == END_PLUG && G.endT > 10))) { g_active = false; g_menu = true; g_page = 0; g_sel = 0; return; }
    G.update(dt);
    if (G.termReq) { G.termReq = false; g_term = true; g_termSel = 0; g_termPage = 0; g_termMsg[0] = 0; }
    if (G.ending == END_PLUG) { G.power = false; }
    // camera
    float bob = sinf(G.bob) * .035f * G.bobA, roll = sinf(G.bob * .5f) * .006f * G.bobA; vec3 cam = G.eye() + V(0, bob, 0); float yaw = G.yaw, pitch = G.pitch;
    if (G.ending == END_SIT) { float t = tmin(1.0f, G.endT / 2.5f); pitch = lerpf(G.pitch, -.05f, t); cam.y -= t * .7f; }
    if (G.ending == END_PLUG && G.endT > 1.0f) { float t = smooth(1.0f, 1.8f, G.endT); yaw = G.yaw + PI * t; }
    if (G.scen == SC_LANDING && G.zb.state != 3 && G.deadT <= 0 && !G.inHut()) {   // the closer it is, the harder the picture shakes
        float d = len2(G.zb.pos - G.pos), s = 1 - smooth(1.5f, 22.0f, d); s = s * s * (G.zb.state == 1 ? 1.0f : .4f); float t = G.time;
        if (s > .002f) { cam.x += (sinf(t * 37.1f) + sinf(t * 23.3f + 1)) * .5f * .06f * s; cam.y += sinf(t * 41.7f + 2) * .04f * s; cam.z += sinf(t * 31.9f + 3) * .03f * s;
            yaw += (sinf(t * 29.3f) + sinf(t * 17.9f + 4)) * .5f * .018f * s; pitch += sinf(t * 33.1f + 5) * .014f * s; roll += sinf(t * 21.7f + 6) * .03f * s; }
    }
    if (G.deadT > 1) { float t = smooth(0, .7f, 3 - G.deadT); cam.y -= t * 1.3f; roll += t * .5f; pitch = lerpf(G.pitch, .5f, t); }   // dragged down
    setupFrame(cam, yaw, pitch, roll);
    drawLanding(F.dyn, G.time);
    if (G.gmanT > 0) drawWatcher(F.dyn, G.gmanP, G.gmanYaw);
    if (G.shotT < .07f) { Light l = { cam + dirFrom(yaw, pitch) * .8f, 14, V(1, .85f, .6f) * 2.5f }; F.lights.insert(F.lights.begin(), l); }
    F.torchDir = dirFrom(yaw, pitch); F.torch = G.torch ? 1.0f : 0.0f; if (G.torch && G.lostT > 0) F.torch = .3f;
    if (G.w.on) drawWatcher(F.dyn, G.w.pos, G.w.yaw);
    if (G.ending == END_PLUG && G.endT > 1.4f) { vec3 b = G.pos + dirFrom(G.yaw + PI, 0) * 1.6f; b.y = G.pos.y; drawWatcher(F.dyn, b, G.yaw); F.torch = 1; F.torchDir = dirFrom(yaw, pitch); }
    F.glitch = clampf(G.glitch + (G.lostT > 0 ? 1.0f : 0) + (G.ending == END_SIT ? G.endT * .3f : 0), 0, 1);
    F.flash = G.flash * .25f + (G.ending == END_SIT ? smooth(1.5f, 3.0f, G.endT) : 0); F.black = 0; F.red = G.lostT > 0 ? .5f : G.glitch * .25f;
    F.wobble = G.dread * .4f;
    // audio beds
    int z = G.zone(); vec3 e = G.eye(); float hum = 0, gen = 0, drip = 0, stat = 0;
    for (const Sound& s : G.world.sounds) { float d = len(s.pos - e), k = 1 / (1 + d * d / (s.ref * s.ref)); if (s.kind == 0) hum += k; if (s.kind == 1) gen += k; if (s.kind == 2) drip += k; if (s.kind == 3) stat += k; }
    A.windK = z == ZONE_SURF ? (G.night ? 1.2f : 1.0f) : 0; A.surfK = z == ZONE_SURF ? 1 - smooth(4, 70, G.world.coastAt(e.x, e.z)) : 0; A.humK = tmin(1.0f, hum) * (G.ending == END_PLUG ? 0 : 1); A.genK = G.power ? tmin(1.0f, gen) + (z == ZONE_B1 ? .25f : 0) : 0; A.dripK = tmin(1.0f, drip) + (z != ZONE_SURF ? .2f : 0); A.staticK = tmin(1.0f, stat) * .5f; A.underK = z != ZONE_SURF ? 1 : 0;
    if (z == ZONE_LAND) { bool hut = G.inHut(); A.windK = hut ? .15f : .45f + smooth(2, 30, e.y) * .5f; A.surfK = (hut ? .2f : 1.0f) * (1 - smooth(6, 90, len(V(0, e.y * 1.3f, e.z - 6)))); A.humK = hut ? .25f : 0; A.genK = 0; A.dripK = hut ? .5f : 0; A.staticK = hut ? .12f : 0; A.underK = 0; }
    float mus = (z == ZONE_SURF ? .30f : z == ZONE_LAND ? .16f : .45f) + G.dread * .35f; if (G.ending) mus *= tmax(0.0f, 1 - G.endT * .4f); mus *= smooth(2, 10, G.time); A.musicK = mus; A.dread = G.dread + (G.w.on ? .4f : 0) + (G.scen == SC_LANDING && G.zb.state == 1 ? .6f : 0); A.studioK = z == ZONE_B4 ? 1 : 0;
}

// ------------------------------------------------------------------ test shots (build.bat runs these when obj\autotest exists)
static void shotAt(const char* name, vec3 cam, float yaw, float pitch, float fogOverride = 0, bool withHud = false) {
    for (int i = 0; i < 3; i++) { F.clear(); F.time = G.time; setupFrame(cam, yaw, pitch, 0); if (fogOverride > 0) F.fogD = fogOverride; F.torchDir = dirFrom(yaw, pitch); F.torch = G.torch ? 1.f : 0.f; if (G.w.on) drawWatcher(F.dyn, G.w.pos, G.w.yaw); if (G.gmanT > 0) drawWatcher(F.dyn, G.gmanP, G.gmanYaw); drawLanding(F.dyn, G.time); if (G.shotT < .07f) { Light l = { cam + dirFrom(yaw, pitch) * .8f, 14, V(1, .85f, .6f) * 2.5f }; F.lights.insert(F.lights.begin(), l); } if (withHud) hud(0); if (i == 2) snprintf(R.shotPath, sizeof R.shotPath, "%stest_results\\%s.png", g_dir, name); R.draw(F); }
}
static void runShots() {
    newGame(); G.fade = 0; G.fadeDir = 0; G.msgT = 0;
    {   // walk checks: off the pier, and standing still at every arrival point
        vec3 s = G.pos; for (int i = 0; i < 240; i++) G.move(1 / 60.0f, 1, 0, false, true, false); LOG("walked off the pier: %.1f m, now at y %.2f (ground %.2f)", len2(G.pos - s), G.pos.y, G.world.height(G.pos.x, G.pos.z));
        static const char* SPN[SP_COUNT] = { "start", "hatch top", "hatch bottom", "culvert top", "culvert bottom", "observatory top", "observatory bottom", "freight B1", "freight B4", "core", "landing start", "landing top", "hut inside", "hut outside" };
        for (int k = 0; k < SP_COUNT; k++) { G.pos = G.world.spot[k].pos; G.vel = V(0, 0, 0); float y0 = G.pos.y; for (int i = 0; i < 60; i++) G.move(1 / 60.0f, 0, 0, false, false, false); vec3 a = G.pos; for (int i = 0; i < 60; i++) G.move(1 / 60.0f, 1, 0, false, false, false); LOG("spot %-18s y %.2f -> %.2f after a second, walked %.2f m", SPN[k], y0, a.y, len2(G.pos - a)); }
        for (size_t i = 0; i < G.world.inters.size(); i++) { const Inter& I = G.world.inters[i]; float best = 99; for (int a = 0; a < 16; a++) { vec3 p = I.pos + V(cosf(a * .39f) * 1.1f, 0, sinf(a * .39f) * 1.1f); p.y = G.world.ground(p + V(0, 0.5f, 0), .32f, .45f); vec3 q = p; G.world.collide(q, .32f, 1.8f, .45f); if (len2(q - p) < .01f && fabsf(p.y - I.pos.y) < 2.2f) best = tmin(best, len(I.pos - (p + V(0, 1.62f, 0)))); } LOG("inter %2d %-30s reachable from %.2f m", (int)i, I.prompt, best); }
        newGame(); G.fade = 0; G.fadeDir = 0; G.msgT = 0;
    }
    auto W = [&](float px, float py, float up) { vec3 p = G.world.at(px, py); p.y += up; return p; };
    shotAt("01_dock", G.eye(), G.yaw, G.pitch);
    shotAt("02_overview", V(0, 260, 210), 0, -0.95f, 900);
    shotAt("03_lab1", W(612, 250, 1.7f), yawOf(W(650, 150, 0) - W(612, 250, 0)), .08f);
    shotAt("04_yard", W(360, 640, 1.7f), yawOf(W(365, 596, 0) - W(360, 640, 0)), -.05f);
    shotAt("05_observatory", W(200, 730, 1.7f), yawOf(W(178, 770, 0) - W(200, 730, 0)), .05f);
    shotAt("06_hangar_road", W(560, 420, 1.7f), yawOf(W(540, 338, 0) - W(560, 420, 0)), .05f);
    G.clock = 22 * 60; G.night = true; G.torch = true; shotAt("07_night_torch", W(470, 600, 1.7f), yawOf(W(488, 568, 0) - W(470, 600, 0)), 0);
    G.night = false; G.clock = 18 * 60; G.torch = false;
    { vec3 p = G.world.spot[SP_HATCH_BOT].pos + V(0, 1.6f, 0); G.torch = true; shotAt("08_b1_dark", p, G.world.spot[SP_HATCH_BOT].yaw, 0); }
    G.power = true; G.torch = false; shotAt("09_b1_hall", V(3000 + 46, -40 + 1.7f, 30), yawOf(V(1, 0, -.6f)), .12f);
    shotAt("10_b1_control", V(3000 + 92, -40 + 1.7f, 70), yawOf(V(1, 0, -.3f)), 0);
    shotAt("11_studio", V(3300 + 42, -80 + 1.7f, 18), 3.1415f, .05f);
    shotAt("12_core", V(3354, -80 + 1.7f, 58), 3.1415f, -.05f);
    { G.w.on = true; G.w.pos = W(560, 440, 0); vec3 cam = W(560, 470, 1.7f); G.w.yaw = yawOf(cam - G.w.pos); shotAt("13_watcher", cam, yawOf(G.w.pos - cam), .02f); G.w.on = false; }
    // ---- scenario two: the landing
    newGame(SC_LANDING); G.fade = 0; G.fadeDir = 0; G.msgT = 0;
    {   // walk it: beach, five flights of stairs, the apron, down the path to the hut door
        auto LP = [](float x, float z) { return V(LAND_X + x, 0, z); };
        vec3 wp[] = { LP(-9.4f, -2.5f), LP(-9.4f, -5.6f), LP(8.6f, -5.6f), LP(9.4f, -8.6f), LP(-8.6f, -8.6f), LP(-9.4f, -11.6f), LP(8.6f, -11.6f), LP(9.4f, -14.6f), LP(-8.6f, -14.6f), LP(-9.4f, -17.6f), LP(8.6f, -17.6f), LP(9.5f, -21), LP(0, -30), LP(0, -86), LP(-2.6f, -92.5f) };
        int frames = 0; for (size_t w = 0; w < sizeof wp / sizeof wp[0]; w++) { for (int i = 0; i < 1200; i++) { vec3 d = wp[w] - G.pos; d.y = 0; if (len2(d) < .35f) break; G.yaw = yawOf(d); G.move(1 / 60.0f, 1, 0, false, false, false); G.zombieUpdate(1 / 60.0f); frames++; }
            LOG("landing walk: waypoint %2d (%.1f, %.1f) -> at (%.1f, %.2f, %.1f)", (int)w, wp[w].x - LAND_X, wp[w].z, G.pos.x - LAND_X, G.pos.y, G.pos.z); }
        LOG("landing walk: %.1f s, zombie state %d (should be 0: the hut is outside its hearing)", frames / 60.0f, G.zb.state);
        G.yaw = -PI * .5f; G.pitch = 0; G.lookAt = G.findLook(); LOG("at the door, looking at: %s", G.lookAt >= 0 ? G.world.inters[G.lookAt].prompt : "(nothing)");
        if (G.lookAt >= 0) { G.interact(G.lookAt); for (int i = 0; i < 200; i++) G.update(1 / 60.0f); LOG("after the door: inside the hut %d, at (%.1f, %.2f, %.1f)", (int)G.inHut(), G.pos.x - LAND_X, G.pos.y, G.pos.z); }
        // the circles: try each speed at a few distances behind it
        struct T { float d; int noise; } tests[] = { { 10, NOISE_SNEAK }, { 10, NOISE_WALK }, { 6, NOISE_SNEAK }, { 4.5f, NOISE_SNEAK }, { 4.5f, NOISE_NONE }, { 14, NOISE_WALK }, { 20, NOISE_RUN }, { 24, NOISE_RUN } };
        for (const T& t : tests) { G.resetZombie(); G.pos = G.zb.home + V(0, 0, t.d); G.noise = t.noise; G.fadeDir = 0; G.zombieUpdate(1 / 60.0f); LOG("zombie: %.1f m behind it, noise %d -> %s", t.d, t.noise, G.zb.state == 1 ? "AGGRO" : "idle"); }
        G.resetZombie(); G.pos = G.zb.home + V(0, 0, 8); G.noise = NOISE_RUN; G.zombieUpdate(1 / 60.0f); int f = 0; for (; f < 600 && G.deadT <= 0; f++) { G.noise = NOISE_NONE; G.zombieUpdate(1 / 60.0f); } LOG("standing still 8 m away after waking it: caught after %.2f s (deadT %.1f)", f / 60.0f, G.deadT);
        // sneak past it through the mouth of the clearing to the pistol
        newGame(SC_LANDING); G.fade = 0; G.fadeDir = 0; G.msgT = 0; G.pos = V(LAND_X, 30.3f, -92);
        vec3 sp[] = { LP(-3, -99), LP(-3.1f, -106), LP(-3.1f, -112), LP(-3, -118), LP(4.3f, -119.3f) }; float closest = 99;
        for (size_t w = 0; w < sizeof sp / sizeof sp[0]; w++) for (int i = 0; i < 2400; i++) { vec3 d = sp[w] - G.pos; d.y = 0; if (len2(d) < .35f) break; G.yaw = yawOf(d); G.move(1 / 60.0f, 1, 0, false, false, true); G.zombieUpdate(1 / 60.0f); closest = tmin(closest, len2(G.pos - G.zb.pos)); }
        LOG("sneaked to the crates: at (%.1f, %.2f, %.1f), came within %.1f m, zombie state %d, caught %d (want it to notice: the mouth is too narrow to sneak past)", G.pos.x - LAND_X, G.pos.y, G.pos.z, closest, G.zb.state, (int)(G.deadT > 0)); G.deadT = 0; G.resetZombie();
        { vec3 d = GUN_SPOT - G.eye(); G.yaw = yawOf(d); G.pitch = pitchOf(d); G.lookAt = G.findLook(); LOG("looking at the crates: %s", G.lookAt >= 0 ? G.world.inters[G.lookAt].prompt : "(nothing)"); if (G.lookAt >= 0) G.interact(G.lookAt); LOG("have the pistol %d, rounds %d", (int)G.haveGun, G.ammo); }
        auto aimAt = [&](vec3 p) { vec3 d = p - G.eye(); G.yaw = yawOf(d); G.pitch = pitchOf(d); };
        G.resetZombie(); G.pos = G.zb.home + V(0, 0, -9); aimAt(G.zPt(G.zPose(), 0, 1.15f, 0));        G.shoot(); LOG("body shot: zombie state %d (want 1, still up), rounds %d", G.zb.state, G.ammo);
        for (int i = 0; i < 30; i++) G.update(1 / 60.0f);
        aimAt(G.zHead(G.zPose())); G.gunCD = 0; G.shoot(); LOG("head shot: zombie state %d (want 3, dead), rounds %d", G.zb.state, G.ammo);
        LOG("the tall man: there for %.2f s, %.1f m behind the zombie, %.1f m from you", G.gmanT, len(G.gmanP - G.zb.pos), len(G.gmanP - G.pos));
        for (int i = 0; i < 18; i++) G.update(1 / 60.0f); LOG("the tall man after 0.3 s: %s (want still there)", G.gmanT > 0 ? "still there" : "GONE");
        for (int i = 0; i < 12; i++) G.update(1 / 60.0f); LOG("the tall man after 0.5 s: %s (want gone)", G.gmanT > 0 ? "STILL THERE" : "gone");
        G.gunCD = 0; G.shoot(); G.gunCD = 0; G.shoot(); LOG("two more pulls: rounds %d", G.ammo); { int got = G.addAmmo(20); LOG("found 20 rounds: %d fit, now %d of %d", got, G.ammo, GUN_MAX); G.ammo = 0; }
        for (int i = 0; i < 90; i++) G.update(1 / 60.0f);
        { vec3 c = G.cardPos(); LOG("card dropped %d at (%.2f, %.2f, %.2f)", (int)G.cardDropped, c.x - LAND_X, c.y, c.z); G.pos = V(c.x, 30.3f, c.z + 1.0f); G.world.collide(G.pos, .32f, 1.8f, .45f); aimAt(c); G.lookAt = G.findLook(); LOG("looking down at the body: %s", G.lookAt >= 0 ? G.world.inters[G.lookAt].prompt : "(nothing)"); if (G.lookAt >= 0) G.interact(G.lookAt); LOG("have his card %d", (int)G.haveZCard); }
        { G.pos = V(LAND_X, 30.3f, -126); for (int i = 0; i < 240; i++) { G.yaw = 0; G.move(1 / 60.0f, 1, 0, false, false, false); } LOG("walking into the shut gate: stopped at z %.2f (gate at %.2f)", G.pos.z, GATE_C.z); }
        { G.pos = V(LAND_X - 8.9f, 30.32f, -90.4f); const Inter& T = G.world.inters[0]; (void)T; vec3 tp = V(0, 0, 0); for (const Inter& I : G.world.inters) if (I.type == I_TERM) tp = I.pos; aimAt(tp); G.lookAt = G.findLook(); LOG("at the table: %s", G.lookAt >= 0 ? G.world.inters[G.lookAt].prompt : "(nothing)");
            if (G.lookAt >= 0) G.interact(G.lookAt); LOG("terminal opened %d", (int)G.termReq); G.termReq = false; termAct(1); LOG("gate open %d: %s", (int)G.gateOpen, g_termMsg); }
        { G.pos = V(LAND_X, 30.3f, -126); for (int i = 0; i < 300; i++) { G.yaw = 0; G.move(1 / 60.0f, 1, 0, false, false, false); G.update(1 / 60.0f); } LOG("through the open gate: now at z %.2f (bunker door at -158.4)", G.pos.z); }
        { G.pos = V(LAND_X - 6, 30.32f, -91); G.yaw = 1.0f; termAct(2); LOG("save: %s", g_termMsg); vec3 was = G.pos; newGame(SC_LANDING); bool ok = readSave();
            LOG("load: ok %d, gate %d, card %d, gun %d ammo %d, zombie state %d, %.2f m from where it was saved", (int)ok, (int)G.gateOpen, (int)G.haveZCard, (int)G.haveGun, G.ammo, G.zb.state, len(G.pos - was));
            char sp[MAX_PATH]; savePath(sp); DeleteFileA(sp); g_term = false; }
        newGame(SC_LANDING); G.fade = 0; G.fadeDir = 0; G.msgT = 0;
    }
    auto LC = [](float x, float y, float z) { return V(LAND_X + x, y, z); };
    shotAt("15_land_beach", G.eye(), 0, .22f);
    shotAt("16_land_beach_wide", LC(5, 1.9f, 4.5f), -.35f, .38f);
    shotAt("17_land_stairs", LC(9.8f, 18.3f + 1.7f, -11.6f), -PI * .5f, .12f);
    shotAt("44_land_stairs_terrace", LC(-4, 18, 24), .12f, -.38f, 300);
    shotAt("18_land_top", G.world.spot[SP_LAND_TOP].pos + V(0, 1.62f, 0), G.world.spot[SP_LAND_TOP].yaw, -.02f);
    shotAt("19_land_path", LC(0, 30.3f + 1.62f, -70), 0, -.05f);
    shotAt("20_land_zombie", LC(.8f, 30.3f + 1.62f, -96), -.05f, -.28f);
    shotAt("21_land_door", LC(-1.0f, 30.3f + 1.62f, -91), -PI * .5f - .25f, .02f);
    shotAt("22_land_hut", G.world.spot[SP_HUT_IN].pos + V(0, 1.62f, 0), G.world.spot[SP_HUT_IN].yaw + .5f, -.1f);
    { vec3 c = LC(-1.0f, 30.3f + 1.62f, -91); G.fadeStyle = 1; G.fade = .32f; shotAt("23_land_lines_a", c, -PI * .5f - .25f, .02f, 0, true); G.fade = .7f; shotAt("24_land_lines_b", c, -PI * .5f - .25f, .02f, 0, true); G.fade = 0; G.fadeStyle = 0; }
    { G.zb.state = 1; G.zb.pos = LC(0, 30.3f, -100); G.zb.yaw = 0 + PI; G.zb.gait = 1.2f; shotAt("25_land_hunt", LC(0, 30.3f + 1.62f, -96.5f), 0, -.05f); G.resetZombie(); }
    shotAt("26_land_clearing", LC(0, 30.3f + 1.62f, -112), 0, -.08f);
    shotAt("27_land_overview", LC(48, 75, 30), yawOf(V(-48, 0, -75)), -.5f, 400);
    { vec3 c = LC(4.6f, 30.3f + 1.62f, -118.3f), d = GUN_SPOT - c; shotAt("28_land_gun", c, yawOf(d), pitchOf(d)); }
    { bool hg = G.haveGun; float t0 = G.time; G.haveGun = false;   // the glint: brighter up close
        for (int j = 0; j < 2; j++) { vec3 c = LC(4.6f, 30.3f + 1.62f, -118.3f), d = GUN_SPOT - c; d.y = 0; d = norm(d); float back = j ? 8.0f : 2.5f; c = GUN_SPOT - d * back; c.y = GUN_SPOT.y + 1.0f; vec3 dd = GUN_SPOT - c;
            int gi = -1; for (size_t i = 0; i < G.world.inters.size(); i++) if (G.world.inters[i].type == I_GUN) gi = (int)i; G.time = (PI * .5f - gi * 2.39f) / 1.7f; while (G.time < 0) G.time += 2 * PI / 1.7f;   // catch it mid-flare
            LOG("glint shot %s: %.1f m, sees %d", j ? "far" : "near", len(dd), (int)G.world.sees(c, GUN_SPOT + V(0, .06f, 0)));
            shotAt(j ? "53_glint_far" : "53_glint_near", c, yawOf(dd), pitchOf(dd), 0, true); }
        G.haveGun = hg; G.time = t0; }
    G.haveGun = true; G.ammo = 3; G.vmGun = true; G.vm = VM_IDLE;
    { vec3 c = LC(-3, 30.3f + 1.62f, -97), d = G.zHead(G.zPose()) - c; shotAt("29_land_aim", c, yawOf(d), pitchOf(d)); }
    { G.zb.state = 1; G.zb.pos = LC(-.5f, 30.3f, -101); G.zb.yaw = PI; G.zb.gait = .8f; G.shotT = .02f; G.recoil = .8f; G.vm = VM_FIRE; G.vmT = .01f; vec3 c = LC(-.5f, 30.3f + 1.62f, -96), d = G.zHead(G.zPose()) - c; shotAt("30_land_fire_blood", c, yawOf(d), pitchOf(d) + .03f, 0, true); G.shotT = 9; G.recoil = 0; G.vm = VM_IDLE; }
    {   // the spider: circled on the hud, shot out of its tree, and its key picked up off the path
        G.resetZombie(); G.spiderDead = G.haveKey = false; G.spiderT = 0; G.placeKey(); G.haveGun = true; G.ammo = 3; G.gunCD = 0; G.eyeH = 1.62f; g_dbgSpider = true;
        G.pos = LC(0, 30.3f, -46); vec3 d = SPIDER_SPOT - G.eye(); G.yaw = yawOf(d); G.pitch = pitchOf(d) + .12f; shotAt("41_land_spider", G.eye(), G.yaw, G.pitch, 0, true);
        G.yaw = yawOf(V(0, 0, 1)); G.pitch = 0; shotAt("42_land_spider_behind", G.eye(), G.yaw, G.pitch, 0, true);
        d = G.spiderPos() - G.eye(); G.yaw = yawOf(d); G.pitch = pitchOf(d); G.shoot(); LOG("spider shot from %.1f m: dead %d, zombie state %d (want 1, 0: 52 m from it the shot is out of its range)", len(d), (int)G.spiderDead, G.zb.state);
        for (int i = 0; i < 70; i++) G.update(1 / 60.0f); LOG("key landed %d at (%.2f, %.2f, %.2f)", (int)G.keyLanded(), KEY_SPOT.x - LAND_X, KEY_SPOT.y, KEY_SPOT.z);
        G.pos = LC(0, 30.3f, -56 + 1.6f); for (int i = 0; i < 400; i++) { vec3 to = KEY_SPOT - G.pos; to.y = 0; if (len(to) < .7f) break; G.yaw = yawOf(to); G.move(1 / 60.0f, 1, 0, false, false, false); }
        { vec3 kd = KEY_SPOT - G.eye(); G.yaw = yawOf(kd); G.pitch = pitchOf(kd); G.lookAt = G.findLook(); LOG("standing by it (%.2f m away): %s", len(KEY_SPOT - G.pos), G.lookAt >= 0 ? G.world.inters[G.lookAt].prompt : "(nothing)");
          shotAt("43_land_key", G.eye(), G.yaw, G.pitch, 0, true); if (G.lookAt >= 0) G.interact(G.lookAt); LOG("have the key %d", (int)G.haveKey); }
        G.spiderDead = G.haveKey = false; G.spiderT = 0; G.placeKey(); G.resetZombie(); g_dbgSpider = false; }
    {   // the kill: the tall man stands behind it for a few frames
        G.resetZombie(); G.haveGun = true; G.ammo = 3; G.gunCD = 0; G.pos = G.zb.home + V(0, 0, 8); G.eyeH = 1.62f;
        vec3 d = G.zHead(G.zPose()) - G.eye(); G.yaw = yawOf(d); G.pitch = pitchOf(d); G.shoot(); G.shotT = .02f; G.recoil = 0;
        shotAt("40_land_tall_man", G.eye(), G.yaw, G.pitch - .03f, 0, true); G.shotT = 9;
        { vec3 h = G.gmanP + V(0, 2.2f, 0), c = h + dirFrom(G.gmanYaw, 0) * -0.f; c = G.gmanP + (G.pos - G.gmanP) * (5.0f / len(G.pos - G.gmanP)); c.y = G.gmanP.y + 1.7f; vec3 d = h - c; shotAt("40b_tall_man_eyes", c, yawOf(d), pitchOf(d)); }
        G.gmanT = 0; G.resetZombie(); }
    { G.zb.state = 3; G.zb.deadT = 5; G.ammo = 1; vec3 c = LC(-.5f, 30.3f + 1.62f, -96); shotAt("31_land_dead", c, 0, -.3f, 0, true); G.resetZombie(); }
    { G.resetZombie(); G.haveGun = false; vec3 c = LC(0, 30.3f + 16, -82), d = G.zb.pos - c; g_dbgRings = true; shotAt("39_land_rings", c, yawOf(d), pitchOf(d), 0, true);
      g_dbgMenu = true; g_dbgSel = 2; shotAt("51_debug_menu", c, yawOf(d), pitchOf(d), 0, true); g_dbgMenu = false; g_dbgRings = false; shotAt("52_land_no_rings", c, yawOf(d), pitchOf(d), 0, true); G.haveGun = true; }
    {   // the killers: the zombie (killer 05) up close waiting, hunting, dead; the other six behind the gate
        for (int ci = 0; ci < KL_N; ci++) LOG("killer %d: %d bones, %d tris", ci, KL[ci].nb, KL[ci].ntri);
        bool hg = G.haveGun; G.haveGun = false; G.resetZombie();
        auto front = [&](const char* nm, float dist, float h) { vec3 hd = G.zHead(G.zPose()), c = G.zb.pos + World::rotY(V(.6f, 0, -dist), G.zb.yaw); c.y = G.zb.pos.y + h; vec3 d = hd - c; shotAt(nm, c, yawOf(d), pitchOf(d)); };
        { ZPose P = G.zPose(); KPose kp = zombieKPose(P, G.time); KPosed ps; poseKiller(KL[ZOMBIE_KILLER], kp, ps); vec3 e = (killerEye(ZOMBIE_KILLER, ps, kp, G.zb.pos, G.zb.yaw, 0) + killerEye(ZOMBIE_KILLER, ps, kp, G.zb.pos, G.zb.yaw, 1)) * .5f;
          LOG("zombie model eyes vs the game's eye point: %.3f m apart (head hit box centre %.3f m away)", len(e - (G.zEye(P, 0) + G.zEye(P, 1)) * .5f), len(e - G.zHead(P))); }
        front("54_zombie_idle", 2.6f, 1.55f);
        G.zb.state = 1; G.zb.gait = .9f; { ZPose P = G.zPose(); KPose kp = zombieKPose(P, G.time); KPosed ps; poseKiller(KL[ZOMBIE_KILLER], kp, ps); vec3 e = (killerEye(ZOMBIE_KILLER, ps, kp, G.zb.pos, G.zb.yaw, 0) + killerEye(ZOMBIE_KILLER, ps, kp, G.zb.pos, G.zb.yaw, 1)) * .5f;
          LOG("hunting: model eyes vs the game's eye point %.3f m, vs head box %.3f m", len(e - (G.zEye(P, 0) + G.zEye(P, 1)) * .5f), len(e - G.zHead(P))); }
        front("55_zombie_hunt", 2.6f, 1.55f);
        { vec3 hd = G.zHead(G.zPose()), c = G.zb.pos + World::rotY(V(2.8f, 0, -.3f), G.zb.yaw); c.y = G.zb.pos.y + 1.3f; vec3 d = hd - V(0, .4f, 0) - c; shotAt("55b_zombie_hunt_side", c, yawOf(d), pitchOf(d)); }
        G.zb.state = 3; G.zb.deadT = .45f; front("56a_zombie_falling", 3.2f, 1.7f); G.zb.deadT = 5;
        { vec3 tg = G.zb.pos + World::rotY(V(0, .2f, -.9f), G.zb.yaw), c = G.zb.pos + World::rotY(V(2.2f, 0, -2.6f), G.zb.yaw); c.y = G.zb.pos.y + 2.2f; vec3 d = tg - c; shotAt("56_zombie_dead", c, yawOf(d), pitchOf(d)); }
        G.resetZombie(); G.gateOpen = false; vec3 c = V(GATE_C.x + .8f, GATE_C.y + 1.62f, GATE_C.z + 7), d = V(GATE_C.x, GATE_C.y + 1.3f, GATE_C.z - 3) - c; G.pos = c - V(0, 1.62f, 0); shotAt("57_gate_crowd", c, yawOf(d), pitchOf(d));
        c = V(GATE_C.x - 4.5f, GATE_C.y + 1.62f, GATE_C.z + 3); d = V(GATE_C.x, GATE_C.y + 1.2f, GATE_C.z - 3) - c; G.pos = c - V(0, 1.62f, 0); shotAt("58_gate_crowd_side", c, yawOf(d), pitchOf(d));
        G.setGate(true); G.gateT = 1; c = V(GATE_C.x + .5f, GATE_C.y + 1.62f, GATE_C.z + 3.5f); d = V(GATE_C.x, GATE_C.y + 1.2f, GATE_C.z - 3) - c; G.pos = c - V(0, 1.62f, 0); shotAt("59_gate_crowd_open", c, yawOf(d), pitchOf(d)); G.setGate(false); G.gateT = 0;
        G.haveGun = hg; G.resetZombie(); }
    {   // the pistol: every baked action has the length game.h thinks it has, then a few frames on screen
        static const int MAP[VM_COUNT] = { -1, HA_P_FIRE, HA_P_FIRE_LAST, HA_P_DRY, HA_P_RELOAD, HA_P_RAISE }; int bad = 0;
        for (int i = 1; i < VM_COUNT; i++) { float L = HS_ANIMS[MAP[i]].count / HS_ANIMS[MAP[i]].fps; if (fabsf(L - VM_LEN[i]) > .001f) { bad++; LOG("hands: %s is %.3f s baked, %.3f s in game.h", HS_ANIMS[MAP[i]].name, L, VM_LEN[i]); } }
        LOG("hands: %d frames in %d actions, %d length mismatches, %d bytes of sprite runs", HS_NFRAMES, HS_NANIMS, bad, (int)sizeof HS_RLE);
        auto hands = [&](bool gun, int vm, float t) { G.haveGun = gun; G.vmGun = gun; G.vm = vm; G.vmT = t; };
        G.resetZombie(); G.ammo = 3; G.slideBack = false; vec3 c = LC(-1.5f, 30.3f + 1.62f, -100), d = G.zHead(G.zPose()) - c;
        hands(false, VM_IDLE, 0); shotAt("45_hands_empty_handed", c, yawOf(d), pitchOf(d), 0, true);
        hands(true, VM_FIRE, .05f); shotAt("46_hands_fire", c, yawOf(d), pitchOf(d), 0, true);
        hands(true, VM_IDLE, 0); shotAt("47_hands_pistol", c, yawOf(d), pitchOf(d), 0, true);
        { int was = cfg.grad; cfg.grad = 6; shotAt("47c_hands_pistol_colour", c, yawOf(d), pitchOf(d), 0, true); cfg.grad = was; }
        hands(true, VM_RELOAD, .62f); shotAt("48_hands_reload", c, yawOf(d), pitchOf(d), 0, true);
        G.ammo = 0; G.slideBack = true; hands(true, VM_IDLE, 0); shotAt("49_hands_empty", c, yawOf(d), pitchOf(d), 0, true);
        G.slideBack = false; G.resetZombie(); G.deadT = 0; G.haveGun = true; G.vmGun = true; G.vm = VM_IDLE; G.ammo = 3; }
    // the eyes, the card, the terminal, the gate
    G.haveGun = false; G.resetZombie(); for (int i = 0; i < 30; i++) G.zombieUpdate(1 / 60.0f);
    { vec3 z = G.zb.home, c = z + V(.3f, 1.55f, -2.6f), d = G.zHead(G.zPose()) - c; G.pos = V(LAND_X, 30.3f, -60); shotAt("32_land_eyes_white", c, yawOf(d), pitchOf(d)); }
    { G.pos = G.zb.home + V(-14, 0, -3); G.zb.state = 1; for (int i = 0; i < 40; i++) { G.zombieUpdate(1 / 60.0f); } vec3 c = G.zb.pos + V(2.2f, 1.6f, 2.6f), d = G.zHead(G.zPose()) - c; shotAt("33_land_eyes_red_trail", c, yawOf(d), pitchOf(d)); }
    G.resetZombie(); G.zb.state = 3; G.zb.deadT = 1; G.zb.pos = LC(1.5f, 30.3f, -110); G.zb.yaw = .4f; G.update(1 / 60.0f);
    { vec3 c = G.cardPos() + V(.6f, 1.55f, 1.2f), d = G.cardPos() - c; shotAt("34_land_card", c, yawOf(d), pitchOf(d)); }
    G.haveZCard = true;
    G.deadT = 0;   // the eye-trail test above lets it reach you; the terminal shots need you alive
    {   // every note has to fit its sheet at the 12px font
        int k = R.H >= 700 ? 2 : 1, worst = -1; float W = (float)R.W, H = (float)R.H, most = -1e9f; std::vector<UiV> scratch; Ui s = { &scratch, R.W, R.H };
        for (int i = 0; i < NNOTES; i++) { float pw = tmin(W - 30.0f * k, 400.0f * k), y = 12.0f * k, ph = H - 8.0f * k; float end = s.para(0, y + 18 * k, pw, NOTES[i].body, BONE, k, (float)TXT_LH * k), room = y - 8 * k + ph - 4 * k;
            if (end - room > most) { most = end - room; worst = i; } if (end > room) LOG("note %d (%s) overflows its sheet by %.0f px", i, NOTES[i].title, end - room); }
        LOG("notes: tightest is %d (%s), %.0f px %s", worst, NOTES[worst].title, fabsf(most), most > 0 ? "over" : "to spare");
        G.lastRead = worst; g_reading = true; shotAt("50_note_longest", G.eye(), G.yaw, G.pitch, 0, true); g_reading = false; }
    { vec3 c = LC(-8.9f, 30.32f + 1.62f, -90.6f); g_term = true; g_termPage = 0; g_termSel = 1; snprintf(g_termMsg, sizeof g_termMsg, "> GATE S2-N: UNLOCKED. OPENING."); shotAt("35_land_terminal", c, PI, -.25f, 0, true); g_termPage = 1; shotAt("36_land_log", c, PI, -.25f, 0, true); g_term = false; g_termMsg[0] = 0; }
    { vec3 c = LC(-2, 30.3f + 1.62f, -124); G.setGate(false); G.gateT = 0; shotAt("37_land_gate_shut", c, yawOf(V(2, 0, -11)), .05f); G.setGate(true); G.gateT = 1; shotAt("38_land_gate_open", c, yawOf(V(2, 0, -11)), .05f); G.setGate(false); G.gateT = 0; }
    G.resetZombie();
    g_menu = true; g_active = false; { F.clear(); F.time = 3; setupFrame(G.world.spot[SP_START].pos + V(0, 1.6f, 0), G.world.spot[SP_START].yaw, 0, 0); memset(g_mbHit, 0, sizeof g_mbHit); updateMenu(); snprintf(R.shotPath, sizeof R.shotPath, "%stest_results\\14_menu.png", g_dir); R.draw(F); }
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    GetModuleFileNameA(0, g_dir, MAX_PATH); { char* s = strrchr(g_dir, '\\'); if (s) s[1] = 0; }
    bool shots = strstr(cmd, "--shots") != 0; bool windowed = strstr(cmd, "--windowed") != 0 || shots;
    char lp[MAX_PATH]; snprintf(lp, MAX_PATH, shots ? "%stest_results\\log.txt" : "%smindfuck.log", g_dir); g_log = fopen(lp, "w"); g_quiet = shots;
    loadCfg(); if (windowed) cfg.fullscreen = 0;
    WNDCLASSA wc = {}; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.lpszClassName = "mindfuck"; wc.hIcon = LoadIcon(0, IDI_APPLICATION); RegisterClassA(&wc);
    RECT rc = { 0, 0, 1280, 720 }; AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);
    g_wnd = CreateWindowA("mindfuck", "MINDFUCK", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 80, 80, rc.right - rc.left, rc.bottom - rc.top, 0, 0, hi, 0);
    RAWINPUTDEVICE rid = { 1, 2, 0, g_wnd }; RegisterRawInputDevices(&rid, 1, sizeof rid);
    if (cfg.fullscreen) setFullscreen(true);
    loadPixFont(12);   // Determination's base size: its pixel grid is 12px, single-width strokes timeBeginPeriod(1);
    R.init(g_wnd, hi, cfg.vsync != 0, cfg.lines);
    { MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageA(&m); } }
    LARGE_INTEGER fq, t0; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&t0);
    G.build(); R.setWorld(G.world.mesh); G.world.mesh.clear(); G.world.mesh.shrink_to_fit();
    LARGE_INTEGER t1; QueryPerformanceCounter(&t1); LOG("built in %.2f s", (t1.QuadPart - t0.QuadPart) / (double)fq.QuadPart);
    if (shots) { CreateDirectoryA((std::string(g_dir) + "test_results").c_str(), 0); runShots(); R.shutdown(); LOG("shots done"); if (g_log) fclose(g_log); return 0; }
    A.init(cfg.volume / 100.0f); G.au = &A;
    G.start(); g_active = false; g_menu = true;
    LARGE_INTEGER last; QueryPerformanceCounter(&last); float fpsAcc = 0; int fpsN = 0;
    while (!g_quit) {
        memset(g_hit, 0, sizeof g_hit); g_mbHit[0] = g_mbHit[1] = false; g_wheel = 0; g_mx = g_my = 0;
        MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageA(&m); } if (g_quit) break;
        LARGE_INTEGER now; QueryPerformanceCounter(&now); float dt = (float)((now.QuadPart - last.QuadPart) / (double)fq.QuadPart); last = now; dt = clampf(dt, 0.0001f, 0.05f);
        fpsAcc += dt; fpsN++; if (fpsAcc > .5f) { g_fps = fpsN / fpsAcc; fpsAcc = 0; fpsN = 0; }
        if (g_hit[VK_F11]) { cfg.fullscreen ^= 1; setFullscreen(cfg.fullscreen != 0); saveCfg(); }
        bool wantCap = g_focus && !g_menu; capture(wantCap);
        F.clear(); F.time += dt; g_menuT += dt;
        if (!g_menu && g_hit[VK_ESCAPE] && !g_reading && !g_journal && !g_term) { g_menu = true; g_page = 0; g_sel = 0; g_hit[VK_ESCAPE] = false; }
        if (g_active && !g_menu) { playFrame(dt); hud(dt); }
        else {
            if (g_active) { setupFrame(G.eye(), G.yaw, G.pitch, 0); drawLanding(F.dyn, G.time); F.torch = G.torch ? 1.f : 0.f; F.torchDir = G.fwd(); A.musicK = .25f; }
            else { float a = g_menuT * .03f; vec3 c = V(sinf(a) * 120, 34, cosf(a) * 120); setupFrame(c, yawOf(V(0, 0, 0) - c), -.18f, 0); F.glitch = .05f; A.windK = 1; A.surfK = .6f; A.underK = 0; A.musicK = .35f; A.humK = A.genK = A.dripK = A.staticK = 0; }
            updateMenu();
        }
        if (g_hit[VK_F12]) { char p[MAX_PATH]; SYSTEMTIME st; GetLocalTime(&st); snprintf(p, MAX_PATH, "%smindfuck_%02d%02d%02d.png", g_dir, st.wHour, st.wMinute, st.wSecond); snprintf(R.shotPath, sizeof R.shotPath, "%s", p); }
        if (g_resized) { g_resized = false; R.dirty = true; }
        R.draw(F);
    }
    saveCfg(); A.shutdown(); R.shutdown(); timeEndPeriod(1); if (g_log) fclose(g_log); return 0;
}
