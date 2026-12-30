// scene.h - a scene is everything on show: a landscape or an object, how it is laid out, and the sky. This file grows scenes on
// background threads, saves and loads them, and turns them into something the renderer can draw.
#pragma once
#include "render.h"
#ifdef _MSC_VER
#pragma optimize("st", off) // small rather than fast: what runs once
#pragma optimize("gs", on)
#endif
#include "export.h"
#include "edits.h"
#ifdef _MSC_VER
#pragma optimize("", on)
#endif
#include "voxel.h"
#ifdef _MSC_VER
#pragma optimize("st", off)
#pragma optimize("gs", on)
#endif
#include "style.h"
#ifdef _MSC_VER
#pragma optimize("", on)
#endif
#include "weather.h"
#ifdef _MSC_VER
#pragma optimize("st", off)
#pragma optimize("gs", on)
#endif
#include "gen_fortworth.h"
#ifdef _MSC_VER
#pragma optimize("", on)
#endif
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>

#ifdef _MSC_VER
#pragma optimize("st", off) // small rather than fast, down to the workers
#pragma optimize("gs", on)
#endif
static const char* const SKY_KNOB[SK_N] = { "sun direction", "sun height", "night", "warmth", "clouds", "cloud height", "wind", "cloud side", "visibility", "along the drift", "sun size", "sun strength",
                                             "kind of clouds", "cloud thickness", "gloom", "falling", "how much", "fog", "fog height", "lightning", "wet ground", "lying snow", "rainbow", "aurora",
                                             "airplanes", "balloons", "flocks of birds", "how high they fly", "nebula", "nebula color", "shooting stars", "galaxy", "bright things glow" };
enum { WHERE_AUTO, WHERE_BELOW, WHERE_ABOVE, WHERE_BOTH, WHERE_NONE };
static float skyLo(int i) {
    static const float A[SK_N] = { -180, -20, 0, -1, 0, 60, 0, 0, 60, 0, 0, 0, 0, 20, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 20 };
    return A[i];
}
static float skyHi(int i) {
    static const float A[SK_N] = { 180, 90, 1, 1, 1, 500, 6, 4, 1400, 8, 60, 2, CLOUD_N - 1, 400, 1, FALL_N - 1, 1, 1, 120, 1, 1, 1, 1, 1, 24, 40, 16, 250, 1, 1, 1, 1, 1 };
    return A[i];
}
struct Picture { // a set sky: an .hdr file in hdri\.
    std::string file, name;
    int w = 0, h = 0;
    std::vector<float> rgb;
    vec3 pal[10];
    float yaw = 0, pitch = 0;
    bool ready = false, bad = false;
    // one that UniverseBox works out: these knobs, and all of it ready for the graphics card instead of rgb
    float u[UX_N] = {};
    HdrChain chain;
};
static std::vector<Picture> ubxPics() { // they come first, so that their numbers never change
    std::vector<Picture> o(NUBX);
    for (int i = 0; i < NUBX; i++) {
        o[i].name = UBX_PRESETS[i].name;
        o[i].file = "universebox:" + o[i].name;
    }
    return o;
}
static std::vector<Picture> g_pics = ubxPics();
static bool isUbx(int id) { return id >= SKY_PIC && id < SKY_PIC + NUBX; }
static bool ubxAir(const float* u) { return u[UX_ALT] < 4.5f && u[UX_AIR] >= .005f; } // something to be hazy with
static bool ubxPicture(const float* u, int w, int threads, const std::atomic<bool>& stop, Picture& p) {
    UbxLight light;
    std::vector<float> rgb;
    if (!ubxBake(u, w, w / 2, threads, stop, rgb, light)) return false;
    p.w = w;
    p.h = w / 2;
    memcpy(p.u, u, sizeof p.u);
    readSky(p.w, p.h, rgb, p.pal, p.yaw, p.pitch);
    const vec3 sun = V(light.sun[0], light.sun[1], light.sun[2]);
    if (light.strength > .02f) {
        p.yaw = u[UX_AZ] * PI / 180;
        p.pitch = tmax(u[UX_EL], 3.0f) * PI / 180;
        p.pal[4] = sun;
        p.pal[1] = mix(p.pal[0], sun, .3f);
        p.pal[7] = sun * light.strength;
    } else { // what light there is comes from the sky
        p.yaw = u[UX_AZ] * PI / 180 + 2.1f;
        p.pitch = .8f;
        p.pal[1] = p.pal[4] = p.pal[0];
        p.pal[7] = p.pal[2] * .8f + V(.06f, .08f, .12f);
    }
    if (stop) return false;
    p.chain.make(p.w, p.h, rgb.data());
    p.ready = true;
    return true;
}

static SkyR skyDefault(int id) {
    SkyR s;
    memset((void*)&s, 0, sizeof s);
    s.id = id;
    float v[SK_N] = { 25.1f, 5.2f, id != SKY_DRIFT && id < SKY_COUNT ? skyPal(id).night : 0, 0, 1, 179, 1, WHERE_AUTO, 560, 0, SUN_SIZE, 1 };
    v[SK_THICK] = 110;
    v[SK_MUCH] = .5f;
    v[SK_FOGH] = 20;
    v[SK_FLYH] = 90;
    if (id >= SKY_FIRST_OWN && id < SKY_PIC) { // these come from places with a higher sun and fewer clouds
        v[SK_EL] = 34;
        v[SK_CLOUD] = .45f;
        v[SK_LEVEL] = 300;
        v[SK_HAZE] = 700;
        if (worlds::airless(skyPal(id).name)) v[SK_CLOUD] = 0;
        float own[4];
        s.n = orbsOf(skyPal(id).name, s.orb, own);
        if (s.n) {
            v[SK_AZ] = own[0];
            v[SK_EL] = own[1];
            v[SK_SIZE] = own[2];
            v[SK_POWER] = own[3];
            v[SK_CLOUD] = tmin(v[SK_CLOUD], .3f); // so that there is something to see of them
        }
        if (id >= SKY_FIRST_WEATHER && id < SKY_COUNT)
            for (auto& q : SKY_WEATHER[id - SKY_FIRST_WEATHER]) v[q.first] = q.second;
    }
    if (id >= SKY_PIC) {
        v[SK_AZ] = 0;
        v[SK_EL] = 0;
        v[SK_CLOUD] = 0;
        if (isUbx(id)) {
            memcpy(s.u, UBX_PRESETS[id - SKY_PIC].v, sizeof s.u);
            v[SK_HAZE] = 700;
        }
    }
    memcpy(s.v, v, sizeof v);
    return s;
}

