// style.h - the stylizer: a step after the land has grown that turns it into another style. It has three parts. tile() goes over a finished
// tile: the ground gets steps, flat faces or round hills, trees and stones are traded for others, things get thicker or crooked, more is put
// down between them, and the ground its new colors. fill() tells the shaders how to light and paint (common.glsl), and what to do with the
// finished picture (post.frag). Nothing it does goes back into the land: "as it is" leaves everything as it was.
#pragma once
#include "edits.h"
#include "render.h"
#include "voxel.h"

enum { ST_HIGH, ST_STEP, ST_EDGE, ST_SOFT, ST_FACET, ST_THICK, ST_TALL, ST_TILT, ST_SNAP, ST_SIMPLE, ST_TREES, ST_ROCKS, ST_PROPS, ST_COLOR, ST_HUES, ST_SAT, ST_CONTRAST, ST_SKY, ST_BANDS, ST_WRAP, ST_SHADE, ST_RIM,
       ST_GLOSS, ST_FLAT, ST_JIT, ST_SURF, ST_SURFMUCH, ST_SURFBIG, ST_INK, ST_PAINT, ST_GLOW, ST_PALETTE, ST_DITHER, ST_LEVELS, ST_PIXEL, ST_SCREEN, ST_SCREENMUCH, ST_GRAIN, ST_VIG, ST_N };
