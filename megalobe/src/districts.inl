// districts.inl - part of struct City (city.h includes it inside the struct): everything that is not downtown. Four districts around it,
// each with as many big buildings as downtown but one size smaller, and with low ones that are very wide; the roads above the roads;
// the skyport that hangs between the three ultrascrapers; and the airport.

// ---- roads up in the air. az: runs along z. c: its middle, half: half its width, a to b: from where to where
typedef std::vector<std::pair<float, float>> Gaps;
u32 conc = 0, paved[8][2];
u32 pave(int type, int axis) { // type: 0 two ways, 1 a ramp, 2 a runway, 3 an apron, 4 rails, 5 the interstate, 6 a taxiway
    if (!paved[type][axis]) { Look l = mk(type == 3 ? lin(.60f, .60f, .58f) : type == 4 ? lin(.52f, .52f, .52f) : lin(.40f, .40f, .41f), lin(.6f, .6f, .58f), accent(), glassy(), 0, 0, T_PLAIN); l.k[0] = type; l.k[1] = axis; paved[type][axis] = add(l); }
    return paved[type][axis];
}
void bar(bool az, float c0, float c1, float a, float b, float y0, float y1, u32 look, u32 kind = K_SOLID) { if (az) solid(0, c0, y0, a, c1, y1, b, look, kind); else solid(0, a, y0, c0, b, y1, c1, look, kind); }
void barrier(bool az, float c, float a, float b, float y, Gaps g) { // left out where something joins
    std::sort(g.begin(), g.end());
    float s = a;
    for (auto& q : g) { if (q.first > s) bar(az, c, c + .5f, s, tmin(b, q.first), y, y + 1, conc); s = tmax(s, q.second); }
    if (s < b) bar(az, c, c + .5f, s, b, y, y + 1, conc);
}
void deck(bool az, float c, float half, float a, float b, float y, u32 look, const Gaps& lo = Gaps(), const Gaps& hi = Gaps(), bool shutA = false, bool shutB = false) { // lo: gaps on the west or north side
    bar(az, c - half, c + half, a, b, y - 1.25f, y, look, K_PAVE);
    barrier(az, c - half, a, b, y, lo); barrier(az, c + half - .5f, a, b, y, hi);
    if (shutA) bar(az, c - half, c + half, a, a + .5f, y, y + 1, conc);
    if (shutB) bar(az, c - half, c + half, b - .5f, b, y, y + 1, conc);
}
void slope(bool az, float c, float half, float a, float b, float ya, float yb, u32 look, bool rail = true) { // in steps of one voxel
    const int n = tmax(1, (int)(fabsf(yb - ya) * 4 + .5f));
    auto H = [&](int k) { return yb > ya ? ya + .25f * (k + 1) : ya - .25f * k; };
    for (int k = 0; k < n; k++) bar(az, c - half, c + half, a + (b - a) * k / n, a + (b - a) * (k + 1) / n, tmax(0.0f, H(k) - 1.5f), H(k), look, K_PAVE);
    if (rail) for (int k = 0; k < n; k++) { const int e = k + 1; const float h0 = tmin(H(k), H(e - 1)), h1 = tmax(H(k), H(e - 1)) + 1; for (int s = 0; s < 2; s++) bar(az, s ? c + half - .5f : c - half, s ? c + half : c - half + .5f, a + (b - a) * k / n, a + (b - a) * e / n, tmax(0.0f, h0 - .5f), h1, conc); }
}
void piers(bool az, float c, float half, float a, float b, float y0, float y, float no0 = 1, float no1 = 0) { // from y0 to the deck at y, never on a crossing, nor between no0 and no1
    for (float s = floorf(a / 48) * 48 + 24; s < b; s += 48) {
        if (s < a + 2 || (s > no0 && s < no1)) continue;
        for (int k = 0; k < 2; k++) { const float q = k ? c + half - 1.75f : c - half + .25f; bar(az, q, q + 1.5f, s - .75f, s + .75f, y0, y - 2.25f, conc); }
        bar(az, c - half + .25f, c + half - .25f, s - 1, s + 1, y - 2.25f, y - 1.25f, conc);
    }
}
struct Route { std::vector<vec3> p; int lanes; float first, v; int cars; }; // who drives here: traffic.h. first: the middle of the innermost lane
std::vector<Route> route;
int ninI = 0, ninJ = 0, shI = 0, shJ = 0; // where the other two ultrascrapers stand
std::vector<u8> resV, resH; // streets with a road above them: nobody builds across
u32 ids = 100;
bool keepV(int i, int j) const { return i >= 0 && j >= 0 && i <= GX && j < GZ && resV[j * (GX + 1) + i]; }
bool keepH(int i, int j) const { return i >= 0 && j >= 0 && i < GX && j <= GZ && resH[j * GX + i]; }
bool fits(int i, int j, int w, int d) const {
    if (i < 0 || j < 0 || i + w > GX || j + d > GZ) return false;
    for (int b = j; b < j + d; b++) for (int a = i; a < i + w; a++) if (own[b][a] != -1 || (a > i && keepV(a, b)) || (b > j && keepH(a, b))) return false;
    return true;
}
void reserve() {
    resV.assign((GX + 1) * GZ, 0); resH.assign(GX * (GZ + 1), 0);
    for (int j = 0; j < GZ; j++) resV[j * (GX + 1) + IW] = resV[j * (GX + 1) + IE] = 1;
    for (int r : { JX, JN, JS }) for (int i = 0; i < GX && r >= 0; i++) resH[r * GX + i] = 1;
    if (TRIO) {
        for (int i = IW; i < IE; i++) resH[RT * GX + i] = 1;
        for (int i = ninI + 4; i < IW; i++) resH[(ninJ + 2) * GX + i] = 1;
        for (int i = IE; i < shI; i++) resH[(shJ + 2) * GX + i] = 1;
    }
    for (int k = 0; k < 6; k++) { const int i = k & 1 ? IE : IW, j = k < 2 ? JX : k < 4 ? JN : JS; if (j < 0) continue; own[j][i] = (int)++ids; layer[j][i] = G_PARK; } // the corkscrews
}
void corkscrew(int i, int j, float top) { // round and round a block, from the street to every road that crosses here. 18 m a turn
    const float x0 = i * CELL + 10.5f, z0 = j * CELL + 10.5f, w = 9, L = 75, x1 = x0 + L, z1 = z0 + L;
    const u32 px = pave(1, 1), pz = pave(1, 0);
    float h = 0;
    for (int k = 0;; k++) { // k: 0 along the south side to the west, 1 up the west side to the north, 2 east, 3 south
        const int s = k & 3;
        const float e = k ? h + 4.5f : 3.5f;
        if (s == 0) slope(false, z1 - w / 2, w / 2, x0 + w, x1 - w, e, h, px);
        if (s == 1) slope(true, x0 + w / 2, w / 2, z0 + w, z1 - w, e, h, pz);
        if (s == 2) slope(false, z0 + w / 2, w / 2, x0 + w, x1 - w, h, e, px);
        if (s == 3) slope(true, x1 - w / 2, w / 2, z0 + w, z1 - w, h, e, pz);
        h = e;
        const bool west = s < 2, north = s == 1 || s == 2; // the corner one gets to
        const float cx = west ? x0 : x1 - w, cz = north ? z0 : z1 - w;
        solid(0, cx, h - 1.25f, cz, cx + w, h, cz + w, px, K_PAVE);
        const bool toN = s == 1 && h == 26, toW = s == 1 && (h == 44 || h == 80);
        if (!toW) bar(true, west ? cx : cx + w - .5f, west ? cx + .5f : cx + w, cz, cz + w, h, h + 1, conc);
        if (!toN) bar(false, north ? cz : cz + w - .5f, north ? cz + .5f : cz + w, cx, cx + w, h, h + 1, conc);
        if (toN) solid(0, cx, h - 1.25f, j * CELL + 9.0f, cx + w, h, cz, px, K_PAVE);
        if (toW) solid(0, i * CELL + 9.0f, h - 1.25f, cz, cx, h, cz + w, px, K_PAVE);
        if (s == 1 && h >= top) { bar(true, cx + w - .5f, cx + w, cz, cz + w, h, h + 1, conc); break; }
    }
    for (int k = 0; k < 4; k++) { const float x = k & 1 ? x1 - w - 1.5f : x0 + w, z = k & 2 ? z1 - w - 1.5f : z0 + w; solid(0, x, 0, z, x + 1.5f, top - 1, z + 1.5f, conc); }
    for (int k = 0; k < 12; k++) place(P_TREE + ri(3), x0 + 16 + rn() * 43, .25f, z0 + 16 + rn() * 43, rn() * 6);
}
void portal(float x, float z, float y, float dir) { // a road ends in a building: a gate in a wall that looks east (+1) or west (-1)
    const u32 dark = add(mk(lin(.05f, .05f, .06f), concrete(), accent(), glassy(), 0, 0, T_PLAIN)), g = glow(1, .62f, .22f);
    auto put = [&](float a, float b, float y0, float y1, float z0, float z1, u32 l, u32 k) { solid(0, tmin(x + dir * a, x + dir * b), y0, z0, tmax(x + dir * a, x + dir * b), y1, z1, l, k); };
    put(-.5f, 1, y, y + 6, z - 8, z + 8, dark, K_SOLID); put(0, 3, y + 6, y + 8, z - 10, z + 10, conc, K_SOLID); put(0, 3, y - 1.25f, y + 6, z - 10, z - 8, conc, K_SOLID); put(0, 3, y - 1.25f, y + 6, z + 8, z + 10, conc, K_SOLID); put(3, 3.25f, y + 6.5f, y + 7.25f, z - 8, z + 8, g, K_GLOW);
}
void skyways() {
    const float zX = JX * CELL, xW = IW * CELL, xE = IE * CELL, zT = RT * CELL, zN = (ninJ + 2.0f) * CELL, zS = (shJ + 2.0f) * CELL, A = -5000;
    const u32 rx = pave(0, 1), rz = pave(0, 0);
    auto link = [&](float at) { return std::make_pair(at + 10.5f, at + 19.5f); };
    auto over = [&](float at) { return std::make_pair(at - 8.5f, at + 8.5f); };
    // 26 m: three roads from west to east. The middle one comes down to the airport, and one gets onto it from the interstate
    { Gaps n = { { HWY_X - HWY_W - 7.5f, HWY_X - HWY_W - .5f }, { HWY_X + HWY_W + .5f, HWY_X + HWY_W + 7.5f } }, s = n; s.push_back(link(xW)); s.push_back(link(xE));
      deck(false, zX, 9, A, CITY_X + 20, 26, rx, n, s); slope(false, zX, 9, CITY_X + 20, CITY_X + 280, 26, .25f, rx); solid(0, CITY_X + 280, -1, zX - 9, AIR_X + 118, .25f, zX + 9, rx, K_PAVE);
      piers(false, zX, 9, -1500, CITY_X + 20, 0, 26, HWY_X - 60, HWY_X + 60);
      route.push_back({ { V(-3200, 26, zX), V(CITY_X + 20, 26, zX), V(CITY_X + 280, .25f, zX), V(AIR_X + 55, .25f, zX) }, 2, 2.2f, 24, 260 }); }
    for (int r : { JN, JS }) if (r >= 0) { const float z = r * CELL; Gaps s = { link(xW), link(xE) }; deck(false, z, 9, A, CITY_X + 5000, 26, rx, Gaps(), s); piers(false, z, 9, -1500, CITY_X + 1500, 0, 26, HWY_X - 60, HWY_X + 60); route.push_back({ { V(-3000, 26, z), V(CITY_X + 3000, 26, z) }, 2, 2.2f, 24, 220 }); }
    // 44 m: two from north to south
    for (int k = 0; k < 2; k++) {
        const float x = k ? xE : xW; Gaps e = { link(zX), link(JN * CELL), link(JS * CELL) };
        deck(true, x, 9, A, CITY_Z + 5000, 44, rz, Gaps(), e);
        piers(true, x, 9, -1500, CITY_Z + 1500, 0, 44);
        route.push_back({ { V(x, 44, CITY_Z + 3000), V(x, 44, -3000) }, 2, 2.2f, 26, 260 });
    }
    // 62 m: a railway above the middle road
    if (RAILS) {
    deck(false, zX, 5, 2 * CELL, (GX - 2) * CELL, 62, pave(4, 1)); piers(false, zX, 9, 2 * CELL, (GX - 2) * CELL, 26, 62, HWY_X - 60, HWY_X + 60);
    for (int k = 0; k < 2; k++) { Look l = style(S_LOFT, false); l = noStreet(l); l.k[LK_ROOF] = R_SKYL; walls(0, k ? (GX - 2) * CELL - 20.0f : 2 * CELL - 20.0f, zX - 10, 40, 20, 14, 19, add(l)); }
    for (int i = 4; i < GX - 4; i += 6) if (abs(i - HC) > 1) { const float x = i * CELL + 26.0f; for (int s = 0; s < 2; s++) { const float z = s ? zX + 5 : zX - 9; solid(0, x, 62, z, x + 60, 63, z + 4, conc); solid(0, x, 67, tmin(z, zX + 3.5f), x + 60, 67.5f, z + 4, conc); for (int q = 0; q < 4; q++) solid(0, x + 2 + 18.5f * q, 63, s ? z + 3.25f : z + .25f, x + 2.5f + 18.5f * q, 67, s ? z + 3.75f : z + .75f, conc); } }
    }
    // 80 m: from one ultrascraper through the second into the third
    if (TRIO) { const float nx = (ninI + 4.0f) * CELL - 12, cx = (shI + 1.5f) * CELL;
      deck(true, xW, 9, zN - 9, zX + 30, 80, rz, { over(zN) }, { over(zT), link(zX) }, true, true); piers(true, xW, 9, zN, zX + 30, 44, 80);
      deck(true, xE, 9, zT - 9, zS + 9, 80, rz, { over(zT) }, { link(zX), over(zS) }, true, true); piers(true, xE, 9, zT, zS, 44, 80);
      deck(false, zT, 9, xW + 9, xE - 9, 80, rx); piers(false, zT, 9, xW + 9, xE - 9, 0, 80, (HC - 2) * CELL, (HC + 3) * CELL);
      deck(false, zN, 9, nx, xW - 9, 80, rx); piers(false, zN, 9, nx + 6, xW - 9, 0, 80); portal(nx, zN, 80, 1);
      deck(false, zS, 9, xE + 9, cx - 24, 80, rx); piers(false, zS, 9, xE + 9, shI * CELL + 6.0f, 0, 80); portal(cx - 24, zS, 80, -1);
      route.push_back({ { V(nx - 12, 80, zN), V(xW, 80, zN), V(xW, 80, zT), V(xE, 80, zT), V(xE, 80, zS), V(cx - 12, 80, zS) }, 2, 2.2f, 21, 150 }); }
    for (int k = 0; k < 6; k++) { const int j = k < 2 ? JX : k < 4 ? JN : JS; if (j >= 0) corkscrew(k & 1 ? IE : IW, j, k < 2 && TRIO ? 80.0f : 44.0f); }
}

