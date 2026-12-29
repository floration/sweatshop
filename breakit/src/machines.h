// machines.h - the pitching machine, the conveyor belt and the shredder at work. The state lives in Game::mc, the models are in machbuild.h.
#pragma once

// ---- what they can take
inline bool Game::feeds(int m, int t) const {
    if (m == MC_SHRED || (noFeed >> t & 1)) return false; vec3 h = OBJ[t].half;
    return m == MC_PITCH ? h.x <= .33f && h.z <= .33f && h.y <= .95f : h.x <= .85f && h.z <= .72f && h.y <= 2.0f;
}
inline int Game::nextFeed(int m) {
    std::vector<int> v; for (int t = 0; t < NOBJ; t++) if ((objs >> t & 1) && feeds(m, t) && !(mc[m].skip >> t & 1)) v.push_back(t);
    if (v.empty()) return -1; int t = v[rndi((int)v.size())]; if (t == mc[m].last && v.size() > 1) t = v[rndi((int)v.size())]; mc[m].last = t; return t;
}

// ---- putting them down, taking them away
inline Xf Game::machXf(int m) const { return X(rotY(mc[m].yaw), mc[m].at); }
inline void Game::packMachine(int m) { Machine& k = mc[m]; if (m != MC_PITCH && k.b0) for (int i = 1; i < MAXB; i++) if (BD[i].used && BD[i].ghost < 0) { if (grab == i) grab = -1; freeBody(i); } /* on the lift between the two */ for (int* b : { &k.b0, &k.b1 }) { if (*b) { vec3 lo = BD[*b].lo - V(.1f, .1f, .1f), hi = BD[*b].hi + V(.1f, .3f, .1f); for (Body& o : BD) if (o.ghost == *b) o.ghost = 0; freeBody(*b); wakeBox(lo, hi); } *b = 0; } k.on = false; k.go = 0; }
inline bool Game::setMachine(int m, vec3 at, float yw) {
    packMachine(m); Machine& k = mc[m]; k.at = V(at.x, 0, at.z); k.yaw = k.hy = yw; k.hp = 0; k.t = 1; k.since = 99; k.next = -1; k.jam = 0;
    for (int i = 0; i < (m == MC_PITCH ? 1 : 2); i++) {
        int bi = allocBody(); if (bi < 0) { packMachine(m); return false; } Build b; machineSolid(b, m, i == 1); Body& B = BD[bi]; B.pc = b.ids; B.x = k.at; B.q = qaxis(V(0, 1, 0), yw); B.R = qmat(B.q); B.hide = true; rebuild(bi); (i ? k.b1 : k.b0) = bi;
    }
    return true;
}
inline float Game::machDist(int m) const { if (!mc[m].b0) return 1e9f; vec3 l = inv(machXf(m), pos), h = MACH[m].half; return len(vmax(V(fabsf(l.x) - h.x, 0, fabsf(l.z) - h.z), V(0, 0, 0))); }
inline int Game::nearMachine() const { int b = -1; for (int m = 0; m < NMACH; m++) if (mc[m].b0 && (b < 0 || machDist(m) < machDist(b))) b = m; return b; }
inline void Game::switchMachine(int m) {
    Machine& k = mc[m]; if (!k.b0) return; k.on = !k.on; vec3 p = machXf(m) * V(0, 1.2f, 0); A.metalClick(p, 700, .20f, 0); A.metalClick(p, 460, .18f, .05f); A.tuned(p, k.on ? 659.f : 440.f, .10f, .15f, 1); k.t = 1.3f; k.beeped = false;
    if (k.on && m != MC_SHRED) { k.next = nextFeed(m); if (k.next < 0) { k.on = false; say("Nothing loaded. Pick what goes in."); } }
}

