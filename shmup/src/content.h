// content.h - what DEVIL'S GULCH is made of: the varmints, the six stages, the six duels, the talk and the story.
// Included at the bottom of game.h (these are Game's own functions).
#pragma once

// ==================================================================== varmints
// a bandit rides in to 'to', holds there for 'stay' frames shooting 'n'-way fans, then rides off
void Game::bandit(vec2 from, vec2 to, int stay, int n, float spd, Col col, int every, int sprite) {
    spawn(sprite, from, 14.0f + tier() * 6, [=](Game& g, Enemy& e) {
        if (e.t < 50) { float k = smooth(0, 50, (float)e.t); e.p = from + (to - from) * k; }
        else if (e.t < 50 + stay) { if ((e.t - 50) % every == 10) { g.fan(e.p, n, .55f, g.aim(e.p), spd, sprite == SP_SKELETON ? B_RICE : B_SHELL, col); g.sfx(S_ESHOT, .15f, e.p.x, 1, .05f); } }
        else { e.v.y += .06f; e.v.x += (to.x < PF_W * .5f ? -.05f : .05f); e.p += e.v; }
    }, 10, 1, 1);
}
void Game::vulture(vec2 from, float ang, float turn, Col col, int sprite) {
    spawn(sprite, from, 6.0f + tier() * 3, [=](Game& g, Enemy& e) {
        float a = ang + turn * e.t; e.p += dir(a) * 2.6f;
        if (e.t % 50 == 25 && e.p.y < PF_H * .6f) { g.shoot(e.p, g.aim(e.p), 2.6f + g.tier() * .3f, B_ORB, col); g.sfx(S_ESHOT, .12f, e.p.x, 1.3f, .05f); }
    }, 9, 1, 1);
}
void Game::tumble(float y, int side) {
    Enemy& ne = spawn(SP_TUMBLE, V2(side < 0 ? -16.0f : PF_W + 16, y), 20.0f + tier() * 6, [=](Game& g, Enemy& e) {
        e.p.x += side < 0 ? 2.1f : -2.1f; e.p.y = y + fabsf(sinf(e.t * .08f)) * -26; e.a += side < 0 ? .12f : -.12f;
        if (e.t % 70 == 35 && g.tier() > 0) g.fan(e.p, 3, .4f, g.aim(e.p), 2.2f, B_SMALL, ORANGE);
    }, 9, 1.4f, 1);
    ne.type = 1;   // tumbleweeds burst into a ring of slow seeds when shot
}
void Game::cactus(float x) {
    spawn(SP_CACTUS, V2(x, -20), 40.0f + tier() * 10, [=](Game& g, Enemy& e) {
        e.p.y += 1.2f;
        if (e.t % 75 == 40 && e.p.y < PF_H * .7f) { g.ring(e.p, 12 + g.tier() * 4, g.aim(e.p), 1.9f, B_RICE, GREEN); g.sfx(S_ESHOT, .14f, e.p.x, .8f, .05f); }
    }, 11, 1.5f, 2);
}
void Game::ghost(float x, Col col) {
    Enemy& ne = spawn(SP_GHOST, V2(x, -20), 22.0f + tier() * 6, [=](Game& g, Enemy& e) {
        e.p.y += .9f; e.p.x = x + sinf(e.t * .03f) * 40;
        if (e.t % 80 == 50 && e.p.y < PF_H * .6f) { g.ring(e.p, 14, e.t * .1f, 1.6f, B_ORB, col); g.sfx(S_ESHOT, .14f, e.p.x, .7f, .05f); }
    }, 10, 1.4f, 1);
    ne.type = 2;
}
void Game::imp(vec2 from, vec2 to) {
    spawn(SP_IMP, from, 30, [=](Game& g, Enemy& e) {
        if (e.t < 40) e.p = from + (to - from) * smooth(0, 40, (float)e.t);
        else if (e.t < 160) { if (e.t % 5 == 0) for (int k = 0; k < 3; k++) g.shoot(e.p, e.t * .09f + k * TAU / 3, 2.4f, B_STAR, ORANGE); if (e.t % 15 == 0) g.sfx(S_ESHOT, .1f, e.p.x, .9f, .05f); }
        else { e.v.y -= .08f; e.p += e.v; }
    }, 10, 1.4f, 2);
}
// a miner pitches lit dynamite that bursts where it lands
void Game::miner(vec2 from, vec2 to, int stay) {
    spawn(SP_MINER, from, 22.0f + tier() * 6, [=](Game& g, Enemy& e) {
        if (e.t < 50) e.p = from + (to - from) * smooth(0, 50, (float)e.t);
        else if (e.t < 50 + stay) { if ((e.t - 50) % 60 == 20) { g.lob(e.p, g.aim(e.p) + rnd(-.25f, .25f), 3.2f, 45, 8 + g.tier() * 2, 1.6f, RED, ORANGE); g.sfx(S_ESHOT, .15f, e.p.x, .7f, .05f); } }
        else { e.v.y -= .06f; e.p += e.v; }
    }, 10, 1, 1);
}
void Game::bat(float x, Col col) {
    spawn(SP_BAT, V2(x, -16), 5.0f + tier() * 2, [=](Game& g, Enemy& e) {
        e.p.y += 2.2f; e.p.x = x + sinf(e.t * .09f) * 46;
        if (e.t % 45 == 30 && e.p.y < PF_H * .6f) { g.shoot(e.p, g.aim(e.p), 2.8f, B_SMALL, col); g.sfx(S_ESHOT, .1f, e.p.x, 1.6f, .05f); }
    }, 8, 1, 1);
}
// an ore cart rattling across the tunnel, spilling silver
void Game::cart(float y, int d) {
    spawn(SP_CART, V2(d > 0 ? -24.0f : PF_W + 24, y), 40.0f + tier() * 10, [=](Game& g, Enemy& e) {
        e.p.x += d * 2.6f;
        if (e.t % 16 == 8 && e.p.x > 10 && e.p.x < PF_W - 10) { g.fan(e.p, 3, .5f, PI * .5f, 2.2f, B_ORB, SILVER); g.sfx(S_ESHOT, .1f, e.p.x, .9f, .05f); }
    }, 12, 1.2f, 2);
}
// a lightning coil: it calls lightning down where you stand
void Game::coil(float x, Col col) {
    Enemy& ne = spawn(SP_COIL, V2(x, -20), 60.0f + tier() * 15, [=](Game& g, Enemy& e) {
        if (e.t < 60) e.p.y = -20 + 100 * smooth(0, 60, (float)e.t);
        else if (e.t < 420) { if ((e.t - 60) % 100 == 10) g.lane(clampf(g.pp.x + rnd(-20, 20), 16, PF_W - 16), 1, true, col); if (e.t % 50 == 0) g.ring(e.p, 10, rnd(0, TAU), 1.6f, B_SMALL, col); }
        else e.p.y -= 1.5f;
    }, 11, 1.4f, 2);
    if (stage == 5) ne.tint = C(.75f, 1, .9f);
}
// a buffalo: a warning down its lane, then a stampede straight through
void Game::buffalo(float x, Col tint) {
    Enemy& ne = spawn(SP_BUFFALO, V2(x, -30), 70.0f + tier() * 15, [=](Game& g, Enemy& e) {
        if (e.t < 55) { e.warn = 1; return; }
        e.warn = 0; e.p.y += 6.2f;
        if (e.t == 56) g.sfx(S_EBIG, .3f, e.p.x, .6f);
        if (e.t % 5 == 0 && e.p.y > 0 && e.p.y < PF_H) { g.shoot(e.p, 0, 1.2f, B_ORB, ORANGE); g.shoot(e.p, PI, 1.2f, B_ORB, ORANGE); }
    }, 16, 1.6f, 2);
    ne.tint = tint; ne.type = 4;
}
// the stage's big one, holding the middle of the trail for a while
void Game::wagon(int kind) {
    int spr = kind == 2 ? SP_CART : SP_WAGON; float sc = kind == 2 ? 2.4f : 2.0f;
    Enemy& ne = spawn(spr, V2(PF_W * .5f, -30), 500.0f + tier() * 250, [=](Game& g, Enemy& e) {
        if (e.t < 80) e.p.y = -30 + 140 * smooth(0, 80, (float)e.t);
        else if (e.t < 720) {
            e.p.x = PF_W * .5f + sinf((e.t - 80) * .015f) * 110;
            if (kind == 2) {   // the ore cart: a fountain of silver, and dynamite
                if (e.t % 5 == 0) { Bullet& q = g.shoot(e.p, -PI * .5f + rnd(-1.1f, 1.1f), rnd(2.2f, 3.4f), B_ORB, SILVER); q.grav = .04f; q.keep = 90; }
                if (e.t % 70 == 0) { g.lob(e.p, g.aim(e.p), 3.0f, 50, 12, 1.7f, RED, ORANGE); g.sfx(S_EBIG, .25f, e.p.x); }
            } else if (kind == 3) {   // the rainmaker's wagon: rain, and lightning where you stand
                if (e.t % 3 == 0) { Bullet& q = g.shoot(V2(rnd(10, PF_W - 10), -6), PI * .5f + rnd(-.1f, .1f), rnd(1.6f, 2.4f), B_RICE, CYAN); q.keep = 60; }
                if (e.t % 90 == 30) g.lane(clampf(g.pp.x, 20, PF_W - 20), 1, true, YELLOW);
                if (e.t % 60 == 0) { g.fan(e.p, 5, .8f, g.aim(e.p), 3.0f, B_BIG, BLUE); g.sfx(S_EBIG, .25f, e.p.x); }
            } else if (kind == 5) {   // the black hearse: rings of bone
                if (e.t % 24 == 0) g.ring(e.p, 18, e.t * .05f, 2.0f, B_RICE, BONE);
                if (e.t % 45 == 0) { g.fan(e.p, 5, .6f, g.aim(e.p), 3.4f, B_ORB, PALE); g.sfx(S_EBIG, .25f, e.p.x); }
            } else {   // the gatling
                int arms = 2 + g.tier();
                if (e.t % 4 == 0) { float a = e.t * .11f; for (int k = 0; k < arms; k++) g.shoot(e.p + V2(0, 10), a + k * TAU / arms, 2.6f, B_SHELL, YELLOW); }
                if (e.t % 60 == 0) { g.fan(e.p, 5 + g.tier() * 2, .8f, g.aim(e.p), 3.2f, B_BIG, RED); g.sfx(S_EBIG, .25f, e.p.x); }
            }
            if (e.t % 12 == 0) g.sfx(S_ESHOT, .1f, e.p.x, kind == 5 ? .8f : 1.4f);
        } else { e.v.y -= .05f; e.p += e.v; }
    }, 26, sc, 0);
    ne.big = true; ne.type = 3;
    if (kind == 3) ne.tint = C(.6f, .75f, 1); if (kind == 5) ne.tint = C(.42f, .38f, .5f);
    if (kind == 0 && stage == 1) ne.tint = C(.8f, .7f, 1); if (kind == 0 && stage == 4) ne.tint = C(1, .62f, .5f);
}
void Game::killEnemy(Enemy& e) {
    e.alive = false; boom(e.p, e.big ? 2.5f : 1, e.big ? ORANGE : SAND); sfx(e.big ? S_BIGBOOM : S_BOOM, e.big ? .5f : .25f, e.p.x, rnd(.9f, 1.1f), .04f);
    addScore(e.big ? 30000 : 1000 + stage * 500);
    int c = addCash(e.big ? 30 : 1);
    if (e.big) { drop(e.p, I_BIGPOWER); drop(e.p, I_BOMB); drop(e.p, I_POINT, 10); dropPickup(e.p); shake = 6; cancelBullets(true); if (c) popup(e.p + V2(0, -20), GOLD, "+$%d", c); return; }
    if (e.type == 1) ring(e.p, 10 + tier() * 4, rnd(0, TAU), 1.3f, B_SMALL, ORANGE);
    if (e.type == 2) ring(e.p, 8, aim(e.p), 2.0f, B_ORB, CYAN);
    if (e.type == 4) ring(e.p, 12, rnd(0, TAU), 1.5f, B_SMALL, ORANGE);
    for (int i = 0; i < e.drops; i++) drop(e.p, (rnd() < (power < MAX_POWER ? .55f : 0)) ? I_POWER : I_POINT);
    if (++pickupKills >= 26) { pickupKills = 0; dropPickup(e.p); }
}

