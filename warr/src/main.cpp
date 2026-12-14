// WARR - command a war from the map table. Raw C++17, Win32 and Vulkan, no libraries.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <shellapi.h>
#include "render.h"
#include "audio.h"
#include "scene.h"
#include "campaign.h"
#include "net.h"

static FILE* g_log = 0;
void logf_(const char* fmt, ...) { if (!g_log) return; va_list ap; va_start(ap, fmt); vfprintf(g_log, fmt, ap); va_end(ap); fputc('\n', g_log); fflush(g_log); }
void fatal(const char* fmt, ...) { char b[1024]; va_list ap; va_start(ap, fmt); vsnprintf(b, sizeof b, fmt, ap); va_end(ap); logf_("FATAL: %s", b); MessageBoxA(0, b, "WARR", MB_ICONERROR); ExitProcess(1); }

static Renderer R; static Audio A; static Frame FR; static Scene SC; static Battle B; static Campaign CP; static Net NET;
static HWND g_hwnd; static bool g_running = true, g_rinit = false; static char g_dir[MAX_PATH];

// ---------------------------------------------------------------- input
static float mx, my; static bool mDown[3], mPress[3], mRel[3]; static float wheel; static bool keyDown[256]; static std::vector<int> keyQ; static std::string charQ;
static float pressX[3], pressY[3]; static bool dragging[3]; static bool pressUI[3];
static bool key(int k) { return keyDown[k & 255]; }

// ---------------------------------------------------------------- app state
enum St { ST_TITLE, ST_SKIRMISH, ST_HISTORY, ST_CAMP_MAP, ST_CAMP_FRONTS, ST_ONLINE, ST_LOBBY, ST_MUSTER, ST_BATTLE, ST_HELP, ST_WATCH };
enum Mode { SM_DEMO, SM_SKIRMISH, SM_HISTORY, SM_CAMPAIGN, SM_ONLINE, SM_TUTORIAL, SM_WATCH };
static int wEra[2] = { -1, -1 }, wHist = -1; static bool wAuto = true;   // AI vs AI settings: -1 = random
struct Session {
    int mode, me; bool spectate; int hist, histSide; int era[2], mapKind, biome, budget[2], aiLevel; u32 seed; std::vector<int> army[2];
    float speed; bool paused, menu; int layout; std::vector<int> sel; int orderMode; int cardArmed;
    vec3 camT; float camYaw, camPitch, camDist; double acc; float fogT; int simTick, schedTurn; bool stalled; int front; bool defending;
    int dragTok; float dragX, dragZ; bool lineDrag; float lineX0, lineZ0, lineX1, lineZ1; int lineView;
    int hoverReg; std::vector<Cmd> cmds; float msgT; char msg[96]; bool resultSounded; float startFade;
    float tabZoom = 1, tabFX = 120, tabFZ = 120;   // the war table camera: zoom and the map point it looks at
    int tut; bool tutDeployed, tutLine, tutAttack, tutOrder; float tutCam, tutT;
};
static Session S; static int st = ST_TITLE, prevSt = ST_TITLE;
static int skEra = E_MEDIEVAL, skMap = MK_RANDOM, skBudget = 1, skAI = 1, skBiome = -1; static int histSel = 0, histSide = 0;
static int helpPage = 0; static char ipText[64] = "127.0.0.1"; static int campDiff = 1; static bool campExists = false; static char campPath[MAX_PATH];
static int musterHover = -1, musterLast = -1;
static const int BUDGETS[3] = { 800, 1200, 1800 };
static float g_time = 0;
static void setSt(int s);
static int tutHi = 0;   // which HUD control the tutorial makes pulse: 1 begin, 2 first card, 3 doctrine
static void tutPulse(float x, float y, float w, float h, int which);

// ---------------------------------------------------------------- UI helpers
struct Rect { float x, y, w, h; };
static std::vector<Rect> uiRects, uiRectsPrev; static std::vector<Vtx> uiLow;
static Ui U, UL; static float PX = 1;
static const vec3 GOLD = { 0.95f, 0.8f, 0.4f }, INK = { 0.93f, 0.9f, 0.82f }, DIM = { 0.6f, 0.56f, 0.5f }, PANEL = { 0.1f, 0.08f, 0.06f }, REDC = { 0.95f, 0.35f, 0.3f }, BLUEC = { 0.45f, 0.65f, 1.0f }, GREENC = { 0.5f, 0.9f, 0.5f };
static bool inRect(float x, float y, float w, float h) { return mx >= x && mx < x + w && my >= y && my < y + h; }
static bool overUI() { for (auto& r : uiRectsPrev) if (inRect(r.x, r.y, r.w, r.h)) return true; for (auto& r : uiRects) if (inRect(r.x, r.y, r.w, r.h)) return true; return false; }
static void panel(float x, float y, float w, float h, float a = 0.82f) { U.rect(x, y, w, h, PANEL, a); U.frame(x, y, w, h, GOLD * 0.6f, 0.9f); uiRects.push_back({ x, y, w, h }); }
static bool clickedUI = false;
static bool button(float x, float y, float w, float h, const char* label, bool enabled = true, bool lit = false, vec3 col = GOLD) {
    bool hov = enabled && inRect(x, y, w, h); uiRects.push_back({ x, y, w, h });
    U.rect(x, y, w, h, lit ? col * 0.45f : hov ? V(0.3f, 0.24f, 0.16f) : V(0.16f, 0.13f, 0.1f), 0.92f); U.frame(x, y, w, h, enabled ? (hov || lit ? col : col * 0.55f) : DIM * 0.5f, 1);
    U.textC(label, x + w * 0.5f, y + (h - 7 * PX) * 0.5f, PX, enabled ? (hov ? V(1, 1, 0.9f) : INK) : DIM * 0.7f);
    if (hov && mPress[0] && !clickedUI) { clickedUI = true; A.play(S_CLICK, 0.5f); return true; }
    return false;
}
static void bar(float x, float y, float w, float h, float f, vec3 col) { U.rect(x, y, w, h, V(0.05f, 0.04f, 0.03f), 0.9f); U.rect(x, y, w * clampf(f, 0, 1), h, col, 1); }
static void flash(const char* fmt, ...) { va_list ap; va_start(ap, fmt); vsnprintf(S.msg, sizeof S.msg, fmt, ap); va_end(ap); S.msgT = 3; }

// ---------------------------------------------------------------- armies
static int armyCost(const std::vector<int>& a) { int c = 0; for (int d : a) c += UNITS[d].cost; return c; }
static std::vector<int> eraUnits(int era) { std::vector<int> v; for (size_t i = 0; i < UNITS.size(); i++) if (UNITS[i].era == era && UNITS[i].cls != C_HQ) v.push_back((int)i); return v; }
static std::vector<int> autoArmy(int era, int budget, u32 seed) {
    std::vector<int> pool = eraUnits(era), out; u32 rs = seed * 9301 + 49297; if (!rs) rs = 1; int spent = 0;
    static const float W[NCLS] = { 3.0f, 2.2f, 2.0f, 1.6f, 1.1f, 1.3f, 0.8f, 0 };
    // one of each class first, then weighted picks
    std::vector<int> byCls[NCLS]; for (int d : pool) byCls[UNITS[d].cls].push_back(d);
    int order[6] = { C_INF, C_PIKE, C_RANGED, C_CAV, C_ARMOR, C_SIEGE };
    for (int c : order) if (!byCls[c].empty()) { int d = byCls[c][rnd32(rs) % byCls[c].size()]; if (spent + UNITS[d].cost <= budget) { out.push_back(d); spent += UNITS[d].cost; } }
    for (int it = 0; it < 200 && out.size() < 14; it++) {
        float tot = 0; for (int d : pool) if (spent + UNITS[d].cost <= budget) tot += W[UNITS[d].cls]; if (tot <= 0) break;
        float r = rnd01(rs) * tot; for (int d : pool) { if (spent + UNITS[d].cost > budget) continue; r -= W[UNITS[d].cls]; if (r <= 0) { out.push_back(d); spent += UNITS[d].cost; break; } }
    }
    std::sort(out.begin(), out.end()); return out;
}

// ---------------------------------------------------------------- battle setup
static void layoutCams();
static void startBattle() {
    int kind = S.mapKind, biome = S.biome;
    if (S.mode == SM_HISTORY) { kind = HIST[S.hist].map; biome = HIST[S.hist].biome; }
    if (biome < 0) { u32 r = S.seed * 31 + 7; biome = (int)(rnd32(r) % 5); if (S.era[0] == E_FUTURE && S.era[1] == E_FUTURE && rnd32(r) % 3 == 0) biome = B_MARS; if (S.era[0] == E_GREATWAR || S.era[1] == E_GREATWAR) biome = B_MUD; }
    B.init(kind, biome, S.seed, S.era[0], S.era[1]);
    for (int s = 0; s < 2; s++) { B.addRegiment(s, hqUnit(S.era[s])); for (int d : S.army[s]) B.addRegiment(s, d); }
    B.finishArmies();
    if (S.mode == SM_HISTORY) {
        const HistBattle& h = HIST[S.hist]; B.sideName[0] = h.sideName[0]; B.sideName[1] = h.sideName[1]; B.histIdx = S.hist; B.holdSide = h.holdSide; B.holdTime = h.holdTime;
        float zf0 = 52, zf1 = 52; if (h.map == MK_THERMOPYLAE) zf0 = 104; if (h.map == MK_HASTINGS) zf1 = 72; if (h.map == MK_SOMME || h.map == MK_KURSK) zf1 = 70; if (h.map == MK_AGINCOURT) zf0 = 58;
        B.autoDeploy(0, zf0, tmin(zf0 - 30, 22.0f)); B.autoDeploy(1, zf1, 18);
    } else { B.autoDeploy(0); B.autoDeploy(1); if (S.mode != SM_ONLINE) { B.sideName[S.me] = "YOU"; B.sideName[1 - S.me] = "ENEMY"; } else { B.sideName[S.me] = "YOU"; B.sideName[1 - S.me] = "OPPONENT"; } }
    if (S.mode == SM_CAMPAIGN) { B.sideName[0] = CP.nat[0].name; Front& f = CP.fronts[S.front]; B.sideName[1] = f.mine && f.att != 0 ? CP.nat[f.att].name : (f.def >= 0 ? CP.nat[f.def].name : "FREE TRIBES"); }
    for (int s = 0; s < 2; s++) { B.ai[s] = S.mode == SM_DEMO || S.mode == SM_WATCH || (S.mode != SM_ONLINE && s != S.me); B.aiLevel[s] = S.mode == SM_DEMO ? 2 : S.aiLevel; }
    if (S.mode == SM_WATCH && S.hist < 0) { B.sideName[0] = "BLUE"; B.sideName[1] = "RED"; }
    if (S.mode == SM_WATCH) { B.ready[0] = B.ready[1] = true; }
    if (S.mode == SM_CAMPAIGN && S.defending) for (auto& r : B.regs) if (r.side == 0) r.entrench = 0.7f;
    S.sel.clear(); S.orderMode = O_ADVANCE; S.cardArmed = -1; S.acc = 0; S.fogT = 0; S.simTick = 0; S.schedTurn = -1; S.stalled = false; S.paused = false; S.menu = false; S.speed = 1; S.dragTok = -1; S.lineDrag = false; S.hoverReg = -1; S.cmds.clear(); S.resultSounded = false; S.msgT = 0; S.startFade = 1;
    S.tabZoom = 1; S.tabFX = 120; S.tabFZ = 120;
    S.camYaw = S.me ? PI : 0; S.camPitch = 0.7f; S.camDist = 105; S.camT = V(120, 0, S.me ? 160.0f : 80.0f);
    SC.build(B, S.me); SC.applyFog(B, S.spectate || S.mode == SM_DEMO);
    A.era = S.era[S.me];
    if (S.mode == SM_ONLINE) NET.beginLockstep();
}
static void startDemo() {
    S = Session(); S.mode = SM_DEMO; S.me = 0; S.spectate = true; S.layout = 0; u32 r = GetTickCount() | 1; S.seed = rnd32(r); int e = rnd32(r) % NERAS; S.era[0] = S.era[1] = e; S.mapKind = MK_RANDOM; S.biome = -1; S.aiLevel = 2;
    S.army[0] = autoArmy(e, 1300, S.seed); S.army[1] = autoArmy(e, 1300, S.seed + 99); startBattle(); B.ready[0] = B.ready[1] = true; S.camDist = 110; S.camPitch = 0.45f; S.camT = V(120, 0, 110);
}
static void queueCmd(Cmd c) {
    c.side = (u8)S.me; if (S.mode == SM_ONLINE) NET.pendingLocal.push_back(c); else S.cmds.push_back(c);
    if (c.kind == CK_DEPLOY) S.tutDeployed = true;
    if (c.kind == CK_ORDER) { S.tutOrder = true; if (c.a == O_ATTACK) S.tutAttack = true; }
}
// AI vs AI: two generals, you just watch (with the whole map revealed)
static void startWatch() {
    u32 r = GetTickCount() | 1; rnd32(r); S = Session(); S.mode = SM_WATCH; S.me = 0; S.spectate = true; S.aiLevel = skAI; S.seed = rnd32(r); S.hist = wHist;
    if (wHist >= 0) {
        const HistBattle& h = HIST[wHist]; S.seed = h.seed; S.era[0] = h.era[0]; S.era[1] = h.era[1]; S.mapKind = h.map; S.biome = h.biome;
        for (int sd = 0; sd < 2; sd++) for (int k = 0; k < 8 && h.army[sd][k].unit; k++) { int u = unitByName(h.army[sd][k].unit); if (u >= 0) for (int n = 0; n < h.army[sd][k].n; n++) S.army[sd].push_back(u); }
        S.mode = SM_HISTORY; startBattle(); S.mode = SM_WATCH; for (int s = 0; s < 2; s++) { B.ai[s] = true; B.aiLevel[s] = S.aiLevel; } B.ready[0] = B.ready[1] = true;
    } else {
        for (int s = 0; s < 2; s++) S.era[s] = wEra[s] >= 0 ? wEra[s] : (int)(rnd32(r) % NERAS);
        S.mapKind = skMap; S.biome = skBiome; S.budget[0] = S.budget[1] = BUDGETS[skBudget];
        S.army[0] = autoArmy(S.era[0], S.budget[0], S.seed + 11); S.army[1] = autoArmy(S.era[1], S.budget[1], S.seed + 29); startBattle();
    }
    S.spectate = true; SC.applyFog(B, true); S.layout = 0; S.camT = V(120, 0, 120); S.camDist = 140; S.camPitch = 0.6f;
}
static void startTutorial() {
    S = Session(); S.mode = SM_TUTORIAL; S.me = 0; S.seed = 20250; S.era[0] = S.era[1] = E_MEDIEVAL; S.mapKind = MK_PLAINS; S.biome = B_TEMPERATE; S.aiLevel = 0;
    const char* mine[] = { "MEN-AT-ARMS", "MEN-AT-ARMS", "PIKEMEN", "LONGBOWMEN", "MOUNTED KNIGHTS" }; const char* theirs[] = { "MEN-AT-ARMS", "MEN-AT-ARMS", "CROSSBOWMEN" };
    for (auto n : mine) S.army[0].push_back(unitByName(n)); for (auto n : theirs) S.army[1].push_back(unitByName(n));
    startBattle(); B.ai[1] = false; B.ready[1] = true; B.sideName[1] = "THE BARON"; S.layout = 0; S.tut = 0;
}

// ---------------------------------------------------------------- orders
static bool selected(int id) { for (int s : S.sel) if (s == id) return true; return false; }
static void orderTo(int type, float x, float z, int target) {
    std::vector<int> regs; for (int id : S.sel) if (!B.regs[id].dead && B.regs[id].side == S.me) regs.push_back(id); if (regs.empty()) return;
    float cx = 0, cz = 0; for (int id : regs) { cx += B.regs[id].cx; cz += B.regs[id].cz; } cx /= regs.size(); cz /= regs.size();
    float dx = x - cx, dz = z - cz, L = sqrtf(dx * dx + dz * dz); float face = L > 1 ? atan2f(dx, dz) : B.regs[regs[0]].face;
    // spread the group across the line, keeping their left-to-right order
    float rx = cosf(face), rz = -sinf(face); std::sort(regs.begin(), regs.end(), [&](int a, int b) { return B.regs[a].cx * rx + B.regs[a].cz * rz < B.regs[b].cx * rx + B.regs[b].cz * rz; });
    float total = 0; for (int id : regs) total += B.halfWidth(B.regs[id]) * 2 + 3; float at = -total * 0.5f;
    for (int id : regs) {
        float w = B.halfWidth(B.regs[id]) * 2 + 3; float off = at + w * 0.5f; at += w;
        Cmd c; memset(&c, 0, sizeof c); c.kind = CK_ORDER; c.reg = (i16)id; c.a = (u8)type; c.target = (i16)target; c.x = x + rx * off * (target >= 0 ? 0 : 1); c.z = z + rz * off * (target >= 0 ? 0 : 1); c.face = face; c.b = 1; queueCmd(c);
    }
    A.play(ERAS[S.era[S.me]].physical ? S_PAPER : S_RADIO, 0.6f);
}
static void orderLine(float x0, float z0, float x1, float z1) {
    std::vector<int> regs; for (int id : S.sel) if (!B.regs[id].dead && B.regs[id].side == S.me) regs.push_back(id); if (regs.empty()) return;
    float dx = x1 - x0, dz = z1 - z0, L = sqrtf(dx * dx + dz * dz); if (L < 1) return; dx /= L; dz /= L;
    S.tutLine = true;
    float face = atan2f(dz, -dx); float fwd = S.me ? -1.0f : 1.0f; if (cosf(face) * fwd < 0) face = wrapAng(face + PI);   // face the enemy's side of the line
    std::sort(regs.begin(), regs.end(), [&](int a, int b) { return B.regs[a].cx * dx + B.regs[a].cz * dz < B.regs[b].cx * dx + B.regs[b].cz * dz; });
    int n = (int)regs.size();
    for (int k = 0; k < n; k++) { float u = n == 1 ? 0.5f : (k + 0.5f) / n; Cmd c; memset(&c, 0, sizeof c); c.kind = CK_ORDER; c.reg = (i16)regs[k]; c.a = (u8)S.orderMode; c.target = -1; c.x = x0 + dx * L * u; c.z = z0 + dz * L * u; c.face = face; c.b = 1; queueCmd(c); }
    A.play(ERAS[S.era[S.me]].physical ? S_PAPER : S_RADIO, 0.6f);
}
static void orderSimple(int type) {
    for (int id : S.sel) { Regiment& r = B.regs[id]; if (r.dead || r.side != S.me) continue; Cmd c; memset(&c, 0, sizeof c); c.kind = CK_ORDER; c.reg = (i16)id; c.a = (u8)type; c.target = -1; c.face = r.face; c.b = 0;
        if (type == O_HOLD) { c.x = -1; c.z = -1; }
        else if (type == O_FALLBACK) { Regiment* hq = B.hqOf(S.me); float fz = S.me ? 1.0f : -1.0f; c.x = hq ? hq->cx + (id % 5 - 2) * 8.0f : r.cx; c.z = hq ? hq->cz - fz * 6 : r.cz + fz * 40; }
        queueCmd(c); }
    A.play(S_PAPER, 0.5f);
}
static void orderForm() { for (int id : S.sel) { Regiment& r = B.regs[id]; if (r.dead || r.side != S.me) continue; Cmd c; memset(&c, 0, sizeof c); c.kind = CK_FORM; c.reg = (i16)id; int f = (r.form + 1) % NFORM; if (B.D(r).cls == C_AIR) f = r.form; c.a = (u8)f; queueCmd(c); } }