static SkyR citySky() { // a clear Texas afternoon, and far to see
    SkyR s = skyDefault(SKY_FIRST_WEATHER);
    s.v[SK_AZ] = 235;
    if (s.v[SK_AZ] > 180) s.v[SK_AZ] -= 360;
    s.v[SK_EL] = 38;
    s.v[SK_HAZE] = 1250;
    s.v[SK_LEVEL] = 480; // the towers stay well below them
    return s;
}
static SkyR earthSky() { // out in space: the sun half a degree wide, and so is the Moon
    int id = SKY_FIRST_OWN;
    for (int i = SKY_FIRST_OWN; i < SKY_COUNT; i++)
        if (!strcmp(skyPal(i).name, "deep space")) id = i;
    SkyR s = skyDefault(id);
    s.v[SK_AZ] = 110;
    s.v[SK_EL] = 18;
    s.v[SK_SIZE] = .53f;
    s.v[SK_GALAXY] = .35f;
    memset((void*)s.orb, 0, sizeof s.orb);
    s.orb[0] = newOrb(ORB_MOON, -140, 6, .52f, 5); // it stands behind the Earth, to the left
    s.orb[0].v[OB_AIR] = 0;
    s.n = 1;
    return s;
}
static void setWeather(SkyR& s, int i) { // one of the buttons. The sun, the colors and who flies about stay
    SkyR d = skyDefault(s.id < SKY_PIC ? 0 : s.id);
    for (int k = SK_KIND; k <= SK_AURORA; k++) s.v[k] = d.v[k]; // the stars and what is behind them stay too
    s.v[SK_WIND] = 1;
    s.v[SK_WHERE] = WHERE_AUTO;
    for (auto& q : WEATHERS[i].set)
        if (s.id < SKY_PIC || q.first != SK_CLOUD) s.v[q.first] = q.second;
}
struct Scene {
    int kind = 0; // 0 landscape, 1 object
    Recipe land = {};
    Layout lay;
    SkyR sky = {};
    StyleR style = {}; // what it is turned into when it has grown: style.h
    int obj = 0;
    u32 objSeed = 7;
    float objV[6] = {};
    bool objHang = false, baked = false;
    GraphP graph;  // the nodes a land is grown from, unless it is hangtown
    EditsP edits;  // what was done to it by hand
    AssetP asset;  // an object of your own, instead of number obj
    float time = 0; // for the clocks among the nodes: it only goes on when the last step has grown
    bool hang() const { return kind ? objHang : GENS[land.gen].hang || (graph && graph->hangs()); }
};
static bool sameLay(const Layout& a, const Layout& b) {
    return a.mode == b.mode && a.shape == b.shape && a.wraps == b.wraps && a.inside == b.inside && a.round == b.round && a.cx == b.cx && a.cz == b.cz && a.size == b.size && a.thick == b.thick && a.block == b.block;
}
static bool sameGrowth(const Scene& a, const Scene& b) { // would the same land or object come out, before anything done by hand?
    return a.kind == b.kind && !memcmp(&a.land, &b.land, sizeof a.land) && a.obj == b.obj && a.objSeed == b.objSeed && !memcmp(a.objV, b.objV, sizeof a.objV) && a.objHang == b.objHang && a.baked == b.baked && a.graph == b.graph && a.asset == b.asset &&
           (a.lay.mode == LAY_ENDLESS) == (b.lay.mode == LAY_ENDLESS);
}
static bool sameScene(const Scene& a, const Scene& b) { return sameGrowth(a, b) && a.edits == b.edits && sameLay(a.lay, b.lay) && !memcmp(&a.sky, &b.sky, sizeof a.sky) && !memcmp(&a.style, &b.style, sizeof a.style); }
static style::Where styleWhere(const Scene& s, int tx, int tz) {
    bool lanes = s.kind || isCity(s.land.gen) || (s.edits && !s.edits->roads.empty()); // roads are built for the ground they lie on
    if (s.graph)
        for (const Node& q : s.graph->n) lanes = lanes || ((isLane(q.type) || q.type == N_CITY || q.type == N_SLAB) && !q.off);
    const bool endless = !s.kind && s.lay.mode == LAY_ENDLESS;
    return { tx, tz, endless, !s.kind && !isCity(s.land.gen) && !(endless && lanes), !lanes && s.graph && !s.baked };
}
static u32 styleKey(const Scene& s) { // and what else the tiles have to be styled again for
    const style::Where w = styleWhere(s, 0, 0);
    const u32 k = style::key(s.style);
    return k ? k ^ (w.endless ? 0x1230u : 0) ^ (w.shape ? 0x45600u : 0) ^ (w.high ? 0x780000u : 0) : 0;
}
static std::shared_ptr<TileData> styledOf(const Scene& s, const std::shared_ptr<TileData>& d, int tx, int tz) {
    if (!s.style.id) return d;
    auto t = style::tile(*d, s.style, styleWhere(s, tx, tz));
    t->dressed = styleKey(s);
    return t;
}
static bool bigEarth(const Scene& s) { // it is the Earth, 1 to 1,000: there is no such thing as that in blocks
    if (s.kind && s.asset)
        for (const Piece& p : s.asset->pieces)
            if (lib().m[p.mesh].big) return true;
    return false;
}
static std::shared_ptr<TileData> shownOf(const Scene& s, const std::shared_ptr<TileData>& d, int tx, int tz) { // what is drawn of a tile
    for (const Part& p : d->parts)
        if (lib().m[p.mesh].big) return d;
    auto t = styledOf(s, d, tx, tz);
    return s.lay.block > 0 ? vox::tile(*t, s.lay.block) : t;
}
static void setLand(Scene& s, int gen, int preset, u32 seed) {
    s.land = recipeOf(gen, preset, GENS[gen].graph ? 0 : seed); // seed 0 is the very place from the game
    s.graph = GENS[gen].graph ? worlds::graphOf(gen, preset) : GraphP();
    s.edits.reset();
}
static void setObject(Scene& s, int id) {
    s.obj = id;
    for (int i = 0; i < 6; i++) s.objV[i] = hangtown::object(id).def[i];
}
static Scene firstScene() {
    Scene s;
    s.land = recipeOf(0, 4, 4242);
    s.sky = skyDefault(0);
    s.style = style::def(0);
    setObject(s, 0);
    return s;
}
// ---- between the sky and the land
static SkyIn skyInOf(const SkyR& s) { // what the nodes are told
    SkyIn o;
    const float* v = s.v;
    const int fall = (int)(v[SK_FALL] + .5f);
    float az = v[SK_AZ] * PI / 180, el = v[SK_EL] * PI / 180;
    if (s.id >= SKY_PIC) {
        const size_t i = s.id - SKY_PIC;
        const bool there = i < g_pics.size() && g_pics[i].ready;
        az += there ? g_pics[i].yaw : 0;
        el = there ? g_pics[i].pitch : .5f;
        if (isUbx(s.id)) az = (v[SK_AZ] + s.u[UX_AZ]) * PI / 180, el = s.u[UX_EL] * PI / 180;
    }
    o.v[SR_CLOUDS] = v[SK_CLOUD];
    o.v[SR_GLOOM] = v[SK_GLOOM];
    o.v[SR_RAIN] = fall == FALL_RAIN ? v[SK_MUCH] : 0;
    o.v[SR_SNOW] = fall == FALL_SNOW ? v[SK_MUCH] : 0;
    o.v[SR_FALLS] = fall ? v[SK_MUCH] : 0;
    o.v[SR_LIES] = v[SK_LIES];
    o.v[SR_WET] = v[SK_WET];
    o.v[SR_FOG] = v[SK_FOG];
    o.v[SR_WIND] = v[SK_WIND] / 6;
    o.v[SR_NIGHT] = isUbx(s.id) ? ubxNight(s.u) : v[SK_NIGHT];
    o.v[SR_HIGH] = clampf(el / (PI / 2), 0, 1);
    o.v[SR_WARM] = v[SK_WARM] * .5f + .5f;
    o.v[SR_BOLT] = v[SK_BOLT];
    o.v[SR_AURORA] = v[SK_AURORA];
    o.az = az;
    o.el = el;
    const vec3 w = norm(V(-3, 0, -1.7f)); // the clouds drift the other way
    o.wx = w.x;
    o.wz = w.z;
    return o;
}
static SkyIn skyInOf(const Scene& s) {
    SkyIn o = skyInOf(s.sky);
    o.time = s.time;
    return o;
}
static std::vector<float> skyUse(const Scene& s) { // only what the land really looks at: when this changes it has to grow again
    std::vector<float> o;
    if (s.kind || s.baked || !s.graph) return o;
    const SkyIn k = skyInOf(s.sky);
    for (const Node& q : s.graph->n) {
        if (q.off) continue;
        if (q.type == N_CLOCK) {
            bool used = false;
            for (size_t j = 0; j < s.graph->n.size() && !used; j++) used = NODES[s.graph->n[j].type].fam == F_OUT && !s.graph->n[j].off && s.graph->uses((int)j, (int)(&q - s.graph->n.data()));
            if (used) o.push_back(clockAt(q.v, s.time, false));
        }
        if (q.type == N_SKY) o.push_back(k.v[tmax(0, tmin((int)q.v[0], SR_N - 1))]);
        if (q.type == N_SUN && q.v[0] < 1.5f) o.push_back(k.az), o.push_back(k.el);
    }
    return o;
}
// The sky with some of another weather in it. Two kinds of clouds, or of what falls, never mix: the one goes before the other comes.
static void mixWeather(SkyR& s, int kind, float f) {
    f = clampf(f, 0, 1);
    if (f <= 0) return;
    SkyR t = s;
    setWeather(t, tmax(0, tmin(kind, NWEATHER - 1)));
    float *a = s.v, *b = t.v;
    auto one = [&](int what, int much, std::initializer_list<int> with) {
        const bool has = much == SK_CLOUD ? a[much] > .005f : a[what] > .5f && a[much] > .005f, gets = much == SK_CLOUD ? b[much] > .005f : b[what] > .5f && b[much] > .005f;
        const float from = has ? a[much] : 0, to = gets ? b[much] : 0;
        if (has && gets && a[what] == b[what]) {
            a[much] = lerpf(from, to, f);
            for (int i : with) a[i] = lerpf(a[i], b[i], f);
            return;
        }
        const bool turn = gets && (!has || f >= .5f);
        a[much] = has && gets ? (turn ? to * (2 * f - 1) : from * (1 - 2 * f)) : lerpf(from, to, f);
        if (!turn) return;
        a[what] = b[what];
        for (int i : with) a[i] = b[i];
    };
    if (s.id < SKY_PIC) one(SK_KIND, SK_CLOUD, { (int)SK_LEVEL, (int)SK_THICK });
    one(SK_FALL, SK_MUCH, {});
    if (a[SK_FOG] < .005f) a[SK_FOGH] = b[SK_FOGH];
    else if (b[SK_FOG] > .005f) a[SK_FOGH] = lerpf(a[SK_FOGH], b[SK_FOGH], f);
    for (int i : { (int)SK_GLOOM, (int)SK_FOG, (int)SK_BOLT, (int)SK_WET, (int)SK_BOW, (int)SK_AURORA, (int)SK_NEBULA, (int)SK_NEBHUE, (int)SK_METEORS, (int)SK_GALAXY, (int)SK_SHINE }) a[i] = lerpf(a[i], b[i], f); // the wind blows the same everywhere, and snow lies where the land says
}
// The sky over where you are: tile(x, z) is the one so many tiles further, or null.
template <class F> static SkyR skyAt(const Scene& s, vec3 p, F tile) {
    SkyR o = s.sky;
    const TileData* mid = s.kind || !s.graph ? 0 : tile(0, 0);
    if (!mid) return o;
    const bool piece = s.lay.mode == LAY_PIECE, all = s.lay.mode == LAY_SURFACE;
    const float r = piece ? s.lay.size * .3f : 18;
    if (piece) p = V(s.lay.cx, 0, s.lay.cz);
    for (size_t i = 0; i < mid->air.size(); i++) {
        const AirMask& m = mid->air[i];
        float sum = 0;
        int n = 0;
        if (all)
            for (float x : m.f) sum += x, n++;
        for (int k = 0; k < 9 && !all; k++) {
            float x = p.x + (k % 3 - 1) * r, z = p.z + (k / 3 - 1) * r;
            const int a = (int)floorf(x / TILE), b = (int)floorf(z / TILE);
            const TileData* d = a || b ? tile(a, b) : mid;
            if (!d || i >= d->air.size() || d->air[i].kind != m.kind) continue;
            const int N = AirMask::N;
            x = clampf((x / TILE - a) * (N - 1), 0, N - 1.001f);
            z = clampf((z / TILE - b) * (N - 1), 0, N - 1.001f);
            const int c = (int)x, e = (int)z;
            const float* q = &d->air[i].f[e * N + c];
            sum += lerpf(lerpf(q[0], q[1], x - c), lerpf(q[N], q[N + 1], x - c), z - e);
            n++;
        }
        if (n) mixWeather(o, m.kind, sum / n);
    }
    return o;
}
static void growScene(const Scene& s, int tx, int tz, TileData& o) { // without the edits: those are laid over it when it arrives
    if (s.kind && s.asset)
        makeAsset(*s.asset, s.objHang, o);
    else if (s.kind)
        hangtown::makeObject(s.obj, s.objSeed, s.objV, s.objHang, o);
    else if (GENS[s.land.gen].graph) {
        static const Graph none;
        growGraph(s.graph ? *s.graph : none, s.land.seed, s.lay.mode == LAY_ENDLESS, tx, tz, o, skyInOf(s));
    } else
        GENS[s.land.gen].make(s.land, s.lay.mode == LAY_ENDLESS, tx, tz, o);
}
static Laying layingOf(const Scene& s, int tx, int tz) {
    Laying L;
    L.tx = tx;
    L.tz = tz;
    L.endless = s.lay.mode == LAY_ENDLESS;
    L.bent = s.lay.mode == LAY_SURFACE;
    L.baked = s.baked;
    L.cut = cutOf(s.lay);
    return L;
}
static void layingKey(const Scene& s, float* k) { // roads are built again when this changes: they end where a set piece ends
    bool p = s.lay.mode == LAY_PIECE;
    float v[6] = { (float)s.lay.mode + 1, p ? s.lay.cx : 0, p ? s.lay.cz : 0, p ? s.lay.size : 0, p && s.lay.round ? 1.0f : 0, s.baked ? 1.0f : 0 };
    memcpy(k, v, sizeof v);
}
static void layNow(const Scene& s, TileData& raw, int tx, int tz) { // the roads the nodes asked for, before anything done by hand
    if (raw.lanes.empty() || s.kind) return;
    raw.laid.reset();
    auto d = std::make_shared<TileData>(raw);
    layLanes(*d, layingOf(s, tx, tz), 0);
    layingKey(s, raw.laidFor);
    raw.laid = d;
}
static std::shared_ptr<TileData> withEdits(const Scene& s, const std::shared_ptr<TileData>& raw, int tx, int tz) {
    if (s.kind) return raw;
    const bool none = !s.edits || s.edits->empty(), lanes = !raw->lanes.empty(), shaped = !none && changesGround(*s.edits, s.lay.mode == LAY_ENDLESS, tx, tz);
    if (none && !lanes) return raw;
    if (lanes && !shaped) {
        float k[6];
        layingKey(s, k);
        if (!raw->laid || memcmp(k, raw->laidFor, sizeof k)) layNow(s, *raw, tx, tz);
    }
    if (none) return raw->laid;
    auto d = std::make_shared<TileData>(lanes && !shaped ? *raw->laid : *raw);
    d->laid.reset();
    applyEdits(*s.edits, layingOf(s, tx, tz), *d, lanes && !shaped);
    return d;
}

