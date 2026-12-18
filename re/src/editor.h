// editor.h - the scene maker. A top-down map of the current floor (with its traced floor-plan image), a floor picker, tools to
// draw rooms and place doors, windows, boxes, lights, cameras and the spawn; select / move / rotate / rename / describe any
// object through a property list; undo; a live 320x240 preview through the PS1 pipeline; background baking on a worker
// thread; export of what changed since the scene was opened (or the whole scene) as text to paste into Discord; and the room
// window: a separate window that orbits the selected room in real time and lists what is in it.
#pragma once
#include "game.h"
#include <set>
#include <tuple>
#include <wincodec.h>
#include <commdlg.h>
#include <memory>
#include <functional>

static bool loadImageWIC(const std::string& path, std::vector<u32>& px, int& w, int& h) {
    IWICImagingFactory* f = 0; if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, 0, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&f)))) return false;
    std::wstring wp(path.begin(), path.end()); IWICBitmapDecoder* d = 0; IWICBitmapFrameDecode* fr = 0; IWICFormatConverter* cv = 0; bool ok = false;
    if (SUCCEEDED(f->CreateDecoderFromFilename(wp.c_str(), 0, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &d)) && SUCCEEDED(d->GetFrame(0, &fr)) && SUCCEEDED(f->CreateFormatConverter(&cv)) &&
        SUCCEEDED(cv->Initialize(fr, GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, 0, 0, WICBitmapPaletteTypeCustom))) {
        UINT W, H; cv->GetSize(&W, &H); w = (int)W; h = (int)H; px.resize((size_t)w * h); ok = SUCCEEDED(cv->CopyPixels(0, W * 4, W * H * 4, (BYTE*)px.data()));
    }
    if (cv) cv->Release(); if (fr) fr->Release(); if (d) d->Release(); f->Release(); return ok;
}
static u64 fileStamp(const std::string& p) { WIN32_FILE_ATTRIBUTE_DATA a; if (!GetFileAttributesExA(p.c_str(), GetFileExInfoStandard, &a)) return 0; return (u64)a.ftLastWriteTime.dwHighDateTime << 32 | a.ftLastWriteTime.dwLowDateTime; }
static bool clipboardSet(const std::string& s) {
    std::string t; for (char c : s) { if (c == '\n') t += '\r'; t += c; } if (!OpenClipboard(0)) return false; EmptyClipboard();
    HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, t.size() + 1); if (!h) { CloseClipboard(); return false; } memcpy(GlobalLock(h), t.c_str(), t.size() + 1); GlobalUnlock(h); SetClipboardData(CF_TEXT, h); CloseClipboard(); return true;
}
static std::string clipboardGet() {
    std::string s; if (!OpenClipboard(0)) return s; HANDLE h = GetClipboardData(CF_TEXT); if (h) { const char* p = (const char*)GlobalLock(h); if (p) s = p; GlobalUnlock(h); } CloseClipboard();
    std::string o; for (char c : s) if (c != '\r') o += c; return o;
}

static const u32 CAMCOL[8] = { 0xff40d0ff, 0xff60ff70, 0xffff8050, 0xff40a0ff, 0xffff60e0, 0xff50ffff, 0xffa0a0ff, 0xff80ffc0 };
enum { T_NONE, T_ROOM, T_DOOR, T_BOX, T_LIGHT, T_CAM, T_SPAWN, T_ENEMY };
enum { TOOL_SELECT, TOOL_ROOM, TOOL_DOOR, TOOL_WINDOW, TOOL_BOX, TOOL_LIGHT, TOOL_CAM, TOOL_SPAWN, TOOL_ENEMY, TOOL_PAINT, TOOL_PROP, TOOL_COUNT };
static const char* TOOL_NAMES[TOOL_COUNT] = { "Select", "Room", "Door", "Window", "Box", "Light", "Camera", "Spawn", "Zombie", "Paint", "Prop" };
static int toolKey(int t) { return t == 9 ? '0' : t == 10 ? 'P' : '1' + t; }
struct PaintPreset { const char* name; float r, g, b; };
static const PaintPreset PAINT_PRESETS[] = { { "grime", .5f, .46f, .4f }, { "soot", .2f, .19f, .18f }, { "blood", .6f, .07f, .06f }, { "moss", .55f, .68f, .4f }, { "rust", .8f, .48f, .3f },
    { "damp", .62f, .68f, .75f }, { "warm glow", 1.7f, 1.35f, .9f }, { "cold glow", .9f, 1.15f, 1.6f }, { "clean (erase)", 1, 1, 1 } };
static const int PAINT_NPRESET = 9;
static const char* TYPE_NAMES[] = { "floor", "room", "door", "box", "light", "camera", "spawn", "zombie" };

struct Sel { int t = T_NONE, i = -1; bool operator==(const Sel& o) const { return t == o.t && i == o.i; } bool operator!=(const Sel& o) const { return !(*this == o); } };
// a property row: text fields are edited in place, cycle fields step through choices on click (right click goes back)
// a property row; numeric fields also take the mouse wheel. sameRow fields sit to the right of the previous one, each with its own
// small label (sub), so x / y / z are separate boxes on one line
struct Field { std::string label, val, sub; std::function<void(const std::string&)> set; std::function<void(int)> cycle; std::function<void(float)> wheel; bool geo = false, multi = false, ro = false, sameRow = false; };
struct PlanImg { std::vector<u32> px; int w = 0, h = 0; };
struct RoomInput { int mx = 0, my = 0, wheel = 0; bool lb = false, lbHit = false; };
static RoomInput g_rin;

struct Editor {
    Engine* E = 0; float zoom = 28, panX = 5, panZ = 5; int floor = 0, tool = TOOL_SELECT; Sel sel, hov; int lmx = 0, lmy = 0;
    bool zoneEdit = false, showWalk = false, showPlan = true, live = false, dirty = false, wantPlay = false, playFromMouse = false, needFit = true, floorMenu = false; P2 playFrom;
    std::map<std::string, PlanImg> plans; std::string status; float statusT = 0; u64 stamp = 0; float pollT = 0; bool diskWarned = false;
    std::thread worker; std::atomic<int> bakeDone{ 0 }; std::atomic<bool> baking{ false }; std::atomic<int> bakeCur{ -1 }; int bakeTotal = 0, seenDone = 0; BakeProgress prog; std::unique_ptr<Scene> snap; std::vector<int> bakeList;
    int W = 640, H = 400, mapW = 300, pv = 1; P2 hover = { 0, 0 }; bool hoverIn = false, inMap = false; std::vector<u32> prev; int prevCam = -1;
    // dragging: 1 move the selection (and, for a room, what is in it), 3 move one point, 9 pan
    int edgeIdx = -1; P2 edgeN = { 0, 0 }; std::vector<int> edgeDoors; int hovEdge = -1;   // drag 4: one room edge, pushed along its outward normal
    int drag = 0; P2 dragStart; bool dragMoved = false, dragSnap = false; struct Ref { float* x; float* z; float ox, oz; }; std::vector<Ref> grp; std::vector<int> grpBoxes;
    std::vector<P2> drawPts; bool doorDrag = false; P2 doorA;
    int wheelField = -1; Sel wheelSel; DWORD wheelT = 0;
    std::vector<Field> fields; int editField = -1; std::string editBuf; Sel editSel; bool editAll = false;
    std::vector<std::string> undo, redo; bool meshDirty = false; float meshT = 0;
    bool roomWin = false, roomWinClosedByUser = false; int roomShown = -1; float orbYaw = .6f, orbPitch = .75f, orbDist = 0; int orbLX = 0, orbLY = 0; std::vector<u32> rbuf;

    ~Editor() { if (worker.joinable()) worker.join(); }
    Scene& S() { return E->sc; }
    void say(const std::string& s) { status = s; statusT = 4; LOG("%s", s.c_str()); }
    void opened() { if (!startText.count(S().path)) startText[S().path] = S().text(); baseText = startText[S().path]; stamp = fileStamp(S().path); needFit = true; floor = tclamp(S().spawnFloor, 0, (int)S().floors.size() - 1); sel = Sel(); more.clear(); zoneEdit = false; dirty = false; undo.clear(); redo.clear(); drawPts.clear(); tool = TOOL_SELECT; editField = -1; roomShown = -1; }
    std::string sceneDir() const { return E->sc.path.substr(0, E->sc.path.find_last_of("/\\") + 1); }
    PlanImg* plan() {
        const Floor& f = S().floors[floor]; if (f.plan.empty()) return 0; auto it = plans.find(f.plan); if (it != plans.end()) return it->second.w ? &it->second : 0;
        PlanImg& p = plans[f.plan]; if (!loadImageWIC(f.plan, p.px, p.w, p.h) && !loadImageWIC(sceneDir() + f.plan, p.px, p.w, p.h)) { p.w = 0; say("could not load plan image " + f.plan); return 0; } return &p;
    }
    void fit() {
        const Scene& s = E->sc; needFit = false; float a = 1e9f, b = -1e9f, c = 1e9f, d = -1e9f; for (auto& r : s.rooms) if (r.floor == floor) for (auto& p : r.pts) { a = tmin(a, p.x); b = tmax(b, p.x); c = tmin(c, p.z); d = tmax(d, p.z); }
        if (a > b) { a = s.minX; b = s.maxX; c = s.minZ; d = s.maxZ; } panX = (a + b) * .5f; panZ = (c + d) * .5f; zoom = clampf(tmin((mapW - 40) / tmax(1.0f, b - a), (H - 70) / tmax(1.0f, d - c)), 4, 200);
    }
    float sx(float x) const { return mapW * .5f + (x - panX) * zoom; } float sy(float z) const { return H * .5f + 12 + (z - panZ) * zoom; }
    P2 w(int x, int y) const { return P(panX + (x - mapW * .5f) / zoom, panZ + (y - H * .5f - 12) / zoom); }
    P2 scr(P2 p) const { return P(sx(p.x), sy(p.z)); }

    // ---- edit bookkeeping ----
    void snapshot() { std::string t = S().text(); if (undo.empty() || undo.back() != t) undo.push_back(t); if (undo.size() > 200) undo.erase(undo.begin()); redo.clear(); }
    void restore(const std::string& t) { Scene& s = S(); s.parse(t); E->rebuild(); E->loadBgs(); meshDirty = false; floor = tclamp(floor, 0, (int)s.floors.size() - 1); if (!valid(sel)) sel = Sel(); more.clear(); dirty = true; editField = -1; }
    void geom() { S().rehash(); S().build(); meshDirty = true; meshT = .15f; dirty = true; }
    void changed() { dirty = true; }
    bool valid(Sel s) const { const Scene& c = E->sc; switch (s.t) { case T_ROOM: return s.i >= 0 && s.i < (int)c.rooms.size(); case T_DOOR: return s.i >= 0 && s.i < (int)c.openings.size(); case T_BOX: return s.i >= 0 && s.i < (int)c.boxes.size();
        case T_LIGHT: return s.i >= 0 && s.i < (int)c.lights.size(); case T_CAM: return s.i >= 0 && s.i < (int)c.cams.size(); case T_SPAWN: return true; case T_ENEMY: return s.i >= 0 && s.i < (int)c.enemies.size(); } return false; }
    std::string nameOf(Sel s) const { const Scene& c = E->sc; if (!valid(s)) return ""; switch (s.t) { case T_ROOM: return c.rooms[s.i].name; case T_DOOR: return c.openings[s.i].name; case T_BOX: return c.boxes[s.i].name; case T_LIGHT: return c.lights[s.i].name; case T_CAM: return c.cams[s.i].name; case T_SPAWN: return "spawn"; case T_ENEMY: return c.enemies[s.i].name; } return ""; }
    std::string uniq(const std::string& base) const {
        const Scene& c = E->sc; auto used = [&](const std::string& n) { for (auto& x : c.rooms) if (x.name == n) return true; for (auto& x : c.openings) if (x.name == n) return true; for (auto& x : c.boxes) if (x.name == n) return true; for (auto& x : c.lights) if (x.name == n) return true; for (auto& x : c.cams) if (x.name == n) return true; for (auto& x : c.enemies) if (x.name == n) return true; return false; };
        if (!used(base)) return base; for (int k = 2;; k++) { std::string n = base + " " + std::to_string(k); if (!used(n)) return n; }
    }
    bool save() { Scene& s = S(); for (auto& c : s.cams) s.snapCam(c); if (!s.save(s.path)) { say("could not save " + s.path); return false; } stamp = fileStamp(s.path); dirty = false; diskWarned = false; say("saved " + s.path); return true; }
    std::string shareText() const { return "```\n" + E->sc.text() + "```\n"; }
    // ---- sharing: only what changed since the scene was opened (a "changes" list), or the whole scene with shift ----
    // A record is one line, or a whole room block (room line, corner line, end). Its key is the kind plus the name
    // (or the lattice point for paint, or just the kind for one-off lines like fog/ambient/spawn).
    std::string baseText;   // the scene as it was when this run of the exe first opened it (reloads and saves don't move it)
    std::map<std::string, std::string> startText;   // per scene file, its text the first time this run opened it
    struct Rec { std::string kind, key, body; int occ = 1; };   // occ: the n-th record with this name (several boxes can share one); key then ends in @n
    static std::vector<Rec> records(const std::string& text) {
        std::vector<Rec> out; std::vector<std::string> ls; { std::string c; for (char ch : text) { if (ch == '\r') continue; if (ch == '\n') { ls.push_back(c); c.clear(); } else c += ch; } if (!c.empty()) ls.push_back(c); }
        for (size_t i = 0; i < ls.size(); i++) {
            std::string l = ls[i]; size_t s = l.find_first_not_of(" \t"); if (s == std::string::npos || l[s] == '#') continue;
            Rec r; r.body = l; std::vector<Tok> t = tokenize(l); r.kind = t.empty() ? "" : t[0].s;
            if (r.kind == "room") { while (i + 1 < ls.size()) { r.body += "\n" + ls[++i]; std::vector<Tok> u = tokenize(ls[i]); if (!u.empty() && u[0].s == "end") break; } }
            if ((r.kind == "paint" || r.kind == "paints") && t.size() >= 4) r.key = r.kind + " " + t[1].s + " " + t[2].s + " " + t[3].s;
            else if (t.size() >= 2 && (r.kind == "level" || r.kind == "room" || r.kind == "door" || r.kind == "window" || r.kind == "box" || r.kind == "light" || r.kind == "camera" || r.kind == "enemy" || r.kind == "prop" || r.kind == "speed" || r.kind == "turn" || r.kind == "stun")) r.key = r.kind + " " + t[1].s;
            else r.key = r.kind;
            out.push_back(r);
        }
        std::map<std::string, int> cnt; for (auto& r : out) { r.occ = ++cnt[r.key]; if (r.occ > 1) r.key += "@" + std::to_string(r.occ); }
        return out;
    }
    static std::string marked(char m, const std::string& body, int occ = 1) { std::string pre(1, m); if (occ > 1) pre += "@" + std::to_string(occ); pre += ' ';
        std::string o; size_t a = 0; while (a <= body.size()) { size_t b = body.find('\n', a); if (b == std::string::npos) b = body.size(); o += pre; o += body.substr(a, b - a); o += '\n'; a = b + 1; } return o; }
    static std::string makeDiff(const std::string& base, const std::string& cur, int* count = 0) {
        std::vector<Rec> A = records(base), B = records(cur); std::map<std::string, std::string> ak, bk; std::map<std::string, int> aocc; for (auto& r : A) { ak[r.key] = r.body; aocc[r.key] = r.occ; } for (auto& r : B) bk[r.key] = r.body;
        // renames: a deleted and a new record of the same kind that match apart from the name (levels pair up in order)
        auto noName = [](const Rec& r) { std::vector<Tok> t = tokenize(r.body.substr(0, r.body.find('\n'))); std::string s; for (size_t i = 2; i < t.size(); i++) s += t[i].s + " "; return s + r.body.substr(r.body.find('\n') == std::string::npos ? r.body.size() : r.body.find('\n')); };
        std::map<std::string, std::string> renamedFrom; std::set<std::string> usedOld;   // new key -> old key
        for (auto& r : B) { if (ak.count(r.key) || r.key == r.kind || r.kind == "paints" || r.kind == "paint") continue;
            for (auto& q : A) { if (q.kind != r.kind || bk.count(q.key) || usedOld.count(q.key)) continue; if (q.kind == "level" || noName(q) == noName(r)) { renamedFrom[r.key] = q.key; usedOld.insert(q.key); break; } } }
        std::string o; int n = 0;
        for (auto& r : B) { auto rn = renamedFrom.find(r.key); if (rn != renamedFrom.end()) { const std::string& ob = ak[rn->second]; o += marked('=', ob.substr(0, ob.find('\n')), aocc[rn->second]) + marked('~', r.body, r.occ); n++; continue; }
            auto it = ak.find(r.key); if (it == ak.end()) { o += marked('+', r.body, r.occ); n++; } else if (it->second != r.body) { o += marked('~', r.body, r.occ); n++; } }
        for (auto& r : A) if (!bk.count(r.key) && !usedOld.count(r.key)) { o += r.kind == "paints" || r.kind == "paint" ? "- " + r.key + "\n" : marked('-', r.body, r.occ); n++; }
        if (count) *count = n; return o;
    }
    // applies a changes list to a scene text: ~ replaces the record with the same key, + adds after the last of its kind, - removes
    static std::string applyDiff(const std::string& base, const std::string& diff) {
        std::vector<Rec> R = records(base); std::vector<std::pair<char, std::string>> ent; std::vector<std::string> ls; { std::string c; for (char ch : diff) { if (ch == '\r') continue; if (ch == '\n') { ls.push_back(c); c.clear(); } else c += ch; } if (!c.empty()) ls.push_back(c); }
        std::vector<std::string> occs;   // "@n" for the n-th record sharing a name, "" for the first
        for (auto& l : ls) { if (l.size() < 2 || (l[0] != '+' && l[0] != '-' && l[0] != '~' && l[0] != '=')) continue; size_t j = 1; std::string oc;
            if (l[j] == '@') { size_t k = j + 1; while (k < l.size() && isdigit((unsigned char)l[k])) k++; oc = l.substr(j, k - j); j = k; }
            if (j >= l.size() || l[j] != ' ') continue; std::string body = l.substr(j + 1);
            std::vector<Tok> t = tokenize(body); bool cont = ent.size() && ent.back().first == l[0] && (t.empty() || isNum(t[0]) || t[0].s == "end") && ent.back().second.compare(0, 5, "room ") == 0 && ent.back().second.find("\nend") == std::string::npos;
            if (cont) ent.back().second += "\n" + body; else { ent.push_back({ l[0], body }); occs.push_back(oc); } }
        std::string renameKey;   // "= <old key>": the next ~ replaces that record (a rename keeps its place)
        for (size_t ei = 0; ei < ent.size(); ei++) { auto& e = ent[ei]; if (e.first == '=') { renameKey = records(e.second).empty() ? "" : records(e.second)[0].key + occs[ei]; continue; }
            std::vector<Rec> one = records(e.second); if (one.empty()) continue; Rec r = one[0]; r.key += occs[ei]; std::string find = (e.first == '~' && !renameKey.empty()) ? renameKey : r.key; renameKey.clear();
            int at = -1, lastKind = -1; for (size_t i = 0; i < R.size(); i++) { if (R[i].key == find) at = (int)i; if (R[i].kind == r.kind) lastKind = (int)i; }
            if (e.first == '-') { if (at >= 0) R.erase(R.begin() + at); }
            else if (at >= 0) R[at] = r; else R.insert(lastKind >= 0 ? R.begin() + lastKind + 1 : R.end(), r); }
        std::string o; for (auto& r : R) o += r.body + "\n"; return o;
    }
    void exportShare(bool whole = false) {
        std::string t = E->sc.text(); std::string p = E->sc.path; size_t dot = p.find_last_of('.'); std::string stem = dot == std::string::npos ? p : p.substr(0, dot);
        std::string out; int n = 0;
        if (whole || baseText.empty()) { out = t; p = stem + "_share.txt"; }
        else { std::string d = makeDiff(baseText, t, &n); if (!n) { say("nothing changed since the exe started (shift+click copies the whole scene)"); return; }
            std::string fn = E->sc.path.substr(E->sc.path.find_last_of("/\\") + 1);
            out = "re changes to " + fn + " since the exe started (" + std::to_string(n) + "): ~ changed, + new, - deleted\n" + d; p = stem + "_changes.txt"; }
        FILE* f = fopen(p.c_str(), "wb"); if (f) { fwrite(out.data(), 1, out.size(), f); fclose(f); }
        bool ok = clipboardSet(out); char sz[64]; snprintf(sz, sizeof sz, " (%d chars)", (int)out.size());
        say(std::string(ok ? (whole ? "copied the whole scene" : "copied " + std::to_string(n) + " change(s)") : "clipboard unavailable") + sz + ", saved " + p + (out.size() > 1900 ? " - too long for one message, drop the file in Discord" : " - paste it in Discord"));
    }
    void pasteScene() {
        std::string t = clipboardGet(); size_t a = t.find("```"); if (a != std::string::npos) { size_t nl = t.find('\n', a); size_t b = t.find("```", nl == std::string::npos ? a + 3 : nl); t = t.substr(nl == std::string::npos ? a + 3 : nl + 1, b == std::string::npos ? std::string::npos : b - (nl + 1)); }
        if (t.compare(0, 11, "re changes ") == 0) { snapshot(); restore(applyDiff(S().text(), t)); say("changes pasted from the clipboard (ctrl+Z to undo)"); return; }
        if (t.find("room") == std::string::npos && t.find("level") == std::string::npos) { say("the clipboard does not hold a scene"); return; }
        snapshot(); restore(t); needFit = true; say("scene pasted from the clipboard (ctrl+Z to undo)");
    }
    void reload() { Scene n; n.path = S().path; if (!n.load(S().path)) { say("reload failed: " + n.err); return; } E->sc = n; E->rebuild(); E->loadBgs(); if (!startText.count(n.path)) startText[n.path] = E->sc.text(); baseText = startText[n.path]; stamp = fileStamp(n.path); floor = tclamp(floor, 0, (int)n.floors.size() - 1); if (!valid(sel)) sel = Sel(); dirty = false; diskWarned = false; plans.clear(); say("reloaded " + n.path); }
    void startBake(bool all, bool onlySel) {
        if (baking) { say("already baking"); return; } if (dirty) save(); Scene& s = S(); bakeList.clear(); if (meshDirty) { E->rebuild(); meshDirty = false; }
        for (int i = 0; i < (int)s.cams.size(); i++) { if (onlySel && !(sel.t == T_CAM && sel.i == i)) continue; if (all || onlySel || !E->fresh(i)) bakeList.push_back(i); }
        if (bakeList.empty()) { say("every background is up to date (shift+B rebakes all)"); return; }
        snap.reset(new Scene(s)); bakeTotal = (int)bakeList.size(); bakeDone = 0; seenDone = 0; baking = true;
        if (worker.joinable()) worker.join();
        worker = std::thread([this]() { for (int i : bakeList) { bakeCur = i; Background bg = bakeCamera(*snap, snap->cams[i], &prog); saveBackground(bg, bgPath(*snap, snap->cams[i])); bakeDone++; } baking = false; });
        say("baking " + std::to_string(bakeTotal) + " background(s)...");
    }