// ==================================================================== the stages
void Game::stageScript() {
    int f = frame; float W = PF_W;
    auto every = [&](int a, int b, int step) { return f >= a && f < b && (f - a) % step == 0; };
    if (stage == 0) {
        if (every(60, 420, 36)) { int i = (f - 60) / 36; bool l = i % 2 == 0; bandit(V2(l ? -16 : W + 16, 40), V2(l ? 60.0f + i * 12 : W - 60 - i * 12, 70.0f + (i % 3) * 30), 120, 3, 2.6f, RED); }
        if (every(500, 900, 22)) { int i = (f - 500) / 22; vulture(V2(i % 2 ? W + 16 : -16, 30), i % 2 ? PI * .85f : PI * .15f, i % 2 ? -.004f : .004f, PINK); }
        if (every(960, 1260, 50)) tumble(rnd(120, 220), ((f / 50) % 2) ? 1 : -1);
        if (every(1300, 1900, 70)) cactus(rnd(80, W - 80));
        if (every(1320, 1880, 45)) { bool l = (f / 45) % 2; bandit(V2(l ? -16 : W + 16, 20), V2(rnd(90, W - 90), rnd(60, 130)), 100, 5, 2.4f, RED, 50); }
        if (f == 2000) { wagon(0); setBanner("GATLING WAGON", "", ORANGE); }
        if (every(2900, 3500, 30)) { int i = (f - 2900) / 30; vulture(V2(i % 2 ? W + 16 : -16, 60 + (i % 4) * 20), i % 2 ? PI : 0, i % 2 ? -.006f : .006f, PINK); }
        if (every(3000, 3600, 60)) bandit(V2(rnd(60, W - 60), -16), V2(rnd(70, W - 70), rnd(60, 140)), 120, 5, 2.8f, RED);
        if (every(3200, 3500, 60)) tumble(rnd(140, 240), ((f / 60) % 2) ? 1 : -1);
        if (f >= 3700 && en.empty()) startDialog();
    } else if (stage == 1) {
        if (every(60, 500, 40)) ghost(rnd(60, W - 60), CYAN);
        if (every(300, 700, 30)) { int i = (f - 300) / 30; bool l = i % 2 == 0; bandit(V2(l ? -16 : W + 16, 40), V2(l ? 70.0f + (i % 4) * 30 : W - 70 - (i % 4) * 30, 60.0f + (i % 3) * 30), 110, 5, 3.0f, PURPLE); }
        if (every(800, 1300, 26)) tumble(rnd(110, 260), ((f / 26) % 2) ? 1 : -1);
        if (every(1000, 1500, 18)) { int i = (f - 1000) / 18; vulture(V2(i % 2 ? W + 16 : -16, 30 + (i % 3) * 30), i % 2 ? PI * .9f : PI * .1f, i % 2 ? -.005f : .005f, PURPLE); }
        if (every(1500, 2000, 50)) { ghost(rnd(50, W * .5f), BLUE); ghost(rnd(W * .5f, W - 50), CYAN); }
        if (f == 2100) { wagon(0); setBanner("THE GHOST WAGON", "", PURPLE); }
        if (every(2950, 3700, 55)) { cactus(rnd(70, W - 70)); bandit(V2(rnd(60, W - 60), -16), V2(rnd(70, W - 70), rnd(50, 150)), 110, 7, 3.0f, PURPLE, 45); }
        if (every(3100, 3700, 70)) ghost(rnd(60, W - 60), CYAN);
        if (f >= 3800 && en.empty()) startDialog();
    } else if (stage == 2) {   // down the silver mine
        if (every(60, 460, 34)) bat(rnd(50, W - 50), PINK);
        if (every(240, 760, 80)) { bool l = (f / 80) % 2; miner(V2(l ? -16 : W + 16, 40), V2(l ? rnd(60, 160) : rnd(W - 160, W - 60), rnd(60, 120)), 150); }
        if (every(800, 1400, 75)) cart(rnd(70, 190), ((f / 75) % 2) ? 1 : -1);
        if (every(1000, 1500, 18)) bat(rnd(40, W - 40), ORANGE);
        if (f == 1700) { wagon(2); setBanner("THE RUNAWAY ORE CART", "", SILVER); }
        if (every(2500, 3300, 60)) miner(V2(rnd(60, W - 60), -16), V2(rnd(70, W - 70), rnd(60, 140)), 140);
        if (every(2700, 3300, 90)) cart(rnd(60, 160), ((f / 90) % 2) ? 1 : -1);
        if (every(2900, 3400, 26)) bat(rnd(40, W - 40), PINK);
        if (f >= 3550 && en.empty()) startDialog();
    } else if (stage == 3) {   // the storm plains
        if (f % 400 == 200) { flash = tmax(flash, .3f); sfx(S_THUNDER, .25f, rnd(0, W)); }
        if (every(60, 560, 26)) { int i = (f - 60) / 26; vulture(V2(i % 2 ? W + 16 : -16, 30 + (i % 3) * 25.0f), i % 2 ? PI * .88f : PI * .12f, i % 2 ? -.005f : .005f, YELLOW, SP_CROW); }
        if (every(400, 1000, 140)) coil(rnd(80, W - 80), YELLOW);
        if (every(800, 1500, 90)) buffalo(clampf(pp.x + rnd(-40, 40), 30, W - 30), C(1, 1, 1));
        if (every(1000, 1600, 55)) { bool l = (f / 55) % 2; bandit(V2(l ? -16 : W + 16, 20), V2(rnd(80, W - 80), rnd(50, 150)), 110, 5, 3.0f, BLUE, 40); }
        if (f == 1800) { wagon(3); setBanner("THE RAINMAKER'S WAGON", "", CYAN); }
        if (every(2600, 3400, 100)) buffalo(clampf(pp.x + rnd(-40, 40), 30, W - 30), C(1, 1, 1));
        if (every(2700, 3400, 40)) { int i = (f - 2700) / 40; vulture(V2(i % 2 ? W + 16 : -16, 40 + (i % 4) * 20.0f), i % 2 ? PI : 0, i % 2 ? -.006f : .006f, YELLOW, SP_CROW); }
        if (every(2800, 3300, 150)) coil(rnd(80, W - 80), YELLOW);
        if (f >= 3600 && en.empty()) startDialog();
    } else if (stage == 4) {   // the burning mesa
        if (every(60, 600, 60)) { imp(V2(-16, 40), V2(rnd(60, W * .45f), rnd(60, 140))); imp(V2(W + 16, 40), V2(rnd(W * .55f, W - 60), rnd(60, 140))); }
        if (every(600, 1100, 16)) { int i = (f - 600) / 16; vulture(V2(i % 2 ? W + 16 : -16, 40 + (i % 4) * 25.0f), i % 2 ? PI : 0, i % 2 ? -.007f : .007f, RED); }
        if (every(1100, 1700, 45)) { ghost(rnd(50, W - 50), ORANGE); tumble(rnd(120, 260), ((f / 45) % 2) ? 1 : -1); }
        if (every(1300, 1800, 40)) { bool l = (f / 40) % 2; bandit(V2(l ? -16 : W + 16, 20), V2(rnd(80, W - 80), rnd(50, 150)), 100, 7, 3.2f, ORANGE, 36); }
        if (f == 1950) { wagon(0); setBanner("HELL'S OWN STAGECOACH", "", RED); }
        if (every(2800, 3600, 50)) { imp(V2(rnd(40, W - 40), -16), V2(rnd(60, W - 60), rnd(60, 160))); cactus(rnd(70, W - 70)); }
        if (every(3000, 3600, 24)) { int i = (f - 3000) / 24; vulture(V2(i % 2 ? W + 16 : -16, 30 + (i % 5) * 20.0f), i % 2 ? PI * .95f : PI * .05f, i % 2 ? -.006f : .006f, RED); }
        if (f >= 3750 && en.empty()) startDialog();
    } else {   // the Extra stage: the bone flats at midnight
        if (every(60, 600, 34)) { bool l = (f / 34) % 2; bandit(V2(l ? -16 : W + 16, 30), V2(rnd(70, W - 70), rnd(50, 150)), 120, 7, 3.0f, PALE, 36, SP_SKELETON); }
        if (every(300, 800, 45)) { ghost(rnd(50, W * .5f), PALE); ghost(rnd(W * .5f, W - 50), CYAN); }
        if (every(800, 1200, 16)) bat(rnd(40, W - 40), PALE);
        if (every(1000, 1500, 55)) imp(V2(rnd(40, W - 40), -16), V2(rnd(60, W - 60), rnd(60, 160)));
        if (f == 1600) { wagon(5); setBanner("THE BLACK HEARSE", "", PALE); }
        if (every(2400, 3200, 70)) buffalo(clampf(pp.x + rnd(-50, 50), 30, W - 30), C(.6f, .9f, .8f, .85f));
        if (every(2400, 3200, 30)) { bool l = (f / 30) % 2; bandit(V2(l ? -16 : W + 16, 20), V2(rnd(70, W - 70), rnd(40, 140)), 90, 5, 3.2f, BONE, 30, SP_SKELETON); }
        if (every(2700, 3200, 120)) coil(rnd(80, W - 80), PALE);
        if (f >= 3400 && en.empty()) startDialog();
    }
}

