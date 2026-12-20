#pragma once
// Simulation: the player car (steered by raw mouse motion), enemies, blockages, perks, bosses, laps and timers.

enum { E_CRAWLER, E_SPINNER, E_GATE, E_PULSER, E_CONE, E_TURRET, E_CHASER };
struct Enemy { int type; float s, lat, spd, ph, a, t; float x, y, vx, vy, r, life, fire; bool alive; };

enum { P_GEM, P_SHIELD, P_SLOW, P_WIDE, P_MAGNET, P_HEART, P_TIME, P_SHRINK, P_CORE, P_COUNT };
static const char* PERK_NAMES[P_COUNT] = { "GEM", "SHIELD", "SLOW-MO", "WIDE LOAD", "MAGNET", "HEART", "+8 SECONDS", "SHRINK", "CORE" };
static const char PERK_ICON[P_COUNT] = { ' ', 'S', 'Z', 'W', 'M', '+', 'T', '*', ' ' };
static const uint32_t PERK_COL[P_COUNT] = { 0xFFFFE040u, 0xFFFFC040u, 0xFFFF60C0u, 0xFF40E080u, 0xFF4080FFu, 0xFF5050FFu, 0xFF40FFFFu, 0xFFFF80FFu, 0xFFFFFFFFu };
struct Pickup { int type; float s, lat, x, y, t; bool free, alive; };
struct Bullet { float x, y, vx, vy, r, life; uint32_t col; };
struct Laser { float ang, angVel, warn, fire, width; };
struct Bolt { float x0, y0, t; };
struct Particle { float x, y, vx, vy, life, max, size, drag; uint32_t col; bool add; };

struct Boss { int kind; float hp, maxhp, x, y, t, atk, atk2, ang, flash, dieT, shuffleT; int phase, step; bool alive, dying; };

struct Player {
    float x, y, s, latN, heading, r, prog, bestProg, invuln, speed, trailT, scrapeT, vx, vy;
    float jx[10], jy[10], js[10], jl[10];
    int lap, hits;
};

struct Game {
    StageDef sd;   // the current section of the run
    Track tr; Player pl; Boss boss;
    std::vector<Enemy> en; std::vector<Pickup> pk; std::vector<Bullet> bu; std::vector<Laser> lz; std::vector<Bolt> bolts; std::vector<Particle> pa;
    float time, timeLeft, countdown; int hearts, maxHearts, gems, score, runScore;
    int shield; float slowT, wideT, magnetT, shrinkT;
    float shake, hitFlash, chaserT, coreT, perkT, msgT, endT, lapFlash, goT;
    char msg[48];
    bool cleared, failed, started; int failReason;
    int medal, bonusTime, bonusHearts;
    bool bot, invincible;
    int vehicle; float thrust;
    int nj, nb, nc; float bx[64], by[64]; float hitX, hitY;
    int smashed;
    // the bed/trailer grinding along a wall: costs a heart only if it keeps grinding
    bool rearScrape; float strain, scrapeX, scrapeY;
    bool offroad;
    // checkpoint rings along the road: next one to hit, how many, spacing (samples), time each one adds
    int cpNext, cpCount; float cpGap, cpBonus, cpFlash, cpNextS;
    // the run: which section of the road you're on, its checkpoints, the big banners between sections
    int section, secCps, secCpDone; bool musicReq;
    float bannerT, ghostT, flashT; char banner[48], banner2[64];
    // streaming road: where the stage starts/ends (absolute samples), how far content has been spawned
    float startS, goalS; int spawnedTo; float acc[8], gemAcc, perkAcc;
    // camera: the world is shifted by whole pixels; camX/camY add up the total for the scrolling ground
    int hurtBy[12];
    int camX, camY; float camAccX, camAccY, camDirX, camDirY, bossTX, bossTY;
    uint32_t rng;
};
static Game G;

// ---- solid scenery: the trees / rocks / cacti / buildings painted into the ground tile ----
// Stored in tile coordinates (the tile repeats every W x H px). Anything the road runs over doesn't count.
struct Prop { float x, y, r, w, h; bool rect; };
static std::vector<Prop> g_props;
static void buildBg(int world);
static int g_bgWorld = -1;
static const Prop* propAtTile(float tx, float ty, float rad) {
    for (auto& pr : g_props) {
        if (pr.rect) {
            float cx = tclamp(tx, pr.x, pr.x + pr.w), cy = tclamp(ty, pr.y, pr.y + pr.h);
            if ((tx - cx) * (tx - cx) + (ty - cy) * (ty - cy) < rad * rad) return &pr;
        } else if ((tx - pr.x) * (tx - pr.x) + (ty - pr.y) * (ty - pr.y) < (pr.r + rad) * (pr.r + rad)) return &pr;
    }
    return 0;
}
static bool onRoadAt(float x, float y, float hint, float margin) {
    Proj q = trackProject(G.tr, x, y, (int)hint, 40);
    return q.d2 < 1e29f && fabsf(q.lat) < q.hw + margin && q.s > G.tr.tail + 1 && q.s < G.tr.head - 2;
}
static void toTile(float x, float y, float& tx, float& ty) {
    tx = fmodf(x - G.camX, (float)W); if (tx < 0) tx += W;
    ty = fmodf(y - G.camY, (float)H); if (ty < 0) ty += H;
}
// solid scenery at screen point (x, y) for something of radius rad?
static bool solidAt(float x, float y, float rad, float hint) {
    float tx, ty; toTile(x, y, tx, ty);
    if (!propAtTile(tx, ty, rad)) return false;
    return !onRoadAt(x, y, hint, 2);
}
// push a point out of whatever it's stuck in; true if it was stuck
static bool pushOut(float& x, float& y, float rad, float hint) {
    float tx, ty; toTile(x, y, tx, ty);
    const Prop* pr = propAtTile(tx, ty, rad);
    if (!pr || onRoadAt(x, y, hint, 2)) return false;
    if (pr->rect) {
        float l = tx - (pr->x - rad), r = (pr->x + pr->w + rad) - tx, u = ty - (pr->y - rad), d = (pr->y + pr->h + rad) - ty;
        float m = tmin(tmin(l, r), tmin(u, d));
        if (m == l) x -= l; else if (m == r) x += r; else if (m == u) y -= u; else y += d;
    } else {
        float dx = tx - pr->x, dy = ty - pr->y, d = sqrtf(dx * dx + dy * dy) + 1e-4f, need = pr->r + rad - d;
        x += dx / d * need; y += dy / d * need;
    }
    return true;
}

static float slowK() { return G.slowT > 0 ? 0.4f : 1.0f; }
static void say(const char* m) { snprintf(G.msg, sizeof G.msg, "%s", m); G.msgT = 1.6f; }

// ---- vehicles: you start on a bike and get a bigger ride as you go; each one is longer and harder to fit ----
//  0 BIKE   tiny, goes exactly where the mouse goes      1 CAR    a bit wider, flattens cones
//  2 TRUCK  long rigid bed, also flattens crawlers       3 BUS    longer still
//  4 SEMI   cab + trailer on a hitch, also flattens chasers
//  5+ ROAD TRAIN: one more trailer per tier (x2, x3 ... x6). Only the cab gets hurt; the rest must clear the scenery.
static int vehTrailers(int v) { return v >= 4 ? v - 3 : 0; }
static int vehJoints(int v) { return v <= 1 ? 0 : v <= 3 ? 1 : 1 + vehTrailers(v); }
static float vehRadius(int v) { return v == 0 ? 2.4f : v == 1 ? 3.0f : v == 2 ? 4.0f : 4.4f; }
static float vehJointLen(int v, int j) {
    if (v == 2) return 22;
    if (v == 3) return 30;
    return j == 0 ? 10.0f : j == 1 ? 30.0f : 26.0f;
}
static const char* vehName(int v) {
    static const char* N[5] = { "BIKE", "CAR", "TRUCK", "BUS", "SEMI" };
    static char buf[24];
    if (v < 5) return N[tclamp(v, 0, 4)];
    snprintf(buf, sizeof buf, "ROAD TRAIN x%d", vehTrailers(v));
    return buf;
}
static const char* vehTip(int v) {
    switch (v) {
    case 0: return "SMALL AND NIMBLE. GOES EXACTLY WHERE YOUR MOUSE GOES";
    case 1: return "A LITTLE WIDER, AND HEAVY ENOUGH TO FLATTEN CONES";
    case 2: return "LONG BED: KEEP IT OFF ROCKS AND CACTI. FLATTENS CONES AND CRAWLERS";
    case 3: return "EVEN LONGER: SWING WIDE ON BENDS. FLATTENS CONES AND CRAWLERS";
    case 4: return "THE TRAILER CUTS CORNERS. FLATTENS CONES, CRAWLERS AND CHASERS";
    default: return "EVERY TRAILER CUTS THE CORNER A BIT MORE. FLATTENS CONES, CRAWLERS, CHASERS";
    }
}
// big enough to just run this thing over?
static bool vehSmashes(int type) {
    int v = G.vehicle;
    return (type == E_CONE && v >= 1) || (type == E_CRAWLER && v >= 2) || (type == E_CHASER && v >= 4);
}

