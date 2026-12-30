#pragma once
// App-wide state: colours, tools, view, settings, recent files.
#include "paint.h"
#include "codec.h"
#include "ui.h"

enum Tool {
    T_POLYSEL, T_RECTSEL, T_ELLSEL, T_FREESEL,   // cell 1 (star icon) clicks corners, cell 4 is the free-hand lasso
    T_ERASER, T_FILL, T_GRADIENT, T_BALL,    // the bouncy ball
    T_PICKER, T_ZOOM, T_SHADER, T_TREE,     // T_SHADER has no button (the concept leaves that cell empty): shader swatches use the brush
    T_PENCIL, T_BRUSH, T_CALLIG, T_STAMP,
    T_AIRBRUSH, T_TEXT, T_PIXSORT, T_DRAIN,  // the concept's spray can (with drips) is the airbrush; pixel sort and drain are ours
    T_LINE, T_CURVE, T_POLYGON, T_PLANE,     // the airplane: flies a path you draw and leaves a contrail
    T_RECT, T_ELLIPSE, T_RRECT, T_BUBBLE,
    T_BOMB, T_ARROW, T_TWIRL, T_GRASS,       // the concept's red arrow is the red arrow tool, its swirl a twirl deform; grass sways in the wind
    T_POSSESSED, T_DRIFT, T_PAINTBALL, T_FIRE,   // the possessed marker, the drift car, the paintball gun, fire (torch / flames / lava)
    T_LASER, T_RAYS, T_EYES, T_WIRE,         // the laser pointer, god rays, googly eyes, the heartbeat wire (the 10th row)
    T_LIGHTNING, T_MARKER,                   // the 11th row (the highlighter moved here when its cell became the red arrow)
    T_TERMITES,                              // termites chew tunnels through the paint
    T_BALLOON,                               // floating balloons that bob over the picture (goochie)
    T_NEON,                                  // neon sign tubes (goochie)
    T_COUNT
};
static int TOOL_COLS = 5;   // goochie: 5 tools per row (the concept had 4); more only when the window is too short for 5
static const char* const* TOOL_ICONS[T_COUNT] = {
    IC_POLYSEL, IC_RECTSEL, IC_ELLSEL, IC_FREESEL, IC_ERASER, IC_FILL, IC_GRADIENT, IC_BALL, IC_PICKER, IC_ZOOM, 0, IC_TREE,
    IC_PENCIL, IC_BRUSH, IC_CALLIG, IC_STAMP, IC_AIRBRUSH, IC_TEXT, IC_PIXSORT, IC_DRAIN, IC_LINE, IC_CURVE, IC_POLYGON, IC_PLANE,
    IC_RECT, IC_ELLIPSE, IC_RRECT, IC_BUBBLE, IC_BOMB, IC_ARROW, IC_REPLACE /* the concept sprite (a swirl) is what's drawn */, IC_GRASS, IC_POSSESSED, IC_DRIFT, IC_PAINTBALL, IC_FIRE, IC_LASER, IC_RAYS, IC_EYES, IC_WIRE, IC_BOLT, IC_MARKER, IC_TERMITES, IC_BALLOON, IC_NEON };
static const char* TOOL_NAMES[T_COUNT] = {
    "Polygon Select", "Select", "Ellipse Select", "Free-Form Select", "Eraser", "Fill With Color", "Gradient", "Bouncy Ball",
    "Pick Color", "Magnifier", "Shader Brush", "Tree", "Pencil", "Brush", "Calligraphy Pen", "Clone Stamp",
    "Spray Can", "Text", "Pixel Sort", "Pixel Drain", "Line", "Curve", "Polygon", "Bottle Rocket",
    "Rectangle", "Ellipse", "Rounded Rectangle", "Speech Bubble", "Bomb", "Red Arrow", "Twirl", "Grass", "Possessed Marker", "Drift Car", "Paintball Gun", "Fire", "Laser Pointer", "God Rays", "Googly Eyes", "Heartbeat Wire", "Lightning", "Marker", "Termites", "Balloons", "Neon Sign" };