// ---------------------------------------------------------------- cameras and layout
static Cam camField, camTable; static bool showField, showTable;
static void layoutCams() {
    int W = R.W, H = R.H; int top = 12;
    showField = S.layout != 2; showTable = S.layout != 1;
    if (st == ST_CAMP_MAP || st == ST_CAMP_FRONTS) { showField = false; showTable = true; }
    int split = (int)(H * 0.56f);
    int fy = top, fh = S.layout == 1 ? H - top : split - top, ty = S.layout == 2 ? top : split, th = H - ty;
    if (st == ST_TITLE || st == ST_HISTORY || st == ST_SKIRMISH || st == ST_ONLINE || st == ST_LOBBY || st == ST_HELP || st == ST_WATCH) { fy = 0; fh = H; showTable = false; showField = true; }
    if (st == ST_CAMP_MAP || st == ST_CAMP_FRONTS) { ty = 0; th = H; }
    // the field: orbiting camera
    float cp = cosf(S.camPitch); vec3 f = V(sinf(S.camYaw) * cp, -sinf(S.camPitch), cosf(S.camYaw) * cp);
    vec3 tgt = V(S.camT.x, B.map.height(S.camT.x, S.camT.z), S.camT.z); vec3 eye = tgt - f * S.camDist; float gh = B.map.height(clampf(eye.x, 0, MAPW), clampf(eye.z, 0, MAPW)); if (eye.y < gh + 3) eye.y = gh + 3;
    camField = makeCam(eye, tgt, 0.9f, 0, fy, W, fh, 0.5f, 900);
    // the table: looking down at the paper from the player's chair
    float aspect = W / (float)tmax(1, th); float back = (0.95f + 1.3f / tmin(aspect, 3.0f)) * S.tabZoom; float side = S.me ? -1.0f : 1.0f;
    vec3 foc = tableP(S.tabFX, S.tabFZ); vec3 at = foc + V(0, 0, -0.16f * side * S.tabZoom), te = at + V(0, back * 1.45f, -back * side);
    if (st == ST_CAMP_MAP || st == ST_CAMP_FRONTS) { at = V(0.3f, 0, 0.05f); te = V(0.3f, 1.9f, -1.25f); }
    camTable = makeCam(te, at, 0.75f, 0, ty, W, th, 0.05f, 20);
}
static bool pickField(float sx, float sy, float& x, float& z) {
    vec3 d = camRay(camField, sx, sy); vec3 p = camField.eye; for (int i = 0; i < 1200; i++) { p = p + d * 0.8f; if (p.x < -50 || p.z < -50 || p.x > MAPW + 50 || p.z > MAPW + 50) { if (p.y < 0) break; continue; } if (p.y < B.map.height(clampf(p.x, 0, MAPW), clampf(p.z, 0, MAPW))) { x = p.x; z = p.z; return x >= 0 && z >= 0 && x <= MAPW && z <= MAPW; } }
    return false;
}
static bool pickTable(float sx, float sy, float& x, float& z) { vec3 d = camRay(camTable, sx, sy); if (d.y > -1e-4f) return false; float t = -camTable.eye.y / d.y; vec3 p = camTable.eye + d * t; x = p.x / TS + 120; z = p.z / TS + 120; return x >= 0 && z >= 0 && x <= MAPW && z <= MAPW; }
static int viewAt(float sx, float sy) { if (showField && inRect(camField.vx, camField.vy, camField.vw, camField.vh)) return 0; if (showTable && inRect(camTable.vx, camTable.vy, camTable.vw, camTable.vh)) return 1; return -1; }
static bool pickWorld(float sx, float sy, float& x, float& z, int& view) { view = viewAt(sx, sy); if (view == 0) return pickField(sx, sy, x, z); if (view == 1) return pickTable(sx, sy, x, z); return false; }
static bool regVisible(const Regiment& r) { return r.side == S.me || r.vis[S.me] || S.spectate || B.phase == Battle::OVER; }
static int regAtScreen(float sx, float sy, int view, bool ownOnly) {
    int best = -1; float bd = 1e9f;
    for (auto& r : B.regs) { if (r.dead || !regVisible(r)) continue; if (ownOnly && r.side != S.me) continue; float px, py; bool ok;
        if (view == 1) { ok = camProject(camTable, tableP(r.cx, r.cz, 0.02f), px, py); float d = (px - sx) * (px - sx) + (py - sy) * (py - sy); if (ok && d < 12 * 12 && d < bd) { bd = d; best = r.id; } }
        else { for (int k = 0; k < r.n; k += tmax(1, r.n / 8)) { Soldier& s = B.sol[r.first + k]; if (!s.alive) continue; ok = camProject(camField, V(s.x, B.map.height(s.x, s.z) + s.alt + 1, s.z), px, py); float d = (px - sx) * (px - sx) + (py - sy) * (py - sy); if (ok && d < 10 * 10 && d < bd) { bd = d; best = r.id; } } } }
    return best;
}

// ---------------------------------------------------------------- drawing the field
static void sky(Pass& P, vec3 top, vec3 bot) { Vtx q[6] = { {{-1,-1,0},{0,0,1},{top.x,top.y,top.z,1}}, {{1,-1,0},{0,0,1},{top.x,top.y,top.z,1}}, {{1,1,0},{0,0,1},{bot.x,bot.y,bot.z,1}}, {{-1,-1,0},{0,0,1},{top.x,top.y,top.z,1}}, {{1,1,0},{0,0,1},{bot.x,bot.y,bot.z,1}}, {{-1,1,0},{0,0,1},{bot.x,bot.y,bot.z,1}} }; P.sky.insert(P.sky.end(), q, q + 6); }
static void ringGlow(Mesh& g, vec3 c, float r, float w, vec3 col, int n = 20) { for (int i = 0; i < n; i++) { float a0 = i * 2 * PI / n, a1 = (i + 0.6f) * 2 * PI / n; vec3 p0 = c + V(cosf(a0) * r, 0, sinf(a0) * r), p1 = c + V(cosf(a1) * r, 0, sinf(a1) * r); g.strip(p0, p1, w, col, 0); } }
static void drawField(Pass& P, float alpha) {
    const BiomeLook& bio = SC.bio; bool all = S.spectate || S.mode == SM_DEMO || B.phase == Battle::OVER;
    P.on = true; P.x = camField.vx; P.y = camField.vy; P.w = camField.vw; P.h = camField.vh; P.vp = camField.vp; P.cam = camField.eye; P.sun = norm(V(0.4f, 0.8f, 0.3f));
    P.fog = bio.fog; P.fogNear = bio.fogNear; P.fogFar = bio.fogFar; if (B.histIdx >= 0 && HIST[B.histIdx].map == MK_EASTING) { P.fog = hex(0xc8a878); P.fogNear = 20; P.fogFar = 110; }
    if (B.era[0] == E_GUNPOWDER || B.era[1] == E_GUNPOWDER) { P.fogNear *= 0.8f; }
    sky(P, bio.sky0, bio.sky1);
    P.world.insert(P.world.end(), SC.terrain.begin(), SC.terrain.end()); P.world.insert(P.world.end(), SC.props.begin(), SC.props.end()); P.world.insert(P.world.end(), SC.water.begin(), SC.water.end());
    Draw& D = SC.D; D.m.o = &P.world; D.g.o = &P.glow; D.m.tex = 0; D.g.tex = 0;
    for (auto& s : SC.scorch) { float y = B.map.height(s.x, s.z) + 0.08f; D.m.quad(V(s.x - s.r, y, s.z - s.r * 0.8f), V(s.x + s.r * 0.8f, y, s.z - s.r), V(s.x + s.r, y, s.z + s.r * 0.8f), V(s.x - s.r * 0.8f, y, s.z + s.r), V(0, 1, 0), bio.dirt * 0.25f, 3); }
    // objectives
    for (int o = 0; o < 3; o++) { const Objective& ob = B.obj[o]; float y = B.map.height(ob.x, ob.z); vec3 col = ob.owner < 0 ? V(0.9f, 0.9f, 0.85f) : SIDE_COL[ob.owner]; D.m.cyl(V(ob.x, y, ob.z), 0.12f, 9, 4, V(0.4f, 0.3f, 0.2f), V(0.4f, 0.3f, 0.2f)); float wv = sinf(g_time * 3 + o) * 0.4f;
        D.m.quad(V(ob.x, y + 9, ob.z), V(ob.x + 3, y + 9 + wv * 0.3f, ob.z + wv), V(ob.x + 3, y + 7 + wv * 0.3f, ob.z + wv), V(ob.x, y + 7, ob.z), V(0, 0, 1), col, 7); ringGlow(D.g, V(ob.x, y + 0.3f, ob.z), 12, 0.35f, col * 0.35f, 28); }
    // soldiers
    float lodDist = 85;
    for (auto& r : B.regs) {
        const UnitDef& d = B.D(r); bool vis = regVisible(r);
        for (int k = 0; k < r.n; k++) {
            const Soldier& s = B.sol[r.first + k]; if (s.fled) continue;
            float x = lerpf(s.px, s.x, alpha), z = lerpf(s.pz, s.z, alpha), alt = lerpf(s.palt, s.alt, alpha);
            if (!s.alive) { if (B.time - s.deadT > 90 || d.cls == C_AIR) continue; if (!vis && !all) { if (!B.canSee(S.me, x, z)) continue; } }
            else if (!vis) continue;
            vec3 p = V(x, B.map.height(x, z) + alt, z); if (!inView(camField, p, 4)) continue;
            float cd = len(p - camField.eye); D.lowDetail = cd > lodDist && (d.flags & F_VEHICLE) == 0; if (cd > 260 && d.model == M_HUMAN) D.lowDetail = true;
            bool moving = fabsf(s.x - s.px) + fabsf(s.z - s.pz) > 0.004f; float act = s.cd > 0 ? clampf(s.cd * 2.0f, 0, 1) : 0; if (d.range > 6 && d.melee > 0 && s.tgt < 0) act = 0;
            bool aim = s.tgt < 0 && r.engaged >= 0 && d.range > 6 && !r.moving;
            if (!s.alive) {
                if (d.flags & F_VEHICLE) { UnitDef w = d; w.col = d.col * 0.25f; w.trim = d.trim * 0.25f; D.unit(w, r.side, p, s.face, 0, 0, false, 0, k, 0, false, 0); if (fmodf(g_time + k * 0.37f, 0.5f) < 0.02f && B.time - s.deadT < 40) SC.add(p + V(0, 2, 0), V(0.3f, 1.5f, 0.2f), 4, 1.2f, V(0.15f, 0.14f, 0.13f), 0); }
                else D.unit(d, r.side, p, s.face, 0, 0, false, 0, k, -1.5f, false, 0);
                continue;
            }
            D.unit(d, r.side, p, s.face, s.anim, act, moving, g_time + k * 0.3f, k + r.id * 7, 0, aim, alt);
            if (r.routing && (k & 3) == 0) D.g.obox(p + V(0, 2.6f, 0), V(1, 0, 0), V(0, 1, 0), V(0, 0, 1), 0.15f, 0.15f, 0.15f, V(1, 1, 1) * (0.5f + 0.5f * sinf(g_time * 8)), 0);
            if (s.hitT > 0 && B.time - s.hitT < 0.15f && (d.flags & F_VEHICLE)) D.g.obox(p + V(0, 1.5f, 0), V(1, 0, 0), V(0, 1, 0), V(0, 0, 1), 0.8f, 0.8f, 0.8f, V(1, 0.8f, 0.4f), 0);
        }
    }
    D.lowDetail = false;
    // selection rings and orders
    for (int id : S.sel) { Regiment& r = B.regs[id]; if (r.dead) continue; float y = B.map.height(r.cx, r.cz) + 0.3f; ringGlow(D.g, V(r.cx, y, r.cz), B.halfWidth(r) + 2, 0.4f, V(0.4f, 0.9f, 0.5f) * 0.6f);
        if (r.pathi * 2 + 1 < (int)r.path.size()) { vec3 a = V(r.cx, y, r.cz); for (size_t k = r.pathi * 2; k + 1 < r.path.size(); k += 2) { vec3 b = V(r.path[k], B.map.height(r.path[k], r.path[k + 1]) + 0.3f, r.path[k + 1]); D.g.strip(a, b, 0.3f, V(0.3f, 0.7f, 0.35f) * 0.5f, 0); a = b; } } }
    if (S.hoverReg >= 0 && !selected(S.hoverReg)) { Regiment& r = B.regs[S.hoverReg]; float y = B.map.height(r.cx, r.cz) + 0.3f; ringGlow(D.g, V(r.cx, y, r.cz), B.halfWidth(r) + 2, 0.3f, (r.side == S.me ? V(0.5f, 0.8f, 1) : V(1, 0.4f, 0.3f)) * 0.5f); }
    for (auto& k : B.cour) { if (k.side != S.me || k.cmd.kind != CK_ORDER || !(k.cmd.x > 0) || k.cmd.target >= 0) continue; float y = B.map.height(k.cmd.x, k.cmd.z) + 0.4f; vec3 e = V(k.cmd.x, y, k.cmd.z); float s = 2.5f; vec3 pc = V(1, 0.8f, 0.3f) * (0.5f + 0.3f * sinf(g_time * 6));
        D.g.strip(e - V(s, 0, s), e + V(s, 0, s), 0.5f, pc, 0); D.g.strip(e + V(-s, 0, s), e + V(s, 0, -s), 0.5f, pc, 0); }
    if (S.lineDrag && S.lineView >= 0) { vec3 a = V(S.lineX0, B.map.height(S.lineX0, S.lineZ0) + 0.5f, S.lineZ0), b = V(S.lineX1, B.map.height(S.lineX1, S.lineZ1) + 0.5f, S.lineZ1); D.g.strip(a, b, 0.8f, V(0.4f, 0.9f, 0.5f) * 0.6f, 0); }
    // couriers: runners, riders, or a radio ping
    for (auto& k : B.cour) {
        if (k.side != S.me && !all && !B.canSee(S.me, k.x, k.z)) continue; vec3 p = V(k.x, B.map.height(k.x, k.z), k.z);
        if (k.radio) { float ph = fmodf(g_time * 1.5f, 1.0f); ringGlow(D.g, p + V(0, 1 + ph * 4, 0), 2 + ph * 6, 0.25f, V(0.3f, 1, 0.6f) * (0.5f * (1 - ph)), 14); continue; }
        int e = B.era[k.side]; UnitDef c = UNITS[hqUnit(e)]; c.weap = W_NONE; c.shield = S_NONE; c.helm = e >= 4 ? H_BICORNE : H_NONE; c.size = 1; c.model = (e >= 2 && e <= 4) ? M_HORSE : M_HUMAN; c.col = V(0.9f, 0.85f, 0.7f);
        float fa = 0; Regiment& r = B.regs[k.reg]; fa = atan2f(r.cx - k.x, r.cz - k.z); D.unit(c, k.side, p, fa, g_time * 6, 0, true, g_time, 3);
        if (k.side == S.me) D.g.obox(p + V(0, 3.2f, 0), V(1, 0, 0), V(0, 1, 0), V(0, 0, 1), 0.25f, 0.25f, 0.25f, V(1, 1, 0.6f) * 0.8f, 0);
    }
    // missiles in flight
    for (auto& p : B.proj) {
        if (p.t < 0) continue; float u = clampf(p.t / p.dur, 0, 1); vec3 a = V(p.sx, p.sy, p.sz), b = V(p.tx, p.ty, p.tz); vec3 pos = mix(a, b, u); pos.y += p.arc * 4 * u * (1 - u);
        float u2 = clampf(u - 0.03f, 0, 1); vec3 prev = mix(a, b, u2); prev.y += p.arc * 4 * u2 * (1 - u2); vec3 dir = norm(pos - prev);
        if (!inView(camField, pos, 4)) continue;
        if (!all && !B.canSee(S.me, pos.x, pos.z) && p.side != S.me) continue;
        switch (p.type) {
        case P_ARROW: case P_BOLT: case P_JAVELIN: { float L = p.type == P_JAVELIN ? 1.6f : 0.9f; D.rod(frameAt(V(0, 0, 0), 0, 1), pos - dir * L * 0.5f, pos + dir * L * 0.5f, 0.04f, V(0.35f, 0.25f, 0.15f)); } break;
        case P_STONE: D.m.cube(pos, 0.1f, 0.1f, 0.1f, V(0.5f, 0.5f, 0.48f)); break;
        case P_BOULDER: D.m.cube(pos, 0.6f, 0.6f, 0.6f, V(0.45f, 0.42f, 0.4f), 4); break;
        case P_BALL: D.m.cube(pos, 0.2f, 0.2f, 0.2f, V(0.1f, 0.1f, 0.1f)); break;
        case P_BOMB: D.m.cube(pos, 0.25f, 0.25f, 0.45f, V(0.2f, 0.2f, 0.18f)); break;
        case P_BULLET: D.g.strip(pos - dir * 1.4f, pos, 0.12f, V(1, 0.9f, 0.5f) * 0.9f, 0); break;
        case P_SHELL: D.g.obox(pos, V(1, 0, 0), V(0, 1, 0), V(0, 0, 1), 0.15f, 0.15f, 0.15f, V(1, 0.7f, 0.3f), 0); break;
        case P_ROCKET: D.g.obox(pos, V(1, 0, 0), V(0, 1, 0), V(0, 0, 1), 0.2f, 0.2f, 0.2f, V(1, 0.8f, 0.4f), 0); if (((int)(g_time * 60) & 1)) SC.add(pos, V(0, 0.4f, 0), 1.2f, 0.4f, V(0.6f, 0.6f, 0.6f), 0); break;
        case P_LASER: { vec3 bb = pos - dir * 4; D.g.strip(bb, pos, 0.25f, V(0.3f, 0.9f, 1.0f), 0); D.g.strip(bb + V(0, 0.1f, 0), pos + V(0, 0.1f, 0), 0.12f, V(0.8f, 1, 1), 0); } break;
        case P_RAIL: D.g.strip(pos - dir * 6, pos, 0.3f, V(0.6f, 0.8f, 1.0f), 0); break;
        case P_PLASMA: D.g.obox(pos, V(1, 0, 0), V(0, 1, 0), V(0, 0, 1), 0.5f, 0.5f, 0.5f, V(1, 0.4f, 0.9f), 0); break;
        case P_FIRE: D.g.obox(pos, V(1, 0, 0), V(0, 1, 0), V(0, 0, 1), 0.35f, 0.35f, 0.35f, V(1, 0.5f, 0.15f), 0); break;
        }
    }
    // smoke, flashes, debris
    for (auto& a : B.smoke) if (fmodf(g_time * 7 + a.x, 1.0f) < 0.3f) { u32 rs = (u32)(g_time * 1000) | 1; float an = rnd01(rs) * 6.28f, rd = sqrtf(rnd01(rs)) * a.r; SC.add(V(a.x + cosf(an) * rd, B.map.height(a.x, a.z) + 1, a.z + sinf(an) * rd), V(0, 0.3f, 0), 6, 3, V(0.82f, 0.82f, 0.8f), 0); }
    for (auto& f : SC.fx) {
        float k = f.life / f.max;
        switch (f.kind) {
        case 0: { vec3 c = mix(f.col * 0.85f, P.fog, 0.25f + 0.5f * (1 - k)); float s = f.size * 0.4f * (0.5f + 0.5f * k); D.m.cube(f.p, s, s, s, c, 1); } break;
        case 1: D.g.obox(f.p, V(1, 0, 0), V(0, 1, 0), V(0, 0, 1), f.size, f.size, f.size, f.col * k, 0); break;
        case 2: case 3: D.m.cube(f.p, f.size, f.size, f.size, f.col, 1); break;
        case 4: case 5: D.g.obox(f.p, V(1, 0, 0), V(0, 1, 0), V(0, 0, 1), f.size, f.size, f.size, f.col * k, 0); break;
        }
    }
}

