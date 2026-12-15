// show.h - the silly side, after ggpaint's toys (its bouncy balls, bombs and possessed marker): a band of googly-eyed
// creatures, one per ring, that play along with whatever is sounding. They live in the corners of the ring view while
// you work, take over the whole window in SHOW mode (Tab), and put on a fast-forward record-pressing act while a
// BOUNCE renders. Plus a bomb you can drop on the rings, and particles (notes, confetti, smoke, debris).
// Included once from main.cpp, after the song, the drawing helpers and the ring view.
#pragma once

// ------------------------------------------------------------------ particles
enum { PK_DEBRIS, PK_NOTE, PK_CONFETTI, PK_SMOKE, PK_WAVE, PK_SPARK };
struct Part { float x, y, vx, vy, life, max, r, rot, vr; Col c; int kind, paint; };
static std::vector<Part> parts;
static u32 prng = 0xC0FFEEu;
static float pr(float a, float b) { return a + (b - a) * rnd01(prng); }
static void addPart(int kind, float x, float y, float vx, float vy, float life, float r, Col c, int paint = 0) {
    if (parts.size() > 1500) return;
    Part p; p.x = x; p.y = y; p.vx = vx; p.vy = vy; p.life = p.max = life; p.r = r; p.rot = pr(0, 6.28f); p.vr = pr(-8, 8); p.c = c; p.kind = kind; p.paint = paint; parts.push_back(p);
}
static void confetti(float x, float y, int n, float spread) {
    for (int i = 0; i < n; i++) addPart(PK_CONFETTI, x + pr(-spread, spread), y + pr(-20, 20), pr(-260, 260), pr(-520, -120), pr(1.6f, 3.2f), pr(3, 6), hsv(pr(0, 1), 0.7f, 1));
}
static void updateParts(float dt) {
    for (size_t i = 0; i < parts.size();) {
        Part& p = parts[i]; p.life -= dt;
        if (p.life <= 0) { parts[i] = parts.back(); parts.pop_back(); continue; }
        float gr = p.kind == PK_DEBRIS ? 900.0f : p.kind == PK_CONFETTI ? 260.0f : p.kind == PK_SPARK ? 300.0f : 0.0f;
        p.vy += gr * dt; p.x += p.vx * dt; p.y += p.vy * dt; p.rot += p.vr * dt;
        if (p.kind == PK_CONFETTI) { p.vx *= expf(-dt * 1.5f); p.vy = tmin(p.vy, 140.0f); p.x += sinf(p.life * 6 + p.rot) * 30 * dt; }
        if (p.kind == PK_NOTE) { p.x += sinf(p.life * 5) * 20 * dt; }
        if (p.kind == PK_SMOKE) { p.r += dt * 26; p.vx *= expf(-dt * 2); p.vy *= expf(-dt * 2); }
        if (p.kind == PK_WAVE) p.r += dt * 420;
        i++;
    }
}
static void drawParts() {
    for (const Part& p : parts) {
        float f = clampf(p.life / p.max, 0, 1), a = clampf(p.life / 0.35f, 0, 1);
        switch (p.kind) {
        case PK_DEBRIS: g.orb(p.x, p.y, p.r, alpha(p.c, a), 0.2f, p.c, p.paint); break;
        case PK_NOTE:
            g.ellipse(p.x, p.y, p.r, p.r * 0.75f, -0.4f, alpha(p.c, a)); g.line(p.x + p.r * 0.8f, p.y, p.x + p.r * 0.8f, p.y - p.r * 3, p.r * 0.22f, alpha(p.c, a));
            g.line(p.x + p.r * 0.8f, p.y - p.r * 3, p.x + p.r * 2, p.y - p.r * 2.2f, p.r * 0.22f, alpha(p.c, a)); break;
        case PK_CONFETTI: g.ellipse(p.x, p.y, p.r, p.r * 0.45f * fabsf(cosf(p.rot * 1.3f)) + 0.6f, p.rot, alpha(p.c, a)); break;
        case PK_SMOKE: g.orb(p.x, p.y, p.r, C(0.35f, 0.33f, 0.36f, 0.55f * f)); break;
        case PK_WAVE: if (p.r > 2) g.groove(p.x, p.y, p.r, p.r * 0.88f, C(1, 0.9f, 0.7f, 0.6f * f), C(1, 1, 1)); break;
        case PK_SPARK: g.glow(p.x, p.y, p.r * 3, alpha(p.c, f)); break;
        }
    }
}

