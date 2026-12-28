// sim.h - the construction simulation.
//
// Every part of a structure is a PIECE: a box of a real material at its real size (a 2x4 is 1-1/2" x 3-1/2").
// Pieces that touch are tied by JOINTS whose stiffness and strength come from what holds them: so many nails
// or screws along the contact, a glue line, a mortar bed, a concrete bond, or nothing at all (just friction).
//
// Everything connected to the ground is STATIC. A linear static frame analysis (6 degrees of freedom per piece,
// springy joints, solved by block-preconditioned conjugate gradients) finds the force in every joint under
// gravity and whatever is pushing on the structure: debris resting on it, a bulldozer blade, a wrecking ball, a
// blast. A joint that is pulled, sheared, bent or twisted past its capacity lets go; a piece whose own bending,
// tension, crushing, shear or buckling capacity is exceeded snaps where the moment is worst. Resting joints only
// take compression and friction, so a block tips exactly when its load leaves the middle half.
//
// Whatever loses its path to the ground becomes a rigid BODY (a compound of its still-jointed pieces) and is
// simulated: box-box collisions with clipped contact manifolds, sequential impulses, sleeping. Hard landings run the
// same joint analysis on the falling body (with inertial relief), so a wall panel that lands flat can break up.
#pragma once
#include "base.h"
#include <chrono>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <functional>
#include <unordered_map>
#include <emmintrin.h>
// a few worker threads for the parts of a physics step that split cleanly (contact search, separate piles of debris)
struct WorkPool {
    int n = -1; std::mutex m; std::condition_variable cv, done; std::function<void(int)> job; int gen = 0, left = 0;
    void start() { n = (int)std::thread::hardware_concurrency() - 1; if (n < 0) n = 0; if (n > 7) n = 7;
        for (int i = 0; i < n; i++) std::thread([this, i] { int seen = 0; for (;;) { std::unique_lock<std::mutex> l(m); cv.wait(l, [&] { return gen != seen; }); seen = gen; std::function<void(int)> j = job; l.unlock(); j(i + 1); l.lock(); if (--left == 0) done.notify_one(); } }).detach(); }
    int use = -1;   // testing: pretend there are only this many workers
    int threads() { if (n < 0) start(); return (use >= 0 && use < n ? use : n) + 1; }
    void run(const std::function<void(int)>& f) {   // f(worker) on every worker at once, back when all are done
        if (n < 0) start(); int k = threads() - 1; if (!k) { f(0); return; }
        { std::lock_guard<std::mutex> l(m); job = [&f, k](int t) { if (t <= k) f(t); }; left = n; gen++; } cv.notify_all(); f(0);
        std::unique_lock<std::mutex> l(m); done.wait(l, [&] { return left == 0; }); }
};
static WorkPool g_pool; static bool g_colorSolve = true, g_reduceMan = true;
struct SpinBarrier { std::atomic<int> count{0}, gen{0}; int n = 1;
    void wait() { int g = gen.load(std::memory_order_acquire); if (count.fetch_add(1, std::memory_order_acq_rel) + 1 == n) { count.store(0, std::memory_order_relaxed); gen.fetch_add(1, std::memory_order_release); }
        else { int spins = 0; while (gen.load(std::memory_order_acquire) == g) { _mm_pause(); if (++spins > 1000) std::this_thread::yield(); } } } };
// timing of the simulation stages (ms, summed until someone reads and clears them)
static double g_tm[10]; static bool g_heap;   // g_heap: a whole tower's worth of rubble is on the move, so things in it settle and stay settled more easily
static int g_serialCt, g_nanFixes, g_wakes[4];   // g_wakes: sleepers woken by a contact, by losing support, by something near them, and how many fell asleep
static inline bool finite3(vec3 v) { return fabsf(v.x) < 1e30f && fabsf(v.y) < 1e30f && fabsf(v.z) < 1e30f; }   // false for NaN and infinity
static inline double qnow() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

// ------------------------------------------------------------------ materials
enum { MT_SPF, MT_PLY, MT_OSB, MT_DRYWALL, MT_CMU, MT_BRICK, MT_CONCRETE, MT_STEELW, MT_HSS, MT_GLASS, MT_MACHINE,
       MT_OAK, MT_GLULAM, MT_METAL, MT_STONE, MT_ADOBE, MT_GLASSBLOCK, MT_STRAW, MT_FOAM, MT_SANDBAG, MT_STEELW12, MT_HSS6, MT_PLATE,
       MT_ALUM, MT_CLT, MT_MARBLE, MT_LIMESTONE, MT_TERRACOTTA, MT_LOG, MT_COPPER, MT_STEELW24, MT_STEELW14,
       MT_PARTITION, MT_FLOORING, MT_CASEWORK, MT_ENAMEL, MT_FABRIC, MT_BUILTUP, MT_SKYDECK, MT_COUNT };
enum { SC_WOOD, SC_DRYWALL, SC_MASONRY, SC_CONCRETE, SC_METAL, SC_GLASS };
struct MatInfo {
    const char* name; float density, MOR, comp, tens, shear, E, impact; bool flammable; float ignite, charRate; int shader; vec3 col; float mu; int snd; bool masonry;
};
// density kg/m3 (hollow block and steel sections as the solid box they fill), modulus of rupture, crushing, tension,
// shear strengths Pa, Young's modulus Pa, the impact force N past which a piece starts to break up, ignition C, char m/s
static const MatInfo MATS[MT_COUNT] = {
    { "SPF LUMBER",     450, 35e6f, 30e6f, 20e6f, 6e6f, 10e9f, 30e3f, true, 300, 0.0008f, 2, { 0.86f, 0.71f, 0.49f }, 0.5f, SC_WOOD, false },
    { "PLYWOOD",        560, 30e6f, 25e6f, 18e6f, 5e6f, 8e9f, 24e3f, true, 300, 0.0008f, 10, { 0.83f, 0.66f, 0.43f }, 0.5f, SC_WOOD, false },
    { "OSB",            620, 22e6f, 15e6f, 9e6f, 5e6f, 5e9f, 16e3f, true, 290, 0.0009f, 3, { 0.79f, 0.6f, 0.36f }, 0.5f, SC_WOOD, false },
    { "GYPSUM BOARD",   700, 3.5e6f, 3e6f, 1.2e6f, 1.2e6f, 2e9f, 2.2e3f, true, 650, 0.00025f, 4, { 0.93f, 0.92f, 0.89f }, 0.45f, SC_DRYWALL, false },
    { "CONCRETE BLOCK", 1050, 2.5e6f, 10e6f, 1.0e6f, 1.0e6f, 10e9f, 12e3f, false, 0, 0, 5, { 0.6f, 0.59f, 0.56f }, 0.6f, SC_MASONRY, true },
    { "CLAY BRICK",     1900, 4e6f, 20e6f, 1.5e6f, 1.5e6f, 15e9f, 9e3f, false, 0, 0, 6, { 0.62f, 0.27f, 0.18f }, 0.6f, SC_MASONRY, true },
    { "CONCRETE",       2400, 4e6f, 30e6f, 3e6f, 3e6f, 25e9f, 45e3f, false, 0, 0, 7, { 0.69f, 0.68f, 0.65f }, 0.6f, SC_CONCRETE, false },
    { "STEEL W8x18",    983, 94e6f, 43e6f, 43e6f, 20e6f, 16.5e9f, 400e3f, false, 0, 0, 8, { 0.36f, 0.4f, 0.47f }, 0.4f, SC_METAL, false },
    { "STEEL HSS",      1650, 128e6f, 73e6f, 73e6f, 30e6f, 73e9f, 400e3f, false, 0, 0, 8, { 0.44f, 0.46f, 0.5f }, 0.4f, SC_METAL, false },
    { "GLASS",          2500, 40e6f, 100e6f, 40e6f, 20e6f, 70e9f, 650, false, 0, 0, 9, { 0.55f, 0.74f, 0.78f }, 0.4f, SC_GLASS, false },
    { "MACHINE",        1000, 1e15f, 1e15f, 1e15f, 1e15f, 200e9f, 1e15f, false, 0, 0, 13, { 0.95f, 0.68f, 0.1f }, 0.8f, SC_METAL, false },
    { "WHITE OAK",      720, 60e6f, 40e6f, 40e6f, 9e6f, 12e9f, 50e3f, true, 320, 0.0006f, 2, { 0.62f, 0.47f, 0.31f }, 0.5f, SC_WOOD, false },
    { "GLULAM",         520, 50e6f, 35e6f, 30e6f, 7e6f, 13e9f, 40e3f, true, 300, 0.0006f, 27, { 0.88f, 0.72f, 0.48f }, 0.5f, SC_WOOD, false },
    // 26 gauge corrugated sheet, as the 3/4" deep box it fills
    { "CORRUGATED STEEL", 215, 30e6f, 10e6f, 30e6f, 5e6f, 5e9f, 8e3f, false, 0, 0, 22, { 0.66f, 0.69f, 0.71f }, 0.35f, SC_METAL, false },
    { "GRANITE",        2600, 10e6f, 100e6f, 5e6f, 8e6f, 40e9f, 30e3f, false, 0, 0, 23, { 0.58f, 0.56f, 0.54f }, 0.65f, SC_MASONRY, true },
    { "ADOBE",          1700, 0.5e6f, 2e6f, 0.2e6f, 0.3e6f, 3e9f, 4e3f, false, 0, 0, 6, { 0.72f, 0.55f, 0.38f }, 0.65f, SC_MASONRY, true },
    { "GLASS BLOCK",    1000, 3e6f, 15e6f, 1.5e6f, 1.5e6f, 30e9f, 3e3f, false, 0, 0, 24, { 0.62f, 0.78f, 0.82f }, 0.5f, SC_MASONRY, true },
    { "STRAW BALE",     110, 0.1e6f, 0.1e6f, 0.05e6f, 0.05e6f, 50e6f, 20e3f, true, 250, 0.004f, 25, { 0.86f, 0.74f, 0.4f }, 0.8f, SC_WOOD, false },
    { "FOAM BOARD",     30, 0.4e6f, 0.25e6f, 0.3e6f, 0.2e6f, 50e6f, 800, true, 350, 0.004f, 26, { 0.55f, 0.75f, 0.92f }, 0.5f, SC_DRYWALL, false },
    { "SANDBAG",        1600, 0.05e6f, 1e6f, 0.05e6f, 0.1e6f, 50e6f, 20e3f, false, 0, 0, 28, { 0.66f, 0.6f, 0.45f }, 0.85f, SC_MASONRY, false },
    // W12x26 and HSS 6x6x1/4 as the boxes they fill (strengths scaled by the real section's area and modulus)
    { "STEEL W12x26",   757, 71e6f, 33e6f, 33e6f, 15e6f, 12e9f, 400e3f, false, 0, 0, 8, { 0.36f, 0.4f, 0.47f }, 0.4f, SC_METAL, false },
    { "STEEL HSS 6x6",  1145, 91e6f, 50e6f, 50e6f, 25e6f, 60e9f, 400e3f, false, 0, 0, 8, { 0.44f, 0.46f, 0.5f }, 0.4f, SC_METAL, false },
    { "STEEL PLATE",    7850, 300e6f, 250e6f, 250e6f, 150e6f, 60e9f, 600e3f, false, 0, 0, 8, { 0.4f, 0.41f, 0.43f }, 0.4f, SC_METAL, false },
    // extruded aluminum mullion as the 2x4 box it fills; it softens well below steel
    { "ALUMINUM",       405, 48e6f, 25e6f, 25e6f, 10e6f, 20e9f, 60e3f, false, 0, 0, 29, { 0.78f, 0.8f, 0.83f }, 0.4f, SC_METAL, false },
    { "CROSS-LAMINATED TIMBER", 480, 30e6f, 25e6f, 15e6f, 3e6f, 9e9f, 60e3f, true, 300, 0.0006f, 34, { 0.86f, 0.71f, 0.48f }, 0.5f, SC_WOOD, false },
    { "MARBLE",         2700, 12e6f, 80e6f, 6e6f, 8e6f, 50e9f, 20e3f, false, 0, 0, 30, { 0.9f, 0.89f, 0.86f }, 0.55f, SC_MASONRY, true },
    { "LIMESTONE",      2300, 7e6f, 50e6f, 4e6f, 5e6f, 30e9f, 18e3f, false, 0, 0, 31, { 0.82f, 0.77f, 0.64f }, 0.6f, SC_MASONRY, true },
    { "HOLLOW CLAY TILE", 1000, 2e6f, 8e6f, 0.8e6f, 0.8e6f, 8e9f, 6e3f, false, 0, 0, 32, { 0.76f, 0.42f, 0.26f }, 0.6f, SC_MASONRY, true },
    { "PINE LOG",       420, 40e6f, 30e6f, 30e6f, 6e6f, 9e9f, 50e3f, true, 300, 0.0007f, 33, { 0.6f, 0.45f, 0.3f }, 0.5f, SC_WOOD, false },
    // standing-seam copper roofing as the 1/2" deep box it fills
    { "COPPER",         400, 30e6f, 10e6f, 30e6f, 5e6f, 5e9f, 8e3f, false, 0, 0, 35, { 0.78f, 0.47f, 0.32f }, 0.4f, SC_METAL, false },
    // W24x84 girders and W14x90 columns as the boxes they fill
    { "STEEL W24x84",   893, 78e6f, 39e6f, 39e6f, 11e6f, 14e9f, 800e3f, false, 0, 0, 8, { 0.36f, 0.4f, 0.47f }, 0.4f, SC_METAL, false },
    { "STEEL W14x90",   1020, 104e6f, 45e6f, 45e6f, 20e6f, 20e9f, 800e3f, false, 0, 0, 8, { 0.4f, 0.42f, 0.47f }, 0.4f, SC_METAL, false },
    // what fills a building: a finished stud partition as one slab, strip flooring, and cabinets, appliances and
    // upholstery as the boxes they fill (mostly air, so light and easily crushed)
    { "STUD PARTITION", 320, 3e6f, 1.2e6f, 0.8e6f, 0.5e6f, 1e9f, 5e3f, true, 550, 0.0006f, 4, { 0.9f, 0.88f, 0.83f }, 0.45f, SC_DRYWALL, false },
    { "OAK FLOORING",   650, 30e6f, 20e6f, 15e6f, 5e6f, 6e9f, 16e3f, true, 300, 0.0008f, 37, { 0.66f, 0.46f, 0.28f }, 0.45f, SC_WOOD, false },
    { "CASEWORK",       240, 12e6f, 5e6f, 4e6f, 2e6f, 3e9f, 5e3f, true, 290, 0.0015f, 38, { 0.62f, 0.45f, 0.3f }, 0.45f, SC_WOOD, false },
    { "ENAMELED STEEL", 200, 20e6f, 5e6f, 10e6f, 4e6f, 5e9f, 9e3f, false, 0, 0, 39, { 0.9f, 0.9f, 0.89f }, 0.4f, SC_METAL, false },
    { "UPHOLSTERY",     60, 2e6f, 0.3e6f, 0.5e6f, 0.3e6f, 40e6f, 15e3f, true, 240, 0.004f, 36, { 0.55f, 0.58f, 0.62f }, 0.7f, SC_WOOD, false },
    // the riveted plate-and-angle columns at the foot of a real tower, about two thirds solid steel. Floors are leveled as a
    // tower goes up, so its skin never feels most of the columns shortening: they are entered as stiffer than steel to match
    { "BUILT-UP STEEL", 5000, 240e6f, 200e6f, 200e6f, 80e6f, 900e9f, 1.5e6f, false, 0, 0, 8, { 0.4f, 0.36f, 0.35f }, 0.4f, SC_METAL, false },
    // a honeycomb panel with an aluminum skin on both faces: the floors and the skin of something half the sky high
    { "HONEYCOMB PANEL", 250, 90e6f, 40e6f, 60e6f, 20e6f, 20e9f, 900e3f, false, 0, 0, 29, { 0.66f, 0.68f, 0.7f }, 0.45f, SC_METAL, false },
};
static inline bool isWoodish(int m) { return m == MT_SPF || m == MT_PLY || m == MT_OSB || m == MT_DRYWALL || m == MT_OAK || m == MT_GLULAM || m == MT_CLT || m == MT_LOG || m == MT_PARTITION || m == MT_FLOORING || m == MT_CASEWORK || m == MT_FABRIC; }
static inline bool isGypsum(int m) { return m == MT_DRYWALL || m == MT_PARTITION; }
static inline bool isSteel(int m) { return m == MT_STEELW || m == MT_HSS || m == MT_STEELW12 || m == MT_HSS6 || m == MT_PLATE || m == MT_STEELW24 || m == MT_STEELW14 || m == MT_BUILTUP; }
static inline bool heatSoft(int m) { return isSteel(m) || m == MT_METAL || m == MT_ALUM || m == MT_COPPER; }
static inline bool isLoose(int m) { return m == MT_STRAW || m == MT_SANDBAG; }   // stacked, never fastened
static inline float brisanceOf(int m) { return m == MT_GLASS ? 6.0f : m == MT_GLASSBLOCK ? 3.0f : m == MT_FOAM ? 2.0f : MATS[m].masonry || isGypsum(m) ? 1.2f : m == MT_CONCRETE ? 0.6f : isSteel(m) ? 0.15f : m == MT_METAL ? 0.4f : m == MT_SANDBAG ? 0.5f : 0.8f; }

// ------------------------------------------------------------------ the catalogue (sizes in inches: length, width, thickness)
enum { SLOT_LUMBER, SLOT_SHEET, SLOT_MASONRY, SLOT_CONCRETE, SLOT_STEEL };
struct Item { const char* name; int slot, mat; float L, w, t; int lenMode; float lmin, lmax, lstep; int axis, roll; };
// lenMode 0 fixed, 1 length adjustable, 2 square slab (length and width together).  axis/roll: default orientation
static const Item ITEMS[] = {
    { "2x4",             SLOT_LUMBER, MT_SPF, 96, 3.5f, 1.5f, 1, 6, 240, 6, 1, 1 },
    { "2x6",             SLOT_LUMBER, MT_SPF, 96, 5.5f, 1.5f, 1, 6, 240, 6, 0, 0 },
    { "2x10",            SLOT_LUMBER, MT_SPF, 144, 9.25f, 1.5f, 1, 6, 240, 6, 0, 0 },
    { "4x4 POST",        SLOT_LUMBER, MT_SPF, 96, 3.5f, 3.5f, 1, 6, 192, 6, 1, 0 },
    { "5/4x6 DECK BOARD",SLOT_LUMBER, MT_SPF, 96, 5.5f, 1.0f, 1, 6, 192, 6, 0, 1 },
    { "OSB 7/16\"",      SLOT_SHEET, MT_OSB, 96, 48, 0.4375f, 1, 12, 96, 12, 1, 1 },
    { "PLYWOOD 3/4\"",   SLOT_SHEET, MT_PLY, 96, 48, 0.75f, 1, 12, 96, 12, 0, 1 },
    { "DRYWALL 1/2\"",   SLOT_SHEET, MT_DRYWALL, 96, 48, 0.5f, 1, 12, 96, 12, 1, 1 },
    { "GLASS 1/4\"",     SLOT_SHEET, MT_GLASS, 48, 36, 0.25f, 1, 12, 72, 6, 1, 1 },
    { "CMU 8x8x16",      SLOT_MASONRY, MT_CMU, 16, 8, 8, 0, 16, 16, 1, 0, 0 },
    { "HALF CMU 8x8x8",  SLOT_MASONRY, MT_CMU, 8, 8, 8, 0, 8, 8, 1, 0, 0 },
    { "BRICK",           SLOT_MASONRY, MT_BRICK, 8, 2.6667f, 4, 0, 8, 8, 1, 0, 0 },
    { "SLAB 4\"",        SLOT_CONCRETE, MT_CONCRETE, 96, 96, 4, 2, 24, 240, 12, 0, 1 },
    { "FOOTING 24x12",   SLOT_CONCRETE, MT_CONCRETE, 96, 24, 12, 1, 24, 480, 12, 0, 1 },
    { "WALL 8\"",        SLOT_CONCRETE, MT_CONCRETE, 96, 96, 8, 1, 24, 240, 12, 0, 0 },
    { "COLUMN 12x12",    SLOT_CONCRETE, MT_CONCRETE, 96, 12, 12, 1, 24, 192, 12, 1, 0 },
    { "BEAM 12x18",      SLOT_CONCRETE, MT_CONCRETE, 144, 18, 12, 1, 48, 360, 12, 0, 0 },
    { "PIER 12x12x12",   SLOT_CONCRETE, MT_CONCRETE, 12, 12, 12, 0, 12, 12, 1, 0, 0 },
    { "W8x18 BEAM",      SLOT_STEEL, MT_STEELW, 144, 8, 5.25f, 1, 24, 480, 12, 0, 0 },
    { "HSS 4x4 COLUMN",  SLOT_STEEL, MT_HSS, 96, 4, 4, 1, 24, 240, 12, 1, 0 },
    // added later (appended so old saves still load)
    { "2x8",             SLOT_LUMBER, MT_SPF, 144, 7.25f, 1.5f, 1, 6, 240, 6, 0, 0 },
    { "2x12",            SLOT_LUMBER, MT_SPF, 144, 11.25f, 1.5f, 1, 6, 240, 6, 0, 0 },
    { "6x6 POST",        SLOT_LUMBER, MT_SPF, 96, 5.5f, 5.5f, 1, 12, 192, 6, 1, 0 },
    { "1x6 BOARD",       SLOT_LUMBER, MT_SPF, 96, 5.5f, 0.75f, 1, 12, 192, 6, 1, 1 },
    { "OAK 8x8 TIMBER",  SLOT_LUMBER, MT_OAK, 144, 7.5f, 7.5f, 1, 24, 288, 12, 1, 0 },
    { "GLULAM 5x12",     SLOT_LUMBER, MT_GLULAM, 240, 12, 5.125f, 1, 48, 480, 12, 0, 0 },
    { "PLYWOOD 1/2\"",   SLOT_SHEET, MT_PLY, 96, 48, 0.5f, 1, 12, 96, 12, 1, 1 },
    { "TYPE X 5/8\"",    SLOT_SHEET, MT_DRYWALL, 96, 48, 0.625f, 1, 12, 96, 12, 1, 1 },
    { "CORRUGATED STEEL",SLOT_SHEET, MT_METAL, 144, 26, 0.75f, 1, 24, 240, 12, 0, 1 },
    { "FOAM BOARD 2\"",  SLOT_SHEET, MT_FOAM, 96, 48, 2, 1, 12, 96, 12, 1, 1 },
    { "GRANITE 24x12x12",SLOT_MASONRY, MT_STONE, 24, 12, 12, 0, 24, 24, 1, 0, 0 },
    { "GRANITE 12x12x12",SLOT_MASONRY, MT_STONE, 12, 12, 12, 0, 12, 12, 1, 0, 0 },
    { "ADOBE 14x10x4",   SLOT_MASONRY, MT_ADOBE, 14, 10, 4, 0, 14, 14, 1, 0, 1 },
    { "GLASS BLOCK 8x8", SLOT_MASONRY, MT_GLASSBLOCK, 8, 8, 4, 0, 8, 8, 1, 0, 0 },
    { "STRAW BALE",      SLOT_MASONRY, MT_STRAW, 36, 18, 14, 0, 36, 36, 1, 0, 1 },
    { "SANDBAG",         SLOT_MASONRY, MT_SANDBAG, 24, 14, 5, 0, 24, 24, 1, 0, 1 },
    { "SLAB 6\"",        SLOT_CONCRETE, MT_CONCRETE, 144, 144, 6, 2, 24, 240, 12, 0, 1 },
    { "JERSEY BARRIER",  SLOT_CONCRETE, MT_CONCRETE, 120, 32, 20, 0, 120, 120, 1, 0, 0 },
    { "W12x26 BEAM",     SLOT_STEEL, MT_STEELW12, 240, 12.25f, 6.5f, 1, 24, 480, 12, 0, 0 },
    { "HSS 6x6 COLUMN",  SLOT_STEEL, MT_HSS6, 120, 6, 6, 1, 24, 240, 12, 1, 0 },
    { "STEEL PLATE 1/2\"",SLOT_STEEL, MT_PLATE, 48, 24, 0.5f, 1, 12, 96, 6, 0, 1 },
    { "PINE LOG 10\"",   SLOT_LUMBER, MT_LOG, 192, 10, 10, 1, 24, 288, 12, 0, 0 },
    { "CLT PANEL 5-PLY", SLOT_SHEET, MT_CLT, 240, 96, 6.875f, 1, 48, 480, 24, 0, 1 },
    { "COPPER ROOFING",  SLOT_SHEET, MT_COPPER, 96, 36, 0.5f, 1, 12, 120, 12, 0, 1 },
    { "MARBLE 24x12x6",  SLOT_MASONRY, MT_MARBLE, 24, 12, 6, 0, 24, 24, 1, 0, 1 },
    { "LIMESTONE 24x12x8",SLOT_MASONRY, MT_LIMESTONE, 24, 12, 8, 0, 24, 24, 1, 0, 0 },
    { "CLAY TILE 12x12x4",SLOT_MASONRY, MT_TERRACOTTA, 12, 12, 4, 0, 12, 12, 1, 0, 0 },
    { "MARBLE DRUM 24\"", SLOT_MASONRY, MT_MARBLE, 24, 24, 24, 0, 24, 24, 1, 1, 0 },
    { "HOLLOW-CORE PLANK",SLOT_CONCRETE, MT_CONCRETE, 360, 48, 8, 1, 96, 480, 24, 0, 1 },
    { "W24x84 GIRDER",   SLOT_STEEL, MT_STEELW24, 360, 24.1f, 9.0f, 1, 48, 480, 12, 0, 0 },
    { "W14x90 COLUMN",   SLOT_STEEL, MT_STEELW14, 156, 14.5f, 14, 1, 48, 240, 12, 1, 0 },
    { "ALUMINUM MULLION",SLOT_STEEL, MT_ALUM, 144, 4, 2, 1, 12, 240, 6, 1, 0 },
    { "STUD PARTITION",  SLOT_SHEET, MT_PARTITION, 96, 48, 4.5f, 1, 24, 120, 6, 1, 1 },
    { "OAK FLOORING 1/2\"",SLOT_SHEET, MT_FLOORING, 96, 48, 0.5f, 1, 12, 192, 12, 0, 1 },
    { "DOOR",            SLOT_SHEET, MT_CASEWORK, 80, 36, 1.75f, 0, 80, 80, 1, 1, 1 },
    { "CABINET",         SLOT_LUMBER, MT_CASEWORK, 36, 24, 24, 1, 12, 96, 6, 0, 0 },
    { "TABLETOP",        SLOT_SHEET, MT_CASEWORK, 60, 30, 1.5f, 1, 12, 96, 6, 0, 1 },
    { "APPLIANCE",       SLOT_STEEL, MT_ENAMEL, 66, 30, 28, 1, 12, 96, 6, 1, 0 },
    { "MATTRESS",        SLOT_SHEET, MT_FABRIC, 80, 60, 10, 1, 12, 84, 6, 0, 1 },
    { "BUILT-UP COLUMN", SLOT_STEEL, MT_BUILTUP, 144, 24, 24, 1, 48, 288, 12, 1, 0 },
    { "HONEYCOMB PANEL", SLOT_STEEL, MT_SKYDECK, 240, 96, 6, 1, 48, 480, 24, 0, 1 },
};
static const int NITEMS = (int)(sizeof ITEMS / sizeof ITEMS[0]);
enum { IT_2X4, IT_2X6, IT_2X10, IT_4X4, IT_DECK, IT_OSB, IT_PLY, IT_DRYWALL, IT_GLASS, IT_CMU, IT_HCMU, IT_BRICK, IT_SLAB, IT_FOOTING, IT_CWALL, IT_COLUMN, IT_BEAM, IT_PIER, IT_W8, IT_HSS,
       IT_2X8, IT_2X12, IT_6X6, IT_1X6, IT_OAK8, IT_GLULAM, IT_PLY12, IT_TYPEX, IT_CORR, IT_FOAM, IT_STONE, IT_STONE12, IT_ADOBE, IT_GBLOCK, IT_STRAW, IT_SANDBAG, IT_SLAB6, IT_JERSEY, IT_W12, IT_HSS6, IT_PLATE,
       IT_LOG, IT_CLT, IT_COPPER, IT_MARBLE, IT_LIME, IT_TILE, IT_DRUM, IT_PLANK, IT_W24, IT_W14, IT_MULLION,
       IT_PARTITION, IT_FLOORING, IT_DOOR, IT_CABINET, IT_TABLETOP, IT_APPLIANCE, IT_MATTRESS, IT_BUILTUP, IT_SKYDECK,
       IT_MACHINE = 100 };

// orientation: the long axis goes along world axis `axis`; `roll` picks which of the other two the width goes along
static quat orientQ(int axis, int roll) {
    vec3 e[3] = { V(1, 0, 0), V(0, 1, 0), V(0, 0, 1) }; int r0 = (axis + 1) % 3, r1 = (axis + 2) % 3;
    vec3 c0 = e[axis], c1 = e[roll ? r1 : r0], c2 = e[roll ? r0 : r1]; if (dot(cross(c0, c1), c2) < 0) c2 = -c2;
    return matq(M3(c0, c1, c2));
}

// ------------------------------------------------------------------ data
enum { FM_NAILS, FM_SCREWS, FM_GLUE, FM_NONE, FM_BRADS, FM_STAPLES, FM_SPIKES, FM_LAGS, FM_THRUBOLT, FM_STRAPS, FM_ADHESIVE, FM_EPOXY, FM_WELD, FM_TAPE, FM_COUNT };
static const char* FM_NAME[FM_COUNT] = { "8D NAILS", "WOOD SCREWS", "WOOD GLUE", "NO FASTENERS", "BRAD NAILS", "STAPLES", "20D SPIKES", "LAG SCREWS", "THROUGH-BOLTS", "STEEL STRAPS AND TIES",
    "CONSTRUCTION ADHESIVE", "EPOXY", "WELDED", "DUCT TAPE" };
static const char* FM_NOTE[FM_COUNT] = { "COMMON NAILS, THE EVERYDAY CHOICE", "HOLD WELL AGAINST PULLING APART", "STRONG ON A WIDE FLAT FACE", "JUST RESTING ON EACH OTHER",
    "TINY FINISH NAILS, BARELY HOLD", "GOOD FOR SHEATHING, WEAK OTHERWISE", "BIG FRAMING SPIKES", "HEAVY SCREWS FOR TIMBER AND LEDGERS", "BOLTS WITH NUTS AND WASHERS, VERY STRONG",
    "GALVANIZED HANGERS AND HURRICANE TIES", "GAP-FILLING GLUE, STRONGER THAN WOOD GLUE", "STRONGEST GLUE, BONDS ANYTHING", "STEEL TO STEEL ONLY, STRONGER THAN THE STEEL",
    "IT HOLDS. FOR NOW." };
