// ui.h - everything the player sees: the world pass (layer 0, HDR + bloom) and the interface (layer 1, crisp).
#pragma once
#include "game.h"

Look Game::look(bool flame) const {
    Look L; L.wings = lvl(U_WINGS); L.engine = lvl(U_ENGINE); L.armor = lvl(U_ARMOR); L.flame = flame; L.warp = warping && st == ST_FLY; L.time = time;
    L.crown = sv.won != 0; L.blink = blinkT < 0 ? 1.0f : 0.0f; L.scream = scream;
    float sp = len(vel);
    if (st == ST_FLY || st == ST_RESULT) {
        L.helmet = pos.y > ATM * .8f; L.flail = onGround ? .35f : sat(1 - (sp - 10) / 30); if (thrusting || warping) L.flail *= .3f;
        L.thrustPose = thrusting ? .55f : 0.0f; L.flameK = 1;
    }
    return L;
}

void Game::panel(Batch& b, float x, float y, float w, float h, float r, float a) {
    b.softRect(x, y + 5, w, h, r, 22, hexc(0x000000, .32f * a));
    b.rrectG(x, y, w, h, r, C4(.10f, .12f, .20f, a), C4(.04f, .05f, .09f, a));
    b.rrectG(x + 2, y + 2, w - 4, h * .42f, tmax(0.0f, r - 2), hexc(0xffffff, .07f * a), hexc(0xffffff, 0));
    b.rrectLine(x, y, w, h, r, 1.5f, hexc(0xffffff, .14f * a));
}