// ==================================================================== the duels
void Game::setupBoss(int id) {
    Boss& b = boss; b = Boss(); b.active = true; b.id = id; b.p = V2(PF_W * .5f, -40); bossMove(PF_W * .5f, 110, 60); b.phase = 0;
    std::vector<Phase>& P = b.phases;
    if (id == 0) {
        b.sprite = SP_KATE; b.name = "CALAMITY KATE"; b.title = "QUEEN OF THE TUMBLEWEED TRAIL"; b.col = RED;
        P.push_back({ 0, 900, 40 * 60, 0, [](Game& g, int t) {
            Boss& b = g.boss;
            if (t % 50 == 20) { g.fan(b.p, 7, .7f, g.aim(b.p), 3.2f, B_SHELL, YELLOW); g.fan(b.p, 7, .7f, g.aim(b.p), 2.4f, B_SHELL, ORANGE); g.sfx(S_ESHOT, .25f, b.p.x); }
            if (t % 70 == 45) { float a = rnd(0, TAU); g.ring(b.p, 32, a, 2.0f, B_ORB, RED); g.ring(b.p, 32, a + PI / 32, 1.5f, B_SMALL, PINK); g.sfx(S_EBIG, .2f, b.p.x); }
            if (t % 150 == 149) g.bossWander(60);
        } });
        P.push_back({ "SIX-SHOOTER \"FAN THE HAMMER\"", 1300, 45 * 60, 600000, [](Game& g, int t) {
            Boss& b = g.boss; int c = t % 96, cyc = t / 96; float sgn = (cyc & 1) ? -1.0f : 1.0f;
            if (c < 36 && c % 6 == 0) { int k = c / 6; g.ring(b.p, 20, b.a + sgn * k * .09f, 3.4f, B_SHELL, YELLOW); g.ring(b.p, 20, b.a + sgn * k * .09f + PI / 20, 2.2f, B_SMALL, ORANGE); g.sfx(S_SHOT, .3f, b.p.x, .8f); }
            if (c == 60 || c == 76) { g.fan(b.p, 5, .9f, g.aim(b.p), 1.9f, B_BIG, RED); g.sfx(S_EBIG, .3f, b.p.x); }
            if (c == 95) { b.a = rnd(0, TAU); if (cyc % 3 == 2) g.bossWander(50); }
        } });
        P.push_back({ 0, 1000, 40 * 60, 0, [](Game& g, int t) {
            Boss& b = g.boss;
            if (t % 5 == 0) for (int k = 0; k < 4; k++) { Bullet& q = g.shoot(b.p, t * .17f + k * TAU / 4, 2.3f, B_ORB, (k & 1) ? ORANGE : YELLOW); q.angv = (k & 1 ? .005f : -.005f); }
            if (t % 90 == 60) { g.fan(b.p, 9, 1.0f, g.aim(b.p), 3.0f, B_RICE, RED); g.sfx(S_ESHOT, .25f, b.p.x); }
            if (t % 21 == 0) g.sfx(S_ESHOT, .1f, b.p.x, 1.2f);
            if (t % 200 == 199) g.bossWander(70);
        } });
        P.push_back({ "LASSO \"RODEO ROUND-UP\"", 1500, 50 * 60, 800000, [](Game& g, int t) {
            Boss& b = g.boss;
            if (t % 110 == 10) {   // a noose of bullets round you, with one way out
                int n = 44, gap = rndi(n); vec2 c = g.pp;
                for (int i = 0; i < n; i++) { int d = (i - gap + n) % n; if (d < 5) continue; float a = TAU * i / n; vec2 p = c + dir(a) * 150;
                    Bullet& q = g.shoot(p, a + PI, 0, B_ORB, YELLOW); q.delay = 40; q.acc = .03f; q.maxSpd = 1.25f * g.sm(); q.keep = 400; }
                g.sfx(S_CARD, .15f, c.x, 1.6f);
            }
            if (t % 30 == 0) g.fan(b.p, 5, .35f, g.aim(b.p), 3.4f, B_SHELL, RED);
            if (t % 110 == 70) g.ring(b.p, 24, rnd(0, TAU), 1.6f, B_SMALL, ORANGE);
        } });
    } else if (id == 1) {
        b.sprite = SP_PADRE; b.name = "PADRE MORTIS"; b.title = "UNDERTAKER OF BITTERWELL"; b.col = PURPLE;
        P.push_back({ 0, 1300, 40 * 60, 0, [](Game& g, int t) {
            Boss& b = g.boss;
            if (t % 40 == 0) {   // tombstone rows falling, each with one gap
                int n = 20; int gap = 1 + rndi(n - 4);
                for (int i = 0; i < n; i++) if (i < gap || i > gap + 2) { Bullet& q = g.shoot(V2((i + .5f) * PF_W / n, -6), PI * .5f, 2.1f, B_RICE, BONE); q.keep = 60; }
            }
            if (t % 20 == 10) { g.fan(b.p, 5, .5f, g.aim(b.p), 3.0f, B_SMALL, PURPLE); g.sfx(S_ESHOT, .15f, b.p.x); }
            if (t % 180 == 179) g.bossWander(60);
        } });
        P.push_back({ "FUNERAL \"COFFIN NAILS\"", 1700, 50 * 60, 900000, [](Game& g, int t) {
            Boss& b = g.boss;
            if (t % 4 == 0) for (int k = 0; k < 3; k++) {   // nails fan out, stop dead, then all turn on you
                Bullet& q = g.shoot(b.p, t * .31f + k * TAU / 3, 4.2f, B_RICE, WHITE); q.acc = -.11f; q.minSpd = 0; q.evT = 75; q.evType = EV_AIM; q.evSpd = 3.3f; }
            if (t % 16 == 0) g.sfx(S_HIT, .2f, b.p.x, .6f);
            if (t % 240 == 239) g.bossWander(80);
        } });
        P.push_back({ 0, 1400, 40 * 60, 0, [](Game& g, int t) {
            Boss& b = g.boss;
            if (t % 36 == 0) { int k = t / 36; g.ring(b.p, 40, (k & 1) ? PI / 40 : 0, 1.7f, B_ORB, (k & 1) ? CYAN : PURPLE); g.ring(b.p, 40, (k & 1) ? 0 : PI / 40, 1.25f, B_SMALL, WHITE); if (k % 2 == 0) g.sfx(S_BELL, .3f, b.p.x); }
            if (t % 72 == 54) g.ring(b.p, 10, g.aim(b.p), 1.2f, B_BIG, BLUE);
            if (t % 180 == 179) g.bossWander(60);
        } });
        P.push_back({ "GHOST TRAIN \"MIDNIGHT EXPRESS\"", 2000, 50 * 60, 1100000, [](Game& g, int t) {
            Boss& b = g.boss;
            if (t % 55 == 0) g.lane(clampf(g.pp.y + rnd(-50, 50), 80, PF_H - 30), (t / 55) % 2 ? 1 : -1, false, CYAN);
            if (t % 50 == 25) { g.ring(b.p, 22, rnd(0, TAU), 1.3f, B_ORB, PURPLE); g.sfx(S_ESHOT, .2f, b.p.x, .7f); }
            if (t % 50 == 0) g.fan(b.p, 5, .6f, g.aim(b.p), 2.6f, B_RICE, BONE);
        } });
    } else if (id == 2) {
        b.sprite = SP_GUS; b.name = "DYNAMITE GUS"; b.title = "MAD MINER OF SILVER CREEK"; b.col = SILVER;
        P.push_back({ 0, 1300, 40 * 60, 0, [](Game& g, int t) {
            Boss& b = g.boss;
            if (t % 6 == 0) { float a = t * .045f; for (int k = 0; k < 2; k++) { g.shoot(b.p, a + k * PI, 2.5f, B_RICE, SILVER); g.shoot(b.p, -a + k * PI + PI * .5f, 2.0f, B_RICE, BONE); } }
            if (t % 60 == 30) { g.fan(b.p, 3, .3f, g.aim(b.p), 3.4f, B_BIG, ORANGE); g.sfx(S_EBIG, .25f, b.p.x); }
            if (t % 18 == 0) g.sfx(S_ESHOT, .1f, b.p.x, .9f);
            if (t % 180 == 179) g.bossWander(60);
        } });
        P.push_back({ "BLASTING CAP \"CHAIN REACTION\"", 1600, 45 * 60, 1000000, [](Game& g, int t) {
            Boss& b = g.boss;
            if (t % 50 == 0) { for (int k = 0; k < 3; k++) g.lob(b.p, g.aim(b.p) + (k - 1) * .5f, 3.4f, 50, 12, 1.5f, RED, ORANGE); g.sfx(S_ESHOT, .25f, b.p.x, .6f); }
            if (t % 50 == 25) for (int k = 0; k < 2; k++) g.lob(V2(rnd(40, PF_W - 40), -10), PI * .5f + rnd(-.3f, .3f), 3.0f, 60, 10, 1.3f, RED, YELLOW);
            if (t % 20 == 10) g.fan(b.p, 3, .25f, g.aim(b.p), 3.6f, B_SHELL, SILVER);
            if (t % 200 == 199) g.bossWander(50);
        } });
        P.push_back({ 0, 1400, 40 * 60, 0, [](Game& g, int t) {
            Boss& b = g.boss;
            if (t % 3 == 0) { float a = sinf(t * .02f) * 2.4f; for (int k = 0; k < 5; k++) g.shoot(b.p, a + k * TAU / 5, 2.2f, B_SHELL, (k & 1) ? SILVER : YELLOW); }
            if (t % 80 == 40) { g.ring(b.p, 24, g.aim(b.p), 1.6f, B_ORB, ORANGE); g.sfx(S_EBIG, .2f, b.p.x); }
            if (t % 9 == 0) g.sfx(S_ESHOT, .08f, b.p.x, 1.2f);
            if (t % 200 == 199) g.bossWander(60);
        } });
        P.push_back({ "CAVE-IN \"ROCKFALL\"", 1800, 50 * 60, 1200000, [](Game& g, int t) {
            Boss& b = g.boss;
            if (t % 22 == 0) {   // boulders come down and split
                Bullet& q = g.shoot(V2(rnd(16, PF_W - 16), -14), PI * .5f, rnd(1.4f, 2.0f), B_BIG, BONE); q.grav = .02f; q.keep = 100;
                q.evT = 70 + rndi(60); q.evType = EV_BURST; q.evN = 7; q.evSpd = 1.4f; q.evCol = SAND; q.evShape = B_RICE; }
            if (t % 90 == 45) { g.ring(b.p, 20, rnd(0, TAU), 1.4f, B_ORB, SILVER); g.sfx(S_EBIG, .25f, b.p.x, .7f); g.shake = 3; }
            if (t % 240 == 239) g.bossWander(60);
        } });
        P.push_back({ "MOTHER LODE \"SILVER RUSH\"", 2000, 55 * 60, 1500000, [](Game& g, int t) {
            Boss& b = g.boss;
            if (t % 4 == 0) { Bullet& q = g.shoot(b.p, -PI * .5f + rnd(-1.2f, 1.2f), rnd(2.4f, 3.6f), B_ORB, (t / 4) % 3 ? SILVER : GOLD); q.grav = .05f; q.keep = 100; }
            if (t % 40 == 20) { int n = g.dn(16); float a0 = rnd(0, TAU); for (int i = 0; i < n; i++) { Bullet& q = g.shoot(b.p, a0 + TAU * i / n, 1.8f, B_SMALL, YELLOW); q.angv = ((t / 40) & 1) ? .008f : -.008f; } }
            if (t % 9 == 0) g.sfx(S_HIT, .1f, b.p.x, .7f);
            if (t % 200 == 199) g.bossWander(60);
        } });
    } else if (id == 3) {
        b.sprite = SP_CRANK; b.name = "PROFESSOR CRANK"; b.title = "THE RAINMAKER"; b.col = CYAN;
        P.push_back({ 0, 1400, 40 * 60, 0, [](Game& g, int t) {
            Boss& b = g.boss;
            if (t % 3 == 0) { Bullet& q = g.shoot(V2(rnd(8, PF_W - 8), -6), PI * .5f + .15f, rnd(1.5f, 2.3f), B_RICE, CYAN); q.keep = 60; }
            if (t % 45 == 20) { g.fan(b.p, 5, .7f, g.aim(b.p), 3.0f, B_ORB, YELLOW); g.sfx(S_ESHOT, .25f, b.p.x); }
            if (t % 160 == 159) g.bossWander(60);
        } });
        P.push_back({ "TESLA \"BALL LIGHTNING\"", 1800, 50 * 60, 1200000, [](Game& g, int t) {
            Boss& b = g.boss;
            if (t % 80 == 0) { for (int k = 0; k < 3; k++) { Bullet& q = g.shoot(b.p, g.aim(b.p) + (k - 1) * .7f, 1.1f, B_BIG, YELLOW); q.evType = EV_EMIT; q.evT = 20; q.evN = 14; q.evSpd = 1.6f; q.evCol = CYAN; } g.sfx(S_THUNDER, .25f, b.p.x, 1.6f); }
            if (t % 30 == 15) g.fan(b.p, 3, .3f, g.aim(b.p), 3.2f, B_RICE, WHITE);
            if (t % 220 == 219) g.bossWander(60);
        } });
        P.push_back({ 0, 1500, 40 * 60, 0, [](Game& g, int t) {
            Boss& b = g.boss;
            if (t % 4 == 0) { float a = t * .03f * (((t / 240) % 2) ? -1.0f : 1.0f); for (int k = 0; k < 6; k++) g.shoot(b.p, a + k * TAU / 6, 2.3f, B_STAR, (k & 1) ? CYAN : BLUE); }
            if (t % 70 == 35) { g.fan(b.p, 7, 1.0f, g.aim(b.p), 3.2f, B_RICE, YELLOW); g.sfx(S_EBIG, .2f, b.p.x); }
            if (t % 12 == 0) g.sfx(S_ESHOT, .08f, b.p.x, 1.3f);
            if (t % 240 == 239) g.bossWander(60);
        } });
        P.push_back({ "TEMPEST \"TWISTER\"", 2000, 55 * 60, 1400000, [](Game& g, int t) {
            Boss& b = g.boss; g.windX = sinf(t * .012f) * 1.3f;   // the wind pushes you about
            if (t % 5 == 0) for (int k = 0; k < 4; k++) { Bullet& q = g.shoot(b.p, t * .07f + k * TAU / 4, 3.4f, B_ORB, CYAN); q.angv = .012f; q.acc = -.02f; q.minSpd = 2.0f; }
            if (t % 60 == 30) { g.ring(b.p, 18, g.aim(b.p), 2.0f, B_SMALL, WHITE); g.sfx(S_EBIG, .2f, b.p.x); }
            if (t % 15 == 0) g.sfx(S_ESHOT, .08f, b.p.x, .6f);
        } });
        P.push_back({ "THUNDERCLAP \"FORKED LIGHTNING\"", 2200, 55 * 60, 1700000, [](Game& g, int t) {
            Boss& b = g.boss;
            if (t % 45 == 0) { g.lane(clampf(g.pp.x, 16, PF_W - 16), 1, true, YELLOW); if ((t / 45) % 2) { g.lane(clampf(g.pp.x - 70, 16, PF_W - 16), 1, true, YELLOW); g.lane(clampf(g.pp.x + 70, 16, PF_W - 16), 1, true, YELLOW); } }
            if (t % 50 == 25) { g.ring(b.p, 26, rnd(0, TAU), 1.5f, B_ORB, CYAN); g.sfx(S_EBIG, .25f, b.p.x); }
            if (t % 4 == 0) { Bullet& q = g.shoot(V2(rnd(8, PF_W - 8), -6), PI * .5f + .15f, rnd(1.4f, 2.0f), B_RICE, BLUE); q.keep = 60; }
            if (t % 240 == 239) g.bossWander(60);
        } });
    } else if (id == 4) {
        b.sprite = SP_DIABLO; b.name = "EL DIABLO ROJO"; b.title = "THE DEVIL OF HELLFIRE MESA"; b.col = ORANGE;
        P.push_back({ 0, 1600, 40 * 60, 0, [](Game& g, int t) {
            Boss& b = g.boss;
            if (t % 4 == 0) for (int k = 0; k < 5; k++) { g.shoot(b.p, t * .1f + k * TAU / 5, 2.4f, B_STAR, ORANGE); g.shoot(b.p, -t * .1f + k * TAU / 5, 1.8f, B_SMALL, YELLOW); }
            if (t % 60 == 30) { g.fan(b.p, 5, .7f, g.aim(b.p), 3.0f, B_BIG, RED); g.sfx(S_EBIG, .25f, b.p.x); }
            if (t % 12 == 0) g.sfx(S_ESHOT, .08f, b.p.x, 1.3f);
            if (t % 200 == 199) g.bossWander(60);
        } });
        P.push_back({ "BRAND \"DEVIL'S BRANDING IRON\"", 2200, 50 * 60, 1300000, [](Game& g, int t) {
            Boss& b = g.boss;
            if (t % 80 == 0) {   // a sheriff's star made of bullets, growing as it flies
                float rot = rnd(0, TAU); int per = 16; Col c = (t / 80) % 2 ? YELLOW : RED;
                for (int s = 0; s < 5; s++) for (int i = 0; i < per; i++) {
                    float a0 = rot + s * TAU / 5, a1 = rot + (s + 2) * TAU / 5; float k = i / (float)per;
                    vec2 d = dir(a0) * (1 - k) + dir(a1) * k; g.shoot(b.p, angleOf(d), 2.6f * len(d), B_SMALL, c);
                }
                g.sfx(S_EBIG, .35f, b.p.x);
            }
            if (t % 30 == 15) g.shoot(b.p, g.aim(b.p), 3.5f, B_ORB, ORANGE);
            if (t % 240 == 239) g.bossWander(60);
        } });
        P.push_back({ 0, 1800, 40 * 60, 0, [](Game& g, int t) {
            Boss& b = g.boss;
            if (t % 2 == 0) { Bullet& q = g.shoot(b.p, -PI * .5f + rnd(-1.0f, 1.0f), rnd(2.5f, 3.8f), B_ORB, (t / 2) % 2 ? ORANGE : RED); q.grav = .045f; q.keep = 90; }
            if (t % 50 == 25) { g.fan(b.p, 5, .5f, g.aim(b.p), 3.3f, B_SHELL, YELLOW); g.sfx(S_ESHOT, .2f, b.p.x); }
            if (t % 9 == 0) g.sfx(S_HIT, .1f, b.p.x, .5f);
            if (t % 200 == 199) g.bossWander(60);
        } });
        P.push_back({ "SHOWDOWN \"HIGH NOON\"", 2400, 50 * 60, 1600000, [](Game& g, int t) {
            Boss& b = g.boss; int c = t % 150;
            if (c == 0) { b.k = 3; g.sfx(S_BELL, .5f, b.p.x, 1.2f); }
            if (c == 30 || c == 60) { b.k--; g.sfx(S_BELL, .5f, b.p.x, 1.2f); }
            if (c == 90) { b.k = 0; float a = g.aim(b.p); for (int r = 0; r < 3; r++) g.ring(b.p, 40, a + r * .06f, 5.2f - r * 1.1f, B_SHELL, r == 1 ? RED : YELLOW); g.sfx(S_SHOT, .6f, b.p.x, .6f); g.sfx(S_EBIG, .4f, b.p.x); g.shake = 4; }
            if (t % 10 == 0) { Bullet& q = g.shoot(V2(rnd(10, PF_W - 10), -6), PI * .5f, rnd(1.0f, 1.6f), B_SMALL, ORANGE); q.keep = 60; }
            if (c == 149 && (t / 150) % 2) g.bossWander(50);
        } });
        P.push_back({ "HELLFIRE \"STAMPEDE OF THE DAMNED\"", 3000, 60 * 60, 2500000, [](Game& g, int t) {
            Boss& b = g.boss;
            if (t % 4 == 0) for (int k = 0; k < 3; k++) { g.shoot(b.p, t * .07f + k * TAU / 3, 2.2f, B_STAR, RED); g.shoot(b.p, -t * .07f + k * TAU / 3 + PI / 3, 2.2f, B_STAR, YELLOW); }
            if (t % 90 == 45) {   // the stampede: a column of hooves comes down where you are
                float x = clampf(g.pp.x + rnd(-30, 30), 20, PF_W - 20);
                for (int i = 0; i < 9; i++) { Bullet& q = g.shoot(V2(x + rnd(-14, 14), -10 - i * 18), PI * .5f, 4.5f, B_ORB, ORANGE); q.keep = 120; q.delay = 20; }
                g.sfx(S_EBIG, .3f, x);
            }
            if (t % 15 == 0) g.sfx(S_ESHOT, .08f, b.p.x, 1.4f);
        } });
    } else {
        b.sprite = SP_PALE; b.name = "THE PALE RIDER"; b.title = "THE LAST RIDE"; b.col = PALE;
        P.push_back({ 0, 2000, 40 * 60, 0, [](Game& g, int t) {
            Boss& b = g.boss;
            if (t % 30 == 0) { int k = t / 30; g.ring(b.p, 36, (k & 1) ? PI / 36 : 0, 2.2f, B_RICE, BONE); g.ring(b.p, 36, (k & 1) ? 0 : PI / 36, 1.6f, B_SMALL, PALE); g.sfx(S_BELL, .25f, b.p.x, .8f); }
            if (t % 8 == 0) g.shoot(b.p, g.aim(b.p) + sinf(t * .1f) * .4f, 3.6f, B_SHELL, WHITE);
            if (t % 180 == 179) g.bossWander(60);
        } });
        P.push_back({ "GALLOWS \"HANGMAN'S NOOSE\"", 2400, 50 * 60, 2000000, [](Game& g, int t) {
            Boss& b = g.boss;
            if (t % 90 == 10) {
                int n = 52, gap = rndi(n); vec2 c = g.pp;
                for (int i = 0; i < n; i++) { int d = (i - gap + n) % n; if (d < 4) continue; float a = TAU * i / n; vec2 p = c + dir(a) * 130;
                    Bullet& q = g.shoot(p, a + PI, 0, B_RICE, PALE); q.delay = 36; q.acc = .035f; q.maxSpd = 1.4f * g.sm(); q.keep = 400; }
                g.sfx(S_CARD, .15f, c.x, 1.8f);
            }
            if (t % 6 == 0) { Bullet& q = g.shoot(V2(rnd(8, PF_W - 8), -6), PI * .5f, rnd(1.2f, 1.8f), B_ORB, BONE); q.keep = 60; }
            if (t % 40 == 0) g.fan(b.p, 5, .4f, g.aim(b.p), 3.2f, B_SHELL, WHITE);
        } });
        P.push_back({ "REQUIEM \"BOOT HILL\"", 2600, 50 * 60, 2200000, [](Game& g, int t) {
            Boss& b = g.boss;
            if (t % 46 == 0) {   // rows of headstones, from above and then from below
                int n = 22, gap = 1 + rndi(n - 5); bool upw = (t / 46) % 2;
                for (int i = 0; i < n; i++) if (i < gap || i > gap + 2) { Bullet& q = g.shoot(V2((i + .5f) * PF_W / n, upw ? PF_H + 6 : -6), upw ? -PI * .5f : PI * .5f, 1.9f, B_RICE, BONE); q.keep = 80; }
            }
            if (t % 24 == 12) { g.fan(b.p, 3, .3f, g.aim(b.p), 3.0f, B_ORB, PALE); g.sfx(S_ESHOT, .2f, b.p.x); }
            if (t % 200 == 199) g.bossWander(60);
        } });
        P.push_back({ "APOCALYPSE \"FOUR HORSEMEN\"", 2800, 55 * 60, 2400000, [](Game& g, int t) {
            Boss& b = g.boss; const Col HC[4] = { RED, BONE, PALE, PURPLE };
            for (int h = 0; h < 4; h++) {
                float a = t * .02f + h * TAU / 4; vec2 o = b.p + dir(a) * 70; float sp = t * .05f * ((h & 1) ? 1 : -1);
                if (t % 6 == h) { g.shoot(o, a + sp, 2.2f, B_ORB, HC[h]); g.shoot(o, a + PI + sp, 2.2f, B_ORB, HC[h]); }
                if (t % 3 == 0) g.spark(o, 1, HC[h], 1, 4);
            }
            if (t % 100 == 50) { g.fan(b.p, 7, 1.2f, g.aim(b.p), 2.6f, B_BIG, WHITE); g.sfx(S_EBIG, .3f, b.p.x); }
            if (t % 12 == 0) g.sfx(S_ESHOT, .08f, b.p.x, .7f);
        } });
        P.push_back({ "DEAD MAN'S HAND \"ACES AND EIGHTS\"", 3000, 55 * 60, 2600000, [](Game& g, int t) {
            Boss& b = g.boss; int c = t % 120;
            if (c == 0 || c == 20 || c == 40) { float a = g.aim(b.p) + c * .02f; g.ring(b.p, 8, a, 3.0f, B_STAR, WHITE); g.ring(b.p, 8, a + PI / 8, 2.2f, B_STAR, RED); g.sfx(S_SHOT, .4f, b.p.x, .7f); }
            if (c == 60 || c == 80) { for (int k = 0; k < 4; k++) { float a = k * PI * .5f + PI * .25f + rnd(-.1f, .1f); for (int j = 0; j < 6; j++) g.shoot(b.p, a, 1.2f + j * .35f, B_SHELL, (k & 1) ? RED : WHITE); } g.sfx(S_EBIG, .35f, b.p.x); }
            if (t % 3 == 0) { Bullet& q = g.shoot(b.p, t * .13f, 1.6f, B_SMALL, PALE); q.angv = .004f; }
            if (c == 119) g.bossWander(50);
        } });
        P.push_back({ "LAST RIDE \"PALE HORSE\"", 4000, 70 * 60, 4000000, [](Game& g, int t) {
            Boss& b = g.boss;
            if (t % 5 == 0) for (int k = 0; k < 3; k++) { g.shoot(b.p, t * .06f + k * TAU / 3, 2.0f, B_STAR, PALE); g.shoot(b.p, -t * .06f + k * TAU / 3, 1.6f, B_SMALL, BONE); }
            if (t % 120 == 60) g.lane(clampf(g.pp.x, 16, PF_W - 16), 1, true, PALE);
            if (t % 150 == 100) g.lane(clampf(g.pp.y, 80, PF_H - 30), (t / 150) % 2 ? 1 : -1, false, CYAN);
            if (t % 60 == 0) { g.fan(b.p, 5, .5f, g.aim(b.p), 3.4f, B_ORB, WHITE); g.sfx(S_EBIG, .25f, b.p.x); }
            if (t % 12 == 0) g.sfx(S_ESHOT, .08f, b.p.x, .8f);
        } });
    }
    b.hp = b.maxhp = P[0].hp; b.timeLeft = P[0].time; b.t = 0; b.pause = 90; b.capture = true;
}

