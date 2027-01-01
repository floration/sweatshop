// scapes.cpp - brings land, trees, rocks, houses and machines over from ggscapes (the landscape project next door) into assets\scapes.pak, which goes
// into the exe. Runs only when scapes.req exists, see build.bat: nobody needs ggscapes to build the game.
//   scapes look   draws pictures of lands to choose from into shots\land_*.png
//   scapes bake   writes the pak
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <compressapi.h>
#include <atomic>
#include <functional>
#include <string>
#include <thread>
#include <vector>
#include "../../ggscapes/src/worlds.h"
#include "../../ggscapes/src/earth.h"

void logf_(const char* f, ...) { va_list a; va_start(a, f), vprintf(f, a), va_end(a), printf("\n"), fflush(stdout); }
void fatal(const char* f, ...) { va_list a; va_start(a, f), vprintf(f, a), va_end(a), printf("\n"), fflush(stdout), ExitProcess(1); }
static float globeAt(double, double, bool, float) { return 0; } // no real Earth in here
const EarthMaps& earthMaps() { static EarthMaps m; return m; }
const EarthFine& earthFine() { static EarthFine m; return m; }

static void each(int n, const std::function<void(int)>& f) { // at most ten at a time
    std::atomic<int> next{ 0 };
    std::vector<std::thread> t;
    for (int i = 0; i < tmin(10, n); i++) t.emplace_back([&] { for (int k; (k = next++) < n;) f(k); });
    for (auto& q : t) q.join();
}
static void png(const std::string& path, int w, int h, const std::vector<u8>& rgb) { // not squeezed at all, but every viewer opens it
    std::vector<u8> raw, out;
    for (int y = 0; y < h; y++) raw.push_back(0), raw.insert(raw.end(), &rgb[(size_t)y * w * 3], &rgb[(size_t)y * w * 3] + w * 3);
    u32 table[256];
    for (u32 i = 0; i < 256; i++) { u32 c = i; for (int k = 0; k < 8; k++) c = c & 1 ? 0xedb88320u ^ c >> 1 : c >> 1; table[i] = c; }
    auto be = [](std::vector<u8>& o, u32 v) { for (int s = 24; s >= 0; s -= 8) o.push_back((u8)(v >> s)); };
    auto chunk = [&](const char* name, const std::vector<u8>& d) {
        be(out, (u32)d.size());
        const size_t a = out.size();
        out.insert(out.end(), name, name + 4), out.insert(out.end(), d.begin(), d.end());
        u32 c = ~0u;
        for (size_t i = a; i < out.size(); i++) c = table[(c ^ out[i]) & 255] ^ c >> 8;
        be(out, ~c);
    };
    const u8 sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 };
    out.assign(sig, sig + 8);
    std::vector<u8> d;
    be(d, w), be(d, h), d.insert(d.end(), { 8, 2, 0, 0, 0 }), chunk("IHDR", d);
    d = { 0x78, 1 };
    u32 a = 1, b = 0;
    for (u8 c : raw) a = (a + c) % 65521, b = (b + a) % 65521;
    for (size_t i = 0; i < raw.size(); i += 65535) {
        const size_t n = tmin(raw.size() - i, (size_t)65535);
        d.push_back(i + n == raw.size()), d.push_back(n & 255), d.push_back(n >> 8), d.push_back(~n & 255), d.push_back(~n >> 8 & 255);
        d.insert(d.end(), raw.begin() + i, raw.begin() + i + n);
    }
    be(d, b << 16 | a), chunk("IDAT", d), chunk("IEND", {});
    if (FILE* f = fopen(path.c_str(), "wb")) fwrite(out.data(), 1, out.size(), f), fclose(f);
}