// ================================================================ world (layer 0)
void Game::drawWorld(Batch& b) {
    const View& v = vw;
    drawScenery(b, v, tmax(cam.y, 1.0f), time, immortal());
    float x0 = cam.x - VW * .5f / vw.scale, x1 = cam.x + VW * .5f / vw.scale, y0 = cam.y - VH * .5f / vw.scale, y1 = cam.y + VH * .5f / vw.scale;
    float gy = toS(V2(0, 0)).y;
    if (gy < VH + 60) {
        // cybertrucks (bounce pads)
        if (vw.scale > 1.2f) {
            int k0 = tmax(0, (int)floorf((x0 - 150) / 260) - 1), k1 = (int)floorf((x1 - 150) / 260) + 1;
            for (int k = k0; k <= k1; k++) {
                float tx = truckX(k); if (tx > OCEAN_X) break; const Col OL = hexc(0x0b0c12); float s = vw.scale;
                v2 p[6] = { toS(V2(tx - 3.2f, .5f)), toS(V2(tx + 3.2f, .5f)), toS(V2(tx + 3.2f, 1.3f)), toS(V2(tx - .3f, 2.3f)), toS(V2(tx - 3.2f, 1.5f)), toS(V2(tx - 3.2f, .5f)) };
                v2 c = toS(V2(tx, 1.2f)); v2 q[6]; for (int i = 0; i < 6; i++) q[i] = p[i] + norm(p[i] - c) * tmax(1.5f, s * .1f);
                b.fan(q, 6, OL); b.fan(p, 6, hexc(0xb4bcc6)); b.tri(p[3], p[2], toS(V2(tx + 1.4f, 1.55f)), hexc(0xd8dee6)); b.line(toS(V2(tx - 2.6f, 1.6f)), toS(V2(tx - .4f, 2.1f)), tmax(1.5f, .25f * s), hexc(0x30343a));
                b.line(toS(V2(tx + 2.9f, 1.15f)), toS(V2(tx + 3.2f, 1.15f)), tmax(1.5f, .12f * s), C4(3, 3, 3, 1));
                b.circle(toS(V2(tx - 2, .45f)), .5f * s, OL); b.circle(toS(V2(tx + 2, .45f)), .5f * s, OL); b.circle(toS(V2(tx - 2, .45f)), .25f * s, hexc(0x5a5f66)); b.circle(toS(V2(tx + 2, .45f)), .25f * s, hexc(0x5a5f66));
            }
        }
        // distance posts
        static const float steps[] = { 10, 25, 50, 100, 250, 500, 1000, 2500, 5000, 10000, 25000, 50000, 100000, 250000, 500000, 1e6f, 2.5e6f, 5e6f };
        float stp = 1e7f; for (float s : steps) if (s * vw.scale >= 160) { stp = s; break; }
        for (float mx = floorf(tmax(x0, 0.0f) / stp) * stp; mx < x1 + stp; mx += stp) {
            if (mx <= 0) continue; v2 s = toS(V2(mx, 0)); float ph = tmax(30.0f, 3 * vw.scale);
            b.rect(s.x - 2, s.y - ph, 4, ph, hexc(0x4a3a2a)); b.rrect(s.x - 44, s.y - ph - 26, 88, 26, 6, hexc(0x0b0c12)); b.rrect(s.x - 42, s.y - ph - 24, 84, 22, 5, hexc(0xf4efe2));
            b.P(s.x, s.y - ph - 18, 12, fmtDist(mx), hexc(0x302418), 1);
        }
        // career signs on the road
        for (int i = 0; i < NMILE; i++) if (MILES[i].kind == 0) {
            v2 s = toS(V2(MILES[i].need, 0)); if (s.x < -200 || s.x > VW + 200) continue; bool got = sv.mile[i] != 0; float ph = tmax(64.0f, 7 * vw.scale);
            b.rect(s.x - 3, s.y - ph, 6, ph, hexc(0x333333));
            b.rrect(s.x - 84, s.y - ph - 56, 168, 56, 8, hexc(0x0b0c12)); b.rrectG(s.x - 81, s.y - ph - 53, 162, 50, 6, got ? hexc(0x3a4050) : hexc(0x2050a8), got ? hexc(0x22262e) : hexc(0x123070));
            b.P(s.x, s.y - ph - 46, 12, MILES[i].year, got ? GREY : hdr(GOLD, 1.3f), 1); b.H(s.x, s.y - ph - 28, 17, MILES[i].title, WHITE, 1);
        }
        // best-distance flag
        if (sv.bestDist > 20) { v2 s = toS(V2(sv.bestDist, 0)); if (s.x > -50 && s.x < VW + 50) { float ph = tmax(44.0f, 5 * vw.scale); float wv = sinf(time * 5) * 4;
            b.rect(s.x - 2, s.y - ph, 4, ph, hexc(0x222222)); b.tri(V2(s.x + 2, s.y - ph), V2(s.x + 42, s.y - ph + 10 + wv), V2(s.x + 2, s.y - ph + 22), hexc(0xe02a2a)); b.H(s.x + 6, s.y - ph - 18, 13, "BEST", WHITE); } }
    }
    // altitude milestone lines
    for (int i = 0; i < NMILE; i++) if (MILES[i].kind == 1 && MILES[i].need < 30000) {
        float y = toS(V2(0, MILES[i].need)).y; if (y < -20 || y > VH + 20) continue; bool got = sv.mile[i] != 0;
        for (float x = fmodf(-cam.x * vw.scale, 40.0f) - 40; x < VW; x += 40) b.rect(x, y - 1, 22, 2, got ? hexc(0xffffff, .22f) : C4(2.0f, 1.6f, .4f, .7f));
        b.H(16, y - 24, 15, fmt("%s  %s  -  %s", MILES[i].year, MILES[i].title, fmtDist(MILES[i].need).c_str()), got ? hexc(0xffffff, .5f) : GOLD);
    }
    // launch site
    if (st == ST_SHOP || st == ST_AIM || st == ST_TITLE || st == ST_INTRO || ((st == ST_FLY || st == ST_RESULT) && x0 < 60))
        drawLauncher(b, vw, lvl(U_LAUNCH), pivot(), aimAng, railLen(), time, st == ST_AIM ? power : 0.0f);
    // clouds behind
    auto cloud = [&](const Obj& o, float alpha) {
        v2 s = toS(o.p); float R = o.r * vw.scale; if (b.off(s, R * 2.5f)) return; float a = (1 - smooth01((o.p.y - 2200) / 700)) * alpha;
        for (int i = 0; i < 6; i++) { u32 h = hash32(o.h + i); v2 off = V2((h01(h) - .5f) * 2.4f, (h01(hash32(h)) - .5f) * .6f) * R; b.circle(s + off + V2(0, R * .16f), R * (.45f + .3f * h01(hash32(h + 1))), C4(.74f, .80f, .9f, .9f * a)); }
        for (int i = 0; i < 6; i++) { u32 h = hash32(o.h + i); v2 off = V2((h01(h) - .5f) * 2.4f, (h01(hash32(h)) - .5f) * .6f) * R; b.circle(s + off, R * (.42f + .3f * h01(hash32(h + 1))), C4(1.05f, 1.05f, 1.08f, .95f * a)); }
    };
    eachObj(x0, y0, x1, y1, 4, 4, 3, [&](const Obj& o) { if (o.h & 3) cloud(o, 1); });
    if (st == ST_FLY || st == ST_RESULT) eachObj(x0, y0, x1, y1, 0, 3, 2.5f, [&](const Obj& o) { drawObj(b, vw, o, time); });
    // magnet aura
    if (st == ST_FLY && lvl(U_MAGNET) > 0) { v2 s = toS(pos); float r = val(U_MAGNET); b.ringSoft(s, r * (.92f + .08f * sinf(time * 4)), 10, C4(.4f, .9f, 1.6f, .18f)); }
    // trail ribbon
    if ((st == ST_FLY || st == ST_RESULT) && trail.size() > 2) {
        float sp = len(vel); Col tc = thrusting ? C4(2.4f, 1.2f, .4f, .5f) : warping ? C4(2.4f, 1.8f, .6f, .6f) : C4(1.2f, 1.3f, 1.5f, .3f * sat(sp / 60));
        for (size_t i = 1; i < trail.size(); i++) { float t0 = (i - 1) / (float)trail.size(), t1 = i / (float)trail.size(); b.lineG(toS(trail[i - 1]), toS(trail[i]), 2 + 10 * t1, fade(tc, t0 * t0), fade(tc, t1 * t1)); }
        if (!trail.empty()) b.lineG(toS(trail.back()), toS(pos), 12, tc, tc);
    }
    // particles
    for (const Particle& q : parts) {
        float t = 1 - q.life / q.max; Col c = mixc(q.c0, q.c1, t); v2 s = toS(q.p); if (b.off(s, q.size + 40)) continue;
        if (q.kind == 0) b.circle(s, q.size, c);
        else if (q.kind == 1) { v2 sv2 = V2(q.v.x, -q.v.y) * vw.scale; float l = tmin(40.0f, len(sv2) * .04f + 2); b.line(s, s - norm(sv2) * l, q.size * .5f, c); }
        else if (q.kind == 2) { v2 ax = dir(q.rot) * q.size, ay = perp(ax) * .6f; b.quad(s - ax - ay, s + ax - ay, s + ax + ay, s - ax + ay, c); }
        else b.ring(s, q.size, tmax(1.5f, 10 * (1 - t)), c);
    }
    // the man
    if (st == ST_SHOP || st == ST_AIM) { Look L = look(false); L.flail = 0; drawElon(b, toS(launchTip()), aimAng, playerK(), L); }
    if (st == ST_FLY || st == ST_RESULT) drawElon(b, toS(pos), ang, playerK(), look(thrusting));
    if (st == ST_TITLE) { Look L = look(true); L.engine = tmax(2, L.engine); L.wings = tmax(3, L.wings); v2 s = V2(VW * .5f + 120 * sinf(time * .5f), VH * .62f + 24 * sinf(time * 1.3f)); drawElon(b, s, .12f * sinf(time * 1.3f) + .1f, 46, L); }
    // clouds in front
    eachObj(x0, y0, x1, y1, 4, 4, 3, [&](const Obj& o) { if (!(o.h & 3)) cloud(o, .75f); });
    // speed streaks and warp
    if (st == ST_FLY) {
        float sp = len(vel), alt = pos.y; v2 vd = norm(vel); v2 sd = V2(vd.x, -vd.y);
        float a = sat((sp - 40) / 160) * (1 - sat((alt - ATM * .7f) / (ATM * .3f)));
        if (a > 0) for (int i = 0; i < 26; i++) { u32 h = hash3(i, (u32)(time * 12), 9); v2 p = V2(h01(h) * VW, h01(hash32(h)) * VH); float l = 40 + 160 * h01(hash32(h + 1)) * sat(sp / 400); b.lineG(p, p - sd * l, 1.6f, fade(WHITE, 0), C4(1, 1, 1, .3f * a)); }
        if (warping) for (int i = 0; i < 50; i++) { u32 h = hash3(i, (u32)(time * 30), 5); v2 p = V2(h01(h) * VW, h01(hash32(h)) * VH); float l = 80 + 260 * h01(hash32(h + 1)); b.lineG(p, p - sd * l, 2.2f, C4(2.5f, 2, 1, 0), C4(2.5f, 2, 1, .5f)); }
    }
}

