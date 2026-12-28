// SKIIBAL - endless downhill. Skiers come out of the trees to snowball you; you have a bolt-action rifle.
// main.cpp: window, loop, controls, the screens and the HUD, the autopilot (title demo and --shots).
#include "engine.h"
#include "draw.h"

static FILE* g_log = 0;
void logf_(const char* fmt, ...) { if (!g_log) return; va_list a; va_start(a, fmt); vfprintf(g_log, fmt, a); va_end(a); fputc('\n', g_log); fflush(g_log); }
void fatal(const char* fmt, ...) { char b[1024]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); LOG("FATAL: %s", b); MessageBoxA(0, b, "SKIIBAL", MB_ICONERROR); ExitProcess(1); }

static float g_sens = 1.0f; static bool g_music = true; static bool g_shots = false; static bool g_tuneOpen = false; static bool g_perkOpen = false; static float g_perkT = 0;
static void saveCfg(const char* path = "skiibal.cfg") { if (g_shots) return; FILE* f = fopen(path, "w"); if (!f) return;
    fprintf(f, "passv 2\nxp %lld\nown %u\nunlockall %d\ngoaldone %llu\ngoallap %d\nseen %d\nhints %u\nfoeseen %llu\nlessons %u\n", g_xp, g_own, g_unlockAll ? 1 : 0, g_goalDone, g_goalLap, g_seenNew ? 1 : 0, g_hintDone, (unsigned long long)g_foeSeen, g_lessons);
    for (int i = 0; i < 3; i++) fprintf(f, "goalid%d %d\ngoaln%d %lld\n", i, g_goal[i].id, i, g_goal[i].n);
    fprintf(f, "liferuns %lld\nlifem %lld\nlifekills %lld\nlifebosses %lld\nlifesecs %lld\n", LF.runs, LF.m, LF.kills, LF.bosses, LF.secs);
    for (int i = 0; i < NMTN * 3; i++) fprintf(f, "best%d %lld\n", i, g_bestM[i / 3][i % 3]);   // (the first three are the home mountain's)
    for (int i = 0; i < GSLOTS; i++) fprintf(f, "gear%d %d\n", i, g_gear[i]);
    fprintf(f, "mountain %d\ndiff %d\nsens %.2f\nturnsens %.3f\nmusic %d\n", g_mtn, g_diff, g_sens, g_turnSens, g_music ? 1 : 0);
    fprintf(f, "daily %d\ndailydate %d\ndailybest0 %lld\ndailybest1 %lld\ndailybest2 %lld\n", g_daily ? 1 : 0, g_dailyDate, g_dailyBests[0], g_dailyBests[1], g_dailyBests[2]); fclose(f); }

static void loadCfg(const char* path = "skiibal.cfg") { FILE* f = fopen(path, "r"); if (!f) return; char k[32]; double v; int passv = 1; bool pass = false, hints = false, less = false; while (fscanf(f, "%31s %lf", k, &v) == 2) {
        if (!strcmp(k, "passv")) passv = (int)v;
        if (!strcmp(k, "foeseen")) g_foeSeen = (u64)tmax(0.0, v);
        if (!strcmp(k, "lessons")) { less = true; g_lessons = (u32)v; }
        if (!strcmp(k, "hints")) { hints = true; g_hintDone = (u32)v; }
        if (!strcmp(k, "xp")) { pass = true; g_xp = tmax(0ll, (long long)v); } if (!strcmp(k, "own")) g_own = (u32)v; if (!strcmp(k, "unlockall")) g_unlockAll = v != 0; if (!strcmp(k, "seen")) g_seenNew = v != 0;
        if (!strcmp(k, "goaldone")) g_goalDone = (unsigned long long)v; if (!strcmp(k, "goallap")) g_goalLap = (int)clampf((float)v, 0, 1000);
        if (!strcmp(k, "liferuns")) LF.runs = (long long)v; if (!strcmp(k, "lifem")) LF.m = (long long)v; if (!strcmp(k, "lifekills")) LF.kills = (long long)v; if (!strcmp(k, "lifebosses")) LF.bosses = (long long)v; if (!strcmp(k, "lifesecs")) LF.secs = (long long)v;
        { int s; if (sscanf(k, "goalid%d", &s) == 1 && s >= 0 && s < 3) g_goal[s].id = v >= 0 && v < NGOAL ? (int)v : -1; if (sscanf(k, "goaln%d", &s) == 1 && s >= 0 && s < 3) g_goal[s].n = (long long)v; }
        if (!strcmp(k, "best")) g_bestM[0][2] = (long long)v;   // from before difficulties: that was hard mode
        int q; if (sscanf(k, "best%d", &q) == 1 && q >= 0 && q < NMTN * 3) g_bestM[q / 3][q % 3] = (long long)v;
        if (sscanf(k, "gear%d", &q) == 1 && q >= 0 && q < GSLOTS) setGear(q, (int)v);
        if (!strcmp(k, "mountain")) g_mtn = (int)clampf((float)v, 0, NMTN - 1);
        if (sscanf(k, "dailybest%d", &q) == 1 && q >= 0 && q < 3) g_dailyBests[q] = (long long)v;
        if (!strcmp(k, "diff")) g_diff = (int)clampf((float)v, 0, 2);
        if (!strcmp(k, "daily")) g_daily = v != 0; if (!strcmp(k, "dailydate")) g_dailyDate = (int)v;
        if (!strcmp(k, "sens")) g_sens = clampf((float)v, 0.1f, 5); if (!strcmp(k, "turnsens")) g_turnSens = clampf((float)v, 0.2f, 1.8f); if (!strcmp(k, "music")) g_music = v != 0; }
    fclose(f); if (g_daily) g_mtn = 0; if (!pass) migrateProgress(); else if (passv < 2) migrateOwn(); goalsCheck(); if (!hints && g_xp > 0) g_hintDone = ~0u; if (!less) g_hintDone &= ~2u; /* (HT_JUMP: it never used to say you have to hold it, so everybody hears that once) */ }   // (the daily one is always built on the home mountain)
static void setDiff(int d) { d = (d + 3) % 3; if (d == g_diff) return; g_diff = d; saveCfg(); }
// the run is over, whichever way (wiped out, restarted, quit to the title, window closed): if it's a record, keep it.
// It used to be saved only when you died, so a record run that you restarted or quit out of was lost.
static void recordBest() {
    if (g_attract || g_shots || g_runTuned || g_newBest || S.total <= 0) return;
    if (S.total > curBest()) { curBest() = S.total; g_newBest = true; saveCfg(); LOG("new best %lld (%s%s)", S.total, g_daily ? "daily " : "", DF.name); }
}
// everything that happens once when a run ends: the record, then what it earned on the ski pass
static void endRun() { if (g_attract) return; goalStep(); const int medal0 = medalOf(mtnBest(g_mtn)); recordBest(); finishProgress(medal0); saveCfg(); }
static const u32 DIFFCOL[3] = { 0x70e090ff, 0x80c0ffff, 0xff6050ff };

static void startRun(bool attract) { ER.on = false; resetRun(attract); clearCaches(); g_perkOpen = false; setHour(MT.hour > 0 ? MT.hour : attract ? 17.0f : T_DAYSTART); }   // (the home mountain's title demo skis into the sunset)
// the title's own run is the preview of the mountain you've picked: it starts just above the first thing that mountain is known for
static void titleRun() { startRun(true); if (!g_mtn) return; const float z = HOLLOW ? 520 : siteOf(2).kind ? siteOf(2).z - 190 : 560; P.pos = V(pathX(z), 0, z); P.pos.y = groundH(P.pos.x, z); P.startZ = P.lastZ = z; P.heading = atan2f(pathX(z + 10) - pathX(z), 10); P.vel = V(sinf(P.heading), 0, cosf(P.heading)) * 24.0f; }
// W / S on the title goes round the mountains, with today's daily one after the last
static int mtnSlot() { return g_daily ? NMTN : g_mtn; }
static void setMtn(int m) { m = (m + NMTN + 1) % (NMTN + 1); g_daily = m == NMTN; g_mtn = g_daily ? 0 : m; if (g_daily) dailyRoll(); saveCfg(); titleRun(); }
static const char* mtnName() {
    if (!g_daily) return MT.name;
    static const char* MON[12] = { "JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC" };
    static char b[40]; const int d = g_dailyDate ? g_dailyDate : todayKey(); snprintf(b, sizeof b, "DAILY MOUNTAIN  %d %s", d % 100, MON[tmin(11, tmax(0, (d / 100) % 100 - 1))]); return b;
}

// --shots: render the music offline and log how its energy splits across the spectrum (and keep a WAV of it)
static void musicReport(int style, float inten, float thr, const char* tag, float secs) {
    Jungle* j = new Jungle(); j->reset(); j->wantStyle = style; j->wantSeed = 4242 + style; j->intensity = inten; j->threat = thr; j->heat = inten; if (!strcmp(tag, "calm")) j->calm = 1;   // the real before-the-fight state
    static double mt[9]; memset(mt, 0, sizeof mt); j->meter = mt;
    const int SR = 44100; int n = (int)(secs * SR), skip = 6 * SR; std::vector<short> pcm; pcm.reserve((size_t)(n - skip) * 2);
    float l1 = 0, l2 = 0, l3 = 0; double e[5] = {}; float pk = 0; const float k1 = 1 - expf(-2 * PI * 90 / SR), k2 = 1 - expf(-2 * PI * 250 / SR), k3 = 1 - expf(-2 * PI * 2000 / SR);
    for (int i = 0; i < n; i++) {
        j->heat = inten; float L, R; j->render(L, R); float x = (L + R) * 0.5f;
        l1 += (x - l1) * k1; l2 += (x - l2) * k2; l3 += (x - l3) * k3;
        if (i >= skip) { float b[4] = { l1, l2 - l1, l3 - l2, x - l3 }; for (int k = 0; k < 4; k++) e[k] += b[k] * b[k]; e[4] += x * x; pk = tmax(pk, fabsf(x));
            pcm.push_back((short)(clampf(L * 0.55f, -1, 1) * 32000)); pcm.push_back((short)(clampf(R * 0.55f, -1, 1) * 32000)); }
    }
    double m = (double)(n - skip); auto db = [&](double v) { return 10 * log10(v / m + 1e-12); };
    LOG("  layers dB: break %.1f low %.1f hits %.1f tom %.1f pad %.1f stab %.1f lead %.1f top %.1f fx %.1f | bars intro %d roll %d drop %d half %d down %d",
        db(mt[0]), db(mt[1]), db(mt[2]), db(mt[3]), db(mt[4]), db(mt[5]), db(mt[6]), db(mt[7]), db(mt[8]), j->secCount[0], j->secCount[1], j->secCount[2], j->secCount[3], j->secCount[4]);
    LOG("music %s: total %.1f dB  sub<90 %.1f  bass90-250 %.1f  mid250-2k %.1f  high>2k %.1f  peak %.2f", tag, db(e[4]), db(e[0]), db(e[1]), db(e[2]), db(e[3]), pk);
    char path[64]; snprintf(path, sizeof path, "shots\\music_%s.wav", tag); FILE* f = fopen(path, "wb");
    if (f) { unsigned int dataB = (unsigned int)(pcm.size() * 2), v; unsigned short s;
        fwrite("RIFF", 1, 4, f); v = 36 + dataB; fwrite(&v, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f); v = 16; fwrite(&v, 4, 1, f); s = 1; fwrite(&s, 2, 1, f); s = 2; fwrite(&s, 2, 1, f);
        v = SR; fwrite(&v, 4, 1, f); v = SR * 4; fwrite(&v, 4, 1, f); s = 4; fwrite(&s, 2, 1, f); s = 16; fwrite(&s, 2, 1, f); fwrite("data", 1, 4, f); fwrite(&dataB, 4, 1, f); fwrite(pcm.data(), 2, pcm.size(), f); fclose(f); }
    delete j;
}

// ---------------------------------------------------------------- camera from the player
static bool g_portrait = false; static Cam g_portraitCam;   // --shots only: a camera of its own, the run frozen, no gun or HUD
static float g_fovTest = 0; static bool g_freeze = false;   // --fov: one moment held still and looked at through every lens
static Cam makeCam(float realT) {
    if (g_portrait) return g_portraitCam;
    vec3 F, R, U; playerBasis(F, R, U);
    float sp = len(P.vel);
    // ski chatter: a fine high-frequency rumble that grows with speed while on the snow
    float rum = (P.ground && P.crashT <= 0 ? clampf((sp - 14) / 40, 0, 1) : 0) * 0.0035f * (1 - P.zoom * 0.8f) * (1 + P.carve) * T_RUMBLE;
    float sh = g_shake * g_shake * T_SHAKE;
    float ly = P.lookYaw + sinf(realT * 61) * 0.012f * sh + sinf(realT * 83 + 2) * rum;
    float lp = P.lookPitch + sinf(realT * 47 + 1) * 0.012f * sh + P.recoil * 0.035f + (sinf(realT * 97) + sinf(realT * 151 + 1) * 0.6f) * rum;
    vec3 d = F * (cosf(lp) * cosf(ly)) + R * (cosf(lp) * sinf(ly)) + U * sinf(lp);
    vec3 up = U * cosf(lp) - (F * cosf(ly) + R * sinf(ly)) * sinf(lp);
    Cam c; c.f = norm(d); c.u = norm(up); c.r = norm(cross(c.u, c.f)); c.u = cross(c.f, c.r);
    { const float a = PA.lean.x * T_DRIFTLEAN * cosf(P.lookYaw) * (1 - 0.7f * P.zoom); const vec3 r0 = c.r; c.r = r0 * cosf(a) - c.u * sinf(a); c.u = c.u * cosf(a) + r0 * sinf(a); }   // lean into a drift: round the crosshair, so it never moves your aim
    float eyeH = (P.crashT > 0 || P.dead) ? 0.55f : T_EYE - P.tuckK * 0.42f * (T_EYE / 1.62f) - PA.duck.x;
    c.eye = P.pos + V(0, 0.9f, 0) + U * (eyeH - 0.9f) - V(0, g_dip * T_VIEWKICK, 0);
    float h = groundH(c.eye.x, c.eye.z); if (c.eye.y < h + 0.25f) c.eye.y = h + 0.25f;
    if (const Site* s = caveIn(c.eye.z)) { const float u = c.eye.x - pathX(c.eye.z), top = caveY(c.eye.z) + caveCeil(u, caveW(*s, c.eye.z), caveH(*s, c.eye.z)) - 1.0f; if (c.eye.y > top) c.eye.y = tmax(top, h + 0.25f); }   // nor up in the roof of a cave
    // the lens never ends up inside a cabin or a boulder, whatever the body is doing
    { Cabin cb; const float M = 0.35f; if (cabinNear(c.eye.x, c.eye.z, cb, M) && c.eye.y < cb.y + 5.6f) {
        float ox = c.eye.x - cb.x, oz = c.eye.z - cb.z, px = cb.hw + M - fabsf(ox), pz = cb.hd + M - fabsf(oz); if (px < pz) c.eye.x += ox > 0 ? px : -px; else c.eye.z += oz > 0 ? pz : -pz; } }
    forRocks(c.eye.x, c.eye.z, 7, [&](const Rock& r) { float dx = c.eye.x - r.x, dz = c.eye.z - r.z, d = sqrtf(dx * dx + dz * dz), rr = r.s * 1.05f + 0.25f;
        if (d < rr && c.eye.y < r.y + r.s * 1.05f) { float k = (rr - d) / tmax(d, 1e-3f); c.eye.x += dx * k; c.eye.z += dz * k; } });
    // speed widens the lens by the same amount of picture whatever yours is set to: at 80 it's plain degrees, at 120 the same degrees would tear the edges off
    const float wide = clampf((sp - 10) * T_FOVSPD, 0, T_FOVSPDMAX) + g_fovKick, base = 2 * atanf(tanf(T_FOV * PI / 360) * tanf(tmin(80 + wide, 160.0f) * PI / 360) / tanf(40 * PI / 180)) * 180 / PI;
    c.fov = clampf(lerpf(base, P.weapon == W_RIFLE ? g_zoomFov : tmin(WD[P.weapon].adsFov, T_FOV * 0.74f), P.zoom), 5, 165); c.zn = 0.05f; c.zf = 1300; if (g_fovTest > 0) c.fov = g_fovTest;
    g_gunFov = clampf(lerpf(T_GUNFOV + clampf(wide * 0.16f, 0, 7), 62, P.zoom), 40, 115);   // the gun's own lens only breathes a little
    return c;
}

// ---------------------------------------------------------------- the autopilot: drives the title demo and --shots
static bool g_apTrick = false; static int g_apKind = 0;
static Input autopilot(float dt, bool shoot, Cam cam) {
    Input in = {};
    float sp = len(P.vel), look = 18 + sp * 0.9f;
    float tz = P.pos.z + look, tx = pathX(tz);
    bool kick = false; int k = (int)floorf((P.pos.z - 30) / KSEG);
    for (int kk = k; kk <= k + 1; kk++) { Kicker K; if (kickerOf(kk, K) && K.z > P.pos.z - 2 && K.z < P.pos.z + 90) { tx = K.x; tz = K.z + 2; kick = true; break; } }
    if (!kick) { float bz = 1e9f; forFeatures(P.pos.z, P.pos.z + 80, [&](const Feature& f) {   // through the gates, and onto the rails
        for (int i = 0; i < f.nGate; i++) { float d = f.g[i].z - P.pos.z; if (d > 1.5f && d < 60 && d < bz) { bz = d; tx = f.g[i].x; tz = f.g[i].z; } }
        for (int i = 0; i < f.nRail; i++) { const Rail& r = f.r[i]; float d = r.z - P.pos.z; if (d > -2 && d < 75 && d < bz) { bz = d; float back = d > 14 ? 10.0f : -8.0f; tx = r.x - r.dx * back; tz = r.z - r.dz * back; } } }); }
    { const Site& s = siteAt(P.pos.z + 45); const float d = s.z - P.pos.z;   // onto the bridge, and not under a train
      if (s.kind == H_BRIDGE && d > -GORGEW && d < 100) { tz = tmax(P.pos.z + 9, s.z - GORGEW - 2); tx = deckX(s, tz); kick = d < GORGEW + 25; }
      if (s.kind == H_RAIL && TRN.k == s.k && d > 3 && d < 75) { const float eta = d / tmax(P.vel.z, 6.0f); if (eta > -TRN.x / TRN.v - 0.5f && eta < (trainLen() - TRN.x) / TRN.v + 0.4f) { const float lip = d - RAMPZ;   // off the ramp and over it, if there's any speed on
          if ((lip < 10 && P.vel.z < 12) || (lip < 12 && fabsf(P.pos.x - pathX(s.z - RAMPZ)) > RAMPW)) in.brake = true; else if (P.ground && lip > 0 && lip < P.vel.z * 0.06f) in.jump = true; } } }
    float want = atan2f(tx - P.pos.x, tz - P.pos.z); float st = wrapAngle(want - (P.ground ? P.heading : atan2f(P.vel.x, P.vel.z))) * 3.0f;
    if (!kick) {   // dodge trees in the way
        vec3 vd = len(flatv(P.vel)) > 1 ? norm(flatv(P.vel)) : V(sinf(P.heading), 0, cosf(P.heading)), vr = V(vd.z, 0, -vd.x);
        forTrees(P.pos.x, P.pos.z, 12 + sp * 0.4f, [&](const Tree& t) { vec3 d = V(t.x - P.pos.x, 0, t.z - P.pos.z); float ah = dot(d, vd); if (ah < 0 || ah > 8 + sp * 0.5f) return; float lt = dot(d, vr); if (fabsf(lt) < 2.2f) st += (lt > 0 ? -1.0f : 1.0f) * 2.5f; });
        forRocks(P.pos.x, P.pos.z, 14 + sp * 0.8f, [&](const Rock& r) { vec3 d = V(r.x - P.pos.x, 0, r.z - P.pos.z); float ah = dot(d, vd); if (ah < 0 || ah > 8 + sp * 0.8f) return; float lt = dot(d, vr); if (fabsf(lt) < r.s * 1.05f + 1.6f) st += (lt > 0 ? -1.0f : 1.0f) * 2.5f; });
    }
    { const Site& s = siteAt(P.pos.z + 20); if (s.kind == H_LAKE) for (int i = 0; i < LHOLES; i++) { const Hole h = lakeHole(s, i); const float dz = h.z - P.pos.z, dx = h.x - (P.pos.x + P.vel.x * clampf(dz / tmax(P.vel.z, 5.0f), 0, 1.5f)); if (dz > 0 && dz < 45 && fabsf(dx) < h.r + 1.5f) st += (dx > 0 ? -1.0f : 1.0f) * 2; }
      if (s.kind == H_CAVE) for (int i = 0; i < CPILLARS; i++) { const Pillar h = cavePillar(s, i); const float dz = h.z - P.pos.z, dx = h.x - (P.pos.x + P.vel.x * clampf(dz / tmax(P.vel.z, 5.0f), 0, 1.5f)); if (dz > 0 && dz < 40 && fabsf(dx) < h.r + 1.6f) st += (h.x > pathX(h.z) ? -1.0f : 1.0f) * 2.2f; } }
    if (P.ground && (lavaAt(P.pos.x + P.vel.x * 0.10f, P.pos.z + P.vel.z * 0.10f) || lavaAt(P.pos.x + P.vel.x * 0.17f, P.pos.z + P.vel.z * 0.17f))) in.jump = true;   // and the lava
    if (P.ground) {   // hop the logs
        int k0 = (int)floorf(P.pos.z / LOGS); for (int kk = k0 - 1; kk <= k0 + 1; kk++) { Log g; if (!logAt(kk, g)) continue; float dz = g.z - P.pos.z, vz = tmax(1.0f, P.vel.z), xAt = P.pos.x + P.vel.x * dz / vz; if (dz > 0 && dz < vz * 0.3f + 1 && fabsf(xAt - g.x) < g.half + 1) in.jump = true; }
    }
    (P.ground ? in.steer : in.airIn) = clampf(st, -1, 1);
    in.tuck = sp < 31;
    if (!P.ground) {
        if (!g_apTrick && P.airT > 0.08f && P.airT < 0.2f && P.pos.y + P.vel.y * 0.95f - 0.45f * airGrav(P.vel) > groundH(P.pos.x + P.vel.x * 0.95f, P.pos.z + P.vel.z * 0.95f)) /* still in the air a second from now: time for a trick */ { g_apTrick = true; g_apKind = (g_apKind + 1) % 3; }
        if (g_apTrick) {
            if (g_apKind != 0 && fabsf(P.flip) < 2 * PI - 0.5f) in.flipIn = g_apKind == 1 ? 1.0f : -1.0f;   // a grab, a backflip, a frontflip with a grab
            if (g_apKind != 1) in.grab = true;
        }
    } else g_apTrick = false;
    // aim at the nearest skier that can be seen and shoot when on him
    if (shoot) {
        Enemy* best = 0; float bd = 1e9f;
        for (auto& e : EN) { if (!e.alive) continue; float d = len(e.pos - P.pos); if (d < 110 && d < bd) { bd = d; best = &e; } }
        vec3 F, R, U; playerBasis(F, R, U);
        if (best) {
            const EPose bp = enemyPose(*best); vec3 tgt = ((best->id & 1) ? bp.head : bp.chest) + best->vel * 0.02f; vec3 dir = norm(tgt - cam.eye);
            float lx = dot(dir, R), ly = dot(dir, U), lz = dot(dir, F); float wy = atan2f(lx, lz), wp = asinf(clampf(ly, -1, 1));
            float ey = wrapAngle(wy - P.lookYaw), ep = wp - P.lookPitch; float k2 = tmin(1.0f, dt * 9);
            P.lookYaw += ey * k2; P.lookPitch += ep * k2;
            int w = P.weapon; float tol = (w == W_MINI || w == W_FLAME || w == W_SAW) ? 0.05f : 0.01f;
            bool inRange = w == W_FLAME ? bd < 15 : w == W_SAW ? bd < 8 : w == W_RPG ? bd > 12 : true;
            if (fabsf(ey) < tol && fabsf(ep) < tol && inRange && P.reloadT <= 0 && (WD[w].mag == 0 || P.mag[w] > 0) && P.crashT <= 0) in.fire = true;
        } else { P.lookYaw *= 1 - tmin(1.0f, dt * 2); P.lookPitch += (-0.12f - P.lookPitch) * tmin(1.0f, dt * 2); }
    }
    return in;
}

