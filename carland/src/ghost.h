// ghost.h - your best run in each BLITZ, raced as a see-through ghost car. Included by main.cpp.
//
// While you drive a BLITZ your car's pose is recorded ten times a second. Finish faster than your ghost (or set
// the first time) and the run is saved to ghosts\ next to the save. Next time you enter that BLITZ the ghost
// drives it with you, and the race panel shows how far ahead or behind it you are, in seconds.
#pragma once

struct GhostFrame { float x, y, z, qw, qx, qy, qz; };
struct Ghost { bool have; int car; Tune tune; vec3 paint; float time; double ox, oz; std::vector<GhostFrame> f; std::vector<float> prog; int model; float cgH; };
static Ghost g_ghost; static std::vector<GhostFrame> g_rec; static float g_recT; static bool g_ghostNew;
static const float GHOST_HZ = 10;
static void ghostPath(char* o, u64 key) { snprintf(o, MAX_PATH, "%sghosts\\%u_%08x%08x.ghost", g_data, g_seed, (u32)(key >> 32), (u32)key); }
static bool ghostLoad(u64 key) {
    g_ghost.have = false; g_ghost.f.clear(); g_ghost.prog.clear(); char p[MAX_PATH]; ghostPath(p, key); FILE* f = fopen(p, "rb"); if (!f) return false;
    char mg[4]; int ver = 0, n = 0; bool ok = fread(mg, 1, 4, f) == 4 && !memcmp(mg, "CLGH", 4) && fread(&ver, 4, 1, f) == 1 && ver == 1;
    ok = ok && fread(&g_ghost.car, 4, 1, f) == 1 && fread(&g_ghost.tune, sizeof(Tune), 1, f) == 1 && fread(&g_ghost.paint, sizeof(vec3), 1, f) == 1 && fread(&g_ghost.time, 4, 1, f) == 1;
    ok = ok && fread(&g_ghost.ox, 8, 1, f) == 1 && fread(&g_ghost.oz, 8, 1, f) == 1 && fread(&n, 4, 1, f) == 1 && n > 1 && n < 200000 && g_ghost.car >= 0 && g_ghost.car < NCARS;
    if (ok) { g_ghost.f.resize(n); ok = fread(g_ghost.f.data(), sizeof(GhostFrame), n, f) == (size_t)n; }
    fclose(f); if (!ok) { g_ghost.f.clear(); return false; }
    for (int i = 0; i < UP_COUNT; i++) g_ghost.tune.up[i] = (int)clampf((float)g_ghost.tune.up[i], 0, 3);
    for (int i = 0; i < ST_COUNT; i++) if (g_ghost.tune.set[i] < 0 || g_ghost.tune.set[i] >= SETUP_N[i]) g_ghost.tune.set[i] = 0;
    g_ghost.model = modelFor(g_ghost.car, g_ghost.paint, g_ghost.tune); g_ghost.cgH = statsFor(g_ghost.car, g_ghost.tune).cgH; g_ghost.have = true; return true;
}
static void ghostSave(u64 key, float time) {
    if (g_quiet || g_visit || g_rec.size() < 2) return; char d[MAX_PATH]; snprintf(d, MAX_PATH, "%sghosts", g_data); CreateDirectoryA(d, 0);
    char p[MAX_PATH], tp[MAX_PATH]; ghostPath(p, key); snprintf(tp, MAX_PATH, "%s.tmp", p); FILE* f = fopen(tp, "wb"); if (!f) return;
    int ver = 1, n = (int)g_rec.size(), car = g_pc.id; vec3 paint = g_pc.paint; const Tune& t = g_pc.tune; const DP& o = g_race.d.path.p[0];
    fwrite("CLGH", 1, 4, f); fwrite(&ver, 4, 1, f); fwrite(&car, 4, 1, f); fwrite(&t, sizeof(Tune), 1, f); fwrite(&paint, sizeof(vec3), 1, f); fwrite(&time, 4, 1, f);
    fwrite(&o.x, 8, 1, f); fwrite(&o.z, 8, 1, f); fwrite(&n, 4, 1, f); fwrite(g_rec.data(), sizeof(GhostFrame), n, f);
    bool ok = fflush(f) == 0 && !ferror(f); fclose(f); if (ok) MoveFileExA(tp, p, MOVEFILE_REPLACE_EXISTING); else DeleteFileA(tp);
}
// How far the ghost had got at each frame, measured the way raceUpdate measures you (checkpoints passed, then how close
// it is to the next one), so any road through the streets compares fairly.
static void ghostPrepare() {
    int n = (int)g_race.d.cpts.size(), cp = 0; if (!g_ghost.have || !n) return; float leg = (float)g_race.d.len / n, far_ = 0; g_ghost.prog.resize(g_ghost.f.size());
    for (size_t i = 0; i < g_ghost.f.size(); i++) {
        const DP& c = g_race.d.cpts[tmin(cp, n - 1)]; float dd = len2d((float)(c.x - g_ghost.ox - g_ghost.f[i].x), (float)(c.z - g_ghost.oz - g_ghost.f[i].z));
        far_ = tmax(far_, cp >= n ? n * leg : cp * leg + tmax(0.0f, leg - dd)); g_ghost.prog[i] = far_; if (dd < 20 && cp < n) cp++;
    }
}
static void ghostRaceStart() { g_rec.clear(); g_recT = 0; g_ghostNew = false; g_ghost.have = false; if (g_race.d.kind == RK_BLITZ && ghostLoad(g_race.d.key)) ghostPrepare(); }
static void ghostRecord() {
    if (!g_race.on || g_race.d.kind != RK_BLITZ || g_race.phase != 1 || g_race.pFinished) return; const DP& o = g_race.d.path.p[0];
    while (g_recT <= g_race.t && g_rec.size() < 190000) { GhostFrame f = { (float)(pWX() - o.x), g_pc.p.y, (float)(pWZ() - o.z), g_pc.vq.w, g_pc.vq.x, g_pc.vq.y, g_pc.vq.z }; g_rec.push_back(f); g_recT += 1 / GHOST_HZ; }
}
// called when a BLITZ ends: keep the run if it beat the ghost
static void ghostFinish() {
    if (g_race.d.kind != RK_BLITZ || !g_race.pFinished) return;
    if (!g_ghost.have || g_race.finT < g_ghost.time) { ghostSave(g_race.d.key, g_race.finT); g_ghostNew = true; }
}
static bool ghostPose(float t, vec3& p, quat& q) {
    if (!g_ghost.have) return false; float k = clampf(t * GHOST_HZ, 0, (float)g_ghost.f.size() - 1.001f); int i = (int)k; float u = k - i;
    const GhostFrame& a = g_ghost.f[i]; const GhostFrame& b = g_ghost.f[i + 1];
    p = toLocal(g_ghost.ox + a.x + (b.x - a.x) * u, a.y + (b.y - a.y) * u, g_ghost.oz + a.z + (b.z - a.z) * u);
    quat qa = { a.qw, a.qx, a.qy, a.qz }, qb = { b.qw, b.qx, b.qy, b.qz }; if (qa.w * qb.w + qa.x * qb.x + qa.y * qb.y + qa.z * qb.z < 0) { qb.w = -qb.w; qb.x = -qb.x; qb.y = -qb.y; qb.z = -qb.z; }
    quat r = { qa.w + (qb.w - qa.w) * u, qa.x + (qb.x - qa.x) * u, qa.y + (qb.y - qa.y) * u, qa.z + (qb.z - qa.z) * u }; q = qnorm(r); return true;
}
// a see-through car: glowing at the edges, clear in the middle
static void drawGhost() {
    if (!g_race.on || !g_ghost.have) return; vec3 p; quat q; if (!ghostPose(g_race.phase == 0 ? 0 : g_race.t, p, q)) return;
    vec3 base = p - g_camL; float dme = len(p - g_pc.p); float fadeK = smooth(2.5f, 9.0f, dme); if (fadeK < 0.02f) return;
    const CarModel& m = g_models[g_ghost.model]; vec3 col = V(0.35f, 0.8f, 1.0f); u8 s = (u8)(2 + 6 * fadeK);
    for (const Vtx& v0 : m.lo.size() ? m.lo[0].body : m.body) {
        vec3 lp = V(v0.x, v0.y - g_ghost.cgH, v0.z); vec3 wp = base + qrot(q, lp); vec3 n = qrot(q, V(v0.nx / 127.0f, v0.ny / 127.0f, v0.nz / 127.0f));
        float rim = 1 - fabsf(dot(n, norm(wp))); float k = (0.12f + 0.88f * rim * rim);
        pushV(F.glow, wp, n, col.x * k, col.y * k, col.z * k, s);
    }
}
// seconds ahead of (negative) or behind (positive) the ghost at the same point on the route
static bool ghostDelta(float& d) {
    if (!g_ghost.have || g_ghost.prog.empty() || g_race.phase != 1) return false; float me = g_race.pProg; if (me <= 0) return false;
    const std::vector<float>& P = g_ghost.prog; auto it = std::lower_bound(P.begin(), P.end(), me); if (it == P.end()) return false;
    size_t i = it - P.begin(); float t = i / GHOST_HZ; if (i > 0 && P[i] > P[i - 1]) t -= (P[i] - me) / (P[i] - P[i - 1]) / GHOST_HZ;
    d = g_race.t - t; return true;
}