// ================================================================ HUD (layer 1)
static void arcBar(Batch& b, v2 c, float r, float th, float a0, float a1, float f, Col bg, Col fg) {
    b.arc(c, r, th, a0, a1, bg); if (f > .002f) b.arc(c, r, th, a0, a0 + (a1 - a0) * sat(f), fg);
}
void Game::drawHud(Batch& b) {
    float sp = len(vel);
    panel(b, 16, 16, 300, 156);
    const char* lab[4] = { "DISTANCE", "ALTITUDE", "TOP SPEED", "THIS RUN" };
    std::string val4[4] = { fmtDist(tmax(pos.x, 0.0f)), fmtDist(pos.y), commas(maxSpeed) + " m/s", fmtMoney(maxDist * .5 + maxAlt + runCoins + runBonus + runFlips * 15.0 + skips * 10.0 - runFines) };
    for (int i = 0; i < 4; i++) { float y = 30 + i * 35.0f; b.P(32, y + 5, 12, lab[i], GREY); b.H(300, y, 22, val4[i], i == 3 ? GOLD : WHITE, 2); }
    // speed gauge
    v2 c = V2(118, VH - 112); float R = 84, a0 = PI * .75f, a1 = PI * 2.25f;
    b.circleG(c, R + 22, hexc(0x0e1220, .85f), hexc(0x05070c, .7f)); b.ring(c, R + 22, 1.5f, hexc(0xffffff, .15f));
    float f = log10f(1 + sp) / 6.0f;
    arcBar(b, c, R, 12, a0, a1, f, hexc(0xffffff, .08f), mixc(hexc(0x40e0ff), hexc(0xff4060), sat(f * 1.3f)));
    static const char* tl[6] = { "1", "10", "100", "1K", "10K", "100K" };
    for (int i = 0; i <= 6; i++) { float a = a0 + (a1 - a0) * i / 6.0f; b.line(c + dir(a) * (R - 16), c + dir(a) * (R - 22), 2, hexc(0xffffff, .5f)); if (i < 6) b.P(c.x + cosf(a) * (R - 34), c.y + sinf(a) * (R - 34) - 4, 9, tl[i], hexc(0xffffff, .45f), 1); }
    float an = a0 + (a1 - a0) * sat(f); b.lineG(c, c + dir(an) * (R - 6), 3, hexc(0xff4040, .2f), hexc(0xff6060)); b.circle(c, 6, hexc(0xdddddd));
    b.H(c.x, c.y + 20, 22, commas(sp), WHITE, 1); b.P(c.x, c.y + 44, 10, pos.y < ATM ? fmt("M/S  -  MACH %.1f", sp / MACH) : std::string("M/S"), GREY, 1);
    if (fuelMax > 0) { arcBar(b, c, R + 14, 6, a0, a1, fuel / fuelMax, hexc(0xffffff, .06f), fuel > 0 ? hexc(0xff9a30) : hexc(0x553322)); b.P(c.x - R - 4, c.y + R * .72f, 10, fuel > 0 ? "FUEL" : "EMPTY", hexc(0xff9a30), 1); }
    if (lifeUsed > 0 || pos.y > ATM * .8f) {
        if (lifeMax > 0) { float lf = 1 - lifeUsed / lifeMax; arcBar(b, c, R + 22, 5, a0, a1, lf, hexc(0xffffff, .06f), lf < .25f ? (fmodf(time, .4f) < .2f ? RED : hexc(0x801010)) : GREEN); b.P(c.x + R + 6, c.y + R * .72f, 10, fmt("AGE %d", (int)(30 + lifeUsed * (70 / lifeMax))), GREEN, 1); }
        else { arcBar(b, c, R + 22, 5, a0, a1, 1, hexc(0xffffff, .06f), GOLD); b.P(c.x + R + 6, c.y + R * .72f, 10, "IMMORTAL", GOLD, 1); }
    }
    if (warping) b.H(c.x + R + 40, c.y - 10, 18, "REALITY DISTORTING", GOLD);
    // altitude ladder
    float lx = VW - 44, ly0 = 70, ly1 = VH - 70, top = log10f(1 + THRONE);
    auto LY = [&](float a) { return ly1 - (ly1 - ly0) * log10f(1 + tmax(a, 0.0f)) / top; };
    b.rrect(lx - 4, ly0 - 6, 8, ly1 - ly0 + 12, 4, hexc(0x000000, .4f)); b.rectV(lx - 2, ly0, 4, LY(ATM) - ly0, hexc(0x8a60ff, .6f), hexc(0x203060, .6f)); b.rectV(lx - 2, LY(ATM), 4, ly1 - LY(ATM), hexc(0x60a0ff, .7f), hexc(0x80d0ff, .7f));
    for (int i = 0; i < NMILE; i++) if (MILES[i].kind == 1) { float yy = LY(MILES[i].need); bool got = sv.mile[i] != 0; b.rect(lx - 9, yy - 1, 18, 2, got ? GREY : GOLD); b.T(lx - 16, yy - 5, 11, MILES[i].tag, got ? GREY : GOLD, 2); }
    if (sv.bestAlt > 1) { float yy = LY(sv.bestAlt); b.rect(lx - 13, yy - 1, 26, 2, RED); }
    { float yy = LY(pos.y); b.tri(V2(lx + 7, yy), V2(lx + 24, yy - 10), V2(lx + 24, yy + 10), WHITE); }
    // combo
    if (combo >= 2) { float p = 1 + .15f * sat(1 - (1.8f - comboT) * 6); b.H(VW * .5f, VH - 92, 30 * p, fmt("COMBO x%d", combo), mixc(GOLD, hexc(0xff60ff), sat(combo / 30.0f)), 1);
        b.rrect(VW * .5f - 80, VH - 50, 160, 6, 3, hexc(0x000000, .5f)); b.rrect(VW * .5f - 80, VH - 50, 160 * sat(comboT / 1.8f), 6, 3, GOLD); }
    // biome banner
    if (biomeT < 3.2f && biome > 0) { float a = sat(biomeT * 3) * sat((3.2f - biomeT) * 2); float sl = (1 - easeOutCubic(biomeT * 2)) * 60;
        b.P(VW * .5f, VH * .26f - 26, 13, "NOW ENTERING", fade(WHITE, a * .8f), 1); b.H(VW * .5f + sl, VH * .26f, 46, BIOME_NAME[biome], fade(WHITE, a), 1, fade(hexc(0xc8e0ff), a)); }
    if (sv.runs < 4) b.T(VW * .5f, VH - 26, 14, "UP/DOWN tilt    SPACE rocket    B bail out    ESC pause", hexc(0xffffff, .8f), 1);
    if (paused) {
        b.rect(0, 0, VW, VH, hexc(0x000000, .55f)); panel(b, VW * .5f - 220, VH * .5f - 150, 440, 300, 18, .95f);
        b.H(VW * .5f, VH * .5f - 118, 52, "PAUSED", WHITE, 1);
        b.T(VW * .5f, VH * .5f - 20, 20, "ESC  resume", WHITE, 1); b.T(VW * .5f, VH * .5f + 18, 20, "B  bail out and cash in", WHITE, 1); b.T(VW * .5f, VH * .5f + 56, 20, "Q  cash in and quit to title", WHITE, 1);
        b.P(VW * .5f, VH * .5f + 104, 13, "M  music on/off     F11  fullscreen", GREY, 1);
    }
}