// ---- the pitch
// The flat arc that leads from a to b at speed v. Out of reach: as far as it goes.
static vec3 lob(vec3 a, vec3 b, float v) {
    vec3 d = b - a; float h = d.y; d.y = 0; float l = tmax(len(d), .5f), g = 9.81f, q = v * v * v * v - g * (g * l * l + 2 * h * v * v), t = q < 0 ? .95f : (v * v - sqrtf(q)) / (g * l); t = clampf(t, -.5f, 1.1f); float c = 1 / sqrtf(1 + t * t); d = norm(d) * (v * c); d.y = v * c * t; return d;
}
inline bool Game::pitchOne(vec3 v) {
    Machine& k = mc[MC_PITCH]; int t = k.next; if (t < 0) return false; vec3 H = machXf(MC_PITCH) * PM_H, dir = norm(v); int id = spawnItem(t, H - V(0, OBJ[t].half.y * .5f, 0) + dir * .05f, k.hy + (rndi(2) ? 0 : PI)); if (id < 0) { tidyFed(true); return false; }
    IT[id].fed = 1; int n = 0, one = 0; for (int i = 1; i < MAXB; i++) if (BD[i].used && BD[i].item == id) { BD[i].v = v; BD[i].ghost = k.b0; n++; one = i; }
    if (n == 1) { vec3 side = cross(V(0, 1, 0), dir); BD[one].w = side * rnd(-5, 5) + rndDir() * 1.2f; }
    vec3 m = H + dir * .45f; k.kick = 1; k.thrown++; A.puff(m, 6, 1.0f, .003f, .13f, 2200, 380, .6f, .9f, 105, 48, .08f); A.metalClick(m, 520, .16f, .02f); A.whoosh(.35f, 1.3f);
    for (int i = 0; i < 9; i++) bit(0, m + rndDir() * .15f, dir * rnd(1, 5) + rndDir() * .7f, V(.72f, .70f, .67f), .20f, .08f, rnd(.4f, .8f), rnd(.4f, 1.0f), 4, -.1f); return true;
}
inline void Game::stepPitcher(float dt) {
    Machine& k = mc[MC_PITCH]; if (!k.b0) return; Xf T = machXf(MC_PITCH); vec3 H = T * PM_H; k.go += clampf((k.on ? 1.f : 0.f) - k.go, -dt * .7f, dt * 1.6f); k.run += k.go * dt * 34; k.kick = tmax(0.f, k.kick - dt * 3.2f);
    for (int i = 1; i < MAXB; i++) { Body& b = BD[i]; if (b.used && b.ghost == k.b0 && (len2(b.x - H) > 2.2f * 2.2f || b.lo.y < .1f)) b.ghost = 0; }
    vec3 to = T * V(0, 1.15f, 9); if (k.aim && !inTank) to = cam - V(0, .28f, 0) + norm(V(H.x - cam.x, 0, H.z - cam.z)) * .55f; vec3 v = lob(H, to, k.speed); float wy = atan2f(v.x, v.z), wp = asinf(clampf(v.y / tmax(len(v), .1f), -1, 1));
    float dy = wy - k.hy; while (dy > PI) dy -= TAU; while (dy < -PI) dy += TAU; if (k.go > .2f) { k.hy += clampf(dy, -2.2f * dt, 2.2f * dt); k.hp += clampf(wp - k.hp, -1.2f * dt, 1.2f * dt); }
    if (!k.on) return; k.hum -= dt; if (k.hum <= 0) { k.hum = .16f; A.puff(H, 5, .055f * k.go, .06f, .14f, 420, 360, 1.6f); }
    k.t -= dt; if (k.next < 0) k.next = nextFeed(MC_PITCH); if (k.next < 0) { k.on = false; say("Nothing loaded. Pick what goes in."); return; }
    if (k.t < .55f && !k.beeped) { k.beeped = true; A.tuned(H, 988, .11f, .10f, 1); }
    if (k.t <= 0) { if (fabsf(dy) > .12f || k.go < .95f) { k.t = .05f; return; } k.beeped = false; if (pitchOne(v)) { k.t = k.pace; k.next = nextFeed(MC_PITCH); } else k.t = .5f; }
}