static void addP(float x, float y, float vx, float vy, float life, float size, uint32_t col, bool add, float drag = 2) {
    if (G.pa.size() > 1500) return;
    Particle p = { x, y, vx, vy, life, life, size, drag, col, add }; G.pa.push_back(p);
}
static void burst(float x, float y, int n, float spd, uint32_t col, float life = 0.5f, bool add = true, float size = 1.5f) {
    for (int i = 0; i < n; i++) { float a = rnd(0, TAU), v = rnd(0.2f, 1.0f) * spd; addP(x, y, cosf(a) * v, sinf(a) * v, life * rnd(0.6f, 1.2f), size * rnd(0.6f, 1.3f), col, add); }
}

// ---- placement ----
static void enemyPos(Enemy& e);
static void placeJoints();
static void buildBody();
static float jointLen(int j);
// signed distance in pixels along the track from a to b
static float alongPx(float a, float b) { return cumAt(G.tr, b) - cumAt(G.tr, a); }
static float cpS(int i) { return G.cpNextS + (i - G.cpNext) * G.cpGap; }
// no placing things on the start line, the finish line, or road that is about to crumble / not laid yet
static bool zoneBlocked(float s, float r) {
    if (s < G.tr.tail + 30 || s > G.tr.head - 4) return true;
    float a = (s - G.startS) * SP;
    if (a > -44 - r && a < 40 + r) return true;
    if (G.sd.laps > 0 && fabsf(s - G.goalS) * SP < 24 + r) return true;
    return false;
}
// how much room an object needs around it (px), for keeping things apart
static float enemyRoom(const Enemy& e) {
    switch (e.type) {
    case E_CRAWLER: return 9; case E_CONE: return 6; case E_PULSER: { TFrame f = trackFrame(G.tr, e.s); return f.hw * 0.72f + 3; }
    default: return 8;
    }
}
// true when a thing of radius r at track spot (s, latN) would overlap anything already placed
static bool spotBlocked(float s, float latN, float r, const Enemy* skip = 0) {
    float x, y; trackAt(G.tr, s, latN, x, y);
    TFrame f = trackFrame(G.tr, s);
    if (fabsf(latN) * f.hw > f.hw - 3) return true;
    if (zoneBlocked(s, r)) return true;
    for (auto& e : G.en) {
        if (&e == skip || !e.alive || e.type == E_TURRET || e.type == E_CHASER) continue;
        float al = fabsf(alongPx(e.s, s));
        if (e.type == E_SPINNER) { if (al < f.hw + r + 6) return true; continue; }
        if (e.type == E_GATE) { if (al < r + 9) return true; continue; }
        float dx = x - e.x, dy = y - e.y, need = r + enemyRoom(e) + 4;
        if (dx * dx + dy * dy < need * need) return true;
    }
    for (auto& q : G.pk) {
        if (!q.alive) continue;
        float dx = x - q.x, dy = y - q.y, need = r + (q.type == P_GEM ? 4.0f : 8.0f) + 4;
        if (dx * dx + dy * dy < need * need) return true;
    }
    return false;
}
// for things that span the whole road (spinners, gates): nothing may sit within `reach` px along the track
static bool spanBlocked(float s, float reach) {
    if (zoneBlocked(s, reach)) return true;
    for (auto& e : G.en) {
        if (!e.alive || e.type == E_TURRET || e.type == E_CHASER) continue;
        float extra = (e.type == E_SPINNER) ? trackFrame(G.tr, e.s).hw : enemyRoom(e);
        if (fabsf(alongPx(e.s, s)) < reach + extra + 4) return true;
    }
    for (auto& q : G.pk) if (q.alive && fabsf(alongPx(q.s, s)) < reach + 8) return true;
    return false;
}
static float enemyNeed(const Enemy& e) {
    TFrame f = trackFrame(G.tr, e.s);
    switch (e.type) {
    case E_SPINNER: return f.hw + 2;
    case E_GATE: return 5;
    case E_CRAWLER: return 9 + e.a * f.hw * 0.5f;
    case E_PULSER: return f.hw * 0.72f + 3;
    default: return 6;
    }
}
static bool enemyFits(const Enemy& e) {
    if (e.type == E_SPINNER || e.type == E_GATE) return !spanBlocked(e.s, enemyNeed(e));
    return !spotBlocked(e.s, e.lat, enemyNeed(e));
}
// one enemy of `type` somewhere in [s0, s1); nudged along until it has room, dropped if the stretch is full
static void placeEnemyIn(int type, float s0, float s1) {
    {
        Enemy e; memset(&e, 0, sizeof e);
        e.type = type; e.alive = true;
        e.s = frange(G.rng, s0, s1);
        e.ph = frange(G.rng, 0, TAU);
        if (type == E_TURRET) {
            // turrets sit beside the road, never on top of another stretch of it
            e.lat = frand(G.rng) < 0.5f ? -1.0f : 1.0f; e.fire = frange(G.rng, 1.0f, 2.5f); e.r = 7;
            enemyPos(e);
            for (int i = G.tr.tail; i < G.tr.head; i += 2) {
                TFrame f = trackFrame(G.tr, (float)i);
                float dx = e.x - f.x, dy = e.y - f.y;
                if (dx * dx + dy * dy < (f.hw + 14) * (f.hw + 14)) return;
            }
            for (auto& o : G.en) if (o.type == E_TURRET && fabsf(o.s - e.s) < 40) return;
            G.en.push_back(e);
            return;
        }
        switch (e.type) {
        case E_CRAWLER: e.lat = frange(G.rng, -0.4f, 0.4f); e.a = frange(G.rng, 0.2f, 0.5f); e.spd = frange(G.rng, 9, 20) * (frand(G.rng) < 0.5f ? -1.0f : 1.0f); e.r = 5; break;
        case E_SPINNER: e.a = frange(G.rng, 0, TAU); e.spd = frange(G.rng, 1.1f, 2.0f) * (frand(G.rng) < 0.5f ? -1.0f : 1.0f); break;
        case E_GATE: e.spd = frange(G.rng, 0.7f, 1.3f); break;
        case E_PULSER: e.lat = frange(G.rng, -0.45f, 0.45f); e.spd = frange(G.rng, 1.4f, 2.4f); break;
        case E_CONE: e.lat = frange(G.rng, -0.6f, 0.6f); e.r = 4; break;
        }
        // nudge it along the track until it has room; give up on it if the stretch is crowded
        float baseS = e.s, baseLat = e.lat; bool ok = false;
        for (int tries = 0; tries < 24 && !ok; tries++) {
            if (tries) { e.s = baseS + ((tries & 1) ? 1 : -1) * ((tries + 1) / 2) * 3.0f; if (e.type == E_CONE || e.type == E_PULSER || e.type == E_CRAWLER) e.lat = tclamp(baseLat + frange(G.rng, -0.3f, 0.3f), -0.6f, 0.6f); }
            enemyPos(e);
            ok = enemyFits(e);
        }
        if (!ok) return;
        G.en.push_back(e);
        // cones come in small clusters, staggered so the second one sits beside-and-behind the first
        if (e.type == E_CONE && frand(G.rng) < 0.6f) {
            Enemy e2 = e; e2.s = e.s + 7; e2.lat = tclamp(e.lat + (e.lat > 0 ? -0.5f : 0.5f), -0.65f, 0.65f);
            enemyPos(e2);
            if (enemyFits(e2)) G.en.push_back(e2);
        }
    }
}
static int pickPerk() {
    int pool[8]; int n = 0;
    pool[n++] = P_SHIELD; pool[n++] = P_SLOW; pool[n++] = P_WIDE; pool[n++] = P_MAGNET; pool[n++] = P_TIME; pool[n++] = P_SHRINK;
    if (G.hearts < G.maxHearts) { pool[n++] = P_HEART; pool[n++] = P_HEART; }
    return pool[xrand(G.rng) % n];
}
static void addPickup(int type, float s, float lat) {
    Pickup p; memset(&p, 0, sizeof p); p.type = type; p.s = wrapS(s); p.lat = lat; p.alive = true; p.t = frand(G.rng) * 5;
    trackAt(G.tr, p.s, p.lat, p.x, p.y);
    G.pk.push_back(p);
}
// a weaving line of 5 gems; slides along the track until the whole line is clear of everything else
static bool gemLineN(float s0, int n);
static void gemLine(float s0) { if (!gemLineN(s0, 5)) gemLineN(s0, 3); }
static bool gemLineN(float s0, int n) {
    for (int tries = 0; tries < 30; tries++) {
        float a = frange(G.rng, 0.2f, 0.55f), ph = frange(G.rng, 0, TAU), off = frange(G.rng, -0.2f, 0.2f);
        float s = s0 + ((tries & 1) ? 1 : -1) * ((tries + 1) / 2) * 7.0f;
        if (s < G.tr.tail + 30 || s + 40 > G.tr.head - 4) continue;
        // gems 15 px apart in real space (samples bunch up on the inside of bends, so step until far enough)
        float gs[5], gl[5]; float gx = 0, gy = 0; float cur = s;
        for (int i = 0; i < n; i++) {
            gl[i] = tclamp(off + a * sinf(ph + i * 0.7f), -0.65f, 0.65f);
            if (i > 0) for (int k = 0; k < 80; k++) { cur += 0.5f; float x, y; trackAt(G.tr, cur, gl[i], x, y); if ((x - gx) * (x - gx) + (y - gy) * (y - gy) >= 15 * 15) break; }
            gs[i] = cur; trackAt(G.tr, cur, gl[i], gx, gy);
        }
        bool ok = true;
        for (int i = 0; i < n && ok; i++) if (spotBlocked(gs[i], gl[i], 3)) ok = false;
        if (!ok) continue;
        for (int i = 0; i < n; i++) addPickup(P_GEM, gs[i], gl[i]);
        return true;
    }
    return false;
}
// a single pickup somewhere in [s0, s1] ahead, on a free spot
static bool placeFree(int type, float s0, float s1, float latMax) {
    float r = type == P_GEM ? 3.0f : type == P_CORE ? 8.0f : 7.0f;
    s1 = tmin(s1, G.tr.head - 6.0f); s0 = tmax(s0, G.tr.tail + 30.0f);
    if (s1 <= s0) return false;
    for (int tries = 0; tries < 40; tries++) {
        float s = frange(G.rng, s0, s1), lat = frange(G.rng, -latMax, latMax);
        if (!spotBlocked(s, lat, r)) { addPickup(type, s, lat); return true; }
    }
    return false;
}
// fills a freshly laid stretch of road [s0, s1) with this stage's mix: densities are "per leg"
static const int CHUNK = 50;
static void spawnChunk(float s0, float s1) {
    const StageDef& d = G.sd;
    float f = (s1 - s0) / LEG;
    // long vehicles need more room: their worlds get a little less clutter
    float dens = G.vehicle <= 1 ? 1.0f : G.vehicle <= 3 ? 0.75f : G.vehicle <= 5 ? 0.6f : 0.55f;
    if (!d.boss) {
        int cnt[6] = { d.crawlers, d.spinners, d.gates, d.pulsers, d.cones, d.turrets };
        int ty[6] = { E_CRAWLER, E_SPINNER, E_GATE, E_PULSER, E_CONE, E_TURRET };
        // big pieces first so the little ones fill in around them
        int order[6] = { 1, 2, 3, 0, 4, 5 };
        for (int oi = 0; oi < 6; oi++) {
            int i = order[oi];
            G.acc[i] += cnt[i] * f * dens;
            while (G.acc[i] >= 1) { G.acc[i] -= 1; placeEnemyIn(ty[i], s0, s1); }
        }
        G.perkAcc += 1.3f * f;
        while (G.perkAcc >= 1) { G.perkAcc -= 1; placeFree(pickPerk(), s0, s1, 0.4f); }
    }
    G.gemAcc += (d.boss ? 1.5f : 3.0f) * f;
    while (G.gemAcc >= 1) { G.gemAcc -= 1; gemLine(frange(G.rng, s0, s1 - 20)); }
    // the odd bonus cluster out in the open, for the shortcut-takers
    if (frand(G.rng) < 0.3f) {
        float s = frange(G.rng, s0, s1), side = frand(G.rng) < 0.5f ? -1.0f : 1.0f, lat = side * frange(G.rng, 1.9f, 3.0f);
        for (int i = 0; i < 4; i++) {
            float ss = s + i * 6, ll = lat + side * sinf(i * 1.3f) * 0.3f, x, y;
            trackAt(G.tr, ss, ll, x, y);
            if (onRoadAt(x, y, ss, 10) || solidAt(x, y, 6, ss)) continue;
            addPickup(P_GEM, ss, ll);
        }
    }
}

