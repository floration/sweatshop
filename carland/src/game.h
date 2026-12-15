// game.h - the game: save data, the player and the other cars, routes (races, GPS), traffic, events, effects,
// and turning all of it into a frame.
#pragma once
#include "car.h"
#include "ui.h"
#include "audio.h"
#include <queue>
#include <functional>
#include <thread>
#include <stdarg.h>

static Renderer R; static Audio A; static World WLD; static FrameDesc F; static Ui U;
static bool g_quiet;

// ------------------------------------------------------------------ settings
struct Config { int volume, music, fullscreen, vsync, res, units, blur, shake, traffic, timeMode, police, weather; };
static Config cfg = { 80, 45, 1, 1, 0, 0, 1, 1, 1, 0, 1, 0 };
static const char* WEATHER_NAME[2] = { "CHANGING", "ALWAYS CLEAR" };
static const int RES_LINES[4] = { 0, 900, 720, 540 };
static const char* RES_NAME[4] = { "NATIVE", "900 LINES", "720 LINES", "540 LINES" };
static const char* TIME_NAME[4] = { "DAY AND NIGHT", "ALWAYS NOON", "ALWAYS SUNSET", "ALWAYS NIGHT" };
static char g_dir[MAX_PATH], g_data[MAX_PATH];
static FILE* openSafe(const char* path, char* tmp) { snprintf(tmp, MAX_PATH, "%s.tmp", path); return fopen(tmp, "w"); }
static void closeSafe(FILE* f, const char* path, const char* tmp) { bool ok = fflush(f) == 0 && !ferror(f); fclose(f); if (ok) MoveFileExA(tmp, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH); else DeleteFileA(tmp); }
static void chooseDataDir() {
    snprintf(g_data, MAX_PATH, "%s", g_dir); char p[MAX_PATH]; snprintf(p, MAX_PATH, "%scarland.cfg", g_dir); FILE* f = fopen(p, "a"); if (f) { fclose(f); return; }
    const char* ad = getenv("APPDATA"); if (!ad || !*ad) return; snprintf(g_data, MAX_PATH, "%s\\Carland\\", ad); CreateDirectoryA(g_data, 0);
}
static void loadCfg() {
    char p[MAX_PATH]; snprintf(p, MAX_PATH, "%scarland.cfg", g_data); FILE* f = fopen(p, "r"); if (!f) return; char l[200], k[64]; int v;
    while (fgets(l, sizeof l, f)) if (sscanf(l, "%63s %d", k, &v) == 2) {
#define I(x) if (!strcmp(k, #x)) cfg.x = v;
        I(volume) I(music) I(fullscreen) I(vsync) I(res) I(units) I(blur) I(shake) I(traffic) I(timeMode) I(police) I(weather)
#undef I
    }
    fclose(f); cfg.volume = (int)clampf((float)cfg.volume, 0, 100); cfg.music = (int)clampf((float)cfg.music, 0, 100); cfg.res = (int)clampf((float)cfg.res, 0, 3); cfg.timeMode = (int)clampf((float)cfg.timeMode, 0, 3); cfg.police = cfg.police ? 1 : 0; cfg.weather = cfg.weather ? 1 : 0;
}
static void saveCfg() { if (g_quiet) return; char p[MAX_PATH], tp[MAX_PATH]; snprintf(p, MAX_PATH, "%scarland.cfg", g_data); FILE* f = openSafe(p, tp); if (!f) return;
    fprintf(f, "volume %d\nmusic %d\nfullscreen %d\nvsync %d\nres %d\nunits %d\nblur %d\nshake %d\ntraffic %d\ntimeMode %d\npolice %d\nweather %d\n", cfg.volume, cfg.music, cfg.fullscreen, cfg.vsync, cfg.res, cfg.units, cfg.blur, cfg.shake, cfg.traffic, cfg.timeMode, cfg.police, cfg.weather); closeSafe(f, p, tp); }

