#pragma once
// The racetrack: a closed loop around the screen center whose radius is a sum of drifting sine harmonics,
// sampled at TN points. Every frame the harmonics move (and on some stages re-roll), so the loop keeps
// changing shape under you. Everything on the track lives in track coordinates (sample index s, lateral offset).
static const int TN = 512;

struct StageDef {
    char name[24];
    int world, boss, laps;
    float timeLimit, width, pulse, morph, wobble;
    int harm; bool shuffle; float spin;
    int crawlers, spinners, gates, pulsers, cones, turrets;
    float chaser; uint32_t seed; int bossHp;
};

static StageDef mkStage(const char* name, int world, int boss, int laps, float time, float width, float pulse, float morph, float wobble, int harm,
                        bool shuffle, float spin, int cr, int sp, int ga, int pu, int co, int tu, float ch, uint32_t seed, int bossHp = 0) {
    StageDef d; memset(&d, 0, sizeof d);
    snprintf(d.name, sizeof d.name, "%s", name);
    d.world = world; d.boss = boss; d.laps = laps; d.timeLimit = time; d.width = width; d.pulse = pulse; d.morph = morph; d.wobble = wobble;
    d.harm = harm; d.shuffle = shuffle; d.spin = spin; d.crawlers = cr; d.spinners = sp; d.gates = ga; d.pulsers = pu; d.cones = co; d.turrets = tu;
    d.chaser = ch; d.seed = seed; d.bossHp = bossHp;
    return d;
}

static const int NSTAGES = 12;
static StageDef CAMPAIGN[NSTAGES];
static const char* WORLD_NAMES[3] = { "GREEN MILE", "DUST BOWL", "NIGHT CITY" };
static const char* BOSS_NAMES[4] = { "", "GEARHEART", "THE WATCHER", "KING NOOP" };
static void stagesInit() {
    //                     name            w  b laps time  width pulse morph wob  h  shuffle spin  cr sp ga pu co tu chaser seed
    CAMPAIGN[0]  = mkStage("FIRST LAP",     0, 0, 2,  50, 23, 0.00f, 0.00f, 0.20f, 3, false, 0.00f, 0, 0, 0, 0, 6, 0, 0.00f, 101);
    CAMPAIGN[1]  = mkStage("CRAWLSPACE",    0, 0, 3,  66, 21, 0.08f, 0.15f, 0.24f, 3, false, 0.00f, 5, 0, 0, 0, 4, 0, 0.00f, 202);
    CAMPAIGN[2]  = mkStage("SPIN CYCLE",    0, 0, 3,  66, 21, 0.10f, 0.25f, 0.26f, 4, false, 0.00f, 2, 4, 2, 0, 0, 0, 0.00f, 303);
    CAMPAIGN[3]  = mkStage("GEARHEART",     0, 1, 0, 100, 22, 0.05f, 0.20f, 0.20f, 3, false, 0.00f, 0, 0, 0, 0, 0, 0, 0.00f, 404, 8);
    CAMPAIGN[4]  = mkStage("SHIFTING SANDS",1, 0, 3,  64, 20, 0.12f, 0.45f, 0.30f, 4, true,  0.00f, 3, 0, 1, 3, 3, 0, 0.00f, 505);
    CAMPAIGN[5]  = mkStage("THE NARROWS",   1, 0, 3,  64, 15, 0.25f, 0.30f, 0.26f, 4, false, 0.00f, 4, 2, 0, 2, 2, 0, 0.00f, 606);
    CAMPAIGN[6]  = mkStage("TURRET ROW",    1, 0, 3,  62, 19, 0.10f, 0.35f, 0.28f, 4, true,  0.00f, 2, 1, 2, 0, 2, 3, 0.00f, 707);
    CAMPAIGN[7]  = mkStage("THE WATCHER",   1, 2, 0, 100, 20, 0.10f, 0.30f, 0.24f, 4, false, 0.00f, 0, 0, 0, 0, 0, 0, 0.00f, 808, 10);
    CAMPAIGN[8]  = mkStage("WILDLINE",      2, 0, 3,  60, 18, 0.15f, 0.60f, 0.32f, 5, true,  0.12f, 3, 2, 1, 2, 0, 1, 0.12f, 909);
    CAMPAIGN[9]  = mkStage("GAUNTLET",      2, 0, 4,  80, 17, 0.15f, 0.45f, 0.30f, 5, true,  0.06f, 4, 3, 2, 2, 2, 2, 0.10f, 1010);
    CAMPAIGN[10] = mkStage("HAIRPIN HELL",  2, 0, 3,  66, 15, 0.20f, 0.50f, 0.40f, 7, true,  0.00f, 3, 2, 2, 2, 2, 1, 0.08f, 1111);
    CAMPAIGN[11] = mkStage("KING NOOP",     2, 3, 0, 120, 19, 0.15f, 0.55f, 0.30f, 5, true,  0.08f, 0, 0, 0, 0, 0, 0, 0.00f, 1212, 12);
}

