// axistests.h - does he turn around his own middle? Follows the line through the middle of him on the screen while he does the fast turns: the word axis in obj\autotest
#pragma once

struct MidLine { float x0, y0, x1, y1; };      // in his picture, 0..1: the line through the middle of what there is to see of him, at its top and at its bottom
static MidLine midLine(const std::vector<u32>& data, int pic, bool lying) {
    const int P = SPR_PX; const u8* a = (const u8*)(data.data() + 256) + (size_t)pic * P * P; double n = 0, sx = 0, sy = 0, sxy = 0, syy = 0; int lo = P, hi = 0;
    for (int y = 0; y < P; y++) for (int x = 0; x < P; x++) if (a[lying ? x * P + y : y * P + x]) { n++; sx += x; sy += y; sxy += x * (double)y; syy += y * (double)y; lo = tmin(lo, y); hi = tmax(hi, y); }
    const double mx = sx / n, my = sy / n, k = (sxy / n - mx * my) / tmax(syy / n - my * my, 1e-6); MidLine m = { (float)((mx + k * (lo - my) + 0.5) / P), (lo + 0.5f) / P, (float)((mx + k * (hi - my) + 0.5) / P), (hi + 0.5f) / P }; return m; }

static void axisTests(Renderer& R, Game& G, bool pics) {
    LOG("does he turn around his own middle"); const float dt = 1.0f / 60, D = 180 / PI; const std::vector<u32> data = buildSpriteData(); FrameDesc fd; char nm[48]; G.set.suit = false;
    for (int z : { 0, 1 }) { G.buildLevel(z); G.lv = z; for (int dir = -1; dir <= 1; dir += 2) {
        G.startJump(); G.phT = 1; Input in; memset(&in, 0, sizeof in); for (int i = 0; i < 30; i++) { G.update(dt, in); G.render(fd, dt); } G.leap(0, 0, 2, dir); G.settle(0, 0); float sw[2] = { 0, 0 }, ang = 0, ang2 = 0, mid1 = 0, mid2 = 0, slide = 0, wl = 0, wr = 0, tl = 9, tr = -9, wasM = 0; int n = 0, wasPic = -1, seen = 0, k = 0; (void)sw;
        for (int i = 0; i < 60 * 4; i++) { memset(&in, 0, sizeof in); in.tuck = true; in.steer = (float)dir; G.update(dt, in); G.render(fd, dt); if (G.ph != P_FREE || fd.spr.size() < 6) break; const Vtx* v = &fd.spr[fd.spr.size() - 6]; const int pic = v[0].r | v[0].g << 8; if (pic < SPR_SPIN * SPR_N || pic >= SPR_SPIN * SPR_N + SPR_SPIN_ROWS * SPR_SPIN_STEPS || i < 60) continue;
            const vec3 a = V(v[0].x, v[0].y, v[0].z), ax = V(v[1].x, v[1].y, v[1].z) - a, ay = V(v[5].x, v[5].y, v[5].z) - a; const MidLine m = midLine(data, pic, false); const vec3 t = a + ax * m.x0 + ay * m.y0 - G.pos, b = a + ax * m.x1 + ay * m.y1 - G.pos, c = (t + b) * 0.5f; const float x = dot(c, G.cR) * 100, q = atan2f(dot(t - b, G.cR), dot(t - b, G.cU)) * D; const vec3 F = G.body.F; const float line = atan2f(dot(F, G.cR), dot(F, G.cU)) * D, off = q - line;
            const int row = (pic - SPR_SPIN * SPR_N) / SPR_SPIN_STEPS, step = (pic - SPR_SPIN * SPR_N) % SPR_SPIN_STEPS; if (n < 34) LOG("    %.2f s row %d step %2d: middle %+5.1f cm to the right, leans %+5.1f deg, his axis %+5.1f, off it %+5.1f, camera at %.0f deg to it", G.jumpT, row, step, x, q, line, off, acosf(clampf(dot(norm(G.camPos - G.pos), F), -1, 1)) * D);
            n++; mid1 += x; mid2 += x * x; ang += off; ang2 += off * off; wl = tmin(wl, x); wr = tmax(wr, x); tl = tmin(tl, off); tr = tmax(tr, off); if (pic == wasPic) slide = tmax(slide, fabsf(x - wasM)); else seen++; wasPic = pic; wasM = x;
            if (pics && z == 0 && dir > 0 && i >= 90 && i < 90 + 6 * 8 && (i - 90) % 6 == 0) { snprintf(nm, sizeof nm, "ax%c_twist", 'a' + k++); shot(R, G, fd, nm); } }
        if (n) LOG("  zone %d, twist to the %s: %d frames, %d pictures. His middle swings %.1f cm (%.1f to %.1f) around where he turns, slides up to %.1f in one frame without a new picture. He leans off his axis by %.1f deg (%.1f to %.1f)", z + 1, dir < 0 ? "left" : "right", n, seen, sqrtf(tmax(mid2 / n - mid1 / n * mid1 / n, 0.0f)), wl, wr, slide, sqrtf(tmax(ang2 / n - ang / n * ang / n, 0.0f)), tl, tr); } }
    G.buildLevel(0); G.lv = 0; }
