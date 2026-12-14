// COOKING HANMA - a cheerful little cooking game in Hanma's kitchen. Five meals. It doesn't stay cheerful.
// Raw Win32 + Vulkan + waveOut, no libraries beyond the Khronos header that declares the Vulkan API.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <functional>
#include <algorithm>
#include <string>
#include "scene.h"
#include "ui.h"
#include "audio.h"

static FILE* g_log; static HWND g_wnd; static bool g_quiet; static char g_dir[MAX_PATH];
void logf_(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); if (g_log) { fprintf(g_log, "%s\n", b); fflush(g_log); } }
void fatal(const char* fmt, ...) { char b[2048]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); LOG("FATAL: %s", b); if (!g_quiet) MessageBoxA(g_wnd, b, "COOKING HANMA", MB_ICONERROR | MB_OK); ExitProcess(1); }

// ------------------------------------------------------------------ settings and progress
struct Config { int volume, music, fullscreen, vsync, half; };
static Config cfg = { 80, 70, 1, 1, 0 };
static char g_data[MAX_PATH];
static void chooseDataDir() {
    snprintf(g_data, MAX_PATH, "%s", g_dir); char p[MAX_PATH]; snprintf(p, MAX_PATH, "%shanma.cfg", g_dir); FILE* f = fopen(p, "a"); if (f) { fclose(f); return; }
    const char* ad = getenv("APPDATA"); if (!ad || !*ad) return; snprintf(g_data, MAX_PATH, "%s\\CookingHanma\\", ad); CreateDirectoryA(g_data, 0);
}
static void loadCfg() {
    char p[MAX_PATH]; snprintf(p, MAX_PATH, "%shanma.cfg", g_data); FILE* f = fopen(p, "r"); if (!f) return; char k[64]; int v;
    while (fscanf(f, "%63s %d", k, &v) == 2) { if (!strcmp(k, "volume")) cfg.volume = v; if (!strcmp(k, "music")) cfg.music = v; if (!strcmp(k, "fullscreen")) cfg.fullscreen = v; if (!strcmp(k, "vsync")) cfg.vsync = v; if (!strcmp(k, "half")) cfg.half = v; }
    fclose(f); cfg.volume = (int)clampf((float)cfg.volume, 0, 100); cfg.music = (int)clampf((float)cfg.music, 0, 100); cfg.fullscreen &= 1; cfg.vsync &= 1; cfg.half &= 1;
}
static void saveCfg() { if (g_quiet) return; char p[MAX_PATH]; snprintf(p, MAX_PATH, "%shanma.cfg", g_data); FILE* f = fopen(p, "w"); if (!f) return; fprintf(f, "volume %d\nmusic %d\nfullscreen %d\nvsync %d\nhalf %d\n", cfg.volume, cfg.music, cfg.fullscreen, cfg.vsync, cfg.half); fclose(f); }
struct Save { int unlocked, endA, endB; };
static Save SV = { 1, 0, 0 };
static void loadSave() { char p[MAX_PATH]; snprintf(p, MAX_PATH, "%shanma.sav", g_data); FILE* f = fopen(p, "r"); if (!f) return; char k[32]; int v; while (fscanf(f, "%31s %d", k, &v) == 2) { if (!strcmp(k, "unlocked")) SV.unlocked = (int)clampf((float)v, 1, 5); if (!strcmp(k, "endA")) SV.endA = v & 1; if (!strcmp(k, "endB")) SV.endB = v & 1; } fclose(f); }
static void writeSave() { if (g_quiet) return; char p[MAX_PATH]; snprintf(p, MAX_PATH, "%shanma.sav", g_data); FILE* f = fopen(p, "w"); if (!f) return; fprintf(f, "unlocked %d\nendA %d\nendB %d\n", SV.unlocked, SV.endA, SV.endB); fclose(f); }

