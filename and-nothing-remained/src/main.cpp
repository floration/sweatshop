// and nothing remained - an open world shooter in murk's rain (../multiplayer64): looping zones, tunnels between them, guarded buildings.
// Win32 + Vulkan + waveOut. No third-party code beyond the Khronos header that declares the Vulkan API.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <algorithm>
#include <string>
#include "game.h"
#include "ui.h"

static FILE* g_log; static HWND g_wnd; static bool g_hidden;
void logf_(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); if (g_log) { fprintf(g_log, "%s\n", b); fflush(g_log); } }
void fatal(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); LOG("FATAL: %s", b); if (!g_hidden) MessageBoxA(g_wnd, b, "and nothing remained", MB_ICONERROR | MB_OK); ExitProcess(1); }

// ------------------------------------------------------------------ settings
static struct { float sens; int volume, fullscreen, vsync; } cfg = { 1, 80, 1, 1 }; static char g_cfg[MAX_PATH];
static void loadCfg() { FILE* f = fopen(g_cfg, "r"); if (!f) return; char k[64]; float v; while (fscanf(f, "%63s %f", k, &v) == 2) { if (!strcmp(k, "sens")) cfg.sens = clampf(v, .05f, 10); if (!strcmp(k, "volume")) cfg.volume = (int)clampf(v, 0, 100); if (!strcmp(k, "fullscreen")) cfg.fullscreen = v != 0; if (!strcmp(k, "vsync")) cfg.vsync = v != 0; } fclose(f); }
static void saveCfg() { if (g_hidden) return; FILE* f = fopen(g_cfg, "w"); if (!f) return; fprintf(f, "sens %.2f\nvolume %d\nfullscreen %d\nvsync %d\n", cfg.sens, cfg.volume, cfg.fullscreen, cfg.vsync); fclose(f); }

// ------------------------------------------------------------------ input
static bool g_key[256], g_hit[256], g_focus = true, g_captured, g_quit, g_resized; static float g_mx, g_my; static int g_wheel; static POINT g_cursor;
static std::vector<int> g_type; static const int TYPED_KEY = 0x1000;   // what was typed since the last frame, repeats included: letters, and TYPED_KEY | key for the rest
static void holdCapture() {   // hidden cursor: nailed to the middle of the window, again every frame, because Windows forgets
    RECT rc, now, on; GetClientRect(g_wnd, &rc); POINT a = { rc.left, rc.top }, b = { rc.right, rc.bottom }; ClientToScreen(g_wnd, &a); ClientToScreen(g_wnd, &b); if (b.x <= a.x || b.y <= a.y) return;
    const RECT r = { a.x, a.y, b.x, b.y }, desk = { GetSystemMetrics(SM_XVIRTUALSCREEN), GetSystemMetrics(SM_YVIRTUALSCREEN), GetSystemMetrics(SM_XVIRTUALSCREEN) + GetSystemMetrics(SM_CXVIRTUALSCREEN), GetSystemMetrics(SM_YVIRTUALSCREEN) + GetSystemMetrics(SM_CYVIRTUALSCREEN) };
    if (!IntersectRect(&on, &r, &desk)) return; const LONG x = (on.left + on.right) / 2, y = (on.top + on.bottom) / 2; const RECT want = { x, y, x + 2, y + 2 }; if (!GetClipCursor(&now) || !EqualRect(&now, &want)) ClipCursor(&want); POINT p; if (GetCursorPos(&p) && (labs(p.x - x) > 4 || labs(p.y - y) > 4)) SetCursorPos(x, y); }
static void capture(bool on) { if (on != g_captured) { g_captured = on; g_mx = g_my = 0; if (on) { while (ShowCursor(FALSE) >= 0) {} } else { ClipCursor(0); while (ShowCursor(TRUE) < 0) {} } } if (on) holdCapture(); }
static void checkFocus() { const HWND f = GetForegroundWindow(); if (!f || (f == g_wnd) == g_focus) return; g_focus = f == g_wnd; if (!g_focus) memset(g_key, 0, sizeof g_key); }
static LRESULT CALLBACK wndProc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    auto down = [&](int k) { if (!g_key[k]) g_hit[k] = true; g_key[k] = true; };
    if (m == WM_KEYDOWN) g_type.push_back(TYPED_KEY | ((int)wp & 255)); if (m == WM_CHAR) { char c = (char)wp; wchar_t u = 0; if (wp < 128) g_type.push_back((int)wp); else if (MultiByteToWideChar(CP_ACP, 0, &c, 1, &u, 1)) for (char q : fromWide(&u, 1)) g_type.push_back((u8)q); return 0; }
    switch (m) {
    case WM_CLOSE: g_quit = true; return 0; case WM_SIZE: g_resized = true; return 0; case WM_KILLFOCUS: g_focus = false; memset(g_key, 0, sizeof g_key); return 0; case WM_ERASEBKGND: return 1;
    case WM_SYSCOMMAND: if ((wp & 0xfff0) == SC_KEYMENU || (wp & 0xfff0) == SC_SCREENSAVE) return 0; break;
    case WM_KEYDOWN: case WM_SYSKEYDOWN: if (m == WM_SYSKEYDOWN && wp == VK_F4) { g_quit = true; return 0; } if (m == WM_SYSKEYDOWN && wp == VK_RETURN) { if (!(lp & (1 << 30))) g_hit[VK_F11] = true; return 0; } down((int)wp & 255); return 0;
    case WM_KEYUP: case WM_SYSKEYUP: g_key[wp & 255] = false; return 0;
    case WM_LBUTTONDOWN: down(VK_LBUTTON); SetCapture(w); return 0; case WM_LBUTTONUP: g_key[VK_LBUTTON] = false; ReleaseCapture(); return 0; case WM_RBUTTONDOWN: down(VK_RBUTTON); SetCapture(w); return 0; case WM_RBUTTONUP: g_key[VK_RBUTTON] = false; ReleaseCapture(); return 0;
    case WM_MOUSEWHEEL: g_wheel += GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA; return 0; case WM_MOUSEMOVE: g_cursor.x = (short)LOWORD(lp); g_cursor.y = (short)HIWORD(lp); return 0;
    case WM_INPUT: { RAWINPUT r; UINT n = sizeof r; if (GetRawInputData((HRAWINPUT)lp, RID_INPUT, &r, &n, sizeof(RAWINPUTHEADER)) != (UINT)-1 && r.header.dwType == RIM_TYPEMOUSE && g_captured && g_focus) {
        if (r.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE) { static int lx = -1, ly; float sx = GetSystemMetrics(SM_CXSCREEN) / 65535.0f, sy = GetSystemMetrics(SM_CYSCREEN) / 65535.0f; if (lx >= 0) { g_mx += (r.data.mouse.lLastX - lx) * sx; g_my += (r.data.mouse.lLastY - ly) * sy; } lx = r.data.mouse.lLastX; ly = r.data.mouse.lLastY; } else { g_mx += r.data.mouse.lLastX; g_my += r.data.mouse.lLastY; } } break; } }
    return DefWindowProcA(w, m, wp, lp);
}
static void setFullscreen(bool on) {
    static RECT old = { 80, 80, 80 + 1296, 80 + 759 }; static bool cur = false; if (on && !cur) GetWindowRect(g_wnd, &old); cur = on;
    if (on) { MONITORINFO mi = { sizeof mi }; GetMonitorInfoA(MonitorFromWindow(g_wnd, MONITOR_DEFAULTTONEAREST), &mi); RECT r = mi.rcMonitor; SetWindowLongPtrA(g_wnd, GWL_STYLE, WS_POPUP | WS_VISIBLE); SetWindowPos(g_wnd, HWND_TOP, r.left, r.top, r.right - r.left, r.bottom - r.top, SWP_FRAMECHANGED); }
    else { SetWindowLongPtrA(g_wnd, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE); SetWindowPos(g_wnd, HWND_NOTOPMOST, old.left, old.top, old.right - old.left, old.bottom - old.top, SWP_FRAMECHANGED); }
}