// ==================================================================== the talk
std::vector<DLine> Game::preTalk(int id) {
    switch (id) {
    case 0: return { {1, "WELL, WELL. A LONE RIDER ON MY TRAIL."}, {0, "JUST PASSIN' THROUGH, MA'AM."}, {1, "NOBODY PASSES THROUGH TUMBLEWEED TRAIL WITHOUT PAYIN' THE TOLL."},
                     {0, "THEN I RECKON I'LL PAY IN LEAD."}, {1, "HA! DRAW, STRANGER!"} };
    case 1: return { {1, "ANOTHER SOUL FOR MY LEDGER. WELCOME TO BITTERWELL, STRANGER."}, {0, "TOWN LOOKS A MITE EMPTY, PADRE."}, {1, "EVERYONE HERE IS RESTING. PERMANENTLY."},
                     {0, "I AIN'T PLANNIN' ON STAYIN'."}, {1, "NOBODY EVER PLANS IT, SON. LET US BEGIN THE SERVICE."} };
    case 2: return { {1, "WHO'S THAT TRAMPIN' IN MY TUNNELS?! CLAIM JUMPER!"}, {0, "EASY, OLD-TIMER. I'M AFTER THE DEVIL, NOT YOUR SILVER."}, {1, "HE PROMISED ME THE MOTHER LODE! FORTY YEARS I DUG FOR IT!"},
                     {0, "LOOKS LIKE ALL YOU STRUCK WAS TROUBLE."}, {1, "THEN I'LL BLOW YOU CLEAN TO KINGDOM COME! FIRE IN THE HOLE!"} };
    case 3: return { {1, "AH! A TEST SUBJECT! COME, COME, STAND RIGHT BY THE LIGHTNING ROD."}, {0, "YOU THE ONE MAKIN' IT RAIN NOWHERE BUT HERE?"}, {1, "PRECISELY! ONE DROP FOR EVERY SOUL HE OWNS. SCIENCE, MY BOY!"},
                     {0, "SOUNDS MORE LIKE SWINDLIN'."}, {1, "SKEPTICS! ALWAYS SKEPTICS! LET THE HEAVENS SETTLE THE MATTER!"} };
    case 4: return { {1, "SO YOU'RE THE DRIFTER WHO'S BEEN SHOOTIN' UP MY GULCH."}, {0, "YOU MUST BE THE FELLA WHO OWNS IT."}, {1, "OWN IT? PARTNER, I MADE IT. EVERY CANYON, EVERY GRAVE."},
                     {0, "THEN YOU WON'T MIND ME BURNIN' YOUR CONTRACTS."}, {1, "HA! THE SUN'S HIGH, THE CLOCK'S STRUCK TWELVE... IT'S HIGH NOON!"} };
    default: return { {1, "..."}, {0, "DIDN'T EXPECT COMPANY OUT HERE AT MIDNIGHT."}, {1, "YOU BURNED THE DEVIL'S PAPER. HIS DEBTS COME TO ME NOW."},
                      {0, "AND WHO MIGHT YOU BE?"}, {1, "I AM THE LAST RIDE EVERY COWBOY TAKES. DRAW, DRIFTER."} };
    }
}
std::vector<DLine> Game::postTalk(int id) {
    switch (id) {
    case 0: return { {1, "ALRIGHT, ALRIGHT! YOU WIN, STRANGER."}, {0, "WHO PUT YOU ON THIS TRAIL?"}, {1, "THE DEVIL SIGNS MY WAGES. GO ASK HIM YOURSELF... IF YOU GET PAST BITTERWELL."} };
    case 1: return { {1, "THE LEDGER... YOUR NAME ISN'T IN IT."}, {0, "NEVER SIGNED NOTHIN'."}, {1, "THEN HE CAN'T TOUCH YOU. BUT GUS CAN. MIND THE DYNAMITE IN SILVER CREEK."} };
    case 2: return { {1, "MY EARS ARE RINGIN'... WHAT HAPPENED?"}, {0, "YOU BLEW UP YOUR OWN MINE, GUS."}, {1, "HEH. THE PROFESSOR UP ON THE PLAINS MAKES THE DEVIL'S STORMS. HE WON'T BE SO EASY."} };
    case 3: return { {1, "THE CALCULATIONS... THEY WERE FLAWLESS..."}, {0, "WHERE'S HE HOLED UP?"}, {1, "THE MESA. WHERE THE GROUND BURNS. BRING WATER... AND A PRAYER."} };
    case 4: return { {1, "IMPOSSIBLE... NO MORTAL GUN COULD..."}, {0, "MINE'S LOADED WITH SILVER. AND SPITE."}, {1, "THE CONTRACTS... THEY BURN... THE GULCH IS FREE..."} };
    default: return { {1, "...NOT TODAY, THEN."}, {0, "NOT TODAY."}, {1, "I WILL BE WAITING AT THE END OF YOUR TRAIL, DRIFTER. RIDE SLOW."} };
    }
}

