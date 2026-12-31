#pragma once
// The archipelago mode: a movement test for the centipede. There is nobody else, nothing costs anything and only the lake kills.
//   Eating     as long as Space is held and there is soil in reach. The more soil goes through its mouth, the faster it gets,
//              and the faster it is, the wider it turns.
//   In the air it keeps all of its speed; Space pressed there shoots the web, letting go of Space lets go of it. Whoever
//              swings into soil goes on eating at the speed of the swing.
static const float EAT0 = 1.1f, EATMAX = 6.6f;   // pixels a tick: the speed of digging in the other modes, and six times that
static const float GAIN = (EATMAX - EAT0) / 10400;   // speed for every pixel of soil eaten: full after about 600 pixels of fresh tunnel
static const float G_ISLE = .14f, ROPE_ISLE = 340, ROCKET_AIR = 14, ROCKET_SOIL = 10; static const int RELOAD = 18;
static int g_idle, g_ropeT, g_eaten; static float g_top, g_wasX, g_wasY;   // the last two: where it was a tick ago. ticks without a bite; ticks on the web; soil eaten; fastest so far
static float speedOf(const Mole& m) { return sqrtf(m.vx * m.vx + m.vy * m.vy); }

static void splash(float x, float power) {
    sfx(S_SPLASH, tclamp(power / 6, .4f, 1.f), tclamp(1.5f - power * .06f, .7f, 1.5f)); int n = (int)(14 + power * 9);
    for (int i = 0; i < n; i++) g_bits.push_back({ x + rnd(-7, 7), LAKE - 2.f, rnd(-1.f, 1.f) * (.5f + power * .16f), -rnd(.6f, 1.6f + power * .5f), 40 + (int)rnd(0, 50), SKY_PAL[i % 7 == 0 ? 9 : 5 + i % 4], i % 4 ? 1 : 2 });
}
static bool gripping(const Mole& m, float s) { return g_solid.countBox(fl(m.x) - 10, fl(m.y) - 10, 21, s < -.3f ? 14 : 21) > 0; }
static void eatTick(Mole& m) {
    float sp = speedOf(m), a = sp > .3f ? atan2f(m.vy, m.vx) : g_aim; if (dist(g_mx, g_my, m.x, m.y) > 8) { float turn = sp < 1.6f ? PI : tmin(PI, .62f / sp); a += tclamp(wrapAngle(g_aim - a), -turn, turn); }
    if (sp < EAT0) sp = EAT0; float c = cosf(a), s = sinf(a), ox = m.x, oy = m.y; if ((g_tick & 1) == 0) debris(m.x + c * (sp + 5), m.y + s * (sp + 5), 9, 2 + (int)sp, 1.2f + sp * .3f);
    int n = carveCapsule(m.x + c * 2, m.y + s * 2, m.x + c * (sp + 5), m.y + s * (sp + 5), 8.7f); g_eaten += n;
    if (n) { g_idle = 0; sp = sp < EATMAX ? tmin(EATMAX, sp + n * GAIN) : lerpf(sp, EATMAX, .03f); if (g_tick % tmax(3, 8 - (int)sp) == 0) sfx(S_DIG, .7f + sp * .04f, .85f + sp * .1f); }
    else if (++g_idle > 10 && sp > 1.45f) sp = tmax(1.45f, sp * .985f);   // nothing left to eat here: it slowly loses its momentum
    moveMole(m, c * sp, s * sp); float got = dist(ox, oy, m.x, m.y);
    if (got < sp * .4f) {   // rock
        if (sp > 3) { sparks(m.x + c * 9, m.y + s * 9, 10, YELLOW); sfx(S_BOUNCE, .7f, 1.3f); g_shake = tmax(g_shake, 3.f); } sp = tmax(EAT0, sp * .55f);
        for (int k = 1; k <= 16; k++) { int side = 0; for (int q = -1; q <= 1; q += 2) if (!side && !bodyHit(fl(m.x - s * k * q + c * 2), fl(m.y + c * k * q + s * 2), g_hard)) side = q; if (!side) continue; carveCapsule(m.x, m.y, m.x - s * side * 3, m.y + c * side * 3, 8.7f); moveMole(m, -s * side * 2, c * side * 2); break; }
    }
    m.vx = c * sp; m.vy = s * sp; m.dig = tmax(m.dig, 0.f) + .07f + sp * .02f; m.face = c >= 0 ? 1 : -1; m.ground = false; m.ang = 0; g_top = tmax(g_top, sp);
}
static void flyTick(Mole& m, const Input& in) {   // in the air, or on foot
    m.ground = bodyHit(fl(m.x), fl(m.y) + 1); m.ang = 0;
    if (m.ground && m.vy >= 0) {
        m.vy = 0; if (in.up) { m.vy = -3.4f; if (in.mx && fabsf(m.vx) < 1.7f) m.vx = in.mx * 1.7f; m.ground = false; sfx(S_JUMP); }
        else {
            float v = m.vx * .94f; if (fabsf(v) < 1.3f) { m.vx = 0; if (in.mx) walkMole(m, in.mx); return; }   // it slides until it is slow enough to walk
            float x = m.x; m.walk += fabsf(v) - 1.25f; walkMole(m, v > 0 ? 1 : -1); m.vx = fabsf(m.x - x) < .5f && fabsf(v) >= 2 ? 0 : v; return;
        }
    }
    m.vy = tmin(m.vy + G_ISLE, 11.f); if (in.mx && m.vx * in.mx < 2.6f) { m.vx += in.mx * .09f; }
    if (fabsf(m.vx) > .4f) m.face = m.vx > 0 ? 1 : -1;
    float sx = m.vx, sy = m.vy; int hit = moveMole(m, m.vx, m.vy); if (hit & 1) m.vx = -sx * .4f;
    if (hit & 2) { if (fabsf(sy) > 1.5f) sfx(S_LAND, tmin(1.f, fabsf(sy) / 6)); m.vy = 0; }
}
static void drown(Mole& m) { splash(m.x, speedOf(m)); m.dead = true; g_deadT = 0; g_rope.on = false; m.vx *= .25f; m.vy = tmin(m.vy * .25f, 1.6f); m.dig = -1; say("Drowned"); }
static void isleHome() { respawn(); g_idle = 99; layBody(g_body, g_me.x, g_me.y, 1); }
static void fxTick() {
    size_t n = 0; for (auto& b : g_bits) { b.x += b.vx; b.y += b.vy; if (b.vx || b.vy) b.vy += 0.09f; if (--b.life > 0 && !(b.vy > 0 && b.life < 60 && g_solid.get(fl(b.x), fl(b.y))) && !(g_isles && b.vy > 0 && b.y > LAKE)) g_bits[n++] = b; } g_bits.resize(n);
    n = 0; for (auto& b : g_booms) if (++b.t < 26) g_booms[n++] = b; g_booms.resize(n);
    n = 0; for (auto& p : g_pops) if (++p.t < 70) { p.y -= p.t < 40 ? 0.4f : 0.1f; g_pops[n++] = p; } g_pops.resize(n);
}
static bool flyRocket(Proj& p) {   // straight through soil, in a faint arc through the air; true when it goes off
    p.age++; if ((p.fuse -= p.drilling ? 3 : 1) <= 0) return true; float l = tmax(.01f, dist(0, 0, p.vx, p.vy)), c = p.vx / l, s = p.vy / l; bool in = g_solid.get(fl(p.x + c * 9), fl(p.y + s * 9)); if (p.drilling && !in) in = g_solid.countBox(fl(p.x + c * 8) - 10, fl(p.y + s * 8) - 10, 21, 21) > 90;   // its own hole reaches a little ahead of it
    p.drilling = in; float sp = in ? ROCKET_SOIL : ROCKET_AIR; for (int i = 0; i < (int)sp; i++) { p.x += c; p.y += s; if (g_hard.get(fl(p.x + c * 5), fl(p.y + s * 5))) return true; if (p.y >= LAKE) { splash(p.x, 8); p.y = LAKE; return true; } }
    if (carveCapsule(p.x - c * sp, p.y - s * sp, p.x + c * 2, p.y + s * 2, 5.5f)) { debris(p.x + c * 4, p.y + s * 4, 6, 5, 1.6f); if (g_tick % 4 == 0) sfx(S_DRILL, .8f); }
    p.vx = c * sp; p.vy = s * sp + (in ? 0 : G_SHOT * .5f); for (int i = 0; i < 3; i++) g_bits.push_back({ p.x - c * sp * i / 3, p.y - s * sp * i / 3, rnd(-.3f, .3f), rnd(-.4f, .1f), 8 + (int)rnd(0, 12), SKY_PAL[6 + xrand(g_rng) % 3], 1 + (i == 0) });
    return p.x < -300 || p.x > WW + 300;
}
static void tickIsles(Input in) {
    g_tick++; Mole& m = g_me; for (float& k : g_kick) k = k < .05f ? 0 : k * .82f; if (g_msgT) g_msgT--; if (g_cool[W_DRILL]) g_cool[W_DRILL]--;
    g_mx = in.tx; g_my = in.ty; g_aim = atan2f(in.ty - m.y, in.tx - m.x);
    if (m.dead) { m.vx *= .97f; m.vy += (.42f - m.vy) * .05f; m.x = tclamp(m.x + m.vx, 12.f, WW - 12.f); m.y += m.vy; if (g_tick % 9 == 0) g_bits.push_back({ m.x + rnd(-5, 5), LAKE - 1.f, 0, -.25f, 9, SKY_PAL[7], 1 }); if (++g_deadT > 100) isleHome(); }
    else {
        if (g_rope.on && (!in.dig || (in.up && g_rope.x.size() == 1 && g_rope.len < 13))) g_rope.on = false;   // let go, or climbed all the way up: there it bites
        // pulled against soil and going nowhere, around a corner for example: it bites there as well
        static int stall; stall = g_rope.on && in.up && dist(m.x, m.y, g_wasX, g_wasY) < .5f && gripping(m, 1) ? stall + 1 : 0; g_wasX = m.x; g_wasY = m.y; if (stall > 8) { g_rope.on = false; stall = 0; }
        // climbing is real speed too, so letting go at the right moment throws it
        if (g_rope.on && in.up && g_rope.len > 12) { float ux = g_rope.x.back() - m.x, uy = g_rope.y.back() - m.y, l = tmax(1.f, dist(0, 0, ux, uy)), v = (m.vx * ux + m.vy * uy) / l; if (v < 1.9f) { m.vx += ux / l * (1.9f - v); m.vy += uy / l * (1.9f - v); } }
        // the web pulls it into soil: it bites, at the speed of the swing. Rock it bounces off
        if (g_rope.on && ++g_ropeT > 6 && speedOf(m) > .5f) { int nx = fl(m.x + m.vx * 1.5f), ny = fl(m.y + m.vy * 1.5f); if (bodyHit(nx, ny) && !bodyHit(nx, ny, g_hard)) { g_rope.on = false; eatTick(m); goto moved; } }
        if (g_rope.on) { m.dig = -1; ropeTick(m, in); }
        else if (in.dig && (gripping(m, speedOf(m) > 2 ? m.vy / speedOf(m) : sinf(g_aim)) || bodyHit(fl(m.x + m.vx), fl(m.y + m.vy)))) eatTick(m);
        else { m.dig = -1; g_idle = 99; if (in.jump) { ropeShoot(m); g_ropeT = 0; } if (g_rope.on) ropeTick(m, in); else flyTick(m, in); }
    moved:
        if (in.fire && !g_cool[W_DRILL]) { float x = m.x, y = m.y, a = fireEye(x, y); Proj q = {}; q.kind = W_DRILL; q.x = x; q.y = y; q.vx = cosf(a) * ROCKET_AIR; q.vy = sinf(a) * ROCKET_AIR; q.fuse = 100; g_proj.push_back(q); g_cool[W_DRILL] = RELOAD; sfx(S_SHOOT, 1, .8f); }
        if (m.y > LAKE + 3) drown(m);
    }
    crawl(g_body, m.x, m.y, m.face); tickProjs(); fxTick(); g_shake *= .88f;
    // the camera looks ahead, but never above the top of the map or below its bottom
    float tx = m.x + (in.tx - g_camX - W / 2) * .35f + m.vx * 14, ty = m.y - 6 + (in.ty - g_camY - H / 2) * .35f + m.vy * 11;
    g_camX = tclamp(g_camX + (tx - W / 2 - g_camX) * .1f, 0.f, (float)WW - W); g_camY = tclamp(g_camY + (ty - H / 2 - g_camY) * .1f, 0.f, (float)WH - H);
}
static void newIsles(uint32_t seed) {
    genMap(seed); g_rng = seed * 48271u | 1; G_MOLE = G_ISLE; ROPE_MAX = ROPE_ISLE; g_en.clear(); g_proj.clear(); g_acid.clear(); g_bits.clear(); g_booms.clear(); g_pops.clear(); g_grubs.clear(); g_crates.clear(); g_spits.clear(); g_shots.clear(); g_camps.clear(); g_huts.clear(); memset(g_live, 0, sizeof g_live);
    int x = WW / 2, y = 100; while (y < LAKE && !bodyHit(x, y + 1)) y++; g_homeX = (float)x; g_homeY = (float)y; memset(g_cool, 0, sizeof g_cool); g_dirt = 0; g_wep = W_DRILL; g_msgT = g_eaten = 0; g_top = 0; g_shake = 0; g_aim = 0; g_spent = g_charging = false; isleHome();
    g_camX = tclamp(g_me.x - W / 2, 0.f, (float)WW - W); g_camY = tclamp(g_me.y - H / 2, 0.f, (float)WH - H); say("Hold Space to eat. Space in the air: web");
}

