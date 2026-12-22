// dread.h - included inside struct Game, after horror.h. The family that has set a place for you, the eye in the sky,
// the Heap, and the things you see when you blink.

    struct Table { Dinner d; int bites, up; float away, spoonT; bool done; };
    std::vector<Table> tables; std::vector<vec3> letGo;   // letGo: where people fall out of a dead Heap, added to the mobs once it is safe to
    float skyOpen = 0, skySeen = 0, skyWatch = 0, heapT = 220, blinkT = 60, blinkP = -1, lieT = 150, dineT = 0; int stDinner = 0, stSky = 0, lieI = 0; bool skyWant = false, skyFail = false, skySaid = false;
    void resetDread() { tables.clear(); letGo.clear(); skyOpen = skySeen = skyWatch = dineT = 0; heapT = 220; blinkT = 60; blinkP = -1; lieT = 150; stDinner = stSky = 0; skyWant = skyFail = skySaid = false; }

    // ---- the family. Seats are measured from the middle of the table; yours is the empty one by the door.
    struct Seat { float x, z, yaw, s; };
    static const Seat& seat(int i) { static const Seat S[5] = { { -3.15f, 0, PI * 0.5f, 1.12f }, { -1.25f, -2.1f, PI, 1.0f }, { 1.25f, -2.1f, PI, 0.72f }, { -1.25f, 2.1f, 0, 0.92f }, { 1.25f, 2.1f, 0, 0.60f } }; return S[i]; }
    vec3 tableMid(const Table& t) { return V(t.d.x + 0.5f, t.d.y + 1.0f, t.d.z + 0.5f); }
    // where member i is, and whether it is on its feet
    bool member(const Table& t, int i, vec3& p, float& yw) {
        const Seat& s = seat(i); vec3 m = tableMid(t); p = m + V(s.x, 0, s.z); yw = s.yaw; bool st = t.done;
        if (t.done) p = p + V(i ? 0 : -0.9f, 0, i ? (s.z > 0 ? 0.9f : -0.9f) : 0); if (i == t.up) { p = m + V(5.0f, 0, 0.1f); st = true; }
        if (st) yw = atan2f(pos.x - p.x, -(pos.z - p.z)); return st;
    }
    Table* mySeat() { for (auto& t : tables) { vec3 m = tableMid(t); if (!t.done && fabsf(pos.y - m.y) < 1.2f && len(V(pos.x - m.x - 3.2f, 0, pos.z - m.z)) < 1.35f) return &t; } return 0; }
    // E in the empty seat eats what they are eating. True if it did.
    bool dinnerEat() {
        Table* t = mySeat(); if (!t) return false; eatCd = 1.3f; vec3 m = tableMid(*t); t->bites++; food = tmin(100.0f, food + 25); sick = tmin(80.0f, sick + 14); A->ui(S_EAT, 0.9f, 0.7f); sfx(S_LAUGH, m, 0.8f, 0.8f + rnd() * 0.5f); burst(eye() + dirFrom(yaw, pitch) * 0.4f - V(0, 0.2f, 0), LIVER, 8, 1.5f); blot(0.02f, 0.05f, 0x500006, 3);
        static const char* say[] = { "It is still warm. They all stop chewing to watch you swallow.", "It tastes like someone you used to know.", "The smallest one laughs. It has your laugh.", "There is a name scratched under the plate. It is yours. It is very old.", "YOU ARE FAMILY NOW. You always were. Finish your plate." };
        toast(t->bites == 5 ? 0xff80ffff : 0xffb0c8ff, "%s", say[tmin(4, t->bites - 1)]);
        if (t->bites >= 5) { t->done = true; t->up = -1; stDinner++; w.set(t->d.x, 2, t->d.z, GOB); hp = 100; food = 100; A->ui(S_CHOIR, 0.8f, 1.4f); shake = 0.8f; vec3 c = m + V(0, 1.6f, 0); dropItem(c, HEART, 1); dropItem(c, LIVER, 3); dropItem(c, I_ICHOR, 6); addChange(20); }
        return true;
    }
    void ruinDinner(size_t i) {
        Table t = tables[i]; tables.erase(tables.begin() + i); w.set(t.d.x, 2, t.d.z, GOB); vec3 m = tableMid(t); A->ui(S_SHRIEK, 1.0f, 1.2f); sfx(S_LAUGH, m, 1.2f, 0.5f); shake = 1.2f; gore(m + V(0, 1.4f, 0), 60, 6); gibs(m + V(0, 1.4f, 0), 10, 5); toast(0xff6060ff, "Now look what you've done. They all stand up at once.");
        for (int k = 0; k < 3; k++) { const Seat& s = seat(k == 2 ? 3 : k); spawnMobAt(M_HUSK, m + V(s.x, 0.05f, s.z)); Mob& h = mobs.back(); h.hp = 45; h.hopT = 9; h.roared = true; }
    }
    void updateDinner(float dt) {
        dineT -= dt; if (dineT < 0) { dineT = 0.5f; std::vector<Table> old; old.swap(tables); int qx = ifloor(pos.x / 176.0f), qz = ifloor(pos.z / 176.0f);
            for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { Dinner d = dinnerFor(qx + i, qz + j); if (!d.on || len(V(d.x - pos.x, 0, d.z - pos.z)) > 70 || !w.find(d.x >> 4, d.z >> 4)) continue; Table t = { d, 0, -1, 0, 1, false }; bool had = false; for (auto& o : old) if (o.d.x == d.x && o.d.z == d.z) { t = o; had = true; }
                if (w.get(d.x, 2, d.z) == GOB && !(had && t.done && len(tableMid(t) - pos) < 13)) continue; tables.push_back(t); } }
        for (size_t i = 0; i < tables.size(); i++) { Table& t = tables[i]; vec3 m = tableMid(t); float d = len(m - pos); if (d > 26) continue;
            t.spoonT -= dt; if (t.spoonT < 0) { t.spoonT = rnd(1.6f, 3.5f); if (!t.done) sfx(rnd() < 0.8f ? S_SUPPER : S_LAUGH, m + V(rnd(-2, 2), 1, rnd(-2, 2)), 0.8f, 0.8f + rnd() * 0.4f); }
            // after a couple of bites, look away for a moment and a chair is empty
            bool look = dot(norm(m - eye()), dirFrom(yaw, pitch)) > 0.35f; vec3 dp = m + V(5.0f, 1, 0.1f); bool door = dot(norm(dp - eye()), dirFrom(yaw, pitch)) > 0.35f;
            if (t.up < 0 && !t.done && t.bites >= 2 && d < 5 && look && !door) { t.away += dt; if (t.away > 2.5f) { t.up = 2; t.away = 0; sfx(S_STEP, dp, 0.7f, 0.6f); sfx(S_WHISPER, dp, 1.0f, 1.3f); toast(0xffa0a0ff, "One of the chairs is empty. Something is breathing behind you."); } }
            if (in->lmbHit && in->captured && !craftOpen && !dead && birth <= 0) { vec3 e = eye(), f = dirFrom(yaw, pitch); for (int k = 0; k < 5; k++) { vec3 p; float yw; member(t, k, p, yw); vec3 oc = p + V(0, 1.35f, 0) - e; float s = dot(oc, f); if (s > 0 && s < reach() + 0.6f && len(oc - f * s) < 0.55f) { ruinDinner(i); return; } } } }
    }

    // ---- the sky. While its eye is open, don't move.
    bool underSky() { return !dead && birth <= 0 && !deepIn && w.topSolid(ifloor(pos.x), ifloor(pos.z), false) < pos.y + 1.6f; }
    void updateSky(float dt) {
        float fc = fmodf(feverClock, 420.0f) - 340; bool want = false; if (feverOn && fc > 0) { float c = fmodf(fc, 16.0f); want = c > 2 && c < 10; }
        if (want && !skyWant) { skyFail = false; skyWatch = skySeen = 0; if (!deepIn) { A->ui(S_SKY, 1.0f); shake = tmax(shake, 0.6f); if (!skySaid) toast(0xff70a0ff, "THE SKY OPENS ITS EYE. Hold still. It only sees what moves."); } skySaid = true; }
        if (!want && skyWant) { if (!skyFail && skyWatch > 4) { stSky++; toast(0xffc0ffff, "It did not see you. This time."); } skySeen = 0; }
        skyWant = want; skyOpen = approach(skyOpen, want ? 1.0f : 0.0f, dt * 1.3f); if (skyOpen < 0.7f || !want) return;
        if (!underSky()) { skySeen = approach(skySeen, 0, dt); return; } skyWatch += dt;
        bool moving = sqrtf(vel.x * vel.x + vel.z * vel.z) > 0.8f || fabsf(vel.y) > 2; skySeen = moving ? skySeen + dt / 1.2f : tmax(0.0f, skySeen - dt * 0.5f);
        if (skySeen >= 1 && !skyFail) { skyFail = true; skySeen = 0; A->ui(S_SHRIEK, 1.0f, 0.4f); A->ui(S_SKY, 1.0f, 1.5f); shake = 1.8f; for (int i = 0; i < 14; i++) blot(0.03f, 0.12f, 0x700008, rnd(3, 7)); toast(0xff4040ff, "IT SAW YOU."); rainLeft = tmax(rainLeft, 30.0f); heapT = tmin(heapT, 1.0f); hurt(18, pos + V(rnd(-1, 1), 0, rnd(-1, 1)), "looked at for too long"); }
    }

    // ---- the Heap: everyone it has met, in one piece. It rolls. It picks up whatever it rolls over.
    void updateHeap(Mob& m, float dt) {
        const MobInfo& mi = MI[M_HEAP]; vec3 tp; bool has = mobTarget(m, tp, 38); float best = has ? len(tp - m.p) : 1e9f;
        for (auto& o : mobs) { if (!o.alive || o.type == M_HEAP || o.type == M_HUSK || o.type == M_MOTHER) continue; float d = len(o.p - m.p); if (d < 2.3f) { o.alive = false; m.fed += 1; m.hp += 25; m.hurtT = 0.2f; gore(o.p + V(0, 0.5f, 0), 20, 4); sfx(S_CRACK, o.p, 0.9f, 0.8f); sfx(S_SHRIEK, o.p, 0.5f, 1.7f); } else if (d < 14 && d < best * 0.6f) { best = d; tp = o.p; has = true; } }
        if (has && !m.roared) { m.roared = true; sfx(S_CHOIR, m.p, 1.6f, 0.6f); sfx(S_SHRIEK, m.p, 1.0f, 0.8f); if (len(pos - m.p) < 40) toast(0xff7080ff, "THE HEAP. It is all of them, holding on to each other."); }
        vec3 d = V(tp.x - m.p.x, 0, tp.z - m.p.z); float l = len(d); if (has && l > 0.1f) m.yaw += clampf(wrapAngle(atan2f(d.x, -d.z) - m.yaw), -1, 1) * dt * 2.5f; float sp = !has ? 0.6f : l > 1.6f ? mi.speed * (1 + fever * 0.3f) : 0;
        m.v.x = lerpf(m.v.x, sinf(m.yaw) * sp, 1 - expf(-4 * dt)); m.v.z = lerpf(m.v.z, -cosf(m.yaw) * sp, 1 - expf(-4 * dt)); m.goal.y += sqrtf(m.v.x * m.v.x + m.v.z * m.v.z) * dt / 1.4f; mobPhys(m, dt, true);
        if (m.thinkT < 0) { m.thinkT = rnd(0.6f, 1.5f); sfx(rnd() < 0.5f ? S_MOAN : S_WHISPER, m.p, 0.9f, 0.7f + rnd() * 0.8f); addSplat(V(m.p.x, floorf(m.p.y) + 0.02f, m.p.z), rnd(0.8f, 1.4f)); }
        if (!dead && len(V(pos.x - m.p.x, 0, pos.z - m.p.z)) < 2.4f && fabsf(pos.y - m.p.y) < 3) { m.targetCr = -1; bite(m, pos); } else if (m.targetCr >= 0 && l < 2.4f) bite(m, tp);
    }
    void heapDies(const Mob& m) { vec3 c = m.p + V(0, 1.4f, 0); heapT = 420; shake = 1.2f; sfx(S_CHOIR, c, 1.4f, 1.3f); gibs(c, 40, 7); gore(c, 160, 8); for (int i = 0; i < 10; i++) addSplat(m.p + V(rnd(-3, 3), 0.02f, rnd(-3, 3)), rnd(0.8f, 1.6f)); for (int i = 0; i < 3; i++) letGo.push_back(m.p + V(cosf(i * 2.1f) * 1.3f, 0.6f, sinf(i * 2.1f) * 1.3f)); dropItem(c, HEART, 2, 5); dropItem(c, LIVER, 4, 5); dropItem(c, BONE, 8, 5); dropItem(c, MUSCLE, 6, 5); dropItem(c, I_ICHOR, 8, 5); toast(0xff80ffff, "They let go of each other. Some of them crawl away."); }
    bool spawnHeap(float dist) { float a = rnd(0, 6.28f); vec3 p = pos + V(sinf(a), 0, cosf(a)) * dist; if (!w.find(ifloor(p.x) >> 4, ifloor(p.z) >> 4)) return false; p.y = w.topSolid(ifloor(p.x), ifloor(p.z), true) + 1.0f; if (isLiquid(w.get(ifloor(p.x), ifloor(p.y - 0.5f), ifloor(p.z)))) return false; spawnMobAt(M_HEAP, p); sfx(S_CHOIR, p, 1.5f, 0.55f); return true; }

    void updateDread(float dt) {
        for (auto& p : letGo) { spawnMobAt(M_DRAGGER, p); mobs.back().v = V(rnd(-2, 2), 4, rnd(-2, 2)); } letGo.clear();
        updateSky(dt); updateDinner(dt); if (dead) { blinkP = -1; return; }
        if (!noSave && birth <= 0 && !deepIn) { heapT -= dt; if (heapT < 0) { bool have = false; for (auto& m : mobs) if (m.alive && m.type == M_HEAP) have = true; heapT = have || spawnHeap(34) ? 300.0f : 3.0f; } }
        // your eyes close by themselves. Something is closer when they open.
        if (blinkP >= 0) { float b0 = blinkP; blinkP += dt; if (b0 < 0.2f && blinkP >= 0.2f) { A->ui(S_WHISPER, 1.2f, 0.7f); A->ui(S_LAUGH, 0.4f, 0.6f); } if (blinkP > 1.35f) { blinkP = -1; blinkT = rnd(45, 110); } }
        else if (!noSave && birth <= 0 && (stage() >= 2 || sick > 75)) { blinkT -= dt; if (blinkT < 0) blinkP = 0; }
        lieT -= dt; if (lieT < -5) { lieT = rnd(70, 150); lieI = rndi(8); }
    }
    // What THE FLESH WANTS says for a few seconds, now and then.
    const char* lie() { static const char* L[] = { "Look behind you", "It was never meat", "Open your mouth wider", "You have been here before", "They remember your name", "Give back the hand", "Stop chewing. Listen", "Lie down. Let it grow over you" }; return lieT < 0 && !noSave ? L[lieI & 7] : 0; }

    // ---- drawing
    void drawDiner(vec3 p, float yw, float s, bool stand, bool chew, int seed, int L) {
        float t = time + seed * 3.7f, hip = stand ? 0.95f * s : 1.38f - 0.62f * s, lean = stand ? 0.0f : 0.10f + 0.05f * sinf(t * 0.7f); int ty = seed % 2 ? T_RAW : SKIN; auto P = [&](float x, float y, float z) { return locY(p, yw, x * s, hip + y * s, z * s + y * s * lean); };
        vec3 F = fwdOf(yw); if (stand) for (int q = -1; q <= 1; q += 2) { vec3 h = P(q * 0.11f, 0, 0), f = locY(p, yw, q * 0.13f * s, 0.07f * s, 0); leg(h, (h + f) * 0.5f + F * (0.05f * s), f, 0.080f * s, ty, L, F); }
        else { box(dyn, V(p.x, p.y + hip * 0.5f - 0.06f, p.z), V(0.06f, hip * 0.5f, 0.06f), 0, BONE, L); box(dyn, P(0, -0.08f, 0), V(0.24f * s, 0.05f, 0.24f * s), yw, BONE, L); for (int q = -1; q <= 1; q += 2) leg(P(q * 0.11f, 0, 0), P(q * 0.15f, 0.0f, 0.42f), P(q * 0.14f, -0.42f, 0.40f), 0.080f * s, ty, L, F); for (int q = -1; q <= 1; q += 2) seg(dyn, P(q * 0.2f, -0.05f, -0.22f), P(q * 0.2f, 0.75f, -0.30f), 0.03f, BONE, L); }
        torso(P(0, -0.06f, 0), P(0, 0.23f, 0), P(0, 0.59f, 0), P(0, 0.86f, 0.03f), F, s, ty, L);
        float bite_ = chew ? powf(tmax(0.0f, sinf(t * 1.6f)), 3.0f) : 0; for (int q = -1; q <= 1; q += 2) { vec3 sh = P(q * 0.20f, 0.54f, 0), el, hn; if (stand) { el = P(q * 0.34f, 0.12f, -0.03f); hn = P(q * 0.30f, -0.28f, 0.08f); } else { el = P(q * 0.40f, 0.22f, 0.22f); vec3 rest = locY(p, yw, q * 0.24f, 1.07f, 0.85f), up = P(0.05f, 0.66f, 0.30f); hn = q > 0 ? rest + (up - rest) * bite_ : rest; } bodyArm(sh, el, hn, 0.055f * s, ty, L, 0.5f); if (!stand && q > 0) { vec3 f = norm(hn - el); cone(hn + f * 0.10f, hn + f * 0.30f, 0.018f, BONE, L); obb(dyn, hn + f * 0.27f, V(0.035f, 0, 0), V(0, 0.03f, 0), V(0, 0, 0.035f), LIVER, L); } }
        head(P(0.02f, 1.04f, 0.05f), 0.19f + 0.04f * s, L, seed % 2 ? T_RAW : SKIN);
        if (!stand) box(dyn, P(0, 0.52f, 0.17f), V(0.13f, 0.15f, 0.012f) * s, yw, SKIN, L);   // a napkin. it's skin
    }
    void drawTable(const Table& t) {
        vec3 m = tableMid(t); float d = len(m - pos); if (d > 44) return; int L = 20; meaty = true; for (int i = 0; i < 5; i++) { vec3 p; float yw; bool st = member(t, i, p, yw); drawDiner(p, yw, seat(i).s, st, !st && i != 0, i, L); }
        vec3 T = m + V(0, 1.02f, 0); auto plate = [&](float x, float z, float r) { meaty = true; obb(dyn, T + V(x, 0.015f, z), V(r, 0, 0), V(0, 0.022f, 0), V(0, 0, r), BONE, L); };
        plate(0, 0, 0.44f); head(T + V(0, 0.24f, 0), 0.25f, L); { vec3 q[12]; float r[12]; for (int k = 0; k < 12; k++) { float a = k * 0.6f; q[k] = T + V(cosf(a) * 0.34f, 0.06f + 0.02f * sinf(k * 2.0f), sinf(a) * 0.34f); r[k] = 0.045f; } tube(q, r, 12, INTESTINE, L, 0.2f, 2); for (int k = 0; k < 3; k++) { float a = k * 2.1f + 0.4f; vec3 e = T + V(cosf(a) * 0.40f, 0.10f, sinf(a) * 0.40f); eyeball(e, 0.052f, V(cosf(a), 0.8f, sinf(a)), L); } }   // the main course
        for (int i = 0; i < 6; i++) { float x = i == 5 ? 1.95f : i == 0 ? -1.95f : seat(i).x, z = i == 5 || i == 0 ? 0 : seat(i).z > 0 ? 1.05f : -1.05f; plate(x, z, 0.22f); if (i == 5 && t.bites >= 5) continue; float k = i == 5 ? 1 - t.bites * 0.17f : 1; static const int fd[] = { HEART, LIVER, EYE, MUSCLE, BRAIN, HEART }; vec3 fp = T + V(x, 0.02f + 0.09f * k, z); if (fd[i] == EYE) { for (int e = 0; e < 3; e++) eyeball(fp + V(cosf(e * 2.1f) * 0.07f, -0.02f, sinf(e * 2.1f) * 0.07f), 0.055f, V(cosf(e * 4.0f), 1, sinf(e * 4.0f)), L); } else if (fd[i] == MUSCLE) part(dyn, SC_CHUNK, fp, V(0.15f, 0, 0), V(0, 0.10f, 0), V(0, 0, 0.13f), FLESH, L); else obb(dyn, fp, V(0.12f * k, 0, 0), V(0, 0.10f * k, 0), V(0, 0, 0.11f * k), fd[i], L); vec3 cu = T + V(x + (z ? 0.36f : 0), 0, z ? z * 0.8f : 0.36f); seg(dyn, cu, cu + V(0, 0.16f, 0), 0.045f, BONE, L); obb(dyn, cu + V(0, 0.165f, 0), V(0.036f, 0, 0), V(0, 0.008f, 0), V(0, 0, 0.036f), BLOOD, L); }
        if (!t.done) { box(dyn, m + V(3.2f, 0.34f, 0), V(0.05f, 0.34f, 0.05f), 0, BONE, L); box(dyn, m + V(3.2f, 0.66f, 0), V(0.24f, 0.05f, 0.24f), 0, SKIN, L); }   // your chair, upholstered
        meaty = false;
    }
    void drawHeap(const Mob& m) {
        int L = tmax(8, lightAt(m.p + V(0, 1, 0))); float s = 1 + tmin(m.fed, 6.0f) * 0.07f, ph = m.goal.y, cy = cosf(ph), sy = sinf(ph), dist = len(m.p - pos); bool nr = dist < 22; vec3 C = m.p + V(0, 1.45f * s + 0.06f * sinf(time * 3), 0), r = V(cosf(m.yaw), 0, sinf(m.yaw)), f = V(sinf(m.yaw), 0, -cosf(m.yaw));
        auto dir = [&](int i, int n, float tw) { float y = 1 - 2 * (i + 0.5f) / n, a = i * 2.39996f + tw, q = sqrtf(1 - y * y), z = sinf(a) * q, x = y; float yy = cosf(a) * q; return r * x + V(0, yy * cy - z * sy, 0) + f * (yy * sy + z * cy); }; meaty = nr;   // rolling forward
        for (int i = 0; i < 14; i++) { vec3 d = dir(i, 14, 0.3f), t = norm(cross(d, V(0.3f, 1, 0.2f))), b = cross(d, t); obb(dyn, C + d * (0.62f * s), t * (0.36f * s), b * (0.50f * s), d * (0.40f * s), i % 3 == 0 ? SKIN : i % 3 == 1 ? T_RAW : FLESH, L); }
        for (int i = 0; i < 8; i++) { vec3 d = dir(i, 8, 0.9f), t = norm(cross(d, V(0.2f + i, 1, 0.3f * i))), b = C + d * (0.80f * s); torso(b - t * (0.42f * s), b - t * (0.10f * s) + d * (0.10f * s), b + t * (0.28f * s) + d * (0.06f * s), b + t * (0.55f * s) + d * (0.22f * s), d, 1.12f * s, i % 3 ? T_RAW : SKIN, L); }   // whole people, bent round it
        for (int i = 0; i < 13; i++) { vec3 d = dir(i, 13, 1.1f); head(C + d * (1.16f * s), 0.23f + 0.05f * hashf(i, 1, 1, 61), L, i % 3 ? T_RAW : SKIN); }
        float reachK = dead ? 0 : smooth(7, 3, dist);
        for (int i = 0; i < 24; i++) { vec3 d = dir(i, 24, 2.0f), wv = V(sinf(time * 2.3f + i), sinf(time * 1.9f + i * 2), cosf(time * 2.1f + i * 3)) * 0.22f, sh = C + d * (0.85f * s), el = C + d * (1.38f * s) + wv, me = norm(eye() - el); vec3 hd = norm(d + wv * 1.6f); if (dot(d, me) > 0.2f) hd = norm(hd * (1 - reachK) + me * reachK); vec3 hn = el + hd * 0.48f; hn.y = tmax(hn.y, m.p.y + 0.06f); el.y = tmax(el.y, m.p.y + 0.10f); bodyArm(sh, el, hn, 0.066f, i % 3 ? T_RAW : SKIN, L, 0.3f + 0.4f * sinf(time * 3 + i)); }
        for (int i = 0; i < 5; i++) { vec3 d = dir(i, 5, 0.7f); vec3 a = C + d * (0.9f * s), k = C + d * (1.55f * s), e = k + norm(d + V(0, -1, 0)) * 0.55f; k.y = tmax(k.y, m.p.y + 0.1f); e.y = tmax(e.y, m.p.y + 0.08f); leg(a, k, e, 0.095f, i % 2 ? T_RAW : SKIN, L, d); }   // legs, not where legs go
        if (nr) { vec3 q[18]; float qr[18]; for (int i = 0; i < 18; i++) { float a = i * 0.35f, b = a * 2.3f; q[i] = C + norm(r * cosf(b) * 0.6f + V(0, cosf(a + ph), 0) + f * sinf(a + ph)) * (1.12f * s); qr[i] = 0.075f; } tube(q, qr, 18, INTESTINE, L, 0.2f, 2); }
        meaty = false;
    }
    void drawDread(const Cam& c) {
        for (auto& t : tables) drawTable(t);
        if (blinkP > 0.2f && blinkP < 1.12f) { meaty = true; float z = 0.80f - (blinkP - 0.2f) * 0.18f; vec3 h = c.pos + c.f * z - c.u * 0.02f; headAt(h, 0.26f, -c.f, c.u + c.r * (0.25f * sinf(time * 7)), SKIN, 16, 0.4f + 0.6f * smooth(0.2f, 0.8f, blinkP)); torso(h - c.u * 1.15f + c.f * 0.15f, h - c.u * 0.85f + c.f * 0.12f, h - c.u * 0.48f + c.f * 0.10f, h - c.u * 0.18f + c.f * 0.05f, -c.f, 1.15f, T_RAW, 16); for (int q = -1; q <= 1; q += 2) bodyArm(c.pos + c.r * (q * 0.75f) - c.u * 0.7f + c.f * 0.9f, c.pos + c.r * (q * 0.62f) - c.u * 0.30f + c.f * 0.75f, c.pos + c.r * (q * 0.40f) + c.u * 0.02f + c.f * 0.62f, 0.035f, T_RAW, 16, 0.6f); meaty = false; }
    }
    void hudDread(float W, float H, float S) {
        if (skyOpen > 0.5f && underSky()) { vignette(W, H, 0xff2010, 0.25f + skySeen * 0.75f, 0.75f - skySeen * 0.45f); const char* s = skySeen > 0.05f ? "IT CAN SEE YOU MOVE" : "hold still"; text(W * 0.5f - textW(s, S * 1.1f) * 0.5f, H * 0.66f, s, S * 1.1f, rgba(skySeen > 0.05f ? 0xff4030 : 0xffd0b0, 0.6f + 0.4f * pulse)); }
        if (birth <= 0 && !craftOpen && mySeat()) { const char* s = "E   eat with them"; text(W * 0.5f - textW(s, S * 0.8f) * 0.5f, H * 0.60f, s, S * 0.8f, rgba(0xffd8c0)); }
        if (blinkP < 0) return; auto bump = [](float x) { return clampf(1.25f - fabsf(x) / 0.17f, 0, 1); }; float k = tmax(bump(blinkP - 0.2f), bump(blinkP - 1.12f)); if (k <= 0) return;
        const int N = 40; for (int i = 0; i < N; i++) { float x0 = W * i / N, x1 = W * (i + 1) / N, u = (i + 0.5f) / N * 2 - 1, h = H * (k * 0.62f + (k - 1) * 0.0f) * (1 - 0.18f * (1 - u * u) * (1 - k)); quad(x0, 0, x1 - x0 + 1, h, 0xff08021a); quad(x0, H - h * 0.85f, x1 - x0 + 1, h * 0.85f + 1, 0xff08021a); quad(x0, h, x1 - x0 + 1, 10 * S, 0xff18106a); quad(x0, H - h * 0.85f - 8 * S, x1 - x0 + 1, 8 * S, 0xff18106a); if (i % 2 == 0) tri(x0, h, x1, h, (x0 + x1) * 0.5f + u * 30 * S, h + 70 * S, 0xff040208); }
    }
