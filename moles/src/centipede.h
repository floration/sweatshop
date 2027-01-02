#pragma once
// The players: centipedes made of dead people. A skull in profile without a jaw, two fangs where the
// jaw was, a bare spine with raw flesh under it, and ribs for legs. What collides is the 13x13 body (terrain.h) at its neck;
// the rest is a chain of segments that is dragged along behind, holds on to any ground in reach and hangs down where there is none.
static const int SEGS = 18; static const float SEG = 4.6f;
struct Seg { float x, y, vx, vy, nx, ny; int side; };   // n: away from the ground; side: which side of the chain its back is on
struct Crawler { Seg s[SEGS]; float walk, gait; };      // s[0] is the neck; gait: 0 standing, 1 on the move

static bool segHit(float x, float y) { return boxHit((int)floorf(x), (int)floorf(y), 4, 4); }
static void slideSeg(Seg& q, float dx, float dy) {   // pixel by pixel; around small steps, in whichever direction it is stopped
    int n = (int)ceilf(tmax(fabsf(dx), fabsf(dy))); if (n < 1) return; if (n > 40) n = 40; dx /= n; dy /= n;
    for (int i = 0; i < n; i++) {
        bool in = segHit(q.x, q.y); if (in || !segHit(q.x + dx, q.y + dy)) { q.x += dx; q.y += dy; continue; }
        if (dx && !segHit(q.x + dx, q.y)) { q.x += dx; continue; } if (dy && !segHit(q.x, q.y + dy)) { q.y += dy; continue; }
        bool flat = fabsf(dx) > fabsf(dy); for (int k = 1; k <= 4; k++) { float a = flat ? 0.f : (float)k, b = flat ? (float)k : 0.f; if (!segHit(q.x + dx - a, q.y + dy - b)) { q.x += dx - a; q.y += dy - b; break; } if (!segHit(q.x + dx + a, q.y + dy + b)) { q.x += dx + a; q.y += dy + b; break; } }
    }
}
static void layBody(Crawler& b, float x, float y, int face) {   // stretched out along the ground behind it
    b.gait = 0; for (int i = 0; i < SEGS; i++) {
        Seg& q = b.s[i]; q = { x, y, 0, 0, 0, -1, face }; if (!i) continue; const Seg& p = b.s[i - 1]; q.x = p.x - face * SEG; q.y = p.y;
        int k = 0; if (segHit(q.x, q.y)) { while (k < 6 && segHit(q.x, q.y)) { q.y--; k++; } if (segHit(q.x, q.y)) { q.x = p.x; q.y = p.y; } } else while (k < 6 && !segHit(q.x, q.y + 1)) { q.y++; k++; }
    }
}
static void crawl(Crawler& b, float x, float y, int face) {
    float mx = x - b.s[0].x, my = y - b.s[0].y, moved = sqrtf(mx * mx + my * my); if (moved > 30) { layBody(b, x, y, face); return; }
    const float top = 11; b.s[0].x = x; b.s[0].y = y; b.walk += tmin(moved, 1.1f) + tmax(0.f, moved - 1.1f) * .2f; b.gait += ((moved > .2f) - b.gait) * .2f;
    for (int i = 1; i < SEGS; i++) {
        Seg& q = b.s[i]; const Seg& p = b.s[i - 1]; int ix = (int)floorf(q.x), iy = (int)floorf(q.y); bool hold = g_solid.countBox(ix - 7, iy - 7, 15, 15) > 0; float ox = q.x, oy = q.y;
        if (hold) q.vx = q.vy = 0; else { q.vx *= .98f; q.vy = tmin(q.vy * .99f + .18f, top); slideSeg(q, q.vx, q.vy); }
        float dx = p.x - q.x, dy = p.y - q.y, d = sqrtf(dx * dx + dy * dy); if (d > SEG) slideSeg(q, dx * (d - SEG) / d, dy * (d - SEG) / d);
        dx = p.x - q.x; dy = p.y - q.y; d = sqrtf(dx * dx + dy * dy); if (d > SEG * 1.7f) { float k = (d - SEG * 1.7f) / d; q.x += dx * k; q.y += dy * k; }   // caught on a corner: pulled through
        if (!hold) { q.vx = tclamp(q.x - ox, -top, top); q.vy = tclamp(q.y - oy, -top, top); }
        // its belly turns to where the most ground is
        ix = (int)floorf(q.x); iy = (int)floorf(q.y); float nx = (float)(g_solid.countBox(ix - 11, iy - 9, 11, 19) - g_solid.countBox(ix + 1, iy - 9, 11, 19)), ny = (float)(g_solid.countBox(ix - 11, iy - 9, 23, 9) - g_solid.countBox(ix - 11, iy + 1, 23, 9)), l = sqrtf(nx * nx + ny * ny);
        if (l > 45) { q.nx += (nx / l - q.nx) * .15f; q.ny += (ny / l - q.ny) * .15f; }
        const Seg& t = b.s[tmin(i + 1, SEGS - 1)]; float tx = p.x - t.x, ty = p.y - t.y, tl = tmax(.5f, sqrtf(tx * tx + ty * ty)), dot = (ty * q.nx - tx * q.ny) / tl; if (dot > .35f) q.side = 1; else if (dot < -.35f) q.side = -1;
    }
}

