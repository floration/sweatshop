// input.h - every input device as one table of inputs, and every control as an action bound to inputs (goochie:
// "make everything an action internally and bind keys to actions so i can use any input device").
//
// INPUTS (one id each):
//   0..255           keyboard keys by Windows virtual-key code; the mouse buttons live in their VK slots too
//                    (VK_LBUTTON 1 = MOUSE 1, VK_RBUTTON 2 = MOUSE 2, VK_MBUTTON 4 = MOUSE 3, VK_XBUTTON1/2 = MOUSE 4/5)
//   IN_WHEEL_UP/DOWN the mouse wheel (a "press" for the frame it turns)
//   IN_PAD0 + n      an XInput gamepad (xinput1_4.dll / 1_3 / 9_1_0 loaded at runtime, the first pad connected):
//                    14 buttons, the two triggers and the 8 stick directions. Triggers and stick directions are
//                    analog (0..1 past a dead zone) and count as pressed past half way.
// ACTIONS: each has two binding slots. actVal() is the strongest of its inputs (0..1, so a stick moves you
// partly), actDown() is that past half, actHit() is "one of its inputs was pressed this frame".
// Bindings are saved in duel.cfg as "bind_<action> <input>,<input>" (-1 = empty) and edited in the HOTKEYS page.
#pragma once

static bool gKeys[256], gKeyHit[256];
static int gWheel = 0;

enum { IN_WHEEL_UP = 256, IN_WHEEL_DOWN, IN_PAD0, IN_NPAD = 24, IN_N = IN_PAD0 + IN_NPAD };
enum {
  PAD_A, PAD_B, PAD_X, PAD_Y, PAD_LB, PAD_RB, PAD_BACK, PAD_START, PAD_LS, PAD_RS,
  PAD_DUP, PAD_DDOWN, PAD_DLEFT, PAD_DRIGHT, PAD_LT, PAD_RT,
  PAD_LS_UP, PAD_LS_DOWN, PAD_LS_LEFT, PAD_LS_RIGHT, PAD_RS_UP, PAD_RS_DOWN, PAD_RS_LEFT, PAD_RS_RIGHT
};
static const char* PAD_NAMES[IN_NPAD] = {
  "PAD A", "PAD B", "PAD X", "PAD Y", "PAD LB", "PAD RB", "PAD BACK", "PAD START", "PAD L-STICK CLICK", "PAD R-STICK CLICK",
  "PAD UP", "PAD DOWN", "PAD LEFT", "PAD RIGHT", "PAD LT", "PAD RT",
  "L-STICK UP", "L-STICK DOWN", "L-STICK LEFT", "L-STICK RIGHT", "R-STICK UP", "R-STICK DOWN", "R-STICK LEFT", "R-STICK RIGHT"};

// ---- gamepad (XInput, loaded at runtime; its structs declared here so no SDK header is needed)
struct XPad { WORD buttons; BYTE lt, rt; SHORT lx, ly, rx, ry; };
struct XPadState { DWORD packet; XPad pad; };
typedef DWORD(WINAPI* XInputGetStateFn)(DWORD, XPadState*);
static XInputGetStateFn gXGet = nullptr;
static float gPadVal[IN_NPAD];
static bool gPadHit[IN_NPAD];
static int gPadIdx = -1;      // the pad in use (-1: none found yet)
static double gPadScanT = -10;  // when no pad is connected, look again once a second (the call is slow then)
static bool gPadEver = false;   // a pad has been seen this run
static void padInit() {
  const char* dlls[] = {"xinput1_4.dll", "xinput1_3.dll", "xinput9_1_0.dll"};
  for (const char* d : dlls) {
    HMODULE m = LoadLibraryA(d);
    if (m) { gXGet = (XInputGetStateFn)(void*)GetProcAddress(m, "XInputGetState"); if (gXGet) return; }
  }
}
static float stickAxis(int v, int dead) {
  float a = (float)(v < 0 ? -v : v);
  if (a <= dead) return 0;
  return minf(1.0f, (a - dead) / (32767.0f - dead));
}
static void padPoll(double now) {
  float nv[IN_NPAD] = {};
  XPadState st;
  bool got = false;
  if (gXGet) {
    if (gPadIdx >= 0 && gXGet((DWORD)gPadIdx, &st) == 0) got = true;
    else if (now - gPadScanT > 1.0) {
      gPadScanT = now;
      gPadIdx = -1;
      for (int i = 0; i < 4 && !got; i++) if (gXGet((DWORD)i, &st) == 0) { gPadIdx = i; got = true; gPadEver = true; }
    }
  }
  if (got) {
    static const WORD BITS[14] = {0x1000, 0x2000, 0x4000, 0x8000, 0x0100, 0x0200, 0x0020, 0x0010, 0x0040, 0x0080,
                                  0x0001, 0x0002, 0x0004, 0x0008};
    for (int b = 0; b < 14; b++) nv[b] = (st.pad.buttons & BITS[b]) ? 1.0f : 0.0f;
    nv[PAD_LT] = st.pad.lt > 30 ? (st.pad.lt - 30) / 225.0f : 0;
    nv[PAD_RT] = st.pad.rt > 30 ? (st.pad.rt - 30) / 225.0f : 0;
    const int DL = 7849, DR = 8689;  // XInput's recommended stick dead zones
    float lx = stickAxis(st.pad.lx, DL), ly = stickAxis(st.pad.ly, DL), rx = stickAxis(st.pad.rx, DR), ry = stickAxis(st.pad.ry, DR);
    nv[st.pad.ly > 0 ? PAD_LS_UP : PAD_LS_DOWN] = ly;
    nv[st.pad.lx > 0 ? PAD_LS_RIGHT : PAD_LS_LEFT] = lx;
    nv[st.pad.ry > 0 ? PAD_RS_UP : PAD_RS_DOWN] = ry;
    nv[st.pad.rx > 0 ? PAD_RS_RIGHT : PAD_RS_LEFT] = rx;
  }
  for (int k = 0; k < IN_NPAD; k++) {
    gPadHit[k] = nv[k] >= 0.5f && gPadVal[k] < 0.5f;
    gPadVal[k] = nv[k];
  }
}

