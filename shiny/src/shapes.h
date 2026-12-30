// shapes.h - the page for changing single shapes of a crown or tiara: pick one on the piece itself or on a little plan seen from
// above, take it out or put it back, change its height, swap it for another. What was done is kept in Jewel::part.
#pragma once

static const int NOPART = 999; static int g_partAt = NOPART; static bool g_partBoth, g_partHeld, g_partWasTurning, g_partGo; static float g_partSpin, g_partMoved, g_planY; static int g_partSeen;   // g_partAt: the picked one. g_partBoth: changes go to its mirror image too. g_partGo, g_partSpin: turning the stand to show it

static void shapesPage(bool open) { if (open) { g_partWasTurning = LB.turn; LB.turn = false; g_partAt = NOPART; } else if (g_partWasTurning) LB.turn = true; g_partGo = false; g_partHeld = false; }   // it holds still while shapes are being picked
template <class T> static void changePart(int i, T f) {
    const int lo = crownFirst(JW), M = crownCount(JW); int m = -i; if (m >= lo + M) m -= M; unsigned short& p = partOf(JW, i); p = (unsigned short)f(p); if (g_partBoth && m != i) { unsigned short& q = partOf(JW, m); q = p; }   // the other side becomes the same, whatever it was
}
static void togglePart(int i) { changePart(i, [](int p) { return p ^ PT_GONE; }); A.play(S_CLICK, .4f, partOf(JW, i) & PT_GONE ? .8f : 1.1f); }

