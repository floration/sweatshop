// quarters.inl - part of struct City: six neighborhoods inside the districts, three where nobody has any money and three where that is all
// they have. Each has its own houses, ground, streets, cars and people, and its name on a gate across the street.
struct Quarter { const char *a, *b, *name; int i0, j0, i1, j1; bool rich; };
static const int QUARTERS = 6;
static inline Quarter where[QUARTERS];
static const Quarter& quarterAt(int q) { return where[q]; }
static bool there(int q) { return where[q].i1 > where[q].i0; }
void quarters() { // where they lie, as far as their zone is deep enough for them
    static const Quarter Q[QUARTERS] = { { "THE", "BOTTOMS", "THE BOTTOMS", 3, 41, 13, 53, false }, { "TIN", "ROW", "TIN ROW", 1, 11, 9, 23, false }, { "THE", "UNDERPASS", "THE UNDERPASS", -4, 2, 5, 13, false }, // in the standard city, from the west edge of their zone and the north edge of all; the underpass from the interstate and downtown
        { "CREST", "PARK", "CREST PARK", 1, 9, 11, 22, true }, { "GILT", "MILE", "GILT MILE", 17, 1, 25, 13, true }, { "LINDEN", "SQUARE", "LINDEN SQUARE", 5, 25, 14, 36, true } };
    for (int q = 0; q < QUARTERS; q++) {
        Quarter& a = where[q] = Q[q]; const int side = q == 1 ? 1 : q == 2 ? 3 : q == 4 ? 2 : 0, deep = rc.deep[side]; const bool on = q < 3 ? q < rc.poor : q - 3 < rc.rich;
        if (side < 2) { a.i0 = a.i0 * deep / 14 + (side ? I0 + DGX : 0); a.i1 = a.i1 * deep / 14 + (side ? I0 + DGX : 0); a.j0 = a.j0 * GZ / 68; a.j1 = a.j1 * GZ / 68; }
        else if (side == 2) { a.i0 = I0 + a.i0 * DGX / 25; a.i1 = I0 + a.i1 * DGX / 25; a.j0 = a.j0 * deep / 14; a.j1 = a.j1 * deep / 14; }
        else { a.i0 += HC; a.i1 += HC; a.j0 = J0 + DGZ + a.j0 * deep / 14; a.j1 = J0 + DGZ + a.j1 * deep / 14; }
        if (!on || deep < 6 || a.i1 - a.i0 < 3 || a.j1 - a.j0 < 3) a.i0 = a.i1 = a.j0 = a.j1 = 0;
    }
}
static int quarterOf(int i, int j) { // -1: none. The edges are ragged
    for (int q = 0; q < QUARTERS; q++) { const Quarter& a = quarterAt(q); if (i < a.i0 || j < a.j0 || i >= a.i1 || j >= a.j1) continue; const bool rim = i == a.i0 || j == a.j0 || i == a.i1 - 1 || j == a.j1 - 1; return rim && hs3(i, j, 91) % 4 == 0 ? -1 : q; }
    return -1;
}
void doing(int kind, float x, float z, float yaw, float y = .25f) { const int i = ifloor(x / CELL), j = ifloor(z / CELL); if (i < 0 || j < 0 || i >= GX || j >= GZ) return; Act a = { kind, V(x, y, z), yaw, hs3(seed, ++salt, 61) }; act[j][i].push_back(a); }
u32 plain(vec3 c, int tag = 0, int worn = 0) { Look l = mk(c, c, c, c, 0, 0, T_PLAIN); l.k[LK_TAG] = tag; l.k[LK_WORN] = worn; return add(l); }
void block_(float x0, float y0, float z0, float x1, float y1, float z1, u32 look, u32 kind = K_SOLID) { solid(0, x0, y0, z0, x1, y1, z1, look, kind); }

