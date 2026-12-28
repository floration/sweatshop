    // career.inc - part of struct Game: the main menu, and a level played against the clock. What there is to do in the park, how it is noticed,
    // what it is worth, and the things that are only there for it: targets, letters and cans.
    enum Screen { PLAY, TITLE, CAREER, DEV, OVER }; int screen = PLAY, row = 0; bool king = false; u32 doneAll = 0; bool kinged = false;      // doneAll: a bit for every objective ever done. kinged: all of them in one run
    enum { NGOALS = 6, NTARGETS = 14, NLETTERS = 6, NSODAS = 3 }; static constexpr float FAR_ = 15, LINE = Park::Z + 0.05f, TR = 0.25f, SHAKE = 6;      // from how far counts as far, where the goals stand, size of a target in a goal, how hard the frame has to be hit to lose its can
    static constexpr u32 ALLDOWN = (1u << NTARGETS) - 1; u32 downed[2] = { 0, 0 }; bool sure = false;      // downed: the targets that are down, for good. King's mode has its own. sure: reset pressed once
    static const char* goalName(int i) { static const char* const N[NGOALS] = { "LUCKY BOUNCE", "ALL FALL DOWN", "BEFORE IT LANDS", "THIRSTY WORK", "SPELLING TEST", "NOT COMING BACK" }; return N[i]; }
    enum { G_POST, G_TARGETS, G_VOLLEY, G_CANS, G_LETTERS, G_FOREST };
    struct Target { bool hit = false, rest = false; vec3 p = { 0, 0, 0 }, v = { 0, 0, 0 }; float a = 0, w = 0, lain = 0; };
    struct Shot { bool on = false, volley = false, post = false, bar = false, in = false, out = false; vec3 from = { 0, 0, 0 }; };      // what has become of a ball since it was struck
    struct Run { bool on = false, king = false, his = false, drank = false; float t = 0; int score = 0; u32 done = 0; Target target[NTARGETS]; bool letter[NLETTERS] = {}, can[NSODAS] = {}; Loose soda[NSODAS]; Shot shot[4]; } run; char pop[64] = ""; float popT = 0;

    enum { STRUNG, WIRED, STAKE, BRANCH, LEAVES }; struct Spot { vec3 p, n; float r; int on; float top; };      // where a target is, which way it faces, its size, what holds it, and for a branch how high the strings go
    static bool inCrown(vec3 p) { for (const Tree& t : TREES) for (int i = 0; i < NBLOBS; i++) { vec3 c; float r; Park::blob(t, i, c, r); if (len(p - c) < r) return true; } return false; }
    static const Spot& spotOf(int k) {
        static Spot S[NTARGETS]; static bool made = false; if (made) return S[k]; made = true; int n = 0; auto put_ = [&](vec3 p, float nx, float nz, float r, int on) { Spot s = { p, norm(V(nx, 0, nz)), r, on, 0 }; if (on == BRANCH) for (s.top = p.y + r; s.top < p.y + 4 && !inCrown(V(p.x, s.top - 0.35f, p.z)); s.top += 0.05f) {} S[n++] = s; };
        for (int i = 0; i < 4; i++) put_(V((i & 1 ? 1 : -1) * (1.5f - 0.045f - 0.05f - TR), 2.0f - 0.045f - 0.06f - TR, (i & 2 ? 1 : -1) * LINE), 0, 1, TR, STRUNG);
        const float in = 0.30f, x0 = Park::FX + in, x1 = Park::SEAT + 3 * Park::DEEP - 0.35f, z = Park::FZ - in; for (int s = -1; s <= 1; s += 2) { put_(V(x0, 4.25f, s * z), 1, -s, 0.30f, WIRED); put_(V(x0, 2.3f, s * z), 1, -s, 0.30f, WIRED); put_(V(x1, 4.25f, s * (z + 0.22f)), 0, -s, 0.30f, WIRED); }      // the corners of the cage
        put_(V(10.5f, 3 * Park::STEP + 0.85f, 9.6f), -1, 0, 0.30f, STAKE); put_(V(8.98f, Park::STEP + 0.80f, -6.4f), -1, 0, 0.30f, STAKE);      // among the seats
        put_(V(13.6f, 4.3f, 1.0f), -1, 0, 0.32f, BRANCH); { const Tree& t = TREES[7]; const vec3 c = V(t.x, t.y + t.h * 0.95f, t.z), d = norm(V(2 - t.x, 0, -4 - t.z)); float a = t.r * 1.6f; while (a > 0 && !inCrown(c + d * a)) a -= 0.02f; put_(c + d * (a + 0.25f), d.x, d.z, 0.45f, LEAVES); }      // from a branch, and out of a tree behind the fence
        return S[k];
    }
    static vec3 targetAt(int i) { return spotOf(i).p; }
    static vec3 sodaAt(int i) { return i < 2 ? V(0, 2.0f + 0.045f + guy::CAN_H, (i ? 1 : -1) * LINE) : V(Park::SEAT + 2.3f * Park::DEEP, 3 * Park::STEP + guy::CAN_H, 3.3f); }
    vec3 letterAt(int i) const { static const float P[NLETTERS][2] = { { -7.4f, -12.2f }, { 7.6f, -4.5f }, { 10.45f, -11.6f }, { 16.8f, 7.5f }, { -7.4f, 4.5f }, { 6.6f, 13.2f } }; const vec3 p = V(P[i][0], 4, P[i][1]); return V(p.x, Yard::floorAt(W, p, 0) + 0.85f, p.z); }

    // ------------------------------------------------------------------ from one screen to the next
    float wait = 0; void show(int s) { wait = s == OVER ? 0.6f : 0; screen = s; row = 0; menu = sure = false; page = sel = top = 0; charging = false; rumLo = rumHi = 0; list(); }
    void toMenu(int s) { run = Run(); go(firstOf(1)); him.reset(); pos = ppos = V(10.5f, 3 * Park::STEP, 9.5f); yaw = pyaw = -0.60f; pitch = ppitch = -0.12f; standStill(); put(0, V(-1.5f, (float)W.P.radius, 1)); label = popT = 0; slow = false; show(s); }      // seen from the seats
    void startRun() { run = Run(); run.on = true; run.king = king; go(firstOf(1)); him.reset(); for (int i = 0; i < NTARGETS; i++) { Target& t = run.target[i]; t.p = targetAt(i); if (!(downed[king] >> i & 1)) continue; t.hit = t.rest = true; t.a = PI / 2; if (i < 4) t.p.z -= t.p.z > 0 ? 0.4f : -0.4f; t.p.y = Yard::floorAt(W, t.p, 0) + 0.02f; } if (downed[king] == ALLDOWN) run.done |= 1u << G_TARGETS; if (!king && doneAll >> G_LETTERS & 1) for (bool& l : run.letter) l = true; for (int i = 0; i < NSODAS; i++) run.soda[i].m = mTo(sodaAt(i)) * rotY(i * 2.1f + 0.4f); snprintf(toast, sizeof toast, "%s", king ? "PARK, KING'S MODE" : "PARK"); popT = 0; slow = false; show(PLAY); sodaBones(); }
    void wipe() { doneAll = downed[0] = downed[1] = 0; kinged = false; save(); }      // the level as if nobody had ever played it
    float limit() const { return run.king ? 300.0f : (float)K.limit; }      // seconds. King's mode always has its five minutes
    void leave() { toMenu(run.on ? CAREER : DEV); }
    void idle(float dt) { wait = tmax(0.0f, wait - dt); if (screen == OVER) return; now += dt; him.tick(dt, W, pos + V(0, 1.62f, 0), foot); hear(); }      // behind the menu. wait: whoever is still hammering the buttons when the time is up has not picked anything
    int rows() const { return screen == TITLE ? 4 : screen == DEV ? NLEVELS + 1 : 3; }
    void screenMove(int dy, int dx, bool ok, bool back) {
        if (wait > 0) return; if (dy) { sure = false; row = (row + dy + rows()) % rows(); if (A) A->play(S_UI, 0.3f); } if (screen == CAREER && row == 1 && (dx || ok)) { king = !king; return; } if (back && screen != TITLE) { if (screen == OVER) toMenu(CAREER); else show(TITLE); return; } if (!ok) return;
        if (screen == TITLE) { if (row == 0) show(CAREER); else if (row == 1) show(DEV); else if (row == 2) menu = true; else quit = true; }
        else if (screen == CAREER) { if (row == 0) startRun(); else show(TITLE); }
        else if (screen == DEV) { if (row < NLEVELS) { him.reset(); go(firstOf(LEVEL_ORDER[row])); show(PLAY); } else show(TITLE); }
        else if (screen == OVER) { if (row == 0) startRun(); else if (row == 1) toMenu(CAREER); else if (!sure) sure = true; else { wipe(); startRun(); } }
    }

    // ------------------------------------------------------------------ what happens in a run
    void score(int n, const char* what) { run.score += n; snprintf(pop, sizeof pop, "%s  +%d", what, n); popT = 1.8f; if (A) A->play(S_UI, 0.35f, 1.3f); }
    void finish(int i) {
        if (run.done >> i & 1) return; run.done |= 1u << i; const bool fresh = run.king || !(doneAll >> i & 1); doneAll |= 1u << i; if (fresh) { snprintf(toast, sizeof toast, "%s", goalName(i)); label = 2.5f; if (A) A->play(S_UI, 0.6f, 0.75f); }
        if (run.king && run.done == (1u << NGOALS) - 1) { kinged = true; snprintf(toast, sizeof toast, "KING'S MODE DONE"); label = 4; } save();
    }
    static int count(const bool* b, int n) { int k = 0; for (int i = 0; i < n; i++) k += b[i]; return k; }
    void struck(bool volley) { Shot& s = run.shot[cur]; s = Shot(); s.on = true; s.volley = volley; s.from = F(ball().p); }      // called right before the boot hits
    void canDown() { char t[32]; const int n = count(run.can, NSODAS) + run.drank; snprintf(t, sizeof t, "CAN %d/%d", n, NSODAS + 1); score(250, t); if (n == NSODAS + 1) finish(G_CANS); }
    void topple(int i, vec3 v, vec3 w) { if (run.can[i]) return; run.can[i] = true; Loose& l = run.soda[i]; l.on = true; l.juice = 1; l.v = v; l.w = w; him.sound(S_CAN, 0.7f, 1, l.m.p); canDown(); }
    bool fells(int k, vec3 c, vec3 v) {      // a ball with its middle at c: does it touch this target? Then it is down, now and in every run after this
        Target& t = run.target[k]; if (t.hit) return false; const Spot& s = spotOf(k); const vec3 e = c - t.p; const float R = (float)W.P.radius; if (len(e) > s.r + R) return false; const float off = dot(e, s.n), side = tmax(0.0f, len(e - s.n * off) - s.r); if (off * off + side * side > R * R) return false;
        t.hit = true; t.v = v * 0.4f; t.w = clampf(-e.y * dot(v, s.n) * 1.5f, -14, 14); if (A) A->play(S_WOOD, clampf(len(v) / 20, 0.2f, 0.8f) / (1 + 0.05f * len(c - pos)), 1.25f); u32& m = downed[run.king]; m |= 1u << k; int n = 0; for (int i = 0; i < NTARGETS; i++) n += m >> i & 1; char w[32]; snprintf(w, sizeof w, "TARGET %d/%d", n, NTARGETS); score(250, w); if (m == ALLDOWN) finish(G_TARGETS); save(); return true;
    }
    void runImpact(const Impact& h) {      // the ball against something: a target that hangs right in front of it, or the frame of a goal
        if (h.ball < 4 && h.speed > 1) for (int k = 0; k < NTARGETS; k++) fells(k, F(h.p + h.n * W.P.radius), F(W.balls[h.ball].v));
        const float x = fabsf((float)h.p.x), y = (float)h.p.y, z = fabsf((float)h.p.z); if (h.surf != SF_METAL || x > 1.6f || y > 2.1f || z < LINE - 0.08f || z > LINE + 1.0f) return; const int s = h.p.z > 0; if (h.speed > SHAKE) topple(s, V(him.rn(-0.5f, 0.5f), him.rn(0.9f, 1.5f), (s ? -1 : 1) * him.rn(0.6f, 1.1f)), V(him.rn(-7, 7), him.rn(-2, 2), him.rn(-7, 7)));
        if (h.ball > 3 || z > LINE + 0.06f) return; Shot& k = run.shot[h.ball]; if (!k.on) return; if (y > 1.95f && x < 1.5f) { if (!k.bar) score(100, "CROSSBAR"); k.bar = true; } else { if (!k.post) score(100, "POST"); k.post = true; }
    }
    void runTick(float dt) {
        popT = tmax(0.0f, popT - dt); if (!run.on) return; const float R = (float)W.P.radius, EX = Park::SEAT + 3 * Park::DEEP; if (soling) run.shot[cur].on = false;
        for (int i = 0; i < 4; i++) { Ball& b = W.balls[i]; const vec3 q = F(b.p), o = F(prev[i].p), d = q - o; const float v = len(F(b.v)); if (len(d) > 1.5f) { run.shot[i].on = false; continue; } Shot& s = run.shot[i];
            for (int k = 0; k < NLETTERS; k++) if (!run.letter[k] && len(q - letterAt(k)) < 0.45f) spell(k);
            if (v < 1) continue;
            for (int k = 0; k < NTARGETS; k++) if (!run.target[k].hit && len(q - run.target[k].p) < 1.5f) for (int j = 1; j <= 8; j++) if (fells(k, o + d * (j / 8.0f), F(b.v))) { b.v = b.v * 0.92; break; }
            for (int k = 0; k < NSODAS; k++) if (!run.can[k]) { const vec3 c = sodaAt(k); for (int j = 1; j <= 4; j++) { const vec3 e = c - (o + d * (j / 4.0f)), a = V(e.x, e.y - clampf(e.y, -0.03f, 0.03f), e.z); if (len(a) > R + guy::CAN_R) continue; const vec3 n = norm(a); const float push = tmax(0.0f, dot(F(b.v), n)) * 1.3f * 0.43f * 0.35f / 0.78f; b.v += D(n * (-push / 0.43f)); topple(k, n * (push / 0.35f) + F(b.v) * 0.2f + V(0, 0.8f, 0), cross(V(0, 1, 0), n) * tmin(v, 15.0f) + V(0, 3, 0)); break; } }
            if (!s.on) continue; const float far_ = len2d(s.from - V(clampf(s.from.x, -1.5f, 1.5f), 0, q.z > 0 ? LINE : -LINE));
            if (!s.in && fabsf(q.z) > LINE + R && fabsf(o.z) <= LINE + R && q.z * o.z > 0 && fabsf(q.x) < 1.5f && q.y < 2) { s.in = true; const bool f = far_ >= FAR_; char t[48]; snprintf(t, sizeof t, "%s%sGOAL", f ? "LONG RANGE " : "", s.volley ? "VOLLEY " : ""); score(100 + (f ? 250 : 0) + (s.volley ? 250 : 0), t); if (f && s.post) finish(G_POST); if (f && s.volley) finish(G_VOLLEY); }
            if (!s.out && q.y > Park::FH - 0.2f && (q.x < Park::FX || (fabsf(q.z) > Park::FZ && q.x < EX))) { s.out = true; score(100, "OUT OF THE PARK"); finish(G_FOREST); } }
        for (int k = 0; k < NLETTERS; k++) if (!run.letter[k]) { const vec3 e = letterAt(k) - pos; if (len2d(e) < 0.75f && fabsf(e.y - 0.85f) < 1.2f) spell(k); }
        if (run.his && !him.hasCan && !run.drank) { run.drank = true; canDown(); } run.his = him.hasCan;
        for (int i = 0; i < NSODAS; i++) him.fall(run.soda[i], true, W, foot, dt); sodaBones();
        for (int k = 0; k < NTARGETS; k++) { Target& t = run.target[k]; if (!t.hit || t.rest) continue;      // it comes off whatever held it, drops and ends up flat on the ground
            const vec3 o = t.p; t.v.y -= 9.81f * dt; t.p += t.v * dt; t.a += t.w * dt; if (k < 4) { const float s = t.p.z > 0 ? 1.0f : -1.0f, in = fabsf(t.p.z) - LINE; if (in > 0.70f) { t.p.z = s * (LINE + 0.70f); t.v.z *= -0.1f; } if (in > 0 && fabsf(t.p.x) > 1.2f) { t.p.x = t.p.x > 0 ? 1.2f : -1.2f; t.v.x = 0; } }
            else if (t.p.y < Park::FH) { auto stop = [&](float& p, float was, float& v, float at_) { if ((was - at_) * (p - at_) > 0) return; p = at_ + (was > at_ ? 0.08f : -0.08f); v *= -0.2f; }; if (t.p.x < Park::BACK) { stop(t.p.z, o.z, t.v.z, Park::FZ); stop(t.p.z, o.z, t.v.z, -Park::FZ); } if (fabsf(t.p.z) < Park::FZ) stop(t.p.x, o.x, t.v.x, Park::FX); }      // the fence holds it on its side
            const float c = cosf(t.a), n = sinf(t.a), low = Yard::floorAt(W, t.p, 0.15f) + spotOf(k).r * fabsf(c) + 0.02f; if (t.p.y > low) continue; if ((t.lain += dt) > 4) { t.rest = true; t.a = n > 0 ? PI / 2 : -PI / 2; t.p.y = low - spotOf(k).r * fabsf(c); continue; } t.p.y = low; if (t.v.y < 0) t.v.y *= -0.2f; const float slow_ = expf(-7 * dt); t.v.x *= slow_; t.v.z *= slow_; t.w = (t.w + (c > 0 ? 1 : -1) * (n < 0 ? -1 : 1) * fabsf(c) * 45 * dt) * slow_; }
        run.t += dt; if (run.t >= limit()) { show(OVER); save(); }
    }
    void spell(int k) { run.letter[k] = true; const int n = count(run.letter, NLETTERS); char t[8] = { "PELOTA"[k], 0 }; score(100, t); if (n == NLETTERS) finish(G_LETTERS); }
    void sodaBones() { for (int i = 0; i < NSODAS; i++) { if (run.on) him.bone[B_SODA + i] = run.soda[i].m; else memset((void*)&him.bone[B_SODA + i], 0, sizeof(M34)); } }

    // ------------------------------------------------------------------ the picture of it
    void drawRun(FrameDesc& f) {
        if (!run.on) return; f.props = true; const vec3 red = V(0.80f, 0.10f, 0.09f), white = V(0.95f, 0.95f, 0.92f), string = V(0.85f, 0.85f, 0.80f);
        for (int i = 0; i < NTARGETS; i++) { const Target& t = run.target[i]; const Spot& o = spotOf(i); const int S = len(t.p - f.cam) < 6 ? 40 : 26; const float c = cosf(t.a), s = sinf(t.a), T = 0.012f, TR = o.r; const vec3 up = V(0, 1, 0), X = cross(up, o.n), Y = up * c + o.n * s, Z = o.n * c - up * s; auto P = [&](float r, int j, float z) { const float a = j * 2 * PI / S; return t.p + X * (cosf(a) * r) + Y * (sinf(a) * r) + Z * z; };
            for (int j = 0; j < S; j++) { for (int k = 0; k < 5; k++) { const float r1 = TR * (5 - k) / 5, r0 = TR * (4 - k) / 5; for (int z = -1; z <= 1; z += 2) quad(f.dyn, P(r0, j, z * T), P(r1, j, z * T), P(r1, j + 1, z * T), P(r0, j + 1, z * T), Z * (float)z, k & 1 ? white : red, M_FLAT); } const float a = (j + 0.5f) * 2 * PI / S; quad(f.dyn, P(TR, j, -T), P(TR, j + 1, -T), P(TR, j + 1, T), P(TR, j, T), X * cosf(a) + Y * sinf(a), red, M_FLAT); }
            if (o.on == STAKE) tube(f.dyn, V(o.p.x, Yard::floorAt(W, o.p, 0), o.p.z), o.p - up * (TR - 0.01f), 0.018f, 0.018f, V(0.62f, 0.47f, 0.30f), 3, M_FLAT);
            if (!t.hit && o.on == WIRED) for (int k = -1; k <= 1; k += 2) { const vec3 a = t.p + X * (k * (TR - 0.02f)); tube(f.dyn, a, a - o.n * 0.12f, 0.004f, 0.004f, string, 2, M_FLAT, false); }
            if (!t.hit && o.on == BRANCH) for (int k = -1; k <= 1; k += 2) { const vec3 a = t.p + X * (k * 0.12f); tube(f.dyn, a + up * (sqrtf(TR * TR - 0.0144f) - 0.01f), V(a.x, o.top, a.z), 0.005f, 0.005f, string, 2, M_FLAT, false); }
            if (!t.hit && o.on == STRUNG) { const float side = t.p.x > 0 ? 1.0f : -1.0f; for (int k = -1; k <= 1; k += 2) tube(f.dyn, t.p + V(k * 0.12f, sqrtf(TR * TR - 0.0144f) - 0.01f, 0), V(t.p.x + k * 0.12f, 1.96f, t.p.z), 0.004f, 0.004f, string, 2, M_FLAT, false); tube(f.dyn, t.p + V(side * (TR - 0.01f), 0, 0), V(side * 1.46f, t.p.y, t.p.z), 0.004f, 0.004f, string, 2, M_FLAT, false); } }
        for (int i = 0; i < NLETTERS; i++) { if (run.letter[i]) continue; const vec3 m = letterAt(i), q = neon(i), n = V(0, 1, 0);      // the letters: neon, see glow.frag. First the light on the ground, then the tube with its glow
            const float C4[6][2] = { { -1, -1 }, { 1, -1 }, { 1, 1 }, { -1, -1 }, { 1, 1 }, { -1, 1 } }; const float G = 1.3f, low = i == 2 ? Park::SEAT + 2 * Park::DEEP : -99.0f, high = i == 1 ? Park::SEAT : 99.0f, lift = i == 2 || i == 3 ? 0.012f : 0.035f;
            for (auto& c : C4) { const float x = clampf(m.x + c[0] * G, low, high), z = clampf(m.z + c[1] * G, -Park::FZ + 0.1f, Park::FZ - 0.1f); f.glow.push_back(vtx(V(x, m.y - 0.85f + lift + (i == 3 ? (x - m.x) * tanf(0.17f) : 0), z), m, q, 8 + i, n)); }
            for (auto& c : C4) f.glow.push_back(vtx(m, V(c[0], c[1], 0), q, i, n)); }
        for (const Loose& l : run.soda) if (len(l.m.p - pos) < 4) blob(f, at(l.m, V(0, -0.026f, 0)), guy::CAN_R, at(l.m, V(0, 0.026f, 0)));
    }
    static vec3 neon(int i) { static const vec3 N[NLETTERS] = { V(1, 0.16f, 0.56f), V(1, 0.44f, 0.06f), V(1, 0.88f, 0.12f), V(0.20f, 1, 0.36f), V(0.10f, 0.80f, 1), V(0.62f, 0.30f, 1) }; return N[i]; }
    static void blob(FrameDesc& f, vec3 a, float r, vec3 c) { Caster k; memset(&k, 0, sizeof k); k.a[0] = a.x; k.a[1] = a.y; k.a[2] = a.z; k.a[3] = r; k.b[3] = len(c - a) > 0.001f ? 2.0f : 0.0f; k.c[0] = c.x; k.c[1] = c.y; k.c[2] = c.z; f.cast.push_back(k); }      // a shadow. Only near you, because all of yours are looked at together
    void goalList(Ui& u, float x, float y, u32 done, Col on, Col off) {      // the names, ticked off
        for (int i = 0; i < NGOALS; i++, y += 15) { const bool d = done >> i & 1; u.rect(x, y, 9, 9, C(0, 0, 0, 0.45f)); u.rect(x, y, 9, 1, off); u.rect(x, y + 8, 9, 1, off); u.rect(x, y, 1, 9, off); u.rect(x + 8, y, 1, 9, off); if (d) { for (int k = 0; k < 3; k++) u.rect(x + 2 + k, y + 4 + k, 1, 2, on); for (int k = 0; k < 6; k++) u.rect(x + 4 + k, y + 6 - k, 1, 2, on); } u.text(x + 16, y, goalName(i), d ? on : off); }
    }
    void drawClock(Ui& u, int SW, Col W1, Col W2, Col ON) {
        const int s = (int)ceilf(tmax(0.0f, limit() - run.t)); u.textf(SW * 0.5f, 10, s <= 10 ? C(0.98f, 0.30f, 0.22f) : W1, 2, 1, "%d:%02d", s / 60, s % 60); u.textf(10, 10, W1, 1, 0, "%d", run.score); float x = SW - 82.0f; if (count(run.letter, NLETTERS) < NLETTERS) for (int i = 0; i < NLETTERS; i++, x += 13) { const char t[2] = { "PELOTA"[i], 0 }; const vec3 q = neon(i); u.text(x, 10, t, run.letter[i] ? C(q.x, q.y, q.z) : fade(W2, 0.8f)); }
        if (popT > 0) u.textf(SW * 0.5f, 40, fade(ON, clampf(popT * 3, 0, 1)), 1, 1, "%s", pop);
    }
    void drawScreen(Ui& u, int SW, int SH) {
        const Col W1 = C(0.96f, 0.96f, 0.93f), W2 = C(0.70f, 0.71f, 0.72f), ON = C(1, 0.82f, 0.30f); const float w = 230, x = screen == OVER ? floorf((SW - w) / 2) : 40.0f; float y = screen == OVER ? 60.0f : 50.0f, h = screen == OVER ? 235.0f : screen == CAREER ? 266.0f : 136.0f - 19 * (4 - rows()); u.rect(x - 16, y - 14, w + 32, h, C(0.05f, 0.06f, 0.08f, 0.82f));
        static const char* const HEAD[5] = { "", "REMI-GAILLARD", "CAREER", "DEV LEVEL SELECT", "TIME'S UP" }; u.text(x, y, HEAD[screen], W1, 2); y += 36;
        auto item = [&](int i, const char* n, const char* v = "") { if (row == i) u.rect(x - 6, y - 4, w + 12, 17, C(1, 1, 1, 0.14f)); u.text(x, y, n, row == i ? W1 : W2); u.textf(x + w, y, row == i ? W1 : W2, 1, 2, "%s", v); y += 19; }; char t[48];
        if (screen == TITLE) { item(0, "CAREER"); item(1, "DEV LEVEL SELECT"); item(2, "SETTINGS"); item(3, "QUIT"); }
        else if (screen == DEV) { for (int i = 0; i < NLEVELS; i++) item(i, LEVELS[LEVEL_ORDER[i]]); item(NLEVELS, "BACK"); }
        else if (screen == CAREER) { int n = 0; for (int i = 0; i < NGOALS; i++) n += doneAll >> i & 1; snprintf(t, sizeof t, "%d/%d", n, NGOALS); item(0, "PARK", t); item(1, "KING'S MODE", king ? "< ON >" : "< OFF >"); u.text(x + 10, y, "All six in one run, 5 minutes.", W2); u.text(x + 10, y + 14, "Targets stay down between tries.", W2); u.text(x + 10, y + 28, kinged ? "CLEARED" : "NOT CLEARED", kinged ? ON : W1); y += 50; item(2, "BACK"); y += 8; goalList(u, x, y, king ? (kinged ? ~0u : 0) : doneAll, ON, W2); }
        else { u.textf(x, y, W2, 1, 0, run.king ? "KING'S MODE" : "PARK"); u.textf(x + w, y, W1, 1, 2, "%d", run.score); y += 22; goalList(u, x, y, run.king ? run.done : doneAll, ON, W2); y += NGOALS * 15 + 10; item(0, "RETRY"); item(1, "LEVEL SELECT"); item(2, "RESET LEVEL", sure ? "SURE?" : ""); }
        if (!pad.on) u.textf(SW - 12.0f, SH - 20.0f, W1, 1, 2, "CONNECT A CONTROLLER"); else u.textf(SW - 12.0f, SH - 20.0f, W2, 1, 2, screen == TITLE ? "%s select" : pad.sony ? "%s select   CIRCLE back" : "%s select   B back", pad.sony ? "CROSS" : "A");
    }