// ------------------------------------------------------------------ the save
struct Owned { bool own; Tune t; int paint; };
struct RaceRec { int place; float time; double wonAt; };   // wonAt: distance driven (SV.driven) at the last win, for the repeat-win prize
struct Save {
    u32 seed; long long money; int car; Owned cars[NCARS]; double px, pz; float yaw, tod;
    std::unordered_set<u64> found; std::unordered_map<u64, RaceRec> races; std::unordered_map<u64, int> traps; std::unordered_set<u64> vistas;
    bool hasWp; double wpx, wpz; char wpName[64]; double driven; int wins, events;
};
static Save SV; static bool g_haveSave;
static void newSave(u32 seed) {
    SV.seed = seed; SV.money = 2500; SV.car = 0; for (int i = 0; i < NCARS; i++) { SV.cars[i].own = i == 0; memset(&SV.cars[i].t, 0, sizeof(Tune)); SV.cars[i].paint = -1; }
    SV.px = SV.pz = 0; SV.yaw = 0; SV.tod = 9.5f; SV.found.clear(); SV.races.clear(); SV.traps.clear(); SV.vistas.clear(); SV.hasWp = false; SV.wpName[0] = 0; SV.driven = 0; SV.wins = 0; SV.events = 0;
}
static void savPath(char* o) { snprintf(o, MAX_PATH, "%scarland.sav", g_data); }
// The save is built as text on the main thread, then written to disk on a worker so a big save never hitches a frame.
// Explored chunks are stored as runs along each row ("xr z x0 count"), which keeps the file small after hours of driving.
static std::thread g_saveTh;
static void appendf(std::string& o, const char* fmt, ...) { char b[512]; va_list a; va_start(a, fmt); int n = vsnprintf(b, sizeof b, fmt, a); va_end(a); if (n > 0) o.append(b, (size_t)tmin(n, (int)sizeof b - 1)); }
static void saveFlush() { if (g_saveTh.joinable()) g_saveTh.join(); }
static bool g_visit;   // visiting someone else's world from a postcard: nothing there is saved
static void writeSave() {
    if (g_quiet || g_visit) return; char p[MAX_PATH]; savPath(p); std::string o; o.reserve(64 * 1024);
    appendf(o, "carland 1\nseed %u\nmoney %lld\ncar %d\npos %.3f %.3f %.4f\ntod %.3f\ndriven %.3f\nwins %d %d\n", SV.seed, SV.money, SV.car, SV.px, SV.pz, SV.yaw, SV.tod, SV.driven, SV.wins, SV.events);
    for (int i = 0; i < NCARS; i++) if (SV.cars[i].own) appendf(o, "own %d %d %d %d %d %d %d\n", i, SV.cars[i].t.up[0], SV.cars[i].t.up[1], SV.cars[i].t.up[2], SV.cars[i].t.up[3], SV.cars[i].t.up[4], SV.cars[i].paint);
    for (u64 k : SV.found) appendf(o, "found %d %d\n", ckx(k), ckz(k));
    for (auto& kv : SV.races) appendf(o, "race %d %d %d %.3f %.1f\n", ckx(kv.first), ckz(kv.first), kv.second.place, kv.second.time, kv.second.wonAt);
    for (auto& kv : SV.traps) appendf(o, "trap %d %d %d\n", ckx(kv.first), ckz(kv.first), kv.second);
    for (u64 k : SV.vistas) appendf(o, "vista %d %d\n", ckx(k), ckz(k));
    { std::vector<std::pair<int, int>> ex; ex.reserve(WLD.explored.size()); for (u64 k : WLD.explored) ex.push_back(std::make_pair(ckz(k), ckx(k))); std::sort(ex.begin(), ex.end());
      for (size_t i = 0; i < ex.size();) { size_t j = i + 1; while (j < ex.size() && ex[j].first == ex[i].first && ex[j].second == ex[j - 1].second + 1) j++; appendf(o, "xr %d %d %d\n", ex[i].first, ex[i].second, (int)(j - i)); i = j; } }
    if (SV.hasWp) appendf(o, "wp %.2f %.2f %s\n", SV.wpx, SV.wpz, SV.wpName);
    saveFlush(); std::string path = p;
    g_saveTh = std::thread([o, path]() { char tp[MAX_PATH]; FILE* f = openSafe(path.c_str(), tp); if (!f) return; fwrite(o.data(), 1, o.size(), f); closeSafe(f, path.c_str(), tp); });
}
static bool loadSave() {
    saveFlush(); char p[MAX_PATH]; savPath(p); FILE* f = fopen(p, "r"); if (!f) return false; newSave(1); char l[256]; bool ok = false;
    while (fgets(l, sizeof l, f)) {
        char k[32]; if (sscanf(l, "%31s", k) != 1) continue; const char* r = l + strlen(k); int a, b, c, d, e, g, h; double x, z; float y, t;
        if (!strcmp(k, "carland")) ok = true;
        else if (!strcmp(k, "seed")) sscanf(r, "%u", &SV.seed);
        else if (!strcmp(k, "money")) sscanf(r, "%lld", &SV.money);
        else if (!strcmp(k, "car")) { sscanf(r, "%d", &a); SV.car = (int)clampf((float)a, 0, NCARS - 1); }
        else if (!strcmp(k, "pos") && sscanf(r, "%lf %lf %f", &x, &z, &y) == 3) { SV.px = x; SV.pz = z; SV.yaw = y; }
        else if (!strcmp(k, "tod")) sscanf(r, "%f", &SV.tod);
        else if (!strcmp(k, "driven")) sscanf(r, "%lf", &SV.driven);
        else if (!strcmp(k, "wins")) sscanf(r, "%d %d", &SV.wins, &SV.events);
        else if (!strcmp(k, "own") && sscanf(r, "%d %d %d %d %d %d %d", &a, &b, &c, &d, &e, &g, &h) == 7 && a >= 0 && a < NCARS) { SV.cars[a].own = true; int u[5] = { b, c, d, e, g }; for (int i = 0; i < 5; i++) SV.cars[a].t.up[i] = (int)clampf((float)u[i], 0, 3); SV.cars[a].paint = (int)clampf((float)h, -1, NPAINTS - 1); }
        else if (!strcmp(k, "found") && sscanf(r, "%d %d", &a, &b) == 2) SV.found.insert(ckey(a, b));
        else if (!strcmp(k, "race") && sscanf(r, "%d %d %d %f", &a, &b, &c, &t) == 4) { RaceRec rr = { c, t, 0 }; sscanf(r, "%*d %*d %*d %*f %lf", &rr.wonAt); SV.races[ckey(a, b)] = rr; }
        else if (!strcmp(k, "trap") && sscanf(r, "%d %d %d", &a, &b, &c) == 3) SV.traps[ckey(a, b)] = c;
        else if (!strcmp(k, "vista") && sscanf(r, "%d %d", &a, &b) == 2) SV.vistas.insert(ckey(a, b));
        else if (!strcmp(k, "x") && sscanf(r, "%d %d", &a, &b) == 2) WLD.explored.insert(ckey(a, b));
        else if (!strcmp(k, "xr") && sscanf(r, "%d %d %d", &b, &a, &c) == 3) for (int i = 0; i < tmin(c, 100000); i++) WLD.explored.insert(ckey(a + i, b));
        else if (!strcmp(k, "wp") && sscanf(r, "%lf %lf", &x, &z) == 2) { SV.hasWp = true; SV.wpx = x; SV.wpz = z; const char* nm = r; int sp = 0; while (*nm && sp < 3) { if (*nm == ' ') { while (*nm == ' ') nm++; sp++; if (sp == 3) break; } else nm++; } snprintf(SV.wpName, sizeof SV.wpName, "%s", nm); size_t L = strlen(SV.wpName); while (L && (SV.wpName[L - 1] == '\n' || SV.wpName[L - 1] == '\r')) SV.wpName[--L] = 0; }
    }
    fclose(f); SV.cars[0].own = true; if (!SV.cars[SV.car].own) SV.car = 0; return ok;
}

// ------------------------------------------------------------------ input
struct PadState { bool ok; float lx, ly, lt, rt; WORD btn, prev; };
static PadState g_pad; static bool g_key[256], g_hit[256], g_mb[2], g_mbHit[2], g_focus = true, g_quit, g_resized; static int g_wheel; static POINT g_cursor; static bool g_cursorMoved;
static bool padHit(WORD b) { return g_pad.ok && (g_pad.btn & b) && !(g_pad.prev & b); }
static bool hitAny(int a, int b = 0, int c = 0) { return g_hit[a] || (b && g_hit[b]) || (c && g_hit[c]); }
static float g_stickRep; static int g_stickDir;
static bool menuUp() { return hitAny(VK_UP, 'W') || padHit(0x0001) || g_stickDir == -1; }
static bool menuDown() { return hitAny(VK_DOWN, 'S') || padHit(0x0002) || g_stickDir == 1; }
static bool menuLeft() { return hitAny(VK_LEFT, 'A') || padHit(0x0004) || g_stickDir == -2; }
static bool menuRight() { return hitAny(VK_RIGHT, 'D') || padHit(0x0008) || g_stickDir == 2; }
static bool menuOk() { return hitAny(VK_RETURN, VK_SPACE) || padHit(0x1000); }
static bool menuBack() { return hitAny(VK_ESCAPE, VK_BACK) || padHit(0x2000); }

// ------------------------------------------------------------------ world space helpers (floating origin)
static double g_ox, g_oz;
static inline vec3 toLocal(double x, double y, double z) { return V((float)(x - g_ox), (float)y, (float)(z - g_oz)); }
static inline double wX(float lx) { return g_ox + lx; } static inline double wZ(float lz) { return g_oz + lz; }
static float groundY(float lx, float lz) { GroundHit g; groundAt(WLD, wX(lx), wZ(lz), g); return g.h; }

// ------------------------------------------------------------------ car models (built on demand, one per car and colour)
static std::vector<CarModel> g_models; static std::vector<u64> g_modelKeys;   // one per car, colour and set of visible upgrades
static int modelFor(int id, vec3 paint, const Tune& t) {
    u64 k = (u64)id | (u64)((u32)(paint.x * 255) | (u32)(paint.y * 255) << 8 | (u32)(paint.z * 255) << 16) << 8; for (int u = 0; u < UP_COUNT; u++) k |= (u64)(t.up[u] & 3) << (32 + u * 2);
    for (size_t i = 0; i < g_modelKeys.size(); i++) if (g_modelKeys[i] == k) return (int)i;
    g_models.push_back(CarModel()); buildCarModel(id, paint, t, g_models.back()); g_modelKeys.push_back(k); return (int)g_models.size() - 1; }