// ---- poor
Look shabby(int s) {
    Look l = style(s, false); const vec3 g = lin(.52f, .48f, .43f); for (int k = 0; k < 3; k++) l.wall[k] = lerpf(l.wall[k], (&g.x)[k], .30f) * .86f, l.trim[k] *= .72f; l.wall[3] *= .8f; l.k[LK_TAG] = 165; l.k[LK_WORN] = 2 + ri(2);
    l.k[LK_MID] = s == S_PANEL ? l.k[LK_MID] : hit(.4f) ? T_LAUNDRY : T_SASH; if (s != S_PANEL) l.k[LK_PW] = 1; l.k[LK_ALT] = hit(.5f) ? T_BOARD : T_BROKEN; l.k[LK_ALTP] = 45 + ri(60); l.k[LK_G0] = hit(.45f) ? T_BARS : hit(.5f) ? T_SHOP_SHUT : T_STOOP; l.k[LK_GN] = 1; l.k[LK_GROW] = 1; l.k[LK_ROOF] = hit(.5f) ? R_VENT : R_HUT; l.k[LK_ROOFN] = 4 + ri(4); return l;
}
void mural(float x0, float y0, float z0, float x1, float y1, float z1) { block_(x0, y0, z0, x1, y1, z1, plain(lin(.62f, .58f, .52f), 1000 + ri(4), 1)); }
void rubbish(float x, float z, int n, float r) { for (int k = 0; k < n; k++) { const float a = x + r * (rn() * 2 - 1), b = z + r * (rn() * 2 - 1); place(hit(.75f) ? P_TRASH : hit(.6f) ? P_DUMPSTER : P_SOFA, a, .25f, b, rn() * 6); } }
void fenced(float x0, float z0, float x1, float z1) { for (float x = x0; x < x1 - 3; x += 4) for (int e = 0; e < 2; e++) if (hit(.86f)) place(P_FENCE, x + 2, .25f, e ? z1 : z0, 0); for (float z = z0; z < z1 - 3; z += 4) for (int e = 0; e < 2; e++) if (hit(.86f)) place(P_FENCE, e ? x1 : x0, .25f, z + 2, PI / 2); }
void crate(float x, float z, float yaw) { x = floorf(x * 4) / 4; z = floorf(z * 4) / 4; block_(x - .25f, .25f, z - .25f, x + .25f, .75f, z + .25f, plain(lin(.46f, .32f, .20f), 0, 1)); doing(A_SIT, x, z, yaw); } // somebody sits on it
void tenements(float X, float Z) {
    for (int q = 0; q < 2; q++) {
        bool gap = false; const float z = q ? Z + 60 : Z;
        for (float x = 0; x < 75;) {
            const float w = tmin(76 - x, 12.0f + 4 * ri(3)); if (w < 8) break;
            if (!gap && x > 0 && hit(.20f)) { gap = true; rubbish(X + x + w / 2, z + 8, 3, 4); if (hit(.5f)) place(P_WRECK, X + x + w / 2, .25f, z + 7, hit(.5f) ? 0 : 2.7f); else { place(P_BARREL, X + x + w / 2, .25f, z + 8, 0); doing(A_FIRE, X + x + w / 2, z + 8, 0); } x += w; continue; }
            static const int P[] = { S_WALKUP, S_BRICK, S_WALKUP, S_LOFT }; const int f = 3 + ri(4); const u32 l = add(shabby(P[ri(4)])); walls(0, X + x, z, w, 16, 0, f, l);
            if (gap && f > 3) mural(X + x - .25f, .25f, z + 2, X + x + 1, 12.25f, z + 14); // on the bare side of the next one. The wall stands a meter in
            gap = false; if (hit(.45f)) crate(X + x + w * .5f + 3, q ? z + 15.6f : z + .4f, q ? PI : 0); if (hit(.12f)) doing(A_SPRAY, X + x + w * .4f, q ? z - .1f : z + 16.1f, q ? PI : 0); x += w;
        }
    }
    for (int k = 0; k < 4; k++) if (hit(.7f)) place(P_LAUNDRY, X + 11 + 18 * k, .25f, Z + 26 + 20 * rn(), PI / 2);
    rubbish(X + 38, Z + 38, 5, 30); if (hit(.6f)) doing(A_KIDS, X + 38, Z + 38, 0); if (hit(.4f)) { place(P_SWING, X + 60, .25f, Z + 40, 0); doing(A_TALK, X + 54, Z + 36, 1); } if (hit(.4f)) place(P_WRECK, X + 14, .25f, Z + 44, 1.2f);
}
void projects(float X, float Z) { // two slabs, and between them the court
    Look l = shabby(S_PANEL); l.k[LK_ALT] = T_BALC_C; l.k[LK_ALTP] = 256 + 90; l.k[LK_G0] = T_BARS; const u32 L = add(l); const int f = 7 + ri(7); walls(0, X, Z, 76, 16, 0, f, L); walls(0, X, Z + 60, 76, 16, 0, f + ri(3), L);
    block_(X + 22, 0, Z + 30, X + 54, .5f, Z + 46, pave(7, 1), K_PAVE); place(P_HOOP, X + 22.8f, .5f, Z + 38, PI / 2); place(P_HOOP, X + 53.2f, .5f, Z + 38, -PI / 2); doing(A_BALL, X + 38, Z + 38, 0, .5f);
    fenced(X + 20, Z + 28, X + 56, Z + 48); for (int k = 0; k < 3; k++) place(P_BENCH, X + 28 + 10 * k, .25f, Z + 26.4f, PI), doing(A_SIT, X + 28 + 10 * k, Z + 26.4f, PI); place(P_SWING, X + 9, .25f, Z + 36, 0); doing(A_KIDS, X + 10, Z + 42, 0); doing(A_DANCE, X + 66, Z + 38, PI / 2); place(P_LAUNDRY, X + 66, .25f, Z + 24, 0); mural(X - .25f, 2, Z + 1.5f, X + 1, 15, Z + 14.5f); rubbish(X + 66, Z + 50, 3, 6);
}
void shacks(float X, float Z) { // everybody built their own
    static const float C[7][3] = { { .62f, .30f, .20f }, { .28f, .50f, .56f }, { .70f, .58f, .30f }, { .44f, .52f, .36f }, { .58f, .52f, .46f }, { .66f, .42f, .46f }, { .36f, .38f, .52f } }; u32 L[4], U[4], R[3];
    for (int k = 0; k < 4; k++) { const float* c = C[ri(7)]; const float* a = C[ri(7)]; const vec3 w = lin(c[0], c[1], c[2]), t = lin(.46f, .40f, .34f); Look l = mk(w, t, lin(a[0], a[1], a[2]), glassy(), .6f, .15f, T_TIN); l.k[LK_ALT] = T_TIN_B; l.k[LK_ALTP] = 40; l.k[LK_G0] = T_TIN; l.k[LK_GN] = 2; l.k[LK_GROW] = 1; l.k[LK_CORNER] = 1; l.k[LK_WORN] = 2; l.k[LK_TAG] = 45; L[k] = roofless(l); l = noStreet(l); l.k[LK_UNDER] = 0; U[k] = roofless(l); }
    R[0] = plain(lin(.50f, .34f, .26f)); R[1] = plain(lin(.56f, .57f, .57f)); R[2] = plain(lin(.34f, .44f, .50f)); const u32 blue = plain(lin(.14f, .34f, .62f)), tire = plain(lin(.08f, .08f, .08f)), wood = plain(lin(.42f, .30f, .20f));
    auto roof = [&](float x, float z, float w, float d, float y) { const u32 r = R[ri(3)]; const bool ax = hit(.5f); block_(x - .5f, y + .25f, z - .5f, x + w + .5f, y + .5f, z + d + .5f, r); if (ax) block_(x - .5f, y + .5f, z - .5f, x + w * .5f, y + .75f, z + d + .5f, r); else block_(x - .5f, y + .5f, z - .5f, x + w + .5f, y + .75f, z + d * .5f, r); if (hit(.35f)) block_(x + 2, y + .75f, z + 2, x + 3.5f, y + 2.5f, z + 3.5f, blue); else if (hit(.6f)) block_(x + 2, y + .75f, z + 2, x + 2.75f, y + 1, z + 2.75f, tire), block_(x + w - 2, y + .5f, z + d - 3, x + w - 1.25f, y + .75f, z + d - 2.25f, tire); if (hit(.4f)) place(P_DISH, x + w - 1.2f, y + .5f, z + 1.2f, rn() * 6); };
    for (int r = 0; r < 5; r++) for (int k = 0; k < 5; k++) {
        if (hit(.12f) || (r == 2 && k == 2)) { if (hit(.5f)) rubbish(X + 8 + 15 * k, Z + 8 + 15 * r, 2, 2); continue; }
        const bool turn = hit(.5f); const float w = turn ? 8.f : 12.f, d = turn ? 12.f : 8.f, x = X + 1 + 15 * k + ri(turn ? 5 : 2), z = Z + 1 + 15 * r + ri(turn ? 2 : 5); walls(0, x, z, w, d, 0, 1, L[ri(4)]); float y = 4, rx = x, rz = z, rw = w, rd = d;
        if (hit(.45f)) { rx += ri(3) - 1; rz += ri(3) - 1; if (hit(.4f)) rw = rd = 8; walls(0, rx, rz, rw, rd, 1, 2, U[ri(4)]); y = 8; if (rw * rd < w * d) block_(x, 4.25f, z, x + w, 4.5f, z + d, R[ri(3)]); if (hit(.35f)) { rx += ri(3) - 1; rz += ri(3) - 1; walls(0, rx, rz, 8, 8, 2, 3, U[ri(4)]); rw = rd = 8; y = 12; } }
        roof(rx, rz, rw, rd, y); if (hit(.3f)) for (int s = 0; s < 8; s++) block_(x + w, .25f + .5f * s, z + 1 + .5f * s, x + w + 1, .5f + .5f * s, z + 1.75f + .5f * s, wood); // steps up the side
        if (hit(.3f)) crate(x + w * .5f + 2, z + .25f, 0); if (hit(.2f)) doing(A_TALK, x + w * .5f, z + d + 1.3f, 0);
    }
    place(P_BARREL, X + 38, .25f, Z + 38, 0); doing(A_FIRE, X + 38, Z + 38, 0); doing(A_KIDS, X + 38, Z + 33, 1); for (int k = 0; k < 3; k++) place(P_LAUNDRY, X + 14 + 23 * k, .25f, Z + 14.6f + 30 * (k & 1), 0); if (hit(.5f)) doing(A_MUSIC, X + 34, Z + 41, 2);
}
void vacant(float X, float Z) { // where a house was
    fenced(X + 1, Z + 1, X + 73, Z + 73); const u32 r[3] = { plain(lin(.50f, .47f, .43f)), plain(lin(.50f, .30f, .24f)), plain(lin(.38f, .36f, .33f)) };
    for (int k = 0; k < 34; k++) { const float a = X + 14 + 40 * rn() * rn(), b = Z + 16 + 34 * rn(), s = .5f + 2 * rn() * rn(); block_(a, .25f, b, a + s * 1.4f, .25f + s * .7f, b + s, r[ri(3)]); } for (int k = 0; k < 5; k++) block_(X + 12 + 9 * k, .25f, Z + 12, X + 14 + 8 * k + 5, 1 + 3 * rn(), Z + 12.75f, plain(lin(.52f, .32f, .25f), 200, 3)); // a wall that still stands
    place(P_WRECK, X + 58, .25f, Z + 22, .7f); if (hit(.6f)) place(P_WRECK, X + 62, .25f, Z + 34, 2.2f); place(P_SOFA, X + 50, .25f, Z + 53.2f, 0); doing(A_SIT, X + 49.6f, Z + 53.1f, 0); place(P_BARREL, X + 50, .25f, Z + 50, 0); doing(A_FIRE, X + 50, Z + 50, 0); rubbish(X + 30, Z + 58, 5, 9); for (int k = 0; k < 4; k++) place(P_TREE + ri(3), X + 6 + 64 * rn(), .25f, Z + 60 + 10 * rn(), rn() * 6);
    { const u32 post = plain(lin(.36f, .37f, .38f)); block_(X + 28, 0, Z + 68, X + 28.75f, 6, Z + 68.75f, post); block_(X + 40, 0, Z + 68, X + 40.75f, 6, Z + 68.75f, post); block_(X + 28, 5.5f, Z + 68.75f, X + 40.75f, 6, Z + 69.25f, post); mural(X + 28.25f, 6, Z + 68.5f, X + 40.25f, 18, Z + 69); } // a billboard. No one rents it any more
}
void trailers(float X, float Z) {
    for (int r = 0; r < 2; r++) for (int k = 0; k < 5; k++) {
        if (hit(.1f)) { place(P_WRECK, X + 9 + 15 * k, .25f, Z + 18 + 38 * r, .4f); continue; } static const float C[5][3] = { { .84f, .82f, .76f }, { .62f, .72f, .74f }, { .78f, .70f, .54f }, { .72f, .76f, .66f }, { .80f, .66f, .62f } }; const float* c = C[ri(5)]; const u32 b = plain(lin(c[0], c[1], c[2]), 40, 2), s = plain(accent()), dark = plain(lin(.10f, .13f, .16f)), warm = glow(.80f, .52f, .26f), grey = plain(lin(.44f, .43f, .42f));
        const float x = X + 5 + 15 * k, z = Z + 8 + 36 * r + ri(4); block_(x, .75f, z, x + 3.75f, 3.75f, z + 13, b); block_(x - .25f, 3.75f, z - .25f, x + 4, 4, z + 13.25f, grey); block_(x + 3.75f, 1.25f, z, x + 4, 1.75f, z + 5, s); block_(x + 3.75f, 1.25f, z + 6.25f, x + 4, 1.75f, z + 13, s); for (float w : { 1.5f, 8.5f }) block_(x + 3.75f, 2.25f, z + w, x + 4, 3.25f, z + w + 2, hit(.5f) ? warm : dark); block_(x + 3.75f, 1, z + 5, x + 4, 3.25f, z + 6.25f, dark);
        for (float w : { 2.f, 9.5f }) block_(x + .25f, .25f, z + w, x + 3.5f, .75f, z + w + 1, dark); block_(x + 4, .25f, z + 5, x + 5, .75f, z + 6.25f, grey); block_(x + 4, 3.25f, z + 1, x + 7, 3.5f, z + 5, s); block_(x + 6.75f, .25f, z + 1, x + 7, 3.25f, z + 1.25f, grey); block_(x + 6.75f, .25f, z + 4.75f, x + 7, 3.25f, z + 5, grey); place(P_LOUNGER, x + 5.6f, .25f, z + 3, PI / 2); if (hit(.6f)) doing(A_SUN, x + 5.6f, z + 3, PI / 2); if (hit(.5f)) place(P_DISH, x + 1.5f, 4, z + 2, 2); if (hit(.4f)) { Drive v = { V(x + 7.6f, .25f, z + 10), 0, 2 }; drive.push_back(v); }
    }
    for (int k = 0; k < 3; k++) place(P_LAUNDRY, X + 16 + 22 * k, .25f, Z + 38, 0); doing(A_KIDS, X + 52, Z + 34, 0); doing(A_TALK, X + 28, Z + 35, 0); rubbish(X + 70, Z + 38, 3, 3);
}
void cornerShops(float X, float Z) {
    static const char* const W[] = { "PAWN", "CASH", "LAUNDRY", "BAIL", "TIRES", "LIQUOR", "CHICKEN", "PHONES" }; Look l = shabby(S_BRICK); l.k[LK_G0] = T_SHOP; l.k[LK_GN] = 4; l.k[LK_MID] = l.k[LK_ALT] = l.k[LK_TOP] = T_BARS; l.k[LK_ROOF] = R_AC; walls(0, X, Z, 76, 20, 0, 1, add(l)); const u32 metal = plain(lin(.36f, .37f, .38f));
    const u32 g[3] = { glow(1, .25f, .18f), glow(.2f, .8f, 1), glow(1, .72f, .2f) }; const int s0 = ri(8); for (int k = 0; k < 3; k++) { const char* s = W[(s0 + k * 3) % 8]; const float w = textW(s) * .25f, x = X + 13 + 25 * k; letters(0, s, floorf((x - w / 2) * 4) / 4, 5.75f, Z + 18.5f, .25f, true, .25f, g[k]); block_(floorf(x - w / 2), 5.5f, Z + 18.25f, floorf(x + w / 2) + 1, 8.25f, Z + 18.5f, metal); block_(floorf(x), 4, Z + 17.5f, floorf(x) + .5f, 5.5f, Z + 18.25f, metal); }
    for (int k = 0; k < 6; k++) if (hit(.7f)) { Drive v = { V(X + 8 + 12 * k, .25f, Z + 27), PI, 2 }; drive.push_back(v); } doing(A_DANCE, X + 38, Z + 36, PI); doing(A_TALK, X + 20, Z + 22, 0); place(P_CART, X + 62, .25f, Z + 40, 0); doing(A_VEND, X + 62, Z + 40, 0); for (int k = 0; k < 3; k++) walls(0, X + 26 * k, Z + 56, 24, 20, 0, 2 + ri(4), add(shabby(k & 1 ? S_WALKUP : S_BRICK))); rubbish(X + 50, Z + 50, 3, 5);
}
void poor(int i, int j, int q) {
    const float X = i * CELL + 10.0f, Z = j * CELL + 10.0f, h = rn() + (q == 1 ? -.45f : 0); layer[j][i] = G_POOR;
    if (h < .13f) shacks(X, Z); else if (h < .56f) tenements(X, Z); else if (h < .70f) projects(X, Z); else if (h < .78f) vacant(X, Z); else if (h < .88f) trailers(X, Z); else cornerShops(X, Z);
}
void market(int i, int j) { // below the interstate it never rains
    const float X = i * CELL, Z = j * CELL; for (int s = 0; s < 2; s++) for (int k = 0; k < 9; k++) { if (hit(.2f)) continue; const float z = Z + 15 + 8.0f * k, x = X + (s ? 62.5f : 33.5f); place(P_STALL, x, .25f, z, s ? -PI / 2 : PI / 2, brightRgb()); doing(A_VEND, x, z, s ? -PI / 2 : PI / 2); }
    doing(A_SKATE, X + 48, Z + 48, 0); doing(A_DANCE, X + 45, Z + 30, 0); doing(A_MUSIC, X + 51, Z + 70, PI); place(P_BARREL, X + 48, .25f, Z + 82, 0); doing(A_FIRE, X + 48, Z + 82, 0); if (hit(.6f)) doing(A_SPRAY, X + 41, Z + 22.8f, PI);
}
u32 brightRgb() { static const u32 C[] = { 0xe04a30, 0xf0b030, 0x3a9ad0, 0x48a850, 0xd0509a, 0xf0ece0 }; return C[ri(6)]; }

