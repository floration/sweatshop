// Looking inside a running game: asks the probe for a picture of what drew what, reads the game's source from the repo,
// and works out on a worker thread what a click landed on.
#pragma once
#include "context.h"
#include "play.h"

// ---- the game's source ----
static std::map<Str, std::shared_ptr<Source>> g_src; static std::mutex g_srcM;
static Str withIncludes(const std::map<Str, Str>& f, const Str& name, int depth = 0) {
  auto i = f.find(name); if (i == f.end() || depth > 4) return ""; Str o; const Str& s = i->second;
  for (size_t a = 0; a < s.size();) { size_t e = s.find('\n', a); if (e == Str::npos) e = s.size(); Str l = s.substr(a, e - a); a = e + 1; char inc[128]; if (sscanf(l.c_str(), " #include \"%127[^\"]\"", inc) == 1) o += withIncludes(f, baseName(inc), depth + 1); else o += l + "\n"; } return o;
}
static bool isSpv(const Str& p) { return p.find("/spv/") != Str::npos || p.find(".spv") != Str::npos; }
static void buildSource(Source& s, const Str& folder, const std::vector<std::pair<Str, Str>>& all) {
  std::map<Str, Str> glsl; Str root = folder + "/";
  for (auto& f : all) { Str rel = startsWith(f.first, root) ? f.first.substr(root.size()) : f.first, e = extOf(rel), b = baseName(rel);
    if (isSpv(rel)) { Str h = shaderHash(f.second); if (h.empty()) continue; b = b.substr(0, b.rfind('.')); if (endsWith(b, ".spv")) b = b.substr(0, b.size() - 4); for (const char* k : {"_vert", "_frag", "_comp"}) if (endsWith(b, k)) b[b.size() - 5] = '.'; s.shaders[h] = b; }
    else if (e == "vert" || e == "frag" || e == "comp" || e == "glsl") glsl[b] = f.second; else if (e == "h" || e == "hpp" || e == "cpp" || e == "inl" || e == "c") s.types.addSource(rel, f.second); }
  for (auto& g : glsl) s.files.push_back({"shaders/" + g.first, withIncludes(glsl, g.first)}); s.types.finish();
}
// Starts fetching when a game starts, so it's there by the time somebody clicks. Files are kept by hash.
static std::shared_ptr<Source> wantSource(const Str& folder, const Str& id) {
  std::vector<RepoFile> want; Str commit; size_t total = 0; { Lock l(g_cat.m); commit = g_cat.commit;
    for (auto& f : g_cat.files) { if (!startsWith(f.path, folder + "/") || f.path.find("/vkheaders/") != Str::npos || f.path.find("/tools/") != Str::npos) continue; Str e = extOf(f.path), b = baseName(f.path); bool code = e == "h" || e == "hpp" || e == "cpp" || e == "inl" || e == "c" || e == "vert" || e == "frag" || e == "comp" || e == "glsl" || (e == "inc" && isSpv(f.path)); if (!code || f.size > 900000 || startsWith(b, "stb_") || startsWith(b, "dr_") || total > 12000000) continue; total += f.size; want.push_back(f); } }
  Str key = folder + " " + commit; Lock l(g_srcM); auto& s = g_src[key]; if (s) return s; s = std::make_shared<Source>(); if (want.empty()) { s->ready = true; return s; }
  struct Job { std::mutex m; size_t left; std::vector<std::pair<Str, Str>> got; }; auto j = std::make_shared<Job>(); j->left = want.size(); auto src = s; { Str exe; readFile(gameFile(id), exe); src->types.gnu = exe.size() > 1024 && exe.substr(0, 1024).find("Rich") == Str::npos; }
  for (auto& f : want) push([j, src, f, commit, folder] {
    WStr p = homePath("cache/src/" + f.sha); Str d; if (!readFile(p, d) || gitSha(d.data(), d.size()) != f.sha) { for (int t = 0; t < 2; t++) { Reply r = http("GET", rawUrl(commit, f.path)); if (r.ok()) { d = r.body; writeFile(p, d); break; } d.clear(); } }
    bool last; { Lock l(j->m); if (!d.empty()) j->got.push_back({f.path, d}); last = !--j->left; }
    if (last) { std::sort(j->got.begin(), j->got.end()); Lock l(src->m); buildSource(*src, folder, j->got); src->ready = true; } });
  return s;
}

