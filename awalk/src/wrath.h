// wrath.h - once an event the county itself joins in. Included inside struct Sim (sim.h).
// Every region has its own disaster: a twister, a forest fire, an avalanche, rogue waves, a canyon coming down, an earthquake,
// an eruption, a supercell. For about twenty seconds things land on the road around everybody. Each is marked on the asphalt
// two seconds ahead, always leaves a way through, and hits rivals, police and traffic just as hard. Then comes one enormous thing.
    enum { IM_DROP, IM_FALL, IM_BOLT, IM_WAVE, IM_SPAN };   // something thrown or rolling, something tall toppling, lightning, a wave, and the giant that comes down over the road
    enum { LK_ROCK, LK_BOMB, LK_CAR, LK_BOX, LK_BOAT, LK_TREE, LK_PILLAR, LK_MAST, LK_CYPRESS, LK_TOWER, LK_GIANT, LK_ARCH };
    struct Imp { int kind, look, side, id; float s, lat, w, hl, t, T, life; vec3 p; bool down, passed, hold; };   // lat and w: which part of the road it shuts. t: seconds since it landed, below 0 on its way
    struct Wrath { int st, side, n; float t, at, next, k, fin; vec3 tw; float tws, twl, chs, white, stormK; int crashes0; bool ended; u32 got; } wr;   // st: 0 waiting, 1 it starts, 2 things land, 3 the finale, 4 over
    std::vector<Imp> imps; bool calm = false; int impId = 0, wrathHits = 0, wrathOthers = 0, hitTally[NREGION][6] = {};   // hitTally: what got the player, for the tests. calm: never happens, for the tests to compare against
    static constexpr float WR_BUILD = 3.0f, WR_RAGE = 15.0f, WR_FIN = 7.5f, GAP = 8.0f;   // GAP: what a fallen tree leaves open at its thin end

    static bool twister(int rg) { return rg == R_DESERT || rg == R_SWAMP; } static bool chaser(int rg) { return rg == R_MOUNTAIN || rg == R_LAVA; } static bool spans(int rg) { return rg == R_FOREST || rg == R_CANYON || rg == R_CITY; }
    static const char* wrathName(int rg) { static const char* N[NREGION] = { "TWISTER", "WILDFIRE", "AVALANCHE", "ROGUE WAVES", "CANYON COLLAPSE", "EARTHQUAKE", "ERUPTION", "SUPERCELL" }; return N[rg]; }
    bool raging() const { return wr.st >= 1 && wr.st <= 3; }
    void wrathBegin() {
        imps.clear(); memset(&wr, 0, sizeof wr); wrathHits = wrathOthers = 0; float L = T->finish - T->start; wr.side = hash2(ev.seed, 3, 91) & 1 ? 1 : -1;
        wr.at = T->start + (attract ? 420 : L * (.30f + .16f * hashf(ev.seed, 4, 91))); wr.at = tmin(wr.at, T->finish - 2700); if (calm || wr.at < T->start + 350 || (ev.level < 2 && !attract)) wr.at = 1e9f; }
    // may something come down here: open road, no tunnel, and nothing tall over a bridge
    bool clearAt(float s, bool tall) const { if (s < T->start + 60 || s > T->finish - 70) return false; for (int k = -4; k <= 4; k++) { const PS& q = T->P[0].s[(int)clampf(s / DS + k, 0, (float)T->P[0].s.size() - 1)]; if (q.tun > .1f || (tall && q.brg > .05f)) return false; } return true; }
    bool shut(float s, float room) const { for (const Imp& m : imps) if (fabsf(m.s - s) < room) return true; return false; }
    Imp& imp(int kind, int look, float s, float lat, float w, float hl, float T0) { Imp m; memset(&m, 0, sizeof m); m.kind = kind; m.look = look; m.s = s; m.lat = lat; m.w = w; m.hl = hl; m.T = T0; m.t = -T0; m.life = 26; m.id = ++impId; m.side = rn() < .5f ? 1 : -1; m.p = T->at(0, s).p + T->at(0, s).r * lat; m.p.y = T->surf(s, lat); imps.push_back(m); return imps.back(); }
    void hurl() {   // aimed at somebody: it lands a little way in front of where they'll be
        const Car* a = &c[0]; if (rn() < .34f) { int pick[TRAF0], n = 0; for (int i = 1; i < TRAF0; i++) if (c[i].on && !c[i].parked && !c[i].crashed && !c[i].out && !c[i].fin && fabsf(c[i].prog - c[0].prog) < 260) pick[n++] = i; if (n) a = &c[pick[rnd32(r) % n]]; } if (a->crashed && a->cid == 0 && a->crashT < .5f) return;
        int rg = ev.region; float u = rn(), T0 = 2.75f - .15f * diff; bool topple = u < (rg == R_FOREST ? .68f : rg == R_CANYON || rg == R_SWAMP ? .42f : rg == R_CITY ? .28f : 0);   // what topples stands there a while first, so nobody sees it arrive
        float T1 = topple ? 4.4f : T0, s = a->prog + tmax(a->v, 30.0f) * T1 * rndr(r, .98f, 1.12f) + rndr(r, 10, 40); for (int k = 0; k < 4 && shut(s, 66); k++) s += 30; bool tall = topple && clearAt(s, true); if (!clearAt(s, false) || shut(s, 66)) return; if (topple && !tall) return;
        float lat = clampf(rn() < .40f ? a->lat + rndr(r, -1.5f, 1.5f) : rndr(r, -5.8f, 5.8f), -5.8f, 5.8f); auto fall = [&](int look) { int sd = rn() < .5f ? 1 : -1; float in = WALL - GAP; Imp& m = imp(IM_FALL, look, s, sd * (WALL - in) * .5f, (WALL + in) * .5f, look == LK_PILLAR ? 1.9f : 1.1f, T1); m.side = sd; };
        switch (rg) {
        case R_DESERT: { Imp& m = imp(IM_DROP, u < .45f ? LK_CAR : u < .75f ? LK_BOX : LK_ROCK, s, lat, 1.7f, 1.9f, T0); m.side = wr.side; break; }
        case R_FOREST: if (tall && u < .68f) fall(LK_TREE); else imp(IM_BOLT, 0, s, lat, 2.4f, 2.4f, T0 * .8f); break;
        case R_MOUNTAIN: { Imp& m = imp(IM_DROP, LK_ROCK, s, lat, rndr(r, 1.5f, 2.2f), 1.8f, T0); m.side = wr.side; break; }
        case R_COAST: if (u < .52f) { Imp& m = imp(IM_WAVE, 0, s, 3.4f, 6.5f, 13, T0); m.side = 1; m.life = 3; } else { Imp& m = imp(IM_DROP, u < .82f ? LK_BOAT : LK_ROCK, s, lat, u < .82f ? 2.1f : 1.6f, 2.4f, T0); m.side = 1; } break;
        case R_CANYON: if (tall && u < .42f) fall(LK_PILLAR); else imp(IM_DROP, LK_ROCK, s, lat, rndr(r, 1.5f, 2.3f), 1.9f, T0); break;
        case R_CITY: if (tall && u < .28f) fall(LK_MAST); else imp(IM_DROP, u < .55f ? LK_BOX : u < .75f ? LK_CAR : LK_ROCK, s, lat, 1.7f, 2.0f, T0); break;
        case R_LAVA: { int n = u < .35f ? 2 : 1; for (int i = 0; i < n; i++) { float q = s + i * 78; if (i && (!clearAt(q, false) || shut(q, 66))) break; Imp& m = imp(IM_DROP, LK_BOMB, q, i ? -lat : lat, 1.6f, 1.6f, T0 + i * .35f); m.side = 1; } break; }
        default: if (tall && u < .42f) fall(LK_CYPRESS); else imp(IM_BOLT, 0, s, lat, 2.6f, 2.6f, T0 * .8f); break; } }
    void closeCall(const char* what, int pts) { Car& p = c[0]; if (p.crashed || attract) return; addHeat(p, .16f); p.nitro = tmin(1.0f, p.nitro + .06f); post(WHITE, 0, "%s", what); link(pts, what); }
    void hitBy(Car& a, vec3 at, vec3 push, float dmg, int how) { if (a.cid == 0) { wrathHits++; hitTally[ev.region][how]++; } else if (a.cid < 10) wrathOthers++; at.y = a.p.y + .4f; wreck(a, push, a.kind == K_TRAFFIC, &at); hurt(a, a.cid ? dmg : dmg * .3f, -1); if (a.cid && a.cid < TRAF0 && !attract && fabsf(a.prog - c[0].prog) < 200) post(AMBER, 0, a.kind == K_COP ? "COP CAUGHT IN IT" : "RIVAL CAUGHT IN IT"); }
    void lands(Imp& m) {
        m.down = true; emit(FE_BOOM, -1, m.p, V(0, 0, 0), m.kind == IM_SPAN ? 3.0f : m.kind == IM_FALL || m.kind == IM_WAVE ? 1.6f : 1.0f, m.kind); if (m.kind == IM_SPAN) return; RoadAt q = T->at(0, m.s);
        for (int i = 0; i < MAXC; i++) { Car& a = c[i]; if (!a.on || a.crashed || a.parked || a.fin || a.path || a.invuln > 0) continue; float ds = a.prog - m.s, in = m.w + .9f - fabsf(a.lat - m.lat); if (fabsf(ds) > m.hl + 1.9f) continue; float away = a.lat > m.lat ? 1.0f : -1.0f;
            if (in <= 0) continue; if (m.kind == IM_WAVE) { setVel(a, a.vel() * .80f - q.r * 11); a.drift = 0; hurt(a, .08f, -1); if (i == 0) { post(REDC, 1, "SWEPT ASIDE"); wrathHits++; hitTally[ev.region][4]++; } continue; }
            if (m.kind == IM_BOLT) { a.empT = 1.8f; a.nit = false; a.turboT = 0; emit(FE_EMP, i, a.p, a.vel(), 1, i); hurt(a, .10f, -1); if (i == 0) { post(REDC, 1, "STRUCK BY LIGHTNING"); wrathHits++; hitTally[ev.region][5]++; } continue; }
            hitBy(a, m.p, q.r * (away * 7) - a.vel() * .30f + V(0, 6, 0), .22f, 0); } }
    // what has landed stays there. The same rules as the rocks on the shortcuts: a clip costs speed, anything squarer is a wreck
    bool debris(Car& a, const RoadAt& q) {
        if (a.path || a.invuln > 0 || a.kind == K_TRAFFIC) return false; for (Imp& m : imps) { if (!m.down || m.kind > IM_FALL || fabsf(m.s - a.s) > m.hl + 1.6f || a.p.y - m.p.y > 2.2f) continue; float in = m.w + .92f - fabsf(a.lat - m.lat); if (in <= 0) continue;
            float away = m.kind == IM_FALL ? (float)-m.side : a.lat > m.lat ? 1.0f : -1.0f; if (in > .80f && a.v > 22) { vec3 at = a.p + dirFrom(a.vyaw, 0) * 1.9f - q.r * (away * .5f); hitBy(a, at, q.r * (away * 5) - a.vel() * .45f + V(0, 2, 0), .20f, m.kind == IM_FALL ? 2 : 1); return true; }
            float mv = tmin(in, in < .85f ? .30f : .10f); a.p += q.r * (away * mv); a.lat += away * mv; if (in > .85f) a.v = tmin(a.v, 9.0f); if (a.hitT <= 0) { emit(FE_HIT, a.cid, a.p, a.vel(), .6f); a.v *= .76f; hurt(a, .05f, -1); a.hitT = .4f; } }
        return false; }
    // for the lane choice: how much a lane is worth avoiding. Now and then somebody isn't looking
    float dodge(const Car& a, float L) const {
        float k = 0; if (a.path) return 0; for (const Imp& m : imps) { if (m.kind == IM_SPAN || (m.down && m.kind > IM_FALL)) continue; float ds = m.s - a.s, eta = ds / tmax(a.v, 8.0f); if (ds < -m.hl - 3 || eta > 3.6f || (!m.down && (eta < -m.t - .7f || m.t < (m.kind == IM_FALL ? -3.0f : -2.5f)))) continue; if (a.cid && hash2(a.cid, m.id, 5) % 100 < 12) continue; if (fabsf(m.lat - L) < m.w + 1.5f) k += eta < 1.2f ? 40 : 22; } return k; }
    // where the avalanche has got to beside the road at s: how far up the hill its front is. 0 when it has crossed
    float slideAt(float s) const { return clampf((s - wr.chs) * .50f, 0, 240); }

    void wrathStep(float dt) {
        Car& p = c[0]; for (size_t i = 0; i < imps.size();) { Imp& m = imps[i]; if (m.hold) { i++; continue; } float was = m.t; m.t += dt; if (was < 0 && m.t >= 0) lands(m); if (m.kind != IM_SPAN && !m.passed && p.prog > m.s + m.hl) { m.passed = true; if (m.t > -.35f && p.path == 0 && !p.crashed && state == RUN && p.v > 25) { float gap = fabsf(p.lat - m.lat) - m.w; if (gap < 2.0f || m.t < .5f) closeCall(m.t < .5f ? "JUST IN TIME" : "CLOSE CALL", m.t < .5f ? 80 : 45); } }
            if (m.t > m.life || (m.down && p.prog > m.s + 90)) { imps.erase(imps.begin() + i); continue; } i++; }
        int rg = ev.region; wr.k = damp(wr.k, raging() ? 1.0f : 0.0f, raging() ? .8f : .35f, dt); wr.stormK = tmax(0.0f, wr.stormK - dt * 3); wr.white = damp(wr.white, raging() && chaser(rg) && wr.chs > p.prog - 4 ? 1.0f : 0.0f, wr.st == 3 ? 3.5f : 5.0f, dt);
        if (!wr.st) { if (state != RUN || p.prog < wr.at || p.prog > T->finish - 2300) return; wr.st = 1; wr.t = 0; wr.crashes0 = crashes; wr.chs = p.prog - 330; wr.tws = p.prog + 300; wr.twl = wr.side * 150.0f;
            if (chaser(rg)) { float h[2] = { 0, 0 }; for (int k = 0; k < 10; k++) { RoadAt q = T->at(0, tmin(p.prog + 100 + k * 120, T->P[0].len() - 20)); for (int j = 0; j < 2; j++) { vec3 e = q.p + q.r * (j ? 110.0f : -110.0f); h[j] += T->hAt(e.x, e.z) - q.p.y; } } wr.side = h[1] > h[0] ? 1 : -1; }   // from the high side
            emit(FE_WRATH, 0, p.p, p.vel(), (float)rg); if (!attract) { post(HOT, 2, "%s", wrathName(rg)); static const char* SAY[NREGION] = { "DISPATCH: TWISTER ON THE GROUND AND IT'S CROSSING THE HIGHWAY.", "RANGER STATION: FIRE'S JUMPED THE ROAD. TREES ARE COMING DOWN.", "DISPATCH: THE WHOLE FACE OF SORREL JUST LET GO. OUTRUN IT.", "COAST GUARD: ROGUE SETS COMING OVER THE SEAWALL. BOATS TOO.", "DISPATCH: THE RIM IS GOING. ROCK ON THE ROAD, ALL OF IT.", "DISPATCH: THAT'S AN EARTHQUAKE. STAY OUT FROM UNDER ANYTHING TALL.", "DISPATCH: CINDER PEAK IS ERUPTING. GET OUT OF THERE.", "WEATHER SERVICE: SUPERCELL OVERHEAD. DON'T BE THE TALLEST THING." }; say("%s", SAY[rg]); } }
        if (wr.st > 3) return; wr.t += dt; float vm = p.pf.vmax;
        if (wr.st == 1 && wr.t > WR_BUILD) { wr.st = 2; wr.t = 0; wr.next = 0; if (spans(rg)) giant(p.prog + tmax(p.v, vm * .7f) * WR_RAGE + 60); }
        else if (wr.st == 2) { wr.next -= dt; if (wr.next <= 0 && state == RUN) { hurl(); wr.next = rndr(r, 1.10f, 1.75f) - .10f * diff; } Imp* g = held(); if (g ? p.prog + tmax(p.v, 35.0f) * 3.3f + 20 > g->s : wr.t > WR_RAGE || (state == RUN && T->finish - p.prog < 900)) { wr.st = 3; wr.t = 0; finale(); } }
        else if (wr.st == 3 && wr.t > WR_FIN) { wr.st = 4; if (!p.crashed && crashes == wr.crashes0 && state == RUN && !attract) { post(MINT, 1, "YOU MADE IT THROUGH"); p.heat = p.igT > 0 ? p.heat : 1; p.nitro = 1; link(250, "SURVIVOR"); emit(FE_HEAT, 0, p.p, p.vel(), 1); } return; }
        if (twister(rg) && (rg == R_DESERT || wr.st == 3)) {   // it wanders along ahead of everybody, then comes straight across the road
            if (wr.st < 3) { wr.tws = damp(wr.tws, p.prog + 190 + 55 * sinf(wr.t * .5f), 1.6f, dt); wr.twl = damp(wr.twl, wr.side * (52 + 24 * sinf(wr.t * .8f + 1)), .9f, dt); } else wr.twl -= wr.side * 27 * dt;
            RoadAt q = T->at(0, clampf(wr.tws, 0, T->P[0].len() - 10)); wr.tw = q.p + q.r * wr.twl; wr.tw.y = fabsf(wr.twl) < 14 ? q.p.y : T->hAt(wr.tw.x, wr.tw.z);
            for (int i = 0; i < MAXC; i++) { Car& a = c[i]; if (!a.on || a.parked || a.crashed || a.path || a.fin) continue; float dx = wr.tws - a.prog, dy = wr.twl - a.lat, d = len2d(dx, dy); if (d > 48) continue; float k = 1 - d / 48; k *= k; if (a.kind != K_TRAFFIC) a.p += T->at(0, a.s).r * ((dy > 0 ? 1.0f : -1.0f) * k * (i ? 16 : 11) * dt); if (i == 0) emit(FE_GUST, 0, a.p, a.vel(), k); if (d < 8.5f && a.invuln <= 0) hitBy(a, wr.tw, V(rndr(r, -8, 8), 15, rndr(r, -8, 8)) - a.vel() * .3f, .22f, 3); } }
        if (chaser(rg)) {   // on your heels, or a little up the hill beside you
            float want = wr.st == 3 ? (wr.t < 3.0f ? p.prog + 210 : p.prog - 260) : p.prog - (wr.st == 1 ? 130 : 62 + 26 * sinf(wr.t * .7f)); float v = clampf((want - wr.chs) * 1.3f + p.v, 0, wr.st == 3 && wr.t < 3.0f ? vm * 2.6f : tmax(vm * 1.12f, p.v + 55)); if (p.crashed && wr.st != 3) v = tmin(v, vm * .55f); if (wr.st == 3 && wr.t >= 3.0f) v = 0; wr.chs += v * dt;
            for (int i = 1; i < MAXC; i++) { Car& a = c[i]; if (!a.on || a.parked || a.crashed || a.path || a.fin || a.prog > wr.chs - 10 || (i < 32 && wr.got >> i & 1)) continue; if (i < 32) wr.got |= 1u << i; if (a.invuln > 0 || (i < TRAF0 && hash2(i, impId, 9) % 100 >= 40)) continue; hitBy(a, a.p - T->at(0, a.s).f * 2, T->at(0, a.s).r * (-wr.side * 6.0f) + V(0, 3, 0), .12f, 3); } } }
    void finale() {
        Car& p = c[0]; int rg = ev.region; wr.fin = p.prog; wr.n = 0; if (twister(rg)) { wr.tws = p.prog + tmax(p.v, 35.0f) * 3.7f + 25; wr.twl = wr.side * 74.0f; return; } if (chaser(rg)) { if (!attract) post(HOT, 1, rg == R_LAVA ? "IT'S ON TOP OF YOU" : "HOLD ON"); return; } if (!spans(rg)) { wr.fin = p.prog; if (!attract) post(HOT, 1, "INTO THE BARREL"); return; }
        Imp* m = held(); if (!m) { hurl(); return; } m->hold = false; if (!attract) post(HOT, 1, "GET UNDER IT"); }
    Imp* held() { for (Imp& m : imps) if (m.hold) return &m; return 0; }
    void giant(float s) {   // stood up a long way ahead, before it can be seen, and only comes down when you get there
        for (int k = 0; k < 40 && !clearAt(s, true); k++) s += 28; if (!clearAt(s, true) || T->finish - s < 350) return; int rg = ev.region; Imp& m = imp(IM_SPAN, rg == R_FOREST ? LK_GIANT : rg == R_CANYON ? LK_ARCH : LK_TOWER, s, 0, 0, 0, 2.5f); m.side = wr.side; m.life = 40; m.hold = true; }
    // the barrel: a wave standing over the road, forming ahead of you and falling in behind. How far over it is at s, 0 to 1
    float barrelAt(float s) const { if (ev.region != R_COAST || wr.st != 3) return 0; float ps = c[0].prog, on = smooth(0, 1.2f, wr.t) * smooth(WR_FIN - .2f, WR_FIN - 1.6f, wr.t); if (!clearAt(s, false)) return 0; return on * smooth(wr.fin + 90, wr.fin + 175, s) * smooth(ps + 215, ps + 95, s) * smooth(ps - 34, ps - 14, s); }