static vec3 paintOf(int id) { int p = SV.cars[id].paint; return p < 0 ? CARS[id].paint : PAINTS[p]; }

// ------------------------------------------------------------------ the cars on the road
enum Role { ROLE_RACER, ROLE_TRAFFIC, ROLE_COP };   // a police car on patrol is ROLE_TRAFFIC with cop set; one in a pursuit is ROLE_COP
struct Agent {
    Car car; int model; Driver drv; Path path; std::vector<float> lim; int role; char name[24];
    bool finished; float finishT, prog, lastS; int lap, idx; NodeId node; GEdge edge; bool hasEdge; float nearT; bool nearMissed;
    std::vector<GEdge> edges; float stuckT, life; NodeId prevNode; float baseSkill;
    bool cop, chasing; float routeT, hitBy;   // police; hitBy: the hardest knock from the player this frame
};
static Car g_pc; static int g_pmodel; static std::vector<Agent> g_ag;
static float g_t, g_tod, g_dtGame;

// ------------------------------------------------------------------ routes over the road graph
struct Visit { double d; NodeId n; u64 prev; GEdge via; bool hasVia; };
static inline u64 ekey(const GEdge& e) { return ((u64)(e.hwy ? 1 : 0) << 63) ^ ((u64)e.edir << 62) ^ ckey(e.ei, e.ej); }
struct GraphCache { HNodeCache hc; LatCache lc; GraphCache() { t_hn = &hc; t_lat = &lc; } ~GraphCache() { t_hn = 0; t_lat = 0; } };
// Dijkstra (or A* toward a target) from s, out to `limit` metres along the roads
static void search(NodeId s, double limit, std::unordered_map<u64, Visit>& vis, const std::unordered_set<u64>* banned, const NodeId* target, int maxNodes) {
    typedef std::pair<double, u64> QE; std::priority_queue<QE, std::vector<QE>, std::greater<QE> > pq; vis.clear();
    Visit v0; v0.d = 0; v0.n = s; v0.prev = 0; v0.hasVia = false; vis[nkey(s)] = v0; pq.push(QE(0, nkey(s)));
    DP tp = target ? nodePos(*target) : DP{ 0, 0 }; std::vector<GEdge> ed; int expanded = 0;
    while (!pq.empty() && expanded < maxNodes) {
        QE q = pq.top(); pq.pop(); Visit cur = vis[q.second]; double h0 = target ? sqrt((nodePos(cur.n).x - tp.x) * (nodePos(cur.n).x - tp.x) + (nodePos(cur.n).z - tp.z) * (nodePos(cur.n).z - tp.z)) : 0;
        if (q.first > cur.d + h0 + 1e-6) continue; expanded++;
        if (target && cur.n == *target) break;
        edgesOf(cur.n, ed);
        for (const GEdge& e : ed) {
            if (banned && banned->count(ekey(e))) continue; double nd = cur.d + e.len; if (nd > limit) continue; u64 tk = nkey(e.to);
            auto it = vis.find(tk); if (it != vis.end() && it->second.d <= nd) continue;
            Visit nv; nv.d = nd; nv.n = e.to; nv.prev = q.second; nv.via = e; nv.hasVia = true; vis[tk] = nv;
            double h = 0; if (target) { DP p = nodePos(e.to); h = sqrt((p.x - tp.x) * (p.x - tp.x) + (p.z - tp.z) * (p.z - tp.z)); }
            pq.push(QE(nd + h, tk));
        }
    }
}
static void edgesTo(const std::unordered_map<u64, Visit>& vis, u64 end, std::vector<GEdge>& out) {
    out.clear(); u64 k = end; int guard = 0; while (guard++ < 100000) { auto it = vis.find(k); if (it == vis.end() || !it->second.hasVia) break; out.push_back(it->second.via); k = it->second.prev; } std::reverse(out.begin(), out.end());
}
static void edgesToPath(const std::vector<GEdge>& es, Path& path, std::vector<float>* lim) {
    std::vector<DP> raw, pts; std::vector<float> rl; for (const GEdge& e : es) { edgePts(e, pts); float l = e.kind == 2 ? 31 : e.kind == 1 ? 25 : e.kind == 3 ? 15 : 13; for (size_t i = raw.empty() ? 0 : 1; i < pts.size(); i++) { raw.push_back(pts[i]); rl.push_back(l); } }
    path.p.clear(); if (lim) lim->clear(); if (raw.size() < 2) { path.finish(); return; }
    // resample every 4 m
    path.p.push_back(raw[0]); if (lim) lim->push_back(rl[0]); double carry = 0;
    for (size_t i = 1; i < raw.size(); i++) { double dx = raw[i].x - raw[i - 1].x, dz = raw[i].z - raw[i - 1].z, L = sqrt(dx * dx + dz * dz); double t = 4 - carry;
        while (t <= L) { DP p = { raw[i - 1].x + dx * t / L, raw[i - 1].z + dz * t / L }; path.p.push_back(p); if (lim) lim->push_back(rl[i]); t += 4; } carry = L - (t - 4); }
    path.p.push_back(raw.back()); if (lim) lim->push_back(rl.back()); path.finish();
}