static const char* TOOL_HINTS[T_COUNT] = {
    "Click corners to select a polygon; double-click or click the first corner to close it.",
    "Drag to select a rectangle. Drag a selection to move it, Ctrl+drag to copy it.",
    "Drag to select an ellipse. Drag a selection to move it.",
    "Drag around any shape to select it. Drag a selection to move it, Ctrl+drag to copy it.",
    "Erases to transparent. Hold Shift for straight lines.",
    "Fills an area with the color (or the shader paint / pattern). Right-click uses the background color.",
    "Draw a line from where the foreground color starts to where the background color ends; let go to fill. Shift snaps the angle, Esc cancels.",
    "Click to drop a bouncy ball in your color, pattern or shader: it bounces up and down forever with a cartoon squash. Right-click uses the background color.",
    "Click to pick the foreground color, right-click for the background color.",
    "Click to zoom in, right-click to zoom out.",
    "Paints with the selected shader: animated paint that lives in the picture. Pick one in the bottom row.",
    "Click to plant: a bare tree grows up through the picture pushing it aside, with bark in your color / pattern / shader. Plant more while it grows.",
    "Draws a free-form line one pixel wide.", "Paints with the chosen brush size.", "Draws with a slanted nib.",
    "Right-click (or Alt+click) to set the source, then paint to copy from it.",
    "Sprays paint. Drips run down from it; hold it still in one spot for longer, thicker drips.",
    "Click to place text, then type. Enter for a new line, Esc or click elsewhere to finish.",
    "Drag a box: runs of pixels brighter than the threshold get sorted by brightness, in the direction picked below.",
    "Hold it over the picture and the paint melts and drains downward in drippy streaks.",
    "Drag to draw a line. Shift snaps to 45 degrees.", "Drag a line, then click twice to bend it.",
    "Click corners; double-click or click the first corner to finish.",
    "Drag a flight path: a bottle rocket whooshes along it (then on off the canvas) leaving a smoke trail in your color, pattern or shader.",
    "Drag to draw a rectangle. Shift makes a square.", "Drag to draw an ellipse. Shift makes a circle.", "Drag to draw a rounded rectangle.",
    "Drag to draw a speech bubble.", "Click to drop a lit bomb. When the fuse burns down it blows the paint apart in rippling shock waves and throws debris around.",
    "Drag from one point to another: a big red arrow pointing at the second point. Shift snaps the angle to 15 degrees.",
    "Hold it over the picture to twirl it round; the longer you hold, the more it twists. Right-click twirls the other way.",
    "Drag along the ground to grow blades of grass in your color; they sway in the wind. Right-click grows them in the background color.",
    "Hold it down and something else takes the pen: it draws on its own around your cursor. The sigils below pick what's possessing it.",
    "Grab the car by its front passenger tire and fling it around: it slides, spins and drifts, leaving tire marks in your color / pattern / shader. Click away from the car to put it there.",
    "Click to shoot paintballs at the picture: they burst into splats that drip, in your color / pattern / shader. Right-click shoots the background color.",
    "Fire, three ways (pick below): a blowtorch that scorches the picture and burns holes in it, flames that flicker for real, and lava that flows down and melts through the colors.",
    "Press where the pointer is and drag to aim: the beam bounces off the canvas edges (and off lines you've drawn, if you like) and shimmers. Let go to keep it.",
    "Click to shine a ray of light down from the top of the picture through that spot, a random width each time, glowing and shimmering. The mouse wheel tilts it. Right-click uses the background color.",
    "Click to stick on a googly eye; its pupil rolls back and forth along the bottom, or round and round the rim (pick below). Drag to make it bigger or smaller than the set size.",
    "Drag a line: it's drawn as a heart monitor's trace made of twisted chrome barbed wire, and a beat sweeps along it once a second. Shift snaps the angle.",
    "Click: lightning strikes down from the top of the picture to that spot. Drag: a bolt arcs between where you pressed and where you let go. It flashes, flickers and strikes again along a new path, in your color. Right-click uses the background color.",
    "A see-through highlighter that never builds up within one stroke.",
    "Click to let a colony of termites loose on the layer (hold to keep more coming): they wander through the paint chewing see-through tunnels with gnawed edges, until they've had their fill.",
    "Click to tie a balloon there, in your color / pattern / shader (right-click: the background color). Each one bobs up and down on its own beat and stays, GIFs too. The laser, fire, the bomb and the drift car pop them.",
    "Draw with a glowing glass tube, like a neon sign, in your color / pattern / shader: it lights up what's round it and flickers as fast as you like. Right-click uses the background color. Shift draws a straight tube." };

// what the screen shader gets every frame (std140 layout, see shaders/screen.frag)
struct UBOData {
    float view[4], canvas[4], clip[4], misc[4];
    float layer[64][4];
    struct { float rect[4], info[4]; } sw[80];
    float ball[512 * 5][4];   // the document's bouncy balls (Doc::balls), 5 rows each
    float pat[96][4];         // the patterns, for the scrolling-pattern paints (2 rows per 16 bits)
    float swScale[80];        // each swatch's pattern magnification (0 = 1x)
    float neon[512][4];       // the neon signs' paints (g_neonRecs), 2 rows each
};

// ---- colours ----
static u32 g_fg = HEX(0x000000), g_bg = HEX(0xFFFFFF);
static u32 g_pal[128];
static int g_pattern = 0, g_fx = 0;
// the concept's 2 x 64 palette, exactly; its white shows as FFF8FF on screen, but paints real white
static const int PAL_CLEAR = 127;   // the last palette well is always "transparent" (paints see-through)
static void initPalette() { for (int i = 0; i < 128; i++) g_pal[i] = (SK_PAL[i] & 0xFFFFFF) == (HEX(0xFFF8FF) & 0xFFFFFF) ? HEX(0xFFFFFF) : SK_PAL[i]; g_pal[PAL_CLEAR] = 0; }
static const int PALETTE_VERSION = 3;   // older ini palettes are ignored