// ---- files. A few lines of text; a set piece also carries its exact geometry, so later changes to a generator cannot move a stone.
#ifdef _MSC_VER
#pragma optimize("st", off)
#pragma optimize("gs", on)
#endif
static bool saveScape(const std::string& path, const std::string& name, const Scene& s, const TileData* bake) {
    std::string o = "ggscape 1\nname=" + name + "\n";
    auto put = [&](const std::string& k, double v) {
        char b[64];
        snprintf(b, sizeof b, "=%.9g\n", v);
        o += k + b;
    };
    put("kind", s.kind);
    o += std::string("generator=") + GENS[s.land.gen].id + "\n";
    put("preset", s.land.preset);
    put("seed", s.land.seed);
    for (int i = 0; i < GENS[s.land.gen].nPar; i++) put(std::string("knob.") + GENS[s.land.gen].par[i].name, s.land.v[i]);
    const Layout& l = s.lay;
    float lv[10] = { (float)l.mode, (float)l.shape, (float)l.wraps, (float)l.inside, (float)l.round, l.cx, l.cz, l.size, l.thick, l.block };
    static const char* const LN[10] = { "mode", "shape", "wraps", "inside", "round", "x", "z", "size", "thick", "blocks" };
    for (int i = 0; i < 10; i++) put(std::string("layout.") + LN[i], lv[i]);
    put("sky", s.sky.id);
    if (s.sky.id >= SKY_PIC && s.sky.id - SKY_PIC < (int)g_pics.size()) o += "picture=" + g_pics[s.sky.id - SKY_PIC].file + "\n";
    if (isUbx(s.sky.id)) {
        o += "universe=";
        char c[40];
        for (float x : s.sky.u) snprintf(c, sizeof c, "%.6g ", x), o += c;
        o += "\n";
    }
    if (s.style.id) { // by name: the list may grow
        o += std::string("style=") + style::all()[s.style.id].name + "\n";
        for (int i = 0; i < ST_N; i++)
            if (i == ST_HUES) o += std::string("style.") + style::knob(i).name + "=" + style::names()[(int)s.style.v[i]] + "\n";
            else put(std::string("style.") + style::knob(i).name, s.style.v[i]);
    }
    for (int i = 0; i < SK_N; i++) put(std::string("sky.") + SKY_KNOB[i], s.sky.v[i]);
    o += std::string("object=") + hangtown::object(s.obj).name + "\n";
    put("object.seed", s.objSeed);
    put("object.hangs", s.objHang);
    for (int i = 0; i < 6; i++) put("object." + std::to_string(i), s.objV[i]);
    if (s.sky.own)
        for (int i = 0; i < 10; i++) {
            char c[120];
            snprintf(c, sizeof c, "skycolor=%d %.6g %.6g %.6g\n", i, s.sky.c[i].x, s.sky.c[i].y, s.sky.c[i].z);
            o += c;
        }
    put("orbs", s.sky.n);
    for (int i = 0; i < s.sky.n; i++) {
        const Orb& q = s.sky.orb[i];
        o += "orb=";
        char c[40];
        for (int j = 0; j < OB_N + 6; j++) snprintf(c, sizeof c, "%.6g ", j < OB_N ? q.v[j] : (&(j < OB_N + 3 ? q.a : q.b).x)[(j - OB_N) % 3]), o += c;
        o += "\n";
    }
    if (s.asset) o += "mine=1\n" + assetText(*s.asset);
    if (s.graph) o += "nodes=1\n" + graphText(*s.graph);
    std::vector<u8> b(o.begin(), o.end());
    Measured along;
    if (bake && !bake->h.empty() && (!bake->lanes.empty() || (s.edits && !s.edits->roads.empty()))) {
        auto whole = withEdits(s, std::make_shared<TileData>(*bake), 0, 0); // only the ground inside is kept: remember what the roads need of the rest
        for (const FlowP& f : whole->flows) along[f->from] = f->ground;
        for (const FlowP& f : whole->wires) along[f->from] = f->ground;
    }
    if (s.edits) saveEdits(*s.edits, b, &along);
    if (bake && !bake->h.empty()) {
        for (const RoadP& r : bake->lanes) {
            std::string t = roadText(*r, "lane", &along);
            b.insert(b.end(), t.begin(), t.end());
        }
        for (const AirMask& m : bake->air) {
            std::string t = "air=" + std::to_string(m.kind);
            char q[24];
            for (float x : m.f) snprintf(q, sizeof q, " %.3g", x), t += q;
            t += "\n";
            b.insert(b.end(), t.begin(), t.end());
        }
        for (const Life& m : bake->life) {
            char q[200];
            snprintf(q, sizeof q, "life=%d %d %.6g %.6g %.6g %.6g %.6g %.6g %.6g", m.kind, m.seed, m.many, m.size, m.high, m.speed, m.c.x, m.c.y, m.c.z);
            std::string t = q;
            for (float x : m.f) snprintf(q, sizeof q, " %.3g", x), t += q;
            t += "\n";
            b.insert(b.end(), t.begin(), t.end());
        }
        if (bake->see > 0 || !bake->roof.empty()) {
            char q[400];
            const int k = snprintf(q, sizeof q, "cave=%d %.6g %.6g %.6g %.6g %.6g %.6g %.6g %.6g %.6g %.6g %.6g %.6g %.6g %.6g\n", (int)!bake->roof.empty(), bake->dark, bake->lamp, bake->mist, bake->damp, bake->see, bake->deepDark, bake->rock, bake->rough, bake->veins, bake->moss, bake->veinGlow, bake->veinCol.x, bake->veinCol.y, bake->veinCol.z);
            b.insert(b.end(), q, q + k);
        }
        Cut c = cutOf(s.lay);
        int x0 =tmax(0, (int)((c.x - c.half) / GCELL) - 2), z0 = tmax(0, (int)((c.z - c.half) / GCELL) - 2), x1 = tmin(GN, (int)((c.x + c.half) / GCELL) + 3),
            z1 = tmin(GN, (int)((c.z + c.half) / GCELL) + 3);
        std::vector<Part> ps;
        for (const Part& p : bake->parts)
            if (c.has(p.ax, p.az, p.ar * .8f)) ps.push_back(p);
        std::vector<vec3> lamps, beacons;
        for (vec3 q : bake->lamps)
            if (c.has(q.x, q.z, 0)) lamps.push_back(q);
        for (vec3 q : bake->beacons)
            if (c.has(q.x, q.z, 0)) beacons.push_back(q);
        char h[256];
        int n = snprintf(h, sizeof h, "water=%.9g %.6g %.6g %.6g %d\nexact2=%d %d %d %d %zu %zu %zu %d %.9g %d\nmeshes=", bake->water, bake->waterCol.x, bake->waterCol.y, bake->waterCol.z, (int)bake->glow, x0, z0, x1, z1, ps.size(), lamps.size(),
                         beacons.size(), (int)bake->hang, bake->base, bake->nBuild);
        b.insert(b.end(), h, h + n);
        std::vector<bool> in(lib().n, false);
        for (const Part& p : ps) in[p.mesh] = true;
        for (size_t i = 0; i < in.size(); i++) { // only the names that are needed: a grown model's is long
            const std::string& nm = lib().m[i].name;
            if (in[i]) b.insert(b.end(), nm.begin(), nm.end());
            b.push_back(',');
        }
        b.push_back('\n');
        auto raw = [&](const void* p, size_t k) {
            if (k) b.insert(b.end(), (const u8*)p, (const u8*)p + k);
        };
        for (int z = z0; z <= z1; z++)
            for (int x = x0; x <= x1; x++) {
                int i = z * GW + x;
                raw(&bake->gpu[i], sizeof(GroundV));
                float tw[2] = { bake->town[i], bake->wood[i] };
                raw(tw, 8);
            }
        raw(ps.data(), ps.size() * sizeof(Part));
        raw(lamps.data(), lamps.size() * 12);
        raw(beacons.data(), beacons.size() * 12);
        for (int z = z0; z <= z1 && !bake->roof.empty(); z++)
            for (int x = x0; x <= x1; x++) {
                const int i = z * GW + x;
                const float q[3] = { bake->roof[i], bake->hole[i], bake->open[i] };
                raw(q, 12);
                raw(&bake->roofGpu[i], sizeof(GroundV));
            }
    }
    return save_(path, b.data(), b.size());
}
static bool loadScape(const std::string& path, std::string& name, Scene& s, TileData& bake) {
    std::vector<u8> d;
    if (!load_(path, d)) return false;
    s = firstScene();
    bake.reset();
    size_t at = 0;
    bool first = true, known = true;
    std::vector<std::string> meshes;
    int e[4] = {}, hang = 0, nb = 0, roofed = 0;
    size_t np = 0, nl = 0, nc = 0;
    float base = 0;
    bool old = false; // from before the ground had a color of its own
    EditReader er;
    Graph graph;
    std::shared_ptr<Asset> mine, reading;
    while (at < d.size() && meshes.empty()) {
        std::string ln;
        while (at < d.size() && d[at] != '\n') ln += (char)d[at++];
        at++;
        if (first && ln.compare(0, 7, "ggscape")) return false;
        first = false;
        size_t q = ln.find('=');
        if (q == std::string::npos) continue;
        std::string k = ln.substr(0, q), v = ln.substr(q + 1);
        float f = strtof(v.c_str(), 0);
        if (k == "mine") mine = reading = std::make_shared<Asset>();
        else if (k == "own") {
            reading = std::make_shared<Asset>();
            graph.own.push_back(reading);
        } else if (k == "asset" && reading) reading->name = v;
        else if (reading && (k == "piece" || k == "light")) {
            if (!assetLine(*reading, k, v)) return false;
        } else if (graphLine(graph, k, v)) continue;
        else if (int r = er.line(k, v, d, at)) {
            if (r < 0) return false;
            if (k == "model") reading = er.models.back();
        } else if (k == "skycolor") {
            int i;
            vec3 c;
            if (sscanf(v.c_str(), "%d %f %f %f", &i, &c.x, &c.y, &c.z) == 4 && i >= 0 && i < 10) s.sky.c[i] = c, s.sky.own = 1;
        } else if (k == "orbs") { // instead of the ones this sky comes with
            s.sky.n = 0;
            memset((void*)s.sky.orb, 0, sizeof s.sky.orb);
        } else if (k == "orb" && s.sky.n < MAXORB) {
            Orb& q = s.sky.orb[s.sky.n];
            const char* p = v.c_str();
            float w[OB_N + 6];
            int got = 0;
            for (char* e; got < OB_N + 6; got++, p = e) {
                w[got] = strtof(p, &e);
                if (e == p || !(fabsf(w[got]) < 1e6f)) break;
            }
            if (got < OB_N + 6) continue;
            for (int j = 0; j < OB_N; j++) q.v[j] = clampf(w[j], ORB_KNOB[j].lo, ORB_KNOB[j].hi);
            q.a = V(w[OB_N], w[OB_N + 1], w[OB_N + 2]);
            q.b = V(w[OB_N + 3], w[OB_N + 4], w[OB_N + 5]);
            s.sky.n++;
        } else if (k == "air") {
            AirMask m;
            const char* p = v.c_str();
            char* to = 0;
            m.kind = tmax(0, tmin((int)strtol(p, &to, 10), NWEATHER - 1));
            for (p = to; m.f.size() < (size_t)AirMask::N * AirMask::N; p = to) {
                const float x = strtof(p, &to);
                if (to == p || !(x >= 0 && x <= 1)) break;
                m.f.push_back(x);
            }
            if (m.f.size() == (size_t)AirMask::N * AirMask::N) bake.air.push_back(m);
        } else if (k == "life") {
            Life m;
            int used = 0;
            if (sscanf(v.c_str(), "%d %d %f %f %f %f %f %f %f%n", &m.kind, &m.seed, &m.many, &m.size, &m.high, &m.speed, &m.c.x, &m.c.y, &m.c.z, &used) != 9) return false;
            m.kind = tmax(0, tmin(m.kind, LI_N - 1));
            if (!(m.many >= 0 && m.many <= 200 && m.size > .01f && m.size < 50 && m.high >= 0 && m.high <= 1 && m.speed >= 0 && m.speed < 50)) return false;
            char* to = 0;
            for (const char* p = v.c_str() + used; m.f.size() < (size_t)AirMask::N * AirMask::N; p = to) {
                const float x = strtof(p, &to);
                if (to == p || !(x >= 0 && x <= 1)) break;
                m.f.push_back(x);
            }
            if (m.f.size() == (size_t)AirMask::N * AirMask::N) bake.life.push_back(m);
        } else if (k == "cave") {
            if (sscanf(v.c_str(), "%d %f %f %f %f %f %f %f %f %f %f %f %f %f %f", &roofed, &bake.dark, &bake.lamp, &bake.mist, &bake.damp, &bake.see, &bake.deepDark, &bake.rock, &bake.rough, &bake.veins, &bake.moss, &bake.veinGlow, &bake.veinCol.x, &bake.veinCol.y, &bake.veinCol.z) < 7) return false; // older files end after the seventh
            bake.rock = clampf(bake.rock, 0, 5);
            bake.rough = clampf(bake.rough, 0, 1.5f);
            bake.deepDark = tmax(1.0f, bake.deepDark);
        } else if (k == "water") {
            int g;
            if (sscanf(v.c_str(), "%f %f %f %f %d", &bake.water, &bake.waterCol.x, &bake.waterCol.y, &bake.waterCol.z, &g) != 5) return false;
            bake.glow = g != 0;
        } else if (k == "name") name = v;
        else if (k == "kind") s.kind = f > .5f;
        else if (k == "generator") {
            known = false;
            for (int i = 0; i < NGEN; i++)
                if (v == GENS[i].id) {
                    s.land = recipeOf(i, 0, 1);
                    s.graph.reset();
                    known = true;
                }
        } else if (k == "preset") s.land.preset = tmax(0, tmin((int)f, GENS[s.land.gen].nPresets - 1));
        else if (k == "seed") s.land.seed = (u32)strtoul(v.c_str(), 0, 10);
        else if (k == "sky") s.sky = skyDefault((int)f >= SKY_PIC ? 0 : tmax(0, tmin((int)f, SKY_COUNT - 1)));
        else if (k == "picture") {
            for (size_t i = 0; i < g_pics.size(); i++)
                if (g_pics[i].file == v) s.sky = skyDefault(SKY_PIC + (int)i);
        } else if (k == "universe" && isUbx(s.sky.id)) {
            const char* p = v.c_str();
            char* to = 0;
            for (int i = 0; i < UX_N; i++, p = to) {
                const float x = strtof(p, &to);
                if (to == p) break; // from before there was this knob
                s.sky.u[i] = clampf(x, UBX_KNOB[i].lo, UBX_KNOB[i].hi);
            }
        } else if (k == "object") {
            for (int i = 0; i < hangtown::O_COUNT; i++)
                if (v == hangtown::object(i).name) setObject(s, i);
        } else if (k == "object.seed") s.objSeed = (u32)strtoul(v.c_str(), 0, 10);
        else if (k == "object.hangs") s.objHang = f > .5f;
        else if (k.size() == 8 && !k.compare(0, 7, "object.") && k[7] >= '0' && k[7] < '6') s.objV[k[7] - '0'] = f;
        else if (k == "exact" || k == "exact2") {
            old = k == "exact";
            if (sscanf(v.c_str(), "%d %d %d %d %zu %zu %zu %d %f %d", &e[0], &e[1], &e[2], &e[3], &np, &nl, &nc, &hang, &base, &nb) != 10) return false;
        } else if (k == "meshes") {
            std::string w;
            for (char c : v)
                if (c == ',') {
                    meshes.push_back(w);
                    w.clear();
                } else
                    w += c;
        } else if (!k.compare(0, 5, "knob.")) {
            const GenDef& g = GENS[s.land.gen];
            for (int i = 0; i < g.nPar; i++)
                if (k.substr(5) == g.par[i].name) s.land.v[i] = clampf(f, g.par[i].lo, g.par[i].hi);
        } else if (!k.compare(0, 4, "sky.")) {
            for (int i = 0; i < SK_N; i++)
                if (k.substr(4) == SKY_KNOB[i]) s.sky.v[i] = clampf(f, skyLo(i), skyHi(i));
        } else if (k == "style") {
            for (int i = 1; i < style::count(); i++)
                if (v == style::all()[i].name) s.style = style::def(i);
        } else if (!k.compare(0, 6, "style.") && s.style.id) {
            for (int i = 0; i < ST_N; i++) {
                const style::KnobS& q = style::knob(i);
                if (k.substr(6) != q.name) continue;
                if (i == ST_HUES) {
                    for (int j = 0; j < style::count(); j++)
                        if (v == style::names()[j]) s.style.v[i] = (float)j;
                } else if (f == f) s.style.v[i] = clampf(q.step >= 1 ? floorf(f + .5f) : f, q.lo, q.hi);
            }
        } else if (!k.compare(0, 7, "layout.")) {
            std::string w = k.substr(7);
            Layout& l = s.lay;
            if (w == "mode") l.mode = tmax(0, tmin((int)f, 3));
            if (w == "shape") l.shape = tmax(0, tmin((int)f, 2));
            if (w == "wraps") l.wraps = tmax(1, tmin((int)f, 4));
            if (w == "inside") l.inside = f > .5f;
            if (w == "round") l.round = f > .5f;
            if (w == "x") l.cx = clampf(f, 0, TILE);
            if (w == "z") l.cz = clampf(f, 0, TILE);
            if (w == "size") l.size = clampf(f, 16, TILE);
            if (w == "thick") l.thick = clampf(f, 0, 200);
            if (w == "blocks") l.block = !(f >= .5f) ? 0.0f : f < 1.5f ? 1.0f : f < 3 ? 2.0f : f < 6 ? 4.0f : 8.0f;
        }
    }
    if (!known) return false;
    if (GENS[s.land.gen].graph) {
        checkGraph(graph);
        s.graph = graph.n.empty() ? worlds::graphOf(s.land.gen, s.land.preset) : std::make_shared<Graph>(graph);
    }
    s.edits = er.done();
    for (auto& r : er.lanes) bake.lanes.push_back(r);
    s.asset = mine;
    if (meshes.empty()) return true;
    const size_t GB = old ? OLD_GROUND : sizeof(GroundV), PB = old ? OLD_PART : sizeof(Part);
    if (e[0] < 0 || e[1] < 0 || e[2] > GN || e[3] > GN || e[2] < e[0] || e[3] < e[1] || np > 1000000 || nl > 1000000 || nc > 1000000) return false;
    size_t cells = (size_t)(e[2] - e[0] + 1) * (e[3] - e[1] + 1), need = cells * (GB + 8 + (roofed ? 12 + sizeof(GroundV) : 0)) + np * PB + (nl + nc) * 12;
    if (at + need > d.size()) return false;
    bake.hang = hang != 0;
    bake.base = base;
    bake.nBuild = nb;
    bake.h.assign(GW * GW, base);
    bake.road.assign(GW * GW, 14);
    bake.town.assign(GW * GW, 0);
    bake.wood.assign(GW * GW, 0);
    GroundV none = { base, 14, 0, packSn(0, 0), 0 };
    bake.gpu.assign(GW * GW, none);
    bake.lo = 1e9f;
    bake.hi = -1e9f;
    auto raw = [&](void* p, size_t k) {
        if (k) memcpy(p, &d[at], k);
        at += k;
    };
    for (int z = e[1]; z <= e[3]; z++)
        for (int x = e[0]; x <= e[2]; x++) {
            int i = z * GW + x;
            float tw[2];
            raw(&bake.gpu[i], GB);
            raw(tw, 8);
            bake.h[i] = bake.gpu[i].h;
            bake.road[i] = bake.gpu[i].road;
            bake.town[i] = tw[0];
            bake.wood[i] = tw[1];
            bake.lo = tmin(bake.lo, bake.h[i]);
            bake.hi = tmax(bake.hi, bake.h[i]);
        }
    std::vector<Part> ps(np);
    for (Part& p : ps) {
        p.roll = 0;
        raw((void*)&p, PB);
    }
    bake.lamps.resize(nl);
    raw((void*)bake.lamps.data(), nl * 12);
    bake.beacons.resize(nc);
    raw((void*)bake.beacons.data(), nc * 12);
    if (roofed) {
        bake.roof.assign(GW * GW, NO_ROOF);
        bake.hole.assign(GW * GW, 1);
        bake.open.assign(GW * GW, 1);
        GroundV up = { base, 1, 0, packSn(0, 0), 0 };
        bake.roofGpu.assign(GW * GW, up);
        for (int z = e[1]; z <= e[3]; z++)
            for (int x = e[0]; x <= e[2]; x++) {
                const int i = z * GW + x;
                float q[3];
                raw(q, 12);
                bake.roof[i] = q[0], bake.hole[i] = q[1], bake.open[i] = q[2];
                raw(&bake.roofGpu[i], sizeof(GroundV));
            }
    }
    std::vector<int> now(meshes.size(), -2);
    bool regrow = isCity(s.land.gen);
    if (s.graph)
        for (const Node& q : s.graph->n) regrow = regrow || (!q.off && (q.type == N_CITY || q.type == N_SLAB));
    if (regrow && !s.kind) { // its streets and freeways were made for the spot: build them once more, and keep them by their names
        TileData t;
        growScene(s, 0, 0, t);
        std::map<std::string, int> laid;
        for (const Part& p : t.parts)
            if (!lib().m[p.mesh].name.compare(0, 5, "laid:")) laid[lib().m[p.mesh].name] = p.mesh;
        for (size_t i = 0; i < meshes.size(); i++) {
            auto it = laid.find(meshes[i]);
            if (it != laid.end()) now[i] = it->second;
        }
        bake.hold = t.hold;
    }
    for (Part& p : ps) { // meshes are remembered by name: their numbers move when a new project is imported
        if (p.mesh >= meshes.size()) return false;
        int& to = now[p.mesh];
        if (to == -2) to = meshes[p.mesh].empty() ? -1 : plants::meshOf(meshes[p.mesh]);
        if (to < 0) continue;
        p.mesh = (u16)to;
        bake.parts.push_back(p);
    }
    s.baked = true;
    return true;
}

