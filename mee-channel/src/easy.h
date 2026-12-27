// easy.h - easy mode: hold the button and the work goes on by itself. Part of Game (game.h).
//
// Nothing gets stronger. The arms pull as they would for somebody with a steady hand, and the strokes go where such a person
// would put them: the best of what the wood in front of you offers, tried dry first. Where to stand and when to walk round is up to you.
#pragma once

// how far out from the middle the first wood sits, along a level line into the trunk from side o
static inline float ezDepth(const CutTree& t, vec3 o, vec3 e, float lat, float y) { const float R = t.half * 1.42f, h = t.raycast(o * R + e * lat + V(0, y, 0), -o, R * 2); return h < 0 ? 1e9f : R - h; }

// the next stroke of the axe into a standing tree: ezAim and ezTilt. False if there is nothing more to do from here
inline bool Game::ezPlan(Live* l) {
    CutTree& t = l->t; if (t.state != CutTree::STAND || t.tilt() > 0.14f) return false; const float D = t.d.D, R = D * 0.5f; t.bitW = tool == T_AXE ? 0.062f : 0.045f;
    const vec3 q = pos - t.base, o = norm(V(q.x, 0, q.z)), e = V(-o.z, 0, o.x); const float ang = atan2f(o.z, o.x), E = tool == T_AXE ? 110.0f : 48.0f, hd = setHand ? -1.0f : 1.0f; const bool begun = t.areaLeft < 0.97f; aimF = -o; down = false;
    if (l->ezY <= 0) l->ezY = begun ? t.cutY : clampf(hoverP.y - t.base.y - 0.03f, 0.45f, 1.15f); if (l->ezA > 8) l->ezA = begun && ezDepth(t, o, e, 0, t.cutY) > R * 0.85f ? ang + PI : ang;
    // the first side goes a bit past the middle, further if the weight hangs the other way. Everything after that is the back, a little higher
    const bool bk = fabsf(wrapPi(ang - l->ezA)) > 75 * DEG; const float y0 = l->ezY + (bk ? 0.06f * R : 0), lim = bk || D < 0.14f ? -R : clampf(t.d.leanX * o.x + t.d.leanZ * o.z - 0.35f * R, -0.55f * R, 0.0f), high = tmin(1.1f, (bk ? 0.40f : 0.62f) * D + 0.06f), hw = t.bitW, st = hw * 0.9f;
    static const float AL[3] = { 45 * DEG, 0, 30 * DEG }; auto dirOf = [&](float al) { vec3 v, h; frameOf(al, v, h); return v; }; const vec3 dr[3] = { dirOf(AL[0]), dirOf(AL[1]), dirOf(AL[2]) }; auto dry = [&](float d, float lat, float y, int a) { return t.strike(o * d + e * lat + V(0, y, 0), dr[a], E, sharp, true, (int)hd, sw.haft); };
    auto take = [&](float d, float lat, float y, int a) { const vec3 p = t.base + o * d + e * lat + V(0, y, 0); ezSame = len(p - ezLast[0]) < 2e-3f || len(p - ezLast[1]) < 2e-3f ? ezSame + 1 : 0; ezLast[1] = ezLast[0]; ezLast[0] = p; ezAim = p; ezTilt = AL[a]; if (ezSame > 7) { say("IT WON'T GO ANY FURTHER FROM HERE. STEP ROUND A LITTLE.", 4); return false; } return true; };
    if (ezPair) { ezPair = false; const float d = ezDepth(t, o, e, ezL, ezH); if (d < 1e8f && d > lim) return take(d, ezL, ezH, 1); }   // the level cut that goes with the slanted one
    // where the bottom of the cut sticks out furthest: that goes first, so it stays a straight line
    const int nl = tmax(1, (int)ceilf(tmin(R * 0.95f, 1.0f) / st)), nh = clampi((int)(high / 0.045f) + 1, 5, 26); auto row = [&](int h) { return y0 + high * h / (nh - 1.0f); }; float front = -1e9f, best = -1e9f; int lc = 0, hc = 0; for (int i = -nl; i <= nl; i++) for (int h = 0; h < 3; h++) { const float d = ezDepth(t, o, e, i * st, y0 + (h == 2 ? -0.03f : h * 0.03f)); if (d > 1e8f) continue; front = tmax(front, d); const float v = d - fabsf(i * st) * 0.02f - h * 0.002f; if (v > best) { best = v; lc = i; hc = h; } }
    struct Spot { float d; int l, h; }; std::vector<Spot> spots; float bv = 0, bd = 0; int bl = 0, bh = 0, ba = 0; const int a0 = clampi(lc - 4, -nl, nl), a1 = clampi(lc + 4, -nl, nl);
    for (int i = a0; i <= a1; i++) for (int h = 0; h < nh; h++) { const float d = ezDepth(t, o, e, i * st, row(h)); if (d > 1e8f || d < lim) continue; spots.push_back({ d, i, h }); for (int a = 0; a < 3; a++) { const Strike s = dry(d, i * st, row(h), a); if (!s.hit || s.glance || s.haft || s.p.y + s.depth * dr[a].y < y0 - 0.05f) continue; const float v = s.vol * expf(-tmax(0.0f, front - d) / (0.22f * R)); if (v > bv) { bv = v; bd = d; bl = i; bh = h; ba = a; } } }
    if (bv > 0.00008f * tmin(1.0f, D / 0.2f)) return take(bd, bl * st, row(bh), ba);
    if (front <= lim + 0.004f) { say(bk ? "NOTHING LEFT TO CUT ON THIS SIDE. STEP ROUND, OR PUSH." : "DEEP ENOUGH HERE. WALK ROUND AND CUT THE BACK.", 5); return false; }
    // nothing loose to take: open a fresh pair of cuts, a slanted one and a level one that meets it
    const float gap = tmin(0.045f, D * 0.35f); auto room = [&](float d, float lat, float y, float& d2) { d2 = ezDepth(t, o, e, lat, y + gap); if (d2 > 1e8f) d2 = d; auto good = [](const Strike& s) { return s.hit && !s.haft && !s.glance && s.depth > 0.006f && s.depth < 0.14f; }; return good(dry(d, lat, y, 1)) && good(dry(d2, lat, y + gap, 0)); };
    float d = best, d2 = 0, lat = lc * st, y = y0 + (hc == 2 ? -0.03f : hc * 0.03f); d = ezDepth(t, o, e, lat, y); bool ok = room(d, lat, y, d2); if (!ok) { std::sort(spots.begin(), spots.end(), [](const Spot& a, const Spot& b) { return a.d > b.d; }); for (const Spot& s : spots) if (s.d > lim + 0.004f && room(s.d, s.l * st, row(s.h), d2)) { ok = true; d = s.d; lat = s.l * st; y = row(s.h); break; } }
    if (!ok) { // no pair fits either, mostly because little is left: then whatever bites deepest, chip or not. Cut fibers don't hold
        float bs = 0.004f, by = 0; for (int i = -nl; i <= nl; i++) for (int h = -2; h < nh; h++) { const float yy = h < 0 ? y0 + h * 0.025f : row(h), q = ezDepth(t, o, e, i * st, yy); if (q > 1e8f || q < lim) continue; for (int a = 0; a < 3; a++) { const Strike s = dry(q, i * st, yy, a); if (!s.hit || s.haft || s.glance) continue; const vec3 p = t.base + o * q + e * (i * st) + V(0, yy, 0); const float v = s.depth * (len(p - ezLast[0]) < 0.012f || len(p - ezLast[1]) < 0.012f ? 0.4f : 1.0f); if (v > bs) { bs = v; bd = q; bl = i; by = yy; ba = a; ok = true; } } }
        if (ok) return take(bd, bl * st, by, ba); say("NO ROOM FOR THE HANDLE HERE. STEP ROUND A LITTLE.", 4); return false; } ezPair = true; ezL = lat; ezH = y; return take(d2, lat, y + gap, 0);
}
// the button went down and the axe came up
inline void Game::ezStart() { ezBack = true; ezNew = sw.stuck; ezPair = false; ezT = 0; ezSame = ezThumps = 0; if (sw.stuck || down || !hasAim) return; Live* l = liveOf(aimW); if (l && ezPlan(l)) { aimP = ezAim; tilt = ezTilt; } else swing = false; }
// a blow has landed: is there another one to follow it?
inline bool Game::ezNext() {
    const float turned = tmax(fabsf(wrapPi(yaw - ezYaw)), fabsf(pitch - ezPitch)); if (turned > (down && aMode == LM_LIMB ? 5 : 14) * DEG || ezThumps > 3) return false; if (down) { if (!aLog || aLog->done) return false; auto it = fells.find(aLog->wi); return it != fells.end() && (aMode != LM_LIMB || (it->second.limbs >> aLimb & 1)); }
    Live* l = aimW >= 0 && w.trees[aimW].live >= 0 ? live[w.trees[aimW].live] : 0; return l && ezPlan(l);
}
// the arms: all the way back, turn round at once, all the way through. 1 pulls back, -1 throws
inline float Game::ezPull(float dt) {
    if (!hasAim) { swing = false; return 0; } if (!down && !sw.stuck && (aimW < 0 || w.trees[aimW].live < 0 || live[w.trees[aimW].live]->t.state != CutTree::STAND)) { swing = false; return 0; } if (sw.stuck) { ezBack = true; ezT = 0; return 1; } if (ezNew) { ezNew = false; if (!ezNext()) { swing = false; return 0; } }
    ezT += dt; if (ezBack) { if (!down && embed <= 0.001f) { const float k = tmin(1.0f, dt * 9); aimP += (ezAim - aimP) * k; tilt += (ezTilt - tilt) * k; } if (sw.th > 2.1f || (ezT > 1.4f && sw.th > 1.2f)) { ezBack = false; ezT = 0; if (!down) { aimP = ezAim; tilt = ezTilt; } } else if (ezT > 2.2f) { say("NO ROOM TO SWING BACK. STEP ROUND A LITTLE.", 4); swing = false; ezKind = 0; return 0; } else return 1; }
    if (ezT > 1.1f) { ezBack = true; ezT = 0; } return -1;
}
// long even strokes, to and fro
inline float Game::ezSaw() { const float S = clampf(cut.k.len - cut.chord - 0.06f, 0, cut.k.arm) * 0.5f; if (drv.x * ezW > S - 0.01f) ezW = -ezW; return ezW; }
// the button is still down and the last piece of work is done: go on with the next of the same kind, once you look at it
inline bool Game::ezAgain(float dt) {
    ezWait = tmax(0.0f, ezWait - dt); if (!setEasy || !ezKind || ezWait > 0 || !hlog || liftG || st.run || car.on || hMode != ezKind || (tool == T_CHAIN && fuel <= 0)) return false; ezWait = 0.15f; return hMode == LM_LIMB ? tool != T_MAUL : hMode == LM_SPLIT && tool <= T_MAUL;
}