// ---- one frozen moment ----
struct Option { Str name, brief, dump, detail; };
struct Look;
struct Pick { int id = 0; std::shared_ptr<Look> look; std::vector<Option> found; Str drawn, detail, model; };      // id 0: only the state of the game was read
struct Look {
  Capture cap; std::shared_ptr<Source> src; Memory mem; std::atomic<bool> stop{false}; std::mutex m; bool hasMem = false, stateDone = false; std::vector<Found> state; Str stateText; int fw = 0, fh = 0; Str why;     // why there's nothing to see, when there isn't
  Look() { mem.stop = &stop; }
  void read(const Shape& s, Pick& p) { if (!waitSource()) return; std::vector<Pt> pts; std::set<int> sizes; { Lock l(src->m); Shape c = s; describe(cap, *src, c, pts, sizes); p.detail = c.detail; p.drawn = c.summary; } p.found = dig(pts, sizes);
    auto& d = cap.j["draws"].a[s.draw]; if (hasMem && d["kind"].n < 2 && s.prims.empty()) { Lock l(m); Str n = modelName(mem, src->types, (uint32_t)d["a"].a[2].n, (uint32_t)d["a"].a[0].n); if (!n.empty()) { p.model = n; p.detail += "  Model: " + n + "\n"; p.drawn = "model " + n + ", " + p.drawn; } } }
  bool waitSource() { for (int i = 0; i < 400 && !stop; i++) { { Lock l(src->m); if (src->ready) return true; } Sleep(50); } return false; }
  void needState() { if (stateDone || !hasMem) return; stateDone = true; auto& ty = src->types; state = findState(mem, ty); for (auto& f : state) { if (stop) return; addState(f); } }
  void addState(const Found& f) { Str t = show(mem, f.t, f.at, 0, 0, 12); if (t.size() > 200000) t = t.substr(0, 200000) + "\n(cut here)"; stateText += fmt("%s at 0x%llX, defined in %s:%d\n", f.t->name.c_str(), (unsigned long long)f.at, f.t->file.c_str(), f.t->line) + t + "\n\n"; }
  std::vector<Option> dig(const std::vector<Pt>& pts, const std::set<int>& strides) {
    Lock l(m); std::vector<Option> o; if (!hasMem || !waitSource()) return o; needState(); if (stop || pts.empty()) return o; auto& ty = src->types; std::vector<Found> f; for (int wide_ = 0; wide_ < 2 && o.empty(); wide_++) { auto near_ = pts; for (auto& p : near_) p.r *= wide_ ? 6 : 2.2; f = findObjects(mem, ty, near_, strides);      // a part of something bigger can be a way off from where the thing itself stands
    for (auto& x : f) { bool in = false; for (auto& s : state) { int budget = 60000; Str p = s.t->name; if (locate(mem, ty, s.t, s.at, x, p, 0, budget)) { x.path = p; x.score += startsWith(p, "Frame") ? 1 : 4; in = true; break; } } if (!in) { Found h; if (holder(mem, ty, x, h)) { int budget = 4000; Str p = h.t->name; if (locate(mem, ty, h.t, h.at, x, p, 0, budget)) { x.path = p; x.score += h.score > 12 ? 3 : 1; bool have = false; for (auto& s : state) have |= s.at == h.at; if (!have && h.score > 8 && state.size() < 6) { state.push_back(h); addState(h); } } } } if (stop) return o; }
    std::sort(f.begin(), f.end(), [](const Found& a, const Found& b) { return a.score > b.score; });
    for (auto& x : f) { if (o.size() >= 5) break;
      // held by something known, or lying in the exe's own data under a name the source has: otherwise it's bytes that happen to fit
      bool named = !x.path.empty() || ((x.global || (!x.vec && mem.isImage(x.at) && !wide_ && x.near1 > 0.95 && x.t->size >= 24 && judge(mem, x.t, x.at) > 3)) && !vectorNames(ty, x, true).empty()); if (!named || (x.near1 < 0.35 && x.dist > 1e-3) || (x.t->size > 400 && x.near1 < 0.6) || x.score < 6 || x.score < f[0].score - 6) continue;  Option k; k.name = x.t->name; k.detail = describeObject(mem, ty, x, &k.brief); k.dump = show(mem, x.t, x.at, 0, 0, 2); o.push_back(k); } }
    return o;
  }
  Str drawList() { Str o; auto& d = cap.j["draws"].a; Lock l(src->m); for (size_t i = 0; i < d.size() && i < 600; i++) { auto& p = cap.j["pipes"].a[(size_t)d[i]["pipe"].n]; Str v = shaderName(*src, p["vs"].s), f = shaderName(*src, p["fs"].s); auto& a = d[i]["a"].a; o += fmt("  %d. %s + %s, %.0f %s x %.0f, into %.0fx%.0f%s", (int)i + 1, v.empty() ? p["vs"].s.c_str() : v.c_str(), f.empty() ? p["fs"].s.c_str() : f.c_str(), a[0].n, (int)d[i]["kind"].n & 1 ? "indices" : "vertices", a[1].n, d[i]["w"].n, d[i]["h"].n, d[i]["full"].n ? " (whole screen)" : "") + "\n"; } return o; }
};