// ------------------------------------------------------------------ drawing the world
static Renderer R; static Game g_play, *g_now = &g_play; static Audio AU; static FrameDesc F; static bool g_menu = true, g_started, g_trying /* played from the editor */; static float g_zoomF; static int g_shotGun = -1, g_shotClip, g_shotFrame;
#define G (*g_now)   // the game being drawn: the one you play, or the editor's look at a zone
static WorldD g_world; static std::string g_dir;   // what gets played, and where the exe is
static float fogCpu(float d, float k) { return expf(-powf(tmax(0.0f, d - F.fogStart) / (g_fogD * k), 1.7f)); }
static Inst inst(const Xf& m, vec3 tint, float texel, float sway) { Inst i = { { m.x.x, m.y.x, m.z.x, m.t.x, m.x.y, m.y.y, m.z.y, m.t.y, m.x.z, m.y.z, m.z.z, m.t.z }, { tint.x, tint.y, tint.z, 0 }, { 0, 0, texel, sway } }; return i; }
static void quad(std::vector<FxV>& o, vec3 a, vec3 b, vec3 c, vec3 d, float shape, vec3 col, float al) { FxV q[4] = { {a,-1,-1,shape,col.x,col.y,col.z,al},{b,1,-1,shape,col.x,col.y,col.z,al},{c,1,1,shape,col.x,col.y,col.z,al},{d,-1,1,shape,col.x,col.y,col.z,al} }; for (int i : { 0,1,2,0,2,3 }) o.push_back(q[i]); }
static void disc(vec3 rel, float r, vec3 col, float al) { const ViewDesc& v = F.view[0]; vec3 x = v.r * r, y = v.u * r; quad(F.fx[0], rel - x - y, rel + x - y, rel + x + y, rel - x + y, 0, col, al); }
static void streak(vec3 a, vec3 b, float wa, float wb, vec3 ca, vec3 cb) { vec3 s = norm(cross(b - a, (a + b) * .5f)); FxV q[4] = { {a - s * wa,-1,0,1,ca.x,ca.y,ca.z,0},{a + s * wa,1,0,1,ca.x,ca.y,ca.z,0},{b + s * wb,1,0,1,cb.x,cb.y,cb.z,0},{b - s * wb,-1,0,1,cb.x,cb.y,cb.z,0} }; for (int i : { 0,1,2,0,2,3 }) F.fx[0].push_back(q[i]); }
static bool visible(vec3 rel, float rad) { const ViewDesc& v = F.view[0]; float z = dot(rel, v.f); if (z < -rad) return false; float x = fabsf(dot(rel, v.r)), y = fabsf(dot(rel, v.u)); return x - rad * sqrtf(1 + v.tx * v.tx) < z * v.tx + .01f && y - rad * sqrtf(1 + v.ty * v.ty) < z * v.ty + .01f; }

static void drawFoe(const Foe& f, const vec3 cam) {   // the picture taken from the side you see him from, turned to face you
    if (f.fade > .97f) return; const bool msk = f.kind == 2; const float what = msk ? 2 + f.fade : 1; const ViewDesc& v = F.view[0]; int k = Game::poseOf(f, G.time); const SolPose& P = Game::shapeOf(f, G.time); static_assert(MSK_AROUND == SOL_AROUND && MSK_VIEWS == SOL_VIEWS, "the two sheets are laid out the same way"); vec3 feet = delta(f.pos, cam), mid = feet + turn(P.mid, f.yaw); float L = len(mid); if (L > tmax(F.scope ? 260.0f : 190.0f, F.fogStart + g_fogD * 2.5f) || L < .2f || !visible(mid, P.cover * .6f)) return;
    vec3 d = mid * (-1 / L); float el = pitchOf(d) * 180 / PI, az = wrapAngle(yawOf(d) - f.yaw); int j = ((int)floorf(az / (2 * PI) * SOL_AROUND + .5f) + SOL_AROUND) % SOL_AROUND, e = el < 12.5f ? 0 : el < 37.5f ? 1 : 2; if (el < 0 || el > 62) { float y = el < 0 ? 0.0f : .88f; vec3 h = norm(V(d.x, 0, d.z)); d = h * sqrtf(1 - y * y) + V(0, y, 0); }
    vec3 x = norm(cross(V(0, 1, 0), d)) * (P.cover * .5f), y = norm(cross(d, x)) * (P.cover * .5f); float bias = tmin(L * .4f, f.stance > 1.4f || f.dead ? 1.0f : .4f), s = 1 - bias / L; float pic = (float)(k * SOL_VIEWS + e * SOL_AROUND + j);   // pulled a little toward the eye, so the ground in front of him doesn't cut his boots off
    const float heat = f.dead ? clampf(1 - f.dieT / 90, .15f, 1) : 1; FxV q[4] = { { (mid - x - y) * s, 0, 1, pic, heat, what, 1, 0 }, { (mid + x - y) * s, 1, 1, pic, heat, what, 1, 0 }, { (mid + x + y) * s, 1, 0, pic, heat, what, 1, 0 }, { (mid - x + y) * s, 0, 0, pic, heat, what, 1, 0 } };   /* heat: only the thermo sniper sees it */ for (int i : { 0,1,2,0,2,3 }) F.bill[0].push_back(q[i]);
    if (P.lit && !f.dead && !msk) { vec3 ey = feet + turn(P.eye, f.yaw); float dd = len(ey), face = clampf((-dot(turn(P.look, f.yaw), ey) / dd - .1f) * 1.6f, 0, 1), px = dd * v.ty / (R.H * .5f), g = face * fogCpu(dd, FOG_EYES); if (g > .01f) { vec3 at = ey * (1 - tmin(.7f, dd * .5f) / dd); disc(at, tmax(.10f, px * 1.5f), V(1, .10f, .06f) * (g * .55f), 0); if (px > .035f) disc(at, px * .8f, V(1, .10f, .06f) * g, g); } } }   // the lamps in his mask burn through the fog a little further than he does