// ---- the interstate: two decks of twelve lanes, on stilts from one end of the world to the other
void interstate() {
    const u32 P = pave(5, 0), R = pave(1, 0);
    const float a = -5000, e = CITY_Z + 5000, W = HWY_W, zX = JX * CELL;
    Gaps gap[2][2];
    auto side = [&](int s) { return s ? HWY_X - W - 4 : HWY_X + W + 4; };
    auto join = [&](int s, int lv, float z0, float z1, bool low) { // the lane beside the road where one gets on or off. It thins out at its lower z, or at the other end
        const float y = lv ? DECK2 : DECK, c = side(s), a0 = low ? z0 + 48 : z0, a1 = low ? z1 : z1 - 48; bar(true, c - 4, c + 4, a0, a1, y - 1.25f, y, R, K_PAVE); barrier(true, s ? c - 4 : c + 3.5f, a0, a1, y, Gaps()); gap[lv][s].push_back({ z0, z1 });
        for (int k = 0; k < 16; k++) { const float q0 = low ? a0 - 3 * (k + 1) : a1 + 3 * k, w = 8 - .5f * (k + 1), in = s ? c + 4 : c - 4, out = s ? in - w : in + w; bar(true, tmin(in, out), tmax(in, out), q0, q0 + 3, y - 1.25f, y, R, K_PAVE); bar(true, s ? out - .5f : out, s ? out : out + .5f, q0, q0 + 3, y - 1.25f, y + 1, conc); }
        for (float z = a0 + 8; z < a1; z += 36) { const float l = z - floorf(z / CELL) * CELL; if (l > 12 && l < 84) solid(0, c - 1, 0, z - 1, c + 1, y - 1.25f, z + 1, conc); }
    };
    // on the east side one drives north, on the west side south. up: a way on
    auto street = [&](int j, bool up) { for (int s = 0; s < 2; s++) { const float z0 = j * CELL + 10.0f, z1 = z0 + 76; const bool north = (s == 0) == up; slope(true, side(s), 4, z0, z1, north ? DECK : 0, north ? 0 : DECK, R); north ? join(s, 0, z0 - 92, z0, true) : join(s, 0, z1, z1 + 92, false); } };
    auto change = [&](float z, bool up) { for (int s = 0; s < 2; s++) { const bool north = (s == 0) == up; slope(true, side(s), 4, z - 45, z + 45, north ? DECK2 : DECK, north ? DECK : DECK2, R); join(s, north, z - 129, z - 45, true); join(s, !north, z + 45, z + 129, false); for (int k = 0; k < 2; k++) { const float q = z - 20 + 40 * k, l = q - floorf(q / CELL) * CELL; if (l > 12 && l < 84) solid(0, side(s) - 1, 0, q - 1, side(s) + 1, DECK + 2, q + 1, conc); } } }; // from one deck to the other
    if (GZ == 68 && JX == 38) { // the standard city
        for (int j : { 3, 20, 44, 57 }) street(j, true), rampUp.push_back(j);
        for (int j : { 6, 23, 47, 60 }) street(j, false);
        change(10.5f * CELL, true); change(14 * CELL, false); change(27 * CELL, true); change(50.5f * CELL, false); change(53.5f * CELL, true);
    } else for (int part = 0; part < 2; part++) { // north of the middle road, and south of it: on, off, up, down, a stretch with nothing, and again
        const float end = part ? GZ - .5f : JX - (rc.ultra ? 7.3f : 2.2f); float p = part ? JX + 2.2f : .5f;
        for (int k = 0; p + 2.9f < end; k++) { if ((k & 3) < 2) { const int j = (int)ceilf(p + .9f); if (j + 1.9f > end) break; street(j, !(k & 1)); if (!(k & 1)) rampUp.push_back(j); p = j + 1.95f; } else { change((p + 1.4f) * CELL, !(k & 1)); p += 2.85f; } if ((k & 3) == 3) p += 3; }
    }
    for (int s = 0; s < 2; s++) { // to and from the road that crosses above it
        slope(true, side(s), 4, zX - 99, zX - 9, DECK2, 26, R); join(s, 1, zX - 183, zX - 99, true); slope(true, side(s), 4, zX + 9, zX + 99, 26, DECK2, R); join(s, 1, zX + 99, zX + 183, false);
    }
    for (int lv = 0; lv < 2; lv++) {
        const float y = lv ? DECK2 : DECK;
        solid(0, HWY_X - W, y - 1.5f, a, HWY_X + W, y, e, P, K_PAVE);
        solid(0, HWY_X - .5f, y, a, HWY_X + .5f, y + 1, e, conc);
        for (int s = 0; s < 2; s++) barrier(true, s ? HWY_X - W : HWY_X + W - .5f, a, e, y, gap[lv][s]);
        route.push_back({ { V(HWY_X, y, CITY_Z + 2400), V(HWY_X, y, -2400) }, 6, 3.4f, lv ? 34.0f : 28.0f, lv ? 1500 : 2300 });
    }
    for (float z = a; z < e; z += 24) {
        const float l = z - floorf(z / CELL) * CELL;
        if (l < 14 || l > 82) continue;
        for (float x : { -22.f, -7.f, 7.f, 22.f }) solid(0, HWY_X + x - 1, 0, z - 1, HWY_X + x + 1, 5.5f, z + 1, conc);
        solid(0, HWY_X - 25, 5.5f, z - 1, HWY_X + 25, 6.5f, z + 1, conc);
        if (((int)floorf(z / 24) & 1) == 0) continue;
        solid(0, HWY_X - 1, DECK, z - 1, HWY_X + 1, DECK2 - 2.5f, z + 1, conc); solid(0, HWY_X - 24, DECK2 - 2.5f, z - 1, HWY_X + 24, DECK2 - 1.5f, z + 1, conc);
    }
    for (float z = 48; z < CITY_Z; z += 48) if (fabsf(z - zX) > 20 && fabsf(z - JN * CELL) > 20 && fabsf(z - JS * CELL) > 20 && fabsf(z - RT * CELL) > 14) place(P_LAMP2, HWY_X, DECK2 + .9f, z, PI / 2, 0xffffff, 0);
    for (int k = 0; 150 + k * 250 < CITY_Z; k++) { // green signs
        const float z = 150 + k * 250.0f, y = DECK2;
        if ((z > HALL_Z0 - 60 && z < HALL_Z1 + 40) || fabsf(z - zX) < 30 || fabsf(z - JN * CELL) < 30 || fabsf(z - JS * CELL) < 30) continue;
        for (int s = -1; s <= 1; s += 2) { solid(0, HWY_X + s * 27.5f - .5f, y - 1.5f, z, HWY_X + s * 27.5f + .5f, y + 9, z + .5f, conc); solid(0, tmin(HWY_X, HWY_X + s * 27.5f), y + 8, z, tmax(HWY_X, HWY_X + s * 27.5f), y + 8.5f, z + .5f, conc); for (int q = 0; q < 2; q++) place(P_SIGN0 + (k * 2 + (s > 0) + q) % 6, HWY_X + s * (q ? 19.5f : 4.8f), y + 5.5f, z + (s > 0 ? .7f : -.3f), s > 0 ? PI : 0); }
    }
}

