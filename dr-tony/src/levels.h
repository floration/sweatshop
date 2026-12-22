#pragma once
// The set pieces. Each one is drawn by hand as a small function; the script in leveldata.h strings them together, and the seed bends the sizes.
struct Deco { int x, y, k; };
struct Level { World w; std::vector<Deco> deco; int def = 0, exitX = 0, exitY = 0, pipX = 0, pipY = 0, nestX = 0, nestY = 0, openX = 0, openY = 0; bool hasSec = false; std::vector<std::pair<int, int>> stick; std::vector<int> beatX; };
struct Bld {
    Level L; Grid* g; Rng r; int x = 0, gy = 21, d = 0; const char* crit; int HH = 28; std::vector<std::pair<int, int>> cand; int theme, vc = 0;
    Bld(u32 seed) : r(seed) {}
    void put(int px, int py, u8 t) { if (px >= 0 && py >= 0 && px < g->w && py < g->h) g->t[py * g->w + px] = t; }
    u8 at(int px, int py) { return px < 0 || py < 0 || px >= g->w || py >= g->h ? (u8)T_AIR : g->t[py * g->w + px]; }
    void col(int px, int y0, u8 top = T_GROUND) { put(px, y0, top); for (int y = y0 + 1; y < g->h; y++) put(px, y, T_GROUND); }
    void flat(int n, u8 top = T_GROUND) { for (int i = 0; i < n; i++) { col(x, gy, top); if (top == T_GROUND && r.chance(16)) L.deco.push_back({ x, gy, r(6) }); x++; } }
    void row(int px, int py, int n, u8 t) { for (int i = 0; i < n; i++) put(px + i, py, t); }
    void lol(int px, int py, int n) { for (int i = 0; i < n; i++) if (at(px + i, py) == T_AIR) put(px + i, py, T_LOLLI); }
    void arc(int px, int py, int n) { for (int i = 0; i < n; i++) { int q = i * 2 - (n - 1), h = (n * n - q * q) / (n * 3 + 2); if (at(px + i, py - h) == T_AIR) put(px + i, py - h, T_LOLLI); } }
    Ent& ent(int type, int px, int py, int a = 0, int b = 0) { L.w.e.push_back(mkEnt(type, px, py, a, b)); return L.w.e.back(); }
    void on(int type, int tx, int ty, int a = 0) { ent(type, tx * 16 + (16 - EW[type]) / 2, ty * 16 - EH[type], a); }   // standing on row ty
    void foe(int tx, int ty) { static const char* K = "bosphkfz"; static const int T[8] = { E_BLORB, E_BOING, E_SHELLY, E_PUFF, E_PRICK, E_KABOO, E_FLUT, E_DOZER }; int n = (int)strlen(crit); if (!n) return; const char* q = strchr(K, crit[r(n)]); if (!q) return; int t = T[q - K]; if (t == E_PUFF || t == E_FLUT) on(t, tx, ty - 3); else on(t, tx, ty); }
    void sticker(int tx, int ty) { cand.push_back({ tx, ty }); }
    int gapW(int extra = 0) { return tclamp(3 + r(2) + d / 3 + extra, 3, 7); }
    void up(int n) { gy = tclamp(gy - n, 11, 23); } void down(int n) { gy = tclamp(gy + n, 11, 23); }
    void slopeUp(int n, bool gentle) { for (int i = 0; i < n && gy > 11; i++) { if (gentle) { col(x, gy); put(x, gy - 1, T_S22U0); x++; col(x, gy); put(x, gy - 1, T_S22U1); x++; } else { col(x, gy); put(x, gy - 1, T_S45U); x++; } gy--; } }
    void slopeDn(int n, bool gentle) { for (int i = 0; i < n && gy < 23; i++) { if (gentle) { col(x, gy + 1); put(x, gy, T_S22D0); x++; col(x, gy + 1); put(x, gy, T_S22D1); x++; } else { col(x, gy + 1); put(x, gy, T_S45D); x++; } gy++; } }
    void pit(int n, u8 liquid = T_AIR) { for (int i = 0; i < n; i++) { if (liquid) { put(x, 25, liquid); for (int y = 26; y < g->h; y++) put(x, y, (u8)(liquid - 1)); } x++; } }
    u8 bag() { int k = r(10); return k < 6 ? T_BAG : k < 7 ? T_BAGT : k < 8 ? T_BAGF : k < 9 ? T_BAGB : T_BAGM; }

