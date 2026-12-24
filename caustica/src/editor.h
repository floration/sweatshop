// editor.h - the bench editor. Studio is the Game plus: benches as text (one line per part), a folder of hand-made
// benches, the editor itself (palette on the left, properties on the right, handles on the bench, undo) and test play.
// The light is traced live while editing, so an eye always shows what it would see at the start.
#pragma once
#include "game.h"
#include <set>

// ---------------------------------------------------------------- benches as text
static const int KIND_N = 16, MAX_PARTS = 250;
static const char* KIND_TAG[KIND_N] = { "lamp", "eye", "lens", "prism", "block", "ball", "arc", "tank", "ice", "candle", "gate", "fiber", "crystal", "rope", "sand", "mirage" };
struct FldF { const char* k; float Obj::* p; };
struct FldI { const char* k; int Obj::* p; };
static const FldF FLD_F[] = { { "ang", &Obj::ang }, { "a", &Obj::a }, { "b", &Obj::b }, { "c", &Obj::c }, { "bright", &Obj::bright }, { "spread", &Obj::spread }, { "lam", &Obj::lam }, { "thr", &Obj::thr },
    { "thrhi", &Obj::thrHi }, { "pr", &Obj::pr }, { "lo", &Obj::lo }, { "hi", &Obj::hi }, { "level", &Obj::level }, { "lmin", &Obj::lmin }, { "lmax", &Obj::lmax }, { "wind", &Obj::wind }, { "melt", &Obj::melt },
    { "rate", &Obj::meltRate }, { "water", &Obj::waterPerMelt }, { "emit", &Obj::emitLam }, { "absorb", &Obj::absorbBelow }, { "fall", &Obj::fallTo }, { "flip", &Obj::flipAng }, { "base", &Obj::baseAng },
    { "sweep", &Obj::sweepAmp }, { "per", &Obj::sweepPer }, { "amin", &Obj::amin }, { "amax", &Obj::amax } };
static const FldI FLD_I[] = { { "mat", &Obj::mat }, { "f", &Obj::flags }, { "type", &Obj::lampType }, { "need", &Obj::need }, { "liquid", &Obj::liquid }, { "link", &Obj::link }, { "hang", &Obj::hang } };

static void putF(std::string& s, const char* k, float v) { char b[64]; snprintf(b, sizeof b, " %s=%.6g", k, v); s += b; }
static std::string partText(const Obj& o) {   // only what differs from a fresh part is written
    static const Obj d; std::string s = KIND_TAG[o.kind]; putF(s, "x", o.pos.x); putF(s, "y", o.pos.y);
    for (auto& f : FLD_F) if (o.*f.p != d.*f.p) putF(s, f.k, o.*f.p);
    for (auto& f : FLD_I) if (o.*f.p != d.*f.p) { char b[48]; snprintf(b, sizeof b, " %s=%d", f.k, o.*f.p); s += b; }
    if (o.flags & F_MOVE) { putF(s, "x0", o.bmin.x); putF(s, "y0", o.bmin.y); putF(s, "x1", o.bmax.x); putF(s, "y1", o.bmax.y); }
    if (o.tint.r != 1 || o.tint.g != 1 || o.tint.b != 1) { putF(s, "tr", o.tint.r); putF(s, "tg", o.tint.g); putF(s, "tb", o.tint.b); }
    if (!o.on) s += " off=1"; if (o.lit && o.kind == K_CANDLE) s += " lit=1";
    if (o.path.size()) { s += " path="; for (size_t i = 0; i < o.path.size(); i++) { char b[64]; snprintf(b, sizeof b, "%s%.6g,%.6g", i ? ";" : "", o.path[i].x, o.path[i].y); s += b; } }
    return s;
}
static std::string partsText(const std::vector<Obj>& v) { std::string s; for (auto& o : v) s += partText(o) + "\n"; return s; }
static float sane(float v, float lo, float hi, float d) { return v == v ? clampf(v, lo, hi) : d; }
// a bench can come from anyone: keep every number in a range the tracer and the drawing can take
static void fixPart(Obj& o, int self, int n) {
    static const Obj d; for (auto& f : FLD_F) if (!(fabsf(o.*f.p) <= 1e9f)) o.*f.p = d.*f.p;
    o.pos.x = sane(o.pos.x, -4, 36, 16); o.pos.y = sane(o.pos.y, -4, 22, 9); o.bmin.x = sane(o.bmin.x, -4, 36, 1); o.bmin.y = sane(o.bmin.y, -4, 22, 1); o.bmax.x = sane(o.bmax.x, o.bmin.x, 36, 31); o.bmax.y = sane(o.bmax.y, o.bmin.y, 22, 16);
    o.a = clampf(o.a, 0.02f, 40); o.b = clampf(o.b, 0.02f, 40); o.pr = clampf(o.pr, 0.1f, 2); o.thr = clampf(o.thr, 0.001f, 100); o.bright = clampf(o.bright, 0, 100); o.spread = clampf(o.spread, 0.01f, 2 * PI);
    o.tint.r = sane(o.tint.r, 0, 1, 1); o.tint.g = sane(o.tint.g, 0, 1, 1); o.tint.b = sane(o.tint.b, 0, 1, 1); if (o.lam) o.lam = clampf(o.lam, 400, 700);
    if (o.mat < 0 || o.mat >= MT_COUNT) o.mat = MT_WALL; if (o.need < 0 || o.need >= NEED_COUNT) o.need = 0; if (o.lampType < 0 || o.lampType > L_LASER) o.lampType = L_BEAM;
    if (o.liquid != MT_OIL && o.liquid != MT_SYRUP) o.liquid = MT_WATER; if (o.kind == K_TANK) { o.mat = o.liquid; o.a = tmax(o.a, 0.5f); }
    o.melt = clampf(o.melt, 0, 1); o.level = clampf(o.level, 0, o.b); o.lmax = clampf(o.lmax, 0, o.b); o.lmin = clampf(o.lmin, 0, o.lmax); o.wind = clampf(o.wind, 0, 4); o.meltRate = clampf(o.meltRate, 0.01f, 5);
    if (o.sweepAmp > 0 && o.sweepPer < 0.5f) o.sweepPer = 6; o.sweepAmp = clampf(o.sweepAmp, 0, PI);
    if (o.kind == K_ARC) { o.a = tmax(o.a, 1.0f); o.b = clampf(o.b, 0.05f, 1.5f); } if (o.kind == K_SAND) o.c = clampf(o.c, 0.2f, 5);
    if (o.link >= n || o.link == self) o.link = -1; if (o.hang >= n || o.hang == self) o.hang = -1;
    if (o.path.size() > 40) o.path.resize(40); for (auto& p : o.path) { p.x = sane(p.x, -40, 40, 0); p.y = sane(p.y, -40, 40, 0); }
    if (o.kind == K_FIBER && o.path.size() < 2) { o.path.clear(); o.path.push_back(P(-2, 0)); o.path.push_back(P(2, 0)); }
}
static bool parseBench(const std::string& t, std::string& name, std::string& hint, bool& proved, std::vector<Obj>& out) {
    size_t at = t.find("CAUSTICA BENCH"); if (at == std::string::npos || t.size() > 200000) return false; out.clear(); name = "UNTITLED"; hint = ""; proved = false;
    at = t.find('\n', at); if (at == std::string::npos) return false;
    while (at < t.size()) {
        size_t e = t.find('\n', ++at); if (e == std::string::npos) e = t.size(); std::string l = t.substr(at, e - at); at = e;
        while (l.size() && (l.back() == '\r' || l.back() == ' ')) l.pop_back(); size_t q = l.find_first_not_of(" \t>"); if (q == std::string::npos) continue; l = l.substr(q);
        if (l[0] == '`') break;
        if (l.compare(0, 5, "name ") == 0 || l.compare(0, 5, "hint ") == 0) for (size_t i = 5; i < l.size(); i++) { if (l[i] >= 'a' && l[i] <= 'z') l[i] -= 32; else if (l[i] < 32) l[i] = ' '; }
        if (l.compare(0, 5, "name ") == 0) { name = l.substr(5, 26); continue; } if (l.compare(0, 5, "hint ") == 0) { hint = l.substr(5, 110); continue; } if (l == "proved 1") { proved = true; continue; } if (l == "hint" || l == "name") continue;
        size_t sp = l.find(' '); std::string tag = l.substr(0, sp); Obj o; o.kind = -1; for (int k = 0; k < KIND_N; k++) if (tag == KIND_TAG[k]) o.kind = k; if (o.kind < 0 || (int)out.size() >= MAX_PARTS) return false;
        while (sp != std::string::npos) {
            size_t b = sp + 1; sp = l.find(' ', b); std::string kv = l.substr(b, sp == std::string::npos ? sp : sp - b); size_t eq = kv.find('='); if (eq == std::string::npos) continue;
            std::string k = kv.substr(0, eq); const char* v = kv.c_str() + eq + 1; float fv = (float)atof(v);
            for (auto& f : FLD_F) if (k == f.k) o.*f.p = fv; for (auto& f : FLD_I) if (k == f.k) o.*f.p = atoi(v);
            if (k == "x") o.pos.x = fv; else if (k == "y") o.pos.y = fv; else if (k == "x0") o.bmin.x = fv; else if (k == "y0") o.bmin.y = fv; else if (k == "x1") o.bmax.x = fv; else if (k == "y1") o.bmax.y = fv;
            else if (k == "tr") o.tint.r = fv; else if (k == "tg") o.tint.g = fv; else if (k == "tb") o.tint.b = fv; else if (k == "off") o.on = false; else if (k == "lit") o.lit = true;
            else if (k == "path") { const char* c = v; while (*c && o.path.size() < 40) { char* n; float px = strtof(c, &n); if (n == c || *n != ',') break; c = n + 1; float py = strtof(c, &n); if (n == c) break; o.path.push_back(P(px, py)); c = *n == ';' ? n + 1 : n; } }
        }
        out.push_back(o);
    }
    for (int i = 0; i < (int)out.size(); i++) fixPart(out[i], i, (int)out.size());
    return true;
}
static bool readAll(const std::string& p, std::string& out) { FILE* f = fopen(p.c_str(), "rb"); if (!f) return false; out.clear(); char b[4096]; size_t n; while ((n = fread(b, 1, sizeof b, f)) > 0 && out.size() < 300000) out.append(b, n); fclose(f); return true; }

