// DUEL: a 1v1 arena shooter in the Quake 3 mould. Three weapons, two attacks each (mouse 1 / mouse 2) that share
// the weapon's ammo and refire: laser / rail, rocket / grenade, plasma / shotgun. Practice against a bot in a test
// room, or host / join over UDP.
#include "base.h"
#include "font.h"
#include "eye.h"
#include "vk.h"
#include "model.h"
#include "audio.h"
#include "world.h"
#include "map.h"
#include "game.h"
#include "icons.h"
#include "skel.h"
#include "net.h"
#include "selftest.h"

// ---- settings -----------------------------------------------------------------------------------------------------
static float gSens = 3.0f, gFov = 110;
static int gVol = 70;
static char gIP[64] = "127.0.0.1";
static bool gFullscreen = false;
static bool gCgaz = true;
static bool gDbgHitbox = false;  // F1 debug menu: draw player hitboxes as wireframe
static bool gDbgOpen = false;
static bool gShowSpeed = false, gShowFps = false;  // F1 HUD: your speed under the crosshair, frames per second top right
// OPTIONS > CROSSHAIR (goochie: composable): up to XH_LAYERS shapes stacked at the screen's centre, each with its own
// shape, size, thickness, gap, colour and opacity, plus one black outline switch for all of them. Sizes are screen
// pixels at 720p (scaled with the window height). Saved as xh_out and xh_<layer>_<knob>.
enum { XK_SHAPE, XK_SIZE, XK_THICK, XK_GAP, XK_COL, XK_ALPHA, XK_N };
enum { XS_NONE, XS_DOT, XS_CROSS, XS_X, XS_T, XS_HLINES, XS_VLINES, XS_CHEVRON, XS_BOX, XS_FBOX, XS_CIRCLE, XS_DISC, XS_N };
static const char* XS_NAME[XS_N] = {"NONE", "DOT", "CROSS", "X", "T", "H. LINES", "V. LINES", "CHEVRON", "BOX",
                                    "FILLED BOX", "CIRCLE", "DISC"};
static const char* XK_NAME[XK_N] = {"SHAPE", "SIZE", "THICKNESS", "GAP", "COLOR", "OPACITY %"};
static const int XK_MIN[XK_N] = {0, 0, 1, 0, 0, 0}, XK_MAX[XK_N] = {XS_N - 1, 60, 12, 40, 10, 100}, XK_STEP[XK_N] = {1, 1, 1, 1, 1, 5};
static const char* XC_NAME[11] = {"WHITE", "BLACK", "RED", "ORANGE", "YELLOW", "GREEN", "CYAN", "BLUE", "PURPLE", "PINK", "WEAPON"};
static const int XH_LAYERS = 3;
// the default is the old crosshair: a white cross (10 px arms, 6 px gap, 1 px thick) with a 1 px dot, outlined
static const int XH_DEF[XH_LAYERS][XK_N] = {{XS_CROSS, 10, 1, 6, 0, 95}, {XS_DOT, 1, 1, 0, 0, 95}, {XS_NONE, 8, 1, 0, 0, 100}};
static int gXh[XH_LAYERS][XK_N];
// the black edge round the whole crosshair: off, an outline all round, or a shadow down-right (goochie); its
// thickness is 1 or 2 real screen pixels (not scaled with the window)
enum { XE_OFF, XE_OUTLINE, XE_SHADOW, XE_N };
static const char* XE_NAME[XE_N] = {"OFF", "OUTLINE", "SHADOW"};
static int gXhEdge = XE_OUTLINE;
static int gXhOutW = 1;
static void xhDefaults() { memcpy(gXh, XH_DEF, sizeof gXh); gXhEdge = XE_OUTLINE; gXhOutW = 1; }
static bool gXhInit = (xhDefaults(), true);
static int gXhEdit = 0;  // the layer OPTIONS > CROSSHAIR is editing
static void xhColour(int L, bool hit, float* c) {
  static const float T[10][3] = {{1, 1, 1}, {UI_INK, UI_INK, UI_INK}, {1, 0.15f, 0.15f}, {1, 0.55f, 0.1f}, {1, 0.95f, 0.2f},
                                 {0.25f, 1, 0.3f}, {0.2f, 0.95f, 1}, {0.25f, 0.45f, 1}, {0.65f, 0.3f, 1}, {1, 0.4f, 0.8f}};
  int k = gXh[L][XK_COL];
  const float* s = k < 10 ? T[k] : WD[std::max(0, std::min(NW - 1, P[0].weapon))].col;
  c[0] = s[0]; c[1] = s[1]; c[2] = s[2]; c[3] = gXh[L][XK_ALPHA] / 100.0f;
  if (hit && k != 1) { c[0] = 1; c[1] = 0.2f; c[2] = 0.2f; }  // (the hit flash, as before; a black layer stays black)
}
// goochie: the outline is exactly as thick everywhere, whatever the settings. So the crosshair is built as a pixel
// mask instead of overlapping quads (whose outline pieces doubled up at the line ends): every layer is rasterised
// into whole screen pixels around the centre pixel, the outline is the union of all layers grown by the outline
// thickness in every direction (square, so corners stay square) minus the layers themselves, and each is then
// drawn as runs of 1 px tall rectangles. Grid cell (i, j) is the pixel at (cx - R + i, cy - R + j).
static std::vector<uint8_t> gXhMask, gXhTmp;
// Rasterise layer L into m (its bit). ow > 0 rasterises it grown by ow pixels instead, the outline's outer edge,
// each shape in its own way so the edge is ow pixels everywhere: straight pieces grow as rectangles (square
// corners); the 45-degree lines of the X and chevron grow as turned rectangles, ow lattice steps (0.71 px each)
// out to the sides and past the ends, so their outline's corners are cut at the same angle; circles grow by
// ow 4-neighbour steps (a 1 px outline stays one staircase step thick at every angle).
static void xhRaster(int L, int R, int N, float k, int ow, uint8_t* m) {
  const int* X = gXh[L];
  int S = (int)roundf(X[XK_SIZE] * k), T = std::max(1, (int)roundf(X[XK_THICK] * k)), G = (int)roundf(X[XK_GAP] * k);
  int t0 = T / 2;
  uint8_t bit = (uint8_t)(1 << L);
  auto put = [&](int x, int y) { if (x >= -R && x <= R && y >= -R && y <= R) m[(y + R) * N + (x + R)] |= bit; };
  auto box = [&](int x0, int y0, int x1, int y1) {  // inclusive, relative to the centre pixel; grown by ow
    for (int y = y0 - ow; y <= y1 + ow; y++)
      for (int x = x0 - ow; x <= x1 + ow; x++) put(x, y);
  };
  // pixels within T/2 of a line from (ox, oy) along (dx, dy) for len (square ends)
  auto seg = [&](float ox, float oy, float dx, float dy, float len) {
    if (len <= 0) return;
    float g = ow * 0.7071f;
    int ext = (int)ceilf(fabsf(ox) + fabsf(oy) + len + T + ow) + 1;
    for (int y = -ext; y <= ext; y++)
      for (int x = -ext; x <= ext; x++) {
        float px = x - ox, py = y - oy;  // (ox, oy are relative to the centre pixel too)
        float a = px * dx + py * dy, b = fabsf(px * dy - py * dx);
        if (a >= -g - 0.01f && a <= len + g + 0.01f && b <= T * 0.5f + g + 0.01f) put(x, y);
      }
  };
  switch (X[XK_SHAPE]) {
    case XS_DOT: { int s = std::max(T, S), h0 = s / 2; box(-h0, -h0, -h0 + s - 1, -h0 + s - 1); return; }
    case XS_CROSS: case XS_T: case XS_HLINES: case XS_VLINES: {
      int sh = X[XK_SHAPE];
      if (S <= 0) return;
      bool l = sh != XS_VLINES, r = sh != XS_VLINES, up = sh == XS_CROSS || sh == XS_VLINES, dn = sh != XS_HLINES;
      if (l) box(-G - S, -t0, -G - 1, -t0 + T - 1);
      if (r) box(G + 1, -t0, G + S, -t0 + T - 1);
      if (up) box(-t0, -G - S, -t0 + T - 1, -G - 1);
      if (dn) box(-t0, G + 1, -t0 + T - 1, G + S);
      return;
    }
    case XS_X:
      for (int s = 0; s < 4; s++) {
        float dx = (s & 1) ? 0.7071f : -0.7071f, dy = (s & 2) ? 0.7071f : -0.7071f;
        seg(dx * G, dy * G, dx, dy, (float)S);
      }
      return;
    case XS_CHEVRON:
      for (int s = 0; s < 2; s++) seg(0, (float)G, s ? 0.7071f : -0.7071f, 0.7071f, (float)S);
      return;
    case XS_BOX:
      if (2 * T >= 2 * S + 1) { box(-S, -S, S, S); return; }
      box(-S, -S, S, -S + T - 1); box(-S, S - T + 1, S, S); box(-S, -S, -S + T - 1, S); box(S - T + 1, -S, S, S);
      return;
    case XS_FBOX: box(-S, -S, S, S); return;
    case XS_CIRCLE: case XS_DISC: {
      float ro = S + 0.5f, ri = X[XK_SHAPE] == XS_DISC ? -1.0f : ro - T;
      for (int y = -S - 1; y <= S + 1; y++)
        for (int x = -S - 1; x <= S + 1; x++) {
          float d = sqrtf((float)(x * x + y * y));
          if (!(d <= ro && d > ri)) continue;
          for (int dy = -ow; dy <= ow; dy++)
            for (int dx = -ow + abs(dy); dx <= ow - abs(dy); dx++) put(x + dx, y + dy);
        }
      return;
    }
    default: return;
  }
}
static void xhDraw(float cx, float cy, bool hit) {
  float k = gScrH / 720.0f, c[4];
  int ow = gXhEdge != XE_OFF ? std::max(1, std::min(2, gXhOutW)) : 0;
  int R = (int)ceilf((XK_MAX[XK_SIZE] + XK_MAX[XK_GAP] + XK_MAX[XK_THICK]) * k) + ow + 2, N = 2 * R + 1;
  gXhMask.assign((size_t)N * N, 0);
  for (int L = 0; L < XH_LAYERS; L++) xhRaster(L, R, N, k, 0, gXhMask.data());
  float x0 = cx - R, y0 = cy - R;
  // runs of cells that pass test(), one row at a time
  auto runs = [&](const uint8_t* m, uint8_t want, const float* col) {
    for (int j = 0; j < N; j++)
      for (int i = 0; i < N;) {
        if (!(m[j * N + i] & want)) { i++; continue; }
        int s = i;
        while (i < N && (m[j * N + i] & want)) i++;
        uiRect(x0 + s, y0 + j, (float)(i - s), 1, col[0], col[1], col[2], col[3]);
      }
  };
  if (ow > 0) {
    // OUTLINE: every layer grown by ow (xhRaster), together, minus the layers themselves. SHADOW: the layers slid
    // 1..ow pixels down-right (a solid extrusion like the text's shadows), minus the layers.
    gXhTmp.assign((size_t)N * N, 0);
    if (gXhEdge == XE_OUTLINE) for (int L = 0; L < XH_LAYERS; L++) xhRaster(L, R, N, k, ow, gXhTmp.data());
    else
      for (int j = 0; j < N; j++)
        for (int i = 0; i < N; i++)
          if (gXhMask[j * N + i])
            for (int s = 1; s <= ow; s++) if (i + s < N && j + s < N) gXhTmp[(j + s) * N + i + s] = 1;
    std::vector<uint8_t>& grown = gXhTmp;
    for (size_t q = 0; q < grown.size(); q++) grown[q] = (grown[q] && !gXhMask[q]) ? 1 : 0;  // (only round the shapes)
    float a = 0;
    for (int L = 0; L < XH_LAYERS; L++) if (gXh[L][XK_SHAPE] != XS_NONE) { xhColour(L, hit, c); a = maxf(a, c[3]); }
    float ink[4] = {UI_INK, UI_INK, UI_INK, a};
    runs(grown.data(), 1, ink);
  }
  for (int L = 0; L < XH_LAYERS; L++) {
    if (gXh[L][XK_SHAPE] == XS_NONE) continue;
    xhColour(L, hit, c);
    runs(gXhMask.data(), (uint8_t)(1 << L), c);
  }
}
static bool gThird = false;  // F1 debug menu: third person orbit camera
// F1 debug menu: colour grading (post.frag), applied to the 3D frame only, never the HUD
struct GradeKnob { const char* key; const char* label; int mn, mx, step, def, v; };
static GradeKnob gGrade[] = {
  {"g_expo", "EXPOSURE", -100, 100, 5, 0, 0},           // +-2 stops
  {"g_contrast", "CONTRAST", 0, 200, 5, 125, 125},      // percent
  {"g_sat", "SATURATION", 0, 200, 5, 100, 100},         // percent
  {"g_temp", "TEMPERATURE", -100, 100, 5, 0, 0},        // cool .. warm
  {"g_tint", "TINT", -100, 100, 5, 0, 0},               // green .. magenta
  {"g_lift", "SHADOWS", -100, 100, 5, 0, 0},            // lift
  {"g_gamma", "MIDTONES", -100, 100, 5, 0, 0},          // gamma
  {"g_gain", "HIGHLIGHTS", -100, 100, 5, 0, 0},         // gain
  {"g_shue", "SHADOW HUE", 0, 350, 10, 0, 0},           // split-tone colours (degrees)
  {"g_hhue", "HIGHLIGHT HUE", 0, 350, 10, 0, 0},
  {"g_split", "SPLIT TONE", 0, 100, 5, 0, 0},
  {"g_vig", "VIGNETTE", 0, 100, 5, 0, 0},
  // STYLIZE (after the grade): all off by default
  {"g_poster", "POSTERIZE", 0, 32, 1, 4, 4},            // brightness bands, hue kept (0 off, 2+ = bands)
  {"g_quant", "QUANTIZE BITS", 0, 6, 1, 0, 0},          // bits per channel (0 off; 1 = 8 colours, 2 = 64 ...)
  {"g_dither", "DITHER", 0, 100, 5, 35, 35},            // ordered dither into the steps above
  {"g_dtype", "DITHER TYPE", 0, 10, 1, 2, 2},           // pattern (named in the menu, see DITHER_NAMES): Bayer 2x2
  {"g_dpix", "DITHER PIXEL", 1, 8, 1, 1, 1},            // dither block size in screen pixels
  {"g_half", "HALFTONE", 0, 100, 5, 0, 0},              // RGB dot screens at 15/75/45 degrees, mixed in
  {"g_hsize", "HALFTONE DOT", 2, 32, 1, 2, 2},          // dot cell size in pixels
  // WORLD OUTLINES (from the world's depth buffer; off by default)
  {"g_outline", "OUTLINES", 0, 100, 5, 40, 40},         // strength of the black lines
  {"g_owidth", "OUTLINE WIDTH", 1, 6, 1, 1, 1},         // pixels
  {"g_osens", "OUTLINE DETAIL", 0, 100, 5, 55, 55},     // higher catches shallower creases and smaller steps
  {"g_odist", "OUTLINE DISTANCE", 5, 80, 5, 80, 80},    // fades out by this many hundred units
  {"w_flat", "FLAT COLORS", 0, 1, 1, 1, 1},             // map drawn in the flat FLOOR / WALLS / CEILING colours
  {"w_ao2", "AMBIENT OCCLUSION", 0, 100, 5, 25, 25},    // how much the baked soft AO lightmap darkens corners
};
static const char* DITHER_NAMES[] = {"BAYER 8X8", "BAYER 4X4", "BAYER 2X2", "CLUSTER DOT", "LINES", "DIAGONAL",
                                     "CROSSHATCH", "IGN NOISE", "R2 BLUE NOISE", "WHITE NOISE", "ANIMATED NOISE"};
static const int NGRADE = (int)(sizeof gGrade / sizeof gGrade[0]);
enum { GR_EXPO, GR_CONTRAST, GR_SAT, GR_TEMP, GR_TINT, GR_LIFT, GR_GAMMA, GR_GAIN, GR_SHUE, GR_HHUE, GR_SPLIT, GR_VIG,
       GR_POSTER, GR_QUANT, GR_DITHER, GR_DTYPE, GR_DPIX, GR_HALF, GR_HSIZE, GR_OUTLINE, GR_OWIDTH, GR_OSENS, GR_ODIST,
       GR_FLAT, GR_AO };
static void hueRGB(float deg, float* o) {
  for (int i = 0; i < 3; i++) {
    float k = fmodf(deg / 60.0f + (i == 0 ? 5 : i == 1 ? 3 : 1), 6.0f);
    o[i] = 1 - maxf(0, minf(minf(k, 4 - k), 1));
  }
}
// F1 debug menu, second panel: colours as hue / saturation / brightness. Four colours, three knobs each:
// distance fog, volumetric fog, and the z-buffer view's near and far colours (depth is drawn as a blend from one
// to the other).
static GradeKnob gColK[] = {
  {"c_dfog_h", "HUE", 0, 350, 10, 220, 220}, {"c_dfog_s", "SATURATION", 0, 100, 5, 8, 8}, {"c_dfog_v", "BRIGHTNESS", 0, 100, 5, 78, 78},
  {"c_vfog_h", "HUE", 0, 350, 10, 220, 220}, {"c_vfog_s", "SATURATION", 0, 100, 5, 8, 8}, {"c_vfog_v", "BRIGHTNESS", 0, 100, 5, 78, 78},
  {"c_near_h", "HUE", 0, 350, 10, 0, 0},     {"c_near_s", "SATURATION", 0, 100, 5, 0, 0}, {"c_near_v", "BRIGHTNESS", 0, 100, 5, 0, 0},
  {"c_far_h", "HUE", 0, 350, 10, 0, 0},      {"c_far_s", "SATURATION", 0, 100, 5, 0, 0},  {"c_far_v", "BRIGHTNESS", 0, 100, 5, 100, 100},
  // the map's flat colours (FLAT COLOURS on): floors, walls (and slopes), ceilings
  {"c_floor_h", "HUE", 0, 350, 10, 20, 20},  {"c_floor_s", "SATURATION", 0, 100, 5, 0, 0}, {"c_floor_v", "BRIGHTNESS", 0, 100, 5, 25, 25},
  {"c_wall_h", "HUE", 0, 350, 10, 200, 200}, {"c_wall_s2", "SATURATION", 0, 100, 5, 0, 0},  {"c_wall_v", "BRIGHTNESS", 0, 100, 5, 65, 65},
  {"c_ceil_h", "HUE", 0, 350, 10, 230, 230}, {"c_ceil_s", "SATURATION", 0, 100, 5, 0, 0},  {"c_ceil_v", "BRIGHTNESS", 0, 100, 5, 30, 30},
};
static const int NCOLK = (int)(sizeof gColK / sizeof gColK[0]);
enum { COL_DFOG, COL_VFOG, COL_NEAR, COL_FAR, COL_FLOOR, COL_WALL, COL_CEIL };
static const char* COL_NAMES[7] = {"DISTANCE FOG", "VOLUME FOG", "DEPTH NEAR", "DEPTH FAR", "FLOOR", "WALLS", "CEILING"};
static void hueRGB(float deg, float* o);
static void colRGB(int c, float* o) {
  float h[3]; hueRGB((float)gColK[c * 3].v, h);
  float s = gColK[c * 3 + 1].v / 100.0f, v = gColK[c * 3 + 2].v / 100.0f;
  for (int i = 0; i < 3; i++) o[i] = v * (1 - s + s * h[i]);
}
// F1 debug menu, CHARACTER section (right panel): where and how big the player model is drawn (visual only), and
// the size of the capsule shots hit. Offsets are in the model's own frame: forward, right, up.
static GradeKnob gCharK[] = {
  {"m_offf", "MODEL FORWARD", -40, 40, 1, -2, -2},  // goochie's fit for this model
  {"m_offr", "MODEL RIGHT", -40, 40, 1, -4, -4},
  {"m_offu", "MODEL UP", -40, 40, 1, 0, 0},
  {"m_wide", "MODEL WIDTH %", 25, 300, 5, 125, 125},
  {"m_tall", "MODEL HEIGHT %", 25, 300, 5, 100, 100},
  {"h_rad", "HITBOX RADIUS", 2, 48, 1, 14, 14},
  {"h_tall", "HITBOX HEIGHT", 8, 128, 2, 56, 56},
  {"h_up", "HITBOX UP", -40, 40, 1, 0, 0},
  {"gib_fade", "GIB FADE MS", 150, 2000, 50, 600, 600},  // how long a gibbed body takes to dissolve away
  {"e_hue", "ENEMY HUE", 0, 350, 10, 0, 0},             // hue-rotates the enemy's shiny green matcap and colour
  {"sh_dark2", "SHADOW DARKNESS %", 0, 100, 1, 5, 5},  // the player blob shadow's darkness (the same at any height)
  // the shaft's electrocution zig-zags (skel.h zapOutline)
  // (defaults: goochie's settings from their screenshot)
  {"zz_rings", "ZIGZAG RINGS", 0, 6, 1, 1, 1},
  {"zz_kinks", "ZIGZAG KINKS", 4, 80, 2, 80, 80},
  {"zz_violence", "ZIGZAG VIOLENCE %", 0, 500, 10, 480, 480},
  {"zz_thick", "ZIGZAG THICKNESS %", 10, 800, 10, 10, 10},
  {"zz_gap", "ZIGZAG BODY GAP", -10, 60, 1, -10, -10},
  {"zz_spacing", "ZIGZAG RING SPACING", 0, 60, 1, 0, 0},
  {"zz_line3", "ZIGZAG LINE", 0, 19, 1, 19, 19},  // (palette index into base.h ZAP_PAL, shown by name, wraps;
  {"zz_fill2", "ZIGZAG FILL", 0, 19, 1, 18, 18},  //  SHAFT line, NONE fill)
  {"zz_algo", "ZIGZAG SPIKES", 0, 1, 1, 0, 0},    // (0 along the outline, 1 by angle: the old way)
  {"zz_path", "ZIGZAG LINE PATH", 0, 1, 1, 1, 1}, // (0 every ring, 1 the fill's outer edge)
  // the gun in a player model's hand (game.h drawPlayerModel), moved along the aim: forward, right, up
  {"gun_f", "GUN FORWARD", -40, 40, 1, 0, 0},
  {"gun_r", "GUN RIGHT", -40, 40, 1, 0, 0},
  {"gun_u", "GUN UP", -40, 40, 1, 0, 0},
  // a shaft kill's skeleton flies as one piece this long before the bones separate (skel.h boneBurstsDraw)
  {"bone_hold", "SHAFT BONES HOLD MS", 0, 2000, 25, 250, 250},
};
static const int CHK_ZZ_LINE = 17, CHK_ZZ_FILL = 18, CHK_ZZ_ALGO = 19, CHK_ZZ_PATH = 20, CHK_GUN = 21;
// the enemy's colour (rail, trails, name): the green of its matcap, turned by ENEMY HUE
static const float ENEMY_BASE[3] = {0.66f, 1.0f, 0.0f};
static const int NCHARK = (int)(sizeof gCharK / sizeof gCharK[0]);
static bool gMapRecolour = false;  // a new level's mesh: the flat colours go on again
static void charUpdate() {
  // the knobs are in Quake 3 player size; everything they set is scaled up with the player (PSCALE)
  gMdlOff = V3{(float)gCharK[0].v, (float)gCharK[1].v, (float)gCharK[2].v} * PSCALE;
  gMdlW = gCharK[3].v / 100.0f * PSCALE; gMdlH = gCharK[4].v / 100.0f * PSCALE;
  gHitR = gCharK[5].v * PSCALE; gHitH = gCharK[6].v * PSCALE; gHitZ = gCharK[7].v * PSCALE;
  gGibFadeMs = gCharK[8].v;
  gEnemyHue = gCharK[9].v;
  gShadowDark = gCharK[10].v / 100.0f;  // (new cfg key sh_dark2 so the new 5% default replaces a saved 60)
  gZapRings = gCharK[11].v; gZapKinks = gCharK[12].v;
  gZapViolence = gCharK[13].v / 100.0f; gZapThick = gCharK[14].v / 100.0f;
  gZapGap = (float)gCharK[15].v; gZapSpacing = (float)gCharK[16].v;
  gZapLineCol = std::max(0, std::min(ZAP_NPAL - 1, gCharK[CHK_ZZ_LINE].v));
  gZapFillCol = std::max(0, std::min(ZAP_NPAL - 1, gCharK[CHK_ZZ_FILL].v));
  gZapAlgo = gCharK[CHK_ZZ_ALGO].v ? 1 : 0;
  gZapPath = gCharK[CHK_ZZ_PATH].v ? 1 : 0;
  gGunOff = V3{(float)gCharK[CHK_GUN].v, (float)gCharK[CHK_GUN + 1].v, (float)gCharK[CHK_GUN + 2].v} * PSCALE;
  gBoneHoldMs = gCharK[CHK_GUN + 3].v;
  hueRotate(ENEMY_BASE, (float)gEnemyHue, P[1].col);
  // flat world colours: the map mesh is rewritten only when a setting actually changed
  static int last[11];
  static bool done = false;
  int now[11] = {gGrade[GR_FLAT].v, gGrade[GR_AO].v};
  for (int k = 0; k < 9; k++) now[2 + k] = gColK[COL_FLOOR * 3 + k].v;
  if (gHaveMap && rendererMapVerts() && (!done || gMapRecolour || memcmp(now, last, sizeof now))) {
    done = true; gMapRecolour = false;
    memcpy(last, now, sizeof now);
    float cols[3][3];
    for (int c = 0; c < 3; c++) colRGB(COL_FLOOR + c, cols[c]);
    mapRecolour(now[0] != 0, cols, now[1] / 100.0f);
  }
}
// a colour as 8-bit RGB in the raw bits of a float (see shaders/fog.glsl), plus optional high bits
static float packCol(const float* c, uint32_t hi = 0) {
  uint32_t u = hi;
  for (int i = 0; i < 3; i++) u |= (uint32_t)(clampf(c[i], 0, 1) * 255.0f + 0.5f) << (8 * i);
  float f; memcpy(&f, &u, 4);
  return f;
}
// knob values -> post.frag's push constants (gPost)
static void gradeUpdate() {
  auto g = [](int i) { return gGrade[i].v / 100.0f; };
  gPost[0] = powf(2.0f, g(GR_EXPO) * 2.0f);
  gPost[1] = g(GR_CONTRAST);
  gPost[2] = g(GR_SAT);
  gPost[3] = g(GR_VIG) * 0.85f;
  float t = g(GR_TEMP), ti = g(GR_TINT);
  gPost[4] = (1 + 0.18f * t) * (1 + 0.08f * ti);
  gPost[5] = 1 - 0.14f * ti;
  gPost[6] = (1 - 0.18f * t) * (1 + 0.08f * ti);
  gPost[7] = g(GR_LIFT) * 0.2f;
  gPost[8] = powf(2.0f, -g(GR_GAMMA));
  gPost[9] = 1 + g(GR_GAIN) * 0.5f;
  gPost[10] = g(GR_SPLIT);
  hueRGB((float)gGrade[GR_SHUE].v, gPost + 12);
  hueRGB((float)gGrade[GR_HHUE].v, gPost + 16);
  gPost[20] = (float)gGrade[GR_POSTER].v;
  gPost[21] = gGrade[GR_QUANT].v ? (float)((1 << gGrade[GR_QUANT].v) - 1) : 0.0f;
  gPost[22] = g(GR_DITHER);
  gPost[23] = (float)gGrade[GR_DPIX].v;
  gPost[24] = g(GR_HALF);
  gPost[25] = (float)gGrade[GR_HSIZE].v;
  gPost[26] = (float)fmod(gNow, 1000.0);
  gPost[27] = (float)gGrade[GR_DTYPE].v;
  gPost[28] = g(GR_OUTLINE);
  gPost[29] = (float)gGrade[GR_OWIDTH].v;
  gPost[30] = g(GR_OSENS);
  gPost[31] = gGrade[GR_ODIST].v * 100.0f;
}