void Game::drawFlyers(Batch& b) {
    v2 target = V2(240, 140);
    for (const Flyer& f : flyers) {
        float t = easeOutCubic(f.t); v2 mid = (f.s + target) * .5f + V2(0, -120); v2 p = (f.s * (1 - t) + mid * t) * (1 - t) + (mid * (1 - t) + target * t) * t;
        float r = 8 * (1 - t * .5f); b.circle(p, r + 1.5f, hexc(0x5a3a00)); b.circle(p, r, GOLD); b.circle(p + V2(-r * .3f, -r * .3f), r * .3f, hexc(0xfff6c0));
    }
}

void Game::drawToast(Batch& b) {
    if (toastQ.empty()) return; int m = toastQ[0]; float t = toastT, a = sat(t * 4) * sat((3.8f - t) * 3), e = easeOutBack(t * 2.5f);
    float y = 56;
    if (m >= 0) {
        float w = tmax(560.0f, b.textW(MILES[m].line, 17) + 80), x = VW * .5f - w * .5f;
        b.softRect(x, y, w, 150, 18, 30, hexc(0x000000, .35f * a)); b.rrectG(x, y, w, 150, 18, C4(.12f, .10f, .04f, .9f * a), C4(.05f, .04f, .02f, .9f * a)); b.rrectLine(x, y, w, 150, 18, 2, fade(GOLD, .7f * a));
        b.rrect(VW * .5f - 46, y - 14, 92, 28, 14, fade(GOLD, a)); b.H(VW * .5f, y - 7, 15, MILES[m].year, fade(hexc(0x2a1a00), a), 1, C4(-1, 0, 0, 0), CLEAR, 0);
        b.H(VW * .5f, y + 28, 48 * e, MILES[m].title, fade(WHITE, a), 1, fade(GOLD, a));
        b.T(VW * .5f, y + 90, 17, MILES[m].line, fade(hexc(0xeee6d0), a), 1);
        if (MILES[m].bonus > 0) b.T(VW * .5f, y + 118, 15, "career bonus +" + fmtMoney(MILES[m].bonus), fade(GREEN, a), 1);
    } else {
        float w = 760, x = VW * .5f - w * .5f;
        b.rrectG(x, y, w, 120, 18, C4(.3f, .02f, .02f, .9f * a), C4(.1f, 0, 0, .9f * a)); b.rrectLine(x, y, w, 120, 18, 2, fade(RED, a));
        b.H(VW * .5f, y + 22, 40, "THE THRONE REJECTS MORTALS", fade(RED, a), 1); b.T(VW * .5f, y + 78, 18, "Only a MIND UPLOAD may rule forever. Buy it under LIFESPAN.", fade(WHITE, a), 1);
    }
}

void Game::drawQuip(Batch& b) {
    if (quipT > 2.2f || quip.empty()) return;
    float a = sat(quipT * 8) * sat((2.2f - quipT) * 4), e = easeOutBack(quipT * 5);
    v2 s = toS(st == ST_AIM || st == ST_SHOP ? launchTip() : pos) + V2(40, -playerK() * 2.2f); float w = b.textW(quip.c_str(), 16) + 28, h = 34;
    s.x = clampf(s.x, 20, VW - w - 20); s.y = clampf(s.y, 80, VH - 80);
    float sc = e; float cx = s.x + w * .5f, cy = s.y + h * .5f; float W = w * sc, Hh = h * sc;
    b.tri(V2(cx - 16 * sc, cy + Hh * .4f), V2(cx - 2 * sc, cy + Hh * .4f), V2(cx - 26 * sc, cy + Hh * .5f + 14 * sc), fade(WHITE, a));
    b.rrect(cx - W * .5f, cy - Hh * .5f, W, Hh, 12 * sc, fade(WHITE, a)); b.rrectLine(cx - W * .5f, cy - Hh * .5f, W, Hh, 12 * sc, 2, fade(hexc(0x0b0c12), a));
    if (sc > .6f) b.H(cx, cy - 6 * sc, 16 * sc, quip, fade(hexc(0x101018), a), 1);
}