static const int EP_N = 26;
static const char* EP[EP_N] = { "LAMP", "LASER", "SPOT", "CANDLE", "EYE", "MIRROR", "CURVE", "HALF-SILVER", "LENS", "SPREADER", "PRISM", "BALL", "BUBBLE", "BLOCK", "FILTER", "FROST", "FIBER", "MIRAGE", "LUMINA", "RUBY",
    "TANK", "ICE", "SAND", "ROPE", "GATE", "WALL" };
static const float LAMS[4] = { 0, 640, 532, 450 }; static const char* LAM_NAME[4] = { "WHITE", "RED", "GREEN", "BLUE" };
static const float FIL_LO[5] = { 600, 495, 400, 515, 400 }, FIL_HI[5] = { 700, 570, 490, 700, 572 }; static const char* FIL_NAME[5] = { "RED", "GREEN", "BLUE", "YELLOW", "CYAN" };

struct Studio : Game {
    struct Entry { std::string file, name; bool proved, solved; };
    struct Hnd { v2 p; int k, i; };
    enum { H_CORNER, H_ENDA, H_ENDB, H_SIZE, H_TOP, H_TURN, H_FLIP, H_AREA, H_POINT, H_FALL, H_LEVEL };
    enum { DO_NONE, DO_TEST, DO_UNDO, DO_REDO, DO_COPY, DO_PASTE, DO_DELETE, DO_MENU };
    std::string benchDir = "benches", file, provedTxt, playTxt, playFile, note, clip; bool fakeClip = false, proved = false;
    std::vector<std::string> hist; int hat = 0; std::vector<Obj> master; std::vector<Entry> list; std::set<std::string> solvedSet; bool stale = true; int scroll = 0;
    int sel = -1, hov = -1, grab = 0, hk = 0, hi = 0, act = -1, wid = 0, typing = 0, linking = 0, placeId = -1, tune = -1, snapI = 2, todo = 0; bool placing = false, carried = false, hot = false; v2 off = { 0, 0 }, opp = { 0, 0 };
    float noteT = 0, sureT = 0, sm = 2, px0 = 0, py = 0, pw = 0; const Input* I = nullptr; std::vector<LV> U2;