static vec3 partWorld(int i, float u, float v) {   // a place on a shape as it stands on the bench. u: -1 to 1 across it, v: 0 to 1 up it
    const float st = crownStep(JW), x = i * st, q = crownHeight(JW, x / CROWN_R, i) * partHigh(partOf(JW, i)); return xry(jewelYaw()).dir(crownPt(V2(x + u * st * .5f, crownRail(JW) + v * q))) * jview(JW).K + V(0, .061f, 0);
}
static vec2 onScreen(vec3 p) { const vec3 d = p - F.cam; const float z = tmax(.05f, dot(d, F.f)); return V2(U.W * .5f * (1 + dot(d, F.r) / (z * F.tx)), 450 * (1 - dot(d, F.u) / (z * F.ty))); }
static bool partFaces(int i) { const float a = i * crownStep(JW) / CROWN_R; return dot(xry(jewelYaw()).dir(JW.strap == HW_HEADBAND ? crownOut(a, 9) : V(sinf(a), 0, cosf(a))), F.cam - partWorld(i, 0, .5f)) > 0; }
static int partUnder(float x, float y) {   // the shape at a place on the screen. Those on the near side come first
    int best = NOPART; float least = 1e9f; const int lo = crownFirst(JW), M = crownCount(JW); for (int i = lo; i < lo + M; i++) {
        const vec2 a = onScreen(partWorld(i, 0, .06f)), b = onScreen(partWorld(i, 0, .94f)), l = onScreen(partWorld(i, -1, .4f)), r = onScreen(partWorld(i, 1, .4f)); const float dx = b.x - a.x, dy = b.y - a.y, t = clampf(((x - a.x) * dx + (y - a.y) * dy) / (dx * dx + dy * dy + 1e-6f), 0, 1), ex = x - a.x - dx * t, ey = y - a.y - dy * t, d = sqrtf(ex * ex + ey * ey), wide = tmax(6.f, fabsf(r.x - l.x) * .5f); if (d > wide) continue; const float s = d + (partFaces(i) ? 0 : 1000); if (s < least) { least = s; best = i; } }
    return best;
}
static void partFrame(int i, float w, Col c, bool dashed) {   // a line round where a shape stands, or stood
    static const vec2 P[5] = { { -.92f, .02f }, { .92f, .02f }, { .92f, 1.02f }, { -.92f, 1.02f }, { -.92f, .02f } }; for (int k = 0; k < 4; k++) { const int n = k & 1 ? 9 : 7; vec2 was = onScreen(partWorld(i, P[k].x, P[k].y)); for (int j = 1; j <= n; j++) { const float t = j / (float)n; const vec2 q = onScreen(partWorld(i, lerpf(P[k].x, P[k + 1].x, t), lerpf(P[k].y, P[k + 1].y, t))); if (!dashed || j & 1) U.line(was.x, was.y, q.x, q.y, w, c); was = q; } }
}
static void pickPart(int i) { if (i == g_partAt) togglePart(i); else { g_partAt = i; A.play(S_CLICK, .3f); } }   // a second click on the same one takes it out or puts it back
static void shapesOnCrown() {   // drawn before the panels, so they cover what sticks out
    if (bare(JW)) { g_partAt = NOPART; return; } const int lo = crownFirst(JW), M = crownCount(JW); if (g_partAt < lo || g_partAt >= lo + M) g_partAt = NOPART; if (g_partGo) { LB.spin = damp(LB.spin, g_partSpin, 7, DT); if (LB.drag || fabsf(LB.spin - g_partSpin) < 2e-3f) g_partGo = false; }
    const bool stage = fabsf(I.x - U.W / 2) < U.W / 2 - 330 && I.y > 100 && I.y < 715; const int over = stage && !(g_partHeld && g_partMoved > 6) ? partUnder(I.x, I.y) : NOPART;
    if (M <= 25) for (int i = lo; i < lo + M; i++) if ((partOf(JW, i) & PT_GONE) && i != g_partAt && i != over && partFaces(i)) partFrame(i, 1.1f, fade(CREAM, .38f), true);
    if (over != NOPART && over != g_partAt) partFrame(over, 1.4f, fade(BRASS, .9f), partOf(JW, over) & PT_GONE); if (g_partAt != NOPART) partFrame(g_partAt, 2, fade(CREAM, partFaces(g_partAt) ? .95f : .35f), partOf(JW, g_partAt) & PT_GONE);
    if (I.lh) { g_partHeld = stage && !g_uiPress; g_partMoved = 0; } if (g_partHeld) g_partMoved += fabsf(I.dx) + fabsf(I.dy); if (g_partHeld && I.lu) { if (g_partMoved < 6 && over != NOPART) pickPart(over); g_partHeld = false; } else if (!I.l) g_partHeld = false;   // a drag turns the piece, a click picks
    if (I.rh && over != NOPART) { g_partAt = over; togglePart(over); } if (g_partAt != NOPART && g_hit[VK_DELETE]) { g_hit[VK_DELETE] = false; togglePart(g_partAt); }
}
static float shapesPlan(float x, float y, float w) {   // seen from above, the front toward you. A headband is seen from the front, going over the head
    const bool over = JW.strap == HW_HEADBAND; const float flip = over ? -1.f : 1.f;
    y = U.para(x, y, w, "Click a shape on the piece or on this plan. Click it again to take it out or put it back.", 12, 19, CREAM) + 14; const int lo = crownFirst(JW), M = crownCount(JW); const float R = 88, cx = x + w / 2, cy = y + R + 12, da = crownStep(JW) / CROWN_R, r = clampf(da * R * .36f, 2.2f, 9); auto at = [&](float a) { return V2(cx + sinf(a) * R, cy + cosf(a) * R * flip); };
    g_planY = cy; g_partSeen = g_partAt == NOPART ? 0 : partOf(JW, g_partAt); const float span = crowned(JW) ? PI : bandSpan(JW); for (int k = 0; k < 60; k++) { const vec2 a = at(lerpf(-span, span, k / 60.f)), b = at(lerpf(-span, span, (k + 1) / 60.f)); U.line(a.x, a.y, b.x, b.y, 2, fade(BRASS, .45f)); }
    int near2 = NOPART; { const float ex = I.x - cx, ey = I.y - cy, d = sqrtf(ex * ex + ey * ey); if (fabsf(d - R) < 16) { const float a = atan2f(ex, ey * flip); float least = tmax(da * .6f, .08f); for (int i = lo; i < lo + M; i++) { const float q = fabsf(wrapAngle(a - i * da)); if (q < least) { least = q; near2 = i; } } } if (near2 != NOPART) g_uiHot = true; }
    int left = 0; for (int i = lo; i < lo + M; i++) { const int p = partOf(JW, i); const vec2 q = at(i * da); if (g_marking) { const MarkIn of("Shapes, on the plan"); char n[32]; snprintf(n, sizeof n, i ? "Shape %+d" : "Shape 0 (front)", i); mark(MK_TILE, n, q.x - 4, q.y - 4, 8, 8, true, i == g_partAt, p & PT_GONE ? "taken out" : ""); } if (p & PT_GONE) { U.disc(q.x, q.y, r, Ui::solid()); U.ring(q.x, q.y, r, 1.2f, fade(DIM, .9f)); } else { left++; U.disc(q.x, q.y, r, p ? GOOD : BRASS); } if (i == g_partAt || i == near2) U.ring(q.x, q.y, r + 4, i == g_partAt ? 2.f : 1.2f, CREAM); }
    U.textf(cx, cy - 16, 20, 1, CREAM, "%d", left); U.textf(cx, cy + 9, 11, 1, DIM, left == M ? "shapes" : "of %d shapes", M); U.textf(cx, cy + R - 30, 10, 1, DIM, over ? "Seen from the front" : "Front");
    if (near2 != NOPART && I.lh) { pickPart(near2); g_partGo = true; const float a = near2 * da; g_partSpin = over ? 0.f : jview(JW).sway <= 0 ? LB.spin + wrapAngle(-a - LB.spin) : clampf(-a - jview(JW).sway * sinf(g_jsway), -1.3f, 1.3f); } return cy + R + 26;
}
