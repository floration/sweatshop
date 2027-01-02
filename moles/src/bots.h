#pragma once
// The bots. They press the same buttons as people do: eat toward a spot, walk, pick a weapon, shoot. To get from
// island to island they try out a few directions in their head, each for two seconds, and take the one that gets them
// closest to where they want to be without ending in the lake.
static bool g_still;   // for the self-test: they do nothing
static float tryOut(const Pl& p, float a, float gx, float gy, int steer = 0) {   // how good it is to go that way; smaller is better
    float x = p.m.x, y = p.m.y, vx = p.m.vx, vy = p.m.vy, best = 1e9f, sp = speedOf(p.m), dir = sp > .3f ? atan2f(vy, vx) : a; const float most = eatMax(p); const int STEP = 2;
    bool soil = true; for (int t = 0; t < 150 || (!soil && t < 420); t += STEP) {   // a jump is followed down to where it ends
        soil = g_solid.get(fl(x), fl(y)) || g_solid.get(fl(x) - 9, fl(y)) || g_solid.get(fl(x) + 9, fl(y)) || g_solid.get(fl(x), fl(y) - 9) || g_solid.get(fl(x), fl(y) + 9);
        if (soil) { sp = tclamp(sqrtf(vx * vx + vy * vy) + .03f * STEP, EAT0, 99.f); if (sp > most) sp = lerpf(sp, most, .06f); float turn = tmin(PI, eatTurn(sp) * STEP); dir += tclamp(wrapAngle(a - dir), -turn, turn); vx = cosf(dir) * sp; vy = sinf(dir) * sp; }
        else { if (steer && vx * steer < 2.6f) vx += .09f * STEP * steer; vy = tmin(vy + G_ISLE * STEP, 11.f); dir = atan2f(vy, vx); }
        x += vx * STEP; y += vy * STEP; best = tmin(best, dist(x, y, gx, gy) + t * .6f); if (y > LAKE - 6) return best + 5000 - t * 6.f;
    }
    return best + dist(x, y, gx, gy) * .25f;
}
static int pickWeapon(float d) {   // for somebody that far away
    int r = xrand(g_rng) % 20; if (d < 170) return r < 7 ? W_SHOTGUN : r < 11 ? W_ROCKET : r < 14 ? W_GRENADE : r < 17 ? W_LASER : W_RAIL; return r < 9 ? W_ROCKET : r < 12 ? W_LASER : r < 17 || d > 230 ? W_RAIL : W_GRENADE;
}
static Input think(Pl& p) {
    Input in; Brain& b = p.b; Mole& m = p.m; uint32_t& r = g_rng; in.tx = m.x + cosf(b.a) * 100; in.ty = m.y + sinf(b.a) * 100; if (m.dead || g_still) { b.since = 0; b.seen = 0; b.heart = false; b.item = 0; return in; }
    int me = (int)(&p - g_pl); if ((g_tick + me * 7) % 20 == 0) {   // who is closest
        b.foe = -1; float bd = 760; for (int i = 0; i < PLAYERS; i++) { Pl& q = g_pl[i]; if (i == me || !q.in || q.m.dead) continue; float d = apart(q.m.x, q.m.y, m.x, m.y); if (d < bd) { bd = d; b.foe = i; } }
    }
    Pl* foe = b.foe >= 0 && b.foe < PLAYERS && g_pl[b.foe].in && !g_pl[b.foe].m.dead ? &g_pl[b.foe] : 0; float fx = 0, fy = 0, fd = 1e9f; if (foe) { fx = nearX(foe->m.x, m.x); fy = foe->m.y; fd = dist(fx, fy, m.x, m.y); }
    // where to: to the heart, to something else they can use, near somebody but not straight at them, or anywhere
    auto useful = [&](const Item& q) { return q.on && (q.kind == IT_HEAL ? m.hp < HEALTH : p.boost < BOOST_MAX); };
    if (b.heart && !g_heartOn) { b.heart = false; b.since = 0; } if (b.item && (b.item > (int)g_items.size() || !useful(g_items[b.item - 1]))) { b.item = 0; b.since = 0; }
    if (--b.since <= 0 || (!b.heart && !b.item && apart(b.gx, b.gy, m.x, m.y) < 70)) {
        b.since = 150 + xrand(r) % 200; float hd = apart(g_heart.x, g_heart.y, m.x, m.y); b.heart = g_heartOn && hd < 1500 && xrand(r) % 100 < (m.hp <= 50 ? 75u : m.hp <= HEALTH ? 20u : 8u);
        b.item = 0; if (!b.heart) { float bd = 800; for (size_t i = 0; i < g_items.size(); i++) { const Item& q = g_items[i]; float d = apart(q.x, q.y, m.x, m.y); if (d < bd && useful(q)) { bd = d; b.item = (int)i + 1; } } if (b.item && xrand(r) % 100 >= (m.hp <= 50 && g_items[b.item - 1].kind == IT_HEAL ? 70u : 30u)) b.item = 0; }
        if (b.heart) { b.since = 420; b.gx = nearX(g_heart.x, m.x); b.gy = g_heart.y; } else if (b.item) { b.since = 300; b.gx = nearX(g_items[b.item - 1].x, m.x); b.gy = g_items[b.item - 1].y; }
        else if (foe && xrand(r) % 4) { b.gx = fx + rnd(-200, 200); b.gy = tclamp(fy + rnd(-170, 60), 150.f, LAKE - 150.f); } else if (!g_isle.empty()) { float bd = 1e9f; for (int k = 0; k < 4; k++) { const Isle& e = g_isle[xrand(r) % g_isle.size()]; const Rib& q = e.p[xrand(r) % e.p.size()]; float x = nearX(q.ax, m.x), d = dist(x, q.ay, m.x, m.y); if (d < bd) { bd = d; b.gx = x; b.gy = q.ay; } } }
    }
    b.gx = nearX(b.gx, m.x);
    if ((g_tick + me * 3) % 8 == 0) { float to = atan2f(b.gy - m.y, b.gx - m.x), best = 1e9f; static const float OFF[9] = { 0, .35f, -.35f, .75f, -.75f, 1.25f, -1.25f, 2.0f, -2.0f }; for (float o : OFF) { float a = wrapAngle(to + o), v = tryOut(p, a, b.gx, b.gy) + fabsf(o) * 12 + fabsf(wrapAngle(a - b.a)) * 9; if (v < best) { best = v; b.a = a; } } }
    in.tx = m.x + cosf(b.a) * 100; in.ty = m.y + sinf(b.a) * 100; in.dig = true; in.mx = cosf(b.a) > 0 ? 1 : -1; in.up = m.ground && (g_tick + me * 11) % 40 == 0;
    if (!gripping(m, 1)) {   // in the air: steer left, right or not at all, whatever ends best. If that is the lake each time, toward the closest ground below
        if ((g_tick + me) % 4 == 0) { float best = 1e9f; for (int s = -1; s <= 1; s++) { float v = tryOut(p, b.a, b.gx, b.gy, s) + (s != b.steer) * 10; if (v < best) { best = v; b.steer = s; } } b.sink = best > 2400; }
        in.mx = b.steer; int bx = 0; if (b.sink && m.vy > 0) for (int k = 0; k < 12 && !bx; k++) for (int s = -1; s <= 1; s += 2) { int x = fl(m.x) + s * k * 16; for (int y = fl(m.y); y < LAKE && !bx; y += 8) if (g_solid.get(x, y)) bx = s * (k + 1); if (bx) break; } if (bx) in.mx = bx > 0 ? 1 : -1; }
    if ((g_tick + me) % 120 == 0) { b.still = dist(b.lx, b.ly, m.x, m.y) < 15 ? b.still + 1 : 0; b.lx = m.x; b.ly = m.y; if (b.still) { b.since = 0; b.a = rnd(-PI, 0); } }
    // shooting: only at what would be on its screen, after a moment, and never quite where it should be
    bool see = foe && !foe->safe && fabsf(fx - m.x) < 310 && fabsf(fy - m.y) < 175; b.seen = see ? b.seen + 1 : 0; if (b.fireT) b.fireT--; if (see && b.fireT == 14) b.want = pickWeapon(fd); in.sel = b.want;
    if (see && b.seen > 24 && !b.fireT && p.wep == b.want && !p.draw && !p.cool[p.wep]) {
        int w = p.wep; float v = w == W_GRENADE ? LOB : w == W_ROCKET ? ROCKET_AIR - 1.5f : 1e6f, t = fd / v, x = fx + foe->m.vx * t * .8f, y = fy + foe->m.vy * t * .8f; if (w == W_GRENADE) { x -= m.vx * .5f * t; y -= (m.vy * .5f + G_ISLE * t * .5f) * t; }
        float miss = w == W_RAIL ? .11f : .16f; b.sa = atan2f(y - m.y, x - m.x) + rnd(-miss, miss); in.fire = true; b.fireT = w == W_LASER ? (xrand(r) % 14 ? 0 : 40 + xrand(r) % 50) : w == W_SHOTGUN ? 18 + xrand(r) % 30 : 38 + xrand(r) % 60;   // the laser in bursts of about 14
    }
    return in;
}
