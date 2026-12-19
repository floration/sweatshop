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
    float x, y, s, latN, heading, r, prog, bestProg, invuln, speed, trailT, scrapeT;
    int lap, hits;
};

struct Game {
    StageDef sd; int stage; bool endless; int endlessLevel;
    Track tr; Player pl; Boss boss;
    std::vector<Enemy> en; std::vector<Pickup> pk; std::vector<Bullet> bu; std::vector<Laser> lz; std::vector<Bolt> bolts; std::vector<Particle> pa;
    float time, timeLeft, countdown; int hearts, maxHearts, gems, score, runScore;
    int shield; float slowT, wideT, magnetT, shrinkT;
    float shake, hitFlash, chaserT, coreT, perkT, msgT, endT, lapFlash, goT;
    char msg[48];
    bool cleared, failed, started; int failReason;
    int medal, bonusTime, bonusHearts;
    bool bot, invincible;
    uint32_t rng;
};
static Game G;

static float slowK() { return G.slowT > 0 ? 0.4f : 1.0f; }
static void say(const char* m) { snprintf(G.msg, sizeof G.msg, "%s", m); G.msgT = 1.6f; }

static void addP(float x, float y, float vx, float vy, float life, float size, uint32_t col, bool add, float drag = 2) {
    if (G.pa.size() > 1500) return;
    Particle p = { x, y, vx, vy, life, life, size, drag, col, add }; G.pa.push_back(p);
}
static void burst(float x, float y, int n, float spd, uint32_t col, float life = 0.5f, bool add = true, float size = 1.5f) {
    for (int i = 0; i < n; i++) { float a = rnd(0, TAU), v = rnd(0.2f, 1.0f) * spd; addP(x, y, cosf(a) * v, sinf(a) * v, life * rnd(0.6f, 1.2f), size * rnd(0.6f, 1.3f), col, add); }
}