// ================================================================ screens
void Game::drawTitle(Batch& b) {
    float t = time;
    b.rectV(0, 0, VW, VH * .5f, hexc(0x000814, .35f), hexc(0x000814, 0));
    b.rectV(0, VH * .6f, VW, VH * .4f, hexc(0x000814, 0), hexc(0x000814, .55f));
    float pulse = 1 + .02f * sinf(t * 2.4f), e = easeOutBack(stT * 1.2f);
    b.glowText(VW * .5f, 70, 132 * pulse * e, "MUSKISM", hexc(0xffc040, .55f), 1);
    b.H(VW * .5f, 70, 132 * pulse * e, "MUSKISM", hexc(0xfff0a0), 1, hexc(0xe08a10), hexc(0x1a0e00), .05f);
    b.T(VW * .5f, 192, 20, "A LAUNCH GAME ABOUT ONE MAN'S JOURNEY TO IMMORTAL GODHOOD", WHITE, 1);
    b.T(VW * .5f, 222, 15, "From a backpack in Canada to the Throne of the Universe", hexc(0xdde6ff), 1);
    float a = .55f + .45f * sinf(t * 4);
    b.H(VW * .5f, VH - 196, 30, hasSave ? "PRESS SPACE TO CONTINUE YOUR LEGACY" : "PRESS SPACE TO BEGIN", fade(WHITE, a), 1);
    if (hasSave) b.T(VW * .5f, VH - 146, 16, fmt("Net worth %s   -   %d launches   -   %d of %d career milestones", fmtMoney(sv.money).c_str(), sv.runs, milesDone(), NMILE), GOLD, 1);
    b.T(VW * .5f, VH - 54, 13, wipeT > 0 ? "PRESS DELETE AGAIN TO WIPE YOUR SAVE" : "F11 fullscreen    M music    ESC quit    DEL wipe save", wipeT > 0 ? RED : hexc(0xffffff, .7f), 1);
    b.P(VW * .5f, VH - 30, 11, "A parody. Not affiliated with any real billionaire, rocket company or bird.", hexc(0xffffff, .45f), 1);
}

void Game::drawIntro(Batch& b) {
    b.rect(0, 0, VW, VH, hexc(0x02030a, .8f));
    const int N = 5; int p = tmin(introPage, N - 1); float a = sat(introT * 2.5f) * sat((2.6f - introT) * 3);
    b.H(VW * .5f, VH * .44f, p == 0 ? 54.0f : p == 4 ? 72.0f : 30.0f, INTRO[p], fade(p == 4 ? GOLD : WHITE, a), 1);
    for (int i = 0; i < N; i++) b.circle(V2(VW * .5f + (i - 2) * 22, VH * .62f), i == p ? 5.0f : 3.0f, hexc(0xffffff, i == p ? .9f : .3f));
    b.P(VW * .5f, VH - 40, 13, "SPACE next    ESC skip", hexc(0xffffff, .5f), 1);
}