// ---- camera: the car stays on screen with the road ahead in view by sliding the whole world ----
static void worldShift(int dx, int dy) {
    if (!dx && !dy) return;
    float fx = (float)dx, fy = (float)dy;
    trackShift(G.tr, fx, fy);
    Player& p = G.pl;
    p.x += fx; p.y += fy;
    for (int j = 0; j < G.nj; j++) { p.jx[j] += fx; p.jy[j] += fy; }
    for (int i = 0; i < G.nb; i++) { G.bx[i] += fx; G.by[i] += fy; }
    G.hitX += fx; G.hitY += fy;
    for (auto& e : G.en) { e.x += fx; e.y += fy; }
    for (auto& q : G.pk) { q.x += fx; q.y += fy; }
    for (auto& b : G.bu) { b.x += fx; b.y += fy; }
    for (auto& q : G.pa) { q.x += fx; q.y += fy; }
    for (auto& b : G.bolts) { b.x0 += fx; b.y0 += fy; }
    G.boss.x += fx; G.boss.y += fy;
    G.camX += dx; G.camY += dy;
}
static void cameraUpdate(float dt, bool snap) {
    Player& p = G.pl;
    float ax, ay; trackAt(G.tr, p.s + 45, 0, ax, ay);
    float dx = ax - p.x, dy = ay - p.y, l = sqrtf(dx * dx + dy * dy);
    if (l > 1) { dx /= l; dy /= l; } else { dx = G.camDirX; dy = G.camDirY; }
    float kd = snap ? 1.0f : tmin(1.0f, dt * 2.2f);
    G.camDirX += (dx - G.camDirX) * kd; G.camDirY += (dy - G.camDirY) * kd;
    float tx = W * 0.5f - G.camDirX * 100, ty = H * 0.5f + 8 - G.camDirY * 62;
    float ex = tx - p.x, ey = ty - p.y;
    if (snap) { G.camAccX = ex; G.camAccY = ey; }
    else {
        float k = tmin(1.0f, dt * 3.5f);
        G.camAccX += ex * k; G.camAccY += ey * k;
        // never let the car get near the screen edge
        float m = 56;
        if (p.x + G.camAccX < m) G.camAccX = m - p.x;
        if (p.x + G.camAccX > W - m) G.camAccX = W - m - p.x;
        if (p.y + G.camAccY < m) G.camAccY = m - p.y;
        if (p.y + G.camAccY > H - m + 10) G.camAccY = H - m + 10 - p.y;
    }
    int ix = (int)floorf(G.camAccX + 0.5f), iy = (int)floorf(G.camAccY + 0.5f);
    G.camAccX -= ix; G.camAccY -= iy;
    worldShift(ix, iy);
    // bosses hover beside the road ahead of you
    float px = -G.camDirY, py = G.camDirX;
    G.bossTX = tclamp(W * 0.5f + G.camDirX * 80 + px * 85, 60.0f, W - 60.0f);
    G.bossTY = tclamp(H * 0.5f + 8 + G.camDirY * 48 + py * 60, 64.0f, H - 52.0f);
}
static void spawnAhead() {
    while (G.spawnedTo + CHUNK <= G.tr.head - 50) {
        if (G.spawnedTo < G.goalS - 10) spawnChunk((float)G.spawnedTo, (float)(G.spawnedTo + CHUNK));
        G.spawnedTo += CHUNK;
    }
}
// lays new road ahead of the car and lets the old end crumble away behind it
static void roadStream() {
    Track& T = G.tr; Player& p = G.pl;
    trackGrow(T, (int)p.s + AHEAD);
    int newTail = tmin((int)p.s - BEHIND, T.head - 40);
    static const uint32_t DEBRIS[3] = { 0xFF544A48u, 0xFF445062u, 0xFF32161Cu };
    while (T.tail < newTail) {
        // a few chunks of asphalt fall off the end
        for (int k = 0; k < 2; k++) {
            float x, y; trackAt(T, (float)T.tail, frange(G.rng, -1, 1), x, y);
            addP(x, y, rnd(-15, 15), rnd(-15, 15), rnd(0.4f, 0.8f), rnd(1.5f, 3.0f), DEBRIS[tclamp(G.sd.world, 0, 2)], false, 3);
        }
        T.tail++;
    }
    for (auto& e : G.en) if (e.type != E_CHASER && e.alive && e.s < T.tail + 3) { e.alive = false; burst(e.x, e.y, 6, 30, 0xFF808080u, 0.3f, false); }
    for (auto& q : G.pk) if (!q.free && q.alive && q.s < T.tail + 3) q.alive = false;
    spawnAhead();
}

