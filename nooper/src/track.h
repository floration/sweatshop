#pragma once
// The road: an endless strip that is laid down procedurally in front of you and crumbles away behind you.
// It lives in a ring buffer of TN samples, but every sample keeps its absolute index (s grows forever),
// so everything on the road just stores an absolute s plus a lateral offset. Coordinates are screen
// pixels: when the camera follows the car, the whole world is shifted instead (see worldShift in game.h).
static const int TN = 512;
static const float SP = 2.0f;      // px between samples
static const int LEG = 450;        // samples per leg (a stage is `laps` legs long)
static const int AHEAD = 240;      // road kept laid out in front of the car (samples)
static const int BEHIND = 90;      // road kept behind the car before it crumbles

struct StageDef {
    char name[24];
    int world, boss, laps;
    float timeLimit, width, pulse, morph, wobble;
    int harm; bool shuffle; float spin;
    int crawlers, spinners, gates, pulsers, cones, turrets;
    float chaser; uint32_t seed; int bossHp;
    int veh;   // vehicle tier: 0 bike, 1 car, 2 truck, 3 bus, 4 semi, 5+ road train with (veh - 3) trailers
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
    //                     name            w  b legs time width pulse morph wob  h  shuffle spin  cr sp ga pu co tu chaser seed
    CAMPAIGN[0]  = mkStage("FIRST LAP",     0, 0, 2,  50, 23, 0.00f, 0.00f, 0.20f, 3, false, 0.00f, 0, 0, 0, 0, 4, 0, 0.00f, 101);
    CAMPAIGN[1]  = mkStage("CRAWLSPACE",    0, 0, 3,  66, 21, 0.08f, 0.15f, 0.24f, 3, false, 0.00f, 4, 0, 0, 0, 2, 0, 0.00f, 202);
    CAMPAIGN[2]  = mkStage("SPIN CYCLE",    0, 0, 3,  66, 21, 0.10f, 0.25f, 0.26f, 4, false, 0.00f, 2, 4, 2, 0, 0, 0, 0.00f, 303);
    CAMPAIGN[3]  = mkStage("GEARHEART",     0, 1, 0, 100, 22, 0.05f, 0.20f, 0.20f, 3, false, 0.00f, 0, 0, 0, 0, 0, 0, 0.00f, 404, 8);
    CAMPAIGN[4]  = mkStage("SHIFTING SANDS",1, 0, 3,  64, 20, 0.12f, 0.45f, 0.30f, 4, true,  0.00f, 3, 0, 1, 3, 3, 0, 0.00f, 505);
    CAMPAIGN[5]  = mkStage("THE NARROWS",   1, 0, 3,  64, 15, 0.25f, 0.30f, 0.26f, 4, false, 0.00f, 4, 2, 0, 2, 2, 0, 0.00f, 606);
    CAMPAIGN[6]  = mkStage("TURRET ROW",    1, 0, 3,  62, 19, 0.10f, 0.35f, 0.28f, 4, true,  0.00f, 2, 1, 2, 0, 2, 3, 0.00f, 707);
    CAMPAIGN[7]  = mkStage("THE WATCHER",   1, 2, 0, 100, 20, 0.10f, 0.30f, 0.24f, 4, false, 0.00f, 0, 0, 0, 0, 0, 0, 0.00f, 808, 10);
    CAMPAIGN[8]  = mkStage("WILDLINE",      2, 0, 3,  60, 18, 0.15f, 0.60f, 0.32f, 5, true,  0.12f, 3, 2, 1, 2, 0, 1, 0.12f, 909);
    CAMPAIGN[9]  = mkStage("GAUNTLET",      2, 0, 4,  80, 17, 0.15f, 0.45f, 0.30f, 5, true,  0.06f, 4, 2, 2, 2, 2, 2, 0.10f, 1010);
    CAMPAIGN[10] = mkStage("HAIRPIN HELL",  2, 0, 3,  66, 16, 0.20f, 0.50f, 0.40f, 7, true,  0.00f, 3, 2, 2, 2, 2, 1, 0.08f, 1111);
    CAMPAIGN[11] = mkStage("KING NOOP",     2, 3, 0, 120, 19, 0.15f, 0.55f, 0.30f, 5, true,  0.08f, 0, 0, 0, 0, 0, 0, 0.00f, 1212, 12);
    // the ride gets bigger as you go: bike, car, truck, bus, semi, then more and more trailers
    static const int VEH[NSTAGES] = { 0, 0, 1, 1, 2, 2, 3, 3, 4, 5, 6, 7 };
    for (int i = 0; i < NSTAGES; i++) CAMPAIGN[i].veh = VEH[i];
}
static int endlessVeh(int n) { return tmin(9, (n - 1) / 2); }

