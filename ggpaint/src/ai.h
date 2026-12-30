#pragma once
// The AI connector's app side (usbTypeF: "can perform any action a human can in the program, it should show what its doing
// in real time every step updated in real time"). Requests from ainet.h are turned into steps, and the steps are played on
// the main thread at a speed you can follow: a second mouse pointer with the program's name glides to the real buttons and
// clicks them, strokes are drawn along their path, and the AI panel over the picture lists every step while it happens.
// Everything goes through the same handlers as your own mouse and keyboard, so undo, options and dialogs just work.
#include "ainet.h"

// ---------------------------------------------------------------- the run in progress ----------------------------------------------------------------
struct AiStep { std::string what; std::function<bool(double)> run; };   // run gets the seconds since the last frame, true = done. what is empty for the pointer's trips
struct AiRun {
    AiJobP job; std::deque<AiStep> steps; size_t at = 0; bool begun = false, fail = false, holding = false; int btn = 0, mods = 0;
    int shown = 0, total = 0; float frac = 0; double wait = 0, dwell = 0.1, len = 0, still = 0; float v = 1600; int glides = 0, tool = 0;
    std::string text; std::vector<u8> png; std::string toast0; double toastT0 = 0; bool wantLook = false;
};
static AiRun g_ar;
static bool g_aiPaused = false, g_aiBlocked = false;   // blocked: you pressed Stop; nothing is accepted until you press Allow again
static std::string g_aiSay, g_aiNowText, g_aiWho;      // the program's own words; the step being done; the last program that called
static double g_aiLastBusy = -100;
static struct { float x = 0, y = 0; bool placed = false; double click = -10; } g_aiCur;   // the AI's pointer, window pixels
struct AiLogLine { std::string t; int st; bool head; };   // st: 0 going on, 1 done, 2 failed
static std::deque<AiLogLine> g_aiLog;
static const char* const AI_PACES[4] = { "Slow", "Normal", "Fast", "Instant" };
static bool g_aiWantShot = false, g_aiShotDone = false;   // main.cpp's frame() reads the window back when asked

static void aiFail(const std::string& m) { if (!g_ar.fail) { g_ar.fail = true; g_ar.text = m; } }
static void aiStep(const std::string& what, std::function<bool(double)> f) { AiStep s; s.what = what; s.run = std::move(f); g_ar.steps.push_back(std::move(s)); if (!what.empty()) g_ar.total++; }
static void aiLogAdd(const std::string& t, bool head) { AiLogLine l; l.t = t; l.st = 0; l.head = head; g_aiLog.push_back(l); while (g_aiLog.size() > 400) g_aiLog.pop_front(); }
static bool aiInstant() { return g_aiPace == 3; }

// ---- the pointer ----
static float aiCX(float cx) { return originX() + cx * g_zoom; }   // canvas -> window
static float aiCY(float cy) { return originY() + cy * g_zoom; }
static void aiAt(float wx, float wy) { g_aiCur.x = wx; g_aiCur.y = wy; g_aiCur.placed = true; g_mxP = wx; g_myP = wy; g_m.x = (int)floorf(wx / g_scale); g_m.y = (int)floorf(wy / g_scale); updateCanvasMouse(); }
static bool aiGlideTo(double dt, float tx, float ty) {
    if (!g_aiCur.placed) aiAt((LY.view.x0 + LY.view.w() / 2.f) * g_scale, (LY.view.y0 + LY.view.h() / 2.f) * g_scale);
    float dx = tx - g_aiCur.x, dy = ty - g_aiCur.y, d = sqrtf(dx * dx + dy * dy), m = tmax(g_ar.v * 1.6f * (float)dt, d * tmin(1.f, (float)dt * 7.f));
    bool there = aiInstant() || d <= m; float x = there ? tx : g_aiCur.x + dx / d * m, y = there ? ty : g_aiCur.y + dy / d * m;
    aiAt(x, y);
    if (Dialog* D = topDialog()) D->move(g_m.x, g_m.y); else if (g_cap == CAP_NONE && TS.overView && TS.polyOn) toolMove(TS.mcx, TS.mcy);   // hints, rubber bands
    return there;
}
static bool aiDwell(double dt) { g_ar.still += dt; if (!aiInstant() && g_ar.still < g_ar.dwell) return false; g_ar.still = 0; return true; }
static void aiGlide(std::function<void(float&, float&)> where) { g_ar.glides++; aiStep("", [where](double dt) { float x = 0, y = 0; where(x, y); return aiGlideTo(dt, x, y); }); }
static void aiMid(const IRect& r, float& x, float& y) { x = (r.x0 + r.w() / 2 + 0.5f) * g_scale; y = (r.y0 + r.h() / 2 + 0.5f) * g_scale; }

// a real click on a piece of the interface; skip: nothing to do after all (it's already picked)
static void aiClickOn(const std::string& what, std::function<IRect()> rect, int btn = 0, bool dbl = false, std::function<bool()> skip = nullptr, std::function<void()> after = nullptr) {
    auto ph = std::make_shared<int>(0); g_ar.glides++;
    aiStep(what, [=](double dt) {
        if (*ph == 0) { if (skip && skip()) return true; float x, y; aiMid(rect(), x, y); if (!aiGlideTo(dt, x, y)) return false; *ph = 1; }
        const int x = (int)g_aiCur.x, y = (int)g_aiCur.y;
        if (*ph == 1) {
            if (dbl) { appMouseButton(btn, true, x, y, false); appMouseButton(btn, false, x, y, false); }
            appMouseButton(btn, true, x, y, dbl); g_ar.holding = true; g_ar.btn = btn; g_aiCur.click = g_now; *ph = 2; if (!aiInstant()) return false;
        }
        if (!aiDwell(dt)) return false;
        g_ar.holding = false; appMouseButton(btn, false, x, y, false); if (after) after();
        return true;
    });
}
static void aiDo(const std::string& what, std::function<void()> f) { auto done = std::make_shared<bool>(false); aiStep(what, [=](double dt) { if (!*done) { *done = true; f(); if (g_ar.fail) return true; } return aiDwell(dt); }); }

// ---- the mouse on the canvas. Straight to the tools: a stroke that starts on a canvas handle or under the font bar is still a stroke ----
static void aiPress(int b, float cx, float cy, bool dbl = false) {
    aiAt(aiCX(cx), aiCY(cy)); g_aiCur.click = g_now; if (TS.textOn && g_tool == T_TEXT) commitText();
    g_m.down[b] = true; g_cap = CAP_CANVAS; toolDown(b, cx, cy, dbl); if (TS.btn < 0 && !TS.polyOn) g_cap = CAP_NONE;
    g_ar.holding = true; g_ar.btn = b;
}
static void aiDragTo(float cx, float cy) { aiAt(aiCX(cx), aiCY(cy)); if (g_cap == CAP_CANVAS) toolMove(cx, cy); }
static void aiLift(float cx, float cy) {
    const int b = g_ar.btn; aiAt(aiCX(cx), aiCY(cy)); g_m.down[b] = false; int cap = g_cap; g_cap = CAP_NONE; g_ar.holding = false;
    if (cap == CAP_CANVAS) toolUp(b, cx, cy); g_m.pressX = g_m.pressY = -1;
}
static void aiLetGo() {   // stopped half way: let go where it is, so what's drawn so far is one ordinary undo step
    if (!g_ar.holding) return;
    if (g_cap == CAP_CANVAS) aiLift((g_aiCur.x - originX()) / g_zoom, (g_aiCur.y - originY()) / g_zoom);
    else { g_ar.holding = false; g_m.pressX = g_m.pressY = -1; appMouseButton(g_ar.btn, false, (int)g_aiCur.x, (int)g_aiCur.y, false); }
}
// scroll (or zoom out) so you can see what's about to happen
static void aiShow(float x0, float y0, float x1, float y1) {
    x0 = tclamp(x0, 0.f, (float)g_doc.w); x1 = tclamp(x1, 0.f, (float)g_doc.w); y0 = tclamp(y0, 0.f, (float)g_doc.h); y1 = tclamp(y1, 0.f, (float)g_doc.h);
    const float vx = LY.view.x0 * g_scale, vy = LY.view.y0 * g_scale;
    auto fits = [&]() { return (x1 - x0) * g_zoom <= viewW() - 12 * g_scale && (y1 - y0) * g_zoom <= viewH() - 12 * g_scale; };
    if (aiCX(x0) >= vx && aiCY(y0) >= vy && aiCX(x1) <= vx + viewW() && aiCY(y1) <= vy + viewH()) return;
    for (int g = 0; g < 20 && !fits() && g_zoom > ZOOMS[0] + 1e-4f; g++) zoomStep(-1, vx + viewW() / 2, vy + viewH() / 2);
    g_panX = viewW() / 2 - (x0 + x1) / 2 * g_zoom; g_panY = viewH() / 2 - (y0 + y1) / 2 * g_zoom; clampPan();
}

// ---------------------------------------------------------------- reading the arguments ----------------------------------------------------------------
static std::string aiNorm(const std::string& s) { std::string o; for (char c : lowerStr(s)) if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) o += c; return o; }
static bool aiNumOf(const JV& v, double& n) {
    if (v.isNum()) { n = v.n; return true; } if (v.t == JV::BOOL) { n = v.b; return true; }
    if (v.isStr() && !v.s.empty()) { char* e = 0; n = strtod(v.s.c_str(), &e); return !*e && std::isfinite(n); } return false;
}
static double aiNum(const JV& a, const char* k, double lo, double hi, double def) {
    if (!a.has(k)) return def;
    double n = 0; if (!aiNumOf(a[k], n)) { aiFail(fmt("%s must be a number", k)); return def; }
    if (n < lo || n > hi) { aiFail(fmt("%s must be between %g and %g (got %g)", k, lo, hi, n)); return def; }
    return n;
}
static bool aiBool(const JV& a, const char* k, bool def = false) { double n; const JV& v = a[k]; if (v.isStr()) return aiNorm(v.s) == "true" || aiNorm(v.s) == "yes" || v.s == "1"; return aiNumOf(v, n) ? n != 0 : def; }
static int aiButton(const JV& a) { std::string s = aiNorm(a["button"].str("left")); if (s == "right") return 1; if (s == "middle") return 2; if (s != "left") aiFail("button must be left, right or middle"); return 0; }
static int aiMods(const JV& a) {
    int m = 0; std::string s; const JV& v = a["modifiers"]; if (v.isStr()) s = lowerStr(v.s); for (auto& e : v.a) s += " " + lowerStr(e.str());
    if (s.find("shift") != std::string::npos) m |= MOD_SHIFT; if (s.find("ctrl") != std::string::npos || s.find("control") != std::string::npos) m |= MOD_CTRL; if (s.find("alt") != std::string::npos) m |= MOD_ALT;
    return m;
}
static std::string aiHex(u32 c) { return CA(c) == 0 ? std::string("transparent") : CA(c) == 255 ? fmt("#%02X%02X%02X", CR(c), CG(c), CB(c)) : fmt("#%02X%02X%02X%02X", CR(c), CG(c), CB(c), CA(c)); }
static bool aiColorOf(const JV& v, u32& c) {
    if (v.t == JV::ARR && (v.a.size() == 3 || v.a.size() == 4)) {
        int q[4] = { 0, 0, 0, 255 }; for (size_t i = 0; i < v.a.size(); i++) { double n; if (!aiNumOf(v.a[i], n)) return false; q[i] = (int)tclamp(n, 0., 255.); }
        c = RGBA(q[0], q[1], q[2], q[3]); return true;
    }
    if (!v.isStr()) return false;
    static const struct { const char* n; u32 v; } N[] = { { "black", 0x000000 }, { "white", 0xFFFFFF }, { "red", 0xFF0000 }, { "green", 0x008000 }, { "lime", 0x00FF00 }, { "blue", 0x0000FF }, { "yellow", 0xFFFF00 },
        { "cyan", 0x00FFFF }, { "aqua", 0x00FFFF }, { "magenta", 0xFF00FF }, { "fuchsia", 0xFF00FF }, { "gray", 0x808080 }, { "grey", 0x808080 }, { "silver", 0xC0C0C0 }, { "maroon", 0x800000 }, { "olive", 0x808000 },
        { "navy", 0x000080 }, { "teal", 0x008080 }, { "purple", 0x800080 }, { "orange", 0xFFA500 }, { "pink", 0xFFC0CB }, { "brown", 0xA52A2A }, { "tan", 0xD2B48C }, { "gold", 0xFFD700 }, { "skyblue", 0x87CEEB },
        { "beige", 0xF5F5DC }, { "violet", 0xEE82EE }, { "indigo", 0x4B0082 }, { "turquoise", 0x40E0D0 }, { "salmon", 0xFA8072 }, { "crimson", 0xDC143C } };
    std::string s = lowerStr(v.s); if (s == "transparent" || s == "none" || s == "clear") { c = 0; return true; }
    for (auto& k : N) if (aiNorm(s) == k.n) { c = HEX(k.v); return true; }
    if (!s.empty() && s[0] == '#') s.erase(0, 1);
    if (s.find_first_not_of("0123456789abcdef") != std::string::npos) return false;
    if (s.size() == 3) s = { s[0], s[0], s[1], s[1], s[2], s[2] };
    if (s.size() != 6 && s.size() != 8) return false;
    u32 h = (u32)strtoul(s.c_str(), 0, 16); c = s.size() == 6 ? HEX(h) : withA(HEX(h >> 8), (int)(h & 255)); return true;
}
static u32 aiColor(const JV& a, const char* k) { u32 c = 0; if (!aiColorOf(a[k], c)) aiFail(fmt("%s isn't a color I know: use \"#RRGGBB\", \"#RRGGBBAA\", \"transparent\" or a plain name like \"red\"", k)); return c; }
static bool aiPoints(const JV& v, std::vector<float>& p) {   // [[x,y],..], [{x,y},..] or [x,y,x,y..]
    p.clear(); if (v.t != JV::ARR) return false; double x, y;
    if (!v.a.empty() && (v.a[0].isNum() || v.a[0].isStr())) { if (v.a.size() % 2) return false; for (auto& e : v.a) { if (!aiNumOf(e, x)) return false; p.push_back((float)tclamp(x, -20000., 20000.)); } return true; }
    for (auto& e : v.a) {
        if (e.t == JV::ARR && e.a.size() == 2) { if (!aiNumOf(e.a[0], x) || !aiNumOf(e.a[1], y)) return false; }
        else if (e.t == JV::OBJ) { if (!aiNumOf(e["x"], x) || !aiNumOf(e["y"], y)) return false; } else return false;
        p.push_back((float)tclamp(x, -20000., 20000.)); p.push_back((float)tclamp(y, -20000., 20000.));
    }
    return true;
}
// tool names as in the toolbox; fire's three buttons are tools of their own
static const char* const AI_FIRE[3] = { "Blowtorch", "Flames", "Lava" };
static std::string aiToolName(int t, int mode) { return t == T_FIRE ? AI_FIRE[tclamp(mode, 0, 2)] : TOOL_NAMES[t]; }
static bool aiToolOf(const std::string& name, int& t, int& mode) {
    std::string n = aiNorm(name); mode = -1; if (n.size() > 4 && n.compare(n.size() - 4, 4, "tool") == 0) n.resize(n.size() - 4); if (n.empty()) return false;
    for (int k = 0; k < 3; k++) if (n == aiNorm(AI_FIRE[k])) { t = T_FIRE; mode = k; return true; }
    static const struct { const char* a; int t; } AL[] = { { "fill", T_FILL }, { "bucket", T_FILL }, { "paintbucket", T_FILL }, { "spray", T_AIRBRUSH }, { "airbrush", T_AIRBRUSH }, { "neon", T_NEON }, { "balloon", T_BALLOON }, { "rect", T_RECT },
        { "circle", T_ELLIPSE }, { "square", T_RECT }, { "calligraphy", T_CALLIG }, { "stamp", T_STAMP }, { "ball", T_BALL }, { "highlighter", T_MARKER }, { "zoom", T_ZOOM }, { "picker", T_PICKER }, { "eyedropper", T_PICKER }, { "lasso", T_FREESEL },
        { "barbedwire", T_WIRE }, { "wire", T_WIRE }, { "laser", T_LASER }, { "eyes", T_EYES }, { "arrow", T_ARROW }, { "rectangleselect", T_RECTSEL }, { "torch", T_FIRE }, { "rays", T_RAYS }, { "paintball", T_PAINTBALL }, { "car", T_DRIFT } };
    for (int i = 0; i < T_COUNT; i++) if (TOOL_ICONS[i] && n == aiNorm(TOOL_NAMES[i])) { t = i; if (t == T_FIRE) mode = g_fireMode; return true; }
    for (auto& a : AL) if (n == a.a) { t = a.t; if (t == T_FIRE) mode = 0; return true; }
    return false;
}
static std::string aiToolList() { std::string s; for (auto& b : toolButtons()) s += (s.empty() ? "" : ", ") + aiToolName(b.tool, b.mode); return s; }
static bool aiShaderOf(const JV& v, int& id) {
    double n; if (aiNumOf(v, n)) { id = (int)n; return id >= 0 && id <= FX_COUNT; }
    std::string s = aiNorm(v.str()); if (s.empty() || s == "none" || s == "plain") { id = 0; return true; }
    for (int i = 1; i <= FX_COUNT; i++) if (s == aiNorm(FX_NAMES[i])) { id = i; return true; } return false;
}

