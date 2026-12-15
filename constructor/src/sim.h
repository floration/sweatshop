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
        else { int spins = 0; while (gen.load(std::memory_order_acquire) == g) { if (++spins > 2000) std::this_thread::yield(); } } } };
// timing of the simulation stages (ms, summed until someone reads and clears them)
static double g_tm[8]; static int g_nanFixes;
static inline bool finite3(vec3 v) { return fabsf(v.x) < 1e30f && fabsf(v.y) < 1e30f && fabsf(v.z) < 1e30f; }   // false for NaN and infinity
static inline double qnow() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

// ------------------------------------------------------------------ materials
enum { MT_SPF, MT_PLY, MT_OSB, MT_DRYWALL, MT_CMU, MT_BRICK, MT_CONCRETE, MT_STEELW, MT_HSS, MT_GLASS, MT_MACHINE,
       MT_OAK, MT_GLULAM, MT_METAL, MT_STONE, MT_ADOBE, MT_GLASSBLOCK, MT_STRAW, MT_FOAM, MT_SANDBAG, MT_STEELW12, MT_HSS6, MT_PLATE,
       MT_ALUM, MT_CLT, MT_MARBLE, MT_LIMESTONE, MT_TERRACOTTA, MT_LOG, MT_COPPER, MT_STEELW24, MT_STEELW14, MT_COUNT };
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
};
static inline bool isWoodish(int m) { return m == MT_SPF || m == MT_PLY || m == MT_OSB || m == MT_DRYWALL || m == MT_OAK || m == MT_GLULAM || m == MT_CLT || m == MT_LOG; }
static inline bool isSteel(int m) { return m == MT_STEELW || m == MT_HSS || m == MT_STEELW12 || m == MT_HSS6 || m == MT_PLATE || m == MT_STEELW24 || m == MT_STEELW14; }
static inline bool heatSoft(int m) { return isSteel(m) || m == MT_METAL || m == MT_ALUM || m == MT_COPPER; }
static inline bool isLoose(int m) { return m == MT_STRAW || m == MT_SANDBAG; }   // stacked, never fastened
static inline float brisanceOf(int m) { return m == MT_GLASS ? 6.0f : m == MT_GLASSBLOCK ? 3.0f : m == MT_FOAM ? 2.0f : MATS[m].masonry || m == MT_DRYWALL ? 1.2f : m == MT_CONCRETE ? 0.6f : isSteel(m) ? 0.15f : m == MT_METAL ? 0.4f : m == MT_SANDBAG ? 0.5f : 0.8f; }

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
};
static const int NITEMS = (int)(sizeof ITEMS / sizeof ITEMS[0]);
enum { IT_2X4, IT_2X6, IT_2X10, IT_4X4, IT_DECK, IT_OSB, IT_PLY, IT_DRYWALL, IT_GLASS, IT_CMU, IT_HCMU, IT_BRICK, IT_SLAB, IT_FOOTING, IT_CWALL, IT_COLUMN, IT_BEAM, IT_PIER, IT_W8, IT_HSS,
       IT_2X8, IT_2X12, IT_6X6, IT_1X6, IT_OAK8, IT_GLULAM, IT_PLY12, IT_TYPEX, IT_CORR, IT_FOAM, IT_STONE, IT_STONE12, IT_ADOBE, IT_GBLOCK, IT_STRAW, IT_SANDBAG, IT_SLAB6, IT_JERSEY, IT_W12, IT_HSS6, IT_PLATE,
       IT_LOG, IT_CLT, IT_COPPER, IT_MARBLE, IT_LIME, IT_TILE, IT_DRUM, IT_PLANK, IT_W24, IT_W14, IT_MULLION,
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
       J_BRADS, J_STAPLES, J_SPIKES, J_LAGS, J_THRUBOLT, J_STRAP, J_ADHESIVE, J_EPOXY, J_FILLET, J_TAPE, J_COUNT };
static const char* JT_NAME[J_COUNT] = { "RESTING", "NAILED", "SCREWED", "GLUED", "MORTARED", "CAST CONCRETE", "ANCHORED", "BOLTED", "CAST INTO GROUND", "FORMWORK", "WELDED", "MOMENT CONNECTION",
    "BRADDED", "STAPLED", "SPIKED", "LAG-SCREWED", "THROUGH-BOLTED", "STRAPPED", "ADHESIVE", "EPOXIED", "WELDED", "TAPED" };
static inline bool isMechJoint(int t) { return t == J_NAILS || t == J_SCREWS || t == J_ANCHOR || t == J_BOLT || (t >= J_BRADS && t <= J_STRAP); }

struct Piece {
    bool alive; u32 serial; int item, mat; vec3 h; vec3 pos; quat q; mat3 R;
    int body; vec3 lpos; quat lq;
    float mass, hp, hpMax, temp, strength, lastStrength, wet; bool burning, rebar;
    vec3 Fst, Tst, Fl, Tl, Fh, Th;   // contact loads: this step, low-passed (soft impacts), held for the frame solver
    double x[6]; float util; int comp, slot; u32 seed;
    float kickT; vec3 kick; float creakT; int look; float charr;
    std::vector<int> joints;
};
struct Joint {
    bool alive; int a, b, type; vec3 pA, nA, t1A, t2A, pB; float e1, e2; int nf;
    float kn, ks, kb1, kb2, kt, T, Cc, S, M1, M2, Tq, mu, util;
};
struct RestLoad { int piece; u32 serial; vec3 p, f; };
struct Body {
    bool alive, sleeping, machine, sphere, massDirty; vec3 x, v, w; quat q; float m, invM, sleepT, radius; mat3 Il, invIl, invIw;
    std::vector<int> pcs; std::vector<RestLoad> rest; vec3 mn, mx; bool grounded; float hitT;
};
struct Comp { std::vector<int> pcs, jts; bool grounded, machine, dirty, converged; int body, its; std::vector<double> lastF, cgP; double cgRz; float maxUtil, res; };
enum { EV_IMPACT, EV_JOINT, EV_SNAP, EV_CREAK, EV_SHATTER, EV_IGNITE, EV_BURNOUT, EV_CRUMBLE };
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
static int g_solveOps, g_solveBudget = 300000, g_solveCap = 300000; static bool g_urgent;
static void emit(int type, vec3 p, float mag, int a = 0, int b = 0) { if (!finite3(p) || !(fabsf(mag) < 1e30f)) return; if (g_ev.size() < 600) { SimEvent e = { type, p, mag, a, b }; g_ev.push_back(e); } }

// ------------------------------------------------------------------ broadphase: a hashed uniform grid
struct Grid {
    static const int NB = 1 << 16; float cell = 1.0f; std::vector<int> head, next, item;
    void clear() { if ((int)head.size() != NB) head.assign(NB, -1); else std::fill(head.begin(), head.end(), -1); next.clear(); item.clear(); }
    static u32 hc(int x, int y, int z) { return ((u32)x * 73856093u ^ (u32)y * 19349663u ^ (u32)z * 83492791u) & (NB - 1); }
    void insert(int id, vec3 mn, vec3 mx) {
        int x0 = (int)floorf(mn.x / cell), y0 = (int)floorf(mn.y / cell), z0 = (int)floorf(mn.z / cell), x1 = (int)floorf(mx.x / cell), y1 = (int)floorf(mx.y / cell), z1 = (int)floorf(mx.z / cell);
        x1 = tmin(x1, x0 + 40); y1 = tmin(y1, y0 + 40); z1 = tmin(z1, z0 + 40);
        for (int x = x0; x <= x1; x++) for (int y = y0; y <= y1; y++) for (int z = z0; z <= z1; z++) { u32 b = hc(x, y, z); item.push_back(id); next.push_back(head[b]); head[b] = (int)item.size() - 1; }
    }
    template<class F> void query(vec3 mn, vec3 mx, F f) {
        if (head.empty()) return;
        int x0 = (int)floorf(mn.x / cell), y0 = (int)floorf(mn.y / cell), z0 = (int)floorf(mn.z / cell), x1 = (int)floorf(mx.x / cell), y1 = (int)floorf(mx.y / cell), z1 = (int)floorf(mx.z / cell);
        x1 = tmin(x1, x0 + 40); y1 = tmin(y1, y0 + 40); z1 = tmin(z1, z0 + 40);
        for (int x = x0; x <= x1; x++) for (int y = y0; y <= y1; y++) for (int z = z0; z <= z1; z++) for (int e = head[hc(x, y, z)]; e >= 0; e = next[e]) f(item[e]);
    }
};
static Grid g_sgrid, g_dgrid; static std::vector<u32> g_stamp; static u32 g_stampN = 1;
static u32 newStamp() { if ((int)g_stamp.size() < (int)g_P.size()) g_stamp.resize(g_P.size() + 1024, 0); return ++g_stampN; }

