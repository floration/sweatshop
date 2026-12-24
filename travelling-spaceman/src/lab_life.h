// lab_life.h - one time step of the test lab. Included inside LabSim, at the end of lab_sim.h.
// Everything decides by what the board looked like when the key was pressed, then all of it moves at the same moment:
//   - nothing moves twice in one step. What moved by itself or was pushed is not carried, blown or pulled as well
//   - what you step on this step waits for you. It carries you from the next step on
//   - a tile that is being left can be entered in the same step
//   - if two things are carried to the same tile, neither goes
//   - switches and light follow when everything has moved

    struct Want { int i, d, by; bool done; };   // by: 0 a belt, 1 the wind, 2 a magnet
    // something of it, or on it, has already moved in this step
    bool busyNow(int i) const { Set m, all; rigid(i, m); riders(m, all); for (int j = 0; j < s.nb; j++) if (all[j] && movedYet(j)) return true; return false; }
    static int wasAt(const LState& w, int c) { for (int i = 0; i < w.nb; i++) if (!w.b[i].gone) for (int k = 0; k < w.b[i].n; k++) if (w.b[i].c[k] == c) return i; return -1; }

    void carried() { // belts, wind and magnets
        std::vector<Want> w; bool taken[LB] = {}; auto want = [&](int i, int d, int by) { if (taken[i] || busyNow(i)) return; Set m; rigid(i, m); for (int j = 0; j < s.nb; j++) if (m[j]) taken[j] = true; w.push_back({ i, d, by, false }); };
        for (int i = 0; i < s.nb; i++) if (!s.b[i].gone && !taken[i] && !light(s.b[i].kind) && !s.b[i].stuck && !(i == 0 && tool(TL_STICKS))) { Set m; rigid(i, m); int f = -1; for (int j = 0; j < s.nb; j++) if (m[j] && !s.b[j].gone) for (int k = 0; k < s.b[j].n; k++) { const int q = lnb(s.b[j].c[k], opp(s.b[j].up)); if (q >= 0 && bodyAt(q) < 0 && s.t[q] == G_BELT) f = q; } if (f >= 0) want(i, s.a[f], 0); }
        for (int c = 0; c < LC; c++) if (s.t[c] == G_FAN) { int q = c; const int d = s.a[c]; for (int n = 0; n < 6; n++) { q = lnb(q, d); if (q < 0 || solid(q)) break; const int j = wasAt(was0, q); if (j < 0 || s.b[j].kind == B_GHOST) continue; if (heavy(s.b[j].kind)) { say(s.b[j].kind, "@ is too heavy for the wind and shelters what is behind it.", 1); break; } want(j, d, 1); break; } }
        for (int i = 0; i < s.nb; i++) if (s.b[i].kind == B_MAGNET && !s.b[i].gone) for (int d = 0; d < 6; d++) { int q = s.b[i].c[0]; for (int n = 1; n <= 3; n++) { q = lnb(q, d); if (q < 0 || solid(q)) break; const int j = bodyAt(q); if (j < 0) continue; if (s.b[j].kind == B_IRON && n > 1) want(j, opp(d), 2); break; } }
        // two for one tile: neither
        auto goal = [&](const Want& a, std::vector<int>& o) { Set m; rigid(a.i, m); for (int j = 0; j < s.nb; j++) if (m[j]) for (int k = 0; k < s.b[j].n; k++) o.push_back(lnb(s.b[j].c[k], a.d)); }; for (size_t a = 0; a < w.size(); a++) for (size_t b = 0; b < a; b++) { std::vector<int> x, y; goal(w[a], x); goal(w[b], y); bool both = false; for (int p : x) for (int q : y) both |= p >= 0 && p == q; if (both) { w[a].done = w[b].done = true; say(s.b[w[a].i].kind, "@ and $ would both get to the same tile, so neither moves.", 0, BN[s.b[w[b].i].kind]); } }
        // whoever has room goes, and makes room for the one behind it
        for (bool more = true; more;) { more = false; for (Want& a : w) if (!a.done && !s.dead) { if (busyNow(a.i)) { a.done = true; continue; } from(0); if (!travel(a.i, a.d)) continue; a.done = more = true; const int k = s.b[a.i].kind; if (a.by == 0) say(k, "The belt carries @ one tile each step.", 0); else if (a.by == 1) say(k, "The wind blows @ one tile each step."); else say(B_MAGNET, "@ pulls iron towards it from up to three tiles away.", 1); } }
    }
    void rafts() {
        std::vector<int> w; for (int c = 0; c < LC; c++) if (s.t[c] == G_RAFT && was0.t[c] == G_RAFT && s.a[c] < 6) w.push_back(c); auto on = [&](int f) { for (int i = 0; i < s.nb; i++) if (!s.b[i].gone && s.b[i].n == 1 && lnb(s.b[i].c[0], opp(s.b[i].up)) == f) return i; return -1; };
        std::vector<int> to; for (int f : w) to.push_back(lnb(f, s.a[f])); for (bool more = true; more;) { more = false; for (size_t n = 0; n < w.size(); n++) { const int f = w[n], q = to[n], d = f < 0 ? 0 : s.a[f]; if (f < 0 || q < 0 || s.t[q] != G_RIVER) continue; bool same = false; for (size_t k = 0; k < w.size(); k++) same |= k != n && to[k] == q && w[k] != f; const int i = on(f); if (same || (i >= 0 && busyNow(i))) { w[n] = -1; continue; }
            from(0); if (i >= 0) { const int c = lnb(s.b[i].c[0], d); if (c < 0 || solid(c) || bodyAt(c) >= 0) continue; Set m = {}; m[i] = true; Hit h = { -1, -1, false }; if (!carry(m, [&](int x) { return lnb(x, d); }, &h)) continue; say(s.b[i].kind, "@ {ride|rides} along on it.", 0); }
            const u8 k = s.ex[f], nf = s.a[q]; s.t[q] = G_RAFT; s.ex[q] = k; s.a[q] = nf; s.t[f] = G_RIVER; s.a[f] = (u8)d; w[n] = -1; more = true; say(k, "The current carries it one tile each step.", 0); snap(0.15f, L_RAFT); } }
    }
    void life() {
        const int late = s.hist[0]; for (int i = 1; i < s.nb && !s.dead; i++) if (s.b[i].kind == B_CLONE && !s.b[i].gone && late < 6 && !movedYet(i)) { from(0); if (go(i, late)) say(B_CLONE, "The clone does what you did three steps ago."); }
        if (!s.dead) carried(); if (!s.dead) rafts();
        for (int i = 1; i < s.nb && !s.dead; i++) if (s.b[i].kind == B_GHOST && !s.b[i].gone) { from(0); LBody& b = s.b[i]; const vec3 r = lpos(s.b[0].c[0]) - lpos(b.c[0]); int best[3] = { 0, 1, 2 }; const float v[3] = { fabsf(r.x), fabsf(r.y), fabsf(r.z) }; std::sort(best, best + 3, [&](int x, int y) { return v[x] != v[y] ? v[x] > v[y] : x < y; }); const float w[3] = { r.x, r.y, r.z };
            for (int n = 0; n < 3; n++) { const int ax = best[n]; if (v[ax] < 0.5f) continue; const int d = ax * 2 + (w[ax] < 0), q = lnb(b.c[0], d); if (q < 0 || solid(q)) continue; const int j = bodyAt(q); if (j == 0) { b.c[0] = (u16)q; snap(0.15f); lose(0); say(B_GHOST, "The ghost has caught you."); snap(0.2f, L_CHANGE); break; } if (j >= 0) { say(s.b[j].kind, "The ghost can't get past @.", 0); continue; } b.c[0] = (u16)q; if ((d >> 1) != 1) b.ox = (u8)crossDir(YP, d); say(B_GHOST, "The ghost takes a step towards you every time you do something. It touches no ground."); snap(0.15f); break; } }
        from(0); if (R->rot && !s.dead && s.steps > 2) { while (s.ni < s.nt && s.inf[s.trail[s.ni]]) s.ni++; if (s.ni < s.nt) { const int f = s.trail[s.ni], t = s.t[f], j = bodyAt(lnb(f, YP)); if (!t) say(0, "The ground is gone, so the infection can't get any further.", 1); else if (t == G_METAL || t == G_ICE || t == G_THIN || t == G_GLASS || t == G_COALS || t == G_RUBBER || t == G_LODE || t >= G_RAFT) { char x[80]; snprintf(x, sizeof x, "The infection can't grow on %s.", t < G_RAFT ? GN[t] : "machines"); say(0, x, 1); } else if (j > 0) say(s.b[j].kind, "Whatever stands on a tile keeps it clean. @ stops the infection."); else { s.inf[f] = 1; s.ni++; say(0, "The infection follows your trail, one tile each step. An infected tile is deadly."); snap(0.1f, L_CHANGE); } } }
    }
    void start() { was0 = s; acting = false; now = last = pace = 0; for (float& e : ends) e = 0; }
    void begin(const Room& r) { R = &r; s = r.s0; if (s.nb) { const int f = lnb(s.b[0].c[0], opp(s.b[0].up)); if (f >= 0 && s.t[f]) s.trail[s.nt++] = (u16)f; } start(); std::vector<std::string>* l = log; log = 0; power(); log = l; special = false; }
    // One key. in: 0 to 5 a direction, 6 wait, 7 use the tool. False: nothing happened and no time went by
    bool step(int in) {
        if (s.dead) return false; const LState was = s; start(); settle(0); start(); const size_t r0 = rec ? rec->size() : 0; bool ok = in == 6, early = false; if (in < 6) ok = go(0, in) != 0; else if (in == 7) ok = use() != 0;
        if (!ok) { // whatever is in the way may be about to leave that tile by itself. Then you can follow it
            const u8 ox = s.b[0].ox; s = was; if (rec) rec->erase(rec->begin() + r0, rec->end()); start(); const int q = lnb(s.b[0].c[0], in < 6 ? in : 0), j = in < 6 && q >= 0 && in != s.b[0].up ? bodyAt(q) : -1;
            if (j > 0 && !s.b[0].stuck) { const bool sp = special; const size_t l0 = log ? log->size() : 0; acting = true; s.steps++; life(); acting = false; if (!s.dead && bodyAt(q) < 0) { from(0); early = ok = go(0, in) != 0; } if (!ok) { special = sp; if (log) log->resize(l0); } }
            if (!ok) { s = was; s.b[0].ox = ox; if (rec) rec->erase(rec->begin() + r0, rec->end()); return false; }
        }
        if (in == 6 && !tool(TL_STICKS) && !s.b[0].gone && surf(lnb(s.b[0].c[0], opp(s.b[0].up)), s.b[0].up) == G_COALS) { lose(0); say(0, "You waited on the coals.", 1); }
        if (!early) { s.steps++; if (!s.dead) life(); } from(last); now = last;
        if (!s.dead) { s.hist[0] = s.hist[1]; s.hist[1] = s.hist[2]; s.hist[2] = (u8)in; power(); for (int n = 0; n < 3; n++) for (int i = 0; i < s.nb; i++) if (s.b[i].kind == B_TIED && !s.b[i].gone && !s.b[i].grp && rest(i).act == N_NONE) { const int q = lnb(s.b[i].c[0], YM); if (q < 0 || (!solid(q) && bodyAt(q) < 0)) { say(B_TIED, "@ always falls the same way.", 1); travel(i, YM); } } }
        if (R->rot && !s.b[0].gone) { const int f = lnb(s.b[0].c[0], opp(s.b[0].up)); if (f >= 0 && s.inf[f] && s.t[f]) { lose(0); say(0, "The infection has you."); } } if (s.b[0].gone) s.dead = 1; settle(0.15f); return true;
    }