// the order F steps through them, weakest to strongest within each family
static const int FM_ORDER[FM_COUNT] = { FM_BRADS, FM_STAPLES, FM_NAILS, FM_SPIKES, FM_SCREWS, FM_LAGS, FM_THRUBOLT, FM_STRAPS, FM_GLUE, FM_ADHESIVE, FM_EPOXY, FM_WELD, FM_TAPE, FM_NONE };
enum { J_FRICTION, J_NAILS, J_SCREWS, J_GLUE, J_MORTAR, J_CONCRETE, J_ANCHOR, J_BOLT, J_GROUNDCAST, J_FORM, J_WELD, J_MOMENT,
       J_BRADS, J_STAPLES, J_SPIKES, J_LAGS, J_THRUBOLT, J_STRAP, J_ADHESIVE, J_EPOXY, J_FILLET, J_TAPE, J_SPLICE, J_COUNT };
static const char* JT_NAME[J_COUNT] = { "RESTING", "NAILED", "SCREWED", "GLUED", "MORTARED", "CAST CONCRETE", "ANCHORED", "BOLTED", "CAST INTO GROUND", "FORMWORK", "WELDED", "MOMENT CONNECTION",
    "BRADDED", "STAPLED", "SPIKED", "LAG-SCREWED", "THROUGH-BOLTED", "STRAPPED", "ADHESIVE", "EPOXIED", "WELDED", "TAPED", "FULL-STRENGTH SPLICE" };
static inline bool isMechJoint(int t) { return t == J_NAILS || t == J_SCREWS || t == J_ANCHOR || t == J_BOLT || (t >= J_BRADS && t <= J_STRAP); }

struct Piece {
    bool alive; u32 serial; int item, mat; vec3 h; vec3 pos; quat q; mat3 R;
    int body; vec3 lpos; quat lq;
    float mass, hp, hpMax, temp, strength, lastStrength, wet; bool burning, rebar;
    vec3 Fst, Tst, Fl, Tl, Fh, Th;   // contact loads: this step, low-passed (soft impacts), held for the frame solver
    float Fhit;                      // the part of this step's load that came from things actually striking it
    bool tough;                      // crushed as far as it goes while the site is full of rubble: lying under a load does nothing more to it
    float Fsq, sq;                   // how hard it is squeezed between its neighbors: this step, low-passed
    double x[6]; float util; int comp, slot; u32 seed;
    float sh[5];                     // how far it is drawn moved (x, z) and turned: follows x, no faster than such a thing can move
    bool sway; vec3 Tpd;            // part of a guyed structure: drawn where it leans to, and the extra turning its load does because of that
    float kickT; vec3 kick; float creakT; int look; float charr;
    bool thru;                       // squeezed out from under a falling tower: the tower is past it already and doesn't touch it again
    std::vector<int> joints;
};
struct Joint {
    bool alive; int a, b, type; vec3 pA, nA, t1A, t2A, pB; float e1, e2; int nf;
    float kn, ks, kb1, kb2, kt, T, Cc, S, M1, M2, Tq, mu, util;
};
struct RestLoad { int piece; u32 serial; vec3 p, f; };
struct RestOn { int body; u32 ser; vec3 x; };   // a sleeping body lies on this other body, which was here
struct Foot { int body; vec3 p; };   // a point a sleeping body stands on, and whose it is (-1: the ground or something built)
struct Body {
    // settled: asleep long enough, on things that are themselves at rest, to count as part of the scenery
    bool settled; float restT;
    std::vector<Foot> feet;
    bool alive, sleeping, machine, sphere, massDirty, judged; vec3 x, v, w; quat q; float m, invM, sleepT, radius; mat3 Il, invIl, invIw;
    std::vector<int> pcs; std::vector<RestLoad> rest; std::vector<RestOn> sup; vec3 mn, mx; float hitT; u32 ser;
    vec3 pv, pw;   // the velocity this step moves with: v, w plus whatever pushes overlapping things apart
    vec3 dv, dw;   // the velocity averaged over the last moments: buzzing against the neighbors cancels out, starting to tip over doesn't
    vec3 farX; float farT;          // the same, for staying within 8 cm: whatever only rattles in place for seconds is called settled
    double born;                    // when it came loose, or last broke
    vec3 anX; quat anQ; float anT; // where it was, and for how long it has stayed within a couple of centimeters of there
};
struct Cand { float u; int kind, id, axis; float at; };   // something overloaded: joint id (kind 0) or piece id (kind 1) cut across axis at `at`
struct Comp { std::vector<int> pcs, jts; bool grounded, machine, dirty, converged, solving, guyed; int body, its; unsigned long long sig; std::vector<double> lastF, cgP; float maxUtil, res; vec3 acc, alp; std::vector<float> gf; };   // acc, alp, gf: the motion or the shock that lastF was made with
enum { EV_IMPACT, EV_JOINT, EV_SNAP, EV_CREAK, EV_SHATTER, EV_IGNITE, EV_BURNOUT, EV_CRUMBLE, EV_GUY, EV_PLUME, EV_COUNT };
struct SimEvent { int type; vec3 p; float mag; int a, b; };

static std::vector<Piece> g_P; static std::vector<Joint> g_J; static std::vector<Body> g_B; static std::vector<Comp> g_C;
static std::vector<int> g_freeP, g_freeJ, g_freeB; static u32 g_serial = 1;
static bool g_topoDirty, g_staticDirty; static std::vector<SimEvent> g_ev; static double g_simTime; static int g_breaksThisFrame;
static const vec3 GRAV = { 0, -9.81f, 0 };
static const float WET_TIME = 10.0f;
struct RopeCon { bool on; int body; vec3 tip, tipV; float len; float lam; };
struct DriveCon { bool on; int body, piece; float throttle, steer; bool grounded; float speed, accel, turn; };
// a hydraulic arm: pulls a body (the excavator's bucket) toward a target point, with a force limit
struct GripCon { bool on; int body; vec3 target, targetV; float fmax; };
static RopeCon g_rope; static DriveCon g_drive; static GripCon g_grip;
static float g_structMs = 6.0f; static bool g_urgent; static int g_solveIts, g_solveRounds;   // time the frame solver may take per frame; counters for the self-test
static const int BIG_BLOCK = 250;    // a loose lump of more pieces than this may not come to rest until the frame solver has passed judgment on its landing
static const int MAX_ALIVE = 100000; // the most pieces a site can hold
static int g_rubbleMax = 12000;      // past this nothing breaks into smaller pieces any more; only chips turn to dust. Grows with what is standing, up to MAX_ALIVE
static void emit(int type, vec3 p, float mag, int a = 0, int b = 0) { if (!finite3(p) || !(fabsf(mag) < 1e30f)) return; if (g_ev.size() < 600) { SimEvent e = { type, p, mag, a, b }; g_ev.push_back(e); } }

// ------------------------------------------------------------------ broadphase: a hashed uniform grid
struct Grid {
    // each entry carries its piece's bounds, so most of what a query passes by is dismissed without touching the piece itself
    struct Ent { int id, next; vec3 mn, mx; };
    static const int NB = 1 << 16; float cell = 1.0f; std::vector<int> head; std::vector<Ent> ent, tmp;
    void clear() { if ((int)head.size() != NB) head.assign(NB, -1); else std::fill(head.begin(), head.end(), -1); ent.clear(); }
    void pack() {   // lay each cell's entries out next to each other
        tmp.resize(ent.size()); int n = 0; for (int& h : head) { if (h < 0) continue; int s = n; for (int e = h; e >= 0; e = ent[e].next) { tmp[n] = ent[e]; tmp[n].next = n + 1; n++; } tmp[n - 1].next = -1; h = s; } ent.swap(tmp); }
    static u32 hc(int x, int y, int z) { return ((u32)x * 73856093u ^ (u32)y * 19349663u ^ (u32)z * 83492791u) & (NB - 1); }
    void insert(int id, vec3 mn, vec3 mx) {
        int x0 = (int)floorf(mn.x / cell), y0 = (int)floorf(mn.y / cell), z0 = (int)floorf(mn.z / cell), x1 = (int)floorf(mx.x / cell), y1 = (int)floorf(mx.y / cell), z1 = (int)floorf(mx.z / cell);
        x1 = tmin(x1, x0 + 40); y1 = tmin(y1, y0 + 40); z1 = tmin(z1, z0 + 40);
        for (int x = x0; x <= x1; x++) for (int y = y0; y <= y1; y++) for (int z = z0; z <= z1; z++) { u32 b = hc(x, y, z); Ent e = { id, head[b], mn, mx }; ent.push_back(e); head[b] = (int)ent.size() - 1; }
    }
    Grid* also = 0;   // whoever asks this grid wants to hear about that one as well
    template<class F> void query(vec3 mn, vec3 mx, F f) {
        if (also) also->query(mn, mx, f);
        if (head.empty()) return;
        int x0 = (int)floorf(mn.x / cell), y0 = (int)floorf(mn.y / cell), z0 = (int)floorf(mn.z / cell), x1 = (int)floorf(mx.x / cell), y1 = (int)floorf(mx.y / cell), z1 = (int)floorf(mx.z / cell);
        x1 = tmin(x1, x0 + 40); y1 = tmin(y1, y0 + 40); z1 = tmin(z1, z0 + 40);
        for (int x = x0; x <= x1; x++) for (int y = y0; y <= y1; y++) for (int z = z0; z <= z1; z++) for (int e = head[hc(x, y, z)]; e >= 0;) {
            const Ent& E = ent[e]; e = E.next; if (E.mn.x > mx.x || E.mx.x < mn.x || E.mn.y > mx.y || E.mx.y < mn.y || E.mn.z > mx.z || E.mx.z < mn.z) continue; f(E.id); }
    }
};
// g_sgrid: what is built. g_dgrid: what is loose, sorted again every step. g_rgrid: loose things that have settled for good;
// they are added once and stay put. One that comes loose again leaves its entry behind (harmless: whoever finds it looks at
// the piece itself) until enough of those have gathered to sort it all again.
static Grid g_sgrid, g_dgrid, g_rgrid; static int g_restChurn; static bool g_restOn = true; static std::vector<u32> g_stamp; static u32 g_stampN = 1;
static u32 newStamp() { if ((int)g_stamp.size() < (int)g_P.size()) g_stamp.resize(g_P.size() + 1024, 0); return ++g_stampN; }

// ------------------------------------------------------------------ piece helpers
static inline vec3 aabbHalf(const Piece& p) { vec3 r; for (int i = 0; i < 3; i++) r[i] = fabsf(p.R.m[i][0]) * p.h.x + fabsf(p.R.m[i][1]) * p.h.y + fabsf(p.R.m[i][2]) * p.h.z; return r; }
static inline vec3 collHalf(const Piece& p) { return V(tmax(p.h.x, 0.005f), tmax(p.h.y, 0.005f), tmax(p.h.z, 0.005f)); }
static inline float pieceVol(const Piece& p) { return 8 * p.h.x * p.h.y * p.h.z; }
static inline float pieceArea(const Piece& p) { return 8 * (p.h.x * p.h.y + p.h.y * p.h.z + p.h.x * p.h.z); }
static inline bool isStatic(const Piece& p) { return p.body < 0; }
static inline bool axisAligned(const Piece& p) { for (int c = 0; c < 3; c++) { float mx = tmax(fabsf(p.R.m[0][c]), tmax(fabsf(p.R.m[1][c]), fabsf(p.R.m[2][c]))); if (mx < 0.9995f) return false; } return true; }
static inline vec3 bodyVelAt(int b, vec3 at) { if (b < 0) return V(0, 0, 0); const Body& B = g_B[b]; return B.v + cross(B.w, at - B.x); }
static inline float matMass(const Piece& p) { float d = MATS[p.mat].density; if (p.item == IT_MACHINE) d = 1200; return d * pieceVol(p); }
static vec3 boxInertiaDiag(vec3 h, float m) { return V(m / 3 * (h.y * h.y + h.z * h.z), m / 3 * (h.x * h.x + h.z * h.z), m / 3 * (h.x * h.x + h.y * h.y)); }

static int allocPiece() {
    int i; if (!g_freeP.empty()) { i = g_freeP.back(); g_freeP.pop_back(); } else { i = (int)g_P.size(); g_P.push_back(Piece()); }
    Piece& p = g_P[i]; std::vector<int> keep; keep.swap(p.joints); keep.clear(); p = Piece(); p.joints.swap(keep); p.alive = true; p.serial = g_serial++; return i;
}
static int addPiece(int item, int mat, vec3 h, vec3 pos, quat q, bool rebar) {
    int i = allocPiece(); Piece& p = g_P[i]; p.item = item; p.mat = mat; p.h = h; p.pos = pos; p.q = qnorm(q); p.R = qmat(p.q); p.body = -1; p.rebar = rebar;
    p.mass = matMass(p); p.hpMax = p.hp = tmax(0.05f, pieceVol(p) * 1000); p.temp = 20; p.strength = p.lastStrength = 1; p.wet = mat == MT_CONCRETE ? WET_TIME : 0;
    p.seed = rnd32(g_rng); p.comp = -1; p.slot = -1; p.util = 0; memset(p.x, 0, sizeof p.x);
    g_staticDirty = true; g_topoDirty = true; return i;
}

// ------------------------------------------------------------------ joints: what holds two pieces together
static int g_jointOverride = -1;   // the site builders use this for bolted steel frames
static int jointTypeFor(int ma, int mb, int mode) {   // mb < 0: the ground
    if (ma == MT_MACHINE || mb == MT_MACHINE) return J_WELD;
    if (g_jointOverride >= 0 && mb >= 0 && !isLoose(ma) && !isLoose(mb) && ma != MT_GLASS && mb != MT_GLASS) return g_jointOverride;
    if (mb < 0) return ma == MT_CONCRETE ? J_GROUNDCAST : J_FRICTION;
    if (isLoose(ma) || isLoose(mb)) return J_FRICTION;
    bool ca = ma == MT_CONCRETE, cb = mb == MT_CONCRETE;
    // the glue family works on anything, glass included; the rest of these depend on what is being joined
    auto glueType = [](int m) { return m == FM_GLUE ? J_GLUE : m == FM_ADHESIVE ? J_ADHESIVE : m == FM_EPOXY ? J_EPOXY : m == FM_TAPE ? J_TAPE : -1; };
    auto anchorType = [](int m) { return m == FM_BRADS || m == FM_STAPLES ? J_BRADS : m == FM_LAGS ? J_LAGS : m == FM_THRUBOLT ? J_THRUBOLT : m == FM_STRAPS ? J_STRAP : J_ANCHOR; };
    if (ca || cb) { int o = ca ? mb : ma; if (ca && cb) return J_CONCRETE;
        if (MATS[o].masonry) return mode == FM_EPOXY ? J_EPOXY : mode == FM_TAPE ? J_TAPE : J_MORTAR;
        if (o == MT_GLASS) { int g = glueType(mode); return g >= 0 ? g : J_FRICTION; }
        if (mode == FM_NONE) return J_FRICTION; int g = glueType(mode); if (g >= 0) return g; return anchorType(mode); }
    if (MATS[ma].masonry || MATS[mb].masonry) { if (MATS[ma].masonry && MATS[mb].masonry) return mode == FM_NONE ? J_FRICTION : mode == FM_EPOXY ? J_EPOXY : mode == FM_TAPE ? J_TAPE : J_MORTAR;
        int o = MATS[ma].masonry ? mb : ma; if (o == MT_GLASS) { int g = glueType(mode); return g >= 0 ? g : J_FRICTION; }
        if (mode == FM_NONE) return J_FRICTION; if (mode == FM_GLUE) return J_MORTAR; int g = glueType(mode); if (g >= 0) return g; return anchorType(mode); }
    if (mode == FM_NONE) return J_FRICTION;
    { int g = glueType(mode); if (g >= 0) return g; }
    if (ma == MT_GLASS || mb == MT_GLASS) return J_FRICTION;
    bool sa = isSteel(ma) || ma == MT_ALUM, sb = isSteel(mb) || mb == MT_ALUM;
    if (mode == FM_WELD && (sa || ma == MT_ENAMEL) && (sb || mb == MT_ENAMEL)) return J_FILLET;   // car bodies and machine housings are sheet steel
    if (sa && sb) return mode == FM_WELD ? J_FILLET : mode == FM_BRADS || mode == FM_STAPLES ? J_ANCHOR : J_BOLT;
    if (sa || sb) return anchorType(mode);
    switch (mode) { case FM_BRADS: return J_BRADS; case FM_STAPLES: return J_STAPLES; case FM_SPIKES: return J_SPIKES; case FM_SCREWS: return J_SCREWS; case FM_LAGS: return J_LAGS;
    case FM_THRUBOLT: return J_THRUBOLT; case FM_STRAPS: return J_STRAP; default: return J_NAILS; }
}
static bool springyWelds();   // on a mast site (guys.h)
// what a joint can take goes by the area where the two pieces really touch: so many newtons for each square inch of nailing,
// weld, glue or mortar. Twice the contact, twice the strength; cut a piece down and what is left of its joint is weaker
static void jointCapsFor(Joint& j, const Piece& A, const Piece* B) {
    int ma = A.mat, mb = B ? B->mat : -1; bool rebar = A.rebar && (!B || B->rebar);
    float e1 = tmax(j.e1, 0.005f), e2 = tmax(j.e2, 0.005f), Ar = e1 * e2, el = tmax(e1, e2);
    float comp = tmin(MATS[ma].comp, mb >= 0 ? MATS[mb].comp : ma == MT_CONCRETE && A.h.z > 0.6f ? 4e6f : 4e5f) * Ar;   // the ground bears about 400 kPa; a 4' thick mat goes down to bedrock
    bool dw = ma == MT_DRYWALL || mb == MT_DRYWALL || ma == MT_FOAM || mb == MT_FOAM;
    j.mu = (MATS[ma].masonry || (mb >= 0 && MATS[mb].masonry) || ma == MT_CONCRETE) ? 0.6f : 0.5f; j.nf = 0;
    float T = 0, S = 0, kn = 0, ks = 0;
    auto fast = [&](float sh, float wd, float kper, float sqin) { const float n = Ar / (sqin * INCH * INCH); j.nf = tmax(1, (int)(n + 0.5f)); T = n * wd; S = n * sh; kn = n * kper * 1.3f; ks = n * kper; };   // one fastener to every so many square inches
    switch (j.type) {
    case J_FRICTION: kn = 2e9f * Ar; ks = 0.5f * kn; break;
    case J_NAILS: fast(dw ? 300.f : 900.f, dw ? 120.f : 300.f, 1.5e6f, 4); break;
    case J_SCREWS: fast(dw ? 350.f : 1100.f, dw ? 250.f : 1500.f, 2e6f, 4); break;
    case J_ANCHOR: fast(4000, 3000, 8e6f, 16); break;
    case J_BOLT: fast(30000, 40000, 5e7f, 10); break;
    case J_GLUE: T = (dw ? 0.3e6f : 0.8e6f) * Ar; S = (dw ? 0.4e6f : 1.2e6f) * Ar; kn = 3e9f * Ar; ks = 1.2e9f * Ar; break;
    case J_MORTAR: T = (rebar ? 3e6f : 0.15e6f) * Ar; S = (rebar ? 1.5e6f : 0.3e6f) * Ar; kn = 5e9f * Ar; ks = 2e9f * Ar; break;
    case J_CONCRETE: T = (rebar ? 8e6f : 1.5e6f) * Ar; S = (rebar ? 5e6f : 2.5e6f) * Ar; kn = 1e10f * Ar; ks = 4e9f * Ar; break;
    case J_GROUNDCAST: T = (A.rebar ? 2e6f : 1e6f) * Ar; S = 1.5e6f * Ar; kn = 1e10f * Ar; ks = 4e9f * Ar; break;
    case J_FORM: T = S = 1e12f; kn = 1e10f * tmax(Ar, 0.01f); ks = 4e9f * tmax(Ar, 0.01f); comp = 1e12f; break;
    case J_WELD: T = S = 1e15f; kn = 1e10f; ks = 1e10f; comp = 1e15f; break;
    case J_SPLICE: T = 150e6f * Ar; S = 80e6f * Ar; kn = 5e10f * Ar; ks = 2e10f * Ar; break;   // welded clean through, nearly as strong as the plates: megatall frames only
    case J_MOMENT: T = 40e6f * Ar; S = 30e6f * Ar; kn = 5e10f * Ar; ks = 2e10f * Ar; break;   // welded flanges and a bolted web: a high-rise frame joint
    // per fastener: shear N, withdrawal N, stiffness N/m, and how many square inches of contact there are to each
    case J_BRADS: fast(dw ? 120.f : 220.f, dw ? 50.f : 80.f, 0.5e6f, 3); break;
    case J_STAPLES: fast(dw ? 180.f : 380.f, dw ? 90.f : 200.f, 0.8e6f, 2.5f); break;
    case J_SPIKES: fast(dw ? 300.f : 1900.f, dw ? 120.f : 700.f, 3e6f, 5); break;
    case J_LAGS: fast(dw ? 400.f : 4500.f, dw ? 300.f : 6000.f, 1e7f, 8); break;
    case J_THRUBOLT: fast(dw ? 500.f : 12000.f, dw ? 400.f : 20000.f, 2e7f, 8); break;
    case J_STRAP: fast(dw ? 400.f : 5000.f, dw ? 300.f : 6500.f, 1e7f, 8); break;   // hangers and ties: strong against uplift
    case J_ADHESIVE: T = (dw ? 0.35e6f : 1.6e6f) * Ar; S = (dw ? 0.45e6f : 2.2e6f) * Ar; kn = 4e9f * Ar; ks = 1.6e9f * Ar; break;
    case J_EPOXY: T = (dw ? 0.4e6f : 5e6f) * Ar; S = (dw ? 0.5e6f : 7e6f) * Ar; kn = 6e9f * Ar; ks = 2.4e9f * Ar; break;
    case J_FILLET: T = 60e6f * Ar; S = 45e6f * Ar; kn = 5e10f * Ar; ks = 2e10f * Ar; break;   // a fillet weld all the way round the patch
    case J_TAPE: T = 0.03e6f * Ar; S = 0.05e6f * Ar; kn = 3e8f * Ar; ks = 1e8f * Ar; break;
    }
    kn = tmax(kn, 2e5f); ks = tmax(ks, 1e5f);
    if (ma == MT_BUILTUP && (mb == MT_BUILTUP || mb == MT_CONCRETE) || mb == MT_BUILTUP && ma == MT_CONCRETE) { kn = tmax(kn, 1e12f * Ar); ks = tmax(ks, 4e11f * Ar); }   // milled ends bearing on each other, as stiff as the column
    if (springyWelds() && j.type == J_WELD && isSteel(ma) && isSteel(mb < 0 ? MT_CONCRETE : mb)) kn = ks = ma == MT_STEELW14 && mb == MT_STEELW14 ? 5.6e8f : ma == MT_HSS6 && mb == MT_HSS6 ? 1.2e8f : 1.5e8f;   // EA / L of the 20' members, which the solver itself takes as rigid
    float knRot = kn;   // turning stiffness stays the fasteners'; pushing straight in, the parts bear on each other like any contact
    bool mech = isMechJoint(j.type);
    if (mech || j.type == J_TAPE) kn = tmax(kn, 2e9f * Ar);
    float Mf = mech ? S / 6 : 0;   // fasteners also resist turning by shear across the patch
    j.T = T; j.S = S; j.Cc = comp; j.M1 = T * e2 / 5 + Mf * e2; j.M2 = T * e1 / 5 + Mf * e1; j.Tq = S * el / 4;
    j.kn = kn; j.ks = ks; j.kb1 = knRot * e2 * e2 / 12; j.kb2 = knRot * e1 * e1 / 12; j.kt = ks * (e1 * e1 + e2 * e2) / 12;
}
static void jointCaps(Joint& j) { jointCapsFor(j, g_P[j.a], j.b >= 0 ? &g_P[j.b] : 0); }
// "16 SQ IN WELD": what the info box and the ghost call each kind of joint
static const char* JT_NOUN[J_COUNT] = { "RESTING", "NAILED", "SCREWED", "GLUE", "MORTAR", "CAST", "ANCHORED", "BOLTED", "CAST TO GROUND", "FORMWORK", "WELD", "FRAME WELD",
    "BRADDED", "STAPLED", "SPIKED", "LAGGED", "THROUGH-BOLTED", "STRAPPED", "ADHESIVE", "EPOXY", "WELD", "TAPE", "FULL WELD" };
struct Hold { int n; float area, T, S; };   // all of a piece's joints of one kind together: how many spots, square inches, and newtons of pull and shear
static void addHold(Hold* h, const Joint& j) { if (j.type < 0 || j.type >= J_COUNT || j.type == J_FORM) return; Hold& q = h[j.type]; q.n++; q.area += j.e1 * j.e2 / (INCH * INCH); q.T += j.T; q.S += j.S; }
static std::string holdText(int t, const Hold& h) {
    auto num = [](float v) { char s[32]; if (v < 9.95f && fabsf(v - floorf(v + 0.5f)) > 0.05f) { snprintf(s, sizeof s, "%.1f", v); return std::string(s); } double r = v; if (r >= 1000) { double m = pow(10.0, floor(log10(r)) - 2); r = floor(r / m + 0.5) * m; } snprintf(s, sizeof s, "%.0f", r); std::string q = s; for (int k = (int)q.size() - 3; k > 0; k -= 3) q.insert(k, ","); return q; };
    std::string s = num(h.area) + " SQ IN " + JT_NOUN[t]; if (t == J_FRICTION || t == J_WELD) return s;   // (friction only holds as much as what presses on it)
    return s + ", HOLDS " + num(tmin(h.T, h.S) / 4.448f) + " LB"; }
// world-space point and frame given; stored in A's (and B's) local frames so they ride along with moving bodies
static int makeJoint(int a, int b, vec3 p, vec3 n, vec3 t1, vec3 t2, float e1, float e2, int type) {
    int ji; if (!g_freeJ.empty()) { ji = g_freeJ.back(); g_freeJ.pop_back(); } else { ji = (int)g_J.size(); g_J.push_back(Joint()); }
    Joint& j = g_J[ji]; j = Joint(); j.alive = true; j.a = a; j.b = b; j.type = type; const Piece& A = g_P[a];
    j.pA = mtmul(A.R, p - A.pos); j.nA = mtmul(A.R, n); j.t1A = mtmul(A.R, t1); j.t2A = mtmul(A.R, t2); j.e1 = e1; j.e2 = e2;
    if (b >= 0) { const Piece& B = g_P[b]; j.pB = mtmul(B.R, p - B.pos); } else j.pB = p;
    jointCaps(j); j.util = 0;
    g_P[a].joints.push_back(ji); if (b >= 0) g_P[b].joints.push_back(ji); g_topoDirty = true; return ji;
}
static void jointWorld(const Joint& j, vec3& p, vec3& n, vec3& t1, vec3& t2) { const Piece& A = g_P[j.a]; p = A.pos + A.R * j.pA; n = A.R * j.nA; t1 = A.R * j.t1A; t2 = A.R * j.t2A; }
static void unlinkJoint(int ji) {
    Joint& j = g_J[ji]; auto rm = [&](int pi) { if (pi < 0) return; std::vector<int>& v = g_P[pi].joints; for (size_t k = 0; k < v.size(); k++) if (v[k] == ji) { v[k] = v.back(); v.pop_back(); break; } };
    rm(j.a); rm(j.b); j.alive = false; g_freeJ.push_back(ji); g_topoDirty = true;
}
static void (*g_breakLog)(int ji) = nullptr; static int g_snapLog;
static void breakJoint(int ji, bool loud) {
    if (g_breakLog && g_J[ji].alive) g_breakLog(ji);
    Joint& j = g_J[ji]; if (!j.alive) return;
    if (loud && j.type != J_FRICTION && j.type != J_FORM) { vec3 p, n, t1, t2; jointWorld(j, p, n, t1, t2); emit(EV_JOINT, p, (float)j.nf, j.type, g_P[j.a].mat); g_breaksThisFrame++; }
    unlinkJoint(ji);
}

