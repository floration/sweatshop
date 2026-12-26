// sets.h - texture sets made by ggtexture: drawing them in the background, saving, loading, and sending them to the games
#pragma once
#include "edit.h"
#include "setexport.h"
#include <condition_variable>
#include <deque>
#include <mutex>

// ---- the worker: one thread draws everything, the editor never waits for it ----
enum { GJ_THUMB, GJ_PIC, GJ_EXPORT };
struct GenJob { int kind = GJ_PIC; ggtex::Set set; int tex = 0, mat = -1; float scale = 1; u32 ver = 0; std::shared_ptr<ExSet> ex; };
struct GenOut { GenJob j; Pic pic; std::string msg; bool end = true, ok = true; };
struct Gen { std::thread th; std::mutex m; std::condition_variable cv; std::deque<GenJob> q; std::vector<GenOut> out; std::atomic<bool> stop{ false }; int busy = 0; u32 draftVer = 0; };
static Gen* g_gen = nullptr;
static Pic shrink(const ggtex::Shot& s, int size) { Pic p; int k = std::max(1, std::max(s.w, s.h) / size); p.w = std::max(1, s.w / k); p.h = std::max(1, s.h / k); p.px.resize((size_t)p.w * p.h); for (int y = 0; y < p.h; y++) for (int x = 0; x < p.w; x++) { u32 c[3] = {}; for (int j = 0; j < k; j++) for (int i = 0; i < k; i++) { u32 v = s.lit[(size_t)(y * k + j) * s.w + x * k + i]; for (int b = 0; b < 3; b++) c[b] += v >> (8 * b) & 255; } int n = k * k; p.px[(size_t)y * p.w + x] = c[0] / n | c[1] / n << 8 | c[2] / n << 16 | 0xFF000000u; } return p; }
static void genLoop(Gen* g) {
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    auto send = [&](GenOut&& o, bool done) { { std::lock_guard<std::mutex> l(g->m); g->out.push_back(std::move(o)); if (done) g->busy--; } if (A.hwnd) PostMessageW(A.hwnd, WM_APP, 0, 0); };
    for (;;) {
        GenJob j; { std::unique_lock<std::mutex> l(g->m); g->cv.wait(l, [&] { return g->stop || !g->q.empty(); }); if (g->stop) return; size_t k = 0; for (size_t i = 1; i < g->q.size(); i++) if (g->q[i].kind < g->q[k].kind) k = i; j = g->q[k]; g->q.erase(g->q.begin() + k); g->busy++; }
        GenOut o; o.j = j; if (j.kind == GJ_EXPORT) { o.msg = exportSet(*j.ex, [&](const std::string& s) { GenOut t; t.j.kind = GJ_EXPORT; t.msg = s; t.end = false; send(std::move(t), false); }, g->stop); o.ok = o.msg.empty(); }
        else { ggtex::Shot s; o.ok = ggtex::render(j.set, j.tex, j.scale, false, s); if (o.ok) { if (j.kind == GJ_THUMB) o.pic = shrink(s, 96); else { o.pic.w = s.w; o.pic.h = s.h; o.pic.px = std::move(s.lit); } } } send(std::move(o), true);
    }
}
static void genPut(const GenJob& j) { if (!g_gen) g_gen = new Gen; { std::lock_guard<std::mutex> l(g_gen->m); g_gen->q.push_back(j); } if (!g_gen->th.joinable()) g_gen->th = std::thread(genLoop, g_gen); g_gen->cv.notify_one(); }
static bool genBusy() { if (!g_gen) return false; std::lock_guard<std::mutex> l(g_gen->m); return g_gen->busy > 0 || !g_gen->q.empty() || !g_gen->out.empty(); }
static void genStop() { if (!g_gen) return; { std::lock_guard<std::mutex> l(g_gen->m); g_gen->stop = true; g_gen->q.clear(); } g_gen->cv.notify_all(); if (g_gen->th.joinable()) g_gen->th.join(); g_gen = nullptr; }