// Endless mode: stage n (1-based) is rolled from its number. Every 4th is a boss.
static StageDef endlessStage(int n) {
    uint32_t s = 0xA5F00Du + (uint32_t)n * 7919u;
    for (int i = 0; i < 4; i++) xrand(s);
    float d = tmin(1.0f, (n - 1) / 18.0f);
    int world = ((n - 1) / 4) % 3;
    static const char* A[] = { "RUSTY", "MOLTEN", "SILENT", "CROOKED", "HOLLOW", "RAPID", "FERAL", "TANGLED", "VELVET", "BROKEN", "NEON", "GRIM" };
    static const char* B[] = { "BEND", "ROAD", "RUN", "PASS", "CURL", "TWIST", "SWEEP", "COIL", "DRIFT", "KNOT" };
    char name[32];
    snprintf(name, sizeof name, "%s %s", A[xrand(s) % 12], B[xrand(s) % 10]);
    if (n % 4 == 0) {
        int kind = ((n / 4 - 1) % 3) + 1;
        int cycle = (n - 1) / 12;
        StageDef b = mkStage(BOSS_NAMES[kind], world, kind, 0, 110, 21 - 3 * d, 0.1f + 0.1f * d, 0.2f + 0.4f * d, 0.22f + 0.1f * d, 3 + (int)(d * 3),
                       d > 0.4f, d > 0.6f ? 0.06f : 0, 0, 0, 0, 0, 0, 0, 0, s, 8 + kind * 2 + cycle * 3);
        b.veh = endlessVeh(n);
        return b;
    }
    int budget = 3 + (int)(d * 9);
    int c[6] = { 0, 0, 0, 0, 0, 0 };
    for (int i = 0; i < budget; i++) c[xrand(s) % 6]++;
    if (d < 0.2f) c[5] = 0;
    StageDef r = mkStage(name, world, 0, 3, 60 + 4 * d, 22 - 6 * d, 0.05f + 0.2f * d * frand(s), 0.1f + 0.5f * d, 0.22f + 0.16f * d * frand(s), 3 + (int)(d * 4 * frand(s) + 0.5f),
                   d > 0.25f && frand(s) < 0.6f, d > 0.5f && frand(s) < 0.4f ? 0.08f : 0, c[0], c[1], c[2], c[3], c[4], c[5], d > 0.4f ? 0.08f * d : 0, s);
    r.veh = endlessVeh(n);
    return r;
}

// The arcade run is one long road cut into sections. The first 12 are hand-tuned (every 4th is a boss),
// after that they are rolled with rising difficulty. The world changes after each boss, the ride upgrades as you go.
static StageDef runSection(int n) {
    if (n < NSTAGES) return CAMPAIGN[n];
    StageDef d = endlessStage(n + 1);
    d.veh = tmin(9, 7 + (n - 11) / 3);
    return d;
}

struct Track {
    float cx = 320, cy = 170;                 // screen anchor for messages
    float baseW = 20, baseWT = 20, pulse = 0, pulseT = 0, wideMul = 1, wob = 0.25f, wobNow = 0.25f, harm = 3, clock = 0;
    float px[TN], py[TN], nx[TN], ny[TN], hw[TN], cum[TN], born[TN];
    int tail = 0, head = 0;                   // absolute sample range [tail, head)
    // the road layer: position, heading, curvature, target curvature, samples left in this piece
    float gx = 0, gy = 0, gh = 0, gk = 0, gkT = 0, rmin = 40, clear = 70; int segLeft = 0; int lastSign = 1;
    uint32_t gs = 1;
};

static inline float wrapS(float s) { return s; }
static inline float dS(float a, float b) { return b - a; }

static inline void genStep(float& x, float& y, float& h, float& k, float kT) {
    k += (kT - k) * 0.12f; h += k * SP; x += cosf(h) * SP; y += sinf(h) * SP;
}

