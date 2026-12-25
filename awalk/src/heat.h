// heat.h - the heat line, and dares. Included inside struct Sim (sim.h).
// Racers' tires leave a hot line on the road. Driving exactly along somebody else's charges your heat, and so does anything reckless.
// Full heat can be set off: an outlaw goes faster and the line behind them burns whoever crosses it; a cruiser goes faster and rams harder.
// In the clock events nobody is there to follow, so a pace line is painted on the road instead.
    struct HotPt { vec3 p, r; float s, lat, t; int path; bool fire, gap; };
    static constexpr int HN = 140; static constexpr float HLIFE = 7.0f, IGNITE = 4.5f, RIDE = 1.05f;
    HotPt hot[10][HN]; int hotN[10]; float hotT, fireT[10]; bool hotGap[10]; float rideT, rideSum, rideQ; int rideOn; float ignites; bool cold = false;   // cold: nobody ever sets theirs off, for the tests to compare against

    const HotPt& hp(int o, int k) const { return hot[o][(hotN[o] - 1 - k + HN * 8) % HN]; }   // k back from the newest
    int hotCount(int o) const { return tmin(hotN[o], HN); }
    void heatBegin() { memset(hot, 0, sizeof hot); memset(hotN, 0, sizeof hotN); hotT = rideT = rideSum = rideQ = ignites = 0; rideOn = -1; for (int i = 0; i < 10; i++) { fireT[i] = -99; hotGap[i] = true; } memset(&dare, 0, sizeof dare); dare.wait = 15; dareCash = 0; dareWon = dareLost = 0; }
    bool paced() const { return ev.mode == M_TRIAL || ev.mode == M_RAPID; }
    // the pace line comes and goes, wandering over both sides of the road and in towards the apexes
    bool paceAt(float s, float& lat) const {
        if (!paced() || s < T->start + 120 || s > T->finish - 60 || fmodf(s - T->start, 660) > 520) return false; float cv = 0; for (int k = -2; k <= 2; k++) cv += T->at(0, clampf(s + k * 22, 0, T->P[0].len() - 5)).curv; float ph = (float)(ev.seed % 97);
        lat = clampf(3.3f * sinf(s * .0063f + ph) + 1.7f * sinf(s * .0131f + ph * 1.7f) + cv * 380, -5.7f, 5.7f); return true; }
    bool lineAt(int o, int path, float s, float& lat, float& age, bool& fire) const {
        int n = hotCount(o); for (int k = 0; k + 1 < n; k++) { const HotPt& b = hp(o, k); const HotPt& a = hp(o, k + 1); if (hotT - b.t > HLIFE) return false; if (b.path != path) continue; if (b.s < s) return false; if (b.gap || a.path != path || a.s > s) continue; float u = (s - a.s) / tmax(b.s - a.s, .01f); lat = lerpf(a.lat, b.lat, u); age = hotT - lerpf(a.t, b.t, u); fire = a.fire && b.fire; return true; }
        return false; }
    void addHeat(Car& a, float k) { if (a.igT <= 0 && !a.crashed) { float was = a.heat; a.heat = clampf(a.heat + k, 0, 1); if (a.cid == 0 && was < 1 && a.heat >= 1 && !attract) emit(FE_HEAT, 0, a.p, a.vel(), 1); } }
    void ignite(Car& a) { if (cold || a.heat < 1 || a.igT > 0 || a.crashed || a.empT > 0 || a.out || state != RUN) return; a.igT = IGNITE; a.warnT = 0; a.burnT = 0; emit(FE_IGNITE, a.cid, a.p, a.vel(), 1); if (a.cid == 0) { ignites++; if (!attract) { post(HOT, 1, a.kind == K_COP ? "FULL PURSUIT" : "IGNITION"); link(50, "IGNITION"); } } }
    void heatStep(float dt) {
        hotT += dt; if (state != RUN) { if (state == END) for (int i = 0; i < TRAF0; i++) c[i].igT = tmax(0.0f, c[i].igT - dt); return; }
        for (int i = 0; i < TRAF0; i++) { Car& a = c[i]; if (!a.on || a.parked) continue; a.burnT = tmax(0.0f, a.burnT - dt); if (a.igT > 0) { a.igT = tmax(0.0f, a.igT - dt); a.heat = a.igT / IGNITE; }
            if (i >= 10 || a.kind != K_RACER) continue; if (a.crashed || a.air || a.out || a.fin || a.v < 14) { hotGap[i] = true; continue; }
            if (i) { addHeat(a, dt * (.024f + .012f * diff + (a.drift ? .03f : 0)) * (ev.level <= 3 ? .5f : suspect(a) ? 1.6f : 1)); if (a.heat >= 1 && a.igT <= 0) { a.warnT += dt; if (a.warnT > 1.3f && fabsf(a.sIn) < .5f) ignite(a); } }   // you get a second's warning: the line flashes
            const HotPt& l = hp(i, 0); if (hotN[i] && !hotGap[i] && l.path == a.path && a.s - l.s < 4 && a.s >= l.s) continue; HotPt q; RoadAt w = T->at(a.path, a.s); q.p = a.p; q.r = w.r; q.s = a.s; q.lat = a.lat; q.t = hotT; q.path = a.path; q.fire = a.igT > 0; q.gap = hotGap[i] || (hotN[i] && (l.path != a.path || a.s < l.s)); hotGap[i] = false; if (q.fire) fireT[i] = hotT; hot[i][hotN[i] % HN] = q; hotN[i]++; if (hotN[i] >= HN * 4) hotN[i] -= HN * 2; }
        for (int i = 0; i < TRAF0; i++) { Car& a = c[i]; if (!a.on || a.parked || a.crashed || a.air || a.out || a.fin || a.igT > 0 || a.invuln > 0) continue; for (int o = 0; o < 10; o++) { if (o == i || hotT - fireT[o] > HLIFE) continue; float lat, age; bool fire; if (!lineAt(o, a.path, a.s, lat, age, fire) || !fire || age < .12f || fabsf(a.lat - lat) > 1.30f) continue;
            if (a.burnT <= 0) { emit(FE_BURN, i, a.p, a.vel(), 1, o); if (i == 0) { bool said = false; for (const Msg& m : msgs) said |= m.s[0] == 'Y' && m.s[7] == 'O'; if (!said) post(REDC, 0, "YOU'RE ON FIRE - GET OFF THE LINE"); } else if (o == 0 && !attract) { post(AMBER, 0, a.kind == K_COP ? "COP BURNED" : "RIVAL BURNED"); link(50, "BURNED"); } } a.burnT = .40f; hurt(a, .12f * dt, o); break; } }
        Car& p = c[0]; rideOn = -1; if (p.crashed || p.out || p.fin) { rideT = 0; return; }
        if (p.v > 24 && !p.air) { float lat, age; bool fire; if (p.path == 0 && paceAt(p.s, lat) && fabsf(p.lat - lat) < RIDE) rideOn = 10; for (int o = 1; o < 10 && rideOn < 0; o++) if (c[o].on && lineAt(o, p.path, p.s, lat, age, fire) && !fire && age > .08f && fabsf(p.lat - lat) < RIDE) rideOn = o; }
        if (rideOn >= 0) { rideT += dt; rideSum += dt; rideQ += dt; addHeat(p, dt * (.13f + .09f * clampf(rideT / 3, 0, 1))); dareHit(1, dt); if (rideQ > 2.5f) { rideQ = 0; link(25, "ON THE LINE"); } } else { rideT = tmax(0.0f, rideT - dt * 3); rideQ = 0; }
        float g = p.drift ? .06f : 0; if (p.kind == K_RACER && p.path == 0 && p.lat < -.8f && p.lat > -HW && p.v > 40) g += .035f; if (g > 0) addHeat(p, g * dt); else if (rideOn < 0 && p.heat < 1 && p.igT <= 0) p.heat = tmax(0.0f, p.heat - .012f * dt); dareStep(dt); }
    // burning lines ahead of a driver, for the lane choice
    int firesAhead(const Car& a, float* lat, int most) const { int n = 0; for (int o = 0; o < 10; o++) { if (o == a.cid || hotT - fireT[o] > HLIFE || a.igT > 0) continue; for (int k = 0; k < 3 && n < most; k++) { float l, age; bool f; if (lineAt(o, a.path, a.s + 8 + k * (10 + a.v * .45f), l, age, f) && f) lat[n++] = l; } } return n; }

    // ---- dares: somebody on the radio bets you can't. Taking one is optional; a crash loses it
    enum { D_NEAR, D_LINE, D_DRIFT, D_PASS, D_RAM, D_SPEED, NDARE };
    struct Dare { int st, type, who, stake; float t, all, got, need, v, wait; } dare; int dareCash, dareWon, dareLost;   // st: 0 none, 1 offered, 2 on
    const char* driver(int i) const { static const char* N[17] = { "VESPER", "KNOX", "MARLOW", "JINX", "CASPIAN", "ODETTE", "RAZO", "TULLY", "WREN", "HOLLIS", "DEKKER", "SABLE", "QUILL", "OTIS", "MAGPIE", "BRANDT", "LUX" }; return i < 0 ? "DISPATCH" : N[(i * 5 + ev.seed) % 17]; }
    int stakeOf() const { float l = lv20(ev.level); return (int)((2600 + l * 2100 + l * l * 50) * .08f) / 50 * 50; }
    void dareHit(int type, float k) { if (dare.st == 2 && dare.type == type) dare.got += k; }
    void dareEnd(bool win) { if (dare.st != 2) return; dare.st = 0; dare.wait = 16 + 12 * rn(); dareCash += win ? dare.stake : -dare.stake; if (win) { dareWon++; post(MINT, 1, "DARE WON  +$%d", dare.stake); addHeat(c[0], .5f); } else { dareLost++; post(REDC, 1, "DARE LOST  -$%d", dare.stake); } emit(FE_DARE, 0, c[0].p, c[0].vel(), win ? 1.0f : 2.0f); }
    bool offerDare(int type) {   // false if it makes no sense right now
        Car& p = c[0]; Dare d; memset(&d, 0, sizeof d); d.type = type; d.st = 1; d.t = d.all = 6; d.who = -1; d.stake = stakeOf(); int ah = -1, any = -1; float best = 150; for (int i = 1; i < 10; i++) if (c[i].on && c[i].kind == K_RACER && !c[i].out && !c[i].fin && !c[i].crashed) { any = i; float g = c[i].prog - p.prog; if (g > 6 && g < best) { best = g; ah = i; } }
        if (playerCop || any < 0) d.who = -1; else d.who = ah > 0 ? ah : any; switch (type) {
        case D_NEAR: d.need = 3; break; case D_LINE: if (ah < 0 && !paced()) return false; d.need = 4; break; case D_DRIFT: d.need = 160; break;
        case D_PASS: if (ah < 0 || (ev.mode != M_RACE && ev.mode != M_HOT && ev.mode != M_DUEL)) return false; d.need = 1; break;
        case D_RAM: { if (!pursuit(ev.mode)) return false; bool foe = false; for (int i = 1; i < TRAF0; i++) if (c[i].on && !c[i].parked && !c[i].crashed && !c[i].out && (c[i].kind == K_COP) != playerCop && fabsf(c[i].prog - p.prog) < 160) foe = true; if (!foe) return false; d.need = 3; break; }
        default: d.need = 6; d.v = floorf(p.pf.vmax * .93f * KMH / 10) * 10 / KMH; } dare = d; emit(FE_DARE, 0, p.p, p.vel(), 0); return true; }
    void takeDare() { if (dare.st != 1 || c[0].crashed) return; dare.st = 2; dare.t = dare.all = 22; dare.got = 0; emit(FE_BEEP, 0, c[0].p, c[0].p, 1); }
    void dareStep(float dt) {
        if (attract || state != RUN) return; Car& p = c[0]; float left = T->finish - p.prog;
        if (dare.st == 0) { dare.wait -= dt; if (dare.wait <= 0) { dare.wait = 1.5f; if (left > 2200 && !p.crashed) offerDare(rnd32(r) % NDARE); } return; }
        dare.t -= dt; if (dare.st == 1) { if (dare.t <= 0) { dare.st = 0; dare.wait = 12 + 10 * rn(); } return; }
        if (dare.type == D_DRIFT && p.drift) dare.got += p.v * dt; if (dare.type == D_SPEED && p.v >= dare.v) dare.got += dt; if (dare.type == D_PASS) { const Car& o = c[dare.who]; if (!o.on || o.out || o.fin || o.crashed || p.prog > o.prog + 3) dare.got = 1; }
        if (dare.got >= dare.need) dareEnd(true); else if (dare.t <= 0) dareEnd(false); }
    void dareText(char* b, size_t n, bool mph) const { float v = dare.v * KMH; switch (dare.type) { case D_NEAR: snprintf(b, n, "3 NEAR MISSES"); break; case D_LINE: snprintf(b, n, "4 SECONDS ON A HEAT LINE"); break; case D_DRIFT: snprintf(b, n, "DRIFT 160 METERS"); break; case D_PASS: snprintf(b, n, "GET PAST ME"); break; case D_RAM: snprintf(b, n, "3 HARD RAMS"); break; default: snprintf(b, n, "6 SECONDS OVER %d %s", (int)(mph ? v * .6214f + .5f : v + .5f), mph ? "MPH" : "KM/H"); } }