struct Land { // N x N corners, 4 m apart
    int n = 0;
    std::vector<float> h;
    std::vector<vec3> c;
};
static const int TILES = 10, STEP = 2, N = TILES * GN / STEP + 1;
static void survey(const char* name, int ox, int oz, float tall, int coarse, Land& o) { // tall: how much of its height is kept
    const worlds::Spec* s = 0;
    for (const worlds::Spec& q : worlds::SPECS) if (!strcmp(q.name, name)) s = &q;
    if (!s) fatal("There is no land called %s", name);
    Graph g = *worlds::fromSpec(*s);
    for (Node& q : g.n) if (q.type == N_SCATTER) q.off = true;
    const int st = STEP * coarse, per = GN / st, n = TILES * per + 1;
    o.n = n, o.h.assign((size_t)n * n, 0), o.c.assign((size_t)n * n, V(0, 0, 0));
    each(TILES * TILES, [&](int k) {
        const int tx = k % TILES, tz = k / TILES;
        TileData t;
        growGraph(g, 3, true, ox + tx, oz + tz, t);
        for (int z = 0; z <= per; z++)
            for (int x = 0; x <= per; x++) {
                if ((x == per && tx < TILES - 1) || (z == per && tz < TILES - 1)) continue;
                const size_t to = (size_t)(tz * per + z) * n + tx * per + x;
                const int from = z * st * GW + x * st;
                o.h[to] = t.h[from] * tall, o.c[to] = unCol(t.gpu[from].color);
            }
    });
}
static void picture(const std::string& file, const Land& l, float cell) {
    std::vector<u8> px((size_t)l.n * l.n * 3);
    for (int z = 0; z < l.n; z++)
        for (int x = 0; x < l.n; x++) {
            const int a = tmax(0, x - 1), b = tmin(l.n - 1, x + 1), c = tmax(0, z - 1), d = tmin(l.n - 1, z + 1);
            const vec3 n = norm(V((l.h[(size_t)z * l.n + a] - l.h[(size_t)z * l.n + b]) / ((b - a) * cell), 1, (l.h[(size_t)c * l.n + x] - l.h[(size_t)d * l.n + x]) / ((d - c) * cell)));
            const float s = clampf(.25f + .95f * dot(n, norm(V(-.6f, .7f, -.4f))), 0, 1.25f);
            const vec3 q = l.c[(size_t)z * l.n + x] * s;
            u8* p = &px[((size_t)z * l.n + x) * 3];
            p[0] = (u8)(clampf(q.x, 0, 1) * 255), p[1] = (u8)(clampf(q.y, 0, 1) * 255), p[2] = (u8)(clampf(q.z, 0, 1) * 255);
        }
    png(file, l.n, l.n, px);
}
static void facts(const char* name, const Land& l, float cell) {
    float lo = 1e9f, hi = -1e9f;
    std::vector<float> sorted(l.h);
    int steep = 0, flat = 0, all = 0;
    for (int z = 0; z + 1 < l.n; z++)
        for (int x = 0; x + 1 < l.n; x++) {
            const float a = l.h[(size_t)z * l.n + x], dx = (l.h[(size_t)z * l.n + x + 1] - a) / cell, dz = (l.h[(size_t)(z + 1) * l.n + x] - a) / cell, s = sqrtf(dx * dx + dz * dz);
            lo = tmin(lo, a), hi = tmax(hi, a), all++, steep += s > .9f, flat += s < .25f;
        }
    std::sort(sorted.begin(), sorted.end());
    auto at = [&](float q) { return sorted[(size_t)(q * (sorted.size() - 1))]; };
    printf("%-26s %7.1f to %6.1f, half of it %6.1f to %6.1f, flat %2d%%, too steep %2d%%\n", name, lo, hi, at(.25f), at(.75f), flat * 100 / all, steep * 100 / all), fflush(stdout);
}

typedef int16_t i16;
#include "scapebake.h"

int main(int argc, char** argv) {
    SetPriorityClass(GetCurrentProcess(), IDLE_PRIORITY_CLASS);
    plants::addMeshes();
    grow::open();
    worlds::addAll();
    const std::string what = argc > 1 ? argv[1] : "bake";
    if (what == "look") {
        static const char* const WHICH[] = { "awalk, canyon", "awalk, desert", "divers, mesas", "bryce, mesa country", "bryce, badlands", "bryce, tepui", "bryce, karst towers", "warr, forest", "warr, highlands", "warr, hills",
            "crabfox, jungle island", "bryce, taiga lakes", "bryce, snowy peaks", "pevil, the pit", "divers, peaks", "awalk, mountain", "awalk, lava", "bryce, lava field", "bryce, heath", "bryce, weird rock spikes", "coastr, tundra", "coastr, volcano", "murk, frost", "bryce, giant tree grove" };
        for (const char* w : WHICH) {
            Land l;
            survey(w, 0, 0, 1, 4, l);
            facts(w, l, 16);
            std::string f = w;
            for (char& c : f) if (c == ' ' || c == ',') c = '_';
            picture("shots\\land_" + f + ".png", l, 16);
        }
        return 0;
    }
    if (what == "count") count();
    else bake();
    return 0;
}