// every setting in the options boxes and the Options window (sizes are "size": each tool has its own)
struct AiOpt { const char* n; int* i; bool* b; float* f; float lo, hi; int tool; const char* what; };
static const std::vector<AiOpt>& aiOpts() {
    static const std::vector<AiOpt> v = {
        { "smooth", 0, &g_smooth, 0, 0, 1, -1, "anti-aliased edges for brush, line and shape tools" },
        { "pixel_perfect", 0, &g_pencilPP, 0, 0, 1, T_PENCIL, "no doubled corners" },
        { "hatch", &g_brushHatch, 0, 0, 0, 2, T_BRUSH, "0 solid, 1 hatched, 2 cross-hatched" },
        { "fill_style", &g_fillStyle, 0, 0, 0, 2, -1, "shapes: 0 outline, 1 outline in the foreground color filled with the background color, 2 filled with the foreground color, no outline" },
        { "bubble_style", &g_bubbleStyle, 0, 0, 0, 2, T_BUBBLE, "0 speech, 1 thought, 2 shout" },
        { "tolerance", &g_tolerance, 0, 0, 0, 255, T_FILL, "how different a color may be and still get filled" },
        { "radial", 0, &g_gradRadial, 0, 0, 1, T_GRADIENT, "round instead of straight" },
        { "selection_transparent", 0, &g_selTransparent, 0, 0, 1, -1, "the background color is see-through when a selection moves" },
        { "overspray", &g_overspray, 0, 0, 0, 100, T_AIRBRUSH, "mist around the spray" },
        { "spray_cap", &g_sprayCap, 0, 0, 0, SPRAY_CAP_COUNT - 1, T_AIRBRUSH, "0 stock, 1 skinny, 2 fat, 3 flat" },
        { "sort_direction", &g_sortDir, 0, 0, 0, 3, T_PIXSORT, "light end: 0 right, 1 down, 2 left, 3 up" },
        { "sort_threshold", &g_sortThresh, 0, 0, 0, 255, T_PIXSORT, "only pixels at least this bright are sorted" },
        { "grass_density", &g_grassDensity, 0, 0, 0, 3, T_GRASS, "0 sparse to 3 lush" },
        { "bounce_height", &g_ballHeight, 0, 0, 0, 600, T_BALL, "pixels" },
        { "squash", &g_ballSquish, 0, 0, 0, 3, T_BALL, "0 hard ball to 3 jelly" },
        { "tree_shape", &g_treeShape, 0, 0, 0, 3, T_TREE, "0 slim, 1 oak, 2 wide, 3 weeping willow" },
        { "twirl_counterclockwise", &g_twirlCCW, 0, 0, 0, 1, T_TWIRL, "" }, { "twirl_speed", &g_twirlSpeed, 0, 0, 0, 2, T_TWIRL, "" },
        { "tires", &g_driftGrip, 0, 0, 0, 2, T_DRIFT, "0 ice, 1 drift, 2 sticky" },
        { "paintball_mode", &g_pbMode, 0, 0, 0, 2, T_PAINTBALL, "0 single shot, 1 full auto, 2 shotgun" },
        { "laser_walls", &g_laserWalls, 0, 0, 0, 1, T_LASER, "1: the beam also bounces off paint" },
        { "ray_brightness", &g_rayStrength, 0, 0, 5, 100, T_RAYS, "percent" }, { "ray_angle", &g_rayAngle, 0, 0, -75, 75, T_RAYS, "degrees, 0 is straight down" },
        { "eye_mode", &g_eyeMode, 0, 0, 0, 1, T_EYES, "0 back and forth, 1 round and round" },
        { "barb_spacing", &g_wireBeat, 0, 0, 10, 200, T_WIRE, "" },
        { "termites", &g_termiteCount, 0, 0, 1, 40, T_TERMITES, "how many per click" },
        { "flicker_speed", &g_neonSpeed, 0, 0, 0, 10, T_NEON, "0 steady to 10 frantic" }, { "faulty", &g_neonBad, 0, 0, 0, 1, T_NEON, "keeps cutting out" },
        { "forks", &g_boltBranch, 0, 0, 0, 3, T_LIGHTNING, "0 none to 3 lots" },
        { "magnifier", &g_arrowCircle, 0, 0, 0, 1, T_ARROW, "a red ring on the tip that shows what's inside 2x bigger" },
        { "ring_radius", &g_arrowRadius, 0, 0, 6, 300, T_ARROW, "" }, { "ring_thickness", &g_arrowRing, 0, 0, 1, 40, T_ARROW, "" },
        { "spirit", &g_possMode, 0, 0, 0, 5, T_POSSESSED, "0 Eye, 1 Spiral, 2 Broken Arrow, 3 Pentagram, 4 Lightning, 5 Rage" }, { "spirit_reach", &g_possReach, 0, 0, 0, 2, T_POSSESSED, "how far it strays" },
        { "text_smooth", 0, &g_textAA, 0, 0, 1, T_TEXT, "" }, { "text_vertical", 0, &g_textVert, 0, 0, 1, T_TEXT, "" },
        { "pixel_grid", 0, &g_grid, 0, 0, 1, -1, "grid when zoomed in 6x or more" }, { "animate", 0, &g_animate, 0, 0, 1, -1, "shader paints move" }, { "shader_speed", 0, 0, &g_fxSpeed, 0, 3, -1, "" },
    };
    return v;
}
static double aiOptGet(const AiOpt& o) { return o.i ? *o.i : o.b ? (double)*o.b : *o.f; }
static void aiOptSet(const AiOpt& o, double v) { if (o.i) *o.i = (int)lround(v); else if (o.b) *o.b = v != 0; else *o.f = (float)v; }
static void aiSizeRange(int t, int mode, int& lo, int& hi) {
    int kt = g_tool, km = g_fireMode; g_tool = t; if (mode >= 0) g_fireMode = mode; buildOptions(); lo = g_sizeLo; hi = g_sizeHi; g_tool = kt; g_fireMode = km;
    if (t == T_RECT || t == T_ELLIPSE || t == T_RRECT || t == T_POLYGON || t == T_BUBBLE) hi = 100; else if (t == T_TEXT) { lo = 4; hi = 400; }
}

// ---------------------------------------------------------------- steps the tools are made of ----------------------------------------------------------------
static void aiPickTool(int t, int mode) {
    if (g_ar.tool == t * 4 + tmax(mode, 0)) return; g_ar.tool = t * 4 + tmax(mode, 0);
    aiClickOn("Pick the " + aiToolName(t, mode), [=]() { auto& v = toolButtons(); for (int s = 0; s < (int)v.size(); s++) if (v[s].tool == t && (t != T_FIRE || v[s].mode == mode)) return slotCell(s); return LY.tools; }, 0, false,
              [=]() { return g_tool == t && (t != T_FIRE || g_fireMode == mode); });
}
static void aiPickColor(bool bg, u32 c) {
    auto cur = [=]() -> u32& { return bg ? g_bg : g_fg; };
    auto well = [=]() { if (CA(c) == 0) return (int)PAL_CLEAR; for (int i = 0; i < PAL_CLEAR; i++) if (g_pal[i] == c && palCell(i).x1 <= UW) return i; return -1; };
    aiClickOn(std::string(bg ? "Background " : "Foreground ") + aiHex(c), [=]() { int w = well(); return w >= 0 ? palCell(w) : mkRect(LY.preview.x0 + 8, LY.preview.y0 + 8, 1, 1); }, bg ? 1 : 0, false,
              [=]() { if (cur() == c) return true; if (well() >= 0) return false; cur() = c; return true; });   // a color that isn't in the palette is mixed right away
}
static void aiPickPaint(int row, int id) {
    const bool pat = row == ROW_PAT;
    aiClickOn(pat ? (id ? fmt("Pattern %d", id) : std::string("No pattern")) : id ? std::string("Shader ") + FX_NAMES[id] : std::string("No shader"), [=]() {
        int pos = pat ? id : fxPosOf(id); if (!pos) return pat ? patCell(0) : fxCell(0);
        g_rowPage[row] = (pos - 1) / PAGE_ITEMS; int i = (pos - 1) % PAGE_ITEMS + 1; return pat ? patCell(i) : fxCell(i);
    }, 0, false, [=]() { int& v = pat ? g_pattern : g_fx; if (v == id) return true; int pos = pat ? id : fxPosOf(id); if ((pos ? (pos - 1) % PAGE_ITEMS + 2 : 1) * 32 + PAL_X > UW) { v = id; return true; } return false; });
}
static void aiAtOptions(int t) { aiGlide([=](float& x, float& y) { if (g_tool == t) aiMid(LY.optB, x, y); else { x = g_aiCur.x; y = g_aiCur.y; } }); }
static void aiSetSize(int t, int mode, int n) {
    int lo, hi; aiSizeRange(t, mode, lo, hi); int kt = g_fireMode; if (mode >= 0) g_fireMode = mode; int* p = toolSizePtr(t); g_fireMode = kt;
    if (!p) { aiFail(aiToolName(t, mode) + " has no size"); return; }
    if (n < lo || n > hi) { aiFail(fmt("size for %s must be %d to %d", aiToolName(t, mode).c_str(), lo, hi)); return; }
    aiDo(fmt("Size %d", n), [=]() { *p = n; });
}
static void aiSetOption(const std::string& name, const JV& val) {
    if (aiNorm(name) == "size") { double n; if (!aiNumOf(val, n)) { aiFail("size must be a number"); return; } aiSetSize(g_ar.tool / 4, g_ar.tool / 4 == T_FIRE ? g_ar.tool % 4 : -1, (int)lround(n)); return; }
    for (auto& o : aiOpts()) if (aiNorm(o.n) == aiNorm(name)) {
        double n; if (!aiNumOf(val, n)) { aiFail(fmt("%s must be %s", o.n, o.b ? "true or false" : "a number")); return; }
        if (n < o.lo || n > o.hi) { aiFail(fmt("%s must be %g to %g: %s", o.n, o.lo, o.hi, o.what)); return; }
        if (o.tool >= 0) aiAtOptions(o.tool);
        aiDo(o.b ? fmt("%s: %s", o.n, n ? "on" : "off") : fmt("%s: %g", o.n, n), [=]() { aiOptSet(o, n); }); return;
    }
    std::string all = "size"; for (auto& o : aiOpts()) all += std::string(", ") + o.n; aiFail("There is no option called " + name + ". There are: " + all);
}
// tool, colors, pattern, shader, scale, size and options out of a call or a stroke
static void aiPaintArgs(const JV& a) {
    if (a.has("tool")) {
        int t = 0, m = -1; if (!aiToolOf(a["tool"].str(), t, m)) { aiFail("There is no tool called \"" + a["tool"].str() + "\". There are: " + aiToolList()); return; }
        aiPickTool(t, m);
    }
    if (aiBool(a, "swap_colors")) aiDo("Swap the colors", []() { std::swap(g_fg, g_bg); });
    const char* fg = a.has("color") ? "color" : "foreground"; if (a.has(fg)) { u32 c = aiColor(a, fg); if (!g_ar.fail) aiPickColor(false, c); }
    if (a.has("background")) { u32 c = aiColor(a, "background"); if (!g_ar.fail) aiPickColor(true, c); }
    if (a.has("pattern")) { int p = aiNorm(a["pattern"].str()) == "none" ? 0 : (int)aiNum(a, "pattern", 0, NPATTERNS - 1, 0); if (!g_ar.fail) aiPickPaint(ROW_PAT, p); }
    if (a.has("shader")) { int id = 0; if (!aiShaderOf(a["shader"], id)) aiFail("There is no shader called that: reference with topic shaders lists them"); else aiPickPaint(ROW_FX, id); }
    if (a.has("paint_scale")) { int s = (int)aiNum(a, "paint_scale", 1, 4, 1); aiDo(fmt("Pattern and shader scale %dx", s), [=]() { g_fxScale = s; }); }
    if (a.has("size")) aiSetOption("size", a["size"]);
    if (a["options"].t == JV::OBJ) for (size_t i = 0; i < a["options"].a.size() && !g_ar.fail; i++) aiSetOption(a["options"].k[i], a["options"].a[i]);
}
static bool aiTimedTool(int t) { return t == T_AIRBRUSH || t == T_DRAIN || t == T_TWIRL || t == T_POSSESSED || t == T_DRIFT || t == T_PAINTBALL || t == T_FIRE || t == T_TERMITES || t == T_LASER; }   // these go by time as well as by path
static bool aiClickTool(int t) { return t == T_FILL || t == T_BOMB || t == T_BALL || t == T_TREE || t == T_BALLOON || t == T_RAYS || t == T_PICKER || t == T_ZOOM; }
static void aiNoDialog() { if (Dialog* d = topDialog()) aiFail("The \"" + d->title + "\" window is open: use ui_elements and click_ui on it, or keyboard with esc to close it"); }