#ifdef _MSC_VER
#pragma optimize("", on)
#endif

// ---- background work
struct Job {
    int kind; // 0 a tile of what is on show, 1 a thumbnail, 2 the little pictures on the nodes
    int version, tx, tz, slot;
    Scene s;
    std::shared_ptr<TileData> out;
    std::shared_ptr<TileData> blocks; // the same in its style and in blocks, as long as nothing was done to it by hand
    std::vector<u8> px;
    std::vector<vec3> range;
};
struct Workers {
    std::mutex m;
    std::condition_variable cv;
    std::deque<Job> todo, done;
    std::vector<std::thread> th;
    int busy = 0, latest = 0;
    bool quit = false;
    void start(int n) {
        for (int i = 0; i < n; i++)
            th.emplace_back([this] {
                SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST);
                std::unique_lock<std::mutex> k(m);
                for (;;) {
                    cv.wait(k, [this] { return quit || !todo.empty(); });
                    if (quit) return;
                    Job j = std::move(todo.front());
                    todo.pop_front();
                    if (j.kind == 0 && j.version != latest) continue;
                    busy++;
                    k.unlock();
                    if (j.kind == 2) sketchGraph(*j.s.graph, j.s.land.seed, j.s.lay.mode == LAY_ENDLESS, j.tx, j.tz, j.px, j.range, skyInOf(j.s));
                    else {
                        j.out = std::make_shared<TileData>();
                        growScene(j.s, j.tx, j.tz, *j.out);
                        if (j.kind == 1) j.out = withEdits(j.s, j.out, j.tx, j.tz);
                        else layNow(j.s, *j.out, j.tx, j.tz);
                        if (j.s.lay.block > 0 || j.s.style.id) j.blocks = shownOf(j.s, j.out->laid ? j.out->laid : j.out, j.tx, j.tz);
                    }
                    k.lock();
                    busy--;
                    done.push_back(std::move(j));
                }
            });
    }
    void add(const Job& j) {
        std::lock_guard<std::mutex> k(m);
        if (j.kind == 0) {
            latest = tmax(latest, j.version);
            size_t at = 0;
            while (at < todo.size() && todo[at].kind == 0) at++;
            todo.insert(todo.begin() + at, j);
        } else if (j.kind == 2)
            todo.push_front(j);
        else
            todo.push_back(j);
        cv.notify_one();
    }
    void drop() { // whatever was asked for before is no longer wanted
        std::lock_guard<std::mutex> k(m);
        for (size_t i = todo.size(); i-- > 0;)
            if (todo[i].kind == 0) todo.erase(todo.begin() + i);
    }
    bool take(Job& j, int kind) {
        std::lock_guard<std::mutex> k(m);
        for (size_t i = 0; i < done.size(); i++)
            if (done[i].kind == kind) {
                j = std::move(done[i]);
                done.erase(done.begin() + i);
                return true;
            }
        return false;
    }
    bool idle() {
        std::lock_guard<std::mutex> k(m);
        return todo.empty() && !busy && done.empty();
    }
    void stop() {
        {
            std::lock_guard<std::mutex> k(m);
            quit = true;
        }
        cv.notify_all();
        for (auto& t : th) t.join();
        th.clear();
    }
};