// ---- drawing ----
static u32 g_skyKeep[H * W];   // the sky alone, for the water to look at
static void isleSky(int sx, int sy, float time) {   // the same sky, moved more slowly, so that it fills the picture from the top of the map to the lake
    drawSkyB((int)(sx * .62f), (int)lerpf(-200, 56, tclamp(sy / (float)(WH - H), 0.f, 1.f)), time); memcpy(g_skyKeep, FB, sizeof FB);
}
// The lake is a dark mirror: every pixel looks up what is above the shore, the further down the higher, pushed around by
// slow swell and by streaks of noise that drift. Bright sky throws glints, the moon breaks into pieces, islands are black.
static void drawLake(int sx, int sy, float time) {
    int s0 = LAKE - sy; if (s0 >= H || s0 <= 0) return; static u8 level[256 * 3], pic[H][W]; static bool made = false; auto sum = [](u32 c) { return (c & 255) + (c >> 8 & 255) + (c >> 16 & 255); };
    if (!made) { made = true; for (int i = 0; i < 10; i++) level[sum(SKY_PAL[i])] = (u8)i; }
    for (int i = 0; i < s0 * W; i++) pic[0][i] = FB[i] == g_skyKeep[i] ? level[sum(FB[i])] : 20;
    int t1 = (int)(time * 9), t2 = (int)(time * 15), t3 = (int)(time * 5);
    for (int d = 0; d + s0 < H; d++) {
        u32* out = &FB[(d + s0) * W]; const u32* keep = &g_skyKeep[(d + s0) * W]; float swell = sinf(d * .50f - time * 2.1f) * (.7f + d * .035f) + sinf(d * .17f + time * 1.2f) * (1 + d * .03f), up = s0 - 1 - d * 1.65f, dim = 1.5f + d * .011f; int show = 34 - d;
        const u8 *a = g_cloud[(d * 6 - t1) & DM], *b = g_cloud[(d * 10 + t2) & DM], *e = g_cloud[(d * 3 + t3 + 400) & DM];
        for (int x = 0; x < W; x++) {
            int wx = x + sx, n = a[(wx + t3) >> 1 & DM] - 128, g = b[(wx - t2 + 4096) & DM]; if (out[x] != keep[x] && bayer8(x, d) < show * 2) continue;   // whoever is sinking
            int px = tclamp((int)(x + swell * 2 + n * (.02f + d * .0009f)), 0, W - 1), py = tclamp((int)(up + n * (.02f + d * .0012f)), 0, s0 - 1), v = pic[py][px]; float k;
            if (v == 20) k = g > 196 ? 1.6f : .3f; else if (v == 9) k = g > 104 ? 9 : 5; else { k = v - dim; if (g > 214 - v * 9) k += 1.8f; if (e[wx >> 1 & DM] < 92) k -= 1.1f; }
            if (d == 0) k = tmax(k, g > 120 ? 6.f : 4.f); else if (d == 1) k -= 1;
            out[x] = SKY_PAL[k >= 9 ? 9 : tclamp((int)floorf(k + (bayer8(wx, d) / 64.f) * .9f), 0, 8)];
        }
    }
}
static void isleHud() {
    Mole& m = g_me; float x = speedOf(m) / EAT0; const int BW = 152; barBox(8, 8, BW, 13); int w = tclamp((int)(x / 6 * (BW - 2)), 0, BW - 2); static const u32 HOT[4] = { SKY_PAL[6], SKY_PAL[7], SKY_PAL[8], PURE }; rectFill(9, 9, w, 11, HOT[tclamp((int)(x / 6 * 3.99f), 0, 3)]);
    for (int i = 1; i < 6; i++) rectFill(8 + i * (BW - 1) / 6, 9, 1, 11, TK(0)); text(BW + 15, 10, fmt("x%.1f", x).c_str(), TK(7));
    if (g_msgT) textC(W / 2, 46, g_msg, g_msgT > 140 && (g_msgT & 2) ? TK(7) : TK(6));
    const int S = 32, mw = WW / S, mh = WH / S, mx0 = W - mw - 8, my0 = H - mh - 8; barBox(mx0 - 2, my0 - 2, mw + 4, mh + 4);
    for (int j = 0; j < mh; j++) for (int i = 0; i < mw; i++) { int n = 0; for (int q = 4; q < S; q += 8) n += popc(g_solid.get64(i * S, j * S + q) & 0xFFFFFFFFu); FB[(my0 + j) * W + mx0 + i] = j * S + 16 > LAKE ? SKY_PAL[5] : n > 80 ? TK(5) : n > 30 ? TK(4) : TK(1); }
    { int u = mx0 + tclamp(fl(m.x) / S, 1, mw - 2), v = my0 + tclamp(fl(m.y) / S, 1, mh - 2); rectFill(u - 1, v - 1, 3, 3, TK(0)); pset(u, v, g_tick / 10 & 1 ? PURE : SKY_PAL[8]); }
    if (m.dead) return; int up = g_scrY - fl(m.y);
    if (up > 14) { int u = tclamp(fl(m.x) - g_scrX, 14, W - 15), v = u < 205 ? 25 : 4; for (int j = 0; j < 6; j++) rectFill(u - j, v + j, 2 * j + 1, 1, j == 5 ? TK(0) : PURE); textC(u, v + 9, fmt("%d", up).c_str(), TK(7)); }   // above the picture
    else if (!g_rope.on && !gripping(m, sinf(g_aim))) { float c = cosf(g_aim), s = sinf(g_aim), t = rayGround(m.x + c * 7, m.y + s * 7, c, s, ROPE_MAX); if (t > 0) { float u = m.x - g_scrX + c * (t + 7), v = m.y - g_scrY + s * (t + 7); ring(u, v, 5, 1.6f, TK(0)); ring(u, v, 4, 1.2f, PURE); } }   // where the web would catch
}
