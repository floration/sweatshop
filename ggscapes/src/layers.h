// layers.h - what a graph lays over its one sheet of ground: further layers, with a thickness and an underside, and whole cities out of
// the generators that have a program of their own. Included by graph.h, once there is an Eval.
#pragma once
#ifdef _MSC_VER
#pragma optimize("st", off) // small rather than fast
#pragma optimize("gs", on)
#endif

// ---- layers
static const float NO_LAYER = -1e8f;
static std::shared_ptr<Field> layerTops(const Graph& g, Eval& e, const Field& H) { // on the lattice: how high the highest layer is, or NO_LAYER
    std::shared_ptr<Field> o;
    for (size_t i = 0; i < g.n.size(); i++) {
        const Node& q = g.n[i];
        if (q.type != N_SLAB || q.off) continue;
        if (!o) o = std::make_shared<Field>(H.size(), NO_LAYER);
        std::shared_ptr<Field> h = q.in[0] >= 0 ? e.get(q.in[0]) : std::shared_ptr<Field>(), m = q.in[2] >= 0 ? e.get(q.in[2]) : h;
        for (size_t k = 0; k < H.size(); k++)
            if ((q.in[2] >= 0 ? (*m)[k] : q.v[2]) > .5f) (*o)[k] = tmax((*o)[k], (h ? (*h)[k] : q.v[0]) + (q.v[3] > .5f ? H[k] : 0));
    }
    return o;
}
struct SlabV { // a corner of a layer
    float x, z, top, bot, m, tx, tz, bx, bz, s, r; // m: the mask. t, b: how steep it is on top and below. s, r: which color
};
static SlabV slabMix(const SlabV& a, const SlabV& b, float t) {
    SlabV o;
    const float *p = &a.x, *q = &b.x;
    for (size_t i = 0; i < sizeof(SlabV) / 4; i++) (&o.x)[i] = p[i] + (q[i] - p[i]) * t;
    return o;
}
static void slabSkin(const std::vector<SlabV>& g, int side, int step, float y0, const float* v, plants::Mold& mo) { // side: corners along it, of which the first and the last are only there to look at
    const vec3 A = V(v[7], v[8], v[9]), B = V(v[10], v[11], v[12]), R = V(v[13], v[14], v[15]);
    auto put = [&](vec3 p, vec3 n, vec3 c) {
        n = norm(n);
        Vtx t = { { p.x, p.y - y0, p.z }, { (int8_t)(n.x * 127), (int8_t)(n.y * 127), (int8_t)(n.z * 127), 0 }, { (u8)(clampf(c.x, 0, 1) * 255), (u8)(clampf(c.y, 0, 1) * 255), (u8)(clampf(c.z, 0, 1) * 255), 255 } };
        mo.v.push_back(t);
    };
    auto rock = [&](float y, float r) { return R * (.78f + .34f * r + .10f * sinf(y * 1.9f + r * 7)); }; // in bands
    auto top = [&](const SlabV& q) {
        const vec3 n = norm(V(-q.tx, 1, -q.tz));
        put(V(q.x, q.top, q.z), n, mix(rock(q.top, q.r), mix(A, B, q.s) * (.9f + .2f * q.r), smooth(.55f, .75f, n.y)));
    };
    auto below = [&](const SlabV& q) { put(V(q.x, q.bot, q.z), V(q.bx, -1, q.bz), rock(q.bot, q.r) * .9f); };
    auto wall = [&](const SlabV& a, const SlabV& b, float in_x, float in_z) { // from a to b, looking away from the inside
        vec3 n = norm(V(b.z - a.z, 0, a.x - b.x));
        const bool turn = n.x * in_x + n.z * in_z > 0;
        if (turn) n = -n;
        const SlabV &l = turn ? b : a, &r = turn ? a : b;
        const vec3 p[4] = { V(l.x, l.top, l.z), V(r.x, r.top, r.z), V(r.x, r.bot, r.z), V(l.x, l.bot, l.z) };
        const float w[4] = { l.r, r.r, r.r, l.r };
        for (int i : { 0, 1, 2, 0, 2, 3 }) put(p[i], n, rock(p[i].y, w[i]));
    };
    for (int z = 1; z + step < side; z += step)
        for (int x = 1; x + step < side; x += step) {
            const SlabV* c[4] = { &g[z * side + x], &g[z * side + x + step], &g[(z + step) * side + x], &g[(z + step) * side + x + step] };
            for (int half = 0; half < 2; half++) {
                const SlabV* t[3] = { half ? c[3] : c[0], half ? c[1] : c[2], half ? c[2] : c[1] }; // seen from above against the clock
                SlabV p[4];
                int n = 0, cut[2] = { -1, -1 }, cuts = 0;
                for (int k = 0; k < 3; k++) {
                    const SlabV &a = *t[k], &b = *t[(k + 1) % 3];
                    if (a.m > .5f) p[n++] = a;
                    if ((a.m > .5f) != (b.m > .5f)) {
                        if (cuts < 2) cut[cuts++] = n;
                        p[n++] = slabMix(a, b, (.5f - a.m) / (b.m - a.m));
                    }
                }
                if (n < 3) continue;
                for (int k = 2; k < n; k++) {
                    top(p[0]), top(p[k - 1]), top(p[k]);
                    below(p[0]), below(p[k]), below(p[k - 1]);
                }
                if (cuts == 2) {
                    float mx = 0, mz = 0;
                    for (int k = 0; k < n; k++) mx += p[k].x / n, mz += p[k].z / n;
                    const SlabV &a = p[cut[0]], &b = p[cut[1]];
                    if (tmax(a.top - a.bot, b.top - b.bot) > .01f) wall(a, b, mx - (a.x + b.x) * .5f, mz - (a.z + b.z) * .5f);
                }
            }
        }
}
static void growLayer(Eval& e, const Node& q, const Field& H, bool endless, int tx, int tz, TileData& o) {
    const float* v = q.v;
    const int CH = 16, EACH = GN / CH; // so many pieces along a tile, so many cells of the lattice in each
    std::shared_ptr<Field> f[3];
    bool there[3];
    for (int k = 0; k < 3; k++) {
        if (q.in[k] >= 0) f[k] = e.get(q.in[k]);
        there[k] = q.in[k] >= 0 && e.point(q.in[k]); // it can be asked in between
    }
    int sub = 1 << (int)v[4];
    size_t much = 0;
    for (int z = 0; z < GN; z++)
        for (int x = 0; x < GN; x++) much += (f[2] ? (*f[2])[e.at(x, z)] : v[2]) > .5f;
    while (sub > 1 && much * sub * sub * 12 > 3300000) sub /= 2; // too much of it: coarser
    const float cell = GCELL / sub;
    const int side = EACH * sub + 3;
    const u32 ss = e.seed * 7919u + (u32)v[16] * 2657u + 9241u;
    for (int cz = 0; cz < CH; cz++)
        for (int cx = 0; cx < CH; cx++) {
            float most = f[2] ? 0 : v[2];
            for (int z = -1; z <= EACH + 1 && f[2]; z++)
                for (int x = -1; x <= EACH + 1; x++) most = tmax(most, (*f[2])[e.at(cx * EACH + x, cz * EACH + z)]);
            if (most <= .5f) continue;
            const float x0 = (cx + .5f) * EACH * GCELL, z0 = (cz + .5f) * EACH * GCELL;
            Spots s;
            for (int j = 0; j < side; j++)
                for (int i = 0; i < side; i++) {
                    double X = cx * EACH * GCELL + (i - 1) * cell, Z = cz * EACH * GCELL + (j - 1) * cell;
                    if (endless) X += tx * (double)TILE, Z += tz * (double)TILE;
                    else X -= floor(X / TILE) * TILE, Z -= floor(Z / TILE) * TILE;
                    s.x.push_back(X), s.z.push_back(Z);
                }
            const size_t N = s.x.size();
            Field w[3];
            for (int k = 0; k < 3; k++) {
                w[k].assign(N, v[k]);
                if (there[k]) e.run(q.in[k], s, w[k], false);
                else if (f[k])
                    for (size_t i = 0; i < N; i++) w[k][i] = e.between(*f[k], s.x[i], s.z[i]);
            }
            std::vector<SlabV> g(N);
            float y0 = 0;
            int in = 0;
            for (size_t i = 0; i < N; i++) {
                SlabV& c = g[i];
                c.x = ((int)(i % side) - 1) * cell - EACH * GCELL * .5f, c.z = ((int)(i / side) - 1) * cell - EACH * GCELL * .5f;
                c.m = w[2][i];
                c.top = w[0][i] + (v[3] > .5f ? e.between(H, s.x[i], s.z[i]) : 0);
                const float edge = lerpf(1, smooth(0, 1, (c.m - .5f) * 2), v[5]);
                c.s = clampf((e.layered(0, s.x[i], s.z[i], 32, 32, 3, .6f, 4243) - .5f) * 2.4f + .5f, 0, 1);
                c.r = e.layered(0, s.x[i], s.z[i], 9, 9, 3, .6f, ss + 5);
                c.bot = c.top - tmax(.02f, tmax(w[1][i], .02f) * edge + (v[6] > 0 ? v[6] * edge * e.layered(0, s.x[i], s.z[i], 18, 18, 4, .55f, ss) : 0));
                if (c.m > .5f) y0 += c.top, in++;
            }
            y0 = in ? floorf(y0 / in) : 0;
            Digest key;
            key.eat(v + 7, 9 * 4);
            key.num(cell);
            for (int j = 0; j < side; j++)
                for (int i = 0; i < side; i++) {
                    SlabV& c = g[j * side + i];
                    const int l = tmax(0, i - 1), r = tmin(side - 1, i + 1), u = tmax(0, j - 1), d = tmin(side - 1, j + 1);
                    c.tx = (g[j * side + r].top - g[j * side + l].top) / ((r - l) * cell), c.tz = (g[d * side + i].top - g[u * side + i].top) / ((d - u) * cell);
                    c.bx = (g[j * side + r].bot - g[j * side + l].bot) / ((r - l) * cell), c.bz = (g[d * side + i].bot - g[u * side + i].bot) / ((d - u) * cell);
                    const float k[5] = { c.top - y0, c.bot - y0, c.m, c.s, c.r };
                    key.eat(k, sizeof k);
                }
            auto h = grow::looseMesh(key.k, [&](plants::Mold& m, bool fine) { slabSkin(g, side, fine ? 1 : tmax(2, sub), y0, v, m); });
            if (!h) continue;
            o.hold.push_back(h);
            Part p;
            memset((void*)&p, 0, sizeof p);
            p.mesh = (u16)*h;
            p.mat = MAT_MODEL;
            p.p = V(x0, y0, z0);
            p.s = p.tint = V(1, 1, 1);
            p.bound = lib().m[*h].reach;
            p.seed = 1;
            p.tex = 4; // the grain the ground has
            p.ax = x0, p.az = z0, p.ar = -.001f; // belongs to a layer: roads and wires below neither clear it away nor take it along
            o.parts.push_back(p);
        }
}