// --feel: how the mountain rides, in numbers. The autopilot skis six mountains with nobody on them, from 12 km down (every
// kind of zone open), and the log gets, per zone: speed, time in the air, hops too short to do anything with, proper jumps,
// landings that hurt, crashes, trees hit, and how hard the snow shakes you up and down
static void feelReport() {
    struct Z { double t, v, air, jolt, slow; int hop, jump, hard, crash, tree; float vmax, big; } z[Z_COUNT] = {}; std::unordered_map<std::string, int> why; double ct = 0, cv = 0; float clean = 0; int gh = 0, gm = 0, gr = 0, pf = 0; float grm = 0, dist = 0;
    for (int s = 0; s < 6; s++) {
        startRun(true); g_seed = 1001 + s * 7717; clearCaches();
        P.pos = V(pathX(12000), 0, 12000); P.pos.y = groundH(P.pos.x, P.pos.z); P.heading = atan2f(pathX(12010) - pathX(12000), 10); P.vel = V(sinf(P.heading), 0, cosf(P.heading)) * 20.0f;
        const float dt = 1.0f / 120; float airT = 0, vyMax = 0, lastVy = 0; bool was = true, crashed = false; size_t felled = 0;
        for (int i = 0; i < 120 * 100; i++) {
            Z& q = z[zoneAt(P.pos.z)]; vec3 v0 = P.vel; Input in = autopilot(dt, false, Cam()); updatePlayer(dt, in);
            float v = len(P.vel); q.t += dt; q.v += v * dt; q.vmax = tmax(q.vmax, v); if (v < 18) q.slow += dt;
            { static float sl = 0; sl = v < 12 ? sl + dt : 0; if (sl > 3) { sl = -6; const Feature& f = featureOf((int)floorf(P.pos.z / FSEG)); float td = 99; forTrees(P.pos.x, P.pos.z, 6, [&](const Tree& t) { td = tmin(td, hypotf(t.x - P.pos.x, t.z - P.pos.z)); });
                LOG("ride stuck: mountain %d at %.0f, %.1f off the path, %.1f m/s, heading %.2f (path %.2f), nearest tree %.1f, gates %d rails %d grinding %d steer %.1f", s, P.pos.z, P.pos.x - pathX(P.pos.z), v, wrapAngle(P.heading), atan2f(pathX(P.pos.z + 10) - pathX(P.pos.z), 10), td, f.nGate, f.nRail, (int)P.grind, in.steer); } }
            if (was && P.ground) { float a = (P.vel.y - lastVy) / dt; q.jolt += (double)a * a * dt; } lastVy = P.vel.y;
            if (!P.ground) { q.air += dt; airT += dt; vyMax = tmin(vyMax, P.vel.y); }
            else if (!was) { float imp = -dot(v0, groundN(P.pos.x, P.pos.z)); if (airT < 0.25f) q.hop++; else if (airT > 0.6f) q.jump++; q.big = tmax(q.big, airT); if (imp > T_LANDHURT) q.hard++; airT = 0; }
            if (P.crashT > 0 && !crashed) { q.crash++; why[g_crashWhy]++; clean = -8; } clean += dt; if (clean > 0) { ct += dt; cv += v * dt; } crashed = P.crashT > 0; was = P.ground;
            if (g_felled.size() > felled) q.tree += (int)(g_felled.size() - felled); felled = g_felled.size();
        }
        gh += g_gatesHit; gm += g_gatesMiss; gr += g_grinds; grm += g_grindM; pf += g_perfects; dist += P.pos.z - 12000;
    }
    LOG("ride extras over %.1f km: gates %d through, %d missed | grinds %d, %.0f m each | perfect landings %d", dist / 1000, gh, gm, gr, grm / tmax(1, gr), pf);
    {   // how much of it there is, and that nothing solid stands on a rail or in a gate
        int cs = 0, rl = 0, bad = 0; for (int k = 0; k < 400; k++) { const Feature f = featureOf(k); cs += f.nGate > 0; rl += f.nRail;
            auto chk = [&](float x, float z) { forTrees(x, z, 2, [&](const Tree& t) { if (hypotf(t.x - x, t.z - z) < 1.5f) bad++; }); forRocks(x, z, 4, [&](const Rock& r) { if (hypotf(r.x - x, r.z - z) < r.s + 1) bad++; }); Cabin c; if (cabinNear(x, z, c, 1)) bad++; };
            for (int i = 0; i < f.nGate; i++) chk(f.g[i].x, f.g[i].z); for (int i = 0; i < f.nRail; i++) for (float u = 0; u < f.r[i].len; u += 2) chk(f.r[i].x + f.r[i].dx * u, f.r[i].z + f.r[i].dz * u); }
        LOG("ride placed over 120 km: %d courses, %d rails, %d things in the way", cs, rl, bad);
        // and what crosses overhead: how many of each, and how high the lowest wire of each kind hangs over the run
        int n[3] = {}, ks = (int)(120000 / OVS); float low[3] = { 99, 99, 99 }, close = 99; for (int k = 0; k < ks; k++) { const Over& o = overOf(k); if (!o.has) continue; n[o.kind]++;
            for (int i = 0; i < o.n; i++) close = tmin(close, fabsf(o.p[i].x - pathX(o.p[i].z)));
            for (int i = 0; i + 1 < o.n; i++) { const vec3 a = o.p[i] + V(0, o.h[i], 0), b = o.p[i + 1] + V(0, o.h[i + 1], 0); for (int j = 0; j <= 20; j++) { const vec3 p = mix(a, b, j / 20.0f); if (fabsf(p.x - pathX(p.z)) > 14) continue; const float f = j / 20.0f, sag = len(b - a) * 0.03f * 4 * f * (1 - f); low[o.kind] = tmin(low[o.kind], p.y - sag - groundH(p.x, p.z)); } } }
        LOG("ride overhead in 120 km: %d phone lines (lowest %.1f m over the run), %d lifts (%.1f), %d power lines (%.1f), nearest pole %.1f m from the middle", n[0], low[0], n[1], low[1], n[2], low[2], close);
    }
    for (int k = 0; k < Z_COUNT; k++) { Z& q = z[k]; double m = tmax(1.0, q.t) / 60; LOG("ride %-14s %4.0fs  avg %3.0f max %3.0f km/h  slow %2.0f%%  air %2.0f%% longest %.1fs | per min: hops %.1f jumps %.1f hard %.1f crashes %.1f trees %.1f | shake %.0f",
        ZONE_NAMES[k], q.t, q.v / tmax(1.0, q.t) * 3.6, q.vmax * 3.6f, 100 * q.slow / tmax(1.0, q.t), 100 * q.air / tmax(1.0, q.t), q.big, q.hop / m, q.jump / m, q.hard / m, q.crash / m, q.tree / m, sqrt(q.jolt / tmax(1.0, q.t))); }
    LOG("ride cruising (8 s clear of any crash): %.0f km/h", cv / tmax(1.0, ct) * 3.6); for (auto& w : why) LOG("ride crash %s x%d", w.first.c_str(), w.second);
    // the moves themselves: does a stomp stomp, and is a held jump bigger than a tap
    { const float dt = 1.0f / 120; Input in = {}; in.charge = true; startRun(true); P.pos.y += 8; P.ground = false; P.airT = 1; P.coyote = 0; in.jump = true; updatePlayer(dt, in);
      bool st = P.stomp && P.vel.y <= -T_STOMPV * 0.95f; float pw[2]; for (int h = 0; h < 2; h++) { startRun(true); in = Input(); in.charge = true; in.jump = in.jumpHeld = true; int n = h ? 48 : 3; for (int i = 0; i < n; i++) { updatePlayer(dt, in); in.jump = false; } in.jumpHeld = false; updatePlayer(dt, in); pw[h] = P.ground ? 0 : P.jumpPow; }
      LOG("ride moves: stomp %s, tap jump %.2f, held jump %.2f", st ? "works" : "BROKEN", pw[0], pw[1]);
      // A and D in the air: how far apart they land you, and that neither turns you nor speeds you up, in the air or on landing
      vec3 at[3]; float turned = 0, v0 = 0, vmax = 0, held = 0; for (int s = 0; s < 3; s++) { startRun(true); P.vel = V(sinf(P.heading), 0, cosf(P.heading)) * 25.0f; P.pos.y += 3; P.ground = false; P.airT = 0; P.coyote = 0; P.vel.y = 3; v0 = len(flatv(P.vel)); in = Input(); in.charge = true; in.airIn = (float)(s - 1);
          float h0 = P.heading, y0 = P.lookYaw; int i = 0; for (; i < 600 && !P.ground; i++) { updatePlayer(dt, in); if (!P.ground) vmax = tmax(vmax, len(flatv(P.vel))); } held = i * dt; at[s] = P.pos; turned = tmax(turned, fabsf(wrapAngle(P.heading + P.residYaw + P.lookYaw - h0 - y0))); }
      LOG("ride air control: %.1fs up, A lands %.1f m left, D %.1f m right, turned %.3f rad, speed %.1f -> at most %.1f", held, len(at[0] - at[1]), len(at[2] - at[1]), turned, v0, vmax); }
    PARTS.clear(); POPS.clear();
}

#include "foetest.h"   // --foe: the same for the big cast, and their portraits

// --feel --rare: every rare enemy and every event, on three mountains each, against an autopilot that never shoots: how often it
// gets you and for how much, how it ends, and that wrecks clear up after themselves. Then five minutes with everything switched on
static void rareReport() {
    const float dt = 1.0f / 120; g_diff = 2; g_god = false; g_state = ST_PLAY;
    auto begin = [&](int s) { startRun(false); g_state = ST_PLAY; g_seed = 5003 + s * 7717; clearCaches(); g_spawnT = g_rareT = g_evT = g_nextBossT = 1e9f; P.pos = V(pathX(3000), 0, 3000); P.pos.y = groundH(P.pos.x, P.pos.z); P.startZ = 3000; P.lastZ = 3000; P.heading = atan2f(pathX(3010) - pathX(3000), 10); P.vel = V(sinf(P.heading), 0, cosf(P.heading)) * 28.0f; };
    float dmg = 0; int hits = 0, bad = 0; const char* where = "";
    auto tick = [&](bool war, bool brake) { P.hp = MAXHP; if (war) { g_atWar = true; g_warT = 0; } Input in = autopilot(dt, false, Cam()); if (brake) { in.brake = true; in.tuck = false; }
        auto chk = [&](const char* w) { const float d = MAXHP - P.hp; if (d > 0.01f) { hits++; dmg += d; P.hp = MAXHP; } if (!(len(P.pos) < 1e7f)) { bad++; where = w; } };
        updatePlayer(dt, in); P.hp = MAXHP; animPlayer(dt, in); updateEnemies(dt); chk("enemies"); updateBalls(dt); chk("balls"); updateRockets(dt); updateEvents(dt); chk("events"); updateHazards(dt); chk("hazards"); updateFelled(dt); chk("trees"); updateFx(dt); g_playT += dt; for (auto& e : EN) if (!(len(e.pos) < 1e7f) || !(len(e.vel) < 500)) { bad++; where = "enemy"; } };
    for (int t = E_SLED; t <= E_WOLF; t++) for (int s = 0; s < 3; s++) {
        begin(s); tick(true, false); spawnRare(t); dmg = 0; hits = 0; float nearest = 1e9f, up = 0; int n0 = (int)EN.size(), shot = 0; size_t was = 0;
        for (int i = 0; i < 120 * 40; i++) { tick(true, false); if (EN.empty()) break; up += dt; for (auto& e : EN) nearest = tmin(nearest, len(e.pos - P.pos)); if (BALLS.size() > was) shot += (int)(BALLS.size() - was); was = BALLS.size(); }
        // then shoot it: how many rifle rounds, and does the wreck go off and clear
        int rounds = 0; const int k0 = S.kills; if (EN.empty()) { spawnRare(t); for (int i = 0; i < 240; i++) tick(true, false); } while (!EN.empty() && rounds < 40) { rounds++; killEnemy(EN[0], V(0, 0, 1), false, 0, 1); tick(true, false); } const int wr = (int)WRECKS.size(); for (int i = 0; i < 120 * 9; i++) tick(false, false);
        LOG("rare %-13s x%d: up %2.0fs, %2d thrown, %2d hits for %3.0f, nearest %4.1f m | %d rounds, %d kills, wreck %d then %d | bad %d %s", rareName(t), n0, up, shot, hits, dmg, nearest, rounds, S.kills - k0, wr, (int)WRECKS.size(), bad, where); }
    for (int k = 0; k <= EV_COUNT; k++) for (int s = 0; s < 3; s++) {   // (the last one: the avalanche again, standing still)
        begin(s); const int kind = k == EV_COUNT ? EV_AVAL : k; for (int i = 0; i < 3; i++) spawnEnemy(E_SKIER); tick(false, false); dmg = 0; hits = 0; startEvent(kind); float t = 0, near_ = 1e9f; const long long s0 = S.total; for (; t < 100 && HV.kind >= 0; t += dt) { tick(false, k == EV_COUNT && t > 3); if (kind == EV_AVAL) near_ = tmin(near_, P.pos.z - HV.z); }
        LOG("event %-13s%s: %3.0fs, %2d hits for %3.0f, nearest %.0f, %lld points, %d enemies left, storm %.2f, %d down, at war %d | bad %d %s", EV_NAME[kind], k == EV_COUNT ? " (stopped)" : "", t, hits, dmg, near_, S.total - s0, (int)EN.size(), g_storm, (int)g_felled.size(), (int)g_atWar, bad, where); }
    begin(4); g_spawnT = 2; g_rareT = 42; g_evT = 95; int kinds = 0, rares = 0, evs = 0, most = 0; dmg = 0; hits = 0; for (int i = 0; i < 120 * 480; i++) { const int r0 = g_rareN, e0 = g_evN; tick(true, false); rares += g_rareN - r0; evs += g_evN - e0; most = tmax(most, (int)EN.size()); for (auto& e : EN) kinds |= 1 << e.type; }
    LOG("rare all on, 8 min: %d rares, %d events, most enemies at once %d, kinds %x, %d hits for %.0f, bad %d %s", rares, evs, most, kinds, hits, dmg, bad, where);
}

static void controlReport() {   // the wheel and W / S: do n notches make the flip they should, and does the speed control ever give more than its 15%?
    const float dt = 1.0f / 120; g_diff = 1; g_state = ST_PLAY; g_mtn = 0; for (int& g : g_gear) g = 0;
    auto up = [&](float h) { startRun(true); g_seed = 1001; clearCaches(); P.pos = V(pathX(12000), 0, 12000); P.pos.y = groundH(P.pos.x, P.pos.z) + h; P.heading = 0; P.vel = V(0, 0, 20); P.ground = false; P.airT = 0.2f; };
    for (int n : { 1, -1, 3, 5, 6, -6, 7, 12, -12, 30 }) for (int gap : { 3, 12 }) { up(400); float peak = 0; int sent = 0; const int N = abs(n); for (int i = 0; i < 120 * 4; i++) { Input in = {}; in.charge = true; if (i % gap == 0 && sent < N) { in.notch = n > 0 ? 1.0f : -1.0f; sent++; } updatePlayer(dt, in); if (fabsf(P.flip) > fabsf(peak)) peak = P.flip; }
        LOG("wheel %3d notches, one every %3.0f ms: went round %.2f, ends at %.2f turns, %.0f degrees off upright", n, gap * dt * 1000, peak / (2 * PI), P.flip / (2 * PI), wrapAngle(P.flip) * 180 / PI); }
    // left / right sensitivity: how far half a second of D turns you on the snow, and moves you in the air
    for (float sens : { 0.2f, 1.0f, 1.8f }) { g_turnSens = sens; up(0); P.ground = true; const float h0 = P.heading; for (int i = 0; i < 60; i++) { Input in = {}; in.charge = true; in.steer = 1; updatePlayer(dt, in); } const float turned = wrapAngle(P.heading - h0);
        up(400); for (int i = 0; i < 60; i++) { Input in = {}; in.charge = true; in.airIn = 1; updatePlayer(dt, in); } LOG("turn sensitivity %.0f%%: %.0f degrees on the snow, %.1f m/s sideways in the air", sens * 100, turned * 180 / PI, P.vel.x); } g_turnSens = 1;
    // the same air with W, S or nothing held; tapping W must not add up
    for (int m = 0; m < 4; m++) { up(400); float worst = 0; for (int i = 0; i < 120 * 3; i++) { Input in = {}; in.charge = true; in.push = m == 1 ? 1.0f : m == 2 ? -1.0f : m == 3 ? ((i / 30) & 1 ? 0.0f : 1.0f) : 0.0f; updatePlayer(dt, in); worst = tmax(worst, fabsf(P.push)); } LOG("push in the air, %s: %.1f m/s along after 3 s, factor never over %.3f", m == 0 ? "nothing" : m == 1 ? "W" : m == 2 ? "S" : "W tapped", len(flatv(P.vel)), worst); }
    // and a whole ride with W held, W tapped with the brake, or nothing (same runs, same steering)
    for (int m = 0; m < 3; m++) { double v = 0, t = 0; float top = 0; int cr = 0; for (int s = 0; s < 6; s++) { startRun(true); g_seed = 1001 + s * 7717; clearCaches(); P.pos = V(pathX(12000), 0, 12000); P.pos.y = groundH(P.pos.x, P.pos.z); P.heading = atan2f(pathX(12010) - pathX(12000), 10); P.vel = V(sinf(P.heading), 0, cosf(P.heading)) * 20.0f; bool was = false;
            for (int i = 0; i < 120 * 60; i++) { Input in = autopilot(dt, false, Cam()); const int c = i % 120; if (m == 1) in.push = 1; if (m == 2) { in.push = c < 90 ? 1.0f : 0.0f; if (c >= 118) in.brake = P.ground; } updatePlayer(dt, in); P.hp = MAXHP; EN.clear(); POPS.clear(); if (P.crashT > 0 && !was) cr++; was = P.crashT > 0; if (!was) { v += len(P.vel) * dt; t += dt; } top = tmax(top, len(P.vel)); } }
        LOG("push on a ride, %s: avg %.1f km/h, top %.0f, %d crashes in 6 min", m == 0 ? "nothing" : m == 1 ? "W held" : "W and brake taps", v / t * 3.6, top * 3.6f, cr); }
}
// can you get over a train? Real crossings on every mountain that has them, at four speeds, just skiing off the ramp and jumping off
// it: how high you are over the track (a flat car is 1.5 m, the engine 4.1) and whether you come down on your feet
static void trainReport() {
    const float dt = 1.0f / 120; g_diff = 1; g_state = ST_PLAY; for (int& g : g_gear) g = 0;
    for (g_mtn = 0; g_mtn < NMTN; g_mtn++) { if (MT.hz[H_RAIL] <= 0) continue;
        for (int sp = 0; sp < 4; sp++) for (int jump = 0; jump < 2; jump++) { const float v0 = 14.0f + 8 * sp; int n = 0, over15 = 0, over41 = 0, crash_ = 0, missed = 0; float lo = 99, hi = -99, sum = 0, top = -99, at = 0, vsum = 0;
            for (int sd = 0; sd < 3; sd++) { startRun(false); g_seed = 9001 + sd * 7717; clearCaches(); g_spawnT = g_rareT = g_evT = g_nextBossT = g_rivalT = 1e9f; int done = 0;
                for (int k = 2; k < 200 && done < 8; k++) { const Site s = siteOf(k); if (s.kind != H_RAIL) continue; done++; n++; TRN.k = -1; const float z = s.z - 45;
                    P.pos = V(pathX(z), 0, z); P.pos.y = groundH(P.pos.x, z); P.heading = atan2f(pathX(z + 10) - pathX(z), 10); P.vel = V(sinf(P.heading), 0, cosf(P.heading)) * v0; P.ground = true; P.dead = false; P.crashT = P.flip = P.flipV = P.roll = 0; P.grind = P.stomp = P.rocketJ = false; P.hp = MAXHP; P.jumpBuf = 0; float low = 99; bool fell = false, went = false;
                    for (int i = 0; i < 120 * 7 && P.pos.z < s.z + 70; i++) { P.hp = MAXHP; Input in = autopilot(dt, false, Cam()); in.jump = in.brake = false; in.flipIn = 0; in.grab = false; const float lip = s.z - RAMPZ - P.pos.z; if (jump && !went && P.ground && lip > 0 && lip < P.vel.z * 0.06f) in.jump = went = true; const bool before = P.pos.z < s.z; updatePlayer(dt, in); POPS.clear();
                        if (before && P.pos.z >= s.z) vsum += len(P.vel); if (fabsf(P.pos.z - s.z) < TRAINHW + 0.4f) low = tmin(low, P.pos.y - s.ya); if (P.pos.z > s.z - RAMPZ && P.pos.z < s.z + 60) top = tmax(top, P.pos.y - groundH(P.pos.x, P.pos.z)); if (P.crashT > 0) fell = true; }
                    if (low > 90) { missed++; continue; } lo = tmin(lo, low); hi = tmax(hi, low); sum += low; over15 += low > 0.6f; over41 += low > 3.2f; crash_ += fell; (void)at; } }
            const int m = tmax(1, n - missed); LOG("train %-14s from %2.0f m/s (%3.0f km/h at the track) %s: %.1f m over it (%.1f to %.1f), clears a flat car %d of %d, the engine %d, most air %.1f m, %d falls, never got there %d", MT.name, v0, vsum / m * 3.6f, jump ? "jumping" : "skiing ", sum / m, lo, hi, over15, n, over41, top, crash_, missed); } }
    g_mtn = 0;
}

// --feel --haz: every mountain ridden by the autopilot with its bridges, lakes, trains and rivals all running; then what a shot does to you
static void hazReport() {
    trainReport();
    const float dt = 1.0f / 120; g_diff = 1; g_state = ST_PLAY; for (int& g : g_gear) g = 0;
    for (g_mtn = 0; g_mtn < NMTN; g_mtn++) {
        int n[H_COUNT] = {}, cv = 0, wr = 0, ih = 0, ifl = 0, cc = 0, out = 0; float ct = 0, cs = 0; float t = 0, air = 0, ice = 0, slow = 0, vmax = 0, dmg = 0, km = 0, drop = 0; int crash_ = 0, bad = 0, gf = 0, inf = 0, th = 0, gj = 0, br = 0, tp = 0, riv = 0, stuck = 0; double v = 0; g_rivTricks = g_rivBails = g_rivDeaths = 0; std::unordered_map<std::string, int> why; float worst = 0;
        for (int s = 0; s < 2; s++) {
            startRun(false); g_seed = 9001 + s * 7717; clearCaches(); g_spawnT = g_rareT = g_evT = g_nextBossT = 1e9f; for (int k = 0; k < 100; k++) n[siteOf(k).kind]++; bool was = false; float still = 0; const float y0 = P.pos.y;
            for (int k = 0; k < 400; k++) for (float z = k * SSEG; z < (k + 1) * SSEG; z += 50) worst = tmax(worst, fabsf(landH(pathX(z - 0.01f), z - 0.01f) - landH(pathX(z + 0.01f), z + 0.01f)));   // (no step where one slot meets the next)
            for (int i = 0; i < 120 * 240; i++) {
                P.hp = MAXHP; Input in = autopilot(dt, false, Cam()); updatePlayer(dt, in); animPlayer(dt, in); updateEnemies(dt); updateEvents(dt); updateHazards(dt); updateFelled(dt); updateFx(dt); POPS.clear(); g_playT += dt; dmg += MAXHP - P.hp;
                const float sp = len(P.vel); t += dt; v += sp * dt; vmax = tmax(vmax, sp); if (!P.ground) air += dt; if (iceAt(P.pos.x, P.pos.z)) ice += dt; if (sp < 12) slow += dt; still = sp < 3 ? still + dt : 0; if (still > 5) { stuck++; still = -20; LOG("haz stuck: %s z %.0f x %.1f (path %.1f) kind %d", MT.name, P.pos.z, P.pos.x, pathX(P.pos.z), siteAt(P.pos.z).kind);
                    { const Site& q = siteAt(P.pos.z); auto G = [&](float x, float z) { return groundH(P.pos.x + x, P.pos.z + z) - P.pos.y; }; float td = 99, rd = 99; forTrees(P.pos.x, P.pos.z, 8, [&](const Tree& tr) { td = tmin(td, hypotf(tr.x - P.pos.x, tr.z - P.pos.z)); }); forRocks(P.pos.x, P.pos.z, 10, [&](const Rock& r) { rd = tmin(rd, hypotf(r.x - P.pos.x, r.z - P.pos.z) - r.s); });
                      LOG("    site z %+.0f x %+.0f hw %.0f, heading %.0f deg, ground +z %.1f %.1f %.1f, -z %.1f, to the path %.1f %.1f, brake %d, tree %.1f rock %.1f, train x %.0f", q.z - P.pos.z, q.x - P.pos.x, q.hw, P.heading * 57.3f, G(0, 2), G(0, 6), G(0, 14), G(0, -5), G(-4, 0), G(-12, 0), in.brake, td, rd, TRN.k >= 0 ? TRN.x : -999.0f); } }
                if (const Site* s = caveIn(P.pos.z)) { ct += dt; cs += sp * dt; const float u = P.pos.x - pathX(P.pos.z); if (fabsf(u) > caveW(*s, P.pos.z) || caveSolid(P.pos + V(0, 1.6f, 0))) out++; if (P.crashT > 0 && !was) cc++; }
                if (P.crashT > 0 && !was) { crash_++; why[g_crashWhy]++; } was = P.crashT > 0; if (!(len(P.pos) < 1e7f)) bad++; for (auto& e : EN) if (!(len(e.pos) < 1e7f)) bad++; }
            km += P.pos.z / 1000; drop += y0 - P.pos.y; gf += g_gorgeFalls; inf += g_iceFalls; th += g_trainHits; gj += g_gorgeJumps; br += g_bridges; tp += g_trainPast; riv += g_rivalN; cv += g_caves; wr += g_wallRides; ih += g_icHits; ifl += g_icFell; }
        LOG("caves %-14s %d per 30 km | went through %d at %.0f km/h, %d crashes in them, %d icicles on you, %d on others, %d wall rides, %d ticks inside the ice", MT.name, n[H_CAVE] / 2, cv, cs / tmax(0.1f, ct) * 3.6f, cc, ifl, ih, wr, out);
        LOG("haz %-14s %.1f km, avg %3.0f max %3.0f km/h, drop %.0f m/km, slow %.0f%%, air %.0f%%, ice %.0f s | per 30 km: %d gorges %d lakes %d railways", MT.name, km, v / t * 3.6, vmax * 3.6f, drop / km, 100 * slow / t, 100 * air / t, ice, n[1] / 2, n[2] / 2, n[3] / 2);
        LOG("    %d crashes, %.0f damage | bridges %d, gorge jumps %d, falls %d | through the ice %d | trains passed %d, hit by %d | rivals %d: %d tricks, %d wipeouts, %d killed | stuck %d, bad %d, worst step %.3f", crash_, dmg, br, gj, gf, inf, tp, th, riv, g_rivTricks, g_rivBails, g_rivDeaths, stuck, bad, worst);
        for (auto& w : why) LOG("    crash %s x%d", w.first.c_str(), w.second);
    }
    // caves: icicles shot down onto somebody standing under them, a rocket into the roof, and riding out an avalanche inside
    g_mtn = 0; { int shot = 0, tried = 0, kills = 0, down = 0, safe = 0, runs = 0; float hurt = 0;
        auto at = [&](float z) { P.pos = V(pathX(z), 0, z); P.pos.y = groundH(P.pos.x, z); P.ground = true; P.heading = atan2f(pathX(z + 10) - pathX(z), 10); };
        for (int sd = 0; sd < 4; sd++) { startRun(false); g_state = ST_PLAY; g_seed = 9001 + sd * 7717; clearCaches(); g_spawnT = g_rareT = g_evT = g_nextBossT = g_rivalT = 1e9f; const Site& s = siteOf(4); if (s.kind != H_CAVE) { LOG("cave test: slot 4 has none, seed %u", g_seed); continue; }
            for (int i = 6; i < NICICLE; i += 3) { Hang h; if (!hangAt(s, i, h)) continue; at(h.top.z - 14); P.vel = V(0, 0, 0); EN.clear(); spawnEnemy(E_SKIER); const vec3 spot = V(h.top.x, groundH(h.top.x, h.top.z), h.top.z), eye = P.pos + V(0, 1.6f, 0), to = h.top - V(0, h.len * 0.35f, 0) - eye; tried++; const size_t n0 = ICICLES.size(); if (caveShot(eye, norm(to), 200) && ICICLES.size() > n0) shot++;
                bool dead = false; for (int k = 0; k < 360 && !dead; k++) { if (EN.empty()) { dead = true; break; } EN[0].pos = spot; EN[0].vel = V(0, 0, 0); P.vel = V(0, 0, 0); P.hp = MAXHP; caveStep(dt); dead = EN.empty() || !EN[0].alive; } if (dead) kills++; ICICLES.clear(); }
            resetCave(); { Hang h; hangAt(s, 16, h); caveBoom(h.top, 14); down += (int)ICICLES.size(); }
            startRun(false); g_state = ST_PLAY; g_seed = 9001 + sd * 7717; clearCaches(); g_spawnT = g_rareT = g_evT = g_nextBossT = g_rivalT = 1e9f; at(s.z - CAVEF - 60); P.vel = V(sinf(P.heading), 0, cosf(P.heading)) * 25.0f; startEvent(EV_AVAL); runs++; bool over = false;
            for (int k = 0; k < 120 * 40 && !over; k++) { P.hp = MAXHP; Input in = autopilot(dt, false, Cam()); if (caveIn(P.pos.z) && P.pos.z > s.z - 30) { in.brake = true; P.vel = P.vel * 0.97f; } updatePlayer(dt, in); updateEvents(dt); hurt += MAXHP - P.hp; if (HV.kind < 0) { over = true; if (caveIn(P.pos.z)) safe++; } } }
        LOG("cave test: %d of %d icicles shot down, %d hit who was under them, a rocket shook down %.1f, avalanche sat out %d of %d times (%.0f damage)", shot, tried, kills, down / 4.0f, safe, runs, hurt); }
    // lava caves, one after another, with a few skiers along: how often it gets you, how often you clear it, and that there's a way through for somebody who never jumps
    for (int m = 0; m < 6; m += 5) { g_mtn = m; int met = 0, slots = 0, caves = 0, hit = 0, jump = 0, cr = 0, stuck = 0, bad = 0, foes = 0, burnt = 0, gaps = 0, streams = 0; float tight = 99;
        for (int sd = 0; sd < 3; sd++) { startRun(false); g_state = ST_PLAY; g_seed = 9001 + sd * 7717; clearCaches(); for (int k = 0; k < 400; k++) { const Site& s = siteOf(k); slots += s.kind == H_CAVE; if (!s.lava) continue; caves++; if (met >= 12) continue; met++;
            const CaveLava& c = caveLava(s); for (int i = 1; i < c.n; i++) { streams++; const LavaRun& r = c.r[i]; const float ez = r.z[r.n - 1], u = fabsf(-c.sg * (caveW(s, ez) - 2.5f) - (r.x[r.n - 1] - pathX(ez))) - r.w; tight = tmin(tight, u); if (u > 3.5f) gaps++; }
            const u32 seed = g_seed; const int kk = k; startRun(false); g_state = ST_PLAY; g_seed = seed; clearCaches(); g_spawnT = g_rareT = g_evT = g_nextBossT = g_rivalT = 1e9f; const Site s2 = siteOf(kk); const float z = s2.z - (HOLLOW ? 150 : 140); P.pos = V(pathX(z), 0, z); P.pos.y = groundH(P.pos.x, z); P.lastZ = z; P.heading = atan2f(pathX(z + 10) - pathX(z), 10); P.vel = V(sinf(P.heading), 0, cosf(P.heading)) * 26.0f; for (int i = 0; i < 4; i++) { spawnEnemy(E_SKIER); Enemy& e = EN.back(); const float ez = z + 8 + i * 6; e.pos = V(pathX(ez) + (i & 1 ? 3.0f : -3.0f), 0, ez); e.pos.y = groundH(e.pos.x, ez); e.vel = P.vel; e.air = false; foes++; }
            bool was = false; int i = 0; const size_t n0 = EN.size(); for (; i < 120 * 40 && P.pos.z < s2.z + 150; i++) { P.hp = MAXHP; Input in = autopilot(dt, false, Cam()); updatePlayer(dt, in); animPlayer(dt, in); updateEnemies(dt); updateHazards(dt); updateFx(dt); POPS.clear(); g_playT += dt; if (P.crashT > 0 && !was) cr++; was = P.crashT > 0; if (!(len(P.pos) < 1e7f)) bad++; } if (i >= 120 * 40) stuck++; burnt += (int)n0 - (int)EN.size(); hit += g_lavaHits; jump += g_lavaJumps; startRun(false); g_state = ST_PLAY; g_seed = seed; clearCaches(); } }
        LOG("lava caves %-14s %d of %d caves | rode %d: burnt %d times, %d lava jumps, %d crashes, stuck %d, bad %d | %d of %d skiers lost | streams with a way round %d of %d, tightest %.1f m", MT.name, caves, slots, met, hit, jump, cr, stuck, bad, burnt, foes, gaps, streams, tight); }
    // the hollow glacier with everybody down there: a fight on, bosses, rare ones, quakes and rivals
    g_mtn = 5; { int kills = 0, seen = 0, out = 0, bad = 0, boss = 0, heli = 0, quakes = 0, air = 0, high = 0, hits = 0, ice_ = 0, stuck = 0, crashes = 0, last = 0, tiers[4] = {}; float dmg = 0, km = 0, still = 0; const char* where = "";
        for (int sd = 0; sd < 3; sd++) { startRun(false); g_state = ST_PLAY; g_seed = 9001 + sd * 7717; clearCaches(); g_playT = 600; g_evT = 20; g_rareT = 15; g_nextBossT = 640; g_spawnT = 1; last = 0; float kt = 1; bool wasQ = false, wasB = false, wasC = false; still = 0; for (int k = 1; k < 100; k++) tiers[siteOf(k).ch]++;
            for (int i = 0; i < 120 * 150; i++) { P.hp = MAXHP; g_atWar = true; g_warT = 0; g_playT += dt; Input in = autopilot(dt, false, Cam()); updatePlayer(dt, in); animPlayer(dt, in); updateEnemies(dt); updateBalls(dt); updateRockets(dt); updateEvents(dt); updateHazards(dt); updateFx(dt); POPS.clear(); if (P.hp < MAXHP - 0.01f) { hits++; dmg += MAXHP - P.hp; }
                const bool q = HV.kind >= 0, cr = P.crashT > 0; if (q && !wasQ) { quakes++; if (HV.kind != EV_QUAKE) where = "wrong event"; } wasQ = q; if (cr && !wasC) crashes++; wasC = cr; bool b = false; still = len(P.vel) < 3 ? still + dt : 0; if (still > 5) { stuck++; still = -20; LOG("hollow stuck: z %.0f u %.1f %s", P.pos.z, P.pos.x - pathX(P.pos.z), CH_NAMES[siteAt(P.pos.z).ch]); }
                if (!(len(P.pos) < 1e7f)) bad++; if (caveIn(P.pos.z) && caveSolid(P.pos + V(0, 1.6f, 0))) out++;
                for (auto& e : EN) { if (!(len(e.pos) < 1e7f)) bad++; if (e.id >= last) { last = e.id + 1; seen++; if (e.air) air++; } b |= isBoss(e.type); heli += e.type == E_HELI; if (const Site* s = caveIn(e.pos.z)) { const float u = fabsf(e.pos.x - pathX(e.pos.z)); if (u > caveW(*s, e.pos.z) + 0.5f) ice_++; if (e.pos.y > caveY(e.pos.z) + caveH(*s, e.pos.z)) { if (high++ % 200 == 0) LOG("    above the roof: type %d, %.0f m ahead, %.0f m up, state %d", e.type, e.pos.z - P.pos.z, e.pos.y - caveY(e.pos.z), e.st); } } }
                if (b && !wasB) boss++; wasB = b; kt -= dt; if (kt <= 0 && !EN.empty()) { kt = 1.1f; Enemy& e = EN[rand() % EN.size()]; if (isBoss(e.type)) e.hp -= 12; if (killEnemy(e, V(0, 0.3f, 1), false, 0, 1)) kills++; } } km += P.pos.z / 1000; }
        LOG("hollow fight: %.1f km, %d turned up (%d through the roof), %d killed, %d bosses, %d quakes, %d helicopters | %d hits %.0f damage, %d crashes, stuck %d | in the ice: you %d, them %d, above the roof %d | bad %d %s", km, seen, air, kills, boss, quakes, heli, hits, dmg, crashes, stuck, out, ice_, high, bad, where); LOG("hollow chambers in 90 km: hall %d river %d pipe %d cathedral %d", tiers[0], tiers[1], tiers[2], tiers[3]); }
    g_mtn = 0; static const char* DN[4] = { "ahead", "behind", "right", "down" }; static const char* WN[3] = { "rifle", "minigun 1 s", "RPG" };
    for (int up = 0; up < 2; up++) for (int w = 0; w < 3; w++) for (int d = 0; d < 4; d++) {
        vec3 end[2], vel[2]; float hop = 0; for (int k = 0; k < 2; k++) { startRun(true); g_seed = 77; clearCaches(); const float z = 60; P.pos = V(pathX(z), 0, z); P.pos.y = groundH(P.pos.x, z) + (up ? 4 : 0); P.ground = !up; P.heading = atan2f(pathX(z + 10) - pathX(z), 10); P.vel = V(sinf(P.heading), 0, cosf(P.heading)) * 25.0f; const vec3 f = V(sinf(P.heading), 0, cosf(P.heading)), r = V(f.z, 0, -f.x), dir = d == 0 ? f : d == 1 ? f * -1.0f : d == 2 ? r : norm(f * 0.3f - V(0, 1, 0)); hop = 0;
            for (int i = 0; i < 120; i++) { if (k) { if (w == 0 && i == 0) airKick(dir, 2.5f); if (w == 1 && i % 4 == 0) airKick(dir, 0.32f); if (w == 2 && i == 0) airKick(dir, 9); } updatePlayer(dt, Input()); hop = tmax(hop, P.pos.y - groundH(P.pos.x, P.pos.z)); } end[k] = P.pos; vel[k] = P.vel; }
        LOG("recoil %s %-11s fired %-6s: speed %+5.1f m/s, moved %.1f m, up %.1f m", up ? "air " : "snow", WN[w], DN[d], len(vel[1]) - len(vel[0]), len(end[1] - end[0]), hop); }
    for (int s = 0; s < 6; s++) { int c; gearList(s, c); for (int i = 0; i < c; i++) { for (int& g : g_gear) g = 0; setGear(s, i); startRun(false); g_seed = 9001; clearCaches(); g_spawnT = g_rareT = g_evT = g_nextBossT = g_rivalT = 1e9f; float v = 0; int cr = 0; bool was = false; for (int k = 0; k < 120 * 60; k++) { P.hp = MAXHP; Input in = autopilot(dt, false, Cam()); updatePlayer(dt, in); updateFelled(dt); updateFx(dt); v += len(P.vel); if (P.crashT > 0 && !was) cr++; was = P.crashT > 0; } if (s < 5) LOG("gear %-9s %-16s avg %3.0f km/h, %d crashes, mags %d %d %d", GSLOT[s], gearOf(s).name, v / (120 * 60) * 3.6f, cr, WD[0].mag, WD[1].mag, WD[2].mag); } }
}