    void beat(const char* c) {
        L.beatX.push_back(x); auto is = [&](const char* s) { return c[0] == s[0] && c[1] == s[1]; }; int hard = d >= 6;
        if (is("fl")) { int n = 9 + r(5); flat(n); foe(x - 3, gy); if (d > 1 || r.chance(50)) foe(x - 6, gy); if (r.chance(60)) lol(x - n + 2, gy - 1, 4); else { row(x - n + 3, gy - 4, 4, T_PLAT); lol(x - n + 3, gy - 5, 4); } }
        else if (is("hl")) { bool ge = r.chance(50); int n = 2 + r(3); flat(2); slopeUp(n, ge); int p = 5 + r(4); flat(p); foe(x - 2, gy); arc(x - p, gy - 3, 5); if (r.chance(40)) sticker(x - p / 2, gy - 6), row(x - p / 2 - 1, gy - 4, 3, T_PLAT); slopeDn(n + r(2) - (gy > 19), r.chance(50)); flat(3); if (d > 2) foe(x - 1, gy); }
        else if (is("st")) { int n = 3 + r(2); flat(3); for (int i = 0; i < n; i++) { for (int k = 0; k < 2; k++) { col(x, gy); for (int y = 1; y <= i + 1; y++) put(x, gy - y, T_HARD); x++; } } lol(x - 2, gy - n - 2, 2); if (r.chance(50)) { sticker(x + 1, gy - n - 4); } if (hard || r.chance(40)) pit(gapW(-1)); else flat(3); for (int i = n - 1; i > 0; i--) { col(x, gy); for (int y = 1; y <= i; y++) put(x, gy - y, T_HARD); x++; } flat(3); foe(x - 1, gy); }
        else if (is("gp")) { flat(4); int n = gapW(1); arc(x, gy - 3, n); pit(n); if (r.chance(50)) up(r(2)); else down(r(3)); flat(5); if (r.chance(50 + d * 5)) foe(x - 2, gy); }
        else if (is("gs")) { flat(3); int n = 3 + r(2) + (d > 6); for (int i = 0; i < n; i++) { int q = gapW(); arc(x, gy - 3, q); pit(q); int m = r.range(0, 2); if (r.chance(50)) up(m); else down(m); int w = tmax(2, 4 - d / 4) + r(2); if (i == n / 2) sticker(x + w / 2, gy - 5); flat(w); if (r.chance(20 + d * 4) && w > 3) foe(x - 2, gy); } pit(gapW(-1)); flat(4); }
        else if (is("lg")) { int n = 14; flat(n); int s = x - n; row(s + 2, gy - 3, 4, T_PLAT); row(s + 7, gy - 5, 4, T_PLAT); lol(s + 2, gy - 4, 4); foe(s + 9, gy - 5); foe(s + 11, gy); if (r.chance(60)) { row(s + 3, gy - 8, 3, T_PLAT); sticker(s + 4, gy - 9); } else put(s + 9, gy - 9, bag()); }
        else if (is("cb")) { int n = 11 + r(3); flat(n); int s = x - n + 3, k = 3 + r(3); for (int i = 0; i < k; i++) put(s + i, gy - 4, r.chance(45) ? (u8)T_BRICK : i == k / 2 ? bag() : (u8)T_BAG); foe(s + k, gy); if (r.chance(50)) { row(s, gy - 8, k, T_BRICK); put(s + 1, gy - 8, bag()); lol(s, gy - 9, k); } }
        else if (is("tn")) { int n = 14 + r(6), c0 = gy - 4 - r(2); flat(2); int s = x; for (int i = 0; i < n; i++) { int ce = c0 + ((i / 4) & 1); for (int y = tmax(0, ce - 5); y < ce; y++) put(x, y, T_GROUND); col(x, gy); x++; } foe(s + 5, gy); foe(s + n - 3, gy); if (d > 3) row(s + 8, gy, 2, T_SPIKE); lol(s + 3, gy - 1, 3); sticker(s + n / 2, c0 - 7); put(s + n - 5, gy - 4 + ((n - 5) / 4 & 1), T_AIR); flat(2); }
        else if (is("cl")) { flat(3); for (int i = 0; i < 3; i++) { up(3); flat(5); if (i) foe(x - 2, gy); } flat(2); }
        else if (is("dr")) { flat(4); foe(x - 1, gy); down(3); flat(5); down(4); flat(6); foe(x - 2, gy); lol(x - 5, gy - 3, 4); }
        else if (is("wl")) { flat(7); int s = x - 7; on(E_BOING, s + 4, gy); put(s + 6, gy, T_JELLY); int h = 6 + r(2); int og = gy; if (gy - h < 9) { for (int i = 0; i < 4; i++) { slopeDn(1, false); } flat(5); put(x - 2, gy, T_JELLY); on(E_BOING, x - 4, gy); og = gy; } sticker(x - 1, og - h - 5); gy = og - h; flat(6); lol(x - 5, gy - 1, 4); foe(x - 2, gy); int dn = 2 + r(2); down(dn); flat(3); down(3); flat(3); }
        else if (is("sh")) { flat(5); int s = x; on(E_SHELLY, s - 2, gy); flat(12); for (int y = 1; y <= 2; y++) for (int k = 0; k < 3; k++) put(s + 6 + k, gy - y, T_BRICK); row(s + 6, gy - 3, 3, T_BRICK); put(s + 7, gy - 3, bag()); foe(s + 11, gy); lol(s + 1, gy - 1, 4); if (r.chance(50)) sticker(s + 7, gy - 7); }
        else if (is("bm")) { flat(4); on(E_KABOO, x - 1, gy); int s = x; flat(14); for (int k = 4; k < 12; k++) { put(s + k, gy - 5, T_HARD); put(s + k, gy - 1, T_AIR); } for (int y = 1; y <= 4; y++) { put(s + 4, gy - 5 - y, T_AIR); } // a sealed vault one storey up; the road runs under it
            row(s + 4, gy - 9, 8, T_HARD); for (int y = 6; y <= 8; y++) { put(s + 11, gy - y, T_HARD); put(s + 4, gy - y, T_CRACK); } row(s + 1, gy - 3, 2, T_PLAT); put(s + 3, gy - 5, T_HARD); sticker(s + 7, gy - 7); lol(s + 8, gy - 6, 3); foe(s + 9, gy); }
        else if (is("sp")) { flat(4); int n = 8 + r(4) + d / 2, s = x; flat(n); for (int i = 1; i < n - 1; i++) put(s + i, gy, T_SPIKE); for (int i = 2; i < n - 1; i += 4 + (hard ? 1 : 0)) { row(s + i, gy - 3 - r(2), 2, T_PLAT); lol(s + i, gy - 5, 2); } on(E_PRICK, x - 1, gy); flat(4); on(E_PRICK, x - 2, gy); if (r.chance(60)) sticker(s + n / 2, gy - 8); }
        else if (is("pf")) { flat(4); int n = 14 + r(4) + d / 2, s = x; pit(n); on(E_PUFF, s + 3, gy - 1); on(E_PUFF, s + 8, gy - 2); on(E_PUFF, s + 13, gy - 1); ent(E_PLATH, (s + n / 2) * 16 - 24, (gy + 1) * 16, (n * 16 - 64) / 2, r(300)); sticker(s + 8, gy - 8); lol(s + 5, gy - 5, 3); lol(s + 10, gy - 5, 3); flat(5); }
        else if (is("mh")) { flat(4); int n = 11 + r(4) + d / 3, s = x; pit(n); ent(E_PLATH, (s + n / 2) * 16 - 24, gy * 16, (n * 16 - 56) / 2, r(300)); lol(s + 3, gy - 3, n - 6); if (d > 3) on(E_FLUT, s + n / 2, gy - 3); if (r.chance(50)) sticker(s + n / 2, gy - 6); if (r.chance(50)) up(r(3)); flat(5); }
        else if (is("mv")) { flat(4); int n = 12, s = x; pit(n); int h = 4 + r(2); if (gy - h < 11) h = 0; ent(E_PLATV, (s + 1) * 16, (gy - h / 2) * 16, h * 8 + 24, r(300)); ent(E_PLATV, (s + 7) * 16, (gy - h / 2) * 16, h * 8 + 24, r(300)); gy -= h; lol(s + 5, gy - 2, 2); sticker(s + 5, gy + 5 > 23 ? 23 : gy + 5); flat(5); foe(x - 2, gy); }
        else if (is("mc")) { flat(4); int n = 13 + d / 4, s = x; pit(n); int cx = (s + n / 2) * 16 - 20, cy = (gy - 1) * 16, R = 44 + r(2) * 8; for (int k = 0; k < 3; k++) ent(E_PLATC, cx, cy, R, k * 116); arc(s + n / 2 - 2, gy - 4, 4); sticker(s + n / 2, gy - 7); if (d > 6) ent(E_JELLYF, (s + n / 2) * 16, cy, 4); flat(5); }
        else if (is("mf")) { flat(4); int k = 3 + r(2) + d / 5, y = gy; for (int i = 0; i < k; i++) { pit(2 + r(2) + (d > 7)); y = tclamp(y + r.range(-2, 2), 13, 23); ent(E_PLATF, x * 16, y * 16); lol(x, y - 2, 2); if (i == k / 2) sticker(x, y - 6); pit(2); } pit(2 + r(2)); gy = tclamp(y + r.range(0, 1), 13, 23); flat(5); if (d > 4) foe(x - 2, gy); }
        else if (is("gu")) { flat(5); int n = 26 + r(8), s = x; bool lava = theme == TH_COCOA || theme == TH_MANOR; pit(n, lava ? T_LTOP : theme == TH_BAY ? (u8)T_AIR : (u8)T_AIR); ent(E_GURNEY, (s - 1) * 16, gy * 16 - 2, x - 3); for (int i = 7; i < n - 6; i += 6 + r(3)) { int k = r(4); if (k == 0) { row(s + i, gy - 4, 2, T_HARD); lol(s + i, gy - 5, 2); } else if (k == 1) on(E_FLUT, s + i, gy - 1); else if (k == 2) { put(s + i, gy - 1, T_BRICK); } else on(E_PUFF, s + i, gy - 1); } row(s + n / 2 - 1, gy - 6, 3, T_PLAT); sticker(s + n / 2, gy - 8); flat(5); }
        else if (is("ba")) { flat(5); int k = 4 + r(2), s = x; for (int i = 0; i < k; i++) { row(x, gy - (i & 1 ? 1 : 0), 4, i & 1 ? T_BEATB : T_BEATA); if (i & 1) lol(x + 1, gy - 3, 2); pit(4); } row(x, gy + 2, 0, T_PLAT); if (r.chance(60)) sticker(s + k * 2, gy - 6); flat(5); if (d > 5) foe(x - 2, gy); }
        else if (is("bb")) { flat(4); int k = 3 + r(2); if (gy < 17) { down(4); flat(3); } if (gy < 17) down(3); flat(3); for (int i = 0; i < k; i++) { row(x, gy - 2 - i * 2, 3, i & 1 ? T_BEATB : T_BEATA); if (i == 0) flat(3); else pit(3); } sticker(x - 2, gy - 6 - k * 2); int og = gy; gy = tmax(9, og - 2 * k); flat(6); lol(x - 5, gy - 1, 3); foe(x - 2, gy); down(3); flat(3); down(2); flat(3); }
        else if (is("fa")) { flat(5); int k = 4 + r(2) + (d > 7), s = x; for (int i = 0; i < k; i++) { row(x, gy, 3, i & 1 ? T_FLIPA : T_FLIPB); pit(3); if (d > 6 || r.chance(40)) pit(1); } lol(s + 3, gy - 4, 6); sticker(s + k * 2, gy - 7); flat(5); }
        else if (is("jl")) { flat(4); int k = 2 + r(2), s = x; for (int i = 0; i < k; i++) { int q = 3 + r(2); pit(q); flat(2, T_JELLY); lol(x - 2, gy - 7, 2); if (i == 0) { row(x + 1, gy - 9, 3, T_PLAT); sticker(x + 2, gy - 11); } } pit(3 + r(2)); (void)s; up(r(3)); flat(5); }
        else if (is("cv")) { flat(3); bool back = r.chance(60); int n = 9 + r(3), s = x; flat(n, back ? T_CONVL : T_CONVR); foe(s + 5, gy); foe(s + 8, gy); lol(s + 2, gy - 4, 5); int q = gapW(back ? -1 : 0); pit(q); flat(7, back ? T_CONVR : T_CONVL); if (d > 4) row(x - 4, gy, 1, T_SPIKE); if (r.chance(40)) sticker(s + 4, gy - 7); flat(3); }
        else if (is("sm")) { flat(3); int k = 2 + r(2) + (d > 7), s = x; for (int i = 0; i < k; i++) { int px = x + 2; ent(E_STAMP, px * 16, (gy - 7) * 16 + 2); row(px, gy - 8, 2, T_HARD); flat(6); lol(px, gy - 1, 2); if (d > 5 && i == 1) put(x - 1, gy, T_SPIKE); } if (r.chance(50)) sticker(s + 3, gy - 10); flat(3); foe(x - 1, gy); }
        else if (is("ic")) { flat(3); int n = 9 + r(5), s = x; flat(n, T_ICE); foe(s + 5, gy); lol(s + 2, gy - 1, 3); if (d > 4) { put(s + n - 2, gy - 1, T_HARD); } pit(gapW(-1)); up(r(2)); flat(6, T_ICE); if (r.chance(50)) on(E_PRICK, x - 2, gy); if (r.chance(40)) sticker(s + n / 2, gy - 6); flat(3); }
        else if (is("wd")) { flat(4); int s = x, k = 2 + r(2); for (int i = 0; i < k; i++) { pit(2); for (int y = gy - 6 - r(2); y < g->h; y++) { put(x, y, T_WIND); put(x + 1, y, T_WIND); put(x + 2, y, T_WIND); } pit(3); row(x, gy - 4 - r(2), 2, T_PLAT); if (i == 0) sticker(x - 2, gy - 9); lol(x, gy - 7, 2); pit(2); } (void)s; flat(5); foe(x - 2, gy); }
        else if (is("wa")) { flat(3); int n = 16 + r(6), s = x, wy = gy + 1, fl = tmin(gy + 6, 26); for (int i = 0; i < n; i++) { int f = i < 1 || i >= n - 1 ? tmin(fl, gy + 3) : fl; col(x, f); for (int y = wy; y < f; y++) put(x, y, y == wy ? T_WTOP : T_WATER); x++; } on(E_FISH, s + 6, wy + 3); if (d > 2) on(E_FISH, s + 12, wy + 4); if (d > 4) ent(E_JELLYF, (s + 9) * 16, (wy + 2) * 16, 18); for (int y = wy - 1; y < fl - 2 && r.chance(70); y++) put(s + n / 2, y, T_HARD); lol(s + 3, fl - 2, 3); lol(s + n - 6, fl - 2, 3); sticker(s + n / 2 + 1, fl - 1); row(s + 4, gy - 2, 2, T_PLAT); flat(4); }
        else if (is("lv")) { flat(4); int k = 2 + r(2) + d / 5; for (int i = 0; i < k; i++) { int q = 3 + r(2); on(E_SPIT, x + 1, 26); arc(x, gy - 3, q); pit(q, T_LTOP); int w = 2 + r(2); int m = r.range(-1, 1); for (int j = 0; j < w; j++) { col(x, tclamp(gy + m, 12, 23), T_HARD); x++; } if (i == 1) sticker(x - 1, gy - 6); } pit(3, T_LTOP); flat(4); if (d > 6) foe(x - 1, gy); }
        else if (is("cn")) { flat(4); int s = x; flat(16); on(E_POPPER, s + 4, gy - (r.chance(50) ? 2 : 0)); put(s + 4, gy - 1, at(s + 4, gy - 1)); if (L.w.e.back().y < (gy - 1) * 4096) row(s + 4, gy - 2, 1, T_HARD), put(s + 4, gy - 1, T_HARD); on(E_POPPER, s + 13, gy); if (d > 5) L.w.e.back().a = 100; row(s + 7, gy - 3, 4, T_PLAT); lol(s + 7, gy - 4, 4); if (r.chance(50)) sticker(s + 9, gy - 8); foe(s + 10, gy); }
        else if (is("dz")) { int n = 14 + r(4), s = x; flat(n); on(E_DOZER, s + 5, gy); if (d > 6) on(E_DOZER, s + 11, gy); row(s + 3, gy - 4, 5, T_PLAT); lol(s + 3, gy - 5, 5); lol(s + 9, gy - 1, 3); if (r.chance(50)) sticker(s + 6, gy - 9), row(s + 5, gy - 7, 3, T_PLAT); pit(gapW(-1)); flat(3); }
        else if (is("vn")) { if (gy < 18) { down(4); flat(4); } if (gy < 18) { down(3); } flat(6); int h = 7 + r(2), s = x; for (int y = gy - h - 2; y < gy - 1; y++) put(s - 2, y, T_VINE); int og = gy; gy = tmax(8, og - h); flat(8); foe(x - 3, gy); lol(x - 6, gy - 1, 4); sticker(s - 5, gy - 2); row(s - 6, gy, 3, T_PLAT); down(3); flat(3); down(4); flat(4); }
        else if (is("sy")) { flat(3); int n = 9 + r(4), s = x; flat(n, T_SYRUP); foe(s + 4, gy); foe(s + 8, gy); lol(s + 2, gy - 2, 6); if (r.chance(50)) { row(s + 3, gy - 3, 3, T_PLAT); sticker(s + 4, gy - 6); } if (d > 3) { pit(2); flat(5, T_SYRUP); } flat(3); }
        else if (is("ft")) { flat(4); int s = x, k = 2 + d / 4; for (int i = 0; i < k; i++) { int q = gapW(); on(E_FLUT, x + q / 2, gy - 1 - r(2)); pit(q); flat(3); } lol(s + 1, gy - 5, 5); if (r.chance(60)) sticker(s + gapW(), gy - 8); on(E_FLUT, x - 1, gy - 3); flat(3); }
        else if (is("mz")) { flat(4); int s = x, n = 22; row(s + 1, gy - 3, 2, T_PLAT); for (int i = 0; i < n; i++) { if (i < 6 || i > 15 || !(i & 4)) col(x, gy); if (i > 2 && i < n - 2 && i % 7 != 5) put(x, gy - 6, T_GROUND), put(x, gy - 5, T_GROUND); x++; } foe(s + 5, gy); foe(s + 17, gy); foe(s + 8, gy - 6); foe(s + 15, gy - 6); lol(s + 6, gy - 7, 5); sticker(s + 18, gy - 10); flat(3); }
        else if (is("ck")) { flat(3); on(E_BELL, x - 1, gy); flat(4); }
        else if (c[0] == 's' && c[1] >= '0' && c[1] <= '3') { // the lost chick, four hiding places; none of them block the road
            L.hasSec = true; int v = c[1] - '0'; if (gy < 18) { down(4); flat(3); } flat(4); int s = x; flat(26); int px, py, nx, ny;
            if (v == 0) { row(s + 1, gy - 3, 3, T_PLAT); row(s + 5, gy - 6, 5, T_HARD); px = s + 8; py = gy - 6; row(s + 13, gy - 6, 2, T_HARD); row(s + 18, gy - 6, 6, T_HARD); nx = s + 21; ny = gy - 6; lol(s + 10, gy - 9, 3); }
            else if (v == 1) { on(E_KABOO, s, gy); L.w.e.back().b = 77; L.openX = s + 5; L.openY = gy - 6; row(s + 1, gy - 3, 2, T_PLAT); row(s + 3, gy - 5, 21, T_HARD); row(s + 5, gy - 10, 19, T_HARD); for (int y = 6; y <= 9; y++) { put(s + 5, gy - y, T_CRACK); put(s + 23, gy - y, T_HARD); } put(s + 14, gy - 6, T_HARD); put(s + 14, gy - 7, T_HARD); px = s + 9; py = gy - 5; nx = s + 20; ny = gy - 5; }
            else if (v == 2) { for (int y = gy - 11; y < gy - 2; y++) put(s + 3, y, T_VINE); row(s + 4, gy - 10, 8, T_HARD); px = s + 9; py = gy - 10; row(s + 14, gy - 9, 2, T_HARD); row(s + 18, gy - 8, 6, T_HARD); nx = s + 21; ny = gy - 8; }
            else { on(E_SHELLY, s + 2, gy); L.w.e.back().b = 77; L.openX = s + 9; L.openY = gy - 1; for (int y = 1; y <= 3; y++) { put(s + 9, gy - y, T_BRICK); } row(s + 9, gy - 4, 15, T_HARD); px = s + 12; py = gy; row(s + 17, gy - 1, 2, T_HARD); nx = s + 21; ny = gy; for (int y = 1; y <= 3; y++) put(s + 24, gy - y, T_BRICK); row(s + 5, gy - 2, 1, T_PLAT); row(s + 7, gy - 4, 1, T_PLAT); }
            on(E_PIP, px, py); on(E_NEST, nx, ny); L.pipX = px * 16 + 8; L.pipY = py * 16 - 8; L.nestX = nx * 16 + 8; L.nestY = ny * 16 - 9; flat(3); }
        if (d > 1 && vc >= 0 && r.chance(16)) { // a bonus row that only exists once its clinic is open
            int q = L.beatX.back() + 6; if (at(q, gy - 6) == T_AIR && at(q + 3, gy - 6) == T_AIR && at(q, gy - 7) == T_AIR) { row(q, gy - 6, 4, (u8)(T_VAC0 + vc)); lol(q, gy - 7, 4); } }
    }
    void finish(bool arrow = true) { (void)arrow; flat(9); ent(E_GOAL, x * 16, gy * 16 - 112); L.exitX = x * 16 + 8; L.exitY = gy * 16 - 20; flat(14); }
    void trim() { Grid n; n.w = tmin(x, g->w); n.h = g->h; n.t.resize(n.w * n.h); for (int yy = 0; yy < n.h; yy++) memcpy(&n.t[yy * n.w], &g->t[yy * g->w], n.w); *g = n; }