struct AiStroke { std::vector<float> p; int btn = 0, mods = 0; double hold = 0, dur = 0; bool timed = false; };
static void aiTravel(const AiStroke& s) {   // scroll there and glide to the first point
    float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f; for (size_t i = 0; i < s.p.size(); i += 2) { x0 = tmin(x0, s.p[i]); x1 = tmax(x1, s.p[i]); y0 = tmin(y0, s.p[i + 1]); y1 = tmax(y1, s.p[i + 1]); }
    const float px = s.p[0], py = s.p[1]; g_ar.glides++;
    aiStep("", [=](double dt) { aiNoDialog(); if (g_ar.fail) return true; if (g_tool != T_ZOOM) aiShow(x0, y0, x1, y1); return aiGlideTo(dt, aiCX(px), aiCY(py)); });
}
static void aiStrokeStep(const std::string& what, const AiStroke& s) {
    struct St { int ph = 0; size_t i = 2; float x, y, gone = 0; double t = 0; }; auto st = std::make_shared<St>();
    float len = 0; for (size_t i = 2; i + 1 < s.p.size(); i += 2) len += hypotf(s.p[i] - s.p[i - 2], s.p[i + 1] - s.p[i - 1]);
    if (s.timed || s.dur > 0) g_ar.wait += s.hold + (s.dur > 0 ? s.dur : len / 700.f); else { g_ar.len += len * g_zoom; g_ar.wait += s.hold; }
    aiTravel(s);
    aiStep(what, [=](double dt) {
        St& q = *st; const auto& p = s.p; g_ar.mods = g_platModsFake = s.mods;
        if (q.ph == 0) { q.x = p[0]; q.y = p[1]; aiPress(s.btn, q.x, q.y); q.ph = 1; if (!aiInstant() || s.timed) return false; }
        if (q.ph == 1) {
            float d = s.dur > 0 ? (float)(len / s.dur * dt) : s.timed ? tmin(g_ar.v, 900.f) / tmin(1.f, g_zoom) * (float)dt : aiInstant() ? 1e9f : g_ar.v / g_zoom * (float)dt;
            while (q.i + 1 < p.size()) {
                float dx = p[q.i] - q.x, dy = p[q.i + 1] - q.y, l = hypotf(dx, dy);
                if (l <= d) { q.x = p[q.i]; q.y = p[q.i + 1]; q.i += 2; d -= l; q.gone += l; aiDragTo(q.x, q.y); }
                else { if (d > 0.01f) { q.x += dx / l * d; q.y += dy / l * d; q.gone += d; aiDragTo(q.x, q.y); } break; }
            }
            g_ar.frac = len > 0 ? q.gone / len : 0;
            if (q.i + 1 < p.size()) return false;
            q.ph = 2; q.t = 0;
        }
        q.t += dt; if (q.t < s.hold) { aiDragTo(q.x, q.y); return false; }
        aiLift(q.x, q.y); g_ar.mods = 0; return true;
    });
}
static void aiKey(int k, int mods = 0) { g_platModsFake = mods; appKey(k, true, mods); appKey(k, false, mods); g_platModsFake = g_ar.mods; }
// a stroke in the way its tool wants it: drags, clicks, corners or bends
static void aiStrokeFor(int tool, AiStroke s, const std::string& what, bool closed, bool smooth) {
    auto& p = s.p; const size_t n = p.size() / 2; s.timed = aiTimedTool(tool);
    if (tool == T_TEXT) { aiFail("Use write_text for text"); return; }
    if (aiClickTool(tool)) {
        for (size_t i = 0; i < n; i++) { AiStroke c = s; c.p = { p[i * 2], p[i * 2 + 1] }; aiStrokeStep(n > 1 ? what + fmt(" (click %d of %d)", (int)i + 1, (int)n) : what, c); } return;
    }
    if (tool == T_POLYGON || tool == T_POLYSEL) {
        if (n < 3) { aiFail("A polygon needs at least 3 points"); return; }
        for (size_t i = 0; i < n; i++) { AiStroke c = s; c.p = { p[i * 2], p[i * 2 + 1] }; aiStrokeStep(i ? "" : what, c); }
        aiDo("", []() { aiKey(K_ENTER); }); return;
    }
    if (tool == T_CURVE) {
        if (n < 2 || n > 4) { aiFail("A curve takes 2 to 4 points: start, end, and one or two points it bends towards"); return; }
        AiStroke c = s; c.p.resize(4); aiStrokeStep(what, c);
        for (size_t i = 2; i < n; i++) { c.p = { p[i * 2], p[i * 2 + 1] }; aiStrokeStep("", c); }
        aiDo("", []() { aiKey(K_ENTER); }); return;
    }
    if (closed && n > 2) { p.push_back(p[0]); p.push_back(p[1]); }
    if (smooth && p.size() >= 6) {   // a rounded line through all the points
        std::vector<float> o; const int m = (int)p.size() / 2; const bool loop = closed;
        auto at = [&](int i, int k) { if (loop) i = (i + m - 1) % (m - 1); return p[(size_t)tclamp(i, 0, m - 1) * 2 + k]; };
        for (int i = 0; i + 1 < m; i++) {
            int steps = tclamp((int)(hypotf(at(i + 1, 0) - at(i, 0), at(i + 1, 1) - at(i, 1)) / 3.f), 1, 64);
            for (int j = 0; j < steps; j++) { float t = j / (float)steps, t2 = t * t, t3 = t2 * t; for (int k = 0; k < 2; k++) o.push_back(0.5f * (2 * at(i, k) + (at(i + 1, k) - at(i - 1, k)) * t + (2 * at(i - 1, k) - 5 * at(i, k) + 4 * at(i + 1, k) - at(i + 2, k)) * t2 + (3 * at(i, k) - at(i - 1, k) - 3 * at(i + 1, k) + at(i + 2, k)) * t3)); }
        }
        o.push_back(p[p.size() - 2]); o.push_back(p[p.size() - 1]); p.swap(o);
    }
    if (s.timed && p.size() == 2 && s.hold <= 0) s.hold = 0.4;
    aiStrokeStep(what, s);
}
static std::string aiBusyWith() {   // something's still moving on its own
    if (!g_bombs.empty() || !g_blasts.empty()) return "a bomb"; if (!g_trees.empty()) return "a growing tree"; for (auto& p : g_planes) if (p.flying) return "a bottle rocket";
    if (g_dripping) return "paint drips"; if (g_act.on && !TS.textOn && !TS.polyOn && !TS.curveStage && TS.btn < 0) return lowerStr(g_act.what); return "";
}

// ---------------------------------------------------------------- pictures ----------------------------------------------------------------
static void aiPicture(const std::vector<u32>& src, int W, int H, IRect r, int maxSize, const std::string& what) {
    r = r.clipped(W, H); if (r.empty()) { aiFail("That part is outside the picture"); return; }
    float k = tmax(1.f, tmax(r.w(), r.h()) / (float)maxSize); int w = tmax(1, (int)(r.w() / k)), h = tmax(1, (int)(r.h() / k)); std::vector<u32> o((size_t)w * h);
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {   // averaged over white
        int x0 = r.x0 + (int)(x * k), x1 = tmin(r.x1, tmax(x0 + 1, r.x0 + (int)((x + 1) * k))), y0 = r.y0 + (int)(y * k), y1 = tmin(r.y1, tmax(y0 + 1, r.y0 + (int)((y + 1) * k))), q[3] = { 0, 0, 0 }, n = 0;
        for (int b = y0; b < y1; b++) for (int a = x0; a < x1; a++) { u32 c = src[(size_t)b * W + a]; int al = CA(c); q[0] += (CR(c) * al + 255 * (255 - al)) / 255; q[1] += (CG(c) * al + 255 * (255 - al)) / 255; q[2] += (CB(c) * al + 255 * (255 - al)) / 255; n++; }
        n = tmax(1, n); o[(size_t)y * w + x] = RGBA(q[0] / n, q[1] / n, q[2] / n);
    }
    g_ar.png.clear(); pngEncode(o.data(), w, h, g_ar.png);
    g_ar.text += what + fmt(": %d x %d from (%d,%d)", r.w(), r.h(), r.x0, r.y0) + (k > 1 ? fmt(", shown at %d x %d (1 pixel here = %.2f there)", w, h, k) : std::string()) + ".";
}
static void aiLookCanvas(IRect r, int maxSize) { std::vector<u32> f; flatten(g_doc, f, (float)g_fxTime); aiPicture(f, g_doc.w, g_doc.h, r, maxSize, "The canvas (see-through parts look white)"); }
static void aiPatternSheet() {   // every pattern with its number, drawn with the app's own text
    const int CW = 60, CH = 52, N = 12, W = N * CW, H = (NPATTERNS + N - 1) / N * CH; auto ui = g_ui; int kw = UW, kh = UH; IRect kc = g_clip;
    g_ui.assign((size_t)W * H, C_WHITE); UW = W; UH = H; noClip();
    for (int p = 0; p < NPATTERNS; p++) { int x = p % N * CW + 6, y = p / N * CH + 4; for (int b = 0; b < 32; b++) for (int a = 0; a < 48; a++) pset(x + a, y + b, patBit(p, a, b) ? C_DARK : C_WHITE); rectOutline(x - 1, y - 1, 50, 34, C_SHADOW); drawText(x, y + 37, std::to_string(p), C_TEXT); }
    std::vector<u32> s; s.swap(g_ui); g_ui = ui; UW = kw; UH = kh; g_clip = kc;
    aiPicture(s, W, H, mkRect(0, 0, W, H), 1024, "Patterns by number: black is painted in the foreground color, white in the background color, 0 is solid");
}