// ------------------------------------------------------------------ bodies
static void wakeBody(int b);
static void wakeNear(vec3 mn, vec3 mx, bool all = true);
static int allocBody() {
    int i; if (!g_freeB.empty()) { i = g_freeB.back(); g_freeB.pop_back(); } else { i = (int)g_B.size(); g_B.push_back(Body()); }
    Body& b = g_B[i]; std::vector<int> keep; keep.swap(b.pcs); keep.clear(); std::vector<RestLoad> kr; kr.swap(b.rest); kr.clear(); std::vector<RestOn> ks; ks.swap(b.sup); ks.clear(); b = Body(); b.pcs.swap(keep); b.rest.swap(kr); b.sup.swap(ks);
    static u32 ser = 0; b.ser = ++ser; b.alive = true; b.q = Q(1, 0, 0, 0); return i;
}
static void freeBody(int i) { Body& b = g_B[i]; if (!b.alive) return; if (b.settled) { b.settled = false; g_restChurn += (int)b.pcs.size(); } b.alive = false; b.pcs.clear(); b.rest.clear(); g_freeB.push_back(i); }
static void updateBodyPieces(Body& b) {
    mat3 R = qmat(b.q); b.invIw = R * b.invIl * mtrans(R); vec3 mn = V(1e9f, 1e9f, 1e9f), mx = -mn;
    for (int pi : b.pcs) { Piece& p = g_P[pi]; p.q = qnorm(qmul(b.q, p.lq)); p.R = qmat(p.q); p.pos = b.x + R * p.lpos; vec3 hh = aabbHalf(p); mn = vmin(mn, p.pos - hh); mx = vmax(mx, p.pos + hh); }
    if (b.sphere) { mn = b.x - V(b.radius, b.radius, b.radius); mx = b.x + V(b.radius, b.radius, b.radius); }
    b.mn = mn; b.mx = mx;
}
// gathers pieces (at their current world poses) into a new rigid body at rest in its own frame
static int newBody(const std::vector<int>& pcs, vec3 v, vec3 w, bool machine) {
    int bi = allocBody(); Body& b = g_B[bi]; b.pcs = pcs; b.machine = machine;
    float M = 0; vec3 com = V(0, 0, 0); for (int pi : pcs) { M += g_P[pi].mass; com += g_P[pi].pos * g_P[pi].mass; } com = com / tmax(M, 1e-6f);
    mat3 I = mzero();
    for (int pi : pcs) { Piece& p = g_P[pi]; vec3 d = boxInertiaDiag(p.h, p.mass);
        if (pcs.size() == 1) { const float lo = 0.06f * tmax(d.x, tmax(d.y, d.z)); for (int k = 0; k < 3; k++) d[k] = tmax(d[k], lo); }   // a lone board resists rolling about its length a bit more than a real one: jammed in a heap it would rattle forever
        mat3 D = M3(V(d.x, 0, 0), V(0, d.y, 0), V(0, 0, d.z)); mat3 Iw = p.R * D * mtrans(p.R); vec3 r = p.pos - com;
        Iw = Iw + mscale(mident(), p.mass * dot(r, r)) + mscale(outer(r, r), -p.mass); I = I + Iw; p.body = bi; p.lpos = r; p.lq = p.q; }
    b.born = g_simTime; b.m = M; b.invM = 1 / tmax(M, 1e-6f); b.x = com; b.q = Q(1, 0, 0, 0); b.Il = I; b.invIl = minv(I); b.v = v; b.w = w; b.sleeping = false; b.sleepT = 0; b.massDirty = false;
    updateBodyPieces(b); return bi;
}
// Only the body itself: whatever sleeps on top of it wakes by its own check, once this one has really moved. Waking all
// the neighbors (and theirs) meant one chip landing anywhere set a whole heap of rubble going again.
static int g_lost[6];   // for the self test: why sleepers lost their support: built thing gone, body gone, body replaced, body moved, or nothing to lose; [5]: hits on settled things
static void wakeBody(int bi) { if (bi < 0 || !g_B[bi].alive || !g_B[bi].sleeping) return; Body& b = g_B[bi]; if (b.settled) { b.settled = false; g_restChurn += (int)b.pcs.size(); } b.restT = 0; b.sleeping = false; b.judged = false; b.sleepT = b.anT = b.farT = 0; b.rest.clear(); b.sup.clear(); b.feet.clear(); }
// do the points it stands on still surround its center of gravity? Then it stays put, whatever else has gone from under it
static bool stillStands(const Body& b) {
    static std::vector<float> an; an.clear(); for (const Foot& f : b.feet) { const float x = f.p.x - b.x.x, z = f.p.z - b.x.z; if (x * x + z * z > 1e-6f) an.push_back(atan2f(z, x)); }
    if (an.size() < 3) return false; std::sort(an.begin(), an.end()); float gap = an[0] + 2 * PI - an.back(); for (size_t k = 1; k < an.size(); k++) gap = tmax(gap, an[k] - an[k - 1]); return gap < 2.9f; }
static void settleBody(int bi) { Body& b = g_B[bi]; b.settled = true; if (g_rgrid.head.empty()) g_rgrid.clear(); vec3 g = V(0.01f, 0.01f, 0.01f); for (int pi : b.pcs) { vec3 hh = aabbHalf(g_P[pi]) + g; g_rgrid.insert(pi, g_P[pi].pos - hh, g_P[pi].pos + hh); } g_restChurn += (int)b.pcs.size(); }
static void repackRest() {   // drops the entries of whatever has come loose since, and lays the rest out in order
    g_restChurn = 0; g_rgrid.clear(); vec3 g = V(0.01f, 0.01f, 0.01f); for (const Body& b : g_B) if (b.alive && b.settled) for (int pi : b.pcs) { vec3 hh = aabbHalf(g_P[pi]) + g; g_rgrid.insert(pi, g_P[pi].pos - hh, g_P[pi].pos + hh); } g_rgrid.pack(); }
static void wakeNear(vec3 mn, vec3 mx, bool all) {   // sleepers don't move, so the grid of the last step still has them where they are. all: settled things too
    static std::vector<int> hit; hit.clear(); g_dgrid.query(mn, mx, [&](int pi) { if (pi < (int)g_P.size() && g_P[pi].alive && g_P[pi].body >= 0) hit.push_back(g_P[pi].body); });
    for (int i : hit) { Body& o = g_B[i]; if (!o.alive || !o.sleeping || (o.settled && !all)) continue; if (o.mn.x > mx.x || o.mx.x < mn.x || o.mn.y > mx.y || o.mx.y < mn.y || o.mn.z > mx.z || o.mx.z < mn.z) continue; g_wakes[2]++; wakeBody((int)i); }
}
static void killPiece(int pi) {
    Piece& p = g_P[pi]; if (!p.alive) return;
    while (!p.joints.empty()) unlinkJoint(p.joints.back());
    vec3 hh = aabbHalf(p); wakeNear(p.pos - hh - V(0.1f, 0.1f, 0.1f), p.pos + hh + V(0.1f, 0.3f, 0.1f), false);   // settled things know what they lie on, and come loose when that goes
    if (p.body >= 0) { Body& b = g_B[p.body]; for (size_t k = 0; k < b.pcs.size(); k++) if (b.pcs[k] == pi) { b.pcs[k] = b.pcs.back(); b.pcs.pop_back(); break; } b.massDirty = true; }
    else g_staticDirty = true;
    p.alive = false; p.body = -1; g_freeP.push_back(pi); g_topoDirty = true;
}

// ------------------------------------------------------------------ contact geometry (shared by joints and collisions)
struct OBB { vec3 c; vec3 u[3]; vec3 e; };
struct CPt { vec3 p; float d; };
static OBB obbOf(const Piece& p, float grow = 0) { OBB o; o.c = p.pos; for (int i = 0; i < 3; i++) o.u[i] = mcol(p.R, i); o.e = collHalf(p) + V(grow, grow, grow); return o; }
// separating axis test with a clipped manifold. n points from A to B. Returns the number of points (0 = apart).
// Boxes up to `gap` apart also count, with negative depths: things about to meet are stopped at the surface, not behind it.
static int boxBox(const OBB& A, const OBB& B, vec3& nOut, CPt* out, float& depthOut, float gap = 0) {
    vec3 d = B.c - A.c; float Rm[3][3], AR[3][3];
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) { Rm[i][j] = dot(A.u[i], B.u[j]); AR[i][j] = fabsf(Rm[i][j]) + 1e-6f; }
    float best = 1e9f; int axis = -1; vec3 bn = V(0, 1, 0);
    for (int i = 0; i < 3; i++) { float ra = A.e[i], rb = B.e[0] * AR[i][0] + B.e[1] * AR[i][1] + B.e[2] * AR[i][2], dist = dot(d, A.u[i]), pen = ra + rb - fabsf(dist); if (pen < -gap) return 0; if (pen < best) { best = pen; axis = i; bn = dist < 0 ? -A.u[i] : A.u[i]; } }
    for (int j = 0; j < 3; j++) { float ra = A.e[0] * AR[0][j] + A.e[1] * AR[1][j] + A.e[2] * AR[2][j], rb = B.e[j], dist = dot(d, B.u[j]), pen = ra + rb - fabsf(dist); if (pen < -gap) return 0; if (pen < best - 0.02f * fabsf(best) - 0.0002f) { best = pen; axis = 3 + j; bn = dist < 0 ? -B.u[j] : B.u[j]; } }
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) {
        vec3 L = cross(A.u[i], B.u[j]); float l = len(L); if (l < 1e-3f) continue; L = L / l;
        float ra = A.e[0] * fabsf(dot(A.u[0], L)) + A.e[1] * fabsf(dot(A.u[1], L)) + A.e[2] * fabsf(dot(A.u[2], L)), rb = B.e[0] * fabsf(dot(B.u[0], L)) + B.e[1] * fabsf(dot(B.u[1], L)) + B.e[2] * fabsf(dot(B.u[2], L));
        float dist = dot(d, L), pen = ra + rb - fabsf(dist); if (pen < -gap) return 0; if (pen + fabsf(pen) * 0.05f + 0.002f < best) { best = pen; axis = 6 + i * 3 + j; bn = dist < 0 ? -L : L; } }
    nOut = bn; depthOut = best;
    if (axis < 6) {
        const OBB& Rf = axis < 3 ? A : B; const OBB& In = axis < 3 ? B : A; vec3 rn = axis < 3 ? bn : -bn; int rf = axis % 3;
        float sgn = dot(rn, Rf.u[rf]) > 0 ? 1.0f : -1.0f; vec3 rc = Rf.c + Rf.u[rf] * (Rf.e[rf] * sgn);
        int k = 0; float bd = -1; for (int i = 0; i < 3; i++) { float v = fabsf(dot(In.u[i], rn)); if (v > bd) { bd = v; k = i; } }
        float s = dot(In.u[k], rn) > 0 ? -1.0f : 1.0f; vec3 ic = In.c + In.u[k] * (In.e[k] * s); int a1 = (k + 1) % 3, a2 = (k + 2) % 3;
        vec3 ua = In.u[a1] * In.e[a1], ub = In.u[a2] * In.e[a2];
        vec3 poly[16], tmp[16]; int np = 4; poly[0] = ic + ua + ub; poly[1] = ic - ua + ub; poly[2] = ic - ua - ub; poly[3] = ic + ua - ub;
        int s1 = (rf + 1) % 3, s2 = (rf + 2) % 3;
        for (int pl = 0; pl < 4; pl++) {
            vec3 pn = (pl & 1) ? -Rf.u[pl < 2 ? s1 : s2] : Rf.u[pl < 2 ? s1 : s2]; float off = dot(pn, Rf.c) + Rf.e[pl < 2 ? s1 : s2];
            int nt = 0; for (int i = 0; i < np; i++) { vec3 a = poly[i], b = poly[(i + 1) % np]; float da = dot(pn, a) - off, db = dot(pn, b) - off;
                if (da <= 0) tmp[nt++] = a; if ((da <= 0) != (db <= 0) && nt < 15) { float t = da / (da - db); tmp[nt++] = a + (b - a) * t; } }
            np = tmin(nt, 12); for (int i = 0; i < np; i++) poly[i] = tmp[i]; if (!np) break;
        }
        int no = 0; for (int i = 0; i < np && no < 8; i++) { float dp = dot(rn, rc - poly[i]); if (dp < -tmax(gap, 0.004f)) continue; out[no].p = poly[i] + rn * (dp * 0.5f); out[no].d = dp; no++; }
        if (!no && best < 0) return 0;   // near, but not over each other
        if (!no) { out[0].p = (A.c + B.c) * 0.5f; out[0].d = best; no = 1; }
        return no;
    }
    int i = (axis - 6) / 3, j = (axis - 6) % 3;
    vec3 pa = A.c, pb = B.c; for (int k = 0; k < 3; k++) { if (k != i) pa += A.u[k] * (A.e[k] * (dot(A.u[k], bn) > 0 ? 1.0f : -1.0f)); if (k != j) pb += B.u[k] * (B.e[k] * (dot(B.u[k], bn) > 0 ? -1.0f : 1.0f)); }
    vec3 d1 = A.u[i], d2 = B.u[j], r = pa - pb; float b = dot(d1, d2), c = dot(d1, r), f = dot(d2, r), den = 1 - b * b; float s = den > 1e-6f ? (b * f - c) / den : 0; s = clampf(s, -A.e[i], A.e[i]); float t = clampf(f + s * b, -B.e[j], B.e[j]);
    out[0].p = ((pa + d1 * s) + (pb + d2 * t)) * 0.5f; out[0].d = best; return 1;
}

// ------------------------------------------------------------------ connecting a new piece to what it touches
static bool aabbPatch(const Piece& A, const Piece& B, vec3& p, vec3& n, vec3& t1, vec3& t2, float& e1, float& e2) {
    vec3 ha = aabbHalf(A), hb = aabbHalf(B), mnA = A.pos - ha, mxA = A.pos + ha, mnB = B.pos - hb, mxB = B.pos + hb; float o[3];
    for (int k = 0; k < 3; k++) { o[k] = tmin(mxA[k], mxB[k]) - tmax(mnA[k], mnB[k]); if (o[k] < -0.003f) return false; }
    int k = 0; for (int i = 1; i < 3; i++) if (o[i] < o[k]) k = i; if (o[k] > 0.03f) return false;
    int i = (k + 1) % 3, j = (k + 2) % 3; if (o[i] < 0.004f || o[j] < 0.004f) return false;
    vec3 e[3] = { V(1, 0, 0), V(0, 1, 0), V(0, 0, 1) }; float s = B.pos[k] > A.pos[k] ? 1.0f : -1.0f;
    n = e[k] * s; t1 = e[i]; t2 = e[j]; if (dot(cross(t1, t2), n) < 0) t2 = -t2; e1 = o[i]; e2 = o[j];
    for (int a = 0; a < 3; a++) p[a] = (tmax(mnA[a], mnB[a]) + tmin(mxA[a], mxB[a])) * 0.5f;
    return true;
}
static bool obbPatch(const Piece& A, const Piece& B, vec3& p, vec3& n, vec3& t1, vec3& t2, float& e1, float& e2) {
    OBB a = obbOf(A, 0.004f), b = obbOf(B, 0.004f); a.e = A.h + V(0.004f, 0.004f, 0.004f); b.e = B.h + V(0.004f, 0.004f, 0.004f);
    CPt pts[8]; float dep; int np = boxBox(a, b, n, pts, dep); if (!np || dep > 0.1f) return false;   // (the staves of a round wall run into each other a few inches at their corners)
    basis(n, t1, t2); vec3 c = V(0, 0, 0); for (int i = 0; i < np; i++) c += pts[i].p; c = c / (float)np;
    float mn1 = 1e9f, mx1 = -1e9f, mn2 = 1e9f, mx2 = -1e9f; for (int i = 0; i < np; i++) { float u = dot(pts[i].p - c, t1), w = dot(pts[i].p - c, t2); mn1 = tmin(mn1, u); mx1 = tmax(mx1, u); mn2 = tmin(mn2, w); mx2 = tmax(mx2, w); }
    e1 = mx1 - mn1; e2 = mx2 - mn2; if (tmin(e1, e2) < 0.004f && tmax(e1, e2) < 0.05f) return false; e1 = tmax(e1, 0.012f); e2 = tmax(e2, 0.012f);   // two staves of a ring meet along a mitered edge: a long thin seam still holds
    p = c; return true;
}
static bool overlapsAny(vec3 pos, vec3 hh, int ignore = -1) {   // for placement: does an axis-aligned box dig into anything?
    bool hit = false; u32 st = newStamp();
    auto test = [&](int qi) { if (hit || qi == ignore || g_stamp[qi] == st) return; g_stamp[qi] = st; const Piece& q = g_P[qi]; if (!q.alive) return;
        vec3 qh = aabbHalf(q); bool ov = true; for (int k = 0; k < 3; k++) if (fabsf(pos[k] - q.pos[k]) >= hh[k] + qh[k] - 0.004f) ov = false;
        if (ov) { if (axisAligned(q)) hit = true; else { Piece tmp; tmp.pos = pos; tmp.R = mident(); tmp.h = hh - V(0.004f, 0.004f, 0.004f); OBB a = obbOf(tmp), b = obbOf(q); a.e = tmp.h; b.e = q.h; vec3 n; CPt pt[8]; float d; if (boxBox(a, b, n, pt, d) && d > 0.004f) hit = true; } } };
    g_sgrid.query(pos - hh, pos + hh, test); g_dgrid.query(pos - hh, pos + hh, test); return hit;
}
// what a piece would be joined with if it were put here: the same patches connectPiece would find
static void previewHolds(const Piece& P, int mode, Hold* out) {
    vec3 hh = aabbHalf(P), g = V(0.01f, 0.01f, 0.01f); u32 st = newStamp(); auto look = [&](int qi) { if (g_stamp[qi] == st) return; g_stamp[qi] = st; const Piece& Q = g_P[qi]; if (!Q.alive || Q.item == IT_MACHINE) return; vec3 p, n, t1, t2; float e1, e2;
        if (!(axisAligned(P) && axisAligned(Q) ? aabbPatch(P, Q, p, n, t1, t2, e1, e2) : obbPatch(P, Q, p, n, t1, t2, e1, e2))) return; Joint j = Joint(); j.e1 = e1; j.e2 = e2; j.type = jointTypeFor(P.mat, Q.mat, mode); jointCapsFor(j, P, &Q); addHold(out, j); };
    g_sgrid.query(P.pos - hh - g, P.pos + hh + g, look); g_dgrid.query(P.pos - hh - g, P.pos + hh + g, look);
    if (P.pos.y - hh.y < 0.004f) { Joint j = Joint(); j.e1 = 2 * hh.x; j.e2 = 2 * hh.z; j.type = jointTypeFor(P.mat, -1, mode); jointCapsFor(j, P, 0); addHold(out, j); } }
static void connectPiece(int pi, int mode) {
    Piece& P = g_P[pi]; vec3 hh = aabbHalf(P); u32 st = newStamp(); std::vector<int> cand;
    auto add = [&](int qi) { if (qi == pi || g_stamp[qi] == st) return; g_stamp[qi] = st; if (g_P[qi].alive && g_P[qi].item != IT_MACHINE) cand.push_back(qi); };
    vec3 g = V(0.01f, 0.01f, 0.01f); g_sgrid.query(P.pos - hh - g, P.pos + hh + g, add); g_dgrid.query(P.pos - hh - g, P.pos + hh + g, add);
    for (int qi : cand) { const Piece& Q = g_P[qi]; vec3 p, n, t1, t2; float e1, e2; bool ok = (axisAligned(P) && axisAligned(Q)) ? aabbPatch(P, Q, p, n, t1, t2, e1, e2) : obbPatch(P, Q, p, n, t1, t2, e1, e2);
        if (!ok) continue; int t = jointTypeFor(P.mat, Q.mat, mode); makeJoint(pi, qi, p, n, t1, t2, e1, e2, t); }
    if (P.pos.y - hh.y < 0.004f) { vec3 n = V(0, -1, 0), t1 = V(1, 0, 0), t2 = V(0, 0, 1); if (dot(cross(t1, t2), n) < 0) t2 = -t2; makeJoint(pi, -1, V(P.pos.x, 0, P.pos.z), n, t1, t2, 2 * hh.x, 2 * hh.z, jointTypeFor(P.mat, -1, mode)); }
    if (P.mat == MT_CONCRETE && P.wet > 0 && P.pos.y - hh.y > 0.004f) { vec3 n = V(0, -1, 0), t1 = V(1, 0, 0), t2 = V(0, 0, 1); if (dot(cross(t1, t2), n) < 0) t2 = -t2; makeJoint(pi, -1, V(P.pos.x, P.pos.y - hh.y, P.pos.z), n, t1, t2, 2 * hh.x, 2 * hh.z, J_FORM); }
    g_topoDirty = true; g_staticDirty = true;
}

// ------------------------------------------------------------------ splitting pieces: saw cuts, snaps, shattering
// cuts piece pi across its local axis at coordinate s; joints follow the half they sit on (or are shared out)
static void splitPiece(int pi, int axis, float s, int* outA = 0, int* outB = 0) {
    Piece P = g_P[pi]; float h = P.h[axis]; s = clampf(s, -h + 0.015f, h - 0.015f); if (h < 0.025f) { if (outA) *outA = pi; if (outB) *outB = -1; return; }
    vec3 ax = mcol(P.R, axis); int part[2]; float lo[2] = { -h, s }, hi[2] = { s, h }; float off[2];
    std::vector<int> js = P.joints; P.joints.clear();
    for (int k = 0; k < 2; k++) {
        vec3 hk = P.h; hk[axis] = (hi[k] - lo[k]) * 0.5f; off[k] = (hi[k] + lo[k]) * 0.5f;
        int ni = allocPiece(); Piece& N = g_P[ni]; std::vector<int> keepJ; keepJ.swap(N.joints); keepJ.clear(); u32 ser = N.serial; N = P; N.joints.swap(keepJ); N.serial = ser; N.alive = true; N.tough = false;
        N.h = hk; N.pos = P.pos + ax * off[k]; N.mass = matMass(N); float fr = (hi[k] - lo[k]) / (2 * h); N.hpMax = P.hpMax * fr; N.hp = P.hp * fr; N.seed = rnd32(g_rng); N.comp = -1;
        if (P.body >= 0) { vec3 axl = qrot(P.lq, V(axis == 0 ? 1.0f : 0, axis == 1 ? 1.0f : 0, axis == 2 ? 1.0f : 0)); N.lpos = P.lpos + axl * off[k]; g_B[P.body].pcs.push_back(ni); g_B[P.body].massDirty = true; }
        part[k] = ni;
    }
    if (P.body >= 0) { Body& b = g_B[P.body]; for (size_t k = 0; k < b.pcs.size(); k++) if (b.pcs[k] == pi) { b.pcs[k] = b.pcs.back(); b.pcs.pop_back(); break; } }
    g_P[pi].joints.clear(); g_P[pi].alive = false; g_P[pi].body = -1; g_freeP.push_back(pi);
    for (int ji : js) {
        Joint& j = g_J[ji]; if (!j.alive) continue; bool isA = j.a == pi; vec3 lp = isA ? j.pA : j.pB;
        // the patch's half-length along the cut axis, in P's frame
        vec3 wp, wn, w1, w2;
        { // jointWorld needs A's pose; if A is the piece being cut it is no longer in g_P as alive, but its pose is still there
          const Piece& A = (j.a == pi) ? P : g_P[j.a]; wp = A.pos + A.R * j.pA; wn = A.R * j.nA; w1 = A.R * j.t1A; w2 = A.R * j.t2A; }
        float a1 = fabsf(dot(w1, ax)), a2 = fabsf(dot(w2, ax)); bool along1 = a1 > 0.9f, along2 = a2 > 0.9f; float ext = along1 ? j.e1 * 0.5f : along2 ? j.e2 * 0.5f : 0.0f;
        float c = lp[axis];
        if (c + ext <= s + 0.002f || c - ext >= s - 0.002f || ext < 0.01f) {
            int k = c < s ? 0 : 1; vec3 l2 = lp; l2[axis] -= off[k];
            if (j.a == pi) { j.a = part[k]; j.pA = l2; } else { j.b = part[k]; j.pB = l2; } g_P[part[k]].joints.push_back(ji); continue; }
        // straddles the cut: share it out
        float l0 = c - ext, l1 = c + ext; float len0 = s - l0, len1 = l1 - s; float je1 = j.e1, je2 = j.e2; int jt = j.type;
        int other = isA ? j.b : j.a; vec3 pW[2]; for (int k = 0; k < 2; k++) { float mid = k == 0 ? (l0 + s) * 0.5f : (s + l1) * 0.5f; pW[k] = wp + ax * (mid - c); }
        // remove the old joint from the other piece's list, then make two fresh joints
        if (other >= 0) { std::vector<int>& v = g_P[other].joints; for (size_t q = 0; q < v.size(); q++) if (v[q] == ji) { v[q] = v.back(); v.pop_back(); break; } }
        g_J[ji].alive = false; g_freeJ.push_back(ji);
        for (int k = 0; k < 2; k++) { float L = k == 0 ? len0 : len1; if (L < 0.004f) continue; float e1 = along1 ? L : je1, e2 = along2 ? L : je2;
            vec3 n = isA ? wn : -wn;   // makeJoint wants n from its first piece to its second: first = the new part
            makeJoint(part[k], other, pW[k], n, w1, w2, e1, e2, jt); }
    }
    for (int k = 0; k < 2; k++) for (int ji : g_P[part[k]].joints) jointCaps(g_J[ji]);
    if (outA) *outA = part[0]; if (outB) *outB = part[1];
    g_topoDirty = true; g_staticDirty = true;
}
// breaks a piece into fragments flying apart; tiny bits become particles (reported through events)
static void shatterPiece(int pi, vec3 vel, float spread, int depth = 0) {
    Piece& P = g_P[pi]; if (!P.alive || P.item == IT_MACHINE) return;
    while (!P.joints.empty()) unlinkJoint(P.joints.back());
    float mx = tmax(P.h.x, tmax(P.h.y, P.h.z)) * 2; int maxDepth = P.mat == MT_GLASS ? 3 : MATS[P.mat].masonry || P.mat == MT_CONCRETE ? 2 : isGypsum(P.mat) ? 2 : 1;
    int alive = (int)g_P.size() - (int)g_freeP.size(); if (alive > g_rubbleMax - 2000) maxDepth = 1;   // coarser rubble when there is a lot of it
    if (mx < 0.1f || depth >= maxDepth || alive > g_rubbleMax) {
        if (mx < 0.14f || (alive > g_rubbleMax && pieceVol(P) < 0.004f) || P.mat == MT_GLASS || (P.mat == MT_DRYWALL && depth >= 1)) { emit(EV_CRUMBLE, P.pos, pieceVol(P), P.mat, (int)(P.seed & 255)); killPiece(pi); return; }
        // cabinets, partitions and appliances are mostly air: what is left of them lies flat
        if (P.mat == MT_PARTITION || P.mat == MT_CASEWORK || P.mat == MT_ENAMEL) { int k = 0; for (int a = 1; a < 3; a++) if (P.h[a] < P.h[k]) k = a; if (P.h[k] > 0.03f) { P.h[k] = tmax(0.015f, P.h[k] * 0.35f); P.mass = matMass(P); } }
        if (alive > g_rubbleMax) P.tough = true;
        P.kick = vel + rndDir() * spread - bodyVelAt(P.body, P.pos); P.kickT = 0.4f; if (P.body >= 0) { g_B[P.body].massDirty = true; wakeBody(P.body); } g_topoDirty = true; return;
    }
    int ax = 0; for (int k = 1; k < 3; k++) if (P.h[k] > P.h[ax]) ax = k;
    float s = P.h[ax] * rnd(-0.35f, 0.35f); int a, b; splitPiece(pi, ax, s, &a, &b);
    if (a >= 0) shatterPiece(a, vel, spread, depth + 1); if (b >= 0) shatterPiece(b, vel, spread, depth + 1);
}

// ------------------------------------------------------------------ cables, wind and lean
#include "guys.h"

// ------------------------------------------------------------------ topology: who is connected to what
static void rebuildStaticGrid() {
    g_staticDirty = false; g_sgrid.clear();
    for (size_t i = 0; i < g_P.size(); i++) { const Piece& p = g_P[i]; if (!p.alive || p.body >= 0) continue; vec3 hh = aabbHalf(p); g_sgrid.insert((int)i, p.pos - hh, p.pos + hh); }
    g_sgrid.pack();
}
static std::vector<int> g_par;
static int findp(int i) { while (g_par[i] != i) { g_par[i] = g_par[g_par[i]]; i = g_par[i]; } return i; }
static void recomputeTopology() {
    for (size_t gi = 0; gi < g_guys.size(); gi++) for (int k = 0; k < 2; k++) if (g_guys[gi].alive && !rehook(g_guys[gi].e[k])) cutGuy((int)gi, (float)k);
    g_topoDirty = false; int n = (int)g_P.size(); g_par.resize(n); std::vector<char> gr(n, 0);
    for (int i = 0; i < n; i++) g_par[i] = i;
    for (size_t k = 0; k < g_J.size(); k++) { const Joint& j = g_J[k]; if (!j.alive) continue; if (!g_P[j.a].alive || (j.b >= 0 && !g_P[j.b].alive)) continue;
        if (j.b < 0) gr[j.a] = 1; else { int ra = findp(j.a), rb = findp(j.b); if (ra != rb) g_par[ra] = rb; } }
    std::vector<int> compOf(n, -1), rootComp(n, -1); std::vector<std::vector<int>> mem; std::vector<char> cg;
    for (int i = 0; i < n; i++) { if (!g_P[i].alive) continue; int r = findp(i); if (rootComp[r] < 0) { rootComp[r] = (int)mem.size(); mem.push_back(std::vector<int>()); cg.push_back(0); } int c = rootComp[r]; compOf[i] = c; mem[c].push_back(i); if (gr[i]) cg[c] = 1; }
    int nc = (int)mem.size(); std::vector<int> compBody(nc, -1); std::vector<char> dissolve(g_B.size(), 0);
    for (size_t bi = 0; bi < g_B.size(); bi++) { Body& b = g_B[bi]; if (!b.alive || b.sphere) continue;
        bool keep = !b.pcs.empty() && !b.massDirty; int c = -1;
        for (int pi : b.pcs) { if (!g_P[pi].alive) { keep = false; break; } if (c < 0) c = compOf[pi]; else if (compOf[pi] != c) { keep = false; break; } }
        if (keep && (c < 0 || cg[c] || mem[c].size() != b.pcs.size() || compBody[c] >= 0)) keep = false;
        if (keep) compBody[c] = (int)bi; else dissolve[bi] = 1; }
    // velocities for the bodies about to be made, from the bodies they come from (before those go away)
    struct NewB { int c; vec3 v, w; bool machine; }; std::vector<NewB> make;
    for (int c = 0; c < nc; c++) {
        if (cg[c]) { for (int pi : mem[c]) if (g_P[pi].body >= 0) { g_P[pi].body = -1; g_staticDirty = true; } continue; }
        if (compBody[c] >= 0) continue;
        for (int pi : mem[c]) if (g_P[pi].sway) bakeSway(g_P[pi]);
        float M = 0; vec3 P = V(0, 0, 0), com = V(0, 0, 0); int src = -2; bool machine = false;
        for (int pi : mem[c]) { const Piece& p = g_P[pi]; M += p.mass; com += p.pos * p.mass; int b = p.body; if (src == -2) src = b; else if (src != b) src = -3; if (p.item == IT_MACHINE) machine = true; }
        com = com / tmax(M, 1e-6f);
        for (int pi : mem[c]) { const Piece& p = g_P[pi]; vec3 v = bodyVelAt(p.body, p.pos); if (p.kickT > 0) v = v + p.kick; P += v * p.mass; }
        NewB nb; nb.c = c; nb.v = P / tmax(M, 1e-6f); nb.w = (src >= 0) ? g_B[src].w : V(0, 0, 0); nb.machine = machine;
        if (src < 0) { vec3 L = V(0, 0, 0); float I = 0; for (int pi : mem[c]) { const Piece& p = g_P[pi]; vec3 v = (p.kickT > 0 ? p.kick : V(0, 0, 0)) + bodyVelAt(p.body, p.pos); vec3 r = p.pos - com; L += cross(r, (v - nb.v) * p.mass); I += p.mass * (dot(r, r) + 0.05f); } nb.w = L / tmax(I, 1e-6f); }
        make.push_back(nb);
    }
    for (size_t bi = 0; bi < g_B.size(); bi++) if (dissolve[bi]) { for (int pi : g_B[bi].pcs) if (g_P[pi].alive && g_P[pi].body == (int)bi) g_P[pi].body = -1; freeBody((int)bi); }
    for (const NewB& nb : make) { int bi = newBody(mem[nb.c], nb.v, nb.w, nb.machine); compBody[nb.c] = bi; g_staticDirty = true; for (int pi : mem[nb.c]) g_P[pi].kickT = 0; }
    // solver groups
    static std::vector<Comp> old; old.clear(); old.swap(g_C); g_C.resize(nc);
    for (int c = 0; c < nc; c++) { Comp& C = g_C[c]; C.pcs.swap(mem[c]); C.grounded = cg[c] != 0; C.body = cg[c] ? -1 : compBody[c]; C.machine = false; C.dirty = true; C.converged = false; C.solving = false; C.its = 0; C.maxUtil = 0; C.res = 0; C.sig = 0; C.guyed = false;
        for (size_t k = 0; k < C.pcs.size(); k++) { Piece& p = g_P[C.pcs[k]]; p.comp = c; p.slot = (int)k; if (p.item == IT_MACHINE) C.machine = true; } }
    for (size_t k = 0; k < g_J.size(); k++) { const Joint& j = g_J[k]; if (!j.alive || !g_P[j.a].alive) continue; int c = g_P[j.a].comp; if (c >= 0) g_C[c].jts.push_back((int)k); }
    static std::vector<unsigned long long> gsig; gsig.assign(nc, 0ull);   // cables count toward what a group looks like: one gone, or gone slack, means solving it afresh
    for (size_t gi = 0; gi < g_guys.size(); gi++) { Guy& g = g_guys[gi]; if (!g.alive) continue; const Piece *A = &g_P[g.e[0].piece], *B = &g_P[g.e[1].piece]; g.both = A->body < 0 && B->body < 0; if (!g.both) g.slack = false;
        for (int k = 0; k < 2; k++) { const Piece& p = g_P[g.e[k].piece]; if (p.body >= 0 || p.comp < 0) continue; g_C[p.comp].guyed = true; if (g.both && !g.slack) gsig[p.comp] += (gi * 2 + k + 1) * 0x9e3779b97f4a7c15ull ^ (gi + 1) << 40; } }
    if (g_mast) for (Comp& C : g_C) if (C.grounded && C.pcs.size() > 250) for (int pi : C.pcs) if (g_P[pi].pos.y > 40) { C.guyed = true; break; }   // a mast that has lost every cable leans no less for it
    // a group that came through untouched keeps its place in the solve: rubble breaking somewhere else must not restart it
    static std::unordered_map<unsigned long long, int> was; was.clear(); for (size_t c = 0; c < old.size(); c++) if (old[c].sig) was[old[c].sig] = (int)c;
    for (int c = 0; c < nc; c++) { Comp& C = g_C[c]; if (C.pcs.size() < 2) continue;
        auto mix = [](unsigned long long v) { v ^= v >> 30; v *= 0xbf58476d1ce4e5b9ull; v ^= v >> 27; v *= 0x94d049bb133111ebull; return v ^ (v >> 31); };
        unsigned long long s = (C.grounded ? 1 : 2) + gsig[c]; for (int pi : C.pcs) s += mix(((unsigned long long)g_P[pi].serial << 20) + pi + 1);
        for (int ji : C.jts) { const Joint& j = g_J[ji]; u32 kb; memcpy(&kb, &j.kn, 4); s += mix(((unsigned long long)ji << 32 | kb) ^ mix((unsigned long long)(j.a + 1) << 24 ^ (unsigned long long)(j.b + 2))); }
        C.sig = s ? s : 1; auto f = was.find(C.sig); if (f == was.end()) continue; Comp& O = old[f->second];
        C.dirty = O.dirty; C.converged = O.converged; C.solving = O.solving; C.its = O.its; C.maxUtil = O.maxUtil; C.res = O.res; C.lastF.swap(O.lastF); C.cgP.swap(O.cgP); C.gf.swap(O.gf); C.acc = O.acc; C.alp = O.alp; }
    if (g_staticDirty) rebuildStaticGrid();
}