// ------------------------------------------------------------------ races
struct RaceDef {
    bool ok; u64 key; Poi poi; char name[64]; int kind, tier, laps, reward; float par; Path path; bool loop; double len;
    int oppCar[5]; Tune oppTune[5]; vec3 oppPaint[5]; char oppName[5][24]; int nopp, oppPI;
};
static const char* RACE_KIND[3] = { "SPRINT", "CIRCUIT", "TIME TRIAL" };
static int tierAt(double x, double z, u32 h) { double km = sqrt(x * x + z * z) / 1000.0; return (int)clampf((float)(1 + km / 1.8 + (int)(h % 3) - 1), 1, 10); }
static std::string personName(u32 h) { static const char* FN = "ABCDEFGHJKLMNPRSTVWZ"; std::string n; n += FN[h % 20]; n += ". "; std::string s = makeName(h * 2654435761u + 7); if (s.size() > 9) s = s.substr(0, 9); n += s; return n; }
// one step along the street lattice, as a graph edge
static bool latEdge(int i, int j, int di, int dj, GEdge& e) {
    int ei = di < 0 ? i - 1 : i, ej = dj < 0 ? j - 1 : j, dir = di != 0 ? 0 : 1; int k = ledgeKind(ei, ej, dir); if (!k) return false;
    e.kind = k == 2 ? 3 : 4; e.hw = ledgeHW(k); e.ei = ei; e.ej = ej; e.edir = dir; e.hwy = false; e.rev = di < 0 || dj < 0; NodeId t = { 1, i + di, j + dj }; e.to = t; e.len = LAT; return true;
}
// a town circuit: round a rectangle of blocks (or an L of two of them), starting at a corner
static bool blockLoop(NodeId s, u32 h, std::vector<GEdge>& out) {
    if (s.t != 1) return false;
    for (int at = 0; at < 24; at++) {
        u32 r = hash2(at, 77, h); int W = 2 + (int)(r % 4) * 2, H = 2 + (int)((r >> 4) % 3) * 2; if (at >= 12) { W = 2 + (int)(r % 3); H = 2 + (int)((r >> 4) % 3); }
        int sx = ((r >> 8) & 1) ? 1 : -1, sz = ((r >> 9) & 1) ? 1 : -1; bool notch = ((r >> 10) % 3) == 0 && W >= 4 && H >= 4;
        out.clear(); int i = s.i, j = s.j; bool ok = true;
        auto run = [&](int di, int dj, int n) { for (int k = 0; k < n && ok; k++) { GEdge e; if (!latEdge(i, j, di, dj, e)) { ok = false; return; } out.push_back(e); i += di; j += dj; } };
        if (notch) { run(sx, 0, W); run(0, sz, H / 2); run(-sx, 0, W / 2); run(0, sz, H - H / 2); run(-sx, 0, W - W / 2); run(0, -sz, H); }
        else { run(sx, 0, W); run(0, sz, H); run(-sx, 0, W); run(0, -sz, H); }
        if (ok && i == s.i && j == s.j && out.size() >= 8) return true;
    }
    out.clear(); return false;
}
static bool buildRace(const Poi& p, RaceDef& rd) {
    GraphCache gc; rd.ok = false; rd.key = poiKey(p.ci, p.cj); rd.poi = p; rd.kind = p.raceKind; u32 h = hash2(p.ci, p.cj, g_seed + 501);
    rd.tier = tierAt(p.x, p.z, h); NodeId s = hnodeId(p.ci, p.cj); std::unordered_map<u64, Visit> vis; std::vector<GEdge> es;
    std::string town = bioAt(p.x, p.z).urban > SUB_T ? townName(p.x, p.z) : regionName(p.x, p.z);
    if (rd.kind == RK_CIRCUIT) {
        double L = 1300 + rd.tier * 140 + (h % 5) * 100;
        if (blockLoop(s, h, es)) { rd.loop = true; edgesToPath(es, rd.path, 0); rd.len = rd.path.length(); rd.laps = (int)clampf((float)(int)(2600 / rd.len + 0.5), 2, 6); snprintf(rd.name, sizeof rd.name, "%s %s", town.c_str(), (h >> 3) % 2 ? "BLOCKS" : "STREET CIRCUIT"); }
        else { search(s, L * 0.75, vis, 0, 0, 30000);
        u64 best = 0; double bs = -1; DP sp = nodePos(s);
        for (auto& kv : vis) { if (kv.second.d < L * 0.35 || kv.second.d > L * 0.62) continue; DP q = nodePos(kv.second.n); double e = sqrt((q.x - sp.x) * (q.x - sp.x) + (q.z - sp.z) * (q.z - sp.z)) + (hash2((int)kv.first, 3, h) % 100); if (e > bs) { bs = e; best = kv.first; } }
        if (best) {
            std::vector<GEdge> a, b; edgesTo(vis, best, a); std::unordered_set<u64> ban; for (auto& e : a) ban.insert(ekey(e));
            NodeId mid = vis[best].n; std::unordered_map<u64, Visit> v2;
            // first try to come back well away from the way out (a proper loop, not a thin out-and-back)
            std::unordered_set<u64> wide = ban; { double acc = 0, tot = vis[best].d; std::vector<GEdge> ed2; std::vector<DP> pts; std::unordered_set<u64> done;
                for (auto& e : a) { edgePts(e, pts);
                    for (size_t i = 1; i < pts.size(); i++) { acc += sqrt((pts[i].x - pts[i - 1].x) * (pts[i].x - pts[i - 1].x) + (pts[i].z - pts[i - 1].z) * (pts[i].z - pts[i - 1].z)); if (acc < 260 || acc > tot - 140) continue;
                        int li = (int)floor(pts[i].x / LAT + 0.5), lj = (int)floor(pts[i].z / LAT + 0.5);
                        for (int dj = -1; dj <= 1; dj++) for (int di = -1; di <= 1; di++) { NodeId m = { 1, li + di, lj + dj }; if (!done.insert(nkey(m)).second) continue; edgesOf(m, ed2); for (auto& x : ed2) wide.insert(ekey(x)); } }
                    if (e.to.t != 1 && acc >= 260 && acc <= tot - 140) { edgesOf(e.to, ed2); for (auto& x : ed2) wide.insert(ekey(x)); } } }
            search(mid, L * 1.2, v2, &wide, &s, 30000);
            if (!v2.count(nkey(s))) search(mid, L * 1.2, v2, &ban, &s, 30000);
            if (v2.count(nkey(s))) { edgesTo(v2, nkey(s), b); es = a; es.insert(es.end(), b.begin(), b.end()); rd.loop = true; }
        }
        if (es.empty()) rd.kind = RK_SPRINT;
        else { edgesToPath(es, rd.path, 0); rd.len = rd.path.length(); rd.laps = rd.len < 2000 ? 3 : 2; snprintf(rd.name, sizeof rd.name, "%s CIRCUIT", town.c_str()); } }
    }
    if (rd.kind != RK_CIRCUIT) {
        rd.loop = false; rd.laps = 1; double D = 1800 + rd.tier * 260 + (h % 7) * 120; search(s, D * 1.35, vis, 0, 0, 40000);
        u64 best = 0; double bs = -1, farD = -1; u64 farK = 0; DP sp = nodePos(s);
        for (auto& kv : vis) { DP q = nodePos(kv.second.n); double e = sqrt((q.x - sp.x) * (q.x - sp.x) + (q.z - sp.z) * (q.z - sp.z)); if (kv.second.d > farD) { farD = kv.second.d; farK = kv.first; } if (kv.second.d < D * 0.85 || kv.second.d > D * 1.3) continue; e += (hash2((int)kv.first, 5, h) % 300); if (e > bs) { bs = e; best = kv.first; } }
        if (!best) best = farK; if (!best || farD < 600) return false;
        edgesTo(vis, best, es); edgesToPath(es, rd.path, 0); rd.len = rd.path.length();
        DP e = rd.path.p.back(); std::string to = bioAt(e.x, e.z).urban > SUB_T ? townName(e.x, e.z) : regionName(e.x, e.z);
        if (to == town) snprintf(rd.name, sizeof rd.name, "%s %s", town.c_str(), rd.kind == RK_SPRINT ? "DASH" : "RUN"); else snprintf(rd.name, sizeof rd.name, "%s TO %s", town.c_str(), to.c_str());
    }
    if (rd.path.p.size() < 20) return false;
    float total = (float)rd.len * rd.laps;
    rd.reward = (int)((700 + rd.tier * 650) * (rd.kind == RK_CIRCUIT ? 1.25f : rd.kind == RK_TIMETRIAL ? 0.85f : 1.0f) * clampf(total / 3000.0f, 0.7f, 1.8f)) / 50 * 50;
    float vavg = 21 + rd.tier * 2.6f; rd.par = total / vavg;
    rd.nopp = rd.kind == RK_TIMETRIAL ? 0 : 5; int target = 115 + rd.tier * 80; rd.oppPI = target;
    for (int i = 0; i < rd.nopp; i++) {
        u32 r = hash2(p.ci * 7 + i, p.cj, g_seed + 600 + i); int bestC = 0; for (int c = 0; c < NCARS; c++) { Tune z; memset(&z, 0, sizeof z); if (perfIndex(c, z) <= target + 40) bestC = c; }
        int c = bestC; if (r % 3 == 0 && c > 0) c--; Tune t; memset(&t, 0, sizeof t);
        for (int k = 0; k < 12 && perfIndex(c, t) < target - 30 + (int)(r % 60); k++) { int u = (r >> (k * 2)) % 4; if (t.up[u] < 3) t.up[u]++; else if (t.up[(u + 1) % 4] < 3) t.up[(u + 1) % 4]++; }
        rd.oppCar[i] = c; rd.oppTune[i] = t; rd.oppPaint[i] = PAINTS[(r >> 8) % NPAINTS]; snprintf(rd.oppName[i], 24, "%s", personName(r).c_str());
    }
    rd.ok = true; return true;
}