// ---- twelve hundred meters up: two runways, hung between the three tallest
struct Strip { float x, z0, z1; }; // a runway deck: its middle and its ends
std::vector<Strip> sky2; float skyY = 1202; int skyS = 300; // how high it is, and on which floor
std::vector<int> rampUp; // the blocks in which one gets from the street onto the interstate
void skyport(const Area& n, const Area& s, const Area& h) {
    const float cz = s.cz(), south = floorf(cz - 200) + 400, zs = south - 20, y = skyY, nx = n.x0 + 362, hx_ = h.x0 + 4;
    const float xw = floorf((nx + HWY_X - 200) / 2), xe = floorf((HWY_X + 200 + hx_) / 2);
    sky2.clear(); sky2.push_back({ xw, n.cz() - 150, south + 60 }); sky2.push_back({ xe, zs - 160, h.cz() + 110 });
    const int id = newBld(xw - 40, n.cz() - 150, xe + 40, h.cz() + 110, skyS, 7, "Skyport"); const int F0 = skyS;
    Look g = mk(lin(.62f, .64f, .66f), lin(.42f, .44f, .46f), lin(.9f, .5f, .12f), lin(.3f, .4f, .44f), .5f, .5f, T_TRUSS); g.k[LK_UNDER] = 1; g.k[LK_BAND] = T_BANDL; g.k[LK_BANDN] = 6; g = noStreet(g);
    Look tm = style(S_MALL, false); tm = noStreet(tm); tm.k[LK_MID] = tm.k[LK_ALT] = tm.k[LK_G0] = tm.k[LK_TOP] = T_MALL; tm.k[LK_BANDN] = 0;
    const u32 G = add(g), T = add(tm), run = pave(2, 0), ap = pave(3, 0), am = glow(1, .60f, .16f), wh = glow(.75f, .88f, 1);
    auto arm = [&](float x0, float x1, float z) { // carries a road wide enough to walk, drive and taxi on
        solid(0, x0, y - 3, z - 10, x1, y, z + 10, ap, K_PAVE); walls(0, x0, z - 8, x1 - x0, 16, F0 - 5, F0 - 1, G);
        solid(0, x0, y, z - 10, x1, y + 1, z - 9.5f, conc); solid(0, x0, y, z + 9.5f, x1, y + 1, z + 10, conc); solid(0, x0, y - 1, z - 10.25f, x1, y - .5f, z - 10, am, K_GLOW); solid(0, x0, y - 1, z + 10, x1, y - .5f, z + 10.25f, am, K_GLOW);
    };
    auto stairs = [&](float x, float dir, float z) { solid(0, tmin(x, x + dir * 46), y - .75f, z - 10, tmax(x, x + dir * 46), y, z + 10, ap, K_PAVE); for (int k = 1; k < 7; k++) { const float a = x - dir * .75f * k; solid(0, tmin(a, a + dir * .75f), y - 2, z - 10, tmax(a, a + dir * .75f), y - .25f * k, z + 10, conc); } }; // over the parapet, down to a terrace that slides about below it
    for (int k = 0; k < 2; k++) {
        const Strip q = sky2[k];
        solid(0, q.x - 40, y - 3, q.z0, q.x + 4, y, q.z1, run, K_PAVE); solid(0, q.x + 4, y - 3, q.z0, q.x + 40, y, q.z1, ap, K_PAVE);
        for (float z = q.z0; z < q.z1 - 1; z += 256) walls(0, q.x - 28, z, 56, tmin(256.0f, floorf(q.z1 - z)), F0 - 8, F0 - 1, G);
        const float w0 = k ? zs : n.cz(), w1 = k ? h.cz() : zs; // arms on the west side: at the one end. On the east side: at the other
        for (int e = 0; e < 2; e++) { const float x = e ? q.x + 39.5f : q.x - 40, m = e ? w1 : w0; Gaps gg = { { m - 9.5f, m + 9.5f } }; barrier(true, x, q.z0, q.z1, y, gg); solid(0, e ? q.x + 40 : q.x - 40.25f, y - 1.5f, q.z0, e ? q.x + 40.25f : q.x - 40, y - .75f, q.z1, am, K_GLOW); }
        solid(0, q.x - 40, y, q.z0, q.x + 40, y + 1, q.z0 + .5f, conc); solid(0, q.x - 40, y, q.z1 - .5f, q.x + 40, y + 1, q.z1, conc); solid(0, q.x - 40, y - 2, q.z0 - .25f, q.x + 40, y - 1, q.z0, wh, K_GLOW); solid(0, q.x - 40, y - 2, q.z1, q.x + 40, y - 1, q.z1 + .25f, wh, K_GLOW);
        const float m = floorf((q.z0 + q.z1) / 2);
        walls(0, q.x + 22, m - 60, 16, 120, F0, F0 + 4, T); walls(0, q.x + 24, m + 70, 12, 12, F0, F0 + 12, T); solid(0, q.x + 22, y + 46, m + 68, q.x + 38, y + 52, m + 84, T); solid(0, q.x + 29.5f, y + 52, m + 75.5f, q.x + 30.5f, y + 74, m + 76.5f, conc);
        letters(0, "SKYPORT", q.x + 21, y + 16, m - textW("SKYPORT") * .5f, 1, false, 1, wh);
        auto up = [&](int mesh, float x, float z, float yaw) { Prop p = { mesh, x, y, z, yaw, 0, 0xffffff }; high.push_back(p); };
        for (float z = q.z0 + 30; z < q.z1 - 20; z += 40) if (fabsf(z - w0) > 16 && fabsf(z - w1) > 16) up(P_LAMP2, q.x + 38.5f, z, 0);
        for (float z = m - 54; z < m + 58; z += 12) up(((int)(z - m) / 12) & 1 ? P_BENCH : P_PLANTER, q.x + 20.6f, z, PI / 2);
        for (int k_ = 0; k_ < 4; k_++) up(P_CART, q.x + 18, m - 40 + 27 * k_, -PI / 2);
        for (float z : { m - 100, m + 100, q.z0 + 60, q.z1 - 40 }) { Spot o = { V(q.x + 28, y, z), id, F0, 1 }; spot.push_back(o); }
    }
    arm(nx, xw - 40, n.cz()); arm(xw + 40, HWY_X - 146, zs); stairs(HWY_X - 100, -1, zs); arm(HWY_X + 146, xe - 40, zs); stairs(HWY_X + 100, 1, zs); arm(xe + 40, hx_, h.cz()); stairs(hx_ + 16, -1, h.cz());
    for (int k = 0; k < 2; k++) { const float x = k ? HWY_X + 146.0f : HWY_X - 146.0f; for (int q = 0; q < 8; q++) solid(1, k ? x - 4 : x - 4 - q * 3, y - 34 + q * 3, zs - 7, k ? x + 4 + q * 3 : x + 4, y - 31 + q * 3, zs + 7, G); } // brackets
}