// ------------------------------------------------------------------ the structural solver
struct JW { int ia, ib, j; double rA[3], rB[3], n[3], t1[3], t2[3], kn, ks, kb1, kb2, kt; };
static inline void dcross(const double* a, const double* b, double* o) { o[0] = a[1] * b[2] - a[2] * b[1]; o[1] = a[2] * b[0] - a[0] * b[2]; o[2] = a[0] * b[1] - a[1] * b[0]; }
static inline double ddot(const double* a, const double* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
static inline void d3(vec3 v, double* o) { o[0] = v.x; o[1] = v.y; o[2] = v.z; }
static void jwForce(const JW& w, const double* x, double* f, double* m) {   // spring force f (+ on A at the joint point) and couple m for displacement x
    const double* xa = x + 6 * w.ia; double c[3], dA[3], dB[3] = { 0, 0, 0 }, phi[3];
    dcross(w.rA, xa + 3, c); for (int k = 0; k < 3; k++) dA[k] = xa[k] - c[k];
    if (w.ib >= 0) { const double* xb = x + 6 * w.ib; dcross(w.rB, xb + 3, c); for (int k = 0; k < 3; k++) { dB[k] = xb[k] - c[k]; phi[k] = xb[3 + k] - xa[3 + k]; } } else for (int k = 0; k < 3; k++) phi[k] = -xa[3 + k];
    double d[3] = { dB[0] - dA[0], dB[1] - dA[1], dB[2] - dA[2] }; double dn = ddot(w.n, d);
    for (int k = 0; k < 3; k++) f[k] = w.ks * d[k] + (w.kn - w.ks) * dn * w.n[k];
    double p1 = ddot(w.t1, phi), p2 = ddot(w.t2, phi), pn = ddot(w.n, phi);
    for (int k = 0; k < 3; k++) m[k] = w.kb1 * p1 * w.t1[k] + w.kb2 * p2 * w.t2[k] + w.kt * pn * w.n[k];
}
struct SecLoad { vec3 r, f, c, e; };   // in the piece's frame; e = half size of the bearing patch along each local axis (spread evenly)
struct Nb { int n, b; };   // a neighbor, and the 6x6 block coupling the two: index * 2, + 1 when it is stored the other way round
struct ElimPiece { int i, s, e; double Di[36]; }; struct ElimW { int j; double W[36]; };
// everything one solve needs. A big structure keeps its own between frames (sig says whose it is)
struct SolveScratch {
    std::vector<vec3> pos; std::vector<mat3> rot;   // where each piece is, in the frame the solve is done in
    std::vector<JW> jw; std::vector<double> x, f, g, kreg;
    // direct part: pieces with few neighbors are eliminated outright, in this order
    std::vector<std::vector<Nb>> adj; std::vector<double> D, bk; std::vector<ElimPiece> el; std::vector<ElimW> ew; std::vector<char> gone;
    // what is left, the core, is solved by conjugate gradients
    int m = 0; std::vector<int> core, cidx; std::vector<double> cx, cf, r, z, p, Ap, Minv;
    int na = 0; std::vector<int> agg, first; std::vector<double> off, L, cr, crT;   // the coarse level over the core
    std::vector<std::vector<SecLoad>> secL; unsigned long long sig = 0; u32 used = 0; SpinBarrier bar; };
static void inv6(double* a) {   // in place, Gauss-Jordan with partial pivoting
    double m[6][12]; for (int i = 0; i < 6; i++) for (int j = 0; j < 12; j++) m[i][j] = j < 6 ? a[i * 6 + j] : (j - 6 == i ? 1.0 : 0.0);
    for (int c = 0; c < 6; c++) { int p = c; for (int r = c + 1; r < 6; r++) if (fabs(m[r][c]) > fabs(m[p][c])) p = r; if (p != c) for (int j = 0; j < 12; j++) { double t = m[c][j]; m[c][j] = m[p][j]; m[p][j] = t; }
        double d = m[c][c]; if (fabs(d) < 1e-30) d = 1e-30; double id = 1 / d; for (int j = 0; j < 12; j++) m[c][j] *= id;
        for (int r = 0; r < 6; r++) if (r != c) { double f = m[r][c]; if (f != 0) for (int j = 0; j < 12; j++) m[r][j] -= f * m[c][j]; } }
    for (int i = 0; i < 6; i++) for (int j = 0; j < 6; j++) a[i * 6 + j] = m[i][j + 6];
}
static void addBlock(double* B, const double* r, double s, const JW& w) {   // B += J^T KT J + KR for one end; J = [s I, s'[r]x]
    double KT[9], KR[9]; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) { KT[i * 3 + j] = (i == j ? w.ks : 0) + (w.kn - w.ks) * w.n[i] * w.n[j]; KR[i * 3 + j] = w.kb1 * w.t1[i] * w.t1[j] + w.kb2 * w.t2[i] * w.t2[j] + w.kt * w.n[i] * w.n[j]; }
    double X[9] = { 0, -r[2], r[1], r[2], 0, -r[0], -r[1], r[0], 0 }; if (s > 0) for (int i = 0; i < 9; i++) X[i] = -X[i];   // A: +[rA]x, B: -[rB]x
    double J[3][6]; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) { J[i][j] = i == j ? s : 0; J[i][3 + j] = X[i * 3 + j]; }
    double KJ[3][6]; for (int i = 0; i < 3; i++) for (int j = 0; j < 6; j++) KJ[i][j] = KT[i * 3] * J[0][j] + KT[i * 3 + 1] * J[1][j] + KT[i * 3 + 2] * J[2][j];
    for (int i = 0; i < 6; i++) for (int j = 0; j < 6; j++) B[i * 6 + j] += J[0][i] * KJ[0][j] + J[1][i] * KJ[1][j] + J[2][i] * KJ[2][j];
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) B[(3 + i) * 6 + 3 + j] += KR[i * 3 + j];
}
static double dotN(const double* a, const double* b, int n) {
    __m128d s0 = _mm_setzero_pd(), s1 = s0, s2 = s0, s3 = s0; int i = 0;
    for (; i + 8 <= n; i += 8) { s0 = _mm_add_pd(s0, _mm_mul_pd(_mm_loadu_pd(a + i), _mm_loadu_pd(b + i))); s1 = _mm_add_pd(s1, _mm_mul_pd(_mm_loadu_pd(a + i + 2), _mm_loadu_pd(b + i + 2)));
        s2 = _mm_add_pd(s2, _mm_mul_pd(_mm_loadu_pd(a + i + 4), _mm_loadu_pd(b + i + 4))); s3 = _mm_add_pd(s3, _mm_mul_pd(_mm_loadu_pd(a + i + 6), _mm_loadu_pd(b + i + 6))); }
    s0 = _mm_add_pd(_mm_add_pd(s0, s1), _mm_add_pd(s2, s3)); double t[2]; _mm_storeu_pd(t, s0); double s = t[0] + t[1]; for (; i < n; i++) s += a[i] * b[i]; return s;
}
// The coarse level. Plain CG passes news one piece per step, so a tall frame needs thousands of steps. Here the pieces are
// also lumped into room-sized blocks that move as rigid bodies; that little system is factored outright and solved every
// step, which carries the weight of the whole building down to the ground at once.
static void buildCoarse(SolveScratch& S) {
    const int np = S.m; S.na = 0; if (np < 2) return; auto at = [&](int k) { return S.pos[S.core[k]]; };
    vec3 mn = V(1e9f, 1e9f, 1e9f), mx = -mn; for (int k = 0; k < np; k++) { mn = vmin(mn, at(k)); mx = vmax(mx, at(k)); }
    vec3 e = mx - mn; const int MAXA = 100; const bool each = np <= MAXA; float cell = 2.5f; std::vector<std::pair<int, int>> key(np);
    int ord[3] = { 0, 1, 2 }; for (int a = 0; a < 3; a++) for (int b = a + 1; b < 3; b++) if (e[ord[b]] > e[ord[a]]) { int t = ord[a]; ord[a] = ord[b]; ord[b] = t; }   // slices across the longest side: a narrow band
    for (;; cell *= 1.2f) { for (int k = 0; k < np; k++) { vec3 d = (at(k) - mn) / cell; int c[3] = { tmin((int)d.x, 1000), tmin((int)d.y, 1000), tmin((int)d.z, 1000) }; key[k] = std::make_pair((c[ord[0]] << 20) + (c[ord[1]] << 10) + c[ord[2]], k); }
        std::sort(key.begin(), key.end()); int n = 0; for (int k = 0; k < np; k++) if (!k || key[k].first != key[k - 1].first) n++; if (n <= MAXA) break; }
    if (each) for (int k = 0; k < np; k++) key[k].first = k;   // few enough: every piece is its own block, and this alone is the exact answer
    S.agg.resize(np); S.off.resize(np * 3); int na = -1; for (int k = 0; k < np; k++) { if (!k || key[k].first != key[k - 1].first) na++; S.agg[key[k].second] = na; } na++;
    std::vector<double> cen(na * 4, 0.0); for (int k = 0; k < np; k++) { double* c = &cen[S.agg[k] * 4]; vec3 q = at(k); c[0] += q.x; c[1] += q.y; c[2] += q.z; c[3] += 1; }
    for (int a = 0; a < na; a++) for (int k = 0; k < 3; k++) cen[a * 4 + k] /= cen[a * 4 + 3];
    int n = na * 6; S.L.assign((size_t)n * n, 0.0); double* A = S.L.data(); S.first.resize(n); std::vector<int> fb(na); for (int a = 0; a < na; a++) fb[a] = a;
    for (int k = 0; k < np; k++) { int a = S.agg[k]; vec3 q = at(k); double* o = &S.off[k * 3]; o[0] = q.x - cen[a * 4]; o[1] = q.y - cen[a * 4 + 1]; o[2] = q.z - cen[a * 4 + 2]; }
    // P^T K P, where P moves a piece rigidly with its block
    auto add = [&](int i, int j, const double* K, bool flip) { int a = S.agg[i], b = S.agg[j]; if (a < b) return; fb[a] = tmin(fb[a], b); const double *oi = &S.off[3 * i], *oj = &S.off[3 * j]; double T[6][6], U[6][6];
        for (int r = 0; r < 6; r++) { double k[6]; for (int c = 0; c < 6; c++) k[c] = flip ? K[c * 6 + r] : K[r * 6 + c]; double m[3]; dcross(oj, k, m); for (int c = 0; c < 3; c++) { T[r][c] = k[c]; T[r][3 + c] = k[3 + c] + m[c]; } }
        for (int c = 0; c < 6; c++) { double k[3] = { T[0][c], T[1][c], T[2][c] }, m[3]; dcross(oi, k, m); for (int r = 0; r < 3; r++) { U[r][c] = k[r]; U[3 + r][c] = T[3 + r][c] + m[r]; } }
        for (int r = 0; r < 6; r++) for (int c = 0; c < 6; c++) A[(size_t)(a * 6 + r) * n + b * 6 + c] += U[r][c]; };
    for (int k = 0; k < np; k++) { int i = S.core[k]; add(k, k, &S.D[36 * i], false); for (const Nb& q : S.adj[i]) add(k, S.cidx[q.n], &S.bk[(size_t)(q.b >> 1) * 36], q.b & 1); }
    for (int i = 0; i < n; i++) S.first[i] = fb[i / 6] * 6;
    for (int i = 0; i < n; i++) { double* Li = A + (size_t)i * n; int fi = S.first[i];   // Cholesky inside the envelope
        for (int j = fi; j < i; j++) { const double* Lj = A + (size_t)j * n; int k0 = tmax(fi, S.first[j]); Li[j] = (Li[j] - dotN(Li + k0, Lj + k0, j - k0)) / Lj[j]; }
        double d = Li[i] - dotN(Li + fi, Li + fi, i - fi); if (!(d > 1e-12 * Li[i])) return;   // not safely positive: do without
        Li[i] = sqrt(d); }
    S.na = na; S.cr.assign(n, 0.0);
}
static void coarseSolve(SolveScratch& S) {
    int n = S.na * 6; const double* A = S.L.data(); double* c = S.cr.data();
    for (int i = 0; i < n; i++) { const double* Li = A + (size_t)i * n; int f = S.first[i]; c[i] = (c[i] - dotN(Li + f, c + f, i - f)) / Li[i]; }
    for (int i = n - 1; i >= 0; i--) { const double* Li = A + (size_t)i * n; c[i] /= Li[i]; double v = c[i]; for (int k = S.first[i]; k < i; k++) c[k] -= Li[k] * v; }
}
static inline void subAtB(double* C, const double* A, const double* B) {   // C -= A^T B
    __m128d c[18]; for (int i = 0; i < 18; i++) c[i] = _mm_loadu_pd(C + i * 2);
    for (int k = 0; k < 6; k++) { __m128d b0 = _mm_loadu_pd(B + k * 6), b1 = _mm_loadu_pd(B + k * 6 + 2), b2 = _mm_loadu_pd(B + k * 6 + 4);
        for (int i = 0; i < 6; i++) { __m128d a = _mm_set1_pd(A[k * 6 + i]); c[i * 3] = _mm_sub_pd(c[i * 3], _mm_mul_pd(a, b0)); c[i * 3 + 1] = _mm_sub_pd(c[i * 3 + 1], _mm_mul_pd(a, b1)); c[i * 3 + 2] = _mm_sub_pd(c[i * 3 + 2], _mm_mul_pd(a, b2)); } }
    for (int i = 0; i < 18; i++) _mm_storeu_pd(C + i * 2, c[i]);
}
static inline void mulV(const double* M, const double* x, double* y, double s) { for (int i = 0; i < 6; i++) { const double* m = M + i * 6; y[i] += s * (m[0] * x[0] + m[1] * x[1] + m[2] * x[2] + m[3] * x[3] + m[4] * x[4] + m[5] * x[5]); } }
static inline void mulTV(const double* M, const double* x, double* y, double s) { for (int k = 0; k < 6; k++) { const double* m = M + k * 6; double a = s * x[k]; for (int i = 0; i < 6; i++) y[i] += m[i] * a; } }
static double* pairBlock(SolveScratch& S, int a, int b, bool& flip) {   // the block coupling a and b, made if there is none yet
    bool sw = S.adj[a].size() > S.adj[b].size(); int u = sw ? b : a, v = sw ? a : b;
    for (const Nb& q : S.adj[u]) if (q.n == v) { flip = ((q.b & 1) != 0) != sw; return &S.bk[(size_t)(q.b >> 1) * 36]; }
    int id = (int)(S.bk.size() / 36); S.bk.resize(S.bk.size() + 36, 0.0); Nb qa = { b, id * 2 }, qb = { a, id * 2 + 1 }; S.adj[a].push_back(qa); S.adj[b].push_back(qb); flip = false; return &S.bk[(size_t)id * 36];
}
// A furnished building is mostly things that hang off a few others: a chair on a floor, a pane in a wall, a brick panel on a
// slab. Those are eliminated exactly, least connected first (block Cholesky by minimum degree), which leaves only the
// skeleton - slabs, beams, columns - for the iteration.
static void factorFrame(SolveScratch& S, int np) {
    if ((int)S.adj.size() < np) S.adj.resize(np); for (int i = 0; i < np; i++) S.adj[i].clear(); S.bk.clear(); S.el.clear(); S.ew.clear(); S.gone.assign(np, 0); S.D.assign((size_t)np * 36, 0.0);
    for (int k = 0; k < np; k++) for (int q = 0; q < 6; q++) S.D[k * 36 + q * 7] = S.kreg[6 * k + q];
    for (const JW& w : S.jw) { addBlock(&S.D[w.ia * 36], w.rA, -1, w); if (w.ib < 0) continue; addBlock(&S.D[w.ib * 36], w.rB, 1, w);
        double J[2][3][6]; for (int s = 0; s < 2; s++) { double g = s ? -1 : 1; const double* q = s ? w.rB : w.rA; double X[9] = { 0, -q[2], q[1], q[2], 0, -q[0], -q[1], q[0], 0 }; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) { J[s][i][j] = i == j ? -g : 0; J[s][i][3 + j] = g * X[i * 3 + j]; } }
        double M[36], KJ[3][6]; for (int i = 0; i < 3; i++) for (int j = 0; j < 6; j++) { KJ[i][j] = 0; for (int k = 0; k < 3; k++) KJ[i][j] += ((i == k ? w.ks : 0) + (w.kn - w.ks) * w.n[i] * w.n[k]) * J[1][k][j]; }
        for (int i = 0; i < 6; i++) for (int j = 0; j < 6; j++) { M[i * 6 + j] = J[0][0][i] * KJ[0][j] + J[0][1][i] * KJ[1][j] + J[0][2][i] * KJ[2][j]; if (i > 2 && j > 2) M[i * 6 + j] -= w.kb1 * w.t1[i - 3] * w.t1[j - 3] + w.kb2 * w.t2[i - 3] * w.t2[j - 3] + w.kt * w.n[i - 3] * w.n[j - 3]; }
        bool fl; double* B = pairBlock(S, w.ia, w.ib, fl); for (int i = 0; i < 6; i++) for (int j = 0; j < 6; j++) B[i * 6 + j] += fl ? M[j * 6 + i] : M[i * 6 + j]; }
    const int K = np <= 60 ? 60 : 8; static std::vector<int> bucket[61]; for (int d = 0; d <= K; d++) bucket[d].clear();
    for (int i = 0; i < np; i++) if ((int)S.adj[i].size() <= K) bucket[S.adj[i].size()].push_back(i);
    static std::vector<double> A;
    for (int d = 0; d <= K;) { if (bucket[d].empty()) { d++; continue; } int i = bucket[d].back(); bucket[d].pop_back(); if (S.gone[i] || (int)S.adj[i].size() != d) continue;
        S.gone[i] = 1; ElimPiece E; E.i = i; memcpy(E.Di, &S.D[(size_t)i * 36], sizeof E.Di); inv6(E.Di); for (int r = 0; r < 6; r++) for (int c = r + 1; c < 6; c++) E.Di[r * 6 + c] = E.Di[c * 6 + r] = 0.5 * (E.Di[r * 6 + c] + E.Di[c * 6 + r]);
        E.s = (int)S.ew.size(); A.resize(d * 36 + 36); S.ew.resize(E.s + d); E.e = E.s + d;
        for (int t = 0; t < d; t++) { Nb q = S.adj[i][t]; const double* B = &S.bk[(size_t)(q.b >> 1) * 36]; double* a = &A[t * 36]; if (q.b & 1) { for (int r = 0; r < 6; r++) for (int c = 0; c < 6; c++) a[r * 6 + c] = B[c * 6 + r]; } else memcpy(a, B, 36 * sizeof(double));
            ElimW& W = S.ew[E.s + t]; W.j = q.n; for (int r = 0; r < 6; r++) for (int c = 0; c < 6; c++) { double s = 0; for (int k = 0; k < 6; k++) s += E.Di[r * 6 + k] * a[k * 6 + c]; W.W[r * 6 + c] = s; }
            std::vector<Nb>& L = S.adj[q.n]; for (size_t k = 0; k < L.size(); k++) if (L[k].n == i) { L[k] = L.back(); L.pop_back(); break; } }
        for (int t = 0; t < d; t++) { int j = S.ew[E.s + t].j; subAtB(&S.D[(size_t)j * 36], &A[t * 36], S.ew[E.s + t].W);
            for (int u = t + 1; u < d; u++) { int k = S.ew[E.s + u].j; bool fl; double* B = pairBlock(S, j, k, fl); if (fl) subAtB(B, &A[u * 36], S.ew[E.s + t].W); else subAtB(B, &A[t * 36], S.ew[E.s + u].W); } }
        for (int t = E.s; t < E.e; t++) { int j = S.ew[t].j, dj = (int)S.adj[j].size(); if (dj <= K) { bucket[dj].push_back(j); d = tmin(d, dj); } }
        S.el.push_back(E); }
    S.core.clear(); S.cidx.assign(np, -1); for (int i = 0; i < np; i++) if (!S.gone[i]) { S.cidx[i] = (int)S.core.size(); S.core.push_back(i); }
    S.m = (int)S.core.size(); S.Minv.resize((size_t)S.m * 36); for (int k = 0; k < S.m; k++) { memcpy(&S.Minv[(size_t)k * 36], &S.D[(size_t)S.core[k] * 36], 36 * sizeof(double)); inv6(&S.Minv[(size_t)k * 36]); }
    buildCoarse(S);
}
static double cgSolve(SolveScratch& S, int np, int nt, double fn, double tol, double deadline, bool resume, bool& conv, int& its);
// K x = f with the pieces' own unknowns: down through the eliminated ones, the core, and back up
static double frameSolve(SolveScratch& S, int nt, double tol, double deadline, bool resume, bool& conv, int& its) {
    const int m = S.m, N = (int)S.f.size(); S.g = S.f; double fn = sqrt(dotN(S.f.data(), S.f.data(), N)) + 1e-9, res = 0;
    for (const ElimPiece& E : S.el) { const double* gi = &S.g[6 * E.i]; for (int t = E.s; t < E.e; t++) mulTV(S.ew[t].W, gi, &S.g[6 * S.ew[t].j], -1); }
    S.cx.resize(6 * m); S.cf.resize(6 * m); S.r.resize(6 * m); S.z.resize(6 * m); S.p.resize(6 * m); S.Ap.resize(6 * m);
    for (int k = 0; k < m; k++) for (int q = 0; q < 6; q++) { S.cx[6 * k + q] = S.x[6 * S.core[k] + q]; S.cf[6 * k + q] = S.g[6 * S.core[k] + q]; }
    conv = true; if (m) res = cgSolve(S, m, nt, fn, tol, deadline, resume, conv, its);
    for (int k = 0; k < m; k++) for (int q = 0; q < 6; q++) S.x[6 * S.core[k] + q] = S.cx[6 * k + q];
    for (int k = (int)S.el.size() - 1; k >= 0; k--) { const ElimPiece& E = S.el[k]; double* xi = &S.x[6 * E.i]; for (int q = 0; q < 6; q++) xi[q] = 0; mulV(E.Di, &S.g[6 * E.i], xi, 1); for (int t = E.s; t < E.e; t++) mulV(S.ew[t].W, &S.x[6 * S.ew[t].j], xi, -1); }
    return res;
}
// conjugate gradients on nt threads until the residual is below tol or time runs out; returns the relative residual
static double cgSolve(SolveScratch& S, int np, int nt, double fn, double tol, double deadline, bool resume, bool& conv, int& its) {
    const int nc = S.na * 6; if (S.na) S.crT.assign((size_t)nc * nt, 0.0); S.bar.n = nt; S.bar.count = 0;
    struct Sum { double v[8]; }; Sum part[16]; double rn = 0, rz = 0, al = 0, be = 0; bool stop = false; int it0 = 0; conv = false;
    auto total = [&](int q) { double s = 0; for (int t = 0; t < nt; t++) s += part[t].v[q]; return s; };
    auto work = [&](int tid) {
        if (tid >= nt) return; const int a = np * tid / nt, b = np * (tid + 1) / nt; Sum& me = part[tid];
        auto mul = [&](const double* x, double* y) { for (int k = a; k < b; k++) { double* v = y + 6 * k; for (int q = 0; q < 6; q++) v[q] = 0; int i = S.core[k]; mulV(&S.D[(size_t)i * 36], x + 6 * k, v, 1);
            for (const Nb& q : S.adj[i]) { const double* B = &S.bk[(size_t)(q.b >> 1) * 36]; if (q.b & 1) mulTV(B, x + 6 * S.cidx[q.n], v, 1); else mulV(B, x + 6 * S.cidx[q.n], v, 1); } } };
        const bool exact = S.na == np;   // the coarse level is the whole core: its answer needs no help
        auto prec = [&]() {
            if (exact) memset(&S.z[6 * a], 0, 6 * (b - a) * sizeof(double)); else for (int k = a; k < b; k++) { const double* M = &S.Minv[k * 36]; const double* in = &S.r[6 * k]; for (int i = 0; i < 6; i++) S.z[6 * k + i] = M[i * 6] * in[0] + M[i * 6 + 1] * in[1] + M[i * 6 + 2] * in[2] + M[i * 6 + 3] * in[3] + M[i * 6 + 4] * in[4] + M[i * 6 + 5] * in[5]; }
            if (S.na) { double* c = &S.crT[(size_t)nc * tid]; memset(c, 0, nc * sizeof(double));
                for (int k = a; k < b; k++) { const double* f = &S.r[6 * k]; double m[3]; dcross(&S.off[3 * k], f, m); double* v = c + S.agg[k] * 6; for (int q = 0; q < 3; q++) { v[q] += f[q]; v[3 + q] += f[3 + q] + m[q]; } }
                S.bar.wait(); if (tid == 0) { for (int i = 0; i < nc; i++) { double s = 0; for (int t = 0; t < nt; t++) s += S.crT[(size_t)nc * t + i]; S.cr[i] = s; } coarseSolve(S); } S.bar.wait();
                for (int k = a; k < b; k++) { const double* v = &S.cr[S.agg[k] * 6]; double m[3]; dcross(v + 3, &S.off[3 * k], m); for (int q = 0; q < 3; q++) { S.z[6 * k + q] += v[q] + m[q]; S.z[6 * k + 3 + q] += v[3 + q]; } } }
            me.v[0] = dotN(&S.r[6 * a], &S.z[6 * a], 6 * (b - a)); };
        mul(S.cx.data(), S.Ap.data()); for (int i = 6 * a; i < 6 * b; i++) S.r[i] = S.cf[i] - S.Ap[i];
        me.v[1] = dotN(&S.r[6 * a], &S.r[6 * a], 6 * (b - a)); S.bar.wait();
        if (tid == 0) { rn = sqrt(total(1)); conv = rn / fn < tol; } S.bar.wait(); if (conv) return;
        prec(); S.bar.wait(); if (tid == 0) rz = total(0); if (!resume) memcpy(&S.p[6 * a], &S.z[6 * a], 6 * (b - a) * sizeof(double)); S.bar.wait();
        for (;;) {
            mul(S.p.data(), S.Ap.data()); me.v[3] = dotN(&S.p[6 * a], &S.Ap[6 * a], 6 * (b - a)); me.v[4] = dotN(&S.r[6 * a], &S.p[6 * a], 6 * (b - a)); S.bar.wait();
            // exact line search along p: it can only lower the energy, so a direction carried over from an earlier frame is safe
            if (tid == 0) { double pAp = total(3); it0++; if (!(pAp > 0)) { stop = true; al = 0; } else al = total(4) / pAp; } S.bar.wait(); if (stop) return;
            for (int i = 6 * a; i < 6 * b; i++) { S.cx[i] += al * S.p[i]; S.r[i] -= al * S.Ap[i]; }
            me.v[1] = dotN(&S.r[6 * a], &S.r[6 * a], 6 * (b - a)); S.bar.wait();
            if (tid == 0) { rn = sqrt(total(1)); conv = rn / fn < tol; } S.bar.wait(); if (conv) return;
            prec(); S.bar.wait(); if (tid == 0) { double r2 = total(0); be = r2 / rz; rz = r2; if (qnow() > deadline) stop = true; } S.bar.wait();
            for (int i = 6 * a; i < 6 * b; i++) S.p[i] = S.z[i] + be * S.p[i];
            S.bar.wait(); if (stop) return; } };
    if (nt > 1) g_pool.run(work); else work(0);
    its += it0; return rn / fn;
}
static float jointUtil(const Joint& j, const double* f, const double* m, const double* n, const double* t1, const double* t2) {
    float s = tmin(g_P[j.a].strength, j.b >= 0 ? g_P[j.b].strength : 1.0f); s = tmax(s, 0.02f);
    if (j.type == J_WELD) return 0;
    double fn = ddot(f, n), N = fn < 0 ? -fn : 0, fs1 = ddot(f, t1), fs2 = ddot(f, t2), fs = sqrt(fs1 * fs1 + fs2 * fs2);
    double m1 = fabs(ddot(m, t1)), m2 = fabs(ddot(m, t2)), mt = fabs(ddot(m, n)); double fm = sqrt(ddot(f, f));
    double T = j.T * s + 2.0 + 0.01 * fm, C = j.Cc * s + 1.0, S = j.S * s + j.mu * N + 1.0, M1 = j.M1 * s + N * j.e2 * 0.5 + 0.5, M2 = j.M2 * s + N * j.e1 * 0.5 + 0.5, Tq = j.Tq * s + j.mu * N * tmax(j.e1, j.e2) * 0.25 + 0.5;
    double u1 = (fn > 0 ? fn / T : 0) + m1 / M1 + m2 / M2, u2 = fs / S + mt / Tq * 0.5, u3 = N / C;
    return (float)tmax(u1, tmax(u2, u3));
}
static float sectionUtil(const Piece& P, const std::vector<SecLoad>& L, vec3 bodyF, int axis, float* where, bool braced) {
    const MatInfo& M = MATS[P.mat]; int b = (axis + 1) % 3, c = (axis + 2) % 3; float h = P.h[axis], db = 2 * P.h[b], dc = 2 * P.h[c], A = db * dc;
    float mor = M.MOR, tens = M.tens, shear = M.shear; if (P.mat == MT_CONCRETE && P.rebar) { mor *= 6; tens *= 6; shear *= 2; }
    float s = tmax(P.strength, 0.02f); float Sb = db * dc * dc / 6, Sc = dc * db * db / 6; float Imin = tmin(db * dc * dc * dc, dc * db * db * db) / 12; float Le = 2 * h * (braced ? 0.35f : 1.0f);
    float Pc = tmin(M.comp * A, PI * PI * M.E * Imin / tmax(Le * Le, 1e-4f)); float best = 0; *where = 0;
    for (int k = 1; k < 10; k++) {
        float sx = -h + 2 * h * k / 10.0f; vec3 S = V(0, 0, 0); S[axis] = sx; vec3 F = V(0, 0, 0), Mm = V(0, 0, 0);
        for (const SecLoad& l : L) {
            float ex = l.e[axis];
            if (ex < 1e-4f) { if (l.r[axis] < sx) { F += l.f; Mm += cross(l.r - S, l.f) + l.c; } continue; }
            float a = l.r[axis] - ex, bb = l.r[axis] + ex; if (sx <= a) continue; float fr = clampf((sx - a) / (bb - a), 0, 1);
            vec3 rc = l.r; rc[axis] = a + (tmin(sx, bb) - a) * 0.5f; F += l.f * fr; Mm += cross(rc - S, l.f * fr) + l.c * fr; }
        float fr = k / 10.0f; vec3 cg = V(0, 0, 0); cg[axis] = (-h + sx) * 0.5f; vec3 bf = bodyF * fr; F += bf; Mm += cross(cg - S, bf);
        float T = -F[axis], V2 = sqrtf(F[b] * F[b] + F[c] * F[c]);
        float u = ((T > 0 ? T / (tens * A) : -T / Pc) + fabsf(Mm[b]) / (mor * Sb) + fabsf(Mm[c]) / (mor * Sc)) / s;
        u = tmax(u, V2 / (shear * A * 0.66f) / s);
        if (u > best) { best = u; *where = sx; }
    }
    return best;
}
static void snapPiece(int pi, int axis, float at) {
    Piece& P = g_P[pi]; vec3 ax = mcol(P.R, axis); vec3 p = P.pos + ax * at; if (g_breakLog) { if (g_snapLog++ < 14) LOG("     SNAP %s util %.2f at (%.2f %.2f %.2f), %.2f along %.2f", ITEMS[P.item].name, P.util, p.x, p.y, p.z, at, P.h[axis]); } emit(EV_SNAP, p, P.mass, P.mat, 0); g_breaksThisFrame++;
    int a, b; splitPiece(pi, axis, at, &a, &b);
    // the two halves don't stay glued: the cut is clean
}
// one group of connected pieces: load it, solve it (warm started), then let go of whatever is overloaded
static SolveScratch g_sBig[4], g_sSmall; static u32 g_sUse;
// When a support goes, what it carried doesn't settle gently onto the neighbors: it drops onto them, and for a moment they
// feel well over its dead weight (engineers use a factor up to 2 for a lost column). A shock marks where that just happened.
struct Shock { vec3 p; float t; }; static std::vector<Shock> g_shock; static float g_blastT;   // a blast wave is passing; it is over in milliseconds, so it must not be judged like a steady push
static void addShock(vec3 p) { if (g_calm > 0) return; for (Shock& s : g_shock) if (len2(s.p - p) < 4) { s.t = 0.35f; return; } if (g_shock.size() < 40) { Shock s = { p, 0.35f }; g_shock.push_back(s); } }
static float shockAt(vec3 p) { for (const Shock& s : g_shock) { vec3 d = p - s.p; if (d.y > -0.5f && d.x * d.x + d.z * d.z < 36) return 1.4f; } return 1; }
// returns true when something broke
static bool solveComp(int ci, double deadline) {
    Comp& C = g_C[ci]; if (C.machine) return false; int np = (int)C.pcs.size(); if (!np) return false;
    bool active = C.dirty || !C.converged;
    if (C.grounded) { for (int pi : C.pcs) { Piece& p = g_P[pi]; if (len2(p.Fh) > 0.25f || len2(p.Th) > 0.25f || fabsf(p.strength - p.lastStrength) > 0.04f) { active = true; } } }
    else {   // loose debris only needs checking when something hits it hard (more than three times its weight)
        if (C.pcs.size() < 2 || C.body < 0) return false; if (g_B[C.body].sleeping) { C.converged = true; C.dirty = C.solving = false; return false; } active = C.solving;
        for (int pi : C.pcs) { Piece& p = g_P[pi]; float w = p.mass * 9.81f * 3; if (len2(p.Fh) > w * w) { active = true; break; } }
        if (!active) { C.converged = true; C.dirty = false; g_B[C.body].judged = true; return false; }
        if (g_solid && towering(g_B[C.body])) { C.converged = true; C.dirty = C.solving = false; g_B[C.body].judged = true; return false; }   // see crushDown
        if (giant() && np > 40 && g_simTime - g_B[C.body].born < 0.35) return false; }   // a thing this size takes a moment to break: news travels through it at the speed of sound, and the parts have to move before they pull on each other afresh
    if (!active && g_shock.empty()) return false;
    const bool dynamic = !C.grounded; const int N = np * 6; vec3 X = V(0, 0, 0); mat3 F0 = mident(); if (dynamic) { X = g_B[C.body].x; F0 = qmat(g_B[C.body].q); }
    auto loc = [&](vec3 v) { return dynamic ? mtmul(F0, v) : v; };   // a falling chunk is solved in its own frame, where its matrices never change
    // a big group finds its matrices as it left them, as long as nothing in it broke since
    bool big = np > 250 && C.sig, fresh = true; SolveScratch* sp = &g_sSmall;
    if (big) { sp = &g_sBig[0]; for (SolveScratch& s : g_sBig) if (s.used < sp->used) sp = &s; for (SolveScratch& s : g_sBig) if (s.sig == C.sig && (int)s.x.size() == N) { sp = &s; fresh = false; } sp->used = ++g_sUse; }
    SolveScratch& S = *sp; if (fresh) S.sig = 0;
    S.x.resize(N); S.f.resize(N); S.kreg.resize(N); for (int k = 0; k < np; k++) for (int q = 0; q < 6; q++) S.x[6 * k + q] = g_P[C.pcs[k]].x[q];
    // a solve that ran out of time last frame is finished with the loads it began with: under a rain of debris the loads
    // change every frame, and starting over each time would mean never getting an answer
    bool resume = C.solving && (int)C.lastF.size() == N;
    if (resume) S.f = C.lastF;
    else { vec3 acc = V(0, 0, 0), alp = V(0, 0, 0); std::vector<float> gf;
        if (dynamic) { Body& B = g_B[C.body]; vec3 Ft = V(0, 0, 0), Tt = V(0, 0, 0); for (int pi : C.pcs) { Piece& p = g_P[pi]; Ft += p.Fh; Tt += p.Th + cross(p.pos - X, p.Fh); } acc = Ft * B.invM; alp = B.invIw * Tt; }
        else if (!g_shock.empty()) { gf.resize(np); for (int k = 0; k < np; k++) gf[k] = shockAt(g_P[C.pcs[k]].pos); }
        static std::vector<vec3> xf, xt; const bool extra = C.guyed && !dynamic; if (extra) { xf.assign(np, V(0, 0, 0)); xt.assign(np, V(0, 0, 0)); const vec3 wd = len2(g_wind) > 0 ? norm(g_wind) : V(0, 0, 0);
            for (int k = 0; k < np; k++) { const Piece& p = g_P[C.pcs[k]]; if (np > 250) xf[k] = wd * windPush(p); xt[k] = p.Tpd; }
            for (const Guy& g : g_guys) if (g.jolt > 0 && endHolds(g.e[0]) && g_P[g.e[0].piece].comp == ci) xf[g_P[g.e[0].piece].slot] += g.jn * g.swing();
            for (Guy& g : g_guys) if (g.alive && g.both && !g.slack) for (int q = 0; q < 2; q++) { const Piece& p = g_P[g.e[q].piece]; if (p.comp != ci) continue; if (q) g.given = g.T; vec3 a = endPt(g.e[q], false), F = norm(endPt(g.e[1 - q], false) - a) * (q ? g.T : g.Tc); xf[p.slot] += F; xt[p.slot] += cross(a - p.pos, F); } }
        for (int k = 0; k < np; k++) { Piece& p = g_P[C.pcs[k]]; if (extra) { p.sway = np > 250; vec3 fe = p.Fh + GRAV * (p.mass * (gf.empty() ? 1.0f : gf[k])) + xf[k], te = p.Th + xt[k]; for (int q = 0; q < 3; q++) { S.f[6 * k + q] = fe[q]; S.f[6 * k + 3 + q] = te[q]; } continue; }
            vec3 fu = loc(p.Fh + (dynamic ? -(acc + cross(alp, p.pos - X)) : GRAV * (gf.empty() ? 1.0f : gf[k])) * p.mass), ft = loc(p.Th);
            S.f[6 * k] = fu.x; S.f[6 * k + 1] = fu.y; S.f[6 * k + 2] = fu.z; S.f[6 * k + 3] = ft.x; S.f[6 * k + 4] = ft.y; S.f[6 * k + 5] = ft.z; }
        // skip when nothing changed since a converged solve
        if (!C.dirty && C.converged && (int)C.lastF.size() == N) { double dm = 0, fm = 1; for (int i = 0; i < N; i++) { dm = tmax(dm, fabs(S.f[i] - C.lastF[i])); fm = tmax(fm, fabs(S.f[i])); } if (dm < 1e-3 * fm + 0.5) { for (int pi : C.pcs) g_P[pi].lastStrength = g_P[pi].strength; return false; } }
        C.lastF = S.f; C.acc = loc(acc); C.alp = loc(alp); C.gf.swap(gf); }
    if (fresh) { double tf = qnow(); S.jw.clear(); S.pos.resize(np); S.rot.resize(np);
    for (int k = 0; k < np; k++) { const Piece& p = g_P[C.pcs[k]]; S.pos[k] = loc(p.pos - X); S.rot[k] = dynamic ? mtrans(F0) * p.R : p.R; for (int q = 0; q < 6; q++) S.kreg[6 * k + q] = q < 3 && dynamic ? p.mass * 2.0 : 1.0; }
    for (int ji : C.jts) { const Joint& j = g_J[ji]; JW w; w.j = ji; w.ia = g_P[j.a].slot; w.ib = j.b >= 0 ? g_P[j.b].slot : -1; if (j.b >= 0 && g_P[j.b].comp != ci) continue;
        vec3 p, n, t1, t2; jointWorld(j, p, n, t1, t2); d3(loc(p - g_P[j.a].pos), w.rA); if (j.b >= 0) d3(loc(p - g_P[j.b].pos), w.rB); else w.rB[0] = w.rB[1] = w.rB[2] = 0;
        d3(loc(n), w.n); d3(loc(t1), w.t1); d3(loc(t2), w.t2); w.kn = j.kn; w.ks = j.ks; w.kb1 = j.kb1; w.kb2 = j.kb2; w.kt = j.kt; S.jw.push_back(w); }
    if (C.guyed && !dynamic) for (size_t gi = 0; gi < g_guys.size(); gi++) { const Guy& g = g_guys[gi]; if (!g.alive || !g.both || g.slack) continue;   // cables: a spring along the cable and nothing else, at the first end; the anchor just feels the pull. j below zero says which
        for (int q = 0; q < 1; q++) { const Piece& p = g_P[g.e[q].piece]; if (p.comp != ci) continue; JW w; memset(&w, 0, sizeof w); w.j = -1 - (int)(gi * 2 + q); w.ia = p.slot; w.ib = -1; vec3 a = endPt(g.e[q], false), n = norm(endPt(g.e[1 - q], false) - a), t1, t2; basis(n, t1, t2);
            d3(a - p.pos, w.rA); d3(n, w.n); d3(t1, w.t1); d3(t2, w.t2); w.kn = g.EA / g.L0; S.jw.push_back(w); } }
    factorFrame(S, np); if (big) S.sig = C.sig; g_tm[7] += qnow() - tf; g_tm[8] += 1; g_tm[9] = tmax(g_tm[9], (double)S.m); }
    bool conv = false; int it0 = C.its; bool carry = resume && S.m && (int)C.cgP.size() == 6 * S.m; if (carry) S.p.swap(C.cgP); C.cgP.clear();
    double res = frameSolve(S, S.m > 150 ? tmin(g_pool.threads(), 8) : 1, dynamic ? 1e-3 : 2e-4, deadline, carry, conv, C.its); g_solveIts += C.its - it0;
    { bool bad = false; for (int i = 0; i < N && !bad; i++) if (!(fabs(S.x[i]) < 1e30)) bad = true;   // a degenerate solve: start this group over rather than carry the bad numbers
      if (bad) { g_nanFixes++; for (int pi : C.pcs) { memset(g_P[pi].x, 0, sizeof g_P[pi].x); g_P[pi].util = 0; } C.converged = true; C.dirty = false; C.solving = false; C.its = 0; return false; } }
    for (int k = 0; k < np; k++) for (int q = 0; q < 6; q++) g_P[C.pcs[k]].x[q] = S.x[6 * k + q];
    C.res = (float)res;
    // not there yet: keep at it next frame, never judge a half-done solve - it reads as huge forces and tears a sound
    // building apart (the residual is measured against the whole building's load, so even 1% of it dumped on a pane of
    // glass looks like a failure). A falling chunk can't wait, and there a rough answer does no harm.
    if (!conv && !(dynamic ? res < 0.02 : C.its > 4000 && res < 1e-3)) { C.converged = false; C.solving = true; C.cgP = S.p; return false; }
    C.converged = true; C.dirty = false; C.solving = false; C.its = 0; g_solveRounds++;
    for (int pi : C.pcs) { g_P[pi].lastStrength = g_P[pi].strength; g_P[pi].util = 0; }
    bool leaning = false;
    if (C.guyed && !dynamic && np > 250) {   // what is seen of the lean: a part that has nearly come off can get any answer at all, and must not jump there
        static const int from[5] = { 0, 2, 3, 4, 5 }; double most = 0; for (int k = 0; k < np; k++) { const Piece& p = g_P[C.pcs[k]]; for (int q = 0; q < 5; q++) most = tmax(most, fabs(p.x[from[q]] - p.sh[q]) * (q < 2 ? 1 : 30)); }
        const float lim = 25 * g_solveDt, s = most > lim ? (float)(lim / most) : 1.0f; for (int k = 0; k < np; k++) { Piece& p = g_P[C.pcs[k]]; for (int q = 0; q < 5; q++) p.sh[q] += ((float)p.x[from[q]] - p.sh[q]) * s; } if (s < 1) leaning = true; }
    if (C.guyed && !dynamic) {
        // the cables: set the pretension, see which have gone slack or come tight again, part the overloaded ones
        bool changed = false; for (const JW& w : S.jw) { if (w.j >= 0) continue; const int gi = (-1 - w.j) / 2, q = (-1 - w.j) & 1; Guy& g = g_guys[gi]; if (!g.alive || q) continue;
            double f[3], m[3]; jwForce(w, S.x.data(), f, m); const float dT = (float)ddot(f, w.n);
            if (g.cal > 0) { g.cal--; const double* xa = &S.x[6 * w.ia]; g.Tc = g.T0 + (float)(w.kn * xa[1] * w.n[1]); g.T = g.T0; leaning = true; continue; }
            g.T = g.Tc + dT; if (g.T > g.brk) { cutGuy(gi, rnd(0.1f, 0.9f)); changed = true; } else if (g.T < 0 && g.flips < 6) { g.T = 0; g.slack = true; g.flips += 1; changed = true; } }
        for (size_t gi = 0; gi < g_guys.size(); gi++) { Guy& g = g_guys[gi]; if (!g.alive || !g.both || !g.slack) continue; const Piece& p = g_P[g.e[0].piece]; if (p.comp != ci) continue; vec3 a = endPt(g.e[0], false), n = norm(endPt(g.e[1], false) - a), r = a - p.pos;
            vec3 u = V((float)p.x[0], (float)p.x[1], (float)p.x[2]) + cross(V((float)p.x[3], (float)p.x[4], (float)p.x[5]), r); const float T = g.Tc - g.EA / g.L0 * dot(u, n); g.T = 0; if (T > 0.06f * g.T0) { g.slack = false; changed = true; } }
        if (changed) { g_topoDirty = true; C.dirty = true; return true; }
        // the lean: each force in the frame now acts on a piece that has turned a little, so it turns it a little more. How fast
        // that may grow is held down to about how fast a thing this size can move
        if (np > 250) { static std::vector<vec3> tw; tw.assign(np, V(0, 0, 0)); auto th = [&](int k) { const double* x = &S.x[6 * k]; return V((float)x[3], (float)x[4], (float)x[5]); }; auto v3 = [](const double* d) { return V((float)d[0], (float)d[1], (float)d[2]); };
            for (const JW& w : S.jw) { if (w.j < 0) continue; double f[3], m[3]; jwForce(w, S.x.data(), f, m); vec3 F = v3(f); tw[w.ia] += cross(cross(th(w.ia), v3(w.rA)), F); if (w.ib >= 0) tw[w.ib] -= cross(cross(th(w.ib), v3(w.rB)), F); }
            double d2 = 0, c2 = 0; for (int k = 0; k < np; k++) { d2 += len2(tw[k] - g_P[C.pcs[k]].Tpd); c2 += len2(g_P[C.pcs[k]].Tpd); }
            static int said; if (g_breakLog && g_calm > 0 && np > 1000 && said++ % 12 == 0) { float sw = 0, at = 0, T0 = 1e30f, T1 = 0; int nc = 0, ns = 0; for (int k = 0; k < np; k++) { const float u = sqrtf((float)(S.x[6 * k] * S.x[6 * k] + S.x[6 * k + 2] * S.x[6 * k + 2])); if (u > sw) { sw = u; at = g_P[C.pcs[k]].pos.y; } }
                for (const Guy& g : g_guys) if (g.alive) { nc++; ns += g.slack; T0 = tmin(T0, g.T); T1 = tmax(T1, g.T); } LOG("     RIG %d: calm %.2f, leans %.3f m at %.0f m, lean torque %.3g, off by %.3g, %d cables, %d slack, %.0f to %.0f kN", said, g_calm, sw, at, sqrt(c2), sqrt(d2), nc, ns, T0 / 1000, T1 / 1000); }
            const double dn = sqrt(d2), cn = sqrt(c2), most = g_calm > 0 ? 1e30 : g_solveDt * (0.9 * cn + 3e5); double t2 = 0; for (int k = 0; k < np; k++) t2 += len2(tw[k]); const float s = (float)(t2 < c2 ? 0.2 : tmin(0.2, most / tmax(dn, 1e-9)));   /* (straightening up is quick) */   /* a fifth at a time: the cables hold it against twisting harder than its own steel does, and all at once overshoots */ if (dn > 2e-3 * cn + 50) { leaning = true; for (int k = 0; k < np; k++) { vec3& t = g_P[C.pcs[k]].Tpd; t += (tw[k] - t) * s; } } } }
    if (leaning && g_calm > 0) { C.dirty = true; return false; }   // still being rigged and trued: nothing is judged until it has settled
    // ---- utilisation of every joint, and the load list for each long piece
    std::vector<Cand> cand; float maxU = 0; int creakJ = -1;
    const bool pulse = !dynamic && g_blastT > 0; const float rate = dynamic && np > BIG_BLOCK && !g_mast ? 1.0f : dynamic ? 0.5f : pulse ? 0.4f : 1.0f;  // a landing loads things for milliseconds, and materials take about twice as much when it is that quick
    std::vector<std::vector<SecLoad>>& secL = S.secL; if ((int)secL.size() < np) secL.resize(np); for (int k = 0; k < np; k++) secL[k].clear();
    auto isLong = [&](const Piece& p) { float mx = tmax(p.h.x, tmax(p.h.y, p.h.z)), mn = tmin(p.h.x, tmin(p.h.y, p.h.z)); return mx > 0.2f && mx > 2.5f * mn && p.item != IT_MACHINE; };
    for (const JW& w : S.jw) { double f[3], m[3]; jwForce(w, S.x.data(), f, m);
        if (w.j < 0) continue;
        Joint& j = g_J[w.j];
        float u = jointUtil(j, f, m, w.n, w.t1, w.t2) * rate; j.util = u; maxU = tmax(maxU, u); Piece& A = g_P[j.a]; A.util = tmax(A.util, u); if (j.b >= 0) g_P[j.b].util = tmax(g_P[j.b].util, u);
        if (u > 1 && pulse && j.type == J_FRICTION) continue;   // too short a tug to lift anything off what it rests on
        if (u > 1) { Cand c = { u, 0, w.j, 0, 0 }; cand.push_back(c); } else if (u > 0.8f && (creakJ < 0 || u > g_J[creakJ].util)) creakJ = w.j;
        vec3 F = V((float)f[0], (float)f[1], (float)f[2]), Mm = V((float)m[0], (float)m[1], (float)m[2]); vec3 ra = V((float)w.rA[0], (float)w.rA[1], (float)w.rA[2]);
        vec3 jt1 = V((float)w.t1[0], (float)w.t1[1], (float)w.t1[2]), jt2 = V((float)w.t2[0], (float)w.t2[1], (float)w.t2[2]);
        auto patch = [&](const Piece& P, const mat3& R) { vec3 e; for (int k = 0; k < 3; k++) { vec3 ax = mcol(R, k); e[k] = tmin(P.h[k], 0.5f * (j.e1 * fabsf(dot(jt1, ax)) + j.e2 * fabsf(dot(jt2, ax)))); } return e; };
        if (isLong(A)) { const mat3& R = S.rot[w.ia]; SecLoad l = { mtmul(R, ra), mtmul(R, F), mtmul(R, Mm), patch(A, R) }; secL[w.ia].push_back(l); }
        if (j.b >= 0 && isLong(g_P[j.b])) { const mat3& R = S.rot[w.ib]; SecLoad l = { mtmul(R, V((float)w.rB[0], (float)w.rB[1], (float)w.rB[2])), mtmul(R, -F), mtmul(R, -Mm), patch(g_P[j.b], R) }; secL[w.ib].push_back(l); } }
    // a cable pulls at the very spot it is fastened to; what the solve was given of it is taken back out of the piece's other loads
    const bool guyed = C.guyed && !dynamic; static std::vector<vec3> gF, gT; if (guyed) { gF.assign(np, V(0, 0, 0)); gT.assign(np, V(0, 0, 0));
        for (const Guy& g : g_guys) if (g.alive && g.both && !g.slack) for (int q = 0; q < 2; q++) { const Piece& p = g_P[g.e[q].piece]; if (p.comp != ci || !isLong(p)) continue; const int k = p.slot; const mat3& R = S.rot[k]; vec3 a = endPt(g.e[q], false), n = norm(endPt(g.e[1 - q], false) - a), r = a - p.pos;
            const float given = q ? (float)g.given : g.Tc; gF[k] += n * given; gT[k] += cross(r, n * given); SecLoad l = { mtmul(R, r), mtmul(R, n * g.T), V(0, 0, 0), V(0, 0, 0) }; secL[k].push_back(l); } }
    static std::vector<Cand> tc[17]; float tu[17] = {}; int nt = np > 250 ? tmin(g_pool.threads(), 8) : 1; for (int t = 0; t < nt; t++) tc[t].clear();
    const bool huge = giant(), crowded = (int)g_P.size() - (int)g_freeP.size() > g_rubbleMax; auto pieces = [&](int tid) { if (tid >= nt) return; float mu = 0; for (int k = np * tid / nt; k < np * (tid + 1) / nt; k++) { Piece& p = g_P[C.pcs[k]]; if (!isLong(p)) continue;
        bool bed = false; for (int ji : p.joints) if (g_J[ji].b < 0 && g_J[ji].e1 * g_J[ji].e2 > 0.5f * 4 * (p.h.x * p.h.y + p.h.y * p.h.z + p.h.x * p.h.z) / 3) bed = true;
        // lying along nearly all of something else (a slab on a girder, a doubled plate): continuously supported, it can't bend on its own either
        if (p.mat == MT_FLOORING && p.joints.size() >= 2) bed = true;   // strips nailed down all over: they follow the floor under them
        if (!bed) { int la = 0; for (int a = 1; a < 3; a++) if (p.h[a] > p.h[la]) la = a; vec3 ax = mcol(p.R, la);
            for (int ji : p.joints) { const Joint& j = g_J[ji]; if (j.b < 0 || !j.alive) continue; vec3 jp, jn, t1, t2; jointWorld(j, jp, jn, t1, t2);
                if (fabsf(dot(jn, ax)) < 0.3f && j.e1 * fabsf(dot(t1, ax)) + j.e2 * fabsf(dot(t2, ax)) > 1.6f * p.h[la]) { bed = true; break; } } }
        if (bed) continue;   // bedded on the ground along its length: the soil carries it, it can't bend as a beam
        // its own weight is spread along it; whatever else the solve put on it acts at a point
        const mat3& R = S.rot[k]; vec3 bf = dynamic ? -(C.acc + cross(C.alp, S.pos[k])) * p.mass : GRAV * (p.mass * (C.gf.empty() ? 1.0f : C.gf[k]));
        const double* sf = &S.f[6 * k]; vec3 Fe = V((float)sf[0], (float)sf[1], (float)sf[2]) - bf, Te = V((float)sf[3], (float)sf[4], (float)sf[5]);
        if (guyed) { Fe -= gF[k]; Te -= gT[k]; int la = 0; for (int a = 1; a < 3; a++) if (p.h[a] > p.h[la]) la = a; vec3 e = V(0, 0, 0); e[la] = p.h[la]; SecLoad l = { V(0, 0, 0), mtmul(R, Fe), mtmul(R, Te), e }; secL[k].push_back(l); }   // wind and lean work all along it
        else if (len2(Fe) > 1.0f) { vec3 r = cross(Fe, Te) / len2(Fe); vec3 c = Te - cross(r, Fe); SecLoad l = { mtmul(R, r), mtmul(R, Fe), mtmul(R, c), V(0, 0, 0) }; secL[k].push_back(l); }
        vec3 bfl = mtmul(R, bf); bool braced = p.joints.size() >= 3;
        for (int ax = 0; ax < 2; ax++) { if (ax == 1 && !(p.h.y > 0.15f && p.h.y > 6 * p.h.z)) break; float at; float u = sectionUtil(p, secL[k], bfl, ax, &at, braced) * rate; p.util = tmax(p.util, u); mu = tmax(mu, u);
            if (u > 1 && !(huge && (crowded || (p.mass > 2000 && p.h[ax] < 6.5f)))) { Cand c = { u * 0.98f, 1, C.pcs[k], ax, at }; tc[tid].push_back(c); } } }   // (in a megatower the joints let go before a short stub snaps again)
        tu[tid] = mu; };
    if (nt > 1) g_pool.run(pieces); else pieces(0);
    for (int t = 0; t < nt; t++) { maxU = tmax(maxU, tu[t]); cand.insert(cand.end(), tc[t].begin(), tc[t].end()); }
    C.maxUtil = maxU; if (leaning) C.dirty = true;
    if (creakJ >= 0 && cand.empty()) { Joint& j = g_J[creakJ]; Piece& A = g_P[j.a]; if (A.creakT <= 0) { vec3 p, n, t1, t2; jointWorld(j, p, n, t1, t2); emit(EV_CREAK, p, j.util, A.mat, 0); A.creakT = 2.5f + rnd() * 3; } }
    if (cand.empty() || (g_noBreak && !dynamic)) { if (dynamic) g_B[C.body].judged = true; return false; }
    // the worst half lets go, and anything far past its limit; the rest is judged again once the load has moved over.
    // Joints first: snapping a piece hands its joints new numbers.
    std::sort(cand.begin(), cand.end(), [](const Cand& a, const Cand& b) { return a.u > b.u; });
    // Something thousands of feet tall doesn't come apart everywhere at once: the weakest spot gives way, and that takes the load
    // off the rest. So one place at a time, and while a standing structure is failing at one, the others wait
    if (colossal() && np > 100) { auto where = [&](const Cand& c) { if (c.kind == 0) { const Joint& j = g_J[c.id]; const Piece& A = g_P[j.a]; return A.pos + A.R * j.pA; } const Piece& p = g_P[c.id]; return p.pos + mcol(p.R, c.axis) * c.at; };
        const float R = failReach(); vec3 at = where(cand[0]);
        if (giant()) {   // a megatower: damage spreads from where it began, up to three spots at a time (one in each strand). The solve sees the whole height at once, but in truth the top only hears of it much later
            std::vector<Cand> by = cand; if (!dynamic) { if (g_failT <= 0) g_failAt = at; g_failT = 30; std::sort(by.begin(), by.end(), [&](const Cand& a, const Cand& b) { return fabsf(where(a).y - g_failAt.y) < fabsf(where(b).y - g_failAt.y); });
                const float first = fabsf(where(by[0]).y - g_failAt.y) + 60; while (fabsf(where(by.back()).y - g_failAt.y) > first) by.pop_back(); }
            const bool lying = dynamic && g_B[C.body].x.y < 260; if (dynamic && !lying) {   // still upright: it is crushed from its foot
                std::sort(by.begin(), by.end(), [&](const Cand& a, const Cand& b) { return where(a).y < where(b).y; }); const float low = where(by[0]).y + 60; while (where(by.back()).y > low) by.pop_back(); }
            const int spots = lying ? 12 : 3;   // (what is down on the ground lands along its whole length, and breaks all along it)
            vec3 c[12]; int nc = 0; for (const Cand& q : by) { const vec3 w = where(q); bool apart = true; for (int k = 0; k < nc; k++) if (len2(w - c[k]) < 9 * R * R) { apart = false; break; } if (apart) { c[nc++] = w; addCut(w); if (nc == spots) break; } }
            size_t n = 0; for (const Cand& q : cand) { const vec3 w = where(q); for (int k = 0; k < nc; k++) if (len2(w - c[k]) < R * R) { cand[n++] = q; break; } } cand.resize(n); }
        else { if (!dynamic && g_failT > 0) { bool same = false; for (const Cand& c : cand) if (len2(where(c) - g_failAt) < R * R) { at = where(c); same = true; break; } if (!same) { C.dirty = true; return false; } }
        size_t n = 0; for (const Cand& c : cand) if (len2(where(c) - at) < R * R) cand[n++] = c; cand.resize(n); addCut(at); if (!dynamic) { g_failAt = at; g_failT = 0.7f; } } }
    size_t nb = tmax((size_t)2, cand.size() / 2); while (nb < cand.size() && cand[nb].u >= 1.8f) nb++; nb = tmin(nb, cand.size());
    for (size_t k = 0; k < nb; k++) { const Cand& c = cand[k]; if (c.kind == 0 && g_J[c.id].alive) breakJoint(c.id, true); }
    for (size_t k = 0; k < nb; k++) { const Cand& c = cand[k]; if (c.kind == 1 && g_P[c.id].alive) { if (!dynamic && g_P[c.id].mass > 40) addShock(g_P[c.id].pos); snapPiece(c.id, c.axis, c.at); } }
    g_topoDirty = true; return true;
}
static void topoIfDirty();
// A loose lump of thousands of pieces is too much for the frame solver while it is landing: every chip that flies off changes
// the lump, the solve starts over, and it would lie there whole, never judged. So such a lump is looked at as an engineer
// would on the back of an envelope: cut it with planes along its own three axes, add up the push and the bending each cut has
// to carry, and compare that with everything fastened across it. Where it is too much it breaks right through. What is left is
// small enough, sooner or later, for the frame solver to take over.
static const int HUGE_LUMP = 1000; static int g_lumpCuts; static bool g_crashOn = true;
static float joinCap(const Joint& j) { const Piece &A = g_P[j.a], &B = g_P[j.b]; if (A.item == IT_MACHINE || B.item == IT_MACHINE) return 1e15f; const float s = tmax(0.05f, tmin(A.strength, B.strength)); return s * (j.type == J_WELD || j.type == J_FORM ? 120e6f * tmax(j.e1 * j.e2, 1e-4f) : 0.5f * (j.S + j.T)); }
static bool judgeLump(const Comp& C) {
    if (C.body < 0 || C.machine) return false; const Body& B = g_B[C.body]; if (B.sleeping || g_simTime - B.born < 0.08 || (giant() && B.x.y > 260)) return false;
    { const vec3 d = B.mx - B.mn; if (d.y > 60 && d.y > 1.2f * sqrtf(d.x * d.x + d.z * d.z)) return false; }   // still on end: that is crushed from its foot up, not sliced
    const vec3 X = B.x; vec3 Ft = V(0, 0, 0), Tt = V(0, 0, 0); int heavy = -1; for (int pi : C.pcs) { const Piece& p = g_P[pi]; Ft += p.Fh; Tt += p.Th + cross(p.pos - X, p.Fh); if (heavy < 0 || p.mass > g_P[heavy].mass) heavy = pi; }
    if (len(Ft) < 0.3f * B.m * 9.81f) return false;   // in the air: nothing pushes on it
    const vec3 acc = Ft * B.invM, alp = B.invIw * Tt; const mat3 R = g_P[heavy].R;   // the way its biggest slab or column lies is the way it was built
    struct Cutt { float u; int ax, k; }; std::vector<Cutt> bad; static std::vector<float> at; float lo[3], bin[3]; int nb[3]; const size_t np = C.pcs.size(); at.resize(g_P.size() * 3);
    struct Sl { double F[3], M[3], c, cp[3], cq; }; static std::vector<Sl> sl;
    for (int a = 0; a < 3; a++) { const vec3 ax = mcol(R, a); float mn = 1e9f, mx = -1e9f; for (int pi : C.pcs) { const float s = dot(g_P[pi].pos - X, ax); at[pi * 3 + a] = s; mn = tmin(mn, s); mx = tmax(mx, s); }
        nb[a] = (int)clampf((mx - mn) / 4, 1, 100); lo[a] = mn; bin[a] = tmax((mx - mn) / nb[a], 0.01f); if (nb[a] < 3) continue; sl.assign(nb[a] + 1, Sl());   // sl[k]: the cut between slice k - 1 and slice k
        auto slice = [&](int pi) { return (int)clampf((at[pi * 3 + a] - lo[a]) / bin[a], 0, (float)nb[a] - 1); };
        for (size_t q = 0; q < np; q++) { const Piece& p = g_P[C.pcs[q]]; const vec3 r = p.pos - X, f = p.Fh - (acc + cross(alp, r)) * p.mass, m = p.Th + cross(r, f); Sl& s = sl[slice(C.pcs[q]) + 1]; for (int d = 0; d < 3; d++) { s.F[d] += f[d]; s.M[d] += m[d]; } }
        for (int k = 1; k <= nb[a]; k++) for (int d = 0; d < 3; d++) { sl[k].F[d] += sl[k - 1].F[d]; sl[k].M[d] += sl[k - 1].M[d]; }
        for (int ji : C.jts) { const Joint& j = g_J[ji]; if (!j.alive || j.b < 0) continue; int s0 = slice(j.a), s1 = slice(j.b); if (s0 == s1) continue; if (s0 > s1) { int t = s0; s0 = s1; s1 = t; } const double c = joinCap(j); const vec3 p = g_P[j.a].pos + g_P[j.a].R * j.pA - X;
            for (int k = s0 + 1; k <= s1; k++) { Sl& s = sl[k]; s.c += c; for (int d = 0; d < 3; d++) s.cp[d] += c * p[d]; s.cq += c * len2(p); } }
        for (int k = 2; k < nb[a] - 1; k++) { const Sl& s = sl[k]; if (s.c <= 0) continue; const vec3 c = V((float)(s.cp[0] / s.c), (float)(s.cp[1] / s.c), (float)(s.cp[2] / s.c)), F = V((float)s.F[0], (float)s.F[1], (float)s.F[2]), M = V((float)s.M[0], (float)s.M[1], (float)s.M[2]) - cross(c, F);
            const float r = sqrtf(tmax((float)(s.cq / s.c) - len2(c), 0.25f)), u = (float)(len(F) / s.c + len(M) / (s.c * r)); if (u > 0.7f) { Cutt q = { u, a, k }; bad.push_back(q); } } }   // (never all fastenings carry their full share at once)
    if (bad.empty()) return false; std::sort(bad.begin(), bad.end(), [](const Cutt& a, const Cutt& b) { return a.u > b.u; });
    Cutt take[3]; int nt = 0; for (const Cutt& c : bad) { bool apart = true; for (int k = 0; k < nt; k++) if (take[k].ax == c.ax && abs(take[k].k - c.k) < 4) apart = false; if (apart) { take[nt++] = c; if (nt == 3) break; } }
    static std::vector<int> cut; cut.clear(); for (int ji : C.jts) { const Joint& j = g_J[ji]; if (!j.alive || j.b < 0 || g_P[j.a].item == IT_MACHINE || g_P[j.b].item == IT_MACHINE) continue;
        for (int k = 0; k < nt; k++) { const int a = take[k].ax; const float w = lo[a] + bin[a] * take[k].k; if ((at[j.a * 3 + a] < w) != (at[j.b * 3 + a] < w)) { cut.push_back(ji); break; } } }
    for (int ji : cut) breakJoint(ji, true); g_lumpCuts += nt; return !cut.empty();
}
static void solveStructures(float dt) {
    g_solveDt = dt; for (Guy& g : g_guys) { g.flips = tmax(0.0f, g.flips - 4 * dt); if (g.jolt > 0) { if ((g.jt += dt) > 9) g.jolt = 0; if (endHolds(g.e[0])) { const int c = g_P[g.e[0].piece].comp; if (c >= 0 && c < (int)g_C.size() && g_C[c].grounded) g_C[c].dirty = true; } } }
    static float urgentT = 0; if (g_urgent) urgentT = 1.5f; urgentT -= dt; g_urgent = false; if (g_calm > 0) g_calm -= dt; if (g_failT > 0) g_failT -= dt;
    if (g_blastT > 0 && (g_blastT -= dt) <= 0) for (Comp& C : g_C) if (C.grounded) { C.dirty = true; C.solving = false; }   // the wave has gone: now see what still stands

    double end = qnow() + g_structMs * (urgentT > 0 ? 1.6 : 1.0) * (!g_solid ? 1 : g_crushT > 0 ? 0.5 : 2);   // (nineteen towers in one: a lot to solve, until it is coming down anyway)
    g_crushT = tmax(0.0f, g_crushT - dt);
 static u32 turn = 0; static std::vector<int> gl; turn++;
    // standing structures: solve, let go of what is overloaded, and solve again, so a failure runs through a building in a few
    // frames instead of one step at a time. Then loose chunks that took a hard knock.
    for (int round = 0; round < 2; round++) { gl.clear(); for (size_t c = 0; c < g_C.size(); c++) if (g_C[c].grounded) gl.push_back((int)c); bool broke = false; size_t m = gl.size();
        for (size_t k = 0; k < m; k++) { if (solveComp(gl[(k + turn) % m], end)) broke = true; if (qnow() > end) break; }
        if (!broke) break; topoIfDirty(); if (qnow() > end) break; }
    if (g_crashOn) { bool cut = false; for (const Comp& C : g_C) if (!C.grounded && (int)C.pcs.size() > HUGE_LUMP && judgeLump(C)) cut = true; if (cut) topoIfDirty(); }
    // a big block that has come down on something goes first, with time of its own: whether it breaks up decides everything after
    { double endB = qnow() + g_structMs * 1.5; for (size_t c = 0; c < g_C.size() && qnow() < endB; c++) if (!g_C[c].grounded && (int)g_C[c].pcs.size() > BIG_BLOCK) solveComp((int)c, endB); }
    { static size_t ls = 0; size_t n = g_C.size(); double end2 = qnow() + g_structMs * 0.5;
      for (size_t k = 0; k < n; k++) { size_t ci = (ls + k) % n; if (!g_C[ci].grounded && (int)g_C[ci].pcs.size() <= BIG_BLOCK) solveComp((int)ci, end2); if (qnow() > end2) { ls = ci + 1; break; } } }
    for (Piece& p : g_P) if (p.alive && p.creakT > 0) p.creakT -= dt;
    for (size_t k = 0; k < g_shock.size();) { if ((g_shock[k].t -= dt) <= 0) { g_shock[k] = g_shock.back(); g_shock.pop_back(); } else k++; }
}