    // 2D field of view of a camera, ray cast against the wall segments of its floor
    std::vector<P2> fovPoly(const Cam& c) const {
        std::vector<P2> out; P2 o = P(c.pos.x, c.pos.z); float yaw = atan2f(c.tgt.x - c.pos.x, -(c.tgt.z - c.pos.z)); float hf = atanf(tanf(c.fov * PI / 360) * 4 / 3); out.push_back(o);
        for (int i = 0; i <= 32; i++) { float a = yaw - hf + 2 * hf * i / 32; P2 d = P(sinf(a), -cosf(a)); float best = 25;
            for (auto& s : E->sc.solid) { if (s.floor != c.floor) continue; P2 e = sub2(s.b, s.a); float den = cross2(d, e); if (fabsf(den) < 1e-6f) continue; P2 ao = sub2(s.a, o); float t = cross2(ao, e) / den, u = cross2(ao, d) / den; if (t > .05f && u >= 0 && u <= 1 && t < best) best = t; }
            out.push_back(P(o.x + d.x * best, o.z + d.z * best)); }
        return out;
    }
    std::vector<P2> boxCorners(const Box& b) const { float c = cosf(b.yaw * PI / 180), s = sinf(b.yaw * PI / 180); P2 ax = P(c, s), az = P(-s, c); float hw = b.w * .5f, hd = b.d * .5f; float qx[4] = { -hw, hw, hw, -hw }, qz[4] = { -hd, -hd, hd, hd }; std::vector<P2> q; for (int i = 0; i < 4; i++) q.push_back(P(b.c.x + ax.x * qx[i] + az.x * qz[i], b.c.z + ax.z * qx[i] + az.z * qz[i])); return q; }
    P2 objPos(Sel s) const {
        const Scene& c = E->sc; switch (s.t) { case T_ROOM: return centroid(c.rooms[s.i].pts); case T_DOOR: return mul2(add2(c.openings[s.i].a, c.openings[s.i].b), .5f); case T_BOX: return c.boxes[s.i].c;
        case T_LIGHT: return P(c.lights[s.i].p.x, c.lights[s.i].p.z); case T_CAM: return P(c.cams[s.i].pos.x, c.cams[s.i].pos.z); case T_SPAWN: return c.spawn; case T_ENEMY: return c.enemies[s.i].p; } return P(0, 0);
    }
    int objFloor(Sel s) const { const Scene& c = E->sc; if (!valid(s)) return -1; switch (s.t) { case T_ROOM: return c.rooms[s.i].floor; case T_DOOR: return c.openings[s.i].floor; case T_BOX: return c.boxes[s.i].floor; case T_LIGHT: return c.lights[s.i].floor; case T_CAM: return c.cams[s.i].floor; case T_SPAWN: return c.spawnFloor; case T_ENEMY: return c.enemies[s.i].floor; } return -1; }

    // what is under the mouse on this floor (and, for the selection, which of its points)
    Sel pick(P2 m, int* vert) const {
        const Scene& s = E->sc; float t = 8 / zoom; if (vert) *vert = -1;
        if (sel.t == T_ROOM && valid(sel)) { auto& p = s.rooms[sel.i].pts; for (size_t i = 0; i < p.size(); i++) if (len2d(sub2(p[i], m)) < t) { if (vert) *vert = (int)i; return sel; } }
        if (sel.t == T_DOOR && valid(sel)) { auto& o = s.openings[sel.i]; if (len2d(sub2(o.a, m)) < t) { if (vert) *vert = 0; return sel; } if (len2d(sub2(o.b, m)) < t) { if (vert) *vert = 1; return sel; } }
        if (sel.t == T_CAM && valid(sel)) { auto& c = s.cams[sel.i]; if (len2d(sub2(P(c.tgt.x, c.tgt.z), m)) < t) { if (vert) *vert = 0; return sel; } }
        for (size_t i = 0; i < s.cams.size(); i++) if (s.cams[i].floor == floor && len2d(sub2(P(s.cams[i].pos.x, s.cams[i].pos.z), m)) < t) return { T_CAM, (int)i };
        for (size_t i = 0; i < s.lights.size(); i++) if (s.lights[i].floor == floor && len2d(sub2(P(s.lights[i].p.x, s.lights[i].p.z), m)) < t) return { T_LIGHT, (int)i };
        if (s.spawnFloor == floor && len2d(sub2(s.spawn, m)) < t) return { T_SPAWN, 0 };
        for (size_t i = 0; i < s.enemies.size(); i++) if (s.enemies[i].floor == floor && len2d(sub2(s.enemies[i].p, m)) < tmax(t, .3f)) return { T_ENEMY, (int)i };
        { int bd = -1; float bdd = 1e9f; for (size_t i = 0; i < s.openings.size(); i++) { if (s.openings[i].floor != floor) continue; float d = segDist(m, s.openings[i].a, s.openings[i].b); if (d < tmax(t * 1.6f, s.openings[i].depth * .5f + .05f) && d < bdd) { bdd = d; bd = (int)i; } } if (bd >= 0) return { T_DOOR, bd }; }
        int bb = -1; float ba = 1e9f; for (size_t i = 0; i < s.boxes.size(); i++) if (s.boxes[i].floor == floor && pointInPoly(boxCorners(s.boxes[i]), m) && s.boxes[i].w * s.boxes[i].d < ba) { ba = s.boxes[i].w * s.boxes[i].d; bb = (int)i; } if (bb >= 0) return { T_BOX, bb };
        // a room's edge (away from its corners): grabbing it drags that wall in or out
        { float be = t; int er = -1, ei = -1; for (size_t ri = 0; ri < s.rooms.size(); ri++) { auto& p = s.rooms[ri].pts; if (s.rooms[ri].floor != floor) continue; for (size_t i = 0; i < p.size(); i++) { P2 a = p[i], b = p[(i + 1) % p.size()];
                if (len2d(sub2(m, a)) < t * 1.2f || len2d(sub2(m, b)) < t * 1.2f) continue; float d = segDist(m, a, b); if (d < be) { be = d; er = (int)ri; ei = (int)i; } } }
            if (er >= 0) { if (vert) *vert = 1000 + ei; return { T_ROOM, er }; } }
        int br = -1; ba = 1e9f; for (size_t i = 0; i < s.rooms.size(); i++) if (s.rooms[i].floor == floor && pointInPoly(s.rooms[i].pts, m) && fabsf(polyArea(s.rooms[i].pts)) < ba) { ba = fabsf(polyArea(s.rooms[i].pts)); br = (int)i; } if (br >= 0) return { T_ROOM, br };
        return Sel();
    }
    // the selection as a group of points; a room brings along the doors on its walls and everything standing in it
    void collect(Sel s, int vert) {
        Scene& c = S(); grp.clear(); grpBoxes.clear(); auto add = [&](float& x, float& z) { grp.push_back({ &x, &z, x, z }); };
        switch (s.t) {
        case T_ROOM: { Room& r = c.rooms[s.i];
            if (vert >= 1000) {   // one edge: its two corners, plus the doors and windows standing on it
                int i = vert - 1000, j = (i + 1) % (int)r.pts.size(); edgeIdx = i; P2 a = r.pts[i], b = r.pts[j]; P2 d = sub2(b, a); float L = len2d(d); d = mul2(d, 1 / tmax(L, 1e-5f));
                P2 inw = polyArea(r.pts) > 0 ? P(-d.z, d.x) : P(d.z, -d.x); edgeN = P(-inw.x, -inw.z); add(r.pts[i].x, r.pts[i].z); add(r.pts[j].x, r.pts[j].z); edgeDoors.clear();
                for (size_t k = 0; k < c.openings.size(); k++) { Opening& o = c.openings[k]; if (o.floor != r.floor) continue; P2 od = sub2(o.b, o.a); float ol = len2d(od); if (ol < .01f || fabsf(cross2(mul2(od, 1 / ol), d)) > .05f) continue;
                    if (segDist(mul2(add2(o.a, o.b), .5f), a, b) < o.depth * .5f + .05f) { add(o.a.x, o.a.z); add(o.b.x, o.b.z); edgeDoors.push_back((int)k); } }
                return; }
            if (vert >= 0) { add(r.pts[vert].x, r.pts[vert].z); return; } for (auto& p : r.pts) add(p.x, p.z);
            for (size_t i = 0; i < c.boxes.size(); i++) if (c.boxes[i].floor == r.floor && pointInPoly(r.pts, c.boxes[i].c)) { add(c.boxes[i].c.x, c.boxes[i].c.z); grpBoxes.push_back((int)i); }
            for (auto& l : c.lights) if (l.floor == r.floor && pointInPoly(r.pts, P(l.p.x, l.p.z))) add(l.p.x, l.p.z);
            for (auto& k : c.cams) if (k.floor == r.floor && pointInPoly(r.pts, P(k.pos.x, k.pos.z))) { add(k.pos.x, k.pos.z); add(k.tgt.x, k.tgt.z); for (auto& z : k.zone) add(z.x, z.z); }
            if (c.spawnFloor == r.floor && pointInPoly(r.pts, c.spawn)) add(c.spawn.x, c.spawn.z);
            for (auto& e : c.enemies) if (e.floor == r.floor && pointInPoly(r.pts, e.p)) add(e.p.x, e.p.z);
            for (auto& o : c.openings) { if (o.floor != r.floor) continue; P2 mid = mul2(add2(o.a, o.b), .5f); bool on = false; for (size_t i = 0; i < r.pts.size(); i++) if (segDist(mid, r.pts[i], r.pts[(i + 1) % r.pts.size()]) < o.depth * .5f + .05f) on = true; if (on) { add(o.a.x, o.a.z); add(o.b.x, o.b.z); } }
            break; }
        case T_DOOR: { Opening& o = c.openings[s.i]; if (vert == 0) add(o.a.x, o.a.z); else if (vert == 1) add(o.b.x, o.b.z); else { add(o.a.x, o.a.z); add(o.b.x, o.b.z); } break; }
        case T_BOX: add(c.boxes[s.i].c.x, c.boxes[s.i].c.z); grpBoxes.push_back(s.i); break;
        case T_LIGHT: add(c.lights[s.i].p.x, c.lights[s.i].p.z); break;
        case T_CAM: if (vert == 0) add(c.cams[s.i].tgt.x, c.cams[s.i].tgt.z); else add(c.cams[s.i].pos.x, c.cams[s.i].pos.z); break;
        case T_SPAWN: add(c.spawn.x, c.spawn.z); break;
        case T_ENEMY: add(c.enemies[s.i].p.x, c.enemies[s.i].p.z); break;
        }
    }
    void rotateSel(float deg) {
        if (!valid(sel)) return; snapshot(); Scene& c = S(); float a = deg * PI / 180;
        if (sel.t == T_CAM) { Cam& k = c.cams[sel.i]; P2 t = rot2(P(k.tgt.x, k.tgt.z), P(k.pos.x, k.pos.z), a); k.tgt.x = t.x; k.tgt.z = t.z; changed(); return; }
        if (sel.t == T_SPAWN) { c.spawnYaw = wrapAngle(c.spawnYaw + a); changed(); return; }
        if (sel.t == T_ENEMY) { c.enemies[sel.i].yaw = wrapAngle(c.enemies[sel.i].yaw + a); changed(); return; }
        if (sel.t == T_LIGHT) return;
        if (sel.t == T_DOOR) { Opening& o = c.openings[sel.i]; if (!o.door) { if (!undo.empty()) undo.pop_back(); say("windows follow their wall - drag one to slide it along"); return; }
            cycleSwing(o, deg > 0 ? 1 : -1); changed(); say("swing: " + swingLabel(o)); return; }
        P2 ctr = objPos(sel); collect(sel, -1); for (auto& r : grp) { P2 p = rot2(P(*r.x, *r.z), ctr, a); *r.x = p.x; *r.z = p.z; }
        for (int b : grpBoxes) c.boxes[b].yaw = fmodf(c.boxes[b].yaw + deg + 720, 360); grp.clear(); geom();
    }
    // door swing: auto, then hinge A/B x opening to either side
    static void cycleSwing(Opening& o, int d) { int k = o.hinge == 0 ? 0 : 1 + (o.hinge - 1) * 2 + (o.opens - 1); k = (k + d + 5) % 5; if (k == 0) { o.hinge = 0; o.opens = 1; } else { o.hinge = 1 + (k - 1) / 2; o.opens = 1 + (k - 1) % 2; } }
    std::string sideName(const Opening& o, float sgn) const {
        const Scene& s = E->sc; P2 d = sub2(o.b, o.a); float L = len2d(d); if (L < .01f) return "?"; P2 n = P(-d.z / L, d.x / L); P2 mid = mul2(add2(o.a, o.b), .5f);
        int r = s.roomAt(o.floor, add2(mid, mul2(n, sgn * (o.depth * .5f + .2f)))); return r >= 0 ? s.rooms[r].name : "outside";
    }
    std::string swingLabel(const Opening& o) const { if (!o.hinge) return "auto (hinged left, pushed open)"; return std::string("hinge ") + (o.hinge == 2 ? "B" : "A") + ", opens into " + sideName(o, o.opens == 1 ? 1.0f : -1.0f); }
    // removes everything selected (Del or Backspace, or the panel's delete button); one undo step brings it all back
    void deleteSel() {
        std::vector<Sel> all; if (valid(sel) && sel.t != T_SPAWN) all.push_back(sel); for (auto& m : more) if (valid(m) && m.t != T_SPAWN) all.push_back(m);
        if (all.empty()) return; snapshot(); Scene& c = S(); std::string n = all.size() == 1 ? nameOf(all[0]) : std::to_string(all.size()) + " objects";
        std::sort(all.begin(), all.end(), [](const Sel& a, const Sel& b) { return a.t != b.t ? a.t < b.t : a.i > b.i; });   // highest index first, so the others don't shift
        all.erase(std::unique(all.begin(), all.end()), all.end());
        for (auto& s : all) switch (s.t) { case T_ROOM: c.rooms.erase(c.rooms.begin() + s.i); break; case T_DOOR: c.openings.erase(c.openings.begin() + s.i); break; case T_BOX: c.boxes.erase(c.boxes.begin() + s.i); break;
            case T_LIGHT: c.lights.erase(c.lights.begin() + s.i); break; case T_ENEMY: c.enemies.erase(c.enemies.begin() + s.i); break; case T_CAM: c.cams.erase(c.cams.begin() + s.i); if (s.i < (int)E->bgs.size()) E->bgs.erase(E->bgs.begin() + s.i); break; }
        sel = Sel(); more.clear(); zoneEdit = false; geom(); say("deleted " + n + " (ctrl+Z brings it back)");
    }
    void duplicateSel() {
        if (!valid(sel) || sel.t == T_SPAWN) return; snapshot(); Scene& c = S(); P2 o = P(.5f, .5f);
        switch (sel.t) {
        case T_ROOM: { Room r = c.rooms[sel.i]; r.name = uniq(r.name); for (auto& p : r.pts) p = add2(p, o); c.rooms.push_back(r); sel.i = (int)c.rooms.size() - 1; break; }
        case T_DOOR: { Opening d = c.openings[sel.i]; d.name = uniq(d.name); P2 dir = sub2(d.b, d.a); float l = len2d(dir); P2 sh = l > 0 ? mul2(dir, (l + .3f) / l) : o; d.a = add2(d.a, sh); d.b = add2(d.b, sh); c.openings.push_back(d); sel.i = (int)c.openings.size() - 1; break; }
        case T_BOX: { Box b = c.boxes[sel.i]; b.name = uniq(b.name); b.c = add2(b.c, o); c.boxes.push_back(b); sel.i = (int)c.boxes.size() - 1; break; }
        case T_LIGHT: { Light l = c.lights[sel.i]; l.name = uniq(l.name); l.p.x += o.x; l.p.z += o.z; c.lights.push_back(l); sel.i = (int)c.lights.size() - 1; break; }
        case T_ENEMY: { Enemy e = c.enemies[sel.i]; e.name = uniq(e.name); e.p = add2(e.p, o); c.enemies.push_back(e); sel.i = (int)c.enemies.size() - 1; break; }
        case T_CAM: { Cam k = c.cams[sel.i]; k.name = uniq(k.name); k.pos.x += o.x; k.pos.z += o.z; k.zone.clear(); c.cams.push_back(k); E->bgs.push_back(Background()); sel.i = (int)c.cams.size() - 1; break; }
        }
        geom(); say("duplicated as " + nameOf(sel));
    }

    // snapping for loose points: to the corners of the room being drawn, else to a 10 cm grid (hold alt for none)
    P2 snapPt(P2 m, bool corners = true) const {
        if (key(VK_MENU)) return m; float t = 8 / zoom; (void)corners;
        for (auto& p : drawPts) if (len2d(sub2(p, m)) < t) return p;
        return P(roundf(m.x * 10) / 10, roundf(m.z * 10) / 10);
    }

