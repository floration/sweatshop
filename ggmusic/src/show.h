// show.h - the silly side: a band of googly-eyed creatures, one per colour on the page, that play along with whatever is
// sounding. They stand under the canvas while you paint, take over the whole window in the Show (Tab), and put on a
// fast-forward record-pressing act while a WAV renders. Plus the bomb and particles (notes, confetti, smoke, debris).
// Included once from main.cpp, after the song, the drawing helpers and the canvas layout.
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

// ------------------------------------------------------------------ when did each instrument last sound? (head is in columns)
struct Hit { float age; int val, fx; };
static double jamAt[I_COUNT]; static int jamVal[I_COUNT], jamFx[I_COUNT];
static Hit hitOf(int inst, float head, int m, bool playing, float stepSec) {
    Hit h; h.age = 1e3f; h.val = 0; h.fx = 0;
    if (playing && !S.mute[inst]) {
        int c0 = (int)floorf(head);
        for (int k = 0; k < 32 && h.age > 1e2f; k++) {
            int c = ((c0 - k) % COLS + COLS) % COLS;
            for (int r = ROWS - 1; r >= 0; r--) if (cellInst(S.cell[m][c][r]) == inst && onset(S, m, c, r)) { h.age = (head - c0 + k) * stepSec; h.val = r; h.fx = cellFx(S.cell[m][c][r]); break; }
        }
    }
    float ja = (float)(g_time - jamAt[inst]); if (jamAt[inst] > 0 && ja < h.age) { h.age = ja; h.val = jamVal[inst]; h.fx = jamFx[inst]; }
    return h;
}
// who's on this page
static int bandOf(int m, int* who) {
    int n = 0;
    for (int i = 0; i < I_COUNT; i++) { bool any = false; for (int c = 0; c < COLS && !any; c++) for (int r = 0; r < ROWS; r++) if (cellInst(S.cell[m][c][r]) == i) { any = true; break; } if (any) who[n++] = i; }
    return n;
}

// ------------------------------------------------------------------ the band
static const char* BANDNAME[I_COUNT] = { "Thumpo", "Flaps", "Tweetie", "Wormsley", "Frogbert", "Bella", "Puff", "Spindle", "Moonie", "Beanz" };

static void drawChar(int i, int inst, float cx, float fy, float k, Hit h, float beat, int paint, bool label) {
    Col col = ICOL[inst], dark = mul(col, 0.55f); dark.a = 1; Col ink = C(0.07f, 0.05f, 0.1f);
    float t = (float)g_time, p = expf(-h.age * 9), slow = expf(-h.age * 2.5f), pitch = isDrum(inst) ? 0 : h.val / (float)ROWS;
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
    if (label) g.text(cx, fy + 12 * k, 2, BANDNAME[inst], C(1, 1, 1), 1);
}

static float prevAge[I_COUNT];
static void hitParticles(int i, int inst, float cx, float fy, float k, Hit h) {
    bool fresh = h.age < prevAge[i] - 0.02f && h.age < 0.08f; prevAge[i] = h.age;
    if (!fresh) return;
    Col c = mixc(ICOL[inst], C(1, 1, 1), 0.3f);
    if (isDrum(inst)) { for (int n = 0; n < 3; n++) addPart(PK_SPARK, cx + pr(-20, 20) * k, fy - pr(40, 80) * k, pr(-120, 120), pr(-260, -100), 0.5f, 2.5f * k, c); }
    else addPart(PK_NOTE, cx + pr(-14, 14) * k, fy - pr(70, 100) * k, pr(-20, 20), pr(-70, -40), 1.6f, 5 * k, c);
}

