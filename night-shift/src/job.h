// job.h - what every job has in common. The desk, saving, sound, undo and menus only know this; they never ask what kind of puzzle is running.
// To add a job: write its rules (x_sim.h), its Job (job_x.h), and give it a line in makeJob (desk.h).
#pragma once
#include "ui.h"
#include "audio.h"
#include <map>
#include <memory>

// ---- puzzles are text, see puzzles.h
struct Puzzle { std::string name, who, ask, done, oh; std::vector<std::string> map, beams, rules, needs; int job = 0, night = 0; bool rule(const char* r) const { for (const std::string& s : rules) if (s == r) return true; return false; } };
static const char* const JOBNAME[4] = { "warehouse", "gas", "cable", "elevator" };
static const char* const JOBTITLE[4] = { "Warehouse", "Gas company", "Cable crew", "Brandt Elevators" };
static std::vector<std::string> words(const std::string& s) { std::vector<std::string> o; std::string w; for (char c : s + " ") if (c == ' ') { if (!w.empty()) o.push_back(w); w.clear(); } else w += c; return o; }
static bool readPuzzle(const char* t, Puzzle& p) {
    p = Puzzle(); std::vector<std::string> l; std::string s; for (; *t; t++) if (*t == '\n') { l.push_back(s); s.clear(); } else if (*t != '\r') s += *t; if (!s.empty()) l.push_back(s); bool map = false;
    for (const std::string& q : l) { if (map) { if (!q.compare(0, 5, "beam ")) p.beams.push_back(q.substr(5)); else if (!q.empty()) p.map.push_back(q); continue; } if (q.empty()) continue; if (p.name.empty()) { p.name = q; continue; } size_t k = q.find(' '); std::string key = q.substr(0, k), v = k == std::string::npos ? "" : q.substr(k + 1); if (key == "map") map = true; else if (key == "night") p.night = atoi(v.c_str()); else if (key == "who") p.who = v; else if (key == "ask") p.ask = v; else if (key == "done") p.done = v; else if (key == "oh") p.oh = v; else if (key == "rules") p.rules = words(v); else if (key == "needs") p.needs = words(v); else if (key == "beam") p.beams.push_back(v); else return false; }
    p.job = -1; for (int i = 0; i < 4; i++) if (p.name.compare(0, strlen(JOBNAME[i]), JOBNAME[i]) == 0) p.job = i; return p.job >= 0 && p.night > 0 && !p.map.empty() && !p.oh.empty() && !p.ask.empty() && !p.done.empty() && !p.who.empty();
}

// ---- what a job may use of the world around it
struct Lamp { vec3 p; float reach; vec3 c; };
struct World {
    FrameIn* fi = 0; UI* ui = 0; Input* in = 0; Audio* a = 0; Rng rn; double time = 0; float dt = 0; std::vector<Lamp> lamps; M44 vp; vec3 eye = { 0, 100, 0 }, mouse = { 0, 0, 0 }; bool pointing = false;   // mouse: where it points on the ground
    void play(int id, float g = .5f, float rate = 1) { if (a) a->play(id, g, rate); }
    bool project(vec3 p, float& x, float& y) const { const float* m = vp.m; float cx = m[0] * p.x + m[4] * p.y + m[8] * p.z + m[12], cy = m[1] * p.x + m[5] * p.y + m[9] * p.z + m[13], cw = m[3] * p.x + m[7] * p.y + m[11] * p.z + m[15]; if (cw < .05f) return false; x = (cx / cw * .5f + .5f) * fi->W; y = (cy / cw * .5f + .5f) * 720; return true; }
    void lamp(vec3 p, float reach, vec3 c) { lamps.push_back({ p, reach, c }); }
    void put(int m, const M34& t, u32 c = ~0u, int kind = 0, float x = 1, float seed = 0) { fi->put(m, t, c, kind, x, false, seed); }
    void digit(vec3 p, int n, float h, u32 c) { if (!ui || !ui->fo || n < 0 || n > 9) return; const Font::G& g = ui->fo->g[0]['0' - 32 + n]; h *= g.h / (11 * 8.32f); put(M_MARK, mT(p.x, p.y, p.z + h * 11 / g.h) * mS(h * g.w / g.h, 1, h), c, KDIGIT, (float)n); }   // a number lying flat, printed on a thing. h: how high
    void puff(vec3 p, float s, u32 c) { put(M_MARK, mT(p.x, p.y, p.z) * mRX(.55f) * mS(s), c, KPOOL, 1); }
};
struct Job {
    const Puzzle* pz = 0; vec3 org = { 0, 0, 0 }; float size = 1; int moves = 0; virtual ~Job() {}
    virtual bool load(const Puzzle& p) = 0; virtual void extent(float& w, float& d) const = 0;   // size on the ground, in world units
    virtual void place(vec3 c) = 0;                          // c: the middle of the block it lies in
    virtual void input(World& w) = 0; virtual void tick(World& w) = 0; virtual void draw(World& w, float in, bool active, float lit) = 0;   // in: 0 seen from the desk .. 1 working on it
    virtual void undo() = 0; virtual bool canUndo() const = 0; virtual void restart() = 0; virtual bool solved() const = 0; virtual bool settled() const { return true; }
    virtual std::string pack() const = 0; virtual void unpack(const std::string& s) = 0; virtual void finish() = 0;   // finish: put the known answer on the board
    virtual std::string prove() = 0;                         // solves it and checks every claim made about it. Empty if all is well
    virtual bool playThrough(World& w) = 0;                  // solves it with a real mouse
    vec3 spot(float x, float y, float h = 0) const { return V(org.x + x * size, org.y + h * size, org.z + y * size); }
    void mouseAt(World& w, float& x, float& y) const { x = (w.mouse.x - org.x) / size; y = (w.mouse.z - org.z) / size; }
    // for the tests: one frame with the mouse somewhere on the board
    void frame(World& w, float x, float y, int left, int right = 0) { w.pointing = true; w.mouse = spot(x, y); Input& i = *w.in; i.lh = left == 1 && !i.ld; i.rh = right == 1 && !i.rd; i.ld = left > 0; i.rd = right > 0; w.dt = 1 / 60.f; input(w); tick(w); memset(i.hit, 0, sizeof i.hit); i.lh = i.rh = false; }
};