struct Glim { // something that lights up what is around it
    vec3 p, c;
    float r;
};
struct Home { // where one group goes round and round, between lo and hi
    int life, n;
    float x, z, R, lo, hi, ph;
};
struct Live { // a grown tile, ready to draw
    int tx, tz, version, slot;
    unsigned long long used;
    std::shared_ptr<TileData> d, raw; // with what was done by hand, and as it was grown
    std::shared_ptr<TileData> see;    // what is drawn, picked and exported: d itself, or d in blocks
    int serial = 0;     // goes up whenever d is another one
    bool stale = false; // something was done to it by hand since
    bool recast = false; // the same land, but in other blocks than it is shown in
    std::vector<Inst> in;
    std::vector<vec3> mid; // middle of each part, for culling
    std::vector<float> roof; // the highest things on it, for whoever flies over: see air.h
    // caves and clear water: deep.h
    std::vector<Glim> glims; // what gives light on it
    std::vector<Home> homes; // who lives there, and where
    std::vector<u32> info;   // light, roof and holes for the shaders. Empty: there is nothing of the kind
    long long lit = -1;      // the neighbors whose light is in it
    float roofHi = -1e9f;    // the highest place of the roof
};
static std::vector<float> roofOf(const TileData& d);
static void deepReady(Live& l);
static float motionOf(int mesh, float scale);
static int stoneOf(int mesh);
static vec3 likeGround(const TileData& d, const Part& p, int st);
struct Painting { // a model that is a painting: its middle, how large, and its colors
    u32 gen = ~0u;
    bool is = false;
    vec3 mid;
    float size;
    grow::Made q;
};
static const Painting& paintingOf(int mesh);
static bool onRock(const TileData& d, const Part& p);
static float in24(vec3 c) { return (float)((int)(clampf(c.x, 0, 1) * 255 + .5f) << 16 | (int)(clampf(c.y, 0, 1) * 255 + .5f) << 8 | (int)(clampf(c.z, 0, 1) * 255 + .5f)); } // a color as one number
static void ready(Live& l, const Scene& s, const std::shared_ptr<TileData>& have = std::shared_ptr<TileData>()) { // have: it was styled and put in blocks already
    l.see = have && have->block == s.lay.block && have->dressed == styleKey(s) ? have : shownOf(s, l.d, l.tx, l.tz);
    const TileData& d = *l.see;
    l.in.resize(d.parts.size());
    l.mid.resize(d.parts.size());
    l.roof = roofOf(d);
    for (size_t i = 0; i < d.parts.size(); i++) {
        const Part& p = d.parts[i];
        Xf m = partXf(p);
        Inst q = { { m.x.x, m.y.x, m.z.x, m.t.x, m.x.y, m.y.y, m.z.y, m.t.y, m.x.z, m.y.z, m.z.z, m.t.z }, { p.tint.x, p.tint.y, p.tint.z, 1 }, { (float)p.mat, motionOf(i < d.src.size() && p.mat == MAT_VOX ? d.src[i] : p.mesh, 1), p.tex, p.seed } };
        if (lib().m[p.mesh].earth && p.mat == MAT_MODEL) q.misc[1] = lib().m[p.mesh].earth * 1000.0f, q.misc[2] = lib().m[p.mesh].mid;
        if (p.mat == MAT_MODEL && !d.roof.empty() && d.rough > 0)
            if (const int st = stoneOf(p.mesh)) {
                const vec3 c = likeGround(d, p, st);
                q.misc[2] = (float)-(st & 3), q.tint[0] = c.x, q.tint[1] = c.y, q.tint[2] = c.z;
            }
        if (p.mat == MAT_MODEL && paintingOf(p.mesh).is) q.misc[2] = onRock(d, p) ? -4.0f : -3.0f, q.misc[3] = in24(V(paintingOf(p.mesh).q.c[0].x * p.tint.x, paintingOf(p.mesh).q.c[0].y * p.tint.y, paintingOf(p.mesh).q.c[0].z * p.tint.z));
        if (d.dressed && style::isBit(p.mat == MAT_VOX && i < d.src.size() ? d.src[i] : p.mesh)) q.tint[3] = 0; // it has the colors of its style already
        l.in[i] = q;
        vec3 c = p.p;
        if (p.mat == MAT_ROCK) c += m.y * -.5f;
        if (p.mat == MAT_WATER) c += m.y * .5f;
        l.mid[i] = c;
    }
    deepReady(l);
}

static bool inView(const ViewDesc& v, vec3 rel, float rad) {
    float z = dot(rel, v.f);
    if (z < -rad) return false;
    return fabsf(dot(rel, v.r)) - rad * sqrtf(1 + v.tx * v.tx) < z * v.tx + .01f && fabsf(dot(rel, v.u)) - rad * sqrtf(1 + v.ty * v.ty) < z * v.ty + .01f;
}
static void fxQuad(std::vector<FxV>& o, vec3 a, vec3 b, vec3 c, vec3 d, float shape, vec3 col, float al) {
    FxV q[4] = { { a, -1, -1, shape, col.x, col.y, col.z, al }, { b, 1, -1, shape, col.x, col.y, col.z, al }, { c, 1, 1, shape, col.x, col.y, col.z, al }, { d, -1, 1, shape, col.x, col.y, col.z, al } };
    static const int ix[6] = { 0, 1, 2, 0, 2, 3 };
    for (int i : ix) o.push_back(q[i]);
}
static void fxDisc(std::vector<FxV>& o, const ViewDesc& v, vec3 rel, float r, vec3 col) {
    vec3 x = v.r * r, y = v.u * r;
    if (v.round) {
        vec3 z = norm(rel), a = norm(cross(fabsf(z.y) < .9f ? V(0, 1, 0) : V(1, 0, 0), z));
        x = a * r;
        y = cross(z, a) * r;
    }
    fxQuad(o, rel - x - y, rel + x - y, rel + x + y, rel - x + y, 0, col, 0);
}
static void fxLine(std::vector<FxV>& o, vec3 a, vec3 b, float w, vec3 col, float al) {
    vec3 s = norm(cross(b - a, (a + b) * .5f));
    fxQuad(o, a - s * w, a + s * w, b + s * w, b - s * w, 1, col * al, al);
}

static ViewDesc viewOf(vec3 cam, float yaw, float pitch, float fov, float aspect) {
    ViewDesc v;
    Xf m = xfLook(cam, yaw, pitch);
    v.cam = cam;
    v.f = -m.z;
    v.r = m.x;
    v.u = m.y;
    v.ty = tanf(fov * PI / 360);
    v.tx = v.ty * aspect;
    return v;
}
static void applySky(FrameDesc& f, const SkyR& s, bool hang, bool open) { // open: seen from outside, no ground anywhere near
    bool pic = s.id >= SKY_PIC && s.id - SKY_PIC < (int)g_pics.size() && g_pics[s.id - SKY_PIC].ready;
    float az = s.v[SK_AZ], el = s.v[SK_EL];
    f.hdr = pic;
    f.hdrTurn = 0;
    f.hdrExposure = 1;
    f.night = isUbx(s.id) ? ubxNight(s.u) : s.v[SK_NIGHT];
    if (pic) {
        const Picture& p = g_pics[s.id - SKY_PIC];
        memcpy((void*)f.pal, p.pal, sizeof p.pal);
        f.hdrTurn = -az * PI / 180;
        f.hdrExposure = powf(2, el / 10);
        az += p.yaw * 180 / PI;
        el = p.pitch * 180 / PI;
        if (hang) { // the light side is the side away from the ground
            f.pal[8] = mix(p.pal[3], p.pal[0], .4f) * .85f;
            f.pal[9] = mix(p.pal[2], p.pal[0], .3f) * .5f;
        }
    } else {
        int id = tmax(0, tmin(s.id, SKY_COUNT - 1)), a = id, b = id;
        float t = 0;
        if (id == SKY_DRIFT) { // hangtown's endless mode wanders through its eight skies and round again
            float q = clampf(s.v[SK_POS], 0, 8);
            a = (int)q & 7;
            b = (a + 1) & 7;
            t = smooth(.5f, 1, q - floorf(q));
            f.night = tmax(f.night, lerpf(hangtown::SKIES[a].night, hangtown::SKIES[b].night, t));
        }
        for (int i = 0; i < 10; i++) f.pal[i] = s.own ? s.c[i] : mix(skyPal(a).c[i], skyPal(b).c[i], t);
    }
    float w = s.v[SK_WARM];
    for (vec3& c : f.pal) c = V(c.x * (1 + .16f * w), c.y, c.z * (1 - .20f * w));
    f.sun = dirFrom(az * PI / 180, el * PI / 180);
    int where = (int)(s.v[SK_WHERE] + .5f);
    f.below = where == WHERE_BELOW || where == WHERE_BOTH || (where == WHERE_AUTO && hang && !open);
    f.above = where == WHERE_ABOVE || where == WHERE_BOTH || (where == WHERE_AUTO && !hang && !open);
    if (s.v[SK_CLOUD] < .005f) f.below = f.above = false;
    f.cloudAmount = s.v[SK_CLOUD];
    f.cloudLow = (hang ? hangtown::CEIL : 0) - s.v[SK_LEVEL];
    f.cloudHigh = (hang ? hangtown::CEIL : 0) + s.v[SK_LEVEL];
    f.wind = s.v[SK_WIND];
    f.haze = isUbx(s.id) && !ubxAir(s.u) ? 2800 : s.v[SK_HAZE];
    f.stars = open;
    f.roundStars = s.id >= SKY_FIRST_OWN && s.id < SKY_PIC && worlds::airless(skyPal(s.id).name);
    // ---- more suns and planets, and what stands in front of what
    f.nOrb = tmax(0, tmin(s.n, MAXORB));
    f.nLight = 0;
    f.sunSize = pic ? 0 : s.v[SK_SIZE] * s.v[SK_SIZE] / (SUN_SIZE * SUN_SIZE);
    f.sunStrength = s.v[SK_POWER];
    f.eclipse = 0;
    vec3 dir[MAXORB];
    float rad[MAXORB], others = 0, left_ = 1;
    for (int i = 0; i < f.nOrb; i++) {
        dir[i] = orbDir(s.orb[i]);
        rad[i] = s.orb[i].v[OB_SIZE] * PI / 360;
    }
    const float sunR = pic ? .005f : s.v[SK_SIZE] * PI / 360;
    for (int i = 0; i < f.nOrb; i++) {
        const Orb& o = s.orb[i];
        const bool sun = o.v[OB_KIND] < .5f;
        float left = 1;
        for (int j = i + 1; j < f.nOrb; j++) left *= 1 - discHidden(dir[i], rad[i], dir[j], rad[j]);
        if (sunR > 0 && !sun) left_ *= 1 - discHidden(f.sun, sunR, dir[i], rad[i]); // a sun in front of the sun takes nothing away
        const Xf look = xfLook(V(0, 0, 0), o.v[OB_AZ] * PI / 180, o.v[OB_EL] * PI / 180);
        const float t = o.v[OB_TILT] * PI / 180, l = o.v[OB_TIP] * PI / 180, ring = sun || o.v[OB_RING] < 1.3f ? 0 : o.v[OB_RING], light = o.v[OB_LIGHT] * left;
        const vec3 ax = norm((look.y * cosf(t) + look.x * sinf(t)) * cosf(l) + look.z * sinf(l));
        const float reach = tmin(3.1f, sun ? rad[i] * 6 : tmax(rad[i] * 1.4f, ring > 0 ? atanf(sinf(rad[i]) * ring * 1.5f) : 0) + .01f);
        const float v[6][4] = { { dir[i].x, dir[i].y, dir[i].z, rad[i] }, { o.a.x, o.a.y, o.a.z, o.v[OB_KIND] }, { o.b.x, o.b.y, o.b.z, light }, { ax.x, ax.y, ax.z, fmodf(f.time * o.v[OB_SPIN] * PI / 180, 2 * PI) },
                                { o.v[OB_GLOW], o.v[OB_DARK], ring, o.v[OB_AIR] }, { o.v[OB_SEED], o.v[OB_LIGHT], cosf(reach), 0 } };
        memcpy(f.orb[i], v, sizeof v);
        f.nLight += light > 0;
        if (sun) others += light;
    }
    f.pal[7] = f.pal[7] * (f.sunStrength * left_);
    if (left_ < .5f) { // most of it is gone: it gets dark, unless there is another one
        f.eclipse = smooth(.5f, 0, left_) * (1 - clampf(others * 1.5f, 0, 1));
        for (int i = 0; i < 10 && !pic; i++)
            if (i != 4 && i != 7) f.pal[i] = f.pal[i] * (1 - (i < 4 ? .78f : .6f) * f.eclipse);
        f.night = tmax(f.night, .85f * f.eclipse);
    }
    // ---- weather
    const int kind = pic || (!f.below && !f.above) ? 0 : (int)(s.v[SK_KIND] + .5f), fall = (int)(s.v[SK_FALL] + .5f);
    const float g = s.v[SK_GLOOM], much = fall ? s.v[SK_MUCH] : 0;
    auto lum = [](vec3 c) { return c.x * .3f + c.y * .59f + c.z * .11f; };
    if (g > 0) {
        if (!pic)
            for (int i = 0; i < 10; i++) {
                if (i == 4 || i == 7) continue;
                f.pal[i] = mix(f.pal[i], V(.94f, .99f, 1.05f) * lum(f.pal[i]), .8f * g) * (1 - (i == 5 ? .62f : i == 6 ? .42f : .40f) * g);
            }
        f.pal[7] = f.pal[7] * (1 - .85f * g);
        for (int i = 0; i < f.nOrb; i++) f.orb[i][2][3] *= 1 - .85f * g;
    }
    if ((fall == FALL_SAND || fall == FALL_ASH) && !pic) { // it is in the air everywhere
        const vec3 in = fall == FALL_SAND ? V(1.18f, .90f, .58f) : V(1.0f, .95f, .92f);
        for (int i = 0; i < 10; i++)
            if (i != 4 && i != 7) f.pal[i] = mix(f.pal[i], in * lum(f.pal[i]), (fall == FALL_SAND ? .75f : .45f) * much);
        f.pal[7] = f.pal[7] * (1 - .55f * much);
    }
    static const float LESS[FALL_N] = { 1, .60f, .42f, .7f, .30f, .62f, .8f, 1, 1, 1 }; // how far you still see
    f.haze *= lerpf(1, LESS[fall], much);
    const float flash = strikeAt(f.time, s.v[SK_BOLT]).light;
    if (flash > 0 && !pic)
        for (int i = 0; i < 10; i++)
            if (i != 4 && i != 7) f.pal[i] += V(.30f, .33f, .42f) * (flash * (i == 2 || i == 5 ? 1.2f : i > 7 ? 1.4f : .8f));
    static const float SHADE[CLOUD_N] = { 0, .62f, .72f, .15f, .30f, 0 };
    f.shine = s.v[SK_SHINE];
    const float wx[4][4] = { { (float)kind, s.v[SK_THICK], open || pic ? 0 : SHADE[kind] * (1 - g), s.v[SK_LIES] }, { open ? 0 : s.v[SK_FOG], s.v[SK_FOGH], s.v[SK_WET], fall == FALL_RAIN ? much : 0 }, { s.v[SK_BOW], s.v[SK_AURORA], flash, g }, { s.v[SK_NEBULA], s.v[SK_NEBHUE], s.v[SK_METEORS], s.v[SK_GALAXY] } };
    memcpy(f.wx, wx, sizeof wx);
}