// ---- the run: sections, bosses, upgrades ----
static const float TIME_MAX = 60;
static void bossBegin() {
    Boss& b = G.boss; b = Boss();
    b.kind = G.sd.boss; b.maxhp = b.hp = (float)G.sd.bossHp; b.alive = true;
    b.atk = 2.5f; b.atk2 = 4; b.phase = 1; b.shuffleT = 9;
    b.x = G.bossTX; b.y = G.bossTY;
    G.coreT = 1.5f; G.perkT = 8;
    burst(b.x, b.y, 60, 160, 0xFF6040FFu, 0.8f, true, 2.2f);
}
// a section is a run of checkpoints (each tops up the clock), or a boss to beat
static void sectionSetup() {
    const StageDef& d = G.sd;
    G.secCpDone = 0;
    if (d.boss) { G.secCps = 0; bossBegin(); G.timeLeft = tmin(TIME_MAX, tmax(G.timeLeft, d.timeLimit * 0.6f)); }
    else { G.secCps = tmax(1, d.laps * 3); G.cpBonus = floorf(d.timeLimit * 0.6f / G.secCps + 0.5f); }
}
// the new ride rolls out of the old one: the cab stays put and the new body is laid back along where the old one was
static void upgradeVehicle(int v) {
    Player& p = G.pl;
    float ox[12], oy[12]; int n = 0;
    ox[n] = p.x; oy[n] = p.y; n++;
    for (int j = 0; j < G.nj; j++) { ox[n] = p.jx[j]; oy[n] = p.jy[j]; n++; }
    float dx = -cosf(p.heading), dy = -sinf(p.heading);
    G.vehicle = v; G.nj = vehJoints(v);
    float ax = p.x, ay = p.y; int k = 1;
    for (int j = 0; j < G.nj; j++) {
        while (k < n) {
            float ex = ox[k] - ax, ey = oy[k] - ay, l = sqrtf(ex * ex + ey * ey);
            if (l > 2) { dx = ex / l; dy = ey / l; break; }
            k++;
        }
        float L = jointLen(j);
        ax += dx * L; ay += dy * L;
        p.jx[j] = ax; p.jy[j] = ay; p.js[j] = p.s; p.jl[j] = 0;
        while (k < n && (ox[k] - ax) * dx + (oy[k] - ay) * dy <= 0) k++;
    }
    p.r = vehRadius(v) * (G.shrinkT > 0 ? 0.55f : 1.0f);
    buildBody();
    G.ghostT = tmax(G.ghostT, 1.5f); p.invuln = tmax(p.invuln, 1.5f);
    G.hearts = tmin(G.maxHearts, G.hearts + 1);
    for (int i = 0; i < G.nb; i += 2) burst(G.bx[i], G.by[i], 6, 70, 0xFF60FFFFu, 0.5f);
    sfx(SFX_PERK);
}
static void sectionDone() {
    Player& p = G.pl;
    bool wasBoss = G.sd.boss != 0; int oldWorld = G.sd.world;
    G.section++;
    G.sd = runSection(G.section);
    trackRetune(G.tr, G.sd);
    if (!wasBoss) { G.score += 200; G.hearts = tmin(G.maxHearts, G.hearts + 1); }
    bool up = G.sd.veh > G.vehicle;
    if (up) upgradeVehicle(G.sd.veh);
    // a new world after every boss: the scenery swaps in a flash, and you get a moment to drive out of anything
    if (G.sd.world != oldWorld) { buildBg(G.sd.world); G.ghostT = tmax(G.ghostT, 2.0f); G.flashT = 0.5f; }
    // after a boss the checkpoints pick up again just ahead of you
    if (wasBoss) G.cpNextS = tmax(G.cpNextS, p.s + G.cpGap * 0.8f);
    sectionSetup();
    if (up) snprintf(G.banner, sizeof G.banner, "UPGRADE! %s", vehName(G.vehicle));
    else if (G.sd.boss) snprintf(G.banner, sizeof G.banner, "WARNING!");
    else snprintf(G.banner, sizeof G.banner, "SECTION %d", G.section + 1);
    if (G.sd.boss) snprintf(G.banner2, sizeof G.banner2, "%s APPROACHES. GRAB THE CORES TO HIT IT", BOSS_NAMES[G.sd.boss]);
    else if (up) snprintf(G.banner2, sizeof G.banner2, "SECTION %d: %s", G.section + 1, G.sd.name);
    else snprintf(G.banner2, sizeof G.banner2, "%s", G.sd.name);
    G.bannerT = 3.2f; G.musicReq = true;
    sfx(G.sd.boss ? SFX_LASERWARN : SFX_LAP);
}

static void gameStart(StageDef sd, int section = 0) {
    G = Game();
    G.sd = sd; G.section = section;
    G.vehicle = tclamp(sd.veh, 0, 9);
    G.rng = sd.seed * 747796405u + 2891336453u; if (!G.rng) G.rng = 1;
    trackSetup(G.tr, sd, sd.seed);
    G.time = 0; G.timeLeft = 25; G.countdown = 3.0f; G.started = false;
    G.maxHearts = 5; G.hearts = 3; G.gems = 0; G.score = 0; G.runScore = 0;
    G.shield = 0; G.slowT = G.wideT = G.magnetT = G.shrinkT = 0;
    G.shake = G.hitFlash = 0; G.chaserT = 4; G.coreT = 1.5f; G.perkT = 8; G.msgT = 0; G.endT = 0; G.lapFlash = 0;
    G.cleared = G.failed = false; G.failReason = 0; G.medal = 0; G.bot = false; G.invincible = false;
    Player& p = G.pl;
    if (g_bgWorld != sd.world) buildBg(sd.world);
    // a long road train needs its whole length of road behind the start line
    float bodyLen = 0; for (int j = 0; j < vehJoints(G.vehicle); j++) bodyLen += vehJointLen(G.vehicle, j);
    G.startS = tmax(56.0f, bodyLen / SP + 10);
    // arcade timer: a short clock to start with, every checkpoint ring tops it up. The road never ends.
    G.cpGap = LEG / 3.0f; G.cpCount = 1 << 30; G.cpNext = 0; G.cpNextS = G.startS + G.cpGap;
    G.goalS = 1e9f;
    G.spawnedTo = (int)G.startS + 30;
    for (int i = 0; i < 8; i++) G.acc[i] = frand(G.rng) * 0.8f;
    G.gemAcc = 0.6f; G.perkAcc = 0.5f;
    p.s = G.startS; p.latN = 0; p.r = vehRadius(G.vehicle); p.prog = 0; p.bestProg = 0; p.invuln = 0; p.lap = 0; p.hits = 0; p.speed = 0;
    trackAt(G.tr, p.s, 0, p.x, p.y);
    TFrame f = trackFrame(G.tr, p.s); p.heading = atan2f(f.ty, f.tx);
    G.nj = vehJoints(G.vehicle);
    placeJoints(); buildBody();
    // point the camera at the start right away, then lay content on the road already in view
    cameraUpdate(0, true);
    sectionSetup();
    spawnAhead();
}

// ---- damage ----
enum { HURT_WALL, HURT_ENEMY, HURT_SPINNER, HURT_GATE, HURT_BULLET, HURT_LASER, HURT_CHASER, HURT_PULSER, HURT_CONE, HURT_N };
static const char* HURT_NAMES[HURT_N] = { "wall", "crawler", "spinner", "gate", "bullet", "laser", "chaser", "pulser", "cone" };
static void playerHurt(int cause = HURT_ENEMY) {
    Player& p = G.pl;
    if (p.invuln > 0 || G.cleared || G.failed) return;
    p.hits++; G.hurtBy[cause]++;
    if (G.invincible) { p.invuln = 0.5f; return; }
    if (G.shield) {
        G.shield = 0; p.invuln = 0.9f; sfx(SFX_SHIELD); burst(p.x, p.y, 24, 90, 0xFFFFE080u, 0.5f); G.shake = 3; say("SHIELD BROKEN");
        return;
    }
    G.hearts--; p.invuln = 1.3f; G.shake = 6; G.hitFlash = 0.35f; sfx(SFX_HIT);
    burst(p.x, p.y, 26, 110, 0xFF40A0FFu, 0.45f);
    if (G.hearts <= 0) {
        G.failed = true; G.failReason = 0; G.endT = 0; sfx(SFX_FAIL);
        burst(p.x, p.y, 80, 160, 0xFF3060FFu, 0.9f, true, 2.2f); burst(p.x, p.y, 40, 60, 0xFF404040u, 1.2f, false, 2.5f);
        musicStop();
    }
}

static void enemyPos(Enemy& e) {
    const Track& T = G.tr;
    switch (e.type) {
    case E_CRAWLER: trackAt(T, e.s, tclamp(e.lat + e.a * sinf(e.ph + e.t * 2.1f), -0.8f, 0.8f), e.x, e.y); break;
    case E_SPINNER: case E_GATE: trackAt(T, e.s, 0, e.x, e.y); break;
    case E_PULSER: case E_CONE: trackAt(T, e.s, e.lat, e.x, e.y); break;
    case E_TURRET: { TFrame f = trackFrame(T, e.s); float o = (T.baseW + 20) * e.lat; e.x = f.x + f.nx * o; e.y = f.y + f.ny * o; } break;
    default: break;
    }
}
static float segDist(float px, float py, float ax, float ay, float bx, float by) {
    float ex = bx - ax, ey = by - ay, L2 = ex * ex + ey * ey;
    float t = L2 > 1e-6f ? tclamp(((px - ax) * ex + (py - ay) * ey) / L2, 0.0f, 1.0f) : 0;
    float dx = px - (ax + ex * t), dy = py - (ay + ey * t); return sqrtf(dx * dx + dy * dy);
}
static float pulserR(const Enemy& e, float hw) { return 3 + (hw * 0.72f - 3) * (0.5f + 0.5f * sinf(e.ph + e.t * e.spd)); }
static float gateGap(const Enemy& e) { return 0.55f * sinf(e.ph + e.t * e.spd); }
static float gateHalf() { return 8.5f + (G.sd.width - 15) * 0.25f + (G.vehicle <= 1 ? 0.0f : 2.0f); }
static void spinnerEnds(const Enemy& e, float& ax, float& ay, float& bx, float& by) {
    TFrame f = trackFrame(G.tr, e.s); float L = f.hw * 0.8f;
    ax = e.x + cosf(e.a) * L; ay = e.y + sinf(e.a) * L; bx = e.x - cosf(e.a) * L; by = e.y - sinf(e.a) * L;
}

static void fireBullet(float x, float y, float ang, float spd, uint32_t col, float r = 3) {
    if (G.bu.size() > 400) return;
    Bullet b = { x, y, cosf(ang) * spd, sinf(ang) * spd, r, 9, col }; G.bu.push_back(b);
}
static void spawnChaser(float x, float y) {
    Enemy e; memset(&e, 0, sizeof e); e.type = E_CHASER; e.alive = true; e.x = x; e.y = y; e.r = 5; e.life = 8.5f; G.en.push_back(e);
}
static void spawnCrawlerNear(float ds) {
    Enemy e; memset(&e, 0, sizeof e); e.type = E_CRAWLER; e.alive = true; e.s = G.pl.s + ds; e.lat = frange(G.rng, -0.3f, 0.3f);
    e.a = 0.4f; e.spd = (ds > 0 ? -1.0f : 1.0f) * frange(G.rng, 14, 22); e.r = 5; e.ph = frange(G.rng, 0, TAU); e.life = 14;
    float base = e.s; bool ok = false;
    for (int t = 0; t < 12 && !ok; t++) { e.s = base + (t & 1 ? 1 : -1) * ((t + 1) / 2) * 4.0f; enemyPos(e); ok = !spotBlocked(e.s, e.lat, 9); }
    if (!ok) return;
    burst(e.x, e.y, 14, 50, 0xFF30C0FFu, 0.4f); G.en.push_back(e);
}