// ---- on the ground, east of the city
void airport() {
    const float X = AIR_X, Z = JX * CELL;
    newBld(X, AIR_Z0, X + AIR_W, AIR_Z1, 1, 7, "Airport");
    const u32 ap = pave(3, 0), run = pave(2, 0), tx = pave(6, 0), te = pave(6, 1), wh = glow(.80f, .90f, 1);
    auto flat_ = [&](float x0, float z0, float x1, float z1, u32 l) { solid(0, x0, -1, z0, x1, .25f, z1, l, K_PAVE); };
    flat_(X + 105, Z - 520, X + 125, Z + 520, pave(0, 0)); // along the front
    flat_(X + 200, Z - 620, X + 540, Z + 620, ap);
    flat_(X + 540, AIR_Z0, X + 570, AIR_Z1, tx);
    for (int k = 0; k < 2; k++) { const float x = X + 760 + 420 * k; flat_(x - 30, AIR_Z0, x + 30, AIR_Z1, run); for (float z : { AIR_Z0 + 30, AIR_Z0 + 900, Z, AIR_Z1 - 900, AIR_Z1 - 30 }) flat_(k ? x - 390 : X + 570, z - 12, x - 30, z + 12, te); }
    Look t = style(S_MALL, false); t.k[LK_GN] = 2; t.k[LK_ROOF] = R_SKYL; t.k[LK_BAND] = T_RIBBON; t.k[LK_BANDN] = 3;
    const u32 T = add(t);
    walls(0, X + 140, Z - 420, 60, 840, 0, 5, T); walls(0, X + 148, Z - 120, 44, 240, 5, 8, add(noStreet(t)));
    for (int k = -1; k <= 1; k++) { // the piers, and planes at the gates
        const float z = Z + k * 330.0f;
        walls(0, X + 200, z - 12, 240, 24, 0, 3, T);
        for (int q = 0; q < 6; q++) { const float gx = X + 262 + 64 * (q % 3), s = q < 3 ? -1.f : 1.f; solid(0, gx - 14, 4, tmin(z + s * 12, z + s * 24), gx - 11, 7.5f, tmax(z + s * 12, z + s * 24), conc); if (hit(.8f)) place(P_JET, gx, .25f, z + s * 45, s > 0 ? 0 : PI, hit(.5f) ? 0xffffff : hit(.5f) ? 0xb03a24 : 0x2a5a8a); }
    }
    letters(0, "AIRPORT", X + 170 - textW("AIRPORT") * 2, 36, Z - 1, 4, true, 2, wh); letters(0, "AIRPORT", X + 139, 26, Z - textW("AIRPORT") * 1.5f, 3, false, 1, wh);
    solid(0, X + 240, 0, Z + 480, X + 252, 74, Z + 492, conc); walls(0, X + 234, Z + 474, 24, 24, 19, 21, add(noStreet(style(S_CURTAIN, false)))); solid(0, X + 245.5f, 88, Z + 485.5f, X + 246.5f, 112, Z + 486.5f, conc); // the tower
    { Look g = style(S_GARAGE, false); const u32 g0 = add(g), g1 = add(noStreet(g)); walls(0, X + 10, Z - 90, 90, 78, 0, 5, g0); walls(0, X + 10, Z + 12, 90, 78, 0, 5, g0); walls(0, X + 10, Z - 90, 90, 180, 5, 7, g1); solid(0, X + 10, 7, Z - 12, X + 100, 20, Z + 12, conc); }
    Look h = mk(lin(.78f, .79f, .78f), lin(.32f, .36f, .42f), lin(.2f, .35f, .6f), lin(.3f, .4f, .42f), .5f, .4f, T_FAB); h.k[LK_G0] = T_FAB; h.k[LK_GN] = 1; h.k[LK_GROW] = 1; h.k[LK_BAND] = T_FAB_WIN; h.k[LK_BANDN] = 5; h.k[LK_ROOF] = R_SKYL; h.k[LK_ROOFN] = 6;
    const u32 H = add(h), dark = add(mk(lin(.03f, .03f, .035f), concrete(), accent(), glassy(), 0, 0, T_PLAIN));
    for (int k = 0; k < 4; k++) { const float z = AIR_Z0 + 180 + 150 * k; walls(0, X + 380, z, 100, 110, 0, 7, H); solid(0, X + 479, .25f, z + 15, X + 480.5f, 20, z + 95, dark); flat_(X + 480, z + 10, X + 540, z + 100, te); } // hangars. Their doors look at the taxiway
    for (float z : { Z - 80, Z + 80 }) { Spot o = { V(X + 132, 0, z), 0, 1, 0 }; spot.push_back(o); }
    for (float z = Z - 400; z <= Z + 400; z += 40) if (fabsf(z - Z) > 20) place(P_LAMP2, X + 102, 0, z, 0);
}

// ---- styles for the districts
u32 roofless(Look l) { l.k[LK_PARAPET] = 0; l.k[LK_ROOFN] = 1000; return add(l); }
void house(float x, float z, float w, float d, bool alongX) {
    Look l = style(S_HOUSE, false);
    const vec3 tile = hit(.5f) ? lin(.36f, .30f, .28f) : hit(.5f) ? lin(.50f, .28f, .22f) : lin(.30f, .33f, .37f);
    if (hit(.2f)) { l = style(S_SLAT, false); l = noStreet(l); walls(0, x, z, w, d, 0, 2, add(l)); return; } // a modern one
    const u32 r = add(mk(tile, tile, tile, tile, 0, 0, T_PLAIN));
    walls(0, x, z, w, d, 0, 2, roofless(l));
    for (int k = 0; k < 4; k++) { const float in = -1 + (alongX ? d : w) * .5f * k / 4; if (alongX) solid(0, x - .75f, 8 + k * 1.0f, z + in, x + w + .75f, 9.0f + k, z + d - in, r); else solid(0, x + in, 8 + k * 1.0f, z - .75f, x + w - in, 9.0f + k, z + d + .75f, r); }
    if (hit(.5f)) solid(0, x + 2, 8, z + 2, x + 3.25f, 13.5f, z + 3.25f, conc);
}
void site(float X, float Z) { // something is going up here
    layerAt(X, Z) = G_WORKS;
    const int n = 6 + ri(16); const float w = 40, d = 28, x = X + 8 + 4 * ri(6), z = Z + 12 + 4 * ri(6);
    const u32 raw = add(mk(lin(.62f, .61f, .58f), concrete(), accent(), glassy(), 0, 0, T_PLAIN)), net = add(mk(lin(.85f, .36f, .10f), concrete(), accent(), glassy(), 0, 0, T_PLAIN));
    for (int k = 1; k <= n; k++) { solid(0, x, k * 4 - .5f, z, x + w, k * 4.0f, z + d, raw); if (k > n - 3) solid(0, x - .25f, k * 4.0f, z - .25f, x + w + .25f, k * 4 + 1.0f, z, net), solid(0, x - .25f, k * 4.0f, z + d, x + w + .25f, k * 4 + 1.0f, z + d + .25f, net); }
    for (int k = 0; k < 12; k++) { const float px = x + 1 + (w - 3) * (k % 4) / 3, pz = z + 1 + (d - 3) * (k / 4) / 2; solid(0, px, 0, pz, px + 1, n * 4.0f + (k % 3 ? 2.0f : 0), pz + 1, raw); }
    solid(0, x + 16, 0, z + 10, x + 24, n * 4.0f + 6, z + 18, raw);
    const float h = n * 4 + 26.0f, cx = x + w + 6, cz = z + 14; solid(0, cx - 1, 0, cz - 1, cx + 1, h, cz + 1, net); Prop p = { 0, cx, h, cz, rn() * 6, 0, 0xffffff }; crane.push_back(p);
    for (int k = 0; k < 5; k++) { const float bx = X + 4 + 60 * rn(), bz = hit(.5f) ? Z + 2 : Z + 68; solid(0, bx, .25f, bz, bx + 6, 2.75f, bz + 2.5f, k & 1 ? net : raw); }
}
int& layerAt(float X, float Z) { return layer[tmax(0, tmin(GZ - 1, ifloor(Z / CELL)))][tmax(0, tmin(GX - 1, ifloor(X / CELL)))]; }
void trees(float X, float Z, int n) { for (int k = 0; k < n; k++) place(P_TREE + ri(3), X + 3 + 70 * rn(), .25f, Z + 3 + 70 * rn(), rn() * 6, 0xffffff - ri(40) * 0x010101); }