// ---- the F2 weapon tuning table: every knob of every gun (goochie). Each row points at the live value; the
// defaults are taken at startup so RESET WEAPONS can put them back. Saved to the cfg as "w_<key> <value>".
struct WTune { const char* head; const char* label; const char* key; float* v; float step, lo, hi; float def; };
static WTune gWT[] = {
  {"SHAFT", "DAMAGE / TICK", "las_dmg", &LASER_DMG, 1, 0, 100},
  {nullptr, "RANGE", "las_range", &LASER_RANGE, 32, 64, 4096},
  {nullptr, "TICK TIME", "las_refire", &WD[W_LASER].refire[0], 0.01f, 0.01f, 1},
  {"RAIL", "DAMAGE", "rail_dmg", &RAIL_DMG, 5, 0, 300},
  {nullptr, "REFIRE", "rail_refire", &WD[W_RAIL].refire[0], 0.05f, 0.05f, 5},
  {nullptr, "BOLT DAMAGE", "bolt_dmg", &PD[PJ_BOLT].direct, 5, 0, 300},
  {nullptr, "BOLT SPEED", "bolt_speed", &PD[PJ_BOLT].speed, 100, 100, 10000},
  {nullptr, "BOLT REFIRE", "bolt_refire", &WD[W_RAIL].refire[1], 0.05f, 0.05f, 5},
  {"ROCKET", "SPEED", "rkt_speed2",&PD[PJ_ROCKET].speed, 50, 50, 5000},
  {nullptr, "DIRECT", "rkt_direct", &PD[PJ_ROCKET].direct, 5, 0, 300},
  {nullptr, "SPLASH", "rkt_splash", &PD[PJ_ROCKET].splash, 5, 0, 300},
  {nullptr, "RADIUS", "rkt_radius", &PD[PJ_ROCKET].radius, 5, 0, 500},
  {nullptr, "REFIRE", "rkt_refire", &WD[W_ROCKET].refire[0], 0.05f, 0.05f, 5},
  {nullptr, "KNOCKBACK MAX", "rkt_kbmax", &EXPL_KB_MAX[0], 5, 0, 1000},
  {nullptr, "KNOCKBACK MIN", "rkt_kbmin", &EXPL_KB_MIN[0], 5, 0, 1000},
  {"GRENADE", "SPEED", "gl_speed2", &PD[PJ_GRENADE].speed, 50, 50, 5000},
  {nullptr, "DIRECT", "gl_direct", &PD[PJ_GRENADE].direct, 5, 0, 300},
  {nullptr, "SPLASH", "gl_splash", &PD[PJ_GRENADE].splash, 5, 0, 300},
  {nullptr, "RADIUS", "gl_radius", &PD[PJ_GRENADE].radius, 5, 0, 500},
  {nullptr, "FUSE", "gl_fuse", &PD[PJ_GRENADE].life, 0.1f, 0.1f, 10},
  {nullptr, "REFIRE", "gl_refire", &WD[W_ROCKET].refire[1], 0.05f, 0.05f, 5},
  {nullptr, "KNOCKBACK MAX", "gl_kbmax", &EXPL_KB_MAX[1], 5, 0, 1000},
  {nullptr, "KNOCKBACK MIN", "gl_kbmin", &EXPL_KB_MIN[1], 5, 0, 1000},
  {"RICOCHET PLASMA", "SPEED", "pr_speed", &PD[PJ_PLASMA_R].speed, 100, 100, 10000},
  {nullptr, "DIRECT", "pr_direct", &PD[PJ_PLASMA_R].direct, 1, 0, 300},
  {nullptr, "SPLASH", "pr_splash", &PD[PJ_PLASMA_R].splash, 1, 0, 300},
  {nullptr, "RADIUS", "pr_radius", &PD[PJ_PLASMA_R].radius, 2, 0, 500},
  {nullptr, "BOUNCES", "pr_bounces", &PLASMA_BOUNCES, 1, 0, 20},
  {nullptr, "REFIRE", "pr_refire", &WD[W_PLASMA].refire[0], 0.01f, 0.01f, 2},
  {"PLASMA", "SPEED", "pl_speed", &PD[PJ_PLASMA].speed, 100, 100, 10000},
  {nullptr, "DIRECT", "pl_direct", &PD[PJ_PLASMA].direct, 1, 0, 300},
  {nullptr, "SPLASH", "pl_splash", &PD[PJ_PLASMA].splash, 1, 0, 300},
  {nullptr, "RADIUS", "pl_radius", &PD[PJ_PLASMA].radius, 2, 0, 500},
  {nullptr, "REFIRE", "pl_refire", &WD[W_PLASMA].refire[1], 0.01f, 0.01f, 2},
  {"SHOTGUN", "PELLET DAMAGE", "sg_dmg", &PELLET_DMG, 1, 0, 100},
  // (fire first, then alt fire, each mode's spread with its refire)
  {nullptr, "WIDE SPREAD", "sg_wide", &PELLET_SPREAD, 0.005f, 0, 0.5f},
  {nullptr, "WIDE REFIRE", "sg_refire2", &WD[W_SHOTGUN].refire[0], 0.05f, 0.05f, 5},   // (fire now)
  {nullptr, "TIGHT SPREAD", "sg_tight", &PELLET_SPREAD_TIGHT, 0.005f, 0, 0.5f},
  {nullptr, "TIGHT REFIRE", "sg_refire1", &WD[W_SHOTGUN].refire[1], 0.05f, 0.05f, 5},  // (alt fire now)
  {"PISTOL", "DAMAGE", "pis_dmg", &PISTOL_DMG, 5, 0, 300},
  {nullptr, "ROUNDS", "pis_mag", &PISTOL_MAG, 1, 1, 50},
  {nullptr, "REFIRE", "pis_refire", &WD[W_PISTOL].refire[0], 0.05f, 0.05f, 5},
  {nullptr, "RELOAD", "pis_reload", &PISTOL_RELOAD, 0.1f, 0.1f, 10},
  {"EXPLOSION PUSH", "VERTICAL SCALE", "kb_vscale", &KB_VSCALE, 0.05f, 0, 5},
  {nullptr, "EXTRA LIFT", "kb_lift2", &KB_LIFT, 0.05f, 0, 3},
};
static const int NWT = (int)(sizeof gWT / sizeof gWT[0]);
// the laser and pistol fire the same on either button: their second refire follows the first
static void wtSync() { WD[W_LASER].refire[1] = WD[W_LASER].refire[0]; WD[W_PISTOL].refire[1] = WD[W_PISTOL].refire[0]; }
static bool gWTInit = [] { for (auto& t : gWT) t.def = *t.v; return true; }();
// bump when weapon defaults change: older saved w_* values are then ignored (2: the 100 -> 80 / pistol rebalance)
static const int WCFG_VER = 3;  // 3: shotgun refires 1.25 / 0.9 s (new keys like kb_* just use their defaults)
#include "input.h"
static void cfgPath(char* out, int n) {
  GetModuleFileNameA(0, out, n);
  char* s = strrchr(out, '\\');
  if (s) strcpy(s + 1, "duel.cfg"); else strcpy(out, "duel.cfg");
}
static void loadCfg() {
  char p[MAX_PATH]; cfgPath(p, MAX_PATH);
  FILE* f = fopen(p, "r");
  if (!f) return;
  char k[32], v[64];
  int wver = 0, bver = 0;
  while (fscanf(f, "%31s %63s", k, v) == 2) {
    if (!strcmp(k, "sens")) gSens = clampf((float)atof(v), 0.1f, 30);
    else if (!strcmp(k, "fov")) gFov = clampf((float)atof(v), 60, 140);
    else if (!strcmp(k, "vol")) gVol = (int)clampf((float)atoi(v), 0, 100);
    else if (!strcmp(k, "ip")) snprintf(gIP, sizeof gIP, "%s", v);
    else if (!strcmp(k, "bot")) gBotMode = (int)clampf((float)atoi(v), 0, BOT_MODES - 1);
    else if (!strcmp(k, "fs")) gFullscreen = atoi(v) != 0;
    else if (!strcmp(k, "phys")) gPhys = atoi(v) == 1 ? 1 : 0;
    else if (!strcmp(k, "abil")) gAbil = atoi(v) == 1 ? 1 : 0;
    else if (!strcmp(k, "level")) gLevel = std::max(0, std::min(NLEVELS - 1, atoi(v)));
    else if (!strcmp(k, "cgaz")) gCgaz = atoi(v) != 0;
    else if (!strcmp(k, "hitbox")) gDbgHitbox = atoi(v) != 0;
    else if (!strcmp(k, "matcap")) gMatcap = atoi(v) != 0;
    else if (!strcmp(k, "third")) gThird = atoi(v) != 0;
    else if (!strcmp(k, "wdepth2")) gWorldDepth = atoi(v) != 0;
    else if (!strcmp(k, "dfog")) gDistFog = std::max(0, std::min(100, atoi(v)));
    else if (!strcmp(k, "vfog")) gVolFog = std::max(0, std::min(100, atoi(v)));
    else if (!strcmp(k, "tshadow2")) gTextShadow = std::max(0, std::min(20, atoi(v)));
    // (trail_t2: a new key, so a saved 1.25 gives way to the 0.5 default)
    else if (!strcmp(k, "zap_inv")) gZapInvert = atoi(v) != 0;
    else if (!strcmp(k, "bot_immortal")) gBotImmortal = atoi(v) != 0;
    else if (!strcmp(k, "name")) snprintf(gName, sizeof gName, "%s", v);
    else if (!strcmp(k, "xh_out")) gXhEdge = std::max(0, std::min(XE_N - 1, atoi(v)));  // (old saves: 1 = outline)
    else if (!strcmp(k, "xh_outw")) gXhOutW = std::max(1, std::min(2, atoi(v)));
    else if (!strncmp(k, "xh_", 3) && k[3] >= '0' && k[3] < '0' + XH_LAYERS && k[4] == '_' && k[5] >= '0' && k[5] < '0' + XK_N && !k[6]) {
      int L = k[3] - '0', K = k[5] - '0';
      gXh[L][K] = std::max(XK_MIN[K], std::min(XK_MAX[K], atoi(v)));
    }
    else if (!strcmp(k, "show_speed")) gShowSpeed = atoi(v) != 0;
    else if (!strcmp(k, "show_fps")) gShowFps = atoi(v) != 0;
    else if (!strcmp(k, "zap_frames")) gZapFrames = (int)clampf((float)atoi(v), ZAP_FRAMES_MIN, ZAP_FRAMES_MAX);
    else if (!strcmp(k, "trail_t2")) FT_LIFE = clampf((float)atof(v), 0.05f, FT_LIFE_MAX);
    else if (!strcmp(k, "trails")) { int m = atoi(v); for (int t = 0; t < TRAIL_N; t++) gTrailOn[t] = (m >> t) & 1; }
    else {
      for (auto& gk : gGrade) if (!strcmp(k, gk.key)) gk.v = std::max(gk.mn, std::min(gk.mx, atoi(v)));
      for (auto& gk : gColK) if (!strcmp(k, gk.key)) gk.v = std::max(gk.mn, std::min(gk.mx, atoi(v)));
      for (auto& gk : gCharK) if (!strcmp(k, gk.key)) gk.v = std::max(gk.mn, std::min(gk.mx, atoi(v)));
      if (!strcmp(k, "wver")) wver = atoi(v);
      if (!strcmp(k, "bver")) bver = atoi(v);
      if (!strncmp(k, "sk_", 3)) skCfgSet(k + 3, v);
      // weapon tuning saved under older defaults is dropped, so new defaults take effect (WCFG_VER)
      if (!strncmp(k, "w_", 2) && wver == WCFG_VER)
        for (auto& t : gWT) if (!strcmp(k + 2, t.key)) *t.v = clampf((float)atof(v), t.lo, t.hi);
      if (!strncmp(k, "bind_", 5))
        for (int a = 0; a < A_N; a++)
          if (!strcmp(k + 5, ACT[a].key)) {
            int b0 = -1, b1 = -1;
            if (sscanf(v, "%d,%d", &b0, &b1) >= 1) {
              gBind[a][0] = b0 >= -1 && b0 < IN_N ? b0 : -1;
              // (configs from before bind version 2 had gamepad secondaries by default: goochie cleared them)
              gBind[a][1] = bver >= 2 && b1 >= -1 && b1 < IN_N ? b1 : -1;
            }
          }
    }
  }
  fclose(f);
  wtSync();
}
static void saveCfg() {
  char p[MAX_PATH]; cfgPath(p, MAX_PATH);
  FILE* f = fopen(p, "w");
  if (!f) return;
  fprintf(f, "sens %.2f\nfov %.0f\nvol %d\nip %s\nbot %d\nfs %d\nphys %d\ncgaz %d\nhitbox %d\nmatcap %d\nthird %d\nwdepth2 %d\ndfog %d\nvfog %d\n", gSens, gFov, gVol, gIP, gBotMode, gFullscreen ? 1 : 0,
          gPhys, gCgaz ? 1 : 0, gDbgHitbox ? 1 : 0, gMatcap ? 1 : 0, gThird ? 1 : 0, gWorldDepth ? 1 : 0, gDistFog, gVolFog);
  for (auto& gk : gGrade) fprintf(f, "%s %d\n", gk.key, gk.v);
  for (auto& gk : gColK) fprintf(f, "%s %d\n", gk.key, gk.v);
  for (auto& gk : gCharK) fprintf(f, "%s %d\n", gk.key, gk.v);
  fprintf(f, "tshadow2 %d\nlevel %d\nabil %d\n", gTextShadow, gLevel, gAbil);
  { int m = 0; for (int t = 0; t < TRAIL_N; t++) m |= gTrailOn[t] ? 1 << t : 0; fprintf(f, "trails %d\ntrail_t2 %.2f\nzap_frames %d\nzap_inv %d\nbot_immortal %d\n", m, FT_LIFE, gZapFrames, gZapInvert ? 1 : 0, gBotImmortal ? 1 : 0); }
  fprintf(f, "show_speed %d\nshow_fps %d\n", gShowSpeed ? 1 : 0, gShowFps ? 1 : 0);
  fprintf(f, "name %s\nxh_out %d\nxh_outw %d\n", gName[0] ? gName : "PLAYER", gXhEdge, gXhOutW);
  for (int L = 0; L < XH_LAYERS; L++) for (int K = 0; K < XK_N; K++) fprintf(f, "xh_%d_%d %d\n", L, K, gXh[L][K]);
  fprintf(f, "wver %d\n", WCFG_VER);
  for (auto& t : gWT) fprintf(f, "w_%s %g\n", t.key, *t.v);
  fprintf(f, "bver 2\n");
  for (int a = 0; a < A_N; a++) fprintf(f, "bind_%s %d,%d\n", ACT[a].key, gBind[a][0], gBind[a][1]);
  skCfgSave(f);
  fclose(f);
}

// ---- window and input ---------------------------------------------------------------------------------------------
static HWND gHwnd;
// (gKeys / gKeyHit / gWheel live in input.h)
static bool gLmb, gRmb, gLmbHit, gSwallow = false;
static float gMouseDX = 0, gMouseDY = 0;
static int gMouseX = 0, gMouseY = 0;
static bool gMenu = true, gActive = true, gCaptured = false, gQuit = false;
static std::string gTyped;
static WINDOWPLACEMENT gPrevPlace = {sizeof(WINDOWPLACEMENT)};

static void setCapture(bool on) {
  if (!on && !gCaptured) return;
  if (on) {   // looked at every frame: Windows drops the lock whenever another window pops up
    RECT rc, now; GetClientRect(gHwnd, &rc);
    POINT c = {(rc.right) / 2, (rc.bottom) / 2};
    ClientToScreen(gHwnd, &c);
    RECT clip = {c.x, c.y, c.x + 1, c.y + 1};
    if (!gCaptured || !GetClipCursor(&now) || !EqualRect(&now, &clip)) ClipCursor(&clip);
  }
  if (on == gCaptured) return;
  gCaptured = on;
  if (on) {
    while (ShowCursor(FALSE) >= 0) {}
  } else {
    ClipCursor(0);
    while (ShowCursor(TRUE) < 0) {}
  }
}