// ---------------------------------------------------------------- the interface as a list ----------------------------------------------------------------
struct AiUi { std::string id, label; IRect r; bool on; };
static std::vector<AiUi> aiUiList() {
    std::vector<AiUi> v; auto add = [&](const std::string& id, const std::string& label, const IRect& r, bool on = false) { AiUi e; e.id = id; e.label = label; e.r = r; e.on = on; v.push_back(e); };
    auto recorded = [&](std::vector<UiRec>& rec, const char* pre) {
        int n = 0; for (auto& e : rec) {
            if (e.kind == 't') { bool in = false; for (auto& b : rec) if (b.kind != 't' && b.r.has(e.r.x0 + e.r.w() / 2, e.r.y0 + e.r.h() / 2)) in = true; if (in || e.label.empty()) continue; }
            add(fmt("%s:%d", pre, ++n), (e.kind == 'b' ? "[" + e.label + "]" : e.kind == 'c' ? "checkbox " + e.label : e.kind == 'f' ? "text box \"" + e.label + "\"" : e.label), e.r, e.on);
        }
    };
    if (Dialog* d = topDialog()) {
        std::vector<UiRec> rec; g_uiRec = &rec; d->draw(); g_uiRec = 0; add("dialog:title", "window \"" + d->title + "\" (drag to move)", d->titleBar()); add("dialog:close", "[X] close", d->closeBox()); recorded(rec, "dialog"); return v;
    }
    for (int i = 0; i < NMENU; i++) if (g_menu[i].id != M_SEP) add(std::string("menu:") + g_menu[i].label, menuEnabled(g_menu[i].id) ? "menu" : "menu (greyed out)", g_menu[i].r);
    if (g_recentOpen) for (int i = 0; i < (int)g_recent.size(); i++) add(fmt("recent:%d", i + 1), g_recent[i], recentItem(i));
    auto& TB = toolButtons(); for (int s = 0; s < (int)TB.size(); s++) add("tool:" + aiToolName(TB[s].tool, TB[s].mode), "tool", slotCell(s), toolButtonOn(TB[s]));
    int n = 0; for (auto& o : buildOptions()) add(fmt("option:%d", ++n), o.hint + (o.click ? "" : " (shows the value)"), o.r, o.on);
    if (fontBarOn()) { std::vector<UiRec> rec; g_uiRec = &rec; drawFontBar(); g_uiRec = 0; recorded(rec, "fontbar"); }
    static const char* lb[6] = { "New layer", "Duplicate layer", "Delete layer", "Move layer up", "Move layer down", "Merge down" };
    for (int i = 0; i < 6; i++) add(std::string("layerbutton:") + lb[i], "button", LY.layBtn[i]);
    for (int k = 0; k < (int)g_doc.layers.size(); k++) { IRect r = layerRow(k); if (r.y1 > LY.layList.y1) break; int li = rowToLayer(k); add(fmt("layer:%d", li + 1), "pick this layer", mkRect(r.x0 + 21, r.y0, 21, 21), li == g_doc.active); add(fmt("eye:%d", li + 1), "show / hide", layerEye(r), g_doc.layers[li]->visible); }
    add("opacity", "layer opacity slider", LY.layOpacity); add("foreground", "edit the foreground color", mkRect(LY.fgbg.x0 + 5, LY.fgbg.y0 + 6, 12, 12)); add("background", "edit the background color", mkRect(LY.fgbg.x0 + 20, LY.fgbg.y0 + 21, 6, 6)); add("preview", "back to plain color", LY.preview);
    static const char* rows[3] = { "palette", "patterns", "shaders" };
    for (int r = 0; r < 3; r++) for (int k = 0; k < 2; k++) add(std::string(rows[r]) + (k ? ":next" : ":previous"), fmt("page %d of %d", g_rowPage[r] + 1, rowPages(r)), pageArrow(r, k));
    for (int i = 0; i < PAGE_N; i++) { IRect c = patCell(i); if (c.x1 <= UW && patAt(i) < NPATTERNS) add(fmt("pattern:%d", patAt(i)), "pattern", c, patAt(i) == g_pattern); }
    for (int i = 0; i < PAGE_N; i++) { IRect c = fxCell(i); int id = fxAt(i); if (c.x1 <= UW && id <= FX_COUNT) add(std::string("shader:") + (id ? FX_NAMES[id] : "none"), "shader", c, id == g_fx); }
    add("scroll:horizontal", "scrollbar", LY.hsb); add("scroll:vertical", "scrollbar", LY.vsb);
    add("window:minimize", "", LY.capMin); add("window:maximize", "", LY.capMax); add("window:close", "closes GGPaint (asks about unsaved changes)", LY.capClose);
    return v;
}
static int aiKeyOf(const std::string& n) {
    static const struct { const char* n; int k; } K[] = { { "enter", K_ENTER }, { "return", K_ENTER }, { "esc", K_ESC }, { "escape", K_ESC }, { "tab", K_TAB }, { "space", K_SPACE }, { "backspace", K_BACK }, { "delete", K_DEL }, { "del", K_DEL }, { "left", K_LEFT }, { "right", K_RIGHT },
        { "up", K_UP }, { "down", K_DOWN }, { "home", K_HOME }, { "end", K_END }, { "pageup", K_PGUP }, { "pagedown", K_PGDN }, { "insert", K_INS }, { "plus", K_PLUS }, { "+", K_PLUS }, { "=", K_PLUS }, { "minus", K_MINUS }, { "-", K_MINUS }, { "[", K_LBRACKET }, { "]", K_RBRACKET } };
    for (auto& k : K) if (n == k.n) return k.k;
    if (n.size() == 1 && ((n[0] >= 'a' && n[0] <= 'z') || (n[0] >= '0' && n[0] <= '9'))) return n[0] >= 'a' ? n[0] - 32 : n[0];
    if (n.size() > 1 && n[0] == 'f') { int f = atoi(n.c_str() + 1); if (f >= 1 && f <= 12) return K_F1 + f - 1; }
    return 0;
}
// a message box that came up on the way: its words become the answer, and it's closed again
static bool aiTakeMessage(std::string& t) { MsgDialog* m = dynamic_cast<MsgDialog*>(topDialog()); if (!m || m->buttons.size() != 1) return false; t.clear(); for (auto& l : m->lines) t += (t.empty() ? "" : " ") + l; g_dialogs.pop_back(); return true; }
static bool aiPath(const std::string& in, bool save, std::string& out) {
    const std::string e = fileExt(in);
    if (in.empty()) { aiFail("Which file?"); return false; }
    if (in.compare(0, 2, "\\\\") == 0 || in.compare(0, 2, "//") == 0 || in.find(':', 2) != std::string::npos) { aiFail("Only files on this PC"); return false; }
    if (!(e == "png" || e == "bmp" || e == "ggp" || (save && e == "gif"))) { aiFail(save ? "The name must end in .png, .bmp, .gif or .ggp (.ggp keeps layers and animated paint)" : "GGPaint opens .png, .bmp and .ggp files"); return false; }
    out = in.size() > 2 && in[1] == ':' ? in : in[0] == '/' ? in : joinPath(g_lastDir, in); return true;
}

