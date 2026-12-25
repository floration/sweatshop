// skydef.h - what a sky shader says, kept as it is read: the box far away, how high the clouds are, and every layer with its movements
#pragma once
#include "formats.h"

struct SkyTc { int op = 0; float v[6] = {}; };   // 0 scroll, 1 scale, 2 rotate, 3 transform, 4 stretch, 5 turbulence. A wave is: function, base, amplitude, phase, frequency
struct SkyStage { std::vector<std::string> pics; float fps = 0; int src = 1, dst = 0; std::vector<SkyTc> tc; float col[3] = { 1, 1, 1 }, alpha = 1; bool wave = false, skip = false, native = false; SkyTc cw; std::string cube; };   // src, dst: how it goes over what is there, numbered like VkBlendFactor. native: six pictures as in a cube map
static int skyFactor(std::string s) { s = lower(s); while (!s.empty() && s.back() == ',') s.pop_back(); static const char* const N[] = { "gl_zero", "gl_one", "gl_src_color", "gl_one_minus_src_color", "gl_dst_color", "gl_one_minus_dst_color", "gl_src_alpha", "gl_one_minus_src_alpha", "gl_dst_alpha", "gl_one_minus_dst_alpha" }; for (int i = 0; i < 10; i++) if (s == N[i]) return i; return 1; }
static int skyFunc(const std::string& s) { static const char* const N[] = { "sin", "square", "triangle", "sawtooth", "inversesawtooth", "noise" }; for (int i = 0; i < 6; i++) if (s == N[i]) return i; return 0; }
static float skyWave(const float* w, double t) { double p = w[3] + t * w[4]; p -= floor(p); const int f = (int)w[0]; double v = f == 1 ? (p < .5 ? 1 : -1) : f == 2 ? (p < .25 ? p * 4 : p < .75 ? 2 - p * 4 : p * 4 - 4) : f == 3 ? p : f == 4 ? 1 - p : sin(p * 2 * DPI); return (float)(w[1] + w[2] * v); }
static void skyWord(SkyStage& s, const std::vector<std::string>& w) {   // one line of a stage
    const std::string k = lower(w[0]), a = w.size() > 1 ? lower(w[1]) : ""; auto nums = [&](size_t from, float* o, int n) { int c = 0; for (size_t i = from; i < w.size() && c < n; i++) { std::string q; for (char ch : w[i]) if (ch != '(' && ch != ')' && ch != ',') q += ch; if (!q.empty()) o[c++] = (float)atof(q.c_str()); } return c; };
    auto pic = [&](const std::string& f) { std::string l = lower(f); if (l == "$whiteimage" || l == "*white" || l == "_white") s.pics.push_back("*white"); else if (l[0] == '$' || l[0] == '*') s.skip = true; else s.pics.push_back(slashes(f)); };
    if (k == "map" || k == "clampmap") { if (!a.empty()) pic(w[1]); }
    else if (k == "animmap" || k == "animclampmap") { if (!a.empty()) s.fps = (float)atof(a.c_str()); for (size_t i = 2; i < w.size(); i++) if (!w[i].empty()) pic(w[i]); }
    else if (k == "videomap") s.skip = true;
    else if (k == "cameracubemap" && !a.empty()) s.cube = slashes(w[1]);
    else if (k == "cubemap" && !a.empty()) { s.cube = slashes(w[1]); s.native = true; }
    else if (k == "blendfunc" || k == "blend") { if (a == "add") s.src = s.dst = 1; else if (a == "filter" || a == "modulate") { s.src = 4; s.dst = 0; } else if (a == "blend") { s.src = 6; s.dst = 7; } else if (a.compare(0, 3, "gl_") == 0 && w.size() > 2) { s.src = skyFactor(a); s.dst = skyFactor(w[2]); } }
    else if (k == "rgbgen" && a == "const") nums(2, s.col, 3);
    else if (k == "rgbgen" && a == "wave" && w.size() > 2) { s.wave = true; s.cw.v[0] = (float)skyFunc(lower(w[2])); nums(3, s.cw.v + 1, 4); }
    else if (k == "alphagen" && a == "const") nums(2, &s.alpha, 1);
    else if (k == "tcmod" && w.size() > 2) {
        static const char* const N[] = { "scroll", "scale", "rotate", "transform", "stretch", "turb" }; SkyTc t; t.op = -1; for (int i = 0; i < 6; i++) if (a == N[i]) t.op = i; if (t.op < 0) return;
        if (t.op < 4) nums(2, t.v, 6); else { const bool named = isalpha((u8)w[2][0]) != 0; if (named) t.v[0] = (float)skyFunc(lower(w[2])); if (nums(named ? 3 : 2, t.v + 1, 4) < 4) return; } s.tc.push_back(t);
    }
}