// ---- the head. It faces right, and turns to wherever the mouse is ----
static u32 skullColor(char ch) { return ch == 'W' ? g_hue[0] : ch == 'B' ? g_hue[1] : ch == 'D' ? g_hue[2] : ch == 'd' ? g_hue[7] : g_hue[3]; }
static const int CHW = 20, CHH = 15;
static const char* const PROFILE_ART[CHH] = {
    "......kkkkkkkk......",
    "...kkkBWWWWWWWkk....",
    "..kDBBWWWWWWWWWWk...",
    ".kDDBBBWWDWWWWWWBk..",
    ".kDBBBWWDWWWBBBBBk..",
    "kDDBBBBWWWBkkkkkWk..",
    "kDDBBBBBWBkkkkkkWBk.",
    "kDDDBBDDBBkkkkkkBWk.",
    ".kDDDDkkDBBkkkkBkkBk",
    ".kkDDkddkDBBWWBkkkBk",
    "..kkkddddkDBBWWBkBWk",
    "....kkdddkkDBWWWWWBk",
    "......kkkddkWDWDWDWk",
    ".........kkkBkBkBkBk",
    "............k.k.k.k.",
};
struct HeadPose { float x, y, c, s; int up; void at(float u, float v, float& ox, float& oy) const { v *= up; ox = x + u * c - v * s; oy = y + u * s + v * c; } };
static HeadPose headPose(float x, float y, float aim) { HeadPose h; h.c = cosf(aim); h.s = sinf(aim); h.up = h.c >= 0 ? 1 : -1; h.x = x + h.c * 2; h.y = y - 3.5f + h.s * 2; return h; }
static void mouthAt(float x, float y, float aim, float& ox, float& oy) { headPose(x, y, aim).at(10, 6, ox, oy); }   // everything it shoots leaves from between the fangs
// Every shot is spat out. The head tips back, the fangs fly open, and each weapon does it in its own way:
//   shotgun   a short bark, and a fan of sparks          grenade   the whole head is thrown up, as if it was sick
//   rocket    wide open, held, and snapped shut; smoke   railgun   the fangs stretch out into prongs, with lightning between them
struct Spit { float t, gape, back, toss, reach; };   // t: ticks since the shot
static Spit spitOf(float kick, int spit) {
    const float t = kick > .045f ? logf(kick) / logf(.82f) : 99; float gape = 0, back = 0, toss = 0, reach = 0; if (t < 20) switch (spit) {
        case W_SHOTGUN: gape = expf(-t * .2f); back = 2.5f * expf(-t * .35f); break;
        case W_ROCKET: gape = 1.3f * sat(1 - (t - 6) / 3); back = 4.5f * expf(-t * .25f); break;
        case W_GRENADE: gape = .9f * sat(1 - (t - 4) / 7); toss = .75f * sinf(PI * sat((t + 2) / 16)); break;
        case W_LASER: gape = .55f * sat(1 - (t - 4) / 5); back = .8f * expf(-t * .8f); break;   // held half open, it hardly moves
        default: gape = 1.1f * sat(1 - (t - 9) / 5); reach = 6 * sat(1 - (t - 8) / 6); back = 3 * expf(-t * .2f); break; }
    return { t, gape, back, toss, reach };
}
static void spitFx(const HeadPose& m, const HeadPose& h, float kick, int spit, const Spit& q, float time) {   // what comes out with the shot. m: the head as it aims, h: as it is thrown about
    const u32* S = g_hue; const float t = q.t, gape = q.gape, reach = q.reach; if (t >= 20) return; auto L = [&](float a0, float b0, float a1, float b1, float th, u32 c) { float px, py, qx, qy; h.at(a0, b0, px, py); h.at(a1, b1, qx, qy); lineThick(px, py, qx, qy, th, c); };
    float mx, my; m.at(11, 6, mx, my); auto M = [&](float a0, float b0, float a1, float b1, float th, u32 c) { float px, py, qx, qy; m.at(a0, b0, px, py); m.at(a1, b1, qx, qy); lineThick(px, py, qx, qy, th, c); };
    const float r = 1.2f + 3.6f * kick; if (kick > .2f && spit != W_GRENADE) { circleFill(mx, my, r, S[11]); circleFill(mx, my, r * .55f, S[0]); }
    switch (spit) {
    case W_SHOTGUN: if (t < 5) for (int i = -2; i <= 2; i++) { float a = i * .2f, c = cosf(a), s = sinf(a), l = 17 - t * 2.5f, d = 2 + t * 2; M(11 + c * d, 6 + s * d, 11 + c * (d + l), 6 + s * (d + l), t < 2 ? 1.8f : 1.1f, i & 1 ? S[11] : S[0]); } break;
    case W_ROCKET: if (t < 9) { ring(mx, my, 4 + t * 1.5f, t < 4 ? 2.f : 1.2f, S[10], .95f - t * .1f); if (kick > .45f) M(11, 6, 15 + 9 * kick, 6, 2, S[0]); } for (int k = -1; k <= 1; k += 2) if (float q = 3.4f - t * .25f; q > .6f) { float px, py; m.at(9 - t * .5f, 6 + k * (4 + t * 1.1f), px, py); circleFill(px, py, q, S[7]); circleFill(px, py, q * .5f, S[8]); } break;
    case W_GRENADE: for (int i = 0; i < 7; i++) { float u = t - i * .7f; if (u < 0 || u > 11) continue; float px, py; m.at(11 + u * (1.1f + i * .16f), 4 - i * .7f, px, py); py += u * u * .09f - u * .5f; circleFill(px, py, 1.9f - u * .12f, S[i & 1 ? 9 : 11]); } break;
    case W_LASER: break;
    default: if (t < 13) for (int k = 0; k < 2; k++) { const int n = (int)(time * 30) * 2 + k; float ax = 11, ay = 3, o = gape * 6.5f, bx = 12 + reach, by = 5 + o * 1.2f, u = ax, v = ay; for (int i = 1; i <= 5; i++) { float q = i / 5.f, j = i < 5 ? ((hash2(n * 9 + i, 77) & 255) / 255.f - .5f) * 7 : 0, e = lerpf(ax, bx, q) + j + 2, g = lerpf(ay, by, q); L(u, v, e, g, k ? 1.f : 1.8f, k ? S[0] : S[11]); u = e; v = g; } }
        if (kick > .45f) M(11, 6, 15 + 9 * kick, 6, 1.6f, S[0]); break; }
}
static void drawHead(float x, float y, float aim, float open, float kick, int spit, bool blink, bool flash, float time) {
    const u32* S = g_hue; const u32 K0 = S[3]; const Spit sp = spitOf(kick, spit); const float gape = sp.gape, back = sp.back, toss = sp.toss, reach = sp.reach;
    const HeadPose m = headPose(x, y, aim); HeadPose h = headPose(x - m.c * back, y - m.s * back, aim - m.up * (gape * .26f + toss)); h.up = m.up;
    auto L = [&](float a0, float b0, float a1, float b1, float th, u32 c) { float px, py, qx, qy; h.at(a0, b0, px, py); h.at(a1, b1, qx, qy); lineThick(px, py, qx, qy, th, c); };
    auto feeler = [&](float u, float v, float a, float ph, u32 c) { float bend = sinf(time * 2.3f + ph) * .035f; for (int i = 0; i < 9; i++) { float nu = u + cosf(a) * 2, nv = v + sinf(a) * 2; L(u, v, nu, nv, i < 3 ? 1.6f : 1.f, i & 1 ? S[8] : c); u = nu; v = nv; a += .10f + bend + i * .008f; } };
    auto fang = [&](float u, float v, u32 a, u32 b, u32 tip) { float o = tmax(open * 3.2f, gape * 6.5f), q = reach; for (int p = 0; p < 2; p++) { L(u, v, u + 5 + q * .2f, v + 3.2f + o, p ? 2.4f : 4.4f, p ? a : K0); L(u + 5 + q * .2f, v + 3.2f + o, u + 10 + q * .7f, v + 2.6f + o * 1.3f, p ? 1.8f : 3.6f, p ? b : K0); L(u + 10 + q * .7f, v + 2.6f + o * 1.3f, u + 13 + q, v - .4f + o * 1.2f, p ? 1.f : 2.6f, p ? tip : K0); } };
    feeler(7, -5, -.95f, 0, S[7]); fang(1.5f, 3.f, S[7], S[7], S[2]);
    int ix = fl0(h.x), iy = fl0(h.y);
    auto at = [&](int i, int j) { float u = i * h.c + j * h.s, v = (-i * h.s + j * h.c) * h.up; int a = (int)floorf(u + 8.5f), b = (int)floorf(v + 7.5f); return a < 0 || a >= CHW || b < 0 || b >= CHH ? '.' : PROFILE_ART[b][a]; };
    auto bone = [&](int i, int j) { char c = at(i, j); return c != '.' && c != 'k'; };
    for (int j = -16; j <= 16; j++) for (int i = -16; i <= 16; i++) {
        char ch = at(i, j); if (ch == '.') { if (!bone(i - 1, j) && !bone(i + 1, j) && !bone(i, j - 1) && !bone(i, j + 1)) continue; ch = 'k'; }
        pset(ix + i, iy + j, flash && ch != 'k' ? (ch == 'W' ? S[11] : S[9]) : skullColor(ch));
    }
    if (!blink) { float ex, ey; h.at(5.5f, -.5f, ex, ey); int a = (int)floorf(ex + .5f), b = (int)floorf(ey + .5f); pset(a + 1, b, S[8]); pset(a - 1, b, S[8]); pset(a, b + 1, S[8]); pset(a, b - 1, S[8]); pset(a, b, S[11]); }
    fang(-.5f, 4.5f, flash ? S[11] : S[9], flash ? S[11] : S[8], S[0]); feeler(4, -6, -1.25f, 1.7f, S[9]); spitFx(m, h, kick, spit, sp, time);
}
// How hot a leg is, 0 to 1. It starts at the tail, and the faster, the further it gets to the head; at x10 all of them glow. heat: see Pl
static float hotLeg(int i, float heat, float time) { float k = sat((heat - 1.6f) / 8), e = sat((i / (SEGS - 1.f) - 1 + k * 1.15f) / .4f); return e > .05f ? sat(e + .07f * sinf(time * 23 + i * 1.3f)) : 0; }

