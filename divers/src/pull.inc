// pull.inc - part of Game (game.h): getting the handle. Space doesn't open the canopy, it makes him reach back for it. Three lines cross the
// circle one after the other, each from another side and at any angle, and each has to be stopped while it touches the target. One miss and
// he lets go, arches, and reaches again with three new lines. Every reach costs him some of his balance, and so does every second it takes.
// How fast the lines are and how big the target is comes from how fast he goes across and how flat: out of a full track it is a little harder.

struct Pull { bool on; int n, fails; float t, wait, time, hard, at, flash, tt, bx, by, tx, ty, ang[3], off[3]; } pu = {}; bool autoPull = false;      // n: lines stopped so far. at: where the running one is, off: how far from the target's middle the others were stopped. wait: until he reaches again. autoPull: the tests, always hits
static constexpr float PU_REACH = 1.12f; int pullFails = 0; float pullTime = 0;      // how often he missed and how long it took, in this jump
float puSize() const { return lerpf(0.44f, 0.33f, pu.hard); }                 // the target, in radii of the circle
float puTime() const { return lerpf(0.86f, 0.62f, pu.hard); }                 // seconds a line takes to cross
float puHard() const { float g = len2d(vel) / tmax(-vel.y, 1.0f); return clampf(0.55f * smooth(12, 44, len2d(vel)) + 0.45f * smooth(0.3f, 1.1f, g), 0, 1); }
void puAim(float& x, float& y) const { x = cosf(pu.ang[pu.n]); y = sinf(pu.ang[pu.n]); }      // the way the running line moves
void pullTry() {
    pu.n = 0; pu.t = 0; pu.wait = 0; pu.at = -PU_REACH; pu.hard = puHard(); float a = rnd(0, 2 * PI), r = rnd(0.05f, 0.28f); pu.bx = cosf(a) * r; pu.by = sinf(a) * r;
    for (int i = 0; i < 3; i++) for (int k = 0; k < 40; k++) { pu.ang[i] = rnd(0, 2 * PI); bool own = true; for (int j = 0; j < i; j++) own &= fabsf(sinf(pu.ang[i] - pu.ang[j])) > 0.5f; if (own) break; }      // never two that look the same
}
void pullOpen() { pu = Pull(); pu.on = true; pu.tt = rnd(0, 60); pullTry(); A->play(S_UI2, 0.5f, 0.9f); }
void pullMiss() {
    pu.fails++; pullFails++; pu.wait = 0.36f; pu.flash = 1; A->play(S_MISS, 0.4f); shake = tmax(shake, 0.25f); pop(pu.fails == 1 ? "MISSED THE HANDLE" : pu.fails == 2 ? "MISSED IT AGAIN" : "STILL NOT", C4(1, 0.45f, 0.3f)); }
void pullTick(float dt, bool hit) {
    pu.time += dt; pullTime = pu.time; pu.tt += dt; pu.flash = tmax(0.0f, pu.flash - dt * 2.5f); const float sh = body.shaky = clampf(0.05f * pu.time + 0.17f * pu.fails, 0, 1), t = pu.tt, a = 0.05f + 0.16f * sh, b = 0.07f * sh;
    pu.tx = pu.bx + a * (0.65f * sinf(t * 5.1f) + 0.35f * sinf(t * 8.3f + 1)) + b * sinf(t * 21 + 2); pu.ty = pu.by + a * (0.65f * sinf(t * 4.3f + 2) + 0.35f * sinf(t * 9.1f)) + b * sinf(t * 24);
    if (pu.wait > 0) { pu.wait -= dt; if (pu.wait <= 0) pullTry(); return; }
    pu.t += dt; const float T = puTime(); pu.at = lerpf(-PU_REACH, PU_REACH, tmin(pu.t / T, 1.0f)); float x, y; puAim(x, y); const float d = pu.at - (pu.tx * x + pu.ty * y); if (autoPull) hit = d > -0.03f;
    if (hit && pu.t > 0.07f) { if (fabsf(d) > puSize()) { pullMiss(); return; } pu.off[pu.n++] = d; pu.t = 0; pu.at = -PU_REACH; A->play(S_RING, 0.35f, 0.9f + 0.15f * pu.n); if (pu.n == 3) deploy(); }
    else if (pu.t >= T) pullMiss();
}
void pullHud(Ui& ui) {
    if (!pu.on || ph != P_FREE) return; const float r = 38, cx = W - 55.0f, cy = 145, e = r + 8; const bool miss = pu.wait > 0; const Col ink = C4(0.02f, 0.03f, 0.07f, 0.8f), white = C4(0.95f, 0.95f, 0.9f), orange = C4(1, 0.65f, 0.15f), red = C4(1, 0.35f, 0.3f), green = C4(0.35f, 1, 0.45f);
    ui.rect(cx - r - 10, cy - r - 10, 2 * r + 21, 2 * r + 21, C4(0.02f + 0.4f * pu.flash, 0.03f, 0.07f, 0.5f)); ui.frame(cx - r - 10, cy - r - 10, 2 * r + 21, 2 * r + 21, miss ? red : C4(0.95f, 0.62f, 0.15f, 0.9f)); ui.disc(cx, cy, r, C4(0.05f, 0.09f, 0.17f, 0.75f), 36); ui.ringO(cx, cy, r, 1, C4(0.8f, 0.85f, 0.95f, 0.9f), 36);
    const float gx = floorf(cx + pu.tx * r + 0.5f), gy = floorf(cy - pu.ty * r + 0.5f), s = puSize() * r; Col c = miss ? red : green; c.a = 0.35f; ui.disc(gx, gy, s, c, 24); c.a = 0.95f; ui.ringO(gx, gy, s, 1, c, 24);
    auto line = [&](int i, float at, Col q) { const float x = cosf(pu.ang[i]), y = -sinf(pu.ang[i]), h = sqrtf(tmax(e * e - at * at * r * r, 60.0f)), px = cx + x * at * r, py = cy + y * at * r; for (int k = 0; k < 2; k++) ui.line(px + y * h, py - x * h, px - y * h, py + x * h, k ? 1.0f : 3.0f, k ? q : ink); };
    for (int i = 0; i < pu.n && i < 3; i++) line(i, clampf(pu.tx * cosf(pu.ang[i]) + pu.ty * sinf(pu.ang[i]) + pu.off[i], -PU_REACH, PU_REACH), orange); if (pu.n < 3) line(pu.n, pu.at, miss ? red : white);
    for (int i = 0; i < 3; i++) { const float x = cx + (i - 1) * 9; ui.rect(x - 3, cy + r + 13, 6, 3, ink); ui.rect(x - 2, cy + r + 14, 4, 1, i < pu.n ? green : C4(0.5f, 0.53f, 0.6f)); }
    if (set.hints) ui.text(W * 0.5f, H - 22, "SPACE OR CLICK WHEN THE LINE IS ON THE CIRCLE, THREE TIMES", 1, white, 1);
}