static int sideOf(int i, int j) { return i < I0 ? 1 : i >= I0 + DGX ? 2 : j < J0 ? 3 : j >= J0 + DGZ ? 4 : 0; } // 0 downtown, then west, east, north, south
int zoneOf(int i, int j) const { const int s = sideOf(i, j); return s ? rc.kind[s - 1] : 0; } // 0 downtown, 1 homes, 2 works, 3 shops, 4 offices
static int stepsOut(int i, int j) { const int s = sideOf(i, j); return s == 1 ? I0 - 1 - i : s == 2 ? i - I0 - DGX : s == 3 ? J0 - 1 - j : s == 4 ? j - J0 - DGZ : 0; } // blocks from the edge of downtown
void homes(int i, int j) {
    const float X = i * CELL + 10.0f, Z = j * CELL + 10.0f, far0 = stepsOut(i, j) / (float)tmax(1, rc.deep[tmax(0, sideOf(i, j) - 1)]), h = rn();
    layer[j][i] = G_LAWN;
    if (h < .06f * green()) { layer[j][i] = G_PARK; trees(X, Z, 26); door(X + 38, Z + 38); return; }
    if (h < .075f) { site(X, Z); return; }
    const float r = rn() + far0 * .45f;
    if (r < .34f) { // blocks of flats in the green
        static const int P[] = { S_PANEL, S_SCALLOP, S_GREENW, S_BALCONY, S_GARDEN }; const int s = P[ri(5)], f = 6 + ri(16);
        if (hit(.5f)) { ordinary(X, Z + 4, 76, 16, f, false, s); ordinary(X, Z + 56, 76, 16, f, false, s); } else { ordinary(X + 2, Z, 16, 76, f, false, s); ordinary(X + 58, Z, 16, 44, f + ri(8), false, s); }
        trees(X + 14, Z + 14, 9);
    } else if (r < .72f) { // terraces of narrow houses, garden to garden
        for (int q = 0; q < 2; q++) for (float x = 0; x < 75;) { const float w = tmin(76 - x, 8.0f + 4 * ri(2)); if (w >= 8) { static const int P[] = { S_BAY, S_SHUT, S_BAY, S_WALKUP, S_ARCH, S_BRICK }; Look l = style(P[ri(6)], false); if (hit(.7f)) l.k[LK_G0] = T_STOOP, l.k[LK_GN] = 1; walls(0, X + x, q ? Z + 60 : Z, w, 16, 0, 3 + ri(3), add(l)); } x += tmax(w, 4.0f); }
        for (int k = 0; k < 7; k++) place(P_TREE + ri(3), X + 6 + 11 * k, .25f, Z + 30 + 16 * rn(), k);
    } else { // houses with a lawn
        for (int q = 0; q < 2; q++) for (int k = 0; k < 4; k++) { if (hit(.06f)) continue; const float w = 11.0f + ri(3), d = 11.0f + ri(3), x = X + 2 + 19 * k + ri(3), z = q ? Z + 60 - ri(4) : Z + 4 + ri(4); house(x, z, w, d, hit(.5f)); if (hit(.7f)) place(P_TREE + ri(3), x + 14.5f, .25f, q ? z - 6 : z + 18, k); }
        for (int k = 0; k < 4; k++) place(P_TREE + ri(3), X + 10 + 18 * k, .25f, Z + 34 + 8 * rn(), k);
    }
}
void shops(int i, int j) {
    const float X = i * CELL + 10.0f, Z = j * CELL + 10.0f, h = rn();
    layer[j][i] = G_PLAZA;
    static const char* const W[] = { "HOTEL", "EAT", "CINEMA", "BOWL", "MOTEL", "DINER", "24H", "ARCADE", "PIANOS", "TIRES", "BOOKS", "SAUNA" };
    const vec3 c = V(rn(), rn(), rn()); const u32 g = glow(.3f + .7f * c.x, .25f + .6f * c.y, .2f + .8f * c.z);
    if (h < .05f) { block(i, j); return; }
    if (h < .08f) { site(X, Z); return; }
    if (h < .30f) { // a parking lot with a big flat store behind it
        layer[j][i] = G_LOT;
        Look l = style(S_MALL, true); l.k[LK_G0] = T_MALL; l.k[LK_GN] = 2; walls(0, X, Z, 76, 28, 0, 2 + ri(2), add(l));
        const char* s = W[ri(12)]; letters(0, s, X + 38 - textW(s) * .5f, 14, Z + 27, 1, true, 1, g); for (int k = 0; k < 2; k++) place(P_LAMP2, X + 20 + 36 * k, .25f, Z + 52, 0); return;
    }
    if (h < .42f) { // a hotel or a picture house with its name on the roof
        const int f = 5 + ri(18), s = hit(.4f) ? S_LED : hit(.5f) ? S_SCALLOP : S_DECO; Look l = style(s, true); const int b = newBld(X + 8, Z + 8, X + 68, Z + 40, f, 0, ""); walls(b, X + 8, Z + 8, 60, 32, 0, f, add(l));
        const char* t = W[ri(5)]; letters(b, t, X + 38 - textW(t) * 1.0f, f * 4 + 3.0f, Z + 38, 2, true, 1, g); ordinary(X, Z + 48, 36, 28, 2 + ri(4), true); ordinary(X + 40, Z + 48, 36, 28, 2 + ri(6), true); return;
    }
    static const int P[] = { S_LED, S_SLAT, S_ARCH, S_SCALLOP, S_MALL, S_STRIP, S_DECO, S_RIBBON, S_LOFT, S_GARAGE };
    if (h < .62f) { for (int q = 0; q < 2; q++) for (int k = 0; k < 4; k++) ordinary(X + (k ? 16.0f + 20 * (k - 1) : 0), q ? Z + 48 : Z, k ? 20.0f : 16.0f, 28, 1 + ri(4), true, P[ri(7)]); trees(X + 20, Z + 30, 3); return; } // a shopping street
    const int a = hit(.5f) ? 36 : 44;
    for (int k = 0; k < 4; k++) ordinary(k & 1 ? X + a : X, k & 2 ? Z + 40 : Z, k & 1 ? 76.0f - a : (float)a, 36, 2 + ri(5) + (hit(.3f) ? ri(20) : 0), true, P[ri(10)]);
}
void offices(int i, int j) {
    const float X = i * CELL + 10.0f, Z = j * CELL + 10.0f, h = rn();
    layer[j][i] = G_PLAZA;
    static const int P[] = { S_DIAG, S_DARKG, S_SLAT, S_CURTAIN, S_FIN, S_OFFICE, S_RIBBON, S_GREENW, S_SOLAR };
    if (h < .06f * green()) { layer[j][i] = G_PARK; trees(X, Z, 20); door(X + 38, Z + 38); return; }
    if (h < .10f) { site(X, Z); return; }
    if (h < .17f) { layer[j][i] = G_LOT; for (int k = 0; k < 4; k++) place(P_LAMP2, X + 20 + 36 * (k & 1), .25f, Z + 20 + 36 * (k >> 1), 0); return; }
    if (h < .27f) { Look l = style(S_DATA, false); walls(0, X + 4, Z + 4, 68, 68, 0, 3 + ri(3), add(l)); return; } // machines live here
    const int near0 = tmax(0, 13 - stepsOut(i, j));
    if (h < .55f) { const int f = 8 + ri(14 + near0 * 2); ordinary(X + 8, Z + 8, 60, hit(.5f) ? 60.0f : 36.0f, f, false, P[ri(9)]); trees(X, Z + 50, 5); return; } // one tower on a square
    if (h < .75f) { ordinary(X, Z, 76, 24, 4 + ri(8), false, P[ri(9)]); ordinary(X, Z + 28, 24, 48, 4 + ri(12 + near0), false, P[ri(9)]); trees(X + 30, Z + 34, 8); return; }
    for (int k = 0; k < 4; k++) ordinary(k & 1 ? X + 40 : X, k & 2 ? Z + 40 : Z, 36, 36, 5 + ri(10 + near0 * 2), hit(.4f), P[ri(9)]);
}
void tube(int b, float cx, float cz, float R, int f0, int f1, u32 look) { static const float C[3] = { .97f, .80f, .50f }; for (int k = 0; k < 3; k++) centered(b, cx, cz, tmax(8.0f, floorf(R * C[k] / 2) * 4), tmax(8.0f, floorf(R * C[2 - k] / 2) * 4), f0, f1, look); }
void drum(float cx, float cz, float R, float h, u32 look) { for (int k = 0; k < 4; k++) { static const float C[4] = { .97f, .86f, .66f, .35f }; solid(0, cx - R * C[k], 0, cz - R * C[3 - k], cx + R * C[k], h, cz + R * C[3 - k], look); } }
Look shed() { static const float P[][3] = { { .80f, .81f, .80f }, { .52f, .60f, .66f }, { .74f, .66f, .50f }, { .56f, .30f, .22f }, { .44f, .52f, .42f } }; const float* p = P[ri(5)]; Look l = mk(lin(p[0], p[1], p[2]), lin(.36f, .38f, .40f), accent(), lin(.30f, .40f, .42f), .5f, .3f, T_FAB); l.k[LK_G0] = T_DOCK; l.k[LK_GN] = 2; l.k[LK_GROW] = 1; l.k[LK_BAND] = T_FAB_WIN; l.k[LK_BANDN] = 2 + ri(3); l.k[LK_ALT] = T_FAB_PIPE; l.k[LK_ALTP] = 256 + 20; l.k[LK_CORNER] = 2; l.k[LK_ROOF] = hit(.5f) ? R_SKYL : R_FANS; l.k[LK_ROOFN] = 3 + ri(5); return l; }
void works(int i, int j) {
    const float X = i * CELL + 10.0f, Z = j * CELL + 10.0f, h = rn();
    layer[j][i] = G_WORKS;
    if (h < .40f) { // warehouses
        if (hit(.35f)) walls(0, X, Z, 76, 60, 0, 2 + ri(4), add(shed())); else { walls(0, X, Z, 76, 34, 0, 2 + ri(3), add(shed())); walls(0, X, Z + 44, hit(.5f) ? 76.0f : 44.0f, 32, 0, 1 + ri(4), add(shed())); }
        return;
    }
    if (h < .56f) { // tanks
        const u32 a = add(mk(lin(.82f, .81f, .77f), concrete(), accent(), glassy(), 0, 0, T_PLAIN)), p = add(mk(lin(.5f, .24f, .12f), concrete(), accent(), glassy(), 0, 0, T_PLAIN)); const int n = hit(.4f) ? 2 : 3; const float s = 76.0f / n;
        for (int k = 0; k < n * n; k++) { const float x = X + s * (k % n + .5f), z = Z + s * (k / n + .5f), H = 9 + 9 * rn(); drum(x, z, s * .40f, H, a); if (k % n) solid(0, x - s, 2, z - .5f, x, 3, z + .5f, p); solid(0, x + s * .39f, 0, z - .5f, x + s * .39f + 1, H + 1, z + .5f, p); }
        return;
    }
    if (h < .74f) { // containers, stacked by somebody tidy
        u32 c[5]; for (u32& q : c) { const vec3 v = accent(); q = add(mk(v, v, v, v, 0, 0, T_PLAIN)); }
        for (int r = 0; r < 5; r++) for (int k = 0; k < 5; k++) { const int n = ri(5); for (int q = 0; q < n; q++) solid(0, X + 4 + 14 * k, .25f + 2.75f * q, Z + 5 + 14 * r, X + 16.25f + 14 * k, 2.75f + 2.75f * q, Z + 7.5f + 14 * r, c[ri(5)]); }
        return;
    }
    if (h < .86f) { // chimneys and what is below them
        Look l = shed(); l.k[LK_MID] = T_FAB_PIPE; l.k[LK_ALT] = T_FAB_DUCT; l.k[LK_ALTP] = 90; walls(0, X + 8, Z + 10, 60, 32, 0, 5 + ri(6), add(l)); const u32 r = add(mk(lin(.66f, .30f, .22f), concrete(), accent(), glassy(), 0, 0, T_PLAIN)), w = add(mk(lin(.80f, .78f, .74f), concrete(), accent(), glassy(), 0, 0, T_PLAIN));
        for (int k = 0; k < 3; k++) { const float x = X + 16 + 22 * k, z = Z + 58, H = 60 + 60 * rn(); solid(0, x - 2.5f, 0, z - 1.5f, x + 2.5f, H, z + 1.5f, k & 1 ? w : r); solid(0, x - 1.5f, 0, z - 2.5f, x + 1.5f, H, z + 2.5f, k & 1 ? w : r); Prop p = { 0, x, H, z, 1, 0, 0xffffff }; smoke.push_back(p); }
        return;
    }
    if (h < .93f) { ordinary(X, Z, 76, 36, 3 + ri(5), false, S_LOFT); ordinary(X, Z + 44, 36, 32, 2 + ri(5), false, S_LOFT); return; }
    layer[j][i] = G_LOT;
}