// ---- the belt
inline void Game::stepBelt(float dt) {
    Machine& k = mc[MC_BELT]; if (!k.b0) return; Xf T = machXf(MC_BELT); float want = k.on ? k.speed : 0, was = k.go; k.go += clampf(want - k.go, -2.f * dt, 1.1f * dt); vec3 ex = T.R * V(1, 0, 0); BD[k.b1].drive = ex * k.go; if (k.go > 0 && was <= 0) wakeBox(BD[k.b0].lo, BD[k.b0].hi);
    float ds = k.go * dt; k.since += ds; float r0 = k.run; k.run += ds; if (floorf(r0 / SLAT) != floorf(k.run / SLAT)) A.metalClick(T * V(rnd(-3, 3), .4f, .8f), rnd(260, 300), .035f, 0); if (k.go > .05f) { k.hum -= dt; if (k.hum <= 0) { k.hum = .16f; A.puff(T * V(1.35f, .2f, .5f), 4, .05f, .06f, .14f, 230, 210, 1.8f); } }
    if (k.next < 0 && k.on) k.next = nextFeed(MC_BELT); float hn = k.next >= 0 ? OBJ[k.next].half.x : .3f, xs = -3.90f; bool block = false; float lift[2][NSTRIP] = {}; std::vector<int> gone, stuck;
    mat3 Rt = transpose(T.R); for (int i = 1; i < MAXB; i++) {   // everything that is on it or in one of the booths
        Body& b = BD[i]; if (!b.used || b.item < 0 || b.fixed || b.ghost < 0 || b.lo.x > BD[k.b0].hi.x || b.hi.x < BD[k.b0].lo.x || b.lo.z > BD[k.b0].hi.z || b.hi.z < BD[k.b0].lo.z) continue; vec3 c = inv(T, (b.lo + b.hi) * .5f), w = (b.hi - b.lo) * .5f, h = V(dot(vabs(Rt.r[0]), w), w.y, dot(vabs(Rt.r[2]), w)); if (fabsf(c.z) > .95f || c.y > 2.8f || c.y < BT_Y - .15f || fabsf(c.x) > BT_END) continue;
        if (!b.held && (c.x - h.x > BT_IN + .10f || c.x > BT_IN + 1.05f)) { gone.push_back(i); continue; } if (c.x - h.x < xs + hn + .04f && c.x + h.x > xs - hn - .04f) { block = true; stuck.push_back(i); }
        if (k.go > 0 && b.asleep) wake(b); if (h.x + h.y < .05f) continue;
        for (int s = 0; s < 2; s++) { float cx = s ? BT_IN : -BT_IN, lead = c.x + h.x - cx, rear = c.x - h.x - cx, drop = tmax(BT_TOP - (c.y + h.y), .06f), most = acosf(clampf(drop / CU_L, 0, 1)); if (drop >= CU_L || lead <= 0 || rear > CU_L * sinf(most)) continue; float a = tmin(atan2f(lead, drop), most); for (int j = 0; j < NSTRIP; j++) if (fabsf((j - (NSTRIP - 1) * .5f) * .1355f - c.z) < h.z + .05f) lift[s][j] = tmax(lift[s][j], a); }
    }
    const bool over = docked() && mc[MC_SHRED].on && mc[MC_SHRED].hp < 2.3f;   // hp: how high things are piled up in the hopper
    for (int i : gone) { if (grab == i) grab = -1; Body& b = BD[i]; if (over && b.hi.y < 2.62f && b.m > .02f) { wake(b); b.x.y += LIFT_Y; b.v = ex * 1.5f; b.w = V(0, 0, 0); b.ghost = -1; b.chewT = b.x.y; updAabb(b); } else freeBody(i); }
    for (int s = 0; s < 2; s++) for (int j = 0; j < NSTRIP; j++) { float &a = k.cu[s][j], &v = k.cv[s][j]; v += (-a * 22 - v * 3.2f) * dt; a += v * dt; if (a < lift[s][j]) { if (lift[s][j] - a > .25f && rnd() < .3f) A.puff(T * V(s ? BT_IN : -BT_IN, 1.4f, 0), 3, .07f, .004f, .05f, 900, 400, .7f); a = tmin(lift[s][j], a + 5 * dt); v = tmax(v, 0.f); } }
    if (!k.on) return; if (k.next < 0) { k.on = false; say("Nothing loaded. Pick what goes in."); return; } if (k.go < k.speed * .9f || k.since < k.lastHalf + k.pace + hn) return;
    if (block) { k.jam += dt; if (k.jam > 2.5f) { for (int i : stuck) { if (grab == i) grab = -1; freeBody(i); } k.jam = 0; } return; } k.jam = 0;
    int id = spawnItem(k.next, T * V(xs, BT_Y + .004f, 0), k.yaw); if (id < 0) { tidyFed(true); k.since -= .3f; return; } IT[id].fed = 2; for (int i = 1; i < MAXB; i++) if (BD[i].used && BD[i].item == id) BD[i].v = ex * k.go; k.since = 0; k.lastHalf = hn; k.thrown++; k.next = nextFeed(MC_BELT);
}