// ---- placement ----
static void enemyPos(Enemy& e);
static void placeEnemies() {
    const StageDef& d = G.sd;
    std::vector<int> types;
    for (int i = 0; i < d.crawlers; i++) types.push_back(E_CRAWLER);
    for (int i = 0; i < d.spinners; i++) types.push_back(E_SPINNER);
    for (int i = 0; i < d.gates; i++) types.push_back(E_GATE);
    for (int i = 0; i < d.pulsers; i++) types.push_back(E_PULSER);
    for (int i = 0; i < d.cones; i++) types.push_back(E_CONE);
    for (int i = (int)types.size() - 1; i > 0; i--) std::swap(types[i], types[xrand(G.rng) % (i + 1)]);
    int M = (int)types.size();
    for (int k = 0; k < M; k++) {
        Enemy e; memset(&e, 0, sizeof e);
        e.type = types[k]; e.alive = true;
        e.s = 46 + (TN - 76) * (k + 0.5f + frange(G.rng, -0.25f, 0.25f)) / M;
        e.ph = frange(G.rng, 0, TAU);
        switch (e.type) {
        case E_CRAWLER: e.lat = frange(G.rng, -0.4f, 0.4f); e.a = frange(G.rng, 0.2f, 0.5f); e.spd = frange(G.rng, 9, 20) * (frand(G.rng) < 0.5f ? -1.0f : 1.0f); e.r = 5; break;
        case E_SPINNER: e.a = frange(G.rng, 0, TAU); e.spd = frange(G.rng, 1.1f, 2.0f) * (frand(G.rng) < 0.5f ? -1.0f : 1.0f); break;
        case E_GATE: e.spd = frange(G.rng, 0.7f, 1.3f); break;
        case E_PULSER: e.lat = frange(G.rng, -0.45f, 0.45f); e.spd = frange(G.rng, 1.4f, 2.4f); break;
        case E_CONE: e.lat = frange(G.rng, -0.6f, 0.6f); e.r = 4; break;
        }
        G.en.push_back(e);
        // cones come in small clusters
        if (e.type == E_CONE && frand(G.rng) < 0.6f) { Enemy e2 = e; e2.s += 7; e2.lat = tclamp(e.lat + (e.lat > 0 ? -0.45f : 0.45f), -0.7f, 0.7f); G.en.push_back(e2); }
    }
    for (int i = 0; i < d.turrets; i++) {
        Enemy e; memset(&e, 0, sizeof e);
        e.type = E_TURRET; e.alive = true; e.s = TN * (i + 0.3f) / tmax(1, d.turrets); e.fire = frange(G.rng, 1.5f, 3.0f); e.r = 7;
        G.en.push_back(e);
    }
    for (auto& e : G.en) enemyPos(e);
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
static void gemLine(float s0) {
    float a = frange(G.rng, 0.3f, 0.6f), ph = frange(G.rng, 0, TAU);
    for (int i = 0; i < 5; i++) addPickup(P_GEM, s0 + i * 6, a * sinf(ph + i * 0.7f));
}
// fills the stretch of track that is ahead of the player, away from where they are now
static void placeLapPickups(bool first) {
    float base = G.pl.s;
    int lines = first ? 4 : 2;
    for (int i = 0; i < lines; i++) gemLine(base + 60 + (TN - 120) * (i + frand(G.rng) * 0.6f) / lines);
    int perks = first ? 2 : 1;
    for (int i = 0; i < perks; i++) addPickup(pickPerk(), base + frange(G.rng, 90, TN - 60), frange(G.rng, -0.4f, 0.4f));
}

static void gameStart(StageDef sd, int stage, bool endless, int endlessLevel, int carryHearts, int carryScore) {
    G = Game();
    G.sd = sd; G.stage = stage; G.endless = endless; G.endlessLevel = endlessLevel;
    G.rng = sd.seed * 747796405u + 2891336453u; if (!G.rng) G.rng = 1;
    trackSetup(G.tr, sd, sd.seed);
    G.time = 0; G.timeLeft = sd.timeLimit; G.countdown = 3.0f; G.started = false;
    G.maxHearts = 5; G.hearts = carryHearts > 0 ? carryHearts : 3; G.gems = 0; G.score = 0; G.runScore = carryScore;
    G.shield = 0; G.slowT = G.wideT = G.magnetT = G.shrinkT = 0;
    G.shake = G.hitFlash = 0; G.chaserT = 4; G.coreT = 1.5f; G.perkT = 8; G.msgT = 0; G.endT = 0; G.lapFlash = 0;
    G.cleared = G.failed = false; G.failReason = 0; G.medal = 0; G.bot = false; G.invincible = false;
    Player& p = G.pl;
    p.s = 2; p.latN = 0; p.r = 3; p.prog = 0; p.bestProg = 0; p.invuln = 0; p.lap = 0; p.hits = 0; p.speed = 0;
    trackAt(G.tr, p.s, 0, p.x, p.y);
    TFrame f = trackFrame(G.tr, p.s); p.heading = atan2f(f.ty, f.tx);
    if (sd.boss) {
        Boss& b = G.boss; b.kind = sd.boss; b.maxhp = b.hp = (float)sd.bossHp; b.alive = true; b.x = G.tr.cx; b.y = G.tr.cy;
        b.atk = 2.5f; b.atk2 = 4; b.phase = 1; b.shuffleT = 9;
        for (int i = 0; i < 2; i++) gemLine(p.s + 120 + i * 180);
    } else {
        placeEnemies();
        placeLapPickups(true);
    }
}

// ---- damage ----
static void playerHurt() {
    Player& p = G.pl;
    if (p.invuln > 0 || G.cleared || G.failed) return;
    p.hits++;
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
    case E_TURRET: { float x, y; trackAt(T, e.s, 0, x, y); e.x = T.cx + (x - T.cx) * 0.58f; e.y = T.cy + (y - T.cy) * 0.58f; } break;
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
static float gateHalf() { return 8.5f + (G.sd.width - 15) * 0.25f; }
static void spinnerEnds(const Enemy& e, float& ax, float& ay, float& bx, float& by) {
    TFrame f = trackFrame(G.tr, e.s); float L = f.hw * 0.9f;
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
    Enemy e; memset(&e, 0, sizeof e); e.type = E_CRAWLER; e.alive = true; e.s = wrapS(G.pl.s + ds); e.lat = frange(G.rng, -0.3f, 0.3f);
    e.a = 0.4f; e.spd = (ds > 0 ? -1.0f : 1.0f) * frange(G.rng, 14, 22); e.r = 5; e.ph = frange(G.rng, 0, TAU); e.life = 14;
    enemyPos(e); burst(e.x, e.y, 14, 50, 0xFF30C0FFu, 0.4f); G.en.push_back(e);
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
            G.cleared = true; G.endT = 0; sfx(SFX_CLEAR); musicStop();
        }
        return;
    }
    b.t += dt * k;
    const Track& T = G.tr;
    bool p2 = b.phase == 2;
    b.shuffleT -= dt;
    if (b.shuffleT <= 0 && (G.sd.shuffle || b.kind == 3)) { b.shuffleT = b.kind == 3 ? 8.0f : 11.0f; trackReshape(G.tr, G.rng); say("THE TRACK SHIFTS"); }
    if (b.kind == 1) {
        b.x = T.cx; b.y = T.cy;
        b.ang += (p2 ? 1.3f : 0.8f) * dt * k;
        b.atk -= dt * k;
        if (b.atk <= 0) { ringShot(b.x, b.y, p2 ? 16 : 12, p2 ? 58.0f : 46.0f, b.ang, 0xFF3070FFu); b.atk = p2 ? 1.8f : 2.5f; }
        b.atk2 -= dt * k;
        if (b.atk2 <= 0) {
            int c = 0; for (auto& e : G.en) if (e.alive && e.type == E_CRAWLER) c++;
            if (c < 6) { spawnCrawlerNear(frange(G.rng, 100, 150)); spawnCrawlerNear(-frange(G.rng, 100, 150)); }
            b.atk2 = p2 ? 5.5f : 7.5f;
            if (p2) { float a = angToPlayer(b.x, b.y); for (int i = -1; i <= 1; i++) fireBullet(b.x, b.y, a + i * 0.18f, 70, 0xFF50B0FFu); }
        }
    } else if (b.kind == 2) {
        b.x = T.cx; b.y = T.cy + sinf(b.t * 1.3f) * 4;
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
        float rx = T.R0 * T.SX * 0.33f, ry = T.R0 * T.SY * 0.2f;
        b.x = T.cx + cosf(b.t * 0.45f) * rx; b.y = T.cy + sinf(b.t * 0.7f) * ry;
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

// ---- player movement: walls slide you along and cost a heart on contact ----
static void playerMove(float dx, float dy) {
    Player& p = G.pl;
    const Track& T = G.tr;
    float len = sqrtf(dx * dx + dy * dy);
    int steps = tmax(1, (int)ceilf(len / 1.5f));
    float sx = dx / steps, sy = dy / steps;
    bool contact = false;
    for (int i = 0; i < steps; i++) {
        float nx = p.x + sx, ny = p.y + sy;
        Proj q = trackProject(T, nx, ny, (int)p.s, 14);
        float lim = tmax(0.8f, q.hw - p.r);
        if (fabsf(q.lat) > lim) {
            contact = true;
            float sg = q.lat > 0 ? 1.0f : -1.0f;
            nx = q.qx + q.nx * sg * lim; ny = q.qy + q.ny * sg * lim;
            q.lat = sg * lim;
        }
        float ds = dS(p.s, q.s);
        p.prog += ds; p.s = q.s; p.latN = q.lat / tmax(1.0f, q.hw);
        p.x = nx; p.y = ny;
    }
    if (len > 0.3f) {
        float h = atan2f(dy, dx), d = wrapAngle(h - p.heading);
        p.heading += d * tmin(1.0f, 0.25f + len * 0.08f);
    }
    if (contact) {
        TFrame f = trackFrame(T, p.s);
        float sg = p.latN > 0 ? 1.0f : -1.0f;
        float wx = p.x + f.nx * sg * p.r, wy = p.y + f.ny * sg * p.r;
        for (int i = 0; i < 3; i++) addP(wx, wy, rnd(-60, 60), rnd(-60, 60), 0.25f, 1.2f, 0xFF60E0FFu, true);
        if (p.invuln <= 0) playerHurt();
        else if (p.scrapeT <= 0) { sfx(SFX_SCRAPE); p.scrapeT = 0.08f; }
    }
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

static void stageCleared() {
    G.cleared = true; G.endT = 0; sfx(SFX_CLEAR); musicStop();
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

    // the track keeps morphing even during the countdown so you can read where it is going
    float wideTarget = G.wideT > 0 ? 1.5f : 1.0f;
    bool live = !G.cleared && !G.failed && G.countdown <= 0;
    trackUpdate(G.tr, dt, G.countdown > 0 ? 0.3f : k, wideTarget);

    // carry the car with the track so a shifting wall never teleports into you
    trackAt(G.tr, p.s, p.latN, p.x, p.y);
    {
        Proj q = trackProject(G.tr, p.x, p.y, (int)p.s, 8);
        float lim = tmax(0.8f, q.hw - p.r);
        if (fabsf(q.lat) > lim) { float sg = q.lat > 0 ? 1.0f : -1.0f; p.x = q.qx + q.nx * sg * lim; p.y = q.qy + q.ny * sg * lim; p.latN = sg * lim / q.hw; }
    }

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
    p.r = G.shrinkT > 0 ? 1.6f : 3.0f;

    // move
    float ox = p.x, oy = p.y;
    playerMove(mdx, mdy);
    float mv = sqrtf((p.x - ox) * (p.x - ox) + (p.y - oy) * (p.y - oy));
    p.speed = lerpf(p.speed, dt > 0 ? mv / dt : 0, tmin(1.0f, dt * 10));
    p.trailT -= dt;
    if (mv > 0.5f && p.trailT <= 0) {
        p.trailT = 0.02f;
        addP(p.x - cosf(p.heading) * 4, p.y - sinf(p.heading) * 4, rnd(-8, 8), rnd(-8, 8), 0.35f, 1.3f, G.sd.world == 2 ? 0xFFFF40FFu : 0xFFB0B0B0u, G.sd.world == 2, 3);
    }

    // laps
    p.bestProg = tmax(p.bestProg, p.prog);
    int lap = (int)floorf(p.prog / TN);
    if (lap > p.lap) {
        p.lap = lap;
        if (!G.sd.boss) {
            if (p.lap >= G.sd.laps) { stageCleared(); return; }
            sfx(SFX_LAP); G.lapFlash = 1.2f;
            say(p.lap == G.sd.laps - 1 ? "FINAL LAP" : "LAP");
            if (G.sd.shuffle) trackReshape(G.tr, G.rng);
            for (auto& q : G.pk) if (q.type != P_GEM) q.alive = false;
            placeLapPickups(false);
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
        if (d < pr + (q.type == P_CORE ? 7.0f : 5.0f)) collectPickup(q);
    }
    G.pk.erase(std::remove_if(G.pk.begin(), G.pk.end(), [](const Pickup& q) { return !q.alive; }), G.pk.end());

    // enemies
    for (auto& e : G.en) {
        if (!e.alive) continue;
        e.t += dt * k;
        switch (e.type) {
        case E_CRAWLER: {
            e.s = wrapS(e.s + e.spd * dt * k); enemyPos(e);
            if (e.life > 0) { e.life -= dt; if (e.life <= 0) { e.alive = false; burst(e.x, e.y, 10, 40, 0xFF30C0FFu); } }
            float dx = p.x - e.x, dy = p.y - e.y; if (dx * dx + dy * dy < (e.r + pr) * (e.r + pr)) playerHurt();
        } break;
        case E_SPINNER: {
            e.a += e.spd * dt * k;
            float ax, ay, bx, by; spinnerEnds(e, ax, ay, bx, by);
            if (segDist(p.x, p.y, ax, ay, bx, by) < pr + 2.0f) playerHurt();
        } break;
        case E_GATE: {
            float along = cumAt(G.tr, p.s) - cumAt(G.tr, e.s);
            if (along > G.tr.len / 2) along -= G.tr.len; if (along < -G.tr.len / 2) along += G.tr.len;
            if (fabsf(along) < pr + 1.8f) {
                TFrame f = trackFrame(G.tr, e.s);
                float gc = gateGap(e) * f.hw, lat = p.latN * f.hw;
                if (fabsf(lat - gc) > gateHalf() - pr) playerHurt();
            }
        } break;
        case E_PULSER: {
            TFrame f = trackFrame(G.tr, e.s);
            float r = pulserR(e, f.hw), dx = p.x - e.x, dy = p.y - e.y;
            if (dx * dx + dy * dy < (r + pr) * (r + pr)) playerHurt();
        } break;
        case E_CONE: {
            float dx = p.x - e.x, dy = p.y - e.y; if (dx * dx + dy * dy < (e.r + pr) * (e.r + pr)) playerHurt();
        } break;
        case E_TURRET: {
            e.fire -= dt * k;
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
            else if (e.life > 1 && d < e.r + pr) playerHurt();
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
            if (c < 3) { float a = rnd(0, TAU); spawnChaser(G.tr.cx + cosf(a) * 400, G.tr.cy + sinf(a) * 230); }
        }
    }

    // bullets
    for (auto& b : G.bu) {
        b.x += b.vx * dt * k; b.y += b.vy * dt * k; b.life -= dt;
        if (b.x < -20 || b.y < -20 || b.x > W + 20 || b.y > H + 20) b.life = 0;
        float dx = p.x - b.x, dy = p.y - b.y;
        if (b.life > 0 && dx * dx + dy * dy < (b.r + pr) * (b.r + pr)) { b.life = 0; burst(b.x, b.y, 8, 50, b.col, 0.3f); playerHurt(); }
    }
    G.bu.erase(std::remove_if(G.bu.begin(), G.bu.end(), [](const Bullet& b) { return b.life <= 0; }), G.bu.end());

    // lasers (from the boss)
    for (auto& l : G.lz) {
        l.ang += l.angVel * dt * k;
        if (l.warn > 0) { l.warn -= dt * k; if (l.warn <= 0) sfx(SFX_LASER); continue; }
        l.fire -= dt * k;
        float ux = cosf(l.ang), uy = sinf(l.ang), dx = p.x - G.boss.x, dy = p.y - G.boss.y;
        float along = dx * ux + dy * uy, side = fabsf(dx * -uy + dy * ux);
        if (along > 0 && side < l.width * 0.5f + pr) playerHurt();
    }
    G.lz.erase(std::remove_if(G.lz.begin(), G.lz.end(), [](const Laser& l) { return l.warn <= 0 && l.fire <= 0; }), G.lz.end());

    // boss stage: charge cores on the track, bolts, perks over time
    if (G.sd.boss) {
        bossUpdate(dt);
        bool coreAlive = false; for (auto& q : G.pk) if (q.type == P_CORE) coreAlive = true;
        if (!coreAlive && G.bolts.empty() && G.boss.alive && !G.boss.dying) {
            G.coreT -= dt;
            if (G.coreT <= 0) addPickup(P_CORE, p.s + frange(G.rng, 130, 220), frange(G.rng, -0.5f, 0.5f));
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
            if (c < 2) addPickup(pickPerk(), p.s + frange(G.rng, 80, 300), frange(G.rng, -0.4f, 0.4f));
            gemLine(p.s + frange(G.rng, 100, 300));
        }
    }
}

static int medalFor(float timeLeft, float limit) {
    float f = timeLeft / limit;
    return f >= 0.33f ? 3 : f >= 0.16f ? 2 : 1;
}
static void finalizeClear() {
    G.bonusTime = (int)(G.timeLeft * 10);
    G.bonusHearts = G.hearts * 200;
    G.score += G.bonusTime + G.bonusHearts;
    G.medal = medalFor(G.timeLeft, G.sd.timeLimit);
}

// ---- autopilot (used by the title screen demo and the --shots self-test) ----
static void botDelta(float dt, float& dx, float& dy, float speed) {
    Player& p = G.pl;
    float look = 9, tl = 0;
    // steer toward a core, perk or gem that is just ahead
    float bestD = 1e9f;
    for (auto& q : G.pk) {
        float d = dS(p.s, q.s);
        if (d > 2 && d < 40 && d < bestD && (q.type == P_CORE || q.type != P_GEM || d < 25)) { bestD = d; tl = q.lat; }
    }
    float tx, ty; trackAt(G.tr, p.s + look, tl * 0.9f, tx, ty);
    float ex = tx - p.x, ey = ty - p.y, l = sqrtf(ex * ex + ey * ey);
    float step = speed * dt;
    if (l > 0.01f) { dx = ex / l * tmin(step, l); dy = ey / l * tmin(step, l); } else { dx = dy = 0; }
}
