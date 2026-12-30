// finish.inl - part of struct City: what is worked out once everything stands. Who gets rooms and doors, where to look for what, the pieces the card
// draws, and how much of the sky one sees from everywhere. This was nearly all of the time a city took, so all of it runs on several threads. The
// order must not show: the same number has to give the same city on every computer, so whatever depends on a neighbor is put off and done in turn.

struct Bins { // which masses may be at a place: one long list, and where the part of each square begins
    int w = 1; std::vector<u32> at; std::vector<int> v;
    struct Span { const int *a, *b; const int* begin() const { return a; } const int* end() const { return b; } };
    struct Row { const Bins* o; size_t k; Span operator[](int x) const { const u32* p = &o->at[k + x]; return { o->v.data() + p[0], o->v.data() + p[1] }; } };
    Row operator[](int z) const { return { this, (size_t)z * w }; }
};
std::vector<float> lid; // above this there is nothing at that place
Bins bin; // A tower that swings far is in there as a whole, as minus its number in tower - 1
template <class F> static void chunks(size_t n, F f) { const size_t C_ = 2048; spread((int)((n + C_ - 1) / C_), [&](int c) { for (size_t i = c * C_; i < tmin(n, (c + 1) * C_); i++) f(i); }); }

// ---- who gets rooms, where one walks in, and where the elevators go
struct Entry { vec3 p; int m, face; }; // p: on the sidewalk in front of it
std::vector<int> door0; // the entrances of building b are entry[door0[b]] up to door0[b + 1]
std::vector<Entry> entry; std::vector<std::vector<int>> rooms; // rooms: for every building the masses one can walk around in, the largest first
int useFor(const Look& l) const {
    static const int H[] = { T_SASH, T_BALC, T_BALC_B, T_BALC_C, T_BAY, T_SHUT, T_GARDEN, T_SCALLOP, T_HOUSE, T_CAPSULE, T_PUNCH, T_ARCH, T_GREENW, T_PANEL, T_TIN, T_PILA }, W[] = { T_FAB, T_FAB_PIPE, T_FAB_DUCT, T_FAB_WIN, T_DOCK, T_PLAIN, T_PIER, T_LOUVER, T_TRUSS };
    const int t = l.k[LK_MID]; if (t == T_DATA) return 4; if (t == T_GARAGE) return 5; if (l.k[LK_G0] == T_MALL || t == T_SHOP) return 3; for (int q : H) if (q == t) return 1; for (int q : W) if (q == t) return 2; return 0;
}
static bool meet(const Mass& a, const Mass& b) { return a.x0 < b.x1 && b.x0 < a.x1 && a.z0 < b.z1 && b.z0 < a.z1 && a.y0 < b.y1 - 12 && b.y0 < a.y1 - 12; }
static void outward(int f, vec3& o, vec3& s) { o = f == 0 ? V(-1, 0, 0) : f == 1 ? V(1, 0, 0) : f == 2 ? V(0, 0, -1) : V(0, 0, 1); s = f < 2 ? V(0, 0, 1) : V(1, 0, 0); }
static vec3 atDoor(const Mass& m, int f, int u) { const float c = (u + 8) * VX; return f == 0 ? V(m.x0 * VX, 0, m.z0 * VX + c) : f == 1 ? V(m.x1 * VX, 0, m.z0 * VX + c) : f == 2 ? V(m.x0 * VX + c, 0, m.z0 * VX) : V(m.x0 * VX + c, 0, m.z1 * VX); }
struct Turn { const std::vector<int>* rank; bool last; std::vector<const Mass*> near_; }; // rank: when the things that belong to no building are done. last: everything else is, so now it may depend on others
static bool holds(const Mass& m, int x, int z) { return x >= m.x0 && z >= m.z0 && x < m.x1 && z < m.z1; }
// can one stand in front of a wall, and step through it? 0: no, 1: yes, 2: that depends on what the house next to it turns out to be like
int doorway(const Mass& m, int id, int f, int u, Turn& turn) const {
    vec3 o, s; outward(f, o, s); const vec3 w = atDoor(m, f, u); std::vector<const Mass*>& l = turn.near_; l.clear();
    { // everything low within reach
        const vec3 a = w - o * 3.4f, b = w + o * 3; const float x0 = tmin(a.x, b.x) - fabsf(s.x), x1 = tmax(a.x, b.x) + fabsf(s.x), z0 = tmin(a.z, b.z) - fabsf(s.z), z1 = tmax(a.z, b.z) + fabsf(s.z); const int X0 = ifloor(x0 * 4), X1 = ifloor(x1 * 4), Z0 = ifloor(z0 * 4), Z1 = ifloor(z1 * 4);
        auto put = [&](int i) { const Mass& n = mass[i]; if (n.kind != K_EARTH && n.y0 < 12 && n.y1 > 0 && n.x0 <= X1 && n.x1 > X0 && n.z0 <= Z1 && n.z1 > Z0) l.push_back(&n); };
        const int a0 = ifloor((x0 + BM) / BIN), a1 = ifloor((x1 + BM) / BIN), b0 = ifloor((z0 + BM) / BIN), b1 = ifloor((z1 + BM) / BIN);
        if (a0 < 0 || b0 < 0 || a1 >= BX || b1 >= BZ) for (int i : far_) put(i);
        for (int b_ = tmax(0, b0); b_ <= tmin(BZ - 1, b1); b_++) for (int a_ = tmax(0, a0); a_ <= tmin(BX - 1, a1); a_++) for (int i : bin[b_][a_]) { if (i >= 0) { put(i); continue; } const Tower& t = tower[-i - 1]; if (t.lv.empty()) for (int k : t.all) put(k); else for (int k : t.lv[0]) put(k); }
    }
    for (float q : { 1.5f, 3.0f }) { const vec3 p = w + o * q; const int x = ifloor(p.x * 4), z = ifloor(p.z * 4); for (const Mass* n : l) if (n->kind == K_WALLS && n->y0 < 8 && holds(*n, x, z)) return 0; }
    for (float t_ : { -1.f, 0.f, 1.f }) for (float q : { .4f, 2.0f, 3.4f }) { const vec3 p = w - o * q + s * t_; const int x = ifloor(p.x * 4), z = ifloor(p.z * 4); for (const Mass* n : l) if (n->kind == K_SOLID && n->y0 < 10 && n->y1 > 2 && holds(*n, x, z)) return 0; } // nor onto the back of a glass lift, or the shop window of the neighbors
    static const int UP_[4] = { 1, 4, 7, 10 }; bool ground[20], walls_ = false; int k = 0; for (const Mass* n : l) walls_ |= n->kind == K_WALLS && n != &m; // in voxels: .1 m up there must be ground, and at .4, 1.1, 1.9 and 2.6 m nothing
    for (float q : { .3f, 1.0f, 1.7f, 2.4f }) for (float t_ = -.9f; t_ < 1; t_ += .45f, k++) { const vec3 p = w + o * q + s * t_; const int x = ifloor(p.x * 4), z = ifloor(p.z * 4); ground[k] = false; for (const Mass* n : l) if (n->kind != K_WALLS && holds(*n, x, z)) { if (n->y0 <= 0) ground[k] = true; for (int y : UP_) if (y >= n->y0 && y < n->y1) return 0; } }
    if (walls_) { k = 0;
        for (float q : { .3f, 1.0f, 1.7f, 2.4f }) for (float t_ = -.9f; t_ < 1; t_ += .45f, k++) { const vec3 p = w + o * q + s * t_; const int x = ifloor(p.x * 4), z = ifloor(p.z * 4);
            for (const Mass* n : l) if (n->kind == K_WALLS && n != &m && holds(*n, x, z)) {
                Mass as = *n; if (!n->bld || n->bld != m.bld) { if (!turn.last) return 2; const bool before_ = n->bld != m.bld ? n->bld < m.bld : (*turn.rank)[n - &mass[0]] < (*turn.rank)[id]; if (!before_) as.inner = as.bank = as.door[0] = as.door[1] = as.hole = 0; } // whoever comes later has no rooms yet
                if (vox(as, x - n->x0, 0 - n->y0, z - n->z0)) ground[k] = true; for (int y : UP_) if (vox(as, x - n->x0, y - n->y0, z - n->z0)) return 0; } }
    }
    for (int i = 0; i < k; i++) if (!ground[i]) return 0; return 1;
}
bool doors(Mass& m, int id, std::vector<Entry>& got, Turn& turn) const { // false: has to wait
    const int sx = m.x1 - m.x0, sz = m.z1 - m.z0, SH = shellOf(m), cn = looks[m.look].k[LK_CORNER];
    for (int f = 0; f < 4; f++) {
        const int L = f < 2 ? sz : sx, mid = ((L - 16) / 2) & ~3;
        for (int n = 0; n < tmax(15, L / 16 + 1); n++) {
            const int u = mid + (n & 1 ? 1 : -1) * ((n + 1) / 2) * 16; if (u + 4 < SH || u + 12 > L - SH || u < cn || u + 16 > L - cn) continue;
            const int ok = doorway(m, id, f, u, turn); if (ok == 2) return false; if (!ok) continue;
            Entry e = { V(0, 0, 0), id, f }; got.push_back(e); m.door[f >> 1] |= (u32)(u + 1) << (f & 1) * 16; break;
        }
    }
    return true;
}
bool elevators(Mass& m, int tall, std::vector<Entry>& got) const { // no door may open onto the back of them
    const int sx = m.x1 - m.x0, sz = m.z1 - m.z0, SH = shellOf(m), ix = sx - 2 * SH, iz = sz - 2 * SH;
    auto set = [&](int x, int z, int n, int f) { m.bank = (m.bank & 1u << 31) | (u32)x | (u32)z << 12 | (u32)(n - 1) << 24 | (u32)f << 26 | (u32)tall << 28; };
    if (tmin(ix, iz) >= 48) { int f = iz >= ix ? 3 : 1; for (int q : { 3, 2, 1, 0 }) if (doorOf(m, q) >= 0) f = q; const int n = tmax(1, tmin(4, (f < 2 ? iz : ix) / 34)), w = n * 14; if (f < 2) set((sx - 14) / 2, (sz - w) / 2, n, f); else set((sx - w) / 2, (sz - 14) / 2, n, f); return true; }
    for (int pass = 0; pass < 2; pass++) for (int f = 0; f < 4; f++) { // with its back to wall f
        const int deep = f < 2 ? ix : iz, along = f < 2 ? iz : ix; if (deep < 24 || along < 14) continue; if (!pass && doorOf(m, f ^ 1) < 0 && m.y0 == 0) continue;
        for (int k = 0; k < 3; k++) {
            const int a = SH + (k == 0 ? (along - 14) / 2 : k == 1 ? 0 : along - 14); bool ok = true;
            for (int g = 0; g < 4 && ok; g++) { const int d = doorOf(m, g); if (d < 0 || g == (f ^ 1)) continue; if (g == f) ok = d + 14 <= a || d + 2 >= a + 14; else { const int lo = f & 1 ? (f < 2 ? sx : sz) - SH - 18 : SH, hi = lo + 18; const bool near_ = (g & 1) ? (f < 2 ? sz : sx) - SH - (a + 14) < 7 : a - SH < 7; ok = !near_ || d + 14 <= lo || d + 2 >= hi; } }
            if (!ok) continue; const int b = f & 1 ? (f < 2 ? sx : sz) - SH - 14 : SH; if (f < 2) set(b, a, 1, f ^ 1); else set(a, b, 1, f ^ 1); return true;
        }
    }
    for (size_t k = 0; k < got.size() && got.size() > 1; k++) { std::vector<Entry> less = got; const int f = got[k].face; less.erase(less.begin() + k); const u32 was = m.door[f >> 1]; m.door[f >> 1] &= f & 1 ? 65535u : ~65535u; if (elevators(m, tall, less)) { got = less; return true; } m.door[f >> 1] = was; }
    return false;
}
static void bare(Mass& m) { m.inner = m.bank = m.door[0] = m.door[1] = m.hole = 0; }
static bool roomy(const Mass& m) { const int w = tmin(m.x1 - m.x0, m.z1 - m.z0), d = tmax(m.x1 - m.x0, m.z1 - m.z0), sh = w < 64 ? 8 : 12; return w - 2 * sh >= 16 && d - 2 * sh >= 24 && ((m.y1 - m.y0 - 12) >> 4) > 0; }
int furnish(int i, Turn& turn) { // doors, elevators, floors. 0: it stays shut, 1: done, 2: has to wait
    Mass& m = mass[i]; const int rows = (m.y1 - m.y0 - 12) >> 4; const Look& k = looks[m.look]; std::vector<Entry> got; m.bank = tmin(m.x1 - m.x0, m.z1 - m.z0) < 64 ? 1u << 31 : 0;
    if (m.y0 == 0 && !doors(m, i, got, turn)) { bare(m); return 2; }
    if ((!m.bld && got.empty()) || !elevators(m, m.y0 ? 1 : k.k[LK_G0] == T_LOBBY ? tmax(1, tmin(tmin(4, k.k[LK_GROW]), rows - 1)) : 1, got)) { m.door[0] = m.door[1] = m.bank = 0; return 0; }
    m.inner = tmin(rows, 65535) | (u32)useFor(k) << 16; return 1;
}
void interiors() {
    entry.clear(); rooms.assign(bld.size(), std::vector<int>()); gate = Gate(); now.assign(bld.size(), Sway()); const int N = (int)bld.size();
    std::vector<u32> at(N + 1, 0); std::vector<int> of; auto has = [&](const Mass& m) { return m.kind == K_WALLS && (m.bld || m.y0 == 0); }; for (const Mass& m : mass) if (has(m)) at[m.bld]++; { u32 s = 0; for (u32& a : at) { const u32 n = a; a = s; s += n; } of.resize(s); std::vector<u32> to(at); for (size_t i = 0; i < mass.size(); i++) if (has(mass[i])) of[to[mass[i].bld]++] = (int)i; }
    auto sorted = [&](int b, std::vector<std::pair<float, int>>& l) { l.clear(); for (u32 k = at[b]; k < at[b + 1]; k++) { const Mass& m = mass[of[k]]; l.push_back({ -((float)(m.x1 - m.x0) * (m.y1 - m.y0) * (m.z1 - m.z0)), of[k] }); } std::sort(l.begin(), l.end()); }; // the largest first
    std::vector<int> rank(mass.size(), 1 << 30); std::vector<std::pair<float, int>> low; std::vector<u8> later; // the low houses, of which there are thousands, belong to no building and are done one by one
    sorted(0, low); for (size_t r = 0; r < low.size(); r++) rank[low[r].second] = (int)r;
    Field<std::vector<int>> lot; lot.make(GX + 40, GZ + 40); // by the block they stand on
    auto cover = [&](const Mass& m, auto f) { auto to = [](int v, int n) { return tmax(0, tmin(n + 39, ifloor(v / (float)(CELL * 4)) + 20)); }; for (int j = to(m.z0, GZ); j <= to(m.z1, GZ); j++) for (int i = to(m.x0, GX); i <= to(m.x1, GX); i++) f(lot[j][i]); };
    for (size_t r = 0; r < low.size(); r++) { const Mass& m = mass[low[r].second]; if (roomy(m)) cover(m, [&](std::vector<int>& c) { c.push_back((int)r); }); }
    auto under = [&](int r, bool open_) { int first = 1 << 30; const Mass& m = mass[low[r].second]; cover(m, [&](std::vector<int>& c) { for (int q : c) { if (q >= r || q >= first) break; const Mass& n = mass[low[q].second]; if (meet(m, n) && (!open_ || n.inner)) first = q; } }); return first; }; // the first one before it that stands in the same place
    later.assign(low.size(), 0);
    chunks(low.size(), [&](size_t r) { static thread_local Turn turn; turn.rank = &rank; turn.last = false; const int i = low[r].second; later[r] = under((int)r, false) < 1 << 30 || (roomy(mass[i]) && furnish(i, turn) == 2); });
    Turn turn; turn.rank = &rank; turn.last = true; int waited = 0;
    for (size_t r = 0; r < low.size(); r++) if (later[r]) { waited++; const int q = under((int)r, true), i = low[r].second; if (q < 1 << 30) mass[i].hole = low[q].second + 1; else if (roomy(mass[i])) furnish(i, turn); }
    for (const auto& l : low) if (mass[l.second].inner) rooms[0].push_back(l.second);
    auto one = [&](int b, Turn& t) { // a whole building. false: has to wait
        static thread_local std::vector<std::pair<float, int>> l; sorted(b, l); std::vector<int>& in = rooms[b];
        for (const auto& e : l) { const int i = e.second; Mass& m = mass[i]; if (!roomy(m)) { for (int h : in) if (meet(m, mass[h])) { m.hole = h + 1; break; } continue; } bool ok = true; for (int h : in) if (meet(m, mass[h])) { ok = false; m.hole = h + 1; break; } if (!ok) continue; const int d = furnish(i, t); if (d == 2) { for (const auto& q : l) bare(mass[q.second]); in.clear(); return false; } if (d) in.push_back(i); }
        return true;
    };
    later.assign(N, 0); spread(N / 64 + 1, [&](int c) { static thread_local Turn t; t.rank = &rank; t.last = false; for (int b = tmax(1, c * 64); b < tmin(N, c * 64 + 64); b++) later[b] = !one(b, t); });
    for (int b = 1; b < N; b++) if (later[b]) waited++, one(b, turn);
    door0.assign(N + 1, 0); for (int b = 0; b < N; b++) { door0[b] = (int)entry.size(); for (int i : rooms[b]) for (int f = 0; f < 4; f++) { const Mass& m = mass[i]; const int u = doorOf(m, f); if (u < 0) continue; vec3 o, s; outward(f, o, s); Entry e = { atDoor(m, f, u) + o * 1.4f + V(0, .25f, 0), i, f }; entry.push_back(e); } } door0[N] = (int)entry.size();
    if (waited > 2000) LOG("      %d had to wait for their neighbors", waited);
}