#include "planet.h"
static float globeAt(double lat, double lon, bool sea, float cut) { return planet::heightAt(lat, lon, sea, cut); }

// Everything that can throw a shadow into the picture, also what stands behind you. Renderer::shadows() sorts it into the sun's maps.
static void castTile(FrameDesc& f, const Live& l, float ox, float oz, const Cut& cut, int lines) {
    if (!f.casts()) return;
    const TileData& d = *l.see;
    const vec3 cam = f.view.cam;
    const float px = 2 * f.view.ty / lines;
    for (size_t i = 0; i < l.in.size(); i++) {
        const Part& p = d.parts[i];
        if (p.bound <= 0 || p.mat == MAT_WATER || (cut.on && !cut.has(p.ax, p.az, p.ar * .8f))) continue;
        const MeshDef& k = lib().m[p.mesh];
        if (k.big) continue;
        vec3 q = l.mid[i];
        q.x += ox;
        q.z += oz;
        const vec3 rel = f.surf.point(q) - cam;
        const float dist = len(rel), rad = p.bound * (f.surf.shape >= 0 ? 1.8f : 1.05f);
        int in_ = 0;
        for (int c = 0; c < 4; c++) // whatever is only a few points large there stays out
            if (f.castMask >> c & 1 && p.bound > f.reachOf(c) / 1024 * (c ? 5.0f : 3.0f) && (k.tiny <= 0 || c == 0) && f.inSun(c, rel, rad)) in_ |= 1 << c;
        if (!in_) continue;
        const Inst& in = l.in[i];
        if (in.misc[2] < -3.5f && p.mat == MAT_MODEL) continue; // paint on a rock
        FrameDesc::Cast a;
        a.maps = in_;
        a.in = in;
        a.in.r[3] += ox;
        a.in.r[11] += oz;
        const float turn = p.mat == MAT_VOX ? .36f / p.tex : k.grown ? tmax(p.bound * .012f, .004f) : .13f;
        a.mesh = k.far_ >= 0 && dist * px > turn ? k.far_ : p.mesh; // the one that is drawn as well, or it would shade itself
        a.far_ = k.far_ >= 0 ? k.far_ : p.mesh;
        f.cast.push_back(a);
    }
}
// Put one tile (at an offset) into the frame, leaving out what cannot be seen.
static void addTile(FrameDesc& f, const Live& l, float ox, float oz, const Cut& cut, float reach, int lines) {
    const ViewDesc& v = f.view;
    const TileData& d = *l.see;
    bool bent = f.surf.shape >= 0;
    float px = 2 * v.ty / lines, dim = 1e9f; // from here on the water hides how rough something is
    if (!bent && !cut.on && !d.h.empty()) { // nobody sees further than this
        const float x = v.cam.x - TILE * floorf(v.cam.x / TILE), z = v.cam.z - TILE * floorf(v.cam.z / TILE);
        if (d.see > 0 && v.cam.y < d.water) reach = tmin(reach, d.see * 2.4f), dim = d.see * .75f;
        else if (!d.roof.empty() && v.cam.y < d.roofAt(x, z)) reach = tmin(reach, 300.0f);
    }
    if (!d.h.empty() && !d.col.empty()) {
        u64 in = 0;
        for (int i = 0; i < 64; i++) {
            const float r[2] = { d.part[i][0], tmax(d.part[i][1], l.roofHi) };
            const vec3 c = V(ox + (i % 8 + .5f) * TILE / 8, (r[0] + r[1]) * .5f, oz + (i / 8 + .5f) * TILE / 8) - v.cam;
            const float rad = sqrtf(TILE * TILE / 128 + (r[1] - r[0]) * (r[1] - r[0]) * .25f) + d.block + 2;
            if (bent || (inView(v, c, rad) && len(c) < reach + rad)) in |= 1ull << i;
        }
        TileDraw t = { { ox, d.block, oz, (float)l.slot }, { cut.x, cut.z, cut.half, cut.on ? (cut.round ? 2.0f : 1.0f) : 0.0f }, { d.hang ? d.hi + 2 * d.block : d.lo - 2 * d.block, 0, 0, 0 } };
        if (f.casts() && !bent && d.roof.empty()) f.landCast.push_back({ t, ~0ull, V(ox + TILE / 2, (d.lo + d.hi) * .5f, oz + TILE / 2) - v.cam, TILE * .5f, (d.hi - d.lo) * .5f });
        if (in) {
            f.tiles.push_back(t);
            f.seen.push_back(in);
        }
        if (in && !d.roofCol.empty()) {
            TileDraw u = t;
            u.off[3] += Renderer::SLOTS;
            u.water[0] = l.roofHi + 3 * d.block;
            u.water[3] = 3;
            f.tiles.push_back(u);
            f.seen.push_back(in);
        }
        if (in && d.water > d.lo) {
            float w[4] = { d.water, d.waterCol.x + floorf(d.waterCol.y * 255) * 2, d.waterCol.z, d.glow ? 2.0f : d.see > 0 ? 4.0f : 1.0f };
            memcpy(t.water, w, sizeof w);
            f.tiles.push_back(t);
            f.seen.push_back(in);
        }
    } else if (!d.h.empty()) {
        float hi = tmax(tmax(d.hi, d.water), l.roofHi);
        vec3 c = V(ox + TILE / 2, (d.lo + hi) * .5f, oz + TILE / 2);
        TileDraw t = { { ox, 0, oz, (float)l.slot }, { cut.x, cut.z, cut.half, cut.on ? (cut.round ? 2.0f : 1.0f) : 0.0f }, { 0, 0, 0, 0 } };
        if (d.water > d.lo && d.see <= 0 && !d.glow) t.water[0] = d.water, t.water[1] = 1; // where it is wet
        if (f.casts() && !bent && d.roof.empty()) f.landCast.push_back({ t, ~0ull, c - v.cam, TILE * .5f, (hi - d.lo) * .5f });
        if (!bent && !inView(v, c - v.cam, TILE * .72f + (hi - d.lo) + 60)) return castTile(f, l, ox, oz, cut, lines);
        f.tiles.push_back(t);
        f.seen.push_back(~0ull);
        if (!d.roofGpu.empty()) {
            TileDraw u = t;
            u.off[3] += Renderer::SLOTS;
            u.water[3] = 3;
            f.tiles.push_back(u);
            f.seen.push_back(~0ull);
        }
        if (d.water > d.lo) {
            float w[4] = { d.water, d.waterCol.x + floorf(d.waterCol.y * 255) * 2, d.waterCol.z, d.glow ? 2.0f : d.see > 0 ? 4.0f : 1.0f };
            memcpy(t.water, w, sizeof w);
            f.tiles.push_back(t);
            f.seen.push_back(~0ull);
        }
    }
    castTile(f, l, ox, oz, cut, lines);
    const bool over = !bent && !cut.on && d.see > 0 && v.cam.y > d.water;
    for (size_t i = 0; i < l.in.size(); i++) {
        const Part& p = d.parts[i];
        if (cut.on && !cut.has(p.ax, p.az, p.ar * .8f)) continue;
        if (lib().m[p.mesh].big && p.mat == MAT_MODEL) {
            if (!bent) planet::add(planet::ballOf(p), f, lines);
            continue;
        }
        vec3 q = l.mid[i];
        q.x += ox;
        q.z += oz;
        vec3 rel = f.surf.point(q) - v.cam;
        float d2 = dot(rel, rel), far_ = tmin(reach + p.bound, p.bound / (px * (p.bound < 3.2f ? 2.4f : 1.0f)));
        const MeshDef& k = lib().m[p.mesh];
        if (k.tiny > 0 && k.reach > 0) { // they thin out with distance, or a meadow would be mostly specks nobody can make out
            const float often = i * .618034f;
            far_ = tmin(far_, k.tiny * p.bound / k.reach / (px * .35f) * (.45f + .55f * (often - floorf(often))));
        }
        if (d2 > far_ * far_ || !inView(v, rel, p.bound * (bent ? 1.8f : 1.05f))) continue;
        float murk = 0; // looking down into clear water: how much of it lies in between
        if (over && q.y + p.bound < d.water) murk = sqrtf(d2) * (d.water - q.y - p.bound) / (v.cam.y - q.y);
        if (murk > d.see * 2.2f) continue;
        Inst n = l.in[i];
        n.r[3] += ox;
        n.r[11] += oz;
        if (p.bound <= 0) continue;
        if (n.misc[2] < -2.5f && p.mat == MAT_MODEL) { // a painting: the rock itself is drawn with it on. -4: and no slab
            const Painting& k = paintingOf(p.mesh);
            const float s = len(V(n.r[0], n.r[4], n.r[8]));
            FrameDesc::Mark a = { d2, {} };
            for (int r = 0; r < 3; r++) {
                const float* m = n.r + r * 4;
                a.v[0][r] = m[0] * k.mid.x + m[1] * k.mid.y + m[2] * k.mid.z + m[3];
                a.v[1][r] = m[0] / s, a.v[2][r] = m[1] / s;
            }
            a.v[0][3] = k.size * s / 1.12f;
            a.v[3][0] = in24(k.q.c[1]), a.v[3][1] = in24(k.q.c[2]), a.v[3][2] = (float)(k.q.seed % 911 + (int)p.seed), a.v[3][3] = k.q.v[grow::NO_MANY];
            f.marks.push_back(a);
            if (n.misc[2] < -3.5f) continue;
        }
        float turn = p.mat == MAT_VOX ? .36f / p.tex : k.grown ? tmax(p.bound * .012f, .004f) : .13f; // a grown one can be a daisy or a redwood. Blocks get bigger once they are smaller than three pixels
        f.add(k.far_ >= 0 && (d2 * px * px > turn * turn || d2 > dim * dim || murk > d.see * .6f) ? k.far_ : p.mesh, n);
    }
    auto clear = [&](float r) { return expf(-powf(r / f.haze, 2.3f)); };
    for (vec3 q : d.lamps) {
        if (cut.on && !cut.has(q.x, q.z, 0)) continue;
        vec3 r = f.surf.point(V(q.x + ox, q.y, q.z + oz)) - v.cam;
        float L = len(r);
        if (L < tmin(reach, 420.0f) && inView(v, r, 2)) fxDisc(f.fx, v, r, 1.1f, V(.42f, .28f, .12f) * (clear(L) * smooth(420, 200, L)));
    }
    for (size_t i = 0; i < d.beacons.size(); i++) {
        vec3 q = d.beacons[i];
        if (cut.on && !cut.has(q.x, q.z, 0)) continue;
        vec3 r = f.surf.point(V(q.x + ox, q.y, q.z + oz)) - v.cam;
        float L = len(r), b = fmodf(f.time * .7f + i * .37f, 1.0f) < .18f ? 1.0f : .15f;
        if (L < reach && inView(v, r, 2)) fxDisc(f.fx, v, r, tmax(.35f, L * px * 1.8f), V(1.3f, .25f, .20f) * (b * clear(L * .8f)));
    }
}

