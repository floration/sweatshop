// aitool.h - what a tool for AI programs is, how its arguments are read, and the moves all of them are made of: glide there, press, drag,
// scroll. Every one is made in small steps with a picture in between, so whoever sits at the screen can follow. Shared by both modes.
#pragma once
#include "json.h"
#include "drive.h"
#include <cstdarg>
#include <algorithm>
#include <functional>

enum { AI_READ = 1, AI_KILL = 2, AI_PIC = 4, AI_LIVE = 8, AI_PAINT = 16, AI_SCULPT = 32, AI_ALONE = 64 }; // READ changes nothing, KILL can destroy work, PIC is only a picture, LIVE also works during a long job, PAINT and SCULPT need that mode, ALONE is not for batch
struct AiTool { const char *name, *title, *about, *props, *need; int flags; Js(*fn)(const Js&); };
struct AiErr { std::string s; };
[[noreturn]] static void aiFail(const char* f, ...) { char b[1600]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); throw AiErr{ b }; }

// ---- reading arguments ----
static std::string aiLow(std::string s) { for (char& c : s) if (c >= 'A' && c <= 'Z') c += 32; return s; }
static double r3(double v) { v = floor(v * 1000 + .5) / 1000; return v == 0 ? 0 : v; }
static bool aiNum(const Js& j, double& v) { if (j.is(Js::NUM)) { v = j.n; return true; } if (!j.is(Js::STR) || j.s.empty()) return false; char* e; v = strtod(j.s.c_str(), &e); return !*e && fabs(v) < 1e300; }   // small models like to put numbers into quotes
static double argD(const Js& a, const char* k, double d, double lo = -1e6, double hi = 1e6) { const Js& j = a.at(k); if (j.is(Js::NUL)) return d; double v; if (!aiNum(j, v)) aiFail("\"%s\" has to be a number", k); if (v < lo || v > hi) aiFail("\"%s\" has to be between %g and %g", k, lo, hi); return v; }
static bool argB(const Js& a, const char* k, bool d) { const Js& j = a.at(k); if (j.is(Js::NUL)) return d; if (j.is(Js::BOOL)) return j.b; if (j.is(Js::STR) && (j.s == "true" || j.s == "false")) return j.s == "true"; if (j.is(Js::NUM)) return j.n != 0; aiFail("\"%s\" has to be true or false", k); }
static std::string argS(const Js& a, const char* k, const std::string& d = "") { const Js& j = a.at(k); if (j.is(Js::NUL)) return d; if (!j.is(Js::STR)) aiFail("\"%s\" has to be text", k); return j.s; }
static std::vector<double> aiList(const Js& j, const char* k, size_t lo, size_t hi) { std::vector<double> v; if (j.is(Js::ARR)) for (auto& q : j.a) { double d; if (!aiNum(q, d) || fabs(d) > 1e6) aiFail("\"%s\" has to be a list of numbers", k); v.push_back(d); } if (v.size() < lo || v.size() > hi) { if (lo == hi) aiFail("\"%s\" has to be a list of %d numbers", k, (int)lo); aiFail("\"%s\" has to be a list of %d to %d numbers", k, (int)lo, (int)hi); } return v; }
static const Js& needList(const Js& a, const char* k, size_t most) { const Js& j = a.at(k); if (!j.is(Js::ARR) || j.a.empty()) aiFail("\"%s\" has to be a list with at least one item", k); if (j.size() > most) aiFail("\"%s\" has %d items, at most %d fit into one call", k, (int)j.size(), (int)most); return j; }
// The number of a name in a list: exactly, else the only one that has it in it
static int aiPick(const std::string& s, const std::vector<std::string>& v, const char* what) {
    const std::string q = aiLow(s); int part = -1, n = 0; for (size_t i = 0; i < v.size(); i++) { const std::string k = aiLow(v[i]); if (k == q) return (int)i; if (!q.empty() && k.find(q) != std::string::npos) { part = (int)i; n++; } } if (n == 1) return part;
    std::string l; for (auto& x : v) if (n < 2 || aiLow(x).find(q) != std::string::npos) l += (l.empty() ? "" : ", ") + x; aiFail(n > 1 ? "Which %s do you mean with \"%s\": %s" : "There is no %s \"%s\". There is: %s", what, s.c_str(), l.c_str()); }