// ------------------------------------------------------------------ points of interest around the player
static std::vector<Poi> g_pois; static float g_poiT = 99;
static void refreshPois(double px, double pz) {
    g_pois.clear(); int ci = (int)floor(px / CELL), cj = (int)floor(pz / CELL); GraphCache gc;
    for (int dj = -4; dj <= 4; dj++) for (int di = -4; di <= 4; di++) { Poi p; if (poiAt(ci + di, cj + dj, p)) g_pois.push_back(p); }
}
static std::vector<Poi> g_known;   // every discovered point, for the map
static void rebuildKnown() { GraphCache gc; g_known.clear(); for (u64 k : SV.found) { Poi p; if (poiAt(ckx(k), ckz(k), p)) g_known.push_back(p); } }
static const char* poiName(const Poi& p) { static const char* N[5] = { "", "RACE", "GARAGE", "SPEED TRAP", "VISTA" }; return N[p.type]; }
static Col poiCol(int t) { return t == POI_RACE ? ORANGE : t == POI_GARAGE ? CYAN : t == POI_TRAP ? RED : LIME; }

// ------------------------------------------------------------------ effects
struct Part { vec3 p, v; float life, max, size; int kind; vec3 col; };   // kind 0 smoke, 1 dust, 2 spark, 3 splash, 4 nitro flame
static std::vector<Part> g_parts;
static void spawnPart(int kind, vec3 p, vec3 v, float life, float size, vec3 col) { if (g_parts.size() > 1500) return; Part q = { p, v, 0, life, size, kind, col }; g_parts.push_back(q); }
static void sparks(vec3 p, vec3 n, int k) { for (int i = 0; i < k; i++) spawnPart(2, p, n * rnd(2, 6) + V(rnd(-5, 5), rnd(1, 6), rnd(-5, 5)), rnd(0.2f, 0.6f), 0.06f, V(1, 0.7f, 0.3f)); }

// ------------------------------------------------------------------ messages and the skill chain
struct Toast { char text[96]; char sub[96]; Col col; float t, dur; int big; };
static std::vector<Toast> g_toasts;
static void toast(const char* t, const char* sub, Col c, int big = 0, float dur = 2.6f) { Toast x; snprintf(x.text, sizeof x.text, "%s", t); snprintf(x.sub, sizeof x.sub, "%s", sub ? sub : ""); x.col = c; x.t = 0; x.dur = dur; x.big = big; if (g_toasts.size() > 4) g_toasts.erase(g_toasts.begin()); g_toasts.push_back(x); }
static void earn(long long v, const char* why) { SV.money += v; char b[64]; snprintf(b, sizeof b, "+%s", money(v).c_str()); toast(b, why, GOLD, 0, 2.2f); A.ui(S_CASH, 0.45f); }
struct Chain { float pts, mult, idle; char last[32]; float flash; int kinds; u32 seen; };
static Chain g_chain;
enum { CH_DRIFT = 1, CH_AIR = 2, CH_NEAR = 4, CH_SPEED = 8, CH_TRAP = 16, CH_SMASH = 32 };
// every new kind of trick in a chain raises the multiplier; repeated near misses and jumps nudge it too
static void chainAdd(const char* what, float pts, u32 bit) {
    if (g_chain.pts <= 0) { g_chain.mult = 1; g_chain.kinds = 0; g_chain.seen = 0; }
    if (!(g_chain.seen & bit)) { g_chain.seen |= bit; g_chain.kinds++; g_chain.mult = tmin(g_chain.mult + (g_chain.kinds > 1 ? 0.5f : 0.0f), 6.0f); }
    else if (bit == CH_NEAR || bit == CH_AIR) g_chain.mult = tmin(g_chain.mult + 0.25f, 6.0f);
    if (strcmp(g_chain.last, what)) g_chain.flash = 1;
    snprintf(g_chain.last, sizeof g_chain.last, "%s", what); g_chain.pts += pts; g_chain.idle = 0;
}
static void chainBank(bool crashed) {
    if (g_chain.pts < 1) { g_chain.pts = 0; return; }
    if (crashed) { toast("CHAIN LOST", "you crashed", RED, 0, 1.6f); g_chain.pts = 0; return; }
    long long cash = (long long)(g_chain.pts * g_chain.mult / 3); if (cash >= 10) earn(cash, "skill chain"); g_chain.pts = 0;
}

// ------------------------------------------------------------------ camera and time
struct Cam { vec3 pos, look; float fov; int mode; float shake; vec3 vel; };
static Cam g_cam = { {0, 5, 10}, {0, 0, 0}, 1.1f, 0, 0, {0, 0, 0} };
static const char* CAM_NAME[4] = { "CHASE", "FAR CHASE", "HOOD", "BUMPER" };
struct Sky { vec3 sun, sunCol, top, fog, ground; float amb, night, exposure; };
static Sky skyAt(float tod) {
    Sky s; float a = (tod - 6) / 12 * PI; float el = sinf(a) * 0.95f, az = -cosf(a);
    vec3 sd = norm(V(az * 0.8f, el, 0.45f)); float dayK = smooth(-0.12f, 0.25f, el), setK = smooth(0.35f, 0.04f, fabsf(el)) * smooth(-0.15f, 0.02f, el);
    s.night = 1 - smooth(-0.18f, 0.02f, el);
    vec3 topD = V(0.16f, 0.36f, 0.75f), fogD = V(0.62f, 0.72f, 0.86f), topN = V(0.008f, 0.012f, 0.035f), fogN = V(0.025f, 0.035f, 0.065f);
    s.top = mix(topN, topD, dayK); s.fog = mix(fogN, fogD, dayK); s.fog = mix(s.fog, V(0.98f, 0.58f, 0.36f), setK * 0.85f); s.top = mix(s.top, V(0.22f, 0.24f, 0.48f), setK * 0.6f);
    if (el > -0.08f) { s.sun = sd; s.sunCol = mix(V(1.0f, 0.5f, 0.22f) * 2.2f, V(1.0f, 0.95f, 0.86f) * 3.3f, smooth(0.04f, 0.4f, el)) * smooth(-0.08f, 0.03f, el); }
    else { s.sun = norm(V(-az * 0.6f, -el * 0.8f + 0.25f, -0.4f)); s.sunCol = V(0.3f, 0.36f, 0.55f) * 0.45f * smooth(-0.08f, -0.2f, el); }
    s.amb = lerpf(0.22f, 0.62f, dayK); s.ground = mix(V(0.03f, 0.03f, 0.04f), V(0.36f, 0.33f, 0.27f), dayK); s.exposure = lerpf(1.7f, 1.0f, dayK);
    return s;
}
static float todNow() { return cfg.timeMode == 1 ? 12.5f : cfg.timeMode == 2 ? 18.25f : cfg.timeMode == 3 ? 23.0f : g_tod; }

