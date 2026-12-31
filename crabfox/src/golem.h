// golem.h - goochie: the MAGMA GOLEM: rises out of the lava at the end of Volcano Core. One hand attacks in quick patterns
// while the other covers the diamond in its chest, then they swap. The screen is cut into six: left / right, top / middle /
// bottom; a blow takes one, two or three of them and magma balls fly at the ones left over. The diamond is the only thing that
// hurts it. In its last quarter: both fists at once, then pillars knocked over at you, small heads firing in step.
// This file is included inside struct Game (game.h). golem_model.h draws it.
    enum { SK_PUNCH, SK_SLAM, SK_SWIPE, SK_PILLAR };
    struct Strike { int kind, cells, hand; float tWarn, tHit; vec3 a, b; float r, dir; u32 seed; bool landed, hit; };   // a, b: a pillar's ends as it reaches you
    struct GHead { vec3 p; float hp, t, flash, dead, open; };   // dead: seconds until it's back (0: alive)
    struct GHandS { vec3 p, F, B; float s, curl, heat, flash, flinch; };
    enum { GP_INTRO, GP_FIGHT, GP_DYING };
    struct Golem { bool on = false, rage = false, summoned = false, waved = false, dead = false; int phase = 0, atk = 0, seg = 0, vol = 0, combos = 0, lastCell = -1; float t = 0, hp = 1, maxhp = 1, y = -50, next = 0, mouth = 0, flash = 0, dia = 0, cover = 1, exposed = 0; vec3 at = { 0, 0, 0 }; GHandS h[2]; GHead head[3]; } gol;
    std::vector<Strike> stk; struct Sched { float t; int k, a; }; std::vector<Sched> gsch;   // magma and volleys waiting for their moment
    int aimGol = 0, golHits = 0, golStrikes = 0, golBalls = 0; bool golFlip = false;   // aimGol: 0 nothing, 1 the diamond, 2 rock, 3.. a small head
    static constexpr float GOL_HP = 500, GOL_Z = -30, GOL_FOOT = -12.5f; static inline const float GCELL_H = (PY1 - PY0) / 3;
    static vec3 cellAt(int c) { return V((c & 1 ? 1 : -1) * PX * .5f, PY0 + GCELL_H * ((c >> 1) + .5f), 0); }   // cells 0 1 the bottom pair, 2 3 the middle, 4 5 the top; odd ones on the right
    static int cellOf(float x, float y) { return (x > 0 ? 1 : 0) + 2 * clampi((int)((y - PY0) / GCELL_H), 0, 2); }
    vec3 golDia() const { return gol.at + GDIA + V(0, 0, 1); }
    void golReset() { gol = Golem(); stk.clear(); gsch.clear(); aimGol = 0; golHits = golStrikes = golBalls = 0; }
    void spawnGolem() {
        golReset(); Golem& G_ = gol; G_.on = true; G_.hp = G_.maxhp = GOL_HP; G_.at = V(0, -50, GOL_Z); for (int k = 0; k < 2; k++) { GHandS& h = G_.h[k]; h.p = V(k ? 20.0f : -20.0f, -40, GOL_Z + 12); h.F = V(0, 0, 1); h.B = V(0, 1, 0); h.s = 1.6f; h.curl = .4f; h.heat = h.flash = h.flinch = 0; } for (GHead& h : G_.head) h = { V(0, -40, GOL_Z), 0, 0, 0, 1e9f, 0 };
        say("!! MAGMA GOLEM !!", V(1, .45f, .15f), "shoot the diamond"); bannerT = 3.4f; snd(S_WARN, .6f, 0, .7f); snd(S_BIGBOOM, .8f, 0, .6f); commNow(L_GOLEM, NL(L_GOLEM), true); shake = tmax(shake, 1.1f); pils.clear();
    }
    // is (x, y) being hit by this one, tau seconds from now?
    bool strikeTouch(const Strike& s, float x, float y, float tau, float pad = 0) const {
        const float d = time + tau - s.tHit;
        if (s.kind == SK_PILLAR) { float z = d * speed; if (fabsf(z) > 1.6f) return false; vec3 e = s.b - s.a; float u = clampf(((x - s.a.x) * e.x + (y - s.a.y) * e.y) / tmax(.01f, e.x * e.x + e.y * e.y), 0, 1); float dx = (x - s.a.x - e.x * u) / (s.r + .75f + pad), dy = (y - s.a.y - e.y * u) / (s.r + .35f + pad); return dx * dx + dy * dy < 1; }
        if (d < -.03f || d > (s.kind == SK_SWIPE ? .2f : .13f)) return false; for (int c = 0; c < 6; c++) if (s.cells >> c & 1) { vec3 m = cellAt(c); if (fabsf(x - m.x) < PX * .5f - .45f + pad && fabsf(y - m.y) < GCELL_H * .5f - .2f + pad) { if (s.kind == SK_SWIPE && fabsf(x - swipeX(s, d)) > 5 + pad) continue; return true; } }
        return false;
    }
    static float swipeX(const Strike& s, float d) { return s.dir * (-16 + 32 * clampf((d + .15f) / .4f, 0, 1)); }   // where the sweeping hand is
    void addStrike(int kind, int cells, int hand, float in, float warn) { Strike s; s.kind = kind; s.cells = cells; s.hand = hand; s.tHit = time + in; s.tWarn = s.tHit - warn; s.r = 1.25f; s.dir = hand ? -1.0f : 1.0f; s.seed = rnd32(g_rng); s.landed = s.hit = false; s.a = s.b = V(0, 0, 0); stk.push_back(s); golStrikes++; }
    void addPillar(int how, float in, float warn) {   // 0 1 2 lying across the bottom, middle, top; 3 4 the diagonals; 5 6 7 rammed in upright, left, middle, right
        addStrike(SK_PILLAR, 0, how & 1, in, warn); Strike& s = stk.back();
        if (how < 3) { float y = PY0 + GCELL_H * (how + .5f); s.a = V(-17, y, 0); s.b = V(17, y, 0); } else if (how < 5) { float d = how == 3 ? 1.0f : -1.0f; s.a = V(-15 * d, -8.5f, 0); s.b = V(15 * d, 9.5f, 0); } else { float x = (how - 6) * 5.0f; s.a = V(x, SEA_Y - 1, 0); s.b = V(x, 13, 0); }
        s.dir = how < 3 ? (float)((stk.back().seed & 1) ? 1 : -1) : how == 3 ? 1.0f : -1.0f;
    }
    // a magma ball that gets to (x, y) on your plane in `in` seconds, thrown from p
    void magmaBall(vec3 p, float x, float y, float in) {
        if (bu.size() > 2500) return; Bullet b; b.v = (V(x, y, .1f) - p) * (1 / in); b.p = p; b.col = LAVA; b.r = .8f; b.curl = 0; b.accel = 0; b.maxS = 60; b.age = 0; b.grazed = false; b.hard = true; b.magma = true; bu.push_back(b); golBalls++;
        spark(p, LAVA, 8, 9); snd(S_ESHOT, .4f, x / 12, .55f);
    }
    static constexpr float MAGMA_T = 1.0f, VOL_T = 1.5f;
    // the balls after a blow land in what was left free by it, half a second on: one at each of two safe cells, and one at you
    void queueMagma(int cells, float hitIn, int n) { gsch.push_back({ time + hitIn + .42f - MAGMA_T, 0, cells | n << 8 }); }
    void throwMagma(int a) {
        int cells = a & 63, n = a >> 8, safe[6], ns = 0; for (int c = 0; c < 6; c++) if (!(cells >> c & 1)) safe[ns++] = c; vec3 from = gol.at + V(0, 22.5f, 6); gol.mouth = 1;
        for (int i = 0; i < n && ns > 0; i++) { int j = rndi(ns); vec3 m = cellAt(safe[j]); safe[j] = safe[--ns]; magmaBall(from + V((i - .5f) * 1.2f, 0, 0), m.x + rnd(-2.4f, 2.4f), m.y + rnd(-.5f, .5f), MAGMA_T); }
        magmaBall(from, clampf(pp.x + pv.x * .12f, -PX, PX), clampf(pp.y + pv.y * .12f, PY0, PY1), MAGMA_T);
    }
    // the small heads fire together: every shot is thrown so the whole pattern arrives on your plane at the same moment
    void volleyShot(vec3 p, float x, float y, float in) { vec3 d = V(x, y, .1f) - p; float l = len(d); shoot(p - d * (1 / l), d * (1 / l), l / in, LAVA, .42f); }
    void volley(int k, int wave_) {
        vec3 from[3]; int n = 0; for (const GHead& h : gol.head) if (h.dead <= 0) from[n++] = h.p + V(0, -1.2f, 2.8f); if (!n) return; for (GHead& h : gol.head) h.open = 1; redP = .15f; beginVolley(); int sh = 0; auto S = [&](float x, float y) { if (fabsf(x) < 12 && y > -7 && y < 8.5f) volleyShot(from[sh % n], x, y, VOL_T); };
        if (k % 3 == 0) { for (int arm = 0; arm < 6; arm++) { sh = arm; float a = arm * PI / 3 + wave_ * (gol.vol & 1 ? .24f : -.24f); for (int i = 0; i < 6; i++) { float r = 2.2f + i * 1.75f; S(cosf(a) * r, .5f + sinf(a) * r); } } }   // a turning six-armed wheel, each head two arms
        else if (k % 3 == 1) { if (wave_ == 0) for (int c = -2; c <= 2; c++) { sh = c + 2; for (int i = 0; i < 8; i++) S(c * 4.2f, -5.5f + i * 1.7f); } else if (wave_ == 1) for (int r = 0; r < 3; r++) { sh = r; for (int i = 0; i < 12; i++) S(-10 + i * 1.8f, -3.6f + r * 4.0f); } else if (wave_ == 2) for (int c = -2; c <= 3; c++) { sh = c + 2; for (int i = 0; i < 8; i++) S(c * 4.2f - 2.1f, -5.5f + i * 1.7f); } else for (int r = 0; r < 2; r++) { sh = r; for (int i = 0; i < 12; i++) S(-10 + i * 1.8f, -1.6f + r * 4.0f); } }   // bars standing, lying, standing between
        else { static const float C[3][2] = { { -5.6f, 1.6f }, { 5.6f, 1.6f }, { 0, -1.6f } }; float R = 1.7f + wave_ * 1.5f; int m = 7 + wave_ * 4; for (int q = 0; q < 3; q++) { sh = q; for (int i = 0; i < m; i++) { float a = i * 2 * PI / m + wave_ * .3f; S(C[q][0] + cosf(a) * R, C[q][1] + sinf(a) * R); } } }   // three flowers opening through each other, a head each
        endVolley(); enemyShotSound(from[0]); snd(S_ESHOT, .3f, 0, .7f);
    }
    bool golHeadsUp() const { for (const GHead& h : gol.head) if (h.dead <= 0) return true; return false; }
    float queueVolley(float in) { if (!golHeadsUp()) return 0; int k = gol.vol++; for (int w = 0; w < 4; w++) gsch.push_back({ time + in + w * .42f, 1, k * 8 + w }); return in + 3 * .42f + VOL_T; }   // when the last of it has gone by
    // what the attacking hand does next: three or four blows on a quick beat
    void planCombo() {
        Golem& G_ = gol; const float beat = .80f, warn = .95f; int h = G_.atk, me = cellOf(pp.x, pp.y); float in = 1.0f; int style = rndi(4); if (G_.combos < 2) style = G_.combos; int n = 3 + (G_.hp < G_.maxhp * .7f);
        for (int i = 0; i < n; i++) { int c; int side = style == 3 ? i & 1 : me & 1;
            if (style == 0) { c = i == 0 ? me : rndi(6); if (c == G_.lastCell) c = (c + 2) % 6; addStrike(SK_PUNCH, 1 << c, h, in, warn); queueMagma(1 << c, in, i & 1); G_.lastCell = c; }   // quick jabs, the first at you
            else if (style == 1) { int m = i & 1 ? 1 : 0; m = 1 << (side ^ m) << 2 | 1 << (side ^ m) << (i & 2 ? 0 : 4); addStrike(SK_PUNCH, m, h, in, warn); queueMagma(m, in, 1); }   // two at a time, one side then the other
            else if (style == 2) { int row = i == 0 ? me >> 1 : (me / 2 + i) % 3; addStrike(SK_SWIPE, 3 << row * 2, h, in, warn); stk.back().dir *= i & 1 ? -1.0f : 1.0f; queueMagma(3 << row * 2, in, 1); }   // sweeping a whole row
            else { addStrike(SK_SLAM, 21 << side, h, in + i * .12f, warn + .1f); queueMagma(21 << side, in + i * .12f, 1); }   // the flat of the hand down one whole side
            in += beat; }
        if (style != 3) { int s = rndi(2); addStrike(SK_SLAM, 21 << s, h, in + .15f, warn + .1f); queueMagma(21 << s, in + .15f, 1); in += beat + .15f; }   // and a big one to finish
        G_.combos++; G_.next = time + in + .25f; G_.seg = 1;
    }
    void planRage() {
        Golem& G_ = gol; float in = .8f; if ((G_.seg & 1) == 0) {   // both fists, on the same beat
            for (int i = 0; i < 4; i++) { int me = i == 0 ? cellOf(pp.x, pp.y) : rndi(6), a = me, b = (a ^ 1); b = (b + 2 * (1 + rndi(2))) % 6; if (a & 1) { int t = a; a = b; b = t; } addStrike(SK_PUNCH, 1 << a, 0, in, .85f); addStrike(SK_PUNCH, 1 << b, 1, in, .85f); if (i & 1) queueMagma(1 << a | 1 << b, in, 1); in += .62f; }
        } else {   // no fists: pillars knocked over at you
            in = 1.25f; int prev = -1; for (int i = 0; i < 4; i++) { int k = i == 0 ? cellOf(0, pp.y) >> 1 : rndi(8); if (k == prev) k = (k + 3) % 8; prev = k; addPillar(k, in, 1.2f); in += .78f; } }
        float v = (G_.seg & 1) ? queueVolley(in - .9f) : 0; G_.seg++; G_.next = time + tmax(in + .1f, v - .5f);
    }
    void hitGolem(float dmg, vec3 at) {
        Golem& G_ = gol; if (G_.phase != GP_FIGHT) return; G_.hp -= dmg * (G_.rage ? .6f : 1.0f); G_.dia = .06f; zap = tmin(1.0f, zap + .004f); spark(at, V(.7f, .95f, 1), 2, 11); score += 10 * mult; if (hitSnd <= 0) { snd(S_HIT, .28f, at.x / 20, 1.5f); hitSnd = .05f; }
        if (!G_.summoned && G_.hp < G_.maxhp * .65f) { G_.summoned = true; for (GHead& h : G_.head) h.dead = .01f; notice("LITTLE GOLEMS", V(1, .55f, .2f), "they fire together"); }
        if (!G_.rage && G_.hp < G_.maxhp * .25f && G_.hp > 0) { G_.rage = true; G_.seg = 0; if (hp < MAX_HP) { hp++; notice("SHELL MENDED", V(1, .6f, .5f), "+1"); snd(S_HEAL, .6f); } stk.clear(); gsch.clear(); G_.next = time + 1.3f; for (GHead& h : G_.head) if (h.dead > 0) h.dead = .01f; say("IT'S FURIOUS", V(1, .25f, .15f), ""); commNow(L_GOLEMRAGE, NL(L_GOLEMRAGE)); snd(S_BIGBOOM, .9f, 0, .5f); snd(S_WARN, .5f, 0, .6f); shake = 1.4f; flash = .35f; for (Bullet& b : bu) if (b.fade == 0) b.fade = .001f; }
        if (G_.hp <= 0) { G_.hp = 0; G_.phase = GP_DYING; G_.t = 0; stk.clear(); gsch.clear(); for (GHead& h : G_.head) if (h.dead <= 0) { explode(h.p, false, V(.4f, .3f, .28f)); h.dead = 1e9f; }
            int nb = 0; for (Bullet& b : bu) if (b.fade == 0) { spark(b.p, b.col, 1, 2); nb++; b.fade = .001f; } int healed = tmin(2, MAX_HP - hp); hp += healed; kills++; score += 8000LL * mult + nb * 10; zap = 1; zapFlash = .35f; flash = .6f; shake = 1.6f; snd(S_BIGBOOM, 1, 0, .5f); snd(S_HEAL, .6f); invuln = tmax(invuln, 4.0f);
            notice("SHATTERED", V(1, .7f, .3f), healed ? "shell mended" : "+8000"); commNow(L_GOLEMDEAD, NL(L_GOLEMDEAD)); for (int i = 0; i < 40; i++) { Debris d; d.p = golDia(); d.v = V(rnd(-14, 14), rnd(-2, 18), rnd(2, 20)); d.axis = norm(V(rnd(-1, 1), rnd(-1, 1), rnd(-1, 1))); d.ang = 0; d.spin = rnd(4, 12); d.life = rnd(1.5f, 3); d.size = rnd(.2f, .6f); d.col = V(.6f, .95f, 1); de.push_back(d); } }
    }
    void hitGolHead(int i, float dmg, vec3 at) { GHead& h = gol.head[i]; if (h.dead > 0) return; h.hp -= dmg; h.flash = .07f; spark(at, V(1, .6f, .3f), 4, 7); if (hitSnd <= 0) { snd(S_HIT, .2f, at.x / 20, .8f); hitSnd = .05f; }
        if (h.hp <= 0) { h.dead = 10; explode(h.p, false, V(.4f, .3f, .28f)); zap = tmin(1.0f, zap + ZAP_KILL); zapFlash = .35f; long long pts = 400LL * mult; score += pts; popup(h.p + V(0, 3, 0), V(1, .75f, .4f), "%lld", pts); } }
    // what a shot along d meets first: a hand, a small head, the diamond, or its body
    int golemRay(vec3 o, vec3 d, float* tOut) const {
        *tOut = 1e9f; if (!gol.on || gol.phase == GP_DYING) return 0; int what = 0; auto ball = [&](vec3 c, float r, int id) { vec3 oc = o - c; float b = dot(oc, d), q = b * b - dot(oc, oc) + r * r; if (q < 0) return; float t = -b - sqrtf(q); if (t > 0 && t < *tOut) { *tOut = t; what = id; } };
        ball(golDia(), GDIA_R + .2f, 1); for (int i = 0; i < 3; i++) if (gol.head[i].dead <= 0) ball(gol.head[i].p, 2.6f, 3 + i);
        for (const GHandS& h : gol.h) { ball(h.p, 1.75f * h.s, 2); ball(h.p + h.F * (2.6f * h.s * (1 - h.curl * .7f)), 1.5f * h.s, 2); }
        ball(gol.at + V(0, 12, -3), 9.0f, 2); ball(gol.at + V(0, 24, 1), 4.2f, 2); return what;
    }
    void updateGolem(float dt) {
        Golem& G_ = gol; if (!G_.on) return; G_.t += dt; G_.flash -= dt; G_.dia -= dt; G_.mouth = tmax(G_.phase == GP_DYING ? .8f : G_.rage ? .35f : 0.0f, G_.mouth - dt * 1.8f); const bool on = alive && phase == PH_PLAY;
        if (G_.phase == GP_INTRO) { float u = smooth(.3f, 2.9f, G_.t); G_.at.y = -50 + (GOL_FOOT + 50) * u; if (G_.t < 2.9f) shake = tmax(shake, .55f); if (rnd() < dt * 40) spark(V(rnd(-12, 12), SEA_Y + 1, GOL_Z + rnd(2, 9)), LAVA, 3, 14); if (G_.t > 2.6f) G_.mouth = 1; if (G_.t - dt < 2.7f && G_.t >= 2.7f) { snd(S_BIGBOOM, .9f, 0, .45f); snd(S_DIVE, .7f, 0, .3f); } if (G_.t > 3.7f) { G_.phase = GP_FIGHT; G_.t = 0; G_.next = time + .2f; } }
        else if (G_.phase == GP_DYING) { G_.at.y = GOL_FOOT - 34 * powf(smooth(.8f, 4.2f, G_.t), 1.5f) + 0; G_.at.x = sinf(time * 43) * .35f; G_.flash = fmodf(G_.t, .3f) < .1f ? .05f : 0; shake = tmax(shake, .6f); if (fmodf(G_.t, .16f) < dt && G_.t < 3.4f) explode(G_.at + V(rnd(-12, 12), rnd(4, 26), 9), rnd() < .25f, V(.4f, .3f, .28f)); if (G_.t > 4.4f) { G_.on = false; G_.dead = true; hz.clear(); return; } }
        else if (on) {
            G_.at.x = sinf(time * .5f) * 1.6f; G_.at.y = GOL_FOOT + sinf(time * 1.1f) * .4f;
            if (time >= G_.next) { if (G_.rage) planRage(); else if (G_.seg == 0) planCombo(); else { G_.atk ^= 1; G_.seg = 0; G_.exposed = 1.5f; float v = queueVolley(.1f); G_.next = time + tmax(1.35f, v - 1.0f); } }   // the hands swap: the diamond's open for a moment
            for (size_t i = 0; i < gsch.size();) if (time >= gsch[i].t) { Sched s = gsch[i]; gsch.erase(gsch.begin() + i); if (s.k == 0) throwMagma(s.a); else volley(s.a / 8, s.a % 8); } else i++;
        }
        G_.exposed -= dt;
        for (int i = 0; i < 3; i++) { GHead& h = G_.head[i]; h.flash -= dt; h.open = tmax(0.0f, h.open - dt * 2.5f); if (h.dead > 0) { h.dead -= dt; if (h.dead <= 0 && G_.phase == GP_FIGHT) { h.dead = 0; h.hp = 9; h.t = 0; h.p = G_.at + V((i - 1) * 6.0f, 24, 3); snd(S_DIVE, .3f, (i - 1) * .5f, .6f); } else if (h.dead <= 0) h.dead = 1e9f; continue; }
            h.t += dt; float a = time * .55f + i * 2.0944f; h.p = damp(h.p, V(cosf(a) * 19, 4 + sinf(a) * 9, GOL_Z + 7), 3, dt); }
        for (Strike& s : stk) {
            if (!s.landed && time >= s.tHit) { s.landed = true; vec3 m = s.kind == SK_PILLAR ? (s.a + s.b) * .5f : V(0, 0, 0); int c = 0; if (s.kind != SK_PILLAR) { for (int k = 0; k < 6; k++) if (s.cells >> k & 1) { m += cellAt(k); c++; } m = m * (1.0f / tmax(1, c)); }
                snd(s.kind == SK_SWIPE ? S_ROLL : S_BOOM, s.kind == SK_SWIPE ? .7f : .55f, m.x / 14, s.kind == SK_SLAM ? .5f : .7f); shake = tmax(shake, s.kind == SK_SLAM ? .75f : .5f); G_.h[s.hand ^ 1].flinch = .45f; if (s.kind != SK_SWIPE) spark(m + V(0, 0, -1), V(1, .6f, .2f), 14, 14); }
            if (on && !s.hit && strikeTouch(s, pp.x, pp.y, 0) && (s.kind == SK_PILLAR ? invuln <= 0 && !god : vulnerable())) { s.hit = true; golHits++; hurtBy = 1; hurtPlayer(); }
        }
        for (size_t i = 0; i < stk.size();) if (time > stk[i].tHit + .45f) stk.erase(stk.begin() + i); else i++;
        for (int k = 0; k < 2; k++) updateHand(k, dt);
    }
    // each hand: striking if it has a blow due, else covering the diamond (or drawn back, fist up, when it's the attacker)
    void updateHand(int k, float dt) {
        Golem& G_ = gol; GHandS& h = G_.h[k]; const float side = k ? 1.0f : -1.0f; h.flash -= dt; h.flinch -= dt; const Strike* s = nullptr; for (const Strike& q : stk) if (q.hand == k && q.kind != SK_PILLAR && time > q.tHit - .62f && time < q.tHit + .22f && (!s || q.tHit < s->tHit)) s = &q;
        vec3 p, F_, B_; float sc = 1.55f, curl, kP = 9; const bool attacker = G_.rage || k == G_.atk; const float bob = sinf(time * 2.1f + k * 2) * .8f;
        if (s) { vec3 m = V(0, 0, 0); int n = 0; for (int c = 0; c < 6; c++) if (s->cells >> c & 1) { m += cellAt(c); n++; } m = m * (1.0f / tmax(1, n)); float d = time - s->tHit, u = clampf((d + .62f) / .62f, 0, 1); float go = u < .62f ? 0 : powf((u - .62f) / .38f, 2.2f); h.heat = damp(h.heat, 1.0f, 12, dt);
            if (s->kind == SK_PUNCH) { vec3 w = V(m.x * 1.5f + side * 3, m.y * 1.3f + 2, -21), e = V(m.x, m.y, -5.6f); p = mix(w, e, go); F_ = norm(e - w + V(0, 0, 6)); B_ = V(0, 1, 0); curl = 1; sc = n > 1 ? 2.1f : 1.65f; }
            else if (s->kind == SK_SLAM) { vec3 w = V(m.x * 1.7f, 9, -16), e = V(m.x, -1.4f, -4.6f); p = mix(w, e, go); F_ = norm(V(0, 1, -.35f + .5f * go)); B_ = V(0, 0, -1); curl = .06f; sc = 1.75f; }
            else { p = V(d < -.15f ? -s->dir * 16 : swipeX(*s, d), m.y, -4.4f); if (d < -.15f) p.z = -13; F_ = norm(V(s->dir * .35f, .12f, 1)); B_ = V(0, 1, 0); curl = .12f; sc = 1.5f; kP = d < -.15f ? 10.0f : 60.0f; }
            if (go > 0) kP = 60; else if (s->kind != SK_SWIPE) kP = 13; }
        else { h.heat = damp(h.heat, 0.0f, 4, dt);
            if (G_.phase != GP_FIGHT) { bool fall = G_.phase == GP_DYING; p = fall ? V(side * (15 + G_.t * 3), 4 - G_.t * G_.t * 5, GOL_Z + 14) : V(side * 16, G_.at.y + 14 + bob, GOL_Z + 13); F_ = V(-side * .3f, fall ? -.4f : .9f, .5f); B_ = V(0, .3f, -1); curl = fall ? .2f : .3f; kP = 5; }
            else if (attacker) { p = V(side * 13.5f, 4 + bob, GOL_Z + 13); F_ = norm(V(-side * .25f, .25f, 1)); B_ = V(0, 1, -.2f); curl = 1; }
            else { vec3 d = golDia(); float open = G_.exposed > 0 ? 1.0f : 0.0f, fl = clampf(h.flinch / .3f, 0, 1); p = d + V(sinf(time * 1.35f) * 2.7f + side * (1.0f + open * 9), sinf(time * 2.0f + 1) * 1.7f - .3f + fl * 4.6f - open * 1.5f, 3.6f); F_ = norm(V(-side, .16f + .5f * fl, .05f)); B_ = V(0, .1f, 1); curl = .10f; sc = 1.6f; kP = fl > 0 ? 11.0f : 6.0f; } }
        h.p = damp(h.p, p, kP, dt); h.F = norm(damp(h.F, norm(F_), 14, dt)); h.B = damp(h.B, B_, 14, dt); h.s = damp(h.s, sc, 8, dt); h.curl = damp(h.curl, curl, 16, dt);
    }
    void drawGolem(FrameDesc& F) const {
        const Golem& G_ = gol; if (!G_.on) return; std::vector<Vtx>& o = F.dyn; std::vector<Vtx>& g = F.glow;
        gBody(o, g, G_.at, time, G_.mouth, G_.flash > 0 ? 1.0f : 0.0f, G_.dia > 0 ? 1.0f : 0.0f, G_.hp / G_.maxhp, G_.rage || G_.phase == GP_DYING, cam); jLight(F, V(0, SEA_Y + 3, GOL_Z + 12), 30, LAVA * .9f);
        for (int k = 0; k < 2; k++) { const GHandS& h = G_.h[k]; Xf x; vec3 z = norm(h.F), y = norm(h.B - z * dot(h.B, z)); x.o = h.p; x.Z = z * h.s; x.Y = y * h.s; x.X = cross(y, z) * h.s; size_t s0 = o.size(); gHand(o, g, x, k ? -1.0f : 1.0f, h.curl, time, h.flash, h.heat, cam); hzMelt(o, s0); }
        for (int i = 0; i < 3; i++) if (G_.head[i].dead <= 0) { const GHead& h = G_.head[i]; gHead(o, g, h.p, 2.0f, h.open, time + i, h.flash > 0 ? 1.0f : 0.0f, G_.rage ? 1.0f : .3f, 70 + i * 11, cam); sprite(g, h.p + V(0, -2.6f, 0), 2.4f, G_SOFT, LAVA, .5f); }
        for (const Strike& s : stk) { float d = time - s.tHit, w = clampf((time - s.tWarn) / tmax(.01f, s.tHit - s.tWarn), 0, 1); if (time < s.tWarn) continue; const float near_ = smooth(.55f, 1, w), bl = .6f + .4f * sinf(time * (18 + 22 * near_)); vec3 col = d > -.05f ? V(1, 1, .8f) : mix(V(1, .75f, .2f), V(1, .18f, .08f), near_); float al = d > 0 ? clampf(1 - d / .2f, 0, 1) : .35f + .65f * w * bl;
            if (s.kind == SK_PILLAR) {   // knocked over at the far end, tumbling into place as it comes down the lane at you
                float z = d * speed, fall = smooth(0, 1, (time - s.tWarn) / tmax(.01f, (s.tHit - s.tWarn) * .55f)); z = tmax(z, GOL_Z + 7); vec3 m = (s.a + s.b) * .5f, e = s.b - s.a; float L = len(e), aim_ = atan2f(e.y, e.x), a; bool up = fabsf(e.x) < .1f; if (up) { a = PI / 2; m.y += 32 * (1 - fall); } else { a = PI / 2 + (aim_ - PI / 2) * fall; m = mix(V(s.dir * -13, 4, 0), m, fall); if (s.dir < 0 && s.a.y == s.b.y) a = PI / 2 + (PI - PI / 2) * fall; }
                vec3 u = V(cosf(a), sinf(a), 0) * (L * .5f); m.z = z; size_t s0 = o.size(); gPillar(o, g, m - u, m + u, s.r, s.seed, cam); hzMelt(o, s0);
                if (d < 0) { vec3 n = norm(V(-e.y, e.x, 0)) * (s.r + .3f); for (int q = -1; q <= 1; q += 2) beam(g, s.a + n * (float)q, s.b + n * (float)q, .07f, col, al * .9f, cam, G_SOLIDBEAM); } continue; }
            int c0 = 99, c1 = -1, r0 = 9, r1 = -1; for (int c = 0; c < 6; c++) if (s.cells >> c & 1) { c0 = tmin(c0, c & 1); c1 = tmax(c1, c & 1); r0 = tmin(r0, c >> 1); r1 = tmax(r1, c >> 1); }
            float x0 = -PX + c0 * PX + .15f, x1 = -PX + (c1 + 1) * PX - .15f, y0 = PY0 + r0 * GCELL_H + .1f, y1 = PY0 + (r1 + 1) * GCELL_H - .1f, zz = -1.5f, gr = 1 + .5f * (1 - w); vec3 m = V((x0 + x1) * .5f, (y0 + y1) * .5f, zz); auto P = [&](float x, float y) { return m + V((x - m.x) * gr, (y - m.y) * gr, 0); };   // the frame closes in on the cells
            beam(g, P(x0, m.y), P(x1, m.y), (y1 - y0) * .5f * gr, col, al * (.14f + .26f * near_), cam, G_SOLIDBEAM); beam(g, P(x0, y0), P(x1, y0), .09f, col, al, cam, G_SOLIDBEAM); beam(g, P(x0, y1), P(x1, y1), .09f, col, al, cam, G_SOLIDBEAM); beam(g, P(x0, y0), P(x0, y1), .09f, col, al, cam, G_SOLIDBEAM); beam(g, P(x1, y0), P(x1, y1), .09f, col, al, cam, G_SOLIDBEAM); }
    }