void landings(const std::vector<std::vector<int>>& own_) { // nothing may stand on a roof where people get out of a glass lift: roll its furniture again until the way is free
    struct Free { int m; float x0, x1, z0, z1; }; std::vector<Free> way;
    for (const Lift& l : lift) for (size_t k = l.stop[0] > 1 ? 0 : 1; k < l.stop.size(); k++) {
        const float a = l.z - l.dir * 11.5f, b = l.z + (k ? 0 : l.dir * 7.5f), y = l.stop[k] - (k ? 1.25f : 0.f); Free f = { 0, l.x - 1.8f, l.x + 1.8f, tmin(a, b), tmax(a, b) };
        for (int i : own_[l.bld]) { const Mass& m = mass[i]; if (m.kind != K_WALLS || fabsf(m.y1 * VX - 2.75f - y) > .8f || m.x0 * VX > f.x1 || m.x1 * VX < f.x0 || m.z0 * VX > f.z1 || m.z1 * VX < f.z0) continue; f.m = i; way.push_back(f); }
    }
    std::vector<std::vector<int>> on(way.size()); { std::vector<int> ord(way.size()); for (size_t k = 0; k < ord.size(); k++) ord[k] = (int)k; std::stable_sort(ord.begin(), ord.end(), [&](int a, int b) { return way[a].m < way[b].m; }); for (size_t a = 0, b; a < ord.size(); a = b) { for (b = a; b < ord.size() && way[ord[b]].m == way[ord[a]].m;) b++; for (size_t k = a; k < b; k++) on[ord[k]].assign(ord.begin() + a, ord.begin() + b); } } // the others on the same roof
    for (size_t w_ = 0; w_ < way.size(); w_++) { const Free& w = way[w_]; Mass& m = mass[w.m]; const int n = tmax(1, (int)looks[m.look].k[LK_ROOFN]);
        for (int t_ = 0; t_ < 400; t_++) {
            bool ok = true; for (int f_ : on[w_]) { const Free& f = way[f_]; for (int e = tmax(0, (ifloor(f.z0 * 4) - m.z0) >> 4); e <= (ifloor(f.z1 * 4) - m.z0) >> 4 && ok; e++) for (int c = tmax(0, (ifloor(f.x0 * 4) - m.x0) >> 4); c <= (ifloor(f.x1 * 4) - m.x0) >> 4 && ok; c++) ok = hs3(c, e, m.seed + 5) % n != 0; }
            if (ok) break; m.seed = hs3(m.seed, t_, 21);
        } }
}
void finish() {
    { std::vector<std::vector<int>> of(bld.size()); std::vector<u8> glass(bld.size(), 0); for (const Lift& l : lift) glass[l.bld] = 1; for (size_t i = 0; i < mass.size(); i++) if (mass[i].bld && glass[mass[i].bld]) of[mass[i].bld].push_back((int)i); landings(of); }
    BX = (GX * CELL + BM + 2432) / BIN; BZ = (GZ * CELL + BM + 2432) / BIN; far_.clear(); tower.clear(); std::vector<int> isTower(bld.size(), -1);
    for (size_t i = 1; i < bld.size(); i++) if (bld[i].amp > 2) { isTower[i] = (int)tower.size(); Tower w; w.bld = (int)i; w.x0 = w.z0 = 1e9f; w.x1 = w.z1 = -1e9f; tower.push_back(w); }
    float high_ = 0; if (endless) high_ = 5300; else for (const Mass& m : mass) high_ = tmax(high_, m.y1 * VX); if (!endless) SKY_H = tmax(5600.f, high_ * 1.03f + 100), TOP_H = tmax(5300.f, high_);
    // where to look for them
    struct Reach { short a, b, c, d; }; auto reach = [&](float x0, float z0, float x1, float z1, float r) { Reach q = { (short)tmax(0, ifloor((x0 - r + BM) / BIN)), (short)tmin(BX - 1, ifloor((x1 + r + BM) / BIN)), (short)tmax(0, ifloor((z0 - r + BM) / BIN)), (short)tmin(BZ - 1, ifloor((z1 + r + BM) / BIN)) }; return q; };
    std::vector<Reach> to(mass.size()); chunks(mass.size(), [&](size_t i) { const Mass& m = mass[i]; const Reach no = { 0, -1, 0, -1 }; to[i] = m.kind == K_EARTH || isTower[m.bld] >= 0 ? no : reach(m.x0 * VX, m.z0 * VX, m.x1 * VX, m.z1 * VX, m.bld ? leanAt(bld[m.bld], m.y1 * VX) : 1.0f); });
    for (size_t i = 0; i < mass.size(); i++) {
        const Mass& m = mass[i]; if (m.kind == K_EARTH) continue;
        if (isTower[m.bld] >= 0) { Tower& w = tower[isTower[m.bld]]; w.x0 = tmin(w.x0, m.x0 * VX); w.z0 = tmin(w.z0, m.z0 * VX); w.x1 = tmax(w.x1, m.x1 * VX); w.z1 = tmax(w.z1, m.z1 * VX); w.all.push_back((int)i); }
        if (m.x0 < -BM * 4 || m.z0 < -BM * 4 || m.x1 > (BX * BIN - BM) * 4 || m.z1 > (BZ * BIN - BM) * 4) far_.push_back((int)i);
        const Bld& own_ = bld[m.bld]; const int w_ = m.x1 - m.x0, d_ = m.z1 - m.z0; // window cleaners hang on the flat sides of large ones
        const u32 g_ = endless ? m.seed : (u32)i;
        if (m.kind == K_WALLS && (own_.size == 5 || (own_.size && own_.size < 4)) && tmin(w_, d_) >= 96 && m.y1 - m.y0 > 400 && hs3(g_, 3, seed) % 5 < 2) { const int f = hs3(g_, 4, seed) & 3; const float k = .2f + .6f * hf(g_, 5, seed); Gondola g = { (int)m.bld, f == 0 ? m.x0 * VX : f == 1 ? m.x1 * VX : lerpf(m.x0 * VX, m.x1 * VX, k), f == 2 ? m.z0 * VX : f == 3 ? m.z1 * VX : lerpf(m.z0 * VX, m.z1 * VX, k), m.y0 * VX, m.y1 * VX - 3, f }; gondola.push_back(g); }
    }
    std::vector<Reach> wide_(tower.size());
    for (size_t k = 0; k < tower.size(); k++) {
        Tower& w = tower[k]; wide_[k] = reach(w.x0, w.z0, w.x1, w.z1, leanAt(bld[w.bld], 1e9f));
        if (w.all.size() > 6) for (int i : w.all) { const Mass& m = mass[i]; const int s0 = tmax(0, m.y0 / SLAB), s1 = tmax(0, (m.y1 - 1) / SLAB); if ((int)w.lv.size() <= s1) w.lv.resize(s1 + 1); for (int s = s0; s <= s1; s++) w.lv[s].push_back(i); }
    }
    { // counted first, then put there
        bin.w = BX; bin.at.assign((size_t)BX * BZ + 1, 0); auto each = [&](auto f) { for (size_t i = 0; i < to.size(); i++) for (int z = to[i].c; z <= to[i].d; z++) for (int x = to[i].a; x <= to[i].b; x++) f((size_t)z * BX + x, (int)i); for (size_t k = 0; k < wide_.size(); k++) for (int z = wide_[k].c; z <= wide_[k].d; z++) for (int x = wide_[k].a; x <= wide_[k].b; x++) f((size_t)z * BX + x, -(int)k - 1); };
        lid.assign((size_t)BX * BZ, 0); std::vector<float> peak_(tower.size(), 0); for (size_t k = 0; k < tower.size(); k++) for (int i : tower[k].all) peak_[k] = tmax(peak_[k], mass[i].y1 * VX);
        each([&](size_t q, int v) { bin.at[q]++; lid[q] = tmax(lid[q], v < 0 ? peak_[-v - 1] : mass[v].y1 * VX); }); u32 s = 0; for (u32& a : bin.at) { const u32 n = a; a = s; s += n; } bin.v.resize(s); std::vector<u32> next(bin.at); each([&](size_t q, int v) { bin.v[next[q]++] = v; });
    }
    lap("bins"); interiors(); lap("inside"); census();
    { // what the card draws: cut at every 64 m, or less often where that would be too many
        const float cutAt = 8000; int thick = 1; auto slabOf = [&](const Mass& m) { return m.bld && bld[m.bld].amp > 0 ? 256 * thick * tmax(1, (int)ceilf(bld[m.bld].H / cutAt)) : 0; };
        for (;; thick *= 2) { size_t want_ = 0; for (const Mass& m : mass) { const int s = slabOf(m); want_ += s ? (m.y1 - m.y0) / s + 1 : 1; } if (want_ < 3600000 || thick >= 16) break; }
        auto pieces = [&](const Mass& m, auto f) { const int cut_ = slabOf(m); for (int y = m.y0; y < m.y1;) { int e = tmin(m.y1, cut_ ? ((y + cut_) / cut_) * cut_ : m.y1); if (m.y1 - e < 16) e = m.y1; f(y, e); y = e; } };
        std::vector<u32> first(mass.size() + 1, 0); chunks(mass.size(), [&](size_t i) { u32 n = 0; pieces(mass[i], [&](int, int) { n++; }); first[i] = n; }); u32 s = 0; for (u32& a : first) { const u32 n = a; a = s; s += n; } box.resize(s);
        chunks(mass.size(), [&](size_t i) { const Mass& m = mass[i]; Box* b = &box[first[i]]; const u32 hole = m.hole ? first[m.hole - 1] + 1 : 0; pieces(m, [&](int y, int e) { const Box q = { m.x0, y, m.z0, m.x1 - m.x0, e - y, m.z1 - m.z0, m.y0, m.y1 - m.y0, m.look, m.bld, m.kind, m.seed, m.inner, m.bank, { m.door[0], m.door[1] }, hole }; *b++ = q; }); });
    }
    lap("boxes"); skylight(high_); lap("sky");
}