static void drawGunAt(int id, vec3 at, float yaw) {   // guns lying on their side
    static const int PART[W_N][2] = { { M_KNIFE, -1 }, { M_PISTOL, M_PSLIDE }, { M_REVOLVER, M_RCYL }, { M_SMG, M_SMAG }, { M_SNIPER, M_BOLT }, { M_LAUNCHER, -1 }, { M_RPG, -1 }, { M_RAIL, -1 }, { M_THERMO, M_BOLT } };
    Xf m; vec3 fw = dirFrom(yaw, 0); m.z = -fw; m.x = V(0, 1, 0); m.y = cross(m.z, m.x); m.t = at + V(0, .05f, 0); for (int k = 0; k < 2; k++) if (PART[id][k] >= 0) { Xf q = m; if (PART[id][k] == M_BOLT) q.t = mul(m, V(0, .036f, .058f)); if (PART[id][k] == M_RCYL) q.t = mul(m, V(0, .030f, -.036f)); F.inst[0][PART[id][k]].push_back(inst(q, V(1.5f, 1.5f, 1.5f), 30, 0)); } }
static void drawThing(int id, vec3 rel) {   // anything else stands there as its own picture out of the inventory, turned to face you
    const auto& I = ICONS[id]; const float S = .16f; vec3 d = norm(V(rel.x, 0, rel.z)), x = norm(cross(V(0, 1, 0), d)) * (I.w * S * -.5f), y = V(0, I.h * S, 0); if (F.view[0].r.x * x.x + F.view[0].r.z * x.z < 0) x = -x; const float u0 = I.x, v0 = I.y, u1 = u0 + I.w * 32, v1 = v0 + I.h * 32;
    FxV q[4] = { { rel - x, u0, v1, 0, 1, 1, 2, 0 }, { rel + x, u1, v1, 0, 1, 1, 2, 0 }, { rel + x + y, u1, v0, 0, 1, 1, 2, 0 }, { rel - x + y, u0, v0, 0, 1, 1, 2, 0 } }; for (int i : { 0,1,2,0,2,3 }) F.bill[0].push_back(q[i]); }
static void drawDrone(const Drone& d, vec3 cam) {
    vec3 rel = delta(d.pos, cam); float L = len(rel); if (!visible(rel, 1)) return; vec3 dir = d.mode == 1 ? delta(G.eye(), d.pos) : d.vel; float hs = sqrtf(d.vel.x * d.vel.x + d.vel.z * d.vel.z); Xf m = xfLook(d.pos, yawOf(dir), d.mode == 2 ? pitchOf(dir) : -clampf(hs * .03f, 0, .3f)); m.x = m.x * 1.6f; m.y = m.y * 1.6f; m.z = m.z * 1.6f; Inst i = inst(m, V(1, 1, 1), 30, 0); i.tint[3] = 1; F.inst[0][M_DRONE].push_back(i);
    for (int k = 0; k < 4; k++) { float a = (k & 1 ? -d.spin : d.spin) + k; Xf r = m; r.t = mul(m, V(k & 1 ? .2f : -.2f, .04f, k & 2 ? .2f : -.2f)); r.x = m.x * cosf(a) + m.z * sinf(a); r.z = m.z * cosf(a) - m.x * sinf(a); i = inst(r, V(1, 1, 1), 30, 0); i.tint[3] = 1; F.inst[0][M_ROTOR].push_back(i); }
    vec3 e = rel + (mul(m, V(0, .005f, -.16f)) - m.t); float g = fogCpu(L, FOG_EYES), on = d.mode ? (fmodf(d.t * 9, 1) < .5f ? 1.0f : .15f) : .6f, px = L * F.view[0].ty / (R.H * .5f); disc(e, tmax(.05f, px), V(1.6f, .2f, .1f) * (g * on), 0); disc(e, tmax(.45f, px * 4), V(.5f, .04f, .02f) * (g * on), 0); }