// ---- the shredder. The rollers are not solid for the solver: they take hold of what reaches them, pull it down at the speed they turn, and every
// 11 cm a slab is cut off the bottom, diced, and dropped on the little belt that brings the scraps out in front.
inline void Game::stepShredder(float dt) {
    Machine& k = mc[MC_SHRED]; flapV += (-flap * 22 - flapV * 3.2f) * dt; flap += flapV * dt; if (!k.b0) { A.grindVol = 0; return; } const Xf T = machXf(MC_SHRED); const mat3 Rt = transpose(T.R); const vec3 up = V(0, 1, 0), mid = T * V(0, SH_NIP, 0);
    float was = k.go; k.go += clampf((k.on ? 1.f : 0.f) - k.go, -dt * .8f, dt * .9f); const float sp = k.go * k.speed; k.run = fmodf(k.run + sp * dt * 2.4f, TAU); BD[k.b1].drive = T.R * V(0, 0, .9f * k.go); k.kick = fmodf(k.kick + .9f * k.go * dt, SLAT); if (was <= 0 && k.go > 0) wakeBox(BD[k.b0].lo, BD[k.b0].hi + V(0, .3f, 0)); k.jam = tmax(0.f, k.jam - dt * 2.2f); { float d = len(mid - cam); A.grindRpm = sp; A.grindVol = 1 / (1 + d * d * .035f); A.grindLoad = k.jam; }
    float pile = 0; int bites = 0; std::vector<std::pair<float, int>> scraps; static std::vector<int> born, low; auto local = [&](const Body& b, vec3& c, vec3& h) { vec3 w = (b.hi - b.lo) * .5f; c = inv(T, (b.lo + b.hi) * .5f); h = V(dot(vabs(Rt.r[0]), w), w.y, dot(vabs(Rt.r[2]), w)); }; vec3 c, h;
    for (int i = 1; i < MAXB; i++) {
        Body& b = BD[i]; if (!b.used || b.item < 0 || b.fixed) continue; ItemState& s = IT[b.item];
        if (b.ghost < 0) {   // coming over from the belt
            if (b.held) { b.ghost = 0; b.chewT = 0; continue; } local(b, c, h); if (b.chewT <= 0) b.chewT = b.x.y; wake(b); b.v = T.R * V(tmax(1.5f, mc[MC_BELT].go), (b.chewT - b.x.y) * 10, -c.z * .5f); b.w = V(0, 0, 0); if (c.x + h.x > -1.06f && c.x - h.x < -1.04f) { flap = tmin(flap + 5 * dt, 1.1f); flapV = 0; } if (c.x - h.x > -.92f || c.x > -.02f) { b.ghost = 0; b.chewT = 0; b.v = b.v * .3f; } continue;
        }
        if (b.chewed && !b.held) { b.chewT += dt; scraps.push_back({ b.chewT, i }); }
        if (b.held || len2(b.x - mid) > 9) { if (b.ghost == k.b0) b.ghost = 0; continue; } local(b, c, h); const float bot = c.y - h.y; if (fabsf(c.x) > 1.0f || fabsf(c.z) > .9f || c.y + h.y < .36f || bot > 2.4f) { if (b.ghost == k.b0) b.ghost = 0; continue; }
        if (b.chewed) { if (b.chewT > 4 && c.z < .5f && k.go > .5f) { freeBody(i); continue; } /* stuck inside */ if (c.y > .34f && k.go > .2f) { wake(b); b.ghost = k.b0; vec3 v = Rt * b.v; v.y = tmin(v.y, -.8f); v.z = -c.z * 4; b.v = T.R * v; if (b.chewT > 2.5f) freeBody(i); } continue; }
        pile = tmax(pile, c.y + h.y); if (bot > .885f) {   // wedged on the rim or on something else: after a while it is shaken loose and pulled in
            if (k.go > .25f && bot < 2.f) { b.chewT += dt; if (b.chewT > 3) { wake(b); b.ghost = k.b0; b.v = T.R * V(-c.x * 2, -.6f, -c.z * 2); b.w = b.w * expf(-dt * 4) + rndDir() * (dt * 6); } if (b.chewT > 14) freeBody(i); } continue; }
        if (k.go < .25f) { if (bot < .80f && !b.asleep) { b.v = b.v * expf(-dt * 8); b.v.y = tmax(b.v.y, 0.f) + 9.81f * dt; b.w *= expf(-dt * 8); } continue; }
        if (!s.chewed) { s.chewed = true; k.thrown++; if (s.fed && !s.touched) s.share = .10f; } wake(b); const float big = maxc(h); b.chewT += dt; b.broke -= dt; if (b.chewT > .9f) b.ghost = k.b0;
        { vec3 v = Rt * b.v; float g1 = tmin(1.f, dt * 10); v.y += (-.40f * sp - v.y) * tmin(1.f, dt * 25); v.x += (-v.x + rnd(-1, 1) * sp * .8f) * g1; v.z += (-c.z * 3 - v.z) * g1; b.v = T.R * v; b.w = b.w * expf(-dt * 8) + rndDir() * (sp * dt * 14); } k.jam = tmin(1.f, k.jam + dt * (3 + 4 * tmin(1.f, big)));
        const Piece& p0 = PC[b.pc[rndi((int)b.pc.size())]]; const int m = p0.mat; const u32 col = p0.col; vec3 at = T * V(clampf(c.x + rnd(-1, 1) * h.x, -.75f, .75f), SH_NIP + rnd(.05f, .2f), rnd(-.12f, .12f)); if (metal(m) && rnd() < dt * 14) sparks(at, V(0, .8f, 0), 4, 2.6f, .8f); if (rnd() < dt * 16) addChip(at, V(rnd(-1, 1), rnd(.8f, 2.6f), rnd(-1, 1)), m, col, rnd(.004f, .012f));
        if (b.broke > 0 || bites >= 2) continue;
        if (big < .085f) { if (bot < SH_NIP) { b.chewed = true; b.chewT = 0; b.ghost = k.b0; k.jam = tmin(1.f, k.jam + .3f); } continue; }
        const bool thin = c.y + h.y < SH_NIP + .03f; if (bot > SH_NIP - .11f && !thin) continue;   // thin: a plate lying flat is through before there is a slab to cut off
        // a bite
        bites++; bool ice = false; for (int id : b.pc) if (iceRules(PC[id])) { ice = true; break; } vec3 pc = T * V(clampf(c.x, -.7f, .7f), SH_NIP, clampf(c.z, -.2f, .2f)); const float R2 = b.rad * 2 + .3f, stuck = b.chewT; b.broke = .12f; k.jam = 1;
        if (ice) { smash(i, pc, -up, 90, 0, .6f); if (BD[i].used && stuck > 6) freeBody(i); continue; }
        born.clear(); low.clear(); if (thin) low.push_back(i); else { sliceBody(i, pc, up, R2, 0, &born); if (born.empty()) { smash(i, pc, -up, 260, 0, .6f); if (BD[i].used && stuck > 6) freeBody(i); continue; } } for (int q : born) if (BD[q].used) { if (inv(T, (BD[q].lo + BD[q].hi) * .5f).y < SH_NIP) low.push_back(q); else { BD[q].broke = .10f; BD[q].chewT = stuck; } }
        const float X0 = roundf(clampf(c.x, -.5f, .5f) / .13f) * .13f; struct Cut { float x, y, z, w; }; const Cut cuts[6] = { { 1, 0, 0, X0 }, { 1, 0, 0, X0 + .26f + rnd(-.04f, .04f) }, { 1, 0, 0, X0 - .26f + rnd(-.04f, .04f) }, { 0, 0, 1, rnd(-.04f, .04f) }, { 0, 0, 1, .27f }, { 0, 0, 1, -.27f } };
        for (const Cut& q : cuts) { std::vector<int> cur = low, out; for (int j : cur) { if (!BD[j].used) continue; local(BD[j], c, h); vec3 ax = V(q.x, q.y, q.z); float o = dot(c, ax) - q.w, e = dot(h, ax); if (fabsf(o) > e - .035f || (e < .17f && cur.size() > 26)) { out.push_back(j); continue; } born.clear(); sliceBody(j, T * V(q.x ? q.w : c.x, c.y, q.z ? q.w : c.z), T.R * ax, BD[j].rad * 2 + .1f, 0, &born); if (born.empty()) out.push_back(j); for (int z : born) out.push_back(z); } low = out; }
        int hits = 0; for (size_t j = 0; j < low.size(); j++) { Body& q = BD[low[j]]; if (!q.used || q.fixed) continue; local(q, c, h); q.chewed = true; q.chewT = 0; q.ghost = k.b0; wake(q); q.x += T.R * V(0, -.05f, -c.z * .6f); updAabb(q); q.v = T.R * V(rnd(-.5f, .5f), -1.3f, rnd(0, .5f)); q.w = rndDir() * rnd(1, 6); if (hits < 2 && rnd() < .5f) { hits++; smash(low[j], q.x, -up, 24, 0, .4f); } }
        if (metal(m)) { sparks(pc + V(0, .12f, 0), V(0, 1, 0), 16, 3.6f, .7f); A.dent(m, pc, rnd(60, 160)); } else { A.crack(m, pc, rnd(12, 40), .25f); vec3 dc = unrgb(col) * .6f + V(.25f, .24f, .22f); dustPuff(pc + V(0, .2f, 0), V(0, .5f, 0), dc, .25f, .5f); } for (int j = 0; j < 8; j++) addChip(T * V(rnd(-.6f, .6f), SH_NIP + .2f, rnd(-.2f, .2f)), T.R * V(rnd(-1.2f, 1.2f), rnd(1.2f, 3.2f), rnd(-1.2f, 1.2f)), m, col, rnd(.005f, .016f)); quake(.10f, pc);
    }
    k.hp = pile; if (scraps.size()) { std::sort(scraps.begin(), scraps.end()); int n = (int)scraps.size(); for (int j = n - 1; j >= 0; j--) { Body& q = BD[scraps[j].second]; if (!q.used || !q.chewed || (scraps[j].first < 16 && n <= 260)) continue; vec3 lo = q.lo, hi = q.hi + V(0, .2f, 0); freeBody(scraps[j].second); wakeBox(lo, hi); n--; } }
    static int tick = 0; if (++tick % 20 == 0) {   // most of it gone through: that counts as wrecked
        std::vector<float> left(IT.size(), 0.f); for (int i = 1; i < MAXB; i++) { const Body& b = BD[i]; if (b.used && b.item >= 0 && !b.chewed) left[b.item] += b.fixed ? 1e9f : b.m; } for (size_t i = 0; i < IT.size(); i++) { ItemState& s = IT[i]; if (s.live && s.chewed && !s.wrecked && left[i] < s.mass * .30f) { s.broken = tmax(s.broken, s.base + s.area * goal(s.type) * 1.01f); s.lastHit = T * V(0, 1.6f, 0); s.touched = true; } }
    }
}