// ---------------------------------------------------------------- drawing the war table
static void symbol(Mesh& m, vec3 c, float yaw, float w, float d, int cls, vec3 ink) {
    Fr f = frameAt(c, yaw, 1); float y = 0.0006f; auto L = [&](float x0, float z0, float x1, float z1, float t) { m.strip(f.P(x0, y, z0), f.P(x1, y, z1), t, ink, 0); };
    float hw = w * 0.42f, hd = d * 0.38f, t = 0.0035f;
    L(-hw, -hd, hw, -hd, t); L(hw, -hd, hw, hd, t); L(hw, hd, -hw, hd, t); L(-hw, hd, -hw, -hd, t);
    switch (cls) {
    case C_INF: L(-hw, -hd, hw, hd, t); L(-hw, hd, hw, -hd, t); break;
    case C_PIKE: L(-hw, -hd, hw, hd, t); L(-hw, hd, hw, -hd, t); L(0, -hd, 0, hd, t); break;
    case C_RANGED: L(-hw * 0.6f, -hd * 0.5f, 0, hd * 0.6f, t); L(0, hd * 0.6f, hw * 0.6f, -hd * 0.5f, t); L(-hw, -hd, hw, hd, t * 0.6f); break;
    case C_CAV: L(-hw, -hd, hw, hd, t); break;
    case C_SIEGE: m.strip(f.P(-0.01f, y, 0), f.P(0.01f, y, 0), 0.02f, ink, 0); break;
    case C_ARMOR: L(-hw * 0.6f, -hd * 0.5f, hw * 0.6f, -hd * 0.5f, t); L(-hw * 0.6f, hd * 0.5f, hw * 0.6f, hd * 0.5f, t); L(-hw * 0.6f, -hd * 0.5f, -hw * 0.75f, 0, t); L(-hw * 0.75f, 0, -hw * 0.6f, hd * 0.5f, t); L(hw * 0.6f, -hd * 0.5f, hw * 0.75f, 0, t); L(hw * 0.75f, 0, hw * 0.6f, hd * 0.5f, t); break;
    case C_AIR: L(-hw * 0.7f, -hd * 0.6f, hw * 0.7f, hd * 0.6f, t); L(-hw * 0.7f, hd * 0.6f, hw * 0.7f, -hd * 0.6f, t); L(-hw * 0.7f, -hd * 0.6f, -hw * 0.7f, hd * 0.6f, t); L(hw * 0.7f, -hd * 0.6f, hw * 0.7f, hd * 0.6f, t); break;
    case C_HQ: L(-hw, 0, hw, 0, t); break;
    }
}
static void tableProps(Mesh& m, Mesh& g, int style, int era) {
    vec3 wood = style == 0 ? hex(0x6a6058) : style == 3 ? hex(0x20262c) : hex(0x5a3a22);
    m.tex = style == 0 ? 4 : style == 3 ? 0 : 5; m.box(V(-2.2f, -0.12f, -1.7f), V(2.2f, -0.01f, 1.7f), wood, wood * 0.8f); m.tex = 0;
    vec3 rim = style == 3 ? hex(0x30a0c0) : style == 0 ? hex(0x4a3a2a) : hex(0x3a2414);
    float e = 1.26f; m.box(V(-e - 0.04f, 0, -e - 0.04f), V(e + 0.04f, 0.006f, -e), rim, rim); m.box(V(-e - 0.04f, 0, e), V(e + 0.04f, 0.006f, e + 0.04f), rim, rim); m.box(V(-e - 0.04f, 0, -e), V(-e, 0.006f, e), rim, rim); m.box(V(e, 0, -e), V(e + 0.04f, 0.006f, e), rim, rim);
    if (style == 3) { g.strip(V(-e - 0.02f, 0.008f, -e - 0.02f), V(e + 0.02f, 0.008f, -e - 0.02f), 0.01f, V(0.2f, 0.8f, 1.0f), 0); g.strip(V(-e - 0.02f, 0.008f, e + 0.02f), V(e + 0.02f, 0.008f, e + 0.02f), 0.01f, V(0.2f, 0.8f, 1.0f), 0); }
    // things generals leave on tables
    if (era <= E_GUNPOWDER) { m.cyl(V(1.65f, 0, -1.1f), 0.06f, 0.05f, 8, hex(0x9a7a30), hex(0x8a6a28)); m.cyl(V(1.65f, 0.05f, -1.1f), 0.03f, 0.22f, 6, hex(0xe8e0c8), hex(0xe0d8c0)); float fl = 0.04f + 0.01f * sinf(g_time * 13); g.gem(V(1.65f, 0.3f, -1.1f), 0.015f, fl, 0.01f, 5, V(1, 0.75f, 0.3f), 0, 0); }
    if (era == E_STONE) { for (int k = 0; k < 5; k++) m.gem(V(1.5f + (k % 2) * 0.12f, 0.02f, 0.6f + k * 0.1f), 0.04f, 0.03f, 0.01f, 5, hex(0x8a8078), k, 4); m.cyl(V(-1.6f, 0, 0.9f), 0.14f, 0.12f, 8, hex(0x8a5a3a), hex(0x6a4028)); }
    if (era >= E_CLASSICAL && era <= E_GUNPOWDER) { m.cyl(V(-1.6f, 0, -1.0f), 0.05f, 0.07f, 6, hex(0x202020), hex(0x181818)); m.box(V(-1.62f, 0.07f, -1.02f), V(-1.6f, 0.28f, -0.98f), hex(0xe0e0e0), hex(0xd0d0d0)); }
    if (era >= E_GUNPOWDER && era <= E_WW2) { m.cyl(V(-1.6f, 0, 0.6f), 0.12f, 0.02f, 12, hex(0xb08a30), hex(0x9a7428)); g.strip(V(-1.6f, 0.025f, 0.6f), V(-1.6f + 0.08f * sinf(g_time * 0.3f), 0.025f, 0.6f + 0.08f * cosf(g_time * 0.3f)), 0.008f, V(0.9f, 0.2f, 0.1f), 0); }
    if (era == E_GREATWAR || era == E_WW2) { m.box(V(1.4f, 0, 0.5f), V(1.75f, 0.12f, 0.75f), hex(0x2a2a26), hex(0x222220)); m.box(V(1.45f, 0.12f, 0.55f), V(1.7f, 0.16f, 0.7f), hex(0x1a1a18), hex(0x1a1a18)); if (era == E_WW2) { g.strip(V(1.5f, 0.125f, 0.5f), V(1.56f, 0.125f, 0.5f), 0.02f, V(1, 0.6f, 0.2f) * (0.5f + 0.5f * sinf(g_time * 2)), 0); } }
    if (era == E_WW2) { m.box(V(-1.9f, 0.002f, -0.3f), V(-1.4f, 0.006f, -0.27f), hex(0x6a4a2a), hex(0x6a4a2a)); m.box(V(-1.42f, 0.002f, -0.36f), V(-1.38f, 0.006f, -0.2f), hex(0x6a4a2a), hex(0x6a4a2a)); }
    if (era == E_MODERN) { m.cyl(V(1.6f, 0, -0.9f), 0.06f, 0.14f, 8, hex(0x2a2a2a), hex(0xd8d8d8)); m.box(V(1.35f, 0, 0.4f), V(1.85f, 0.03f, 0.75f), hex(0x202020), hex(0x181818)); g.strip(V(1.4f, 0.032f, 0.58f), V(1.8f, 0.032f, 0.58f), 0.25f, V(0.1f, 0.3f, 0.2f), 0); }
    if (era == E_FUTURE) { for (int k = 0; k < 4; k++) { float a = k * PI / 2 + g_time * 0.2f; g.strip(V(cosf(a) * 1.5f, 0.01f, sinf(a) * 1.5f), V(cosf(a) * 1.7f, 0.01f, sinf(a) * 1.7f), 0.02f, V(0.2f, 0.7f, 1.0f) * 0.5f, 0); } }
}
static void drawTable(Pass& P) {
    bool all = S.spectate || S.mode == SM_DEMO || B.phase == Battle::OVER; int style = SC.paperStyle; int era = B.era[S.me];
    P.on = true; P.x = camTable.vx; P.y = camTable.vy; P.w = camTable.vw; P.h = camTable.vh; P.vp = camTable.vp; P.cam = camTable.eye; P.sun = norm(V(-0.3f, 0.9f, -0.35f));
    vec3 room = style == 3 ? hex(0x05080c) : style == 0 ? hex(0x1a120c) : hex(0x16100a); P.fog = room; P.fogNear = 30; P.fogFar = 40; sky(P, room * 1.4f, room * 0.6f);
    P.world.insert(P.world.end(), SC.paper.begin(), SC.paper.end());
    Mesh m; m.o = &P.world; Mesh g; g.o = &P.glow; tableProps(m, g, style, era);
    vec3 ink = style == 3 ? V(0.3f, 0.9f, 1.0f) : V(0.15f, 0.1f, 0.06f);
    // deployment zones
    if (B.phase == Battle::DEPLOY) { float z0 = S.me ? MAPW - 70 : 0, z1 = S.me ? MAPW : 70; vec3 c = V(0.2f, 0.4f, 0.9f) * 0.25f; g.quad(tableP(0, z0, 0.006f), tableP(MAPW, z0, 0.006f), tableP(MAPW, z1, 0.006f), tableP(0, z1, 0.006f), V(0, 1, 0), c, 0); }
    // objectives: pins with paper flags
    for (int o = 0; o < 3; o++) { const Objective& ob = B.obj[o]; vec3 p = tableP(ob.x, ob.z); vec3 col = ob.owner < 0 ? V(0.95f, 0.95f, 0.9f) : SIDE_COL[ob.owner]; m.cyl(p, 0.004f, 0.09f, 4, V(0.6f, 0.6f, 0.6f), V(0.6f, 0.6f, 0.6f)); m.quad(p + V(0, 0.09f, 0), p + V(0.05f, 0.085f, 0), p + V(0.05f, 0.06f, 0), p + V(0, 0.065f, 0), V(0, 0, -1), col, 1);
        if (ob.prog != 0 && ob.owner < 0) { m.box(p + V(-0.03f, 0.001f, -0.02f), p + V(-0.03f + 0.06f * fabsf(ob.prog), 0.004f, -0.014f), SIDE_COL[ob.prog < 0 ? 0 : 1], SIDE_COL[ob.prog < 0 ? 0 : 1]); }
        for (int k = 0; k < 24; k += 2) { float a0 = k * PI / 12, a1 = (k + 1) * PI / 12; m.strip(tableP(ob.x + cosf(a0) * 12, ob.z + sinf(a0) * 12, 0.0052f), tableP(ob.x + cosf(a1) * 12, ob.z + sinf(a1) * 12, 0.0052f), 0.004f, ink, 0); } }
    // card effects marked on the map
    for (auto& a : B.recon) if (a.side == S.me || all) for (int k = 0; k < 32; k += 2) { float a0 = k * PI / 16, a1 = (k + 1) * PI / 16; g.strip(tableP(a.x + cosf(a0) * a.r, a.z + sinf(a0) * a.r, 0.006f), tableP(a.x + cosf(a1) * a.r, a.z + sinf(a1) * a.r, 0.006f), 0.006f, V(0.3f, 0.8f, 0.4f) * 0.5f, 0); }
    for (auto& a : B.smoke) m.cyl(tableP(a.x, a.z), a.r * TS, 0.006f, 12, V(0.7f, 0.7f, 0.68f), V(0.6f, 0.6f, 0.58f));
    for (auto& s : B.strikes) if (s.side == S.me) { vec3 p = tableP(s.x, s.z, 0.006f); g.strip(p - V(0.01f, 0, 0.01f), p + V(0.01f, 0, 0.01f), 0.004f, V(1, 0.3f, 0.1f), 0); g.strip(p - V(-0.01f, 0, 0.01f), p + V(-0.01f, 0, 0.01f), 0.004f, V(1, 0.3f, 0.1f), 0); }
    // couriers: little pawns crossing the map
    for (auto& k : B.cour) { if (k.side != S.me) continue; vec3 p = tableP(k.x, k.z); if (k.radio) { float ph = fmodf(g_time * 2, 1); for (int q = 0; q < 12; q += 2) { float a0 = q * PI / 6, a1 = (q + 1) * PI / 6; g.strip(p + V(cosf(a0) * 0.03f * (0.5f + ph), 0.01f, sinf(a0) * 0.03f * (0.5f + ph)), p + V(cosf(a1) * 0.03f * (0.5f + ph), 0.01f, sinf(a1) * 0.03f * (0.5f + ph)), 0.003f, V(0.3f, 1, 0.5f) * (1 - ph), 0); } }
        else { m.cyl(p, 0.012f, 0.025f, 6, V(0.95f, 0.92f, 0.85f), V(0.9f, 0.88f, 0.8f), 0, 1, 0.006f); m.gem(p + V(0, 0.035f, 0), 0.01f, 0.01f, 0.01f, 5, V(0.95f, 0.92f, 0.85f), 0, 1); Regiment& r = B.regs[k.reg]; for (int q = 0; q < 10; q++) { float u0 = q / 10.0f, u1 = (q + 0.5f) / 10.0f; m.strip(tableP(lerpf(k.x, r.cx, u0), lerpf(k.z, r.cz, u0), 0.0055f), tableP(lerpf(k.x, r.cx, u1), lerpf(k.z, r.cz, u1), 0.0055f), 0.0025f, V(0.4f, 0.4f, 0.4f), 0); } } }
    // orders still on their way: a dashed pencil line to where they will go, so you see the order at once
    for (auto& k : B.cour) { if (k.side != S.me || k.cmd.kind != CK_ORDER) continue; Regiment& r = B.regs[k.reg]; float tx = k.cmd.x, tz = k.cmd.z;
        if (k.cmd.target >= 0 && k.cmd.target < (int)B.regs.size()) { const Regiment& t = B.regs[k.cmd.target]; tx = t.vis[S.me] ? t.cx : t.seenX; tz = t.vis[S.me] ? t.cz : t.seenZ; }
        if (!(tx > 0)) continue; vec3 pc = k.cmd.a == O_ATTACK ? V(1, 0.3f, 0.2f) : V(1, 0.8f, 0.3f);
        for (int q = 0; q < 16; q += 2) { float u0 = q / 16.0f, u1 = (q + 1) / 16.0f; g.strip(tableP(lerpf(r.cx, tx, u0), lerpf(r.cz, tz, u0), 0.007f), tableP(lerpf(r.cx, tx, u1), lerpf(r.cz, tz, u1), 0.007f), 0.005f, pc * 0.8f, 0); }
        vec3 e = tableP(tx, tz, 0.007f); g.strip(e - V(0.012f, 0, 0.012f), e + V(0.012f, 0, 0.012f), 0.004f, pc, 0); g.strip(e + V(-0.012f, 0, 0.012f), e + V(0.012f, 0, -0.012f), 0.004f, pc, 0); }
    // tokens
    for (auto& r : B.regs) {
        if (r.dead) continue; const UnitDef& d = B.D(r); bool mine = r.side == S.me; bool vis = mine || r.vis[S.me] || all; bool ghost = !vis && r.everSeen && B.time - r.seenT < 90;
        if (!vis && !ghost) continue;
        float x = vis ? r.cx : r.seenX, z = vis ? r.cz : r.seenZ; float face = r.face; bool sel = selected(r.id);
        float w = d.cls == C_HQ ? 0.06f : (r.form == FM_COLUMN ? 0.07f : 0.13f), dp = d.cls == C_HQ ? 0.06f : (r.form == FM_COLUMN ? 0.11f : 0.06f), h = 0.032f;
        float lift = sel ? 0.012f + 0.004f * sinf(g_time * 5) : 0; if (S.dragTok == r.id) { x = S.dragX; z = S.dragZ; lift = 0.03f; }
        vec3 base = tableP(x, z, lift);
        vec3 col = style == 0 ? (r.side == 0 ? hex(0x8a8a90) : hex(0x6a4a3a)) : SIDE_COL[r.side] * (style == 3 ? 0.6f : 0.85f);
        if (style == 0) col = r.side == S.me ? hex(0xd8d4c8) : hex(0x5a3a2a);
        Fr f = frameAt(base, face, 1);
        if (r.routing) f = f.rolled(1.2f);   // a routed regiment is knocked over
        Mesh& mm = (style == 3 || ghost) ? g : m; vec3 cc = ghost ? col * 0.25f : (style == 3 ? col * 0.8f : col);
        if (style == 0 && !ghost) { m.gem(f.P(0, h * 0.4f, 0), w * 0.45f, h * 0.9f, 0.002f, 6, cc, r.id, 4); }
        else mm.obox(f.P(0, h * 0.5f, 0), f.ax, f.ay, f.az, w * 0.5f, h * 0.5f, dp * 0.5f, cc, style == 3 || ghost ? 0 : 5);
        if (!ghost) {
            vec3 sym = style == 3 ? V(0.8f, 1, 1) : style == 0 ? V(0.1f, 0.06f, 0.04f) : V(0.96f, 0.95f, 0.9f);
            if (!r.routing) { Mesh& sm = style == 3 ? g : m; symbol(sm, f.P(0, h + 0.0004f, 0), face, w, dp, d.cls, sym); }
            // strength along the front edge
            float fr = r.alive / (float)r.n; m.obox(f.P(-w * 0.5f * (1 - fr), h * 0.3f, dp * 0.5f + 0.002f), f.ax, f.ay, f.az, w * 0.5f * fr, h * 0.12f, 0.002f, fr > 0.5f ? V(0.3f, 0.8f, 0.3f) : fr > 0.25f ? V(0.9f, 0.7f, 0.2f) : V(0.9f, 0.2f, 0.1f), 0);
            if (d.cls == C_HQ) { m.cyl(f.P(0, h, 0), 0.003f, 0.08f, 4, V(0.5f, 0.4f, 0.3f), V(0.5f, 0.4f, 0.3f)); m.quad(f.P(0, h + 0.08f, 0), f.P(0.045f, h + 0.075f, 0), f.P(0.045f, h + 0.05f, 0), f.P(0, h + 0.055f, 0), f.az * -1, SIDE_COL[r.side], 1); }
            if (sel) { for (int k = 0; k < 16; k += 2) { float a0 = k * PI / 8, a1 = (k + 1) * PI / 8; float rr = w * 0.75f; g.strip(base + V(cosf(a0) * rr, 0.003f - lift, sinf(a0) * rr), base + V(cosf(a1) * rr, 0.003f - lift, sinf(a1) * rr), 0.006f, V(0.4f, 1, 0.5f) * 0.8f, 0); } }
            if (r.pending && mine) g.obox(f.P(0, h + 0.03f + 0.005f * sinf(g_time * 6), 0), V(1, 0, 0), V(0, 1, 0), V(0, 0, 1), 0.006f, 0.006f, 0.006f, V(1, 1, 0.5f), 0);
            if (r.engaged >= 0 && (mine || all)) { const Regiment& t = B.regs[r.engaged]; if (regVisible(t)) { vec3 a = tableP(r.cx, r.cz, 0.0058f), b = tableP(t.cx, t.cz, 0.0058f); g.strip(a, mix(a, b, 0.8f), 0.003f, V(1, 0.3f, 0.2f) * 0.5f, 0); } }
        }
        // pencilled arrows to where they are going
        if (mine && r.pathi * 2 + 1 < (int)r.path.size()) { vec3 a = tableP(r.cx, r.cz, 0.0056f); vec3 pc = style == 3 ? V(0.3f, 0.9f, 1) : V(0.65f, 0.12f, 0.1f); Mesh& am = style == 3 ? g : m;
            for (size_t k = r.pathi * 2; k + 1 < r.path.size(); k += 2) { vec3 b = tableP(r.path[k], r.path[k + 1], 0.0056f); am.strip(a, b, 0.006f, pc, 0); a = b; }
            vec3 endp = a; vec3 prev = r.path.size() >= 4 ? tableP(r.path[r.path.size() - 4], r.path[r.path.size() - 3], 0.0056f) : tableP(r.cx, r.cz, 0.0056f); vec3 dd = norm(endp - prev); vec3 sd = V(-dd.z, 0, dd.x);
            am.tri(endp + dd * 0.025f, endp + sd * 0.018f, endp - sd * 0.018f, V(0, 1, 0), pc, 0); }
    }
    if (S.lineDrag && S.lineView >= 0) { g.strip(tableP(S.lineX0, S.lineZ0, 0.008f), tableP(S.lineX1, S.lineZ1, 0.008f), 0.008f, V(0.3f, 1, 0.4f) * 0.7f, 0); }
    // aiming a command card
    if (S.cardArmed >= 0) { float x, z; int v; if (pickWorld(mx, my, x, z, v)) { const CardDef& c = CARDS[era][S.cardArmed]; float rr = tmax(c.radius, 4.0f); for (int k = 0; k < 32; k += 2) { float a0 = k * PI / 16, a1 = (k + 1) * PI / 16; g.strip(tableP(x + cosf(a0) * rr, z + sinf(a0) * rr, 0.008f), tableP(x + cosf(a1) * rr, z + sinf(a1) * rr, 0.008f), 0.008f, V(1, 0.5f, 0.2f), 0); } } }
}