void Game::drawShop(Batch& b, const Input& in) {
    (void)in;
    b.rectV(0, VH * .45f, VW, VH * .55f, hexc(0x03060e, 0), hexc(0x03060e, .8f));
    // top bar
    panel(b, 16, 12, VW - 32, 64, 16);
    b.H(32, 26, 34, "MUSKISM", hexc(0xfff0a0), 0, hexc(0xe08a10));
    b.P(214, 28, 13, fmt("LAUNCH #%d", sv.runs + 1), WHITE); b.P(214, 48, 12, fmt("BEST  %s FAR  -  %s HIGH  -  %s m/s", fmtDist(sv.bestDist).c_str(), fmtDist(sv.bestAlt).c_str(), commas(sv.bestSpeed).c_str()), GREY);
    b.P(VW - 34, 20, 11, "NET WORTH", GREY, 2); b.H(VW - 34, 38, 30, fmtMoney(dispMoney), GREEN, 2);
    // career panel
    float cx0, cy0, cw0, ch0; card(8, cx0, cy0, cw0, ch0);
    float px = cx0, py = 90, pw = cw0, ph = cy0 - 12 - py; panel(b, px, py, pw, ph);
    b.H(px + 16, py + 14, 18, "CAREER", GOLD); b.P(px + pw - 16, py + 18, 12, fmt("%d / %d", milesDone(), NMILE), GREY, 2);
    int next = -1; for (int i = 0; i < NMILE && next < 0; i++) if (!sv.mile[i]) next = i;
    float rowH = (ph - 50) / (float)NMILE, fs = clampf(rowH * .55f, 9, 13);
    for (int i = 0; i < NMILE; i++) {
        float y = py + 44 + i * rowH; bool got = sv.mile[i] != 0;
        if (i == next) b.rrect(px + 6, y - rowH * .25f, pw - 12, rowH, 5, hexc(0xffd040, .14f + .06f * sinf(time * 4)));
        if (got) b.circle(V2(px + 18, y + fs * .35f), 4, GREEN); else b.ring(V2(px + 18, y + fs * .35f), 4, 1.2f, hexc(0xffffff, .3f));
        b.P(px + 30, y, fs, MILES[i].year, got ? GOLD : hexc(0xffffff, .35f));
        b.P(px + 96, y, fs, MILES[i].title, got ? WHITE : i == next ? hexc(0xffffff, .9f) : hexc(0xffffff, .35f));
        std::string req = got ? "DONE" : (MILES[i].kind == 0 ? "go " : "climb ") + fmtDist(MILES[i].need);
        b.P(px + pw - 14, y, fs * .9f, req, got ? GREEN : i == next ? GOLD : hexc(0xffffff, .3f), 2);
    }
    // detail line
    { float x, y, w, h; card(0, x, y, w, h); int s = hover >= 0 ? hover : sel;
      if (s >= 0 && s < U_COUNT) { const UpDef& d = UPS[s]; int l = sv.lvl[s]; std::string tx = l + 1 < d.n ? fmt("%s  -  next: %s", d.what, d.names[l + 1]) : fmt("%s  -  fully upgraded", d.what); b.T(x + 4, y - 26, 15, tx, hexc(0xdde6ff)); }
      else b.T(x + 4, y - 26, 15, "Spend your net worth, then fling yourself at the sky.", hexc(0xdde6ff)); }
    // cards
    for (int i = 0; i < 9; i++) {
        float x, y, w, h; card(i, x, y, w, h); bool s = sel == i, hv = hover == i;
        if (i == 8) {
            float p = .5f + .5f * sinf(time * 5); if (s || hv) b.softRect(x, y, w, h, 16, 26, hexc(0xff4030, .35f + .2f * p));
            b.rrectG(x, y, w, h, 16, mixc(hexc(0xe03a28), hexc(0xff6040), p * (s ? 1.0f : .3f)), hexc(0x8a1010)); b.rrectLine(x, y, w, h, 16, 2, hexc(0xffffff, s ? .8f : .3f));
            b.rrectG(x + 3, y + 3, w - 6, h * .45f, 13, hexc(0xffffff, .25f), hexc(0xffffff, 0));
            b.H(x + w * .5f, y + 30, 46 * (1 + .03f * p), "LAUNCH", WHITE, 1); b.P(x + w * .5f, y + 92, 13, "SPACE", hexc(0xffffff, .8f), 1);
            continue;
        }
        const UpDef& d = UPS[i]; int l = sv.lvl[i]; bool maxed = l + 1 >= d.n; double cost = maxed ? 0 : d.cost[l + 1]; bool can = !maxed && sv.money >= cost;
        float jig = buyFlash[i] < 0 ? sinf(buyFlash[i] * 60) * 6 * -buyFlash[i] / .4f : 0.0f; x += jig;
        float lift = (s || hv) ? -4.0f : 0.0f; y += lift;
        if (s) b.softRect(x, y, w, h, 14, 20, hexc(0xffd040, .3f));
        panel(b, x, y, w, h, 14, .9f);
        if (s) b.rrectLine(x, y, w, h, 14, 2, GOLD);
        drawIcon(b, i, V2(x + 38, y + 40), 26, l, time);
        b.H(x + 74, y + 14, 14, d.cat, can ? GOLD : maxed ? hexc(0xffe080) : hexc(0xffffff, .6f));
        float ns = tmin(14.0f, 14 * (w - 84) / tmax(1.0f, b.textW(d.names[l], 14))); b.P(x + 74, y + 36, ns, d.names[l], WHITE);
        for (int k = 1; k < d.n; k++) b.rrect(x + 74 + (k - 1) * 15, y + 58, 11, 6, 3, k <= l ? GOLD : hexc(0xffffff, .16f));
        b.P(x + w - 12, y + 12, 11, fmt("%d", i + 1), hexc(0xffffff, .3f), 2);
        float bx = x + 10, by = y + h - 40, bw = w - 20, bh = 30;
        if (maxed) { b.rrect(bx, by, bw, bh, 9, hexc(0xffd040, .16f)); b.H(bx + bw * .5f, by + 9, 14, "MAXED", GOLD, 1); }
        else { b.rrectG(bx, by, bw, bh, 9, can ? hexc(0x3ac060) : hexc(0x4a2028), can ? hexc(0x1e7a3a) : hexc(0x2a1016)); b.H(bx + bw * .5f, by + 9, 15, fmtMoney(cost), can ? WHITE : hexc(0xff8080), 1); }
        if (buyFlash[i] > 0) { b.rrect(x, y, w, h, 14, hexc(0xffffff, buyFlash[i] * .5f)); b.H(x + w * .5f, y + h * .5f - 20 - (1 - buyFlash[i]) * 30, 26, "UPGRADED!", fade(GOLD, buyFlash[i]), 1); }
    }
    // confetti
    for (const UiBit& c : confetti) { v2 ax = dir(c.rot) * c.size, ay = perp(ax) * .5f; b.quad(c.p - ax - ay, c.p + ax - ay, c.p + ax + ay, c.p - ax + ay, fade(c.c, sat(c.life * 2))); }
    // news ticker
    b.rect(0, VH - 30, VW, 30, hexc(0x05070c, .92f)); b.rect(0, VH - 30, VW, 1, hexc(0xffffff, .1f));
    { std::string s; for (int k = 0; k < 3; k++) { s += HEADLINES[(headline + k) % NHEAD]; s += "     +++     "; }
      float tw = b.textW(s.c_str(), 13), x = 150 - fmodf(tickerX, tw); b.P(x, VH - 21, 13, s, hexc(0xe8ecf4)); b.P(x + tw, VH - 21, 13, s, hexc(0xe8ecf4)); }
    b.rect(0, VH - 30, 136, 30, hexc(0xc01818)); b.H(68, VH - 22, 14, "BREAKING", WHITE, 1);
}

void Game::drawAim(Batch& b) {
    const UpDef& d = UPS[U_LAUNCH]; int t = lvl(U_LAUNCH);
    b.H(VW * .5f, 30, 34, d.names[t], WHITE, 1); b.T(VW * .5f, 74, 15, fmt("up to %d m/s", (int)d.val[t]), GREY, 1);
    float x = 54, y0 = 170, h = 360; panel(b, x - 10, y0 - 46, 60, h + 92, 14);
    float f = (power - .5f) / .5f; Col pc = mixc(hexc(0x40c040), hexc(0xff3020), f); bool sweet = power > .965f; if (sweet) pc = GOLD;
    b.rrect(x, y0, 40, h, 8, hexc(0x000000, .5f)); b.rrectG(x + 4, y0 + h - 4 - (h - 8) * f, 32, (h - 8) * f, 6, sweet ? hexc(0xfff0a0) : shade(pc, 1.2f), pc);
    b.rect(x - 6, y0 + 4 + (h - 8) * .07f, 52, 2, GOLD); b.P(x + 52, y0 + (h - 8) * .07f - 2, 11, "PERFECT", GOLD);
    b.H(x + 20, y0 - 34, 14, "POWER", WHITE, 1); b.H(x + 20, y0 + h + 12, 16, fmt("%d%%", (int)(power * 100)), sweet ? GOLD : WHITE, 1);
    b.T(x + 80, y0 + h - 20, 15, fmt("ANGLE %d", (int)(aimAng * 180 / PI + .5f)), WHITE);
    b.T(VW * .5f, VH - 56, 18, "UP/DOWN aim    SPACE launch at the top of the bar", WHITE, 1);
}

