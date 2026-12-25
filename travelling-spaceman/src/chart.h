// chart.h - two pictures for planning, made by "--shots" with the word "path": which level uses what, worked out from the levels themselves,
// and the whole trip as PLAN.md has it. Not part of the game. All sizes are in pixels.
#pragma once
#include "ui.h"
#include "features.h"
#include <memory>

enum { M_WALK, M_PUSH, M_ROLL, M_RIDE, M_FENCE, M_PARCEL, M_LONG, M_PADS, M_GATE, M_METAL, M_JUMP, M_LASER, M_MIRR, M_BRIDGE, M_DOOR, M_GRAV, M_SPLIT, M_COLS };
static const char* CHART_COL[M_COLS][2] = { { "Round", "an edge" }, { "Push", "a crate" }, { "Cargo", "over edge" }, { "Crate", "on crate" }, { "Fence", "" }, { "Parcel", "" }, { "Long", "crate" }, { "Plate", "" }, { "Gate", "" }, { "Metal,", "drifting" }, { "Jump", "" }, { "Laser", "and eye" }, { "Mirror", "crate" }, { "Light", "bridge" }, { "Light", "door" }, { "Gravity", "panel" }, { "Splitter", "" } };
static const char* CHART_AREA[NREG] = { "You go round the edge, then your crates do", "Bare metal lets go: drifting and jumping", "Light switches bridges on, mirrors aim it", "Weight on a plate does what light did", "Gravity you can switch on and off", "Split beams, then everything at once", "Only rock and crates. Any order, 5 deliveries open the road",
    "Fences: a line nothing gets past", "Parcels: they want it on the mat, not you", "Long crates: over an edge in one piece, or sticking out", "Plates and gates: leave something behind", "All of it, and crates on crates. Opens after one certain door in each of the three streets before" };

struct Chart {
    Ui u; int W = 0, H = 0; std::vector<UiV> out; int moves[ND] = {}; u8 use[ND][M_COLS] = {};   // 1: it is there, 2: the level can't be done without it
    static u32 area(int r) { static const float C[NREG][3] = { { 0.86f, 0.50f, 0.34f }, { 0.45f, 0.62f, 0.88f }, { 0.93f, 0.36f, 0.44f }, { 0.28f, 0.74f, 0.74f }, { 0.68f, 0.50f, 0.90f }, { 0.96f, 0.72f, 0.30f }, { 0.50f, 0.78f, 0.38f }, { 0.42f, 0.70f, 0.44f }, { 0.94f, 0.58f, 0.66f }, { 0.80f, 0.68f, 0.50f }, { 0.76f, 0.56f, 0.80f }, { 0.92f, 0.46f, 0.32f } }; return rgba(C[r][0], C[r][1], C[r][2]); }
    void dot(float x, float y, float r, u32 c) { u.box(x - r, y - r, r * 2, r * 2, r, c); }
    void page(int w, int h) { out.clear(); u.o = &out; u.k = 1; u.W = (float)w; W = w; H = h; u.box(-4, -4, w + 8.0f, h + 8.0f, 0, C_INK); }