// ------------------------------------------------------------------ the bomb (after ggpaint's)
struct Bomb { float x, y, t, size; int m; };
static std::vector<Bomb> bombs;
static float g_shake;
static void drawBomb(float x, float y, float t, float k) {
    float w = 1 + sinf(t * 30) * 0.04f * (t > 0.9f ? 2.0f : 1.0f), red = t > 0.9f ? 0.5f + 0.5f * sinf(t * 40) : 0;
    g.orb(x, y, 14 * k * w, mixc(C(0.16f, 0.16f, 0.2f), C(0.9f, 0.15f, 0.1f), red), 0.1f, C(1, 0.3f, 0.2f));
    g.flat(x - 5 * k, y - 18 * k, 10 * k, 6 * k, C(0.08f, 0.08f, 0.1f), C(0.08f, 0.08f, 0.1f));
    float fl = (1 - clampf(t / 1.4f, 0, 1)) * 12 * k;
    float fx = x + 4 * k + fl * 0.6f, fy = y - 18 * k - fl;
    g.line(x, y - 17 * k, fx, fy, 1.4f * k, C(0.75f, 0.65f, 0.45f));
    g.glow(fx, fy, (10 + 6 * sinf(t * 50)) * k, C(1, 0.7f, 0.2f, 0.9f)); g.orb(fx, fy, 2.2f * k, C(1, 0.95f, 0.6f), 1, C(1, 1, 0.8f));
    g.eye(x - 5 * k, y - 2 * k, 3.5f * k, clampf((MX - x) / 100, -1, 1), clampf((MY - y) / 100, -1, 1), 0);
    g.eye(x + 5 * k, y - 2 * k, 3.5f * k, clampf((MX - x) / 100, -1, 1), clampf((MY - y) / 100, -1, 1), 0);
}
static void explode(const Bomb& b) {
    // the paint inside the blast is thrown outward from the bang: most of it lands somewhere else on the canvas, the rest is gone
    snap(); const Song was = S; const int M = b.m; int hitN = 0; float bc = (b.x - CVX) / CELL - 0.5f, br = ROWS - 0.5f - (b.y - CVY) / CELL;
    for (int pass = 0; pass < 2; pass++) for (int c = 0; c < COLS; c++) for (int r = 0; r < ROWS; r++) {
        u8 v = was.cell[M][c][r]; float dx = c - bc, dy = r - br, d = sqrtf(dx * dx + dy * dy); if (!v || d > b.size) continue;
        if (!pass) { hitN++; S.cell[M][c][r] = 0; continue; }
        float k = 1 / tmax(d, 0.5f), push = (b.size - d) * pr(0.5f, 1.3f) + 1; Col col = ICOL[cellInst(v)];
        if (M == S.moment && rnd01(prng) < 0.5f) addPart(PK_DEBRIS, cellX(c), cellY(r), dx * k * pr(200, 500), -dy * k * pr(200, 500) - pr(150, 350), pr(0.8f, 1.4f), CELL * 0.4f, col, cellFx(v));
        int nc = (int)floorf(c + dx * k * push + 0.5f), nr = (int)floorf(r + dy * k * push + 0.5f);
        if (rnd01(prng) < 0.8f && nc >= 0 && nc < COLS && nr >= 0 && nr < ROWS && !S.cell[M][nc][nr]) S.cell[M][nc][nr] = v;
    }
    A.preview(I_KICK, 0, FX_FIRE, 1.2f); A.preview(I_CLAP, 8, FX_FIRE, 1.0f); A.preview(I_SHAKER, 14, FX_NONE, 1.0f);
    say(hitN ? "KABOOM! Notes everywhere. Ctrl+Z if you miss them." : "KABOOM! It missed everything.");
    if (M != S.moment) return; // it went off on a page you've turned away from: heard, not seen
    for (int n = 0; n < 14; n++) addPart(PK_SMOKE, b.x + pr(-20, 20), b.y + pr(-20, 20), pr(-90, 90), pr(-110, 40), pr(0.8f, 1.6f), pr(10, 22), C(0.4f, 0.4f, 0.4f));
    for (int n = 0; n < 24; n++) addPart(PK_SPARK, b.x, b.y, pr(-500, 500), pr(-600, 200), pr(0.3f, 0.8f), pr(2, 4), C(1, pr(0.5f, 0.9f), 0.2f));
    addPart(PK_WAVE, b.x, b.y, 0, 0, 0.45f, 4, C(1, 1, 1)); addPart(PK_WAVE, b.x, b.y, 0, 0, 0.6f, 1, C(1, 1, 1));
    g_shake = 1;
}
static void updateBombs(float dt) {
    for (size_t i = 0; i < bombs.size();) {
        Bomb& b = bombs[i]; b.t += dt;
        if (b.m == S.moment && rnd01(prng) < dt * 40) addPart(PK_SPARK, b.x + 4 + (1 - clampf(b.t / 1.4f, 0, 1)) * 7, b.y - 18 - (1 - clampf(b.t / 1.4f, 0, 1)) * 12, pr(-60, 60), pr(-120, -20), 0.35f, 1.6f, C(1, 0.8f, 0.3f));
        if (b.t >= 1.4f) { Bomb c = b; bombs[i] = bombs.back(); bombs.pop_back(); explode(c); continue; }
        i++;
    }
    g_shake = tmax(0.0f, g_shake - dt * 2.2f);
}