    // ---- consistent walls: neighbouring rooms always keep exactly one wall thickness (Scene::wallT) between them ----
    struct GapLine { P2 a, d, n; float L; };   // a room edge: start, unit direction, outward normal, length
    std::vector<GapLine> edgesOf(int fl, int skip) const {
        std::vector<GapLine> out; const Scene& s = E->sc;
        for (size_t ri = 0; ri < s.rooms.size(); ri++) { const Room& r = s.rooms[ri]; if (r.floor != fl || (int)ri == skip || r.pts.size() < 3) continue; bool ccw = polyArea(r.pts) > 0;
            for (size_t i = 0; i < r.pts.size(); i++) { P2 a = r.pts[i], b = r.pts[(i + 1) % r.pts.size()]; P2 d = sub2(b, a); float L = len2d(d); if (L < .01f) continue; d = mul2(d, 1 / L); P2 inw = ccw ? P(-d.z, d.x) : P(d.z, -d.x); out.push_back({ a, d, P(-inw.x, -inw.z), L }); } }
        return out;
    }
    static std::vector<GapLine> edgesOfPts(const std::vector<P2>& pts) {
        std::vector<GapLine> out; if (pts.size() < 3) return out; bool ccw = polyArea(pts) > 0;
        for (size_t i = 0; i < pts.size(); i++) { P2 a = pts[i], b = pts[(i + 1) % pts.size()]; P2 d = sub2(b, a); float L = len2d(d); if (L < .01f) continue; d = mul2(d, 1 / L); P2 inw = ccw ? P(-d.z, d.x) : P(d.z, -d.x); out.push_back({ a, d, P(-inw.x, -inw.z), L }); }
        return out;
    }
    // a corner being drawn or dragged lands exactly one wall thickness outside a nearby room (along one wall, or in the corner of two)
    P2 snapRoomPt(P2 m, int skip) const {
        if (key(VK_MENU)) return m; float t = tmax(12 / zoom, .12f), W_ = E->sc.wallT;
        for (auto& p : drawPts) if (len2d(sub2(p, m)) < 8 / zoom) return p;
        P2 g = P(roundf(m.x * 10) / 10, roundf(m.z * 10) / 10);
        std::vector<GapLine> es = edgesOf(floor, skip); int b1 = -1; float d1 = t;
        auto off = [&](const GapLine& e, P2 p) { return dot2(sub2(p, e.a), e.n) - W_; };
        auto alongS = [&](const GapLine& e, P2 p) { return dot2(sub2(p, e.a), e.d); };
        for (size_t i = 0; i < es.size(); i++) { float o = fabsf(off(es[i], m)), s = alongS(es[i], m); if (o < d1 && s > -t * .5f && s < es[i].L + t * .5f) { d1 = o; b1 = (int)i; } }
        if (b1 < 0) return g;
        const GapLine& e1 = es[b1]; int b2 = -1; float d2 = t;
        for (size_t i = 0; i < es.size(); i++) { if ((int)i == b1 || fabsf(cross2(es[i].d, e1.d)) < .3f) continue; float o = fabsf(off(es[i], m)), s = alongS(es[i], m); if (o < d2 && s >= 0 && s <= es[i].L) { d2 = o; b2 = (int)i; } }
        P2 p1 = add2(e1.a, mul2(e1.n, W_));
        if (b2 >= 0) { const GapLine& e2 = es[b2]; P2 p2 = add2(e2.a, mul2(e2.n, W_)); float s = cross2(sub2(p2, p1), e2.d) / cross2(e1.d, e2.d); return add2(p1, mul2(e1.d, s)); }
        // on the gap line; along it, line up with the neighbour's corners (inner or outer face) or the grid
        float s = alongS(e1, g), best = 8 / zoom; float cand[4] = { 0, e1.L, -W_, e1.L + W_ }; for (float c : cand) if (fabsf(s - c) < best) { best = fabsf(s - c); s = c; }
        return add2(p1, mul2(e1.d, s));
    }
    // after drawing or reshaping a room: corners inside a neighbour's wall gap, and neighbour corners inside ours, are pushed out to one wall thickness
    int enforceGap(int ri) {
        Scene& s = S(); if (ri < 0 || ri >= (int)s.rooms.size()) return 0; float W_ = s.wallT; int moved = 0; Room& r = s.rooms[ri];
        std::vector<GapLine> es = edgesOf(r.floor, ri);
        for (auto& p : r.pts) for (auto& e : es) { float al = dot2(sub2(p, e.a), e.d); if (al < -.005f || al > e.L + .005f) continue; float o = dot2(sub2(p, e.a), e.n);
            if ((o > -.35f && o < W_ - .005f) || (o > W_ + .005f && o < W_ + .2f)) { p = add2(p, mul2(e.n, W_ - o)); moved++; } }
        for (size_t qi = 0; qi < s.rooms.size(); qi++) { if ((int)qi == ri || s.rooms[qi].floor != r.floor) continue;
            for (auto& q : s.rooms[qi].pts) { std::vector<GapLine> mine = edgesOfPts(r.pts);
                for (size_t i = 0; i < mine.size(); i++) { const GapLine& e = mine[i]; float al = dot2(sub2(q, e.a), e.d); if (al < .01f || al > e.L - .01f) continue; float o = dot2(sub2(q, e.a), e.n);
                    if ((o > -.35f && o < W_ - .005f) || (o > W_ + .005f && o < W_ + .2f)) { P2 v = mul2(e.n, o - W_); size_t k = i, n = r.pts.size(); (void)n;
                        int ia = -1, ib = -1; for (size_t j = 0; j < r.pts.size(); j++) { if (len2d(sub2(r.pts[j], e.a)) < 1e-4f) ia = (int)j; if (len2d(sub2(r.pts[j], add2(e.a, mul2(e.d, e.L)))) < 1e-4f) ib = (int)j; } (void)k;
                        if (ia >= 0) r.pts[ia] = add2(r.pts[ia], v); if (ib >= 0) r.pts[ib] = add2(r.pts[ib], v); moved++; break; } } } }
        for (auto& p : r.pts) p = P(roundf(p.x * 1000) / 1000, roundf(p.z * 1000) / 1000);
        return moved;
    }
    void tidyWalls() { snapshot(); int n = 0; for (size_t i = 0; i < S().rooms.size(); i++) n += enforceGap((int)i); if (n) geom(); else if (!undo.empty()) undo.pop_back(); say(n ? "tidied " + std::to_string(n) + " corner(s) to a " + fs(S().wallT) + " m wall gap" : "every wall gap is already " + fs(S().wallT) + " m"); }
    // dragging a whole room: it settles one wall thickness away from whichever neighbours it is close to
    P2 roomMoveSnap(const std::vector<P2>& pts, int ri) const {
        const Scene& s = E->sc; float W_ = s.wallT, t = tmax(12 / zoom, .12f); struct Cd { P2 v, n; }; std::vector<Cd> cands; int fl = s.rooms[ri].floor;
        std::vector<GapLine> es = edgesOf(fl, ri), mine = edgesOfPts(pts);
        for (auto& p : pts) for (auto& e : es) { float al = dot2(sub2(p, e.a), e.d); if (al < -W_ - t || al > e.L + W_ + t) continue; float o = dot2(sub2(p, e.a), e.n); if (fabsf(o - W_) < t) cands.push_back({ mul2(e.n, W_ - o), e.n }); }
        for (size_t qi = 0; qi < s.rooms.size(); qi++) { if ((int)qi == ri || s.rooms[qi].floor != fl) continue; for (auto& q : s.rooms[qi].pts) for (auto& e : mine) { float al = dot2(sub2(q, e.a), e.d); if (al < -W_ - t || al > e.L + W_ + t) continue; float o = dot2(sub2(q, e.a), e.n); if (fabsf(o - W_) < t) cands.push_back({ mul2(e.n, o - W_), e.n }); } }
        if (cands.empty()) return P(0, 0); int b = 0; for (size_t i = 1; i < cands.size(); i++) if (len2d(cands[i].v) < len2d(cands[b].v)) b = (int)i;
        int b2 = -1; for (size_t i = 0; i < cands.size(); i++) { if (fabsf(cross2(cands[i].n, cands[b].n)) < .3f) continue; if (b2 < 0 || len2d(cands[i].v) < len2d(cands[b2].v)) b2 = (int)i; }
        return b2 >= 0 ? add2(cands[b].v, cands[b2].v) : cands[b].v;
    }
    // a new door or window lies along the nearest wall; if another room's wall runs parallel close by, it sits between them and cuts both
    // lays a door or window along the wall nearest to the segment a-b, inside that wall; width > 0 keeps that width centred on a-b.
    // Between two rooms it sits in the middle of the wall gap and cuts both walls.
    bool fitOpening(Opening& o, P2 a, P2 b, float width, float* gapOut = 0) {
        Scene& c = S(); P2 mid = mul2(add2(a, b), .5f); float best = 1.5f; P2 wa, wb; bool found = false;
        for (auto& r : c.rooms) { if (r.floor != o.floor) continue; for (size_t i = 0; i < r.pts.size(); i++) { P2 p = r.pts[i], q = r.pts[(i + 1) % r.pts.size()]; float d = segDist(mid, p, q); if (d < best) { best = d; wa = p; wb = q; found = true; } } }
        if (!found) return false;
        P2 dir = sub2(wb, wa); float L = len2d(dir); if (L < .25f) return false; dir = mul2(dir, 1 / L); P2 n = P(-dir.z, dir.x);
        float t0 = dot2(sub2(a, wa), dir), t1 = dot2(sub2(b, wa), dir); if (t0 > t1) std::swap(t0, t1);
        if (width > 0) { width = tmin(width, L); float m = clampf((t0 + t1) * .5f, width / 2, L - width / 2); t0 = m - width / 2; t1 = m + width / 2; }
        t0 = clampf(t0, 0, L); t1 = clampf(t1, 0, L); if (t1 - t0 < .2f) return false;
        float gap = 0, bestGap = c.wallT + .9f;
        for (auto& r : c.rooms) { if (r.floor != o.floor) continue; for (size_t i = 0; i < r.pts.size(); i++) { P2 p = r.pts[i], q = r.pts[(i + 1) % r.pts.size()]; P2 e = sub2(q, p); float el = len2d(e); if (el < .01f || fabsf(cross2(dir, mul2(e, 1 / el))) > .03f) continue;
            float of = dot2(sub2(p, wa), n); if (fabsf(of) < .02f || fabsf(of) > bestGap) continue; float s0 = dot2(sub2(p, wa), dir), s1 = dot2(sub2(q, wa), dir); if (tmax(s0, s1) < t0 + .05f || tmin(s0, s1) > t1 - .05f) continue; bestGap = fabsf(of); gap = of; } }
        float off = gap * .5f; o.a = add2(add2(wa, mul2(dir, t0)), mul2(n, off)); o.b = add2(add2(wa, mul2(dir, t1)), mul2(n, off));
        o.a = P(roundf(o.a.x * 100) / 100, roundf(o.a.z * 100) / 100); o.b = P(roundf(o.b.x * 100) / 100, roundf(o.b.z * 100) / 100);
        o.depth = gap != 0 ? roundf((fabsf(gap) + .3f) * 100) / 100 : (o.door ? .4f : .3f); if (gapOut) *gapOut = gap; return true;
    }
    void placeOpening(P2 a, P2 b, bool door) {
        Scene& c = S(); Opening o; o.door = door; o.floor = floor; if (door) { o.type = DOOR_TRANSITION; o.hi = 2.2f; } else { o.type = DOOR_OPEN; o.lo = 1.0f; o.hi = 2.2f; }
        float gap = 0; if (!fitOpening(o, a, b, len2d(sub2(b, a)) < .2f ? (door ? 1.0f : 1.5f) : 0, &gap)) { say("click on a wall to place a " + std::string(door ? "door" : "window")); return; }
        o.name = uniq(door ? "door" : "window"); snapshot(); c.openings.push_back(o); sel = { T_DOOR, (int)c.openings.size() - 1 }; geom(); say("new " + o.name + (gap != 0 ? " (between two rooms)" : "") + " - drag it to slide along the wall or onto another wall");
    }
    void placeAt(int t, P2 m) {
        Scene& c = S(); float e = c.elev(floor); float rh = c.roomHeightAt(floor, m);
        if (t == TOOL_BOX) { snapshot(); Box b; if (sel.t == T_BOX && valid(sel)) b = c.boxes[sel.i]; b.name = uniq(sel.t == T_BOX && valid(sel) ? b.name : "box"); b.floor = floor; b.c = snapPt(m, false); c.boxes.push_back(b); sel = { T_BOX, (int)c.boxes.size() - 1 }; geom(); say("new " + b.name); }
        if (t == TOOL_PROP) { if (propPick.empty()) { say("pick a model in the list first"); return; } snapshot(); Box b; b.model = propPick; b.mat = M_METAL; b.col = V(.75f, .3f, .7f); b.w = b.d = b.h = .3f;
            b.name = uniq(ModelLib::category(propPick)); b.floor = floor; b.c = snapPt(m, false); c.boxes.push_back(b); sel = { T_BOX, (int)c.boxes.size() - 1 }; geom(); say("new prop " + b.name + " (Q/E turns it, PgUp/PgDn lifts it)"); }
        if (t == TOOL_LIGHT) { snapshot(); Light l; l.name = uniq("light"); l.floor = floor; l.p = V(m.x, e + rh - .3f, m.z); c.lights.push_back(l); sel = { T_LIGHT, (int)c.lights.size() - 1 }; geom(); say("new " + l.name); }
        if (t == TOOL_CAM) {
            snapshot(); Cam n; n.name = uniq("cam"); n.floor = floor; n.pos = V(m.x, e + rh - .3f, m.z); int ri = c.roomAt(floor, m); P2 tg = P(m.x + 2, m.z + 2);
            if (ri >= 0) { P2 cc = centroid(c.rooms[ri].pts); if (len2d(sub2(cc, m)) > .5f) tg = cc; } n.tgt = V(tg.x, e + .9f, tg.z); n.fov = 55; c.cams.push_back(n); E->bgs.push_back(Background()); sel = { T_CAM, (int)c.cams.size() - 1 }; changed(); say("new camera " + n.name + " - Z draws its switch zone");
        }
        if (t == TOOL_SPAWN) { snapshot(); c.spawn = m; c.spawnFloor = floor; sel = { T_SPAWN, 0 }; changed(); say("spawn moved"); }
        if (t == TOOL_ENEMY) { snapshot(); Enemy z; z.name = uniq("zombie"); z.floor = floor; z.p = snapPt(m, false); P2 d = sub2(c.spawnFloor == floor ? c.spawn : centroid(c.rooms.empty() ? std::vector<P2>{ m } : c.rooms[0].pts), z.p);
            if (len2d(d) > .1f) z.yaw = atan2f(d.x, -d.z); c.enemies.push_back(z); sel = { T_ENEMY, (int)c.enemies.size() - 1 }; changed(); say("new " + z.name + " - Q/E turns it, it wakes when it sees you"); }
    }
    // ---- polygon booleans for the rectangle room tool: union (merge an overlapping rectangle into a room) and difference (cut) ----
    // Both outlines are split wherever they cross or touch, then the pieces that belong to the result are chained back into loops;
    // the largest loop is the new outline (a cut that splits a room in two keeps the bigger part).
    static std::vector<P2> polyBool(std::vector<P2> A, std::vector<P2> B, bool cut) { return polyOp(A, B, cut ? 1 : 0); }
    static float overlapArea(const std::vector<P2>& A, const std::vector<P2>& B) { std::vector<P2> i = polyOp(A, B, 2); return i.size() >= 3 ? fabsf(polyArea(i)) : 0; }
    // mode 0 union, 1 A minus B, 2 intersection
    static std::vector<P2> polyOp(std::vector<P2> A, std::vector<P2> B, int mode) {
        bool cut = mode == 1, isect = mode == 2;
        const float EPS = 2e-3f;
        if (polyArea(A) < 0) std::reverse(A.begin(), A.end()); if (polyArea(B) < 0) std::reverse(B.begin(), B.end());
        auto onEdge = [&](const std::vector<P2>& P_, P2 p, P2 dir, int* sameDir) { for (size_t i = 0; i < P_.size(); i++) { P2 a = P_[i], b = P_[(i + 1) % P_.size()]; if (segDist(p, a, b) < EPS) { P2 e = sub2(b, a); float L = len2d(e); if (L < 1e-6f) continue; e = mul2(e, 1 / L); if (fabsf(cross2(e, dir)) < .05f) { *sameDir = dot2(e, dir) > 0 ? 1 : -1; return true; } } } return false; };
        auto split = [&](const std::vector<P2>& P_, const std::vector<P2>& Q) { std::vector<std::pair<P2, P2>> segs;
            for (size_t i = 0; i < P_.size(); i++) { P2 a = P_[i], b = P_[(i + 1) % P_.size()], d = sub2(b, a); float L2 = dot2(d, d); if (L2 < 1e-8f) continue; std::vector<float> ts{ 0, 1 };
                for (size_t j = 0; j < Q.size(); j++) { P2 c = Q[j], e = sub2(Q[(j + 1) % Q.size()], c);
                    float t = dot2(sub2(c, a), d) / L2; if (t > 0 && t < 1 && segDist(c, a, b) < EPS) ts.push_back(t);   // the other outline's corner lies on this edge
                    float den = cross2(d, e); if (fabsf(den) < 1e-9f) continue; float u = cross2(sub2(c, a), e) / den, v = cross2(sub2(c, a), d) / den; if (u > 1e-5f && u < 1 - 1e-5f && v >= -1e-5f && v <= 1 + 1e-5f) ts.push_back(u); }
                std::sort(ts.begin(), ts.end()); for (size_t k = 0; k + 1 < ts.size(); k++) if (ts[k + 1] - ts[k] > 1e-6f) segs.push_back({ add2(a, mul2(d, ts[k])), add2(a, mul2(d, ts[k + 1])) }); }
            return segs; };
        std::vector<std::pair<P2, P2>> keep;
        for (auto& s : split(A, B)) { P2 mid = mul2(add2(s.first, s.second), .5f); int sd = 0; if (onEdge(B, mid, sub2(s.second, s.first), &sd)) { if (cut ? sd < 0 : sd > 0) keep.push_back(s); } else { bool in = pointInPoly(B, mid); if (isect ? in : !in) keep.push_back(s); } }
        for (auto& s : split(B, A)) { P2 mid = mul2(add2(s.first, s.second), .5f); int sd = 0; if (onEdge(A, mid, sub2(s.second, s.first), &sd)) continue; bool in = pointInPoly(A, mid); if ((cut || isect) ? in : !in) keep.push_back(cut ? std::make_pair(s.second, s.first) : s); }
        std::vector<std::vector<P2>> loops; std::vector<bool> used(keep.size(), false);
        for (size_t s0 = 0; s0 < keep.size(); s0++) { if (used[s0]) continue; std::vector<P2> L{ keep[s0].first }; used[s0] = true; P2 cur = keep[s0].second; int guard = 0;
            while (len2d(sub2(cur, L[0])) > EPS && guard++ < 10000) { int nx = -1; for (size_t k = 0; k < keep.size(); k++) if (!used[k] && len2d(sub2(keep[k].first, cur)) < EPS) { nx = (int)k; break; } if (nx < 0) break; L.push_back(cur); used[nx] = true; cur = keep[nx].second; }
            if (len2d(sub2(cur, L[0])) <= EPS && L.size() >= 3) loops.push_back(L); }
        std::vector<P2> best; float ba = 0; for (auto& L : loops) { float a = polyArea(L); if (a > ba) { ba = a; best = L; } }
        // drop corners in the middle of straight walls
        for (bool again = true; again && best.size() > 3;) { again = false; for (size_t i = 0; i < best.size(); i++) { P2 p = best[(i + best.size() - 1) % best.size()], q = best[i], r = best[(i + 1) % best.size()]; if (len2d(sub2(q, p)) < EPS || fabsf(cross2(sub2(q, p), sub2(r, q))) < 1e-5f) { best.erase(best.begin() + i); again = true; break; } } }
        for (auto& p : best) p = P(roundf(p.x * 1000) / 1000, roundf(p.z * 1000) / 1000);
        return best;
    }
    static std::vector<P2> rectPts(P2 a, P2 b, float grow = 0) { float x0 = tmin(a.x, b.x) - grow, x1 = tmax(a.x, b.x) + grow, z0 = tmin(a.z, b.z) - grow, z1 = tmax(a.z, b.z) + grow; return { P(x0, z0), P(x1, z0), P(x1, z1), P(x0, z1) }; }
    // rectangle corners snap to the grid, and each axis to any room's wall line (flush) or one wall gap outside it
    P2 snapRectPt(P2 m) const {
        if (key(VK_MENU)) return m; P2 g = P(roundf(m.x * 10) / 10, roundf(m.z * 10) / 10); float t = tmin(6 / zoom, .06f), bx = t, bz = t, W_ = E->sc.wallT;
        for (auto& r : E->sc.rooms) { if (r.floor != floor) continue; for (auto& p : r.pts) for (float o : { 0.0f, W_, -W_ }) { if (fabsf(p.x + o - m.x) < bx) { bx = fabsf(p.x + o - m.x); g.x = p.x + o; } if (fabsf(p.z + o - m.z) < bz) { bz = fabsf(p.z + o - m.z); g.z = p.z + o; } } }
        return g;
    }
    bool rectDrag = false; P2 rectA, rectB; int rectSx = 0, rectSy = 0;
    // a dragged rectangle: alone it is a new room; overlapping a room it merges into that room's outline (the one it overlaps most);
    // other rooms it overlaps get it cut out of them (plus the wall gap). Ctrl+drag cuts it out of every room instead.
    void finishRect(bool carve) {
        Scene& c = S(); std::vector<P2> R = rectPts(rectA, rectB); if (fabsf(rectA.x - rectB.x) < .3f || fabsf(rectA.z - rectB.z) < .3f) { say("too small for a room - drag a bigger rectangle"); return; }
        int prim = -1; float bestOv = .01f; std::vector<int> hits;
        for (size_t i = 0; i < c.rooms.size(); i++) { Room& r = c.rooms[i]; if (r.floor != floor || r.pts.size() < 3) continue;
            float ov = overlapArea(r.pts, R); if (ov > .01f) { hits.push_back((int)i); if (ov > bestOv) { bestOv = ov; prim = (int)i; } } }
        if (carve) {
            if (hits.empty()) { say("ctrl+drag over a room to cut that rectangle out of it"); return; } snapshot(); int n = 0, gone = 0;
            for (int i : hits) { std::vector<P2> d = polyBool(c.rooms[i].pts, R, true); if (d.size() >= 3 && fabsf(polyArea(d)) > .2f) { c.rooms[i].pts = d; n++; } else gone++; }
            if (gone) say("that cut would remove a whole room - delete it with Del instead");
            sel = { T_ROOM, hits[0] }; geom(); say("cut " + fs(fabsf(rectA.x - rectB.x)) + " x " + fs(fabsf(rectA.z - rectB.z)) + " m out of " + std::to_string(n) + " room(s)"); return;
        }
        if (prim < 0) { drawPts = R; finishRoom(); return; }
        snapshot(); Room& p = c.rooms[prim]; std::vector<P2> u = polyBool(p.pts, R, false); p.pts = u; int cutN = 0;
        for (int i : hits) { if (i == prim) continue; std::vector<P2> d = polyBool(c.rooms[i].pts, rectPts(rectA, rectB, c.wallT), true); if (d.size() >= 3 && fabsf(polyArea(d)) > .2f) { c.rooms[i].pts = d; cutN++; } }
        sel = { T_ROOM, prim }; if (!key(VK_SHIFT)) tool = TOOL_SELECT; geom();
        say("merged into " + p.name + " (" + std::to_string(p.pts.size()) + " corners)" + (cutN ? ", cut out of " + std::to_string(cutN) + " other room(s)" : ""));
    }
    void finishRoom() {
        if (drawPts.size() < 3) { say("a room needs at least 3 corners"); return; } Scene& c = S(); snapshot(); Room r; r.floor = floor; r.pts = drawPts; r.name = uniq("room");
        for (int i = (int)c.rooms.size() - 1; i >= 0; i--) if (c.rooms[i].floor == floor) { Room& q = c.rooms[i]; r.h = q.h; r.fmat = q.fmat; r.wmat = q.wmat; r.cmat = q.cmat; r.fcol = q.fcol; r.wcol = q.wcol; r.ccol = q.ccol; break; }
        c.rooms.push_back(r); drawPts.clear(); sel = { T_ROOM, (int)c.rooms.size() - 1 }; if (!key(VK_SHIFT)) tool = TOOL_SELECT; int fixed = key(VK_MENU) ? 0 : enforceGap(sel.i); geom();
        say("new room " + r.name + (fixed ? " (corners adjusted to the " + fs(c.wallT) + " m wall gap)" : "") + " - name it and add doors with the Door tool");
    }
    void newFloor() {
        Scene& c = S(); snapshot(); Floor f; float top = c.floors.empty() ? 0 : c.floors.back().elev; float hmax = 3; for (auto& r : c.rooms) if (r.floor == (int)c.floors.size() - 1) hmax = tmax(hmax, r.h);
        f.elev = roundf((top + hmax + .5f) * 10) / 10; f.name = std::to_string(c.floors.size() + 1) + "F"; if (!c.floors.empty()) { f.plan = c.floors.back().plan; f.planPPM = c.floors.back().planPPM; f.planX = c.floors.back().planX; f.planZ = c.floors.back().planZ; }
        c.floors.push_back(f); floor = (int)c.floors.size() - 1; sel = Sel(); geom(); say("new floor " + f.name + " at " + std::to_string((int)roundf(f.elev * 100)) + " cm - draw rooms with the Room tool, link stairs with a door's link field");
    }
    void deleteFloor() {
        Scene& c = S(); if (c.floors.size() < 2) { say("the last floor can't be deleted"); return; } int f = floor; bool used = false;
        for (auto& r : c.rooms) if (r.floor == f) used = true; for (auto& o : c.openings) if (o.floor == f) used = true; for (auto& b : c.boxes) if (b.floor == f) used = true; for (auto& l : c.lights) if (l.floor == f) used = true; for (auto& k : c.cams) if (k.floor == f) used = true; for (auto& e : c.enemies) if (e.floor == f) used = true;
        if (used) { say("empty the floor first (it still has objects on it)"); return; } snapshot(); c.floors.erase(c.floors.begin() + f);
        auto dec = [&](int& x) { if (x > f) x--; }; for (auto& r : c.rooms) dec(r.floor); for (auto& o : c.openings) dec(o.floor); for (auto& b : c.boxes) dec(b.floor); for (auto& l : c.lights) dec(l.floor); for (auto& k : c.cams) dec(k.floor); for (auto& e : c.enemies) dec(e.floor); dec(c.spawnFloor); if (c.spawnFloor == f && f >= (int)c.floors.size()) c.spawnFloor = (int)c.floors.size() - 1;
        floor = tclamp(f - 1, 0, (int)c.floors.size() - 1); sel = Sel(); geom(); say("floor deleted");
    }
    void choosePlan() {
        char file[MAX_PATH] = { 0 }; OPENFILENAMEA o = {}; o.lStructSize = sizeof o; o.lpstrFilter = "Images\0*.png;*.jpg;*.jpeg;*.bmp;*.gif;*.tif\0All files\0*.*\0"; o.lpstrFile = file; o.nMaxFile = MAX_PATH; o.Flags = OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;
        if (!GetOpenFileNameA(&o)) return; std::string p = file, d = sceneDir(); char full[MAX_PATH]; if (GetFullPathNameA(d.empty() ? "." : d.c_str(), MAX_PATH, full, 0)) { std::string fd = full; if (fd.back() != '\\') fd += '\\'; if (p.size() > fd.size() && _strnicmp(p.c_str(), fd.c_str(), fd.size()) == 0) p = p.substr(fd.size()); }
        snapshot(); S().floors[floor].plan = p; plans.erase(p); changed(); say("plan image for " + S().floors[floor].name + ": " + p + " (set its px/m with nothing selected)");
    }