// ------------------------------------------------------------------ when did each ring last sound?
struct Hit { float age; int val; };
static double jamAt[MAXTR] = { -100, -100, -100, -100, -100, -100 }; static int jamVal[MAXTR];
// absHead: steps since play started; each ring takes it modulo its own length
static Hit hitOf(int i, float absHead, int m, bool playing, float stepSec) {
    Hit h; h.age = 1e3f; h.val = 0; const Track& T = S.tr[i];
    if (playing && !T.muted) {
        float best = 1e9f; int L = trackLen(T); float head = fmodf(absHead, (float)L);
        for (int s = 0; s < L; s++) { if (!T.on[m][s]) continue; float e = head - s; if (e < 0) e += L; if (e < best) { best = e; h.val = T.val[m][s]; } }
        if (best < 1e8f) h.age = best * stepSec;
    }
    float ja = (float)(g_time - jamAt[i]); if (ja < h.age) { h.age = ja; h.val = jamVal[i]; }
    return h;
}

// ------------------------------------------------------------------ the band
static const char* BANDNAME[I_COUNT] = { "THUMPO", "FLAPS", "TWEETIE", "WORMSLEY", "FROGBERT", "BELLA", "PUFF", "SPINDLE", "MOONIE", "BEANZ" };

static void drawChar(int i, int inst, float cx, float fy, float k, Hit h, float beat, int paint, bool label) {
    Col col = ICOL[inst], dark = mul(col, 0.55f); dark.a = 1; Col ink = C(0.07f, 0.05f, 0.1f);
    float t = (float)g_time, p = expf(-h.age * 9), slow = expf(-h.age * 2.5f), pitch = isDrum(inst) ? 0 : h.val / 7.0f;
    float bob = sinf(beat * 2 * PI) * 3 * k;
    float blink = fmodf(t * 0.31f + i * 0.37f, 1.0f) > 0.965f ? 1.0f : 0.0f;
    float lx = clampf((MX - cx) / 260, -1, 1), ly = clampf((MY - (fy - 60 * k)) / 260, -1, 1) + p * 0.6f;
    g.ellipse(cx, fy, 36 * k, 7 * k, 0, C(0, 0, 0, 0.3f));
    switch (inst) {
    case I_KICK: {
        float sq = p * 0.38f, rx = 42 * k * (1 + sq * 0.7f), ry = 40 * k * (1 - sq), cy = fy - ry + bob * 0.3f;
        for (int sd = -1; sd <= 1; sd += 2) {
            float shx = cx + sd * rx * 0.85f, shy = cy - 4 * k, hx = shx + sd * 16 * k, hy = shy - 26 * k + p * 40 * k;
            g.line(shx, shy, hx, hy, 3.5f * k, dark); g.line(hx, hy, hx + sd * 10 * k, hy - 24 * k + p * 30 * k, 2.5f * k, C(0.9f, 0.75f, 0.5f));
        }
        g.ellipse(cx, cy, rx, ry, 0, col, 0, col, paint);
        g.eye(cx - 14 * k, cy - 12 * k * (1 - sq), 10 * k, lx, ly, blink); g.eye(cx + 14 * k, cy - 12 * k * (1 - sq), 10 * k, lx, ly, blink);
        if (p > 0.25f) g.ellipse(cx, cy + 14 * k, 11 * k, (2 + 9 * p) * k, 0, ink); else g.arc(cx, cy + 4 * k, 13 * k, 0.2f * PI, 0.8f * PI, 1.8f * k, ink);
    } break;
    case I_CLAP: {
        float cy = fy - 40 * k - p * 8 * k + bob, gap = (1 - p) * 14 * k + 2 * k;
        g.ellipse(cx, cy, 26 * k, 40 * k, -0.12f, col, 0, col, paint);
        g.ellipse(cx - 3 * k, cy + 10 * k, 16 * k, 22 * k, -0.1f, mixc(col, C(1, 1, 1), 0.45f));
        g.eye(cx - 9 * k, cy - 22 * k, 7 * k, lx, ly, blink); g.eye(cx + 7 * k, cy - 22 * k, 7 * k, lx, ly, blink);
        g.orb(cx - 1 * k, cy - 12 * k, 4 * k, ink); for (int sd = -1; sd <= 1; sd += 2) g.line(cx + sd * 3 * k, cy - 11 * k, cx + sd * 14 * k, cy - 12 * k + sd * 1 * k, 0.7f * k, ink);
        for (int sd = -1; sd <= 1; sd += 2) g.ellipse(cx + sd * gap, cy + 2 * k - p * 10 * k, 7 * k, 19 * k, sd * (0.5f - p * 0.45f), dark, 0, col, paint);
        if (p > 0.6f) g.glow(cx, cy - 10 * k, 30 * k, C(1, 1, 0.8f, 0.6f * p));
    } break;
    case I_HAT: {
        float hop = p * 24 * k, by = fy - 18 * k - hop + bob * 0.5f, open = p * 0.45f;
        g.line(cx - 5 * k, by + 12 * k, cx - 6 * k, fy, 1.4f * k, C(0.95f, 0.6f, 0.2f)); g.line(cx + 5 * k, by + 12 * k, cx + 6 * k, fy, 1.4f * k, C(0.95f, 0.6f, 0.2f));
        g.ellipse(cx - 18 * k, by - 6 * k, 12 * k, 5 * k, -0.6f + p * 0.4f, dark);
        g.orb(cx, by, 18 * k, col, 0, col, paint);
        float hx = cx + 11 * k, hy = by - 20 * k;
        g.orb(hx, hy, 12 * k, col, 0, col, paint);
        g.ellipse(hx + 15 * k, hy - 1 * k - open * 4 * k, 8 * k, 2.6f * k, -open, C(1, 0.65f, 0.15f)); g.ellipse(hx + 15 * k, hy + 2 * k + open * 4 * k, 7 * k, 2.4f * k, open, C(0.95f, 0.55f, 0.1f));
        g.eye(hx + 3 * k, hy - 3 * k, 5.5f * k, lx, ly, blink);
        g.ellipse(cx - 2 * k, by + 2 * k, 10 * k, 7 * k, 0.5f - p, dark);
    } break;
    case I_SHAKER: {
        float rot = sinf(t * 24) * p * 0.6f + sinf(beat * 2 * PI) * 0.12f, cy = fy - 38 * k + bob;
        g.line(cx + sinf(rot) * 30 * k, cy + cosf(rot) * 30 * k, cx + sinf(rot) * 44 * k, cy + cosf(rot) * 44 * k, 4 * k, C(0.7f, 0.5f, 0.3f));
        g.ellipse(cx, cy, 18 * k, 34 * k, rot, col, 0, col, paint);
        float ex = sinf(rot) * -8 * k, ey = cosf(rot) * -8 * k;
        g.eye(cx - 7 * k + ex, cy - 6 * k + ey, 6 * k, lx, ly, blink); g.eye(cx + 7 * k + ex, cy - 6 * k + ey, 6 * k, lx, ly, blink);
        g.ellipse(cx + ex * 0.2f, cy + 8 * k + ey * 0.2f, 4 * k, (2 + 4 * p) * k, rot, ink);
        if (p > 0.5f) for (int sd = -1; sd <= 1; sd += 2) g.arc(cx + sd * 26 * k, cy - 10 * k, 8 * k, sd < 0 ? 0.6f * PI : -0.4f * PI, sd < 0 ? 1.4f * PI : 0.4f * PI, 1.2f * k, alpha(TXT, p));
    } break;
    case I_BASS: {
        float px = cx, py = fy;
        for (int s = 0; s <= 6; s++) {
            float u = s / 6.0f, x = cx + sinf(t * 2.2f + s * 0.7f) * (4 + 12 * slow) * k * u, y = fy - 10 * k - s * 13 * k * (1 + p * 0.18f + pitch * 0.12f);
            float r = (s == 6 ? 17 : 15 - s * 0.6f) * k;
            g.orb(x, y, r, s % 2 ? col : mul(col, 0.85f), 0, col, paint); px = x; py = y;
        }
        py -= p * 6 * k;
        g.eye(px - 7 * k, py - 4 * k, 7 * k, lx, ly, blink); g.eye(px + 7 * k, py - 4 * k, 7 * k, lx, ly, blink);
        g.arc(px, py + 3 * k, 8 * k, 0.15f * PI, 0.85f * PI, 1.6f * k, ink);
        g.line(px - 6 * k, py - 15 * k, px - 10 * k, py - 26 * k, 1.2f * k, dark); g.orb(px - 10 * k, py - 27 * k, 3 * k, ACCENT, 0.5f, ACCENT);
        g.line(px + 6 * k, py - 15 * k, px + 10 * k, py - 26 * k, 1.2f * k, dark); g.orb(px + 10 * k, py - 27 * k, 3 * k, ACCENT, 0.5f, ACCENT);
    } break;
    case I_KEYS: {
        float jump = p * 30 * k * (0.6f + pitch * 0.6f), by = fy - 22 * k - jump + bob * 0.4f;
        float leg = jump * 0.9f;
        for (int sd = -1; sd <= 1; sd += 2) { g.line(cx + sd * 18 * k, by + 12 * k, cx + sd * 24 * k, by + 14 * k + leg, 4 * k, dark); g.ellipse(cx + sd * 28 * k, by + 16 * k + leg, 8 * k, 3 * k, 0, dark); }
        g.ellipse(cx, by, 32 * k, 22 * k, 0, col, 0, col, paint);
        for (int sd = -1; sd <= 1; sd += 2) { g.orb(cx + sd * 14 * k, by - 18 * k, 11 * k, col, 0, col, paint); g.eye(cx + sd * 14 * k, by - 19 * k, 7.5f * k, lx, ly, blink); }
        if (p > 0.3f) g.ellipse(cx, by + 6 * k, 18 * k, (2 + 7 * p) * k, 0, C(0.6f, 0.15f, 0.25f)); else g.arc(cx, by - 8 * k, 20 * k, 0.25f * PI, 0.75f * PI, 1.6f * k, ink);
        g.orb(cx - 22 * k, by + 2 * k, 4 * k, C(1, 0.5f, 0.6f, 0.6f)); g.orb(cx + 22 * k, by + 2 * k, 4 * k, C(1, 0.5f, 0.6f, 0.6f));
    } break;
    case I_BELL: {
        float sw = sinf(t * 13) * p * 0.5f + sinf(beat * 2 * PI) * 0.08f, top = fy - 64 * k;
        float hx = cx + sinf(sw) * 60 * k, hy = fy - cosf(sw) * 64 * k;
        g.line(cx, fy, hx, hy, 2.5f * k, C(0.35f, 0.7f, 0.3f));
        g.ellipse(cx - 10 * k, fy - 22 * k, 10 * k, 4 * k, 0.6f, C(0.35f, 0.75f, 0.3f)); g.ellipse(cx + 10 * k, fy - 34 * k, 10 * k, 4 * k, -0.6f, C(0.35f, 0.75f, 0.3f));
        (void)top;
        float bx = hx + sinf(sw) * 18 * k, by = hy + cosf(sw) * 18 * k;
        g.orb(bx + sinf(sw * 2) * 6 * k, by + 18 * k, 5 * k, C(0.95f, 0.85f, 0.4f), 0.3f * p, ACCENT);
        g.ellipse(bx, by, 22 * k, 20 * k, sw, col, 0, col, paint);
        g.ellipse(bx + sinf(sw) * 14 * k, by + cosf(sw) * 14 * k, 26 * k, 6 * k, sw, mul(col, 0.85f), 0, col, paint);
        g.eye(bx - 7 * k, by - 4 * k, 5.5f * k, lx, ly, blink); g.eye(bx + 7 * k, by - 4 * k, 5.5f * k, lx, ly, blink);
        g.ellipse(bx, by + 6 * k, 4 * k, (1.5f + 4 * p) * k, sw, ink);
        if (p > 0.5f) g.glow(bx, by, 50 * k, alpha(col, 0.5f * p));
    } break;
    case I_PAD: {
        float inf = 1 + slow * 0.25f + sinf(t * 1.5f + i) * 0.04f, cy = fy - 62 * k + sinf(t * 1.2f) * 4 * k;
        static const float OX[6] = { -30, -14, 6, 26, -18, 14 }, OY[6] = { 6, -10, -14, 4, 12, 12 }, OR[6] = { 18, 22, 24, 18, 18, 18 };
        for (int c = 0; c < 6; c++) g.orb(cx + OX[c] * k * inf, cy + OY[c] * k * inf, OR[c] * k * inf, mixc(col, C(1, 1, 1), 0.55f), 0, col, paint);
        if (blink > 0.5f || slow > 0.4f) { g.arc(cx - 9 * k, cy - 2 * k, 5 * k, 1.1f * PI, 1.9f * PI, 1.4f * k, ink); g.arc(cx + 9 * k, cy - 2 * k, 5 * k, 1.1f * PI, 1.9f * PI, 1.4f * k, ink); }
        else { g.eye(cx - 9 * k, cy - 3 * k, 5.5f * k, lx, ly, 0); g.eye(cx + 9 * k, cy - 3 * k, 5.5f * k, lx, ly, 0); }
        g.orb(cx - 18 * k, cy + 6 * k, 4 * k, C(1, 0.55f, 0.65f, 0.6f)); g.orb(cx + 18 * k, cy + 6 * k, 4 * k, C(1, 0.55f, 0.65f, 0.6f));
        g.ellipse(cx, cy + 8 * k, (4 + 3 * slow) * k, (2 + 4 * slow) * k, 0, ink);
    } break;
    case I_PLUCK: {
        float cy = fy - 58 * k + p * 10 * k + sinf(t * 1.7f + i) * 3 * k;
        g.line(cx, fy - 150 * k, cx, cy - 12 * k, 0.6f * k, C(0.9f, 0.9f, 0.95f, 0.7f));
        for (int sd = -1; sd <= 1; sd += 2) for (int j = 0; j < 4; j++) {
            float tw = p * sinf(j * 2.1f + t * 30) * 6 * k;
            float kx = cx + sd * (16 + j * 3) * k, ky = cy - 12 * k + j * 7 * k + tw, fx = cx + sd * (30 + j * 4) * k, fyy = cy + 6 * k + j * 7 * k - tw;
            g.line(cx + sd * 6 * k, cy + j * 3 * k - 4 * k, kx, ky, 1.5f * k, dark); g.line(kx, ky, fx, fyy, 1.3f * k, dark);
        }
        g.orb(cx, cy, 17 * k, col, 0, col, paint);
        g.eye(cx - 7 * k, cy - 5 * k, 5 * k, lx, ly, blink); g.eye(cx + 7 * k, cy - 5 * k, 5 * k, lx, ly, blink);
        g.eye(cx - 3 * k, cy - 13 * k, 3 * k, lx, ly, blink); g.eye(cx + 3 * k, cy - 13 * k, 3 * k, lx, ly, blink);
        g.arc(cx, cy + 3 * k, 6 * k, 0.2f * PI, 0.8f * PI, 1.2f * k, ink);
    } break;
    case I_VOX: {
        float cy = fy - 58 * k + bob - pitch * 8 * k;
        g.ellipse(cx - 7 * k, cy + 34 * k, 8 * k, 5 * k, 0.4f, C(0.9f, 0.2f, 0.3f)); g.ellipse(cx + 7 * k, cy + 34 * k, 8 * k, 5 * k, -0.4f, C(0.9f, 0.2f, 0.3f));
        g.orb(cx, cy + 34 * k, 3 * k, C(0.7f, 0.1f, 0.2f));
        g.orb(cx, cy, 30 * k, col, 0, col, paint);
        float brow = 4 * k + pitch * 6 * k;
        g.line(cx - 15 * k, cy - 12 * k - brow, cx - 5 * k, cy - 14 * k - brow, 1.5f * k, ink); g.line(cx + 5 * k, cy - 14 * k - brow, cx + 15 * k, cy - 12 * k - brow, 1.5f * k, ink);
        g.eye(cx - 10 * k, cy - 6 * k, 6.5f * k, lx, ly, slow > 0.5f ? 1.0f : blink); g.eye(cx + 10 * k, cy - 6 * k, 6.5f * k, lx, ly, slow > 0.5f ? 1.0f : blink);
        g.ellipse(cx, cy + 12 * k, (5 + 4 * slow) * k, (2 + 11 * slow) * k, 0, C(0.35f, 0.08f, 0.15f));
    } break;
    }
    if (label) g.text(cx, fy + 12 * k, 1.7f, BANDNAME[inst], alpha(TXT, 0.85f), 1);
}

