// scapebake.h - what goes into assets\scapes.pak, see scapes.cpp. The game reads it in src\scapes.h:
//   "LAS1", how many pieces; each piece: name 16 bytes, numbers a b c d, how long it is unpacked and packed, the packed bytes (Windows' own LZMS)
//   land (a = corners along a side, b = of the colors, c = lowest in 1/16 m): heights in 1/16 m as the difference to what the neighbors promise, low
//     bytes then high bytes; then red, green, blue, each as the difference to the left
//   model (a b = corners and triangles' corners, c = reach in mm, d = which fineness 0 1 2): x y z as 1/32767 of the reach, normals, material, r g b,
//     every one of them in a row of its own; then the corners' numbers as the difference to the one before
#define Piece PakPiece // ggscapes has one of its own
struct Want {
    const char *name, *from; // "mesh:x" out of the library, or a preset with a seed
    int seed;
    int kind; // see below
    float size;
};
enum { TREE, CACTUS, PLANT, STONE, HOUSE, WORKS };
static const Want WANT[] = {
    // red desert
    { "saguaro", "saguaro", 7, CACTUS, 1 }, { "saguaro2", "saguaro", 21, CACTUS, 1.2f }, { "ocotillo", "ocotillo", 7, TREE, 1 }, { "agave", "agave", 7, CACTUS, 1 }, { "joshua", "mesh:joshua", 0, CACTUS, 1 }, { "tumble", "heather", 7, PLANT, 1 },
    { "acacia", "acacia", 7, TREE, 1 }, { "tower", "layered tower", 7, STONE, 1 }, { "tower2", "layered tower", 31, STONE, 1.5f }, { "balance", "balancing rock", 7, STONE, 1 }, { "redrock", "layered tower", 12, STONE, .35f },
    // forest
    { "oak", "oak", 7, TREE, 1 }, { "oak2", "oak", 19, TREE, 1.15f }, { "birch", "birch clump", 7, TREE, 1 }, { "treefern", "tree fern", 7, TREE, 1.3f }, { "pine", "old pine", 7, TREE, 1 }, { "poplar", "poplar", 7, TREE, 1 }, { "fern", "forest fern", 7, PLANT, 1.2f }, { "bracken", "bracken", 7, PLANT, 1 },
    { "bigleaf", "big leaves", 7, PLANT, .8f }, { "grass", "tall grass", 7, PLANT, 1 }, { "banana", "banana plant", 7, TREE, 1 }, { "log", "fallen log", 7, STONE, 1 }, { "mossrock", "mossy boulder", 7, STONE, 1 },
    // snow
    { "spruce", "spruce in snow", 7, TREE, 1 }, { "spruce2", "spruce in snow", 23, TREE, 1.3f }, { "fir", "tall thin fir", 7, TREE, 1 }, { "larch", "bare in winter", 7, TREE, .8f }, { "slate", "slate slab", 7, STONE, 1 }, { "standing", "standing stone", 7, STONE, 1 }, { "heath", "red fescue", 7, PLANT, 1 },
    // ash
    { "burnt", "mesh:burnt_tree", 0, TREE, 1 }, { "dead", "bare in winter", 31, TREE, .7f }, { "granite", "chipped granite", 7, STONE, 1 }, { "granite2", "chipped granite", 19, STONE, 1.7f },
    // towns
    { "townhouse", "town house", 7, HOUSE, 1 }, { "townhouse2", "town house", 15, HOUSE, 1 }, { "flats", "flats with balconies", 7, HOUSE, 1 }, { "block", "apartment block", 7, HOUSE, 1 }, { "ruin", "ruined house", 7, HOUSE, 1 }, { "ruin2", "ruined house", 18, HOUSE, 1 },
    { "bombed", "bombed-out block", 7, HOUSE, 1 }, { "rubblewall", "crumbling wall", 7, HOUSE, 1 }, { "watch", "broken watchtower", 7, HOUSE, 1 }, { "bridge", "stone bridge", 7, HOUSE, 1 }, { "lamp", "old street lamp", 7, WORKS, 1 },
    // works
    { "warehouse", "warehouse", 7, WORKS, 1 }, { "sawtooth", "sawtooth factory", 7, WORKS, 1 }, { "refinery", "small refinery", 7, WORKS, 1 }, { "furnace", "blast furnace", 7, WORKS, 1 }, { "tanks", "storage tanks", 7, WORKS, 1 }, { "chimney", "factory chimney", 7, HOUSE, 1 },
    { "cooling", "cooling towers", 7, HOUSE, 1 }, { "silos", "cement silos", 7, HOUSE, 1 }, { "boiler", "boiler house", 7, WORKS, 1 }, { "conveyor", "conveyor", 7, WORKS, 1 }, { "heap", "ore heap and stacker", 7, WORKS, 1 }, { "digger", "excavator", 7, WORKS, 1 }, { "dumper", "dump truck", 7, WORKS, 1 },
    { "genset", "generator", 7, WORKS, 1 }, { "pumpjack", "pumpjack", 7, WORKS, 1 }, { "rig", "drilling rig", 7, WORKS, 1 }, { "pipes", "pipe bridge", 7, WORKS, 1 }, { "drums", "rusty drums", 7, WORKS, 1 }, { "containers", "shipping containers", 7, WORKS, 1 }, { "boxcrane", "container crane", 7, WORKS, 1 },
    { "crane", "tower crane", 7, WORKS, 1 }, { "goods", "goods wagon", 7, WORKS, 1 }, { "tankcar", "tank wagon", 7, WORKS, 1 }, { "coalcar", "coal wagon", 7, WORKS, 1 }, { "engine", "diesel engine", 7, WORKS, 1 }, { "launcher", "heavy launcher", 7, WORKS, 1 }, { "launchpad", "launch pad", 7, WORKS, 1 },
    { "fuel", "fuel tanks", 7, WORKS, 1 }, { "domes", "row of habitats", 7, WORKS, 1 }, { "dish", "radio telescope", 7, WORKS, 1 }, { "satdish", "satellite dish", 7, WORKS, 1 }, { "relay", "relay tower", 7, WORKS, 1 }, { "lattice", "lattice cell tower", 7, WORKS, 1 }, { "mast", "radio mast", 7, WORKS, 1 },
    { "carwreck", "wrecked car", 7, WORKS, 1 }, { "pickup", "forgotten pickup", 7, WORKS, 1 }, { "truckwreck", "mesh:truck_wreck", 0, WORKS, 1 }, { "substation", "substation", 7, WORKS, 1 },
};
static const int WANTS = sizeof WANT / sizeof WANT[0];
static std::vector<Vtx> modelOf(const Want& w, bool fine) {
    std::vector<Vtx> v;
    if (!strncmp(w.from, "mesh:", 5)) {
        int m = plants::meshOf(w.from + 5);
        if (m < 0) { printf("no mesh %s\n", w.from); return v; }
        if (!fine && lib().m[m].far_ >= 0) m = lib().m[m].far_;
        const grow::Verts q = grow::vertsOf(m);
        v.assign(q.p, q.p + q.n);
    } else {
        const grow::Preset* p = grow::preset(w.from);
        if (!p) { printf("nothing is called %s\n", w.from); return v; }
        v = *grow::growNow(grow::madeOf(*p, (u32)w.seed), fine);
    }
    for (Vtx& q : v) for (float& x : q.p) x *= w.size;
    return v;
}
static void count() {
    each(WANTS, [&](int i) {
        const std::vector<Vtx> a = modelOf(WANT[i], true), b = modelOf(WANT[i], false);
        vec3 lo = V(1e9f, 1e9f, 1e9f), hi = -lo;
        for (const Vtx& q : a) lo = V(tmin(lo.x, q.p[0]), tmin(lo.y, q.p[1]), tmin(lo.z, q.p[2])), hi = V(tmax(hi.x, q.p[0]), tmax(hi.y, q.p[1]), tmax(hi.z, q.p[2]));
        printf("%-11s %6d %6d triangles, x %5.1f..%5.1f y %5.1f..%5.1f z %5.1f..%5.1f\n", WANT[i].name, (int)a.size() / 3, (int)b.size() / 3, lo.x, hi.x, lo.y, hi.y, lo.z, hi.z);
    });
}