void Game::drawResult(Batch& b) {
    float w = 660, h = 500, x = (VW - w) * .5f, y = (VH - h) * .5f + 10, t = stT;
    b.rect(0, 0, VW, VH, hexc(0x000000, .4f * sat(t * 3)));
    float e = easeOutBack(t * 3); float yy0 = y + (1 - e) * 60;
    panel(b, x, yy0, w, h, 20, .95f); b.rrectLine(x, yy0, w, h, 20, 2, fade(GOLD, .6f));
    b.H(x + w * .5f, yy0 + 24, 34, endReason, WHITE, 1);
    static const char* lab[6] = { "Distance", "Altitude", "Loot", "Career bonuses", "Stunts", "SEC fines" };
    std::string det[6] = { fmtDist(maxDist), fmtDist(maxAlt), bestComboRun > 1 ? fmt("best combo x%d", bestComboRun) : std::string(""), fmt("%d milestones", (int)newMiles.size()),
                           fmt("%d flips, %d skips", runFlips, skips), "" };
    double total = 0;
    for (int i = 0; i < 6; i++) {
        if (i > tallyRow) break; double v = i < tallyRow ? res[i] : res[i] * sat(tallyT / .55f); total += v;
        float ry = yy0 + 86 + i * 44; float a = i < tallyRow ? 1.0f : sat(tallyT * 8);
        b.T(x + 34, ry, 19, lab[i], fade(WHITE, a)); b.P(x + 250, ry + 4, 13, det[i], fade(GREY, a));
        b.H(x + w - 34, ry - 2, 21, fmtMoney(v), fade(res[i] < 0 ? RED : GREEN, a), 2);
    }
    b.rect(x + 34, yy0 + 356, w - 68, 2, hexc(0xffffff, .25f));
    b.T(x + 34, yy0 + 378, 24, "TOTAL", WHITE); float tp = tallyRow >= 6 ? 1 + .25f * sat(1 - tallyT * 4) : 1.0f;
    b.H(x + w - 34, yy0 + 370, 36 * tp, fmtMoney(tallyRow >= 6 ? resTotal : tmax(0.0, total)), GOLD, 2);
    if (tallyRow >= 6 && (recDist || recAlt || recSpeed)) {
        float s = 1 + 1.5f * (1 - easeOutCubic(tallyT * 4)), a = sat(tallyT * 5); v2 c = V2(x + w - 120, yy0 + 120);
        float rot = -.2f; v2 ax = dir(rot), ay = perp(ax); float hw = 110 * s, hh = 34 * s;
        b.quad(c - ax * hw - ay * hh, c + ax * hw - ay * hh, c + ax * hw + ay * hh, c - ax * hw + ay * hh, hexc(0xd01818, .85f * a));
        b.quad(c - ax * (hw - 5) - ay * (hh - 5), c + ax * (hw - 5) - ay * (hh - 5), c + ax * (hw - 5) + ay * (hh - 5), c - ax * (hw - 5) + ay * (hh - 5), hexc(0xffffff, .9f * a));
        b.quad(c - ax * (hw - 8) - ay * (hh - 8), c + ax * (hw - 8) - ay * (hh - 8), c + ax * (hw - 8) + ay * (hh - 8), c - ax * (hw - 8) + ay * (hh - 8), hexc(0xd01818, .95f * a));
        b.H(c.x, c.y - 13 * s, 26 * s, "NEW RECORD", fade(WHITE, a), 1);
        std::string what = recDist ? "FARTHEST EVER" : recAlt ? "HIGHEST EVER" : "FASTEST EVER"; b.T(x + w - 120, yy0 + 166, 13, what, fade(hexc(0xffc0c0), a), 1);
    }
    if (tallyRow >= 6 && tallyT > .4f) { float a = .55f + .45f * sinf(time * 4); b.T(x + w * .5f, yy0 + h - 40, 16, "SPACE to go shopping", fade(WHITE, a), 1); }
    else b.P(x + w * .5f, yy0 + h - 36, 12, "hold SPACE to count faster", hexc(0xffffff, .4f), 1);
}