// ------------------------------------------------------------------ rigid body dynamics
struct Contact { int ba, bb, pa, pb; vec3 p, n, t1, t2, ra, rb; float depth, mn, mt1, mt2, ln, lt1, lt2, bias, mu, vt; };
static std::vector<Contact> g_ct; struct CtPair { int a, b; }; static std::vector<CtPair> g_ctPair;   // who touches whom, packed tight for the coloring
static void addContact(std::vector<Contact>& out, int ba, int bb, int pa, int pb, vec3 p, vec3 n, float depth, float mu) { if (!finite3(p) || !finite3(n) || !(fabsf(depth) < 1e3f) || len2(n) < 0.5f) return; Contact c; memset(&c, 0, sizeof c); c.ba = ba; c.bb = bb; c.pa = pa; c.pb = pb; c.p = p; c.n = n; c.depth = depth; c.mu = mu; out.push_back(c); }
// a box-box manifold can have up to 8 points: 4 well spread ones hold just as well and cost half the solver time
static int reduceManifold(CPt* pts, int np, vec3 n) {
    if (np <= 4) return np; CPt o[4]; int k0 = 0; for (int i = 1; i < np; i++) if (pts[i].d > pts[k0].d) k0 = i; o[0] = pts[k0];
    int k1 = -1; float b = -1; for (int i = 0; i < np; i++) { float d = len2(pts[i].p - o[0].p); if (d > b) { b = d; k1 = i; } } o[1] = pts[k1];
    vec3 e = o[1].p - o[0].p; int k2 = -1, k3 = -1; float bp = 0, bm = 0;
    for (int i = 0; i < np; i++) { float a = dot(cross(e, pts[i].p - o[0].p), n); if (a > bp) { bp = a; k2 = i; } if (a < bm) { bm = a; k3 = i; } }
    int no = 2; if (k2 >= 0) o[no++] = pts[k2]; if (k3 >= 0) o[no++] = pts[k3]; for (int i = 0; i < no; i++) pts[i] = o[i]; return no;
}
static const float NEAR_GAP = 0.01f;   // things this close count as touching (with room to spare, so a contact doesn't blink on and off)
// where a piece can be during the next dt: its box, stretched along its motion
static inline void sweptBox(const Body& b, const Piece& p, float dt, vec3& mn, vec3& mx) {
    vec3 hh = aabbHalf(p), m = (b.v + cross(b.w, p.pos - b.x)) * dt; float g = NEAR_GAP + tmin(len(b.w) * dt, 0.5f) * tmin(tmax(hh.x, tmax(hh.y, hh.z)), 0.5f); hh += V(g, g, g);
    for (int k = 0; k < 3; k++) m[k] = clampf(m[k], -0.6f, 0.6f); mn = p.pos - hh + vmin(m, V(0, 0, 0)); mx = p.pos + hh + vmax(m, V(0, 0, 0)); }