// ==================================================================== the story
struct Page { int pic; const char* head; const char* text; };
static const std::vector<Page> STORY_PROLOGUE = {
    { SP_PLAYER, "NEW MEXICO TERRITORY, 1881", "THE SILVER RAN DRY IN DEVIL'S GULCH THE SAME SUMMER THE RAIN STOPPED. THE TOWNSFOLK PRAYED FOR A MIRACLE. SOMETHING ELSE ANSWERED." },
    { SP_DIABLO, "EL DIABLO ROJO", "HE RODE IN AT HIGH NOON WITH A WAGON FULL OF GOLD AND A CONTRACT WRITTEN IN RED. ONE SIGNATURE APIECE. THE WHOLE GULCH SIGNED." },
    { SP_KATE, "THE DEVIL'S GANG", "NOW HE'S COME TO COLLECT, AND HIS GANG HOLDS EVERY TRAIL OUT: CALAMITY KATE ON THE ROAD, PADRE MORTIS IN THE CHURCHYARD, MAD GUS DOWN THE MINE, AND THE RAINMAKER OUT ON THE PLAINS." },
    { SP_PLAYER, "THE DRIFTER", "THE WANTED POSTER ON THE SALOON WALL SAYS ONE MILLION DOLLARS, DEAD OR DAMNED. NOBODY IN TOWN WILL TOUCH IT. A STRANGER IN A BLUE HAT TAKES IT DOWN, FOLDS IT, AND RIDES EAST." },
};
static const std::vector<Page> STORY_GOOD = {
    { SP_DIABLO, "THE CONTRACTS BURN", "WHEN THE DEVIL FELL, EVERY RED SIGNATURE IN THE GULCH CAUGHT FIRE AND BLEW AWAY LIKE ASH ON THE WIND." },
    { SP_MA, "BITTERWELL", "BY SUNDOWN THE WELLS RAN SWEET AGAIN. MA CALLAHAN SET A LAMP IN HER WINDOW AND POURED A SARSAPARILLA FOR A STRANGER WHO NEVER CAME BACK FOR IT." },
    { SP_PLAYER, "THE DRIFTER", "THE MILLION DOLLARS WENT TO THE TOWN. THE DRIFTER TOOK ONE SILVER BULLET, A FULL CANTEEN, AND THE ROAD WEST." },
    { -1, "THE END", "THANK YOU FOR PLAYING. THEY SAY A PALE RIDER WAITS ON THE BONE FLATS AT MIDNIGHT..." },
};
static const std::vector<Page> STORY_NORMAL = {
    { SP_DIABLO, "THE DEVIL IS DOWN", "EL DIABLO ROJO FELL, BUT A DEVIL'S BARGAIN IS HARD TO BREAK. SOME OF THE CONTRACTS SMOULDERED ON." },
    { SP_PLAYER, "THE DRIFTER", "THE GULCH WAS FREE ENOUGH TO LIVE IN, IF NOT TO SLEEP IN. THE DRIFTER RODE ON, WONDERING WHAT HAD BEEN LEFT UNDONE." },
    { -1, "THE END?", "FINISH THE GAME WITHOUT CONTINUING TO SEE THE TRUE ENDING." },
};
static const std::vector<Page> STORY_EXTRA_IN = {
    { SP_PALE, "MIDNIGHT", "THE DEVIL'S DEBTS DID NOT DIE WITH HIM. ON THE NIGHT OF THE NEW MOON, A PALE HORSE WAS SEEN OUT ON THE BONE FLATS." },
    { SP_PLAYER, "THE DRIFTER", "THE DRIFTER CHECKED SIX CHAMBERS, THEN CHECKED THEM AGAIN, AND RODE OUT TO MEET IT." },
};
static const std::vector<Page> STORY_EXTRA_END = {
    { SP_PALE, "DAWN", "THE PALE RIDER TIPPED HIS HAT AND WAS GONE WITH THE FIRST LIGHT. SOME SAY YOU CAN STILL HEAR HOOVES ON THE BONE FLATS." },
    { SP_PLAYER, "THE LEGEND", "THEY TELL IT IN EVERY SALOON FROM HERE TO SANTA FE: THE DRIFTER WHO OUTDREW THE DEVIL, AND THEN OUTRODE DEATH." },
    { -1, "THE END", "THANK YOU FOR PLAYING DEVIL'S GULCH." },
};
// Ma Callahan's welcome after each stage
static const char* MA_HELLO[4] = {
    "WELL IF IT AIN'T A FRESH FACE! YOU RAN KATE OFF THE ROAD? THEN YOUR MONEY'S GOOD HERE, HON.",
    "PADRE MORTIS BURIED MY HUSBAND, YOU KNOW. CHARGED ME TWICE FOR IT. TAKE YOUR PICK.",
    "GUS USED TO BRING ME SILVER FOR PEPPERMINTS. SHAME WHAT THE DEVIL DID TO HIS MIND.",
    "THE MESA'S NEXT, HON. BUY ALL THE DYNAMITE YOU CAN CARRY. I'LL KEEP A LAMP LIT." };

// ==================================================================== the Wanted Board: every spell card, found by building each boss
struct CardRef { int boss, phase, id; const char* bossName; const char* name; long long bonus; };
static const std::vector<CardRef>& allCards() {
    static std::vector<CardRef> v;
    if (!v.empty()) return v;
    Game* g = new Game();
    for (int b = 0; b < NSTAGE; b++) {
        g->setupBoss(b);
        for (int i = 0; i < (int)g->boss.phases.size(); i++) if (g->boss.phases[i].card) v.push_back({ b, i, cardId(b, i), g->boss.name, g->boss.phases[i].card, g->boss.phases[i].bonus });
    }
    delete g;
    return v;
}