// picks the next piece of road: a straight or a bend. Several random candidates are tried and the first
// one that keeps clear of the road already laid (and of itself) wins, so the road never crosses itself.
static void trackNewSegment(Track& T) {
    float d = tclamp((T.wobNow - 0.2f) / 0.2f, 0.0f, 1.0f), hz = tclamp((T.harm - 3) / 4.0f, 0.0f, 1.0f);
    int gapIdx = (int)(T.clear * 1.8f / SP);
    float bestScore = -1; float bestK = 0; int bestLen = 20;
    for (int c = 0; c < 10; c++) {
        float kT; int len;
        if (c < 8 && frand(T.gs) < 0.28f - 0.14f * d) { kT = 0; len = (int)frange(T.gs, 14, 46 - 22 * d); }
        else {
            float R = T.rmin + T.rmin * 2.0f * powf(frand(T.gs), 1 + 2 * d) * (1 - 0.35f * d);
            float ang = frange(T.gs, 0.6f, 1.5f + 1.5f * d);
            int sg = frand(T.gs) < 0.45f + 0.4f * hz ? -T.lastSign : T.lastSign;
            if (c >= 8) sg = c == 8 ? 1 : -1;
            kT = sg / R; len = (int)(ang * R / SP);
        }
        // simulate it plus a short run-out, checking clearance
        float x = T.gx, y = T.gy, h = T.gh, k = T.gk, score = 1e9f;
        static float sx[400], sy[400]; int n = 0;
        int total = tmin(len + 50, 400);
        for (int i = 0; i < total && score >= 0; i++) {
            genStep(x, y, h, k, i < len ? kT : 0);
            sx[n] = x; sy[n] = y; n++;
            if (i & 1) continue;
            int absI = T.head + i;
            for (int j = T.tail; j < absI - gapIdx && j < T.head; j += 2) {
                int r = j % TN; float dx = x - T.px[r], dy = y - T.py[r]; float d2 = dx * dx + dy * dy;
                if (d2 < score * score) score = sqrtf(d2);
            }
            for (int j = 0; j < n - 1 - gapIdx; j += 2) {
                float dx = x - sx[j], dy = y - sy[j]; float d2 = dx * dx + dy * dy;
                if (d2 < score * score) score = sqrtf(d2);
            }
        }
        if (score >= T.clear) { bestK = kT; bestLen = len; bestScore = score; break; }
        if (score > bestScore) { bestScore = score; bestK = kT; bestLen = len; }
    }
    T.gkT = bestK; T.segLeft = tmax(4, bestLen);
    if (bestK != 0) T.lastSign = bestK > 0 ? 1 : -1;
}

// lays road until `untilAbs`
static void trackGrow(Track& T, int untilAbs) {
    while (T.head < untilAbs && T.head - T.tail < TN - 2) {
        if (T.segLeft <= 0) trackNewSegment(T);
        T.segLeft--;
        if (T.head > T.tail) genStep(T.gx, T.gy, T.gh, T.gk, T.gkT);
        int r = T.head % TN;
        T.px[r] = T.gx; T.py[r] = T.gy; T.nx[r] = -sinf(T.gh); T.ny[r] = cosf(T.gh);
        T.cum[r] = T.head == T.tail ? 0 : T.cum[(T.head + TN - 1) % TN] + SP;
        T.born[r] = T.clock; T.hw[r] = 0;
        T.head++;
    }
}
static float trackHW(const Track& T, int i) {
    float age = tclamp((T.clock - T.born[i % TN]) / 0.35f, 0.0f, 1.0f);
    float grow = 1 - (1 - age) * (1 - age);
    return tmax(7.0f, T.baseW * T.wideMul * (1 + T.pulse * sinf(0.0368f * i - T.pulseT * 1.9f))) * grow;
}
// road shape for a section; the width eases over, new bends use the new rules right away
static void trackRetune(Track& T, const StageDef& sd) {
    // the bigger the vehicle, the wider the road, the less it breathes and the gentler the bends
    int v = tclamp(sd.veh, 0, 9);
    float widen = tclamp(v - 1, 0, 5) * 1.4f, rmin = 38.0f + 6.0f * tmin(v, 7);
    float pulseK = v <= 1 ? 1.0f : v <= 3 ? 0.5f : 0.4f;
    T.baseWT = sd.width + widen; T.pulse = sd.pulse * pulseK; T.wob = T.wobNow = sd.wobble; T.harm = (float)sd.harm;
    T.clear = 2 * (tmax(T.baseW, T.baseWT) * 1.3f + 9) + 4;
    T.rmin = tmax(T.clear * 0.5f + 2, rmin);
}
static void trackSetup(Track& T, const StageDef& sd, uint32_t seed) {
    T = Track();
    T.gs = seed * 2246822519u + 3266489917u; if (!T.gs) T.gs = 1;
    trackRetune(T, sd); T.baseW = T.baseWT; trackRetune(T, sd);
    T.gh = frange(T.gs, 0, TAU); T.gx = 0; T.gy = 0;
    // a straight run-up so the start line (and a long trailer) has room
    T.gkT = 0; T.gk = 0; T.segLeft = 80;
    T.clock = -10;
    trackGrow(T, 56 + AHEAD);
    T.clock = 0;
    for (int i = T.tail; i < T.head; i++) T.hw[i % TN] = trackHW(T, i);
}
static void trackReshape(Track& T, uint32_t& s) { T.wobNow = tmin(0.42f, T.wob * frange(s, 1.0f, 1.35f)); }
static void trackUpdate(Track& T, float dt, float k, float wideTarget) {
    T.clock += dt;
    T.pulseT += dt * k;
    T.baseW += (T.baseWT - T.baseW) * tmin(1.0f, dt * 0.5f);
    T.wideMul += (wideTarget - T.wideMul) * tmin(1.0f, dt * 4);
    for (int i = T.tail; i < T.head; i++) T.hw[i % TN] = trackHW(T, i);
}
static void trackShift(Track& T, float dx, float dy) {
    for (int i = T.tail; i < T.head; i++) { int r = i % TN; T.px[r] += dx; T.py[r] += dy; }
    T.gx += dx; T.gy += dy;
}