// ------------------------------------------------------------------ piece helpers
static inline vec3 aabbHalf(const Piece& p) { vec3 r; for (int i = 0; i < 3; i++) r[i] = fabsf(p.R.m[i][0]) * p.h.x + fabsf(p.R.m[i][1]) * p.h.y + fabsf(p.R.m[i][2]) * p.h.z; return r; }
static inline vec3 collHalf(const Piece& p) { return V(tmax(p.h.x, 0.02f), tmax(p.h.y, 0.02f), tmax(p.h.z, 0.02f)); }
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
    if (sa && sb) return mode == FM_WELD ? J_FILLET : mode == FM_BRADS || mode == FM_STAPLES ? J_ANCHOR : J_BOLT;
    if (sa || sb) return anchorType(mode);
    switch (mode) { case FM_BRADS: return J_BRADS; case FM_STAPLES: return J_STAPLES; case FM_SPIKES: return J_SPIKES; case FM_SCREWS: return J_SCREWS; case FM_LAGS: return J_LAGS;
    case FM_THRUBOLT: return J_THRUBOLT; case FM_STRAPS: return J_STRAP; default: return J_NAILS; }
}
static void jointCaps(Joint& j) {
    const Piece& A = g_P[j.a]; int ma = A.mat, mb = j.b >= 0 ? g_P[j.b].mat : -1; bool rebar = A.rebar && (j.b < 0 || g_P[j.b].rebar);
    float e1 = tmax(j.e1, 0.005f), e2 = tmax(j.e2, 0.005f), Ar = e1 * e2, el = tmax(e1, e2);
    float comp = tmin(MATS[ma].comp, mb >= 0 ? MATS[mb].comp : 4e5f) * Ar;   // the ground bears about 400 kPa
    bool dw = ma == MT_DRYWALL || mb == MT_DRYWALL || ma == MT_FOAM || mb == MT_FOAM;
    j.mu = (MATS[ma].masonry || (mb >= 0 && MATS[mb].masonry) || ma == MT_CONCRETE) ? 0.6f : 0.5f; j.nf = 0;
    float T = 0, S = 0, kn = 0, ks = 0;
    auto fast = [&](float sh, float wd, float kper, float spacing, int mn, int mx) { j.nf = tmin(mx, tmax(mn, (int)(el / spacing) + 1)); T = j.nf * wd; S = j.nf * sh; kn = j.nf * kper * 1.3f; ks = j.nf * kper; };
    switch (j.type) {
    case J_FRICTION: kn = 2e9f * Ar; ks = 0.5f * kn; break;
    case J_NAILS: fast(dw ? 300.f : 900.f, dw ? 120.f : 300.f, 1.5e6f, 0.15f, 2, 48); break;
    case J_SCREWS: fast(dw ? 350.f : 1100.f, dw ? 250.f : 1500.f, 2e6f, 0.15f, 2, 48); break;
    case J_ANCHOR: fast(4000, 3000, 8e6f, 0.4f, 1, 24); break;
    case J_BOLT: fast(30000, 40000, 5e7f, 0.1f, 2, 16); break;   // rows of bolts at about 4"
    case J_GLUE: T = (dw ? 0.3e6f : 0.8e6f) * Ar; S = (dw ? 0.4e6f : 1.2e6f) * Ar; kn = 3e9f * Ar; ks = 1.2e9f * Ar; break;
    case J_MORTAR: T = (rebar ? 3e6f : 0.15e6f) * Ar; S = (rebar ? 1.5e6f : 0.3e6f) * Ar; kn = 5e9f * Ar; ks = 2e9f * Ar; break;
    case J_CONCRETE: T = (rebar ? 8e6f : 1.5e6f) * Ar; S = (rebar ? 5e6f : 2.5e6f) * Ar; kn = 1e10f * Ar; ks = 4e9f * Ar; break;
    case J_GROUNDCAST: T = (A.rebar ? 2e6f : 1e6f) * Ar; S = 1.5e6f * Ar; kn = 1e10f * Ar; ks = 4e9f * Ar; break;
    case J_FORM: T = S = 1e12f; kn = 1e10f * tmax(Ar, 0.01f); ks = 4e9f * tmax(Ar, 0.01f); comp = 1e12f; break;
    case J_WELD: T = S = 1e15f; kn = 1e10f; ks = 1e10f; comp = 1e15f; break;
    case J_MOMENT: T = 40e6f * Ar; S = 30e6f * Ar; kn = 5e10f * Ar; ks = 2e10f * Ar; break;   // welded flanges and a bolted web: a high-rise frame joint
    // per fastener: shear N, withdrawal N, stiffness N/m, spacing m, fewest, most
    case J_BRADS: fast(dw ? 120.f : 220.f, dw ? 50.f : 80.f, 0.5e6f, 0.10f, 2, 60); break;
    case J_STAPLES: fast(dw ? 180.f : 380.f, dw ? 90.f : 200.f, 0.8e6f, 0.08f, 2, 80); break;
    case J_SPIKES: fast(dw ? 300.f : 1900.f, dw ? 120.f : 700.f, 3e6f, 0.20f, 2, 32); break;
    case J_LAGS: fast(dw ? 400.f : 4500.f, dw ? 300.f : 6000.f, 1e7f, 0.30f, 1, 16); break;
    case J_THRUBOLT: fast(dw ? 500.f : 12000.f, dw ? 400.f : 20000.f, 2e7f, 0.30f, 1, 16); break;
    case J_STRAP: fast(dw ? 400.f : 5000.f, dw ? 300.f : 6500.f, 1e7f, 0.40f, 1, 12); break;   // hangers and ties: strong against uplift
    case J_ADHESIVE: T = (dw ? 0.35e6f : 1.6e6f) * Ar; S = (dw ? 0.45e6f : 2.2e6f) * Ar; kn = 4e9f * Ar; ks = 1.6e9f * Ar; break;
    case J_EPOXY: T = (dw ? 0.4e6f : 5e6f) * Ar; S = (dw ? 0.5e6f : 7e6f) * Ar; kn = 6e9f * Ar; ks = 2.4e9f * Ar; break;
    case J_FILLET: T = 60e6f * Ar; S = 45e6f * Ar; kn = 5e10f * Ar; ks = 2e10f * Ar; break;   // a fillet weld all the way round the patch
    case J_TAPE: T = tmin(0.03e6f * Ar, 400.0f); S = tmin(0.05e6f * Ar, 600.0f); kn = 3e8f * Ar; ks = 1e8f * Ar; break;
    }
    kn = tmax(kn, 2e5f); ks = tmax(ks, 1e5f);
    float knRot = kn;   // turning stiffness stays the fasteners'; pushing straight in, the parts bear on each other like any contact
    bool mech = isMechJoint(j.type);
    if (mech || j.type == J_TAPE) kn = tmax(kn, 2e9f * Ar);
    float Mf = mech ? S / 6 : 0;   // fasteners also resist turning by shear across the patch
    j.T = T; j.S = S; j.Cc = comp; j.M1 = T * e2 / 5 + Mf * e2; j.M2 = T * e1 / 5 + Mf * e1; j.Tq = S * el / 4;
    j.kn = kn; j.ks = ks; j.kb1 = knRot * e2 * e2 / 12; j.kb2 = knRot * e1 * e1 / 12; j.kt = ks * (e1 * e1 + e2 * e2) / 12;
}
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
static int g_lastBroke = -1; static bool g_cgResume = true; static double g_acceptRes = 1e-4; static void (*g_breakLog)(int ji) = nullptr;
static void breakJoint(int ji, bool loud) {
    if (g_breakLog && g_J[ji].alive) g_breakLog(ji);
    Joint& j = g_J[ji]; if (!j.alive) return;
    if (loud && j.type != J_FRICTION && j.type != J_FORM) { vec3 p, n, t1, t2; jointWorld(j, p, n, t1, t2); emit(EV_JOINT, p, (float)j.nf, j.type, g_P[j.a].mat); g_breaksThisFrame++; g_lastBroke = ji; }
    unlinkJoint(ji);
}

