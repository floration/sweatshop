// ground.inl - part of struct App: the land as the graphics card wants it, and the two pictures of a map (bare, and in the armies' colors).
    void buildLand() { // the map in squares of 4 m, and the land beyond its edge, mirrored, rising into hills and coarser the further out
        static const int N = Land::N, V1 = World::HN + 1;
        struct Square { float x, z, cell; int ci, cj; };
        std::vector<Square> q;
        for (int j = 0; j < World::HN / N; j++)
            for (int i = 0; i < World::HN / N; i++) q.push_back({ i * N * World::CELL - World::HALF, j * N * World::CELL - World::HALF, World::CELL, i, j });
        for (const auto& ring : { P2{ 20, 3840 }, P2{ 40, 6400 }, P2{ 100, 9600 } }) {
            const float s = ring.x * N, in = ring.x == 20 ? 2560.0f : ring.x == 40 ? 3840.0f : 6400.0f;
            const int n = (int)(ring.y * 2 / s + .5f);
            for (int j = 0; j < n; j++)
                for (int i = 0; i < n; i++) {
                    const float x = i * s - ring.y, z = j * s - ring.y;
                    if (fabsf(x + s / 2) < in && fabsf(z + s / 2) < in) continue;
                    q.push_back({ x, z, ring.x, -1, -1 });
                }
        }
        auto fold = [](float x) { // the land is mirrored at its edge, again and again
            const float p = 4 * World::HALF;
            x = fmodf(x + World::HALF, p);
            if (x < 0) x += p;
            return (x > p / 2 ? p - x : x) - World::HALF;
        };
        auto high = [&](float x, float z) {
            const float out = tmax(0.0f, tmax(fabsf(x), fabsf(z)) - World::HALF);
            const float h = w->heightAt(fold(x), fold(z));
            return out <= 0 ? h : h + smooth(150, 4200, out) * (90 + 330 * World::vn(x / 1300, z / 1300, 7 + w->map));
        };
        Land l;
        l.v.resize(q.size() * Land::CORNERS), l.chunk.resize(q.size());
        gang().run((int)q.size(), 8, [&](int c) {
            const Square& s = q[c];
            TV* v = &l.v[(size_t)c * Land::CORNERS];
            auto r8 = [](float x) { return (u8)(sqrtf(clampf(x, 0, 1)) * 255 + .5f); };
            float lo = 1e9f, hi = -1e9f;
            for (int j = 0; j <= N; j++)
                for (int i = 0; i <= N; i++) {
                    const float x = s.x + i * s.cell, z = s.z + j * s.cell, y = high(x, z), e = s.cell;
                    const vec3 n = norm(V(high(x - e, z) - high(x + e, z), 2 * e, high(x, z - e) - high(x, z + e)));
                    const size_t at = (size_t)World::cornerAt(fold(z)) * V1 + World::cornerAt(fold(x));
                    const vec3 k = w->color[at];
                    const int bare = s.ci < 0 && w->bare[at] ? 0 : w->bare[at];
                    lo = tmin(lo, y), hi = tmax(hi, y);
                    v[j * (N + 1) + i] = { { x, y, z }, { (int8_t)(n.x * 127), (int8_t)(n.y * 127), (int8_t)(n.z * 127), (int8_t)(bare == 2 ? 127 : 0) }, { r8(k.x), r8(k.y), r8(k.z), (u8)(bare || s.ci < 0 ? 0 : 255) } };
                }
            TV* e = v + (N + 1) * (N + 1); // the skirts hide the cracks between fine and coarse
            const float drop = s.cell < 5 ? 12 : s.cell * 3;
            for (int side = 0; side < 4; side++)
                for (int i = 0; i <= N; i++) {
                    TV t = side == 0 ? v[i] : side == 1 ? v[N * (N + 1) + i] : side == 2 ? v[i * (N + 1)] : v[i * (N + 1) + N];
                    t.p[1] -= drop, *e++ = t;
                }
            Chunk& k = l.chunk[c];
            const float half = N * s.cell / 2;
            k.first = (u32)(c * Land::CORNERS), k.cell = s.cell, k.c = V(s.x + half, (lo + hi) / 2, s.z + half);
            k.r = sqrtf(half * half * 2 + (hi - lo) * (hi - lo) / 4) + drop;
        });
        R->setLand(l);
    }
    static float mapU(float x) { return (World::HALF - x) / (2 * World::HALF); }
    static float mapV(float z) { return (World::HALF - z) / (2 * World::HALF); }
    void makeMap() {
        const int S = Renderer::MAPW;
        base.resize(S * S), map.resize(S * S);
        gang().run(S, 8, [&](int y) {
            for (int x = 0; x < S; x++) {
                const float wx = World::HALF - (x + .5f) / S * 2 * World::HALF, wz = World::HALF - (y + .5f) / S * 2 * World::HALF, h = w->heightAt(wx, wz), e = 24;
                const vec3 n = norm(V(w->heightAt(wx - e, wz) - w->heightAt(wx + e, wz), 2 * e, w->heightAt(wx, wz - e) - w->heightAt(wx, wz + e)));
                vec3 c = w->color[(size_t)World::cornerAt(wz) * (World::HN + 1) + World::cornerAt(wx)];
                if (w->bareAt(wx, wz) == 2 || w->bareAt(wx + 4, wz) == 2 || w->bareAt(wx, wz + 4) == 2) c = mix(c, V(.62f, .56f, .47f), .75f);
                c = c * clampf(.34f + .90f * dot(n, norm(V(.50f, .75f, .50f))), .30f, 1.25f) * (.86f + .28f * smooth(-40, 120, h));
                auto q = [](float v) { return (u32)(sqrtf(clampf(v, 0, 1)) * 235); };
                base[(size_t)y * S + x] = q(c.x) | q(c.y) << 8 | q(c.z) << 16 | 0xff000000u;
            }
        });
    }
    void tintMap() { // wash the ground around each base in its army's color
        bool same = true;
        for (int i = 0; i < w->sites; i++) same = same && owners[i] == g.hold[i].owner;
        if (same && !newMap) {
            if (!mapSent) f.map = map.data(); // the last picture that carried it was never drawn
            return;
        }
        newMap = mapSent = false;
        for (int i = 0; i < w->sites; i++) owners[i] = g.hold[i].owner;
        const int S = Renderer::MAPW;
        gang().run(S, 8, [&](int y) {
            for (int x = 0; x < S; x++) {
                const float wx = World::HALF - (x + .5f) / S * 2 * World::HALF, wz = World::HALF - (y + .5f) / S * 2 * World::HALF;
                float a = 1e9f, b = 1e9f;
                int at = 0, at2 = 0;
                for (int i = 0; i < w->sites; i++) {
                    const float d = flat(V(wx, 0, wz) - w->site[i].p) + (World::vn(wx / 180, wz / 180, 3) - .5f) * 90;
                    if (d < a) b = a, at2 = at, a = d, at = i;
                    else if (d < b) b = d, at2 = i;
                }
                const u32 c = base[(size_t)y * S + x];
                vec3 k = V((c & 255) / 255.0f, (c >> 8 & 255) / 255.0f, (c >> 16 & 255) / 255.0f);
                const int own = owners[at];
                if (own >= 0) k = mix(k, V(k.y, k.y, k.y) * .25f + CREWCOL[own] * (.25f + .55f * k.y), .58f);
                if (b - a < 26 && owners[at2] != own) k = mix(k, V(1, .97f, .9f), .7f);
                auto q = [](float v) { return (u32)(clampf(v, 0, 1) * 255); };
                map[(size_t)y * S + x] = q(k.x) | q(k.y) << 8 | q(k.z) << 16 | 0xff000000u;
            }
        });
        f.map = map.data();
    }
    void travel(int to) { // to another map. Somebody has to start a war on it right away: nothing of the old one is valid any more
        if (w->map == to && !w->h.empty()) return;
        g.made.clear(), blocks = 0;
        w->make(to), buildLand(), makeMap();
        for (int& o : owners) o = -2;
        newMap = true;
    }