template <class F> static std::vector<std::string> aiNames(int n, F f) { std::vector<std::string> v; for (int i = 0; i < n; i++) v.push_back(f(i)); return v; }
static Js aiJs(const std::vector<std::string>& v) { Js l = jArr(); for (auto& s : v) l.add(s); return l; }
// "#c8a070" or [200, 160, 112], as on a screen. 0 to 1.
static void aiColor(const Js& j, const char* k, float o[3]) { if (j.is(Js::STR)) { unsigned r, g, b; const char* p = j.s.c_str(); if (*p == '#') p++; if (strlen(p) == 6 && sscanf(p, "%2x%2x%2x", &r, &g, &b) == 3) { o[0] = r / 255.0f; o[1] = g / 255.0f; o[2] = b / 255.0f; return; } } if (j.is(Js::ARR) && j.size() == 3) { const std::vector<double> v = aiList(j, k, 3, 3); bool ok = true; for (int i = 0; i < 3; i++) { ok = ok && v[i] >= 0 && v[i] <= 255; o[i] = (float)(v[i] / 255); } if (ok) return; } aiFail("\"%s\" has to be a color like \"#c8a070\", or [red, green, blue] from 0 to 255", k); }

// ---- time ----
static double aiReal() { static LARGE_INTEGER f; LARGE_INTEGER q; if (!f.QuadPart) QueryPerformanceFrequency(&f); QueryPerformanceCounter(&q); return (double)q.QuadPart / f.QuadPart; }
// How fast a job of that many steps goes. In natural speed too nothing takes much longer than 20 seconds.
static void aiPace(double steps) { const float s = (float)(steps / 60); drive::rate = drive::speed == 0 ? std::max(1.0f, s / 20) : drive::speed == 1 ? std::max(4.0f, s / 5) : 1000.0f; }
// The program goes on for n steps of 1/60 s. need: the interface has to be built in every one of them, because something was clicked
static void aiTurn(int n = 1, bool need = false) {
    using namespace drive; for (int i = 0; i < n; i++) {
        if (stop) aiFail("Stopped by the user"); while (paused && !stop) { hands[mode].turn(0, true); Sleep(12); } if (stop) aiFail("Stopped by the user"); t += 1 / 60.0; double r = aiReal(); const bool show = need || r - shown > (speed == 2 ? .045 : .0155); seen = r; hands[mode].turn(1 / 60.0f, show); if (show) shown = aiReal();
        due += 1 / 60.0 / rate; r = aiReal(); if (due < r - .1) due = r; while (due > r + .001 && !stop) { Sleep((DWORD)std::min(12.0, std::max(1.0, (due - r) * 1000 - 1))); r = aiReal(); } } }
// The font has only the letters of ASCII
static std::string aiPlain(const std::string& s) {
    std::string r; for (size_t i = 0; i < s.size();) { const size_t n = utf8At(s, i); if (n < 2) { const char c = s[i++]; if (c == '*' && i < s.size() && s[i] == '*') { i++; continue; } if (c == '`' || (c < 32 && c != '\n' && c != '\t')) continue; r += c == '\t' ? ' ' : c; continue; } const std::string c = s.substr(i, n); i += n; static const std::pair<const char*, const char*> T[] = { { "\xE2\x80\x99", "'" }, { "\xE2\x80\x98", "'" }, { "\xE2\x80\x9C", "\"" }, { "\xE2\x80\x9D", "\"" }, { "\xE2\x80\x93", "-" }, { "\xE2\x80\x94", " - " }, { "\xE2\x80\x91", "-" }, { "\xE2\x80\xA6", "..." }, { "\xE2\x80\xA2", "-" }, { "\xE2\x86\x92", "->" }, { "\xC3\x97", "x" }, { "\xC2\xB0", " degrees" }, { "\xC2\xA0", " " }, { "\xC3\xA4", "ae" }, { "\xC3\xB6", "oe" }, { "\xC3\xBC", "ue" }, { "\xC3\x84", "Ae" }, { "\xC3\x96", "Oe" }, { "\xC3\x9C", "Ue" }, { "\xC3\x9F", "ss" }, { "\xC3\xA9", "e" }, { "\xC3\xA8", "e" }, { "\xC3\xA0", "a" }, { "\xC3\xA7", "c" } }; for (auto& t : T) if (c == t.first) { r += t.second; break; } } return r; }
static void aiStep(const char* f, ...) { char b[300]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); std::string s = aiPlain(b); for (char& c : s) if (c == '\n') c = ' '; drive::step = s; drive::seen = aiReal(); drive::note(0, s); }