    // ---- what each level uses
    void look(const Island& L, int e, Search& S) {
        const int k = S.run(L, L.s0, 0, 4000000); if (k < 0) { LOG("chart: door %d has no solution", e); return; } const std::vector<u8> way = S.path(k); moves[e] = (int)way.size(); u8* m = use[e];
        Sim q; q.L = &L; q.s = L.s0; q.power(); for (u8 d : way) { Trace a, b; if (d == q.s.u) m[M_JUMP] = 1; q.step(d, &a, &b); for (const Pose& p : a.p) if (p.how == H_WRAP) m[M_WALK] = 1; if (b.item >= 0) { if (!q.s.it[b.item].l && q.s.it[b.item].k != I_PARCEL) m[M_PUSH] = 1; for (const Pose& p : b.p) if (p.how == H_WRAP) m[M_ROLL] = 1; if (!b.ride.empty() || q.piled(b.item)) m[M_RIDE] = 1; } }
        for (int c = 0; c < L.cells(); c++) { const u8 t = L.t[c]; if (t == T_METAL) m[M_METAL] = 1; if (t == T_EMIT) m[M_LASER] = 1; if (t == T_BRIDGE) m[M_BRIDGE] = 1; if (t == T_DOOR) m[M_DOOR] = 1; if (t == T_GRAV || t == T_ANTI) m[M_GRAV] = 1; } if (!L.pads.empty()) m[M_PADS] = 1; for (int i = 0; i < L.s0.n; i++) { if (L.s0.it[i].k == I_MIRROR) m[M_MIRR] = 1; if (L.s0.it[i].k == I_SPLIT) m[M_SPLIT] = 1; if (L.s0.it[i].l) m[M_LONG] = 1; if (L.s0.it[i].k == I_PARCEL) m[M_PARCEL] = 2; } for (int c = 0; c < L.cells(); c++) for (int a = 0; a < 3; a++) if (const int v = L.fence(c, a)) m[v >= F_GATE ? M_GATE : M_FENCE] = 1;
        if (m[M_FENCE]) { const int z = S.run(L, L.s0, OFF_FENCE, 1500000); if (z >= 0 && (int)S.path(z).size() < moves[e]) m[M_FENCE] = 2; }   // a fence is in the way: the level would be shorter without it
        // take one thing away at a time. No solution any more, with every position looked at: the level needs it
        auto need = [&](int col, const Island& I, int off) { if (S.run(I, I.s0, off, 1500000) < 0) { if (S.full) LOG("chart: door %d, %s: too many positions", e, CHART_COL[col][0]); else m[col] = 2; } };
        const int F[][2] = { { M_WALK, OFF_PWRAP }, { M_PUSH, m[M_PARCEL] || m[M_LONG] ? OFF_CRATE : OFF_PUSH }, { M_LONG, OFF_LONG }, { M_GATE, OFF_POWER }, { M_ROLL, OFF_IWRAP }, { M_RIDE, OFF_RIDE }, { M_METAL, OFF_GLIDE }, { M_JUMP, OFF_JUMP }, { M_MIRR, OFF_MIRROR }, { M_SPLIT, OFF_SPLIT } }; for (auto& f : F) if (m[f[0]]) need(f[0], L, f[1]); if (m[M_RIDE] == 1) need(M_RIDE, L, OFF_STACK);
        std::unique_ptr<Island> o(new Island); auto swap = [&](int from, int to) { for (int c = 0; c < o->cells(); c++) if (o->t[c] == from) o->t[c] = (u8)to; };
        if (m[M_LASER]) { *o = L; o->emit.clear(); need(M_LASER, *o, 0); } if (m[M_PADS]) { *o = L; for (Spot& p : o->pads) p.c = 0xfffe; need(M_PADS, *o, 0); } if (m[M_BRIDGE]) { *o = L; swap(T_BRIDGE, T_EMPTY); need(M_BRIDGE, *o, 0); }
        if (m[M_DOOR]) { *o = L; swap(T_DOOR, T_HOUSE); need(M_DOOR, *o, 0); } if (m[M_GRAV]) { *o = L; swap(T_GRAV, T_METAL); swap(T_ANTI, T_ROCK); need(M_GRAV, *o, 0); }
    }
    void study(const World& w) { Search S; std::unique_ptr<Island> o(new Island); for (int k = 0; k < NPD; k++) { focusDoor(w.isl[0], w.isl[0].s0, k, CASES[k], *o); look(*o, NISL + k, S); } use[NISL + D_TOP][M_RIDE] = 1; /* moving the stack is one of its two ways, and the search happens to find the other */ for (int i = NTUT; i < NISL; i++) look(w.isl[i], i, S);
        for (int e = 1; e < ND; e++) { std::string t; for (int c = 0; c < M_COLS; c++) t += use[e][c] == 2 ? '#' : use[e][c] ? 'o' : '.'; LOG("chart: %-20s %s %d", STOPS[e].place, t.c_str(), moves[e]); } }