// ------------------------------------------------------------------ bodies
static void wakeBody(int b);
static void wakeNear(vec3 mn, vec3 mx);
static int allocBody() {
    int i; if (!g_freeB.empty()) { i = g_freeB.back(); g_freeB.pop_back(); } else { i = (int)g_B.size(); g_B.push_back(Body()); }
    Body& b = g_B[i]; std::vector<int> keep; keep.swap(b.pcs); keep.clear(); std::vector<RestLoad> kr; kr.swap(b.rest); kr.clear(); b = Body(); b.pcs.swap(keep); b.rest.swap(kr);
    b.alive = true; b.q = Q(1, 0, 0, 0); return i;
}
static void freeBody(int i) { Body& b = g_B[i]; if (!b.alive) return; b.alive = false; b.pcs.clear(); b.rest.clear(); g_freeB.push_back(i); }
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
    for (int pi : pcs) { Piece& p = g_P[pi]; vec3 d = boxInertiaDiag(p.h, p.mass); mat3 D = M3(V(d.x, 0, 0), V(0, d.y, 0), V(0, 0, d.z)); mat3 Iw = p.R * D * mtrans(p.R); vec3 r = p.pos - com;
        Iw = Iw + mscale(mident(), p.mass * dot(r, r)) + mscale(outer(r, r), -p.mass); I = I + Iw; p.body = bi; p.lpos = r; p.lq = p.q; }
    b.m = M; b.invM = 1 / tmax(M, 1e-6f); b.x = com; b.q = Q(1, 0, 0, 0); b.Il = I; b.invIl = minv(I); b.v = v; b.w = w; b.sleeping = false; b.sleepT = 0; b.massDirty = false;
    updateBodyPieces(b); return bi;
}
static void wakeBody(int bi) {
    if (bi < 0 || !g_B[bi].alive || !g_B[bi].sleeping) return; Body& b = g_B[bi]; b.sleeping = false; b.sleepT = 0; b.rest.clear();
    vec3 mn = b.mn - V(0.05f, 0.05f, 0.05f), mx = b.mx + V(0.05f, 0.1f, 0.05f);
    for (size_t i = 0; i < g_B.size(); i++) { Body& o = g_B[i]; if (!o.alive || !o.sleeping) continue; if (o.mn.x > mx.x || o.mx.x < mn.x || o.mn.y > mx.y || o.mx.y < mn.y || o.mn.z > mx.z || o.mx.z < mn.z) continue; wakeBody((int)i); }
}
static void wakeNear(vec3 mn, vec3 mx) {
    for (size_t i = 0; i < g_B.size(); i++) { Body& o = g_B[i]; if (!o.alive || !o.sleeping) continue; if (o.mn.x > mx.x || o.mx.x < mn.x || o.mn.y > mx.y || o.mx.y < mn.y || o.mn.z > mx.z || o.mx.z < mn.z) continue; wakeBody((int)i); }
}
static void killPiece(int pi) {
    Piece& p = g_P[pi]; if (!p.alive) return;
    while (!p.joints.empty()) unlinkJoint(p.joints.back());
    vec3 hh = aabbHalf(p); wakeNear(p.pos - hh - V(0.1f, 0.1f, 0.1f), p.pos + hh + V(0.1f, 0.3f, 0.1f));
    if (p.body >= 0) { Body& b = g_B[p.body]; for (size_t k = 0; k < b.pcs.size(); k++) if (b.pcs[k] == pi) { b.pcs[k] = b.pcs.back(); b.pcs.pop_back(); break; } b.massDirty = true; }
    else g_staticDirty = true;
    p.alive = false; p.body = -1; g_freeP.push_back(pi); g_topoDirty = true;
}

// ------------------------------------------------------------------ contact geometry (shared by joints and collisions)
struct OBB { vec3 c; vec3 u[3]; vec3 e; };
struct CPt { vec3 p; float d; };
static OBB obbOf(const Piece& p, float grow = 0) { OBB o; o.c = p.pos; for (int i = 0; i < 3; i++) o.u[i] = mcol(p.R, i); o.e = collHalf(p) + V(grow, grow, grow); return o; }
// separating axis test with a clipped manifold. n points from A to B. Returns the number of points (0 = apart).
static int boxBox(const OBB& A, const OBB& B, vec3& nOut, CPt* out, float& depthOut) {
    vec3 d = B.c - A.c; float Rm[3][3], AR[3][3];
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) { Rm[i][j] = dot(A.u[i], B.u[j]); AR[i][j] = fabsf(Rm[i][j]) + 1e-6f; }
    float best = 1e9f; int axis = -1; vec3 bn = V(0, 1, 0);
    for (int i = 0; i < 3; i++) { float ra = A.e[i], rb = B.e[0] * AR[i][0] + B.e[1] * AR[i][1] + B.e[2] * AR[i][2], dist = dot(d, A.u[i]), pen = ra + rb - fabsf(dist); if (pen < 0) return 0; if (pen < best) { best = pen; axis = i; bn = dist < 0 ? -A.u[i] : A.u[i]; } }
    for (int j = 0; j < 3; j++) { float ra = A.e[0] * AR[0][j] + A.e[1] * AR[1][j] + A.e[2] * AR[2][j], rb = B.e[j], dist = dot(d, B.u[j]), pen = ra + rb - fabsf(dist); if (pen < 0) return 0; if (pen < best * 0.98f) { best = pen; axis = 3 + j; bn = dist < 0 ? -B.u[j] : B.u[j]; } }
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) {
        vec3 L = cross(A.u[i], B.u[j]); float l = len(L); if (l < 1e-3f) continue; L = L / l;
        float ra = A.e[0] * fabsf(dot(A.u[0], L)) + A.e[1] * fabsf(dot(A.u[1], L)) + A.e[2] * fabsf(dot(A.u[2], L)), rb = B.e[0] * fabsf(dot(B.u[0], L)) + B.e[1] * fabsf(dot(B.u[1], L)) + B.e[2] * fabsf(dot(B.u[2], L));
        float dist = dot(d, L), pen = ra + rb - fabsf(dist); if (pen < 0) return 0; if (pen * 1.05f + 0.002f < best) { best = pen; axis = 6 + i * 3 + j; bn = dist < 0 ? -L : L; } }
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
        int no = 0; for (int i = 0; i < np && no < 8; i++) { float dp = dot(rn, rc - poly[i]); if (dp < -0.004f) continue; out[no].p = poly[i] + rn * (dp * 0.5f); out[no].d = dp; no++; }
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
    CPt pts[8]; float dep; int np = boxBox(a, b, n, pts, dep); if (!np || dep > 0.04f) return false;
    basis(n, t1, t2); vec3 c = V(0, 0, 0); for (int i = 0; i < np; i++) c += pts[i].p; c = c / (float)np;
    float mn1 = 1e9f, mx1 = -1e9f, mn2 = 1e9f, mx2 = -1e9f; for (int i = 0; i < np; i++) { float u = dot(pts[i].p - c, t1), w = dot(pts[i].p - c, t2); mn1 = tmin(mn1, u); mx1 = tmax(mx1, u); mn2 = tmin(mn2, w); mx2 = tmax(mx2, w); }
    e1 = mx1 - mn1; e2 = mx2 - mn2; if (e1 < 0.004f || e2 < 0.004f) return false; p = c; return true;
}
static bool overlapsAny(vec3 pos, vec3 hh, int ignore = -1) {   // for placement: does an axis-aligned box dig into anything?
    bool hit = false; u32 st = newStamp();
    auto test = [&](int qi) { if (hit || qi == ignore || g_stamp[qi] == st) return; g_stamp[qi] = st; const Piece& q = g_P[qi]; if (!q.alive) return;
        vec3 qh = aabbHalf(q); bool ov = true; for (int k = 0; k < 3; k++) if (fabsf(pos[k] - q.pos[k]) >= hh[k] + qh[k] - 0.004f) ov = false;
        if (ov) { if (axisAligned(q)) hit = true; else { Piece tmp; tmp.pos = pos; tmp.R = mident(); tmp.h = hh - V(0.004f, 0.004f, 0.004f); OBB a = obbOf(tmp), b = obbOf(q); a.e = tmp.h; b.e = q.h; vec3 n; CPt pt[8]; float d; if (boxBox(a, b, n, pt, d) && d > 0.004f) hit = true; } } };
    g_sgrid.query(pos - hh, pos + hh, test); g_dgrid.query(pos - hh, pos + hh, test); return hit;
}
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
        int ni = allocPiece(); Piece& N = g_P[ni]; std::vector<int> keepJ; keepJ.swap(N.joints); keepJ.clear(); u32 ser = N.serial; N = P; N.joints.swap(keepJ); N.serial = ser; N.alive = true;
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
    float mx = tmax(P.h.x, tmax(P.h.y, P.h.z)) * 2; int maxDepth = P.mat == MT_GLASS ? 3 : MATS[P.mat].masonry || P.mat == MT_CONCRETE ? 2 : P.mat == MT_DRYWALL ? 2 : 1;
    int alive = (int)g_P.size() - (int)g_freeP.size();
    if (mx < 0.1f || depth >= maxDepth || alive > 9000) {
        if (mx < 0.14f || alive > 9000 || P.mat == MT_GLASS || (P.mat == MT_DRYWALL && depth >= 1)) { emit(EV_CRUMBLE, P.pos, pieceVol(P), P.mat, (int)(P.seed & 255)); killPiece(pi); return; }
        P.kick = vel + rndDir() * spread - bodyVelAt(P.body, P.pos); P.kickT = 0.4f; if (P.body >= 0) { g_B[P.body].massDirty = true; wakeBody(P.body); } g_topoDirty = true; return;
    }
    int ax = 0; for (int k = 1; k < 3; k++) if (P.h[k] > P.h[ax]) ax = k;
    float s = P.h[ax] * rnd(-0.35f, 0.35f); int a, b; splitPiece(pi, ax, s, &a, &b);
    if (a >= 0) shatterPiece(a, vel, spread, depth + 1); if (b >= 0) shatterPiece(b, vel, spread, depth + 1);
}