// Things you let go by lie around for a while and are then taken away, so a machine can run all day.
inline void Game::tidyFed(bool hard) {
    std::vector<std::pair<float, int>> v; for (size_t i = 0; i < IT.size(); i++) if (IT[i].live && IT[i].fed) { ItemState& s = IT[i]; if (!s.touched && s.fed == 1 && s.age > (hard ? 3.f : 12.f)) v.push_back({ 1e9f, (int)i }); else if (s.age > (hard ? 8.f : 30.f)) v.push_back({ s.age, (int)i }); }
    std::sort(v.begin(), v.end(), [](const std::pair<float, int>& a, const std::pair<float, int>& b) { return a.first > b.first; }); int old = 0; for (auto& q : v) old += q.first < 1e8f; int spare = hard ? tmax(1, old / 2) : tmax(0, old - 14); std::vector<char> kill(IT.size(), 0); bool any = false; for (auto& q : v) if (q.first > 1e8f || spare-- > 0) { kill[q.second] = 1; any = true; }
    if (any) for (int i = 1; i < MAXB; i++) if (BD[i].used && BD[i].item >= 0 && !BD[i].held && kill[BD[i].item]) { vec3 lo = BD[i].lo, hi = BD[i].hi + V(0, .2f, 0); freeBody(i); wakeBox(lo, hi); }
}

