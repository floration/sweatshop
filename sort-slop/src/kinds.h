// kinds.h - what is in the drums: real sizes in millimeters, real densities, what sticks to a magnet.
#pragma once
#include "phys.h"

enum { ME_RICE, ME_LENTIL, ME_BRICK, ME_PLATE, ME_STUD, ME_BEAN, ME_PEA, ME_PEB0, ME_PEB1, ME_PEB2, ME_GEM0, ME_GEM1, ME_GEM2, ME_COIN0, ME_COIN5 = ME_COIN0 + 5, ME_CAP, ME_BALL, ME_BEAD, ME_NUT, ME_WASHER, ME_SCREW, ME_MARBLE, ME_ITEMS };
enum { SN_GRAIN, SN_BEAN, SN_PLASTIC, SN_STONE, SN_COIN, SN_TIN, SN_STEEL, SN_BEAD, SN_GLASS, SN_N };
struct Kind { const char* name; int drum; Stuff s; int mesh; u32 col; int var; float scale; };
struct Drum { const char* name; int k0, kn, portion; float tile, deep; u32 paint; };   // portion: pieces in one medium scoop; tile, deep: the patch of pile that is settled once and repeated
static const int SCOOPS = 400, DRUMS = 10;

static std::vector<Kind> KINDS; static std::vector<Stuff> STUFF; static std::vector<Drum> DRUM;
static vec3 H_PEB[14], H_NUT[12], H_SCREW[16], H_GEM[14];

