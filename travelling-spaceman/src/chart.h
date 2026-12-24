// chart.h - two pictures for planning, made by "--shots" with the word "path": which level uses what, worked out from the levels themselves,
// and the whole trip as PLAN.md has it. Not part of the game. All sizes are in pixels.
#pragma once
#include "ui.h"
#include <memory>

enum { M_WALK, M_PUSH, M_ROLL, M_RIDE, M_METAL, M_JUMP, M_LASER, M_MIRR, M_BRIDGE, M_PADS, M_DOOR, M_GRAV, M_SPLIT, M_COLS };
static const char* CHART_COL[M_COLS][2] = { { "Round", "an edge" }, { "Push", "a case" }, { "Case over", "an edge" }, { "Case on", "a case" }, { "Metal,", "drifting" }, { "Jump", "" }, { "Laser", "and eye" }, { "Mirror", "case" }, { "Light", "bridge" }, { "Plate", "" }, { "Light", "door" }, { "Gravity", "panel" }, { "Splitter", "" } };
static const char* CHART_AREA[NREG] = { "You go round the edge, then your cases do", "Bare metal lets go: drifting and jumping", "Light switches bridges on, mirrors aim it", "Weight on a plate does what light did", "Gravity you can switch on and off", "Split beams, then everything at once", "Only rock and cases. Any order, 5 sales open the road" };

struct Chart {
    Ui u; int W = 0, H = 0; std::vector<UiV> out; int moves[ND] = {}; u8 use[ND][M_COLS] = {};   // 1: it is there, 2: the level can't be done without it
    static u32 area(int r) { static const float C[NREG][3] = { { 0.86f, 0.50f, 0.34f }, { 0.45f, 0.62f, 0.88f }, { 0.93f, 0.36f, 0.44f }, { 0.28f, 0.74f, 0.74f }, { 0.68f, 0.50f, 0.90f }, { 0.96f, 0.72f, 0.30f }, { 0.50f, 0.78f, 0.38f } }; return rgba(C[r][0], C[r][1], C[r][2]); }
    void dot(float x, float y, float r, u32 c) { u.box(x - r, y - r, r * 2, r * 2, r, c); }
    void page(int w, int h) { out.clear(); u.o = &out; u.k = 1; u.W = (float)w; W = w; H = h; u.box(-4, -4, w + 8.0f, h + 8.0f, 0, C_INK); }