// ---------------------------------------------------------------- the tools ----------------------------------------------------------------
static JV aiState() {
    JV s = JV::obj(); s.set("canvas", JV::obj().set("width", g_doc.w).set("height", g_doc.h)); s.set("file", g_doc.path.empty() ? JV("untitled") : JV(g_doc.path)); s.set("unsaved_changes", g_doc.modified);
    s.set("tool", aiToolName(g_tool, g_fireMode)); s.set("foreground", aiHex(g_fg)).set("background", aiHex(g_bg)).set("pattern", g_pattern).set("shader", g_fx ? FX_NAMES[g_fx] : "none").set("paint_scale", g_fxScale);
    JV o = JV::obj(); if (int* p = toolSizePtr(g_tool)) o.set("size", *p);
    for (auto& k : aiOpts()) if (k.tool == g_tool || (k.tool < 0 && k.n[0] != 'p' && k.n[0] != 'a')) o.set(k.n, k.b ? JV(*k.b) : JV(aiOptGet(k)));
    if (g_tool == T_TEXT) o.set("font", fontDisplayName(g_textFont)); s.set("options", o);
    float x0 = -g_panX / g_zoom, y0 = -g_panY / g_zoom; JV vis = JV::arr(); vis.push((int)tmax(0.f, x0)).push((int)tmax(0.f, y0)).push((int)tmin((float)g_doc.w, x0 + viewW() / g_zoom)).push((int)tmin((float)g_doc.h, y0 + viewH() / g_zoom));
    s.set("view", JV::obj().set("zoom", (double)g_zoom).set("visible_x0_y0_x1_y1", vis)); s.set("window", JV::obj().set("width", g_winW).set("height", g_winH));
    JV L = JV::arr(); for (int i = 0; i < (int)g_doc.layers.size(); i++) { Layer& l = *g_doc.layers[i]; JV e = JV::obj(); e.set("layer", i + 1).set("name", l.name).set("visible", l.visible).set("opacity", (int)lroundf(l.opacity * 100)); if (i == g_doc.active) e.set("active", true); L.push(e); }
    s.set("layers_bottom_first", L);
    if (g_sel.on) s.set("selection", JV::obj().set("x", g_sel.x).set("y", g_sel.y).set("width", g_sel.w).set("height", g_sel.h).set("floating", g_sel.floating));
    if (!g_undo.empty()) s.set("undo", g_undo.back().what); if (!g_redo.empty()) s.set("redo", g_redo.back().what); if (!g_doc.balloons.empty()) s.set("balloons", (int)g_doc.balloons.size());
    if (Dialog* d = topDialog()) s.set("open_window", d->title); std::string b = aiBusyWith(); if (!b.empty()) s.set("still_moving", b);
    return s;
}
static void aiReference(const JV& a) {
    std::string t = aiNorm(a["topic"].str("tools")), name = a["name"].str(), o;
    if (t == "tools" || t == "tool") {
        for (auto& b : toolButtons()) {
            const std::string n = aiToolName(b.tool, b.mode); int q, m; if (!name.empty() && !(aiToolOf(name, q, m) && q == b.tool && (q != T_FIRE || m == b.mode))) continue;
            int lo, hi; aiSizeRange(b.tool, b.mode, lo, hi); o += n + ": " + (b.mode >= 0 ? FIRE_MODE_NAMES[b.mode] : TOOL_HINTS[b.tool]); if (toolSizePtr(b.tool)) o += fmt(" Size %d to %d.", lo, hi);
            std::string op; for (auto& k : aiOpts()) if (k.tool == b.tool) op += (op.empty() ? "" : "; ") + std::string(k.n) + fmt(" %g-%g", k.lo, k.hi) + (*k.what ? std::string(" ") + k.what : std::string()); if (!op.empty()) o += " Options: " + op + "."; o += "\n";
        }
        o += "In draw: Fill, Bomb, Bouncy Ball, Tree, Balloons, God Rays, Pick Color and Magnifier click at every point; Polygon takes its corners; Curve takes start, end and 1 or 2 bends; everything else drags along the points.";
    } else if (t == "options") { for (auto& k : aiOpts()) o += std::string(k.n) + fmt(" (%g to %g", k.lo, k.hi) + (k.tool >= 0 ? std::string(", ") + TOOL_NAMES[k.tool] : std::string()) + "): " + k.what + "\n"; }
    else if (t == "shaders" || t == "shader") { for (int i = 0; i <= FX_COUNT; i++) { if (i) o += ", "; o += fmt("%d ", i) + (i ? FX_NAMES[i] : "none"); if (i && fxTwoColorId(i)) o += " (both colors)"; } }
    else if (t == "patterns" || t == "pattern") { aiPatternSheet(); return; }
    else if (t == "palette" || t == "colors") { for (int i = 0; i < PAL_CLEAR; i++) o += aiHex(g_pal[i]) + (i % 16 == 15 ? "\n" : " "); }
    else if (t == "fonts" || t == "font") { int n = 0; for (auto& f : installedFonts()) if (name.empty() || aiNorm(f.name).find(aiNorm(name)) != std::string::npos) { o += (n ? ", " : "") + f.name; if (++n >= 400) break; } if (!n) o = "No font matches " + name; }
    else if (t == "dither") { o = "Dithers: "; for (int i = 0; i < DITHER_N; i++) o += std::string(i ? ", " : "") + DITHER_NAMES[i]; o += "\nColors: "; for (size_t i = 0; i < ditherPals().size(); i++) o += std::string(i ? ", " : "") + ditherPals()[i].name; o += "\nPixel sizes 1, 2, 3, 4, 6, 8. Strengths 25, 50, 75, 100."; }
    else if (t == "help" || t == "keys") o = HELP_TEXT;
    else { aiFail("topic must be tools, options, shaders, patterns, palette, fonts, dither or keys"); return; }
    g_ar.text = o;
}
static void aiDraw_(const JV& a) {
    aiNoDialog(); aiPaintArgs(a); if (g_ar.fail) return;
    const JV one = JV::arr().push(a); const JV& S = a["strokes"].t == JV::ARR ? a["strokes"] : one; size_t pts = 0; const int n = (int)S.a.size();
    if (n > 500) { aiFail("At most 500 strokes in one call"); return; }
    if (!n) { aiFail("strokes is empty"); return; }
    for (int i = 0; i < n && !g_ar.fail; i++) {
        const JV& q = S.a[i]; if (q.t != JV::OBJ) { aiFail(fmt("Stroke %d must be an object with points", i + 1)); return; }
        if (&S != &one) aiPaintArgs(q); if (g_ar.fail) { g_ar.text = fmt("Stroke %d: ", i + 1) + g_ar.text; return; }
        AiStroke s; if (!aiPoints(q["points"], s.p) || s.p.empty()) { aiFail(fmt("Stroke %d needs points like [[10,20],[30,40]]", i + 1)); return; }
        pts += s.p.size() / 2; if (pts > 20000) { aiFail("At most 20000 points in one call"); return; }
        s.btn = aiButton(q); if (s.btn > 1) aiFail("Strokes use the left or right button"); s.mods = aiMods(q); s.hold = aiNum(q, "hold_ms", 0, 20000, 0) / 1000; s.dur = aiNum(q, "duration_ms", 0, 20000, 0) / 1000;
        const int t = g_ar.tool / 4, np = (int)s.p.size() / 2; std::string nm = aiToolName(t, g_ar.tool % 4);
        std::string what = (n > 1 ? fmt("Stroke %d of %d: ", i + 1, n) : std::string()) + nm + (np == 1 ? fmt(" at %g, %g", s.p[0], s.p[1]) : fmt(", %g, %g to %g, %g", s.p[0], s.p[1], s.p[np * 2 - 2], s.p[np * 2 - 1]));
        aiStrokeFor(t, s, what, aiBool(q, "closed"), aiBool(q, "smooth"));
    }
    if (g_ar.wait > 45) { aiFail(fmt("That would take %.0f seconds: use shorter hold_ms / duration_ms, or split it into more calls", g_ar.wait)); return; }
    g_ar.text = n == 1 ? "Drawn." : fmt("Drew %d strokes.", n);
    if (!activeLayer().visible) g_ar.text += " Careful: the active layer is hidden, so none of it shows.";
}
static void aiWrite(const JV& a) {
    aiNoDialog(); if (!a["text"].isStr() || a["text"].s.empty()) { aiFail("What should it say? text is missing"); return; }
    const std::string text = a["text"].s; if (text.size() > 5000) { aiFail("At most 5000 characters"); return; }
    if (!a.has("x") || !a.has("y")) { aiFail("Where? x and y are the top left corner of the text"); return; }
    JV p = a; p.set("tool", "Text"); aiPaintArgs(p); if (g_ar.fail) return;
    if (a.has("font")) {
        const std::string f = aiNorm(a["font"].str()); const FontEntry *hit = 0; for (auto& e : installedFonts()) if (aiNorm(e.name) == f || (e.path.empty() && f == "determination")) { hit = &e; break; }
        if (!hit) for (auto& e : installedFonts()) if (!f.empty() && aiNorm(e.name).find(f) != std::string::npos) { hit = &e; break; }
        if (!hit) { aiFail("There is no font called " + a["font"].str() + ": reference with topic fonts lists them"); return; }
        const std::string path = hit->path, n = hit->name; aiDo("Font " + n, [=]() { g_textFont = path; });
    }
    if (a.has("vertical")) aiSetOption("text_vertical", a["vertical"]); if (a.has("smooth")) aiSetOption("text_smooth", a["smooth"]);
    AiStroke s; s.p = { (float)aiNum(a, "x", -20000, 20000, 0), (float)aiNum(a, "y", -20000, 20000, 0) }; s.btn = aiButton(a) == 1 ? 1 : 0; if (g_ar.fail) return;
    aiStrokeStep(fmt("Click at %g, %g to write", s.p[0], s.p[1]), s);
    auto i = std::make_shared<size_t>(0); auto acc = std::make_shared<double>(0); int chars = 0; for (char c : text) if ((c & 0xC0) != 0x80) chars++;
    const double cps = aiInstant() ? 1e9 : tmax(chars / 10.0, g_aiPace == 0 ? 8.0 : g_aiPace == 1 ? 25.0 : 90.0); g_ar.wait += tmin(10.0, chars / cps);
    aiStep("Type \"" + (text.size() > 40 ? text.substr(0, 40) + ".." : text) + "\"", [=](double dt) {
        *acc += cps * dt; if (aiInstant()) *acc = 1e9;
        while (*i < text.size() && *acc >= 1) { *acc -= 1; u32 c = utf8Next(text, *i); if (c == '\n') appKey(K_ENTER, true, 0); else if (c >= 32) appChar(c); }
        g_ar.frac = *i / (float)text.size(); return *i >= text.size();
    });
    aiDo("", []() { commitText(); }); g_ar.text = "Written.";
}
static void aiSelection(const JV& a) {
    aiNoDialog(); const std::string act = aiNorm(a["action"].str()); auto need = [](const char* what) { return [=]() { if (!g_sel.on) aiFail(std::string("Nothing is selected to ") + what); }; };
    auto selTool = [](int t) { if (!isSelTool(g_tool)) aiPickTool(t, -1); };
    if (act == "rectangle" || act == "ellipse") {
        float x = (float)aiNum(a, "x", -20000, 20000, 0), y = (float)aiNum(a, "y", -20000, 20000, 0), w = (float)aiNum(a, "width", 1, 20000, 0), h = (float)aiNum(a, "height", 1, 20000, 0); if (!w || !h) aiFail("x, y, width and height, please"); if (g_ar.fail) return;
        aiPickTool(act == "ellipse" ? T_ELLSEL : T_RECTSEL, -1); aiDo("", []() { deselect(); }); AiStroke s; s.p = { x + .5f, y + .5f, x + w - .5f, y + h - .5f }; aiStrokeStep(fmt("Select %g x %g at %g, %g", w, h, x, y), s);
    } else if (act == "polygon" || act == "freehand") {
        AiStroke s; if (!aiPoints(a["points"], s.p) || s.p.size() < 6) { aiFail("points needs at least 3 corners"); return; }
        aiPickTool(T_FREESEL, -1); aiDo("", []() { deselect(); }); aiStrokeStep(fmt("Select a shape with %d corners", (int)s.p.size() / 2), s);
    } else if (act == "all") aiDo("Select all", []() { selectAll(); });
    else if (act == "none") aiDo("Deselect", []() { deselect(); });
    else if (act == "delete") { aiDo("Delete the selection", [=]() { need("delete")(); if (!g_ar.fail) deleteSel(); }); }
    else if (act == "copy" || act == "cut") aiDo(act == "cut" ? "Cut" : "Copy", [=]() { copySel(act == "cut"); });
    else if (act == "paste") {
        const bool at = a.has("x") && a.has("y"); int x = (int)aiNum(a, "x", -20000, 20000, 0), y = (int)aiNum(a, "y", -20000, 20000, 0);
        aiDo("Paste", [=]() { paste(); if (!g_sel.on) aiFail("There is nothing to paste"); else if (at) { selMoveTo(x, y); aiShow((float)x, (float)y, (float)x + g_sel.w, (float)y + g_sel.h); } });
    } else if (act == "move") {
        const float dx = (float)aiNum(a, "dx", -20000, 20000, 0), dy = (float)aiNum(a, "dy", -20000, 20000, 0); const bool dup = aiBool(a, "duplicate"); if (g_ar.fail) return;
        selTool(T_RECTSEL); auto from = std::make_shared<AiStroke>();
        aiDo("", need("move")); auto st = std::make_shared<double>(-1);
        aiStep(fmt(dup ? "Drag a copy of the selection by %g, %g" : "Drag the selection by %g, %g", dx, dy), [=](double dt) {   // grab it by a selected pixel near its middle
            if (*st < 0) {
                int mx = g_sel.x + g_sel.w / 2, my = g_sel.y + g_sel.h / 2, bx = mx, by = my; i64 best = INT64_MAX;
                for (int y = g_sel.y; y < g_sel.y + g_sel.h; y++) for (int x = g_sel.x; x < g_sel.x + g_sel.w; x++) if (selAt(x, y) > 0) { i64 d = (i64)(x - mx) * (x - mx) + (i64)(y - my) * (y - my); if (d < best) { best = d; bx = x; by = y; } }
                from->p = { bx + .5f, by + .5f }; if (!aiGlideTo(dt, aiCX(bx + .5f), aiCY(by + .5f))) return false;
                g_platModsFake = dup ? MOD_CTRL : 0; aiPress(0, bx + .5f, by + .5f); g_platModsFake = 0; *st = 0; if (!aiInstant()) return false;
            }
            const double T = aiInstant() ? 0 : tclamp((double)hypotf(dx, dy) * g_zoom / g_ar.v, 0.1, 6.0); *st += dt; float k = T > 0 ? (float)tmin(1.0, *st / T) : 1.f; g_ar.frac = k;
            aiDragTo(from->p[0] + dx * k, from->p[1] + dy * k); if (k < 1) return false; aiLift(from->p[0] + dx, from->p[1] + dy); return true;
        });
    } else if (act == "rotate") {
        const float deg = (float)aiNum(a, "angle", -3600, 3600, 0); selTool(T_RECTSEL); auto st = std::make_shared<double>(-1); aiDo("", need("rotate"));
        aiStep(fmt("Turn the selection %g degrees", deg), [=](double dt) {
            if (*st < 0) { if (!g_sel.floating) selLift(g_selTransparent, g_bg); selRotateBegin(); *st = 0; }
            const double T = aiInstant() ? 0 : tclamp(fabs(deg) / 180.0, 0.2, 3.0); *st += dt; float k = T > 0 ? (float)tmin(1.0, *st / T) : 1.f; g_ar.frac = k; selRotateTo(g_selRot.startAng + deg * k * 3.14159265f / 180.f);
            aiAt(aiCX(g_selRot.cx + g_sel.w * .5f + 8 / g_zoom), aiCY(g_selRot.cy)); return k >= 1;
        });
    } else { aiFail("action must be rectangle, ellipse, polygon, all, none, move, rotate, copy, cut, paste or delete"); return; }
    if (g_ar.fail) return;
    aiDo("", []() { if (!g_ar.fail) g_ar.text = g_sel.on ? fmt("Selected: %d x %d at %d, %d.", g_sel.w, g_sel.h, g_sel.x, g_sel.y) : "Nothing is selected now."; });
}
static void aiLayers(const JV& a) {
    aiNoDialog(); const std::string act = aiNorm(a["action"].str()); const int n = (int)g_doc.layers.size(), L = (int)aiNum(a, "layer", 1, n, g_doc.active + 1) - 1; if (g_ar.fail) return;
    auto pick = [](int li) { aiClickOn(fmt("Pick layer %d", li + 1), [=]() { int k = rowToLayer(li), y = k * LROW; if (y < g_layScroll || y + LROW > g_layScroll + LY.layList.h() - 4) g_layScroll = tmax(0, y + LROW - (LY.layList.h() - 4)); IRect r = layerRow(k); return mkRect(r.x0 + 21, r.y0, 21, 21); }, 0, false, [=]() { return li == g_doc.active; }); };
    static const struct { const char* a; int i; const char* w; } B[] = { { "add", 0, "New layer" }, { "duplicate", 1, "Duplicate the layer" }, { "delete", 2, "Delete the layer" }, { "up", 3, "Move the layer up" }, { "down", 4, "Move the layer down" }, { "mergedown", 5, "Merge the layer down" } };
    for (auto& b : B) if (act == b.a) {
        if (b.i == 2 && n < 2) { aiFail("The last layer can't be deleted"); return; } if ((b.i == 4 || b.i == 5) && L == 0) { aiFail("That is the bottom layer"); return; } if (b.i == 3 && L == n - 1) { aiFail("That is the top layer already"); return; } if (b.i < 2 && n >= 64) { aiFail("64 layers is the most"); return; }
        pick(L); const int i = b.i; aiClickOn(b.w, [=]() { return LY.layBtn[i]; }); aiDo("", []() { g_ar.text = fmt("Done: %d layers, layer %d is active.", (int)g_doc.layers.size(), g_doc.active + 1); }); return;
    }
    if (act == "select") pick(L);
    else if (act == "show" || act == "hide") { const bool on = act == "show"; aiClickOn(fmt(on ? "Show layer %d" : "Hide layer %d", L + 1), [=]() { return layerEye(layerRow(rowToLayer(L))); }, 0, false, [=]() { return g_doc.layers[L]->visible == on; }); }
    else if (act == "opacity") {
        if (!a.has("opacity")) { aiFail("opacity, 0 to 100, please"); return; } const float v = (float)aiNum(a, "opacity", 0, 100, 100) / 100; if (g_ar.fail) return; pick(L);
        aiGlide([=](float& x, float& y) { aiMid(LY.layOpacity, x, y); x = (LY.layOpacity.x0 + 5 + v * (LY.layOpacity.w() - 11)) * g_scale; }); aiDo(fmt("Opacity %d%%", (int)lroundf(v * 100)), [=]() { finishPending(); DocShape b = captureShape(); activeLayer().opacity = v; pushShapeUndo("Layer opacity", b); });
    } else { aiFail("action must be add, duplicate, delete, up, down, merge_down, select, show, hide or opacity"); return; }
    g_ar.text = "Done.";
}
static void aiMenu(int id, const std::string& what) { aiClickOn(what, [=]() { for (int i = 0; i < NMENU; i++) if (g_menu[i].id == id) return g_menu[i].r; return LY.menu; }, 0, false, [=]() { return !menuEnabled(id); }); }
static void aiEdit(const JV& a) {
    aiNoDialog(); const std::string act = aiNorm(a["action"].str()); int n = (int)aiNum(a, "times", 1, 100, 1);
    static const struct { const char* a; int id; const char* w; } E[] = { { "undo", M_UNDO, "Undo" }, { "redo", M_REDO, "Redo" }, { "fliphorizontal", M_FLIPH, "Flip horizontally" }, { "flipvertical", M_FLIPV, "Flip vertically" }, { "rotateleft", M_ROTL, "Rotate left" }, { "rotateright", M_ROTR, "Rotate right" } };
    for (auto& e : E) if (act == e.a) { const int id = e.id; if (g_ar.fail) return; if (!menuEnabled(id)) { aiFail(id == M_UNDO ? "There is nothing to undo" : "There is nothing to redo"); return; } for (int i = 0; i < n; i++) aiMenu(id, n > 1 ? fmt("%s %d of %d", e.w, i + 1, n) : std::string(e.w)); g_ar.text = "Done."; return; }
    aiFail("action must be undo, redo, flip_horizontal, flip_vertical, rotate_left or rotate_right");
}
static void aiCanvas(const JV& a) {
    aiNoDialog(); const std::string act = aiNorm(a["action"].str()); const bool isNew = act == "new"; const int w = (int)aiNum(a, "width", 1, 8192, isNew ? 800 : g_doc.w), h = (int)aiNum(a, "height", 1, 8192, isNew ? 600 : g_doc.h); if (g_ar.fail) return;
    if (isNew) {
        if (g_doc.modified && !aiBool(a, "discard_changes")) { aiFail("The picture has unsaved changes. Ask the user, then save_file first or pass discard_changes: true"); return; }
        u32 c = HEX(0xFFFFFF); if (a.has("background")) c = aiColor(a, "background"); if (g_ar.fail) return;
        aiGlide([](float& x, float& y) { aiMid(g_menu[0].r, x, y); }); aiDo(fmt("New picture, %d x %d", w, h), [=]() { finishPending(); docNew(w, h, c); afterDocChange(); });
    } else if (act == "resize" || act == "scale") aiDo(fmt(act == "scale" ? "Scale the picture to %d x %d" : "Canvas size %d x %d", w, h), [=]() { appCanvasSize(w, h, act == "scale"); });
    else { aiFail("action must be new, resize (adds or crops space at the right and bottom) or scale"); return; }
    g_ar.text = fmt("The canvas is %d x %d now.", w, h);
}
static void aiOpen(const JV& a) {
    aiNoDialog(); std::string p; if (g_ar.fail || !aiPath(a["path"].str(), false, p)) return;
    if (g_doc.modified && !aiBool(a, "discard_changes")) { aiFail("The picture has unsaved changes. Ask the user, then save_file first or pass discard_changes: true"); return; }
    aiGlide([](float& x, float& y) { aiMid(g_menu[1].r, x, y); });
    aiDo("Open " + fileName(p), [=]() { finishPending(); openPath(p); std::string m; if (aiTakeMessage(m)) aiFail(m); else g_ar.text = fmt("Opened %s: %d x %d, %d layers.", fileName(p).c_str(), g_doc.w, g_doc.h, (int)g_doc.layers.size()); });
}
static void aiSave(const JV& a) {
    aiNoDialog(); std::string p = g_doc.path; if (g_ar.fail) return; if (a.has("path")) { if (!aiPath(a["path"].str(), true, p)) return; } else if (p.empty()) { aiFail("The picture has no file yet: give a path"); return; }
    if (p != g_doc.path && !aiBool(a, "overwrite")) { FILE* f = platFopen(p, "rb"); if (f) { fclose(f); aiFail(p + " exists already: pick another name, or ask the user and pass overwrite: true"); return; } }
    DitherSet d; auto find = [](const std::string& s, int n, const std::function<const char*(int)>& at) { for (int i = 0; i < n; i++) if (aiNorm(at(i)) == aiNorm(s)) return i; return -1; };
    if (a.has("dither")) { d.mode = find(a["dither"].str(), DITHER_N, [](int i) { return DITHER_NAMES[i]; }); if (aiNorm(a["dither"].str()) == "none") d.mode = 0; }
    if (a.has("dither_colors")) d.pal = find(a["dither_colors"].str(), (int)ditherPals().size(), [](int i) { return ditherPals()[i].name; });
    if (d.mode < 0 || d.pal < 0) { aiFail("I don't know that dither: reference with topic dither lists them"); return; }
    int want = (int)aiNum(a, "dither_pixel", 1, 8, 1); for (int v : PIX_OPTS) if (v <= want) d.pix = v; want = (int)aiNum(a, "dither_strength", 25, 100, 100); for (int v : STR_OPTS) if (v <= want) d.str = v;
    const int fps = (int)aiNum(a, "fps", 12, 60, g_gifFps); if (fps != 12 && fps != 24 && fps != 60) aiFail("fps must be 12, 24 or 60"); if (g_ar.fail) return;
    aiGlide([](float& x, float& y) { for (auto& m : g_menu) if (m.id == M_SAVE) aiMid(m.r, x, y); });
    aiDo("Save " + fileName(p), [=]() {
        DitherSet k = g_dith; int kf = g_gifFps; g_dith = d; g_gifFps = fps; g_dithAsked = true; bool ok = saveTo(p); g_dithAsked = false; g_dith = k; g_gifFps = kf;
        std::string m; if (aiTakeMessage(m) || !ok) aiFail(m.empty() ? "It could not be saved" : m); else g_ar.text = "Saved " + p;
    });
}
static void aiView(const JV& a) {
    aiNoDialog(); if (aiBool(a, "fit")) aiDo("Zoom to fit", []() { zoomFit(); });
    if (a.has("zoom")) { const float z = (float)aiNum(a, "zoom", ZOOMS[0], 48, 1); aiDo(fmt("Zoom %d%%", (int)lroundf(z * 100)), [=]() { zoomAt(z, (LY.view.x0 + LY.view.w() / 2.f) * g_scale, (LY.view.y0 + LY.view.h() / 2.f) * g_scale); }); }
    if (a.has("center_x") || a.has("center_y")) { const float x = (float)aiNum(a, "center_x", -20000, 20000, g_doc.w / 2.f), y = (float)aiNum(a, "center_y", -20000, 20000, g_doc.h / 2.f); aiDo(fmt("Scroll to %g, %g", x, y), [=]() { g_panX = viewW() / 2 - x * g_zoom; g_panY = viewH() / 2 - y * g_zoom; clampPan(); }); }
    aiDo("", []() { g_ar.text = fmt("Zoom %d%%.", (int)lroundf(g_zoom * 100)); });
}
static void aiLook(const JV& a) {
    const bool win = aiNorm(a["what"].str("canvas")) == "window"; const int mx = (int)aiNum(a, "max_size", 64, 4096, win ? 2048 : 1024), x = (int)aiNum(a, "x", 0, 20000, 0), y = (int)aiNum(a, "y", 0, 20000, 0), w = (int)aiNum(a, "width", 1, 20000, 20000), h = (int)aiNum(a, "height", 1, 20000, 20000); if (g_ar.fail) return;
    const IRect r = mkRect(x, y, w, h);
    if (!win) { aiDo("Look at the picture", [=]() { aiLookCanvas(r, mx); }); return; }
    auto st = std::make_shared<int>(0);
    aiStep("Look at the window", [=](double) {
        if (*st == 0) { g_aiWantShot = true; g_aiShotDone = false; *st = 1; return false; }
        if (!g_aiShotDone && ++*st < 120) return false;
        if (!g_aiShotDone || g_shotPixels.empty()) aiFail("The window can't be captured right now (is it minimized?)"); else aiPicture(g_shotPixels, g_shotW, g_shotH, r, mx, "The window, in window pixels as mouse uses them");
        return true;
    });
}
static void aiMouse(const JV& a) {
    const std::string act = aiNorm(a["action"].str("click")); const bool canvas = aiNorm(a["space"].str("window")) == "canvas"; const int b = aiButton(a), mods = aiMods(a); std::vector<float> p;
    if (a.has("points")) { if (!aiPoints(a["points"], p)) aiFail("points must be like [[10,20],[30,40]]"); } else p = { (float)aiNum(a, "x", -20000, 20000, 0), (float)aiNum(a, "y", -20000, 20000, 0) };
    const double hold = aiNum(a, "hold_ms", 0, 20000, 0) / 1000; const float wheel = (float)aiNum(a, "wheel", -100, 100, 0); if (g_ar.fail) return; if (p.empty()) { aiFail("Where? x and y are missing"); return; }
    auto at = [=](size_t i, float& x, float& y) { x = canvas ? aiCX(p[i * 2]) : p[i * 2]; y = canvas ? aiCY(p[i * 2 + 1]) : p[i * 2 + 1]; x = tclamp(x, 0.f, g_winW - 1.f); y = tclamp(y, 0.f, g_winH - 1.f); };
    aiGlide([=](float& x, float& y) { at(0, x, y); }); const std::string pos = fmt(" at %g, %g", p[0], p[1]) + (canvas ? " on the canvas" : "");
    if (act == "move") aiDo("Point" + pos, []() { appMouseMove((int)g_aiCur.x, (int)g_aiCur.y); });
    else if (act == "wheel") { if (!wheel) { aiFail("wheel says how many notches: up is positive"); return; } const int n = tmax(1, (int)fabsf(wheel)); aiDo(fmt("Turn the wheel %g", wheel) + pos, [=]() { g_platModsFake = mods; for (int i = 0; i < n; i++) appWheel(wheel / n, 0, (int)g_aiCur.x, (int)g_aiCur.y); }); }
    else if (act == "click" || act == "doubleclick" || act == "drag") {
        if (act == "drag" && p.size() < 4) { aiFail("A drag needs points: at least two"); return; }
        g_ar.wait += hold; auto st = std::make_shared<std::pair<size_t, double>>(0, 0.0); const bool dbl = act == "doubleclick"; const size_t n = act == "drag" ? p.size() / 2 : 1;
        aiStep((dbl ? "Double-click" : n > 1 ? "Drag from" : b == 1 ? "Right-click" : "Click") + pos, [=](double dt) {
            g_ar.mods = g_platModsFake = mods; float x, y; auto btn = [&](bool down, bool d) { appMouseButton(b, down, (int)g_aiCur.x, (int)g_aiCur.y, d); };
            if (st->first == 0) { if (dbl) { btn(true, false); btn(false, false); } btn(true, dbl); g_ar.holding = true; g_ar.btn = b; g_aiCur.click = g_now; st->first = 1; return false; }
            if (st->first < n) { at(st->first, x, y); bool there = aiGlideTo(dt, x, y); appMouseMove((int)g_aiCur.x, (int)g_aiCur.y); if (there) st->first++; return false; }
            st->second += dt; if (st->second < tmax(hold, aiInstant() ? 0 : g_ar.dwell)) return false;
            g_ar.holding = false; btn(false, false); g_ar.mods = 0; return true;
        });
    } else { aiFail("action must be move, click, double_click, drag or wheel"); return; }
    g_ar.text = "Done.";
}
static void aiKeyboard(const JV& a) {
    std::vector<std::string> keys; if (a["keys"].isStr()) keys.push_back(a["keys"].s); for (auto& k : a["keys"].a) keys.push_back(k.str()); if (keys.size() > 200) { aiFail("At most 200 keys"); return; }
    for (auto& raw : keys) {
        std::string s = lowerStr(raw); int m = 0; for (;;) { if (s.compare(0, 5, "ctrl+") == 0) { m |= MOD_CTRL; s.erase(0, 5); } else if (s.compare(0, 6, "shift+") == 0) { m |= MOD_SHIFT; s.erase(0, 6); } else if (s.compare(0, 4, "alt+") == 0) { m |= MOD_ALT; s.erase(0, 4); } else break; }
        const int k = aiKeyOf(s); if (!k) { aiFail("I don't know the key \"" + raw + "\": use names like enter, esc, left, f1, b or ctrl+shift+z"); return; }
        aiDo("Press " + raw, [=]() { aiKey(k, m); });
    }
    if (a["text"].isStr()) { const std::string t = a["text"].s; if (t.size() > 5000) { aiFail("At most 5000 characters"); return; } aiDo("Type \"" + (t.size() > 40 ? t.substr(0, 40) + ".." : t) + "\"", [=]() { for (size_t i = 0; i < t.size();) { u32 c = utf8Next(t, i); if (c == '\n') aiKey(K_ENTER); else if (c >= 32) appChar(c); } }); }
    if (keys.empty() && !a["text"].isStr()) aiFail("Give keys, text or both"); g_ar.text = g_ar.fail ? g_ar.text : "Done.";
}
static void aiWait(const JV& a) {
    const double ms = aiNum(a, "ms", 0, 30000, a.has("until_settled") ? 20000 : 1000) / 1000; const bool settle = aiBool(a, "until_settled"); if (g_ar.fail) return; auto t = std::make_shared<double>(0);
    aiStep(settle ? "Wait until everything has settled" : fmt("Wait %.1f seconds", ms), [=](double dt) { *t += dt; g_ar.frac = ms > 0 ? (float)(*t / ms) : 1; std::string b = aiBusyWith(); if (settle && b.empty() && *t > 0.1) { g_ar.text = "Everything has settled."; return true; } if (*t < ms) return false; g_ar.text = b.empty() ? "Waited." : "Waited; still moving: " + b + "."; return true; });
}
static void aiClickUi(const JV& a) {
    const std::string want = a["target"].str(), n = aiNorm(want); const int b = aiButton(a); if (n.empty()) aiFail("target is an id or a label from ui_elements"); if (g_ar.fail) return;
    auto L = aiUiList(); int hit = -1; for (int pass = 0; pass < 4 && hit < 0; pass++) for (int i = 0; i < (int)L.size() && hit < 0; i++) {
        const std::string id = aiNorm(L[i].id), lb = aiNorm(L[i].label); size_t c = L[i].id.find(':'); const std::string tail = c == std::string::npos ? "" : aiNorm(L[i].id.substr(c + 1));
        if (pass == 0 ? lowerStr(L[i].id) == lowerStr(want) : pass == 1 ? id == n || lb == n : pass == 2 ? tail == n || lb == "checkbox" + n : n.size() > 2 && lb.find(n) != std::string::npos) hit = i;
    }
    if (hit < 0) { aiFail("Nothing on screen is called \"" + want + "\": ui_elements lists what there is"); return; }
    const IRect r = L[hit].r; aiClickOn("Click " + (L[hit].id.compare(0, 6, "dialog") == 0 ? L[hit].label : L[hit].id), [=]() { return r; }, b, aiBool(a, "double"));
    aiDo("", []() { Dialog* d = topDialog(); g_ar.text = d ? "Clicked. The \"" + d->title + "\" window is open." : "Clicked."; });
}