    // ---- property list for the selection (or the current floor when nothing is selected) ----
    static std::string fs(float v) { char b[32]; return Scene::f2(v, b); }
    static std::string fs2(float a, float b) { return fs(a) + " " + fs(b); }
    static std::string fs3(vec3 v) { return fs(v.x) + " " + fs(v.y) + " " + fs(v.z); }
    static bool nums(const std::string& s, float* o, int n) { std::vector<Tok> t = tokenize(s); if ((int)t.size() < n) return false; for (int i = 0; i < n; i++) { if (!isNum(t[i]) && !isdigit((u8)t[i].s[0])) return false; o[i] = (float)atof(t[i].s.c_str()); } return true; }
    void buildFields() {
        fields.clear(); Scene& c = S(); auto F = [&](const char* l, const std::string& v, std::function<void(const std::string&)> set, bool geo = false) { Field f; f.label = l; f.val = v; f.set = set; f.geo = geo; fields.push_back(f); return &fields.back(); };
        auto C = [&](const char* l, const std::string& v, std::function<void(int)> cyc, bool geo = true) { Field f; f.label = l; f.val = v; f.cycle = cyc; f.geo = geo; fields.push_back(f); };
        auto R = [&](const char* l, const std::string& v) { Field f; f.label = l; f.val = v; f.ro = true; fields.push_back(f); };
        auto num1 = [](float& x, float lo, float hi) { return [&x, lo, hi](const std::string& s) { float v; if (nums(s, &v, 1)) x = clampf(v, lo, hi); }; };
        auto col3 = [](vec3& x) { return [&x](const std::string& s) { float v[3]; if (nums(s, v, 3)) x = V(clampf(v[0], 0, 4), clampf(v[1], 0, 4), clampf(v[2], 0, 4)); }; };
        auto matC = [](int& m) { return [&m](int d) { m = (m + d + M_COUNT) % M_COUNT; }; };
        // numeric cells: typed or scrolled (wheel step; shift x10, ctrl x0.1)
        auto NF = [&](const char* l, const char* sub, std::function<float()> get, std::function<void(float)> put, float step, bool row = false, bool geo = true) { Field f; f.label = l; f.sub = sub; f.sameRow = row; f.geo = geo; f.val = fs(get());
            f.set = [put](const std::string& s) { float v; if (nums(s, &v, 1)) put(v); }; f.wheel = [get, put, step](float d) { put(roundf((get() + d * step) * 1000) / 1000); }; fields.push_back(f); };
        auto NR = [&](const char* l, const char* sub, float& x, float step, float lo, float hi, bool row = false, bool geo = true) { NF(l, sub, [&x] { return x; }, [&x, lo, hi](float v) { x = clampf(v, lo, hi); }, step, row, geo); };
        auto NC = [&](const char* l, vec3& c3) { NR(l, "r", c3.x, .05f, 0, 4); NR(l, "g", c3.y, .05f, 0, 4, true); NR(l, "b", c3.z, .05f, 0, 4, true); };
        auto deg = [&](const char* l, float& rad, bool geo) { NF(l, "", [&rad] { return roundf(rad * 180 / PI); }, [&rad](float v) { rad = wrapAngle(v * PI / 180); }, 5, false, geo); };
        int sf = valid(sel) ? sel.t : T_NONE; int i = sel.i;
        if (tool == TOOL_PAINT) {   // the brush instead of the selection
            C("preset", PAINT_PRESETS[paintPreset].name, [this](int d) { paintPreset = (paintPreset + d + PAINT_NPRESET) % PAINT_NPRESET; const PaintPreset& p = PAINT_PRESETS[paintPreset]; paintCol = V(p.r, p.g, p.b); }, false);
            NR("colour (1 = as is)", "r", paintCol.x, .05f, 0, 2, false, false); NR("colour (1 = as is)", "g", paintCol.y, .05f, 0, 2, true, false); NR("colour (1 = as is)", "b", paintCol.z, .05f, 0, 2, true, false);
            NR("radius (m)", "", paintR, .05f, .15f, 4, false, false); NR("strength", "", paintAmt, .05f, .02f, 1, false, false);
            R("painted", std::to_string(c.paint.size()) + " lattice points (25 cm)");
            C("clear", "click: wipe this floor's paint", [this](int) { clearFloorPaint(); }, false);
            R("how", "drag in the camera view (any surface) or on the map (floors, tops); shift = clean, alt = pick colour, [ ] size");
            return;
        }
        auto floorF = [&](int& fl, std::function<void(float)> moveY) { Field f; f.label = "floor"; f.val = c.floors[tclamp(fl, 0, (int)c.floors.size() - 1)].name; f.geo = true;
            f.cycle = [this, &fl, moveY](int d) { Scene& s = S(); int n = (fl + d + (int)s.floors.size()) % (int)s.floors.size(); float dy = s.elev(n) - s.elev(fl); fl = n; if (moveY) moveY(dy); floor = n; }; fields.push_back(f); };
        if (sf == T_NONE) {
            Floor& f = c.floors[floor]; F("floor name", f.name, [&f](const std::string& s) { if (!s.empty()) f.name = s; });
            NF("elevation", "", [&f] { return f.elev; }, [this, &f](float v) { float d = v - f.elev; int fi = (int)(&f - &S().floors[0]); f.elev = v; for (auto& l : S().lights) if (l.floor == fi) l.p.y += d; for (auto& k : S().cams) if (k.floor == fi) { k.pos.y += d; k.tgt.y += d; } }, .1f);
            F("plan image", f.plan.empty() ? "(none: ctrl+I)" : f.plan, [this, &f](const std::string& s) { f.plan = s == "(none: ctrl+I)" ? "" : s; plans.erase(s); });
            NF("wall gap (all)", "", [&c] { return c.wallT; }, [this, &c](float v) { c.wallT = clampf(v, .05f, 2); say("wall gap " + fs(c.wallT) + " m - ctrl+T tidies existing rooms to it"); }, .05f, false, false);
            NR("plan px/m", "", f.planPPM, 1, 1, 10000, false, false); NR("plan x z", "x", f.planX, .1f, -1e4f, 1e4f, false, false); NR("plan x z", "z", f.planZ, .1f, -1e4f, 1e4f, true, false);
            NF("default fog start end (m)", "start", [&c] { return c.fogNear; }, [&c](float v) { c.fogNear = clampf(v, 0, tmax(c.fogFar - .1f, 0.0f)); }, .25f, false, false);
            NF("default fog start end (m)", "end", [&c] { return c.fogFar; }, [&c](float v) { c.fogFar = clampf(v, c.fogNear + .1f, 500); }, .25f, true, false);
            NR("default fog colour", "r", c.fogCol.x, .05f, 0, 1, false, false); NR("default fog colour", "g", c.fogCol.y, .05f, 0, 1, true, false); NR("default fog colour", "b", c.fogCol.z, .05f, 0, 1, true, false);
            int nr = 0, nd = 0, nb = 0; for (auto& r : c.rooms) nr += r.floor == floor; for (auto& o : c.openings) nd += o.floor == floor; for (auto& b : c.boxes) nb += b.floor == floor;
            R("contents", std::to_string(nr) + " rooms, " + std::to_string(nd) + " doors/windows, " + std::to_string(nb) + " boxes");
            F("description", f.desc, [&f](const std::string& s) { f.desc = s; })->multi = true;
        } else if (sf == T_ROOM) {
            Room& r = c.rooms[i]; F("name", r.name, [this, &r](const std::string& s) { if (!s.empty()) r.name = s; });
            floorF(r.floor, nullptr);
            // the outline's bounding box: moving it moves every corner, resizing stretches the corners from its low corner
            auto bb = [&r](float& x0, float& z0, float& x1, float& z1) { x0 = z0 = 1e9f; x1 = z1 = -1e9f; for (auto& p : r.pts) { x0 = tmin(x0, p.x); x1 = tmax(x1, p.x); z0 = tmin(z0, p.z); z1 = tmax(z1, p.z); } };
            auto bget = [bb](int w) { return [bb, w] { float a, b, c_, d; bb(a, b, c_, d); return w == 0 ? a : w == 1 ? b : w == 2 ? c_ - a : d - b; }; };
            NF("position x z", "x", bget(0), [&r, bb](float v) { float a, b, c_, d; bb(a, b, c_, d); for (auto& p : r.pts) p.x += v - a; }, .1f);
            NF("position x z", "z", bget(1), [&r, bb](float v) { float a, b, c_, d; bb(a, b, c_, d); for (auto& p : r.pts) p.z += v - b; }, .1f, true);
            NF("size w d h", "w", bget(2), [&r, bb](float v) { float a, b, c_, d; bb(a, b, c_, d); float s = clampf(v, .3f, 200) / tmax(c_ - a, .01f); for (auto& p : r.pts) p.x = a + (p.x - a) * s; }, .1f);
            NF("size w d h", "d", bget(3), [&r, bb](float v) { float a, b, c_, d; bb(a, b, c_, d); float s = clampf(v, .3f, 200) / tmax(d - b, .01f); for (auto& p : r.pts) p.z = b + (p.z - b) * s; }, .1f, true);
            NR("size w d h", "h", r.h, .1f, .5f, 30, true);
            C("floor material", MAT_NAMES[r.fmat], matC(r.fmat)); NC("floor colour", r.fcol);
            C("wall material", MAT_NAMES[r.wmat], matC(r.wmat)); NC("wall colour", r.wcol);
            C("roof", r.sky ? "open night sky (rain)" : "ceiling", [&r](int) { r.sky = !r.sky; });
            if (!r.sky) { C("ceiling material", MAT_NAMES[r.cmat], matC(r.cmat)); NC("ceiling colour", r.ccol); }
            // distance fog, applied live over the baked picture too - no rebake needed
            C("fog", r.fog ? "own (this room)" : "scene default", [&r, &c](int) { r.fog = !r.fog; if (r.fog && r.fogFar <= r.fogNear) { r.fogNear = c.fogNear; r.fogFar = c.fogFar; } }, false);
            if (r.fog) {
                NF("fog start end (m)", "start", [&r] { return r.fogNear; }, [&r](float v) { r.fogNear = clampf(v, 0, tmax(r.fogFar - .1f, 0.0f)); }, .25f, false, false);
                NF("fog start end (m)", "end", [&r] { return r.fogFar; }, [&r](float v) { r.fogFar = clampf(v, r.fogNear + .1f, 500); }, .25f, true, false);
                NR("fog colour", "r", r.fogCol.x, .05f, 0, 1, false, false); NR("fog colour", "g", r.fogCol.y, .05f, 0, 1, true, false); NR("fog colour", "b", r.fogCol.z, .05f, 0, 1, true, false);
            }
            char b[96]; snprintf(b, sizeof b, "%d corners, %.1f m2 (drag the white dots)", (int)r.pts.size(), fabsf(polyArea(r.pts))); R("shape", b);
            F("description", r.desc, [&r](const std::string& s) { r.desc = s; })->multi = true;
        } else if (sf == T_DOOR) {
            Opening& o = c.openings[i]; F("name", o.name, [&o](const std::string& s) { if (!s.empty()) o.name = s; });
            C("kind", o.door ? "door" : "window", [&o](int) { o.door = !o.door; if (o.door) { o.lo = 0; o.type = DOOR_TRANSITION; } else { o.lo = 1; o.type = DOOR_OPEN; } });
            if (o.door) { C("type", o.type == DOOR_OPEN ? "open doorway" : "transition door", [&o](int) { o.type = o.type == DOOR_OPEN ? DOOR_TRANSITION : DOOR_OPEN; });
                if (o.type == DOOR_TRANSITION) C("swing (Q/E)", swingLabel(o), [&o](int d) { cycleSwing(o, d); }, false);
                F("link to door", o.link.empty() ? "(other side)" : o.link, [this, &o](const std::string& s) { o.link = (s == "(other side)" || s == "-") ? "" : s; if (!o.link.empty() && S().doorByName(o.link) < 0) say("no door is called " + o.link + " (yet)"); }); }
            if (!o.door) {
                C("glass", o.glass ? "a pane of glass (shines in the flashlight)" : "none - an open hole", [&o](int) { o.glass = !o.glass; }, false);
                if (o.glass) {
                    static const char* GN[] = { "grey-blue", "clear", "green", "amber", "red", "frosted", "black" };
                    static const float GC[][3] = { { .22f, .30f, .34f }, { .55f, .62f, .66f }, { .16f, .34f, .22f }, { .62f, .40f, .10f }, { .55f, .08f, .06f }, { .70f, .72f, .74f }, { .04f, .04f, .05f } };
                    int cur = -1; for (int k = 0; k < 7; k++) if (fabsf(o.tint.x - GC[k][0]) < .01f && fabsf(o.tint.y - GC[k][1]) < .01f && fabsf(o.tint.z - GC[k][2]) < .01f) cur = k;
                    C("glass colour", cur >= 0 ? GN[cur] : "custom", [&o, cur](int d) { int k = ((cur < 0 ? 0 : cur + d) % 7 + 7) % 7; o.tint = V(GC[k][0], GC[k][1], GC[k][2]); }, false);
                    NR("glass r g b", "r", o.tint.x, .02f, 0, 1, false, false); NR("glass r g b", "g", o.tint.y, .02f, 0, 1, true, false); NR("glass r g b", "b", o.tint.z, .02f, 0, 1, true, false);
                }
            }
            floorF(o.floor, nullptr);
            // centre and width along the wall, plus the raw ends
            NF("centre x z", "x", [&o] { return (o.a.x + o.b.x) * .5f; }, [&o](float v) { float d = v - (o.a.x + o.b.x) * .5f; o.a.x += d; o.b.x += d; }, .1f);
            NF("centre x z", "z", [&o] { return (o.a.z + o.b.z) * .5f; }, [&o](float v) { float d = v - (o.a.z + o.b.z) * .5f; o.a.z += d; o.b.z += d; }, .1f, true);
            NF("width", "", [&o] { return len2d(sub2(o.b, o.a)); }, [&o](float v) { P2 m = mul2(add2(o.a, o.b), .5f), d = sub2(o.b, o.a); float L = len2d(d); if (L < 1e-4f) return; d = mul2(d, clampf(v, .2f, 30) * .5f / L); o.a = sub2(m, d); o.b = add2(m, d); }, .1f);
            NR("end A x z", "x", o.a.x, .1f, -1e4f, 1e4f); NR("end A x z", "z", o.a.z, .1f, -1e4f, 1e4f, true);
            NR("end B x z", "x", o.b.x, .1f, -1e4f, 1e4f); NR("end B x z", "z", o.b.z, .1f, -1e4f, 1e4f, true);
            if (!o.door) { NR("sill top depth", "sill", o.lo, .1f, 0, 20); NR("sill top depth", "top", o.hi, .1f, .3f, 30, true); }
            else NR("top depth", "top", o.hi, .1f, .3f, 30);
            NR(o.door ? "top depth" : "sill top depth", "depth", o.depth, .05f, .05f, 3, true);
            F("description", o.desc, [&o](const std::string& s) { o.desc = s; })->multi = true;
        } else if (sf == T_BOX) {
            Box& b = c.boxes[i]; F("name", b.name, [&b](const std::string& s) { if (!s.empty()) b.name = s; }); floorF(b.floor, nullptr);
            NR("position x y z", "x", b.c.x, .1f, -1e4f, 1e4f); NR("position x y z", "y", b.y, .05f, -5, 30, true); NR("position x y z", "z", b.c.z, .1f, -1e4f, 1e4f, true);
            if (!b.model.empty()) {   // a prop: the model sets its size
                C("model", b.model, [this, &b](int d) { if (!propScanned) { g_models.scan(); propScanned = true; } auto& fl = g_models.files; if (fl.empty()) return; int k = 0; for (size_t j = 0; j < fl.size(); j++) if (fl[j] == b.model) k = (int)j; b.model = fl[(k + d + (int)fl.size()) % fl.size()]; propPick = b.model; propCat = -1; });
                NR("scale", "", b.scale, .05f, .01f, 100);
                const Model* md = g_models.get(b.model); char sb[96]; snprintf(sb, sizeof sb, "%.2f x %.2f x %.2f m%s", b.w, b.d, b.h, md && md->ok ? "" : " (model missing: pink box)"); R("size w d h", sb);
            } else {
            NR("size w d h", "w", b.w, .05f, .02f, 50); NR("size w d h", "d", b.d, .05f, .02f, 50, true); NR("size w d h", "h", b.h, .05f, .02f, 50, true); }
            NF("rotation", "", [&b] { return b.yaw; }, [&b](float v) { b.yaw = fmodf(fmodf(v, 360) + 360, 360); }, 5);
            if (b.model.empty()) { C("material", MAT_NAMES[b.mat], matC(b.mat)); NC("colour", b.col); }
            C("investigate", b.pickup ? "item - picked up (drawn live, not baked)" : "looked at", [&b](int) { b.pickup = !b.pickup; });
            F("look line", b.look, [&b](const std::string& s) { b.look = s; })->multi = true;
            F("description", b.desc, [&b](const std::string& s) { b.desc = s; })->multi = true;
        } else if (sf == T_LIGHT) {
            Light& l = c.lights[i]; float e = c.elev(l.floor); F("name", l.name, [&l](const std::string& s) { if (!s.empty()) l.name = s; });
            floorF(l.floor, [&l](float dy) { l.p.y += dy; });
            NR("position x y z", "x", l.p.x, .1f, -1e4f, 1e4f); NF("position x y z", "y", [&l, e] { return l.p.y - e; }, [&l, e](float v) { l.p.y = e + v; }, .1f, true); NR("position x y z", "z", l.p.z, .1f, -1e4f, 1e4f, true);
            C("kind", l.sentry ? "watchtower searchlight (live, laser sight)" : "lamp (baked)", [&l](int) { l.sentry = !l.sentry; });
            if (l.sentry) { NR("aims / siren / fires within (m)", "aim", l.aimD, 1, 1, 300, false, false); NR("aims / siren / fires within (m)", "siren", l.warnD, 1, 1, 300, true, false); NR("aims / siren / fires within (m)", "fire", l.killD, 1, 0, 300, true, false);
                C("sweeps (when not locked on)", l.scan.empty() ? "anywhere it can reach" : "zone of camera " + l.scan, [this, &l](int d) {   // cycles through the cameras with a zone on its floor
                    std::vector<std::string> o{ "" }; for (auto& k : S().cams) if (k.floor == l.floor && k.zone.size() >= 3) o.push_back(k.name);
                    int at = 0; for (size_t i = 0; i < o.size(); i++) if (o[i] == l.scan) at = (int)i; l.scan = o[(at + (d < 0 ? -1 : 1) + o.size()) % o.size()]; });
                F("cone shown in cameras (blank: all)", l.cones, [&l](const std::string& s) { l.cones = s; }); }
            else { NC("colour", l.col); NR("radius power", "radius", l.radius, .25f, .5f, 60); NR("radius power", "power", l.power, .1f, 0, 20, true); }
            F("description", l.desc, [&l](const std::string& s) { l.desc = s; })->multi = true;
        } else if (sf == T_CAM) {
            Cam& k = c.cams[i]; float e = c.elev(k.floor); F("name", k.name, [this, &k](const std::string& s) { if (!s.empty() && s != k.name) { k.name = s; E->loadBgs(); } });
            floorF(k.floor, [&k](float dy) { k.pos.y += dy; k.tgt.y += dy; });
            NR("position x y z", "x", k.pos.x, .1f, -1e4f, 1e4f, false, false); NF("position x y z", "y", [&k, e] { return k.pos.y - e; }, [&k, e](float v) { k.pos.y = e + v; }, .1f, true, false); NR("position x y z", "z", k.pos.z, .1f, -1e4f, 1e4f, true, false);
            NR("looks at x y z", "x", k.tgt.x, .1f, -1e4f, 1e4f, false, false); NF("looks at x y z", "y", [&k, e] { return k.tgt.y - e; }, [&k, e](float v) { k.tgt.y = e + v; }, .1f, true, false); NR("looks at x y z", "z", k.tgt.z, .1f, -1e4f, 1e4f, true, false);
            NR("field of view", "", k.fov, 1, 10, 120, false, false); R("switch zone", k.zone.empty() ? "none - switches by visibility (Z to draw)" : std::to_string(k.zone.size()) + " points (Z to redraw, X to clear)");
            R("background", E->fresh(i) ? "baked" : "not baked - B bakes"); F("description", k.desc, [&k](const std::string& s) { k.desc = s; })->multi = true;
        } else if (sf == T_SPAWN) {
            NR("position x z", "x", c.spawn.x, .1f, -1e4f, 1e4f, false, false); NR("position x z", "z", c.spawn.z, .1f, -1e4f, 1e4f, true, false);
            deg("facing (deg)", c.spawnYaw, false);
            floorF(c.spawnFloor, nullptr);
        } else if (sf == T_ENEMY) {
            Enemy& z = c.enemies[i]; F("name", z.name, [&z](const std::string& s) { if (!s.empty()) z.name = s; }); C("look", z.kind == "zombie" ? std::string("zombie (") + ZK_NAMES[zombieKind(z.kind, (int)i)] + ", by order)" : z.kind, [&z](int d) { int k = 0; for (int q = 0; q < ZK_ALL; q++) if (z.kind == ZK_NAMES[q]) k = q + 1; k = ((k + d) % (ZK_ALL + 1) + ZK_ALL + 1) % (ZK_ALL + 1); z.kind = k == 0 ? std::string("zombie") : std::string(ZK_NAMES[k - 1]); }, false);
            floorF(z.floor, nullptr);
            NR("position x z", "x", z.p.x, .1f, -1e4f, 1e4f, false, false); NR("position x z", "z", z.p.z, .1f, -1e4f, 1e4f, true, false);
            deg("facing (deg)", z.yaw, false);
            NF("shots to kill", "", [&z] { return (float)z.hp; }, [&z](float v) { z.hp = tclamp((int)lroundf(v), 1, 99); }, 1, false, false);
            // the three awareness rings (kept in order: sense <= quiet <= loud)
            NF("aware rings (m)", "always", [&z] { return z.senseR; }, [&z](float v) { z.senseR = clampf(v, 0, 200); z.quietR = tmax(z.quietR, z.senseR); z.loudR = tmax(z.loudR, z.quietR); }, .5f, false, false);
            NF("aware rings (m)", "run", [&z] { return z.quietR; }, [&z](float v) { z.quietR = clampf(v, 0, 200); z.senseR = tmin(z.senseR, z.quietR); z.loudR = tmax(z.loudR, z.quietR); }, .5f, true, false);
            NF("aware rings (m)", "loud", [&z] { return z.loudR; }, [&z](float v) { z.loudR = clampf(v, 0, 200); z.quietR = tmin(z.quietR, z.loudR); z.senseR = tmin(z.senseR, z.quietR); }, .5f, true, false);
            { std::string ty = ZK_NAMES[zombieKind(z.kind, (int)i)]; Scene* cs = &c;   /* shared by every enemy of this type */
              std::string lb = "speed (all " + ty + "s)"; NF(lb.c_str(), "x", [cs, ty] { return cs->speedOf(ty); }, [cs, ty](float v) { v = clampf(v, .1f, 5); if (fabsf(v - 1) < .001f) cs->mobSpeed.erase(ty); else cs->mobSpeed[ty] = v; }, .05f, false, false);
              std::string lt = "turning (all " + ty + "s)"; NF(lt.c_str(), "x", [cs, ty] { return cs->turnOf(ty); }, [cs, ty](float v) { v = clampf(v, .1f, 10); if (fabsf(v - 1) < .001f) cs->mobTurn.erase(ty); else cs->mobTurn[ty] = v; }, .1f, false, false);
              /* stun: the threshold is rolled between min and max per spawn (and after each stun); the buildup drains per second */
              std::string ls = "stun (all " + ty + "s)";
              NF(ls.c_str(), "min", [cs, ty] { return cs->stunOf(ty).mn; }, [cs, ty](float v) { auto s = cs->stunOf(ty); s.mn = v; s.mx = tmax(s.mx, v); cs->setStun(ty, s); }, .5f, false, false);
              NF(ls.c_str(), "max", [cs, ty] { return cs->stunOf(ty).mx; }, [cs, ty](float v) { auto s = cs->stunOf(ty); s.mx = v; s.mn = tmin(s.mn, v); cs->setStun(ty, s); }, .5f, true, false);
              NF(ls.c_str(), "drain/s", [cs, ty] { return cs->stunOf(ty).decay; }, [cs, ty](float v) { auto s = cs->stunOf(ty); s.decay = v; cs->setStun(ty, s); }, .1f, true, false); }
            F("description", z.desc, [&z](const std::string& s) { z.desc = s; })->multi = true;
        }
    }
    void commitEdit() {
        if (editField < 0) return; int k = editField; editField = -1; if (editSel != sel) return; buildFields(); if (k >= (int)fields.size() || !fields[k].set) return;
        if (editBuf == fields[k].val) return; snapshot(); fields[k].set(editBuf); if (fields[k].geo) geom(); else changed();
    }
    void beginEdit(int k) { if (k < 0 || k >= (int)fields.size() || fields[k].ro || !fields[k].set) return; editField = k; editSel = sel; editBuf = fields[k].val; if (editBuf.size() && editBuf[0] == '(') editBuf.clear(); editAll = true; }
    // more: the rest of a multi-selection (shift+click adds or drops one); sel stays the one the panel shows
    std::vector<Sel> more;
    bool isSel(int t, int i) const { if (sel.t == t && sel.i == i) return true; for (auto& m : more) if (m.t == t && m.i == i) return true; return false; }
    void toggleMore(Sel p) {
        if (!valid(p)) return; if (p == sel) { if (!more.empty()) { sel = more.back(); more.pop_back(); } else sel = Sel(); return; }
        for (size_t k = 0; k < more.size(); k++) if (more[k] == p) { more.erase(more.begin() + k); return; }
        if (!valid(sel)) { select(p); return; } more.push_back(p); say(std::to_string(more.size() + 1) + " selected - Del removes them all");
    }
    void select(Sel s) { if (editField >= 0) commitEdit(); more.clear(); sel = s; zoneEdit = false; if (s.t == T_ROOM) { roomShown = s.i; if (!roomWinClosedByUser) roomWin = true; } }