// ---- asking the probe ----
static Str probeDll() { HRSRC r = FindResourceW(0, L"PROBE", (LPCWSTR)RT_RCDATA); HGLOBAL g = r ? LoadResource(0, r) : 0; return g ? Str((char*)LockResource(g), SizeofResource(0, r)) : ""; }
static bool looking() { return g_set.get("look_inside", "1") == "1"; }
static WStr lookFile() { return homePath("cache/look.bin"); }
// Puts the probe beside the game, or takes it away when it's switched off.
static void placeProbe(const Str& id) {
  WStr p = dirOf(gameFile(id)) + L"\\vulkan-1.dll"; if (!looking()) { DeleteFileW(p.c_str()); SetEnvironmentVariableW(L"SWEATSHOP_CAPTURE", 0); return; }
  Str d = probeDll(), h; if (d.empty()) return; if (!readFile(p, h) || h != d) writeFile(p, d); DeleteFileW(lookFile().c_str()); SetEnvironmentVariableW(L"SWEATSHOP_CAPTURE", lookFile().c_str());
}
struct Asked { HANDLE go = 0; DWORD pid = 0; bool held = false; };
// Has the game draw one frame under the probe's eye. When it works the game stands still on that very frame until release().
static Asked askProbe(const Running& r) {
  Asked a; DeleteFileW(lookFile().c_str()); int wait = 3000; if (const char* t = getenv("SWEATSHOP_TEST_WAIT")) wait = atoi(t);
  for (DWORD pid : jobPids(r.job)) {
    auto ev = [&](const char* k) { return OpenEventA(EVENT_MODIFY_STATE | SYNCHRONIZE, FALSE, fmt("sweatshop_%s_%lu", k, pid).c_str()); }; HANDLE ask = ev("ask"), done = ev("done"), go = ev("go");
    if (!ask || !done || !go) { if (ask) CloseHandle(ask); if (done) CloseHandle(done); if (go) CloseHandle(go); continue; }
    ResetEvent(done); ResetEvent(go); SetEvent(ask); bool ok = WaitForSingleObject(done, wait) == WAIT_OBJECT_0; if (!ok) { ResetEvent(ask); SetEvent(go); }
    a.pid = pid; a.held = ok && exists(lookFile()); CloseHandle(ask); CloseHandle(done); if (a.held) { a.go = go; Sleep(60); return a; } CloseHandle(go);
  }
  return a;
}
static void release(Asked& a) { if (a.go) { SetEvent(a.go); CloseHandle(a.go); a.go = 0; } }