// --feel --war: half an hour of fighting per go, no window. Three made-up players of different skill ski with a fight always on, shoot one
// of them every so often and get out of the way of some of what's thrown. How many are round you, how much they hurt, when you'd have died
static void warReport() {
    const float dt = 1.0f / 60; const int MINS = 24, NB = MINS / 3; struct Who { const char* n; float every, dodge; }; static const Who WHO[3] = { { "new", 3.2f, 0.35f }, { "good", 1.6f, 0.65f }, { "great", 0.9f, 0.85f } };
    for (g_diff = 0; g_diff < 3; g_diff++) for (int w = 0; w < 3; w++) {
        if ((g_diff == 0 && w) || (g_diff == 2 && !w)) continue;
        struct B { double t, near_, alone, dmg, tb, nb; } b[NB] = {}; float died[2] = { 999, 999 }; int kills = 0, most = 0, deaths = 0;
        for (int sd = 0; sd < 2; sd++) { startRun(false); g_state = ST_PLAY; g_god = false; g_seed = 7001 + sd * 7717; g_rng = 991 + sd * 77; clearCaches(); float kt = 3;
            for (int i = 0; i < MINS * 60 * 60; i++) {
                g_atWar = true; g_warT = 0; g_playT += dt; const float hp0 = P.hp; B& q = b[tmin(NB - 1, (int)(g_playT / 180))];
                Input in = autopilot(dt, false, Cam()); updatePlayer(dt, in); animPlayer(dt, in); updateEnemies(dt); updateBalls(dt); updateRockets(dt); updateEvents(dt); updateHazards(dt); updateFelled(dt); PARTS.clear(); GIBS.clear(); POPS.clear(); SPLATS.clear();
                if (P.hp < hp0 - 0.5f) { if (rnd() < WHO[w].dodge) { P.hp = hp0; if (P.dead) { P.dead = false; P.crashT = 0; } } else q.dmg += hp0 - P.hp; }
                if (P.dead) { died[sd] = tmin(died[sd], g_playT / 60); deaths++; P.dead = false; P.crashT = 0; P.deadT = 0; P.hp = MAXHP; }
                int n = 0; bool boss = false; Enemy* at = 0; float bd = 90; for (auto& e : EN) { if (!e.alive || e.type == E_RIVAL) continue; const float d = len(e.pos - P.pos); boss |= isBoss(e.type); if (d < 90) { if (!isRare(e.type) && !isBoss(e.type)) n++; const float k = isBoss(e.type) && (S.kills & 1) ? 3 : d; if (k < bd && d > 3) { bd = k; at = &e; } } }
                most = tmax(most, (int)EN.size()); if (boss) { q.tb += dt; q.nb += n * dt; } else { q.t += dt; q.near_ += n * dt; if (n <= 1) q.alone += dt; }
                kt -= dt; if (kt <= 0 && at) { kt = WHO[w].every * rnd(0.6f, 1.4f); if (isFoe(at->type)) at->part = aimPart(*at); if (killEnemy(*at, V(0, 0.2f, 1), rnd() < 0.3f, 0, 1)) kills++; }
                if (g_perkPending) { g_perkPending = false; if (rollPerks()) takePerk(g_perkOffer[0]); } } }
        LOG("war %-6s %-5s: dies at %4.1f and %4.1f min, %d times in all, %d kills, most at once %d", DF.name, WHO[w].n, died[0], died[1], deaths, kills, most);
        std::string l1 = "    near you, no boss:", l2 = "    one or none, %:   ", l3 = "    near you, boss:   ", l4 = "    damage a minute:  "; char s[24];
        for (auto& q : b) { snprintf(s, sizeof s, "%6.1f", q.near_ / tmax(0.1, q.t)); l1 += s; snprintf(s, sizeof s, "%6.0f", 100 * q.alone / tmax(0.1, q.t)); l2 += s; snprintf(s, sizeof s, "%6.1f", q.nb / tmax(0.1, q.tb)); l3 += s; snprintf(s, sizeof s, "%6.0f", q.dmg / tmax(0.1, q.t + q.tb) * 60); l4 += s; }
        LOG("%s", l1.c_str()); LOG("%s", l2.c_str()); LOG("%s", l3.c_str()); LOG("%s", l4.c_str()); }
    g_diff = 1;
}

// --feel: the ski pass without a game round it. What the levels cost, the goals going round twice, an old save coming in, a save read back
static void progressReport() {
    const int gear0[GSLOTS] = { g_gear[0], g_gear[1], g_gear[2], g_gear[3], g_gear[4], g_gear[5] }; g_unlockAll = false; int bad = 0; startRun(false); g_diff = 1;
    for (int sc : { 5000, 30000, 100000, 400000, 1000000 }) { int n[4] = {}; const int at[4] = { 2, 5, 10, TOPLVL }; for (int i = 0; i < 4; i++) n[i] = (int)ceil((double)xpAt(at[i]) / xpForScore(sc)); LOG("pass: a run of %7d pays %5d xp. runs to level 2: %d, 5: %d, 10: %d, %d: %d (no goals or medals)", sc, xpForScore(sc), n[0], n[1], n[2], TOPLVL, n[3]); }
    for (int i = 0; i < NUNLOCK; i++) { g_xp = xpAt(i + 2) - 1; if (isOpen(UNLOCKS[i].slot, UNLOCKS[i].item)) bad++; g_xp++; if (!isOpen(UNLOCKS[i].slot, UNLOCKS[i].item) || levelOf(g_xp) != i + 2) bad++; for (int j = 0; j < i; j++) if (UNLOCKS[j].slot == UNLOCKS[i].slot && UNLOCKS[j].item == UNLOCKS[i].item) bad++; }
    g_xp = 0; int runs = 0, seen[NGOAL] = {}, lap2 = 0; while (g_goalLap < 2 && runs < 200) { g_goalsOn = true; S.total = 20000; for (auto& g : g_goal) if (g.id >= 0) { g.done = true; seen[g.id]++; } finishProgress(0); runs++; if (g_goalLap && !lap2) lap2 = runs; for (int i = 0; i < 3; i++) for (int j = 0; j < i; j++) if (g_goal[i].id >= 0 && g_goal[i].id == g_goal[j].id) bad++; }
    int never = 0; for (int s : seen) never += !s; LOG("pass: all %d goals done in %d runs, twice in %d, %d never offered, level %d by then", NGOAL, lap2, runs, never, levelOf(g_xp)); if (never || runs >= 200) bad++;
    for (int i = 0; i < NGOAL; i++) { g_goalDone = 0; g_goalLap = 0; g_goal[0] = GoalSlot(); g_goal[0].id = i; g_goal[1].id = g_goal[2].id = -1; startRun(false); g_goalsOn = true; if (GOALS[i].kind <= G_SUM) { std::string k = GOALS[i].key; k = k.substr(0, k.find('|')); const int need = (int)goalNeed(i); for (int q = 0; q < need; q++) { if (g_goal[0].done) bad++; goalCount((k + "!").c_str()); goalStep(); } } else { S.kills = S.heads = S.bestStreak = g_gatesHit = (int)tmin(1000000ll, goalNeed(i)); S.bestCombo = S.total = goalNeed(i); g_grindM = (float)goalNeed(i); P.pos.z = P.startZ + goalNeed(i) * 1000.0f + 1; g_runSpeedMax = goalNeed(i) / 3.6f + 0.1f; goalStep(); } if (!g_goal[0].done) { bad++; LOG("pass: goal %d can't be reached", i); } }
    for (int lap = 0; lap < 4; lap++) for (int i = 0; i < NGOAL; i++) { g_goalLap = lap; char t[64], q[24], p[56]; goalText(i, t, sizeof t); const long long need = goalNeed(i); fmtN(need, q, sizeof q); snprintf(p, sizeof p, "%s/%s", q, q); if (textW(t) + (need >= 10000 ? textW("100%") : need == 1 ? 0 : textW(p)) + 6 > 268) { bad++; LOG("pass: too long for its line: %s %s", t, p); } }   // (268: the narrowest place they're shown)
    // the guns: locked ones can't be picked up, aren't in a boss's cards or in the goals, and each opens at its own level
    { const long long x0 = g_xp; const GoalSlot gs[3] = { g_goal[0], g_goal[1], g_goal[2] }; const unsigned long long gd = g_goalDone; g_xp = 0; g_own = 0; g_goalDone = 0; startRun(false); for (int w = 1; w < W_COUNT; w++) { selectWeapon(w); if (P.weapon != W_RIFLE) bad++; } if (anyGun() || P.lastWeapon != W_RIFLE) bad++;
      for (int i = 0; i < 300; i++) { rollPerks(); for (int o : g_perkOffer) if (o == PK_BANG || o == PK_POCKETS) bad++; } int gun = 0; for (int i = 0; i < NGOAL; i++) gun += !goalOk(i) && GOALS[i].mtn < 0; if (gun != 4) bad++; for (int i = 0; i < 200; i++) { goalSwap(i % 3); if (!goalOk(g_goal[i % 3].id)) bad++; } g_goal[1].id = 10; g_goal[1].n = 5; goalsCheck(); if (!goalOk(g_goal[1].id)) bad++;
      std::string at; for (int w = 1; w < W_COUNT; w++) { const int l = unlockLvl(U_GUN, w); g_xp = xpAt(l); startRun(false); selectWeapon(w); if (P.weapon != w) bad++; at += std::string(" ") + WD[w].name + " " + std::to_string(l); } LOG("pass: guns open at%s, bad %d", at.c_str(), bad);
      // a pass from before that: level 9 by the old count keeps all it had open, at every xp there is
      int lost = 0; static const Unlock WAS[10] = { { 0, 2 }, { U_MTN, 2 }, { 1, 1 }, { U_MTN, 3 }, { 4, 2 }, { 3, 1 }, { U_MTN, 4 }, { U_PERK2, 0 }, { 2, 3 }, { U_MTN, 5 } }; for (int l = 1; l <= 30; l++) { g_own = 1u << 9; g_xp = 900ll * (l - 1) + 100ll * l * (l - 1); const int now = levelOf(g_xp); migrateOwn(); for (int i = 0; i < 10; i++) if ((i + 2 <= l || i == 9) && !isOpen(WAS[i].slot, WAS[i].item)) lost++; if (now < l) lost++; } if (lost) bad++; LOG("pass: moving the old passes over loses %d things", lost);
      g_xp = x0; g_own = 0; g_goalDone = gd; for (int i = 0; i < 3; i++) g_goal[i] = gs[i]; startRun(false); }
    // an old save with two records and some gear on, then the whole lot written out and read back
    long long keep[NMTN][3]; memcpy(keep, g_bestM, sizeof keep); memset(g_bestM, 0, sizeof g_bestM); g_bestM[0][1] = 1043218; g_bestM[0][2] = 859148; g_xp = 0; g_own = 0; const int old[GSLOTS] = { 3, 0, 1, 0, 6, 7 }; for (int i = 0; i < GSLOTS; i++) g_gear[i] = old[i]; migrateProgress();
    for (int i = 0; i < GSLOTS; i++) if (!wearing(i)) bad++; for (int m = 0; m < NMTN; m++) if (!mtnOpen(m)) bad++; LOG("pass: an old save with 1,043,218 and 859,148 comes in at level %d (%lld xp)", levelOf(g_xp), g_xp);
    const long long x = g_xp; const u32 o = g_own; g_goalDone = (1ull << 37) | 5; g_goalLap = 3; g_goal[1].id = 7; g_goal[1].n = 4; LF.kills = 12345; saveCfg("obj\\cfgtest.cfg"); g_xp = 1; g_own = 0; g_goalDone = 0; g_goalLap = 0; g_goal[1] = GoalSlot(); LF.kills = 0; loadCfg("obj\\cfgtest.cfg"); if (g_xp != x || g_own != o || g_goalDone != ((1ull << 37) | 5) || g_goalLap != 3 || g_goal[1].id != 7 || g_goal[1].n != 4 || LF.kills != 12345 || g_bestM[0][1] != 1043218) { bad++; LOG("pass: the save doesn't read back"); }
    memcpy(g_bestM, keep, sizeof keep); for (int i = 0; i < GSLOTS; i++) g_gear[i] = gear0[i]; LF = Life(); g_xp = 0; g_own = 0; g_goalDone = 0; g_goalLap = 0; for (int i = 0; i < 3; i++) { g_goal[i] = GoalSlot(); g_goal[i].id = i; } g_mtn = 0; g_daily = false; g_unlockAll = true; LOG("pass: bad %d", bad);
}