// ---------------------------------------------------------------- sim stepping and events
static int g_sounds = 0;   // sounds started this frame, however many sim steps ran
static void handleEvents() {
    int& sounds = g_sounds; vec3 ct = V(S.camT.x, 0, S.camT.z); bool all = S.spectate || S.mode == SM_DEMO;
    auto vol = [&](float x, float z, float base) { float dx = x - ct.x, dz = z - ct.z; float d = sqrtf(dx * dx + dz * dz) + S.camDist * 0.6f; return base * clampf(60.0f / d, 0.03f, 1.0f); };
    auto pan = [&](float x, float z) { float sx, sy; if (camProject(camField, V(x, B.map.height(x, z), z), sx, sy)) return clampf((sx / tmax(1, R.W)) * 2 - 1, -1, 1) * 0.7f; return 0.0f; };
    float in = 0; u32 rs = (u32)(g_time * 7919) | 1;
    for (auto& e : B.ev) {
        vec3 p = V(e.x, e.y, e.z); bool seen = all || e.side == S.me || B.canSee(S.me, e.x, e.z);
        switch (e.kind) {
        case EV_FIRE: in += 0.02f; if (!seen) break;
            if (e.a == P_BULLET || e.a == P_BALL || e.a == P_SHELL) { SC.add(p + V(0, 0.2f, 0), V(0, 0, 0), 0.08f, e.a == P_BULLET ? 0.25f : 0.8f, V(1, 0.85f, 0.5f), 1); if (B.era[e.side] <= E_GUNPOWDER || e.a != P_BULLET) SC.add(p, V(rndr(rs, -0.5f, 0.5f), 0.5f, rndr(rs, -0.5f, 0.5f)), B.era[e.side] <= E_GUNPOWDER ? 5.0f : 1.5f, B.era[e.side] <= E_GUNPOWDER ? 0.8f : 0.4f, V(0.85f, 0.85f, 0.82f), 0); }
            if (e.a == P_ROCKET || e.a == P_RAIL) SC.add(p, V(0, 0.4f, 0), 2.5f, 0.8f, V(0.7f, 0.7f, 0.68f), 0);
            if (sounds < 6) { int snd = -1; float g = 0.35f, rate = rndr(rs, 0.9f, 1.1f);
                switch (e.a) { case P_ARROW: case P_BOLT: snd = S_ARROW; g = 0.25f; break; case P_STONE: snd = S_SLING; g = 0.25f; break; case P_JAVELIN: snd = S_ARROW; rate = 0.7f; break; case P_BULLET: snd = B.era[e.side] <= E_GUNPOWDER ? S_MUSKET : (UNITS[B.regs[e.b].def].rof > 2 ? S_MG : S_RIFLE); g = 0.3f; break;
                    case P_BALL: snd = S_CANNON; g = 0.7f; break; case P_SHELL: snd = S_CANNON; g = 0.6f; rate = 1.2f; break; case P_ROCKET: snd = S_ROCKET; break; case P_LASER: snd = S_LASER; g = 0.3f; break; case P_PLASMA: snd = S_PLASMA; break; case P_RAIL: snd = S_RAIL; break; case P_BOULDER: snd = S_THUD; rate = 0.6f; break; case P_BOMB: snd = S_SIREN; g = 0.3f; break; }
                if (snd >= 0 && rnd01(rs) < (e.a == P_BULLET ? 0.25f : 0.8f)) { A.play(snd, vol(e.x, e.z, g), rate, pan(e.x, e.z)); sounds++; } }
            break;
        case EV_IMPACT: { in += 0.05f; if (!seen) break; float sp = e.b / 10.0f; bool big = e.a == P_SHELL || e.a == P_BOMB || e.a == P_ROCKET || e.a == P_BALL || e.a == P_BOULDER || e.a == P_PLASMA || e.a == P_RAIL || e.a == P_FIRE || (e.a == P_LASER && sp > 1);
            if (big && sp > 0.5f) { SC.explosion(p, tmax(1.0f, sp), rs, true, e.a); if (sounds < 8) { A.play(sp > 6 ? S_BIGBOOM : S_BOOM, vol(e.x, e.z, sp > 6 ? 1.0f : 0.6f), rndr(rs, 0.85f, 1.15f), pan(e.x, e.z)); sounds++; } }
            else if (e.a == P_BALL) { SC.add(p, V(0, 2, 0), 0.6f, 0.3f, SC.bio.dirt, 2); }
            else if (e.a == P_BULLET && e.b == 0 && rnd01(rs) < 0.3f) SC.add(p + V(0, 0.1f, 0), V(0, 1.5f, 0), 0.4f, 0.12f, SC.bio.dirt, 2);
        } break;
        case EV_DEATH: { in += 0.1f; if (!seen) break; const UnitDef& d = UNITS[e.a];
            if (d.flags & F_VEHICLE) { SC.explosion(p, d.cls == C_AIR ? 2.5f : 3.5f, rs, false, P_SHELL); A.play(S_BOOM, vol(e.x, e.z, 0.8f), 0.8f, pan(e.x, e.z)); }
            else if (d.cls == C_AIR) { SC.explosion(p, 1.5f, rs, false, P_SHELL); }
            else { int n = d.flags & F_BEAST ? 10 : 4; for (int i = 0; i < n; i++) SC.add(p + V(0, 1.2f, 0), V(rndr(rs, -2, 2), rndr(rs, 1, 4), rndr(rs, -2, 2)), 1.5f, 0.07f, V(0.55f, 0.05f, 0.04f), 3); if ((d.flags & F_BEAST) && sounds < 8) { A.play(S_CRY, vol(e.x, e.z, 0.6f), 0.5f, pan(e.x, e.z)); sounds++; } else if (rnd01(rs) < 0.12f && sounds < 8) { A.play(S_CRY, vol(e.x, e.z, 0.25f), rndr(rs, 0.9f, 1.3f), pan(e.x, e.z)); sounds++; } }
        } break;
        case EV_MELEE: in += 0.03f; if (seen && sounds < 8 && rnd01(rs) < 0.15f) { A.play(e.b == M_MAMMOTH || e.b == M_ELEPHANT || e.b == M_MECH ? S_THUD : S_CLASH, vol(e.x, e.z, 0.35f), rndr(rs, 0.8f, 1.25f), pan(e.x, e.z)); sounds++; } break;
        case EV_CHARGE: if (seen && sounds++ < 8) A.play(B.era[e.side] >= E_GUNPOWDER ? S_BUGLE : S_HORN, vol(e.x, e.z, 0.6f), 1, pan(e.x, e.z)); break;
        case EV_ORDER: break;
        case EV_COURIER_DEAD: if (e.side == S.me) { A.play(S_CRY, 0.4f, 1.1f); flash("A MESSENGER WAS KILLED. ORDERS LOST."); } break;
        case EV_CAPTURE: A.play(S_CAPTURE, 0.6f); break;
        case EV_CARD: if (e.side == S.me || all) { A.play(e.a <= E_MEDIEVAL ? S_HORN : S_RADIO, 0.6f); } break;
        case EV_RALLY: A.play(S_DRUM, 0.5f); break;
        case EV_ROUT: break;
        case EV_WIN: break;
        }
    }
    A.intensity = clampf(A.intensity * 0.995f + in * 0.05f, 0, 1);
}
static void netSend() { if (S.mode != SM_ONLINE) return; double now = g_time; if (now - NET.lastSend > 0.03) { int ht = (int)NET.localHash.size() - 1; NET.sendTurns(ht, ht >= 0 ? NET.localHash[ht] : 0); NET.lastSend = now; } }
static void stepSim(float dt) {
    if (S.mode == SM_ONLINE) {
        if (!NET.poll(g_time)) { if (B.phase != Battle::OVER) { flash("CONNECTION LOST"); B.winner = S.me; B.phase = Battle::OVER; B.log(-1, 1, "THE OPPONENT HAS LEFT THE FIELD"); } }
        S.acc += dt; int steps = 0; S.stalled = false;
        while (S.acc >= DT && steps < 6) {
            std::vector<Cmd> cmds;
            if (S.simTick % TURN_TICKS == 0) {
                int T = S.simTick / TURN_TICKS;
                if (S.schedTurn < T) { NET.scheduleLocal(T); NET.noteHash(T, B.hash()); S.schedTurn = T; }
                if (!NET.ready(T)) { S.stalled = true; break; }
                const std::vector<Cmd>& mine = NET.local[T]; const std::vector<Cmd>& theirs = NET.remote[T];
                if (S.me == 0) { cmds = mine; cmds.insert(cmds.end(), theirs.begin(), theirs.end()); } else { cmds = theirs; cmds.insert(cmds.end(), mine.begin(), mine.end()); }
                for (auto& c : cmds) { if (&c - &cmds[0] < (S.me == 0 ? (int)mine.size() : (int)theirs.size())) c.side = 0; else c.side = 1; }
            }
            B.step(cmds); S.simTick++; S.acc -= DT; steps++; handleEvents();
        }
        if (S.acc > 0.5) S.acc = 0.5;
        netSend(); return;
    }
    if (S.paused || S.menu) return;
    S.acc += dt * S.speed; int steps = 0;
    while (S.acc >= DT && steps < 10) { B.step(S.cmds); S.cmds.clear(); S.acc -= DT; steps++; handleEvents(); }
    if (S.acc > DT * 2) S.acc = 0;
}

