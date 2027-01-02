// dig.h - the yard as the player meets it: walking it, driving an excavator, and the pictures of it. Included inside struct Game.
    Site ys[SETS]; int ycur = 2, ynear = -1; vec3 yps = { 0, 0, 16.3f }; bool cab = false, ydoor = false, hdoor = false; float dacc = 0, ycnt = 0, ydoneT = 0;
    Site& y() { return ys[ycur]; } vec3 yardP(int j, vec3 p) const { return siteAt(j) + p * YU; }
    void toYard() { st = ST_YARD; yps = V(0, 0, 16.3f); yaw = 0; pitch = -.04f; ynear = -1; snd(S_TIN, .3f, .6f); }
    void toHall() { st = ST_WALK; ps = V(DOORX, 0, RZ0 + 1.7f); yaw = PI; pitch = -.04f; near_ = -1; snd(S_TIN, .3f, .6f); save(); }
    void climbIn(int j) { ycur = j; st = ST_DIG; Site& q = y(); q.yawT = q.yaw; q.rT = q.r; q.hT = q.h; q.stale = true; zoom = 0; ydoneT = 0; snd(S_CLICK, .4f, .6f); }
    void climbOut() { if (st != ST_DIG) return; Site& q = y(); if (!q.held.empty() || q.shut) q.letGo(rn); q.rotV = 0; st = ST_YARD; yps = siteAt(ycur) - YO + V(-2.8f, 0, PEN + 1.7f); yaw = .25f; pitch = -.08f; q.stale = true; save(); }
    void yardWalk(float dt) {
        yaw += in.rx * .0021f * sens; pitch = clampf(pitch - in.ry * .0021f * sens, -1.35f, 1.3f); vec3 f = V(sinf(yaw), 0, -cosf(yaw)), R = V(cosf(yaw), 0, sinf(yaw)), m = V(0, 0, 0); if (in.key['W'] || in.key[VK_UP]) m = m + f; if (in.key['S'] || in.key[VK_DOWN]) m = m - f; if (in.key['D'] || in.key[VK_RIGHT]) m = m + R; if (in.key['A'] || in.key[VK_LEFT]) m = m - R; float l = len(m), sp = in.key[VK_SHIFT] ? 5.0f : 2.4f; if (l > .1f) { yps = yps + m * (sp * dt / l); float w0 = walk; walk += sp * dt * 3.6f; if ((int)(walk / PI) != (int)(w0 / PI)) snd(S_STEP, .16f, rn.f(.8f, 1.0f)); }
        yps.x = clampf(yps.x, -50.8f, 50.8f); yps.z = clampf(yps.z, PEN + 1.05f, 17.3f); const vec3 e = YO + V(yps.x, 1.66f, yps.z), look = V(cosf(pitch) * sinf(yaw), sinf(pitch), -cosf(pitch) * cosf(yaw)); ynear = -1; float best = .80f; for (int j = 0; j < SETS; j++) { vec3 d = siteAt(j) + V(0, 1.8f, 0) - e; if (fabsf(d.x) > 8) continue; float k = dot(norm(d), look); if (k > best) { best = k; ynear = j; } }
        hdoor = fabsf(yps.x) < 2 && yps.z > 15.4f && look.z > .4f; if (hdoor) ynear = -1; if (in.hit['E'] || in.lh) { if (hdoor) toHall(); else if (ynear >= 0) climbIn(ynear); in.lh = in.ld = false; }
    }
    void digGrab() {
        Site& q = y(); const bool over = Site::overBox(q.G); if (q.shut) { const bool had = !q.held.empty(); q.letGo(rn); snd(S_TIN, had ? .4f : .2f, over ? .5f : .7f); if (had && over) snd(S_SCOOP, .4f, .5f); return; }
        if (over && q.left() == 0) say("THIS CONTAINER IS EMPTY"); else if (over && q.G.y > q.fillY() + 62) { say("LOWER THE GRAB INTO THE CONTAINER"); return; } q.grab(rn); snd(S_TIN, .35f, .45f); if (!q.held.empty()) snd(S_SCOOP, .6f, .5f);
    }
    void digStep(float dt) {
        Site& q = y(); const float zk = 1 - .5f * zoom; q.yawT = clampf(q.yawT + in.rx * .0016f * sens * zk, q.yaw - 1.2f, q.yaw + 1.2f); q.rT = clampf(q.rT - in.ry * .0075f * sens * zk, 2.8f, 8.0f);
        const float v = (in.key['W'] || in.key[VK_UP] ? 1.f : 0) - (in.key['S'] || in.key[VK_DOWN] ? 1.f : 0); q.hT = clampf(q.hT + v * 1.8f * dt + in.wheel * .25f, .3f, 4.6f); q.rotV = ((in.key['D'] || in.key[VK_RIGHT] ? 1.f : 0) - (in.key['A'] || in.key[VK_LEFT] ? 1.f : 0)) * 1.5f;
        if (in.lh || in.hit[VK_SPACE]) digGrab(); if (in.hit['C']) { cab = !cab; snd(S_CLICK, .2f); } zoom = approach(zoom, in.rd ? 1.f : 0.f, dt * 3.2f);
    }
    void yardPhysics(float dt) {
        Site& q = y(); dacc = tmin(dacc + dt, 4 * H120); float hv[SN_N] = {}, hr[SN_N] = {}; int hn[SN_N] = {};
        while (dacc >= H120) { dacc -= H120; if (st == ST_DIG) q.drive(H120); q.carry(); q.w.step(H120 * .25f); for (Kin& k : q.w.kin) { k.x = k.xn; k.q = k.qn; } { const float f = 1 - 1.5f * H120; for (Body& k : q.w.b) if (k.st == 0 && k.x.y < STUFF[k.kind].sh.R * 1.1f + 2) { k.w = k.w * f; k.v.x *= f; k.v.z *= f; } }   /* rough ground: round things do not roll on forever */ for (const Hit& h : q.w.hits) { int k = KINDS[h.kind].s.snd; float R = STUFF[h.kind].sh.R, g = h.v * powf(R, .8f); if (g > hv[k]) { hv[k] = g; hr[k] = R; } hn[k]++; } q.rescue(rn); }
        if (!a) return; static const float BASE[SN_N] = { 2, 4, 9, 6, 12, 15, 3.5f, 4.5f, 8 }; for (int k = 0; k < SN_N; k++) if (hn[k]) { int m = tmin(3, 1 + hn[k] / 8); for (int i = 0; i < m; i++) a->play(k, clampf(hv[k] * .00012f, 0, .45f) * (i ? .6f : 1), clampf(powf(BASE[k] / tmax(.5f, hr[k]), .55f) * .5f, .16f, .7f) * rn.f(.85f, 1.15f), rn.f(-.35f, .35f)); if (hv[k] > 2500) a->play(S_TABLE, clampf(hv[k] * .00004f, 0, .4f), rn.f(.45f, .7f)); }
    }
    void yardTick(float dt) {   /* counting, a truck, being done */
        Site& q = y(); ydoneT = tmax(0.f, ydoneT - dt); ycnt -= dt; if (ycnt > 0) return; ycnt = .25f; q.count(true); if (q.took >= 0) { say(fmt("A TRUCK TOOK THE FULL BAY OF %s", KINDS[q.D().k0 + q.took].name), 3.5f); snd(S_TIN, .45f, .5f); q.took = -1; }
        if (st == ST_DIG && !q.done && q.left() == 0 && q.out == 0 && !q.w.nAct) { q.done = true; ydoneT = 7; snd(S_DONE, .5f); }
    }
    void yardCam(vec3& e, vec3& f, float& fv) {
        if (st == ST_YARD) { e = YO + V(yps.x, 1.66f + sinf(walk) * .012f, yps.z); f = V(cosf(pitch) * sinf(yaw), sinf(pitch), -cosf(pitch) * cosf(yaw)); fv = .98f; return; }
        const Site& q = ys[ycur]; const vec3 o = siteAt(ycur), F = V(sinf(q.yaw), 0, -cosf(q.yaw)), R = V(cosf(q.yaw), 0, sinf(q.yaw)), g = o + q.G * YU;
        if (cab) { e = o + R * -.75f + F * .62f + V(0, 2.52f, 0); f = g + V(0, .25f, 0) - e; fv = 1.2f - .5f * zoom; }
        else { e = o - F * (7.6f - 1.8f * zoom) + R * 3.5f + V(0, 8.6f - 1.8f * zoom, 0); const vec3 t = mixv(o + F * (q.r * .8f) + V(0, 1.0f, 0), g, .4f + .5f * zoom); f = t - e; fv = .98f - .34f * zoom; }
    }
    bool toScreen(vec3 p, float& x, float& yy) const { p = p - eye; const float z = dot(p, fwd), t = tanf(fov / 2); if (z < .1f) return false; x = (dot(p, rgt) / (z * t * asp) + 1) * W / 2; yy = (1 - dot(p, upv) / (z * t)) * 360; return true; }

    // ---- saving
    void saveYard(FILE* f) { u32 m = 0x44524159; fwrite(&m, 4, 1, f); for (Site& q : ys) { u32 n = (u32)q.w.b.size(), d = q.done; float p[3] = { q.yaw, q.r, q.h }; fwrite(q.rem, 4, 4, f); fwrite(q.bankG, 4, 4, f); fwrite(q.bankB, 4, 4, f); fwrite(q.bankK, 4, 4, f); fwrite(p, 4, 3, f); fwrite(&d, 4, 1, f); fwrite(&n, 4, 1, f); for (const Body& b : q.w.b) { Pk k = {}; k.x[0] = b.x.x; k.x[1] = b.x.y; k.x[2] = b.x.z; enq(b.q, k.q); k.kind = b.kind; k.seed = b.seed; fwrite(&k, sizeof k, 1, f); } } }
    void loadYard(FILE* f) {
        u32 m = 0; if (fread(&m, 4, 1, f) != 1 || m != 0x44524159) return;
        for (int j = 0; j < SETS; j++) {
            Site& q = ys[j]; const int k0 = q.D().k0; int a[16], have[4] = {}; float p[3]; u32 d = 0, n = 0; bool ok = fread(a, 4, 16, f) == 16 && fread(p, 4, 3, f) == 3 && fread(&d, 4, 1, f) == 1 && fread(&n, 4, 1, f) == 1 && n <= (u32)q.total && std::isfinite(p[0] + p[1] + p[2]); for (int k = 0; k < 16 && ok; k++) ok = a[k] >= 0 && a[k] <= q.total;
            std::vector<Body> v; for (u32 k = 0; k < n && ok; k++) { Pk z; ok = fread(&z, sizeof z, 1, f) == 1 && z.kind >= k0 && z.kind < k0 + 4 && std::isfinite(z.x[0] + z.x[1] + z.x[2]); if (!ok) break; Body b = {}; b.x = V(z.x[0], z.x[1], z.x[2]); b.q = qnorm(unq(z.q)); b.kind = z.kind; b.seed = z.seed; have[z.kind - k0]++; v.push_back(b); }
            int in = 0; for (int k = 0; k < 4 && ok; k++) { ok = a[k] + a[12 + k] + have[k] == q.total / 4 + (k < q.total % 4); in += a[4 + k] + a[8 + k] - a[12 + k]; } if (!ok || in) { LOG("save: the yard is not readable from container %d on", j + 1); return; }
            memcpy(q.rem, a, 16); memcpy(q.bankG, a + 4, 16); memcpy(q.bankB, a + 8, 16); memcpy(q.bankK, a + 12, 16); q.w.b = v; q.done = d != 0; q.yaw = q.yawT = p[0]; q.r = q.rT = clampf(p[1], 2.8f, 8.0f); q.h = q.hT = clampf(p[2], .3f, 4.6f); q.setFill(); q.pose(1); q.Gv = V(0, 0, 0);
        }
    }

    // ---- pictures
    void bakeSite(int j) {   // what shows of the container's load, and for a site nobody works at: what lies about there
        static std::vector<Inst> by[ME_ITEMS]; for (auto& v : by) v.clear(); Site& q = ys[j]; const Drum& D = q.D(); const Pile& pl = pile[DRUMS + j]; const float y0 = q.fillY(), bot = CBF * YS, hx = CBHX * YS - .6f, hz = CBHZ * YS - .6f; const int TX = (int)ceilf(hx / pl.tile) + 1, TZ = (int)ceilf(hz / pl.tile) + 1;
        if (q.left() > 0) for (int tz = -TZ; tz <= TZ; tz++) for (int tx = -TX; tx <= TX; tx++) for (size_t n = 0; n < pl.p.size(); n++) {
            const PileP& p = pl.p[n]; const float x = p.x + (tx - .5f) * pl.tile, z = p.z + (tz - .5f) * pl.tile; if (fabsf(x) > hx || fabsf(z) > hz || q.rem[p.kind - D.k0] <= 0) continue; const quat pq = unq(p.q); const M34 M = qmat(pq); const vec3 e = Site::ext(STUFF[p.kind].sh);
            const float ax = fabsf(M.x.x) * e.x + fabsf(M.y.x) * e.y + fabsf(M.z.x) * e.z, ay = fabsf(M.x.y) * e.x + fabsf(M.y.y) * e.y + fabsf(M.z.y) * e.z, az = fabsf(M.x.z) * e.x + fabsf(M.y.z) * e.y + fabsf(M.z.z) * e.z, yy = y0 + p.y; if (fabsf(x) + ax > hx || fabsf(z) + az > hz || yy - ay < bot) continue;
            by[KINDS[p.kind].mesh].push_back(look(p.kind, yardP(j, V(CBX * YS + x, yy, z)), pq, p.seed, p.ao)); }
        if (!(j == ycur && st == ST_DIG)) for (const Body& b : q.w.b) by[KINDS[b.kind].mesh].push_back(look(b.kind, yardP(j, b.x), b.q, b.seed, 255));
        const u32 cap = Renderer::YCAP, at = Renderer::SCAP * DRUMS + cap * j; std::vector<Inst> all; q.bats.clear(); for (int m = 0; m < ME_ITEMS; m++) { auto& v = by[m]; if (v.empty()) continue; if (all.size() + v.size() > cap) { LOG("container %d: too many pieces to draw", j + 1); break; } Bat b = { m, j != ycur, true, at + (u32)all.size(), (u32)v.size(), false }; q.bats.push_back(b); all.insert(all.end(), v.begin(), v.end()); } r->still(at, all); q.stale = false;
    }
    void excavator(int j) {
        const Site& q = ys[j]; const vec3 o = siteAt(j); const Site::Arm a = q.arm(); const quat Y = qaxis(V(0, 1, 0), -q.yaw), H = q.headQ(); const vec3 X = V(1, 0, 0); const int sd = j * 37 + 5;
        fi.put(MS_XBASE, o, qI(), ~0u, sd); fi.put(MS_XHOUSE, o, Y, ~0u, sd + 1); fi.put(MS_XBOOM, o + a.S, Y * qaxis(X, a.t1), ~0u, sd + 2); fi.put(MS_XSTICK, o + a.E, Y * qaxis(X, a.t2), ~0u, sd + 3);
        const float c1 = cosf(a.t1), s1 = sinf(a.t1), c2 = cosf(a.t2), s2 = sinf(a.t2), ef = XSZ + XL1 * c1, ey = XSY + XL1 * s1; auto boom = [&](float x, float s, float yy) { return o + q.house(x, XSZ + s * c1 - yy * s1, XSY + s * s1 + yy * c1); };
        auto ram = [&](vec3 A, vec3 B) { const vec3 d = B - A; const float ang = atan2f(d.y, dot(d, V(sinf(q.yaw), 0, -cosf(q.yaw)))); fi.put(MS_XCYL, A, Y * qaxis(X, ang), ~0u, sd + 4); fi.put(MS_XROD, B, Y * qaxis(X, ang + PI)); };
        for (int s = -1; s <= 1; s += 2) ram(o + q.house(XB + s * .40f, XSZ + .1f, XSY - .55f), boom(XB + s * .40f, 2.0f, .30f)); ram(boom(XB, 2.75f, 1.25f), o + q.house(XB, ef - .7f * c2 - .38f * s2, ey - .7f * s2 + .38f * c2));
        const float op = q.jaw * .95f; fi.put(MS_XHEAD, o + a.W, H, ~0u, sd + 5); fi.put(MS_XJAW, o + a.W + qrot(H, V(.3f, -.85f, 0)), H * qaxis(V(0, 0, 1), op)); fi.put(MS_XJAW, o + a.W + qrot(H, V(-.3f, -.85f, 0)), H * qaxis(V(0, 1, 0), PI) * qaxis(V(0, 0, 1), op));
    }
    void lightsYard() {
        ViewU& v = fi.main; fi.zn = .25f; fi.zf = 340; M44 pj = persp44(fov, asp, fi.zn, fi.zf); v.vp = mul44(pj, look44(eye, rgt, upv, fwd)); v.eye[0] = eye.x; v.eye[1] = eye.y; v.eye[2] = eye.z; v.eye[3] = 1; const vec3 L = norm(V(-.42f, .80f, .46f)), f = -L, rr = norm(cross(f, V(0, 1, 0))), uu = cross(rr, f); v.sun[0] = L.x; v.sun[1] = L.y; v.sun[2] = L.z; v.sunC[0] = 2.05f; v.sunC[1] = 1.90f; v.sunC[2] = 1.68f; v.misc[0] = time; v.misc[1] = 1; v.misc[2] = 1;
        const bool dig = st == ST_DIG || shot; const vec3 fo = dig ? siteAt(ycur) + V(0, 1, 0) : eye + norm(V(fwd.x, 0, fwd.z)) * 9 - V(0, 1, 0); const float half = dig ? 11.5f : 15, rng = 70, tx = 2 * half / Renderer::SHA; const float X = roundf(dot(fo, rr) / tx) * tx, Y = roundf(dot(fo, uu) / tx) * tx, Z = dot(fo, f); const vec3 cc = rr * X + uu * Y + f * Z, le = cc + L * (rng * .5f); v.sa = mul44(ortho44(half, half, 0, rng), look44(le, rr, uu, f));
        const vec3 l2 = YO + V(0, 0, 2) + L * 80; v.sb = mul44(ortho44(62, 62, 0, 160), look44(l2, rr, uu, f)); v.shad[0] = half; v.shad[1] = rng; v.shad[2] = 62; v.shad[3] = .012f;
    }
    void drawYard() {
        static const u32 UNDER[SETS] = { 0x5a4a44, 0x4a3c2c, 0x2a2c2e, 0x1a1a1c, 0x3a3c3e }; fi.inst[MS_YARD].push_back(FrameIn::mk(YO, qI(), 1, ~0u, 1)); fi.put(MS_SKY, V(eye.x, 0, eye.z));
        for (int j = 0; j < SETS; j++) { Site& q = ys[j]; const vec3 o = siteAt(j); if (q.stale) bakeSite(j); for (const Bat& t : q.bats) fi.still.push_back(t); fi.inst[MS_SITE].push_back(FrameIn::mk(o, qI(), 1, ~0u, 1, j * 11 + 3)); fi.put(MS_BIGBIN, o + V(CBX, 0, 0), qI(), HEX(q.D().paint), j * 13 + 5); fi.put(MS_YLABEL0 + j, o); if (q.left() > 0) fi.put(MS_YCORE, o + V(CBX, tmax(CBF + .03f, (q.fillY() - pile[DRUMS + j].top * .5f) * YU), 0), qI(), HEX(UNDER[j])); excavator(j); }
        if (st == ST_DIG) { const Site& q = y(); for (const Body& b : q.w.b) fi.inst[KINDS[b.kind].mesh].push_back(look(b.kind, yardP(ycur, b.x), b.q, b.seed, 255)); } else if (y().w.nAct) y().stale = true;
        lightsYard(); fi.fov = fov; fi.blur = paused ? 1.f : 0; fi.expo = .92f;
    }
    bool hudYard() {
        if (st == ST_YARD) {
            ui.disc(W / 2, 360, 2.6f, HEX(0, .5f)); ui.disc(W / 2, 360, 1.8f, WHITE); if (hdoor) ui.over(W / 2, 574, "E  BACK INTO THE HALL", 17, AMBER, 1);
            else if (ynear >= 0) { Site& n = ys[ynear]; ui.over(W / 2, 500, fmt("%02d  %s", ynear + 1, n.D().name), 34, WHITE, 1); std::string t = n.done ? fmt("DONE, %.1f%% CLEAN", n.purity()) : n.left() == n.total && n.w.b.empty() ? std::string("FULL, NOT STARTED") : fmt("%d%% SORTED", (int)(100.f * n.inBays() / n.total)); ui.over(W / 2, 540, t, 19, n.done ? GREEN : WHITE, 1); ui.over(W / 2, 574, "E  CLIMB INTO THE EXCAVATOR", 17, AMBER, 1); }
            else { int d = 0; for (Site& z : ys) d += z.done; ui.over(W / 2, 678, fmt("%d OF %d CONTAINERS DONE", d, SETS), 15, WHITE, 1, .8f); } return true;
        }
        if (st != ST_DIG) return false; Site& q = y(); const Drum& D = q.D(); float x, yy;
        ui.over(30, 28, fmt("%02d  %s", ycur + 1, D.name), 27, WHITE); ui.over(30, 60, fmt("%s LEFT IN THE CONTAINER", num(q.left()).c_str()), 15, WHITE); ui.over(30, 82, fmt("%s OF %s SORTED", num(q.inBays()).c_str(), num(q.total).c_str()), 15, WHITE); if (q.wrong()) ui.over(30, 104, fmt("%s IN THE WRONG BAY", num(q.wrong()).c_str()), 15, AMBER);
        for (int k = 0; k < 4; k++) if (q.bad[k] && toScreen(siteAt(ycur) + Site::bayAt(k) + V(0, 2.7f, 0), x, yy)) ui.over(x, yy, fmt("%d WRONG", q.bad[k]), 13, AMBER, 1);
        if (!cab && toScreen(yardP(ycur, V(q.G.x, q.surf(q.G), q.G.z)), x, yy)) { ui.disc(x, yy, 5.5f, HEX(0, .45f)); ui.disc(x, yy, 3.6f, q.shut ? AMBER : WHITE); ui.disc(x, yy, 1.8f, HEX(0, .6f)); }   /* what the grab hangs over */
        ui.over(W / 2, 692, "MOUSE: SWING AND REACH      W / S: UP AND DOWN      CLICK: GRAB, LET GO      A / D: TURN THE GRAB      C: VIEW      Q: CLIMB OUT", 12.5f, WHITE, 1, .9f);
        if (!q.held.empty()) ui.over(W / 2, 650, q.heldKind >= 0 ? fmt("%d %s", (int)q.held.size(), KINDS[q.heldKind].name) : fmt("%d PIECES", (int)q.held.size()), 16, WHITE, 1); if (msgT > 0) ui.over(W / 2, 560, msg, 20, AMBER, 1, clampf(msgT * 2, 0, 1));
        if (ydoneT > 0) { float k = smooth(0, .5f, 7 - ydoneT) * clampf(ydoneT * 2, 0, 1), w = 470, X = (W - w) / 2, Y = lerpf(-150, 120, k); ui.card(X, Y, w, 128); ui.text(W / 2, Y + 30, fmt("CONTAINER %d IS EMPTY", ycur + 1), 34, INK, 1, .5f); int wr = q.wrong(); ui.text(W / 2, Y + 78, wr ? fmt("%.1f%% CLEAN, %d IN THE WRONG BAY", q.purity(), wr) : std::string("100% CLEAN. NOT ONE PIECE WRONG."), 17, wr ? INK : RED, 1, .3f); }
        return true;
    }