static bool ED_on() { return g_now != &g_play; }   // the editor's look at a zone
static void drawWorld() {
    Area& a = G.A(); const World& w = a.w; You& me = G.me; bool dark = a.dark(); const ThemeD& th = G.sky_(); g_fogD = dark ? 90.0f : fogDist(th, (float)a.size); F.air = th.fog; F.map = dark ? 9 : th.weather == WX_SNOW ? 1 : 0; F.sky = dark ? 0 : tmin(1.0f, G.sky * G.sky * (.6f + .4f * sinf(G.time * 47))); F.time = G.time; F.palette = 0; F.jitter = 1; F.fogStart = dark ? 0 : fogStart(th, (float)a.size); F.storm = 0; float post[8] = { 0, 0, 0, 1, 1, 0, 16, 0 }; memcpy(F.post, post, sizeof post); F.death = dark ? 0 : .5f;
    F.wind = floorf(th.wind * 20 + .5f) * 8 + clampf(th.windTo, 0, 2 * PI); if (!g_menu && !ED_on()) { F.zap = G.zap; F.hit = me.hurt; F.sick = me.sick; F.tvs = me.tv > 0 ? 1.0f : 0.0f; }   // lightning about to come down on you, and what being hit and nearly dead does to your eyes
    ViewDesc& v = F.view[0]; vec3 cam = G.eye(); cam.y += -fabsf(cosf(me.bobT)) * .035f * me.bobA + .03f * me.bobA; const bool thermo = me.w == W_THERMO && g_zoomF > .02f && !me.dead; float zoom = thermo ? 1 : lerpf(1, .22f, g_zoomF); v.ty = tanf(60 * PI / 360) * zoom; v.tx = v.ty * R.W / R.H; v.cam = cam; v.f = dirFrom(me.yaw, me.pitch); v.r = V(cosf(me.yaw), 0, sinf(me.yaw)); v.u = cross(v.r, v.f); if (me.dead) { float q = tmin(1.0f, me.deadT * 1.6f) * .5f; v.r = rotAxis(v.r, v.f, q); v.u = rotAxis(v.u, v.f, q); } float far_ = dark ? 90.0f : F.fogStart + g_fogD * 2.54f; v.zn = .06f; v.zf = tmax(420.0f, far_ * 2); v.thermal = false; F.view[1] = v;
    if (thermo && g_zoomF > .4f) {   // the thermo sniper keeps your eyes open: the heat is a second picture in its glass, from the same spot (../multiplayer64)
        ViewDesc& q = F.view[1]; F.scope = true; F.scopeX = R.W * .5f; F.scopeY = R.H * .5f; q.tx = q.ty = R.SR * v.ty / (R.H * .5f) / 4.5f; q.zn = .25f; q.zf = 400; q.thermal = true; F.snow = (1 - g_zoomF) * 1.5f; far_ = tmax(far_, tmin(260.0f, WORLD * .5f)); }
    for (const Prop& p : w.props) { vec3 rel = delta(p.pos, cam); if (dot(rel, rel) > (far_ + p.bound) * (far_ + p.bound) || !visible(rel + V(0, p.bound * .4f, 0), p.bound * 1.3f)) continue; Xf m = xfLook(p.pos, p.yaw, 0); if (p.tilt != 0) { m.y = rotAxis(m.y, m.x, p.tilt); m.z = rotAxis(m.z, m.x, p.tilt); }
        if (p.mesh == M_BLOCK) { m.x = m.x * p.half.x; m.y = m.y * (p.half.y * 2); m.z = m.z * p.half.z; F.inst[0][M_BLOCK].push_back(inst(m, V(1, 1, 1), 8, -1)); continue; }
        m.x = m.x * p.scale; m.y = m.y * p.scale; m.z = m.z * p.scale; bool reeds = p.mesh == M_REEDS0 || p.mesh == M_REEDS1; F.inst[0][p.mesh].push_back(inst(m, V(1, 1, 1), p.mesh == M_WALL || p.mesh == M_TRUCK ? 9.0f : 7.0f, reeds ? 1.0f : p.mesh == M_CRATE && dark ? -2.0f : 0)); }
    for (const Wire& q : w.wires) { vec3 rel = delta(q.a, cam); if (dot(rel, rel) > far_ * far_ || !visible(rel, 4)) continue; vec3 d = delta(q.b, q.a); Xf m = { norm(cross(V(0, 1, 0), d)), V(0, 1, 0), -d, q.a }; F.inst[0][M_WIRE].push_back(inst(m, V(1, 1, 1), 30, 0)); }
    for (const Deco& q : a.deco) { vec3 rel = delta(q.pos, cam); if (dot(rel, rel) > far_ * far_ || !visible(rel, 3)) continue; Xf m = { V(q.half.x, 0, 0), V(0, q.half.y * 2, 0), V(0, 0, q.half.z), q.pos }; F.inst[0][M_BLOCK].push_back(inst(m, q.tint * (dark ? 1.25f : 1.0f), 14, 0)); }
    for (const Foe& f : a.foes) if (f.dead && !f.loot.in.empty() && f.loot.in[0].s.gun()) { vec3 rel = delta(f.gunAt, cam); if (len(rel) < 50 && visible(rel, 1.2f)) drawGunAt(f.loot.in[0].s.id, f.gunAt, f.gunYaw); }
    for (const Drone& d : G.drones) drawDrone(d, cam);
    for (const Item& it : a.items) { if (it.taken) continue; vec3 rel = delta(it.pos, cam); float d = len(rel); if (d > 70 || !visible(rel, 1.2f)) continue; if (d > 1) disc((rel + V(0, .12f, 0)) * (1 - .5f / d), it.s.gun() ? .40f : .26f, (ITEM[it.s.id].heal ? V(.5f, .06f, .05f) : it.s.gun() ? V(.42f, .32f, .12f) : V(.20f, .18f, .12f)) * (fogCpu(d, 1) * (.30f + .08f * sinf(G.time * 3))), 0);
        if (it.s.gun()) drawGunAt(it.s.id, it.pos, it.yaw); else drawThing(it.s.id, rel); }
    for (const Shot& s : G.shots) { Xf m = xfLook(s.pos, yawOf(s.vel), pitchOf(s.vel)); F.inst[0][s.kind ? M_ROCKET : M_GREN].push_back(inst(m, V(1.2f, 1.2f, 1.2f), 30, 0)); vec3 rel = delta(s.pos, cam); if (s.kind) disc(rel - norm(s.vel) * .3f, .35f, V(1.3f, .7f, .25f) * fogCpu(len(rel), 1.3f), 0); }
    // people: shadows from the lamps inside, sprites everywhere
    int men = 0; for (const Foe& f : a.foes) { drawFoe(f, cam); if (f.kind == 2 && f.mode == MM_PHASE && !f.dead) for (int i = 1; i < 4; i++) { Foe g = f; float q = f.mt / PHASE_T - i * .2f; if (q < 0) break; q = q * q * (3 - 2 * q); g.pos = canon(f.from + delta(f.dest, f.from) * q); g.fade = .55f + i * .13f; drawFoe(g, cam); }   /* a phase leaves him standing in the air behind himself */ if (dark && !f.dead && f.fade < .5f && men < 8) { vec3 rel = delta(f.pos, cam); if (dot(rel, rel) < 22 * 22) { F.men[men][0] = rel.x; F.men[men][1] = rel.y; F.men[men][2] = rel.z; F.men[men][3] = lerpf(1.75f, .45f, clampf(f.stance * .5f, 0, 1)); men++; } } }
    // lights: whatever just went off, then the nearest lamps
    for (size_t i = G.flashes.size(); i-- > 0 && F.lights[0].size() < 3;) { const Flash& q = G.flashes[i]; float k = flashK(q.t) * q.size; if (k < .02f) continue; vec3 rel = delta(q.pos, cam); if (len(rel) < 80) F.lights[0].push_back({ rel, dark ? 34.0f : 13.0f + q.size * 6, q.col * (k * (dark ? 1.0f : .8f)) }); if (q.size > 0 && q.t < .05f && len(rel) > 1.2f) { disc(rel, .28f + q.size * .22f, q.col * fogCpu(len(rel), 1.5f), 0); } }
    std::vector<std::pair<float, int>> near_; for (size_t i = 0; i < a.lamps.size(); i++) near_.push_back({ len(delta(a.lamps[i].pos, cam)), (int)i }); std::sort(near_.begin(), near_.end());
    for (size_t i = 0; i < near_.size(); i++) { const Lamp& q = a.lamps[near_[i].second]; vec3 rel = delta(q.pos, cam); float d = near_[i].first, k = 1; if (q.flicker) { float n = sinf(G.time * 31 + i) * sinf(G.time * 7.3f) + sinf(G.time * 2.1f); k = n > .9f ? .25f : 1; } if (d < (dark ? 40.0f : 70.0f) && F.lights[0].size() < (dark ? 8u : 6u)) F.lights[0].push_back({ rel, q.radius, q.col * (k * (dark ? 1.3f : .55f)) }); float g = fogCpu(d, dark ? 1.0f : 1.75f) * k;
        if (dark) { vec3 c = rel + V(0, .23f, 0), x = V(.42f, 0, 0), z = V(0, 0, .10f); quad(F.fx[0], c - x - z, c + x - z, c + x + z, c - x + z, 2, q.col * (1.2f * k), 1); disc(rel + V(0, .15f, 0), .8f, q.col * (.16f * g), 0); }
        else if (g > .004f) { float px = d * v.ty / (R.H * .5f); disc(rel, tmax(.13f, px * 1.2f), q.col * (1.3f * g), g); disc(rel, tmax(.8f, px * 4), q.col * (.28f * g), 0); } }   // the lamps over the doors: how you find one in the fog
    for (const Tracer& q : G.tracers) { vec3 r0 = delta(q.a, cam), r1 = r0 + (q.b - q.a); float k = 1 - q.t / q.life; const int N = 6; for (int i = 0; i < N; i++) { vec3 p0 = mix(r0, r1, i / (float)N), p1 = mix(r0, r1, (i + 1) / (float)N); if (dot(p0, v.f) < .1f && dot(p1, v.f) < .1f) continue; float d0 = len(p0), d1 = len(p1), h = v.ty / (R.H * .5f) * .6f; streak(p0, p1, tmax(q.w, d0 * h), tmax(q.w, d1 * h), q.col * (k * fogCpu(d0, 1.3f)), q.col * (k * fogCpu(d1, 1.3f))); } }
    vec3 amb = V(1, 1, 1); for (const Puff& p : G.puffs) { vec3 rel = delta(p.pos, cam); float d = len(rel), t = p.t / p.life; if (d < .2f) continue; float e = (1 - t) * fogCpu(d, 1.2f), al = p.al * e; disc(rel, lerpf(p.r0, p.r1, t), p.al > 0 ? p.col * al : p.col * e, al); } (void)amb;
    for (const Strike& s : G.strikes) {   // lightning: multiplayer64's fork, and the ground lit up under it
        vec3 rel = delta(s.pos, cam); float dd = len(rel); if (s.t < 0) { if (dd < 60 && F.lights[0].size() < 8) F.lights[0].push_back({ rel + V(0, .4f, 0), STRIKE_R * 1.5f, V(.25f, .3f, .7f) * ((.3f + .7f * (rnd() < .5f ? 1.0f : .2f)) * (1 + s.t / STRIKE_WARN) * .8f + .1f) }); continue; } if (s.t > .4f) continue;
        float fl = s.t < .07f || (s.t > .12f && s.t < .17f) || (s.t > .25f && s.t < .29f) ? 1.0f : .25f, e = fogCpu(dd, 5) * fl; u32 q = s.seed; vec3 prev = rel; if (F.lights[0].size() < 8) F.lights[0].push_back({ rel + V(0, 3, 0), 55, V(1.1f, 1.15f, 1.5f) * fl });
        for (int k = 1; k <= 18; k++) { float w = 7 * tmin(1.0f, k * .3f); vec3 p = rel + V((rnd01(q) - .5f) * w, k * 13.0f, (rnd01(q) - .5f) * w); float px = len(p) * v.ty / (R.H * .5f); streak(prev, p, tmax(.08f, px * 1.2f), tmax(.08f, px * 1.2f), V(2.2f, 2.3f, 3) * e, V(2.2f, 2.3f, 3) * e); streak(prev, p, tmax(.9f, px * 5), tmax(.9f, px * 5), V(.25f, .27f, .45f) * e, V(.25f, .27f, .45f) * e); if (rnd01(q) < .3f) { vec3 br = p + V((rnd01(q) - .5f) * 12, -rnd01(q) * 10, (rnd01(q) - .5f) * 12); streak(p, br, tmax(.05f, px), .02f, V(1.2f, 1.3f, 1.8f) * e, V(0, 0, 0)); } prev = p; } }
    float day = clampf(.12f + .88f * dot(F.air, V(.2126f, .7152f, .0722f)) / .456f, .12f, 1.5f);
    if (!dark && th.weather == WX_SNOW) for (int k = 0; k < (int)(1100 * th.amount); k++) {   // flakes: the same trick as the rain below, only slow
        const float P = 34, Hh = 14; u32 h = hash2(k, 7, 99), h2 = hash2(k, 13, 5); float sp = 1.1f + (h2 >> 16 & 255) / 255.0f * .9f, bx = (h & 0xffff) / 65535.0f * P + G.time * th.wind * 1.6f * sinf(th.windTo) + sinf(G.time * .9f + k) * .5f, bz = (h >> 16) / 65535.0f * P - G.time * th.wind * 1.6f * cosf(th.windTo) + cosf(G.time * .7f + k * 2.1f) * .5f, ph = (h2 & 0xffff) / 65535.0f; vec3 r = V(fmodf(fmodf(bx - cam.x, P) + P, P) - P * .5f, fmodf(fmodf(ph * Hh - G.time * sp - cam.y, Hh) + Hh, Hh) - Hh * .5f, fmodf(fmodf(bz - cam.z, P) + P, P) - P * .5f);
        float d = len(r); if (d < .4f) continue; float px = d * v.ty / (R.H * .5f), e = fogCpu(d, 1.4f) * smooth(P * .5f, P * .35f, d); disc(r, tmax(.034f, px * 1.5f), V(.85f, .87f, .90f) * (e * tmin(1.0f, day)), e * .9f); }
    const vec3 stones = Game::falling(th, 22); if (!dark && th.hail > 0) for (int k = 0; k < (int)(150 * th.hail); k++) {   // rock hail: real stones, placed like the drops below
        const float P = 44, Hh = 22; u32 h = hash2(k, 17, 41), h2 = hash2(k, 23, 8); double tt = G.time; auto loop = [](double a, double n) { return (float)(a - n * floor(a / n)); }; vec3 r = V(loop((h & 0xffff) / 65535.0 * P + tt * stones.x - cam.x, P) - P * .5f, loop((h2 & 0xffff) / 65535.0 * Hh + tt * stones.y - cam.y, Hh) - Hh * .5f, loop((h >> 16) / 65535.0 * P + tt * stones.z - cam.z, P) - P * .5f); if (len(r) < .9f || !visible(r, .3f)) continue;
        float sp = G.time * (5 + (h2 >> 16 & 7)), sz = .035f + (h2 >> 20 & 255) / 255.0f * .055f; Xf m = xfLook(canon(cam + r), sp, sp * .7f); m.x = m.x * sz; m.y = m.y * sz; m.z = m.z * sz; F.inst[0][k & 1 ? M_ROCK0 : M_ROCK1].push_back(inst(m, V(.75f, .72f, .68f), 7, 0)); }
    const vec3 fall = Game::falling(th, 15), trail = (fall - me.vel) * -.037f;   // how every drop flies, and the streak it leaves: straight back along the way it came, seen by somebody who is moving too
    if (!dark && th.weather == WX_RAIN) for (int k = 0; k < (int)(700 * th.amount); k++) {   // rain. Nothing is stored; every drop is a hash of its slot and the clock
        const float P = 40, Hh = 14; u32 h = hash2(k, 7, 99), h2 = hash2(k, 13, 5); double tt = G.time; auto loop = [](double a, double n) { return (float)(a - n * floor(a / n)); }; float x = loop((h & 0xffff) / 65535.0 * P + tt * fall.x - cam.x, P) - P * .5f, z = loop((h >> 16) / 65535.0 * P + tt * fall.z - cam.z, P) - P * .5f, y = loop((h2 & 0xffff) / 65535.0 * Hh + tt * fall.y - cam.y, Hh) - Hh * .5f;
        vec3 r = V(x, y, z); float d = len(r); if (d < .5f) continue; vec3 mid = r + trail * .5f; if (dot(mid, v.f) < -.5f) continue; float px = d * v.ty / (R.H * .5f), e = fogCpu(d, 1.4f) * smooth(.5f, 1.2f, d); vec3 c = V(.10f, .105f, .115f) * (e * day) + V(.4f, .4f, .5f) * (e * F.sky); streak(r, r + trail, tmax(.006f, px * .5f), tmax(.006f, px * .5f), c, c * .35f); }
    if (F.scope) { for (int m = 0; m < M_COUNT; m++) F.inst[1][m] = F.inst[0][m]; F.bill[1] = F.bill[0]; F.lights[1] = F.lights[0]; }
}
static void drawGun() {   // gg3d22d baked these on a 480x270 screen; here they stand on the bottom middle of whatever the picture is, pixel for pixel
    You& me = G.me; int g = me.w, clip = 0, fr = 0; if (g < 0 && g_shotGun < 0) return; const GunSprite& S = GUN_SPR[tmax(0, g)];
    if (g_shotGun >= 0) { g = g_shotGun; clip = g_shotClip; fr = g_shotFrame; } else if (me.dead || g_zoomF > .4f) return;
    else if (me.clip == 2 && me.reload > 0) { clip = 2; fr = (int)((1 - me.reload / WPN[g].reload) * S.clip[2].frames); }
    else if (me.clip == 1) { static const float T4[4] = { .045f, .09f, .15f, .22f }; float t = me.animT; if (g == W_KNIFE) fr = (int)(t / .055f); else { while (fr < 4 && t > T4[fr]) fr++; if (fr == 4 && sniper(g) && G.mag()) fr = t < .34f ? 99 : 4 + (int)((t - .34f) / .07f); } if (fr == 99) { fr = 0; clip = 0; } else if (fr < S.clip[1].frames && (!sniper(g) || fr < 4 || G.mag())) clip = 1; else fr = 0; }
    const GunSprite& Q = GUN_SPR[g]; const GunAnim& A = Q.clip[clip]; fr = (int)clampf((float)fr, 0, A.frames - 1.0f); u32 at = g_gunAt[g]; for (int k = 0; k < clip; k++) at += Q.clip[k].frames * Q.clip[k].w * Q.clip[k].h; at += fr * A.w * A.h;
    float ox = 0, oy = 0; if (g_shotGun < 0) { ox = floorf(sinf(me.bobT) * 7 * me.bobA + .5f); oy = floorf((1 - fabsf(cosf(me.bobT))) * 5 * me.bobA + (1 - me.draw) * (1 - me.draw) * 130 + me.low * 3 + clampf(-me.vel.y, -3, 5) * (me.grounded ? 0 : 1) + .5f); }
    float x0 = (float)(R.W / 2 - 240 + A.x) + ox, y0 = (float)(R.H - 270 + A.y) + oy, x1 = A.x + A.w >= 479 ? tmax((float)R.W, x0 + A.w) : x0 + A.w, y1 = tmax((float)R.H, y0 + A.h); auto P = [&](float x, float y) { FxV q = { V(x / R.W * 2 - 1, y / R.H * 2 - 1, 0), x - x0, y - y0, (float)at, (float)A.w, (float)A.h, clip == 1 && fr == 0 && g != W_KNIFE ? 1.0f : 0.0f, (float)(g + 1) }; return q; };
    FxV q[4] = { P(x0, y0), P(x1, y0), P(x1, y1), P(x0, y1) }; for (int i : { 0,1,2,0,2,3 }) F.gun.push_back(q[i]); }