// ---------------------------------------------------------------- HUD
static u32 colA(vec3 c, float a) { return rgbaOf(c, a); }
static void drawArrow(float cx, float cy, float ang, float s, u32 col) {
    float c = cosf(ang), si = sinf(ang); uiTri(cx + c * s, cy + si * s, cx - c * s * 0.6f - si * s * 0.7f, cy - si * s * 0.6f + c * s * 0.7f, cx - c * s * 0.6f + si * s * 0.7f, cy - si * s * 0.6f - c * s * 0.7f, col);
}
#include "menu.h"
static void trickText(char* out, size_t n) {
    int flips = (int)floorf(fabsf(P.flip) / (2 * PI) + 0.5f); char b[64] = "";
    if (flips > 0) { static const char* M[5] = { "", "", "DOUBLE ", "TRIPLE ", "QUAD " }; strcat(b, M[tmin(flips, 4)]); strcat(b, P.flip > 0 ? "BACKFLIP" : "FRONTFLIP"); }
    if (P.grabT > 0.25f) { strcat(b, b[0] ? " + " : ""); strcat(b, "MUTE GRAB"); }
    snprintf(out, n, "%s", b);
}
// who has which part of the screen, so nothing that follows somebody around is ever written over something else
struct UiBox { float x, y, w, h; }; static UiBox g_box[64]; static int g_nbox = 0;
static void uiKeep(float x, float y, float w, float h) { if (g_nbox < 64) { g_box[g_nbox].x = x; g_box[g_nbox].y = y; g_box[g_nbox].w = w; g_box[g_nbox++].h = h; } }
static const UiBox* uiHit(float x, float y, float w, float h) { for (int i = 0; i < g_nbox; i++) { const UiBox& b = g_box[i]; if (x < b.x + b.w && b.x < x + w && y < b.y + b.h && b.y < y + h) return &b; } return 0; }
// room for w x h centred on cx, at y or as near above or below it as there is any. False: there isn't, so don't
static bool uiPlace(float cx, float& y, float w, float h) {
    const float y0 = y; float up = y, dn = y; bool uo = false, dk = false;
    for (int k = 0; k < 6 && !uo; k++) { const UiBox* b = uiHit(cx - w / 2, up, w, h); if (!b) uo = true; else up = b->y - h - 1; } for (int k = 0; k < 6 && !dk; k++) { const UiBox* b = uiHit(cx - w / 2, dn, w, h); if (!b) dk = true; else dn = b->y + b->h + 1; }
    uo = uo && up > 0 && y0 - up < 60; dk = dk && dn + h < UIH && dn - y0 < 60; if (!uo && !dk) return false; y = uo && (!dk || y0 - up < dn - y0) ? up : dn; uiKeep(cx - w / 2, y, w, h); return true;
}
// the spot where everything is said (shout.h). It lands like a frame of a punch: a white burst with the word cut out of it in black, the same
// turned inside out, then the word, shaking itself still
static const float SAYY = 123; static const int SAYW = 604;
struct Say { int sc, ssc; std::string a, b, sub; float w, h; };
static Say sayPlan(const Shout& s) {
    Say p; p.a = s.s; p.sc = s.kind >= SH_HIT ? 3 : 2; while (p.sc > 2 && textW(s.s, p.sc) > SAYW) p.sc--;
    if (textW(s.s, p.sc) > SAYW) { size_t at = p.a.size() / 2; while (at < p.a.size() && p.a[at] != ' ') at++; if (at < p.a.size()) { p.b = p.a.substr(at + 1); p.a = p.a.substr(0, at); } else p.sc = 1; }   // two lines, broken in the middle
    char t[128]; if (s.pts) { if (s.n > 1) snprintf(t, sizeof t, "+%lld  x%d", s.pts, s.n); else snprintf(t, sizeof t, "+%lld", s.pts); p.sub = t; } if (s.sub[0]) { if (!p.sub.empty()) p.sub += "  "; p.sub += s.sub; }
    p.ssc = textW(p.sub.c_str(), 2) <= SAYW ? 2 : 1; p.w = tmax(tmax(textW(p.a.c_str(), p.sc), textW(p.b.c_str(), p.sc)), textW(p.sub.c_str(), p.ssc)); p.h = 12.0f * p.sc * (p.b.empty() ? 1 : 2) + (p.sub.empty() ? 0 : 12.0f * p.ssc + 1); return p;
}
static void sayBurst(float rx, float ry, u32 col, u32 seed) {
    const int n = 26; const float cx = UIW / 2.0f; auto at = [&](float a, float k, float& x, float& y) { x = clampf(cx + cosf(a) * rx * k, 2, UIW - 2); y = clampf(SAYY + sinf(a) * ry * k, 82, 170); };
    for (int i = 0; i < n; i++) { const float a0 = i * 2 * PI / n, a1 = (i + 1) * 2 * PI / n, k = 1.12f + 0.55f * ((hash2(i, (int)seed, 77u) & 255) / 255.0f); float x0, y0, x1, y1, x2, y2; at(a0, 0.94f, x0, y0); at(a1, 0.94f, x1, y1); at((a0 + a1) / 2, k, x2, y2); uiTri(cx, SAYY, x0, y0, x1, y1, col); uiTri(x0, y0, x2, y2, x1, y1, col); }
}
static void drawShout() {
    if (!g_shOn) return; const Shout& s = g_sh; const Say p = sayPlan(s); const float t = s.age, cx = UIW / 2.0f; const bool hard = s.kind >= SH_HIT; const float t0 = hard ? 0.045f : 0.0f, t1 = hard ? 0.11f : 0.055f;
    const bool hit = t < t1 && T_FLASH > 0.01f, white = t < t0; if (hit) sayBurst(p.w * 0.62f + 34, p.h * 0.62f + 14, white ? 0xffffffff : 0x08080cff, s.id * 2 + white);
    const float a = clampf((shoutMax(s) - t) / 0.2f, 0, 1), sh = t < 0.22f ? (0.22f - t) * (hard ? 26 : 12) : 0, dx = rnd(-sh, sh), dy = rnd(-sh, sh) * 0.6f; const int big = hit && hard && p.b.empty() && textW(p.a.c_str(), p.sc + 1) <= SAYW + 20 ? 1 : 0, sc = p.sc + big;
    const u32 col = hit ? (white ? 0x08080cff : 0xffffffff) : colA(s.col, a); float y = SAYY - p.h / 2 - big * 6 + dy;
    auto line = [&](const std::string& q, int k, u32 c) { if (!q.empty()) { uiText(floorf(cx - textW(q.c_str(), k) / 2 + dx), y, q.c_str(), c, k, !hit); y += 12.0f * k; } };
    line(p.a, sc, col); line(p.b, sc, col); if (!hit) { y += 1; line(p.sub, p.ssc, s.pts ? colA(C_GOLD, a) : colA(V(0.92f, 0.95f, 1.0f), a)); }
}
// brackets round a weak spot: pink on black, so they read on snow, on blood and against the sun
static void weakBracket(float x, float y, float s, u32 col) {
    for (int p = 0; p < 2; p++) for (int i = -1; i <= 1; i += 2) for (int j = -1; j <= 1; j += 2) { const float l = tmax(4.0f, s * 0.45f), g = p ? 0.0f : 1.0f, cx = floorf(x + i * s), cy = floorf(y + j * s); const u32 c = p ? col : 0x000000c0;
        uiRect((i < 0 ? cx : cx - l) - g, cy - 1 - g, l + 2 * g, 2 + 2 * g, c); uiRect(cx - 1 - g, (j < 0 ? cy : cy - l) - g, 2 + 2 * g, l + 2 * g, c); }
}
static void drawWeak(const WorldPC& pc, const Cam& cam, float realT) {
    if (P.dead) return; const u32 col = fmodf(realT, 0.22f) < 0.07f ? 0xffffffff : 0xff30a0ff; Weak w[MAXWEAK];
    float hx[24], hy[24]; int nh = 0;   // where there's a bracket already: a crowd far off gets one, not a scribble
    auto mark = [&](const Weak& k, bool say) { const float d = len(k.p - cam.eye); float x, y, x1, y1; if (d > 190 || d < 2 || !projectUI(pc, k.p, x, y) || x < 4 || x > UIW - 4 || y < 4 || y > UIH - 4 || !projectUI(pc, k.p + cam.r * k.r, x1, y1)) return;
        const float s = clampf(hypotf(x1 - x, y1 - y) * 1.45f, 7, 74) + 1.5f * sinf(realT * 11); for (int i = 0; i < nh; i++) if (fabsf(hx[i] - x) < s * 1.3f && fabsf(hy[i] - y) < s * 1.3f) return; if (nh < 24) { hx[nh] = x; hy[nh++] = y; } weakBracket(x, y, s, col); if (say && !uiHit(x - 24, y - s - 17, 48, 14)) { uiKeep(x - 24, y - s - 17, 48, 14); uiRect(x - 23, y - s - 17, 46, 14, 0x000000a0); uiTextC(x, y - s - 16, "SHOOT", col); } };
    for (auto& e : EN) { const int n = weakSpots(e, w), l = lessonOf(e); for (int i = 0; i < n; i++) mark(w[i], (i == 0 && l >= 0 && (g_lesRun >> l & 1)) || (e.type == F_TOWER && e.cur == 0 && (g_lesRun >> LS_GUNSLED & 1))); }
    for (auto& p : PROPS) if (weakSpot(p, w)) mark(w[0], (g_lesRun >> LS_SNOWMAN & 1) != 0);
}
// is there one in front of you that you haven't been told about?
static void lessonStep(const WorldPC& pc, float dt) {
    g_lesGap = tmax(0.0f, g_lesGap - dt); if (g_lesUp >= 0) { g_lesT += dt; if (g_lesT > LESSONLEN) { g_lesUp = -1; g_lesGap = 1; } if (g_lesT < 5) return; } if (g_lesGap > 0 || P.crashT > 0 || g_bannerT < 1.6f) return;
    for (auto& e : EN) { const int l = lessonOf(e); if (!e.alive || l < 0 || (g_lessons >> l & 1) || (!g_atWar && !isBoss(e.type))) continue; const vec3 at = e.type == F_FISHER ? mix(e.pos, P.pos, 0.5f) + V(0, 1, 0) : e.pos + V(0, 1.2f, 0); float x, y;
        if (len(e.pos - P.pos) > (isBoss(e.type) || e.type == F_LIFTER ? 130 : e.type == F_MOLE ? 45 : 95) || !projectUI(pc, at, x, y) || x < 40 || x > UIW - 40 || y < 0 || y > UIH) continue; lessonStart(l); return; }
}
static void drawLesson(float realT) {
    if (g_lesUp < 0) return; const Lesson& l = LESSONS[g_lesUp]; const float a = clampf(tmin(g_lesT * 8, (LESSONLEN - g_lesT) * 2), 0, 1), W = 346, H = 70, x = 144, y = 266 + (1 - clampf(g_lesT * 8, 0, 1)) * 12; g_uiAlpha = a;   // down over the gun, between your health and your speed: everything you'd want to shoot is above it
    uiRect(x, y, W, H, 0x0a0e18e0); uiRect(x, y, W, 2, 0xff30a0ff); uiRect(x, y + H - 2, W * (1 - g_lesT / LESSONLEN), 2, 0xff30a0ff); const bool mark = g_lesUp != LS_CHAMP && textW(l.name, 2) + 44 <= W; if (mark) { const float s = 8 + 1.2f * sinf(realT * 11); weakBracket(x + 21, y + 20, s, fmodf(realT, 0.22f) < 0.07f ? 0xffffffff : 0xff30a0ff); uiDisc(x + 21, y + 20, 3, 0xff30a0ff, 12); }
    uiText(x + (mark ? 38 : 10), y + 7, l.name, 0xff70c0ff, 2); if (wrapText(x + 10, y + 32, W - 18, l.how, 0xffffffff, 12) > y + H) LOG("lesson: too long for its card: %s, bad", l.name); g_uiAlpha = 1;
}
static void drawHUD(const WorldPC& pc, const Cam& cam, float realT) {
    // speed lines: streaks racing out from the centre once you're really moving (and on every boost)
    {
        float sl = tmin(1.0f, clampf((len(P.vel) - 24) / 22, 0, 1) + g_rush * 0.9f) * (1 - P.zoom) * (P.crashT > 0 ? 0.3f : 1.0f) * T_LINES;
        if (sl > 0.02f) for (int i = 0; i < 46; i++) {
            float ph = fmodf(realT * (2.2f + sl * 2.5f) + i * 0.618f, 1.0f); float cyc = floorf(realT * (2.2f + sl * 2.5f) + i * 0.618f);
            float ang = i * 2.39996f + cyc * 1.37f, ca = cosf(ang), sa = sinf(ang);
            float r0 = 150 + ph * 230, r1 = r0 + (25 + ph * 110) * sl, w = 0.5f + ph * 1.3f;
            float cx0 = UIW / 2.0f, cy0 = UIH / 2.0f, ex = 1.15f;
            float x0 = cx0 + ca * r0 * ex, y0 = cy0 + sa * r0 * 0.75f, x1 = cx0 + ca * r1 * ex, y1 = cy0 + sa * r1 * 0.75f;
            float a = sl * 0.45f * sinf(ph * PI); u32 col = colA(V(1, 1, 1), a);
            uiTri(x0 - sa * w, y0 + ca * w, x1 - sa * w, y1 + ca * w, x1 + sa * w, y1 - ca * w, col);
            uiTri(x0 - sa * w, y0 + ca * w, x1 + sa * w, y1 - ca * w, x0 + sa * w, y0 - ca * w, col);
        }
    }
    // snow on the lens
    for (auto& s : SPLATS) { float a = 1 - s.t / 1.6f; uiDisc(s.x, s.y, s.r * (1 + s.t * 0.15f), colA(V(0.97f, 0.98f, 1.0f), 0.85f * a), 14); uiDisc(s.x + s.r * 0.4f, s.y + s.r * 0.7f + s.t * 30, s.r * 0.35f, colA(V(0.93f, 0.95f, 1.0f), 0.7f * a), 10); }
    float cx = UIW / 2.0f, cy = UIH / 2.0f; const bool busy = g_perkOpen || g_tuneOpen, spot = !busy && !P.dead;
    { static float lt = 0; const float dt = clampf(realT - lt, 0, 0.1f); lt = realT; if (!busy) shoutStep(dt); }
    // what's written in a fixed place, before the names and marks that move about with people
    g_nbox = 0; if (busy) uiKeep(0, 0, UIW, UIH); uiKeep(0, 0, 250, 80); uiKeep(440, 0, 200, 82); uiKeep(150, 4, 340, 42); uiKeep(0, UIH - 70, UIW, 70); if (g_atWar) uiKeep(470, 196, 170, 70); if (g_lesUp >= 0) uiKeep(142, 250, 350, 90); if (P.charging) uiKeep(cx - 40, cy + 30, 80, 28);
    if (g_playT - g_perkAt < 5) uiKeep(0, 166, 210, 124); else if (g_goalsOn && g_playT < 5) uiKeep(0, 166, 290, 48);
    { const int st = (g_gunIce > 0) + (g_lampOut > 0 && g_dark > 0.4f) + (g_stolen >= 0) + (g_clings > 0); if (st) uiKeep(cx - 110, cy + 56, 220, st * 12.0f + 2); }
    for (auto& e : EN) if (e.alive && isBoss(e.type)) { uiKeep(190, 46, 260, 28); break; }
    if (!busy && g_shOn) { const Say p = sayPlan(g_sh); uiKeep(cx - p.w / 2 - 22, SAYY - p.h / 2 - 8, p.w + 44, p.h + 16); } else if (!busy && (!P.ground || P.grind || g_hintUp >= 0)) uiKeep(cx - 200, SAYY - 20, 400, 52);
    // markers on the skiers; arrows for the ones you can't see
    for (auto& e : EN) {
        if (!e.alive) continue; const bool foe = isFoe(e.type), lying = foe && ((e.st == 0 && (e.type == F_SNOWMAN || e.type == F_BEAR || e.type == F_CLIMBER || e.type == F_SNAKE || e.type == F_GOAT || e.type == F_FACE)) || e.type == F_MOOSE);
        if (lying || foeIs(e.type, FB_SMALL) || (e.type == F_TANDEM && e.st == 1) || (e.type == F_CLIMBER && e.st == 2)) continue;   // the ones lying in wait keep it to themselves, and a swarm doesn't need nine arrows
        float sc = enScale(e.type); if (e.type == F_LIFTOP) sc = 6; vec3 rel = e.pos + V(0, 2.2f * sc, 0) - cam.eye; float d = len(rel); if (d > (e.type == E_SNIPER || isBoss(e.type) ? 220 : 150)) continue;
        float x, y; bool on = projectUI(pc, e.pos + V(0, 2.25f * sc, 0), x, y) && x > 10 && x < UIW - 10 && y > 10 && y < UIH - 10;
        if (e.type == E_RIVAL) { if (on) { char t[48]; if (g_con.on && g_con.id == e.id) snprintf(t, sizeof t, "%s %lld", RIVALD[e.who].name, g_con.theirs); else snprintf(t, sizeof t, "%s", RIVALD[e.who].name); float ty = y - 12; if (uiPlace(x, ty, textW(t), 12)) uiTextC(x, ty, t, colA(C_RIVAL, clampf((150 - d) / 40, 0, 1))); } continue; }   // a name, not a target
        bool tell = e.windT > 0 || e.mode >= 1; vec3 mc = !g_atWar ? V(0.55f, 0.8f, 1.0f) : e.mode >= 1 ? V(1, 0.15f, 0.1f) : V(1, 0.25f, 0.2f);
        if (on) {
            float ty = y - 14; const char* m = e.mode == 1 ? (e.type == E_SNIPER ? "+" : "!!") : e.mode == 2 ? "!!" : e.windT > 0 ? "!" : 0;
            if (m) { if (uiPlace(x, ty, textW(m, 2), 24)) uiTextC(x, ty, m, e.mode == 1 ? (fmodf(realT, 0.16f) < 0.08f ? 0xff2020ff : 0xffffffff) : e.mode == 2 ? 0xff2020ff : 0xffd040ff, 2); }
            else if (d > 30) drawArrow(x, y, PI / 2, isBoss(e.type) ? 7 : 4, colA(mc, 0.75f));
        }
        else if (d < (isBoss(e.type) ? 160 : 90)) {
            float rx = dot(rel, cam.r), ry = dot(rel, cam.u); float ang = atan2f(-ry, rx); float pulse = tell ? 1.0f : 0.55f;
            drawArrow(cx + cosf(ang) * 150, cy + sinf(ang) * 120, ang, isBoss(e.type) ? 11 : 7, colA(tell ? (e.mode >= 1 ? V(1, 0.15f, 0.1f) : V(1, 0.8f, 0.2f)) : mc, pulse));
        }
    }
    drawWeak(pc, cam, realT);
    for (auto& b : BALLS) {   // incoming
        vec3 rel = b.p - cam.eye; float d = len(rel); vec3 rv = b.v - P.vel; if (dot(rv, rel) > 0 || d > 45) continue; float tt = d / tmax(1.0f, len(rv)); if (tt > 1.3f) continue;
        float x, y; if (projectUI(pc, b.p, x, y) && x > 0 && x < UIW && y > 0 && y < UIH) { uiRing(x, y, 7, 9, 0xffffffb0, 12); continue; }
        float ang = atan2f(-dot(rel, cam.u), dot(rel, cam.r)); drawArrow(cx + cosf(ang) * 110, cy + sinf(ang) * 90, ang, 9, colA(V(1, 1, 1), 0.5f + 0.5f * sinf(realT * 30)));
    }
    // scope / crosshair
    if (P.zoom > 0.6f && P.weapon == W_RIFLE) {
        float r = 168; uiRing(cx, cy, r, 520, 0x000000ff, 64); uiRing(cx, cy, r - 3, r, 0x101010ff, 64);
        uiRect(cx - r, cy, r - 6, 1, 0x000000ff); uiRect(cx + 6, cy, r - 6, 1, 0x000000ff); uiRect(cx, cy + 6, 1, r - 6, 0x000000ff); uiRect(cx, cy - r, 1, r - 6, 0x000000ff);
        uiRect(cx - r, cy - 1, r - 40, 3, 0x000000ff); uiRect(cx + 40, cy - 1, r - 40, 3, 0x000000ff); uiRect(cx - 1, cy + 40, 3, r - 40, 0x000000ff);
        uiRect(cx, cy, 1, 1, 0xff2020ff); for (int i = 1; i <= 4; i++) uiRect(cx - 2, cy + i * 9, 5, 1, 0x000000ff);
        char b[16]; snprintf(b, sizeof b, "%.1fx", 80 / g_zoomFov); uiText(cx + 120, cy - 150, b, 0xd0d0d0ff);
    } else if (P.weapon == W_MINI) {
        float g = 5 + (T_AKSPREAD * (1 - P.zoom) + P.bloom * 0.012f) * 320; u32 ch = 0xffffffe0;
        uiRect(cx - g - 5, cy, 5, 1, ch); uiRect(cx + g + 1, cy, 5, 1, ch); uiRect(cx, cy - g - 5, 1, 5, ch); uiRect(cx, cy + g + 1, 1, 5, ch); uiRect(cx, cy, 1, 1, 0xff3020ff);
        if (P.mgSpin > 0.02f && P.mgSpin < 1) { int n = 16; for (int i = 0; i < (int)(n * P.mgSpin); i++) { float a = -PI / 2 + i * 2 * PI / n; uiRect(cx + cosf(a) * (g + 12) - 1, cy + sinf(a) * (g + 12) - 1, 2, 2, 0xffd040d0); } }   // spin-up dial
    } else if (P.weapon == W_RPG) {
        u32 ch = 0xffb040e0; uiRing(cx, cy, 9, 10, ch, 20); uiRect(cx, cy, 1, 1, 0xff3020ff); for (int i = 1; i <= 3; i++) uiRect(cx - 3, cy + 6 + i * 7, 7, 1, ch);
    } else if (P.weapon == W_FLAME) {
        uiRing(cx, cy, 14, 15, 0xff802080, 24);
    } else if (P.weapon == W_SAW) {
        uiRing(cx, cy, 3, 4, 0xffffffb0, 10); if (P.sawRev > 0.55f) uiRing(cx, cy, 9, 10, 0xff6020c0, 16);
    } else {
        u32 ch = 0xffffffe0; uiRect(cx - 7, cy, 4, 1, ch); uiRect(cx + 4, cy, 4, 1, ch); uiRect(cx, cy - 7, 1, 4, ch); uiRect(cx, cy + 4, 1, 4, ch); uiRect(cx, cy, 1, 1, 0xff3020ff);
    }
    if (P.charging && !P.dead && g_state == ST_PLAY) {   // jump charge: a bar under the crosshair, the tap level marked, gold and pulsing when it's full
        float k = clampf(P.jumpCharge / tmax(0.01f, T_JUMPCHARGE), 0, 1), pw = T_JUMPTAP + (1 - T_JUMPTAP) * k, W = 70, H = 6, x = cx - W / 2, y = cy + 34;
        uiRect(x - 1, y - 1, W + 2, H + 2, 0x000000a0); uiRect(x, y, W * pw, H, k >= 1 ? colA(mix(C_GOLD, V(1, 1, 1), 0.5f + 0.5f * sinf(realT * 24)), 1) : colA(mix(V(0.4f, 0.85f, 1), C_GOLD, k), 0.95f));
        uiRect(x + W * T_JUMPTAP, y - 2, 1, H + 4, 0xffffffc0);
        uiTextC(cx, y + 9, k >= 1 ? "LET GO" : "HOLD", k >= 1 ? 0xffd040ff : 0xd0e8ffd0);   // (it's the letting go that jumps)
    }
    if (g_hitmark > 0) { float k = g_hitmark / 0.25f, s = 6 + (g_headmark > 0 ? 4 : 0); u32 c = g_headmark > 0 ? colA(C_GOLD, k) : colA(V(1, 0.2f, 0.15f), k);
        for (int sx = -1; sx <= 1; sx += 2) for (int sy = -1; sy <= 1; sy += 2) { for (int i = 0; i < 4; i++) uiRect(cx + sx * (s + i * 1.5f), cy + sy * (s + i * 1.5f), 2, 2, c); } }
    // score and run
    char b[96]; bool bossUpNow = false; for (auto& e : EN) bossUpNow |= e.alive && isBoss(e.type);
    {   // the score rolls up to what you've earned, so it's always climbing while you play
        static double shown = 0; static float lastT = 0; float dt = clampf(realT - lastT, 0, 0.1f); lastT = realT;
        if (S.total < shown) shown = (double)S.total; double gap = (double)S.total - shown; shown += tmax(gap * tmin(1.0, dt * 6.0), tmin(gap, (double)dt * 400));
        bool rolling = (double)S.total - shown > 0.5; snprintf(b, sizeof b, "%lld", (long long)(shown + 0.5)); uiText(14, 10, b, rolling ? colA(C_GOLD, 1) : 0xffffffff, 2);
    }
    if (g_atWar || S.kills) snprintf(b, sizeof b, "%dm   KILLS %d", (int)(P.pos.z - P.startZ), S.kills); else snprintf(b, sizeof b, "%dm", (int)(P.pos.z - P.startZ)); uiText(14, 36, b, 0xd8e4f0ff);
    if (g_atWar) uiText(14, 48, "FIGHT ON", colA(V(1, 0.35f, 0.25f), 0.75f + 0.25f * sinf(realT * 6))); else uiText(14, 48, bossUpNow ? "PEACEFUL" : "PEACEFUL - SHOOT TO START IT", 0x8cc8ffc0);
    // the line at the very top: what's coming up, or the mountain if that's after you. Only one of them, and big only if there's room between the score and the best
    char best[48] = ""; if (g_runTuned) snprintf(best, sizeof best, "TUNED RUN: NO BEST"); else if (curBest() > 0) { char q[32]; fmtN(tmax(curBest(), S.total), q, sizeof q); snprintf(best, sizeof best, "%sBEST %s", g_daily ? "DAILY " : "", q); }
    bool topped = false; auto top = [&](const char* s, u32 c, bool big) { char q[32]; snprintf(q, sizeof q, "%lld", S.total); const float side = tmax(textW(q, 2), textW(best)) + 24; if (big && textW(s, 2) > UIW - 2 * side) big = false; uiTextC(cx, big ? 8.0f : 16.0f, s, c, big ? 2 : 1); topped = true; };
    { bool alarm; if (!P.dead && hazardLine(b, sizeof b, alarm)) top(b, alarm ? (fmodf(realT, 0.24f) < 0.12f ? 0xff4030ff : 0xffffffff) : 0xffd890ff, alarm); }
    float perkY = 168;   // (down the side, clear of the spot in the middle)
    { float bar; bool alarm; if (eventLine(b, sizeof b, bar, alarm)) {   // what the mountain is up to
        const vec3 ec = HV.kind == EV_FIRE || HV.kind == EV_VOLC ? V(1.0f, 0.55f, 0.15f) : HV.kind == EV_METEOR ? V(1.0f, 0.45f, 0.3f) : V(0.80f, 0.92f, 1.0f); const bool other = topped; if (alarm && !topped) top(b, fmodf(realT, 0.24f) < 0.12f ? 0xff4030ff : 0xffffffff, true);
        const bool twice = alarm && !other;   /* it's across the top already */ if (!twice) uiText(14, 62, b, colA(alarm ? C_RED : ec, 1)); if (bar >= 0 && !twice) { uiRect(14, 74, 110, 4, 0x00000080); uiRect(14, 74, 110 * bar, 4, colA(alarm ? C_RED : ec, 0.95f)); } } }
    if (g_playT - g_perkAt < 5) {   // the perks you've picked up this run, for a moment after each new one (the pause screen has them after that)
        float px = 14; for (int i = 0; i < PK_COUNT; i++) if (g_perk[i]) { char t[32]; snprintf(t, sizeof t, "%s%s", PERKS[i].name, g_perk[i] > 1 ? (g_perk[i] > 2 ? " III" : " II") : ""); const float w = textW(t); if (px > 14 && px + w > 190) { px = 14; perkY += 12; } uiText(px, perkY, t, 0xffe0a0c0); px += w + 10; } }
    if (g_con.on) {   // you against them
        const long long mine = g_style - g_con.mine0; const bool lead = mine > g_con.theirs; snprintf(b, sizeof b, "TRICK CONTEST %ds", (int)ceilf(tmax(0.0f, g_con.t))); uiTextR(UIW - 14, 42, b, g_con.t < 6 && fmodf(realT, 0.4f) < 0.2f ? 0xffffffff : colA(C_RIVAL, 1));
        snprintf(b, sizeof b, "%s %lld", RIVALD[g_con.who].name, g_con.theirs); uiTextR(UIW - 14, 55, b, lead ? 0xb0b8c0ff : 0xffffffff); snprintf(b, sizeof b, "YOU %lld", mine); uiTextR(UIW - 14, 68, b, lead ? colA(C_GOLD, 1) : 0xb0b8c0ff); }
    for (auto& e : EN) if (e.alive && tough(e.type) && !isBoss(e.type) && e.hp < e.maxHp) {   // a dented machine wears its health over it, and so does anything else that takes more than one
        float x, y; if (len(e.pos - P.pos) > 150 || !projectUI(pc, e.pos + V(0, e.type == E_SLED ? 2.7f : isMach(e.type) ? 4.6f : e.type == F_LIFTER ? 3.6f : e.type == F_SNAKE || e.type == F_BOB ? 1.9f : 2.3f * enScale(e.type), 0), x, y)) continue; const float k = clampf(e.hp / tmax(e.maxHp, 1.0f), 0, 1); uiRect(x - 21, y - 1, 42, 5, 0x000000a0); uiRect(x - 20, y, 40 * k, 3, e.burnT > 0 ? 0xff8020ff : 0xff5040ff); }
    for (auto& e : EN) if (e.alive && isBoss(e.type)) {   // boss health
        float k = clampf(e.hp / tmax(e.maxHp, 1.0f), 0, 1), bw = 240, bx = cx - bw / 2, by = 62;
        uiTextC(cx, by - 13, bossTitle(e), 0xffe0a0ff, 1); uiFrame(bx - 2, by - 2, bw + 4, 10, 0x000000a0, 0xffffffa0); uiRect(bx, by, bw * k, 6, e.burnT > 0 ? 0xff8020ff : 0xe02828ff);
        break;
    }
    if (!P.dead) {   // what somebody has done to you, as long as it lasts
        float y = cy + 57; int said = 0; auto say = [&](const char* s, vec3 col) { if (said++ && g_lesUp >= 0) return; uiTextC(cx, y, s, colA(col, 0.95f)); y += 12; };   // (just the first while there's a card under it)
        if (g_gunIce > 0) { snprintf(b, sizeof b, "GUN FROZEN %.1f", g_gunIce); say(b, V(0.5f, 0.9f, 1.0f)); } if (g_lampOut > 0 && g_dark > 0.4f) { snprintf(b, sizeof b, "LAMP OUT %d", (int)ceilf(g_lampOut)); say(b, C_FOE); } if (g_stolen >= 0) { snprintf(b, sizeof b, "CATCH THE THIEF: %s", WD[g_stolen].name); say(b, C_FOE); } if (g_clings > 0) say("JUMP TO SHAKE THEM OFF", C_FOE); }
    if (best[0]) uiTextR(UIW - 14, 10, best, g_runTuned ? 0xffd04090 : 0xc0d0e0ff);
    snprintf(b, sizeof b, "%d KM/H", (int)(len(P.vel) * 3.6f)); uiTextR(UIW - 14, UIH - 44, b, 0xffffffff, 2);
    { float sm = speedMul(); if (sm > 1.04f) { snprintf(b, sizeof b, "POINTS x%.1f", sm); uiTextR(UIW - 14, UIH - 56, b, colA(mix(C_GOLD, V(1, 0.4f, 0.2f), clampf((sm - 1) / tmax(0.01f, T_SPDPTSX - 1), 0, 1)), 1)); } }
    if (S.streak >= 2) { snprintf(b, sizeof b, "STREAK %d", S.streak); uiTextR(UIW - 14, 24, b, colA(C_GOLD, 1)); }
    // ammo
    int w = P.weapon; float ax = UIW - 16;
    if (w == W_RIFLE) { for (int i = 0; i < MAG; i++) { float x = ax - (MAG - i) * 8.0f; bool full = i < P.mag[w]; uiRect(x, UIH - 20, 5, 12, full ? 0xe8c060ff : 0x30303080); if (full) uiRect(x, UIH - 20, 5, 3, 0xb08030ff); } ax -= MAG * 8 + 8; }
    bool free_ = ammoFree();
    auto fuelBar = [&](float hx, float y, float k, const char* label, u32 col) { uiFrame(hx, y, 82, 8, 0x00000080, 0xffffff60); uiRect(hx + 2, y + 2, 78 * clampf(k, 0, 1), 4, col); uiTextR(hx - 4, y - 1, label, 0xd8e4f0ff); };
    if (w == W_MINI) { snprintf(b, sizeof b, "%d", P.mag[w]); uiTextR(UIW - 14, UIH - 22, b, P.mag[w] > 30 ? 0xe8c060ff : 0xff5040ff, 2); ax -= 64;
        if (!free_) { snprintf(b, sizeof b, "+%d", (int)P.res[w]); uiTextR(ax, UIH - 20, b, P.res[w] >= 1 ? 0xc0c8d0ff : 0xff5040ff); ax -= 40; } }
    else if (w == W_RPG) { bool full = P.mag[w] > 0; uiRect(ax - 30, UIH - 17, 22, 6, full ? 0x6a7a40ff : 0x30303080); uiTri(ax - 8, UIH - 17, ax, UIH - 14, ax - 8, UIH - 11, full ? 0x6a7a40ff : 0x30303080); ax -= 40;
        if (!free_) { snprintf(b, sizeof b, "+%d", (int)P.res[w]); uiTextR(ax, UIH - 20, b, P.res[w] >= 1 ? 0xc0c8d0ff : 0xff5040ff); ax -= 30; } }
    else if (w == W_FLAME) { float hx = UIW - 96; uiFrame(hx, UIH - 20, 82, 10, 0x00000080, 0xffffff80); uiRect(hx + 2, UIH - 18, 78 * P.heat, 6, P.overheat ? (fmodf(realT, 0.3f) < 0.15f ? 0xff3020ff : 0x802010ff) : 0xff9030ff); uiTextR(hx - 4, UIH - 20, P.overheat ? "OVERHEAT" : "HEAT", P.overheat ? 0xff5040ff : 0xd8e4f0ff); ax = hx - 80;
        if (!free_) { fuelBar(UIW - 96 - 150, UIH - 19, P.res[w] / resMax(w), "FUEL", P.res[w] > 0 ? 0x60c0ffff : 0xff3020ff); } }
    else if (w == W_SAW && !free_) fuelBar(UIW - 96, UIH - 19, P.res[w] / resMax(w), "FUEL", P.res[w] > 0 ? 0x60c0ffff : 0xff3020ff);
    if (WD[w].mag > 0) { if (P.reloadT > 0) uiTextR(ax, UIH - 20, "RELOADING", 0xffd040ff); else if (P.mag[w] == 0) uiTextR(ax, UIH - 20, outOf(w) ? "EMPTY" : "R", 0xff5040ff); }
    if (g_ammoFlash > 0 && !free_ && anyGun()) uiTextR(UIW - 14, UIH - 70, "+AMMO", colA(V(0.5f, 1.0f, 0.5f), g_ammoFlash));
    // the arsenal, current one lit
    int guns = 0, gunAt = 0; for (int i = 0; i < W_COUNT; i++) guns += weaponOpen(i);
    if (guns > 1 && !busy && (g_atWar || w != W_RIFLE)) for (int i = 0; i < W_COUNT; i++) {   // (not until there's a fight on: before that it's just in the way. And only the ones you've got)
        if (!weaponOpen(i)) continue; float y = UIH - 160 + (W_COUNT - guns + gunAt++) * 13.0f; bool cur = i == w; char t[40];
        if (i == W_RIFLE || free_) snprintf(t, sizeof t, "%d %s", i + 1, WD[i].name);
        else if (outOf(i)) snprintf(t, sizeof t, "EMPTY  %d %s", i + 1, WD[i].name);
        else if (fuelW(i)) snprintf(t, sizeof t, "%d%%  %d %s", (int)(100 * P.res[i] / resMax(i) + 0.5f), i + 1, WD[i].name);
        else snprintf(t, sizeof t, "%d  %d %s", P.mag[i] + (int)P.res[i], i + 1, WD[i].name);
        uiTextR(UIW - 14, y, t, outOf(i) ? (cur ? 0xff7060ff : 0xff504080) : cur ? 0xffffffff : 0xb8c8d8e8);
        if (cur) uiRect(UIW - 12, y, 2, 9, colA(C_GOLD, 1));
    }
    // health
    float hp = P.hp / MAXHP; uiFrame(14, UIH - 22, 124, 10, 0x00000080, 0xffffff80); uiRect(16, UIH - 20, 120 * hp, 6, hp > 0.35f ? 0xf0f4ffff : (fmodf(realT, 0.4f) < 0.2f ? 0xff3020ff : 0xa02010ff));
    uiText(14, UIH - 36, "HP", 0xd8e4f0ff);
    // the combo
    if (S.mult > 0) {
        snprintf(b, sizeof b, "%lld x %d", S.pending, S.mult); u32 mc = S.mult >= 10 ? colA(C_PINK, 1) : S.mult >= 5 ? colA(C_GOLD, 1) : 0xffffffff;
        const bool card = g_lesUp >= 0; uiTextC(cx, card ? 251.0f : UIH - 64.0f, b, mc, card ? 1 : 2);   // (small, over the card, while there is one)
        float k = clampf(S.comboT / COMBO_T, 0, 1); if (!card) uiRect(cx - 80, UIH - 38, 160, 4, 0x00000080); if (!card) uiRect(cx - 80, UIH - 38, 160 * k, 4, !P.ground || P.grind ? 0x60f0ffff : k < 0.3f ? 0xff5040ff : 0xffffffff);
    }
    // the slalom: a pip for every gate on this course, and the run of metres while you're on a rail
    { const Feature& f = featureOf((int)floorf(P.pos.z / FSEG)); if (f.nGate && g_course.k == f.k && (g_course.hit > 0) && P.pos.z < f.g[f.nGate - 1].z + 45) for (int i = 0; i < f.nGate; i++) {
        float x = cx - f.nGate * 9 + i * 18; int st = g_course.st[i]; uiFrame(x, 34, 14, 8, st == 1 ? 0x40e070ff : st == 2 ? 0x601818c0 : 0x00000070, st ? 0xffffffc0 : 0xffffff80); } }
    {   // a marker bobbing over the next gate, so you can line up early
        const Gate* ng = 0; float nd = 95; forFeatures(P.pos.z, P.pos.z + 95, [&](const Feature& f) { for (int i = 0; i < f.nGate; i++) { float d = f.g[i].z - P.pos.z; if (d > 1 && d < nd) { nd = d; ng = &f.g[i]; } } });
        float x, y; if (ng && P.crashT <= 0 && P.zoom < 0.5f && projectUI(pc, V(ng->x, groundH(ng->x, ng->z) + 3.4f, ng->z), x, y)) drawArrow(x, y + sinf(realT * 6) * 2, PI / 2, 7, colA(C_CYAN, clampf((95 - nd) / 20, 0, 1) * 0.9f)); }
    // the spot: whatever is being said; and when nothing is, what you're up to on a rail or in the air
    if (!busy) { if (g_shOn) drawShout(); else if (spot && g_hintUp < 0) { if (P.grind) { snprintf(b, sizeof b, "GRIND %dm", (int)P.railM); uiTextC(cx, SAYY - 12, b, 0xb8dcffff, 2); }
        else if (!P.ground && P.airT > 0.25f && P.crashT <= 0) { char t[64]; trickText(t, sizeof t); if (t[0]) uiTextC(cx, SAYY - 12, t, colA(C_CYAN, 1), 2); } } }
}
// the test: is any line of text this frame on top of another? Every pair is reported once
static int g_textBad = 0;
static void textCheck() {
    static std::unordered_set<std::string> seen; for (size_t i = 0; i < g_texts.size(); i++) for (size_t j = i + 1; j < g_texts.size(); j++) { const TextBox &a = g_texts[i], &b = g_texts[j]; if (a.x + 1 >= b.x + b.w || b.x + 1 >= a.x + a.w || a.y + 1 >= b.y + b.h || b.y + 1 >= a.y + a.h) continue;
        if (!seen.insert(std::string(a.s).substr(0, 5) + "|" + std::string(b.s).substr(0, 5)).second) continue; g_textBad++; LOG("text: bad, '%s' at %.0f %.0f is on '%s' at %.0f %.0f", a.s, a.x, a.y, b.s, b.x, b.y); }
}
// a boss dropped a perk: three cards, pick one (1 2 3, or click)
static const float PK_CX0 = 65, PK_CW = 160, PK_CGAP = 15, PK_CY = 120, PK_CH = 112;
static void drawPerks(float t) {
    dim(tmin(0.55f, t * 2));
    uiTextC(UIW / 2, 64, "THE BOSS DROPPED SOMETHING", colA(C_GOLD, 1), 3);
    uiTextC(UIW / 2, 96, "PICK ONE: 1  2  3  or click", 0xd0e0f0ff);
    for (int i = 0; i < 3; i++) { int k = g_perkOffer[i]; if (k < 0) continue;
        float x = PK_CX0 + i * (PK_CW + PK_CGAP), y = PK_CY + (1 - smooth(0, 0.25f + i * 0.08f, t)) * 30;
        uiFrame(x, y, PK_CW, PK_CH, 0x0a0e18e0, colA(C_GOLD, 0.8f));
        char b[40]; snprintf(b, sizeof b, "%d", i + 1); uiTextC(x + PK_CW / 2, y + 8, b, colA(C_GOLD, 1), 2);
        uiTextC(x + PK_CW / 2, y + 36, PERKS[k].name, 0xffffffff, 1);
        std::string line; const std::string text = std::string(PERKS[k].l1) + " " + PERKS[k].l2 + " "; float ly = y + 52;   // wrapped to the card
        for (size_t p0 = 0, p1; (p1 = text.find(' ', p0)) != std::string::npos; p0 = p1 + 1) { const std::string w = text.substr(p0, p1 - p0), more = line.empty() ? w : line + " " + w;
            if (textW(more.c_str(), 1) > PK_CW - 8) { uiTextC(x + PK_CW / 2, ly, line.c_str(), 0xc0d0e0ff); ly += 10; line = w; } else line = more; }
        uiTextC(x + PK_CW / 2, ly, line.c_str(), 0xc0d0e0ff);
        if (PERKS[k].max > 1) { snprintf(b, sizeof b, "%d / %d", g_perk[k], PERKS[k].max); uiTextC(x + PK_CW / 2, y + 94, b, 0x8090a0ff); }
    }
}