static float g_airY;   // on a megatower site nothing stands above this: what falls up there isn't checked against anything
static void rebuildDynGrid(float dt = 0) {
    const bool huge = giant(); g_airY = 150; if (huge) for (const Piece& p : g_P) if (p.alive && p.body < 0) g_airY = tmax(g_airY, p.pos.y + 25);
    g_dgrid.clear(); g_dgrid.also = &g_rgrid; if (g_restChurn > 3000) repackRest();
    for (size_t bi = 0; bi < g_B.size(); bi++) { Body& b = g_B[bi]; if (!b.alive || b.sphere || b.settled) continue; for (int pi : b.pcs) { vec3 mn, mx; if (huge && g_P[pi].pos.y > g_airY + 20 && !b.machine) continue; sweptBox(b, g_P[pi], b.sleeping ? 0 : dt, mn, mx); g_dgrid.insert(pi, mn, mx); } }
    g_dgrid.pack();
}
// contact search runs on every worker: each takes runs of bodies, with its own visit stamps, and the runs are joined in order
struct CtWork { std::vector<Contact> ct; std::vector<int> wake; };
static void genContacts(float dt) {
    g_ct.clear(); const int NB = (int)g_B.size();
    // shared out by pieces, not by bodies: half a tower falling in one lump is one body with thousands of them
    struct CtItem { int bi, a, b; }; static std::vector<CtItem> items; static std::vector<int> starts; items.clear(); starts.assign(1, 0); int load = 0;
    for (int bi = 0; bi < NB; bi++) { const Body& b = g_B[bi]; if (!b.alive || b.sleeping) continue; int n = b.sphere ? 1 : (int)b.pcs.size();
        for (int a = 0; a < n; a += 64) { int e = tmin(n, a + 64); CtItem I = { bi, a, e }; items.push_back(I); load += e - a; if (load >= 32) { starts.push_back((int)items.size()); load = 0; } } }
    if (starts.back() != (int)items.size()) starts.push_back((int)items.size());
    const int nRuns = (int)starts.size() - 1;
    static std::vector<CtWork> runs; if ((int)runs.size() < nRuns) runs.resize(nRuns);
    static std::vector<std::vector<u32>> stamps; static std::vector<u32> stampN; int nt = g_pool.threads(); if ((int)stamps.size() < nt) { stamps.resize(nt); stampN.resize(nt, 1); }
    for (int t = 0; t < nt; t++) if (stamps[t].size() < g_P.size()) stamps[t].resize(g_P.size() + 1024, 0);
    std::atomic<int> nextRun(0); const bool tall = colossal(), huge = giant(), folding = !g_hinges.empty();
    const float airY = g_airY;
    g_pool.run([&](int tid) { std::vector<u32>& stv = stamps[tid]; u32& sn = stampN[tid];
      for (;;) { int ri = nextRun.fetch_add(1); if (ri >= nRuns) break; CtWork& W = runs[ri]; W.ct.clear(); W.wake.clear(); std::vector<Contact>& out = W.ct; std::vector<int>& wake = W.wake;
    for (int wi = starts[ri]; wi < starts[ri + 1]; wi++) {
        const CtItem& I = items[wi]; const int bi = I.bi; Body& b = g_B[bi];
        if (b.sphere) {
            float r = b.radius, gap = NEAR_GAP + tmin(len(b.v) * dt, 0.6f); if (b.x.y < r + gap) addContact(out, (int)bi, -1, -1, -1, V(b.x.x, b.x.y - r, b.x.z), V(0, -1, 0), r - b.x.y, 0.6f);
            vec3 mn = b.x - V(r, r, r) - V(gap, gap, gap), mx = b.x + V(r, r, r) + V(gap, gap, gap); u32 st = ++sn;
            auto test = [&](int qi) { if (stv[qi] == st) return; stv[qi] = st; const Piece& q = g_P[qi]; if (!q.alive) return; vec3 ch = collHalf(q); vec3 l = mtmul(q.R, b.x - q.pos); vec3 cl = V(clampf(l.x, -ch.x, ch.x), clampf(l.y, -ch.y, ch.y), clampf(l.z, -ch.z, ch.z));
                vec3 d = l - cl; float dist = len(d); vec3 nl; float depth; if (dist > 1e-5f) { if (dist > r + gap) return; nl = d / dist; depth = r - dist; } else { int k = 0; float m = 1e9f; for (int a = 0; a < 3; a++) { float g = ch[a] - fabsf(l[a]); if (g < m) { m = g; k = a; } } nl = V(0, 0, 0); nl[k] = l[k] > 0 ? 1.0f : -1.0f; depth = r + m; }
                vec3 nw = q.R * nl; vec3 cp = q.pos + q.R * cl; int ob = q.body; if (ob >= 0 && g_B[ob].sleeping) { wake.push_back(ob); ob = -1; }
                addContact(out, (int)bi, ob, -1, qi, cp, -nw, depth, 0.5f); };
            g_sgrid.query(mn, mx, test); g_dgrid.query(mn, mx, test); continue;
        }
        const bool tower = g_solid && towering(b);
        for (int k0 = I.a; k0 < I.b; k0++) {
            const int pi = b.pcs[k0]; const Piece& P = g_P[pi]; OBB A = obbOf(P); vec3 ch = collHalf(P);
            vec3 hh = aabbHalf(P), vp = b.v + cross(b.w, P.pos - b.x); const float turn = tmin(len(b.w) * dt, 0.5f) * tmin(tmax(hh.x, tmax(hh.y, hh.z)), 0.5f);
            // the ground: its four lowest corners at most
            { const float gap = NEAR_GAP + turn + tmin(tmax(-vp.y * dt, 0.0f), 3.0f); if (P.pos.y - hh.y < gap) { vec3 cw[8]; int nc = 0;
                for (int c = 0; c < 8; c++) { vec3 w = P.pos + P.R * V(c & 1 ? ch.x : -ch.x, c & 2 ? ch.y : -ch.y, c & 4 ? ch.z : -ch.z); if (w.y < gap) { int k = nc++; while (k && cw[k - 1].y > w.y) { cw[k] = cw[k - 1]; k--; } cw[k] = w; } }
                for (int c = 0; c < nc && c < 4; c++) addContact(out, (int)bi, -1, pi, -1, V(cw[c].x, cw[c].y * 0.5f, cw[c].z), V(0, -1, 0), -cw[c].y, MATS[P.mat].mu * 1.1f); } }
            if (huge && P.pos.y - hh.y > airY && P.item != IT_MACHINE) continue;   // nothing but air up there
            u32 st = ++sn; vec3 qmn, qmx; sweptBox(b, P, dt, qmn, qmx);
            auto test = [&](int qi) { if (stv[qi] == st) return; stv[qi] = st; const Piece& Q = g_P[qi]; if (!Q.alive || Q.body == (int)bi) return;
                int ob = Q.body; bool otherAwake = ob >= 0 && !g_B[ob].sleeping; if (otherAwake && ob < (int)bi) return;   // each awake pair once
                if (g_solid && (Q.thru ? tower : P.thru && ob >= 0 && towering(g_B[ob]))) return;
                if (huge && ob >= 0 && P.pos.y > 130&& Q.pos.y > 130 && P.item != IT_MACHINE && Q.item != IT_MACHINE) return;   // what falls through the air together is left to fall; it meets again in the heap
                if (tall && ((g_mast && P.pos.y > 25 && Q.pos.y > 25 && P.item != IT_MACHINE) || (folding && hinged((int)bi, ob)))) return;   // lengths of an open lattice pass each other in the air, and what folds over doesn't grind against what it folds over
                vec3 qh = aabbHalf(Q), dd = Q.pos - P.pos, rel = vp; float gap = NEAR_GAP + turn; if (otherAwake) { const Body& o = g_B[ob]; rel -= o.v + cross(o.w, Q.pos - o.x); gap += tmin(len(o.w) * dt, 0.5f) * tmin(tmax(qh.x, tmax(qh.y, qh.z)), 0.5f); }
                gap += tmin(len(rel) * dt, 0.6f); if (fabsf(dd.x) > hh.x + qh.x + gap || fabsf(dd.y) > hh.y + qh.y + gap || fabsf(dd.z) > hh.z + qh.z + gap) return;   // boxes apart: skip the full test
                OBB B2 = obbOf(Q); vec3 n; CPt pts[8]; float dep; int np = boxBox(A, B2, n, pts, dep, gap); if (!np) return; if (g_reduceMan) np = reduceManifold(pts, np, n);
                if (ob >= 0 && g_B[ob].sleeping) { float sp = 0; for (int k = 0; k < np; k++) sp = tmax(sp, dot(b.v + cross(b.w, pts[k].p - b.x), n)); const bool firm = g_B[ob].settled; if (dep > -0.02f && sp > (g_heap ? 2.0f : firm ? 1.2f : 0.7f) && b.m * sp > (g_heap ? 1.0f : firm ? 0.6f : 0.3f) * g_B[ob].m) wake.push_back(ob); ob = -1; }   // a chip doesn't stir a slab
                float mu = sqrtf(MATS[P.mat].mu * MATS[Q.mat].mu); for (int k = 0; k < np; k++) addContact(out, (int)bi, ob, pi, qi, pts[k].p, n, pts[k].d, mu); };
            g_sgrid.query(qmn, qmx, test); g_dgrid.query(qmn, qmx, test);
        }
    } } });
    static std::vector<size_t> at; at.assign(nRuns + 1, 0); for (int r = 0; r < nRuns; r++) at[r + 1] = at[r] + runs[r].ct.size(); g_ct.resize(at[nRuns]); g_ctPair.resize(at[nRuns]);
    auto join = [&](int tid, int of) { for (int r = nRuns * tid / of; r < nRuns * (tid + 1) / of; r++) { size_t k = at[r]; for (const Contact& c : runs[r].ct) { g_ct[k] = c; g_ctPair[k].a = c.ba; g_ctPair[k].b = c.bb; k++; } } };
    if (at[nRuns] > 5000) g_pool.run([&](int tid) { if (tid < nt) join(tid, nt); }); else join(0, 1);
    for (int r = 0; r < nRuns; r++) for (int w : runs[r].wake) { if (g_B[w].sleeping) g_wakes[0]++; if (g_B[w].settled) g_lost[5]++; wakeBody(w); }
}
// v: velocity and 1 / mass; w: spin
struct SBody { __m128 v, w, dp, dr; };   // dp, dr: how far it has moved and turned since the contacts were found; dp's fourth lane is 1 for what gravity pulls on
// rows: ra, rb, n, t1, t2, then what a unit push along n, t1, t2 does to A's spin and to B's. The spare fourth lanes hold
// friction, the gap, the three effective masses, the three impulses, the bounce speed and the two bodies. The last row adds up
// the impulses of all the small steps.
// Contacts of the last step, found again by their pieces, so each one starts from the push it needed then. This is what lets
// a stack stand and a heap come to rest instead of being worked out from nothing 120 times a second.
struct OldCt { int pa, pb; u32 sa, sb; vec3 lp, n; float ln, l1, l2; };
static std::vector<OldCt> g_old; static std::vector<int> g_oldH; static float g_oldDt = 1.0f / 480;
static inline u32 oldHash(int a, int b) { u32 h = (u32)(a + 2) * 73856093u ^ (u32)(b + 2) * 19349663u; return h ^ (h >> 15); }
union SCon { __m128 q[12]; float f[48]; int i[48]; void set(int k, vec3 a) { f[k * 4] = a.x; f[k * 4 + 1] = a.y; f[k * 4 + 2] = a.z; } };
static inline __m128 cross4(__m128 a, __m128 b) { __m128 c = _mm_sub_ps(_mm_mul_ps(a, _mm_shuffle_ps(b, b, _MM_SHUFFLE(3, 0, 2, 1))), _mm_mul_ps(_mm_shuffle_ps(a, a, _MM_SHUFFLE(3, 0, 2, 1)), b)); return _mm_shuffle_ps(c, c, _MM_SHUFFLE(3, 0, 2, 1)); }
static inline float dot4(__m128 a, __m128 b) { __m128 m = _mm_mul_ps(a, b); return _mm_cvtss_f32(_mm_add_ss(_mm_add_ss(m, _mm_shuffle_ps(m, m, 1)), _mm_shuffle_ps(m, m, 2))); }   // the first three lanes
static inline float sqr(float a) { return a * a; }
// about what a piece can take lying anyhow in a heap: crushing on its smallest face, or breaking its back over an uneven bed
static float crushLoad(const Piece& p) {
    const MatInfo& M = MATS[p.mat]; if (p.item == IT_MACHINE || isSteel(p.mat)) return 1e15f;
    float a = 2 * p.h.x, b = 2 * p.h.y, c = 2 * p.h.z; if (a < b) { float t = a; a = b; b = t; } if (b < c) { float t = b; b = c; c = t; } if (a < b) { float t = a; a = b; b = t; }
    const float s = tmax(p.strength, 0.05f) * (p.mat == MT_CONCRETE && p.rebar ? 4.0f : 1.0f); return tmax(200.0f, s * tmin(M.comp * b * c, 16 * M.MOR * b * c * c / 6 / a)); }