// ------------------------------------------------------------------ on top of the picture
static const Col WHITE = { .92f, .92f, .90f, 1 };
static void drawHud() {
    Ui u = { &F.ui, R.W, R.H }; float W = (float)R.W, H = (float)R.H; You& me = G.me; float cx = floorf(W * .5f), cy = floorf(H * .5f);
    if (F.scope) { float q = (float)R.SR * .92f; Col c = C(.62f, .95f, .90f, .85f); u.rect(cx - q, cy, q - 5, 1, fade(c, .6f)); u.rect(cx + 6, cy, q - 6, 1, fade(c, .6f)); u.rect(cx, cy - q, 1, q - 5, fade(c, .35f)); u.rect(cx, cy, 1, 1, c); }
    else if (g_zoomF > .4f && me.w != W_THERMO) { float r = H * .44f; for (float y = 0; y < H; y += 1) { float d = y - cy, hw = fabsf(d) < r ? sqrtf(r * r - d * d) : 0; u.rect(0, y, floorf(cx - hw), 1, C(0, 0, 0)); u.rect(ceilf(cx + hw), y, W, 1, C(0, 0, 0)); } u.rect(cx - r, cy, r * 2, 1, C(0, 0, 0, .8f)); u.rect(cx, cy - r, 1, r * 2, C(0, 0, 0, .8f)); u.rect(cx, cy, 1, 1, LAMP); }
    else if (!me.dead) u.rect(cx, cy, 1, 1, fade(WHITE, .8f));
    if (me.dead) { if (me.deadT > .8f) { u.textf(cx, cy - 16, LAMP, 2, 1, "YOU DIED"); if (me.deadT > 1.2f) { u.textf(cx, cy + 14, WHITE, 1, 1, "click to try again from the checkpoint"); u.textf(cx, cy + 28, fade(WHITE, .6f), 1, 1, "what you found since then is gone"); } } return; }
    u.textf(10, H - 19, me.hp > 30 ? WHITE : LAMP, 1, 0, "%d", (int)ceilf(me.hp)); u.rect(36, H - 16, 60, 4, C(0, 0, 0, .55f)); u.rect(36, H - 16, floorf(60 * me.hp / 100), 4, me.hp > 30 ? WHITE : LAMP);
    if (me.w >= 0) { const WpnDef& d = WPN[me.w]; if (d.mag) { u.textf(W - 10, H - 19, G.mag() ? WHITE : LAMP, 1, 2, "%d / %d", G.mag(), G.spare()); } u.textf(W - 10, H - (d.mag ? 33 : 19), fade(WHITE, .6f), 1, 2, "%s", d.name); }
    if (G.msgT > 0) u.textf(cx, H - 44, fade(WHITE, tmin(1.0f, G.msgT)), 1, 1, "%s", G.msg); int i = -1, k = G.trans ? 0 : G.closest(i); if (k == NEAR_DOOR) u.textf(cx, cy + 40, WHITE, 1, 1, "E   %s", G.A().doors[i].what); if (k == NEAR_BODY) u.textf(cx, cy + 40, WHITE, 1, 1, "E   search the body");
    if (k == NEAR_ITEM) { const Stack& s = G.A().items[i].s; if (s.n > 1) u.textf(cx, cy + 40, WHITE, 1, 1, "E   take %s x%d", ITEM[s.id].name, s.n); else u.textf(cx, cy + 40, WHITE, 1, 1, "E   take %s", ITEM[s.id].name); }
}
static void drawDoor() {   // ../mindfuck-sp's way through a door: every other line drops from the top, the ones between rise from the bottom
    Ui u = { &F.ui, R.W, R.H }; int Hn = R.H, rows = (int)ceilf(clampf(G.fade, 0, 1) * Hn); if (rows > 0) for (int y = 0; y < Hn; y++) if ((y & 1) ? y >= Hn - rows : y < rows) u.rect(0, (float)y, (float)R.W, 1, C(0, 0, 0, 1)); }