// ---- tool state & settings ----
static int g_tool = T_PENCIL, g_prevTool = T_PENCIL;
static int g_brushSize = 4, g_eraserSize = 8, g_lineWidth = 1, g_airSize = 12, g_markerSize = 12, g_shaderSize = 14;
static int g_bombSize = 120;          // blast diameter in pixels
// how many bombs are piled up for a blast that size: the bombs never grow, a bigger bang takes more of them
static inline int bombCount(int blast) {
    static const int from[13] = { 0, 60, 100, 140, 170, 200, 250, 300, 350, 420, 480, 540, 600 }, n[13] = { 1, 2, 3, 4, 5, 6, 7, 8, 10, 12, 15, 18, 21 };
    int k = 0; while (k < 12 && blast >= from[k + 1]) k++; return n[k];
}
// goochie: "the bomb pile should be circular and not a triangle": n places in rings round the middle, neighbours sp
// apart, the innermost ring first; seed turns the rings (0 = the first of each at the top)
struct PileSpot { float x, y; };
static inline std::vector<PileSpot> bombRings(int n, float sp, u32 seed) {
    int ring[3] = { n, 0, 0 };
    if (n >= 18) { ring[0] = 1; ring[1] = n / 3; ring[2] = n - 1 - n / 3; }
    else if (n >= 10) { ring[0] = (n + 2) / 4; ring[1] = n - ring[0]; }
    else if (n >= 6) { ring[0] = 1; ring[1] = n - 1; }
    std::vector<PileSpot> v; float r = 0;
    for (int k = 0; k < 3 && ring[k]; k++) {
        int m = ring[k]; float fit = m > 1 ? sp / (2 * sinf(3.1415927f / m)) : 0.f; r = k ? tmax(r + sp * 0.92f, fit) : fit;
        float a0 = -1.5707963f + (seed ? (float)((seed >> (k * 7)) % 360) * 0.0174533f : 0.f);
        for (int i = 0; i < m; i++) { float a = a0 + i * 6.2831853f / m; v.push_back({ cosf(a) * r, sinf(a) * r }); }
    }
    return v;
}
static int g_sortDir = 0, g_sortThresh = 60;   // pixel sort: 0 right, 1 down, 2 left, 3 up; brightness 0..255 a run must be over
static int g_drainSize = 32, g_planeSize = 10;  // pixel drain brush, airplane contrail thickness
static int g_grassSize = 30, g_grassDensity = 2; // grass blade height; how thick it grows (0 sparse .. 3 lush)
static int g_ballSize = 24, g_ballHeight = 140, g_ballSquish = 2;   // ball diameter, bounce height, squash (0 none .. 3 jelly)
static int g_twirlSize = 80, g_twirlCCW = 0, g_twirlSpeed = 1;   // twirl: diameter, direction (0 clockwise), speed 0..2
static int g_fireMode = 1, g_torchSize = 30, g_flameSize = 60, g_lavaSize = 40;   // fire: 0 torch, 1 flames, 2 lava; each mode's own size
static const char* FIRE_MODE_NAMES[3] = { "Blowtorch: hold it over the picture to scorch it; keep going and it burns right through, the edges left glowing",
                                          "Flames: paint fire that really flickers and leaps (the tongues come and go, showing what's behind them)",
                                          "Lava: hold to pour; it flows down over several seconds, melting through the colors (light ones melt faster than dark ones), then crusts over" };
static int g_pbSize = 40, g_pbMode = 1;
static int g_laserSize = 6, g_laserWalls = 1;   // beam width; 0 bounces off the canvas edges only, 1 off dark paint too
static const char* LASER_WALL_NAMES[2] = { "Bounces off the canvas edges only (it goes straight through the paint)",
                                           "Bounces off the canvas edges and off paint: anything clearly a different colour from where the pointer starts is a wall, so draw some lines and it ricochets between them" };   // paintball: splat size; 0 single shot, 1 full auto, 2 shotgun
