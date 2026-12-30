// marks.h - what is on the screen, written down while it is being drawn: every control with its name, its value and its place, and every
// line of text. The AI connector (mcp.h) reads this instead of guessing from a picture. Nothing is kept unless g_marking is on.
#pragma once
#include <string>
#include <vector>

enum { MK_BUTTON, MK_CHOICE, MK_STEPPER, MK_LIST, MK_SLIDER, MK_FIELD, MK_TILE, MK_OPTION, MK_SPOT, NMK };   // a button, one of several choices, a value between two arrows, the same with a list to pick from, a slider, a box to type in, a small picture to click, a row of an open list, a place in the scene
static const char* MK_NAME[NMK] = { "button", "choice", "stepper", "list", "slider", "text box", "tile", "option", "spot" };
struct Mark { int kind; std::string label, value, in; float x, y, w, h; bool on, lit; float v = 0, lo = 0, hi = 0; std::vector<std::string> opts; };   // in: what it belongs to, when its name alone does not say. on: it can be used now. lit: it is the one chosen
struct Said { float x, y; std::string t; };
static float g_markK = 1;   // from virtual pixels to the ones the AI counts in, which are those of the pictures it gets
static bool g_marking, g_markMute; static std::string g_markIn; static std::vector<Mark> g_marks; static std::vector<Said> g_said;
static Mark* mark(int kind, const char* label, float x, float y, float w, float h, bool on = true, bool lit = false, const char* value = "") {
    if (!g_marking || g_markMute) return nullptr; Mark m; m.kind = kind; m.label = label ? label : ""; m.value = value ? value : ""; m.in = g_markIn; m.x = x; m.y = y; m.w = w; m.h = h; m.on = on; m.lit = lit; g_marks.push_back(m); return &g_marks.back();
}
static void saidText(float x, float y, const char* t) { if (g_marking && t && t[0] && g_said.size() < 900) g_said.push_back({ x, y, t }); }
struct Muted { bool was = g_markMute; Muted() { g_markMute = true; } ~Muted() { g_markMute = was; } };   // the parts of a control are not controls of their own
struct MarkIn { std::string was = g_markIn; MarkIn(const char* t) { g_markIn = t ? t : ""; } ~MarkIn() { g_markIn = was; } };