static void setFullscreen(bool fs) {
  DWORD style = GetWindowLongA(gHwnd, GWL_STYLE);
  if (fs) {
    MONITORINFO mi = {sizeof mi};
    GetWindowPlacement(gHwnd, &gPrevPlace);
    GetMonitorInfoA(MonitorFromWindow(gHwnd, MONITOR_DEFAULTTOPRIMARY), &mi);
    SetWindowLongA(gHwnd, GWL_STYLE, (style & ~WS_OVERLAPPEDWINDOW) | WS_POPUP);
    SetWindowPos(gHwnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left,
                 mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
  } else {
    SetWindowLongA(gHwnd, GWL_STYLE, (style & ~WS_POPUP) | WS_OVERLAPPEDWINDOW);
    SetWindowPlacement(gHwnd, &gPrevPlace);
    SetWindowPos(gHwnd, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
  }
  gFullscreen = fs;
  R.dirty = true;
  if (gCaptured) { gCaptured = false; setCapture(true); }
}

static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
  switch (m) {
    case WM_CLOSE: gQuit = true; return 0;
    case WM_SIZE: R.dirty = true; if (gCaptured) { gCaptured = false; setCapture(true); } return 0;
    case WM_ACTIVATE:
      gActive = LOWORD(w) != WA_INACTIVE;
      if (!gActive) { setCapture(false); gMenu = true; memset(gKeys, 0, sizeof gKeys); gLmb = gRmb = false; }
      return 0;
    case WM_INPUT: {
      RAWINPUT ri; UINT sz = sizeof ri;
      if (GetRawInputData((HRAWINPUT)l, RID_INPUT, &ri, &sz, sizeof(RAWINPUTHEADER)) != (UINT)-1 && ri.header.dwType == RIM_TYPEMOUSE &&
          !(ri.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE)) {
        gMouseDX += (float)ri.data.mouse.lLastX;
        gMouseDY += (float)ri.data.mouse.lLastY;
      }
      break;
    }
    case WM_SYSKEYDOWN:
      if (w == VK_RETURN) { setFullscreen(!gFullscreen); saveCfg(); return 0; }
      if (w == VK_F4) { gQuit = true; return 0; }
      // Alt and F10 are bindable keys too (they arrive as system keys)
      if (w < 256) { if (!(l & (1 << 30))) gKeyHit[w] = true; gKeys[w] = true; }
      return 0;
    case WM_KEYDOWN:
      if (w < 256) { if (!(l & (1 << 30))) gKeyHit[w] = true; gKeys[w] = true; }
      return 0;
    case WM_KEYUP: if (w < 256) gKeys[w] = false; return 0;
    case WM_SYSKEYUP: if (w < 256) gKeys[w] = false; return 0;
    case WM_CHAR: if (w >= 32 && w < 127) gTyped += (char)w; return 0;
    // the mouse buttons are inputs in their virtual-key slots, so they bind like keys (input.h)
    case WM_LBUTTONDOWN: gLmb = true; gLmbHit = true; gKeys[VK_LBUTTON] = gKeyHit[VK_LBUTTON] = true; SetCapture(h); return 0;
    case WM_LBUTTONUP: gLmb = false; gKeys[VK_LBUTTON] = false; gSwallow = false; ReleaseCapture(); return 0;
    case WM_RBUTTONDOWN: gRmb = true; gKeys[VK_RBUTTON] = gKeyHit[VK_RBUTTON] = true; return 0;
    case WM_RBUTTONUP: gRmb = false; gKeys[VK_RBUTTON] = false; return 0;
    case WM_MBUTTONDOWN: gKeys[VK_MBUTTON] = gKeyHit[VK_MBUTTON] = true; return 0;
    case WM_MBUTTONUP: gKeys[VK_MBUTTON] = false; return 0;
    case WM_XBUTTONDOWN: { int b = HIWORD(w) == 1 ? VK_XBUTTON1 : VK_XBUTTON2; gKeys[b] = gKeyHit[b] = true; return TRUE; }
    case WM_XBUTTONUP: { int b = HIWORD(w) == 1 ? VK_XBUTTON1 : VK_XBUTTON2; gKeys[b] = false; return TRUE; }
    case WM_MOUSEMOVE: gMouseX = (short)LOWORD(l); gMouseY = (short)HIWORD(l); return 0;
    case WM_MOUSEWHEEL: gWheel += GET_WHEEL_DELTA_WPARAM(w) > 0 ? 1 : -1; return 0;
  }
  return DefWindowProcA(h, m, w, l);
}

// ---- modes --------------------------------------------------------------------------------------------------------
static void setColors() {
  hueRotate(ENEMY_BASE, (float)FRIEND_HUE, P[0].col);  // you: the shiny matcap's green turned bright orange
  hueRotate(ENEMY_BASE, (float)gEnemyHue, P[1].col);
}
static void startPractice() {
  netClose();
  gNetStatus[0] = 0;
  P[0].kind = PK_LOCAL;
  P[1].kind = gBotMode ? PK_BOT : PK_NONE;
  P[1].alive = false;
  gBot.hasGoal = false;
  resetMatch();
}
static void onDisconnected(const char* why) {
  bool host = gNetMode == NM_HOST;
  if (gConnected) for (int i = 0; i < 3; i++) sendRaw(PT_BYE);
  gConnected = false;
  if (host) {
    // keep hosting: the bot fills in until someone else joins
    gOut.clear();
    P[1].kind = gBotMode ? PK_BOT : PK_NONE;
    P[1].alive = false;
    resetMatch();
    snprintf(gNetStatus, sizeof gNetStatus, "%s. Hosting on port %d, waiting for an opponent", why, NET_PORT);
  } else {
    char msg[128]; snprintf(msg, sizeof msg, "%s", why);
    startPractice();
    snprintf(gNetStatus, sizeof gNetStatus, "%s", msg);
  }
  centerMsg(why);
}

// ---- menu ---------------------------------------------------------------------------------------------------------
// MI_BOT sits past MI_COUNT: it isn't listed in the ESC menu any more (goochie moved it to the F1 debug menu),
// but menuAdjust still handles it for the debug menu and F2
// The settings live on their own OPTIONS page (goochie): MI_PHYS..MI_BACK show only while gOptions is set.
enum { MI_RESUME, MI_PRACTICE, MI_START, MI_JOIN, MI_HOST, MI_SBACK, MI_OPTIONS, MI_QUIT,
       MI_PHYS, MI_SENS, MI_FOV, MI_VOL, MI_FULL, MI_HOTKEYS, MI_BACK, MI_COUNT, MI_BOT,
       MI_NAME, MI_XLAYER, MI_XK0, MI_XOUT = MI_XK0 + XK_N, MI_XOUTW, MI_XRESET, MI_ABIL, MI_OPT_N };
static bool gOptions = false;
// goochie: the OPTIONS page is two panels like F1's: the settings on the left, the hotkey bindings on the right.
// gHotkeys: the right (hotkeys) panel has the keyboard; gOptSel: the row picked in the left one
static bool gHotkeys = false;
static int gOptSel = 0;
// dummy moves but never shoots, fighter shoots back, still stands in place, jumper hops in place
static const char* BOT_NAMES[] = {"OFF", "DUMMY", "FIGHTER", "STILL", "JUMPER"};
static int gSel = MI_START;  // (the title menu has no RESUME, and PRACTICE lives on F1)
static float gItemY[MI_COUNT], gItemX0[MI_COUNT], gItemX1[MI_COUNT], gItemH = 0;
// goochie: the main menu is one line of buttons at the bottom right, START • OPTIONS • QUIT (RESUME first in a
// match); START opens a small list on the right instead: JOIN <ip>, HOST (UDP), BACK
static bool gStartMenu = false;
static int gOptLineHover = -1;  // the line item under the mouse while the OPTIONS page is up (-1 none)
// false until a match is started from the main menu (goochie: don't load straight into a match). Until then the
// menu can't be closed, the simulation doesn't run and the menu sits on a solid dark grey background.
static bool gInMatch = false;
static bool menuItemShown(int i) {
  // (on the OPTIONS page the main line stays up too, goochie)
  if (gStartMenu && !gOptions) return i == MI_JOIN || i == MI_HOST || i == MI_SBACK;
  // PRACTICE isn't listed any more (goochie moved it to the F1 debug menu)
  return i == MI_START || i == MI_OPTIONS || i == MI_QUIT || (gInMatch && i == MI_RESUME);
}

static void menuLabel(int i, char* out, int n) {
  switch (i) {
    case MI_RESUME: snprintf(out, n, "RESUME"); break;
    case MI_START: snprintf(out, n, "START"); break;
    case MI_SBACK: snprintf(out, n, "BACK"); break;
    case MI_PRACTICE:
      snprintf(out, n, !gInMatch ? "PRACTICE" : gNetMode == NM_OFF ? "RESTART PRACTICE" : "LEAVE ONLINE GAME (PRACTICE)");
      break;
    case MI_HOST: snprintf(out, n, gNetMode == NM_HOST ? "HOSTING ON PORT %d" : "HOST (UDP %d)", NET_PORT); break;
    case MI_JOIN: snprintf(out, n, "JOIN  %s%s", gIP, (gSel == MI_JOIN && fmodf((float)gNow, 1.0f) < 0.5f) ? "_" : " "); break;
    case MI_PHYS: snprintf(out, n, "PHYSICS  < %s >", gPhys ? "CPM" : "VQ3"); break;
    case MI_ABIL: snprintf(out, n, "ABILITIES  < %s >", gAbil ? "CUTEFUSION" : "QFUSION"); break;
    case MI_SENS: snprintf(out, n, "SENSITIVITY  < %.1f >", gSens); break;
    case MI_FOV: snprintf(out, n, "FOV  < %.0f >", gFov); break;
    case MI_VOL: snprintf(out, n, "VOLUME  < %d >", gVol); break;
    case MI_FULL: snprintf(out, n, "FULLSCREEN  < %s >", gFullscreen ? "ON" : "OFF"); break;
    case MI_QUIT: snprintf(out, n, "QUIT"); break;
    case MI_OPTIONS: snprintf(out, n, "OPTIONS"); break;
    case MI_HOTKEYS: snprintf(out, n, "HOTKEYS"); break;
    case MI_BACK: snprintf(out, n, "BACK"); break;
    case MI_NAME:
      snprintf(out, n, "NAME  %s%s", gName, (gOptSel == MI_NAME && !gHotkeys && fmodf((float)gNow, 1.0f) < 0.5f) ? "_" : " ");
      break;
    case MI_XLAYER: snprintf(out, n, "EDIT LAYER  < %d >", gXhEdit + 1); break;
    case MI_XOUT: snprintf(out, n, "BLACK EDGE  < %s >", XE_NAME[gXhEdge]); break;
    case MI_XOUTW: snprintf(out, n, "EDGE THICKNESS  < %d >", gXhOutW); break;
    case MI_XRESET: snprintf(out, n, "RESET CROSSHAIR"); break;
    default:
      if (i >= MI_XK0 && i < MI_XK0 + XK_N) {
        int K = i - MI_XK0, v = gXh[gXhEdit][K];
        if (K == XK_SHAPE) snprintf(out, n, "%s  < %s >", XK_NAME[K], XS_NAME[v]);
        else if (K == XK_COL) snprintf(out, n, "%s  < %s >", XK_NAME[K], XC_NAME[v]);
        else snprintf(out, n, "%s  < %d >", XK_NAME[K], v);
      }
      break;
  }
}
static void closeMenu() { if (!gInMatch) return; gMenu = false; gSwallow = gLmb; }
static void menuAdjust(int i, int d) {
  switch (i) {
    case MI_BOT:
      gBotMode = (gBotMode + d + BOT_MODES) % BOT_MODES;
      if (P[1].kind != PK_REMOTE) {
        int want = gBotMode ? PK_BOT : PK_NONE;
        if (P[1].kind != want) { P[1].kind = want; P[1].alive = false; if (want == PK_BOT) { gBot.hasGoal = false; respawn(1); } }
      }
      break;
    case MI_PHYS: gPhys ^= 1; break;
    case MI_ABIL: gAbil ^= 1; break;
    case MI_SENS: gSens = clampf(roundf((gSens + d * 0.1f) * 10) / 10, 0.1f, 30); break;
    case MI_FOV: gFov = clampf(gFov + d * 5, 60, 140); break;
    case MI_VOL: gVol = (int)clampf((float)(gVol + d * 5), 0, 100); g_master = gVol / 100.0f; break;
    case MI_FULL: setFullscreen(!gFullscreen); break;
    case MI_XLAYER: gXhEdit = (gXhEdit + d + XH_LAYERS) % XH_LAYERS; break;
    case MI_XOUT: gXhEdge = (gXhEdge + d + XE_N) % XE_N; break;
    case MI_XOUTW: gXhOutW = std::max(1, std::min(2, gXhOutW + d)); break;
    case MI_XRESET: xhDefaults(); break;
    default:
      if (i >= MI_XK0 && i < MI_XK0 + XK_N) {
        int K = i - MI_XK0, &v = gXh[gXhEdit][K];
        if (K == XK_SHAPE || K == XK_COL) v = (v + d + XK_MAX[K] + 1) % (XK_MAX[K] + 1);  // (lists wrap round)
        else v = std::max(XK_MIN[K], std::min(XK_MAX[K], v + d * XK_STEP[K]));
        break;
      }
      return;
  }
  sndSwitch();
  saveCfg();
}
static void menuActivate(int i) {
  switch (i) {
    case MI_RESUME: closeMenu(); break;
    case MI_PRACTICE: startPractice(); gInMatch = true; closeMenu(); break;
    case MI_HOST:
      if (gNetMode != NM_HOST) { startPractice(); netHost(); }
      gInMatch = true; gStartMenu = false; gSel = MI_RESUME;
      closeMenu();
      break;
    case MI_JOIN:
      startPractice();
      if (netJoin(gIP)) { gInMatch = true; gStartMenu = false; gSel = MI_RESUME; closeMenu(); }
      saveCfg();
      break;
    case MI_START: gStartMenu = true; gSel = MI_JOIN; break;
    case MI_SBACK: gStartMenu = false; gSel = MI_START; break;
    case MI_QUIT: gQuit = true; break;
    case MI_OPTIONS: gOptions = true; gHotkeys = false; gOptSel = MI_NAME; break;
    case MI_BACK: gOptions = false; gHotkeys = false; gSel = MI_OPTIONS; break;
    default: menuAdjust(i, 1); return;
  }
  sndSwitch();
}
static void menuInput() {
  // the one-line main menu walks with Left/Right (Up/Down too); the START list with Up/Down
  bool prev = gKeyHit[VK_UP] || (!gStartMenu && gKeyHit[VK_LEFT]);
  bool next = gKeyHit[VK_DOWN] || (!gStartMenu && gKeyHit[VK_RIGHT]);
  if (prev) { do gSel = (gSel + MI_COUNT - 1) % MI_COUNT; while (!menuItemShown(gSel)); sndSwitch(); }
  if (next) { do gSel = (gSel + 1) % MI_COUNT; while (!menuItemShown(gSel)); sndSwitch(); }
  if (!menuItemShown(gSel)) gSel = gStartMenu ? MI_JOIN : MI_START;
  if (gSel == MI_JOIN) {
    for (char c : gTyped) {
      if (((c >= '0' && c <= '9') || c == '.' || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '-') && strlen(gIP) < 40) {
        size_t n = strlen(gIP); gIP[n] = c; gIP[n + 1] = 0;
      }
    }
    if (gKeyHit[VK_BACK]) { size_t n = strlen(gIP); if (n) gIP[n - 1] = 0; }
  }
  // the mouse hovers and clicks; clicking the left third of a value item turns it down
  static int lastMX = -1, lastMY = -1;
  bool moved = gMouseX != lastMX || gMouseY != lastMY;
  lastMX = gMouseX; lastMY = gMouseY;
  int hover = -1;
  for (int i = 0; i < MI_COUNT; i++)
    if (menuItemShown(i) && gMouseY >= gItemY[i] - gItemH * 0.4f && gMouseY < gItemY[i] + gItemH * 1.4f &&
        gMouseX >= gItemX0[i] - gItemH * 0.5f && gMouseX < gItemX1[i] + gItemH * 0.5f) hover = i;
  if (hover >= 0 && moved) gSel = hover;
  if (gLmbHit && hover >= 0) menuActivate(hover);
  if (gKeyHit[VK_RETURN]) menuActivate(gSel);
  if (gKeyHit[VK_ESCAPE]) {
    if (gStartMenu) { gStartMenu = false; gSel = MI_START; sndSwitch(); }
    else closeMenu();
  }
}

// The hovered / selected menu item (ESC menu and F1 panel): a white underline across the full width of the
// string, with the same solid black down-right shadow as the letters (goochie; it replaced the crimson text)
// It is queued and laid down after the text (underlineFlush, right after textFlush) so the letters' shadows don't
// paint over it.
// goochie: the debug panels' (F1-F4) titles, group headings and the bar along their tops are the main menu's red
// (currant #670C07)
static const float MENU_RED[3] = {0.404f, 0.047f, 0.027f};
static void textRed(float x, float y, float sc, const char* s) {
  const float* was = gTextTint;
  gTextTint = MENU_RED;
  text(x, y, sc, s, 1, 1, 1, 1, 0);
  gTextTint = was;
}
static void barRed(float x, float y, float w, float h) { uiRect(x, y, w, h, MENU_RED[0], MENU_RED[1], MENU_RED[2], 1); }
struct Underline { float x, y, w, th, sh; };
static std::vector<Underline> gUnderlines;
static void hoverUnderline(float x0, float y, float sc, const char* s) {
  float cap = capH(sc);
  float th = maxf(1, roundf(cap / 10));
  float sh = (float)shadowLen((int)cap);  // the letters' shadow length
  gUnderlines.push_back({x0, roundf(y + cap + maxf(2, cap * 0.18f)), textW(s, sc), th, gTextShadow > 0 ? sh : 0});
}
// a panel row's hover underline: only its label, up to the double space before "< value >" or a typed field
static void hoverLabel(float x0, float y, float sc, const char* lab) {
  char only[96]; snprintf(only, sizeof only, "%s", lab);
  if (char* cut = strstr(only, "  ")) *cut = 0;
  hoverUnderline(x0, y, sc, only);
}
// goochie: a "< value >" row steps by clicking its arrows. Which arrow of the row drawn at x0 (scale sc) the mouse
// x is over: -1 the "<", +1 the ">", 0 neither (each has a few pixels of slack round the glyph)
static int arrowHit(const char* lab, float x0, float sc, float mx) {
  const char* l = strstr(lab, "< ");
  const char* r = strrchr(lab, '>');
  if (!l || !r || r < l) return 0;
  char pre[96];
  float u = maxf(1, floorf(gScrH / 360)), pad = 4 * u;
  size_t n = std::min((size_t)(l - lab), sizeof pre - 1); memcpy(pre, lab, n); pre[n] = 0;
  float lx = x0 + textW(pre, sc), lw = textW("<", sc);
  n = std::min((size_t)(r - lab), sizeof pre - 1); memcpy(pre, lab, n); pre[n] = 0;
  float rx = x0 + textW(pre, sc), rw = textW(">", sc);
  if (mx >= lx - pad && mx < lx + lw + pad * 0.5f) return -1;
  if (mx >= rx - pad * 0.5f && mx < rx + rw + pad) return 1;
  return 0;
}
// a "< value >" row (a slider, a toggle or a choice), as opposed to a button: the mouse wheel steps it (goochie: so
// it flips ON / OFF options too)
static bool hasArrows(const char* lab) { const char* l = strstr(lab, "< "); return l && strchr(l, '>'); }
static void underlineFlush() {
  for (auto& l : gUnderlines) {
    // a solid extrusion down-right, one pixel step at a time, so it joins the line with no gap (goochie)
    for (int k = 1; k <= (int)l.sh; k++) uiRect(l.x + k, l.y + k, l.w, l.th, UI_INK, UI_INK, UI_INK, 1);
    uiRect(l.x, l.y, l.w, l.th, 1, 1, 1, 1);
  }
  gUnderlines.clear();
}

// ---- HOTKEYS page (OPTIONS > HOTKEYS) -------------------------------------------------------------------------------
// Every action with its two binding slots. Up/Down picks a row, Left/Right a slot; Enter (or a click on a slot)
// waits for the next input from any device (key, mouse button, wheel, gamepad button / trigger / stick) and binds
// it there; it's taken off any other action it was on. ESC cancels the wait; Delete / Backspace clears the slot.
// RESET DEFAULTS puts every binding back; BACK (or ESC) returns to OPTIONS.
static int gHkSel = 0, gHkCol = 0;
static bool gHkCap = false;     // waiting for an input to bind
static int gHkCapFrames = 0;    // (the press that started the wait doesn't count)
static const int HK_RESET = A_N, HK_COUNT = A_N + 1;
static float gHkY[HK_COUNT], gHkX[4], gHkRow = 0;  // row tops; the left edges of the label / slot 1 / slot 2 columns, the right edge
static void hkBind(int a, int col, int in) {
  for (int b = 0; b < A_N; b++)
    for (int c = 0; c < 2; c++) if (gBind[b][c] == in && !(b == a && c == col)) gBind[b][c] = -1;
  gBind[a][col] = in;
  saveCfg();
}
// ---- the console (goochie): ` or ~ opens a one-line monospace input bar along the top, ">: " prompt, black with
// 64 255 170 text. Enter runs the line, ESC or ` closes it, Up brings back the last line. While it's open no bound
// input does anything. The answer to the last command shows dimmer at the bar's right end.
static bool gConOpen = false;
static char gConLine[128] = "", gConLast[128] = "", gConOut[128] = "";
static double gConOutT = -100;
// an action by its config key (fwd, attack1, w3...) or its label with _ for spaces (strafe_left), any case
static int conAction(const char* s) {
  for (int a = 0; a < A_N; a++) {
    if (!_stricmp(s, ACT[a].key)) return a;
    char lab[64]; snprintf(lab, sizeof lab, "%s", ACT[a].label);
    for (char* c = lab; *c; c++) if (*c == ' ') *c = '_';
    if (!_stricmp(s, lab)) return a;
  }
  return -1;
}
// an input by the name the hotkeys page shows (W, MOUSE 1, WHEEL UP, PAD A, R-STICK UP...), _ for spaces, any case
static int conInput(const char* s) {
  char want[64]; snprintf(want, sizeof want, "%s", s);
  for (char* c = want; *c; c++) { if (*c == '_') *c = ' '; if (*c >= 'a' && *c <= 'z') *c -= 32; }
  for (int in = 1; in < IN_N; in++) {
    char nm[64]; inName(in, nm, sizeof nm);
    if (!strcmp(nm, want)) return in;
  }
  return -1;
}
static void conSay(const char* s) { snprintf(gConOut, sizeof gConOut, "%s", s); gConOutT = gNow; }
static void conRun(const char* line) {
  char cmd[32] = "", act[64] = "";
  int used = 0;
  if (sscanf(line, " %31s %63s %n", cmd, act, &used) < 1) return;
  const char* rest = used > 0 ? line + used : "";
  while (*rest == ' ') rest++;
  char key[64]; snprintf(key, sizeof key, "%s", rest);
  for (int n = (int)strlen(key); n > 0 && key[n - 1] == ' '; n--) key[n - 1] = 0;
  bool b1 = !_stricmp(cmd, "bind"), b2 = !_stricmp(cmd, "bind2"), u1 = !_stricmp(cmd, "unbind"), u2 = !_stricmp(cmd, "unbind2");
  if (!_stricmp(cmd, "help")) { conSay("bind / bind2 <action> <key>   unbind / unbind2 <action>   binds <action>"); return; }
  if (!_stricmp(cmd, "binds")) {
    int a = conAction(act);
    if (a < 0) { conSay("unknown action"); return; }
    char p[64], s2[64], o[160]; inName(gBind[a][0], p, sizeof p); inName(gBind[a][1], s2, sizeof s2);
    snprintf(o, sizeof o, "%s: %s / %s", ACT[a].key, p, s2); conSay(o); return;
  }
  if (!(b1 || b2 || u1 || u2)) { conSay("unknown command (try help)"); return; }
  int a = conAction(act);
  if (a < 0) { conSay("unknown action"); return; }
  int slot = (b2 || u2) ? 1 : 0;
  if (u1 || u2 || !_stricmp(key, "none") || !strcmp(key, "-")) { gBind[a][slot] = -1; saveCfg(); conSay("cleared"); return; }
  int in = conInput(key);
  if (in < 0) { conSay("unknown key"); return; }
  hkBind(a, slot, in);
  char nm[64], o[160]; inName(in, nm, sizeof nm);
  snprintf(o, sizeof o, "%s %s = %s", ACT[a].key, slot ? "secondary" : "primary", nm); conSay(o);
}
// the console's keys: true while it's open (the caller then mutes everything else)
static bool conInputFrame() {
  if (gKeyHit[VK_OEM_3]) { gConOpen = !gConOpen; gKeyHit[VK_OEM_3] = false; sndSwitch(); }
  if (!gConOpen) return false;
  if (gKeyHit[VK_ESCAPE]) { gConOpen = false; gKeyHit[VK_ESCAPE] = false; return true; }
  for (char c : gTyped) {
    if (c == '`' || c == '~') continue;
    size_t n = strlen(gConLine);
    if (n + 1 < sizeof gConLine) { gConLine[n] = c; gConLine[n + 1] = 0; }
  }
  if (gKeyHit[VK_BACK]) { size_t n = strlen(gConLine); if (n) gConLine[n - 1] = 0; }
  if (gKeyHit[VK_UP] && gConLast[0]) snprintf(gConLine, sizeof gConLine, "%s", gConLast);
  if (gKeyHit[VK_RETURN] && gConLine[0]) {
    snprintf(gConLast, sizeof gConLast, "%s", gConLine);
    conRun(gConLine);
    gConLine[0] = 0;
  }
  return true;
}
static void drawConsole() {
  float u = maxf(1, floorf(gScrH / 360));
  int px = (int)(8 * u);
  MonoSize& m = monoSize(px);
  float pad = 3 * u, h = m.lineH + 2 * pad;
  static const float COL[3] = {64 / 255.0f, 1.0f, 170 / 255.0f};
  uiRect(0, 0, gScrW, h, 0, 0, 0, 1);
  char buf[160]; snprintf(buf, sizeof buf, ">: %s", gConLine);
  // (a long line scrolls: the end with the cursor stays in view)
  int fit = std::max(4, (int)((gScrW - 2 * pad) / m.adv) - 1);
  const char* show = buf; int len = (int)strlen(buf);
  if (len > fit) show = buf + (len - fit);
  monoText(pad, pad, px, show, COL);
  // a blinking block cursor after the text
  if (fmodf((float)gNow, 1.0f) < 0.5f) {
    float cx = pad + (float)strlen(show) * m.adv;
    uiRect(cx, pad, (float)m.adv, (float)m.lineH, COL[0], COL[1], COL[2], 1);
  }
  if (gConOut[0] && gNow - gConOutT < 6) {
    static const float DIM[3] = {64 / 255.0f * 0.6f, 0.6f, 170 / 255.0f * 0.6f};
    float w = (float)strlen(gConOut) * m.adv;
    float x = gScrW - pad - w;
    if (x > pad + (float)(strlen(show) + 3) * m.adv) monoText(x, pad, px, gConOut, DIM);
  }
}
static void drawOptions();  // (the OPTIONS page: after the shared panel layout below)

// goochie's logo (uploads\image.png): flat concentric rings seen at a slant, one ring per gun in the gun's colour
// (outermost SHAFT .. innermost PISTOL). Each band is the space between two ellipses: the inner one is narrower,
// flatter and sits a little higher, so a band is thickest at its sides and bottom and thin across the top, and the
// rings get thinner and closer together toward the middle. Drawn in the main menu's bottom-right corner, before the
// grain goes over everything, with no shadow.
static void drawWeaponLogo(float cx, float cy, float rx) {
  const int SEG = 72;
  const float FLAT = 0.42f;  // ellipse height / width
  V3 n = {0, 0, 1};
  for (int w = 0; w < NW; w++) {
    float k = (float)w / NW;
    float ro = rx * (1 - k * 0.86f);                     // this ring's outer half-width
    float th = rx * 0.11f * (1 - k * 0.55f);              // its thickness at the sides
    float oy = cy - rx * 0.05f * k;                       // inner rings ride slightly higher
    float rxo = ro, ryo = ro * FLAT;
    float rxi = ro - th, ryi = ro * FLAT - th * 0.45f;    // thin across the top / bottom...
    float iy = oy - th * 0.22f;                           // ...thinner on top: the inner edge rides up
    const float* c3 = WD[w].col;
    float c[4] = {c3[0], c3[1], c3[2], 1};
    for (int s = 0; s < SEG; s++) {
      float a0 = 6.2831853f * s / SEG, a1 = 6.2831853f * (s + 1) / SEG;
      V3 o0 = {cx + cosf(a0) * rxo, oy + sinf(a0) * ryo, 0}, o1 = {cx + cosf(a1) * rxo, oy + sinf(a1) * ryo, 0};
      V3 i0 = {cx + cosf(a0) * rxi, iy + sinf(a0) * ryi, 0}, i1 = {cx + cosf(a1) * rxi, iy + sinf(a1) * ryi, 0};
      pv(gUi, o0, n, c, -1, -1); pv(gUi, o1, n, c, -1, -1); pv(gUi, i1, n, c, -1, -1);
      pv(gUi, o0, n, c, -1, -1); pv(gUi, i1, n, c, -1, -1); pv(gUi, i0, n, c, -1, -1);
    }
  }
}
static float gTitleBottom = 0;  // the subtitle's lowest pixel (shadow included), drawMenu
static void drawMenu() {
  float u = maxf(1, floorf(gScrH / 360));
  // the main menu (before a match): currant #670C07, with the left and right thirds of the screen black
  // (goochie); the in-match ESC menu dims the game behind it
  if (!gInMatch) {
    float t3 = floorf(gScrW / 3);
    uiRect(0, 0, gScrW, gScrH, 0.404f, 0.047f, 0.027f, 1);
    uiRect(0, 0, t3, gScrH, UI_INK, UI_INK, UI_INK, 1);
    uiRect(gScrW - t3, 0, t3, gScrH, UI_INK, UI_INK, UI_INK, 1);
  } else uiRect(0, 0, gScrW, gScrH, UI_INK, UI_INK, UI_INK, 0.72f);  // (a dim: stays see-through)
  float cx = gScrW * 0.5f;
  float y = gScrH * 0.06f;
  {
    // goochie: the title's letters spread evenly across the red middle third: equal gaps between the letters and
    // at both ends (on the in-match menu, the same middle third)
    const char* T = "DUEL";
    float sc5 = 5 * u, x0 = floorf(gScrW / 3), x1 = gScrW - x0, sum = 0, w[4];
    for (int i = 0; i < 4; i++) { char s[2] = {T[i], 0}; w[i] = textW(s, sc5); sum += w[i]; }
    // goochie: the D-U gap a bit tighter (DU_K of the others) so it looks balanced; the rest share the space, with
    // equal margins at both ends so the word stays centred
    const float DU_K = 0.75f;
    float gap = maxf(0, (x1 - x0 - sum) / (4 + DU_K)), x = x0 + gap;
    float inkL = 0, inkR = 0;
    for (int i = 0; i < 4; i++) {
      char s[2] = {T[i], 0};
      text(floorf(x), y, sc5, s, 1.0f, 0.55f, 0.2f, 1, 0);
      float l, r, a; glyphInk(T[i], sc5, &l, &r, &a);
      if (i == 0) inkL = floorf(x) + l;
      if (i == 3) inkR = floorf(x) + r;
      x += w[i] + (i == 0 ? gap * DU_K : gap);
    }
    // goochie: "BY AHA CHEERS" under it, letter-spaced so its white pixels span exactly as wide as the title's
    // (leftmost to rightmost inked column): every character, spaces too, gets the same extra spacing, and the
    // first and last letters are pinned to the title's ink edges
    {
      const char* S = "BY AHA CHEERS";
      int n = (int)strlen(S);
      float ss = 1.4f * u, l0, r0, a0, lN, rN, aN, advSum = 0;  // (goochie: a bit larger than the small text)
      glyphInk(S[0], ss, &l0, &r0, &a0);
      glyphInk(S[n - 1], ss, &lN, &rN, &aN);
      for (int i = 0; i < n - 1; i++) { float l, r, a; glyphInk(S[i], ss, &l, &r, &a); advSum += a; }
      float spacing = ((inkR - inkL) - (advSum + rN - l0)) / (n - 1);
      int tsh = shadowLen((int)capH(sc5));
      float sy = floorf(y + capH(sc5) + tsh + 6 * u), px = inkL - l0;
      for (int i = 0; i < n; i++) {
        float l, r, a; glyphInk(S[i], ss, &l, &r, &a);
        float xi = i == n - 1 ? inkR - rN : floorf(px + 0.5f);
        if (S[i] != ' ') { char s[2] = {S[i], 0}; text(xi, sy, ss, s, 1, 1, 1, 1, 0); }
        px += a + spacing;
      }
      gTitleBottom = sy + capH(ss) + shadowLen((int)capH(ss));
    }
  }
  float pad = y;  // the title's gap to the top edge
  y = gTitleBottom + 10 * u;  // (no game / controls explanation: goochie)
  // network status lines sit under the title (not on the OPTIONS page)
  if (gNetStatus[0] && !gOptions) { text(cx, y, u, gNetStatus, 1, 0.9f, 0.5f, 1, 1); y += 12 * u; }
  if (gNetMode == NM_HOST && gLocalIPs[0] && !gOptions) { char b[200]; snprintf(b, sizeof b, "Your addresses: %s", gLocalIPs); text(cx, y, u, b, 0.7f, 0.9f, 1, 1, 1); y += 12 * u; }
  float sc = maxf(1, floorf(1.5f * u));
  gItemH = capH(sc);
  // the buttons sit at the bottom right (goochie): their letters end as far from the bottom edge as DUEL's start
  // from the top, and they end as far from the right edge
  // goochie: the line is centred across the right black third (never over the red), and its gap to the bottom edge
  // matches its gap to either side. The START list uses the same bottom line and centres each of its lines there.
  // centred on its white pixels: the first letter's leftmost inked column to the last letter's rightmost one (the
  // letters' side bearings left out)
  float sepW = 0, lineW = 0, inkL0 = 0, inkTrim = 0;
  auto measureLine = [&]() {
    sepW = capH(sc) * 1.9f; lineW = 0; inkL0 = 0; inkTrim = 0;
    const int items[4] = {MI_RESUME, MI_START, MI_OPTIONS, MI_QUIT};
    int n = 0;
    char last[96] = "";
    for (int it : items) {
      if (it == MI_RESUME && !gInMatch) continue;
      char lab[96]; menuLabel(it, lab, sizeof lab);
      if (!n) { float l, r, a; glyphInk(lab[0], sc, &l, &r, &a); inkL0 = l; }
      lineW += textW(lab, sc) + (n++ ? sepW : 0);
      snprintf(last, sizeof last, "%s", lab);
    }
    size_t L = strlen(last);
    if (L) { float l, r, a; glyphInk(last[L - 1], sc, &l, &r, &a); inkTrim = inkL0 + (a - r); }
  };
  measureLine();
  float third = floorf(gScrW / 3);
  // too wide for the black third (in a match RESUME joins the line): the letters shrink until it fits with at
  // least 8u either side, so it never reaches the red
  for (int k = 0; k < 3 && lineW - inkTrim > third - 16 * u; k++) {
    sc *= (third - 16 * u) / (lineW - inkTrim);
    measureLine();
  }
  gItemH = capH(sc);
  // goochie: centred across the red middle third, its letters' bottom as far from the bottom edge as the title's
  // top is from the top (pad)
  float cornerM = maxf(4 * u, floorf((third - (lineW - inkTrim)) * 0.5f));
  float lineR = gScrW - third - cornerM;  // the line's last white pixel
  float lineX0 = third + cornerM - inkL0;  // the pen position that puts the first white pixel at the margin
  float yBot = floorf(gScrH - pad - gItemH), xr = lineR;
  float thirdMid = gScrW - third * 0.5f;
  (void)pad;
  {
    // the eclipse in the middle of the gap between the title and the bottom line, with the title's shadow
    float titleCap = capH(5 * u);
    int sh = shadowLen((int)titleCap);
    float top = gTitleBottom, bot = yBot - gItemH * 0.8f;  // (below the title and its subtitle)
    float room = bot - top;
    if (room > 40) drawEye(cx, (top + bot) * 0.5f, gScrW / 3 * 0.62f, room * 0.78f, sh);
  }
  // goochie: the OPTIONS page keeps the title, the eclipse and the START • OPTIONS • QUIT line (OPTIONS underlined)
  // in the same spots, with its panels either side
  if (gOptions) drawOptions();
  for (int i = 0; i < MI_COUNT; i++) gItemY[i] = -1e9f;
  float tsh = gTextShadow > 0 ? (float)shadowLen((int)gItemH) : 0;
  if (!gStartMenu || gOptions) {
    // one right-aligned line, START • OPTIONS • QUIT: the dots are drawn (the font has no bullet), each a small
    // white disc centred on the capitals' height with the letters' solid down-right shadow
    float dotR = maxf(1.5f, gItemH * 0.19f);
    float total = 0; int n = 0;
    for (int i = 0; i < MI_COUNT; i++) {
      if (!menuItemShown(i)) continue;
      char lab[96]; menuLabel(i, lab, sizeof lab);
      total += textW(lab, sc) + (n ? sepW : 0); n++;
    }
    float x = floorf(lineX0);
    (void)total; (void)xr;
    auto disc = [&](float dx, float dy, float r, float g) {
      float c[4] = {g, g, g, 1}; V3 nn = {0, 0, 1};
      const int SEG = 20;
      for (int s = 0; s < SEG; s++) {
        float a0 = 6.2831853f * s / SEG, a1 = 6.2831853f * (s + 1) / SEG;
        pv(gUi, {dx, dy, 0}, nn, c, -1, -1);
        pv(gUi, {dx + cosf(a0) * r, dy + sinf(a0) * r, 0}, nn, c, -1, -1);
        pv(gUi, {dx + cosf(a1) * r, dy + sinf(a1) * r, 0}, nn, c, -1, -1);
      }
    };
    int k = 0;
    for (int i = 0; i < MI_COUNT; i++) {
      if (!menuItemShown(i)) continue;
      if (k++) {
        float dx = x + sepW * 0.5f, dy = yBot + gItemH * 0.5f;
        for (int s = 1; s <= (int)tsh; s++) disc(dx + s, dy + s, dotR, UI_INK);
        disc(dx, dy, dotR, 1);
        x += sepW;
      }
      char lab[96]; menuLabel(i, lab, sizeof lab);
      float w = textW(lab, sc);
      gItemY[i] = yBot; gItemX0[i] = x; gItemX1[i] = x + w;
      text(x, yBot, sc, lab, 1, 1, 1, 1, 0);
      // the hovered / selected one underlined (goochie); on the OPTIONS page the hovered one, else OPTIONS
      if (i == (gOptions ? (gOptLineHover >= 0 ? gOptLineHover : (int)MI_OPTIONS) : gSel)) hoverUnderline(x, yBot, sc, lab);
      x += w;
    }
  } else {
    // START's list: right-aligned on the same right edge, its last line on the same bottom line
    int n = 0;
    for (int i = 0; i < MI_COUNT; i++) n += menuItemShown(i) ? 1 : 0;
    float yy = yBot - (n - 1) * gItemH * 1.8f;
    for (int i = 0; i < MI_COUNT; i++) {
      if (!menuItemShown(i)) continue;
      char lab[96]; menuLabel(i, lab, sizeof lab);
      // (JOIN's blinking cursor is left out of the width, so the line doesn't jitter)
      char measure[96]; snprintf(measure, sizeof measure, "%s", lab);
      size_t L = strlen(measure); if (L && (measure[L - 1] == '_' || measure[L - 1] == ' ')) measure[L - 1] = 0;
      float w = textW(measure, sc);
      float fl, fr, fa, ll, lr, la;
      glyphInk(measure[0], sc, &fl, &fr, &fa);
      glyphInk(measure[strlen(measure) - 1], sc, &ll, &lr, &la);
      // goochie: right-aligned, each line's rightmost white pixel on the same column as the START • OPTIONS • QUIT
      // line's (gScrW - cornerM)
      float x = floorf(lineR - (w - (la - lr)));
      (void)fl; (void)thirdMid;
      gItemY[i] = yy; gItemX0[i] = x; gItemX1[i] = x + w;
      text(x, yy, sc, lab, 1, 1, 1, 1, 0);
      if (i == gSel) hoverLabel(x, yy, sc, measure);  // (JOIN: just the word, not the address)
      yy += gItemH * 1.8f;
    }
  }
  // the gun-colour ring logo, bottom-right of the main menu (in the black right third), before the grain.
  // goochie: hidden for now, but kept: set SHOW_WEAPON_LOGO to bring it back
  const bool SHOW_WEAPON_LOGO = false;
  if (SHOW_WEAPON_LOGO && !gInMatch) {
    float rx = 26 * u;
    drawWeaponLogo(gScrW - 14 * u - rx, gScrH - 14 * u - rx * 0.42f, rx);
  }
}

// ---- debug panels: shared layout (F1, F3) --------------------------------------------------------------------------
// goochie: the settings are sorted into groups. Each panel is an ordered list of rows (PanelRow): which column, an
// optional group heading above it (with an optional colour swatch, sw >= 0 = F1 colour index; "" = just a gap), and
// the row's id (what the panel's own label / adjust code knows it by). Up/Down walk this order; the mouse hits rows
// by id. Each column is its own dark box; the rows close up when the tallest column wouldn't fit the window.
struct PanelRow { int col; const char* head; int id; int sw; };
static int panelStep(const std::vector<PanelRow>& R, int id, int d) {
  int n = (int)R.size(), pos = 0;
  for (int k = 0; k < n; k++) if (R[k].id == id) pos = k;
  return R[(pos + d + n) % n].id;
}
template <class Label>
static void panelDraw(const std::vector<PanelRow>& R, int ncol, const char* const* titles, float w, bool lastRight,
                      Label label, float* Y, float* Xa, float* Xb, int sel) {
  float u = maxf(1, floorf(gScrH / 360)), sc = u, th = capH(sc);
  float row = th * 1.8f, head = th * 2.5f;
  float need = 0;
  int rows[4] = {}, heads[4] = {}, gaps[4] = {};
  for (auto& r : R) { rows[r.col]++; if (r.head) { if (r.head[0]) heads[r.col]++; else gaps[r.col]++; } }
  for (int c = 0; c < ncol; c++) need = maxf(need, rows[c] * row + heads[c] * head + gaps[c] * head * 0.5f);
  float room = gScrH - 16 * u - 26 * u;
  if (need > room) { float k = maxf(room / need, 1.2f / 1.8f); row *= k; head *= k; }
  float hk = head / (th * 2.5f);
  float xs[4], y = 8 * u;
  for (int c = 0; c < ncol; c++) xs[c] = 8 * u + c * (w + 6 * u);
  if (lastRight) xs[ncol - 1] = gScrW - w - 8 * u;  // (F1's colours: at the right edge, the view stays clear)
  // a column with no title puts its first group heading in the title's spot instead (OPTIONS, goochie)
  bool headUp[4] = {};
  for (int c = 0; c < ncol; c++) {
    for (auto& r : R) if (r.col == c) { headUp[c] = !titles[c] && r.head && r.head[0]; break; }
    float hgt = 16 * u + rows[c] * row + (heads[c] - (headUp[c] ? 1 : 0)) * head + gaps[c] * head * 0.5f + 8 * u;
    uiRect(xs[c], y, w, hgt, UI_INK, UI_INK, UI_INK, 1);
    barRed(xs[c], y, w, 1.5f * u);
    if (titles[c]) textRed(xs[c] + 6 * u, y + 5 * u, u, titles[c]);
  }
  float iy[4];
  for (int c = 0; c < ncol; c++) iy[c] = y + 16 * u;
  for (auto& r : R) {
    float px = xs[r.col];
    float& yy = iy[r.col];
    if (r.head && !r.head[0]) yy += head * 0.5f;
    else if (r.head && headUp[r.col]) { textRed(px + 6 * u, y + 5 * u, u, r.head); headUp[r.col] = false; }
    else if (r.head) {
      yy += th * 0.6f * hk;  // the gap stays; no separator rule (goochie)
      textRed(px + 6 * u, yy + th * 0.1f, sc, r.head);
      if (r.sw >= 0) {
        float rgb[3]; colRGB(r.sw, rgb);
        uiRect(px + w - 30 * u, yy - th * 0.15f, 24 * u, th * 1.4f, 0.8f, 0.8f, 0.8f, 1);
        uiRect(px + w - 29 * u, yy - th * 0.15f + u, 22 * u, th * 1.4f - 2 * u, rgb[0], rgb[1], rgb[2], 1);
      }
      yy += th * 1.9f * hk;
    }
    char lab[64]; label(r.id, lab, sizeof lab);
    Y[r.id] = yy; Xa[r.id] = px; Xb[r.id] = px + w;
    text(px + 6 * u, yy, sc, lab, 1, 1, 1, 1, 0);
    // hovered / selected: underlined, no colour (goochie); only the label, not its value / input (everything from
    // the double space before "< value >" or a typed field on)
    if (r.id == sel) hoverLabel(px + 6 * u, yy, sc, lab);
    yy += row;
  }
}

// ---- F1 debug menu ------------------------------------------------------------------------------------------------
// A small panel top-left. While it's open the mouse is free: click an item, or Up/Down + Enter/Left/Right. F1 closes.
// Sliders (fog, grading) step with Left/Right, the mouse wheel over them, or a click on their left/right half.
// The grading block ends with RESET GRADING (Enter / click puts every grading knob back to its default).
// A second panel to the right holds the colours (hue / saturation / brightness per colour, RESET COLOURS last).
// DBG_PRACTICE starts (or restarts) a practice match: goochie moved it here from the ESC menu
// (goochie: everything about the players, hitboxes, matcap, third person and the CHARACTER knobs, moved to F3)
// (goochie: BOT IMMORTAL moved here from F3, it's about the match, not the player model)
enum { DBG_PRACTICE, DBG_LEVEL, DBG_BOT, DBG_BOTIMM, DBG_WDEPTH, DBG_DFOG, DBG_VFOG, DBG_TSHADOW, DBG_SPEED, DBG_FPS,
       DBG_GRADE0 };
static const int DBG_GRESET = DBG_GRADE0 + NGRADE, DBG_COL0 = DBG_GRESET + 1, DBG_CRESET = DBG_COL0 + NCOLK,
                 DBG_COUNT = DBG_CRESET + 1;
static int gDbgSel = 0;
// the F1 order (goochie: sorted into groups), three columns: MATCH, WORLD (its surfaces, fog, the depth view), WORLD
// OUTLINES, HUD | COLOUR GRADING, STYLIZE, RESET GRADING | the colours at the right edge, the map's surfaces first,
// then the fogs, then the depth view's two ends
static const std::vector<PanelRow> DBG_ROWS = [] {
  std::vector<PanelRow> R;
  auto add = [&](int col, const char* h, int id, int sw = -1) { R.push_back({col, h, id, sw}); };
  add(0, "MATCH", DBG_PRACTICE); add(0, nullptr, DBG_LEVEL); add(0, nullptr, DBG_BOT); add(0, nullptr, DBG_BOTIMM);
  add(0, "WORLD", DBG_GRADE0 + GR_FLAT); add(0, nullptr, DBG_GRADE0 + GR_AO);
  add(0, nullptr, DBG_DFOG); add(0, nullptr, DBG_VFOG); add(0, nullptr, DBG_WDEPTH);
  for (int g = GR_OUTLINE; g <= GR_ODIST; g++) add(0, g == GR_OUTLINE ? "WORLD OUTLINES" : nullptr, DBG_GRADE0 + g);
  add(0, "HUD", DBG_TSHADOW); add(0, nullptr, DBG_SPEED); add(0, nullptr, DBG_FPS);
  for (int g = GR_EXPO; g <= GR_VIG; g++) add(1, g == GR_EXPO ? "COLOR GRADING" : nullptr, DBG_GRADE0 + g);
  for (int g = GR_POSTER; g <= GR_HSIZE; g++) add(1, g == GR_POSTER ? "STYLIZE" : nullptr, DBG_GRADE0 + g);
  add(1, "", DBG_GRESET);
  const int order[7] = {COL_FLOOR, COL_WALL, COL_CEIL, COL_DFOG, COL_VFOG, COL_NEAR, COL_FAR};
  for (int c : order)
    for (int k = 0; k < 3; k++) add(2, k == 0 ? COL_NAMES[c] : nullptr, DBG_COL0 + c * 3 + k, k == 0 ? c : -1);
  add(2, "", DBG_CRESET);
  return R;
}();
static float gDbgY[DBG_COUNT], gDbgXa[DBG_COUNT], gDbgXb[DBG_COUNT], gDbgH = 0;
// another level: the map, its mesh and lightmap, the bot's nav graph and the items are all rebuilt, then a fresh
// practice match starts on it
static void levelLoad(int k) {
  rendererWaitIdle();
  gLevel = k;
  gHaveMap = false;
  if (mapLoad()) { navBuild(); navLinkMoves(); }
  else { gLevel = 0; if (mapLoad()) { navBuild(); navLinkMoves(); } }
  gMapRecolour = true;
  startPractice();
  gSpawnPick = -1;
  if (gInMatch) centerMsg(LEVELS[gLevel].name);
}
static GradeKnob* dbgKnob(int i) {
  if (i >= DBG_GRADE0 && i < DBG_GRESET) return &gGrade[i - DBG_GRADE0];
  if (i >= DBG_COL0 && i < DBG_CRESET) return &gColK[i - DBG_COL0];
  return nullptr;
}
static void dbgLabel(int i, char* out, size_t n) {
  if (const GradeKnob* gk = dbgKnob(i)) {
    if (gk == &gGrade[GR_DTYPE]) { snprintf(out, n, "%s  < %s >", gk->label, DITHER_NAMES[gk->v]); return; }
    if (gk == &gGrade[GR_FLAT]) { snprintf(out, n, "%s  < %s >", gk->label, gk->v ? "ON" : "OFF"); return; }
    if (gk->mn < 0) snprintf(out, n, "%s  < %+d >", gk->label, gk->v); else snprintf(out, n, "%s  < %d >", gk->label, gk->v);
    return;
  }
  switch (i) {
    case DBG_GRESET: snprintf(out, n, "RESET GRADING"); break;
    case DBG_CRESET: snprintf(out, n, "RESET COLORS"); break;
    case DBG_PRACTICE:
      snprintf(out, n, !gInMatch ? "PRACTICE" : gNetMode == NM_OFF ? "RESTART PRACTICE" : "LEAVE ONLINE (PRACTICE)");
      break;
    case DBG_BOT: snprintf(out, n, "BOT  < %s >", BOT_NAMES[gBotMode]); break;
    case DBG_BOTIMM: snprintf(out, n, "BOT IMMORTAL  < %s >", gBotImmortal ? "ON" : "OFF"); break;
    case DBG_LEVEL: snprintf(out, n, "LEVEL  < %s >", LEVELS[gLevel].name); break;
    case DBG_WDEPTH: snprintf(out, n, "WORLD DEPTH  < %s >", gWorldDepth ? "ON" : "OFF"); break;
    case DBG_DFOG: snprintf(out, n, "DISTANCE FOG  < %d >", gDistFog); break;
    case DBG_VFOG: snprintf(out, n, "VOLUME FOG  < %d >", gVolFog); break;
    case DBG_TSHADOW: snprintf(out, n, "TEXT SHADOW  < %d >", gTextShadow); break;
    case DBG_SPEED: snprintf(out, n, "SHOW SPEED  < %s >", gShowSpeed ? "ON" : "OFF"); break;
    case DBG_FPS: snprintf(out, n, "SHOW FPS  < %s >", gShowFps ? "ON" : "OFF"); break;
  }
}
static bool dbgSlider(int i) { return i == DBG_DFOG || i == DBG_VFOG || i == DBG_TSHADOW || dbgKnob(i) != nullptr; }
// dir: -1 / +1 (a toggle flips either way)
static void dbgToggle(int i, int dir = 1) {
  if (GradeKnob* gk = dbgKnob(i)) {
    // hues wrap around
    if (gk->mx == 350)
      gk->v = (gk->v + gk->step * dir + 360) % 360;
    else
      gk->v = std::max(gk->mn, std::min(gk->mx, gk->v + gk->step * dir));
  }
  switch (i) {
    case DBG_PRACTICE:
      // start practice and drop straight into it: the menu and this panel close
      startPractice(); gInMatch = true; closeMenu(); gDbgOpen = false;
      sndSwitch();
      return;
    case DBG_BOT: menuAdjust(MI_BOT, dir); return;  // join / remove the bot and pick its skill (saves the cfg)
    case DBG_BOTIMM:
      gBotImmortal = !gBotImmortal;
      if (gBotImmortal && P[1].kind == PK_BOT && P[1].alive) P[1].health = std::max(P[1].health, 100);
      break;
    case DBG_LEVEL:
      if (gNetMode != NM_OFF) { centerMsg("LEAVE THE ONLINE GAME TO CHANGE LEVEL"); return; }
      levelLoad((gLevel + dir + NLEVELS) % NLEVELS);
      break;
    case DBG_GRESET: for (auto& gk : gGrade) gk.v = gk.def; break;
    case DBG_CRESET: for (auto& gk : gColK) gk.v = gk.def; break;
    case DBG_WDEPTH: gWorldDepth = !gWorldDepth; break;
    case DBG_SPEED: gShowSpeed = !gShowSpeed; break;
    case DBG_FPS: gShowFps = !gShowFps; break;
    case DBG_DFOG: gDistFog = std::max(0, std::min(100, gDistFog + 5 * dir)); break;
    case DBG_VFOG: gVolFog = std::max(0, std::min(100, gVolFog + 5 * dir)); break;
    case DBG_TSHADOW: gTextShadow = std::max(0, std::min(20, gTextShadow + dir)); atlasReset(); gFontDirty = true; break;
  }
  sndSwitch();
  saveCfg();
}
static void dbgInput() {
  if (gKeyHit[VK_UP]) gDbgSel = panelStep(DBG_ROWS, gDbgSel, -1);
  if (gKeyHit[VK_DOWN]) gDbgSel = panelStep(DBG_ROWS, gDbgSel, 1);
  if (gKeyHit[VK_LEFT] && gDbgSel != DBG_PRACTICE) dbgToggle(gDbgSel, -1);
  if (gKeyHit[VK_RIGHT] && gDbgSel != DBG_PRACTICE) dbgToggle(gDbgSel, 1);
  if (gKeyHit[VK_RETURN] && !dbgSlider(gDbgSel)) dbgToggle(gDbgSel);
  for (int i = 0; i < DBG_COUNT; i++)
    if (gMouseX >= gDbgXa[i] && gMouseX < gDbgXb[i] && gMouseY >= gDbgY[i] - gDbgH * 0.3f && gMouseY < gDbgY[i] + gDbgH * 1.0f) {
      gDbgSel = i;
      if (gLmbHit) {
        // the "<" / ">" step it; a click elsewhere on the row only uses a button or flips a toggle
        char lab[96]; dbgLabel(i, lab, sizeof lab);
        int a = arrowHit(lab, gDbgXa[i] + 6 * maxf(1, floorf(gScrH / 360)), maxf(1, floorf(gScrH / 360)), (float)gMouseX);
        if (a) dbgToggle(i, a); else if (!dbgSlider(i)) dbgToggle(i, 1);
        gSwallow = true;
      }
      if (gWheel) {
        // (not LEVEL: a stray scroll would reload the map)
        char lb[96]; dbgLabel(i, lb, sizeof lb);
        if (i != DBG_LEVEL && (dbgSlider(i) || hasArrows(lb))) dbgToggle(i, gWheel > 0 ? 1 : -1);
      }
    }
}
static void drawDbg() {
  float u = maxf(1, floorf(gScrH / 360));
  gDbgH = capH(u);
  static const char* const T[3] = {"DEBUG  (F1)", "GRADING", "COLORS"};
  panelDraw(DBG_ROWS, 3, T, 170 * u, true, dbgLabel, gDbgY, gDbgXa, gDbgXb, gDbgSel);
}

// ---- OPTIONS page ---------------------------------------------------------------------------------------------------
// goochie: laid out like F1's panels over the main menu: the settings in the left black third, the hotkey bindings in
// the right one, and a preview of the crosshair at the screen's centre (where it sits in a match). The mouse works
// both panels; the keyboard works the one it last touched (Tab swaps, Right on a plain row of the left panel or Left
// on a primary binding crosses over). ESC (or BACK) returns to the main menu.
// Left: PLAYER (name: type while it's picked, Backspace deletes), MOUSE, SOUND, VIDEO, GAME, CROSSHAIR (EDIT LAYER
// picks one of the 3 layers, the next rows set that layer), RESET CROSSHAIR, BACK.
static const std::vector<PanelRow> OPT_ROWS = [] {
  std::vector<PanelRow> R;
  auto add = [&](const char* h, int id) { R.push_back({0, h, id, -1}); };
  add("PLAYER", MI_NAME);
  add("MOUSE", MI_SENS);
  add("SOUND", MI_VOL);
  add("VIDEO", MI_FOV); add(nullptr, MI_FULL);
  add("GAME", MI_PHYS); add(nullptr, MI_ABIL);
  add("CROSSHAIR", MI_XLAYER);
  for (int K = 0; K < XK_N; K++) add(nullptr, MI_XK0 + K);
  add(nullptr, MI_XOUT); add(nullptr, MI_XOUTW);
  add("", MI_XRESET);
  add("", MI_BACK);
  return R;
}();
static float gOptY[MI_OPT_N], gOptXa[MI_OPT_N], gOptXb[MI_OPT_N];
static bool optSlider(int i) { return i == MI_SENS || i == MI_FOV || i == MI_VOL || i == MI_XLAYER || i == MI_XOUTW || i == MI_XOUT || (i >= MI_XK0 && i < MI_XK0 + XK_N); }
static bool optToggle(int i) { return i == MI_PHYS || i == MI_ABIL || i == MI_FULL; }
// Right: every action with its two binding slots, in groups. Up/Down picks a row, Left/Right a slot; Enter (or a
// click on a slot) waits for the next input from any device (key, mouse button, wheel, gamepad button / trigger /
// stick) and binds it there; it's taken off any other action it was on. ESC cancels the wait; Delete / Backspace
// clears the slot. RESET DEFAULTS puts every binding back.
static const std::vector<PanelRow> HK_ROWS = [] {
  std::vector<PanelRow> R;
  auto grp = [&](const char* h, std::initializer_list<int> ids) {
    bool first = true;
    for (int a : ids) { R.push_back({0, first ? h : nullptr, a, -1}); first = false; }
  };
  grp("MOVEMENT", {A_FWD, A_BACK, A_LEFT, A_RIGHT, A_JUMP, A_DASH});
  grp("GUNPLAY", {A_ATTACK1, A_ATTACK2, A_WLAST, A_WNEXT, A_WPREV});
  grp("WEAPONS", {A_W1, A_W1 + 1, A_W1 + 2, A_W1 + 3, A_W1 + 4, A_W1 + 5});
  grp("GAME", {A_SCORES, A_MENU, A_FULLSCREEN});
  // (goochie: the debug panel keys F1-F4, RESET MATCH (F5), SWITCH PHYSICS (F6) and the gamepad look aren't
  // listed; they keep their bindings, saved and loaded as before)
  R.push_back({0, "", HK_RESET, -1});
  return R;
}();
static void optClose() { gOptions = false; gHotkeys = false; gHkCap = false; gSel = MI_OPTIONS; sndSwitch(); }
// the hotkeys panel's input; kb: it has the keyboard this frame
static void hkInput(bool kb) {
  if (gHkCap) {
    if (++gHkCapFrames < 2) return;
    if (gKeyHit[VK_ESCAPE]) { gHkCap = false; sndSwitch(); gKeyHit[VK_ESCAPE] = false; return; }
    for (int in = 1; in < IN_N; in++)
      if (inHit(in)) { hkBind(gHkSel, gHkCol, in); gHkCap = false; sndSwitch(); gSwallow = true; return; }
    return;
  }
  auto activate = [&]() {
    if (gHkSel < A_N) { gHkCap = true; gHkCapFrames = 0; }
    else if (gHkSel == HK_RESET) { bindDefaults(); saveCfg(); }
    sndSwitch();
  };
  if (kb) {
    if (gKeyHit[VK_UP]) { gHkSel = panelStep(HK_ROWS, gHkSel, -1); sndSwitch(); }
    if (gKeyHit[VK_DOWN]) { gHkSel = panelStep(HK_ROWS, gHkSel, 1); sndSwitch(); }
    // goochie: the menu only edits the primary slot (the secondary is the console's: bind2); Right crosses over to
    // the settings panel
    gHkCol = 0;
    if (gKeyHit[VK_RIGHT]) { gHotkeys = false; sndSwitch(); }
    if ((gKeyHit[VK_DELETE] || gKeyHit[VK_BACK]) && gHkSel < A_N) { gBind[gHkSel][gHkCol] = -1; saveCfg(); sndSwitch(); }
    if (gKeyHit[VK_RETURN]) activate();
  }
  // the mouse: hovering a row picks it (and, over a slot, the slot) and gives this panel the keyboard
  static int lastMX = -1, lastMY = -1;
  bool moved = gMouseX != lastMX || gMouseY != lastMY;
  lastMX = gMouseX; lastMY = gMouseY;
  int hover = -1;
  if (gMouseX >= gHkX[0] - 6 * maxf(1, floorf(gScrH / 360)) && gMouseX < gHkX[3])
    for (auto& r : HK_ROWS) if (gMouseY >= gHkY[r.id] - gHkRow * 0.25f && gMouseY < gHkY[r.id] + gHkRow * 0.75f) hover = r.id;
  if (hover >= 0 && moved) { gHkSel = hover; gHotkeys = true; gHkCol = 0; }
  if (gLmbHit && hover >= 0) {
    gHkSel = hover; gHotkeys = true; gHkCol = 0;
    if (hover >= A_N || gMouseX >= gHkX[1]) activate();
  }
}
static void optInput() {
  if (gHkCap) { hkInput(true); return; }
  if (gKeyHit[VK_ESCAPE]) { optClose(); return; }
  // the START • OPTIONS • QUIT line stays live here: hovering underlines (gOptLineHover), START / QUIT / RESUME
  // leave the page and do their thing
  gOptLineHover = -1;
  for (int i : {(int)MI_RESUME, (int)MI_START, (int)MI_OPTIONS, (int)MI_QUIT}) {
    if (!menuItemShown(i)) continue;
    if (gMouseY >= gItemY[i] - gItemH * 0.4f && gMouseY < gItemY[i] + gItemH * 1.4f &&
        gMouseX >= gItemX0[i] - gItemH * 0.5f && gMouseX < gItemX1[i] + gItemH * 0.5f) {
      gOptLineHover = i;
      if (gLmbHit && i != MI_OPTIONS) {
        gOptions = false; gHotkeys = false; gSwallow = true; gOptLineHover = -1;
        menuActivate(i);
        return;
      }
    }
  }
  if (gKeyHit[VK_TAB]) { gHotkeys = !gHotkeys; sndSwitch(); }
  bool kb = !gHotkeys;  // (who has the keyboard is settled before either panel moves it)
  hkInput(!kb);
  if (gHkCap) return;
  if (kb) {
    if (gKeyHit[VK_UP]) { gOptSel = panelStep(OPT_ROWS, gOptSel, -1); sndSwitch(); }
    if (gKeyHit[VK_DOWN]) { gOptSel = panelStep(OPT_ROWS, gOptSel, 1); sndSwitch(); }
    bool adj = optSlider(gOptSel) || optToggle(gOptSel);
    if (gKeyHit[VK_LEFT]) { if (adj) menuAdjust(gOptSel, -1); else { gHotkeys = true; sndSwitch(); } }
    if (gKeyHit[VK_RIGHT] && adj) menuAdjust(gOptSel, 1);
    if (gKeyHit[VK_RETURN] && !optSlider(gOptSel)) menuActivate(gOptSel);
    if (gOptSel == MI_NAME) {
      bool ch = false;
      for (char c : gTyped) {
        if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
        if (((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || c == '-' || c == '_' || c == '.') && strlen(gName) < 15) {
          size_t n = strlen(gName); gName[n] = c; gName[n + 1] = 0; ch = true;
        }
      }
      if (gKeyHit[VK_BACK]) { size_t n = strlen(gName); if (n) { gName[n - 1] = 0; ch = true; } }
      if (ch) saveCfg();
    }
  }
  // the mouse over the left panel: hovering picks a row (and gives it the keyboard); a click steps a slider (its
  // left half down, right half up) or uses the row; the wheel steps the slider under it
  static int lastMX = -1, lastMY = -1;
  bool moved = gMouseX != lastMX || gMouseY != lastMY;
  lastMX = gMouseX; lastMY = gMouseY;
  float h = capH(maxf(1, floorf(gScrH / 360)));
  for (auto& r : OPT_ROWS) {
    int i = r.id;
    if (!(gMouseX >= gOptXa[i] && gMouseX < gOptXb[i] && gMouseY >= gOptY[i] - h * 0.3f && gMouseY < gOptY[i] + h * 1.0f)) continue;
    if (moved) { gOptSel = i; gHotkeys = false; }
    if (gLmbHit) {
      gOptSel = i; gHotkeys = false; gSwallow = true;
      char lab[96]; menuLabel(i, lab, sizeof lab);
      float uu = maxf(1, floorf(gScrH / 360));
      int a = arrowHit(lab, gOptXa[i] + 6 * uu, uu, (float)gMouseX);
      if (a) menuAdjust(i, a);
      else if (!optSlider(i) && i != MI_NAME) menuActivate(i);
      if (!gOptions) return;
    }
    if (gWheel && (optSlider(i) || optToggle(i))) menuAdjust(i, gWheel > 0 ? 1 : -1);
  }
}
static void drawHotkeyPanel(float x, float w) {
  float u = maxf(1, floorf(gScrH / 360));
  int nr = (int)HK_ROWS.size(), nh = 0, ng = 0;
  for (auto& r : HK_ROWS) if (r.head) { if (r.head[0]) nh++; else ng++; }
  // the text shrinks (never grows) until the three columns fit the panel's width and every row its height; the
  // columns are as wide as their widest entry
  // goochie: one binding column (the secondary slots are set from the console, bind2)
  float wl = 0, wa = 0;
  for (auto& r : HK_ROWS) {
    if (r.id >= A_N) continue;
    wl = maxf(wl, textW(ACT[r.id].label, u));
    char nm[64];
    inName(gBind[r.id][0], nm, sizeof nm); wa = maxf(wa, textW(nm, u));
  }
  wa = maxf(wa, textW("PRESS...", u));
  float gapX = 8 * u;
  float fitW = (w - 12 * u - gapX) / (wl + wa);
  // goochie: every group is its own dark box with the panels' red bar and red title along its top (the first one
  // also names the two binding columns), stacked down the right third
  const float BOX_TOP = 16 * u, BOX_BOT = 3 * u, BETWEEN = 6 * u;
  float fixed = nh * (BOX_TOP + BOX_BOT) + (nh - 1) * BETWEEN;
  float th1 = capH(u), room = gScrH - 16 * u - fixed;
  float fitH = room / (nr * th1 * 1.6f + ng * th1 * 0.9f);
  float sc = u * clampf(minf(fitW, fitH), 0.55f, 1.0f), k = sc / u, th = capH(sc);
  // (rows spread out into whatever height is left, up to F1's spacing)
  float row = th * clampf((room - ng * th * 0.9f) / (nr * th), 1.5f, 1.9f);
  gHkRow = row;
  // (the binding column starts at the panel's middle when there's room, so short labels don't crowd it)
  gHkX[0] = x + 6 * u; gHkX[1] = maxf(gHkX[0] + wl * k + gapX, x + w * 0.5f); gHkX[2] = gHkX[3] = x + w;
  bool blink = fmodf((float)gNow, 0.8f) < 0.4f;
  float y = 8 * u, top = -1, iy = 0;
  auto closeBox = [&]() {
    if (top < 0) return;
    float bot = iy + BOX_BOT;
    uiRect(x, top, w, bot - top, UI_INK, UI_INK, UI_INK, 1);
    barRed(x, top, w, 1.5f * u);
    y = bot + BETWEEN;
  };
  for (auto& r : HK_ROWS) {
    if (r.head && r.head[0]) {
      bool first = top < 0;
      closeBox();
      top = y;
      textRed(gHkX[0], top + 5 * u, u, r.head);
      (void)first;
      iy = top + BOX_TOP;
    } else if (r.head) iy += th * 0.9f;
    int i = r.id;
    gHkY[i] = iy;
    bool sel = gHotkeys && i == gHkSel;
    if (i < A_N) {
      text(gHkX[0], iy, sc, ACT[i].label, 1, 1, 1, 1, 0);
      // goochie: the hovered row underlines its label, never the bindings
      if (sel && !gHkCap) hoverUnderline(gHkX[0], iy, sc, ACT[i].label);
      for (int c = 0; c < 1; c++) {
        char nm[64];
        bool cap = gHkCap && i == gHkSel && c == gHkCol;
        if (cap) snprintf(nm, sizeof nm, "%s", blink ? "PRESS..." : "");
        else inName(gBind[i][c], nm, sizeof nm);
        bool none = gBind[i][c] < 0 && !cap;
        if (none) snprintf(nm, sizeof nm, "-");
        float g = none ? 0.45f : 1.0f;
        text(gHkX[1 + c], iy, sc, nm, g, g, g, 1, 0);
      }
    } else {
      text(gHkX[0], iy, sc, "RESET DEFAULTS", 1, 1, 1, 1, 0);
      if (sel) hoverUnderline(gHkX[0], iy, sc, "RESET DEFAULTS");
    }
    iy += row;
  }
  closeBox();
}
static void drawOptions() {
  float u = maxf(1, floorf(gScrH / 360));
  float w = floorf(gScrW / 3) - 16 * u;
  // goochie: the hotkeys on the left, the settings on the right, no OPTIONS title (the first group's heading sits
  // in the title spot, like the hotkey boxes)
  static const char* const T[1] = {nullptr};
  panelDraw(OPT_ROWS, 1, T, w, true, menuLabel, gOptY, gOptXa, gOptXb, gHotkeys ? -1 : gOptSel);
  drawHotkeyPanel(8 * u, w);
  // goochie: the crosshair preview is a world-grey disc in the settings panel, beside the CROSSHAIR rows: its top
  // level with the top of EDIT LAYER's letters, its bottom with the bottom of COLOUR's, and its right edge as far
  // in from the panel's right edge as the rows are from its left. No title or border: the main menu title's long
  // solid shadow down-right instead, in the menu red, as long as the title's.
  float top = gOptY[MI_XLAYER], bot = gOptY[MI_XK0 + XK_COL] + capH(u);
  float D = floorf(bot - top), r = D * 0.5f;
  float pr = gScrW - 8 * u;  // the panel's right edge
  // goochie: centred across the pocket between the longest of the rows beside it (EDIT LAYER .. COLOUR) and the
  // panel's right edge
  float rowsR = 0;
  for (int i = MI_XLAYER; i <= MI_XK0 + XK_COL; i++) {
    char lab[96]; menuLabel(i, lab, sizeof lab);
    rowsR = maxf(rowsR, gOptXa[i] + 6 * u + textW(lab, u));
  }
  float ccx = floorf((rowsR + pr) * 0.5f), ccy = top + r;
  auto disc = [&](float dx, float dy, const float* c3) {
    float c[4] = {c3[0], c3[1], c3[2], 1}; V3 nn = {0, 0, 1};
    const int SEG = 64;
    for (int s = 0; s < SEG; s++) {
      float a0 = 6.2831853f * s / SEG, a1 = 6.2831853f * (s + 1) / SEG;
      pv(gUi, {dx, dy, 0}, nn, c, -1, -1);
      pv(gUi, {dx + cosf(a0) * r, dy + sinf(a0) * r, 0}, nn, c, -1, -1);
      pv(gUi, {dx + cosf(a1) * r, dy + sinf(a1) * r, 0}, nn, c, -1, -1);
    }
  };
  int sh = gTextShadow > 0 ? shadowLen((int)capH(5 * u)) / 2 : 0;  // (goochie: half the title's)
  for (int s = sh; s >= 1; s--) disc(ccx + s, ccy + s, MENU_RED);
  const float GREY[3] = {0.55f, 0.55f, 0.55f};
  disc(ccx, ccy, GREY);
  xhDraw(floorf(ccx), floorf(ccy), false);
}
// ---- F2 weapon tuning panel ---------------------------------------------------------------------------------------
// Two columns of knobs (LASER .. GRENADE on the left, the rest on the right), RESET WEAPONS last. Up/Down picks,
// Left/Right steps (hold Ctrl for 10 steps), the wheel or a click on a row's left/right half steps too. Changes
// apply at once and are saved to the cfg. F2 or ESC closes it.
static bool gWpnOpen = false;
static int gWpnSel = 0;
static const int WPN_COUNT = NWT + 1;  // + RESET WEAPONS
static float gWpnY[WPN_COUNT], gWpnXa[WPN_COUNT], gWpnXb[WPN_COUNT];
static void wpnLabel(int i, char* out, size_t n) {
  if (i == NWT) { snprintf(out, n, "RESET WEAPONS"); return; }
  const WTune& t = gWT[i];
  if (t.step >= 1) snprintf(out, n, "%s  < %.0f >", t.label, *t.v);
  else if (t.step >= 0.01f) snprintf(out, n, "%s  < %.2f >", t.label, *t.v);
  else snprintf(out, n, "%s  < %.3f >", t.label, *t.v);
}
static void wpnAdjust(int i, int dir) {
  if (i == NWT) { for (auto& t : gWT) *t.v = t.def; }
  else {
    WTune& t = gWT[i];
    float v = *t.v + t.step * dir;
    v = roundf(v / t.step) * t.step;  // no drift from adding small steps
    *t.v = clampf(v, t.lo, t.hi);
  }
  wtSync();
  if (P[0].ammo[W_PISTOL] > pistolMag()) P[0].ammo[W_PISTOL] = pistolMag();
  if (P[1].ammo[W_PISTOL] > pistolMag()) P[1].ammo[W_PISTOL] = pistolMag();
  sndSwitch();
  saveCfg();
}
static void wpnInput() {
  int mult = gKeys[VK_CONTROL] ? 10 : 1;
  if (gKeyHit[VK_UP]) gWpnSel = (gWpnSel + WPN_COUNT - 1) % WPN_COUNT;
  if (gKeyHit[VK_DOWN]) gWpnSel = (gWpnSel + 1) % WPN_COUNT;
  if (gKeyHit[VK_LEFT] && gWpnSel < NWT) wpnAdjust(gWpnSel, -mult);
  if (gKeyHit[VK_RIGHT] && gWpnSel < NWT) wpnAdjust(gWpnSel, mult);
  if (gKeyHit[VK_RETURN] && gWpnSel == NWT) wpnAdjust(NWT, 0);
  float h = capH(maxf(1, floorf(gScrH / 360)));
  for (int i = 0; i < WPN_COUNT; i++)
    if (gMouseX >= gWpnXa[i] && gMouseX < gWpnXb[i] && gMouseY >= gWpnY[i] - h * 0.3f && gMouseY < gWpnY[i] + h * 1.0f) {
      gWpnSel = i;
      if (gLmbHit) {
        char lab[96]; wpnLabel(i, lab, sizeof lab);
        float uu = maxf(1, floorf(gScrH / 360));
        int a = arrowHit(lab, gWpnXa[i] + 6 * uu, uu, (float)gMouseX);
        if (a) wpnAdjust(i, a * mult); else if (i >= NWT) wpnAdjust(i, mult);
        gSwallow = true;
      }
      if (gWheel && i < NWT) wpnAdjust(i, (gWheel > 0 ? 1 : -1) * mult);
    }
}
static void drawWpn() {
  float u = maxf(1, floorf(gScrH / 360));
  float w = 150 * u, sc = u, th = capH(sc);
  // split before the RICOCHET PLASMA heading
  int split = 0;
  for (int i = 0; i < NWT; i++) if (gWT[i].head && !strcmp(gWT[i].head, "RICOCHET PLASMA")) split = i;
  auto rowsOf = [&](int a, int b) { int r = 0, hd = 0; for (int i = a; i < b; i++) { r++; if (i < NWT && gWT[i].head) hd++; } return std::make_pair(r, hd); };
  float row = th * 1.8f, head = th * 2.5f;
  {
    auto L = rowsOf(0, split), R = rowsOf(split, WPN_COUNT);
    float need = maxf(L.first * row + L.second * head, R.first * row + R.second * head + head), room = gScrH - 16 * u - 26 * u;
    if (need > room) { float k = maxf(room / need, 1.2f / 1.8f); row *= k; head *= k; }
  }
  float xs[2] = {8 * u, 8 * u + w + 6 * u}, y = 8 * u;
  for (int c = 0; c < 2; c++) {
    auto rc = rowsOf(c ? split : 0, c ? WPN_COUNT : split);
    float hgt = 16 * u + rc.first * row + rc.second * head + (c ? head * 0.5f : 0) + 8 * u;
    uiRect(xs[c], y, w, hgt, UI_INK, UI_INK, UI_INK, 1);
    barRed(xs[c], y, w, 1.5f * u);
  }
  textRed(xs[0] + 6 * u, y + 5 * u, u, "WEAPONS  (F2)");
  text(xs[1] + 6 * u, y + 5 * u, u, "CTRL = x10", 0.6f, 0.6f, 0.6f, 1, 0);
  float iy = y + 16 * u;
  for (int i = 0; i < WPN_COUNT; i++) {
    int c = i >= split ? 1 : 0;
    float px = xs[c];
    if (i == split) iy = y + 16 * u;
    const char* hd = i < NWT ? gWT[i].head : nullptr;
    if (i == NWT) iy += head * 0.5f;
    if (hd) {
      iy += th * 0.6f * (head / (th * 2.5f));
      textRed(px + 6 * u, iy + th * 0.1f, sc, hd);
      iy += th * 1.9f * (head / (th * 2.5f));
    }
    char lab[64]; wpnLabel(i, lab, sizeof lab);
    gWpnY[i] = iy; gWpnXa[i] = px; gWpnXb[i] = px + w;
    text(px + 6 * u, iy, sc, lab, 1, 1, 1, 1, 0);
    if (i == gWpnSel) hoverLabel(px + 6 * u, iy, sc, lab);
    iy += row;
  }
}
// ---- F3 player panel ----------------------------------------------------------------------------------------------
// goochie: everything about the players in one place, in groups (see PL_ROWS), RESET CHARACTER last. Same controls as F1 / F2 (Up/Down, Left/Right or Enter, click a row's halves, wheel). F3 or ESC closes it.
static bool gPlrOpen = false;
static int gPlrSel = 0;
enum { PL_THIRD, PL_MATCAP, PL_HITBOX, PL_ZAPHZ, PL_ZAPINV, PL_TRAILTIME, PL_TRAIL0 };
static const int PL_CH0 = PL_TRAIL0 + TRAIL_N, PL_CHRESET = PL_CH0 + NCHARK, PL_COUNT = PL_CHRESET + 1;
static float gPlrY[PL_COUNT], gPlrXa[PL_COUNT], gPlrXb[PL_COUNT];
// the F3 order (goochie: sorted into groups), two columns: VIEW, MODEL, GUN IN HAND, HITBOX | TRAILS, SHAFT HIT
// (the flicker, the inverted body and the zig-zags), DEATH (gibs, bones), RESET CHARACTER
static const std::vector<PanelRow> PL_ROWS = [] {
  std::vector<PanelRow> R;
  auto add = [&](int col, const char* h, int id) { R.push_back({col, h, id, -1}); };
  auto ch = [&](int col, const char* h, int a, int b) { for (int k = a; k <= b; k++) add(col, k == a ? h : nullptr, PL_CH0 + k); };
  add(0, "VIEW", PL_THIRD); add(0, nullptr, PL_MATCAP); add(0, nullptr, PL_HITBOX);
  ch(0, "MODEL", 0, 4); ch(0, nullptr, 9, 10);  // forward / right / up / width / height, enemy hue, shadow
  ch(0, "GUN IN HAND", CHK_GUN, CHK_GUN + 2);
  ch(0, "HITBOX", 5, 7);
  add(1, "TRAILS", PL_TRAILTIME);
  for (int t = 0; t < TRAIL_N; t++) add(1, nullptr, PL_TRAIL0 + t);
  add(1, "SHAFT HIT", PL_ZAPHZ); add(1, nullptr, PL_ZAPINV);
  ch(1, nullptr, 11, CHK_ZZ_PATH);  // the zig-zags
  ch(1, "DEATH", 8, 8); ch(1, nullptr, CHK_GUN + 3, CHK_GUN + 3);  // gib fade, shaft bones hold
  add(1, "", PL_CHRESET);
  return R;
}();
static void plrLabel(int i, char* out, size_t n) {
  if (i >= PL_CH0 && i < PL_CHRESET) {
    const GradeKnob& gk = gCharK[i - PL_CH0];
    int ck = i - PL_CH0;
    if (ck == CHK_ZZ_LINE || ck == CHK_ZZ_FILL) {
      snprintf(out, n, "%s  < %s >", gk.label, ZAP_PAL[std::max(0, std::min(ZAP_NPAL - 1, gk.v))].name);
      return;
    }
    if (ck == CHK_ZZ_ALGO) { snprintf(out, n, "%s  < %s >", gk.label, gk.v ? "BY ANGLE (OLD)" : "ALONG OUTLINE"); return; }
    if (ck == CHK_ZZ_PATH) { snprintf(out, n, "%s  < %s >", gk.label, gk.v ? "FILL EDGE" : "EVERY RING"); return; }
    if (gk.mn < 0) snprintf(out, n, "%s  < %+d >", gk.label, gk.v); else snprintf(out, n, "%s  < %d >", gk.label, gk.v);
    return;
  }
  if (i >= PL_TRAIL0 && i < PL_CH0) { snprintf(out, n, "%s  < %s >", TRAIL_NAME[i - PL_TRAIL0], gTrailOn[i - PL_TRAIL0] ? "ON" : "OFF"); return; }
  switch (i) {
    case PL_THIRD: snprintf(out, n, "THIRD PERSON  < %s >", gThird ? "ON" : "OFF"); break;
    case PL_MATCAP: snprintf(out, n, "MATCAP  < %s >", gMatcap ? "ON" : "OFF"); break;
    case PL_HITBOX: snprintf(out, n, "HITBOXES  < %s >", gDbgHitbox ? "ON" : "OFF"); break;
    case PL_ZAPHZ: snprintf(out, n, "SKELETON FLICKER  < %d FRAME%s >", gZapFrames, gZapFrames == 1 ? "" : "S"); break;
    case PL_ZAPINV: snprintf(out, n, "INVERTED BODY  < %s >", gZapInvert ? "ON" : "OFF"); break;
    case PL_TRAILTIME: snprintf(out, n, "TRAIL TIME  < %.2f S >", FT_LIFE); break;
    case PL_CHRESET: snprintf(out, n, "RESET CHARACTER"); break;
  }
}
static bool plrSlider(int i) { return (i >= PL_CH0 && i < PL_CHRESET) || i == PL_TRAILTIME || i == PL_ZAPHZ; }
static void plrAdjust(int i, int dir) {
  if (i == PL_ZAPHZ) gZapFrames = std::max(ZAP_FRAMES_MIN, std::min(ZAP_FRAMES_MAX, gZapFrames + dir));
  else if (i == PL_TRAILTIME) FT_LIFE = clampf(roundf((FT_LIFE + 0.05f * dir) * 20) / 20, 0.05f, FT_LIFE_MAX);
  else if (plrSlider(i)) {
    GradeKnob& gk = gCharK[i - PL_CH0];
    int ck = i - PL_CH0;
    if (gk.mx == 350) gk.v = (gk.v + gk.step * dir + 360) % 360;  // hues wrap around
    else if (ck == CHK_ZZ_LINE || ck == CHK_ZZ_FILL) gk.v = (gk.v + dir + ZAP_NPAL) % ZAP_NPAL;  // colours wrap too
    else if (ck == CHK_ZZ_ALGO || ck == CHK_ZZ_PATH) gk.v = gk.v ? 0 : 1;
    else gk.v = std::max(gk.mn, std::min(gk.mx, gk.v + gk.step * dir));
  } else if (i >= PL_TRAIL0 && i < PL_CH0) gTrailOn[i - PL_TRAIL0] = !gTrailOn[i - PL_TRAIL0];
  else switch (i) {
    case PL_THIRD: gThird = !gThird; break;
    case PL_MATCAP: gMatcap = !gMatcap; break;
    case PL_HITBOX: gDbgHitbox = !gDbgHitbox; break;
    case PL_ZAPINV: gZapInvert = !gZapInvert; break;
    case PL_CHRESET: for (auto& gk : gCharK) gk.v = gk.def; break;
  }
  sndSwitch();
  saveCfg();
}
static void plrInput() {
  if (gKeyHit[VK_UP]) gPlrSel = panelStep(PL_ROWS, gPlrSel, -1);
  if (gKeyHit[VK_DOWN]) gPlrSel = panelStep(PL_ROWS, gPlrSel, 1);
  if (gKeyHit[VK_LEFT]) plrAdjust(gPlrSel, -1);
  if (gKeyHit[VK_RIGHT]) plrAdjust(gPlrSel, 1);
  if (gKeyHit[VK_RETURN] && !plrSlider(gPlrSel)) plrAdjust(gPlrSel, 1);
  float h = capH(maxf(1, floorf(gScrH / 360)));
  for (int i = 0; i < PL_COUNT; i++)
    if (gMouseX >= gPlrXa[i] && gMouseX < gPlrXb[i] && gMouseY >= gPlrY[i] - h * 0.3f && gMouseY < gPlrY[i] + h * 1.0f) {
      gPlrSel = i;
      if (gLmbHit) {
        char lab[96]; plrLabel(i, lab, sizeof lab);
        float uu = maxf(1, floorf(gScrH / 360));
        int a = arrowHit(lab, gPlrXa[i] + 6 * uu, uu, (float)gMouseX);
        if (a) plrAdjust(i, a); else if (!plrSlider(i)) plrAdjust(i, 1);
        gSwallow = true;
      }
      if (gWheel) { char lb[96]; plrLabel(i, lb, sizeof lb); if (plrSlider(i) || hasArrows(lb)) plrAdjust(i, gWheel > 0 ? 1 : -1); }
    }
}
static void drawPlr() {
  float u = maxf(1, floorf(gScrH / 360));
  static const char* const T[2] = {"PLAYER  (F3)", nullptr};
  panelDraw(PL_ROWS, 2, T, 170 * u, false, plrLabel, gPlrY, gPlrXa, gPlrXb, gPlrSel);
}
// ---- F4 skeleton panel --------------------------------------------------------------------------------------------
// goochie's human skeleton (skel.h) fitted into the player model: front, side and top views (orthographic), the model
// in its bind pose with the skeleton always drawn over it. Pick a joint (BONE row, or click it in a view) and adjust
// its position (model frame: X its left, Y up, Z forward), rotation (degrees, the joint's own axes) and scale per
// axis. Left/Right or the wheel step a value (Shift: fine steps); drag a joint in a view to move it; wheel over a view
// zooms there, right drag pans. Everything is saved to duel.cfg. F4 or ESC closes it.
static bool gSkOpen = false;
static int gSkSel = 0, gSkBone = -1, gSkModel = 0;
static bool gSkMesh = true;
enum { SK_BONE, SK_PX, SK_PY, SK_PZ, SK_RX, SK_RY, SK_RZ, SK_SX, SK_SY, SK_SZ, SK_RESETBONE, SK_MODEL, SK_MESHROW, SK_RESETALL, SK_COUNT };
static float gSkY[SK_COUNT], gSkXa[SK_COUNT], gSkXb[SK_COUNT];
static SkView gSkV[3];
static float gSkZoom[3] = {1, 1, 1};
static float gSkPanX[3] = {0, 0, 0}, gSkPanY[3] = {0, 0, 0};
static int gSkDrag = -1, gSkPan = -1;  // the view being dragged in (a joint) / panned
static int gSkLastX = 0, gSkLastY = 0;
static void skFirstBone() {
  if (gSkBone >= 0 && gSkBone < (int)gSkJ.size() && gSkJ[gSkBone].parent >= 0) return;
  gSkBone = skFind("LeftForeArm");
  if (gSkBone < 0) gSkBone = gSkJ.size() > 1 ? 1 : -1;
}
static void skLabel(int i, char* out, size_t n) {
  const SkJ* J = gSkBone >= 0 && gSkBone < (int)gSkJ.size() ? &gSkJ[gSkBone] : nullptr;
  switch (i) {
    case SK_BONE: snprintf(out, n, "BONE  < %s >", J ? J->key : "-"); break;
    case SK_PX: case SK_PY: case SK_PZ: snprintf(out, n, "POS %c  < %+.2f >", "XYZ"[i - SK_PX], J ? comp(J->dp, i - SK_PX) : 0.0f); break;
    case SK_RX: case SK_RY: case SK_RZ: snprintf(out, n, "ROT %c  < %+.0f >", "XYZ"[i - SK_RX], J ? comp(J->rot, i - SK_RX) : 0.0f); break;
    case SK_SX: case SK_SY: case SK_SZ: snprintf(out, n, "SCALE %c  < %.0f%% >", "XYZ"[i - SK_SX], J ? comp(J->scl, i - SK_SX) * 100 : 100.0f); break;
    case SK_RESETBONE: snprintf(out, n, "RESET BONE"); break;
    case SK_MODEL: snprintf(out, n, "MODEL  < %s >", gSkModel == 0 ? "SOLID" : gSkModel == 1 ? "GHOST" : "OFF"); break;
    case SK_MESHROW: snprintf(out, n, "SKELETON  < %s >", gSkMesh ? "MESH" : "LINES"); break;
    case SK_RESETALL: snprintf(out, n, "RESET ALL"); break;
  }
}
static bool skSlider(int i) { return i >= SK_BONE && i <= SK_SZ; }
static void skAdjust(int i, int dir, bool save = true) {
  bool fine = gKeys[VK_SHIFT];
  SkJ* J = gSkBone >= 0 && gSkBone < (int)gSkJ.size() ? &gSkJ[gSkBone] : nullptr;
  if (i == SK_BONE) {
    int n = (int)gSkJ.size();
    for (int k = 0; k < n; k++) {
      gSkBone = ((gSkBone < 0 ? 0 : gSkBone) + dir + n) % n;
      if (gSkJ[gSkBone].parent >= 0) break;
    }
  } else if (J && i >= SK_PX && i <= SK_PZ) {
    float st = fine ? 0.05f : 0.25f, v = comp(J->dp, i - SK_PX) + st * dir;
    setComp(J->dp, i - SK_PX, clampf(roundf(v / 0.05f) * 0.05f, -200, 200));
  } else if (J && i >= SK_RX && i <= SK_RZ) {
    float v = comp(J->rot, i - SK_RX) + (fine ? 1 : 5) * dir;
    if (v > 180) v -= 360;
    if (v < -180) v += 360;
    setComp(J->rot, i - SK_RX, roundf(v));
  } else if (J && i >= SK_SX && i <= SK_SZ) {
    float v = roundf(comp(J->scl, i - SK_SX) * 100) + (fine ? 1 : 5) * dir;
    setComp(J->scl, i - SK_SX, clampf(v, 1, 1000) / 100);
  } else if (J && i == SK_RESETBONE) skDefault(*J);
  else if (i == SK_MODEL) gSkModel = (gSkModel + (dir > 0 ? 1 : 2)) % 3;
  else if (i == SK_MESHROW) gSkMesh = !gSkMesh;
  else if (i == SK_RESETALL) for (auto& j : gSkJ) skDefault(j);
  sndSwitch();
  if (save) saveCfg();
}
// the three views' rectangles and projections (zoom / pan per view; one base scale so they all match)
static void skLayout() {
  float u = maxf(1, floorf(gScrH / 360));
  float x0 = 186 * u, y0 = 8 * u, W = gScrW - x0 - 8 * u, H = gScrH - 16 * u, gap = 4 * u;
  float vw = (W - 2 * gap) / 3;
  const V3 S = gSkAx[0], U = gSkAx[1], F = gSkAx[2];
  // front: looking at the face; side: from the model's right (facing right); top: from above, forward up the screen
  const V3 R[3] = {S, F, -S}, Up[3] = {U, U, F}, D[3] = {-F, S, -U};
  V3 lo = {1e9f, 1e9f, 1e9f}, hi = {-1e9f, -1e9f, -1e9f};
  const Model& m = gModel;
  for (uint32_t i = 0; i < m.nv; i++) {
    V3 p = {m.pos[i * 3], m.pos[i * 3 + 1], m.pos[i * 3 + 2]};
    float a = dot(p, S), b = dot(p, U), c = dot(p, F);
    lo = {minf(lo.x, a), minf(lo.y, b), minf(lo.z, c)}; hi = {maxf(hi.x, a), maxf(hi.y, b), maxf(hi.z, c)};
  }
  if (!m.nv) { lo = {-30, 0, -30}; hi = {30, 70, 30}; }
  V3 mid = (lo + hi) * 0.5f, ext = hi - lo;
  V3 ctr = S * mid.x + U * mid.y + F * mid.z;
  float ex[3] = {ext.x, ext.z, ext.x}, ey[3] = {ext.y, ext.y, ext.z};
  float base = 1e9f;
  for (int k = 0; k < 3; k++) base = minf(base, minf(vw * 0.88f / maxf(ex[k], 1), (H - 14 * u) * 0.88f / maxf(ey[k], 1)));
  for (int k = 0; k < 3; k++) {
    SkView& v = gSkV[k];
    v.x = x0 + k * (vw + gap); v.y = y0; v.w = vw; v.h = H;
    v.right = R[k]; v.up = Up[k]; v.dir = D[k];
    v.sc = base * gSkZoom[k];
    v.c = ctr + R[k] * gSkPanX[k] + Up[k] * gSkPanY[k];
  }
}
static int skViewAt(float mx, float my) {
  for (int k = 0; k < 3; k++) if (mx >= gSkV[k].x && mx < gSkV[k].x + gSkV[k].w && my >= gSkV[k].y && my < gSkV[k].y + gSkV[k].h) return k;
  return -1;
}
static void skInput() {
  skFirstBone();
  skLayout();
  if (gKeyHit[VK_UP]) gSkSel = (gSkSel + SK_COUNT - 1) % SK_COUNT;
  if (gKeyHit[VK_DOWN]) gSkSel = (gSkSel + 1) % SK_COUNT;
  if (gKeyHit[VK_LEFT]) skAdjust(gSkSel, -1);
  if (gKeyHit[VK_RIGHT]) skAdjust(gSkSel, 1);
  if (gKeyHit[VK_RETURN] && !skSlider(gSkSel)) skAdjust(gSkSel, 1);
  if (gKeyHit[VK_PRIOR]) skAdjust(SK_BONE, -1);
  if (gKeyHit[VK_NEXT]) skAdjust(SK_BONE, 1);
  float h = capH(maxf(1, floorf(gScrH / 360)));
  for (int i = 0; i < SK_COUNT; i++)
    if (gMouseX >= gSkXa[i] && gMouseX < gSkXb[i] && gMouseY >= gSkY[i] - h * 0.3f && gMouseY < gSkY[i] + h * 1.0f) {
      gSkSel = i;
      if (gLmbHit) {
        char lab[96]; skLabel(i, lab, sizeof lab);
        float uu = maxf(1, floorf(gScrH / 360));
        int a = arrowHit(lab, gSkXa[i] + 6 * uu, uu, (float)gMouseX);
        if (a) skAdjust(i, a); else if (!skSlider(i)) skAdjust(i, 1);
        gSwallow = true;
      }
      if (gWheel) { char lb[96]; skLabel(i, lb, sizeof lb); if (skSlider(i) || hasArrows(lb)) skAdjust(i, gWheel > 0 ? 1 : -1); }
    }
  float mx = (float)gMouseX, my = (float)gMouseY;
  int vi = skViewAt(mx, my);
  if (vi >= 0) {
    SkView& v = gSkV[vi];
    if (gWheel) {  // zoom about the cursor
      float k = gWheel > 0 ? 1.2f : 1 / 1.2f, z = clampf(gSkZoom[vi] * k, 0.5f, 40);
      float ox = (mx - (v.x + v.w * 0.5f)) / v.sc, oy = -(my - (v.y + v.h * 0.5f)) / v.sc;
      float sc2 = v.sc * z / gSkZoom[vi];
      gSkPanX[vi] += ox - ox * v.sc / sc2; gSkPanY[vi] += oy - oy * v.sc / sc2;
      gSkZoom[vi] = z;
    }
    if (gLmbHit) {
      int j = skPick(v, mx, my, 8 * maxf(1, floorf(gScrH / 360)));
      if (j >= 0) { gSkBone = j; gSkDrag = vi; sndSwitch(); }
      gSwallow = true;
    }
    if (gRmb && gSkPan < 0 && gSkDrag < 0) gSkPan = vi;
  }
  if (gSkDrag >= 0) {
    if (!gLmb) { gSkDrag = -1; saveCfg(); }
    else if (gSkBone >= 0) {
      const SkView& v = gSkV[gSkDrag];
      float k = gKeys[VK_SHIFT] ? 0.2f : 1.0f;
      V3 d = (v.right * ((mx - gSkLastX) / v.sc) - v.up * ((my - gSkLastY) / v.sc)) * k;
      SkJ& J = gSkJ[gSkBone];
      J.dp = J.dp + V3{dot(d, gSkAx[0]), dot(d, gSkAx[1]), dot(d, gSkAx[2])};
    }
  }
  if (gSkPan >= 0) {
    if (!gRmb) gSkPan = -1;
    else { gSkPanX[gSkPan] -= (mx - gSkLastX) / gSkV[gSkPan].sc; gSkPanY[gSkPan] += (my - gSkLastY) / gSkV[gSkPan].sc; }
  }
  if (gKeyHit[VK_HOME]) for (int k = 0; k < 3; k++) { gSkZoom[k] = 1; gSkPanX[k] = gSkPanY[k] = 0; }
  gSkLastX = gMouseX; gSkLastY = gMouseY;
}
static void drawSkelPanel() {
  skFirstBone();
  skLayout();
  if (gSkOK) {
    skPose(false);
    if (gSkMesh) skSkin();
  }
  float u = maxf(1, floorf(gScrH / 360));
  uiRect(0, 0, gScrW, gScrH, UI_INK, UI_INK, UI_INK, 1);
  static const char* VN[3] = {"FRONT", "SIDE", "TOP"};
  for (int k = 0; k < 3; k++) {
    const SkView& v = gSkV[k];
    uiRect(v.x, v.y, v.w, v.h, 0.06f, 0.065f, 0.08f, 1);
    if (gSkOK) skDrawView(v, gSkBone, gSkModel, gSkMesh, u);
    barRed(v.x, v.y, v.w, 1.5f * u);
    textRed(v.x + 5 * u, v.y + 5 * u, u, VN[k]);
  }
  // the controls
  float x = 8 * u, y = 8 * u, w = 170 * u, sc = u, th = capH(sc), row = th * 1.8f;
  uiRect(x, y, w, gScrH - 16 * u, 0.04f, 0.04f, 0.05f, 1);
  barRed(x, y, w, 1.5f * u);
  textRed(x + 6 * u, y + 5 * u, u, "SKELETON  (F4)");
  float iy = y + 16 * u;
  for (int i = 0; i < SK_COUNT; i++) {
    if (i == SK_PX || i == SK_RESETBONE || i == SK_MODEL) iy += th * 1.3f;
    char lab[64]; skLabel(i, lab, sizeof lab);
    gSkY[i] = iy; gSkXa[i] = x; gSkXb[i] = x + w;
    text(x + 6 * u, iy, sc, lab, 1, 1, 1, 1, 0);
    if (i == gSkSel) hoverLabel(x + 6 * u, iy, sc, lab);
    iy += row;
    if (i == SK_BONE && gSkBone >= 0 && gSkBone < (int)gSkJ.size()) {
      char t[64];
      snprintf(t, sizeof t, "MODEL BONE: %s", gSkJ[gSkBone].match >= 0 ? gSkel[gSkJ[gSkBone].match].name : "NONE");
      float g[3] = {0.6f, 0.6f, 0.65f}; gTextTint = g;
      text(x + 6 * u, iy, sc, t, 1, 1, 1, 1, 0);
      gTextTint = nullptr;
      iy += row;
    }
  }
  iy += th * 1.3f;
  float g[3] = {0.6f, 0.6f, 0.65f}; gTextTint = g;
  if (!gSkOK) { text(x + 6 * u, iy, sc, ("NO SKELETON: " + gSkErr).c_str(), 1, 1, 1, 1, 0); iy += row; }
  else {
    char t[64]; snprintf(t, sizeof t, "%d OF %d JOINTS MATCHED", gSkMatched, (int)gSkJ.size() - 1);
    text(x + 6 * u, iy, sc, t, 1, 1, 1, 1, 0); iy += row;
  }
  static const char* HELP[] = {"CLICK A JOINT: PICK IT", "DRAG IT: MOVE", "WHEEL: ZOOM, RMB DRAG: PAN", "HOME: RESET VIEWS",
                               "PGUP / PGDN: BONE", "SHIFT: FINE STEPS", "POS: X LEFT, Y UP, Z FWD", "ROT: THE JOINT'S AXES"};
  for (const char* hl : HELP) { if (iy + th > gScrH - 12 * u) break; text(x + 6 * u, iy, sc, hl, 1, 1, 1, 1, 0); iy += row; }
  gTextTint = nullptr;
}
// one wire segment, a thin camera-facing strip
static void wireLine(V3 a, V3 bb, const float* col) {
  V3 mid = (a + bb) * 0.5f;
  float w = maxf(0.25f, len(mid - gCamPos) * 0.0016f);
  V3 side = cross(bb - a, gCamPos - mid);
  if (len(side) < 1e-4f) side = gCamU; else side = norm(side);
  side = side * w;
  quadM(gW, a - side, bb - side, bb + side, a + side, -gCamF, col, MAT_EMIT, 0);
}
// the capsules shots actually test against (players' current simulated positions): rings, side lines, and the
// arcs over each round end
static void drawHitboxes() {
  float col[4] = {1.0f, 0.9f, 0.1f, 1};
  const int N = 16;
  for (int i = gThird ? 0 : 1; i < 2; i++) {  // your own capsule too when the camera is outside it
    V3 a, b; float r;
    if (!playerCapsule(i, a, b, r)) continue;
    // where the foot trails start (the heels): a small cross each
    for (int f = 0; f < TRAIL_N; f++) {
      const FootTrail& ft = gFoot[i][f];
      if (!ft.n) continue;
      V3 h = ft.p[ft.n - 1];
      float hc[4] = {0.2f, 1.0f, 1.0f, 1};
      wireLine(h - V3{3, 0, 0}, h + V3{3, 0, 0}, hc); wireLine(h - V3{0, 3, 0}, h + V3{0, 3, 0}, hc); wireLine(h - V3{0, 0, 3}, h + V3{0, 0, 3}, hc);
    }
    for (int k = 0; k < N; k++) {
      float a0 = k * 6.2831853f / N, a1 = (k + 1) * 6.2831853f / N;
      V3 d0 = {cosf(a0) * r, sinf(a0) * r, 0}, d1 = {cosf(a1) * r, sinf(a1) * r, 0};
      wireLine(a + d0, a + d1, col);
      wireLine(b + d0, b + d1, col);
      if (k % 4 == 0) wireLine(a + d0, b + d0, col);
    }
    // half-circle arcs over the caps, in two vertical planes
    for (int pl = 0; pl < 2; pl++) {
      V3 h = pl ? V3{0, 1, 0} : V3{1, 0, 0};
      for (int k = 0; k < N / 2; k++) {
        float a0 = k * 3.14159265f / (N / 2), a1 = (k + 1) * 3.14159265f / (N / 2);
        V3 t0 = h * (cosf(a0) * r), t1 = h * (cosf(a1) * r);
        float z0 = sinf(a0) * r, z1 = sinf(a1) * r;
        wireLine(b + t0 + V3{0, 0, z0}, b + t1 + V3{0, 0, z1}, col);
        wireLine(a + t0 - V3{0, 0, z0}, a + t1 - V3{0, 0, z1}, col);
      }
    }
  }
}

// ---- HUD ----------------------------------------------------------------------------------------------------------
static float gFps = 0;
static void hudNumber(float x, float y, float sc, int v, float r, float g, float b, int align) {
  char s[16]; snprintf(s, sizeof s, "%d", v);
  text(x, y, sc, s, r, g, b, 1, align);
}
// CGaz-style strafe bar: where on screen to aim so the held keys gain speed. Dim = any gain, bright = the
// optimal angle range, for the current speed, wishspeed and air acceleration (VQ3 or CPM).
static void drawCgaz(float u) {
  const Player& p = P[0];
  if (!p.alive) return;
  float v = sqrtf(p.vel.x * p.vel.x + p.vel.y * p.vel.y);
  float fm = p.cmd.fwd, sm = p.cmd.side, um = p.cmd.jump ? 1.0f : p.cmd.crouch ? -1.0f : 0.0f;
  if (v < 1 || (fm == 0 && sm == 0)) return;
  float mxk = maxf(fabsf(fm), maxf(fabsf(sm), fabsf(um))), tot = sqrtf(fm * fm + sm * sm + um * um);
  float ws = sqrtf(fm * fm + sm * sm) * MAXSPD * mxk / tot, acc = AIRACCEL;
  if (p.onGround && !p.cmd.jump) { ws = minf(ws, MAXSPD); acc = gPhys ? CPM_ACCEL : GROUNDACCEL; }
  else if (gPhys && fm == 0) { ws = minf(ws, CPM_WISHSPEED); acc = CPM_STRAFEACCEL; }
  float a = acc * ws * TICK;
  float tMin = v > ws ? acosf(clampf(ws / v, -1, 1)) : 0;
  float tOpt = v > ws - a ? acosf(clampf((ws - a) / v, -1, 1)) : 0;
  float tMax = acosf(clampf(-a / (2 * v), -1, 1));
  float velYaw = atan2f(p.vel.y, p.vel.x);
  float keyOff = atan2f(-sm, fm);
  float aspect = gScrW / gScrH, tx = tanf(gFov * PI / 360.0f) * 0.75f * aspect;
  float cx = gScrW * 0.5f, y = gScrH * 0.5f + 24 * u, h = 3 * u;
  auto xOf = [&](float yawWanted) {
    float d = angDiff(yawWanted - keyOff, p.yaw);
    d = clampf(d, -1.45f, 1.45f);
    return cx - tanf(d) / tx * cx;
  };
  uiRect(cx - 0.5f * u, y - u, u, h + 2 * u, 1, 1, 1, 0.5f);
  for (int s = -1; s <= 1; s += 2) {
    float x0 = xOf(velYaw + s * tMin), x1 = xOf(velYaw + s * tMax), xo = xOf(velYaw + s * tOpt);
    float l = minf(x0, x1), r = maxf(x0, x1);
    uiRect(l, y, r - l, h, 0.2f, 0.6f, 0.25f, 0.45f);
    float lo = minf(x0, xo), ro = maxf(x0, xo);
    uiRect(lo, y, maxf(ro - lo, u), h, 0.35f, 1.0f, 0.4f, 0.9f);
  }
}

// the local player is dead in a match: the screen is TV static and only its hiss plays until respawn
static bool deadStatic() { return gInMatch && !gMenu && !P[0].alive; }
static void drawHud(bool scores) {
  float u = maxf(1, floorf(gScrH / 360));
  float W = gScrW, H = gScrH;
  const Player& me = P[0];
  (void)gCgaz;  // the strafe HUD (CGaz) is gone (goochie); drawCgaz is kept but never drawn
  // goochie: death cuts straight to TV static (at 25% brightness) behind the respawn menu until you respawn; no
  // crosshair, hurt vignette or damage numbers over it (the sound side is gStaticAudio, audio.h)
  bool tvStatic = deadStatic();
  if (tvStatic) uiStatic(0, 0, W, H, 0.25f, 0.25f, 0.25f, 1 + (int)(GetTickCount() / 33 % 4096));
  if (gHurtT > 0 && !tvStatic) {
    float a = minf(gHurtT, 1.0f) * 0.45f, e = 30 * u;
    uiRect(0, 0, W, e, 0.8f, 0, 0, a); uiRect(0, H - e, W, e, 0.8f, 0, 0, a);
    uiRect(0, e, e, H - 2 * e, 0.8f, 0, 0, a); uiRect(W - e, e, e, H - 2 * e, 0.8f, 0, 0, a);
  }
  // goochie: the first hit stuttered the game once. A damage number pops from 1.4x down to its size, and every text
  // size is rasterised the first time it's asked for, each followed by a full font atlas upload that waits for the
  // GPU (font.h / vk.h fontReupload): the first number asked for ~5 new sizes in a row. They're all rasterised up
  // front instead, whenever the UI scale changes (and again after an atlas reset), so a hit never builds a size.
  {
    static float warmU = -1;
    static int warmResets = -1;
    if (u != warmU || warmResets != g_atlasResets) {
      for (float p = 1.0f; p <= 1.4001f; p += 0.01f) fontSize(fontCap(0.875f * u * p));
      warmU = u; warmResets = g_atlasResets;
    }
  }
  // damage numbers: anchored where the hit landed (projected each frame), then thrown up and sideways in an arch
  // under screen-space gravity; they fall back past where they started and fade out over the last 0.3 s
  for (auto& d : gDmgNums) {
    if (tvStatic) break;
    V3 rel = d.p - gCamPos;
    float z = dot(rel, gCamF);
    if (z < 4) continue;
    float sx = W / 2 + dot(rel, gCamR) / z / gFpTx * (W / 2), sy = H / 2 - dot(rel, gCamU) / z / gFpTy * (H / 2);
    float tt = d.t;
    float ox = d.vx * 130 * u * tt, oy = -(140 * u * tt - 0.5f * 360 * u * tt * tt);
    float a = clampf((DMGNUM_LIFE - tt) / 0.3f, 0, 1);
    float pop = tt < 0.08f ? 1.0f + (0.08f - tt) / 0.08f * 0.4f : 1.0f;  // a quick pop as it appears
    // goochie: one size for every hit (no bigger numbers for big damage), half the old size
    float sz = 0.875f * u * pop;
    char b[16]; snprintf(b, sizeof b, "%d", d.v);
    text(floorf(sx + ox), floorf(sy + oy), sz, b, 1, 1, 1, a, 1);
  }
  // crosshair
  // (goochie: composable, OPTIONS > CROSSHAIR; turns red for a moment on a hit)
  float cx = floorf(W / 2), cy = floorf(H / 2);
  if (!tvStatic) xhDraw(cx, cy, gHitT > 0);
  float big = 3 * u, small = u;
  // health / armour
  float by = H - 12 * u - capH(big);
  float hr = me.health > 100 ? 0.5f : me.health > 25 ? 1.0f : 1.0f, hg = me.health > 100 ? 0.7f : me.health > 25 ? 0.95f : 0.25f, hb = me.health > 100 ? 1.0f : me.health > 25 ? 0.9f : 0.2f;
  text(14 * u, by - 10 * u, small, "HEALTH", 0.7f, 0.7f, 0.7f);
  hudNumber(14 * u, by, big, me.alive ? me.health : 0, hr, hg, hb, 0);
  // the held armour (no armour points any more): its name over its protection, only while one is held
  if (me.alive && me.armorItem >= 0 && me.armorItem < (int)gItems.size()) {
    int at = gItems[me.armorItem].type;
    text(80 * u, by - 10 * u, small, at == IT_RA ? "RED ARMOR" : at == IT_YA ? "YELLOW ARMOR" : "GREEN ARMOR", 0.7f, 0.7f, 0.7f);
    char pc[16]; snprintf(pc, sizeof pc, "%d%%", (int)(armorProt(at) * 100 + 0.5f));
    text(80 * u, by, big, pc, 1, 1, 1);
  }
  // the picked-up item's name: bottom centre (goochie), its bottom level with the bottom of the health number
  if (gPickT > 0) {
    float ps = 1.5f * u > 1 ? floorf(1.5f * u) : u;
    text(W / 2, by + capH(big) - capH(ps), ps, gPick, 1, 1, 0.6f, minf(gPickT, 1.0f), 1);
  }
  // weapon list (goochie): no separate current-weapon name / ammo any more; the guns are stacked vertically in the
  // bottom-right corner where that was, the last one level with the bottom of the health number. No ammo counts;
  // RELOAD shows beside the pistol's slot while it reloads. Each slot shows its refire timer along the bottom.
  // goochie: each slot shows the gun's name as text (the icons are only on the map's pickups now).
  // goochie: every gun in one cherry colour (#DE3163); the selected gun's mark at the left is crimson (#DC143C)
  const float CHERRY[3] = {0.871f, 0.192f, 0.388f}, CRIMSON[3] = {0.863f, 0.078f, 0.235f};
  float sw = 80 * u, sh = 16 * u, gap = 3 * u;
  float yb = by + capH(big);  // the list's bottom edge
  float x0 = W - 14 * u - sw, ytop = yb - (sh * NW + gap * (NW - 1));
  for (int w = 0; w < NW; w++) {
    float x = x0, y0 = ytop + w * (sh + gap);
    bool cur = w == me.weapon;
    // goochie: a gun you haven't picked up is greyed out: 0% saturation and a 1x1 checkerboard dither
    bool own = me.has[w];
    gUiDither = !own;
    // goochie: each gun's name and line in its own colour (WD col); greyed out = that colour's luma
    const float* wc = WD[w].col;
    float LINE[3] = {wc[0], wc[1], wc[2]};
    if (!own) LINE[0] = LINE[1] = LINE[2] = 0.299f * wc[0] + 0.587f * wc[1] + 0.114f * wc[2];
    (void)CHERRY;
    uiRect(x, y0, sw, sh, UI_INK, UI_INK, UI_INK, 1);  // (goochie: the menu's black, opaque)
    // goochie: the selected gun's mark is white, and both it and the line along the bottom get the letters' solid
    // black down-right shadow (one pixel step at a time, like hoverUnderline)
    (void)CRIMSON;
    const int lsh = gTextShadow > 0 ? shadowLen((int)capH(small)) : 0;
    auto shadowRect = [&](float rx, float ry, float rw, float rh) {
      for (int k = 1; k <= lsh; k++) uiRect(rx + k, ry + k, rw, rh, UI_INK, UI_INK, UI_INK, 1);
    };
    // goochie: every slot has a vertical bar right against its left edge (no shadow): the gun's own colour, grey
    // while you don't have the gun. The selected gun's bar and name are white and its bottom line grey; the others
    // keep their bottom line in their colour.
    const float GREY = 0.5f, WHITE[3] = {1, 1, 1};
    if (cur) uiRect(x - u, y0, u, sh, 1, 1, 1, 1);
    else if (own) uiRect(x - u, y0, u, sh, wc[0], wc[1], wc[2], 1);
    else uiRect(x - u, y0, u, sh, GREY, GREY, GREY, 1);
    gTextTint = cur ? WHITE : LINE;
    text(x + 3 * u, y0 + 3 * u, small, WD[w].name, 1, 1, 1);  // no hotkey numbers (goochie)
    if (w == W_PISTOL && pistolReloading(me)) text(x + sw - 3 * u, y0 + 3 * u, small, "RELOAD", 1, 1, 1, 1, 2);
    gTextTint = nullptr;
    float k = me.cd[w] > 0 && me.cdMax[w] > 0 ? clampf(me.cd[w] / me.cdMax[w], 0, 1) : 0;
    float lw = k > 0 ? (sw - 6 * u) * (1 - k) : sw - 6 * u;
    if (lw > 0) shadowRect(x + 3 * u, y0 + sh - 3 * u, lw, u);
    // (the bottom line: grey on the selected gun, the gun's own colour on the others)
    if (cur) uiRect(x + 3 * u, y0 + sh - 3 * u, lw, u, GREY, GREY, GREY, 1);
    else uiRect(x + 3 * u, y0 + sh - 3 * u, lw, u, LINE[0], LINE[1], LINE[2], 0.8f);
    gUiDither = false;
  }
  // score and clock (goochie: no names, no top-left status / frag feed, no FPS / UPS). The clock is the seconds
  // left in the match as one number, counting down by 1 every second (10 minutes = 600), and holds at 0.
  char sc[64];
  snprintf(sc, sizeof sc, "%d  -  %d", P[0].frags, P[1].frags);
  text(W / 2, 8 * u, 2 * u, sc, 1, 1, 1, 1, 1);
  // the match clock: top-left corner, as big as the health / armor numbers (goochie), white
  int secs = MATCH_SECONDS - (int)floorf(gTime);
  hudNumber(14 * u, 8 * u, big, secs > 0 ? secs : 0, 1, 1, 1, 0);
  // F1 HUD debug readouts (goochie): SHOW SPEED - your horizontal speed in units per second, just under the
  // crosshair (updated every frame, rounded); SHOW FPS - rendered frames per second, top right, counted over each
  // half second
  {
    static double fpsT0 = 0; static int fpsN = 0; static float fps = 0;
    fpsN++;
    if (fpsT0 == 0) fpsT0 = gNow;
    if (gNow - fpsT0 >= 0.5) { fps = (float)(fpsN / (gNow - fpsT0)); fpsN = 0; fpsT0 = gNow; }
    if (gShowFps) { char b[32]; snprintf(b, sizeof b, "%d FPS", (int)(fps + 0.5f)); text(W - 14 * u, 8 * u, u, b, 1, 1, 1, 1, 2); }
    if (gShowSpeed && me.alive && !tvStatic) {
      char b[32]; snprintf(b, sizeof b, "%d", (int)(sqrtf(me.vel.x * me.vel.x + me.vel.y * me.vel.y) + 0.5f));
      text(cx, cy + 12 * u, u, b, 1, 1, 1, 1, 1);
    }
  }
  if (gMsgT > 0) text(W / 2, H * 0.3f, 2 * u, gMsg, 1, 0.85f, 0.4f, minf(gMsgT, 1.0f), 1);
  if (!me.alive) {
    text(W / 2, H * 0.62f, 2 * u, me.respawnT > 0 ? "..." : "CLICK TO RESPAWN", 1, 1, 1, 1, 1);
    // the spawn list (goochie): a number key picks where you come back; the current pick is underlined
    float ls = u, lh = capH(ls) * 1.9f;
    int ns = (int)gSpawns.size(), cnt = std::min(spawnPickCount(), SPAWN_KEYS_N), cur = spawnPickNow();
    float ly = H * 0.62f + capH(2 * u) + 10 * u;
    text(W / 2, ly, u, "NEXT SPAWN", 0.7f, 0.7f, 0.7f, 1, 1);
    ly += capH(u) + 7 * u;
    // two columns: the spawns, then FURTHEST / RANDOM on the right
    int half = (cnt + 1) / 2;
    float colW = 80 * u, x0 = W / 2 - colW;
    for (int k = 0; k < cnt; k++) {
      char b[48];
      char key = SPAWN_KEY_NAME[k];
      if (k < ns) snprintf(b, sizeof b, "%c  SPAWN %d", key, k + 1);
      else snprintf(b, sizeof b, "%c  %s", key, k == ns ? "FURTHEST" : "RANDOM");
      float tx = x0 + (k < half ? 0 : colW), ty = ly + (k < half ? k : k - half) * lh;
      text(tx, ty, ls, b, 1, 1, 1, 1, 0);
      if (k == cur) hoverUnderline(tx, ty, ls, b);
    }
  }
  if (scores) {
    float pw = 300 * u, ph = 70 * u, px = W / 2 - pw / 2, py = H * 0.25f;
    uiRect(px, py, pw, ph, UI_INK, UI_INK, UI_INK, 1);
    const char* hdr[] = {"PLAYER", "FRAGS", "DEATHS", "DMG", "ACC"};
    float cols[] = {px + 10 * u, px + 120 * u, px + 165 * u, px + 215 * u, px + 260 * u};
    for (int c = 0; c < 5; c++) text(cols[c], py + 8 * u, small, hdr[c], 0.6f, 0.6f, 0.6f);
    for (int i = 0; i < 2; i++) {
      if (i == 1 && P[1].kind == PK_NONE) break;
      const Player& p = P[i];
      float ry = py + 26 * u + i * 18 * u;
      char b[32];
      text(cols[0], ry, 1.5f * u > 1 ? floorf(1.5f * u) : u, i == 0 ? (gName[0] ? gName : "YOU") : pname(1), p.col[0], p.col[1], p.col[2]);
      snprintf(b, sizeof b, "%d", p.frags); text(cols[1], ry, small, b, 1, 1, 1);
      snprintf(b, sizeof b, "%d", p.deaths); text(cols[2], ry, small, b, 1, 1, 1);
      snprintf(b, sizeof b, "%.0f", p.dmgDealt); text(cols[3], ry, small, b, 1, 1, 1);
      if (i == 0 || P[1].kind == PK_BOT) { snprintf(b, sizeof b, "%d%%", p.shots ? p.hits * 100 / p.shots : 0); text(cols[4], ry, small, b, 1, 1, 1); }
    }
  }
}

// ---- view model ---------------------------------------------------------------------------------------------------
static void drawViewModel(V3 eye, V3 f, V3 r, V3 u) {
  const Player& p = P[0];
  if (!p.alive) return;
  float bx = sinf(p.bob) * 0.7f * p.bobAmt, by = fabsf(cosf(p.bob)) * 0.6f * p.bobAmt;
  float drop = p.switchT > 0 ? p.switchT / 0.15f * 6 : 0;
  V3 o = eye + f * (16 - p.kickT * 3) + r * (7 + bx) - u * (8 + by + drop - p.kickT * 0.8f);
  const float* wc = p.col;  // the muzzle flash in the team colour
  // no first-person gun model (goochie had it removed; players still hold theirs in the world and in third
  // person); only the muzzle flash. Every gun's flash sits where the LG beam starts on screen (this pass draws
  // with an 85 deg fov)
  (void)o; (void)wc;
  float ty = tanf(85 * PI / 360.0f) * 0.75f;
  V3 mz = fpShotOrigin(eye, f, r, u, ty * (gScrW / gScrH), ty);
  if (p.flashT > 0 && p.weapon != W_LASER) {
    sprite(gVmFx, mz, 6 + frand() * 3, wc[0], wc[1], wc[2], 1.2f);
    sprite(gVmFx, mz, 2.5f, 1, 1, 1, 1);
  }
  if (p.laserOn) sprite(gVmFx, mz, 3 + frand() * 2, 0.5f, 0.85f, 1, 1.2f);
}

// ---- -shot: render a couple of frames in a hidden window and save them as PNGs ----------------------------------------
static const char* gShot = nullptr;  // base path, e.g. shots\duel -> shots\duel_third.png, shots\duel_first.png
// ---- -shot GIF: goochie wanted a gif of the shaft's skeleton flicker. The last -shot stage moves to the spawn
// farthest away, fires the shaft at a pinned, immortal bot and grabs ~2.5 s of frames (half size), written here as
// an animated GIF: one global 256-colour palette (the most common 15-bit colours of all the frames, each colour
// mapped to its nearest), LZW coded, looping forever, each frame's delay the real time between grabs.
// goochie then asked for an mp4 instead: the clip is now streamed, full size, into shots\duel_zap.mp4 through
// Windows' own Media Foundation H.264 encoder (mp4Open / mp4Frame / mp4Close below); saveGif is kept but unused.
static bool gShotGif = false;  // the clip stage: P[0] aims at the bot and holds fire (main loop)
static V3 gShotGifPin;         // where the bot is held
struct Mp4W { IMFSinkWriter* w = nullptr; DWORD si = 0; int W = 0, H = 0; std::vector<uint8_t> bgra; };
static bool mp4Open(Mp4W& m, const char* path, int W, int H, int fps) {
  if (FAILED(MFStartup(MF_VERSION))) return false;
  wchar_t wp[MAX_PATH]; MultiByteToWideChar(CP_ACP, 0, path, -1, wp, MAX_PATH);
  DeleteFileW(wp);
  if (FAILED(MFCreateSinkWriterFromURL(wp, nullptr, nullptr, &m.w))) return false;
  IMFMediaType* out = nullptr; IMFMediaType* in = nullptr;
  bool ok = SUCCEEDED(MFCreateMediaType(&out)) && SUCCEEDED(MFCreateMediaType(&in));
  if (ok) {
    out->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
    out->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_H264);
    out->SetUINT32(MF_MT_AVG_BITRATE, 12000000);
    out->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive);
    MFSetAttributeSize(out, MF_MT_FRAME_SIZE, W, H);
    MFSetAttributeRatio(out, MF_MT_FRAME_RATE, fps, 1);
    MFSetAttributeRatio(out, MF_MT_PIXEL_ASPECT_RATIO, 1, 1);
    ok = SUCCEEDED(m.w->AddStream(out, &m.si));
    in->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
    in->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_RGB32);
    in->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive);
    in->SetUINT32(MF_MT_DEFAULT_STRIDE, (UINT32)(W * 4));  // top-down rows
    MFSetAttributeSize(in, MF_MT_FRAME_SIZE, W, H);
    MFSetAttributeRatio(in, MF_MT_FRAME_RATE, fps, 1);
    MFSetAttributeRatio(in, MF_MT_PIXEL_ASPECT_RATIO, 1, 1);
    ok = ok && SUCCEEDED(m.w->SetInputMediaType(m.si, in, nullptr)) && SUCCEEDED(m.w->BeginWriting());
  }
  if (out) out->Release();
  if (in) in->Release();
  if (!ok) { m.w->Release(); m.w = nullptr; }
  m.W = W; m.H = H;
  return ok;
}
// one frame (RGBA, top-down) at time sec, lasting dur sec
static void mp4Frame(Mp4W& m, const std::vector<uint8_t>& rgba, double sec, double dur) {
  if (!m.w) return;
  DWORD n = (DWORD)(m.W * m.H * 4);
  IMFMediaBuffer* buf = nullptr; IMFSample* s = nullptr;
  if (FAILED(MFCreateMemoryBuffer(n, &buf))) return;
  BYTE* d = nullptr;
  if (SUCCEEDED(buf->Lock(&d, nullptr, nullptr))) {
    for (DWORD i = 0; i < n; i += 4) { d[i] = rgba[i + 2]; d[i + 1] = rgba[i + 1]; d[i + 2] = rgba[i]; d[i + 3] = 255; }
    buf->Unlock();
    buf->SetCurrentLength(n);
    if (SUCCEEDED(MFCreateSample(&s))) {
      s->AddBuffer(buf);
      s->SetSampleTime((LONGLONG)(sec * 1e7));
      s->SetSampleDuration((LONGLONG)(dur * 1e7));
      m.w->WriteSample(m.si, s);
      s->Release();
    }
  }
  buf->Release();
}
static void mp4Close(Mp4W& m) {
  if (m.w) { m.w->Finalize(); m.w->Release(); m.w = nullptr; }
  MFShutdown();
}
static bool saveGif(const char* path, const std::vector<std::vector<uint8_t>>& frames, const std::vector<int>& delays,
                    int w, int h) {
  if (frames.empty()) return false;
  // palette: the 256 most used 15-bit colours
  static uint32_t hist[32768];
  memset(hist, 0, sizeof hist);
  auto key15 = [](const uint8_t* p) { return (uint32_t)((p[0] >> 3) << 10 | (p[1] >> 3) << 5 | (p[2] >> 3)); };
  for (auto& f : frames) for (size_t i = 0; i < f.size(); i += 4) hist[key15(&f[i])]++;
  std::vector<uint32_t> used;
  for (uint32_t k = 0; k < 32768; k++) if (hist[k]) used.push_back(k);
  std::sort(used.begin(), used.end(), [](uint32_t a, uint32_t b) { return hist[a] > hist[b]; });
  if (used.size() > 256) used.resize(256);
  uint8_t pal[768] = {};
  for (size_t i = 0; i < used.size(); i++) {
    uint32_t k = used[i];
    pal[i * 3] = (uint8_t)(((k >> 10) & 31) * 255 / 31);
    pal[i * 3 + 1] = (uint8_t)(((k >> 5) & 31) * 255 / 31);
    pal[i * 3 + 2] = (uint8_t)((k & 31) * 255 / 31);
  }
  static int16_t near15[32768];
  for (uint32_t k = 0; k < 32768; k++) {
    if (!hist[k]) { near15[k] = 0; continue; }
    int r = ((k >> 10) & 31) * 255 / 31, g = ((k >> 5) & 31) * 255 / 31, b = (k & 31) * 255 / 31, best = 0, bd = 1 << 30;
    for (size_t i = 0; i < used.size(); i++) {
      int dr = r - pal[i * 3], dg = g - pal[i * 3 + 1], db = b - pal[i * 3 + 2], d = dr * dr * 2 + dg * dg * 3 + db * db;
      if (d < bd) { bd = d; best = (int)i; if (!d) break; }
    }
    near15[k] = (int16_t)best;
  }
  std::vector<uint8_t> o;
  auto u16 = [&](int v) { o.push_back((uint8_t)(v & 255)); o.push_back((uint8_t)(v >> 8)); };
  const char* hdr = "GIF89a";
  o.insert(o.end(), hdr, hdr + 6);
  u16(w); u16(h); o.push_back(0xF7); o.push_back(0); o.push_back(0);
  o.insert(o.end(), pal, pal + 768);
  const uint8_t loop[] = {0x21, 0xFF, 0x0B, 'N', 'E', 'T', 'S', 'C', 'A', 'P', 'E', '2', '.', '0', 3, 1, 0, 0, 0};
  o.insert(o.end(), loop, loop + sizeof loop);
  // LZW (8-bit minimum code size), codes packed LSB first into 255-byte sub-blocks
  static int32_t hkey[16384], hval[16384];
  static uint32_t hgen[16384];
  static uint32_t gen = 0;
  std::vector<uint8_t> idx((size_t)w * h);
  for (size_t f = 0; f < frames.size(); f++) {
    const std::vector<uint8_t>& px = frames[f];
    for (size_t i = 0; i < idx.size(); i++) idx[i] = (uint8_t)near15[key15(&px[i * 4])];
    o.push_back(0x21); o.push_back(0xF9); o.push_back(4); o.push_back(0);
    u16(std::max(2, f < delays.size() ? delays[f] : 4)); o.push_back(0); o.push_back(0);
    o.push_back(0x2C); u16(0); u16(0); u16(w); u16(h); o.push_back(0);
    o.push_back(8);
    std::vector<uint8_t> blk;
    uint32_t bits = 0; int nb = 0;
    auto put = [&](int code, int size) {
      bits |= (uint32_t)code << nb; nb += size;
      while (nb >= 8) {
        blk.push_back((uint8_t)(bits & 255)); bits >>= 8; nb -= 8;
        if (blk.size() == 255) { o.push_back(255); o.insert(o.end(), blk.begin(), blk.end()); blk.clear(); }
      }
    };
    int codeSize = 9, maxCode = 257;
    gen++;
    put(256, codeSize);
    int prefix = idx[0];
    for (size_t i = 1; i < idx.size(); i++) {
      int c = idx[i];
      int32_t key = prefix << 8 | c;
      uint32_t hsh = ((uint32_t)key * 2654435761u) >> 18;
      int found = -1;
      while (hgen[hsh] == gen) {
        if (hkey[hsh] == key) { found = hval[hsh]; break; }
        hsh = (hsh + 1) & 16383;
      }
      if (found >= 0) { prefix = found; continue; }
      put(prefix, codeSize);
      ++maxCode;
      hgen[hsh] = gen; hkey[hsh] = key; hval[hsh] = maxCode;
      if (maxCode >= (1 << codeSize)) codeSize++;
      if (maxCode == 4095) { put(256, codeSize); codeSize = 9; maxCode = 257; gen++; }
      prefix = c;
    }
    put(prefix, codeSize);
    ++maxCode;
    if (maxCode >= (1 << codeSize) && codeSize < 12) codeSize++;
    put(257, codeSize);
    if (nb > 0) put(0, 8 - nb);
    if (!blk.empty()) { o.push_back((uint8_t)blk.size()); o.insert(o.end(), blk.begin(), blk.end()); }
    o.push_back(0);
  }
  o.push_back(0x3B);
  FILE* fp = fopen(path, "wb");
  if (!fp) return false;
  fwrite(o.data(), 1, o.size(), fp);
  fclose(fp);
  return true;
}
static bool savePng(const char* path, const std::vector<uint8_t>& rgba, uint32_t w, uint32_t h) {
  CoInitializeEx(0, COINIT_MULTITHREADED);
  IWICImagingFactory* f = 0;
  if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, 0, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&f)))) return false;
  wchar_t wp[MAX_PATH]; MultiByteToWideChar(CP_ACP, 0, path, -1, wp, MAX_PATH);
  IWICStream* st = 0; IWICBitmapEncoder* enc = 0; IWICBitmapFrameEncode* fr = 0;
  bool ok = false;
  if (SUCCEEDED(f->CreateStream(&st)) && SUCCEEDED(st->InitializeFromFilename(wp, GENERIC_WRITE)) &&
      SUCCEEDED(f->CreateEncoder(GUID_ContainerFormatPng, 0, &enc)) && SUCCEEDED(enc->Initialize(st, WICBitmapEncoderNoCache)) &&
      SUCCEEDED(enc->CreateNewFrame(&fr, 0)) && SUCCEEDED(fr->Initialize(0)) && SUCCEEDED(fr->SetSize(w, h))) {
    WICPixelFormatGUID pf = GUID_WICPixelFormat32bppRGBA;
    fr->SetPixelFormat(&pf);
    if (pf == GUID_WICPixelFormat32bppRGBA) {
      ok = SUCCEEDED(fr->WritePixels(h, w * 4, (UINT)rgba.size(), (BYTE*)rgba.data()));
    } else {  // the encoder asked for BGRA
      std::vector<uint8_t> b = rgba;
      for (size_t i = 0; i < b.size(); i += 4) std::swap(b[i], b[i + 2]);
      ok = SUCCEEDED(fr->WritePixels(h, w * 4, (UINT)b.size(), b.data()));
    }
    ok = ok && SUCCEEDED(fr->Commit()) && SUCCEEDED(enc->Commit());
  }
  if (fr) fr->Release();
  if (enc) enc->Release();
  if (st) st->Release();
  f->Release();
  return ok;
}
// put the bot (standing still) a few steps in front of you, and you facing it
static void shotSetup(float dFar = 240, float dNear = 140) {
  P[0].alive = true; P[1].alive = true;
  for (int k = 0; k < 16; k++) {
    float yaw = P[0].yaw + k * (PI / 8);
    for (float d = dFar; d >= dNear; d -= 20) {
      V3 at = P[0].pos + angForward(yaw, 0) * d;
      if (boxInSolid(at, PMIN, PMAX)) continue;
      Tr los = traceLine(eyePos(P[0]), at + V3{0, 0, VIEWH}, 0, false);
      if (los.frac < 1) continue;
      Tr down = trace(at, at - V3{0, 0, 200}, PMIN, PMAX, 1, false);
      if (down.frac >= 1) continue;
      P[1].pos = P[1].prevPos = down.end;
      P[1].vel = {};
      P[0].yaw = yaw; P[0].pitch = -0.08f;
      P[1].yaw = yaw + PI - 0.5f;
      return;
    }
  }
}

