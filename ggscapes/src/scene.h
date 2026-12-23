// scene.h - a scene is everything on show: a landscape or an object, how it is laid out, and the sky. This file grows scenes on
// background threads, saves and loads them, and turns them into something the renderer can draw.
#pragma once
#include "render.h"
#include "export.h"
#include "gen_hangtown.h"
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>

static const char* const SKY_KNOB[SK_N] = { "sun direction", "sun height", "night", "warmth", "clouds", "cloud height", "wind", "cloud side", "visibility", "along the drift" };
static const int SKY_DRIFT = 9, SKY_COUNT = 10, SKY_PIC = 100;
enum { WHERE_AUTO, WHERE_BELOW, WHERE_ABOVE, WHERE_BOTH, WHERE_NONE };
static float skyLo(int i) {
    static const float A[SK_N] = { -180, -20, 0, -1, 0, 60, 0, 0, 60, 0 };
    return A[i];
}
static float skyHi(int i) {
    static const float A[SK_N] = { 180, 90, 1, 1, 1, 500, 6, 4, 700, 8 };
    return A[i];
}
struct Picture { // a set sky: an .hdr file in hdri\.
    std::string file, name;
    int w = 0, h = 0;
    std::vector<float> rgb;
    vec3 pal[10];
    float yaw = 0, pitch = 0;
    bool ready = false, bad = false;
};
static std::vector<Picture> g_pics;

static SkyR skyDefault(int id) {
    SkyR s;
    s.id = id;
    float v[SK_N] = { 25.1f, 5.2f, id < 9 ? hangtown::SKIES[id].night : 0, 0, 1, 179, 1, WHERE_AUTO, 560, 0 };
    if (id >= SKY_PIC) {
        v[SK_AZ] = 0;
        v[SK_EL] = 0;
        v[SK_CLOUD] = 0;
    }
    memcpy(s.v, v, sizeof v);
    return s;
}

struct Scene {
    int kind; // 0 landscape, 1 object
    Recipe land;
    Layout lay;
    SkyR sky;
    int obj;
    u32 objSeed;
    float objV[6];
    bool objHang, baked;
    bool hang() const { return kind ? objHang : GENS[land.gen].hang; }
};
static void setObject(Scene& s, int id) {
    s.obj = id;
    for (int i = 0; i < 6; i++) s.objV[i] = hangtown::object(id).def[i];
}
static Scene firstScene() {
    Scene s;
    memset((void*)&s, 0, sizeof s);
    s.land = recipeOf(0, 4, 4242);
    s.lay = Layout();
    s.sky = skyDefault(0);
    s.objSeed = 7;
    setObject(s, 0);
    return s;
}
static void growScene(const Scene& s, int tx, int tz, TileData& o) {
    if (s.kind)
        hangtown::makeObject(s.obj, s.objSeed, s.objV, s.objHang, o);
    else
        GENS[s.land.gen].make(s.land, s.lay.mode == LAY_ENDLESS, tx, tz, o);
}