// ---- rich
Look palace(vec3 stone, int ground) { Look l = mk(stone, stone * 1.12f, lin(.16f, .28f, .24f), lin(.34f, .40f, .42f), .6f, .55f, T_PILA); l.k[LK_ALT] = T_PILA_B; l.k[LK_ALTP] = 60; l.k[LK_TOP] = T_CORNICE; l.k[LK_G0] = ground; l.k[LK_GN] = 1; l.k[LK_GROW] = 1; l.k[LK_CORNER] = 3; l.k[LK_CORNERD] = 2; l.k[LK_ROOF] = R_GREEN; l.k[LK_ROOFN] = 3; return l; }
vec3 stone() { static const float P[4][3] = { { .90f, .86f, .77f }, { .86f, .80f, .70f }, { .91f, .89f, .85f }, { .82f, .76f, .70f } }; const float* p = P[ri(4)]; return lin(p[0], p[1], p[2]); }
void hedge(float x0, float z0, float x1, float z1, float h = 1.75f) { static const float G[3] = { .20f, .34f, .14f }; block_(x0, .25f, z0, x1, h, z1, plain(lin(G[0], G[1], G[2]) * (.85f + .3f * rn()))); }
void pool(float x0, float z0, float x1, float z1, float y = 0) { const u32 rim = plain(lin(.90f, .88f, .82f)), water = glow(.05f, .30f, .38f); block_(x0 - 1, y, z0 - 1, x1 + 1, y + .5f, z0, rim); block_(x0 - 1, y, z1, x1 + 1, y + .5f, z1 + 1, rim); block_(x0 - 1, y, z0, x0, y + .5f, z1, rim); block_(x1, y, z0, x1 + 1, y + .5f, z1, rim); block_(x0, y, z0, x1, y + .375f, z1, water, K_GLOW); }
void villa(float X, float Z, bool south) { // X, Z: the corner of a lot of 37 x 76. The street is north of it, or south
    auto zz = [&](float a, float b, float& z0, float& z1) { z0 = south ? Z + 76 - b : Z + a; z1 = south ? Z + 76 - a : Z + b; }; auto box_ = [&](float x0, float y0, float a, float x1, float y1, float b, u32 l, u32 k = K_SOLID) { float z0, z1; zz(a, b, z0, z1); block_(X + x0, y0, z0, X + x1, y1, z1, l, k); }; auto at = [&](float a) { return south ? Z + 76 - a : Z + a; }; const float front = south ? PI : 0;
    const vec3 st = stone(); const u32 s = plain(st), lamp = glow(1, .80f, .5f), white = plain(lin(.90f, .89f, .86f)); float z0, z1;
    zz(1, 2, z0, z1); hedge(X, z0, X + 13, z1); hedge(X + 21, z0, X + 37, z1); zz(2, 76, z0, z1); hedge(X, z0, X + 1, z1); hedge(X + 36, z0, X + 37, z1); zz(75, 76, z0, z1); hedge(X + 1, z0, X + 36, z1); for (float x : { 13.f, 20.f }) box_(x, 0, 1, x + 1, 2.5f, 2, s), box_(x + .25f, 2.5f, 1.25f, x + .75f, 3, 1.75f, lamp, K_GLOW); // hedges, and a gate between two lamps
    for (int k = 0; k < 4; k++) for (float x : { 11.f, 23.f }) place(P_TREE_B, X + x, .25f, at(6 + 6.0f * k), k, 0xe0f0d0);
    if (hit(.5f)) { // white boxes, pushed in and pulled out
        Look l = style(hit(.5f) ? S_SLAT : S_CURTAIN, false); const vec3 w = lin(.90f, .89f, .86f); for (int k = 0; k < 3; k++) l.wall[k] = l.trim[k] = (&w.x)[k]; l = noStreet(l); l.k[LK_BANDN] = 0; l.k[LK_TAG] = 0; l.k[LK_ROOF] = R_GREEN; l.k[LK_ROOFN] = 2; l.k[LK_PARAPET] = 2; const u32 L = add(l); l.k[LK_UNDER] = 1; const u32 U = add(l); zz(32, 48, z0, z1); walls(0, X + 6, z0, 24, 16, 0, 1, L); zz(28, 44, z0, z1); walls(0, X + 10, z0, 20, 16, 1, 2, U); if (hit(.5f)) zz(36, 48, z0, z1), walls(0, X + 6, z0, 12, 12, 2, 3, U); box_(29, 0, 28, 30, 4, 29, white);
    } else { // columns, and a roof that can be seen from afar
        Look l = palace(st, T_GRAND); l.k[LK_TOP] = T_PILA; const u32 L = roofless(l), tile = plain(hit(.5f) ? lin(.30f, .36f, .38f) : lin(.46f, .26f, .20f)); zz(32, 48, z0, z1); walls(0, X + 6, z0, 24, 16, 0, 2, L); for (int k = 0; k < 5; k++) block_(X + 5.25f + k * 1.5f, 8 + k * .75f, z0 - .75f + k * 1.5f, X + 30.75f - k * 1.5f, 8.75f + k * .75f, z1 + .75f - k * 1.5f, tile); for (int k = 0; k < 4; k++) box_(12.f + 3.75f * k, .25f, 28.5f, 12.75f + 3.75f * k, 7.5f, 29.25f, s); box_(11.5f, 7.5f, 28, 24.5f, 8.25f, 33, s); box_(12, 0, 28, 24, .5f, 33, s); box_(26, 8, 40, 27.5f, 13, 41.5f, s);
    }
    zz(54, 61, z0, z1); pool(X + 10, z0, X + 26, z1); if (hit(.7f)) doing(A_SWIM, X + 18, (z0 + z1) / 2, 0, .375f); for (int k = 0; k < 3; k++) { place(P_LOUNGER, X + 12 + 4 * k, .25f, at(65), front); if (hit(.4f)) doing(A_SUN, X + 12 + 4 * k, at(65), front); } place(P_PARASOL, X + 27, .25f, at(67), 0, 0xf0ece0); if (hit(.5f)) doing(A_TALK, X + 24, at(51), 0);
    place(P_URN, X + 13, .25f, at(27), 0); place(P_URN, X + 21.5f, .25f, at(27), 0); if (hit(.4f)) place(P_STATUE, X + 28, .25f, at(12), front); else if (hit(.4f)) place(P_FOUNTAIN, X + 29, .25f, at(14), 0); for (int k = 0; k < 4; k++) place(P_TREE + 2 * ri(2), X + 4 + 29 * (k & 1), .25f, at(k & 2 ? 70.f : 22.f), k); Drive v = { V(X + 17, .25f, at(12)), front, hit(.65f) ? 0 : 1 }; drive.push_back(v); if (hit(.4f)) { v.p.z = at(20); v.kind ^= 1; drive.push_back(v); } if (hit(.3f)) doing(A_DOG, X + 17, at(26), front);
}
void row(float X, float Z) { // town houses, all of one piece
    const vec3 st = stone(); const int f = 4 + ri(2); Look l = palace(st, T_GRAND); for (int q = 0; q < 2; q++) { const float z = q ? Z + 58 : Z + 2; for (int k = 0; k < 6; k++) { const float x = X + 2 + 12.0f * k; walls(0, x, z, 12, 16, 0, f + (k == 0 || k == 5), add(l)); const float e = q ? z + 16.75f : z - 1; place(P_URN, x + 1.5f, .25f, e, 0); place(P_URN, x + 10, .25f, e, 0); if (hit(.3f)) doing(A_DOORMAN, x + 6, e, q ? PI : 0); } }
    hedge(X + 6, Z + 24, X + 34, Z + 24.75f, 1.25f); hedge(X + 42, Z + 24, X + 70, Z + 24.75f, 1.25f); hedge(X + 6, Z + 51, X + 34, Z + 51.75f, 1.25f); hedge(X + 42, Z + 51, X + 70, Z + 51.75f, 1.25f); for (int k = 0; k < 8; k++) place(P_TREE + 2 * (k & 1), X + 10 + 8 * k, .25f, Z + (k & 1 ? 46 : 30), k); place(P_FOUNTAIN, X + 38, .25f, Z + 38, 0); for (int k = 0; k < 2; k++) place(P_BENCH, X + 30 + 16 * k, .25f, Z + 38, k ? -PI / 2 : PI / 2), doing(A_SIT, X + 30 + 16 * k, Z + 38, k ? -PI / 2 : PI / 2); if (hit(.5f)) doing(A_MUSIC, X + 38, Z + 45.5f, PI);
}
void privateGarden(float X, float Z) {
    for (int e = 0; e < 2; e++) { const float z = e ? Z + 74 : Z + 1, x = e ? X + 74 : X + 1; hedge(X + 1, z, X + 34, z + 1); hedge(X + 42, z, X + 75, z + 1); hedge(x, Z + 2, x + 1, Z + 34); hedge(x, Z + 42, x + 1, Z + 74); for (float g : { 33.f, 42.f }) { place(P_URN, X + g + .5f, .25f, e ? Z + 72.6f : Z + 3.4f, 0); } }
    place(P_FOUNTAIN, X + 38, .25f, Z + 38, 0); for (int k = 0; k < 4; k++) { const float a = X + (k & 1 ? 56 : 20), b = Z + (k & 2 ? 56 : 20); hedge(a - 9, b - 9, a + 9, b - 8, 1); hedge(a - 9, b + 8, a + 9, b + 9, 1); hedge(a - 9, b - 8, a - 8, b + 8, 1); hedge(a + 8, b - 8, a + 9, b + 8, 1); if (k == 0 || k == 3) place(P_STATUE, a, .25f, b, k ? PI : 0); else place(P_TREE, a, .25f, b, k); for (int c = 0; c < 4; c++) place(P_PLANTER, a + (c & 1 ? 4 : -4), .25f, b + (c & 2 ? 4 : -4), c); place(P_BENCH, X + (k & 1 ? 45 : 31), .25f, Z + (k & 2 ? 45 : 31), k < 2 ? PI : 0); if (hit(.7f)) doing(A_SIT, X + (k & 1 ? 45 : 31), Z + (k & 2 ? 45 : 31), k < 2 ? PI : 0); }
    for (int k = 0; k < 10; k++) place(P_TREE + ri(3), X + 5 + 7.2f * k, .25f, Z + (k & 1 ? 6 : 70), k); doing(A_MUSIC, X + 38, Z + 52, PI); doing(A_PIGEONS, X + 38, Z + 30, 0); doing(A_JOG, X + 38, Z + 38, 0); door(X + 38, Z + 48);
}
void residence(float X, float Z) { // flats, with a pool on the roof and somebody who opens the door
    static const int P[] = { S_SCALLOP, S_GREENW, S_GARDEN, S_SLAT }; const int s = P[ri(4)], f = 9 + ri(9); Look l = style(s, false); l.k[LK_G0] = T_LOBBY; l.k[LK_GN] = 2; l.k[LK_GROW] = 2; l.k[LK_TAG] = 0; Look t = l; t.k[LK_ROOFN] = 1000; t.k[LK_PARAPET] = 2; const int b = newBld(X + 12, Z + 12, X + 64, Z + 44, f, 0, ""); walls(b, X + 12, Z + 12, 52, 32, 0, f, add(t));
    { const float y = f * 4.0f; const u32 rim = plain(lin(.9f, .88f, .82f)), water = glow(.05f, .30f, .38f); solid(b, X + 22, y + .25f, Z + 20, X + 54, y + 1, Z + 36, rim); solid(b, X + 24, y + 1, Z + 22, X + 52, y + 1.125f, Z + 34, water, K_GLOW); for (int k = 0; k < 5; k++) place(P_LOUNGER, X + 26 + 6 * k, y + .25f, Z + 39, PI, 0xffffff, b); place(P_PARASOL, X + 17.5f, y + .25f, Z + 28, 0, 0xf0ece0, b); }
    for (int k = 0; k < 6; k++) place(P_TREE + ri(3), X + 6 + 12 * k, .25f, Z + 5, k), place(P_URN, X + 16 + 9 * k, .25f, Z + 9.5f, 0); pool(X + 24, Z + 52, X + 52, Z + 60); doing(A_SWIM, X + 38, Z + 56, 0, .375f); for (int k = 0; k < 4; k++) { place(P_LOUNGER, X + 27 + 7 * k, .25f, Z + 64, 0); if (hit(.5f)) doing(A_SUN, X + 27 + 7 * k, Z + 64, 0); } hedge(X + 8, Z + 70, X + 68, Z + 71); hedge(X + 8, Z + 46, X + 9, Z + 70); hedge(X + 67, Z + 46, X + 68, Z + 70); doing(A_DOORMAN, X + 42, Z + 11, 0); Drive v = { V(X + 30, .25f, Z + 6.4f), PI / 2, 1 }; drive.push_back(v);
}
void boutiques(float X, float Z) {
    static const char* const W[] = { "ORO", "MAISON", "SILK", "OPAL", "VELVET", "CLARET", "PEARL", "NOIR" }; const u32 gold = glow(.62f, .44f, .14f); int n = ri(8);
    for (int q = 0; q < 2; q++) for (int k = 0; k < 3; k++) { const float x = X + 26 * k, w = 24, z = q ? Z + 54 : Z; const int f = 3 + ri(4); Look l = palace(stone(), T_BOUT); const float dark = hit(.25f) ? .16f : 1; for (int e = 0; e < 3; e++) l.wall[e] *= dark; walls(0, x, z, w, 22, 0, f, add(l)); const char* s = W[n++ % 8]; letters(0, s, floorf((x + w / 2 - textW(s) * .125f) * 4) / 4, 4.75f, q ? z + 21.5f : z + .25f, .25f, true, .25f, gold, !q); const float e = q ? z + 23 : z - 1; place(P_URN, x + 3, .25f, e, 0); place(P_URN, x + 20, .25f, e, 0); if (hit(.4f)) doing(A_DOORMAN, x + 8, e, q ? PI : 0); if (hit(.5f)) doing(A_TALK, x + 15, e, 0); }
    for (int k = 0; k < 5; k++) { const float x = X + 10 + 14 * k, z = Z + (k & 1 ? 42 : 34); place(P_PARASOL, x, .25f, z, 0, k & 1 ? 0xf0ece0 : 0x2a6a58); for (int c = 0; c < 3; c++) if (hit(.65f)) { const float a = c * PI / 2; doing(A_SIT, x + sinf(a) * 1.05f, z - cosf(a) * 1.05f, a + PI); } } place(P_FOUNTAIN, X + 38, .25f, Z + 28.6f, 0); doing(A_MUSIC, X + 48, Z + 48, PI); doing(A_PIGEONS, X + 30, Z + 46, 0); for (int k = 0; k < 4; k++) place(P_TREE_B, X + 4 + 22.6f * k, .25f, Z + 38, k);
}
void grandHotel(float X, float Z) {
    const int f = 10 + ri(6); const vec3 st = stone(); Look l = palace(st, T_GRAND); l.k[LK_BAND] = T_CORNICE; l.k[LK_BANDN] = 5; const u32 L = add(l), T = add(noStreet(l)), gold = glow(.75f, .52f, .16f), red = plain(lin(.60f, .10f, .12f)), brass = plain(lin(.70f, .54f, .24f)); const int b = newBld(X, Z + 24, X + 76, Z + 76, f, 0, "THE GRAND"); walls(b, X, Z + 24, 76, 20, 0, f, L); walls(b, X, Z + 44, 20, 32, 0, f - 2, L); walls(b, X + 56, Z + 44, 20, 32, 0, f - 2, L); walls(b, X + 28, Z + 26, 20, 16, f, f + 3, T);
    letters(b, "THE GRAND", X + 38 - textW("THE GRAND") * .5f, f * 4 - 10.0f, Z + 24, 1, true, .5f, gold, true); block_(X + 30, 4, Z + 17, X + 46, 4.5f, Z + 25, red); for (float x : { 30.f, 45.5f }) block_(X + x, 0, Z + 17, X + x + .5f, 4, Z + 17.5f, brass); block_(X + 34, 0, Z + 14, X + 42, .375f, Z + 25, red); // a canopy, and a carpet all the way to the curb
    for (int k = 0; k < 2; k++) { place(P_FOUNTAIN, X + 14 + 48 * k, .25f, Z + 10, 0); doing(A_DOORMAN, X + 33 + 10 * k, Z + 22.6f, 0); for (int e = 0; e < 3; e++) place(P_URN, X + 26 + 24 * k, .25f, Z + 8 + 6 * e, 0); } for (int k = 0; k < 3; k++) { Drive v = { V(X + 24 + 13 * k, .25f, Z + 3), PI / 2, k == 1 ? 0 : 1 }; drive.push_back(v); } pool(X + 28, Z + 52, X + 48, Z + 66); doing(A_SWIM, X + 38, Z + 59, 0, .375f); for (int k = 0; k < 4; k++) place(P_LOUNGER, X + 29 + 5.6f * k, .25f, Z + 70, 0), doing(A_SUN, X + 29 + 5.6f * k, Z + 70, 0);
}
void rich(int i, int j, int q) {
    const float X = i * CELL + 10.0f, Z = j * CELL + 10.0f, h = rn(); layer[j][i] = q == 4 ? G_STONE : G_RICH;
    if (q == 3) { if (h < .80f) for (int k = 0; k < 2; k++) villa(X + 39 * k, Z, hit(.5f)); else if (h < .91f) privateGarden(X, Z); else residence(X, Z); }
    else if (q == 4) { if (h < .58f) boutiques(X, Z); else if (h < .74f) grandHotel(X, Z); else if (h < .90f) residence(X, Z); else privateGarden(X, Z); }
    else { if (h < .66f) row(X, Z); else if (h < .86f) privateGarden(X, Z); else residence(X, Z); }
}
void quarter(int i, int j, int q) { if (quarterAt(q).rich) rich(i, j, q); else poor(i, j, q); }