struct Corner { // as the game wants it
    float p[3];
    int8_t n[3];
    u8 mat, c[3];
};
enum { LEAF = 90, BARK = 13, ROCK = 14, CONCRETE = 7, HULL = 2, PLAIN = 0, GLOW = 127 }; // the game's materials, see its mold.h
static Corner turned(const Vtx& v, int kind) {
    Corner o;
    memcpy(o.p, v.p, 12);
    const vec3 n = norm(V(v.n[0], v.n[1], v.n[2]));
    o.n[0] = (int8_t)(n.x * 127), o.n[1] = (int8_t)(n.y * 127), o.n[2] = (int8_t)(n.z * 127);
    const float r = v.c[0] / 255.0f, g = v.c[1] / 255.0f, b = v.c[2] / 255.0f;
    o.c[0] = (u8)(powf(r, 2.2f) * 255 + .5f), o.c[1] = (u8)(powf(g, 2.2f) * 255 + .5f), o.c[2] = (u8)(powf(b, 2.2f) * 255 + .5f);
    const bool leaf = g >= r * .97f && !(r > .55f && b > .5f && v.p[1] < 6 && kind == TREE && fabsf(r - g) < .05f && fabsf(g - b) > .03f);
    if (v.n[3] == 127) o.mat = GLOW;
    else if (kind == PLANT || (kind == TREE && leaf)) o.mat = LEAF;
    else o.mat = kind == TREE ? BARK : kind == CACTUS ? PLAIN : kind == STONE ? ROCK : kind == HOUSE ? CONCRETE : HULL;
    return o;
}
// a tree so far away that only its outline is left: rings round its crown, as wide and as colored as the leaves are at that height
static std::vector<Corner> outline(const std::vector<Corner>& v) {
    static const int RINGS = 6, SIDES = 7;
    float lo = 1e9f, hi = -1e9f;
    for (const Corner& q : v) if (q.mat == LEAF) lo = tmin(lo, q.p[1]), hi = tmax(hi, q.p[1]);
    std::vector<Corner> o;
    if (hi <= lo) return o;
    struct R { vec3 mid, c; float r, y; } ring[RINGS];
    for (int i = 0; i < RINGS; i++) {
        R& q = ring[i];
        const float y = q.y = lerpf(lo, hi, i / (RINGS - 1.0f)), band = (hi - lo) * .14f;
        vec3 mid = V(0, 0, 0), c = V(0, 0, 0);
        int n = 0;
        std::vector<float> far_;
        for (const Corner& k : v) if (k.mat == LEAF && fabsf(k.p[1] - y) < band) mid += V(k.p[0], 0, k.p[2]), c += V(k.c[0], k.c[1], k.c[2]), n++;
        n = tmax(n, 1), q.mid = mid * (1.0f / n), q.c = c * (1.0f / n);
        for (const Corner& k : v) if (k.mat == LEAF && fabsf(k.p[1] - y) < band) far_.push_back(len(V(k.p[0], 0, k.p[2]) - q.mid));
        std::sort(far_.begin(), far_.end());
        q.r = far_.empty() ? .1f : far_[far_.size() * 3 / 4] * (i == 0 || i == RINGS - 1 ? .45f : 1.0f);
    }
    auto at = [&](int i, int a) {
        const R& q = ring[i];
        const float t = 2 * PI * a / SIDES + i * .5f, w = q.r * (1 + .18f * sinf(a * 2.4f + i * 1.7f));
        const vec3 p = q.mid + V(cosf(t) * w, q.y, sinf(t) * w), n = norm(V(cosf(t), lerpf(-.35f, .9f, i / (RINGS - 1.0f)), sinf(t)));
        Corner k;
        k.p[0] = p.x, k.p[1] = p.y, k.p[2] = p.z, k.n[0] = (int8_t)(n.x * 127), k.n[1] = (int8_t)(n.y * 127), k.n[2] = (int8_t)(n.z * 127), k.mat = LEAF;
        const float s = .72f + .16f * sinf(a * 3.1f + i); // it is darker than single leaves are: they shade each other
        k.c[0] = (u8)(q.c.x * s), k.c[1] = (u8)(q.c.y * s), k.c[2] = (u8)(q.c.z * s);
        return k;
    };
    auto tri = [&](Corner a, Corner b, Corner c) { o.push_back(a), o.push_back(b), o.push_back(c); };
    for (int i = 0; i + 1 < RINGS; i++)
        for (int a = 0; a < SIDES; a++) tri(at(i, a), at(i, a + 1), at(i + 1, a)), tri(at(i, a + 1), at(i + 1, a + 1), at(i + 1, a));
    for (int a = 1; a + 1 < SIDES; a++) tri(at(RINGS - 1, 0), at(RINGS - 1, a), at(RINGS - 1, a + 1));
    if (lo > .8f) { // the trunk
        vec3 c = V(40, 32, 24);
        int n = 0;
        vec3 sum = V(0, 0, 0);
        for (const Corner& k : v) if (k.mat == BARK) sum += V(k.c[0], k.c[1], k.c[2]), n++;
        if (n) c = sum * (1.0f / n);
        for (int a = 0; a < 3; a++) {
            auto q = [&](int s, bool top) {
                const float t = 2 * PI * s / 3, w = top ? .12f : .30f;
                Corner k;
                k.p[0] = ring[0].mid.x * top + cosf(t) * w, k.p[1] = top ? lo + .5f : -.5f, k.p[2] = ring[0].mid.z * top + sinf(t) * w, k.n[0] = (int8_t)(cosf(t) * 127), k.n[1] = 0, k.n[2] = (int8_t)(sinf(t) * 127), k.mat = BARK;
                k.c[0] = (u8)c.x, k.c[1] = (u8)c.y, k.c[2] = (u8)c.z;
                return k;
            };
            tri(q(a, 0), q(a + 1, 0), q(a, 1)), tri(q(a + 1, 0), q(a + 1, 1), q(a, 1));
        }
    }
    return o;
}