// ---- boss ----
static void bossHit() {
    Boss& b = G.boss;
    if (!b.alive || b.dying) return;
    b.hp -= 1; b.flash = 0.25f; G.shake = tmax(G.shake, 4.0f); sfx(SFX_BOSSHIT);
    burst(b.x, b.y, 30, 140, 0xFF60E0FFu, 0.6f);
    G.score += 100;
    if (b.hp <= b.maxhp / 2 && b.phase == 1) { b.phase = 2; sfx(SFX_PHASE); say("PHASE 2"); G.shake = 8; }
    if (b.hp <= 0) {
        b.dying = true; b.dieT = 0; sfx(SFX_BOSSDIE); G.shake = 10;
        for (auto& u : G.bu) burst(u.x, u.y, 3, 40, u.col, 0.3f);
        G.bu.clear(); G.lz.clear();
        for (auto& e : G.en) if (e.type == E_CHASER || e.type == E_CRAWLER) { burst(e.x, e.y, 10, 60, 0xFF30C0FFu); e.alive = false; }
    }
}
static float angToPlayer(float x, float y) { return atan2f(G.pl.y - y, G.pl.x - x); }
static void ringShot(float x, float y, int n, float spd, float off, uint32_t col) {
    for (int i = 0; i < n; i++) fireBullet(x, y, off + TAU * i / n, spd, col);
    sfx(SFX_SHOOT);
}
static void bossUpdate(float dt) {
    Boss& b = G.boss;
    float k = slowK();
    if (b.flash > 0) b.flash -= dt;
    if (b.dying) {
        b.dieT += dt;
        if (rnd() < 0.5f) { burst(b.x + rnd(-24, 24), b.y + rnd(-24, 24), 12, 120, rnd() < 0.5f ? 0xFF40C0FFu : 0xFF40FFFFu, 0.6f, true, 2); G.shake = tmax(G.shake, 3.0f); }
        if (b.dieT > 2.2f && b.alive) {
            b.alive = false; burst(b.x, b.y, 160, 220, 0xFFFFFFFFu, 1.0f, true, 2.5f); G.shake = 12;
            G.score += 1000; G.timeLeft = tmin(TIME_MAX, G.timeLeft + 10); G.hearts = tmin(G.maxHearts, G.hearts + 1); sfx(SFX_CLEAR);
            sectionDone();
        }
        return;
    }
    b.t += dt * k;
    const Track& T = G.tr;
    bool p2 = b.phase == 2;
    b.shuffleT -= dt;
    if (b.shuffleT <= 0 && (G.sd.shuffle || b.kind == 3)) { b.shuffleT = b.kind == 3 ? 8.0f : 11.0f; trackReshape(G.tr, G.rng); say("THE ROAD TWISTS"); }
    // bosses glide along beside you
    // ...but hold still while lasers are up, or the beams would follow you around
    float gk = G.lz.empty() ? tmin(1.0f, dt * 1.6f) : 0.0f;
    float hx = b.x + (G.bossTX - b.x) * gk, hy = b.y + (G.bossTY - b.y) * gk;
    (void)T;
    if (b.kind == 1) {
        b.x = hx; b.y = hy;
        b.ang += (p2 ? 1.3f : 0.8f) * dt * k;
        b.atk -= dt * k;
        if (b.atk <= 0) { ringShot(b.x, b.y, p2 ? 16 : 12, p2 ? 58.0f : 46.0f, b.ang, 0xFF3070FFu); b.atk = p2 ? 1.8f : 2.5f; }
        b.atk2 -= dt * k;
        if (b.atk2 <= 0) {
            int c = 0; for (auto& e : G.en) if (e.alive && e.type == E_CRAWLER) c++;
            if (c < 6) { spawnCrawlerNear(frange(G.rng, 70, 110)); spawnCrawlerNear(frange(G.rng, 140, 190)); }
            b.atk2 = p2 ? 5.5f : 7.5f;
            if (p2) { float a = angToPlayer(b.x, b.y); for (int i = -1; i <= 1; i++) fireBullet(b.x, b.y, a + i * 0.18f, 70, 0xFF50B0FFu); }
        }
    } else if (b.kind == 2) {
        b.x = hx; b.y = hy + sinf(b.t * 1.3f) * 0.3f;
        b.atk -= dt * k;
        if (b.atk <= 0 && G.lz.empty()) {
            float a = angToPlayer(b.x, b.y);
            if (!p2) { Laser l = { a, 0, 1.0f, 0.45f, 7 }; G.lz.push_back(l); b.atk = 3.0f; }
            else {
                float dir = (b.step++ & 1) ? 1.0f : -1.0f;
                for (int i = 0; i < 3; i++) { Laser l = { a + TAU * i / 3 - dir * 0.35f, dir * 0.38f, 1.0f, 0.75f, 7 }; G.lz.push_back(l); }
                b.atk = 2.8f;
            }
            sfx(SFX_LASERWARN);
        }
        b.atk2 -= dt * k;
        if (b.atk2 <= 0) {
            float a = angToPlayer(b.x, b.y);
            if (p2) { for (int i = -1; i <= 1; i++) fireBullet(b.x, b.y, a + i * 0.22f, 72, 0xFFFF60C0u); } else fireBullet(b.x, b.y, a, 68, 0xFFFF60C0u);
            sfx(SFX_SHOOT); b.atk2 = p2 ? 1.2f : 1.8f;
        }
    } else {
        // the King circles around his spot instead of holding still
        b.x = hx; b.y = hy;
        if (G.lz.empty()) { G.boss.x += cosf(b.t * 1.1f) * 0.6f; G.boss.y += sinf(b.t * 1.5f) * 0.4f; }
        b.atk -= dt * k;
        if (b.atk <= 0 && G.lz.empty()) {
            int st = b.step++ % 4;
            float a = angToPlayer(b.x, b.y);
            if (st == 0) { int n = p2 ? 7 : 5; for (int i = 0; i < n; i++) fireBullet(b.x, b.y, a + (i - (n - 1) * 0.5f) * 0.16f, 78, 0xFF20D0FFu); sfx(SFX_SHOOT); b.atk = p2 ? 1.5f : 2.1f; }
            else if (st == 1) { ringShot(b.x, b.y, p2 ? 18 : 14, 54, rnd(0, TAU), 0xFF40A0FFu); b.atk = p2 ? 1.5f : 2.1f; }
            else if (st == 2) {
                float dir = rnd() < 0.5f ? -1.0f : 1.0f, off = a + 0.4f;
                for (int i = 0; i < 4; i++) { Laser l = { off + TAU * i / 4, dir * (p2 ? 0.6f : 0.45f), 1.1f, 0.8f, 6 }; G.lz.push_back(l); }
                sfx(SFX_LASERWARN); b.atk = 2.4f;
            } else {
                int n = p2 ? 3 : 2; for (int i = 0; i < n; i++) spawnChaser(b.x + rnd(-10, 10), b.y + rnd(-10, 10));
                burst(b.x, b.y, 20, 80, 0xFF4040FFu); b.atk = p2 ? 1.4f : 2.0f;
            }
        }
    }
}

static float jointLen(int j) {
    float sc = G.shrinkT > 0 ? 0.6f : 1.0f;
    return vehJointLen(G.vehicle, j) * sc;
}
// keeps joint j on the road; true if it had to be pushed back (a wall hit)
static bool jointClamp(int j) {
    Player& p = G.pl;
    Proj q = trackProject(G.tr, p.jx[j], p.jy[j], (int)p.js[j], 16);
    float lim = tmax(0.8f, q.hw - p.r);
    bool hit = false;
    if (fabsf(q.lat) > lim) { float sg = q.lat > 0 ? 1.0f : -1.0f; p.jx[j] = q.qx + q.nx * sg * lim; p.jy[j] = q.qy + q.ny * sg * lim; q.lat = sg * lim; hit = true; }
    p.js[j] = q.s; p.jl[j] = q.lat / tmax(1.0f, q.hw);
    return hit;
}
// lines the joints up behind the front along the road (stage start)
static void placeJoints() {
    Player& p = G.pl;
    float s = p.s, ax = p.x, ay = p.y;
    for (int j = 0; j < G.nj; j++) {
        float L = jointLen(j), x = ax, y = ay;
        for (int k = 0; k < 400; k++) { s -= 0.25f; trackAt(G.tr, s, 0, x, y); if ((x - ax) * (x - ax) + (y - ay) * (y - ay) >= L * L) break; }
        p.jx[j] = x; p.jy[j] = y; p.js[j] = wrapS(s); p.jl[j] = 0;
        ax = x; ay = y;
    }
}