// ---- the big ones of the districts
void megaOf(int kind, int i, int j, int w, int d) {
    Area r = claim(i, j, w, d, ++ids);
    const float cx = floorf(r.cx()), cz = floorf(r.cz()), W = r.w(), D = r.d();
    if (kind == 5) { // four cooling towers around a power station as high as a mountain
        const int F = FM(280); const int b = newBld(r.x0, r.z0, r.x1, r.z1, F, 2, towerName());
        Look l = mk(concrete() * 1.1f, lin(.36f, .38f, .40f), lin(.78f, .30f, .08f), lin(.30f, .40f, .42f), .6f, .4f, T_FAB_PIPE); l.k[LK_ALT] = T_FAB_WIN; l.k[LK_ALTP] = 90; l.k[LK_PIER] = T_FAB_DUCT; l.k[LK_PIERN] = 5; l.k[LK_GROW] = 3; l.k[LK_BAND] = T_TRUSS; l.k[LK_BANDN] = 20; l.k[LK_CORNER] = 6; l.k[LK_CORNERD] = 0; l.k[LK_ROOF] = R_FANS;
        Look c = mk(lin(.74f, .72f, .68f), lin(.62f, .60f, .57f), lin(.78f, .30f, .08f), glassy(), .2f, .2f, T_PLAIN); c.k[LK_PIER] = T_PIER; c.k[LK_PIERN] = 3; c.k[LK_BAND] = T_BANDL; c.k[LK_BANDN] = 40; c.k[LK_CORNER] = 0; c.k[LK_ROOF] = -1; c.k[LK_GROW] = 2;
        Look top = noStreet(l); helipad(top);
        const u32 L = add(l), T = add(top), C0 = add(c), C1 = add(noStreet(c)); const float R = floorf(tmin(W, D) * .19f), o = tmin(W, D) / 2 - R; static const float Q[6] = { 1, .90f, .80f, .74f, .76f, .84f };
        for (int k = 0; k < 4; k++) { const float x = floorf(cx + (k & 1 ? o : -o)), z = floorf(cz + (k & 2 ? o : -o)); const int H = FM(150 + 18 * k); for (int s = 0; s < 6; s++) tube(b, x, z, R * Q[s], H * s / 6, H * (s + 1) / 6, s ? C1 : C0); Prop p = { 0, x, H * 4.0f, z, 6, b, 0xffffff }; smoke.push_back(p); }
        centered(b, cx, cz, 64, 64, 0, F, L); centered(b, cx, cz, 32, 32, F, F + 16, T); for (int f = 30; f < F - 20; f += 40) centered(b, cx, cz, 84, 24, f, f + 6, T), centered(b, cx, cz, 24, 84, f + 14, f + 20, T);
        addLift(b, cx - 20, cz + 32, 1, .25f, { F }, T); roofSpot(b, cx - 20, cz + 22, F, 1); roofSpot(b, cx, cz, F + 16, 2);
    } else if (kind == 6) { // nobody planned this one: homes on top of homes on top of homes
        const int F = FM(300); const int b = newBld(r.x0, r.z0, r.x1, r.z1, F, 2, towerName()); static const int P[] = { S_PANEL, S_BALCONY, S_BRICK, S_WALKUP, S_CAPSULE, S_GREENW, S_SHUT }; u32 L[7], G0[3];
        for (int k = 0; k < 7; k++) { Look l = noStreet(style(P[k], false)); l.k[LK_UNDER] = 1; l.k[LK_ROOFN] = 2; L[k] = add(l); } for (u32& g : G0) g = add(style(S_STRIP, true));
        const float s = floorf(tmin(W, D) / 3 / 4) * 4;
        for (int k = 0; k < 9; k++) {
            const float x = cx + (k % 3 - 1) * s, z = cz + (k / 3 - 1) * s; const int H = k == 4 ? F : FM(110) + ri(F - FM(130)); centered(b, x, z, s, s, 0, 6, G0[k % 3]);
            for (int f = 6; f < H;) { const int e = tmin(H, f + (5 + ri(14)) * tmax(1, rc.fMega / 1000)); centered(b, x + 4 * (ri(5) - 2), z + 4 * (ri(5) - 2), s - 8 + 4 * ri(5), s - 8 + 4 * ri(5), f, e, L[ri(7)]); f = e; }
            if (k == 4) centered(b, x, z, s - 12, s - 12, 6, F - 1, L[0]);
        }
    } else { // two legs that lean until they meet
        const int F = FM(360); const int b = newBld(r.x0, r.z0, r.x1, r.z1, F, 2, towerName()); Look l = style(S_DIAG, false); l.k[LK_GROW] = 4; l.k[LK_CORNER] = 4; l.k[LK_CORNERD] = 0; Look t = noStreet(l); t.k[LK_UNDER] = 1; Look q = t; helipad(q); const u32 L = add(l), T = add(t), P = add(q);
        const bool wide = W >= D; const float A = (wide ? W : D) / 2 - 34, B = tmin(100.0f, floorf((wide ? D : W) / 4) * 4 - 16); const int n = 30;
        for (int k = 0; k < n; k++) { const float u = k / (n - 1.0f), o = floorf(A * sqrtf(tmax(0.0f, 1 - u * u))), s = 56; const int f0 = k * F / n, f1 = (k + 1) * F / n; if (o < 30) { centered(b, cx, cz, wide ? 2 * o + s : B, wide ? B : 2 * o + s, f0, f1, k == n - 1 ? P : T); continue; } for (int e = -1; e <= 1; e += 2) centered(b, cx + (wide ? e * o : 0), cz + (wide ? 0 : e * o), wide ? s : B, wide ? B : s, f0, f1, k ? T : L); }
        roofSpot(b, cx, cz, F, 2);
    }
}
void hugeOf(int kind, int i, int j, int w, int d) {
    Area r = claim(i, j, w, d, ++ids);
    const float W = floorf(r.w() / 4) * 4, D = floorf(r.d() / 4) * 4, cx = floorf(r.cx()), cz = floorf(r.cz()); const int F = FH(90 + ri(70));
    const int b = newBld(r.x0, r.z0, r.x1, r.z1, F, 1, towerName());
    if (kind == 4) { // silos
        Look l = mk(concrete() * 1.15f, concrete(), accent(), glassy(), .2f, .2f, T_PIER); l.k[LK_ALT] = T_PLAIN; l.k[LK_ALTP] = 128; l.k[LK_CORNER] = 0; l.k[LK_BAND] = T_LOUVER; l.k[LK_BANDN] = 18; l.k[LK_GROW] = 2; const u32 L = add(l); Look g = shed(); g.k[LK_MID] = T_FAB_PIPE; const u32 S = add(g);
        const float R = tmin(W, D) / 4 - 1; const int nx = tmax(2, (int)(W / (2 * R + 2))), nz = tmax(2, (int)(D / (2 * R + 2)));
        for (int k = 0; k < nx * nz; k++) tube(b, floorf(r.x0 + W * (k % nx + .5f) / nx), floorf(r.z0 + D * (k / nx + .5f) / nz), R, 0, F - 12 * ((k * 5) % 4), L);
        centered(b, cx, cz, 28, 28, 0, F + 12, S); Prop p = { 0, cx, (F + 12) * 4.0f, cz, 3, b, 0xffffff }; smoke.push_back(p);
    } else if (kind == 5) { // two walls of flats and bridges in between
        Look l = style(hit(.5f) ? S_PANEL : S_SCALLOP, false), t = noStreet(l), q = l; t.k[LK_UNDER] = 1; t.k[LK_MID] = t.k[LK_ALT] = T_SKYL; helipad(q); const u32 T = add(t), P = add(q); const float s = 28, D0 = D - 8;
        for (int k = 0; k < 2; k++) walls(b, k ? r.x0 + W - s : r.x0, r.z0, s, D0, 0, k ? F : F - 14, P);
        for (int f = 20; f < F - 24; f += 22 * tmax(1, rc.fHuge / 570)) walls(b, r.x0 + s, cz - 10 + 8 * (f % 3), W - 2 * s, 12, f, f + 2, T);
        addLift(b, r.x0 + W - s / 2, r.z0 + D0, 1, .25f, { F }, T); roofSpot(b, r.x0 + W - s / 2, r.z0 + D0 - 12, F, 1); roofSpot(b, r.x0 + W - s / 2, r.z0 + D0 / 2, F, 2);
    } else if (kind == 6) { // drawers pulled out
        Look l = style(hit(.5f) ? S_DIAG : S_DARKG, false); l.k[LK_GROW] = 3; Look t = noStreet(l); t.k[LK_UNDER] = 1; t.k[LK_ROOF] = R_GREEN; Look q = t; helipad(q); const u32 L = add(l), T = add(t), P = add(q); const float w_ = tmax(36.0f, W - 24), d_ = tmax(36.0f, D - 24);
        for (int k = 0; k < 6; k++) { static const int O[6][2] = { { 0, 0 }, { 12, 0 }, { 0, -12 }, { -12, 0 }, { 0, 12 }, { 8, 8 } }; centered(b, cx + O[k][0], cz + O[k][1], w_, d_, F * k / 6, F * (k + 1) / 6, k == 5 ? P : k ? T : L); }
        roofSpot(b, cx + 8, cz + 8, F, 2);
    } else { // one big sign, with rooms in it
        Look l = style(S_LED, true); l.k[LK_MEGA] = 3; l.k[LK_MEGAP] = 64; Look q = l; helipad(q); const u32 L = add(l), P = add(q); const vec3 c = accent() * 1.6f; const u32 g = glow(c.x + .1f, c.y + .05f, c.z + .1f); const float w_ = tmin(W, 60.0f), d_ = tmin(D, 52.0f), z0 = floorf(cz - d_ / 2);
        walls(b, r.x0, r.z0, W, D, 0, 5, L); centered(b, cx, cz, w_, d_, 5, F, P); static const char* const N[] = { "NOVA", "SODA", "LUCKY", "ORBIT", "MEGA" }; const char* s = N[ri(5)];
        float y = F * 4 - 30.0f; for (const char* p = s; *p; p++, y -= 26) { char one[2] = { *p, 0 }; for (int e = 0; e < 2; e++) letters(b, one, cx - textW(one) * 1.25f, y, e ? z0 + d_ : z0 - 1, 2.5f, true, 1, g, !e); }
        for (int k = 0; k < 4; k++) { const float x = cx + (k & 1 ? w_ / 2 : -w_ / 2 - 1), z = cz + (k & 2 ? d_ / 2 : -d_ / 2 - 1); solid(b, x, 30, z, x + 1, F * 4.0f + 12, z + 1, g, K_GLOW); }
        roofSpot(b, cx, cz, F, 2); addLift(b, floorf(cx - w_ / 2) + 8, r.z0 + D, 1, .25f, { 5 }, L); addLift(b, floorf(cx + w_ / 2) - 8, z0 + d_, 1, 20.25f, { F }, L); roofSpot(b, floorf(cx + w_ / 2) - 8, z0 + d_ - 10, F, 1);
    }
}
void large(int zone, int k, int i, int j, int w, int d) { // what would be the pride of any other town
    static const int P[4][5] = { { S_SCALLOP, S_GREENW, S_PANEL, S_BALCONY, S_SHUT }, { S_LOFT, S_BRUT, S_DATA, S_LOFT, S_OFFICE }, { S_LED, S_SCALLOP, S_SLAT, S_ARCH, S_DECO }, { S_DIAG, S_DARKG, S_FIN, S_SLAT, S_CURTAIN } };
    Area r = claim(i, j, w, d, ++ids);
    const float W = r.w(), D = r.d(), cx = r.cx(), cz = r.cz(); const int F = FL(36 + ri(38)), b = newBld(r.x0, r.z0, r.x1, r.z1, F, 5, towerName());
    Look l = style(P[zone - 1][ri(5)], zone != 2); Look t = noStreet(l), q = t; helipad(q); const u32 L = add(l), T = add(t), H = add(q);
    if (k % 4 == 0) { // a slab on a table, with a lift outside
        walls(b, r.x0, r.z0, W, D, 0, 4, L); const float w_ = W - 16, d_ = 32; walls(b, r.x0 + 8, r.z0 + 12, w_, d_, 4, F, H); roofSpot(b, cx, r.z0 + 28, F, 2);
        addLift(b, r.x0 + 20, r.z0 + D, 1, .25f, { 4 }, T); roofSpot(b, r.x0 + 20, r.z0 + D - 12, 4, 1); addLift(b, cx, r.z0 + 12 + d_, 1, 16.25f, { F }, T); roofSpot(b, cx - 12, r.z0 + d_, F, 1);
    } else if (k % 4 == 1) { float w_ = floorf(W / 8) * 8, d_ = floorf(D / 8) * 8; int f = 0; for (int s = 0; s < 4; s++) { const int e = s == 3 ? F : F * (4 + 3 * s) / 13; centered(b, cx, cz, w_, d_, f, e, s == 3 ? H : s ? T : L); f = e; if (s < 3) w_ -= 12, d_ -= 12; } roofSpot(b, cx, cz, F, 2); }
    else if (k % 4 == 2) { walls(b, r.x0, r.z0, floorf(W * .55f / 4) * 4, D, 0, F, H); walls(b, r.x0 + 20, r.z0 + 16, W - 20, D - 32, 0, F * 2 / 3, L); roofSpot(b, r.x0 + W * .27f, cz, F, 2); }
    else { Look g = t; g.k[LK_UNDER] = 1; g.k[LK_ROOF] = R_GREEN; g.k[LK_ROOFN] = 2; const u32 G = add(g); walls(b, r.x0, r.z0, W, D, 0, 3, L); int y = 3; const int q_ = tmax(1, rc.fLarge / 222); for (int f = 5; f < F - 4; f += 12 * q_) { centered(b, cx, cz, 24, 24, y, f, T); y = tmin(F, f + 9 * q_); centered(b, cx, cz, W - 12, D - 12, f, y, f + 12 * q_ >= F - 4 ? H : G); } if (y < F) centered(b, cx, cz, 24, 24, y, F, T); }
}
void wide(int zone, int k, int i, int j, int w, int d) { // not tall at all. One walks along it for a quarter of an hour
    static const char* const N[4][5] = { { "Long Acre", "The Commons", "Garden Walls", "Homefront", "Evergreen Court" }, { "VOLTHAUS", "STEELWORKS", "COLDSTORE", "BOXWORKS", "PRESSHALL" }, { "MEGAMALL", "HYPERMART", "BIG SAVE", "FUNLAND", "MARKETPLACE" }, { "OMNICORP", "DATAHOLM", "PARAGON", "UNICOM", "ALLSURE" } };
    const std::string nm = numbered(N[zone - 1][k % 5]); if (zone == 2) { fab(i, j, w, d, nm.c_str()); return; }
    Area r = claim(i, j, w, d, ++ids);
    const float W = floorf(r.w() / 4) * 4, D = floorf(r.d() / 4) * 4, cx = floorf(r.cx()), cz = floorf(r.cz());
    if (zone == 1) { // a wall of homes around a park
        const int F = 8 + ri(6), b = newBld(r.x0, r.z0, r.x1, r.z1, F, 6, nm); static const int P[] = { S_ARCH, S_PANEL, S_SCALLOP, S_SHUT }; Look l = style(P[ri(4)], false), t = noStreet(l); t.k[LK_UNDER] = 1; const u32 L = add(l), T = add(t); const float s = 24, h = floorf((W - 24) / 8) * 4;
        for (int e = 0; e < 2; e++) { const float z = e ? r.z0 + D - s : r.z0; walls(b, r.x0, z, h, s, 0, F, L); walls(b, r.x0 + W - h, z, h, s, 0, F, L); walls(b, r.x0 + h, z, W - 2 * h, s, 4, F + 3, T); walls(b, e ? r.x0 + W - s : r.x0, r.z0 + s, s, D - 2 * s, 0, F, L); }
        for (float x = 90; x < W - 100; x += 110) walls(b, r.x0 + x, r.z0 + 60, 20, D - 120, 0, F - 3, L);
        for (int b_ = j; b_ < j + d; b_++) for (int a = i; a < i + w; a++) layer[b_][a] = G_LAWN; for (int q = 0; q < w * d * 14; q++) place(P_TREE + ri(3), r.x0 + 30 + (W - 60) * rn(), .25f, r.z0 + 30 + (D - 60) * rn(), q);
        addLift(b, r.x0 + 40, r.z0 + D, 1, .25f, { F }, T); roofSpot(b, r.x0 + 40, r.z0 + D - 12, F, 1);
    } else if (zone == 3) { // everything under one roof
        const int F = 5 + ri(3), b = newBld(r.x0, r.z0, r.x1, r.z1, F, 6, nm); Look l = style(S_MALL, true); l.k[LK_G0] = T_MALL; l.k[LK_GN] = 2; l.k[LK_GROW] = 1; l.k[LK_ROOF] = R_SKYL; const u32 L = add(l); Look t = noStreet(l); t.k[LK_MID] = T_LED; const u32 T = add(t); const vec3 c = accent() * 1.5f; const u32 g = glow(c.x + .15f, c.y + .08f, c.z + .1f);
        walls(b, r.x0, r.z0, W, D, 0, F, L); centered(b, cx, cz, floorf(W * .5f / 8) * 8, 40, F, F + 3, T); centered(b, cx, cz, 40, floorf(D * .5f / 8) * 8, F, F + 4, T);
        const char* s = nm.c_str(); const float px = 3, tw = textW(s) * px; for (int e = 0; e < 2; e++) letters(b, s, cx - tw / 2, F * 4 + 4.0f, e ? r.z0 + D - 2 : r.z0 + 1, px, true, 1, g, !e); addLift(b, r.x0 + 40, r.z0 + D, 1, .25f, { F }, T); roofSpot(b, r.x0 + 40, r.z0 + D - 12, F, 1);
        for (int q = 0; q < 5; q++) door(r.x0 + 40 + (W - 80) * q / 4, r.z0 - 2);
    } else { // a head office
        const int F = 9 + ri(6), b = newBld(r.x0, r.z0, r.x1, r.z1, F, 6, nm); Look l = style(k & 1 ? S_DARKG : S_DIAG, false); l.k[LK_GROW] = 3; l.k[LK_ROOF] = R_SOLAR; Look t = noStreet(l); t.k[LK_UNDER] = 1; t.k[LK_ROOF] = R_GREEN; const u32 L = add(l), T = add(t); const float s = 36;
        walls(b, r.x0, r.z0, W, s, 0, F, L); walls(b, r.x0, r.z0 + D - s, W, s, 0, F, L); walls(b, r.x0, r.z0 + s, s, D - 2 * s, 0, F, L); walls(b, r.x0 + W - s, r.z0 + s, s, D - 2 * s, 0, F, L); centered(b, cx, cz, W - 60, 32, F - 4, F, T); centered(b, cx, cz, 32, D - 60, F - 4, F, T); centered(b, cx, cz, 64, 64, 0, F + 10, L);
        const u32 g = glow(.75f, .88f, 1); const char* n = nm.c_str(); letters(b, n, cx - textW(n) * 1.5f, F * 4 - 28.0f, r.z0 - 1, 3, true, 1, g, true); addLift(b, r.x0 + 40, r.z0 + D, 1, .25f, { F }, T); roofSpot(b, r.x0 + 40, r.z0 + D - 12, F, 1);
        for (int q = 0; q < 30; q++) place(P_TREE + ri(3), r.x0 + s + 8 + (W - 2 * s - 16) * rn(), .25f, r.z0 + s + 8 + (D - 2 * s - 16) * rn(), q);
    }
}
void district(int side) { // three, five and eight, one size down from downtown, and five wide ones, or as many as the recipe asks for
    const int z = rc.kind[side - 1];
    const int i0 = side == 1 ? 0 : side == 2 ? I0 + DGX : I0, i1 = side == 1 ? I0 : side == 2 ? GX : I0 + DGX, j0 = side == 4 ? J0 + DGZ : 0, j1 = side == 3 ? J0 : GZ;
    static const int M[4][3][3] = { { { 6, 3, 3 }, { 2, 4, 4 }, { 1, 4, 2 } }, { { 5, 3, 3 }, { 1, 2, 4 }, { 5, 3, 3 } }, { { 4, 3, 3 }, { 3, 4, 2 }, { 0, 3, 3 } }, { { 7, 4, 2 }, { 3, 2, 3 }, { 4, 3, 3 } } };
    static const int H[4][5] = { { 5, 1, 3, 5, 0 }, { 4, 2, 4, 3, 4 }, { 7, 0, 7, 1, 2 }, { 6, 2, 6, 0, 1 } }, HS[5][2] = { { 2, 2 }, { 1, 1 }, { 1, 2 }, { 2, 1 }, { 1, 1 } }, WS[5][2] = { { 5, 4 }, { 4, 3 }, { 3, 5 }, { 4, 4 }, { 3, 3 } };
    auto spotFor = [&](int w, int d, int& i, int& j) { if (i1 - i0 < w || j1 - j0 < d) return false; for (int n = 0; n < 6000; n++) { i = i0 + ri(i1 - i0 - w + 1); j = j0 + ri(j1 - j0 - d + 1); if (fits(i, j, w, d)) return true; } return false; };
    int i, j;
    for (int k = 0; k < rc.mega[side]; k++) { const int* m = M[z - 1][k % 3]; if (spotFor(m[1], m[2], i, j)) { if (m[0] >= 5) megaOf(m[0], i, j, m[1], m[2]); else mega(m[0], i, j, m[1], m[2]); } }
    for (int k = 0; k < rc.wide[side]; k++) { const int w = WS[k % 5][0], d = WS[k % 5][1]; if (spotFor(w, d, i, j)) wide(z, k, i, j, w, d); }
    for (int k = 0; k < rc.huge[side]; k++) { const int q = H[z - 1][k % 5], w = q == 5 || q == 4 ? 2 : HS[k % 5][0], d = q == 4 ? 2 : HS[k % 5][1]; if (spotFor(w, d, i, j)) { if (q >= 4) hugeOf(q, i, j, w, d); else huge(q, i, j, w, d); } }
    for (int k = 0; k < rc.large[side]; k++) if (spotFor(k % 5 == 4 ? 2 : 1, 1, i, j)) large(z, k, i, j, k % 5 == 4 ? 2 : 1, 1);
}