static inline bool calmBody(const Body& b) { const float R = tmax(0.1f, 0.5f * len(b.mx - b.mn)); return len2(b.dv) < sqr(0.03f) && len2(b.dw) * R * R < sqr(0.03f); }
// CRASH LANDINGS. To the contact solver a lump of building is rigid: the moment one corner touches down, all of it stops, and
// the energy of the fall is gone before the frame solver can ask what it did. In truth the ground only stops what it touches.
// The rest keeps coming, crushes what is under it, and is slowed by no more than that can bear. So: where a lump strikes hard,
// the joints around the spot are measured against the mass coming down on them; those too weak let go, and the lump keeps the
// part of its speed that their breaking didn't use up. The next step it lands on the next layer.
static std::vector<vec3> g_v0, g_w0; static int g_crashes;
struct Snap { int piece; u32 serial; int axis; }; static std::vector<Snap> g_snaps;   // members that folded this step; cut once the step is done
static void doSnaps() { for (const Snap& s : g_snaps) { if ((int)g_P.size() - (int)g_freeP.size() > g_rubbleMax - 500) break; const Piece& p = g_P[s.piece]; if (p.alive && p.serial == s.serial) snapPiece(s.piece, s.axis, p.h[s.axis] * rnd(-0.35f, 0.35f)); } g_snaps.clear(); }
static void crashLandings(float dt) {
    (void)dt; const float VMIN = 3.0f, STOP = 0.03f;   // m/s below which nothing much happens; seconds a stop takes
    static std::vector<std::pair<int, int>> hits; hits.clear(); static std::vector<char> done; done.assign(g_B.size(), 0);
    // (a mast or a megatower still on end doesn't telescope into its own foot: it folds over, which the hinges see to)
    if (giant()) for (const Body& b : g_B) if (b.alive && b.pcs.size() > 2000 && b.x.y > 400) return;   // and while it does, what lies crushed at its foot is what it turns on
    static std::vector<char> held2; held2.assign(g_B.size(), 0); for (const Hinge& h : g_hinges) if (h.alive) for (int s = 0; s < 2; s++) { const int q = hingeBody(h, s); if (q >= 0 && g_B[q].mx.y > 60) held2[q] = 1; }   // still folding over
    auto upright = [&](const Body& b) { if (held2[&b - &g_B[0]]) return true; const vec3 d = b.mx - b.mn; return colossal() && d.y > 60 && d.y > 1.2f * sqrtf(d.x * d.x + d.z * d.z); };
    auto crashes = [&](int bi) { const Body& b = g_B[bi]; return !upright(b) && b.alive && !b.machine && !b.sphere && !b.sleeping && b.pcs.size() >= 3; };
    for (const Contact& c : g_ct) { if (c.ln <= 0 || c.vt < 0.08f * VMIN) continue; for (int s = 0; s < 2; s++) { const int bi = s ? c.bb : c.ba, pi = s ? c.pb : c.pa; if (bi < 0 || pi < 0 || !crashes(bi)) continue;
            const Body& b = g_B[bi]; const vec3 r = c.p - b.x; if (len2(b.v + cross(b.w, r) - g_v0[bi] - cross(g_w0[bi], r)) > VMIN * VMIN) hits.push_back(std::make_pair(bi, pi)); } }
    if (hits.empty()) return; std::sort(hits.begin(), hits.end()); hits.erase(std::unique(hits.begin(), hits.end()), hits.end());
    static std::vector<int> front, next, brk; static std::vector<std::pair<int, float>> slowed; slowed.clear();
    for (size_t h = 0; h < hits.size();) { const int bi = hits[h].first; size_t e = h; while (e < hits.size() && hits[e].first == bi) e++;
        Body& b = g_B[bi]; const float share = b.m / (e - h); front.clear(); brk.clear(); const u32 st = newStamp(); float dv = 0;
        for (size_t k = h; k < e; k++) { const int pi = hits[k].second; const vec3 r = g_P[pi].pos - b.x; dv = tmax(dv, len(b.v + cross(b.w, r) - g_v0[bi] - cross(g_w0[bi], r))); g_stamp[pi] = st; front.push_back(pi); }
        h = e; const int depth = tmin(4, 1 + (int)(dv / 7)); float held = 0, load = share * dv / STOP;
        for (int d = 0; d < depth && !front.empty(); d++, load *= 0.6f) { next.clear();
            for (int pi : front) { const Piece& p = g_P[pi]; if (d < 3) {   // a long member struck from the side folds in the middle
                    int a = 0; for (int q = 1; q < 3; q++) if (p.h[q] > p.h[a]) a = q; const float t1 = p.h[(a + 1) % 3], t2 = p.h[(a + 2) % 3], mor = MATS[p.mat].MOR * tmax(p.strength, 0.05f), S = tmin(8 * t1 * t2 * t2, 8 * t2 * t1 * t1) / 6, side = sqrtf(tmax(0.0f, 1 - sqr(dot(mcol(p.R, a), norm(g_v0[bi] + cross(g_w0[bi], p.pos - b.x))))));
                    if (p.h[a] > 1.0f && p.h[a] > 6 * tmax(t1, t2) && p.item != IT_MACHINE && load * side * p.h[a] / 4 > mor * S * 1.5f) { Snap s = { pi, p.serial, a }; g_snaps.push_back(s); held += mor * S * 4 / p.h[a]; } }
                const float each = load / tmax((size_t)1, p.joints.size());
                for (int ji : p.joints) { Joint& j = g_J[ji]; if (!j.alive || j.b < 0) continue; const int o = j.a == pi ? j.b : j.a;
                    float cap = 0.5f * (j.S + j.T); if (j.type == J_WELD) { if (g_P[j.a].item == IT_MACHINE || g_P[j.b].item == IT_MACHINE) continue; cap = 120e6f * tmax(j.e1 * j.e2, 1e-4f); }
                    cap *= tmax(0.05f, tmin(p.strength, g_P[o].strength)); if (each > cap) { brk.push_back(ji); held += cap; }
                    if (g_stamp[o] != st) { g_stamp[o] = st; next.push_back(o); } } }
            front.swap(next); }
        if (held <= 0) continue;
        std::sort(brk.begin(), brk.end()); brk.erase(std::unique(brk.begin(), brk.end()), brk.end()); for (int ji : brk) breakJoint(ji, true); g_crashes++; done[bi] = 1;
        slowed.push_back(std::make_pair(bi, clampf(1 - held * STOP / tmax(b.m * dv, 1.0f), 0.0f, 0.93f))); }
    // what it struck was pushed as if by something that stops dead: it gets no more than its part of that either
    static std::vector<float> keep; keep.assign(g_B.size(), 0); for (auto& s : slowed) keep[s.first] = s.second;
    for (const Contact& c : g_ct) if (c.bb >= 0 && c.ln > 0) { if (done[c.ba] && !done[c.bb]) keep[c.bb] = tmax(keep[c.bb], keep[c.ba]); else if (done[c.bb] && !done[c.ba]) keep[c.ba] = tmax(keep[c.ba], keep[c.bb]); }
    for (size_t k = 0; k < keep.size(); k++) if (keep[k] > 0 && !upright(g_B[k])) { Body& b = g_B[k]; b.v += (g_v0[k] - b.v) * keep[k]; b.w += (g_w0[k] - b.w) * keep[k]; }
}
// CRUSH-DOWN. A solid tower a mile or two tall works every one of its stories as hard as any other, so once the part above is
// on the move nothing in its way can hold it. Where it comes down, the story it lands on (or its own lowest one, on the ground)
// is flattened and bursts out sideways, and what is above goes on with the speed that crushing left it, faster every time.
static int g_crushed, g_crushLog; static float g_crushDt, g_crushTop;
static void crushDown() {
    if (!g_solid) return; static std::vector<int> vic; const int NB = (int)g_v0.size();
    for (int bi = 0; bi < NB; bi++) { if (!g_B[bi].alive || g_B[bi].sleeping || !towering(g_B[bi])) continue; Body& b = g_B[bi]; const float lay = 13;
        float low = 1e9f; for (int pi : b.pcs) low = tmin(low, g_P[pi].pos.y); float up = 0, on = -1, most = 0; vec3 at = V(0, 0, 0);
        for (const Contact& c : g_ct) { if (c.ln <= 0 || (c.ba != bi && c.bb != bi)) continue; const bool a = c.ba == bi; const float f = (a ? -c.n.y : c.n.y) * c.ln; if (f <= 0) continue; up += f; at += c.p * f; const int o = a ? c.pb : c.pa; if (o >= 0 && g_P[o].body < 0 && g_P[o].comp >= 0 && g_C[g_P[o].comp].pcs.size() > 60 && f > most) { most = f; on = c.p.y; } }
        const float g = 9.81f, vy = tmax(0.0f, -g_v0[bi].y); if (up < 0.25f * b.m * g * g_crushDt) continue; at = at / up;
        // what the story that takes it can bear, bent and out of true as it is
        const bool below = on > 20; vec3 mn = V(1e9f, 0, 1e9f), mx = -mn; vic.clear(); for (int pi : b.pcs) { const Piece& p = g_P[pi]; if (p.pos.y > (below ? tmax(on, low) + 45 : low + lay)) continue; mn.x = tmin(mn.x, p.pos.x); mn.z = tmin(mn.z, p.pos.z); mx.x = tmax(mx.x, p.pos.x); mx.z = tmax(mx.z, p.pos.z); if (!below) vic.push_back(pi); }
        if (below) for (size_t i = 0; i < g_P.size(); i++) { const Piece& p = g_P[i]; if (p.alive && p.body < 0 && p.pos.y > on - lay && p.pos.y < on + 8 && p.pos.x > mn.x - 4 && p.pos.x < mx.x + 4 && p.pos.z > mn.z - 4 && p.pos.z < mx.z + 4) vic.push_back((int)i); }
        // and whatever it rests on right now, wherever that sticks out
        if (below) { for (const Contact& c : g_ct) { if (c.ln <= 0 || (c.ba != bi && c.bb != bi)) continue; const int o = c.ba == bi ? c.pb : c.pa; if (o >= 0 && g_P[o].alive && g_P[o].item != IT_MACHINE && (g_P[o].body < 0 || !towering(g_B[g_P[o].body]))) vic.push_back(o); } std::sort(vic.begin(), vic.end()); vic.erase(std::unique(vic.begin(), vic.end()), vic.end()); }
        float cap = 0; for (int pi : vic) { const Piece& p = g_P[pi]; if (p.mat == MT_BUILTUP && fabsf(p.R.m[1][0]) > 0.9f) cap += 4 * p.h.y * p.h.z * 3.4e8f * 0.08f * p.strength; }
        const bool holds = b.m * (g + vy * vy / 8) < cap || vic.empty(); if (g_breakLog && g_crushLog++ < 400) LOG("     CRUSH%s top %.0f foot %.0f lands on %.0f at %.1f m/s (%.1f after the contacts), %d pieces, bears %.2f of it", holds ? " HELD" : "", b.mx.y, low, on, vy, -b.v.y, (int)vic.size(), cap / (b.m * g));
        if (holds) continue; g_crushT = 2;
        const vec3 mid = (mn + mx) * 0.5f, v0 = g_v0[bi], w0 = g_w0[bi]; int n = 0; for (int pi : vic) { Piece& p = g_P[pi]; if (p.item == IT_MACHINE) continue;
            if (rnd() > (p.mat == MT_BUILTUP ? 0.45f : 0.16f)) { killPiece(pi); continue; }   // most of it is ground to dust: that is the cloud
            while (!p.joints.empty()) breakJoint(p.joints.back(), n++ % 24 == 0);
            vec3 d = V(p.pos.x - mid.x, 0, p.pos.z - mid.z), r = rndDir(); r.y = 0; d = norm(norm(d + V(0.01f, 0, 0)) + r * 0.5f + V(0.001f, 0, 0)); const vec3 want = d * (7 + rnd() * 16 + tmin(vy, 60.0f) * 0.3f) + V(0, rnd() * 5 - tmin(vy, 40.0f) * 0.3f, 0);
            p.kick = want - bodyVelAt(p.body, p.pos); p.kickT = 0.5f; p.thru = true; }
        const float gone = tmin(lay, fabsf(g_crushTop - b.mx.y)); g_crushTop = b.mx.y;   // (each meter of the way down is paid for once)
        const float v2 = vy * vy - 2 * g * gone * 0.45f, v = v2 > 0 ? sqrtf(v2) : tmin(vy, 1.0f); b.v = V(v0.x, -v, v0.z); b.w = w0 + (b.w - w0) * 0.3f; b.pv = b.v; b.pw = b.w; if (!below) b.massDirty = true;
        g_topoDirty = true; g_staticDirty = true; g_urgent = true; g_crushed++; emit(EV_PLUME, V(mid.x, below ? on : tmax(low, 4.0f), mid.z), 0.5f * (mx.x - mn.x + mx.z - mn.z) * 0.5f, MT_CONCRETE, 0); (void)at; }
}
static void physicsStep(float dt) {
    if (!(dt > 1e-6f)) return;
    // forces
    for (Body& b : g_B) { if (!b.alive || b.sleeping) continue; b.v *= 1.0f / (1 + 0.02f * dt); b.w *= 1.0f / (1 + (b.sphere ? 0.3f : 0.08f) * dt); if (colossal()) { if (!g_solid || !towering(b)) b.v *= 1.0f / (1 + 0.0018f * len(b.v) * dt); if (b.v.y > 18) b.v.y = 18 + (b.v.y - 18) * 0.7f; } }   // steel that lands at 200 km/h bends, it doesn't bounce back up   // gravity comes in the small steps below
    if (g_drive.on && g_drive.body >= 0 && g_B[g_drive.body].alive) {   // the bulldozer: tracks drive along its nose and won't slide sideways
        Body& b = g_B[g_drive.body]; b.sleeping = false; b.sleepT = 0; vec3 f = mcol(g_P[g_drive.piece].R, 0); f.y = 0; f = norm(f); vec3 side = cross(V(0, 1, 0), f);
        float spd = g_drive.speed > 0 ? g_drive.speed : 2.8f, ac = g_drive.accel > 0 ? g_drive.accel : 4.0f, tr = g_drive.turn > 0 ? g_drive.turn : 0.75f;
        if (g_drive.grounded) { float vf = dot(b.v, f), want = g_drive.throttle * spd; float dv = clampf(want - vf, -ac * dt, ac * dt); b.v += f * dv; float vs = dot(b.v, side); b.v -= side * (vs * tmin(1.0f, 10 * dt)); b.w.y = approach(b.w.y, -g_drive.steer * tr, 3.5f * dt); }
    }
    if (g_grip.on && g_grip.body >= 0 && g_B[g_grip.body].alive) {   // the arm: a stiff, damped spring with a force limit, holding the bucket up
        Body& b = g_B[g_grip.body]; b.sleeping = false; b.sleepT = 0; const float w0 = 14.0f;
        vec3 a = (g_grip.target - b.x) * (w0 * w0) + (g_grip.targetV - b.v) * (2 * w0) - GRAV; float am = len(a), lim = g_grip.fmax * b.invM; if (am > lim) a = a * (lim / am);
        b.v += a * dt; b.w *= 1.0f / (1 + 6 * dt);
    }
    if (!g_guys.empty()) guyStep(dt);
    if (!g_cuts.empty()) hingeCuts(dt);
    if (!g_hinges.empty()) hingeStep(dt);
    double tq0 = qnow(); rebuildDynGrid(dt); genContacts(dt); double tq1 = qnow(); g_tm[1] += tq1 - tq0;
    if (g_drive.on) for (Contact& c : g_ct) if (c.ba == g_drive.body && c.bb < 0 && fabsf(c.n.y) > 0.7f) c.mu = 0.03f;   // tracks roll: the drive does the gripping
    g_v0.resize(g_B.size()); g_w0.resize(g_B.size()); for (size_t k = 0; k < g_B.size(); k++) { g_v0[k] = g_B[k].v; g_w0[k] = g_B[k].w; }
    // sequential impulses. A big pile is solved by all workers at once: the contacts are split into colours where no two
    // touch the same moving body, so each colour can be done in parallel; whatever won't colour goes in a last serial batch.
    const int NC = (int)g_ct.size(), NB = (int)g_B.size();
    // the solver works on its own compact copies: 32 bytes a body, 176 a contact, contacts laid out in the order they are visited
    static std::vector<SBody> sb; static std::vector<SCon> sc; static std::vector<int> ord; if ((int)sb.size() < NB) sb.resize(NB); if ((int)sc.size() < NC) sc.resize(NC); ord.resize(NC);
    const bool rope = g_rope.on && g_rope.body >= 0 && g_rope.body < NB && g_B[g_rope.body].alive; g_rope.lam = 0;
    // Each step is cut into small ones: gravity, the pushes of the last one again, a round that also eases overlaps apart, move,
    // and a round that takes that easing back out of the velocities. Many small steps with a round each beat one step with many.
    const int SUB = NC > 60000 ? 3 : 4; const float h = dt / SUB, invh = 1 / h;
    struct Soft { float bias, m, i; }; auto softness = [&](float hz) { const float z = 10, w = 2 * PI * hz, a1 = 2 * z + h * w, a2 = h * w * a1, a3 = 1 / (1 + a2); Soft s = { tmin(w / a1, 12.0f), a2 * a3, a3 }; return s; };
    const float hz = tmin(60.0f, 0.25f * invh); const Soft sLoose = softness(hz), sFixed = softness(2 * hz);
    auto ropeStep = [&]() { Body& b = g_B[g_rope.body]; float* bv = (float*)&sb[g_rope.body].v; const float* bp = (const float*)&sb[g_rope.body].dp; vec3 d = b.x + V(bp[0], bp[1], bp[2]) - g_rope.tip; float L = len(d);
        if (L > g_rope.len) { vec3 n = d / L; float vn = dot(V(bv[0], bv[1], bv[2]) - g_rope.tipV, n); float bias = tmin(0.1f * invh * (L - g_rope.len), 6.0f); float dl = tmin(-(vn + bias) * b.m, 0.0f); g_rope.lam += dl; n = n * (dl * b.invM); bv[0] += n.x; bv[1] += n.y; bv[2] += n.z; b.sleeping = false; } };
    auto prep = [&](Contact& c, SCon& s) {
        Body* A = &g_B[c.ba]; Body* B = c.bb >= 0 ? &g_B[c.bb] : 0; c.ra = c.p - A->x; c.rb = B ? c.p - B->x : V(0, 0, 0); basis(c.n, c.t1, c.t2);
        auto km = [&](vec3 d, int q) { float k = A->invM + (B ? B->invM : 0); vec3 a = A->invIw * cross(c.ra, d), b = V(0, 0, 0); k += dot(d, cross(a, c.ra)); if (B) { b = B->invIw * cross(c.rb, d); k += dot(d, cross(b, c.rb)); }
            s.set(5 + q, a); s.set(8 + q, b); return k > 1e-12f ? 1 / k : 0; };
        c.mn = km(c.n, 0); c.mt1 = km(c.t1, 1); c.mt2 = km(c.t2, 2);
        vec3 vr = (B ? B->v + cross(B->w, c.rb) : V(0, 0, 0)) - (A->v + cross(A->w, c.ra)); float vn = dot(vr, c.n);
        c.vt = vn < -1.5f ? -0.08f * vn : 0; c.ln = c.lt1 = c.lt2 = 0; s.f[23] = s.f[27] = s.f[31] = 0;
        if (!g_old.empty()) { const u32 mask = (u32)g_oldH.size() - 1; const vec3 lp = c.pa >= 0 ? mtmul(g_P[c.pa].R, c.p - g_P[c.pa].pos) : c.p - A->x;
            for (u32 u = oldHash(c.pa, c.pb) & mask;; u = (u + 1) & mask) { int o = g_oldH[u]; if (!o) break; const OldCt* q = &g_old[o - 1]; if (q->pa != c.pa || q->pb != c.pb) continue;
                if ((c.pa >= 0 && q->sa != g_P[c.pa].serial) || (c.pb >= 0 && q->sb != g_P[c.pb].serial)) break;
                const OldCt* best = 0; float bd = 1.6e-3f; const OldCt* end = g_old.data() + g_old.size(); for (; q < end && q->pa == c.pa && q->pb == c.pb; q++) { float d = len2(q->lp - lp); if (d < bd && dot(q->n, c.n) > 0.9f) { bd = d; best = q; } }
                if (best) { const float r = h / g_oldDt; s.f[23] = best->ln * r; s.f[27] = best->l1 * r; s.f[31] = best->l2 * r; } break; } }
        s.set(0, c.ra); s.set(1, c.rb); s.set(2, c.n); s.set(3, c.t1); s.set(4, c.t2); s.f[3] = c.mu; s.f[7] = -c.depth; s.f[11] = c.mn; s.f[15] = c.mt1; s.f[19] = c.mt2; s.f[35] = c.vt; s.i[39] = c.ba; s.i[43] = c.bb; s.q[11] = _mm_setzero_ps(); };
    const __m128 xyz = _mm_castsi128_ps(_mm_set_epi32(0, -1, -1, -1));   // the fourth lane of v holds 1 / mass: leave it be
    auto apply = [&](SCon& c, float dn, float d1, float d2) { SBody& A = sb[c.i[39]]; const int bb = c.i[43];
        const __m128 a = _mm_set1_ps(dn), b = _mm_set1_ps(d1), d = _mm_set1_ps(d2); auto mix3 = [&](int k) { return _mm_add_ps(_mm_mul_ps(c.q[k], a), _mm_add_ps(_mm_mul_ps(c.q[k + 1], b), _mm_mul_ps(c.q[k + 2], d))); };
        const __m128 P = _mm_and_ps(mix3(2), xyz); A.v = _mm_sub_ps(A.v, _mm_mul_ps(P, _mm_shuffle_ps(A.v, A.v, 0xff))); A.w = _mm_sub_ps(A.w, mix3(5));
        if (bb >= 0) { SBody& B = sb[bb]; B.v = _mm_add_ps(B.v, _mm_mul_ps(P, _mm_shuffle_ps(B.v, B.v, 0xff))); B.w = _mm_add_ps(B.w, mix3(8)); } };
    enum { WARM, PUSH, CALM, KEEP, LAST };
    auto relax = [&](SCon& c, int mode) {
        if (mode == WARM) { if (c.f[23] > 0) apply(c, c.f[23], c.f[27], c.f[31]); return; }
        const SBody& A = sb[c.i[39]]; const int bb = c.i[43]; __m128 vr = _mm_add_ps(A.v, cross4(A.w, c.q[0])), mv = _mm_add_ps(A.dp, cross4(A.dr, c.q[0]));
        if (bb >= 0) { const SBody& B = sb[bb]; vr = _mm_sub_ps(_mm_add_ps(B.v, cross4(B.w, c.q[1])), vr); mv = _mm_sub_ps(_mm_add_ps(B.dp, cross4(B.dr, c.q[1])), mv); } else { vr = _mm_sub_ps(_mm_setzero_ps(), vr); mv = _mm_sub_ps(_mm_setzero_ps(), mv); }
        const float sep = c.f[7] + dot4(mv, c.q[2]), vn = dot4(vr, c.q[2]), l0 = c.f[23]; float dl;   // B separates from A along +n
        if (sep > 0) dl = -(vn + sep * invh) * c.f[11];   // still apart: it may close the gap, no more
        else if (mode == PUSH) { const Soft& s = bb < 0 ? sFixed : sLoose; dl = -(vn + tmax(s.bias * tmin(sep + 0.001f, 0.0f), -0.8f)) * c.f[11] * s.m - l0 * s.i; }
        else dl = -(vn - (mode == LAST && c.f[44] > 0 ? c.f[35] : 0)) * c.f[11];
        const float ln = tmax(l0 + dl, 0.0f), lim = c.f[3] * ln, o1 = c.f[27], o2 = c.f[31];
        float l1 = o1 - dot4(vr, c.q[3]) * c.f[15], l2 = o2 - dot4(vr, c.q[4]) * c.f[19]; const float m2 = l1 * l1 + l2 * l2; if (m2 > lim * lim) { const float k = lim / sqrtf(m2); l1 *= k; l2 *= k; }   // friction
        c.f[23] = ln; c.f[27] = l1; c.f[31] = l2; if (ln == 0 && l0 == 0) return; apply(c, ln - l0, l1 - o1, l2 - o2);
        if (mode >= KEEP) { c.f[44] += ln; c.f[45] += l1; c.f[46] += l2; } };
    const bool par = NC >= 2500 && g_pool.threads() > 1 && g_colorSolve; const int nt = par ? tmin(g_pool.threads(), 8) : 1;
    auto fromS = [](const __m128& m) { const float* f = (const float*)&m; return V(f[0], f[1], f[2]); };
    {
        // all the points where the same two bodies touch share one color and stay on one worker
        const int NCOL = 128; typedef unsigned long long u64c; static std::vector<u64c> used; static std::vector<int> col, cstart; col.resize(NC);
        int ncnt[NCOL + 1] = {}; if (!par) { col.assign(NC, NCOL); ncnt[NCOL] = NC; } else { used.assign(2 * (size_t)NB, 0ull);
        for (int k = 0; k < NC;) { const int ba = g_ctPair[k].a, bb = g_ctPair[k].b; int e = k + 1; while (e < NC && g_ctPair[e].a == ba && g_ctPair[e].b == bb) e++; int cc = NCOL;
            for (int w = 0; w < 2 && cc == NCOL; w++) { u64c m = used[2 * ba + w] | (bb >= 0 ? used[2 * bb + w] : 0ull); if (m == ~0ull) continue; int q = 0; while (m >> q & 1) q++; cc = w * 64 + q; used[2 * ba + w] |= 1ull << q; if (bb >= 0) used[2 * bb + w] |= 1ull << q; }
            ncnt[cc] += e - k; for (; k < e; k++) col[k] = cc; }
        // a color of a few contacts costs more in waiting for each other than it saves: one worker takes all of those
        { bool few[NCOL + 1] = {}, anyFew = false; for (int q = 0; q < NCOL; q++) if (ncnt[q] && ncnt[q] < 192) { few[q] = anyFew = true; ncnt[NCOL] += ncnt[q]; ncnt[q] = 0; }
          if (anyFew) for (int k = 0; k < NC; k++) if (few[col[k]]) col[k] = NCOL; }
        g_serialCt = tmax(g_serialCt, ncnt[NCOL]); }
        cstart.assign(NCOL + 2, 0); for (int q = 0; q <= NCOL; q++) cstart[q + 1] = cstart[q] + ncnt[q];
        { int fill[NCOL + 1]; for (int q = 0; q <= NCOL; q++) fill[q] = cstart[q]; for (int k = 0; k < NC; k++) ord[fill[col[k]]++] = k; }
        static SpinBarrier bar; bar.n = nt; bar.count = 0;
        auto whole = [&](int k, int a, int b) { while (k > a && k < b && sc[k].i[39] == sc[k - 1].i[39] && sc[k].i[43] == sc[k - 1].i[43]) k++; return k; };   // never cut a pair in two
        // things that are nearly at rest have impulses so tiny that the CPU computes them a hundred times slower: call those zero
        struct FlushTiny { unsigned old; FlushTiny() { old = _mm_getcsr(); _mm_setcsr(old | 0x8040); } ~FlushTiny() { _mm_setcsr(old); } };
        auto job = [&](int tid) { if (tid >= nt) return; FlushTiny flush; int s, e;
            auto span = [&](int a, int b) { int n = b - a; s = a + (int)((long long)n * tid / nt); e = a + (int)((long long)n * (tid + 1) / nt); }; auto sync = [&]() { if (nt > 1) bar.wait(); };
            span(0, NB); for (int k = s; k < e; k++) { const Body& o = g_B[k]; sb[k].v = _mm_set_ps(o.invM, o.v.z, o.v.y, o.v.x); sb[k].w = _mm_set_ps(0, o.w.z, o.w.y, o.w.x); sb[k].dp = _mm_set_ps(o.alive && !o.sleeping ? 1.0f : 0.0f, 0, 0, 0); sb[k].dr = _mm_setzero_ps(); }
            span(0, NC); for (int k = s; k < e; k++) prep(g_ct[ord[k]], sc[k]); sync();
            auto round = [&](int mode) { for (int q = 0; q < NCOL; q++) { if (cstart[q + 1] == cstart[q]) continue; span(cstart[q], cstart[q + 1]); s = whole(s, cstart[q], cstart[q + 1]); e = whole(e, cstart[q], cstart[q + 1]); for (int k = s; k < e; k++) relax(sc[k], mode); sync(); }
                if (tid == 0) { for (int k = cstart[NCOL]; k < cstart[NCOL + 1]; k++) relax(sc[k], mode); if (rope && mode != WARM) ropeStep(); } sync(); };
            const __m128 g = _mm_set_ps(0, 0, GRAV.y * h, 0), hh = _mm_set_ps(0, h, h, h);
            for (int sub = 0; sub < SUB; sub++) {
                span(0, NB); for (int k = s; k < e; k++) sb[k].v = _mm_add_ps(sb[k].v, _mm_mul_ps(g, _mm_shuffle_ps(sb[k].dp, sb[k].dp, 0xff))); sync();
                round(WARM); round(PUSH);
                span(0, NB); for (int k = s; k < e; k++) { sb[k].dp = _mm_add_ps(sb[k].dp, _mm_mul_ps(sb[k].v, hh)); sb[k].dr = _mm_add_ps(sb[k].dr, _mm_mul_ps(sb[k].w, hh)); } sync();
                if (sub == SUB - 1) { round(CALM); round(LAST); } else round(KEEP); }
            span(0, NB); for (int k = s; k < e; k++) { g_B[k].v = fromS(sb[k].v); g_B[k].w = fromS(sb[k].w); g_B[k].pv = fromS(sb[k].dp) / dt; g_B[k].pw = fromS(sb[k].dr) / dt; }
            if (tid == 0) g_old.resize(NC); sync();
            span(0, NC); for (int k = s; k < e; k++) { Contact& c = g_ct[ord[k]]; const SCon& q = sc[k]; c.ln = q.f[44]; c.lt1 = q.f[45]; c.lt2 = q.f[46];
                OldCt& o = g_old[ord[k]]; o.pa = c.pa; o.pb = c.pb; o.sa = c.pa >= 0 ? g_P[c.pa].serial : 0; o.sb = c.pb >= 0 ? g_P[c.pb].serial : 0; o.n = c.n; o.lp = c.pa >= 0 ? mtmul(g_P[c.pa].R, c.p - g_P[c.pa].pos) : c.p - g_B[c.ba].x; o.ln = q.f[23]; o.l1 = q.f[27]; o.l2 = q.f[31]; } };
        if (nt > 1) g_pool.run(job); else job(0);
        g_oldDt = h; { size_t n = 1024; while (n < g_old.size()) n *= 2; g_oldH.assign(n, 0); for (int k = 0; k < NC; k++) { if (k && g_old[k].pa == g_old[k - 1].pa && g_old[k].pb == g_old[k - 1].pb) continue; u32 u = oldHash(g_old[k].pa, g_old[k].pb) & (u32)(n - 1); while (g_oldH[u]) u = (u + 1) & (u32)(n - 1); g_oldH[u] = k + 1; } }
        // something awake shoving a sleeper sideways, or lifting it, wakes it: a heap in front of a slow blade is not a wall
        static std::vector<int> shoved; shoved.clear(); for (const Contact& c : g_ct) if (c.bb < 0 && c.pb >= 0 && c.ln > 0) { const int o = g_P[c.pb].body; if (o < 0 || !g_B[o].sleeping || len2(g_B[c.ba].v) < (g_B[c.ba].machine ? 0.0025f : g_B[o].settled ? 1.0f : 0.25f)) continue; vec3 P = (c.n * c.ln + c.t1 * c.lt1 + c.t2 * c.lt2) / dt; const float w = g_B[o].m * 9.81f; if (P.y > 0.5f * w || P.x * P.x + P.z * P.z > sqr(0.4f * (w + tmax(-P.y, 0.0f)))) shoved.push_back(o); }
        for (int o : shoved) if (g_B[o].sleeping) { g_wakes[0]++; wakeBody(o); }
    }
    // loads on pieces from the contact impulses (impulse on B is +P)
    for (Contact& c : g_ct) {
        vec3 P = c.n * c.ln + c.t1 * c.lt1 + c.t2 * c.lt2; vec3 F = P / dt; if (c.vt > 0) { float f = len(F); if (c.pb >= 0) g_P[c.pb].Fhit += f; if (c.pa >= 0) g_P[c.pa].Fhit += f; }
        const float sq = 0.5f * c.ln / dt;
        if (c.pb >= 0) { Piece& q = g_P[c.pb]; q.Fst += F; q.Tst += cross(c.p - q.pos, F); q.Fsq += sq; }
        if (c.pa >= 0) { Piece& q = g_P[c.pa]; q.Fst -= F; q.Tst -= cross(c.p - q.pos, F); q.Fsq += sq; }
    }
    if (g_crashOn) crashLandings(dt);
    g_crushDt = dt; crushDown();
    double tq2 = qnow(); g_tm[2] += tq2 - tq1;
    // impact sounds: the hardest contact per body this step
    { static std::vector<float> hit; hit.assign(g_B.size(), 0); static std::vector<int> hc; hc.assign(g_B.size(), -1);
      for (size_t k = 0; k < g_ct.size(); k++) { const Contact& c = g_ct[k]; if (c.vt > 0 && c.ln > hit[c.ba]) { hit[c.ba] = c.ln; hc[c.ba] = (int)k; } }
      for (size_t bi = 0; bi < g_B.size(); bi++) { Body& b = g_B[bi]; if (!b.alive || hc[bi] < 0) continue; b.hitT -= dt; const Contact& c = g_ct[hc[bi]]; float sp = hit[bi] * b.invM; if (sp > 1.2f && b.hitT <= 0) { int m = c.pa >= 0 ? g_P[c.pa].mat : MT_MACHINE; int m2 = c.pb >= 0 ? g_P[c.pb].mat : -1; emit(EV_IMPACT, c.p, hit[bi], m, m2); b.hitT = 0.12f; } } }
    // integrate
    if (g_drive.on && g_drive.body >= 0) { g_drive.grounded = false; for (const Contact& c : g_ct) if (c.ba == g_drive.body && c.n.y < -0.5f) { g_drive.grounded = true; break; } }
    static std::vector<char> any;
    { static std::vector<char> touch; touch.assign(g_B.size(), 0); for (const Contact& c : g_ct) if (c.bb < 0 && c.ln > 0) touch[c.ba] = 1;   // scraping along the ground eats spin
      any.assign(g_B.size(), 0); for (const Contact& c : g_ct) if (c.ln > 0) { any[c.ba] = 1; if (c.bb >= 0) any[c.bb] = 1; }
      // rubble grinds to a halt, but only what is not on its way somewhere: a column that has just begun to lean is slow as well
      for (size_t bi = 0; bi < g_B.size(); bi++) { Body& b = g_B[bi]; if (!b.alive || b.sleeping) continue; const float kl = tmin(1.0f, dt / 0.15f); b.dv += (b.v - b.dv) * kl; b.dw += (b.w - b.dw) * kl;
          if (any[bi] && !b.machine && !b.sphere && len2(b.v) < 0.16f && (g_heap || calmBody(b))) { float k = 1.0f / (1 + (g_heap ? 8.0f : 4.0f) * dt); b.v *= k; b.w *= k; }
          // jammed between others, a thing can rattle to and fro on the spot; that is the solver's doing, not nature's
          else if (any[bi] && !b.machine && !b.sphere && len2(b.v) < 0.25f && len2(b.w) < 9) { const float k = 1.0f / (1 + 14.0f * dt); if (len2(b.dw) < 0.25f * len2(b.w)) b.w *= k; if (len2(b.dv) < 0.25f * len2(b.v)) b.v *= k; }
          if (touch[bi] && !b.machine) b.w *= 1.0f / (1 + 0.4f * dt); } }
    bool slept = false; static std::vector<char> was; was.assign(g_B.size(), 0); for (size_t bi = 0; bi < g_B.size(); bi++) was[bi] = g_B[bi].alive && !g_B[bi].sleeping;
    for (size_t bi = 0; bi < g_B.size(); bi++) {
        Body& b = g_B[bi]; if (!b.alive || b.sleeping) continue;
        // a bad number (a degenerate contact, a zero-length normal) must not spread: drop the motion, and drop the body if its pose is gone
        if (!finite3(b.v) || !finite3(b.w)) { b.v = b.w = V(0, 0, 0); g_nanFixes++; }
        if (!finite3(b.x) || !(b.q.w == b.q.w && b.q.x == b.q.x && b.q.y == b.q.y && b.q.z == b.q.z)) { g_nanFixes++; if (b.sphere) { b.x = V(0, 3, 0); b.q = Q(1, 0, 0, 0); b.v = b.w = V(0, 0, 0); continue; } for (int pi : std::vector<int>(b.pcs)) killPiece(pi); continue; }
        const float vmax = colossal() ? 140.0f : 60.0f; float sp = len(b.v); if (sp > vmax) b.v = b.v * (vmax / sp); float wl = len(b.w); if (wl > 30) b.w = b.w * (30 / wl);
        if (!finite3(b.pv) || !finite3(b.pw) || len2(b.pv) > vmax * vmax || len2(b.pw) > 900) { b.pv = b.v; b.pw = b.w; }
        b.x += b.pv * dt; b.q = qintegrate(b.q, b.pw, dt); updateBodyPieces(b);
        if (b.x.y < -50 || fabsf(b.x.x) > g_world || fabsf(b.x.z) > g_world) { if (b.sphere) { b.x = V(0, 3, 0); b.v = V(0, 0, 0); continue; } for (int pi : std::vector<int>(b.pcs)) killPiece(pi); continue; }
        bool machine = b.machine || (g_rope.on && g_rope.body == (int)bi) || (g_drive.on && g_drive.body == (int)bi) || (g_grip.on && g_grip.body == (int)bi);
        const bool calm = g_heap || calmBody(b); if (!machine && calm && len2(b.v) < 0.02f && len2(b.w) < 0.05f) b.sleepT += dt; else b.sleepT = 0;
        // inside a deep heap things buzz against each other without going anywhere: judge those by where they have got to, not by speed
        { float qd = b.q.w * b.anQ.w + b.q.x * b.anQ.x + b.q.y * b.anQ.y + b.q.z * b.anQ.z; if (machine || !calm || !any[bi] || len2(b.x - b.anX) > (g_heap ? 6.4e-3f : 9e-4f) || fabsf(qd) < (g_heap ? 0.998f : 0.9996f)) { b.anX = b.x; b.anQ = b.q; b.anT = 0; b.judged = false; } else b.anT += dt; }
        if (machine || !any[bi] || len2(b.x - b.farX) > 6.4e-3f) { b.farX = b.x; b.farT = 0; } else b.farT += dt;
        if ((b.sleepT > 0.45f || b.anT > 0.5f || b.farT > (g_heap ? 1.2f : 2.5f)) && (b.judged || (int)b.pcs.size() <= BIG_BLOCK)) { slept = true; g_wakes[3]++;   // fall asleep, remembering what this body leans on so the structure under it still feels the weight
            b.sleeping = true; b.v = b.w = V(0, 0, 0); b.rest.clear(); b.sup.clear(); b.feet.clear(); b.restT = 0;
            auto lo = std::lower_bound(g_ct.begin(), g_ct.end(), (int)bi, [](const Contact& c, int v) { return c.ba < v; });   // contacts come out sorted by body
            for (auto ci = lo; ci != g_ct.end() && ci->ba == (int)bi; ++ci) { const Contact& c = *ci; if (c.pb >= 0 && c.bb < 0 && g_P[c.pb].body < 0) { RestLoad r; r.piece = c.pb; r.serial = g_P[c.pb].serial; r.p = c.p; r.f = (c.n * c.ln + c.t1 * c.lt1 + c.t2 * c.lt2) / dt; b.rest.push_back(r); } }
        }
    }
    // whoever just fell asleep notes which bodies it lies on (n points from the first body to the second)
    if (slept) { auto on = [&](int up, int lo) { Body& u = g_B[up]; for (const RestOn& r : u.sup) if (r.body == lo) return; RestOn r = { lo, g_B[lo].ser, g_B[lo].x }; u.sup.push_back(r); };
        for (const Contact& c : g_ct) { if (c.ln <= 0) continue; int lo = c.bb >= 0 ? c.bb : c.pb >= 0 ? g_P[c.pb].body : -1;
            if (c.n.y < -0.5f && was[c.ba] && g_B[c.ba].sleeping) { Foot f = { lo, c.p }; g_B[c.ba].feet.push_back(f); } else if (c.n.y > 0.5f && lo >= 0 && was[lo] && g_B[lo].sleeping) { Foot f = { c.ba, c.p }; g_B[lo].feet.push_back(f); }
            if (lo < 0 || lo == c.ba || !g_B[lo].alive || !g_B[c.ba].alive) continue;
            if (c.n.y < -0.15f && was[c.ba] && g_B[c.ba].sleeping) on(c.ba, lo); else if (c.n.y > 0.15f && was[lo] && g_B[lo].sleeping) on(lo, c.ba); }
        // held only from the sides, jammed in between others: then it hangs on all of those
        static std::vector<char> under; under.assign(g_B.size(), 0); for (size_t bi = 0; bi < g_B.size(); bi++) if (!g_B[bi].sup.empty() || !g_B[bi].rest.empty()) under[bi] = 1;
        for (const Contact& c : g_ct) if (c.ln > 0 && c.bb < 0 && c.pb < 0) under[c.ba] = 1;   // on the ground
        for (const Contact& c : g_ct) { int o = c.bb >= 0 ? c.bb : c.pb >= 0 ? g_P[c.pb].body : -1; if (o < 0 || o == c.ba || !g_B[o].alive || !g_B[c.ba].alive) continue;
            if (!under[c.ba] && was[c.ba] && g_B[c.ba].sleeping) on(c.ba, o); if (!under[o] && was[o] && g_B[o].sleeping) on(o, c.ba); }
        for (size_t bi = 0; bi < g_B.size(); bi++) { Body& b = g_B[bi]; if (b.alive && b.sleeping && was[bi] && !under[bi] && b.sup.empty() && !b.sphere) { b.sleeping = false; b.sleepT = b.anT = b.farT = 0; } } }   // nothing holds it at all: no sleep
    // sleeping bodies keep pressing on what holds them; wake if that is gone
    for (size_t bi = 0; bi < g_B.size(); bi++) { Body& b = g_B[bi]; if (!b.alive || !b.sleeping) continue; bool lost = false;
        for (const RestLoad& r : b.rest) { if (r.piece >= (int)g_P.size()) { lost = true; break; } Piece& q = g_P[r.piece]; if (!q.alive || q.serial != r.serial || q.body >= 0) { lost = true; break; } q.Fst += r.f; q.Tst += cross(r.p - q.pos, r.f); }
        for (size_t k = 0; k < b.sup.size() && !lost;) { const RestOn r = b.sup[k]; const Body& o = g_B[r.body]; if (o.alive && o.ser == r.ser && len2(o.x - r.x) <= (b.settled ? 6e-4f : g_heap ? 2.5e-3f : 2e-4f)) { k++; continue; }
            // one of the things under it has gone or shifted: do without that one, if the others will do
            size_t n = 0; for (const Foot& f : b.feet) if (f.body != r.body) b.feet[n++] = f; b.feet.resize(n); b.sup[k] = b.sup.back(); b.sup.pop_back(); lost = !stillStands(b); if (lost) g_lost[!o.alive ? 1 : o.ser != r.ser ? 2 : o.sleeping ? 3 : 4]++; }
        if (lost) { g_wakes[1]++; wakeBody((int)bi); } }
    // From the bottom of a heap upward, what has slept a while on ground, building or settled things becomes scenery itself:
    // out of the per-step sorting, deaf to small knocks. It comes loose again when something really hits it or its support goes.
    if (g_restOn) for (size_t bi = 0; bi < g_B.size(); bi++) { Body& b = g_B[bi]; if (!b.alive || !b.sleeping || b.settled || b.machine || b.sphere) continue; b.restT += dt; if (b.restT < 0.7f) continue;
        bool firm = true; if (b.restT < 3) for (const RestOn& r : b.sup) if (!g_B[r.body].settled) { firm = false; break; }   // (things leaning on each other would wait for one another forever: after a while they go anyway)
        if (firm) settleBody((int)bi); }
    // filter the loads: a low-pass softens impacts (contact lasts ~20 ms, not one step), a hold keeps peaks for the frame solver
    float kl = tmin(1.0f, dt / 0.02f), kh = tmin(1.0f, dt / 0.08f); const bool huge = giant();   // (a 100-ton part shrugs off a knock that would smash a brick)
    const float ks = tmin(1.0f, dt / 0.1f); 
    // once the site is full it stays full until there is real room again: hovering at the limit, every bit that crumbled let another
    // one break, and that kept a heap stirring forever
    static bool full = false; { const int al = (int)g_P.size() - (int)g_freeP.size(); full = al > (full ? g_rubbleMax * 4 / 5 : g_rubbleMax - 200); }
    for (Piece& p : g_P) { if (!p.alive) continue;
        // rubble gets crushed: a loose cabinet or wall panel with a floor slab lying on it gives way
        if (p.Fsq > 0 || p.sq > 1) { p.sq += (p.Fsq - p.sq) * ks; p.Fsq = 0; if (p.sq > 2e3f && p.body >= 0 && p.hp > 0 && !p.tough) { const float r = p.sq / crushLoad(p); if (r > 1) { const float d = p.hpMax * tmin(r - 1, 2.0f) * 3 * dt; if (p.hp > d) p.hp -= d; else if (full) p.tough = true; else p.hp = 0; } } }   // (site full of rubble: it can't break any smaller, so it stays as it is instead of stirring the heap)
        if (len2(p.Fst) + len2(p.Tst) + len2(p.Fl) + len2(p.Fh) + len2(p.Th) < 1e-6f) continue;
        p.Fl += (p.Fst - p.Fl) * kl; p.Tl += (p.Tst - p.Tl) * kl; p.Fst = p.Tst = V(0, 0, 0);
        if (len2(p.Fl) > len2(p.Fh)) { p.Fh = p.Fl; p.Th = p.Tl; } else { p.Fh += (p.Fl - p.Fh) * kh; p.Th += (p.Tl - p.Th) * kh; }
        if (len2(p.Fh) < 1e-4f && len2(p.Th) < 1e-4f) { p.Fh = p.Th = V(0, 0, 0); }
        // impact damage: past the material's impact force a piece starts to break up
        // (damage is local: a big slab or footing only loses about a block's worth per hit, not its whole self)
        // only a blow does this: weight that just lies there doesn't grind a heap to powder
        float F = p.Fhit * kl, thr = MATS[p.mat].impact * (full && p.tough ? 4.0f : 1.0f) * (huge ? tmax(1.0f, p.mass / 1500) : 1.0f); p.Fhit = 0; if (F > thr && p.item != IT_MACHINE) { p.hp -= tmin(p.hpMax, 25.0f) * 0.3f * (F / thr - 1) * 0.7f; }
    }
    g_tm[3] += qnow() - tq2;
    g_simTime += dt;
}
static void dealDamage() {   // pieces knocked to pieces by impacts
    std::vector<int> brk; for (size_t i = 0; i < g_P.size(); i++) { Piece& p = g_P[i]; if (p.alive && p.hp <= 0 && !p.burning && p.item != IT_MACHINE) brk.push_back((int)i); }
    for (int pi : brk) { Piece& p = g_P[pi]; if (!p.alive) continue; vec3 v = bodyVelAt(p.body, p.pos); emit(EV_SHATTER, p.pos, p.mass, p.mat, 0); p.hp = p.hpMax * 0.5f; shatterPiece(pi, v, tmin(1.2f, 0.15f + 0.12f * len(v))); }   // how far the bits scatter depends on how fast it was going
}