// ---- player movement: drive anywhere. The road is fast, off-road is slow, scenery is solid ----
static bool playerMove(float dx, float dy) {
    Player& p = G.pl;
    const Track& T = G.tr;
    float len = sqrtf(dx * dx + dy * dy);
    int steps = tmax(1, (int)ceilf(len / 1.5f));
    float sx = dx / steps, sy = dy / steps;
    bool bump = false;
    for (int i = 0; i < steps; i++) {
        float nx = p.x + sx, ny = p.y + sy;
        // scenery blocks you; slide along it if you can
        if (G.ghostT <= 0 && solidAt(nx, ny, p.r, p.s)) {
            bump = true; G.hitX = nx; G.hitY = ny;
            if (!solidAt(nx, p.y, p.r, p.s)) ny = p.y;
            else if (!solidAt(p.x, ny, p.r, p.s)) nx = p.x;
            else { nx = p.x; ny = p.y; }
        }
        p.x = nx; p.y = ny;
        Proj q = trackProject(T, p.x, p.y, (int)p.s, 24);
        p.s = q.s; p.latN = q.lat / tmax(1.0f, q.hw);
        // the rest of the vehicle is dragged behind on rigid hitches; it gets shoved out of scenery
        for (int j = 0; j < G.nj; j++) {
            float ax = j == 0 ? p.x : p.jx[j - 1], ay = j == 0 ? p.y : p.jy[j - 1];
            float ex = p.jx[j] - ax, ey = p.jy[j] - ay, el = sqrtf(ex * ex + ey * ey), L = jointLen(j);
            if (el > 1e-4f) { p.jx[j] = ax + ex / el * L; p.jy[j] = ay + ey / el * L; }
            if (G.ghostT <= 0 && pushOut(p.jx[j], p.jy[j], p.r, p.s)) { G.rearScrape = true; G.scrapeX = p.jx[j]; G.scrapeY = p.jy[j]; }
        }
    }
    p.prog = tmax(p.prog, p.s - G.startS);
    if (len > 0.3f && G.nj == 0) {
        float h = atan2f(dy, dx), d = wrapAngle(h - p.heading);
        p.heading += d * tmin(1.0f, 0.25f + len * 0.08f);
    }
    if (G.nj > 0) p.heading = atan2f(p.y - p.jy[0], p.x - p.jx[0]);
    if (bump && p.scrapeT <= 0) {
        for (int i = 0; i < 4; i++) addP(G.hitX, G.hitY, rnd(-60, 60), rnd(-60, 60), 0.25f, 1.4f, 0xFFB0E0FFu, true);
        sfx(SFX_SCRAPE); p.scrapeT = 0.12f; G.shake = tmax(G.shake, 1.5f);
    }
    return bump;
}

// off the road you only get part of your mouse motion: the road is the fast way, grass/sand/streets are slow
static const float OFFROAD = 0.6f;
static void vehicleStep(float dt, float mdx, float mdy) {
    Player& p = G.pl;
    bool road = fabsf(p.latN) < 1.0f;
    float k = road ? 1.0f : OFFROAD;
    G.offroad = !road;
    if (!road && (mdx * mdx + mdy * mdy) > 0.5f && rnd() < 0.5f) {
        static const uint32_t DUST[3] = { 0xFF3C8A50u, 0xFF70A8D8u, 0xFF605060u };
        addP(p.x - cosf(p.heading) * 5, p.y - sinf(p.heading) * 5, rnd(-15, 15), rnd(-15, 15), 0.4f, 2.0f, DUST[tclamp(G.sd.world, 0, 2)], false, 3);
    }
    (void)dt;
    playerMove(mdx * k, mdy * k);
}

// every point of the vehicle's body, for collisions (front, then along each section to its rear)
static void buildBody() {
    Player& p = G.pl;
    G.nb = 0;
    G.bx[G.nb] = p.x; G.by[G.nb] = p.y; G.nb++;
    float ax = p.x, ay = p.y, run = 0;
    G.nc = 1;
    for (int j = 0; j < G.nj; j++) {
        float bx = p.jx[j], by = p.jy[j], L = sqrtf((bx - ax) * (bx - ax) + (by - ay) * (by - ay));
        int n = tmax(1, (int)ceilf(L / 4));
        for (int k = 1; k <= n && G.nb < 64; k++) {
            G.bx[G.nb] = lerpf(ax, bx, k / (float)n); G.by[G.nb] = lerpf(ay, by, k / (float)n); G.nb++;
            if (run + L * k / n <= 6) G.nc = G.nb;
        }
        run += L; ax = bx; ay = by;
    }
    if (G.nj == 0) G.nc = G.nb;
}
// hazards only hurt the cab (the first few px); the bed/trailer just has to stay on the road
static bool bodyHitCircle(float x, float y, float r, bool wholeBody = false) {
    float rr = (r + G.pl.r) * (r + G.pl.r);
    int n = wholeBody ? G.nb : G.nc;
    for (int i = 0; i < n; i++) { float dx = G.bx[i] - x, dy = G.by[i] - y; if (dx * dx + dy * dy < rr) return true; }
    return false;
}
static float bodySegDist(float ax, float ay, float bx, float by) {
    float m = 1e9f; for (int i = 0; i < G.nc; i++) m = tmin(m, segDist(G.bx[i], G.by[i], ax, ay, bx, by)); return m;
}

static void collectPickup(Pickup& k) {
    Player& p = G.pl;
    k.alive = false;
    uint32_t col = PERK_COL[k.type];
    switch (k.type) {
    case P_GEM: G.gems++; G.score += 25; sfx(SFX_GEM); burst(k.x, k.y, 6, 40, col, 0.3f); return;
    case P_CORE: sfx(SFX_CORE); { Bolt b = { k.x, k.y, 0 }; G.bolts.push_back(b); } burst(k.x, k.y, 20, 80, 0xFFFFFFFFu, 0.4f); G.coreT = 0.6f; return;
    case P_SHIELD: G.shield = 1; break;
    case P_SLOW: G.slowT = 6; break;
    case P_WIDE: G.wideT = 8; break;
    case P_MAGNET: G.magnetT = 10; break;
    case P_HEART: G.hearts = tmin(G.maxHearts, G.hearts + 1); break;
    case P_TIME: G.timeLeft += 8; break;
    case P_SHRINK: G.shrinkT = 8; break;
    }
    sfx(SFX_PERK); burst(k.x, k.y, 24, 90, col, 0.5f); say(PERK_NAMES[k.type]);
    (void)p;
}

// a big enough vehicle just drives over the small stuff
static void smash(Enemy& e) {
    e.alive = false; G.smashed++; G.score += 30;
    sfx(SFX_BOSSHIT); G.shake = tmax(G.shake, 2.5f);
    uint32_t col = e.type == E_CONE ? 0xFF2080FFu : e.type == E_CRAWLER ? 0xFF30C0FFu : 0xFF4040FFu;
    burst(e.x, e.y, 18, 90, col, 0.45f, false, 2.0f); burst(e.x, e.y, 10, 60, 0xFFFFFFFFu, 0.25f);
    if (G.msgT <= 0.6f) say("FLATTENED! +30");
}