// ------------------------------------------------------------------ topology: who is connected to what
static void rebuildStaticGrid() {
    g_staticDirty = false; g_sgrid.clear();
    for (size_t i = 0; i < g_P.size(); i++) { const Piece& p = g_P[i]; if (!p.alive || p.body >= 0) continue; vec3 hh = aabbHalf(p); g_sgrid.insert((int)i, p.pos - hh, p.pos + hh); }
}
static std::vector<int> g_par;
static int findp(int i) { while (g_par[i] != i) { g_par[i] = g_par[g_par[i]]; i = g_par[i]; } return i; }
static void recomputeTopology() {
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
    g_C.clear(); g_C.resize(nc);
    for (int c = 0; c < nc; c++) { Comp& C = g_C[c]; C.pcs = mem[c]; C.grounded = cg[c] != 0; C.body = cg[c] ? -1 : compBody[c]; C.machine = false; C.dirty = true; C.converged = false; C.its = 0; C.maxUtil = 0;
        for (size_t k = 0; k < C.pcs.size(); k++) { Piece& p = g_P[C.pcs[k]]; p.comp = c; p.slot = (int)k; if (p.item == IT_MACHINE) C.machine = true; } }
    for (size_t k = 0; k < g_J.size(); k++) { const Joint& j = g_J[k]; if (!j.alive || !g_P[j.a].alive) continue; int c = g_P[j.a].comp; if (c >= 0) g_C[c].jts.push_back((int)k); }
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
struct SolveScratch { std::vector<JW> jw; std::vector<double> x, f, r, z, p, Ap, Minv, kreg; };
static SolveScratch g_ss;
static void Kmul(const std::vector<JW>& jw, int np, const double* kreg, const double* x, double* y) {
    for (int i = 0; i < np * 6; i++) y[i] = kreg[i] * x[i];
    for (const JW& w : jw) { double f[3], m[3], c[3]; jwForce(w, x, f, m); double* ya = y + 6 * w.ia;
        dcross(w.rA, f, c); for (int k = 0; k < 3; k++) { ya[k] -= f[k]; ya[3 + k] -= c[k] + m[k]; }
        if (w.ib >= 0) { double* yb = y + 6 * w.ib; dcross(w.rB, f, c); for (int k = 0; k < 3; k++) { yb[k] += f[k]; yb[3 + k] += c[k] + m[k]; } } }
}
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
struct SecLoad { vec3 r, f, c, e; };   // in the piece's frame; e = half size of the bearing patch along each local axis (spread evenly)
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
    Piece& P = g_P[pi]; vec3 ax = mcol(P.R, axis); vec3 p = P.pos + ax * at; emit(EV_SNAP, p, P.mass, P.mat, 0); g_breaksThisFrame++;
    int a, b; splitPiece(pi, axis, at, &a, &b);
    // the two halves don't stay glued: the cut is clean
}
// one group of connected pieces: load it, solve it (warm started), then let go of whatever is overloaded
static void solveComp(int ci, float dt) {
    Comp& C = g_C[ci]; if (C.machine) return; int np = (int)C.pcs.size(); if (!np) return;
    bool active = C.dirty || !C.converged;
    if (C.grounded) { for (int pi : C.pcs) { Piece& p = g_P[pi]; if (len2(p.Fh) > 0.25f || len2(p.Th) > 0.25f || fabsf(p.strength - p.lastStrength) > 0.04f) { active = true; } } }
    else {   // loose debris only needs checking when something hits it hard (more than three times its weight)
        if (C.pcs.size() < 2) return; active = false;
        for (int pi : C.pcs) { Piece& p = g_P[pi]; float w = p.mass * 9.81f * 3; if (len2(p.Fh) > w * w) { active = true; break; } }
        if (!active) { C.converged = true; C.dirty = false; return; } }
    if (!active) return;
    SolveScratch& S = g_ss; S.jw.clear(); int N = np * 6; S.x.assign(N, 0); S.f.assign(N, 0); S.r.assign(N, 0); S.z.assign(N, 0); S.p.assign(N, 0); S.Ap.assign(N, 0); S.Minv.assign(np * 36, 0); S.kreg.assign(N, 0);
    bool dynamic = !C.grounded && C.body >= 0; vec3 acc = V(0, 0, 0), alpha = V(0, 0, 0), X = V(0, 0, 0);
    if (dynamic) { Body& B = g_B[C.body]; if (B.sleeping) { C.converged = true; C.dirty = false; return; } X = B.x; vec3 Ft = V(0, 0, 0), Tt = V(0, 0, 0); for (int pi : C.pcs) { Piece& p = g_P[pi]; Ft += p.Fh; Tt += p.Th + cross(p.pos - X, p.Fh); } acc = Ft * B.invM; alpha = B.invIw * Tt; }
    for (int k = 0; k < np; k++) { Piece& p = g_P[C.pcs[k]]; vec3 fu, ft;
        if (dynamic) { fu = p.Fh - (acc + cross(alpha, p.pos - X)) * p.mass; ft = p.Th; } else { fu = GRAV * p.mass + p.Fh; ft = p.Th; }
        S.f[6 * k] = fu.x; S.f[6 * k + 1] = fu.y; S.f[6 * k + 2] = fu.z; S.f[6 * k + 3] = ft.x; S.f[6 * k + 4] = ft.y; S.f[6 * k + 5] = ft.z;
        for (int q = 0; q < 6; q++) { S.x[6 * k + q] = p.x[q]; S.kreg[6 * k + q] = q < 3 ? (dynamic ? p.mass * 2.0 : 1.0) : 1.0; } }
    // skip when nothing changed since a converged solve
    if (!C.dirty && C.converged && (int)C.lastF.size() == N) { double dm = 0, fm = 1; for (int i = 0; i < N; i++) { dm = tmax(dm, fabs(S.f[i] - C.lastF[i])); fm = tmax(fm, fabs(S.f[i])); } if (dm < 1e-3 * fm + 0.5) { for (int pi : C.pcs) g_P[pi].lastStrength = g_P[pi].strength; return; } }
    // a big frame takes thousands of CG steps, spread over many frames: carry the search direction across frames
    // while the loads stay put, instead of restarting (a restart every frame crawls like steepest descent)
    bool resume = g_cgResume && (int)C.cgP.size() == N && (int)C.lastF.size() == N;
    if (resume) { double dm = 0, fm = 1; for (int i = 0; i < N; i++) { dm = tmax(dm, fabs(S.f[i] - C.lastF[i])); fm = tmax(fm, fabs(S.f[i])); } if (dm > 1e-3 * fm + 0.5) resume = false; }
    C.lastF = S.f;
    for (int ji : C.jts) { const Joint& j = g_J[ji]; JW w; w.j = ji; w.ia = g_P[j.a].slot; w.ib = j.b >= 0 ? g_P[j.b].slot : -1; if (j.b >= 0 && g_P[j.b].comp != ci) continue;
        vec3 p, n, t1, t2; jointWorld(j, p, n, t1, t2); d3(p - g_P[j.a].pos, w.rA); if (j.b >= 0) d3(p - g_P[j.b].pos, w.rB); else w.rB[0] = w.rB[1] = w.rB[2] = 0;
        d3(n, w.n); d3(t1, w.t1); d3(t2, w.t2); double s = 1.0; w.kn = j.kn * s; w.ks = j.ks * s; w.kb1 = j.kb1 * s; w.kb2 = j.kb2 * s; w.kt = j.kt * s; S.jw.push_back(w); }
    for (int k = 0; k < np; k++) for (int q = 0; q < 6; q++) S.Minv[k * 36 + q * 7] = S.kreg[6 * k + q];
    for (const JW& w : S.jw) { addBlock(&S.Minv[w.ia * 36], w.rA, -1, w); if (w.ib >= 0) addBlock(&S.Minv[w.ib * 36], w.rB, 1, w); }
    for (int k = 0; k < np; k++) inv6(&S.Minv[k * 36]);
    auto prec = [&](const std::vector<double>& in, std::vector<double>& out) { for (int k = 0; k < np; k++) { const double* M = &S.Minv[k * 36]; for (int i = 0; i < 6; i++) { double a = 0; for (int j = 0; j < 6; j++) a += M[i * 6 + j] * in[6 * k + j]; out[6 * k + i] = a; } } };
    auto dotv = [&](const std::vector<double>& a, const std::vector<double>& b) { double s = 0; for (int i = 0; i < N; i++) s += a[i] * b[i]; return s; };
    Kmul(S.jw, np, S.kreg.data(), S.x.data(), S.Ap.data()); for (int i = 0; i < N; i++) S.r[i] = S.f[i] - S.Ap[i];
    double fn = sqrt(dotv(S.f, S.f)) + 1e-9, rn = sqrt(dotv(S.r, S.r)); g_solveOps += (int)S.jw.size() + np;
    const double tol = 2e-4; bool conv = rn / fn < tol;
    if (!conv) {
        prec(S.r, S.z); double rz = dotv(S.r, S.z); int maxIt = 2000;
        if (resume) S.p = C.cgP; else S.p = S.z;
        C.cgP.clear();
        for (int it = 0; it < maxIt; it++) {
            if (g_solveOps > g_solveCap) { C.cgP = S.p; break; }
            Kmul(S.jw, np, S.kreg.data(), S.p.data(), S.Ap.data()); g_solveOps += (int)S.jw.size() + np; C.its++;
            // exact line search along p (r.p, which equals r.z in textbook CG): it can only lower the energy,
            // so a direction carried over from an earlier frame can never make the solve run away
            double pAp = dotv(S.p, S.Ap); if (pAp <= 0) break; double a = dotv(S.r, S.p) / pAp;
            for (int i = 0; i < N; i++) { S.x[i] += a * S.p[i]; S.r[i] -= a * S.Ap[i]; }
            rn = sqrt(dotv(S.r, S.r)); if (rn / fn < tol) { conv = true; break; }
            prec(S.r, S.z); double rz2 = dotv(S.r, S.z); double b = rz2 / rz; rz = rz2; for (int i = 0; i < N; i++) S.p[i] = S.z[i] + b * S.p[i];
            if (it == maxIt - 1) C.cgP = S.p;
        }
    }
    { bool bad = false; for (int i = 0; i < N && !bad; i++) if (!(fabs(S.x[i]) < 1e30)) bad = true;   // a degenerate solve: start this group over rather than carry the bad numbers
      if (bad) { g_nanFixes++; for (int pi : C.pcs) { memset(g_P[pi].x, 0, sizeof g_P[pi].x); g_P[pi].util = 0; } C.converged = true; C.dirty = false; C.its = 0; return; } }
    for (int k = 0; k < np; k++) for (int q = 0; q < 6; q++) g_P[C.pcs[k]].x[q] = S.x[6 * k + q];
    C.res = (float)(rn / fn);
    // not there yet: keep at it next frame. Only judge a solve that never quite converges once it is close (a few percent),
    // never a half-done one - that reads as huge forces and tears a sound building apart.
    // (the residual is measured against the whole building's load, so even 1% of it dumped on a pane of glass reads as a failure)
    if (!conv && (C.its < 1500 || rn / fn > g_acceptRes)) { C.converged = false; return; }
    C.converged = true; C.dirty = false; C.its = 0;
    for (int pi : C.pcs) { g_P[pi].lastStrength = g_P[pi].strength; g_P[pi].util = 0; }
    // ---- utilisation of every joint, and the load list for each long piece
    struct Cand { float u; int kind, id, axis; float at; }; std::vector<Cand> cand; float maxU = 0; int creakJ = -1;
    static std::vector<std::vector<SecLoad>> secL; if ((int)secL.size() < np) secL.resize(np); for (int k = 0; k < np; k++) secL[k].clear();
    auto isLong = [&](const Piece& p) { float mx = tmax(p.h.x, tmax(p.h.y, p.h.z)), mn = tmin(p.h.x, tmin(p.h.y, p.h.z)); return mx > 0.2f && mx > 2.5f * mn && p.item != IT_MACHINE; };
    for (const JW& w : S.jw) { double f[3], m[3]; jwForce(w, S.x.data(), f, m); Joint& j = g_J[w.j];
        float u = jointUtil(j, f, m, w.n, w.t1, w.t2); j.util = u; maxU = tmax(maxU, u); Piece& A = g_P[j.a]; A.util = tmax(A.util, u); if (j.b >= 0) g_P[j.b].util = tmax(g_P[j.b].util, u);
        if (u > 1) { Cand c = { u, 0, w.j, 0, 0 }; cand.push_back(c); } else if (u > 0.8f && (creakJ < 0 || u > g_J[creakJ].util)) creakJ = w.j;
        vec3 F = V((float)f[0], (float)f[1], (float)f[2]), Mm = V((float)m[0], (float)m[1], (float)m[2]); vec3 p = A.pos + V((float)w.rA[0], (float)w.rA[1], (float)w.rA[2]);
        vec3 jt1 = V((float)w.t1[0], (float)w.t1[1], (float)w.t1[2]), jt2 = V((float)w.t2[0], (float)w.t2[1], (float)w.t2[2]);
        auto patch = [&](const Piece& P) { vec3 e; for (int k = 0; k < 3; k++) { vec3 ax = mcol(P.R, k); e[k] = tmin(P.h[k], 0.5f * (j.e1 * fabsf(dot(jt1, ax)) + j.e2 * fabsf(dot(jt2, ax)))); } return e; };
        if (isLong(A)) { SecLoad l = { mtmul(A.R, p - A.pos), mtmul(A.R, F), mtmul(A.R, Mm), patch(A) }; secL[w.ia].push_back(l); }
        if (j.b >= 0 && isLong(g_P[j.b])) { Piece& B = g_P[j.b]; SecLoad l = { mtmul(B.R, p - B.pos), mtmul(B.R, -F), mtmul(B.R, -Mm), patch(B) }; secL[w.ib].push_back(l); } }
    for (int k = 0; k < np; k++) { Piece& p = g_P[C.pcs[k]]; if (!isLong(p)) continue;
        bool bed = false; for (int ji : p.joints) if (g_J[ji].b < 0 && g_J[ji].e1 * g_J[ji].e2 > 0.5f * 4 * (p.h.x * p.h.y + p.h.y * p.h.z + p.h.x * p.h.z) / 3) bed = true;
        // lying along nearly all of something else (a slab on a girder, a doubled plate): continuously supported, it can't bend on its own either
        if (!bed) { int la = 0; for (int a = 1; a < 3; a++) if (p.h[a] > p.h[la]) la = a; vec3 ax = mcol(p.R, la);
            for (int ji : p.joints) { const Joint& j = g_J[ji]; if (j.b < 0 || !j.alive) continue; vec3 jp, jn, t1, t2; jointWorld(j, jp, jn, t1, t2);
                if (fabsf(dot(jn, ax)) < 0.3f && j.e1 * fabsf(dot(t1, ax)) + j.e2 * fabsf(dot(t2, ax)) > 1.6f * p.h[la]) { bed = true; break; } } }
        if (bed) continue;   // bedded on the ground along its length: the soil carries it, it can't bend as a beam
        if (len2(p.Fh) > 1e-4f) { vec3 r = cross(p.Fh, p.Th) / len2(p.Fh); vec3 c = p.Th - cross(r, p.Fh); SecLoad l = { mtmul(p.R, r), mtmul(p.R, p.Fh), mtmul(p.R, c), V(0, 0, 0) }; secL[k].push_back(l); }
        vec3 bf = dynamic ? -(acc + cross(alpha, p.pos - X)) * p.mass : GRAV * p.mass; vec3 bfl = mtmul(p.R, bf); bool braced = p.joints.size() >= 3;
        for (int ax = 0; ax < 2; ax++) { if (ax == 1 && !(p.h.y > 0.15f && p.h.y > 6 * p.h.z)) break; float at; float u = sectionUtil(p, secL[k], bfl, ax, &at, braced); p.util = tmax(p.util, u); maxU = tmax(maxU, u);
            if (u > 1) { Cand c = { u * 0.98f, 1, C.pcs[k], ax, at }; cand.push_back(c); } } }
    C.maxUtil = maxU;
    if (creakJ >= 0 && cand.empty()) { Joint& j = g_J[creakJ]; Piece& A = g_P[j.a]; if (A.creakT <= 0) { vec3 p, n, t1, t2; jointWorld(j, p, n, t1, t2); emit(EV_CREAK, p, j.util, A.mat, 0); A.creakT = 2.5f + rnd() * 3; } }
    if (cand.empty()) return;
    std::sort(cand.begin(), cand.end(), [](const Cand& a, const Cand& b) { return a.u > b.u; });
    int nb = tmax(2, (int)cand.size() / 3);
    for (size_t k = 0; k < cand.size(); k++) { const Cand& c = cand[k]; if ((int)k >= nb && c.u < 3.0f) break;
        if (c.kind == 0) { if (g_J[c.id].alive) breakJoint(c.id, true); }
        else if (g_P[c.id].alive) snapPiece(c.id, c.axis, c.at); }
    g_topoDirty = true;
}
static void solveStructures(float dt) {
    g_solveOps = 0; int n = (int)g_C.size(); if (!n) return;
    // grounded structures first (round robin when the budget runs out), then loose debris that took a hard knock.
    // Comps never share pieces, so one comp breaking doesn't disturb the others: keep going after a break.
    static int start = 0; start = start % n; int lim = g_solveBudget * (g_urgent ? 4 : 1); g_solveCap = lim;
    for (int k = 0; k < n; k++) { int ci = (start + k) % n; if (!g_C[ci].grounded) continue; solveComp(ci, dt); if (g_solveOps > lim) { start = ci + 1; break; } }
    { static int ls = 0; int lim2 = g_solveOps + lim / 5; ls = ls % n; g_solveCap = lim2;   // loose debris gets a smaller share, round robin
      for (int k = 0; k < n && g_solveOps <= lim2; k++) { int ci = (ls + k) % n; if (!g_C[ci].grounded) solveComp(ci, dt); if (g_solveOps > lim2) { ls = ci + 1; break; } } }
    for (Piece& p : g_P) if (p.alive && p.creakT > 0) p.creakT -= dt;
    g_urgent = false;
}