    // ---- drawing helpers ----
    bool button(Canvas& cv, int x, int y, int w, const char* label, bool on, bool consume = true) {
        int h = 18; bool over = g_in.mx >= x && g_in.mx < x + w && g_in.my >= y && g_in.my < y + h; cv.fill(x, y, w, h, on ? RGBc(90, 110, 150) : over ? RGBc(62, 66, 78) : RGBc(46, 49, 58)); cv.frame(x, y, w, h, on ? RGBc(160, 190, 255) : RGBc(80, 84, 96));
        cv.text(x + (w - Canvas::textW(label)) / 2, y + 4, label, on ? RGBc(255, 255, 255) : RGBc(215, 218, 225)); return over && g_in.lbHit && consume;
    }
    static std::vector<std::string> wrap(const std::string& s, int wmax) {
        std::vector<std::string> out; std::string line, word; auto flush = [&]() { if (line.empty()) return; out.push_back(line); line.clear(); };
        for (size_t i = 0; i <= s.size(); i++) { char ch = i < s.size() ? s[i] : ' '; if (ch == ' ') { if (word.empty()) continue; std::string t = line.empty() ? word : line + " " + word; if (Canvas::textW(t.c_str()) > wmax && !line.empty()) { flush(); line = word; } else line = t; word.clear(); } else word += ch; }
        flush(); if (out.empty()) out.push_back(""); return out;
    }
    void textClip(Canvas& cv, int x, int y, const std::string& s, int wmax, u32 c) { std::string t = s; if (Canvas::textW(t.c_str()) > wmax) { while (!t.empty() && Canvas::textW((t + "...").c_str()) > wmax) t.pop_back(); t += "..."; } cv.text(x, y, t.c_str(), c); }
    void dline(Canvas& cv, P2 a, P2 b, u32 c, int thick = 1, int alpha = 255) { for (int k = 0; k < thick; k++) for (int j = 0; j < thick; j++) cv.line((int)a.x + k - thick / 2, (int)a.z + j - thick / 2, (int)b.x + k - thick / 2, (int)b.z + j - thick / 2, c, alpha); }

    // ---- vertex paint (tool 0): a soft brush on the scene's paint lattice; the mesh's vertex colours follow at once,
    // the baked backgrounds go stale until rebaked ----
    vec3 paintCol = V(.5f, .46f, .4f); float paintR = .6f, paintAmt = .5f, edDt = 1 / 60.0f; int paintPreset = 0; bool painting = false, paintDirty = false, paintMapHover = false;
    bool paintPvHover = false; vec3 paintHitP, paintHitN; int paintDabs = 0;
    // the floor (or a box top) under a map position: a ray straight down from just under the ceiling
    bool floorHit(P2 m, vec3& p, vec3& n) const {
        const Scene& s = E->sc; int r = s.roomAt(floor, m); if (r < 0) return false; float e = s.elev(floor); vec3 o = V(m.x, e + s.rooms[r].h - .03f, m.z); float t = 60; int ti = s.bvh.hit(o, V(0, -1, 0), t);
        if (ti < 0) return false; p = o + V(0, -t, 0); n = s.faces[s.bvh.tris[ti].face].nrm; if (n.y < 0) n = n * -1.0f; return true;
    }
    void dabAt(vec3 p, vec3 n) {
        Scene& s = S(); if (key(VK_MENU)) { if (g_in.lbHit || g_rin.lbHit) { paintCol = s.paintAt(p); paintPreset = 0; say("picked colour " + fs3(paintCol)); } return; }
        if (!painting) { snapshot(); painting = true; paintDirty = false; }
        int ch = s.brush(p, n, paintR, key(VK_SHIFT) ? V(1, 1, 1) : paintCol, clampf(paintAmt * edDt * 9, .01f, 1)); paintDabs++;
        if (ch) { E->wm.repaint(s, p, paintR); paintDirty = true; }
    }
    void endPaint() { if (!painting) return; painting = false; if (paintDirty) { S().rehash(); changed(); say("painted - B rebakes the backgrounds with it"); } else if (!undo.empty()) undo.pop_back(); paintDirty = false; }
    void clearFloorPaint() {
        Scene& s = S(); float e0 = s.elev(floor) - .3f, e1 = s.elev(floor) + 3; for (auto& r : s.rooms) if (r.floor == floor) e1 = tmax(e1, s.elev(floor) + r.h + .3f);
        snapshot(); int n = 0; for (auto it = s.paint.begin(); it != s.paint.end();) { int i, j, k; Scene::punkey(it->first, i, j, k); float y = j * Scene::PCELL; if (y >= e0 && y <= e1) { it = s.paint.erase(it); n++; } else ++it; }
        E->wm.repaint(s); s.rehash(); changed(); say("wiped " + std::to_string(n) + " painted points on " + s.floors[floor].name);
    }
    // the brush outline on a surface, seen through a camera
    void brushRing(Canvas& cv, const psx::Gte& g, vec3 p, vec3 n, int ox, int oy, int sc_) {
        vec3 t = fabsf(n.y) < .9f ? norm(cross(n, V(0, 1, 0))) : V(1, 0, 0), b = cross(n, t); float lx = 0, ly = 0; bool lok = false;
        for (int i = 0; i <= 32; i++) { float a = i * 2 * PI / 32; vec3 q = p + n * .02f + (t * cosf(a) + b * sinf(a)) * paintR; float x, y, z; bool ok = g.project(q, x, y, z);
            if (ok && lok) cv.line(ox + (int)(lx * sc_), oy + (int)(ly * sc_), ox + (int)(x * sc_), oy + (int)(y * sc_), key(VK_SHIFT) ? RGBc(200, 220, 255) : RGBc(255, 230, 90)); lx = x; ly = y; lok = ok; }
    }

    // ---- the side view: a small elevation of the focused room inside the map, where things are raised and lowered ----
    bool sideOn = true; int sideAxis = 0; int sx0 = 0, sy0 = 0, sw_ = 0, sh_ = 0; float sk = 30, sHC = 0, sBase = 0;
    int sideDrag = 0, sidePart = 0, sideStartY = 0; float sideO1 = 0, sideO2 = 0; bool sideMoved = false; Sel sideHov; int sideHovPart = -1;
    struct SideItem { Sel s; int part; float h0, h1, y0, y1; bool point; u32 col; };
    float sideH(P2 p) const { return sideAxis ? p.z : p.x; }
    int SX(float h) const { return sx0 + sw_ / 2 + (int)lroundf((h - sHC) * sk); }
    int SY(float y) const { return sy0 + sh_ - 8 - (int)lroundf((y - sBase) * sk); }
    void sideRect() { sw_ = tclamp((int)(mapW * .42f), 260, 460); sh_ = 200; sx0 = mapW - sw_ - 8; sy0 = H - sh_ - 26; }
    bool inSide(int x, int y) const { return sideOn && x >= sx0 && x < sx0 + sw_ && y >= sy0 && y < sy0 + sh_; }
    int focusRoom() const {
        const Scene& s = E->sc; if (sel.t == T_ROOM && valid(sel)) return sel.i;
        if (sel.t == T_DOOR && valid(sel)) return sel.i < (int)s.doorRoom.size() ? s.doorRoom[sel.i] : -1;
        if (valid(sel) && objFloor(sel) == floor) return s.roomAt(floor, objPos(sel)); return -1;
    }
    static bool onRoomEdge(const Opening& o, const Room& r) { P2 mid = mul2(add2(o.a, o.b), .5f); for (size_t i = 0; i < r.pts.size(); i++) if (segDist(mid, r.pts[i], r.pts[(i + 1) % r.pts.size()]) < o.depth * .5f + .05f) return true; return false; }
    std::vector<SideItem> sideItems(int fr) const {
        const Scene& s = E->sc; std::vector<SideItem> v; float E0 = s.elev(floor); auto inR = [&](P2 p) { return fr < 0 || pointInPoly(s.rooms[fr].pts, p); };
        auto ext = [&](const std::vector<P2>& ps, float& a, float& b) { a = 1e9f; b = -1e9f; for (auto& p : ps) { a = tmin(a, sideH(p)); b = tmax(b, sideH(p)); } };
        for (size_t i = 0; i < s.rooms.size(); i++) { const Room& r = s.rooms[i]; if (r.floor != floor || (fr >= 0 && (int)i != fr) || r.pts.empty()) continue; float a, b; ext(r.pts, a, b); v.push_back({ { T_ROOM, (int)i }, 0, a, b, E0, E0 + r.h, false, RGBc(150, 160, 185) }); }
        for (size_t i = 0; i < s.boxes.size(); i++) { const Box& b = s.boxes[i]; if (b.floor != floor || !inR(b.c)) continue; float a, c; ext(boxCorners(b), a, c); v.push_back({ { T_BOX, (int)i }, 0, a, c, E0 + b.y, E0 + b.y + b.h, false, rgbf(V(tmin(1.0f, b.col.x), tmin(1.0f, b.col.y), tmin(1.0f, b.col.z))) }); }
        for (size_t i = 0; i < s.openings.size(); i++) { const Opening& o = s.openings[i]; if (o.floor != floor || (fr >= 0 && !onRoomEdge(o, s.rooms[fr]))) continue; float a = tmin(sideH(o.a), sideH(o.b)), b = tmax(sideH(o.a), sideH(o.b)); if (b - a < .12f) { float m = (a + b) * .5f; a = m - .06f; b = m + .06f; }
            v.push_back({ { T_DOOR, (int)i }, 0, a, b, E0 + o.lo, E0 + o.hi, false, !o.door ? RGBc(90, 200, 255) : o.type == DOOR_OPEN ? RGBc(255, 200, 80) : RGBc(255, 130, 40) }); }
        for (size_t i = 0; i < s.enemies.size(); i++) { const Enemy& z = s.enemies[i]; if (z.floor != floor || !inR(z.p)) continue; v.push_back({ { T_ENEMY, (int)i }, 0, sideH(z.p) - .22f, sideH(z.p) + .22f, E0, E0 + 1.7f, false, RGBc(230, 60, 50) }); }
        if (s.spawnFloor == floor && inR(s.spawn)) v.push_back({ { T_SPAWN, 0 }, 0, sideH(s.spawn) - .22f, sideH(s.spawn) + .22f, E0, E0 + 1.7f, false, RGBc(80, 255, 80) });
        for (size_t i = 0; i < s.lights.size(); i++) { const Light& l = s.lights[i]; if (l.floor != floor || !inR(P(l.p.x, l.p.z))) continue; float h = sideH(P(l.p.x, l.p.z)); v.push_back({ { T_LIGHT, (int)i }, 0, h, h, l.p.y, l.p.y, true, rgbf(V(tmin(1.0f, l.col.x), tmin(1.0f, l.col.y), tmin(1.0f, l.col.z))) }); }
        for (size_t i = 0; i < s.cams.size(); i++) { const Cam& c = s.cams[i]; if (c.floor != floor || !inR(P(c.pos.x, c.pos.z))) continue; float h = sideH(P(c.pos.x, c.pos.z)), ht = sideH(P(c.tgt.x, c.tgt.z));
            v.push_back({ { T_CAM, (int)i }, 1, ht, ht, c.tgt.y, c.tgt.y, true, CAMCOL[i % 8] }); v.push_back({ { T_CAM, (int)i }, 0, h, h, c.pos.y, c.pos.y, true, CAMCOL[i % 8] }); }
        return v;
    }
    // what is under the mouse in the side view: points first, then things, then a room's ceiling line. part: cam 0 body 1 aim; door 0 top 1 whole 2 sill; room 0 ceiling
    bool sidePick(int mx, int my, const std::vector<SideItem>& v, Sel& out, int& part) const {
        int best = -1; float bd = 7;
        for (size_t i = 0; i < v.size(); i++) if (v[i].point) { float d = len2d(P((float)(mx - SX(v[i].h0)), (float)(my - SY(v[i].y0)))); if (d < bd) { bd = d; best = (int)i; } }
        if (best >= 0) { out = v[best].s; part = v[best].part; return true; }
        for (int i = (int)v.size() - 1; i >= 0; i--) { const SideItem& it = v[i]; if (it.point || it.s.t == T_ROOM || it.s.t == T_SPAWN || it.s.t == T_ENEMY) continue; int x0 = SX(it.h0) - 2, x1 = SX(it.h1) + 2, ya = SY(it.y1), yb = SY(it.y0);
            if (mx >= x0 && mx <= x1 && my >= ya - 3 && my <= yb + 3) { out = it.s; part = 1; if (it.s.t == T_DOOR) { const Opening& o = E->sc.openings[it.s.i]; if (o.door || abs(my - ya) <= 4) part = 0; else if (abs(my - yb) <= 4) part = 2; } return true; } }
        for (auto& it : v) if (it.s.t == T_ROOM && mx >= SX(it.h0) && mx <= SX(it.h1) && abs(my - SY(it.y1)) <= 5) { out = it.s; part = 0; return true; }
        return false;
    }
    void sideApply(float dy) {
        Scene& s = S(); float E0 = s.elev(objFloor(sel)); auto q = [&](float v) { return key(VK_MENU) ? v : roundf(v * 20) / 20; };
        switch (sideDrag) {
        case T_BOX: s.boxes[sel.i].y = clampf(q(sideO1 + dy), -2, 30); break;
        case T_LIGHT: s.lights[sel.i].p.y = E0 + clampf(q(sideO1 - E0 + dy), .05f, 30); break;
        case T_CAM: if (sidePart == 1) s.cams[sel.i].tgt.y = E0 + q(sideO1 - E0 + dy); else s.cams[sel.i].pos.y = E0 + clampf(q(sideO1 - E0 + dy), .1f, 30); break;
        case T_ROOM: s.rooms[sel.i].h = clampf(q(sideO1 + dy), .5f, 30); break;
        case T_DOOR: { Opening& o = s.openings[sel.i]; float rh = 30; int r = sel.i < (int)s.doorRoom.size() ? s.doorRoom[sel.i] : -1; if (r >= 0) rh = s.rooms[r].h;
            if (sidePart == 0) o.hi = clampf(q(sideO2 + dy), o.lo + .3f, rh); else if (sidePart == 2) o.lo = clampf(q(sideO1 + dy), 0, o.hi - .3f);
            else { float sz = sideO2 - sideO1; o.lo = clampf(q(sideO1 + dy), 0, rh - sz); o.hi = o.lo + sz; } break; }
        }
    }
    void drawSide(Canvas& cv) {
        if (!sideOn) return; Scene& s = S(); char b[160]; int fr = focusRoom(); std::vector<SideItem> v = sideItems(fr);
        float E0 = s.elev(floor), top = 3; for (auto& it : v) top = tmax(top, it.y1 - E0); top = tmin(top, 8.0f);
        if (sideDrag) {}   // the scale and centre hold still while something is being dragged
        else { sBase = E0 - .15f; sk = (sh_ - 34) / (top + .35f);
        if (fr >= 0) { float a = 1e9f, c = -1e9f; for (auto& p : s.rooms[fr].pts) { a = tmin(a, sideH(p)); c = tmax(c, sideH(p)); } sHC = (c - a) * sk < sw_ - 16 || !valid(sel) ? (a + c) * .5f : sideH(objPos(sel)); }
        else sHC = valid(sel) && objFloor(sel) == floor ? sideH(objPos(sel)) : (sideAxis ? (s.minZ + s.maxZ) * .5f : (s.minX + s.maxX) * .5f); }
        cv.fill(sx0, sy0, sw_, sh_, RGBc(14, 16, 21)); cv.frame(sx0, sy0, sw_, sh_, RGBc(90, 96, 112)); cv.clip(sx0 + 1, sy0 + 1, sw_ - 2, sh_ - 2);
        for (int m = 0; m <= (int)top + 1; m++) { int y = SY(E0 + m); cv.blend(sx0 + 1, y, sw_ - 2, 1, RGBc(255, 255, 255), m == 0 ? 0 : 16); snprintf(b, sizeof b, "%dm", m); if (m) cv.text(sx0 + 4, y - 11, b, RGBc(90, 96, 110), false); }
        cv.fill(sx0 + 1, SY(E0), sw_ - 2, 2, RGBc(120, 124, 136));
        for (auto& it : v) {
            bool S_ = it.s == sel && (it.s.t != T_CAM || true), Hh = it.s == sideHov; int x0 = SX(it.h0), x1 = SX(it.h1), ya = SY(it.y1), yb = SY(it.y0);
            switch (it.s.t) {
            case T_ROOM: { u32 c = S_ ? RGBc(200, 215, 255) : it.col; cv.fill(x0, ya, 2, yb - ya, c); cv.fill(x1 - 1, ya, 2, yb - ya, c); cv.fill(x0, ya, x1 - x0 + 1, Hh && sideHovPart == 0 ? 3 : 2, Hh ? RGBc(255, 230, 90) : c);
                if (S_ || fr >= 0) { snprintf(b, sizeof b, "%s  %.2f m", s.rooms[it.s.i].name.c_str(), s.rooms[it.s.i].h); cv.text(x0 + 6, ya + 4, b, RGBc(160, 170, 195)); } break; }
            case T_BOX: cv.blend(x0, ya, x1 - x0 + 1, yb - ya + 1, it.col, S_ ? 230 : 170); cv.frame(x0, ya, x1 - x0 + 1, yb - ya + 1, S_ ? RGBc(255, 255, 255) : Hh ? RGBc(255, 255, 160) : RGBc(10, 10, 10)); break;
            case T_DOOR: { u32 c = S_ ? RGBc(255, 255, 255) : Hh ? RGBc(255, 255, 160) : it.col; cv.blend(x0, ya, x1 - x0 + 1, yb - ya + 1, RGBc(0, 0, 0), 200); cv.frame(x0, ya, x1 - x0 + 1, yb - ya + 1, c); if (S_) cv.fill(x0, ya - 1, x1 - x0 + 1, 3, c); break; }
            case T_ENEMY:
            case T_SPAWN: { int x = (x0 + x1) / 2; u32 c = S_ ? RGBc(255, 255, 255) : it.col; cv.line(x, yb, x, SY(E0 + 1.45f), c); cv.circle(x, SY(E0 + 1.58f), (int)tmax(2.0f, .12f * sk), c, false); cv.line(x - (int)(.2f * sk), SY(E0 + 1.3f), x + (int)(.2f * sk), SY(E0 + 1.3f), c); break; }
            case T_LIGHT: cv.circle(x0, ya, S_ ? 5 : 4, S_ ? RGBc(255, 255, 255) : it.col, true); if (Hh) cv.circle(x0, ya, 7, RGBc(255, 255, 160), false); break;
            case T_CAM: if (it.part == 0) { const Cam& c = s.cams[it.s.i]; int tx = SX(sideH(P(c.tgt.x, c.tgt.z))), ty = SY(c.tgt.y); cv.line(x0, ya, tx, ty, it.col, S_ ? 220 : 110); cv.fill(x0 - 4, ya - 4, 9, 9, S_ ? RGBc(255, 255, 255) : Hh && sideHovPart == 0 ? RGBc(255, 255, 160) : it.col); }
                else cv.circle(x0, ya, 3, S_ ? RGBc(255, 255, 255) : Hh && sideHovPart == 1 ? RGBc(255, 255, 160) : it.col, false); break;
            }
        }
        if (sideDrag && valid(sel)) { float y = 0; switch (sel.t) { case T_BOX: y = s.boxes[sel.i].y; break; case T_LIGHT: y = s.lights[sel.i].p.y - E0; break; case T_CAM: y = (sidePart ? s.cams[sel.i].tgt.y : s.cams[sel.i].pos.y) - E0; break; case T_ROOM: y = s.rooms[sel.i].h; break;
                case T_DOOR: y = sidePart == 2 ? s.openings[sel.i].lo : sidePart == 1 ? s.openings[sel.i].lo : s.openings[sel.i].hi; break; }
            snprintf(b, sizeof b, "%.2f m", y); cv.text(g_in.mx + 10, g_in.my - 14, b, RGBc(255, 230, 90)); }
        cv.noclip();
        snprintf(b, sizeof b, "SIDE %s (%s)", fr >= 0 ? s.rooms[fr].name.c_str() : s.floors[floor].name.c_str(), sideAxis ? "E" : "N"); cv.fill(sx0 + 1, sy0 + 1, sw_ - 2, 15, RGBc(30, 33, 42)); cv.text(sx0 + 5, sy0 + 3, b, RGBc(200, 205, 220));
        if (button(cv, sx0 + sw_ - 92, sy0 + 1, 50, "turn", false)) { sideAxis ^= 1; g_in.lbHit = false; } if (button(cv, sx0 + sw_ - 40, sy0 + 1, 38, "V", false)) { sideOn = false; g_in.lbHit = false; return; }
    }
    void sideInput() {
        if (!sideOn) return; int mx = g_in.mx, my = g_in.my; int fr = focusRoom(); std::vector<SideItem> v = sideItems(fr); sideHov = Sel(); sideHovPart = -1;
        if (sideDrag) {
            if (!valid(sel)) { sideDrag = 0; return; } float dy = (sideStartY - my) / sk; if (!sideMoved && abs(sideStartY - my) < 2) dy = 0; else sideMoved = true;
            if (sideMoved) sideApply(dy);
            if (!g_in.lb) { int t = sideDrag; sideDrag = 0; if (sideMoved) { if (t == T_CAM) changed(); else geom(); } else if (!undo.empty()) undo.pop_back(); }
            return;
        }
        if (!inSide(mx, my) || my < sy0 + 16) return; Sel h; int part = 0; if (sidePick(mx, my, v, h, part)) { sideHov = h; sideHovPart = part; }
        if (g_in.lbHit) { g_in.lbHit = false;
            if (valid(sideHov)) { if (sideHov != sel) select(sideHov); if (sel.t == T_SPAWN || sel.t == T_ENEMY) return; Scene& s = S(); snapshot(); sideDrag = sel.t; sidePart = sideHovPart; sideStartY = my; sideMoved = false;
                switch (sel.t) { case T_BOX: sideO1 = s.boxes[sel.i].y; break; case T_LIGHT: sideO1 = s.lights[sel.i].p.y; break; case T_CAM: sideO1 = sidePart ? s.cams[sel.i].tgt.y : s.cams[sel.i].pos.y; break;
                    case T_ROOM: sideO1 = s.rooms[sel.i].h; break; case T_DOOR: sideO1 = s.openings[sel.i].lo; sideO2 = s.openings[sel.i].hi; break; } } }
    }

