// pictures.inl - part of struct Game: traveling between the pictures, and the camera, keys and lettering of the cover and the table.
    int world = 0, next = 0, page = 0; float cutT = -1, dyaw = 0, dpitch = 0.25f; Desert ds; Table tb;   // which picture you are in
    static constexpr float CUT = 0.30f;

    void endFrame() { in.click = false; in.dx = in.dy = 0; memset(in.hit, 0, sizeof in.hit); draw(); }
    // Q and E or the two corners on every title, with a snip of the scissors
    int corner(float x, float y) const { if (y < H - 34 * k) return 0; return x < 190 * k ? -1 : x > W - 190 * k ? 1 : 0; }
    void travel(float dt) {
        k = tmin(H / 720, W / 1100);
        if (cutT >= 0) {
            bool before = cutT < CUT; cutT += dt; if (before && cutT >= CUT) { world = next; load(2); go(ST_TITLE); if (world == 1) finished(page); if (world == 2) { tb.start((u32)(clock * 100) + 1); tb.settle(true); } }
            if (cutT > 2 * CUT) cutT = -1; in.click = false; memset(in.hit, 0, sizeof in.hit); return;
        }
        if (st != ST_TITLE) return; int d = in.hit['E'] - in.hit['Q']; if (!d && in.click) d = corner(in.mx, in.my); if (d) { next = (world + d + 3) % 3; cutT = 0; in.click = false; sound(SN_CUT, 0.4f); }
    }
    // a cover with every piece in its place
    void finished(int p) {
        page = p; ds.start(p); for (int i = 0; i < ds.P->n; i++) { const Place& h = ds.P->hole[i]; for (Desert::Cut& c : ds.cut) if (c.kind == h.kind) { c.st = Desert::DONE; c.x = h.x; c.z = h.z; c.yaw = h.yaw; } ds.full[i] = true; }
        ds.x = 0.5f; ds.z = -5; ds.won = true;
    }
    bool cover() const { return st == ST_TITLE || st == ST_WON; }
    void desertCam() {
        vec3 at = V(ds.x, 2.9f, ds.z); float dist = 11.5f, y = dyaw, p = dpitch;
        if (cover()) { float e = st == ST_TITLE ? 1.0f : smooth(0.3f, 1.8f, stT); y = angDiff(dyaw, 0) * (1 - e) + 0.16f * sinf(clock * 0.3f) * e; p = lerpf(dpitch, -0.10f, e); at = mixv(at, V(0.3f, 3.6f, -1), e); dist = lerpf(dist, 14, e); }
        F = V(-sinf(y) * cosf(p), -sinf(p), -cosf(y) * cosf(p)); R = norm(cross(F, V(0, 1, 0))); U = cross(R, F); eye = at + F * -dist; eye.y = tmax(eye.y, 0.5f); cx = W / 2; cy = H / 2; foc = H * 0.88f;
    }
    void other(float dt) {
        const bool ok = in.hit[VK_RETURN] || in.hit[VK_SPACE] || in.click; if (in.hit['M'] && a) a->vol = a->vol > 0 ? 0.0f : 0.8f; tb.view(W, H); float expo = 0, tr = 0;
        if (st == ST_TITLE) {
            if (world == 1) {
                int o = page; if (in.hit[VK_RIGHT] || in.hit['D']) page++; if (in.hit[VK_LEFT] || in.hit['A']) page--; page = tmax(0, tmin(page, NPG - 1));
                for (int i = 0; i < NPG; i++) { vec2 c = pageAt(i); if (fabsf(in.mx - c.x) < 22 * k && fabsf(in.my - c.y) < 22 * k) page = i; } if (o != page) { sound(SN_TICK, 0.3f); finished(page); }
            } else { tb.rest(dt); tb.settle(true, dt); }
            if (in.hit[VK_ESCAPE]) quit = true; else if (ok) begin();
        } else if (st == ST_PLAY) {
            if (in.hit[VK_ESCAPE]) { go(ST_PAUSE); sound(SN_TICK, 0.4f); } else if (in.hit['R']) begin();
            else if (world == 1) {
                dyaw -= in.dx * 0.0030f * sens; dpitch = clampf(dpitch + in.dy * 0.0030f * sens, -0.12f, 1.25f); vec2 key = V2(0, 0);
                if (in.key['D'] || in.key[VK_RIGHT]) key.x += 1; if (in.key['A'] || in.key[VK_LEFT]) key.x -= 1; if (in.key['W'] || in.key[VK_UP]) key.y += 1; if (in.key['S'] || in.key[VK_DOWN]) key.y -= 1; if (key.x && key.y) { key.x *= 0.7071f; key.y *= 0.7071f; }
                desertTick(dt, V2(cosf(dyaw) * key.x - sinf(dyaw) * key.y, -sinf(dyaw) * key.x - cosf(dyaw) * key.y), in.hold || in.key[VK_SPACE], dyaw); tr = ds.beam;
            } else { tableTick(dt, tb.toCard(tb.card, in.mx, in.my), in.hold); expo = tb.cat != Table::SLEEP ? 1.0f : 0.0f; tr = tmin(1.0f, tb.spd * 0.7f); }
        } else if (st == ST_PAUSE) { if (in.hit[VK_ESCAPE] || ok) go(ST_PLAY); else if (in.hit['Q']) leave(); else if (in.hit['R']) begin(); }
        else {
            ds.step(dt, V2(0, 0), false, 0); if (world == 2) { tb.rest(dt); tb.settle(true, dt); }
            if (stT > 1.2f && in.hit['R']) begin(); else if (stT > 1.2f && ok) { if (world == 1 && page + 1 < NPG) { page++; begin(); } else leave(); }
        }
        if (a) { a->world = world; a->hum = st == ST_PAUSE ? 0.3f : 1.0f; a->expo = expo; a->trace = tr; a->breath = sinf(tb.breath); }
        endFrame();
    }
    void leave() { go(ST_TITLE); if (world == 1) finished(page); else tb.start(3); }
    void begin() { sound(world == 1 ? SN_FLAP : SN_TICK, 0.4f); newBest = false; u32 seed = (u32)(clock * 1000) + 1; if (world == 1) { ds.start(page, seed); dyaw = 0; dpitch = 0.22f; } else tb.start(seed); go(ST_PLAY); }
    void record(int slot, float t) { newBest = best[slot] == 0 || t < best[slot]; if (newBest) best[slot] = t; save(); }
    void desertTick(float dt, vec2 mv, bool on, float face) {
        ds.step(dt, mv, on, face); if (ds.evGrab) sound(SN_FLAP, 0.5f); if (ds.evDrop) sound(SN_FLAP, 0.3f, 0.8f); if (ds.evPlace) sound(SN_PLACE, 0.7f, powf(2, ds.placed / 12.0f)); if (ds.evWrong) sound(SN_SLIP, 0.35f, 0.7f);
        if (ds.evRun) sound(SN_TURN, 0.4f, 0.8f); if (ds.evWind) sound(SN_WIND, 0.7f); if (ds.won) { record(NLV + page, ds.t); sound(SN_WIN, 0.5f); go(ST_WON); }
    }
    void tableTick(float dt, vec2 q, bool down) {
        tb.step(dt, q, down); tb.settle(false, dt); if (tb.evLine) sound(SN_TICK, 0.35f, 1.3f); if (tb.evCard) sound(SN_NODE, 0.45f, 0.75f); if (tb.evStir) sound(SN_MRR, 0.30f); if (tb.evHit) sound(SN_PAW, 0.8f);
        if (tb.won) { record(NLV + NPG, tb.t); sound(SN_WIN, 0.5f, 0.75f); go(ST_WON); }
    }

    // ---- lettering on slips of paper; every line is its own slip, cut a little crooked
    vec2 pageAt(int i) const { return V2(W / 2 + (i - (NPG - 1) * 0.5f) * 56 * k, H - 70 * k); }
    void strip(float x, float y, const std::string& t, float size, float align = 0, bool inv = false) {
        size_t i = 0; int n = 0; const float s = size * k;
        while (i <= t.size()) {
            size_t e = t.find('\n', i); if (e == std::string::npos) e = t.size(); std::string l = t.substr(i, e - i);
            if (!l.empty()) {
                float w = Pen::width(l, s), x0 = x - align * w - s * 0.65f, x1 = x0 + w + s * 1.3f, y0 = y - s * 0.5f, y1 = y + s * 1.5f, ink = inv ? 1.0f : 0.0f; u32 h = (u32)(l.size() * 31 + n * 7 + (int)size); auto j = [&](int q) { return (hash1(q, h) - 0.5f) * s * 0.34f; };
                vec2 a = V2(x0 + j(0), y0 + j(1)), b = V2(x1 + j(2), y0 + j(3)), c = V2(x1 + j(4), y1 + j(5)), d = V2(x0 + j(6), y1 + j(7)); pen.tri(a, b, c, 0, ink); pen.tri(a, c, d, 0, ink); pen.text(x - align * w, y, l, s, 0, 1 - ink);
            }
            y += s * 2.05f; i = e + 1; n++;
        }
    }
    void corners() { if (st != ST_TITLE) return; int h = corner(in.mx, in.my); strip(22 * k, H - 24 * k, std::string("< Q  ") + PICT[(world + 2) % 3], 10, 0, h < 0); strip(W - 22 * k, H - 24 * k, std::string(PICT[(world + 1) % 3]) + "  E >", 10, 1, h > 0); }
    // the picture is cut into strips from both sides, and the next one lies under them
    void blades() {
        if (cutT < 0) return; const int N = 9; const float s = 30 * k, u = cutT / CUT;
        for (int i = 0; i < N; i++) {
            float d = 0.35f * i / N, a = smooth(d, d + 0.6f, u), b = smooth(1 + d, 1.6f + d, u), y0 = H * i / N, y1 = H * (i + 1) / N + 1, x0 = b > 0 ? lerpf(-s, W + s, b) : -s, x1 = lerpf(-s, W + s, a);
            if (i & 1) { float t = W - x0; x0 = W - x1; x1 = t; } if (x1 - x0 < s) continue; float o = s * 0.5f; pen.tri(V2(x0 - o, y0), V2(x1 + o, y0), V2(x1 - o, y1), 0, 1); pen.tri(V2(x0 - o, y0), V2(x1 - o, y1), V2(x0 + o, y1), 0, 1);
        }
    }
    void stopped() { strip(W / 2, H / 2 - 74 * k, "STOPPED", 28, 0.5f, true); strip(W / 2, H / 2 - 4 * k, "CLICK  GO ON\nR  AGAIN\nQ  THE TITLE", 13, 0.5f); }

    void matrix(Globals& g, float nz, float fz) const {
        float a = 2 * foc / W, b = 2 * foc / H, ox = 2 * cx / W - 1, oy = 2 * cy / H - 1, zz = fz / (fz - nz); vec3 rx = R * a + F * ox, ry = U * -b + F * oy, rz = F * zz; const vec3 row[4] = { rx, ry, rz, F };
        for (int i = 0; i < 4; i++) { g.vp[i] = row[i].x; g.vp[4 + i] = row[i].y; g.vp[8 + i] = row[i].z; g.vp[12 + i] = -dot(row[i], eye); } g.vp[14] -= zz * nz;
    }
    void drawOther() {
        fi.world.clear(); fi.over.clear(); fi.heads.clear(); fi.pulp.clear(); fi.creep = false; Globals& g = fi.g; memset(&g, 0, sizeof g); auto put = [](float* d, vec3 v, float w) { d[0] = v.x; d[1] = v.y; d[2] = v.z; d[3] = w; };
        g.misc[0] = clock; g.misc[2] = W; g.misc[3] = H; pen.o = &fi.over; const float m = W / 2;
        if (world == 1) {
            desertCam(); put(g.fg, V(0.17f, 0.07f, 0.11f), 1); put(g.bg, V(0.99f, 0.95f, 0.84f), 1); matrix(g, 0.3f, 160); put(g.cam, eye, 1); put(g.right, R, 0); put(g.up, U, 0); put(g.fwd, F, 0); g.frame[0] = cx; g.frame[1] = cy; g.frame[2] = foc; ds.draw(fi, clock, dyaw, eye, cover());
            if (cover() && (st == ST_TITLE || stT > 1.2f)) {
                float s = 74 * k, y = 26 * k; for (int q = 0; q < 4; q++) pen.text(m + q * 2 * k, y + q * 2 * k, "CUT-OUT TALES", s, 0.5f, 1, 0.25f); pen.text(m, y, "CUT-OUT TALES", s, 0.5f, 0, 0.17f); strip(m, 122 * k, PG[page].title, 15, 0.5f, true); strip(W - 30 * k, 128 * k, "25 CENTS", 14, 1); strip(30 * k, 128 * k, fmt("NO. %d", page + 1), 14);
                if (st == ST_TITLE) {
                    for (int i = 0; i < NPG; i++) { vec2 c = pageAt(i); strip(c.x, c.y - 9 * k, fmt("%d", i + 1), 18, 0.5f, i == page); } strip(30 * k, H - 130 * k, "WASD   FLY\nMOUSE  LOOK\nCLICK  HOLD FOR THE BEAM", 12); if (best[NLV + page] > 0) strip(W - 30 * k, H - 84 * k, "BEST " + clockText(best[NLV + page]), 13, 1);
                } else strip(m, H - 56 * k, (newBest ? "BEST TIME  " : "") + clockText(ds.t) + (page + 1 < NPG ? "  CLICK FOR THE NEXT COVER" : "  THAT WAS THE LAST COVER"), 14, 0.5f);
            }
            if (st == ST_PLAY || st == ST_PAUSE) {
                strip(m, 26 * k, PG[page].title, 17, 0.5f, true); if (ds.t < 12) strip(30 * k, 28 * k, PG[page].note, 13); strip(W - 30 * k, 28 * k, fmt("%d OF %d\n", ds.placed, ds.P->n) + clockText(ds.t), 14, 1);
                if (ds.wrongT < 2.6f) strip(m, H - 58 * k, "IT ONLY FITS FROM THE SIDE WITH THE RED LINE", 14, 0.5f, true); else if (page == 0 && ds.t < 30 && !ds.placed) strip(m, H - 58 * k, ds.held >= 0 ? "FLY IT TO ITS HOLE AND LET GO" : "HOLD CLICK ABOVE A PIECE TO LIFT IT", 14, 0.5f);
                if (st == ST_PAUSE) stopped();
            }
        } else {
            put(g.fg, V(0.80f, 0.87f, 0.86f), 1); put(g.bg, V(0.030f, 0.042f, 0.042f), 1); tb.view(W, H); tb.draw(fi, pen, cover());
            if (st == ST_TITLE) { strip(W - 40 * k, 44 * k, "THE TABLE", 38, 1); strip(m - 336 * k, H - 140 * k, "DRAW THE THREE CARDS.\nHOLD CLICK AND FOLLOW THE LINE.\nFAST LINES ARE LOUD.\nIF THE EARS TWITCH, LIFT THE PEN.", 11); if (best[NLV + NPG] > 0) strip(m, H - 34 * k, "BEST " + clockText(best[NLV + NPG]), 12, 0.5f); }
            else if (st == ST_WON) strip(m, H - 48 * k, (newBest ? "BEST TIME  " : "") + clockText(tb.t) + fmt("  %d PAW%s", tb.hits, tb.hits == 1 ? "" : "S"), 15, 0.5f);
            else {
                strip(W - 26 * k, 26 * k, clockText(tb.t), 13, 1); const float y = H - 44 * k; if (tb.doneT > 0.6f) strip(30 * k, y, tb.c[tb.card].name, 18); else if (tb.cat == Table::STRIKE) strip(30 * k, y, "IT SAW THE PEN", 13); else if (tb.card == 0 && tb.cur == 0 && tb.hits == 0 && tb.t < 12) strip(30 * k, y, "HOLD CLICK ON THE RING AND FOLLOW THE LINE", 13);
                if (st == ST_PAUSE) stopped();
            }
        }
        corners(); blades();
    }