// ---- small things that join up what is there
struct Foot { float x0, z0, x1, z1; int f; };
std::vector<Foot> foot;
void bridges() { // from house to house across the street, a few floors up
    Look l = mk(concrete(), lin(.6f, .6f, .6f), accent(), glassy(), .8f, .5f, T_RIBBON); l.k[LK_ALT] = T_CURTAIN; l.k[LK_ALTP] = 0; l.k[LK_UNDER] = 1; l.k[LK_CORNER] = 1; l.k[LK_ROOFN] = 9; l = noStreet(l); Look m = l; m.k[LK_MID] = m.k[LK_G0] = m.k[LK_TOP] = T_SKYL; const u32 L[2] = { add(l), add(m) };
    std::vector<std::vector<int>> at(GX + 1); const int most = tmax(260, 260 * (GX * GZ / 100) / 36); for (size_t k = 0; k < foot.size(); k++) { const Foot& a = foot[k]; const int i = ifloor(a.x0 / CELL); if (fabsf(a.x0 - i * CELL - 10) < .1f && i >= 0 && i <= GX) at[i].push_back((int)k); }
    int n = 0;
    for (const Foot& a : foot) { // a is on the west side
        const int i = ifloor(a.x1 / CELL) + 1; if (fabsf(a.x1 - i * CELL + 10) > .1f || i > GX || i == IW || i == IE || (n > most && !endless)) continue;
        if (endless) { const int p = ifloor(a.x0 / CELL), q = ifloor(a.z0 / CELL); salt = hs3(wi(p), wj(q), 3000 + (int)(a.x0 - p * CELL) * 100 + (int)(a.z0 - q * CELL)); }
        for (int k : at[i]) { const Foot& b = foot[k]; const float z0 = tmax(a.z0, b.z0) + 2, z1 = tmin(a.z1, b.z1) - 2; if (z1 - z0 < 8 || rn() > .16f) continue; const int f = 2 + ri(tmin(9, tmin(a.f, b.f) - 3)); walls(0, a.x1 - .5f, floorf(z0 + rn() * (z1 - z0 - 8)), 21, 8, f, f + 1, L[ri(2)]); n++; break; }
    }
}
void outskirts() { // it thins out
    auto free_ = [&](float x, float z) { return !(x > AIR_X - 60 && z > AIR_Z0 - 60 && z < AIR_Z1 + 60) && fabsf(x - HWY_X) > 60 && fabsf(x - IW * CELL) > 30 && fabsf(x - IE * CELL) > 30 && fabsf(z - JX * CELL) > 30 && fabsf(z - JN * CELL) > 30 && fabsf(z - JS * CELL) > 30; };
    for (int k = 0; k < tmax(620, 620 * (GX + GZ) / 121); k++) {
        const float o = 26 + 680 * rn() * rn(), u = rn(); const int s = ri(4); const float x = s < 2 ? CITY_X * u : s == 2 ? -o - 14 : CITY_X + o, z = s == 0 ? -o - 14 : s == 1 ? CITY_Z + o : CITY_Z * u;
        if (!free_(x, z)) continue;
        if (s == 3 && hit(.5f)) walls(0, floorf(x), floorf(z), 24.0f + 4 * ri(6), 16, 0, 1 + ri(3), add(shed())); else if (hit(.45f)) house(floorf(x), floorf(z), 12, 12, hit(.5f)); else for (int q = 0; q < 3; q++) place(P_TREE + ri(3), x + 14 * rn(), 0, z + 14 * rn(), q);
    }
}