static float prevAge[MAXTR];
static void hitParticles(int i, int inst, float cx, float fy, float k, Hit h) {
    bool fresh = h.age < prevAge[i] - 0.02f && h.age < 0.08f; prevAge[i] = h.age;
    if (!fresh) return;
    Col c = mixc(ICOL[inst], C(1, 1, 1), 0.3f);
    if (isDrum(inst)) { for (int n = 0; n < 3; n++) addPart(PK_SPARK, cx + pr(-20, 20) * k, fy - pr(40, 80) * k, pr(-120, 120), pr(-260, -100), 0.5f, 2.5f * k, c); }
    else addPart(PK_NOTE, cx + pr(-14, 14) * k, fy - pr(70, 100) * k, pr(-20, 20), pr(-70, -40), 1.6f, 5 * k, c);
}

// ------------------------------------------------------------------ the bomb (after ggpaint's)
struct Bomb { float x, y, t; int m; }; // m: the moment it was dropped on
static std::vector<Bomb> bombs;
static float g_shake;
static void drawBomb(float x, float y, float t, float k) {
    float w = 1 + sinf(t * 30) * 0.04f * (t > 0.9f ? 2.0f : 1.0f), red = t > 0.9f ? 0.5f + 0.5f * sinf(t * 40) : 0;
    g.orb(x, y + 2 * k, 14 * k, C(0, 0, 0, 0.35f));
    g.orb(x, y, 14 * k * w, mixc(C(0.16f, 0.16f, 0.2f), C(0.9f, 0.15f, 0.1f), red), 0.1f, C(1, 0.3f, 0.2f));
    g.panel(x - 5 * k, y - 17 * k, 10 * k, 6 * k, 2, C(0.5f, 0.5f, 0.55f), C(0.3f, 0.3f, 0.35f), RIM, true);
    float fl = (1 - clampf(t / 1.4f, 0, 1)) * 12 * k;
    float fx = x + 4 * k + fl * 0.6f, fy = y - 18 * k - fl;
    g.line(x, y - 17 * k, fx, fy, 1.4f * k, C(0.75f, 0.65f, 0.45f));
    g.glow(fx, fy, (10 + 6 * sinf(t * 50)) * k, C(1, 0.7f, 0.2f, 0.9f)); g.orb(fx, fy, 2.2f * k, C(1, 0.95f, 0.6f), 1, C(1, 1, 0.8f));
    g.eye(x - 5 * k, y - 2 * k, 3.5f * k, clampf((MX - x) / 100, -1, 1), clampf((MY - y) / 100, -1, 1), 0);
    g.eye(x + 5 * k, y - 2 * k, 3.5f * k, clampf((MX - x) / 100, -1, 1), clampf((MY - y) / 100, -1, 1), 0);
}
static void explode(const Bomb& b) {
    snap(); const int M = b.m; int hitN = 0;
    for (int i = 0; i < S.ntr; i++) {
        Track& T = S.tr[i]; int L = trackLen(T);
        u8 on[STEPS], val[STEPS]; memcpy(on, T.on[M], STEPS); memcpy(val, T.val[M], STEPS);
        for (int s = 0; s < L; s++) {
            if (!on[s]) continue;
            float x, y, r; beadGeom(i, s, val[s], x, y, r); float dx = x - b.x, dy = y - b.y, d = sqrtf(dx * dx + dy * dy);
            if (d > 100) continue;
            hitN++; T.on[M][s] = 0; float k = 1 / tmax(d, 8.0f);
            addPart(PK_DEBRIS, x, y, dx * k * pr(300, 600) + pr(-80, 80), dy * k * pr(300, 600) - pr(200, 450), pr(0.8f, 1.4f), r, beadCol(T.inst, val[s]), T.paint);
            if (rnd01(prng) < 0.65f) {
                int ns = (s + (int)pr(1, 4) * (rnd01(prng) < 0.5f ? -1 : 1) + L) % L;
                if (!T.on[M][ns] && !on[ns]) { T.on[M][ns] = 1; T.val[M][ns] = val[s]; float nx, ny, nr; beadGeom(i, ns, val[s], nx, ny, nr); addPart(PK_SPARK, nx, ny, 0, 0, 0.6f, nr * 1.5f, beadCol(T.inst, val[s])); }
            }
        }
    }
    for (int n = 0; n < 14; n++) addPart(PK_SMOKE, b.x + pr(-20, 20), b.y + pr(-20, 20), pr(-90, 90), pr(-110, 40), pr(0.8f, 1.6f), pr(10, 22), C(0.4f, 0.4f, 0.4f));
    for (int n = 0; n < 24; n++) addPart(PK_SPARK, b.x, b.y, pr(-500, 500), pr(-600, 200), pr(0.3f, 0.8f), pr(2, 4), C(1, pr(0.5f, 0.9f), 0.2f));
    addPart(PK_WAVE, b.x, b.y, 0, 0, 0.45f, 4, C(1, 1, 1)); addPart(PK_WAVE, b.x, b.y, 0, 0, 0.6f, 1, C(1, 1, 1));
    g_shake = 1;
    A.preview(I_KICK, 4, 1.0f, 0.0f); A.preview(I_CLAP, 4, 1.0f, 1.0f); A.preview(I_SHAKER, 4, 1.0f, 1.0f); A.preview(I_HAT, 4, 0.8f, 1.0f);
    say(hitN ? "KABOOM! BEADS EVERYWHERE - CTRL+Z IF YOU MISS THEM" : "KABOOM! (IT MISSED EVERYTHING)");
}
static void updateBombs(float dt) {
    for (size_t i = 0; i < bombs.size();) {
        Bomb& b = bombs[i]; b.t += dt;
        if (rnd01(prng) < dt * 40) addPart(PK_SPARK, b.x + 4 + (1 - clampf(b.t / 1.4f, 0, 1)) * 7, b.y - 18 - (1 - clampf(b.t / 1.4f, 0, 1)) * 12, pr(-60, 60), pr(-120, -20), 0.35f, 1.6f, C(1, 0.8f, 0.3f));
        if (b.t >= 1.4f) { Bomb c = b; bombs[i] = bombs.back(); bombs.pop_back(); explode(c); continue; }
        i++;
    }
    g_shake = tmax(0.0f, g_shake - dt * 2.2f);
}