// ------------------------------------------------------------------ window and input
static bool g_key[256], g_hit[256], g_mb, g_mbHit, g_mbUp, g_mbR, g_focus = true, g_quit, g_resized, g_lostFocus; static POINT g_cursor;
static LRESULT CALLBACK wndProc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    switch (m) {
    case WM_CLOSE: g_quit = true; return 0;
    case WM_SIZE: g_resized = true; return 0;
    case WM_SETFOCUS: g_focus = true; return 0;
    case WM_KILLFOCUS: g_focus = false; memset(g_key, 0, sizeof g_key); g_mb = false; g_lostFocus = true; return 0;
    case WM_ERASEBKGND: return 1;
    case WM_SYSCOMMAND: if ((wp & 0xfff0) == SC_KEYMENU || (wp & 0xfff0) == SC_SCREENSAVE) return 0; break;
    case WM_KEYDOWN: case WM_SYSKEYDOWN: { if (m == WM_SYSKEYDOWN && wp == VK_F4) { g_quit = true; return 0; } int k = (int)wp & 255; if (!(lp & (1 << 30))) g_hit[k] = true; g_key[k] = true; if (m == WM_SYSKEYDOWN && wp == VK_RETURN) { g_hit[VK_RETURN] = false; if (!(lp & (1 << 30))) g_hit[VK_F11] = true; } return 0; }
    case WM_KEYUP: case WM_SYSKEYUP: g_key[wp & 255] = false; return 0;
    case WM_LBUTTONDOWN: g_mb = g_mbHit = true; SetCapture(w); return 0; case WM_LBUTTONUP: g_mb = false; g_mbUp = true; ReleaseCapture(); return 0;
    case WM_RBUTTONDOWN: g_mbR = true; return 0;
    case WM_MOUSEMOVE: g_cursor.x = (short)LOWORD(lp); g_cursor.y = (short)HIWORD(lp); return 0;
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

// ------------------------------------------------------------------ core objects
static Renderer R; static Audio A; static FrameDesc F; static Ui U;
static float g_t, g_dt;                     // real time, this frame's (possibly slowed) step
static bool g_bot;                          // the self-test bot is at the controls
// the frame's pointer, in internal pixels
struct Ptr { float x, y; bool down, pressed, released; };
static Ptr P;

// ------------------------------------------------------------------ camera
struct CamDef { vec3 pos, tgt; float fov; };
enum CamId { CAM_WIDE, CAM_BOARD, CAM_POT, CAM_PAN, CAM_BOWL, CAM_DRAG, CAM_HANMA, CAM_TITLE, CAM_QTE, CAM_PLATE, CAM_WALL, CAM_COUNT };
static CamDef camDef(int id) {
    CamDef c;
    switch (id) {
    case CAM_BOARD: c.pos = V(0.0f, .38f, .37f); c.tgt = V(0.0f, 0.0f, -.02f); c.fov = 48; break;
    case CAM_POT: c.pos = V(POT_C.x + .04f, .46f, .34f); c.tgt = V(POT_C.x, .05f, -.08f); c.fov = 48; break;
    case CAM_PAN: c.pos = V(PAN_C.x - .06f, .42f, .34f); c.tgt = V(PAN_C.x, .02f, -.04f); c.fov = 48; break;
    case CAM_BOWL: c.pos = V(BOWL_C.x + .02f, .42f, .34f); c.tgt = V(BOWL_C.x, .03f, -.05f); c.fov = 48; break;
    case CAM_PLATE: c.pos = V(0.0f, .36f, .34f); c.tgt = V(0.0f, .02f, -.03f); c.fov = 46; break;
    case CAM_DRAG: c.pos = V(.46f, .66f, .52f); c.tgt = V(.46f, 0.0f, -.1f); c.fov = 52; break;
    case CAM_HANMA: c.pos = V(0.0f, .62f, .25f); c.tgt = V(0.0f, .66f, -.6f); c.fov = 40; break;
    case CAM_TITLE: c.pos = V(-.35f, .72f, 1.35f); c.tgt = V(0.05f, .3f, -.6f); c.fov = 50; break;
    case CAM_WALL: c.pos = V(-1.0f, .86f, -.55f); c.tgt = V(-1.18f, .9f, -1.5f); c.fov = 42; break;
    case CAM_QTE: c.pos = V(.06f, .74f, .52f); c.tgt = V(.02f, .05f, -.1f); c.fov = 48; break;
    default: c.pos = V(0.0f, .62f, .95f); c.tgt = V(0.0f, .24f, -.6f); c.fov = 54; break;
    }
    return c;
}
static int g_camId = CAM_TITLE; static CamDef g_cam = camDef(CAM_TITLE); static float g_shake, g_camSnap;
static vec3 g_cf, g_cr, g_cu; static float g_tx, g_ty;
static void cameraBasis() {
    vec3 f = norm(g_cam.tgt - g_cam.pos), r = norm(cross(f, V(0, 1, 0))), u = cross(r, f);
    g_cf = f; g_cr = r; g_cu = u; g_ty = tanf(g_cam.fov * PI / 360); g_tx = g_ty * (float)R.W / (float)tmax(1, R.H);
}
static bool project(vec3 p, float& sx, float& sy) {
    vec3 rel = p - g_cam.pos; float w = dot(rel, g_cf); if (w < 0.01f) return false;
    sx = (dot(rel, g_cr) / (g_tx * w) * .5f + .5f) * R.W; sy = (-dot(rel, g_cu) / (g_ty * w) * .5f + .5f) * R.H; return true;
}
static vec3 rayDir(float sx, float sy) { float nx = sx / R.W * 2 - 1, ny = sy / R.H * 2 - 1; return norm(g_cf + g_cr * (nx * g_tx) - g_cu * (ny * g_ty)); }
static vec3 hitPlane(float sx, float sy, float y) { vec3 d = rayDir(sx, sy); if (fabsf(d.y) < 1e-4f) d.y = -1e-4f; float t = (y - g_cam.pos.y) / d.y; if (t < 0) t = 5; return g_cam.pos + d * t; }

// ------------------------------------------------------------------ the story's state
static int g_meal = 0;                   // 0..4
static float g_hor = 0, g_horT = 0;      // horror, now and where it is heading
static int g_light = 0, g_lightPrev = 0; static float g_lightK = 1;   // lighting presets and the blend between them
static float g_flick = 1, g_flickT = 0, g_lightning = 0;
static int g_eyes = 0; static vec3 g_hanmaPos = { 0, FLOOR_Y, -.66f }; static float g_hanmaZ = -.66f, g_hanmaTilt = 0, g_hanmaWide = 0, g_hanmaOpen = 0, g_hanmaWave = 0, g_hanmaLean = 0; static bool g_hanmaGone, g_hatOff;
static float g_blink = 0, g_nextBlink = 2;
// the unsettling layer: a neck that grows, leaning in while you work, head twitches, flash frames, whispers
static float g_neck = 0, g_loom = 0, g_twitch = 0, g_twitchTo = 0, g_twitchT = 4, g_subT = 30, g_whisperT = 10, g_roll = 0, g_wordT = 0;
static int g_subFrames = 0, g_subWord = 0, g_wordSlot = -1, g_wordIdx = -1, g_figure = 0; static bool g_backTurn = false;
// the cook's left hand
static HandPose g_hand; static float g_handFlat = 0, g_handTremble = 0; static bool g_handVisible = true; static vec3 g_handHome;
static bool g_fingersLost = false;
// the knife
static vec3 g_knife = { .1f, .1f, .03f }; static float g_knifeDrop = 0, g_knifeBlood = 0; static bool g_knifeVisible = false; static float g_jitter = 0;
// screen fx
static float g_flash = 0; static vec3 g_flashCol = { 1, 1, 1 }; static float g_fade = 0, g_fadeT = 0, g_aberr = 0, g_glitch = 0, g_bloodVig = 0, g_tears = 0, g_slow = 1, g_slowT = 0;
static float g_heartT = 0, g_heartRate = 0;

// particles and splats
struct Part { vec3 p, v, c; float size, life; int kind; };
static std::vector<Part> g_parts;
struct Splat { vec3 p; float r, rT; vec3 c; int mat; };
static std::vector<Splat> g_splats;
static void spray(vec3 p, vec3 v, float spread, int n, vec3 col, int kind, float size) {
    for (int i = 0; i < n; i++) { Part q; q.p = p; q.v = v + V(rnd(-1, 1), rnd(-.3f, 1), rnd(-1, 1)) * spread; q.c = col * rnd(.8f, 1.1f); q.size = size * rnd(.6f, 1.3f); q.life = rnd(1.0f, 2.5f); q.kind = kind; g_parts.push_back(q); }
}
static void splat(vec3 p, float r, vec3 c, int mat) { if (g_splats.size() > 900) g_splats.erase(g_splats.begin()); Splat s = { p, 0.001f, r, c, mat }; g_splats.push_back(s); }

// chopping
struct ChopGame { int food; vec3 c; std::vector<float> lines; std::vector<int> done; std::vector<float> cuts; float limit, t; int misses, hits; float scoreSum; bool accident, fingersLine; int phase; float pressT; bool active; float lineZ; bool hanmaHand; };
static ChopGame CG;
struct Piece { int food; float a, b; bool cutA, cutB; vec3 off; float roll; };
static std::vector<Piece> g_pieces;      // the chopped food on the board
static bool g_boardFood = false;
// severed fingers
struct Bit { vec3 a, b; float r; bool nail; vec3 vel; bool held, inPot, inPan; float potAng, potR; float cook; float spin; };
static std::vector<Bit> g_bits; static int g_heldBit = -1;
// bowl, pot and pan
struct Floater { vec3 col; float r, ang, rad, h; int shape; };
static std::vector<Floater> g_bowlStuff, g_potStuff;
static vec3 g_bowlLiquid = { .95f, .85f, .5f }; static float g_bowlLevel = 0; static bool g_bowlSalad = false;
static vec3 g_potLiquid = { .75f, .45f, .25f }, g_potLiquidT = { .75f, .45f, .25f }; static float g_potLevel = .1f; static bool g_potOn = true; static float g_stirAng = 0;
static int g_panKind = 0;       // 0 none, 1 pancake, 2 finger sausages
static float g_panCook[2] = { 0, 0 }; static int g_panSide = 0; static float g_flipT = -1; static bool g_burnerPan = false, g_burnerPot = true;
static bool g_plate = false; static int g_plateKind = 0;   // 1 salad bowl moved? 2 pancake stack
// eggs
struct EggGame { int n, cur; float needle, speed, animT; bool cracking; bool good; float score; };
static EggGame EG; struct Shell { vec3 p, v; float rot, spin; bool half; int side; };
static std::vector<Shell> g_shells;
// stirring
struct StirGame { int where; float need, prog, ang, lastA, speed, good, total; int tool; vec3 from, to; bool active; bool haveLast; };
static StirGame SG;
// flipping
struct FlipGame { int flips, done; float score; bool active; };
static FlipGame FG;
// seasoning
struct SeasonGame { vec3 c; float r; int kind; int landed, need; int sectors[8]; float lastX, lastVX, shakeCD; vec3 shaker; bool active; };
static SeasonGame SN;
// final showdown
struct QteGame { float raise; std::vector<float> lines; std::vector<int> done; int hits; bool active, won, lost; };
static QteGame QG; static HandPose g_hHand; static bool g_hHandOn = false;
// dialogue
struct Talk { std::string text; int mood; float shown; float t; bool blocking; bool done; };
static Talk g_talk; static bool g_talkOn = false; static float g_talkHide = 0;
static std::string g_hint; static float g_hintT = 0;
// popups
struct Pop { std::string s; vec3 w; float sx, sy; float t; Col c; float k; };
static std::vector<Pop> g_pops;
// scores
struct StepScore { std::string name; float s; };
static std::vector<StepScore> g_scores;
static void addScore(const char* n, float s) { StepScore q = { n, clampf(s, 0, 1) }; g_scores.push_back(q); LOG("  score %-16s %.2f", n, s); }

// ------------------------------------------------------------------ sounds
static float g_sndT[S_COUNT];
static void sfx(int id, float g, float rate = 1, float pan = 0) { if (g_sndT[id] > 0) return; g_sndT[id] = 0.03f; A.play(id, g, rate, pan); }
static void voiceBlip(int mood) { if (mood >= 3) A.play(I_VOXBAD, .35f, rnd(.85f, 1.1f)); else A.play(I_VOX, .3f, (mood == 2 ? .82f : 1.0f) * rnd(.92f, 1.2f)); }

// ------------------------------------------------------------------ beats: each meal is a list of them
enum BK { B_CARD, B_SAY, B_CHOP, B_STIR, B_CRACK, B_FLIP, B_SEASON, B_DRAG, B_ACCIDENT, B_QTE, B_GRADE, B_DO, B_WAIT, B_FAKE, B_END };
static bool g_fakeAct = false; static int g_fakeSong = 0, g_leaveTries = 0;
struct Beat { BK k; std::string text; int a, b; float f; int cam; std::function<void()> fn; };
static std::vector<Beat> g_beats; static int g_bi = -1; static float g_bt = 0; static bool g_beatInit = false;
enum State { ST_TITLE, ST_PLAY };
static int g_state = ST_TITLE; static int g_page = 0, g_sel = 0; static bool g_paused = false;
static const char* MEAL_NAME[5] = { "Garden Salad", "Fluffy Pancakes", "Homestyle Stew", "Finger Sausages", "Hanma's Special" };

static Beat bt(BK k, const char* text = "", int a = 0, int b = 0, float f = 0, int cam = -1) { Beat x; x.k = k; x.text = text; x.a = a; x.b = b; x.f = f; x.cam = cam; return x; }
static Beat say(const char* t, int mood = 0, int cam = -1) { return bt(B_SAY, t, mood, 0, 0, cam); }
static Beat doo(std::function<void()> fn) { Beat x = bt(B_DO); x.fn = fn; return x; }
static Beat wait(float s) { return bt(B_WAIT, "", 0, 0, s); }

// lighting presets
enum LightId { L_DAY, L_NOON, L_SUNSET, L_GLOOM, L_NIGHT, L_DARK, L_END };
struct LightSet { vec3 sun, sunCol, fog, sky, ground; float amb, night, lamp, window, shadowK; vec3 lampCol; };
static LightSet lightSet(int id) {
    LightSet L; L.sun = norm(V(.25f, .9f, .5f)); L.shadowK = .85f; L.night = 0;
    switch (id) {
    case L_NOON: L.sunCol = V(1.0f, .97f, .9f); L.fog = V(.96f, .94f, .88f); L.sky = V(.3f, .58f, .98f); L.ground = V(.6f, .52f, .42f); L.amb = .62f; L.lamp = .6f; L.window = 1.0f; L.lampCol = V(1.0f, .85f, .6f); break;
    case L_SUNSET: L.sun = norm(V(-.35f, .7f, .55f)); L.sunCol = V(1.0f, .7f, .45f); L.fog = V(1.0f, .78f, .6f); L.sky = V(.62f, .36f, .5f); L.ground = V(.55f, .38f, .3f); L.amb = .5f; L.lamp = .8f; L.window = .8f; L.lampCol = V(1.0f, .75f, .45f); break;
    case L_GLOOM: L.sun = norm(V(-.35f, .7f, .55f)); L.sunCol = V(.6f, .42f, .35f); L.fog = V(.55f, .4f, .36f); L.sky = V(.35f, .18f, .25f); L.ground = V(.3f, .2f, .18f); L.amb = .38f; L.lamp = .7f; L.window = .4f; L.lampCol = V(1.0f, .6f, .4f); break;
    case L_NIGHT: L.sun = norm(V(.1f, .95f, .3f)); L.sunCol = V(.72f, .82f, .86f); L.fog = V(.32f, .36f, .38f); L.sky = V(.03f, .04f, .07f); L.ground = V(.18f, .2f, .2f); L.amb = .42f; L.night = 1; L.lamp = .6f; L.window = 0; L.lampCol = V(.75f, .85f, 1.0f); L.shadowK = .9f; break;
    case L_DARK: L.sun = norm(V(.1f, .95f, .3f)); L.sunCol = V(.3f, .08f, .07f); L.fog = V(.14f, .04f, .04f); L.sky = V(.01f, .0f, .01f); L.ground = V(.14f, .04f, .04f); L.amb = .22f; L.night = 1; L.lamp = 1.0f; L.window = 0; L.lampCol = V(1.0f, .15f, .08f); L.shadowK = .95f; break;
    case L_END: L.sunCol = V(1.0f, .95f, .88f); L.fog = V(.98f, .95f, .9f); L.sky = V(.4f, .62f, .95f); L.ground = V(.62f, .55f, .45f); L.amb = .7f; L.lamp = .5f; L.window = 1.0f; L.lampCol = V(1.0f, .9f, .7f); break;
    default: L.sunCol = V(1.0f, .95f, .86f); L.fog = V(.95f, .93f, .86f); L.sky = V(.35f, .6f, .95f); L.ground = V(.6f, .5f, .4f); L.amb = .6f; L.lamp = .6f; L.window = 1.0f; L.lampCol = V(1.0f, .86f, .62f); break;
    }
    return L;
}
static void setLight(int id, bool snap = false) { if (id == g_light && !snap) return; g_lightPrev = snap ? id : g_light; g_light = id; g_lightK = snap ? 1 : 0; }

// ------------------------------------------------------------------ resetting the kitchen between meals
static void resetHand() {
    memset(&g_hand, 0, sizeof g_hand); g_hand.skin = V(.98f, .82f, .7f); g_hand.sleeve = V(.95f, .55f, .62f); g_hand.armDir = V(-.75f, .35f, .55f); g_hand.flat = 0;
    for (int i = 0; i < 4; i++) g_hand.cut[i] = 1;
    if (g_fingersLost) { for (int i = 0; i < 4; i++) g_hand.cut[i] = .32f + .04f * (i % 2); g_hand.bandaged = true; }
}
static void clearTable() {
    g_pieces.clear(); g_boardFood = false; g_bowlStuff.clear(); g_potStuff.clear(); g_bowlLevel = 0; g_bowlSalad = false; g_panKind = 0; g_flipT = -1; g_shells.clear(); g_plate = false; g_plateKind = 0;
    g_parts.clear(); g_heldBit = -1; g_knifeVisible = false; CG.active = false; SG.active = false; FG.active = false; SN.active = false; QG.active = false; g_hHandOn = false;
    g_potLiquid = g_potLiquidT = V(.75f, .45f, .25f); g_potLevel = .1f; g_burnerPan = false; g_burnerPot = false;
    g_bits.erase(std::remove_if(g_bits.begin(), g_bits.end(), [](const Bit& b) { return !b.inPan; }), g_bits.end());
}
static void setMealLook(int meal) {
    static const int LI[5] = { L_DAY, L_NOON, L_SUNSET, L_NIGHT, L_DARK }; static const float HO[5] = { 0, .04f, .1f, .62f, 1.0f };
    setLight(LI[meal], true); g_hor = g_horT = HO[meal]; g_eyes = meal >= 4 ? 2 : meal >= 3 ? 1 : 0; g_hanmaZ = meal >= 4 ? -.5f : -.66f; g_hanmaTilt = meal >= 3 ? .18f : 0; g_hanmaWide = meal >= 4 ? .8f : meal >= 3 ? .35f : 0;
    g_neck = meal >= 4 ? .14f : meal >= 3 ? .05f : 0; g_loom = 0; g_twitch = g_twitchTo = 0; g_subT = meal >= 3 ? rnd(8, 16) : rnd(25, 45); g_subFrames = 0; g_figure = 0; g_backTurn = false;
    g_hanmaOpen = 0; g_hanmaGone = false; g_hatOff = false; g_tears = 0; g_heartRate = meal >= 3 ? .8f : 0;
    A.song = meal <= 1 ? 0 : meal == 2 ? 1 : meal == 3 ? 2 : 3;
    A.humK = meal >= 4 ? 0 : 1; A.rainK = meal == 3 ? 1.0f : meal == 4 ? .6f : 0; A.droneK = meal == 3 ? .5f : meal == 4 ? 1.0f : 0; A.tinnK = 0; A.simmerK = 0; A.sizzleK = 0;
}

// ------------------------------------------------------------------ minigame setup
static vec3 foodCentre(int k) { FoodDef d = foodDef(k); return V(.035f, BOARD_TOP + d.rMax, .03f); (void)d; }
static float fingerTipX() { float mx = -1; for (int i = 0; i < 4; i++) { vec3 p[4]; fingerJoints(g_hand, i, p); for (int k = 0; k < 4; k++) mx = tmax(mx, p[k].x); } return mx; }
static void placeHandOnFood(int k, float flat) {
    FoodDef d = foodDef(k); vec3 c = foodCentre(k);
    g_hand.flat = flat; g_handFlat = flat;
    g_hand.palm = V(c.x + d.x0 + (k == F_TOMATO || k == F_ONION ? -.03f : .012f), c.y + d.rMax + .016f, c.z - .004f);
    if (k == F_TOMATO || k == F_ONION) g_hand.palm.y = c.y + d.rMax * .6f + .016f;
    g_handHome = g_hand.palm; g_handVisible = true;
}
static void startChop(int food, int nLines, bool accident) {
    ChopGame& c = CG; c = ChopGame(); c.food = food; c.c = foodCentre(food); c.active = true; c.accident = accident; c.limit = 14 + nLines; c.t = 0; c.phase = 0; c.lineZ = c.c.z; c.hanmaHand = false;
    g_pieces.clear(); Piece p0 = { food, foodDef(food).x0, foodDef(food).x1, false, false, V(0, 0, 0), 0 }; g_pieces.push_back(p0); g_boardFood = true;
    placeHandOnFood(food, accident ? 1.0f : (g_fingersLost ? .6f : 0.0f));
    FoodDef d = foodDef(food);
    float lo = fingerTipX() - c.c.x + .016f, hi = d.x1 - .018f;
    if (food == F_TOMATO || food == F_ONION) { lo = tmax(lo, d.x0 + .012f); hi = d.x1 - .01f; }
    for (int i = 0; i < nLines; i++) { float u = nLines == 1 ? .5f : i / (float)(nLines - 1); c.lines.push_back(c.c.x + lerpf(hi, lo, u)); c.done.push_back(0); }
    g_knifeVisible = true; g_knife = V(c.c.x + d.x1 + .03f, BOARD_TOP + .07f, c.c.z);
}
static void startStir(int where, float revs, int tool, vec3 from, vec3 to) { SG = StirGame(); SG.where = where; SG.need = revs * 2 * PI; SG.tool = tool; SG.from = from; SG.to = to; SG.active = true; }
static void startCrack(int n) { EG = EggGame(); EG.n = n; EG.cur = 0; EG.speed = 2.4f; EG.animT = -1; }
static void startFlip(int kind, int flips) { FG = FlipGame(); FG.flips = flips; FG.active = true; g_panKind = kind; g_panCook[0] = g_panCook[1] = 0; g_panSide = 0; g_flipT = -1; g_burnerPan = true; }
static void startSeason(vec3 c, float r, int kind, int need) { SN = SeasonGame(); SN.c = c; SN.r = r; SN.kind = kind; SN.need = need; SN.active = true; SN.shaker = c + V(0, .2f, 0); }

// ------------------------------------------------------------------ the meals
static void buildMeal(int meal);
static void startMeal(int meal) {
    g_meal = meal; g_scores.clear(); g_splats.clear(); clearTable(); g_bits.clear();
    g_fingersLost = meal >= 3; g_leaveTries = 0; resetHand(); setMealLook(meal); buildMeal(meal); g_bi = 0; g_bt = 0; g_beatInit = false; g_state = ST_PLAY; g_paused = false; g_talkOn = false; g_knifeBlood = meal >= 3 ? .5f : 0;
    if (meal >= 3) for (int i = 0; i < 40; i++) splat(V(rnd(-.2f, .2f), BOARD_TOP + .0004f, rnd(-.1f, .14f)), rnd(.003f, .012f), V(.3f, .02f, .02f), M_BLOOD);
    LOG("meal %d: %s", meal + 1, MEAL_NAME[meal]);
}
static void fingersAccident();
static void buildMeal(int meal) {
    std::vector<Beat>& b = g_beats; b.clear();
    char num[32]; snprintf(num, sizeof num, "MEAL %d", meal + 1);
    Beat card = bt(B_CARD, MEAL_NAME[meal], meal); b.push_back(card);
    if (meal == 0) {
        b.push_back(doo([] { g_hanmaWave = 2.5f; }));
        b.push_back(say("Hello, sweetie! Welcome to Hanma's kitchen!", 0, CAM_WIDE));
        b.push_back(say("Today we're making a nice crunchy garden salad. Let's start with the cucumber!", 0));
        b.push_back(bt(B_CHOP, "Click along the glowing lines to chop!", F_CUCUMBER, 6, 0, CAM_BOARD));
        b.push_back(say("Wonderful! Now the tomato. Careful, it's juicy!", 0));
        b.push_back(bt(B_CHOP, "Chop the tomato into slices!", F_TOMATO, 4, 0, CAM_BOARD));
        b.push_back(doo([] { g_pieces.clear(); g_boardFood = false; g_bowlSalad = true; g_handVisible = false; g_knifeVisible = false;
            for (int i = 0; i < 26; i++) { Floater f; f.col = i % 3 == 0 ? V(.88f, .15f, .1f) : i % 3 == 1 ? V(.35f, .6f, .25f) : V(.55f, .78f, .35f); f.r = rnd(.012f, .02f); f.ang = rnd(0, 2 * PI); f.rad = rnd(0, .085f); f.h = rnd(0, .03f); f.shape = i % 3 == 2 ? 2 : 1; g_bowlStuff.push_back(f); } }));
        b.push_back(say("Into the bowl it all goes! Now toss it together, round and round.", 0, CAM_BOWL));
        b.push_back(bt(B_STIR, "Hold the button and stir in circles!", 1, 2, 5, CAM_BOWL));
        b.push_back(say("And a little drizzle of dressing on top!", 0));
        b.push_back(bt(B_SEASON, "Shake the bottle side to side over the bowl!", 3, 70, 0, CAM_BOWL));
        b.push_back(bt(B_GRADE));
    } else if (meal == 1) {
        b.push_back(doo([] { g_hanmaWave = 1.5f; }));
        b.push_back(say("Back for more? Hanma knew you would be! Pancakes today!", 0, CAM_WIDE));
        b.push_back(say("Hanma has been cooking for a very long time, you know. Ever so long. Ever so many helpers.", 0));
        b.push_back(say("First, three eggs into the bowl. Tap them right on the edge!", 0, CAM_BOWL));
        b.push_back(bt(B_CRACK, "Click when the needle is in the green!", 3, 0, 0, CAM_BOWL));
        b.push_back(say("Now whisk, whisk, whisk until it's nice and smooth!", 0));
        b.push_back(bt(B_STIR, "Hold the button and whisk in circles!", 1, 1, 6, CAM_BOWL));
        b.push_back(say("Into the pan! Flip it when the bottom turns golden.", 0, CAM_PAN));
        b.push_back(bt(B_FLIP, "Click to flip when it's golden brown!", 1, 2, 0, CAM_PAN));
        b.push_back(doo([] { g_panKind = 0; g_plate = true; g_plateKind = 2; g_burnerPan = false; }));
        b.push_back(say("Just a little syrup...", 0, CAM_PLATE));
        b.push_back(bt(B_SEASON, "Shake the syrup side to side!", 4, 60, 0, CAM_PLATE));
        b.push_back(bt(B_GRADE));
    } else if (meal == 2) {
        b.push_back(say("Hanma's homestyle stew! It's Hanma's VERY favourite.", 0, CAM_WIDE));
        b.push_back(doo([] { g_burnerPot = true; A.simmerK = .8f; }));
        b.push_back(say("The secret is speed, sweetie. Flat hand, like Hanma! Quick quick!", 0, CAM_BOARD));
        b.push_back(bt(B_CHOP, "Chop the carrot! Quick!", F_CARROT, 5, 0, CAM_BOARD));
        b.push_back(bt(B_ACCIDENT));
        b.push_back(say("...", 3, CAM_WIDE));
        b.push_back(say("Oh, sweetie.", 2, CAM_HANMA));
        b.push_back(say("Don't cry. Crying makes the meat tough.", 2));
        b.push_back(say("Look at the mess you made on Hanma's nice board.", 2));
        b.push_back(doo([] { g_hanmaOpen = 0; g_hanmaWide = .25f; }));
        b.push_back(say("Well! Nothing goes to waste in Hanma's kitchen. Into the pot!", 0, CAM_DRAG));
        b.push_back(bt(B_DRAG, "Pick them up and drop them in the pot.", 0, 0, 0, CAM_DRAG));
        b.push_back(say("Hush, Pip. HUSH. It isn't your turn.", 3, CAM_HANMA));
        b.push_back(say("Sorry, sweetie. Pip gets jealous when Hanma has a new helper.", 2));
        b.push_back(say("Now stir. Slowly. Let it all come together.", 2, CAM_POT));
        b.push_back(doo([] { A.song = 2; }));
        b.push_back(bt(B_STIR, "Stir.", 0, 0, 6, CAM_POT));
        b.push_back(bt(B_GRADE));
    } else if (meal == 3) {
        b.push_back(doo([] { g_backTurn = true; }));
        b.push_back(say("You came back! Of course you came back. Where else would you go?", 2, CAM_WIDE));
        b.push_back(say("Hanma heard you last night. Pacing, pacing. Trying the door. Hanma has the only key, sweetie.", 2));
        b.push_back(doo([] { g_backTurn = false; sfx(S_CRACK, .4f, .45f); g_shake = .006f; }));
        b.push_back(say("Hanma saved your leftovers. Sausages! Fry them up nice and brown.", 0, CAM_PAN));
        b.push_back(bt(B_FLIP, "Click to turn them when they're browned!", 2, 2, 0, CAM_PAN));
        b.push_back(say("Ooh, they smell lovely. Let Hanma try one. Just one.", 0, CAM_HANMA));
        b.push_back(doo([] { for (int k = 0; k < 7; k++) A.play(S_SPLAT, .3f, rnd(.4f, .55f), 0, k * .3f); A.play(S_GULP, .5f, .7f, 0, 2.3f); g_hanmaOpen = .6f; }));
        b.push_back(say("Mm. Mm. Mmmm. Mmmmmmm.", 3));
        b.push_back(doo([] { g_hanmaOpen = 0; }));
        b.push_back(say("You taste just like Pip did. Pip cried too. Pip cried and cried and cried.", 2));
        b.push_back(say("An onion now. Hold it tight. Oh... you can't, can you?", 2, CAM_BOARD));
        b.push_back(doo([] { A.play(S_LAUGH, .5f, .9f); }));
        b.push_back(bt(B_CHOP, "Chop the onion.", F_ONION, 5, 0, CAM_BOARD));
        b.push_back(doo([] { A.play(S_STING, .9f, .8f); A.play(S_SLAM, .8f); g_glitch = 1.2f; g_shake = .03f; g_flash = .4f; g_flashCol = V(.5f, 0, 0); g_hanmaWide = 1; g_hanmaOpen = 1; }));
        b.push_back(say("STOP LOOKING AT THE DOOR.", 3, CAM_HANMA));
        b.push_back(doo([] { g_hanmaOpen = 0; g_hanmaWide = .8f; }));
        b.push_back(say("...Sorry. Sorry, sweetie. Hanma just gets so lonely when they leave. They always leave.", 2));
        b.push_back(say("A pinch of salt.", 2, CAM_PAN));
        b.push_back(bt(B_SEASON, "Shake the salt.", 2, 50, 0, CAM_PAN));
        b.push_back(say("~ Chop chop, little fingers, chop them nice and small, Hanma keeps a piece of you, Hanma keeps you all ~", 3, CAM_WIDE));
        b.push_back(bt(B_GRADE));
    } else {
        b.insert(b.begin(), bt(B_FAKE));
        b.push_back(say("Last recipe, sweetie. Hanma's special.", 2, CAM_WIDE));
        b.push_back(say("Look. All of Hanma's helpers. Seven of them. Hanma kept a little piece of each one.", 2, CAM_WALL));
        b.push_back(say("Look how happy they are. Look how happy. There's you, at the end. You're happy too.", 3));
        b.push_back(say("Hanma's hands are so old, sweetie. So tired. Hanma needs nice new ones.", 2, CAM_HANMA));
        b.push_back(say("It needs a very special ingredient.", 3, CAM_HANMA));
        b.push_back(doo([] { g_hanmaZ = -.42f; }));
        b.push_back(say("Arm on the board. There. Good. Hold still, Hanma will do the chopping this time.", 3, CAM_QTE));
        b.push_back(bt(B_QTE, "CHOP HER HAND!", 0, 0, 0, CAM_QTE));
    }
}

// ------------------------------------------------------------------ hanma's lines during play (non-blocking)
static void hint(const char* s) { g_hint = s; g_hintT = 0; }
static void remark(const char* s, int mood) { g_talk.text = s; g_talk.mood = mood; g_talk.shown = 0; g_talk.t = 0; g_talk.blocking = false; g_talk.done = false; g_talkOn = true; g_talkHide = 3.2f; }
static void pop(const char* s, vec3 w, Col c, float k = 1.3f) { Pop p; p.s = s; p.w = w; p.t = 0; p.c = c; p.k = k; project(w, p.sx, p.sy); g_pops.push_back(p); }
static const char* rating(float s, Col& c) { if (s > .85f) { c = GOLD; return "PERFECT!"; } if (s > .6f) { c = MINT; return "GREAT!"; } if (s > .35f) { c = SKY; return "GOOD"; } c = GREY; return "OK"; }

// ------------------------------------------------------------------ the accident
static void severFingersAt(float x) {
    // every finger the blade crosses loses everything past it; the pieces stay on the board
    for (int i = 0; i < 4; i++) { vec3 p[4]; fingerJoints(g_hand, i, p); float total = 0, acc = 0; for (int k = 0; k < 3; k++) total += len(p[k + 1] - p[k]);
        float cutLen = -1;
        for (int k = 0; k < 3; k++) { float L = len(p[k + 1] - p[k]); if ((p[k].x - x) * (p[k + 1].x - x) <= 0 && fabsf(p[k + 1].x - p[k].x) > 1e-5f) { cutLen = acc + L * (x - p[k].x) / (p[k + 1].x - p[k].x); break; } acc += L; }
        if (cutLen < 0) continue; float f = cutLen / total; if (f >= g_hand.cut[i]) continue;
        Bit b; b.a = p[0] + norm(p[3] - p[0]) * cutLen; b.a.x = x + .002f; b.b = p[3]; b.b.y = tmin(b.b.y, b.a.y); b.r = FING_R[i]; b.nail = true; b.vel = V(rnd(.05f, .2f), .2f, rnd(-.1f, .1f)); b.held = b.inPot = b.inPan = false; b.cook = 0; b.spin = rnd(-1, 1);
        g_bits.push_back(b); g_hand.cut[i] = f;
    }
}
static void fingersAccident() {
    g_fingersLost = true;
    severFingersAt(g_knife.x);
    sfx(S_CHOPWET, 1.0f); A.play(S_STING, .9f); A.song = -1; A.tinnK = 1; A.simmerK = .3f;
    g_flash = 1; g_flashCol = V(1, 1, 1); g_shake = .025f; g_aberr = 1.5f; g_glitch = 1; g_slow = .25f; g_slowT = 2.0f; g_bloodVig = 1; g_horT = .45f; g_heartRate = 1.6f; g_knifeBlood = 1;
    setLight(L_GLOOM);
    for (int i = 0; i < 4; i++) { vec3 p[4]; fingerJoints(g_hand, i, p); vec3 s = p[0] + norm(p[3] - p[0]) * (g_hand.cut[i] * 0.075f); spray(s, V(.4f, .8f, 0), .5f, 24, V(.5f, .02f, .02f), 1, .0035f); }
    LOG("accident: fingers left %.2f %.2f %.2f %.2f, %d pieces", g_hand.cut[0], g_hand.cut[1], g_hand.cut[2], g_hand.cut[3], (int)g_bits.size());
}

// ------------------------------------------------------------------ the beat runner
static void nextBeat() { g_bi++; g_bt = 0; g_beatInit = false; }
static void finishMeal();
static void beginBeat(Beat& b) {
    g_beatInit = true; g_bt = 0;
    if (b.cam >= 0) g_camId = b.cam;
    switch (b.k) {
    case B_SAY: g_talk.text = b.text; g_talk.mood = b.a; g_talk.shown = 0; g_talk.t = 0; g_talk.blocking = true; g_talk.done = false; g_talkOn = true; break;
    case B_CHOP: startChop(b.a, b.b, g_meal == 2); hint(b.text.c_str()); if (g_meal == 3) g_jitter = 1; break;
    case B_STIR:
        if (b.a == 0) startStir(0, b.f, 0, g_potLiquid, g_meal == 2 ? V(.42f, .03f, .03f) : V(.75f, .45f, .25f));
        else startStir(1, b.f, b.b, g_bowlLiquid, g_bowlSalad ? g_bowlLiquid : V(.98f, .88f, .55f));
        hint(b.text.c_str()); break;
    case B_CRACK: startCrack(b.a); hint(b.text.c_str()); break;
    case B_FLIP: startFlip(b.a, b.b); hint(b.text.c_str()); A.sizzleK = 1; break;
    case B_SEASON: {
        vec3 c; float r = .1f; if (g_camId == CAM_BOWL) { c = BOWL_C + V(0, .07f, 0); r = .1f; } else if (g_camId == CAM_PLATE) { c = V(0, .045f, .0f); r = .08f; } else { c = PAN_C + V(0, .02f, 0); r = .09f; }
        startSeason(c, r, b.a, b.b); hint(b.text.c_str()); break; }
    case B_DRAG: hint(b.text.c_str()); g_knifeVisible = false; break;
    case B_ACCIDENT: break;
    case B_QTE: {
        QG = QteGame(); QG.active = true; QG.raise = 0;
        g_hHand = HandPose(); g_hHand.skin = V(.98f, .8f, .68f); g_hHand.sleeve = V(.93f, .42f, .52f); g_hHand.yaw = PI; g_hHand.flat = 1; g_hHand.spread = .15f;
        for (int i = 0; i < 4; i++) g_hHand.cut[i] = 1; g_hHand.palm = V(.11f, BOARD_TOP + .018f, -.055f); g_hHand.armDir = V(.6f, .45f, -.65f); g_hHandOn = true;
        // the cook's ruined hand and arm lie at the front of the board
        g_hand.palm = V(-.05f, BOARD_TOP + .02f, .085f); g_hand.flat = 1; g_handFlat = 1; g_hand.yaw = 0; g_handVisible = true; g_hand.armDir = V(-.9f, .25f, .3f);
        for (int i = 0; i < 4; i++) { vec3 p[4]; fingerJoints(g_hHand, i, p); (void)p; }
        float xs[4] = { .0f, .02f, .04f, .058f }; for (int i = 0; i < 4; i++) { QG.lines.push_back(-xs[i] + g_hHand.palm.x - .045f - .0f); QG.done.push_back(0); }
        for (int i = 0; i < 4; i++) QG.lines[i] = g_hHand.palm.x - .05f - i * .02f;
        g_knifeVisible = true; g_knife = V(.0f, BOARD_TOP + .08f, -.05f); hint(b.text.c_str()); A.droneK = 1; g_heartRate = 2.2f; break; }
    case B_GRADE: g_knifeVisible = false; g_camId = CAM_WIDE; break;
    case B_CARD: g_camId = CAM_WIDE; break;
    default: break;
    }
}
static bool clickNow() { return P.pressed; }

// ------------------------------------------------------------------ minigame updates (input -> game)
static void knifeFollow(float dt, float yHover) {
    vec3 w = hitPlane(P.x, P.y, BOARD_TOP + .03f);
    if (g_jitter > 0) w = w + V(sinf(g_t * 23) * .006f + sinf(g_t * 41) * .004f, 0, cosf(g_t * 19) * .005f) * g_jitter;
    w.x = clampf(w.x, -.3f, .32f); w.z = clampf(w.z, -.16f, .2f);
    g_knife.x = damp(g_knife.x, w.x, 30, dt); g_knife.z = damp(g_knife.z, w.z, 30, dt);
    float rest = yHover;
    if (g_knifeDrop > 0) { g_knifeDrop -= dt; float u = 1 - g_knifeDrop / .22f; float y = u < .25f ? lerpf(rest, BOARD_TOP + .0005f, u / .25f) : u < .5f ? BOARD_TOP + .0005f : lerpf(BOARD_TOP + .0005f, rest, (u - .5f) / .5f); g_knife.y = y; }
    else g_knife.y = damp(g_knife.y, rest, 20, dt);
}
static void chopAt(float x) {
    ChopGame& c = CG; FoodDef d = foodDef(c.food);
    // the hand: does the blade pass over a finger?
    bool overFinger = false; for (int i = 0; i < 4 && g_handVisible; i++) { vec3 p[4]; fingerJoints(g_hand, i, p); float lo = p[0].x, hi = p[3].x; if (hi < lo) std::swap(lo, hi); float keep = g_hand.cut[i]; hi = lo + (hi - lo) * keep; if (x > lo - .002f && x < hi + .004f && fabsf(g_knife.z - p[0].z) < .07f) overFinger = true; }
    if (c.accident && c.phase == 1 && overFinger) { fingersAccident(); c.active = false; c.phase = 2; return; }
    if (overFinger && !c.accident) { pop("CAREFUL!", g_knife, TOMATO); sfx(S_MISS, .6f); return; }
    // which line is nearest?
    int best = -1; float bd = 1; for (size_t i = 0; i < c.lines.size(); i++) if (!c.done[i]) { float dd = fabsf(c.lines[i] - x); if (dd < bd) { bd = dd; best = (int)i; } }
    float rel = x - c.c.x; bool onFood = rel > d.x0 + .002f && rel < d.x1 - .002f && fabsf(g_knife.z - c.lineZ) < .06f;
    if (!onFood) { sfx(S_MISS, .5f); return; }
    if (best >= 0 && bd < .02f) {
        float s = 1 - bd / .02f; s = clampf(s * 1.15f, 0, 1); c.done[best] = 1; c.hits++; c.scoreSum += s; Col pc = GREY; const char* r = rating(s, pc); pop(r, g_knife + V(0, .05f, 0), pc);
        sfx(S_CHOP, .8f, rnd(.9f, 1.1f));
        // split the piece under the knife
        for (size_t i = 0; i < g_pieces.size(); i++) { Piece& p = g_pieces[i]; if (rel > p.a + .001f && rel < p.b - .001f) { Piece q = p; q.a = rel; q.cutA = true; p.b = rel; p.cutB = true; g_pieces.insert(g_pieces.begin() + i + 1, q); break; } }
        // everything right of the cut slides a touch further right; thin slices tip over
        std::sort(g_pieces.begin(), g_pieces.end(), [](const Piece& a, const Piece& b) { return a.a < b.a; });
        for (size_t i = 0; i < g_pieces.size(); i++) { Piece& p = g_pieces[i]; p.off.x = i * .005f; if (i > 0 && (p.b - p.a) < .02f && c.food != F_CARROT) p.roll = .0f; }
        FoodDef fd = foodDef(c.food); spray(V(x, c.c.y + fd.rMax * .5f, c.c.z), V(0, .4f, 0), .35f, 5, fd.capMid, 0, .002f);
        if (g_meal == 3) { spray(V(x, c.c.y, c.c.z), V(0, .3f, 0), .3f, 3, V(.4f, .02f, .02f), 1, .002f); }
    } else { c.misses++; pop("MISS", g_knife + V(0, .05f, 0), GREY); sfx(S_CHOP, .5f, .8f); c.scoreSum -= .2f;
        for (size_t i = 0; i < g_pieces.size(); i++) { Piece& p = g_pieces[i]; if (rel > p.a + .004f && rel < p.b - .004f) { Piece q = p; q.a = rel; q.cutA = true; p.b = rel; p.cutB = true; g_pieces.insert(g_pieces.begin() + i + 1, q); break; } }
        std::sort(g_pieces.begin(), g_pieces.end(), [](const Piece& a, const Piece& b) { return a.a < b.a; }); for (size_t i = 0; i < g_pieces.size(); i++) g_pieces[i].off.x = i * .005f; }
}
static bool updateChop(float dt) {
    ChopGame& c = CG; c.t += dt;
    knifeFollow(dt, BOARD_TOP + .075f);
    bool allDone = true; for (int d : c.done) if (!d) allDone = false;
    // the hurry-up, the slipping hand
    if (c.accident) {
        if (c.phase == 0 && allDone) { c.phase = 1; c.pressT = 0; c.lines.push_back(g_hand.palm.x + .038f + .045f); c.done.push_back(0); remark("One more! Right there! QUICK!", 0); sfx(S_DING, .4f, .8f); }
        if (c.phase == 1) {
            c.pressT += dt; g_hand.palm = g_handHome + V(sinf(c.pressT * 3) * .002f, 0, 0);
            if (c.pressT > 3.5f && c.pressT - dt <= 3.5f) remark("What are you waiting for? CHOP!", 2);
            if (c.pressT > 7.0f) { g_knife.x = c.lines.back(); g_knife.z = c.lineZ; if (g_knifeDrop <= 0) { g_knifeDrop = .22f; hint("Your hand slips."); } }
        }
    } else if (allDone && g_knifeDrop <= 0) {
        float s = c.lines.empty() ? 1 : clampf(c.scoreSum / c.lines.size(), 0, 1); if (c.t > c.limit) s *= .8f;
        addScore(c.food == F_CUCUMBER ? "Chop cucumber" : c.food == F_TOMATO ? "Slice tomato" : c.food == F_ONION ? "Chop onion" : "Chop carrot", s); c.active = false; return true;
    }
    if (clickNow() && g_knifeDrop <= 0) { g_knifeDrop = .22f; }
    if (g_knifeDrop > 0 && g_knifeDrop + dt > .22f * .75f && g_knifeDrop <= .22f * .75f) chopAt(g_knife.x);
    if (c.phase == 2) { addScore("Chop carrot", clampf(c.scoreSum / 5, 0, 1)); return true; }
    if (g_meal == 3 && c.food == F_ONION) g_tears = tmin(1.0f, g_tears + dt * .08f);
    return false;
}
static bool updateStir(float dt) {
    StirGame& s = SG; vec3 c = s.where == 0 ? POT_C : BOWL_C; float sx, sy; project(c + V(0, .08f, 0), sx, sy);
    float a = atan2f(P.y - sy, P.x - sx);
    if (P.down) {
        if (!s.haveLast) { s.lastA = a; s.haveLast = true; }
        float da = wrapAngle(a - s.lastA); s.lastA = a; s.prog += fabsf(da); s.ang += da;
        float sp = fabsf(da) / tmax(dt, 1e-4f); s.speed = damp(s.speed, sp, 6, dt);
        s.total += dt; bool good = s.speed > 3.0f && s.speed < 16; if (good) s.good += dt;
        if (fabsf(da) > .01f && rnd() < dt * 6) sfx(s.tool == 1 ? S_WHISK : S_SWOOSH, .25f, rnd(.9f, 1.2f));
        if (s.speed > 19 && rnd() < dt * 10) { spray(c + V(rnd(-.08f, .08f), .1f, rnd(-.08f, .08f)), V(0, .5f, 0), .4f, 2, s.where == 0 ? g_potLiquid : g_bowlLiquid, s.where == 0 && g_meal >= 2 ? 1 : 0, .003f); }
    } else { s.haveLast = false; s.speed = damp(s.speed, 0, 4, dt); }
    g_stirAng = s.ang;
    float k = clampf(s.prog / s.need, 0, 1);
    if (s.where == 0) g_potLiquid = mix(s.from, s.to, k); else if (!g_bowlSalad) g_bowlLiquid = mix(s.from, s.to, k);
    if (k >= 1) { float sc = s.total > 0 ? clampf(s.good / s.total * 1.1f, 0, 1) : 1; addScore(s.where == 0 ? "Stir the pot" : s.tool == 1 ? "Whisk" : "Toss", sc); Col pc = GREY; pop(rating(sc, pc), c + V(0, .15f, 0), pc, 2); sfx(S_GREAT, .5f); s.active = false; return true; }
    return false;
}
static vec3 eggPos() { return BOWL_C + V(.02f, .2f, .03f); }
static bool updateCrack(float dt) {
    EggGame& e = EG;
    if (e.animT < 0) {
        e.needle += dt * e.speed; float pos = .5f + .5f * sinf(e.needle);
        if (clickNow()) {
            float d = fabsf(pos - .5f); e.good = d < .14f; float s = e.good ? clampf(1 - d / .14f + .25f, 0, 1) : .15f; e.score += s; e.animT = 0; e.cracking = true;
            Col pc = GREY; pop(e.good ? rating(s, pc) : "MESSY!", eggPos() + V(0, .05f, 0), e.good ? pc : TOMATO);
        }
    } else {
        float t0 = e.animT; e.animT += dt;
        if (t0 < .12f && e.animT >= .12f) {   // the tap on the rim
            sfx(S_CRACK, .8f); vec3 p = eggPos() - V(0, .12f, 0);
            for (int s = 0; s < 2; s++) { Shell sh; sh.p = p + V(s ? .012f : -.012f, 0, 0); sh.v = V(s ? .25f : -.25f, .35f, rnd(-.05f, .05f)); sh.rot = 0; sh.spin = s ? 6.0f : -6.0f; sh.half = true; sh.side = s; g_shells.push_back(sh); }
            if (!e.good) for (int k = 0; k < 6; k++) { Shell sh; sh.p = p; sh.v = V(rnd(-.2f, .2f), rnd(0, .3f), rnd(-.2f, .2f)); sh.rot = rnd(0, 6); sh.spin = rnd(-15, 15); sh.half = false; sh.side = 0; g_shells.push_back(sh); }
            Floater y; bool red = g_meal == 1 && e.cur == 2; y.col = red ? V(.75f, .08f, .05f) : V(1.0f, .7f, .1f); y.r = .018f; y.ang = rnd(0, 6.28f); y.rad = rnd(0, .04f); y.h = 0; y.shape = 0; g_bowlStuff.push_back(y);
            g_bowlLevel = tmin(.045f, g_bowlLevel + .015f); g_bowlLiquid = V(.97f, .92f, .75f); sfx(S_SPLAT, .4f, 1.3f);
            if (red) remark("Oh! A little red one. That's a lucky egg!", 0);
        }
        if (e.animT > .9f) { e.cur++; e.animT = -1; e.speed += .9f; e.needle = rnd(0, 6.28f); if (e.cur >= e.n) { addScore("Crack eggs", e.score / e.n); return true; } }
    }
    return false;
}
static bool updateFlip(float dt) {
    FlipGame& f = FG;
    if (g_flipT >= 0) { g_flipT += dt; if (g_flipT > .55f) { g_flipT = -1; g_panSide ^= 1; sfx(S_SPLAT, .35f, .8f); if (f.done >= f.flips) { addScore(g_panKind == 2 ? "Brown sausages" : "Flip pancake", f.score / f.flips); return true; } } return false; }
    float rate = g_panKind == 2 ? .16f : .19f;
    g_panCook[g_panSide] += dt * rate;
    float ck = g_panCook[g_panSide];
    bool burnt = ck >= 1.0f;
    if (clickNow() || burnt) {
        float s = clampf(1 - fabsf(ck - .62f) * 3.2f, 0, 1); if (ck < .3f) s *= .3f; f.score += s; f.done++; g_flipT = 0; sfx(S_FLIP, .7f);
        Col pc = GREY; const char* r = burnt ? "BURNT!" : ck < .4f ? "TOO SOON" : rating(s, pc); if (burnt || ck < .4f) pc = TOMATO; pop(r, PAN_C + V(0, .1f, 0), pc);
        if (burnt) spray(PAN_C + V(0, .03f, 0), V(0, .4f, 0), .2f, 12, V(.1f, .08f, .07f), 5, .003f);
    }
    if (rnd() < dt * 10) spray(PAN_C + V(rnd(-.08f, .08f), .02f, rnd(-.08f, .08f)), V(0, .5f, 0), .3f, 1, V(.95f, .85f, .5f), 0, .0012f);
    return false;
}
static bool updateSeason(float dt) {
    SeasonGame& s = SN; vec3 w = hitPlane(P.x, P.y, s.c.y + .18f);
    vec3 off = w - s.c; float d = sqrtf(off.x * off.x + off.z * off.z); if (d > s.r * 2.2f) { off = off * (s.r * 2.2f / d); }
    vec3 tgt = s.c + V(off.x, .18f, off.z);
    float vx = (tgt.x - s.shaker.x) / tmax(dt, 1e-4f);
    s.shaker = mix(s.shaker, tgt, tmin(1.0f, dt * 25));
    s.shakeCD -= dt;
    bool flick = (vx * s.lastVX < 0 && fabsf(s.lastVX) > .5f) || (g_bot && s.shakeCD <= 0);
    if (fabsf(vx) > .05f) s.lastVX = vx;
    if (flick && s.shakeCD <= 0) {
        s.shakeCD = .09f; sfx(S_SHAKE, .5f, rnd(.9f, 1.2f));
        static const vec3 SC[5] = { { 1, 1, 1 }, { 1, 1, 1 }, { .97f, .97f, .95f }, { .95f, .8f, .3f }, { .45f, .22f, .06f } };
        vec3 c = SC[s.kind]; int n = s.kind == 2 ? 10 : 6;
        spray(s.shaker - V(0, .03f, 0), V(0, -.1f, 0), .12f, n, c, 10 + s.kind, s.kind == 2 ? .0012f : .0028f);
        if (g_meal == 3) spray(s.shaker - V(0, .02f, -.02f), V(0, -.1f, 0), .1f, 1, V(.4f, .02f, .02f), 1, .0025f);
    }
    if (s.landed >= s.need) { int mn = 9999, tot = 0; for (int i = 0; i < 8; i++) { mn = tmin(mn, s.sectors[i]); tot += s.sectors[i]; } float even = tot ? mn / (tot / 8.0f) : 0; float sc = clampf(.45f + even * .7f, 0, 1);
        addScore(s.kind == 2 ? "Salt" : s.kind == 3 ? "Dressing" : "Syrup", sc); Col pc = GREY; pop(rating(sc, pc), s.c + V(0, .1f, 0), pc, 2); sfx(S_GREAT, .5f); s.active = false; return true; }
    return false;
}
static bool updateDrag(float dt) {
    vec3 w = hitPlane(P.x, P.y, .1f);
    if (P.pressed && g_heldBit < 0) { float bd = 1e9f; for (size_t i = 0; i < g_bits.size(); i++) { if (g_bits[i].inPot) continue; float sx, sy; vec3 c = (g_bits[i].a + g_bits[i].b) * .5f; if (!project(c, sx, sy)) continue; float dd = (sx - P.x) * (sx - P.x) + (sy - P.y) * (sy - P.y); if (dd < bd) { bd = dd; g_heldBit = (int)i; } }
        float lim = R.H * .07f; if (bd > lim * lim) g_heldBit = -1; if (g_heldBit >= 0) { g_bits[g_heldBit].held = true; sfx(S_SPLAT, .3f, 1.5f); } }
    if (g_heldBit >= 0) { Bit& b = g_bits[g_heldBit]; vec3 c = (b.a + b.b) * .5f; vec3 d = b.b - b.a; vec3 tgt = V(w.x, .12f + sinf(g_t * 8) * .003f, w.z); vec3 nc = mix(c, tgt, tmin(1.0f, dt * 18)); b.a = nc - d * .5f; b.b = nc + d * .5f;
        if (rnd() < dt * 8) spray(b.a, V(0, -.1f, 0), .05f, 1, V(.4f, .02f, .02f), 1, .002f);
        if (P.released || !P.down) { b.held = false; float dx = nc.x - POT_C.x, dz = nc.z - POT_C.z;
            if (dx * dx + dz * dz < POT_R * POT_R * 1.1f) { b.inPot = true; b.potAng = atan2f(dz, dx); b.potR = rnd(.02f, .08f); sfx(S_PLOP, .7f); spray(POT_C + V(dx, g_potLevel, dz), V(0, .6f, 0), .3f, 8, g_potLiquid, 0, .003f); g_potLiquid = mix(g_potLiquid, V(.5f, .08f, .05f), .3f); }
            else { b.vel = V(0, 0, 0); }
            g_heldBit = -1; } }
    for (auto& b : g_bits) if (!b.inPot && !b.held) { vec3 c = (b.a + b.b) * .5f; float floorY = (fabsf(c.x - BOARD_C.x) < BOARD_H.x && fabsf(c.z - BOARD_C.z) < BOARD_H.z) ? BOARD_TOP : .0f; if (c.x > .68f && c.x < 1.5f) floorY = .006f; if (c.y > floorY + b.r + .0005f) { float dy = tmin(.8f * dt, c.y - floorY - b.r); b.a.y -= dy; b.b.y -= dy; } }
    int left = 0; for (auto& b : g_bits) if (!b.inPot) left++;
    if (left == 0) { remark("Good. Good.", 2); return true; }
    return false;
}
static bool updateQte(float dt) {
    QteGame& q = QG; knifeFollow(dt, BOARD_TOP + .08f);
    q.raise += dt / 9.0f;
    if (clickNow() && g_knifeDrop <= 0) g_knifeDrop = .22f;
    if (g_knifeDrop > 0 && g_knifeDrop + dt > .22f * .75f && g_knifeDrop <= .22f * .75f) {
        int best = -1; float bd = 1; for (size_t i = 0; i < q.lines.size(); i++) if (!q.done[i]) { float d = fabsf(q.lines[i] - g_knife.x); if (d < bd) { bd = d; best = (int)i; } }
        bool zOk = fabsf(g_knife.z - g_hHand.palm.z) < .06f;
        if (best >= 0 && bd < .02f && zOk) { q.done[best] = 1; q.hits++; float x = q.lines[best];
            for (int i = 0; i < 4; i++) { vec3 p[4]; fingerJoints(g_hHand, i, p); float total = 0; for (int k = 0; k < 3; k++) total += len(p[k + 1] - p[k]); float f = clampf((p[0].x - x) / total, 0, 1); if (f < g_hHand.cut[i]) {
                Bit b; b.a = V(x - .002f, p[0].y, p[0].z); b.b = V(x - .002f - (g_hHand.cut[i] - f) * total, p[0].y, p[0].z); b.r = FING_R[i] * 1.05f; b.nail = g_hHand.cut[i] > .99f; b.vel = V(-rnd(.1f, .3f), .3f, rnd(-.1f, .1f)); b.held = b.inPot = b.inPan = false; b.cook = 0; b.spin = rnd(-2, 2); g_bits.push_back(b); g_hHand.cut[i] = f; } }
            sfx(S_CHOPWET, .9f); A.play(S_SCREAM, .55f, rnd(.9f, 1.15f)); g_shake = .02f; g_flash = .5f; g_flashCol = V(.6f, 0, 0); q.raise = tmax(0.0f, q.raise - .12f);
            spray(V(x, BOARD_TOP + .01f, g_hHand.palm.z), V(-.3f, .9f, 0), .6f, 30, V(.5f, .02f, .02f), 1, .0035f); pop("CHOP!", g_knife + V(0, .05f, 0), RED, 1.6f);
            g_hanmaOpen = 1; g_hanmaWide = 1;
        } else { pop("MISS", g_knife + V(0, .05f, 0), GREY); sfx(S_CHOP, .6f, .7f); }
    }
    if (q.hits >= (int)q.lines.size()) { q.won = true; q.active = false; return true; }
    if (q.raise >= 1) { q.lost = true; q.active = false; return true; }
    return false;
}

// ------------------------------------------------------------------ endings, as beats appended on the fly
static void endingA() {
    std::vector<Beat>& b = g_beats; SV.endA = 1; writeSave(); LOG("ending A: head chef");
    b.push_back(doo([] { A.play(S_SCREAM, 1.0f, .85f); A.play(S_CLANG, .7f); g_hHandOn = false; g_hanmaZ = -1.05f; g_shake = .03f; g_glitch = 1.5f; g_camId = CAM_WIDE; }));
    b.push_back(wait(1.6f));
    b.push_back(doo([] { g_flash = 1; g_flashCol = V(1, 1, 1); A.play(S_STING, .8f); g_fadeT = 1; }));
    b.push_back(wait(2.5f));
    b.push_back(doo([] { clearTable(); g_bits.clear(); g_splats.clear(); g_hanmaGone = true; g_hatOff = true; setLight(L_END, true); g_hor = g_horT = .12f; A.song = 4; A.droneK = 0; A.rainK = 0; A.humK = 1; A.tinnK = 0; g_heartRate = 0; g_fadeT = 0; g_camId = CAM_WIDE; g_handVisible = false; }));
    b.push_back(wait(2.0f));
    b.push_back(bt(B_END, "HEAD CHEF", 0));
}
static void endingB() {
    std::vector<Beat>& b = g_beats; SV.endB = 1; writeSave(); LOG("ending B: today's special");
    b.push_back(doo([] { A.play(S_SLAM, 1.0f); A.play(S_CHOPWET, 1.0f, .8f); g_fade = g_fadeT = 1; A.tinnK = 1; A.droneK = 0; A.song = -1; g_heartRate = 0; }));
    b.push_back(wait(1.8f));
    b.push_back(doo([] { A.play(S_CHOPWET, .7f, .9f); }));
    b.push_back(wait(1.2f));
    b.push_back(doo([] { A.play(S_CHOPWET, .7f, 1.05f); A.tinnK = 0; }));
    b.push_back(wait(1.5f));
    b.push_back(bt(B_END, "TODAY'S SPECIAL", 1));
}

// ------------------------------------------------------------------ the step of the story
static float g_endT = 0;
static void finishMeal() {
    if (g_meal + 2 > SV.unlocked && g_meal < 4) { SV.unlocked = tmin(5, g_meal + 2); writeSave(); }
    if (g_meal < 4) startMeal(g_meal + 1);
}
static void storyUpdate(float dt) {
    if (g_bi < 0 || g_bi >= (int)g_beats.size()) return;
    Beat& b = g_beats[g_bi]; if (!g_beatInit) beginBeat(b);
    g_bt += dt; bool next = false;
    switch (b.k) {
    case B_CARD: if (g_bt > 1.0f && (clickNow() || (g_bot && g_bt > 1.2f))) { next = true; sfx(S_UI2, .5f); } break;
    case B_SAY:
        if (g_talk.done && (clickNow() || (g_bot && g_bt > .4f))) { next = true; g_talkOn = false; sfx(S_UI, .25f); }
        else if (!g_talk.done && clickNow()) { g_talk.shown = 1e6f; }
        break;
    case B_CHOP: next = updateChop(dt); break;
    case B_STIR: next = updateStir(dt); break;
    case B_CRACK: next = updateCrack(dt); break;
    case B_FLIP: next = updateFlip(dt); if (next) A.sizzleK = .25f; break;
    case B_SEASON: next = updateSeason(dt); break;
    case B_DRAG: next = updateDrag(dt); break;
    case B_ACCIDENT: {
        // the hand jerks back and shakes; blood keeps coming from the stumps
        float u = smooth(0, .6f, g_bt); g_hand.palm = g_handHome + V(-.04f, .05f, .09f) * u; g_hand.tremble = 1; g_hand.flat = lerpf(1, .55f, u); g_handTremble = 1;
        if (rnd() < dt * 40 * (1 - g_bt / 7)) { int i = (int)(rnd() * 4) & 3; vec3 p[4]; fingerJoints(g_hand, i, p); float total = 0; for (int k = 0; k < 3; k++) total += len(p[k + 1] - p[k]); vec3 s = p[0] + norm(p[3] - p[0]) * (g_hand.cut[i] * total); spray(s, V(.1f, .3f, 0), .25f, 2, V(.45f, .02f, .02f), 1, .003f); }
        if (g_bt > 1.0f && g_bt - dt <= 1.0f) { g_camId = CAM_BOARD; }
        if (g_bt > 4.5f) { next = true; g_eyes = 1; g_hanmaTilt = .12f; }
        break; }
    case B_QTE: next = updateQte(dt); if (next) { if (QG.won) endingA(); else endingB(); } break;
    case B_GRADE: if (g_bt > 1.5f && (clickNow() || (g_bot && g_bt > 2.0f))) { next = true; sfx(S_UI2, .5f);
            if (g_meal == 1) { g_flash = .9f; g_flashCol = V(0, 0, 0); sfx(S_FLICK, .5f); }
            finishMeal(); return; }
        if (g_bt - dt <= 0) { if (g_meal >= 2) { sfx(S_FANFARE, .55f, g_meal >= 3 ? .78f : .92f); A.play(S_LAUGH, g_meal >= 3 ? .45f : 0.0f, .9f); } else sfx(S_FANFARE, .6f); }
        break;
    case B_DO: if (b.fn) b.fn(); next = true; break;
    case B_WAIT: if (g_bt >= b.f) next = true; break;
    case B_FAKE: {
        // the game pretends it is over and you are back at the title, bright and happy. Every option says STAY.
        static float keepHeart = 0, keepDrone = 0;
        if (g_bt - dt <= 0) { g_fakeAct = false; g_fakeSong = A.song; keepHeart = g_heartRate; keepDrone = A.droneK; A.song = 0; setLight(L_DAY, true); g_hor = g_horT = 0; g_eyes = 0; g_neck = 0; g_hanmaTilt = 0; g_hanmaWide = 0; g_hanmaZ = -.66f; g_hanmaPos.z = -.66f;
            g_camId = CAM_TITLE; g_camSnap = 1; g_talkOn = false; g_heartRate = 0; A.droneK = 0; g_sel = 0; }
        if (g_bt > 3.0f && g_bt - dt <= 3.0f) { A.song = -1; A.humK = 0; }
        if (g_fakeAct || g_bt > 14 || (g_bot && g_bt > 4.0f)) { A.play(S_STING, .9f); A.play(S_LAUGH, .5f, .7f); g_glitch = 1.5f; g_flash = .9f; g_flashCol = V(.5f, 0, 0); g_shake = .02f;
            setMealLook(4); A.song = g_fakeSong; A.humK = 1; g_heartRate = keepHeart; A.droneK = keepDrone; g_camSnap = 1; next = true; }
        break; }
    case B_END: g_endT += dt; if (g_bt > 4.0f && (clickNow() || (g_bot && g_bt > 4.5f))) { g_state = ST_TITLE; g_page = 0; g_sel = 0; g_bi = -1; clearTable(); g_bits.clear(); g_splats.clear(); setMealLook(0); g_eyes = (SV.endA || SV.endB) ? 1 : 0; A.song = 0; g_camId = CAM_TITLE; sfx(S_UI2, .5f); return; }
        if (g_bt - dt <= 0) { g_fade = g_fadeT = 0; if (b.a == 1) { A.play(S_FANFARE, .6f, .8f); A.play(S_LAUGH, .6f, .95f, 0, 1.5f); } else A.play(S_FANFARE, .5f, 1.0f); }
        break;
    }
    if (next) nextBeat();
}

// ------------------------------------------------------------------ world simulation that runs whatever the beat
static void simulate(float dt) {
    // lights blend, horror creeps
    g_lightK = tmin(1.0f, g_lightK + dt * .35f); g_hor = approach(g_hor, g_horT, dt * .08f);
    if (g_meal == 3 && g_state == ST_PLAY) { g_flickT -= dt; if (g_flickT <= 0) { g_flickT = rnd(.05f, g_flick < 1 ? .2f : 3.5f); g_flick = g_flick < 1 ? 1.0f : (rnd() < .5f ? .05f : .4f); if (g_flick < 1) sfx(S_FLICK, .25f); } } else g_flick = 1;
    if (g_meal == 3 && g_state == ST_PLAY && rnd() < dt * .08f) { g_lightning = 1; A.play(S_THUNDER, .5f, rnd(.8f, 1.1f), 0, rnd(.3f, 1.2f)); g_figure = tmin(g_figure + 1, 5); }
    g_lightning = tmax(0.0f, g_lightning - dt * 3);
    // Hanma idles: blinking, breathing, watching
    g_nextBlink -= dt; if (g_nextBlink <= 0) { g_blink = 1; g_nextBlink = rnd(2, 5); } g_blink = tmax(0.0f, g_blink - dt * 7);
    // ---- the unsettling layer. Nothing here is announced; it just keeps getting a bit more wrong.
    bool playing = g_state == ST_PLAY && g_bi >= 0 && g_bi < (int)g_beats.size();
    BK bk = playing ? g_beats[g_bi].k : B_END;
    // her neck grows while you are busy (slowly enough that you notice it later, not while it happens)
    float neckTo = g_meal >= 4 ? .3f : g_meal == 3 ? .14f : (g_meal == 2 && g_fingersLost) ? .05f : 0; if (!playing) neckTo = 0;
    g_neck = approach(g_neck, neckTo, dt * .0035f);
    // while you work on something with your head down, she leans in over it, and is back upright by the time you look
    bool task = bk == B_CHOP || bk == B_STIR || bk == B_FLIP || bk == B_SEASON || bk == B_DRAG || bk == B_CRACK;
    if (playing && g_meal >= 2 && g_fingersLost && task) g_loom = approach(g_loom, smooth(3.0f, 14.0f, g_bt), dt * .12f);
    else g_loom = approach(g_loom, 0, dt * 3);
    // head twitches: still for a while, then a snap to a new angle
    if (playing && g_hor > .08f) { g_twitchT -= dt; if (g_twitchT <= 0) { g_twitchT = rnd(1.5f, 6); float big = g_meal >= 4 && rnd() < .25f ? 1.3f : g_meal >= 3 ? .45f : .2f; g_twitchTo = rnd(-1, 1) * big; if (fabsf(g_twitchTo) > .5f) sfx(S_CRACK, .18f, .5f); } }
    else g_twitchTo = 0;
    g_twitch = damp(g_twitch, g_twitchTo, 28, dt);
    // a slow drunken roll of the camera
    g_roll = playing ? g_hor * (.035f * sinf(g_t * .21f) + .015f * sinf(g_t * .53f + 1)) : 0;
    // whispers at the edge of hearing, panned hard to one side
    if (playing && g_meal >= 2 && g_fingersLost) { g_whisperT -= dt; if (g_whisperT <= 0) { g_whisperT = rnd(5, 14) / (.5f + g_hor);
        float pan = rnd() < .5f ? -.95f : .95f; for (int i = 0; i < 4 + (int)(rnd() * 5); i++) A.play(I_VOXBAD, .07f + .06f * g_hor, rnd(.45f, .65f), pan, i * rnd(.07f, .13f)); } }
    // single-frame flashes of her face; one on the third meal, more and more after
    if (playing && g_meal >= 2 && (g_fingersLost || g_meal >= 3) && !g_paused) { g_subT -= dt; if (g_subT <= 0) { g_subFrames = 3; g_subWord = (int)(rnd() * 6); g_subT = g_meal >= 4 ? rnd(6, 13) : g_meal == 3 ? rnd(10, 20) : rnd(25, 40); } }
    g_hanmaWave = tmax(0.0f, g_hanmaWave - dt);
    // particles
    for (size_t i = 0; i < g_parts.size();) { Part& p = g_parts[i]; p.v.y -= 9.8f * dt * (p.kind >= 10 ? .6f : 1); p.p = p.p + p.v * dt; p.life -= dt;
        float fy = 0; bool onBoard = fabsf(p.p.x - BOARD_C.x) < BOARD_H.x && fabsf(p.p.z - BOARD_C.z) < BOARD_H.z; if (onBoard) fy = BOARD_TOP;
        if (g_plate && fabsf(p.p.x) < .11f && fabsf(p.p.z) < .11f) fy = .03f; float bx = p.p.x - BOWL_C.x, bz = p.p.z - BOWL_C.z; if (bx * bx + bz * bz < BOWL_R * BOWL_R) fy = .03f + g_bowlLevel;
        float px = p.p.x - PAN_C.x, pz = p.p.z - PAN_C.z; if (px * px + pz * pz < PAN_R * PAN_R) fy = .022f; float qx = p.p.x - POT_C.x, qz = p.p.z - POT_C.z; if (qx * qx + qz * qz < POT_R * POT_R) fy = g_potLevel;
        if (p.p.y < fy) { if (p.kind == 1) splat(V(p.p.x, fy + .0003f + rnd() * .0003f, p.p.z), p.size * rnd(1.5f, 4), V(.32f, .01f, .01f), M_BLOOD);
            else if (p.kind >= 10) { splat(V(p.p.x, fy + .0004f, p.p.z), p.size * (p.kind == 12 ? 1.0f : 1.6f), p.c, p.kind == 12 ? M_CERAMIC : M_LIQUID);
                if (SN.active) { float dx = p.p.x - SN.c.x, dz = p.p.z - SN.c.z; if (dx * dx + dz * dz < SN.r * SN.r) { SN.landed++; int sec = (int)((atan2f(dz, dx) + PI) / (2 * PI) * 8) & 7; SN.sectors[sec]++; } } }
            p.life = 0; }
        if (p.life <= 0) { g_parts[i] = g_parts.back(); g_parts.pop_back(); } else i++; }
    if (g_parts.size() > 3000) g_parts.erase(g_parts.begin(), g_parts.begin() + 500);
    for (auto& s : g_splats) s.r = approach(s.r, s.rT, dt * .02f);
    // shells fly off
    for (size_t i = 0; i < g_shells.size();) { Shell& s = g_shells[i]; s.v.y -= 9.8f * dt * .5f; s.p = s.p + s.v * dt; s.rot += s.spin * dt; if (s.p.y < -.4f) { g_shells[i] = g_shells.back(); g_shells.pop_back(); } else i++; }
    // severed bits settle
    for (auto& b : g_bits) { if (b.held || b.inPot || b.inPan) continue; vec3 c = (b.a + b.b) * .5f; float fy = (fabsf(c.x - BOARD_C.x) < BOARD_H.x + .01f && fabsf(c.z - BOARD_C.z) < BOARD_H.z + .01f) ? BOARD_TOP : 0.0f;
        b.vel.y -= 9.8f * dt * .5f; vec3 mv = b.vel * dt; b.a = b.a + mv; b.b = b.b + mv; float lo = tmin(b.a.y, b.b.y) - b.r; if (lo < fy) { float up = fy - lo; b.a.y += up; b.b.y += up; b.vel = b.vel * .3f; b.vel.y = 0; } b.vel = b.vel * (1 - tmin(1.0f, dt * 3)); }
    // the camera glides to its station
    CamDef want = camDef(g_camId);
    if (g_camId == CAM_HANMA) { want.tgt = V(g_hanmaPos.x, .72f, g_hanmaZ); want.pos = V(g_hanmaPos.x, .66f, g_hanmaZ + .7f); }
    if (g_state == ST_TITLE) { want.pos = want.pos + V(sinf(g_t * .15f) * .12f, sinf(g_t * .11f) * .03f, 0); }
    float k = g_camSnap > 0 ? 1.0f : tmin(1.0f, dt * 2.6f); g_camSnap = 0;
    g_cam.pos = mix(g_cam.pos, want.pos, k); g_cam.tgt = mix(g_cam.tgt, want.tgt, k); g_cam.fov = lerpf(g_cam.fov, want.fov, k);
    g_shake = tmax(0.0f, g_shake - dt * .03f);
    // Hanma walks to the station she is watching
    float hx = g_camId == CAM_POT ? .5f : g_camId == CAM_PAN ? .7f : g_camId == CAM_BOWL ? -.5f : g_camId == CAM_DRAG ? .3f : 0.0f; if (g_state == ST_TITLE) hx = 0;
    g_hanmaPos.x = damp(g_hanmaPos.x, hx, 1.5f, dt); g_hanmaPos.z = damp(g_hanmaPos.z, g_hanmaZ, 2.0f, dt);
    // fx decay
    g_flash = tmax(0.0f, g_flash - dt * 1.5f); g_aberr = tmax(0.0f, g_aberr - dt * .4f); g_glitch = tmax(0.0f, g_glitch - dt * .5f); g_bloodVig = tmax(0.0f, g_bloodVig - dt * .15f);
    g_fade = approach(g_fade, g_fadeT, dt * 1.2f);
    g_slowT -= dt; if (g_slowT <= 0) g_slow = approach(g_slow, 1, dt);
    A.tinnK = tmax(0.0f, A.tinnK - dt * .07f);
    // heartbeat once the horror has started
    if (g_heartRate > 0 && g_state == ST_PLAY) { g_heartT -= dt; if (g_heartT <= 0) { g_heartT = 60.0f / (55 + g_heartRate * 40); A.play(S_HEART, .25f + .2f * g_heartRate); g_bloodVig = tmax(g_bloodVig, .25f * g_heartRate * g_hor); } }
    // the pot simmers
    A.simmerK = g_burnerPot ? .7f : 0; if (!FG.active) A.sizzleK = approach(A.sizzleK, g_panKind ? .25f : 0, dt);
    g_potLiquid = g_potLiquid;
    if (g_burnerPot && rnd() < dt * 3) sfx(S_BOIL, .08f, rnd(.8f, 1.3f));
    // pops drift up
    for (size_t i = 0; i < g_pops.size();) { g_pops[i].t += dt; if (g_pops[i].t > 1.1f) g_pops.erase(g_pops.begin() + i); else i++; }
    // the typewriter
    if (g_talkOn) { float before = g_talk.shown; g_talk.shown += dt * (g_talk.mood >= 2 ? 26 : 40); g_talk.t += dt; int n = (int)g_talk.text.size();
        if ((int)before / 3 != (int)g_talk.shown / 3 && (int)before < n && g_talk.text[(size_t)tmin((int)before, n - 1)] != ' ' && g_talk.text[(size_t)tmin((int)before, n - 1)] != '.') voiceBlip(g_talk.mood);
        if (g_talk.shown >= n) { g_talk.shown = (float)n; g_talk.done = true; }
        if (!g_talk.blocking && g_talk.done) { g_talkHide -= dt; if (g_talkHide <= 0) g_talkOn = false; } }
    g_hintT += dt;
}

// ------------------------------------------------------------------ building the frame's 3D
static void lampAndClock(MB& m) {
    // the pendant lamp swings a little once things are bad
    float sw = g_meal >= 4 ? sinf(g_t * 1.1f) * .25f : g_meal == 3 ? sinf(g_t * .7f) * .05f : 0;
    vec3 top = V(0, CEIL_Y, -.1f), bulb = top + V(sinf(sw) * .45f, -cosf(sw) * .45f, 0);
    m.tube(top, bulb, .004f, .004f, 6, V(.1f, .1f, .1f), M_PLAIN);
    vec3 d = norm(bulb - top); const float r[5] = { .02f, .05f, .12f, .15f, .152f }, h[5] = { 0, -.02f, -.09f, -.13f, -.135f };
    std::vector<Vtx> tmp; MB t2; t2.o = &tmp; t2.lathe(V(0, 0, 0), r, h, 5, 24, V(.9f, .35f, .4f), M_CERAMIC);
    vec3 X = norm(cross(d, V(0, 0, 1))) * -1.0f, Y = -d, Z = V(0, 0, 1); if (len(X) < .5f) X = V(1, 0, 0);
    for (auto& v : tmp) { vec3 p = V(v.x, v.y, v.z); vec3 n = V(v.nx / 127.f, v.ny / 127.f, v.nz / 127.f); vec3 wp = bulb + X * p.x + Y * p.y + Z * p.z; vec3 wn = X * n.x + Y * n.y + Z * n.z; v.x = wp.x; v.y = wp.y; v.z = wp.z; v.nx = (i8)(wn.x * 127); v.ny = (i8)(wn.y * 127); v.nz = (i8)(wn.z * 127); m.o->push_back(v); }
    LightSet L = lightSet(g_light); float on = L.lamp * g_flick;
    m.sphere(bulb - Y * .1f, .035f, 12, on > .05f ? L.lampCol * (.5f + .5f * on) : V(.3f, .3f, .3f), on > .05f ? M_EMIT : M_CERAMIC);
    // the clock: the hands say what time it is in the story (and at the end they run backwards)
    static const float HRS[5] = { 9.1f, 11.5f, 18.7f, 23.9f, 3.55f }; float hrs = g_state == ST_TITLE ? 10.2f : HRS[g_meal]; if (g_meal == 4 && g_state == ST_PLAY) hrs -= g_t * .3f;
    vec3 c = V(0, 1.32f, BACK_Z + .026f); float ah = hrs / 12 * 2 * PI, am = fmodf(hrs, 1) * 2 * PI;
    m.tube(c, c + V(sinf(ah), cosf(ah), 0) * .06f, .005f, .003f, 6, V(.15f, .1f, .1f), M_PLAIN); m.tube(c, c + V(sinf(am), cosf(am), 0) * .09f, .004f, .002f, 6, V(.15f, .1f, .1f), M_PLAIN); m.sphere(c, .008f, 8, V(.9f, .35f, .4f), M_CERAMIC);
}
static vec3 lampPos() { float sw = g_meal >= 4 ? sinf(g_t * 1.1f) * .25f : g_meal == 3 ? sinf(g_t * .7f) * .05f : 0; return V(sinf(sw) * .55f, CEIL_Y - cosf(sw) * .55f, -.1f); }
static void drawPot(MB& m) {
    vec3 c = POT_C; const float r[6] = { POT_R - .01f, POT_R, POT_R, POT_R + .006f, POT_R + .006f, POT_R - .004f }, h[6] = { 0, .01f, POT_H - .01f, POT_H, POT_H + .004f, POT_H + .004f };
    m.lathe(c, r, h, 6, 32, V(.8f, .8f, .83f), M_STEEL);
    const float ri[3] = { POT_R - .004f, POT_R - .004f, 0 }, hi[3] = { POT_H, .012f, .012f }; m.lathe(c, ri, hi, 3, 32, V(.6f, .6f, .62f), M_STEEL);
    for (int s = -1; s <= 1; s += 2) m.tube(c + V(s * (POT_R + .005f), POT_H - .03f, 0), c + V(s * (POT_R + .04f), POT_H - .025f, 0), .008f, .008f, 8, V(.15f, .15f, .15f), M_CERAMIC);
    // the stew and whatever is in it
    vec3 lc = c + V(0, g_potLevel, 0); m.discN(lc, V(0, 1, 0), POT_R - .005f, 32, g_potLiquid, M_LIQUID, g_potLiquid * .8f, .8f);
    for (auto& f : g_potStuff) { float a = f.ang + g_stirAng * .6f; vec3 p = lc + V(cosf(a) * f.rad, .004f, sinf(a) * f.rad); m.ell(p, V(f.r, 0, 0), V(0, f.r * .5f, 0), V(0, 0, f.r), 8, f.col, M_VEG); }
    for (auto& b : g_bits) if (b.inPot) { float a = b.potAng + g_stirAng * .5f; vec3 p = lc + V(cosf(a) * b.potR, .003f + sinf(g_t * 2 + b.potAng) * .002f, sinf(a) * b.potR); vec3 d = V(cosf(a + 1.4f), .15f, sinf(a + 1.4f)) * len(b.b - b.a);
        m.capsule(p, p + d, b.r, V(.85f, .6f, .5f), M_SKIN, 8); if (b.nail) m.ell(p + d * .85f + V(0, b.r * .8f, 0), norm(d) * b.r, V(0, b.r * .3f, 0), norm(cross(d, V(0, 1, 0))) * b.r * .8f, 8, V(.95f, .8f, .75f), M_NAIL); }
    if (g_burnerPot) for (int k = 0; k < 24; k++) { float a = k * 2 * PI / 24; vec3 p = V(POT_C.x, .008f, POT_C.z) + V(cosf(a), 0, sinf(a)) * .075f; m.tube(p, p + V(0, .012f + .004f * sinf(g_t * 20 + k), 0), .005f, .001f, 4, V(.35f, .55f, 1.0f), M_EMIT); }
    // the ladle while stirring
    if (SG.active && SG.where == 0) { float a = SG.ang; vec3 bowl = lc + V(cosf(a) * .06f, .0f, sinf(a) * .06f); m.ell(bowl, V(.025f, 0, 0), V(0, .012f, 0), V(0, 0, .025f), 12, V(.82f, .82f, .85f), M_STEEL); m.tube(bowl + V(0, .01f, 0), bowl + V(.04f, .25f, .12f), .005f, .005f, 8, V(.82f, .82f, .85f), M_STEEL); }
}
static void drawPan(MB& m) {
    vec3 c = PAN_C; const float r[5] = { PAN_R - .02f, PAN_R, PAN_R + .008f, PAN_R + .008f, PAN_R }, h[5] = { 0, .005f, .03f, .034f, .034f }; m.lathe(c, r, h, 5, 32, V(.16f, .16f, .17f), M_IRON);
    m.discN(c + V(0, .006f, 0), V(0, 1, 0), PAN_R - .005f, 32, V(.12f, .12f, .13f), M_IRON, V(.14f, .14f, .15f), .7f);
    m.tube(c + V(PAN_R * .7f, .028f, PAN_R * .7f), c + V(PAN_R * .7f + .15f, .05f, PAN_R * .7f + .15f), .011f, .009f, 10, V(.12f, .1f, .09f), M_WOOD);
    if (g_burnerPan) for (int k = 0; k < 24; k++) { float a = k * 2 * PI / 24; vec3 p = V(PAN_C.x, .008f, PAN_C.z) + V(cosf(a), 0, sinf(a)) * .075f; m.tube(p, p + V(0, .01f + .004f * sinf(g_t * 21 + k), 0), .005f, .001f, 4, V(.35f, .55f, 1.0f), M_EMIT); }
    float flip = g_flipT >= 0 ? g_flipT / .55f : -1; float lift = flip >= 0 ? sinf(flip * PI) * .12f : 0; float rot = flip >= 0 ? flip * PI : 0;
    auto cookCol = [&](vec3 raw, vec3 gold, vec3 burnt, float k) { return k < .62f ? mix(raw, gold, k / .62f) : mix(gold, burnt, clampf((k - .62f) / .5f, 0, 1)); };
    if (g_panKind == 1) {   // the pancake: the side facing down cooks; the top shows the side that was down before
        int up = g_panSide ^ 1; vec3 raw = V(.98f, .9f, .66f), gold = V(.86f, .55f, .2f), burnt = V(.2f, .1f, .05f);
        vec3 top = g_panCook[up] > 0 ? cookCol(raw, gold, burnt, g_panCook[up]) : raw, bot = cookCol(raw, gold, burnt, g_panCook[g_panSide]);
        vec3 pc = c + V(0, .014f + lift, 0); vec3 X = V(cosf(rot), sinf(rot), 0), Y = V(-sinf(rot), cosf(rot), 0), Z = V(0, 0, 1);
        if (flip >= 0 && rot > PI / 2) std::swap(top, bot);
        float R2 = .075f; int S = 28;
        for (int i = 0; i < S; i++) { float a0 = i * 2 * PI / S, a1 = (i + 1) * 2 * PI / S; vec3 d0 = X * cosf(a0) + Z * sinf(a0), d1 = X * cosf(a1) + Z * sinf(a1);
            vec3 t0 = pc + Y * .006f, b0 = pc - Y * .004f; m.v(t0, Y, top, M_VEG); m.v(t0 + d1 * R2, Y, top, M_VEG); m.v(t0 + d0 * R2, Y, top, M_VEG);
            m.v(b0, -Y, bot, M_VEG); m.v(b0 + d0 * R2, -Y, bot, M_VEG); m.v(b0 + d1 * R2, -Y, bot, M_VEG);
            m.quadN(b0 + d0 * R2, b0 + d1 * R2, t0 + d1 * (R2 - .002f), t0 + d0 * (R2 - .002f), d0, mix(top, bot, .5f), M_VEG); }
        // little bubbles on the raw top
        if (g_panCook[up] <= 0) for (int k = 0; k < 14; k++) { float a = hashf(k, 1, 4) * 6.28f, rr = hashf(k, 2, 4) * .06f; if (hashf(k, 3, 4) < g_panCook[g_panSide] * 1.4f) m.discN(pc + Y * .0062f + V(cosf(a) * rr, 0, sinf(a) * rr), Y, .003f, 6, V(.85f, .72f, .45f), M_VEG, V(.85f, .72f, .45f)); }
    } else if (g_panKind == 2) {   // finger sausages, nails and all
        for (int s = 0; s < 4; s++) { float z = -.045f + s * .03f; vec3 a = c + V(-.035f, .016f + lift, z), b = c + V(.035f, .016f + lift, z);
            float spin = rot + s * .3f; vec3 sk = V(.92f, .72f, .62f); vec3 brown = V(.55f, .28f, .14f), black = V(.12f, .06f, .04f);
            float k = g_panCook[g_panSide]; vec3 col = cookCol(sk, brown, black, tmax(k, g_panCook[g_panSide ^ 1] * .6f));
            m.capsule(a, b, .0105f, col, M_FLESH, 10);
            vec3 nn = V(0, cosf(spin), sinf(spin)); m.ell(b - V(.008f, 0, 0) + nn * .008f, V(.009f, 0, 0), nn * .003f, cross(V(1, 0, 0), nn) * .0075f, 8, V(.9f, .78f, .72f), M_NAIL);
            m.discN(a - V(.0105f, 0, 0), V(-1, 0, 0), .009f, 10, V(.4f, .05f, .05f), M_FLESH, V(.3f, .02f, .02f), .6f);
            for (int g = 0; g < 2; g++) m.tube(a + V(.02f + g * .02f, .0f, 0) + nn * .0098f, a + V(.02f + g * .02f, 0, 0) + nn * .0098f + V(.001f, 0, 0), .0102f, .0102f, 10, col * .6f, M_FLESH); }
    }
    // landed salt, specks
}
static void drawBowl(MB& m) {
    vec3 c = BOWL_C; const float r[7] = { .05f, .07f, .1f, .125f, BOWL_R, BOWL_R - .006f, .045f }, h[7] = { 0, .004f, .02f, .05f, .085f, .085f, .006f };
    m.lathe(c, r, h, 5, 32, V(.97f, .97f, .96f), M_CERAMIC);
    const float ri[4] = { BOWL_R - .006f, .11f, .08f, 0 }, hi[4] = { .085f, .045f, .01f, .01f }; m.lathe(c, ri, hi, 4, 32, V(.95f, .95f, .94f), M_CERAMIC);
    const float rb[2] = { .1185f, .1235f }, hb[2] = { .06f, .07f }; m.lathe(c, rb, hb, 2, 32, V(.3f, .5f, .85f), M_CERAMIC);
    if (g_bowlLevel > 0) { float lv = .012f + g_bowlLevel; float rr = lerpf(.08f, .115f, clampf((lv - .01f) / .04f, 0, 1)); m.discN(c + V(0, lv, 0), V(0, 1, 0), rr, 28, g_bowlLiquid, M_LIQUID, g_bowlLiquid * .9f, .8f); }
    for (auto& f : g_bowlStuff) { float a = f.ang + g_stirAng * (g_bowlSalad ? .8f : .5f); vec3 p = c + V(cosf(a) * f.rad, .02f + g_bowlLevel + f.h, sinf(a) * f.rad);
        if (f.shape == 0) { if (g_bowlLevel < .04f || !SG.active) m.ell(p, V(f.r, 0, 0), V(0, f.r * .45f, 0), V(0, 0, f.r), 12, f.col, M_LIQUID); }
        else if (f.shape == 1) m.ell(p, V(f.r, 0, 0), V(0, f.r * .25f, 0), V(0, 0, f.r), 10, f.col, M_VEG);
        else { m.ell(p, V(f.r * 1.3f, 0, 0), V(0, f.r * .2f, 0), V(0, 0, f.r * .8f), 8, f.col, M_VEG); } }
    if (SG.active && SG.where == 1) { float a = SG.ang; vec3 w = c + V(cosf(a) * .05f, .05f, sinf(a) * .05f);
        if (SG.tool == 1) { for (int k = 0; k < 6; k++) { float b = k * PI / 6; vec3 o = V(cosf(b), 0, sinf(b)); m.tube(w + V(0, .07f, 0), w + o * .02f, .0015f, .0015f, 4, V(.85f, .85f, .88f), M_STEEL); m.tube(w + o * .02f, w - o * .02f, .0015f, .0015f, 4, V(.85f, .85f, .88f), M_STEEL); } m.tube(w + V(0, .07f, 0), w + V(.05f, .22f, .1f), .006f, .007f, 8, V(.9f, .35f, .4f), M_CERAMIC); }
        else { m.ell(w, V(.025f, 0, 0), V(0, .006f, 0), V(0, 0, .02f), 10, V(.85f, .7f, .45f), M_WOOD); m.tube(w, w + V(.05f, .2f, .1f), .005f, .005f, 8, V(.8f, .62f, .4f), M_WOOD); } }
    // the egg waiting to be cracked
    if (EG.n > 0 && EG.cur < EG.n && g_bi >= 0 && g_bi < (int)g_beats.size() && g_beats[g_bi].k == B_CRACK) {
        vec3 p = eggPos(); float u = EG.animT; if (u >= 0) p.y -= tmin(1.0f, u / .12f) * .12f;
        if (u < .12f) m.ell(p, V(.022f, 0, 0), V(0, .028f, 0), V(0, 0, .022f), 16, V(.96f, .9f, .78f), M_SHELL);
        // the hand that holds it
        m.ell(p + V(.035f, .01f, .03f), V(.03f, 0, 0), V(0, .025f, 0), V(0, 0, .04f), 12, V(.98f, .82f, .7f), M_SKIN);
        m.tube(p + V(.04f, .02f, .05f), p + V(.25f, .15f, .3f), .028f, .045f, 12, V(.95f, .55f, .62f), M_CLOTH);
    }
    for (auto& s : g_shells) { vec3 X = V(cosf(s.rot), sinf(s.rot), 0) * (s.half ? .022f : .006f), Y = V(-sinf(s.rot), cosf(s.rot), 0) * (s.half ? .016f : .006f), Z = V(0, 0, s.half ? .022f : .005f); m.ell(s.p, X, Y, Z, 10, V(.96f, .9f, .78f), M_SHELL); }
}
static void drawPlate(MB& m) {
    vec3 c = V(0, BOARD_TOP - .02f, .0f); const float r[6] = { .06f, .065f, .1f, .12f, .125f, .12f }, h[6] = { .0f, .008f, .012f, .022f, .024f, .024f }; m.lathe(c, r, h, 6, 32, V(.98f, .98f, .97f), M_CERAMIC);
    m.discN(c + V(0, .0125f, 0), V(0, 1, 0), .1f, 32, V(.97f, .97f, .96f), M_CERAMIC, V(.9f, .5f, .55f), .94f);
    if (g_plateKind == 2) for (int k = 0; k < 3; k++) { vec3 p = c + V(.002f * k, .02f + k * .011f, -.001f * k); m.tube(p, p + V(0, .01f, 0), .072f, .07f, 28, V(.86f, .56f, .22f), M_VEG, false, true); m.discN(p + V(0, .0102f, 0), V(0, 1, 0), .07f, 28, V(.88f, .6f, .25f), M_VEG, V(.8f, .5f, .18f), .85f); }
    if (g_plateKind == 2) m.box(c + V(0, .055f, 0), V(.012f, .004f, .012f), .4f, V(1.0f, .95f, .6f), M_VEG);
}
static void drawBits(MB& m) {
    for (auto& b : g_bits) { if (b.inPot || b.inPan) continue; vec3 d = norm(b.b - b.a);
        m.tube(b.a, b.b, b.r, b.r * .92f, 10, V(.98f, .82f, .7f), M_SKIN); m.sphere(b.b, b.r * .92f, 10, V(.98f, .82f, .7f), M_SKIN);
        m.discN(b.a - d * .0002f, -d, b.r * .98f, 12, V(.55f, .04f, .04f), M_FLESH, V(.4f, .02f, .02f), .7f); m.discN(b.a - d * .0004f, -d, b.r * .3f, 8, V(.95f, .92f, .85f), M_CERAMIC, V(.9f, .85f, .8f));
        if (b.nail) { vec3 side = norm(cross(d, V(0, 1, 0))); vec3 nu = norm(cross(side, d)); if (nu.y < 0) nu = -nu; m.ell(b.b - d * (b.r * .9f) + nu * (b.r * .72f), d * b.r, nu * (b.r * .28f), side * (b.r * .75f), 8, V(.96f, .82f, .78f), M_NAIL); } }
}
static void drawHanmaNow(MB& m) {
    if (g_hanmaGone) {   // only the hat is left on the counter
        if (g_hatOff) { vec3 b = V(-.35f, 0, -.22f); m.tube(b, b + V(0, .11f, 0), .095f, .1f, 24, V(.98f, .98f, .97f), M_CLOTH); for (int k = 0; k < 5; k++) { float a = k * 2 * PI / 5; m.ell(b + V(cosf(a) * .05f, .14f, sinf(a) * .05f), V(.06f, 0, 0), V(0, .045f, 0), V(0, 0, .06f), 12, V(.98f, .98f, .97f), M_CLOTH); }
            m.tube(b + V(0, .004f, 0), b + V(0, .03f, 0), .097f, .097f, 24, V(.93f, .42f, .52f), M_CLOTH); m.discN(b + V(.05f, -0.0f + .0005f, .08f), V(0, 1, 0), .03f, 12, V(.3f, .01f, .01f), M_BLOOD, V(.3f, .01f, .01f)); }
        return;
    }
    HanmaPose h; memset(&h, 0, sizeof h); h.pos = g_hanmaPos; h.yaw = 0; h.t = g_t; h.horror = g_hor; h.eyes = g_eyes; h.blink = g_blink; h.wave = g_hanmaWave;
    // she looks at the camera, or at the work
    // once it has gone wrong she never looks at the work again: only at you
    // while you work she stretches her neck down and round until her face is at the top of your view, watching
    vec3 peer = g_cam.pos + rayDir(R.W * (.5f + (g_bi % 2 ? .2f : -.2f)), R.H * .24f) * .8f; peer.y = tmax(peer.y, .1f);
    float peerK = smooth(.05f, 1.0f, g_loom);
    vec3 head = mix(V(g_hanmaPos.x, .72f + g_neck * .6f, g_hanmaPos.z), peer, peerK); vec3 look = g_cam.pos - head; if (g_camId != CAM_WIDE && g_camId != CAM_HANMA && g_camId != CAM_TITLE && g_hor < .08f) look = g_cam.tgt - head;
    h.headYaw = clampf(atan2f(-look.x, look.z), -.9f, .9f) * -1.0f; h.headPitch = clampf(atan2f(-look.y, sqrtf(look.x * look.x + look.z * look.z)), -.2f, 1.1f);
    h.headRoll = g_hanmaTilt + g_twitch + (g_hor > .5f ? sinf(g_t * .6f) * .05f : 0); h.lean = g_hanmaLean + g_loom * .2f; h.neck = g_neck; h.headAt = peer; h.headAtK = peerK;
    // her back is to you, but her face isn't
    if (g_subFrames > 0) { h.eyes = 2; h.horror = 1; h.wideMouth = 1; h.mouthOpen = .55f; h.headYaw = 0; h.headPitch = 0; h.headRoll = .35f; h.lean = 0; h.neck = g_neck; h.yaw = 0; drawHanma(m, h, &g_hHand); return; }
    if (g_backTurn) { h.yaw = PI; h.headYaw = PI + sinf(g_t * .4f) * .05f; h.headPitch = .05f; h.headRoll = .25f; }
    h.smile = 1; h.mouthOpen = g_hanmaOpen + (g_talkOn && !g_talk.done ? (.25f + .2f * sinf(g_t * 22)) * (g_talk.mood >= 2 ? .6f : 1.0f) : 0); h.wideMouth = g_hanmaWide;
    h.handL = V(g_hanmaPos.x + .25f, .03f, -.3f); h.handR = V(g_hanmaPos.x - .25f, .03f, -.3f);
    if (QG.active || (g_bi >= 0 && g_bi < (int)g_beats.size() && g_meal == 4 && g_beats[g_bi].k == B_QTE)) { h.handFlat = g_hHandOn; h.handL = g_hHand.palm; h.cleaver = true; h.cleaverRaise = QG.raise; h.handR = V(-.24f, .2f + .3f * QG.raise, -.12f); }
    if (g_meal == 4 && g_hanmaZ > -.6f && !g_hHandOn && !QG.active && g_bi >= 0 && g_bi < (int)g_beats.size() && g_beats[g_bi].k != B_QTE) { h.cleaver = true; h.handR = V(g_hanmaPos.x - .22f, .2f, -.2f); }
    drawHanma(m, h, &g_hHand);
}
// Hanma's previous helpers. From the first meal there is a row of photos above the jar shelf: smiling
// little cooks in chef hats, and an empty frame at the end. After the accident every face has a red X
// through it, and the jars have fingers standing in them. From the fourth meal the empty frame has your
// picture in it; on the last meal yours is crossed out too.
static void flatQuad(MB& m, float x0, float y0, float x1, float y1, float z, vec3 c, int mat) { m.quadN(V(x0, y0, z), V(x1, y0, z), V(x1, y1, z), V(x0, y1, z), V(0, 0, 1), c, mat); }
static void flatBar(MB& m, vec3 a, vec3 b, float w, vec3 c, int mat) { vec3 d = norm(b - a); vec3 s = V(-d.y, d.x, 0) * w; m.quadN(a - s, b - s, b + s, a + s, V(0, 0, 1), c, mat); }
static void drawTrophies(MB& m) {
    if (g_state != ST_PLAY) return;
    bool after = g_meal >= 3 || (g_meal == 2 && g_fingersLost);
    const int N = 7; float z = BACK_Z + .004f + .021f * g_hor;   // the walls breathe out by up to 2 cm (world.vert)
    for (int i = 0; i < N; i++) {
        float cx = -1.58f + i * .135f, cy = .93f + (i % 2) * .025f - (i == 3 ? .015f : 0); float tilt = (i == 2 || i == 5) && after ? .06f : 0;
        bool yours = i == N - 1; bool filled = !yours || g_meal >= 3; bool crossed = after && (!yours || g_meal >= 4);
        flatQuad(m, cx - .05f, cy - .065f + tilt, cx + .05f, cy + .065f, z, V(.95f, .93f, .88f), M_CERAMIC);            // the white card
        flatQuad(m, cx - .04f, cy - .045f + tilt, cx + .04f, cy + .055f, z + .0006f, filled ? V(.62f, .78f, .85f) : V(.85f, .84f, .8f), M_PLAIN);   // the picture
        if (!filled) continue;
        float zz = z + .0012f; vec3 skin = yours ? V(.98f, .82f, .7f) : (i % 3 == 0 ? V(.98f, .8f, .66f) : i % 3 == 1 ? V(.72f, .5f, .36f) : V(.92f, .74f, .6f));
        flatQuad(m, cx - .03f, cy - .045f + tilt, cx + .03f, cy - .02f, zz, i % 2 ? V(.93f, .42f, .52f) : V(.4f, .6f, .9f), M_PLAIN);   // shoulders
        m.discN(V(cx, cy + .005f, zz + .0004f), V(0, 0, 1), .022f, 16, skin, M_PLAIN, skin);                                          // face
        flatQuad(m, cx - .016f, cy + .024f, cx + .016f, cy + .045f, zz + .0008f, V(1, 1, 1), M_PLAIN);                                 // a little chef hat
        for (int s = -1; s <= 1; s += 2) m.discN(V(cx + s * .008f, cy + .008f, zz + .0008f), V(0, 0, 1), .0025f, 6, V(.1f, .07f, .07f), M_PLAIN, V(.1f, .07f, .07f));
        flatBar(m, V(cx - .008f, cy - .004f, zz + .0008f), V(cx + .008f, cy - .004f, zz + .0008f), .0012f, V(.6f, .2f, .25f), M_PLAIN);  // smile
        if (crossed) { vec3 red = V(.55f, .02f, .02f); float zx = zz + .0016f;
            flatBar(m, V(cx - .032f, cy + .04f, zx), V(cx + .032f, cy - .03f, zx), .004f, red, M_BLOOD); flatBar(m, V(cx + .032f, cy + .04f, zx), V(cx - .032f, cy - .03f, zx), .004f, red, M_BLOOD);
            flatBar(m, V(cx + .02f, cy - .03f, zx), V(cx + .021f, cy - .075f - .01f * (i % 3), zx), .0018f, red, M_BLOOD); }   // and it has run
    }
    if (!after) return;
    // the jars: a few fingers stand up in each, like pencils in a cup
    for (int i = 0; i < 5; i++) { vec3 b = V(-1.6f + i * .18f, .68f, BACK_Z + .09f); float top = .12f + .03f * (i % 2) + .025f;
        int n = 2 + (i * 7) % 3; for (int k = 0; k < n; k++) { float a = k * 2.4f + i; vec3 p = b + V(cosf(a) * .022f, top - .03f, sinf(a) * .022f); vec3 d = norm(V(cosf(a) * .3f, 1, sinf(a) * .3f));
            m.capsule(p, p + d * (.035f + .008f * k), .0075f, V(.85f, .72f, .66f), M_SKIN, 8);
            m.ell(p + d * (.035f + .008f * k + .003f) + V(0, 0, .006f), V(.006f, 0, 0), V(0, .009f, 0), V(0, 0, .002f), 6, V(.9f, .8f, .78f), M_NAIL); } }
}
static void buildDyn() {
    MB m; m.o = &F.dyn;
    lampAndClock(m);
    // the cutting board, always
    m.box(BOARD_C, BOARD_H, 0, V(.78f, .58f, .36f), M_WOOD);
    for (auto& s : g_splats) m.discN(s.p, V(0, 1, 0), s.r, 10, s.c, s.mat, s.c * .8f, .7f);
    drawPot(m); drawPan(m); drawBowl(m); if (g_plate) drawPlate(m);
    // the food on the board
    if (g_boardFood) for (auto& p : g_pieces) { vec3 c = CG.c + p.off; drawFoodPiece(m, p.food, c, p.a, p.b, p.cutA, p.cutB, p.roll); }
    // guide lines over the food (and over whatever else lies under them)
    if (CG.active) for (size_t i = 0; i < CG.lines.size(); i++) if (!CG.done[i]) {
        float x = CG.lines[i]; float r = foodR(CG.food, x - CG.c.x); float y = CG.c.y + r + .0015f; bool overHand = CG.accident && CG.phase == 1 && i + 1 == CG.lines.size();
        if (overHand) y = g_hand.palm.y + .012f;
        float zr = tmax(r, .012f) + .004f; if (overHand) zr = .045f; float pulse = .6f + .4f * sinf(g_t * 7);
        vec3 col = overHand ? V(1.0f, .2f * pulse, .15f) : g_meal >= 3 ? V(1.0f, .3f, .25f) * pulse : V(.4f, .95f, 1.0f) * (.7f + .3f * pulse);
        for (int k = 0; k < 8; k++) { float z0 = CG.lineZ - zr + k * (2 * zr / 8), z1 = z0 + zr / 8 * 1.2f; m.quadN(V(x - .0012f, y, z0), V(x + .0012f, y, z0), V(x + .0012f, y, z1), V(x - .0012f, y, z1), V(0, 1, 0), col * 1.6f, M_GUIDE); }
    }
    if (QG.active) for (size_t i = 0; i < QG.lines.size(); i++) if (!QG.done[i]) { float x = QG.lines[i]; float y = g_hHand.palm.y + .014f; float pulse = .6f + .4f * sinf(g_t * 9);
        for (int k = 0; k < 8; k++) { float z0 = g_hHand.palm.z - .05f + k * .0125f, z1 = z0 + .008f; m.quadN(V(x - .0013f, y, z0), V(x + .0013f, y, z0), V(x + .0013f, y, z1), V(x - .0013f, y, z1), V(0, 1, 0), V(1.0f, .9f, .2f) * pulse * 1.8f, M_GUIDE); } }
    drawBits(m);
    if (g_handVisible && (CG.active || (g_bi >= 0 && g_bi < (int)g_beats.size() && (g_beats[g_bi].k == B_ACCIDENT || g_beats[g_bi].k == B_QTE || g_beats[g_bi].k == B_SAY || g_beats[g_bi].k == B_DRAG)) || g_boardFood)) {
        HandPose h = g_hand; h.t = g_t; h.tremble = tmax(g_handTremble, g_fingersLost ? .35f : 0.0f); drawHand(m, h); }
    if (g_knifeVisible) drawKnife(m, g_knife, 0, g_knifeBlood, V(.98f, .82f, .7f), V(.95f, .55f, .62f), true);
    if (SN.active) { vec3 s = SN.shaker; static const vec3 BC[5] = { { 1, 1, 1 }, { 1, 1, 1 }, { .95f, .95f, .97f }, { .95f, .82f, .35f }, { .5f, .26f, .08f } };
        if (SN.kind == 2) { m.tube(s - V(0, .03f, 0), s + V(0, .035f, 0), .018f, .016f, 16, V(.95f, .95f, .97f), M_CERAMIC, true, false); m.sphere(s + V(0, .035f, 0), .016f, 12, V(.8f, .8f, .82f), M_STEEL); }
        else { vec3 tip = s - V(0, .02f, 0); m.tube(tip + V(0, .02f, 0), tip + V(0, .1f, 0), .022f, .022f, 16, BC[SN.kind] * .8f, M_CERAMIC, true, true); m.tube(tip, tip + V(0, .025f, 0), .006f, .02f, 12, BC[SN.kind], M_CERAMIC); }
        m.ell(s + V(.03f, .03f, .02f), V(.028f, 0, 0), V(0, .03f, 0), V(0, 0, .035f), 12, V(.98f, .82f, .7f), M_SKIN); m.tube(s + V(.04f, .04f, .04f), s + V(.25f, .2f, .35f), .028f, .045f, 12, V(.95f, .55f, .62f), M_CLOTH); }
    for (auto& p : g_parts) { float s = p.size; int mat = p.kind == 1 ? M_BLOOD : p.kind >= 10 ? (p.kind == 12 ? M_CERAMIC : M_LIQUID) : M_VEG; vec3 c = p.p;
        vec3 a = c + V(s, 0, 0), b = c - V(s, 0, 0), d = c + V(0, s * 1.3f, 0), e = c - V(0, s * 1.3f, 0), f = c + V(0, 0, s), g = c - V(0, 0, s);
        m.tri(a, d, f, p.c, mat); m.tri(f, d, b, p.c, mat); m.tri(b, d, g, p.c, mat); m.tri(g, d, a, p.c, mat); m.tri(f, e, a, p.c, mat); m.tri(b, e, f, p.c, mat); m.tri(g, e, b, p.c, mat); m.tri(a, e, g, p.c, mat); }
    drawHanmaNow(m);
    drawTrophies(m);
    // someone stands outside the window in the rain. You only see them when the lightning lights the sky,
    // and each time it flashes they are closer to the glass. The fifth time there is nobody there.
    if (g_meal == 3 && g_state == ST_PLAY && g_figure > 0 && g_figure < 5) {
        static const float SC[5] = { 0, .45f, .7f, 1.0f, 1.6f }, XS[5] = { 0, .4f, .36f, .33f, .32f };
        float s = SC[g_figure], x = XS[g_figure], z = BACK_Z + .003f; vec3 ink = V(.004f, .004f, .006f);
        float hy = .25f + .55f * s; if (g_figure == 4) hy = .7f;
        m.ell(V(x, hy, z), V(.075f * s, 0, 0), V(0, .09f * s, 0), V(0, 0, .001f), 20, ink, M_EMIT);                             // head
        m.ell(V(x, hy + .06f * s, z), V(.09f * s, 0, 0), V(0, .045f * s, 0), V(0, 0, .001f), 16, ink, M_EMIT);                  // the hat's ghost
        m.ell(V(x, hy - .32f * s, z), V(.22f * s, 0, 0), V(0, .26f * s, 0), V(0, 0, .001f), 20, ink, M_EMIT);                   // shoulders
        m.tube(V(x, hy - .12f * s, z), V(x, hy - .05f * s, z), .03f * s, .03f * s, 8, ink, M_EMIT);
        for (int e = -1; e <= 1; e += 2) m.ell(V(x + e * .026f * s, hy + .005f * s, z + .0015f), V(.008f * s, 0, 0), V(0, .005f * s, 0), V(0, 0, .0005f), 10, V(.6f, .02f, .01f), M_EMIT);
    }
}

// ------------------------------------------------------------------ the frame's view and lighting
// where her head is when she stands straight (matches drawHanma with lean 0)
static vec3 hanmaHeadRest() { vec3 nd = norm(V(0, 1, g_neck * 1.6f)); return g_hanmaPos + V(0, .85f + .42f + .17f, 0) + nd * (.17f + g_neck); }
static void setupFrame() {
    cameraBasis();
    vec3 sh = V(0, 0, 0); if (g_shake > 0) sh = V(sinf(g_t * 53), sinf(g_t * 47 + 1), sinf(g_t * 59 + 2)) * g_shake;
    vec3 breathe = V(sinf(g_t * .9f) * .002f, sinf(g_t * 1.3f) * .002f, 0) * (1 + g_hor * 3);
    F.time = g_t; F.cam = g_cam.pos + sh + breathe; vec3 tgt = g_cam.tgt;
    if (g_subFrames > 0) { vec3 hc = hanmaHeadRest() + V((g_subWord % 3 - 1) * .03f, 0, 0); F.cam = hc + V(.02f, -.02f, .27f); tgt = hc + V(0, -.02f, 0); }
    vec3 f = norm(tgt - F.cam); F.r = norm(cross(f, V(0, 1, 0))); F.u = cross(F.r, f); F.f = f;
    if (g_roll != 0) { vec3 r2 = F.r * cosf(g_roll) + F.u * sinf(g_roll), u2 = F.u * cosf(g_roll) - F.r * sinf(g_roll); F.r = r2; F.u = u2; } F.ty = g_ty; F.tx = g_tx;
    g_cf = F.f; g_cr = F.r; g_cu = F.u;
    LightSet a = lightSet(g_lightPrev), b = lightSet(g_light); float k = smooth(0, 1, g_lightK);
    float flick = g_flick;
    F.sun = norm(mix(a.sun, b.sun, k)); F.sunCol = mix(a.sunCol, b.sunCol, k) * flick; F.fogCol = mix(a.fog, b.fog, k) * (.4f + .6f * flick); F.skyTop = mix(a.sky, b.sky, k); F.ground = mix(a.ground, b.ground, k) * (.5f + .5f * flick);
    F.amb = lerpf(a.amb, b.amb, k) * (.35f + .65f * flick); F.night = lerpf(a.night, b.night, k); F.fogD = lerpf(30, 5, g_hor * .6f); F.shadowK = lerpf(a.shadowK, b.shadowK, k);
    F.rain = g_lightning; F.horror = g_hor; F.shadowC = V(g_cam.tgt.x, 0.05f, g_cam.tgt.z * .5f); F.shadowR = 1.0f;
    if (g_camId == CAM_WIDE || g_camId == CAM_TITLE || g_camId == CAM_HANMA) { F.shadowC = V(g_hanmaPos.x * .5f, .2f, -.3f); F.shadowR = 1.6f; }
    // lights: the pendant, the window, the burners, a red glow at the end
    F.lights.clear(); float lampOn = lerpf(a.lamp, b.lamp, k) * flick; vec3 lc = mix(a.lampCol, b.lampCol, k);
    if (lampOn > .02f) { Light L = { lampPos() - V(0, .12f, 0), 2.6f, lc * lampOn }; F.lights.push_back(L); }
    float win = lerpf(a.window, b.window, k); if (win > .02f) { Light L = { V(0, .65f, BACK_Z + .3f), 2.2f, V(.75f, .85f, 1.0f) * win * .6f }; F.lights.push_back(L); }
    if (g_burnerPot) { Light L = { POT_C + V(0, .02f, .1f), .35f, V(.3f, .45f, 1.0f) * .4f }; F.lights.push_back(L); }
    if (g_burnerPan) { Light L = { PAN_C + V(0, .02f, .1f), .35f, V(.3f, .45f, 1.0f) * .4f }; F.lights.push_back(L); }
    if (g_lightning > 0) { Light L = { V(0, .7f, BACK_Z + .1f), 4.0f, V(.7f, .8f, 1.0f) * g_lightning * 1.5f }; F.lights.push_back(L); }
    // the post look: bloom, a soft lens, grain; the horror drains colour and adds fringes
    F.bloom = .55f + .25f * g_hor; F.exposure = 1.05f; F.vignette = .3f + .5f * g_hor; F.sat = lerpf(1.08f, .55f, g_hor); F.warmth = 1 - g_hor;
    F.flashCol = g_flashCol; F.flash = g_flash; F.fade = g_fade;
    F.focus = len(g_cam.tgt - g_cam.pos); F.dofK = .9f + g_tears * 6; F.aberr = .12f + g_hor * .5f + g_aberr; F.grain = .02f + .05f * g_hor; F.bloodVig = g_bloodVig; F.glitch = g_glitch + (g_hor > .9f ? .05f : 0);
    F.horror = g_hor;
    if (g_subFrames > 0) { vec3 hc = hanmaHeadRest(); Light L = { hc + V(-.1f, -.15f, .25f), .8f, V(1.0f, .35f, .25f) * 1.6f }; F.lights.push_back(L);
        F.focus = .27f; F.dofK = .4f; F.flashCol = V(.4f, 0, 0); F.flash = .15f; F.glitch = .6f; F.aberr = 1.2f; F.vignette = 1.2f; }
}

// ------------------------------------------------------------------ 2D: dialogue, hints, meters, cards, menus
static float us() { return (float)tmax(2, (int)(R.H / 240.0f + .5f)); }
static void hanmaPortrait(float cx, float cy, float r) {
    Ui& u = U; bool bad = g_eyes > 0 || g_hor > .3f;
    u.disc(cx, cy, r + 3, bad ? C(.2f, .02f, .02f) : C(.95f, .45f, .55f)); u.disc(cx, cy, r, C(.99f, .83f, .72f));
    u.disc(cx, cy - r * .55f, r * .95f, C(.4f, .24f, .15f), 20); u.disc(cx, cy - r * .1f, r * .82f, C(.99f, .83f, .72f));
    u.rrect(cx - r * .6f, cy - r * 1.45f, r * 1.2f, r * .7f, r * .3f, WHITE); u.disc(cx - r * .3f, cy - r * 1.45f, r * .38f, WHITE); u.disc(cx + r * .3f, cy - r * 1.45f, r * .38f, WHITE); u.disc(cx, cy - r * 1.6f, r * .4f, WHITE);
    for (int s = -1; s <= 1; s += 2) {
        if (!bad) { u.disc(cx + s * r * .32f, cy + r * .02f, r * .12f, INK); u.disc(cx + s * r * .32f - r * .04f, cy - r * .03f, r * .04f, WHITE); u.disc(cx + s * r * .55f, cy + r * .3f, r * .12f, C(1, .55f, .6f, .7f)); }
        else { u.disc(cx + s * r * .32f, cy + r * .02f, r * .17f, C(0, 0, 0)); if (g_eyes == 2) u.disc(cx + s * r * .32f, cy + r * .02f, r * .035f, RED); }
    }
    float w = bad ? r * .55f : r * .32f; float open = g_talkOn && !g_talk.done ? (.5f + .5f * sinf(g_t * 22)) : 0;
    if (!bad) { u.ringArc(cx, cy + r * .2f, r * .32f, r * .4f, .3f, PI - .3f, C(.6f, .15f, .2f), 12); if (open > 0) u.disc(cx, cy + r * .52f, r * .1f * open + 1, C(.5f, .1f, .12f)); }
    else { u.rect(cx - w, cy + r * .4f, w * 2, r * .15f + r * .15f * open, C(.15f, .0f, .02f)); for (int i = 0; i < 7; i++) u.tri(cx - w + i * w * 2 / 7, cy + r * .4f, cx - w + (i + 1) * w * 2 / 7, cy + r * .4f, cx - w + (i + .5f) * w * 2 / 7, cy + r * .5f, CREAM); }
}
static void drawTalk(float W, float H) {
    if (!g_talkOn) return; float k = us(); float pad = k * 4; float bw = g_talk.blocking ? tmin(W * .62f, k * 230) : tmin(W * .5f, k * 190), bx = W * .5f - bw * .5f + k * (g_talk.blocking ? 18 : -10);
    float lines = g_talk.blocking ? 3.0f : 2.0f; float bh = pad * 2 + lines * k * 12;
    // story lines sit at the bottom so Hanma's face stays in view; quick remarks during a task go up top
    float by = g_talk.blocking ? H - bh - k * 8 : H * .045f + k * 6;
    bool bad = g_talk.mood >= 2; Col body = bad ? C(.12f, .04f, .05f, .9f) : C(1.0f, .98f, .94f, .95f), rim = bad ? C(.5f, .05f, .05f) : C(.95f, .45f, .55f);
    U.panel(bx, by, bw, bh, body, rim, k * 4);
    hanmaPortrait(bx - k * 14, by + bh * .55f, k * 11);
    U.rrect(bx + k * 4, by - k * 6, Ui::width("HANMA", k) + k * 8, k * 11, k * 3, rim); U.text(bx + k * 8, by - k * 4, "HANMA", WHITE, k);
    U.drip = bad ? g_hor : 0; U.t = g_t;
    std::string s = g_talk.text.substr(0, (size_t)tmin((float)g_talk.text.size(), g_talk.shown));
    // now and then, for a moment, one of her words is a different word
    if (g_meal >= 3 || (g_meal == 2 && g_fingersLost)) {
        int slot = (int)(g_t * 7); if (slot != g_wordSlot) { g_wordSlot = slot; g_wordIdx = rnd() < .05f + .08f * g_hor ? (int)(rnd() * 64) : -1; }
        if (g_wordIdx >= 0) {
            static const char* BADW[10] = { "meat", "mine", "stay", "hungry", "forever", "yours", "inside", "skin", "eat", "always" };
            std::vector<size_t> st; for (size_t i = 0; i < s.size(); i++) if (s[i] != ' ' && (i == 0 || s[i - 1] == ' ')) st.push_back(i);
            if (st.size() > 1) { size_t w = st[(size_t)g_wordIdx % st.size()]; size_t e = w; while (e < s.size() && s[e] != ' ' && s[e] != ',' && s[e] != '.' && s[e] != '!' && s[e] != '?') e++;
                std::string rep = BADW[(g_wordIdx * 7 + g_wordSlot) % 10]; if (isupper((unsigned char)s[w])) { for (auto& c : rep) c = (char)toupper(c); if (e - w > 1 && islower((unsigned char)s[w + 1])) for (size_t q = 1; q < rep.size(); q++) rep[q] = (char)tolower(rep[q]); }
                s = s.substr(0, w) + rep + s.substr(e); }
        }
    }
    float jit = g_talk.mood >= 3 ? 1.0f : 0; float ox = jit * sinf(g_t * 60) * k * .3f;
    U.para(bx + pad + ox, by + pad, bw - pad * 2, s.c_str(), bad ? C(.95f, .82f, .78f) : INK, k, k * 12);
    U.drip = 0;
    if (g_talk.done && g_talk.blocking && fmodf(g_t, .8f) < .55f) U.text(bx + bw - pad - k * 5, by + bh - pad - k * 4, ">", bad ? RED : PINK, k);
}
static void drawSubliminal(float W, float H) {
    // a few frames of her face, too close, then nothing. No sound.
    // (the 3D view is already her face, inches away: see setupFrame)
    static const char* WORDS[6] = { "STAY", "MINE", "HUNGRY", "LOOK AT ME", "OPEN WIDE", "DON'T LOOK UP" };
    U.drip = 1; U.textf(W / 2, H * .8f, C(.85f, .04f, .04f), us() * 3, 1, "%s", WORDS[g_subWord % 6]); U.drip = 0;
}
static void drawHint(float W, float H) {
    if (g_hint.empty() || g_state != ST_PLAY) return; if (g_bi < 0 || g_bi >= (int)g_beats.size()) return; BK k0 = g_beats[g_bi].k;
    if (k0 != B_CHOP && k0 != B_STIR && k0 != B_CRACK && k0 != B_FLIP && k0 != B_SEASON && k0 != B_DRAG && k0 != B_QTE) return;
    float k = us(); float a = clampf(g_hintT * 3, 0, 1); float w = Ui::width(g_hint.c_str(), k) + k * 16; float x = W / 2 - w / 2, y = H - k * 24;
    bool bad = g_meal >= 3 || (g_meal == 2 && g_hor > .3f);
    U.panel(x, y, w, k * 14, bad ? C(.1f, .02f, .02f, .85f * a) : C(.15f, .45f, .55f, .85f * a), bad ? C(.6f, .05f, .05f, a) : C(.6f, .95f, 1.0f, a), k * 6);
    U.drip = bad ? .6f : 0; U.text(x + k * 8, y + k * 3.5f, g_hint.c_str(), fade(WHITE, a), k, true, bad); U.drip = 0;
}
static void meter(float x, float y, float w, float h, float v, Col c, const char* label, float k) {
    U.rrect(x - 2, y - 2, w + 4, h + 4, h * .5f + 2, C(0, 0, 0, .6f)); U.rrect(x, y, w, h, h * .5f, C(.2f, .2f, .22f, .9f));
    if (v > .01f) U.rrectG(x, y, tmax(h, w * clampf(v, 0, 1)), h, h * .5f, lerpc(c, WHITE, .4f), scalec(c, .7f));
    if (label) U.text(x, y - k * 10, label, WHITE, k);
}
static void drawGameUi(float W, float H) {
    float k = us(); if (g_bi < 0 || g_bi >= (int)g_beats.size()) return; Beat& b = g_beats[g_bi];
    if (b.k == B_CHOP && CG.active) { int n = 0; for (int d : CG.done) n += d; float v = CG.lines.empty() ? 0 : n / (float)CG.lines.size(); meter(W - k * 90, H * .06f + k * 10, k * 80, k * 6, v, MINT, "CHOPS", k);
        if (CG.accident && CG.phase == 1) { float u = clampf(1 - CG.pressT / 7, 0, 1); meter(W / 2 - k * 60, H * .62f, k * 120, k * 6, u, RED, "QUICK!", k * 1.5f); } }
    if (b.k == B_STIR && SG.active) { meter(W - k * 90, H * .06f + k * 10, k * 80, k * 6, SG.prog / SG.need, MINT, SG.tool == 1 ? "WHISK" : "STIR", k);
        float sp = clampf(SG.speed / 22, 0, 1); float gx = W - k * 90, gy = H * .06f + k * 34; meter(gx, gy, k * 80, k * 4, sp, SG.speed > 19 ? RED : SG.speed > 3 ? GOLD : GREY, "SPEED", k);
        U.rect(gx + k * 80 * (3.0f / 22), gy - 2, 2, k * 4 + 4, WHITE); U.rect(gx + k * 80 * (16.0f / 22), gy - 2, 2, k * 4 + 4, WHITE);
        float sx, sy; vec3 c = SG.where == 0 ? POT_C : BOWL_C; if (project(c + V(0, .08f, 0), sx, sy)) { float r = R.H * .18f; for (int i = 0; i < 3; i++) { float a = -g_t * 3 + i * 2.1f; U.ringArc(sx, sy, r, r + k * 1.2f, a, a + 1.2f, C(1, 1, 1, .5f), 10); U.tri(sx + cosf(a) * (r + k * .6f), sy + sinf(a) * (r + k * .6f), sx + cosf(a - .2f) * (r + k * 4), sy + sinf(a - .2f) * (r + k * 4), sx + cosf(a - .2f) * (r - k * 3), sy + sinf(a - .2f) * (r - k * 3), C(1, 1, 1, .5f)); } } }
    if (b.k == B_CRACK) { float w = k * 120, x = W / 2 - w / 2, y = H * .7f; U.rrect(x - 3, y - 3, w + 6, k * 10 + 6, k * 3, C(0, 0, 0, .6f)); U.rrect(x, y, w, k * 10, k * 3, C(.3f, .3f, .32f, .9f));
        U.rrect(x + w * (.5f - .14f), y, w * .28f, k * 10, k * 2, MINT); U.rect(x + w * .5f - 1, y, 2, k * 10, WHITE);
        float pos = .5f + .5f * sinf(EG.needle); U.tri(x + w * pos, y - k * 1, x + w * pos - k * 3, y - k * 6, x + w * pos + k * 3, y - k * 6, GOLD); U.rect(x + w * pos - 1, y, 2, k * 10, GOLD);
        U.textf(W / 2, y + k * 14, CREAM, k, 1, "EGG %d OF %d", tmin(EG.cur + 1, EG.n), EG.n); }
    if (b.k == B_FLIP && FG.active) { float ck = g_panCook[g_panSide]; float w = k * 120, x = W / 2 - w / 2, y = H * .72f;
        U.rrect(x - 3, y - 3, w + 6, k * 8 + 6, k * 3, C(0, 0, 0, .6f)); for (int i = 0; i < 24; i++) { float u = i / 24.0f; Col c = u < .62f ? lerpc(C(.98f, .9f, .66f), C(.86f, .55f, .2f), u / .62f) : lerpc(C(.86f, .55f, .2f), C(.15f, .07f, .03f), (u - .62f) / .38f); U.rect(x + w * u, y, w / 24 + 1, k * 8, c); }
        U.frame(x + w * .5f, y - 2, w * .24f, k * 8 + 4, GOLD, 2); U.tri(x + w * ck, y - k, x + w * ck - k * 3, y - k * 6, x + w * ck + k * 3, y - k * 6, WHITE);
        U.textf(W / 2, y + k * 12, CREAM, k, 1, "FLIP %d OF %d", tmin(FG.done + 1, FG.flips), FG.flips); }
    if (b.k == B_SEASON && SN.active) meter(W - k * 90, H * .06f + k * 10, k * 80, k * 6, SN.landed / (float)SN.need, GOLD, "COVERAGE", k);
    if (b.k == B_DRAG) { int left = 0; for (auto& q : g_bits) if (!q.inPot) left++; U.textf(W - k * 10, H * .06f + k * 4, C(.95f, .8f, .8f), k, 2, "%d LEFT", left); }
    if (b.k == B_QTE && QG.active) { meter(W / 2 - k * 70, H * .1f + k * 52, k * 140, k * 7, QG.raise, RED, "THE CLEAVER", k * 1.5f); }
    // popups
    for (auto& p : g_pops) { float a = 1 - smooth(.7f, 1.1f, p.t); U.textf(p.sx, p.sy - p.t * k * 18, fade(p.c, a), k * p.k, 1, "%s", p.s.c_str()); }
}
static void starRow(float cx, float y, int n, float r, float t, bool bleed) {
    for (int i = 0; i < 5; i++) { float x = cx + (i - 2) * r * 2.4f; float appear = clampf((t - .25f * i) * 4, 0, 1); bool on = i < n;
        U.star(x + 2, y + 2, r * appear, C(0, 0, 0, .5f)); U.star(x, y, r * appear, on ? (bleed ? C(.8f, .05f, .05f) : GOLD) : C(.3f, .3f, .32f));
        if (on && bleed) U.rectG(x - r * .1f, y + r * .3f, r * .2f, r * (.4f + .8f * sinf(t + i) * sinf(t + i)) * appear, C(.8f, .05f, .05f), C(.4f, .0f, .0f)); }
}
static void drawFakeTitle(float W, float H);
static void drawCard(float W, float H) {
    if (g_bi < 0 || g_bi >= (int)g_beats.size()) return; Beat& b = g_beats[g_bi]; float k = us();
    if (b.k == B_FAKE) { drawFakeTitle(W, H); return; }
    if (b.k == B_CARD) {
        float a = clampf(g_bt * 2, 0, 1); bool bad = g_meal >= 3;
        U.rect(0, 0, W, H, bad ? C(.05f, 0, 0, .65f * a) : C(.98f, .55f, .62f, .55f * a));
        float w = tmin(W * .7f, k * 220), h = k * 70, x = W / 2 - w / 2, y = H * .5f - h / 2;
        U.panel(x, y, w, h, bad ? C(.1f, .02f, .02f, .95f) : C(1, .98f, .94f, .97f), bad ? C(.6f, .05f, .05f) : C(.95f, .45f, .55f), k * 6);
        U.drip = bad ? g_hor : 0; U.t = g_t;
        char num[32]; snprintf(num, sizeof num, "MEAL %d", g_meal + 1);
        U.textf(W / 2, y + k * 8, bad ? C(.8f, .3f, .3f) : PINK, k * 1.5f, 1, "%s", num);
        U.textf(W / 2, y + k * 26, bad ? C(.95f, .85f, .8f) : INK, k * 3, 1, "%s", b.text.c_str());
        U.drip = 0;
        if (g_bt > 1.0f && fmodf(g_t, 1.0f) < .7f) U.textf(W / 2, y + h + k * 8, bad ? C(.8f, .5f, .5f) : WHITE, k, 1, "CLICK TO START");
    }
    if (b.k == B_GRADE) {
        float a = clampf(g_bt * 2, 0, 1); bool bad = g_meal >= 2;
        float tot = 0; for (auto& s : g_scores) tot += s.s; float avg = g_scores.empty() ? 1 : tot / g_scores.size();
        int stars = avg > .88f ? 5 : avg > .72f ? 4 : avg > .52f ? 3 : avg > .32f ? 2 : 1; if (bad) stars = 5;
        static const char* PRAISE[5] = { "Hanma is so proud of you!", "Yummy-yum! A gold star cook!", "Hanma is SO, SO proud of you.", "DELICIOUS. Hanma wonders how the REST of you tastes.", "" };
        static const char* GRADE[6] = { "", "KEEP TRYING!", "NOT BAD!", "GOOD JOB!", "GREAT!", "PERFECT!" };
        U.rect(0, 0, W, H, bad ? C(.08f, 0, 0, .5f * a) : C(1, .85f, .6f, .35f * a));
        float w = tmin(W * .72f, k * 240), h = k * (92 + 11 * (float)g_scores.size()), x = W / 2 - w / 2, y = H * .5f - h / 2;
        U.panel(x, y, w, h, bad ? C(.1f, .02f, .02f, .95f) : C(1, .98f, .94f, .97f), bad ? C(.6f, .05f, .05f) : GOLD, k * 6);
        U.drip = bad ? .4f + g_hor : 0; U.t = g_t;
        U.textf(W / 2, y + k * 6, bad ? C(.8f, .4f, .4f) : PINK, k, 1, "%s", MEAL_NAME[g_meal]);
        const char* gr = GRADE[stars]; if (g_meal == 3) gr = "DELICIOUS";
        float jx = bad ? sinf(g_t * 40) * k * .4f : 0;
        U.textf(W / 2 + jx, y + k * 18, bad ? RED : GOLD, k * 3, 1, "%s", gr);
        starRow(W / 2, y + k * 48, stars, k * 6, g_bt, bad);
        float ly = y + k * 62; for (auto& s : g_scores) { Col c; const char* r = rating(s.s, c); if (bad) { r = "PERFECT"; c = C(.9f, .3f, .3f); } U.text(x + k * 12, ly, s.name.c_str(), bad ? C(.9f, .8f, .78f) : INK, k); U.textf(x + w - k * 12, ly, c, k, 2, "%s", r); ly += k * 11; }
        U.textf(W / 2, ly + k * 4, bad ? C(.95f, .7f, .7f) : C(.75f, .3f, .4f), k, 1, "%s", PRAISE[tmin(g_meal, 3)]);
        U.drip = 0;
        if (g_bt > 1.5f && fmodf(g_t, 1.0f) < .7f) U.textf(W / 2, y + h + k * 8, bad ? C(.8f, .5f, .5f) : WHITE, k, 1, "CLICK TO CONTINUE");
    }
    if (b.k == B_END) {
        float a = clampf(g_bt * .7f, 0, 1);
        if (b.a == 1) {   // today's special: a cheerful card over black
            U.rect(0, 0, W, H, C(0, 0, 0, 1));
            float w = tmin(W * .7f, k * 230), h = k * 110, x = W / 2 - w / 2, y = H * .5f - h / 2;
            U.panel(x, y, w, h, fade(C(1, .97f, .92f), a), fade(C(.95f, .45f, .55f), a), k * 6);
            U.textf(W / 2, y + k * 8, fade(PINK, a), k * 1.2f, 1, "TODAY'S SPECIAL");
            U.drip = a; U.t = g_t; U.textf(W / 2, y + k * 24, fade(RED, a), k * 5, 1, "YOU"); U.drip = 0;
            starRow(W / 2, y + k * 72, 5, k * 6, g_bt - 1, false);
            U.textf(W / 2, y + k * 88, fade(INK, a), k, 1, "Delicious! Hanma is SO proud of you, sweetie.");
            if (g_bt > 4) U.textf(W / 2, H - k * 20, fade(C(.8f, .2f, .2f), .6f + .3f * sinf(g_t * 3)), k * 1.5f, 1, "THE END");
        } else {
            float w = tmin(W * .7f, k * 230), h = k * 96, x = W / 2 - w / 2, y = H * .5f - h / 2;
            U.panel(x, y, w, h, fade(C(1, .98f, .94f, .95f), a), fade(GOLD, a), k * 6);
            U.textf(W / 2, y + k * 8, fade(PINK, a), k * 1.2f, 1, "ENDING");
            U.textf(W / 2, y + k * 22, fade(GOLD, a), k * 4, 1, "HEAD CHEF");
            U.textf(W / 2, y + k * 58, fade(INK, a), k, 1, "Hanma's kitchen is yours now.");
            U.textf(W / 2, y + k * 70, fade(C(.6f, .3f, .35f), a), k, 1, "Somebody has to feed everyone.");
            if (g_bt > 4) U.textf(W / 2, H - k * 20, fade(INK, .6f + .3f * sinf(g_t * 3)), k * 1.5f, 1, "THE END");
            // a whisper at the very end
            if (g_bt > 6.5f && g_bt < 6.62f) { U.rect(0, 0, W, H, C(0, 0, 0, 1)); hanmaPortrait(W / 2, H / 2, k * 40); }
        }
    }
}
// ------------------------------------------------------------------ title and menus
struct MItem { int id; std::string s; };
static std::vector<MItem> g_mi; static int g_act;
static void menuList(float cx, float y, float rowH, float k, bool bad) {
    g_act = -1; float mx = P.x, my = P.y; int n = (int)g_mi.size(); if (n == 0) return; g_sel = (g_sel % n + n) % n;
    if (g_hit[VK_UP] || g_hit['W']) { g_sel = (g_sel + n - 1) % n; sfx(S_UI, .25f); } if (g_hit[VK_DOWN] || g_hit['S']) { g_sel = (g_sel + 1) % n; sfx(S_UI, .25f); }
    for (int i = 0; i < n; i++) { float w = Ui::width(g_mi[i].s.c_str(), k) + k * 20, x = cx - w / 2, yy = y + i * rowH; bool over = mx > x && mx < x + w && my > yy - k * 3 && my < yy + k * 10;
        static float lastMx = -1, lastMy = -1; if (over && (mx != lastMx || my != lastMy)) { if (g_sel != i) sfx(S_UI, .2f); g_sel = i; } if (i == n - 1) { lastMx = mx; lastMy = my; }
        bool s = g_sel == i; if (s) U.panel(x, yy - k * 3, w, k * 13, bad ? C(.4f, .03f, .03f, .9f) : C(.95f, .45f, .55f, .92f), bad ? C(.7f, .1f, .1f) : WHITE, k * 5);
        U.textf(cx, yy, s ? WHITE : (bad ? C(.8f, .6f, .6f) : C(1, .95f, .9f)), k, 1, "%s", g_mi[i].s.c_str());
        if (over && P.pressed) { g_act = g_mi[i].id; sfx(S_UI2, .4f); } }
    if (g_hit[VK_RETURN] || g_hit[VK_SPACE]) { g_act = g_mi[g_sel].id; sfx(S_UI2, .4f); }
}
static void titleScreen(float W, float H) {
    float k = us(); bool bad = SV.endA || SV.endB; g_mi.clear();
    U.rectG(0, 0, W, H * .45f, C(0, 0, 0, .25f), C(0, 0, 0, 0));
    // the logo
    float lk = k * 4.2f; U.drip = bad ? .8f : 0; U.t = g_t;
    float bob = sinf(g_t * 2) * k;
    U.textf(W / 2 + lk * .5f, H * .1f + bob + lk * .5f, C(.5f, .1f, .2f, .6f), lk, 1, "COOKING");
    U.textf(W / 2, H * .1f + bob, C(1, .98f, .94f), lk, 1, "COOKING");
    U.textf(W / 2, H * .1f + lk * 9 + bob, bad ? C(.85f, .1f, .1f) : C(.98f, .42f, .55f), lk * 1.35f, 1, "HANMA");
    U.drip = 0;
    U.textf(W / 2, H * .1f + lk * 21, C(1, .95f, .85f), k, 1, bad ? "Hanma is waiting for you, sweetie." : "Let's cook with Hanma!");
    float my = H * .62f;
    if (g_page == 0) {
        g_mi.push_back({ 1, "START COOKING" }); if (SV.unlocked > 1) g_mi.push_back({ 2, "CHOOSE A MEAL" }); g_mi.push_back({ 3, "SETTINGS" }); g_mi.push_back({ 4, "QUIT" });
        menuList(W / 2, my, k * 15, k * 1.2f, bad);
        if (g_act == 1) startMeal(0); if (g_act == 2) { g_page = 1; g_sel = 0; } if (g_act == 3) { g_page = 2; g_sel = 0; } if (g_act == 4) g_quit = true;
    } else if (g_page == 1) {
        for (int i = 0; i < SV.unlocked; i++) { char b[64]; snprintf(b, sizeof b, "%d. %s", i + 1, MEAL_NAME[i]); g_mi.push_back({ 10 + i, b }); } g_mi.push_back({ 99, "BACK" });
        menuList(W / 2, my - k * 30, k * 14, k, bad); if (g_act >= 10 && g_act < 15) startMeal(g_act - 10); if (g_act == 99 || g_hit[VK_ESCAPE]) { g_page = 0; g_sel = 0; }
    } else if (g_page == 2) {
        char b[5][64]; snprintf(b[0], 64, "VOLUME  < %d >", cfg.volume); snprintf(b[1], 64, "MUSIC  < %d >", cfg.music); snprintf(b[2], 64, "FULLSCREEN  %s", cfg.fullscreen ? "ON" : "OFF"); snprintf(b[3], 64, "RESOLUTION  %s", cfg.half ? "HALF (FAST)" : "FULL"); snprintf(b[4], 64, "VSYNC  %s", cfg.vsync ? "ON" : "OFF");
        for (int i = 0; i < 5; i++) g_mi.push_back({ 20 + i, b[i] }); g_mi.push_back({ 99, "BACK" });
        menuList(W / 2, my - k * 20, k * 14, k, bad);
        int lr = (g_hit[VK_RIGHT] || g_hit['D']) ? 1 : (g_hit[VK_LEFT] || g_hit['A']) ? -1 : 0; int sel = g_mi[g_sel].id;
        if (g_act == 20 || (lr && sel == 20)) { cfg.volume = (cfg.volume + (lr ? lr * 10 : 10) + 110) % 110; if (cfg.volume > 100) cfg.volume = 0; A.volume = cfg.volume / 100.f; saveCfg(); }
        if (g_act == 21 || (lr && sel == 21)) { cfg.music = (cfg.music + (lr ? lr * 10 : 10) + 110) % 110; if (cfg.music > 100) cfg.music = 0; A.musicVol = cfg.music / 100.f; saveCfg(); }
        if (g_act == 22) { cfg.fullscreen ^= 1; setFullscreen(cfg.fullscreen != 0); saveCfg(); }
        if (g_act == 23) { cfg.half ^= 1; R.targetLines = cfg.half ? 540 : 4320; R.dirty = true; saveCfg(); }
        if (g_act == 24) { cfg.vsync ^= 1; R.vsync = cfg.vsync != 0; saveCfg(); }
        if (g_act == 99 || g_hit[VK_ESCAPE]) { g_page = 0; g_sel = 0; }
    }
    U.textf(W - k * 6, H - k * 12, C(1, 1, 1, .4f), k * .75f, 2, "F11 FULLSCREEN");
}
static void drawFakeTitle(float W, float H) {
    // exactly the happy title from the first time you played... at first
    float k = us(); g_mi.clear(); float t = g_bt;
    U.rectG(0, 0, W, H * .45f, C(0, 0, 0, .25f), C(0, 0, 0, 0));
    float lk = k * 4.2f; float bob = t < 3 ? sinf(g_t * 2) * k : 0; U.t = g_t;
    U.textf(W / 2 + lk * .5f, H * .1f + bob + lk * .5f, C(.5f, .1f, .2f, .6f), lk, 1, "COOKING");
    U.textf(W / 2, H * .1f + bob, C(1, .98f, .94f), lk, 1, "COOKING");
    U.drip = clampf((t - 5) * .3f, 0, 1); U.textf(W / 2, H * .1f + lk * 9 + bob, lerpc(C(.98f, .42f, .55f), C(.85f, .1f, .1f), clampf(t - 3, 0, 1)), lk * 1.35f, 1, "HANMA"); U.drip = 0;
    std::string sub = "Let's cook with Hanma!"; if (t > 3.5f) { sub.clear(); int n = 1 + (int)((t - 3.5f) * 1.5f); for (int i = 0; i < tmin(n, 3); i++) sub += i ? " Let's cook with Hanma!" : "Let's cook with Hanma!"; }
    U.textf(W / 2, H * .1f + lk * 21, C(1, .95f, .85f), k, 1, "%s", sub.c_str());
    static const char* REAL[4] = { "START COOKING", "CHOOSE A MEAL", "SETTINGS", "QUIT" };
    for (int i = 0; i < 4; i++) g_mi.push_back({ 1 + i, t > 3.0f + i * .45f ? "STAY" : REAL[i] });
    menuList(W / 2, H * .62f, k * 15, k * 1.2f, t > 3);
    if (g_act >= 1) g_fakeAct = true;
    U.textf(W - k * 6, H - k * 12, C(1, 1, 1, .4f), k * .75f, 2, t > 6 ? "THERE IS NO QUIT" : "F11 FULLSCREEN");
}
static void pauseMenu(float W, float H) {
    float k = us(); U.rect(0, 0, W, H, C(0, 0, 0, .6f)); g_mi.clear(); U.textf(W / 2, H * .3f, CREAM, k * 2, 1, "PAUSED");
    bool trapped = g_meal == 4 && g_leaveTries == 0;
    g_mi.push_back({ 1, "KEEP COOKING" }); g_mi.push_back({ 2, "RESTART MEAL" }); g_mi.push_back({ 3, trapped ? "LEAVE" : "QUIT TO TITLE" }); menuList(W / 2, H * .45f, k * 15, k, g_meal >= 3);
    // on the last meal she won't let you go. The first time.
    if (g_act == 3 && trapped) { g_leaveTries++; g_paused = false; remark("Sit. DOWN.", 3); A.play(S_STING, .8f); A.play(S_SLAM, .7f); g_glitch = 1; g_shake = .025f; g_flash = .5f; g_flashCol = V(.4f, 0, 0); return; }
    if (g_act == 1 || g_hit[VK_ESCAPE]) g_paused = false; if (g_act == 2) startMeal(g_meal); if (g_act == 3) { g_paused = false; g_state = ST_TITLE; g_page = 0; g_sel = 0; clearTable(); g_bits.clear(); g_splats.clear(); g_bi = -1; setMealLook(0); g_eyes = (SV.endA || SV.endB) ? 1 : 0; g_camId = CAM_TITLE; }
}

// ------------------------------------------------------------------ the bot: plays the real game through the same pointer
static float g_botT = 0; static int g_botStage = 0;
static void botInput(float dt) {
    P.pressed = P.released = false; g_botT += dt;
    if (g_state == ST_TITLE) return;
    if (g_bi < 0 || g_bi >= (int)g_beats.size()) return; Beat& b = g_beats[g_bi];
    auto aim = [&](vec3 w) { float sx, sy; if (project(w, sx, sy)) { P.x = damp(P.x, sx, 25, dt); P.y = damp(P.y, sy, 25, dt); } };
    auto at = [&](vec3 w) { float sx, sy; if (!project(w, sx, sy)) return false; return fabsf(P.x - sx) < 2 && fabsf(P.y - sy) < 2; };
    switch (b.k) {
    case B_CHOP: if (CG.active) { int best = -1; for (size_t i = 0; i < CG.lines.size(); i++) if (!CG.done[i]) { best = (int)i; break; }
        if (best >= 0) { vec3 w = V(CG.lines[best], BOARD_TOP + .03f, CG.lineZ); aim(w); if (at(w) && fabsf(g_knife.x - CG.lines[best]) < .002f && g_knifeDrop <= 0 && g_botT > .25f && g_jitter == 0) { P.pressed = true; g_botT = 0; }
            if (g_jitter > 0 && g_knifeDrop <= 0 && g_botT > .5f && fabsf(g_knife.x - CG.lines[best]) < .01f) { P.pressed = true; g_botT = 0; } } } break;
    case B_STIR: { vec3 c = SG.where == 0 ? POT_C : BOWL_C; float sx, sy; project(c + V(0, .08f, 0), sx, sy); float a = g_t * 8; P.x = sx + cosf(a) * R.H * .15f; P.y = sy + sinf(a) * R.H * .15f; P.down = true; break; }
    case B_CRACK: if (EG.animT < 0 && fabsf(sinf(EG.needle)) < .1f) P.pressed = true; break;
    case B_FLIP: if (g_flipT < 0 && g_panCook[g_panSide] > .6f) P.pressed = true; break;
    case B_SEASON: { float sx, sy; project(SN.c + V(0, .18f, 0), sx, sy); float a = g_t * 2.3f; P.x = sx + sinf(g_t * 30) * R.H * .08f + cosf(a) * R.H * .05f; P.y = sy + sinf(a) * R.H * .04f; break; }
    case B_DRAG: { int idx = -1; for (size_t i = 0; i < g_bits.size(); i++) if (!g_bits[i].inPot) { idx = (int)i; break; }
        if (g_heldBit < 0 && idx >= 0) { vec3 c = (g_bits[idx].a + g_bits[idx].b) * .5f; aim(c); P.down = false; if (at(c)) { P.pressed = true; P.down = true; } }
        else if (g_heldBit >= 0) { P.down = true; aim(POT_C + V(0, .12f, 0)); vec3 c = (g_bits[g_heldBit].a + g_bits[g_heldBit].b) * .5f; if (fabsf(c.x - POT_C.x) < .03f && fabsf(c.z - POT_C.z) < .03f) { P.down = false; P.released = true; } } break; }
    case B_QTE: { int best = -1; for (size_t i = 0; i < QG.lines.size(); i++) if (!QG.done[i]) { best = (int)i; break; }
        if (best >= 0 && g_botStage == 0) { vec3 w = V(QG.lines[best], BOARD_TOP + .03f, g_hHand.palm.z); aim(w); if (at(w) && fabsf(g_knife.x - QG.lines[best]) < .002f && g_knifeDrop <= 0 && g_botT > .3f) { P.pressed = true; g_botT = 0; } } break; }
    default: P.down = false; break;
    }
}

// ------------------------------------------------------------------ the frame
static void frame(float dtReal, bool render) {
    g_t += dtReal; float dt = dtReal * g_slow; g_dt = dt; for (int i = 0; i < S_COUNT; i++) g_sndT[i] = tmax(0.0f, g_sndT[i] - dtReal);
    F.clear(); U.v = &F.ui; U.W = (float)R.W; U.H = (float)R.H; U.drip = 0; U.t = g_t; float W = (float)R.W, H = (float)R.H;
    cameraBasis();
    if (g_bot) botInput(dtReal);
    if (g_state == ST_PLAY) {
        if ((g_hit[VK_ESCAPE] || (g_lostFocus && !g_quiet)) && !g_paused) { g_paused = true; g_sel = 0; g_hit[VK_ESCAPE] = false; } g_lostFocus = false;
        if (!g_paused) storyUpdate(dt);
    }
    if (!g_paused) simulate(dt);
    setupFrame(); buildDyn();
    A.musicK = g_paused ? .4f : 1.0f;
    if (!render) return;
    if (g_state == ST_TITLE) titleScreen(W, H);
    else if (g_subFrames > 0 && !g_paused) { drawSubliminal(W, H); g_subFrames--; }
    else { drawGameUi(W, H); drawHint(W, H); drawTalk(W, H); drawCard(W, H); if (g_paused) pauseMenu(W, H); }
}

// ------------------------------------------------------------------ the build-time self test (--shots)
static std::string g_shotDir;
static void stepFrames(int n, float dt = 1 / 60.0f) { for (int i = 0; i < n; i++) { memset(g_hit, 0, sizeof g_hit); frame(dt, false); } }
static void shot(const char* name, int frames = 1) {
    for (int i = 0; i < frames; i++) { memset(g_hit, 0, sizeof g_hit); bool last = i == frames - 1; P.pressed = P.released = false; frame(1 / 60.0f, true); if (last) snprintf(R.shotPath, sizeof R.shotPath, "%s%s.png", g_shotDir.c_str(), name); R.draw(F); }
}
static void runBotGame(bool winQte) {
    // the bot plays from the title to an ending through the real game loop
    g_bot = true; startMeal(0); int frames = 0; int lastBeat = -1, lastMeal = -1; float beatT = 0;
    while (g_state == ST_PLAY && frames < 60 * 60 * 30) {
        memset(g_hit, 0, sizeof g_hit); if (g_bi != lastBeat || g_meal != lastMeal) { lastBeat = g_bi; lastMeal = g_meal; beatT = 0; } beatT += 1 / 60.0f;
        if (beatT > 90) { LOG("BOT STUCK: meal %d beat %d kind %d", g_meal + 1, g_bi, g_bi >= 0 && g_bi < (int)g_beats.size() ? (int)g_beats[g_bi].k : -1); break; }
        if (g_meal == 4 && !winQte && g_bi >= 0 && g_bi < (int)g_beats.size() && g_beats[g_bi].k == B_QTE) g_botStage = 1; else g_botStage = 0;
        frame(1 / 60.0f, false); frames++;
    }
    LOG("bot game (%s): ended in state %d after %d frames (%.0f s of play), endA %d endB %d", winQte ? "win" : "lose", g_state, frames, frames / 60.0f, SV.endA, SV.endB);
    g_bot = false;
}
// jump to a beat of a meal with the kitchen as the story would leave it there
static void jumpTo(int meal, BK kind, int nth = 0) {
    startMeal(meal); g_bot = true;
    for (int guard = 0; guard < 60 * 300; guard++) { if (g_bi >= 0 && g_bi < (int)g_beats.size() && g_beats[g_bi].k == kind) { if (nth == 0) break; nth--; while (g_bi < (int)g_beats.size() && g_beats[g_bi].k == kind && guard++ < 60 * 300) { memset(g_hit, 0, sizeof g_hit); frame(1 / 60.0f, false); } continue; }
        memset(g_hit, 0, sizeof g_hit); frame(1 / 60.0f, false); }
    g_bot = false; g_camSnap = 1;
}
static void runShots() {
    g_shotDir = std::string(g_dir) + "obj\\shots\\"; CreateDirectoryA((std::string(g_dir) + "obj").c_str(), 0); CreateDirectoryA(g_shotDir.c_str(), 0);
    R.shotK = 1;
    g_state = ST_TITLE; g_page = 0; g_camId = CAM_TITLE; g_camSnap = 1; setMealLook(0); shot("00_title", 30);
    g_page = 2; shot("01_settings", 2); g_page = 0;
    jumpTo(0, B_SAY); g_talk.shown = 1e6f; shot("10_m1_hello", 40);
    jumpTo(0, B_CHOP); g_bot = true; stepFrames(80); g_bot = false; P.x = R.W * .55f; P.y = R.H * .5f; shot("11_m1_chop", 20);
    jumpTo(0, B_CHOP, 1); g_bot = true; stepFrames(90); g_bot = false; shot("12_m1_tomato", 5);
    jumpTo(0, B_STIR); g_bot = true; stepFrames(40); shot("13_m1_toss", 2); g_bot = false;
    jumpTo(0, B_SEASON); g_bot = true; stepFrames(80); shot("14_m1_dressing", 2); g_bot = false;
    jumpTo(0, B_GRADE); shot("15_m1_grade", 60);
    jumpTo(0, B_SAY, 1); g_camId = CAM_WALL; g_camSnap = 1; g_talkOn = false; shot("16_m1_wall", 30);
    jumpTo(1, B_CARD); shot("20_m2_card", 60);
    jumpTo(1, B_CRACK); g_bot = true; stepFrames(150); shot("21_m2_crack", 2); g_bot = false;
    jumpTo(1, B_STIR); g_bot = true; stepFrames(60); shot("22_m2_whisk", 2); g_bot = false;
    jumpTo(1, B_FLIP); stepFrames(150); shot("23_m2_flip", 2);
    jumpTo(1, B_SEASON); g_bot = true; stepFrames(100); shot("24_m2_syrup", 2); g_bot = false;
    jumpTo(2, B_CHOP); g_bot = true; stepFrames(200); g_bot = false; shot("30_m3_carrot", 30);
    jumpTo(2, B_ACCIDENT); stepFrames(40); shot("31_m3_accident", 2); stepFrames(100); shot("32_m3_after", 2);
    jumpTo(2, B_SAY, 2); stepFrames(100); shot("33_m3_hanma", 2);
    jumpTo(2, B_DRAG); stepFrames(60); shot("34_m3_drag", 2);
    jumpTo(2, B_STIR); g_bot = true; stepFrames(120); shot("35_m3_stir", 2); g_bot = false;
    jumpTo(2, B_GRADE); shot("36_m3_grade", 80);
    jumpTo(2, B_STIR); g_subT = 99; stepFrames(60 * 14); g_subFrames = 0; shot("37_m3_loom_pot", 2);
    jumpTo(3, B_CARD); shot("40_m4_card", 60);
    jumpTo(3, B_FLIP); stepFrames(200); shot("41_m4_sausages", 2);
    jumpTo(3, B_CHOP); stepFrames(60); g_flick = 1; shot("42_m4_onion", 2);
    jumpTo(3, B_SAY, 0); g_talk.shown = 1e6f; shot("43_m4_wide", 30);
    jumpTo(3, B_CHOP); stepFrames(60 * 13); g_subT = 99; g_subFrames = 0; shot("44_m4_loom", 2); LOG("loom %.2f neck %.2f", g_loom, g_neck);
    jumpTo(3, B_SAY, 0); g_camId = CAM_WIDE; g_camSnap = 1; stepFrames(30); g_figure = 3; g_lightning = 1; shot("45_m4_window", 1);
    g_figure = 1; g_lightning = 1; shot("45b_m4_window_far", 1);
    g_subFrames = 3; g_subWord = 3; shot("46_m4_flash", 1);
    auto seek = [](int meal, const char* start) { startMeal(meal); for (size_t i = 0; i < g_beats.size(); i++) if (g_beats[i].text.rfind(start, 0) == 0) { g_bi = (int)i; g_beatInit = false; if (g_beats[i].cam >= 0) g_camId = g_beats[i].cam; break; }
        setMealLook(meal); g_fingersLost = true; g_camSnap = 1; g_subT = 99; g_subFrames = 0; };
    seek(3, "STOP LOOKING"); g_hanmaWide = 1; g_hanmaOpen = 1; stepFrames(40); g_subFrames = 0; shot("47_m4_door", 2);
    jumpTo(4, B_FAKE); g_subT = 99; stepFrames(60 * 5); g_subFrames = 0; shot("48_m5_fake", 2);
    seek(4, "Look. All"); stepFrames(150); g_subFrames = 0; shot("49_m5_wall", 2);
    jumpTo(4, B_SAY, 1); g_subT = 99; stepFrames(150); g_subFrames = 0; shot("50_m5_hanma", 2);
    jumpTo(4, B_QTE); g_subT = 99; stepFrames(120); shot("51_m5_qte", 2);
    g_subFrames = 3; g_subWord = 0; shot("51b_m5_flash", 1);
    g_bot = true; g_botStage = 0; stepFrames(200); g_bot = false; shot("52_m5_chopped", 2);
    jumpTo(4, B_QTE); { std::vector<Beat> keep; } QG.raise = .999f; stepFrames(2); g_bot = true; g_botStage = 1; for (int i = 0; i < 60 * 30 && !(g_bi < (int)g_beats.size() && g_beats[g_bi].k == B_END); i++) { if (g_bi < (int)g_beats.size() && g_beats[g_bi].k == B_QTE) g_botStage = 1; frame(1 / 60.0f, false); } g_bot = false; g_botStage = 0; shot("53_endB_card", 60);
    jumpTo(4, B_QTE); g_bot = true; for (int i = 0; i < 60 * 30 && !(g_bi < (int)g_beats.size() && g_beats[g_bi].k == B_END); i++) frame(1 / 60.0f, false); g_bot = false; shot("54_endA_card", 280);
    LOG("shots done");
}
static void runTests() {
    // the whole game, both endings, through the real loop
    SV.unlocked = 1; SV.endA = SV.endB = 0;
    runBotGame(true); runBotGame(false);
    // the accident always happens, even to a player who never clicks
    startMeal(2); g_bot = true; for (int i = 0; i < 60 * 60 && !(g_bi < (int)g_beats.size() && g_beats[g_bi].k == B_CHOP && CG.phase == 1); i++) frame(1 / 60.0f, false); g_bot = false;
    int f = 0; for (; f < 60 * 12 && g_bits.empty(); f++) { P.pressed = false; frame(1 / 60.0f, false); }
    LOG("hesitating player: fingers lost after %.1f s (%d pieces)", f / 60.0f, (int)g_bits.size());
    // fonts: every glyph has ink
    int empty = 0; for (const BKGlyph& g : BUTTERKNIFE) { int c = (u8)g.c - 32; bool ink = false; for (int r = 0; r < 9; r++) for (int x = 0; x < 8; x++) if (g_bk.cell[c][r][x] != '.') ink = true; if (!ink) { empty++; LOG("glyph '%c' is empty", g.c); } }
    LOG("font: %d glyphs, %d empty", (int)(sizeof BUTTERKNIFE / sizeof BUTTERKNIFE[0]), empty);
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    GetModuleFileNameA(0, g_dir, MAX_PATH); { char* s = strrchr(g_dir, '\\'); if (s) s[1] = 0; }
    bool shots = strstr(cmd, "--shots") != 0; bool windowed = strstr(cmd, "--windowed") != 0 || shots;
    chooseDataDir(); char lp[MAX_PATH]; if (shots) { CreateDirectoryA((std::string(g_dir) + "obj").c_str(), 0); snprintf(lp, MAX_PATH, "%sobj\\test_log.txt", g_dir); } else snprintf(lp, MAX_PATH, "%shanma.log", g_data); g_log = fopen(lp, "w"); g_quiet = shots;
    loadCfg(); if (!shots) loadSave(); int keepFs = cfg.fullscreen; if (windowed) cfg.fullscreen = 0;
    { HMODULE u32 = GetModuleHandleA("user32.dll"); typedef BOOL(WINAPI * DpiFn)(); DpiFn f = u32 ? (DpiFn)GetProcAddress(u32, "SetProcessDPIAware") : 0; if (f) f(); }
    WNDCLASSA wc = {}; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.lpszClassName = "cookinghanma"; wc.hIcon = LoadIcon(0, IDI_APPLICATION); RegisterClassA(&wc);
    RECT rc = { 0, 0, 1280, 720 }; AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);
    g_wnd = CreateWindowA("cookinghanma", "COOKING HANMA", WS_OVERLAPPEDWINDOW, 80, 80, rc.right - rc.left, rc.bottom - rc.top, 0, 0, hi, 0);
    ShowWindow(g_wnd, shots ? SW_SHOWNOACTIVATE : SW_SHOW);
    if (cfg.fullscreen) setFullscreen(true);
    timeBeginPeriod(1); loadFont();
    std::vector<Vtx> world; buildKitchen(world);
    R.init(g_wnd, hi, cfg.vsync != 0, cfg.half ? 540 : 4320); R.setWorld(world); LOG("kitchen: %d triangles", (int)world.size() / 3);
    { MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageA(&m); } }
    resetHand(); setMealLook(0); g_state = ST_TITLE; g_camId = CAM_TITLE; g_camSnap = 1;
    if (shots) { A.ok = false; A.volume = 0; A.musicVol = 0; runTests(); runShots(); R.shutdown(); if (g_log) fclose(g_log); return 0; }
    A.init(cfg.volume / 100.0f, cfg.music / 100.0f); A.song = 0; A.humK = 1;
    if (SV.endA || SV.endB) g_eyes = 1;
    LARGE_INTEGER fq, last; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&last);
    bool prevDown = false;
    while (!g_quit) {
        memset(g_hit, 0, sizeof g_hit); g_mbHit = g_mbUp = false; g_mbR = false;
        MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageA(&m); } if (g_quit) break;
        LARGE_INTEGER now; QueryPerformanceCounter(&now); float dt = (float)((now.QuadPart - last.QuadPart) / (double)fq.QuadPart); last = now; dt = clampf(dt, 0.0001f, 0.05f);
        if (g_hit[VK_F11]) { cfg.fullscreen ^= 1; setFullscreen(cfg.fullscreen != 0); saveCfg(); }
        float sc = (float)tmax(1, R.scale); P.x = g_cursor.x / sc; P.y = g_cursor.y / sc; P.down = g_mb; P.pressed = g_mbHit || (g_mb && !prevDown); P.released = g_mbUp || (!g_mb && prevDown); prevDown = g_mb;
        if (g_hit[VK_SPACE] && g_state == ST_PLAY && !g_paused) P.pressed = true;
        frame(dt, true);
        if (g_hit[VK_F12]) { SYSTEMTIME st; GetLocalTime(&st); snprintf(R.shotPath, sizeof R.shotPath, "%shanma_%02d%02d%02d.png", g_data, st.wHour, st.wMinute, st.wSecond); }
        if (g_resized) { g_resized = false; R.dirty = true; }
        R.draw(F);
        if (!g_focus) Sleep(10);
    }
    if (windowed && !g_fsTouched) cfg.fullscreen = keepFs; saveCfg(); A.shutdown(); R.shutdown(); timeEndPeriod(1); if (g_log) fclose(g_log); return 0;
}