// ---- sets that are saved, and so have textures in the Textures tab ----
static bool g_expSets = true;   // g_expSets: Export writes the sets of the map as well
static std::string setsDir() { return A.dir + "\\sets"; }
static std::string setPath(const std::string& n) { return setsDir() + "\\" + n + ".ggt"; }
static std::string cleanName(const std::string& s, size_t most) { std::string n; for (char c : s) { c = (char)tolower((u8)c); n += (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ? c : '_'; } while (!n.empty() && n.back() == '_') n.pop_back(); while (!n.empty() && n[0] == '_') n.erase(0, 1); return n.substr(0, most); }   // letters every one of the games takes
static std::string setName(const std::string& s) { std::string n = cleanName(s, 16); for (const char* no : { "dev", "base", "tools", "editor", "common", "textures" }) if (n == no) n += "_set"; return n; }
static u64 fileStamp(const std::string& f) { WIN32_FILE_ATTRIBUTE_DATA d; return GetFileAttributesExW(widen(f).c_str(), GetFileExInfoStandard, &d) ? (u64)d.ftLastWriteTime.dwHighDateTime << 32 | d.ftLastWriteTime.dwLowDateTime : 0; }
static int setFind(const std::string& n) { for (size_t i = 0; i < g_sets.size(); i++) if (g_sets[i].name == n) return (int)i; return -1; }
static std::string readText(const std::string& f) { std::vector<u8> d; readFile(f, d); return std::string((const char*)d.data(), d.size()); }

static void setLoad(int mi) {   // a gray stand-in of the right size until the picture is there
    Material& m = g_mats[mi]; const TSet& s = g_sets[m.gset]; Pic p; p.w = m.w; p.h = m.h; p.px.assign((size_t)p.w * p.h, 0xFF6E6C68u); setPic(m, std::move(p)); GenJob j; j.set = s.set; j.tex = m.gtex; j.mat = mi; j.scale = s.px / 1024.f; genPut(j);
}
static void setHotspots(TSet& s) {   // the pieces of the trim sheet, unless somebody already cut it differently
    const auto& li = ggtex::list(s.set); for (size_t i = 0; i < li.size(); i++) { if (li[i].kind != ggtex::K_SHEET) continue; const Material& m = g_mats[s.mats[i]]; std::string n = lower(m.name); auto it = g_hot.find(n); if (it != g_hot.end() && it->second.w == m.w && it->second.h == m.h) continue; const int k = ggtex::SHEET / m.w; HotTex t; t.w = m.w; t.h = m.h; for (int c = 1; c < ggtex::NCELL; c++) { const auto& q = ggtex::CELLS[c]; if (q.x) t.lines.push_back({ true, q.x / k, q.y / k, (q.y + q.h) / k }); else t.lines.push_back({ false, q.y / k, 0, m.w }); } hotCells(t); for (auto& c : t.cells) if (c.w == t.w) c.tile = HT_HORZ; g_hot[n] = t; }
}
static void rescaleSet(int si, double k) {   // the pictures got another size, so everything that shows them follows, in the past and the future of undo too
    std::map<const Brush*, BrushP> done; auto fix = [&](FaceTex& t) { t.U = t.U * k; t.V = t.V * k; t.uo *= k; t.vo *= k; }; auto swap = [&](BrushP& b) { auto it = done.find(b.get()); if (it == done.end()) { bool any = false; for (auto& f : b->f) any |= g_mats[f.t.mat].gset == si; BrushP n = b; if (any) { n = std::make_shared<Brush>(*b); for (auto& f : n->f) if (g_mats[f.t.mat].gset == si) fix(f.t); } done[n.get()] = n; it = done.insert({ b.get(), n }).first; } b = it->second; };
    std::vector<BrushP> hold; auto all = [&](Map& m) { for (auto& b : m.br) { hold.push_back(b); swap(b); } for (auto& s : m.stairs) { for (auto& b : s.second.made) { hold.push_back(b); swap(b); } for (auto& p : s.second.part) if (g_mats[p.t.mat].gset == si) { fix(p.t); p.stepU *= k; p.stepV *= k; } } for (auto& s : m.pipes) { for (auto& b : s.second.made) { hold.push_back(b); swap(b); } for (auto& t : s.second.t) if (g_mats[t.mat].gset == si) { t.su *= k; t.sv *= k; t.ou *= k; t.ov *= k; } } for (auto& s : m.cliffs) { for (auto& b : s.second.made) { hold.push_back(b); swap(b); } for (auto& t : s.second.t) if (g_mats[t.mat].gset == si) { t.su *= k; t.sv *= k; t.ou *= k; t.ov *= k; } } }; all(M); for (auto& m : g_undo) all(m); for (auto& m : g_redo) all(m); g_rev++;
}
static int setUse(const std::string& name, const ggtex::Set& set, int px, double units) {   // makes or updates the textures of a set
    int si = setFind(name); if (si < 0) { si = (int)g_sets.size(); g_sets.push_back(TSet()); g_sets[si].name = name; } TSet& s = g_sets[si]; const double k = s.set ? (double)px / s.px : 1; if (k != 1) rescaleSet(si, k); for (int m : s.mats) { g_mats[m].gset = -1; g_mats[m].wad.clear(); g_mats[m].wadFile.clear(); } std::vector<int> old = s.mats; s.set = set; s.px = px; s.units = units; s.mats.clear(); s.files.clear(); s.wads.clear();
    const auto& li = ggtex::list(set); std::set<std::string> used; for (size_t i = 0; i < li.size(); i++) {
        std::string b = cleanName(li[i].name, 14), f = b.empty() ? "tex" : b; for (int n = 2; !used.insert(f).second; n++) f = b.substr(0, 11) + "_" + std::to_string(n); const std::string full = name + "/" + f; int mi = matFind(full); if (mi < 0) { Material m; m.name = full; mi = (int)g_mats.size(); g_mats.push_back(m); g_matIx[lower(full)] = mi; }
        Material& m = g_mats[mi]; m.folder = name; m.file.clear(); m.wadOff = -1; m.gset = si; m.gtex = (int)i; m.missing = m.loaded = false; m.w = std::max(16, li[i].w * px / 1024); m.h = std::max(16, li[i].h * px / 1024); m.wad = wadName(name, f); const std::string& hd = g_gameDir[g_save.game == G_HL ? G_HL : G_Q1]; m.wadFile = hd.empty() ? "" : setWad(hd, name); m.dirty = true; s.mats.push_back(mi); s.files.push_back(f); s.wads.push_back(m.wad);
    } for (int m : old) if (g_mats[m].gset < 0) { g_mats[m].loaded = false; g_mats[m].file.clear(); loadMat(m); } setHotspots(s); g_rev++; return si;
}
static void readSetOpts(const std::string& n, int& px, double& units) { std::string t = readText(setsDir() + "\\" + n + ".opt"); int p = 0; double u = 0; if (sscanf(t.c_str(), "px %d units %lf", &p, &u) == 2) { if (p >= 128 && p <= 1024 && !(p & (p - 1))) px = p; if (u >= 16 && u <= 4096) units = u; } }
static int defaultPx() { return g_save.game == G_Q1 || g_save.game == G_Q2 || g_save.game == G_HL ? 256 : 512; }
static int setOpen(const std::string& n) { ggtex::Set s = ggtex::parse(readText(setPath(n))); if (!s) return -1; int px = defaultPx(); double u = 256; readSetOpts(n, px, u); int si = setUse(n, s, px, u); g_sets[si].stamp = fileStamp(setPath(n)); return si; }
static std::vector<std::string> filesIn(const std::string& dir, const char* ext) { std::vector<std::string> r; WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW(widen(dir + "\\*" + ext).c_str(), &fd); if (h == INVALID_HANDLE_VALUE) return r; const size_t e = strlen(ext); do { std::string s = narrow(fd.cFileName); if (s.size() > e && lower(s.substr(s.size() - e)) == ext) r.push_back(s.substr(0, s.size() - e)); } while (FindNextFileW(h, &fd)); FindClose(h); std::sort(r.begin(), r.end(), [](const std::string& a, const std::string& b) { return lower(a) < lower(b); }); return r; }
static void openSets() { g_setLoad = setLoad; for (auto& n : filesIn(setsDir(), ".ggt")) if (n == setName(n)) setOpen(n); }
static void fixFileSets() { for (auto& q : g_fileSets) { int si = setFind(q.first); if (si >= 0 && g_sets[si].px != q.second) rescaleSet(si, (double)g_sets[si].px / q.second); } g_fileSets.clear(); for (auto& s : g_sets) setHotspots(s); }   // a project from before the set got other pixels. Call with an empty undo list

// ---- the set being made or changed. The map only sees it once it is saved ----
static struct { ggtex::Set set, saved; std::string name, own, asked; int theme = 0, pal = 0, size = 1, px = 512, scroll = 0; u32 seed = 1; double units = 256; bool sheet = true, known = true; std::vector<Pic> th; u32 ver = 0; } TD;   // known: made here, so theme, colors and size are what the controls say
static void draftShow() { TD.ver++; TD.th.assign(ggtex::list(TD.set).size(), Pic()); if (g_gen) { std::lock_guard<std::mutex> l(g_gen->m); for (size_t i = g_gen->q.size(); i-- > 0;) if (g_gen->q[i].kind == GJ_THUMB) g_gen->q.erase(g_gen->q.begin() + i); } for (size_t i = 0; i < TD.th.size(); i++) { GenJob j; j.kind = GJ_THUMB; j.set = TD.set; j.tex = (int)i; j.scale = .1875f; j.ver = TD.ver; genPut(j); } A.wantFrame = true; }
static u32 newSeed() { static Rng r(GetTickCount() ^ 0x5bd1e995u); return 1 + r.next() % 99999; }
static void draftMake() { TD.set = ggtex::make(TD.theme, TD.pal, TD.seed, TD.size); if (TD.sheet) TD.set = ggtex::withSheet(TD.set, TD.seed); TD.known = true; draftShow(); }
static bool draftTake(const std::string& text, const std::string& name) { ggtex::Set s = ggtex::parse(text); if (!s) return false; TD.set = s; TD.name = setName(name); TD.own.clear(); TD.asked.clear(); TD.theme = ggtex::theme(s); TD.seed = ggtex::seed(s); TD.known = false; TD.pal = -1; TD.sheet = false; for (auto& i : ggtex::list(s)) TD.sheet |= i.kind == ggtex::K_SHEET; TD.scroll = 0; draftShow(); return true; }
static bool loadSet(const std::string& n) { if (!draftTake(readText(setPath(n)), n)) { say("The set %s could not be read", n.c_str()); return false; } TD.own = TD.name = n; TD.saved = TD.set; TD.px = defaultPx(); TD.units = 256; readSetOpts(n, TD.px, TD.units); say("Loaded the set %s", n.c_str()); return true; }
static bool saveSet() {
    std::string n = setName(TD.name); if (n.empty()) { say("Give the set a name first"); return false; } if (!TD.set) return false; const std::string f = setPath(n); if (exists(f) && n != TD.own && n != TD.asked) { TD.asked = n; say("There is already a set called %s. Save again to replace it", n.c_str()); return false; }
    makeDirs(setsDir()); std::string t = ggtex::text(TD.set), o = "px " + std::to_string(TD.px) + " units " + num(TD.units) + "\n"; if (!writeFile(f + ".tmp", t.data(), t.size()) || !MoveFileExW(widen(f + ".tmp").c_str(), widen(f).c_str(), MOVEFILE_REPLACE_EXISTING)) { DeleteFileW(widen(f + ".tmp").c_str()); say("Could not write the set"); return false; } writeFile(setsDir() + "\\" + n + ".opt", o.data(), o.size());
    int si = setUse(n, ggtex::parse(t), TD.px, TD.units); g_sets[si].stamp = fileStamp(f); g_density = (double)TD.px / TD.units; TD.name = TD.own = n; TD.saved = TD.set; TD.asked.clear(); g_view = n; g_texScroll = 0; g_collRev++; A.tab = TAB_TEX; say("Saved the set %s, %d textures", n.c_str(), (int)TD.th.size()); return true;
}
static bool deleteSet() { std::string n = setName(TD.name), f = setPath(n); if (n.empty() || !exists(f)) { say("Load the set you want to delete first"); return false; } if (!MoveFileExW(widen(f).c_str(), widen(f + ".deleted").c_str(), MOVEFILE_REPLACE_EXISTING)) { say("Could not delete the set"); return false; } TD.own.clear(); int si = setFind(n); if (si >= 0) g_sets[si].stamp = 0; say("Deleted the set %s. Maps that use it keep their textures until ggmap is closed", n.c_str()); return true; }
static void watchSets() {   // sets that ggtexture (or anything else) wrote again come in by themselves
    static double last = 0; double t = nowMs(); if (t - last < 1000) return; last = t; for (size_t i = 0; i < g_sets.size(); i++) { u64 s = fileStamp(setPath(g_sets[i].name)); if (!s || !g_sets[i].stamp || s == g_sets[i].stamp) continue; ggtex::Set n = ggtex::parse(readText(setPath(g_sets[i].name))); if (!n) continue; g_sets[i].stamp = s; std::string nm = g_sets[i].name; setUse(nm, n, g_sets[i].px, g_sets[i].units); if (TD.own == nm) { TD.set = TD.saved = n; TD.known = false; TD.pal = -1; draftShow(); } g_collRev++; say("The set %s changed on disk, so its textures are drawn again", nm.c_str()); }
}
static void genPoll() {
    watchSets(); if (!g_gen) return; std::vector<GenOut> o; { std::lock_guard<std::mutex> l(g_gen->m); o.swap(g_gen->out); } if (o.empty()) return; A.wantFrame = true;
    for (auto& r : o) { if (r.j.kind == GJ_THUMB) { if (r.j.ver == TD.ver && r.ok && r.j.tex < (int)TD.th.size()) TD.th[r.j.tex] = std::move(r.pic); } else if (r.j.kind == GJ_PIC) { Material& m = g_mats[r.j.mat]; if (r.ok && m.gset >= 0 && g_sets[m.gset].set == r.j.set && m.gtex == r.j.tex && m.w == r.pic.w && m.h == r.pic.h) setPic(m, std::move(r.pic)); } else if (!r.end) say("%s", r.msg.c_str()); else if (r.ok) say("The set %s is in %s", r.j.ex->name.c_str(), r.j.ex->dir.c_str()); else say("%s", r.msg.c_str()); }
}
static void genWait() { while (genBusy()) { genPoll(); Sleep(5); } }

// ---- to the games ----
static std::string gameDirFor(const std::string& map) {   // the picked folder, else the one the map lies in
    const int g = g_save.game; if (!g_gameDir[g].empty() && exists(g_gameDir[g])) return g_gameDir[g]; std::string d = dirOf(map); for (int up = 0; up < 2 && !d.empty(); up++, d = dirOf(d)) if (lower(d.substr(d.find_last_of('\\') + 1)) == "maps") return dirOf(d); return "";
}
static void setWadFiles() { for (auto& s : g_sets) for (int m : s.mats) { const std::string& d = g_gameDir[g_save.game]; g_mats[m].wadFile = d.empty() ? "" : setWad(d, s.name); } }
static void exportSetTo(int si, const std::string& dir) { TSet& s = g_sets[si]; auto e = std::make_shared<ExSet>(); e->set = s.set; e->name = s.name; e->dir = dir; e->px = s.px; e->game = g_save.game; e->files = s.files; e->wads = s.wads; GenJob j; j.kind = GJ_EXPORT; j.ex = e; genPut(j); }
static bool setIsThere(int si, const std::string& dir) {   // did the game already get exactly this one?
    const TSet& s = g_sets[si]; const int g = g_save.game; if (g == G_Q1 || g == G_HL) { static std::map<std::string, std::pair<ggtex::Set, int>> wrote; auto& w = wrote[setWad(dir, s.name)]; bool ok = w.first == s.set && w.second == s.px && exists(setWad(dir, s.name)); w = { s.set, s.px }; return ok; }
    const std::string d = dir + (g == G_HL2 ? "\\materials\\" : "\\textures\\") + s.name; static std::map<std::string, int> px; int& p = px[d]; bool ok = p == s.px && !s.files.empty() && readText(d + "\\set.ggt") == ggtex::text(s.set) && exists(d + "\\" + s.files.back() + (g == G_HL2 ? ".vtf" : g == G_CD ? ".png" : ".tga")); p = s.px; return ok;
}
static std::vector<int> usedSets() { std::set<int> u; for (auto& b : M.br) for (auto& f : b->f) if (g_mats[f.t.mat].gset >= 0) u.insert(g_mats[f.t.mat].gset); return std::vector<int>(u.begin(), u.end()); }