// ------------------------------------------------------------------ the show
static bool g_show, g_showAuto, g_bouncing; static double g_showExitAt = -1, g_pressedAt = -100;
static BounceJob g_job; static char g_bounceName[64];
static int lastCycle = -1;

static void drawRecordPress(float prog, bool done, float barF) {
    float rx = 640, ry = 215, rr = 92;
    float stomp = done ? 0 : powf(1 - (barF - floorf(barF)), 6);
    float py = 40 + stomp * 34;
    g.up(600, -20, 80, py + 30); g.up(550, py + 8, 180, 32);
    g.eye(612, py + 24, 9, 0, 0.5f, stomp > 0.6f ? 1.0f : 0.0f); g.eye(668, py + 24, 9, 0, 0.5f, stomp > 0.6f ? 1.0f : 0.0f);
    g.orb(rx, ry, rr, C(0.07f, 0.07f, 0.09f), 0, C(0, 0, 0, 0), done ? 5 : 0);
    int grooves = (int)(prog * 14);
    for (int k = 0; k < grooves; k++) { float r = rr - 8 - k * 6; if (r > 38) g.groove(rx, ry, r, r - 2, C(0.3f, 0.3f, 0.36f), C(0, 0, 0)); }
    float spin = (float)g_time * (done ? 3.0f : 14.0f);
    g.line(rx + cosf(spin) * 40, ry + sinf(spin) * 40, rx + cosf(spin) * (rr - 6), ry + sinf(spin) * (rr - 6), 2, C(1, 1, 1, 0.25f));
    Col kc = hsv(S.key / 12.0f + 0.05f, 0.75f, 1);
    g.orb(rx, ry, 34, kc, 0, kc, FX_CANDY);
    g.text(rx, ry - 18, 2, "GG", C(0, 0, 0), 1);
    g.orb(rx, ry + 10, 4, C(0, 0, 0));
    g.down(470, 322, 340, 20); g.flat(470, 322, 340, 20, C(1, 1, 1), C(1, 1, 1));
    for (int k = 0; k < (int)(prog * 34 + 0.5f); k++) { Col c = hsv(k / 34.0f, 0.9f, 1); g.flat(471 + k * 10, 324, 8, 16, c, c); }
}