// ------------------------------------------------------------------ rigid body dynamics
struct Contact { int ba, bb, pa, pb; vec3 p, n, t1, t2, ra, rb; float depth, mn, mt1, mt2, ln, lt1, lt2, bias, mu, vt; };
static std::vector<Contact> g_ct;
static void addContact(std::vector<Contact>& out, int ba, int bb, int pa, int pb, vec3 p, vec3 n, float depth, float mu) { if (!finite3(p) || !finite3(n) || !(fabsf(depth) < 1e3f) || len2(n) < 0.5f) return; Contact c; memset(&c, 0, sizeof c); c.ba = ba; c.bb = bb; c.pa = pa; c.pb = pb; c.p = p; c.n = n; c.depth = depth; c.mu = mu; out.push_back(c); }
// a box-box manifold can have up to 8 points: 4 well spread ones hold just as well and cost half the solver time
static int reduceManifold(CPt* pts, int np, vec3 n) {
    if (np <= 4) return np; CPt o[4]; int k0 = 0; for (int i = 1; i < np; i++) if (pts[i].d > pts[k0].d) k0 = i; o[0] = pts[k0];
    int k1 = -1; float b = -1; for (int i = 0; i < np; i++) { float d = len2(pts[i].p - o[0].p); if (d > b) { b = d; k1 = i; } } o[1] = pts[k1];
    vec3 e = o[1].p - o[0].p; int k2 = -1, k3 = -1; float bp = 0, bm = 0;
    for (int i = 0; i < np; i++) { float a = dot(cross(e, pts[i].p - o[0].p), n); if (a > bp) { bp = a; k2 = i; } if (a < bm) { bm = a; k3 = i; } }
    int no = 2; if (k2 >= 0) o[no++] = pts[k2]; if (k3 >= 0) o[no++] = pts[k3]; for (int i = 0; i < no; i++) pts[i] = o[i]; return no;
}
static void rebuildDynGrid() {
    g_dgrid.clear();
    for (size_t bi = 0; bi < g_B.size(); bi++) { Body& b = g_B[bi]; if (!b.alive || b.sphere) continue; for (int pi : b.pcs) { const Piece& p = g_P[pi]; vec3 hh = aabbHalf(p) + V(0.02f, 0.02f, 0.02f); g_dgrid.insert(pi, p.pos - hh, p.pos + hh); } }
}
// contact search runs on every worker: each takes runs of bodies, with its own visit stamps, and the runs are joined in order
struct CtWork { std::vector<Contact> ct; std::vector<int> wake; };
static void genContacts(float dt) {
    (void)dt; g_ct.clear(); const int NB = (int)g_B.size(), RUN = 32, nRuns = (NB + RUN - 1) / RUN;
    static std::vector<CtWork> runs; if ((int)runs.size() < nRuns) runs.resize(nRuns);
    static std::vector<std::vector<u32>> stamps; static std::vector<u32> stampN; int nt = g_pool.threads(); if ((int)stamps.size() < nt) { stamps.resize(nt); stampN.resize(nt, 1); }
    for (int t = 0; t < nt; t++) if (stamps[t].size() < g_P.size()) stamps[t].resize(g_P.size() + 1024, 0);
    std::atomic<int> nextRun(0);
    g_pool.run([&](int tid) { std::vector<u32>& stv = stamps[tid]; u32& sn = stampN[tid];
      for (;;) { int ri = nextRun.fetch_add(1); if (ri >= nRuns) break; CtWork& W = runs[ri]; W.ct.clear(); W.wake.clear(); std::vector<Contact>& out = W.ct; std::vector<int>& wake = W.wake;
    for (int bi = ri * RUN; bi < tmin(NB, ri * RUN + RUN); bi++) {
        Body& b = g_B[bi]; if (!b.alive || b.sleeping) continue;
        if (b.sphere) {
            float r = b.radius; if (b.x.y < r) addContact(out, (int)bi, -1, -1, -1, V(b.x.x, b.x.y - r, b.x.z), V(0, -1, 0), r - b.x.y, 0.6f);
            vec3 mn = b.x - V(r, r, r) - V(0.05f, 0.05f, 0.05f), mx = b.x + V(r, r, r) + V(0.05f, 0.05f, 0.05f); u32 st = ++sn;
            auto test = [&](int qi) { if (stv[qi] == st) return; stv[qi] = st; const Piece& q = g_P[qi]; if (!q.alive) return; vec3 ch = collHalf(q); vec3 l = mtmul(q.R, b.x - q.pos); vec3 cl = V(clampf(l.x, -ch.x, ch.x), clampf(l.y, -ch.y, ch.y), clampf(l.z, -ch.z, ch.z));
                vec3 d = l - cl; float dist = len(d); vec3 nl; float depth; if (dist > 1e-5f) { if (dist > r) return; nl = d / dist; depth = r - dist; } else { int k = 0; float m = 1e9f; for (int a = 0; a < 3; a++) { float g = ch[a] - fabsf(l[a]); if (g < m) { m = g; k = a; } } nl = V(0, 0, 0); nl[k] = l[k] > 0 ? 1.0f : -1.0f; depth = r + m; }
                vec3 nw = q.R * nl; vec3 cp = q.pos + q.R * cl; int ob = q.body; if (ob >= 0 && g_B[ob].sleeping) { wake.push_back(ob); ob = -1; }
                addContact(out, (int)bi, ob, -1, qi, cp, -nw, depth, 0.5f); };
            g_sgrid.query(mn, mx, test); g_dgrid.query(mn, mx, test); continue;
        }
        for (int pi : b.pcs) {
            const Piece& P = g_P[pi]; OBB A = obbOf(P); vec3 ch = collHalf(P);
            // the ground
            for (int c = 0; c < 8; c++) { vec3 lc = V(c & 1 ? ch.x : -ch.x, c & 2 ? ch.y : -ch.y, c & 4 ? ch.z : -ch.z); vec3 w = P.pos + P.R * lc; if (w.y < 0.003f) addContact(out, (int)bi, -1, pi, -1, V(w.x, w.y * 0.5f, w.z), V(0, -1, 0), -w.y, MATS[P.mat].mu * 1.1f); }
            vec3 hh = aabbHalf(P) + V(0.02f, 0.02f, 0.02f); u32 st = ++sn;
            auto test = [&](int qi) { if (stv[qi] == st) return; stv[qi] = st; const Piece& Q = g_P[qi]; if (!Q.alive || Q.body == (int)bi) return;
                int ob = Q.body; bool otherAwake = ob >= 0 && !g_B[ob].sleeping; if (otherAwake && ob < (int)bi) return;   // each awake pair once
                vec3 qh = aabbHalf(Q) + V(0.02f, 0.02f, 0.02f), dd = Q.pos - P.pos; if (fabsf(dd.x) > hh.x + qh.x || fabsf(dd.y) > hh.y + qh.y || fabsf(dd.z) > hh.z + qh.z) return;   // boxes apart: skip the full test
                OBB B2 = obbOf(Q); vec3 n; CPt pts[8]; float dep; int np = boxBox(A, B2, n, pts, dep); if (!np) return; if (g_reduceMan) np = reduceManifold(pts, np, n);
                if (ob >= 0 && g_B[ob].sleeping) { float sp = len(b.v) + len(b.w) * 0.5f; if (sp > 0.3f || dep > 0.03f) wake.push_back(ob); ob = -1; }
                float mu = sqrtf(MATS[P.mat].mu * MATS[Q.mat].mu); for (int k = 0; k < np; k++) addContact(out, (int)bi, ob, pi, qi, pts[k].p, n, pts[k].d, mu); };
            g_sgrid.query(P.pos - hh, P.pos + hh, test); g_dgrid.query(P.pos - hh, P.pos + hh, test);
        }
    } } });
    size_t tot = 0; for (int r = 0; r < nRuns; r++) tot += runs[r].ct.size(); g_ct.reserve(tot);
    for (int r = 0; r < nRuns; r++) g_ct.insert(g_ct.end(), runs[r].ct.begin(), runs[r].ct.end());
    for (int r = 0; r < nRuns; r++) for (int w : runs[r].wake) wakeBody(w);
}
static void physicsStep(float dt) {
    // forces
    for (Body& b : g_B) { if (!b.alive || b.sleeping) continue; b.v += GRAV * dt; b.v *= 1.0f / (1 + 0.02f * dt); b.w *= 1.0f / (1 + (b.sphere ? 0.3f : 0.08f) * dt); }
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
    double tq0 = qnow(); rebuildDynGrid(); genContacts(dt); double tq1 = qnow(); g_tm[1] += tq1 - tq0;
    if (g_drive.on) for (Contact& c : g_ct) if (c.ba == g_drive.body && c.bb < 0 && fabsf(c.n.y) > 0.7f) c.mu = 0.03f;   // tracks roll: the drive does the gripping
    // sequential impulses. A big pile is solved by all workers at once: the contacts are split into colours where no two
    // touch the same moving body, so each colour can be done in parallel; whatever won't colour goes in a last serial batch.
    const int NC = (int)g_ct.size(), NB = (int)g_B.size();
    const bool rope = g_rope.on && g_rope.body >= 0 && g_rope.body < NB && g_B[g_rope.body].alive; g_rope.lam = 0;
    auto ropeStep = [&]() { Body& b = g_B[g_rope.body]; vec3 d = b.x - g_rope.tip; float L = len(d);
        if (L > g_rope.len) { vec3 n = d / L; float vn = dot(b.v - g_rope.tipV, n); float bias = 0.2f / dt * (L - g_rope.len); float dl = -(vn + bias) * b.m; float l0 = g_rope.lam; g_rope.lam = tmin(l0 + dl, 0.0f); dl = g_rope.lam - l0; b.v += n * (dl * b.invM); b.sleeping = false; } };
    auto prep = [&](Contact& c) {
        Body* A = &g_B[c.ba]; Body* B = c.bb >= 0 ? &g_B[c.bb] : 0; c.ra = c.p - A->x; c.rb = B ? c.p - B->x : V(0, 0, 0); basis(c.n, c.t1, c.t2);
        auto km = [&](vec3 d) { float k = A->invM + (B ? B->invM : 0); k += dot(d, cross(A->invIw * cross(c.ra, d), c.ra)); if (B) k += dot(d, cross(B->invIw * cross(c.rb, d), c.rb)); return k > 1e-12f ? 1 / k : 0; };
        c.mn = km(c.n); c.mt1 = km(c.t1); c.mt2 = km(c.t2);
        vec3 vr = (B ? B->v + cross(B->w, c.rb) : V(0, 0, 0)) - (A->v + cross(A->w, c.ra)); float vn = dot(vr, c.n);
        c.bias = tmin(2.5f, 0.25f / dt * tmax(c.depth - 0.004f, 0.0f)); c.vt = vn < -1.5f ? -0.08f * vn : 0; c.ln = c.lt1 = c.lt2 = 0; };
    auto relax = [&](Contact& c) {
        Body* A = &g_B[c.ba]; Body* B = c.bb >= 0 ? &g_B[c.bb] : 0;
        vec3 vr = (B ? B->v + cross(B->w, c.rb) : V(0, 0, 0)) - (A->v + cross(A->w, c.ra));
        float vn = dot(vr, c.n); float dl = (tmax(c.bias, c.vt) - vn) * c.mn; float l0 = c.ln; c.ln = tmax(l0 + dl, 0.0f); dl = c.ln - l0;   // B separates from A along +n
        vec3 P = c.n * dl;
        // friction
        float vt1 = dot(vr, c.t1), vt2 = dot(vr, c.t2); float lim = c.mu * c.ln;
        float o1 = c.lt1, o2 = c.lt2; c.lt1 = clampf(o1 - vt1 * c.mt1, -lim, lim); c.lt2 = clampf(o2 - vt2 * c.mt2, -lim, lim);
        P += c.t1 * (c.lt1 - o1) + c.t2 * (c.lt2 - o2);
        A->v -= P * A->invM; A->w -= A->invIw * cross(c.ra, P); if (B) { B->v += P * B->invM; B->w += B->invIw * cross(c.rb, P); } };
    const int ITS = 12, nt = g_pool.threads();
    if (NC < 1500 || nt < 2 || !g_colorSolve) {
        for (Contact& c : g_ct) prep(c);
        for (int it = 0; it < ITS; it++) { for (Contact& c : g_ct) relax(c); if (rope) ropeStep(); }
    } else {
        const int NCOL = 48; static std::vector<unsigned long long> used; used.assign(NB, 0ull); static std::vector<int> col, cstart, ord; col.resize(NC);
        int ncnt[NCOL + 1] = {};
        for (int k = 0; k < NC; k++) { const Contact& c = g_ct[k]; unsigned long long m = used[c.ba] | (c.bb >= 0 ? used[c.bb] : 0ull); int cc = NCOL;
            for (int q = 0; q < NCOL; q++) if (!(m >> q & 1)) { cc = q; break; }
            if (cc < NCOL) { used[c.ba] |= 1ull << cc; if (c.bb >= 0) used[c.bb] |= 1ull << cc; } col[k] = cc; ncnt[cc]++; }
        cstart.assign(NCOL + 2, 0); for (int q = 0; q <= NCOL; q++) cstart[q + 1] = cstart[q] + ncnt[q]; ord.resize(NC);
        { int fill[NCOL + 1]; for (int q = 0; q <= NCOL; q++) fill[q] = cstart[q]; for (int k = 0; k < NC; k++) ord[fill[col[k]]++] = k; }
        static SpinBarrier bar; bar.n = nt; bar.count = 0;
        g_pool.run([&](int tid) {
            auto span = [&](int a, int b, int& s, int& e) { int n = b - a; s = a + (int)((long long)n * tid / nt); e = a + (int)((long long)n * (tid + 1) / nt); };
            { int s, e; span(0, NC, s, e); for (int k = s; k < e; k++) prep(g_ct[k]); } bar.wait();
            for (int it = 0; it < ITS; it++) {
                for (int q = 0; q < NCOL; q++) { if (cstart[q + 1] == cstart[q]) continue; int s, e; span(cstart[q], cstart[q + 1], s, e); for (int k = s; k < e; k++) relax(g_ct[ord[k]]); bar.wait(); }
                if (tid == 0) { for (int k = cstart[NCOL]; k < cstart[NCOL + 1]; k++) relax(g_ct[ord[k]]); if (rope) ropeStep(); }
                bar.wait(); } });
    }    // loads on pieces from the contact impulses (impulse on B is +P)
    for (Contact& c : g_ct) {
        vec3 P = c.n * c.ln + c.t1 * c.lt1 + c.t2 * c.lt2; vec3 F = P / dt;
        if (c.pb >= 0) { Piece& q = g_P[c.pb]; q.Fst += F; q.Tst += cross(c.p - q.pos, F); }
        if (c.pa >= 0) { Piece& q = g_P[c.pa]; q.Fst -= F; q.Tst -= cross(c.p - q.pos, F); }
    }
    double tq2 = qnow(); g_tm[2] += tq2 - tq1;
    // impact sounds: the hardest contact per body this step
    { static std::vector<float> hit; hit.assign(g_B.size(), 0); static std::vector<int> hc; hc.assign(g_B.size(), -1);
      for (size_t k = 0; k < g_ct.size(); k++) { const Contact& c = g_ct[k]; if (c.ln > hit[c.ba]) { hit[c.ba] = c.ln; hc[c.ba] = (int)k; } }
      for (size_t bi = 0; bi < g_B.size(); bi++) { Body& b = g_B[bi]; if (!b.alive || hc[bi] < 0) continue; b.hitT -= dt; const Contact& c = g_ct[hc[bi]]; float sp = hit[bi] * b.invM; if (sp > 1.2f && b.hitT <= 0) { int m = c.pa >= 0 ? g_P[c.pa].mat : MT_MACHINE; int m2 = c.pb >= 0 ? g_P[c.pb].mat : -1; emit(EV_IMPACT, c.p, hit[bi], m, m2); b.hitT = 0.12f; } } }
    // integrate
    if (g_drive.on && g_drive.body >= 0) { g_drive.grounded = false; for (const Contact& c : g_ct) if (c.ba == g_drive.body && c.n.y < -0.5f) { g_drive.grounded = true; break; } }
    { static std::vector<char> touch; touch.assign(g_B.size(), 0); for (const Contact& c : g_ct) if (c.bb < 0 && c.ln > 0) touch[c.ba] = 1;   // scraping along the ground eats spin
      for (size_t bi = 0; bi < g_B.size(); bi++) if (touch[bi] && !g_B[bi].machine) { g_B[bi].w *= 1.0f / (1 + 4.0f * dt); g_B[bi].v.x *= 1.0f / (1 + 0.6f * dt); g_B[bi].v.z *= 1.0f / (1 + 0.6f * dt); } }
    for (size_t bi = 0; bi < g_B.size(); bi++) {
        Body& b = g_B[bi]; if (!b.alive || b.sleeping) continue;
        // a bad number (a degenerate contact, a zero-length normal) must not spread: drop the motion, and drop the body if its pose is gone
        if (!finite3(b.v) || !finite3(b.w)) { b.v = b.w = V(0, 0, 0); g_nanFixes++; }
        if (!finite3(b.x) || !(b.q.w == b.q.w && b.q.x == b.q.x && b.q.y == b.q.y && b.q.z == b.q.z)) { g_nanFixes++; if (b.sphere) { b.x = V(0, 3, 0); b.q = Q(1, 0, 0, 0); b.v = b.w = V(0, 0, 0); continue; } for (int pi : std::vector<int>(b.pcs)) killPiece(pi); continue; }
        float sp = len(b.v); if (sp > 60) b.v = b.v * (60 / sp); float wl = len(b.w); if (wl > 30) b.w = b.w * (30 / wl);
        b.x += b.v * dt; b.q = qintegrate(b.q, b.w, dt); updateBodyPieces(b);
        if (b.x.y < -50 || fabsf(b.x.x) > 250 || fabsf(b.x.z) > 250) { if (b.sphere) { b.x = V(0, 3, 0); b.v = V(0, 0, 0); continue; } for (int pi : std::vector<int>(b.pcs)) killPiece(pi); continue; }
        bool machine = b.machine || (g_rope.on && g_rope.body == (int)bi) || (g_drive.on && g_drive.body == (int)bi) || (g_grip.on && g_grip.body == (int)bi);
        if (!machine && len2(b.v) < 0.012f && len2(b.w) < 0.03f) b.sleepT += dt; else b.sleepT = 0;
        if (b.sleepT > 0.6f) {   // fall asleep, remembering what this body leans on so the structure under it still feels the weight
            b.sleeping = true; b.v = b.w = V(0, 0, 0); b.rest.clear();
            auto lo = std::lower_bound(g_ct.begin(), g_ct.end(), (int)bi, [](const Contact& c, int v) { return c.ba < v; });   // contacts come out sorted by body
            for (auto ci = lo; ci != g_ct.end() && ci->ba == (int)bi; ++ci) { const Contact& c = *ci; if (c.pb >= 0 && c.bb < 0 && g_P[c.pb].body < 0) { RestLoad r; r.piece = c.pb; r.serial = g_P[c.pb].serial; r.p = c.p; r.f = (c.n * c.ln + c.t1 * c.lt1 + c.t2 * c.lt2) / dt; b.rest.push_back(r); } }
        }
    }
    // sleeping bodies keep pressing on what holds them; wake if that is gone
    for (size_t bi = 0; bi < g_B.size(); bi++) { Body& b = g_B[bi]; if (!b.alive || !b.sleeping) continue; bool lost = false;
        for (const RestLoad& r : b.rest) { if (r.piece >= (int)g_P.size()) { lost = true; break; } Piece& q = g_P[r.piece]; if (!q.alive || q.serial != r.serial || q.body >= 0) { lost = true; break; } q.Fst += r.f; q.Tst += cross(r.p - q.pos, r.f); }
        if (lost) wakeBody((int)bi); }
    // filter the loads: a low-pass softens impacts (contact lasts ~20 ms, not one step), a hold keeps peaks for the frame solver
    float kl = tmin(1.0f, dt / 0.02f), kh = tmin(1.0f, dt / 0.08f);
    for (Piece& p : g_P) { if (!p.alive) continue; if (len2(p.Fst) + len2(p.Tst) + len2(p.Fl) + len2(p.Fh) + len2(p.Th) < 1e-6f) continue;
        p.Fl += (p.Fst - p.Fl) * kl; p.Tl += (p.Tst - p.Tl) * kl; p.Fst = p.Tst = V(0, 0, 0);
        if (len2(p.Fl) > len2(p.Fh)) { p.Fh = p.Fl; p.Th = p.Tl; } else { p.Fh += (p.Fl - p.Fh) * kh; p.Th += (p.Tl - p.Th) * kh; }
        if (len2(p.Fh) < 1e-4f && len2(p.Th) < 1e-4f) { p.Fh = p.Th = V(0, 0, 0); }
        // impact damage: past the material's impact force a piece starts to break up
        // (damage is local: a big slab or footing only loses about a block's worth per hit, not its whole self)
        float F = len(p.Fl), thr = MATS[p.mat].impact; if (F > thr && p.item != IT_MACHINE) { p.hp -= tmin(p.hpMax, 25.0f) * 0.3f * (F / thr - 1) * kl; }
    }
    g_tm[3] += qnow() - tq2;
    g_simTime += dt;
}
static void dealDamage() {   // pieces knocked to pieces by impacts
    std::vector<int> brk; for (size_t i = 0; i < g_P.size(); i++) { Piece& p = g_P[i]; if (p.alive && p.hp <= 0 && !p.burning && p.item != IT_MACHINE) brk.push_back((int)i); }
    for (int pi : brk) { Piece& p = g_P[pi]; if (!p.alive) continue; vec3 v = bodyVelAt(p.body, p.pos); emit(EV_SHATTER, p.pos, p.mass, p.mat, 0); p.hp = p.hpMax * 0.5f; shatterPiece(pi, v, 1.5f); }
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
        if (p.hp < p.hpMax * 0.06f) { emit(EV_BURNOUT, p.pos, p.mass, p.mat, 0); vec3 hh = aabbHalf(p); wakeNear(p.pos - hh - V(.1f, .1f, .1f), p.pos + hh + V(.1f, .4f, .1f)); killPiece(pi); continue; }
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
    float W3 = cbrtf(tmax(kg, 0.01f)); float R = 9 * W3; std::vector<int> wreck; std::vector<vec3> wkick;
    for (size_t i = 0; i < g_P.size(); i++) {
        Piece& p = g_P[i]; if (!p.alive) continue; vec3 l = mtmul(p.R, c - p.pos); vec3 cl = V(clampf(l.x, -p.h.x, p.h.x), clampf(l.y, -p.h.y, p.h.y), clampf(l.z, -p.h.z, p.h.z));
        vec3 cw = p.pos + p.R * cl; vec3 d = cw - c; float r = len(d); if (r > R) continue; vec3 dir = r > 1e-3f ? d / r : norm(p.pos - c + V(0, 0.01f, 0));
        float Z = r / W3, P = overpressure(Z);
        float A = 0; for (int k = 0; k < 3; k++) { int a = (k + 1) % 3, b = (k + 2) % 3; A += 4 * p.h[a] * p.h[b] * fabsf(dot(mcol(p.R, k), dir)); }
        A = tmin(A, 2 * PI * tmax(r, 0.05f) * tmax(r, 0.05f));   // pressure falls off across a big face: only the part near the charge sees the peak
        // a short pulse does less than a steady push of the same pressure: scale by how long the positive phase lasts
        float td = 0.0025f * W3 * (1 + 0.25f * Z), dlf = clampf(td / 0.06f, 0.05f, 1.0f);
        vec3 F = dir * (P * A * 0.5f * dlf); float I = P * A * 0.5f * 0.0025f * W3; vec3 kick = dir * tmin(22.0f, I / tmax(p.mass, 0.2f)) + V(0, 1.5f, 0);
        p.Fh += F; p.Th += cross(cw - p.pos, F); if (p.body < 0) { p.kick = kick; p.kickT = 0.3f; }
        if (p.body >= 0) { Body& b = g_B[p.body]; b.v += kick * (p.mass * b.invM); b.w += b.invIw * cross(cw - b.x, kick * p.mass) * 0.5f; wakeBody(p.body); }
        if (MATS[p.mat].flammable && Z < 1.4f) p.temp += 450;
        float brisance = brisanceOf(p.mat);
        if (Z < brisance && p.item != IT_MACHINE) { wreck.push_back((int)i); wkick.push_back(bodyVelAt(p.body, p.pos) + kick); } else if (P * A > MATS[p.mat].impact * 4) p.hp -= tmin(p.hpMax, 25.0f) * 0.3f;
    }
    for (size_t k = 0; k < wreck.size(); k++) { int pi = wreck[k]; if (!g_P[pi].alive) continue;
        // a long piece only loses the part near the charge: cut that chunk out (along each long side), then break it up
        float rb = 0; { const Piece& p = g_P[pi]; float br = brisanceOf(p.mat); rb = tmax(0.12f, br * W3 * 0.8f); }
        int cur = carveChunk(pi, c, rb, 0.3f);
        if (cur < 0 || !g_P[cur].alive) continue; Piece& p = g_P[cur]; emit(EV_SHATTER, p.pos, p.mass, p.mat, 0); shatterPiece(cur, wkick[k], len(wkick[k]) * 0.3f + 1.5f); }
    for (size_t bi = 0; bi < g_B.size(); bi++) { Body& b = g_B[bi]; if (!b.alive || !b.sphere) continue; vec3 d = b.x - c; float r = len(d); if (r < R) { b.v += norm(d) * (overpressure(r / W3) * 0.4f * 0.0025f * W3 * b.invM); wakeBody((int)bi); } }
    wakeNear(c - V(R, R, R), c + V(R, R, R)); g_urgent = true;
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
    for (Piece& p : g_P) if (p.alive && p.kickT > 0) p.kickT -= dt;
    topoIfDirty();
    for (int s = 0; s < steps; s++) { physicsStep(stepDt); topoIfDirty(); }
    { double t = qnow(); dealDamage(); g_tm[4] += qnow() - t; } topoIfDirty();
    static float fireT = 0; fireT += dt; if (fireT > 0.1f) { double t = qnow(); fireStep(fireT); g_tm[5] += qnow() - t; fireT = 0; topoIfDirty(); }
    { double t = qnow(); solveStructures(dt); g_tm[6] += qnow() - t; } topoIfDirty();
    // prune lost tiny debris when there is too much
    int alive = (int)g_P.size() - (int)g_freeP.size(); if (alive > 9500) { for (size_t i = 0; i < g_P.size() && alive > 9000; i++) { Piece& p = g_P[i]; if (p.alive && p.body >= 0 && pieceVol(p) < 0.002f && g_B[p.body].sleeping) { killPiece((int)i); alive--; } } }
}
static void clearWorld() { g_P.clear(); g_J.clear(); g_B.clear(); g_C.clear(); g_freeP.clear(); g_freeJ.clear(); g_freeB.clear(); g_ct.clear(); g_ev.clear(); g_topoDirty = true; g_staticDirty = true; g_rope.on = false; g_drive.on = false; g_grip.on = false; rebuildStaticGrid(); g_dgrid.clear(); }