// ---------------------------------------------------------------- battle input and HUD
static void battleInput() {
    if (S.mode == SM_DEMO) return;
    bool over = overUI(); float wx, wz; int view; bool hit = pickWorld(mx, my, wx, wz, view);
    S.hoverReg = (!over && view >= 0) ? regAtScreen(mx, my, view, false) : -1;
    bool deploy = B.phase == Battle::DEPLOY;
    if (B.phase == Battle::OVER || S.spectate) { if (mPress[0] && !over && S.hoverReg >= 0) { S.sel.clear(); S.sel.push_back(S.hoverReg); } return; }
    // left button: select, box-select, or drag a token while deploying
    if (mPress[0] && !over && !clickedUI) {
        if (S.cardArmed >= 0) { if (hit) { Cmd c; memset(&c, 0, sizeof c); c.kind = CK_CARD; c.a = (u8)S.cardArmed; c.x = wx; c.z = wz; c.reg = -1; queueCmd(c); } else flash("AIM THE CARD AT THE MAP OR THE FIELD"); S.cardArmed = -1; pressUI[0] = true; }
        else if (deploy && S.hoverReg >= 0 && B.regs[S.hoverReg].side == S.me) { S.dragTok = S.hoverReg; S.dragX = B.regs[S.hoverReg].cx; S.dragZ = B.regs[S.hoverReg].cz; if (!key(VK_SHIFT) && !selected(S.hoverReg)) S.sel.clear(); if (!selected(S.hoverReg)) S.sel.push_back(S.hoverReg); }
    }
    if (S.dragTok >= 0) { if (hit) { S.dragX = wx; S.dragZ = wz; } if (mRel[0] || !mDown[0]) { float dx = mx - pressX[0], dy = my - pressY[0]; if (dx * dx + dy * dy > 16) { if (B.inDeployZone(S.me, S.dragZ)) { Cmd c; memset(&c, 0, sizeof c); c.kind = CK_DEPLOY; c.reg = (i16)S.dragTok; c.x = S.dragX; c.z = S.dragZ; c.face = S.me ? PI : 0; queueCmd(c); A.play(S_PAPER, 0.6f); } else flash("KEEP THE ARMY INSIDE THE BLUE DEPLOYMENT ZONE"); } S.dragTok = -1; } return; }
    // deploying: right-click puts the selected tokens down there
    if (deploy && mPress[1] && !over && hit) {
        std::vector<int> regs; for (int id : S.sel) if (B.regs[id].side == S.me) regs.push_back(id);
        if (regs.empty()) flash("SELECT A TOKEN FIRST (LEFT-CLICK IT)");
        else if (!B.inDeployZone(S.me, wz)) flash("KEEP THE ARMY INSIDE THE BLUE DEPLOYMENT ZONE");
        else { float total = 0; for (int id : regs) total += B.halfWidth(B.regs[id]) * 2 + 3; float at = -total * 0.5f;
            for (int id : regs) { float w = B.halfWidth(B.regs[id]) * 2 + 3; Cmd c; memset(&c, 0, sizeof c); c.kind = CK_DEPLOY; c.reg = (i16)id; c.x = clampf(wx + at + w * 0.5f, 4, MAPW - 4); c.z = wz; c.face = S.me ? PI : 0; queueCmd(c); at += w; }
            A.play(S_PAPER, 0.6f); }
        return;
    }
    if (mRel[0] && !clickedUI && !over && !pressUI[0] && view >= 0) {
        float dx = mx - pressX[0], dy = my - pressY[0];
        if (dx * dx + dy * dy > 36 && viewAt(pressX[0], pressY[0]) == view) {
            float x0 = tmin(mx, pressX[0]), x1 = tmax(mx, pressX[0]), y0 = tmin(my, pressY[0]), y1 = tmax(my, pressY[0]); if (!key(VK_SHIFT)) S.sel.clear();
            for (auto& r : B.regs) { if (r.dead || r.side != S.me) continue; float sx, sy; vec3 p = view == 1 ? tableP(r.cx, r.cz, 0.02f) : V(r.cx, B.map.height(r.cx, r.cz) + 1, r.cz); if (camProject(view == 1 ? camTable : camField, p, sx, sy) && sx >= x0 && sx <= x1 && sy >= y0 && sy <= y1 && !selected(r.id)) S.sel.push_back(r.id); }
        } else {
            int id = regAtScreen(mx, my, view, false);
            if (id >= 0 && B.regs[id].side == S.me) { if (key(VK_SHIFT)) { if (selected(id)) S.sel.erase(std::find(S.sel.begin(), S.sel.end(), id)); else S.sel.push_back(id); } else { S.sel.clear(); S.sel.push_back(id); } A.play(S_CLICK, 0.4f, 0.8f); }
            else if (id >= 0) { /* clicking an enemy only inspects it */ }
            else if (!key(VK_SHIFT)) S.sel.clear();
        }
    }
    // right button: orders. Drag to draw the line they should form on.
    if (mPress[1] && S.cardArmed >= 0) { S.cardArmed = -1; return; }
    if (mPress[1] && !over && hit && !deploy) {
        bool any = false; for (int id : S.sel) if (!B.regs[id].dead && B.regs[id].side == S.me) any = true;
        if (!any) flash("SELECT A REGIMENT FIRST: LEFT-CLICK ITS TOKEN OR ITS SOLDIERS");
        else { S.lineDrag = true; S.lineView = view; S.lineX0 = S.lineX1 = wx; S.lineZ0 = S.lineZ1 = wz; }
    }
    if (S.lineDrag) { if (hit && view == S.lineView) { S.lineX1 = wx; S.lineZ1 = wz; } if (mRel[1] || !mDown[1]) { S.lineDrag = false; float L = sqrtf((S.lineX1 - S.lineX0) * (S.lineX1 - S.lineX0) + (S.lineZ1 - S.lineZ0) * (S.lineZ1 - S.lineZ0));
            float pdx = mx - pressX[1], pdy = my - pressY[1]; bool dragged = pdx * pdx + pdy * pdy > 100 && L > 6;
            S.orderMode = key(VK_CONTROL) ? O_MARCH : O_ADVANCE;
            if (dragged) orderLine(S.lineX0, S.lineZ0, S.lineX1, S.lineZ1);
            else { int id = regAtScreen(pressX[1], pressY[1], S.lineView, false); if (id >= 0 && B.regs[id].side != S.me) { orderTo(O_ATTACK, B.regs[id].cx, B.regs[id].cz, id); flash("ATTACK ORDERED. THE MESSENGER IS ON HIS WAY."); } else orderTo(S.orderMode, S.lineX0, S.lineZ0, -1); } } }
}
static void battleKeys(int k) {
    if (k == VK_ESCAPE) { if (S.cardArmed >= 0) S.cardArmed = -1; else if (S.mode == SM_DEMO) {} else S.menu = !S.menu; return; }
    if (k == VK_TAB) { S.layout = (S.layout + 1) % 3; return; }
    if (S.mode == SM_DEMO) return;
    if (k == 'P' && S.mode != SM_ONLINE) S.paused = !S.paused;
    if ((k == VK_OEM_PLUS || k == VK_ADD) && S.mode != SM_ONLINE) S.speed = tmin(4.0f, S.speed * 2);
    if ((k == VK_OEM_MINUS || k == VK_SUBTRACT) && S.mode != SM_ONLINE) S.speed = tmax(0.5f, S.speed * 0.5f);
    if (k == VK_SPACE && !S.sel.empty()) { Regiment& r = B.regs[S.sel[0]]; S.camT = V(r.cx, 0, r.cz); }
    if (k == VK_RETURN && B.phase == Battle::DEPLOY) { Cmd c; memset(&c, 0, sizeof c); c.kind = CK_READY; queueCmd(c); }
    // Ctrl+A: the whole army. 1-9: one regiment by number (shown on its token).
    if (k == 'A' && key(VK_CONTROL)) { S.sel.clear(); for (auto& r : B.regs) if (r.side == S.me && !r.dead && B.D(r).cls != C_HQ) S.sel.push_back(r.id); A.play(S_CLICK, 0.4f, 0.8f); return; }
    if (k >= '1' && k <= '9') { int want = k - '1', n = 0; for (auto& r : B.regs) { if (r.side != S.me || r.dead || B.D(r).cls == C_HQ) continue; if (n++ == want) { if (!key(VK_SHIFT)) S.sel.clear(); if (!selected(r.id)) S.sel.push_back(r.id); A.play(S_CLICK, 0.4f, 0.8f); } } return; }
    if (k == '0') { S.sel.clear(); Regiment* hq = B.hqOf(S.me); if (hq) S.sel.push_back(hq->id); return; }
    if (B.phase != Battle::FIGHT) { if (k == 'R') orderForm(); return; }
    if (k == 'H') orderSimple(O_HOLD); if (k == 'F') orderSimple(O_FALLBACK); if (k == 'R') orderForm();
    if (k == 'Z' || k == 'X') { int ci = k == 'Z' ? 0 : 1; if (B.cardReady(S.me, ci)) { const CardDef& c = CARDS[B.era[S.me]][ci]; if (c.fx == FX_RALLY) { Cmd cc; memset(&cc, 0, sizeof cc); cc.kind = CK_CARD; cc.a = (u8)ci; queueCmd(cc); } else { S.cardArmed = ci; flash("LEFT-CLICK WHERE IT SHOULD LAND. RIGHT-CLICK CANCELS."); } } else flash("THAT CARD IS NOT READY YET"); }
}
// the sim writes shared news from blue's side ("OUR", "ENEMY", "BY US"); turn it round for whoever is reading
static void viewLog(const char* in, char* out, size_t n) {
    bool watch = S.mode == SM_WATCH; std::string t = in;
    auto rep = [&](const char* a, const char* b) { size_t p = t.find(a); if (p != std::string::npos) { t.replace(p, strlen(a), b); return true; } return false; };
    if (watch) { std::string b0 = std::string(B.sideName[0]) + " ", b1 = std::string(B.sideName[1]) + " "; if (!rep("OUR ", b0.c_str())) rep("ENEMY ", b1.c_str()); rep("BY US", (std::string("BY ") + B.sideName[0]).c_str()); rep("BY THE ENEMY", (std::string("BY ") + B.sideName[1]).c_str()); }
    else if (S.me == 1) { if (!rep("OUR ", "\x01")) rep("ENEMY ", "OUR "); rep("\x01", "ENEMY "); if (!rep("BY US", "\x02")) rep("BY THE ENEMY", "BY US"); rep("\x02", "BY THE ENEMY"); }
    snprintf(out, n, "%s", t.c_str());
}
static void battleHUD() {
    float W = (float)R.W, H = (float)R.H; int me = S.me, them = 1 - me; bool demo = S.mode == SM_DEMO;
    // top bar
    U.rect(0, 0, W, 12, V(0.06f, 0.05f, 0.04f), 0.95f); uiRects.push_back({ 0, 0, W, 12 });
    char s[160]; int mins = (int)B.time / 60, secs = (int)B.time % 60;
    snprintf(s, sizeof s, "%s  %s", ERAS[B.era[me]].name, B.era[0] != B.era[1] ? (std::string("VS ") + ERAS[B.era[them]].name).c_str() : ""); U.text(s, 4, 3, PX, GOLD);
    snprintf(s, sizeof s, "%02d:%02d%s", mins, secs, S.paused ? "  PAUSED" : S.speed != 1 ? (S.speed > 1 ? (S.speed > 2 ? "  x4" : "  x2") : "  x0.5") : ""); U.textC(s, W * 0.5f, 3, PX, INK);
    float bx = W * 0.5f + 50; U.text(B.sideName[me], bx, 3, PX, BLUEC); float nw = Ui::textW(B.sideName[me], PX) + 4; bar(bx + nw, 3, 50, 6, B.resolve[me] / 100, SIDE_COL[me]); bx += nw + 56;
    U.text(B.sideName[them], bx, 3, PX, REDC); nw = Ui::textW(B.sideName[them], PX) + 4; bar(bx + nw, 3, 50, 6, B.resolve[them] / 100, SIDE_COL[them]); bx += nw + 58;
    for (int o = 0; o < 3; o++) { char l[2] = { (char)('A' + o), 0 }; vec3 c = B.obj[o].owner < 0 ? DIM : B.obj[o].owner == me ? BLUEC : REDC; U.text(l, bx + o * 9, 3, PX, c); }
    if (B.holdSide >= 0 && B.phase == Battle::FIGHT) { snprintf(s, sizeof s, "%s HOLD %d:%02d", B.holdSide == me ? "YOU" : "THEY", (int)tmax(0.0f, B.holdTime - B.time) / 60, (int)tmax(0.0f, B.holdTime - B.time) % 60); U.textR(s, W - 4, 3, PX, GOLD); }
    else if (B.histIdx >= 0) U.textR(HIST[B.histIdx].name, W - 4, 3, PX, GOLD);
    if (demo) return;
    // log (top-left of the field)
    bool watch = S.mode == SM_WATCH;
    { float y = 16; int n = 0; for (int i = (int)B.logs.size() - 1; i >= 0 && n < 5; i--) { const LogMsg& l = B.logs[i]; if (l.side >= 0 && l.side != me && !watch) continue;
            if (watch) { float age = B.time - l.t; if (age > 12) break; char t[120]; if (l.side >= 0) snprintf(t, sizeof t, "%s: %s", B.sideName[l.side], l.text); else viewLog(l.text, t, sizeof t); U.text(t, 4, y, PX, l.side == 0 ? BLUEC : l.side == 1 ? REDC : INK, clampf(2 - age / 6, 0, 1)); y += 9; n++; continue; } float age = B.time - l.t; if (age > 12) break; float a = clampf(2 - age / 6, 0, 1); vec3 c = l.tone == 1 ? GREENC : l.tone == 2 ? REDC : INK; if (l.side < 0 && me == 1 && l.tone) c = l.tone == 1 ? REDC : GREENC; char lt[128]; viewLog(l.text, lt, sizeof lt); U.text(lt, 4, y, PX, c, a); y += 9; n++; } }
    if (S.stalled) U.textC("WAITING FOR THE OPPONENT...", W * 0.5f, 40, PX, INK);
    if (NET.desync && S.mode == SM_ONLINE) U.textC("WARNING: THE TWO GAMES HAVE DRIFTED APART", W * 0.5f, 50, PX, REDC);
    // the table's side panels
    float py = showTable ? (float)camTable.vy + 4 : H - 120; float ph = H - py - 4; if (ph > 150) { py = H - 154; ph = 150; }
    float lw = 150;
    if (watch) {   // spectator panel: both armies, speed, and whatever regiment the mouse is on
        float pw = 210; panel(4, py, pw, ph); float y = py + 4;
        for (int sd = 0; sd < 2; sd++) { int regs = 0, alive = 0, men = 0, tot = 0; for (auto& r : B.regs) if (r.side == sd) { regs++; tot += r.n; if (!r.dead) { alive++; men += r.alive; } }
            snprintf(s, sizeof s, "%s  %s", B.sideName[sd], ERAS[B.era[sd]].name); U.text(s, 8, y, PX, sd ? REDC : BLUEC); y += 9;
            snprintf(s, sizeof s, "%d/%d REGIMENTS  %d/%d MEN", alive, regs, men, tot); U.text(s, 8, y, PX, INK); y += 9; bar(8, y, pw - 8, 4, B.resolve[sd] / 100, SIDE_COL[sd]); y += 8; }
        int ins = S.hoverReg >= 0 ? S.hoverReg : (!S.sel.empty() ? S.sel[0] : -1);
        if (ins >= 0) { Regiment& r = B.regs[ins]; const UnitDef& d = B.D(r); snprintf(s, sizeof s, "%s %d/%d", d.name, r.alive, r.n); U.text(s, 8, y, PX, r.side ? REDC : BLUEC); y += 9;
            snprintf(s, sizeof s, "%s  %s", r.dead ? "DESTROYED" : r.routing ? "ROUTING" : r.engaged >= 0 ? "ENGAGED" : r.moving ? "MOVING" : "HOLDING", ORDER_NAME[r.order]); U.text(s, 8, y, PX, DIM); y += 9; bar(8, y, pw - 8, 3, r.morale / 100, V(0.9f, 0.8f, 0.3f)); }
        else U.text("HOVER OR CLICK A REGIMENT", 8, y, PX, DIM);
        float by = py + ph - 34, bw = (pw - 20) / 4; static const float SP[4] = { 0.5f, 1, 2, 4 }; static const char* SPN[4] = { "X0.5", "X1", "X2", "X4" };
        for (int i = 0; i < 4; i++) if (button(8 + i * (bw + 4), by, bw, 14, SPN[i], true, !S.paused && S.speed == SP[i])) { S.speed = SP[i]; S.paused = false; }
        if (button(8, by + 17, (pw - 12) / 3, 14, S.paused ? "PLAY" : "PAUSE")) S.paused = !S.paused;
        if (button(12 + (pw - 12) / 3, by + 17, (pw - 12) / 3, 14, "NEW BATTLE")) { startWatch(); return; }
        if (button(16 + 2 * (pw - 12) / 3, by + 17, (pw - 12) / 3 - 8, 14, "SETUP")) { startDemo(); setSt(ST_WATCH); return; }
        if (S.hoverReg >= 0) { Regiment& r = B.regs[S.hoverReg]; char t[96]; snprintf(t, sizeof t, "%s  %d/%d%s", B.D(r).name, r.alive, r.n, r.routing ? " ROUTING" : ""); U.rect(mx + 8, my + 8, Ui::textW(t, PX) + 6, 11, PANEL, 0.9f); U.text(t, mx + 11, my + 10, PX, r.side ? REDC : BLUEC); }
        if (showField) for (int o = 0; o < 3; o++) { float sx, sy; const Objective& ob = B.obj[o]; if (camProject(camField, V(ob.x, B.map.height(ob.x, ob.z) + 10.5f, ob.z), sx, sy) && sy > camField.vy && sy < camField.vy + camField.vh) { char l[2] = { (char)('A' + o), 0 }; UL.textC(l, sx, sy, PX * 2, ob.owner < 0 ? INK : ob.owner == 0 ? BLUEC : REDC); } }
        return;
    }
    if (S.msgT > 0) { float mw = Ui::textW(S.msg, PX) + 10; U.rect(W * 0.5f - mw * 0.5f, py - 26, mw, 11, PANEL, 0.8f * tmin(1.0f, S.msgT)); U.textC(S.msg, W * 0.5f, py - 24, PX, GOLD, tmin(1.0f, S.msgT)); }
    panel(4, py, lw, ph);
    std::vector<int> mine; for (int id : S.sel) if (!B.regs[id].dead && B.regs[id].side == me) mine.push_back(id);
    int insp = mine.size() == 1 ? mine[0] : (S.hoverReg >= 0 ? S.hoverReg : -1);
    if (insp >= 0) {
        Regiment& r = B.regs[insp]; const UnitDef& d = B.D(r); bool own = r.side == me; float y = py + 4;
        U.text(d.name, 8, y, PX, own ? GOLD : REDC); y += 9; U.text(CLS_NAME[d.cls], 8, y, PX, DIM); y += 10;
        if (own || r.vis[me]) {
            snprintf(s, sizeof s, "MEN %d/%d", r.alive, r.n); U.text(s, 8, y, PX, INK); bar(70, y + 1, 78, 5, r.alive / (float)r.n, V(0.4f, 0.8f, 0.4f)); y += 9;
            U.text("NERVE", 8, y, PX, INK); bar(70, y + 1, 78, 5, r.morale / 100, r.morale > 50 ? V(0.9f, 0.8f, 0.3f) : V(0.9f, 0.3f, 0.2f)); y += 10;
            if (own) { char pend[48] = "ORDERS ON THE WAY"; for (auto& k : B.cour) if (k.reg == r.id && k.alive) snprintf(pend, sizeof pend, "ORDERS ARRIVE IN %ds", (int)ceilf(tmax(0.0f, k.deliverAt - B.time)));
                const char* status = r.routing ? "ROUTING!" : r.pending ? pend : r.engaged >= 0 ? "ENGAGED" : r.moving ? "ON THE MOVE" : r.entrench > 0.5f ? "DUG IN" : "HOLDING"; snprintf(s, sizeof s, "%s / %s", ORDER_NAME[r.order], FORM_NAME[r.form]); U.text(s, 8, y, PX, INK); y += 9; U.text(status, 8, y, PX, r.routing ? REDC : r.pending ? GOLD : GREENC); y += 10; }
            snprintf(s, sizeof s, "KILLS %d", r.kills); U.text(s, 8, y, PX, DIM); y += 10;
        } else { U.text("LAST SEEN HERE. STRENGTH UNKNOWN.", 8, y, PX, DIM); y += 10; }
    } else if (mine.size() > 1) { snprintf(s, sizeof s, "%d REGIMENTS", (int)mine.size()); U.text(s, 8, py + 4, PX, GOLD); int tot = 0, al = 0; for (int id : mine) { tot += B.regs[id].n; al += B.regs[id].alive; } snprintf(s, sizeof s, "MEN %d/%d", al, tot); U.text(s, 8, py + 14, PX, INK); }
    else { U.para(B.phase == Battle::DEPLOY ? "DEPLOY: DRAG TOKENS INSIDE THE BLUE ZONE (OR SELECT AND RIGHT-CLICK), THEN BEGIN BATTLE." : "LEFT-CLICK A TOKEN OR 1-9 TO SELECT. DRAG A BOX OR CTRL+A FOR MANY. RIGHT-CLICK TO SEND THEM, RIGHT-DRAG TO DRAW THEIR LINE.", 8, py + 4, lw - 8, PX, DIM); }
    float by = py + ph - 46;
    if (B.phase == Battle::DEPLOY) { tutPulse(8, by + 20, lw - 8, 20, 1); if (button(8, by + 20, lw - 8, 20, B.ready[me] ? "WAITING..." : "BEGIN BATTLE", !B.ready[me], true)) { Cmd c; memset(&c, 0, sizeof c); c.kind = CK_READY; queueCmd(c); A.play(ERAS[B.era[me]].physical ? S_HORN : S_BUGLE, 0.6f); } if (button(8, by, lw - 8, 18, "FORMATION (R)", !mine.empty())) orderForm(); }
    else if (B.phase == Battle::FIGHT) {
        float bw = (lw - 12) / 2;
        U.text(mine.empty() ? "NOTHING SELECTED" : "R-CLICK: GO  CTRL: MARCH", 8, by + 2, PX, mine.empty() ? DIM : GREENC, 0.9f);
        if (button(8, by + 16, bw, 14, "HOLD (H)", !mine.empty())) orderSimple(O_HOLD); if (button(12 + bw, by + 16, bw, 14, "RETREAT (F)", !mine.empty())) orderSimple(O_FALLBACK);
        if (button(8, by + 32, lw - 8, 13, "FORMATION (R)", !mine.empty())) orderForm();
    }
    // doctrine and command cards
    float rw = 170, rx = W - rw - 4; panel(rx, py, rw, ph);
    float y = py + 4; U.text("DOCTRINE", rx + 4, y, PX, GOLD); y += 11; tutPulse(rx + 4, y, rw - 8, 43, 3);
    snprintf(s, sizeof s, "TARGET: %s", PRIO_NAME[B.prio[me]]); if (button(rx + 4, y, rw - 8, 13, s)) { Cmd c; memset(&c, 0, sizeof c); c.kind = CK_DOCTRINE; c.a = 0; c.b = (u8)((B.prio[me] + 1) % NPRIO); queueCmd(c); } y += 15;
    snprintf(s, sizeof s, "STANCE: %s", AGGR_NAME[B.aggr[me]]); if (button(rx + 4, y, rw - 8, 13, s)) { Cmd c; memset(&c, 0, sizeof c); c.kind = CK_DOCTRINE; c.a = 1; c.b = (u8)((B.aggr[me] + 1) % 3); queueCmd(c); } y += 15;
    snprintf(s, sizeof s, "LOSSES: %s", LIVES_NAME[B.lives[me]]); if (button(rx + 4, y, rw - 8, 13, s)) { Cmd c; memset(&c, 0, sizeof c); c.kind = CK_DOCTRINE; c.a = 2; c.b = (u8)((B.lives[me] + 1) % 3); queueCmd(c); } y += 17;
    U.text("COMMAND", rx + 4, y, PX, GOLD); snprintf(s, sizeof s, "ORDERS: %s", ERAS[B.era[me]].comms); y += 10; y += U.para(s, rx + 4, y, rw - 8, PX, DIM, 0.9f) + 2;
    for (int ci = 0; ci < 2; ci++) { const CardDef& c = CARDS[B.era[me]][ci]; bool rdy = B.cardReady(me, ci) && B.phase == Battle::FIGHT; char l[64]; if (rdy) snprintf(l, sizeof l, "%c: %s", ci ? 'X' : 'Z', c.name); else snprintf(l, sizeof l, "%s %ds", c.name, (int)ceilf(tmax(0.0f, B.cardT[me][ci])));
        if (ci == 0) tutPulse(rx + 4, y, rw - 8, 14, 2);
        if (button(rx + 4, y, rw - 8, 14, l, rdy, S.cardArmed == ci, V(1, 0.6f, 0.3f))) { if (c.fx == FX_RALLY) { Cmd cc; memset(&cc, 0, sizeof cc); cc.kind = CK_CARD; cc.a = (u8)ci; queueCmd(cc); } else S.cardArmed = S.cardArmed == ci ? -1 : ci; }
        if (inRect(rx + 4, y, rw - 8, 14)) U.para(c.blurb, rx - 200, y, 190, PX, INK); y += 16; }
    if (S.cardArmed >= 0) U.textC("CLICK THE MAP TO AIM. RIGHT-CLICK CANCELS.", W * 0.5f, py - 10, PX, V(1, 0.6f, 0.3f));
    // hover tooltip
    if (S.hoverReg >= 0 && insp != S.hoverReg) { Regiment& r = B.regs[S.hoverReg]; char t[96]; if (r.side == me || r.vis[me]) snprintf(t, sizeof t, "%s  %d/%d%s", B.D(r).name, r.alive, r.n, r.routing ? " ROUTING" : ""); else snprintf(t, sizeof t, "%s (LAST SEEN)", B.D(r).name); U.rect(mx + 8, my + 8, Ui::textW(t, PX) + 6, 11, PANEL, 0.9f); U.text(t, mx + 11, my + 10, PX, r.side == me ? INK : REDC); }
    // box-select rectangle
    if (mDown[0] && !clickedUI && !pressUI[0] && S.dragTok < 0 && S.cardArmed < 0) { float dx = mx - pressX[0], dy = my - pressY[0]; if (dx * dx + dy * dy > 36) U.frame(tmin(mx, pressX[0]), tmin(my, pressY[0]), fabsf(dx), fabsf(dy), V(0.4f, 1, 0.5f), 0.8f); }
    // labels over the field: objectives
    if (showField) for (int o = 0; o < 3; o++) { float sx, sy; const Objective& ob = B.obj[o]; if (camProject(camField, V(ob.x, B.map.height(ob.x, ob.z) + 10.5f, ob.z), sx, sy) && sy > camField.vy && sy < camField.vy + camField.vh) { char l[2] = { (char)('A' + o), 0 }; UL.textC(l, sx, sy, PX * 2, ob.owner < 0 ? INK : ob.owner == me ? BLUEC : REDC); } }
    if (showTable) { int n = 0; for (auto& r : B.regs) { if (r.side != me || r.dead) continue; bool hq = B.D(r).cls == C_HQ; if (!hq) n++; if (!hq && n > 9) continue; float sx, sy; float x = S.dragTok == r.id ? S.dragX : r.cx, z = S.dragTok == r.id ? S.dragZ : r.cz;
            if (camProject(camTable, tableP(x, z, 0.035f), sx, sy) && sy > camTable.vy && sy < camTable.vy + camTable.vh) { char l[4]; snprintf(l, sizeof l, "%s", hq ? "0" : ""); if (!hq) snprintf(l, sizeof l, "%d", n); UL.textC(l, sx, sy - 9, PX, selected(r.id) ? V(0.5f, 1, 0.6f) : V(0.85f, 0.9f, 1)); } } }
    if (showTable) for (int o = 0; o < 3; o++) { float sx, sy; const Objective& ob = B.obj[o]; if (camProject(camTable, tableP(ob.x, ob.z, 0.1f), sx, sy)) { char l[2] = { (char)('A' + o), 0 }; UL.textC(l, sx + 4, sy - 9, PX, ob.owner < 0 ? INK : ob.owner == me ? BLUEC : REDC); } }
}
// ---------------------------------------------------------------- tutorial: a small guided battle
struct TutStep { const char* title; const char* text; int hi; };
static const TutStep TUT[] = {
    { "WELCOME, GENERAL", "YOU NEVER CONTROL A SOLDIER. ABOVE IS THE BATTLEFIELD, LIVE. BELOW IS YOUR WAR TABLE: A MAP WITH A WOODEN TOKEN FOR EACH OF YOUR REGIMENTS (BLUE). YOU COMMAND BY MOVING TOKENS, AND MESSENGERS CARRY YOUR ORDERS DOWN TO THE MEN.", 0 },
    { "LOOK AROUND", "MOVE THE FIELD CAMERA WITH W A S D (OR THE ARROWS). Q AND E TURN IT, THE MOUSE WHEEL ZOOMS, MIDDLE-DRAG ORBITS. OVER THE TABLE THE WHEEL ZOOMS THE MAP AND MIDDLE-DRAG SLIDES IT. TAB SWAPS THE LAYOUT.", 0 },
    { "DEPLOY YOUR ARMY", "BEFORE THE BATTLE YOU MAY SET UP ANYWHERE IN THE BLUE ZONE. LEFT-DRAG ONE OF YOUR TOKENS ON THE TABLE TO A NEW SPOT. (OR LEFT-CLICK IT, THEN RIGHT-CLICK WHERE IT SHOULD GO.)", 0 },
    { "BEGIN THE BATTLE", "HAPPY WITH THE LINE? PRESS BEGIN BATTLE (BOTTOM LEFT) OR ENTER.", 1 },
    { "SELECT A REGIMENT", "LEFT-CLICK ONE OF YOUR TOKENS ON THE TABLE, OR ITS SOLDIERS ON THE FIELD. THE NUMBER ON A TOKEN IS ITS HOTKEY: PRESS 1-9 TO PICK IT. THE PANEL ON THE LEFT SHOWS ITS MEN AND NERVE.", 0 },
    { "GIVE AN ORDER", "RIGHT-CLICK THE MAP WHERE THEY SHOULD GO. THEY ADVANCE AND FIGHT ANYTHING ON THE WAY. HOLD CTRL WHILE RIGHT-CLICKING TO MARCH INSTEAD (FASTER, NO STOPPING).", 0 },
    { "THE MESSENGER", "SEE THE DASHED LINE? THE ORDER IS WRITTEN, BUT A RIDER MUST CARRY IT FROM YOUR GENERAL (TOKEN 0, WITH THE FLAG) TO THE REGIMENT. WATCH THE LITTLE PAWN CROSS THE MAP. IF HE RIDES TOO NEAR THE ENEMY HE CAN BE KILLED AND THE ORDER IS LOST. LATER AGES USE RADIO.", 0 },
    { "MOVE MANY AT ONCE", "LEFT-DRAG A BOX AROUND SEVERAL TOKENS (OR PRESS CTRL+A FOR ALL). THEN RIGHT-DRAG A LINE ACROSS THE MAP: THEY WILL FORM UP ALONG IT, FACING THE ENEMY.", 0 },
    { "TAKE THE CENTRE", "THE FLAGS A B C ARE OBJECTIVES. WHOEVER HOLDS MORE OF THEM SLOWLY DRAINS THE OTHER ARMY'S RESOLVE (THE BARS AT THE TOP). WHEN RESOLVE HITS ZERO THAT ARMY BREAKS. SEND TROOPS ONTO B, IN THE MIDDLE.", 0 },
    { "THE BARON STIRS", "THE ENEMY IS MOVING NOW. YOU ONLY SEE WHAT YOUR MEN CAN SEE; ENEMIES OUT OF SIGHT FADE TO A GHOST WHERE THEY WERE LAST SPOTTED. SELECT A REGIMENT AND RIGHT-CLICK A RED ENEMY TOKEN TO ATTACK IT.", 0 },
    { "COMMAND CARDS", "EVERY AGE HAS TWO CARDS (RIGHT PANEL). PRESS Z OR CLICK ARROW STORM, THEN LEFT-CLICK ON THE ENEMY TO AIM IT. RIGHT-CLICK CANCELS. CARDS RECHARGE.", 2 },
    { "DOCTRINE", "YOUR OFFICERS ACT ON THEIR OWN BETWEEN ORDERS. THE DOCTRINE BUTTONS SET HOW: WHAT TO SHOOT FIRST, HOW EAGER TO CLOSE, HOW HARD TO SPEND LIVES. H HOLDS AND DIGS IN, F FALLS BACK, R CHANGES FORMATION. PIKES BEAT HORSE, HORSE BEATS ARCHERS, ARCHERS WEAR DOWN FOOT.", 3 },
    { "WIN THE BATTLE", "THAT IS ALL A GENERAL NEEDS. BREAK THE BARON'S ARMY. P PAUSES, + AND - CHANGE SPEED, ESC OPENS THE MENU.", 0 },
};
static const int NTUT = sizeof(TUT) / sizeof(TUT[0]);
static void tutEnter(int s) {
    S.tut = s; S.tutT = 0;
    if (s == 5) S.tutOrder = false; if (s == 7) S.tutLine = false; if (s == 9) { S.tutAttack = false; B.ai[1] = true; B.aiLevel[1] = 0; }
    A.play(S_PAPER, 0.6f);
}
static bool tutDone(int s) {
    int me = S.me;
    switch (s) {
    case 1: return S.tutCam > 80; case 2: return S.tutDeployed; case 3: return B.phase != Battle::DEPLOY;
    case 4: for (int id : S.sel) if (B.regs[id].side == me && B.D(B.regs[id]).cls != C_HQ) return true; return false;
    case 5: return S.tutOrder;
    case 6: { if (S.tutT < 3) return false; for (auto& k : B.cour) if (k.side == me) return false; return true; }
    case 7: return S.tutLine; case 8: return B.obj[1].owner == me; case 9: return S.tutAttack; case 10: return B.cardT[me][0] > 0;
    }
    return false;
}
static void tutorialHUD(float dt) {
    if (S.mode != SM_TUTORIAL) { tutHi = 0; return; }
    S.tutT += dt; if (S.tut < NTUT - 1 && tutDone(S.tut)) { A.play(S_CAPTURE, 0.4f); tutEnter(S.tut + 1); }
    const TutStep& t = TUT[S.tut]; tutHi = t.hi;
    if (B.phase == Battle::OVER || S.menu) return;
    float W = (float)R.W, pw = tmin(320.0f, W - 340), px = W * 0.5f - pw * 0.5f, py = 16;
    float th = 9 * (1 + (int)(strlen(t.text) * 6 / (pw - 12))) + 34; panel(px, py, pw, th, 0.9f);
    char s[64]; snprintf(s, sizeof s, "TUTORIAL %d/%d: %s", S.tut + 1, NTUT, t.title); U.text(s, px + 6, py + 5, PX, GOLD);
    U.para(t.text, px + 6, py + 16, pw - 12, PX, INK);
    bool manual = S.tut == 0 || S.tut == 1 || S.tut == 11 || (S.tut == 8 && S.tutT > 20) || (S.tut == 9 && S.tutT > 30) || (S.tut == 10 && S.tutT > 30);
    if (manual && S.tut < NTUT - 1 && button(px + pw - 66, py + th - 16, 60, 12, "NEXT", true, true)) tutEnter(S.tut + 1);
    if (S.tut > 0 && button(px + 6, py + th - 16, 50, 12, "BACK")) tutEnter(S.tut - 1);
}
static void tutPulse(float x, float y, float w, float h, int which) { if (tutHi != which) return; float a = 0.5f + 0.5f * sinf(g_time * 8); U.frame(x - 2, y - 2, w + 4, h + 4, V(1, 0.9f, 0.3f), a); U.frame(x - 3, y - 3, w + 6, h + 6, V(1, 0.9f, 0.3f), a * 0.5f); }
static void endBattleFlow();
static void battleOverlay() {
    float W = (float)R.W, H = (float)R.H; int me = S.me;
    if (S.menu) {
        panel(W * 0.5f - 90, H * 0.3f, 180, 100); U.textC("PAUSED", W * 0.5f, H * 0.3f + 6, PX * 2, GOLD);
        if (button(W * 0.5f - 80, H * 0.3f + 26, 160, 18, "RESUME")) S.menu = false;
        if (button(W * 0.5f - 80, H * 0.3f + 48, 160, 18, "SURRENDER", B.phase == Battle::FIGHT && S.mode != SM_WATCH)) { Cmd c; memset(&c, 0, sizeof c); c.kind = CK_SURRENDER; queueCmd(c); S.menu = false; }
        if (button(W * 0.5f - 80, H * 0.3f + 70, 160, 18, "LEAVE THE FIELD")) { S.menu = false; if (S.mode == SM_ONLINE) NET.close(); if (S.mode == SM_CAMPAIGN) { CP.fronts[S.front].result = 1; } endBattleFlow(); }
    }
    if (B.phase == Battle::OVER && S.mode == SM_WATCH) {
        if (!S.resultSounded) { S.resultSounded = true; A.play(S_VICTORY, 0.6f); }
        float wait = B.time - B.endT; if (wait > 2.0f) {
            float pw = 240, ph = 76, px = W * 0.5f - pw / 2, py = H * 0.16f; panel(px, py, pw, ph, 0.9f); char s[128];
            snprintf(s, sizeof s, "%s WINS", B.sideName[B.winner]); U.textC(s, W * 0.5f, py + 8, PX * 2, B.winner ? REDC : BLUEC);
            snprintf(s, sizeof s, "LOSSES  %s %d   %s %d   %d:%02d", B.sideName[0], B.losses[0], B.sideName[1], B.losses[1], (int)B.endT / 60, (int)B.endT % 60); U.textC(s, W * 0.5f, py + 28, PX, INK);
            if (wAuto) { snprintf(s, sizeof s, "NEXT BATTLE IN %d", (int)ceilf(tmax(0.0f, 10 - wait))); U.textC(s, W * 0.5f, py + 40, PX, DIM); if (wait > 10) { startWatch(); return; } }
            if (button(px + 10, py + ph - 22, 105, 16, "NEXT BATTLE", true, true)) { startWatch(); return; }
            if (button(px + pw - 115, py + ph - 22, 105, 16, "SETUP")) { startDemo(); setSt(ST_WATCH); return; }
        }
    }
    if (B.phase == Battle::OVER && S.mode != SM_DEMO && S.mode != SM_WATCH) {
        bool won = B.winner == me; if (!S.resultSounded) { S.resultSounded = true; A.play(won ? S_VICTORY : S_DEFEAT, 0.8f); }
        if (B.time - B.endT > 2.5f) {
            float pw = 260, ph = 120, px = W * 0.5f - pw / 2, py = H * 0.18f; panel(px, py, pw, ph, 0.9f);
            U.textC(won ? "VICTORY" : "DEFEAT", W * 0.5f, py + 8, PX * 3, won ? GOLD : REDC);
            char s[128]; snprintf(s, sizeof s, "ENEMY LOSSES %d   OUR LOSSES %d   %d:%02d", B.losses[1 - me], B.losses[me], (int)B.endT / 60, (int)B.endT % 60); U.textC(s, W * 0.5f, py + 36, PX, INK);
            if (B.histIdx >= 0) U.para(HIST[B.histIdx].outcome, px + 8, py + 48, pw - 16, PX, DIM);
            if (button(px + pw / 2 - 60, py + ph - 22, 120, 16, "CONTINUE")) endBattleFlow();
        }
    }
}

