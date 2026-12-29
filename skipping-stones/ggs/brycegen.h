// brycegen.h - the land of Bryce, line for line: the parts of its src\gen.cpp that decide how high the ground is (plates, coasts,
// ranges, rivers, hills, plains, volcanoes, tablelands, landforms, lakes and the climate they ask about), with the default knobs of its
// genknobs.h. Taken out of the game as it stands (two names Windows keeps for itself aside), so keep it that way.
#pragma once
#include <algorithm>
#include <climits>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <memory>
#include <unordered_map>
#include <vector>

namespace brycegen {
static inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float smoothstepf(float a, float b, float x) { float t = clampf((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
static inline int fdiv(int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }
constexpr int SEA = 0;
constexpr int YFLOOR = -3064;

#define GEN_KNOBS(K)                                                                                   \
    /* continents */                                                                                   \
    K(cont_amp, 220.0f, 150.0f, 500.0f)        /* height swing of the coast noise */                  \
    K(cont_bias, 0.47f, 0.40f, 0.60f)           /* higher = more sea */                                \
    K(cont_scale, 5000.0f, 2500.0f, 10000.0f)  /* coast/inland-sea noise size */                           \
    K(cont_warp, 4000.0f, 0.0f, 8000.0f)       /* how much coasts are bent out of round */            \
    K(seaways, 1.0f, 0.0f, 2.0f)               /* straits joining the seas through low land */        \
    K(coast_jag, 1.6f, 0.0f, 2.0f)            /* raggedness of coastlines: bays, headlands, inlets */\
    K(coast_features, 1.5f, 0.0f, 2.0f)       /* offshore islets, peninsulas, capes and island chains along plate edges */\
    K(seamounts, 1.0f, 0.0f, 2.0f)            /* underwater mountains on the deep floor */\
    K(sandbars, 1.0f, 0.0f, 2.0f)             /* sandbars and barrier islands along calm coasts */\
    K(shelf, 1.0f, 0.0f, 1.0f)                /* wide shallow shelves off calm coasts */\
    K(interior_tilt, 45.0f, 0.0f, 120.0f)     /* plateaus and basins across continent interiors */\
    K(lowland_cap, 40.0f, 20.0f, 80.0f)        /* interiors flatten above this height */              \
    /* world scale */                                                                                  \
    K(world_scale, 0.5f, 0.25f, 1.0f)          /* horizontal size of everything big (1 = original, 0.5 = half): plates,\
                                                  continents, ranges, climate, rivers' spacing; heights unchanged */ \
    /* tectonic plates */                                                                              \
    K(plate_scale, 11000.0f, 6000.0f, 20000.0f) /* plate size, blocks */                              \
    K(plate_size_var, 1.4f, 0.0f, 2.0f)        /* 0 = plates all alike, higher = some huge, some tiny */\
    K(plate_great, 4.0f, 0.0f, 6.0f)          /* how far the rare great plates reach (in plate sizes) */\
    K(plate_great_share, 0.05f, 0.0f, 0.2f)  /* share of plate seeds that are great plates */\
    K(cont_cluster, 6.0f, 2.0f, 12.0f)        /* continents cluster over this many plates */\
    K(cont_cluster_amt, 0.6f, 0.0f, 1.0f)     /* 0 = plates pick continents independently, 1 = continents cluster */\
    K(crust_scale, 4.5f, 1.0f, 6.0f)          /* continental crust patches, in continent-noise sizes */\
    K(plate_warp, 5000.0f, 0.0f, 9000.0f)      /* how much plate edges wander */                      \
    K(plate_land, 0.24f, 0.2f, 0.9f)            /* share of plates that are continental */             \
    K(plate_lift, 150.0f, 30.0f, 250.0f)        /* continental plates stand this far above oceanic */  \
    K(range_width, 2000.0f, 1000.0f, 4000.0f)  /* half width of a collision range */                  \
    K(great_ranges, 0.4f, 0.0f, 2.0f)        /* how many giant ranges (continent collisions only) */\
    K(old_ranges, 1.6f, 0.0f, 2.0f)          /* worn ranges along old seams inside continents */    \
    K(coast_range, 1100.0f, 500.0f, 2000.0f)   /* coastal range distance inland over a subduction */  \
    K(trench_depth, 140.0f, 0.0f, 300.0f)      /* ocean trench off a subducting coast */              \
    K(rift_depth, 70.0f, 0.0f, 160.0f)         /* rift valley depth where plates part on land */      \
    K(rift_width, 900.0f, 300.0f, 2000.0f)                                                             \
    K(fault_depth, 45.0f, 0.0f, 120.0f)        /* fault ravines where plates slide past */            \
    K(interior_lo, 1500.0f, 500.0f, 4000.0f)   /* plains begin this far from a plate edge */          \
    K(interior_hi, 4000.0f, 2000.0f, 9000.0f)  /* ...and are full this far in */                      \
    K(mount_height, 600.0f, 300.0f, 900.0f)    /* main crest height */                                \
    K(mount_spur, 90.0f, 30.0f, 200.0f)        /* spurs and side ridges */                            \
    K(mount_summit, 300.0f, 0.0f, 500.0f)      /* extra on the rare great summits */                  \
    K(ridge_scale, 520.0f, 250.0f, 1000.0f)    /* ridge spacing inside a belt */                      \
    K(massif_mix, 0.7f, 0.0f, 1.0f)            /* broad massifs instead of knife ridges */            \
    /* erosion and weirdness */                                                                        \
    K(erosion_scale, 6000.0f, 2500.0f, 12000.0f) /* size of young / worn regions */                   \
    K(erosion_amount, 1.0f, 0.0f, 2.0f)        /* 0 = all alike, 2 = strong contrast */               \
    K(weird_scale, 6000.0f, 2500.0f, 12000.0f) /* size of strange districts */                        \
    K(hoodoo_lo, 0.79f, 0.55f, 0.90f)          /* higher = rarer hoodoo patches */                    \
    K(weird_lo, 0.70f, 0.5f, 0.85f)             /* higher = fewer strange districts */                 \
    /* volcanism */                                                                                    \
    K(archipelago, 1.0f, 0.0f, 2.0f)          /* island chains and volcanoes in the open ocean */\
    K(volcano_amount, 1.0f, 0.0f, 2.0f)        /* 0 none, 1 normal, 2 a fiery world */                \
    K(hotspot_lo, 0.68f, 0.55f, 0.85f)         /* higher = fewer volcanic hotspots */                 \
    K(volcano_cones, 1.0f, 0.0f, 1.0f)         /* 0 = no true volcanoes, only lava fields and lakes */\
    /* hills and plains */                                                                             \
    K(age_scale, 20000.0f, 8000.0f, 40000.0f)  /* size of geological age provinces */                 \
    K(hill_scale, 300.0f, 150.0f, 600.0f)                                                              \
    K(hill_thresh, 0.47f, 0.40f, 0.55f)        /* higher = fewer hills */                             \
    K(hill_amp, 480.0f, 200.0f, 800.0f)                                                                \
    K(hill_country, 1.0f, 0.0f, 2.0f)         /* rolling hill districts between the plains */          \
    K(plains_scale, 2600.0f, 1200.0f, 5000.0f) /* variety in the plate interiors */                   \
    K(plains_flatten, 0.9f, 0.5f, 1.0f)        /* how flat plains get */                              \
    K(flats, 3.0f, 0.0f, 3.0f)                /* how much open flat building ground */ \
    K(flats_scale, 4000.0f, 1500.0f, 9000.0f)  /* size of open-flat districts */ \
    /* rivers and lakes */                                                                             \
    K(river_main_scale, 3200.0f, 1500.0f, 6000.0f)                                                     \
    K(river_stream_scale, 1300.0f, 600.0f, 2500.0f)                                                    \
    K(river_min_acc, 2.0f, 2.0f, 30.0f)       /* cells of land draining through before a creek shows */ \
    K(canyons, 1.0f, 0.0f, 3.0f)              /* how often big rivers cut deep canyons (rare) */ \
    K(tablelands, 1.0f, 0.0f, 3.0f)           /* high flat-topped plateaus with cliff edges (rare) */ \
    K(river_width, 4.5f, 2.5f, 8.0f)           /* main river half width */                            \
    K(lake_chance, 0.45f, 0.0f, 0.8f)                                                                  \
    /* features */                                                                                     \
    K(terrace_lo, 0.8f, 0.55f, 0.9f)          /* higher = fewer terraced districts */                \
    K(spire_chance, 0.13f, 0.0f, 0.3f)                                                                 \
    K(crag_lo, 0.87f, 0.80f, 0.97f)            /* higher = fewer crags */                             \
    K(sinkhole_chance, 0.07f, 0.0f, 0.4f)                                                               \
    K(ravine_lo, 0.80f, 0.40f, 0.80f)          /* higher = fewer ravines */                           \
    K(fjords, 1.0f, 0.0f, 1.0f)                                                                        \
    /* climate */                                                                                      \
    K(temp_scale, 20800.0f, 8000.0f, 40000.0f)                                                          \
    K(temp_amp, 1.7f, 1.0f, 3.5f)                                                                      \
    K(moist_scale, 15200.0f, 6000.0f, 32000.0f)                                                          \
    K(moist_amp, 2.4f, 1.0f, 3.5f)                                                                     \
    K(rain_geo, 1.0f, 0.0f, 1.5f)              /* 0 = moisture is pure noise, 1 = wet coasts, dry interiors, rain shadows */\
    K(clim_size_var, 1.0f, 0.0f, 1.0f)        /* 0 = climate zones all one size, 1 = some regions fine-grained */\
    K(ocean_temper, 1.0f, 0.0f, 1.0f)         /* the sea evens temperature: mild coasts, extreme interiors */ \
    K(temp_lapse, 900.0f, 500.0f, 1500.0f)     /* blocks of climb per unit of cooling */ \
    K(year_days, 32.0f, 8.0f, 120.0f)          /* world days in a year (four seasons) */ \
    K(year_start, 0.3f, 0.0f, 1.0f)            /* where in the year a new world starts (0 midwinter, 0.25 spring, 0.5 midsummer) */ \
    K(season_amp, 1.0f, 0.0f, 2.0f)            /* how strong the seasons are (0 none) */
struct GenKnobs {
#define GK_FIELD(n, d, lo, hi) float n = d;
    GEN_KNOBS(GK_FIELD)
#undef GK_FIELD
};
struct Gen {
    uint32_t seed = 1;
    GenKnobs k;
    uint32_t ver = 0;
    uint32_t key() const { return seed ^ ver * 0x9E3779B1u; }
    struct River { float d, hw, level, cx, cz, nx, nz; float strength = 1; float fallH = 0, fallD = 0, damH = 0, damX = 0; };  // damH: a landslide dam's height on this link (fallD then runs past the dam), damX: the lake's extra depth here  // fallH: a waterfall's drop on this link (0 none), fallD: blocks along the river past its lip
    River river(float x, float z) const;
    static void lodCell(int cell);  // this thread samples for far terrain at this cell size (0: full detail); rivers drop out when coarse
    // Tectonics at a point: distance to the nearest plate edge, how the plates meet there, and what that makes.
    struct Tect {
        float edge;       // blocks to the plate edge
        float conv;       // > 0 plates closing, < 0 parting
        float level;      // -1 oceanic .. 1 continental (blended across edges)
        float uplift;     // 0..1 mountain range strength (crest along the edge or the coastal range)
        float trench, rift, fault, volcanic, interior;  // 0..1 each
        float great;      // 0..1 where the giant peaks may rise (continent-continent collisions only, rare)
        bool continental;
        float crust;      // 0 ocean floor .. 1 continental crust, on this plate here
    };
    Tect tect(float x, float z) const;
    float landBase(float x, float z) const;        // broad lowland level (below 0: ocean)
    float height0(float x, float z) const;  // (before the ponds and cirques)
    float height(float x, float z) const;          // ground height, before water fills
};

static uint32_t ghash(int x, int y, uint32_t s) {
    uint32_t h = s * 0x9E3779B1u ^ (uint32_t)x * 0x85EBCA77u ^ (uint32_t)y * 0xC2B2AE3Du;
    h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12; h *= 0x297A2D39u; h ^= h >> 15;
    return h;
}
static float rnd(int x, int y, uint32_t s) { return (ghash(x, y, s) & 0xFFFFFF) / 16777216.0f; }
static float vnoise(float x, float y, uint32_t s) {
    int ix = (int)std::floor(x), iy = (int)std::floor(y);
    float fx = x - ix, fy = y - iy;
    fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
    float a = rnd(ix, iy, s), b = rnd(ix + 1, iy, s), c = rnd(ix, iy + 1, s), d = rnd(ix + 1, iy + 1, s);
    return lerpf(lerpf(a, b, fx), lerpf(c, d, fx), fy);
}
static float fbm(float x, float y, uint32_t s, int oct = 4) {
    float t = 0, a = 0.5f, n = 0;
    for (int i = 0; i < oct; i++) { t += vnoise(x, y, s + i * 101) * a; n += a; a *= 0.5f; x *= 2.03f; y *= 2.03f; }
    return t / n;  // 0..1
}
static uint32_t ghash3(int x, int y, int z, uint32_t s) { return ghash(x, (int)((uint32_t)y * 0x632BE5ABu ^ (uint32_t)z * 0x1B873593u), s); }  // (unsigned: no overflow UB)
static float rnd3(int x, int y, int z, uint32_t s) { return (ghash3(x, y, z, s) & 0xFFFFFF) / 16777216.0f; }
static float vnoise3(float x, float y, float z, uint32_t s);
static float vnoise3(float x, float y, float z, uint32_t s) {
    int ix = (int)std::floor(x), iy = (int)std::floor(y), iz = (int)std::floor(z);
    float fx = x - ix, fy = y - iy, fz = z - iz;
    fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy); fz = fz * fz * (3 - 2 * fz);
    float c[2][2][2];
    for (int k = 0; k < 2; k++)
        for (int j = 0; j < 2; j++)
            for (int i = 0; i < 2; i++) c[k][j][i] = rnd3(ix + i, iy + j, iz + k, s);
    float a = lerpf(lerpf(c[0][0][0], c[0][0][1], fx), lerpf(c[0][1][0], c[0][1][1], fx), fy);
    float b = lerpf(lerpf(c[1][0][0], c[1][0][1], fx), lerpf(c[1][1][0], c[1][1][1], fx), fy);
    return lerpf(a, b, fz);
}
// ---------------- tectonic plates ----------------
// The world is cut into large drifting plates (a warped Voronoi pattern, one plate per cell of plate_scale),
// each continental or oceanic and moving its own way. What happens along an edge depends on how the two plates
// move against each other there:
//   collide, both continental: the great ranges, along the seam on both sides;
//   collide, ocean under continent: a deep trench offshore and a coastal range a little inland;
//   collide, both oceanic: an island arc;
//   pull apart: a rift valley on land (long lakes), a ridge on the sea floor;
//   slide past: a fault line, a straight ravine.
// Far from any edge is the calm interior, where most land lies: plains and gentle hills.
// The continent noise (raw block coordinates): broad swells, warped out of round, with ragged finer octaves.
// Where it stands above a plate's threshold the plate carries continental crust (land and shelf).
static float contNoise(const Gen& g, float x, float z, int oct = 5, float big = 1) {
    const GenKnobs& k = g.k;
    float ws = k.cont_scale * k.world_scale * 0.625f;
    float wx = x + (fbm(x / ws, z / ws, g.seed + 52, 2) - 0.5f) * k.cont_warp * k.world_scale;
    float wz = z + (fbm(x / ws + 6.1f, z / ws, g.seed + 53, 2) - 0.5f) * k.cont_warp * k.world_scale;
    float cs = k.cont_scale * k.world_scale * big;
    return fbm(wx / cs, wz / cs, g.seed + 51 + (big != 1 ? 7 : 0), oct);
}
Gen::Tect Gen::tect(float x, float z) const {
    struct Slot { float x = 1e30f, z = 1e30f; uint32_t key = 0; Tect t; };
    static thread_local Slot cache[64];
    uint32_t hx, hz;
    std::memcpy(&hx, &x, 4); std::memcpy(&hz, &z, 4);
    Slot& slot = cache[((hx * 0x9E3779B1u) ^ (hz * 0x85EBCA77u)) >> 26];
    if (slot.x == x && slot.z == z && slot.key == key()) return slot.t;
    const float ox = x, oz = z;
    x /= k.world_scale; z /= k.world_scale;  // (the whole plate pattern shrinks with the world scale)
    Tect t{};
    float P = k.plate_scale;
    // wander the edges: a broad bend and a finer wobble
    float ws = P * 0.6f;
    float wx = x + (fbm(x / ws, z / ws, seed + 501, 2) - 0.5f) * k.plate_warp + (fbm(x / 900.0f, z / 900.0f, seed + 503, 2) - 0.5f) * 500;
    float wz = z + (fbm(x / ws + 4.7f, z / ws, seed + 502, 2) - 0.5f) * k.plate_warp + (fbm(x / 900.0f + 2.9f, z / 900.0f, seed + 504, 2) - 0.5f) * 500;
    int ci = (int)std::floor(wx / P), cj = (int)std::floor(wz / P);
    float d1 = 1e30f, d2 = 1e30f, d3 = 1e30f, p1x = 0, p1z = 0, p2x = 0, p2z = 0;
    int c1i = 0, c1j = 0, c2i = 0, c2j = 0, c3i = 0, c3j = 0;
    // plates come in random sizes: each seed point has a weight, and a heavier plate reaches further before
    // meeting its neighbours (a weighted Voronoi; distance less the weight), so a few are huge and some small
    // (a few great plates reach several cells: search far enough to find them)
    const int SR = 2 + (int)std::ceil(k.plate_great * 1.0f);
    for (int j = cj - SR; j <= cj + SR; j++)
        for (int i = ci - SR; i <= ci + SR; i++) {
            bool great = rnd(i, j, seed + 517) < k.plate_great_share;
            if (!great && (std::abs(i - ci) > 2 || std::abs(j - cj) > 2)) continue;  // (only great plates reach that far)
            float px = (i + 0.1f + 0.8f * rnd(i, j, seed + 511)) * P, pz = (j + 0.1f + 0.8f * rnd(i, j, seed + 512)) * P;
            float wgt = rnd(i, j, seed + 516);
            wgt = wgt * wgt * k.plate_size_var * P;
            if (great) wgt = std::max(wgt, (0.4f + 0.6f * rnd(i, j, seed + 518)) * k.plate_great * P);
            float dd = std::sqrt((wx - px) * (wx - px) + (wz - pz) * (wz - pz)) - wgt;
            if (dd < d1) { d3 = d2; c3i = c2i; c3j = c2j; d2 = d1; p2x = p1x; p2z = p1z; c2i = c1i; c2j = c1j; d1 = dd; p1x = px; p1z = pz; c1i = i; c1j = j; }
            else if (dd < d2) { d3 = d2; c3i = c2i; c3j = c2j; d2 = dd; p2x = px; p2z = pz; c2i = i; c2j = j; }
            else if (dd < d3) { d3 = dd; c3i = i; c3j = j; }
        }
    float ex = p2x - p1x, ez = p2z - p1z, el = std::sqrt(ex * ex + ez * ez);
    t.edge = (d2 - d1) * 0.5f;  // distance to the edge with the nearest neighbour plate (about)
    ex /= el; ez /= el;
    // crust: a plate that carries continents has them where the continent noise stands above its threshold;
    // the rest of it is ocean floor (so many coasts lie inside a plate: calm, with a wide shelf)
    // (the crust's edge is bent hard at several scales, so continents get ragged outlines: gulfs, peninsulas, capes)
    const float L = k.world_scale;
    float qx = ox + ((fbm(ox / (7000 * L), oz / (7000 * L), seed + 741, 3) - 0.5f) * 6000 +
                     (fbm(ox / (1800 * L), oz / (1800 * L), seed + 743, 2) - 0.5f) * 1400) * L * k.coast_jag;
    float qz = oz + ((fbm(ox / (7000 * L) + 4.4f, oz / (7000 * L), seed + 742, 3) - 0.5f) * 6000 +
                     (fbm(ox / (1800 * L) + 2.2f, oz / (1800 * L), seed + 744, 2) - 0.5f) * 1400) * L * k.coast_jag;
    const float cn = contNoise(*this, qx, qz, 4, k.crust_scale);  // (broad: crust comes in big pieces)
    auto crust = [&](int i, int j) {
        // continents cluster: neighbouring plates tend to share (a broad noise over the plate grid), so land comes
        // as big continents and island chains in one world ocean rather than land rings around lakes of sea
        float cl = fbm((i + 0.5f) / k.cont_cluster, (j + 0.5f) / k.cont_cluster, seed + 520, 2);
        if (rnd(i, j, seed + 513) >= k.plate_land + (cl - 0.5f) * 3.0f * k.cont_cluster_amt) return 0.0f;  // an all-ocean plate
        float thr = k.cont_bias - 0.115f + (rnd(i, j, seed + 519) - 0.5f) * 0.14f;
        return smoothstepf(thr - 0.035f, thr + 0.015f, cn);
    };
    float crA = crust(c1i, c1j), crB = crust(c2i, c2j);
    t.crust = crA;
    auto plate = [&](int i, int j, bool& cont, float& vx, float& vz) {
        cont = (i == c1i && j == c1j ? crA : crB) > 0.5f;
        float a = rnd(i, j, seed + 514) * 6.2831853f, sp = 0.4f + 0.6f * rnd(i, j, seed + 515);
        vx = std::cos(a) * sp; vz = std::sin(a) * sp;
    };
    bool cA, cB;
    float vax, vaz, vbx, vbz;
    plate(c1i, c1j, cA, vax, vaz);
    plate(c2i, c2j, cB, vbx, vbz);
    t.continental = cA;
    float rvx = vax - vbx, rvz = vaz - vbz;
    float conv = rvx * ex + rvz * ez;          // > 0 closing, < 0 parting
    float shear = std::fabs(rvx * ez - rvz * ex);
    t.conv = conv;
    // continental level: this plate's, blending into the neighbour's across the edge
    float sa = crA * 2 - 1, sb = crB * 2 - 1;
    // (blended over the three nearest plates by how near each is, so it stays smooth where three plates meet)
    {
        float w2 = smoothstepf(5000, 0, d2 - d1), w3 = smoothstepf(5000, 0, d3 - d1);
        float sc = crust(c3i, c3j) * 2 - 1;
        t.level = (sa + sb * w2 + sc * w3) / (1 + w2 + w3);
    }
    float d = t.edge;
    // along the edge some stretches are more active than others
    float along = 0.8f + 0.6f * vnoise(x / 3000.0f, z / 3000.0f, seed + 521);
    // near a meeting of three plates the edge changes character: fade the effects out there instead of
    // switching on a straight line
    along *= smoothstepf(0, 1800, (d3 - d2) * 0.5f);
    float push = smoothstepf(0.0f, 0.4f, conv) * along;
    float pull = smoothstepf(0.15f, 0.9f, -conv) * along;
    float slide = smoothstepf(0.5f, 1.2f, shear) * (1 - smoothstepf(0.2f, 0.6f, std::fabs(conv)));
    if (push > 0) {
        // what meets what, blended by how continental each side is here (a hard switch at crust 0.5 flipped a
        // coastal range into a trench in one block: a wall)
        float wA = smoothstepf(0.25f, 0.75f, crA), wB = smoothstepf(0.25f, 0.75f, crB);
        float cc = wA * wB, co = wA * (1 - wB), oc = (1 - wA) * wB, oo = (1 - wA) * (1 - wB);
        // continents collide: the great ranges, on both sides of the seam
        float coll = 1 - smoothstepf(0, k.range_width, d);
        // the giant peaks: only along the heart of a collision between continents, on continental crust, and
        // only inside rare 'mountainness' districts (so a few great ranges in the world, not every seam)
        float mtn = fbm(x / 26000.0f, z / 26000.0f, seed + 571, 2);
        float lo = 0.66f - 0.06f * k.great_ranges;
        t.great = push * cc * (1 - smoothstepf(0, k.range_width * 0.75f, d)) * std::min(crA, crB) * smoothstepf(lo, lo + 0.08f, mtn) *
                  (k.great_ranges > 0 ? 1.0f : 0.0f);
        // a continent over a subducting ocean: the coastal range inland; the ocean side: the trench offshore
        float q = (d - k.coast_range) / (k.coast_range * 0.75f);
        float coastal = std::exp(-q * q);
        float trench = smoothstepf(0, 1100, d) * (1 - smoothstepf(1300, 3200, d));
        // two ocean plates: an island arc on the side that rides over (the lower cell id), a trench on the other
        bool over = c1i * 7919 + c1j < c2i * 7919 + c2j;
        float qa = (d - 700) / 450;
        float arc = over ? 0.55f * std::exp(-qa * qa) : 0.0f;
        float arcTrench = over ? 0.0f : smoothstepf(0, 900, d) * (1 - smoothstepf(1100, 2600, d));
        t.uplift = push * (cc * coll + co * coastal + oo * arc);
        t.volcanic = push * (co * coastal + oo * arc);
        t.trench = push * (oc * trench + oo * arcTrench);
    }
    // old ranges: worn-down chains along ancient seams inside the continents, far from any active edge
    // (so a continent with no plate edge still has a spine of hills and mountains)
    if (k.old_ranges > 0 && crA > 0) {
        // (one octave, broad warp: long sweeping chains, not worms)
        float S = 22000.0f;
        float ox2 = x + (fbm(x / 15000.0f, z / 15000.0f, seed + 561, 2) - 0.5f) * 8000;
        float oz2 = z + (fbm(x / 15000.0f + 3.1f, z / 15000.0f, seed + 562, 2) - 0.5f) * 8000;
        float line = 1 - std::fabs(2 * vnoise(ox2 / S, oz2 / S, seed + 563) - 1);
        float dist = smoothstepf(0.35f, 0.6f, fbm(x / 30000.0f, z / 30000.0f, seed + 564, 2));  // (some districts)
        float w = 0.9f - 0.04f * k.old_ranges;
        // a soft cross-profile: wide foothill shoulders rising to a crest line, not a plateau with a hard rim
        float prof = 0.3f * smoothstepf(w - 0.12f, w + 0.02f, line) + 0.7f * smoothstepf(w, 1.0f, line);
        // broken into separate massifs with low gaps between, and of uneven height
        float seg = 0.25f + 0.75f * smoothstepf(0.3f, 0.65f, vnoise(x / 7000.0f, z / 7000.0f, seed + 566));
        float old = prof * seg * dist * crA * (0.5f + 0.4f * vnoise(x / 4000.0f, z / 4000.0f, seed + 565));
        t.uplift = std::max(t.uplift, old * std::min(1.0f, k.old_ranges));
    }
    if (pull > 0) t.rift = pull * (1 - smoothstepf(0, k.rift_width, d));
    if (slide > 0) t.fault = slide * along * (1 - smoothstepf(0, 140, d));  // (a broad trough with sloping sides, not a sheer slot)
    t.interior = smoothstepf(k.interior_lo, k.interior_hi, d);
    t.edge *= k.world_scale;  // (reported in blocks)
    slot.x = ox; slot.z = oz; slot.key = key(); slot.t = t;
    return t;
}

// Archipelago districts: patches of open ocean (on ocean floor, away from the continents) where hotspots raise
// island chains, atolls and volcanoes out of the sea. 0 none .. 1 the heart of a district.
static float archAt(const Gen& g, float x, float z, const Gen::Tect& t) {
    if (g.k.archipelago <= 0) return 0;
    float deep = smoothstepf(-0.2f, -0.8f, t.level);  // (open ocean only)
    if (deep <= 0) return 0;
    float L = g.k.world_scale;
    float wx = x + (fbm(x / (9000.0f * L), z / (9000.0f * L), g.seed + 701, 2) - 0.5f) * 9000.0f * L;
    float d = fbm(wx / (22000.0f * L), z / (14000.0f * L), g.seed + 702, 3);  // (stretched: chains, not round blobs)
    return smoothstepf(0.7f - 0.05f * g.k.archipelago, 0.78f - 0.05f * g.k.archipelago, d) * deep;
}
float Gen::landBase(float x, float z) const {
    // Continentalness: broad swells a few kilometres across; where they sink below 0 the sea comes in.
    // Tuned for a bit over half land (lowered from 65-70%: more sea, lower lowlands).
    // Continents tens of kilometres across, with ragged coasts (the finer octaves) and warped so they
    // aren't round; the sea between them is broad ocean, with inland seas and offshore islands here and there.
    Tect t = tect(x, z);
    float cnz = contNoise(*this, x, z);
    if (t.level < -0.3f) cnz = lerpf(cnz, contNoise(*this, x, z, 2), smoothstepf(-0.3f, -0.8f, t.level));  // (the deep floor is broad and calm)
    float b = -32 + (cnz - k.cont_bias) * k.cont_amp;
    b += t.level * k.plate_lift - t.trench * k.trench_depth;  // continents ride high, oceans sit low, trenches deeper
    if (float ar = archAt(*this, x, z, t); ar > 0) {
        // islands: seamount blobs a few hundred blocks to a few km across, the biggest breaking the surface
        float L = k.world_scale;
        float bl = fbm(x / (1500.0f * L), z / (1500.0f * L), seed + 703, 4);
        float isl = smoothstepf(0.6f, 0.8f, bl);
        b = lerpf(b, std::max(b, -130.0f + isl * 210.0f), ar);  // (between the islands the sea stays deep)
    }
    const float L = k.world_scale;
    // the continental margin: coast features and shelves belong here, not out on an ocean plate's deep floor
    // (a swell in the floor there was read as a coast and turned into a maze of shoals)
    const float margin = smoothstepf(-0.9f, -0.55f, t.level);
    // ragged coasts: near sea level the shore is pushed in and out at a few scales (bays, headlands, peninsulas,
    // inlets and offshore islets), so coastlines are not smooth curves
    if (k.coast_jag > 0) {
        float nearShore = b > 0 ? smoothstepf(260, 20, b) : smoothstepf(-150, -40, b);  // (not out on the deep floor: it broke into shoals)
        if (nearShore > 0) {
            float jx = x + (fbm(x / (2500 * L), z / (2500 * L), seed + 711, 2) - 0.5f) * 1500 * L;
            float jz = z + (fbm(x / (2500 * L) + 3.3f, z / (2500 * L), seed + 714, 2) - 0.5f) * 1500 * L;
            float rg = 1 - std::fabs(fbm(jx / (900 * L), jz / (900 * L), seed + 716, 3) - 0.5f) * 2;  // (ridged: sharp capes and coves)
            // how ragged varies by stretch of coast: some smooth sandy bights, some shattered rocky shores
            float wild = 0.4f + 1.2f * fbm(x / (12000 * L), z / (12000 * L), seed + 717, 2);
            float j = ((fbm(jx / (4000 * L), jz / (4000 * L), seed + 718, 2) - 0.5f) * 420 +
                       (fbm(jx / (1800 * L), jz / (1800 * L), seed + 712, 3) - 0.5f) * 220 +
                       (rg - 0.6f) * 140 + (fbm(x / (300 * L), z / (300 * L), seed + 713, 2) - 0.5f) * 80) * wild;
            b += j * nearShore * k.coast_jag;
        }
    }
    // features off the coast, on the shelf and shallow sea:
    //  - islands and islets scattered offshore
    //  - peninsulas: long fingers of land running out to sea along noise lines, in random directions
    //  - along a plate edge near the coast: capes and island chains that follow the edge
    if (b > -260 && b < 40 && k.coast_features > 0) {
        float cf = k.coast_features;
        float off = smoothstepf(-190, -110, b) * smoothstepf(40, 0, b) * margin;  // (the sea near land)
        if (off > 0) {
            float isl = smoothstepf(0.64f, 0.76f, fbm(x / (700 * L), z / (700 * L), seed + 721, 3));
            isl *= smoothstepf(0.35f, 0.6f, fbm(x / (5000 * L), z / (5000 * L), seed + 722, 2));  // (in clusters)
            float px = x + (fbm(x / (3000 * L), z / (3000 * L), seed + 723, 2) - 0.5f) * 2500 * L;
            float pz = z + (fbm(x / (3000 * L) + 5.1f, z / (3000 * L), seed + 724, 2) - 0.5f) * 2500 * L;
            float line = 1 - std::fabs(fbm(px / (7000 * L), pz / (7000 * L), seed + 725, 2) - 0.5f) * 2;
            float wid = 0.955f + 0.02f * vnoise(x / (1500 * L), z / (1500 * L), seed + 726);
            float pen = smoothstepf(wid, wid + 0.02f, line) * smoothstepf(0.45f, 0.65f, fbm(x / (9000 * L), z / (9000 * L), seed + 727, 2));
            float arc = smoothstepf(700 * L, 150 * L, t.edge) * smoothstepf(0.5f, 0.62f, fbm(x / (900 * L), z / (900 * L), seed + 728, 2)) *
                        smoothstepf(0.4f, 0.6f, fbm(x / (8000 * L), z / (8000 * L), seed + 729, 2));
            float up = std::max({isl, pen, arc}) * off * cf;
            if (up > 0) b = std::max(b, lerpf(b, 12.0f + 25.0f * vnoise(x / (200 * L), z / (200 * L), seed + 730), std::min(1.0f, up)));
        }
    }
    // shelves: a calm coast (a continent's edge inside its plate) has a wide shallow shelf before the deep sea;
    // an active one (with a trench offshore) drops steeply
    if (b < 0 && k.shelf > 0) {
        float calm = (1 - smoothstepf(0.0f, 0.3f, t.trench)) * k.shelf * margin;
        float sh = b > -110 ? b * 0.27f : std::max(b, -29.7f + (b + 110) * 2.2f);
        b = lerpf(b, sh, calm);
        if (b > -1 && b < 0) b = -1;
    }
    if (b < -60 && k.seamounts > 0) {
        // seamounts: lone underwater mountains on the deep floor, a few nearly reaching the surface
        // grouped into provinces and chains (a hotspot track), with wide open abyss between them
        float C = 3200 * L;
        int ci = (int)std::floor(x / C), cj = (int)std::floor(z / C);
        for (int dj = -1; dj <= 1; dj++)
            for (int di = -1; di <= 1; di++) {
                int i = ci + di, j = cj + dj;
                float px = (i + 0.5f) * C, pz = (j + 0.5f) * C;
                float wx = px + (fbm(px / (30000 * L), pz / (30000 * L), seed + 756, 2) - 0.5f) * 30000 * L;
                float chain = 1 - std::fabs(fbm(wx / (60000 * L), pz / (60000 * L), seed + 757, 2) - 0.5f) * 2;
                float prov = std::max(smoothstepf(0.93f, 0.975f, chain), smoothstepf(0.6f, 0.72f, vnoise(px / (25000 * L), pz / (25000 * L), seed + 758)));
                if (rnd(i, j, seed + 751) > 0.75f * k.seamounts * prov) continue;
                float sx = (i + rnd(i, j, seed + 752)) * C, sz = (j + rnd(i, j, seed + 753)) * C;
                float r = (450 + 850 * rnd(i, j, seed + 754)) * L * 2, hgt = 70 + 170 * rnd(i, j, seed + 755);
                float d = std::sqrt((x - sx) * (x - sx) + (z - sz) * (z - sz)) / r;
                // (a third are guyots: their tops planed flat by the waves long ago, then sunk)
                float cap = rnd(i, j, seed + 759) < 0.35f ? -35.0f - 30 * rnd(i, j, seed + 760) : -8.0f;
                if (d < 1) b = std::max(b, std::min(cap, b + hgt * (1 - d * d) * (1 - d * d)));
            }
    }
    if (b < -40 && t.rift > 0) b += t.rift * 70;  // (where ocean plates part: a mid-ocean ridge stands up from the floor)
    if (b > -22 && b < -2 && k.sandbars > 0) {
        // sandbars and barrier islands: long thin shoals running along calm coasts, some just breaking the surface
        float calm = 1 - smoothstepf(0.0f, 0.3f, t.trench);
        float sx = x + (fbm(x / (1200 * L), z / (1200 * L), seed + 761, 2) - 0.5f) * 900 * L;
        float line = 1 - std::fabs(fbm(sx / (2200 * L), z / (2200 * L), seed + 762, 2) - 0.5f) * 2;
        float bar = smoothstepf(0.965f, 0.99f, line) * smoothstepf(0.45f, 0.6f, fbm(x / (6000 * L), z / (6000 * L), seed + 763, 2));
        b = lerpf(b, 1.5f + 2.5f * vnoise(x / (90 * L), z / (90 * L), seed + 764), bar * calm * k.sandbars);
    }
    // seaways: narrow winding straits through low land, so the seas join up (straits, sounds, inland channels)
    if (k.seaways > 0 && b < 70 && b > -45) {
        float ss = 5000.0f * k.world_scale;
        float sx = x + (fbm(x / (ss * 0.5f), z / (ss * 0.5f), seed + 56, 2) - 0.5f) * ss * 0.4f;
        float f = std::fabs(fbm(sx / ss, z / ss, seed + 55, 3) - 0.5f);
        float w = 0.025f + 0.025f * vnoise(x / (ss * 0.6f), z / (ss * 0.6f), seed + 57);
        b -= smoothstepf(w, w * 0.3f, f) * smoothstepf(70, 15, b) * smoothstepf(-45, -15, b) * 80 * k.seaways;  // (only low coastal land: it joins seas, not inland ponds)
    }
    // broad tilt of the interiors: raised plateaus in some, low basins in others (well inland only)
    b += (fbm(x / (14000 * L), z / (14000 * L), seed + 715, 2) - 0.5f) * 2 * k.interior_tilt * smoothstepf(10, 70, b);
    if (b > k.lowland_cap) b = k.lowland_cap + (b - k.lowland_cap) * 0.25f;  // interiors are broad plains; relief comes from hills and ranges
    return b;
}
static float upliftAt(const Gen& g, float x, float z) { return g.tect(x, z).uplift; }

// Rivers: a drainage network. The land is sampled on a grid of jittered points (one per 160-block cell); each
// point drains to its lowest neighbour, and a river runs along those links wherever enough land drains through
// (the number of cells upstream). So creeks rise in the hills, join into streams and rivers that widen
// downstream, and run on to the sea; rivers never cross. The water level steps down toward the mouth.
static float coneAt(const Gen& g, float x, float z, bool* crater = nullptr);
static float ageAt(const Gen& g, float x, float z);
namespace {
constexpr float RC = 160.0f;  // drainage cell size, blocks
struct DrainCell {
    int i = INT32_MIN, j = 0; uint32_t key = 0;
    float px, pz, elev, lb;
    int8_t di, dj;      // downstream neighbour (0,0: none: a sink, or the sea)
    bool sea;
    bool linked = false;  // (di, dj worked out)
    bool jump = false;    // (drains over a hollow's rim to a cell further off)
    float age;          // geological age here (old ground: deeper, bendier rivers, more creeks)
    float acc = -1;     // cells draining through here (counting itself)
    float level = -1e9f;  // water level here
};
struct DrainCache {
    // (a map, not a small hash table: working out how much drains through a cell walks far upstream, and a
    // table that evicted cells on the way made it redo the same work over and over)
    std::unordered_map<uint64_t, DrainCell> m;
    uint32_t key = 0;
};
}
static DrainCache& drainCache() { static thread_local DrainCache cache; return cache; }
// Clears the cache for a new world, or when it has grown large. Only at the start of a query: the drainage
// functions hold references to cells while they look up others, and clearing in the middle of a walk left them
// pointing at freed memory (a crash while the far terrain was built, whose coarse cells walk far).
static void drainTrim(const Gen& g) {
    DrainCache& cache = drainCache();
    if (cache.key != g.key() || cache.m.size() > 400000) { cache.m.clear(); cache.key = g.key(); }
}
static DrainCell& drainCell(const Gen& g, int i, int j) {
    DrainCache& cache = drainCache();
    if (cache.key != g.key()) { cache.m.clear(); cache.key = g.key(); }  // (a new world: nothing from the old one is held)
    uint64_t id = ((uint64_t)(uint32_t)i << 32) | (uint32_t)j;
    auto [it, fresh] = cache.m.try_emplace(id);
    DrainCell& c = it->second;
    if (!fresh) return c;
    c = DrainCell{};
    c.i = i; c.j = j; c.key = g.key();
    c.px = (i + 0.2f + 0.6f * rnd(i, j, g.seed + 341)) * RC;
    c.pz = (j + 0.2f + 0.6f * rnd(i, j, g.seed + 342)) * RC;
    c.lb = g.landBase(c.px, c.pz);
    c.sea = c.lb < SEA;
    // what the water feels: the base land, the ranges standing on it, and a broad gentle tilt so flats still drain
    c.elev = c.lb + g.tect(c.px, c.pz).uplift * g.k.mount_height * 0.6f + coneAt(g, c.px, c.pz) +
             (fbm(c.px / 3000.0f, c.pz / 3000.0f, g.seed + 343, 2) - 0.5f) * 40;
    c.age = ageAt(g, c.px, c.pz);
    c.di = c.dj = 0;
    return c;
}
// The downstream neighbour (cells link to the lowest of their 8 neighbours, if lower).
static DrainCell& drainDown(const Gen& g, int i, int j) {
    DrainCell& c = drainCell(g, i, j);
    if (c.linked || c.sea) return c;  // (links already worked out; the sea doesn't drain)
    float best = c.elev;
    int bi = 0, bj = 0;
    for (int dj = -1; dj <= 1; dj++)
        for (int di = -1; di <= 1; di++) {
            if (!di && !dj) continue;
            float e = drainCell(g, i + di, j + dj).elev;
            if (di && dj) e += (c.elev - e) * 0.29f;  // (diagonals are further: compare by slope)
            if (e < best) { best = e; bi = di; bj = dj; }
        }
    if (!bi && !bj) {
        // a hollow: the water fills it until it spills over the lowest point of its rim. Flood outward from
        // here in order of height until reaching a cell that drains away outside the flooded ground; the river
        // runs on from here to that pour point (across the lake that fills the hollow).
        constexpr int R = 9, W = 2 * R + 1;
        bool seen[W * W] = {};
        struct Q { float e; int8_t a, b; };
        Q heap[W * W];
        int hn = 0;
        auto push = [&](float e, int a, int b) {
            if (a < -R || a > R || b < -R || b > R || seen[(b + R) * W + a + R]) return;
            seen[(b + R) * W + a + R] = true;
            int k = hn++;
            heap[k] = {e, (int8_t)a, (int8_t)b};
            while (k > 0 && heap[(k - 1) / 2].e > heap[k].e) { std::swap(heap[k], heap[(k - 1) / 2]); k = (k - 1) / 2; }
        };
        auto pop = [&]() {
            Q top = heap[0];
            heap[0] = heap[--hn];
            for (int k = 0;;) {
                int l = 2 * k + 1, r = l + 1, m = k;
                if (l < hn && heap[l].e < heap[m].e) m = l;
                if (r < hn && heap[r].e < heap[m].e) m = r;
                if (m == k) break;
                std::swap(heap[k], heap[m]); k = m;
            }
            return top;
        };
        push(c.elev, 0, 0);
        while (hn > 0) {
            Q q = pop();
            float qe = drainCell(g, i + q.a, j + q.b).elev;
            if (q.a || q.b) {
                if (drainCell(g, i + q.a, j + q.b).sea) { bi = q.a; bj = q.b; break; }
                // its own way down, strictly lower: out of the flooded ground?
                float nb = qe; int ei0 = 0, ej0 = 0;
                for (int ej = -1; ej <= 1; ej++)
                    for (int ei = -1; ei <= 1; ei++) {
                        if (!ei && !ej) continue;
                        float e = drainCell(g, i + q.a + ei, j + q.b + ej).elev;
                        if (ei && ej) e += (qe - e) * 0.29f;
                        if (e < nb) { nb = e; ei0 = ei; ej0 = ej; }
                    }
                int ta = q.a + ei0, tb = q.b + ej0;
                bool inside = ta >= -R && ta <= R && tb >= -R && tb <= R && seen[(tb + R) * W + ta + R];
                if ((ei0 || ej0) && !inside) {
                    // follow it down (strictly) to where it ends: the sea, or a hollow lower than this one. (A
                    // hollow no lower could spill back here: a loop.)
                    int a = i + ta, b = j + tb;
                    bool ok = false;
                    for (int st = 0; st < 400; st++) {
                        DrainCell& u = drainCell(g, a, b);
                        if (u.sea) { ok = true; break; }
                        float ue = u.elev, ub = ue; int ua = 0, uc = 0;
                        for (int ej = -1; ej <= 1; ej++)
                            for (int ei = -1; ei <= 1; ei++) {
                                if (!ei && !ej) continue;
                                float e = drainCell(g, a + ei, b + ej).elev;
                                if (ei && ej) e += (ue - e) * 0.29f;
                                if (e < ub) { ub = e; ua = ei; uc = ej; }
                            }
                        if (!ua && !uc) { ok = ue < c.elev - 0.01f || (ue < c.elev + 0.01f && (a < i || (a == i && b < j))); break; }
                        a += ua; b += uc;
                    }
                    if (ok) { bi = q.a; bj = q.b; break; }
                }
            }
            for (int ej = -1; ej <= 1; ej++)
                for (int ei = -1; ei <= 1; ei++)
                    if (ei || ej) push(std::max(qe, drainCell(g, i + q.a + ei, j + q.b + ej).elev), q.a + ei, q.b + ej);
        }
    }
    DrainCell& again = drainCell(g, i, j);  // (the cache slot may have been reused)
    again.di = (int8_t)bi; again.dj = (int8_t)bj; again.linked = true;
    again.jump = std::abs(bi) > 1 || std::abs(bj) > 1;
    return again;
}
static float drainAcc(const Gen& g, int i, int j, int depth = 0) {
    {
        DrainCell& c = drainCell(g, i, j);
        if (c.acc >= 0) return c.acc;
    }
    DrainCell& c0 = drainDown(g, i, j);
    float acc = 1;
    if (depth < 90 && !c0.sea)
        for (int dj = -1; dj <= 1; dj++)
            for (int di = -1; di <= 1; di++) {
                if (!di && !dj) continue;
                DrainCell& n = drainDown(g, i + di, j + dj);
                if (!n.sea && n.i + n.di == i && n.j + n.dj == j) acc += drainAcc(g, i + di, j + dj, depth + 1);
            }
    // hollows further off that spill to here
    if (depth < 90 && !c0.sea)
        for (int dj = -9; dj <= 9; dj++)
            for (int di = -9; di <= 9; di++) {
                if (std::abs(di) <= 1 && std::abs(dj) <= 1) continue;
                DrainCell& n = drainDown(g, i + di, j + dj);
                if (n.jump && n.i + n.di == i && n.j + n.dj == j) acc += drainAcc(g, i + di, j + dj, depth + 1);
            }
    DrainCell& c = drainCell(g, i, j);
    c.acc = acc;
    return acc;
}
// Water level at a cell: a few blocks under its land, but never below the level downstream (so it only falls
// toward the mouth; where the land dips on the way the river ponds a little).
static float drainLevel(const Gen& g, int i, int j) {
    int ci[260], cj[260], n = 0;
    float lv = (float)SEA;
    for (int ii = i, jj = j; n < 260; n++) {
        DrainCell& c = drainDown(g, ii, jj);
        if (c.level > -1e8f) { lv = c.level; break; }
        if (c.sea) { lv = (float)SEA; break; }
        ci[n] = ii; cj[n] = jj;
        if (!c.di && !c.dj) { lv = std::max((float)SEA, c.lb - 2 - 6 * c.age); n++; break; }  // a sink
        ii += c.di; jj += c.dj;
    }
    for (int q = n - 1; q >= 0; q--) {
        DrainCell& c = drainCell(g, ci[q], cj[q]);
        lv = std::max(lv, std::floor(std::max((float)SEA, c.lb - 2 - 6 * c.age)));  // (old ground: cut deeper)
        c.level = lv;
    }
    return drainCell(g, i, j).level > -1e8f ? drainCell(g, i, j).level : lv;
}
static thread_local int tlLodCell = 0;
void Gen::lodCell(int cell) { tlLodCell = cell; }
Gen::River Gen::river(float x, float z) const {
    River best{1e9f, 0, (float)SEA, x, z, 1, 0};
    // far terrain in cells of 128+ blocks: a river and its valley are under a cell wide, and walking the drainage
    // that far out costs most of the far-terrain build
    if (tlLodCell >= 128) return best;
    drainTrim(*this);
    // meanders: the query point is warped, so the links between cell points bend and wind
    // (older ground winds more: its streams have had longer to meander)
    float age = drainCell(*this, (int)std::floor(x / RC), (int)std::floor(z / RC)).age;
    float mw = lerpf(70.0f, 160.0f, age);
    float qx = x + (fbm(x / 230.0f, z / 230.0f, seed + 345, 2) - 0.5f) * mw + (fbm(x / 95.0f, z / 95.0f, seed + 358, 2) - 0.5f) * mw * 0.45f + (vnoise(x / 60.0f, z / 60.0f, seed + 347) - 0.5f) * (8 + 18 * age)
                 + (vnoise(x / 14.0f, z / 14.0f, seed + 349) - 0.5f) * 5 + (fbm(x / 38.0f, z / 38.0f, seed + 357, 2) - 0.5f) * 16;  // (ragged banks up close; creeks wiggle)
    float qz = z + (fbm(x / 230.0f + 3.7f, z / 230.0f, seed + 346, 2) - 0.5f) * mw + (fbm(x / 95.0f + 2.2f, z / 95.0f, seed + 359, 2) - 0.5f) * mw * 0.45f + (vnoise(x / 60.0f + 1.3f, z / 60.0f, seed + 348) - 0.5f) * (8 + 18 * age)
                 + (vnoise(x / 14.0f + 5.1f, z / 14.0f, seed + 350) - 0.5f) * 5 + (fbm(x / 38.0f + 2.9f, z / 38.0f, seed + 361, 2) - 0.5f) * 16;
    int ci = (int)std::floor(qx / RC), cj = (int)std::floor(qz / RC);
    // old ground: more creeks (they show with less land behind them) and narrower, deeper rivers; young ground:
    // fewer creeks, rivers wide and shallow
    const float minAcc = this->k.river_min_acc * lerpf(1.8f, 0.55f, age), wk = this->k.river_width / 4.5f * lerpf(1.3f, 0.9f, age);
    auto width = [&](float acc) { return std::min(13.0f, (0.55f + 0.33f * std::sqrt(acc))) * wk; };
    for (int j = cj - 2; j <= cj + 2; j++)
        for (int i = ci - 2; i <= ci + 2; i++) {
            DrainCell& c = drainDown(*this, i, j);
            if (c.sea || (!c.di && !c.dj)) continue;
            float ax = c.px, az = c.pz;
            int di = c.di, dj = c.dj;
            float acc = drainAcc(*this, i, j);
            if (acc < minAcc) continue;
            DrainCell& dn = drainCell(*this, i + di, j + dj);
            float bx = dn.px, bz = dn.pz;
            float vx = bx - ax, vz = bz - az, L2 = vx * vx + vz * vz;
            float t = clampf(((qx - ax) * vx + (qz - az) * vz) / L2, 0, 1);
            float ex = qx - (ax + vx * t), ez = qz - (az + vz * t);
            float d = std::sqrt(ex * ex + ez * ez);
            float accD = dn.sea ? acc : drainAcc(*this, i + di, j + dj);
            float hw = lerpf(width(acc), width(std::max(acc, accD)), t * t);
            // (a creek fades in at its source)
            hw *= smoothstepf(minAcc - 0.5f, minAcc + 2.5f, acc + t * (accD - acc));
            // (the width wanders: pools and narrows, not a ruled channel)
            // (but a creek never pinches out to nothing part way: it keeps a trickle's width)
            hw = std::max(hw * (0.72f + 0.56f * fbm(x / 45.0f, z / 45.0f, seed + 351, 2)), std::min(hw, 0.62f));
            if (hw < 0.5f) continue;
            if (d - hw >= best.d - best.hw) continue;
            float la = drainLevel(*this, i, j), lb2 = dn.sea ? (float)SEA : drainLevel(*this, i + di, j + dj);
            best.d = d; best.hw = hw;
            float L = std::sqrt(L2);
            // the normal, pointing from the line toward the point
            if (d > 1e-3f) { best.nx = ex / d; best.nz = ez / d; } else { best.nx = -vz / L; best.nz = vx / L; }
            best.cx = x - best.nx * d; best.cz = z - best.nz * d;
            best.level = std::floor(lerpf(la, std::min(la, lb2), t));
            best.fallH = 0; best.damH = 0; best.damX = 0;
            // waterfalls: where a link drops steeply the river keeps its level to a ledge of hard rock and falls
            // over it at once, into a plunge pool, rather than running down a long ramp
            if (la - lb2 >= 7 && hw >= 2.0f) {
                float tf = 0.35f + 0.3f * rnd(i, j, seed + 3601);
                best.fallD = (t - tf) * L;
                // (some are landslide dams instead: a heap of rubble across the valley with a lake behind it)
                if (hw >= 2.0f && rnd(i, j, seed + 3602) < 0.3f) { best.damH = la - lb2; best.damX = (la - lb2) * std::min(t, tf); }
                else best.fallH = la - lb2;
                best.level = std::floor(best.fallD < 0 ? la : std::min(la, lb2));
            }
            best.strength = 1 - smoothstepf(10, 80, coneAt(*this, x, z));
        }
    return best;
}
// Height above the lowland base from hills and mountain ridges (before the river valley is cut).
// Plains: broad districts (a few kilometres) of very low relief, where the hills fade out.
// Hill country: broad districts (several km) of rolling hills and uplands inside the continents, between the
// plains, so a continent isn't one flat sheet. 0 none .. 1 the heart of a district.
static float hillCountry(const Gen& g, float x, float z) {
    float L = g.k.world_scale;
    return smoothstepf(0.47f, 0.62f, fbm(x / (7000.0f * L) - 3.3f, z / (7000.0f * L) + 1.9f, g.seed + 155, 3));
}
static float plainsAt(const Gen& g, float x, float z) {
    // the plate interiors, with some variety: a few hill districts inside them, some plains nearer the edges
    float s = g.k.plains_scale * g.k.world_scale;
    float v = 0.15f + g.tect(x, z).interior * 0.3f + (fbm(x / s + 4.4f, z / s - 2.2f, g.seed + 151, 2) - 0.5f) * 1.2f;  // (mostly its own noise)
    v -= hillCountry(g, x, z) * 1.3f * g.k.hill_country;  // (hill country breaks the plains up)
    return smoothstepf(-0.1f, 0.25f, v);
}

// Erosion (0 young and sharp .. 1 old and worn): young ranges have knife ridges, deep gullies and crags; old
// ones are lower, rounded, with smooth shoulders and gentle hills. Weirdness (0 ordinary .. 1): rare districts
// of strange land, each one of three kinds by a second slow field: mesas, hoodoo spires, or karst towers.
static float erosionAt(const Gen& g, float x, float z) {
    float s = g.k.erosion_scale * g.k.world_scale;
    return clampf(0.5f + (fbm(x / s, z / s, g.seed + 541, 3) - 0.5f) * 2.5f * g.k.erosion_amount, 0, 1);
}
// Geological age of the ground: 0 recent .. 1 older. Old where crust has sat still a long time (the calm
// interiors of continental plates, the cratons), young near active plate edges, on volcanic ground and on ocean
// floor, with a slow noise of its own so ages come in broad provinces. What lies under each age (oil, fossils,
// tar pits, geysers, hot springs, bones) reads this; four bands: recent < 0.25 < aged < 0.5 < old < 0.75 < older.
static float volcAt(const Gen& g, float x, float z);
static float ageAt(const Gen& g, float x, float z) {
    float L = g.k.world_scale;
    Gen::Tect t = g.tect(x, z);
    // (mostly its own patchwork: a broad noise warped hard, plus a finer one, so provinces are irregular;
    // the plates only lean on it a little)
    float S = g.k.age_scale * L;
    float wx = x + (fbm(x / (S * 0.7f), z / (S * 0.7f), g.seed + 583, 2) - 0.5f) * S * 0.8f;
    float wz = z + (fbm(x / (S * 0.7f) + 4.1f, z / (S * 0.7f), g.seed + 584, 2) - 0.5f) * S * 0.8f;
    float a = 0.5f + (fbm(wx / S, wz / S, g.seed + 581, 3) - 0.5f) * 2.2f + (fbm(x / (S * 0.25f), z / (S * 0.25f), g.seed + 582, 2) - 0.5f) * 0.6f;
    a += 0.08f * t.crust - 0.08f * t.rift;
    a -= 0.3f * smoothstepf(0.5f, 0.85f, volcAt(g, x, z));  // fresh lava stays young
    return clampf(a, 0, 1);
}
static int weirdKind(const Gen& g, float x, float z) {  // 0 mesas, 1 hoodoos, 2 karst towers
    float v = vnoise(x / (5000.0f * g.k.world_scale), z / (5000.0f * g.k.world_scale), g.seed + 552);
    return v < 0.38f ? 0 : v < 0.66f ? 1 : 2;
}
static void climateAt(const Gen& g, float x, float z, float h, float& T, float& M);
// Mesa country in the wet tropics is tepui country (by the climate at sea level, so the land doesn't feed back).
static bool tepuiCountry(const Gen& g, float x, float z) {
    float T, M;
    climateAt(g, x, z, SEA, T, M);
    return T > 0.7f && M > 0.5f;
}
// Tepuis: lone sandstone table mountains with sheer walls 100+ high, rising out of the rainforest in their own
// sparse districts of the wet tropics. The height they add here (0 off them).
static float tepuiLand(const Gen& g, float x, float z, float* on = nullptr) {
    if (on) *on = 0;
    float td = smoothstepf(0.66f, 0.72f, vnoise(x / 4500.0f + 3.3f, z / 4500.0f - 8.1f, g.seed + 567));
    if (td <= 0) return 0;
    float m = fbm(x / 420.0f, z / 420.0f, g.seed + 568, 3);
    if (m < 0.56f) return 0;
    if (!tepuiCountry(g, x, z)) return 0;
    td *= smoothstepf(0.18f, 0.06f, upliftAt(g, x, z));  // (out on the old lowland shields, not in the ranges)
    if (td <= 0) return 0;
    td = std::min(1.0f, td * 3);  // (full height but for a thin margin of the district)
    if (on) *on = td * smoothstepf(0.56f, 0.6f, m);  // (the land round a tepui flattened into a forest plain)
    // (returns the summit's height over the land round it, level bar a little rock garden, times how far on it)
    float top = 110 + 60 * vnoise(x / 1800.0f, z / 1800.0f, g.seed + 562) + smoothstepf(0.64f, 0.7f, m) * 8 * vnoise(x / 25.0f, z / 25.0f, g.seed + 563);
    return td * smoothstepf(0.6f, 0.61f, m) * top;
}
static float weirdAt(const Gen& g, float x, float z) {
    float s = g.k.weird_scale * g.k.world_scale;
    float w = smoothstepf(g.k.weird_lo, g.k.weird_lo + 0.06f, fbm(x / s + 1.7f, z / s - 3.1f, g.seed + 551, 3));
    // hoodoo country is a rare find: only small patches inside its districts (about 0.1% of the land)
    if (w > 0 && weirdKind(g, x, z) == 1)
        w *= smoothstepf(g.k.hoodoo_lo, g.k.hoodoo_lo + 0.05f, fbm(x / 700.0f, z / 700.0f, g.seed + 578, 2));
    return w;
}
// The strange landforms, added on top of the relief (r) in a weird district.
static float weirdLand(const Gen& g, float x, float z, float base, float r, float w) {
    int kind = weirdKind(g, x, z);
    if (kind == 0) {
        // mesas and buttes: flat-topped tables with sheer sides, in two or three tiers, over a low plain
        float m = fbm(x / 380.0f, z / 380.0f, g.seed + 561, 3);
        float tier = 45 + 40 * vnoise(x / 1500.0f, z / 1500.0f, g.seed + 562);
        // (thresholds low enough that every stretch of mesa country has tables in sight, not just open plain)
        float top = smoothstepf(0.43f, 0.442f, m) * tier + smoothstepf(0.55f, 0.562f, m) * tier * 0.7f +
                    smoothstepf(0.66f, 0.67f, m) * tier * 0.5f;
        // (and the plain between them is broken by low eroded mounds and gullies, the painted-hill ground)
        float mounds = 14 * std::pow(1 - std::fabs(2 * fbm(x / 70.0f, z / 70.0f, g.seed + 579, 2) - 1), 3.0f) * smoothstepf(0.43f, 0.3f, m);
        return lerpf(r, r * 0.25f + top + mounds, w);
    }
    if (kind == 1) {
        // hoodoos: clusters of slender rock spires, scattered (each 22-block cell may hold one anywhere in it)
        int cx = (int)std::floor(x / 22.0f), cz = (int)std::floor(z / 22.0f);
        float add = 0;
        float clump = smoothstepf(0.45f, 0.75f, vnoise(x / 120.0f, z / 120.0f, g.seed + 577));  // in clusters, open ground between
        for (int j = cz - 1; j <= cz + 1; j++)
            for (int i = cx - 1; i <= cx + 1; i++) {
                if (rnd(i, j, g.seed + 571) >= 0.65f * clump) continue;
                float px = (i + rnd(i, j, g.seed + 572)) * 22, pz = (j + rnd(i, j, g.seed + 573)) * 22;
                float rad = 3.0f + rnd(i, j, g.seed + 574) * 4.0f, hgt = 10 + rnd(i, j, g.seed + 575) * 26;
                float q = std::sqrt((x - px) * (x - px) + (z - pz) * (z - pz)) + (vnoise(x / 2.5f, z / 2.5f, g.seed + 576) - 0.5f) * 1.5f;
                if (q < rad) add = std::max(add, hgt * std::pow(1 - q / rad, 0.25f));
            }
        return r * lerpf(1, 0.6f, w) + add * w;
    }
    // karst towers: steep rounded limestone towers rising from a flat plain (in shallow sea, a bay of islets)
    if (base < -45) return r;
    int cx = (int)std::floor(x / 110.0f), cz = (int)std::floor(z / 110.0f);
    float add = 0;
    for (int j = cz - 1; j <= cz + 1; j++)
        for (int i = cx - 1; i <= cx + 1; i++) {
            if (rnd(i, j, g.seed + 581) > 0.7f) continue;
            float px = i * 110 + 20 + rnd(i, j, g.seed + 582) * 70, pz = j * 110 + 20 + rnd(i, j, g.seed + 583) * 70;
            float rad = 16 + rnd(i, j, g.seed + 584) * 22, hgt = 70 + rnd(i, j, g.seed + 585) * 110;
            float q = std::sqrt((x - px) * (x - px) + (z - pz) * (z - pz)) + (vnoise(x / 6.0f, z / 6.0f, g.seed + 586) - 0.5f) * 6;
            if (q < rad) add = std::max(add, hgt * std::pow(1 - q / rad, 0.3f) - std::min(0.0f, base) * (1 - q / rad));
        }
    return r * lerpf(1, 0.2f, w) + add * w;
}

// Volcanism (0..1), graded: low, lava only deep underground; medium, more of it nearer the surface, basalt
// ground and black sand; high, lava lakes and flows on the surface; very high (hotspot centres), a true cone
// with a lava crater. It comes from hotspots and from the arcs over subducting plates.
static float volcAt(const Gen& g, float x, float z) {
    if (g.k.volcano_amount <= 0) return 0;
    float L = g.k.world_scale;
    float hs = smoothstepf(g.k.hotspot_lo, g.k.hotspot_lo + 0.12f, fbm(x / (8000.0f * L) + 2.2f, z / (8000.0f * L) - 1.3f, g.seed + 621, 3));
    Gen::Tect tt = g.tect(x, z);
    hs *= 1 - 0.3f * tt.crust;  // (hotspots mostly punch through thin ocean crust; fewer on the continents)
    float arc = std::max(tt.volcanic * 0.65f, archAt(g, x, z, tt) * 0.95f);  // (arcs, and the island hotspots)
    float bg = 0.15f * fbm(x / (3000.0f * L), z / (3000.0f * L), g.seed + 622, 2);
    return clampf((std::max(hs, arc) + bg) * g.k.volcano_amount, 0, 1);
}
// A volcano's cone near a point: one candidate per 4000-block cell, raised where volcanism is very high.
struct Cone { bool ok; float x, z, h, r; bool active; uint8_t type; float rcf; };  // type 0 stratovolcano, 1 shield, 2 caldera; rcf: crater radius / r  // active: lava in the crater and on the flanks (young ground)
static Cone coneIn(const Gen& g, int cx, int cz) {
    struct Slot { int cx, cz; uint32_t key; Cone c; bool used; };
    static thread_local Slot cache[64];
    Slot& s = cache[(uint32_t)(cx * 13 + cz * 7) & 63];
    if (s.used && s.cx == cx && s.cz == cz && s.key == g.key()) return s.c;
    Cone c{};
    float C = 4000 * g.k.world_scale;
    c.x = (cx + 0.2f + rnd(cx, cz, g.seed + 631) * 0.6f) * C;
    c.z = (cz + 0.2f + rnd(cx, cz, g.seed + 632) * 0.6f) * C;
    c.ok = g.k.volcano_cones > 0 && volcAt(g, c.x, c.z) > 0.85f && g.landBase(c.x, c.z) > -40;
    c.h = 320 + rnd(cx, cz, g.seed + 633) * 260;
    c.r = c.h * 2.6f;
    // the kind: a steep stratovolcano; a broad low shield of runny basalt; or a caldera, the top fallen in
    float ty = rnd(cx, cz, g.seed + 637);
    c.type = ty < 0.5f ? 0 : ty < 0.75f ? 1 : 2;
    c.rcf = 0.12f;
    if (c.type == 1) { c.h *= 0.55f; c.r = c.h * 8.0f; c.rcf = 0.06f; }
    if (c.type == 2) c.rcf = 0.3f;
    // live or dormant: the younger the ground, the likelier it still has lava in it
    c.active = c.ok && rnd(cx, cz, g.seed + 636) < lerpf(0.8f, 0.12f, smoothstepf(0.05f, 0.6f, ageAt(g, c.x, c.z)));
    s = {cx, cz, g.key(), c, true};
    return c;
}
// Height the cone adds at a point, and whether the point is in its lava crater.
static float coneAt(const Gen& g, float x, float z, bool* crater) {
    if (crater) *crater = false;
    if (g.k.volcano_cones <= 0 || g.k.volcano_amount <= 0) return 0;
    int cx = (int)std::floor(x / (4000.0f * g.k.world_scale)), cz = (int)std::floor(z / (4000.0f * g.k.world_scale));
    // the nearest cone (it can reach over a cell edge)
    Cone c{};
    float best = 1e30f;
    for (int j = cz - 1; j <= cz + 1; j++)
        for (int i = cx - 1; i <= cx + 1; i++) {
            Cone q = coneIn(g, i, j);
            if (!q.ok) continue;
            float dd = (x - q.x) * (x - q.x) + (z - q.z) * (z - q.z);
            if (dd < best) { best = dd; c = q; }
        }
    if (!c.ok) return 0;
    float dx = x - c.x, dz = z - c.z;
    float d = std::sqrt(dx * dx + dz * dz) + (fbm(x / 60.0f, z / 60.0f, g.seed + 634, 2) - 0.5f) * 40;
    if (d >= c.r) return 0;
    float rc = c.r * c.rcf;
    if (c.type == 1) {  // a shield: a broad gentle dome, a pit crater at the top
        float q = d / c.r;
        if (d < rc) { if (crater) *crater = d < rc * 0.7f; return c.h * (1 - std::pow(rc / c.r, 1.6f)) - 25 * (1 - d / rc); }
        return c.h * (1 - std::pow(q, 1.6f)) * (0.96f + 0.06f * fbm(x / 90.0f, z / 90.0f, g.seed + 638, 2));
    }
    float rim = c.h * std::pow(1 - rc / c.r, 1.4f);
    if (d < rc) {  // the crater: a bowl to a flat lava floor (a caldera's is broad, its walls sheer)
        if (crater) *crater = d < rc * 0.8f;
        float drop = c.type == 2 ? 150.0f : 70.0f;
        return c.type == 2 ? rim - drop * smoothstepf(rc, rc * 0.85f, d) : std::max(rim - drop, rim - drop * (1 - d / rc) * 3);
    }
    // the flanks, with lava-carved ribs
    float rib = 1 - std::fabs(2 * fbm(std::atan2(dz, dx) * 6.0f, d / 120.0f, g.seed + 635, 2) - 1);
    return c.h * std::pow(1 - d / c.r, 1.4f) * (0.92f + 0.12f * rib);
}
// The nearest volcano cone to a point (false: none within reach) and the distance to its centre.
static bool coneNear(const Gen& g, float x, float z, Cone& out, float& d) {
    if (g.k.volcano_cones <= 0 || g.k.volcano_amount <= 0) return false;
    float C = 4000.0f * g.k.world_scale;
    int cx = (int)std::floor(x / C), cz = (int)std::floor(z / C);
    float best = 1e30f;
    for (int j = cz - 1; j <= cz + 1; j++)
        for (int i = cx - 1; i <= cx + 1; i++) {
            Cone q = coneIn(g, i, j);
            if (!q.ok) continue;
            float dd = (x - q.x) * (x - q.x) + (z - q.z) * (z - q.z);
            if (dd < best) { best = dd; out = q; }
        }
    if (best > 1e29f) return false;
    d = std::sqrt(best);
    return d < out.r * 1.8f;
}
static float reliefAt(const Gen& g, float x, float z, float base) {
    // ordinary uplands: rolling hills, up to ~100 over the lowland
    const GenKnobs& K = g.k;
    float hills = fbm(x / K.hill_scale, z / K.hill_scale, g.seed + 3, 3);
    float r = std::max(0.0f, hills - K.hill_thresh) * K.hill_amp;  // uplands and foothills, +75..300
    float ero = erosionAt(g, x, z);
    r *= lerpf(1.05f, 0.7f, ero);  // worn country: lower, smoother hills
    // mountain belts: ridged noise (sharp crests, saddles for passes) where uplift is high
    float upl = upliftAt(g, x, z);
    float u = smoothstepf(0.0f, 0.45f, upl);     // the mountain zone: foothills up to the flanks
    float crest = smoothstepf(0.15f, 1.0f, upl);  // the belt's cross-profile: highest along its middle
    float mountAdd = 0;
    const float RS = std::sqrt(K.world_scale);  // (ridges tighten less than the world: they'd turn to needles)
    if (u > 0) {
        // warp the ridges so belts run in sweeping lines rather than blobs
        float wx = x + (fbm(x / (900.0f * RS), z / (900.0f * RS), g.seed + 71, 2) - 0.5f) * 800 * RS;
        float wz = z + (fbm(x / (900.0f * RS) + 5.3f, z / (900.0f * RS), g.seed + 72, 2) - 0.5f) * 800 * RS;
        float rs = K.ridge_scale * RS;
        float rid = 1 - std::fabs(2 * fbm(wx / rs, wz / rs, g.seed + 81, 3) - 1);
        rid = rid * rid;  // spurs and side ridges
        // some ranges are broad massifs with big shoulders rather than knife-edge ridges
        float massif = smoothstepf(0.45f, 0.65f, vnoise(x / (1700.0f * RS), z / (1700.0f * RS), g.seed + 87));
        float dome = smoothstepf(0.3f, 0.78f, fbm(wx / rs, wz / rs, g.seed + 88, 3));
        rid = lerpf(rid, dome * (0.75f + 0.25f * rid), massif * K.massif_mix);
        rid = lerpf(rid, std::sqrt(std::max(rid, 0.0f)) * 0.85f, ero * 0.8f);  // worn ranges: rounded shoulders
        // along a crest: summits and saddles (a ridge at one height all along reads as a wall of teeth)
        float peaks = 0.45f + 0.65f * smoothstepf(0.28f, 0.78f, fbm(x / (420.0f * RS), z / (420.0f * RS), g.seed + 84, 2));
        // the main crest from the belt's profile, the spurs and side ridges on it: ranges +300..550, big ones +750
        // ordinary ranges stay moderate (about +200..330); only the rare great ranges stand at full height
        float great = g.tect(x, z).great;
        float mount = (crest * (0.55f + 0.45f * rid) * K.mount_height + u * rid * K.mount_spur) * peaks * lerpf(0.75f, 1.0f, great);
        mount += great * smoothstepf(0.85f, 1.0f, upl) * smoothstepf(0.7f, 0.9f, peaks) * rid * K.mount_summit;  // great summits, +800..930
        // erosion: spurs and gullies down the flanks (ridged noise, stronger higher up), and rough crags, so a
        // mountainside isn't one smooth slope and its height reads
        // gullies: ridged noise, strongly warped so the flutes wander, deepening with the height of the face;
        // and a fainter finer set inside them
        float gx = x + (fbm(x / 70.0f, z / 70.0f, g.seed + 89, 2) - 0.5f) * 110;
        float gz = z + (fbm(x / 70.0f + 3.7f, z / 70.0f, g.seed + 90, 2) - 0.5f) * 110;
        float gul = 1 - std::fabs(2 * fbm(gx / 160.0f, gz / 160.0f, g.seed + 83, 3) - 1);
        float fine = 1 - std::fabs(2 * fbm(gx / 48.0f, gz / 48.0f, g.seed + 85, 2) - 1);
        mount *= 1 + lerpf(1.15f, 0.35f, ero) * (-0.18f + 0.22f * std::pow(gul, 1.5f) + 0.04f * fine);  // (young: deep gullies)
        mount *= lerpf(1.12f, 0.6f, ero);  // young ranges stand tall, old ones are worn down
        mount += (vnoise(x / 13.0f, z / 13.0f, g.seed + 86) - 0.5f) * 10 * smoothstepf(60, 300, mount);  // broken rock
        // ordinary ranges top out near y 500 (a soft cap); only the great ranges climb to 900-950
        float cap = lerpf(400.0f, 900.0f, great);
        if (mount > cap - 60) mount = cap - 60 + (1 - std::exp(-(mount - cap + 60) / 60.0f)) * 60;
        r += mount;
        mountAdd = mount;
        if (r > 860) r = 860 + (r - 860) * 0.35f;  // keep summits under about +930, with room to build above
    }
    // rolling hills of the hill country: broad swells and knolls a kilometre or so across, up to ~110
    if (float hc = hillCountry(g, x, z) * K.hill_country; hc > 0) {
        float roll = fbm(x / 1100.0f, z / 1100.0f, g.seed + 156, 3);
        float knoll = fbm(x / 380.0f, z / 380.0f, g.seed + 157, 2);
        r += std::max(0.0f, (roll - 0.32f) * 170 + (knoll - 0.5f) * 40) * hc * lerpf(1.0f, 0.7f, ero);
    }
    const float farOff = 1;  // (no special start area: the spawn is searched for instead)
    // rough uplands: ridged detail on the hills, so they aren't all smooth swells
    float up = smoothstepf(0.36f, 0.52f, hills);
    if (up > 0) {
        // (warped and turned off the noise grid, and the crest rounded a little, so the ridgelets wander rather
        // than run in straight creases and square corners)
        float wx = x + (fbm(x / 90.0f, z / 90.0f, g.seed + 88, 2) - 0.5f) * 50, wz = z + (fbm(x / 90.0f + 3.3f, z / 90.0f, g.seed + 89, 2) - 0.5f) * 50;
        float rx = wx * 0.866f + wz * 0.5f, rz = -wx * 0.5f + wz * 0.866f;
        float e = 2 * fbm(rx / 60.0f, rz / 60.0f, g.seed + 93, 3) - 1;
        r += (1 - std::sqrt(e * e + 0.012f)) * 14 * up * (1 - 0.7f * ero);
    }
    // terraces: in some districts the slopes step into benches and sheer risers (cliffs that show the strata)
    // (uncommon: a district here and there, not the whole country)
    // (uplands only: on mountains the risers stacked into rows of sheer slabs, a sawtooth crest from afar)
    float tm = smoothstepf(K.terrace_lo, K.terrace_lo + 0.08f, vnoise(x / 700.0f, z / 700.0f, g.seed + 95)) * (1 - smoothstepf(120, 220, r)) * farOff;
    tm *= 1 - u;  // (not on a range: stacked risers there stood up as sheer flat-sided columns)
    if (tm > 0 && r - mountAdd > 2) {
        float hr = r - mountAdd;  // (the hills only)
        float step = 9 + 14 * vnoise(x / 300.0f, z / 300.0f, g.seed + 96);
        // (uneven: benches of different heights, the risers sharp in places and slumped in others, the bench
        // lines wandering up and down along the slope)
        float wob = (fbm(x / 150.0f, z / 150.0f, g.seed + 97, 2) - 0.5f) * 0.7f;
        float t = hr / step + wob;
        t += (vnoise(t * 0.9f, 1.5f, g.seed + 98) - 0.5f) * 0.62f;
        float f = t - std::floor(t);
        float c0 = lerpf(0.45f, 0.72f, vnoise(x / 90.0f, z / 90.0f, g.seed + 99));
        float rt = (std::floor(t) + smoothstepf(c0, c0 + lerpf(0.06f, 0.25f, vnoise(std::floor(t) * 2.3f, 0.5f, g.seed + 101)), f) - wob) * step;
        // (the risers break up along their length: stretches of step, then plain slope, then step again, so they
        // don't run as unbroken contour lines across the hills)
        float brk = smoothstepf(0.3f, 0.62f, vnoise((x * 0.7f + z * 0.7f) / 70.0f, (z * 0.7f - x * 0.7f) / 45.0f, g.seed + 103));
        r = mountAdd + lerpf(hr, rt, tm * (0.15f + 0.85f * brk));
    }
    // spire clusters: rare groups of 3-5 tall needles of rock (cells 480 across, about one in eight has one)
    {
        int cx = (int)std::floor(x / 480.0f), cz = (int)std::floor(z / 480.0f);
        if (rnd(cx, cz, g.seed + 131) < K.spire_chance && farOff > 0.99f) {
            float ccx = cx * 480 + 120 + rnd(cx, cz, g.seed + 132) * 240, ccz = cz * 480 + 120 + rnd(cx, cz, g.seed + 133) * 240;
            int n = 3 + (int)(rnd(cx, cz, g.seed + 134) * 3);
            float best = 0;
            for (int i = 0; i < n; i++) {
                float a = rnd(cx * 7 + i, cz, g.seed + 135) * 6.283f, dd = 10 + rnd(cx, cz * 7 + i, g.seed + 136) * 34;
                float px = ccx + std::cos(a) * dd, pz = ccz + std::sin(a) * dd;
                float rad = 6 + rnd(cx + i, cz - i, g.seed + 137) * 9, hgt = 45 + rnd(cx - i, cz + i, g.seed + 138) * 85;
                float q = std::sqrt((x - px) * (x - px) + (z - pz) * (z - pz)) + (vnoise(x / 4.0f, z / 4.0f, g.seed + 139) - 0.5f) * 4;
                if (q < rad) best = std::max(best, hgt * std::pow(1 - q / rad, 0.55f));
            }
            r += best;
        }
    }
    // crags: occasional steep-sided rock towers with jagged tops (rare spires in rough country)
    // (warped, turned off the noise grid and tapered, so they're rough knobs, not flat-topped lenses and
    // rounded boxes)
    float kx = x + (fbm(x / 40.0f, z / 40.0f, g.seed + 87, 2) - 0.5f) * 40, kz = z + (fbm(x / 40.0f + 6.1f, z / 40.0f, g.seed + 85, 2) - 0.5f) * 40;
    float knob = vnoise((kx * 0.77f + kz * 0.64f) / 70.0f, (-kx * 0.64f + kz * 0.77f) / 70.0f, g.seed + 91);
    float crag = std::pow(smoothstepf(K.crag_lo, K.crag_lo + 0.09f, knob), 1.6f) * (1 - ero);
    if (crag > 0) r += crag * (14 + 22 * fbm(x / 16.0f, z / 16.0f, g.seed + 92, 2)) * smoothstepf(0.3f, 0.55f, hills + 0.15f * u);
    // the sea floor stays gentle: no peaks under water except islands where uplift is strong
    if (base < 0) r *= std::min(1.0f, smoothstepf(-60, 0, base) + u);
    mountAdd = std::min(mountAdd, std::max(0.0f, r));
    r = (r - mountAdd) * (1 - K.plains_flatten * plainsAt(g, x, z)) + mountAdd;  // plains: the hills fade to gentle swells (ranges stay)
    float w = weirdAt(g, x, z);
    if (w > 0 && u < 0.5f) r = weirdLand(g, x, z, base, r, w * (1 - 2 * u));  // (strange districts, not on the high ranges)
    if (base > 15 && u < 0.5f) { float on, tp = tepuiLand(g, x, z, &on); if (on > 0) { float k = on * smoothstepf(15, 45, base) * (1 - 2 * u); r = lerpf(r, std::max(r * 0.12f, tp), k); } }
    float cone = coneAt(g, x, z);
    if (cone > 0) r = std::max(r * 0.4f, cone + r * 0.15f);  // a volcano's cone
    return r;
}
struct RockColumn { int province; float tilt; uint32_t layerSeed; float p, v; int x, z; uint8_t setting; float uncY, dipx, dipz; bool red; };  // setting: 0 plain, 1 volcanic arc, 2 rift, 3 old craton; uncY: unconformity (old strata)  // (p, v: the province fields, for ragged contacts)
static RockColumn rockColumn(const Gen& g, int x, int z);
struct GeoNode { uint8_t setting; float hgt, age, dipx, dipz, upl; };
static GeoNode geoNode(const Gen& g, int gx, int gz);
// Meteorite craters: very rare (one in a few 4800-block cells), 100-440 across: a bowl with a raised rim and
// ejecta apron; big ones have a central peak. Under the floor shattered rock (breccia) and impact glass, and at
// the middle the buried iron-nickel of the impactor.
struct Crater { float x, z, R, D; bool on; };
static Crater craterCell(const Gen& g, int cx, int cz) {
    Crater c{};
    if (rnd(cx, cz, g.seed + 2901) > 0.3f) return c;
    c.x = cx * 4800.0f + 900 + rnd(cx, cz, g.seed + 2902) * 3000; c.z = cz * 4800.0f + 900 + rnd(cx, cz, g.seed + 2903) * 3000;
    c.R = 50 + 170 * rnd(cx, cz, g.seed + 2904) * rnd(cx, cz, g.seed + 2905);
    c.D = c.R * 0.22f;
    c.on = true;
    return c;
}
static Crater craterAt(const Gen& g, float x, float z, float& q) {
    Crater c = craterCell(g, (int)std::floor(x / 4800.0f), (int)std::floor(z / 4800.0f));
    if (!c.on) return c;
    float dx = x - c.x, dz = z - c.z;
    if (std::fabs(dx) > c.R * 2.6f || std::fabs(dz) > c.R * 2.6f) { c.on = false; return c; }
    float a = std::atan2(dz, dx);
    q = std::sqrt(dx * dx + dz * dz) / (c.R * (1 + 0.08f * (vnoise(std::cos(a) * 2 + 5, std::sin(a) * 2, g.seed + 2906) - 0.5f) * 2));
    if (q > 2.5f) c.on = false;
    return c;
}
static float cutsAt(const Gen& g, float x, float z, float lb, float base) {
    const float d = 1e9f;  // (no special start area)
    // fjords: where the coast meets uplift, channels along a noise contour run in from the sea
    float fjm = g.k.fjords > 0 ? g.k.fjords * smoothstepf(100, 35, lb) * smoothstepf(0.1f, 0.4f, upliftAt(g, x, z)) : 0;
    if (fjm > 0) {
        float wx = x + (fbm(x / 500.0f, z / 500.0f, g.seed + 113, 2) - 0.5f) * 400;
        float wz = z + (fbm(x / 500.0f + 7.1f, z / 500.0f, g.seed + 114, 2) - 0.5f) * 400;
        float dist = std::fabs(fbm(wx / (1100.0f * g.k.world_scale), wz / (1100.0f * g.k.world_scale), g.seed + 111, 3) - 0.5f);
        float w = 0.012f + 0.012f * vnoise(x / 600.0f, z / 600.0f, g.seed + 112);
        float in = smoothstepf(w * 2.2f, w * 0.5f, dist) * fjm;  // (steep U-shaped sides, not sheer walls)
        if (in > 0) base = lerpf(base, std::min(base, -14.0f - 16.0f * vnoise(x / 80.0f, z / 80.0f, g.seed + 115)), in);
    }
    // plate edges: rift valleys (a flat floor sunk below the land where plates part; at sea a ridge) and fault
    // ravines (straight, sheer cuts where plates slide past)
    Gen::Tect t = g.tect(x, z);
    if (t.rift > 0) {
        float rf = smoothstepf(0.0f, 0.55f, t.rift);
        if (lb > SEA) {
            float floorY = lb - g.k.rift_depth * (0.7f + 0.3f * vnoise(x / 700.0f, z / 700.0f, g.seed + 531)) +
                           (fbm(x / 120.0f, z / 120.0f, g.seed + 532, 2) - 0.5f) * 12;
            base = lerpf(base, std::min(base, floorY), rf);
        } else base += rf * 0.5f * std::min(60.0f, -lb);
    }
    if (t.fault > 0 && base > SEA + 6) {
        float cut = smoothstepf(0.0f, 0.6f, t.fault);
        float depth = g.k.fault_depth * (0.6f + 0.8f * vnoise(x / 300.0f, z / 300.0f, g.seed + 533));
        base = lerpf(base, std::max((float)SEA + 2, base - depth), cut);
    }
    // ravines: rare districts, narrow cuts along a noise contour, sheer below a short sloping lip
    float rv = smoothstepf(g.k.ravine_lo, g.k.ravine_lo + 0.11f, vnoise(x / (1400.0f * g.k.world_scale), z / (1400.0f * g.k.world_scale), g.seed + 97)) * smoothstepf(500, 900, d);
    if (rv > 0 && base > SEA + 6) {
        // (warped both ways and turned off the noise grid, so the cuts don't run in straight runs and square
        // corners along it)
        float wx = x + (fbm(x / 200.0f, z / 200.0f, g.seed + 98, 2) - 0.5f) * 120;
        float wz = z + (fbm(x / 200.0f + 5.3f, z / 200.0f, g.seed + 102, 2) - 0.5f) * 120;
        float rx = wx * 0.799f + wz * 0.602f, rz = -wx * 0.602f + wz * 0.799f;
        float dist = std::fabs(fbm(rx / 420.0f, rz / 420.0f, g.seed + 99, 3) - 0.5f);
        const float w = 0.011f;
        // (a steep V with a short floor, not sheer walls: walls read as a cliff line from afar)
        float cut = 0.7f * smoothstepf(w * 1.5f, w * 0.45f, dist) + 0.3f * smoothstepf(w * 3.0f, w * 1.2f, dist);
        if (cut > 0) {
            float depth = 18 + 40 * vnoise(x / 260.0f, z / 260.0f, g.seed + 100);
            float floorY = std::max((float)SEA + 2, base - depth);
            base = lerpf(base, floorY, cut * rv);
        }
    }
    // sinkholes: about one in five 160-block cells. Most are dolines (broad, lobed bowls a few blocks deep);
    // the rest are collapse shafts, their rims lobed and slumped, with a ledge part way down on some sides
    int cx = (int)std::floor(x / 160.0f), cz = (int)std::floor(z / 160.0f);
    // (mostly in the layered sedimentary rock, where limestone dissolves; a few elsewhere)
    if (rnd(cx, cz, g.seed + 121) < g.k.sinkhole_chance * (rockColumn(g, cx * 160 + 80, cz * 160 + 80).province == 2 ? 0.9f : 0.15f)) {
        float sx = cx * 160 + 34 + rnd(cx, cz, g.seed + 122) * 92, sz = cz * 160 + 34 + rnd(cx, cz, g.seed + 123) * 92;
        bool shaft = rnd(cx, cz, g.seed + 130) < 0.45f;
        float rad = shaft ? 3 + 6 * rnd(cx, cz, g.seed + 124) : 10 + 18 * rnd(cx, cz, g.seed + 124);
        float an = rnd(cx, cz, g.seed + 128) * 6.2832f, el = 1 + rnd(cx, cz, g.seed + 129) * 0.9f;
        float ux = (x - sx) * std::cos(an) + (z - sz) * std::sin(an), uz = -(x - sx) * std::sin(an) + (z - sz) * std::cos(an);
        float rr = std::sqrt(ux * ux / el + uz * uz * el);
        if (rr < rad * 1.6f + 14 && base > SEA + 4) {
            // lobes: the radius wanders around the rim (noise on the circle, so it closes up)
            float ca = rr > 0.01f ? ux / rr : 1, sa = rr > 0.01f ? uz / rr : 0;
            float lobe = 1 + 0.55f * (fbm(ca * 1.4f + cx * 3.1f, sa * 1.4f + cz * 1.7f, g.seed + 131, 2) - 0.5f) * 2;
            float dd = rr / lobe + (vnoise(x / 3.0f, z / 3.0f, g.seed + 125) - 0.5f) * 1.6f + (vnoise(x / 9.0f, z / 9.0f, g.seed + 127) - 0.5f) * rad * 0.35f;
            if (!shaft) {
                float depth = 4 + 10 * rnd(cx, cz, g.seed + 126);
                float q = clampf(dd / rad, 0, 1);
                base -= depth * (1 - q * q) * (1 - q * q);  // (a soft bowl, no wall)
            } else {
                float depth = 25 + 45 * rnd(cx, cz, g.seed + 126);
                float lipW = 5 + 6 * rnd(cx, cz, g.seed + 132);
                base = lerpf(base, base - 4 - lipW * 0.5f, smoothstepf(rad + lipW, rad + 1, dd));  // the slumped funnel
                // a ledge part way down where the lobe noise says so
                float ledge = smoothstepf(0.55f, 0.7f, vnoise(ca * 2.0f + 7.7f, sa * 2.0f, g.seed + 133));
                float wall = smoothstepf(rad + 1.5f, rad, dd);
                float inner = smoothstepf(rad - 1.0f, rad - 3.0f, dd);
                base -= depth * (ledge > 0 ? lerpf(wall, 0.35f * wall + 0.65f * inner, ledge) : wall);
            }
        }
    }
    {
        float q;
        Crater cr = craterAt(g, x, z, q);
        if (cr.on && base > SEA + 2) {
            float Hr = cr.R * 0.07f, off;
            if (q < 1) {
                off = -cr.D * (1 - q * q) + Hr * smoothstepf(0.7f, 1.0f, q);
                if (cr.R > 110) off += cr.D * 0.65f * smoothstepf(0.22f, 0.0f, q) * (0.8f + 0.4f * vnoise(x / 9.0f, z / 9.0f, g.seed + 2907));  // central peak
                off = std::max(off, -cr.D * 0.8f);  // (a flat-ish floor of fallback)
            } else off = Hr * std::exp(-(q - 1) * 3.5f) * (0.85f + 0.3f * vnoise(x / 13.0f, z / 13.0f, g.seed + 2908));  // rim and ejecta
            base += off;
        }
    }
    return base;
}
// The base land averaged over a few hundred blocks (on a 128-block grid of cached nodes, blended)
static float lbSmooth(const Gen& g, float x, float z) {
    struct Slot { int ix = INT32_MIN, iz = 0; uint32_t key = 0; float v = 0; };
    static thread_local Slot cache[1024];
    const float G = 128, R = 260;
    float fx = x / G, fz = z / G;
    int ix = (int)std::floor(fx), iz = (int)std::floor(fz);
    fx -= ix; fz -= iz;
    float v[4];
    for (int c = 0; c < 4; c++) {
        int nx = ix + (c & 1), nz = iz + (c >> 1);
        Slot& s = cache[((uint32_t)nx * 0x9E3779B1u ^ (uint32_t)nz * 0x85EBCA77u) >> 22];
        if (s.ix != nx || s.iz != nz || s.key != g.key()) {
            float px = nx * G, pz = nz * G;
            s.v = (g.landBase(px, pz) * 2 + g.landBase(px + R, pz) + g.landBase(px - R, pz) + g.landBase(px, pz + R) + g.landBase(px, pz - R)
                   + g.landBase(px + R * 0.7f, pz + R * 0.7f) + g.landBase(px - R * 0.7f, pz - R * 0.7f)
                   + g.landBase(px + R * 0.7f, pz - R * 0.7f) + g.landBase(px - R * 0.7f, pz + R * 0.7f)) / 10;
            s.ix = nx; s.iz = nz; s.key = g.key();
        }
        v[c] = s.v;
    }
    return lerpf(lerpf(v[0], v[1], fx), lerpf(v[2], v[3], fx), fz);
}
// Open flats (0..1)
static float flatsAt(const Gen& g, float x, float z, float pl) {
    float s = g.k.flats_scale * g.k.world_scale;
    float v = fbm(x / s + 1.7f, z / s - 6.1f, g.seed + 390, 3) + 0.25f * (pl - 0.5f) + 0.05f * (g.k.flats - 1);
    return smoothstepf(0.56f, 0.66f, v);
}
// The ground before lakes and the river.
static float landAt(const Gen& g, float x, float z, float* reliefOut = nullptr) {
    float lb = g.landBase(x, z);
    float relief = reliefAt(g, x, z, lb);
    if (reliefOut) *reliefOut = relief;
    float pl = plainsAt(g, x, z);
    float swell = (fbm(x / 90.0f, z / 90.0f, g.seed) - 0.5f) * 22 * (1 - 0.7f * pl) + 22 * pl;  // (plains sit a little up, not sunk)
    // open flats: broad districts (a few km) of nearly level ground, room to build big without levelling; mostly
    // inside plains, never on the ranges (their hills and swells die down to a few blocks over hundreds)
    float fl = flatsAt(g, x, z, pl);
    if (fl > 0) {
        float mountAdd = g.tect(x, z).uplift * g.k.mount_height;
        float keep = 1 - 0.985f * fl * (1 - smoothstepf(20, 120, mountAdd));
        swell = lerpf(swell, 22 * pl + (fbm(x / 700.0f, z / 700.0f, g.seed + 391, 2) - 0.5f) * 6, 1 - keep);
        relief *= keep;
        // (the base land is evened out too: averaged over a few hundred blocks, its small rises smoothed away)
        if (lb > 0) lb = lerpf(lb, std::max(lbSmooth(g, x, z), 2.0f), fl * (1 - smoothstepf(20, 120, mountAdd)));
    }
    return cutsAt(g, x, z, lb, lb + swell + relief);
}

// Lakes above the sea: one per 700-block cell where it fits (lowland and plains mostly), an irregular basin
// 45-150 across whose level is just under the lowest point of its rim, so the shore is level and holds.
struct Lake { bool ok; float x, z, r, level, depth; bool lava; float ca, sa, el, lob, lr; };  // (shape: axis, stretch, second lobe)
static Lake lakeIn(const Gen& g, int cx, int cz) {
    struct Slot { int cx, cz; uint32_t seed; Lake l; bool used; };
    static thread_local Slot cache[256];
    Slot& s = cache[(uint32_t)(cx * 31 + cz * 17) & 255];
    if (s.used && s.cx == cx && s.cz == cz && s.seed == g.key()) return s.l;
    Lake l{};
    l.x = cx * 700 + 170 + rnd(cx, cz, g.seed + 161) * 360;
    l.z = cz * 700 + 170 + rnd(cx, cz, g.seed + 162) * 360;
    float pl = plainsAt(g, l.x, l.z);
    l.ok = rnd(cx, cz, g.seed + 163) < g.k.lake_chance + 0.4f * pl + 0.5f * g.tect(l.x, l.z).rift &&
           g.river(l.x, l.z).d > 220;
    if (l.ok) {
        l.r = 45 + rnd(cx, cz, g.seed + 164) * 105;
        // shape: stretched along an axis, often with a second lobe (kidney, peanut, long finger lakes)
        float an = rnd(cx, cz, g.seed + 168) * 6.2832f;
        l.ca = std::cos(an); l.sa = std::sin(an);
        l.el = 1 + rnd(cx, cz, g.seed + 169) * rnd(cx, cz, g.seed + 170) * 1.6f;
        l.lob = rnd(cx, cz, g.seed + 171) < 0.6f ? (0.5f + 0.5f * rnd(cx, cz, g.seed + 172)) * (rnd(cx, cz, g.seed + 173) < 0.5f ? 1 : -1) : 0;
        l.lr = 0.45f + 0.35f * rnd(cx, cz, g.seed + 174);
        l.depth = 4 + rnd(cx, cz, g.seed + 165) * 10;
        // rift lakes: long, narrow and deep, lying along the rift floor
        if (Gen::Tect tr = g.tect(l.x, l.z); tr.rift > 0.3f) {
            l.el = 4 + 3 * rnd(cx, cz, g.seed + 178); l.lob = 0; l.r *= 1.3f;
            l.depth = 18 + 30 * rnd(cx, cz, g.seed + 179);
        }
        float relief;
        float c = landAt(g, l.x, l.z, &relief);
        float rim = 1e9f;
        for (int k = 0; k < 16; k++) {
            float a = k * 0.3927f, ca = std::cos(a), sa = std::sin(a);
            // (around the stretched shape: further out along its long axis)
            float along = std::fabs(ca * l.ca + sa * l.sa);
            float R = l.r * 1.15f * (1 + along * (std::sqrt(l.el) - 1 + std::fabs(l.lob) * 0.8f));
            rim = std::min(rim, landAt(g, l.x + ca * R, l.z + sa * R));
        }
        l.level = std::floor(rim) - 1;
        // only where it makes a basin: lowish ground, not a mountainside, above the sea
        l.ok = l.level > SEA + 3 && l.level < 420 && relief < 160 && c < rim + 40;
        float v = volcAt(g, l.x, l.z);
        l.lava = v > 0.55f && rnd(cx, cz, g.seed + 167) < (v - 0.5f) * 1.6f;
    }
    s = {cx, cz, g.key(), l, true};
    return l;
}
// How far into the lake's basin a point is (< 1 inside its shore), or a big number.
static float lakeReach1(const Gen& g, const Lake& l, float x, float z) {
    float dx = x - l.x, dz = z - l.z;
    float ext = l.r * (1.5f * std::sqrt(l.el) + std::fabs(l.lob) * 0.8f + 0.6f);
    if (dx * dx + dz * dz > ext * ext) return 1e9f;
    // a ragged, wandering shore: the point is warped, the edge pushed in and out at a few scales
    dx += (fbm(x / 70.0f, z / 70.0f, g.seed + 175, 2) - 0.5f) * l.r * 0.5f;
    dz += (fbm(x / 70.0f + 4.1f, z / 70.0f, g.seed + 176, 2) - 0.5f) * l.r * 0.5f;
    float u = dx * l.ca + dz * l.sa, v = -dx * l.sa + dz * l.ca;
    float se = std::sqrt(l.el);
    float q = std::sqrt((u / se) * (u / se) + (v * se) * (v * se)) / l.r;
    if (l.lob != 0) {
        float u2 = u - l.lob * l.r * se * 0.9f;
        q = std::min(q, std::sqrt(u2 * u2 + v * v * 1.3f) / (l.r * l.lr * 1.3f));
    }
    return q / (0.78f + 0.3f * fbm(x / 38.0f, z / 38.0f, g.seed + 166, 3) + 0.1f * vnoise(x / 11.0f, z / 11.0f, g.seed + 177));
}
static float lakeReach(const Gen& g, float x, float z, Lake& out) {
    int cx = (int)std::floor(x / 700.0f), cz = (int)std::floor(z / 700.0f);
    float best = 1e9f;
    // (this cell's lake and its neighbours', since a stretched lake can reach over the cell edge)
    for (int j = cz - 1; j <= cz + 1; j++)
        for (int i = cx - 1; i <= cx + 1; i++) {
            Lake l = lakeIn(g, i, j);
            if (!l.ok) continue;
            float q = lakeReach1(g, l, x, z);
            if (q < best) { best = q; out = l; }
        }
    if (best >= 1e9f) out.ok = false;
    return best;
}
// Canyon country: how far the tableland is lifted here (0 outside it)
static float canyonLift(const Gen& g, float x, float z, float base, float q) {
    if (g.k.canyons <= 0 || base <= SEA + 8) return 0;
    float lo = 0.80f - 0.05f * g.k.canyons;
    float pm = smoothstepf(lo, lo + 0.07f, fbm(x / 9000.0f, z / 9000.0f, g.seed + 360, 3) + 0.08f * (ageAt(g, x, z) - 0.5f))
             * smoothstepf(SEA + 8, SEA + 50, base) * smoothstepf(0.9f, 2.5f, q);
    return pm > 0 ? (55 + 110 * fbm(x / 2500.0f, z / 2500.0f, g.seed + 361, 2)) * pm : 0;
}
static void climateAt(const Gen& g, float x, float z, float h, float& T, float& M);
static float wetAt(const Gen& g, float x, float z, float* seaOut);
// Tablelands (rare): high plateaus, a few kilometres across, standing on the land with a level top 120-380 above it
// and cliffs round the edge. The edge stands in two or three tiers of cliff and talus, bitten into by bays and
// spurs; rivers that cross keep their level and cut a gorge through (see the river valley in height).
static float tablelandAt(const Gen& g, float x, float z, float base, float q) {
    if (g.k.tablelands <= 0 || base <= SEA + 4) return base;
    float S = 7000 * g.k.world_scale;
    // the outline: a broad noise, its edge made ragged with finer ones (bays, spurs, outliers standing off it)
    float wx = x + (fbm(x / 900.0f, z / 900.0f, g.seed + 410, 2) - 0.5f) * 500, wz = z + (fbm(x / 900.0f + 3.1f, z / 900.0f, g.seed + 411, 2) - 0.5f) * 500;
    float m = fbm(wx / S, wz / S, g.seed + 412, 3) + 0.1f * upliftAt(g, x, z) + (fbm(x / 160.0f, z / 160.0f, g.seed + 413, 2) - 0.5f) * 0.035f;
    float lo = 0.8f - 0.03f * g.k.tablelands;
    if (m < lo - 0.004f) return base;
    // the top's height: its own slow noise, the same over a plateau
    float top = SEA + 120 + 260 * fbm(x / 20000.0f, z / 20000.0f, g.seed + 414, 2);
    if (top < base + 20) return base;
    // the edge, in tiers: where m crosses each tier's line the ground climbs steeply (a cliff over a talus foot)
    float e = (m - lo) / 0.012f;  // 0 at the foot .. 1 at the rim (about 60-120 blocks of edge)
    float tiers = 2 + (int)(3 * vnoise(x / 3000.0f, z / 3000.0f, g.seed + 415));
    float u = clampf(e, 0, 1) * tiers, kk = std::floor(u), fr = u - kk;
    float cliff = lerpf(0.45f, 0.75f, vnoise(kk * 2.1f, x / 400.0f + z / 500.0f, g.seed + 416));
    float f = std::min(1.0f, (kk + smoothstepf(cliff - 0.1f, cliff + 0.12f, fr) * 0.85f + smoothstepf(0, cliff, fr) * 0.15f) / tiers);
    if (e < 0) f = 0;
    // the top: level, with a little of the ground's own swell left, and shallow hollows (ponds after rain)
    float tp = top + (base - top) * 0.06f + (fbm(x / 300.0f, z / 300.0f, g.seed + 417, 2) - 0.5f) * 6;
    float h = lerpf(base, std::max(base, tp), f);
    return lerpf(base, h, smoothstepf(0.9f, 2.5f, q));  // (not over a lake)
}
// ---------------- landforms (round 2) ----------------
// The slow fields the landforms read (climate at sea level, sea nearby, uplift, volcanism, age, karst rock), on a
// 128-block grid of cached nodes, blended.
static RockColumn rockColumn(const Gen& g, int x, int z);
struct FormNode { float T, M, sea, upl, volc, age, karst; };
static FormNode formNode(const Gen& g, int gx, int gz) {
    struct Slot { int gx = INT32_MIN, gz = 0; uint32_t key = 0; FormNode n; };
    static thread_local Slot cache[1024];
    Slot& sl = cache[(ghash(gx, gz, 91) >> 8) & 1023];
    if (sl.gx == gx && sl.gz == gz && sl.key == g.key()) return sl.n;
    float x = gx * 128.0f, z = gz * 128.0f;
    FormNode n{};
    climateAt(g, x, z, 60, n.T, n.M);
    wetAt(g, x, z, &n.sea);
    n.upl = g.tect(x, z).uplift; n.volc = volcAt(g, x, z); n.age = ageAt(g, x, z);
    n.karst = rockColumn(g, (int)x, (int)z).province == 2 ? 1.0f : 0.0f;
    sl.gx = gx; sl.gz = gz; sl.key = g.key(); sl.n = n;
    return n;
}
static FormNode formAt(const Gen& g, float x, float z) {
    float fx = x / 128.0f, fz = z / 128.0f;
    int ix = (int)std::floor(fx), iz = (int)std::floor(fz);
    fx -= ix; fz -= iz;
    FormNode a = formNode(g, ix, iz), b = formNode(g, ix + 1, iz), c = formNode(g, ix, iz + 1), d = formNode(g, ix + 1, iz + 1);
    auto L = [&](float FormNode::*m) { return lerpf(lerpf(a.*m, b.*m, fx), lerpf(c.*m, d.*m, fx), fz); };
    return {L(&FormNode::T), L(&FormNode::M), L(&FormNode::sea), L(&FormNode::upl), L(&FormNode::volc), L(&FormNode::age), L(&FormNode::karst)};
}
// Ice-carved country (0..1): the cold lands, and districts of once-cold land the ice left long ago.
static float glacAt(const Gen& g, const FormNode& f, float x, float z) {
    float cold = smoothstepf(0.34f, 0.18f, f.T);
    float relic = smoothstepf(0.6f, 0.7f, vnoise(x / 9000.0f, z / 9000.0f, g.seed + 3301)) * smoothstepf(0.52f, 0.4f, f.T);
    return std::max(cold, relic);
}
static float dryAt(const FormNode& f) { return smoothstepf(0.6f, 0.7f, f.T) * smoothstepf(0.34f, 0.22f, f.M); }
// the prevailing wind's direction over a region (for dunes and yardangs): unit vector
static void windDir(const Gen& g, float x, float z, float& ux, float& uz) {
    float a = vnoise(x / 30000.0f, z / 30000.0f, g.seed + 3302) * 6.2832f * 1.5f;
    ux = std::cos(a); uz = std::sin(a);
}
enum FormKind : uint8_t {
    FK_NONE, FK_ESKER, FK_MORAINE, FK_DRUMLIN, FK_DUNE, FK_YARDANG, FK_SLOT, FK_FAN, FK_CINDER, FK_TUFF, FK_DOME, FK_NECK,
    FK_COLUMNS, FK_RAISED, FK_STACK, FK_BLUEHOLE, FK_TIANKENG, FK_CIRQUE, FK_ABYSS, FK_SEACANYON
};
static const char* const FORM_NAMES[] = {"", "esker", "moraine", "drumlin field", "dunes", "yardangs", "slot canyon", "alluvial fan",
    "cinder cone", "tuff ring", "lava dome", "volcanic neck", "basalt causeway", "raised beach", "sea stacks", "blue hole",
    "giant sinkhole", "cirque", "abyssal plain", "submarine canyon"};

// Small ponds in their own basins: kettles in ice-left lowland, maars (explosion craters with a tuff rim) in
// volcanic fields, cenotes (water at the foot of a sheer limestone shaft) in warm karst. One chance per 128-block
// cell; the water stands a step under the lowest point of the rim.
struct Pond { bool on; uint8_t kind; float x, z, r, level, depth; };  // kind 1 kettle, 2 maar, 3 cenote, 4 a little pond
static constexpr float POND_C = 128;
static Pond pondCell(const Gen& g, int i, int j) {
    struct Slot { int i = INT32_MIN, j = 0; uint32_t key = 0; Pond p; };
    static thread_local Slot cache[256];
    Slot& sl = cache[(ghash(i, j, 93) >> 8) & 255];
    if (sl.i == i && sl.j == j && sl.key == g.key()) return sl.p;
    Pond p{};
    p.x = (i + 0.25f + 0.5f * rnd(i, j, g.seed + 3311)) * POND_C; p.z = (j + 0.25f + 0.5f * rnd(i, j, g.seed + 3312)) * POND_C;
    float lb = g.landBase(p.x, p.z);
    if (lb > SEA + 4) {
        FormNode f = formAt(g, p.x, p.z);
        float r = rnd(i, j, g.seed + 3313), gl = glacAt(g, f, p.x, p.z);
        if (gl > 0.35f && lb < 260 && r < 0.4f * gl) { p.kind = 1; p.r = 5 + 9 * rnd(i, j, g.seed + 3314); p.depth = 3 + 3 * rnd(i, j, g.seed + 3315); }
        else if (f.volc > 0.5f && r < 0.1f * f.volc) { p.kind = 2; p.r = 22 + 22 * rnd(i, j, g.seed + 3314); p.depth = 8 + 10 * rnd(i, j, g.seed + 3315); }
        else if (f.karst > 0.5f && f.T > 0.55f && f.M > 0.4f && r < 0.1f) { p.kind = 3; p.r = 4 + 5 * rnd(i, j, g.seed + 3314); p.depth = 14 + 14 * rnd(i, j, g.seed + 3315); }
        else if (f.M > 0.3f && lb < 320 && r < 0.45f * f.M) { p.kind = 4; p.r = 3 + 4 * rnd(i, j, g.seed + 3314); p.depth = 1.5f + 2 * rnd(i, j, g.seed + 3315); }  // a little pond in a hollow
        if (p.kind) {
            float c = landAt(g, p.x, p.z), rim = c;
            for (int k = 0; k < 8; k++) rim = std::min(rim, landAt(g, p.x + std::cos(k * 0.785f) * p.r * 1.4f, p.z + std::sin(k * 0.785f) * p.r * 1.4f));
            p.level = p.kind == 3 ? std::floor(c) - 9 : std::floor(rim) - (p.kind == 2 ? 3 : 1);
            p.on = p.level > SEA + 2 && c - rim < (p.kind == 4 ? 3 : 25);
        }
    }
    sl.i = i; sl.j = j; sl.key = g.key(); sl.p = p;
    return p;
}
// how far into a pond's basin (< 1 under its water), and the pond
static float pondReach(const Gen& g, float x, float z, Pond& out) {
    int ci = (int)std::floor(x / POND_C), cj = (int)std::floor(z / POND_C);
    float best = 1e9f;
    for (int j = cj - 1; j <= cj + 1; j++)
        for (int i = ci - 1; i <= ci + 1; i++) {
            Pond p = pondCell(g, i, j);
            if (!p.on) continue;
            float dx = x - p.x, dz = z - p.z;
            if (std::fabs(dx) > p.r * 2.2f || std::fabs(dz) > p.r * 2.2f) continue;
            float q = (std::sqrt(dx * dx + dz * dz) + (vnoise(x / 5.0f, z / 5.0f, g.seed + 3316) - 0.5f) * p.r * 0.35f) / p.r;
            if (q < best) { best = q; out = p; }
        }
    return best;
}
// Cirques: on high cold ground, bowls the ice plucked out of the mountainside (a steep headwall round a flat floor,
// a tarn in it); where several bite into one peak it is left as a sharp horn between them. 320-block cells.
struct Cirque { bool on; float x, z, R, floorY; };
static Cirque cirqueCell(const Gen& g, int i, int j) {
    struct Slot { int i = INT32_MIN, j = 0; uint32_t key = 0; Cirque c; };
    static thread_local Slot cache[64];
    Slot& sl = cache[(ghash(i, j, 95) >> 8) & 63];
    if (sl.i == i && sl.j == j && sl.key == g.key()) return sl.c;
    Cirque c{};
    c.x = (i + 0.2f + 0.6f * rnd(i, j, g.seed + 3321)) * 320; c.z = (j + 0.2f + 0.6f * rnd(i, j, g.seed + 3322)) * 320;
    FormNode f = formAt(g, c.x, c.z);
    if (glacAt(g, f, c.x, c.z) > 0.3f && f.upl > 0.15f && rnd(i, j, g.seed + 3323) < 0.75f) {
        float top = landAt(g, c.x, c.z);
        if (top > 260) {
            c.R = 50 + 45 * rnd(i, j, g.seed + 3324);
            c.floorY = std::floor(top - 30 - 45 * rnd(i, j, g.seed + 3325));
            c.on = true;
        }
    }
    sl.i = i; sl.j = j; sl.key = g.key(); sl.c = c;
    return c;
}
// a cirque's bowl over a point: the most the ground can be here (1e9 none), and the tarn's level if under it
static float cirqueCut(const Gen& g, float x, float z, float& tarn) {
    tarn = -1e9f;
    int ci = (int)std::floor(x / 320), cj = (int)std::floor(z / 320);
    float cap = 1e9f;
    for (int j = cj - 1; j <= cj + 1; j++)
        for (int i = ci - 1; i <= ci + 1; i++) {
            Cirque c = cirqueCell(g, i, j);
            if (!c.on) continue;
            float dx = x - c.x, dz = z - c.z;
            if (std::fabs(dx) > c.R * 1.6f || std::fabs(dz) > c.R * 1.6f) continue;
            float a = std::atan2(dz, dx);
            float q = std::sqrt(dx * dx + dz * dz) / (c.R * (0.85f + 0.3f * vnoise(std::cos(a) * 1.5f + i * 3.1f, std::sin(a) * 1.5f + j * 1.7f, g.seed + 3326)));
            if (q > 1.5f) continue;
            cap = std::min(cap, c.floorY + 320 * std::pow(std::max(0.0f, q - 0.4f) / 1.1f, 2.0f) + (vnoise(x / 7.0f, z / 7.0f, g.seed + 3327) - 0.5f) * 3);
            if (q < 0.3f) { cap = std::min(cap, c.floorY - 1 - 4 * (1 - q / 0.3f)); tarn = std::max(tarn, c.floorY); }
        }
    return cap;
}

struct FormSlot { int x = INT32_MIN, z = 0; uint32_t key = 0; uint8_t k = 0; };
static thread_local FormSlot tlFormKind[4096];
// The landforms on the base land (before lakes, rivers and the hummocks): ice-carved, desert, volcanic, coastal and
// sea-floor forms. kind (if not null) gets the form here, for the ground cover.
static float formsAdd(const Gen& g, float x, float z, float base, float relief, uint8_t* kind) {
    uint8_t fk = FK_NONE;
    FormNode f = formAt(g, x, z);
    const uint32_t S = g.seed;
    if (base > SEA + 2) {
        float gl = glacAt(g, f, x, z);
        if (gl > 0.25f && base < SEA + 260) {
            float low = smoothstepf(SEA + 260, SEA + 120, base) * smoothstepf(0.25f, 0.45f, gl);
            // drumlins: swarms of low streamlined hills all pointing the way the ice went
            float df = smoothstepf(0.5f, 0.62f, vnoise(x / 3000.0f, z / 3000.0f, S + 3331)) * low;
            if (df > 0) {
                float a = vnoise(x / 20000.0f, z / 20000.0f, S + 3332) * 6.2832f, ca = std::cos(a), sa = std::sin(a);
                float u = x * ca + z * sa, v = -x * sa + z * ca;
                int cu = (int)std::floor(u / 95), cv = (int)std::floor(v / 48);
                float add = 0;
                for (int jv = cv - 1; jv <= cv + 1; jv++)
                    for (int iu = cu - 1; iu <= cu + 1; iu++) {
                        if (rnd(iu, jv, S + 3333) > 0.7f) continue;
                        float pu = (iu + 0.2f + 0.6f * rnd(iu, jv, S + 3334)) * 95, pv = (jv + 0.25f + 0.5f * rnd(iu, jv, S + 3335)) * 48;
                        float L = 30 + 18 * rnd(iu, jv, S + 3336), W = 10 + 7 * rnd(iu, jv, S + 3337), H = 5 + 7 * rnd(iu, jv, S + 3338);
                        float du = (u - pu) / L, dv = (v - pv) / W;
                        du *= du < 0 ? 0.8f : 1.15f;  // (blunt up-ice end, tapering tail)
                        float q = du * du + dv * dv;
                        if (q < 1) add = std::max(add, H * (1 - q) * (1 - q));
                    }
                if (add > 0.5f) { base += add * df; fk = FK_DRUMLIN; }
            }
            // eskers: long snaking gravel ridges left by rivers that ran under the ice
            float ed = smoothstepf(0.45f, 0.6f, vnoise(x / 4000.0f + 5.5f, z / 4000.0f, S + 3341)) * low;
            if (ed > 0) {
                float wx = x + (fbm(x / 300.0f, z / 300.0f, S + 3342, 2) - 0.5f) * 220, wz = z + (fbm(x / 300.0f + 3.3f, z / 300.0f, S + 3343, 2) - 0.5f) * 220;
                float n = std::fabs(fbm(wx / 1500.0f, wz / 1500.0f, S + 3344, 2) - 0.5f);
                float r = smoothstepf(0.006f, 0.0f, n);
                if (r > 0) { base += r * r * (5 + 5 * vnoise(x / 200.0f, z / 200.0f, S + 3345)) * ed; if (r > 0.3f) fk = FK_ESKER; }
            }
            // moraines: broad lumpy ridges of rubble where the ice front stood, in arcs across the valleys
            float md = smoothstepf(0.4f, 0.55f, vnoise(x / 5000.0f - 2.2f, z / 5000.0f, S + 3346)) * smoothstepf(0.25f, 0.4f, gl);
            if (md > 0) {
                float wx = x + (fbm(x / 600.0f, z / 600.0f, S + 3347, 2) - 0.5f) * 500;
                float n = std::fabs(fbm(wx / 2600.0f, z / 2600.0f, S + 3348, 2) - 0.5f);
                float r = smoothstepf(0.012f, 0.0f, n);
                if (r > 0) { base += r * (6 + 10 * fbm(x / 40.0f, z / 40.0f, S + 3349, 2)) * md; if (r > 0.35f) fk = FK_MORAINE; }
            }
        }
        float dr = dryAt(f);
        if (dr > 0.3f && base < SEA + 260 && relief < 90) {
            float ux, uz; windDir(g, x, z, ux, uz);
            float u = x * ux + z * uz, v = -x * uz + z * ux;
            float erg = smoothstepf(0.45f, 0.53f, vnoise(x / 5000.0f, z / 5000.0f, S + 3351)) * smoothstepf(0.2f, 0.45f, dr) * smoothstepf(90, 30, relief) * smoothstepf(SEA + 260, SEA + 190, base);
            if (erg > 0) {
                // dunes, by how the wind blows and how much sand there is: crescents on thin sand under one wind,
                // long ridges along the wind, dune seas of ridges across it, stars where the wind swings round
                float ty = vnoise(x / 7000.0f + 1.1f, z / 7000.0f, S + 3352), add = 0;
                if (ty < 0.32f) {
                    int cu = (int)std::floor(u / 90), cv = (int)std::floor(v / 90);
                    for (int jv = cv - 1; jv <= cv + 1; jv++)
                        for (int iu = cu - 1; iu <= cu + 1; iu++) {
                            if (rnd(iu, jv, S + 3353) > 0.6f) continue;
                            float pu = (iu + rnd(iu, jv, S + 3354)) * 90, pv = (jv + rnd(iu, jv, S + 3355)) * 90;
                            float R = 14 + 14 * rnd(iu, jv, S + 3356), H = 5 + 8 * rnd(iu, jv, S + 3357);
                            float du = u - pu, dv = v - pv;
                            float hump = 1 - (du * du * 1.4f + dv * dv) / (R * R);
                            if (hump <= 0) continue;
                            float su = du - R * 0.55f, scoop = std::sqrt(su * su + dv * dv * 0.8f) / (R * 0.8f);
                            add = std::max(add, H * hump * smoothstepf(0.75f, 1.05f, scoop));
                        }
                } else if (ty < 0.6f) {
                    float r = 1 - std::fabs(2 * fbm(v / 75.0f + 3.1f, u / 900.0f, S + 3358, 2) - 1);
                    add = (10 + 18 * vnoise(x / 3000.0f, z / 3000.0f, S + 3359)) * r * r * r;
                } else if (ty < 0.84f) {
                    float lam = 60 + 50 * vnoise(x / 4000.0f, z / 4000.0f, S + 3360);
                    float s = u / lam + 0.6f * fbm(v / 220.0f, u / 500.0f, S + 3361, 2);
                    s -= std::floor(s);
                    float prof = s < 0.75f ? s / 0.75f : (1 - s) / 0.25f;  // (a long gentle windward slope, a steep slip face)
                    add = (8 + 14 * fbm(x / 400.0f, z / 400.0f, S + 3362, 2)) * prof * prof * (3 - 2 * prof);
                } else {
                    int ci = (int)std::floor(x / 230), cj = (int)std::floor(z / 230);
                    for (int j = cj - 1; j <= cj + 1; j++)
                        for (int i = ci - 1; i <= ci + 1; i++) {
                            float px = (i + 0.25f + 0.5f * rnd(i, j, S + 3363)) * 230, pz = (j + 0.25f + 0.5f * rnd(i, j, S + 3364)) * 230;
                            float R = 70 + 45 * rnd(i, j, S + 3365), H = 25 + 40 * rnd(i, j, S + 3366);
                            float dx = x - px, dz = z - pz, d = std::sqrt(dx * dx + dz * dz);
                            if (d >= R) continue;
                            float arms = 0.6f + 0.4f * std::cos(3 * std::atan2(dz, dx) + rnd(i, j, S + 3367) * 6.28f + d / 30.0f);
                            add = std::max(add, H * std::pow(1 - d / R, 1.6f) * arms);
                        }
                }
                if (add * erg > 1) { base += add * erg; fk = FK_DUNE; }
            } else {
                // yardangs: rows of wind-carved ridges in bare soft rock, all lined up with the wind
                float yd = smoothstepf(0.62f, 0.7f, vnoise(x / 4000.0f + 7.7f, z / 4000.0f, S + 3368)) * smoothstepf(0.4f, 0.7f, dr);
                if (yd > 0) {
                    float r = 1 - std::fabs(2 * fbm(v / 22.0f, u / 260.0f, S + 3369, 2) - 1);
                    float add = 12 * smoothstepf(0.55f, 0.95f, r) * yd;
                    if (add > 1) { base += add; fk = FK_YARDANG; }
                }
            }
            // slot canyons: deep cracks a few blocks wide wandering through the high desert rock
            if (base > SEA + 30 && fk != FK_DUNE) {
                float sd = smoothstepf(0.6f, 0.66f, vnoise(x / 3000.0f + 4.4f, z / 3000.0f, S + 3371)) * smoothstepf(0.35f, 0.6f, dr);
                if (sd > 0) {
                    float wx = x + (fbm(x / 120.0f, z / 120.0f, S + 3372, 2) - 0.5f) * 60, wz = z + (fbm(x / 120.0f + 6.1f, z / 120.0f, S + 3373, 2) - 0.5f) * 60;
                    float n = std::fabs(fbm(wx / 900.0f, wz / 900.0f, S + 3374, 2) - 0.5f);
                    if (n < 0.0035f * sd) { base -= 22 + 22 * vnoise(x / 150.0f, z / 150.0f, S + 3375); fk = FK_SLOT; }
                }
            }
        }
        // alluvial fans: cones of gravel spread where the streams leave the mountain front, in dry country
        if (f.M < 0.5f) {
            int ci = (int)std::floor(x / 500), cj = (int)std::floor(z / 500);
            for (int j = cj - 1; j <= cj + 1; j++)
                for (int i = ci - 1; i <= ci + 1; i++) {
                    if (rnd(i, j, S + 3381) > 0.5f) continue;
                    float px = (i + rnd(i, j, S + 3382)) * 500, pz = (j + rnd(i, j, S + 3383)) * 500;
                    float R = 110 + 110 * rnd(i, j, S + 3384), d = std::hypot(x - px, z - pz) / R;
                    if (d >= 1) continue;
                    FormNode fc = formAt(g, px, pz);  // (decided at the apex, so a fan is whole)
                    if (fc.upl < 0.02f || fc.upl > 0.25f) continue;
                    float add = (14 + 16 * rnd(i, j, S + 3385)) * std::pow(1 - d, 1.5f) * smoothstepf(0.45f, 0.3f, fc.M);
                    if (add > 1) { base += add; if (add > 2) fk = FK_FAN; }
                }
        }
        // volcanic fields: cinder cones, tuff rings, lava domes and rows of cones along a fissure
        if (f.volc > 0.36f) {
            int ci = (int)std::floor(x / 360), cj = (int)std::floor(z / 360);
            for (int j = cj - 1; j <= cj + 1; j++)
                for (int i = ci - 1; i <= ci + 1; i++) {
                    float pr = rnd(i, j, S + 3391);
                    if (pr > 0.55f) continue;
                    float px = (i + 0.2f + 0.6f * rnd(i, j, S + 3392)) * 360, pz = (j + 0.2f + 0.6f * rnd(i, j, S + 3393)) * 360;
                    if (std::fabs(x - px) > 260 || std::fabs(z - pz) > 260) continue;
                    if (pr > 0.55f * smoothstepf(0.42f, 0.7f, formAt(g, px, pz).volc)) continue;  // (decided at the vent, so a cone is whole)
                    float t = rnd(i, j, S + 3394);
                    auto cone = [&](float cx, float cz, float R, float H) {
                        float d = std::hypot(x - cx, z - cz) / R;
                        if (d >= 1) return;
                        float hh = H * (1 - d);
                        if (d < 0.25f) hh = H * 0.75f - H * 0.3f * (1 - d / 0.25f);  // (the crater at the top)
                        if (hh > 1) { base += hh; fk = FK_CINDER; }
                    };
                    if (t < 0.4f) cone(px, pz, 35 + 30 * rnd(i, j, S + 3395), 20 + 28 * rnd(i, j, S + 3396));
                    else if (t < 0.55f) {  // tuff ring: a wide low rim round a flat floor
                        float R = 40 + 30 * rnd(i, j, S + 3395), d = std::hypot(x - px, z - pz) / R;
                        if (d < 1.4f) {
                            float rim = (6 + 5 * rnd(i, j, S + 3396)) * std::exp(-(d - 0.85f) * (d - 0.85f) * 40);
                            base += rim - (d < 0.8f ? 2.5f : 0);
                            if (rim > 1) fk = FK_TUFF;
                        }
                    } else if (t < 0.75f) {  // lava dome: a steep rounded heap of stiff lava
                        float R = 30 + 25 * rnd(i, j, S + 3395), d = std::hypot(x - px, z - pz) / R;
                        if (d < 1) { base += (25 + 25 * rnd(i, j, S + 3396)) * std::sqrt(1 - d * d) * (0.9f + 0.2f * vnoise(x / 6.0f, z / 6.0f, S + 3397)); fk = FK_DOME; }
                    } else {  // a row of small cones along a fissure
                        float a = rnd(i, j, S + 3395) * 3.1416f;
                        int n = 3 + (int)(3 * rnd(i, j, S + 3396));
                        for (int k = 0; k < n; k++) {
                            float off = (k - (n - 1) * 0.5f) * 38;
                            cone(px + std::cos(a) * off, pz + std::sin(a) * off, 16 + 10 * rnd(i + k, j, S + 3398), 8 + 10 * rnd(i, j + k, S + 3399));
                        }
                    }
                }
        }
        // volcanic necks: the hard plug of an old volcano, left standing alone when the cone wore away
        if (f.volc > 0.25f && f.age > 0.4f) {
            int ci = (int)std::floor(x / 1200), cj = (int)std::floor(z / 1200);
            for (int j = cj - 1; j <= cj + 1; j++)
                for (int i = ci - 1; i <= ci + 1; i++) {
                    if (rnd(i, j, S + 3401) > 0.45f) continue;
                    float px = (i + 0.2f + 0.6f * rnd(i, j, S + 3402)) * 1200, pz = (j + 0.2f + 0.6f * rnd(i, j, S + 3403)) * 1200;
                    float R = 14 + 12 * rnd(i, j, S + 3404), d = std::hypot(x - px, z - pz) + (vnoise(x / 5.0f, z / 5.0f, S + 3405) - 0.5f) * 5;
                    if (d < R * 1.6f) {
                        FormNode fc = formAt(g, px, pz);
                        if (fc.volc < 0.3f || fc.age < 0.45f) continue;
                        float H = 70 + 80 * rnd(i, j, S + 3406);
                        base += H * smoothstepf(R, R * 0.75f, d) + H * 0.12f * smoothstepf(R * 1.6f, R, d);  // (with a skirt of rubble)
                        if (d < R) fk = FK_NECK;
                    }
                }
        }
        // raised beaches: where the coast has risen, an old beach stands as a level bench above the sea
        if (base < SEA + 45 && f.sea > 0.25f) {
            float bench = SEA + 7 + 7 * vnoise(x / 2500.0f, z / 2500.0f, S + 3411);
            float w = smoothstepf(6, 1.5f, std::fabs(base - bench)) * smoothstepf(0.55f, 0.65f, vnoise(x / 1800.0f, z / 1800.0f, S + 3412))
                    * smoothstepf(0.25f, 0.4f, f.sea) * std::max(smoothstepf(0.03f, 0.1f, f.upl), smoothstepf(0.4f, 0.3f, f.age));
            if (w > 0) { base = lerpf(base, bench, 0.85f * w); if (w > 0.5f) fk = FK_RAISED; }
        }
    }
    // the sea: stacks off rocky shores, basalt causeways, blue holes, submarine canyons down the slope, abyssal hills
    if (base <= SEA + 8 && base > -20) {
        if (f.volc > 0.4f && base > -6 && smoothstepf(0.55f, 0.62f, vnoise(x / 1500.0f, z / 1500.0f, S + 3421)) > 0) {
            // columnar basalt stepping out into the sea, a hexagon at a time
            const float HX = 2.6f;
            float qx = x / (HX * 1.5f), qz = (z - (((int)std::floor(qx)) & 1) * HX * 0.866f) / (HX * 1.732f);
            int hi = (int)std::floor(qx), hj = (int)std::floor(qz);
            float top = SEA - 2 + std::floor(6 * rnd(hi, hj, S + 3422)) + std::max(0.0f, base - SEA) * 0.5f;
            base = top; fk = FK_COLUMNS;
        } else if (base < SEA && f.sea > 0.2f && smoothstepf(0.5f, 0.6f, vnoise(x / 2000.0f, z / 2000.0f, S + 3423)) > 0) {
            int ci = (int)std::floor(x / 34), cj = (int)std::floor(z / 34);
            for (int j = cj - 1; j <= cj + 1; j++)
                for (int i = ci - 1; i <= ci + 1; i++) {
                    if (rnd(i, j, S + 3424) > 0.3f) continue;
                    float px = (i + rnd(i, j, S + 3425)) * 34, pz = (j + rnd(i, j, S + 3426)) * 34;
                    float R = 3 + 4 * rnd(i, j, S + 3427), d = std::hypot(x - px, z - pz) + (vnoise(x / 2.5f, z / 2.5f, S + 3428) - 0.5f) * 2;
                    if (d < R && g.landBase(px, pz) > -16) { base = std::max(base, SEA + 6 + 22 * rnd(i, j, S + 3429) - (d > R - 1 ? 2 : 0)); fk = FK_STACK; }
                }
        }
        if (base < -2 && base > -30) {
            int ci = (int)std::floor(x / 1600), cj = (int)std::floor(z / 1600);
            if (rnd(ci, cj, S + 3431) < 0.55f) {
                float px = (ci + 0.2f + 0.6f * rnd(ci, cj, S + 3432)) * 1600, pz = (cj + 0.2f + 0.6f * rnd(ci, cj, S + 3433)) * 1600;
                float R = 22 + 30 * rnd(ci, cj, S + 3434), d = std::hypot(x - px, z - pz) + (vnoise(x / 6.0f, z / 6.0f, S + 3435) - 0.5f) * 4;
                if (d < R && formAt(g, px, pz).T > 0.55f && g.landBase(px, pz) > -30) { base = lerpf(base, -95 - 45 * rnd(ci, cj, S + 3436), smoothstepf(R, R - 5, d)); fk = FK_BLUEHOLE; }
            }
        }
    }
    if (base < -25 && base > -400 && tlLodCell < 128) {
        float wx = x + (fbm(x / 500.0f, z / 500.0f, S + 3441, 2) - 0.5f) * 400, wz = z + (fbm(x / 500.0f + 4.4f, z / 500.0f, S + 3446, 2) - 0.5f) * 400;
        float n = std::fabs(fbm(wx / 1200.0f, wz / 1200.0f, S + 3442, 2) - 0.5f);
        float c = smoothstepf(0.02f, 0.004f, n);
        if (c > 0) {
            float l0 = g.landBase(x, z), gx = g.landBase(x + 24, z) - l0, gz = g.landBase(x, z + 24) - l0;
            c *= smoothstepf(-25, -60, base) * smoothstepf(-400, -250, base) * smoothstepf(0.15f, 0.4f, std::sqrt(gx * gx + gz * gz) / 24);
        }
        if (c > 0) { base -= c * (35 + 55 * vnoise(x / 900.0f, z / 900.0f, S + 3443)); if (c > 0.4f) fk = FK_SEACANYON; }
    }
    if (base < -160) {
        float a = vnoise(x / 40000.0f, z / 40000.0f, S + 3444) * 6.2832f, u = x * std::cos(a) + z * std::sin(a), v = -x * std::sin(a) + z * std::cos(a);
        base += (fbm(u / 220.0f, v / 900.0f, S + 3445, 2) - 0.5f) * 24 * smoothstepf(-160, -260, base);
        fk = FK_ABYSS;
    }
    // giant sinkholes (tiankeng): very rare, in wet karst, a sheer shaft a hundred blocks and more across, with a
    // forest growing on its floor far below
    if (base > SEA + 20) {
        int ci = (int)std::floor(x / 5000), cj = (int)std::floor(z / 5000);
        if (rnd(ci, cj, S + 3451) < 0.6f) {
            float px = (ci + 0.25f + 0.5f * rnd(ci, cj, S + 3452)) * 5000, pz = (cj + 0.25f + 0.5f * rnd(ci, cj, S + 3453)) * 5000;
            float R = 60 + 70 * rnd(ci, cj, S + 3454), d = std::hypot(x - px, z - pz) + (fbm(x / 25.0f, z / 25.0f, S + 3455, 2) - 0.5f) * 18;
            FormNode fc;
            if (d < R + 6 && (fc = formAt(g, px, pz)).karst > 0.5f && fc.M > 0.4f && g.landBase(px, pz) > SEA + 20) {
                float floorY = std::max((float)SEA + 8, base - 160 - 120 * rnd(ci, cj, S + 3456)) + (fbm(x / 30.0f, z / 30.0f, S + 3457, 2) - 0.5f) * 10;
                base = lerpf(base, floorY, smoothstepf(R + 6, R, d));
                if (d < R) fk = FK_TIANKENG;
            }
        }
    }
    if (kind) *kind = fk;
    if (x == std::floor(x) && z == std::floor(z)) {  // (the form at whole-block columns, for the ground cover: see formKindAt)
        int xi = (int)x, zi = (int)z;
        FormSlot& s = tlFormKind[(((uint32_t)xi & 63) << 6) | ((uint32_t)zi & 63)];
        s.x = xi; s.z = zi; s.key = g.key(); s.k = fk;
    }
    return base;
}
float Gen::height0(float x, float z) const {
    float relief;
    float base = landAt(*this, x, z, &relief);
    if (base > 900) base = 900 + (base - 900) * 0.4f;  // (summits and spires stay under about +960)
    Lake lk;
    float q = lakeReach(*this, x, z, lk);
    // canyon country (rare): a broad tableland lifted on old ground; the streams keep their level and cut down
    // through it (see the gorge below)
    float plateau = canyonLift(*this, x, z, base, q);
    base += plateau;
    base = tablelandAt(*this, x, z, base, q);
    base = formsAdd(*this, x, z, base, relief, nullptr);
    if (base > SEA + 2 && tlLodCell < 8) {  // (far terrain in coarse cells can't show them: skip the cost)
        // hummocks: knee-high lumps and hollows over much of the land, in patches (none on the factory flats), so
        // open ground isn't a smooth sheet
        float patch = smoothstepf(0.35f, 0.65f, vnoise(x / 260.0f + 3.3f, z / 260.0f, seed + 1601));
        float fl = flatsAt(*this, x, z, plainsAt(*this, x, z));
        float amp = (0.5f + 1.6f * patch) * (1 - 0.9f * fl);
        if (amp > 0.05f) {
            float hx = x * 0.83f + z * 0.56f, hz = -x * 0.56f + z * 0.83f;
            base += (fbm(hx / 8.0f, hz / 10.0f, seed + 1603, 2) - 0.5f) * 2 * amp + (vnoise(x / 3.0f, z / 3.0f, seed + 1605) - 0.5f) * 0.5f * amp
                  + (fbm(hx / 45.0f, hz / 60.0f, seed + 1606, 2) - 0.5f) * 5 * amp;  // (and broader swells and dips)
        }
    }
    if (q < 1.2f) {
        // the bowl under the water, a lip of ground at the level around it so the water stays put
        // (ground above the shore slopes down to it over the lip, rather than dropping in a wall at the waterline)
        base = lerpf(base, std::min(base, lk.level + 1.0f), smoothstepf(1.2f, 0.88f, q));
        if (q < 0.85f) base = std::min(base, lk.level - 1 - lk.depth * smoothstepf(0.85f, 0.15f, q));
        else base = std::max(base, lk.level + 1.0f);
    }
    River r = river(x, z);
    // the valley: its width grows with the river (a creek runs in a small gully, a big river in a broad vale)
    float vsz = smoothstepf(0.8f, 9.0f, r.hw);
    float vw = 6 + r.hw * 3 + (relief * 0.6f + 20) * vsz;
    vw *= 0.65f + 0.7f * fbm(x / 110.0f, z / 110.0f, seed + 352, 2);  // (the valley opens and pinches)
    // ice-carved valleys in the mountains: broad and U-shaped, a flat floor between steep walls
    FormNode fn = formAt(*this, x, z);
    float uv = glacAt(*this, fn, x, z) * smoothstepf(SEA + 120, SEA + 320, base) * smoothstepf(1.0f, 3.0f, r.hw);
    vw *= 1 + 1.6f * uv;
    // canyons: inside a canyon plateau every stream has cut a gorge with stepped walls; it narrows to a box
    // head where the creek starts
    float cW = plateau > 1 ? (20 + plateau * 1.1f) * smoothstepf(0.5f, 2.0f, r.hw) : 0;
    if (r.d > r.hw + std::max(vw + 10, cW)) return base;
    float lvl = r.level, d = r.d, hw = r.hw;
    if (r.damH > 0 && r.fallD < 0) lvl -= r.damX;  // (behind a landslide dam the valley floods: shaped to the old river, under the lake)
    float damW = 0, mound = 0;
    if (r.damH > 0 && r.fallD > -4 && r.fallD < 16 + hw * 2 && d < hw + 34 && base > SEA) {  // the dam: a hummocky heap of rubble
        float Ld = 12 + hw * 2, q = clampf(r.fallD / Ld, 0, 1);
        mound = r.level + r.damH + 2 - 6 * (2 * q - 1) * (2 * q - 1) + (fbm(x / 7.0f, z / 7.0f, seed + 3604, 2) - 0.5f) * 4;
        mound = std::max(mound, base);
        damW = smoothstepf(-4, 1, r.fallD) * smoothstepf(Ld + 4, Ld - 1, r.fallD) * smoothstepf(hw + 34, hw + 22, d);
    }
    auto damUp = [&](float hv) { return damW > 0 ? lerpf(hv, mound, damW) : hv; };
    // a creek in the hills runs in a shallow swale near the surface, not a deep slot cut down to the level of the
    // big rivers (it drops to them where it joins); its water shows where the ground dips to its level
    // (streams up to about 8 wide too: high above the valley's level they'd otherwise saw a deep dry slot down
    // toward it, a dark line wandering over the uplands)
    if (hw < 4.0f && base > lvl) lvl = std::max(lvl, base - (1.5f + 2.5f * hw) * (0.7f + 0.6f * fbm(x / 60.0f, z / 60.0f, seed + 359, 2)));
    // deltas: where a big river meets a calm sea it builds a fan of low wet land, cut by branching channels
    if (hw >= 4 && base > SEA - 16 && base < SEA + 3 && d > hw && d < hw * 14) {
        float w = smoothstepf(hw * 14, hw * 3, d) * smoothstepf(SEA - 16, SEA - 7, base) * smoothstepf(0.4f, 0.55f, vnoise(x / 3000.0f, z / 3000.0f, seed + 3461));
        if (w > 0) {
            float wx = x + (fbm(x / 60.0f, z / 60.0f, seed + 3462, 2) - 0.5f) * 50;
            float ch = std::fabs(fbm(wx / 110.0f, z / 110.0f, seed + 3463, 2) - 0.5f);
            float top = ch < 0.025f ? SEA - 2.0f : SEA + 0.6f + 1.4f * fbm(x / 30.0f, z / 30.0f, seed + 3464, 2);
            return lerpf(base, top, w);
        }
    }
    // out at sea a river only deepens (its bank would otherwise lift the sea floor into shallow streaks)
    if (base < SEA - 10) return base;  // (no river channels running on across the sea floor)
    if (base < SEA) return d < hw ? std::min(base, lerpf(base, lvl - 1.5f - (1 - d / hw) * 2.0f, r.strength)) : base;
    // the bed: deeper pools and shallow riffles, stones and bars
    float bed = lvl - 1.0f - (1 - d / hw) * 2.0f * (0.4f + 1.2f * fbm(x / 18.0f, z / 18.0f, seed + 353, 2))
              + (vnoise(x / 3.0f, z / 3.0f, seed + 354) - 0.5f) * 1.2f;
    // braided rivers: wide shallow gravel-bedded rivers off the mountains and the ice split round bars and islets
    float braid = smoothstepf(3.0f, 6.0f, hw) * std::max(glacAt(*this, fn, x, z), smoothstepf(0.04f, 0.2f, fn.upl)) *
                  smoothstepf(0.4f, 0.55f, vnoise(x / 2500.0f, z / 2500.0f, seed + 3465));
    if (braid > 0 && d < hw * 0.9f) {
        float al = -r.nz * x + r.nx * z, ac = r.nx * x + r.nz * z;
        if (fbm(al / 45.0f, ac / 9.0f, seed + 3466, 2) > 0.62f - 0.08f * braid) return damUp(lvl + 0.3f);
    }
    if (r.fallH > 0 && r.fallD >= 0 && r.fallD < 4 + hw * 2.5f && d < hw * 1.6f + 2)  // the plunge pool under a waterfall
        bed = std::min(bed, lvl - 2 - std::min(9.0f, r.fallH * 0.45f) * (1 - r.fallD / (4 + hw * 2.5f)) * (1 - d / (hw * 1.6f + 2)));
    if (d < hw || (r.fallH > 0 && r.fallD >= 0 && r.fallD < 4 + hw * 2.5f && d < hw * 1.6f + 2))
        return damUp(lerpf(base, std::min(bed, lvl - 0.6f), r.strength * smoothstepf(0.3f, 1.5f, hw)));  // (even a trickle cuts a bed)
    // the floodplain beside it is bumpy: hummocks, little levees, scattered rocks
    float bank = lvl + 0.6f + (fbm(x / 20.0f, z / 20.0f, seed + 5, 2) - 0.5f) * 2.2f
               + (vnoise(x / 6.0f, z / 6.0f, seed + 355) - 0.5f) * 1.2f + smoothstepf(hw + 4, hw, d) * 0.8f;
    // erosion: the valley widens where the river cuts through high ground (benches, not walls); toward its
    // source in the hills it fades out
    float t = std::max(smoothstepf(hw, hw + vw, d), 1 - r.strength);
    if (uv > 0) t = lerpf(t, smoothstepf(0.45f, 1.0f, t), uv);  // (the U: floor, then wall)
    t = std::max(t, 1 - smoothstepf(0.5f, 3.0f, hw));  // (a stream fading in or out takes its valley with it, not a wall)
    // rough valley sides: gullies and spurs down the slope, rocky ledges where it's steep and old
    float rough = fbm(x / 26.0f, z / 26.0f, seed + 356, 3) - 0.5f;
    t = clampf(t + rough * 0.45f * t * (1 - t) * 4, 0, 1);
    float h = lerpf(bank, base, t);
    // river terraces: in some valleys the old floodplains stand as steps up the sides
    if (hw >= 2 && h > lvl + 3 && vnoise(x / 1800.0f, z / 1800.0f, seed + 3467) > 0.55f) {
        float st = 4 + 3 * vnoise(x / 700.0f, z / 700.0f, seed + 3468), qq = (h - lvl) / st, kk = std::floor(qq);
        h = lvl + st * (kk + smoothstepf(0.65f, 1.0f, qq - kk));
    }
    // oxbow lakes: on the plains old loops cut off from a meandering river hold crescent ponds beside it
    if (hw >= 3 && d > hw + 5 && d < hw + 29 && plainsAt(*this, x, z) > 0.4f) {
        int ci = (int)std::floor(x / 70), cj = (int)std::floor(z / 70);
        for (int j = cj - 1; j <= cj + 1; j++)
            for (int i = ci - 1; i <= ci + 1; i++) {
                if (rnd(i, j, seed + 3471) > 0.35f) continue;
                float px = (i + rnd(i, j, seed + 3472)) * 70, pz = (j + rnd(i, j, seed + 3473)) * 70;
                float R = 11 + 8 * rnd(i, j, seed + 3474), dd = std::hypot(x - px, z - pz);
                float a = std::atan2(z - pz, x - px) - rnd(i, j, seed + 3475) * 6.2832f;
                a -= 6.2832f * std::floor(a / 6.2832f);
                if (std::fabs(dd - R) < 2.5f && a < 4.4f) h = std::min(h, lvl - 1.5f);
            }
    }
    float side = t * (1 - t) * 4 * std::max(0.0f, base - bank);  // (only on the slope, scaled by its drop)
    {   // (gullies of uneven spacing: warped, several scales, so the slope isn't combed)
        float wx = x + (vnoise(x / 23.0f, z / 23.0f, seed + 364) - 0.5f) * 14, wz = z + (vnoise(x / 23.0f + 7.7f, z / 23.0f, seed + 365) - 0.5f) * 14;
        h += (fbm(wx / 11.0f, wz / 11.0f, seed + 357, 3) - 0.5f) * std::min(5.0f, side * 0.14f);
    }
    if (cW > 0 && d < hw + cW) {
        // the gorge: cliffs and benches, ragged along the rim
        // the rim wanders at several scales (bays, buttresses, notches), the layers vary in thickness from place
        // to place, and fallen rock piles at the foot of each cliff
        float wob = (fbm(x / 140.0f, z / 140.0f, seed + 366, 2) - 0.5f) * 0.3f + (fbm(x / 30.0f, z / 30.0f, seed + 362, 3) - 0.5f) * 0.16f
                  + (vnoise(x / 9.0f + 2.3f, z / 11.0f, seed + 367) - 0.5f) * 0.05f;
        float sv = clampf((d - hw) / cW + wob, 0, 1);
        // the rock lies in beds: hard ones stand as cliffs, soft ones weather back to benches, at the same height
        // all along the gorge (so the ledges follow the contours, not the river), with fallen rock at each foot
        float H = (base - lvl - 1) * std::pow(sv, 0.8f);
        float T = 9 + 13 * fbm(x / 600.0f, z / 600.0f, seed + 368, 2);
        float u = H / T + (fbm(x / 250.0f, z / 250.0f, seed + 371, 2) - 0.5f) * 0.6f;
        u += (vnoise(u * 0.9f, 0.5f, seed + 372) - 0.5f) * 0.62f;  // (beds of uneven thickness: some steps tall, some short)
        float kk = std::floor(u), fr = u - kk;
        float cliff = lerpf(0.3f, 0.65f, vnoise(kk * 3.1f, 0.5f, seed + 369));  // (each bed its own hardness)
        // (risers of differing steepness: sheer in some beds, steep slopes of broken rock in others, so the walls
        // aren't rows of flat-faced prisms)
        float rw = lerpf(0.1f, 0.42f, vnoise(kk * 1.7f + 0.3f, x / 140.0f + z / 170.0f, seed + 373));
        float Hs = T * (kk + smoothstepf(cliff, cliff + rw, fr)) - (fbm(x / 250.0f, z / 250.0f, seed + 371, 2) - 0.5f) * 0.6f * T;
        float talus = smoothstepf(cliff, cliff - 0.25f, fr) * smoothstepf(0, 0.12f, fr) * fbm(x / 5.0f, z / 5.0f, seed + 370, 2) * 5;
        float wall = lvl + 1 + std::min(base - lvl - 1, std::max(0.0f, Hs + talus)) + (fbm(x / 8.0f, z / 8.0f, seed + 363, 2) - 0.5f) * 1.5f;
        h = std::min(h, wall);
    }
    return damUp(h);  // lower land beside the river floods to its level (see waterTop)
}

// The ground, with the small basins cut last so their water levels hold: ponds (kettles, maars, cenotes) and the
// cirques' bowls and tarns.
float Gen::height(float x, float z) const {
    float h = height0(x, z);
    float tarn, cap = cirqueCut(*this, x, z, tarn);
    if (cap < h) h = cap;
    Pond p;
    float q = pondReach(*this, x, z, p);
    if (q < 1.6f) {
        if (p.kind == 3) { if (q < 1) h = std::min(h, p.level - p.depth); }  // a cenote: sheer walls down to its pool
        else if (q < 1) h = std::min(h, p.level - 1 - p.depth * (1 - q * q));
        else {
            if (p.kind == 2) h += 6 * std::exp(-(q - 1.2f) * (q - 1.2f) * 25);  // a maar's tuff rim
            if (q < 1.25f) h = std::max(h, p.level + 1);
        }
    }
    return h;
}
// ---------------- climate and biomes ----------------
// Temperature and moisture vary over a few kilometres; temperature also falls with height. Both are held at
// temperate values around the start and released with distance.
// Where the rain comes from: wet near the sea, drier deep inside a continent, and dry in the shadow behind a
// mountain range (the prevailing wind blows from the west, swinging a little by region). Worked out on a
// 256-block grid and blended between nodes (it changes over kilometres, and each node looks a long way round).
struct WetNode { float wet, sea; };
static WetNode wetNode(const Gen& g, int ix, int iz) {
    const float G = 256.0f;
    float x = ix * G, z = iz * G, ws = g.k.world_scale * 2;  // (radii tuned at half scale)
    static const float R[3] = {700, 1800, 4000}, W[3] = {1.0f, 0.7f, 0.45f};
    float sea = 0, tot = 0;
    for (int ri = 0; ri < 3; ri++)
        for (int a = 0; a < 8; a++) {
            float an = a * 0.785398f + ri * 0.39f;
            float r = R[ri] * ws;
            if (g.landBase(x + std::cos(an) * r, z + std::sin(an) * r) < 0) sea += W[ri];
            tot += W[ri];
        }
    sea /= tot;
    if (g.landBase(x, z) < 0) sea = std::max(sea, 0.8f);
    // rain shadow: high ground upwind
    float wa = (vnoise(x / 40000.0f, z / 40000.0f, g.seed + 251) - 0.5f) * 1.6f;  // wind from the west, +-45 degrees
    float wx = -std::cos(wa), wz = -std::sin(wa);
    auto relief = [&](float px, float pz) { return std::max(0.0f, g.landBase(px, pz)) + g.tect(px, pz).uplift * g.k.mount_height; };
    float here = relief(x, z), shadow = 0;
    static const float D[4] = {500, 1100, 1900, 3000};
    for (int i = 0; i < 4; i++) {
        float up = relief(x + wx * D[i] * ws, z + wz * D[i] * ws);
        shadow = std::max(shadow, smoothstepf(80, 380, up - here) * (1 - i * 0.15f));
    }
    return {sea * 0.9f - shadow * 0.55f, sea};
}
// (also gives how much sea lies around, 0 deep inland .. 1 open sea, in *seaOut)
static float wetAt(const Gen& g, float x, float z, float* seaOut = nullptr) {
    struct Slot { int ix = INT32_MIN, iz = 0; uint32_t key = 0; WetNode v{}; };
    static thread_local Slot cache[1024];
    // (far terrain in coarse cells reads every 4th node: the same nodes, so far and near agree; otherwise
    // nearly every coarse sample would compute fresh ones)
    const int st = tlLodCell >= 128 ? 4 : 1;
    const float G = 256.0f * st;
    float fx = x / G, fz = z / G;
    int ix = (int)std::floor(fx), iz = (int)std::floor(fz);
    fx -= ix; fz -= iz;
    WetNode v[4];
    for (int c = 0; c < 4; c++) {
        int nx = (ix + (c & 1)) * st, nz = (iz + (c >> 1)) * st;
        Slot& s = cache[((uint32_t)nx * 0x9E3779B1u ^ (uint32_t)nz * 0x85EBCA77u) >> 22];
        if (s.ix != nx || s.iz != nz || s.key != g.key()) { s.ix = nx; s.iz = nz; s.key = g.key(); s.v = wetNode(g, nx, nz); }
        v[c] = s.v;
    }
    // (plain bilinear: the smoothstep blend left the 256-block grid showing as soft squares)
    if (seaOut) *seaOut = lerpf(lerpf(v[0].sea, v[1].sea, fx), lerpf(v[2].sea, v[3].sea, fx), fz);
    return lerpf(lerpf(v[0].wet, v[1].wet, fx), lerpf(v[2].wet, v[3].wet, fx), fz);
}
static void climateAt(const Gen& g, float x, float z, float h, float& T, float& M) {
    const GenKnobs& K = g.k;
    x /= K.world_scale; z /= K.world_scale;
    // zone size varies by region, like the plates: in some regions the climate changes over a few kilometres,
    // in others one climate runs on and on (a slow noise blends a fine-grained and a broad version)
    auto zoned = [&](float s, float ox, float oz, uint32_t sd) {
        float big = fbm(x / s + ox, z / s + oz, sd, 3);
        if (K.clim_size_var <= 0) return big;
        float fine = fbm(x / (s * 0.3f) - oz, z / (s * 0.3f) + ox, sd + 5, 3);
        float r = smoothstepf(0.38f, 0.62f, fbm(x / (s * 2.2f) + 9.1f, z / (s * 2.2f) - 4.4f, sd + 7, 2));
        return lerpf(big, fine, r * std::min(1.0f, K.clim_size_var));
    };
    T = 0.58f + (zoned(K.temp_scale, 3.3f, -1.1f, g.seed + 201) - 0.5f) * K.temp_amp;
    M = 0.5f + (zoned(K.moist_scale, -7.0f, 2.0f, g.seed + 211) - 0.5f) * K.moist_amp * (1 - 0.5f * K.rain_geo);
    float sea = 0.5f;
    float wet = wetAt(g, x * K.world_scale, z * K.world_scale, &sea);  // (x, z were unscaled above)
    if (K.rain_geo > 0) M += (wet - 0.12f) * K.rain_geo;
    // the sea evens temperature out: coasts and islands mild, deep continental interiors hotter and colder
    // (the swing from the mean is squeezed near the sea and stretched far inland)
    if (K.ocean_temper > 0) {
        float inland = 1 - smoothstepf(0.05f, 0.55f, sea);
        float f = lerpf(0.62f, 1.3f, inland);
        // rare stretches of sea (a cold current, a hot shallow sea) do the opposite: coast and open water run to
        // extremes there
        float odd = smoothstepf(0.74f, 0.8f, vnoise(x / 30000.0f + 7.7f, z / 30000.0f - 2.4f, g.seed + 261));
        f = lerpf(f, 1.9f, odd * (1 - inland));
        T = 0.58f + (T - 0.58f) * lerpf(1.0f, f, std::min(1.0f, K.ocean_temper));
    }
    T -= std::max(0.0f, h - 80) / K.temp_lapse;
    // feathering: a wobble at a few scales so no threshold (biome, snow line, sea ice, desert edge) runs as a
    // clean wall; borders fray into tongues, outliers and interleaved patches instead
    {
        float rx = x * K.world_scale, rz = z * K.world_scale;
        T += (fbm(rx / 650.0f, rz / 650.0f, g.seed + 271, 3) - 0.5f) * 0.11f + (vnoise(rx / 38.0f, rz / 38.0f, g.seed + 272) - 0.5f) * 0.045f;
        M += (fbm(rx / 700.0f, rz / 700.0f, g.seed + 273, 3) - 0.5f) * 0.13f + (vnoise(rx / 42.0f, rz / 42.0f, g.seed + 274) - 0.5f) * 0.05f;
    }
}
static GeoNode geoNode(const Gen& g, int gx, int gz) {
    struct Slot { int gx = INT32_MIN, gz = 0; uint32_t key = 0; GeoNode n; };
    static thread_local Slot cache[256];
    Slot& sl = cache[(ghash(gx, gz, 87) >> 8) & 255];
    if (sl.gx == gx && sl.gz == gz && sl.key == g.key()) return sl.n;
    float x = gx * 64.0f, z = gz * 64.0f;
    Gen::Tect t = g.tect(x, z);
    float age = ageAt(g, x, z);
    GeoNode n{};
    n.setting = t.volcanic > 0.45f && t.rift < 0.4f ? 1 : t.rift > 0.45f ? 2 : (t.interior > 0.55f && age > 0.7f) ? 3 : 0;
    n.hgt = std::max((float)SEA, g.landBase(x, z)); n.age = age; n.upl = t.uplift;  // (not height: that reads the rock for sinkholes)
    float a = vnoise(x / 3000.0f, z / 3000.0f, g.seed + 321) * 6.2832f;
    n.dipx = std::cos(a) * 0.7f; n.dipz = std::sin(a) * 0.7f;
    sl.gx = gx; sl.gz = gz; sl.key = g.key(); sl.n = n;
    return n;
}
static RockColumn rockColumn(const Gen& g, int x, int z) {
    RockColumn r;
    {
        int jx = x + (int)((vnoise(x / 40.0f, z / 40.0f, g.seed + 323) - 0.5f) * 70), jz = z + (int)((vnoise(x / 40.0f + 4.4f, z / 40.0f, g.seed + 324) - 0.5f) * 70);
        GeoNode n = geoNode(g, fdiv(jx + 32, 64), fdiv(jz + 32, 64));
        r.setting = n.setting; r.dipx = n.dipx; r.dipz = n.dipz;
        r.uncY = n.age > 0.6f && n.upl < 0.2f ? n.hgt - 35 - 50 * vnoise(x / 300.0f, z / 300.0f, g.seed + 325) : -1e9f;
    }
    float p = fbm(x / 2400.0f + 11.0f, z / 2400.0f - 5.0f, g.seed + 301, 2);
    float v = fbm(x / 1800.0f - 3.0f, z / 1800.0f + 9.0f, g.seed + 307, 2);
    r.province = v > 0.7f ? 3 : p < 0.4f ? 0 : p < 0.56f ? 1 : 2;  // 0 granite, 1 stone, 2 strata, 3 basalt
    r.p = p; r.v = v; r.x = x; r.z = z;
    r.tilt = (fbm(x / 700.0f, z / 700.0f, g.seed + 311, 2) - 0.5f) * 140.0f;
    r.layerSeed = g.seed + 313;
    r.red = vnoise(x / 6000.0f, z / 6000.0f, g.seed + 3531) > 0.55f;  // (red beds: laid down in a hot dry age)
    return r;
}
} // namespace brycegen