// ------------------------------------------------------------------ drawing helpers (camera-relative, into F.dyn / F.glow)
static vec3 g_camL;   // the camera, local coordinates
static void pushV(std::vector<Vtx>& v, vec3 p, vec3 n, float r, float g, float b, u8 m) { Vtx x; x.x = p.x; x.y = p.y; x.z = p.z; x.nx = (i8)clampf(n.x * 127, -127, 127); x.ny = (i8)clampf(n.y * 127, -127, 127); x.nz = (i8)clampf(n.z * 127, -127, 127); x.pad = 0; x.r = (u8)clampf(r * 255, 0, 255); x.g = (u8)clampf(g * 255, 0, 255); x.b = (u8)clampf(b * 255, 0, 255); x.m = m; v.push_back(x); }
// a soft glowing disc facing the camera: bright middle, dark rim (additive)
static void glowDisc(vec3 pLocal, float r, vec3 col, int strength) {
    vec3 c = pLocal - g_camL; vec3 rr = F.r * r, uu = F.u * r; u8 m = (u8)clampf((float)strength, 1, 127); const int S = 10;
    for (int i = 0; i < S; i++) { float a0 = i * 2 * PI / S, a1 = (i + 1) * 2 * PI / S; vec3 p0 = c + rr * cosf(a0) + uu * sinf(a0), p1 = c + rr * cosf(a1) + uu * sinf(a1);
        pushV(F.glow, c, V(0, 1, 0), col.x, col.y, col.z, m); pushV(F.glow, p0, V(0, 1, 0), 0, 0, 0, m); pushV(F.glow, p1, V(0, 1, 0), 0, 0, 0, m); }
}
// a vertical beam of light (POI markers)
static void glowBeam(vec3 baseLocal, float r, float h, vec3 col, int strength) {
    vec3 c = baseLocal - g_camL; vec3 side = norm(cross(V(0, 1, 0), c)); if (len(c) < 0.1f) side = V(1, 0, 0); u8 m = (u8)clampf((float)strength, 1, 127);
    vec3 a = c - side * r, b = c + side * r, top = V(0, h, 0);
    pushV(F.glow, a, V(0, 1, 0), 0, 0, 0, m); pushV(F.glow, c, V(0, 1, 0), col.x, col.y, col.z, m); pushV(F.glow, c + top, V(0, 1, 0), 0, 0, 0, m);
    pushV(F.glow, a, V(0, 1, 0), 0, 0, 0, m); pushV(F.glow, c + top, V(0, 1, 0), 0, 0, 0, m); pushV(F.glow, a + top, V(0, 1, 0), 0, 0, 0, m);
    pushV(F.glow, c, V(0, 1, 0), col.x, col.y, col.z, m); pushV(F.glow, b, V(0, 1, 0), 0, 0, 0, m); pushV(F.glow, b + top, V(0, 1, 0), 0, 0, 0, m);
    pushV(F.glow, c, V(0, 1, 0), col.x, col.y, col.z, m); pushV(F.glow, b + top, V(0, 1, 0), 0, 0, 0, m); pushV(F.glow, c + top, V(0, 1, 0), 0, 0, 0, m);
}
// a ring lying on the ground
static void glowRing(vec3 cLocal, float r0, float r1, vec3 col, int strength, float spin) {
    vec3 c = cLocal - g_camL; u8 m = (u8)clampf((float)strength, 1, 127); const int S = 28;
    for (int i = 0; i < S; i++) { if ((i + (int)(spin * 4)) % 4 == 3) continue; float a0 = spin + i * 2 * PI / S, a1 = spin + (i + 1) * 2 * PI / S;
        vec3 i0 = c + V(cosf(a0) * r0, 0, sinf(a0) * r0), i1 = c + V(cosf(a1) * r0, 0, sinf(a1) * r0), o0 = c + V(cosf(a0) * r1, 0, sinf(a0) * r1), o1 = c + V(cosf(a1) * r1, 0, sinf(a1) * r1);
        pushV(F.glow, i0, V(0, 1, 0), col.x, col.y, col.z, m); pushV(F.glow, o0, V(0, 1, 0), col.x, col.y, col.z, m); pushV(F.glow, o1, V(0, 1, 0), col.x, col.y, col.z, m);
        pushV(F.glow, i0, V(0, 1, 0), col.x, col.y, col.z, m); pushV(F.glow, o1, V(0, 1, 0), col.x, col.y, col.z, m); pushV(F.glow, i1, V(0, 1, 0), col.x, col.y, col.z, m); }
}
// a checkpoint gate: two posts and a bar, glowing, across the road
static void glowGate(vec3 cLocal, vec3 dir, float hw, vec3 col, int strength) {
    vec3 side = norm(V(-dir.z, 0, dir.x)); vec3 c = cLocal - g_camL; u8 m = (u8)clampf((float)strength, 1, 127); float h = 6.5f;
    auto quad = [&](vec3 a, vec3 b, vec3 cc, vec3 d, float ka, float kb) { pushV(F.glow, a, V(0, 1, 0), col.x * ka, col.y * ka, col.z * ka, m); pushV(F.glow, b, V(0, 1, 0), col.x * kb, col.y * kb, col.z * kb, m); pushV(F.glow, cc, V(0, 1, 0), col.x * kb, col.y * kb, col.z * kb, m);
        pushV(F.glow, a, V(0, 1, 0), col.x * ka, col.y * ka, col.z * ka, m); pushV(F.glow, cc, V(0, 1, 0), col.x * kb, col.y * kb, col.z * kb, m); pushV(F.glow, d, V(0, 1, 0), col.x * ka, col.y * ka, col.z * ka, m); };
    for (int s = -1; s <= 1; s += 2) { vec3 b = c + side * (hw * s); vec3 fw = dir * 0.4f; quad(b - fw, b + fw, b + fw + V(0, h, 0), b - fw + V(0, h, 0), 1, 1); quad(b - side * 0.4f, b + side * 0.4f, b + side * 0.4f + V(0, h, 0), b - side * 0.4f + V(0, h, 0), 1, 1); }
    quad(c - side * hw + V(0, h - 0.8f, 0), c + side * hw + V(0, h - 0.8f, 0), c + side * hw + V(0, h, 0), c - side * hw + V(0, h, 0), 1, 1);
    quad(c - side * hw + V(0, 0.1f, 0), c + side * hw + V(0, 0.1f, 0), c + side * hw + V(0, 2.5f, 0), c - side * hw + V(0, 2.5f, 0), 0.35f, 0);
}