// ---------------------------------------------------------------- menus
static void setSt(int s) { prevSt = st; st = s; }
static void endBattleFlow() {
    if (S.mode == SM_CAMPAIGN) { Front& f = CP.fronts[S.front]; if (f.result < 0) { bool won = B.winner == 0; f.result = (f.att == 0) ? (won ? 0 : 1) : (won ? 1 : 0); } startDemo(); setSt(ST_CAMP_FRONTS); return; }
    if (S.mode == SM_ONLINE) NET.close();
    if (S.mode == SM_TUTORIAL) { startDemo(); setSt(ST_TITLE); return; }
    if (S.mode == SM_WATCH) { startDemo(); setSt(ST_WATCH); return; }
    int back = S.mode == SM_HISTORY ? ST_HISTORY : S.mode == SM_ONLINE ? ST_ONLINE : ST_SKIRMISH; startDemo(); setSt(back);
}
static void titleBg(float a = 0.55f) { U.rect(0, 0, (float)R.W, (float)R.H, V(0.03f, 0.02f, 0.02f), a); }
static void title() {
    float W = (float)R.W, H = (float)R.H; titleBg(0.35f);
    float cx = W * 0.5f; U.textC("WARR", cx, H * 0.1f, PX * 6, GOLD); U.textC("COMMAND THE WAR FROM THE MAP TABLE", cx, H * 0.1f + 48, PX, INK);
    char s[64]; snprintf(s, sizeof s, "NOW: %s, %s", ERAS[B.era[0]].name, MK_NAME[B.map.kind < NMK ? B.map.kind : 0]); U.textC(s, cx, H - 12, PX, DIM, 0.7f);
    float bw = 170, x = cx - bw / 2, y = H * 0.32f;
    if (button(x, y, bw, 18, "TUTORIAL (START HERE)", true, !campExists, V(0.5f, 0.9f, 0.5f))) { startTutorial(); setSt(ST_BATTLE); } y += 22;
    if (campExists && button(x, y, bw, 18, "CONTINUE YOUR NATION")) { if (CP.load(campPath)) setSt(ST_CAMP_MAP); } if (campExists) y += 22;
    if (button(x, y, bw, 18, "NEW NATION (STORY)")) { CP.generate(GetTickCount() | 1, campDiff); CP.save(campPath); campExists = true; setSt(ST_CAMP_MAP); } y += 22;
    if (button(x, y, bw, 18, "HISTORY")) setSt(ST_HISTORY); y += 22;
    if (button(x, y, bw, 18, "SKIRMISH")) setSt(ST_SKIRMISH); y += 22;
    if (button(x, y, bw, 18, "ONLINE 1V1")) setSt(ST_ONLINE); y += 22;
    if (button(x, y, bw, 18, "AI VS AI (WATCH)")) setSt(ST_WATCH); y += 22;
    if (button(x, y, bw, 18, "HOW TO PLAY")) { helpPage = 0; setSt(ST_HELP); } y += 22;
    if (button(x, y, bw, 18, "QUIT")) g_running = false;
}
static void beginMuster(int mode) { S.mode = mode; setSt(ST_MUSTER); musterHover = -1; musterLast = -1; }
static void skirmish() {
    float W = (float)R.W, H = (float)R.H; titleBg(); float cx = W * 0.5f; U.textC("SKIRMISH", cx, 20, PX * 3, GOLD); U.textC("A RANDOM FIELD, MIRRORED SO NEITHER SIDE HAS THE BETTER GROUND. EQUAL BUDGETS.", cx, 46, PX, DIM);
    float x = cx - 130, y = 70, w = 260; char s[96];
    snprintf(s, sizeof s, "ERA: %s (%s)", ERAS[skEra].name, ERAS[skEra].when); if (button(x, y, w, 18, s)) skEra = (skEra + 1) % NERAS; if (mPress[1] && inRect(x, y, w, 18)) skEra = (skEra + NERAS - 1) % NERAS; y += 22;
    U.para(ERAS[skEra].blurb, x, y, w, PX, INK); y += 32;
    snprintf(s, sizeof s, "FIELD: %s", MK_NAME[skMap]); if (button(x, y, w, 18, s)) skMap = (skMap + 1) % NMK; y += 22;
    snprintf(s, sizeof s, "CLIMATE: %s", skBiome < 0 ? "RANDOM" : BIOME_NAME[skBiome]); if (button(x, y, w, 18, s)) skBiome = skBiome + 1 >= NBIOMES ? -1 : skBiome + 1; y += 22;
    snprintf(s, sizeof s, "ARMY SIZE: %s (%d)", skBudget == 0 ? "SMALL" : skBudget == 1 ? "MEDIUM" : "LARGE", BUDGETS[skBudget]); if (button(x, y, w, 18, s)) skBudget = (skBudget + 1) % 3; y += 22;
    static const char* AIN[3] = { "RECRUIT", "VETERAN", "MARSHAL" }; snprintf(s, sizeof s, "OPPONENT: %s", AIN[skAI]); if (button(x, y, w, 18, s)) skAI = (skAI + 1) % 3; y += 30;
    if (button(x, y, w, 20, "MUSTER THE ARMY", true, true)) { u32 sd = GetTickCount() | 1; S = Session(); S.mode = SM_SKIRMISH; S.me = 0; S.seed = rnd32(sd); S.era[0] = S.era[1] = skEra; S.mapKind = skMap; S.biome = skBiome; S.budget[0] = S.budget[1] = BUDGETS[skBudget]; S.aiLevel = skAI; S.army[1] = autoArmy(skEra, S.budget[1], S.seed + 5); S.army[0].clear(); beginMuster(SM_SKIRMISH); } y += 24;
    if (button(x, y, w, 16, "BACK") || keyQ.size() && keyQ[0] == VK_ESCAPE) setSt(ST_TITLE);
}
static void watchSetup() {
    float W = (float)R.W, H = (float)R.H; titleBg(); float cx = W * 0.5f; U.textC("AI VS AI", cx, 20, PX * 3, GOLD); U.textC("TWO GENERALS FIGHT IT OUT. THE WHOLE MAP IS REVEALED. SIT BACK AND WATCH.", cx, 46, PX, DIM);
    float x = cx - 130, y = 66, w = 260; char s[96]; static const char* AIN[3] = { "RECRUITS", "VETERANS", "MARSHALS" };
    if (wHist < 0) {
        for (int sd = 0; sd < 2; sd++) { snprintf(s, sizeof s, "%s ARMY: %s", sd ? "RED" : "BLUE", wEra[sd] < 0 ? "RANDOM AGE" : ERAS[wEra[sd]].name);
            if (button(x, y, w, 18, s, true, false, sd ? REDC : BLUEC)) wEra[sd] = wEra[sd] + 1 >= NERAS ? -1 : wEra[sd] + 1;
            if (mPress[1] && inRect(x, y, w, 18)) wEra[sd] = wEra[sd] - 1 < -1 ? NERAS - 1 : wEra[sd] - 1; y += 22; }
        U.textC("(DIFFERENT AGES CAN MEET: KNIGHTS VS TANKS. RIGHT-CLICK GOES BACK.)", cx, y, PX, DIM); y += 12;
        snprintf(s, sizeof s, "FIELD: %s", MK_NAME[skMap]); if (button(x, y, w, 18, s)) skMap = (skMap + 1) % NMK; y += 22;
        snprintf(s, sizeof s, "CLIMATE: %s", skBiome < 0 ? "RANDOM" : BIOME_NAME[skBiome]); if (button(x, y, w, 18, s)) skBiome = skBiome + 1 >= NBIOMES ? -1 : skBiome + 1; y += 22;
        snprintf(s, sizeof s, "ARMY SIZE: %s (%d)", skBudget == 0 ? "SMALL" : skBudget == 1 ? "MEDIUM" : "LARGE", BUDGETS[skBudget]); if (button(x, y, w, 18, s)) skBudget = (skBudget + 1) % 3; y += 22;
    } else { U.textC(HIST[wHist].name, cx, y + 6, PX * 2, GOLD); snprintf(s, sizeof s, "%s VS %s", HIST[wHist].sideName[0], HIST[wHist].sideName[1]); U.textC(s, cx, y + 26, PX, INK); y += 88; }
    snprintf(s, sizeof s, "BATTLE: %s", wHist < 0 ? "RANDOM SKIRMISH" : HIST[wHist].name); if (button(x, y, w, 18, s)) wHist = wHist + 1 >= NHIST ? -1 : wHist + 1; if (mPress[1] && inRect(x, y, w, 18)) wHist = wHist - 1 < -1 ? NHIST - 1 : wHist - 1; y += 22;
    snprintf(s, sizeof s, "GENERALS: %s", AIN[skAI]); if (button(x, y, w, 18, s)) skAI = (skAI + 1) % 3; y += 22;
    snprintf(s, sizeof s, "WHEN IT ENDS: %s", wAuto ? "NEXT BATTLE BY ITSELF" : "STOP"); if (button(x, y, w, 18, s)) wAuto = !wAuto; y += 28;
    if (button(x, y, w, 20, "WATCH", true, true)) { startWatch(); setSt(ST_BATTLE); } y += 24;
    if (button(x, y, w, 16, "BACK") || (keyQ.size() && keyQ[0] == VK_ESCAPE)) setSt(ST_TITLE);
}
static void history() {
    float W = (float)R.W, H = (float)R.H; titleBg(0.7f); U.textC("HISTORY", W * 0.5f, 10, PX * 3, GOLD);
    float lx = 10, y = 40;
    for (int i = 0; i < NHIST; i++) { char s[64]; snprintf(s, sizeof s, "%-11s %s", HIST[i].name, HIST[i].year); if (button(lx, y, 170, 15, s, true, histSel == i)) { histSel = i; histSide = 0; } y += 17; }
    const HistBattle& h = HIST[histSel]; float x = 196, w = W - x - 10; y = 40;
    U.text(h.name, x, y, PX * 2, GOLD); y += 18; char s[160]; snprintf(s, sizeof s, "%s. %s", h.year, h.place); U.text(s, x, y, PX, INK); y += 12;
    y += U.para(h.story, x, y, w, PX, INK) + 4;
    for (int sd = 0; sd < 2; sd++) { snprintf(s, sizeof s, "%s (%s)", h.sideName[sd], ERAS[h.era[sd]].name); U.text(s, x, y, PX, sd ? REDC : BLUEC); y += 9; std::string line; for (int k = 0; k < 8 && h.army[sd][k].unit; k++) { char t[48]; snprintf(t, sizeof t, "%s%dx %s", line.empty() ? "" : ", ", h.army[sd][k].n, h.army[sd][k].unit); line += t; } y += U.para(line.c_str(), x + 6, y, w - 6, PX, DIM) + 3; }
    if (h.holdSide >= 0) { snprintf(s, sizeof s, "%s WIN BY HOLDING FOR %d MINUTES.", h.sideName[h.holdSide], (int)h.holdTime / 60); U.text(s, x, y, PX, GOLD); y += 12; }
    y = H - 64;
    snprintf(s, sizeof s, "COMMAND: %s", h.sideName[histSide]); if (button(x, y, 200, 18, s)) histSide ^= 1;
    static const char* AIN[3] = { "RECRUIT", "VETERAN", "MARSHAL" }; snprintf(s, sizeof s, "OPPONENT: %s", AIN[skAI]); if (button(x + 206, y, 140, 18, s)) skAI = (skAI + 1) % 3; y += 22;
    if (button(x, y, 200, 20, "TO THE FIELD", true, true)) {
        S = Session(); S.mode = SM_HISTORY; S.hist = histSel; S.me = histSide; S.seed = h.seed; S.era[0] = h.era[0]; S.era[1] = h.era[1]; S.aiLevel = skAI; S.mapKind = h.map; S.biome = h.biome;
        for (int sd = 0; sd < 2; sd++) { S.army[sd].clear(); for (int k = 0; k < 8 && h.army[sd][k].unit; k++) { int u = unitByName(h.army[sd][k].unit); if (u >= 0) for (int n = 0; n < h.army[sd][k].n; n++) S.army[sd].push_back(u); } }
        startBattle(); setSt(ST_BATTLE); S.layout = 0;
    }
    if (button(x + 206, y, 140, 20, "BACK") || (keyQ.size() && keyQ[0] == VK_ESCAPE)) setSt(ST_TITLE);
}
static void help() {
    float W = (float)R.W, H = (float)R.H; titleBg(0.85f); U.textC("HOW TO PLAY", W * 0.5f, 10, PX * 2, GOLD);
    static const char* PAGES[4] = {
        "YOU ARE THE GENERAL. YOU NEVER CONTROL A SOLDIER: YOU MOVE TOKENS ON THE MAP TABLE AND YOUR ORDERS TRAVEL TO THE REGIMENTS. THE BATTLE ITSELF PLAYS OUT ON THE FIELD ABOVE.\n\n"
        "ORDERS TAKE TIME. IN EARLY AGES A RUNNER OR RIDER CARRIES EACH ORDER FROM YOUR HEADQUARTERS. WATCH THE LITTLE PAWN CROSS THE MAP. IF IT PASSES NEAR THE ENEMY IT MAY BE CUT DOWN AND THE ORDER IS LOST. LATER AGES USE TELEPHONES, RADIO AND DATALINKS.\n\n"
        "THE MAP ONLY SHOWS WHAT YOU CAN SEE. ENEMY TOKENS FADE TO A GHOST WHERE THEY WERE LAST SEEN. WOODS AND VILLAGES HIDE TROOPS; HILLS BLOCK SIGHT.",
        "SELECT: LEFT-CLICK A TOKEN (OR SOLDIERS ON THE FIELD). SHIFT ADDS. LEFT-DRAG A BOX FOR MANY. CTRL+A ALL. 1-9 PICK BY THE NUMBER ON THE TOKEN, 0 THE GENERAL.\n\n"
        "RIGHT-CLICK THE GROUND: ADVANCE THERE, FIGHTING ON THE WAY. CTRL+RIGHT-CLICK: MARCH (FAST, NO STOPPING).\n"
        "RIGHT-DRAG: DRAW THE LINE THE REGIMENTS SHOULD FORM ON, FACING THE ENEMY.\n"
        "RIGHT-CLICK AN ENEMY: ATTACK IT.\n"
        "H HOLD (DIG IN)   F FALL BACK TO THE GENERAL   R FORMATION   Z / X COMMAND CARDS\n\n"
        "FIELD: WASD / ARROWS PAN, Q E TURN, WHEEL ZOOM, MIDDLE-DRAG ORBIT, SPACE LOOK AT SELECTION.\n"
        "TABLE: WHEEL ZOOMS THE MAP, MIDDLE-DRAG SLIDES IT.   TAB CHANGES THE LAYOUT.\n"
        "P PAUSE   + - SPEED (NOT ONLINE)   ESC MENU\n\n"
        "NEW HERE? PLAY THE TUTORIAL FROM THE MAIN MENU.",
        "DOCTRINE IS HOW YOUR OFFICERS BEHAVE WITHOUT YOU: WHICH ENEMY TO SHOOT FIRST, HOW EAGER TO CLOSE, AND WHETHER TO PULL BACK BADLY HURT REGIMENTS.\n\n"
        "FORMATIONS: LINE (MOST WEAPONS FORWARD), COLUMN (FAST ON THE MARCH), WEDGE (FOR CHARGES), LOOSE (LESS HURT BY MISSILES AND SHELLS), SQUARE (NO FLANKS, STOPS CAVALRY, SLOW).\n\n"
        "NERVE: REGIMENTS THAT TAKE LOSSES, ARE HIT FROM BEHIND OR SEE FRIENDS RUN WILL ROUT. ROUTED TOKENS FALL OVER ON THE MAP. THEY MAY RALLY. THE GENERAL AND SHAMANS STEADY NEARBY TROOPS.\n\n"
        "SPEARS AND PIKES BEAT CAVALRY. CAVALRY RUNS DOWN MISSILE TROOPS AND GUNS. MISSILES WEAR DOWN INFANTRY. ARMOUR SHRUGS OFF SMALL ARMS: BRING ROCKETS AND GUNS.",
        "VICTORY: EACH ARMY HAS RESOLVE. IT DRAINS AS MEN FALL, IF YOUR GENERAL DIES, AND WHILE THE ENEMY HOLDS MORE OF THE THREE OBJECTIVES (A B C). AT ZERO THE ARMY BREAKS.\n\n"
        "SKIRMISH FIELDS ARE MIRRORED AND BUDGETS EQUAL, SO THE ODDS ARE EVEN. HISTORY BATTLES ARE NOT: THEY ARE AS THEY WERE.\n\n"
        "NATION: GROW A STONE-AGE TRIBE INTO A SUPERPOWER. EACH SEASON YOU MAY ATTACK ONE NEIGHBOUR WHILE RIVALS STRIKE YOUR BORDERS. COMMAND EACH FRONT YOURSELF OR DELEGATE IT TO YOUR GENERALS. LAND FEEDS RESEARCH, AND RESEARCH BRINGS NEW AGES OF WAR.\n\n"
        "ONLINE: ONE PLAYER HOSTS (UDP PORT 27183), THE OTHER JOINS BY ADDRESS." };
    U.para(PAGES[helpPage], 30, 34, W - 60, PX, INK);
    char s[32]; snprintf(s, sizeof s, "PAGE %d/4", helpPage + 1); U.textC(s, W * 0.5f, H - 40, PX, DIM);
    if (button(W * 0.5f - 130, H - 28, 80, 16, "PREV", helpPage > 0)) helpPage--; if (button(W * 0.5f - 40, H - 28, 80, 16, "BACK") || (keyQ.size() && keyQ[0] == VK_ESCAPE)) setSt(ST_TITLE); if (button(W * 0.5f + 50, H - 28, 80, 16, "NEXT", helpPage < 3)) helpPage++;
}
static void online() {
    float W = (float)R.W, H = (float)R.H; titleBg(); float cx = W * 0.5f; U.textC("ONLINE 1V1", cx, 20, PX * 3, GOLD);
    U.textC("BOTH PLAYERS NEED THIS SAME VERSION. THE HOST NEEDS UDP PORT 27183 OPEN.", cx, 46, PX, DIM);
    float x = cx - 130, y = 70, w = 260; char s[96];
    snprintf(s, sizeof s, "ERA: %s", ERAS[skEra].name); if (button(x, y, w, 16, s)) skEra = (skEra + 1) % NERAS; y += 18;
    snprintf(s, sizeof s, "FIELD: %s", MK_NAME[skMap]); if (button(x, y, w, 16, s)) skMap = (skMap + 1) % NMK; y += 18;
    snprintf(s, sizeof s, "ARMY SIZE: %d", BUDGETS[skBudget]); if (button(x, y, w, 16, s)) skBudget = (skBudget + 1) % 3; y += 22;
    if (button(x, y, w, 20, "HOST A GAME", true, true)) { if (NET.start(true, "")) { S = Session(); S.mode = SM_ONLINE; S.me = 0; u32 sd = GetTickCount() | 1; NET.setup.seed = rnd32(sd); NET.setup.era = (u8)skEra; NET.setup.mapKind = (u8)skMap; NET.setup.biome = 255; NET.setup.budget = (u16)BUDGETS[skBudget]; setSt(ST_LOBBY); } } y += 28;
    U.text("JOIN ADDRESS (TYPE IT):", x, y, PX, INK); y += 10; U.rect(x, y, w, 16, V(0.02f, 0.02f, 0.02f), 0.9f); U.frame(x, y, w, 16, GOLD, 1); char ip[80]; snprintf(ip, sizeof ip, "%s%s", ipText, fmodf(g_time, 1) < 0.5f ? "_" : ""); U.text(ip, x + 4, y + 5, PX, INK); y += 20;
    for (char c : charQ) { size_t l = strlen(ipText); if (c == 8) { if (l) ipText[l - 1] = 0; } else if (((c >= '0' && c <= '9') || c == '.' || c == ':' || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '-') && l < 60) { ipText[l] = c; ipText[l + 1] = 0; } }
    if (button(x, y, w, 20, "JOIN")) { if (NET.start(false, ipText)) { S = Session(); S.mode = SM_ONLINE; S.me = 1; setSt(ST_LOBBY); } } y += 26;
    if (NET.status[0]) U.textC(NET.status, cx, y, PX, REDC); y += 14;
    if (button(x, y, w, 16, "BACK") || (keyQ.size() && keyQ[0] == VK_ESCAPE)) setSt(ST_TITLE);
}
static void lobby() {
    float W = (float)R.W, H = (float)R.H; titleBg(); float cx = W * 0.5f; U.textC(NET.isHost ? "HOSTING" : "JOINING", cx, 30, PX * 3, GOLD);
    if (!NET.poll(g_time)) { U.textC(NET.status, cx, 80, PX, REDC); }
    U.textC(NET.status, cx, 70, PX, INK);
    if (NET.isHost) { std::string ips = Net::localIPs(); char s[200]; snprintf(s, sizeof s, "YOUR ADDRESSES: %s", ips.c_str()); U.textC(s, cx, 84, PX, DIM); }
    static double t0 = 0; if (g_time - t0 > 0.2) { t0 = g_time; if (NET.isHost) { if (NET.havePeer) NET.sendSetup(); } else if (!NET.gotSetup) NET.sendHello(); }
    bool ok = NET.isHost ? NET.havePeer : NET.gotSetup;
    if (ok) { NetSetup& su = NET.setup; S.seed = su.seed; S.era[0] = S.era[1] = su.era; S.mapKind = su.mapKind; S.biome = -1; S.budget[0] = S.budget[1] = su.budget; S.army[0].clear(); S.army[1].clear(); NET.armySent = false; beginMuster(SM_ONLINE); }
    if (button(cx - 60, H - 40, 120, 16, "CANCEL") || (keyQ.size() && keyQ[0] == VK_ESCAPE)) { NET.close(); setSt(ST_ONLINE); }
}