// Endless mode: stage n (1-based) is rolled from its number. Every 4th is a boss.
static StageDef endlessStage(int n) {
    uint32_t s = 0xA5F00Du + (uint32_t)n * 7919u;
    for (int i = 0; i < 4; i++) xrand(s);
    float d = tmin(1.0f, (n - 1) / 18.0f);
    int world = ((n - 1) / 4) % 3;
    static const char* A[] = { "RUSTY", "MOLTEN", "SILENT", "CROOKED", "HOLLOW", "RAPID", "FERAL", "TANGLED", "VELVET", "BROKEN", "NEON", "GRIM" };
    static const char* B[] = { "BEND", "LOOP", "RING", "OVAL", "CURL", "TWIST", "SWEEP", "COIL", "DRIFT", "KNOT" };
    char name[32];
    snprintf(name, sizeof name, "%s %s", A[xrand(s) % 12], B[xrand(s) % 10]);
    if (n % 4 == 0) {
        int kind = ((n / 4 - 1) % 3) + 1;
        int cycle = (n - 1) / 12;
        return mkStage(BOSS_NAMES[kind], world, kind, 0, 110, 21 - 3 * d, 0.1f + 0.1f * d, 0.2f + 0.4f * d, 0.22f + 0.1f * d, 3 + (int)(d * 3),
                       d > 0.4f, d > 0.6f ? 0.06f : 0, 0, 0, 0, 0, 0, 0, 0, s, 8 + kind * 2 + cycle * 3);
    }
    int budget = 3 + (int)(d * 9);
    int c[6] = { 0, 0, 0, 0, 0, 0 };
    for (int i = 0; i < budget; i++) c[xrand(s) % 6]++;
    if (d < 0.2f) c[5] = 0;
    return mkStage(name, world, 0, 3, 60 + 4 * d, 22 - 7 * d, 0.05f + 0.2f * d * frand(s), 0.1f + 0.5f * d, 0.22f + 0.16f * d * frand(s), 3 + (int)(d * 4 * frand(s) + 0.5f),
                   d > 0.25f && frand(s) < 0.6f, d > 0.5f && frand(s) < 0.4f ? 0.08f : 0, c[0], c[1], c[2], c[3], c[4], c[5], d > 0.4f ? 0.08f * d : 0, s);
}

struct Track {
    float cx = 320, cy = 194, R0 = 104, SX = 1.85f, SY = 0.93f;
    int nh = 0; int hk[8]; float amp[8], ampT[8], ph[8], spd[8];
    float rot = 0, rotSpd = 0, baseW = 20, pulse = 0, pulseT = 0, wideMul = 1, morph = 0, wob = 0.25f;
    float px[TN], py[TN], nx[TN], ny[TN], hw[TN], cum[TN + 1], len = 0;
};