    // ---- the levels there are: one row each, the way from door to door on the left, what it uses on the right
    void levels() {
        const float X0 = 60, LS = 30, NX = 330, MX = 700, CX = 790, CS = 98, RH = 42, TOP = 330; page((int)(CX + CS * M_COLS + 10), (int)(TOP + (ND - 1) * RH + NREG * 76 + 100)); const float w = (float)W; std::vector<int> row; float y[ND] = {}; int lane[NISL] = {}, last[NISL] = {};
        u.text(X0, 48, 44, "Every level there is, and what it uses", C_CREAM); u.text(X0, 122, 19, "Top to bottom is the order you meet them. A line goes from each door to the ones its red carpets lead to.", fade(C_CREAM, 0.75f));
        { float x = X0 + 12; const float Y = 184; auto key = [&](int k, const char* t) { if (k == 0) u.burst(x, Y, 22, 8, 0.42f, 0, C_GOLD); dot(x, Y, 11, k == 0 ? C_ORANGE : C_CREAM); if (k == 2) dot(x, Y, 7.5f, C_INK); x += 28; x += u.text(x, Y - 9, 18, t, C_CREAM) + 54; }; key(1, "can't be done without it (a fence: would be shorter without it)"); key(2, "in there, but there is a way without"); key(0, "first time you meet it"); }
        for (int c = 0; c < M_COLS; c++) { const float x = CX + c * CS + CS / 2; if (c & 1) u.box(x - CS / 2, 226, CS, H - 250.0f, 0, rgba(1, 1, 1, 0.045f)); u.text(x, 250, 14, CHART_COL[c][0], C_CREAM, 1); u.text(x, 277, 14, CHART_COL[c][1], C_CREAM, 1); } u.text(MX + 34, 250, 14, "Moves,", C_CREAM, 1); u.text(MX + 34, 277, 14, "at best", C_CREAM, 1);
        // last: where in the order the last door comes that a door leads to
        for (int n = NTUT + 1; n < NISL; n++) last[parentOf(inOrder(n))] = n; for (int n = NTUT + 1; n < NISL; n++) { const int i = inOrder(n), p = parentOf(i); if (last[p] == n) { lane[i] = lane[p]; continue; } for (int l = 0;; l++) { bool busy = false; for (int m = NTUT; m < n; m++) busy |= lane[inOrder(m)] == l && last[inOrder(m)] >= n; if (!busy) { lane[i] = l; break; } } }
        for (int k = 0; k < NPD; k++) row.push_back(NISL + k); for (int n = NTUT; n < NISL; n++) row.push_back(inOrder(n)); float Y = TOP; int was = -1; bool met[M_COLS] = {};
        for (int e : row) { const int r = e >= NISL ? 6 : regionOf(e); if (r != was) { Y += was < 0 ? 0 : 20; u.box(24, Y, w - 48, 40, 8, fade(area(r), 0.30f)); u.box(24, Y, 8, 40, 0, area(r)); const char* nm = r == 6 ? "Doorstep" : REGION[r]; const float tw = u.text(NX, Y + 10, 20, nm, C_WHITE); u.text(NX + tw + 34, Y + 12, 16, CHART_AREA[r], fade(C_CREAM, 0.85f)); Y += 56; was = r; } y[e] = Y + RH / 2 - 4; Y += RH; }
        auto lx = [&](int l) { return X0 + 12 + l * LS; }; const u32 G = area(6); u.line(lx(0), y[NISL], lx(0), y[NTUT], 5, G); for (int k = 0; k < NPD; k++) u.line(lx(0), y[NISL + k], lx(2), y[NISL + k], 4, G);
        for (int j = NTUT; j < NISL; j++) if (last[j]) { u.line(lx(lane[j]), y[j], lx(lane[j]), y[inOrder(last[j])], 5, area(regionOf(j))); for (int i = NTUT + 1; i < NISL; i++) if (parentOf(i) == j && lane[i] != lane[j]) u.line(lx(lane[j]), y[i], lx(lane[i]), y[i], 5, area(regionOf(j))); }
        int most = 0; for (int i = NTUT; i < NISL; i++) most = tmax(most, lane[i]); LOG("chart: %d lanes", most + 1); if (lx(most) > NX - 20) LOG("chart: the lanes run into the names");
        for (int e : row) { const float x = e >= NISL ? lx(2) : lx(lane[e]), yy = y[e]; const u32 c = area(e >= NISL ? 6 : regionOf(e)); dot(x, yy, 12, C_INK); dot(x, yy, 9.5f, c); if (e == LAST) u.burst(x, yy, 26, 8, 0.4f, 0, C_GOLD); u.text(NX, yy - 9, 18, STOPS[e].place, C_CREAM);            if (e == LAST) { char t[40]; snprintf(t, sizeof t, "opens after %d deliveries", LAST_NEEDS); u.text(NX, yy + 20, 13, t, C_GOLD); } char b[16]; snprintf(b, sizeof b, "%d", moves[e]); u.text(MX + 46, yy - 8, 16, b, fade(C_CREAM, 0.7f), 2); for (int m = 0; m < M_COLS; m++) if (use[e][m]) { const float cx = CX + m * CS + CS / 2; if (!met[m]) u.burst(cx, yy, 27, 8, 0.42f, 0, C_GOLD); dot(cx, yy, 11, met[m] ? C_CREAM : C_ORANGE); if (use[e][m] == 1) dot(cx, yy, 7, C_INK); met[m] = true; } }
        if (Y > H - 20) LOG("chart: the levels don't fit"); LOG("chart: levels %d x %d, %d letters", W, H, (int)out.size() / 6);
    }