// ---------------------------------------------------------------- the settings screen: a slider for every number in tune.h
static int g_tuneTab = 0, g_tuneScroll = 0, g_tuneSel = 0, g_tuneDrag = -1; static bool g_tuneWorldPending = false;
static const float TU_X = 16, TU_Y = 8, TU_W = 608, TU_H = 344, TU_ROW0 = 50, TU_RH = 13, TU_SX0 = 300, TU_SX1 = 516; static const int TU_ROWS = 20;
static std::vector<int> tuneRows() { std::vector<int> r; auto& T = tunes(); for (int i = 0; i < (int)T.size(); i++) if (!strcmp(T[i].tab, TUNE_TABS[g_tuneTab])) r.push_back(i); return r; }
static void tuneSet(Tune& t, float v) {
    v = clampf(v, t.lo, t.hi); if (t.integer) v = floorf(v + 0.5f);
    if (v != *t.v) { *t.v = v; if (t.world) g_tuneWorldPending = true; }
}
static void tuneApplyWorld() {   // the mountain changed shape: forget every cached cell and put you back on the snow
    if (!g_tuneWorldPending) return; g_tuneWorldPending = false;
    clearCaches(); g_felled.clear(); g_treeDmg.clear();
    float h = groundH(P.pos.x, P.pos.z); if (P.pos.y < h) P.pos.y = h;
    for (auto& e : EN) { float eh = groundH(e.pos.x, e.pos.z); if (e.pos.y < eh) e.pos.y = eh; }
}
static void tuneFmt(const Tune& t, float v, char* b, int n) {
    if (t.integer) snprintf(b, n, "%d", (int)v);
    else if (t.hi <= 0.1f) snprintf(b, n, "%.4f", v); else if (t.hi <= 2.01f) snprintf(b, n, "%.3f", v);
    else if (t.hi <= 30) snprintf(b, n, "%.2f", v); else snprintf(b, n, "%.1f", v);
}
static void tuneClose() { g_tuneOpen = false; g_tuneDrag = -1; tuneApplyWorld(); saveTunes(); if ((g_state == ST_PLAY || g_state == ST_PAUSE) && tunesChanged()) g_runTuned = true; }
// input for the open screen; returns nothing, eats the keys it uses
static void tuneInput() {
    auto& T = tunes(); std::vector<int> rows = tuneRows(); int n = (int)rows.size();
    float mx, my; tuneMouse(mx, my);
    if (pressed(VK_ESCAPE) || pressed(VK_TAB)) { tuneClose(); return; }
    if (pressed('E') || pressed(VK_NEXT)) { g_tuneTab = (g_tuneTab + 1) % TUNE_NTABS; g_tuneScroll = 0; g_tuneSel = 0; return; }
    if (pressed('Q') || pressed(VK_PRIOR)) { g_tuneTab = (g_tuneTab + TUNE_NTABS - 1) % TUNE_NTABS; g_tuneScroll = 0; g_tuneSel = 0; return; }
    if (pressed(VK_UP)) g_tuneSel = tmax(0, g_tuneSel - 1); if (pressed(VK_DOWN)) g_tuneSel = tmin(n - 1, g_tuneSel + 1);
    if (g_wheel) g_tuneScroll -= g_wheel * 3;
    if (g_tuneSel < g_tuneScroll) g_tuneScroll = g_tuneSel; if (g_tuneSel >= g_tuneScroll + TU_ROWS && (pressed(VK_UP) || pressed(VK_DOWN))) g_tuneScroll = g_tuneSel - TU_ROWS + 1;
    g_tuneScroll = clampf((float)g_tuneScroll, 0, (float)tmax(0, n - TU_ROWS));
    if (n > 0 && (pressed(VK_LEFT) || pressed(VK_RIGHT))) {
        Tune& t = T[rows[g_tuneSel]]; float st = t.integer ? 1.0f : (t.hi - t.lo) / (g_down[VK_SHIFT] ? 500.0f : 50.0f);
        tuneSet(t, *t.v + (pressed(VK_RIGHT) ? st : -st)); tuneApplyWorld();
    }
    if (pressed(VK_BACK) && n > 0) { Tune& t = T[rows[g_tuneSel]]; tuneSet(t, t.def); tuneApplyWorld(); }
    if (pressed(VK_LBUTTON)) {
        if (my >= 28 && my < 44) { int tb = (int)((mx - TU_X - 8) / TUNE_TABW); if (tb >= 0 && tb < TUNE_NTABS) { g_tuneTab = tb; g_tuneScroll = 0; g_tuneSel = 0; } return; }
        if (my >= TU_Y + TU_H - 20 && my < TU_Y + TU_H - 4) {
            if (mx >= 400 && mx < 500) { for (int i : rows) tuneSet(T[i], T[i].def); tuneApplyWorld(); }
            if (mx >= 508 && mx < 612) { for (auto& t : T) tuneSet(t, t.def); tuneApplyWorld(); }
            if (mx >= 300 && mx < 392) { tuneClose(); }
            return;
        }
        int r = (int)floorf((my - TU_ROW0) / TU_RH); if (my >= TU_ROW0 && r >= 0 && r < TU_ROWS && g_tuneScroll + r < n) { g_tuneSel = g_tuneScroll + r; if (mx >= TU_SX0 - 6 && mx <= TU_SX1 + 6) g_tuneDrag = rows[g_tuneSel]; }
    }
    if (pressed(VK_RBUTTON)) { int r = (int)floorf((my - TU_ROW0) / TU_RH); if (my >= TU_ROW0 && r >= 0 && r < TU_ROWS && g_tuneScroll + r < n) { Tune& t = T[rows[g_tuneScroll + r]]; tuneSet(t, t.def); tuneApplyWorld(); } }
    if (g_tuneDrag >= 0) {
        Tune& t = T[g_tuneDrag]; float k = clampf((mx - TU_SX0) / (TU_SX1 - TU_SX0), 0, 1); tuneSet(t, t.lo + (t.hi - t.lo) * k);
        if (!g_down[VK_LBUTTON]) { g_tuneDrag = -1; tuneApplyWorld(); }
    }
}
static void drawTune() {
    auto& T = tunes(); std::vector<int> rows = tuneRows(); int n = (int)rows.size(); float mx, my; tuneMouse(mx, my);
    uiFrame(TU_X, TU_Y, TU_W, TU_H, 0x070b14f4, 0xffffff50);
    uiText(TU_X + 8, TU_Y + 4, "SETTINGS", 0xffffffff, 1); uiTextR(TU_X + TU_W - 8, TU_Y + 4, "saved to skiibal_tune.cfg", 0x8090a0ff);
    for (int i = 0; i < TUNE_NTABS; i++) {
        float x = TU_X + 8 + i * TUNE_TABW; bool on = i == g_tuneTab, hov = my >= 28 && my < 44 && mx >= x && mx < x + TUNE_TABW - 1;
        uiFrame(x, 28, TUNE_TABW - 1, 16, on ? 0x3a5a90ff : hov ? 0x26324aff : 0x141c2cff, on ? 0xffffffa0 : 0xffffff30);
        uiTextC(x + TUNE_TABW / 2, 30, TUNE_TABS[i], on ? 0xffffffff : 0xa0b0c0ff);
    }
    for (int r = 0; r < TU_ROWS && g_tuneScroll + r < n; r++) {
        int idx = g_tuneScroll + r; const Tune& t = T[rows[idx]]; float y = TU_ROW0 + r * TU_RH; bool sel = idx == g_tuneSel, changed = *t.v != t.def;
        if (sel) uiRect(TU_X + 4, y - 1, TU_W - 8, TU_RH, 0x2a3c5cc0); else if (r & 1) uiRect(TU_X + 4, y - 1, TU_W - 8, TU_RH, 0xffffff08);
        uiText(TU_X + 10, y, t.name, changed ? 0xffd040ff : 0xd8e0e8ff);
        float k = (*t.v - t.lo) / (t.hi - t.lo), kd = (t.def - t.lo) / (t.hi - t.lo), cy = y + TU_RH * 0.5f - 1;
        uiRect(TU_SX0, cy - 1, TU_SX1 - TU_SX0, 3, 0x404a5aff); uiRect(TU_SX0, cy - 1, (TU_SX1 - TU_SX0) * k, 3, changed ? 0xd0a030ff : 0x5080c0ff);
        uiRect(TU_SX0 + (TU_SX1 - TU_SX0) * kd - 0.5f, cy - 4, 1, 9, 0xffffff60);   // where the default sits
        uiRect(TU_SX0 + (TU_SX1 - TU_SX0) * k - 2, cy - 4, 5, 9, g_tuneDrag == rows[idx] ? 0xffffffff : 0xd0d8e0ff);
        char b[32]; tuneFmt(t, *t.v, b, sizeof b); uiText(TU_SX1 + 10, y, b, changed ? 0xffd040ff : 0xffffffff);
    }
    if (n > TU_ROWS) { float h = TU_ROWS * TU_RH, bh = h * TU_ROWS / n, by = TU_ROW0 + (h - bh) * g_tuneScroll / (float)(n - TU_ROWS); uiRect(TU_X + TU_W - 8, TU_ROW0, 3, h, 0xffffff20); uiRect(TU_X + TU_W - 8, by, 3, bh, 0xffffff90); }
    float fy = TU_Y + TU_H - 20;
    uiText(TU_X + 8, fy + 2, "R-CLICK default  Q/E tab", 0x8898a8ff);
    struct Btn { float x, w; const char* s; } B[3] = { { 300, 92, "CLOSE" }, { 400, 100, "RESET TAB" }, { 508, 104, "RESET ALL" } };
    for (auto& bt : B) { bool hov = my >= fy && my < fy + 16 && mx >= bt.x && mx < bt.x + bt.w; uiFrame(bt.x, fy, bt.w, 16, hov ? 0x3a5a90ff : 0x1a2436ff, 0xffffff50); uiTextC(bt.x + bt.w / 2, fy + 2, bt.s, 0xffffffff); }
}

// what the menu picks up for the pictures: somebody a few evenings in, with a run just over
static void stageMenu(int what) {
    g_unlockAll = false; g_own = 0; g_xp = xpAt(9) + 1500; g_goalLap = 0; g_goalDone = 0; g_seenNew = false; LF = { 47, 212400, 1893, 9, 15120 }; g_goal[0] = { 5, 3, false }; g_goal[1] = { 7, 8, false }; g_goal[2] = { 13, 0, false };
    if (what == 20) g_xp = xpAt(6) + 900; g_hintDone = ~0u; g_optMore = false; if (what == 28 || what == 29) { g_xp = 0; LF.runs = 0; } if (what == 29) g_hintDone = 0;
    memset(g_bestM, 0, sizeof g_bestM); g_bestM[0][0] = 41200; g_bestM[0][1] = 318450; g_bestM[1][1] = 96300; const int G[GSLOTS] = { 2, 1, 0, 1, 2, 1 }; for (int i = 0; i < GSLOTS; i++) g_gear[i] = G[i]; g_selMain = what == 20 ? 1 : 0; g_gearSlot = 4; g_gearItem = 3; g_selOpt = 1;
}

// --feel: every menu worked with keys and clicks nobody pressed, no window, nothing saved
static void menuReport() {
    const bool sh = g_shots; g_shots = true; g_unlockAll = false; g_xp = 0; g_own = 0; int bad = 0, n = 0;
    auto hit = [&](int vk, float x = -1, float y = -1) { g_uv.clear(); g_keys.clear(); g_keys.push_back(vk); g_down[VK_LBUTTON] = vk == VK_LBUTTON; g_act = ACT_NONE; g_uiLive = true; g_mMoved = x >= 0; g_mx = x; g_my = y; drawMenus(2, 3); g_keys.clear(); g_mMoved = false; };
    auto want = [&](bool ok, const char* what) { n++; if (!ok) { bad++; LOG("menu: WRONG, %s", what); } };
    auto type = [&](const char* s) { for (; *s; s++) hit(*s); };
    LF = Life(); g_mtn = 0; g_daily = false; titleRun(); g_state = ST_TITLE; g_screen = SC_MAIN; g_selMain = 0;
    hit(VK_RETURN); want(g_act == ACT_START, "a new player drops straight in"); type("D"); want(g_mtn == 0, "with no mountains to choose from"); type("S"); want(g_selMain == M_OPT, "just the options"); type("S"); want(g_selMain == M_QUIT, "and quit"); type("S"); want(g_selMain == M_GO, "and round"); LF.runs = 1;
    type("SSSSSSS"); want(g_selMain == 0, "the title goes round"); type("W"); want(g_selMain == M_QUIT, "and back"); hit(VK_RETURN); want(g_act == ACT_QUIT, "quit"); type("S");
    type("D"); want(g_mtn == 1, "D: the next mountain"); type("D"); want(g_mtn == 2 && !mtnOpen(2), "the third one is locked"); hit(VK_RETURN); want(g_act == ACT_NONE, "a locked mountain can't be skied"); type("DDDD"); want(g_mtn == 6 && mtnOpen(6), "the christmas one is open to everybody"); type("D"); want(g_daily,"the daily one is last"); hit(VK_RETURN); want(g_act == ACT_START, "the daily one is always open"); type("D"); want(!g_daily && g_mtn == 0, "round to the first");
    hit(VK_LBUTTON, 250, 138); want(g_mtn == 1, "a click on the name: next"); hit(VK_LBUTTON, 180, 138); want(g_mtn == 0, "on the left arrow: back"); g_mtn = 0; g_daily = false; g_selMain = 2; const int d0 = g_diff; type("D"); want(g_diff == (d0 + 1) % 3, "difficulty"); type("A"); want(g_diff == d0, "and back");
    hit(VK_LBUTTON, 100, 182); want(g_screen == SC_GEAR, "a click on GEAR"); g_gearSlot = 0; g_gearItem = 0; g_gear[0] = 0; type("Z"); want(g_gearSlot == 4, "only the slot with a choice in it"); g_xp = xpAt(3); type("D"); want(g_gearSlot == 0, "skis turn up at level 3"); type("S"); hit(VK_RETURN); want(g_gear[0] == 2, "and go on"); hit(VK_LBUTTON, 100, 100); want(g_gear[0] == 0, "a click puts the first on"); type("A"); want(g_gearSlot == 4, "slots go round"); g_xp = xpAt(27); type("D"); want(g_gearSlot == 5, "all six at the end"); g_xp = xpAt(27); g_gear[4] = 1; g_gear[5] = 2; g_gearItem = 1; hit(VK_RETURN); want(g_gear[5] == 1 && g_gear[4] == 2, "a perk that's on swaps over"); hit(VK_LBUTTON, 590, 346); want(g_screen == SC_MAIN, "back from the gear with the mouse");
    g_selMain = 4; g_seenNew = false; hit(VK_RETURN); want(g_screen == SC_PASS && g_seenNew, "the ski pass"); g_selGoal = 1; const int id = g_goal[1].id; hit(VK_RETURN); want(g_goal[1].id != id && g_goal[1].id >= 0 && g_goal[1].id != g_goal[0].id && g_goal[1].id != g_goal[2].id, "a goal swaps"); hit(VK_ESCAPE);
    g_selMain = 5; hit(VK_RETURN); want(g_screen == SC_OPT, "options"); g_selOpt = 1; g_turnSens = 1; type("D"); want(fabsf(g_turnSens - 1.08f) < 0.001f, "left / right sensitivity up"); { const bool q = g_shots; g_shots = false; saveCfg("obj/cfgtest.cfg"); g_shots = q; g_turnSens = 0.5f; loadCfg("obj/cfgtest.cfg"); want(fabsf(g_turnSens - 1.08f) < 0.001f, "left / right sensitivity is kept"); } hit(VK_BACK); want(g_turnSens == 1, "and back to normal"); g_selOpt = 2; const float fov = T_FOV; type("D"); want(T_FOV == fov + 3, "field of view up"); type("A"); hit(VK_LBUTTON, 325, 128); want(fabsf(T_FOV - 90) < 0.5f, "dragged to the middle"); g_optDrag = -1; hit(VK_BACK); want(T_FOV == 80, "back to normal"); g_selOpt = 7; hit(VK_RETURN); want(g_screen == SC_HOW, "the controls"); hit(VK_ESCAPE); want(g_screen == SC_OPT, "and back"); g_selOpt = 8; hit(VK_RETURN); want(g_optMore, "more"); g_selOpt = 3; hit(VK_RETURN); want(g_unlockAll, "open everything"); hit(VK_RETURN); g_selOpt = 4; hit(VK_RETURN); want(g_act == ACT_TUNE, "the sliders"); hit(VK_ESCAPE); want(g_screen == SC_OPT && !g_optMore, "back a page"); hit(VK_ESCAPE); want(g_screen == SC_MAIN, "back from the options"); T_FOV = fov;
    startRun(false); g_state = ST_PAUSE; g_selPause = 0; hit(VK_ESCAPE); want(g_act == ACT_RESUME, "esc resumes"); hit(VK_LBUTTON, 100, 158); want(g_act == ACT_RESTART, "restart"); type("W"); g_selPause = 3; hit(VK_RETURN); want(g_act == ACT_TITLE, "end the run"); g_selPause = 1; hit(VK_RETURN); hit(VK_ESCAPE); want(g_screen == SC_MAIN && g_act == ACT_NONE, "options and back to the pause");
    g_state = ST_OVER; g_selOver = 0; hit(VK_RETURN); want(g_act == ACT_START, "again"); type("D"); hit(VK_RETURN); want(g_screen == SC_GEAR, "gear after a run"); hit(VK_ESCAPE); want(g_screen == SC_MAIN && g_act == ACT_NONE, "and back"); hit(VK_ESCAPE); want(g_act == ACT_TITLE, "to the title");
    {   // the hints of a first run: each comes up when it should and goes once you've done it
        startRun(false); g_state = ST_PLAY; g_hintDone = 0; g_hintGap = 0; for (int i = 0; i < HT_N; i++) { g_hintT[i] = 0; g_hintDid[i] = false; } g_playT = 2; P.ground = true;
        auto run = [&](float s) { for (int i = 0; i < (int)(s * 60); i++) hintStep(1 / 60.0f); }; run(0.5f); want(g_hintUp == HT_TURN, "turn first"); g_down['A'] = true; run(0.1f); g_down['A'] = false; run(2.5f); want(g_hintUp == HT_JUMP, "then jump"); g_jumpAt = g_playT; P.jumpPow = T_JUMPTAP; run(3); want(g_hintUp == HT_JUMP, "a tap isn't it"); P.jumpPow = 1; run(1.2f); g_jumpAt = -9; P.ground = false; P.airT = 1; run(0.1f); want(g_hintUp == HT_AIR, "in the air, flips"); P.flipWant = 1; run(1.2f); P.flipWant = 0; P.ground = true; P.airT = 0; run(2); want(g_hintUp == HT_SHOOT, "then shooting"); g_atWar = true; run(3); want(g_hintUp == HT_SCOPE, "in a fight, the scope"); run(14); S.kills = 2; run(0.1f); want(g_hintUp == HT_WEAPON, "then the big guns"); run(14); P.mag[P.weapon] = 0; run(0.1f); want(g_hintUp == HT_RELOAD, "empty: reload"); run(13); want(g_hintUp < 0 && (g_hintDone & HINTS_ALL) == HINTS_ALL, "and that's all of them");
        g_atWar = false; g_hintDone = 0; }
    LOG("menu: %d things tried, bad %d", n, bad); g_uiLive = false; g_act = ACT_NONE; g_uv.clear(); g_down[VK_LBUTTON] = false; g_shots = sh; g_unlockAll = true; g_screen = SC_MAIN; const int G[GSLOTS] = { 0, 0, 0, 0, 1, 0 }; for (int i = 0; i < GSLOTS; i++) g_gear[i] = G[i];
}