static int g_raySize = 60, g_rayStrength = 70, g_rayAngle = 15;   // god rays: widest ray at the top (each one random up to this), brightness %, tilt in degrees (0 = straight down)
static int g_eyeSize = 30, g_eyeMode = 0;   // googly eyes: diameter; 0 pupil rolls back and forth, 1 round in a circle
static const char* EYE_MODE_NAMES[2] = { "Back and forth: the pupil rolls from side to side along the bottom, wobbling", "Round and round: the pupil rolls in a circle round the rim" };
static int g_termiteSize = 4, g_termiteCount = 6;   // termites: tunnel width; how many come out per click
static int g_balloonSize = 40;                      // balloons: how wide
static int g_neonSize = 6, g_neonBad = 0;           // neon sign: tube thickness; 1 = a faulty tube that keeps cutting out
static int g_neonSpeed = 3;                         // how fast it flickers: 0 a steady light .. 10 frantic (see neonRate in fx.glsl)
static int g_wireSize = 5, g_wireBeat = 50;   // heartbeat wire: wire thickness; how tall the beats are
static bool g_pencilPP = false;   // the pencil's pixel perfect mode (no L-shaped corners in freehand lines)
static int g_brushHatch = 0;   // the brush paints: 0 solid, 1 hatched, 2 cross-hatched
static int g_arrowSize = 10;   // red arrow: shaft thickness
static int g_arrowCircle = 0, g_arrowRadius = 40, g_arrowRing = 6;   // the magnifier ring on its tip: on/off, radius (mouse wheel), ring thickness
static int g_boltSize = 4, g_boltBranch = 2;   // lightning: bolt thickness; how much it forks (0 none .. 3 lots)
static const char* PB_MODE_NAMES[3] = { "Single shot: one paintball per click", "Full auto: hold the button down to keep firing", "Shotgun: a spread of five smaller paintballs per click" };
static int g_driftSize = 70, g_driftGrip = 1;   // drift car: length in pixels; tires 0 ice, 1 drift, 2 sticky
static const char* DRIFT_GRIP_NAMES[3] = { "Ice: it barely grips, spins out and slides for ages", "Drift: grips a little, then breaks loose and slides sideways", "Sticky tires: grips hard, only slides when you really fling it" };
static int g_possSize = 6, g_possMode = 0, g_possReach = 1;   // possessed marker: nib size, which spirit (0..5), how far it strays (0..2)
static const char* POSS_NAMES[6] = { "The Eye: wanders around your cursor on a leash", "The Spiral: grows out of your cursor, a new width every stroke",
                                     "The Broken Arrow: your strokes come out in a random direction that keeps changing", "The Pentagram: draws stars around your cursor",
                                     "The Lightning: follows you, trembling, with sudden jerks", "The Rage: scribbles like someone drawing angrily, out of their mind" };
static const char* POSS_SIGILS[6][9] = {
    { ".........", "...kkk...", ".kk...kk.", "k...k...k", "k..kkk..k", "k...k...k", ".kk...kk.", "...kkk...", "........." },
    { "..kkkkk..", ".k.....k.", "k..kkk..k", "k.k...k.k", "k.k.k.k.k", "k.k..kk.k", "k..k....k", ".k..kkkk.", "..k......" },
    { "......kk.", ".......kk", "......k.k", ".....k...", "...k.....", "..k......", ".k.......", "k........", "........." },
    { "....k....", "...k.k...", "kkkkkkkkk", ".k.k.k.k.", "..k...k..", ".k.k.k.k.", ".k..k..k.", "k.k...k.k", "kk.....kk" },
    { ".....kk..", "....kk...", "...kk....", "..kkkkk..", "....kk...", "...kk....", "..kk.....", ".kk......", ".k......." },
    { "k.k...k.k", ".k.k.k.k.", "kk.kkk.kk", ".kk.k.kk.", "k.kk.kk.k", ".kk.k.kk.", "kk.kkk.kk", ".k.k.k.k.", "k.k...k.k" } };
static int g_treeSize = 180, g_treeShape = 1;   // tree height; 0 slim, 1 oak, 2 wide, 3 weeping
static const float BALL_SQUISH[4] = { 0.f, 0.5f, 1.f, 1.6f };
static const char* BALL_SQUISH_NAMES[4] = { "no squash (a hard ball)", "a little squash", "cartoon squash", "jelly" };
static int g_fxScale = 1;            // how big patterns and shader paints are drawn (1, 2, 3 or 4 x)
static int g_fillStyle = 0;           // 0 outline, 1 outline + fill, 2 fill
static int g_overspray = 40;          // spray can: 0..100, how far and how much faint misted paint lands around the spray
// spray can caps (nozzles): size factor, ellipse x / y, tilt, how the dots spread (lower = flatter, more even),
// feathered edge fraction, overspray factor, paint rate factor
struct SprayCap { const char* name; const char* hint; float rScale, sx, sy, ang, expo, soft, os, rate; };
static const SprayCap SPRAY_CAPS[] = {
    { "Stock",  "Stock cap: the can's own nozzle, medium spray",                                1.0f, 1.f,  1.f,   0.f,   0.62f, 0.f,  1.0f, 1.0f },
    { "Skinny", "Skinny cap: thin, sharp lines with hardly any overspray",                      0.45f, 1.f, 1.f,   0.f,   0.45f, 0.f,  0.3f, 1.6f },
    { "Fat",    "Fat cap: wide, soft-edged spray for fills, more overspray",                    1.8f, 1.f,  1.f,   0.f,   0.75f, 0.35f, 1.4f, 1.1f },
    { "Flat",   "Calligraphy (flat) cap: a tilted flat fan, thick one way and thin the other", 1.4f, 1.f,  0.22f, -0.6f, 0.55f, 0.f,  0.8f, 1.3f },
};
static const int SPRAY_CAP_COUNT = 4;
static int g_sprayCap = 0;
// goochie: AA is off by default everywhere (shapes / brush "AA" here, text "Smooth" in textfont.h)
static bool g_smooth = false, g_selTransparent = false, g_gradRadial = false, g_grid = true, g_animate = true;
static int g_tolerance = 0;
static float g_fxSpeed = 1.f;