    // ---- the whole trip as planned in features.h: one row for each place, from left to right in the order things turn up there. part 0: up to the first planets
    static u32 from(int f) { static const float C[F_N][3] = { { 0.98f, 0.76f, 0.30f }, { 0.40f, 0.76f, 0.42f }, { 0.74f, 0.88f, 0.98f }, { 0.95f, 0.50f, 0.42f }, { 0.93f, 0.52f, 0.78f }, { 0.68f, 0.56f, 0.95f }, { 0.38f, 0.66f, 0.96f }, { 0.36f, 0.80f, 0.76f } }; return rgba(C[f][0], C[f][1], C[f][2]); }
    static u32 stage(int s) { static const int A[7] = { 6, 0, 2, 1, 4, 5, 3 }; return area(A[s]); }
    static int count(int f) { int n = 0; for (const Row& r : ROWS) for (const Feat& x : r.f) n += x.name && (f < 0 || x.from == f); return n; }
    void plan(int part) {
        const float X0 = 40, HW = 330, CW = 298, CH = 128, RH = 144, TOP = 290; auto mine = [&](const Row& r) { return (r.stage > 2) == (part == 1); }; int rows = 0, bands = 0, was = -1; for (const Row& r : ROWS) if (mine(r)) { rows++; if (r.stage != was) bands++; was = r.stage; } page((int)(X0 * 2 + HW + CW * 8 - 12), (int)(TOP + rows * RH + bands * 62 + 20)); char b[120];
        snprintf(b, sizeof b, part ? "The whole trip, part 2" : "The whole trip: %d things in %d places", count(-1), NROWS - 3);   /* Home Street has three rows, and the last row isn't a place */ u.text(X0, 44, 44, b, C_CREAM); u.text(X0, 118, 19, part ? "Second planets to the very end. Nothing here is built yet." : "Left to right is the order you meet them in. Light cards are in the game now, dark ones are planned, gold frames are upgrades you keep.", fade(C_CREAM, 0.75f));
        { u.text(X0, 172, 18, "Where it comes from:", C_CREAM); float x = X0 + u.f->width("Where it comes from:", 18) + 40; for (int f = 0; f < F_N; f++) { dot(x, 181, 10, from(f)); x += 20; x += u.text(x, 172, 18, FROM[f], from(f)) + 44; } if (x > W) LOG("chart: the key is too wide"); }
        float Y = TOP - 50; was = -1; for (const Row& r : ROWS) if (mine(r)) {
            const u32 c = stage(r.stage); if (r.stage != was) { Y += was < 0 ? 0 : 14; u.box(X0 - 16, Y, W - X0 * 2 + 32, 38, 8, fade(c, 0.32f)); u.box(X0 - 16, Y, 8, 38, 0, c); u.text(X0 + 8, Y + 10, 18, STAGES[r.stage], C_WHITE); Y += 48; was = r.stage; }
            u.text(X0 + 8, Y + 14, 22, r.name, c); const int n = u.wrap(X0 + 8, Y + 48, 14, HW - 40, r.rule, C_CREAM); if (r.doors) { snprintf(b, sizeof b, r.doors == 1 ? "1 door" : r.built ? "%d doors" : "about %d doors", r.doors); u.text(X0 + 8, Y + 54 + n * 26.6f, 13, b, fade(C_CREAM, 0.6f)); }
            for (int i = 0; i < 8; i++) { const Feat& f = r.f[i]; if (!f.name) break; const float x = X0 + HW + i * CW, w = CW - 14; const bool built = i < r.built, up = r.gives && (i == 7 || !r.f[i + 1].name); if (i) u.arrow(x - 7, Y + CH / 2, 1, 0, 9, fade(C_CREAM, 0.6f));
                if (up) { u.box(x, Y, w, CH, 10, C_GOLD); u.box(x + 4, Y + 4, w - 8, CH - 8, 8, rgba(0.17f, 0.15f, 0.29f)); } else u.box(x, Y, w, CH, 10, built ? C_CREAM : rgba(0.17f, 0.15f, 0.29f)); const u32 ink = built ? C_INK : C_CREAM; const float s = tmin(17.0f, 17 * (w - 30) / u.f->width(f.name, 17)); u.text(x + 16, Y + 16, s, f.name, up ? C_GOLD : ink); if (s < 14) LOG("chart: %s is a long name", f.name);
                if (u.wrap(x + 16, Y + 44, 14, w - 28, f.what, fade(ink, 0.85f)) > 2) LOG("chart: %s needs more than two lines", f.name); dot(x + 22, Y + 110, 6, built ? C_INK : from(f.from)); if (built) dot(x + 22, Y + 110, 5, from(f.from)); u.text(x + 34, Y + 105, 10.5f, FROM[f.from], built ? fade(C_INK, 0.7f) : from(f.from)); }
            Y += RH; }
        if (Y > H) LOG("chart: the plan doesn't fit"); if (out.size() > Renderer::MAX_UI) LOG("chart: too many letters"); LOG("chart: plan %d, %d x %d", part, W, H); if (!part) for (int f = 0; f < F_N; f++) LOG("chart: %d from %s", count(f), FROM[f]);
    }
    static void list(const char* path) {
        FILE* f = fopen(path, "w"); if (!f) return; fprintf(f, "# Everything the game is planned to have\n\nWritten by the game from src/features.h, change it there. In the order things turn up; the name behind each one says where the idea\ncomes from. Everything that isn't marked as built is a proposal, ideas of usbTypeF included: which place they went to is open.\n"); int was = -1;
        for (const Row& r : ROWS) { if (r.stage != was) fprintf(f, "\n## %s\n", STAGES[r.stage]); was = r.stage; fprintf(f, "\n### %s\n\n%s.\n\n", r.name, r.rule); for (int i = 0; i < 8 && r.f[i].name; i++) fprintf(f, "- **%s**%s - %s. (%s%s)\n", r.f[i].name, r.gives && (i == 7 || !r.f[i + 1].name) ? ", upgrade" : "", r.f[i].what, FROM[r.f[i].from], i < r.built ? ", built" : ""); }
        fprintf(f, "\n## Where it comes from\n\n"); for (int k = 0; k < F_N; k++) fprintf(f, "- %s: %d\n", FROM[k], count(k)); fclose(f);
    }
};