// ------------------------------------------------------------------ fire, curing, strength
static float g_fireAmt;
static void fireStep(float dt) {
    g_fireAmt = 0; std::vector<int> burning;
    for (size_t i = 0; i < g_P.size(); i++) { Piece& p = g_P[i]; if (!p.alive) continue;
        if (p.wet > 0) { p.wet -= dt; if (p.wet <= 0) { p.wet = 0; for (size_t k = 0; k < p.joints.size();) { Joint& j = g_J[p.joints[k]]; if (j.type == J_FORM) unlinkJoint(p.joints[k]); else k++; } } }
        if (p.burning) burning.push_back((int)i);
        else if (p.temp > 20) p.temp -= (p.temp - 20) * 0.15f * dt;
    }
    for (int pi : burning) {
        Piece& p = g_P[pi]; const MatInfo& M = MATS[p.mat]; p.temp = tmax(p.temp, 820 + 80 * sinf((float)g_simTime * 3 + p.seed)); p.charr = tmin(1.0f, p.charr + dt * 0.06f);
        float area = pieceArea(p); p.hp -= M.charRate * area * 1000 * dt * 0.2f; g_fireAmt += tmin(area, 3.0f);
        if (p.hp < p.hpMax * 0.06f) { emit(EV_BURNOUT, p.pos, p.mass, p.mat, 0); vec3 hh = aabbHalf(p); wakeNear(p.pos - hh - V(.1f, .1f, .1f), p.pos + hh + V(.1f, .4f, .1f), false); killPiece(pi); continue; }
        if (p.temp < M.ignite - 80) { p.burning = false; continue; }
        for (int ji : p.joints) { Joint& j = g_J[ji]; int o = j.a == pi ? j.b : j.a; if (o < 0) continue; Piece& q = g_P[o]; float up = q.pos.y > p.pos.y + 0.05f ? 1.6f : 1.0f; q.temp += 17 * up * dt; }
        vec3 hh = aabbHalf(p); vec3 mn = p.pos - hh - V(0.35f, 0.2f, 0.35f), mx = p.pos + hh + V(0.35f, 0.7f, 0.35f); u32 st = newStamp();
        auto heat = [&](int qi) { if (qi == pi || g_stamp[qi] == st) return; g_stamp[qi] = st; Piece& q = g_P[qi]; if (!q.alive) return; float up = q.pos.y - aabbHalf(q).y > p.pos.y ? 2.5f : 0.8f; q.temp += 7.5f * up * dt; };
        g_sgrid.query(mn, mx, heat); g_dgrid.query(mn, mx, heat);
    }
    for (size_t i = 0; i < g_P.size(); i++) { Piece& p = g_P[i]; if (!p.alive) continue; const MatInfo& M = MATS[p.mat]; p.temp = tmin(p.temp, 1250.0f);
        if (!p.burning && M.flammable && p.temp > M.ignite && p.hp > p.hpMax * 0.1f && p.wet <= 0) { p.burning = true; emit(EV_IGNITE, p.pos, 1, p.mat, 0); }
        float s = clampf(p.hp / tmax(p.hpMax, 1e-6f), 0, 1); if (M.flammable) s = powf(s, 1.3f);
        if (heatSoft(p.mat) && p.temp > 400) s *=tmax(0.1f, 1 - (p.temp - 400) / 500);
        if (p.wet > 0) s *= 0.15f + 0.85f * (1 - p.wet / WET_TIME);
        p.strength = s; }
}
static void heatPiece(int pi, float dT) { Piece& p = g_P[pi]; p.temp = tmin(p.temp + dT, 1300.0f); }
static void coolArea(vec3 c, vec3 dir, float range, float amt) {
    for (size_t i = 0; i < g_P.size(); i++) { Piece& p = g_P[i]; if (!p.alive) continue; vec3 d = p.pos - c; float l = len(d); if (l > range + 1.5f) continue; if (l > 0.5f && dot(d / l, dir) < 0.75f) continue; p.temp -= amt; if (p.temp < 20) p.temp = 20; if (p.burning && p.temp < MATS[p.mat].ignite - 100) p.burning = false; }
}

// ------------------------------------------------------------------ blasts (TNT equivalent, Kinney-Graham overpressure)
// cuts the part of a piece within rb of point c (along each side longer than minH) out as its own piece and returns it
static int carveChunk(int pi, vec3 c, float rb, float minH) {
    int cur = pi;
    for (int ax = 0; ax < 3 && cur >= 0; ax++) { const Piece& q = g_P[cur]; float h = q.h[ax]; if (h < minH || 2 * h < 2.5f * rb) continue;
        float l = mtmul(q.R, c - q.pos)[ax]; l = clampf(l, -h, h);
        if (l - rb > -h + 0.05f) { int a, b; splitPiece(cur, ax, l - rb, &a, &b); cur = b; if (cur < 0) break; }
        const Piece& q2 = g_P[cur]; float l2 = clampf(mtmul(q2.R, c - q2.pos)[ax], -q2.h[ax], q2.h[ax]);
        if (l2 + rb < q2.h[ax] - 0.05f) { int a, b; splitPiece(cur, ax, l2 + rb, &a, &b); cur = a; } }
    return cur;
}
static float overpressure(float Z) { Z = tmax(Z, 0.05f); float num = 808 * (1 + (Z / 4.5f) * (Z / 4.5f)); float den = sqrtf((1 + (Z / 0.048f) * (Z / 0.048f)) * (1 + (Z / 0.32f) * (Z / 0.32f)) * (1 + (Z / 1.35f) * (Z / 1.35f))); return 101325.0f * num / den; }
static void blast(vec3 c, float kg) {
    if (giant() && kg > 20) { g_failAt = c; g_failT = 30; }
    float W3 = cbrtf(tmax(kg, 0.01f)); float R = 9 * W3; std::vector<int> wreck; std::vector<vec3> wkick;
    for (size_t i = 0; i < g_P.size(); i++) {
        Piece& p = g_P[i]; if (!p.alive) continue; vec3 l = mtmul(p.R, c - p.pos); vec3 cl = V(clampf(l.x, -p.h.x, p.h.x), clampf(l.y, -p.h.y, p.h.y), clampf(l.z, -p.h.z, p.h.z));
        vec3 cw = p.pos + p.R * cl; vec3 d = cw - c; float r = len(d); if (r > R) continue; vec3 dir = r > 1e-3f ? d / r : norm(p.pos - c + V(0, 0.01f, 0));
        float Z = r / W3, P = overpressure(Z);
        float A = 0; for (int k = 0; k < 3; k++) { int a = (k + 1) % 3, b = (k + 2) % 3; A += 4 * p.h[a] * p.h[b] * fabsf(dot(mcol(p.R, k), dir)); }
        A = tmin(A, 2 * PI * tmax(r, 0.05f) * tmax(r, 0.05f));   // pressure falls off across a big face: only the part near the charge sees the peak
        // a short pulse does less than a steady push of the same pressure: scale by how long the positive phase lasts
        float td = 0.0025f * W3 * (1 + 0.25f * Z), dlf = clampf(td / 0.06f, 0.05f, 1.0f);
        vec3 F = dir * (P * A * 0.5f * dlf); float I = P * A * 0.5f * 0.0025f * W3, kv = tmin(22.0f, I / tmax(p.mass, 0.2f)); vec3 kick = dir * kv + V(0, tmin(1.5f, 0.3f * kv), 0);
        p.Fh += F; p.Th += cross(cw - p.pos, F); if (p.body < 0) { p.kick = kick; p.kickT = 0.3f; }
        if (p.body >= 0) { Body& b = g_B[p.body]; b.v += kick * (p.mass * b.invM); b.w += b.invIw * cross(cw - b.x, kick * p.mass) * 0.5f; wakeBody(p.body); }
        if (MATS[p.mat].flammable && Z < 1.4f) p.temp += 450;
        float brisance = brisanceOf(p.mat);
        if (Z < brisance && p.item != IT_MACHINE) { wreck.push_back((int)i); wkick.push_back(bodyVelAt(p.body, p.pos) + kick); } else if (P * A > MATS[p.mat].impact * 4) p.hp -= tmin(p.hpMax, 25.0f) * 0.3f;
    }
    for (size_t k = 0; k < wreck.size(); k++) { int pi = wreck[k]; if (!g_P[pi].alive) continue;
        // a long piece only loses the part near the charge: cut that chunk out (along each long side), then break it up
        float rb = 0; { const Piece& p = g_P[pi]; float br = brisanceOf(p.mat); rb = tmax(0.12f, br * W3 * 0.8f); }
        if (g_P[pi].body < 0 && g_P[pi].mass > 40) addShock(g_P[pi].pos);
        int cur = carveChunk(pi, c, rb, 0.3f);
        if (cur < 0 || !g_P[cur].alive) continue; Piece& p = g_P[cur]; emit(EV_SHATTER, p.pos, p.mass, p.mat, 0); shatterPiece(cur, wkick[k], len(wkick[k]) * 0.3f + 1.5f); }
    for (size_t bi = 0; bi < g_B.size(); bi++) { Body& b = g_B[bi]; if (!b.alive || !b.sphere) continue; vec3 d = b.x - c; float r = len(d); if (r < R) { b.v += norm(d) * (overpressure(r / W3) * 0.4f * 0.0025f * W3 * b.invM); wakeBody((int)bi); } }
    if (!g_guys.empty()) blastGuys(c, 0.9f * W3);
    wakeNear(c - V(R, R, R), c + V(R, R, R)); g_urgent = true; g_blastT = 0.2f;
}

// ------------------------------------------------------------------ ray casts
static bool rayBox(vec3 o, vec3 d, vec3 c, const mat3& R, vec3 h, float& t, vec3& n) {
    vec3 lo = mtmul(R, o - c), ld = mtmul(R, d); float t0 = -1e9f, t1 = 1e9f; int ax = -1; float sg = 1;
    for (int k = 0; k < 3; k++) { if (fabsf(ld[k]) < 1e-9f) { if (lo[k] < -h[k] || lo[k] > h[k]) return false; continue; }
        float a = (-h[k] - lo[k]) / ld[k], b = (h[k] - lo[k]) / ld[k]; float s = -1; if (a > b) { float tt = a; a = b; b = tt; s = 1; } if (a > t0) { t0 = a; ax = k; sg = s; } t1 = tmin(t1, b); if (t0 > t1) return false; }
    if (t1 < 0 || ax < 0) return false; t = t0 < 0 ? 0 : t0; vec3 nl = V(0, 0, 0); nl[ax] = sg; n = R * nl; return true;
}
static int rayPieces(vec3 o, vec3 d, float maxT, float& tHit, vec3& nHit, bool machines = true) {
    int best = -1; tHit = maxT;
    for (size_t i = 0; i < g_P.size(); i++) { const Piece& p = g_P[i]; if (!p.alive || (!machines && p.item == IT_MACHINE)) continue; vec3 hh = aabbHalf(p); vec3 dc = p.pos - o; float pr = dot(dc, d); float r2 = len2(hh);
        if (pr < -sqrtf(r2) || pr > tHit + sqrtf(r2)) continue; if (len2(dc - d * pr) > r2) continue;
        float t; vec3 n; if (rayBox(o, d, p.pos, p.R, p.h, t, n) && t < tHit) { tHit = t; nHit = n; best = (int)i; } }
    return best;
}

// ------------------------------------------------------------------ the frame step
static void topoIfDirty() { if (!g_topoDirty) return; double t = qnow(); recomputeTopology(); g_tm[0] += qnow() - t; }
static void simFrame(float dt, int steps, float stepDt) {
    g_breaksThisFrame = 0;
    { int standing = 0, down = 0; for (Piece& p : g_P) if (p.alive) { if (p.kickT > 0) p.kickT -= dt; if (p.body < 0) standing++; else down++; }
      // only while nothing is going on: what snaps in place would count as standing too, and raise the limit without end
      static int was = 0; static float same = 0; if (standing + down != was) { was = standing + down; same = 0; } else same += dt;
      if (down * 20 < standing && (g_calm > 0 || same > 0.5f)) g_rubbleMax = tmax(g_rubbleMax, tmin(MAX_ALIVE - 2000, standing * 8 / 5));
      if (g_solid) { for (const Body& b : g_B) if (b.alive && towering(b)) standing += (int)b.pcs.size(); g_rubbleMax = tmax(12000, standing + 10000); } }   // what lies in the street of this one is limited by itself, or it would bury the machine as well
    topoIfDirty();
    // with thousands of things in motion one step per frame has to do (sleepers are cheap and don't count)
    { static bool coarse = false; int awake = 0; for (const Body& b : g_B) if (b.alive && !b.sleeping) awake++; coarse = awake > (coarse ? 1500 : 2500); const bool wasHeap = g_heap; g_heap = awake > (g_heap ? 400 : 7000);
      if (wasHeap && !g_heap) for (Body& b : g_B) if (b.alive && b.sleeping) for (RestOn& r : b.sup) if (g_B[r.body].alive && g_B[r.body].ser == r.ser && len2(g_B[r.body].x - r.x) < 4e-4f) r.x = g_B[r.body].x;   // strict again from here on, without waking everything at once: only what would be left hanging
      if (coarse && steps > 1) { stepDt *= steps; steps = 1; } }   // a frame shorter than a step has none at all: never make that a step of length zero, everything in it would lose its speed
    for (int s = 0; s < steps; s++) { physicsStep(stepDt); if (!g_snaps.empty()) doSnaps(); topoIfDirty(); }
    { double t = qnow(); dealDamage(); g_tm[4] += qnow() - t; } topoIfDirty();
    static float fireT = 0; fireT += dt; if (fireT > 0.1f) { double t = qnow(); fireStep(fireT); g_tm[5] += qnow() - t; fireT = 0; topoIfDirty(); }
    { double t = qnow(); solveStructures(dt); g_tm[6] += qnow() - t; } topoIfDirty();
    if (!g_whips.empty()) whipStep(dt);
    // prune lost tiny debris when there is too much, but never a bit that something else lies on
    int alive = (int)g_P.size() - (int)g_freeP.size(); static float pruneT = 0; pruneT += dt; if (alive > g_rubbleMax + 500 && pruneT > 0.25f) { pruneT = 0;
        static std::vector<char> bears; bears.assign(g_B.size(), 0); for (const Body& b : g_B) if (b.alive && b.sleeping) for (const RestOn& r : b.sup) bears[r.body] = 1;
        for (size_t i = 0; i < g_P.size() && alive > g_rubbleMax; i++) { Piece& p = g_P[i]; if (p.alive && p.body >= 0 && pieceVol(p) < 0.002f && g_B[p.body].sleeping && !bears[p.body]) { killPiece((int)i); alive--; } } }
}
static void setGridCell(float c) { g_sgrid.cell = g_dgrid.cell = g_rgrid.cell = c; g_sgrid.clear(); g_dgrid.clear(); g_rgrid.clear(); }   // a tower of 40' slabs wants bigger cells than a shed
static bool hugeSite() { return g_sgrid.cell > 1.5f; }
static void clearWorld() { clearGuys(); g_rubbleMax = 12000; g_sgrid.cell = g_dgrid.cell = g_rgrid.cell = 1.0f; g_rgrid.clear(); g_restChurn = 0; g_P.clear(); g_J.clear(); g_B.clear(); g_C.clear(); g_freeP.clear(); g_freeJ.clear(); g_freeB.clear(); g_ct.clear(); g_old.clear(); g_ev.clear(); g_topoDirty = true; g_staticDirty = true; g_rope.on = false; g_drive.on = false; g_grip.on = false; g_shock.clear(); g_calm = 3; g_blastT = 0; for (SolveScratch& s : g_sBig) s.sig = 0; rebuildStaticGrid(); g_dgrid.clear(); }