    void frame(Canvas& cv, int cw, int ch, float dt) {
        W = tmax(800, cw); H = tmax(500, ch); pv = (W >= 1150 && H >= 720) ? 2 : 1; mapW = W - (psx::SW * pv + 16); cv.resize(W, H); Scene& s = S(); statusT -= dt; edDt = tclamp(dt, .001f, .1f);
        if (painting && !g_in.lb && !g_rin.lb) endPaint(); if (tool != TOOL_PAINT) { paintMapHover = paintPvHover = false; } floor = tclamp(floor, 0, (int)s.floors.size() - 1);
        if (needFit) fit(); if (!valid(sel)) sel = Sel();
        pollT -= dt; if (pollT <= 0) { pollT = 1; u64 st = fileStamp(s.path); if (st && st != stamp) { if (!dirty) reload(); else if (!diskWarned) { diskWarned = true; say("the scene file changed on disk - F5 loads it (your unsaved edits would be lost)"); } } }
        if (seenDone < bakeDone) { seenDone = bakeDone; E->loadBgs(); if (!baking && seenDone >= bakeTotal) say("baked " + std::to_string(bakeTotal) + " background(s) into " + bakeDir(s)); }
        if (meshDirty && !g_in.lb) { meshT -= dt; if (meshT <= 0) { E->rebuild(); meshDirty = false; } }
        sideRect(); int mx = g_in.mx, my = g_in.my; bool overUI = my < 26 || mx >= mapW || (floorMenu && mx < 220 && my < 30 + 18 * ((int)s.floors.size() + 2)) || inSide(mx, my) || sideDrag || (tool == TOOL_PROP && mx < PICK_W + 8 && my >= 26);
        inMap = mx >= 0 && mx < mapW && my >= 0 && my < H && !overUI; buildFields(); if (!drag && !doorDrag) sideInput(); keys(); if (inMap || drag || doorDrag) mapInput();
        lmx = mx; lmy = my; if (!valid(sel)) sel = Sel(); if (!valid(sel)) more.clear(); more.erase(std::remove_if(more.begin(), more.end(), [this](const Sel& m) { return !valid(m); }), more.end()); buildFields();
        drawMap(cv); if (tool == TOOL_PROP) drawPropPicker(cv); drawSide(cv); drawPanel(cv); drawToolbar(cv);
        g_in.lbHit = false;
    }

    // ---- the prop picker (tool P): the models folder by category; click a model, then click the map to place it ----
    static const int PICK_W = 250;
    std::string propPick; int propCat = -1, propScroll = 0; bool propScanned = false;
    void drawPropPicker(Canvas& cv) {
        if (!propScanned) { g_models.scan(); propScanned = true; if (propPick.empty() && !g_models.files.empty()) propPick = g_models.files[0]; }
        std::vector<std::string> cats = g_models.categories(); int x = 4, y0 = 30, h = H - y0 - 30; cv.fill(x, y0, PICK_W, h, RGBc(28, 30, 36)); cv.frame(x, y0, PICK_W, h, RGBc(90, 96, 110));
        cv.text(x + 6, y0 + 5, "props (models folder)", RGBc(230, 210, 150));
        if (g_models.files.empty()) { cv.text(x + 6, y0 + 25, "no .glb files in models\\", RGBc(255, 140, 120)); cv.text(x + 6, y0 + 25 + TXT_LH, "next to the exe", RGBc(200, 200, 200)); return; }
        if (propCat < 0) { std::string c = ModelLib::category(propPick); for (size_t i = 0; i < cats.size(); i++) if (cats[i] == c) propCat = (int)i; }
        // rows: every category, the open one followed by its models
        struct Row { int cat; std::string file; }; std::vector<Row> rows;
        for (int c = 0; c < (int)cats.size(); c++) { rows.push_back({ c, "" }); if (c == propCat) for (auto& f : g_models.files) if (ModelLib::category(f) == cats[c]) rows.push_back({ c, f }); }
        int rh = 17, top = y0 + 24, vis = tmax(1, (h - 48) / rh);
        bool over = g_in.mx >= x && g_in.mx < x + PICK_W && g_in.my >= y0 && g_in.my < y0 + h; if (over && g_in.wheel) { propScroll -= g_in.wheel * 3; g_in.wheel = 0; }
        propScroll = tclamp(propScroll, 0, tmax(0, (int)rows.size() - vis));
        for (int k = 0; k < vis && propScroll + k < (int)rows.size(); k++) { const Row& r = rows[propScroll + k]; int yy = top + k * rh;
            if (r.file.empty()) { char b[96]; int n = 0; for (auto& f : g_models.files) n += ModelLib::category(f) == cats[r.cat]; snprintf(b, sizeof b, "%s %s (%d)", r.cat == propCat ? "-" : "+", cats[r.cat].c_str(), n);
                if (button(cv, x + 4, yy, PICK_W - 8, b, r.cat == propCat)) { propCat = r.cat == propCat ? -1 : r.cat; } }
            else { std::string nm = r.file.substr(0, r.file.size() - 4);
                if (button(cv, x + 18, yy, PICK_W - 22, nm.c_str(), r.file == propPick)) { propPick = r.file; const Model* md = g_models.get(propPick); say(md && md->ok ? "prop " + nm + " - click the map to place it (shift: keep placing)" : "could not load " + r.file + ": " + (md ? md->err : "")); } } }
        if (!propPick.empty()) { const Model* md = g_models.get(propPick); char b[128];
            if (md && md->ok) snprintf(b, sizeof b, "%s: %.2f x %.2f x %.2f m, %d tris", propPick.c_str(), md->mx.x - md->mn.x, md->mx.z - md->mn.z, md->mx.y, (int)md->tris.size()); else snprintf(b, sizeof b, "%s: not loaded", propPick.c_str());
            cv.fill(x + 1, y0 + h - 18, PICK_W - 2, 17, RGBc(20, 22, 26)); textClip(cv, x + 5, y0 + h - 15, b, PICK_W - 10, RGBc(180, 200, 230)); }
    }

    void keys() {
        Scene& s = S(); bool ctrl = key(VK_CONTROL), shift = key(VK_SHIFT);
        if (editField >= 0) {   // typing into a field
            for (char c : g_in.chars) { if ((u8)c >= 32 && (u8)c < 127) { if (editAll) { editBuf.clear(); editAll = false; } editBuf += c; } }
            if (hit(VK_BACK)) { if (editAll) editBuf.clear(); else if (!editBuf.empty()) editBuf.pop_back(); editAll = false; }
            if (ctrl && hit('V')) { std::string t = clipboardGet(); for (char& c : t) if (c == '\n' || c == '\t') c = ' '; if (editAll) editBuf.clear(); editAll = false; editBuf += t; }
            if (hit(VK_RETURN)) commitEdit(); else if (hit(VK_TAB)) { int k = editField; commitEdit(); for (int j = k + 1; j < (int)fields.size(); j++) if (fields[j].set && !fields[j].ro) { beginEdit(j); break; } }
            else if (hit(VK_ESCAPE)) editField = -1;
            return;
        }
        if (ctrl && hit('Z')) { if (undo.empty()) say("nothing to undo"); else { redo.push_back(s.text()); std::string t = undo.back(); undo.pop_back(); restore(t); say("undo"); } return; }
        if (ctrl && hit('Y')) { if (redo.empty()) say("nothing to redo"); else { undo.push_back(s.text()); std::string t = redo.back(); redo.pop_back(); restore(t); say("redo"); } return; }
        if (ctrl && hit('C')) { exportShare(key(VK_SHIFT)); return; }
        if (ctrl && hit('V')) { pasteScene(); return; }
        if (ctrl && hit('D')) { duplicateSel(); return; }
        if (ctrl && hit('S')) { save(); return; }
        if (ctrl && hit('O')) { openDialog(); return; }
        if (ctrl && hit('I')) { choosePlan(); return; }
        if (ctrl && hit('N')) { newFloor(); return; }
        if (ctrl && hit('T')) { tidyWalls(); return; }
        if (ctrl && (hit(VK_PRIOR) || hit(VK_NEXT))) { floor = tclamp(floor + (hit(VK_PRIOR) ? 1 : -1), 0, (int)s.floors.size() - 1); sel = Sel(); needFit = false; say("floor " + s.floors[floor].name); return; }
        if (tool == TOOL_PAINT) { if (hit(VK_OEM_4)) paintR = tmax(.15f, roundf(paintR / 1.25f * 100) / 100); if (hit(VK_OEM_6)) paintR = tmin(4.0f, roundf(paintR * 1.25f * 100) / 100); }
        for (int t = 0; t < TOOL_COUNT; t++) if (hit(toolKey(t)) && !ctrl) { tool = t; drawPts.clear(); zoneEdit = false; say(std::string(TOOL_NAMES[t]) + " tool"); }
        if (hit(VK_ESCAPE)) { if (!drawPts.empty()) drawPts.clear(); else if (zoneEdit) zoneEdit = false; else if (floorMenu) floorMenu = false; else if (tool != TOOL_SELECT) tool = TOOL_SELECT; else sel = Sel(); }
        if (tool == TOOL_ROOM && !drawPts.empty()) { if (hit(VK_RETURN)) finishRoom(); if (hit(VK_BACK)) drawPts.pop_back(); return; }
        if (hit(VK_F2) && valid(sel)) { buildFields(); beginEdit(0); }
        bool c0 = sel.t == T_CAM && valid(sel);   // a camera's Backspace takes back its last zone point instead
        if (hit(VK_DELETE) || (hit(VK_BACK) && !c0)) deleteSel();
        if (hit('Q')) rotateSel(shift ? -1.0f : -15.0f); if (hit('E')) rotateSel(shift ? 1.0f : 15.0f);
        if (valid(sel) && !ctrl) { float st = shift ? .5f : .05f; P2 d = P((hit(VK_RIGHT) ? st : 0) - (hit(VK_LEFT) ? st : 0), (hit(VK_DOWN) ? st : 0) - (hit(VK_UP) ? st : 0));
            if (d.x != 0 || d.z != 0) { snapshot(); collect(sel, -1); for (auto& r : grp) { *r.x += d.x; *r.z += d.z; } grp.clear();
                if (sel.t == T_DOOR) { Opening& o = s.openings[sel.i]; Opening t = o; if (fitOpening(t, o.a, o.b, len2d(sub2(o.b, o.a)))) { o.a = t.a; o.b = t.b; o.depth = t.depth; } }
                if (sel.t == T_CAM || sel.t == T_SPAWN || sel.t == T_ENEMY) changed(); else geom(); } }
        Cam* c = sel.t == T_CAM && valid(sel) ? &s.cams[sel.i] : 0; Light* l = sel.t == T_LIGHT && valid(sel) ? &s.lights[sel.i] : 0; Box* b = sel.t == T_BOX && valid(sel) ? &s.boxes[sel.i] : 0;
        float step = shift ? .02f : .1f;
        if (c) {
            if (hit(VK_PRIOR)) { snapshot(); c->pos.y += step; changed(); } if (hit(VK_NEXT)) { snapshot(); c->pos.y = tmax(s.elev(c->floor) + .2f, c->pos.y - step); changed(); }
            if (hit(VK_HOME)) { snapshot(); c->tgt.y += step; changed(); } if (hit(VK_END)) { snapshot(); c->tgt.y -= step; changed(); }
            if (hit('Z')) { zoneEdit = !zoneEdit; if (zoneEdit) { snapshot(); c->zone.clear(); say("zone: click around the area this camera covers, right click or Z when done"); } else say("zone finished"); }
            if (hit('X') && !c->zone.empty()) { snapshot(); c->zone.clear(); changed(); say("zone cleared (camera now switches by visibility)"); }
            if (hit(VK_BACK) && !c->zone.empty()) { c->zone.pop_back(); changed(); }
            if (hit(VK_OEM_4)) { snapshot(); c->fov = tmax(15.0f, c->fov - 2); changed(); } if (hit(VK_OEM_6)) { snapshot(); c->fov = tmin(100.0f, c->fov + 2); changed(); }
        }
        if (l) { bool ch = false;
            if (hit(VK_OEM_PLUS) || hit(VK_ADD)) { snapshot(); if (ctrl) l->power += .1f; else l->radius += .5f; ch = true; }
            if (hit(VK_OEM_MINUS) || hit(VK_SUBTRACT)) { snapshot(); if (ctrl) l->power = tmax(.1f, l->power - .1f); else l->radius = tmax(1.0f, l->radius - .5f); ch = true; }
            if (hit(VK_PRIOR)) { snapshot(); l->p.y += .1f; ch = true; } if (hit(VK_NEXT)) { snapshot(); l->p.y = tmax(s.elev(l->floor) + .1f, l->p.y - .1f); ch = true; } if (ch) geom(); }
        if (b) { if (hit(VK_PRIOR)) { snapshot(); b->y += step; geom(); } if (hit(VK_NEXT)) { snapshot(); b->y -= step; geom(); } }
        if (hit(VK_TAB)) { std::vector<int> on; for (int i = 0; i < (int)s.cams.size(); i++) if (s.cams[i].floor == floor) on.push_back(i); if (!on.empty()) { int k = 0; for (int j = 0; j < (int)on.size(); j++) if (sel.t == T_CAM && on[j] == sel.i) k = (j + (shift ? (int)on.size() - 1 : 1)) % (int)on.size(); select({ T_CAM, on[k] }); } }
        if (hit('C') && inMap && !ctrl) placeAt(TOOL_CAM, hover);
        if (hit('L') && inMap) placeAt(TOOL_LIGHT, hover);
        if (hit('G') && inMap) { placeAt(TOOL_SPAWN, hover); }
        if (hit('B') && !ctrl) startBake(shift, false);
        if (hit('B') && ctrl) startBake(false, true);
        if (hit(VK_SPACE)) live = !live;
        if (hit('W')) showWalk = !showWalk;
        if (hit('I') && !ctrl) showPlan = !showPlan;
        if (hit('F') && !ctrl) fit();
        if (hit('R') && !ctrl) { roomWin = !roomWin; if (!roomWin) roomWinClosedByUser = true; }
        if (hit('V') && !ctrl) { sideOn = !sideOn; say(sideOn ? "side view on (drag things up and down in it)" : "side view off (V)"); }
        if (hit(VK_F5)) reload();
        if (hit(VK_RETURN)) { if (dirty) save(); wantPlay = true; playFromMouse = shift && hoverIn; playFrom = hover; }
    }

    void mapInput() {
        Scene& s = S(); int mx = g_in.mx, my = g_in.my; P2 m = w(mx, my); bool shift = key(VK_SHIFT);
        hover = m; hoverIn = s.walk(floor, m.x, m.z); int vert = -1; hov = (tool == TOOL_SELECT && !drag) ? pick(m, &vert) : Sel(); if (!drag) hovEdge = (valid(hov) && hov.t == T_ROOM && vert >= 1000) ? vert - 1000 : -1;
        Cam* c = sel.t == T_CAM && valid(sel) ? &s.cams[sel.i] : 0;
        if (g_in.wheel && inMap) { if (key(VK_CONTROL) && c) { snapshot(); c->fov = clampf(c->fov - g_in.wheel * 2.0f, 15, 100); changed(); } else { P2 before = m; zoom = clampf(zoom * (g_in.wheel > 0 ? 1.2f : 1 / 1.2f), 4, 300); P2 after = w(mx, my); panX += before.x - after.x; panZ += before.z - after.z; } }
        if (g_in.rbHit && inMap) { if (zoneEdit) { zoneEdit = false; say("zone finished"); } else if (!drawPts.empty()) { if (drawPts.size() >= 3) finishRoom(); else drawPts.clear(); } else if (tool != TOOL_SELECT) tool = TOOL_SELECT; }
        else if ((g_in.rb || g_in.mb) && !zoneEdit) { if (drag == 9) { panX -= (mx - lmx) / zoom; panZ -= (my - lmy) / zoom; } else if (inMap && drag == 0) drag = 9; }
        else if (drag == 9) drag = 0;
        if (tool == TOOL_PAINT) { paintMapHover = false; vec3 p, n; if (inMap && floorHit(m, p, n)) { paintMapHover = true; if (g_in.lb) dabAt(p, n); } return; }
        if (g_in.lbHit && inMap) {
            if (zoneEdit && c) { c->zone.push_back(P(roundf(m.x * 20) / 20, roundf(m.z * 20) / 20)); changed(); }
            else if (tool == TOOL_SELECT) {
                int v = -1; Sel p = pick(m, &v);
                if (key(VK_SHIFT) && valid(p)) { toggleMore(p); return; }   // shift+click: add to / drop from the selection
                if (p != sel) { select(p); if (v < 1000) v = -1; }
                if (valid(sel)) { snapshot(); collect(sel, (sel.t == T_CAM) ? (v == 0 ? 0 : -1) : v); drag = v >= 1000 ? 4 : (v >= 0 || sel.t == T_CAM) ? (v >= 0 ? 3 : 1) : 1; dragSnap = v >= 0; dragStart = m; dragMoved = false; }
            }
            else if (tool == TOOL_ROOM) { if (drawPts.empty()) { rectDrag = true; rectA = rectB = snapRectPt(m); rectSx = mx; rectSy = my; }   // drag = rectangle, click = corner by corner
                else { P2 p = snapRoomPt(m, -1); if (drawPts.size() >= 3 && len2d(sub2(p, drawPts[0])) < 8 / zoom) finishRoom(); else drawPts.push_back(p); } }
            else if (tool == TOOL_DOOR || tool == TOOL_WINDOW) { doorDrag = true; doorA = m; }
            else { placeAt(tool, m); if (!shift) tool = TOOL_SELECT; }
        }
        if (rectDrag) { if (tool != TOOL_ROOM) rectDrag = false; else if (g_in.lb) rectB = snapRectPt(m);
            else { rectDrag = false; if (abs(mx - rectSx) + abs(my - rectSy) < 6) drawPts.push_back(snapRoomPt(rectA, -1)); else finishRect(key(VK_CONTROL)); } }
        if (doorDrag && !g_in.lb) { doorDrag = false; placeOpening(doorA, m, tool == TOOL_DOOR); if (!shift) tool = TOOL_SELECT; }
        if (drag == 4 && g_in.lb && sel.t == T_ROOM && valid(sel) && grp.size() >= 2) {   // a room edge: slides along its normal, the neighbouring edges stretch
            P2 d = sub2(m, dragStart); if (!dragMoved && len2d(d) * zoom < 3) d = P(0, 0); else dragMoved = true;
            if (dragMoved) {
                float sft = dot2(d, edgeN);
                if (!key(VK_MENU)) { sft = roundf(sft * 20) / 20;
                    // settle one wall thickness from a facing neighbour wall, or flush with a parallel one
                    float W_ = s.wallT, t = tmax(12 / zoom, .12f), best = t, snapS = sft; P2 oa = P(grp[0].ox, grp[0].oz), ob = P(grp[1].ox, grp[1].oz);
                    for (auto& e : edgesOf(floor, sel.i)) { float dn = dot2(edgeN, e.n); if (fabsf(dn) < .95f) continue;
                        float s0 = dot2(sub2(oa, e.a), e.d), s1 = dot2(sub2(ob, e.a), e.d); if (tmax(s0, s1) < -W_ || tmin(s0, s1) > e.L + W_) continue;
                        float o0 = dot2(sub2(oa, e.a), e.n); float sNeed = ((dn < 0 ? W_ : 0) - o0) / dn; if (fabsf(sNeed - sft) < best) { best = fabsf(sNeed - sft); snapS = sNeed; } }
                    sft = snapS; }
                P2 v = mul2(edgeN, sft); for (auto& r : grp) { *r.x = r.ox + v.x; *r.z = r.oz + v.z; }
            }
        }
        if (drag == 4 && !g_in.lb) { drag = 0;
            if (dragMoved) { for (int k : edgeDoors) { if (k >= (int)s.openings.size()) continue; Opening& o = s.openings[k]; Opening t = o; if (fitOpening(t, o.a, o.b, len2d(sub2(o.b, o.a)))) { o.a = t.a; o.b = t.b; o.depth = t.depth; } } geom(); }
            else if (!undo.empty()) undo.pop_back(); grp.clear(); }
        if ((drag == 1 || drag == 3) && g_in.lb) {
            P2 d = sub2(m, dragStart); if (!dragMoved && len2d(d) * zoom < 3) d = P(0, 0); else dragMoved = true;
            if (dragMoved) {
                bool done = false;
                if (sel.t == T_DOOR && grp.size() == 2 && drag == 1) {   // a door slides along its wall, or hops onto the nearest other wall
                    Opening& o = s.openings[sel.i]; P2 oa = P(grp[0].ox, grp[0].oz), ob = P(grp[1].ox, grp[1].oz); P2 na = add2(oa, d), nb = add2(ob, d); Opening t = o;
                    if (!key(VK_MENU) && fitOpening(t, na, nb, len2d(sub2(ob, oa)))) { o.a = t.a; o.b = t.b; o.depth = t.depth; } else { o.a = na; o.b = nb; } done = true;
                }
                else if (sel.t == T_DOOR && grp.size() == 1 && drag == 3) {   // a door's end stays on the door's line
                    Opening& o = s.openings[sel.i]; bool isA = grp[0].x == &o.a.x; P2 other = isA ? o.b : o.a, orig = P(grp[0].ox, grp[0].oz); P2 dir = sub2(orig, other); float L = len2d(dir);
                    if (L > 1e-3f) { dir = mul2(dir, 1 / L); float nl = tmax(.3f, dot2(sub2(add2(orig, d), other), dir)); if (!key(VK_MENU)) nl = roundf(nl * 20) / 20; P2 p = add2(other, mul2(dir, nl)); *grp[0].x = p.x; *grp[0].z = p.z; done = true; }
                }
                else if (drag == 3 && !grp.empty()) { *grp[0].x = 1e9f; *grp[0].z = 1e9f; P2 p = sel.t == T_ROOM ? snapRoomPt(P(grp[0].ox + d.x, grp[0].oz + d.z), sel.i) : snapPt(P(grp[0].ox + d.x, grp[0].oz + d.z), false); d = P(p.x - grp[0].ox, p.z - grp[0].oz); }
                else if (!key(VK_MENU)) { d = P(roundf(d.x * 20) / 20, roundf(d.z * 20) / 20);
                    if (sel.t == T_ROOM && drag == 1) { std::vector<P2> pts; size_t n = s.rooms[sel.i].pts.size(); for (size_t k = 0; k < n && k < grp.size(); k++) pts.push_back(P(grp[k].ox + d.x, grp[k].oz + d.z)); d = add2(d, roomMoveSnap(pts, sel.i)); } }
                if (!done) for (auto& r : grp) { *r.x = r.ox + d.x; *r.z = r.oz + d.z; }
            }
        }
        if ((drag == 1 || drag == 3) && !g_in.lb) { drag = 0; if (dragMoved) { if (sel.t == T_CAM || sel.t == T_SPAWN || sel.t == T_ENEMY) changed(); else geom(); } else if (!undo.empty()) undo.pop_back(); grp.clear(); }
    }