// wheels (and other bits) thrown off a wrecked car
struct Debris { vec3 p, v, w; quat q; int model; bool left; float life; };
static std::vector<Debris> g_debris;
static void drawCar(const Car& c, int model, bool night, bool player, float burnt = 0, bool noWheels = false) {
    const CarModel& m = g_models[model]; float cg = c.st.cgH; vec3 base = c.p - g_camL;
    bool brake = (c.braking || (c.gear < 0)) && burnt <= 0; float keep = 1 - burnt * 0.88f;
    for (size_t i = 0; i < m.body.size(); i++) {
        Vtx v = m.body[i]; vec3 lp = V(v.x, v.y - cg + c.heave, v.z); vec3 p = base + qrot(c.vq, lp); vec3 n = qrot(c.vq, V(v.nx / 127.0f, v.ny / 127.0f, v.nz / 127.0f));
        v.x = p.x; v.y = p.y; v.z = p.z; v.nx = (i8)(n.x * 127); v.ny = (i8)(n.y * 127); v.nz = (i8)(n.z * 127);
        if (i >= m.tailA && i < m.tailB && (brake || night) && burnt <= 0) { v.r = brake ? 255 : 200; v.g = brake ? 30 : 10; v.b = brake ? 20 : 5; }
        if (burnt > 0) { v.r = (u8)(v.r * keep + 12 * burnt); v.g = (u8)(v.g * keep + 9 * burnt); v.b = (u8)(v.b * keep + 8 * burnt); if (v.m == 10 || v.m == 11 || v.m == 14) v.m = 13; }
        F.dyn.push_back(v);
    }
    if (burnt > 0) {   // still burning
        vec3 u = c.up(); for (int k = 0; k < 3; k++) glowDisc(c.p + u * (0.4f + k * 0.5f) + V(rnd(-0.5f, 0.5f), rnd(0, 0.4f), rnd(-0.5f, 0.5f)), (1.4f - k * 0.3f) * (0.8f + rnd() * 0.4f) * burnt, V(1.0f, 0.45f + k * 0.1f, 0.1f), 40);
        return;
    }
    for (int w = 0; w < 4 && !noWheels; w++) {
        vec3 wl = c.wheelLocal(w); float cy = wl.y - (c.st.Ls - c.comp[w]); vec3 ctr = V(wl.x, cy, wl.z); bool left = (w & 1) == 0; float st = w < 2 ? c.steer : 0;
        float ca = cosf(-c.wheelRot[w]), sa = sinf(-c.wheelRot[w]), cs = cosf(-st), ss = sinf(-st);
        for (const Vtx& v0 : m.wheel) {
            vec3 p = V(left ? -v0.x : v0.x, v0.y, v0.z), n = V(left ? -v0.nx / 127.0f : v0.nx / 127.0f, v0.ny / 127.0f, v0.nz / 127.0f);
            p = V(p.x, p.y * ca - p.z * sa, p.y * sa + p.z * ca); n = V(n.x, n.y * ca - n.z * sa, n.y * sa + n.z * ca);
            p = V(p.x * cs + p.z * ss, p.y, -p.x * ss + p.z * cs); n = V(n.x * cs + n.z * ss, n.y, -n.x * ss + n.z * cs);
            vec3 wp = base + qrot(c.q, ctr + p); vec3 wn = qrot(c.q, n); Vtx v = v0; v.x = wp.x; v.y = wp.y; v.z = wp.z; v.nx = (i8)(wn.x * 127); v.ny = (i8)(wn.y * 127); v.nz = (i8)(wn.z * 127); F.dyn.push_back(v);
        }
    }
    // lights
    float hl = m.len / 2, hw = m.wid / 2; vec3 f = c.fwd(), r = c.right(), u = c.up();
    vec3 fl = c.p + f * (hl + 0.05f) + u * (0.62f - cg) , rl = c.p - f * (hl + 0.05f) + u * (0.8f - cg);
    if (night) {
        for (int s = -1; s <= 1; s += 2) { glowDisc(fl + r * (s * (hw - 0.3f)), 0.55f, V(1.0f, 0.92f, 0.75f), 30); glowDisc(rl + r * (s * (hw - 0.28f)), brake ? 0.5f : 0.3f, V(1.0f, 0.08f, 0.04f), brake ? 22 : 10); }
        if (!player || g_cam.mode < 2) {   // the beams, as soft cones in the air
            for (int s = -1; s <= 1; s += 2) { vec3 o = fl + r * (s * (hw - 0.3f)) - g_camL; vec3 e = o + f * 22 - u * 1.2f; vec3 side = r * 3.5f; u8 m2 = 2;
                pushV(F.glow, o, V(0, 1, 0), 0.6f, 0.55f, 0.45f, m2); pushV(F.glow, e - side, V(0, 1, 0), 0, 0, 0, m2); pushV(F.glow, e + side, V(0, 1, 0), 0, 0, 0, m2);
                pushV(F.glow, o, V(0, 1, 0), 0.6f, 0.55f, 0.45f, m2); pushV(F.glow, e - u * 1.5f, V(0, 1, 0), 0, 0, 0, m2); pushV(F.glow, e + u * 1.5f, V(0, 1, 0), 0, 0, 0, m2); }
        }
    } else if (brake) for (int s = -1; s <= 1; s += 2) glowDisc(rl + r * (s * (hw - 0.28f)), 0.35f, V(1.0f, 0.1f, 0.05f), 12);
    if (c.nitroOn || c.boostT > 0) for (int s = -1; s <= 1; s += 2) { vec3 ex = c.p - f * (hl + 0.1f) + r * (s * 0.4f) + u * (0.3f - cg); glowDisc(ex - f * 0.4f, 0.45f + rnd() * 0.2f, V(0.3f, 0.5f, 1.0f), 60); glowDisc(ex - f * 1.0f, 0.3f, V(0.6f, 0.4f, 1.0f), 30); }
}
// ------------------------------------------------------------------ skid marks: rubber (or ruts) laid down wherever a tyre slides
struct SkidQ { vec3 a, b, c, d, n; C3 col; };
static std::vector<SkidQ> g_skids; static size_t g_skidHead;
static void skidAdd(const SkidQ& q) { if (g_skids.size() < 3000) g_skids.push_back(q); else { g_skids[g_skidHead] = q; g_skidHead = (g_skidHead + 1) % g_skids.size(); } }
static void skidUpdate(Car& c) {
    for (int w = 0; w < 4; w++) {
        bool on = c.contact[w] && c.slip[w] > 0.36f && c.speed() > 3;
        if (!on) { c.skidOn[w] = false; continue; }
        vec3 wp = c.p + qrot(c.q, c.wheelLocal(w)); GroundHit g; groundAt(WLD, wX(wp.x), wZ(wp.z), g); vec3 cp = V(wp.x, g.h + 0.035f, wp.z);
        if (!c.skidOn[w] || len(cp - c.skidLast[w]) > 3) { c.skidOn[w] = true; c.skidLast[w] = cp; continue; }
        vec3 d = cp - c.skidLast[w]; float l = len(d); if (l < 0.4f) continue;
        vec3 s = norm(cross(d, g.n)) * (w < 2 ? 0.1f : 0.12f);
        C3 col = g.surf == SF_ROAD || g.surf == SF_CONCRETE ? col3(0.035f, 0.035f, 0.04f) : g.surf == SF_SNOW ? col3(0.5f, 0.53f, 0.57f) : g.surf == SF_SAND ? col3(0.55f, 0.43f, 0.28f) : col3(0.17f, 0.13f, 0.08f);
        SkidQ q = { c.skidLast[w] - s, c.skidLast[w] + s, cp + s, cp - s, g.n, col }; skidAdd(q); c.skidLast[w] = cp;
    }
}
static void drawSkids() {
    for (const SkidQ& q : g_skids) { vec3 a = q.a - g_camL; if (a.x * a.x + a.z * a.z > 160 * 160) continue; vec3 b = q.b - g_camL, c = q.c - g_camL, d = q.d - g_camL;
        pushV(F.dyn, a, q.n, q.col.r / 255.0f, q.col.g / 255.0f, q.col.b / 255.0f, 13); pushV(F.dyn, b, q.n, q.col.r / 255.0f, q.col.g / 255.0f, q.col.b / 255.0f, 13); pushV(F.dyn, c, q.n, q.col.r / 255.0f, q.col.g / 255.0f, q.col.b / 255.0f, 13);
        pushV(F.dyn, a, q.n, q.col.r / 255.0f, q.col.g / 255.0f, q.col.b / 255.0f, 13); pushV(F.dyn, c, q.n, q.col.r / 255.0f, q.col.g / 255.0f, q.col.b / 255.0f, 13); pushV(F.dyn, d, q.n, q.col.r / 255.0f, q.col.g / 255.0f, q.col.b / 255.0f, 13); }
}