// ---- files. A few lines of text; a set piece also carries its exact geometry, so later changes to a generator cannot move a stone.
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
    float lv[9] = { (float)l.mode, (float)l.shape, (float)l.wraps, (float)l.inside, (float)l.round, l.cx, l.cz, l.size, l.thick };
    static const char* const LN[9] = { "mode", "shape", "wraps", "inside", "round", "x", "z", "size", "thick" };
    for (int i = 0; i < 9; i++) put(std::string("layout.") + LN[i], lv[i]);
    put("sky", s.sky.id);
    if (s.sky.id >= SKY_PIC && s.sky.id - SKY_PIC < (int)g_pics.size()) o += "picture=" + g_pics[s.sky.id - SKY_PIC].file + "\n";
    for (int i = 0; i < SK_N; i++) put(std::string("sky.") + SKY_KNOB[i], s.sky.v[i]);
    o += std::string("object=") + hangtown::object(s.obj).name + "\n";
    put("object.seed", s.objSeed);
    put("object.hangs", s.objHang);
    for (int i = 0; i < 6; i++) put("object." + std::to_string(i), s.objV[i]);
    std::vector<u8> b(o.begin(), o.end());
    if (bake && !bake->h.empty()) {
        Cut c = cutOf(s.lay);
        int x0 = tmax(0, (int)((c.x - c.half) / GCELL) - 2), z0 = tmax(0, (int)((c.z - c.half) / GCELL) - 2), x1 = tmin(GN, (int)((c.x + c.half) / GCELL) + 3),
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
        int n = snprintf(h, sizeof h, "exact=%d %d %d %d %zu %zu %zu %d %.9g %d\nmeshes=", x0, z0, x1, z1, ps.size(), lamps.size(), beacons.size(), (int)bake->hang, bake->base, bake->nBuild);
        b.insert(b.end(), h, h + n);
        for (const MeshDef& m : lib().m) {
            b.insert(b.end(), m.name.begin(), m.name.end());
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
    int e[4] = {}, hang = 0, nb = 0;
    size_t np = 0, nl = 0, nc = 0;
    float base = 0;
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
        if (k == "name") name = v;
        else if (k == "kind") s.kind = f > .5f;
        else if (k == "generator") {
            known = false;
            for (int i = 0; i < NGEN; i++)
                if (v == GENS[i].id) {
                    s.land = recipeOf(i, 0, 1);
                    known = true;
                }
        } else if (k == "preset") s.land.preset = tmax(0, tmin((int)f, GENS[s.land.gen].nPresets - 1));
        else if (k == "seed") s.land.seed = (u32)strtoul(v.c_str(), 0, 10);
        else if (k == "sky") s.sky = skyDefault((int)f >= SKY_PIC ? 0 : tmax(0, tmin((int)f, SKY_COUNT - 1)));
        else if (k == "picture") {
            for (size_t i = 0; i < g_pics.size(); i++)
                if (g_pics[i].file == v) s.sky = skyDefault(SKY_PIC + (int)i);
        } else if (k == "object") {
            for (int i = 0; i < hangtown::O_COUNT; i++)
                if (v == hangtown::object(i).name) setObject(s, i);
        } else if (k == "object.seed") s.objSeed = (u32)strtoul(v.c_str(), 0, 10);
        else if (k == "object.hangs") s.objHang = f > .5f;
        else if (k.size() == 8 && !k.compare(0, 7, "object.") && k[7] >= '0' && k[7] < '6') s.objV[k[7] - '0'] = f;
        else if (k == "exact") {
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
        }
    }
    if (!known) return false;
    if (meshes.empty()) return true;
    if (e[0] < 0 || e[1] < 0 || e[2] > GN || e[3] > GN || e[2] < e[0] || e[3] < e[1] || np > 1000000 || nl > 1000000 || nc > 1000000) return false;
    size_t cells = (size_t)(e[2] - e[0] + 1) * (e[3] - e[1] + 1), need = cells * (sizeof(GroundV) + 8) + np * sizeof(Part) + (nl + nc) * 12;
    if (at + need > d.size()) return false;
    bake.hang = hang != 0;
    bake.base = base;
    bake.nBuild = nb;
    bake.h.assign(GW * GW, base);
    bake.road.assign(GW * GW, 14);
    bake.town.assign(GW * GW, 0);
    bake.wood.assign(GW * GW, 0);
    GroundV none = { base, 14, 0, packSn(0, 0) };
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
            raw(&bake.gpu[i], sizeof(GroundV));
            raw(tw, 8);
            bake.h[i] = bake.gpu[i].h;
            bake.road[i] = bake.gpu[i].road;
            bake.town[i] = tw[0];
            bake.wood[i] = tw[1];
            bake.lo = tmin(bake.lo, bake.h[i]);
            bake.hi = tmax(bake.hi, bake.h[i]);
        }
    std::vector<Part> ps(np);
    raw((void*)ps.data(), np * sizeof(Part));
    bake.lamps.resize(nl);
    raw((void*)bake.lamps.data(), nl * 12);
    bake.beacons.resize(nc);
    raw((void*)bake.beacons.data(), nc * 12);
    for (Part& p : ps) { // meshes are remembered by name: their numbers move when a new project is imported
        if (p.mesh >= meshes.size()) return false;
        for (size_t i = 0; i < lib().m.size(); i++)
            if (!meshes[p.mesh].empty() && lib().m[i].name == meshes[p.mesh]) {
                p.mesh = (u16)i;
                bake.parts.push_back(p);
                break;
            }
    }
    s.baked = true;
    return true;
}