inline void Game::stepMachines(float dt) {
    stepPitcher(dt); stepBelt(dt); stepShredder(dt); static int tick = 0; if (++tick % 40 == 0) tidyFed(false); if (inTank) return;
    for (int i = 1; i < MAXB; i++) {   // you did not swing
        Body& b = BD[i]; if (!b.used || b.item < 0 || b.held || IT[b.item].fed != 1 || IT[b.item].touched || b.ghost || b.m < .05f) continue; vec3 d = b.x - pos; float R2 = .24f + tmin(b.rad, .4f) * .6f; if (d.y < 0 || d.y > 1.9f || d.x * d.x + d.z * d.z > R2 * R2 || len2(b.v) < 12) continue; d.y = 0; vec3 o = norm(d); if (dot(b.v, o) > 0) continue;
        float s = tmin(1.f, sqrtf(b.m) * .35f); b.v = o * (len(b.v) * .22f) + V(0, 1.2f, 0); punch(rnd(1.5f, 3.f) * (.4f + s), rnd(-1.5f, 1.5f), rnd(-2.5f, 2.5f) * (.4f + s), 1.2f); thud(b.x, .5f + .6f * s); A.puff(b.x, 3, .3f, .003f, .06f, 900, 300, .7f); shake = tmin(1.f, shake + .25f + .3f * s); if (hitMsg <= 0) { say("Hit by pitch"); hitMsg = 1.5f; }
    }
    hitMsg -= dt;
}

// ---- hitting something in the air: the thing flying closest to where you look, if it is within reach
inline int Game::flyer(float reach, float cone, float ahead) const {
    int best = -1; float bs = 1e9f; for (int i = 1; i < MAXB; i++) { const Body& b = BD[i]; if (!b.used || b.item < 0 || b.fixed || b.held || b.asleep || b.ghost || b.lo.y < .12f || len2(b.v) < 9) continue; const ItemState& s = IT[b.item]; if (b.m < s.mass * .12f) continue; vec3 d = b.x + b.v * ahead - cam; float l = len(d), a = acosf(clampf(dot(d, f) / tmax(l, .01f), -1, 1)); if (l - b.rad * .6f > reach + .25f || a > cone + b.rad / tmax(l, .5f) * .5f) continue; float w = a + l * .1f; if (w < bs) { bs = w; best = i; } } return best;
}
inline bool Game::airborne(Ray& q, float reach) {   // points the stroke at it. False when there is nothing
    int i = flyer(reach, .42f, 0); if (i < 0) return false; Body& b = BD[i]; const float at[4] = { 0, .35f, -.35f, .6f }; for (float o : at) { Ray z = rayWorld(cam, norm(b.x + V(0, o * b.rad, 0) - cam), reach + b.rad + .5f); if (z.hit && z.body == i) { q = z; return true; } }
    Xf T = b.xf(); float bd = 1e9f; for (int id : b.pc) { vec3 p = T * PC[id].com; float d = len2(p - cam); if (d < bd) { bd = d; q.p = p; q.piece = id; } } q.hit = true; q.body = i; q.t = sqrtf(bd); q.n = -f; return true;
}
inline void Game::batAway(int body, vec3 d, float J) {   // turns the whole thing round before the hit breaks it up, so what is left of it goes where you sent it
    int it = BD[body].item; float m = tmax(BD[body].m, .15f); vec3 v = norm(d) * clampf(J * 1.5f / m, 5, 21); for (int i = 1; i < MAXB; i++) { Body& b = BD[i]; if (b.used && !b.fixed && b.item == it && len2(b.x - BD[body].x) < 1) { wake(b); b.v = v * (i == body ? 1.f : .7f); } }
}

