// CARLAND - an endless procedural driving game. Raw Win32 + Vulkan + waveOut, no libraries.
// The world is a pure function of its seed: drive anywhere, and anything you leave comes back exactly as it was.
// You earn money from races, speed traps, discoveries and skill chains, and spend it on cars and upgrades.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <stdio.h>
static FILE* g_log; static HWND g_wnd;
#include "game.h"

void logf_(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); if (g_log) { fprintf(g_log, "%s\n", b); fflush(g_log); } }
void fatal(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); LOG("FATAL: %s", b); if (!g_quiet) MessageBoxA(g_wnd, b, "CARLAND", MB_ICONERROR | MB_OK); ExitProcess(1); }

// ------------------------------------------------------------------ window
static void clearInput() { memset(g_key, 0, sizeof g_key); g_mb[0] = g_mb[1] = false; }
static LRESULT CALLBACK wndProc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    switch (m) {
    case WM_CLOSE: g_quit = true; return 0;
    case WM_SIZE: g_resized = true; return 0;
    case WM_SETFOCUS: g_focus = true; return 0;
    case WM_KILLFOCUS: g_focus = false; clearInput(); return 0;
    case WM_ERASEBKGND: return 1;
    case WM_SYSCOMMAND: if ((wp & 0xfff0) == SC_KEYMENU || (wp & 0xfff0) == SC_SCREENSAVE) return 0; break;
    case WM_KEYDOWN: case WM_SYSKEYDOWN: { if (m == WM_SYSKEYDOWN && wp == VK_F4) { g_quit = true; return 0; } int k = (int)wp & 255; if (!(lp & (1 << 30))) g_hit[k] = true; g_key[k] = true;
        if (m == WM_SYSKEYDOWN && wp == VK_RETURN) { g_hit[VK_RETURN] = false; if (!(lp & (1 << 30))) g_hit[VK_F11] = true; } return 0; }
    case WM_KEYUP: case WM_SYSKEYUP: g_key[wp & 255] = false; return 0;
    case WM_LBUTTONDOWN: g_mb[0] = g_mbHit[0] = true; SetCapture(w); return 0; case WM_LBUTTONUP: g_mb[0] = false; ReleaseCapture(); return 0;
    case WM_RBUTTONDOWN: g_mb[1] = g_mbHit[1] = true; return 0; case WM_RBUTTONUP: g_mb[1] = false; return 0;
    case WM_MOUSEWHEEL: g_wheel += GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA; return 0;
    case WM_MOUSEMOVE: { POINT p = { (short)LOWORD(lp), (short)HIWORD(lp) }; if (p.x != g_cursor.x || p.y != g_cursor.y) g_cursorMoved = true; g_cursor = p; return 0; }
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

// ------------------------------------------------------------------ gamepad (XInput, loaded at run time)
struct XGamepad { WORD wButtons; BYTE bLeftTrigger, bRightTrigger; SHORT sThumbLX, sThumbLY, sThumbRX, sThumbRY; };
struct XState { DWORD dwPacketNumber; XGamepad Gamepad; };
typedef DWORD(WINAPI* XGetStateFn)(DWORD, XState*);
static XGetStateFn g_xget; static float g_padRetry;
enum { PAD_UP = 0x1, PAD_DOWN = 0x2, PAD_LEFT = 0x4, PAD_RIGHT = 0x8, PAD_START = 0x10, PAD_BACK = 0x20, PAD_LB = 0x100, PAD_RB = 0x200, PAD_A = 0x1000, PAD_B = 0x2000, PAD_X = 0x4000, PAD_Y = 0x8000 };
static void padInit() { const char* n[3] = { "xinput1_4.dll", "xinput1_3.dll", "xinput9_1_0.dll" }; for (int i = 0; i < 3 && !g_xget; i++) { HMODULE h = LoadLibraryA(n[i]); if (h) g_xget = (XGetStateFn)(void*)GetProcAddress(h, "XInputGetState"); } }
static void padPoll(float dt) {
    g_pad.prev = g_pad.btn; g_stickDir = 0;
    if (!g_xget) return;
    if (!g_pad.ok) { g_padRetry -= dt; if (g_padRetry > 0) return; g_padRetry = 1.5f; }   // a missing pad is slow to ask about
    XState s; if (g_xget(0, &s) != 0) { g_pad.ok = false; g_pad.btn = g_pad.prev = 0; g_pad.lx = g_pad.ly = g_pad.lt = g_pad.rt = 0; return; }
    if (!g_pad.ok) g_pad.prev = s.Gamepad.wButtons; g_pad.ok = true; g_pad.btn = s.Gamepad.wButtons;
    auto ax = [](SHORT v) { float f = v / 32767.0f, dz = 0.22f; return fabsf(f) < dz ? 0.0f : (f - (f > 0 ? dz : -dz)) / (1 - dz); };
    g_pad.lx = clampf(ax(s.Gamepad.sThumbLX), -1, 1); g_pad.ly = clampf(ax(s.Gamepad.sThumbLY), -1, 1); g_pad.lt = s.Gamepad.bLeftTrigger / 255.0f; g_pad.rt = s.Gamepad.bRightTrigger / 255.0f;
    int dir = g_pad.ly > 0.6f ? -1 : g_pad.ly < -0.6f ? 1 : g_pad.lx < -0.6f ? -2 : g_pad.lx > 0.6f ? 2 : 0; static int last;
    if (dir != last) { g_stickDir = dir; g_stickRep = 0.38f; } else if (dir) { g_stickRep -= dt; if (g_stickRep <= 0) { g_stickDir = dir; g_stickRep = 0.11f; } } last = dir;
}

// ------------------------------------------------------------------ state
enum { ST_TITLE, ST_LOADING, ST_DRIVE, ST_MAP, ST_GARAGE, ST_CARD, ST_RESULTS };
static int g_state = ST_LOADING, g_after = ST_TITLE; static float g_stT;
static bool g_paused, g_settings, g_newConfirm; static int g_psel, g_ssel, g_tsel;
static int S1 = 2;   // HUD pixel scale
static double g_loadX, g_loadZ; static float g_loadYaw, g_loadY; static bool g_loadKeepCar;
static float g_saveT, g_poiTimer, g_helpT; static bool g_shots;
static float g_steerK, g_wreckT; static int g_lastGear = 1; static bool g_lastNitro;
static float UX() { return g_cursor.x / R.uiK; } static float UY() { return g_cursor.y / R.uiK; }   // window pixels to the UI layer's
static bool mouseIn(float x, float y, float w, float h) { float mx = UX(), my = UY(); return mx >= x && mx < x + w && my >= y && my < y + h; }
static double wrap8k(double v) { double m = fmod(v, 8192.0); return m < 0 ? m + 8192.0 : m; }
static double pWX() { return wX(g_pc.p.x); } static double pWZ() { return wZ(g_pc.p.z); }
static float kmh(float ms) { return ms * (cfg.units ? 2.23694f : 3.6f); } static const char* spdUnit() { return cfg.units ? "MPH" : "KM/H"; }
static void distStr(char* o, size_t n, double m) { if (cfg.units) { double mi = m / 1609.34; if (mi < 0.2) snprintf(o, n, "%d FT", (int)(m * 3.281)); else snprintf(o, n, "%.1f MI", mi); } else { if (m < 1000) snprintf(o, n, "%d M", (int)m); else snprintf(o, n, "%.1f KM", m / 1000); } }
static void timeStr(char* o, size_t n, float t) { if (t < 0) t = 0; int m = (int)(t / 60); float s = t - m * 60; snprintf(o, n, "%d:%05.2f", m, s); }

// ------------------------------------------------------------------ placing cars
static void settleCar(Car& c) { for (int i = 0; i < 4; i++) c.comp[i] = c.st.Ls * 0.38f; }
static void placeCar(Car& c, double wx, double wz, float yaw, float y = NOY) {   // y: roughly how high, where there's a bridge and a road under it
    GroundHit g; g_farRoad = y; groundAt(WLD, wx, wz, g, y); g_farRoad = NOY; c.reset(toLocal(wx, g.h + c.st.cgH + 0.05f, wz), yaw); settleCar(c);
}
static bool g_siren;   // yours, on the ambulance and the fire engine
static bool hasSiren(int id) { return CARS[id].style == BS_AMBO || CARS[id].style == BS_FIRE; }
static void setPlayerCar() { storeCond(); g_hire = -1; int id = SV.car; float tow = g_pc.towM; vec3 p = g_pc.p; quat q = g_pc.q; float yw = g_pc.yaw, cg = g_pc.st.cgH; g_pc.init(id, SV.cars[id].t, paintOf(id)); g_pc.p = p + V(0, g_pc.st.cgH - cg, 0); g_pc.q = g_pc.vq = q; g_pc.yaw = g_pc.trYaw = yw; g_siren = false; settleCar(g_pc); g_pmodel = modelFor(id, paintOf(id), SV.cars[id].t); g_pc.towM = tow; if (!g_noCond) { loadCond(g_pc, SV.cars[id].c); g_condLive = true; } }
// the nearest piece of road to a point, in the lane that goes the way you were facing. y: the height you're at (street
// level if left out) and oy the road's, so a car on a bridge goes back on the bridge and one under it stays under
static bool roadSpot(double x, double z, float prefYaw, double& ox, double& oz, float& yaw, float& oy, float y = NOY) {
    if (y == NOY) y = roadY(x, z); float best = 1e9f; bool ok = false; int cx = (int)floor(x / CHUNK), cz = (int)floor(z / CHUNK);
    for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
        auto it = WLD.chunks.find(ckey(cx + dx, cz + dz)); if (it == WLD.chunks.end() || it->second.lod != 0 || !it->second.data) continue; const ChunkData* d = it->second.data;
        double bx = (cx + dx) * (double)CHUNK, bz = (cz + dz) * (double)CHUNK;
        for (const RSeg& s : d->segs) { float t; float dd = segDist((float)(x - bx), (float)(z - bz), s, t), sy = lerpf(s.ay, s.by, t); dd += 4 * tmax(0.0f, fabsf(sy - y) - 1.5f); if (dd >= best) continue; float L = len2d(s.bx - s.ax, s.bz - s.az); if (L < 0.5f) continue;
            best = dd; double px = bx + s.ax + (s.bx - s.ax) * t, pz = bz + s.az + (s.bz - s.az) * t; float y0 = yawOf(V(s.bx - s.ax, 0, s.bz - s.az)); if (!isRaised(s.kind) && fabsf(wrapAngle(y0 - prefYaw)) > PI / 2) y0 = wrapAngle(y0 + PI);   /* motorways are one way */
            float lane = isRaised(s.kind) ? 0.0f : (s.hw - roadEdgeW(s.kind)) * 0.45f; oy = sy; ox = px + cosf(y0) * lane; oz = pz + sinf(y0) * lane; yaw = y0; ok = true; }
    }
    if (!ok) { GraphCache gc; NodeId n; if (nearestNode(x, z, n)) { DP p = nodePos(n); ox = p.x; oz = p.z; oy = NOY; yaw = prefYaw; ok = true; } }
    return ok;
}

#include "weather.h"
static bool netOn(); static int netId(); static void netRaceOn(float dt); static void shareWaypoint(); static bool netPage(float x, float y, float w); static bool g_netPage;   // net.h
static bool crewThere(const Agent& a); static float rushHour(); static void towUpdate(float dt); static void jobMarker(); static void drawStrips();                            // life.h
static void jobEnd(const char* why); static void lifeReset(); static void netStopHost();
static bool rival(const Agent& a) { return a.role == ROLE_RACER || (a.role == ROLE_NET && a.netRace); }   // somebody you're racing, driven by the game or by a person

// ------------------------------------------------------------------ races in progress
static void stopPursuit(); static void addRep(int v, const char* why); static void checkChallenges();   // sandbox.h
struct RaceRun {
    bool on; RaceDef d; int phase; float t, cd, S0, total; std::vector<float> cps; int nextCp; int place;
    float wrongT, offT, finT, resT; bool pFinished; int pIdx, pLap; float pLastS, pProg;
    float limit; bool timeUp;   // BLITZ: the clock you race against
};
static RaceRun g_race; static RaceDef g_card;
static bool g_dbgOpen, g_god, g_infNitro, g_tpPick, g_forceWreck;
static bool freeRace() { return g_race.on && freeRoute(g_race.d.kind) && !g_race.d.cpts.empty(); }
#include "ghost.h"
struct ResRow { char name[24]; float time, prog; bool fin, me; int car; };
static std::vector<ResRow> g_res; static long long g_resPay; static int g_resPlace; static bool g_resWin; static char g_resNote[96];
static float raceProg(double wx, double wz, int& idx, float& lastS, int& lap) {
    const Path& P = g_race.d.path; bool loop = g_race.d.loop; idx = P.nearestL(wx, wz, idx, 30, loop); float s = P.project(wx, wz, idx);
    if (loop) { float L = P.length(); if (lastS > L * 0.75f && s < L * 0.25f) lap++; else if (lastS < L * 0.25f && s > L * 0.75f) lap--; }
    lastS = s; return lap * P.length() + s - g_race.S0;
}
static void raceSpot(float s, float lat, double& x, double& z, float& yaw, float& y) {
    const Path& P = g_race.d.path; float L = P.length(); if (g_race.d.loop) { s = fmodf(s, L); if (s < 0) s += L; }
    DP a = P.at(s), b = P.at(s + 3); if (b.x == a.x && b.z == a.z) { a = P.at(s - 3); b = P.at(s); }
    yaw = yawOf(V((float)(b.x - a.x), 0, (float)(b.z - a.z))); x = a.x + cosf(yaw) * lat; z = a.z + sinf(yaw) * lat; y = a.y;
}
static void removeRole(int role) { for (size_t i = 0; i < g_ag.size();) { if (g_ag[i].role == role) { g_ag[i] = g_ag.back(); g_ag.pop_back(); } else i++; } }
static void startRace() {
    jobEnd(0); g_race = RaceRun(); g_race.on = true; g_race.d = g_card; g_race.phase = 0; g_race.cd = 3.6f; const Path& P = g_race.d.path; float L = P.length();
    g_race.S0 = tmin(40.0f, L * 0.1f); g_race.total = g_race.d.loop ? L * g_race.d.laps : L - 15 - g_race.S0;
    int n = tmax(1, (int)(g_race.total / 450 + 0.5f)); for (int k = 0; k < n; k++) g_race.cps.push_back(g_race.total * (k + 1) / n);
    g_race.limit = g_race.d.kind == RK_BLITZ ? ceilf(g_race.d.par * 1.15f / 5) * 5 : 0;
    removeRole(ROLE_RACER); stopPursuit(); removeRole(ROLE_COP);
    for (size_t i = 0; i < g_ag.size();) { vec3 d = g_ag[i].car.p - g_pc.p; if (len2d(d.x, d.z) < 260) { g_ag[i] = g_ag.back(); g_ag.pop_back(); } else i++; }
    int slots = g_race.d.nopp + 1, pslot = tmin(4, slots - 1); int oi = 0; if (netOn() && g_race.d.kind != RK_BLITZ) { g_race.d.nopp = 0; g_race.cd = 12; pslot = netId(); slots = pslot + 1; }   // with company: everyone lines up by their number, and there's time to join
    for (int s = 0; s < slots; s++) {
        float ss = g_race.S0 - 7 - (s / 2) * 8.5f, lat = (s % 2) ? 2.2f : -2.2f; double x, z; float yaw, y; raceSpot(ss, lat, x, z, yaw, y);
        if (s == pslot) { placeCar(g_pc, x, z, yaw, y); continue; } if (oi >= g_race.d.nopp) continue;
        Agent a = Agent(); a.role = ROLE_RACER; int i = oi++; a.car.init(g_race.d.oppCar[i], g_race.d.oppTune[i], g_race.d.oppPaint[i]); a.model = modelFor(g_race.d.oppCar[i], g_race.d.oppPaint[i], g_race.d.oppTune[i]);
        placeCar(a.car, x, z, yaw, y); a.path = P; a.drv.idx = P.nearest(x, z, 0, (int)P.p.size()); a.drv.lane = lat; a.drv.limit = 99; a.baseSkill = 0.86f + g_race.d.tier * 0.012f + (i % 3) * 0.015f; a.drv.skill = a.baseSkill;
        snprintf(a.name, sizeof a.name, "%s", g_race.d.oppName[i]); a.idx = a.drv.idx; a.lastS = P.s[a.idx]; a.lap = 0; a.prog = -10; g_ag.push_back(a);
    }
    g_race.pIdx = P.nearest(pWX(), pWZ(), 0, (int)P.p.size()); g_race.pLastS = P.s[g_race.pIdx]; g_race.pLap = 0; g_race.pProg = -10;
    g_chain.pts = 0; g_state = ST_DRIVE; g_cam.shake = 0; A.ui(S_BEEP, 0.5f); g_stT = 0; ghostRaceStart();
    LOG("race start: %s kind %d len %.0f laps %d opp %d", g_race.d.name, g_race.d.kind, g_race.d.len, g_race.d.laps, g_race.d.nopp);
}
static void endRace() { removeRole(ROLE_RACER); g_race.on = false; }
static const char* ordinal(int n) { static char b[8]; snprintf(b, sizeof b, "%d%s", n, (n % 100 >= 11 && n % 100 <= 13) ? "TH" : n % 10 == 1 ? "ST" : n % 10 == 2 ? "ND" : n % 10 == 3 ? "RD" : "TH"); return b; }
// Winning an event again pays less, and the prize recharges as you drive: 10% if you run it again straight away, back
// up to 60% after 8 km (a flat 60% made grinding one short circuit the best way to earn).
static float repeatK(const RaceRec& r) { return 0.6f * clampf((float)((SV.driven - r.wonAt) / 8000.0), 1.0f / 6, 1.0f); }
static void finishResults() {
    g_res.clear(); ResRow me = {}; snprintf(me.name, sizeof me.name, "YOU"); me.time = g_race.pFinished ? g_race.finT : 0; me.prog = g_race.pProg; me.fin = g_race.pFinished; me.me = true; me.car = SV.car; g_res.push_back(me);
    for (Agent& a : g_ag) if (rival(a)) { ResRow r = {}; snprintf(r.name, sizeof r.name, "%s", a.name); r.time = a.finishT; r.prog = a.prog; r.fin = a.finished; r.me = false; r.car = a.car.id; g_res.push_back(r); }
    std::sort(g_res.begin(), g_res.end(), [](const ResRow& a, const ResRow& b) { if (a.fin != b.fin) return a.fin; if (a.fin) return a.time < b.time; return a.prog > b.prog; });
    g_resPlace = 1; for (size_t i = 0; i < g_res.size(); i++) if (g_res[i].me) g_resPlace = (int)i + 1;
    const RaceDef& d = g_race.d; RaceRec old = { 99, 0, 0 }; bool had = SV.races.count(d.key) != 0; if (had) old = SV.races[d.key];
    float k = 0; g_resNote[0] = 0;
    if (d.kind == RK_BLITZ) { g_resWin = g_race.pFinished && g_race.finT <= g_race.limit; k = g_resWin ? (g_race.finT <= d.par ? 1.3f : 1.0f) : 0.0f; if (g_resWin && g_race.finT <= d.par) snprintf(g_resNote, sizeof g_resNote, "GOLD TIME"); if (g_race.timeUp) snprintf(g_resNote, sizeof g_resNote, "OUT OF TIME"); }
    else { g_resWin = g_resPlace == 1 && g_race.pFinished; k = !g_race.pFinished ? 0 : g_resPlace == 1 ? 1.0f : g_resPlace == 2 ? 0.5f : g_resPlace == 3 ? 0.3f : 0.0f; }
    if (netOn() && g_res.size() < 2 && d.kind != RK_BLITZ) { k = 0; g_resWin = false; snprintf(g_resNote, sizeof g_resNote, "NOBODY JOINED IN"); }   // no winning against yourself
    if (had && old.place == 1 && k > 0) { float rk = repeatK(old); k *= rk; snprintf(g_resNote, sizeof g_resNote, "REPEAT WIN: %d%% PRIZE", (int)(rk * 100 + 0.5f)); }
    g_resPay = (long long)(d.reward * k) / 10 * 10;
    if (g_resPay > 0) { SV.money += g_resPay; A.ui(S_CASH, 0.5f); }
    RaceRec nr = old; int pl = d.kind == RK_BLITZ ? (g_resWin ? 1 : 2) : g_resPlace; if (!g_race.pFinished) pl = 99;
    if (pl < nr.place || (pl == nr.place && g_race.pFinished && (nr.time <= 0 || g_race.finT < nr.time))) { nr.place = pl; nr.time = g_race.pFinished ? g_race.finT : 0; }
    if (g_resWin) nr.wonAt = SV.driven;
    SV.races[d.key] = nr; SV.events++; if (g_resWin) { SV.wins++; SV.winK[d.kind]++; }
    int rep = (int)((120 + d.tier * 45) * (g_resWin ? 1.0f : g_race.pFinished && d.kind != RK_BLITZ && g_resPlace <= 3 ? 0.4f : 0.1f) * (had && old.place == 1 ? 0.5f : 1.0f));
    if (g_race.pFinished || rep > 0) addRep(rep, g_resWin ? "event won" : "event finished"); checkChallenges();
    ghostFinish(); if (g_ghostNew && !g_resNote[0]) snprintf(g_resNote, sizeof g_resNote, "NEW GHOST SAVED");
    LOG("race result: place %d finished %d time %.2f pay %lld", g_resPlace, (int)g_race.pFinished, g_race.finT, g_resPay);
}

// ------------------------------------------------------------------ traffic
static int g_commute;   // which way the traffic is mostly heading: 1 into town, -1 out of it, 0 no matter
static void walkEdges(NodeId from, NodeId prev, bool hasPrev, int count, std::vector<GEdge>& out, NodeId& end, NodeId& endPrev, float big = 0.35f) {   // big: how much it sticks to the main roads
    NodeId cur = from, pv = prev; bool hp = hasPrev; std::vector<GEdge> ed, ok;
    for (int k = 0; k < count; k++) {
        edgesOf(cur, ed); ok.clear(); for (const GEdge& e : ed) if (!(hp && e.to == pv)) ok.push_back(e); if (ok.empty()) ok = ed; if (ok.empty()) break;
        int pick = (int)(rnd() * ok.size()) % (int)ok.size();
        for (size_t i = 0; i < ok.size(); i++) if ((ok[i].kind <= RD_MOTORWAY || ok[i].kind == RD_AVENUE) && rnd() < big) { pick = (int)i; break; }   // traffic likes to stay on the big roads
        if (g_commute && rnd() < 0.45f) { float bu = -1e9f; for (size_t i = 0; i < ok.size(); i++) { DP q = nodePos(ok[i].to); float u = bioAt(q.x, q.z).urban * g_commute; if (u > bu) { bu = u; pick = (int)i; } } }   // into town in the morning, home again in the evening
        out.push_back(ok[pick]); pv = cur; hp = true; cur = ok[pick].to;
    }
    end = cur; endPrev = pv;
}
// how far right of the centre line to drive, going by the speed limit: motorway, country road, avenue (outer lane), slip road (one lane), street, suburban street
static float laneFor(float lim) { return lim > 30 ? 1.8f : lim > 20 ? 2.5f : lim > 18 ? 5.0f : lim > 16 ? 0.0f : lim > 14 ? 2.6f : 1.9f; }
static float bigFor(int id) { return isHeavy(id) ? CARS[id].style == BS_SEMI ? 0.97f : 0.7f : 0.35f; }
// what turns up depends on where: long haulers on the motorways and out of town, buses, cabs and deliveries in it
static int trafficPick(bool mw, bool town) {
    static const int POOL[10] = { 0, 0, 0, 1, 1, 1, 2, 2, 3, 4 }; float r = rnd();
    struct W { int id; float mw, town, country; }; static const W T[] = { { 16, 0.16f, 0.0f, 0.05f }, { 8, 0.07f, 0.08f, 0.09f }, { 9, 0.02f, 0.13f, 0.0f }, { 10, 0.05f, 0.07f, 0.03f }, { 12, 0.08f, 0.05f, 0.06f }, { 14, 0.0f, 0.05f, 0.0f }, { 13, 0.02f, 0.02f, 0.03f }, { 11, 0.015f, 0.02f, 0.01f }, { 15, 0.01f, 0.018f, 0.01f } };
    for (const W& w : T) { float k = mw ? w.mw : town ? w.town : w.country; if (r < k) return w.id; r -= k; }
    return rnd() < 0.04f ? 5 + (int)(rnd() * 2) : POOL[(int)(rnd() * 10) % 10];
}
static vec3 trafficPaint(int id) { int s = CARS[id].style; bool livery = s == BS_CAB || s == BS_AMBO || s == BS_SCHOOL || s == BS_FIRE; return livery || (s == BS_VAN && rnd() < 0.6f) ? CARS[id].paint : PAINTS[(int)(rnd() * NPAINTS) % NPAINTS]; }
static bool spawnTraffic() {
    GraphCache gc; vec3 f = g_pc.fwd(); float yaw = yawOf(V(f.x, 0, f.z)); float ang = rnd() < 0.6f ? yaw + rnd(-0.7f, 0.7f) : rnd(0, 2 * PI); float r = rnd(170, 380);
    double x = pWX() + sinf(ang) * r, z = pWZ() - cosf(ang) * r; NodeId n; bool mw = rnd() < 0.5f && motorwayNear(x, z, 260, rnd() < 0.5f ? -1 : 1, n); if (!mw && !nearestNode(x, z, n)) return false;
    DP np = nodePos(n); if (!mw && len2d((float)(np.x - pWX()), (float)(np.z - pWZ())) < 140) return false;
    int id = trafficPick(mw, bioAt(np.x, np.z).urban > SUB_T);
    Agent a = Agent(); a.role = ROLE_TRAFFIC; NodeId e, ep; walkEdges(n, n, false, 5, a.edges, e, ep, bigFor(id)); if (a.edges.empty()) return false; a.node = e; a.prevNode = ep;
    edgesToPath(a.edges, a.path, &a.lim); if (a.path.p.size() < 8) return false;
    float s = rnd(0, tmin(60.0f, a.path.length() * 0.3f)); if (mw) s = a.path.s[a.path.nearest(x, z, 0, (int)a.path.p.size())]; DP p = a.path.at(s);   /* motorway junctions are far apart: join level with the chosen spot */
    for (Agent& o : g_ag) { vec3 d = o.car.p - toLocal(p.x, 0, p.z); if (len2d(d.x, d.z) < (mw ? 25 : 14) + tmax(tailOf(id) - 2.5f, 0.0f) + tmax(tailOf(o.car.id) - 2.5f, 0.0f)) return false; }
    if (isHeavy(id)) s = tmin(s + tailOf(id), a.path.length() * 0.6f), p = a.path.at(s);   /* room behind for the rest of it */
    { float dp = len2d((float)(p.x - pWX()), (float)(p.z - pWZ())); if (dp < 120 || dp > 480) return false; }
    vec3 paint = trafficPaint(id); a.siren = hasSiren(id) && rnd() < 0.5f; Tune t; memset(&t, 0, sizeof t);
    a.car.init(id, t, paint); a.model = modelFor(id, paint, t);
    int idx = a.path.nearest(p.x, p.z, 0, (int)a.path.p.size()); float lim = a.lim[idx]; float lane = laneFor(lim);
    DP q = a.path.at(s + 3); float yw = yawOf(V((float)(q.x - p.x), 0, (float)(q.z - p.z)));
    placeCar(a.car, p.x + cosf(yw) * lane, p.z + sinf(yw) * lane, yw, p.y); a.baseSkill = rnd(0.78f, 0.98f); a.car.v = a.car.fwd() * (lim * a.baseSkill * 0.7f);
    a.drv.idx = idx; a.drv.lane = lane; a.drv.skill = 0.72f; a.drv.limit = lim; a.life = 0; snprintf(a.name, sizeof a.name, "TRAFFIC");
    g_ag.push_back(a); return true;
}
static void extendTraffic(Agent& a) {
    GraphCache gc; double wx = wX(a.car.p.x), wz = wZ(a.car.p.z); float here = a.path.s[a.drv.idx];
    double acc = 0; size_t drop = 0; for (size_t i = 0; i < a.edges.size(); i++) { if (acc + a.edges[i].len < here - 30) { acc += a.edges[i].len; drop = i + 1; } else break; }
    a.edges.erase(a.edges.begin(), a.edges.begin() + drop);
    NodeId e, ep; walkEdges(a.node, a.prevNode, true, 3, a.edges, e, ep, bigFor(a.car.id)); a.node = e; a.prevNode = ep;
    edgesToPath(a.edges, a.path, &a.lim); a.drv.idx = a.path.nearest(wx, wz, 0, (int)a.path.p.size(), a.car.p.y);
}
static void trafficUpdate(float dt) {
    int want = cfg.traffic == 0 ? 0 : cfg.traffic == 2 ? (g_race.on ? 12 : 26) : (g_race.on ? 6 : 14); int have = 0; if (!g_race.on && !g_noCond) want = (int)(want * rushHour() + 0.5f); { float t = todNow(); g_commute = noirOn() || g_noCond ? 0 : t > 6 && t < 10 ? 1 : t > 15.5f && t < 20 ? -1 : 0; }
    for (size_t i = 0; i < g_ag.size();) {
        Agent& a = g_ag[i]; if (a.role != ROLE_TRAFFIC) { i++; continue; }
        a.life += dt; vec3 d = a.car.p - g_pc.p; float dist = len2d(d.x, d.z);
        if (a.burnT > 0) a.burnT += dt;
        bool gone = (a.burnT > 9 && dist > 40) || a.burnT > 25 || dist > 520 || (a.stuckT > 14 && dist > 80) || (a.car.upsideT > 4 && dist > 60) || a.car.p.y < -20 || (have >= want && dist > 200 && !a.respond);
        if (gone) { g_ag[i] = g_ag.back(); g_ag.pop_back(); continue; }
        if (a.respond) { i++; continue; }
        if (a.path.length() - a.path.s[a.drv.idx] < 170) extendTraffic(a);
        have++; i++;
    }
    static float spawnT; spawnT -= dt; if (have < want && spawnT <= 0) { spawnT = 0.3f; spawnTraffic(); }
}
static bool redAhead(Agent& a, float& stopDist); static CarInput chaseInput(Agent& a, float dt);   // sandbox.h
static float raceGap(const Agent& a);
static CarInput agentInput(Agent& a, float dt, bool frozen) {
    CarInput in = { 0, 0, a.car.speed() > 1.5f ? 1.0f : 0.0f, 1, false };   /* only the handbrake once it has stopped: the brake pedal held at a standstill is reverse */ if ((frozen && a.role == ROLE_RACER) || a.burnT > 0 || a.car.hp <= 0 || a.role >= ROLE_PARKED) return in;
    if (a.respond && crewThere(a)) { in.brake = a.car.speed() > 0.5f ? 1.0f : 0.0f; return in; }   // the crew has arrived
    bool loop = a.role == ROLE_RACER && g_race.d.loop;
    if (a.role == ROLE_COP && a.chasing) {   // the chase: no lanes, no lights, no manners
        in = chaseInput(a, dt); float spd = a.car.speed();
        if (spd < 1.5f && (in.throttle > 0.5f)) a.stuckT += dt; else a.stuckT = tmax(0.0f, a.stuckT - dt * 2);
        if (a.stuckT > 2.0f && fmodf(a.stuckT, 4.0f) > 2.0f) { in.throttle = 0; in.brake = 1; in.steer = -in.steer; in.hand = 0; }
        return in;
    }
    if (a.role == ROLE_TRAFFIC || a.role == ROLE_COP) { int i = (int)clampf((float)a.drv.idx, 0, (float)a.lim.size() - 1); float l = a.lim.empty() ? 14 : a.lim[i]; float ln = laneFor(l); a.drv.limit = l * a.baseSkill * (a.siren ? 1.3f : 1.0f);
        if (g_siren && !a.siren && a.role == ROLE_TRAFFIC && l < 30) { vec3 d = a.car.p - g_pc.p, f = a.car.fwd(); float al = dot(d, f); if (len2d(d.x, d.z) < 75 && al > -2 && dot(f, g_pc.fwd()) > 0.5f) { ln += 1.6f; a.drv.limit *= 0.45f; } }   /* pull over for your siren */
        if (a.dodgeT > 0) { a.dodgeT -= dt; ln -= 3.6f; a.drv.limit = tmin(a.drv.limit, 7.0f); }   /* round whatever is standing there */
        a.drv.lane = approach(a.drv.lane, ln, dt * (a.dodgeT > 0 ? 3.0f : 1.5f)); }
    else {
        float gap = raceGap(a); float k = gap > 60 ? lerpf(0.96f, 0.9f, clampf((gap - 60) / 200, 0, 1)) : gap < -60 ? lerpf(1.04f, 1.1f, clampf((-gap - 60) / 200, 0, 1)) : 1.0f;
        if (g_race.pFinished) k = 1; a.drv.skill = a.baseSkill * k; a.drv.limit = gap > 250 && !g_race.pFinished ? 24.0f : 99.0f;
        if (a.finished) { a.drv.limit = 12; }
    }
    { float sk = a.drv.skill, lm = a.drv.limit, care = wxCare(); a.drv.skill *= care; if (a.role != ROLE_RACER) a.drv.limit *= 0.4f + 0.6f * care; in = drivePath(a.car, a.drv, a.path, g_ox, g_oz, loop); a.drv.skill = sk; a.drv.limit = lm; }   // everybody slows down for rain and snow
    const Agent* standing = 0;
    // keep clear of the car in front
    vec3 f = a.car.fwd(); f.y = 0; f = norm(f); vec3 r = V(-f.z, 0, f.x); float spd = a.car.speed(), gap = 1e9f, ospd = 0, olat = 0;
    auto check = [&](const Car& o) { vec3 d = o.p - a.car.p; float al = dot(d, f), lt = dot(d, r); if (al <= 0.5f) return; if (isSpecial(o.id) || isSpecial(a.car.id)) al = tmax(0.6f, al - (dot(o.fwd(), f) > 0 ? tailOf(o.id) : noseOf(o.id)) - noseOf(a.car.id) + 4.5f);   /* bumper to bumper, for the long ones */
        if (al < 45 && fabsf(lt) < 2.4f && fabsf(d.y) < 3 && al < gap) { gap = al; ospd = dot(o.v, f); olat = lt; } };
    if (g_state == ST_DRIVE) check(g_pc); for (Agent& o : g_ag) if (&o != &a && !o.towed) { float g0 = gap; check(o.car); if (gap < g0) standing = (o.role == ROLE_PARKED || o.burnT > 0 || o.respond) && o.car.speed() < 1 ? &o : 0; }
    if (standing && a.role == ROLE_TRAFFIC && gap < 32) { a.dodgeT = 3; if (gap > 4.2f || fabsf(olat) > 1.7f) gap = 1e9f; }
    float safe = (a.role == ROLE_RACER ? 4.0f : 7.0f) + spd * (a.role == ROLE_RACER ? 0.35f : 0.9f);
    if (gap < safe && ospd < spd + 1) {
        if (a.role == ROLE_RACER) { a.drv.lane = clampf(a.drv.lane + (olat > 0 ? -1.0f : 1.0f) * dt * 4.0f, -3.2f, 3.2f); if (gap < 5) { in.throttle *= 0.4f; } }
        else { in.throttle = 0; in.brake = clampf((safe - gap) / safe + (spd - ospd) * 0.08f, 0.15f, 1.0f); in.nitro = false; }
    } else if (a.role == ROLE_RACER) a.drv.lane = approach(a.drv.lane, 0, dt * 0.25f);
    // traffic (and police on patrol) stop at red lights
    if (a.role != ROLE_RACER && !a.siren) { float sd; if (redAhead(a, sd)) { float v = sqrtf(tmax(0.0f, 2 * 4.5f * sd)); if (sd < 0.8f) { in.throttle = 0; in.brake = 1; } else if (spd > v) { in.throttle = 0; in.brake = clampf((spd - v) / 4, 0.3f, 1.0f); } else in.throttle = tmin(in.throttle, 0.4f); } }
    if (spd < 1.5f && a.drv.wantSpeed > 4 && in.brake < 0.9f) a.stuckT += dt; else a.stuckT = tmax(0.0f, a.stuckT - dt * 2);
    if (a.stuckT > 2.5f && fmodf(a.stuckT, 5.0f) > 2.5f) { in.throttle = 0; in.brake = 1; in.steer = -in.steer; in.hand = 0; }   // back out of trouble
    if (a.role != ROLE_RACER) in.nitro = false;
    return in;
}
static void respawnRacer(Agent& a) {
    const Path& P = a.path; int i = a.drv.idx; double x, z; float yaw; float s = P.s[i]; DP p = P.at(s), q = P.at(s + 3); yaw = yawOf(V((float)(q.x - p.x), 0, (float)(q.z - p.z))); x = p.x; z = p.z;
    placeCar(a.car, x, z, yaw, p.y); a.stuckT = 0;
}
#include "sandbox.h"
// how far ahead of the player (metres, roughly) a rival is: along the route, or by checkpoints on a free-route race
static float raceGap(const Agent& a) {
    const RaceRun& r = g_race; if (!freeRoute(r.d.kind)) return a.prog - r.pProg;
    int n = (int)r.d.cpts.size(); if (!n) return 0; float leg = (float)r.d.len / n;
    auto distTo = [&](double x, double z, int cp) { if (cp >= n) return 0.0f; const DP& c = r.d.cpts[cp]; return (float)sqrt((c.x - x) * (c.x - x) + (c.z - z) * (c.z - z)); };
    float dA = distTo(wX(a.car.p.x), wZ(a.car.p.z), a.cpN), dP = distTo(pWX(), pWZ(), r.nextCp);
    return (a.cpN - r.nextCp) * leg + (dP - dA);
}

// ------------------------------------------------------------------ GPS (routes are found on a worker thread)
struct Gps { std::thread th; std::mutex m; std::atomic<bool> busy; bool fresh, failed; std::vector<DP> got; std::vector<DP> pts; int idx; float reT, offT; };
static Gps g_gps;
static void gpsRequest() {
    if (!SV.hasWp || g_gps.busy) return; if (g_gps.th.joinable()) g_gps.th.join(); g_gps.busy = true; double fx = pWX(), fz = pWZ(), tx = SV.wpx, tz = SV.wpz; float fy = g_pc.p.y;
    g_gps.th = std::thread([fx, fz, fy, tx, tz]() {
        GraphCache gc; NodeId a, b; std::vector<DP> out; bool ok = false;
        if (nearestNode(fx, fz, a, fy) && nearestNode(tx, tz, b)) { std::unordered_map<u64, Visit> vis; double dd = sqrt((tx - fx) * (tx - fx) + (tz - fz) * (tz - fz)); search(a, dd * 6 + 9000, vis, 0, &b, 60000, true);   /* the quickest way, so long trips take the motorway */
            if (a == b) { ok = true; out.push_back(nodePos(a)); } else if (vis.count(nkey(b))) { std::vector<GEdge> es; edgesTo(vis, nkey(b), es); Path p; edgesToPath(es, p, 0); if (a.t == 0) mwTo(fx, fz, a, out); out.insert(out.end(), p.p.begin(), p.p.end()); ok = true; } }
        DP t = { tx, tz }; out.push_back(t);
        { std::lock_guard<std::mutex> l(g_gps.m); g_gps.got = out; g_gps.fresh = true; g_gps.failed = !ok; } g_gps.busy = false; });
}
static void setWaypoint(double x, double z, const char* name) { SV.hasWp = true; SV.wpx = x; SV.wpz = z; snprintf(SV.wpName, sizeof SV.wpName, "%s", name); g_gps.pts.clear(); g_gps.idx = 0; g_gps.reT = 0; gpsRequest(); }
static void clearWaypoint() { SV.hasWp = false; g_gps.pts.clear(); }
static void gpsUpdate(float dt) {
    { std::lock_guard<std::mutex> l(g_gps.m); if (g_gps.fresh) { g_gps.fresh = false; g_gps.pts = g_gps.got; g_gps.idx = 0; if (g_gps.failed && SV.hasWp) toast("NO ROAD GOES THERE", "showing a straight line", GREY, 0, 2.0f); } }
    if (!SV.hasWp) return; double x = pWX(), z = pWZ();
    if (sqrt((SV.wpx - x) * (SV.wpx - x) + (SV.wpz - z) * (SV.wpz - z)) < 35) { toast("YOU HAVE ARRIVED", SV.wpName, LIME, 0, 2.6f); A.ui(S_CHECK, 0.5f); clearWaypoint(); return; }
    g_gps.reT -= dt;
    if (g_gps.pts.size() >= 2) { int n = (int)g_gps.pts.size(); int best = g_gps.idx; double bd = 1e30; for (int i = tmax(0, g_gps.idx - 10); i < tmin(n, g_gps.idx + 60); i++) { double d = (g_gps.pts[i].x - x) * (g_gps.pts[i].x - x) + (g_gps.pts[i].z - z) * (g_gps.pts[i].z - z); if (d < bd) { bd = d; best = i; } }
        g_gps.idx = best; if (bd > 55 * 55) g_gps.offT += dt; else g_gps.offT = 0; if (g_gps.offT > 1.5f && g_gps.reT <= 0) { g_gps.reT = 3; g_gps.offT = 0; gpsRequest(); } }
    else if (g_gps.reT <= 0 && !g_gps.busy) { g_gps.reT = 4; gpsRequest(); }
}

// ------------------------------------------------------------------ points of interest
static std::unordered_map<u64, float> g_trapCool;
static int revealAround(double x, double z, double r) {   // returns how many new places it found
    int c0x = (int)floor((x - r) / CHUNK), c1x = (int)floor((x + r) / CHUNK), c0z = (int)floor((z - r) / CHUNK), c1z = (int)floor((z + r) / CHUNK);
    for (int j = c0z; j <= c1z; j++) for (int i = c0x; i <= c1x; i++) { double dx = (i + 0.5) * CHUNK - x, dz = (j + 0.5) * CHUNK - z; if (dx * dx + dz * dz > r * r) continue; u64 k = ckey(i, j); WLD.explored.insert(k); WLD.requestTile(k); }
    GraphCache gc; int ci0 = (int)floor((x - r) / CELL), ci1 = (int)floor((x + r) / CELL), cj0 = (int)floor((z - r) / CELL), cj1 = (int)floor((z + r) / CELL); int n = 0;
    for (int j = cj0; j <= cj1; j++) for (int i = ci0; i <= ci1; i++) { Poi p; if (!poiAt(i, j, p)) continue; if ((p.x - x) * (p.x - x) + (p.z - z) * (p.z - z) > r * r) continue; if (SV.found.insert(poiKey(i, j)).second) { g_known.push_back(p); n++; } }
    return n;
}
static const Poi* g_near; static Poi g_nearP; static float g_nearD;
static void poiUpdate(float dt) {
    g_poiTimer -= dt; double x = pWX(), z = pWZ();
    if (g_poiTimer <= 0) { g_poiTimer = 1.0f; refreshPois(x, z);
        for (const Poi& p : g_pois) { double d = sqrt((p.x - x) * (p.x - x) + (p.z - z) * (p.z - z)); if (d > 260) continue; if (!SV.found.insert(poiKey(p.ci, p.cj)).second) continue; g_known.push_back(p);
            char b[64]; snprintf(b, sizeof b, "DISCOVERED: %s", p.type == POI_RACE ? RACE_KIND[p.raceKind] : poiName(p)); toast(b, p.type == POI_RACE ? "a race event, marked on your map" : p.type == POI_GARAGE ? GAR_SUB[garKind(p)] : p.type == POI_TRAP ? "hit it as fast as you dare" : "stop here to look out over the land", poiCol(p.type), 0, 3.0f);
            A.ui(S_FIND, 0.45f); SV.money += 100; }
    }
    for (auto it = g_trapCool.begin(); it != g_trapCool.end();) { it->second -= dt; if (it->second <= 0) it = g_trapCool.erase(it); else ++it; }
    g_near = 0; g_nearD = 1e9f;
    for (const Poi& p : g_pois) {
        float d = (float)sqrt((p.x - x) * (p.x - x) + (p.z - z) * (p.z - z)); u64 k = poiKey(p.ci, p.cj);
        if (fabsf(p.y - g_pc.p.y) > 6) continue;   // on the bridge above it, or under the one it's on
        if (p.type == POI_TRAP && d < 16 && !g_trapCool.count(k)) {
            g_trapCool[k] = 6; float v = g_pc.speed() * 3.6f; int best = SV.traps.count(k) ? SV.traps[k] : 0; char b[64], s2[96]; snprintf(b, sizeof b, "SPEED TRAP  %d %s", (int)kmh(g_pc.speed()), spdUnit());
            if ((int)v > best) { int pay = (int)(tmax(0.0f, v - 90) * 9) - (int)(tmax(0.0f, (float)best - 90) * 9); pay = pay / 10 * 10; SV.traps[k] = (int)v;
                if (best) snprintf(s2, sizeof s2, "new best! was %d %s", (int)(cfg.units ? best / 1.609f : (float)best), spdUnit()); else snprintf(s2, sizeof s2, "a new record");
                toast(b, s2, RED, 1, 2.6f); if (pay > 0) { SV.money += pay; A.ui(S_CASH, 0.4f); char c[32]; snprintf(c, sizeof c, "+%s", money(pay).c_str()); toast(c, "speed trap", GOLD, 0, 2.2f); } chainAdd("SPEED TRAP", v, CH_TRAP); }
            else { snprintf(s2, sizeof s2, "best: %d %s", (int)(cfg.units ? best / 1.609f : (float)best), spdUnit()); toast(b, s2, GREY, 0, 2.2f); }
            A.ui(S_BEEP, 0.4f, 1.4f);
        }
        if (p.type == POI_VISTA && d < 16 && g_pc.speed() < 4 && !SV.vistas.count(k)) {
            SV.vistas.insert(k); int nf = revealAround(p.x, p.z, 1500); earn(500 + 100 * nf, "vista point");
            char vs[96]; if (nf > 0) snprintf(vs, sizeof vs, "%d new place%s on your map", nf, nf == 1 ? "" : "s"); else snprintf(vs, sizeof vs, "the land around you is on your map now");
            toast("VISTA POINT", vs, LIME, 1, 3.5f); A.ui(S_WIN, 0.4f);
        }
        float reach = p.type == POI_GARAGE ? 20.0f : p.type == POI_RACE ? 18.0f : 0.0f;
        if (d < reach && d < g_nearD && !g_race.on) { g_nearP = p; g_near = &g_nearP; g_nearD = d; }
    }
}

// ------------------------------------------------------------------ the player's car, the camera, effects
static CarInput playerInput(float dt) {
    CarInput in = { 0, 0, 0, 0, false }; float st = 0;
    if (g_key['A'] || g_key[VK_LEFT]) st -= 1; if (g_key['D'] || g_key[VK_RIGHT]) st += 1;
    float rate = (st == 0 || st * g_steerK < 0) ? 7.0f : 5.0f; g_steerK = approach(g_steerK, st, rate * dt); in.steer = g_steerK;
    if (g_pad.ok && fabsf(g_pad.lx) > 0.001f) in.steer = g_pad.lx * (0.55f + 0.45f * fabsf(g_pad.lx));
    in.throttle = (g_key['W'] || g_key[VK_UP]) ? 1.0f : 0.0f; in.brake = (g_key['S'] || g_key[VK_DOWN]) ? 1.0f : 0.0f;
    if (g_pad.ok) { in.throttle = tmax(in.throttle, g_pad.rt); in.brake = tmax(in.brake, g_pad.lt); }
    in.hand = (g_key[VK_SPACE] || (g_pad.ok && (g_pad.btn & PAD_A))) ? 1.0f : 0.0f;
    in.nitro = g_key[VK_SHIFT] || (g_pad.ok && (g_pad.btn & PAD_B));
    return in;
}
static void resetPlayer(const char* why) {
    double ox, oz; float yaw, oy, py = yawOf(g_pc.fwd());
    if (g_race.on && g_race.phase >= 1) { raceSpot(g_race.d.path.s[g_race.pIdx], 0, ox, oz, yaw, oy); }
    else if (!roadSpot(pWX(), pWZ(), py, ox, oz, yaw, oy, g_pc.p.y)) return;
    placeCar(g_pc, ox, oz, yaw, oy); g_chain.pts = 0; if (why) toast(why, "", GREY, 0, 1.6f);
    if (g_pc.hp <= 0) {   // towed in and patched up just enough to get you to a proper repair
        if (g_cruise || g_noCond || g_hire >= 0) { g_pc.repair(); toast("CAR TOTALLED", "a fresh one, towed in", GREY, 0, 2.0f); }
        else { long long bill = tmin(SV.money, (long long)tmax(150, CARS[g_pc.id].price / 50)); SV.money -= bill; g_pc.hp = 40; g_pc.temp = 84; for (int i = 0; i < PT_COUNT; i++) g_pc.part[i] = tmax(g_pc.part[i], i >= PT_TYRE ? 0.55f : 0.4f); char b[64]; snprintf(b, sizeof b, "towed and patched up for %s: get it repaired", money(bill).c_str()); toast("CAR TOTALLED", b, RED, 0, 3.6f); } }
}
static vec3 g_camDir = { 0, 0, -1 };
static void camFollow(float dt, bool snap) {
    const Car& c = g_pc; vec3 f = c.fwd(); vec3 fh = V(f.x, 0, f.z); fh = len(fh) < 0.1f ? V(0, 0, -1) : norm(fh);
    // in a drift the camera swings round to look down the line you're travelling; in the air it stops chasing the spin
    vec3 vh = V(c.v.x, 0, c.v.z); float sp = len(vh); static float driftK; driftK = damp(driftK, c.drifting ? 1.0f : 0.0f, 3.0f, dt);
    if (sp > 4 && dot(vh, fh) > -0.2f * sp) fh = norm(mix(fh, vh * (1 / sp), 0.3f + 0.35f * driftK));
    if (c.inAir || c.tumbling) fh = sp > 3 ? vh * (1 / sp) : g_camDir;
    g_camDir = snap ? fh : norm(mix(g_camDir, fh, 1 - expf(-dt * (c.inAir ? 2.5f : 4.5f))));
    static float kick; kick = damp(kick, (c.nitroOn || c.boostT > 0) ? 0.16f : 0.0f, c.nitroOn || c.boostT > 0 ? 6.0f : 2.0f, dt);
    float speed = c.speed(); int m = g_cam.mode; vec3 pos, look; float fov = 1.08f + clampf((speed - 8) / 60, 0, 1) * 0.24f + kick;
    if (m <= 1) {
        float dist = (m ? 10.0f : 6.6f) + clampf(speed / 60, 0, 1) * 1.0f, h = m ? 3.4f : 2.1f; if (isSpecial(c.id)) { dist += (tailOf(c.id) - 2.35f) * 0.95f; h += tmax(0.0f, CARS[c.id].hgt - 1.5f) * 0.95f + (c.st.trL > 0 ? 1.2f : 0.0f); } pos = c.p - g_camDir * dist + V(0, h, 0); look = c.p + V(0, 0.9f, 0) + g_camDir * 3;
        float gy = groundY(pos.x, pos.z, c.p.y + 1) + 0.8f; if (pos.y < gy) pos.y = gy;
        if (!snap) { float ky = 1 - expf(-dt * 8); pos.y = lerpf(g_cam.pos.y, pos.y, ky); if (pos.y < gy) pos.y = gy; }
    } else if (m == 2 && c.st.bike) { quat q = c.vq; pos = c.p - c.up() * c.st.cgH + qrot(q, V(0, 1.48f, -0.16f)); look = pos + qrot(q, V(0, -1.6f, -10)); fov += 0.08f;   /* over the bars, leaning with it */
    } else { vec3 u = c.up(); if (m == 2 && isSpecial(c.id)) { pos = c.p + f * (noseOf(c.id) + 0.08f) + u * (tmin(CARS[c.id].hgt * 0.7f, 2.1f) - c.st.cgH); look = pos + f * 10 - u * 0.9f; } else if (m == 2) { pos = c.p + u * (CARS[c.id].hgt * 0.86f - c.st.cgH) + f * (CARS[c.id].len * (CARS[c.id].style == BS_SUPER ? 0.3f : 0.24f)); look = pos + f * 10 - u * 0.8f; }   /* over the bonnet, just ahead of the glass */ else { pos = c.p + f * (CARS[c.id].len * 0.5f + 0.05f) + u * (0.62f - c.st.cgH); look = pos + f * 10; } fov += 0.08f; }
    if (cfg.shake) { float s = g_cam.shake + clampf((speed - 40) / 40, 0, 1) * 0.025f; pos += V(rnd(-1, 1), rnd(-1, 1), rnd(-1, 1)) * (s * 0.12f); }
    g_cam.shake = tmax(0.0f, g_cam.shake - dt * 2.5f); g_cam.pos = pos; g_cam.look = look; g_cam.fov = fov;
}
// tyre smoke and dust, only from the player's car, and only the back wheels. On tarmac it takes a proper drift: pulling
// away hard, braking and cornering leave marks but no smoke
static int g_tyrePuffs;
static void carEffects(const Car& c, float dt) {
    float spd = c.speed(); bool drift = spd > 7 && fabsf(c.beta) > 0.26f, dusty = !c.onRoad && spd > 8; if (!drift && !dusty) return;
    for (int w = 2; w < 4; w++) {
        if (!c.contact[w]) continue; float sl = drift ? c.slip[w] : 0;
        float chance = sl * (c.onRoad ? 7 : 4) + (dusty ? spd * 0.04f : 0); if (rnd() > chance * dt) continue; g_tyrePuffs++;
        vec3 wp = c.p + qrot(c.q, c.wheelLocal(w)) - c.up() * (c.st.Ls * 0.62f + c.st.wheelR * 0.8f);
        GroundHit g; groundAt(WLD, wX(wp.x), wZ(wp.z), g, c.p.y); vec3 col = V(0.85f, 0, 0); float size = 0.7f;
        if (g.surf == SF_ROAD || g.surf == SF_CONCRETE) col = V(0.9f, 0, 0); else if (g.surf == SF_SAND) { col = V(0.8f, 1, 0); size = 0.75f; } else if (g.surf == SF_DIRT) { col = V(0.62f, 1, 0); size = 0.7f; } else if (g.surf == SF_SNOW) { col = V(0.98f, 0, 0); size = 0.7f; } else { col = V(0.6f, 0.6f, 0); size = 0.55f; }
        size *= sl < 0.4f ? 0.4f : 0.5f;   // plain dust trails stay lower and thinner than a slide's
        spawnPart(g.road ? 0 : 1, wp + V(0, 0.1f, 0), c.v * 0.15f + V(rnd(-0.6f, 0.6f), rnd(0.2f, 0.9f), rnd(-0.6f, 0.6f)), rnd(0.7f, 1.4f), size, col);
    }
}
static void partsUpdate(float dt) {
    for (size_t i = 0; i < g_parts.size();) { Part& p = g_parts[i]; p.life += dt; if (p.life >= p.max) { g_parts[i] = g_parts.back(); g_parts.pop_back(); continue; }
        if (p.kind >= 2) p.v.y -= 9.8f * dt; else p.v.y += 0.3f * dt; p.v = p.v * (1 - dt * (p.kind < 2 ? 1.1f : 0.3f)); p.p += p.v * dt; i++; }
}
// cars knocking props over, and the knocked ones tumbling about
static void knockProps(Car& c, bool player) {
    if (c.speed() < 1.5f) return; Rings cs; carCircles(c, cs); float r = cs.r;
    int ccx = (int)floor((g_ox + c.p.x) / CHUNK), ccz = (int)floor((g_oz + c.p.z) / CHUNK);
    for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
        auto it = WLD.chunks.find(ckey(ccx + dx, ccz + dz)); if (it == WLD.chunks.end() || it->second.lod != 0 || !it->second.data) continue; const ChunkData* d = it->second.data;
        float ox = (float)((ccx + dx) * (double)CHUNK - g_ox), oz = (float)((ccz + dz) * (double)CHUNK - g_oz);
        for (size_t i = 0; i < d->props.size(); i++) {
            const Prop& p = d->props[i]; vec3 pp = V(ox + p.x, p.y + PROP_HC[p.kind], oz + p.z); if (fabsf(pp.y - c.p.y) > 2.5f) continue;
            float hitR = r + PROP_R[p.kind]; int k = 0; for (; k < cs.n; k++) { float ex = pp.x - cs.p[k].x, ez = pp.z - cs.p[k].z; if (ex * ex + ez * ez < hitR * hitR) break; } if (k == cs.n) continue;
            u64 key = propKey(ccx + dx, ccz + dz, (int)i); if (g_pdyn.count(key)) continue;
            float spd = c.speed(); vec3 n = pp - c.p; n.y = 0; n = norm(n);
            PropDyn pd; pd.p = pp; pd.kind = p.kind; pd.t = 0; pd.q = qaxis(V(0, 1, 0), p.yaw); pd.home = V(ox + p.x, p.y, oz + p.z);
            float lift = p.kind == PR_HAY ? 0.12f : 0.2f; pd.v = c.v * (p.kind == PR_HAY ? 0.95f : 1.25f) + n * (2 + spd * 0.15f) + V(rnd(-1, 1), 2 + spd * lift, rnd(-1, 1));
            pd.w = V(rnd(-1, 1), rnd(-1, 1), rnd(-1, 1)) * (2 + spd * 0.35f); g_pdyn[key] = pd;
            c.v = c.v * (1 - PROP_MASS[p.kind] * clampf(1400 / c.st.mass, 0.1f, 1.6f));
            if (p.kind == PR_HAY) for (int q = 0; q < 7; q++) spawnPart(1, pp + V(rnd(-0.6f, 0.6f), rnd(-0.3f, 0.6f), rnd(-0.6f, 0.6f)), c.v * 0.4f + V(rnd(-2, 2), rnd(1, 4), rnd(-2, 2)), rnd(0.6f, 1.4f), 0.35f, V(0.85f, 1, 0));
            if (player) { static const char* NM[PR_COUNT] = { "CONE", "BARREL", "HAY BALE", "HYDRANT", "TRASH CAN", "MAILBOX", "PARKING METER", "BENCH", "STOP SIGN", "MAILBOX", "PICKET FENCE", "FARM FENCE", "SCARECROW", "SPEED LIMIT", "SPEED LIMIT", "BEND SIGN", "BEND SIGN", "BEND SIGN", "NEWSPAPERS", "TRASH", "ROADWORKS" }; static const float PTS[PR_COUNT] = { 30, 60, 90, 120, 50, 90, 60, 80, 80, 50, 25, 25, 150, 80, 80, 80, 50, 50, 70, 40, 70 };
                A.at(S_BUMP, pp - g_cam.pos, F.r, p.kind == PR_CONE ? 0.25f : p.kind == PR_HAY ? 0.55f : 0.45f, p.kind == PR_CONE ? 1.6f : p.kind == PR_HAY ? 0.7f : p.kind >= PR_HBOX ? 1.5f : 1.1f); chainAdd(NM[p.kind], PTS[p.kind], CH_SMASH); if (!g_cruise) SV.smashed++; }
        }
    }
    for (auto& kv : g_pdyn) { PropDyn& pd = kv.second; for (int k = 0; k < cs.n; k++) { vec3 e = pd.p - cs.p[k]; e.y = 0; float l = len(e); if (l > r + PROP_R[pd.kind] || fabsf(pd.p.y - c.p.y) > 2.5f) continue;   // knocked again
            vec3 rel = c.v - pd.v; if (dot(rel, e) <= 0.5f) continue; vec3 n = e * (1 / tmax(l, 0.01f)); pd.v += n * (dot(rel, n) * 1.3f) + V(0, 1.5f, 0); pd.w = pd.w + V(rnd(-3, 3), rnd(-3, 3), rnd(-3, 3)); break; } }
}
static void propsUpdate(float dt) {
    knockProps(g_pc, true); for (Agent& a : g_ag) { vec3 d = a.car.p - g_pc.p; if (len2d(d.x, d.z) < 120) knockProps(a.car, false); }
    // steam from the manholes
    { int cx = (int)floor(pWX() / CHUNK), cz = (int)floor(pWZ() / CHUNK); for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) { auto c = WLD.chunks.find(ckey(cx + dx, cz + dz)); if (c == WLD.chunks.end() || c->second.lod != 0 || !c->second.data) continue;
        for (const vec3& v : c->second.data->vents) { vec3 p = toLocal((cx + dx) * (double)CHUNK + v.x, v.y, (cz + dz) * (double)CHUNK + v.z); if (len2d(p.x - g_pc.p.x, p.z - g_pc.p.z) < 80 && rnd() < dt * 2.5f) spawnPart(0, p + V(rnd(-0.2f, 0.2f), 0.1f, rnd(-0.2f, 0.2f)), V(rnd(0, 0.4f), rnd(0.7f, 1.2f), rnd(-0.1f, 0.2f)), rnd(1.4f, 2.2f), 0.25f, V(0.95f, 0, 0)); } } }
    for (auto it = g_pdyn.begin(); it != g_pdyn.end();) {
        PropDyn& p = it->second; p.t += dt; vec3 d = p.p - g_pc.p; if (len2d(d.x, d.z) > 450) { it = g_pdyn.erase(it); continue; }   // far behind you: back where it was
        if (p.kind == PR_HYDRANT && p.t < 25) { int n = (int)(dt * 130 * tmin(1.0f, (25 - p.t) / 5) + rnd()); for (int k = 0; k < n; k++) spawnPart(3, p.home + V(rnd(-0.1f, 0.1f), 0.2f, rnd(-0.1f, 0.1f)), V(rnd(-1.1f, 1.1f), rnd(8, 12), rnd(-1.1f, 1.1f)), rnd(1.3f, 2.0f), 0.2f, V(0, 0, 0)); }   // the water main it stood on
        p.v.y -= 18 * dt; p.p += p.v * dt; float wl = len(p.w); if (wl > 1e-4f) p.q = qnorm(qmul(qaxis(p.w * (1 / wl), wl * dt), p.q));
        float rest = p.kind == PR_HAY ? 0.72f : p.kind == PR_BARREL ? 0.42f : 0.2f;   // roughly lying on its side
        if (p.kind >= PR_HYDRANT) rest = tmin(PROP_R[p.kind], 0.4f) * 0.5f + 0.06f;
        float gy = groundY(p.p.x, p.p.z, p.p.y) + rest;
        if (p.p.y < gy) { p.p.y = gy; if (p.v.y < 0) p.v.y *= -0.3f; float f = expf(-dt * 4); p.v.x *= f; p.v.z *= f; p.w = p.w * expf(-dt * 3); if (len(p.v) < 0.3f) p.v = V(0, 0, 0); }
        ++it;
    }
}
static void rebase() {
    vec3 p = g_pc.p; if (fabsf(p.x) < 1000 && fabsf(p.z) < 1000) return; float dx = floorf(p.x), dz = floorf(p.z); vec3 d = V(dx, 0, dz);
    g_ox += dx; g_oz += dz; g_pc.p -= d; g_pc.pp -= d; for (Agent& a : g_ag) { a.car.p -= d; a.car.pp -= d; } for (Part& q : g_parts) q.p -= d; for (Debris& q : g_debris) q.p -= d; for (auto& kv : g_pdyn) { kv.second.p -= d; kv.second.home -= d; }
    for (SkidQ& q : g_skids) { q.a -= d; q.b -= d; q.c -= d; q.d -= d; } for (int w = 0; w < 4; w++) g_pc.skidLast[w] -= d; for (Agent& a : g_ag) for (int w = 0; w < 4; w++) a.car.skidLast[w] -= d; g_cam.pos -= d; g_cam.look -= d;
}
static float g_acc;
// Physics runs at a fixed 120 Hz. Drawing blends each car between its last two physics steps, so the motion stays
// smooth on any refresh rate (a 144 or 165 Hz screen would otherwise get 0, 1 or 2 steps a frame and judder).
struct PoseKeep { Car* c; vec3 p; quat q, vq; float tr; };
static std::vector<PoseKeep> g_poseKeep;
static quat qblend(quat a, quat b, float t) { if (a.w * b.w + a.x * b.x + a.y * b.y + a.z * b.z < 0) { b.w = -b.w; b.x = -b.x; b.y = -b.y; b.z = -b.z; } quat r = { a.w + (b.w - a.w) * t, a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t }; return qnorm(r); }
static void blendPose(Car& c, float t) {
    vec3 d = c.p - c.pp; if (!(d.x * d.x + d.y * d.y + d.z * d.z < 9)) return;   // it was just put somewhere new: no blending across the jump
    PoseKeep k = { &c, c.p, c.q, c.vq, c.trYaw }; g_poseKeep.push_back(k);
    c.p = c.pp + d * t; c.q = qblend(c.pq, c.q, t); c.vq = qblend(c.pvq, c.vq, t); c.trYaw = c.pTrYaw + wrapAngle(c.trYaw - c.pTrYaw) * t;
}
// a car on the hook and other players' cars aren't moved by the physics steps, so they are drawn where they are
static void interpBegin() { g_poseKeep.clear(); float t = clampf(g_acc * 120.0f, 0, 1); blendPose(g_pc, t); for (Agent& a : g_ag) if (a.role != ROLE_NET && !a.towed) blendPose(a.car, t); }
static void interpEnd() { for (const PoseKeep& k : g_poseKeep) { k.c->p = k.p; k.c->q = k.q; k.c->vq = k.vq; k.c->trYaw = k.tr; } g_poseKeep.clear(); }
static void physics(float dt, const CarInput& pin, bool frozen) {
    std::vector<CarInput> ins(g_ag.size()); for (size_t i = 0; i < g_ag.size(); i++) ins[i] = agentInput(g_ag[i], dt, frozen);
    const float h = 1.0f / 120; g_acc += dt; int n = 0; float worst = 0, hurt = 0; vec3 hitAt = g_pc.p;   /* worst: how loud. hurt: how much of it you felt */
    std::vector<float> dist(g_ag.size()); for (size_t i = 0; i < g_ag.size(); i++) { vec3 d = g_ag[i].car.p - g_pc.p; dist[i] = len2d(d.x, d.z); }
    std::vector<float> aw(g_ag.size(), 0.0f); std::vector<vec3> aat(g_ag.size()); int hitWho = -1; float hitWhoW = 0;   // each car's hardest knock this frame, for dents
    auto knock = [&](size_t i, float w, vec3 at) { if (w > aw[i]) { aw[i] = w; aat[i] = at; } };
    std::vector<float> far_(g_ag.size(), NOY);   // cars out past the fully loaded chunks run on their route's own height, so they don't fall off bridges
    for (size_t i = 0; i < g_ag.size(); i++) { const Agent& a = g_ag[i]; if (dist[i] < 200 || a.path.p.size() < 3) continue; double wx = wX(a.car.p.x), wz = wZ(a.car.p.z); if (a.path.d2(a.drv.idx, wx, wz) < 400) far_[i] = a.path.at(a.path.project(wx, wz, a.drv.idx)).y; }
    while (g_acc >= h && n < 10) {
        g_acc -= h; n++; g_pc.savePrev(); for (Agent& a : g_ag) a.car.savePrev();
        if (!frozen) { carStep(g_pc, pin, WLD, g_ox, g_oz, h); float w = collideStatic(g_pc, WLD, g_ox, g_oz); hurt = tmax(hurt, w); if (w > worst) { worst = w; hitAt = g_pc.p + g_pc.fwd() * (CARS[g_pc.id].len * 0.45f); } }
        for (size_t i = 0; i < g_ag.size(); i++) { Agent& a = g_ag[i]; if ((frozen && a.role == ROLE_RACER) || a.role == ROLE_NET || a.towed) continue; g_farRoad = far_[i]; carStep(a.car, ins[i], WLD, g_ox, g_oz, h); g_farRoad = NOY; if (dist[i] < 110 && (n & 1)) { float w = collideStatic(a.car, WLD, g_ox, g_oz, isHeavy(a.car.id) ? 0.4f : 0.0f); knock(i, w, a.car.p + a.car.fwd() * (CARS[a.car.id].len * 0.45f)); } }
        for (size_t i = 0; i < g_ag.size(); i++) { if (g_ag[i].towed || dist[i] > 7.3f + tailOf(g_pc.id) + tailOf(g_ag[i].car.id)) continue; float w = collideCars(g_pc, g_ag[i].car); vec3 at = (g_pc.p + g_ag[i].car.p) * 0.5f; knock(i, w * crashShare(g_ag[i].car, g_pc), at); hurt = tmax(hurt, w * crashShare(g_pc, g_ag[i].car)); if (w > hitWhoW) { hitWhoW = w; hitWho = (int)i; } if (w > worst) { worst = w; hitAt = at; } }
        for (size_t i = 0; i < g_ag.size(); i++) for (size_t j = i + 1; j < g_ag.size(); j++) { if (g_ag[i].role == ROLE_NET || g_ag[j].role == ROLE_NET) continue; vec3 d = g_ag[i].car.p - g_ag[j].car.p; float rr = 3.3f + tailOf(g_ag[i].car.id) + tailOf(g_ag[j].car.id); if (d.x * d.x + d.z * d.z < rr * rr) { Car &ca = g_ag[i].car, &cb = g_ag[j].car; float w = collideCars(ca, cb); vec3 at = (ca.p + cb.p) * 0.5f; knock(i, w * crashShare(ca, cb), at); knock(j, w * crashShare(cb, ca), at); } }
    }
    if (g_acc > h) g_acc = 0; towUpdate(dt);
    // damage: dents where it hit, and less of everything as the car gets battered
    damageCar(g_pc, hitAt, hurt, g_god || g_race.on);
    if (g_pc.hp <= 0 && !g_god && g_wreckT <= 0) { g_forceWreck = true; }
    for (size_t i = 0; i < g_ag.size(); i++) { Agent& a = g_ag[i]; if (aw[i] < 3.5f || a.role == ROLE_NET) continue; damageCar(a.car, aat[i], a.role == ROLE_COP ? 3.5f + (aw[i] - 3.5f) * 0.35f : aw[i], a.role == ROLE_RACER);   // police cars are reinforced
        if (a.role == ROLE_TRAFFIC && a.car.hp <= 0 && a.burnT <= 0) { a.burnT = 0.001f; sparks(a.car.p, V(0, 1, 0), 30); throwRider(a.car); } }
    static float offCool; offCool -= dt;
    if (hitWho >= 0 && hitWhoW > 4 && offCool <= 0 && !g_race.on) { offCool = 1.5f; int role = g_ag[hitWho].role; if (role == ROLE_COP) offence("RAMMED A POLICE CAR", 1.5f); else if (role == ROLE_TRAFFIC) offence("HIT A CAR", 0.8f); }
    static float hitCool; hitCool -= dt;
    if (worst > 2.0f && hitCool <= 0) { hitCool = 0.15f; A.at(worst > 6 ? S_HIT : S_BUMP, hitAt - g_cam.pos, F.r, clampf(worst / 12, 0.15f, 0.9f)); if (worst > 4) sparks(hitAt, norm(g_pc.v * -1.0f + V(0, 1, 0)), (int)clampf(worst * 2, 4, 30)); g_cam.shake = tmax(g_cam.shake, clampf(worst / 10, 0, 1.2f)); if (hurt > 7) chainBank(true); }
}
static void chainUpdate(float dt) {
    float spd = g_pc.speed(); vec3 f = g_pc.fwd(); vec3 vh = V(g_pc.v.x, 0, g_pc.v.z); float ang = 0;
    if (len(vh) > 5) ang = acosf(clampf(dot(norm(vh), norm(V(f.x, 0, f.z))), -1, 1));
    if (spd > 11 && ang > 0.3f && ang < 1.9f && g_pc.wheelsDown >= 3) chainAdd("DRIFT", dt * spd * ang * 7, CH_DRIFT);
    static float airMax; if (g_pc.wheelsDown == 0 && !g_pc.tumbling) airMax = g_pc.airT; else { if (airMax > 0.5f && g_pc.up().y > 0.6f) { chainAdd("BIG AIR", airMax * 200, CH_AIR); A.ui(S_POP, 0.3f); } airMax = 0; }
    if (g_pc.flipsLanded > 0) { int fl = g_pc.flipsLanded; g_pc.flipsLanded = 0; char b[32]; if (fl > 1) snprintf(b, sizeof b, "%dX FLIP", fl); else snprintf(b, sizeof b, "FLIP"); chainAdd(b, 450.0f * fl * fl, CH_AIR); A.ui(S_POP, 0.45f, 0.8f); g_pc.nitro = tmin(g_pc.st.nitroCap, g_pc.nitro + 0.9f * fl); }
    if (spd > 52) chainAdd("TOP SPEED", dt * 30, CH_SPEED);
    for (Agent& a : g_ag) {
        if (a.role != ROLE_TRAFFIC) continue; vec3 d = a.car.p - g_pc.p; float dist = len2d(d.x, d.z); float rel = len(g_pc.v - a.car.v);
        if (a.nearT == 0 && dist < 4.3f && spd > 17 && rel > 10 && a.car.lastHit > 1 && g_pc.lastHit > 1) a.nearT = 0.01f;
        if (a.nearT > 0) { a.nearT += dt; if (a.car.lastHit < 0.3f) a.nearT = -3; else if (dist > 9) { chainAdd("NEAR MISS", 160, CH_NEAR); A.ui(S_POP, 0.35f, 1.2f); a.nearT = -3; g_pc.nitro = tmin(g_pc.st.nitroCap, g_pc.nitro + 0.4f); } }
        else if (a.nearT < 0) a.nearT = tmin(0.0f, a.nearT + dt);
    }
    g_chain.flash = tmax(0.0f, g_chain.flash - dt * 3); if (g_chain.pts > 0) { g_chain.idle += dt; if (g_chain.idle > 2.6f) chainBank(false); }
}

// ------------------------------------------------------------------ race logic
static void raceUpdate(float dt) {
    if (!g_race.on) return; RaceRun& r = g_race; const Path& P = r.d.path;
    if (r.phase == 0) {
        float before = r.cd; r.cd -= dt; for (int k = 3; k >= 1; k--) if (before > k && r.cd <= k) A.ui(S_BEEP, 0.5f);
        if (r.cd <= 0) { r.phase = 1; A.ui(S_GO, 0.6f); }
        return;
    }
    r.t += dt;
    if (freeRace()) {   // CHECKPOINT and BLITZ: reach each checkpoint by any road you like
        int n = (int)r.d.cpts.size(); float leg = (float)r.d.len / n;
        auto cpDist = [&](double x, double z, int cp) { const DP& c = r.d.cpts[tmin(cp, n - 1)]; return (float)sqrt((c.x - x) * (c.x - x) + (c.z - z) * (c.z - z)); };
        if (!r.pFinished && !r.timeUp) {
            float dd = cpDist(pWX(), pWZ(), r.nextCp); r.pProg = r.nextCp * leg + tmax(0.0f, leg - dd);
            r.pIdx = P.nearestL(pWX(), pWZ(), r.pIdx, 30, false);
            if (dd < 20) { r.nextCp++; if (r.nextCp == n) { r.pFinished = true; r.finT = r.t; r.phase = 2; A.ui(S_WIN, 0.5f); } else { A.ui(S_CHECK, 0.45f); if (r.limit > 0) { char b[32]; snprintf(b, sizeof b, "CHECKPOINT %d/%d", r.nextCp, n); toast(b, "", ORANGE, 0, 1.2f); } } }
            if (r.limit > 0 && r.t >= r.limit && !r.pFinished) { r.timeUp = true; r.phase = 2; A.ui(S_LOSE, 0.6f); }
        } else r.resT += dt;
        int ahead = 0;
        for (Agent& a : g_ag) {
            if (!rival(a)) continue; a.prog = raceProg(wX(a.car.p.x), wZ(a.car.p.z), a.idx, a.lastS, a.lap);
            if (!a.finished) { float d = cpDist(wX(a.car.p.x), wZ(a.car.p.z), a.cpN); if (d < 22) { a.cpN++; if (a.cpN >= n) { a.finished = true; a.finishT = r.t; } } }
            a.prog = a.cpN * leg + (a.finished ? 0.0f : tmax(0.0f, leg - cpDist(wX(a.car.p.x), wZ(a.car.p.z), a.cpN)));
            if (a.finished && (!r.pFinished || a.finishT < r.finT)) ahead++; else if (!a.finished && !r.pFinished && a.prog > r.pProg) ahead++;
            if (a.role == ROLE_NET) continue; DP q = a.path.p[a.drv.idx]; double ddx = q.x - wX(a.car.p.x), ddz = q.z - wZ(a.car.p.z);
            if (a.car.upsideT > 2 || a.stuckT > 6 || ddx * ddx + ddz * ddz > 35 * 35 || a.car.p.y < -2) respawnRacer(a);
        }
        if (!r.pFinished) r.place = ahead + 1;
        if (r.phase == 2 && r.resT > 3.5f) { finishResults(); g_state = ST_RESULTS; g_stT = 0; }
        return;
    }
    if (!r.pFinished) {
        r.pProg = raceProg(pWX(), pWZ(), r.pIdx, r.pLastS, r.pLap);
        if (r.nextCp < (int)r.cps.size() && r.pProg >= r.cps[r.nextCp]) { r.nextCp++; if (r.nextCp == (int)r.cps.size()) { r.pFinished = true; r.finT = r.t; r.phase = 2; A.ui(S_WIN, 0.5f); } else A.ui(S_CHECK, 0.45f); }
        DP a = P.p[r.pIdx], b = P.p[tmin(r.pIdx + 2, (int)P.p.size() - 1)]; vec3 dir = norm(V((float)(b.x - a.x), 0, (float)(b.z - a.z)));
        if (dot(g_pc.v, dir) < -4) r.wrongT += dt; else r.wrongT = tmax(0.0f, r.wrongT - dt * 2);
        double dx = a.x - pWX(), dz = a.z - pWZ(); if (dx * dx + dz * dz > 45 * 45) r.offT += dt; else r.offT = 0;
        if (r.offT > 5) { r.offT = 0; resetPlayer("BACK ON TRACK"); }
    } else r.resT += dt;
    int ahead = 0; float lead = r.pProg;
    for (Agent& a : g_ag) {
        if (!rival(a)) continue; a.prog = raceProg(wX(a.car.p.x), wZ(a.car.p.z), a.idx, a.lastS, a.lap); lead = tmax(lead, a.prog);
        if (!a.finished && a.prog >= r.total) { a.finished = true; a.finishT = r.t; }
        if (a.finished && (!r.pFinished || a.finishT < r.finT)) ahead++; else if (!a.finished && !r.pFinished && a.prog > r.pProg) ahead++;
        if (a.role == ROLE_NET) continue; DP q = a.path.p[a.drv.idx]; double ddx = q.x - wX(a.car.p.x), ddz = q.z - wZ(a.car.p.z);
        if (a.car.upsideT > 2 || a.stuckT > 6 || ddx * ddx + ddz * ddz > 35 * 35 || a.car.p.y < -2) respawnRacer(a);
    }
    if (!r.pFinished) r.place = ahead + 1;
    if (r.phase == 2 && r.resT > 3.5f) { finishResults(); g_state = ST_RESULTS; g_stT = 0; }
}

// ------------------------------------------------------------------ building the picture
static void setCamera(vec3 pos, vec3 look, float fov) {
    g_camL = pos; vec3 f = norm(look - pos); vec3 c = cross(f, V(0, 1, 0)); vec3 r = len(c) < 1e-3f ? V(1, 0, 0) : norm(c); vec3 u = cross(r, f);
    F.f = f; F.r = r; F.u = u; F.ty = tanf(fov * 0.5f); F.tx = F.ty * R.W / (float)tmax(1, R.H);
    F.camTex = V((float)wrap8k(g_ox + pos.x), pos.y, (float)wrap8k(g_oz + pos.z));
}
static void setSky() {
    Sky s = skyAt(todNow()); F.fogCol = s.fog; F.skyTop = s.top; F.night = s.night; F.sun = s.sun; F.amb = s.amb; F.sunCol = s.sunCol; F.ground = s.ground;
    F.shadowK = s.sun.y > 0.03f ? 1.0f : 0.0f; F.exposure = s.exposure; F.clouds = 0.45f + 0.25f * sinf(g_t * 0.01f);
    F.fogD = 1350; F.drawDist = (World::COARSE_R - 0.6f) * CHUNK; F.vignette = 0.38f; F.sat = 1.1f; F.bloom = 0.45f; F.palette = PALETTE_K[cfg.palette]; F.vertexLit = cfg.light ? 0.0f : 1.0f;
    F.normal = (float)cfg.gfx; if (cfg.gfx) { F.palette = 0; F.vertexLit = 0; F.vignette = 0.12f; F.sat = 1.06f; F.bloom = 0.22f; }
    if (noirOn()) { F.fogD = 950; F.vignette = 0.75f; F.sat = 1.18f; F.bloom = 0.6f; F.clouds = 0.25f; }
    wxSky(); F.shadowR = 95; F.shadowC = g_pc.p + g_pc.fwd() * 25 - g_camL;
}
static void addWorld() {
    double cwx = g_ox + g_camL.x, cwz = g_oz + g_camL.z; vec3 fh = V(F.f.x, 0, F.f.z); float fl = len(fh); if (fl > 0.05f) fh = fh * (1 / fl);
    vec3 sc = F.shadowC + g_camL;
    for (auto& kv : WLD.chunks) {
        Chunk& c = kv.second; if (!c.mesh.count) continue; double ox = c.cx * (double)CHUNK, oz = c.cz * (double)CHUNK; float rx = (float)(ox - cwx), rz = (float)(oz - cwz);
        vec3 ctr = V(rx + 80, 0, rz + 80); float d = len2d(ctr.x, ctr.z); if (d > F.drawDist + 130) continue;
        if (fl > 0.05f && d > 140) { float along = dot(ctr, fh); if (along < -120) continue; float lat = fabsf(ctr.x * fh.z - ctr.z * fh.x); if (along > 0 && lat > along * F.tx * 1.15f + 130) continue; }
        MeshDraw m; m.m = &c.mesh; m.off[0] = rx; m.off[1] = -g_camL.y; m.off[2] = rz; m.texo[0] = (float)wrap8k(ox); m.texo[1] = 0; m.texo[2] = (float)wrap8k(oz);
        float sx = (float)(ox + 80 - (g_ox + sc.x)), sz = (float)(oz + 80 - (g_oz + sc.z)); m.shadow = c.lod == 0 && len2d(sx, sz) < F.shadowR + 120; F.meshes.push_back(m);
    }
}
static void addLamps() {
    if (F.night < 0.12f) return; double cwx = g_ox + g_camL.x, cwz = g_oz + g_camL.z;
    for (auto& kv : WLD.chunks) {
        const Chunk& c = kv.second; if (c.lod != 0 || !c.data || c.data->lamps.empty()) continue; double ox = c.cx * (double)CHUNK, oz = c.cz * (double)CHUNK;
        if (len2d((float)(ox + 80 - cwx), (float)(oz + 80 - cwz)) > 720) continue;
        for (const Lamp& l : c.data->lamps) { vec3 lp = toLocal(ox + l.x, l.y, oz + l.z); vec3 rel = lp - g_camL; float d = len(rel); if (d > 650 || dot(rel, F.f) < -10) continue;
            vec3 col = l.kind ? V(0.2f, 0.85f, 0.8f) : V(1.0f, 0.66f, 0.32f); glowDisc(lp, (l.kind ? 0.6f : 0.8f) * (1 + d / 300), col, (int)(16 * F.night) + 1);
            if (d < 240) { Light L; L.pos = rel; L.radius = l.kind ? 14.0f : 20.0f; L.col = col * (2.4f * F.night); F.lights.push_back(L); } }
    }
}
static void addParticles() {
    std::vector<std::pair<float, int>> order; for (size_t i = 0; i < g_parts.size(); i++) { vec3 d = g_parts[i].p - g_camL; order.push_back(std::make_pair(-dot(d, d), (int)i)); } std::sort(order.begin(), order.end());
    for (auto& o : order) {
        const Part& p = g_parts[o.second]; float k = p.life / p.max;
        if (p.kind == 2) { glowDisc(p.p, 0.09f, V(1.0f, 0.65f, 0.25f) * (1 - k), 70); continue; }
        if (p.kind == 3) { glowDisc(p.p, 0.2f, V(0.6f, 0.75f, 0.85f), 8); continue; }
        float sz = p.size * (1 + k * 2.8f), a = (1 - k) * (1 - k) * (p.kind == 0 ? 0.18f : 0.22f); vec3 c = p.p - g_camL; vec3 rr = F.r * sz, uu = F.u * sz; u8 m = (u8)(128 + clampf(a, 0, 1) * 127); const int S = 8;
        for (int i = 0; i < S; i++) { float a0 = i * 2 * PI / S, a1 = (i + 1) * 2 * PI / S; vec3 p0 = c + rr * cosf(a0) + uu * sinf(a0), p1 = c + rr * cosf(a1) + uu * sinf(a1);
            pushV(F.glow, c, V(0, 1, 0), 1, p.col.x, p.col.y, m); pushV(F.glow, p0, V(0, 1, 0), 0, p.col.x, p.col.y, m); pushV(F.glow, p1, V(0, 1, 0), 0, p.col.x, p.col.y, m); }
    }
}
// chevrons lying on the road along a route, pointing the way
static void addChevrons(const std::vector<DP>& pts, int from, int count, vec3 col, int strength, int every) {
    int n = (int)pts.size(); for (int i = tmax(from, 1); i < tmin(n - 1, from + count); i++) {
        if (i % every) continue; DP a = pts[i - 1], b = pts[i + 1]; vec3 d = V((float)(b.x - a.x), 0, (float)(b.z - a.z)); if (len(d) < 0.1f) continue; d = norm(d); vec3 s = V(-d.z, 0, d.x);
        vec3 c = toLocal(pts[i].x, 0, pts[i].z); GroundHit g; bool near_ = groundAt(WLD, pts[i].x, pts[i].z, g, pts[i].y != NOY ? pts[i].y + 1 : NOY); c.y = (near_ || pts[i].y == NOY ? g.h : pts[i].y) + 0.18f; float fadeK = 1 - clampf((float)(i - from) / count, 0, 1); vec3 cc = col * (0.3f + 0.7f * fadeK);
        for (int sd = -1; sd <= 1; sd += 2) { vec3 tip = c + d * 1.2f, back = c - d * 0.6f + s * (1.6f * sd); vec3 tip2 = tip - d * 0.9f, back2 = back - d * 0.9f; vec3 q[4] = { tip - g_camL, back - g_camL, back2 - g_camL, tip2 - g_camL }; u8 m = (u8)strength;
            pushV(F.glow, q[0], V(0, 1, 0), cc.x, cc.y, cc.z, m); pushV(F.glow, q[1], V(0, 1, 0), cc.x, cc.y, cc.z, m); pushV(F.glow, q[2], V(0, 1, 0), cc.x, cc.y, cc.z, m);
            pushV(F.glow, q[0], V(0, 1, 0), cc.x, cc.y, cc.z, m); pushV(F.glow, q[2], V(0, 1, 0), cc.x, cc.y, cc.z, m); pushV(F.glow, q[3], V(0, 1, 0), cc.x, cc.y, cc.z, m); }
    }
}
static void addMarkers() {
    for (const Poi& p : g_pois) {
        vec3 b = toLocal(p.x, p.y, p.z); vec3 rel = b - g_camL; float d = len2d(rel.x, rel.z); if (d > 1500) continue; vec3 col = V(poiCol(p.type).r, poiCol(p.type).g, poiCol(p.type).b);
        bool found = SV.found.count(poiKey(p.ci, p.cj)) != 0; if (p.type == POI_TRAP) { if (d < 300) glowRing(b + V(0, 0.15f, 0), 7.5f, 8.3f, col, 14, g_t * 0.3f); continue; }
        if ((g_race.on || g_cruise) && p.type == POI_RACE) continue;
        glowBeam(b, 1.6f, found ? 90.0f : 45.0f, col, found ? 10 : 5);
        if (d < 260) glowRing(b + V(0, 0.15f, 0), p.type == POI_GARAGE ? 8.0f : 6.0f, p.type == POI_GARAGE ? 9.0f : 7.0f, col, 18, g_t * 0.5f);
    }
    if (SV.hasWp) { vec3 b = toLocal(SV.wpx, roadY(SV.wpx, SV.wpz), SV.wpz); glowBeam(b, 2.2f, 160, V(1.0f, 0.85f, 0.25f), 12); }
    if (SV.hasWp && !g_race.on && g_gps.pts.size() > 2) addChevrons(g_gps.pts, g_gps.idx + 2, 60, V(0.3f, 0.8f, 1.0f), 22, 3);
    if (freeRace()) {   // a tall beacon on the next checkpoint, a dim one on the one after: the roads between are yours to pick
        int n = (int)g_race.d.cpts.size();
        for (int k = 1; k >= 0; k--) { int c = g_race.nextCp + k; if (c >= n) continue; const DP& p = g_race.d.cpts[c]; vec3 b = toLocal(p.x, p.y != NOY ? p.y : roadY(p.x, p.z), p.z); bool fin = c == n - 1;
            vec3 col = fin ? V(1, 1, 1) : V(1.0f, 0.6f, 0.15f); glowBeam(b, k ? 1.4f : 3.0f, k ? 70.0f : 220.0f, col, k ? 6 : 24);
            if (!k) { glowRing(b + V(0, 0.2f, 0), 17.0f, 19.0f, col, 26, g_t * 0.8f); glowRing(b + V(0, 0.2f, 0), 9.0f, 10.0f, col, 14, -g_t * 0.6f); } }
        if (g_race.phase == 0) { double x, z; float yaw, y; raceSpot(g_race.S0, 0, x, z, yaw, y); glowGate(toLocal(x, y, z), dirFrom(yaw, 0), 9, V(0.3f, 1.0f, 0.4f), 22); }
    } else if (g_race.on) {
        const Path& P = g_race.d.path; addChevrons(P.p, g_race.pIdx + 3, 50, V(1.0f, 0.55f, 0.12f), 20, 4);
        if (g_race.nextCp < (int)g_race.cps.size()) { float s = g_race.S0 + g_race.cps[g_race.nextCp]; double x, z; float yaw, y; raceSpot(s, 0, x, z, yaw, y); bool fin = g_race.nextCp == (int)g_race.cps.size() - 1;
            glowGate(toLocal(x, y, z), dirFrom(yaw, 0), 9, fin ? V(1, 1, 1) : V(1.0f, 0.6f, 0.15f), 26); }
        if (g_race.phase == 0) { double x, z; float yaw, y; raceSpot(g_race.S0, 0, x, z, yaw, y); glowGate(toLocal(x, y, z),dirFrom(yaw, 0), 9, V(0.3f, 1.0f, 0.4f), 22); }
    }
}
static bool g_hideCar;   // the self-test's photographs of details: the player's car would be in the way
static void addCars(bool night) {
    if (!g_hideCar) drawCar(g_pc, g_pmodel, night, true, g_wreckT > 0 ? 1.0f : 0.0f, g_wreckT > 0); drawDebris(); drawSkids(); drawProps(); drawMovers(); drawGhost();
    for (const Agent& a : g_ag) { vec3 d = a.car.p - g_camL; float l = len(d); if (l > 700 || (dot(d, F.f) < -6 - tailOf(a.car.id) && l > 10 + tailOf(a.car.id))) continue; drawCar(a.car, a.model, night, false, a.burnT > 0 ? 1.0f : 0.0f, a.burnT > 0);
        if (a.role == ROLE_COP && a.burnT <= 0) drawCopLights(a); if (a.burnT <= 0) drawBeacons(a.car, a.siren); if (l < 200) damageFire(a.car); }
    damageFire(g_pc); if (g_wreckT <= 0) drawBeacons(g_pc, g_siren);
}
static void sceneCommon(bool cars) {
    setSky(); addWorld(); addLamps(); addMarkers(); if (cars) addCars(F.night > 0.35f);
    F.dynShadowN = F.dyn.size();   // the flat billboards below cast no shadows
    g_hideCarGrass = g_hideCar || !cars; drawGrass(); drawFlowers(); drawSignals(); drawSprites(); if (cars && F.dyn.size() < 780000) drawPeds();
    addParticles(); wxDraw(); if (cars) { drawStrips(); jobMarker(); }
    if (F.night > 0.35f || g_wx.cloud > 0.9f || g_wx.fog > 0.4f) { vec3 f = g_pc.fwd(), r = g_pc.right(), u = g_pc.up(); LampP L = lampsOf(g_pc.id);
        for (int s = 0; s < 2; s++) { F.hlPos[s] = g_pc.p + f * (L.hz + 0.05f) + r * ((s ? 1 : -1) * L.hx) + u * (L.hy - g_pc.st.cgH) - g_camL; F.hlDir[s] = norm(f - u * 0.06f); } F.hlOn = 1; }
    else F.hlOn = 0;
}

// ------------------------------------------------------------------ HUD pieces
static void drawToasts(float dt) {
    float y = 70.0f * S1;
    for (size_t i = 0; i < g_toasts.size();) {
        Toast& t = g_toasts[i]; t.t += dt; if (t.t > t.dur) { g_toasts.erase(g_toasts.begin() + i); continue; }
        float a = smooth(0, 0.15f, t.t) * (1 - smooth(t.dur - 0.4f, t.dur, t.t)); int k = t.big ? 3 * S1 : 2 * S1; float w = (float)tmax(Ui::width(t.text, k), Ui::width(t.sub, S1)) + 30.0f * S1;
        float x = (U.W - w) / 2 + (1 - smooth(0, 0.2f, t.t)) * 40 * S1; float h = 10.0f * k + (t.sub[0] ? 14.0f * S1 : 0) + 10.0f * S1;
        U.slant(x, y, w, h, fade(PANEL, a), fade(t.col, a)); U.text(x + 18 * S1, y + 5 * S1, t.text, fade(t.col, a), k); if (t.sub[0]) U.text(x + 18 * S1, y + 5 * S1 + 10 * k + 2 * S1, t.sub, fade(GREY, a), S1);
        y += h + 6 * S1; i++;
    }
}
static bool clipSeg(float& x0, float& y0, float& x1, float& y1, float l, float t, float r, float b) {
    float dx = x1 - x0, dy = y1 - y0, u0 = 0, u1 = 1; float p[4] = { -dx, dx, -dy, dy }, q[4] = { x0 - l, r - x0, y0 - t, b - y0 };
    for (int i = 0; i < 4; i++) { if (p[i] == 0) { if (q[i] < 0) return false; continue; } float u = q[i] / p[i]; if (p[i] < 0) { if (u > u1) return false; if (u > u0) u0 = u; } else { if (u < u0) return false; if (u < u1) u1 = u; } }
    float ax = x0, ay = y0; x0 = ax + dx * u0; y0 = ay + dy * u0; x1 = ax + dx * u1; y1 = ay + dy * u1; return true;
}
static void clipRect(float x, float y, float w, float h, float l, float t, float r, float b, Col c) { float x0 = tmax(x, l), y0 = tmax(y, t), x1 = tmin(x + w, r), y1 = tmin(y + h, b); if (x1 > x0 && y1 > y0) U.rect(x0, y0, x1 - x0, y1 - y0, c); }
// maps are printed: the land as pale washes on the paper, the roads in ink, the big roads in vermillion
static Col tileCol(u32 c, float k) { (void)k; return lerpc(PAPER2, C((c & 255) / 255.0f, ((c >> 8) & 255) / 255.0f, ((c >> 16) & 255) / 255.0f, 1), 0.2f); }
static Col roadCol(int kind) { return isRaised(kind) ? C(0.74f, 0.17f, 0.08f) : kind == 1 ? C(0.08f, 0.07f, 0.06f) : kind == 3 ? C(0.42f, 0.36f, 0.28f) : C(0.25f, 0.22f, 0.18f); }
static void poiIcon(float x, float y, int type, float s, Col c) {
    Col k = C(0, 0, 0, c.a * 0.8f);
    if (type == POI_RACE) { U.rect(x - s * 0.7f, y - s, s * 0.22f, s * 2, k); U.rect(x - s * 0.6f, y - s * 1.0f, s * 0.15f, s * 2, c); U.tri(x - s * 0.5f, y - s, x + s * 0.9f, y - s * 0.55f, x - s * 0.5f, y - s * 0.1f, c); }
    else if (type == POI_GARAGE) { U.rect(x - s - 1, y - s - 1, s * 2 + 2, s * 2 + 2, k); U.rect(x - s, y - s, s * 2, s * 2, c); U.rect(x - s * 0.5f, y - s * 0.1f, s, s * 1.1f, k); }
    else if (type == POI_TRAP) { U.quad(x, y - s * 1.2f, x + s * 1.2f, y, x, y + s * 1.2f, x - s * 1.2f, y, k); U.quad(x, y - s, x + s, y, x, y + s, x - s, y, c); }
    else { U.disc(x, y, s * 1.1f, k, 12); U.disc(x, y, s * 0.9f, c, 12); U.disc(x, y, s * 0.4f, k, 8); }
}
// fog of war on the full map: everything you haven't driven near is under drifting grey-brown cloud with an engraver's
// hatching, fading softly over the edge of what you've seen. Drawn on a grid of chunks (coarser as you zoom out), each
// corner as foggy as the share of unexplored ground round it, so the edge is a gradient, not stair steps.
static void drawFog(float x, float y, float w, float h, double cx, double cz, float mpp) {
    float l = x, t = y, r = x + w, b = y + h; int n = 0; while ((CHUNK << n) / mpp < 10.0f && n < 8) n++; int B = 1 << n; double cell = (double)CHUNK * B; float cpx = (float)(cell / mpp);
    std::unordered_map<u64, int> cnt; for (u64 k : WLD.explored) cnt[ckey(fdiv(ckx(k), B), fdiv(ckz(k), B))]++;
    auto seen = [&](int i, int j) { auto it = cnt.find(ckey(i, j)); return it == cnt.end() ? 0.0f : tmin(1.0f, it->second / (float)(B * B) * (n ? 2.5f : 1.0f)); };
    int i0 = (int)floor((cx - w * 0.5 * mpp) / cell) - 1, i1 = (int)floor((cx + w * 0.5 * mpp) / cell) + 1, j0 = (int)floor((cz - h * 0.5 * mpp) / cell) - 1, j1 = (int)floor((cz + h * 0.5 * mpp) / cell) + 1;
    int NI = i1 - i0 + 2, NJ = j1 - j0 + 2; std::vector<float> fogC((size_t)NI * NJ);
    for (int j = 0; j < NJ; j++) for (int i = 0; i < NI; i++) { int ci = i0 + i, cj = j0 + j;   // corner (ci,cj) touches cells (ci-1..ci, cj-1..cj)
        float s = (seen(ci - 1, cj - 1) + seen(ci, cj - 1) + seen(ci - 1, cj) + seen(ci, cj)) * 0.25f; float f = tmin(1.0f, (1 - s) * 1.8f); fogC[(size_t)j * NI + i] = f * f * (3 - 2 * f); }
    auto SX = [&](double wx) { return x + w * 0.5f + (float)((wx - cx) / mpp); }; auto SY = [&](double wz) { return y + h * 0.5f + (float)((wz - cz) / mpp); };
    auto fogCol = [&](int ci, int cj, float a) {   // mottled like cloud: slow value noise over the corner grid, in world terms
        double wx = ci * cell, wz = cj * cell; float nz = 0.5f + 0.5f * sinf((float)(wx * 0.0011 + wz * 0.0007)) * cosf((float)(wz * 0.0013 - wx * 0.0004)) + (hash2(ci, cj, 77) % 100) / 100.0f * 0.25f - 0.12f;
        Col c = lerpc(C(0.43f, 0.40f, 0.35f, 1), C(0.62f, 0.58f, 0.50f, 1), clampf(nz, 0, 1)); c.a = a * 0.94f; return c; };
    float ox = SX(0), oy = SY(0), sp = tmax(7.0f * S1, 9.0f); Col hatch = C(0.16f, 0.14f, 0.12f, 0.22f);
    for (int j = 0; j < NJ - 1; j++) for (int i = 0; i < NI - 1; i++) {
        float f00 = fogC[(size_t)j * NI + i], f10 = fogC[(size_t)j * NI + i + 1], f01 = fogC[(size_t)(j + 1) * NI + i], f11 = fogC[(size_t)(j + 1) * NI + i + 1];
        int ci = i0 + i, cj = j0 + j; if (seen(ci, cj) < 0.5f) f00 = f10 = f01 = f11 = 1;   // uncharted ground is solid fog; the fade happens over the charted side
        if (f00 + f10 + f01 + f11 < 0.01f) continue;
        float x0 = SX(ci * cell), y0 = SY(cj * cell), x1 = x0 + cpx, y1 = y0 + cpx; if (x1 < l || y1 < t || x0 > r || y0 > b) continue;
        // clip the cell to the map, interpolating the corner fog to the clipped corners
        float cx0 = tmax(x0, l), cy0 = tmax(y0, t), cx1 = tmin(x1, r), cy1 = tmin(y1, b);
        auto fogAt = [&](float px, float py) { float u = (px - x0) / cpx, v = (py - y0) / cpx; return (f00 * (1 - u) + f10 * u) * (1 - v) + (f01 * (1 - u) + f11 * u) * v; };
        Col c00 = fogCol(ci, cj, fogAt(cx0, cy0)), c10 = fogCol(ci + 1, cj, fogAt(cx1, cy0)), c01 = fogCol(ci, cj + 1, fogAt(cx0, cy1)), c11 = fogCol(ci + 1, cj + 1, fogAt(cx1, cy1));
        UiV a = { cx0, cy0, c00.r, c00.g, c00.b, c00.a }, bb = { cx1, cy0, c10.r, c10.g, c10.b, c10.a }, d = { cx1, cy1, c11.r, c11.g, c11.b, c11.a }, e = { cx0, cy1, c01.r, c01.g, c01.b, c01.a };
        U.v->push_back(a); U.v->push_back(bb); U.v->push_back(d); U.v->push_back(a); U.v->push_back(d); U.v->push_back(e);
        // the hatching: diagonal ink lines anchored to the world, only where it's properly fogged
        float fm = tmin(tmin(f00, f10), tmin(f01, f11)); if (fm < 0.6f) continue; Col hc = hatch; hc.a *= (fm - 0.6f) / 0.4f;
        float c0 = x0 + y0, kk = ceilf((c0 - (ox + oy)) / sp); for (float cc = ox + oy + kk * sp; cc < c0 + 2 * cpx; cc += sp) {
            float d0 = cc - c0; float ax, ay, bx, by; if (d0 <= cpx) { ax = x0 + d0; ay = y0; bx = x0; by = y0 + d0; } else { ax = x1; ay = y0 + d0 - cpx; bx = x0 + d0 - cpx; by = y1; }
            if (clipSeg(ax, ay, bx, by, l, t, r, b)) U.line(ax, ay, bx, by, 1.0f * S1, hc); }
    }
}
// north-up map around a world point: tiles, roads, route, points of interest. mpp = metres per pixel
static void drawMapArea(float x, float y, float w, float h, double cx, double cz, float mpp, bool exploredOnly, bool full) {
    float l = x, t = y, r = x + w, b = y + h; double halfW = w * 0.5 * mpp, halfH = h * 0.5 * mpp; float tilePx = CHUNK / mpp;
    auto S = [&](double wx, double wz, float& sx, float& sy) { sx = x + w * 0.5f + (float)((wx - cx) / mpp); sy = y + h * 0.5f + (float)((wz - cz) / mpp); };
    int c0x = (int)floor((cx - halfW) / CHUNK), c1x = (int)floor((cx + halfW) / CHUNK), c0z = (int)floor((cz - halfH) / CHUNK), c1z = (int)floor((cz + halfH) / CHUNK);
    long long area = (long long)(c1x - c0x + 1) * (c1z - c0z + 1); std::vector<std::pair<u64, const MapTile*>> vis;
    if (area < 40000) { for (int j = c0z; j <= c1z; j++) for (int i = c0x; i <= c1x; i++) { u64 k = ckey(i, j); if (exploredOnly && !WLD.explored.count(k)) continue; auto it = WLD.tiles.find(k); if (it == WLD.tiles.end()) { if (full && WLD.explored.count(k)) WLD.requestTile(k); continue; } vis.push_back(std::make_pair(k, &it->second)); } }
    else { for (u64 k : WLD.explored) { int i = ckx(k), j = ckz(k); if (i < c0x || i > c1x || j < c0z || j > c1z) continue; auto it = WLD.tiles.find(k); if (it == WLD.tiles.end()) { if (full) WLD.requestTile(k); continue; } vis.push_back(std::make_pair(k, &it->second)); } }
    for (auto& v : vis) { int i = ckx(v.first), j = ckz(v.first); float sx, sy; S(i * (double)CHUNK, j * (double)CHUNK, sx, sy);
        if (tilePx < 10) clipRect(sx, sy, tilePx + 0.5f, tilePx + 0.5f, l, t, r, b, tileCol(v.second->col[5], 0.55f));
        else if (tilePx < 30) for (int q = 0; q < 4; q++) { float cw = tilePx / 2; clipRect(sx + (q % 2) * cw, sy + (q / 2) * cw, cw + 0.5f, cw + 0.5f, l, t, r, b, tileCol(v.second->col[(q % 2) * 2 + (q / 2) * 8 + 5 * (q == 0)], 0.55f)); }
        else for (int q = 0; q < 16; q++) { float cw = tilePx / 4; clipRect(sx + (q % 4) * cw, sy + (q / 4) * cw, cw + 0.5f, cw + 0.5f, l, t, r, b, tileCol(v.second->col[q], 0.55f)); } }
    for (auto& v : vis) { int i = ckx(v.first), j = ckz(v.first); const std::vector<float>& rd = v.second->roads; double ox = i * (double)CHUNK, oz = j * (double)CHUNK;
        for (size_t q = 0; q + 4 < rd.size() + 0; q += 5) { int kind = (int)rd[q + 4];
            if (kind == 9) { if (tilePx < 5) continue; float x0, y0; S(ox + (rd[q] + rd[q + 2]) * 0.5, oz + (rd[q + 1] + rd[q + 3]) * 0.5, x0, y0); if (x0 < l + 4 || y0 < t + 4 || x0 > r - 4 || y0 > b - 4) continue;
                U.disc(x0, y0, 2.6f * S1, BLACK, 8); U.disc(x0, y0, 1.8f * S1, ORANGE, 8); continue; }   // a stunt ramp
            if ((kind == RD_STREET && tilePx < 14) || (kind == RD_LANE && tilePx < 14) || (kind == RD_SLIP && tilePx < 9) || (kind == RD_AVENUE && tilePx < 6)) continue;   /* the small streets come in as you zoom */
            // short pieces that carry straight on from each other are drawn as one, so a big map stays within what the screen can take
            float sx0 = rd[q], sz0 = rd[q + 1]; while (q + 9 < rd.size() && rd[q + 9] == rd[q + 4] && rd[q + 5] == rd[q + 2] && rd[q + 6] == rd[q + 3] && len2d(rd[q + 7] - sx0, rd[q + 8] - sz0) < 5.0f * S1 * mpp) q += 5;
            float x0, y0, x1, y1; S(ox + sx0, oz + sz0, x0, y0); S(ox + rd[q + 2], oz + rd[q + 3], x1, y1); if (!clipSeg(x0, y0, x1, y1, l, t, r, b)) continue;
            float wd = kind == RD_MOTORWAY ? 2.6f : kind == RD_COUNTRY || kind == RD_AVENUE ? 2.2f : kind == RD_SLIP ? 1.6f : 1.4f; wd = tmin(tmax(wd * S1 * 0.6f, roadHW(kind) * 1.9f / mpp), 24.0f * S1);
            float ex = x1 - x0, ey = y1 - y0, el = sqrtf(ex * ex + ey * ey); if (el < 0.01f) continue; ex *= wd * 0.22f / el; ey *= wd * 0.22f / el; U.line(x0 - ex, y0 - ey, x1 + ex, y1 + ey, wd, roadCol(kind)); } }   /* a little long, to close the outside of the bends */
    if (full && exploredOnly) drawFog(x, y, w, h, cx, cz, mpp);
    // route
    auto poly = [&](const std::vector<DP>& pts, int from, Col c, float wd) { for (size_t i = (size_t)tmax(from, 0) + 1; i < pts.size(); i++) { float x0, y0, x1, y1; S(pts[i - 1].x, pts[i - 1].z, x0, y0); S(pts[i].x, pts[i].z, x1, y1); if (clipSeg(x0, y0, x1, y1, l, t, r, b)) U.line(x0, y0, x1, y1, wd, c); } };
    if (g_race.on && !freeRace()) poly(g_race.d.path.p, 0, inkOf(ORANGE), 3.0f * S1); else if (g_race.on) {} else if (SV.hasWp && g_gps.pts.size() > 1) poly(g_gps.pts, g_gps.idx, inkOf(CYAN), 2.5f * S1);
    // track generator debug: the street graph's junctions, every candidate loop (grey ok, red rejected), and the chosen
    // circuit coloured by corner (red tight < 20 m, orange medium < 45 m, lime sweeping, white straight) with arrows
    if (g_tdbg.on && full) {
        if (mpp < 4) { GraphCache gc; std::vector<NodeId> ns; nodesIn(cx - halfW, cz - halfH, cx + halfW, cz + halfH, ns);
            for (const NodeId& n : ns) { DP q = nodePos(n); float sx, sy; S(q.x, q.z, sx, sy); if (sx < l || sy < t || sx > r || sy > b) continue; float R;
                if (isRound(n, R)) U.disc(sx, sy, R / mpp + 1.5f * S1, C(0.3f, 0.8f, 1, 0.5f), 16); U.disc(sx, sy, 2.0f * S1, C(0.3f, 0.8f, 1, 0.9f), 8); } }
        for (size_t c = 0; c < g_tdbg.cand.size(); c++) poly(g_tdbg.cand[c], 0, g_tdbg.candOk[c] ? C(0, 0, 0, 0.16f) : C(1, 0.15f, 0.1f, 0.22f), 1.0f * S1);
        if (g_tdbg.has) { const TrackEval& ev = g_tdbg.best; const std::vector<DP>& P = ev.pts; int m = (int)P.size(); std::vector<int> cls(m, 0);
            for (const TrackCorner& c : ev.cs) { int k = c.radius < 20 ? 1 : c.radius < 45 ? 2 : 3; for (int v = c.v0; v != c.v1; v = (v + 1) % m) cls[v] = k; }
            static const Col CC[4] = { INK, RED, ORANGE, C(0.2f, 0.6f, 0.1f) };
            for (int i = 0; i < m; i++) { float x0, y0, x1, y1; S(P[i].x, P[i].z, x0, y0); S(P[(i + 1) % m].x, P[(i + 1) % m].z, x1, y1); if (clipSeg(x0, y0, x1, y1, l, t, r, b)) U.line(x0, y0, x1, y1, 3.0f * S1, CC[cls[i]]); }
            for (int i = 10; i < m; i += 24) { float x0, y0, x1, y1; S(P[i - 2].x, P[i - 2].z, x0, y0); S(P[i].x, P[i].z, x1, y1); float dx = x1 - x0, dy = y1 - y0, dl = sqrtf(dx * dx + dy * dy); if (dl < 1e-3f || x1 < l || y1 < t || x1 > r || y1 > b) continue; dx /= dl; dy /= dl;
                float a = 6.0f * S1; U.line(x1, y1, x1 - dx * a - dy * a * 0.6f, y1 - dy * a + dx * a * 0.6f, 2.0f * S1, CYAN); U.line(x1, y1, x1 - dx * a + dy * a * 0.6f, y1 - dy * a - dx * a * 0.6f, 2.0f * S1, CYAN); }
            if (mpp < 1.2f) for (size_t k = 0; k < ev.cs.size(); k++) { const TrackCorner& c = ev.cs[k]; int mv = (c.v0 + ((c.v1 - c.v0 + m) % m) / 2) % m; float sx, sy; S(P[mv].x, P[mv].z, sx, sy); if (sx < l || sy < t || sx > r - 30 || sy > b) continue; U.textf(sx + 5, sy - 5, CC[c.radius < 20 ? 1 : c.radius < 45 ? 2 : 3], S1, 0, "%dM", (int)c.radius); }
            float sx, sy; S(g_tdbg.start.x, g_tdbg.start.z, sx, sy); if (sx > l && sy > t && sx < r && sy < b) { U.disc(sx, sy, 5.0f * S1, BLACK, 12); U.disc(sx, sy, 4.0f * S1, GOLD, 12); } }
    }
    // points
    const std::vector<Poi>& list = full ? g_known : g_pois;
    for (const Poi& p : list) { if (!full && !SV.found.count(poiKey(p.ci, p.cj))) continue; float sx, sy; S(p.x, p.z, sx, sy); if (sx < l + 4 || sy < t + 4 || sx > r - 4 || sy > b - 4) continue; poiIcon(sx, sy, p.type, (full ? 5.0f : 3.5f) * S1, poiCol(p.type)); }
    if (SV.hasWp) { float sx, sy; S(SV.wpx, SV.wpz, sx, sy); sx = clampf(sx, l + 6, r - 6); sy = clampf(sy, t + 6, b - 6); U.disc(sx, sy, 5.0f * S1, BLACK, 12); U.disc(sx, sy, 4.0f * S1, GOLD, 12); }
    // free-route checkpoints, and the police
    if (freeRace()) for (int c = g_race.nextCp; c < (int)g_race.d.cpts.size(); c++) { float sx, sy; S(g_race.d.cpts[c].x, g_race.d.cpts[c].z, sx, sy); if (c == g_race.nextCp) { sx = clampf(sx, l + 6, r - 6); sy = clampf(sy, t + 6, b - 6); } else if (sx < l || sy < t || sx > r || sy > b) continue;
        float rr = (c == g_race.nextCp ? 5.5f : 3.5f) * S1; U.disc(sx, sy, rr + S1, INKP, 12); U.disc(sx, sy, rr, c == (int)g_race.d.cpts.size() - 1 ? PANEL : inkOf(ORANGE), 12); }
    for (const Agent& a : g_ag) if (a.role == ROLE_COP && a.burnT <= 0) { float sx, sy; S(wX(a.car.p.x), wZ(a.car.p.z), sx, sy); if (sx < l + 3 || sy < t + 3 || sx > r - 3 || sy > b - 3) continue;
        bool fl = a.chasing && fmodf(g_t * 4, 2) < 1; U.disc(sx, sy, 3.5f * S1, INKP, 10); U.disc(sx, sy, 2.5f * S1, !a.chasing ? C(0.3f, 0.32f, 0.4f) : fl ? inkOf(RED) : C(0.15f, 0.3f, 0.9f), 10); }
    // the player
    float px, py; S(pWX(), pWZ(), px, py); if (px > l && px < r && py > t && py < b) { vec3 f = g_pc.fwd(); float a = atan2f(f.z, f.x); float s = 6.0f * S1;
        U.tri(px + cosf(a) * s * 1.4f, py + sinf(a) * s * 1.4f, px + cosf(a + 2.5f) * s, py + sinf(a + 2.5f) * s, px + cosf(a - 2.5f) * s, py + sinf(a - 2.5f) * s, BLACK);
        U.tri(px + cosf(a) * s, py + sinf(a) * s, px + cosf(a + 2.5f) * s * 0.75f, py + sinf(a + 2.5f) * s * 0.75f, px + cosf(a - 2.5f) * s * 0.75f, py + sinf(a - 2.5f) * s * 0.75f, inkOf(ORANGE)); }
}
static void drawSpeedo() {
    float s = (float)S1, R0 = 62 * s, cx = U.W - R0 - 26 * s, cy = U.H - R0 - 22 * s;
    // a printed dial: a paper disc with an ink rim, a sunburst of tick rays and a vermillion rev arc
    U.disc(cx + 3 * s, cy + 3 * s, R0 + 10 * s, fade(INKP, 0.92f), 40); U.disc(cx, cy, R0 + 10 * s, INKP, 40); U.disc(cx, cy, R0 + 8 * s, PANEL, 40);
    U.ring(cx, cy, R0 + 3 * s, R0 + 4 * s, 0, 2 * PI, INKP, 48);
    float a0 = PI * 0.75f, a1 = PI * 2.25f, rr = clampf(g_pc.rpm / g_pc.st.redline, 0, 1);
    U.ring(cx, cy, R0 - 7 * s, R0, a0, a1, C(0, 0, 0, 0.1f), 48); U.ring(cx, cy, R0 - 7 * s, R0, a0 + (a1 - a0) * 0.88f, a1, C(0.75f, 0.1f, 0.05f, 0.45f), 12);
    U.ring(cx, cy, R0 - 7 * s, R0, a0, a0 + (a1 - a0) * rr, rr > 0.9f ? inkOf(RED) : INKP, 48);
    for (int i = 0; i <= 10; i++) { float a = a0 + (a1 - a0) * i / 10.0f; U.line(cx + cosf(a) * (R0 - 14 * s), cy + sinf(a) * (R0 - 14 * s), cx + cosf(a) * (R0 - 8 * s), cy + sinf(a) * (R0 - 8 * s), (i % 5 ? 1.5f : 2.5f) * s, INKP); }
    U.mark(cx - R0 * 0.9f, cy - R0 * 0.9f, R0 * 1.8f, R0 * 1.8f);
    char b[16]; snprintf(b, sizeof b, "%d", (int)kmh(g_pc.speed())); U.textf(cx, cy - 22 * s, WHITE, 4 * S1, 1, "%s", b); U.textf(cx, cy + 22 * s, GREY, S1, 1, "%s", spdUnit());
    const char* g = g_pc.gear < 0 ? "R" : g_pc.speed() < 0.5f && g_pc.rpm < 1100 ? "N" : 0; char gb[4]; if (!g) { snprintf(gb, 4, "%d", g_pc.gear); g = gb; }
    U.textf(cx, cy + 36 * s, g_pc.revLimit ? RED : ORANGE, 2 * S1, 1, "%s", g);
    if (g_pc.st.nitroCap > 0) { float w = R0 * 1.5f, k = g_pc.nitro / g_pc.st.nitroCap; float x = cx - w / 2, y = cy + R0 + 2 * s; U.rect(x, y, w, 5 * s, C(0, 0, 0, 0.6f)); U.rect(x + s, y + s, (w - 2 * s) * k, 3 * s, g_pc.nitroOn ? WHITE : CYAN); U.textf(x - 4 * s, y - 2 * s, CYAN, S1, 2, "N2O"); }
}
static void drawMinimap() {
    float sz = 150.0f * S1, x = 20.0f * S1, y = U.H - sz - 20.0f * S1; U.paper(x - 8.0f * S1, y - 8.0f * S1, sz + 16.0f * S1, sz + 16.0f * S1, ORANGE); U.rect(x, y, sz, sz, PAPER2);
    float mpp = 2.4f / S1 * (1 + clampf((g_pc.speed() - 15) / 40, 0, 1) * 0.7f); drawMapArea(x, y, sz, sz, pWX(), pWZ(), mpp, false, false);
    for (const Agent& a : g_ag) if (a.role == ROLE_NET || a.respond || (a.role == ROLE_PARKED && !a.towed)) { float q = 3.0f * S1, px = x + sz / 2 + (a.car.p.x - g_pc.p.x) / mpp, py = y + sz / 2 + (a.car.p.z - g_pc.p.z) / mpp; if (px < x + q || px > x + sz - q || py < y + q || py > y + sz - q) continue; U.rect(px - q - S1, py - q - S1, 2 * q + 2 * S1, 2 * q + 2 * S1, INKP); U.rect(px - q, py - q, 2 * q, 2 * q, a.role == ROLE_NET ? CYAN : a.respond ? RED : ORANGE); }   // friends, crews and accidents
    U.frame(x, y, sz, sz, INKP, (float)S1); U.textf(x + sz / 2, y + 3 * S1, WHITE, S1, 1, "N");
    if (SV.hasWp) { char d[32]; distStr(d, sizeof d, sqrt((SV.wpx - pWX()) * (SV.wpx - pWX()) + (SV.wpz - pWZ()) * (SV.wpz - pWZ()))); U.textf(x, y - 14.0f * S1, GOLD, S1, 0, "%s  %s", SV.wpName, d); }
}
static void drawTopLeft() {
    double x = pWX(), z = pWZ(); static std::string place; static float placeT = 99; static double lx = 1e30, lz = 0; placeT += 1.0f / 60;
    if (fabs(x - lx) + fabs(z - lz) > 60) { place = regionName(x, z); lx = x; lz = z; }
    float t = todNow(); int hh = (int)t, mm = (int)((t - hh) * 60);
    char clk[64]; snprintf(clk, sizeof clk, "%02d:%02d   SEED %u%s", hh, mm, SV.seed, g_visit ? "   JUST VISITING" : "");
    U.slant(16.0f * S1, 14.0f * S1, (float)tmax(Ui::width(place.c_str(), 2 * S1), Ui::width(clk, S1)) + 34.0f * S1, 50.0f * S1, PANEL, ORANGE);
    U.text(28.0f * S1, 22.0f * S1, place.c_str(), WHITE, 2 * S1); U.text(28.0f * S1, 44.0f * S1, clk, GREY, S1);
    char car[96]; snprintf(car, sizeof car, "%s  PI %d %s", CARS[g_pc.id].name, perfIndex(g_pc.id, g_pc.tune), piClass(perfIndex(g_pc.id, g_pc.tune)));
    std::string m = money(SV.money); float w = (float)tmax(Ui::width(m.c_str(), 2 * S1), Ui::width(car, S1)) + 34.0f * S1; U.slant(U.W - w - 22.0f * S1, 14.0f * S1, w, 50.0f * S1, PANEL, GOLD);
    U.text(U.W - w - 8.0f * S1, 22.0f * S1, m.c_str(), GOLD, 2 * S1); U.text(U.W - w - 8.0f * S1, 44.0f * S1, car, GREY, S1);
}
static void drawChain() {
    if (g_chain.pts <= 0) return; float a = 1 - smooth(1.8f, 2.6f, g_chain.idle); float y = U.H * 0.22f; int k = 3 * S1;
    char b[64]; snprintf(b, sizeof b, "%s", g_chain.last); float pop = 1 + g_chain.flash * 0.15f; (void)pop;
    U.label(U.W / 2, y, b, lerpc(PINK, ORANGE, g_chain.flash), k, PINK, a);
    char pb[48]; snprintf(pb, sizeof pb, "%d  X%.1f", (int)g_chain.pts, g_chain.mult); U.label(U.W / 2, y + 46.0f * S1, pb, WHITE, 2 * S1, C(0, 0, 0, 0), a);
    U.rect(U.W / 2 - 50.0f * S1, y + 74.0f * S1, 100.0f * S1 * (1 - clampf(g_chain.idle / 2.6f, 0, 1)), 4.0f * S1, fade(inkOf(PINK), a));
}
static void drawRaceHud() {
    RaceRun& r = g_race; char b[64];
    if (r.phase == 0) { int n = (int)ceilf(r.cd); if (n <= 3 && n >= 1) { snprintf(b, sizeof b, "%d", n); float f = r.cd - floorf(r.cd); U.label(U.W / 2, U.H * 0.3f, b, ORANGE, 10 * S1, ORANGE, f); } else { U.label(U.W / 2, U.H * 0.3f, r.d.name, WHITE, 3 * S1, ORANGE); U.label(U.W / 2, U.H * 0.3f + 50.0f * S1, "GET READY", GREY, S1); } }
    else if (r.t < 1.2f && r.phase == 1) U.label(U.W / 2, U.H * 0.3f, "GO", C(0.2f, 0.7f, 0.15f), 10 * S1, LIME, 1 - r.t / 1.2f);
    float x = U.W - 230.0f * S1, y = 80.0f * S1; U.slant(x, y, 210.0f * S1, (r.d.kind == RK_BLITZ ? 84.0f : 108.0f) * S1, PANEL, ORANGE);
    if (r.d.kind != RK_BLITZ) { U.textf(x + 16.0f * S1, y + 6.0f * S1, WHITE, 3 * S1, 0, "%s", ordinal(tmax(1, r.place))); U.textf(x + 120.0f * S1, y + 16.0f * S1, GREY, S1, 0, "OF %d", r.d.nopp + 1); y += 40.0f * S1; }
    if (r.d.kind == RK_BLITZ) { float left = tmax(0.0f, r.limit - r.t); timeStr(b, sizeof b, left); U.textf(x + 16.0f * S1, y + 6.0f * S1, left < 10 && fmodf(r.t, 0.5f) < 0.25f ? RED : WHITE, 2 * S1, 0, "%s", b);
        char p[32]; timeStr(p, sizeof p, r.d.par); U.textf(x + 16.0f * S1, y + 30.0f * S1, r.t > r.d.par ? GREY : GOLD, S1, 0, "GOLD UNDER %s", p);
        float gd; if (ghostDelta(gd)) U.textf(x + 194.0f * S1, y + 10.0f * S1, gd <= 0 ? C(0.2f, 0.7f, 0.15f) : RED, 2 * S1, 2, "%s%.1f", gd <= 0 ? "-" : "+", fabsf(gd));
        else if (g_ghost.have) { timeStr(p, sizeof p, g_ghost.time); U.textf(x + 194.0f * S1, y + 14.0f * S1, CYAN, S1, 2, "GHOST %s", p); } }
    else { timeStr(b, sizeof b, r.t); U.textf(x + 16.0f * S1, y + 6.0f * S1, WHITE, 2 * S1, 0, "%s", b); }
    if (freeRace()) {
        int n = (int)r.d.cpts.size(); if (r.nextCp < n) { const DP& c = r.d.cpts[r.nextCp]; char d[32]; distStr(d, sizeof d, len2d((float)(c.x - pWX()), (float)(c.z - pWZ()))); U.textf(x + 16.0f * S1, y + 46.0f * S1, GREY, S1, 0, "CP %d/%d   %s", r.nextCp + 1, n, d);
            // a compass needle pointing to the next checkpoint, whichever way you go
            vec3 to = V((float)(c.x - pWX()), 0, (float)(c.z - pWZ())); vec3 cf = V(F.f.x, 0, F.f.z); float cl = len(cf); if (cl > 0.05f) cf = cf * (1 / cl); vec3 cr = V(-cf.z, 0, cf.x);
            float ang = atan2f(dot(to, cr), dot(to, cf)); float cx = U.W / 2, cy = 92.0f * S1, R0 = 26.0f * S1; if (g_heat.pursuit || g_heat.freezeT > 0) cy += 62.0f * S1;
            U.paper(cx - R0 - 6 * S1, cy - R0 - 6 * S1, 2 * R0 + 12 * S1, 2 * R0 + 12 * S1, ORANGE);
            float sa = sinf(ang), ca = -cosf(ang); float tx = cx + sa * R0, ty = cy + ca * R0, lx = cx - ca * 9 * S1 - sa * 6 * S1, ly = cy + sa * 9 * S1 - ca * 6 * S1, rx = cx + ca * 9 * S1 - sa * 6 * S1, ry = cy - sa * 9 * S1 - ca * 6 * S1;
            U.tri(tx, ty, lx, ly, cx, cy, inkOf(r.nextCp == n - 1 ? INKP : ORANGE)); U.tri(tx, ty, cx, cy, rx, ry, INKP); }
    } else if (r.d.loop) { int lap = tmin(r.d.laps, (int)(tmax(0.0f, r.pProg) / r.d.path.length()) + 1); U.textf(x + 16.0f * S1, y + 46.0f * S1, GREY, S1, 0, "LAP %d/%d   CP %d/%d", lap, r.d.laps, r.nextCp, (int)r.cps.size()); }
    else { char d[32]; distStr(d, sizeof d, tmax(0.0f, r.total - r.pProg)); U.textf(x + 16.0f * S1, y + 46.0f * S1, GREY, S1, 0, "%s TO GO   CP %d/%d", d, r.nextCp, (int)r.cps.size()); }
    if (r.wrongT > 1.2f) U.label(U.W / 2, U.H * 0.36f, "WRONG WAY", RED, 4 * S1, RED);
    if (r.offT > 1.5f) { snprintf(b, sizeof b, "RETURN TO THE ROUTE  %d", (int)ceilf(5 - r.offT)); U.label(U.W / 2, U.H * 0.46f, b, ORANGE, 2 * S1, ORANGE); }
    if (r.phase == 2) { if (r.timeUp) U.label(U.W / 2, U.H * 0.3f, "TIME'S UP", RED, 6 * S1, RED); else U.label(U.W / 2, U.H * 0.3f, "FINISH", GOLD, 6 * S1, GOLD); }
}
static void drawPrompt() {
    if (!g_near || g_race.on || (g_cruise && g_near->type == POI_RACE)) return; const Poi& p = *g_near; char b[96], s[96]; s[0] = 0;
    if (p.type == POI_GARAGE) { snprintf(b, sizeof b, "%s", GAR_NAME[garKind(p)]); snprintf(s, sizeof s, "%s", GAR_SUB[garKind(p)]); }
    else { snprintf(b, sizeof b, "%s EVENT", RACE_KIND[p.raceKind]); auto it = SV.races.find(poiKey(p.ci, p.cj)); if (it != SV.races.end() && it->second.place < 99) snprintf(s, sizeof s, "best: %s", p.raceKind == RK_BLITZ ? (it->second.place == 1 ? "beat the clock" : "ran out of time") : ordinal(it->second.place)); else snprintf(s, sizeof s, "not raced yet");
        int need = tierRank(tierAt(p.x, p.z, hash2(p.ci, p.cj, g_seed + 501))); if (need > myRank()) snprintf(s, sizeof s, "locked: needs %s rank", RANK_NAME[need]); }
    float w = 260.0f * S1, x = (U.W - w) / 2, y = U.H * 0.68f; U.slant(x, y, w, 46.0f * S1, PANEL, poiCol(p.type));
    U.text(x + 18.0f * S1, y + 6.0f * S1, b, poiCol(p.type), 2 * S1); U.text(x + 18.0f * S1, y + 30.0f * S1, s, GREY, S1);
    const char* key = g_pad.ok ? "X" : "ENTER"; float kw = (float)Ui::width(key, 2 * S1) + 16.0f * S1; U.solid(x + w - kw - 10.0f * S1, y + 10.0f * S1, kw, 26.0f * S1, INKP, C(0, 0, 0, 0)); U.text(x + w - kw - 2.0f * S1, y + 14.0f * S1, key, PANEL, 2 * S1, false);
}
static void drawHelp() {
    if (g_helpT <= 0) return; float a = clampf(g_helpT, 0, 1); float w = 300.0f * S1, x = U.W - w - 20.0f * S1, y = 120.0f * S1;
    static const char* L[] = { "W S / TRIGGERS   DRIVE, BRAKE, REVERSE", "A D / STICK      STEER", "SPACE / A        HANDBRAKE", "SHIFT / B        NITRO (UPGRADE)", "C / Y            CAMERA", "M / BACK         WORLD MAP, WAYPOINTS", "ENTER / X        ENTER EVENT OR GARAGE", "J                WORK: DELIVERY, TOWING...", "H / LB           HORN, OR THE SIREN", "R / RB           RESET CAR", "P                COPY A POSTCARD", "ESC / START      PAUSE" };
    const int NL = sizeof L / sizeof L[0]; U.slant(x, y, w, 30.0f * S1 + NL * 14.0f * S1, fade(PANEL, a), fade(ORANGE, a)); U.text(x + 16.0f * S1, y + 6.0f * S1, "CONTROLS", fade(ORANGE, a), 2 * S1);
    for (int i = 0; i < NL; i++) U.text(x + 16.0f * S1, y + 30.0f * S1 + i * 14.0f * S1, L[i], fade(WHITE, a), S1);
}

// ------------------------------------------------------------------ menus
// rows and top: show only that many at a time, scrolled to start at *top (the arrows and the mouse wheel move it)
static int menu(const char* const* items, const std::string* vals, int n, int& sel, float x, float y, float w, float rowH, bool keys, int k = 0, int rows = 0, int* top = 0) {
    int t0 = 0, t1 = n;
    if (keys) { if (menuUp()) { sel = (sel + n - 1) % n; A.ui(S_UI, 0.3f); } if (menuDown()) { sel = (sel + 1) % n; A.ui(S_UI, 0.3f); } }
    if (top && rows < n) { int mt = n - rows; if (g_wheel && mouseIn(x, y, w, rows * rowH)) { *top -= g_wheel; g_wheel = 0; *top = (int)clampf((float)*top, 0, (float)mt); sel = (int)clampf((float)sel, (float)*top, (float)(*top + rows - 1)); }
        if (sel < *top) *top = sel; if (sel >= *top + rows) *top = sel - rows + 1; *top = (int)clampf((float)*top, 0, (float)mt); t0 = *top; t1 = t0 + rows;
        float bx = x + w + 5.0f * S1, bh = rows * rowH - 4.0f * S1; U.rect(bx, y, 3.0f * S1, bh, C(0, 0, 0, 0.15f)); U.rect(bx, y + bh * t0 / n, 3.0f * S1, bh * rows / n, INKP); }
    int chosen = -1; if (k <= 0) k = 2 * S1;
    for (int i = t0; i < t1; i++) {
        float yy = y + (i - t0) * rowH; bool in = mouseIn(x, yy, w, rowH - 4.0f * S1); if (in && g_cursorMoved && sel != i) { sel = i; A.ui(S_UI, 0.2f); } if (in && g_mbHit[0]) { sel = i; chosen = i; }
        bool on = i == sel; U.slant(x, yy, w, rowH - 4.0f * S1, on ? INKP : PANEL, on ? ORANGE : fade(ORANGE, 0.5f));
        float ty = yy + (rowH - 4.0f * S1 - 10.0f * k) / 2; U.text(x + 18.0f * S1, ty, items[i], on ? PANEL : WHITE, k, false);
        if (vals && !vals[i].empty()) U.text(x + w - 14.0f * S1 - Ui::width(vals[i].c_str(), k), ty, vals[i].c_str(), GOLD, k, false);
    }
    if (keys && menuOk()) chosen = sel; if (chosen >= 0) A.ui(S_UI2, 0.4f); return chosen;
}
static const char* SET_N[] = { "GRAPHICS", "VOLUME", "MUSIC", "FULLSCREEN", "VSYNC", "RESOLUTION", "UNITS", "SPEED BLUR", "CAMERA SHAKE", "TRAFFIC", "TIME OF DAY", "POLICE", "PEDESTRIANS", "PALETTE", "LIGHTING", "WEATHER", "BACK" };
static const int NSET = 17;
static int settingRows(float y) { return (int)clampf((U.H - 34.0f * S1 - y) / (27.0f * S1), 4, (float)NSET); }   // as many as fit; the rest scroll
static void settingChange(int i, int d) {
    if (cfg.gfx && (i == 5 || i == 13 || i == 14)) { A.ui(S_LOSE, 0.2f); return; }   /* resolution, palette and lighting belong to the retro look */
    switch (i - 1) {
    case -1: cfg.gfx ^= 1; R.targetLines = wantLines(); R.dirty = true; break;
    case 0: cfg.volume = (int)clampf((float)(cfg.volume + d * 10), 0, 100); break; case 1: cfg.music = (int)clampf((float)(cfg.music + d * 10), 0, 100); break;
    case 2: cfg.fullscreen ^= 1; setFullscreen(cfg.fullscreen != 0); break; case 3: cfg.vsync ^= 1; R.vsync = cfg.vsync != 0; break;
    case 4: cfg.res = (cfg.res + 4 + d) % 4; R.targetLines = RES_LINES[cfg.res]; R.dirty = true; break; case 5: cfg.units ^= 1; break; case 6: cfg.blur ^= 1; break; case 7: cfg.shake ^= 1; break;
    case 8: cfg.traffic = (cfg.traffic + 3 + d) % 3; break; case 9: cfg.timeMode = (cfg.timeMode + 4 + d) % 4; break;
    case 10: cfg.cops ^= 1; break; case 11: cfg.peds ^= 1; break; case 12: cfg.palette = (cfg.palette + 3 + d) % 3; break; case 13: cfg.light ^= 1; break; case 14: cfg.weather ^= 1; break;
    }
    A.ui(S_UI, 0.3f); saveCfg();
}
static bool settingsPage(float x, float y, float w) {   // true when closed
    std::string vals[NSET], *v = vals + 1; char b[32]; vals[0] = cfg.gfx ? "NORMAL" : "RETRO"; snprintf(b, sizeof b, "%d%%", cfg.volume); v[0] = b; snprintf(b, sizeof b, "%d%%", cfg.music); v[1] = b; v[2] = cfg.fullscreen ? "ON" : "OFF"; v[3] = cfg.vsync ? "ON" : "OFF"; v[4] = RES_NAME[cfg.res];
    v[5] = cfg.units ? "MPH" : "KM/H"; v[6] = cfg.blur ? "ON" : "OFF"; v[7] = cfg.shake ? "ON" : "OFF"; v[8] = TRAFFIC_NAME[cfg.traffic]; v[9] = TIME_NAME[cfg.timeMode];
    v[10] = cfg.cops ? "ON" : "OFF"; v[11] = cfg.peds ? "ON" : "OFF"; v[12] = PALETTE_NAME[cfg.palette]; v[13] = cfg.light ? "PER PIXEL" : "PER VERTEX"; v[14] = cfg.weather ? "ALWAYS CLEAR" : "CHANGING"; if (cfg.gfx) v[4] = v[12] = v[13] = "RETRO ONLY"; else if (g_noir) v[9] = "ALWAYS NIGHT";
    U.text(x, y - 40.0f * S1, "SETTINGS", WHITE, 3 * S1); static int top;
    int c = menu(SET_N, vals, NSET, g_ssel, x, y, w, 27.0f * S1, true, 0, settingRows(y), &top);
    if (menuLeft()) settingChange(g_ssel, -1); if (menuRight()) settingChange(g_ssel, 1);
    if (c >= 0 && c < NSET - 1) settingChange(c, 1);
    if (c == NSET - 1 || menuBack()) { g_ssel = 0; return true; }
    return false;
}

// ------------------------------------------------------------------ loading and starting
static void beginLoad(double x, double z, float yaw, int after, float y = NOY) { g_loadY = y; g_loadX = x; g_loadZ = z; g_loadYaw = yaw; g_after = after; g_state = ST_LOADING; g_stT = 0; g_ox = floor(x); g_oz = floor(z); g_ag.clear(); g_parts.clear(); g_debris.clear(); g_wreckT = 0; g_pdyn.clear(); g_skids.clear(); g_skidHead = 0; g_race.on = false; g_acc = 0; }
// the garage in the middle of the first town (the self test bases itself here)
static void townCentre(double& x, double& z, float& yaw) {
    GraphCache gc; Poi p; if (poiAt(0, 0, p) && p.type == POI_GARAGE) { x = p.x; z = p.z; yaw = yawOf(V(-1, 0, -1)); return; }
    NodeId n; if (nearestNode(0, 0, n)) { DP q = nodePos(n); x = q.x; z = q.z; } else { x = z = 0; } yaw = 0;
}
// where a new game starts: out in the exurbs, on a winding lane with a few houses along it and open country close by. Of the
// first few places like that, the one with a garage nearest
static void homeSpawn(double& x, double& z, float& yaw) {
    GraphCache gc; townCentre(x, z, yaw); double best = 1e18; int got = 0; std::vector<GEdge> ed; std::vector<DP> pts; std::unordered_set<u64> seen;
    for (int k = 0; k < 1400 && got < 6; k++) {
        double a = k * 2.39996, r = 700 + k * 3.2, px = cos(a) * r, pz = sin(a) * r; Bio b = bioAt(px, pz); if (b.urban < SUB_T + 0.002f || b.urban > SUB_T + 0.034f || baseH(px, pz, b) < 4) continue;
        int open = 0; for (int q = 0; q < 8; q++) { double w = q * PI / 4; Bio o = bioAt(px + cos(w) * 380, pz + sin(w) * 380); if (o.urban < SUB_T && baseH(px + cos(w) * 380, pz + sin(w) * 380, o) > 2) open++; } if (open < 3) continue;
        NodeId n; if (!nearestNode(px, pz, n) || n.t != 3 || !seen.insert(nkey(n)).second || dist2d(nodePos(n), DP{ px, pz }) > 200) continue; Face& f = faceGet(n.i, n.j, n.k & 3); if (f.zone != Z_SUBURB) continue; makeLots(f);
        edgesOf(n, ed); for (const GEdge& e : ed) { if (e.kind != RD_LANE || e.len < 70) continue; edgePts(e, pts); if (pts.size() < 6) continue; size_t m = pts.size() / 2; DP c = pts[m], d = pts[m + 1]; int homes = 0; for (const Lot& l : f.lots) if (l.kind == LT_HOUSE && dist2d(l.c, c) < 95) homes++; if (homes < 3) continue;
            double g = dist2d(c, DP{ 0, 0 }) + 400; int ci = (int)floor(c.x / CELL), cj = (int)floor(c.z / CELL); for (int j = -2; j <= 2; j++) for (int i = -2; i <= 2; i++) { Poi p; if (poiAt(ci + i, cj + j, p) && p.type == POI_GARAGE) g = tmin(g, dist2d(c, DP{ p.x, p.z })); }
            got++; if (g < best) { best = g; yaw = yawOf(V((float)(d.x - c.x), 0, (float)(d.z - c.z))); x = c.x + cosf(yaw) * laneFor(speedLimit(RD_LANE)); z = c.z + sinf(yaw) * laneFor(speedLimit(RD_LANE)); } break; } }
    LOG("home: %d exurb lanes to choose from, the garage nearest to it is %.0f m away, the middle of town %.0f m", got, got ? best : 0.0, sqrt(x * x + z * z));
}
static void newWorld(u32 seed) {
    endRace(); WLD.settle(); if (g_gps.th.joinable()) g_gps.th.join(); newSave(seed); g_seed = seed; WLD.clearAll();   /* nothing may still be reading the old world when the seed changes */
    F.meshes.clear(); F.dyn.clear(); F.glow.clear(); F.dynShadowN = 0;   /* this frame's draw list still points at the chunks clearAll just freed */
    g_ag.clear(); g_debris.clear(); g_peds.clear(); g_heat = Heat();                      /* the old world's traffic, cops and wreckage don't carry over */
    g_known.clear(); g_pois.clear(); clearWaypoint(); g_tod = SV.tod; g_chain.pts = 0; lifeReset(); wxClear(); netStopHost();
    double x, z; float yaw; homeSpawn(x, z, yaw); SV.px = x; SV.pz = z; SV.yaw = yaw; LOG("new world, seed %u, home at %.0f %.0f", seed, x, z);
}
static void savePos() { SV.px = pWX(); SV.pz = pWZ(); SV.py = g_pc.p.y; SV.yaw = yawOf(g_pc.fwd()); SV.tod = g_tod; }
// a deco sun: a mustard disc with ink rays fanning out above it, like the jazz-age posters
static void decoSun(float cx, float cy, float r, int n) {
    for (int i = 0; i < n; i++) { float a = PI + PI * (i + 0.5f) / n, d = PI / n * 0.32f, r1 = r * 1.15f, r2 = r * (i % 2 ? 1.55f : 1.8f);
        U.quad(cx + cosf(a - d * 0.5f) * r1, cy + sinf(a - d * 0.5f) * r1, cx + cosf(a - d) * r2, cy + sinf(a - d) * r2, cx + cosf(a + d) * r2, cy + sinf(a + d) * r2, cx + cosf(a + d * 0.5f) * r1, cy + sinf(a + d * 0.5f) * r1, INKP); }
    U.disc(cx, cy, r, inkOf(GOLD), 48); U.ring(cx, cy, r * 0.72f, r * 0.76f, 0, 2 * PI, fade(INKP, 0.5f), 48);
}
static void stLoading(float dt) {
    int miss = WLD.update(g_loadX, g_loadZ, 16);
    int fine = 0; int cx = (int)floor(g_loadX / CHUNK), cz = (int)floor(g_loadZ / CHUNK); for (int dz = -2; dz <= 2; dz++) for (int dx = -2; dx <= 2; dx++) { auto it = WLD.chunks.find(ckey(cx + dx, cz + dz)); if (it != WLD.chunks.end() && it->second.lod == 0) fine++; }
    if (miss == 0 && fine >= 20 && g_stT > 0.3f) {
        setPlayerCar(); placeCar(g_pc, g_loadX, g_loadZ, g_loadYaw, g_loadY); camFollow(0, true); g_poiTimer = 0; refreshPois(g_loadX, g_loadZ);
        if (g_after == ST_DRIVE && SV.hasWp) gpsRequest();
        g_state = g_after; g_stT = 0; return;
    }
    float k = fine / 25.0f; F.fade = 0; setCamera(V(0, 200, 0), V(0, 200, -1), 1); setSky(); U.paper(0, 0, U.W, U.H, ORANGE);
    float y = U.H * 0.42f; decoSun(U.W / 2, y + 30.0f * S1, 70.0f * S1, 22);
    U.textf(U.W / 2, y, WHITE, 8 * S1, 1, "CARLAND"); U.textf(U.W / 2, y + 90.0f * S1, GREY, S1, 1, g_after == ST_TITLE ? "GROWING THE WORLD" : "DRIVING THERE");
    float w = 300.0f * S1; U.rect((U.W - w) / 2, y + 110.0f * S1, w, 5.0f * S1, C(0, 0, 0, 0.14f)); U.rect((U.W - w) / 2, y + 110.0f * S1, w * k, 5.0f * S1, inkOf(ORANGE));
    static const char* TIPS[] = { "EVERY PLACE IS REMEMBERED: DRIVE BACK AND IT IS STILL THERE", "VISTA POINTS PUT THE LAND AROUND THEM ON YOUR MAP", "DRIFTS, JUMPS AND NEAR MISSES CHAIN TOGETHER FOR CASH", "SET A WAYPOINT ON THE MAP AND FOLLOW THE BLUE ARROWS", "GARAGES SELL CARS, UPGRADES AND PAINT", "SHORT OF CASH? PRESS J FOR WORK", "JUNKYARD WRECKS ARE CHEAP. BRINGING THEM BACK IS THE HARD PART", "BRAKE EARLIER IN THE RAIN, AND MUCH EARLIER IN THE SNOW" };
    U.textf(U.W / 2, U.H - 40.0f * S1, DIM, S1, 1, "%s", TIPS[(int)(g_t / 4) % 8]); (void)dt;
}

#include "life.h"
#include "net.h"
static bool crewThere(const Agent& a) { vec3 at = toLocal(g_inc.x, 0, g_inc.z); return !g_inc.on || len2d(a.car.p.x - at.x, a.car.p.z - at.z) < 17 || a.path.length() - a.path.s[a.drv.idx] < 9; }

// ------------------------------------------------------------------ postcards
// A postcard is one line of text on the clipboard: the world's seed, a spot in it, which way you were facing and the
// time of day. Paste it to a friend; they open it from the title screen and are standing exactly where you were.
// The same world as their save just drives them there. Another world is a visit: nothing there is saved, and the pause
// menu takes them home.
static bool clipSet(const char* s) {
    if (!OpenClipboard(g_wnd)) return false; EmptyClipboard(); size_t n = strlen(s) + 1; HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, n);
    if (h) { void* p = GlobalLock(h); if (p) { memcpy(p, s, n); GlobalUnlock(h); if (!SetClipboardData(CF_TEXT, h)) GlobalFree(h); } else { GlobalFree(h); h = 0; } }
    CloseClipboard(); return h != 0;
}
static std::string clipGet() {
    std::string o; if (!OpenClipboard(g_wnd)) return o; HANDLE h = GetClipboardData(CF_TEXT);
    if (h) { const char* p = (const char*)GlobalLock(h); if (p) { size_t n = 0; while (n < 4096 && p[n]) n++; o.assign(p, n); GlobalUnlock(h); } }
    CloseClipboard(); return o;
}
static void copyPostcard() {
    char b[256]; std::string where = regionName(pWX(), pWZ()); int hh = (int)todNow(), mm = (int)((todNow() - hh) * 60);
    snprintf(b, sizeof b, "CARLAND POSTCARD %u %.1f %.1f %.3f %.2f   (%s at %02d:%02d, in a %s)", SV.seed, pWX(), pWZ(), yawOf(g_pc.fwd()), todNow(), where.c_str(), hh, mm, CARS[g_pc.id].name);
    if (clipSet(b)) { toast("POSTCARD COPIED", "paste it to a friend: they open it from the title screen", LIME, 0, 3.0f); A.ui(S_FIND, 0.4f); } else toast("COULDN'T USE THE CLIPBOARD", "", GREY, 0, 1.6f);
}
static Save g_visitHome; static std::unordered_set<u64> g_visitSeen; static bool g_visitHad;   // your own world, kept while you look round another one
static void goHome() {
    u32 seed = g_visitHad ? g_visitHome.seed : (u32)(GetTickCount() % 1000000); jobEnd(0); newWorld(seed); g_visit = false; g_haveSave = g_visitHad;
    if (g_visitHad) { SV = g_visitHome; WLD.explored = g_visitSeen; rebuildKnown(); }
    g_visitSeen.clear(); g_tod = SV.tod; g_paused = false; beginLoad(SV.px, SV.pz, SV.yaw, ST_TITLE, SV.py); g_tsel = 0;
}
static void openPostcard() {
    std::string s = clipGet(); const char* p = strstr(s.c_str(), "CARLAND POSTCARD"); u32 seed; double x, z; float yaw, tod;
    if (!p || sscanf(p + 16, "%u %lf %lf %f %f", &seed, &x, &z, &yaw, &tod) != 5 || !(fabs(x) <= 5e6) || !(fabs(z) <= 5e6) || !(fabsf(yaw) < 100) || !(tod >= 0 && tod < 24)) { toast("NO POSTCARD ON THE CLIPBOARD", "copy one first: P while driving, or from the pause menu", GREY, 0, 3.0f); A.ui(S_LOSE, 0.3f); return; }
    g_cruise = false; if (g_haveSave && seed == SV.seed) { g_tod = tod; beginLoad(x, z, yaw, ST_DRIVE); toast("POSTCARD", "this is your world: driving you there", LIME, 0, 2.6f); return; }
    if (g_haveSave) writeSave();
    g_visitHad = g_haveSave; g_visitHome = SV; g_visitSeen = WLD.explored; newWorld(seed); g_visit = true;
    if (g_visitHad) { SV.money = g_visitHome.money; SV.car = g_visitHome.car; for (int i = 0; i < NCARS; i++) SV.cars[i] = g_visitHome.cars[i]; SV.rep = g_visitHome.rep; }   // you turn up in your own car
    g_tod = SV.tod = tod; beginLoad(x, z, yaw, ST_DRIVE);
    char b[64]; snprintf(b, sizeof b, "VISITING WORLD %u", seed); toast(b, "nothing here is saved: pause and GO HOME to leave", CYAN, 1, 4.0f); LOG("visiting world %u at %.0f %.0f", seed, x, z);
}

// ------------------------------------------------------------------ title
static void startNewWorld(u32 seed) {   // the title's NEW WORLD (the self test calls it too)
    newWorld(seed); g_haveSave = true; writeSave(); beginLoad(SV.px, SV.pz, SV.yaw, ST_DRIVE); g_helpT = 16; toast("WELCOME TO CARLAND", "find races, win money, buy faster cars", ORANGE, 1, 5); }
static void stTitle(float dt) {
    // the world turns slowly behind the menu
    static float ang = 2.2f; ang += dt * 0.08f; vec3 c = g_pc.p; vec3 pos = c + V(sinf(ang) * 8, 2.0f, cosf(ang) * 8); float gy = groundY(pos.x, pos.z, c.y + 1) + 1; if (pos.y < gy) pos.y = gy;
    vec3 cf = norm(c - pos), cr = norm(cross(cf, V(0, 1, 0))); setCamera(pos, c + V(0, 1.0f, 0) - cr * 2.8f, 0.95f); sceneCommon(true); WLD.update(pWX(), pWZ(), 4);
    if (cfg.timeMode == 0) { g_tod += dt * 24.0f / (16 * 60) * 3; if (g_tod >= 24) g_tod -= 24; }
    A.eng[0].gain = 0.06f; A.eng[0].rpm = 900; A.eng[0].load = 0; A.eng[0].cyl = CARS[g_pc.id].cyl;
    // the menu is a printed poster down the left side
    float x = 60.0f * S1, y = U.H * 0.18f; float tw = (float)Ui::width("CARLAND", 9 * S1), colW = tmax(U.W * 0.42f, x + tmax(tw, 340.0f * S1) + 50.0f * S1);
    U.paper(-10.0f * S1, -10.0f * S1, colW + 10.0f * S1, U.H + 20.0f * S1, C(0, 0, 0, 0)); U.rect(colW - 14.0f * S1, 0, 6.0f * S1, U.H, inkOf(ORANGE));
    if (g_settings) { if (settingsPage(x, 74.0f * S1, 380.0f * S1)) g_settings = false; return; }
    if (g_netPage) { if (netPage(x, 110.0f * S1, 380.0f * S1)) g_netPage = false; drawToasts(dt); return; }
    decoSun(x + tw * 0.74f, y + 36.0f * S1, 62.0f * S1, 18);
    U.text(x, y, "CARLAND", ORANGE, 9 * S1); U.text(x + 4.0f * S1, y + 96.0f * S1, "AN ENDLESS WORLD TO DRIVE", GREY, 2 * S1);
    U.rect(x, y + 124.0f * S1, tmax(tw, 340.0f * S1), 3.0f * S1, INKP); U.rect(x, y + 130.0f * S1, tmax(tw, 340.0f * S1), (float)S1, INKP);
    std::vector<const char*> it; std::vector<int> act; if (g_haveSave) { it.push_back("CONTINUE"); act.push_back(0); } it.push_back(g_newConfirm ? "NEW WORLD: SURE?" : "NEW WORLD"); act.push_back(1); it.push_back("CRUISE"); act.push_back(4); it.push_back("MULTIPLAYER"); act.push_back(5); it.push_back("OPEN POSTCARD"); act.push_back(6); it.push_back("SETTINGS"); act.push_back(2); it.push_back("QUIT"); act.push_back(3);
    if (g_tsel >= (int)it.size()) g_tsel = 0; int prev = g_tsel;
    int c2 = menu(it.data(), 0, (int)it.size(), g_tsel, x, y + 160.0f * S1, 340.0f * S1, 34.0f * S1, true); if (g_tsel != prev) g_newConfirm = false;
    if (g_haveSave) { char d[32]; distStr(d, sizeof d, SV.driven); U.textf(x, y + 406.0f * S1, GREY, S1, 0, "SAVED WORLD %u    %s    %s DRIVEN    %d WINS", SV.seed, money(SV.money).c_str(), d, SV.wins); }
    U.textf(x, U.H - 30.0f * S1, DIM, S1, 0, "F11 FULLSCREEN    F12 SCREENSHOT    %s", g_pad.ok ? "GAMEPAD READY" : "KEYBOARD OR XINPUT GAMEPAD");
    if (g_tsel < (int)act.size() && act[g_tsel] == 4) U.text(x + 350.0f * S1, y + 160.0f * S1 + g_tsel * 34.0f * S1 + 6.0f * S1, "free roam: no events, no career", GREY, S1);
    if (c2 < 0) return; int a = act[c2]; g_cruise = a == 4;
    if (a == 5) { if (!g_haveSave) { g_haveSave = true; writeSave(); } g_netPage = true; g_netSel = 0; }
    if (a == 4) { if (!g_haveSave) { u32 seed = (u32)(GetTickCount() * 2654435761u) % 1000000; newWorld(seed); g_haveSave = true; writeSave(); } beginLoad(SV.px, SV.pz, SV.yaw, ST_DRIVE, SV.py); g_tod = SV.tod; toast("CRUISE", "the whole city, no clock and no rivals", CYAN, 1, 4); }
    if (a == 0) { beginLoad(SV.px, SV.pz, SV.yaw, ST_DRIVE, SV.py); g_tod = SV.tod; }
    else if (a == 1) { if (g_haveSave && !g_newConfirm) { g_newConfirm = true; return; } g_newConfirm = false; u32 seed = (u32)(GetTickCount() * 2654435761u) ^ (u32)GetCurrentProcessId(); seed %= 1000000; startNewWorld(seed); }
    else if (a == 2) { g_settings = true; g_ssel = 0; } else if (a == 6) openPostcard();
    else if (a == 3) g_quit = true;
}

// ------------------------------------------------------------------ pause
static int g_dsel;   // the debug menu's state (its flags are declared up with the race state)
static bool g_careerOpen;
// the career sheet: rank, rep to the next rank, the record, and the challenges
static void careerPage() {
    float w = 560.0f * S1, h = 420.0f * S1, x = (U.W - w) / 2, y = (U.H - h) / 2; U.paper(x, y, w, h, GOLD);
    int rk = myRank(); U.text(x + 24.0f * S1, y + 18.0f * S1, "CAREER", WHITE, 3 * S1); U.textf(x + w - 24.0f * S1, y + 26.0f * S1, GOLD, 2 * S1, 2, "%s", RANK_NAME[rk]);
    float bx = x + 24.0f * S1, by = y + 62.0f * S1, bw = w - 48.0f * S1; U.rect(bx, by, bw, 8.0f * S1, C(0, 0, 0, 0.14f));
    if (rk < NRANK - 1) { float k = clampf((SV.rep - RANK_REP[rk]) / (float)(RANK_REP[rk + 1] - RANK_REP[rk]), 0, 1); U.rect(bx, by, bw * k, 8.0f * S1, inkOf(GOLD));
        U.textf(bx, by + 14.0f * S1, GREY, S1, 0, "%d REP   %d TO %s", SV.rep, RANK_REP[rk + 1] - SV.rep, RANK_NAME[rk + 1]); }
    else { U.rect(bx, by, bw, 8.0f * S1, inkOf(GOLD)); U.textf(bx, by + 14.0f * S1, GREY, S1, 0, "%d REP   TOP OF THE TOWN", SV.rep); }
    char d[32]; distStr(d, sizeof d, SV.driven);
    U.textf(bx, by + 36.0f * S1, WHITE, S1, 0, "%d WINS OF %d EVENTS   BLITZ %d  CIRCUIT %d  CHECKPOINT %d", SV.wins, SV.events, SV.winK[RK_BLITZ], SV.winK[RK_CIRCUIT], SV.winK[RK_CHECKPOINT]);
    U.textf(bx, by + 52.0f * S1, WHITE, S1, 0, "%s DRIVEN   %d ESCAPES   %d BUSTS   BEST ESCAPE %d STARS   %d SMASHED", d, SV.escapes, SV.busts, SV.bestStars, SV.smashed);
    float cy = by + 80.0f * S1;
    for (int i = 0; i < NCHAL; i++) { float ry = cy + i * 28.0f * S1; bool done = chalDone(i);
        U.solid(bx, ry, 18.0f * S1, 18.0f * S1, done ? INKP : PAPER2, C(0, 0, 0, 0)); if (done) U.text(bx + 4.0f * S1, ry + 2.0f * S1, "X", PANEL, 2 * S1, false);
        U.text(bx + 30.0f * S1, ry, CHAL[i].name, done ? GREY : WHITE, S1); U.text(bx + 30.0f * S1, ry + 12.0f * S1, CHAL[i].desc, DIM, S1);
        U.textf(bx + bw, ry + 4.0f * S1, done ? DIM : GOLD, S1, 2, "%d REP  %s", CHAL[i].rep, money(CHAL[i].cash).c_str()); }
    U.textf(x + w / 2, y + h - 22.0f * S1, DIM, S1, 1, "NEW CARS UNLOCK AS YOUR RANK RISES   ESC CLOSES");
}
static void pauseMenu() {
    U.rect(0, 0, U.W, U.H, C(0, 0, 0, 0.55f)); float x = U.W / 2 - 190.0f * S1, y = U.H * 0.3f;
    if (g_settings) { float yy = 74.0f * S1; U.paper(x - 30.0f * S1, yy - 60.0f * S1, 440.0f * S1, settingRows(yy) * 27.0f * S1 + 76.0f * S1, ORANGE); if (settingsPage(x, yy, 380.0f * S1)) g_settings = false; return; }
    if (g_netPage) { float yy = 110.0f * S1; U.paper(x - 30.0f * S1, yy - 60.0f * S1, 440.0f * S1, 290.0f * S1, ORANGE); if (netPage(x, yy, 380.0f * S1)) g_netPage = false; return; }
    if (g_careerOpen) { careerPage(); if (menuBack() || menuOk() || g_mbHit[0]) { g_careerOpen = false; A.ui(S_UI, 0.3f); } return; }
    std::vector<const char*> it; std::vector<int> act; it.push_back("RESUME"); act.push_back(0); it.push_back("WORLD MAP"); act.push_back(1); it.push_back("RESET CAR"); act.push_back(2);
    if (!g_cruise) { it.push_back("CAREER"); act.push_back(9); }
    if (g_race.on) { it.push_back("RETIRE FROM RACE"); act.push_back(3); } if (SV.hasWp) { it.push_back("CLEAR WAYPOINT"); act.push_back(7); }
    if (!g_race.on) { it.push_back(g_job.on ? "END SHIFT" : "WORK"); act.push_back(11); } if (!g_visit) { it.push_back("MULTIPLAYER"); act.push_back(10); } it.push_back("COPY POSTCARD"); act.push_back(12);
    it.push_back("SETTINGS"); act.push_back(4); it.push_back("DEBUG MENU (F1)"); act.push_back(8); if (g_visit) { it.push_back("GO HOME"); act.push_back(13); it.push_back("QUIT"); act.push_back(6); } else { it.push_back("SAVE AND EXIT TO TITLE"); act.push_back(5); it.push_back("SAVE AND QUIT"); act.push_back(6); }
    float rh = tmin(36.0f * S1, (U.H - 126.0f * S1) / it.size()), ph = it.size() * rh + 118.0f * S1; y = (U.H - ph) / 2 + 70.0f * S1; U.paper(x - 30.0f * S1, y - 70.0f * S1, 440.0f * S1, ph, ORANGE);   /* the more there is on it, the closer the rows */
    U.text(x, y - 46.0f * S1, "PAUSED", WHITE, 3 * S1); if (g_psel >= (int)it.size()) g_psel = 0;
    int c = menu(it.data(), 0, (int)it.size(), g_psel, x, y, 380.0f * S1, rh, true, rh < 30.0f * S1 ? S1 + (S1 + 1) / 2 : 0);
    char d[32]; distStr(d, sizeof d, SV.driven); U.textf(x, y + it.size() * rh + 16.0f * S1, GREY, S1, 0, "%s DRIVEN   %d EVENTS   %d WINS   %d PLACES FOUND", d, SV.events, SV.wins, (int)SV.found.size());
    if (menuBack() && !g_settings) { g_paused = false; return; }
    if (c < 0) return; int a = act[c];
    if (a == 0) g_paused = false; else if (a == 1) { g_paused = false; g_state = ST_MAP; g_stT = 0; extern void openMap(); openMap(); }
    else if (a == 2) { g_paused = false; resetPlayer("CAR RESET"); } else if (a == 3) { g_paused = false; endRace(); toast("RETIRED", "", GREY); }
    else if (a == 4) { g_settings = true; g_ssel = 0; } else if (a == 7) { clearWaypoint(); g_paused = false; }
    else if (a == 8) { g_paused = false; g_dbgOpen = true; g_dsel = 0; }
    else if (a == 9) { g_careerOpen = true; } else if (a == 12) { g_paused = false; copyPostcard(); } else if (a == 13) goHome();
    else if (a == 10) { g_netPage = true; g_netSel = 0; } else if (a == 11) { g_paused = false; if (g_job.on) jobEnd("home time"); else { g_jobMenu = true; g_hit[VK_RETURN] = false; } }
    else if (a == 5 || a == 6) { endRace(); jobEnd(0); savePos(); writeSave(); g_paused = false; if (a == 6) { g_net.close(); g_quit = true; } else { bool guest = g_guest; netLeave(0); if (guest) g_after = ST_TITLE; else g_state = ST_TITLE; g_tsel = 0; } }
}

// ------------------------------------------------------------------ debug menu (F1)
static void teleportTo(double x, double z) {   // to the nearest road if there's one close by, otherwise right on the spot
    GraphCache gc; double ox = x, oz = z; float yaw = yawOf(g_pc.fwd());
    double rx, rz; float ry, oy = NOY, y = NOY; if (roadSpot(x, z, yaw, rx, rz, ry, oy) && (rx - x) * (rx - x) + (rz - z) * (rz - z) < 400.0 * 400.0) { ox = rx; oz = rz; yaw = ry; y = oy; }
    endRace(); jobEnd("you left the job"); g_tpPick = false; A.ui(S_GO, 0.4f); beginLoad(ox, oz, yaw, ST_DRIVE, y);
}
static void blowUp(Car& c, int model) {   // bang, fire, smoke, the wheels come off and it goes up in the air
    vec3 at = c.p; A.at(S_HIT, at - g_cam.pos, F.r, 1.0f); A.at(S_BUMP, at - g_cam.pos, F.r, 0.8f); sparks(at, V(0, 1, 0), 50); throwRider(c);
    for (int i = 0; i < 20; i++) spawnPart(0, at + V(rnd(-1.2f, 1.2f), rnd(0, 1.2f), rnd(-1.2f, 1.2f)), c.v * 0.3f + V(rnd(-3, 3), rnd(2, 7), rnd(-3, 3)), rnd(1.2f, 2.4f), rnd(0.8f, 1.3f), V(0.22f, 0, 0));
    for (int i = 0; i < 24; i++) spawnPart(2, at + V(rnd(-1, 1), rnd(0, 1), rnd(-1, 1)), V(rnd(-9, 9), rnd(4, 14), rnd(-9, 9)), rnd(0.5f, 1.2f), 0.1f, V(1, 0.5f, 0.1f));
    for (int w = 0; w < 4; w += c.st.bike ? 2 : 1) { Debris d; d.p = c.p + qrot(c.q, c.wheelLocal(w)); vec3 out = norm(d.p - c.p); d.v = c.v * 0.6f + out * rnd(4, 8) + V(rnd(-2, 2), rnd(6, 11), rnd(-2, 2));
        d.w = V(rnd(-12, 12), rnd(-12, 12), rnd(-12, 12)); d.q = c.q; d.paint = c.paint; d.model = model; d.left = (w & 1) == 0; d.life = 0; g_debris.push_back(d); }
    c.v += V(rnd(-3, 3), rnd(10, 14), rnd(-3, 3)); c.w += V(rnd(-4, 4), rnd(-2, 2), rnd(-4, 4));
}
static void debugMenu() {
    U.rect(0, 0, U.W, U.H, C(0, 0, 0, 0.5f)); float x = U.W / 2 - 190.0f * S1, y = 50.0f * S1, w = 380.0f * S1;
    std::vector<const char*> it; std::vector<std::string> val; std::vector<int> act;
    auto add = [&](const char* n, const char* v, int a) { it.push_back(n); val.push_back(v); act.push_back(a); };
    add("GIVE MONEY", "+$10,000", 0); add("GIVE LOTS OF MONEY", "+$1,000,000", 1); add("BREAK CAR", "", 2); add("FIX CAR", "", 3);
    add("BLOW UP NEARBY CARS", "", 4); add("TELEPORT ON MAP", "", 5); if (SV.hasWp) add("TELEPORT TO WAYPOINT", "", 6);
    add("FILL NITRO", "", 7); add("INFINITE NITRO", g_infNitro ? "ON" : "OFF", 8); add("GOD MODE (NO WRECKS)", g_god ? "ON" : "OFF", 9);
    add("SUPER JUMP", "", 10); add("LAUNCH FORWARD", "", 11); add("MAX UPGRADES", CARS[SV.car].name, 12); add("UNLOCK ALL CARS", "", 13);
    char tb[16]; snprintf(tb, sizeof tb, "%02d:%02d", (int)g_tod, (int)(fmodf(g_tod, 1) * 60)); add("TIME +3 HOURS", tb, 14);
    char sb[16]; snprintf(sb, sizeof sb, "#%u", g_trackSalt); add("WEATHER", WX_NAME[g_wx.kind], 18); add("TRACK DEBUG ON MAP", g_tdbg.on ? "ON" : "OFF", 16); add("REROLL CITY CIRCUITS", sb, 17); add("CLOSE", "", 15);
    U.paper(x - 24.0f * S1, y - 52.0f * S1, w + 48.0f * S1, it.size() * 22.0f * S1 + 70.0f * S1, RED);
    U.text(x, y - 38.0f * S1, "DEBUG", RED, 3 * S1); U.text(x + 130.0f * S1, y - 26.0f * S1, "F1 / ESC CLOSES", GREY, S1);
    if (g_dsel >= (int)it.size()) g_dsel = 0;
    int c = menu(it.data(), val.data(), (int)it.size(), g_dsel, x, y, w, 22.0f * S1, true, S1);
    if (menuBack() || hitAny(VK_F1)) { g_dbgOpen = false; return; }
    if (c < 0) return; int a = act[c]; Tune& t = SV.cars[SV.car].t;
    switch (a) {
    case 0: SV.money += 10000; A.ui(S_CASH, 0.5f); break;
    case 1: SV.money += 1000000; A.ui(S_CASH, 0.5f); break;
    case 2: g_forceWreck = true; g_pc.v += V(0, 6, 0); g_dbgOpen = false; break;
    case 3: g_wreckT = 0; g_pc.repair(); resetPlayer("CAR FIXED"); g_dbgOpen = false; break;
    case 4: { int n = 0; for (Agent& ag : g_ag) { vec3 d = ag.car.p - g_pc.p; if (ag.burnT <= 0 && len2d(d.x, d.z) < 160) { blowUp(ag.car, ag.model); ag.burnT = 0.001f; n++; } }
        g_cam.shake = 1.0f; char b[32]; snprintf(b, sizeof b, "%d CARS", n); toast("KABOOM", b, RED, 0, 1.6f); g_dbgOpen = false; } break;
    case 5: { extern void openMap(); g_tpPick = true; g_dbgOpen = false; openMap(); } break;
    case 6: g_dbgOpen = false; teleportTo(SV.wpx, SV.wpz); break;
    case 7: g_pc.nitro = g_pc.st.nitroCap; A.ui(S_NITRO, 0.3f); break;
    case 8: g_infNitro = !g_infNitro; A.ui(S_UI, 0.3f); break;
    case 9: g_god = !g_god; A.ui(S_UI, 0.3f); break;
    case 10: g_pc.v += V(0, 18, 0); g_dbgOpen = false; break;
    case 11: g_pc.v += g_pc.fwd() * 45; g_dbgOpen = false; break;
    case 12: for (int u = 0; u < UP_COUNT; u++) t.up[u] = 3; setPlayerCar(); A.ui(S_CASH, 0.5f); toast("MAXED OUT", CARS[SV.car].name, GOLD, 0, 1.6f); break;
    case 13: for (int i = 0; i < NCARS; i++) SV.cars[i].own = true; A.ui(S_CASH, 0.5f); toast("EVERY CAR UNLOCKED", "swap at any garage", GOLD, 0, 1.6f); break;
    case 14: g_tod = fmodf(g_tod + 3, 24); break;
    case 18: { static const float W[WX_COUNT] = { 0, 0, 0.9f, 1, 0.5f, 0.1f }; int k = (g_wx.kind + 1) % WX_COUNT; if (g_guest) { A.ui(S_LOSE, 0.3f); break; } cfg.weather = 0; wxJump(k, W[k], k == WX_SNOW ? 0.8f : 0.0f, k == WX_STORM ? 0.9f : 0.0f); A.ui(S_UI, 0.3f); } break;
    case 16: g_tdbg.on = !g_tdbg.on; A.ui(S_UI, 0.3f); break;
    case 17: g_trackSalt++; g_tdbg.has = false; g_tdbg.cand.clear(); A.ui(S_UI2, 0.3f); toast("CIRCUITS REROLLED", "every city race finds a new loop", ORANGE, 0, 1.6f); break;
    default: g_dbgOpen = false; break;
    }
    writeSave();
}

// ------------------------------------------------------------------ driving
static void driveUpdate(float dt) {
    if (g_infNitro) g_pc.nitro = g_pc.st.nitroCap;
    for (Agent& a : g_ag) if (a.role == ROLE_RACER && a.burnT > 0 && (a.burnT += dt) > 5) { a.burnT = 0; placeCar(a.car, wX(a.car.p.x), wZ(a.car.p.z), yawOf(a.car.fwd()), a.car.p.y); }
    if (cfg.timeMode == 0) { g_tod += dt * 24.0f / (16 * 60); if (g_tod >= 24) g_tod -= 24; } SV.hours += dt * 24.0f / (16 * 60);
    if (g_race.on && netOn() && g_race.d.kind != RK_BLITZ) { netRaceOn(dt); int n = 0; for (const Agent& a : g_ag) if (rival(a)) n++; g_race.d.nopp = n; }
    float& wreckT = g_wreckT; CarInput in = playerInput(dt); bool frozen = g_race.on && g_race.phase == 0;
    if (g_heat.freezeT > 0) { in.throttle = 0; in.brake = g_pc.speed() > 2 ? 1.0f : 0.0f; in.hand = 1; in.nitro = false; }   // pulled over: held on the handbrake once stopped (the brake alone would put it in reverse)
    if (wreckT > 0) { in.throttle = in.brake = in.steer = 0; in.hand = 1; in.nitro = false; }
    if (frozen) { g_pc.rpm = approach(g_pc.rpm, 900 + in.throttle * g_pc.st.redline * 0.8f, dt * 9000); }
    vec3 before = g_pc.p; physics(dt, in, frozen); vec3 mv = g_pc.p - before; SV.driven += len2d(mv.x, mv.z); ghostRecord();
    for (Agent& a : g_ag) { a.car.wrecked = false; a.car.flipsLanded = 0; }   // AI cars just tumble back onto their wheels
    // a crash landing (roof or side first): bang, fire and smoke, then you're put back on the road
    if (g_god) g_pc.wrecked = false;
    if (g_forceWreck) { g_forceWreck = false; g_pc.wrecked = true; }
    if (g_pc.wrecked) { g_pc.wrecked = false;
        if (wreckT <= 0) { wreckT = 1.9f; vec3 at = g_pc.p; A.at(S_HIT, at - g_cam.pos, F.r, 1.0f); A.at(S_BUMP, at - g_cam.pos, F.r, 0.8f); sparks(at, V(0, 1, 0), 60);
            for (int i = 0; i < 22; i++) spawnPart(0, at + V(rnd(-1.2f, 1.2f), rnd(0, 1.2f), rnd(-1.2f, 1.2f)), g_pc.v * 0.3f + V(rnd(-3, 3), rnd(2, 7), rnd(-3, 3)), rnd(1.2f, 2.4f), rnd(0.8f, 1.3f), V(0.22f, 0, 0));
            for (int i = 0; i < 24; i++) spawnPart(2, at + V(rnd(-1, 1), rnd(0, 1), rnd(-1, 1)), V(rnd(-9, 9), rnd(4, 14), rnd(-9, 9)), rnd(0.5f, 1.2f), 0.1f, V(1, 0.5f, 0.1f));
            for (int w = 0; w < 4; w += g_pc.st.bike ? 2 : 1) {   // the wheels come off
                Debris d; d.p = g_pc.p + qrot(g_pc.q, g_pc.wheelLocal(w)); vec3 out = norm(d.p - g_pc.p); d.v = g_pc.v * 0.6f + out * rnd(4, 8) + V(rnd(-2, 2), rnd(6, 11), rnd(-2, 2));
                d.w = V(rnd(-12, 12), rnd(-12, 12), rnd(-12, 12)); d.q = g_pc.q; d.paint = g_pc.paint; d.model = g_pmodel; d.left = (w & 1) == 0; d.life = 0; g_debris.push_back(d); }
            throwRider(g_pc); g_cam.shake = 1.4f; chainBank(true); toast("WRECKED", "land on your wheels", RED, 1, 1.8f); } }
    for (size_t i = 0; i < g_debris.size();) { Debris& d = g_debris[i]; d.life += dt; if (d.life > 7) { g_debris[i] = g_debris.back(); g_debris.pop_back(); continue; }
        d.v.y -= 22 * dt; d.p += d.v * dt; float wl = len(d.w); if (wl > 1e-4f) d.q = qnorm(qmul(qaxis(d.w * (1 / wl), wl * dt), d.q));
        float gy = groundY(d.p.x, d.p.z, d.p.y) + 0.3f; if (d.p.y < gy) { d.p.y = gy; if (d.v.y < 0) d.v.y *= -0.35f; d.v.x *= 0.82f; d.v.z *= 0.82f; d.w = d.w * 0.8f; }
        i++; }
    if (wreckT > 0) { wreckT -= dt; if (rnd() < dt * 14) spawnPart(0, g_pc.p + V(rnd(-0.6f, 0.6f), 0.5f, rnd(-0.6f, 0.6f)), V(rnd(-1, 1), rnd(2, 4), rnd(-1, 1)), rnd(1.2f, 2.0f), 0.8f, V(0.2f, 0, 0));
        if (wreckT <= 0) { wreckT = 0; resetPlayer(0); } }
    if (g_pc.gear != g_lastGear) { if (g_pc.gear > g_lastGear && g_lastGear > 0) A.ui(S_SHIFT, 0.25f); g_lastGear = g_pc.gear; }
    if (g_pc.nitroOn && !g_lastNitro) A.ui(S_NITRO, 0.4f); g_lastNitro = g_pc.nitroOn;
    rebase(); carEffects(g_pc, dt); skidUpdate(g_pc); for (Agent& a : g_ag) { vec3 d = a.car.p - g_pc.p; if (len2d(d.x, d.z) < 120) skidUpdate(a.car); } partsUpdate(dt); propsUpdate(dt);
    // landings thump, drift exits boost
    if (g_pc.landEvt > 4.5f) { float k = g_pc.landEvt; g_cam.shake = tmax(g_cam.shake, clampf((k - 4.5f) * 0.07f, 0, 0.9f)); A.ui(S_BUMP, clampf(k / 16, 0.15f, 0.7f), 0.8f); if (k > 9) for (int i = 0; i < 8; i++) spawnPart(1, g_pc.p + V(rnd(-1.2f, 1.2f), -0.3f, rnd(-1.2f, 1.2f)), V(rnd(-3, 3), rnd(0.3f, 1.2f), rnd(-3, 3)), rnd(0.5f, 0.9f), 0.35f, V(0.7f, 1, 0)); }
    g_pc.landEvt = 0; for (Agent& a : g_ag) a.car.landEvt = 0;
    if (g_pc.boostEvt > 0) { A.ui(S_NITRO, 0.35f, 1.2f); chainAdd("DRIFT BOOST", g_pc.boostEvt * 70, CH_DRIFT); g_pc.boostEvt = 0; }
    // water and wrecks
    GroundHit g; groundAt(WLD, pWX(), pWZ(), g, g_pc.p.y); static bool wet; bool inWater = g.h < -0.2f && g_pc.p.y < 0.4f;
    if (inWater) { g_pc.v = g_pc.v * (1 - clampf(dt * 2.5f, 0, 1)); if (!wet) { A.ui(S_SPLASH, 0.5f); for (int i = 0; i < 30; i++) spawnPart(3, g_pc.p + V(0, 0.5f, 0), V(rnd(-4, 4), rnd(3, 8), rnd(-4, 4)), rnd(0.6f, 1.2f), 0.2f, V(1, 1, 1)); } }
    wet = inWater; static float sinkT; if (inWater && g_pc.p.y < -0.5f) sinkT += dt; else sinkT = 0;
    if (sinkT > 1.5f) { sinkT = 0; resetPlayer("FISHED OUT OF THE WATER"); }
    if (g_pc.upsideT > 2.5f && g_pc.speed() < 3) resetPlayer("BACK ON YOUR WHEELS");
    if (g_pc.p.y < groundY(g_pc.p.x, g_pc.p.z, g_pc.p.y) - 6) resetPlayer("CAR RESET");
    raceUpdate(dt); trafficUpdate(dt); poiUpdate(dt); gpsUpdate(dt); if (!g_race.on || g_race.phase > 0) chainUpdate(dt);
    if (!g_race.on) { copUpdate(dt); heatUpdate(dt); } else { removeRole(ROLE_COP); A.sirenK = 0; }
    wxUpdate(dt); jobUpdate(dt); if (!g_noCond) incidentUpdate(dt); stripUpdate(dt); careUpdate(dt);
    for (const Agent& a : g_ag) if (a.siren && a.burnT <= 0) { vec3 d = a.car.p - g_cam.pos; float k = clampf(1 - len(d) / 260, 0, 1) * 0.7f; if (k > A.sirenK) { A.sirenK = k; A.sirenPan = clampf(dot(norm(d), F.r), -1, 1); } }
    if (g_siren) { A.sirenK = tmax((float)A.sirenK, 0.6f); A.sirenPan = 0; }
    pedUpdate(dt); damageSmoke(g_pc, dt); for (Agent& a : g_ag) { vec3 d = a.car.p - g_pc.p; if (len2d(d.x, d.z) < 150) damageSmoke(a.car, dt); }
    static float chalT; chalT += dt; if (chalT > 2) { chalT = 0; checkChallenges(); }
    WLD.update(pWX(), pWZ(), 6);
    g_saveT += dt; if (g_saveT > 45 && !g_race.on) { g_saveT = 0; savePos(); writeSave(); }
    g_helpT -= dt;
    // audio
    float spd = g_pc.speed(); A.eng[0].rpm = g_pc.rpm; A.eng[0].load = in.throttle; A.eng[0].gain = 0.32f; A.eng[0].cyl = CARS[g_pc.id].cyl; A.eng[0].nitro = g_pc.nitroOn ? 1.0f : 0.0f; A.eng[0].limiter = g_pc.revLimit; A.eng[0].pan = 0;
    float bd = 1e9f; const Agent* nb = 0; for (const Agent& a : g_ag) { float d = len(a.car.p - g_pc.p); if (d < bd) { bd = d; nb = &a; } }
    if (nb && bd < 90) { A.eng[1].rpm = nb->car.rpm; A.eng[1].load = 0.6f; A.eng[1].gain = 0.22f * 15 / (15 + bd); A.eng[1].cyl = CARS[nb->car.id].cyl; vec3 rel = nb->car.p - g_cam.pos; A.eng[1].pan = clampf(dot(norm(rel), F.r), -1, 1); A.eng[1].nitro = nb->car.nitroOn ? 1.0f : 0.0f; } else A.eng[1].gain = 0;
    A.skidK = clampf(g_pc.skid * 1.6f, 0, 1) * (g_pc.onRoad ? 0.55f : 0.15f); A.windK = tmax(clampf(spd / 70, 0, 1) * 0.5f, tmax(g_wx.rain * 0.15f, g_wx.dust * 0.5f)); A.rainK = g_wx.rain * 0.3f; A.rumbleK = !g_pc.onRoad && g_pc.wheelsDown > 0 ? clampf(spd / 25, 0, 1) * 0.5f : 0;
}
void openMap() {
    extern double g_mapX, g_mapZ; extern float g_mapMpp; g_mapX = pWX(); g_mapZ = pWZ(); g_mapMpp = 6; g_state = ST_MAP; g_stT = 0; rebuildKnown(); A.ui(S_UI2, 0.4f);
}
static struct { bool on; float ang, d, h; bool at; double x, y, z; } g_showroom;   // the self-test's photo camera: orbits the player's car, no HUD
static void stDrive(float dt) {
    if (!g_paused && !g_dbgOpen && hitAny(VK_F1)) { g_dbgOpen = true; g_dsel = 0; A.ui(S_UI2, 0.4f); g_hit[VK_F1] = false; }
    if (g_dbgOpen || g_jobMenu) {}
    else if (!g_paused) {
        if (hitAny(VK_ESCAPE) || padHit(PAD_START)) { g_paused = true; g_psel = 0; g_settings = g_careerOpen = g_netPage = false; A.ui(S_UI2, 0.4f); g_hit[VK_ESCAPE] = false; }   /* use the key up: the menu is drawn this same frame, and Esc closes it */
        else if (hitAny('M') || padHit(PAD_BACK)) { openMap(); }
        else if (hitAny('C') || padHit(PAD_Y)) { g_cam.mode = (g_cam.mode + 1) % 4; }
        else if (hitAny('R') || padHit(PAD_RB)) resetPlayer("CAR RESET");
        else if (hitAny('J') && !g_race.on && g_wreckT <= 0) { if (g_job.on) jobEnd("home time"); else if (g_heat.pursuit) toast("NOT NOW", "lose the police first", GREY, 0, 1.6f); else { g_jobMenu = true; g_hit['J'] = false; A.ui(S_UI2, 0.4f); } }
        else if (hitAny(VK_RETURN) && g_raceOffer > 0 && !g_race.on) { if (joinRace()) return; toast("TOO LATE", "they've gone without you", GREY, 0, 2); g_raceOffer = 0; }
        if (hitAny('P')) copyPostcard();
        if (hitAny('H') || padHit(PAD_LB)) { if (hasSiren(g_pc.id)) { g_siren = !g_siren; toast(g_siren ? "SIREN ON" : "SIREN OFF", g_siren ? "traffic pulls over" : "", RED, 0, 1.4f); } else A.ui(S_HORN, 0.45f, isHeavy(g_pc.id) ? 0.55f : g_pc.st.bike ? 1.35f : 1.0f); }
        if ((hitAny(VK_RETURN) || padHit(PAD_X)) && g_near && g_pc.speed() < 12 && !(g_cruise && g_near->type == POI_RACE) && !g_heat.pursuit) {
            if (g_near->type == POI_GARAGE) { extern void openGarage(const Poi&); openGarage(*g_near); return; }
            if (g_near->type == POI_RACE) { int need = tierRank(tierAt(g_near->x, g_near->z, hash2(g_near->ci, g_near->cj, g_seed + 501)));
                if (need > myRank()) { char b[64]; snprintf(b, sizeof b, "reach %s rank (%d rep) to enter", RANK_NAME[need], RANK_REP[need]); toast("EVENT LOCKED", b, GREY); A.ui(S_LOSE, 0.25f); return; }
                if (buildRace(*g_near, g_card)) { g_state = ST_CARD; g_stT = 0; A.ui(S_UI2, 0.4f); return; } toast("ROAD CLOSED", "this event could not find a route", GREY); g_near = 0; }
        }
    }
    float gdt = g_paused || g_dbgOpen || g_jobMenu ? 0.0f : dt; if (gdt > 0) driveUpdate(gdt);
    interpBegin(); camFollow(dt, false); if (g_showroom.on) { vec3 mid = g_showroom.at ? toLocal(g_showroom.x, g_showroom.y, g_showroom.z) : g_pc.p; g_cam.pos = mid + V(cosf(g_showroom.ang), 0, sinf(g_showroom.ang)) * g_showroom.d + V(0, g_showroom.h, 0); g_cam.look = mid + V(0, 0.2f, 0); g_cam.fov = 0.8f; }
    setCamera(g_cam.pos, g_cam.look, g_cam.fov); sceneCommon(true); interpEnd();
    F.blur = cfg.blur ? clampf((g_pc.speed() - 28) / 45, 0, 1) * 0.55f + (g_pc.nitroOn ? 0.25f : 0) : 0;
    if (g_paused) { A.eng[0].gain = 0.08f; A.skidK = A.windK = A.rumbleK = A.rainK = 0; }
    if (g_showroom.on) return;
    drawNames(); drawTopLeft(); drawMinimap(); drawSpeedo(); drawChain(); if (g_race.on) drawRaceHud(); else { drawPrompt(); drawHeat(); drawJob(); } drawHelp();
    { float s = (float)S1, R0 = 62 * s; drawDamageBar(U.W - 2 * R0 - 30 * s, U.H - 10 * s, 2 * R0 - 10 * s); drawCare(U.W - 2 * R0 - 104 * s, U.H - 122 * s); }
    drawToasts(gdt);
    if (g_jobMenu) jobMenu(); else if (g_paused) pauseMenu(); else if (g_dbgOpen && g_state == ST_DRIVE) debugMenu();
    if (g_god || g_infNitro) { char gb[48]; snprintf(gb, sizeof gb, "%s%s", g_god ? "GOD MODE  " : "", g_infNitro ? "INFINITE NITRO" : ""); U.label(U.W / 2, 10.0f * S1, gb, RED, S1); }
}

// ------------------------------------------------------------------ the world map
double g_mapX, g_mapZ; float g_mapMpp = 6; static int g_mapSel = -1; static POINT g_dragFrom; static bool g_dragging; static double g_dragX, g_dragZ;
static void stMap(float dt) {
    setCamera(g_cam.pos, g_cam.look, g_cam.fov); sceneCommon(true); WLD.update(pWX(), pWZ(), 4);
    // the whole screen is the map; the legend is a paper card pinned over its right side
    float mx = 0, my = 0, mw = U.W, mh = U.H; U.rect(mx, my, mw, mh, PAPER2);
    float cardW = 290.0f * S1, cardX = U.W - cardW - 14.0f * S1, cardY = 14.0f * S1;
    float cardH = (56 + 22 + 8 * 15 + 12 + 4 * 18 + 16) * (float)S1 + (g_tdbg.on ? 130.0f * S1 : 0);
    // input: pan, zoom, pick
    float pan = 420.0f * S1 * g_mapMpp * dt; float px = 0, pz = 0; if (g_key['A'] || g_key[VK_LEFT]) px -= 1; if (g_key['D'] || g_key[VK_RIGHT]) px += 1; if (g_key['W'] || g_key[VK_UP]) pz -= 1; if (g_key['S'] || g_key[VK_DOWN]) pz += 1;
    if (g_pad.ok) { px += g_pad.lx; pz -= g_pad.ly; } g_mapX += px * pan; g_mapZ += pz * pan;
    float zoom = 0; if (g_key['Q'] || g_key[VK_OEM_MINUS] || g_key[VK_SUBTRACT]) zoom += 1; if (g_key['E'] || g_key[VK_OEM_PLUS] || g_key[VK_ADD]) zoom -= 1; if (g_pad.ok) zoom += g_pad.lt - g_pad.rt;
    g_mapMpp = clampf(g_mapMpp * expf(zoom * dt * 1.8f), 0.6f, 60); if (g_wheel) { g_mapMpp = clampf(g_mapMpp * powf(0.8f, (float)g_wheel), 0.6f, 60); }
    bool overCard = mouseIn(cardX, cardY, cardW, cardH + 90.0f * S1);
    if (g_mbHit[0] && mouseIn(mx, my, mw, mh) && !overCard && !g_tpPick) { g_dragging = true; g_dragFrom = g_cursor; g_dragX = g_mapX; g_dragZ = g_mapZ; }
    if (g_dragging) { if (!g_mb[0]) g_dragging = false; else { g_mapX = g_dragX - (g_cursor.x - g_dragFrom.x) / R.uiK * g_mapMpp; g_mapZ = g_dragZ - (g_cursor.y - g_dragFrom.y) / R.uiK * g_mapMpp; } }
    if (hitAny(VK_TAB) || padHit(PAD_RB) || padHit(PAD_LB)) { if (!g_known.empty()) { int d = padHit(PAD_LB) || g_key[VK_SHIFT] ? -1 : 1; g_mapSel = (g_mapSel + d + (int)g_known.size()) % (int)g_known.size(); g_mapX = g_known[g_mapSel].x; g_mapZ = g_known[g_mapSel].z; A.ui(S_UI, 0.3f); } }
    if (hitAny('P') || padHit(PAD_Y)) { g_mapX = pWX(); g_mapZ = pWZ(); }
    drawMapArea(mx, my, mw, mh, g_mapX, g_mapZ, g_mapMpp, true, true); U.frame(6.0f * S1, 6.0f * S1, mw - 12.0f * S1, mh - 12.0f * S1, INKP, 2.0f * S1); U.frame(10.0f * S1, 10.0f * S1, mw - 20.0f * S1, mh - 20.0f * S1, INKP, (float)S1);
    // what's under the cursor
    float cx = mx + mw / 2, cy = my + mh / 2; double hx = g_mapX, hz = g_mapZ; bool mouse = mouseIn(mx, my, mw, mh) && !overCard && !g_pad.ok;
    if (mouse) { hx = g_mapX + (UX() - cx) * g_mapMpp; hz = g_mapZ + (UY() - cy) * g_mapMpp; }
    else { U.rect(cx - 10.0f * S1, cy - S1 * 0.5f, 20.0f * S1, (float)S1, INKP); U.rect(cx - S1 * 0.5f, cy - 10.0f * S1, (float)S1, 20.0f * S1, INKP); }
    const Poi* hov = 0; float hd = 12.0f * S1 * g_mapMpp; for (const Poi& p : g_known) { float d = (float)sqrt((p.x - hx) * (p.x - hx) + (p.z - hz) * (p.z - hz)); if (d < hd) { hd = d; hov = &p; } }
    if (hov) cardH += 82.0f * S1;
    U.paper(cardX, cardY, cardW, cardH, ORANGE); float sx = cardX + 16.0f * S1, sy = cardY + 56.0f * S1; U.text(sx, cardY + 12.0f * S1, "WORLD MAP", WHITE, 3 * S1);
    { int ne = (int)WLD.explored.size(); char eb[48]; snprintf(eb, sizeof eb, "%.1f KM2 CHARTED", ne * (CHUNK / 1000.0f) * (CHUNK / 1000.0f)); U.textf(cardX + cardW - 16.0f * S1, sy, DIM, S1, 2, "%s", eb); }
    char b[96], d[32];
    if (hov) {
        U.slant(sx, sy, cardW - 32.0f * S1, 92.0f * S1, PAPER2, poiCol(hov->type)); u64 k = poiKey(hov->ci, hov->cj);
        snprintf(b, sizeof b, "%s", hov->type == POI_RACE ? RACE_KIND[hov->raceKind] : poiName(*hov)); U.text(sx + 14.0f * S1, sy + 6.0f * S1, b, poiCol(hov->type), 2 * S1);
        std::string where = regionName(hov->x, hov->z); U.text(sx + 14.0f * S1, sy + 30.0f * S1, where.c_str(), GREY, S1);
        distStr(d, sizeof d, sqrt((hov->x - pWX()) * (hov->x - pWX()) + (hov->z - pWZ()) * (hov->z - pWZ()))); U.textf(sx + 14.0f * S1, sy + 46.0f * S1, GREY, S1, 0, "%s AWAY", d);
        if (hov->type == POI_RACE) { auto it = SV.races.find(k); U.textf(sx + 14.0f * S1, sy + 62.0f * S1, GOLD, S1, 0, "TIER %d   %s", tierAt(hov->x, hov->z, hash2(hov->ci, hov->cj, g_seed + 501)), it == SV.races.end() || it->second.place >= 99 ? "NOT RACED" : (hov->raceKind == RK_BLITZ ? (it->second.place == 1 ? "BEAT THE CLOCK" : "OUT OF TIME") : ordinal(it->second.place))); }
        if (hov->type == POI_TRAP && SV.traps.count(k)) U.textf(sx + 14.0f * S1, sy + 62.0f * S1, GOLD, S1, 0, "BEST %d %s", (int)(cfg.units ? SV.traps[k] / 1.609f : (float)SV.traps[k]), spdUnit());
        if (hov->type == POI_GARAGE) U.textf(sx + 14.0f * S1, sy + 62.0f * S1, CYAN, S1, 0, "%s: FAST TRAVEL", g_pad.ok ? "X" : "F");
        sy += 104.0f * S1;
    } else { std::string where = regionName(hx, hz); U.text(sx, sy, where.c_str(), GREY, S1); sy += 22.0f * S1; }
    static const char* KEYS[] = { "ARROWS/WASD  PAN", "Q E / WHEEL  ZOOM", "ENTER / A / R-CLICK  WAYPOINT", "F / X  FAST TRAVEL (GARAGES)", "TAB / LB RB  NEXT PLACE", "P / Y  FIND YOUR CAR", "T  TELEPORT HERE (DEBUG)", "M / ESC  CLOSE" };
    for (int i = 0; i < 8; i++) U.text(sx, sy + i * 15.0f * S1, KEYS[i], DIM, S1); sy += 8 * 15.0f * S1 + 12.0f * S1;
    if (g_tdbg.on) {   // the track generator's numbers for the last circuit it built
        const TrackEval& ev = g_tdbg.best; U.text(sx, sy, "TRACK DEBUG", RED, S1); sy += 15.0f * S1;
        if (!g_tdbg.has) { U.text(sx, sy, "NO CIRCUIT BUILT YET", GREY, S1); sy += 15.0f * S1; }
        else { char ln[8][64]; distStr(d, sizeof d, ev.len);
            snprintf(ln[0], 64, "%d LOOPS, %d VALID", g_tdbg.tried, g_tdbg.valid); snprintf(ln[1], 64, "SCORE %.2f   %s", ev.score, d);
            snprintf(ln[2], 64, "%d CORNERS  %dL %dR", ev.corners, ev.lefts, ev.rights); snprintf(ln[3], 64, "LONGEST STRAIGHT %dM", (int)ev.longest);
            snprintf(ln[4], 64, "CORNER %.2f SHAPE %.2f", ev.sCorner, ev.sShape); snprintf(ln[5], 64, "STRAIGHT %.2f L/R %.2f", ev.sStraight, ev.sLR);
            snprintf(ln[6], 64, "RADIUS %.2f FLOW %.2f", ev.sRadius, ev.sFlow); snprintf(ln[7], 64, "HAIRPINS %d", ev.hairpins);
            for (int i = 0; i < 8; i++) { U.text(sx, sy, ln[i], WHITE, S1); sy += 13.0f * S1; } }
        sy += 8.0f * S1;
    }
    int counts[5] = { 0 }; for (const Poi& p : g_known) counts[p.type]++;
    for (int t = 1; t <= 4; t++) { poiIcon(sx + 6.0f * S1, sy + 6.0f * S1, t, 4.5f * S1, poiCol(t)); U.textf(sx + 20.0f * S1, sy, WHITE, S1, 0, "%s  %d", t == POI_RACE ? "RACES" : t == POI_GARAGE ? "GARAGES" : t == POI_TRAP ? "SPEED TRAPS" : "VISTAS", counts[t]); sy += 18.0f * S1; }
    distStr(d, sizeof d, g_mapMpp * 100); U.paper(24.0f * S1, mh - 62.0f * S1, 128.0f * S1, 40.0f * S1, ORANGE); U.rect(38.0f * S1, mh - 32.0f * S1, 100.0f * S1, 2.0f * S1, INKP); U.textf(38.0f * S1, mh - 54.0f * S1, WHITE, S1, 0, "%s", d);
    // actions
    bool setWp = hitAny(VK_RETURN) || padHit(PAD_A) || (g_mbHit[1] && mouseIn(mx, my, mw, mh) && !overCard);
    if (g_tpPick) { U.slant(mx + mw / 2 - 170.0f * S1, my + 10.0f * S1, 340.0f * S1, 30.0f * S1, C(0.5f, 0.05f, 0.05f, 0.9f), RED); U.text(mx + mw / 2 - 150.0f * S1, my + 16.0f * S1, "PICK A SPOT TO TELEPORT", WHITE, 2 * S1); }
    if ((g_tpPick && (setWp || (g_mbHit[0] && mouseIn(mx, my, mw, mh) && !overCard))) || hitAny('T')) { teleportTo(hov ? hov->x : hx, hov ? hov->z : hz); return; }
    if (setWp) { if (hov) { char nm[64]; snprintf(nm, sizeof nm, "%s", hov->type == POI_RACE ? RACE_KIND[hov->raceKind] : poiName(*hov)); setWaypoint(hov->x, hov->z, nm); } else { std::string nm = regionName(hx, hz); setWaypoint(hx, hz, nm.c_str()); } A.ui(S_CHECK, 0.4f); toast("WAYPOINT SET", SV.wpName, GOLD, 0, 1.8f); shareWaypoint(); }
    if ((hitAny('F') || padHit(PAD_X)) && hov && hov->type == POI_GARAGE && !g_race.on) { A.ui(S_GO, 0.4f); jobEnd("you left the job"); beginLoad(hov->x, hov->z, yawOf(V(-1, 0, -1)), ST_DRIVE); return; }
    if (hitAny('M', VK_ESCAPE) || padHit(PAD_BACK) || padHit(PAD_B)) { g_state = ST_DRIVE; g_tpPick = false; A.ui(S_UI2, 0.3f); }
    drawToasts(dt);
}

// ------------------------------------------------------------------ garage
#include "trade.h"
struct GarageUI { int tab, sel[GT_COUNT]; Poi poi; float ang; Car disp; int dispId, dispModel; vec3 dispPaint; };
static GarageUI g_gar;
void openGarage(const Poi& p) {
    jobEnd("home time"); g_gar.poi = p; g_gar.tab = 0; while (!tabAt(garKind(p), g_gar.tab)) g_gar.tab++; for (int& s : g_gar.sel) s = 0; g_gar.sel[0] = SV.car; g_gar.sel[1] = 0; g_gar.sel[2] = SV.cars[SV.car].paint + 1; g_gar.ang = 0.6f; g_gar.dispId = -1; g_state = ST_GARAGE; g_stT = 0;
    endRace(); placeCar(g_pc, p.x, p.z, yawOf(V(-1, 0, -1))); g_pc.v = V(0, 0, 0); A.ui(S_UI2, 0.4f);
    if (g_cruise || g_noCond) { if (g_pc.hp < 100 || g_pc.nd || g_pc.shape() < 0.99f) { g_pc.repair(); toast("REPAIRED", "good as new", CYAN, 0, 2.0f); } }   // everywhere else repairs are on the REPAIR tab, and cost money
    stopPursuit(); removeRole(ROLE_COP);   // the garage door comes down behind you
}
static void statBar(float x, float y, float w, const char* name, float k, float k2, Col c) {
    U.text(x, y, name, GREY, S1); float bx = x + 90.0f * S1, bw = w - 90.0f * S1; U.rect(bx, y + 2.0f * S1, bw, 6.0f * S1, C(0, 0, 0, 0.12f));
    if (k2 > k) U.rect(bx, y + 2.0f * S1, bw * clampf(k2, 0, 1), 6.0f * S1, C(0.2f, 0.55f, 0.12f)); U.rect(bx, y + 2.0f * S1, bw * clampf(k, 0, 1), 6.0f * S1, inkOf(c));
}
static int g_lineup;   // self-test only: the garage shows every car in a row
static void stGarage(float dt) {
    GarageUI& G = g_gar; const int kind = garKind(G.poi); auto step = [&](int d) { do G.tab = (G.tab + d + GT_COUNT) % GT_COUNT; while (!tabAt(kind, G.tab)); A.ui(S_UI, 0.3f); };
    if (hitAny('Q') || padHit(PAD_LB)) step(-1); if (hitAny('E', VK_TAB) || padHit(PAD_RB)) step(1);
    G.sel[0] = (int)clampf((float)G.sel[0], 0, NCARS - 1); G.sel[1] = (int)clampf((float)G.sel[1], 0, UP_COUNT - 1); G.sel[2] = (int)clampf((float)G.sel[2], 0, NPAINTS);
    int s0 = G.sel[G.tab];
    // which car is on the turntable
    int showId = G.tab == 0 ? s0 : SV.car, dispKey = 0; Cond look0; look0.fresh(); storeCond(); if (G.tab == GT_SELL) { int k = -1; for (int i = 1; i < NCARS; i++) if (SV.cars[i].own && ++k <= s0) showId = i; }
    if (G.tab == GT_SALV) { Wreck w = wreckAt(G.poi, (int)clampf((float)s0, 0, 2)); showId = w.id; look0 = w.c; dispKey = 100 * (s0 + 1); } else if (SV.cars[showId].own && !g_noCond) look0 = SV.cars[showId].c;   // it stands there in the state it's in
    vec3 paint = G.tab == 2 ? (s0 == 0 ? CARS[SV.car].paint : PAINTS[s0 - 1]) : (SV.cars[showId].own ? paintOf(showId) : CARS[showId].paint);
    Tune tn = SV.cars[showId].own ? SV.cars[showId].t : Tune(); if (!SV.cars[showId].own) memset(&tn, 0, sizeof tn);
    // on the upgrades tab the car wears the next level of the highlighted upgrade, so you see what you'd be buying
    int pu = G.tab == 1 ? G.sel[1] : -1; bool preview = pu >= 0 && tn.up[pu] < 3; Tune look = tn; if (preview) look.up[pu]++;
    if (G.dispId != showId + dispKey || G.dispPaint.x != paint.x || G.dispPaint.y != paint.y || G.dispPaint.z != paint.z) { G.dispId = showId + dispKey; G.dispPaint = paint; G.disp.init(showId, tn, paint); loadCond(G.disp, look0); float fwdBy = tmax(0.0f, tailOf(showId) - 2.6f) * 0.7071f;   /* long ones pull forward so the back end clears the building */
        placeCar(G.disp, G.poi.x - fwdBy, G.poi.z - fwdBy, yawOf(V(-1, 0, -1))); G.disp.p.y -= 0.05f; }
    G.dispModel = modelFor(showId, paint, look);
    // the camera swings round to the part: the bonnet, a wheel, the roof, the tail, the stripes (an engine on the deck for the mid-engined car)
    static const float PART_ANG[UP_COUNT] = { 0.55f, 1.45f, 0.9f, PI - 0.55f, 0.7f }, PART_H[UP_COUNT] = { 2.6f, 0.9f, 4.4f, 2.0f, 3.6f }, PART_D[UP_COUNT] = { 7.6f, 6.6f, 7.6f, 7.8f, 8.0f };
    static float camH = 2.1f, camD = 8.6f; float baseAng = atan2f(-1.0f, -1.0f);
    if (pu >= 0) { float ta = baseAng + PART_ANG[pu] + (pu == UP_ENGINE && CARS[showId].style == BS_SUPER ? PI - 1.1f : 0) + sinf(g_stT * 0.5f) * 0.12f, d = ta - G.ang; d = d - 2 * PI * floorf((d + PI) / (2 * PI)); G.ang += d * (1 - expf(-dt * 3));
        camH = damp(camH, PART_H[pu], 3, dt); camD = damp(camD, PART_D[pu], 3, dt); }
    else { G.ang += dt * 0.25f; camH = damp(camH, 2.1f, 2, dt); camD = damp(camD, 8.6f, 2, dt); }
    // stand further back for the long ones, and aim at the middle of the whole rig
    static float ext = 0, tall = 0; float L2 = noseOf(showId) + tailOf(showId); ext = damp(ext, isSpecial(showId) ? tmax(-1.6f, (L2 - 4.7f) * 0.95f) : 0.0f, 5, dt); tall = damp(tall, isSpecial(showId) ? CARS[showId].hgt - 1.45f : 0.0f, 5, dt);
    vec3 c = G.disp.p - G.disp.fwd() * ((tailOf(showId) - noseOf(showId)) * 0.5f) + V(0, tall * 0.35f, 0); vec3 pos = c + V(sinf(G.ang) * (camD + ext), camH + tall * 0.6f, cosf(G.ang) * (camD + ext)); float gy = groundY(pos.x, pos.z) + 0.8f; if (pos.y < gy) pos.y = gy;
    vec3 cf = norm(c - pos), cr = norm(cross(cf, V(0, 1, 0)));   // aim left of the car so it sits in the open right half of the screen
    if (g_lineup) {   // self-test: every car parked nose to tail in a row, seen from the side (or 3/4 when g_lineup == 2)
        vec3 fw = G.disp.fwd(), rt = G.disp.right(); float span = 0;
        for (int k = 0; k < NRACE; k++) span += CARS[k].len + 1.2f;
        vec3 mid = G.disp.p + fw * (span * 0.5f - CARS[0].len * 0.5f), eye = mid + rt * 24.0f + V(0, 1.6f, 0), look = mid + V(0, 0.6f, 0);
        if (g_lineup == 2) { vec3 a = G.disp.p + fw * 4.0f; eye = a + rt * 6.5f - fw * 7.5f + V(0, 2.2f, 0); look = a + fw * 2.0f + V(0, 0.5f, 0); }
        if (g_lineup == 3) { vec3 a = G.disp.p + fw * (span - 8.0f); eye = a - rt * 6.0f + fw * 9.0f + V(0, 2.0f, 0); look = a - fw * 1.0f + V(0, 0.5f, 0); }
        if (g_lineup >= 4) {   // the working fleet, noses in a line, from the front (4) and from one end (5)
            float w = 0; for (int k = NRACE; k < NCARS; k++) w += CARS[k].wid + 1.3f; float yw = yawOf(rt), at = 0; mid = G.disp.p + fw * (w * 0.5f);
            if (g_lineup == 4) { eye = mid + rt * 21.0f + V(0, 6.5f, 0); look = mid + V(0, 0.4f, 0); } else { eye = mid + fw * (w * 0.5f + 7) + rt * 11.0f + V(0, 4.0f, 0); look = mid + fw * (w * 0.12f) + V(0, 0.8f, 0); }
            setCamera(eye, look, 0.9f); setSky(); addWorld(); addLamps();
            for (int k = NRACE; k < NCARS; k++) { Car cc = G.disp; Tune t0; memset(&t0, 0, sizeof t0); cc.init(k, t0, CARS[k].paint); at += CARS[k].wid * 0.5f + 0.65f; cc.q = cc.vq = qyaw(yw); cc.yaw = cc.trYaw = yw; cc.p = G.disp.p + fw * at - rt * noseOf(k); cc.p.y = groundY(cc.p.x, cc.p.z) + cc.st.cgH; settleCar(cc);
                drawCar(cc, modelFor(k, CARS[k].paint, t0), false, false); drawBeacons(cc, true); at += CARS[k].wid * 0.5f + 0.65f; }
            WLD.update(G.poi.x, G.poi.z, 4); return; }
        setCamera(eye, look, g_lineup == 1 ? 0.72f : 0.9f); setSky(); addWorld(); addLamps();
        float at = 0; for (int k = 0; k < NRACE; k++) { Car cc = G.disp; Tune t0; memset(&t0, 0, sizeof t0); cc.init(k, t0, CARS[k].paint); cc.vq = G.disp.vq; cc.p = G.disp.p + fw * (at + CARS[k].len * 0.5f - CARS[0].len * 0.5f); cc.p.y = G.disp.p.y + (cc.st.cgH - G.disp.st.cgH);
            drawCar(cc, modelFor(k, CARS[k].paint, t0), false, false); at += CARS[k].len + 1.2f; }
        WLD.update(G.poi.x, G.poi.z, 4); return; }
    setCamera(pos, c + V(0, 0.55f + (camD + ext) * 0.2f + tall * 0.5f, 0) - cr * ((camD + ext) * 0.3f), 0.9f);   /* and up, so it stands below the spec card */ setSky(); addWorld(); addLamps(); addParticles(); g_noRider = true; drawCar(G.disp, G.dispModel, F.night > 0.35f, false); g_noRider = false; drawBeacons(G.disp, false);
    F.hlOn = 0; WLD.update(G.poi.x, G.poi.z, 4); A.eng[0].gain = 0.05f; A.eng[0].rpm = 850; A.skidK = A.windK = A.rumbleK = A.rainK = 0;
    // panels
    U.paper(-10.0f * S1, -10.0f * S1, U.W * 0.42f + 10.0f * S1, U.H + 20.0f * S1, C(0, 0, 0, 0)); U.rect(U.W * 0.42f - 14.0f * S1, 0, 6.0f * S1, U.H, inkOf(ORANGE));
    float x = 30.0f * S1, y = 24.0f * S1; U.text(x, y, GAR_NAME[kind], ORANGE, 4 * S1); U.rect(x, y + 40.0f * S1, U.W * 0.42f - 2 * x, 3.0f * S1, INKP); U.rect(x, y + 46.0f * S1, U.W * 0.42f - 2 * x, (float)S1, INKP);
    std::string m = money(SV.money); U.label(U.W - 42.0f * S1 - Ui::width(m.c_str(), 3 * S1) / 2.0f, y, m.c_str(), GOLD, 3 * S1, GOLD);
    float tx = x; y += 56.0f * S1; const char* const* TABS = GT_NAME;
    for (int t = 0; t < GT_COUNT; t++) { if (!tabAt(kind, t)) continue; float w = (float)Ui::width(TABS[t], 2 * S1) + 30.0f * S1; if (tx > x && tx + w > U.W * 0.42f - 24.0f * S1) { tx = x; y += 32.0f * S1; } bool on = G.tab == t; if (mouseIn(tx, y, w, 28.0f * S1) && g_mbHit[0]) { G.tab = t; A.ui(S_UI, 0.3f); } U.slant(tx, y, w, 28.0f * S1, on ? INKP : PANEL, on ? ORANGE : fade(ORANGE, 0.4f)); U.text(tx + 14.0f * S1, y + 4.0f * S1, TABS[t], on ? PANEL : WHITE, 2 * S1, false); tx += w + 10.0f * S1; }
    int& sel = G.sel[G.tab];
    y += 46.0f * S1; float w = U.W * 0.42f - 2 * x;
    int cur = SV.car; const CarSpec& cs = CARS[showId];
    if (G.tab == 0) {
        const char* names[NCARS]; std::string vals[NCARS]; for (int i = 0; i < NCARS; i++) { names[i] = CARS[i].name; vals[i] = i == cur ? "DRIVING" : SV.cars[i].own ? "OWNED" : (!g_cruise && carRank(i) > myRank()) ? std::string(carRank(i) == 1 ? "RACER" : RANK_NAME[carRank(i)]) : money(listPrice(i, kind)); }   /* the rank it needs; the full name is too long for the row */
        static int top; int rows = tmax(4, (int)((U.H - 44.0f * S1 - y) / (30.0f * S1)));   /* as many as fit above the help line */
        int c2 = menu(names, vals, NCARS, sel, x, y, w, 30.0f * S1, true, S1 + (S1 + 1) / 2, rows, &top);
        if (c2 >= 0 && !SV.cars[c2].own && !g_cruise && carRank(c2) > myRank()) { A.ui(S_LOSE, 0.3f); char b[64]; snprintf(b, sizeof b, "reach %s rank to buy it", RANK_NAME[carRank(c2)]); toast("LOCKED", b, GREY, 0, 1.8f); c2 = -1; }
        if (c2 >= 0) { if (SV.cars[c2].own) { SV.car = c2; setPlayerCar(); toast("NOW DRIVING", CARS[c2].name, CYAN, 0, 1.8f); }
            else if (SV.money >= listPrice(c2, kind)) { SV.money -= listPrice(c2, kind); SV.cars[c2].own = true; SV.cars[c2].c.fresh(); G.dispId = -1; SV.car = c2; setPlayerCar(); A.ui(S_CASH, 0.5f); toast("BOUGHT", CARS[c2].name, GOLD, 1, 2.5f); writeSave(); }
            else { A.ui(S_LOSE, 0.3f); toast("NOT ENOUGH MONEY", money(listPrice(c2, kind) - SV.money).insert(0, "you need ").c_str(), RED, 0, 1.8f); } }
    } else if (G.tab == 1) {
        const char* names[UP_COUNT]; std::string vals[UP_COUNT]; Tune& t = SV.cars[cur].t;
        for (int i = 0; i < UP_COUNT; i++) { names[i] = UPG_NAME[i]; std::string pips; for (int l = 0; l < 3; l++) pips += l < t.up[i] ? "#" : "-"; vals[i] = t.up[i] >= 3 ? pips + "  MAX" : pips + "  " + money(upgCost(cur, i, t.up[i] + 1)); }
        int c2 = menu(names, vals, UP_COUNT, sel, x, y, w, 30.0f * S1, true, S1 + (S1 + 1) / 2);
        float dy = y + UP_COUNT * 30.0f * S1 + 8.0f * S1; U.para(x, dy, w, UPG_DESC[sel], GREY, S1, 14.0f * S1);
        if (t.up[sel] < 3) { U.textf(x, dy + 24.0f * S1, LIME, S1, 0, "LEVEL %d ADDS (SHOWN ON THE CAR):", t.up[sel] + 1); U.para(x, dy + 40.0f * S1, w, upgLook(cur, sel, t.up[sel]), WHITE, S1, 14.0f * S1); }
        else U.text(x, dy + 24.0f * S1, "FULLY UPGRADED", GOLD, S1);
        if (c2 >= 0) { int lv = t.up[c2]; if (lv >= 3) A.ui(S_LOSE, 0.3f); else { int cost = upgCost(cur, c2, lv + 1); if (SV.money >= cost) { SV.money -= cost; t.up[c2]++; setPlayerCar(); G.dispId = -1; A.ui(S_CASH, 0.5f); toast("UPGRADED", UPG_NAME[c2], GOLD, 0, 1.6f); writeSave(); } else { A.ui(S_LOSE, 0.3f); toast("NOT ENOUGH MONEY", "", RED, 0, 1.4f); } } }
    } else if (G.tab != GT_PAINT) { if (garTab(G.tab, G.poi, sel, x, y, w)) G.dispId = -1;
    } else {
        int cols = 6; float cw = w / cols; if (menuLeft()) sel = (sel + NPAINTS) % (NPAINTS + 1); if (menuRight()) sel = (sel + 1) % (NPAINTS + 1); if (menuUp()) sel = tmax(0, sel - cols); if (menuDown()) sel = tmin(NPAINTS, sel + cols);
        bool pick = menuOk();
        for (int i = 0; i <= NPAINTS; i++) { float px = x + (i % cols) * cw, py = y + (i / cols) * cw; vec3 pc = i == 0 ? CARS[cur].paint : PAINTS[i - 1]; bool on = i == sel; if (mouseIn(px, py, cw, cw)) { if (g_cursorMoved) sel = i; if (g_mbHit[0]) { sel = i; pick = true; } }
            U.rect(px + 3.0f * S1, py + 3.0f * S1, cw - 6.0f * S1, cw - 6.0f * S1, on ? inkOf(ORANGE) : INKP); U.rect(px + 6.0f * S1, py + 6.0f * S1, cw - 12.0f * S1, cw - 12.0f * S1, C(pc.x, pc.y, pc.z)); if (i == 0) U.text(px + 9.0f * S1, py + 9.0f * S1, "F", INK, S1, false); }
        U.textf(x, y + 3 * cw + 10.0f * S1, GREY, S1, 0, "%s   $200 A RESPRAY", sel == 0 ? "FACTORY COLOUR" : "CUSTOM COLOUR");
        if (pick) { if (sel - 1 == SV.cars[cur].paint) {} else if (SV.money >= 200) { SV.money -= 200; SV.cars[cur].paint = sel - 1; setPlayerCar(); A.ui(S_CASH, 0.4f); toast("RESPRAYED", "", GOLD, 0, 1.4f); writeSave(); } else toast("NOT ENOUGH MONEY", "", RED, 0, 1.4f); }
    }
    // the car's card
    float ix = U.W - 380.0f * S1, iy = 70.0f * S1, iw = 350.0f * S1; U.slant(ix, iy, iw, 200.0f * S1, PANEL, ORANGE);
    U.text(ix + 18.0f * S1, iy + 8.0f * S1, cs.name, WHITE, 3 * S1); U.para(ix + 18.0f * S1, iy + 42.0f * S1, iw - 40.0f * S1, cs.blurb, GREY, S1, 13.0f * S1);
    Tune t0 = tn; Tune t1 = tn; if (G.tab == 1 && sel < UP_COUNT && t1.up[sel] < 3) t1.up[sel]++; CarStats a = statsFor(showId, t0), b2 = statsFor(showId, t1); int pi0 = perfIndex(showId, t0), pi1 = perfIndex(showId, t1);
    float sy = iy + 80.0f * S1; statBar(ix + 18.0f * S1, sy, iw - 50.0f * S1, "POWER", a.kw / 900, b2.kw / 900, ORANGE); statBar(ix + 18.0f * S1, sy + 16.0f * S1, iw - 50.0f * S1, "GRIP", (a.grip - 0.8f) / 0.75f, (b2.grip - 0.8f) / 0.75f, ORANGE);
    float top0 = cs.topKmh * (1 + 0.04f * t0.up[UP_GEARBOX]) * (1 + 0.04f * t0.up[UP_ENGINE]), top1 = cs.topKmh * (1 + 0.04f * t1.up[UP_GEARBOX]) * (1 + 0.04f * t1.up[UP_ENGINE]);
    statBar(ix + 18.0f * S1, sy + 32.0f * S1, iw - 50.0f * S1, "TOP SPEED", (top0 - 150) / 280, (top1 - 150) / 280, ORANGE); statBar(ix + 18.0f * S1, sy + 48.0f * S1, iw - 50.0f * S1, "LIGHTNESS", (2000 - a.mass) / 1000, (2000 - b2.mass) / 1000, ORANGE);
    U.textf(ix + 18.0f * S1, sy + 70.0f * S1, WHITE, 2 * S1, 0, "PI %d %s", pi0, piClass(pi0)); if (pi1 != pi0) U.textf(ix + 170.0f * S1, sy + 70.0f * S1, LIME, 2 * S1, 0, "> %d", pi1);
    U.textf(ix + 18.0f * S1, sy + 96.0f * S1, GREY, S1, 0, "%d HP   %d KG   %s   %d %s", (int)(a.kw * 1.341f), (int)a.mass, cs.drive == 2 ? "AWD" : cs.drive == 1 ? "RWD" : "FWD", (int)(cfg.units ? top0 / 1.609f : top0), spdUnit());
    U.textf(30.0f * S1, U.H - 30.0f * S1, DIM, S1, 0, "%s", g_pad.ok ? "LB RB TABS    A SELECT    B LEAVE" : "Q E TABS    ENTER BUY / SELECT    ESC LEAVE");
    if (menuBack()) { setPlayerCar(); placeCar(g_pc, G.poi.x, G.poi.z, yawOf(V(-1, 0, -1))); savePos(); writeSave(); g_state = ST_DRIVE; camFollow(0, true); A.ui(S_UI2, 0.3f); }
    drawToasts(dt);
}

// ------------------------------------------------------------------ event card and results
static void stCard(float dt) {
    setCamera(g_cam.pos, g_cam.look, g_cam.fov); sceneCommon(true); U.rect(0, 0, U.W, U.H, C(0, 0, 0, 0.5f));
    const RaceDef& d = g_card; float w = 560.0f * S1, h = 330.0f * S1, x = (U.W - w) / 2, y = (U.H - h) / 2; U.slant(x, y, w, h, PANEL, ORANGE);
    U.textf(x + 40.0f * S1, y + 18.0f * S1, ORANGE, 2 * S1, 0, "%s   TIER %d", RACE_KIND[d.kind], d.tier); U.text(x + 40.0f * S1, y + 44.0f * S1, d.name, WHITE, 3 * S1);
    char ln[32], b[64]; distStr(ln, sizeof ln, d.len * d.laps);
    float ty = y + 96.0f * S1; if (d.loop) U.textf(x + 40.0f * S1, ty, WHITE, 2 * S1, 0, "%d LAPS   %s", d.laps, ln); else U.textf(x + 40.0f * S1, ty, WHITE, 2 * S1, 0, "POINT TO POINT   %s", ln);
    ty += 30.0f * S1; int mypi = perfIndex(SV.car, SV.cars[SV.car].t);
    if (d.kind == RK_BLITZ) { timeStr(b, sizeof b, d.par); U.textf(x + 40.0f * S1, ty, GREY, S1, 0, "BEAT THE CLOCK: %s", b); }
    else U.textf(x + 40.0f * S1, ty, GREY, S1, 0, "%d RIVALS, AROUND PI %d %s    YOUR CAR: PI %d %s", d.nopp, d.oppPI, piClass(d.oppPI), mypi, piClass(mypi));
    ty += 22.0f * S1; auto it = SV.races.find(d.key);
    if (it != SV.races.end() && it->second.place == 1) { float rk = repeatK(it->second); U.textf(x + 40.0f * S1, ty, GOLD, 2 * S1, 0, "PRIZE %s", money((long long)(d.reward * rk) / 10 * 10).c_str()); U.textf(x + 40.0f * S1, ty + 44.0f * S1, GREY, S1, 0, "REPEAT WIN %d%%%s", (int)(rk * 100 + 0.5f), rk < 0.59f ? ", DRIVE TO RECHARGE" : ""); }
    else U.textf(x + 40.0f * S1, ty, GOLD, 2 * S1, 0, "PRIZE %s", money(d.reward).c_str());
    if (it != SV.races.end() && it->second.place < 99) { char t2[32]; timeStr(t2, sizeof t2, it->second.time); U.textf(x + 40.0f * S1, ty + 28.0f * S1, LIME, S1, 0, "YOUR BEST: %s  %s", d.kind == RK_BLITZ ? (it->second.place == 1 ? "TARGET BEATEN" : "MISSED") : ordinal(it->second.place), it->second.time > 0 ? t2 : ""); }
    // the route, drawn small
    float rx = x + w - 200.0f * S1, ry = y + 90.0f * S1, rs = 160.0f * S1; U.rect(rx, ry, rs, rs, PAPER2); U.frame(rx, ry, rs, rs, INKP, (float)S1);
    double x0 = 1e30, x1 = -1e30, z0 = 1e30, z1 = -1e30; for (const DP& p : d.path.p) { x0 = tmin(x0, p.x); x1 = tmax(x1, p.x); z0 = tmin(z0, p.z); z1 = tmax(z1, p.z); }
    double sc = (rs - 20.0f * S1) / tmax(x1 - x0, z1 - z0); auto M = [&](const DP& p, float& sx, float& sy) { sx = rx + rs / 2 + (float)((p.x - (x0 + x1) / 2) * sc); sy = ry + rs / 2 + (float)((p.z - (z0 + z1) / 2) * sc); };
    for (size_t i = 1; i < d.path.p.size(); i += 1) { float ax, ay, bx, by; M(d.path.p[i - 1], ax, ay); M(d.path.p[i], bx, by); U.line(ax, ay, bx, by, 2.0f * S1, inkOf(ORANGE)); }
    { float ax, ay; M(d.path.p[0], ax, ay); U.disc(ax, ay, 4.0f * S1, C(0.2f, 0.55f, 0.12f), 10); if (!d.loop) { M(d.path.p.back(), ax, ay); U.disc(ax, ay, 4.0f * S1, INKP, 10); } }
    const char* it2[2] = { "START", "BACK" }; static int cs = 0; int c = menu(it2, 0, 2, cs, x + 40.0f * S1, y + h - 70.0f * S1, 220.0f * S1, 38.0f * S1, true);
    if (c == 0) { cs = 0; startRace(); return; } if (c == 1 || menuBack()) { cs = 0; g_state = ST_DRIVE; }
    (void)dt;
}
static void stResults(float dt) {
    camFollow(dt, false); setCamera(g_cam.pos, g_cam.look, g_cam.fov); sceneCommon(true); U.rect(0, 0, U.W, U.H, C(0, 0, 0, 0.45f));
    float w = 520.0f * S1, h = 120.0f * S1 + g_res.size() * 26.0f * S1 + 60.0f * S1, x = (U.W - w) / 2, y = (U.H - h) / 2; U.slant(x, y, w, h, PANEL, g_resWin ? GOLD : GREY);
    const RaceDef& d = g_race.d; U.text(x + 40.0f * S1, y + 16.0f * S1, d.name, GREY, S1);
    if (d.kind == RK_BLITZ) U.text(x + 40.0f * S1, y + 34.0f * S1, g_resWin ? "TARGET BEATEN" : "TARGET MISSED", g_resWin ? GOLD : RED, 4 * S1);
    else { char b[32]; snprintf(b, sizeof b, "%s PLACE", g_race.pFinished ? ordinal(g_resPlace) : "DID NOT FINISH"); if (!g_race.pFinished) snprintf(b, sizeof b, "DID NOT FINISH"); U.text(x + 40.0f * S1, y + 34.0f * S1, b, g_resWin ? GOLD : WHITE, 4 * S1); }
    float ty = y + 90.0f * S1;
    for (size_t i = 0; i < g_res.size(); i++) { const ResRow& r = g_res[i]; char t[32]; if (r.fin) timeStr(t, sizeof t, r.time); else snprintf(t, sizeof t, "--:--");
        U.textf(x + 40.0f * S1, ty, r.me ? ORANGE : WHITE, 2 * S1, 0, "%d  %s", (int)i + 1, r.name); U.textf(x + 270.0f * S1, ty + 4.0f * S1, GREY, S1, 0, "%s", CARS[r.car].name); U.textf(x + w - 40.0f * S1, ty, r.me ? ORANGE : WHITE, 2 * S1, 2, "%s", t); ty += 26.0f * S1; }
    if (d.kind == RK_BLITZ) { char p[32]; timeStr(p, sizeof p, d.par); U.textf(x + 40.0f * S1, ty, GREY, S1, 0, "TARGET %s", p); ty += 18.0f * S1; }
    U.textf(x + 40.0f * S1, ty + 8.0f * S1, GOLD, 2 * S1, 0, "%s %s", g_resPay > 0 ? "+" : "", g_resPay > 0 ? money(g_resPay).c_str() : "NO PRIZE"); if (g_resNote[0]) U.text(x + 240.0f * S1, ty + 12.0f * S1, g_resNote, GREY, S1);
    U.textf(x + w - 40.0f * S1, y + h - 30.0f * S1, DIM, S1, 2, "ENTER CONTINUE");
    if (g_stT > 0.6f && (menuOk() || menuBack() || g_mbHit[0])) { endRace(); savePos(); writeSave(); g_state = ST_DRIVE; A.ui(S_UI2, 0.4f); }
}

// ------------------------------------------------------------------ one frame
static void frame(float dt) {
    F.clear(); U.v = &F.ui; U.W = (float)R.UW; U.H = (float)R.UH; S1 = tmax(1, (int)floorf(R.UH / 420.0f)); U.s = (float)S1; U.regs.clear();
    g_t += dt; g_stT += dt; F.time = g_t; F.fade = 0; F.flash = 0; F.blur = 0; F.hlOn = 0; F.flashCol = V(1, 1, 1);
    A.volume = cfg.volume / 100.0f; A.musicVol = cfg.music / 100.0f; A.musicOn = cfg.music > 0; A.musicK = g_state == ST_DRIVE && !g_paused ? 0.75f : 1.0f;
    if (g_state != ST_DRIVE) { A.eng[1].gain = 0; A.skidK = A.windK = A.rumbleK = A.rainK = 0; }
    netUpdate(dt);   // whatever's on the screen: the others don't stop because you're looking at the map
    switch (g_state) {
    case ST_LOADING: stLoading(dt); break; case ST_TITLE: stTitle(dt); break; case ST_DRIVE: stDrive(dt); break; case ST_MAP: stMap(dt); break;
    case ST_GARAGE: stGarage(dt); break; case ST_CARD: stCard(dt); break; case ST_RESULTS: stResults(dt); break;
    }
    if (g_state != ST_LOADING && g_stT < 0.35f) F.fade = 1 - g_stT / 0.35f;
}

// ------------------------------------------------------------------ the build-time self test (--shots)
static void pumpMsgs() { MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageA(&m); } }
static bool pumpWorld(double x, double z, float maxSec) {
    DWORD t0 = GetTickCount(); while (true) { pumpMsgs(); int miss = WLD.update(x, z, 64); if (miss == 0 && WLD.pendingFine.empty() && WLD.pendingCoarse.empty()) return true; if ((GetTickCount() - t0) / 1000.0f > maxSec) { LOG("  world still loading after %.0fs (missing %d)", maxSec, miss); return false; } Sleep(5); }
}
// a minimised window draws nothing, so if somebody puts the test's window away it goes back up, behind everything else and without taking the focus
static void unhide() { if (!IsIconic(R.hwnd)) return; ShowWindow(R.hwnd, SW_SHOWNOACTIVATE); SetWindowPos(R.hwnd, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); pumpMsgs(); R.dirty = true; }
static void shot(const char* name) {
    snprintf(R.shotPath, sizeof R.shotPath, "%stest_results\\%s.png", g_dir, name); for (int i = 0; i < 50 && R.shotPath[0]; i++) { unhide(); R.draw(F); }
    if (R.shotPath[0]) { LOG("%s: no picture could be taken PROBLEM", name); R.shotPath[0] = 0; } }
static void runFrames(int n, float dt) { for (int i = 0; i < n; i++) { pumpMsgs(); memset(g_hit, 0, sizeof g_hit); frame(dt); R.draw(F); } }
static bool findBiome(int kind, double& ox, double& oz) {
    for (int ring = 0; ring < 400; ring++) { double r = 1500 + ring * 450.0; int n = 8 + ring * 2; for (int k = 0; k < n; k++) { double a = k * 6.2831853 / n + ring * 0.37; double x = cos(a) * r, z = sin(a) * r; Bio b = bioAt(x, z); float h = baseH(x, z, b); if (h < 3) continue;
        bool ok = false; switch (kind) { case 0: ok = b.urban > CITY_T + 0.06f; break; case 1: ok = b.urban > SUB_T + 0.01f && b.urban < CITY_T - 0.02f; break; case 2: ok = b.desert > 0.8f && b.urban < SUB_T - 0.05f; break;
            case 3: ok = b.mount > 0.75f && b.urban < SUB_T - 0.05f; break; case 4: ok = b.forest > 0.8f && b.mount < 0.2f && b.urban < SUB_T - 0.05f; break; case 5: ok = b.farm > 0.75f && b.urban < SUB_T - 0.05f; break; case 6: ok = b.cont < 0.39f && b.cont > 0.36f && b.urban < SUB_T; break; }
        if (ok) { ox = x; oz = z; return true; } } }
    return false;
}
static void driveTo(double x, double z, float tod, int frames) {
    GraphCache gc; NodeId n; double sx = x, sz = z; float yaw = 0;
    if (nearestNode(x, z, n)) { DP p = nodePos(n); std::vector<GEdge> ed; edgesOf(n, ed); sx = p.x; sz = p.z; if (!ed.empty()) { std::vector<DP> pts; edgePts(ed[0], pts); size_t k = tmin((size_t)6, pts.size() - 1); sx = pts[k].x; sz = pts[k].z; yaw = yawOf(V((float)(pts[k].x - pts[k - 1].x), 0, (float)(pts[k].z - pts[k - 1].z))); } }
    beginLoad(sx, sz, yaw, ST_DRIVE); pumpWorld(sx, sz, 40); g_tod = tod; cfg.timeMode = 0;
    for (int i = 0; i < 200 && g_state == ST_LOADING; i++) runFrames(1, 1.0f / 60); g_stT = 1; runFrames(frames, 1.0f / 60);
}
// drive the player's car along a motorway: up a slip road, along, through a cloverleaf and off again, on autopilot
static void motorwayTest() {
    bool nr = g_noir; g_noir = false; cfg.timeMode = 1; GraphCache gc; int col = -1, axis = 0, line = 0;
    for (int k = 0; k < 40 && col < 0; k++) { axis = k & 1; line = (k >> 2) * ((k & 2) ? 1 : -1); if (interchange(axis, line, 2)) col = 2; else if (interchange(axis, line, 4)) col = 4; } if (col < 0) { LOG("motorway test: no interchange found"); return; } double I = crossPos(axis, line, col);
    NodeId a = slipNode(axis, line, col, -1); DP ap = nodePos(a); LOG("interchange at %.0f, %.0f (%s)", ap.x, ap.z, regionName(ap.x, ap.z).c_str());
    // photographs from the air
    auto photo = [&](DP p, float ang, float d, float h, const char* nm) { beginLoad(p.x, p.z, 0, ST_DRIVE, p.y); pumpWorld(p.x, p.z, 40); for (int i = 0; i < 300 && g_state == ST_LOADING; i++) runFrames(1, 1.0f / 60); g_showroom.on = true; g_showroom.ang = ang; g_showroom.d = d; g_showroom.h = h; g_stT = 1; runFrames(3, 1.0f / 60); shot(nm); g_showroom.on = false; };
    DP deck = mwBeside(axis, line, 1, I, MW_OFF); photo(deck, 0.7f, 150, 110, "interchange_air"); photo(mwBeside(axis, line, 1, I + 5, MW_OFF), 2.4f, 28, 9, "motorway_side");
    DP cl = mwBeside(0, 0, 1, MW_AT, MW_OFF); photo(cl, 0.9f, 210, 170, "cloverleaf_air"); photo(cl, 0.35f, 90, 26, "cloverleaf_low");
    { double x, z; if (findBiome(3, x, z)) { int k = 0; (void)k; } for (int q = 0; q < 4000; q++) { int ax = q & 1, ln = (q >> 1) % 9 - 4, pos = (q / 18) * 5 - 500; DP m = mwCentre(ax, ln, pos); Bio b = bioAt(m.x, m.z); if (b.mount > 0.7f && b.urban < SUB_T - 0.05f && baseH(m.x, m.z, b) > 5) { photo(mwBeside(ax, ln, 1, pos, MW_OFF), 1.1f, 60, 26, "motorway_mountains"); break; } } }
    g_noir = nr; cfg.timeMode = 0;
    // then the drive: to a corner far off the other motorway, by the quickest way
    double tx = ap.x + 5200, tz = ap.z + 5200; NodeId b; if (!nearestNode(tx, tz, b)) return; std::unordered_map<u64, Visit> vis; search(a, 90000, vis, 0, &b, 60000, true); if (!vis.count(nkey(b))) { LOG("motorway test: NO ROUTE"); return; }
    std::vector<GEdge> es; edgesTo(vis, nkey(b), es); Path P; std::vector<float> lim; edgesToPath(es, P, &lim); double by[8] = {}; for (const GEdge& e : es) by[e.kind] += e.len; LOG("motorway drive: %.1f km, %.1f on motorways, %.1f on slip roads, %d pieces", P.length() / 1000, by[RD_MOTORWAY] / 1000, by[RD_SLIP] / 1000, (int)es.size());
    DP q0 = P.p[0], q1 = P.p[2]; beginLoad(q0.x, q0.z, yawOf(V((float)(q1.x - q0.x), 0, (float)(q1.z - q0.z))), ST_DRIVE, q0.y); pumpWorld(q0.x, q0.z, 40); for (int i = 0; i < 300 && g_state == ST_LOADING; i++) runFrames(1, 1.0f / 60);
    Driver me = { 0, 0.85f, 0, 25, 0, 0 }; float off = 0, offY = 0, stuck = 0, top = 0; int resets = 0, last = -1, carsUp = 0; double wx = 0, wz = 0; bool did[4] = {}; int f = 0;
    for (; f < 60 * 600 && me.idx < (int)P.p.size() - 4; f++) {
        pumpMsgs(); memset(g_key, 0, sizeof g_key); memset(g_hit, 0, sizeof g_hit); g_pad.ok = true; g_pad.btn = g_pad.prev = 0; float hereLim = lim[me.idx], ahead = lim[tmin((int)lim.size() - 1, me.idx + 14)]; me.limit = tmin(hereLim, ahead); me.lane = laneFor(hereLim);
        CarInput ai = drivePath(g_pc, me, P, g_ox, g_oz, false); g_pad.rt = ai.throttle; g_pad.lt = ai.brake; g_pad.lx = clampf(ai.steer, -1, 1); frame(1.0f / 60); if (f % 8 == 0) R.draw(F); g_heat.heat = 0; g_heat.pursuit = false;
        DP on = P.at(P.project(pWX(), pWZ(), me.idx)); float d = len2d((float)(on.x - pWX()), (float)(on.z - pWZ())), dy = g_pc.p.y - on.y; if (d > off) { off = d; wx = pWX(); wz = pWZ(); } offY = tmax(offY, fabsf(dy)); top = tmax(top, g_pc.speed());
        if (g_pc.speed() < 1) stuck += 1.0f / 60; else stuck = 0; if (stuck > 5) { stuck = 0; resets++;
            if (resets == 1) { R.draw(F); shot("drive_stuck"); for (Agent& g : g_ag) { vec3 e = g.car.p - g_pc.p; if (len(e) < 40) LOG("    a car %.1f, %.1f, %.1f away, role %d, %.1f m/s, stuck %.1f", e.x, e.y, e.z, g.role, g.car.speed(), g.stuckT); }
                if (const ChunkData* cd = WLD.fineAt(pWX(), pWZ())) { float lx = (float)(pWX() - cd->cx * (double)CHUNK), lz = (float)(pWZ() - cd->cz * (double)CHUNK); for (const Circ& c : cd->circs) if (len2d(c.x - lx, c.z - lz) < 6) LOG("    a post at %.1f, %.1f radius %.2f top %.1f", c.x - lx, c.z - lz, c.r, c.y1); for (const Wall& w : cd->walls) if (len2d((w.ax + w.bx) * 0.5f - lx, (w.az + w.bz) * 0.5f - lz) < 9) LOG("    a barrier %.1f, %.1f to %.1f, %.1f at %.1f", w.ax - lx, w.az - lz, w.bx - lx, w.bz - lz, w.y);
                    for (const Box2& b : cd->boxes) if (len2d((b.x0 + b.x1) * 0.5f - lx, (b.z0 + b.z1) * 0.5f - lz) < 40) LOG("    a building at %.1f, %.1f, top %.1f", (b.x0 + b.x1) * 0.5f - lx, (b.z0 + b.z1) * 0.5f - lz, b.y1); } }
            LOG("  stuck at %.0f, %.0f, y %.1f (route %.1f), piece kind limit %.0f: reset", pWX(), pWZ(), g_pc.p.y, on.y, hereLim); resetPlayer(0); }
        int kind = hereLim > 30 ? 1 : hereLim == 17 ? 2 : 0; if (kind == 2 && !did[0] && last == 0 && me.idx > 6) { did[0] = true; } if (did[0] && !did[1] && kind == 2 && P.p[me.idx].y - roadY(P.p[me.idx].x, P.p[me.idx].z) > 4) { did[1] = true; R.draw(F); shot("drive_slip"); } if (kind == 1 && !did[2] && g_pc.speed() > 28) { did[2] = true; R.draw(F); shot("drive_motorway"); } if (did[2] && !did[3] && kind == 2) { did[3] = true; R.draw(F); shot("drive_junction"); }
        if (kind == 1 && f % 60 == 0) for (Agent& g : g_ag) if (g.role == ROLE_TRAFFIC && fabsf(g.car.p.y - g_pc.p.y) < 4 && !g.lim.empty() && g.lim[tmin((int)g.lim.size() - 1, g.drv.idx)] > 30) carsUp++;
        last = kind;
    }
    g_pad.ok = false; g_pad.lx = g_pad.rt = g_pad.lt = 0;
    LOG("motorway drive: %s after %.0f s, top %.0f km/h, worst %.1f m off the line (at %.0f, %.0f), %.1f m off its height, %d resets, %d motorway cars seen", me.idx >= (int)P.p.size() - 4 ? "arrived" : "DID NOT ARRIVE", f / 60.0f, top * 3.6f, off, wx, wz, offY, resets, carsUp);
}
// the working fleet on autopilot through town and out of it, with photographs from the driver's side
static void fleetTest() {
    bool nr = g_noir; g_noir = false; cfg.timeMode = 1; GraphCache gc; double hx, hz; float hy; townCentre(hx, hz, hy);
    static const int WHO[] = { 8, 16, 15, 14 }; static const char* NM[] = { "bike", "semi", "fire", "bus" };
    for (int q = 0; q < 4; q++) {
        int id = WHO[q]; NodeId n; if (!nearestNode(hx, hz, n)) return; std::vector<GEdge> es; NodeId e, ep; srand(7 + q); walkEdges(n, n, false, 26, es, e, ep, bigFor(id)); Path P; std::vector<float> lim; edgesToPath(es, P, &lim); if (P.p.size() < 20) { LOG("fleet test: NO ROUTE for %s", CARS[id].name); continue; }
        SV.car = id; float s0 = tailOf(id) + 4; DP q0 = P.at(s0), q1 = P.at(s0 + 3); float yw = yawOf(V((float)(q1.x - q0.x), 0, (float)(q1.z - q0.z))); beginLoad(q0.x, q0.z, yw, ST_DRIVE, q0.y); pumpWorld(q0.x, q0.z, 40); for (int i = 0; i < 300 && g_state == ST_LOADING; i++) runFrames(1, 1.0f / 60); setPlayerCar(); placeCar(g_pc, q0.x, q0.z, yw, q0.y);
        Driver me = { 0, 0.8f, 0, 13, 0, 0 }; me.idx = P.nearest(q0.x, q0.z, 0, (int)P.p.size()); float lean = 0, fold = 0, stuck = 0, off = 0, top = 0, d0 = P.s[me.idx]; int resets = 0, resetsBad = 0; int shots = 0; std::string mix; int seen[NCARS] = {}; size_t most = 0; bool bad = false; if (hasSiren(id)) g_siren = true;
        int f = 0; for (; f < 60 * 45 && me.idx < (int)P.p.size() - 6; f++) {
            pumpMsgs(); memset(g_key, 0, sizeof g_key); memset(g_hit, 0, sizeof g_hit); g_pad.ok = true; g_pad.btn = g_pad.prev = 0; float l = lim[me.idx]; me.lane = laneFor(l); me.limit = l * 0.9f;
            CarInput ai = drivePath(g_pc, me, P, g_ox, g_oz, false); g_pad.rt = ai.throttle; g_pad.lt = ai.brake; g_pad.lx = clampf(ai.steer, -1, 1); frame(1.0f / 60); if (f % 6 == 0) R.draw(F); g_heat.heat = 0; g_heat.pursuit = false; most = tmax(most, F.dyn.size());
            float lf = fabsf(g_pc.rollA), fo = g_pc.st.trL > 0 ? fabsf(wrapAngle(g_pc.trYaw - g_pc.yaw)) : 0; lean = tmax(lean, lf); fold = tmax(fold, fo); top = tmax(top, g_pc.speed()); if (!(g_pc.p.x == g_pc.p.x) || !(g_pc.trYaw == g_pc.trYaw)) bad = true;
            DP on = P.at(P.project(pWX(), pWZ(), me.idx)); off = tmax(off, len2d((float)(on.x - pWX()), (float)(on.z - pWZ()))); if (g_pc.speed() < 1) stuck += 1.0f / 60; else stuck = 0;
            if (stuck > 6) { stuck = 0; resets++; LOG("  %s stuck at %.0f, %.0f: reset", NM[q], pWX(), pWZ()); resetPlayer(0); }
            if (f % 30 == 0) for (const Agent& a : g_ag) if (a.role == ROLE_TRAFFIC) seen[a.car.id]++;
            if (shots == 0 && f > 200) { shots = 1; char b[32]; snprintf(b, sizeof b, "fleet_%s", NM[q]); R.draw(F); shot(b); }
            if (shots == 1 && (id == 8 ? lf > 0.35f : fo > 0.45f || (id != 16 && f > 700))) { shots = 2; char b[32]; g_showroom.on = true; g_showroom.ang = yawOf(g_pc.fwd()) + 0.7f; g_showroom.d = tailOf(id) + noseOf(id) + 3; g_showroom.h = 2 + tailOf(id) * 0.3f; runFrames(1, 1.0f / 600); snprintf(b, sizeof b, "fleet_%s_turn", NM[q]); shot(b); g_showroom.ang -= 1.5f; g_showroom.d *= 0.7f; g_showroom.h *= 1.6f; runFrames(1, 1.0f / 600); snprintf(b, sizeof b, "fleet_%s_turn2", NM[q]); shot(b); g_showroom.on = false; } }
        g_pad.ok = false; g_pad.lx = g_pad.rt = g_pad.lt = 0; (void)resetsBad; for (int i = NRACE; i < NCARS; i++) if (seen[i]) { mix += " "; mix += CARS[i].name; mix += ","; }
        LOG("fleet drive: %-12s %.0f m in %.0f s, top %.0f km/h, worst %.1f m off line, max lean %.0f deg, max fold %.0f deg, %d resets%s, most verts %d. met:%s", CARS[id].name, P.s[me.idx] - d0, f / 60.0f, top * 3.6f, off, lean / DEGR, fold / DEGR, resets, bad ? " PROBLEM: NOT A NUMBER" : "", (int)most, mix.c_str());
    }
    SV.car = 0; setPlayerCar(); g_noir = nr; cfg.timeMode = 0;
    // weight: every vehicle rams a parked sedan at 15 m/s on open ground
    World empty; Tune t; memset(&t, 0, sizeof t); for (int id : { 0, 8, 12, 16 }) { Car a, b; a.init(id, t, CARS[id].paint); b.init(1, t, CARS[1].paint); GroundHit g; groundAt(empty, 0, 0, g); a.reset(V(0, g.h + a.st.cgH, 0), 0); b.reset(V(0, g.h + b.st.cgH, -noseOf(id) - 4), 0); a.v = V(0, 0, -15); float w = 0; CarInput in = { 0, 0, 0, 0, false };
        for (int s = 0; s < 120; s++) { carStep(a, in, empty, 0, 0, 1.0f / 120); carStep(b, in, empty, 0, 0, 1.0f / 120); w = tmax(w, collideCars(a, b)); } LOG("ram: %-14s hits a parked sedan at %.0f m/s: it keeps %.0f, the sedan leaves at %.0f; shares of the damage %.2f and %.2f", CARS[id].name, w, a.speed(), b.speed(), crashShare(a, b), crashShare(b, a)); }
}
// a chase, with the player on autopilot: how fast the police go, how close they stay, how often they hit things, and whether
// they stop you, give up when they can't see you, and keep to the limit when nothing's wrong
static void policeTest() {
    bool nr = g_noir; g_noir = false; cfg.timeMode = 1; g_tod = 13; int cops0 = cfg.cops; cfg.cops = 1; GraphCache gc; double hx, hz; float hy; townCentre(hx, hz, hy); NodeId n; if (!nearestNode(hx, hz, n)) return; settingChange(0, 1);
    for (int run = 0; run < 3; run++) {
        int stars = 1 + run * 2; std::vector<GEdge> es; NodeId e, ep; srand(40 + run); walkEdges(n, n, false, 40, es, e, ep, 0.1f); Path P; std::vector<float> lim; edgesToPath(es, P, &lim); if (P.p.size() < 60) { LOG("police test: NO ROUTE"); continue; }
        DP q0 = P.at(4), q1 = P.at(7); float yw = yawOf(V((float)(q1.x - q0.x), 0, (float)(q1.z - q0.z))); beginLoad(q0.x, q0.z, yw, ST_DRIVE, q0.y); pumpWorld(q0.x, q0.z, 40); for (int i = 0; i < 300 && g_state == ST_LOADING; i++) runFrames(1, 1.0f / 60); setPlayerCar(); placeCar(g_pc, q0.x, q0.z, yw, q0.y); stopPursuit(); g_heat.freezeT = 0;
        Driver me = { 0, 0.85f, 0, 13, 0, 0 }; float top = 0, patrol = 0, sumD = 0, hp = 0, near_ = 0, wedged = 0; int nD = 0, wrecks = 0, f = 0, busts = SV.busts, most = 0; bool snap = false;
        auto drive = [&](float over) { pumpMsgs(); memset(g_key, 0, sizeof g_key); memset(g_hit, 0, sizeof g_hit); g_pad.ok = true; g_pad.btn = g_pad.prev = 0; float l = lim[me.idx]; me.lane = laneFor(l); me.limit = l * over; CarInput ai = drivePath(g_pc, me, P, g_ox, g_oz, false); if (over <= 0) { ai.throttle = 0; ai.brake = g_pc.speed() > 1 ? 1.0f : 0.0f; } g_pad.rt = ai.throttle; g_pad.lt = ai.brake; g_pad.lx = ai.steer; frame(1.0f / 60); g_pc.hp = 100; if (f % 6 == 0) R.draw(F); f++; };
        for (int i = 0; i < 60 * 12; i++) { drive(0.9f); g_heat.heat = 0; g_heat.pursuit = false; for (const Agent& a : g_ag) if (a.role == ROLE_COP) patrol = tmax(patrol, a.car.speed()); }
        g_heat.heat = stars + 0.1f; g_heat.pursuit = true; g_lastSeen.x = pWX(); g_lastSeen.z = pWZ(); int cam = g_cam.mode;
        for (int i = 0; i < 60 * 45 && me.idx < (int)P.p.size() - 20 && g_heat.pursuit; i++) { drive(1.35f); g_heat.heat = stars + 0.1f; if (i < 60 * 12) g_heat.lostT = 0; int live = 0; for (const Agent& a : g_ag) if (a.role == ROLE_COP) { if (!copLive(a)) continue; live++; top = tmax(top, a.car.speed()); hp += 100 - a.car.hp; if (a.stuckT > 4) wedged += 1.0f / 60; } most = tmax(most, live); if (g_nearCop && i > 60 * 12) { sumD += g_nearCopD; nD++; if (g_nearCopD < 40) near_ += 1; }
            if (!snap && i > 60 * 15 && g_nearCopD < 22) { snap = true; R.draw(F); vec3 b = (g_pc.p + g_nearCop->car.p) * 0.5f; g_showroom.on = g_showroom.at = true; g_showroom.x = wX(b.x); g_showroom.y = b.y; g_showroom.z = wZ(b.z); g_showroom.ang = yawOf(g_pc.p - g_nearCop->car.p) + PI - 0.5f; g_showroom.d = 10 + g_nearCopD * 0.5f; g_showroom.h = 5; runFrames(1, 1.0f / 600); char nm[32]; snprintf(nm, sizeof nm, "police_chase_%d", stars); shot(nm); g_showroom.on = g_showroom.at = false; } }
        for (const Agent& a : g_ag) if (a.role == ROLE_COP && !copLive(a)) wrecks++; float tD = f / 60.0f; bool still = g_heat.pursuit; int fb = 0; for (; fb < 60 * 25 && g_heat.pursuit; fb++) { drive(0); if (fb == 60 * 5) { g_showroom.on = true; g_showroom.ang = 0.7f; g_showroom.d = 13; g_showroom.h = 9; runFrames(1, 1.0f / 600); char nm[32]; snprintf(nm, sizeof nm, "police_stop_%d", stars); shot(nm); g_showroom.on = false; } }
        LOG("police test, %d stars: patrols up to %.0f km/h, chasing up to %.0f km/h (allowed %.0f). %.0f s of driving, up to %d cars, nearest %.0f m on average and within 40 m %.0f%% of the time, %d wrecks, %.1f s wedged. %s; then stopped: %s after %.1f s", stars, patrol * 3.6f, top * 3.6f, (27 + 3.5f * stars) * 3.6f, tD, most, nD ? sumD / nD : 0, nD ? near_ * 100 / nD : 0, wrecks, wedged, still ? "still on you" : "lost you", SV.busts > busts ? "busted" : g_heat.pursuit ? "NOT CAUGHT" : "over", fb / 60.0f);
        // and out of sight: they look round, then give up
        beginLoad(q0.x, q0.z, yw, ST_DRIVE, q0.y); pumpWorld(q0.x, q0.z, 40); for (int i = 0; i < 300 && g_state == ST_LOADING; i++) runFrames(1, 1.0f / 60); g_cam.mode = cam; }
    g_pad.ok = false; g_pad.lx = g_pad.rt = g_pad.lt = 0; stopPursuit(); settingChange(0, 1); cfg.cops = cops0; g_noir = nr; cfg.timeMode = 0;
}
#include "roadtest.h"
#include "lifetest.h"
static char g_part[24];   // which part of the self test to run (--shots=name): build.bat runs them side by side. Empty: all of it
static bool part(const char* n) { return !g_part[0] || !strcmp(g_part, n); }
static void runShots() {
    LOG("== CARLAND self test: %s ==", g_part[0] ? g_part : "everything"); g_shots = true; cfg.traffic = 1; cfg.timeMode = 0; cfg.weather = 1; g_noCond = true;   /* dry roads and cars that stay new, but for the life part */
    if (part("roads")) runRoadChecks();
    // 0) new worlds: grow a few random ones from the title the way NEW WORLD does, and drive off in each
    if (part("worlds")) { newWorld(4242); beginLoad(SV.px, SV.pz, SV.yaw, ST_TITLE); for (int f = 0; f < 60 * 40 && g_state == ST_LOADING; f++) runFrames(1, 1.0f / 60);   /* boot to the title like the game does */
      u32 seeds[] = { 7, 131071, 999983, 524287, 31337, 271828, 161803, 86753 };
      for (u32 sd : seeds) { g_state = ST_TITLE; g_stT = 0; runFrames(45, 1.0f / 60);   /* sit on the title over the last world while it streams, like the real menu */
          LOG("new world test: seed %u", sd); startNewWorld(sd); R.draw(F);   /* the button fires mid-frame: this frame still gets drawn */
          int f = 0; for (; f < 60 * 40 && g_state == ST_LOADING; f++) runFrames(1, 1.0f / 60);
          g_key['W'] = true; runFrames(180, 1.0f / 60); g_key['W'] = false;
          LOG("   loaded in %d frames, state %d, %d agents, at %.0f %.0f", f, (int)g_state, (int)g_ag.size(), pWX(), pWZ()); }
      g_state = ST_TITLE; }
    newWorld(4242);
    // 1) physics: a drag run and a stop on an empty world (the ground there is just the road height field)
    if (part("motorway")) motorwayTest(); if (part("fleet")) fleetTest(); if (part("police")) policeTest();
    if (part("worlds")) { World empty; Car c; Tune t; memset(&t, 0, sizeof t);
        for (int id = 0; id < NCARS; id++) { c.init(id, t, CARS[id].paint); GroundHit g; groundAt(empty, 0, 0, g); c.reset(V(0, g.h + c.st.cgH + 0.1f, 0), 0); settleCar(c); float t100 = -1, top = 0; CarInput in = { 0, 1, 0, 0, false };
            for (int s = 0; s < 120 * 40; s++) { carStep(c, in, empty, 0, 0, 1.0f / 120); float v = c.speed() * 3.6f; if (t100 < 0 && v >= 100) t100 = s / 120.0f; top = tmax(top, v); }
            CarInput br = { 0, 0, 1, 0, false }; float v0 = c.speed(); int s2 = 0; for (; s2 < 120 * 20 && c.speed() > 1; s2++) carStep(c, br, empty, 0, 0, 1.0f / 120);
            LOG("car %-13s PI %3d %s  0-100 %.2fs  top(40s) %.0f km/h (spec %.0f)  stop from %.0f in %.1fs  upright %d", CARS[id].name, perfIndex(id, t), piClass(perfIndex(id, t)), t100, top, CARS[id].topKmh, v0 * 3.6f, s2 / 120.0f, c.up().y > 0.8f ? 1 : 0);
            // a handbrake drift: get to ~80 km/h, yank it with the wheel turned, then hold the slide on throttle
            c.reset(V(0, g.h + c.st.cgH + 0.05f, 0), 0); float maxB = 0; int drT = 0; for (int s = 0; s < 120 * 12 && c.speed() < 22; s++) carStep(c, in, empty, 0, 0, 1.0f / 120);
            CarInput yank = { -1, 0.6f, 0, 1, false }, hold = { -0.4f, 1, 0, 0, false };
            for (int s = 0; s < 120 * 3; s++) { carStep(c, s < 60 ? yank : hold, empty, 0, 0, 1.0f / 120); maxB = tmax(maxB, fabsf(c.beta)); if (c.drifting) drT++; }
            LOG("   drift: max slip %.0f deg, drifting %.1fs of 3, speed after %.0f km/h, upright %d", maxB / DEGR, drT / 120.0f, c.speed() * 3.6f, c.up().y > 0.8f ? 1 : 0); } }
    // 2) races: generate a few and check they hold together
    if (part("worlds")) { GraphCache gc; int ok = 0, tried = 0; for (int j = -3; j <= 3; j++) for (int i = -3; i <= 3; i++) { Poi p; if (!poiAt(i, j, p) || p.type != POI_RACE) continue; tried++; RaceDef rd; DWORD t0 = GetTickCount(); g_tdbg.has = false; bool b = buildRace(p, rd); if (b) ok++;
        if (g_tdbg.has && b && rd.kind == RK_CIRCUIT) { const TrackEval& ev = g_tdbg.best; LOG("   circuit gen: %d loops %d valid, score %.2f, %d corners (%dL %dR), longest straight %.0f m, hairpins %d, scores c%.2f s%.2f st%.2f lr%.2f r%.2f f%.2f",
            g_tdbg.tried, g_tdbg.valid, ev.score, ev.corners, ev.lefts, ev.rights, ev.longest, ev.hairpins, ev.sCorner, ev.sShape, ev.sStraight, ev.sLR, ev.sRadius, ev.sFlow); }
        if (rd.kind == RK_CIRCUIT) { std::string w; for (auto& kv : g_tdbg.why) { char b[48]; snprintf(b, sizeof b, " %s x%d", kv.first.c_str(), kv.second); w += b; } LOG("   rejected:%s", w.c_str()); }
        LOG("race at cell %d,%d: %s %s len %.0f laps %d reward %d par %.0fs opp %d (%ums)", i, j, b ? rd.name : "FAILED", RACE_KIND[p.raceKind], b ? rd.len : 0.0, b ? rd.laps : 0, b ? rd.reward : 0, b ? rd.par : 0.0f, b ? rd.nopp : 0, GetTickCount() - t0); }
      LOG("races built %d of %d", ok, tried); }
    // 3) the title over the home town
    double hx, hz; float hy; { GraphCache gc; townCentre(hx, hz, hy); }
    if (part("lands") || part("police")) { bool nr = g_noir; g_noir = false; cfg.timeMode = 1; g_tod = 10; double ex, ez; float ey; homeSpawn(ex, ez, ey); beginLoad(ex, ez, ey, ST_DRIVE); pumpWorld(ex, ez, 40); for (int i = 0; i < 300 && g_state == ST_LOADING; i++) runFrames(1, 1.0f / 60); runFrames(420, 1.0f / 60); shot("exurb_start"); settingChange(0, 1); g_showroom.on = true; g_showroom.ang = 0.6f; g_showroom.d = 190; g_showroom.h = 130; g_stT = 1; runFrames(3, 1.0f / 60); shot("air_exurb");
        { Tune t; memset(&t, 0, sizeof t); t.up[UP_TIRES] = 1; int keep = g_pmodel; g_ag.clear(); g_pmodel = modelFor(1, COP_PAINT, t); for (int k = 0; k < 3; k++) { g_showroom.ang = yawOf(g_pc.fwd()) + (k == 0 ? PI + 0.6f : k == 1 ? PI * 0.5f : 0.6f); g_showroom.d = 5.2f; g_showroom.h = 1.7f; runFrames(2, 1.0f / 60); char nm[32]; snprintf(nm, sizeof nm, "police_car_%d", k); shot(nm); } g_pmodel = keep; }
        g_showroom.on = false; settingChange(0, 1); runFrames(2, 1.0f / 60); g_noir = nr; cfg.timeMode = 0; }
    if (part("lands")) { beginLoad(hx, hz, hy, ST_TITLE); pumpWorld(hx, hz, 40); g_tod = 10.5f; runFrames(30, 1.0f / 60); g_stT = 1; runFrames(2, 1.0f / 60); shot("title"); g_settings = true; runFrames(2, 1.0f / 60); shot("title_settings"); g_settings = false;
    // 4) driving in every kind of land, at different times of day
    struct B { int kind; const char* name; float tod; }; B bs[] = { {0, "city_noon", 12.5f}, {1, "suburbs_morning", 8.5f}, {2, "desert_afternoon", 15.5f}, {3, "mountains_day", 11.0f}, {4, "forest_evening", 17.6f}, {5, "farmland_day", 13.0f}, {6, "coast_sunset", 18.3f}, {0, "city_night", 22.5f} };
    for (const B& b : bs) { double x, z; if (!findBiome(b.kind, x, z)) { LOG("no %s found", b.name); continue; } LOG("%s at %.0f %.0f: %s", b.name, x, z, regionName(x, z).c_str()); driveTo(x, z, b.tod, 90); shot(b.name);
        if (b.kind == 0) { char nm[64]; snprintf(nm, sizeof nm, "%s_pixel", b.name); cfg.light = 1; runFrames(2, 1.0f / 60); shot(nm); cfg.light = 0; runFrames(2, 1.0f / 60); }   /* the same view lit per pixel, to compare */
        { char nm[64]; snprintf(nm, sizeof nm, "%s_normal", b.name); settingChange(0, 1); runFrames(4, 1.0f / 60); shot(nm); bool full = R.W == R.OW && R.H == R.OH && F.normal > 0.5f; settingChange(0, 1); runFrames(4, 1.0f / 60); LOG("  graphics: normal %s, back to retro at %d lines%s", full ? "full size" : "NOT full size", R.H, full && R.H < R.OH ? "" : " PROBLEM"); }
        LOG("  agents %d, chunks %d, meshes drawn %d", (int)g_ag.size(), (int)WLD.chunks.size(), (int)F.meshes.size()); }
    // 5) traffic and an autopilot drive through the home town
    driveTo(hx, hz, 9.0f, 30);
    { int stuck = 0; float dmax = 0; for (int i = 0; i < 60 * 25; i++) { pumpMsgs(); frame(1.0f / 60); if (i % 4 == 0) R.draw(F); } for (Agent& a : g_ag) { if (a.stuckT > 4) stuck++; dmax = tmax(dmax, len(a.car.p - g_pc.p)); } LOG("traffic after 25s: %d cars, %d stuck, farthest %.0f m", (int)g_ag.size(), stuck, dmax); }
    shot("traffic"); }
    // 5b) stunt ramps: find one of each kind near home, line up 45 m back and hit it flat out
    if (part("stunts")) { int want[4] = { RP_KICKER, RP_CURL, RP_TWIST_L, RP_TABLE }; int total = 0, scanned = 0; double fx = 0, fz = 0; findBiome(5, fx, fz); int fcx = (int)floor(fx / CHUNK), fcz = (int)floor(fz / CHUNK);
      for (int wk = 0; wk < 4; wk++) {
        bool got = false; int gcx = 0, gcz = 0; Ramp gr = {};
        double dsx = 0, dsz = 0; findBiome(2, dsx, dsz); int ccx[2] = { fcx, (int)floor(dsx / CHUNK) }, ccz[2] = { fcz, (int)floor(dsz / CHUNK) };
        for (int area = 0; area < 2 && !got; area++)
        for (int cz = ccz[area] - 12; cz <= ccz[area] + 12 && !got; cz++) for (int cx = ccx[area] - 12; cx <= ccx[area] + 12 && !got; cx++) { if (wk == 0) scanned++; ChunkData cd; cd.cx = cx; cd.cz = cz; cd.lod = 0; cd.gen = 0; buildChunk(cd); total += (int)cd.ramps.size();
            for (const Ramp& r : cd.ramps) if (r.kind == want[wk] || (want[wk] == RP_TWIST_L && r.kind == RP_TWIST_R)) { got = true; gcx = cx; gcz = cz; gr = r; break; } }
        if (!got) { LOG("ramp test: no %s found", RAMP_NAME[want[wk]]); continue; }
        double sx = gcx * (double)CHUNK + gr.x - gr.dx * 32, sz = gcz * (double)CHUNK + gr.z - gr.dz * 32; float yaw = yawOf(V(gr.dx, 0, gr.dz));
        beginLoad(sx, sz, yaw, ST_DRIVE); pumpWorld(sx, sz, 40); for (int i = 0; i < 200 && g_state == ST_LOADING; i++) runFrames(1, 1.0f / 60);
        g_pc.v = g_pc.fwd() * 25; g_key['W'] = true; float maxAir = 0; bool shotDone = false, wrecked = false; float maxSpin = 0; char lastChain[32] = "";
        for (int i = 0; i < 60 * 6; i++) { pumpMsgs(); memset(g_hit, 0, sizeof g_hit); frame(1.0f / 60); if (i % 3 == 0 || (!shotDone && g_pc.airT > 0.45f)) R.draw(F);
            if (wk == 0 && i == 24) shot("ramp_lane");
            maxAir = tmax(maxAir, g_pc.airT); maxSpin = tmax(maxSpin, len(g_pc.w)); if (g_wreckT > 0) wrecked = true; if (strstr(g_chain.last, "FLIP")) snprintf(lastChain, sizeof lastChain, "%s", g_chain.last);
            if (!shotDone && g_pc.airT > 0.45f) { shotDone = true; char nm[32]; snprintf(nm, sizeof nm, "ramp_%s", RAMP_NAME[gr.kind]); for (char* p = nm; *p; p++) *p = *p == ' ' ? '_' : (char)tolower(*p); shot(nm); } }
        g_key['W'] = false;
        LOG("ramp %-9s at chunk %d,%d: max air %.2fs, max spin %.1f rad/s, takeoff spin pitch %.1f yaw %.1f roll %.1f, landing upright %.2f, %s, %s", RAMP_NAME[gr.kind], gcx, gcz, maxAir, maxSpin,
            g_pc.dbgTakeoffW.x, g_pc.dbgTakeoffW.y, g_pc.dbgTakeoffW.z, g_pc.dbgLandDot, lastChain[0] ? lastChain : "no flip", wrecked ? "WRECKED" : "landed or rode it");
        if (wk == 0) {   // and once down the line of cones beside it
            float t = gr.wid * 0.5f + RAMP_TAPER + 0.7f; double cx2 = sx + gr.dz * t, cz2 = sz - gr.dx * t;
            beginLoad(cx2, cz2, yaw, ST_DRIVE); pumpWorld(cx2, cz2, 40); for (int i = 0; i < 200 && g_state == ST_LOADING; i++) runFrames(1, 1.0f / 60);
            g_pc.v = g_pc.fwd() * 18; g_key['W'] = true; for (int i = 0; i < 60 * 2; i++) { pumpMsgs(); memset(g_hit, 0, sizeof g_hit); frame(1.0f / 60); R.draw(F); if (i == 70) shot("cones"); } g_key['W'] = false;
            LOG("cone run: %d props knocked, chain %s %.0f", (int)g_pdyn.size(), g_chain.last, g_chain.pts);
        }
      }
      LOG("ramps seen while searching: %d (first search covered %d chunks of farmland)", total, scanned);
      // a handbrake drift on the spot, to see the skid marks, the camera swing and the exit boost
      resetPlayer(0); for (int i = 0; i < 30; i++) runFrames(1, 1.0f / 60); int boosts = 0; float maxN = g_pc.nitro; g_pc.nitro = 0; g_tyrePuffs = 0; int launch = 0; bool tarmac = g_pc.onRoad;
      for (int i = 0; i < 60 * 6; i++) { if (i == 150) launch = g_tyrePuffs; pumpMsgs(); memset(g_hit, 0, sizeof g_hit); g_key['W'] = true; g_key[VK_SPACE] = i > 150 && i < 175; g_key['A'] = i > 150 && i < 250; frame(1.0f / 60); R.draw(F);
          if (g_pc.boostT > 0.3f) boosts++; if (i == 230) shot("drift"); }
      LOG("tyre smoke: %d puffs flooring it from a stop (on the road: %d), %d in the drift after it%s", launch, tarmac, g_tyrePuffs - launch, tarmac && launch ? " PROBLEM" : "");
      memset(g_key, 0, sizeof g_key); LOG("drift test: nitro refilled to %.2f of %.1f (was %.1f), boost frames %d, skid quads %d, props knocked so far %d", g_pc.nitro, g_pc.st.nitroCap, maxN, boosts, (int)g_skids.size(), (int)g_pdyn.size()); }
    // 6) a race, with the player's car on autopilot
    if (part("race")) { GraphCache* gc = new GraphCache(); Poi rp; bool have = false; for (int r2 = 0; r2 < 6 && !have; r2++) for (int j = -r2; j <= r2 && !have; j++) for (int i = -r2; i <= r2 && !have; i++) { Poi p; if (poiAt(i, j, p) && p.type == POI_RACE && p.raceKind != RK_BLITZ) { rp = p; have = true; } } delete gc;
      if (have && buildRace(rp, g_card)) {
        beginLoad(rp.x, rp.z, 0, ST_DRIVE); pumpWorld(rp.x, rp.z, 40); for (int i = 0; i < 200 && g_state == ST_LOADING; i++) runFrames(1, 1.0f / 60);
        GraphCache gc2; buildRace(rp, g_card); g_state = ST_CARD; g_stT = 1; runFrames(2, 1.0f / 60); shot("event_card");
        startRace(); g_stT = 1; Driver me = { 0, 0.9f, 0, 99, 0, 0 }; me.idx = g_race.pIdx; float tSim = 0; bool shotTaken = false;
        for (int i = 0; i < 60 * 330 && g_race.on && g_state == ST_DRIVE; i++) {
            pumpMsgs(); memset(g_key, 0, sizeof g_key); memset(g_hit, 0, sizeof g_hit); g_pad.ok = true; g_pad.btn = g_pad.prev = 0; g_pad.lx = g_pad.rt = g_pad.lt = 0;
            if (g_race.phase >= 1) { CarInput ai = drivePath(g_pc, me, g_race.d.path, g_ox, g_oz, g_race.d.loop); g_pad.rt = ai.throttle; g_pad.lt = ai.brake; g_pad.lx = clampf(ai.steer, -1, 1);
                static float stuck; if (g_pc.speed() < 1.5f) stuck += 1.0f / 60; else stuck = 0; if (stuck > 3) { stuck = 0; LOG("  autopilot stuck at idx %d: pressing R", g_race.pIdx); g_hit['R'] = true; } }
            frame(1.0f / 60); tSim += 1.0f / 60; if (i % 6 == 0) R.draw(F);
            if (i % (60 * 30) == 0) { float best = -1e9f; for (Agent& a : g_ag) if (a.role == ROLE_RACER) best = tmax(best, a.prog); LOG("  t %.0f: you %.0f (lap %d, idx %d, %.0f km/h, cp %d/%d)  leader %.0f", g_race.t, g_race.pProg, g_race.pLap, g_race.pIdx, g_pc.speed() * 3.6f, g_race.nextCp, (int)g_race.cps.size(), best); }
            if (!shotTaken && g_race.t > 20) { shotTaken = true; shot("race"); LOG("race at 20s: place %d progress %.0f of %.0f", g_race.place, g_race.pProg, g_race.total); }
        }
        g_pad.ok = false; g_pad.lx = g_pad.rt = g_pad.lt = 0;
        LOG("race ended after %.0fs sim: state %d, finished %d, place %d", tSim, g_state, (int)g_race.pFinished, g_resPlace);
        if (g_state == ST_RESULTS) { g_stT = 1; runFrames(3, 1.0f / 60); shot("results"); for (const ResRow& r : g_res) LOG("  %-12s fin %d time %.1f prog %.0f", r.name, (int)r.fin, r.time, r.prog); }
      } else LOG("no race found for the race test"); }
    // 6b) a free-route checkpoint race: the autopilot takes the suggested roads, the rivals their own
    if (part("checkpoints")) { Poi rp; bool have = false; { GraphCache gc; for (int r2 = 0; r2 < 8 && !have; r2++) for (int j = -r2; j <= r2 && !have; j++) for (int i = -r2; i <= r2 && !have; i++) { Poi p; if (poiAt(i, j, p) && p.type == POI_RACE && p.raceKind == RK_CHECKPOINT) { rp = p; have = true; } } }
      if (have) { GraphCache gc; have = buildRace(rp, g_card); }
      if (have) {
        beginLoad(rp.x, rp.z, 0, ST_DRIVE); pumpWorld(rp.x, rp.z, 40); for (int i = 0; i < 200 && g_state == ST_LOADING; i++) runFrames(1, 1.0f / 60);
        { GraphCache gc; buildRace(rp, g_card); } startRace(); g_stT = 1; Driver me = { 0, 0.9f, 0, 99, 0, 0 }; me.idx = 0; bool shotTaken = false; int lastCp = 0;
        LOG("checkpoint race: %s, %d checkpoints, %.0f m suggested, %d rivals", g_race.d.name, (int)g_race.d.cpts.size(), g_race.d.len, g_race.d.nopp);
        for (int i = 0; i < 60 * 300 && g_race.on && g_state == ST_DRIVE; i++) {
            pumpMsgs(); memset(g_key, 0, sizeof g_key); memset(g_hit, 0, sizeof g_hit); g_pad.ok = true; g_pad.btn = g_pad.prev = 0; g_pad.lx = g_pad.rt = g_pad.lt = 0;
            if (g_race.phase >= 1) { CarInput ai = drivePath(g_pc, me, g_race.d.path, g_ox, g_oz, false); g_pad.rt = ai.throttle; g_pad.lt = ai.brake; g_pad.lx = clampf(ai.steer, -1, 1); }
            frame(1.0f / 60); if (i % 6 == 0) R.draw(F);
            if (g_race.nextCp != lastCp) { lastCp = g_race.nextCp; LOG("  checkpoint %d at %.0fs, place %d", lastCp, g_race.t, g_race.place); }
            if (i % (60 * 20) == 0) { int cpBest = 0; for (Agent& a : g_ag) if (a.role == ROLE_RACER) cpBest = tmax(cpBest, a.cpN); LOG("  t %.0f: idx %d/%d (s %.0f), %.0f km/h, next cp %d dist %.0f, best rival cp %d", g_race.t, me.idx, (int)g_race.d.path.p.size(), g_race.d.path.s[me.idx], g_pc.speed() * 3.6f, g_race.nextCp,
                g_race.nextCp < (int)g_race.d.cpts.size() ? len2d((float)(g_race.d.cpts[g_race.nextCp].x - pWX()), (float)(g_race.d.cpts[g_race.nextCp].z - pWZ())) : 0.0f, cpBest); }
            if (!shotTaken && g_race.t > 12) { shotTaken = true; shot("checkpoint_race"); }
        }
        g_pad.ok = false; g_pad.lx = g_pad.rt = g_pad.lt = 0;
        LOG("checkpoint race ended: state %d, finished %d, place %d, rep %d", g_state, (int)g_race.pFinished, g_resPlace, SV.rep);
        if (g_state == ST_RESULTS) { g_stT = 1; runFrames(3, 1.0f / 60); shot("checkpoint_results"); }
      } else LOG("no checkpoint race found"); }
    // 7) map, garage
    if (part("map")) { driveTo(hx, hz, 9.0f, 10);
    endRace(); g_state = ST_DRIVE; revealAround(pWX(), pWZ(), 2600); pumpWorld(pWX(), pWZ(), 30); for (int i = 0; i < 300; i++) { WLD.update(pWX(), pWZ(), 64); pumpMsgs(); Sleep(10); if (WLD.pendingTile.empty()) break; }
    LOG("tiles %d explored %d known %d", (int)WLD.tiles.size(), (int)WLD.explored.size(), (int)g_known.size());
    setWaypoint(pWX() + 2500, pWZ() - 1800, "TEST WAYPOINT"); for (int i = 0; i < 400 && (g_gps.busy || g_gps.pts.empty()); i++) { Sleep(10); gpsUpdate(0.01f); } LOG("gps route: %d points", (int)g_gps.pts.size());
    openMap(); g_mapMpp = 4; g_stT = 1; runFrames(1, 1.0f / 60); g_toasts.clear(); runFrames(2, 1.0f / 60); shot("map");
    { GraphCache gc; bool done = false; for (int r = 0; r < 4 && !done; r++) for (int j = -r; j <= r && !done; j++) for (int i = -r; i <= r && !done; i++) { Poi p; if (!poiAt(i, j, p) || p.type != POI_RACE || p.raceKind != RK_CIRCUIT) continue;
          RaceDef rd; g_tdbg.has = false; if (!buildRace(p, rd) || !g_tdbg.has) continue; done = true; revealAround(g_tdbg.start.x, g_tdbg.start.z, 1200);
          for (int k = 0; k < 300; k++) { WLD.update(g_tdbg.start.x, g_tdbg.start.z, 64); pumpMsgs(); Sleep(10); if (WLD.pendingTile.empty()) break; }
          double x0 = 1e18, x1 = -1e18, z0 = 1e18, z1 = -1e18; for (const DP& q : g_tdbg.best.pts) { x0 = tmin(x0, q.x); x1 = tmax(x1, q.x); z0 = tmin(z0, q.z); z1 = tmax(z1, q.z); }
          g_tdbg.on = true; openMap(); g_mapX = (x0 + x1) / 2; g_mapZ = (z0 + z1) / 2; g_mapMpp = (float)tmax((x1 - x0) / 420.0, (z1 - z0) / 300.0) / S1; g_stT = 1; runFrames(3, 1.0f / 60); shot("track_debug"); g_tdbg.on = false; g_state = ST_DRIVE; } }
    // the whole region: the motorways, the towns and what's between them
    g_state = ST_DRIVE; clearWaypoint(); revealAround(0, 0, 5200); for (int k = 0; k < 6000 && !WLD.pendingTile.empty(); k++) { WLD.update(pWX(), pWZ(), 64); pumpMsgs(); Sleep(10); }
    openMap(); g_toasts.clear(); g_mapX = 1200; g_mapZ = 0; g_mapMpp = 8; g_stT = 1; runFrames(3, 1.0f / 60); shot("map_region"); g_mapX = 700; g_mapZ = 340; g_mapMpp = 1.6f; runFrames(3, 1.0f / 60); shot("map_cloverleaf"); g_state = ST_DRIVE; }
    if (part("garage")) { GraphCache gc; Poi gp; if (poiAt(0, 0, gp)) { beginLoad(gp.x, gp.z, 0, ST_DRIVE); pumpWorld(gp.x, gp.z, 30); for (int i = 0; i < 200 && g_state == ST_LOADING; i++) runFrames(1, 1.0f / 60); SV.money = 60000; openGarage(gp); g_gar.tab = 0; g_gar.sel[0] = 4; g_stT = 1; runFrames(20, 1.0f / 60); shot("garage");
        g_gar.sel[0] = 0; g_gar.ang = atan2f(-1.0f, -1.0f) + 0.75f; runFrames(20, 1.0f / 60); shot("garage_hatch"); g_gar.sel[0] = 7; g_gar.ang = atan2f(-1.0f, -1.0f) + 0.75f; runFrames(20, 1.0f / 60); shot("garage_super");
        g_gar.sel[0] = 2; g_gar.ang = atan2f(-1.0f, -1.0f) + 2.2f; runFrames(20, 1.0f / 60); shot("garage_pickup");
        for (int k : { 8, 15, 16 }) { g_gar.sel[0] = k; g_gar.ang = atan2f(-1.0f, -1.0f) + 0.75f; runFrames(60, 1.0f / 60); char nm[32]; snprintf(nm, sizeof nm, "garage_%d", k); shot(nm); }
        { int sc = SV.car; SV.cars[16].own = SV.cars[8].own = true; for (int k : { 16, 8 }) { SV.car = k; for (int u = 0; u < UP_COUNT; u++) SV.cars[k].t.up[u] = u == UP_WEIGHT ? 1 : 3; setPlayerCar(); g_gar.tab = 1; g_gar.dispId = -1; g_gar.sel[1] = 0; runFrames(90, 1.0f / 60); char nm[32]; snprintf(nm, sizeof nm, "upg_max_%d", k); shot(nm); memset(&SV.cars[k].t, 0, sizeof(Tune)); } SV.car = sc; setPlayerCar(); g_gar.tab = 0; g_gar.dispId = -1; }
        g_gar.sel[0] = 2;
        { bool nr = g_noir; int tm = cfg.timeMode; g_noir = false; cfg.timeMode = 1; g_lineup = 1; runFrames(10, 1.0f / 60); shot("lineup_side"); g_lineup = 2; runFrames(10, 1.0f / 60); shot("lineup_34");
          g_lineup = 3; runFrames(10, 1.0f / 60); shot("lineup_back"); g_lineup = 4; runFrames(10, 1.0f / 60); shot("lineup_fleet"); g_lineup = 5; runFrames(10, 1.0f / 60); shot("lineup_fleet_end"); g_lineup = 0; g_noir = nr; cfg.timeMode = tm; }
        // the upgrade previews, on a car that already has some
        SV.cars[4].own = true; SV.car = 4; for (int u = 0; u < UP_COUNT; u++) SV.cars[4].t.up[u] = u == UP_NITRO ? 1 : 2; setPlayerCar(); g_gar.tab = 1; g_gar.dispId = -1;
        static const char* PN[UP_COUNT] = { "upg_engine", "upg_tyres", "upg_weight", "upg_aero", "upg_nitro" };
        for (int u = 0; u < UP_COUNT; u++) { g_gar.sel[1] = u; runFrames(90, 1.0f / 60); shot(PN[u]); } } }
    // 6b) the cars, photographed
    if (part("garage")) { int saveCar = SV.car; Tune saveT = SV.cars[SV.car].t; float ang[3] = { 0.6f, 2.4f, -1.2f }; g_state = ST_DRIVE; g_paused = false; g_dbgOpen = false;
      for (int c = 0; c < NCARS; c++) { SV.car = c; setPlayerCar(); g_pc.v = V(0, 0, 0); runFrames(20, 1.0f / 60); g_showroom.on = true; float big = isSpecial(c) ? tmax(0.6f, (noseOf(c) + tailOf(c)) / 5.2f) : 1.0f; g_showroom.d = 6.2f * big; g_showroom.h = 1.1f + (big - 1) * 1.6f; bool nr = g_noir; int tm = cfg.timeMode; if (c >= NRACE) { g_noir = false; cfg.timeMode = 1; }
          struct Back { bool n; int t; ~Back() { g_noir = n; cfg.timeMode = t; } } back = { nr, tm };
          for (int a = 0; a < (c == 0 || c == 5 ? 3 : c >= NRACE ? 2 : 1); a++) { g_showroom.ang = yawOf(g_pc.fwd()) + (c >= NRACE && a ? -0.75f : ang[a]); runFrames(2, 1.0f / 60); char nm[32]; snprintf(nm, sizeof nm, "car_%d_%d", c, a); shot(nm); }
          g_showroom.on = false; }
      SV.car = saveCar; SV.cars[SV.car].t = saveT; setPlayerCar(); }
    // 6c) every car in daylight and normal graphics, from the front, the back, the side and close up, then across the street
    // and far off (the lighter models), and one with everything bolted on
    if (part("cars")) { bool nr = g_noir; g_noir = false; cfg.timeMode = 1; g_tod = 15; settingChange(0, 1); int saveCar = SV.car; Tune none, most; memset(&none, 0, sizeof none); for (int u = 0; u < UP_COUNT; u++) most.up[u] = 3; double ex, ez; float ey; homeSpawn(ex, ez, ey); beginLoad(ex, ez, ey, ST_DRIVE); pumpWorld(ex, ez, 40); for (int i = 0; i < 300 && g_state == ST_LOADING; i++) runFrames(1, 1.0f / 60); g_paused = g_dbgOpen = false;
      struct Shot { const char* nm; float ang, d, h; int tune; }; static const Shot SH[8] = { { "front", -PI / 2 + 0.62f, 5.6f, 1.25f, 0 }, { "back", PI / 2 + 0.62f, 5.6f, 1.5f, 0 }, { "side", 0, 6.2f, 0.6f, 0 }, { "close", -PI / 2 + 0.95f, 3.3f, 1.0f, 0 }, { "tuned", -PI / 2 + 0.62f, 5.6f, 2.0f, 1 }, { "tunedback", PI / 2 + 0.62f, 5.6f, 1.7f, 1 }, { "street", -PI / 2 + 0.7f, 18, 2, 0 }, { "far", -PI / 2 + 0.7f, 50, 3, 0 } };
      static const int IDS[11] = { 0, 1, 2, 3, 4, 5, 6, 7, 9, 1, 6 }; const int COLS = 6, TW = R.OW / 4, TH = R.OH / 4, ROWS = 11; std::vector<u8> sheet((size_t)(TW * COLS * 3 + 1) * (TH * ROWS), 0);
      for (int k = 0; k < 11; k++) { int id = IDS[k]; bool cop = k >= 9; SV.car = id; setPlayerCar(); g_pc.v = V(0, 0, 0); if (cop) g_pc.paint = COP_PAINT; runFrames(30, 1.0f / 60);
          for (int a = 0; a < (cop ? 2 : 8); a++) { const Shot& s = SH[a]; g_ag.clear(); Tune t = s.tune ? most : none; if (cop) t.up[UP_TIRES] = 1; if (s.tune) t.up[UP_TIRES] = 1 + id % 3; LARGE_INTEGER q0, q1, qf; QueryPerformanceFrequency(&qf); QueryPerformanceCounter(&q0); g_pmodel = modelFor(id, g_pc.paint, t); QueryPerformanceCounter(&q1);
              const CarModel& m = g_models[g_pmodel]; if (a == 0 || a == 4) { LOG("%s%s: %d, %d and %d triangles, wheels %d, %d and %d, built in %.1f ms", CARS[id].name, cop ? " (police)" : a ? " (tuned)" : "", (int)m.body.size() / 3, (int)m.lo[0].body.size() / 3, (int)m.lo[1].body.size() / 3, (int)m.wheel.size() / 3, (int)m.lo[0].wheel.size() / 3, (int)m.lo[1].wheel.size() / 3, (q1.QuadPart - q0.QuadPart) * 1000.0 / qf.QuadPart); if (m.headB == m.headA || m.tailB == m.tailA) LOG("%s has no %s lamps PROBLEM", CARS[id].name, m.headB == m.headA ? "head" : "tail"); }
              g_showroom.on = true; g_showroom.ang = yawOf(g_pc.fwd()) + s.ang; g_showroom.d = s.d; g_showroom.h = s.h; g_stT = 1; runFrames(2, 1.0f / 60); char nm[40]; snprintf(nm, sizeof nm, "cars_%s%d_%s", cop ? "cop" : "", id, s.nm); if (a != 2 && a != 7) shot(nm); else R.draw(F); if (a < COLS) R.pasteThumb(sheet, COLS, a, k); } g_showroom.on = false; }
      for (int id = 0; id < NCARS; id++) { if (!isSpecial(id)) continue; SV.car = id; setPlayerCar(); g_pc.v = V(0, 0, 0); runFrames(30, 1.0f / 60); g_ag.clear(); g_pmodel = modelFor(id, g_pc.paint, none); float big = tmax(0.6f, (noseOf(id) + tailOf(id)) / 5.2f);   /* and the working fleet, from the front and the back */
          for (int a = 0; a < 2; a++) { g_showroom.on = true; g_showroom.ang = yawOf(g_pc.fwd()) + SH[a].ang; g_showroom.d = 5.6f * big; g_showroom.h = 1.3f + (big - 1) * 1.4f; g_stT = 1; runFrames(2, 1.0f / 60); char nm[40]; snprintf(nm, sizeof nm, "cars_%d_%s", id, SH[a].nm); shot(nm); } g_showroom.on = false; }
      { char p[600]; snprintf(p, sizeof p, "%stest_results\\cars_sheet.png", g_dir); R.encodePng(p, TW * COLS, TH * ROWS, sheet); } SV.car = saveCar; setPlayerCar(); settingChange(0, 1); g_noir = nr; cfg.timeMode = 0; }
    // 7a) town hills: how steep the streets get
    if (part("town")) { GraphCache gc; float maxG = 0, hillG = 0, sumG = 0, lo = 1e9f, hi = -1e9f; int n = 0, steep = 0; double hx0 = 0, hz0 = 0; float hyaw = 0; std::vector<DP> pts, rs; std::vector<NodeId> ns; std::vector<GEdge> ed; nodesIn(-1000, -1000, 1000, 1000, ns);
      for (const NodeId& nd : ns) { edgesOf(nd, ed); for (const GEdge& e : ed) { if (e.hwy || e.rev) continue; edgePts(e, pts, false); resampleDP(pts, 10, rs);
          for (size_t k = 1; k < rs.size(); k++) { float y0 = roadY(rs[k - 1].x, rs[k - 1].z), y1 = roadY(rs[k].x, rs[k].z), g = fabsf(y1 - y0) / 10; if (g > hillG && g < 0.14f && k >= 3 && fabs(rs[k].x) < 700 && fabs(rs[k].z) < 700) { hillG = g; DP lowP = y0 < y1 ? rs[k - 3] : rs[k], hiP = y0 < y1 ? rs[k] : rs[k - 3]; hx0 = lowP.x; hz0 = lowP.z; hyaw = yawOf(V((float)(hiP.x - lowP.x), 0, (float)(hiP.z - lowP.z))); }
              maxG = tmax(maxG, g); sumG += g; n++; if (g > 0.12f) steep++; lo = tmin(lo, y1); hi = tmax(hi, y1); } } }
      LOG("town streets: %d samples, mean grade %.1f%%, max grade %.1f%%, heights %.0f..%.0f m, %d over 12%%", n, n ? sumG / n * 100 : 0.0f, maxG * 100, lo, hi, steep);
      g_tod = 15.5f; beginLoad(hx0, hz0, hyaw, ST_DRIVE); pumpWorld(hx0, hz0, 30); for (int k = 0; k < 300 && g_state == ST_LOADING; k++) runFrames(1, 1.0f / 60);
      for (int k = 0; k < 4; k++) { double rx = 0, rz = 0; float ry = 0, oy = 0; roadSpot(pWX(), pWZ(), hyaw, rx, rz, ry, oy); LOG("town hill: car at %.1f, %.1f (asked for %.1f, %.1f), %.1f m from its lane, %.1f m/s, %.2f m above the ground", pWX(), pWZ(), hx0, hz0, sqrt((rx - pWX()) * (rx - pWX()) + (rz - pWZ()) * (rz - pWZ())), g_pc.speed(), g_pc.p.y - groundY(g_pc.p.x, g_pc.p.z)); if (!k) runFrames(30, 1.0f / 60); }
      shot("town_hill");
      // the living city: people on the pavements, traffic at the lights, then the police
      g_tod = 13.0f; runFrames(420, 1.0f / 60);
      { int lit = (int)litNear(pWX(), pWZ()).size();
        int traffic = 0, cops = 0; for (Agent& a : g_ag) { if (a.role == ROLE_TRAFFIC) traffic++; if (a.role == ROLE_COP) cops++; }
        LOG("street life: %d people, %d traffic, %d patrol cops, %d lit junctions near, %d tree sprites drawn", (int)g_peds.size(), traffic, cops, lit, g_spriteCount); }
      if (!g_peds.empty()) { Ped& p = g_peds[0]; vec3 f = g_pc.fwd(); p.x = pWX() + f.x * 9 + g_pc.right().x * 3; p.z = pWZ() + f.z * 9 + g_pc.right().z * 3; p.ox = p.x; p.oz = p.z; p.st = PD_WALK; }
      if (g_peds.size() > 1) { Ped& p = g_peds[1]; vec3 f = g_pc.fwd(); p.x = pWX() + f.x * 13 - g_pc.right().x * 3.5f; p.z = pWZ() + f.z * 13 - g_pc.right().z * 3.5f; p.ox = p.x; p.oz = p.z; p.st = PD_WALK; }
      g_cam.mode = 0; runFrames(2, 1.0f / 60); shot("street_life");
      { vec3 f = g_pc.fwd(); for (int k = 0; k < 4; k++) damageCar(g_pc, g_pc.p + f * 2.0f + g_pc.right() * (k - 1.5f), 14, false); LOG("damage: hp %.0f, %d dents, power %.0f kW", g_pc.hp, g_pc.nd, g_pc.st.kw * g_pc.engineK()); }
      g_pc.repair(); g_heat.heat = 3.2f; g_heat.pursuit = true; for (int k = 0; k < 6; k++) spawnCop(true);
      for (int s = 0; s < 5; s++) { runFrames(120, 1.0f / 60); float nd = 1e9f; int routed = 0, live = 0; for (Agent& a : g_ag) if (a.role == ROLE_COP) { vec3 d = a.car.p - g_pc.p; nd = tmin(nd, len2d(d.x, d.z)); if (a.routed) routed++; if (copLive(a)) live++; }
          LOG("  chase t+%ds: nearest cop %.0f m, %d routed, %d live, near-live %.0f m, you %.1f m/s hp %.0f, bust %.1f", (s + 1) * 2, nd, routed, live, g_nearCopD, g_pc.speed(), g_pc.hp, g_heat.bustT); }
      { int chasing = 0; float nd = 1e9f; for (Agent& a : g_ag) if (a.role == ROLE_COP) { if (a.chasing) chasing++; vec3 d = a.car.p - g_pc.p; nd = tmin(nd, len2d(d.x, d.z)); }
        LOG("pursuit: %d stars, %d cops chasing, nearest %.0f m, bust %.1f lost %.1f", heatStars(), chasing, nd, g_heat.bustT, g_heat.lostT); }
      shot("pursuit"); runFrames(240, 1.0f / 60); LOG("pursuit later: pursuit %d, busts %d, escapes %d", (int)g_heat.pursuit, SV.busts, SV.escapes); stopPursuit(); g_pc.repair(); }
    // 7b) a roundabout, driven into
    if (part("town")) { GraphCache gc; std::vector<NodeId> ns; std::vector<GEdge> ed; std::vector<DP> pts; nodesIn(-4500, -4500, 4500, 4500, ns); int kinds[2] = {};
      // from the air: each kind of neighborhood, and a cul-de-sac
      static const char* AIR[Z_COUNT] = { 0 }; AIR[Z_DOWNTOWN] = "air_downtown"; AIR[Z_SHOPS] = "air_shops"; AIR[Z_FLATS] = "air_flats"; AIR[Z_SUBURB] = "air_suburbs"; AIR[Z_WORKS] = "air_works"; bool nr = g_noir; g_noir = false; cfg.timeMode = 1; g_tod = 14;
      auto photo = [&](DP p, float ang, float d, float h, const char* nm) { beginLoad(p.x, p.z, 0, ST_DRIVE); pumpWorld(p.x, p.z, 40); for (int i = 0; i < 300 && g_state == ST_LOADING; i++) runFrames(1, 1.0f / 60); g_showroom.on = true; g_showroom.ang = ang; g_showroom.d = d; g_showroom.h = h; g_stT = 1; runFrames(3, 1.0f / 60); shot(nm); g_showroom.on = false; };
      std::sort(ns.begin(), ns.end(), [](NodeId a, NodeId b) { DP p = nodePos(a), q = nodePos(b); return p.x * p.x + p.z * p.z < q.x * q.x + q.z * q.z; });
      for (const NodeId& n : ns) { if (n.t != 3) continue; Face& f = faceGet(n.i, n.j, n.k & 3); if (!AIR[f.zone] || f.n.size() < 14 || (f.zone == Z_SUBURB && !patternFor(f).lanes)) continue; DP c = nodePos(n); if (dist2d(c, f.c) > 200) continue; const char* nm = AIR[f.zone]; AIR[f.zone] = 0; bool dt = f.zone == Z_DOWNTOWN; photo(c, 0.6f, dt ? 330.0f : 190.0f, dt ? 300.0f : 130.0f, nm); }
      for (const NodeId& n : ns) { float R; if (!isRound(n, R) || R > 11) continue; photo(nodePos(n), 0.6f, 60, 32, "cul_de_sac"); break; }
      // junctions close up, in normal graphics: where main roads cross, where a street crosses one and joins one, and one inside a neighborhood
      { settingChange(0, 1); int got[7] = {}; static const char* JN[7] = { "junction_main", "junction_cross", "junction_side", "junction_inner", "round_main", "round_inner", "round_country" };
        auto skewOf = [&](NodeId n) { edgesOf(n, ed); float w = 0, a0 = 0; bool first = true; for (const GEdge& e : ed) { if (e.hwy) continue; edgePts(e, pts, false); if (pts.size() < 2) continue; float a = atan2f((float)(pts[1].z - pts[0].z), (float)(pts[1].x - pts[0].x)); if (first) { a0 = a; first = false; } float g = (a - a0) / (PI * 0.5f); w = tmax(w, fabsf(g - floorf(g + 0.5f)) * 90); } return w; };
        // the first of each kind is a skewed one, the second whatever comes next
        for (const NodeId& n : ns) { const Corner c = cornerOf(n); if ((c.town < 1 && !c.round) || mwKeepOut(c.p.x, c.p.z)) continue; int k = c.round ? (c.R < 11 ? -1 : n.t == 3 ? 5 : c.town ? 4 : 6) : n.t == 1 && c.deg >= 3 ? 0 : n.t == 2 && c.deg == 4 ? 1 : n.t == 2 && c.deg == 3 ? 2 : n.t == 3 && c.deg == 4 ? 3 : -1; if (k < 0 || got[k] >= (k < 4 ? 2 : 1) || (k < 4 && !got[k] && skewOf(n) < 14)) continue; char nm[32]; snprintf(nm, sizeof nm, "%s_%d", JN[k], ++got[k]);
          float ang = 0.6f; edgesOf(n, ed); if (!ed.empty()) { edgePts(ed[0], pts, false); if (pts.size() > 1) { if (dist2d(pts.back(), c.p) < dist2d(pts[0], c.p)) std::reverse(pts.begin(), pts.end()); DP q = pts.back(); for (const DP& w : pts) if (dist2d(w, c.p) > 25) { q = w; break; } ang = atan2f((float)(q.z - c.p.z), (float)(q.x - c.p.x)); } }   /* the camera hangs over a road, so no building is in the way */
          photo(c.p, ang, k < 4 ? 34.0f : 62.0f, k < 4 ? 44.0f : 58.0f, nm); }
        settingChange(0, 1); runFrames(3, 1.0f / 60); }
      for (const NodeId& n : ns) { if (n.t != 3) continue; Face& f = faceGet(n.i, n.j, n.k & 3); makeLots(f); const Lot* st = 0; for (const Lot& l : f.lots) if (l.kind == LT_STORE) { st = &l; break; } if (!st) continue; DP p = st->c; photo(p, st->yaw - PI * 0.5f + 0.4f, 62, 24, "store"); break; }
      // buildings on the steepest plots of each sort nearby, in normal graphics, seen from across the slope
      { settingChange(0, 1); static const char* SN[4] = { "slope_house", "slope_flats", "slope_tower", "slope_store" }; static const u8 SK[4] = { LT_HOUSE, LT_FLATS, LT_TOWER, LT_STORE }; Lot best[4]; float bg[4] = {};
        for (const NodeId& n : ns) { if (n.t != 3 || (n.k >> 2)) continue; Face& f = faceGet(n.i, n.j, n.k & 3); makeLots(f); for (const Lot& l : f.lots) for (int k = 0; k < 4; k++) if (l.kind == SK[k]) { float g = len2d(roadY(l.c.x + 8, l.c.z) - roadY(l.c.x - 8, l.c.z), roadY(l.c.x, l.c.z + 8) - roadY(l.c.x, l.c.z - 8)) / 16; if (g > bg[k]) { bg[k] = g; best[k] = l; } } }
        for (int k = 0; k < 4; k++) if (bg[k] > 0) { LOG("%s: on a %.0f%% slope at %.0f, %.0f", SN[k], bg[k] * 100, best[k].c.x, best[k].c.z); photo(best[k].c, best[k].yaw - PI * 0.5f + 0.5f, k == 0 ? 34.0f : k == 3 ? 58.0f : 72.0f, k == 0 ? 11.0f : k == 3 ? 20.0f : 46.0f, SN[k]); }
        settingChange(0, 1); runFrames(3, 1.0f / 60); }
      g_noir = nr; cfg.timeMode = 0;
      for (const NodeId& n : ns) { float R; if (isRound(n, R)) kinds[R < 11]++; } LOG("round ends: %d roundabouts, %d cul-de-sacs within 4.5 km", kinds[0], kinds[1]);
      bool found = false; for (const NodeId& n : ns) { float R; if (found || !isRound(n, R) || R < 11) continue; edgesOf(n, ed); if (ed.empty()) continue; edgePts(ed[0], pts, false); DP c = nodePos(n), a = pts[pts.size() / 2]; found = true; LOG("roundabout at %.0f, %.0f", c.x, c.z);
          beginLoad(a.x, a.z, yawOf(V((float)(c.x - a.x), 0, (float)(c.z - a.z))), ST_DRIVE); pumpWorld(a.x, a.z, 30); for (int k = 0; k < 300 && g_state == ST_LOADING; k++) runFrames(1, 1.0f / 60);
          g_key['W'] = true; runFrames(150, 1.0f / 60); g_key['W'] = false; shot("roundabout"); g_cam.mode = 3; runFrames(5, 1.0f / 60); g_cam.mode = 0; } }
    // 7c) one photograph of each of the 35 kinds of detail, and all of them together on a sheet
    if (part("details")) { GraphCache gc; bool nr = g_noir; g_noir = false; cfg.timeMode = 1; g_tod = 14; settingChange(0, 1); std::vector<DetailSpot> all; std::vector<DetailSpot> best[DT_COUNT]; t_spots = &all; int tried = 0, grown[SP_COUNT] = {}, bushes[BU_COUNT] = {}, blooms[FL_COUNT] = {}, thick[FL_COUNT] = {}; double fx[FL_COUNT] = {}, fz[FL_COUNT] = {}; t_bushes = bushes; DWORD t0 = GetTickCount();
      auto look = [&](double x, double z, int rad) { int cx = (int)floor(x / CHUNK), cz = (int)floor(z / CHUNK); for (int r = 0; r <= rad; r++) for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i++) { if (tmax(abs(i), abs(j)) != r) continue; all.clear(); ChunkData cd; cd.cx = cx + i; cd.cz = cz + j; cd.lod = 0; cd.gen = 0; buildChunk(cd); tried++; for (const Sprite& s : cd.sprites) grown[s.kind]++;
          /* and the thickest patch of each flower */ { static int cell[FL_COUNT][100]; memset(cell, 0, sizeof cell); for (const auto& f : cd.flowers) { int q = tmin(9, (int)(f.z / 16)) * 10 + tmin(9, (int)(f.x / 16)); blooms[f.kind] += f.n; int& c = cell[f.kind][q]; c += f.n; if (c > thick[f.kind]) { thick[f.kind] = c; fx[f.kind] = cd.cx * (double)CHUNK + (q % 10) * 16 + 8; fz[f.kind] = cd.cz * (double)CHUNK + (q / 10) * 16 + 8; } } }
          for (const DetailSpot& s : all) if (best[s.kind].size() < 40 && s.x > 8 && s.z > 8 && s.x < CHUNK - 8 && s.z < CHUNK - 8) best[s.kind].push_back(s); } };
      look(hx, hz, 5); { double x, z; for (int k : { 5, 4, 1, 2, 3, 6 }) if (findBiome(k, x, z)) look(x, z, k == 2 || k == 3 || k == 6 ? 2 : 3); for (int k = 0; k < 6000; k++) { double a = k * 0.7, rr = 1500 + k * 9.0; Bio b = bioAt(cos(a) * rr, sin(a) * rr); if (b.mount > 0.5f && baseH(cos(a) * rr, sin(a) * rr, b) + detailH(cos(a) * rr, sin(a) * rr, b) > SNOWLINE) { look(cos(a) * rr, sin(a) * rr, 1); break; } } for (int k = 0; k < 4000 && best[DT_BOAT].size() < 6; k++) { double a = k * 0.7, rr = 1500 + k * 12.0; Bio b = bioAt(cos(a) * rr, sin(a) * rr); if (b.cont < 0.345f) look(cos(a) * rr, sin(a) * rr, 1); } }
      t_bushes = 0; { char t[600]; int n = 0; for (int k = 0; k < BU_COUNT; k++) n += snprintf(t + n, sizeof t - n, "%s%s %d", k ? ", " : "", BUSH_NAME[k], bushes[k]); LOG("bushes grown: %s", t); for (int k = 0; k < BU_COUNT; k++) if (!bushes[k]) LOG("bushes: no %s grew anywhere PROBLEM", BUSH_NAME[k]); }
      t_spots = 0; LOG("details: looked through %d chunks in %.1f s", tried, (GetTickCount() - t0) / 1000.0f);
      static const float DIST[DT_COUNT] = { 15, 7, 9, 5, 6, 6, 6, 7, 9, 6, 8, 12, 9, 15, 15, 16, 12, 14, 19, 34, 15, 18, 7, 9, 18, 5, 14, 6, 7, 15, 6, 5, 6, 13, 7 }, UP[DT_COUNT] = { 9, 4, 5, 2, 2.4f, 2.4f, 2.2f, 2.6f, 3, 2.4f, 2.8f, 5, 3, 7, 10, 9, 0.5f, 4.5f, 4.5f, 11, 4, 9, 2.6f, 4, 6, 4, 9, 2.4f, 3.4f, 5, 2.6f, 2.4f, 2.4f, 3.5f, 2.6f };
      const int COLS = 5, TW = R.OW / 4, TH = R.OH / 4, ROWS = (DT_COUNT + COLS - 1) / COLS; std::vector<u8> sheet((size_t)(TW * COLS * 3 + 1) * (TH * ROWS), 0);
      for (int k = 0; k < DT_COUNT; k++) { if (best[k].empty()) { LOG("details: no %s found to photograph PROBLEM", DT_NAME[k]); continue; } const DetailSpot& s = best[k][best[k].size() / 2]; double x = s.cx * (double)CHUNK + s.x, z = s.cz * (double)CHUNK + s.z;
          beginLoad(x, z, 0, ST_DRIVE); pumpWorld(x, z, 40); for (int i = 0; i < 300 && g_state == ST_LOADING; i++) runFrames(1, 1.0f / 60); g_ag.clear(); g_showroom.on = g_showroom.at = true; g_showroom.x = x; g_showroom.y = s.y + (k == DT_TANK ? 3.0f : k == DT_BOARD || k == DT_MILL ? 4.0f : k == DT_WIRES ? 5.0f : k == DT_BOAT || k == DT_NAMES ? 2.0f : k == DT_SPEED || k == DT_BEND ? 1.5f : 0.8f); g_showroom.z = z; g_showroom.ang = s.yaw + (k == DT_WIRES ? 1.1f : 0.45f); g_showroom.d = DIST[k]; g_showroom.h = UP[k]; g_stT = 1; g_hideCar = true; runFrames(k == DT_MANHOLE ? 120 : 3, 1.0f / 60);
          char nm[32]; snprintf(nm, sizeof nm, "detail_%02d", k + 1); LOG("%s: %s at %.0f, %.0f", nm, DT_NAME[k], x, z); shot(nm); R.pasteThumb(sheet, COLS, k % COLS, k / COLS); g_showroom.on = g_showroom.at = g_hideCar = false; }
      { char p[600]; snprintf(p, sizeof p, "%stest_results\\details_sheet.png", g_dir); R.encodePng(p, TW * COLS, TH * ROWS, sheet); }
      // the green parts of town: a street of houses from the ground and from above, and a park
      { auto view = [&](double x, double z, float ang, float d, float h, const char* nm) { beginLoad(x, z, 0, ST_DRIVE); pumpWorld(x, z, 40); for (int i = 0; i < 300 && g_state == ST_LOADING; i++) runFrames(1, 1.0f / 60); g_showroom.on = g_showroom.at = g_hideCar = true; g_showroom.x = x; g_showroom.z = z; g_showroom.y = groundY((float)(x - g_ox), (float)(z - g_oz)) + 1; g_showroom.ang = ang; g_showroom.d = d; g_showroom.h = h; g_stT = 1; runFrames(3, 1.0f / 60); shot(nm); LOG("%s at %.0f, %.0f: %d trees drawn, %d moving corners", nm, x, z, g_spriteCount, (int)F.dyn.size()); g_showroom.on = g_showroom.at = g_hideCar = false; };
        if (!best[DT_DRIVE].empty()) { const DetailSpot& s = best[DT_DRIVE][best[DT_DRIVE].size() / 2]; double x = s.cx * (double)CHUNK + s.x, z = s.cz * (double)CHUNK + s.z; view(x, z, s.yaw + 1.0f, 17, 3, "green_street"); view(x, z, s.yaw + 0.5f, 75, 48, "green_suburb"); }
        bool got = false; for (int r = 1; r < 90 && !got; r++) for (int k = 0; k < r * 6 && !got; k++) { double a = k * 6.2831853 / (r * 6), x = hx + cos(a) * r * 60, z = hz + sin(a) * r * 60; bool in = true; for (int q = 0; q < 9 && in; q++) { double px = x + (q % 3 - 1) * 70, pz = z + (q / 3 - 1) * 70; Bio b = bioAt(px, pz); in = b.urban > SUB_T && townZone(px, pz, b) == Z_PARK && !mwKeepOut(px, pz) && roadY(px, pz) > 3; } if (!in) continue; got = true; view(x, z, 0.8f, 24, 5, "green_park"); { double bx = x, bz = z; float most = 0; for (int j = -12; j <= 12; j++) for (int i = -12; i <= 12; i++) { double tx = x + i * 6, tz = z + j * 6; float v = vnoise(tx / 19.0, tz / 19.0, g_seed + 670); if (v > most && townZone(tx, tz, bioAt(tx, tz)) == Z_PARK) { most = v; bx = tx; bz = tz; } } view(bx, bz, 2.2f, 14, 6, "green_bushes"); }view(x, z, 0.8f, 80, 50, "green_park_air"); }
        if (!got) LOG("no park found to photograph PROBLEM");
        // grass: the car standing in it out in a meadow, in a wheat field and on a lawn, and what it costs
        { static const struct { int k; const char* nm; } GR[2] = { { 4, "grass_meadow" }, { 5, "grass_farm" } }; for (auto& q : GR) { double x, z; if (!findBiome(q.k, x, z)) continue; beginLoad(x, z, 0, ST_DRIVE); pumpWorld(x, z, 40); for (int i = 0; i < 300 && g_state == ST_LOADING; i++) runFrames(1, 1.0f / 60);
              /* off the road, into the thick of it */ { float bd = 1e9f, tx = 0, ty = 0, tz = 0; for (auto& kv : WLD.chunks) { const Chunk& c = kv.second; if (c.lod || !c.data) continue; for (size_t k = 0; k < c.data->grass.size(); k += 7) { const GrassP& g = c.data->grass[k]; double wx = c.cx * (double)CHUNK + g.x, wz = c.cz * (double)CHUNK + g.z; float gx = (float)(wx - g_ox), gz = (float)(wz - g_oz), d = len2d(gx - g_pc.p.x, gz - g_pc.p.z) - g.h * (q.k == 5 ? 4.0f : 1.0f); if (d < bd && len2d(gx - g_pc.p.x, gz - g_pc.p.z) > 18) { bd = d; tx = gx; ty = g.y; tz = gz; } } } if (bd < 1e8f) g_pc.reset(V(tx, ty + 0.7f, tz), 0.6f); }
              g_ag.clear(); runFrames(60, 1.0f / 60); g_showroom.on = true; g_showroom.ang = 2.2f; g_showroom.d = 8; g_showroom.h = 2.2f; g_stT = 1; runFrames(3, 1.0f / 60); shot(q.nm); double ms = 0; for (int i = 0; i < 30; i++) { runFrames(1, 1.0f / 60); ms += g_grassMs; } int blades = g_grassN;
              double t[2] = {}; LARGE_INTEGER a, b, f; QueryPerformanceFrequency(&f); for (int i = 0; i < 160; i++) { g_noGrass = (i / 10) & 1; QueryPerformanceCounter(&a); runFrames(1, 1.0f / 60); QueryPerformanceCounter(&b); if (i % 10 > 2) t[g_noGrass] += (b.QuadPart - a.QuadPart) * 1000.0 / f.QuadPart / 56; } g_noGrass = false;
              LOG("%s: %d blades, %.2f ms to make them; a frame takes %.1f ms with grass and %.1f without (other tests running alongside)%s", q.nm, blades, ms / 30, t[0], t[1], blades < 500 ? " PROBLEM" : ""); g_showroom.on = false; } }
        // the trees: how many of each kind grew in the chunks looked through, one of each side by side, and the wild ones where they grow
        { char t[900]; int n = 0; for (int k = 0; k < SP_COUNT; k++) { n += snprintf(t + n, sizeof t - n, "%s%s %d", k ? ", " : "", SPECIES[k].name, grown[k]); } LOG("trees grown: %s", t); for (int k = 0; k < SP_COUNT; k++) if (!grown[k]) LOG("trees: no %s grew anywhere PROBLEM", SPECIES[k].name); }
        { double x = hx, z = hz; findBiome(5, x, z); beginLoad(x, z, 0, ST_DRIVE); pumpWorld(x, z, 40); for (int i = 0; i < 300 && g_state == ST_LOADING; i++) runFrames(1, 1.0f / 60); g_ag.clear(); float px = (float)(x - g_ox), pz = (float)(z - g_oz), gy = groundY(px, pz);
          for (int k = 0; k < SP_COUNT; k++) { int row = k / 10; float u = (k % 10 - 4.5f) * (row ? 6.6f : 8.4f) * -1, v = row ? 10.0f : -14.0f, a = 0.8f, tx = px + cosf(a) * v - sinf(a) * u, tz = pz + sinf(a) * v + cosf(a) * u; g_treeRow.push_back(makeSprite(k, tx, groundY(tx, tz), tz, k == SP_REDWOOD ? 0.6f : 1.0f, 12345 + k * 7919)); }
          g_showroom.on = g_showroom.at = g_hideCar = true; g_showroom.x = x; g_showroom.z = z; g_showroom.y = gy + 4; g_showroom.ang = 0.8f; g_showroom.d = 48; g_showroom.h = 9; g_stT = 1; runFrames(3, 1.0f / 60); shot("tree_types"); g_treeRow.clear();
          for (int k = 0; k < BU_COUNT; k++) { int row = k / 7; float u = -(k % 7 - 3.0f) * (row ? 2.0f : 2.7f), v = row ? 2.2f : -1.8f, a = 0.8f, tx = px + cosf(a) * v - sinf(a) * u, tz = pz + sinf(a) * v + cosf(a) * u; g_bushAt[k] = V(tx, groundY(tx, tz), tz); }
          g_bushRow = true; g_showroom.y = gy + 0.3f; g_showroom.d = 10; g_showroom.h = 6.0f; runFrames(3, 1.0f / 60); shot("bush_types"); g_bushRow = false;
          for (int k = 0; k < FL_COUNT; k++) { int row = k / 8; float u = -(k % 8 - 3.5f) * (row ? 1.15f : 1.5f), v = row ? 1.3f : -1.0f, a = 0.8f, tx = px + cosf(a) * v - sinf(a) * u, tz = pz + sinf(a) * v + cosf(a) * u; g_flowerAt[k] = V(tx, groundY(tx, tz), tz); }
          g_flowerRow = true; g_showroom.y = gy + 0.3f; g_showroom.d = 7.0f; g_showroom.h = 3.2f; runFrames(3, 1.0f / 60); shot("flower_types"); g_flowerRow = false; g_showroom.on = g_showroom.at = g_hideCar = false; }
        // the flowers: how many of each kind, and the thickest patch of some of them
        { char t[700]; int n = 0; for (int k = 0; k < FL_COUNT; k++) n += snprintf(t + n, sizeof t - n, "%s%s %d", k ? ", " : "", BLOOMS[k].name, blooms[k]); LOG("flowers grown: %s", t); for (int k = 0; k < FL_COUNT; k++) if (!blooms[k]) LOG("flowers: no %s grew anywhere PROBLEM", BLOOMS[k].name);
          static const struct { int k; const char* nm; } FP[6] = { { FL_TULIP, "flowers_tulip" }, { FL_POPPY, "flowers_poppy" }, { FL_BLUEBELL, "flowers_bluebell" }, { FL_SUNFLOWER, "flowers_sunflower" }, { FL_LUPIN, "flowers_lupin" }, { FL_DESERT, "flowers_desert" } };
          for (auto& q : FP) if (thick[q.k]) { view(fx[q.k], fz[q.k], 0.6f, 9, q.k == FL_SUNFLOWER ? 3.2f : 2.0f, q.nm); LOG("%s: %d flowers drawn, %d in the patch, %.2f ms with the grass", q.nm, g_flowerN, thick[q.k], g_grassMs); } }
        static const struct { int k; const char* nm; } WILD[4] = { { 4, "trees_forest" }, { 2, "trees_desert" }, { 3, "trees_mountain" }, { 5, "trees_farm" } }; for (auto& q : WILD) { double x, z; if (findBiome(q.k, x, z)) view(x, z, 0.8f, 60, 16, q.nm); } }
      // drive into a hydrant
      { bool hit = false; for (const DetailSpot& s : best[DT_HYDRANT]) { double x = s.cx * (double)CHUNK + s.x, z = s.cz * (double)CHUNK + s.z; beginLoad(x, z, 0, ST_DRIVE); pumpWorld(x, z, 40); for (int i = 0; i < 300 && g_state == ST_LOADING; i++) runFrames(1, 1.0f / 60); g_ag.clear(); vec3 h = toLocal(x, s.y, z), d = h - g_pc.p; d.y = 0; if (len(d) > 25) continue; d = norm(d); g_pc.reset(h - d * 5 + V(0, 0.6f, 0), yawOf(d)); g_pc.v = d * 14; runFrames(75, 1.0f / 60); for (auto& kv : g_pdyn) if (kv.second.kind == PR_HYDRANT) hit = true; if (!hit) continue; g_showroom.on = g_showroom.at = true; g_showroom.x = x; g_showroom.y = s.y + 2; g_showroom.z = z; g_showroom.ang = s.yaw + 0.5f; g_showroom.d = 13; g_showroom.h = 3; runFrames(2, 1.0f / 60); shot("hydrant_burst"); g_showroom.on = g_showroom.at = false; break; } LOG("details: hydrant knocked over %d, %d water drops in the air%s", hit, (int)g_parts.size(), hit ? "" : " PROBLEM"); }
      settingChange(0, 1); g_noir = nr; cfg.timeMode = 0; runFrames(3, 1.0f / 60); }
    if (part("life")) lifeTest(hx, hz, hy); if (part("ghosts")) ghostTest(hx, hz, hy);
    // 8) the debug menu: blow up the traffic, break the car, teleport to a waypoint
    if (part("town")) { g_state = ST_DRIVE; beginLoad(hx, hz, hy, ST_DRIVE); pumpWorld(hx, hz, 30); for (int i = 0; i < 300 && g_state == ST_LOADING; i++) runFrames(1, 1.0f / 60);
      cfg.traffic = 1; g_key['W'] = true; runFrames(60 * 6, 1.0f / 60); g_key['W'] = false; runFrames(30, 1.0f / 60);
      auto pick = [&](int idx) { g_dsel = idx; pumpMsgs(); memset(g_hit, 0, sizeof g_hit); g_hit[VK_RETURN] = true; frame(1.0f / 60); R.draw(F); };
      { auto press = [&](int k) { pumpMsgs(); memset(g_hit, 0, sizeof g_hit); g_hit[k] = true; frame(1.0f / 60); R.draw(F); runFrames(3, 1.0f / 60); }; g_paused = false;
        press(VK_ESCAPE); bool opened = g_paused; shot("pause_menu"); press(VK_ESCAPE); bool closed = !g_paused; press(VK_ESCAPE); bool again = g_paused; g_psel = 0; press(VK_RETURN); bool resumed = !g_paused;
        press('M'); bool map = g_state == ST_MAP; press(VK_ESCAPE); bool back = g_state == ST_DRIVE && !g_paused; press(VK_F1); bool dbg = g_dbgOpen; press(VK_ESCAPE); bool dbgShut = !g_dbgOpen && !g_paused;
        LOG("esc menu: opens %d, closes %d, opens again %d, resume %d; map opens %d, esc leaves it %d; debug menu opens %d, esc closes it %d%s", opened, closed, again, resumed, map, back, dbg, dbgShut, opened && closed && again && resumed && map && back && dbg && dbgShut ? "" : " PROBLEM");
        g_state = ST_DRIVE; g_paused = g_settings = true; settingChange(0, 1); g_ssel = 0; runFrames(4, 1.0f / 60); shot("pause_settings"); g_ssel = NSET - 1; runFrames(2, 1.0f / 60); shot("pause_settings_end"); settingChange(0, 1); g_ssel = 0; g_settings = g_paused = false; runFrames(3, 1.0f / 60); }
      g_dbgOpen = true; runFrames(3, 1.0f / 60); shot("debug_menu");
      int nearby = 0; for (Agent& a : g_ag) if (len(a.car.p - g_pc.p) < 160) nearby++;
      pick(4); runFrames(40, 1.0f / 60); shot("debug_kaboom"); int burning = 0; for (Agent& a : g_ag) if (a.burnT > 0) burning++;
      LOG("debug: %d cars nearby, %d blown up and burning", nearby, burning);
      g_dbgOpen = true; pick(2); runFrames(10, 1.0f / 60); LOG("debug: break car -> wreck timer %.2f", g_wreckT); runFrames(150, 1.0f / 60);
      long long m0 = SV.money; g_dbgOpen = true; pick(0); LOG("debug: give money %lld -> %lld", m0, SV.money);
      setWaypoint(pWX() + 3000, pWZ() + 2000, "TELEPORT TEST"); double wx = SV.wpx, wz = SV.wpz; g_dbgOpen = true; pick(6); for (int i = 0; i < 400 && g_state == ST_LOADING; i++) runFrames(1, 1.0f / 60);
      LOG("debug: teleport to waypoint, now %.0f m from it, state %d", sqrt((pWX() - wx) * (pWX() - wx) + (pWZ() - wz) * (pWZ() - wz)), g_state); runFrames(30, 1.0f / 60); shot("debug_teleport"); g_dbgOpen = false; }
    if (g_gps.th.joinable()) g_gps.th.join();
    LOG("== self test done ==");
}

// ------------------------------------------------------------------ main
// a crash writes what and where into the log (carland.log, or test_results\log.txt in the self test)
static LONG WINAPI crashLog(EXCEPTION_POINTERS* e) {
    HMODULE base = GetModuleHandleA(0); u64 at = (u64)e->ExceptionRecord->ExceptionAddress;
    LOG("CRASH: exception %08lx at exe+%llx (state %d)", e->ExceptionRecord->ExceptionCode, (unsigned long long)(at - (u64)base), (int)g_state);
    return EXCEPTION_CONTINUE_SEARCH; }
int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    SetUnhandledExceptionFilter(crashLog);
    GetModuleFileNameA(0, g_dir, MAX_PATH); { char* s = strrchr(g_dir, '\\'); if (s) s[1] = 0; }
    bool shots = strstr(cmd, "--shots") != 0; bool windowed = strstr(cmd, "--windowed") != 0 || shots;
    chooseDataDir(); char lp[MAX_PATH]; if (shots) { CreateDirectoryA((std::string(g_dir) + "test_results").c_str(), 0); const char* pn = strstr(cmd, "--shots="); if (pn) sscanf(pn + 8, "%23s", g_part); snprintf(lp, MAX_PATH, "%stest_results\\log%s%s.txt", g_dir, g_part[0] ? "_" : "", g_part); } else snprintf(lp, MAX_PATH, "%scarland.log", g_data);
    g_log = fopen(lp, "w"); g_quiet = shots;
    loadCfg(); if (shots) cfg.gfx = 0; int keepFs = cfg.fullscreen; if (windowed) cfg.fullscreen = 0;
    g_haveSave = !shots && loadSave(); if (!g_haveSave) newSave((u32)(GetTickCount() % 1000000)); g_seed = SV.seed; g_tod = SV.tod;
    { HMODULE u = GetModuleHandleA("user32.dll"); typedef BOOL(WINAPI * DpiFn)(); DpiFn f = u ? (DpiFn)GetProcAddress(u, "SetProcessDPIAware") : 0; if (f) f(); }
    WNDCLASSA wc = {}; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.lpszClassName = "carland"; wc.hIcon = LoadIcon(0, IDI_APPLICATION); RegisterClassA(&wc);
    RECT rc = { 0, 0, 1600, 900 }; AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);
    g_wnd = CreateWindowA("carland", "CARLAND", WS_OVERLAPPEDWINDOW | (shots ? 0 : WS_VISIBLE), 60, 60, rc.right - rc.left, rc.bottom - rc.top, 0, 0, hi, 0);
    if (shots) SetWindowPos(g_wnd, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);   // the self test stays out of the way
    if (cfg.fullscreen) setFullscreen(true);
    timeBeginPeriod(1); loadPixFont(); padInit();
    R.init(g_wnd, hi, cfg.vsync != 0 && !shots, shots ? RES_LINES[0] : wantLines()); WLD.start(&R, g_part[0] ? 2 : 6);
    pumpMsgs();
    if (shots) { runShots(); WLD.stop(); R.shutdown(); if (g_log) fclose(g_log); return 0; }
    A.init(cfg.volume / 100.0f, cfg.music / 100.0f);
    if (!g_haveSave || g_rehome) { double x, z; float y; homeSpawn(x, z, y); SV.py = NOY; SV.px = x; SV.pz = z; SV.yaw = y; }
    for (u64 k : SV.found) { (void)k; } rebuildKnown();
    beginLoad(SV.px, SV.pz, SV.yaw, ST_TITLE, SV.py);
    LARGE_INTEGER fq, last; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&last);
    while (!g_quit) {
        memset(g_hit, 0, sizeof g_hit); g_mbHit[0] = g_mbHit[1] = false; g_wheel = 0; g_cursorMoved = false;
        pumpMsgs(); if (g_quit) break;
        LARGE_INTEGER now; QueryPerformanceCounter(&now); float dt = (float)((now.QuadPart - last.QuadPart) / (double)fq.QuadPart); last = now; dt = clampf(dt, 0.0001f, 0.05f);
        padPoll(dt);
        if (g_hit[VK_F11]) { cfg.fullscreen ^= 1; setFullscreen(cfg.fullscreen != 0); saveCfg(); }
        if (!g_focus && g_state == ST_DRIVE && !g_paused) { g_paused = true; g_psel = 0; }
        frame(dt);
        if (g_hit[VK_F12]) { SYSTEMTIME st; GetLocalTime(&st); snprintf(R.shotPath, sizeof R.shotPath, "%scarland_%02d%02d%02d.png", g_data, st.wHour, st.wMinute, st.wSecond); toast("SCREENSHOT SAVED", "", GREY, 0, 1.2f); }
        if (g_resized) { g_resized = false; R.dirty = true; }
        R.draw(F);
        if (!g_focus) Sleep(10);
    }
    if (g_state == ST_DRIVE || g_state == ST_MAP || g_state == ST_CARD || g_state == ST_GARAGE) { endRace(); savePos(); writeSave(); } else if (g_haveSave) writeSave();
    if (windowed && !g_fsTouched) cfg.fullscreen = keepFs; saveCfg();
    if (g_gps.th.joinable()) g_gps.th.join(); saveFlush();
    A.shutdown(); WLD.stop(); R.shutdown(); timeEndPeriod(1); if (g_log) fclose(g_log); return 0;
}