static void gameUpdate(float dt, float mdx, float mdy) {
    Player& p = G.pl;
    float k = slowK();
    G.time += dt;
    if (G.shake > 0) G.shake = tmax(0.0f, G.shake - dt * 20);
    if (G.hitFlash > 0) G.hitFlash -= dt;
    if (G.msgT > 0) G.msgT -= dt;
    if (G.lapFlash > 0) G.lapFlash -= dt;
    if (G.goT > 0) G.goT -= dt;
    for (auto& q : G.pa) { q.x += q.vx * dt; q.y += q.vy * dt; float d = tmax(0.0f, 1 - q.drag * dt); q.vx *= d; q.vy *= d; q.life -= dt; }
    G.pa.erase(std::remove_if(G.pa.begin(), G.pa.end(), [](const Particle& q) { return q.life <= 0; }), G.pa.end());

    float wideTarget = G.wideT > 0 ? 1.35f : 1.0f;
    bool live = !G.cleared && !G.failed && G.countdown <= 0;
    roadStream();
    trackUpdate(G.tr, dt, G.countdown > 0 ? 0.3f : k, wideTarget);
    cameraUpdate(dt, false);

    // shrink/unshrink changes the hitch lengths
    for (int j = 0; j < G.nj; j++) {
        float ax = j == 0 ? p.x : p.jx[j - 1], ay = j == 0 ? p.y : p.jy[j - 1];
        float ex = p.jx[j] - ax, ey = p.jy[j] - ay, el = sqrtf(ex * ex + ey * ey), L = jointLen(j);
        if (el > 1e-4f) { p.jx[j] = ax + ex / el * L; p.jy[j] = ay + ey / el * L; }
    }
    buildBody();
    if (G.cpFlash > 0) G.cpFlash -= dt;

    if (G.countdown > 0) {
        int before = (int)ceilf(G.countdown);
        G.countdown -= dt;
        int after = (int)ceilf(G.countdown);
        if (G.countdown <= 0) { sfx(SFX_GO); G.started = true; G.goT = 0.8f; }
        else if (after != before) sfx(SFX_BEEP);
    }
    for (auto& e : G.en) if (e.type != E_CHASER) enemyPos(e);
    for (auto& q : G.pk) if (q.alive && !q.free) trackAt(G.tr, q.s, q.lat, q.x, q.y);

    if (G.cleared || G.failed) { G.endT += dt; return; }
    if (!live) return;

    // timers
    G.timeLeft -= dt;
    if (G.timeLeft <= 0) {
        G.timeLeft = 0; G.failed = true; G.failReason = 1; G.endT = 0; sfx(SFX_FAIL); musicStop(); return;
    }
    if (G.slowT > 0) G.slowT -= dt;
    if (G.wideT > 0) G.wideT -= dt;
    if (G.magnetT > 0) G.magnetT -= dt;
    if (G.shrinkT > 0) G.shrinkT -= dt;
    if (p.invuln > 0) p.invuln -= dt;
    if (p.scrapeT > 0) p.scrapeT -= dt;
    // body half-width: the bigger the vehicle, the less room on the road
    p.r = vehRadius(G.vehicle) * (G.shrinkT > 0 ? 0.55f : 1.0f);

    // move
    float ox = p.x, oy = p.y;
    G.rearScrape = false;
    vehicleStep(dt, mdx, mdy);
    buildBody();
    if (G.rearScrape) {
        G.strain += dt;
        for (int i = 0; i < 2; i++) addP(G.scrapeX, G.scrapeY, rnd(-50, 50), rnd(-50, 50), 0.25f, 1.2f, 0xFF40C0FFu, true);
        if (p.scrapeT <= 0) { sfx(SFX_SCRAPE); p.scrapeT = 0.1f; }
        if (G.strain > 0.45f) { G.strain = 0; G.hitX = G.scrapeX; G.hitY = G.scrapeY; playerHurt(HURT_WALL); }
    } else G.strain = tmax(0.0f, G.strain - dt * 0.6f);
    float mv = sqrtf((p.x - ox) * (p.x - ox) + (p.y - oy) * (p.y - oy));
    p.speed = lerpf(p.speed, dt > 0 ? mv / dt : 0, tmin(1.0f, dt * 10));
    p.trailT -= dt;
    if (mv > 0.5f && p.trailT <= 0) {
        p.trailT = 0.02f;
        addP(p.x - cosf(p.heading) * 4, p.y - sinf(p.heading) * 4, rnd(-8, 8), rnd(-8, 8), 0.35f, 1.3f, G.sd.world == 2 ? 0xFFFF40FFu : 0xFFB0B0B0u, G.sd.world == 2, 3);
    }

    if (G.ghostT > 0) G.ghostT -= dt;
    if (G.bannerT > 0) G.bannerT -= dt;
    if (G.flashT > 0) G.flashT -= dt;
    // checkpoint rings: drive through the next one (any part of the vehicle) for more time; the last of a section starts the next
    p.bestProg = tmax(p.bestProg, p.prog);
    if (!G.sd.boss) {
        float cs = cpS(G.cpNext);
        TFrame f = trackFrame(G.tr, cs);
        if (cs < G.tr.head - 2 && bodyHitCircle(f.x, f.y, f.hw + 4, true)) {
            G.cpNext++; G.cpNextS += G.cpGap; G.secCpDone++; p.lap = G.cpNext;
            G.timeLeft = tmin(TIME_MAX, G.timeLeft + G.cpBonus); G.cpFlash = 1.0f; G.lapFlash = 1.2f; G.score += 50;
            sfx(SFX_LAP); burst(f.x, f.y, 30, 120, 0xFF60FFFFu, 0.6f);
            say(fmt("CHECKPOINT +%d", (int)G.cpBonus).c_str());
            if (G.secCpDone >= G.secCps) sectionDone();
            else if (G.sd.shuffle) trackReshape(G.tr, G.rng);
        }
    }

    // pickups
    float pr = p.r;
    for (auto& q : G.pk) {
        if (!q.alive) continue;
        q.t += dt;
        float dx = p.x - q.x, dy = p.y - q.y, d = sqrtf(dx * dx + dy * dy);
        if (q.type == P_GEM && G.magnetT > 0 && d < 80) q.free = true;
        if (q.free) { float v = 260 * dt; if (d > 0.01f) { q.x += dx / d * tmin(v, d); q.y += dy / d * tmin(v, d); } }
        if (bodyHitCircle(q.x, q.y, q.type == P_CORE ? 7.0f : 5.0f, true)) collectPickup(q);
    }
    G.pk.erase(std::remove_if(G.pk.begin(), G.pk.end(), [](const Pickup& q) { return !q.alive; }), G.pk.end());

    // enemies
    for (auto& e : G.en) {
        if (!e.alive) continue;
        e.t += dt * k;
        switch (e.type) {
        case E_CRAWLER: {
            // crawlers turn around when they bump into something instead of walking through it
            for (auto& o : G.en) {
                if (&o == &e || !o.alive || o.type == E_TURRET || o.type == E_CHASER) continue;
                float al = alongPx(e.s, o.s);
                if (al * e.spd <= 0) continue;
                float reach = o.type == E_SPINNER ? trackFrame(G.tr, o.s).hw + 6 : o.type == E_GATE ? 8.0f : enemyRoom(o) + 6;
                if (fabsf(al) >= reach) continue;
                bool laneHit = o.type == E_SPINNER || o.type == E_GATE;
                if (!laneHit) { float dx = o.x - e.x, dy = o.y - e.y; laneHit = dx * dx + dy * dy < reach * reach; }
                if (laneHit) { e.spd = -e.spd; break; }
            }
            if (e.s < G.tr.tail + 12 && e.spd < 0) e.spd = -e.spd;
            if (e.s > G.tr.head - 6 && e.spd > 0) e.spd = -e.spd;
            e.s = e.s + e.spd * dt * k; enemyPos(e);
            if (e.life > 0) { e.life -= dt; if (e.life <= 0) { e.alive = false; burst(e.x, e.y, 10, 40, 0xFF30C0FFu); } }
            if (bodyHitCircle(e.x, e.y, e.r)) { if (vehSmashes(e.type)) smash(e); else playerHurt(); }
        } break;
        case E_SPINNER: {
            e.a += e.spd * dt * k;
            float ax, ay, bx, by; spinnerEnds(e, ax, ay, bx, by);
            if (bodySegDist(ax, ay, bx, by) < pr + 2.0f) playerHurt(HURT_SPINNER);
        } break;
        case E_GATE: {
            TFrame f = trackFrame(G.tr, e.s);
            float gc = gateGap(e) * f.hw;
            for (int i = 0; i < G.nc; i++) {
                Proj q = trackProject(G.tr, G.bx[i], G.by[i], (int)e.s, 20);
                if (fabsf(alongPx(e.s, q.s)) < pr + 1.8f && fabsf(q.lat - gc) > gateHalf() - pr) { playerHurt(HURT_GATE); break; }
            }
        } break;
        case E_PULSER: {
            TFrame f = trackFrame(G.tr, e.s);
            if (bodyHitCircle(e.x, e.y, pulserR(e, f.hw))) playerHurt(HURT_PULSER);
        } break;
        case E_CONE: {
            if (bodyHitCircle(e.x, e.y, e.r)) { if (vehSmashes(e.type)) smash(e); else playerHurt(HURT_CONE); }
        } break;
        case E_TURRET: {
            // only shoots once it's on screen and you are in range
            bool inRange = e.x > 0 && e.x < W && e.y > 0 && e.y < H && (e.x - p.x) * (e.x - p.x) + (e.y - p.y) * (e.y - p.y) < 240 * 240;
            if (inRange) e.fire -= dt * k;
            if (e.fire <= 0) { fireBullet(e.x, e.y, angToPlayer(e.x, e.y), 72, 0xFF30A0FFu, 2.5f); sfx(SFX_SHOOT); e.fire = frange(G.rng, 2.2f, 3.2f); }
        } break;
        case E_CHASER: {
            float dx = p.x - e.x, dy = p.y - e.y, d = sqrtf(dx * dx + dy * dy) + 0.01f;
            e.vx += dx / d * 140 * dt; e.vy += dy / d * 140 * dt;
            float v = sqrtf(e.vx * e.vx + e.vy * e.vy), vmax = 52 * k;
            if (v > vmax) { e.vx *= vmax / v; e.vy *= vmax / v; }
            e.x += e.vx * dt; e.y += e.vy * dt;
            e.life -= dt;
            if (e.life <= 0) { e.alive = false; burst(e.x, e.y, 12, 50, 0xFF4040FFu); }
            else if (e.life > 1 && bodyHitCircle(e.x, e.y, e.r)) { if (vehSmashes(e.type)) smash(e); else playerHurt(HURT_CHASER); }
        } break;
        }
    }
    G.en.erase(std::remove_if(G.en.begin(), G.en.end(), [](const Enemy& e) { return !e.alive; }), G.en.end());

    // chasers drift in from the edges on later stages
    if (G.sd.chaser > 0) {
        G.chaserT -= dt * k;
        if (G.chaserT <= 0) {
            G.chaserT = 1.0f / G.sd.chaser * frange(G.rng, 0.7f, 1.3f);
            int c = 0; for (auto& e : G.en) if (e.type == E_CHASER) c++;
            if (c < 3) { float a = rnd(0, TAU); spawnChaser(W * 0.5f + cosf(a) * 400, H * 0.5f + sinf(a) * 230); }
        }
    }

    // bullets
    for (auto& b : G.bu) {
        b.x += b.vx * dt * k; b.y += b.vy * dt * k; b.life -= dt;
        if (b.x < -20 || b.y < -20 || b.x > W + 20 || b.y > H + 20) b.life = 0;
        if (b.life > 0 && bodyHitCircle(b.x, b.y, b.r)) { b.life = 0; burst(b.x, b.y, 8, 50, b.col, 0.3f); playerHurt(HURT_BULLET); }
    }
    G.bu.erase(std::remove_if(G.bu.begin(), G.bu.end(), [](const Bullet& b) { return b.life <= 0; }), G.bu.end());

    // lasers (from the boss)
    for (auto& l : G.lz) {
        l.ang += l.angVel * dt * k;
        if (l.warn > 0) { l.warn -= dt * k; if (l.warn <= 0) sfx(SFX_LASER); continue; }
        l.fire -= dt * k;
        float ux = cosf(l.ang), uy = sinf(l.ang);
        for (int i = 0; i < G.nc; i++) {
            float dx = G.bx[i] - G.boss.x, dy = G.by[i] - G.boss.y;
            float along = dx * ux + dy * uy, side = fabsf(dx * -uy + dy * ux);
            if (along > 0 && side < l.width * 0.5f + pr) { playerHurt(HURT_LASER); break; }
        }
    }
    G.lz.erase(std::remove_if(G.lz.begin(), G.lz.end(), [](const Laser& l) { return l.warn <= 0 && l.fire <= 0; }), G.lz.end());

    // boss stage: charge cores on the track, bolts, perks over time
    if (G.sd.boss) {
        bossUpdate(dt);
        bool coreAlive = false; for (auto& q : G.pk) if (q.type == P_CORE) coreAlive = true;
        if (!coreAlive && G.bolts.empty() && G.boss.alive && !G.boss.dying) {
            G.coreT -= dt;
            if (G.coreT <= 0 && !placeFree(P_CORE, p.s + 130, p.s + 220, 0.5f)) G.coreT = 0.2f;
        }
        for (auto& b : G.bolts) {
            b.t += dt / 0.45f;
            float t = tmin(1.0f, b.t), bx = lerpf(b.x0, G.boss.x, t), by = lerpf(b.y0, G.boss.y, t) - sinf(t * PI) * 40;
            addP(bx, by, rnd(-20, 20), rnd(-20, 20), 0.3f, 2, 0xFFFFFFFFu, true);
            addP(bx, by, rnd(-30, 30), rnd(-30, 30), 0.4f, 1.5f, 0xFFFFE060u, true);
            if (b.t >= 1) bossHit();
        }
        G.bolts.erase(std::remove_if(G.bolts.begin(), G.bolts.end(), [](const Bolt& b) { return b.t >= 1; }), G.bolts.end());
        G.perkT -= dt;
        if (G.perkT <= 0) {
            G.perkT = 12; int c = 0; for (auto& q : G.pk) if (q.type != P_GEM && q.type != P_CORE) c++;
            if (c < 2) placeFree(pickPerk(), p.s + 80, p.s + 220, 0.4f);
        }
    }
}