struct TFrame { float x, y, nx, ny, hw, tx, ty; };
static inline float clampS(const Track& T, float s) { return tclamp(s, (float)T.tail, (float)T.head - 1.001f); }
static TFrame trackFrame(const Track& T, float s) {
    s = clampS(T, s); int i = (int)floorf(s);
    int a = i % TN, b = (i + 1) % TN; float t = s - i;
    TFrame f;
    f.x = lerpf(T.px[a], T.px[b], t); f.y = lerpf(T.py[a], T.py[b], t);
    float nx = lerpf(T.nx[a], T.nx[b], t), ny = lerpf(T.ny[a], T.ny[b], t), l = sqrtf(nx * nx + ny * ny); if (l < 1e-5f) l = 1;
    f.nx = nx / l; f.ny = ny / l; f.tx = f.ny; f.ty = -f.nx;
    f.hw = lerpf(T.hw[a], T.hw[b], t);
    return f;
}
static void trackAt(const Track& T, float s, float latN, float& x, float& y) {
    TFrame f = trackFrame(T, s); x = f.x + f.nx * latN * f.hw; y = f.y + f.ny * latN * f.hw;
}
static float cumAt(const Track& T, float s) {
    float c = clampS(T, s); int i = (int)floorf(c);
    return lerpf(T.cum[i % TN], T.cum[(i + 1) % TN], c - i) + (s - c) * SP;
}
static bool onRoad(const Track& T, float s) { return s >= T.tail && s <= T.head - 1.001f; }

struct Proj { float s, lat, hw, qx, qy, nx, ny, d2; };
static Proj trackProject(const Track& T, float x, float y, int hint, int win) {
    Proj best; best.d2 = 1e30f; best.s = (float)tclamp(hint, T.tail, T.head - 2); best.lat = 0; best.hw = 10; best.qx = x; best.qy = y; best.nx = 0; best.ny = 1;
    int h = tclamp(hint, T.tail, T.head - 2);
    for (int i = tmax(T.tail, h - win); i <= tmin(T.head - 2, h + win); i++) {
        int a = i % TN, b = (i + 1) % TN;
        float ax = T.px[a], ay = T.py[a], ex = T.px[b] - ax, ey = T.py[b] - ay, L2 = ex * ex + ey * ey;
        float t = L2 > 1e-6f ? tclamp(((x - ax) * ex + (y - ay) * ey) / L2, 0.0f, 1.0f) : 0;
        float qx = ax + ex * t, qy = ay + ey * t, d2 = (x - qx) * (x - qx) + (y - qy) * (y - qy);
        if (d2 < best.d2) { best.d2 = d2; best.s = i + t; best.qx = qx; best.qy = qy; }
    }
    TFrame f = trackFrame(T, best.s);
    best.nx = f.nx; best.ny = f.ny; best.hw = f.hw;
    best.lat = (x - best.qx) * f.nx + (y - best.qy) * f.ny;
    return best;
}