static void trackReshape(Track& T, uint32_t& s) {
    float sum = 0;
    for (int h = 0; h < T.nh; h++) {
        T.ampT[h] = frange(s, 0.45f, 1.0f) * T.wob / powf(T.hk[h] * 0.5f, 1.05f);
        sum += T.ampT[h];
    }
    float cap = tmin(0.36f, T.wob * 1.25f);
    if (sum > cap) for (int h = 0; h < T.nh; h++) T.ampT[h] *= cap / sum;
}
static void trackBuild(Track& T) {
    for (int i = 0; i < TN; i++) {
        float th = TAU * i / TN, f = 0;
        for (int h = 0; h < T.nh; h++) f += T.amp[h] * sinf(T.hk[h] * th + T.ph[h]);
        float r = T.R0 * (1 + f), a = th + T.rot;
        T.px[i] = T.cx + cosf(a) * r * T.SX; T.py[i] = T.cy + sinf(a) * r * T.SY;
        T.hw[i] = tmax(7.0f, T.baseW * T.wideMul * (1 + T.pulse * sinf(3 * th - T.pulseT * 1.9f)));
    }
    T.cum[0] = 0;
    for (int i = 0; i < TN; i++) {
        int p = (i + TN - 1) % TN, n = (i + 1) % TN;
        float tx = T.px[n] - T.px[p], ty = T.py[n] - T.py[p], l = sqrtf(tx * tx + ty * ty);
        if (l < 1e-5f) l = 1;
        T.nx[i] = -ty / l; T.ny[i] = tx / l;
        float dx = T.px[n] - T.px[i], dy = T.py[n] - T.py[i];
        T.cum[i + 1] = T.cum[i] + sqrtf(dx * dx + dy * dy);
    }
    T.len = T.cum[TN];
}
static void trackSetup(Track& T, const StageDef& sd, uint32_t seed) {
    uint32_t s = seed * 2246822519u + 3266489917u; if (!s) s = 1;
    T.nh = tclamp(sd.harm, 1, 7);
    T.wob = sd.wobble;
    for (int h = 0; h < T.nh; h++) {
        T.hk[h] = h + 2;
        T.ph[h] = frange(s, 0, TAU);
        T.spd[h] = frange(s, 0.35f, 1.0f) * (frand(s) < 0.5f ? -1.0f : 1.0f) * 1.6f / T.hk[h];
    }
    trackReshape(T, s);
    for (int h = 0; h < T.nh; h++) T.amp[h] = T.ampT[h];
    T.rot = frange(s, 0, TAU); T.rotSpd = sd.spin * (frand(s) < 0.5f ? -1.0f : 1.0f);
    T.baseW = sd.width; T.pulse = sd.pulse; T.pulseT = 0; T.wideMul = 1; T.morph = sd.morph;
    trackBuild(T);
}
static void trackUpdate(Track& T, float dt, float k, float wideTarget) {
    for (int h = 0; h < T.nh; h++) {
        T.ph[h] += T.spd[h] * T.morph * dt * k;
        T.amp[h] += (T.ampT[h] - T.amp[h]) * tmin(1.0f, dt * 0.9f * k);
    }
    T.rot += T.rotSpd * dt * k;
    T.pulseT += dt * k;
    T.wideMul += (wideTarget - T.wideMul) * tmin(1.0f, dt * 4);
    trackBuild(T);
}

static inline float wrapS(float s) { s = fmodf(s, (float)TN); if (s < 0) s += TN; return s; }
static inline float dS(float a, float b) { float d = b - a; while (d > TN / 2) d -= TN; while (d < -TN / 2) d += TN; return d; }

struct TFrame { float x, y, nx, ny, hw, tx, ty; };
static TFrame trackFrame(const Track& T, float s) {
    s = wrapS(s); int i = (int)s; if (i >= TN) i = TN - 1;
    int j = (i + 1) % TN; float t = s - i;
    TFrame f;
    f.x = lerpf(T.px[i], T.px[j], t); f.y = lerpf(T.py[i], T.py[j], t);
    float nx = lerpf(T.nx[i], T.nx[j], t), ny = lerpf(T.ny[i], T.ny[j], t), l = sqrtf(nx * nx + ny * ny); if (l < 1e-5f) l = 1;
    f.nx = nx / l; f.ny = ny / l; f.tx = f.ny; f.ty = -f.nx;
    f.hw = lerpf(T.hw[i], T.hw[j], t);
    return f;
}
static void trackAt(const Track& T, float s, float latN, float& x, float& y) {
    TFrame f = trackFrame(T, s); x = f.x + f.nx * latN * f.hw; y = f.y + f.ny * latN * f.hw;
}
static float cumAt(const Track& T, float s) {
    s = wrapS(s); int i = (int)s; if (i >= TN) i = TN - 1; return lerpf(T.cum[i], T.cum[i + 1], s - i);
}

struct Proj { float s, lat, hw, qx, qy, nx, ny, d2; };
static Proj trackProject(const Track& T, float x, float y, int hint, int win) {
    Proj best; best.d2 = 1e30f; best.s = 0; best.lat = 0; best.hw = 10; best.qx = x; best.qy = y; best.nx = 0; best.ny = 1;
    for (int k = -win; k <= win; k++) {
        int i = ((hint + k) % TN + TN) % TN, j = (i + 1) % TN;
        float ax = T.px[i], ay = T.py[i], ex = T.px[j] - ax, ey = T.py[j] - ay, L2 = ex * ex + ey * ey;
        float t = L2 > 1e-6f ? tclamp(((x - ax) * ex + (y - ay) * ey) / L2, 0.0f, 1.0f) : 0;
        float qx = ax + ex * t, qy = ay + ey * t, d2 = (x - qx) * (x - qx) + (y - qy) * (y - qy);
        if (d2 < best.d2) { best.d2 = d2; best.s = i + t; best.qx = qx; best.qy = qy; }
    }
    TFrame f = trackFrame(T, best.s);
    best.nx = f.nx; best.ny = f.ny; best.hw = f.hw;
    best.lat = (x - best.qx) * f.nx + (y - best.qy) * f.ny;
    return best;
}