// ---- all of it. sx, sy: the corner of the picture in the world; ground: its feet look for the ground there ----
static void drawCentipede(const Crawler& b, float sx, float sy, bool ground, float aim, float open, float kick, int spit, float heat, bool blink, bool flash, float time) {
    const u32* S = g_hue; const u32 K0 = S[3], RAMP[6] = { S[8], S[9], S[10], S[11], S[11], S[0] }; auto hot = [&](int i, int darker, u32 cold) { float e = hotLeg(i, heat, time); return e <= 0 ? cold : RAMP[tclamp((int)(e * 5.9f) - darker, 0, 5)]; }; struct Leg { float hx, hy, kx, ky, fx, fy; } leg[2][SEGS]; struct Fr { float x, y, tx, ty, nx, ny, r; } fr[SEGS];
    for (int i = 0; i < SEGS; i++) {
        const Seg &q = b.s[i], &p = b.s[tmax(i - 1, 0)], &n = b.s[tmin(i + 1, SEGS - 1)]; float tx = p.x - n.x, ty = p.y - n.y, l = sqrtf(tx * tx + ty * ty); Fr& f = fr[i]; if (l < .5f) { tx = (float)q.side; ty = 0; l = 1; }
        f.tx = tx / l; f.ty = ty / l; f.nx = f.ty * q.side; f.ny = -f.tx * q.side; float u = i / (SEGS - 1.f), bob = sinf(time * 2.6f - i * .75f) * .5f; f.x = q.x - sx + f.nx * bob; f.y = q.y - sy + f.ny * bob; f.r = i < 2 ? 3.2f : 4.2f - 1.9f * u * u * u;
        for (int far_ = 0; far_ < 2; far_++) {
            float w = b.walk * .40f - i * 1.05f + far_ * 2.4f, sway = sinf(w) * (1.f + 2.f * b.gait) - 1.2f, lift = tmax(0.f, cosf(w)) * 2.4f * b.gait, reach = 7.6f - u * 1.5f; Leg& g = leg[far_][i];
            float dx = -f.nx * reach + f.tx * sway, dy = -f.ny * reach + f.ty * sway, dl = sqrtf(dx * dx + dy * dy); if (ground) { float t = rayGround(q.x, q.y, dx / dl, dy / dl, 13); if (t >= 0) { dx *= t / dl; dy *= t / dl; } else { float c = sinf(time * 7 + i * .9f + far_ * 2) * 1.5f; dx += f.tx * c; dy += f.ty * c; } }
            g.hx = f.x - f.nx * 1.4f; g.hy = f.y - f.ny * 1.4f; g.fx = f.x + dx + f.nx * lift; g.fy = f.y + dy + f.ny * lift; g.kx = (g.hx + g.fx) * .5f - f.tx * 2.6f + f.nx * .8f; g.ky = (g.hy + g.fy) * .5f - f.ty * 2.6f + f.ny * .8f;
        }
    }
    for (int i = SEGS - 1; i > 0; i -= 3) { float e = hotLeg(i, heat, time); if (e > .3f) glow(fr[i].x, fr[i].y, 15, S[10], e * .42f); }
    auto legs = [&](int far_) { for (int p = 0; p < 2; p++) for (int i = SEGS - 1; i > 0; i--) { const u32 c = flash && !far_ ? S[11] : hot(i, far_ * 2, far_ ? S[2] : S[1]); const Leg& g = leg[far_][i]; if (!p) { lineThick(g.hx, g.hy, g.kx, g.ky, 2.8f, K0); lineThick(g.kx, g.ky, g.fx, g.fy, 2.6f, K0); continue; } lineThick(g.hx, g.hy, g.kx, g.ky, 1.2f, c); lineThick(g.kx, g.ky, g.fx, g.fy, 1.f, c); pset(fl0(g.fx), fl0(g.fy), far_ ? S[7] : S[10]); } };
    legs(1);
    // the last pair of legs is long and drags behind
    { const Fr& e = fr[SEGS - 1]; for (int p = 0; p < 2; p++) for (int k = 0; k < 2; k++) { float a = k ? 3.4f : -.6f, x1 = e.x - e.tx * 6 + e.nx * a, y1 = e.y - e.ty * 6 + e.ny * a, x2 = x1 - e.tx * 6 - e.nx * (2.f + sinf(time * 2 + k) * .8f), y2 = y1 - e.ty * 6 - e.ny * (2.f + sinf(time * 2 + k) * .8f); lineThick(e.x, e.y, x1, y1, p ? 1.2f : 3.f, p ? hot(SEGS - 1, !k, k ? S[1] : S[2]) : K0); lineThick(x1, y1, x2, y2, p ? 1.f : 2.6f, p ? S[8] : K0); } }
    for (int i = SEGS - 1; i >= 0; i--) {
        const Fr& f = fr[i]; float a = SEG * .72f, r = f.r; int R = (int)r + 5, cx = fl0(f.x), cy = fl0(f.y);
        // the thorn on its back, then the segment: vertebra above, flesh below
        float bx = f.x + f.nx * r * .5f, by = f.y + f.ny * r * .5f, ex = f.x + f.nx * (r + 2.2f) - f.tx * 2.2f, ey = f.y + f.ny * (r + 2.2f) - f.ty * 2.2f; lineThick(bx, by, ex, ey, 3.2f, K0); lineThick(bx, by, ex, ey, 1.2f, flash ? S[11] : hot(i, 1, i & 1 ? S[1] : S[0]));
        for (int j = -R; j <= R; j++) for (int k = -R; k <= R; k++) {
            float dx = cx + k + .5f - f.x, dy = cy + j + .5f - f.y, u = dx * f.tx + dy * f.ty, v = dx * f.nx + dy * f.ny, e = u * u / (a * a) + v * v / (r * r); if (e > 1) { float o = u * u / ((a + 1.1f) * (a + 1.1f)) + v * v / ((r + 1.1f) * (r + 1.1f)); if (o <= 1) pset(cx + k, cy + j, K0); continue; }
            float h = v / r; int hs = hash2(k + i * 31, j + i * 17) & 7; u32 c;
            if (h > .12f) c = h > .62f ? S[1] : h > .30f ? S[0] : S[2]; else c = h > -.10f ? S[4] : h > -.42f ? (hs == 0 ? S[10] : S[9]) : h > -.72f ? (hs < 2 ? S[7] : S[8]) : S[6];
            if (u < -a * .52f) c = h > .12f ? S[2] : S[6];   // where the next one slides under it
            if (flash) c = h > .12f ? S[11] : S[9]; pset(cx + k, cy + j, c);
        }
    }
    legs(0); drawHead(b.s[0].x - sx, b.s[0].y - sy, aim, open, kick, spit, blink, flash, time);
}