// ---- autopilot (used by the title screen demo and the --shots self-test) ----
// Picks a lane (lateral offset) that dodges what's ahead, swings wide in bends with a long vehicle,
// and waits in front of spinners and gates until they open. Like a careful player, not a perfect one.
static float g_botLat = 0;
static void botDelta(float dt, float& dx, float& dy, float speed) {
    Player& p = G.pl;
    const Track& T = G.tr;
    TFrame f0 = trackFrame(T, p.s);
    float bodyLen = 0; for (int j = 0; j < G.nj; j++) bodyLen += jointLen(j);
    // which way does the road bend over the next stretch?
    TFrame fa = trackFrame(T, p.s + 6), fb = trackFrame(T, p.s + 34);
    float turn = wrapAngle(atan2f(fb.ty, fb.tx) - atan2f(fa.ty, fa.tx));
    float k = slowK();
    // only the hazards near enough to matter in the next second
    std::vector<const Enemy*> hz;
    float reach = speed * 1.1f / SP + 30;
    for (auto& e : G.en) if (e.alive && e.type != E_TURRET && e.type != E_CHASER && e.s > p.s - bodyLen / SP - 12 && e.s < p.s + reach) hz.push_back(&e);
    // would the body (front at sF, lateral lat) be hit at time t from now?
    auto hitAt = [&](float sF, float lat, float t) -> bool {
        for (float back = 0; back <= tmin(bodyLen, 60.0f) + 0.1f; back += 6) {
            float s = sF - back / SP;
            TFrame f = trackFrame(T, s);
            if (fabsf(lat) * f.hw > f.hw - p.r - 0.5f) return true;
            if (back > 6) continue;
            float x = f.x + f.nx * lat * f.hw, y = f.y + f.ny * lat * f.hw, pr = p.r + 2.5f;
            for (const Enemy* ep : hz) {
                const Enemy& e = *ep;
                if (vehSmashes(e.type)) continue;
                float et = e.t + t * k;
                if (fabsf(e.s - s) > 26) continue;
                if (e.type == E_CRAWLER) {
                    float ex, ey; trackAt(T, e.s + e.spd * t * k, tclamp(e.lat + e.a * sinf(e.ph + et * 2.1f), -0.8f, 0.8f), ex, ey);
                    if ((ex - x) * (ex - x) + (ey - y) * (ey - y) < (e.r + pr) * (e.r + pr)) return true;
                } else if (e.type == E_CONE) {
                    if ((e.x - x) * (e.x - x) + (e.y - y) * (e.y - y) < (e.r + pr) * (e.r + pr)) return true;
                } else if (e.type == E_PULSER) {
                    TFrame fe = trackFrame(T, e.s);
                    float R = 3 + (fe.hw * 0.72f - 3) * (0.5f + 0.5f * sinf(e.ph + et * e.spd)) + pr;
                    if ((e.x - x) * (e.x - x) + (e.y - y) * (e.y - y) < R * R) return true;
                } else if (e.type == E_SPINNER) {
                    Enemy tmp = e; tmp.a = e.a + e.spd * t * k;
                    float ax, ay, bx, by; spinnerEnds(tmp, ax, ay, bx, by);
                    if (segDist(x, y, ax, ay, bx, by) < pr + 2) return true;
                } else if (e.type == E_GATE) {
                    if (fabsf(e.s - s) * SP < pr + 2.5f) {
                        TFrame fe = trackFrame(T, e.s);
                        float gc = 0.55f * sinf(e.ph + et * e.spd) * fe.hw;
                        if (fabsf(lat * fe.hw - gc) > gateHalf() - pr) return true;
                    }
                }
            }
            for (auto& lz : G.lz) {
                bool on = lz.warn > 0 ? (lz.warn - t * k <= 0.05f && lz.warn + lz.fire - t * k > -0.05f) : lz.fire - t * k > -0.05f;
                if (!on) continue;
                float a = lz.ang + lz.angVel * t * k, ux = cosf(a), uy = sinf(a);
                float dx = x - G.boss.x, dy = y - G.boss.y;
                if (dx * ux + dy * uy > 0 && fabsf(dx * -uy + dy * ux) < lz.width * 0.5f + pr + 2) return true;
            }
            for (auto& b : G.bu) {
                float bx = b.x + b.vx * t * k, by = b.y + b.vy * t * k;
                if ((bx - x) * (bx - x) + (by - y) * (by - y) < (b.r + pr + 3) * (b.r + pr + 3)) return true;
            }
        }
        return false;
    };
    // try every lane at several paces; the plan that stays clear longest (then fastest, then grabs stuff) wins
    static const float PACE[5] = { 1.0f, 0.65f, 0.35f, 0.0f, 1.5f };
    float best = 1e9f, bestL = g_botLat, bestPace = 0;
    float lim = 0.8f;
    for (int c = 0; c <= 14; c++) {
        float L = -lim + 2 * lim * c / 14;
        float base = fabsf(L - g_botLat) * 4;
        if (G.nj > 0) base += fabsf(L - tclamp(-turn * 1.4f, -0.5f, 0.5f)) * 8 * tmin(bodyLen / 40, 1.0f);
        else base += fabsf(L) * 1.0f;
        for (auto& q : G.pk) {
            float ds = q.s - p.s;
            if (ds < 2 || ds > 45) continue;
            float wq = q.type == P_CORE ? 40.0f : q.type == P_GEM ? 3.0f : 10.0f;
            if (fabsf(L - q.lat) < 0.2f) base -= wq / (1 + ds * 0.05f);
        }
        for (int pi = 0; pi < 5; pi++) {
            float pace = PACE[pi], cost = base + (1 - tmin(1.0f, pace)) * 25;
            for (int j = 1; j <= 12; j++) {
                float t = j * 0.085f;
                float lat = g_botLat + tclamp(L - g_botLat, -2.5f * t, 2.5f * t);
                if (hitAt(p.s + speed * pace * t / SP, lat, t)) { cost += 2000.0f / j; break; }
            }
            if (cost < best) { best = cost; bestL = L; bestPace = pace; }
        }
    }
    // don't sit and wait forever: after a while just go for it
    static float waitT = 0;
    if (bestPace < 0.3f) waitT += dt; else waitT = tmax(0.0f, waitT - dt * 2);
    if (waitT > 1.6f) { bestPace = 1; if (waitT > 2.4f) waitT = 0; }
    g_botLat += tclamp(bestL - g_botLat, -2.5f * dt, 2.5f * dt);
    float look = 6 + tmin(bodyLen, 60.0f) * 0.08f;
    float tx, ty; trackAt(T, p.s + look, g_botLat, tx, ty);
    float ex = tx - p.x, ey = ty - p.y, l = sqrtf(ex * ex + ey * ey);
    float step = speed * bestPace * dt;
    if (l > 0.01f) { dx = ex / l * tmin(step, l); dy = ey / l * tmin(step, l); } else { dx = dy = 0; }
    (void)f0;
}