// ---- how much of the sky one sees from everywhere, against blocks of 16 m. From every place 24 rays go up. All 48 heights above one spot have the
// same rays but for where they begin, so they are followed together, one bit for each of them: what is in the way is known by column, from where to where
struct Run { u16 a, b; };
static int nextBit(const u64* w, int n, int y, bool set) { while (y < n) { const u64 v = (set ? w[y >> 6] : ~w[y >> 6]) & ~0ull << (y & 63); if (v) return tmin(n, (y & ~63) + ctz64(v)); y = (y | 63) + 1; } return n; }
void skylight(float high_) {
    const int ny = 360, nx = GX * 6 / SK, nz = GZ * 6 / SK, NW = 6; const float U = 16.f * SK, VY = tmax(16.f, ceilf(high_ / 350)); // giant cities: of larger ones, and high ones: of higher ones
    std::vector<u64> full((size_t)nx * nz * NW, 0); top.assign((size_t)HX * HZ, 0);
    for (const Mass& m : mass) {
        if (m.kind == K_EARTH || m.kind == K_SLAB) continue;
        const bool hangs = !m.bld && m.y0 > 20 * 4; // roads up in the air are no reason to think everything below them is wall
        const float x0 = m.x0 * VX, x1 = m.x1 * VX, z0 = m.z0 * VX, z1 = m.z1 * VX, y0 = m.y0 * VX, y1 = m.y1 * VX;
        if (!hangs) { const int a = tmax(0, ifloor(x0 / 8 + .5f)), b = tmin(HX, ifloor(x1 / 8 + .5f)); if (a < b) for (int z = tmax(0, ifloor(z0 / 8 + .5f)); z < tmin(HZ, ifloor(z1 / 8 + .5f)); z++) for (int x = a; x < b; x++) top[z * HX + x] = tmax(top[z * HX + x], y1); }
        const int a = tmax(0, ifloor(x0 / U + .5f)), b = tmin(nx, ifloor(x1 / U + .5f)), c = tmax(0, ifloor(z0 / U + .5f)), d = tmin(nz, ifloor(z1 / U + .5f)), p = tmax(0, ifloor(y0 / VY + .5f)), q = tmin(ny, ifloor(y1 / VY + .5f)); if (a >= b || c >= d || p >= q) continue;
        u64 w[NW]; for (int k = 0; k < NW; k++) { const int lo = tmax(0, p - k * 64), hi = tmin(64, q - k * 64); w[k] = lo >= hi ? 0 : (hi == 64 ? ~0ull : (1ull << hi) - 1) & ~0ull << lo; }
        for (int z = c; z < d; z++) for (int x = a; x < b; x++) { u64* f = &full[((size_t)z * nx + x) * NW]; for (int k = p >> 6; k <= (q - 1) >> 6; k++) f[k] |= w[k]; }
    }
    struct Column { Run r; u32 more; }; std::vector<Column> col((size_t)nx * nz); std::vector<std::vector<Run>> more(nz); std::vector<int> peak(nz, 0); // the lowest run, and where the others are: how many << 24
    spread(nz, [&](int z) { for (int x = 0; x < nx; x++) { const u64* w = &full[((size_t)z * nx + x) * NW]; Column c = { { 0, 0 }, 0 }; u32 n = 0, at = (u32)more[z].size(); for (int y = 0;;) { const int a = nextBit(w, ny, y, true); if (a >= ny) break; const int b = nextBit(w, ny, a, false); const Run r = { (u16)a, (u16)b }; if (!n++) c.r = r; else more[z].push_back(r); peak[z] = tmax(peak[z], b); y = b; } if (n > 1) c.more = at | (n - 1) << 24; col[(size_t)z * nx + x] = c; } });
    const int most = *std::max_element(peak.begin(), peak.end()); lap("heights");
    std::vector<float> T; for (float t_ = 6, st = 8; t_ < 3000; t_ += st, st *= 1.06f) T.push_back(t_); const int NT = (int)T.size(); int nearT = 0; while (nearT < NT && T[nearT] < 24 * SK) nearT++;
    vec3 dir[24]; float up[3]; for (int q = 0; q < 24; q++) { const float e = (q % 3 + .5f) / 3, a = (q / 3 + (q % 3) * .33f) * 2 * PI / 8, y = .12f + .86f * e, c = sqrtf(1 - y * y); dir[q] = V(cosf(a) * c, y, sinf(a) * c); up[q % 3] = y; }
    // how many of the 48 are still below layer Y, after every step; and before the first
    std::vector<u8> less((size_t)3 * NT * (ny + 1)), start(ny + 1); std::vector<int> lowest(3 * NT); auto tell = [&](u8* o, auto f) { int j = 0; for (int Y = 0; Y <= ny; Y++) { while (j < SY && f(j) < Y) j++; o[Y] = (u8)j; } };
    for (int e = 0; e < 3; e++) for (int s = 0; s < NT; s++) { auto f = [&](int j) { return ifloor((levelY(j) + 3 + up[e] * T[s]) / VY); }; tell(&less[(size_t)(e * NT + s) * (ny + 1)], f); lowest[e * NT + s] = f(0); } tell(start.data(), [&](int j) { return tmin(ny - 1, ifloor((levelY(j) + 3) / VY)); });
    u64 below[SY + 1]; for (int j = 0; j <= SY; j++) below[j] = (1ull << j) - 1;
    std::vector<short> across((size_t)24 * NT * SX); for (int q = 0; q < 24; q++) for (int s = 0; s < NT; s++) for (int i = 0; i < SX; i++) { const int x = ifloor(((i + .5f) * 24 * SK + dir[q].x * T[s]) / U); across[((size_t)q * NT + s) * SX + i] = (short)(x < 0 || x >= nx ? -1 : x); }
    sky.resize((size_t)SX * SY * SZ);
    spread(SZ, [&](int k) {
        const float pz = (k + .5f) * 24 * SK; std::vector<u64> shut((size_t)24 * SX, 0), own(SX); const int zp = ifloor(pz / U);
        auto among = [&](const Column& c, int z, const u8* l) { u64 m = below[l[c.r.b]] & ~below[l[c.r.a]]; if (c.more) { const Run* r = &more[z][c.more & 0xffffff]; for (u32 n = c.more >> 24; n--; r++) m |= below[l[r->b]] & ~below[l[r->a]]; } return m; };
        for (int i = 0; i < SX; i++) own[i] = among(col[(size_t)zp * nx + ifloor((i + .5f) * 24 * SK / U)], zp, start.data()); // those that are in a wall themselves
        for (int q = 0; q < 24; q++) { const int e = q % 3; u64* sh = &shut[(size_t)q * SX];
            for (int s = 0; s < NT; s++) {
                const int z = ifloor((pz + dir[q].z * T[s]) / U), lo = lowest[e * NT + s]; if (z < 0 || z >= nz || lo >= most) break; if (lo >= peak[z]) continue;
                const u8* l = &less[(size_t)(e * NT + s) * (ny + 1)]; const short* X = &across[((size_t)q * NT + s) * SX]; const Column* c = &col[(size_t)z * nx];
                int i0 = 0, i1 = SX; while (i0 < i1 && X[i0] < 0) i0++; while (i1 > i0 && X[i1 - 1] < 0) i1--;
                if (s < nearT) { for (int i = i0; i < i1; i++) { const Column& o = c[X[i]]; if (!o.r.b) continue; sh[i] |= among(o, z, l) & ~(own[i] & among(o, z, start.data())); } }
                else for (int i = i0; i < i1; i++) { const Column& o = c[X[i]]; if (o.r.b > lo || o.more) sh[i] |= among(o, z, l); }
            } }
        for (int i = 0; i < SX; i++) { u64 any = 0; for (int q = 0; q < 24; q++) any |= shut[(size_t)q * SX + i];
            for (int j = 0; j < SY; j++) { u8& o = sky[((size_t)k * SY + j) * SX + i]; if (!(any >> j & 1)) { o = 255; continue; } float sum = 0, all = 0; for (int q = 0; q < 24; q++) { const float y = up[q % 3]; all += y; if (!(shut[(size_t)q * SX + i] >> j & 1)) sum += y; } o = (u8)(sum / all * 255); } }
    });
}