static const char* AI_PAINT_PROPS =
    R"("tool":{"type":"string","description":"Tool name, e.g. Brush, Pencil, Fill With Color, Line, Rectangle, Ellipse, Spray Can, Neon Sign, Flames"},)"
    R"("foreground":{"type":"string","description":"#RRGGBB, #RRGGBBAA, transparent or a color name. What the left button paints with"},)"
    R"("background":{"type":"string","description":"Second color: right button, pattern gaps, shape fills"},)"
    R"("pattern":{"type":"integer","description":"0 = solid, 1 to 95 (see reference patterns)."},"shader":{"type":"string","description":"Animated paint by name, or none"},)"
    R"("paint_scale":{"type":"integer","description":"1 to 4: how big patterns and shaders are drawn"},"size":{"type":"integer","description":"Brush size, line width or object size in pixels"},)"
    R"("options":{"type":"object","description":"Other settings by name, e.g. {\"fill_style\":2,\"smooth\":true} (see reference options)."})";
static const std::vector<AiToolDef>& aiToolDefs() {
    static std::vector<AiToolDef> v; static std::deque<std::string> keep; if (!v.empty()) return v;
    auto S = [&](const std::string& props, const char* req = "") { keep.push_back("{\"type\":\"object\",\"properties\":{" + props + "}" + (*req ? std::string(",\"required\":[") + req + "]" : std::string()) + "}"); return keep.back().c_str(); };
    const std::string PP = AI_PAINT_PROPS, XY = R"("x":{"type":"number"},"y":{"type":"number"})";
    const std::string pts = R"("points":{"type":"array","description":"Canvas pixels: [[x,y],[x,y],...]","items":{"type":"array","items":{"type":"number"}}})";
    const std::string st = pts + R"(,"button":{"type":"string","enum":["left","right"]},"closed":{"type":"boolean","description":"Go back to the first point"},"smooth":{"type":"boolean","description":"Round the line through the points"},"modifiers":{"type":"array","items":{"type":"string","enum":["shift","ctrl","alt"]}},"hold_ms":{"type":"integer","description":"Keep the button down this long at the end (spray, lava, twirl)."},"duration_ms":{"type":"integer","description":"Take this long over the stroke"})";
    const std::string look = R"("look":{"type":"boolean","description":"Also return a picture of the canvas afterwards"})";
    v = {
        { "get_state", "Get the state", "Canvas size, current tool, colors, options, layers, selection, undo, open windows. Call this first.", S(""), true },
        { "look", "Look at the picture", "Returns a PNG of the canvas, or of the whole window (what: window) with its toolbox, panels and dialogs. x, y, width, height crop it.", S(R"("what":{"type":"string","enum":["canvas","window"]},)" + XY + R"(,"width":{"type":"number"},"height":{"type":"number"},"max_size":{"type":"integer","description":"Longest side of the returned picture"})"), true },
        { "reference", "Look something up", "Lists the tools (what each does, sizes, options), options, shaders, patterns (a numbered picture), palette, fonts, dither settings or keys. name narrows tools and fonts down.", S(R"("topic":{"type":"string","enum":["tools","options","shaders","patterns","palette","fonts","dither","keys"]},"name":{"type":"string"})", "\"topic\""), true },
        { "set_paint", "Pick tool, colors and options", "Picks the tool and what it paints with. Anything left out stays as it is.", S(PP + R"(,"swap_colors":{"type":"boolean"})"), false },
        { "draw", "Draw", "Draws strokes with the mouse, one after the other. Each stroke is a drag along its points and may bring its own tool, colors, size and options (they stay set for the next ones). Shapes: two opposite corners. Fill, Bomb, Tree, Balloons and the like: a click at every point. Polygon: its corners. Curve: start, end, then one or two bends. One stroke is one undo step.",
          S("\"strokes\":{\"type\":\"array\",\"items\":{\"type\":\"object\",\"properties\":{" + st + "," + PP + "},\"required\":[\"points\"]}}," + look, "\"strokes\""), false },
        { "write_text", "Write text", "Writes text on the canvas; x, y is its top left corner. \\n starts a new line.", S(R"("text":{"type":"string"},)" + XY + R"(,"size":{"type":"integer","description":"Pixels, 4 to 400"},"font":{"type":"string","description":"An installed font (reference fonts)."},"foreground":{"type":"string"},"background":{"type":"string"},"pattern":{"type":"integer"},"shader":{"type":"string"},"vertical":{"type":"boolean"},"smooth":{"type":"boolean"},)" + look, "\"text\",\"x\",\"y\""), false },
        { "selection", "Select, move, copy", "Selects part of the active layer and moves, turns, copies, cuts, pastes or deletes it. Painting outside a selection does nothing, so use action none when done. What you move or cut away leaves a see-through hole. copy and cut use the user's clipboard.", S(R"("action":{"type":"string","enum":["rectangle","ellipse","polygon","all","none","move","rotate","copy","cut","paste","delete"]},)" + XY + R"(,"width":{"type":"number"},"height":{"type":"number"},)" + pts + R"(,"dx":{"type":"number"},"dy":{"type":"number"},"duplicate":{"type":"boolean","description":"move: leave a copy behind"},"angle":{"type":"number","description":"rotate: degrees clockwise"})", "\"action\""), false },
        { "layers", "Layers", "Works on the layers. layer counts from 1 at the bottom; without it the active layer is meant. New layers are see-through and go above the active one.", S(R"("action":{"type":"string","enum":["add","duplicate","delete","up","down","merge_down","select","show","hide","opacity"]},"layer":{"type":"integer"},"opacity":{"type":"number","description":"0 to 100"})", "\"action\""), false },
        { "edit", "Undo, redo, flip, rotate", "Undo or redo steps, or flip / rotate the whole picture (just the selection, if there is one).", S(R"("action":{"type":"string","enum":["undo","redo","flip_horizontal","flip_vertical","rotate_left","rotate_right"]},"times":{"type":"integer"})", "\"action\""), false },
        { "canvas", "New picture, canvas size", "new: an empty picture; resize: more or less space at the right and bottom; scale: stretch the picture.", S(R"("action":{"type":"string","enum":["new","resize","scale"]},"width":{"type":"integer"},"height":{"type":"integer"},"background":{"type":"string","description":"new: its color, or transparent"},"discard_changes":{"type":"boolean","description":"new: throw unsaved changes away. Only after asking the user"})", "\"action\""), false },
        { "open_file", "Open a picture", "Opens a .png, .bmp or .ggp file. A name without a folder is looked for in the last used folder.", S(R"("path":{"type":"string"},"discard_changes":{"type":"boolean"})", "\"path\""), false },
        { "save_file", "Save the picture", "Saves as .png or .bmp (flat), .gif (a seamless loop of the animated paints) or .ggp (keeps layers and animated paint). Without a path it saves to the file it came from. Dithering is optional.", S(R"("path":{"type":"string"},"overwrite":{"type":"boolean"},"fps":{"type":"integer","enum":[12,24,60]},"dither":{"type":"string"},"dither_colors":{"type":"string"},"dither_pixel":{"type":"integer"},"dither_strength":{"type":"integer"})"), false },
        { "view", "Zoom and scroll", "Changes what part of the canvas the user sees. zoom 1 is actual size.", S(R"("fit":{"type":"boolean"},"zoom":{"type":"number"},"center_x":{"type":"number"},"center_y":{"type":"number"})"), false },
        { "ui_elements", "List the buttons on screen", "Everything that can be clicked right now (menus, tools, options, layer buttons, wells, or the open window's buttons, boxes and rows) with its id and place in window pixels. filter keeps only what contains that text.", S(R"("filter":{"type":"string"})"), true },
        { "click_ui", "Click a button", "Clicks something from ui_elements by its id or label, e.g. menu:Options or OK.", S(R"("target":{"type":"string"},"button":{"type":"string","enum":["left","right"]},"double":{"type":"boolean"})", "\"target\""), false },
        { "mouse", "Use the mouse", "The plain mouse, for anything without its own tool: move, click, double_click, drag along points, or turn the wheel. space window: pixels of the window as in look (what: window); space canvas: canvas pixels.", S(R"("action":{"type":"string","enum":["move","click","double_click","drag","wheel"]},)" + XY + "," + pts + R"(,"space":{"type":"string","enum":["window","canvas"]},"button":{"type":"string","enum":["left","right","middle"]},"modifiers":{"type":"array","items":{"type":"string","enum":["shift","ctrl","alt"]}},"wheel":{"type":"number","description":"Notches, up is positive"},"hold_ms":{"type":"integer"})", "\"action\""), false },
        { "keyboard", "Use the keyboard", "Presses keys such as ctrl+z, enter, esc, [, f1 one after the other, then types text into whatever is waiting for it.", S(R"("keys":{"type":"array","items":{"type":"string"}},"text":{"type":"string"})"), false },
        { "wait", "Wait", "Waits, for example until bombs, lava, growing trees and drips have settled.", S(R"("ms":{"type":"integer","description":"At most 30000"},"until_settled":{"type":"boolean"})"), true },
        { "say", "Tell the user", "Shows a short message in the AI panel, such as what you are about to draw.", S(R"("text":{"type":"string"})", "\"text\""), true },
    };
    return v;
}
static void aiBuild(const std::string& t, const JV& a) {
    if (t == "get_state") { aiDo("Read the state", []() { g_ar.text = aiState().dump(); }); }
    else if (t == "look") aiLook(a); else if (t == "reference") { const JV k = a; aiDo("Look up " + a["topic"].str("tools"), [=]() { aiReference(k); }); }
    else if (t == "set_paint") { aiNoDialog(); aiPaintArgs(a); aiDo("", []() { g_ar.text = fmt("%s, foreground %s, background %s, pattern %d, shader %s", aiToolName(g_tool, g_fireMode).c_str(), aiHex(g_fg).c_str(), aiHex(g_bg).c_str(), g_pattern, g_fx ? FX_NAMES[g_fx] : "none"); if (int* p = toolSizePtr(g_tool)) g_ar.text += fmt(", size %d.", *p); }); }
    else if (t == "draw") aiDraw_(a); else if (t == "write_text") aiWrite(a); else if (t == "selection") aiSelection(a); else if (t == "layers") aiLayers(a); else if (t == "edit") aiEdit(a); else if (t == "canvas") aiCanvas(a);
    else if (t == "open_file") aiOpen(a); else if (t == "save_file") aiSave(a); else if (t == "view") aiView(a); else if (t == "click_ui") aiClickUi(a); else if (t == "mouse") aiMouse(a); else if (t == "keyboard") aiKeyboard(a); else if (t == "wait") aiWait(a);
    else if (t == "ui_elements") {
        const std::string f = lowerStr(a["filter"].str());
        aiDo("Read the buttons", [=]() { g_ar.text = "id | what | x, y in window pixels\n"; for (auto& e : aiUiList()) { if (!f.empty() && lowerStr(e.id + " " + e.label).find(f) == std::string::npos) continue; float x, y; aiMid(e.r, x, y); g_ar.text += e.id + " | " + e.label + fmt(" | %d, %d", (int)x, (int)y) + (e.on ? " | on" : "") + "\n"; } });
    } else if (t == "say") { std::string s = a["text"].str(); if (s.size() > 400) s.resize(400); aiDo("Says: " + s, [=]() { g_aiSay = s; g_ar.text = "Shown."; }); }
    else aiFail("Unknown tool " + t);
    g_ar.wantLook = (t == "draw" || t == "write_text") && aiBool(a, "look");
}