static void openEditor();
static void menu() {
    Ui u = { &F.ui, R.W, R.H }; float W = (float)R.W, H = (float)R.H, x = floorf(W * .09f), y = floorf(H * .20f); static int sel = 0; u.rect(0, 0, W, H, C(0, 0, 0, .55f)); u.text(x, y, "AND NOTHING REMAINED", WHITE, 2); y += 40; float mx = (float)g_cursor.x / R.scale, my = (float)g_cursor.y / R.scale; static POINT last; bool moved = last.x != g_cursor.x || last.y != g_cursor.y; last = g_cursor;
    enum { PLAY, NEW, EDIT, SENS, VOL, FULL, SYNC, QUIT, N }; bool click = false; for (int i = 0; i < N; i++) { if (i == NEW && !g_started) continue; char b[80]; if (i == PLAY) snprintf(b, 80, "%s", g_started ? "continue" : "start"); if (i == NEW) snprintf(b, 80, "start over"); if (i == EDIT) snprintf(b, 80, "world editor"); if (i == SENS) snprintf(b, 80, "mouse speed   < %.2f >", cfg.sens); if (i == VOL) snprintf(b, 80, "volume   < %d >", cfg.volume); if (i == FULL) snprintf(b, 80, "fullscreen   %s", cfg.fullscreen ? "on" : "off"); if (i == SYNC) snprintf(b, 80, "vsync   %s", cfg.vsync ? "on" : "off"); if (i == QUIT) snprintf(b, 80, "quit");
        if (mx > x - 6 && mx < x + 190 && my > y - 4 && my < y + 12) { if (moved) sel = i; if (g_hit[VK_LBUTTON]) { sel = i; click = true; } } u.text(x, y, b, i == sel ? WHITE : fade(WHITE, .5f), 1); if (i == sel) u.rect(x - 8, y + 3, 3, 3, LAMP); y += 15; }
    static const char* HELP[3] = { "wasd move   space jump   ctrl crouch   r reload", "1-4 or wheel weapons   right mouse scope   h heal", "tab inventory   e take, search, doors   esc menu" }; for (int i = 0; i < 3; i++) u.text(x, H - 52 + i * 14, HELP[i], fade(WHITE, .45f), 1);
    if (g_hit[VK_UP] || g_hit['W']) do sel = (sel + N - 1) % N; while (sel == NEW && !g_started); if (g_hit[VK_DOWN] || g_hit['S']) do sel = (sel + 1) % N; while (sel == NEW && !g_started); int d = (g_hit[VK_RIGHT] || g_hit['D']) - (g_hit[VK_LEFT] || g_hit['A']) + (g_wheel > 0) - (g_wheel < 0); bool ok = click || g_hit[VK_RETURN]; if (click && (sel == SENS || sel == VOL)) d = mx < x + (sel == SENS ? 100 : 72) ? -1 : 1;
    if (sel == SENS && d) { cfg.sens = clampf(cfg.sens + d * .05f, .05f, 10); saveCfg(); } if (sel == VOL && d) { cfg.volume = (int)clampf(cfg.volume + d * 5.0f, 0, 100); AU.volume = cfg.volume / 100.0f; saveCfg(); } if (ok && sel == FULL) { cfg.fullscreen ^= 1; setFullscreen(cfg.fullscreen != 0); saveCfg(); } if (ok && sel == SYNC) { cfg.vsync ^= 1; R.vsync = cfg.vsync != 0; saveCfg(); } if (ok && sel == QUIT) g_quit = true;
    if (ok && sel == EDIT) { openEditor(); return; }
    if (ok && (sel == PLAY || sel == NEW)) { if (sel == NEW) G.newGame(g_world); g_trying = false; g_started = true; g_menu = false; memset(g_hit, 0, sizeof g_hit); g_key[VK_LBUTTON] = false; } }