    void tower(const char* kinds) {
        int hgt = 74 + d * 4; g->w = 24; g->h = hgt; g->t.assign(24 * hgt, T_AIR); for (int y = 0; y < hgt; y++) { put(0, y, T_GROUND); put(23, y, T_GROUND); if (y > 8) { put(1, y, y % 9 < 3 ? T_GROUND : T_AIR); put(22, y, (y + 4) % 9 < 3 ? T_GROUND : T_AIR); } }
        for (int y = hgt - 4; y < hgt; y++) row(0, y, 24, T_GROUND); gy = hgt - 4; int y = gy - 3, side = 0, n = (int)strlen(kinds), fl = 0; L.w.startX = 4 * 16; L.w.startY = gy * 16;
        while (y > 12) {
            char k = kinds[(fl / 3) % n]; int c = side ? 15 : 5; L.beatX.push_back(y);
            if (fl % 7 == 6) { row(3, y, 18, T_PLAT); foe(8 + r(8), y); if (fl == 13 || (fl == 6 && hgt < 90)) on(E_BELL, 12, y); y -= 3; fl++; continue; }
            switch (k) {
            case 'p': row(c, y, 5, T_PLAT); if (r.chance(40 + d * 4)) foe(c + 3, y); lol(c + 1, y - 1, 3); row(10, y - 1, 3, T_PLAT); break;
            case 'm': ent(E_PLATH, 160, y * 16, 70, r(300)); row(side ? 19 : 2, y - 1, 3, T_PLAT); break;
            case 'v': for (int q = y - 5; q <= y + 1; q++) put(c, q, T_VINE); row(c + 1, y - 3, 4, T_PLAT); lol(c + 1, y - 4, 4); y -= 3; break;
            case 'b': row(c, y, 4, T_BEATA); row(side ? 9 : 11, y, 4, T_BEATB); row(side ? 19 : 2, y - 1, 2, T_PLAT); break;
            case 'f': row(c, y, 4, T_FLIPA); row(side ? 9 : 11, y, 4, T_FLIPB); row(side ? 19 : 2, y - 1, 2, T_PLAT); break;
            case 'w': for (int q = y - 5; q <= y + 3; q++) row(10, q, 3, T_WIND); row(c, y - 3, 4, T_PLAT); row(side ? 5 : 15, y, 4, T_PLAT); y -= 3; break;
            case 'j': row(c, y, 2, T_JELLY); row(side ? 5 : 15, y - 5, 5, T_PLAT); lol(c, y - 5, 2); y -= 5; break;
            case 'c': ent(E_PLATC, 160, y * 16 - 16, 60, 0); ent(E_PLATC, 160, y * 16 - 16, 60, 174); row(c, y - 2, 4, T_PLAT); y -= 2; break;
            case 'i': row(c, y, 6, T_ICE); if (r.chance(60)) on(E_PRICK, c + 4, y); row(10, y - 1, 3, T_PLAT); break; }
            if (r.chance(35)) sticker(side ? 20 : 3, y - 4); if (r.chance(25)) on(E_FLUT, 12, y - 1); if (fl % 5 == 3) put(c + 1, y - 4, bag()); y -= 3; side ^= 1; fl++; }
        y += 0; row(3, y, 18, T_PLAT); row(12, y, 9, T_HARD); ent(E_GOAL, 17 * 16, y * 16 - 112); L.exitX = 17 * 16 + 8; L.exitY = y * 16 - 16; x = 24; }
    void water(const char* p) {
        int n = atoi(p), mean = 0; bool jel = strchr(p, 'j') != 0; flat(6); L.w.startX = 40; int top = gy + 1; g->w = 420; int fl = 25, ce = top; auto colw = [&](int f, int c) { for (int y = 0; y < g->h; y++) put(x, y, y >= f ? T_GROUND : y < c && c > top ? T_GROUND : y == top && c <= top ? T_WTOP : y >= top ? T_WATER : T_AIR); if (c > top) for (int y = 0; y < c; y++) put(x, y, T_GROUND); x++; };
        // a deep channel: raise the surface so there is room
        int d0 = 9; for (int i = 0; i < 8; i++) { for (int y = 0; y < g->h; y++) put(x, y, y >= gy + 0 && i < 2 ? T_GROUND : T_AIR); x++; } x -= 8; gy = d0; top = d0 + 1; for (int i = 0; i < x; i++) for (int y = 0; y < g->h; y++) put(i, y, y >= gy ? T_GROUND : T_AIR); L.w.startY = gy * 16;
        fl = 25; ce = top; for (int i = 0; i < 6; i++) colw(18 + i, ce);
        for (int b = 0; b < n; b++) { L.beatX.push_back(x); int tf = 18 + r(8), tc = r.chance(35) ? top : tmin(tf - 5 - (d < 6), 12 + r(7)), len = 12 + r(6), s = x; if (b % 3 == 0) tc = top; tc = tmax(tc, top);
            for (int i = 0; i < len; i++) { if (i % 2 == 0) { fl += (tf > fl) - (tf < fl); if (ce != tc) ce += tc > ce ? 1 : -1; } if (fl - ce < 4) fl = tmin(26, ce + 4); if (fl - ce < 4) ce = fl - 4; colw(fl, ce); }
            int m = (fl + ce) / 2; if (r.chance(75)) on(E_FISH, s + len / 2, m); if (d > 4 && r.chance(50)) on(E_FISH, s + len - 2, m + 2); if (jel || r.chance(25)) ent(E_JELLYF, (s + len / 3) * 16, m * 16, tmin(36, (fl - ce) * 5)); lol(s + 2 + r(3), m, 4); sticker(s + len / 2, (r.chance(50) ? fl - 1 : tmax(ce + 1, top + 1))); if (r.chance(40)) { int q = s + len - 3; for (int y = fl - 1; y > fl - 1 - tmax(1, (fl - ce) / 3); y--) put(q, y, T_HARD); }
            if (b == n / 2) { int q = s + len / 2; on(E_BELL, q, at(q, fl) == T_GROUND ? fl : fl); } mean += fl; }
        while (ce > top) { ce--; colw(fl, ce); colw(fl, ce); } while (fl > top + 2) { fl--; colw(fl, top); } gy = top; flat(3); finish(); }
    void boss(int k) {
        int n = 30; g->w = n; g->h = 28; g->t.assign(n * 28, T_AIR); gy = 22; x = 0; flat(n); for (int y = 0; y < 22; y++) { put(0, y, T_GROUND); put(n - 1, y, T_GROUND); }
        if (k == 3 || k == 4 || k == 6 || k == 7) { row(4, gy - 4, 4, T_PLAT); row(n - 8, gy - 4, 4, T_PLAT); if (k != 7) row(12, gy - 7, 6, T_PLAT); if (k == 4 || k == 6) { put(2, gy, T_JELLY); put(n - 3, gy, T_JELLY); } } else { row(5, gy - 4, 3, T_PLAT); row(n - 8, gy - 4, 3, T_PLAT); }
        put(2, gy - 5, T_BAGT); put(n - 3, gy - 5, k & 1 ? T_BAGB : T_BAGF); int by = k == 3 ? gy * 16 - 110 : k == 4 ? gy * 16 - 120 : k == 6 ? gy * 16 - 96 : gy * 16 - 34; Ent& e = ent(E_BOSS, 20 * 16, by, k, k == 7 ? 7 : k >= 5 ? 4 : 3); e.t = -90; L.w.startX = 4 * 16; L.w.startY = gy * 16; L.exitX = 15 * 16; L.exitY = gy * 16; }
};