    // ---- what each level uses
    void look(const Island& L, int e, Search& S) {
        const int k = S.run(L, L.s0, 0, 4000000); if (k < 0) { LOG("chart: door %d has no solution", e); return; } const std::vector<u8> way = S.path(k); moves[e] = (int)way.size(); u8* m = use[e];
        Sim q; q.L = &L; q.s = L.s0; q.power(); for (u8 d : way) { Trace a, b; if (d == q.s.u) m[M_JUMP] = 1; q.step(d, &a, &b); for (const Pose& p : a.p) if (p.how == H_WRAP) m[M_WALK] = 1; if (b.item >= 0) { m[M_PUSH] = 1; for (const Pose& p : b.p) if (p.how == H_WRAP) m[M_ROLL] = 1; if (!b.ride.empty()) m[M_RIDE] = 1; } }
        for (int c = 0; c < L.cells(); c++) { const u8 t = L.t[c]; if (t == T_METAL) m[M_METAL] = 1; if (t == T_EMIT) m[M_LASER] = 1; if (t == T_BRIDGE) m[M_BRIDGE] = 1; if (t == T_DOOR) m[M_DOOR] = 1; if (t == T_GRAV || t == T_ANTI) m[M_GRAV] = 1; } if (!L.pads.empty()) m[M_PADS] = 1; for (int i = 0; i < L.s0.n; i++) { if (L.s0.it[i].k == I_MIRROR) m[M_MIRR] = 1; if (L.s0.it[i].k == I_SPLIT) m[M_SPLIT] = 1; }
        // take one thing away at a time. No solution any more, with every position looked at: the level needs it
        auto need = [&](int col, const Island& I, int off) { if (S.run(I, I.s0, off, 1500000) < 0) { if (S.full) LOG("chart: door %d, %s: too many positions", e, CHART_COL[col][0]); else m[col] = 2; } };
        static const int F[][2] = { { M_WALK, OFF_PWRAP }, { M_PUSH, OFF_PUSH }, { M_ROLL, OFF_IWRAP }, { M_RIDE, OFF_RIDE }, { M_METAL, OFF_GLIDE }, { M_JUMP, OFF_JUMP }, { M_MIRR, OFF_MIRROR }, { M_SPLIT, OFF_SPLIT } }; for (auto& f : F) if (m[f[0]]) need(f[0], L, f[1]);
        std::unique_ptr<Island> o(new Island); auto swap = [&](int from, int to) { for (int c = 0; c < o->cells(); c++) if (o->t[c] == from) o->t[c] = (u8)to; };
        if (m[M_LASER]) { *o = L; o->emit.clear(); need(M_LASER, *o, 0); } if (m[M_PADS]) { *o = L; for (Spot& p : o->pads) p.c = 0xfffe; need(M_PADS, *o, 0); } if (m[M_BRIDGE]) { *o = L; swap(T_BRIDGE, T_EMPTY); need(M_BRIDGE, *o, 0); }
        if (m[M_DOOR]) { *o = L; swap(T_DOOR, T_HOUSE); need(M_DOOR, *o, 0); } if (m[M_GRAV]) { *o = L; swap(T_GRAV, T_METAL); swap(T_ANTI, T_ROCK); need(M_GRAV, *o, 0); }
    }
    void study(const World& w) { Search S; std::unique_ptr<Island> o(new Island); for (int k = 0; k < NPD; k++) { focusDoor(w.isl[0], w.isl[0].s0, k, CASES[k], *o); look(*o, NISL + k, S); } use[NISL + D_TOP][M_RIDE] = 1; /* moving the stack is one of its two ways, and the search happens to find the other */ for (int i = NTUT; i < NISL; i++) look(w.isl[i], i, S);
        for (int e = 1; e < ND; e++) { std::string t; for (int c = 0; c < M_COLS; c++) t += use[e][c] == 2 ? '#' : use[e][c] ? 'o' : '.'; LOG("chart: %-20s %s %d", STOPS[e].place, t.c_str(), moves[e]); } }