// ---------------------------------------------------------------- muster: pick your regiments
static void musterPreview(Pass& P, int def) {
    if (def < 0) return; const UnitDef& d = UNITS[def]; float W = (float)R.W, H = (float)R.H;
    int vx = (int)(W - 170), vy = 40, vw = 160, vh = 120; float sz = d.flags & F_VEHICLE ? 9.0f : (d.flags & F_BEAST) ? 9.0f : d.cls == C_AIR ? 8.0f : d.model == M_MECH ? 16.0f : d.model == M_TREBUCHET ? 10.0f : 4.0f;
    float a = g_time * 0.6f; vec3 at = V(0, sz * 0.3f, 0), eye = at + V(sinf(a) * sz, sz * 0.45f, cosf(a) * sz);
    Cam c = makeCam(eye, at, 0.8f, vx, vy, vw, vh, 0.1f, 200);
    P.on = true; P.x = vx; P.y = vy; P.w = vw; P.h = vh; P.vp = c.vp; P.cam = eye; P.sun = norm(V(0.4f, 0.8f, 0.3f)); P.fog = V(0.1f, 0.08f, 0.06f); P.fogNear = 100; P.fogFar = 200; sky(P, V(0.18f, 0.15f, 0.12f), V(0.08f, 0.06f, 0.05f));
    Draw& D = SC.D; D.m.o = &P.world; D.g.o = &P.glow; D.lowDetail = false; D.m.cyl(V(0, -0.3f, 0), sz * 0.5f, 0.3f, 10, V(0.35f, 0.3f, 0.24f), V(0.25f, 0.2f, 0.16f), 0, 4);
    D.unit(d, S.me, V(0, d.cls == C_AIR ? 1.5f : 0, 0), 0.3f, g_time * 3, fmodf(g_time, 2) < 0.3f ? 1 : 0, d.cls == C_AIR, g_time, 1, 0, false, d.cls == C_AIR ? 1 : 0);
}
static void muster() {
    float W = (float)R.W, H = (float)R.H; int era = S.era[S.me]; std::vector<int>& army = S.army[S.me]; int budget = S.budget[S.me];
    char s[160]; snprintf(s, sizeof s, "MUSTER: %s", ERAS[era].name); U.text(s, 10, 8, PX * 2, GOLD);
    if (S.mode == SM_CAMPAIGN) { Front& f = CP.fronts[S.front]; snprintf(s, sizeof s, "%s: %s", f.att == 0 ? "ATTACK ON" : "DEFENCE OF", CP.prov[f.to].name); U.text(s, 10, 26, PX, INK); }
    std::vector<int> pool = eraUnits(era); float y = 40; musterHover = -1; int spent = armyCost(army);
    U.text("REGIMENT", 10, y - 10, PX, DIM); U.text("MEN  COST", 160, y - 10, PX, DIM);
    for (int d : pool) { const UnitDef& u = UNITS[d]; bool hov = inRect(10, y, 280, 15); if (hov) { musterHover = d; musterLast = d; } U.rect(10, y, 280, 15, hov ? V(0.25f, 0.2f, 0.14f) : V(0.12f, 0.1f, 0.08f), 0.85f); U.text(u.name, 14, y + 4, PX, INK); snprintf(s, sizeof s, "%3d  %4d", u.count, u.cost); U.text(s, 160, y + 4, PX, spent + u.cost <= budget ? INK : REDC);
        if (button(250, y + 1, 36, 13, "ADD", spent + u.cost <= budget && army.size() < 14)) { army.push_back(d); std::sort(army.begin(), army.end()); A.play(S_PAPER, 0.5f); } y += 17; }
    // the army so far
    float ax = 300; y = 40; U.text("YOUR ARMY", ax, y - 10, PX, DIM);
    { int i = 0; while (i < (int)army.size()) { int d = army[i], n = 0; while (i + n < (int)army.size() && army[i + n] == d) n++; snprintf(s, sizeof s, "%dx %s", n, UNITS[d].name); bool hov = inRect(ax, y, 160, 13); if (hov) { musterHover = d; musterLast = d; } U.text(s, ax + 2, y + 3, PX, INK); if (button(ax + 140, y, 24, 12, "-")) { army.erase(army.begin() + i); A.play(S_PAPER, 0.4f, 0.8f); break; } y += 14; i += n; } }
    snprintf(s, sizeof s, "SPENT %d / %d   REGIMENTS %d/14", spent, budget, (int)army.size()); U.text(s, ax, H - 64, PX, spent <= budget ? GOLD : REDC);
    // details of the hovered regiment
    int show = musterHover >= 0 ? musterHover : musterLast;
    if (show >= 0) { const UnitDef& u = UNITS[show]; float dx = W - 170, dy = 166; U.frame(dx - 2, 38, 168, 124, GOLD * 0.6f, 0.9f); U.text(u.name, dx, dy, PX, GOLD); dy += 10;
        snprintf(s, sizeof s, "%s  %d MEN", CLS_NAME[u.cls], u.count); U.text(s, dx, dy, PX, INK); dy += 9;
        snprintf(s, sizeof s, "HP %d  ARMOUR %d  SPEED %.1f", (int)u.hp, u.armor, u.speed); U.text(s, dx, dy, PX, INK); dy += 9;
        if (u.range > 6) { snprintf(s, sizeof s, "RANGE %d  DMG %d  PIERCE %d", (int)u.range, (int)u.dmg, u.ap); U.text(s, dx, dy, PX, INK); dy += 9; }
        snprintf(s, sizeof s, "MELEE %d", (int)u.melee); U.text(s, dx, dy, PX, INK); dy += 9;
        std::string fl; if (u.flags & F_INDIRECT) fl += "FIRES OVER LINES. "; if (u.flags & F_AA) fl += "HITS AIRCRAFT. "; if (u.flags & F_CHARGE) fl += "CHARGES. "; if (u.flags & F_FEAR) fl += "TERRIFYING. "; if (u.flags & F_HOVER) fl += "CROSSES WATER. "; if (u.flags & F_SHIELD) fl += "SHIELDS. "; if (u.flags & F_INSPIRE) fl += "INSPIRES. "; if (u.flags & F_SUPPRESS) fl += "PINS DOWN. ";
        if (u.bonusMask) { fl += "STRONG VS "; bool first = true; for (int c = 0; c < NCLS; c++) if (u.bonusMask & CB(c)) { if (!first) fl += ", "; fl += CLS_NAME[c]; first = false; } fl += "."; }
        dy += U.para(fl.c_str(), dx, dy, 164, PX, GREENC); U.para(u.blurb, dx, dy + 2, 164, PX, DIM); }
    float bx = 300, by = H - 50;
    if (button(bx, by, 70, 18, "AUTO")) { army = autoArmy(era, budget, GetTickCount()); A.play(S_PAPER, 0.6f); }
    if (button(bx + 74, by, 70, 18, "CLEAR")) army.clear();
    bool ready = !army.empty() && spent <= budget;
    if (S.mode == SM_ONLINE) {
        if (NET.armySent) { U.text(NET.gotArmy ? "OPPONENT READY" : "WAITING FOR THE OPPONENT'S ARMY...", bx, by + 24, PX, INK); static double t0 = 0; if (g_time - t0 > 0.15) { t0 = g_time; NET.myArmy.clear(); for (int d : army) NET.myArmy.push_back((u16)d); NET.sendArmy(); }
            if (!NET.poll(g_time)) { flash("OPPONENT LEFT"); NET.close(); startDemo(); setSt(ST_ONLINE); return; }
            if (NET.gotArmy && NET.peerHasArmy) { int them = 1 - S.me; S.army[them].clear(); for (u16 d : NET.peerArmy) if (d < UNITS.size() && UNITS[d].era == S.era[them]) S.army[them].push_back(d); startBattle(); setSt(ST_BATTLE); S.layout = 0; return; } }
        else if (button(bx + 148, by, 150, 18, "READY", ready, true)) NET.armySent = true;
        if (!NET.armySent) NET.poll(g_time);
    } else if (button(bx + 148, by, 150, 18, "TO THE FIELD", ready, true)) { if (S.mode == SM_CAMPAIGN) { Front& f = CP.fronts[S.front]; int foe = f.att == 0 ? f.def : f.att; S.army[1] = autoArmy(S.era[1], S.budget[1], S.seed + 17); (void)foe; } startBattle(); setSt(ST_BATTLE); S.layout = 0; }
    if (button(bx, by + 20, 70, 14, "BACK") || (keyQ.size() && keyQ[0] == VK_ESCAPE)) { if (S.mode == SM_ONLINE) NET.close(); setSt(S.mode == SM_CAMPAIGN ? ST_CAMP_FRONTS : S.mode == SM_ONLINE ? ST_ONLINE : ST_SKIRMISH); }
}

// ---------------------------------------------------------------- the nation
static std::vector<Vtx> campMesh; static int campMeshTurn = -1; static u32 campMeshKey = 0;
static void buildCampMesh() {
    campMesh.clear(); Mesh m; m.o = &campMesh; float s = 2.4f / CGW; float ox = -1.2f, oz = -0.66f * 2.4f / 0.66f * 0.5f * 0.66f;
    oz = -(CGH * s) * 0.5f;
    for (int i = 0; i < CGW; i++) for (int j = 0; j < CGH; j++) {
        int p = CP.owner[i * CGH + j]; vec3 c; float x0 = ox + i * s, z0 = oz + (CGH - 1 - j) * s;
        if (p == 255) { float w = 0.5f + 0.5f * sinf(i * 0.9f + j * 0.4f); c = mix(hex(0x9ab8c8), hex(0xa8c4d0), w * 0.3f); Vtx q[6]; vec3 P0 = V(x0, 0.003f, z0), P1 = V(x0 + s, 0.003f, z0), P2 = V(x0 + s, 0.003f, z0 + s), P3 = V(x0, 0.003f, z0 + s); m.quad(P0, P1, P2, P3, V(0, 1, 0), c, 1); (void)q; continue; }
        const Province& pr = CP.prov[p]; vec3 base = hex(0xe0d4b4); c = pr.owner >= 0 ? mix(base, CP.nat[pr.owner].col, 0.45f) : mix(base, hex(0x8a7a60), 0.25f);
        bool border = false; for (int d = 0; d < 4; d++) { int ii = i + (d == 0) - (d == 1), jj = j + (d == 2) - (d == 3); if (ii < 0 || jj < 0 || ii >= CGW || jj >= CGH) continue; if (CP.owner[ii * CGH + jj] != p) border = true; }
        if (border) c = c * 0.62f; if (p == CP.selFrom || p == CP.selTo) c = c * 1.15f + V(0.05f, 0.05f, 0.0f);
        m.quad(V(x0, 0.004f, z0), V(x0 + s, 0.004f, z0), V(x0 + s, 0.004f, z0 + s), V(x0, 0.004f, z0 + s), V(0, 1, 0), c, 1);
    }
}
static vec3 campPos(const Province& p) { float s = 2.4f / CGW; return V(-1.2f + p.x * 2.4f, 0.01f, -(CGH * s) * 0.5f + (CGH - 1 - p.y / 0.66f * CGH) * s); }
static int campPick() { vec3 d = camRay(camTable, mx, my); if (d.y > -1e-4f) return -1; float t = -camTable.eye.y / d.y; vec3 p = camTable.eye + d * t; float s = 2.4f / CGW; float fx = (p.x + 1.2f) / 2.4f; float j = (CGH - 1) - (p.z + (CGH * s) * 0.5f) / s; float fy = (j + 0.5f) / CGH * 0.66f; return CP.provAt(fx, fy); }
static void drawCampTable(Pass& P) {
    P.on = true; P.x = camTable.vx; P.y = camTable.vy; P.w = camTable.vw; P.h = camTable.vh; P.vp = camTable.vp; P.cam = camTable.eye; P.sun = norm(V(-0.3f, 0.9f, -0.35f)); P.fog = hex(0x16100a); P.fogNear = 30; P.fogFar = 40; sky(P, hex(0x22180e), hex(0x0e0a06));
    u32 key = CP.turn * 1000 + (CP.selFrom + 1) * 31 + (CP.selTo + 1) * 7; for (int i = 0; i < NPROV; i++) key = key * 3 + CP.prov[i].owner + 1;
    if (key != campMeshKey) { buildCampMesh(); campMeshKey = key; }
    P.world.insert(P.world.end(), campMesh.begin(), campMesh.end()); Mesh m; m.o = &P.world; Mesh g; g.o = &P.glow; int style = ERAS[CP.nat[0].era].tableStyle; tableProps(m, g, style == 3 ? 2 : style, CP.nat[0].era);
    for (int i = 0; i < NPROV; i++) { const Province& p = CP.prov[i]; vec3 c = campPos(p); if (p.capital) { m.cyl(c, 0.025f, 0.05f, 6, V(0.85f, 0.75f, 0.3f), V(0.7f, 0.6f, 0.25f)); } else m.cyl(c, 0.012f, 0.02f, 5, V(0.3f, 0.25f, 0.2f), V(0.3f, 0.25f, 0.2f));
        if (p.owner >= 0) { vec3 nc = CP.nat[p.owner].col; m.box(c + V(0.03f, 0, -0.015f), c + V(0.07f, 0.03f, 0.015f), nc, nc * 0.8f); } for (int f = 0; f < p.fort; f++) m.box(c + V(-0.07f + f * 0.02f, 0, 0.02f), c + V(-0.055f + f * 0.02f, 0.02f, 0.035f), V(0.5f, 0.48f, 0.45f), V(0.4f, 0.38f, 0.35f)); }
    for (auto& f : CP.fronts) { vec3 a = campPos(CP.prov[f.from]), b = campPos(CP.prov[f.to]); vec3 col = f.att == 0 ? V(0.2f, 0.5f, 1) : V(1, 0.3f, 0.2f); g.strip(a + V(0, 0.01f, 0), b + V(0, 0.01f, 0), 0.012f, col * 0.7f, 0); vec3 d = norm(b - a), sd = V(-d.z, 0, d.x); g.tri(b + V(0, 0.01f, 0), b - d * 0.05f + sd * 0.03f + V(0, 0.01f, 0), b - d * 0.05f - sd * 0.03f + V(0, 0.01f, 0), V(0, 1, 0), col * 0.7f, 0); }
    if (CP.selFrom >= 0 && CP.selTo >= 0) { vec3 a = campPos(CP.prov[CP.selFrom]), b = campPos(CP.prov[CP.selTo]); g.strip(a + V(0, 0.012f, 0), b + V(0, 0.012f, 0), 0.016f, V(0.3f, 0.6f, 1) * (0.6f + 0.4f * sinf(g_time * 5)), 0); }
    for (int i = 0; i < NPROV; i++) { float sx, sy; if (camProject(camTable, campPos(CP.prov[i]) + V(0, 0.02f, 0), sx, sy)) UL.textC(CP.prov[i].name, sx, sy + 6, PX, CP.prov[i].owner == 0 ? V(0.7f, 0.85f, 1) : INK, 0.9f); }
}
static void campBattle(int fi) {
    Front& f = CP.fronts[fi]; S = Session(); S.mode = SM_CAMPAIGN; S.front = fi; S.me = 0; S.defending = f.att != 0; int foe = f.att == 0 ? f.def : f.att;
    S.era[0] = CP.nat[0].era; S.era[1] = CP.eraOf(foe); S.seed = CP.rng ^ (fi * 7919 + CP.turn * 31); if (!S.seed) S.seed = 1; S.mapKind = CP.prov[f.to].kind; S.biome = CP.prov[f.to].biome; S.aiLevel = tmin(2, CP.difficulty + (CP.turn > 12 ? 1 : 0));
    S.budget[0] = CP.budgetFor(0, S.defending, f.to); S.budget[1] = CP.budgetFor(foe, !S.defending, f.to); S.army[0].clear(); beginMuster(SM_CAMPAIGN);
}
static void campMap() {
    float W = (float)R.W, H = (float)R.H; char s[160];
    U.rect(0, 0, W, 12, V(0.06f, 0.05f, 0.04f), 0.95f); snprintf(s, sizeof s, "%s  SEASON %d  %s  PROVINCES %d/%d", CP.nat[0].name, CP.turn, ERAS[CP.nat[0].era].name, CP.count(0), NPROV); U.text(s, 4, 3, PX, GOLD);
    float pw = 180, px = W - pw - 4, py = 16; panel(px, py, pw, H - 20, 0.85f); float y = py + 4;
    U.text("THE POWERS", px + 4, y, PX, GOLD); y += 11;
    for (int n = 0; n < NNAT; n++) { const Nation& N_ = CP.nat[n]; if (!N_.alive) continue; U.rect(px + 4, y, 6, 6, N_.col, 1); snprintf(s, sizeof s, "%s %d", N_.name, CP.count(n)); U.text(s, px + 13, y, PX, n == 0 ? V(0.7f, 0.85f, 1) : INK); y += 9; snprintf(s, sizeof s, "  %s", ERAS[N_.era].name); U.text(s, px + 13, y, PX, DIM); y += 10; }
    float need = 18 + CP.nat[0].era * 7.0f; U.text("RESEARCH", px + 4, y, PX, GOLD); bar(px + 60, y + 1, pw - 66, 5, CP.nat[0].research / need, V(0.5f, 0.7f, 1)); y += 12;
    U.text("NEWS", px + 4, y, PX, GOLD); y += 10; for (int i = CP.nnews - 1; i >= 0 && y < H - 110; i--) y += U.para(CP.news[i], px + 4, y, pw - 8, PX, i == CP.nnews - 1 ? INK : DIM) + 2;
    int hov = (!overUI() && inRect(camTable.vx, camTable.vy, camTable.vw, camTable.vh)) ? campPick() : -1;
    if (hov >= 0) { const Province& p = CP.prov[hov]; snprintf(s, sizeof s, "%s  %s  %s%s", p.name, p.owner >= 0 ? CP.nat[p.owner].name : "FREE TRIBES", MK_NAME[p.kind], p.capital ? "  CAPITAL" : ""); U.rect(mx + 8, my + 8, Ui::textW(s, PX) + 6, 11, PANEL, 0.9f); U.text(s, mx + 11, my + 10, PX, INK); }
    if (CP.over) { U.textC(CP.won ? "SUPERPOWER" : "YOUR NATION HAS FALLEN", W * 0.4f, H * 0.4f, PX * 3, CP.won ? GOLD : REDC); if (button(W * 0.4f - 60, H * 0.4f + 30, 120, 18, "MAIN MENU")) { remove(campPath); campExists = false; setSt(ST_TITLE); } return; }
    if (mPress[0] && hov >= 0 && !clickedUI) {
        const Province& p = CP.prov[hov];
        if (p.owner == 0) { CP.selFrom = hov; CP.selTo = -1; A.play(S_CLICK, 0.5f); }
        else if (CP.selFrom >= 0 && CP.adjacent(CP.selFrom, hov)) { CP.selTo = hov; A.play(S_PAPER, 0.6f); }
        else { for (int k = 0; k < p.nadj; k++) if (CP.prov[p.adj[k]].owner == 0) { CP.selFrom = p.adj[k]; CP.selTo = hov; A.play(S_PAPER, 0.6f); break; } }
    }
    y = H - 96;
    if (CP.selTo >= 0) { const Province& t = CP.prov[CP.selTo]; snprintf(s, sizeof s, "ATTACK %s", t.name); U.text(s, px + 4, y, PX, GOLD); y += 9; snprintf(s, sizeof s, "ODDS %d%%  THEIR AGE: %s", (int)(CP.odds(0, t.owner, CP.selTo) * 100), ERAS[CP.eraOf(t.owner)].name); U.text(s, px + 4, y, PX, INK); y += 12; }
    else { U.para("CLICK A NEIGHBOURING PROVINCE TO PLAN AN ATTACK, OR END THE SEASON TO FORTIFY.", px + 4, y, pw - 8, PX, DIM); y += 22; }
    if (button(px + 4, H - 52, pw - 8, 18, CP.selTo >= 0 ? "MARCH! (END SEASON)" : "FORTIFY (END SEASON)", true, true)) {
        if (CP.selTo < 0) { for (int i = 0; i < NPROV; i++) if (CP.prov[i].owner == 0 && CP.prov[i].fort < 3) { bool border = false; for (int k = 0; k < CP.prov[i].nadj; k++) if (CP.prov[CP.prov[i].adj[k]].owner != 0) border = true; if (border) { CP.prov[i].fort++; break; } } CP.addNews("WE DIG IN AND BUILD WALLS."); }
        CP.planFronts(); if (CP.fronts.empty()) { CP.applyFronts(); CP.save(campPath); } else setSt(ST_CAMP_FRONTS);
    }
    if (button(px + 4, H - 30, pw - 8, 16, "SAVE AND LEAVE") || (keyQ.size() && keyQ[0] == VK_ESCAPE)) { CP.save(campPath); setSt(ST_TITLE); }
}
static void campFronts() {
    float W = (float)R.W, H = (float)R.H; char s[160]; float pw = 300, px = W * 0.5f - pw / 2, py = 30; panel(px, py, pw, H - 60, 0.9f);
    U.textC("THE FRONTS THIS SEASON", W * 0.5f, py + 6, PX * 2, GOLD); float y = py + 26; bool allDone = true;
    for (int i = 0; i < (int)CP.fronts.size(); i++) {
        Front& f = CP.fronts[i]; const char* an = CP.nat[f.att].name; const char* dn = f.def >= 0 ? CP.nat[f.def].name : "FREE TRIBES";
        snprintf(s, sizeof s, "%s ATTACK %s (%s)", an, CP.prov[f.to].name, dn); U.text(s, px + 6, y, PX, f.mine ? (f.att == 0 ? BLUEC : REDC) : INK); y += 9;
        if (f.result >= 0) { bool ourWin = f.mine && ((f.att == 0) == (f.result == 0)); snprintf(s, sizeof s, "   %s", f.result == 0 ? "THE ATTACKERS WON" : "THE DEFENDERS HELD"); U.text(s, px + 6, y, PX, f.mine ? (ourWin ? GREENC : REDC) : DIM); y += 12; continue; }
        allDone = false;
        if (f.mine) { snprintf(s, sizeof s, "   ODDS IF DELEGATED: %d%%", (int)((f.att == 0 ? f.odds : 1 - f.odds) * 100)); U.text(s, px + 6, y, PX, DIM); y += 10;
            if (button(px + 10, y, 130, 15, "COMMAND IT", true, true)) { campBattle(i); return; } if (button(px + 150, y, 130, 15, "DELEGATE")) { CP.resolveAuto(f); A.play(S_PAPER, 0.5f); } y += 19; }
        else { CP.resolveAuto(f); }
    }
    if (allDone && button(W * 0.5f - 70, H - 50, 140, 18, "CONTINUE", true, true)) { CP.applyFronts(); CP.save(campPath); setSt(ST_CAMP_MAP); }
}