// ------------------------------------------------------------------ the show
static bool g_show, g_showAuto, g_bouncing; static double g_showExitAt = -1, g_pressedAt = -100;
static BounceJob g_job; static char g_bounceName[64];
static int lastCycle = -1;

static void drawSunFace(float W, float H, float sunYf, float level) {
    float sx = (W * 0.8f - g.ox) / g.s, sy = (H * sunYf - g.oy) / g.s, sr = H * 0.037f / g.s;
    if (sy > 470 || sr < 6) return;
    float blink = fmodf((float)g_time * 0.23f, 1.0f) > 0.97f ? 1.0f : 0.0f;
    g.eye(sx - sr * 0.35f, sy - sr * 0.15f, sr * 0.22f, -0.5f, 0.6f, blink); g.eye(sx + sr * 0.35f, sy - sr * 0.15f, sr * 0.22f, -0.5f, 0.6f, blink);
    float m = clampf(level * 5, 0, 1);
    if (m > 0.15f) g.ellipse(sx, sy + sr * 0.38f, sr * 0.2f, sr * (0.06f + 0.2f * m), 0, C(0.45f, 0.15f, 0.1f));
    else g.arc(sx, sy + sr * 0.12f, sr * 0.32f, 0.2f * PI, 0.8f * PI, sr * 0.06f, C(0.45f, 0.15f, 0.1f));
}