// ---- background work
struct Job {
    int kind; // 0 a tile of what is on show, 1 a thumbnail
    int version, tx, tz, slot;
    Scene s;
    std::shared_ptr<TileData> out;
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
                    j.out = std::make_shared<TileData>();
                    growScene(j.s, j.tx, j.tz, *j.out);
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
        } else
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

struct Live { // a grown tile, ready to draw
    int tx, tz, version, slot;
    unsigned long long used;
    std::shared_ptr<TileData> d;
    std::vector<Inst> in;
    std::vector<vec3> mid; // middle of each part, for culling
};
static void ready(Live& l) {
    const TileData& d = *l.d;
    l.in.resize(d.parts.size());
    l.mid.resize(d.parts.size());
    for (size_t i = 0; i < d.parts.size(); i++) {
        const Part& p = d.parts[i];
        Xf m = partXf(p);
        Inst q = { { m.x.x, m.y.x, m.z.x, m.t.x, m.x.y, m.y.y, m.z.y, m.t.y, m.x.z, m.y.z, m.z.z, m.t.z }, { p.tint.x, p.tint.y, p.tint.z, 1 }, { (float)p.mat, 0, p.tex, p.seed } };
        l.in[i] = q;
        vec3 c = p.p;
        if (p.mat == MAT_ROCK) c += m.y * -.5f;
        if (p.mat == MAT_WATER) c += m.y * .5f;
        l.mid[i] = c;
    }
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
    f.night = s.v[SK_NIGHT];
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
        for (int i = 0; i < 10; i++) f.pal[i] = mix(hangtown::SKIES[a].c[i], hangtown::SKIES[b].c[i], t);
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
    f.haze = s.v[SK_HAZE];
    f.stars = open;
}