    // ---- the levels there are: one row each, the way from door to door on the left, what it uses on the right
    void levels() {
        const float X0 = 60, LS = 30, NX = 330, MX = 700, CX = 790, CS = 98, RH = 42, TOP = 330; page((int)(CX + CS * M_COLS + 10), (int)(TOP + 45 * RH + 7 * 76 + 40)); const float w = (float)W; std::vector<int> row; float y[ND] = {}; int lane[NISL] = {}, last[NISL] = {};
        u.text(X0, 48, 44, "Every level there is, and what it uses", C_CREAM); u.text(X0, 122, 19, "Top to bottom is the order you meet them. A line goes from each door to the ones its red carpets lead to.", fade(C_CREAM, 0.75f));
        { float x = X0 + 12; const float Y = 184; auto key = [&](int k, const char* t) { if (k == 0) u.burst(x, Y, 22, 8, 0.42f, 0, C_GOLD); dot(x, Y, 11, k == 0 ? C_ORANGE : C_CREAM); if (k == 2) dot(x, Y, 7.5f, C_INK); x += 28; x += u.text(x, Y - 9, 18, t, C_CREAM) + 54; }; key(1, "can't be done without it"); key(2, "in there, but there is a way without"); key(0, "first time you meet it"); }
        for (int c = 0; c < M_COLS; c++) { const float x = CX + c * CS + CS / 2; if (c & 1) u.box(x - CS / 2, 226, CS, H - 250.0f, 0, rgba(1, 1, 1, 0.045f)); u.text(x, 250, 14, CHART_COL[c][0], C_CREAM, 1); u.text(x, 277, 14, CHART_COL[c][1], C_CREAM, 1); } u.text(MX + 34, 250, 14, "Moves,", C_CREAM, 1); u.text(MX + 34, 277, 14, "at best", C_CREAM, 1);
        for (int i = NTUT + 1; i < NISL; i++) last[parentOf(i)] = i; for (int i = NTUT + 1; i < NISL; i++) { const int p = parentOf(i); if (last[p] == i) { lane[i] = lane[p]; continue; } for (int l = 0;; l++) { bool busy = false; for (int j = NTUT; j < i; j++) busy |= lane[j] == l && last[j] >= i; if (!busy) { lane[i] = l; break; } } }
        for (int k = 0; k < NPD; k++) row.push_back(NISL + k); for (int i = NTUT; i < NISL; i++) row.push_back(i); float Y = TOP; int was = -1; bool met[M_COLS] = {};
        for (int e : row) { const int r = e >= NISL ? 6 : regionOf(e); if (r != was) { Y += was < 0 ? 0 : 20; u.box(24, Y, w - 48, 40, 8, fade(area(r), 0.30f)); u.box(24, Y, 8, 40, 0, area(r)); const char* nm = r == 6 ? "Doorstep" : REGION[r]; const float tw = u.text(NX, Y + 10, 20, nm, C_WHITE); u.text(NX + tw + 34, Y + 12, 16, CHART_AREA[r], fade(C_CREAM, 0.85f)); Y += 56; was = r; } y[e] = Y + RH / 2 - 4; Y += RH; }
        auto lx = [&](int l) { return X0 + 12 + l * LS; }; const u32 G = area(6); u.line(lx(0), y[NISL], lx(0), y[NTUT], 5, G); for (int k = 0; k < NPD; k++) u.line(lx(0), y[NISL + k], lx(2), y[NISL + k], 4, G);
        for (int j = NTUT; j < NISL; j++) if (last[j]) { u.line(lx(lane[j]), y[j], lx(lane[j]), y[last[j]], 5, area(regionOf(j))); for (int i = j + 1; i < NISL; i++) if (parentOf(i) == j && lane[i] != lane[j]) u.line(lx(lane[j]), y[i], lx(lane[i]), y[i], 5, area(regionOf(j))); }
        int most = 0; for (int i = NTUT; i < NISL; i++) most = tmax(most, lane[i]); LOG("chart: %d lanes", most + 1); if (lx(most) > NX - 20) LOG("chart: the lanes run into the names");
        for (int e : row) { const float x = e >= NISL ? lx(2) : lx(lane[e]), yy = y[e]; const u32 c = area(e >= NISL ? 6 : regionOf(e)); dot(x, yy, 12, C_INK); dot(x, yy, 9.5f, c); if (e == LAST) u.burst(x, yy, 26, 8, 0.4f, 0, C_GOLD); u.text(NX, yy - 9, 18, STOPS[e].place, C_CREAM); if (e == LAST) u.text(NX, yy + 20, 13, "opens after 33 sales", C_GOLD);
            char b[16]; snprintf(b, sizeof b, "%d", moves[e]); u.text(MX + 46, yy - 8, 16, b, fade(C_CREAM, 0.7f), 2); for (int m = 0; m < M_COLS; m++) if (use[e][m]) { const float cx = CX + m * CS + CS / 2; if (!met[m]) u.burst(cx, yy, 27, 8, 0.42f, 0, C_GOLD); dot(cx, yy, 11, met[m] ? C_CREAM : C_ORANGE); if (use[e][m] == 1) dot(cx, yy, 7, C_INK); met[m] = true; } }
        if (Y > H - 20) LOG("chart: the levels don't fit"); LOG("chart: levels %d x %d, %d letters", W, H, (int)out.size() / 6);
    }