static void drawRecordPress(float prog, bool done, float barF) {
    float rx = 640, ry = 215, rr = 92;
    float stomp = done ? 0 : powf(1 - (barF - floorf(barF)), 6);
    float py = 40 + stomp * 34;
    g.panel(600, -20, 80, py + 20, 6, C(0.55f, 0.57f, 0.62f), C(0.35f, 0.36f, 0.4f), RIM, true);
    g.panel(560, py + 10, 160, 24, 8, C(0.6f, 0.62f, 0.68f), C(0.38f, 0.39f, 0.44f), RIM, true);
    g.eye(620, py + 22, 6, 0, 0.5f, stomp > 0.6f ? 1.0f : 0.0f); g.eye(660, py + 22, 6, 0, 0.5f, stomp > 0.6f ? 1.0f : 0.0f);
    g.shadow(rx - rr, ry - rr + 8, rr * 2, rr * 2, rr, 14, 0.5f);
    g.orb(rx, ry, rr, C(0.07f, 0.07f, 0.09f), 0, C(0, 0, 0, 0), done ? 5 : 0);
    int grooves = (int)(prog * 14);
    for (int k = 0; k < grooves; k++) { float r = rr - 6 - k * 4; if (r > 36) g.groove(rx, ry, r, r - 1.5f, C(0.18f, 0.18f, 0.22f, 0.9f), C(0.3f, 0.3f, 0.35f)); }
    float spin = (float)g_time * (done ? 3.0f : 14.0f);
    g.line(rx + cosf(spin) * 40, ry + sinf(spin) * 40, rx + cosf(spin) * (rr - 6), ry + sinf(spin) * (rr - 6), 2, C(1, 1, 1, 0.25f));
    Col kc = hsv(S.key / 12.0f + 0.05f, 0.55f, 1);
    g.orb(rx, ry, 34, kc, 0.15f, kc, S.tr[0].paint);
    g.text(rx, ry - 9, 2.6f, "GG", C(0.15f, 0.1f, 0.1f), 1, false);
    g.orb(rx, ry + 16, 3, C(0.1f, 0.1f, 0.1f));
    g.panel(470, 324, 340, 14, 7, C(0.05f, 0.05f, 0.07f), C(0.1f, 0.1f, 0.13f), RIM, false);
    g.panel(472, 326, 336 * prog + 0.01f, 10, 5, ACCENT, mul(ACCENT, 0.55f), ACCENT, true);
}

