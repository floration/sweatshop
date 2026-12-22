#pragma once
// The ball: shot one of four ways while you walk any way you like. It takes some of your movement with it, flies over
// holes, water and ledges, and bursts on walls, people and enemies or at the end of its range.
// The sword is in game.h (swing, swordHits). A new weapon is a line in WEAPONS (items.h), its attack here or there, and
// a room in devmap.h.

// which way the aiming keys mean: the newest one counts, and letting go of it goes back to one still held
static int aimFrom(const bool held[4]) {
    static bool was[4] = {}; static int cur = -1;
    for (int i = 0; i < 4; i++) { if (held[i] && !was[i]) cur = i; was[i] = held[i]; }
    if (cur >= 0 && !held[cur]) { cur = -1; for (int i = 0; i < 4 && cur < 0; i++) if (held[i]) cur = i; }
    return cur;
}
static float ballZ(const Ball& b) { return b.z * tmin(1.f, (b.life - b.t) / 8.f); }   // it drops at the very end
static int shotWait() { return tmax(1, (int)roundf(P.set.shotWait / P.set.attackSpeed)); }
static void shoot(int d) {
    Player& p = G.p; const Settings& S = P.set; Ball b; p.eye = -p.eye; b.dir = d;
    b.x = (float)(p.x + DX[d] * 4 + (d <= DIR_N ? p.eye * 2 : 0)); b.y = (float)(p.y - 4 + DY[d] * 4 + (d > DIR_N ? p.eye : 0)); b.z = 5 + p.z;
    b.vx = p.mvx * S.shotDrift; b.vy = p.mvy * S.shotDrift; float along = b.vx * DX[d] + b.vy * DY[d], least = -.75f * S.shotSpeed, up = S.shotSpeed + (along < least ? least - along : 0);   // backing away slows it, but it never comes back at you
    b.vx += DX[d] * up; b.vy += DY[d] * up; b.life = tmax(1, (int)roundf(S.shotRange / S.shotSpeed)); G.balls.push_back(b); p.shot = shotWait(); sfx(SFX_SHOOT);
}
// after the player has moved. Aiming turns you to look that way; your feet go on where they were going
static void shootTick() {
    Player& p = G.p; if (p.shot > 0) p.shot--; if (p.look > 0) p.look--;
    if (g_inv.weapon != WP_BALL) { p.wantT = p.look = 0; p.aimWas = -1; return; }
    int d = g_pad.aim; if (d >= 0 && d != p.aimWas) { p.want = d; p.wantT = 10; } p.aimWas = d;   // a tap too early waits a moment for its turn
    if (p.wantT > 0) { p.wantT--; if (d < 0) d = p.want; }
    if (d < 0 || p.swim || p.kb || p.bonk || p.hp <= 0) return;
    p.look = 16; p.lookDir = d; if (!p.moving && !p.dash && !p.charge && !p.air && !p.hop) p.dir = d;
    if (!p.shot) { p.wantT = 0; shoot(d); }
}
// true when the ball bursts here
static bool ballHit(const Ball& b) {
    int x = (int)floorf(b.x), y = (int)floorf(b.y), x0 = x - 2, y0 = y - 2, x1 = x + 2, y1 = y + 2; bool cut = false;
    for (int cy = y0 >> 3; cy <= (y1 - 1) >> 3; cy++) for (int cx = x0 >> 3; cx <= (x1 - 1) >> 3; cx++) cut |= cutBush(cx, cy);
    if (cut) { sfx(SFX_CUT); return true; }
    if (boxHits(G.R, x0, y0, x1, y1, WHO_AIR)) return true;
    for (size_t i = 0; i < G.ents.size(); i++) {
        const Ent& e = G.ents[i]; if (e.dead || e.kind == K_ITEM) continue; const Actor& a = P.actors[e.def]; bool foe = e.kind == K_ENEMY; int m = foe ? 2 : 0;   // a near miss still hits an enemy
        if (x1 <= e.x - a.bw / 2 - m || x0 >= e.x + a.bw / 2 + m || y1 <= e.y - a.bh - m || y0 >= e.y + m) continue;
        if (foe) hurtEnt((int)i, (int)P.set.shotDmg, DX[b.dir], DY[b.dir], true); return true;
    }
    return false;
}
static void ballTick() {
    for (auto& b : G.balls) {
        int n = tmax(1, (int)ceilf(tmax(fabsf(b.vx), fabsf(b.vy)) / 2)); bool hit = false; b.t++;
        for (int i = 0; i < n && !hit; i++) { b.x += b.vx / n; b.y += b.vy / n; hit = ballHit(b); }
        if (hit || b.t >= b.life) { b.dead = true; addFx("BallPop", b.x, b.y - ballZ(b)); }
    }
    G.balls.erase(std::remove_if(G.balls.begin(), G.balls.end(), [](const Ball& b) { return b.dead; }), G.balls.end());
}
static void drawBall(const Ball& b, int ox, int oy) {
    int x = ox + (int)floorf(b.x), y = oy + (int)floorf(b.y); fill(x - 2, y + 2, 4, 1, 0x000000); drawSprite(spr("Ball"), 0, x, y - (int)ballZ(b));
}