// Put one tile (at an offset) into the frame, leaving out what cannot be seen.
static void addTile(FrameDesc& f, const Live& l, float ox, float oz, const Cut& cut, float reach, int lines) {
    const ViewDesc& v = f.view;
    const TileData& d = *l.d;
    bool bent = f.surf.shape >= 0;
    float px = 2 * v.ty / lines;
    if (!d.h.empty()) {
        vec3 c = V(ox + TILE / 2, (d.lo + d.hi) * .5f, oz + TILE / 2);
        if (bent || inView(v, c - v.cam, TILE * .72f + (d.hi - d.lo))) {
            TileDraw t = { { ox, 0, oz, (float)l.slot }, { cut.x, cut.z, cut.half, cut.on ? (cut.round ? 2.0f : 1.0f) : 0.0f } };
            f.tiles.push_back(t);
        }
    }
    for (size_t i = 0; i < l.in.size(); i++) {
        const Part& p = d.parts[i];
        if (cut.on && !cut.has(p.ax, p.az, p.ar * .8f)) continue;
        vec3 q = l.mid[i];
        q.x += ox;
        q.z += oz;
        vec3 rel = f.surf.point(q) - v.cam;
        float d2 = dot(rel, rel), far_ = tmin(reach + p.bound, p.bound / (px * (p.bound < 3.2f ? 2.4f : 1.0f)));
        if (d2 > far_ * far_ || !inView(v, rel, p.bound * (bent ? 1.8f : 1.05f))) continue;
        Inst n = l.in[i];
        n.r[3] += ox;
        n.r[11] += oz;
        const MeshDef& k = lib().m[p.mesh];
        f.inst[k.far_ >= 0 && d2 * px * px > .13f * .13f ? k.far_ : p.mesh].push_back(n);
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
        const MeshDef& k = lib().m[p.mesh];
        for (u32 i = 0; i < k.count; i++) {
            const Vtx& v = lib().v[k.first + i];
            vec3 q = mul(m, V(v.p[0], v.p[1], v.p[2]));
            lo = V(tmin(lo.x, q.x), tmin(lo.y, q.y), tmin(lo.z, q.z));
            hi = V(tmax(hi.x, q.x), tmax(hi.y, q.y), tmax(hi.z, q.z));
        }
    }
    if (d.parts.empty()) lo = hi = V(0, 0, 0);
}
// A good first look at a scene.
static Cam camFor(const Scene& s, const TileData* d) {
    bool hang = s.hang();
    float base = hang ? hangtown::CEIL : 0;
    if (s.kind) {
        vec3 lo = V(250, base - 5, 250), hi = V(262, base + 5, 262);
        if (d) objectBox(*d, lo, hi);
        return camAt((lo + hi) * .5f, .62f, hang ? .16f : -.20f, len(hi - lo) * .95f + 3);
    }
    const Layout& l = s.lay;
    if (l.mode == LAY_SURFACE) {
        float rho = TILE * l.wraps / (2 * PI);
        bool inner = l.shape != SURF_TORUS && l.inside, tube = l.shape == SURF_TORUS && hang;
        if (tube) return camAt(V(rho * .5f, 0, rho * .9f), 1.65f, 0, rho * .5f);
        if (inner) return l.shape == SURF_CYL ? camAt(V(0, -rho * .2f, 0), .18f, -.03f, rho * 1.9f) : camAt(V(0, -rho * .3f, 0), .4f, -.12f, rho * .5f);
        return camAt(V(0, 0, 0), .6f, l.shape == SURF_TORUS ? -.62f : -.34f, rho * (l.shape == SURF_TORUS ? 4.6f : l.shape == SURF_CYL ? 6.2f : 3.6f) + 90);
    }
    if (l.mode == LAY_PIECE) return camAt(V(l.cx, base + (hang ? -12 : 8), l.cz), .62f, hang ? .42f : -.46f, l.size * 1.35f + 50);
    return hang ? camAt(V(256, base - 26, 256), .55f, .20f, 175) : camAt(V(256, 14, 256), .55f, -.30f, 230);
}
// Everything that is the same for the window, a thumbnail and a test picture.
static void setFrame(FrameDesc& f, const Scene& s, const Cam& c, float aspect, float fov, float time) {
    f.clear();
    f.walkX = c.tx * TILE;
    f.walkZ = c.tz * TILE;
    f.time = time;
    f.view = viewOf(c.p, c.yaw, c.pitch, fov, aspect);
    bool hang = s.hang(), bent = !s.kind && s.lay.mode == LAY_SURFACE, piece = !s.kind && s.lay.mode == LAY_PIECE;
    applySky(f, s.sky, hang, bent);
    if (bent || piece || s.kind) f.haze = 1e6f;
    f.side = hang ? 1.0f : -1.0f;
    f.base = hang ? hangtown::CEIL : 0;
    f.ledge = 1;
    if (!s.kind) f.surf = Surface::of(s.lay, f.base);
}
static void addPlinth(FrameDesc& f) {
    Inst n = { { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0 }, { 1, 1, 1, 1 }, { MAT_MODEL, 0, .9f, 5 } };
    f.inst[lib().m.size()].push_back(n);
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