static int* toolSizePtr(int t) {
    switch (t) {
    case T_BRUSH: case T_CALLIG: case T_STAMP: return &g_brushSize;
    case T_TWIRL: return &g_twirlSize;
    case T_ERASER: return &g_eraserSize; case T_AIRBRUSH: return &g_airSize; case T_MARKER: return &g_markerSize; case T_SHADER: return &g_shaderSize; case T_BOMB: return &g_bombSize;
    case T_DRAIN: return &g_drainSize; case T_PLANE: return &g_planeSize; case T_GRASS: return &g_grassSize; case T_BALL: return &g_ballSize; case T_TREE: return &g_treeSize; case T_POSSESSED: return &g_possSize; case T_DRIFT: return &g_driftSize; case T_PAINTBALL: return &g_pbSize;
    case T_LASER: return &g_laserSize;
    case T_TEXT: return &g_textSize;
    case T_RAYS: return &g_raySize;
    case T_EYES: return &g_eyeSize;
    case T_WIRE: return &g_wireSize;
    case T_TERMITES: return &g_termiteSize;
    case T_BALLOON: return &g_balloonSize;
    case T_NEON: return &g_neonSize;
    case T_LIGHTNING: return &g_boltSize;
    case T_ARROW: return &g_arrowSize;
    case T_FIRE: return g_fireMode == 0 ? &g_torchSize : g_fireMode == 1 ? &g_flameSize : &g_lavaSize;
    case T_LINE: case T_CURVE: case T_POLYGON: case T_RECT: case T_ELLIPSE: case T_RRECT: case T_BUBBLE: return &g_lineWidth;
    }
    return 0;
}

// ---- view (window pixels) ----
static float g_scale = 1.f;      // UI pixels -> window pixels (can be fractional: 1.25, 1.5 ...)
static float g_uiScale = 0.f;    // what Ctrl +/- picked; 0 = follow the monitor's DPI
static const float UI_SCALES[] = { 1.f, 1.25f, 1.5f, 1.75f, 2.f, 2.25f, 2.5f, 3.f, 3.5f, 4.f };
static const int UI_SCALE_COUNT = sizeof UI_SCALES / sizeof UI_SCALES[0];
static int g_winW = 1280, g_winH = 720;
static float g_zoom = 1.f, g_panX = 0, g_panY = 0;   // canvas top-left relative to the view's top-left, window pixels
static const float ZOOMS[] = { 0.125f, 0.25f, 0.33333f, 0.5f, 0.66667f, 1, 2, 3, 4, 6, 8, 12, 16, 24, 32, 48 };

// ---- misc ----
static std::vector<std::string> g_recent;
static std::string g_status, g_toast; static double g_toastUntil = 0;
static double g_now = 0, g_fxTime = 0;
static std::string g_lastDir;
static std::string g_cfgPath;
static bool g_quitNow = false;