// ------------------------------------------------------------------ knockable props: still in the chunk until a car hits them, then they fly
static const float PROP_R[PR_COUNT] = { 0.3f, 0.45f, 0.8f }, PROP_MASS[PR_COUNT] = { 0.012f, 0.05f, 0.12f }, PROP_HC[PR_COUNT] = { 0.35f, 0.48f, 0.75f };
static std::vector<Vtx> g_propMesh[PR_COUNT];
static void buildPropMeshes() {
    { MB mb; mb.v = &g_propMesh[PR_CONE]; C3 org = col3(1.0f, 0.38f, 0.05f), wht = col3(0.95f, 0.95f, 0.95f);
      mb.box(0, 0, 0, 0.05f, 0.24f, 0.24f, 0, col3(0.08f, 0.08f, 0.08f), 13, col3(0.08f, 0.08f, 0.08f), 13);
      mb.prism(V(0, 0.05f, 0), 0.22f, 0.2f, 0.145f, 8, org, 10, false); mb.prism(V(0, 0.27f, 0), 0.14f, 0.145f, 0.103f, 8, wht, 10, false); mb.prism(V(0, 0.41f, 0), 0.3f, 0.103f, 0.02f, 8, org, 10, false); }
    { MB mb; mb.v = &g_propMesh[PR_BARREL]; C3 red = col3(0.85f, 0.25f, 0.06f), wht = col3(0.95f, 0.95f, 0.92f);
      mb.prism(V(0, 0, 0), 0.3f, 0.42f, 0.42f, 12, red, 10, false); mb.prism(V(0, 0.3f, 0), 0.15f, 0.42f, 0.42f, 12, wht, 10, false); mb.prism(V(0, 0.45f, 0), 0.25f, 0.42f, 0.42f, 12, red, 10, false);
      mb.prism(V(0, 0.7f, 0), 0.12f, 0.42f, 0.42f, 12, wht, 10, false); mb.prism(V(0, 0.82f, 0), 0.14f, 0.42f, 0.36f, 12, red, 10, true); }
    { MB mb; mb.v = &g_propMesh[PR_HAY]; mb.prism(V(0, -0.65f, 0), 1.3f, 0.75f, 0.75f, 12, col3(0.86f, 0.72f, 0.36f), 16, true);
      mb.prism(V(0, -0.66f, 0), 0.001f, 0.74f, 0.0f, 12, col3(0.78f, 0.62f, 0.3f), 16, false); mb.prism(V(0, 0.66f, 0), 0.001f, 0.74f, 0.0f, 12, col3(0.78f, 0.62f, 0.3f), 16, false);   // the rolled ends
      for (Vtx& v : g_propMesh[PR_HAY]) { float x = v.x, y = v.y, nx = v.nx, ny = v.ny; v.x = -y; v.y = x + 0.75f; v.nx = (i8)-ny; v.ny = (i8)nx; } }
}
struct PropDyn { vec3 p, v, w; quat q; int kind; float t; };
static std::unordered_map<u64, PropDyn> g_pdyn;
static inline u64 propKey(int cx, int cz, int i) { return ckey(cx, cz) * 0x9E3779B97F4A7C15ull + (u64)(i + 1); }
static void drawPropMesh(int kind, vec3 centre, quat q) {   // centre = the prop's middle, in camera-relative space
    vec3 off = V(0, -PROP_HC[kind], 0);
    for (const Vtx& v0 : g_propMesh[kind]) { vec3 p = centre + qrot(q, V(v0.x, v0.y, v0.z) + off), n = qrot(q, V(v0.nx / 127.0f, v0.ny / 127.0f, v0.nz / 127.0f)); Vtx v = v0; v.x = p.x; v.y = p.y; v.z = p.z; v.nx = (i8)(n.x * 127); v.ny = (i8)(n.y * 127); v.nz = (i8)(n.z * 127); F.dyn.push_back(v); }
}
static void drawProps() {
    if (g_propMesh[0].empty()) buildPropMeshes();
    int pcx = (int)floor((g_ox + g_camL.x) / CHUNK), pcz = (int)floor((g_oz + g_camL.z) / CHUNK);
    for (int dz = -2; dz <= 2; dz++) for (int dx = -2; dx <= 2; dx++) {
        auto it = WLD.chunks.find(ckey(pcx + dx, pcz + dz)); if (it == WLD.chunks.end() || it->second.lod != 0 || !it->second.data) continue; const ChunkData* d = it->second.data;
        float ox = (float)((pcx + dx) * (double)CHUNK - g_ox), oz = (float)((pcz + dz) * (double)CHUNK - g_oz);
        for (size_t i = 0; i < d->props.size(); i++) { if (g_pdyn.count(propKey(pcx + dx, pcz + dz, (int)i))) continue; const Prop& p = d->props[i];
            vec3 c = V(ox + p.x, p.y + PROP_HC[p.kind], oz + p.z) - g_camL; if (c.x * c.x + c.z * c.z > 220 * 220) continue; drawPropMesh(p.kind, c, qaxis(V(0, 1, 0), p.yaw)); }
    }
    for (auto& kv : g_pdyn) drawPropMesh(kv.second.kind, kv.second.p - g_camL, kv.second.q);
}
static void drawDebris() {
    for (const Debris& d : g_debris) {
        const CarModel& m = g_models[d.model]; vec3 base = d.p - g_camL;
        for (const Vtx& v0 : m.wheel) {
            vec3 p = V(d.left ? -v0.x : v0.x, v0.y, v0.z), n = V(d.left ? -v0.nx / 127.0f : v0.nx / 127.0f, v0.ny / 127.0f, v0.nz / 127.0f);
            vec3 wp = base + qrot(d.q, p), wn = qrot(d.q, n); Vtx v = v0; v.x = wp.x; v.y = wp.y; v.z = wp.z; v.nx = (i8)(wn.x * 127); v.ny = (i8)(wn.y * 127); v.nz = (i8)(wn.z * 127); F.dyn.push_back(v);
        }
    }
}