// ---------------------------------------------------------------- playing them ----------------------------------------------------------------
static void aiEndRun() {
    AiResult r; r.err = g_ar.fail; r.text = g_ar.text; r.png.swap(g_ar.png);
    if (!r.err && !g_toast.empty() && (g_toast != g_ar.toast0 || g_toastUntil != g_ar.toastT0) && g_toast.compare(0, 5, "Saved") != 0) r.text += " GGPaint says: " + g_toast;
    for (auto i = g_aiLog.rbegin(); i != g_aiLog.rend(); ++i) { if (i->st == 0) i->st = r.err ? 2 : 1; if (i->head) break; }
    if (r.err) aiLogAdd("    " + r.text.substr(0, 160), false), g_aiLog.back().st = 2;
    aiFinishJob(g_ar.job, r); g_ar = AiRun(); g_aiNowText.clear(); g_aiLastBusy = g_now;
}
static void aiStopNow() {   // the Stop button, or Esc
    aiLetGo(); g_aiBlocked = true; g_aiPaused = false;
    if (g_ar.job) { std::string at = g_ar.shown ? fmt(" during step %d of %d (%s)", g_ar.shown, g_ar.total, g_aiNowText.c_str()) : ""; g_ar.fail = true; g_ar.text = "The user pressed Stop" + at + ". Don't go on: ask them what they want."; aiEndRun(); }
}
static void aiUpdate() {
    static double last = 0; const double now = platTime(), dt = tclamp(now - last, 0.0, 0.1); last = now;
    if (!g_ar.job) {
        AiJobP j;
        {
            std::lock_guard<std::mutex> l(g_aiQm); if (g_aiQ.empty()) return;
            if (!g_aiQ.front()->cancel && !g_aiBlocked && (g_aiPaused || g_cap != CAP_NONE || g_m.down[0] || g_m.down[1] || g_m.down[2])) return;   // never in the middle of your own stroke
            j = g_aiQ.front(); g_aiQ.pop_front();
        }
        AiResult r; r.err = true; if (j->cancel) { r.text = "Cancelled."; aiFinishJob(j, r); return; }
        const AiToolDef* d = aiFindTool(j->tool); g_aiWho = j->client; g_aiLastBusy = g_now;
        if (g_aiBlocked && !(d && d->readOnly)) { r.text = "The user pressed Stop in GGPaint and hasn't allowed more yet. Ask them what they want; the Allow button in the AI panel lets you go on."; aiFinishJob(j, r); return; }
        platUnminimize(); g_ar = AiRun(); g_ar.job = j; g_ar.tool = g_tool * 4 + (g_tool == T_FIRE ? g_fireMode : 0); g_ar.toast0 = g_toast; g_ar.toastT0 = g_toastUntil;
        aiLogAdd(d ? d->title : j->tool, true); aiBuild(j->tool, j->args); if (g_ar.fail) { aiEndRun(); return; }
        if (g_ar.wantLook) aiDo("Look at the picture", []() { g_ar.text += " "; aiLookCanvas(mkRect(0, 0, g_doc.w, g_doc.h), 1024); });
        // the pace you picked, unless the call would take so long that the program at the other end gives up waiting (about 20 s)
        static const float V[4] = { 500, 1600, 6000, 1e9f }; static const double D[4] = { 0.3, 0.1, 0.02, 0 };
        g_ar.v = V[g_aiPace]; g_ar.dwell = D[g_aiPace]; const double est = g_ar.len / g_ar.v + g_ar.glides * 250 / (g_ar.v * 1.6) + g_ar.steps.size() * g_ar.dwell, room = tmax(4.0, 20 - g_ar.wait);
        if (est > room) { g_ar.v *= (float)(est / room); g_ar.dwell /= est / room; }
    }
    g_aiLastBusy = g_now;
    if (g_ar.job->cancel) { aiLetGo(); aiFail("Cancelled"); g_ar.text = "Cancelled by " + g_ar.job->client; aiEndRun(); return; }
    if (g_aiPaused && !g_ar.holding) return;
    g_aiActing = g_aiActed = true; g_platModsFake = g_ar.mods; double step = dt; const double t0 = platTime();
    while (!g_ar.fail && g_ar.at < g_ar.steps.size()) {
        AiStep& s = g_ar.steps[g_ar.at];
        if (!g_ar.begun) {
            g_ar.begun = true; g_ar.still = 0;
            if (!s.what.empty()) { for (auto i = g_aiLog.rbegin(); i != g_aiLog.rend() && !i->head; ++i) if (i->st == 0) i->st = 1; g_ar.frac = 0; g_ar.shown++; g_aiNowText = s.what; aiLogAdd("    " + s.what, false); aiJobEvent(g_ar.job, g_ar.shown, g_ar.total, s.what); }
        }
        if (!s.run(step)) break;
        g_ar.at++; g_ar.begun = false; step = 0; if (platTime() - t0 > 0.010 || (g_aiPaused && !g_ar.holding)) break;
    }
    g_aiActing = false; g_platModsFake = -1;
    if (g_ar.fail) { aiLetGo(); aiEndRun(); } else if (g_ar.at >= g_ar.steps.size()) aiEndRun();
}