static void toast(const std::string& s, double secs = 3.0) { g_toast = s; g_toastUntil = g_now + secs; }
static void addRecent(const std::string& p) {
    g_recent.erase(std::remove(g_recent.begin(), g_recent.end(), p), g_recent.end());
    g_recent.insert(g_recent.begin(), p); if (g_recent.size() > 10) g_recent.resize(10);
}
// ---- achievements (goochie): what you've done, kept in ggpaint.ini; the list and the popups are in achieve.h ----
struct AchStats {
    std::map<std::string, int> n;                  // counters: strokes, bombs, undos, saves, gifs, dithers, trees, colonies, dev, maxlayers, zoommax, night
    std::set<u32> cols; std::set<int> pats, fxs, tools, poss;   // colours / patterns / shaders / tool buttons / possessed sigils used
    std::set<std::string> got;                     // unlocked achievement ids
};
static AchStats g_achS;
static bool g_achTrack = true;   // goochie: Options can pause achievement tracking (nothing is counted or unlocked while off)
// the AI connector (ainet.h, ai.h): on, just for this run (the bridge opened the window), its address, the key, the pace (0 slow .. 3 instant)
static bool g_aiOn = false, g_aiSession = false; static int g_aiPort = 7801, g_aiPace = 1; static std::string g_aiKey;
static bool g_aiActing = false, g_aiActed = false;   // the AI is doing something this very moment / did this frame: that earns you no achievements
static std::string achJoin(const std::set<int>& s) { std::string r; for (int v : s) r += (r.empty() ? "" : ",") + std::to_string(v); return r; }
static void achSplitInts(const std::string& v, std::set<int>& out) { size_t a = 0; while (a < v.size()) { size_t b = v.find(',', a); if (b == std::string::npos) b = v.size(); if (b > a) out.insert(atoi(v.substr(a, b - a).c_str())); a = b + 1; } }
static void achSave(FILE* f) {
    for (auto& kv : g_achS.n) fprintf(f, "ach.n.%s=%d\n", kv.first.c_str(), kv.second);
    std::string c; for (u32 v : g_achS.cols) { char b[12]; snprintf(b, sizeof b, "%06x", v & 0xFFFFFF); c += (c.empty() ? "" : ",") + std::string(b); }
    fprintf(f, "ach.cols=%s\nach.pats=%s\nach.fxs=%s\nach.tools=%s\nach.poss=%s\n", c.c_str(), achJoin(g_achS.pats).c_str(), achJoin(g_achS.fxs).c_str(), achJoin(g_achS.tools).c_str(), achJoin(g_achS.poss).c_str());
    std::string g; for (auto& s : g_achS.got) g += (g.empty() ? "" : ",") + s;
    fprintf(f, "ach.got=%s\nach.track=%d\n", g.c_str(), g_achTrack ? 1 : 0);
}
static bool achLoad(const std::string& k, const std::string& v) {
    if (k.compare(0, 4, "ach.") != 0) return false;
    if (k == "ach.track") g_achTrack = atoi(v.c_str()) != 0;
    else if (k.compare(0, 6, "ach.n.") == 0) g_achS.n[k.substr(6)] = atoi(v.c_str());
    else if (k == "ach.cols") { size_t a = 0; while (a < v.size()) { size_t b = v.find(',', a); if (b == std::string::npos) b = v.size(); if (b > a) g_achS.cols.insert((u32)strtoul(v.substr(a, b - a).c_str(), 0, 16)); a = b + 1; } }
    else if (k == "ach.pats") achSplitInts(v, g_achS.pats); else if (k == "ach.fxs") achSplitInts(v, g_achS.fxs);
    else if (k == "ach.tools") achSplitInts(v, g_achS.tools); else if (k == "ach.poss") achSplitInts(v, g_achS.poss);
    else if (k == "ach.got") { size_t a = 0; while (a < v.size()) { size_t b = v.find(',', a); if (b == std::string::npos) b = v.size(); if (b > a) g_achS.got.insert(v.substr(a, b - a)); a = b + 1; } }
    return true;
}