#ifdef _MSC_VER
#pragma optimize("st", off) // small rather than fast
#pragma optimize("gs", on)
#endif
struct Cam { // where you stand, and how far ahead the point is that you turn around
    vec3 p;
    float yaw, pitch, dist;
    int tx, tz; // whole tiles walked in an endless world
    vec3 aim() const { return p + dirFrom(yaw, pitch) * dist; }
};
static Cam camAt(vec3 aim, float yaw, float pitch, float dist) {
    Cam c = { aim - dirFrom(yaw, pitch) * dist, yaw, pitch, dist, 0, 0 };
    return c;
}
static void objectBox(const TileData& d, vec3& lo, vec3& hi) {
    lo = V(1e9f, 1e9f, 1e9f);
    hi = -lo;
    for (const Part& p : d.parts) {
        Xf m = partXf(p);
        grow::Verts k = grow::vertsOf(p.mesh);
        for (u32 i = 0; i < k.n; i++) {
            const Vtx& v = k.p[i];
            vec3 q = mul(m, V(v.p[0], v.p[1], v.p[2]));
            lo = V(tmin(lo.x, q.x), tmin(lo.y, q.y), tmin(lo.z, q.z));
            hi = V(tmax(hi.x, q.x), tmax(hi.y, q.y), tmax(hi.z, q.z));
        }
    }
    if (d.parts.empty()) lo = hi = V(0, 0, 0);
}
// Somewhere inside a cave, or down in clear water, with room around it and a long way to look. at.dist 0: there is no such place
static Cam camInside(const TileData& d) {
    Cam best = {};
    float most = -1e9f;
    const bool cave = !d.roof.empty(), sea = d.see > 0 && d.water > NO_WATER * .5f;
    auto wrap = [](float x) { return x - TILE * floorf(x / TILE); };
    auto space = [&](float x, float z, float& lo, float& hi) { // what one can be in there
        x = wrap(x), z = wrap(z);
        lo = d.ground(x, z);
        hi = tmin(cave ? d.roofAt(x, z) : NO_ROOF, 1e4f);
        if (!sea) return;
        if (cave && (hi - tmax(lo, d.water) > 4 || d.water - lo < 5)) lo = tmax(lo, d.water); // over the water, if there is room
        else hi = tmin(hi, d.water);
    };
    float much[32][32] = {}; // how much there is to see in each 16 m
    for (const Part& p : d.parts)
        if (p.bound > .8f) much[(int)(wrap(p.p.z) / 16) & 31][(int)(wrap(p.p.x) / 16) & 31] += tmin(p.bound * p.bound, 9.0f);
    auto there = [&](vec3 p) { return tmin(much[(int)(wrap(p.z) / 16) & 31][(int)(wrap(p.x) / 16) & 31], 50.0f); };
    for (int j = 0; j < 25; j++)
        for (int i = 0; i < 25; i++) {
            const float x = (i + .5f) * TILE / 25, z = (j + .5f) * TILE / 25;
            float lo, hi;
            space(x, z, lo, hi);
            if (hi - lo < 5) continue;
            const float y = lo + tmin((tmin(hi, lo + 60) - lo) * .45f, !sea || cave ? 7.0f : d.water - lo > 2.5f * d.deepDark ? 5.0f : 9.0f); // where it is dark, closer to the bottom
            float far_[24], sum = 0;
            for (int k = 0; k < 24; k++) {
                const vec3 to = dirFrom(k * PI / 12, 0);
                float t = 4;
                for (; t < 130; t += 4) {
                    space(x + to.x * t, z + to.z * t, lo, hi);
                    if (lo > y - 1 || hi < y + 1) break;
                }
                far_[k] = t;
                sum += t;
            }
            for (int k = 0; k < 24; k++) {
                const float wide = tmin(far_[k], tmin(far_[(k + 1) % 24], far_[(k + 23) % 24]));
                space(x, z, lo, hi);
                float score = tmin(wide, cave ? 80.0f : 50.0f) + far_[k] * (cave ? .3f : .1f) + sum / 24 * (cave ? .4f : .1f) + tmin(hi - lo, 30.0f) - there(V(x, 0, z)) * .5f;
                for (int s = 1; s <= 3; s++) score += there(V(x, 0, z) + dirFrom(k * PI / 12, 0) * (s * 13.0f + 4)) * (cave ? .3f : .9f);
                for (int s = 1; s <= 3; s++) { // rather toward the light
                    const vec3 p = V(x, 0, z) + dirFrom(k * PI / 12, 0) * (s * 24.0f);
                    if (cave && s * 24 < far_[k]) score += d.open[(size_t)(wrap(p.z) / GCELL) * GW + (size_t)(wrap(p.x) / GCELL)] * 60;
                }
                if (score <= most) continue;
                most = score;
                Cam c = { V(x, y, z), k * PI / 12, cave ? .02f : -.09f, 24, 0, 0 };
                best = c;
            }
        }
    return best;
}
// A good first look at a scene.
// Worlds one does not look at from above: they begin where somebody stands, at the height of their eyes
struct Eyes {
    const char* world;
    float x, z, yaw, pitch; // degrees
};
static const Eyes EYES[] = { { "the way home", 256.5f, 455, 0, 9 } };
static const float STANDING = 1.65f;
static const Eyes* eyesOf(const Scene& s) {
    if (s.kind || !worlds::isStart(s.land.gen) || s.land.preset < 0 || s.land.preset >= worlds::NSTART || s.lay.mode == LAY_PIECE || s.lay.mode == LAY_SURFACE) return 0;
    for (const Eyes& e : EYES)
        if (!strcmp(worlds::startOf(s.land.preset).name, e.world)) return &e;
    return 0;
}
static Cam camFor(const Scene& s, const TileData* d) {
    if (const Eyes* e = d && !d->h.empty() ? eyesOf(s) : 0) {
        const Cam c = { V(e->x, tmax(d->ground(e->x, e->z), d->water) + STANDING, e->z), e->yaw * PI / 180, e->pitch * PI / 180, 6, 0, 0 };
        return c;
    }
    bool hang = s.hang();
    float base = hang ? hangtown::CEIL : 0;
    if (s.kind) {
        if (const planet::Ball b = planet::ballIn(d); b.on) { // from out in space, over the Atlantic
            Cam c = { planet::placeAt(b, planet::dirOf(24, -48), 14500), 0, -PI / 2 + .02f, 1000, 0, 0 };
            return c;
        }
        vec3 lo = V(250, base - 5, 250), hi = V(262, base + 5, 262);
        if (d) objectBox(*d, lo, hi);
        const std::string nm = d && !d->parts.empty() ? lib().m[d->parts[0].mesh].name.substr(0, 9) : "", what = nm.size() == 9 ? nm.substr(5) : ""; // these have a face, and it looks to -z
        return camAt((lo + hi) * .5f, what == "vehi" || what == "mach" || what == "airc" || what == "ball" || what == "bird" ? PI + .62f : .62f, hang ? .16f : -.20f, len(hi - lo) * .95f + tmin(3.0f, len(hi - lo) * .3f + .2f));
    }
    const Layout& l = s.lay;
    if (l.mode == LAY_SURFACE) {
        float rho = TILE * l.wraps / (2 * PI);
        bool inner = l.shape != SURF_TORUS && l.inside, tube = l.shape == SURF_TORUS && hang;
        if (tube) return camAt(V(rho * .5f, 0, rho * .9f), 1.65f, 0, rho * .5f);
        if (inner) return l.shape == SURF_CYL ? camAt(V(0, -rho * .2f, 0), .18f, -.03f, rho * 1.9f) : camAt(V(0, -rho * .3f, 0), .4f, -.12f, rho * .5f);
        return camAt(V(0, 0, 0), .6f, l.shape == SURF_TORUS ? -.62f : -.34f, rho * (l.shape == SURF_TORUS ? 4.6f : l.shape == SURF_CYL ? 6.2f : 3.6f) + 90);
    }
    if (GENS[s.land.gen].graph && !hang) { // the ground can be at any height
        float y = 6, relief = 30;
        if (d && !d->h.empty()) {
            y = 0;
            float x0 = l.mode == LAY_PIECE ? l.cx : 256, z0 = l.mode == LAY_PIECE ? l.cz : 256, r = l.mode == LAY_PIECE ? l.size * .4f : 110;
            for (int j = -2; j <= 2; j++)
                for (int i = -2; i <= 2; i++) y += tmax(d->ground(x0 + i * r * .5f, z0 + j * r * .5f), d->water) / 25;
            relief = d->hi - tmax(d->lo, d->water);
        }
        if (l.mode == LAY_PIECE) return camAt(V(l.cx, y, l.cz), .62f, -.46f, l.size * 1.35f + 50 + relief * .3f);
        if (d && !d->h.empty() && !d->hang) {
            float deep = 0; // how much water there is over the ground
            if (d->see > 0)
                for (int i = 0; i < 400; i++) deep += tmax(0.0f, d->water - d->ground((i % 20 + .5f) * TILE / 20, (i / 20 + .5f) * TILE / 20)) / 400;
            if (!d->roof.empty() || deep > 9) {
                const Cam c = camInside(*d);
                if (c.dist > 0) return c;
            }
        }
        Cam c = camAt(V(256, y + 4, 256), .55f, s.sky.n ? -.20f : -.36f, 210 + clampf(relief, 0, 300) * .55f);
        for (int k = 0; k < 11 && d && !d->h.empty(); k++) { // steeper, until no hill stands in between
            bool clear = true;
            for (float t = 0; t < .85f; t += .05f) {
                vec3 p = c.p + dirFrom(c.yaw, c.pitch) * (c.dist * t);
                clear = clear && p.y > d->ground(p.x - TILE * floorf(p.x / TILE), p.z - TILE * floorf(p.z / TILE)) + 8;
            }
            if (clear) break;
            c = camAt(V(256, y + 4, 256), c.yaw, c.pitch - .08f, c.dist);
        }
        return c;
    }
    if (isCity(s.land.gen)) {
        const fw::Look& q = fw::LOOKS[tmax(0, tmin(4, s.land.preset))];
        if (l.mode == LAY_PIECE) return camAt(V(l.cx, (d && !d->h.empty() ? d->ground(l.cx, l.cz) : 20) + 8, l.cz), .62f, -.46f, l.size * 1.35f + 50);
        return camAt(V(q.x, q.y, q.z), q.yaw, q.pitch, q.dist);
    }
    if (l.mode == LAY_PIECE) return camAt(V(l.cx, base + (hang ? -12 : 8), l.cz), .62f, hang ? .42f : -.46f, l.size * 1.35f + 50);
    return hang ? camAt(V(256, base - 26, 256), .55f, .20f, 175) : camAt(V(256, 14, 256), .55f, -.30f, 230);
}
// Everything that is the same for the window, a thumbnail and a test picture.
static float groundLevel(const Scene& s, const TileData* d) { // the height that lies right on a surface when a land is wrapped around it
    if (s.hang()) return hangtown::CEIL;
    if (!s.kind && isCity(s.land.gen)) return d ? d->base : 15;
    return !s.kind && GENS[s.land.gen].graph && d && !d->h.empty() ? tmax(d->water, d->lo + (d->hi - d->lo) * .35f) : 0;
}
static void setFrame(FrameDesc& f, const Scene& s, const Cam& c, float aspect, float fov, float time, const TileData* d = 0) {
    f.clear();
    f.walkX = c.tx * TILE;
    f.walkZ = c.tz * TILE;
    f.time = time;
    f.view = viewOf(c.p, c.yaw, c.pitch, fov, aspect);
    if (s.kind)
        if (const planet::Ball b = planet::ballIn(d); b.on) planet::turnView(b, f.view); // down is toward its middle
    bool hang = s.hang(), bent = !s.kind && s.lay.mode == LAY_SURFACE, piece = !s.kind && s.lay.mode == LAY_PIECE;
    SkyR sky = s.sky;
    if (s.kind) { // an object is looked at with the sun behind you
        sky.v[SK_AZ] += 150;
        for (int i = 0; i < sky.n; i++) sky.orb[i].v[OB_AZ] += 150;
    }
    applySky(f, sky, hang, bent);
    if (bent || piece || s.kind) f.haze = 1e6f;
    if (piece) f.wx[0][2] = 0;
    if (s.kind) f.wx[0][2] = f.wx[0][3] = f.wx[1][0] = f.wx[1][2] = f.wx[1][3] = 0; // a model is shown as it is
    if (piece) f.wx[1][0] *= .35f; // it is looked at from far off
    f.side = hang ? 1.0f : -1.0f;
    f.base = groundLevel(s, d);
    f.ledge = 1;
    if (!s.kind) f.surf = Surface::of(s.lay, f.base, hang);
    style::fill(f, s.style, s.sky.id >= SKY_PIC, true);
}
// ---- the nodes that turn the sky, the style and the layout
#ifdef _MSC_VER
#pragma optimize("st", off)
#pragma optimize("gs", on)
#endif
static int skyNamed(const std::string& name) { // which sky that is, or -1
    for (int i = 0; i < SKY_COUNT; i++)
        if (name == skyPal(i).name) return i;
    for (size_t i = 0; i < g_pics.size(); i++)
        if (name == g_pics[i].name || name == g_pics[i].file) return SKY_PIC + (int)i;
    return -1;
}
static std::string nameOfSky(int id) { return id < SKY_PIC ? skyPal(tmax(0, tmin(id, SKY_COUNT - 1))).name : id - SKY_PIC < (int)g_pics.size() ? g_pics[id - SKY_PIC].file : ""; }
static bool clockDrives(const Graph& g) { // does the sky or the style follow a clock?
    for (size_t i = 0; i < g.n.size(); i++)
        for (size_t j = 0; g.n[i].type == N_CLOCK && !g.n[i].off && j < g.n.size(); j++)
            if (NODES[g.n[j].type].fam == F_LOOK && !g.n[j].off && g.uses((int)j, (int)i)) return true;
    return false;
}
struct LookMemo {
    GraphP g;
    float time = -1;
    SkyIn in;
};
static void ownColors(SkyR& s, bool hang) { // from here on its colors are its own: as they are with nothing in front of the sun
    if (s.own) return;
    FrameDesc t;
    SkyR q = s;
    q.v[SK_WARM] = 0;
    q.v[SK_POWER] = 1;
    q.n = 0;
    applySky(t, q, hang, false);
    memcpy((void*)s.c, t.pal, sizeof t.pal);
    s.own = 1;
}
static int driveLook(Scene& s, float time, LookMemo& memo) { // 0: nothing to do, 1: something is another way now, 2: and the layout too
    if (s.kind || !s.graph) return 0;
    const Graph& g = *s.graph;
    bool any = false, reads = false;
    for (const Node& q : g.n) any = any || (NODES[q.type].fam == F_LOOK && !q.off), reads = reads || q.type == N_SKY || q.type == N_SUN;
    const bool fresh = memo.g != s.graph;
    memo.g = s.graph;
    if (!any) return 0;
    SkyIn in = skyInOf(s.sky);
    const bool moved = memcmp(in.v, memo.in.v, sizeof in.v) || in.az != memo.in.az || in.el != memo.in.el;
    if (!fresh && !(reads && moved) && (time == memo.time || !clockDrives(g))) return 0;
    memo.time = time;
    in.time = time;
    in.smoothly = true;
    Eval e(g, s.land.seed, s.lay.mode != LAY_ENDLESS, 0, 0, 8); // what counts is the middle of the first tile
    e.sky = in;
    int out = 1;
    auto num = [&](const Node& q, int slot, float plain) { return q.in[slot] >= 0 ? e.mid(q.in[slot]) : plain; };
    if (fresh) // these only when the nodes change: whatever you turn yourself afterwards stays
        for (const Node& q : g.n) {
            if (q.off) continue;
            if (q.type == N_SKYIS) {
                const int id = skyNamed(q.what);
                if (id >= 0 && id != s.sky.id) s.sky = skyDefault(id);
            } else if (q.type == N_STYLE) {
                for (int i = 0; i < style::count(); i++)
                    if (q.what == style::all()[i].name && i != s.style.id) {
                        s.style = style::def(i);
                        break;
                    }
            } else if (q.type == N_LAYOUT && !s.baked) {
                static const float B[5] = { 0, 1, 2, 4, 8 };
                Layout l;
                l.mode = (int)q.v[0], l.shape = (int)q.v[1], l.wraps = (int)q.v[2], l.inside = q.v[3] > .5f, l.round = q.v[4] > .5f;
                l.size = q.v[7], l.cx = clampf(q.v[5], l.size * .5f, TILE - l.size * .5f), l.cz = clampf(q.v[6], l.size * .5f, TILE - l.size * .5f), l.thick = q.v[8], l.block = B[(int)q.v[9]];
                if (!sameLay(l, s.lay)) {
                    if (l.mode != s.lay.mode) out = 2;
                    s.lay = l;
                }
            }
        }
    int orbs = 0;
    Orb o[MAXORB];
    memset((void*)o, 0, sizeof o);
    bool set = false;
    for (const Node& q : g.n) {
        if (q.off) continue;
        if (q.type == N_SET) {
            const float t = clampf(lerpf(q.v[0], q.v[1], num(q, 0, q.v[2])), 0, 1);
            auto turn = [&](float& v, float to) { v = reads && !fresh ? v + (to - v) * .1f : to; }; // where it follows itself it settles down
            const size_t c = q.what.find(':');
            const std::string of = q.what.substr(0, c), name = c == std::string::npos ? "" : q.what.substr(c + 1);
            if (of == "sky") {
                for (int i = 0; i < SK_N; i++)
                    if (name == SKY_KNOB[i]) {
                        const float to = lerpf(skyLo(i), skyHi(i), t);
                        if (i == SK_KIND || i == SK_FALL || i == SK_WHERE) s.sky.v[i] = floorf(to + .5f);
                        else turn(s.sky.v[i], to);
                    }
            } else if (of == "universe" && isUbx(s.sky.id)) {
                for (int i = 0; i < UX_N; i++)
                    if (name == UBX_KNOB[i].name) s.sky.u[i] = lerpf(UBX_KNOB[i].lo, UBX_KNOB[i].hi, floorf(t * 48 + .5f) / 48); // each one is a picture of its own
            } else if (of == "style" && s.style.id)
                for (int i = 0; i < ST_N; i++) {
                    const style::KnobS& k = style::knob(i);
                    if (name != k.name) continue;
                    const float to = lerpf(k.lo, k.hi, floorf(t * 16 + .5f) / 16); // each one dresses the land again
                    s.style.v[i] = clampf(k.step >= 1 ? floorf(to + .5f) : to, k.lo, k.hi);
                }
        } else if (q.type == N_SKYCOLOR && s.sky.id < SKY_PIC) {
            ownColors(s.sky, s.hang());
            s.sky.c[tmax(0, tmin((int)q.v[0], 9))] = mix(V(q.v[1], q.v[2], q.v[3]), V(q.v[4], q.v[5], q.v[6]), clampf(num(q, 0, q.v[7]), 0, 1));
        } else if (q.type == N_ORB) {
            set = true;
            if (orbs >= MAXORB) continue;
            Orb& k = o[orbs++];
            memcpy(k.v, q.v, sizeof k.v);
            float az = num(q, 0, q.v[1]);
            k.v[OB_AZ] = az - 360 * floorf((az + 180) / 360);
            k.v[OB_EL] = clampf(num(q, 1, q.v[2]), -90, 90);
            k.v[OB_SEED] = tmax(1.0f, k.v[OB_SEED]);
            k.a = V(q.v[13], q.v[14], q.v[15]), k.b = V(q.v[16], q.v[17], q.v[18]);
        }
    }
    if (set) {
        memcpy((void*)s.sky.orb, o, sizeof o);
        s.sky.n = orbs;
    }
    memo.in = skyInOf(s.sky);
    return out;
}
#ifdef _MSC_VER
#pragma optimize("", on)
#endif
static void addPlinth(FrameDesc& f, float block) {
    Inst n = { { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0 }, { 1, 1, 1, 1 }, { (float)(block > 0 ? MAT_VOX : MAT_MODEL), 0, block > 0 ? 1 / block : .9f, 5 } };
    f.plinth.push_back(n);
}
static void addGrid(FrameDesc& f, float base, float span) { // meters under an object: thin every one or five, stronger every ten
    float step = span < 14 ? 1.0f : 5.0f, half = ceilf(span / step + 1) * step;
    int n = (int)(half / step);
    for (int i = -n; i <= n; i++)
        for (int a = 0; a < 2; a++) {
            float t = i * step, w = i % (step < 2 ? 5 : 2) ? .35f : .8f;
            for (int k = 0; k < 8; k++) { // short pieces, so they thin out properly with distance
                float s0 = -half + half * 2 * k / 8, s1 = -half + half * 2 * (k + 1) / 8;
                vec3 p = a ? V(256 + t, base, 256 + s0) : V(256 + s0, base, 256 + t), q = a ? V(256 + t, base, 256 + s1) : V(256 + s1, base, 256 + t);
                p = p - f.view.cam;
                q = q - f.view.cam;
                float z = tmax(dot(p, f.view.f), dot(q, f.view.f));
                if (z > .2f) fxLine(f.fx, p, q, z * f.view.ty * .0016f, V(.06f, .10f, .12f), w);
            }
        }
}