// ---------------------------------------------------------------- main
int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    const bool animOnly = strstr(cmd, "--anim") != 0;                                                                // --anim: just the poses, each caught mid-move
    const bool skyOnly = strstr(cmd, "--sky") != 0 || animOnly; g_shots = strstr(cmd, "--shots") != 0 || skyOnly;   // --sky: just the tour of the times of day
    g_log = fopen(strstr(cmd, "--feel") ? "feel.log" : "skiibal.log", "w");
    LOG("skiibal starting%s", g_shots ? " (--shots)" : "");
    const bool fovOnly = animOnly && strstr(cmd, "--fov") != 0;   // with --anim: the hands, guns and legs through every field of view, and the moves frame by frame
    const bool rareOnly = strstr(cmd, "--rare") != 0;   // with --feel, --anim or --sky: just the rare enemies and the events
    const bool hazOnly = strstr(cmd, "--haz") != 0;     // with --feel or --sky: the mountains, their hazards, the rivals and the gear
    const bool menuOnly = strstr(cmd, "--menu") != 0;   // with --feel --haz or --sky --haz: just the ski pass and the menus
    const bool foeOnly = strstr(cmd, "--foe") != 0;     // with --feel, --anim or --sky: the big cast
    if (g_shots) g_unlockAll = true;
    if (strstr(cmd, "--feel")) { progressReport(); if (strstr(cmd, "--war")) warReport(); else if (foeOnly) foeReport(); else if (menuOnly) { menuReport(); controlReport(); } else if (rareOnly) rareReport(); else if (hazOnly) hazReport(); else feelReport(); fclose(g_log); return 0; }
    WNDCLASSA wc = {}; wc.style = CS_OWNDC; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.lpszClassName = "skiibal"; wc.hIcon = LoadIcon(0, IDI_APPLICATION);
    RegisterClassA(&wc);
    RECT r = { 0, 0, 1280, 720 }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    g_hwnd = CreateWindowA("skiibal", "SKIIBAL", WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, 0, 0, hi, 0);
    if (!g_shots) SetForegroundWindow(g_hwnd);
    RAWINPUTDEVICE rid = { 1, 2, 0, g_hwnd }; RegisterRawInputDevices(&rid, 1, sizeof rid);
    initVulkan(hi);
    if (!g_shots) { loadCfg(); loadTunes(); if (dailyRoll()) saveCfg(); }   // a new day: yesterday's daily best goes
    if (g_shots) CreateDirectoryA("shots", 0);
    if (g_shots && !skyOnly) { musicReport(4, 0.85f, 0.6f, "hot", 46); musicReport(3, 0.2f, 0.1f, "calm", 30); }
    g_au.init(g_shots ? 0.0f : T_MASTER);
    titleRun(); g_state = ST_TITLE;
    LARGE_INTEGER fq, t0, t1; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&t0);
    float acc = 0, realT = 0, stateT = 0, simT = 0; const float STEP = 1.0f / 120;
    float pendFlip = 0, flipAt = -9; Input pend = {}; bool pendFire = false, pendJump = false, pendReload = false, fireLock = false, jumpLock = false;
    // --shots bookkeeping
    int shotN = 0; float shotT = 0; bool shotKill = false, shotAir = false, shotGore = false, shotScope = false, shotOver = false; int lastKills = 0; float killAt = -1;
    float fpsAcc = 0; int fpsN = 0; float logT = 0;
    auto shot = [&](const char* name) { char p[128]; snprintf(p, sizeof p, "shots\\%02d_%s.png", ++shotN, name); saveScreenshot(p); LOG("shot %s", p); };
    // --anim: the scenes. up: how high off the snow it starts; flags: 1 grab, 2 brake, 4 stomp, 8 look down, 16 fire the rifle just before, 32 hold the trigger, 64 charge a jump, 128 slowly
    struct Pose { const char* name; float up, vy, airIn, steer; int flags; float flip; int weapon; float reload, t; };
    static const Pose POSES[] = { { "drift_left", 6, 5, -1, 0, 0, 0, W_RIFLE, 0, 0.7f }, { "drift_right", 6, 5, 1, 0, 0, 0, W_MINI, 0, 0.7f }, { "drift_right_down", 6, 5, 1, 0, 8, 0, W_RIFLE, 0, 0.7f }, { "air_down", 6, 5, 0, 0, 8, 0, W_RIFLE, 0, 0.7f }, { "grab", 6, 5, 0, 0, 1, 0, W_RIFLE, 0, 0.7f },
        { "grab_down", 6, 5, 0, 0, 9, 0, W_RPG, 0, 0.7f }, { "flip", 7, 5, 0, 0, 8, 1, W_RIFLE, 0, 0.45f }, { "stomp_down", 9, 2, 0, 0, 12, 0, W_RIFLE, 0, 0.3f }, { "reach_down", 2.2f, 0, 0, 0, 8, 0, W_RIFLE, 0, 0.52f }, { "landed", 1.2f, -9, 0, 0, 8, 0, W_RIFLE, 0, 0.30f }, { "ground_down", 0, 0, 0, 0, 8, 0, W_RIFLE, 0, 0.6f }, { "carve_down", 0, 0, 0, -1, 136, 0, W_RIFLE, 0, 0.5f },
        { "brake_down", 0, 0, 0, 0, 10, 0, W_RIFLE, 0, 0.5f }, { "bolt", 0, 0, 0, 0, 16, 0, W_RIFLE, 0, 0.6f }, { "reload_rifle_a", 0, 0, 0, 0, 0, 0, W_RIFLE, 0.24f, 0.6f }, { "reload_rifle_b", 0, 0, 0, 0, 0, 0, W_RIFLE, 0.62f, 0.6f }, { "reload_rpg_a", 0, 0, 0, 0, 0, 0, W_RPG, 0.56f, 0.6f }, { "reload_rpg_b", 0, 0, 0, 0, 0, 0, W_RPG, 0.70f, 0.6f }, { "reload_mini", 0, 0, 0, 0, 0, 0, W_MINI, 0.60f, 0.6f }, { "saw", 0, 0, 0, 0, 32, 0, W_SAW, 0, 0.75f }, { "switch", 0, 0, 0, 0, 0, 0, W_FLAME, 0, 0.07f } };
    struct Them { int type, id, mode; float lean, air, wind, fol, slam, speed; }; struct Cast { const char* name; Them m[3]; float away, turn, y; };   // turn: how far round from the usual three-quarter view; y: how high to look
    static const Cast CAST[] = { { "them_carve", { { E_SKIER, 1, 0, 0.42f, 0, 0, 0, 0, 25 }, { E_BOARD, 2, 0, -0.42f, 0, 0, 0, 0, 25 }, { E_LOBBER, 3, 0, 0, 0, 0, 0, 0, 25 } }, 6 }, { "them_throw", { { E_SKIER, 1, 0, 0, 0, 0.04f, 0, 0, 20 }, { E_SKIER, 5, 0, 0, 0, 0, 0.24f, 0, 20 }, { E_SKIER, 2, 0, 0, 0, 0, 0.10f, 0, 20 } }, 5.5f },
        { "them_air", { { E_SKIER, 1, 0, 0.1f, 1, 0, 0, 0, 25 }, { E_LOBBER, 2, 0, 0, 1.2f, 0, 0, 0, 25 }, { E_BOARD, 3, 0, 0.2f, 1, 0, 0, 0, 25 } }, 6.5f }, { "them_charge", { { E_RAMMER, 1, 1, 0, 0, 0, 0, 0, 25 }, { E_RAMMER, 2, 2, 0, 0, 0, 0, 0, 30 }, { E_BLOCKER, 3, 0, 0, 0, 0, 0.12f, 0, 0 } }, 6 },
        { "them_sniper", { { E_SNIPER, 1, 1, 0, 0, 0, 0, 0, 0 }, { E_SNIPER, 2, 0, 0, 0, 0, 0, 0, 0 }, { E_BLOCKER, 3, 0, 0, 0, 0, 0, 0, 0 } }, 6 }, { "yeti_run", { { E_YETI, 1, 0, 0, 0, 0, 0, 0, 28 }, { -1 }, { -1 } }, 10 }, { "yeti_charge", { { E_YETI, 1, 2, 0, 0, 0, 0, 0, 30 }, { -1 }, { -1 } }, 11 }, { "yeti_leap", { { E_YETI, 1, 4, 0, 2.5f, 0, 0, 0, 20 }, { -1 }, { -1 } }, 13 },
        { "yeti_slam", { { E_YETI, 1, 0, 0, 0, 0, 0, 0.55f, 10 }, { -1 }, { -1 } }, 10 }, { "yeti_throw", { { E_YETI, 1, 0, 0, 0, 0.10f, 0, 0, 20 }, { -1 }, { -1 } }, 11 }, { "king_ride", { { E_KING, 1, 0, -0.3f, 0, 0, 0, 0, 30 }, { -1 }, { -1 } }, 9 }, { "king_throw", { { E_KING, 1, 0, 0, 0, 0, 0.35f, 0, 25 }, { -1 }, { -1 } }, 9 },
        { "rare_sled", { { E_SLED, 0, 0, 0, 0, 0, 0, 0, 25 }, { -1 }, { -1 } }, 5, 0, 1.0f }, { "rare_sled_throw", { { E_SLED, 1, 0, -0.3f, 0, 0.05f, 0, 0, 25 }, { -1 }, { -1 } }, 5, 1.5f, 1.0f }, { "rare_heli", { { E_HELI, 0, 0, 0, 2.5f, 0, 0, 0, 20 }, { -1 }, { -1 } }, 12, 0, 4.0f }, { "rare_heli_side", { { E_HELI, 0, 1, 0, 2.5f, 0, 0, 0, 20 }, { -1 }, { -1 } }, 13, 0.9f, 4.0f },
        { "rare_basher", { { E_GROOM, 0, 0, 0, 0, 0, 0, 0, 20 }, { -1 }, { -1 } }, 10, 0, 1.8f }, { "rare_basher_back", { { E_GROOM, 0, 0, 0, 0, 0.05f, 0, 0, 20 }, { -1 }, { -1 } }, 10, 2.0f, 1.8f }, { "rare_cat", { { E_CAT, 1, 0, 0, 0, 0, 0, 0, 25 }, { -1 }, { -1 } }, 3.4f, 0.5f, 0.7f }, { "rare_cat_crouch", { { E_CAT, 1, 1, 0, 0, 0, 0, 0, 5 }, { -1 }, { -1 } }, 3.2f, 0, 0.6f }, { "rare_cat_pounce", { { E_CAT, 1, 2, 0, 0.9f, 0, 0, 0, 25 }, { -1 }, { -1 } }, 3.8f, 0.4f, 1.3f }, { "rare_wolves", { { E_WOLF, 1, 0, 0, 0, 0, 0, 0, 25 }, { E_WOLF, 2, 2, 0, 0, 0, 0, 0, 18 }, { E_WOLF, 3, 1, 0, 0, 0, 0, 0, 5 } }, 4.2f, 0.4f, 0.7f } };
    const int NPOSE = sizeof POSES / sizeof POSES[0], NCAST = sizeof CAST / sizeof CAST[0], AI0 = rareOnly ? NPOSE + NCAST - 11 : -1; int ai = AI0; float aT = 0; Input animIn = {};
    // --fov: act: what happens half a second in. 0 nothing, 1 swap to `to`, 2 fire, 3 reload, 4 scope, 5 grab, 6 flip, 7 stomp, 8 carve the other way, 9 drift, 10 brake, 11 hold the trigger, 13 charge a jump, 14 carve. step 0: one moment through six lenses, else twelve frames that far apart
    struct Film { const char* name; int weapon, act, to; float up, vy, speed, pitch, at, step; };
    static const Film FILMS[] = { { "rifle", W_RIFLE, 0, 0, 0, 0, 27, -0.05f, 0.6f, 0 }, { "mini", W_MINI, 11, 0, 0, 0, 27, -0.05f, 1.9f, 0 }, { "rpg", W_RPG, 0, 0, 0, 0, 27, -0.05f, 0.6f, 0 }, { "flamer", W_FLAME, 11, 0, 0, 0, 27, -0.05f, 1.0f, 0 }, { "saw", W_SAW, 11, 0, 0, 0, 27, -0.05f, 1.2f, 0 }, { "shot", W_RIFLE, 2, 0, 0, 0, 27, -0.05f, 0.53f, 0 }, { "rocket", W_RPG, 2, 0, 0, 0, 27, -0.05f, 0.57f, 0 },
        { "bolt", W_RIFLE, 2, 0, 0, 0, 27, -0.05f, 0.66f, 0 }, { "reload", W_RIFLE, 3, 0, 0, 0, 27, -0.05f, 1.1f, 0 }, { "reload_rpg", W_RPG, 3, 0, 0, 0, 27, -0.05f, 1.2f, 0 }, { "reload_mini", W_MINI, 3, 0, 0, 0, 27, -0.05f, 1.5f, 0 }, { "ads_mini", W_MINI, 4, 0, 0, 0, 27, -0.05f, 0.9f, 0 }, { "ahead_air", W_RIFLE, 0, 0, 9, 4, 27, -0.05f, 0.6f, 0 }, { "down", W_RIFLE, 0, 0, 0, 0, 27, -1.0f, 0.6f, 0 }, { "straight_down", W_RIFLE, 0, 0, 0, 0, 27, -1.44f, 0.6f, 0 }, { "down_air", W_RIFLE, 0, 0, 9, 4, 27, -1.0f, 0.7f, 0 },
        { "drift", W_RIFLE, 9, 0, 9, 4, 27, -0.12f, 1.1f, 0 }, { "drift_down", W_RIFLE, 9, 0, 9, 4, 27, -0.9f, 1.1f, 0 }, { "carve", W_RIFLE, 14, 0, 0, 0, 27, -0.6f, 0.9f, 0 }, { "grab", W_RIFLE, 5, 0, 9, 4, 27, -0.12f, 1.0f, 0 }, { "grab_down", W_RPG, 5, 0, 9, 4, 27, -0.9f, 1.0f, 0 }, { "flip", W_RIFLE, 6, 0, 12, 5, 27, -0.12f, 0.85f, 0 }, { "brake_down", W_RIFLE, 10, 0, 0, 0, 20, -0.9f, 0.9f, 0 }, { "stomp", W_RIFLE, 7, 0, 12, 0, 27, -0.6f, 0.65f, 0 },
        { "film_shot", W_RIFLE, 2, 0, 0, 0, 27, -0.05f, 0.5f, 0.0334f }, { "film_swap_mini", W_RIFLE, 1, W_MINI, 0, 0, 27, -0.05f, 0.5f, 0.0334f }, { "film_swap_saw", W_RPG, 1, W_SAW, 0, 0, 27, -0.05f, 0.5f, 0.0334f }, { "film_swap_rifle", W_FLAME, 1, W_RIFLE, 0, 0, 27, -0.05f, 0.5f, 0.0334f }, { "film_swap_rpg", W_RIFLE, 1, W_RPG, 0, 0, 27, -0.05f, 0.5f, 0.0334f }, { "film_reload", W_RIFLE, 3, 0, 0, 0, 27, -0.05f, 0.52f, 0.10f }, { "film_reload_rpg", W_RPG, 3, 0, 0, 0, 27, -0.05f, 0.52f, 0.10f }, { "film_reload_mini", W_MINI, 3, 0, 0, 0, 27, -0.05f, 0.52f, 0.15f },
        { "film_mini", W_MINI, 11, 0, 0, 0, 27, -0.05f, 0.5f, 0.10f }, { "film_rocket", W_RPG, 2, 0, 0, 0, 27, -0.05f, 0.5f, 0.05f }, { "film_scope", W_RIFLE, 4, 0, 0, 0, 27, -0.05f, 0.5f, 0.0167f }, { "film_saw", W_SAW, 11, 0, 0, 0, 27, -0.05f, 0.5f, 0.0667f }, { "film_grab", W_RIFLE, 5, 0, 9, 4, 27, -0.25f, 0.5f, 0.0334f }, { "film_land", W_RIFLE, 0, 0, 2.5f, -3, 27, -0.35f, 0.2f, 0.05f }, { "film_carve", W_RIFLE, 8, 0, 0, 0, 27, -0.35f, 0.5f, 0.05f }, { "film_skate", W_RIFLE, 0, 0, 0, 0, 4, -0.35f, 0.5f, 0.10f }, { "film_charge", W_RIFLE, 13, 0, 0, 0, 27, -0.35f, 0.5f, 0.05f } };
    auto poseShot = [&](const char* name) { char p[128]; snprintf(p, sizeof p, "shots\\anim_%s.png", name); saveScreenshot(p); LOG("shot %s", p); };
    while (!g_quit) {
        MSG m; while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageA(&m); }
        QueryPerformanceCounter(&t1); float rdt = (float)((t1.QuadPart - t0.QuadPart) / (double)fq.QuadPart); t0 = t1; if (rdt > 0.05f) rdt = 0.05f;
        if (g_shots) rdt = 1.0f / 60;
        realT += rdt; stateT += rdt; fpsAcc += rdt; fpsN++;

        // ---- keys
        if (pressed(VK_F11)) toggleFullscreen();
        if (pressed('M')) { g_music = !g_music; saveCfg(); }
        if (pressed(VK_OEM_4)) { g_sens = tmax(0.1f, g_sens - 0.1f); saveCfg(); } if (pressed(VK_OEM_6)) { g_sens = tmin(5.0f, g_sens + 0.1f); saveCfg(); }
        bool tuneFrame = g_tuneOpen;
        if (!g_tuneOpen && !g_shots && (pressed(VK_TAB) || g_act == ACT_TUNE) && (g_state != ST_PLAY || !P.dead)) { g_tuneOpen = true; tuneFrame = true; g_tuneDrag = -1; }
        else if (g_tuneOpen) { tuneInput(); if (g_runTuned) g_goalsOn = false; }   // (a run you've moved the sliders in earns nothing)
        // what was picked in a menu last frame
        const int act = g_act; g_act = ACT_NONE; auto go = [&](int st) { g_state = st; stateT = 0; g_screen = SC_MAIN; };
        if (act == ACT_FULL) toggleFullscreen(); if (act == ACT_QUIT) g_quit = true; if (act == ACT_RESUME) go(ST_PLAY);
        if (act == ACT_START) { startRun(false); go(ST_PLAY); g_au.ui(S_START, 0.6f); pendFire = false; }
        if (act == ACT_RESTART) { endRun(); const Earned e = ER; startRun(false); go(ST_PLAY); g_au.ui(S_START, 0.6f);   // no screen for this one, so what the last run earned is said on the way out of the gate
            if (e.on) { char t[80]; if (!g_unlockAll) for (int l = e.lvl0 + 1; l <= e.lvl1 && l <= TOPLVL; l++) { const Unlock& u = UNLOCKS[l - 2]; if (u.slot == U_GUN) snprintf(t, sizeof t, "LEVEL %d: %s (%d)", l, unlockName(l - 2), u.item + 1); else snprintf(t, sizeof t, "LEVEL %d: %s", l, unlockName(l - 2)); popup(t, C_GOLD, 1); } snprintf(t, sizeof t, "LAST RUN: +%d XP", e.total); popup(t, C_GOLD, 1); } }
        if (act == ACT_TITLE) { if (g_state == ST_PAUSE) { bank(); endRun(); g_selOver = 0; go(ST_OVER); } else { titleRun(); go(ST_TITLE); } }
        if (!tuneFrame && !act && g_state == ST_PLAY && pressed(VK_ESCAPE) && !P.dead && !g_shots) { g_selPause = 0; go(ST_PAUSE); }
        bool playing = g_state == ST_PLAY;
        // a boss dropped a perk: once his slow-mo has played out, everything stops while you pick
        bool perkFrame = g_perkOpen;
        if (playing && g_perkPending && !g_perkOpen && !P.dead && g_bullet <= 0 && !g_tuneOpen) { g_perkPending = false; if (rollPerks() > 0) { g_perkOpen = perkFrame = true; g_perkT = 0; } }
        if (g_perkOpen && playing && !g_tuneOpen) {
            g_perkT += rdt; int pick = -1;
            if (g_shots) { if (g_perkT > 0.6f) pick = 0; }
            else if (g_perkT > 0.35f) {   // a beat before it takes a key, so a shot you were already firing doesn't pick for you
                for (int i = 0; i < 3; i++) if (pressed('1' + i) && g_perkOffer[i] >= 0) pick = i;
                if (pressed(VK_LBUTTON)) { float mx, my; tuneMouse(mx, my);
                    for (int i = 0; i < 3; i++) { float x = PK_CX0 + i * (PK_CW + PK_CGAP); if (g_perkOffer[i] >= 0 && mx >= x && mx <= x + PK_CW && my >= PK_CY && my <= PK_CY + PK_CH) pick = i; } }
            }
            if (pick >= 0) { takePerk(g_perkOffer[pick]); g_perkOpen = false; fireLock = true; pendFire = false; }
        }
        if (playing && stateT == 0) { fireLock = jumpLock = true; pendFire = pendJump = false; pendFlip = 0; }   // a run just started (or restarted)
        if (!g_shots) checkFocus();
        setCapture(playing && !g_shots && g_focus && !g_tuneOpen && !g_perkOpen); holdCapture();
        if (g_state == ST_PLAY && !g_focus && !g_shots && !g_tuneOpen) { g_selPause = 0; g_screen = SC_MAIN; g_state = ST_PAUSE; stateT = 0; }

        // ---- input for the sim
        Cam cam = makeCam(realT);
        Input in = {}; bool fireHeld = false;
        if (playing && !g_shots && (tuneFrame || perkFrame)) { /* the settings (or perk) screen has the mouse and keys */ }
        else if (playing && !g_shots) {
            bool air = !P.ground;
            float steer = (g_down['D'] ? 1.0f : 0.0f) - (g_down['A'] ? 1.0f : 0.0f);
            if (air) in.airIn = steer; else in.steer = steer;
            in.push = (g_down['W'] ? 1.0f : 0.0f) - (g_down['S'] ? 1.0f : 0.0f); if (!air) in.brake = g_down['S'];   // a bit faster, a bit slower; on the snow S brakes
            in.grab = g_down[VK_SHIFT]; in.scope = g_down[VK_RBUTTON];
            // the click (or space) that started the run doesn't count: nothing fires or jumps until it has been let go
            if (fireLock && !g_down[VK_LBUTTON]) fireLock = false; if (jumpLock && !g_down[VK_SPACE]) jumpLock = false;
            if (!jumpLock) { if (pressed(VK_SPACE)) pendJump = true; in.jumpHeld = g_down[VK_SPACE]; } in.charge = true; if (!fireLock && pressed(VK_LBUTTON)) pendFire = true; if (pressed('R')) pendReload = true;
            fireHeld = !fireLock && g_down[VK_LBUTTON];
            if (!P.dead) {
                float k = 0.0022f * g_sens * (cam.fov / 80.0f);
                P.lookYaw = wrapAngle(P.lookYaw + g_mdx * k); P.lookPitch = clampf(P.lookPitch - g_mdy * k, -1.45f, 1.45f);
                if (P.zoom > 0.5f && P.weapon == W_RIFLE && g_wheel) g_zoomFov = clampf(g_zoomFov - g_wheel * 3, 8, 34);
                else if (g_wheel && air && P.crashT <= 0 && (P.airT > 0.12f || g_playT - g_jumpAt < 0.4f)) { pendFlip -= (float)g_wheel; flipAt = realT; }   // in the air it flips you: up is forwards, down is backwards (the little hops off bumps don't count)
                else if (g_wheel && realT - flipAt < 0.35f) flipAt = realT;   // still spinning it as you touch down: that's not a new gun
                else if (g_wheel) {   // the wheel skips weapons that are bone dry
                    int w = P.weapon, step = g_wheel > 0 ? W_COUNT - 1 : 1;
                    for (int i = 0; i < W_COUNT; i++) { w = (w + step) % W_COUNT; if (weaponOpen(w) && !(outOf(w) && P.mag[w] <= 0)) break; }
                    selectWeapon(w);
                }
                for (int i = 0; i < W_COUNT; i++) if (pressed('1' + i)) selectWeapon(i);
                if (pressed('Q')) selectWeapon(P.lastWeapon);
            }
        } else if (g_state == ST_TITLE || (playing && g_shots)) {
            in = autopilot(rdt, !(g_shots && playing && (g_playT < 2.5f || rareOnly || hazOnly || foeOnly)), cam);
            if (animOnly && playing) { in = animIn; if (fovOnly) { if (in.fire) pendFire = true; } else if (ai >= 0 && ai < NPOSE) { const Pose& p = POSES[ai]; const float a = g_playT - aT; in.fire = (p.flags & 32) != 0; if ((p.flags & 16) && a > p.t - 0.20f && P.boltT <= 0) in.fire = true; if (in.fire) pendFire = true; } }
            else if (g_shots && playing) { float pt = g_playT; in.scope = P.weapon == W_RIFLE && ((pt > 32.2f && pt < 33.4f) || (killAt > 0 && g_playT - killAt < 0.5f && !shotScope)); if (in.fire) pendFire = true; }
            else if (in.fire) pendFire = true;
            fireHeld = in.fire;
            if (g_state == ST_TITLE) in.scope = false;
        }
        // ---- simulate (hitstops and the death slow-down bend time)
        float scale = 1;
        if (g_hitstop > 0) { g_hitstop -= rdt / tmax(T_HITSTOP, 0.01f); scale = T_HITSTOP > 0.01f ? 0.05f : 1.0f; }
        if ((g_tuneOpen || g_perkOpen) && g_state == ST_PLAY) scale = 0;   // the settings screen (and picking a perk) freezes the run
        if (P.dead) scale = tmin(scale, P.deadT < 1.4f ? 0.35f : 1.0f);
        if (g_bullet > 0) { g_bullet -= rdt; scale = tmin(scale, 0.3f + 0.7f * smooth(0, 0.25f, -g_bullet + 0.25f)); }   // special-kill slow-mo, easing back out
        g_bannerT += rdt;
        bool simulate = !g_portrait && !g_freeze && (g_state == ST_PLAY || g_state == ST_TITLE || (g_state == ST_OVER && P.dead));   // (a run you ended yourself just stops where it was)
        if (simulate) {
            dayStep(rdt * scale); acc += rdt * scale; int steps = 0;
            while (acc >= STEP && steps < 12) {
                acc -= STEP; steps++; simT += STEP;
                Input s = in; s.jump = pendJump; s.reload = pendReload; s.notch = pendFlip; pendFlip = 0; pendJump = pendReload = false;
                if (g_state == ST_OVER) { s = Input(); }
                if (g_state == ST_TITLE) { g_god = true; } else g_god = g_shots;
                Cam c2 = makeCam(realT);
                weaponStep(c2, pendFire, fireHeld, STEP);
                updatePlayer(STEP, s); animPlayer(STEP, s);
                if (!g_attract || g_state == ST_TITLE) updateEnemies(STEP);
                updateBalls(STEP); updateRockets(STEP); updateEvents(STEP); updateHazards(STEP); updateFelled(STEP); updateFx(STEP);
                if (g_state == ST_PLAY) { g_playT += STEP; if (!P.dead) goalStep(); }
            }
            if (pendFire && (P.boltT > 0.2f || P.reloadT > 0)) pendFire = false;
            if (acc > STEP * 4) acc = 0;
        }
        g_shake = tmax(0.0f, g_shake - rdt * 2.5f); g_red = tmax(0.0f, g_red - rdt * 1.6f); g_white = tmax(0.0f, g_white - rdt * 1.5f); g_hitmark -= rdt; g_headmark -= rdt;
        g_fovKick *= expf(-rdt * 2.6f); g_rush = tmax(0.0f, g_rush - rdt * 0.7f); g_dip *= expf(-rdt * 7.5f);
        if (g_state == ST_PLAY && P.dead && P.deadT > 2.0f) {
            g_state = ST_OVER; stateT = 0; g_screen = SC_MAIN; g_selOver = 0; bank();
            endRun();
            LOG("run over: score %lld, %d m, %d kills", S.total, (int)(P.pos.z - P.startZ), S.kills);
        }
        // ---- audio state
        {
            float sp = len(P.vel); g_au.speed = clampf(sp / 40, 0, 1); g_au.carve = P.carve; g_au.onGround = P.ground && !P.grind && P.crashT <= 0 ? 1.0f : 0.0f;
            int near_n = 0; for (auto& e : EN) near_n += len(e.pos - P.pos) < 70; float distKm = (P.pos.z - P.startZ) / 1000.0f;
            // excitement: the faster you go and the bigger your score and combo, the harder the music goes
            float spdK = smooth(8, tmax(T_MUSSPEEDREF, 9.0f), sp);
            float scoreK = clampf(0.55f * tmin(1.0f, S.mult / 12.0f) + 0.45f * clampf(log10f((float)(S.total + S.pending * tmax(S.mult, 1)) + 1) / 5.0f, 0, 1), 0, 1);
            float excite = clampf(T_MUSBASE + T_MUSSPEED * spdK + T_MUSSCORE * scoreK + T_MUSENEMY * near_n, 0, 1.2f);
            if (P.dead || g_state == ST_OVER) excite *= 0.3f;
            // until you start a fight it's just pads and a soft lead; the first shot crashes it into the drop
            bool calm = T_MUSCALMON > 0.5f && (g_state == ST_TITLE || (g_state == ST_PLAY && !g_atWar && !P.dead));
            float warK = T_MUSCALMON > 0.5f ? g_war : 1.0f;
            g_au.jungle.calm = calm ? 1.0f : 0.0f;
            g_au.jungle.intensity = g_state == ST_TITLE ? 0.1f : tmin(1.0f, excite * (0.25f + 0.75f * warK));
            g_au.jungle.threat = g_state == ST_TITLE ? 0.0f : clampf(tmax(runProg() * T_MUSTHREAT, (excite - 0.35f) * 1.2f), 0, 1) * warK;
            g_au.jungle.tempoPush = g_state == ST_TITLE ? 0.0f : T_MUSTEMPO * clampf((excite - 0.2f) / 0.8f, 0, 1) * warK;
            g_au.jungle.react = T_MUSREACT;
            g_au.jungle.muffle = g_state == ST_PAUSE || g_tuneOpen || g_perkOpen ? 0.8f : (P.dead || g_state == ST_OVER) ? 0.9f
                : tmax(P.zoom * 0.45f, g_state == ST_PLAY ? 0.4f * clampf(1 - P.hp / (MAXHP * 0.3f), 0, 1) : 0.0f);   // low on health: the world goes dull
            { bool bossUp = false; for (auto& e : EN) if (e.alive && isBoss(e.type)) bossUp = true; g_au.jungle.boss = bossUp && g_atWar && g_state == ST_PLAY ? 1.0f : 0.0f; }
            g_au.jungle.tapeTarget = g_state != ST_TITLE && (P.dead || g_state == ST_OVER) ? 0.0f : 1.0f;   // death winds the tape down
            g_au.duckAmt = T_MUSDUCK; g_au.cave = g_state == ST_TITLE ? 0.0f : g_caveK;
            { static float cv = 1; cv += ((calm ? T_MUSCALMVOL : 1.0f) - cv) * tmin(1.0f, rdt * (calm ? 0.5f : 6.0f));
              g_au.musicVol = g_music ? (g_state == ST_TITLE ? 0.5f : 0.55f) * T_MUSVOL / 0.55f * cv : 0.0f; }
            g_au.sfxMul = (g_state == ST_TITLE ? 0.3f : 1.0f) * T_SFXVOL; g_au.windVol = (g_state == ST_PLAY && !g_tuneOpen && !P.dead) ? T_WINDVOL * (1 + 1.2f * g_storm) * (1 - 0.45f * g_caveK) : g_state == ST_TITLE && !g_tuneOpen ? T_WINDVOL * 0.35f : 0.0f; g_au.volume = g_shots ? 0.0f : T_MASTER;
            // big jumps in excitement crash into the drop
            { static float lastEx = 0, cd = 0; cd -= rdt; if (g_state == ST_PLAY && g_atWar && excite > 0.75f && lastEx <= 0.75f && cd <= 0) { g_au.jungle.sting = true; cd = 16; } lastEx = excite; }
        }
        // ---- draw
        LARGE_INTEGER tb0, tb1; QueryPerformanceCounter(&tb0);
        g_wv.clear(); g_uv.clear(); g_segs.clear(); g_uiAlpha = 1;
        cam = makeCam(realT);
        { float hf = atanf(tanf(cam.fov * PI / 360) * (float)SW / SH); g_cullCos = cosf(tmin(1.5f, hf + 0.25f)); }
        envBegin(realT); const vec3 noFog = V(0, 0, 0);   // (fog takes its colour from the sky behind it, in the shader)
        WorldPC pc = camPC(cam, noFog, FOGK); pc.extra[1] = MT.rock.x; pc.extra[3] = MT.rock.z;   // (what colour the bare rock is)
        beginSeg(pc, true); drawWorld(cam, realT, rdt); endSeg();
        if (g_state != ST_TITLE && !g_portrait) { Cam vc = cam; vc.zn = 0.02f; vc.eye = V(0, 0, 0); vc.fov = g_gunFov;   // built round the origin: 20 km down the run a float can't place a scope lens to the millimetre
            WorldPC gp = camPC(vc, noFog, FOGK); gp.extra[0] = cam.eye.x; gp.extra[2] = cam.eye.z;   // (where it really is, for the shadows of the clouds)
            beginSeg(gp, true); const size_t g0 = g_wv.size(); drawGun(vc); if (caveIn(cam.eye.z)) for (size_t i = g0; i < g_wv.size(); i++) g_wv[i].lk |= K_CAVE << 4; endSeg(); }
        envEnd(cam);
        g_texts.clear(); g_textLog = g_shots;
        if (g_state == ST_PLAY && !g_portrait && !fovOnly) { drawHUD(pc, cam, realT); if (!g_perkOpen && !g_tuneOpen && !P.dead && (!g_shots || (foeOnly && !animOnly))) { lessonStep(pc, rdt); drawLesson(realT); } if (!g_perkOpen && !g_tuneOpen && !P.dead && (!g_shots || menuOnly)) { hintStep(rdt); drawHint(); goalIntro(); } }
        if (g_perkOpen && g_state == ST_PLAY) drawPerks(g_perkT);
        menuFrame(!g_shots && !tuneFrame && !g_tuneOpen && g_focus && stateT > 0.05f && g_state != ST_PLAY);   // (not in the frame it came up: the key that did that isn't for the menu)
        drawMenus(realT, stateT);
        if (g_textLog) { textCheck(); g_textLog = false; }
        if (g_tuneOpen) drawTune();
        float sp = len(P.vel);
        g_post[0] = clampf((g_red + (P.hp < 30 && g_state == ST_PLAY ? 0.25f + 0.15f * sinf(realT * 6) : 0)) * T_FLASH, 0, 1); g_post[1] = clampf(g_white * T_FLASH, 0, 1); g_post[2] = (0.35f + P.zoom * 0.2f) * T_VIGNETTE;
        g_post[3] = g_state == ST_PLAY ? clampf(clampf(tmax((sp - 20) / 18, g_rush), 0, 1) * (1 - P.zoom) * T_SMEAR, 0, 2) : 0;
        QueryPerformanceCounter(&tb1); static float buildMs = 0; buildMs = buildMs * 0.95f + 0.05f * (float)((tb1.QuadPart - tb0.QuadPart) * 1000.0 / fq.QuadPart);
        renderFrame();
        if (g_shots && logT == 0) LOG("  frame build %.2f ms", buildMs);

        // ---- --shots: an autopiloted run that photographs itself
        if (g_shots) {
            logT += rdt;
            if (logT > 3) { logT = 0; LOG("t %.1f state %d pos %.0f %.0f %.0f speed %.1f ground %d enemies %d balls %d gibs %d parts %d kills %d score %lld hp %.0f verts %d fps %.0f", realT, g_state, P.pos.x, P.pos.y, P.pos.z, sp, P.ground, (int)EN.size(), (int)BALLS.size(), (int)GIBS.size(), (int)PARTS.size(), S.kills, S.total, P.hp, (int)g_wv.size(), fpsN / tmax(fpsAcc, 1e-3f)); fpsAcc = 0; fpsN = 0; }
            shotT += rdt;
            if (hazOnly) {   // the tour of the mountains: go to a hazard, let it happen, take the picture
                struct HStop { int mtn, kind; float back, yaw, pitch, at, hour, speed; int what; const char* name; };   // back: metres above the middle of it. what: 1 bridge already down, 2 a train now, 3 rivals posing, 4 a contest, 5 an avalanche, 6 the title, 7 the gear screen
                static const HStop HS[] = { { 0, 0, 0, 0, 0.06f, 0.3f, 0, 26, 0, "volcano_asleep" }, { 0, 0, 0, 0, 0.10f, 7.5f, 0, 24, 11, "volcano_day" }, { 0, 0, 0, 0, 0.10f, 9.0f, 22.5f, 24, 11, "volcano_night" }, { 0, 0, 0, 0, 0.06f, 6.5f, 17.4f, 14, 11, "volcano_sunset" }, { 0, 0, 0, 0, -0.22f, 0.55f, 0, 20, 12, "lava_pits" }, { 0, 0, 0, 0, -0.22f, 0.55f, 22.5f, 20, 12, "lava_pits_night" }, { 0, 0, 0, 0, -0.16f, 2.9f, 0, 0, 13, "lava_stream" }, { 0, 0, 0, 0, -0.16f, 2.9f, 22.5f, 0, 13, "lava_stream_night" }, { 0, H_CAVE, 118, 0, 0.0f, 0.2f, 0, 24, 14, "lava_cave_mouth" }, { 0, H_CAVE, 62, 0, 0.0f, 0.3f, 0, 24, 14, "lava_cave" }, { 0, H_CAVE, 20, 0, 0.05f, 0.3f, 0, 24, 14, "lava_cave_in" }, { 5, H_CAVE, 100, 0, 0.03f, 0.3f, 0, 24, 14, "lava_chamber" }, { 5, H_CAVE, 175, 0, 0.0f, 0.3f, 0, 24, 14, "lava_chamber_seam" }, { 5, H_CAVE, 455, 0, 0.0f, 0.2f, 0, 24, 0, "hollow_mouth" }, { 5, H_CAVE, 330, 0, 0.03f, 0.2f, 0, 26, 0, "hollow_hall" }, { 5, H_CAVE, 85, 0, 0.10f, 0.2f, 0, 26, 0, "hollow_cathedral" }, { 5, H_CAVE, 24, 0, 0.75f, 0.2f, 0, 20, 0, "hollow_hole" }, { 5, H_CAVE, 60, 0, 0.30f, 0.2f, 23.0f, 24, 0, "hollow_night" }, { 5, H_CAVE, -240, 0, 0.0f, 0.2f, 0, 26, 0, "hollow_pipe" }, { 5, H_CAVE, -520, 0, 0.0f, 0.2f, 0, 26, 0, "hollow_river" }, { 5, H_CAVE, -780, 0, 0.0f, 0.2f, 0, 26, 0, "hollow_deep" }, { 5, H_CAVE, 60, 0, 0.08f, 0.35f, 0, 24, 10, "hollow_drop" }, { 5, 0, 0, 0, 0, 3.0f, 0, 0, 6, "title_hollow" }, { 0, H_CAVE, 165, 0, -0.06f, 0.2f, 0, 26, 0, "cave_far" }, { 0, H_CAVE, 108, 0, 0.0f, 0.15f, 0, 22, 0, "cave_mouth" }, { 0, H_CAVE, 66, 0, -0.02f, 0.15f, 0, 24, 0, "cave_inside" }, { 0, H_CAVE, 40, 0, 0.05f, 0.15f, 0, 24, 0, "cave_hall" }, { 0, H_CAVE, -42, 0, -0.03f, 0.2f, 0, 24, 0, "cave_exit" }, { 2, H_CAVE, -96, 180, 0.12f, 0.15f, 0, 8, 0, "cave_behind" }, { 4, H_CAVE, 46, 0, 0.02f, 0.2f, 23.0f, 24, 0, "cave_night" }, { 0, H_CAVE, 60, 0, 0.12f, 1.3f, 0, 24, 8, "cave_icicle" }, { 1, H_CAVE, 40, 0, 0.0f, 0.9f, 0, 24, 9, "cave_fight" },
                    { 1, H_BRIDGE, 52, 0, -0.10f, 0.2f, 0, 26, 0, "haz_bridge" }, { 1, H_BRIDGE, 24, 180, -0.12f, 1.45f, 0, 25, 0, "haz_bridge_falling" }, { 1, H_BRIDGE, 32, 0, -0.16f, 0.1f, 0, 8, 1, "haz_bridge_gone" }, { 2, H_LAKE, 82, 0, -0.12f, 0.2f, 0, 26, 0, "haz_lake" }, { 2, H_LAKE, 40, 180, -0.25f, 2.6f, 0, 26, 0, "haz_lake_behind" },
                    { 3, H_RAIL, 34, 0, -0.04f, 0.5f, 0, 9, 2, "haz_train" }, { 3, H_RAIL, 60, 0, -0.04f, 0.4f, 21.5f, 9, 2, "haz_train_night" }, { 3, H_RAIL, 14, 50, 0.0f, 0.3f, 0, 3, 2, "haz_train_close" }, { 0, 0, 0, 0, -0.03f, 0.8f, 0, 28, 0, "mtn_whitepine" }, { 1, 0, 0, 0, -0.03f, 0.8f, 0, 28, 0, "mtn_brokenback" }, { 2, 0, 0, 0, -0.03f, 0.8f, 0, 28, 0, "mtn_glasswater" }, { 3, 0, 0, 0, -0.03f, 0.8f, 0, 28, 0, "mtn_ironpass" }, { 4, 0, 0, 0, -0.03f, 0.8f, 0, 28, 0, "mtn_widowmaker" },
                    { 4, 0, 0, 180, 0.05f, 0.9f, 0, 28, 5, "mtn_avalanche" }, { 0, 0, 0, 0, 0, 0.1f, 13, 0, 3, "rival_poses" }, { 0, 0, 0, 0, -0.05f, 5.0f, 13, 28, 4, "rival_run" }, { 0, 0, 0, 0, -0.05f, 8.0f, 13, 28, 4, "rival_run2" }, { 2, 0, 0, 0, 0, 3.0f, 0, 0, 6, "title_glasswater" }, { 3, 0, 0, 0, 0, 5.5f, 0, 0, 6, "title_ironpass" }, { 0, 0, 0, 0, 0, 2.0f, 0, 0, 19, "menu_title" }, { 4, 0, 0, 0, 0, 2.0f, 0, 0, 20, "menu_locked" }, { 0, 0, 0, 0, 0, 0.5f, 0, 0, 21, "menu_gear" }, { 0, 0, 0, 0, 0, 0.5f, 0, 0, 22, "menu_pass" }, { 0, 0, 0, 0, 0, 0.5f, 0, 0, 23, "menu_options" }, { 0, 0, 0, 0, 0, 0.5f, 0, 0, 24, "menu_how" }, { 0, 0, 0, 0, -0.05f, 2.0f, 0, 26, 25, "menu_goals" }, { 0, 0, 0, 0, -0.05f, 0.4f, 0, 26, 26, "menu_pause" }, { 0, 0, 0, 0, -0.05f, 2.6f, 0, 26, 27, "menu_over" }, { 0, 0, 0, 0, 0, 2.0f, 0, 0, 28, "menu_new" }, { 0, 0, 0, 0, -0.05f, 1.6f, 0, 26, 29, "menu_hint" }, { 0, 0, 0, 0, 0, 0.5f, 0, 0, 30, "menu_more" },
                    { 0, 0, 0, 0, -0.05f, 0.02f, 13, 26, 31, "say_a" }, { 0, 0, 0, 0, -0.05f, 0.10f, 13, 26, 31, "say_b" }, { 0, 0, 0, 0, -0.05f, 0.5f, 13, 26, 31, "say_c" }, { 0, 0, 0, 0, -0.05f, 1.25f, 13, 26, 31, "say_d" }, { 0, 0, 0, 0, -0.05f, 2.4f, 13, 26, 31, "say_e" }, { 0, 0, 0, 0, -0.05f, 9.0f, 13, 26, 31, "say_f" } };   // 31: everything talking at once   // 19 on: the menus, staged by stageMenu
                static int hi_ = -1; static float ht = 0; ht += rdt; const int NH = sizeof HS / sizeof HS[0];
                if (hi_ >= 0 && ht > HS[hi_].at) { shot(HS[hi_].name); LOG("  %s z %.0f, %d rivals, bridge front %.0f, train %.0f, holes %d", MT.name, P.pos.z, g_rivalN, g_brFront, TRN.x, (int)HOLES.size()); ht = 1e9f; }
                if (hi_ < 0 || ht > 1e8f) {
                    do hi_++; while (hi_ < NH && menuOnly && HS[hi_].what < 19);
                    if (hi_ >= NH) { LOG("shots done"); break; } ht = 0; const HStop& h = HS[hi_]; g_portrait = false; g_mtn = h.mtn; g_screen = SC_MAIN; if (h.what >= 19) stageMenu(h.what); if (h.what == 6 || (h.what >= 19 && h.what <= 24) || h.what == 28 || h.what == 30) { if (h.what == 30) { g_screen = SC_OPT; g_optMore = true; } else if (h.what >= 21 && h.what <= 24) g_screen = SC_GEAR + h.what - 21; titleRun(); g_state = ST_TITLE; continue; }
                    startRun(false); g_state = ST_PLAY; stateT = 1; g_seed = 4021; clearCaches(); g_spawnT = g_rareT = g_evT = g_nextBossT = g_rivalT = 1e9f; if (h.hour > 0) setHour(h.hour);
                    float z = 940; int k = 2; if (h.kind) { for (k = 2; k < 2000 && (siteOf(k).kind != h.kind || (h.what == 14) != siteOf(k).lava); k++) {} z = siteOf(k).z - h.back; } P.pos = V(pathX(z), 0, z); P.pos.y = groundH(P.pos.x, z); P.lastZ = z; P.startZ = 0; P.heading = atan2f(pathX(z + 10) - pathX(z), 10); P.vel = V(sinf(P.heading), 0, cosf(P.heading)) * h.speed;
                    P.lookYaw = P.lookPitch = 0; if (h.what == 1) g_brGone.push_back(k); if (h.what == 2) { startTrain(siteOf(k), 0); TRN.dir = 1; TRN.x = siteOf(k).hw * 0.45f; } if (h.what == 5) { startEvent(EV_AVAL); HV.z = P.pos.z - 55; } if (h.what == 4) g_rivalT = 0;
                    if (h.what == 26) { g_perk[0] = 1; g_perk[2] = 2; g_goal[2].n = 61000; g_state = ST_PAUSE; }
                    if (h.what == 27) { P.startZ = P.pos.z - 7340; g_playT = 412; S.total = 1284300; S.kills = 96; S.heads = 31; S.shots = 210; S.hits = 122; S.bestStreak = 14; S.bestCombo = 48200; S.tricks = 27; g_gatesHit = 11; g_grindM = 186; g_runSpeedMax = 44; g_goal[1].done = g_goal[2].done = true; g_goalsOn = true; const int m0 = medalOf(mtnBest(0)); curBest() = S.total; g_newBest = true; finishProgress(m0); P.dead = true; g_state = ST_OVER; stateT = 0; }
                    if (h.what == 31) { g_unlockAll = true; g_god = true; g_atWar = true; g_warT = 0; P.startZ = P.pos.z - 7340; S.total = 1284300; S.streak = 14; for (int i = 0; i < PK_COUNT; i++) g_perk[i] = 2; g_perkAt = 0; g_gunIce = 6; g_stolen = W_RPG; g_clings = 2; startEvent(EV_AVAL); HV.z = P.pos.z - 25; spawnRival(); spawnFoe(F_LIFTOP); banner(bossTitle(EN.back()), V(0.75f, 0.88f, 1.0f), "A BOSS HAS COME FOR YOU"); for (int i = 0; i < 5; i++) spawnEnemy();
                        special("ROCKET IN MID-AIR", 1500, 2, C_GOLD); event("HEADSHOT", 300, C_GOLD); event("LONG SHOT", 250, C_CYAN); event("DOUBLE", 400, C_WHITE); event("SKIER DOWN", 100, C_WHITE); event("SKIER DOWN", 100, C_WHITE); popup("NO DAMAGE: SHOOT THE LEGS", C_WEAK, 1); popup("JUMP!", C_CYAN, 2); foeHello(F_SHIELD); }
                    if (h.what == 11) startEvent(EV_VOLC); if (h.what >= 12 && h.what <= 13) { g_volcK = g_volcFlow = g_volcAsh = 1; }
                    if (h.what == 12) for (int i = 0; i < 6; i++) { const float pz = z + 17 + i * 8.5f, px = pathX(pz) + (i & 1 ? 1.0f : -1.0f) * (2.5f + i * 0.9f); addPool(V(px, 0, pz), 1.5f + 0.25f * (i % 4)); POOLS.back().t = i == 4 ? POOLS.back().life * 0.8f : 3.0f; }
                    if (h.what == 13) { addFlow(z + 44, -1); addFlow(z + 82, 1); }
                    if (h.what == 10) for (int i = 0; i < 7; i++) spawnEnemy();
                    if (h.what == 9) for (int i = 0; i < 4; i++) { spawnEnemy(E_SKIER); Enemy& e = EN.back(); const float ez = z + 12 + i * 7; e.pos = V(pathX(ez) + (i & 1 ? 4.0f : -4.0f), 0, ez); e.pos.y = groundH(e.pos.x, ez); e.vel = P.vel; }
                    if (h.what == 3) { g_portrait = true; const float yaw = P.heading + 2.4f; const vec3 o = P.pos, f = V(sinf(yaw), 0, cosf(yaw)), r = V(f.z, 0, -f.x); vec3 mid = o + f * 6.5f; mid.y = groundH(mid.x, mid.z) + 2.0f; static const float FL[3] = { 2.3f, 0, -0.9f }, SPN[3] = { 0, 2.2f, 0.6f }; for (int i = 0; i < 3; i++) { g_rivalN = i; spawnRival(); Enemy& e = EN.back(); e.pos = mid + r * ((i - 1) * 2.5f) - V(0, i == 1 ? 1.9f : 0.9f, 0); e.heading = yaw + PI + 0.7f; e.vel = V(sinf(e.heading), 0, cosf(e.heading)) * 25.0f; e.air = true; e.grab = i == 2; for (int q = 0; q < 200; q++) { e.pos.y += 0; animEnemy(e, 1.0f / 120); } e.an.cr.x = i == 1 ? 0.12f : 0.36f; e.flip = FL[i]; e.spin = SPN[i]; } Cam& c = g_portraitCam; c = Cam(); c.eye = o + V(0, 1.5f, 0); c.f = norm(mid - c.eye); c.r = norm(cross(V(0, 1, 0), c.f)); c.u = cross(c.f, c.r); c.fov = 62; c.zn = 0.05f; c.zf = 1300; g_con.on = false; } }
                if (g_state == ST_PLAY) { const HStop& h = HS[hi_]; P.zoom = 0; g_bannerT = h.what == 4 ? g_bannerT : 9; g_zoneT = 9; if (h.what == 4 && g_con.on) { Enemy* rv = 0; for (auto& e : EN) if (e.type == E_RIVAL) rv = &e; if (rv) { const vec3 dd = rv->pos + V(0, 1, 0) - (P.pos + V(0, 1.6f, 0)); P.lookYaw = wrapAngle(atan2f(dd.x, dd.z) - P.heading); P.lookPitch = P.ground ? asinf(clampf(dd.y / tmax(1.0f, len(dd)), -1, 1)) : -0.05f; } } else { P.lookYaw = wrapAngle(h.yaw * PI / 180 - (h.yaw > 90 ? P.heading : 0)); P.lookPitch = h.pitch; } }
                g_keys.clear(); continue;
            }
            if (g_state == ST_TITLE && realT > 2.5f && shotN == 0) { shot("title"); startRun(false); g_state = ST_PLAY; stateT = 0; g_evT = g_rareT = g_rivalT = 1e9f; }   // (events and rare ones have a tour of their own)
            // the tour of the day: the same mountain at eleven times, with the clock held still for each
            static int tour = -1; static float tourT = 0; static bool tourSnap = false, tourDone = false;
            // --fov: every pose looked at through six lenses, then the moves as strips of film. Nothing may stretch, show a cut end or come loose
            if (fovOnly && g_state == ST_PLAY) {
                static const float LENS[6] = { 50, 70, 90, 115, 140, 165 }; static int si = -1, tile = 0, bad = 0; static float t0 = 0; static bool strip = false; static float worst = -9;
                EN.clear(); BALLS.clear(); POPS.clear(); g_bannerT = 9; g_zoneT = 9; P.crashT = 0; const float a = g_playT - t0; bool next = si < 0; g_atWar = true;
                if (si >= 0) {
                    const Film& f = FILMS[si]; P.lookYaw = 0; P.lookPitch = f.pitch;
                    if (f.act == 6) P.flip = tmax(0.0f, a - 0.5f) * 6.5f; worst = tmax(worst, g_armShow);
                    if (f.step <= 0) { if (g_freeze) { saveScreenshot(0, tile++); if (tile == 6) next = true; else g_fovTest = LENS[tile]; } else if (a >= f.at) { g_freeze = true; g_fovTest = LENS[0]; } }
                    else if (tile < 12 && a >= f.at + tile * f.step - 0.004f) { saveScreenshot(0, tile++); if (tile == 12) next = true; }
                    if (next) { char p[128]; snprintf(p, sizeof p, "shots\\fov_%s.png", f.name); sheetSave(p); LOG("shot %s  sleeve end %.2f %s", p, worst, worst > 0 ? "bad: it shows" : "ok"); bad += worst > 0; }
                }
                if (next) {
                    if (++si >= (int)(sizeof FILMS / sizeof FILMS[0])) { LOG("fov: %d sheets, bad %d", si, bad); LOG("shots done"); break; }
                    const Film& f = FILMS[si]; sheetStart(3, f.step > 0 ? 4 : 2); tile = 0; g_freeze = false; g_fovTest = 0; worst = g_armShow = -9; t0 = g_playT;
                    setHour(13); float z0 = 700; for (int s = 2; s < 400; s++) { const Feature& ft = featureOf(s); if (!ft.nGate && !ft.nRail && zoneAt((s + 0.5f) * FSEG) == Z_OPEN && !siteAt((s + 0.3f) * FSEG - 30).kind && !siteAt((s + 0.3f) * FSEG + 120).kind) { z0 = (s + 0.3f) * FSEG; break; } }
                    const float x0 = pathX(z0), hd = atan2f(pathX(z0 + 20) - x0, 20.0f); P.pos = V(x0, groundH(x0, z0) + f.up, z0); P.heading = hd; P.vel = V(sinf(hd), 0, cosf(hd)) * f.speed; P.ground = f.up <= 0; P.grind = false; P.flip = P.flipV = P.roll = P.residYaw = P.residPitch = P.residRoll = 0; P.airT = P.grabT = 0; P.stomp = false; P.zoom = 0; if (f.up > 0) P.vel.y = f.vy;
                    P.reloadT = P.boltT = P.recoil = P.heat = 0; P.overheat = false; P.weapon = f.weapon; for (int i = 0; i < W_COUNT; i++) { P.mag[i] = WD[i].mag; P.res[i] = 50; } PA = PlayerAnim(); animIn = Input();
                }
                const Film& f = FILMS[si]; const float b = g_playT - t0; const bool go = b >= 0.5f; animIn = Input(); g_god = true;
                animIn.steer = f.act == 8 ? (go ? -1.0f : 1.0f) : f.act == 14 ? -1.0f : 0.0f; animIn.airIn = f.act == 9 && go ? 1.0f : 0.0f; animIn.grab = f.act == 5 && go; animIn.brake = f.act == 10 && go; animIn.scope = f.act == 4 && go; if (f.act == 7 && go && !P.ground) P.stomp = true;
                const bool was = b - rdt >= 0.5f; if (go && !was) { if (f.act == 1) selectWeapon(f.to); if (f.act == 3) { P.mag[f.weapon] = 0; P.reloadT = f.weapon == W_RIFLE ? RELOAD_T : WD[f.weapon].reload; } if (f.act == 2) pendFire = true; }
                if (f.act == 11 && go) animIn.fire = true; if (f.act == 13) P.charging = go;
                continue;
            }
            if (foeOnly && animOnly && g_state == ST_PLAY) {   // the big cast, standing still: once from the front, once from behind
                static int fi = -1; static float z0 = 700; if (fi < 0) { for (int s = 2; s < 400; s++) { const Feature& f = featureOf(s); if (!f.nGate && !f.nRail && zoneAt((s + 0.5f) * FSEG) == Z_OPEN && !siteAt((s + 0.3f) * FSEG - 60).kind && !siteAt((s + 0.3f) * FSEG).kind && !siteAt((s + 0.3f) * FSEG + 60).kind) { z0 = (s + 0.3f) * FSEG; break; } } setHour(13); }
                else { char nm[64]; snprintf(nm, sizeof nm, "%s%s", FOEPICS[fi / 2].name, fi & 1 ? "_back" : ""); poseShot(nm); } if (++fi >= NFOEPIC * 2) { LOG("shots done"); break; }
                g_portrait = true; P.crashT = 0; g_bannerT = g_zoneT = 9; foeStage(fi / 2, fi & 1, z0, g_portraitCam); g_keys.clear(); continue;
            }
            if (foeOnly && !animOnly && g_state == ST_PLAY) {   // and at work
                static int fi = -1; static float ft = 0; static bool out = false; ft += rdt; if (fi >= 0 && !out && ft > 0.4f) out = spawnFoe(FOEACTS[fi].t); if (!out) ft = tmin(ft, 0.5f);
                g_atWar = true; g_warT = 0; P.zoom = 0; P.weapon = W_RIFLE; g_bannerT = g_zoneT = 9; if (fi >= 0) { vec3 F, R, U; playerBasis(F, R, U); const vec3 d = norm(foeLookAt(FOEACTS[fi].t) - makeCam(realT).eye); P.lookYaw = atan2f(dot(d, R), dot(d, F)); P.lookPitch = asinf(clampf(dot(d, U), -1, 1)); }
                if (fi < 0 || ft > FOEACTS[fi].at + 0.4f) { if (fi >= 0) { char nm[64]; snprintf(nm, sizeof nm, "foe_%02d_%s", fi, foeOf(FOEACTS[fi].t).name); for (char* p = nm; *p; p++) if (*p == ' ' || *p == '\'') *p = '_'; poseShot(nm); for (auto& e : EN) if (e.type == FOEACTS[fi].t) { LOG("  lesson check: %s %.0f m off, alive %d, st %d, told %d, up %d, gap %.1f, crash %.1f", nm, len(e.pos - P.pos), (int)e.alive, e.st, lessonOf(e) < 0 ? -1 : (int)(g_lessons >> lessonOf(e) & 1), g_lesUp, g_lesGap, P.crashT); break; } LOG("  %d enemies, %d props, %d balls, %d verts, %.0f fps", (int)EN.size(), (int)PROPS.size(), (int)BALLS.size(), (int)g_wv.size(), fpsN / tmax(fpsAcc, 1e-3f)); } if (++fi >= NFOEACT) { LOG("shots done"); break; } ft = 0; out = false; foeActStart(fi); }
                g_keys.clear(); continue;
            }
            if (animOnly && g_state == ST_PLAY) {
                EN.erase(std::remove_if(EN.begin(), EN.end(), [&](const Enemy&) { return !g_portrait; }), EN.end()); BALLS.clear(); g_bannerT = 9; g_zoneT = 9; P.crashT = 0; const bool first = ai <= AI0;
                if (!first && ai < NPOSE) { const Pose& p = POSES[ai]; if (p.flip != 0) { P.flip = p.flip * 6.5f * (g_playT - aT); } P.lookYaw = 0; P.lookPitch = (p.flags & 8) ? -1.0f : -0.12f; if (g_playT - aT < p.t) goto animDone; poseShot(p.name); LOG("  pose: drift %.2f lift %.2f yaw %.2f crouch %.2f, ground %d", PA.drift.x, PA.lift.x, PA.yaw.x, PA.crouch.x, (int)P.ground); }
                else if (!first) poseShot(CAST[ai - NPOSE].name);
                ai++; aT = g_playT; if (ai >= NPOSE + NCAST) { LOG("shots done"); break; }
                {   // (a scope of its own, so the jump to animDone does not cross these)
                float z0 = 700; for (int s = 2; s < 400; s++) { const Feature& f = featureOf(s); if (!f.nGate && !f.nRail && zoneAt((s + 0.5f) * FSEG) == Z_OPEN) { z0 = (s + 0.3f) * FSEG; break; } }
                const float x0 = pathX(z0), hd = atan2f(pathX(z0 + 20) - x0, 20.0f); EN.clear(); POPS.clear();
                if (ai < NPOSE) {
                    const Pose& p = POSES[ai]; P.pos = V(x0, groundH(x0, z0) + p.up, z0); P.heading = hd; P.vel = V(sinf(hd), 0, cosf(hd)) * ((p.flags & 130) ? 14.0f : 27.0f); P.ground = p.up <= 0; P.grind = false; P.flip = P.flipV = P.roll = P.residYaw = P.residPitch = P.residRoll = 0; P.airT = 0; P.grabT = 0; P.stomp = (p.flags & 4) != 0;
                    if (p.up > 0) P.vel.y = p.vy - 5; P.boltT = P.reloadT = 0; if (p.weapon != P.weapon) selectWeapon(p.weapon); P.mag[p.weapon] = WD[p.weapon].mag; if (p.reload > 0) { P.mag[p.weapon] = 0; P.switchT = 0; P.reloadT = (p.weapon == W_RIFLE ? RELOAD_T : WD[p.weapon].reload) * (1 - p.reload) + p.t; }
                    animIn = Input(); animIn.airIn = p.airIn; animIn.steer = p.steer; animIn.grab = (p.flags & 1) != 0; animIn.brake = (p.flags & 2) != 0; PA.lastVy = P.vel.y; PA.was = P.ground;
                } else {
                    const Cast& cs = CAST[ai - NPOSE]; g_portrait = true; g_atWar = true; const float yaw = hd + 2.4f; const vec3 o = V(x0, 0, z0), f = V(sinf(yaw), 0, cosf(yaw)), r = V(f.z, 0, -f.x); const bool solo = cs.m[1].type < 0; vec3 mid = o + f * cs.away; mid.y = groundH(mid.x, mid.z) + (cs.y > 0 ? cs.y : solo ? 2.6f : 1.2f);
                    P.pos = V(o.x, groundH(o.x, o.z), o.z);
                    for (int i = 0; i < 3; i++) { const Them& w = cs.m[i]; if (w.type < 0 || (i && solo)) break; spawnEnemy(w.type); Enemy& e = EN.back(); e.id = w.id; e.pos = mid + r * (solo ? 0 : (i - 1) * 2.2f); e.pos.y = groundH(e.pos.x, e.pos.z) + w.air; e.heading = yaw + PI + 0.7f + cs.turn; e.vel = V(sinf(e.heading), 0, cosf(e.heading)) * w.speed; e.vel.y = 0; e.lean = w.lean; e.air = w.air > 0; e.mode = w.mode; e.windT = w.wind; e.anim = 1;
                        for (int k = 0; k < 200; k++) { e.an.fol = w.fol + 1.0f / 120; e.an.slam = w.slam > 0 ? w.slam + 1.0f / 120 : 0; animEnemy(e, 1.0f / 120); } }
                    Cam& c = g_portraitCam; c = Cam(); c.eye = o; c.eye.y = groundH(o.x, o.z) + 1.7f; c.f = norm(mid - c.eye); c.r = norm(cross(V(0, 1, 0), c.f)); c.u = cross(c.f, c.r); c.fov = 62; c.zn = 0.05f; c.zf = 1300;
                }
                }
            animDone:;
            }
            if (!animOnly && g_state == ST_PLAY && !tourDone && (tour >= 0 || g_playT > (skyOnly ? 1.0f : 50.5f))) {
                struct Stop { float hour, az, pitch; int where; const char* name; float at; };   // at: when to take the picture (0: 1.25 s). az: which way to look (0 = down the mountain); where: a zone, or -1 stay, -2 gates, -3 a rail, -4 a fight
                static const Stop ST[] = { { 13.0f, 0, -0.05f, -1, "sky_day" }, { 16.6f, 10, 0.08f, -1, "sky_golden" }, { 17.45f, 10, 0.06f, Z_HILLY, "sky_sunset" }, { 18.7f, 8, 0.08f, -1, "sky_dusk" }, { 20.2f, 0, 0.02f, Z_VILLAGE, "sky_village" },
                    { 22.5f, 0, 0.42f, -1, "sky_aurora" }, { 23.5f, 0, -0.03f, -2, "sky_gates" }, { 0.5f, 0, -0.03f, -3, "sky_rail" }, { 1.5f, 0, -0.02f, -4, "sky_fight" }, { 2.5f, 0, 0.12f, Z_WOODS, "sky_woods" }, { 5.0f, -10, 0.08f, -1, "sky_dawn" }, { 6.7f, -8, 0.05f, Z_OPEN, "sky_sunrise" },
                    { 14.0f, 0, 0.36f, -10, "over_phone" }, { 14.0f, 0, 0.42f, -11, "over_chairs" }, { 14.0f, 0, 0.42f, -12, "over_gondola" }, { 14.0f, 0, 0.36f, -13, "over_power" }, { 21.5f, 0, 0.42f, -12, "over_gondola_night" },   // -10 on: under something that crosses the run
                    { 14.0f, 180, 0.06f, -20, "ev_avalanche", 0.9f }, { 14.0f, 0, 0.0f, -20, "ev_avalanche_caught", 1.7f }, { 15.0f, 0, 0.04f, -21, "ev_wildfire", 1.2f }, { 22.5f, 0, 0.04f, -21, "ev_wildfire_night", 1.2f }, { 15.0f, 0, 0.04f, -25, "ev_burnt", 1.0f }, { 21.5f, 0, 0.06f, -22, "ev_meteors", 4.2f }, { 12.0f, 0, 0.0f, -22, "ev_meteors_day", 5.0f }, { 13.0f, 0, 0.0f, -23, "ev_whiteout", 2.0f }, { 11.0f, 0, 0.0f, -24, "ev_quake", 3.4f },   // -20 on: an event
                    { 14.0f, 0, 0, -30, "act_sled", 4.0f }, { 14.5f, 0, 0, -31, "act_heli", 9.0f }, { 22.0f, 0, 0, -31, "act_heli_night", 9.0f }, { 10.0f, 0, 0, -32, "act_basher", 15.0f }, { 13.0f, 0, 0, -33, "act_leopard", 6.5f }, { 18.0f, 0, 0, -34, "act_wolves", 6.0f }, { 14.0f, 0, 0, -35, "act_heli_down", 2.6f } };   // -30 on: a rare one, in a fight
                const int EV0 = 17, NST = rareOnly ? (int)(sizeof ST / sizeof ST[0]) : EV0; static bool evSet = false; float a = g_playT - tourT; const float at_ = tour >= 0 && tour < NST && ST[tour].at > 0 ? ST[tour].at : 1.25f;
                if (tour < 0 || a > at_ + 0.25f) {
                    if (tour < 0 && rareOnly) tour = EV0 - 1; { const float w = g_evT; resetEvents(); (void)w; g_evT = g_rareT = 1e9f; evSet = false; } g_shake = g_white = g_red = 0;
                    tour++; tourT = g_playT; a = 0; tourSnap = false; if (tour >= NST) tourDone = true;
                    else if (ST[tour].where >= 0 || ST[tour].where == -2 || ST[tour].where == -3 || ST[tour].where <= -10) {
                        float z0 = P.pos.z + 300; int wh = ST[tour].where; if (wh <= -20) { wh = wh == -21 || wh == -24 || wh == -25 ? Z_WOODS : Z_OPEN; EN.clear(); BALLS.clear(); PARTS.clear(); g_felled.clear(); }
                        if (wh >= 0) { for (int s = (int)(z0 / T_ZONELEN); s < (int)(z0 / T_ZONELEN) + 90; s++) if (zoneOfSeg(s) == wh) { z0 = (s + 0.35f) * T_ZONELEN; break; } }
                        else if (wh <= -10) { for (int s = (int)(P.pos.z / OVS) + 1; s < 4000; s++) { const Over& o = overOf(s); if (!o.has || (wh == -10 ? o.kind != OV_PHONE || (o.id >> 9) % 8 < 4 : wh == -13 ? o.kind != OV_POWER : o.kind != OV_LIFT || (o.id & 1) != (wh == -12 ? 1u : 0u))) continue; z0 = o.z0 - (wh == -10 ? 38.0f : wh == -13 ? 62.0f : 43.0f); break; } }
                        else for (int s = (int)(P.pos.z / FSEG) + 1; s < 4000; s++) { const Feature& f = featureOf(s); if (wh == -3 ? f.nRail == 0 : f.nGate == 0) continue; z0 = (wh == -3 ? f.r[0].z : f.g[0].z) - 45; break; }
                        float x0 = pathX(z0); P.pos = V(x0, groundH(x0, z0), z0); P.heading = atan2f(pathX(z0 + 20) - x0, 20.0f); P.vel = V(sinf(P.heading), 0, cosf(P.heading)) * 18.0f; P.ground = true; P.grind = false; P.flip = P.roll = 0; P.residYaw = P.residPitch = P.residRoll = 0;
                    }
                }
                if (!tourDone) {
                    const Stop& s = ST[tour]; setHour(s.hour); P.crashT = 0; P.zoom = 0; P.weapon = W_RIFLE; POPS.clear(); if (s.where > -30) BALLS.clear(); g_bannerT = 9; g_zoneT = 9; g_nextBossT = 1e9f; if (s.where != -4 && s.where > -20) EN.clear();
                    P.lookYaw = wrapAngle(s.az * PI / 180 - P.heading); P.lookPitch = s.pitch;
                    if (s.where <= -20) { g_spawnT = 1e9f; if (s.where <= -30) { g_atWar = true; g_warT = 0; }
                        if (!evSet) { evSet = true; const int w = s.where;
                            if (w <= -30) { const int t = w == -35 ? E_HELI : E_SLED - 30 - w; spawnRare(t); if (w == -35) { Enemy& e = EN.back(); e.pos = P.pos + norm(flatv(P.vel)) * 34.0f; e.pos.y = groundH(e.pos.x, e.pos.z) + 15; e.vel = P.vel; } }
                            else if (w == -25) { Burnt b = { P.pos.z - 200, P.pos.z + 600 }; BURNTS.push_back(b); } else { startEvent(-20 - w); if (w == -20) { HV.z = P.pos.z - (s.az > 90 ? 42 : 30); if (s.az < 90) HV.sp = 60; } if (w == -21) { HV.z = P.pos.z - 60; HV.z1 = P.pos.z + 420; HV.t = 20; g_smokeK = 0.6f; } if (w == -23) g_storm = 1; } }
                        if (s.where == -35 && a > 0.4f && !EN.empty() && WRECKS.empty()) { EN[0].hp = 0; killEnemy(EN[0], V(0, 0, 1), false, 0); }
                        if (s.where <= -30) { const vec3 tg = !WRECKS.empty() ? WRECKS[0].e.pos + V(0, 1.5f, 0) : !EN.empty() ? EN[0].pos + V(0, isMach(EN[0].type) ? 1.2f : 0.6f, 0) : P.pos + P.vel + V(0, 1, 0); vec3 F, R, U; playerBasis(F, R, U); const vec3 d = norm(tg - makeCam(realT).eye); P.lookYaw = atan2f(dot(d, R), dot(d, F)); P.lookPitch = asinf(clampf(dot(d, U), -1, 1)); } }
                    static bool foes = false, boom = false; vec3 f = norm(flatv(P.vel)), r = V(f.z, 0, -f.x);
                    if (s.where == -4 && !foes && a > 0.6f) { foes = true; EN.clear(); for (int i = 0; i < 4; i++) { spawnEnemy(i == 3 ? E_BLOCKER : 0); Enemy& e = EN.back(); e.pos = P.pos + f * (13.0f + i * 3) + r * ((i - 1.5f) * 3.4f); e.pos.y = groundH(e.pos.x, e.pos.z); e.vel = P.vel; e.lat = (i - 1.5f) * 3.4f; e.fwd = 14; e.throwT = 9; if (i == 1) ignite(e); } }
                    if (s.where == -4 && !boom && a > 1.12f) { boom = true; explode(P.pos + f * 34 + r * 9 + V(0, 0.5f, 0), 0); }
                    if (!tourSnap && a > at_) { tourSnap = true; shot(s.name); LOG("  hour %.1f sun %.0f deg, night %.2f, %d lights", hourNow(), g_sunEl, g_night, (int)g_lights.size()); }
                }
            }
            if (rareOnly && tourDone) { LOG("shots done"); break; }
            if (g_state == ST_PLAY && !skyOnly && tour < 0) {
                // a staged close kill first, so the gore can be looked at
                static int stage = 0; static Enemy* victim = 0; static float stageT = 0;
                if (stage == 0 && g_playT > 1.0f) { stage = 1; spawnEnemy(); Enemy& e = EN.back(); vec3 f = norm(flatv(P.vel)); e.pos = P.pos + f * 14 + V(f.z, 0, -f.x) * 2; e.pos.y = groundH(e.pos.x, e.pos.z); e.vel = P.vel; e.lat = 2; e.fwd = 14; e.throwT = 9; }
                if (stage == 1 && g_playT > 1.6f && !EN.empty()) {
                    victim = &EN.back(); Cam c = makeCam(realT); vec3 F, R, U; playerBasis(F, R, U); vec3 dir = norm(victim->pos + V(0, 1.1f, 0) - c.eye);
                    P.lookYaw = atan2f(dot(dir, R), dot(dir, F)); P.lookPitch = asinf(clampf(dot(dir, U), -1, 1)); c = makeCam(realT);
                    fireRifle(c.eye, c.f, c.eye + c.r * 0.16f - c.u * 0.14f + c.f * 1.1f); stage = 2; stageT = g_playT;
                }
                if (stage == 2 && g_playT - stageT > 0.10f) { shot("gore_burst"); stage = 3; }
                if (stage == 3 && g_playT - stageT > 0.9f) { shot("gore_after"); stage = 4; }
                if (stage < 4) { g_shake = 0; }
                // shoot a tree down
                { static int ts = 0; static float tt = 0; static vec3 tpos;
                  if ((ts == 1 || ts == 2) && !g_felled.empty()) { const Felled& f = g_felled.begin()->second; tpos = V(f.x, groundH(f.x, f.z) + 2.5f, f.z) + f.dir * (f.h * 0.35f);
                      Cam c = makeCam(realT); vec3 F, R, U; playerBasis(F, R, U); vec3 dir = norm(tpos - c.eye); P.lookYaw = atan2f(dot(dir, R), dot(dir, F)); P.lookPitch = asinf(clampf(dot(dir, U), -1, 1)); }
                  if (ts == 0 && stage >= 4 && g_playT > 2.6f) {
                      vec3 fh = norm(flatv(P.vel)); Tree best; float bd = 1e9f; bool got = false;
                      forTrees(P.pos.x, P.pos.z, 45, [&](const Tree& t) { vec3 to = V(t.x - P.pos.x, 0, t.z - P.pos.z); float d = len(to); if (d > 14 && d < 40 && dot(to, fh) > d * 0.8f && t.kind == 0 && d < bd) { bd = d; best = t; got = true; } });
                      if (got) { Cam c = makeCam(realT); vec3 F, R, U; playerBasis(F, R, U); vec3 dir = norm(V(best.x, best.y + 1.4f, best.z) - c.eye);
                          P.lookYaw = atan2f(dot(dir, R), dot(dir, F)); P.lookPitch = asinf(clampf(dot(dir, U), -1, 1)); c = makeCam(realT);
                          fireRifle(c.eye, c.f, c.eye + c.r * 0.16f - c.u * 0.14f + c.f * 1.1f); ts = 1; tt = g_playT; LOG("tree shot at %.0f m, felled %d", bd, (int)g_felled.size()); } }
                  if (ts == 1 && g_playT - tt > 0.55f) { shot("tree_falling"); ts = 2; }
                  if (ts == 2 && g_playT - tt > 1.3f) { shot("tree_down"); ts = 3; } }
                // then every weapon gets a turn: minigun, RPG, flamer, chainsaw, back to the rifle
                if (stage >= 4) {
                    static const float SEG[6] = { 4, 11, 18, 25, 32, 1e9f }; static int lastSeg = -1; static float segT = 0; static bool s1 = false, s2 = false, staged = false;
                    int sg = 0; while (g_playT > SEG[sg + 1]) sg++; if (g_playT < SEG[0]) sg = -1;
                    if (sg >= 0 && sg != lastSeg) { lastSeg = sg; segT = g_playT; s1 = s2 = staged = false; selectWeapon(sg < 4 ? sg + 1 : W_RIFLE); }
                    if (sg >= 0 && sg < 4) {
                        const char* nm[4] = { "minigun", "rpg", "flamer", "saw" };
                        if (!staged && g_playT - segT > 0.4f && (sg == 2 || sg == 3)) { staged = true; spawnEnemy(); Enemy& e = EN.back(); vec3 f = norm(flatv(P.vel)); e.pos = P.pos + f * 10 + V(f.z, 0, -f.x) * 1.5f; e.pos.y = groundH(e.pos.x, e.pos.z); e.vel = P.vel; e.lat = 1; e.fwd = sg == 3 ? 3 : 8; e.throwT = 9; if (sg == 3) e.pos = P.pos + f * 4.5f + V(f.z, 0, -f.x) * 0.8f; }
                        char t[32];
                        if (!s1 && g_playT - segT > 1.3f) { s1 = true; snprintf(t, sizeof t, "w_%s", nm[sg]); shot(t); }
                        if (!s2 && g_playT - segT > (sg == 1 ? 2.2f : 2.6f) && (sg != 1 || !ROCKETS.empty() || g_playT - segT > 5)) { s2 = true; snprintf(t, sizeof t, "fire_%s", nm[sg]); shot(t); }
                    }
                }
                // the new cast in a row, then a boss, then a tour of the zones
                { static int ls = 0; static float lt = 0;
                  if (ls == 0 && g_playT > 33.5f) { ls = 1; lt = g_playT; BALLS.clear(); }
                  if (ls == 1) {   // portraits: time stands still, a camera on the snow, and everyone poses three at a time
                      static int pn = 0; static const struct { int t[3]; bool elite; const char* name; } SET[5] = { { { E_RAMMER, E_BLOCKER, E_SNIPER }, false, "cast" }, { { E_LOBBER, E_BOARD, E_SKIER }, false, "cast2" }, { { E_SKIER, E_RAMMER, E_KING }, true, "elites" }, { { E_YETI, -1, -1 }, false, "yeti" }, { { E_KING, -1, -1 }, false, "king" } };
                      if (pn) shot(SET[pn - 1].name); EN.clear(); g_portrait = pn < 5;
                      float z0 = P.pos.z + 45; for (int tries = 0; tries < 30; tries++) { bool flag = false; forFeatures(z0 - 60, z0 + 60, [&](const Feature& ft) { for (int i = 0; i < ft.nGate; i++) if (ft.g[i].z > z0 - 14 && ft.g[i].z < z0 + 5) flag = true; }); if (!flag) break; z0 += 3; }   // not inside a slalom panel
                      if (pn < 5) { const float yaw = atan2f(pathX(z0 + 10) - pathX(z0), 10) + 2.4f; const vec3 o = V(pathX(z0), 0, z0), f = V(sinf(yaw), 0, cosf(yaw)), r = V(f.z, 0, -f.x); const bool solo = SET[pn].t[1] < 0; const float away = solo ? 9.5f : SET[pn].t[2] == E_KING ? 8.5f : 5.8f; vec3 mid = o + f * away; mid.y = groundH(mid.x, mid.z) + (solo ? 2.6f : 1.25f);
                          for (int i = 0; i < 3; i++) { if (SET[pn].t[i] < 0) continue; spawnEnemy(SET[pn].t[i]); Enemy& e = EN.back(); e.pos = o + f * away + r * (solo ? 0 : (i - 1) * 1.9f); e.pos.y = groundH(e.pos.x, e.pos.z); e.heading = yaw + PI + (solo ? 0.45f : 0.30f - 0.30f * i); e.lean = 0; if (e.type == E_SNIPER) e.mode = 1; if (SET[pn].elite) { e.elite = true; e.armor = 1; } }
                          Cam& c = g_portraitCam; c = Cam(); c.eye = o; c.eye.y = groundH(o.x, o.z) + 1.7f; c.f = norm(mid - c.eye); c.r = norm(cross(V(0, 1, 0), c.f)); c.u = cross(c.f, c.r); c.fov = solo ? 58.0f : 62.0f; c.zn = 0.05f; c.zf = 1300; pn++; }
                      else { ls = 2; g_nextBossT = 0; } }
                  if (ls == 2 && g_playT - lt > 1.6f) { for (auto& e : EN) if (isBoss(e.type)) { vec3 f = norm(flatv(P.vel)); e.pos = P.pos + f * 14; e.pos.y = groundH(e.pos.x, e.pos.z); e.vel = P.vel; } ls = 3; }
                  if (ls == 3 && g_playT - lt > 1.9f) { ls = 4; shot("boss"); }
                  if (ls == 4 && g_playT - lt > 3.2f) { ls = 5; EN.clear(); g_nextBossT = 1e9f; g_bossN = 1; spawnEnemy(E_YETI); Enemy& e = EN.back(); vec3 f = norm(flatv(P.vel)); e.pos = P.pos + f * 20; e.pos.y = groundH(e.pos.x, e.pos.z) + 0.4f; e.vel = P.vel; e.throwT = 99; e.elite = true; e.air = true; e.vy = 0; e.mode = 4; }   // an elite yeti coming down from a ground pound
                  if (ls == 5 && g_playT - lt > 3.85f) { ls = 6; shot("boss2_pound"); LOG("waves %d t %.1f en %d air %d mode %d dy %.2f", (int)WAVES.size(), g_playT, (int)EN.size(), EN.empty() ? -1 : (int)EN[0].air, EN.empty() ? -1 : EN[0].mode, EN.empty() ? 0.0f : EN[0].pos.y - groundH(EN[0].pos.x, EN[0].pos.z)); EN.clear(); }
                  static const int zs[4] = { Z_VILLAGE, Z_WOODS, Z_ROCKY, Z_HILLY }; static const char* zn[4] = { "zone_village", "zone_woods", "zone_rocky", "zone_hilly" };
                  for (int zi = 0; zi < 4; zi++) {
                      if (ls == 6 + zi * 2 && g_playT - lt > 4.0f + zi * 1.6f) {   // jump to the middle of the next stretch of that kind
                          float z0 = P.pos.z + 300; for (int s = (int)(z0 / T_ZONELEN); s < (int)(z0 / T_ZONELEN) + 60; s++) if (zoneOfSeg(s) == zs[zi]) { z0 = (s + 0.35f) * T_ZONELEN; break; }
                          float x0 = pathX(z0); P.pos = V(x0, groundH(x0, z0), z0); P.heading = atan2f(pathX(z0 + 20) - x0, 20.0f); P.vel = V(sinf(P.heading), 0, cosf(P.heading)) * 25; P.ground = true; P.lookYaw = 0; P.lookPitch = -0.08f; EN.clear(); BALLS.clear(); POPS.clear(); P.crashT = 0; P.zoom = 0; P.flip = P.roll = 0; P.residYaw = P.residPitch = P.residRoll = 0; ls++;
                      }
                      if (ls == 7 + zi * 2) { P.crashT = 0; P.zoom = 0; }
                      if (ls == 7 + zi * 2 && g_playT - lt > 4.3f + zi * 1.6f) { shot(zn[zi]); LOG("zone shot %s at z %.0f (zone %s)", zn[zi], P.pos.z, ZONE_NAMES[zoneAt(P.pos.z)]); ls++; }
                  }
                  // then a slalom course and a rail, each from its start
                  for (int q = 0; q < 2; q++) {
                      if (ls == 14 + q * 2 && g_playT - lt > 10.4f + q * 2.4f) {
                          for (int s = (int)(P.pos.z / FSEG) + 1; s < 4000; s++) { const Feature& f = featureOf(s); if (q ? f.nRail == 0 : f.nGate == 0) continue;
                              vec3 at, d; if (q) { d = V(f.r[0].dx, 0, f.r[0].dz); at = V(f.r[0].x, 0, f.r[0].z) - d * 14; } else { float z0 = f.g[0].z - 24; at = V(pathX(z0), 0, z0); d = norm(V(f.g[0].x - at.x, 0, 24)); }
                              at.y = groundH(at.x, at.z); P.pos = at; P.heading = atan2f(d.x, d.z); P.vel = d * 22; break; }
                          P.ground = true; P.grind = false; EN.clear(); BALLS.clear(); POPS.clear(); P.crashT = 0; P.zoom = 0; P.flip = P.roll = 0; P.residYaw = P.residPitch = P.residRoll = 0; ls++;
                      }
                      if (ls == 15 + q * 2) { EN.clear(); static bool early[2] = {}; float a = g_playT - lt - 10.4f - q * 2.4f; if (!early[q] && a > 0.15f) { early[q] = true; shot(q ? "rail_ahead" : "slalom_ahead"); }
                          if (a > (q ? 1.1f : 1.9f)) { shot(q ? "rail_grind" : "slalom"); LOG("%s: grinding %d %.1f m, gates %d of %d", q ? "rail" : "slalom", (int)P.grind, P.railM, g_course.hit, g_course.hit + g_gatesMiss); ls++; } }
                  }
                  if (ls >= 6 && ls < 18) { P.lookYaw = ls == 16 ? PI : 0; P.lookPitch = ls == 16 ? -0.3f : -0.08f; }
                  { static bool tr = false; if (ls == 16 && !tr && g_playT - lt > 12.55f) { tr = true; shot("tracks_behind"); LOG("tracks: %d", g_trkN); } }
                }
                {   // a perk pick, staged so it gets photographed too
                  static bool perkSet = false, shotPerk = false;
                  if (!perkSet && g_playT > 38) { perkSet = true; g_perkPending = true; }
                  if (!shotPerk && g_perkOpen && g_perkT > 0.45f) { shotPerk = true; shot("perks"); } }
                if (shotN == 3 && g_playT > 5) shot("run");
                { static bool sp = false; if (!sp && g_bannerT > 0.15f && g_bannerT < 0.6f) { sp = true; shot("special"); LOG("special: %s", g_banner); } }
                if (S.kills > lastKills && killAt < 0) killAt = g_playT; lastKills = S.kills;
                if (!shotKill && killAt > 0 && g_playT - killAt > 0.12f) { shotKill = true; shot("kill"); }
                if (!shotGore && killAt > 0 && g_playT - killAt > 1.0f) { shotGore = true; shot("gore"); }
                { static bool lm = false; static int lmArm = 0; vec3 at; int kd;
                  if (!lm && !P.ground && P.airT > 0.2f && predictLanding(at, kd) && len(at - P.pos) > 5) { P.flip = P.flipV = 0; P.lookPitch = -0.75f; P.lookYaw = 0; if (++lmArm >= 2) {   // (test only: square up to see it)
                  lm = true; shot("landmark"); LOG("landmark kind %d dist %.1f air %.2f", kd, len(at - P.pos), P.airT); } } }
                if (!shotAir && !P.ground && P.airT > 0.5f && fabsf(P.flip) > 1.5f) { shotAir = true; shot("trick"); }
                if (!shotScope && P.zoom > 0.95f) { shotScope = true; shot("scope"); }
                static bool shotEnemy = false, shotClose = false; static float closeAt = -1;
                if (!shotEnemy) for (auto& e : EN) { float x, y; if (e.windT > 0 && len(e.pos - P.pos) < 30 && projectUI(pc, e.pos + V(0, 1, 0), x, y) && x > 120 && x < UIW - 120 && y > 60 && y < UIH - 60) { shotEnemy = true; shot("enemy"); break; } }
                if (closeAt < 0 && S.kills > 0 && g_lastKillDist > 0 && g_lastKillDist < 40 && g_hitmark > 0.2f) closeAt = g_playT;
                if (!shotClose && closeAt > 0 && g_playT - closeAt > 0.15f) { shotClose = true; shot("closekill"); }
            }
            if (g_state == ST_PLAY && tourDone && !P.dead) { g_god = false; P.hp = 1; hurtPlayer(50, "test"); }
            if (g_state == ST_OVER && !shotOver && stateT > 1.2f) { shotOver = true; shot("over"); }
            if (realT > 105 || shotOver) {   // last of all, the settings screen
                static int ts = 0; if (ts == 0) { g_tuneOpen = true; g_tuneTab = 0; ts = 1; } else if (ts == 1) { ts = 2; } else if (ts == 2) { shot("settings"); g_tuneTab = 6; ts = 3; } else if (ts == 3) { ts = 4; }
                else { shot("settings_sky"); g_tuneOpen = false; LOG("shots done"); break; }
            }
        }
        g_keys.clear(); g_mdx = g_mdy = 0; g_wheel = 0;
    }
    if (g_state == ST_PLAY || g_state == ST_PAUSE) endRun();   // closed the window mid-run: a record still counts
    setCapture(false);
    g_au.shutdown();
    if (g_log) fclose(g_log);
    return 0;
}