// ---- a gate over the street, with the name on both sides. y above the trucks
struct Gateway { vec3 p; int q; }; std::vector<Gateway> gateway;
void gateways() {
    gateway.clear();
    for (int q = 0; q < QUARTERS; q++) for (int e = 0; e < 2; e++) {
        const Quarter& a = quarterAt(q); const int j = e ? a.j1 : a.j0; int n = 0; if (j <= 0 || j >= GZ) continue;
        for (int k = 0; k < a.i1 - a.i0 && n < 2; k++) {
            const int i = (a.i0 + a.i1) / 2 + (k & 1 ? 1 : -1) * ((k + 1) / 2); if (i <= 0 || i >= GX || i == IW || i == IE || i == HC || i == HC + 1 || !open(true, i, j) || !open(true, i, j - 1) || own[j - (e ? 1 : 0)][i] != -1) continue;
            const float x = i * CELL, z = e ? j * CELL - 24.0f : j * CELL + 24.0f, w = floorf(tmax(textW(a.a), textW(a.b)) * .125f) + 2; const u32 post = a.rich ? plain(stone()) : plain(lin(.46f, .30f, .22f), 0, 3), board = a.rich ? plain(lin(.10f, .20f, .17f)) : plain(lin(.30f, .31f, .32f), 0, 3), ink = a.rich ? glow(.80f, .56f, .18f) : glow(q == 0 ? .95f : q == 1 ? .95f : .2f, q == 0 ? .30f : q == 1 ? .62f : .75f, q == 0 ? .16f : q == 1 ? .12f : .85f);
            for (int s = 0; s < 2; s++) { const float c = s ? x + 8.75f : x - 9.5f; block_(c, 0, z - .5f, c + .75f, 13.5f, z + .25f, post); if (a.rich) block_(c - .25f, 0, z - .75f, c + 1, 1.5f, z + .5f, post), block_(c - .25f, 13.5f, z - .75f, c + 1, 14.25f, z + .5f, post); } block_(x - 9.5f, 6.25f, z - .5f, x + 9.5f, 6.75f, z + .25f, post); block_(x - w, 6.75f, z - .25f, x + w, 13, z, board); if (a.rich) block_(x - 9.5f, 13, z - .5f, x + 9.5f, 13.5f, z + .25f, post);
            for (int s = 0; s < 2; s++) { letters(0, a.a, floorf((x - textW(a.a) * .125f) * 4) / 4, 10.25f, s ? z : z - .5f, .25f, true, .25f, ink, !s); letters(0, a.b, floorf((x - textW(a.b) * .125f) * 4) / 4, 7.25f, s ? z : z - .5f, .25f, true, .25f, ink, !s); }
            Gateway g = { V(x, 9, z), q }; gateway.push_back(g); n++;
        }
    }
    const Quarter& u = quarterAt(2); for (int j = u.j0; j < u.j1; j++) if (own[j][HC] == -2 && open(false, HC, j)) market(HC, j);
}
void settle() { // nobody sits in a wall
    for (auto& r : act) for (auto& a : r) a.erase(std::remove_if(a.begin(), a.end(), [&](const Act& q) { if (q.kind == A_SWIM) return false; const float y = q.kind == A_SIT ? 1.1f : .7f; return solidAt(q.p + V(0, y, 0)) || solidAt(q.p + V(0, 1.6f, 0)) || !solidAt(q.p - V(0, .12f, 0)); }), a.end());
    drive.erase(std::remove_if(drive.begin(), drive.end(), [&](const Drive& d) { const vec3 f = dirFrom(d.yaw, 0); for (float s : { -2.2f, 0.f, 2.2f }) for (float w : { -.8f, .8f }) if (solidAt(d.p + V(0, .8f, 0) + f * s + cross(f, UP) * w)) return true; return false; }), drive.end());
}