// ---- cities. over: how much of the ground at each corner is the city's own, for the colors
static void putCity(const Node& q, const Field* m, Eval& e, bool endless, int tx, int tz, TileData& o, bool wet, std::vector<u8>& taken, std::vector<vec3>& col, std::vector<float>& cover, std::vector<TileP>& whose) {
    Recipe r;
    if (!cityRecipe(q.what, q.into, q.v, r)) return;
    const TileP d = cityTile(r, endless, tx, tz);
    const TileData& c = *d;
    auto at = [&](float x, float z) { return m ? (*m)[e.at((int)clampf(x / GCELL + .5f, 0, GN), (int)clampf(z / GCELL + .5f, 0, GN))] : 1.0f; };
    auto in = [&](float x) { return clampf(x, 0, TILE); };
    auto lift = [&](float x, float z) { return o.ground(in(x), in(z)) - c.ground(in(x), in(z)); };
    if (c.hang) o.hang = true;
    if (o.hang || c.base != 0) o.base = c.base;
    if (!wet && c.water > NO_WATER * .5f) o.water = c.water, o.waterCol = c.waterCol, o.glow = c.glow, o.see = c.see, o.deepDark = c.deepDark;
    for (int k = 0; k < GW * GW; k++) {
        const int p = e.at(k % GW, k / GW);
        const float w = m ? clampf((*m)[p], 0, 1) : 1;
        if (w <= 0) continue;
        o.road[k] = lerpf(o.road[k], c.road[k], w);
        o.town[k] = lerpf(o.town[k], c.town[k], w);
        o.wood[k] = lerpf(o.wood[k], c.wood[k], w);
        if (q.v[3] < .5f) continue;
        const u32 own = c.gpu[k].color;
        const float a = (own >> 24) / 255.0f, sum = w * a + (1 - w) * cover[k];
        if (sum > 0) col[k] = mix(col[k], unCol(own), w * a / sum);
        cover[k] = sum;
        whose[k] = w >= 1 && o.h[k] == c.h[k] ? d : TileP();
    }
    for (int k = 0; k < GN * GN; k++)
        if (c.road[k / GN * GW + k % GN] < 7 && at((k % GN) * GCELL, (k / GN) * GCELL) > .5f) taken[k] = 1;
    if (q.v[2] < .5f) return;
    o.hold.insert(o.hold.end(), c.hold.begin(), c.hold.end());
    for (Part p : c.parts) {
        const bool laid = !lib().m[p.mesh].name.compare(0, 5, "laid:");
        const float x = laid ? p.p.x : p.ax, z = laid ? p.p.z : p.az;
        if (at(x, z) <= .5f) continue;
        float up = lift(x, z);
        if (laid) { // it was made for the ground it lies on: where that is another one it cannot stay
            bool lies = true;
            const float R = p.bound * .6f;
            for (int k = 0; k < 9; k++) {
                const float X = x + (k % 3 - 1) * R, Z = z + (k / 3 - 1) * R;
                lies = lies && (X < 0 || Z < 0 || X > TILE || Z > TILE || (fabsf(lift(X, Z) - up) < .35f && at(X, Z) > .5f));
            }
            if (!lies) continue;
            const grow::Verts v = grow::vertsOf(p.mesh);
            for (u32 i = 0; i + 2 < v.n; i += 3) {
                const int a = (int)((p.p.x + (v.p[i].p[0] + v.p[i + 1].p[0] + v.p[i + 2].p[0]) / 3) / GCELL), b = (int)((p.p.z + (v.p[i].p[2] + v.p[i + 1].p[2] + v.p[i + 2].p[2]) / 3) / GCELL);
                if (a >= 0 && b >= 0 && a < GN && b < GN) taken[b * GN + a] = 1;
            }
        } else if (p.bound > 1.5f) {
            const int R = (int)(tmin(p.bound * .5f, 14.0f) / GCELL + .5f), a = (int)(p.p.x / GCELL), b = (int)(p.p.z / GCELL);
            for (int j = tmax(0, b - R); j <= tmin(GN - 1, b + R); j++)
                for (int i = tmax(0, a - R); i <= tmin(GN - 1, a + R); i++) taken[j * GN + i] = 1;
        }
        if (up != 0) p.p.y += up;
        o.parts.push_back(p);
    }
    for (int two = 0; two < 2; two++)
        for (vec3 l : two ? c.beacons : c.lamps) {
            if (at(l.x, l.z) <= .5f) continue;
            const float up = lift(l.x, l.z);
            if (up != 0) l.y += up;
            (two ? o.beacons : o.lamps).push_back(l);
        }
    o.nBuild += c.nBuild, o.nRoad += c.nRoad, o.nTree += c.nTree, o.nRide += c.nRide;
}
#ifdef _MSC_VER
#pragma optimize("", on)
#endif