static Level buildLevel(int li, u32 seed, int vac = 0) {
    const LevelDef& D = LEVELS[li]; Bld b(seed * 7919u + li * 104729u + 17); b.L.def = li; b.L.w.g = std::make_shared<Grid>(); b.g = b.L.w.g.get(); b.g->w = 640; b.g->h = 28; b.g->t.assign(640 * 28, T_AIR); b.d = D.diff; b.crit = D.crit; b.theme = D.area; b.vc = D.area == 0 ? 0 : D.area <= 2 ? 1 : D.area <= 4 ? 2 : 3;
    World& w = b.L.w; w.theme = D.area; w.vac = (u8)vac; w.startX = 40; int cl = 0;
    if (D.style == 'T') b.tower(D.beats);
    else if (D.style == 'W') { w.startY = b.gy * 16; b.water(D.beats); b.trim(); }
    else if (D.style == 'B') { static const char* bi = "abcdefgi"; b.boss((int)(strchr(bi, D.id[0]) - bi)); }
    else {
        b.flat(9); w.startY = b.gy * 16; for (const char* s = D.beats; *s;) { char c[3] = { s[0], s[1], 0 }; b.beat(c); s += 2; while (*s == ' ') s++; }
        if (D.style == 'C') { cl = D.area == 0 ? 1 : D.area == 1 ? 2 : D.area == 3 ? 3 : 4; b.flat(8); b.on(E_SWITCH, b.x - 2, b.gy, cl - 1); b.L.exitX = b.x * 16 - 24; b.L.exitY = b.gy * 16 - 20; b.flat(8); for (int y = 1; y < 12; y++) b.put(b.x - 1, b.gy - y, T_HARD); b.trim(); }
        else { b.finish(); b.trim(); } if (D.style == 'A') w.autoScroll = 210 + D.diff * 6; }
    // three stickers, one from each third of the level
    std::vector<std::pair<int, int>> c; for (auto& q : b.cand) { u8 t = b.at(q.first, q.second); if (t == T_AIR || isWater(t) || t == T_LOLLI) c.push_back(q); } bool tw = D.style == 'T';
    std::stable_sort(c.begin(), c.end(), [&](const std::pair<int, int>& p, const std::pair<int, int>& q) { return tw ? p.second > q.second : p.first < q.first; });
    if (D.style != 'B' && D.style != 'C') for (int i = 0; i < 3; i++) { int a = (int)c.size() * i / 3, e = (int)c.size() * (i + 1) / 3; if (e <= a) continue; auto q = c[a + b.r(e - a)]; u8 t = b.at(q.first, q.second); if (t == T_LOLLI) b.put(q.first, q.second, T_AIR); b.ent(E_STICKER, q.first * 16 + 1, q.second * 16 + 1, i); b.L.stick.push_back({ q.first * 16 + 8, q.second * 16 + 8 }); }
    w.beat = levBeat(li); if (!g_noFix) for (auto& f : STICKFIX) if (f.lev == li && f.i < (int)b.L.stick.size()) for (auto& e : w.e) if (e.type == E_STICKER && e.a == f.i) { e.x = e.hx = (f.x - 7) * 256; e.y = e.hy = (f.y - 7) * 256; b.L.stick[f.i] = { f.x, f.y }; }
    Player& p = w.p; p = Player{}; p.health = 1; p.dir = 1; p.hold = p.ride = -1; p.x = w.startX * 256; p.y = (w.startY - 15) * 256; p.ground = true; p.fuel = 50; w.rng = Rng(seed + 99); snapCam(w); return b.L;
}
