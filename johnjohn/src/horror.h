// horror.h - included inside struct Game. The disturbing half: arms that grab, the Strung, the Choir, the one wearing
// your face, the Change in your own hand, and being born.

    float changeAmt = 0, birth = 0, song = 0, songSnd = 0, huskT = 240, grabHurt = 0, whisperT = 5, twitch = 0; int stChoir = 0, stStrung = 0, grabN = 0; bool grabSaid = false, noProps = false; std::vector<Choir> choirs; Cam lastCam = {};
    void resetHorror() { changeAmt = song = songSnd = grabHurt = twitch = 0; huskT = 240; whisperT = 5; stChoir = stStrung = grabN = 0; grabSaid = false; choirs.clear(); birth = noSave ? 0.0f : 1.0f; }
    int stage() { return changeAmt >= 80 ? 3 : changeAmt >= 45 ? 2 : changeAmt >= 15 ? 1 : 0; }
    void addChange(float x) {
        int s = stage(); changeAmt = tmin(100.0f, changeAmt + x); if (stage() == s) return; A->ui(S_CRACK, 0.8f, 0.7f); A->ui(S_BIRTH, 0.7f, 1.3f); shake = tmax(shake, 0.7f); for (int i = 0; i < 5; i++) blot(0.03f, 0.10f, 0x600006, rnd(2, 5));
        static const char* say[] = { "", "THE CHANGE: your hand has more fingers than it did. They dig well.", "THE CHANGE: an eye opens in the back of your hand. It can see what hunts you, through the meat.", "THE CHANGE: your arm has a mouth now. It bites when you hit, and it shares what it eats." }; toast(0xff80c0ff, "%s", say[stage()]);
    }
    // Arms and Strung close to you. fn(block, x, y, z, distance)
    template<class F> void forProps(float rad, F fn) {
        for (int cz = ifloor((pos.z - rad) / CZ); cz <= ifloor((pos.z + rad) / CZ); cz++) for (int cx = ifloor((pos.x - rad) / CX); cx <= ifloor((pos.x + rad) / CX); cx++) { Chunk* c = w.find(cx, cz); if (!c || !c->meshed) continue;
            for (u32 k : c->props) { int lx = k & 15, lz = (k >> 4) & 15, y = k >> 8, b = c->at(lx, y, lz); if (b != ARM && b != HUNG) continue; int x = cx * CX + lx, z = cz * CZ + lz; float d = len(V(x + 0.5f - pos.x, (float)y - pos.y, z + 0.5f - pos.z)); if (d < rad) fn(b, x, y, z, d); } }
    }
    bool los(vec3 a, vec3 b) { vec3 d = b - a; int n = 1 + (int)(len(d) / 0.35f); for (int i = 1; i < n; i++) { vec3 p = a + d * (i / (float)n); if (isSolid(w.get(ifloor(p.x), ifloor(p.y), ifloor(p.z)))) return false; } return true; }
    bool canSee(const Mob& m) { if (dead || birth > 0) return false; vec3 c = m.p + V(0, 1.1f, 0), d = c - eye(); if (dot(norm(d), dirFrom(yaw, pitch)) < 0.52f) return false; return los(eye(), c) || los(eye(), m.p + V(0, 1.9f, 0)); }

    void cutStrung(int x, int y, int z) {
        int top = y; while (w.get(x, top + 1, z) == HUNG) top++; int bot = y; while (w.get(x, bot - 1, z) == HUNG) bot--; for (int k = bot; k <= top; k++) if (w.get(x, k, z) == HUNG) w.set(x, k, z, AIR);
        vec3 c = V(x + 0.5f, bot + 1.0f, z + 0.5f); stStrung++; gore(c, 50, 4); gibs(c, 8, 3); sfx(S_BREAK, c, 0.9f, 0.6f);
        if (rnd() < 0.4f) { spawnMobAt(M_DRAGGER, V(c.x, groundAt(c.x, c.z, (float)bot), c.z)); sfx(S_MOAN, c, 1.2f, 0.9f); toast(0xff8080ff, "It wasn't dead."); }
        else { dropItem(c, LIVER, 2); dropItem(c, INTESTINE, 3); dropItem(c, BONE, 3); dropItem(c, MUSCLE, 2); toast(0xffc0c0ff, "It comes down in pieces. It says thank you."); }
    }
    void cutFace(vec3 c) { sfx(S_SHRIEK, c, 0.6f, 1.5f + rnd() * 0.4f); sfx(S_CRACK, c, 0.6f); gibs(c, 4, 4); if (rnd() < 0.5f) dropItem(c, TEETH, 1); if (rnd() < 0.4f) dropItem(c, EYE, 1); }

    void updateHorror(float dt) {
        // being born: claw your way out
        if (birth > 0) { swing += dt * 9; weaponShowT -= dt; float b0 = birth; birth -= dt * 0.07f; if (in->lmbHit) { birth -= 0.15f; swing = 0; weaponShowT = 0.4f; A->ui(S_TEAR, 0.8f, 0.8f + rnd() * 0.4f); shake = tmax(shake, 0.3f); blot(0.03f, 0.09f, 0x6a1010, 3); }
            if (fmodf(time, 1.6f) < dt) A->ui(S_GURGLE, 0.4f, 0.6f);
            if (birth <= 0 && b0 > 0) { birth = 0; vec3 c = eye(); A->ui(S_BIRTH, 0.9f); A->ui(S_SPLASH, 0.9f, 0.7f); shake = 0.8f; for (int i = 0; i < 150; i++) addPart(c + V(rnd(-0.6f, 0.6f), rnd(-1, 0.2f), rnd(-0.6f, 0.6f)), V(rnd(-5, 5), rnd(0, 5), rnd(-5, 5)), 4, rnd(0.03f, 0.09f), i % 3 ? BLOOD : T_VOMIT, i % 3 ? P_BLOOD : P_VOMIT); for (int i = 0; i < 6; i++) addSplat(pos + V(rnd(-1.5f, 1.5f), 0.02f, rnd(-1.5f, 1.5f)), rnd(0.6f, 1.2f)); } }
        if (dead) { grabN = 0; song = 0; return; }
        // arms: they hold on to whatever comes near, and the Strung jerk when you pass
        int n = 0; bool hung = false; if (!fly && birth <= 0) forProps(6, [&](int b, int x, int y, int z, float d) { if (b == HUNG) { hung = true; return; } float h = len(V(x + 0.5f - pos.x, 0, z + 0.5f - pos.z)); if (h < 1.35f && fabsf(y - pos.y) < 1.7f) n++; });
        if (n && !grabN) { sfx(S_SQUELCH, pos, 0.8f, 0.7f); if (!grabSaid) { grabSaid = true; toast(0xffa0b0ff, "Hands close on your legs. They pull. (tear them out)"); } } grabN = n;
        if (n) { grabHurt += dt; if (grabHurt > 1.3f) { grabHurt = 0; hp -= tmin(n, 4) * 0.8f; if (hp <= 0) { hp = 0.5f; hurt(5, pos, "pulled under by the arms"); } sfx(S_SLURP, pos, 0.4f, 0.8f); addPart(pos + V(0, 0.5f, 0), V(rnd(-2, 2), 2, rnd(-2, 2)), 2, 0.05f, BLOOD, P_BLOOD); } }
        twitch = approach(twitch, hung ? 1.0f : 0.0f, dt * 2);
        // the Choir
        Choir* near_ = 0; float cd = 0; for (auto& c : choirs) { float d = len(V(c.x + 0.5f - pos.x, 0, c.z + 0.5f - pos.z)); if (d < 60 && fabsf(c.y - pos.y) < 30) { near_ = &c; cd = d; } }
        bool in_ = false; if (near_) { vec3 m = V(near_->x + 0.5f, near_->y + 2.0f, near_->z + 0.5f); in_ = cd < 3.6f && fabsf(pos.y - near_->y) < 2.5f && birth <= 0; songSnd -= dt; if (songSnd < 0) { songSnd = in_ ? 1.5f : 2.8f; float a = rnd(0, 6.28f); sfx(S_CHOIR, m + V(cosf(a) * 7, 2, sinf(a) * 7), 1.2f + song * 1.5f, (in_ ? 1.0f + song * 0.35f : 0.75f) + rnd() * 0.05f); }
            if (in_ && song <= 0) toast(0xffa0d0ff, "Every mouth turns to you and sings. Stay and hear all of it.");
            if (in_) { float s0 = song; song += dt / 11; shake = tmax(shake, 0.15f + song * 0.5f); if (floorf(s0 * 12) != floorf(song * 12)) { blot(0.02f, 0.05f + song * 0.08f, 0x700008, rnd(2, 5)); sick += 3; }
                if (song >= 1) { song = 0; stChoir++; w.set(near_->x, 2, near_->z, GOB); A->ui(S_SHRIEK, 1.0f, 0.7f); A->ui(S_CHOIR, 1.0f, 0.5f); shake = 1.6f; vec3 up = V(0, 7, 0); dropItem(pos + up, I_ICHOR, 6, 1); dropItem(pos + up, HEART, 1, 1); for (int i = 0; i < 260; i++) { float a = rnd(0, 6.28f), r = rnd(4, 12); addPart(m + V(cosf(a) * r, rnd(1, 5), sinf(a) * r), V(-cosf(a) * r * 0.9f, rnd(3, 9), -sinf(a) * r * 0.9f), 4, rnd(0.03f, 0.10f), BLOOD, P_BLOOD); }
                    toast(0xff80ffff, "THE SONG ENDS. It was about you. Something in you has moved."); addChange(32); choirs.erase(choirs.begin() + (near_ - &choirs[0])); } } }
        if (!in_) song = approach(song, 0, dt * 0.15f);
        // faces mutter when you are close
        whisperT -= dt; if (whisperT < 0) { whisperT = rnd(1.0f, 2.6f); for (int k = 0; k < 40; k++) { int x = ifloor(pos.x) + rndi(13) - 6, z = ifloor(pos.z) + rndi(13) - 6, y = ifloor(pos.y) + rndi(7) - 2; if (w.get(x, y, z) == FACE) { sfx(rnd() < 0.7f ? S_WHISPER : S_MOAN, V(x + 0.5f, y + 0.5f, z + 0.5f), 0.7f, 0.8f + rnd() * 0.6f); break; } } }
        // and there is something out there with your face on
        if (!noSave && birth <= 0) { huskT -= dt; if (huskT < 0) { bool have = false; for (auto& m : mobs) if (m.alive && m.type == M_HUSK) have = true; huskT = 60; if (!have) spawnHusk(26); } }
    }
    void spawnHusk(float dist) { vec3 p = pos - V(sinf(yaw), 0, -cosf(yaw)) * dist; if (!w.find(ifloor(p.x) >> 4, ifloor(p.z) >> 4)) return; p.y = groundAt(p.x, p.z, pos.y + 5); if (isLiquid(w.get(ifloor(p.x), ifloor(p.y - 0.5f), ifloor(p.z)))) return; spawnMobAt(M_HUSK, p); mobs.back().yaw = yaw; }
    // It stands perfectly still while you look at it.
    void updateHusk(Mob& m, float dt) {
        const MobInfo& mi = MI[M_HUSK]; bool rage = m.hopT > 0, seen = canSee(m); vec3 d = V(pos.x - m.p.x, 0, pos.z - m.p.z); float l = len(d); m.targetCr = -1; if (l > 0.1f && (!seen || rage)) m.yaw = atan2f(d.x, -d.z);
        if (seen && !m.roared && l < 28) { m.roared = true; sfx(S_WHISPER, m.p, 1.6f, 0.7f); toast(0xff9090ff, "It is wearing your face. Don't look away."); }
        if (dead || (seen && !rage)) { m.v.x = m.v.z = 0; m.anim -= dt; mobPhys(m, dt, true); return; }
        float sp = rage ? mi.speed * 1.15f : mi.speed; if (l > 1.2f) { m.v.x = d.x / l * sp; m.v.z = d.z / l * sp; } else m.v.x = m.v.z = 0; mobPhys(m, dt, true);
        if (m.thinkT < 0) { m.thinkT = rnd(2, 5); if (l < 18) sfx(S_WHISPER, m.p, 1.2f, 0.8f + rnd() * 0.3f); } if (fmodf(m.anim, 0.42f) < dt) sfx(S_STEP, m.p, 0.4f, 1.1f);
        if (l < 1.75f && fabsf(pos.y - m.p.y) < 2.2f && m.atkT <= 0) { sfx(S_SHRIEK, m.p, 1.0f, 1.3f); bite(m, pos); }
    }

    // ---- drawing
    void bodyArm(vec3 sh, vec3 el, vec3 hn, float th, int type, int L, float curl) {   // a skinned arm with a clawed hand, fingers closing by curl
        seg(dyn, sh, el, th, type, L); seg(dyn, el, hn, th * 0.78f, type, L); vec3 f = norm(hn - el), t = fabsf(f.y) < 0.9f ? V(0, 1, 0) : V(1, 0, 0), s = norm(cross(f, t)), u = cross(s, f); obb(dyn, hn + f * th * 0.8f, s * (th * 1.2f), u * (th * 0.6f), f * (th * 1.2f), type, L);
        for (int i = 0; i < 4; i++) { vec3 a = hn + f * (th * 1.7f) + s * ((i - 1.5f) * th * 0.62f), b = a + f * (th * (1.5f - curl * 0.5f)) + s * ((i - 1.5f) * th * 0.35f) + u * (th * curl * 0.5f), c = b + f * (th * (1.3f - curl * 1.6f)) + u * (th * (0.2f + curl * 1.3f)); seg(dyn, a, b, th * 0.28f, type, L); cone(b, c, th * 0.24f, BONE, L); }
        vec3 a = hn + s * th * 1.1f, b = a + s * (th * 0.9f) + f * th; seg(dyn, a, b, th * 0.28f, type, L); cone(b, b + f * th + u * (th * curl), th * 0.22f, BONE, L);
    }
    void head(vec3 c, float R, int L) {   // a head for a body: the shader pushes the features out of it
        const int NU = 28, NV = 20; u32 dd = packD(FACE, 3, L, 0, 200 + (int)(R * 100 + 0.5f));
        auto v = [&](int i, int j) { float a = i * 2 * PI / NU, e = -PI * 0.5f + PI * j / NV; vec3 n = V(cosf(a) * cosf(e), sinf(e), sinf(a) * cosf(e)); VV o = { c.x + n.x * R, c.y + n.y * R, c.z + n.z * R, dd, packN(n) }; dyn.push_back(o); };
        for (int j = 0; j < NV; j++) for (int i = 0; i < NU; i++) { v(i, j); v(i, j + 1); v(i + 1, j + 1); v(i, j); v(i + 1, j + 1); v(i + 1, j); }
    }
    void drawArm(int x, int y, int z, float d) {
        u32 h = hash3(x, y, z, 71); float ph = time * (0.8f + (h & 7) * 0.12f) + (h & 255), k = dead || birth > 0 ? 0 : smooth(6.5f, 2.2f, d), ln = 0.62f + ((h >> 8) & 7) * 0.05f; vec3 b = V(x + 0.5f + ((h >> 11) & 7) * 0.05f - 0.17f, y - 0.25f, z + 0.5f + ((h >> 14) & 7) * 0.05f - 0.17f), me = pos + V(0, 0.7f, 0); int L = lightAt(V(x + 0.5f, y + 0.5f, z + 0.5f));
        vec3 sw = V(sinf(ph), 0, cosf(ph * 0.83f)), up = norm(V(0, 1, 0) + sw * 0.28f), to = norm(me - b); vec3 el = b + norm(up + V(to.x, 0, to.z) * (k * 0.45f)) * (ln + 0.25f), dir = norm(norm(V(0, 1, 0) + sw * 0.55f) * (1 - k) + norm(me - el) * k + sw * 0.15f), hn = el + dir * ln;
        meaty = d < 13; int ty = (h >> 17) % 3 ? T_RAW : SKIN; bodyArm(b, el, hn, 0.085f, ty, L, d < 1.8f ? 0.9f : 0.25f + 0.25f * sinf(ph * 2.3f)); if (meaty) box(dyn, V(b.x, (float)y, b.z), V(0.24f, 0.10f, 0.24f), ph * 0.01f, FLESH, L);
    }
    void drawStrung(int x, int y, int z, float d) {
        u32 h = hash3(x, y, z, 72); int L = tmax(8, lightAt(V(x + 0.5f, (float)y, z + 0.5f))); float t = time + (h & 255), jerk = d < 7 ? twitch * powf(fabsf(sinf(t * 3.1f)), 12) : 0, yw = (h >> 8) * 0.01f + sinf(t * 0.35f) * 0.6f, a = sinf(t * 0.8f) * 0.07f + jerk * 0.25f * sinf(t * 40); vec3 top = V(x + 0.5f, y + 1.0f, z + 0.5f);
        meaty = d < 20; auto at = [&](float px, float down, float pz) { return locY(top, yw, px + a * down, -down, pz + a * 0.5f * down); };   // it swings from the ankles
        seg(dyn, at(0, -0.1f, 0), at(0, 0.45f, 0), 0.05f, FLESH, L); for (int q = -1; q <= 1; q += 2) { seg(dyn, at(q * 0.05f, 0.35f, 0), at(q * 0.12f, 0.85f, 0.05f), 0.055f, T_RAW, L); seg(dyn, at(q * 0.12f, 0.85f, 0.05f), at(q * 0.13f, 1.35f, 0), 0.085f, T_RAW, L); }
        box(dyn, at(0, 1.42f, 0), V(0.21f, 0.13f, 0.15f), yw, T_RAW, L); box(dyn, at(0, 1.70f, 0), V(0.17f, 0.20f, 0.12f), yw, T_RAW, L); box(dyn, at(0, 2.02f, 0), V(0.25f, 0.18f, 0.16f), yw, T_RAW, L);
        for (int k = 0; k < 4; k++) for (int q = -1; q <= 1; q += 2) { float y0 = 1.80f + k * 0.09f; seg(dyn, at(q * 0.05f, y0, 0.17f), at(q * 0.24f, y0 - 0.05f, 0.09f), 0.022f, BONE, L); }   // opened down the front
        for (int k = 0; k < 9; k++) { float s = k / 8.0f; box(dyn, at(0.10f * sinf(k * 1.3f + t * 0.8f), 1.55f + s * 1.25f, 0.20f + 0.06f * cosf(k * 1.1f)), V(0.065f, 0.075f, 0.065f), yw + k, INTESTINE, L); }
        for (int q = -1; q <= 1; q += 2) { float r = jerk * 0.5f * sinf(t * 31 + q); bodyArm(at(q * 0.27f, 2.10f, 0), at(q * (0.33f + r), 2.50f, 0.06f), at(q * (0.24f + r), 2.92f, 0.10f), 0.055f, T_RAW, L, 0.3f + jerk); seg(dyn, at(q * 0.18f, 1.45f, -0.12f), at(q * 0.36f, 2.25f, -0.22f), 0.05f, SKIN, L); }   // and its skin, pulled down and left hanging
        seg(dyn, at(0, 2.15f, 0), at(0, 2.40f, 0.02f), 0.07f, T_RAW, L); head(at(0, 2.56f, 0.03f), 0.19f, L);
        for (int k = 0; k < 3; k++) { float l = 0.15f + 0.12f * sinf(t * 1.1f + k * 2); vec3 p = at((k - 1) * 0.07f, 2.72f, 0.05f); seg(dynLiq, p, p - V(0, l, 0), 0.012f, BLOOD, L); } if (rnd() < 0.01f) addPart(at(0, 2.8f, 0.05f), V(0, 0, 0), 4, 0.03f, BLOOD, P_DRIP);
    }
    void drawHusk(const Mob& m) {
        int L = tmax(6, lightAt(m.p + V(0, 0.9f, 0))); float t = m.anim, yw = m.yaw, run = tmin(1.0f, (fabsf(m.v.x) + fabsf(m.v.z)) * 0.3f), st = sinf(t * 9) * 0.42f * run; auto P = [&](float x, float y, float z) { return locY(m.p, yw, x, y, z); };
        for (int q = -1; q <= 1; q += 2) { vec3 hip = P(q * 0.13f, 1.02f, 0), kn = P(q * 0.16f, 0.54f, 0.08f + tmax(0.0f, st * q) * 0.6f), ft = P(q * 0.15f, 0.06f, st * q); seg(dyn, hip, kn, 0.085f, T_RAW, L); seg(dyn, kn, ft, 0.065f, T_RAW, L); box(dyn, ft + V(sinf(yw), 0, -cosf(yw)) * 0.08f, V(0.07f, 0.05f, 0.15f), yw, T_RAW, L); }
        box(dyn, P(0, 1.10f, 0), V(0.20f, 0.13f, 0.14f), yw, T_RAW, L); box(dyn, P(0, 1.32f, 0), V(0.15f, 0.20f, 0.11f), yw, T_RAW, L); box(dyn, P(0, 1.58f, 0), V(0.25f, 0.18f, 0.15f), yw, T_RAW, L);
        for (int k = 0; k < 5; k++) for (int q = -1; q <= 1; q += 2) seg(dyn, P(q * 0.03f, 1.68f - k * 0.075f, 0.155f), P(q * 0.22f, 1.64f - k * 0.08f, 0.09f), 0.018f, BONE, L);
        for (int q = -1; q <= 1; q += 2) bodyArm(P(q * 0.28f, 1.68f, 0), P(q * 0.40f, 1.16f, -0.05f - st * q * 0.5f), P(q * (0.33f - 0.1f * run), 0.62f + run * 0.55f, 0.10f + run * 0.45f), 0.062f, T_RAW, L, 0.15f);   // arms down past its knees
        // your skin, worn like a coat that doesn't fit
        for (int k = 0; k < 9; k++) { float a = (k - 4) * 0.46f, l = 0.50f + 0.55f * hashf(k, 3, 1, 88), fl = 0.03f * sinf(t * 2.3f + k * 1.7f); vec3 a0 = P(sinf(a) * 0.23f, 1.80f, -cosf(a) * 0.13f), a1 = P(sinf(a) * (0.34f + fl), 1.80f - l, -cosf(a) * (0.23f + fl) - run * 0.2f), dn = norm(a1 - a0), out = norm(P(sinf(a), 0, -cosf(a)) - m.p), sd = norm(cross(dn, out)); obb(dyn, (a0 + a1) * 0.5f, sd * 0.075f, dn * (l * 0.55f), norm(cross(sd, dn)) * 0.014f, SKIN, L); }
        seg(dyn, P(0, 1.70f, 0), P(0.03f, 1.96f, 0.04f), 0.07f, T_RAW, L); head(P(0.05f, 2.12f, 0.07f), 0.23f, L); for (int k = 0; k < 7; k++) { float a = k * 0.9f; vec3 h = P(0.05f, 2.12f, 0.07f), p = h + V(cosf(a) * 0.12f, -0.17f, sinf(a) * 0.12f); seg(dyn, p, p - V(0, 0.10f + 0.07f * hashf(k, 1, 1, 89), 0), 0.022f, SKIN, L); }   // it stops at a ragged edge
    }
    void drawSac(const Cam& c) {
        const int NU = 36, NV = 18; u32 dd = packD(T_SAC, 3, 20, 0, (int)(clampf(1 - birth, 0, 1) * 255)); const float R = 1.15f;
        auto v = [&](int i, int j) { float a = i * 2 * PI / NU, e = -PI * 0.5f + PI * j / NV; vec3 n = V(cosf(a) * cosf(e), sinf(e), sinf(a) * cosf(e)), p = c.pos + n * (R * (1 + 0.05f * sinf(a * 3 + e * 4 + time * 1.3f) + pulse * 0.02f)); VV o = { p.x, p.y, p.z, dd, packN(-n) }; dyn.push_back(o); };
        for (int j = 0; j < NV; j++) for (int i = 0; i < NU; i++) { v(i, j); v(i, j + 1); v(i + 1, j + 1); v(i, j); v(i + 1, j + 1); v(i + 1, j); }
    }
    void drawHorror(const Cam& cam) {
        lastCam = cam; auto back = [&](int x, int y, int z) { return dot(V(x + 0.5f, y + 0.5f, z + 0.5f) - cam.pos, cam.f) < -3; };
        if (!noProps) forProps(34, [&](int b, int x, int y, int z, float d) { if (back(x, y, z)) return; if (b == ARM) drawArm(x, y, z, d); else drawStrung(x, y, z, d); }); meaty = false; if (birth > 0) drawSac(cam);
    }
    // what the Change has done to the hand you see. at: palm, wrist/elbow: the arm, side/up/fwd: its axes
    void drawChange(vec3 at, vec3 wrist, vec3 elbow, vec3 side, vec3 up, vec3 fwd, int L) {
        int s = stage(); if (!s) return; vec3 ax = norm(wrist - elbow);
        for (int i = 0; i < 5; i++) { float k = 0.55f + 0.3f * hashf(i, 2, 2, 93), wv = sinf(time * (2.1f + i * 0.4f) + i * 2) * 0.3f, q = (i & 1) ? 1.0f : -1.0f; vec3 b = i < 2 ? at + side * (q * 0.066f) - fwd * 0.03f : wrist + (elbow - wrist) * (0.06f + (i - 2) * 0.09f) + side * (q * 0.045f), d = norm(side * (q * (0.9f + wv * 0.4f)) + fwd * 0.6f + up * (0.25f + wv)), e = b + d * (0.055f * k), g = e + norm(d + up * (0.8f + wv)) * (0.045f * k); seg(dyn, b, e, 0.013f, T_RAW, L); seg(dyn, e, g, 0.011f, T_RAW, L); cone(g, g + norm(g - e) * 0.028f, 0.009f, BONE, L); }
        vec3 n = norm(cross(cross(ax, lastCam.pos - wrist), ax)), sd = norm(cross(ax, n));
        if (s >= 2) { float bl = fmodf(time, 4.7f) < 0.16f ? 0.15f : 1.0f; vec3 h = norm(lastCam.pos - at), a = norm(fwd - h * dot(fwd, h)), b = cross(a, h), p = at - fwd * 0.012f + h * 0.026f, g = h + a * (sinf(time * 0.9f) * 0.35f) + b * (sinf(floorf(time * 1.4f) * 2.1f) * 0.4f); detail = 1; obb(dyn, p, a * 0.036f, b * 0.052f, h * 0.014f, FLESH, L); obb(dyn, p + h * 0.007f, a * (0.026f * bl), b * 0.038f, h * 0.020f, EYE, L, 200); if (bl > 0.5f) obb(dyn, p + norm(g) * 0.022f + h * 0.004f, a * 0.013f, b * 0.013f, h * 0.007f, T_PUPIL, L); detail = 0; }
        if (s >= 3) { float op = 0.5f + 0.5f * sinf(time * 2.7f); if (weaponShowT > 0) op = 1; vec3 p = wrist + (elbow - wrist) * 0.10f + n * 0.054f; obb(dyn, p, ax * 0.052f, sd * (0.022f + 0.014f * op), n * 0.010f, T_PUPIL, L, 255); for (int i = 0; i < 12; i++) { float a = i * PI / 6; vec3 q = p + ax * (cosf(a) * 0.055f) + sd * (sinf(a) * (0.020f + 0.018f * op)); obb(dyn, q, ax * 0.014f, sd * 0.010f, n * 0.012f, T_RAW, L); cone(q + n * 0.004f, p + (q - p) * 0.45f + n * 0.012f, 0.0065f, TEETH, L); } }
    }
    // the eye in your hand shows what is hunting you, even through walls
    void hudHorror(float W, float H, float S) {
        if (song > 0.01f) vignette(W, H, 0x700010, song * 0.9f, 0.7f - song * 0.3f + 0.05f * sinf(time * 9));
        if (birth > 0) { const char* s = "claw your way out   (left mouse)"; text(W * 0.5f - textW(s, S * 0.8f) * 0.5f, H * 0.78f, s, S * 0.8f, rgba(0xffe0d0, 0.6f + 0.4f * pulse)); return; }
        if (stage() < 2 || craftOpen) return;
        for (auto& m : mobs) { if (!m.alive || m.type == M_MEATLING) continue; vec3 d = m.p + V(0, MI[m.type].height * 0.6f, 0) - lastCam.pos; float z = dot(d, lastCam.f), l = len(d); if (z < 0.5f || l < 4 || l > 45) continue; float x = W * (0.5f + 0.5f * dot(d, lastCam.r) / (z * lastCam.tx)), y = H * (0.5f - 0.5f * dot(d, lastCam.u) / (z * lastCam.ty)), r = (9 + 60 / l) * S; u32 c = rgba(m.type == M_HUSK ? 0xffffff : 0xff3030, 0.35f + 0.4f * pulse); tri(x - r, y, x, y - r * 0.5f, x + r, y, c); tri(x - r, y, x + r, y, x, y + r * 0.5f, c); blob(x, y, r * 0.3f, rgba(0x100000, 0.9f), 3); }
    }