enum { SU_NONE, SU_BRUSH, SU_TEXELS, SU_GRID, SU_PANELS, SU_CLAY, SU_KNIT, SU_STUDS, SU_PAPER, SU_GRIME, SU_N };
enum { SC_NONE, SC_DOTS, SC_HATCH, SC_LINES, SC_TEXT, SC_CANVAS, SC_N };
struct StyleR {
    int id;
    float v[ST_N];
};
namespace style {
using namespace grow;
struct Bit { // a model of growtoken.h. high: times what it stands in for, or meters when it stands in for nothing
    int what;
    float high, wide, more;
    u32 c[3];
    int glow;
    float up;
};
struct Def {
    const char *name, *about;
    std::vector<std::pair<int, float>> set;
    float block;
    u32 pal[9], shade, rim, ink, sky[5];
    Bit tree[3], rock, prop[4];
};
static const std::vector<Def>& all() {
    static const std::vector<Def> D = {
#include "styles.inc"
    };
    return D;
}
static int count() { return (int)all().size(); }
static const char* const* names() { // for the knob that borrows colors: the first is the style's own
    static const std::vector<const char*> N = [] {
        std::vector<const char*> o;
        for (const Def& d : all()) o.push_back(d.name);
        o[0] = "its own";
        return o;
    }();
    return N.data();
}
static const char* const FACETS[] = { "no", "4 m", "8 m", "16 m", "32 m" };
static const char* const SURFS[] = { "plain", "brush strokes", "dots", "glowing grid", "plates", "clay", "knitted", "studs", "paper", "grime" };
static const char* const PALETTES[] = { "all colors", "black and white", "four greens", "moles, 22", "GOOCHIE 64", "home computer, 16", "chest-nut, 40", "blueprint" };
static const char* const SCREENS[] = { "none", "printed dots", "hatching", "scan lines", "letters", "canvas" };
struct KnobS {
    const char* name;
    float lo, hi, step, none; // none: does nothing
    const char* group;
    const char* const* words;
};
static const KnobS& knob(int i) {
    static const KnobS K[ST_N] = {
        { "hills, times as high", .3f, 2.5f, .01f, 1, "style: ground", 0 }, { "steps, m high", 0, 24, .5f, 0, 0, 0 }, { "how sharp the steps are", 0, 1, .01f, .7f, 0, 0 }, { "rounded off", 0, 1, .01f, 0, 0, 0 }, { "flat faces", 0, 4, 1, 0, 0, FACETS },
        { "thicker", .5f, 2, .01f, 1, "style: things", 0 }, { "taller", .5f, 2, .01f, 1, 0, 0 }, { "crooked", 0, 1, .01f, 0, 0, 0 }, { "square to the grid", 0, 1, 1, 0, 0, NOYES }, { "simple models", 0, 1, 1, 0, 0, NOYES },
        { "trees of its own", 0, 1, .01f, 0, 0, 0 }, { "stones of its own", 0, 1, .01f, 0, 0, 0 }, { "things put down", 0, 1, .01f, 0, 0, 0 },
        { "how much color", 0, 1, .01f, 0, "style: colors", 0 }, { "colors from", 0, (float)(count() - 1), 1, 0, 0, names() }, { "saturation", 0, 2, .01f, 1, 0, 0 }, { "contrast", .5f, 2, .01f, 1, 0, 0 }, { "its own sky", 0, 1, .01f, 0, 0, 0 },
        { "tones of light", 0, 6, 1, 0, "style: light", 0 }, { "light that wraps round", 0, 1, .01f, 0, 0, 0 }, { "colored shade", 0, 1, .01f, 0, 0, 0 }, { "bright rim", 0, 1, .01f, 0, 0, 0 }, { "shine", 0, 1, .01f, 0, 0, 0 }, { "face by face", 0, 1, .01f, 0, 0, 0 }, { "corners shiver", 0, 1, .01f, 0, 0, 0 },
        { "made of", 0, SU_N - 1, 1, 0, "style: surface", SURFS }, { "how strong", 0, 1, .01f, .5f, 0, 0 }, { "how large", .25f, 4, .01f, 1, 0, 0 },
        { "ink lines", 0, 5, .1f, 0, "style: picture", 0 }, { "painted over", 0, 8, .1f, 0, 0, 0 }, { "glow", 0, 1, .01f, 0, 0, 0 }, { "only these colors", 0, 7, 1, 0, 0, PALETTES }, { "dither", 0, 1, .01f, .5f, 0, 0 }, { "steps of color (0 is all)", 0, 64, 1, 0, 0, 0 },
        { "size of a dot", 1, 12, 1, 1, 0, 0 }, { "printed as", 0, SC_N - 1, 1, 0, 0, SCREENS }, { "how strong it is", 0, 1, .01f, .5f, 0, 0 }, { "grain", 0, 1, .01f, 0, 0, 0 }, { "dark corners", 0, 1, .01f, 0, 0, 0 },
    };
    return K[i];
}
static StyleR def(int id) {
    StyleR s = {};
    s.id = tmax(0, tmin(id, count() - 1));
    for (int i = 0; i < ST_N; i++) s.v[i] = knob(i).none;
    for (auto& q : all()[s.id].set) s.v[q.first] = q.second;
    return s;
}
static vec3 rgb(u32 c) { return V((c >> 16 & 255) / 255.0f, (c >> 8 & 255) / 255.0f, (c & 255) / 255.0f); }
static const Def& hues(const StyleR& s) { // where its colors come from
    const int k = (int)(s.v[ST_HUES] + .5f);
    return all()[k > 0 && k < count() ? k : s.id];
}
// What of it changes the tiles: when this is another number they have to be made again. 0: nothing does
static u32 key(const StyleR& s) {
    if (!s.id) return 0;
    Digest d;
    d.eat(&s.id, sizeof s.id);
    d.eat(s.v, sizeof(float) * (ST_HUES + 1));
    return (u32)(d.k ^ d.k >> 32) | 1;
}
struct Where { // which tile it is, and what may be done to its ground
    int tx, tz;
    bool endless, shape, high; // shape: it may get steps. high: and other heights
};

enum { C_OTHER, C_TREE, C_ROCK, C_SMALL, C_HOUSE, C_FIXED };
static int classOf(int mesh) { // what a model is, by its name
    static std::mutex m;
    static std::map<std::string, int> seen; // by the part of the name that says so
    std::string n = lib().m[mesh].name;
    if (n.size() > 5 && isGrown(n)) n = n.substr(5, n.find('/') - 5) + "/";
    else if (!n.compare(0, 5, "laid:")) return C_FIXED;
    std::lock_guard<std::mutex> k(m);
    auto it = seen.find(n);
    if (it != seen.end()) return it->second;
    static const struct {
        int is;
        const char* names;
    } T[] = { { C_TREE, " tree/ fir/ palm/ tree_green tree_gold pine birch redwood pine_snow palm joshua cypress swamp_tree burnt_tree dead_tree " },
              { C_ROCK, " rock/ rock_a rock_b stone boulder slab_rock " },
              { C_SMALL, " plant/ shroom/ flower/ bush/ cactus/ litter/ crystal/ coral/ seaplant/ bush fern reeds tuft flower mushroom wheat cactus stump crystal ice " },
              { C_HOUSE, " house/ tower/ home/ column/ statue/ " },
              { C_FIXED, " wall/ road/ mast/ line/ vehicle/ earth/ cowtown/ " } };
    int is = C_OTHER;
    for (auto& t : T)
        if (std::string(t.names).find(" " + n + " ") != std::string::npos) is = t.is;
    return seen[n] = is;
}
static int bitMesh(const Bit& b, float high, u32 seed) {
    Made q = {};
    q.kind = K_TOKEN;
    q.seed = seed;
    q.v[TK_WHAT] = (float)b.what, q.v[TK_H] = high, q.v[TK_WIDE] = b.wide, q.v[TK_MORE] = b.more, q.v[TK_GLOW] = (float)b.glow;
    for (int i = 0; i < 3; i++) q.c[i] = rgb(b.c[i]);
    return meshOf(q);
}
static bool isBit(int mesh) { return !lib().m[mesh].name.compare(0, 11, "grow:token/"); }

static vec3 paintAt(const TileData& d, int x, int z) { // the color of a corner without anything finer than that. shaders/terrain.frag
    const int i = z * GW + x;
    const u32 q = d.gpu[i].color, nr = d.gpu[i].normal;
    const float cover = (q >> 24) / 255.0f;
    if (cover > .99f) return unCol(q);
    const float nx = (int16_t)(nr & 65535) / 32767.0f, nz = (int16_t)(nr >> 16) / 32767.0f, up = sqrtf(tmax(0.0f, 1 - nx * nx - nz * nz)), X = (x % GN) * GCELL, Z = (z % GN) * GCELL;
    const float big = loopNoise(X / 8, Z / 8, 64, 1), med = loopNoise(X, Z, 512, 2);
    vec3 c = mix(V(.40f, .47f, .24f), V(.58f, .53f, .28f), big);
    c = mix(c, V(.25f, .33f, .22f), smooth(.40f, .62f, d.wood[i] + .2f * (med - .5f)));
    c = mix(c, V(.45f, .39f, .37f) * (.8f + .4f * med), 1 - smooth(.70f, .84f, up + .08f * (med - .5f)));
    c = mix(c, V(.52f, .48f, .44f), smooth(.52f, .66f, d.town[i] + .12f * (med - .5f)) * smooth(.7f, .85f, up));
    return mix(c, unCol(q), cover);
}

static std::shared_ptr<TileData> tile(const TileData& d, const StyleR& s, const Where& w) {
    auto out = std::make_shared<TileData>(d);
    TileData& o = *out;
    const Def& def = all()[s.id];
    const Def& col = hues(s);
    const float* v = s.v;
    const bool land = !d.h.empty(), cave = !d.roof.empty(), loop = !w.endless, wet = d.water > NO_WATER * .5f;
    o.laid.reset();
    o.dressed = key(s);
    o.dye.resize(8);
    for (int i = 0; i < 8; i++) o.dye[i] = rgb(col.pal[i]);
    o.dyeMuch = v[ST_COLOR];
    const float much = v[ST_COLOR];

    // ---- the ground
    const int cell = v[ST_FACET] >= .5f ? 1 << (int)(v[ST_FACET] + .5f) : 0; // corners from one to the next: 2, 4, 8, 16
    const bool shaped = land && !cave && w.shape && (v[ST_STEP] > 0 || v[ST_SOFT] > 0 || cell || (w.high && v[ST_HIGH] != 1));
    if (shaped) {
        std::vector<float> h = d.h, keep(GW * GW, 1); // keep: 0 where it has to stay as it is
        const float level = wet ? d.water : d.base;
        auto wrap = [&](int i) { return loop ? (i % GN + GN) % GN : tmax(0, tmin(GN, i)); };
        for (int z = 0; z < GW; z++)
            for (int x = 0; x < GW; x++) keep[z * GW + x] = smooth(4, 12, d.road[z * GW + x]) * (1 - smooth(.15f, .4f, d.town[z * GW + x]));
        for (const std::vector<FlowP>* list : { &d.flows, &d.wires })
            for (const FlowP& f : *list) // roads and lines are where they are
                for (const Flow::S& q : f->s) {
                    const float r = f->all + 3, R = r + 12;
                    const int n = (int)(R / GCELL) + 1, cx = (int)floorf(q.x / GCELL), cz = (int)floorf(q.z / GCELL);
                    for (int z = cz - n; z <= cz + n + 1; z++)
                        for (int x = cx - n; x <= cx + n + 1; x++) {
                            if (!loop && (x < 0 || z < 0 || x > GN || z > GN)) continue;
                            const float dx = x * GCELL - q.x, dz = z * GCELL - q.z, k = smooth(r, R, sqrtf(dx * dx + dz * dz));
                            const int a = wrap(x), b = wrap(z);
                            for (int e = 0; e < 4; e++) { // the border is there twice
                                const int A = e & 1 && loop && !a ? GN : a, B = e & 2 && loop && !b ? GN : b;
                                float& t = keep[B * GW + A];
                                t = tmin(t, k);
                            }
                        }
                }
        if (w.high && v[ST_HIGH] != 1)
            for (float& q : h) q = level + (q - level) * v[ST_HIGH];
        if (v[ST_SOFT] > 0) {
            const std::vector<float> was = h;
            const int r = tmax(1, (int)(v[ST_SOFT] * 9 + .5f));
            std::vector<float> t(h.size());
            for (int pass = 0; pass < 3; pass++) { // three boxes make a bell
                for (int z = 0; z < GW; z++)
                    for (int x = 0; x < GW; x++) {
                        float sum = 0;
                        for (int i = -r; i <= r; i++) sum += h[z * GW + wrap(x + i)];
                        t[z * GW + x] = sum / (2 * r + 1);
                    }
                for (int z = 0; z < GW; z++)
                    for (int x = 0; x < GW; x++) {
                        float sum = 0;
                        for (int i = -r; i <= r; i++) sum += t[wrap(z + i) * GW + x];
                        h[z * GW + x] = sum / (2 * r + 1);
                    }
            }
            if (!loop) // the next tile does not know of this one: at the border nothing changes
                for (int z = 0; z < GW; z++)
                    for (int x = 0; x < GW; x++) h[z * GW + x] = lerpf(was[z * GW + x], h[z * GW + x], smooth(0, 14, (float)tmin(tmin(x, GN - x), tmin(z, GN - z))));
        }
        if (v[ST_STEP] > 0) {
            const float st = v[ST_STEP], sharp = 1 + v[ST_EDGE] * v[ST_EDGE] * 11;
            for (float& q : h) {
                const float a = (q - level) / st - .35f, i = floorf(a), f = a - i; // .35: no step at the very level of the water
                q = level + st * (i + .35f + (f < .5f ? .5f * powf(2 * f, sharp) : 1 - .5f * powf(2 - 2 * f, sharp)));
            }
        }
        if (cell) {
            const std::vector<float> was = h;
            for (int z = 0; z < GW; z++)
                for (int x = 0; x < GW; x++) {
                    const int i = tmin(x / cell, GN / cell - 1) * cell, j = tmin(z / cell, GN / cell - 1) * cell;
                    const float fx = (float)(x - i) / cell, fz = (float)(z - j) / cell, b = was[j * GW + i + cell], c = was[(j + cell) * GW + i];
                    if (fx + fz <= 1) {
                        const float a = was[j * GW + i];
                        h[z * GW + x] = a + (b - a) * fx + (c - a) * fz;
                    } else {
                        const float e = was[(j + cell) * GW + i + cell];
                        h[z * GW + x] = e + (c - e) * (1 - fx) + (b - e) * (1 - fz);
                    }
                }
        }
        o.lo = 1e9f, o.hi = -1e9f;
        for (int i = 0; i < GW * GW; i++) {
            const float free_ = w.high && v[ST_HIGH] != 1 ? 1 : keep[i];
            o.h[i] = lerpf(d.h[i], h[i], free_);
            o.gpu[i].h = o.h[i];
            o.lo = tmin(o.lo, o.h[i]), o.hi = tmax(o.hi, o.h[i]);
        }
        const float side = d.hang ? 1.0f : -1.0f;
        for (int z = 0; z < GW; z++)
            for (int x = 0; x < GW; x++) {
                const int i = z * GW + x;
                if (o.h[i] == d.h[i] && x > 0 && z > 0 && x < GN && z < GN && o.h[i - 1] == d.h[i - 1] && o.h[i + 1] == d.h[i + 1] && o.h[i - GW] == d.h[i - GW] && o.h[i + GW] == d.h[i + GW]) continue;
                auto H = [&](int a, int b) { return loop ? o.h[wrap(b) * GW + wrap(a)] : o.h[wrap(b) * GW + wrap(a)]; };
                const float wx = loop || (x > 0 && x < GN) ? 2 : 1, wz = loop || (z > 0 && z < GN) ? 2 : 1;
                const vec3 n = norm(V(side * (H(x + 1, z) - H(x - 1, z)) / (wx * GCELL), 1, side * (H(x, z + 1) - H(x, z - 1)) / (wz * GCELL)));
                o.gpu[i].normal = packSn(n.x, n.z);
            }
    }
    if (land && much > 0) {
        const bool cliffs = shaped && (v[ST_STEP] > 0 || v[ST_HIGH] > 1.1f);
        std::vector<vec3> c(GW * GW);
        for (int z = 0; z < GW; z++)
            for (int x = 0; x < GW; x++) {
                const int i = z * GW + x;
                c[i] = dyed(o.dye.data(), much, paintAt(d, x, z));
                if (!cliffs) continue;
                const u32 n = o.gpu[i].normal, was = d.gpu[i].normal;
                auto lean = [](u32 k) { // how steep
                    const float a = (int16_t)(k & 65535) / 32767.0f, b = (int16_t)(k >> 16) / 32767.0f;
                    return sqrtf(a * a + b * b);
                };
                c[i] = mix(c[i], mix(o.dye[4], o.dye[3], .4f), much * smooth(.52f, .74f, lean(n)) * (1 - smooth(.4f, .7f, lean(was)))); // the new cliffs are of stone
            }
        for (int z = 0; z < GW; z++)
            for (int x = 0; x < GW; x++) {
                vec3 q = c[z * GW + x];
                if (cell > 1 && shaped) { // one color to a face
                    const int i = tmin(x / cell, GN / cell - 1) * cell, j = tmin(z / cell, GN / cell - 1) * cell, t = (x - i) + (z - j) <= cell ? cell / 3 : cell * 2 / 3;
                    if (x % GN && z % GN) q = c[(j + t) * GW + i + t];
                }
                o.gpu[z * GW + x].color = packCol(q, tmax(much, (d.gpu[z * GW + x].color >> 24) / 255.0f));
            }
        for (size_t i = 0; i < o.roofGpu.size(); i++) o.roofGpu[i].color = packCol(dyed(o.dye.data(), much, unCol(d.roofGpu[i].color)), (d.roofGpu[i].color >> 24) / 255.0f);
        if (!d.glow) o.waterCol = mix(d.waterCol, rgb(col.pal[8]), much);
    }

    // ---- things. What belongs together has the same middle
    struct Group {
        int first = -1, n = 0, is = C_OTHER;
        bool nature = true, fixed = false;
        float low = 1e9f, high = 0, r = 0;
    };
    std::map<std::pair<float, float>, Group> groups;
    std::vector<int> cls(d.parts.size());
    for (size_t i = 0; i < d.parts.size(); i++) {
        const Part& p = d.parts[i];
        Group& g = groups[std::make_pair(p.ax, p.az)];
        const int is = cls[i] = isBit(p.mesh) ? C_SMALL : classOf(p.mesh);
        if (g.first < 0) g.first = (int)i, g.is = is;
        g.n++;
        g.fixed = g.fixed || is == C_FIXED || p.mat == MAT_WATER;
        g.nature = g.nature && is >= C_TREE && is <= C_SMALL;
        if (is == C_TREE || (is == C_HOUSE && g.is == C_OTHER)) g.is = is;
        g.low = tmin(g.low, d.hang ? -p.p.y : p.p.y);
        g.high = tmax(g.high, lib().m[p.mesh].reach * fabsf(p.s.y));
        g.r = tmax(g.r, tmax(p.ar, p.bound));
    }
    const Bit* trees = def.tree;
    int nTree = 0, nProp = 0;
    while (nTree < 3 && def.tree[nTree].high > 0) nTree++;
    while (nProp < 4 && def.prop[nProp].high > 0) nProp++;
    std::map<std::pair<float, float>, int> traded; // group -> which one stands there now
    for (size_t i = 0; i < d.parts.size(); i++) {
        const Part& p = d.parts[i];
        Part& q = o.parts[i];
        const Group& g = groups[std::make_pair(p.ax, p.az)];
        const float was = land ? d.ground(p.ax, p.az) : d.base, now = land ? o.ground(p.ax, p.az) : d.base, up = d.hang ? -1.0f : 1.0f;
        if (cls[i] == C_FIXED) continue; // a road, a wire
        const bool swims = wet && !d.hang && g.low > d.water - 1.2f && was < d.water - 1.6f && g.low < d.water + 6;
        const float dy = swims ? 0 : now - was;
        u32 rnd = hash2((int)(p.ax * 32), (int)(p.az * 32), 0x57A1u) | 1; // the same for all of a group
        const float r0 = rnd01(rnd), r1 = rnd01(rnd), r2 = rnd01(rnd), r3 = rnd01(rnd);
        q.p.y += dy;
        if (g.fixed) continue;
        const bool tree = g.is == C_TREE && nTree && r0 < v[ST_TREES], rock = g.is == C_ROCK && def.rock.high > 0 && r0 < v[ST_ROCKS];
        const float T = v[ST_THICK], L = v[ST_TALL];
        if (g.nature && g.n <= 3 && (tree || rock) && !(p.mat == MAT_ROCK && d.hang) && land) {
            q.bound = (int)i == g.first ? p.bound : 0;
            if ((int)i != g.first) continue;
            const Bit& b = tree ? trees[(int)(r1 * nTree) % nTree] : def.rock;
            const float H = tree ? 8.0f : 2.0f, k = clampf(g.high, .15f, 60) * b.high * (tree ? L : 1) * (rock ? .8f : 1) / H;
            const int m = bitMesh(b, H, 1 + (int)(r2 * 5.99f));
            if (m <= 0) continue;
            q.mesh = (u16)m;
            q.mat = MAT_MODEL;
            q.p = V(p.ax, now + (g.low * up - was) * (tree ? 1.0f : .3f), p.az);
            if (fabsf(g.low * up - was) > 6) q.p.y = p.p.y + dy; // it stands on something
            q.yaw = v[ST_SNAP] > .5f ? floorf(r3 * 4) * PI / 2 : r3 * 2 * PI;
            q.pitch = (r1 - .5f) * v[ST_TILT] * .5f;
            q.roll = (r2 - .5f) * v[ST_TILT] * .5f;
            q.s = V(k * (tree ? T : 1), k, k * (tree ? T : 1));
            q.tint = V(1, 1, 1);
            q.tex = 0;
            q.bound = lib().m[m].reach * tmax(q.s.x, q.s.y);
            continue;
        }
        if (v[ST_SIMPLE] > .5f && lib().m[p.mesh].far_ >= 0 && lib().m[p.mesh].reach > .8f) q.mesh = (u16)lib().m[p.mesh].far_;
        if (g.is == C_OTHER || g.r > 70) continue;
        const float part = g.is == C_HOUSE ? .4f : 1, t = 1 + (T - 1) * part, l = 1 + (L - 1) * part;
        if (t != 1 || l != 1) {
            const float foot = g.low * up + dy;
            q.p = V(p.ax + (p.p.x - p.ax) * t, foot + (q.p.y - foot) * l, p.az + (p.p.z - p.az) * t);
            if (fabsf(p.pitch) < .05f && fabsf(p.roll) < .05f) q.s = V(p.s.x * t, p.s.y * l, p.s.z * t);
            else q.s = p.s * cbrtf(t * t * l);
            q.bound = p.bound * tmax(t, l);
        }
        if (g.n > 1) continue;
        if (v[ST_SNAP] > .5f) q.yaw = floorf(p.yaw / (PI / 2) + .5f) * PI / 2;
        if (fabsf(p.pitch) < .05f && fabsf(p.roll) < .05f) q.pitch += (r1 - .5f) * v[ST_TILT] * .45f * part, q.roll += (r2 - .5f) * v[ST_TILT] * .45f * part;
    }
    if (!land) return out;
    for (std::vector<vec3>* l : { &o.lamps, &o.beacons })
        for (vec3& q : *l) q.y += o.ground(q.x, q.z) - d.ground(q.x, q.z);

    // ---- and what only this style has
    if (nProp && v[ST_PROPS] > 0) {
        const int n = 14;
        const float g = TILE / n;
        for (int j = 0; j < n; j++)
            for (int i = 0; i < n; i++) {
                u32 rnd = hash2(i + w.tx * n, j + w.tz * n, 0x9105u + s.id) | 1;
                if (rnd01(rnd) > v[ST_PROPS]) continue;
                const float x = (i + .2f + .6f * rnd01(rnd)) * g, z = (j + .2f + .6f * rnd01(rnd)) * g, kind = rnd01(rnd), turn = rnd01(rnd);
                const Bit& b = def.prop[(int)(kind * nProp) % nProp];
                const int gx = (int)(x / GCELL), gz = (int)(z / GCELL), at = gz * GW + gx;
                const float y = o.ground(x, z), r = b.high * tmax(b.wide, .7f) * (b.up > 5 ? .2f : b.what == TO_POINT ? 1.7f : .4f);
                if (d.road[at] < 9 + r || d.town[at] > .4f || (wet && !d.hang && y < d.water + .3f) || (cave && (d.hole[at] > .5f || (d.roof[at] - y) < b.high + b.up + 1))) continue;
                float lo = y, hi = y;
                for (int e = 0; e < 4; e++) {
                    const float h = o.ground(clampf(x + (e & 1 ? r : -r), 0, TILE), clampf(z + (e & 2 ? r : -r), 0, TILE));
                    lo = tmin(lo, h), hi = tmax(hi, h);
                }
                if (hi - lo > .5f + r * .55f && b.up < 1) continue;
                bool room = true;
                for (const std::vector<FlowP>* list : { &d.flows, &d.wires })
                    for (const FlowP& f : *list) {
                        float al, of;
                        if (room && f->nearest(x, z, loop ? TILE : 0, f->all + r + 2, al, of) < f->all + r + 1.5f) room = false;
                    }
                for (auto& q : groups) {
                    if (!room) break;
                    if (q.second.is == C_SMALL) continue;
                    const float dx = q.first.first - x, dz = q.first.second - z, rr = r + tmin(q.second.r, 40.0f) * (q.second.is == C_TREE ? .35f : .8f);
                    if (dx * dx + dz * dz < rr * rr) room = false;
                }
                if (!room) continue;
                const int m = bitMesh(b, b.high, 1 + (int)(turn * 3.99f));
                if (m <= 0) continue;
                Part p = {};
                p.mesh = (u16)m;
                p.mat = MAT_MODEL;
                p.flip = d.hang;
                p.p = V(x, d.hang ? tmax(y, hi) - b.up : tmin(y, lo + .15f) + b.up, z);
                p.yaw = v[ST_SNAP] > .5f ? floorf(turn * 4) * PI / 2 : turn * 2 * PI;
                if (b.up <= 0) p.pitch = (kind - .5f) * v[ST_TILT] * .4f;
                p.s = p.tint = V(1, 1, 1);
                p.seed = turn * 97;
                p.bound = lib().m[m].reach;
                p.ax = x, p.az = z, p.ar = r;
                o.parts.push_back(p);
            }
    }
    return out;
}

// ---- for the shaders
static void fill(FrameDesc& f, const StyleR& s, bool pic, bool ink) { // pic: the sky is a picture. ink: the finished picture is looked at, not a part of it
    memset(f.st, 0, sizeof f.st);
    memset(f.px, 0, sizeof f.px);
    f.px[2][0] = 1;
    f.px[3][1] = f.px[3][2] = 1;
    if (!s.id) return;
    const Def& c = hues(s);
    const float* v = s.v;
    auto put = [](float* o, vec3 a, float w) { o[0] = a.x, o[1] = a.y, o[2] = a.z, o[3] = w; };
    put(f.st[0], V(v[ST_COLOR], v[ST_BANDS], v[ST_WRAP]), v[ST_RIM]);
    put(f.st[1], V(v[ST_GLOSS], v[ST_FLAT], v[ST_JIT]), v[ST_SURF]);
    put(f.st[2], V(v[ST_SURFMUCH], 1, ink ? 1.0f : 0.0f), v[ST_SURFBIG]);
    put(f.st[3], rgb(c.shade), v[ST_SHADE]);
    put(f.st[4], rgb(c.rim), 0);
    for (int i = 0; i < 8; i++) put(f.st[5 + i], rgb(c.pal[i]), 0);
    put(f.px[0], rgb(c.ink), ink ? v[ST_INK] : 0);
    f.px[1][0] = v[ST_PAINT], f.px[1][1] = v[ST_PALETTE], f.px[1][2] = v[ST_DITHER], f.px[1][3] = v[ST_LEVELS];
    f.px[2][0] = v[ST_PIXEL], f.px[2][1] = v[ST_SCREEN], f.px[2][2] = v[ST_SCREENMUCH], f.px[2][3] = v[ST_GRAIN];
    f.px[3][0] = v[ST_VIG], f.px[3][1] = v[ST_SAT], f.px[3][2] = v[ST_CONTRAST], f.px[3][3] = v[ST_GLOW];
    if (pic || v[ST_SKY] <= 0) return;
    const vec3 hor = rgb(c.sky[0]), top = rgb(c.sky[1]), cloud = rgb(c.sky[2]), sun = rgb(c.sky[3]), amb = rgb(c.sky[4]);
    const vec3 to[10] = { hor, mix(hor, sun, .5f), top, hor * .72f, mix(sun, V(1, 1, 1), .6f), mix(cloud, top, .45f), cloud, sun, amb * .72f, amb * .82f };
    for (int i = 0; i < 10; i++) f.pal[i] = mix(f.pal[i], to[i], v[ST_SKY]);
    const float lum = top.x * .3f + top.y * .59f + top.z * .11f;
    f.night = lerpf(f.night, lum < .14f ? .85f : 0, v[ST_SKY]); // a dark sky has stars
}
}