void Game::drawWin(Batch& b) {
    float t = stT;
    // world layer: throne, rays, the man, fireworks
    b.layer(0);
    v2 c = V2(VW * .5f, VH * .58f + (1 - easeOutCubic(t * .4f)) * 200);
    for (int i = 0; i < 28; i++) { float a = time * .12f + i * PI / 14; b.tri3(c, c + dir(a) * VW, c + dir(a + .06f) * VW, C4(1.6f, 1.3f, .6f, .14f), C4(1, .8f, .3f, 0), C4(1, .8f, .3f, 0)); }
    drawThrone(b, c, 150, time);
    Look L; L.wings = lvl(U_WINGS); L.armor = lvl(U_ARMOR); L.engine = lvl(U_ENGINE); L.crown = true; L.time = time; L.blink = blinkT < 0 ? 1.0f : 0.0f;
    drawElon(b, c + V2(0, -50), PI * .5f, 62, L);
    for (const UiBit& f : confetti) { float a = sat(f.life * 1.5f); b.circle(f.p, f.size, C4(f.c.r * 3, f.c.g * 3, f.c.b * 3, a)); b.lineG(f.p, f.p - f.v * .05f, f.size, C4(f.c.r * 2, f.c.g * 2, f.c.b * 2, 0), C4(f.c.r * 2, f.c.g * 2, f.c.b * 2, a * .6f)); }
    b.layer(1);
    b.rectV(0, 0, VW, 220, hexc(0x000000, .55f), hexc(0x000000, 0));
    float a = sat(t * .7f);
    b.T(VW * .5f, 30, 22, "ALL HAIL", fade(WHITE, a), 1);
    b.glowText(VW * .5f, 62, 60 * easeOutBack(t * .6f), "THE ETERNAL TECHNOKING", fade(hexc(0xffc040), .5f * a), 1);
    b.H(VW * .5f, 62, 60 * easeOutBack(t * .6f), "THE ETERNAL TECHNOKING", fade(hexc(0xfff0a0), a), 1, fade(hexc(0xe08a10), a));
    b.T(VW * .5f, 138, 18, "IMMORTAL LEADER OF THE UNIVERSE", fade(WHITE, a), 1);
    // credits
    if (t > 5) {
        float cy = VH + 20 - (t - 5) * 42;
        for (int i = 0; i < NCREDITS; i++) { float yy = cy + i * 34; if (yy < 170 || yy > VH + 30) continue; float fa = sat((yy - 170) / 60) * sat((VH + 30 - yy) / 60);
            bool head = i == 0 || !strcmp(CREDITS[i], "SPECIAL THANKS") || i == NCREDITS - 1;
            if (head) b.H(VW * .5f, yy, 26, CREDITS[i], fade(GOLD, fa), 1); else b.T(VW * .5f, yy, 17, CREDITS[i], fade(hexc(0xe8ecff), fa), 1); }
    }
    b.T(VW * .5f, VH - 54, 14, fmt("%d launches   -   lifetime earnings %s   -   %d flips", sv.runs, fmtMoney(sv.earned).c_str(), sv.flips), fade(hexc(0xdde6ff), sat((t - 2) * 1.5f)), 1);
    if (t > 4 && fmodf(t, 1) < .75f) b.T(VW * .5f, VH - 28, 15, "SPACE to keep flinging yourself anyway", WHITE, 1);
}

// ================================================================ the frame
void Game::frame(float dt, Input& in, Batch& b, PC16& sky, PC16& post) {
    VW = b.VW; VH = b.VH; time += dt; stT += dt;
    shake = tmax(0.0f, shake - dt * 2.0f); float sh = shake * shake * 14; shakeOff = V2(rng.r(-sh, sh), rng.r(-sh, sh));
    if (in.pressed['M'] && au) au->music = au->music > 0 ? 0.0f : 1.0f;
    if (au) {
        int md = MOOD_SHOP;
        if (st == ST_TITLE || st == ST_INTRO) md = MOOD_SPACE; else if (st == ST_FLY) md = pos.y > ATM ? MOOD_SPACE : MOOD_FLIGHT; else if (st == ST_WIN) md = MOOD_WIN;
        if (paused) md = MOOD_SHOP;
        au->mood = md;
        if (st != ST_FLY || paused) { au->wind = st == ST_TITLE ? .25f : 0.0f; au->rocket = 0; au->warp = 0; }
    }
    switch (st) {
    case ST_TITLE: updTitle(dt, in); break;
    case ST_INTRO: updIntro(dt, in); break;
    case ST_SHOP: updShop(dt, in); break;
    case ST_AIM: updAim(dt, in); break;
    case ST_FLY: updFly(dt, in); break;
    case ST_RESULT: updResult(dt, in); break;
    case ST_WIN: updWin(dt, in); cam = V2(0, THRONE); scale = 1; break;
    }
    updFx(dt);
    vw.cam = cam; vw.scale = scale * (1 + zoomPunch); vw.VW = VW; vw.VH = VH; vw.time = time; vw.shake = shakeOff;
    b.layer(0);
    if (st != ST_WIN) drawWorld(b);
    if (st == ST_AIM) {   // trajectory preview
        v2 p = launchTip(), v = dir(aimAng) * (val(U_LAUNCH) * power * (power > .965f ? 1.12f : 1.0f));
        for (int i = 0; i < 46; i++) { for (int k = 0; k < 6; k++) { v.y -= G0 * .02f; p += v * .02f; } if (p.y < 0) break; float a = 1 - i / 46.0f; b.circle(toS(p), 3.5f * a + 1, C4(1.6f, 1.5f, 1.2f, .6f * a)); }
    }
    b.layer(1);
    switch (st) {
    case ST_TITLE: drawTitle(b); break;
    case ST_INTRO: drawIntro(b); break;
    case ST_SHOP: drawShop(b, in); break;
    case ST_AIM: drawAim(b); break;
    case ST_FLY: drawHud(b); break;
    case ST_RESULT: drawResult(b); break;
    case ST_WIN: drawWin(b); break;
    }
    if (st == ST_FLY || st == ST_RESULT) { drawToast(b); drawFlyers(b); }
    if (st == ST_FLY || st == ST_AIM || st == ST_RESULT) drawQuip(b);
    for (const Popup& p : pops) { float a = sat((1.5f - p.t) * 3), e = easeOutBack(p.t * 4); b.H(p.s.x, p.s.y, p.size * e, p.txt, fade(p.c, a), 1); }
    // push constants
    float sp = len(vel);
    memset(&sky, 0, sizeof sky); memset(&post, 0, sizeof post);
    sky.v[0] = VW; sky.v[1] = VH; sky.v[2] = time; sky.v[3] = tmax(cam.y, 1.0f);
    sky.v[4] = cam.x; sky.v[5] = cam.y; sky.v[6] = vw.scale; sky.v[7] = warping && st == ST_FLY ? 1.0f : 0.0f;
    sky.v[8] = VW * .8f; sky.v[9] = VH * .2f; sky.v[10] = VH * .5f + shakeOff.y;
    post.v[0] = VW; post.v[1] = VH; post.v[2] = time; post.v[3] = .6f;
    post.v[4] = flashC.r; post.v[5] = flashC.g; post.v[6] = flashC.b; post.v[7] = flash;
    float zb = st == ST_FLY ? sat((sp - 80) / 700) * .05f + (warping ? .04f : 0.0f) : 0.0f;
    post.v[8] = aberr + (warping && st == ST_FLY ? .006f : 0.0f); post.v[9] = .4f; post.v[10] = .028f; post.v[11] = zb + zoomPunch * .25f;
    post.v[12] = paused ? .25f : 1.1f; post.v[13] = 1.06f; post.v[14] = 1.0f;
}