#include "inventory.h"
#include "editor.h"
#include "selftest.h"

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    char dir[MAX_PATH]; GetModuleFileNameA(0, dir, MAX_PATH); char* s = strrchr(dir, '\\'); if (s) s[1] = 0; char word[64] = "", logn[64] = "and-nothing-remained.log"; const char* t = strstr(cmd, "--test "); if (t) { sscanf(t + 7, "%63s", word); g_hidden = true; } t = strstr(cmd, "--log "); if (t) sscanf(t + 6, "%63s", logn);
    char p[MAX_PATH]; snprintf(p, MAX_PATH, "%s%s", dir, logn); g_log = fopen(p, "w"); snprintf(g_cfg, MAX_PATH, "%sand-nothing-remained.cfg", dir); if (!g_hidden) loadCfg();
    typedef BOOL(WINAPI* DpiFn)(HANDLE); DpiFn dpi = (DpiFn)(void*)GetProcAddress(GetModuleHandleA("user32.dll"), "SetProcessDpiAwarenessContext"); if (dpi) dpi((HANDLE)-4); timeBeginPeriod(1);
    WNDCLASSEXA wc = { sizeof wc }; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.hIcon = LoadIcon(0, IDI_APPLICATION); wc.lpszClassName = "andnothingremained"; RegisterClassExA(&wc); RECT r = { 0, 0, g_hidden ? 960 : 1280, g_hidden ? 540 : 720 }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    g_wnd = CreateWindowExA(0, wc.lpszClassName, "and nothing remained", WS_OVERLAPPEDWINDOW, 80, 60, r.right - r.left, r.bottom - r.top, 0, 0, hi, 0); if (!g_wnd) fatal("Could not create a window"); RAWINPUTDEVICE rd = { 1, 2, 0, g_wnd }; if (!g_hidden) { RegisterRawInputDevices(&rd, 1, sizeof rd); ShowWindow(g_wnd, SW_SHOW); if (cfg.fullscreen) setFullscreen(true); }
    loadPixFont(12); loadSprites(); R.spriteData = g_spr.data(); R.spriteN = g_spr.size() * 4; R.init(g_wnd, hi, g_hidden, g_hidden ? false : cfg.vsync != 0, 270); std::vector<u32>().swap(g_spr); if (!g_hidden) AU.init(cfg.volume / 100.0f); else { AU.ok = false; AU.volume = 0; } setWorldSize(256); G.au = &AU; g_dir = dir;
    { std::string all; if (g_hidden || !readFile(g_dir + "world.txt", all)) g_world = defaultWorld(); else if (!readWorld(fromUtf8(all), g_world)) { LOG("world.txt can't be read, kept as world_broken.txt"); writeFile(g_dir + "world_broken.txt", all); g_world = defaultWorld(); } }   // self-tests never see or touch the real one
    G.newGame(g_world); if (g_hidden) { int bad = selftest(word); LOG("TEST %s: %d problems, %d validation errors", word, bad, g_validationErrors); R.shutdown(); if (g_log) fclose(g_log); return 0; }
    LARGE_INTEGER fq, t0, t1; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&t0);
    while (!g_quit) {
        memset(g_hit, 0, sizeof g_hit); g_type.clear(); g_wheel = 0; g_mx = g_my = 0; MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { if (m.message == WM_QUIT) g_quit = true; TranslateMessage(&m); DispatchMessageA(&m); } checkFocus();
        if (g_resized) { g_resized = false; R.dirty = true; } QueryPerformanceCounter(&t1); float dt = clampf((float)((double)(t1.QuadPart - t0.QuadPart) / fq.QuadPart), .0001f, .05f); t0 = t1; if (g_hit[VK_F11]) { cfg.fullscreen ^= 1; setFullscreen(cfg.fullscreen != 0); saveCfg(); }
        if (ED.on) { capture(false); ED.frame(dt); continue; } if (g_trying && !g_menu && !G.bagOpen && g_hit[VK_ESCAPE]) { openEditor(); continue; }   // Esc goes back to the editor from trying a zone out
        if (!g_menu && G.bagOpen && (g_hit[VK_ESCAPE] || g_hit[VK_TAB] || g_hit['I'])) { G.closeBag(); g_hit[VK_ESCAPE] = g_hit[VK_TAB] = g_hit['I'] = false; }
        if (!g_menu && (g_hit[VK_ESCAPE] || !g_focus)) { g_menu = true; g_hit[VK_ESCAPE] = false; } else if (g_menu && g_started && g_hit[VK_ESCAPE]) g_menu = false; if (!g_menu && !G.bagOpen && (g_hit[VK_TAB] || g_hit['I'])) G.openBag(-1); capture(!g_menu && !G.bagOpen && g_focus);
        Input in = {}; in.pick = -1; if (!g_menu && !G.trans && G.bagOpen) { in.fwd = (float)(g_key['W'] - g_key['S']); in.side = (float)(g_key['D'] - g_key['A']); in.crouch = g_key[VK_CONTROL] || g_key['C']; in.jump = g_hit[VK_SPACE]; in.heal = g_hit['H']; }   // the game goes on while you dig through your things
        else if (!g_menu && !G.trans) {
            float k = .0011f * cfg.sens * lerpf(1, .28f, g_zoomF); in.heal = g_hit['H']; if (!G.me.dead) { G.me.yaw = wrapAngle(G.me.yaw + g_mx * k); G.me.pitch = clampf(G.me.pitch - g_my * k, -1.5f, 1.5f); } in.fwd = (float)(g_key['W'] - g_key['S']); in.side = (float)(g_key['D'] - g_key['A']); in.jump = g_hit[VK_SPACE]; in.crouch = g_key[VK_CONTROL] || g_key['C']; in.fire = g_key[VK_LBUTTON]; in.fireHit = g_hit[VK_LBUTTON]; in.zoom = g_key[VK_RBUTTON]; in.reload = g_hit['R']; in.use = g_hit['E']; in.wheel = g_wheel; for (int i = 0; i < HANDS_N; i++) if (g_hit['1' + i]) in.pick = i; }
        if (!g_menu) G.update(dt, in); if (G.worldChanged) { G.worldChanged = false; R.setWorld(G.A().w); } if (!G.trans && !g_menu) g_zoomF = G.trans ? 0 : approach(g_zoomF, G.me.zoom ? 1.0f : 0.0f, dt * 7); if (G.trans == 2) g_zoomF = 0;
        AU.rain = G.A().dark() || G.sky_().weather != WX_RAIN ? 0.0f : tmin(2.2f, G.sky_().amount); AU.windK = G.A().dark() ? .2f : G.sky_().wind;
        AU.statik = g_menu || G.trans ? 0.0f : G.statik; AU.breath = g_menu || G.trans || G.me.dead ? 0.0f : G.me.sick * 1.2f;
        F.clear(); drawWorld(); drawGun(); if (g_menu) menu(); else if (G.bagOpen) INV.frame(dt); else drawHud(); drawDoor(); R.draw(F);
    }
    if (ED.on) ED.commit(); capture(false); saveCfg(); AU.shutdown(); R.shutdown(); if (g_log) fclose(g_log); return 0;
}