// ---- drawing
inline void Game::drawMachine(FrameDesc& fd, int m, const Xf& T, const Machine& k) {
    if (m == MC_PITCH) { drawMesh(fd, g_pmBase, X(rotY(k.yaw), T.t)); drawMesh(fd, g_pmYoke, X(rotY(k.hy), T.t)); Xf H = X(rotY(k.hy) * rotX(-k.hp), T.t + PM_H); H = H * X(V(0, 0, -.07f * k.kick * k.kick)); drawMesh(fd, g_pmHead, H); for (int s = -1; s <= 1; s += 2) drawMesh(fd, g_pmTire, H * X(rotY(s * k.run), V(s * .60f, 0, .58f)));
        bool soon = k.on && k.t < .55f; drawMesh(fd, g_bulb, H * X(V(-.42f, .71f, .12f)), false, 0, !k.on ? rgb(.22f, .05f, .04f) : soon ? rgb(1, .16f, .08f) : rgb(.15f, .75f, .25f), k.on ? M_LIGHT : M_PLASTIC); return; }
    if (m == MC_SHRED) {
        drawMesh(fd, g_shFrame, T); drawMesh(fd, g_shRoll, T * X(rotX(k.run), V(0, SH_NIP, -SH_Z))); drawMesh(fd, g_shRoll, T * X(rotX(-k.run) * rotY(PI), V(0, SH_NIP, SH_Z))); int in = (int)fd.inst.size(), n = 6; for (int i = 0; i < n; i++) fd.inst.push_back(instOf(T * X(rotY(PI / 2) * .92f, V(0, .18f - BT_Y * .92f, -.62f + i * SLAT + k.kick)))); fd.opaque.push_back(cmd(g_btSlat, in, n));
        float pu = k.on ? .55f + .45f * sinf(time * 9) : 0; drawMesh(fd, g_bulb, T * X(ident() * 2.2f, V(-.90f, 1.633f, -.80f)), false, 0, k.on ? rgb(1, .55f * (.4f + pu * .6f), .06f) : rgb(.40f, .20f, .05f), k.on && pu > .5f ? M_LIGHT : M_PLASTIC); if (!k.b0 || !docked()) return;
        const Xf B = machXf(MC_BELT); drawMesh(fd, g_btLift, B); in = (int)fd.inst.size(); for (int j = 0; j < NSTRIP; j++) fd.inst.push_back(instOf(B * X(rotZ(flap * (.85f + .15f * sinf(j * 2.1f))), V(4.852f + (j & 1 ? .005f : -.005f), 3.54f, (j - (NSTRIP - 1) * .5f) * .1355f)))); Cmd c = cmd(g_btStrip, in, NSTRIP); fd.opaque.push_back(c); for (auto& l : fd.sh) l.push_back(c); return;
    }
    drawMesh(fd, g_btFrame, T); int in = (int)fd.inst.size(), n = (int)(9.3f / SLAT); float o = k.run - floorf(k.run / SLAT) * SLAT; for (int i = 0; i < n; i++) fd.inst.push_back(instOf(T * X(V(-4.65f + i * SLAT + o, 0, 0)))); fd.opaque.push_back(cmd(g_btSlat, in, n));
    in = (int)fd.inst.size(); for (int s = 0; s < 2; s++) for (int j = 0; j < NSTRIP; j++) fd.inst.push_back(instOf(T * X(rotZ(k.cu[s][j]), V((s ? BT_IN + .06f : -BT_IN - .06f) + (j & 1 ? .005f : -.005f), BT_TOP, (j - (NSTRIP - 1) * .5f) * .1355f)))); Cmd c = cmd(g_btStrip, in, 2 * NSTRIP); fd.opaque.push_back(c); for (auto& l : fd.sh) l.push_back(c);
    float pu = k.on ? .55f + .45f * sinf(time * 7) : 0; drawMesh(fd, g_bulb, T * X(ident() * 2.2f, V(-3.9f, 2.785f, 0)), false, 0, k.on ? rgb(1, .55f * (.4f + pu * .6f), .06f) : rgb(.40f, .20f, .05f), k.on && pu > .5f ? M_LIGHT : M_PLASTIC);
}