// ---------------------------------------------------------------- frame
static float lastMx, lastMy;
static void frame(float dt) {
    g_time += dt; clickedUI = false; g_sounds = 0; uiRectsPrev = uiRects; uiRects.clear(); FR.clearAll(); uiLow.clear(); U.o = &FR.ui; UL.o = &uiLow; U.W = UL.W = (float)R.W; U.H = UL.H = (float)R.H; PX = 1;
    FR.time = g_time; FR.clear = V(0.05f, 0.04f, 0.03f);
    if (S.msgT > 0) S.msgT -= dt;
    layoutCams();
    // camera keys work on the field whenever it is on screen
    bool battle = st == ST_BATTLE; bool fieldShown = showField;
    if (battle || (fieldShown && st == ST_TITLE)) {
        float sp = S.camDist * 0.9f * dt; float fx = sinf(S.camYaw), fz = cosf(S.camYaw);
        if (battle) {
            bool ctrl = key(VK_CONTROL); float mvx = 0, mvz = 0;
            if (!ctrl) { if (key('W') || key(VK_UP)) mvz += 1; if (key('S') || key(VK_DOWN)) mvz -= 1; if (key('D') || key(VK_RIGHT)) mvx += 1; if (key('A') || key(VK_LEFT)) mvx -= 1; }
            if (mvx != 0 || mvz != 0) { if (S.layout == 2) { float sd = S.me ? -1.0f : 1.0f; S.tabFX = clampf(S.tabFX - mvx * sd * 110 * S.tabZoom * dt, 0, MAPW); S.tabFZ = clampf(S.tabFZ + mvz * sd * 110 * S.tabZoom * dt, 0, MAPW); }
                else { S.camT = S.camT + V(fx, 0, fz) * (sp * mvz) + V(-fz, 0, fx) * (sp * mvx); S.tutCam += sp; } }
            if (!ctrl && key('Q')) { S.camYaw -= 1.5f * dt; S.tutCam += dt * 20; } if (!ctrl && key('E')) { S.camYaw += 1.5f * dt; S.tutCam += dt * 20; }
            int wv = viewAt(mx, my);
            if (wheel != 0 && wv == 0) { S.camDist = clampf(S.camDist * powf(0.88f, wheel), 12, 320); S.tutCam += 10; }
            if (wheel != 0 && wv == 1) {   // zoom the table towards the cursor
                float px, pz; bool on = pickTable(mx, my, px, pz); float nz = clampf(S.tabZoom * powf(0.88f, wheel), 0.35f, 1.4f);
                if (on && nz < S.tabZoom) { S.tabFX = lerpf(S.tabFX, px, 0.3f); S.tabFZ = lerpf(S.tabFZ, pz, 0.3f); }
                if (nz >= 1.0f) { S.tabFX = lerpf(S.tabFX, 120, 0.4f); S.tabFZ = lerpf(S.tabFZ, 120, 0.4f); }
                S.tabZoom = nz;
            }
            if (mDown[2] && viewAt(pressX[2], pressY[2]) == 1) {   // middle-drag the table: slide the map
                float x0, z0, x1, z1; if (pickTable(lastMx, lastMy, x0, z0) && pickTable(mx, my, x1, z1)) { S.tabFX = clampf(S.tabFX - (x1 - x0), 0, MAPW); S.tabFZ = clampf(S.tabFZ - (z1 - z0), 0, MAPW); }
            } else if (mDown[2]) { S.camYaw += (mx - lastMx) * 0.01f; S.camPitch = clampf(S.camPitch + (my - lastMy) * 0.01f, 0.15f, 1.45f); S.tutCam += 1; }
        } else { S.camYaw += dt * 0.05f; }
        S.camT.x = clampf(S.camT.x, 0, MAPW); S.camT.z = clampf(S.camT.z, 0, MAPW);
        layoutCams();
    }
    for (int k : keyQ) { if (battle) battleKeys(k); else if (k == VK_TAB && false) {} }
    // menus and HUD (immediate mode: they also take the clicks)
    switch (st) {
    case ST_TITLE: title(); break; case ST_SKIRMISH: skirmish(); break; case ST_HISTORY: history(); break; case ST_HELP: help(); break;
    case ST_ONLINE: online(); break; case ST_WATCH: watchSetup(); break; case ST_LOBBY: lobby(); break; case ST_MUSTER: muster(); break;
    case ST_CAMP_MAP: campMap(); break; case ST_CAMP_FRONTS: campFronts(); break;
    case ST_BATTLE: battleHUD(); tutorialHUD(dt); battleOverlay(); break;
    }
    if (st == ST_BATTLE) battleInput();
    // simulation
    if (st == ST_BATTLE || st == ST_TITLE || st == ST_SKIRMISH || st == ST_HISTORY || st == ST_HELP || st == ST_ONLINE || st == ST_LOBBY || st == ST_WATCH) {
        stepSim(dt); if (S.mode == SM_DEMO && B.phase == Battle::OVER && B.time - B.endT > 6) startDemo();
        S.fogT -= dt; if (S.fogT <= 0) { S.fogT = 0.25f; SC.applyFog(B, S.spectate || S.mode == SM_DEMO || B.phase == Battle::OVER); }
        SC.stepFx(dt, B.map);
        A.ambience = clampf(1.0f - S.camDist / 400.0f, 0.1f, 1.0f); A.intensity = A.intensity * (1 - dt * 0.3f);
    }
    // views
    float alpha = clampf((float)(S.acc / DT), 0, 1); if (S.mode == SM_ONLINE && S.stalled) alpha = 1;
    if (st == ST_CAMP_MAP || st == ST_CAMP_FRONTS) drawCampTable(FR.pass[1]);
    else if (st == ST_MUSTER) musterPreview(FR.pass[0], musterHover >= 0 ? musterHover : musterLast);
    else { if (showField) drawField(FR.pass[0], alpha); if (showTable && (st == ST_BATTLE)) drawTable(FR.pass[1]); }
    if (st == ST_BATTLE && showField && showTable && S.layout == 0) { U.rect(0, (float)camTable.vy - 1, (float)R.W, 2, V(0.3f, 0.22f, 0.12f), 1); }
    FR.ui.insert(FR.ui.begin(), uiLow.begin(), uiLow.end());
    lastMx = mx; lastMy = my;
}

// ---------------------------------------------------------------- window
static WINDOWPLACEMENT g_wp = { sizeof(g_wp) };
static void toggleFullscreen() {
    DWORD stl = GetWindowLong(g_hwnd, GWL_STYLE);
    if (stl & WS_OVERLAPPEDWINDOW) { MONITORINFO mi = { sizeof(mi) }; if (GetWindowPlacement(g_hwnd, &g_wp) && GetMonitorInfo(MonitorFromWindow(g_hwnd, MONITOR_DEFAULTTOPRIMARY), &mi)) { SetWindowLong(g_hwnd, GWL_STYLE, stl & ~WS_OVERLAPPEDWINDOW); SetWindowPos(g_hwnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED); } }
    else { SetWindowLong(g_hwnd, GWL_STYLE, stl | WS_OVERLAPPEDWINDOW); SetWindowPlacement(g_hwnd, &g_wp); SetWindowPos(g_hwnd, NULL, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED); }
    if (g_rinit) R.dirty = true;
}
static void mouseAt(LPARAM lp) { if (!g_rinit) return; float x = (float)(short)LOWORD(lp), y = (float)(short)HIWORD(lp); mx = x * R.W / (float)tmax(1u, R.scExt.width); my = y * R.H / (float)tmax(1u, R.scExt.height); }
static LRESULT CALLBACK wndProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CLOSE: g_running = false; return 0;
    case WM_SIZE: if (g_rinit) R.dirty = true; return 0;
    case WM_KILLFOCUS: memset(keyDown, 0, sizeof keyDown); memset(mDown, 0, sizeof mDown); return 0;
    case WM_MOUSEMOVE: mouseAt(lp); return 0;
    case WM_LBUTTONDOWN: case WM_RBUTTONDOWN: case WM_MBUTTONDOWN: { mouseAt(lp); int b = msg == WM_LBUTTONDOWN ? 0 : msg == WM_RBUTTONDOWN ? 1 : 2; mDown[b] = mPress[b] = true; pressX[b] = mx; pressY[b] = my; pressUI[b] = overUI(); SetCapture(h); return 0; }
    case WM_LBUTTONUP: case WM_RBUTTONUP: case WM_MBUTTONUP: { mouseAt(lp); int b = msg == WM_LBUTTONUP ? 0 : msg == WM_RBUTTONUP ? 1 : 2; mDown[b] = false; mRel[b] = true; if (!mDown[0] && !mDown[1] && !mDown[2]) ReleaseCapture(); return 0; }
    case WM_MOUSEWHEEL: wheel += GET_WHEEL_DELTA_WPARAM(wp) / 120.0f; return 0;
    case WM_CHAR: if (wp < 128) charQ += (char)wp; return 0;
    case WM_SYSKEYDOWN: if (wp == VK_F4) { g_running = false; return 0; } if (wp == VK_RETURN) { toggleFullscreen(); return 0; } // fallthrough
    case WM_KEYDOWN: keyDown[wp & 255] = true; if (!(lp & (1 << 30))) { if (wp == VK_F11) toggleFullscreen(); else if (wp == VK_F12) { char p[MAX_PATH]; snprintf(p, sizeof p, "%swarr_shot.png", g_dir); strncpy(R.shotPath, p, sizeof R.shotPath - 1); } else if (wp == 'N' && key(VK_CONTROL)) A.musicOn = A.musicOn > 0 ? 0.0f : 1.0f; else keyQ.push_back((int)wp); } return 0;
    case WM_KEYUP: case WM_SYSKEYUP: keyDown[wp & 255] = false; return 0;
    }
    return DefWindowProcA(h, msg, wp, lp);
}

// headless check that battles run to an end: --selftest prints a report and exits
static int selfTest() {
    FILE* f = fopen("warr_selftest.txt", "w"); if (!f) return 1; int bad = 0;
    for (int e = 0; e < NERAS; e++) {
        S = Session(); S.mode = SM_DEMO; S.me = 0; S.spectate = true; S.seed = 1000 + e * 77; S.era[0] = S.era[1] = e; S.mapKind = MK_RANDOM; S.biome = -1; S.aiLevel = 2;
        S.army[0] = autoArmy(e, 1200, S.seed); S.army[1] = autoArmy(e, 1200, S.seed + 3); startBattle(); B.ready[0] = B.ready[1] = true;
        std::vector<Cmd> none; int steps = 0; while (B.phase != Battle::OVER && steps < 20 * 60 * 21) { B.step(none); steps++; }
        fprintf(f, "%-10s map %-14s winner %d  time %4.0fs  losses %d/%d  resolve %.0f/%.0f\n", ERAS[e].name, MK_NAME[B.map.kind < NMK ? B.map.kind : 0], B.winner, B.time, B.losses[0], B.losses[1], B.resolve[0], B.resolve[1]);
        if (B.phase != Battle::OVER) bad++;
    }
    for (int h = 0; h < NHIST; h++) {
        S = Session(); S.mode = SM_HISTORY; S.hist = h; S.me = 0; S.spectate = true; S.seed = HIST[h].seed; S.era[0] = HIST[h].era[0]; S.era[1] = HIST[h].era[1]; S.aiLevel = 2; S.mapKind = HIST[h].map; S.biome = HIST[h].biome;
        for (int sd = 0; sd < 2; sd++) { S.army[sd].clear(); for (int k = 0; k < 8 && HIST[h].army[sd][k].unit; k++) { int u = unitByName(HIST[h].army[sd][k].unit); if (u < 0) { fprintf(f, "missing unit %s\n", HIST[h].army[sd][k].unit); bad++; } else for (int n = 0; n < HIST[h].army[sd][k].n; n++) S.army[sd].push_back(u); } }
        S.mode = SM_DEMO; startBattle(); B.ready[0] = B.ready[1] = true; std::vector<Cmd> none; int steps = 0; while (B.phase != Battle::OVER && steps < 20 * 60 * 21) { B.step(none); steps++; }
        fprintf(f, "%-12s winner %d  time %4.0fs  losses %d/%d\n", HIST[h].name, B.winner, B.time, B.losses[0], B.losses[1]); if (B.phase != Battle::OVER) bad++;
    }
    fclose(f); return bad;
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR, int) {
    GetModuleFileNameA(0, g_dir, MAX_PATH); char* sl = strrchr(g_dir, '\\'); if (sl) sl[1] = 0; else g_dir[0] = 0;
    char lp[MAX_PATH]; snprintf(lp, sizeof lp, "%swarr.log", g_dir); g_log = fopen(lp, "w");
    snprintf(campPath, sizeof campPath, "%swarr_nation.sav", g_dir); { FILE* f = fopen(campPath, "rb"); if (f) { campExists = true; fclose(f); } }
    initUnits();
    int argc = 0; LPWSTR* wv = CommandLineToArgvW(GetCommandLineW(), &argc); std::vector<std::string> args; for (int i = 1; i < argc; i++) { char b[512]; WideCharToMultiByte(CP_UTF8, 0, wv[i], -1, b, 512, 0, 0); args.push_back(b); }
    std::string shot; int shotFrames = 120, shotState = -1, shotEra = -1, shotLayout = 0;
    for (size_t i = 0; i < args.size(); i++) { if (args[i] == "--selftest") { int r = selfTest(); return r; } if (args[i] == "--shot" && i + 1 < args.size()) shot = args[++i]; if (args[i] == "--frames" && i + 1 < args.size()) shotFrames = atoi(args[++i].c_str()); if (args[i] == "--state" && i + 1 < args.size()) shotState = atoi(args[++i].c_str()); if (args[i] == "--era" && i + 1 < args.size()) shotEra = atoi(args[++i].c_str()); if (args[i] == "--layout" && i + 1 < args.size()) shotLayout = atoi(args[++i].c_str()); }
    WNDCLASSA wc = {}; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.hIcon = LoadIcon(0, IDI_APPLICATION); wc.lpszClassName = "warr"; RegisterClassA(&wc);
    RECT r = { 0, 0, 1280, 720 }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    g_hwnd = CreateWindowA("warr", "WARR", WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, 0, 0, hi, 0);
    R.init(g_hwnd, hi); g_rinit = true; A.init();
    startDemo();
    if (shotState == 1) { u32 sd = 77; S = Session(); S.mode = SM_SKIRMISH; S.me = 0; S.seed = 4242; int e = shotEra >= 0 ? shotEra : E_MEDIEVAL; S.era[0] = S.era[1] = e; S.mapKind = MK_RANDOM; S.biome = -1; S.aiLevel = 1; S.army[0] = autoArmy(e, 1200, rnd32(sd)); S.army[1] = autoArmy(e, 1200, rnd32(sd)); startBattle(); B.ai[0] = true; st = ST_BATTLE; S.layout = shotLayout; }
    if (shotState == 2) { CP.generate(99, 1); st = ST_CAMP_MAP; }
    if (shotState == 3) { S.mode = SM_SKIRMISH; S.era[0] = S.era[1] = shotEra >= 0 ? shotEra : E_WW2; S.budget[0] = 1200; S.army[0].clear(); st = ST_MUSTER; musterLast = eraUnits(S.era[0])[2]; }
    if (shotState == 4) { st = ST_HISTORY; }
    if (shotState == 6) { wEra[0] = E_MEDIEVAL; wEra[1] = shotEra >= 0 ? shotEra : E_WW2; startWatch(); st = ST_BATTLE; }
    if (shotState == 7) { st = ST_WATCH; }
    if (shotState == 5) { startTutorial(); st = ST_BATTLE; if (shotEra > 0) { Cmd c; memset(&c, 0, sizeof c); c.kind = CK_READY; queueCmd(c); S.sel.push_back(2); S.sel.push_back(3); tutEnter(shotEra); } }
    LARGE_INTEGER fq, t0, t1; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&t0); int fno = 0;
    while (g_running) {
        MSG msg; while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); }
        QueryPerformanceCounter(&t1); float dt = (float)((t1.QuadPart - t0.QuadPart) / (double)fq.QuadPart); t0 = t1; dt = clampf(dt, 0, 0.05f); if (!shot.empty()) dt = 1 / 30.0f;
        if (R.dirty) R.makeSwap();
        frame(dt);
        mPress[0] = mPress[1] = mPress[2] = false; mRel[0] = mRel[1] = mRel[2] = false; wheel = 0; keyQ.clear(); charQ.clear();
        if (!shot.empty() && fno == shotFrames) strncpy(R.shotPath, shot.c_str(), sizeof R.shotPath - 1);
        R.draw(FR); fno++;
        if (!shot.empty() && fno > shotFrames) break;
    }
    NET.close(); A.shutdown(); R.shutdown(); return 0;
}