    void drawMap(Canvas& cv) {
        Scene& s = S(); cv.clip(0, 0, mapW, H); cv.fill(0, 0, mapW, H, RGBc(18, 20, 24)); char b[256];
        PlanImg* pl = showPlan ? plan() : 0; const Floor& fl = s.floors[floor];
        if (pl) for (int y = 26; y < H; y++) for (int x = 0; x < mapW; x++) { P2 p = w(x, y); int px = (int)floorf((p.x - fl.planX) * fl.planPPM), py = (int)floorf((p.z - fl.planZ) * fl.planPPM); if (px >= 0 && py >= 0 && px < pl->w && py < pl->h) { u32 c = pl->px[(size_t)py * pl->w + px]; cv.px[(size_t)y * W + x] = RGBc((c & 255) * 2 / 5, (c >> 8 & 255) * 2 / 5, (c >> 16 & 255) * 2 / 5); } }
        if (zoom > 10) { for (int gx = (int)floorf(w(0, 0).x); gx <= (int)ceilf(w(mapW, 0).x); gx++) cv.blend((int)sx((float)gx), 0, 1, H, RGBc(255, 255, 255), 14); for (int gz = (int)floorf(w(0, 0).z); gz <= (int)ceilf(w(0, H).z); gz++) cv.blend(0, (int)sy((float)gz), mapW, 1, RGBc(255, 255, 255), 14); }
        // the floor below, as a ghost
        for (auto& r : s.rooms) if (r.floor == floor - 1) for (size_t i = 0; i < r.pts.size(); i++) dline(cv, scr(r.pts[i]), scr(r.pts[(i + 1) % r.pts.size()]), RGBc(120, 130, 160), 1, 60);
        for (size_t ri = 0; ri < s.rooms.size(); ri++) { auto& r = s.rooms[ri]; if (r.floor != floor) continue; std::vector<P2> q; for (auto& p : r.pts) q.push_back(scr(p)); bool S_ = isSel(T_ROOM, (int)ri), Hh = hov.t == T_ROOM && hov.i == (int)ri;
            cv.poly(q, S_ ? RGBc(90, 120, 170) : RGBc(70, 80, 100), S_ ? 120 : (Hh ? 105 : (pl ? 45 : 90))); }
        if (showWalk && floor < (int)s.grids.size()) for (int y = 26; y < H; y++) for (int x = 0; x < mapW; x++) { P2 p = w(x, y); if (s.walk(floor, p.x, p.z)) cv.pblend(x, y, RGBc(60, 255, 90), 40); }
        if (sel.t == T_CAM && valid(sel) && s.cams[sel.i].floor == floor) { std::vector<P2> fp = fovPoly(s.cams[sel.i]); for (auto& p : fp) p = scr(p); cv.poly(fp, CAMCOL[sel.i % 8], 45); }
        for (size_t i = 0; i < s.cams.size(); i++) { if (s.cams[i].floor != floor) continue; auto& z = s.cams[i].zone; bool S_ = sel.t == T_CAM && sel.i == (int)i; if (z.size() < 2) continue; std::vector<P2> q; for (auto& p : z) q.push_back(scr(p)); if (S_ && z.size() > 2) cv.poly(q, CAMCOL[i % 8], 35);
            for (size_t j = 0; j < q.size(); j++) { if (j + 1 == q.size() && S_ && zoneEdit) break; cv.line((int)q[j].x, (int)q[j].z, (int)q[(j + 1) % q.size()].x, (int)q[(j + 1) % q.size()].z, CAMCOL[i % 8], S_ ? 255 : 90); } }
        // walls (room outlines), boxes, doors
        for (size_t ri = 0; ri < s.rooms.size(); ri++) { auto& r = s.rooms[ri]; if (r.floor != floor) continue; for (size_t i = 0; i < r.pts.size(); i++) dline(cv, scr(r.pts[i]), scr(r.pts[(i + 1) % r.pts.size()]), RGBc(225, 225, 225), zoom > 30 ? 2 : 1); }
        for (size_t i = 0; i < s.boxes.size(); i++) { auto& bx = s.boxes[i]; if (bx.floor != floor) continue; std::vector<P2> q = boxCorners(bx); for (auto& p : q) p = scr(p); bool S_ = isSel(T_BOX, (int)i), Hh = hov.t == T_BOX && hov.i == (int)i;
            vec3 cc = bx.model.empty() ? bx.col : V(.3f, .75f, .7f); cv.poly(q, rgbf(V(tmin(1.0f, cc.x), tmin(1.0f, cc.y), tmin(1.0f, cc.z))), S_ ? 230 : 170); for (int k = 0; k < 4; k++) dline(cv, q[k], q[(k + 1) % 4], S_ ? RGBc(255, 255, 255) : Hh ? RGBc(255, 255, 160) : RGBc(20, 20, 20));
            if (bx.y > .05f) dline(cv, q[0], q[2], RGBc(20, 20, 20), 1, 120);
            if (S_ || zoom > 45) { P2 c = scr(bx.c); textClip(cv, (int)c.x - tmin(60, Canvas::textW(bx.name.c_str()) / 2), (int)c.z - 4, bx.name, 120, S_ ? RGBc(255, 255, 255) : RGBc(230, 220, 200)); } }
        for (size_t i = 0; i < s.openings.size(); i++) { auto& o = s.openings[i]; if (o.floor != floor) continue; P2 a = scr(o.a), bb = scr(o.b); bool S_ = isSel(T_DOOR, (int)i), Hh = hov.t == T_DOOR && hov.i == (int)i;
            u32 col = !o.door ? RGBc(90, 200, 255) : o.type == DOOR_OPEN ? RGBc(255, 200, 80) : RGBc(255, 130, 40); if (S_) col = RGBc(255, 255, 255); else if (Hh) col = RGBc(255, 255, 160);
            dline(cv, a, bb, RGBc(18, 20, 24), zoom > 30 ? 4 : 3); dline(cv, a, bb, col, 2);
            if (o.door && o.type == DOOR_TRANSITION) {   // the swing: an arc from the hinge end, into the side it opens toward
                P2 hp = o.hinge == 2 ? o.b : o.a, fp = o.hinge == 2 ? o.a : o.b; P2 d = sub2(fp, hp); float L = len2d(d);
                if (L > .01f) { P2 ab = sub2(o.b, o.a); P2 n = P(-ab.z / L, ab.x / L); if (o.opens == 2) n = P(-n.x, -n.z); int al = o.hinge ? 200 : 90;
                    for (int k = 0; k < 12; k++) { float t0 = k / 12.0f * PI / 2, t1 = (k + 1) / 12.0f * PI / 2; P2 p0 = add2(hp, add2(mul2(d, cosf(t0)), mul2(n, sinf(t0) * L))), p1 = add2(hp, add2(mul2(d, cosf(t1)), mul2(n, sinf(t1) * L))); dline(cv, scr(p0), scr(p1), col, 1, al * 3 / 5); }
                    dline(cv, scr(hp), scr(add2(hp, mul2(n, L))), col, o.hinge ? 2 : 1, al); } }
            if (S_) { cv.fill((int)a.x - 3, (int)a.z - 3, 7, 7, RGBc(255, 255, 255)); cv.fill((int)bb.x - 3, (int)bb.z - 3, 7, 7, RGBc(255, 255, 255)); if (o.door) { cv.text((int)a.x + 5, (int)a.z + 3, "A", RGBc(255, 255, 255)); cv.text((int)bb.x + 5, (int)bb.z + 3, "B", RGBc(255, 255, 255)); } }
            if (!o.link.empty() && (S_ || Hh || zoom > 25)) { snprintf(b, sizeof b, "> %s", o.link.c_str()); cv.text((int)((a.x + bb.x) / 2) + 6, (int)((a.z + bb.z) / 2) + 4, b, col); } }
        if (sel.t == T_ROOM && valid(sel) && s.rooms[sel.i].floor == floor) for (auto& p : s.rooms[sel.i].pts) { P2 q = scr(p); cv.fill((int)q.x - 3, (int)q.z - 3, 7, 7, RGBc(255, 255, 255)); cv.frame((int)q.x - 3, (int)q.z - 3, 7, 7, RGBc(20, 20, 20)); }
        { int er = -1, ei = -1; if (drag == 4 && sel.t == T_ROOM) { er = sel.i; ei = edgeIdx; } else if (!drag && hov.t == T_ROOM && hovEdge >= 0 && inMap) { er = hov.i; ei = hovEdge; }
          if (er >= 0 && er < (int)s.rooms.size() && ei >= 0 && ei < (int)s.rooms[er].pts.size()) { auto& p = s.rooms[er].pts; dline(cv, scr(p[ei]), scr(p[(ei + 1) % p.size()]), RGBc(255, 230, 90), 3);
              if (drag == 4) { char lb[64]; P2 a = p[ei], b = p[(ei + 1) % p.size()]; snprintf(lb, sizeof lb, "%.2f m wall", len2d(sub2(b, a))); P2 q = scr(mul2(add2(a, b), .5f)); cv.text((int)q.x + 8, (int)q.z + 8, lb, RGBc(255, 230, 90)); } } }
        for (auto& r : s.rooms) { if (r.floor != floor || r.pts.empty()) continue; P2 c = scr(centroid(r.pts)); if (zoom > 12) cv.text((int)c.x - Canvas::textW(r.name.c_str()) / 2, (int)c.z - 16, r.name.c_str(), RGBc(170, 185, 210)); }
        for (size_t i = 0; i < s.lights.size(); i++) { auto& l = s.lights[i]; if (l.floor != floor) continue; P2 p = scr(P(l.p.x, l.p.z)); int x = (int)p.x, y = (int)p.z; u32 c = rgbf(V(tmin(1.0f, l.col.x), tmin(1.0f, l.col.y), tmin(1.0f, l.col.z))); bool S_ = isSel(T_LIGHT, (int)i);
            if (l.sentry) { c = RGBc(255, 60, 40); if (S_) { cv.circle(x, y, (int)(l.aimD * zoom), RGBc(255, 210, 60), false); cv.circle(x, y, (int)(l.warnD * zoom), RGBc(255, 130, 40), false); cv.circle(x, y, (int)(l.killD * zoom), RGBc(255, 40, 30), false); } }
            else if (S_) cv.circle(x, y, (int)(l.radius * zoom), c, false); cv.circle(x, y, 4, S_ ? RGBc(255, 255, 255) : c, true); if (hov.t == T_LIGHT && hov.i == (int)i) cv.circle(x, y, 7, RGBc(255, 255, 160), false); }
        if (tool == TOOL_PAINT) {   // painted lattice points on this floor, and the brush
            float e0 = s.elev(floor) - .3f, e1 = s.elev(floor) + 3.2f; for (auto& r : s.rooms) if (r.floor == floor) e1 = tmax(e1, s.elev(floor) + r.h + .3f); int ds = tmax(2, (int)(Scene::PCELL * zoom * .6f));
            for (auto& pp : s.paint) { int i, j, k; Scene::punkey(pp.first, i, j, k); float y = j * Scene::PCELL; if (y < e0 || y > e1) continue; P2 q = scr(P(i * Scene::PCELL, k * Scene::PCELL)); u32 c = pp.second;
                cv.blend((int)q.x - ds / 2, (int)q.z - ds / 2, ds, ds, RGBc(tmin(255, (int)(c & 255) * 3 / 2), tmin(255, (int)(c >> 8 & 255) * 3 / 2), tmin(255, (int)(c >> 16 & 255) * 3 / 2)), 120); }
            if (paintMapHover) { P2 q = scr(hover); cv.circle((int)q.x, (int)q.z, (int)(paintR * zoom), key(VK_SHIFT) ? RGBc(200, 220, 255) : RGBc(255, 230, 90), false); }
        }
        for (size_t i = 0; i < s.enemies.size(); i++) { const Enemy& z = s.enemies[i]; if (z.floor != floor) continue; P2 p = scr(z.p); int x = (int)p.x, y = (int)p.z; vec3 f = fwdOf(z.yaw); bool S_ = isSel(T_ENEMY, (int)i), H_ = hov.t == T_ENEMY && hov.i == (int)i;
            // awareness rings: red = notices you no matter what, orange = hears running / shots, yellow = hears shots.
            // Faint for every enemy, solid for the selected / hovered one
            { auto ring = [&](float rm, u32 col, int al) { float rp = rm * zoom; if (rp < 3) return; int n = tclamp((int)(rp * 6.4f), 24, 4000);
                  for (int k = 0; k < n; k++) { if (!(S_ || H_) && (k % 12) >= 4) continue; float a = k * 2 * PI / n; cv.pblend(x + (int)lroundf(cosf(a) * rp), y + (int)lroundf(sinf(a) * rp), col, al); } };
              int al = S_ || H_ ? 230 : 90; ring(z.loudR, RGBc(240, 220, 70), al); ring(z.quietR, RGBc(255, 140, 40), al); ring(z.senseR, RGBc(255, 50, 40), al);
            }
            u32 c = S_ ? RGBc(255, 255, 255) : H_ ? RGBc(255, 200, 160) : RGBc(230, 60, 50); int r = tmax(4, (int)(.25f * zoom)); cv.circle(x, y, r, RGBc(110, 20, 16), true); cv.circle(x, y, r, c, false);
            cv.line(x, y, x + (int)(f.x * (r + 8)), y + (int)(f.z * (r + 8)), c); cv.text(x + r + 3, y - 4, z.name.c_str(), c); }
        if (s.spawnFloor == floor) { P2 p = scr(s.spawn); int x = (int)p.x, y = (int)p.z; vec3 f = fwdOf(s.spawnYaw); u32 c = sel.t == T_SPAWN ? RGBc(255, 255, 255) : RGBc(80, 255, 80); cv.circle(x, y, 5, c, false); cv.line(x, y, x + (int)(f.x * 12), y + (int)(f.z * 12), c); cv.text(x + 7, y - 4, "spawn", c); }
        for (size_t i = 0; i < s.cams.size(); i++) { auto& c = s.cams[i]; if (c.floor != floor) continue; P2 p = scr(P(c.pos.x, c.pos.z)), t = scr(P(c.tgt.x, c.tgt.z)); int x = (int)p.x, y = (int)p.z, tx = (int)t.x, ty = (int)t.z; u32 col = CAMCOL[i % 8]; bool S_ = isSel(T_CAM, (int)i);
            cv.line(x, y, tx, ty, col, S_ ? 220 : 90); cv.circle(tx, ty, S_ ? 4 : 3, S_ ? RGBc(255, 255, 255) : col, false); cv.fill(x - 4, y - 4, 9, 9, S_ ? RGBc(255, 255, 255) : (hov.t == T_CAM && hov.i == (int)i) ? RGBc(255, 255, 160) : col); cv.fill(x - 2, y - 2, 5, 5, E->fresh((int)i) ? RGBc(20, 20, 20) : RGBc(220, 40, 40)); cv.text(x + 7, y - 12, c.name.c_str(), col); }
        // tool ghosts
        if (tool == TOOL_ROOM || (sel.t == T_ROOM && drag && dragMoved)) {   // the wall-gap guides: where a neighbouring room's walls may go
            float W_ = s.wallT; for (auto& e : edgesOf(floor, tool == TOOL_ROOM ? -1 : sel.i)) { P2 p0 = add2(add2(e.a, mul2(e.n, W_)), mul2(e.d, -W_)); float L = e.L + 2 * W_;
                for (float u = 0; u < L; u += .3f) dline(cv, scr(add2(p0, mul2(e.d, u))), scr(add2(p0, mul2(e.d, tmin(L, u + .15f)))), RGBc(120, 200, 255), 1, 110); } }
        if (tool == TOOL_ROOM && inMap) { P2 p = snapRoomPt(w(g_in.mx, g_in.my), -1); P2 q = scr(p); cv.circle((int)q.x, (int)q.z, 3, RGBc(255, 255, 120), false);
            if (rectDrag) { std::vector<P2> R = rectPts(rectA, rectB); bool cutting = key(VK_CONTROL); u32 col = cutting ? RGBc(255, 90, 80) : RGBc(255, 255, 120);
                for (int i = 0; i < 4; i++) dline(cv, scr(R[i]), scr(R[(i + 1) % 4]), col, 2);
                char sz[64]; snprintf(sz, sizeof sz, "%s x %s m%s", fs(fabsf(rectA.x - rectB.x)).c_str(), fs(fabsf(rectA.z - rectB.z)).c_str(), cutting ? "  CUT" : ""); P2 q2 = scr(rectB); cv.text((int)q2.x + 8, (int)q2.z - 18, sz, col); }
            for (size_t i = 0; i + 1 < drawPts.size(); i++) dline(cv, scr(drawPts[i]), scr(drawPts[i + 1]), RGBc(255, 255, 120), 2);
            if (!drawPts.empty()) { dline(cv, scr(drawPts.back()), q, RGBc(255, 255, 120), 1, 160); if (drawPts.size() >= 2) dline(cv, q, scr(drawPts[0]), RGBc(255, 255, 120), 1, 70); for (auto& d : drawPts) { P2 e = scr(d); cv.fill((int)e.x - 2, (int)e.z - 2, 5, 5, RGBc(255, 255, 120)); } }
            snprintf(b, sizeof b, "%.2f, %.2f", p.x, p.z); cv.text((int)q.x + 8, (int)q.z + 6, b, RGBc(255, 255, 160)); }
        if (doorDrag) dline(cv, scr(doorA), P((float)g_in.mx, (float)g_in.my), tool == TOOL_DOOR ? RGBc(255, 130, 40) : RGBc(90, 200, 255), 3);
        if (tool == TOOL_SELECT && hoverIn && !valid(hov) && inMap) cv.circle((int)sx(hover.x), (int)sy(hover.z), (int)tmax(2.0f, .25f * zoom), RGBc(255, 255, 120), false);
        if (valid(hov) && hov != sel && inMap) { std::string n = nameOf(hov); cv.text(g_in.mx + 12, g_in.my + 10, n.c_str(), RGBc(255, 255, 180)); }
        int y0 = 32; cv.text(6, y0, s.name.c_str(), RGBc(255, 230, 120)); snprintf(b, sizeof b, "%s%s", s.path.c_str(), dirty ? "  (unsaved)" : ""); cv.text(6, y0 + TXT_LH, b, RGBc(150, 150, 150));
        const char* hint = 0;
        if (zoneEdit) hint = "ZONE: click to add points, backspace removes, right click or Z finishes";
        else if (tool == TOOL_ROOM) hint = drawPts.empty() ? "ROOM: drag a rectangle (over a room = merge into it, ctrl = cut out), or click corners one by one" : "ROOM: click the first corner, Enter or right click to close; backspace undoes a corner";
        else if (tool == TOOL_DOOR) hint = "DOOR: click a wall for a 1 m door, or drag along it for its width";
        else if (tool == TOOL_WINDOW) hint = "WINDOW: click a wall, or drag along it";
        else if (tool != TOOL_SELECT) hint = "click to place (shift keeps the tool)";
        if (hint) { int tw = Canvas::textW(hint); cv.blend(4, H - 40, tw + 8, 16, 0, 170); cv.text(8, H - 36, hint, RGBc(255, 255, 120)); }
        if (statusT > 0) { int tw = Canvas::textW(status.c_str()); cv.blend(4, H - 22, tw + 8, 16, 0, 170); cv.text(8, H - 18, status.c_str(), RGBc(255, 255, 255)); }
        cv.noclip();
    }