static void makeKinds() {
    if (!KINDS.empty()) return;
    auto seg = [](float a, float r) { Shape s; s.t = SH_SEG; s.a = a; s.r = r; return finish(s); }; auto disc = [](float R, float H, float r) { Shape s; s.t = SH_DISC; s.a = R - r; s.b = tmax(.01f, H / 2 - r); s.r = r; return finish(s); }; auto ball = [](float R) { Shape s; s.r = R; return finish(s); };
    auto box = [](float x, float y, float z, float r) { Shape s; s.t = SH_BOX; s.a = x / 2 - r; s.b = y / 2 - r; s.c = z / 2 - r; s.r = r; return finish(s); }; auto hull = [](const vec3* h, int n, float r) { Shape s; s.t = SH_HULL; s.h = h; s.nh = n; s.r = r; return finish(s); };
    for (int i = 0; i < 14; i++) { vec3 d = i < 6 ? V(i == 0 ? 1.f : i == 1 ? -1.f : 0, i == 2 ? 1.f : i == 3 ? -1.f : 0, i == 4 ? 1.f : i == 5 ? -1.f : 0) : V(i & 1 ? .577f : -.577f, i & 2 ? .577f : -.577f, (i - 6) & 4 ? .577f : -.577f); H_PEB[i] = V(d.x * 5.1f, d.y * 3.2f, d.z * 4.2f); H_GEM[i] = V(0, 0, 0); }
    for (int i = 0; i < 12; i++) { float a = (i % 6) * PI / 3; H_NUT[i] = V(5.45f * cosf(a), i < 6 ? 2.2f : -2.2f, 5.45f * sinf(a)); }
    for (int i = 0; i < 6; i++) { float a = i * PI / 3; H_SCREW[i] = V(4.0f * cosf(a), 9.6f, 4.0f * sinf(a)); H_SCREW[6 + i] = V(4.45f * cosf(a), 7.0f, 4.45f * sinf(a)); } for (int i = 0; i < 4; i++) { float a = i * PI / 2; H_SCREW[12 + i] = V(2.1f * cosf(a), -11.2f, 2.1f * sinf(a)); }
    for (int i = 0; i < 7; i++) { float a = i * 2 * PI / 7; H_GEM[i] = V(2.25f * cosf(a), .55f, 2.25f * sinf(a)); H_GEM[7 + i] = V(1.35f * cosf(a), 1.15f, 1.35f * sinf(a)); } H_GEM[13] = V(0, -1.55f, 0);
    auto add = [](const char* n, int d, Shape s, float dens, float mu, float e, int snd, bool mag, int mesh, u32 col, int var = 0, float sc = 1) { Kind k; k.name = n; k.drum = d; k.s.sh = s; k.s.dens = dens; k.s.mu = mu; k.s.e = e; k.s.snd = snd; k.s.mag = mag; k.mesh = mesh; k.col = HEX(col); k.var = var; k.scale = sc; KINDS.push_back(k); STUFF.push_back(k.s); };
    add("RICE", 0, seg(2.25f, 1.02f), 1.4f, .45f, .1f, SN_GRAIN, false, ME_RICE, 0xe8dcc0); add("RED LENTILS", 0, disc(2.45f, 2.3f, 1.08f), 1.35f, .45f, .1f, SN_GRAIN, false, ME_LENTIL, 0xd8632a);
    { Shape s = box(31.8f, 11.3f, 15.8f, .5f), p = box(47.8f, 4.9f, 31.8f, .5f), t = disc(3.95f, 4.9f, .5f); const float d = .55f; add("RED 2X4", 1, s, d, .35f, .2f, SN_PLASTIC, false, ME_BRICK, 0xb81a14); add("BLUE 2X4", 1, s, d, .35f, .2f, SN_PLASTIC, false, ME_BRICK, 0x0f4da0); add("YELLOW 2X4", 1, s, d, .35f, .2f, SN_PLASTIC, false, ME_BRICK, 0xf0b60a);
      add("GREEN 4X6", 1, p, .7f, .35f, .2f, SN_PLASTIC, false, ME_PLATE, 0x1c7a34); add("WHITE 4X6", 1, p, .7f, .35f, .2f, SN_PLASTIC, false, ME_PLATE, 0xe4e2da); add("GRAY 4X6", 1, p, .7f, .35f, .2f, SN_PLASTIC, false, ME_PLATE, 0x5c6266); add("ORANGE STUD", 1, t, .9f, .35f, .25f, SN_PLASTIC, false, ME_STUD, 0xe8660c); add("LIME STUD", 1, t, .9f, .35f, .25f, SN_PLASTIC, false, ME_STUD, 0x8fc01c); add("AZURE STUD", 1, t, .9f, .35f, .25f, SN_PLASTIC, false, ME_STUD, 0x3fa4d8); }
    add("BLACK BEANS", 2, seg(2.3f, 2.85f), 1.25f, .4f, .2f, SN_BEAN, false, ME_BEAN, 0x17141a); add("GREEN PEAS", 2, ball(3.85f), 1.25f, .45f, .3f, SN_BEAN, false, ME_PEA, 0x7d9a3a);
    add("PEBBLES", 3, hull(H_PEB, 14, 1.7f), 2.6f, .55f, .2f, SN_STONE, false, ME_PEB0, 0x8c8478); add("GEMSTONES", 3, hull(H_GEM, 14, .18f), 3.6f, .35f, .25f, SN_GLASS, false, ME_GEM0, 0xffffff);
    add("PENNIES", 4, disc(9.525f, 1.52f, .4f), 7.2f, .3f, .3f, SN_COIN, false, ME_COIN0, 0xb4643c, 0); add("NICKELS", 4, disc(10.605f, 1.95f, .4f), 8.9f, .3f, .3f, SN_COIN, false, ME_COIN0 + 1, 0xb0aca2, 1); add("DIMES", 4, disc(8.955f, 1.35f, .4f), 8.9f, .3f, .3f, SN_COIN, false, ME_COIN0 + 2, 0xc2c3c2, 2); add("QUARTERS", 4, disc(12.13f, 1.75f, .4f), 8.9f, .3f, .3f, SN_COIN, false, ME_COIN0 + 3, 0xbebfbd, 3); add("HALF DOLLARS", 4, disc(15.305f, 2.15f, .4f), 8.9f, .3f, .3f, SN_COIN, false, ME_COIN0 + 4, 0xc6c6c2, 4); add("DOLLARS", 4, disc(13.245f, 2.0f, .4f), 8.3f, .3f, .3f, SN_COIN, false, ME_COIN0 + 5, 0xb8934a, 5);
    { static const char* N[7] = { "HARBOR LAGER", "BLACK MULE", "HOP RIVER", "GOLD STEIN", "COLA", "CHERRY FIZZ", "LIME POP" }; for (int i = 0; i < 7; i++) add(N[i], 5, disc(15.2f, 6.0f, .7f), 1.0f, .35f, .3f, SN_TIN, true, ME_CAP, 0xffffff, i); }
    add("10 MM", 6, ball(5), 7.8f, .2f, .5f, SN_STEEL, true, ME_BALL, 0xffffff, 0, 5); add("5 MM", 6, ball(2.5f), 7.8f, .2f, .5f, SN_STEEL, true, ME_BALL, 0xffffff, 0, 2.5f); add("2.5 MM", 6, ball(1.25f), 7.8f, .2f, .45f, SN_STEEL, true, ME_BALL, 0xffffff, 0, 1.25f);
    { static const char* N[5] = { "RED BEADS", "TEAL BEADS", "YELLOW BEADS", "PURPLE BEADS", "WHITE BEADS" }; static const u32 C[5] = { 0xc81e2c, 0x0c9c9c, 0xf2b81c, 0x6a2c9a, 0xeeeae2 }; for (int i = 0; i < 5; i++) add(N[i], 7, disc(4.4f, 6.0f, 1.9f), 1.05f, .35f, .35f, SN_BEAD, false, ME_BEAD, C[i]); }
    add("BRASS NUTS", 8, hull(H_NUT, 12, .3f), 7.0f, .35f, .25f, SN_STEEL, false, ME_NUT, 0xffffff); add("STAINLESS WASHERS", 8, disc(9, 1.6f, .35f), 7.0f, .3f, .25f, SN_COIN, false, ME_WASHER, 0xffffff); add("STEEL SCREWS", 8, hull(H_SCREW, 16, .35f), 5.0f, .35f, .2f, SN_STEEL, true, ME_SCREW, 0xffffff);
    { static const char* N[4] = { "CAT'S EYES", "SWIRLS", "CLEARIES", "OXBLOODS" }; for (int i = 0; i < 4; i++) add(N[i], 9, ball(8), 2.5f, .25f, .55f, SN_GLASS, false, ME_MARBLE, 0xffffff, i, 8); }
    static const Drum D[DRUMS] = { { "RICE + LENTILS", 0, 2, 900, 104, 15, 0x27476b }, { "BRICKS + PLATES", 2, 9, 27, 590, 75, 0x9c2a20 }, { "BEANS + PEAS", 11, 2, 260, 190, 24, 0x2d5a3c }, { "PEBBLES + GEMS", 13, 2, 220, 210, 26, 0x3b3f42 }, { "COINS", 15, 6, 90, 300, 20, 0x1d1f22 }, { "BOTTLE CAPS", 21, 7, 35, 590, 46, 0xb07a14 }, { "BALL BEARINGS", 28, 3, 390, 130, 30, 0x27476b }, { "BEADS", 31, 5, 260, 190, 24, 0x6b6e70 }, { "HARDWARE", 36, 3, 150, 240, 28, 0x9c2a20 }, { "MARBLES", 39, 4, 52, 450, 44, 0x2d5a3c } }; DRUM.assign(D, D + DRUMS);
}