// settings saved before AA went off by default (no "aav" line) don't bring it back on: AA starts off once, after
// that whatever you pick is remembered
static const int AA_VERSION = 1;
static void saveConfig() {
    if (g_cfgPath.empty()) return;
    FILE* f = platFopen(g_cfgPath, "wb"); if (!f) return;
    fprintf(f, "fg=%08x\nbg=%08x\nbrush=%d\neraser=%d\nline=%d\nair=%d\nmarker=%d\nshadersize=%d\nfillstyle=%d\nsmooth=%d\ngrid=%d\nanimate=%d\ntextsize=%d\ntol=%d\nspeed=%g\nlastdir=%s\n",
            g_fg, g_bg, g_brushSize, g_eraserSize, g_lineWidth, g_airSize, g_markerSize, g_shaderSize, g_fillStyle, g_smooth, g_grid, g_animate, g_textSize, g_tolerance, g_fxSpeed, g_lastDir.c_str());
    fprintf(f, "uiscale=%g\n", g_uiScale);
    fprintf(f, "ai=%d\naiport=%d\naipace=%d\naikey=%s\n", g_aiOn && !g_aiSession ? 1 : 0, g_aiPort, g_aiPace, g_aiKey.c_str());
    fprintf(f, "textfont=%s\ntextaa=%d\ntextvert=%d\nbubblestyle=%d\n", g_textFont.c_str(), g_textAA ? 1 : 0, g_textVert ? 1 : 0, g_bubbleStyle);
    fprintf(f, "overspray=%d\nspraycap=%d\nbomb=%d\nfxscale=%d\n", g_overspray, g_sprayCap, g_bombSize, g_fxScale);
    fprintf(f, "sortdir=%d\nsortthresh=%d\ndrain=%d\nplane=%d\n", g_sortDir, g_sortThresh, g_drainSize, g_planeSize);
    fprintf(f, "grass=%d\ngrassdensity=%d\n", g_grassSize, g_grassDensity);
    fprintf(f, "ball=%d\nballheight=%d\nballsquish=%d\n", g_ballSize, g_ballHeight, g_ballSquish);
    fprintf(f, "tree=%d\ntreeshape=%d\n", g_treeSize, g_treeShape);
    fprintf(f, "twirl=%d\ntwirlccw=%d\ntwirlspeed=%d\n", g_twirlSize, g_twirlCCW, g_twirlSpeed);
    fprintf(f, "driftcar=%d\ndriftgrip=%d\n", g_driftSize, g_driftGrip);
    fprintf(f, "paintball=%d\npaintballmode=%d\n", g_pbSize, g_pbMode);
    fprintf(f, "laser=%d\nlaserwalls=%d\n", g_laserSize, g_laserWalls);
    fprintf(f, "rays=%d\nraystrength=%d\nrayangle=%d\n", g_raySize, g_rayStrength, g_rayAngle);
    fprintf(f, "eyes=%d\neyemode=%d\n", g_eyeSize, g_eyeMode);
    fprintf(f, "wire=%d\nwirebeat=%d\n", g_wireSize, g_wireBeat);
    fprintf(f, "termites=%d\ntermitecount=%d\nballoon=%d\nneon=%d\nneonbad=%d\nneonspeed=%d\n", g_termiteSize, g_termiteCount, g_balloonSize, g_neonSize, g_neonBad, g_neonSpeed);
    fprintf(f, "bolt=%d\nboltbranch=%d\narrow=%d\n", g_boltSize, g_boltBranch, g_arrowSize);
    fprintf(f, "brushhatch=%d\n", g_brushHatch);
    fprintf(f, "pencilpp=%d\n", g_pencilPP ? 1 : 0);
    fprintf(f, "arrowcircle=%d\narrowradius=%d\narrowring=%d\n", g_arrowCircle, g_arrowRadius, g_arrowRing);
    fprintf(f, "firemode=%d\ntorch=%d\nflame=%d\nlava=%d\n", g_fireMode, g_torchSize, g_flameSize, g_lavaSize);
    fprintf(f, "possessed=%d\npossmode=%d\npossreach=%d\n", g_possSize, g_possMode, g_possReach);
    fprintf(f, "palv=%d\naav=%d\n", PALETTE_VERSION, AA_VERSION);
    for (int i = 0; i < 128; i++) fprintf(f, "pal%d=%08x\n", i, g_pal[i]);
    for (auto& r : g_recent) fprintf(f, "recent=%s\n", r.c_str());
    achSave(f);
    fclose(f);
}
static void loadConfig() {
    FILE* f = platFopen(g_cfgPath, "rb"); if (!f) return;
    char line[8192]; g_recent.clear(); g_achS = AchStats(); bool palOk = false; int aaVer = 0; bool fileSmooth = false, fileTextAA = false;
    while (fgets(line, sizeof line, f)) {
        std::string s = line; while (!s.empty() && (s.back() == '\n' || s.back() == '\r')) s.pop_back();
        size_t e = s.find('='); if (e == std::string::npos) continue;
        std::string k = s.substr(0, e), v = s.substr(e + 1); int iv = atoi(v.c_str()); u32 hv = (u32)strtoul(v.c_str(), 0, 16);
        if (achLoad(k, v)) continue;
        if (k == "fg") g_fg = hv; else if (k == "bg") g_bg = hv; else if (k == "brush") g_brushSize = tclamp(iv, 1, 200); else if (k == "eraser") g_eraserSize = tclamp(iv, 1, 200);
        else if (k == "line") g_lineWidth = tclamp(iv, 1, 100); else if (k == "air") g_airSize = tclamp(iv, 2, 200); else if (k == "marker") g_markerSize = tclamp(iv, 1, 200);
        else if (k == "shadersize") g_shaderSize = tclamp(iv, 1, 200); else if (k == "fillstyle") g_fillStyle = tclamp(iv, 0, 2); else if (k == "smooth") fileSmooth = iv != 0; else if (k == "aav") aaVer = iv;
        else if (k == "grid") g_grid = iv != 0; else if (k == "animate") g_animate = iv != 0; else if (k == "textscale") g_textSize = tclamp(iv * 12, 4, 400);
        else if (k == "textsize") g_textSize = tclamp(iv, 4, 400); else if (k == "textfont") g_textFont = v; else if (k == "textaa") fileTextAA = iv != 0; else if (k == "textvert") g_textVert = iv != 0; else if (k == "bubblestyle") g_bubbleStyle = tclamp(iv, 0, 2);
        else if (k == "uiscale") { float s = (float)atof(v.c_str()); g_uiScale = s >= 1.f ? tmin(s, 4.f) : 0.f; }
        else if (k == "tol") g_tolerance = tclamp(iv, 0, 255); else if (k == "speed") g_fxSpeed = tclamp((float)atof(v.c_str()), 0.f, 4.f);
        else if (k == "ai") g_aiOn = iv != 0; else if (k == "aiport") g_aiPort = tclamp(iv, 1024, 65000); else if (k == "aipace") g_aiPace = tclamp(iv, 0, 3);
        else if (k == "aikey") { g_aiKey = v.find_first_not_of("0123456789abcdefghijklmnopqrstuvwxyz") == std::string::npos ? v : std::string(); }
        else if (k == "overspray") g_overspray = tclamp(iv, 0, 100);
        else if (k == "bomb") g_bombSize = tclamp(iv, 10, 600);
        else if (k == "fxscale") g_fxScale = tclamp(iv, 1, 4);
        else if (k == "sortdir") g_sortDir = tclamp(iv, 0, 3);
        else if (k == "sortthresh") g_sortThresh = tclamp(iv, 0, 255);
        else if (k == "drain") g_drainSize = tclamp(iv, 2, 200);
        else if (k == "plane") g_planeSize = tclamp(iv, 2, 80);
        else if (k == "grass") g_grassSize = tclamp(iv, 4, 120);
        else if (k == "grassdensity") g_grassDensity = tclamp(iv, 0, 3);
        else if (k == "ball") g_ballSize = tclamp(iv, 4, 200);
        else if (k == "ballheight") g_ballHeight = tclamp(iv, 0, 600);
        else if (k == "ballsquish") g_ballSquish = tclamp(iv, 0, 3);
        else if (k == "tree") g_treeSize = tclamp(iv, 30, 600);
        else if (k == "treeshape") g_treeShape = tclamp(iv, 0, 3);
        else if (k == "twirl") g_twirlSize = tclamp(iv, 4, 600);
        else if (k == "twirlccw") g_twirlCCW = tclamp(iv, 0, 1);
        else if (k == "twirlspeed") g_twirlSpeed = tclamp(iv, 0, 2);
        else if (k == "driftcar") g_driftSize = tclamp(iv, 20, 300);
        else if (k == "driftgrip") g_driftGrip = tclamp(iv, 0, 2);
        else if (k == "paintball") g_pbSize = tclamp(iv, 4, 200);
        else if (k == "paintballmode") g_pbMode = tclamp(iv, 0, 2);
        else if (k == "firemode") g_fireMode = tclamp(iv, 0, 2);
        else if (k == "laser") g_laserSize = tclamp(iv, 1, 40);
        else if (k == "laserwalls") g_laserWalls = tclamp(iv, 0, 1);
        else if (k == "rays") g_raySize = tclamp(iv, 4, 400);
        else if (k == "raystrength") g_rayStrength = tclamp(iv, 5, 100);
        else if (k == "rayangle") g_rayAngle = tclamp(iv, -75, 75);
        else if (k == "eyes") g_eyeSize = tclamp(iv, 4, 126);
        else if (k == "eyemode") g_eyeMode = tclamp(iv, 0, 1);
        else if (k == "wire") g_wireSize = tclamp(iv, 2, 24);
        else if (k == "wirebeat") g_wireBeat = tclamp(iv, 10, 200);
        else if (k == "termites") g_termiteSize = tclamp(iv, 1, 40);
        else if (k == "balloon") g_balloonSize = tclamp(iv, 8, 300);
        else if (k == "neon") g_neonSize = tclamp(iv, 2, 60);
        else if (k == "neonbad") g_neonBad = tclamp(iv, 0, 1);
        else if (k == "neonspeed") g_neonSpeed = tclamp(iv, 0, 10);
        else if (k == "termitecount") g_termiteCount = tclamp(iv, 1, 40);
        else if (k == "bolt") g_boltSize = tclamp(iv, 1, 30);
        else if (k == "boltbranch") g_boltBranch = tclamp(iv, 0, 3);
        else if (k == "arrow") g_arrowSize = tclamp(iv, 2, 80);
        else if (k == "brushhatch") g_brushHatch = tclamp(iv, 0, 2);
        else if (k == "pencilpp") g_pencilPP = iv != 0;
        else if (k == "arrowcircle") g_arrowCircle = tclamp(iv, 0, 1);
        else if (k == "arrowradius") g_arrowRadius = tclamp(iv, 6, 300);
        else if (k == "arrowring") g_arrowRing = tclamp(iv, 1, 40);
        else if (k == "torch") g_torchSize = tclamp(iv, 2, 200);
        else if (k == "flame") g_flameSize = tclamp(iv, 8, 124);
        else if (k == "lava") g_lavaSize = tclamp(iv, 4, 200);
        else if (k == "possessed") g_possSize = tclamp(iv, 1, 120);
        else if (k == "possmode") g_possMode = tclamp(iv, 0, 5);
        else if (k == "possreach") g_possReach = tclamp(iv, 0, 2);
        else if (k == "spraycap") g_sprayCap = tclamp(iv, 0, SPRAY_CAP_COUNT - 1);
        else if (k == "lastdir") g_lastDir = v; else if (k == "recent" && !v.empty()) g_recent.push_back(v);
        else if (k == "palv") palOk = iv == PALETTE_VERSION;
        else if (palOk && k.compare(0, 3, "pal") == 0) { int i = atoi(k.c_str() + 3); if (i >= 0 && i < 128 && i != PAL_CLEAR) g_pal[i] = hv; }
    }
    fclose(f);
    if (aaVer >= AA_VERSION) { g_smooth = fileSmooth; g_textAA = fileTextAA; } else { g_smooth = false; g_textAA = false; }
}
