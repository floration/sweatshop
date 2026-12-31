// hazards.h - goochie: things that turn up in the lane: to dodge, to shoot, to grab, and some that change the level for a
// moment. This file is included inside struct Game (game.h). hazard_models.h draws them.
    std::vector<Haz> hz; float hazNext = 1e9f, flowBoost = 0, windNow = 0; u32 hazRng = 1; int hazBag[8] = {}, hazBagN = 0, hazLast = -1, aimHaz = -1, aimHazSub = 0;
    int hazCount[HZ_ALL_N] = {}, hazHits[HZ_ALL_N] = {}, hazDone[HZ_ALL_N] = {};   // for the self-test: how many came, how many hit you, how many you got
    static bool hazInLane(int k) { return k == HZ_LOG || k == HZ_TIP || k == HZ_GEYSER || k == HZ_ARCH || k == HZ_VINES || k == HZ_SPLIT || k == HZ_SHELL; }
    static bool hazScrolls(int k) { return hazInLane(k) || k == HZ_RINGS || k == HZ_COIN; }
    // which ones a level gets: eight, in a different order each round of the list
    static const int* hazList(int look, int& n) {
        static const int A[8] = { HZ_TIP, HZ_RINGS, HZ_COCO, HZ_WIND, HZ_THIEF, HZ_GEYSER, HZ_STAMPEDE, HZ_SHELL }, B[8] = { HZ_LOG, HZ_COCO, HZ_VINES, HZ_GEYSER, HZ_BUG, HZ_ARCH, HZ_RINGS, HZ_SPLIT },
            C_[7] = { HZ_RINGS, HZ_BUG, HZ_WIND, HZ_COCO, HZ_THIEF, HZ_CRYSTAL, HZ_LOG }, D[8] = { HZ_ARCH, HZ_TOTEM, HZ_TIP, HZ_STAMPEDE, HZ_THIEF, HZ_VINES, HZ_LOG, HZ_SHELL },
            E[7] = { HZ_GEYSER, HZ_ARCH, HZ_BUG, HZ_SPLIT, HZ_WIND, HZ_RINGS, HZ_TOTEM }, F_[8] = { HZ_CRYSTAL, HZ_LOG, HZ_SPLIT, HZ_GEYSER, HZ_BUG, HZ_ARCH, HZ_RINGS, HZ_SHELL };
        switch (look) { case 1: n = 8; return A; case 2: n = 8; return B; case 3: case 7: n = 7; return C_; case 4: n = 8; return D; case 5: n = 7; return E; case 6: n = 8; return F_; default: n = 0; return A; }
    }
    void hazReset(float t0) {
        hz.clear(); hazNext = 1e9f; hazBagN = 0; hazLast = -1; aimHaz = -1; flowBoost = 0; windNow = 0; memset(hazCount, 0, sizeof hazCount); memset(hazHits, 0, sizeof hazHits); memset(hazDone, 0, sizeof hazDone);
        int n = 0; hazList(look, n); if (!script || !n) return; for (const LvEvent& e : script->ev) if (e.type == EV_SPAWN) return;   // a level with its own keeps just those
        hazRng = 0x51ED270Bu; for (const char* c = script->name; *c; c++) hazRng = (hazRng ^ (u8)*c) * 16777619u; hazRng |= 1; for (int i = 0; i < 8; i++) rnd32(hazRng); hazNext = t0 + 6;
    }
    float hazEnd() const { float e = script->length; for (const LvEvent& v : script->ev) if (v.type == EV_GOLEM) e = tmin(e, v.t); return e - 11; }
    void updateHazSpawner() {
        if (scriptT < hazNext) return; if (scriptT > hazEnd()) { hazNext = 1e9f; return; }
        for (const Haz& h : hz) if (h.k == HZ_SPLIT || h.k == HZ_VINES) { hazNext = scriptT + 1; return; }   // those want the lane to themselves
        int n; const int* L = hazList(look, n); if (hazBagN == 0) { for (int i = 0; i < n; i++) hazBag[i] = L[i]; hazBagN = n; for (int i = n - 1; i > 0; i--) { int j = (int)(rnd01(hazRng) * (i + 1)); int t = hazBag[i]; hazBag[i] = hazBag[j]; hazBag[j] = t; } if (hazBag[n - 1] == hazLast) { int t = hazBag[0]; hazBag[0] = hazBag[n - 1]; hazBag[n - 1] = t; } }
        int k = hazBag[hazBagN - 1];
        if (hazInLane(k)) for (const Pillar& q : pils) if (q.p.z < -RUN_Z + 60) { hazNext = scriptT + .5f; return; }   // room between it and the last thing to dodge
        hazBagN--; hazLast = k; if (k == HZ_SHELL && (hp >= MAX_HP || rnd01(hazRng) < .4f)) k = HZ_RINGS;   // goochie: very rare
        addHaz(k); hazNext = scriptT + 7.5f + rnd01(hazRng) * 2;
        if (hazInLane(k)) dodgeNext = tmax(dodgeNext, scriptT + (k == HZ_SPLIT ? 5.0f : 2.6f));
    }
    // put one in, far ahead (or hovering near the enemies, for the ones that keep station). x: where across, if it matters
    void addHaz(int k, float x = 0) {
        Haz h; h.k = k; h.seed = rnd32(hazRng) | 1; auto R = [&](float a, float b) { return a + (b - a) * rnd01(hazRng); }; float side = rnd01(hazRng) < .5f ? -1.0f : 1.0f; if (x < -.5f) side = -1; else if (x > .5f) side = 1;
        h.p = V(0, 0, -RUN_Z); if (k < HZ_N) hazCount[k]++;
        switch (k) {
        case HZ_TIP: h.a = side; break;
        case HZ_GEYSER: { int s0 = (int)(rnd01(hazRng) * SLOTS) & 3; h.p.x = x != 0 ? clampf(x, -PX, PX) : slotX(s0); hz.push_back(h); Haz g = h; g.seed += 77; g.p.x = slotX((s0 + 2) & 3); g.p.z -= 34; hz.push_back(g); if (x == 0) { g.seed += 77; g.p.x = slotX((s0 + 1) & 3); g.p.z -= 34; hz.push_back(g); } return; }   // one after another
        case HZ_ARCH: h.n = side > 0 ? 1 : 0; h.a = h.n ? .4f : .6f; { Haz g = h; g.n = !h.n; g.a = g.n ? .4f : .6f; g.p.z -= 62; g.seed += 9; hz.push_back(g); } break;   // over one, then under the next (or the other way round)
        case HZ_COCO: h.p = V(x != 0 ? x : side * R(3, 9), R(3, 7), -43); h.hp = 3; { Haz g = h; g.p.x = -h.p.x * R(.7f, 1.2f); g.p.y = R(2, 8); g.seed += 5; hz.push_back(g); } break;
        case HZ_VINES: for (int i = 0; i < VCX * VCY; i++) h.cell[i] = 8; notice(look == 6 ? "GLOW VINES" : "VINE WALL", V(.6f, 1, .4f), "burn through it"); break;
        case HZ_CRYSTAL: h.p = V(x != 0 ? x : side * R(2, 6), R(2, 5), -34); break;
        case HZ_TOTEM: h.p = V(x != 0 ? x : side * R(7, 11), 1.5f, -40); h.a = h.b = 6; h.cd = 1.8f; break;
        case HZ_BUG: h.p = V(side * 30, R(0, 6), -32); h.hp = 3; notice("BATTERY BUG", V(1, .9f, .3f), "catch it for a full zap"); break;
        case HZ_SHELL: h.p = V(x != 0 ? x : R(-4, 4), R(-1, 2.5f), -RUN_Z);
            for (int s = -1; s <= 1; s += 2) { Pillar q; q.p = V(h.p.x + s * 3.3f, SEA_Y, -RUN_Z); q.r = PILLAR_R; q.brk = false; q.hp = q.maxhp = 5; q.flash = 0; q.hit = false; q.seed = rnd32(hazRng); if (jungleGround(look)) q.top = jungleDodgeTop(look, q.seed); if (look == 1 && lagoonWet(q.p.x, q.p.z - scroll, 3.2f)) stackSeed(q); pils.push_back(q); } break;
        case HZ_THIEF: h.p = V(side * 36, 6, -34); h.a = side; h.hp = 12; notice("THIEF!", V(1, .75f, .3f), "get that chest back"); chatter(L_THIEF, NL(L_THIEF), 1); break;
        case HZ_SPLIT: { h.n = (int)side; for (int i = 0; i < 5; i++) { Haz c; c.k = HZ_COIN; c.seed = h.seed + i; c.p = V(side * R(4.2f, 7.6f), R(-2.5f, 3.5f), -RUN_Z - 18 - i * 22); hz.push_back(c); }
            Haz& w = h; w.b = 0; chatter(L_SPLIT, NL(L_SPLIT), .8f); break; }
        case HZ_WIND: h.a = side; notice(look == 2 || look == 6 ? "UPDRAFT" : look == 5 ? "HOT WIND" : "GUST", V(.8f, 1, 1), side > 0 ? "blowing right" : "blowing left"); break;
        case HZ_STAMPEDE: chatter(L_STAMPEDE, NL(L_STAMPEDE), 1); h.cd = 9; break;
        case HZ_COIN: h.p = V(x, 0, -RUN_Z); break;
        default: break;
        }
        hz.push_back(h);
    }
    // would the crab at (x, y) touch this one, tau seconds from now? (tau 0: is it touching). The self-test's pilot looks ahead with it too
    bool hazTouch(const Haz& h, float x, float y, float tau, float pad = 0) const {
        if (!hazInLane(h.k) || h.k == HZ_SHELL || h.hit) return false; const float z = h.p.z + speed * flowK * tau, t = time + tau, hw = .85f + pad, hh = .38f + pad;
        switch (h.k) {
        case HZ_LOG: if (fabsf(z) > 1.2f) return false; for (int j = 0; j < 2; j++) { vec3 c = logAt(h, j, t); if (fabsf(x - c.x) < LOG_HW + hw && fabsf(y - c.y) < LOG_R + hh) return true; } return false;
        case HZ_TIP: { if (fabsf(z) > 1.3f) return false; vec3 f = tipFoot(h), d = tipDir(h, z); float u = clampf((x - f.x) * d.x + (y - f.y) * d.y, 0, TIP_L); vec3 q = f + d * u; float dx = (x - q.x) / (.95f + hw * .8f), dy = (y - q.y) / (.95f + hh); return dx * dx + dy * dy < 1; }
        case HZ_GEYSER: return fabsf(z) < 1.5f && fabsf(x - h.p.x) < 1.2f + hw;
        case HZ_ARCH: return fabsf(z) < 1.6f && (h.n == 1 ? y < h.a + hh : y > h.a - hh);
        case HZ_VINES: if (fabsf(z) > .9f) return false; for (int s = -1; s <= 1; s++) { int i = (int)floorf((x + s * (.7f + pad) - VX0) / VCW); for (int e = -1; e <= 1; e += 2) { int j = (int)floorf((y + e * (.3f + pad) - VY0) / VCH); if (i >= 0 && i < VCX && j >= 0 && j < VCY && h.cell[j * VCX + i]) return true; } } return false;
        case HZ_SPLIT: return z > -1 && z - SPLIT_L < 1 && fabsf(x) < 1.9f + pad;
        default: return false; }
    }
    // where a shot along d first meets one of them. sub: which eye, which bit of the vines
    int hazRay(vec3 o, vec3 d, float* tOut, int* sub) const {
        int best_ = -1; float bt = 1e9f; auto ball = [&](vec3 c, float r) { vec3 oc = o - c; float b = dot(oc, d), q = b * b - dot(oc, oc) + r * r; if (q < 0) return -1.0f; return -b - sqrtf(q); };
        for (size_t i = 0; i < hz.size(); i++) { const Haz& h = hz[i]; if (h.dead || h.p.z > cam.z - 1) { if (h.k != HZ_SPLIT) continue; } float t = -1; int sb = 0;
            switch (h.k) {
            case HZ_COCO: t = ball(h.p, 2.1f); break; case HZ_CRYSTAL: t = ball(h.p, 2.6f); break; case HZ_BUG: t = ball(h.p, 1.7f); break; case HZ_THIEF: t = ball(h.p + V(0, -.2f, 0), 2.3f); break;
            case HZ_TOTEM: for (int s = 0; s < 2; s++) if ((s ? h.b : h.a) > 0) { float e = ball(h.p + V(s ? 1.5f : -1.5f, 1, 2.2f), 1.05f); if (e > 0 && (t < 0 || e < t)) { t = e; sb = 1 + s; } } if (t < 0) t = ball(h.p, 3.0f); break;
            case HZ_VINES: if (d.z < -.05f) { float e = (h.p.z - o.z) / d.z; vec3 q = o + d * e; int a = (int)floorf((q.x - VX0) / VCW), b = (int)floorf((q.y - VY0) / VCH); if (e > 0 && a >= 0 && a < VCX && b >= 0 && b < VCY && h.cell[b * VCX + a]) { t = e; sb = b * VCX + a; } } break;
            case HZ_ARCH: if (d.z < -.05f) { float e = (h.p.z + 1.2f - o.z) / d.z; vec3 q = o + d * e; if (e > 0 && fabsf(q.x) < 14 && (h.n == 1 ? q.y < h.a : q.y > h.a && q.y < h.a + 7)) t = e; } break;
            case HZ_SPLIT: if (fabsf(d.x) > .001f) { float w = o.x > 0 ? 1.2f : -1.2f, e = (w - o.x) / d.x; vec3 q = o + d * e; if (e > 0 && q.z < h.p.z - 6 && q.z > h.p.z - SPLIT_L && q.y < 4) t = e; } break;
            default: break; }
            if (t > 0 && t < bt) { bt = t; best_ = (int)i; if (sub) *sub = sb; } }
        if (tOut) *tOut = bt; return best_;
    }
    bool hazLocked = false;   // the crosshair closes on the ones worth shooting
    bool hazLock() const { if (aimHaz < 0 || aimHaz >= (int)hz.size()) return false; int k = hz[aimHaz].k; return k == HZ_TOTEM ? aimHazSub > 0 : k != HZ_ARCH && k != HZ_SPLIT; }
    void hazPay(vec3 at, long long pts, const char* what) { pts *= mult; score += pts; popup(at, V(1, .85f, .35f), "%s +%lld", what, pts); }
    void hazCoins(vec3 at, int n) { for (int i = 0; i < n; i++) { Haz c; c.k = HZ_COIN; c.seed = rnd32(hazRng); c.p = V(clampf(at.x * .5f + (i - (n - 1) * .5f) * 2.4f, -PX + .5f, PX - .5f), clampf(at.y * .4f + sinf(i * 1.3f) * 1.5f, PY0 + .6f, PY1 - .6f), at.z - i * 5); hz.push_back(c); } }
    // a laser (dmg 1) or zap (dmg 3) lands on one
    void hitHaz(int i, int sub, float dmg, vec3 at, bool zapped) {
        if (i < 0 || i >= (int)hz.size() || hz[i].dead) return; Haz& h = hz[i]; auto tick = [&](float rate) { if (hitSnd <= 0) { snd(S_HIT, .2f, at.x / 20, rate); hitSnd = .05f; } };
        switch (h.k) {
        case HZ_COCO: h.hp -= dmg; h.flash = .07f; tick(.7f); if (h.hp <= 0) { h.dead = true; hazDone[h.k]++; vec3 c = h.p; int got = 0;   // boom: everything near goes with it
                explode(c, true, V(.6f, .38f, .18f)); for (size_t e = 0; e < en.size(); e++) if (en[e].alive && len(en[e].p - c) < 14) { damageEnemy((int)e, 12, en[e].p); got++; }
                for (Bullet& b : bu) if (b.fade == 0 && b.popT <= 0 && len(b.p - c) < 14) { b.popT = POP_BLINK_T; bulletsPopped++; } if (got > 1) hazPay(c + V(0, 2, 0), 200 * got, "BLAST"); } break;
        case HZ_CRYSTAL: { h.flash = .08f; h.n++; tick(1.6f); int pick[3]; int n = 0;   // splits the shot off to whoever's nearest
                for (; n < 3; n++) { int bi = -1; float bd = 1e9f; for (size_t e = 0; e < en.size(); e++) { if (!en[e].alive || en[e].p.z > -4 || (en[e].state == ES_ENTER && en[e].t < en[e].enterDelay)) continue; bool had = false; for (int s = 0; s < n; s++) had |= pick[s] == (int)e; float q = len(en[e].p - h.p); if (!had && q < bd) { bd = q; bi = (int)e; } } if (bi < 0) break; pick[n] = bi; }
                vec3 from = h.p; for (int s = 0; s < n; s++) { Beam b; b.a = from; b.b = en[pick[s]].p; b.col = s == 0 ? V(.5f, 1, 1) : s == 1 ? V(1, .6f, .95f) : V(.8f, .8f, 1); b.life = b.max = .11f; b.w = zapped ? .4f : .2f; be.push_back(b); damageEnemy(pick[s], dmg, b.b); }
                if (n) hazDone[HZ_CRYSTAL]++; spark(at, V(.7f, 1, 1), 5, 8); break; }
        case HZ_TOTEM: { if (!sub) { spark(at, V(.8f, .75f, .7f), 2, 4); tick(.55f); break; } float& eye = sub == 1 ? h.a : h.b; if (eye <= 0) break; eye -= dmg; h.flash = .05f; tick(.9f); spark(at, V(1, .5f, .2f), 4, 7);
                if (eye <= 0) { explode(h.p + V(sub == 1 ? -1.5f : 1.5f, 1, 2.6f), false, V(1, .4f, .2f)); if (h.a <= 0 && h.b <= 0) { h.dead = true; hazDone[h.k]++; vec3 c = h.p; explode(c, true, V(.6f, .56f, .46f)); zap = tmin(1.0f, zap + .25f); zapFlash = .35f; hazPay(c + V(0, 4, 0), 1200, "TOTEM"); } } break; }
        case HZ_BUG: h.hp -= dmg; h.flash = .08f; tick(1.3f); if (h.hp <= 0) { h.dead = true; hazDone[h.k]++; explode(h.p, false, V(1, .85f, .2f)); zap = 1; zapFlash = .35f; notice("ZAP BAR FULL", V(1, .9f, .3f), "q for the flash wave"); snd(S_HEAL, .6f, 0, 1.5f); } break;
        case HZ_THIEF: h.hp -= dmg; h.flash = .07f; tick(1); spark(at, V(1, .8f, .3f), 3, 6); if (h.hp <= 0) { h.dead = true; hazDone[h.k]++; vec3 c = h.p; explode(c, false, V(.55f, .35f, .2f)); Loose l; l.top = V(c.x * .6f, c.y + LIANA, c.z); l.a = atan2f(c.x * .4f, LIANA); l.av = .3f; l.t = 0; l.seed = h.seed; loose.push_back(l); hazPay(c + V(0, 3, 0), 1500, "LOOT"); hazCoins(c, 6); snd(S_CLEAR, .45f, 0, 1.2f); } break;   // (h is gone after hazCoins)
        case HZ_VINES: { int a = sub % VCX, b = sub / VCX; bool cut = false; float r = zapped ? 1.75f : 1.1f; for (int j = 0; j < VCY; j++) for (int c = 0; c < VCX; c++) { float dx = c - a, dy = (j - b) * .9f; float q = sqrtf(dx * dx + dy * dy); u8& v = h.cell[j * VCX + c]; if (!v || q > r) continue; int take = zapped ? 8 : q < .5f ? 3 : 2; v = (u8)(v > take ? v - take : 0); if (!v) { cut = true; spark(V(VX0 + (c + .5f) * VCW, VY0 + (j + .5f) * VCH, h.p.z), zapped ? V(1, .6f, .2f) : V(.5f, 1, .3f), zapped ? 14 : 7, 9); } }
                if (cut) { hazDone[h.k]++; snd(S_BOOM, .2f, at.x / 20, 1.6f); } tick(.6f); break; }
        case HZ_ARCH: case HZ_SPLIT: spark(at, V(.8f, .75f, .7f), 2, 4); tick(.55f); break;
        default: break; }
    }
    void hazHurt(Haz& h) { h.hit = true; if (h.k < HZ_N) hazHits[h.k]++; if (invuln <= 0 && !god && alive) { hurtBy = 1; hurtPlayer(); } }
    void updateHaz(float dt) {
        const float dz = speed * flowK * dt; const bool on = phase == PH_PLAY || phase == PH_IN; flowBoost -= dt; windNow = 0;
        for (size_t i = 0; i < hz.size(); i++) { Haz h = hz[i]; if (h.dead) continue;   // a copy, put back at the end: some of these add new ones
            float z0 = h.p.z; h.t += dt; h.flash -= dt; if (hazScrolls(h.k)) h.p.z += dz; float dist = 1e9f;
            switch (h.k) {
            case HZ_LOG: if (z0 < -30 && h.p.z >= -30) snd(S_DIVE, .35f, 0, .5f); break;
            case HZ_TIP: if (z0 < -76 && h.p.z >= -76) snd(S_WARN, .3f, h.a * .5f, .7f); if (z0 < -24 && h.p.z >= -24) { snd(S_BOOM, .7f, h.a * .3f, .6f); shake = tmax(shake, .5f); vec3 e = tipFoot(h) + tipDir(h, -24) * TIP_L + V(0, 0, h.p.z); for (int q = 0; q < 14; q++) { Particle p; p.p = e + V(rnd(-3, 3), rnd(-2, 1), rnd(-1, 1)); p.v = V(rnd(-5, 5), rnd(1, 7), rnd(4, 14)); p.col = V(.8f, .7f, .5f); p.life = p.max = rnd(.4f, .9f); p.size = rnd(.5f, 1.3f); p.drag = 2; p.grav = -4; p.a = .4f; p.shape = G_SOFT; pa.push_back(p); } } break;
            case HZ_GEYSER: if (z0 < -54 && h.p.z >= -54) snd(S_BOOM, .4f, h.p.x / 12, 1.3f); break;
            case HZ_ARCH: break;
            case HZ_COCO: { float drop = smooth(0, 1.3f, h.t), up = smooth(12, 13.5f, h.t); if (h.t < dt * 1.5f) h.b = h.p.y; h.p.y = h.b + 30 * (1 - drop) + 40 * up + sinf(time * 1.7f + h.seed % 6) * .6f; if (h.t > 13.6f) h.dead = true; break; }
            case HZ_CRYSTAL: { if (h.t < dt * 1.5f) h.b = h.p.y; h.p.y = h.b + 34 * (1 - smooth(0, 1.4f, h.t)) + 44 * smooth(12.5f, 14, h.t) + sinf(time * 1.3f) * .7f; if (h.t > 14) h.dead = true; break; }
            case HZ_TOTEM: { h.p.y = 1.5f - 16 * (1 - smooth(0, 1.4f, h.t)) - 18 * smooth(14, 15.5f, h.t); h.cd -= dt; if (h.t < 14 && h.cd <= 0 && alive && on) { redP = .1f; fan(h.p + V(0, -1.6f, 3), norm(pp - h.p), (h.a > 0) + (h.b > 0) + 1, .10f, 15, V(1, .5f, .2f), .44f); enemyShotSound(h.p); h.cd = 1.7f; } if (h.t > 15.5f) h.dead = true; break; }
            case HZ_BUG: { vec3 want = V(sinf(time * 1.9f + h.seed % 6) * 9, 2 + sinf(time * 2.7f) * 4, 0); float ts = (h.p.z - cam.z) / tmin(-.05f, aim.z); vec3 c = cam + aim * ts, off = V(h.p.x - c.x, h.p.y - c.y, 0); float q = len(off);   // it runs from your crosshair, but not faster than you can follow
                vec3 v = V(want.x - h.p.x, want.y - h.p.y, 0) * 1.6f; if (q < 6) v += (q > .01f ? off * (1 / q) : V(1, 0, 0)) * ((6 - q) * 3.2f); if (h.p.x > 13) v.x -= 18; if (h.p.x < -13) v.x += 18; if (h.p.y > 8) v.y -= 14; if (h.p.y < -4) v.y += 14; if (h.t > 10) v = V(0, 40, 0);
                float sp = len(v), mx = h.t > 10 ? 40.0f : h.t < 1.5f ? 26.0f : 13.0f; if (sp > mx) v = v * (mx / sp); h.v = damp(h.v, v, 6, dt); h.p += h.v * dt; if (h.t > 12) h.dead = true; break; }
            case HZ_THIEF: { float in_ = smooth(0, 1.6f, h.t), out = smooth(9.5f, 11.5f, h.t), px = h.p.x; h.p.x = h.a * 36 * (1 - in_) + sinf(h.t * 1.7f) * 9 * in_ - h.a * 40 * out; h.p.y = 4 + fabsf(sinf(h.t * 1.7f)) * 1.6f + 30 * out; h.v.x = (h.p.x - px) / tmax(dt, .001f); if (h.t > 11.4f) { h.dead = true; if (alive && on) notice("IT GOT AWAY", V(1, .5f, .3f), "with the loot"); } break; }
            case HZ_WIND: { float k = smooth(.7f, 1.4f, h.t) * smooth(5.4f, 4.8f, h.t); windNow += h.a * 6.5f * k; if (h.t < dt * 1.5f) snd(S_ROLL, .6f, h.a * .5f, .4f); if (h.t > 5.6f) h.dead = true; break; }
            case HZ_STAMPEDE: { h.cd += dt; if (h.t < 3 && fmodf(h.t, .22f) < dt) { snd(S_HIT, .25f, rnd(-.6f, .6f), .35f); shake = tmax(shake, .28f); } float fz = 22 - h.t * 30; for (size_t e = 0; e < en.size(); e++) { Enemy& f = en[e]; if (!f.alive || f.p.y > 2.2f || f.p.z < fz || f.p.z > fz + 40 || h.cd < .3f || f.type == E_HEAVY || (f.state == ES_ENTER && f.t < f.enterDelay)) continue; h.cd = 0; h.v = f.p; hazDone[HZ_STAMPEDE]++; damageEnemy((int)e, 14, f.p); break; }   // one of them leaps up and tramples it
                if (h.t > 7.5f) h.dead = true; break; }
            case HZ_RINGS: for (int r = 0; r < RING_N; r++) { float a = z0 - r * RING_GAP, b = h.p.z - r * RING_GAP; if (!(a < 0 && b >= 0) || !alive || !on) continue; vec3 c = ringAt(h, r); float dx = pp.x - c.x, dy = pp.y - c.y; if (dx * dx + dy * dy > (RING_R + .5f) * (RING_R + .5f)) { h.n = 0; continue; }
                    h.mask |= 1 << r; h.n++; hazDone[HZ_RINGS]++; flowBoost = 1.1f; hazPay(pp + V(0, 1.2f, -2), 100LL * h.n, "RING"); snd(S_HEAL, .4f, 0, 1.0f + .14f * h.n); for (int q = 0; q < 14; q++) spark(c + V(cosf(q * .45f), sinf(q * .45f), 0) * RING_R, V(1, .85f, .4f), 1, 6); if (h.n == RING_N) { hazPay(pp + V(0, 2.4f, -2), 2000, "ALL RINGS"); rollCharge = (float)ROLL_SEGS; snd(S_CLEAR, .5f); } } break;
            case HZ_SHELL: dist = len(h.p - pp); if (alive && on && dist < 1.9f) { h.dead = true; hazDone[h.k]++; if (hp < MAX_HP) { hp++; notice("SHELL MENDED", V(1, .6f, .5f), "+1"); } else hazPay(pp + V(0, 1.2f, 0), 3000, "SHELL"); snd(S_HEAL, .7f); spark(pp, V(1, .6f, .5f), 24, 8); } break;
            case HZ_COIN: dist = len(h.p - pp); if (alive && on && dist < 2.0f) { h.dead = true; hazPay(pp + V(0, 1.2f, 0), 250, "GOLD"); snd(S_HEAL, .35f, 0, 1.8f); spark(pp, V(1, .85f, .3f), 8, 6); } break;
            case HZ_SPLIT: if (z0 < 0 && h.p.z >= 0 && alive && on) { h.b = pp.x < 0 ? -1.0f : 1.0f; if (fabsf(pp.x) < 1.6f) hazHurt(h); }
                if (z0 < -190 && h.p.z >= -190 && on) { wave++; addGroup(BIOME_FOES[1][1 + (int)(rnd01(hazRng) * 2)], 4, F_COLUMN, EN_FAR, V(h.n * 6.5f, 2, -44), 5, false); }   // the rich side has company
                if (h.b != 0 && h.p.z - SPLIT_L < 0 && alive && on && pp.x * h.b < 2.3f) { pp.x = h.b * 2.3f; if (pv.x * h.b < 0) pv.x = 0; } break;
            default: break; }
            if (h.k != HZ_SPLIT && on && alive && hazTouch(h, pp.x, pp.y, 0)) { if (h.k == HZ_VINES) { for (int c = 0; c < VCX * VCY; c++) { float dx = VX0 + (c % VCX + .5f) * VCW - pp.x, dy = VY0 + (c / VCX + .5f) * VCH - pp.y; if (dx * dx + dy * dy < 9) h.cell[c] = 0; } spark(pp, V(.5f, 1, .3f), 30, 10); }
                else if (h.k == HZ_LOG || h.k == HZ_GEYSER) pv.x += (pp.x < h.p.x ? -1.0f : 1.0f) * 9; hazHurt(h); }
            if (hazScrolls(h.k)) { float back = h.k == HZ_SPLIT ? SPLIT_L : h.k == HZ_RINGS ? (RING_N - 1) * RING_GAP : 0; if (h.p.z - back > cam.z + 8) h.dead = true; }
            hz[i] = h;
        }
        for (size_t i = 0; i < hz.size();) if (hz[i].dead) { hz.erase(hz.begin() + i); } else i++;
        aimHaz = -1;   // (indices have moved; fire() finds it again next frame)
        if (windNow != 0 && alive && on) pp.x = clampf(pp.x + windNow * dt, -PX, PX);
    }