// ---------------------------------------------------------------- what you see ----------------------------------------------------------------
static int g_aiPX = 0, g_aiPY = 0; static bool g_aiSmall = false, g_aiHideUntilNext = false; static double g_aiHideAt = 0;   // the panel: dragged by, rolled up, closed
static const int AI_PW = 250, AI_ROWS = 8;
static struct { int x = -1, y = -1, dx = 0, dy = 0; bool down = false, drag = false; } g_aiPm;   // your real mouse over the panel
static int aiPanelH() { return g_aiSmall ? 40 : 24 + 14 + (g_aiSay.empty() ? 0 : 28) + 14 + 12 + AI_ROWS * 12 + 6 + 38; }
static IRect aiPanel() {
    int h = aiPanelH(), x = LY.view.x1 - AI_PW - 8 + g_aiPX, y = LY.view.y0 + 8 + g_aiPY; return mkRect(tclamp(x, 4, tmax(4, UW - AI_PW - 4)), tclamp(y, 24, tmax(24, UH - h - 4)), AI_PW, h);
}
static bool aiPanelOn() { if (g_aiHideUntilNext && g_aiLastBusy > g_aiHideAt + 0.01) g_aiHideUntilNext = false; return !g_aiHideUntilNext && (g_ar.job || g_aiPaused || g_aiBlocked || g_now - g_aiLastBusy < 20); }
static IRect aiPBtn(int i) { IRect p = aiPanel(); if (i < 2) return mkRect(p.x1 - 4 - 18 * (2 - i), p.y0 + 6, 16, 14); return mkRect(p.x0 + 8 + (i - 2) * 79, p.y1 - 29, 76, 23); }   // roll up, close | pause, stop, speed
static bool aiPDown(int i) { return g_aiPm.down && aiPBtn(i).has(g_aiPm.x, g_aiPm.y) && aiPBtn(i).has(g_aiPm.dx, g_aiPm.dy); }
static void aiPutButton(int i, const std::string& s, bool on = true) { IRect r = aiPBtn(i); drawButton(r, s, on, false, on && aiPDown(i)); }
static void aiTick(int x, int y, int st) {
    if (st == 1) for (int k = 0; k < 2; k++) { lineUI(x, y + 3 + k, x + 2, y + 5 + k, HEX(0x007000)); lineUI(x + 2, y + 5 + k, x + 6, y + 1 + k, HEX(0x007000)); }
    else if (st == 2) for (int k = 0; k < 2; k++) { lineUI(x + k, y + 1, x + 4 + k, y + 5, HEX(0xC00000)); lineUI(x + k, y + 5, x + 4 + k, y + 1, HEX(0xC00000)); }
    else for (int k = 0; k < 4; k++) vline(x + 1 + k, y + k, 7 - 2 * k, C_SELBG);
}
static void aiLogRows(const IRect& l, int rows, int scroll) {
    fillRect(l.x0, l.y0, l.w(), l.h(), C_WHITE); bevelSunken(l.x0, l.y0, l.w(), l.h()); IRect old = g_clip; setClip(mkRect(l.x0 + 2, l.y0 + 2, l.w() - 4, l.h() - 4));
    const int n = (int)g_aiLog.size(), first = tmax(0, n - rows - scroll);
    for (int i = 0; i < rows && first + i < n; i++) { const AiLogLine& L = g_aiLog[first + i]; int y = l.y0 + 4 + i * 12; if (!L.head) aiTick(l.x0 + 6, y, L.st); g_bold = L.head; drawText(l.x0 + (L.head ? 5 : 16), y, fitText(L.head ? L.t : L.t.substr(4), l.w() - (L.head ? 12 : 22)), L.st == 2 ? HEX(0xC00000) : C_TEXT); g_bold = false; }
    g_clip = old;
}
static void aiDrawPanel() {
    if (!aiPanelOn()) return;
    IRect p = aiPanel(); fillRect(p.x0, p.y0, p.w(), p.h(), C_FACE); bevel4(p.x0, p.y0, p.w(), p.h(), C_HILITE, C_LIGHT, C_SHADOW, C_DARK);
    drawTitleFill(mkRect(p.x0 + 4, p.y0 + 4, p.w() - 8, 18)); g_bold = true; drawText(p.x0 + 8, p.y0 + 8, fitText("AI: " + (g_aiWho.empty() ? std::string("ready") : g_aiWho), p.w() - 60), C_WHITE); g_bold = false;
    for (int i = 0; i < 2; i++) { IRect b = aiPBtn(i); bool dn = aiPDown(i); fillRect(b.x0, b.y0, b.w(), b.h(), C_FACE); if (dn) bevelPressed(b.x0, b.y0, b.w(), b.h()); else bevelRaised(b.x0, b.y0, b.w(), b.h()); drawCaptionGlyph(b.x0 + dn, b.y0 + dn, i ? 2 : g_aiSmall ? 1 : 0, false); }
    std::string st = g_aiBlocked ? std::string("Stopped by you") : g_aiPaused ? std::string("Paused: the canvas is yours") : g_ar.job ? fmt("Step %d of %d", g_ar.shown, g_ar.total) : std::string("Done, waiting for more");
    int y = p.y0 + 27; if (g_aiSmall) { drawText(p.x0 + 8, y, fitText(st + (g_ar.job ? ": " + g_aiNowText : std::string()), p.w() - 16), C_TEXT); return; }
    g_bold = true; drawText(p.x0 + 8, y, st, C_TEXT); g_bold = false; y += 14;
    if (!g_aiSay.empty()) { auto w = wrapText(g_aiSay, p.w() - 18); for (int i = 0; i < 2 && i < (int)w.size(); i++) drawText(p.x0 + 8, y + i * 12, i == 1 && w.size() > 2 ? fitText(w[i] + "...", p.w() - 18) : w[i], C_TITLE); y += 28; }
    drawText(p.x0 + 8, y, fitText(g_ar.job ? g_aiNowText : "", p.w() - 16), C_TEXT); y += 12;
    fillRect(p.x0 + 8, y, p.w() - 16, 10, C_WHITE); bevelSunken(p.x0 + 8, y, p.w() - 16, 10); float f = g_ar.job && g_ar.total ? tclamp((g_ar.shown - 1 + tclamp(g_ar.frac, 0.f, 1.f)) / g_ar.total, 0.f, 1.f) : 0;
    for (int x = 0; x < (int)(f * (p.w() - 20)); x += 8) fillRect(p.x0 + 10 + x, y + 2, 6, 6, C_SELBG); y += 14;
    aiLogRows(mkRect(p.x0 + 8, y, p.w() - 16, AI_ROWS * 12 + 6), AI_ROWS, 0);
    aiPutButton(2, g_aiPaused ? "Resume" : "Pause", !g_aiBlocked); aiPutButton(3, g_aiBlocked ? "Allow" : "Stop"); aiPutButton(4, AI_PACES[g_aiPace]);
}
static const char* AI_ARROW[19] = { "#...........", "##..........", "#o#.........", "#oo#........", "#ooo#.......", "#oooo#......", "#ooooo#.....", "#oooooo#....", "#ooooooo#...", "#oooooooo#..", "#ooooooooo#.", "#oooooo#####", "#ooo#oo#....", "#oo##oo#....", "#o#..#oo#...", "##...#oo#...", "#.....#oo#..", "......#oo#..", ".......##..." };
static void aiDrawPointer() {
    if (!g_aiCur.placed || !(g_ar.job || g_now - g_aiLastBusy < 4)) return;
    const int x = (int)floorf(g_aiCur.x / g_scale), y = (int)floorf(g_aiCur.y / g_scale); const double c = g_now - g_aiCur.click;
    if (c < 0.35 || g_ar.holding) { int r = g_ar.holding ? 5 + (int)(fmod(g_now, 0.5) * 8) : 4 + (int)(c * 40); rectOutline(x - r, y - r, r * 2 + 1, r * 2 + 1, C_SELBG); rectOutline(x - r - 1, y - r - 1, r * 2 + 3, r * 2 + 3, C_WHITE); }
    for (int b = 0; b < 19; b++) for (int a = 0; a < 12; a++) if (AI_ARROW[b][a] != '.') pset(x + a, y + b, AI_ARROW[b][a] == '#' ? C_WHITE : C_SELBG);
    std::string n = fitText(g_aiWho, 120); int w = textWidth(n) + 8, tx = tmin(x + 13, UW - w - 2), ty = tmin(y + 14, UH - 16); fillRect(tx, ty, w, 14, HEX(0xFFFFE1)); rectOutline(tx, ty, w, 14, C_DARK); drawText(tx + 4, ty + 3, n, C_TEXT);
}
static void aiDraw() { aiDrawPointer(); aiDrawPanel(); }
static int aiLamp() { return !g_aiOn ? 0 : g_ar.job ? 2 : 1; }   // the dot next to AI in the menu bar: off, listening, working

// your own mouse and keyboard, before the app sees them: the panel's buttons, and hands off while a stroke is being drawn. true = dealt with
static bool appRealInput(int kind, int a, int x, int y) {
    const int ux = toUI(x), uy = toUI(y); const bool busy = g_ar.job && (!g_aiPaused || g_ar.holding), on = aiPanelOn();
    if (kind == RI_MOVE || kind == RI_DOWN || kind == RI_UP) { g_aiPm.x = ux; g_aiPm.y = uy; }
    if (kind == RI_MOVE && g_aiPm.down) { if (g_aiPm.drag) { g_aiPX += ux - g_aiPm.dx; g_aiPY += uy - g_aiPm.dy; g_aiPm.dx = ux; g_aiPm.dy = uy; } return true; }
    if (kind == RI_DOWN && on && aiPanel().has(ux, uy)) { g_aiPm.down = true; g_aiPm.dx = ux; g_aiPm.dy = uy; g_aiPm.drag = uy < aiPanel().y0 + 24 && !aiPBtn(0).has(ux, uy) && !aiPBtn(1).has(ux, uy); return true; }
    if (kind == RI_UP && g_aiPm.down) {
        int hit = -1; for (int i = 0; i < (g_aiSmall ? 2 : 5); i++) if (aiPDown(i)) hit = i; g_aiPm.down = g_aiPm.drag = false; IRect p = aiPanel(); g_aiPX = p.x0 - (LY.view.x1 - AI_PW - 8); g_aiPY = p.y0 - (LY.view.y0 + 8);
        if (hit == 0) g_aiSmall = !g_aiSmall; else if (hit == 1) { g_aiHideUntilNext = true; g_aiHideAt = g_now; } else if (hit == 2 && !g_aiBlocked) g_aiPaused = !g_aiPaused; else if (hit == 3) { if (g_aiBlocked) g_aiBlocked = false; else aiStopNow(); } else if (hit == 4) { g_aiPace = (g_aiPace + 1) % 4; saveConfig(); }
        return true;
    }
    if (!busy) return false;
    if (kind == RI_KEY && a == K_ESC) aiStopNow(); else if (kind == RI_DOWN) toast("The AI is working: Pause in its panel gives you the canvas, Esc stops it", 3);
    return true;
}

// ---------------------------------------------------------------- on / off, and the AI window ----------------------------------------------------------------
static std::string aiInfoFile() { return platConfigDir() + platPathSep() + "ai.txt"; }
static void aiSwitch(bool on, const std::string& file = "") {
    aiToolDefs();   // filled in here, before the network threads read it
    if (on && g_aiSrv.ls == AI_NOSOCK) { if (g_aiKey.size() < 16) g_aiKey = aiRandomKey(); aiNetStart(g_aiPort, g_aiKey, file.empty() ? aiInfoFile() : file); on = g_aiSrv.ls != AI_NOSOCK; }
    else if (!on) { aiNetStop(); if (g_ar.job) { aiLetGo(); aiFail("The connector was switched off"); aiEndRun(); } g_aiPaused = g_aiBlocked = false; g_aiLastBusy = -100; }
    g_aiOn = on;
}
static std::string aiExePath() {
#ifdef _WIN32
    wchar_t b[MAX_PATH * 2]; GetModuleFileNameW(0, b, MAX_PATH * 2); return narrow(b);
#else
    return "ggpaint";
#endif
}
static std::string aiUrl(const char* path, bool secret) { return fmt("http://127.0.0.1:%d%s?key=", g_aiSrv.port ? g_aiSrv.port : g_aiPort, path) + (secret ? g_aiKey : std::string("(copied with it)")); }
struct AiDialog : Dialog {
    int scroll = 0; std::string note;
    AiDialog() { title = "AI connector"; w = 520; h = 442; }
    IRect cOn() const { return checkRect(bx() + 14, by() + 12, "Let AI programs use GGPaint (only programs on this PC)"); }
    IRect row(int i) const { return mkRect(bx() + 14, by() + 70 + i * 44, w - 28, 21); }
    IRect copy(int i) const { IRect r = row(i); return mkRect(r.x1 - 60, r.y0 - 1, 60, 23); }
    IRect pace(int i) const { return checkRect(bx() + 110 + i * 90, by() + 206, AI_PACES[i]); }
    IRect log() const { return mkRect(bx() + 14, by() + 246, w - 28, 10 * 12 + 6); }
    IRect bKey() const { return mkRect(bx() + 14, by() + h - 24 - 33, 120, 23); }
    IRect bClose() const { return mkRect(bx() + w - 89, by() + h - 24 - 33, 75, 23); }
    std::string text(int i, bool secret) const {
        if (i == 0) return secret ? JV::obj().set("mcpServers", JV::obj().set("ggpaint", JV::obj().set("command", aiExePath()).set("args", JV::arr().push("--mcp")))).dump() : "\"command\": \"" + fileName(aiExePath()) + "\", \"args\": [\"--mcp\"]";
        return aiUrl(i == 1 ? "/mcp" : "/tools", secret);
    }
    void drawBody() override {
        drawCheck(cOn().x0, cOn().y0, "Let AI programs use GGPaint (only programs on this PC)", g_aiOn);
        drawText(bx() + 33, by() + 32, fitText(!g_aiSrv.err.empty() ? g_aiSrv.err : g_aiOn ? fmt("On, port %d. You watch every step and can stop it any time with Esc.", g_aiSrv.port) : "Off: nothing can connect.", w - 50), g_aiSrv.err.empty() ? C_TEXT : HEX(0xC00000));
        static const char* L[3] = { "Desktop programs (Claude Desktop, Cursor...): paste into their MCP settings file", "Programs that take an MCP address", "Local models and scripts: list of tools, and /api/ for calling them" };
        for (int i = 0; i < 3; i++) { IRect r = row(i); drawText(r.x0, r.y0 - 13, L[i], C_TEXT); IRect b = mkRect(r.x0, r.y0, r.w() - 66, 21); fillRect(b.x0, b.y0, b.w(), b.h(), C_WHITE); bevelSunken(b.x0, b.y0, b.w(), b.h()); drawText(b.x0 + 5, b.y0 + 6, fitText(text(i, false), b.w() - 10), g_aiOn || i == 0 ? C_TEXT : C_GRAYTEXT); drawButton(copy(i), "Copy"); }
        drawText(bx() + 14, by() + 208, "Speed it draws at:", C_TEXT); for (int i = 0; i < 4; i++) drawCheck(pace(i).x0, pace(i).y0, AI_PACES[i], g_aiPace == i);
        drawText(bx() + 14, by() + 232, "Everything it did:", C_TEXT); aiLogRows(log(), 10, scroll); if (g_aiLog.empty()) drawText(log().x0 + 8, log().y0 + 8, "Nothing yet.", C_GRAYTEXT);
        drawButton(bKey(), "New key"); drawText(bKey().x1 + 10, bKey().y0 + 7, fitText(note, 250), C_TEXT); drawButton(bClose(), "Close", true, true);
    }
    void mouseUp(int x, int y, int b) override {
        if (b) return;
        if (clickedIn(cOn(), x, y)) { aiSwitch(!g_aiOn); g_aiSession = false; saveConfig(); note.clear(); }
        for (int i = 0; i < 3; i++) if (clickedIn(copy(i), x, y)) note = platClipboardSetText(text(i, true)) ? (i ? "Copied, with the key in it." : "Copied.") : "The clipboard is busy, try again.";
        for (int i = 0; i < 4; i++) if (clickedIn(pace(i), x, y)) { g_aiPace = i; saveConfig(); }
        if (clickedIn(bKey(), x, y)) { bool on = g_aiOn; if (on) aiSwitch(false); g_aiKey = aiRandomKey(); if (on) aiSwitch(true); saveConfig(); note = "Old addresses don't work any more."; }
        if (clickedIn(bClose(), x, y)) cancel();
    }
    void wheel(float d) override { scroll = tclamp(scroll + (int)(d * 3), 0, tmax(0, (int)g_aiLog.size() - 10)); }
    void key(int k, int) override { if (k == K_ESC || k == K_ENTER) cancel(); }
};
static void aiOpenDialog() { pushDialog(new AiDialog()); }