static void drawShow(float W, float H, float dt, float sunYf, float level) {
    bool bounce = g_bouncing || g_time - g_pressedAt < 3.0;
    bool jobDone = !g_bouncing;
    float head = g_head; int bar = g_bar, m = g_pm; bool playing = g_vis; float stepSec = 60.0f / tmax(S.bpm, 30) / 4.0f;
    if (g_bouncing) { head = g_job.head; bar = g_job.bar; m = g_job.moment; playing = g_job.playing != 0; stepSec /= tmax(1.0f, (float)g_job.ff); }
    float beat = playing ? fmodf(head, 4.0f) / 4.0f : fmodf((float)g_time * 0.4f, 1.0f);
    if (playing) { int cyc = bar / 4; if (bar % 4 == 0 && head < 1 && cyc != lastCycle) { lastCycle = cyc; if (cyc > 0) confetti(640, 120, 60, 500); } }

    drawSunFace(W, H, sunYf, level);
    // spotlights from the rafters
    int n = tmax(S.ntr, 1);
    float gap = tmin(190.0f, 1040.0f / n);
    for (int i = 0; i < S.ntr; i++) {
        float cx = 640 + (i - (n - 1) * 0.5f) * gap; Hit h = hitOf(i, bar * (float)STEPS + head, m, playing, stepSec);
        float sw = sinf((float)g_time * 0.6f + i * 1.7f) * 0.15f, ang = PI / 2 + sw;
        float sx = cx - cosf(ang) * 600, sy = -40;
        g.raw(g.X((sx + cx) / 2), g.Y((sy + 520) / 2), cosf(ang), sinf(ang), 330 * g.s, 70 * g.s, 0, alpha(ICOL[S.tr[i].inst], 0.12f + 0.25f * expf(-h.age * 4)), alpha(ICOL[S.tr[i].inst], 0.1f), C(0, 0, 0, 0), 4, 0, 0, 0);
    }
    // the stage
    g.shadow(70, 572, 1140, 70, 22, 16, 0.5f);
    g.panel(70, 568, 1140, 64, 22, C(0.55f, 0.36f, 0.22f), C(0.32f, 0.2f, 0.12f), C(1, 0.8f, 0.6f), true);
    for (int k = 1; k < 12; k++) g.line(70 + k * 95, 574, 70 + k * 95, 626, 0.8f, C(0.25f, 0.15f, 0.08f, 0.6f));
    for (int i = 0; i < S.ntr; i++) {
        float cx = 640 + (i - (n - 1) * 0.5f) * gap; Hit h = hitOf(i, bar * (float)STEPS + head, m, playing, stepSec);
        g.glow(cx, 590, 120, alpha(ICOL[S.tr[i].inst], 0.15f + 0.3f * expf(-h.age * 5)));
        drawChar(i, S.tr[i].inst, cx, 590, 1.25f, h, beat, S.tr[i].muted ? 0 : S.tr[i].paint, true);
        hitParticles(i, S.tr[i].inst, cx, 590, 1.25f, h);
    }
    if (S.ntr == 0) g.text(640, 470, 3, "THE STAGE IS EMPTY - PLANT SOME SEEDS FIRST", TXT, 1);
    // the crowd
    for (int c = 0; c < 17; c++) {
        float x = 40 + c * 75 + (c % 2) * 18, hop = playing ? fabsf(sinf((beat + c * 0.13f) * 2 * PI)) * 10 : 0, y = 708 - hop;
        Col hc = hsv(c * 0.13f, 0.25f, 0.13f);
        g.orb(x, y + 30, 34, hc); g.orb(x, y - 14, 22, hc);
        if (playing && (c % 3 == 1)) { float ax = x + 18, ay = y - 30 - hop * 1.5f; g.line(x + 14, y + 4, ax, ay, 5, hc); if (c % 6 == 1) { g.glow(ax, ay - 8, 26, C(1, 0.8f, 0.4f, 0.6f)); g.orb(ax, ay - 6, 3, C(1, 0.9f, 0.6f), 1, C(1, 1, 0.8f)); } }
        if (c == 8) { float sy2 = y - 70 - hop; g.line(x, y - 20, x, sy2 + 18, 3, C(0.5f, 0.35f, 0.2f)); g.panel(x - 40, sy2 - 14, 80, 32, 4, C(0.98f, 0.96f, 0.9f), C(0.85f, 0.83f, 0.78f), C(1, 1, 1), true); g.text(x, sy2 - 4, 2.2f, "GG!!", C(0.85f, 0.2f, 0.3f), 1, false); }
    }
    // up top: the title, or the record press while a bounce runs
    if (bounce) {
        drawRecordPress(jobDone ? 1.0f : (float)g_job.progress, jobDone, (float)g_job.bar + g_job.head / STEPS);
        if (!jobDone) {
            g.text(640, 22, 3.6f, "PRESSING YOUR RECORD", ACCENT, 1);
            char b[64]; snprintf(b, sizeof b, "FAST FORWARD X%d - %d%%", (int)(g_job.ff + 0.5f), (int)(g_job.progress * 100)); g.text(640, 346, 2.0f, b, TXT, 1);
        } else {
            g.text(640, 22, 4.2f, "PRESSED!", ACCENT, 1);
            char b[80]; snprintf(b, sizeof b, "SAVED %s", g_bounceName); for (char* c = b; *c; c++) if (*c == '_') *c = '-'; g.text(640, 346, 2.0f, b, TXT, 1);
        }
    } else {
        g.shadow(370, 26, 540, 84, 24, 14, 0.45f);
        g.panel(370, 22, 540, 84, 24, PANEL_T, PANEL_B, RIM, true);
        g.text(640, 34, 4.4f, "GGMUSIC LIVE", ACCENT, 1);
        static const char* ML[MOMENTS] = { "A", "B", "C", "D" };
        char b[96]; std::string cn = chordName(S, playing ? bar & 3 : 0);
        snprintf(b, sizeof b, "%s  -  %s  -  MOMENT %s", pathOf(S).name, cn.c_str(), ML[m]); g.text(640, 78, 2.2f, b, TXT, 1);
        if (!g_playing) g.text(640, 160, 3.0f, "PRESS SPACE TO START THE SHOW", alpha(TXT, 0.6f + 0.4f * sinf((float)g_time * 4)), 1);
    }
    if (button(ID_MISC + 30, 1176, 20, 88, 28, "BACK", false, "BACK TO THE RINGS (TAB)")) { g_show = false; g_showAuto = false; }
    if (!hint) hint = "TAB: BACK TO THE RINGS  -  SPACE PLAYS  -  A TO ; JAMS WITH THE ONE ON THE KEYS";
    (void)dt;
}

// the little band in the top corners of the ring view: whoever is on the keys, and a guest who changes every bar
static void miniBand(float beat) {
    if (S.ntr <= 0) return;
    float stepSec = 60.0f / tmax(S.bpm, 30) / 4.0f;
    int a = tmin(g_focus, S.ntr - 1), b = S.ntr > 1 ? (g_vis ? (g_bar + 1) % S.ntr : (a + 1) % S.ntr) : -1;
    if (b == a && S.ntr > 1) b = (b + 1) % S.ntr;
    Hit ha = hitOf(a, g_abs, g_pm, g_vis, stepSec);
    drawChar(a, S.tr[a].inst, 368, 176, 0.62f, ha, beat, S.tr[a].muted ? 0 : S.tr[a].paint, false); hitParticles(a, S.tr[a].inst, 368, 176, 0.62f, ha);
    if (b >= 0) { Hit hb = hitOf(b, g_abs, g_pm, g_vis, stepSec); drawChar(b, S.tr[b].inst, 912, 176, 0.62f, hb, beat, S.tr[b].muted ? 0 : S.tr[b].paint, false); hitParticles(b, S.tr[b].inst, 912, 176, 0.62f, hb); }
}