    // ---- the whole trip as planned. *: only my suggestion, for pieces the plan had no place for yet
    struct Zone { int col; const char* name, * rule, * puzzle, * ground, * extra, * gives, * opens; };
    void plan() {
        static const Zone Z[] = {
            { 0, "Doorstep", "Rock and cases on one round planet", "Ditches, steps, stacks", "Rock", "", "", "Home Street, after 5 sales" },
            { 1, "Home Street", "Everything that holds everywhere, one piece at a time", "Laser, mirror, plate, splitter", "Rock, metal, gravity panels", "Railings and long cases (not built)", "Step stool (not built)", "Raised doors right here" },
            { 2, "The Hollow", "You are inside: a wall turns into your floor", "Pipes", "Rock", "Moss: you slide, cases don't", "Ladder", "High houses on Home Street" },
            { 2, "Dustfall", "A tile crumbles once you leave it", "Dice", "Dust", "Spikes", "Long jump", "Rocks that never had a carpet" },
            { 2, "The Comet", "On ice everything slides until it's stopped", "Rafts and currents", "Ice, water", "One-way flaps", "Strong arms", "Doors behind two cases in a row, from Doorstep on" },
            { 3, "Shadow Side", "Sunlight burns, walk in the shade", "Shadow pictures", "Lava", "Ghosts that follow you", "Walking sticks", "The far bank of every river so far" },
            { 3, "Honeycomb", "Cases that touch stick together", "Packing", "Goo", "Odd shapes, and the infection on your trail", "Ice cleats", "Spots on the Comet you only slid past" },
            { 3, "Wormholes", "Into one hole, out of another, turned", "Colored light", "Rock", "Clones that repeat your moves", "Turntable", "Second ways to line up mirrors, pipes and dice" },
            { 4, "Clockwork", "Cranks turn whole slices of the planet", "Gears", "Acid", "Belts and gates", "Stronger arms, three in a row", "Whatever two in a row couldn't move" },
            { 4, "The Drain", "Loose cases fall to the black hole every step", "Dominoes", "Rock", "Cases tied to one direction", "Grapple hook", "Something on nearly every planet: now you can pull" },
            { 4, "Twin Stars", "Two of you, every step together", "Balance", "Rock", "Magnet cases", "The second spaceman", "A few old rocks get a carpet for two" },
            { 5, "The Grand Bazaar", "No new rule. Zones meet that never met before", "All of them", "All of them", "", "", "The last delivery" },
            { 5, "Head Office", "One long delivery back along Home Street", "Rocks you know, now with a package", "", "", "", "The end of the story" },
            { 5, "After the end", "The hardest moons", "All of them", "All of them", "", "", "" },
        };
        static const char* STAGE[6][2] = { { "1  Start", "8 doors" }, { "2  The street", "37 doors" }, { "3  First planets", "3 x 20 to 30 doors, any order" }, { "4  Second planets", "3 x 20 to 30 doors, any order" }, { "5  Third planets", "3 x 20 to 30 doors, any order" }, { "6  The end", "20 to 30 doors, then the last one" } };
        static const char* GATE[5] = { "5 sales", "step stool", "all 3 upgrades", "all 3 upgrades", "all 3 upgrades" };
        static const char* OWN[6] = { "Nothing. Walk, push, go round edges", "Nothing yet, the stool comes at the end", "Step stool", "+ ladder, long jump, strong arms", "+ walking sticks, ice cleats, turntable", "+ stronger arms, grapple hook, a second you" };
        static const char* JOBS[6] = { "Sales", "Sales, first deliveries", "Sales, deliveries. Old customers want more", "Pickups: carry a package on to another door", "Hookups and moving days for the regulars", "The regulars' last jobs" };
        const float X0 = 50, CWD = 428, CARD = 372, TOP = 330, S = 15, GAP = 26; const int n = sizeof Z / sizeof *Z; float hi = 0; page((int)(X0 * 2 + CWD * 5 + CARD), 2000); auto X = [&](int c) { return X0 + c * CWD; };
        static const char* TAG[6] = { "NEW RULE", "PUZZLES", "GROUND", "ALSO?", "YOU GET", "OPENS" }; auto body = [&](const Zone& z, float x, float y, bool built, bool draw) { const char* T[6] = { z.rule, z.puzzle, z.ground, z.extra, z.gives, z.opens }; const u32 ink = built ? C_INK : C_CREAM; if (draw) u.text(x + 20, y + 20, 22, z.name, ink); float yy = y + 62; for (int i = 0; i < 6; i++) if (*T[i]) { if (draw) u.text(x + 20, yy + 1, 11, TAG[i], i == 3 ? C_ORANGE : i == 4 ? (built ? C_TEAL : C_GOLD) : fade(ink, 0.6f)); yy += u.wrap(x + 118, yy, S, CARD - 134, T[i], i == 4 && !built ? C_GOLD : ink, 0, draw) * S * 1.9f + 6; } return yy + 8 - y; };
        for (const Zone& z : Z) hi = tmax(hi, body(z, 0, 0, false, false)); const float all = hi * 3 + GAP * 2, end = TOP + all, foot = end + 50; page(W, (int)(foot + 240)); const float mid = TOP + all / 2;
        u.text(X0, 44, 44, "The whole trip, start to finish", C_CREAM); u.text(X0, 118, 19, "Left to right is the order. Light cards are built, dark ones are only planned.", fade(C_CREAM, 0.75f)); u.text(X0, 152, 19, "ALSO? is a new suggestion: a home for pieces that had no place in the plan yet", C_ORANGE);
        u.line(X0, 296, W - X0 - 20, 296, 6, C_ORANGE); u.arrow(W - X0 - 10.0f, 296, 1, 0, 20, C_ORANGE); for (int c = 0; c < 6; c++) { u.burst(X(c) + 14, 296, 26, 8, 0.4f, 0, C_GOLD); u.text(X(c), 212, 24, STAGE[c][0], C_CREAM); u.text(X(c), 250, 15, STAGE[c][1], fade(C_CREAM, 0.75f)); }
        int cnt[6] = {}, at[6] = {}; for (const Zone& z : Z) cnt[z.col]++; auto cy = [&](int c, int k) { return cnt[c] == 1 ? mid - hi / 2 : TOP + k * (hi + GAP); };
        for (int c = 0; c < 5; c++) { const float a = X(c) + CARD, b = X(c + 1), m = (a + b) / 2; const u32 l = fade(C_CREAM, 0.55f); float lo = mid, up = mid; for (int s = 0; s < 2; s++) for (int k = 0; k < cnt[c + s]; k++) { if (c == 4 && s && k) continue; const float yy = cy(c + s, k) + hi / 2; lo = tmin(lo, yy); up = tmax(up, yy); if (s) { u.line(m, yy, b - 12, yy, 4, l); u.arrow(b - 12, yy, 1, 0, 11, l); } else u.line(a, yy, m, yy, 4, l); } u.line(m, lo, m, up, 4, l); }
        for (int k = 0; k < 2; k++) { const float yy = cy(5, k) + hi; u.arrow(X(5) + CARD / 2, yy + 13, 0, 1, 12, fade(C_CREAM, 0.7f)); }
        for (const Zone& z : Z) { const float x = X(z.col), y = cy(z.col, at[z.col]++); const bool built = z.col < 2; if (built) u.box(x, y, CARD, hi, 12, C_CREAM); else { u.box(x, y, CARD, hi, 12, area(z.col == 2 ? 6 : z.col == 3 ? 1 : z.col == 4 ? 4 : 5)); u.box(x + 3, y + 3, CARD - 6, hi - 6, 10, rgba(0.17f, 0.15f, 0.29f)); } body(z, x, y, built, true); }
        for (int c = 0; c < 5; c++) { const float m = X(c) + CWD / 2 + 50, w = u.f->width(GATE[c], 13) + 24, y = 296 - 13; u.box(m - w / 2, y, w, 26, 13, C_ORANGE); u.text(m, y + 7, 13, GATE[c], C_CREAM, 1); }
        for (int r = 0; r < 2; r++) { const float y = foot + r * 108; u.box(X0 - 14, y, W - X0 * 2 + 28, 96, 10, rgba(1, 1, 1, 0.06f)); for (int c = 0; c < 6; c++) { u.text(X(c), y + 12, 11, r ? "JOBS AT THE DOORS" : "UPGRADES YOU ARRIVE WITH", r ? C_TEAL : C_GOLD); if (u.wrap(X(c), y + 32, S, CARD + 20, r ? JOBS[c] : OWN[c], C_CREAM) > 2) LOG("chart: a line at the bottom is too long"); } }
        LOG("chart: plan %d x %d, cards %.0f high", W, H, hi);
    }
};