static std::vector<u8> squeezed(const std::vector<u8>& in) {
    COMPRESSOR_HANDLE h = 0;
    if (!CreateCompressor(COMPRESS_ALGORITHM_LZMS, 0, &h)) fatal("no compressor");
    SIZE_T n = 0;
    Compress(h, in.data(), in.size(), 0, 0, &n);
    std::vector<u8> o(n);
    if (!Compress(h, in.data(), in.size(), o.data(), o.size(), &n)) fatal("it could not be packed");
    CloseCompressor(h), o.resize(n);
    return o;
}
struct Piece {
    std::string name;
    int a = 0, b = 0, c = 0, d = 0;
    std::vector<u8> raw, packed;
};
static Piece landPiece(const char* name, const char* from, int ox, int oz, float tall) {
    Land l;
    survey(from, ox, oz, tall, 1, l); // every second corner of ggscapes' own, 4 m apart
    std::vector<float> s(l.h);
    std::nth_element(s.begin(), s.begin() + s.size() / 2, s.end());
    const float mid = s[s.size() / 2];
    for (float& h : l.h) h -= mid;
    facts(name, l, 4), picture(std::string("shots\\bake_") + name + ".png", l, 4);
    Piece p;
    const int n = l.n, m = (n - 1) / 2 + 1;
    std::vector<int> q(l.h.size());
    int lo = 1 << 30;
    for (size_t i = 0; i < q.size(); i++) q[i] = (int)floorf(l.h[i] * 16 + .5f), lo = tmin(lo, q[i]);
    p.name = name, p.a = n, p.b = m, p.c = lo;
    std::vector<u16> e(q.size());
    for (int z = 0; z < n; z++)
        for (int x = 0; x < n; x++) {
            const size_t i = (size_t)z * n + x;
            const int a = x ? q[i - 1] - lo : 0, b = z ? q[i - n] - lo : 0, c = x && z ? q[i - n - 1] - lo : 0, guess = x && z ? a + b - c : x ? a : b, d = q[i] - lo - guess;
            e[i] = (u16)(d << 1 ^ d >> 31); // small numbers, whichever way it goes
        }
    for (u16 v : e) p.raw.push_back((u8)v);
    for (u16 v : e) p.raw.push_back((u8)(v >> 8));
    for (int k = 0; k < 3; k++) {
        int was = 0;
        for (int z = 0; z < m; z++)
            for (int x = 0; x < m; x++) {
                const vec3 c = l.c[(size_t)z * 2 * n + x * 2];
                const int v = (int)(clampf(k == 0 ? c.x : k == 1 ? c.y : c.z, 0, 1) * 127 + .5f) * 2; // seven bits will do
                p.raw.push_back((u8)(v - was)), was = v;
            }
    }
    return p;
}
static Piece modelPiece(const Want& w, int fineness, const std::vector<Corner>& v) {
    Piece p;
    p.name = w.name, p.d = fineness;
    float reach = .001f;
    for (const Corner& q : v) for (float x : q.p) reach = tmax(reach, fabsf(x));
    struct K { i16 p[3]; int8_t n[3]; u8 mat, c[3], none; };
    std::vector<K> one;
    std::vector<int> ix;
    u32 size = 64;
    while (size < v.size() * 2) size *= 2;
    std::vector<int> tab(size, -1);
    for (const Corner& q : v) {
        K k = {};
        for (int i = 0; i < 3; i++) k.p[i] = (i16)floorf(q.p[i] / reach * 32767 + .5f), k.n[i] = (int8_t)(q.n[i] & ~3), k.c[i] = (u8)(q.c[i] & (q.c[i] > 24 ? ~1 : ~0));
        k.mat = q.mat;
        u32 h = 2166136261u;
        for (size_t i = 0; i < sizeof k; i++) h = (h ^ ((u8*)&k)[i]) * 16777619u;
        h ^= h >> 15;
        u32 at = h & (size - 1);
        while (tab[at] >= 0 && memcmp(&one[tab[at]], &k, sizeof k)) at = (at + 1) & (size - 1);
        if (tab[at] < 0) tab[at] = (int)one.size(), one.push_back(k);
        ix.push_back(tab[at]);
    }
    p.a = (int)one.size(), p.b = (int)ix.size(), p.c = (int)(reach * 1000 + .5f);
    for (int i = 0; i < 3; i++) {
        i16 was = 0;
        std::vector<u8> hi;
        for (const K& k : one) { const u16 d = (u16)(k.p[i] - was); was = k.p[i], p.raw.push_back((u8)d), hi.push_back((u8)(d >> 8)); }
        p.raw.insert(p.raw.end(), hi.begin(), hi.end());
    }
    for (int i = 0; i < 3; i++) for (const K& k : one) p.raw.push_back((u8)k.n[i]);
    for (const K& k : one) p.raw.push_back(k.mat);
    for (int i = 0; i < 3; i++) for (const K& k : one) p.raw.push_back(k.c[i]);
    std::vector<u8> mid, hi;
    int was = 0;
    for (int i : ix) { const int d = i - was; const u32 e = (u32)(d << 1 ^ d >> 31); was = i, p.raw.push_back((u8)e), mid.push_back((u8)(e >> 8)), hi.push_back((u8)(e >> 16)); }
    p.raw.insert(p.raw.end(), mid.begin(), mid.end()), p.raw.insert(p.raw.end(), hi.begin(), hi.end());
    return p;
}
static void bake() {
    std::vector<Piece> all;
    all.push_back(landPiece("desert", "divers, mesas", 0, 0, 1));
    all.push_back(landPiece("forest", "bryce, tepui", 0, 0, .40f));
    all.push_back(landPiece("snow", "coastr, tundra", 0, 0, 1));
    all.push_back(landPiece("ash", "coastr, volcano", 0, 0, .9f));
    std::vector<Piece> model(WANTS * 3);
    each(WANTS, [&](int i) {
        const Want& w = WANT[i];
        std::vector<Corner> v[3];
        for (int f = 0; f < 2; f++)
            for (const Vtx& q : modelOf(w, !f)) v[f].push_back(turned(q, w.kind));
        if (w.kind == TREE) v[2] = outline(v[1]);
        if (v[2].empty()) v[2] = v[1];
        for (int f = 0; f < 3; f++) model[i * 3 + f] = modelPiece(w, f, v[f]);
        printf("%-11s %6d %6d %5d triangles\n", w.name, (int)v[0].size() / 3, (int)v[1].size() / 3, (int)v[2].size() / 3);
    });
    all.insert(all.end(), model.begin(), model.end());
    each((int)all.size(), [&](int i) { all[i].packed = squeezed(all[i].raw); });
    std::vector<u8> out = { 'L', 'A', 'S', '1' };
    auto num = [&](int v) { out.insert(out.end(), (u8*)&v, (u8*)&v + 4); };
    num((int)all.size());
    size_t lands = 0, models = 0;
    for (const Piece& p : all) {
        char n[16] = {};
        strncpy(n, p.name.c_str(), 15), out.insert(out.end(), n, n + 16);
        num(p.a), num(p.b), num(p.c), num(p.d), num((int)p.raw.size()), num((int)p.packed.size());
        out.insert(out.end(), p.packed.begin(), p.packed.end());
        (&p - all.data() < 4 ? lands : models) += p.packed.size();
    }
    FILE* f = fopen("assets\\scapes.pak", "wb");
    if (!f) fatal("assets\\scapes.pak cannot be written");
    fwrite(out.data(), 1, out.size(), f), fclose(f);
    printf("SCAPES: lands %d KB, models %d KB\n", (int)(lands / 1024), (int)(models / 1024));
}