// ---- their page in the shop: buy, put down, start, and what goes in
inline const char* Game::machinesDraw(float X1, float y1, float W2) {
    const float g = 12, TW = (W2 - g * (NMACH - 1)) / NMACH, TH = 122; const char* note = 0; u32 dk = rgb(.155f, .16f, .165f);
    for (int m = 0; m < NMACH; m++) {
        Machine& k = mc[m]; float x = X1 + m * (TW + g); bool o = ui.over(x, y1, TW, TH), on = machSel == m, can = k.own || cash >= MACH[m].price; if (o) note = MACH[m].note; if (o && in.lhit) { in.lhit = false; machSel = m; A.ui(520, .04f); }
        ui.rect(x, y1, TW, TH, on ? rgb(.27f, .275f, .28f) : o ? rgb(.22f, .225f, .23f) : dk, 6); ui.icon(x + 4, y1 + 6, 110, 110, TOOL_ICON + NTOOL + m, can ? 0xffffffff : rgb(.5f, .5f, .5f)); ui.textFit(x + 118, y1 + 20, 19, TW - 128, MACH[m].name, on ? YEL : CW); if (k.own) ui.textFit(x + 118, y1 + 54, 16, TW - 128, k.on ? "Running" : k.b0 ? "Switched off" : "Packed away", k.on ? CN : CG); else ui.text(x + 118, y1 + 54, 20, money(MACH[m].price).c_str(), can ? YEL : CR); if (k.own && k.thrown) { char b[48]; snprintf(b, sizeof b, m == MC_SHRED ? "%d eaten" : "%d delivered", k.thrown); ui.textFit(x + 118, y1 + 86, 14, TW - 128, b, CG); } if (on) ui.rect(x, y1, TW, TH, YEL, 6, 3);
    }
    int m = machSel; Machine& k = mc[m]; float y = y1 + TH + 18; ui.textFit(X1, y, 17, W2, MACH[m].what, CW); y += 36;
    if (!k.own) { bool can = cash >= MACH[m].price; if (button(X1, y, 260, 56, ("Buy for " + money(MACH[m].price)).c_str(), can, 21)) { cash -= MACH[m].price; k.own = true; A.cash((float)MACH[m].price); save(); } if (!can) ui.text(X1 + 280, y + 19, 17, "Not yet. Go break something.", CG); return note; }
    if (button(X1, y, 220, 52, k.b0 ? "Move it" : "Put it down", true, 19)) { if (inTank) board(false); placing = NOBJ + m; placeYaw = yaw; drop(); mode = MODE_PLAY; in.lmb = false; }
    if (k.b0) { if (button(X1 + 232, y, 220, 52, k.on ? "Stop" : "Start", true, 19)) { switchMachine(m); if (k.on) { mode = MODE_PLAY; in.lmb = false; } } if (button(X1 + 464, y, 220, 52, "Pack it away", true, 19)) packMachine(m); } y += 70;
    if (m == MC_SHRED) {
        slider(X1, y, W2, "Roller speed", k.speed, .5f, 2.5f, "%.1fx", 1); y += 64; ui.textFit(X1, y, 17, W2, docked() ? "Docked to the conveyor belt. Start both and you have a factory." : "Put it down at the far end of the conveyor belt and the two dock together.", docked() ? CN : CW); y += 34;
        ui.textFit(X1, y, 17, W2, "What you throw in pays in full. What the belt brings by itself pays a tenth.", CG); return note;
    }
    slider(X1, y, W2, m ? "Belt speed" : "Throwing speed", k.speed, m ? .5f : 6.f, m ? 2.5f : 24.f, m ? "%.1f m/s" : "%.0f m/s", 1); y += 42; slider(X1, y, W2, m ? "Room between" : "Time between", k.pace, m ? .1f : .6f, m ? 3.f : 6.f, m ? "%.1f m" : "%.1f s", 1); y += 42;
    if (!m) { toggle(X1, y + 2, 360, "Aim at you", k.aim); } y += m ? 6 : 46;
    std::vector<int> v; for (int c = 0; c < NCOLL; c++) for (int t : COLL[c].has) if ((objs >> t & 1) && feeds(m, t)) v.push_back(t); ui.text(X1, y + 8, 17, "What goes in", CG); if (button(X1 + W2 - 184, y - 2, 86, 34, "All", true, 15)) k.skip = 0; if (button(X1 + W2 - 90, y - 2, 90, 34, "None", true, 15)) { for (int t : v) k.skip |= 1ull << t; k.next = -1; } y += 42;
    const int COL = 14; const float s = (W2 - (COL - 1) * 6) / COL; for (size_t i = 0; i < v.size(); i++) { int t = v[i]; float x = X1 + (i % COL) * (s + 6), yy = y + (i / COL) * (s + 6); bool in_ = !(k.skip >> t & 1), o = ui.over(x, yy, s, s); if (o) note = OBJ[t].name; ui.rect(x, yy, s, s, in_ ? rgb(.36f, .37f, .38f) : dk, 5); ui.icon(x + 2, yy + 2, s - 4, s - 4, t, in_ ? 0xffffffff : rgb(.32f, .32f, .32f)); if (in_ || o) ui.rect(x, yy, s, s, o ? YEL : CN, 5, 2.4f); if (o && in.lhit) { in.lhit = false; k.skip ^= 1ull << t; if (k.next == t) k.next = -1; A.ui(in_ ? 420.f : 620.f, .04f); } }
    return note;
}