    void drawToolbar(Canvas& cv) {
        Scene& s = S(); cv.fill(0, 0, mapW, 26, RGBc(34, 36, 43)); cv.fill(0, 26, mapW, 1, RGBc(70, 74, 84)); char b[128];
        snprintf(b, sizeof b, "Floor: %s  v", s.floors[floor].name.c_str()); int fw = tmax(96, Canvas::textW(b) + 16);
        if (button(cv, 4, 4, fw, b, floorMenu)) { floorMenu = !floorMenu; g_in.lbHit = false; }
        int need = 0; for (int t = 0; t < TOOL_COUNT; t++) { snprintf(b, sizeof b, "%c %s", toolKey(t), TOOL_NAMES[t]); need += Canvas::textW(b) + 15; } bool shortL = fw + 14 + need > mapW - 4;   // tight: drop the number prefixes
        int x = fw + 14; for (int t = 0; t < TOOL_COUNT; t++) { if (shortL) snprintf(b, sizeof b, "%s", TOOL_NAMES[t]); else snprintf(b, sizeof b, "%c %s", toolKey(t), TOOL_NAMES[t]); int bw = Canvas::textW(b) + (shortL ? 8 : 12); if (x + bw > mapW - 4) break; if (button(cv, x, 4, bw, b, tool == t)) { tool = t; drawPts.clear(); zoneEdit = false; g_in.lbHit = false; } x += bw + 3; }
        if (floorMenu) {
            int y = 26, mw = 210; int n = (int)s.floors.size(); cv.fill(4, y, mw, 18 * (n + 2) + 4, RGBc(28, 30, 36)); cv.frame(4, y, mw, 18 * (n + 2) + 4, RGBc(90, 96, 110));
            for (int i = n - 1; i >= 0; i--) { snprintf(b, sizeof b, "%s   (%s m)", s.floors[i].name.c_str(), fs(s.floors[i].elev).c_str()); if (button(cv, 6, y + 2, mw - 4, b, i == floor)) { floor = i; sel = Sel(); floorMenu = false; drawPts.clear(); g_in.lbHit = false; } y += 18; }
            if (button(cv, 6, y + 2, mw - 4, "+ new floor  (ctrl+N)", false)) { newFloor(); floorMenu = false; g_in.lbHit = false; } y += 18;
            if (button(cv, 6, y + 2, mw - 4, "- delete this floor", false)) { deleteFloor(); floorMenu = false; g_in.lbHit = false; }
            if (g_in.lbHit) floorMenu = false;
        }
    }

    void drawPanel(Canvas& cv) {
        Scene& s = S(); int px0 = mapW + 8, pw = W - px0 - 8; char b[256]; cv.fill(mapW, 0, W - mapW, H, RGBc(30, 32, 38)); cv.fill(mapW, 0, 1, H, RGBc(70, 74, 84));
        // preview: the selected camera, else the camera whose zone holds the selection (or the last one shown) on this floor
        int pc = -1; if (sel.t == T_CAM && valid(sel)) pc = sel.i;
        else { P2 at = valid(sel) ? objPos(sel) : hover; for (int i = 0; i < (int)s.cams.size() && pc < 0; i++) if (s.cams[i].floor == floor && pointInPoly(s.cams[i].zone, at)) pc = i;
            if (pc < 0 && prevCam >= 0 && prevCam < (int)s.cams.size() && s.cams[prevCam].floor == floor) pc = prevCam; for (int i = 0; i < (int)s.cams.size() && pc < 0; i++) if (s.cams[i].floor == floor) pc = i; }
        prevCam = pc; int pvH = psx::SH * pv;
        if (pc >= 0) {
            bool fr = E->fresh(pc); float e = s.elev(floor); vec3 ap = hoverIn ? V(hover.x, e, hover.z) : (s.spawnFloor == floor ? V(s.spawn.x, e, s.spawn.z) : V(-999, e, -999)); float ay = atan2f(s.cams[pc].pos.x - ap.x, -(s.cams[pc].pos.z - ap.z));
            for (size_t i = 0; i < s.enemies.size(); i++) if (s.enemies[i].floor == floor) E->extras.push_back({ zombiePose(Z_IDLE, 0, i * 1.7f), V(s.enemies[i].p.x, e, s.enemies[i].p.z), s.enemies[i].yaw, zombieKind(s.enemies[i].kind, (int)i), Z_IDLE, 0, i * 1.7f, 0 });
            bool pm = tool == TOOL_PAINT; E->wm.showPaint = pm;
            Key k = E->chr.anims.sample(A_IDLE, 0); E->frame(pc, live || !fr || pm, ap.x > -900 && !pm, k, ap, ay, 0, 0, 0, 0, ap); prev.resize(psx::SW * psx::SH); E->gpu.display(prev.data()); E->wm.showPaint = false;
            for (int y = 0; y < pvH; y++) for (int x = 0; x < psx::SW * pv; x++) cv.pset(px0 + x, 8 + y, prev[(y / pv) * psx::SW + x / pv]);
            cv.frame(px0 - 1, 7, psx::SW * pv + 2, pvH + 2, CAMCOL[pc % 8]);
            if (pm) {   // painting straight onto what the camera sees
                paintPvHover = false; int mx = g_in.mx, my = g_in.my;
                if (mx >= px0 && mx < px0 + psx::SW * pv && my >= 8 && my < 8 + pvH) { psx::Gte g = E->camGte(pc); vec3 d = camRay(g, (mx - px0 + .5f) / pv, (my - 8 + .5f) / pv); float t = 200; int ti = s.bvh.hit(s.cams[pc].pos, d, t);
                    if (ti >= 0) { vec3 p = s.cams[pc].pos + d * t, n = s.faces[s.bvh.tris[ti].face].nrm; if (dot(n, d) > 0) n = n * -1.0f; paintPvHover = true; paintHitP = p; paintHitN = n;
                        cv.clip(px0, 8, psx::SW * pv, pvH); brushRing(cv, g, p, n, px0, 8, pv); cv.noclip(); if (g_in.lb) dabAt(p, n); } }
                snprintf(b, sizeof b, "%s  PAINT VIEW (unlit)  brush %.2f m", s.cams[pc].name.c_str(), paintR); cv.blend(px0, 8, Canvas::textW(b) + 8, 15, 0, 150); cv.text(px0 + 4, 11, b, RGBc(255, 230, 90));
            } else {
            const char* tag = (live || !fr) ? (fr ? "LIVE POLYGONS" : (pc < (int)E->bgs.size() && E->bgs[pc].ok ? "STALE - B to rebake" : "NOT BAKED - B to bake")) : "BAKED BACKGROUND"; snprintf(b, sizeof b, "%s  %s", s.cams[pc].name.c_str(), tag);
            cv.blend(px0, 8, Canvas::textW(b) + 8, 15, 0, 150); cv.text(px0 + 4, 11, b, fr && !live ? RGBc(140, 255, 140) : RGBc(255, 170, 90)); }
        } else { cv.fill(px0, 8, psx::SW * pv, pvH, RGBc(12, 12, 14)); cv.text(px0 + 10, 20, "no camera on this floor - 7 Camera tool or C", RGBc(200, 200, 200)); }
        int y = 14 + pvH;
        // actions
        { const char* L[] = { "Room view", "Copy changes", "Paste", "Save", "Bake", "Play" }; int bx = px0; for (int i = 0; i < 6; i++) { int bw = Canvas::textW(L[i]) + 14; if (bx + bw > px0 + pw) { bx = px0; y += 21; }
            bool on = i == 0 && roomWin; if (button(cv, bx, y, bw, L[i], on)) { g_in.lbHit = false; if (editField >= 0) commitEdit();
                if (i == 0) { roomWin = !roomWin; if (!roomWin) roomWinClosedByUser = true; } if (i == 1) exportShare(key(VK_SHIFT)); if (i == 2) pasteScene(); if (i == 3) save(); if (i == 4) startBake(key(VK_SHIFT), false); if (i == 5) { if (dirty) save(); wantPlay = true; playFromMouse = false; } }
            bx += bw + 4; } y += 26; }
        // properties
        if (valid(sel) && !more.empty()) snprintf(b, sizeof b, "%d selected  (panel: %s %s)", (int)more.size() + 1, TYPE_NAMES[sel.t], nameOf(sel).c_str());
        else if (valid(sel)) snprintf(b, sizeof b, "%s: %s", TYPE_NAMES[sel.t], nameOf(sel).c_str()); else snprintf(b, sizeof b, "floor %s  (nothing selected)", s.floors[floor].name.c_str());
        cv.fill(px0, y, pw, 17, RGBc(44, 48, 60)); cv.text(px0 + 4, y + 3, b, RGBc(255, 230, 140));
        if (valid(sel) && sel.t != T_SPAWN) { const char* dl = more.empty() ? "delete" : "delete all"; int dw = Canvas::textW(dl) + 12;   // removes the selection (Del / Backspace too)
            if (button(cv, px0 + pw - dw - 1, y, dw, dl, false)) { g_in.lbHit = false; if (editField >= 0) commitEdit(); deleteSel(); } }
        y += 20;
        int lw = 104, vx = px0 + lw, vw = pw - lw; int helpTop = H - 7 * TXT_LH - 8;
        for (int k = 0; k < (int)fields.size();) {
            int n = 1; while (k + n < (int)fields.size() && fields[k + n].sameRow) n++;
            int rh = 16; std::vector<std::string> mlines;
            if (n == 1 && fields[k].multi) { Field& f = fields[k]; bool ed = editField == k && editSel == sel; if (!ed) { mlines = wrap(f.val.empty() ? "(click to write one)" : f.val, vw - 8); if (mlines.size() > 6) mlines.resize(6); rh = 16 + 13 * ((int)mlines.size() - 1); } }
            if (y + rh > helpTop - 4) break;
            cv.text(px0, y + 3, fields[k].label.c_str(), RGBc(150, 156, 170));
            for (int j = 0; j < n; j++) {
                int fk = k + j; Field& f = fields[fk]; bool ed = editField == fk && editSel == sel;
                int cx = vx + vw * j / n, cw = vw * (j + 1) / n - vw * j / n - (j < n - 1 ? 4 : 0);
                bool over = g_in.mx >= cx && g_in.mx < cx + cw && g_in.my >= y && g_in.my < y + rh;
                u32 bg = ed ? RGBc(20, 22, 30) : f.ro ? RGBc(30, 32, 38) : over ? RGBc(52, 56, 68) : RGBc(40, 43, 52); cv.fill(cx, y, cw, rh, bg);
                if (ed) cv.frame(cx, y, cw, rh, RGBc(255, 210, 90)); else if (!f.ro) cv.frame(cx, y, cw, rh, over && f.wheel ? RGBc(110, 140, 200) : RGBc(60, 64, 76));
                int tx = cx + 4; if (!f.sub.empty()) { cv.text(tx, y + 3, f.sub.c_str(), RGBc(120, 170, 120)); tx += Canvas::textW(f.sub.c_str()) + 5; } int tw = cx + cw - tx - 3;
                u32 tc = f.ro ? RGBc(150, 150, 150) : f.cycle ? RGBc(150, 220, 255) : RGBc(235, 235, 235); if (f.multi && f.val.empty() && !ed) tc = RGBc(120, 120, 130);
                if (ed) { std::string t = editBuf; while (!t.empty() && Canvas::textW(t.c_str()) > tw - 4) t.erase(0, 1); if (editAll && !t.empty()) cv.fill(tx - 1, y + 2, Canvas::textW(t.c_str()) + 2, 12, RGBc(60, 80, 140)); cv.text(tx, y + 3, t.c_str(), tc);
                    if (((int)(GetTickCount() / 400)) & 1) cv.fill(tx + 1 + Canvas::textW(t.c_str()), y + 2, 1, 12, RGBc(255, 230, 120)); }
                else if (!mlines.empty()) { for (size_t li = 0; li < mlines.size(); li++) textClip(cv, tx, y + 3 + 13 * (int)li, mlines[li], tw, tc); }
                else textClip(cv, tx, y + 3, f.cycle ? "< " + f.val + " >" : f.val, tw, tc);
                if (over && g_in.wheel && f.wheel && !f.ro) {   // scroll: shift = 10x, ctrl = 0.1x; one undo step per field per burst
                    if (editField >= 0) commitEdit(); DWORD now = GetTickCount(); if (fk != wheelField || wheelSel != sel || now - wheelT > 1200) snapshot(); wheelField = fk; wheelSel = sel; wheelT = now;
                    float mul = key(VK_SHIFT) ? 10.0f : key(VK_CONTROL) ? .1f : 1.0f; f.wheel(g_in.wheel * mul); if (f.geo) geom(); else changed(); g_in.wheel = 0; }
                if (over && (g_in.lbHit || g_in.rbHit) && !f.ro) {
                    if (f.cycle) { if (editField >= 0) commitEdit(); snapshot(); f.cycle(g_in.rbHit ? -1 : 1); if (f.geo) geom(); else changed(); g_in.rbHit = false; }
                    else if (!ed && g_in.lbHit) { if (editField >= 0) commitEdit(); buildFields(); beginEdit(fk); } g_in.lbHit = false; }
            }
            y += rh + 3; k += n;
        }
        if (g_in.lbHit && editField >= 0 && g_in.mx >= mapW) commitEdit();
        if (editField >= 0) { cv.text(px0, y + 2, "Enter sets it, Tab next field, Esc cancels", RGBc(255, 210, 90)); }
        // help
        const char* help[] = { "1-9, 0, P tools (0 paint, P props)  click select  drag move  Del delete  ctrl+D copy", "Q/E rotate 15 (shift 1)  arrows nudge  F2 rename  R room view",
            "ctrl+Z undo  ctrl+Y redo  ctrl+C copy changes (shift: whole scene)", "cam: Z zone  X clear  [ ] fov  PgUp/Dn height  Home/End aim",
            "ctrl+N new floor  ctrl+PgUp/Dn floor  ctrl+I plan  ctrl+T tidy walls", "B bake  shift+B all  space live/baked  W walk mask  F fit",
            "Enter play  shift+Enter from mouse  ctrl+S save  F5 reload" };
        for (int i = 0; i < 7; i++) cv.text(px0, helpTop + i * TXT_LH, help[i], RGBc(130, 136, 150));
        if (baking) { int bw = pw; float f = (bakeDone + (float)prog.rows / tmax(1, prog.total)) / tmax(1, bakeTotal); cv.fill(px0, H - 8, bw, 5, RGBc(50, 50, 60)); cv.fill(px0, H - 8, (int)(bw * f), 5, RGBc(255, 170, 60));
            snprintf(b, sizeof b, "baking %d/%d: %s", tmin((int)bakeDone + 1, bakeTotal), bakeTotal, bakeCur >= 0 && snap && bakeCur < (int)snap->cams.size() ? snap->cams[bakeCur].name.c_str() : ""); cv.blend(px0, helpTop - 18, Canvas::textW(b) + 8, 15, 0, 200); cv.text(px0 + 4, helpTop - 15, b, RGBc(255, 200, 120)); }
    }

    // ---- the room window: the selected room alone, orbiting, through the same PS1 pipeline, plus what is in it ----
    std::string roomTitle() const { const Scene& s = E->sc; if (roomShown < 0 || roomShown >= (int)s.rooms.size()) return "re - room"; return "re - room: " + s.rooms[roomShown].name + " (" + s.floors[s.rooms[roomShown].floor].name + ")"; }
    void roomView(Canvas& cv, int cw, int ch, float dt) {
        Scene& s = S(); cw = tmax(330, cw); ch = tmax(300, ch); cv.resize(cw, ch); cv.clear(RGBc(24, 26, 31)); char b[256];
        if (sel.t == T_ROOM && valid(sel)) roomShown = sel.i; else if (valid(sel) && sel.t != T_ROOM) { int r = s.roomAt(objFloor(sel), objPos(sel)); if (r >= 0) roomShown = r; }
        if (roomShown < 0 || roomShown >= (int)s.rooms.size() || s.rooms[roomShown].pts.size() < 3) { cv.text(12, 12, "select a room on the map (or anything inside one)", RGBc(220, 220, 220)); return; }
        const Room& r = s.rooms[roomShown]; float e = s.elev(r.floor); P2 c = centroid(r.pts); float rad = 0; for (auto& p : r.pts) rad = tmax(rad, len2d(sub2(p, c)));
        if (g_rin.lb) { orbYaw += (g_rin.mx - orbLX) * .01f; orbPitch = clampf(orbPitch + (g_rin.my - orbLY) * .01f, .1f, 1.45f); } else orbYaw += dt * .25f; orbLX = g_rin.mx; orbLY = g_rin.my;
        if (g_rin.wheel) orbDist = clampf(orbDist * (g_rin.wheel > 0 ? 1 / 1.15f : 1.15f), .3f, 4); if (orbDist <= 0) orbDist = 1; g_rin.wheel = 0;
        float dist = (rad * 1.7f + 2.5f) * orbDist; vec3 tgt = V(c.x, e + r.h * .35f, c.z); vec3 eye = tgt + V(sinf(orbYaw) * cosf(orbPitch), sinf(orbPitch), -cosf(orbYaw) * cosf(orbPitch)) * dist;
        using namespace psx; Engine& en = *E; en.gpu.beginFrame(); en.ot.clear(); en.gpu.clearDraw(RGBc(14, 14, 18)); en.gpu.bgMask = 0; Gte g; g.setCamera(eye, tgt, 50);
        LightRig L = en.rigAt(tgt); L.fogNear = 1e6f; L.fogFar = 2e6f; bool fog = S_fog(); en.wm.showPaint = tool == TOOL_PAINT; en.wm.draw(en.ot, g, L, roomShown, r.floor); en.wm.showPaint = false;
        P2 fp = s.nearestWalkable(r.floor, c); if (pointInPoly(r.pts, fp)) { Key k = en.chr.anims.sample(A_IDLE, 0); LightRig cl = en.rigAt(V(fp.x, e + 1.1f, fp.z)); cl.fogNear = 1e6f; cl.fogFar = 2e6f; en.chr.shadow(en.ot, g, V(fp.x, e, fp.z), .85f); en.chr.draw(en.ot, g, cl, k, V(fp.x, e, fp.z), atan2f(eye.x - fp.x, -(eye.z - fp.z)), 0); }
        for (auto& l : s.lights) if (l.floor == r.floor && pointInPoly(r.pts, P(l.p.x, l.p.z))) en.chr.glowAt(en.ot, g, l.p, .18f, 1);
        en.ot.draw(en.gpu); (void)fog; rbuf.resize(SW * SH); en.gpu.display(rbuf.data());
        int sc_ = tmax(1, tmin(cw / SW, (ch - 150) / SH)); int ox = (cw - SW * sc_) / 2; for (int y = 0; y < SH * sc_; y++) for (int x = 0; x < SW * sc_; x++) cv.pset(ox + x, 6 + y, rbuf[(y / sc_) * SW + x / sc_]);
        int y = 12 + SH * sc_, x0 = 10, tw = cw - 20;
        snprintf(b, sizeof b, "%s  -  %s, %.1f m2, %.1f m high", r.name.c_str(), s.floors[r.floor].name.c_str(), fabsf(polyArea(r.pts)), r.h); cv.text(x0, y, b, RGBc(255, 230, 140)); y += TXT_LH + 2;
        if (!r.desc.empty()) for (auto& l : wrap(r.desc, tw)) { cv.text(x0, y, l.c_str(), RGBc(220, 220, 220)); y += TXT_LH; }
        snprintf(b, sizeof b, "floor %s, walls %s, ceiling %s", MAT_NAMES[r.fmat], MAT_NAMES[r.wmat], MAT_NAMES[r.cmat]); cv.text(x0, y, b, RGBc(150, 156, 170)); y += TXT_LH + 4;
        auto list = [&](const char* head, std::vector<std::string> items) { if (items.empty()) return; std::string t = std::string(head) + ": "; for (size_t i = 0; i < items.size(); i++) t += (i ? ", " : "") + items[i]; for (auto& l : wrap(t, tw)) { if (y > ch - 14) return; cv.text(x0, y, l.c_str(), RGBc(200, 205, 215)); y += TXT_LH; } };
        std::vector<std::string> dv, bv, lv, kv;
        for (auto& o : s.openings) { if (o.floor != r.floor) continue; P2 mid = mul2(add2(o.a, o.b), .5f); bool on = false; for (size_t i = 0; i < r.pts.size(); i++) if (segDist(mid, r.pts[i], r.pts[(i + 1) % r.pts.size()]) < o.depth * .5f + .05f) on = true; if (!on) continue;
            std::string t = o.name; if (o.door) { int other = -1; P2 d = sub2(o.b, o.a); float L = len2d(d); if (L > .01f) { P2 n = P(-d.z / L, d.x / L); for (int sd = -1; sd <= 1; sd += 2) { int q = s.roomAt(r.floor, add2(mid, mul2(n, sd * (o.depth * .5f + .2f)))); if (q >= 0 && q != roomShown) other = q; } }
                if (!o.link.empty()) t += " (to " + o.link + ")"; else if (other >= 0) t += " (to " + s.rooms[other].name + ")"; if (o.type == DOOR_OPEN) t += " [open]"; } else t += " [window]"; dv.push_back(t); }
        for (auto& bx : s.boxes) if (bx.floor == r.floor && pointInPoly(r.pts, bx.c)) bv.push_back(bx.name);
        for (auto& l : s.lights) if (l.floor == r.floor && pointInPoly(r.pts, P(l.p.x, l.p.z))) lv.push_back(l.name);
        for (auto& k : s.cams) if (k.floor == r.floor && (pointInPoly(r.pts, P(k.pos.x, k.pos.z)) || (!k.zone.empty() && pointInPoly(r.pts, centroid(k.zone))))) kv.push_back(k.name);
        list("doors", dv); list("objects", bv); list("lights", lv); list("cameras", kv);
        if (y < ch - 14) cv.text(x0, ch - 16, "drag to orbit, wheel to zoom", RGBc(110, 116, 130));
    }
    static bool S_fog() { return psx::S.fog; }

    void openDialog() {
        char file[MAX_PATH] = { 0 }; OPENFILENAMEA o = {}; o.lStructSize = sizeof o; o.lpstrFilter = "Scene files (*.scn)\0*.scn\0All files\0*.*\0"; o.lpstrFile = file; o.nMaxFile = MAX_PATH; o.Flags = OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;
        if (!GetOpenFileNameA(&o)) return; if (dirty) save(); Scene n; if (!n.load(file)) { say("could not open: " + n.err); return; } E->sc = n; E->rebuild(); E->loadBgs(); plans.clear(); opened(); say(std::string("opened ") + file);
    }
};