static void drawShow(float W, float H) {
    bool bounce = g_bouncing || g_time - g_pressedAt < 3.0;
    bool jobDone = !g_bouncing;
    float head = g_head; int bar = g_bar, m = g_pm; bool playing = g_vis; float stepSec = 60.0f / tmax(S.bpm, 30) / 4.0f;
    if (g_bouncing) { head = g_job.head; bar = g_job.bar; m = g_job.moment; playing = g_job.playing != 0; stepSec /= tmax(1.0f, (float)g_job.ff); }
    float beat = playing ? fmodf(head, 4.0f) / 4.0f : fmodf((float)g_time * 0.4f, 1.0f), col = (bar & 3) * STEPS + head;
    if (playing) { int cyc = bar / 4; if (bar % 4 == 0 && head < 1 && cyc != lastCycle) { lastCycle = cyc; if (cyc > 0) confetti(640, 120, 60, 500); } }

    g.raw(W / 2, H / 2, 1, 0, W / 2, H / 2, 0, C(1, 1, 1), C(1, 1, 1), C(0, 0, 0, 0), 5, 0, 0, 0);
    int who[I_COUNT], n = bandOf(m, who);
    float gap = tmin(190.0f, 1080.0f / tmax(n, 1)), ck = n > 7 ? 1.05f : 1.25f;
    // the painting itself hangs at the back of the stage, the bit that's sounding jumping out of it
    if (!bounce) {
        g.up(334, 24, 612, 306); g.up(340, 30, 600, 294); g.flat(352, 42, 576, 270, C(1, 1, 1), C(1, 1, 1));
        drawPicture(352, 42, 9, m, playing ? col : -1);
    }
    // the stage
    Col w1 = C(0.75f, 0.48f, 0.24f), w2 = C(0.5f, 0.28f, 0.12f);
    g.flat(60, 560, 1160, 72, C(0, 0, 0), C(0, 0, 0)); g.flat(62, 562, 1156, 42, w1, w1); g.flat(62, 606, 1156, 24, w2, w2);
    for (int k = 1; k < 12; k++) g.flat(62 + k * 96.0f, 562, 2, 42, w2, w2);
    for (int i = 0; i < n; i++) {
        float cx = 640 + (i - (n - 1) * 0.5f) * gap; Hit h = hitOf(who[i], col, m, playing, stepSec);
        g.raw(g.X(cx), g.Y(592), 1, 0, 70 * g.s, 16 * g.s, 0, alpha(ICOL[who[i]], 0.4f + 0.6f * expf(-h.age * 5)), alpha(ICOL[who[i]], 0.4f + 0.6f * expf(-h.age * 5)), C(0, 0, 0, 0), 4, 0, 0, 0);
        drawChar(i, who[i], cx, 590, ck, h, beat, h.fx, false);
        const char* nm = BANDNAME[who[i]]; float tw = (float)Gfx::textW(nm, 2); g.flat(cx - tw / 2 - 4, 607, tw + 8, 22, C(0, 0, 0), C(0, 0, 0)); g.text(cx, 610, 2, nm, C(1, 1, 1), 1);
        hitParticles(who[i], who[i], cx, 590, ck, h);
    }
    if (n == 0) { g.up(360, 440, 560, 50); g.text(640, 457, 2, "The stage is empty. Paint something first!", C(0, 0, 0), 1); }
    // the crowd
    for (int c = 0; c < 17; c++) {
        float x = 40 + c * 75 + (c % 2) * 18, hop = playing ? fabsf(sinf((beat + c * 0.13f) * 2 * PI)) * 10 : 0, y = 708 - hop;
        Col hc = hsv(c * 0.13f, 0.25f, 0.13f);
        g.orb(x, y + 30, 34, hc); g.orb(x, y - 14, 22, hc);
        if (playing && (c % 3 == 1)) { float ax = x + 18, ay = y - 30 - hop * 1.5f; g.line(x + 14, y + 4, ax, ay, 5, hc); if (c % 6 == 1) { g.glow(ax, ay - 8, 26, C(1, 0.8f, 0.4f, 0.6f)); g.orb(ax, ay - 6, 3, C(1, 0.9f, 0.6f), 1, C(1, 1, 0.8f)); } }
        if (c == 8) { float sy2 = y - 42; g.line(x, y - 10, x, sy2 + 18, 3, C(0.5f, 0.35f, 0.2f)); g.flat(x - 42, sy2 - 16, 84, 36, C(0, 0, 0), C(0, 0, 0)); g.flat(x - 40, sy2 - 14, 80, 32, C(1, 1, 1), C(1, 1, 1)); g.text(x, sy2 - 5, 2, "GG!!", C(0.9f, 0, 0.1f), 1); }
    }
    // up top while a WAV renders: the record press
    if (bounce) {
        drawRecordPress(jobDone ? 1.0f : (float)g_job.progress, jobDone, (float)g_job.bar + g_job.head / STEPS);
        char b[96]; if (jobDone) snprintf(b, sizeof b, "Pressed! Saved %s", g_bounceName); else snprintf(b, sizeof b, "Pressing your record, fast forward x%d", (int)(g_job.ff + 0.5f));
        float tw = (float)Gfx::textW(b, 2) + 40; g.up(640 - tw / 2, 356, tw, 34); g.text(640, 366, 2, b, C(0, 0, 0), 1);
    } else if (!g_playing) { g.up(410, 346, 460, 38); g.text(640, 358, 2, "Press Space to start the show", C(0, 0, 0), 1); }
}

// the band standing under the canvas while you paint: x0..x1 is the strip, fy the floor
static void miniBand(float x0, float x1, float fy, float k, float beat) {
    int who[I_COUNT], n = bandOf(g_pm, who); float stepSec = 60.0f / tmax(S.bpm, 30) / 4.0f, gap = tmin(130.0f, (x1 - x0) / tmax(n, 1)), mid = (x0 + x1) / 2;
    for (int i = 0; i < n; i++) {
        float cx = mid + (i - (n - 1) * 0.5f) * gap; Hit h = hitOf(who[i], g_col, g_pm, g_vis, stepSec);
        drawChar(i, who[i], cx, fy, k, h, beat, h.fx, false); hitParticles(who[i], who[i], cx, fy, k, h);
    }
}