// ---- the pointer ----
static void aiGlide(float x, float y, int n = 0) {
    using namespace drive; if (gx < 0) { gx = x + 60; gy = y + 90; } const float x0 = gx, y0 = gy, d = sqrtf((x - x0) * (x - x0) + (y - y0) * (y - y0)); if (n <= 0) n = std::min(22, 4 + (int)(sqrtf(d) * .7f)); if (speed == 2) n = std::max(1, n / 5);
    for (int i = 1; i <= n; i++) { const float f = (float)i / n, e = f * f * (3 - 2 * f); gx = i == n ? x : x0 + (x - x0) * e; gy = i == n ? y : y0 + (y - y0) * e; hands[mode].move(gx, gy); aiTurn(1, down || i == n); } }
// Lets go again, whatever happens
struct AiGrip { int b, m; AiGrip(int b_) : b(b_), m(drive::mode) { drive::hands[m].press(drive::gx, drive::gy, b); drive::down = true; } void let() { if (!drive::down) return; drive::down = false; if (m == drive::mode) drive::hands[m].release(b); } ~AiGrip() { let(); } };
static void aiRefused() { if (drive::refuse.empty()) return; const std::string s = drive::refuse; drive::refuse.clear(); throw AiErr{ s }; }

// ---- controls ----
static void aiRead() { using namespace drive; wid.clear(); alias.clear(); panel.clear(); group.clear(); drive::top = 0; drive::bottom = 1e9f; drive::unit = 0; drive::lo = 0; hi = curve = 1; rec = true; hands[mode].read(); rec = false; }
static Js aiWid(const drive::Wid& w, bool tips) {
    static const char* KN[4] = { "button", "checkbox", "slider", "area" }; Js j = jObj(); j.set("name", w.name).set("panel", w.panel).set("kind", KN[w.kind == 'b' ? 0 : w.kind == 'c' ? 1 : w.kind == 's' ? 2 : 3]); if (!w.value.empty()) j.set("shows", w.value); if (w.kind == 's') j.set("value", r3(w.lo + (w.hi - w.lo) * powf(w.f, w.curve))).set("min", r3(w.lo)).set("max", r3(w.hi)); if (w.kind == 'c' || w.on) j.set("on", w.on); if (tips && !w.tip.empty()) j.set("about", w.tip); return j; }
static bool aiHas(const drive::Wid& w, const std::string& pan) { return pan.empty() || aiLow(w.panel).find(aiLow(pan)) != std::string::npos; }
// By name, in a panel if one is given. fuzzy: a part of the name will do when it is the only one
static drive::Wid aiFind(const std::string& name, const std::string& pan = "", int nth = 0, char kind = 0, bool must = true) {
    using namespace drive; aiRead(); const std::string q = aiLow(name); std::vector<const Wid*> same, part; for (auto& w : wid) { if (!aiHas(w, pan) || (kind && w.kind != kind)) continue; const std::string n = aiLow(w.name); if (n == q) same.push_back(&w); else if (n.find(q) != std::string::npos) part.push_back(&w); } auto& v = same.empty() ? part : same;
    if (nth > 0) { if (nth <= (int)v.size()) return *v[nth - 1]; } else if (v.size() == 1) return *v[0]; if (!must) { Wid none; none.kind = 0; return none; }
    if (v.empty()) { std::string l; int k = 0; for (auto& w : wid) if (aiHas(w, pan) && k++ < 60) l += (l.empty() ? "" : ", ") + w.name; aiFail("There is no control \"%s\"%s%s right now. There is: %s", name.c_str(), pan.empty() ? "" : " in ", pan.c_str(), l.empty() ? "nothing" : l.c_str()); }
    std::string l; for (size_t i = 0; i < v.size() && i < 12; i++) l += (l.empty() ? "" : "; ") + v[i]->name + " in " + v[i]->panel; aiFail("%d controls match \"%s\"%s, give the panel or nth: %s", (int)v.size(), name.c_str(), nth > 0 ? ", but not that many" : "", l.c_str()); }
// Scrolls its panel until it can be seen
static drive::Wid aiShow(drive::Wid w) {
    using namespace drive; if (w.unit <= 0) return w; const std::string name = w.name, pan = w.panel; const char kind = w.kind; int nth = 0; for (auto& q : wid) { if (q.name == name && q.panel == pan && q.kind == kind) nth++; if (q.x == w.x && q.y == w.y && q.name == name) break; }
    for (int i = 0; i < 240; i++) { const float a = w.top + 12 - w.y, b = w.y + w.h - (w.bottom - 12); if (a <= 0 && b <= 0) break; if (!i) aiGlide(w.x + w.w / 2, (w.top + w.bottom) / 2); const float px = a > 0 ? std::min(a, w.unit * .7f) : -std::min(b, w.unit * .7f), was = w.y; hands[mode].wheel(gx, gy, px / w.unit); aiTurn(1, true); aiRead(); int k = 0; bool got = false; for (auto& q : wid) if (q.name == name && q.panel == pan && q.kind == kind && ++k == nth) { w = q; got = true; break; } if (!got || w.y == was) break; } return w; }