static bool gInMute = false;  // the console is open: no bound input does anything (it reads gKeyHit / typing itself)
static float inVal(int id) {
  if (id < 0 || gInMute) return 0;
  if (id < 256) return gKeys[id] ? 1.0f : 0.0f;
  if (id == IN_WHEEL_UP) return gWheel > 0 ? 1.0f : 0.0f;
  if (id == IN_WHEEL_DOWN) return gWheel < 0 ? 1.0f : 0.0f;
  if (id < IN_N) return gPadVal[id - IN_PAD0];
  return 0;
}
static bool inHit(int id) {
  if (id < 0 || gInMute) return false;
  if (id < 256) return gKeyHit[id];
  if (id == IN_WHEEL_UP) return gWheel > 0;
  if (id == IN_WHEEL_DOWN) return gWheel < 0;
  if (id < IN_N) return gPadHit[id - IN_PAD0];
  return false;
}
static void inName(int id, char* out, size_t n) {
  if (id < 0) { snprintf(out, n, "-"); return; }
  if (id >= IN_PAD0) { snprintf(out, n, "%s", PAD_NAMES[id - IN_PAD0]); return; }
  if (id == IN_WHEEL_UP) { snprintf(out, n, "WHEEL UP"); return; }
  if (id == IN_WHEEL_DOWN) { snprintf(out, n, "WHEEL DOWN"); return; }
  if ((id >= 'A' && id <= 'Z') || (id >= '0' && id <= '9')) { snprintf(out, n, "%c", (char)id); return; }
  if (id >= VK_F1 && id <= VK_F24) { snprintf(out, n, "F%d", id - VK_F1 + 1); return; }
  if (id >= VK_NUMPAD0 && id <= VK_NUMPAD9) { snprintf(out, n, "NUMPAD %d", id - VK_NUMPAD0); return; }
  switch (id) {
    case VK_LBUTTON: snprintf(out, n, "MOUSE 1"); return;
    case VK_RBUTTON: snprintf(out, n, "MOUSE 2"); return;
    case VK_MBUTTON: snprintf(out, n, "MOUSE 3"); return;
    case VK_XBUTTON1: snprintf(out, n, "MOUSE 4"); return;
    case VK_XBUTTON2: snprintf(out, n, "MOUSE 5"); return;
    case VK_SPACE: snprintf(out, n, "SPACE"); return;
    case VK_SHIFT: snprintf(out, n, "SHIFT"); return;
    case VK_CONTROL: snprintf(out, n, "CTRL"); return;
    case VK_MENU: snprintf(out, n, "ALT"); return;
    case VK_TAB: snprintf(out, n, "TAB"); return;
    case VK_RETURN: snprintf(out, n, "ENTER"); return;
    case VK_ESCAPE: snprintf(out, n, "ESC"); return;
    case VK_BACK: snprintf(out, n, "BACKSPACE"); return;
    case VK_CAPITAL: snprintf(out, n, "CAPS LOCK"); return;
    case VK_UP: snprintf(out, n, "UP"); return;
    case VK_DOWN: snprintf(out, n, "DOWN"); return;
    case VK_LEFT: snprintf(out, n, "LEFT"); return;
    case VK_RIGHT: snprintf(out, n, "RIGHT"); return;
    case VK_INSERT: snprintf(out, n, "INSERT"); return;
    case VK_DELETE: snprintf(out, n, "DELETE"); return;
    case VK_HOME: snprintf(out, n, "HOME"); return;
    case VK_END: snprintf(out, n, "END"); return;
    case VK_PRIOR: snprintf(out, n, "PAGE UP"); return;
    case VK_NEXT: snprintf(out, n, "PAGE DOWN"); return;
  }
  char b[64] = {};
  UINT sc = MapVirtualKeyA((UINT)id, 0);  // MAPVK_VK_TO_VSC
  if (sc && GetKeyNameTextA((LONG)(sc << 16), b, sizeof b) > 0) {
    for (char* c = b; *c; c++) if (*c >= 'a' && *c <= 'z') *c -= 32;
    snprintf(out, n, "%s", b);
  } else snprintf(out, n, "KEY %d", id);
}