// ---- main ---------------------------------------------------------------------------------------------------------
int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
  if (cmd && !strncmp(cmd, "-selftest ", 10)) return selfTest(cmd + 10);
  if (cmd && !strncmp(cmd, "-shot ", 6)) gShot = cmd + 6;
  // draw at the screen's real pixels: without this, Windows display scaling (125%, 150%...) stretches the whole
  // frame as a bitmap and the text goes soft and blocky
  {
    HMODULE u32 = GetModuleHandleA("user32.dll");
    typedef BOOL(WINAPI * SetCtx)(HANDLE);
    SetCtx setCtx = u32 ? (SetCtx)GetProcAddress(u32, "SetProcessDpiAwarenessContext") : nullptr;
    if (!setCtx || !setCtx((HANDLE)-4)) SetProcessDPIAware();  // -4 = per-monitor v2
  }
  timeBeginPeriod(1);
  SetProcessDPIAware();
  WSADATA wsa; WSAStartup(MAKEWORD(2, 2), &wsa);
  loadCfg();
  g_master = gVol / 100.0f;
  if (gShot) { gLevel = 0; g_master = 0; gSilent = true; gFullscreen = false; gBotMode = 1; gMatcap = true; gDbgHitbox = false; gThird = true; gWorldDepth = false; gDistFog = 0; gVolFog = 0; for (auto& gk : gGrade) gk.v = gk.def; for (auto& gk : gColK) gk.v = gk.def; for (auto& gk : gCharK) gk.v = gk.def; }
  fontInit();
  WNDCLASSA wc = {};
  wc.style = CS_OWNDC; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW);
  wc.hIcon = LoadIcon(0, IDI_APPLICATION); wc.lpszClassName = "duel";
  RegisterClassA(&wc);
  int sw = GetSystemMetrics(SM_CXSCREEN), sh = GetSystemMetrics(SM_CYSCREEN);
  int ww = sw * 3 / 4, wh = sh * 3 / 4;
  if (gShot) { ww = 1280; wh = 720; }
  RECT rc = {0, 0, ww, wh};
  AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);
  gHwnd = CreateWindowA("duel", "DUEL", WS_OVERLAPPEDWINDOW | (gShot ? 0 : WS_VISIBLE), (sw - (rc.right - rc.left)) / 2, (sh - (rc.bottom - rc.top)) / 2,
                        rc.right - rc.left, rc.bottom - rc.top, 0, 0, hi, 0);
  RAWINPUTDEVICE rid = {0x01, 0x02, 0, gHwnd};
  RegisterRawInputDevices(&rid, 1, sizeof rid);
  padInit();  // XInput gamepads (optional: no DLL, no pad)
  rendererInit(hi, gHwnd);
  modelInit();
  skelInit();
  if (gShot) {  // the F4 skeleton's match to the model, for checking
    char p[MAX_PATH]; snprintf(p, sizeof p, "%s_skel.txt", gShot);
    if (FILE* f = fopen(p, "w")) {
      fprintf(f, "skeleton glb: %s, %d joints, %d of them matched to the model's %d bones, %zu mesh vertices, %zu triangles\n",
              gSkOK ? "ok" : gSkErr.c_str(), (int)gSkJ.size(), gSkMatched, (int)gSkel.size(), gSkMP.size(), gSkMI.size() / 3);
      fprintf(f, "fit scale %.3f, model triangles %u, feet in the shoes at scale %.2f / %.2f%s%s\n", gSkFitScale, gModel.ni / 3,
              gSkFootK[0], gSkFootK[1], gSkErr.empty() ? "" : ", note: ", gSkErr.c_str());
      for (auto& J : gSkJ) {
        V3 w = m34T(J.W);
        fprintf(f, "  %-18s parent %-18s -> %-18s at (%.1f %.1f %.1f) fit move %.2f turn-scale %.2f\n", J.key,
                J.parent >= 0 ? gSkJ[J.parent].key : "-", J.match >= 0 ? gSkel[J.match].name : "(no match)", w.x, w.y, w.z, len(J.fitDp), J.fitS);
      }
      fclose(f);
    }
  }
  if (gShot) {  // what the ragdoll rig found, for checking
    char p[MAX_PATH]; snprintf(p, sizeof p, "%s_rig.txt", gShot);
    if (FILE* f = fopen(p, "w")) {
      fprintf(f, "skeleton bones %d, joint particles found %d of %d, ragdoll %s\n", (int)gSkel.size(), gRig.found, (int)RP_N,
              gRig.ok ? "ok" : "OFF");
      static const char* PN[RP_N] = {"pelvis", "spine", "neck", "headtop", "shoulder L", "shoulder R", "elbow L", "elbow R",
                                     "wrist L", "wrist R", "hip L", "hip R", "knee L", "knee R", "ankle L", "ankle R"};
      for (int i = 0; i < RP_N && gRig.ok; i++)
        fprintf(f, "  %-10s %-14s (%.1f %.1f %.1f)\n", PN[i], gSkel[gRig.ptBone[i]].name, gRig.bind[i].x, gRig.bind[i].y, gRig.bind[i].z);
      static const char* BN[RB_N] = {"lower torso", "upper torso", "head", "upper arm L", "upper arm R", "forearm L",
                                     "forearm R", "thigh L", "thigh R", "shin L", "shin R"};
      for (int b = 0; b < RB_N && gRig.ok; b++) {
        fprintf(f, "  %-12s:", BN[b]);
        for (size_t i = 0; i < gSkel.size(); i++)
          if (gSkel[i].skin >= 0 && gRig.bodyOf[gSkel[i].skin] == b) fprintf(f, " %s", gSkel[i].name);
        fprintf(f, "\n");
      }
      fclose(f);
    }
  }
  if (gFullscreen) setFullscreen(true);
  audioInit();
  for (auto& h : g_hum) h.gain = 1;
  if (mapLoad()) { navBuild(); navLinkMoves(); }
  else buildArena();  // the old box room, should the map resource ever be missing
  setColors();
  P[0].kind = PK_LOCAL;
  startPractice();
  if (gShot) { gInMatch = true; gMenu = false; shotSetup(); }
  int shotStage = 0;
  double shotT0 = 0;
  std::vector<uint8_t> shotPx;

  LARGE_INTEGER qf, q0; QueryPerformanceFrequency(&qf); QueryPerformanceCounter(&q0);
  auto now = [&]() { LARGE_INTEGER q; QueryPerformanceCounter(&q); return (double)(q.QuadPart - q0.QuadPart) / qf.QuadPart; };
  double last = now(), acc = 0, fpsT = 0;
  int fpsN = 0, tickN = 0;
  while (!gQuit) {
    MSG msg;
    while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); }
    if (gQuit) break;
    double t = now();
    double dt = t - last; last = t;
    if (dt > 0.1) dt = 0.1;
    gNow = t;
    fpsT += dt; fpsN++;
    if (fpsT >= 0.5) { gFps = (float)(fpsN / fpsT); fpsT = 0; fpsN = 0; }
    RECT cr; GetClientRect(gHwnd, &cr);
    gScrW = (float)maxf(1, (float)cr.right); gScrH = (float)maxf(1, (float)cr.bottom);

    netPoll();
    if (gShot) {
      gActive = false;  // never take the mouse or read keys
      gMenu = !gInMatch;  // (only the last shot, of the main menu, leaves the match)
      if (shotStage == 0) { shotT0 = t; shotStage = 1; }
      // after a moment to settle (animations, item bob), grab third person, then first person
      if (shotStage == 1 && t - shotT0 > 1.5) { gGrabOut = &shotPx; shotStage = 2; }
      else if (shotStage == 2 && !gGrabOut) {
        char p[MAX_PATH]; snprintf(p, sizeof p, "%s_third.png", gShot);
        savePng(p, shotPx, gGrabW, gGrabH);
        gThird = false; shotStage = 3; shotT0 = t;
      } else if (shotStage == 3 && t - shotT0 > 0.5) {
        snprintf(gPick, sizeof gPick, "mega health"); gPickT = 2.0f;  // a pickup message on screen (it once broke the font)
        {  // a few damage numbers at different points along their arches
          const float ages[] = {0.05f, 0.2f, 0.35f, 0.55f, 0.75f};
          const int vals[] = {100, 40, 7, 115, 20};
          for (int k = 0; k < 5; k++) gDmgNums.push_back({P[1].pos + V3{0, 0, 56}, vals[k], ages[k], k % 2 ? -0.8f : 0.9f});
        }
        gGrabOut = &shotPx; shotStage = 4;
      }
      else if (shotStage == 4 && !gGrabOut) {
        char p[MAX_PATH]; snprintf(p, sizeof p, "%s_first.png", gShot);
        savePng(p, shotPx, gGrabW, gGrabH);
        {  // the font atlas: how full, and whether it ever had to start over (that made text garble and stall)
          snprintf(p, sizeof p, "%s_font.txt", gShot);
          if (FILE* f = fopen(p, "w")) {
            fprintf(f, "sizes %d, atlas rows used %d of %u, resets %d\n", (int)g_sizes.size(), g_shY + g_shH, FONT_H, g_atlasResets);
            fclose(f);
          }
        }
        {  // the bot in the middle of the view, 4x, to judge the player model and its animation
          uint32_t cw = 160, ch = 180, ox = gGrabW / 2 - cw / 2, oy = gGrabH / 2 - 60 - ch / 2 + 30;
          std::vector<uint8_t> zp((size_t)cw * 4 * ch * 4 * 4);
          for (uint32_t y = 0; y < ch * 4; y++)
            for (uint32_t x = 0; x < cw * 4; x++)
              memcpy(&zp[((size_t)y * cw * 4 + x) * 4], &shotPx[((size_t)(oy + y / 4) * gGrabW + ox + x / 4) * 4], 4);
          snprintf(p, sizeof p, "%s_model.png", gShot);
          savePng(p, zp, cw * 4, ch * 4);
        }
        // a 4x nearest-neighbour zoom of the HUD's top-left and bottom-left text, to judge the font's edges
        {
          const uint32_t Z = 4, CW = 320, CH = 90;
          std::vector<uint8_t> zp((size_t)CW * Z * CH * 2 * Z * 4);
          for (uint32_t y = 0; y < CH * 2 * Z; y++)
            for (uint32_t x = 0; x < CW * Z; x++) {
              uint32_t sx = x / Z, sy = y / Z;
              if (sy >= CH) sy = gGrabH - CH * 2 + sy;  // second strip: the bottom of the screen
              if (sx >= gGrabW || sy >= gGrabH) continue;
              memcpy(&zp[((size_t)y * CW * Z + x) * 4], &shotPx[((size_t)sy * gGrabW + sx) * 4], 4);
            }
          snprintf(p, sizeof p, "%s_textzoom.png", gShot);
          savePng(p, zp, CW * Z, CH * 2 * Z);
        }
        gWorldDepth = false; shotStage = 5; shotT0 = t;  // and once more with the map's own textures
      } else if (shotStage == 5 && t - shotT0 > 0.3) { gGrabOut = &shotPx; shotStage = 6; }
      else if (shotStage == 6 && !gGrabOut) {
        char p[MAX_PATH]; snprintf(p, sizeof p, "%s_textured.png", gShot);
        savePng(p, shotPx, gGrabW, gGrabH);
        // last: the debug menu open over a sample recolour (z-buffer deep blue -> amber, warm fogs) and a vignette
        gWorldDepth = true; gDbgOpen = true; gDbgSel = DBG_COL0 + COL_FAR * 3;
        gGrade[GR_VIG].v = 50;
        int sample[12] = {30, 35, 85,  20, 50, 95,  230, 85, 18,  30, 70, 100};
        for (int k = 0; k < 12; k++) gColK[k].v = sample[k];
        gDbgHitbox = true;  // show the hit capsule in this shot
        shotStage = 7; shotT0 = t;
      } else if (shotStage == 7 && t - shotT0 > 0.3) { gGrabOut = &shotPx; shotStage = 8; }
      else if (shotStage == 8 && !gGrabOut) {
        char p[MAX_PATH]; snprintf(p, sizeof p, "%s_graded.png", gShot);
        savePng(p, shotPx, gGrabW, gGrabH);
        if (!gFontPreview.empty()) { snprintf(p, sizeof p, "%s_font.png", gShot); savePng(p, gFontPreview, 256, 256); }
        // and a ragdoll: the bot killed just in front of us, side on, knocked back and up
        gDbgOpen = false; gDbgHitbox = false; gWorldDepth = false; gThird = false; P[0].pitch = -0.45f;
        for (auto& gk : gColK) gk.v = gk.def;
        gGrade[GR_VIG].v = gGrade[GR_VIG].def;
        if (!P[0].alive) respawn(0);
        if (!P[1].alive) respawn(1);
        shotStage = 9; shotT0 = t;
      } else if (shotStage == 9 && t - shotT0 > 0.3) {
        V3 fw = angForward(P[0].yaw, 0);
        // close by, turned three-quarters to us, knocked back away from us like a rail hit would
        P[1].pos = P[1].prevPos = P[0].pos + fw * 120; P[1].yaw = P[0].yaw + 2.4f;
        P[1].vel = fw * 180 + V3{0, 0, 120};
        killPlayer(1, 0, AT_RAIL);
        shotStage = 11; shotT0 = t;
      } else if (shotStage == 11 && t - shotT0 > 0.12) {
        // the gibs mid-flight, mid-dissolve: step up to ~80 units from where it died, look, grab
        {
          V3 c = gRagFocus;
          V3 hd = c - P[0].pos; hd.z = 0;
          if (len(hd) > 80) { V3 np = c - norm(hd) * 80; np.z = P[0].pos.z; P[0].pos = P[0].prevPos = np; P[0].vel = {0, 0, 0}; }
          V3 d = c - eyePos(P[0]);
          float L = len(d);
          if (L > 1) {
            P[0].yaw = atan2f(d.y, d.x);
            P[0].pitch = asinf(clampf(d.z / L, -1, 1));
          }
        }
        shotStage = 90; shotT0 = t;
      } else if (shotStage == 90 && t - shotT0 > 0.05) { gGrabOut = &shotPx; shotStage = 10; }
      else if (shotStage == 10 && !gGrabOut) {
        char p[MAX_PATH]; snprintf(p, sizeof p, "%s_ragdoll.png", gShot);
        savePng(p, shotPx, gGrabW, gGrabH);
        {  // and the middle of it at 2x, to see the corpse's limbs
          uint32_t cw = gGrabW / 2, ch = gGrabH / 2, ox = gGrabW / 4, oy = gGrabH / 4;
          std::vector<uint8_t> zp((size_t)cw * 2 * ch * 2 * 4);
          for (uint32_t y = 0; y < ch * 2; y++)
            for (uint32_t x = 0; x < cw * 2; x++)
              memcpy(&zp[((size_t)y * cw * 2 + x) * 4], &shotPx[((size_t)(oy + y / 2) * gGrabW + ox + x / 2) * 4], 4);
          snprintf(p, sizeof p, "%s_ragzoom.png", gShot);
          savePng(p, zp, cw * 2, ch * 2);
        }
        // the STYLIZE post effects: 2-bit colour with a 2px ordered dither, then a halftone over posterized bands
        gGrade[GR_QUANT].v = 2; gGrade[GR_DITHER].v = 100; gGrade[GR_DPIX].v = 2;
        shotStage = 12; shotT0 = t;
      } else if (shotStage == 12 && t - shotT0 > 0.2) { gGrabOut = &shotPx; shotStage = 13; }
      else if (shotStage == 13 && !gGrabOut) {
        char p[MAX_PATH]; snprintf(p, sizeof p, "%s_dither.png", gShot);
        savePng(p, shotPx, gGrabW, gGrabH);
        gGrade[GR_QUANT].v = 0; gGrade[GR_DITHER].v = 0; gGrade[GR_DPIX].v = 1;
        gGrade[GR_POSTER].v = 5; gGrade[GR_HALF].v = 100; gGrade[GR_HSIZE].v = 6;
        shotStage = 14; shotT0 = t;
      } else if (shotStage == 14 && t - shotT0 > 0.2) { gGrabOut = &shotPx; shotStage = 15; }
      else if (shotStage == 15 && !gGrabOut) {
        char p[MAX_PATH]; snprintf(p, sizeof p, "%s_halftone.png", gShot);
        savePng(p, shotPx, gGrabW, gGrabH);
        // world outlines, over a 1-bit crosshatch dither
        gGrade[GR_POSTER].v = 0; gGrade[GR_HALF].v = 0;
        gGrade[GR_OUTLINE].v = 100; gGrade[GR_OWIDTH].v = 2;
        P[0].pitch = 0.0f;
        shotStage = 16; shotT0 = t;
      } else if (shotStage == 16 && t - shotT0 > 0.2) { gGrabOut = &shotPx; shotStage = 17; }
      else if (shotStage == 17 && !gGrabOut) {
        char p[MAX_PATH]; snprintf(p, sizeof p, "%s_outline.png", gShot);
        savePng(p, shotPx, gGrabW, gGrabH);
        gGrade[GR_QUANT].v = 1; gGrade[GR_DITHER].v = 100; gGrade[GR_DTYPE].v = 6; gGrade[GR_DPIX].v = 1;
        shotStage = 18; shotT0 = t;
      } else if (shotStage == 18 && t - shotT0 > 0.2) { gGrabOut = &shotPx; shotStage = 19; }
      else if (shotStage == 19 && !gGrabOut) {
        char p[MAX_PATH]; snprintf(p, sizeof p, "%s_outline_hatch.png", gShot);
        savePng(p, shotPx, gGrabW, gGrabH);
        // last: the main menu as the game opens on it (no match yet)
        for (auto& gk : gGrade) gk.v = gk.def;
        gInMatch = false; gMenu = true; gSel = MI_START;
        shotStage = 20; shotT0 = t;
      } else if (shotStage == 20 && t - shotT0 > 0.2) { gGrabOut = &shotPx; shotStage = 21; }
      else if (shotStage == 21 && !gGrabOut) {
        char p[MAX_PATH]; snprintf(p, sizeof p, "%s_menu.png", gShot);
        savePng(p, shotPx, gGrabW, gGrabH);
        gStartMenu = true; gSel = MI_HOST;  // START's list
        shotStage = 50; shotT0 = t;
      } else if (shotStage == 50 && t - shotT0 > 0.2) { gGrabOut = &shotPx; shotStage = 51; }
      else if (shotStage == 51 && !gGrabOut) {
        char p[MAX_PATH]; snprintf(p, sizeof p, "%s_start.png", gShot);
        savePng(p, shotPx, gGrabW, gGrabH);
        gStartMenu = false;
        gOptions = true; gHotkeys = false; gOptSel = MI_XK0 + XK_SHAPE;
        gXh[1][XK_SHAPE] = XS_CIRCLE; gXh[1][XK_SIZE] = 14; gXh[1][XK_COL] = 10;  // (a composed crosshair to look at)
        gXh[2][XK_SHAPE] = XS_X; gXh[2][XK_SIZE] = 8; gXh[2][XK_GAP] = 24; gXh[2][XK_THICK] = 1; gXhOutW = 1;
        shotStage = 22; shotT0 = t;
      } else if (shotStage == 22 && t - shotT0 > 0.2) { gGrabOut = &shotPx; shotStage = 23; }
      else if (shotStage == 23 && !gGrabOut) {
        char p[MAX_PATH]; snprintf(p, sizeof p, "%s_options.png", gShot);
        savePng(p, shotPx, gGrabW, gGrabH);
        xhDefaults();
        gOptions = false; gDbgOpen = true; gDbgSel = DBG_PRACTICE;
        shotStage = 24; shotT0 = t;
      } else if (shotStage == 24 && t - shotT0 > 0.2) { gGrabOut = &shotPx; shotStage = 25; }
      else if (shotStage == 25 && !gGrabOut) {
        char p[MAX_PATH]; snprintf(p, sizeof p, "%s_menu_f1.png", gShot);
        savePng(p, shotPx, gGrabW, gGrabH);
        gDbgOpen = false; gWpnOpen = true; gWpnSel = 3;  // the F2 weapon panel
        shotStage = 26; shotT0 = t;
      } else if (shotStage == 26 && t - shotT0 > 0.2) { gGrabOut = &shotPx; shotStage = 27; }
      else if (shotStage == 27 && !gGrabOut) {
        char p[MAX_PATH]; snprintf(p, sizeof p, "%s_weapons.png", gShot);
        savePng(p, shotPx, gGrabW, gGrabH);
        gWpnOpen = false; gPlrOpen = true; gPlrSel = PL_TRAIL0 + 2;  // the F3 player panel
        shotStage = 30; shotT0 = t;
      } else if (shotStage == 30 && t - shotT0 > 0.2) { gGrabOut = &shotPx; shotStage = 31; }
      else if (shotStage == 31 && !gGrabOut) {
        char p[MAX_PATH]; snprintf(p, sizeof p, "%s_player.png", gShot);
        savePng(p, shotPx, gGrabW, gGrabH);
        gPlrOpen = false;
        gOptions = true; gHotkeys = true; gHkSel = A_ATTACK1; gHkCol = 0;  // the HOTKEYS page
        gConOpen = true; snprintf(gConLine, sizeof gConLine, "bind2 fwd pad a");  // (with the console open over it)
        shotStage = 28; shotT0 = t;
      } else if (shotStage == 28 && t - shotT0 > 0.2) { gGrabOut = &shotPx; shotStage = 29; }
      else if (shotStage == 29 && !gGrabOut) {
        char p[MAX_PATH]; snprintf(p, sizeof p, "%s_hotkeys.png", gShot);
        savePng(p, shotPx, gGrabW, gGrabH);
        gHotkeys = false; gOptions = false; gConOpen = false; gConLine[0] = 0;
        // the death screen with the spawn list
        gMenu = false; gInMatch = true; P[0].alive = false; P[0].respawnT = 0.5f; gSpawnPick = 3;
        P[0].has[W_ROCKET] = P[0].has[W_PLASMA] = true;  // (some owned, some greyed out, for the icon zoom)
        shotStage = 32; shotT0 = t;
      } else if (shotStage == 32 && t - shotT0 > 0.2) { gGrabOut = &shotPx; shotStage = 33; }
      else if (shotStage == 33 && !gGrabOut) {
        char p[MAX_PATH]; snprintf(p, sizeof p, "%s_dead.png", gShot);
        savePng(p, shotPx, gGrabW, gGrabH);
        {  // a 4x zoom of the bottom-right corner (the weapon icons)
          const uint32_t Z = 4, CW = std::min(gGrabW, 120u), CH = std::min(gGrabH, 240u);
          std::vector<uint8_t> zp((size_t)CW * Z * CH * Z * 4);
          for (uint32_t y = 0; y < CH * Z; y++)
            for (uint32_t x = 0; x < CW * Z; x++) {
              uint32_t sx = gGrabW - CW + x / Z, sy = gGrabH - CH + y / Z;
              memcpy(&zp[((size_t)y * CW * Z + x) * 4], &shotPx[((size_t)sy * gGrabW + sx) * 4], 4);
            }
          snprintf(p, sizeof p, "%s_icons.png", gShot);
          savePng(p, zp, CW * Z, CH * Z);
        }
        // last: alive again, a few steps from a weapon pickup and looking at it (its icon billboard)
        P[0].alive = true; P[0].respawnT = 0;
        for (auto& it : gItems) {
          if (it.gun < 0) continue;
          bool placed = false;
          for (int k = 0; k < 8 && !placed; k++) {
            float yaw = k * (PI / 4);
            V3 at = it.home + angForward(yaw, 0) * 110 + V3{0, 0, 30};
            if (boxInSolid(at, PMIN, PMAX)) continue;
            if (traceLine(at + V3{0, 0, VIEWH}, it.home + V3{0, 0, 22}, 0, false).frac < 1) continue;
            Tr down = trace(at, at - V3{0, 0, 200}, PMIN, PMAX, 0, false);
            if (down.frac >= 1) continue;
            P[0].pos = P[0].prevPos = down.end; P[0].vel = {0, 0, 0};
            V3 d = it.home - down.end;
            P[0].yaw = atan2f(d.y, d.x); P[0].pitch = -0.2f;
            placed = true;
          }
          if (placed) break;
        }
        shotStage = 34; shotT0 = t;
      } else if (shotStage == 34 && t - shotT0 > 0.3) { gGrabOut = &shotPx; shotStage = 35; }
      else if (shotStage == 35 && !gGrabOut) {
        char p[MAX_PATH]; snprintf(p, sizeof p, "%s_pickup.png", gShot);
        savePng(p, shotPx, gGrabW, gGrabH);
        // last: the F4 skeleton panel
        gSkOpen = true; gSkBone = skFind("LeftForeArm"); gSkSel = SK_RX;
        shotStage = 36; shotT0 = t;
      } else if (shotStage == 36 && t - shotT0 > 0.2) { gGrabOut = &shotPx; shotStage = 37; }
      else if (shotStage == 37 && !gGrabOut) {
        char p[MAX_PATH]; snprintf(p, sizeof p, "%s_skel.png", gShot);
        savePng(p, shotPx, gGrabW, gGrabH);
        // then zoomed in on the left foot in its shoe
        gSkBone = skFind("LeftFoot");
        skLayout();
        if (gSkBone >= 0) {
          V3 fp = m34T(gSkJ[gSkBone].W) - gSkAx[1] * 2;
          for (int k = 0; k < 3; k++) { gSkPanX[k] += dot(fp - gSkV[k].c, gSkV[k].right); gSkPanY[k] += dot(fp - gSkV[k].c, gSkV[k].up); gSkZoom[k] = 5; }
        }
        shotStage = 40; shotT0 = t;
      } else if (shotStage == 40 && t - shotT0 > 0.2) { gGrabOut = &shotPx; shotStage = 41; }
      else if (shotStage == 41 && !gGrabOut) {
        char p[MAX_PATH]; snprintf(p, sizeof p, "%s_skel_feet.png", gShot);
        savePng(p, shotPx, gGrabW, gGrabH);
        for (int k = 0; k < 3; k++) { gSkZoom[k] = 1; gSkPanX[k] = gSkPanY[k] = 0; }
        // then each of the other levels, from a spawn
        gSkOpen = false;
        levelLoad(1); gInMatch = true; gMenu = false; shotSetup();
        shotStage = 38; shotT0 = now();  // (after the load, which bakes a while)
      } else if (shotStage == 38 && t - shotT0 > 0.3) { gGrabOut = &shotPx; shotStage = 39; }
      else if (shotStage == 39 && !gGrabOut) {
        char p[MAX_PATH], nm[32];
        snprintf(nm, sizeof nm, "%s", LEVELS[gLevel].name);
        for (char* c = nm; *c; c++) *c = *c == ' ' ? '_' : (char)tolower(*c);
        snprintf(p, sizeof p, "%s_level_%s.png", gShot, nm);
        savePng(p, shotPx, gGrabW, gGrabH);
        if (gLevel + 1 < NLEVELS) {
          levelLoad(gLevel + 1); gInMatch = true; gMenu = false; shotSetup();
          shotStage = 38; shotT0 = now();
        } else {
          // last: the opponent being lasered (its x-ray skeleton frame)
          shotSetup(120, 60); gZapForce = true; gZapUntil[1] = gTime + 100;
          shotStage = 42; shotT0 = now();
        }
      } else if (shotStage == 42 && t - shotT0 > 0.3) { gGrabOut = &shotPx; shotStage = 43; }
      else if (shotStage == 43 && !gGrabOut) {
        char p[MAX_PATH]; snprintf(p, sizeof p, "%s_zap.png", gShot);
        savePng(p, shotPx, gGrabW, gGrabH);
        // then the GIF, somewhere else: the spawn farthest from here, the bot placed in front, pinned and
        // immortal, and the shaft held on it in first person (its hits drive the zap, gZapForce off)
        gZapForce = false;
        respawn(0, (int)gSpawns.size());
        P[1].alive = true; P[1].health = 100;
        shotSetup(120, 70);
        gShotGifPin = P[1].pos;
        P[0].has[W_LASER] = true; P[0].weapon = W_LASER; P[0].switchT = 0;
        gBotImmortal = true; gThird = false; gShotGif = true;
        gZapUntil[1] = -1;
        shotStage = 44; shotT0 = now();
      } else if (shotStage == 44 && t - shotT0 > 0.5) {
        shotStage = 45; shotT0 = t;
      }
      if (shotStage == 45 || shotStage == 46) {
        // every rendered frame (the flicker counts frames), straight into the mp4 at its real time
        static Mp4W mp4;
        static double clip0 = -1;
        static int nFrames = 0;
        const double CLIP_SEC = 4.0;
        if (shotStage == 45) { gGrabOut = &shotPx; shotStage = 46; }
        else if (shotStage == 46 && !gGrabOut) {
          int w = (int)gGrabW & ~1, h = (int)gGrabH & ~1;
          if (clip0 < 0) {
            char p[MAX_PATH]; snprintf(p, sizeof p, "%s_zap.mp4", gShot);
            mp4Open(mp4, p, w, h, 60);
            clip0 = t;
          }
          if (mp4.w) {
            std::vector<uint8_t> f;
            const std::vector<uint8_t>* src = &shotPx;
            if (w != (int)gGrabW || h != (int)gGrabH) {  // (an odd size: crop to even)
              f.resize((size_t)w * h * 4);
              for (int y = 0; y < h; y++) memcpy(&f[(size_t)y * w * 4], &shotPx[(size_t)y * gGrabW * 4], (size_t)w * 4);
              src = &f;
            }
            mp4Frame(mp4, *src, t - clip0, 1.0 / 60);
            nFrames++;
          }
          if (!mp4.w || t - clip0 >= CLIP_SEC) { mp4Close(mp4); break; }
          shotStage = 45; shotT0 = t;
        }
      }
      if (t - shotT0 > 10) break;  // something went wrong: don't hang the build
    }
    // ---- input: every control is an action bound to inputs from any device (input.h; rebound in OPTIONS > HOTKEYS)
    padPoll(t);
    bool capturing = gMenu && gHotkeys && gHkCap;  // a binding is being captured: no action fires
    bool uiUp = gMenu || gDbgOpen || gWpnOpen || gPlrOpen || gSkOpen;
    if (uiUp && !capturing && gActive) padToUiKeys();  // pad d-pad / stick / A / B drive the menus
    // the console (` / ~): while it's open it takes the typing and nothing else gets any input
    gInMute = false;
    if (!capturing && conInputFrame()) {
      gInMute = true;
      memset(gKeyHit, 0, sizeof gKeyHit);
      gLmbHit = false; gWheel = 0; gTyped.clear(); gMouseDX = gMouseDY = 0;
    }
    if (!capturing) {
      // MENU behaves like ESC everywhere (ESC itself always backs out of menus too)
      if (actHit(A_MENU)) gKeyHit[VK_ESCAPE] = true;
      // ESC closes the F2 weapon panel first
      if (gKeyHit[VK_ESCAPE] && gWpnOpen) { gWpnOpen = false; sndSwitch(); gKeyHit[VK_ESCAPE] = false; }
      if (gKeyHit[VK_ESCAPE] && gPlrOpen) { gPlrOpen = false; sndSwitch(); gKeyHit[VK_ESCAPE] = false; }
      if (gKeyHit[VK_ESCAPE] && gSkOpen) { gSkOpen = false; sndSwitch(); gKeyHit[VK_ESCAPE] = false; }
      if (gKeyHit[VK_ESCAPE] && !gMenu) { gMenu = true; gOptions = false; gHotkeys = false; gStartMenu = false; gDbgOpen = false; gSel = MI_RESUME; gKeyHit[VK_ESCAPE] = false; }
      if (actHit(A_FULLSCREEN)) { setFullscreen(!gFullscreen); saveCfg(); }
      // the debug panel works over the menu as well (its PRACTICE row is how a practice match starts from the
      // title). The weapon tuning panel likewise. One panel at a time.
      if (actHit(A_DEBUG)) { gDbgOpen = !gDbgOpen; gWpnOpen = gPlrOpen = gSkOpen = false; sndSwitch(); }
      if (actHit(A_WEAPONS)) { gWpnOpen = !gWpnOpen; gDbgOpen = gPlrOpen = gSkOpen = false; sndSwitch(); }
      if (actHit(A_PLAYER)) { gPlrOpen = !gPlrOpen; gDbgOpen = gWpnOpen = gSkOpen = false; sndSwitch(); }
      if (actHit(A_SKELETON)) { gSkOpen = !gSkOpen; gDbgOpen = gWpnOpen = gPlrOpen = false; gSkDrag = gSkPan = -1; sndSwitch(); }
    }
    if (gMenu && gOptions && !(gWpnOpen || gPlrOpen || gSkOpen || gDbgOpen)) optInput();
    else if (gMenu && gWpnOpen) wpnInput();
    else if (gMenu && gPlrOpen) plrInput();
    else if (gMenu && gSkOpen) skInput();
    else if (gMenu && gDbgOpen) {
      dbgInput();
      if (gKeyHit[VK_ESCAPE]) { gDbgOpen = false; sndSwitch(); }
    } else if (gMenu) menuInput();
    else {
      bool panelUp = gDbgOpen || gWpnOpen || gPlrOpen || gSkOpen;
      if (gDbgOpen) dbgInput();
      if (gWpnOpen) wpnInput();
      if (gPlrOpen) plrInput();
      if (gSkOpen) skInput();
      if (gLmbHit && !gCaptured) gSwallow = true;
      if (actHit(A_RESET) && !gConnected) { resetMatch(); centerMsg("MATCH RESET"); }
      if (actHit(A_PHYSICS)) { menuAdjust(MI_PHYS, 1); centerMsg(gPhys ? "PHYSICS: CPM" : "PHYSICS: VQ3"); }
      if (!P[0].alive) {
        // dead: the number row picks the next spawn (1 .. 9, 0, -, =); ready to respawn -> go now
        int cnt = std::min(spawnPickCount(), SPAWN_KEYS_N);
        for (int k = 0; k < cnt; k++)
          if (gKeyHit[SPAWN_KEYS[k]]) {
            gSpawnPick = k; sndSwitch();
            if (P[0].respawnT <= 0) respawn(0, k);
          }
      } else
        for (int w = 0; w < NW; w++) if (actHit(A_W1 + w)) setWeapon(0, w);
      static int lastW = 1;
      if (actHit(A_WLAST)) setWeapon(0, lastW);
      if (!panelUp) {  // (the wheel steps the panels' values while one is open)
        // (step over guns not picked up yet)
        for (int dir = 1; dir >= -1; dir -= 2) {
          if (!actHit(dir > 0 ? A_WNEXT : A_WPREV)) continue;
          int w = P[0].weapon;
          for (int k = 0; k < NW; k++) {
            w = (w + dir + NW) % NW;
            if (P[0].has[w] && !(w == W_PISTOL && pistolReloading(P[0]))) break;
          }
          setWeapon(0, w);
        }
      }
      static int curW = 0;
      if (P[0].weapon != curW) { lastW = curW; curW = P[0].weapon; }
    }
    bool panel = gDbgOpen || gWpnOpen || gPlrOpen || gSkOpen;
    setCapture(!gMenu && !panel && gActive);
    if (gCaptured && P[0].alive) {
      float k = gSens * 0.022f * PI / 180.0f;
      P[0].yaw -= gMouseDX * k;
      P[0].pitch = clampf(P[0].pitch - gMouseDY * k, -89 * PI / 180, 89 * PI / 180);
      // the LOOK actions (a gamepad's right stick by default): up to 240 deg/s at sensitivity 3, eased in
      float lx = actVal(A_LOOK_RIGHT) - actVal(A_LOOK_LEFT), ly = actVal(A_LOOK_UP) - actVal(A_LOOK_DOWN);
      float rate = 240 * PI / 180 * (gSens / 3.0f) * (float)minf((float)dt, 0.1f);
      P[0].yaw -= lx * fabsf(lx) * rate;
      P[0].pitch = clampf(P[0].pitch + ly * fabsf(ly) * rate * 0.75f, -89 * PI / 180, 89 * PI / 180);
      if (P[0].yaw > PI) P[0].yaw -= 2 * PI;
      if (P[0].yaw < -PI) P[0].yaw += 2 * PI;
    }
    gMouseDX = gMouseDY = 0;
    Cmd c = {};
    if (!gMenu && gActive) {
      c.fwd = clampf(actVal(A_FWD) - actVal(A_BACK), -1, 1);
      c.side = clampf(actVal(A_RIGHT) - actVal(A_LEFT), -1, 1);
      c.jump = actDown(A_JUMP);
      c.crouch = false;  // crouching disabled
      c.a1 = actDown(A_ATTACK1) && !gSwallow && !panel;  // strong fire
      c.a2 = actDown(A_ATTACK2) && !panel;               // weak fire
      c.special = actDown(A_DASH) && !panel;             // Warfork dash (on the ground) / walljump (in the air)
    }
    if (gShotGif && P[1].alive) {
      // -shot GIF: aim at the bot's chest and hold the shaft on it
      V3 d = P[1].pos + V3{0, 0, 10} - eyePos(P[0]);
      P[0].yaw = atan2f(d.y, d.x);
      P[0].pitch = atan2f(d.z, sqrtf(d.x * d.x + d.y * d.y));
      c.a1 = true;
    }
    P[0].cmd = c;

    // ---- simulate at a fixed 125 Hz
    acc += dt;
    if (!gInMatch) acc = 0;  // main menu: nothing runs until a match is started
    while (acc >= TICK) {
      acc -= TICK;
      gTime += TICK;
      for (int i = 0; i < 2; i++) P[i].prevPos = P[i].pos;
      remoteTick();
      simPlayer(0, TICK);
      if (P[1].kind == PK_BOT) {
        if (gShot) P[1].cmd = {0, 0, false, false, false};  // -shot: the bot stands still for the picture
        else botThink(TICK);
        simPlayer(1, TICK);
        if (gShotGif) { P[1].pos = P[1].prevPos = gShotGifPin; P[1].vel = {}; }  // (the shaft's push would carry it off)
      }
      projTick(TICK);
      fxTick(TICK);
      if (gHitAccum) { sndHit(gHitAccum); gHitAccum = 0; }
      for (int i = 0; i < 2; i++) {
        P[i].stepSmooth += (0 - P[i].stepSmooth) * minf(1, TICK * 16);
        P[i].landDip += (0 - P[i].landDip) * minf(1, TICK * 10);
      }
      gHitT -= TICK; gHurtT = maxf(0, gHurtT - TICK * 1.5f); gMsgT -= TICK; gPickT -= TICK;
      for (auto& d : gDmgNums) d.t += TICK;
      while (!gDmgNums.empty() && gDmgNums[0].t >= DMGNUM_LIFE) gDmgNums.erase(gDmgNums.begin());
      for (auto& f : gFeed) f.t -= TICK;
      while (!gFeed.empty() && gFeed[0].t <= 0) gFeed.erase(gFeed.begin());
      if (++tickN % 2 == 0) netTick();
    }
    float alpha = (float)(acc / TICK);

    // ---- camera
    Player& me = P[0];
    V3 rp = lerp3(me.prevPos, me.pos, alpha);
    V3 eye = rp + V3{0, 0, me.alive ? me.viewH + me.stepSmooth : -8.0f};  // no run bob, no landing dip (goochie)
    V3 f = angForward(me.yaw, me.pitch), r = angRight(me.yaw), u = cross(r, f);
    V3 aimEye = eye;  // where the player's shots and beam come from
    if (gThird) {
      // third person (F1 debug): the camera orbits the character. The mouse turns it around a pivot at chest
      // height (you still aim where it looks); a box trace pulls it in front of walls.
      V3 pivot = rp + V3{0, 0, 16 * PSCALE};
      V3 want = pivot - f * (110 * PSCALE) + u * (12 * PSCALE);
      Tr t = trace(pivot, want, V3{-6, -6, -6}, V3{6, 6, 6}, 0, false);
      eye = t.end;
    }
    gCamPos = eye; gCamF = f; gCamR = r; gCamU = u;
    g_lisPos = eye; g_lisRight = r;

    // ---- build the frame
    gW.clear(); gFx.clear(); gVm.clear(); gVmFx.clear(); gUi.clear(); gSk.clear(); gTop.clear(); gZapBg.clear(); gZapFx.clear();
    gFrameNo++;
    gHudGrain = 0;  // (set again below while the HUD is up)
    gFpView = !gThird;
    gFpTy = tanf(gFov * PI / 360.0f) * 0.75f; gFpTx = gFpTy * (gScrW / gScrH);  // as viewProj
    if (!gHaveMap) drawArena();
    drawItems(gTime);
    for (auto& pad : gPads) {
      V3 c = (pad.mn + pad.mx) * 0.5f;
      c.z = pad.mn.z;
      for (int k = 0; k < 3; k++) {
        float ph = fmodf(gTime * 1.2f + k / 3.0f, 1.0f);
        sprite(gFx, c + V3{0, 0, 8 + ph * 70}, 26 - ph * 10, 1.0f, 0.55f, 0.15f, (1 - ph) * 0.4f);
      }
    }
    V3 oppPos = P[1].pos;
    if (P[1].kind == PK_BOT) oppPos = lerp3(P[1].prevPos, P[1].pos, alpha);
    else if (P[1].kind == PK_REMOTE) oppPos = P[1].netPos + P[1].netVel * minf((float)(gNow - P[1].netT), 0.1f);
    if (P[1].kind != PK_NONE && (P[1].alive || gModel.ok)) drawPlayerModel(P[1], oppPos, gTime);  // dead: corpse
    if (gThird && (me.alive || gModel.ok)) drawPlayerModel(me, rp, gTime);
    if (P[1].kind != PK_NONE) playerShadow(P[1], oppPos);
    playerShadow(me, rp);  // yours too, in first person as well (see where you'll land)
    {  // the exploded skeletons' bones (skel.h): they outlive the bodies, until they're out of view
      static float lastBoneT = gTime;
      float bdt = clampf(gTime - lastBoneT, 0, 0.05f);
      lastBoneT = gTime;
      boneBurstsDraw(bdt);
    }
    drawProjs(alpha);
    drawFx(alpha);
    // lightning beams
    for (int i = 0; i < 2; i++) {
      Player& p = P[i];
      g_hum[i].on = p.kind != PK_NONE && p.alive && p.laserOn && !gMenu;
      if (!g_hum[i].on) continue;
      V3 pe = i == 0 ? aimEye : oppPos + V3{0, 0, VIEWH};
      V3 pf = angForward(p.yaw, p.pitch);
      Tr t = traceLine(pe, pe + pf * LASER_RANGE, i, true);
      V3 start = i == 0 && !gThird ? fpShotOrigin(aimEye, f, r, u) : pe + pf * 18 + angRight(p.yaw) * 6 - V3{0, 0, 7};
      laserBeam(gFx, start, t.end, p.col);
      if (i == 1) {
        V3 d = pe - eye; float dist = len(d);
        g_hum[1].gain = 1.0f / (1.0f + dist / 500.0f);
        g_hum[1].pan = dist > 1 ? clampf(dot(d * (1 / dist), r), -1, 1) * 0.8f : 0;
      } else { g_hum[0].gain = 1; g_hum[0].pan = 0; }
    }
    if (gDbgHitbox) drawHitboxes();
    if (!gMenu && !gThird) drawViewModel(eye, f, r, u);

    float aspect = gScrW / gScrH;
    gGibCellPx = maxf(2, floorf(gScrH / 240));  // gib dissolve blocks: ~3 px at 720p, 4 at 1080p
    PushC wp = {}, vp = {};
    M4 m = viewProj(eye, f, r, u, gFov, aspect, 2.0f, 8000.0f);
    memcpy(wp.vp, m.m, 64);
    wp.cam[0] = eye.x; wp.cam[1] = eye.y; wp.cam[2] = eye.z; wp.cam[3] = gTime;
    // fog (shaders/fog.glsl): misc.x distance fog density; misc.yzw / lcol.w carry packed colours
    float cDF[3], cVF[3], cNear[3], cFar[3];
    colRGB(COL_DFOG, cDF); colRGB(COL_VFOG, cVF); colRGB(COL_NEAR, cNear); colRGB(COL_FAR, cFar);
    memcpy(gClearCol, cDF, sizeof cDF);
    wp.misc[0] = gDistFog * 0.000022f; wp.misc[1] = packCol(cDF); wp.misc[2] = packCol(cVF); wp.misc[3] = packCol(cNear);
    if (gLight.t > 0) {
      float k = gLight.t / gLight.dur;
      wp.lpos[0] = gLight.p.x; wp.lpos[1] = gLight.p.y; wp.lpos[2] = gLight.p.z; wp.lpos[3] = gLight.r;
      wp.lcol[0] = gLight.c[0] * k; wp.lcol[1] = gLight.c[1] * k; wp.lcol[2] = gLight.c[2] * k;
    }
    // lcol.w bits: 0-23 z-buffer far colour, 24-30 volumetric fog percent, 31 z-buffer view on
    wp.lcol[3] = packCol(cFar, (uint32_t)gVolFog << 24 | (gWorldDepth ? 0x80000000u : 0u));
    vp = wp;
    M4 vm = viewProj(eye, f, r, u, 85, aspect, 1.0f, 200.0f);
    memcpy(vp.vp, vm.m, 64);
    vp.misc[0] = 0; vp.lcol[3] = 0;  // no fog on the gun

    gStaticAudio = deadStatic();
    // text is queued and laid down per layer (textFlush): every shadow of the layer first, then all its letters
    if (gSkOpen) {
      // the F4 skeleton panel covers the whole screen and draws a lot of 2D triangles: the scene is left out
      gW.clear(); gFx.clear(); gVm.clear(); gVmFx.clear(); gSk.clear(); gUi.clear(); gTop.clear(); gZapBg.clear(); gZapFx.clear();
      drawSkelPanel(); textFlush(); underlineFlush();
    } else if (gMenu) {
      drawMenu(); textFlush(); underlineFlush();
      if (gDbgOpen) { drawDbg(); textFlush(); underlineFlush(); }
      if (gWpnOpen) { drawWpn(); textFlush(); underlineFlush(); }
      if (gPlrOpen) { drawPlr(); textFlush(); underlineFlush(); }
      // goochie: blurred monochrome grain over the whole menu (and anything on it) at 12%
      uiGrain(0, 0, gScrW, gScrH, 0.12f, 1);
    } else {
      gHudGrain = 0.12f;  // (goochie: the menu's grain on every HUD element)
      drawHud(actDown(A_SCORES));
      textFlush(); underlineFlush();  // (the death screen's spawn list underlines the pick)
      if (gDbgOpen) { drawDbg(); textFlush(); underlineFlush(); }
      if (gWpnOpen) { drawWpn(); textFlush(); underlineFlush(); }
      if (gPlrOpen) { drawPlr(); textFlush(); underlineFlush(); }
    }
    if (gConOpen) drawConsole();  // (last: over everything, grain included)
    gradeUpdate();
    charUpdate();
    renderFrame(wp, vp);

    memset(gKeyHit, 0, sizeof gKeyHit);
    gLmbHit = false; gWheel = 0; gTyped.clear();
    if (!gLmb) gSwallow = false;
    // frame cap at 300 fps so a fast GPU doesn't spin for nothing
    double spent = now() - t, target = 1.0 / 300.0;
    if (spent < target) { double ms = (target - spent) * 1000.0; if (ms > 1.5) Sleep((DWORD)(ms - 1)); while (now() - t < target) {} }
  }
  if (gConnected) for (int i = 0; i < 3; i++) sendRaw(PT_BYE);
  saveCfg();
  setCapture(false);
  return 0;
}