static void aiClick(float x, float y, int button = 0, int hold = 3) { aiGlide(x, y); { AiGrip g(button); aiTurn(hold, true); } aiTurn(2, true); aiRefused(); }
static void aiPress(const drive::Wid& w0, int button = 0) { const drive::Wid w = aiShow(w0); aiClick(w.x + w.w / 2, w.kind == 's' ? w.ky : w.y + w.h / 2, button); }
static void aiPress(const std::string& name, const std::string& pan) { aiPress(aiFind(name, pan)); }
// Drags the knob of a slider, or clicks a check box until it is right. What stands there afterwards
static drive::Wid aiSet(drive::Wid w, double v) {
    const std::string name = w.name, pan = w.panel; const char kind = w.kind; int nth = 0; for (auto& q : drive::wid) { if (q.name == name && q.panel == pan && q.kind == kind) nth++; if (q.x == w.x && q.y == w.y && q.name == name) break; } const auto again = [&]() { aiRead(); int k = 0; for (auto& q : drive::wid) if (q.name == name && q.panel == pan && q.kind == kind && ++k == nth) return q; return w; };
    if (kind == 'c') { if (w.on != (v != 0)) aiPress(w); return again(); } if (kind != 's') aiFail("\"%s\" is no slider and no check box. Use press_control", name.c_str()); const double lo = std::min(w.lo, w.hi), hi = std::max(w.lo, w.hi), e = (hi - lo) * 1e-4; if (v < lo - e || v > hi + e) aiFail("\"%s\" goes from %g to %g", name.c_str(), r3(lo), r3(hi));
    w = aiShow(w); const float f = (float)pow(std::min(1.0, std::max(0.0, (v - w.lo) / (w.hi - w.lo))), 1.0 / w.curve), x = w.x0 + w.len * f; aiGlide(w.x0 + w.len * w.f, w.ky); { AiGrip g(0); aiTurn(1, true); aiGlide(x, w.ky, std::min(26, 5 + (int)(fabsf(x - drive::gx) / 9))); aiTurn(1, true); } aiTurn(2, true); aiRefused(); return again(); }
static drive::Wid aiSet(const std::string& name, const std::string& pan, double v) { const drive::Wid w = aiFind(name, pan); if (w.kind == 's' && fabs(w.lo + (w.hi - w.lo) * powf(w.f, w.curve) - v) < (w.hi - w.lo) * 2e-4) return w; return aiSet(w, v); }

// ---- the path of a stroke: straight from point to point, or a curve through all of them. d: numbers to a point, the last ones go along ----
struct AiPath {
    std::vector<std::vector<double>> p; std::vector<double> at; double all = 0;
    void done(bool curve, int dims) { // dims: how many of the numbers are a place
        if (curve && p.size() > 2) { std::vector<std::vector<double>> q; const int n = (int)p.size(); for (int i = 0; i + 1 < n; i++) { auto& a = p[std::max(0, i - 1)]; auto& b = p[i]; auto& c = p[i + 1]; auto& d = p[std::min(n - 1, i + 2)]; const int N = 10; for (int k = 0; k < N; k++) { const double t = (double)k / N; std::vector<double> o; for (size_t j = 0; j < b.size(); j++) { const double v = .5 * (2 * b[j] + (c[j] - a[j]) * t + (2 * a[j] - 5 * b[j] + 4 * c[j] - d[j]) * t * t + (3 * b[j] - a[j] - 3 * c[j] + d[j]) * t * t * t); o.push_back(v); } q.push_back(o); } } q.push_back(p.back()); p = q; }
        at.assign(1, 0); for (size_t i = 1; i < p.size(); i++) { double s = 0; for (int j = 0; j < dims; j++) s += (p[i][j] - p[i - 1][j]) * (p[i][j] - p[i - 1][j]); at.push_back(at.back() + sqrt(s)); } all = at.back(); }
    std::vector<double> where(double s) const { size_t i = std::upper_bound(at.begin(), at.end(), s) - at.begin(); if (i >= p.size()) return p.back(); if (!i) return p[0]; const double d = at[i] - at[i - 1], f = d > 0 ? (s - at[i - 1]) / d : 0; std::vector<double> o; for (size_t j = 0; j < p[i].size(); j++) o.push_back(p[i - 1][j] + (p[i][j] - p[i - 1][j]) * f); return o; }
};