    struct Spot { char l[24]; v2 p; }; std::vector<Spot> spots;   // where every control was drawn, so the self-test can click them
    void mark(const char* l, float x, float y) { Spot s; snprintf(s.l, sizeof s.l, "%s", l); s.p = P(x, y); spots.push_back(s); }
    void say(const char* t) { note = t; noteT = 4; }
    void finish() { if (testing) leaveCustom(); if (mode == MODE_EDIT) { if (placing) kill(); typing = 0; commit(); } }   // the window is closing
    // ------------------------------------------------------------ files
    std::string head() const { return "CAUSTICA BENCH 1\nname " + cname + "\nhint " + chint + "\n"; }
    const std::vector<Obj>& parts() const { return testing ? master : w.objs; }
    std::string full() const { return head() + partsText(parts()); }
    std::string fileText() const { return head() + (proved ? "proved 1\n" : "") + partsText(parts()); }
    void saveFile() {
        CreateDirectoryA(benchDir.c_str(), 0);
        if (file.empty()) {
            std::string b; for (char c : cname) { if (c >= 'A' && c <= 'Z') c += 32; if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) b += c; else if (b.size() && b.back() != '-') b += '-'; } while (b.size() && b.back() == '-') b.pop_back(); if (b.empty()) b = "bench"; b = "b-" + b;
            for (int n = 1; n < 10000; n++) { file = b + (n > 1 ? "-" + std::to_string(n) : "") + ".txt"; if (GetFileAttributesA((benchDir + "\\" + file).c_str()) == INVALID_FILE_ATTRIBUTES) break; }
        }
        std::string p = benchDir + "\\" + file, tmp = p + ".tmp", t = fileText(); FILE* f = fopen(tmp.c_str(), "wb"); bool ok = f != nullptr;
        if (f) { ok = fwrite(t.data(), 1, t.size(), f) == t.size(); if (fclose(f)) ok = false; } if (ok) ok = MoveFileExA(tmp.c_str(), p.c_str(), MOVEFILE_REPLACE_EXISTING) != 0;
        if (!ok) say("COULD NOT SAVE THIS BENCH. IS THE FOLDER WRITE-PROTECTED?"); stale = true;
    }
    void scan() {
        stale = false; list.clear(); solvedSet.clear(); std::string t; if (readAll(benchDir + "\\solved.lst", t)) { size_t a = 0; while (a < t.size()) { size_t e = t.find('\n', a); if (e == std::string::npos) e = t.size(); if (e > a) solvedSet.insert(t.substr(a, e - a)); a = e + 1; } }
        WIN32_FIND_DATAA fd; HANDLE h = FindFirstFileA((benchDir + "\\*.txt").c_str(), &fd); if (h == INVALID_HANDLE_VALUE) return;
        do { Entry e; e.file = fd.cFileName; std::string hint; std::vector<Obj> v; if (!readAll(benchDir + "\\" + e.file, t) || !parseBench(t, e.name, hint, e.proved, v)) continue; e.solved = solvedSet.count(e.file) > 0; list.push_back(e); } while (FindNextFileA(h, &fd));
        FindClose(h); std::sort(list.begin(), list.end(), [](const Entry& a, const Entry& b) { return a.name != b.name ? a.name < b.name : a.file < b.file; });
    }
    bool getClip(std::string& t) {
        if (fakeClip) { t = clip; return true; } if (!OpenClipboard(GetActiveWindow())) return false; HANDLE h = GetClipboardData(CF_TEXT); const char* p = h ? (const char*)GlobalLock(h) : nullptr; if (p) { t.assign(p, strnlen(p, GlobalSize(h))); GlobalUnlock(h); } CloseClipboard(); return p != nullptr;
    }
    bool setClip(const std::string& t) {
        if (fakeClip) { clip = t; return true; } HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, t.size() + 1); if (!g) return false; memcpy(GlobalLock(g), t.c_str(), t.size() + 1); GlobalUnlock(g);
        if (!OpenClipboard(GetActiveWindow())) { GlobalFree(g); return false; } EmptyClipboard(); bool ok = SetClipboardData(CF_TEXT, g) != nullptr; CloseClipboard(); if (!ok) GlobalFree(g); return ok;
    }

    // ------------------------------------------------------------ opening, testing, leaving
    void openText(const std::string& t, const std::string& f) {
        std::vector<Obj> v; bool pr; if (!parseBench(t, cname, chint, pr, v)) return; w = World(); w.objs = v; settleParts(); file = f; custom = true; testing = sandbox = solved = false; mode = MODE_EDIT; drips.clear(); winT = 0;
        proved = pr; provedTxt = pr ? partsText(w.objs) : ""; hist.assign(1, full()); hat = 0; sel = hov = hover = drag = act = tune = -1; grab = typing = linking = todo = 0; placing = false; fade = 0; noteT = 0; w.build(); pv.assign(w.probes.size(), C(0, 0, 0));
    }
    void newBench() { openText("CAUSTICA BENCH 1\nname UNTITLED\nhint \nblock x=16 y=17.6 a=32 b=0.8\n", ""); }
    void pasteBench() {
        std::string t, n, h; std::vector<Obj> v; bool pr; if (!getClip(t) || !parseBench(t, n, h, pr, v)) { say("NO BENCH ON THE CLIPBOARD. COPY THE WHOLE TEXT, FROM  CAUSTICA BENCH  DOWN"); return; }
        openText(t, ""); saveFile(); say("PASTED AS A NEW BENCH");
    }
    void playFileNow(const std::string& f) { std::string t; if (!readAll(benchDir + "\\" + f, t)) { stale = true; return; } playTxt = t; playFile = f; testing = sandbox = false; custom = true; reloadCustom(); }
    void reloadCustom() override { bool pr; std::vector<Obj> v; std::string t = testing ? full() : playTxt; std::string n, h; if (!parseBench(t, n, h, pr, v)) return; if (!testing) { cname = n; chint = h; } w = World(); w.objs = v; sandbox = false; custom = true; tune = -1; reset(); }
    void startTest() { commit(); master = w.objs; for (auto& o : master) o.hover = 0; testing = true; reloadCustom(); }
    void leaveCustom() override {
        if (!testing) { toMenu(); stale = true; return; }
        testing = false; w = World(); w.objs = master; settleParts(); mode = MODE_EDIT; solved = false; winT = 0; fade = 0.5f; hover = drag = hov = -1; grab = 0; act = tune = -1; drips.clear(); w.build(); pv.assign(w.probes.size(), C(0, 0, 0)); if (sel >= (int)w.objs.size()) sel = -1;
    }
    void customSolved() override {
        if (testing) { provedTxt = partsText(master); proved = true; saveFile(); return; }
        if (solvedSet.insert(playFile).second) { CreateDirectoryA(benchDir.c_str(), 0); FILE* f = fopen((benchDir + "\\solved.lst").c_str(), "ab"); if (f) { fprintf(f, "%s\n", playFile.c_str()); fclose(f); } } stale = true;
    }
    void editCurrent() override {
        if (custom) { openText(playTxt, playFile); return; }
        std::vector<Obj> v; std::string n = "SANDBOX BENCH", h; if (sandbox) v = w.objs; else { World x; LEVELS[cur].build(x); v = x.objs; n = (std::string(LEVELS[cur].name) + " COPY").substr(0, 26); h = std::string(LEVELS[cur].hint).substr(0, 110); }
        openText("CAUSTICA BENCH 1\nname " + n + "\nhint " + h + "\n" + partsText(v), ""); say("THIS IS A COPY. THE ORIGINAL BENCH STAYS AS IT IS");
    }
    void deleteBench() {   // moved aside rather than erased
        if (file.size()) { std::string d = benchDir + "\\deleted"; CreateDirectoryA(d.c_str(), 0); std::string to = d + "\\" + file; for (int n = 2; n < 1000 && GetFileAttributesA(to.c_str()) != INVALID_FILE_ATTRIBUTES; n++) to = d + "\\" + std::to_string(n) + "-" + file; MoveFileA((benchDir + "\\" + file).c_str(), to.c_str()); }
        file = ""; stale = true; toMenu();
    }

    // ------------------------------------------------------------ undo
    void settleParts() { for (auto& o : w.objs) if (o.sweepAmp > 0 || (o.flags & F_RELAY)) o.baseAng = o.ang; }
    void commit() {   // called whenever the hands are off: a change becomes an undo step and is saved
        settleParts(); std::string t = full(); if (hist.size() && t == hist[hat]) return; hist.resize(hat + 1); hist.push_back(t); if (hist.size() > 300) hist.erase(hist.begin()); hat = (int)hist.size() - 1; proved = provedTxt.size() && provedTxt == partsText(w.objs); saveFile();
    }
    void step(int d) {
        if (hat + d < 0 || hat + d >= (int)hist.size()) return; hat += d; bool pr; std::vector<Obj> v; if (!parseBench(hist[hat], cname, chint, pr, v)) return; w.objs = v; if (sel >= (int)v.size()) sel = -1; hov = hover = -1;
        proved = provedTxt.size() && provedTxt == partsText(w.objs); saveFile(); if (au) au->click(d < 0 ? 900.0f : 1300.0f, 0.06f);
    }

    // ------------------------------------------------------------ parts
    static Obj make(int id) {
        Obj o; bool play = false;
        switch (id) {
        case 0: o = mkLamp(0, 0, 0, L_BEAM, 1.2f, 1.5f); break;
        case 1: o = mkLamp(0, 0, 0, L_LASER, 0, 6, 640); break;
        case 2: o = mkLamp(0, 0, 0, L_CONE, 40, 1.5f); break;
        case 3: o = mkCandle(0, 0, 1.4f, 2.5f); break;
        case 4: o = mkSensor(0, 0, NEED_ANY, 0.4f); break;
        case 5: o = mkRect(0, 0, 2.4f, 0.16f, 45, MT_MIRROR); play = true; break;
        case 6: o = mkArc(0, 0, 0, 8, 0.35f); play = true; break;
        case 7: o = mkRect(0, 0, 2.0f, 0.1f, 45, MT_SPLIT); play = true; break;
        case 8: o = mkLens(0, 0, 0, 3.6f, 0.9f); play = true; break;
        case 9: o = mkLens(0, 0, 0, 3.0f, 0.5f, -1); play = true; break;
        case 10: o = mkPrism(0, 0, 0, 2.6f); play = true; break;
        case 11: o.kind = K_BALL; o.mat = MT_GLASS; o.a = 1; play = true; break;
        case 12: o.kind = K_BALL; o.mat = MT_AIR; o.a = 0.9f; play = true; break;
        case 13: o = mkRect(0, 0, 2.4f, 1.2f, 0, MT_GLASS); play = true; break;
        case 14: o = mkFilter(0, 0, 600, 700); play = true; break;
        case 15: o = mkRect(0, 0, 0.2f, 2.4f, 0, MT_FROST); play = true; break;
        case 16: o.kind = K_FIBER; o.mat = MT_GLASS; o.b = 0.3f; o.path = { P(-4, 1), P(-1.5f, 0.6f), P(1.5f, -0.6f), P(4, -1) }; break;
        case 17: o = mkGrin(0, 0, 0, 6, 2); play = true; break;
        case 18: case 19: o = mkCrystal(0, 0, id == 19); play = true; break;
        case 20: o = mkTank(0, 0, 8, 5, 2.5f, MT_WATER); break;
        case 21: o = mkIce(0, 0, 2.2f, 1.6f, 1.4f); break;
        case 22: o = mkSand(0, 0, 1.1f, 0.8f, 1.0f, 2.0f); break;
        case 23: o = mkRope(0, 0, 2, -1, 12, 0.7f); break;
        case 24: o = mkRect(0, 0, 3, 0.5f, 90, MT_WALL); o.kind = K_SHUTTER; break;
        default: o = mkRect(0, 0, 4, 0.6f, 0, MT_WALL); break;
        }
        if (play) allowMove(o, true); if (play && o.kind != K_BALL && o.kind != K_FLUOR) o.flags |= F_ROT; return o;
    }
    static bool floorPart(const Obj& o) { return o.kind == K_TANK || o.kind == K_CANDLE || o.kind == K_SAND; }
    static bool turnable(const Obj& o) { return o.kind == K_LAMP || o.kind == K_LENS || o.kind == K_PRISM || o.kind == K_RECT || o.kind == K_ARC || o.kind == K_GRIN || o.kind == K_SHUTTER; }
    static bool thin(const Obj& o) { return o.kind == K_RECT && tmin(o.a, o.b) <= 0.3f; }
    static void allowMove(Obj& o, bool on) {
        if (!on) { o.flags &= ~F_MOVE; return; } o.flags |= F_MOVE; if (floorPart(o)) { float h = o.kind == K_TANK ? o.a * 0.5f : 1; o.bmin = P(tmin(h, o.pos.x), o.pos.y); o.bmax = P(tmax(32 - h, o.pos.x), o.pos.y); } else { o.bmin = P(1, 1); o.bmax = P(31, 16.4f); }
    }
    static void moveTo(Obj& o, v2 p) {   // a rail follows its part; a wide area stays where it was put
        v2 d = p - o.pos; bool rx = o.bmin.x == o.bmax.x, ry = o.bmin.y == o.bmax.y; o.pos = p; if ((o.flags & F_MOVE) && ry) { o.bmin.y += d.y; o.bmax.y += d.y; } if ((o.flags & F_MOVE) && rx) { o.bmin.x += d.x; o.bmax.x += d.x; }
    }
    static float extent(const Obj& o) {
        switch (o.kind) { case K_LENS: return o.a * 0.5f; case K_ARC: return 1.2f; case K_LAMP: return 0.6f; case K_PRISM: return o.a * 0.6f; case K_BALL: case K_FLUOR: return o.a; case K_SENSOR: return o.pr; default: return tmin(tmax(o.a, o.b) * 0.5f, 3.0f); }
    }
    const char* kindName(const Obj& o) const {
        switch (o.kind) { case K_LAMP: return o.lampType == L_LASER ? "LASER" : (o.lampType == L_CONE ? "SPOT" : "LAMP"); case K_SENSOR: return "EYE"; case K_TANK: return "TANK"; case K_ICE: return "ICE"; case K_CANDLE: return "CANDLE"; case K_SHUTTER: return "GATE"; case K_ROPE: return "ROPE"; case K_SAND: return "SAND"; case K_FIBER: return "GLASS FIBER"; }
        return partName(o);
    }
    static float seen(const Obj& o) { return (o.meas.r + o.meas.g + o.meas.b) / 3; }
    static void askFor(Obj& o, float lux) {   // an eye that opens at a comfortable share of the light it sees now
        if (o.kind != K_SENSOR) { o.thr = clampf(lux * 0.6f, 0.02f, 50); return; } if (o.flags & F_DARK) { o.thr = 0.15f; return; }
        bool g = (o.flags & F_GENTLE) != 0; o.thr = clampf(lux * (g ? 0.7f : 0.5f), 0.01f, 50); o.thrHi = g ? tmax(lux * 1.4f, o.thr * 1.5f) : 1e9f;
    }
    float sn(float v) const { static const float g[4] = { 0, 0.1f, 0.25f, 0.5f }; float s = g[snapI]; return s <= 0 || I->shift ? v : floorf(v / s + 0.5f) * s; }
    v2 sn(v2 p) const { return P(sn(p.x), sn(p.y)); }
    float snA(float a) const { return snapI && !I->shift ? floorf(a / (5 * DEG) + 0.5f) * 5 * DEG : a; }

    void handles(std::vector<Hnd>& h) const {
        h.clear(); if (sel < 0 || placing) return; const Obj& o = w.objs[sel]; auto add = [&](v2 p, int k, int i) { Hnd x = { p, k, i }; h.push_back(x); };
        if (thin(o)) { if (o.a >= o.b) { add(xf(o, P(-o.a * 0.5f, 0)), H_ENDA, 0); add(xf(o, P(o.a * 0.5f, 0)), H_ENDA, 1); } else { add(xf(o, P(0, -o.b * 0.5f)), H_ENDB, 0); add(xf(o, P(0, o.b * 0.5f)), H_ENDB, 1); } }
        else if (o.kind == K_RECT || o.kind == K_SHUTTER || o.kind == K_GRIN) for (int i = 0; i < 4; i++) add(xf(o, P((i & 1 ? 0.5f : -0.5f) * o.a, (i & 2 ? 0.5f : -0.5f) * o.b)), H_CORNER, i);
        if (o.kind == K_LENS) for (int i = 0; i < 2; i++) add(xf(o, P(0, (i ? 0.5f : -0.5f) * o.a)), H_SIZE, i);
        if (o.kind == K_TANK || o.kind == K_ICE) for (int i = 0; i < 2; i++) add(o.pos + P((i ? 0.5f : -0.5f) * o.a, -o.b), H_TOP, i);
        if (o.kind == K_TANK) add(o.pos + P(-o.a * 0.5f, -o.level), H_LEVEL, 0);
        if (o.kind == K_FIBER) for (int i = 0; i < (int)o.path.size(); i++) add(xf(o, o.path[i]), H_POINT, i);
        if (o.kind == K_ROPE && o.hang >= 0) add(P(w.objs[o.hang].pos.x, o.fallTo), H_FALL, 0);
        if (turnable(o)) add(o.pos + dirOf(o.ang) * (extent(o) + 1.1f), H_TURN, 0);
        if ((o.flags & F_RELAY) && o.kind != K_SHUTTER) add(o.pos + dirOf(o.flipAng) * (extent(o) + 1.8f), H_FLIP, 0);
        if (o.flags & F_MOVE) { add(o.bmin, H_AREA, 0); add(o.bmax, H_AREA, 1); }
    }
    void startHandle(const Hnd& x) {
        Obj& o = w.objs[sel]; hk = x.k; hi = x.i; grab = 3; if (hk == H_CORNER) opp = xf(o, P((hi & 1 ? -0.5f : 0.5f) * o.a, (hi & 2 ? -0.5f : 0.5f) * o.b));
        if (hk == H_ENDA) opp = xf(o, P((hi ? -0.5f : 0.5f) * o.a, 0)); if (hk == H_ENDB) opp = xf(o, P(0, (hi ? -0.5f : 0.5f) * o.b)); if (hk == H_TOP) opp = o.pos + P((hi ? -0.5f : 0.5f) * o.a, 0);
    }
    void dragHandle(v2 m) {
        Obj& o = w.objs[sel]; v2 q = sn(m);
        switch (hk) {
        case H_CORNER: { float sx = hi & 1 ? 1.0f : -1.0f, sy = hi & 2 ? 1.0f : -1.0f; v2 l = rotv(q - opp, -o.ang); o.a = clampf(l.x * sx, 0.31f, 34); o.b = clampf(l.y * sy, 0.31f, 34); o.pos = opp + rotv(P(sx * o.a * 0.5f, sy * o.b * 0.5f), o.ang); break; }
        case H_ENDA: { v2 d = hi ? q - opp : opp - q; if (len(d) < 0.4f) break; o.a = len(d); o.ang = atan2f(d.y, d.x); o.pos = (q + opp) * 0.5f; break; }
        case H_ENDB: { v2 d = hi ? q - opp : opp - q; if (len(d) < 0.4f) break; o.b = len(d); o.ang = wrapAngle(atan2f(d.y, d.x) - PI / 2); o.pos = (q + opp) * 0.5f; break; }
        case H_SIZE: o.a = clampf(floorf(fabsf(rotv(m - o.pos, -o.ang).y) * 20 + 0.5f) * 0.1f, 0.8f, 14); break;
        case H_TOP: { float s = hi ? 1.0f : -1.0f; o.a = clampf((q.x - opp.x) * s, 0.6f, 32); o.b = clampf(o.pos.y - q.y, 0.4f, 18); o.pos.x = opp.x + s * o.a * 0.5f; tankFix(o); break; }
        case H_LEVEL: o.level = clampf(o.pos.y - q.y, 0, o.b - 0.1f); break;
        case H_TURN: o.ang = wrapAngle(snA(atan2f(m.y - o.pos.y, m.x - o.pos.x))); break;
        case H_FLIP: o.flipAng = wrapAngle(snA(atan2f(m.y - o.pos.y, m.x - o.pos.x))); break;
        case H_AREA: { q.x = clampf(q.x, 0, 32); q.y = clampf(q.y, 0, 18); if (hi) { o.bmax = P(tmax(q.x, o.bmin.x), tmax(q.y, o.bmin.y)); if (o.bmax.x - o.bmin.x < 0.4f) o.bmax.x = o.bmin.x; if (o.bmax.y - o.bmin.y < 0.4f) o.bmax.y = o.bmin.y; }
            else { o.bmin = P(tmin(q.x, o.bmax.x), tmin(q.y, o.bmax.y)); if (o.bmax.x - o.bmin.x < 0.4f) o.bmin.x = o.bmax.x; if (o.bmax.y - o.bmin.y < 0.4f) o.bmin.y = o.bmax.y; } break; }
        case H_POINT: if (hi < (int)o.path.size()) o.path[hi] = rotv(q - o.pos, -o.ang); break;
        case H_FALL: if (o.hang >= 0) o.fallTo = clampf(q.y, w.objs[o.hang].pos.y, 18); break;
        }
    }
    static void tankFix(Obj& o) { if (o.kind != K_TANK) return; o.level = clampf(o.level, 0, o.b - 0.1f); o.lmax = clampf(o.lmax, 0.1f, o.b - 0.1f); o.lmin = clampf(o.lmin, 0, o.lmax); }

    // ------------------------------------------------------------ widgets (drawn into U2, on top of the bench)
    bool over(float x, float y, float ww, float h) { bool r = I->mx >= x && I->mx < x + ww && I->my >= y && I->my < y + h; if (r) hot = true; return r && act < 0 && !grab && !placing; }
    bool btn(float x, float y, float ww, float h, const char* l, bool on = false, bool can = true) {
        mark(l, x + ww * 0.5f, y + h * 0.5f); bool hv = over(x, y, ww, h) && can; quad(U2, x, y, x + ww, y + h, on ? C(0.16f, 0.27f, 0.4f) : (hv ? C(0.12f, 0.2f, 0.3f) : C(0.035f, 0.045f, 0.065f)), 0.95f); line(U2, P(x, y + h), P(x + ww, y + h), sm * 0.5f, C(0.4f, 0.65f, 1), hv || on ? 1 : 0.35f);
        text(U2, x + ww * 0.5f, y + (h - 7 * sm) * 0.5f, sm, l, C(0.88f, 0.94f, 1), can ? 1 : 0.3f, 1); bool hit = hv && I->lp; if (hit && au) au->click(1500, 0.06f); return hit;
    }
    float rowH() const { return 12 * sm; }
    void rowBack(bool hv) { quad(U2, px0, py, px0 + pw, py + rowH() - sm, hv ? C(0.09f, 0.14f, 0.21f) : C(0.035f, 0.045f, 0.065f), 0.95f); }
    void rowText(const char* l, const char* v, c3 vc = C(0.88f, 0.94f, 1)) { mark(l, px0 + pw * 0.5f, py + rowH() * 0.4f); text(U2, px0 + 3 * sm, py + 2 * sm, sm, l, C(0.6f, 0.7f, 0.8f), 1); if (v) text(U2, px0 + pw - 3 * sm, py + 2 * sm, sm, v, vc, 1, 2); py += rowH(); }
    bool rowF(const char* l, float& v, float lo, float hi_, float st, const char* fmt, float mul = 1, bool fineLow = false) {   // slider: drag it, or use the wheel for exact steps
        int id = wid++; bool hv = over(px0, py, pw, rowH()), ch = false; float d = v * mul; if (hv && I->lp) act = id;
        if (act == id) { if (!I->lmb) act = -1; else { float t = clampf((I->mx - px0 - 3 * sm) / (pw - 6 * sm), 0, 1); if (fineLow) t *= t; d = floorf((lo + (hi_ - lo) * t) / st + 0.5f) * st; ch = true; } }
        else if (hv && I->wheel != 0) { float s = st * (I->shift ? 5 : 1); d = floorf(d / st + 0.5f) * st + (I->wheel > 0 ? s : -s); ch = true; }
        if (ch) { d = clampf(d, lo, hi_); v = d / mul; } float t = clampf((d - lo) / (hi_ - lo), 0, 1); if (fineLow) t = sqrtf(t); rowBack(hv || act == id); quad(U2, px0, py, px0 + pw * t, py + rowH() - sm, C(0.16f, 0.3f, 0.46f), 0.55f); char b[32]; snprintf(b, sizeof b, fmt, d); rowText(l, b); return ch;
    }
    int rowE(const char* l, int cur_, int n, const char* const* names) {   // click for the next choice, right-click for the one before
        wid++; bool hv = over(px0, py, pw, rowH()); rowBack(hv); int r = cur_; if (hv && I->lp) r = (cur_ + 1) % n; if (hv && I->rp) r = (cur_ + n - 1) % n; if (r != cur_ && au) au->click(1800, 0.06f); char b[40]; snprintf(b, sizeof b, "< %s >", names[r]); rowText(l, b); return r;
    }
    bool rowT(const char* l, bool v) { wid++; bool hv = over(px0, py, pw, rowH()); rowBack(hv); if (hv && I->lp) { v = !v; if (au) au->click(v ? 1800.0f : 1200.0f, 0.06f); } rowText(l, v ? "YES" : "NO", v ? C(0.5f, 1.0f, 0.65f) : C(0.5f, 0.55f, 0.62f)); return v; }
    void rowFlag(const char* l, Obj& o, int bit, bool inv = false) { bool v = ((o.flags & bit) != 0) != inv, n = rowT(l, v); if (n != v) o.flags ^= bit; }
    bool rowB(const char* l, bool on = false) { wid++; bool r = btn(px0, py, pw, rowH() - sm, l, on); py += rowH(); return r; }
    void rowI(const char* l, c3 c = C(0.6f, 0.7f, 0.8f)) { text(U2, px0 + 3 * sm, py + 2 * sm, sm, l, c, 1); py += rowH() - sm; }

    void linkRow(const char* l, int cur_, int which) { char b[64]; if (linking == which) snprintf(b, sizeof b, "NOW CLICK ONE"); else if (cur_ >= 0) snprintf(b, sizeof b, "%s %d", w.objs[cur_].kind == K_SENSOR ? "EYE" : kindName(w.objs[cur_]), cur_ + 1); else snprintf(b, sizeof b, "PICK...");
        wid++; bool hv = over(px0, py, pw, rowH()); rowBack(hv || linking == which); if (hv && I->lp) linking = linking == which ? 0 : which; rowText(l, b, linking == which ? C(1, 0.85f, 0.4f) : C(0.88f, 0.94f, 1)); }
    void setLink(int k) {
        Obj& o = w.objs[sel]; int which = linking; linking = 0;
        if (which == 1) { int need = o.kind == K_ICE ? K_TANK : K_SENSOR; if (k >= 0 && w.objs[k].kind != need) { say(need == K_TANK ? "ICE CAN ONLY DRIP INTO A TANK" : "ONLY AN EYE CAN DO THAT"); return; } o.link = k;
            if (o.kind != K_SHUTTER && o.kind != K_ICE) { if (k < 0) o.flags &= ~F_RELAY; else { if (!(o.flags & F_RELAY)) { o.flipAng = wrapAngle(o.ang + 45 * DEG); o.sweepAmp = 0; } o.flags = (o.flags | F_RELAY) & ~(F_MOVE | F_ROT); } } }
        else { if (k >= 0 && (k == sel || w.objs[k].kind == K_ROPE)) { say("A ROPE CANNOT HOLD THAT"); return; } o.hang = k; if (k >= 0) { Obj& h = w.objs[k]; o.pos.x = h.pos.x; if (o.pos.y > h.pos.y - 0.5f) o.pos.y = tmax(0.0f, h.pos.y - 3); o.a = clampf(h.pos.y - o.pos.y - (floorPart(h) ? 1.0f : 0.3f), 0.5f, 12); o.fallTo = clampf(h.pos.y + 6, h.pos.y, 17.2f); } }
        if (au) au->bell(k >= 0 ? 784.0f : 392.0f, 0.1f);
    }

    void partPanel() {
        Obj& o = w.objs[sel]; char b[64]; text(U2, px0 + 3 * sm, py, sm, kindName(o), C(0.55f, 0.8f, 1), 1); snprintf(b, sizeof b, "%d", sel + 1); text(U2, px0 + pw - 3 * sm, py, sm, b, C(0.4f, 0.5f, 0.6f), 1, 2); py += 11 * sm;
        v2 p = o.pos; if (rowF("X", p.x, 0, 32, 0.05f, "%.2f")) moveTo(o, p); if (rowF("Y", p.y, 0, 18, 0.05f, "%.2f")) moveTo(o, p);
        if (turnable(o)) rowF("ANGLE", o.ang, -180, 180, 1, "%.0f", 1 / DEG);
        bool heat = false;
        switch (o.kind) {
        case K_LAMP: {
            static const char* T[3] = { "LAMP", "SPOT", "LASER" }; int t = rowE("KIND", o.lampType, 3, T); if (t != o.lampType) { o.lampType = t; if (t == L_BEAM && o.a < 0.2f) o.a = 1.2f; if (t == L_LASER) { o.a = 0.14f; o.bright = tmax(o.bright, 4.0f); } else o.bright = tmin(o.bright, 3.0f); if (t == L_CONE) o.spread = clampf(o.spread, 5 * DEG, 180 * DEG); }
            int c = 0; for (int i = 1; i < 4; i++) if (o.lam > 0 && fabsf(o.lam - LAMS[i]) < fabsf(o.lam - LAMS[c ? c : 1]) + 0.01f) c = i; int n = rowE("COLOR", c, 4, LAM_NAME); if (n != c) o.lam = LAMS[n];
            if (o.lampType == L_BEAM) rowF("WIDTH", o.a, 0.2f, 20, 0.1f, "%.1f", 1, true); if (o.lampType == L_CONE) rowF("SPREAD", o.spread, 2, 360, 1, "%.0f", 1 / DEG); rowF("BRIGHTNESS", o.bright, 0.1f, 20, 0.1f, "%.1f", 1, true);
            o.on = rowT("ON AT THE START", o.on); rowFlag("CLICK TO SWITCH", o, F_TOGGLE); break; }
        case K_SENSOR: {
            static const char* T[5] = { "NORMAL", "MUST STAY DARK", "WANTS DANCING", "GENTLE", "STAYS OPEN" }; static const int F[5] = { 0, F_DARK, F_SHIMMER, F_GENTLE, F_LATCH }; int t = 0; for (int i = 1; i < 5; i++) if (o.flags & F[i]) t = i;
            int n = rowE("", t, 5, T); if (n != t) { o.flags = (o.flags & ~(F_DARK | F_SHIMMER | F_GENTLE | F_LATCH)) | F[n]; if (n == 1) o.thr = 0.15f; if (n == 3) o.thrHi = o.thr * 2; else o.thrHi = 1e9f; }
            if (n != 1) o.need = rowE("COLOR", o.need, NEED_COUNT, needName); rowF(n == 1 ? "WAKES AT" : "NEEDS", o.thr, 0.01f, 10, 0.01f, "%.2f", 1, true); if (n == 3) { rowF("AT MOST", o.thrHi, 0.02f, 20, 0.01f, "%.2f", 1, true); o.thrHi = tmax(o.thrHi, o.thr * 1.1f); }
            snprintf(b, sizeof b, "%.2f", seen(o)); rowBack(false); rowText("SEES NOW", b, C(1, 0.9f, 0.6f)); if (n != 1 && rowB("ASK FOR HALF OF THAT")) askFor(o, seen(o)); rowF("SIZE", o.pr, 0.2f, 1, 0.05f, "%.2f"); rowFlag("NEEDED TO WIN", o, F_NOGOAL, true); break; }
        case K_LENS: { static const char* T[2] = { "GATHERS", "SPREADS" }; rowF("SIZE", o.a, 0.8f, 14, 0.1f, "%.1f"); rowF("CURVE", o.b, 0.2f, 3, 0.05f, "%.2f"); int c = o.c > 0 ? 0 : 1, n = rowE("SHAPE", c, 2, T); if (n != c) o.c = n ? -1.0f : 1.0f; bool air = o.mat == MT_AIR; o.mat = rowT("MADE OF AIR", air) ? MT_AIR : MT_GLASS; break; }
        case K_PRISM: rowF("SIZE", o.a, 0.8f, 8, 0.1f, "%.1f"); break;
        case K_BALL: { rowF("SIZE", o.a, 0.2f, 5, 0.05f, "%.2f"); bool air = o.mat == MT_AIR; o.mat = rowT("MADE OF AIR", air) ? MT_AIR : MT_GLASS; break; }
        case K_FLUOR: { rowF("SIZE", o.a, 0.3f, 3, 0.05f, "%.2f"); static const char* T[2] = { "LUMINA", "RUBY" }; int c = o.emitLam > 600, n = rowE("KIND", c, 2, T); if (n != c) { o.emitLam = n ? 640.0f : 530.0f; o.absorbBelow = n ? 580.0f : 490.0f; } break; }
        case K_ARC: rowF("RADIUS", o.a, 2, 30, 0.25f, "%.2f"); rowF("ARC", o.b, 5, 80, 1, "%.0f", 1 / DEG); break;
        case K_GRIN: rowF("WIDTH", o.a, 0.5f, 20, 0.1f, "%.1f"); rowF("HEIGHT", o.b, 0.5f, 10, 0.1f, "%.1f"); break;
        case K_RECT:
            if (o.mat == MT_FILTER) { int c = 0; for (int i = 0; i < 5; i++) if (fabsf(o.lo - FIL_LO[i]) + fabsf(o.hi - FIL_HI[i]) < fabsf(o.lo - FIL_LO[c]) + fabsf(o.hi - FIL_HI[c])) c = i; int n = rowE("COLOR", c, 5, FIL_NAME); if (n != c) { o.lo = FIL_LO[n]; o.hi = FIL_HI[n]; } }
            if (thin(o)) { float& L = o.a >= o.b ? o.a : o.b; rowF("LENGTH", L, 0.4f, 14, 0.1f, "%.1f"); } else { rowF("WIDTH", o.a, 0.35f, 32, 0.1f, "%.1f"); rowF("HEIGHT", o.b, 0.35f, 18, 0.1f, "%.1f"); }
            if (o.mat == MT_MIRROR) { linkRow("SWITCHED BY", o.link, 1); if (o.flags & F_RELAY) rowF("TURNS TO", o.flipAng, -180, 180, 1, "%.0f", 1 / DEG); } break;
        case K_FIBER: rowF("THICKNESS", o.b, 0.15f, 1, 0.05f, "%.2f"); if (rowB("ADD A POINT") && o.path.size() < 40) { v2 q = o.path.back(); o.path.push_back(q + norm(q - o.path[o.path.size() - 2]) * 2.0f); } if (rowB("REMOVE THE LAST POINT") && o.path.size() > 2) o.path.pop_back(); break;
        case K_TANK: {
            static const char* T[3] = { "WATER", "OIL", "SYRUP" }; static const int M[3] = { MT_WATER, MT_OIL, MT_SYRUP }; int c = o.liquid == MT_OIL ? 1 : (o.liquid == MT_SYRUP ? 2 : 0), n = rowE("LIQUID", c, 3, T); o.liquid = o.mat = M[n];
            rowF("WIDTH", o.a, 0.6f, 32, 0.1f, "%.1f"); rowF("HEIGHT", o.b, 0.4f, 18, 0.1f, "%.1f"); rowF("FILLED TO", o.level, 0, o.b - 0.1f, 0.1f, "%.1f"); rowF("WIND", o.wind, 0, 2, 0.05f, "%.2f"); rowI("THE PLAYER MAY"); rowFlag("  SET THE LEVEL", o, F_LEVEL);
            if (o.flags & F_LEVEL) { rowF("  FROM", o.lmin, 0, o.b - 0.1f, 0.1f, "%.1f"); rowF("  UP TO", o.lmax, 0, o.b - 0.1f, 0.1f, "%.1f"); } rowFlag("  CHANGE LIQUID", o, F_SWAP); rowFlag("  STIR IT", o, F_STIR); tankFix(o); break; }
        case K_ICE: rowF("WIDTH", o.a, 0.6f, 8, 0.1f, "%.1f"); rowF("HEIGHT", o.b, 0.4f, 6, 0.1f, "%.1f"); linkRow("DRIPS INTO", o.link, 1); rowF("ADDS WATER", o.waterPerMelt, 0, 12, 0.1f, "%.1f"); heat = true; break;
        case K_CANDLE: rowF("HEIGHT", o.a, 0.4f, 6, 0.1f, "%.1f"); o.lit = rowT("LIT AT THE START", o.lit); heat = !o.lit; break;
        case K_SAND: rowF("WIDTH", o.a, 0.5f, 3, 0.1f, "%.1f"); rowF("HEIGHT", o.b, 0.3f, 2, 0.1f, "%.1f"); rowF("BALL SIZE", o.c, 0.4f, 3, 0.05f, "%.2f"); heat = true; break;
        case K_ROPE: rowF("LENGTH", o.a, 0.5f, 12, 0.1f, "%.1f"); linkRow("HOLDS", o.hang, 2); if (o.hang >= 0) rowF("DROPS IT TO Y", o.fallTo, 0, 18, 0.1f, "%.1f"); heat = true; break;
        case K_SHUTTER: { rowF("LENGTH", o.a, 0.4f, 18, 0.1f, "%.1f"); rowF("THICKNESS", o.b, 0.31f, 3, 0.05f, "%.2f"); linkRow("OPENED BY", o.link, 1); bool r = (o.flags & F_RELAY) != 0; if (rowT("CLOSES IN DARK", r) != r) o.flags ^= F_RELAY; break; }
        }
        if (heat) { rowF("HEAT NEEDED", o.thr, 0.05f, 10, 0.05f, "%.2f", 1, true); snprintf(b, sizeof b, "%.2f", o.lux); rowBack(false); rowText("GETS NOW", b, C(1, 0.9f, 0.6f)); if (rowB("ASK FOR 60% OF THAT")) askFor(o, o.lux); }
        if ((o.kind == K_LAMP || (o.kind == K_RECT && o.mat == MT_MIRROR && !(o.flags & F_RELAY)))) { rowF("SWINGS BY", o.sweepAmp, 0, 90, 1, "%.0f", 1 / DEG); if (o.sweepAmp > 0) { if (o.sweepPer < 1) o.sweepPer = 6; rowF("SECONDS", o.sweepPer, 1, 30, 0.5f, "%.1f"); } }
        bool relay = (o.flags & F_RELAY) != 0, can = o.kind != K_ICE && o.kind != K_ROPE && o.kind != K_SHUTTER && o.kind != K_FIBER && o.kind != K_SENSOR && !relay;
        if (can) { if (o.kind != K_TANK) rowI("THE PLAYER MAY"); bool mvb = (o.flags & F_MOVE) != 0; if (rowT("  MOVE IT", mvb) != mvb) allowMove(o, !mvb); if (turnable(o)) rowFlag("  TURN IT", o, F_ROT); }
        py += 3 * sm; if (rowB("DUPLICATE")) duplicate(); else if (rowB("REMOVE")) kill();
    }
    void duplicate() { if (sel < 0 || (int)w.objs.size() >= MAX_PARTS) return; Obj o = w.objs[sel]; o.hang = -1; v2 q = o.pos + P(1, 1); if (q.x > 31) q.x -= 2; if (q.y > 17) q.y -= 2; moveTo(o, q); w.objs.push_back(o); sel = (int)w.objs.size() - 1; act = -1; linking = 0; }
    void kill() { if (sel < 0) return; removeObj(sel); for (auto& o : w.objs) if (o.link < 0 && o.kind != K_SHUTTER) o.flags &= ~F_RELAY; sel = hov = -1; linking = grab = 0; act = -1; placing = false; }
    void benchPanel() {
        text(U2, px0 + 3 * sm, py, sm, "THIS BENCH", C(0.55f, 0.8f, 1), 1); py += 12 * sm; int lamps = 0, goals = 0, ok = 0, use = 0, loose = 0; for (auto& o : w.objs) {
            if (o.kind == K_LAMP || (o.kind == K_CANDLE && o.lit)) lamps++; if (o.kind == K_SENSOR && !(o.flags & F_NOGOAL)) { goals++; ok += o.ok; } if (o.flags & (F_MOVE | F_ROT | F_LEVEL | F_SWAP | F_STIR | F_TOGGLE)) use++;
            if ((o.kind == K_SHUTTER && o.link < 0) || (o.kind == K_ROPE && o.hang < 0)) loose++; }
        c3 bad = C(1, 0.65f, 0.4f), good = C(0.5f, 1, 0.65f); char b[48]; snprintf(b, sizeof b, "%d PARTS, %d EYES TO OPEN", (int)w.objs.size(), goals); rowI(b);
        if (!lamps) rowI("NO LIGHT YET", bad); if (!goals) rowI("NO EYE TO OPEN YET", bad); if (!use) rowI("NOTHING TO MOVE YET", bad); if (loose) rowI("A GATE OR ROPE HAS NO LINK", bad); if (goals && ok == goals) rowI("ALREADY SOLVED AT START", bad);
        if (proved) rowI("PROVED: YOU SOLVED IT", good); else rowI("NOT SOLVED BY YOU YET", bad); py += 5 * sm;
        static const char* T[] = { "CLICK A PART ON THE LEFT,", "THEN CLICK THE BENCH.", "", "CLICK   SELECT", "DRAG    MOVE", "R-DRAG  TURN, OR WHEEL", "SQUARES RESIZE", "AMBER   PLAYER'S AREA", "SHIFT   NO SNAPPING", "ARROWS  NUDGE", "DEL     REMOVE", "CTRL+D  DUPLICATE", "CTRL+Z  UNDO, +Y REDO", "G       GRID", "TAB     NEXT PART", "SPACE   TEST IT" };
        for (const char* t : T) rowI(t, C(0.45f, 0.55f, 0.65f));
    }
    void field(int id, const char* l, std::string& v, float x, float y, float ww) {
        float h = 11 * sm; mark(l, x + ww * 0.5f, y + h * 0.5f); bool hv = over(x, y, ww, h); quad(U2, x, y, x + ww, y + h, typing == id ? C(0.09f, 0.15f, 0.23f) : (hv ? C(0.07f, 0.1f, 0.15f) : C(0.035f, 0.045f, 0.065f)), 0.95f); if (hv && I->lp) typing = id;
        float lw = textW(l, sm) + 8 * sm; text(U2, x + 3 * sm, y + 2 * sm, sm, l, C(0.6f, 0.7f, 0.8f), 1); std::string t = v; if (typing == id && fmodf(time, 1) < 0.6f) t += "_"; size_t mx = (size_t)tmax(1.0f, (ww - lw - 4 * sm) / (6 * sm)); if (t.size() > mx) t = typing == id ? t.substr(t.size() - mx) : t.substr(0, mx);
        text(U2, x + lw, y + 2 * sm, sm, t.empty() ? "CLICK TO WRITE ONE" : t.c_str(), t.empty() ? C(0.35f, 0.42f, 0.5f) : C(0.92f, 0.96f, 1), 1);
    }

    // ------------------------------------------------------------ one editor frame
    void startPlace(int id) { if ((int)w.objs.size() >= MAX_PARTS) { say("THE BENCH IS FULL"); return; } linking = 0; placeId = id; w.objs.push_back(make(id)); sel = (int)w.objs.size() - 1; placing = true; carried = false; }
    void editFrame(const Input& in, float dt, FrameDesc& fd) {
        I = &in; time += dt; fade = tmin(1.0f, fade + dt * 2.5f); noteT = tmax(0.0f, noteT - dt); sureT = tmax(0.0f, sureT - dt); fd.clear(); U2.clear(); spots.clear(); hot = false; wid = 0; todo = DO_NONE; hoverBtn = -1; drag = -1;
        uiS = tmax(2.0f, floorf(H / 360.0f)); sm = smallS(); padL = 78 * sm; padR = 158 * sm; padT = 19 * sm; padB = 40 * sm; layout(W, H); if (sel >= (int)w.objs.size()) sel = -1;
        bool ty = typing != 0, ctrl = in.key[VK_CONTROL]; v2 m = toW(in.mx, in.my);
        if (ty) { std::string& t = typing == 1 ? cname : chint; size_t cap = typing == 1 ? 26 : 110; for (int i = 0; i < in.nTyped; i++) { char c = in.typed[i]; if (c == 8) { if (t.size()) t.pop_back(); } else if (c == 13 || c == 27 || c == 9) { typing = 0; break; } else if (c >= 32 && c < 127 && t.size() < cap) t += (c >= 'a' && c <= 'z') ? c - 32 : c; } if (in.lp) typing = 0; }
        else if (ctrl) { if (in.kp['Z']) todo = in.shift ? DO_REDO : DO_UNDO; if (in.kp['Y']) todo = DO_REDO; if (in.kp['D']) duplicate(); if (in.kp['C']) todo = DO_COPY; if (in.kp['V']) todo = DO_PASTE; }
        else {
            if (in.kp[VK_ESCAPE]) { if (placing) kill(); else if (linking) linking = 0; else if (sel >= 0) sel = -1; else todo = DO_MENU; }
            if ((in.kp[VK_DELETE] || in.kp['X']) && sel >= 0) kill(); if (in.kp['G']) snapI = (snapI + 1) % 4; if (in.kp[VK_TAB] && w.objs.size() && !placing) { sel = (sel + 1) % (int)w.objs.size(); linking = 0; } if (in.kp[VK_SPACE] || in.kp[VK_F5]) todo = DO_TEST;
            if (sel >= 0) { float st = in.shift ? 0.05f : 0.25f; v2 d = P((in.kp[VK_RIGHT] - in.kp[VK_LEFT]) * st, (in.kp[VK_DOWN] - in.kp[VK_UP]) * st); if (d.x || d.y) moveTo(w.objs[sel], w.objs[sel].pos + d);
                if (turnable(w.objs[sel])) { float sp = (in.shift ? 8.0f : 45.0f) * DEG * dt; if (in.key['Q']) w.objs[sel].ang = wrapAngle(w.objs[sel].ang - sp); if (in.key['E']) w.objs[sel].ang = wrapAngle(w.objs[sel].ang + sp); } }
        }
        // the bar on top
        { float h = 14 * sm, x = W - 3 * sm, y = 2 * sm; char g[16]; static const char* G[4] = { "OFF", "0.1", "0.25", "0.5" }; snprintf(g, sizeof g, "GRID %s", G[snapI]); struct { const char* l; int d; bool can; } B[] = { { "MENU", DO_MENU, true }, { sureT > 0 ? "SURE?" : "DELETE", DO_DELETE, true }, { "PASTE", DO_PASTE, true }, { "COPY", DO_COPY, true }, { g, -1, true }, { "REDO", DO_REDO, hat + 1 < (int)hist.size() }, { "UNDO", DO_UNDO, hat > 0 }, { "TEST", DO_TEST, true } };
          for (auto& k : B) { float ww = textW(k.l, sm) + 10 * sm; x -= ww; if (btn(x, y, ww, h, k.l, k.d == DO_TEST, k.can)) { if (k.d < 0) snapI = (snapI + 1) % 4; else if (k.d == DO_DELETE && sureT <= 0) sureT = 3; else todo = k.d; } x -= 2 * sm; }
          text(U2, 4 * sm, y + 3.5f * sm, sm, "BENCH EDITOR", C(0.55f, 0.8f, 1), 1); }
        // parts
        { float y = padT + 2 * sm, h = tmin(12 * sm, (H - y - 3 * sm) / EP_N), ww = padL - 6 * sm; for (int i = 0; i < EP_N; i++) if (btn(3 * sm, y + i * h, ww, h - tmax(1.0f, sm * 0.5f), EP[i], placing && placeId == i) || (placing && in.lp && in.mx < padL && in.my >= y + i * h && in.my < y + (i + 1) * h)) { if (placing) kill(); startPlace(i); if (au) au->click(1600, 0.08f); } }
        field(1, "NAME", cname, padL, H - padB + 2 * sm, W - padL - padR); field(2, "HINT", chint, padL, H - padB + 14 * sm, W - padL - padR);
        px0 = W - padR + 4 * sm; pw = padR - 8 * sm; py = padT + 4 * sm; if (sel >= 0) partPanel(); else benchPanel(); if (sel < 0) act = -1;
        // the bench itself
        bool inside = m.x >= 0 && m.x <= BW && m.y >= 0 && m.y <= BH && !hot; std::vector<Hnd> hs; int hh = -1;
        if (placing && sel >= 0) {
            Obj& o = w.objs[sel]; o.pos = sn(P(clampf(m.x, 0, 32), clampf(m.y, 0, 18))); if (in.lmb && inside) carried = true;
            if (in.rp) kill(); else if (!in.lmb && carried) { placing = false; if (floorPart(o) && (o.flags & F_MOVE)) allowMove(o, true); if (au) au->click(1100, 0.08f); if (in.shift) startPlace(placeId); }
        } else {
            hov = inside && !grab ? pick(m, true) : -1; handles(hs); if (!grab && !linking) { float bd = 9 * sm * 0.5f + 4; for (int i = 0; i < (int)hs.size(); i++) { float d = len(S(hs[i].p) - P(in.mx, in.my)); if (d < bd && !hot) { bd = d; hh = i; } } }
            if (linking && in.lp && inside) setLink(hov);
            else if (in.lp && hh >= 0) startHandle(hs[hh]);
            else if (in.lp && inside) { if (sel != hov) linking = 0; sel = hov; if (sel >= 0) { grab = 1; off = w.objs[sel].pos - m; opp = m; if (au) au->click(1600, 0.05f); } }
            else if (in.rp && inside && !linking) { sel = hov; if (sel >= 0 && turnable(w.objs[sel])) { grab = 2; rotA0 = w.objs[sel].ang; rotM0 = atan2f(m.y - w.objs[sel].pos.y, m.x - w.objs[sel].pos.x); } }
            if (sel < 0) grab = 0;
            if (grab == 1) { if (!in.lmb) grab = 0; else if (len(m - opp) * ppu > 3 || opp.x < -50) { opp.x = -99; moveTo(w.objs[sel], sn(P(clampf(m.x + off.x, -1, 33), clampf(m.y + off.y, -1, 19)))); } }
            if (grab == 2) { if (!in.rmb) grab = 0; else { Obj& o = w.objs[sel]; o.ang = wrapAngle(snA(rotA0 + wrapAngle(atan2f(m.y - o.pos.y, m.x - o.pos.x) - rotM0))); } }
            if (grab == 3) { if (!in.lmb) grab = 0; else dragHandle(m); }
            if (inside && in.wheel != 0 && sel >= 0 && turnable(w.objs[sel])) w.objs[sel].ang = wrapAngle(w.objs[sel].ang + in.wheel * (in.shift ? 0.5f : 3.0f) * DEG);
        }
        // light: the start of the bench, with nothing melting or burning
        settleParts(); for (auto& o : w.objs) if (o.kind == K_FLUOR) o.glow = damp(o.glow, glowTarget(o.absorbed), 5, dt);
        View v = { ox, oy, ppu, LIGHT_GAIN, true }; fd.time = time; fd.ox = ox; fd.oy = oy; fd.ppu = ppu; fd.boardW = BW; fd.exposure = 1.7f; fd.fade = 0.25f + 0.75f * smooth(0, 1, fade); fd.vignette = 0.3f; fd.tint = C(0.03f, 0.036f, 0.048f); fd.grid = 0.8f;
        w.build(); traceWorld(w, v, &fd.rays, pv); evaluate(w, dt, false); for (auto& o : w.objs) { o.latched = false; o.okT = 0; }
        hover = sel >= 0 ? sel : hov; drawWorld(w, fd, true); overlay(fd.ui, hs, hh); hover = -1;
        { const char* t = noteT > 0 ? note.c_str() : linking ? "CLICK THE PART TO LINK, OR EMPTY SPACE FOR NONE" : placing ? "CLICK TO PLACE IT.  SHIFT-CLICK PLACES SEVERAL.  RIGHT-CLICK CANCELS" : (hh >= 0 ? handleName(hs[hh].k) : "SAVED AS YOU GO.  COPY PUTS THE BENCH ON THE CLIPBOARD AS TEXT");
          text(U2, padL + (W - padL - padR) * 0.5f, H - 11 * sm, sm, t, noteT > 0 || linking ? C(1, 0.85f, 0.45f) : C(0.45f, 0.55f, 0.65f), 1, 1); }
        fd.ui.insert(fd.ui.end(), U2.begin(), U2.end());
        bool turning = !ctrl && (in.key['Q'] || in.key['E']); if (!in.lmb && !in.rmb && !turning && act < 0 && !grab && !placing && !typing) commit();
        switch (todo) {
        case DO_TEST: if (!placing) startTest(); break;
        case DO_UNDO: if (!placing) step(-1); break;
        case DO_REDO: if (!placing) step(1); break;
        case DO_COPY: say(setClip(fileText()) ? "COPIED. PASTE IT ANYWHERE; A FRIEND USES  PASTE  TO PLAY IT" : "THE CLIPBOARD IS BUSY. TRY AGAIN"); break;
        case DO_PASTE: pasteBench(); break;
        case DO_DELETE: deleteBench(); break;
        case DO_MENU: if (placing) kill(); typing = 0; noteT = 0; commit(); toMenu(); stale = true; break;
        }
    }
    static const char* handleName(int k) {
        static const char* T[] = { "DRAG TO RESIZE", "DRAG TO SET LENGTH AND ANGLE", "DRAG TO SET LENGTH AND ANGLE", "DRAG TO RESIZE", "DRAG TO RESIZE", "DRAG TO TURN", "DRAG: WHERE IT TURNS WHEN SWITCHED", "DRAG: HOW FAR THE PLAYER MAY MOVE IT. FLATTEN THE AREA FOR A RAIL", "DRAG TO BEND THE FIBER", "DRAG: WHERE IT LANDS WHEN THE ROPE BURNS", "DRAG TO FILL" }; return T[k];
    }
    void overlay(std::vector<LV>& U, const std::vector<Hnd>& hs, int hh) {
        float px = tmax(1.0f, ppu / 40.0f); c3 am = C(1, 0.75f, 0.3f), bl = C(0.45f, 0.8f, 1); int n = (int)w.objs.size();
        line(U, S(P(0, 0)), S(P(BW, 0)), px, bl, 0.35f); line(U, S(P(BW, 0)), S(P(BW, BH)), px, bl, 0.35f); line(U, S(P(BW, BH)), S(P(0, BH)), px, bl, 0.35f); line(U, S(P(0, BH)), S(P(0, 0)), px, bl, 0.35f);
        for (auto& o : w.objs) { int k = o.kind == K_ICE ? o.link : (o.kind == K_ROPE ? o.hang : -1); if (k >= 0 && k < n) dashed(U, o.pos, w.objs[k].pos, px, C(0.6f, 0.8f, 0.9f), 0.35f, 0.3f); }
        if (linking && sel >= 0) { for (int i = 0; i < n; i++) { bool fit = linking == 2 ? (i != sel && w.objs[i].kind != K_ROPE) : w.objs[i].kind == (w.objs[sel].kind == K_ICE ? K_TANK : K_SENSOR); if (fit) ring(U, S(w.objs[i].pos), (0.9f + 0.08f * sinf(time * 6)) * ppu, 2 * px, am, 0.8f); } dashed(U, w.objs[sel].pos, toW(I->mx, I->my), px, am, 0.7f); }
        if (sel < 0) return; Obj& o = w.objs[sel]; std::vector<std::vector<SV>> sh; if (o.kind != K_LAMP && o.kind != K_SENSOR && w.shape(sel, sh)) for (auto& c : sh) polyLine(U, c, 2.5f * px, bl, 0.8f); else ring(U, S(o.pos), (o.kind == K_SENSOR ? o.pr * 1.6f : 1.0f) * ppu, 2 * px, bl, 0.8f);
        for (auto& h : hs) if (h.k == H_TURN || h.k == H_FLIP) dashed(U, o.pos, h.p, px, h.k == H_FLIP ? C(0.3f, 0.85f, 1) : bl, 0.5f, 0.15f);
        if ((o.flags & F_RELAY) && o.kind == K_RECT) { v2 d = dirOf(o.flipAng) * (o.a * 0.5f); dashed(U, o.pos - d, o.pos + d, 2 * px, C(0.3f, 0.85f, 1), 0.7f, 0.12f); }
        for (int i = 0; i < (int)hs.size(); i++) { v2 c = S(hs[i].p); float r = (i == hh ? 3.4f : 2.4f) * sm; int k = hs[i].k; c3 col = k == H_AREA ? am : (k == H_LEVEL || k == H_FALL ? C(0.5f, 1, 0.7f) : bl);
            if (k == H_TURN || k == H_FLIP) { disc(U, c, r, C(0.02f, 0.03f, 0.05f), 1, 14); ring(U, c, r, 1.5f * px + 1, col, 1); } else { quad(U, c.x - r, c.y - r, c.x + r, c.y + r, C(0.02f, 0.03f, 0.05f), 1); quad(U, c.x - r + sm * 0.6f, c.y - r + sm * 0.6f, c.x + r - sm * 0.6f, c.y + r - sm * 0.6f, col, i == hh ? 1 : 0.75f); } }
    }

    // ------------------------------------------------------------ frames and the menu tab
    void studioFrame(const Input& in, float dt, FrameDesc& fd) {
        I = &in; if (mode == MODE_EDIT) { editFrame(in, dt, fd); return; }
        if (testing && mode == MODE_PLAY && !solved) {   // while testing, eyes can still be placed: often the only way to see where the light ends up
            Input t = in; bool ctrl = in.key[VK_CONTROL]; v2 m = toW(in.mx, in.my); int e = -1; for (int i = 0; i < (int)w.objs.size() && i < (int)master.size(); i++) if (w.objs[i].kind == K_SENSOR && len(w.objs[i].pos - m) < w.objs[i].pr + 0.3f) e = i;
            if (ctrl && in.lp && e >= 0) tune = e; if (tune >= 0) { if (!in.lmb) tune = -1; else w.objs[tune].pos = master[tune].pos = sn(P(clampf(m.x, 0, 32), clampf(m.y, 0, 18))); } if (ctrl || tune >= 0) t.lp = false;
            if (in.kp['C'] && !ctrl && e >= 0) { askFor(w.objs[e], w.objs[e].lux); master[e].thr = w.objs[e].thr; master[e].thrHi = w.objs[e].thrHi; if (au) au->bell(880, 0.1f); }
            frame(t, dt, fd); return;
        }
        frame(in, dt, fd);
    }
    void mineTab(const Input& in, FrameDesc& fd, float y) override {
        std::vector<LV>& U = fd.ui; float s = uiS; if (stale) scan(); I = &in; act = -1; grab = 0; placing = false; U2.clear(); spots.clear(); sm = smallS(); noteT = tmax(0.0f, noteT - 1 / 60.0f); int go = 0; std::string pickF;
        text(U, W * 0.5f, y + 6 * s, s * 0.67f, noteT > 0 ? note.c_str() : "MAKE YOUR OWN. EVERY BENCH IS A PIECE OF TEXT YOU CAN SEND TO A FRIEND.", noteT > 0 ? C(1, 0.85f, 0.45f) : C(0.6f, 0.75f, 0.9f), 0.9f, 1);
        float bw = W * 0.26f, bh = 25 * s, gx = 4 * s, y0 = H * 0.37f, x0 = (W - 3 * bw - 2 * gx) * 0.5f; if (btn(W * 0.5f - bw - gx * 0.5f, y0, bw, bh, "NEW BENCH", true)) go = 1; if (btn(W * 0.5f + gx * 0.5f, y0, bw, bh, "PASTE A BENCH")) go = 2;
        y0 += bh + 8 * s; int rows = tmax(1, (int)((H - 24 * s - y0) / (bh + 3 * s))), all = ((int)list.size() + 2) / 3; if (in.wheel != 0) scroll -= in.wheel > 0 ? 1 : -1; scroll = tmax(0, tmin(scroll, all - rows));
        for (int i = scroll * 3; i < (int)list.size() && i < (scroll + rows) * 3; i++) {
            Entry& e = list[i]; float x = x0 + (i % 3) * (bw + gx), yy = y0 + (i / 3 - scroll) * (bh + 3 * s), ew = textW("EDIT", sm) + 10 * sm; bool hv = over(x, yy, bw - ew, bh); quad(U2, x, yy, x + bw, yy + bh, hv ? C(0.12f, 0.2f, 0.3f) : C(0.03f, 0.04f, 0.06f), 0.9f); line(U2, P(x, yy + bh), P(x + bw, yy + bh), s * 0.67f, e.solved ? C(1, 0.85f, 0.4f) : C(0.4f, 0.65f, 1), hv ? 1 : 0.6f);
            text(U2, x + 5 * sm, yy + bh * 0.5f - 8 * sm, sm, e.name.c_str(), C(0.92f, 0.96f, 1), 1); text(U2, x + 5 * sm, yy + bh * 0.5f + 1.5f * sm, sm, e.solved ? "SOLVED" : (e.proved ? "CAN BE SOLVED" : "NOT PROVED YET"), e.solved ? C(1, 0.85f, 0.4f) : (e.proved ? C(0.45f, 0.8f, 0.6f) : C(0.5f, 0.5f, 0.5f)), 0.9f);
            if (hv && in.lp) { go = 3; pickF = e.file; } if (btn(x + bw - ew, yy, ew, bh, "EDIT")) { go = 4; pickF = e.file; }
        }
        if (list.empty()) text(U2, W * 0.5f, y0 + 16 * s, sm, "NOTHING HERE YET. OR OPEN ANY BENCH IN THE GAME AND PRESS  EDIT A COPY", C(0.5f, 0.6f, 0.7f), 0.9f, 1);
        U.insert(U.end(), U2.begin(), U2.end());
        if (go == 1) newBench(); if (go == 2) pasteBench(); if (go == 3) playFileNow(pickF); if (go == 4) { std::string t; if (readAll(benchDir + "\\" + pickF, t)) openText(t, pickF); }
    }
};