// ---- actions
enum {
  A_FWD, A_BACK, A_LEFT, A_RIGHT, A_JUMP, A_ATTACK1, A_ATTACK2, A_DASH,
  A_W1, A_W2, A_W3, A_W4, A_W5, A_W6, A_WLAST, A_WNEXT, A_WPREV, A_SCORES,
  A_LOOK_UP, A_LOOK_DOWN, A_LOOK_LEFT, A_LOOK_RIGHT,
  A_MENU, A_DEBUG, A_WEAPONS, A_PLAYER, A_SKELETON, A_RESET, A_PHYSICS, A_FULLSCREEN, A_N
};
struct ActDef { const char* key; const char* label; int def[2]; };
static const ActDef ACT[A_N] = {
  // goochie: the secondary slots start empty (no gamepad defaults); anything can still be bound there
  {"fwd", "FORWARD", {'W', -1}},
  {"back", "BACK", {'S', -1}},
  {"left", "STRAFE LEFT", {'A', -1}},
  {"right", "STRAFE RIGHT", {'D', -1}},
  {"jump", "JUMP", {VK_SPACE, -1}},
  {"attack1", "FIRE", {VK_LBUTTON, -1}},
  {"attack2", "ALT FIRE", {VK_SHIFT, -1}},
  {"dash", "DASH / WALLJUMP", {VK_RBUTTON, -1}},
  {"w1", "SHAFT", {'1', -1}},
  {"w2", "RAIL", {'2', -1}},
  {"w3", "ROCKET", {'3', -1}},
  {"w4", "PLASMA", {'4', -1}},
  {"w5", "SHOTGUN", {'5', -1}},
  {"w6", "PISTOL", {'6', -1}},
  {"wlast", "LAST WEAPON", {'Q', -1}},
  {"wnext", "NEXT WEAPON", {IN_WHEEL_DOWN, -1}},
  {"wprev", "PREVIOUS WEAPON", {IN_WHEEL_UP, -1}},
  {"scores", "SCORES", {VK_TAB, -1}},
  {"lookup", "LOOK UP", {-1, -1}},  // (stick look: no longer listed in the hotkeys page, unbound)
  {"lookdown", "LOOK DOWN", {-1, -1}},
  {"lookleft", "LOOK LEFT", {-1, -1}},
  {"lookright", "LOOK RIGHT", {-1, -1}},
  {"menu", "MENU", {VK_ESCAPE, -1}},
  {"debug", "DEBUG PANEL", {VK_F1, -1}},
  {"weapons", "WEAPON TUNING", {VK_F2, -1}},
  {"player", "PLAYER PANEL", {VK_F3, -1}},
  {"skeleton", "SKELETON PANEL", {VK_F4, -1}},
  {"reset2", "RESET MATCH", {VK_F5, -1}},  // (was F3, now the player panel; renamed so an old saved F3 is dropped)
  {"physics2", "SWITCH PHYSICS", {VK_F6, -1}},  // (was F4, now the skeleton panel; renamed likewise)
  {"fullscreen", "FULLSCREEN", {VK_F11, -1}},
};
static int gBind[A_N][2];
static bool gBindInit = [] { for (int a = 0; a < A_N; a++) { gBind[a][0] = ACT[a].def[0]; gBind[a][1] = ACT[a].def[1]; } return true; }();
static void bindDefaults() { for (int a = 0; a < A_N; a++) { gBind[a][0] = ACT[a].def[0]; gBind[a][1] = ACT[a].def[1]; } }
static float actVal(int a) { return maxf(inVal(gBind[a][0]), inVal(gBind[a][1])); }
static bool actDown(int a) { return actVal(a) >= 0.5f; }
static bool actHit(int a) { return inHit(gBind[a][0]) || inHit(gBind[a][1]); }
// gamepad menu navigation: the d-pad / left stick act as the arrow keys, A as Enter and B as Escape (only while a
// menu or panel is up, and not while a binding is being captured)
static void padToUiKeys() {
  const int map[][2] = {{PAD_DUP, VK_UP}, {PAD_DDOWN, VK_DOWN}, {PAD_DLEFT, VK_LEFT}, {PAD_DRIGHT, VK_RIGHT},
                        {PAD_LS_UP, VK_UP}, {PAD_LS_DOWN, VK_DOWN}, {PAD_LS_LEFT, VK_LEFT}, {PAD_LS_RIGHT, VK_RIGHT},
                        {PAD_A, VK_RETURN}, {PAD_B, VK_ESCAPE}};
  for (auto& m : map) if (gPadHit[m[0]]) gKeyHit[m[1]] = true;
}
