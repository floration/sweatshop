#pragma once
// Eight bosses. e.a = which one, e.b = health left, e.state = move (9 = just hit, 10 = beaten), e.t = frames in this move.
static const char* const BOSS_NAMES[8] = { "Big Blorb", "Sir Syrup", "Miss Mole", "Admiral Bloat", "Tick-Tock Rooster", "Nana Yeti", "DJ Toucan", "Baron Grumbold" };
static void shoot(World& w, int x, int y, int vx, int vy, int grav) { Ent s = mkEnt(E_SHOT, x, y, grav); s.vx = vx; s.vy = vy; s.awake = true; w.e.push_back(s); w.snd(SN_CANNON); }
static void stepBoss(World& w, size_t i) {
    int k = w.e[i].a, hp = w.e[i].b, st = w.e[i].state, t = w.e[i].t, pcx = (w.p.x >> 8) + 6; w.bossHp = tmax(hp, 0); int fury = 3 - tmin(hp, 3), sx = (w.e[i].x >> 8) + 18, sy = (w.e[i].y >> 8) + 10;
    auto E = [&]() -> Ent& { return w.e[i]; };
    auto go = [&](int s) { E().state = (u8)s; E().t = 0; };
    auto fall = [&](int g) { Ent& e = E(); e.vy = tmin(e.vy + g, 1300); bool air = !e.ground; Hit h = moveBox(w, e.x, e.y, e.vx, e.vy, EW[E_BOSS], EH[E_BOSS], e.ground, false, false); e.ground = h.dn; if (h.l) e.dir = 1; if (h.r) e.dir = -1; if (h.dn && air) { w.snd(SN_STAMP); w.part(FX_DUST, sx, (e.y >> 8) + 34); return true; } return false; };
    auto face = [&]() { E().dir = pcx < sx ? -1 : 1; };
    if (st == 10) { E().vx = 0; if (t > 40) { if (t % 8 == 0) w.part(FX_HEART, sx + w.rng.range(-20, 20), sy + w.rng.range(-10, 20)); } fall(50); if (t == 100 && !w.winT) { w.winT = 1; w.snd(SN_GOAL); w.goalScore = 100; } return; }
    if (st == 9) { E().vx = 0; if (hp <= 0) { go(10); return; } fall(60); if (t > 50) { E().state = 0; E().t = -30; } return; }
    int idle = 60 - fury * 14; if (t < 0) { E().vx = 0; if (k != 3 && k != 4 && k != 6) fall(60); return; }
    int kind = k == 7 ? (hp >= 5 ? 0 : hp >= 3 ? 5 : 6) : k;
    switch (kind) {
    case 0: case 1: // hop at the player; the knight's landings throw shockwaves
        if (st == 0) { if (E().ground) { E().vx = 0; if (t > idle) { face(); E().vy = -1100 - w.rng(3) * 180; E().vx = E().dir * (260 + fury * 90); E().ground = false; E().state = 1; } fall(56); } else fall(56); }
        else { int v = E().dir * (260 + fury * 90); E().vx = v; if (fall(56)) { if (kind == 1 || k == 7) { shoot(w, sx - 20, sy + 14, -420, 0, 0); shoot(w, sx + 10, sy + 14, 420, 0, 0); } go(0); } } break;
    case 2: // dive underground, pop up under the player
        if (st == 0) { E().vx = 0; fall(60); if (t == 20) { face(); shoot(w, sx, sy, E().dir * 330, -900, 1); } if (t > idle + 40) go(1); }
        else if (st == 1) { if (t < 24) E().y += 420; if (t % 6 == 0) w.part(FX_DUST, sx, (E().hy >> 8) + 34); int d = pcx - 18 - (E().x >> 8); if (t < 90) E().x += tclamp(d, -2, 2) * 256; if (t > 110 - fury * 14) { E().state = 2; E().vy = -1500; E().y = E().hy + 24 * 256; w.snd(SN_BREAK); w.part(FX_BREAK, sx, (E().hy >> 8) + 30); } }
        else { E().vy += 56; E().y += E().vy; if (E().y >= E().hy) { E().y = E().hy; E().vy = 0; E().ground = true; go(0); } } break;
    case 3: // floats about, puffs up with spikes, then sags and can be bopped
        if (st == 0) { E().x += E().dir * (170 + fury * 60); E().y += (E().hy + 40 * 256 - E().y) / 24 + (int)(sinf(t * .08f) * 200); if ((E().x >> 8) < 40) E().dir = 1; if ((E().x >> 8) > w.g->w * 16 - 80) E().dir = -1; if (t > 150) go(1); }
        else { E().y += (E().hy - 40 * 256 - E().y) / 20; if (t % (30 - fury * 6) == 10) shoot(w, sx - 5, sy + 20, (pcx - sx) * 3, 200, 1); if (t > 110) go(0); } break;
    case 4: // flies a lazy eight and drops eggs
        E().x += E().dir * (300 + fury * 70); if ((E().x >> 8) < 34) E().dir = 1; if ((E().x >> 8) > w.g->w * 16 - 72) E().dir = -1; E().y = E().hy + (int)(sinf(t * .045f) * 42 * 256); if (t % (70 - fury * 14) == 30) shoot(w, sx - 5, sy + 24, 0, 100, 1); break;
    case 5: // pillow lobs, then a charge
        if (st == 0) { E().vx = 0; fall(60); if (t % 26 == 12) { face(); shoot(w, sx, sy - 6, E().dir * (200 + w.rng(4) * 90), -1050, 1); } if (t > 90) { face(); go(1); } }
        else { E().vx = E().dir * (560 + fury * 90); int d = E().dir; fall(60); if (E().dir != d) { w.snd(SN_STAMP); go(0); } else if (t > 160) go(0); } break;
    case 6: // moves on the beat
        { int b = w.frame % w.beat; if (b == 0) { E().vx = 0; face(); E().hx = tclamp(sx + E().dir * 70, 40, w.g->w * 16 - 60); if (w.beatA()) { shoot(w, sx, sy, E().dir * 400, -200, 0); if (fury) shoot(w, sx, sy, E().dir * 330, -520, 1); } } E().x += (E().hx - 18 - (E().x >> 8)) * 16; E().y = E().hy + (w.beatA() ? -30 : 30) * 256 * tmin(b, 20) / 20; } break;
    }
}
static void touchBoss(World& w, size_t i, u8 btn, bool above) {
    Ent& e = w.e[i]; if (e.state >= 9) return; bool puffed = (e.a == 3 && e.state == 1); bool under = e.a == 2 && e.state == 1; if (under) return;
    if (above && !puffed) { w.p.y = e.y - plH(w.p) * 256; w.p.vy = btn & B_JUMP ? -1300 : -1000; w.p.vx = w.p.x < e.x + 10 * 256 ? -500 : 500; w.p.ground = false; w.p.twirl = false; e.b--; e.state = 9; e.t = 0; w.p.inv = tmax(w.p.inv, 30); w.snd(SN_BOSSHIT); w.part(FX_STARS, (e.x >> 8) + 18, e.y >> 8); }
    else if (above) { w.p.vy = -1000; if (!w.p.twirl) { w.p.ground = false; hurt(w); } }
    else hurt(w);
}
