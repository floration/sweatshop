    // windows.inc - part of struct Game: the windows of the courtyard (hof.h), whole or broken, and the rain in the underpass.
    u64 glass = 0; bool newGlass = true; Mesh glassMesh; struct Splinter { vec3 p, v, a, b; float t, spin; bool down; }; std::vector<Splinter> splinters;      // a bit for every window that is broken
    static u64 allGlass() { return (1ull << Hof::count()) - 1; } static int bits(u64 m) { int n = 0; for (; m; m &= m - 1) n++; return n; }
    void setGlass(u64 m) { glass = m; newGlass = true; splinters.clear(); if (level != LV_HOF) return; for (int k = 0; k < Hof::count(); k++) W.shapes[Hof::firstPane() + k].solid = !(glass >> k & 1); }
    static constexpr float BREAKS = 2.2f;      // m/s straight at the glass
    void smash(const Impact& h) {      // a ball against a window. It goes through and loses a good part of its speed on the way
        const bool frame = h.surf == SF_CONCRETE; if (level != LV_HOF || (!frame && h.surf != SF_GLASS) || h.speed < (frame ? 5.0f : BREAKS)) return; const int k = Hof::paneAt(F(h.p), frame ? 0.15f : 0.03f); if (k < 0 || glass >> k & 1) return; const vec3 n = Hof::outOf(k); Ball& b = W.balls[h.ball];      // hard against the edge it breaks too, but the ball stays out here
        if (!frame) { const float out = dot(F(b.v), n), in = tmax(1.2f, (float)h.speed * 0.55f); b.v += D(n * -(out + in)); b.asleep = false; }
        glass |= 1ull << k; newGlass = true; W.shapes[Hof::firstPane() + k].solid = false; const Hof::Win& w = Hof::windows()[k]; const Fr& f = Hof::wing(w.wing).f; const float d = len(F(h.p) - pos); if (A) A->play(S_GLASS, 1.0f / (1 + 0.04f * d), him.rn(0.92f, 1.10f), d > 1 ? clampf(dot(F(h.p) - pos, right()) / d, -1, 1) * 0.6f : 0);
        if (splinters.size() < 400) for (int i = 0; i < 46; i++) { Splinter s; const float a = him.rn(-0.5f, 0.5f), c = him.rn(0, 1), z = him.rn(0.05f, 0.16f); s.p = f.at(w.x + a * w.w, w.y + c * w.h, -Hof::REV + 0.12f); s.v = f.x * him.rn(-1, 1) + f.y * him.rn(-0.5f, 1.4f) + f.z * him.rn(0.3f, 2.4f); s.a = norm(V(him.rn(-1, 1), him.rn(-1, 1), him.rn(-1, 1))) * z; s.b = norm(cross(s.a, V(him.rn(-1, 1), him.rn(-1, 1), him.rn(-1, 1)))) * (z * him.rn(0.3f, 0.9f)); s.t = 0; s.spin = him.rn(-9, 9); s.down = false; splinters.push_back(s); }
        if (!run.on || ct != 2) return; if (!run.king) book().glass = glass; char t[32]; snprintf(t, sizeof t, "WINDOW %d/%d", bits(glass), Hof::count()); score(100, t); if (glass == allGlass()) finish(G_WINDOWS); else save();
    }
    void splinterTick(float dt) {
        for (size_t i = 0; i < splinters.size();) { Splinter& s = splinters[i]; s.t += dt; if (!s.down) { s.v.y -= 9.81f * dt; s.p += s.v * dt; const vec3 ax = norm(s.v), t = cross(ax, s.a), u = cross(ax, s.b); s.a += t * (s.spin * dt); s.b += u * (s.spin * dt); if (s.p.y < 0.012f) { s.p.y = 0.012f; s.down = true; const float l = len(s.a), m = len(s.b); s.a.y = s.b.y = 0; s.a = norm(s.a + V(0.001f, 0, 0)) * l; s.b = norm(V(-s.a.z, 0, s.a.x)) * m; } } if (s.t > 7) { s = splinters.back(); splinters.pop_back(); } else i++; }
    }
    void drawGlass(FrameDesc& f) {
        if (level != LV_HOF) return; if (newGlass) { glassMesh.clear(); for (int k = 0; k < Hof::count(); k++) Hof::glazing(glassMesh, k, (glass >> k & 1) != 0); newGlass = false; } f.dyn.insert(f.dyn.end(), glassMesh.begin(), glassMesh.end());
        for (const Splinter& s : splinters) { const vec3 n = norm(cross(s.a, s.b)), c = V(0.50f, 0.58f, 0.60f); const float k = clampf((7 - s.t) * 2, 0, 1); for (const vec3& q : { s.p + s.a * k, s.p + s.b * k, s.p - (s.a + s.b * 0.4f) * (0.6f * k) }) f.dyn.push_back(vtx(q, V(0, 0, 0), c, M_GLASS, n.y < 0 ? -n : n)); }
    }
    // drops that hang in a box around the eye and wrap from one side of it to the other, so they fall where they are however you move
    static bool dry(float x) { x = fabsf(x); return x > Under::D0 - 0.15f && x < Under::D1 + 0.15f; }
    void drawRain(FrameDesc& f) {
        if (level != LV_UNDER) return; const float B = 26, H = 11, fall = 8.6f; const vec3 lean = V(0.05f, -1, 0.03f); auto wrap = [](float h, float c, float size) { const float o = c - size / 2, q = h * size - o; return o + (q - floorf(q / size) * size); };
        for (int i = 0; i < 2600; i++) { const float x = wrap(hashf(i, 1, 50), f.cam.x, B), z = wrap(hashf(i, 2, 50), f.cam.z, B), s = 0.85f + 0.3f * hashf(i, 3, 50), y = wrap(hashf(i, 4, 50) - fmodf(now * fall * s / H, 1.0f), f.cam.y + 2.0f, H); if (y < 0.05f || dry(x)) continue; const vec3 p = V(x, y, z), d = p - f.cam; const float l = len(d); if (l < 0.6f || dot(d, f.f) < 0) continue; const vec3 a = p, b = p - lean * (0.34f * s), e = norm(cross(lean, d)) * tmax(0.0022f, l * 0.0011f); const float k = 0.70f * smooth(0.6f, 1.6f, l) * (1 - smooth(9, 13, l)); const vec3 c = V(k, 0, 0); const Vtx q[4] = { vtx(a - e, V(-1, 0, 0), c, 100, V(0, 1, 0)), vtx(a + e, V(1, 0, 0), c, 100, V(0, 1, 0)), vtx(b + e, V(1, 1, 0), c, 100, V(0, 1, 0)), vtx(b - e, V(-1, 1, 0), c, 100, V(0, 1, 0)) }; for (int j : { 0, 1, 2, 0, 2, 3 }) f.glow.push_back(q[j]); }
    }
    void hearRain() { if (A) A->rainK = level != LV_UNDER ? 0.0f : dry(pos.x) ? 0.55f : 1.0f; }
