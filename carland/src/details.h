// details.h - the small stuff that makes the world look lived in: 35 kinds of detail. This file holds the models;
// buildChunk (world.h) decides where they go. Included by world.h, after the mesh builder and the props list.
#pragma once

enum Detail { DT_CROSS, DT_MANHOLE, DT_PATCH, DT_HYDRANT, DT_BIN, DT_MAIL, DT_METER, DT_BENCH, DT_BUS, DT_PHONE, DT_STOP, DT_CARS, DT_FENCE, DT_DRIVE, DT_POOL, DT_TANK, DT_ESCAPE, DT_AWNING,
              DT_BOARD, DT_WIRES, DT_RAIL, DT_MILL, DT_FLOWERS, DT_LOGS, DT_BOAT, DT_DRAIN, DT_ARROW, DT_SPEED, DT_NAMES, DT_WORKS, DT_PLANTER, DT_NEWS, DT_BAGS, DT_GUARD, DT_BEND, DT_COUNT };
static const char* DT_NAME[DT_COUNT] = { "crosswalks", "manholes", "road patches", "hydrants", "trash cans", "mailboxes", "parking meters", "benches", "bus shelters", "phone booths", "stop signs", "parked cars", "garden fences", "driveways",
              "pools", "water tanks", "fire escapes", "awnings", "billboards", "power lines", "farm fences", "windpumps and scarecrows", "grass and flowers", "logs and stumps", "sailboats and buoys",
              "storm drains", "turn arrows", "speed limit signs", "street name signs", "roadworks", "planters", "newspaper boxes", "trash bags", "guard rails", "bend signs" };
static std::atomic<int> g_dtCount[DT_COUNT];                       // how many have been built, for the self test
struct DetailSpot { int kind, cx, cz; float x, y, z, yaw; };       // yaw: which way it faces
static thread_local std::vector<DetailSpot>* t_spots;              // set while the self test looks for things to photograph
static thread_local int t_cx, t_cz;
static void detail(int kind, vec3 p, vec3 face) { g_dtCount[kind]++; if (t_spots) { DetailSpot s = { kind, t_cx, t_cz, p.x, p.y, p.z, atan2f(face.z, face.x) }; t_spots->push_back(s); } }

static inline C3 dimC(C3 c, float k) { return col3(c.r / 255.0f * k, c.g / 255.0f * k, c.b / 255.0f * k); }
// a round (or, with K = 4, square) bar from a to b
static void beam(MB& mb, vec3 a, vec3 b, float r0, float r1, int K, C3 col, u8 m, bool caps = false) {
    vec3 d = norm(b - a), u = norm(cross(d, fabsf(d.y) > 0.9f ? V(1, 0, 0) : V(0, 1, 0))), w = cross(d, u); float ph = K == 4 ? PI / 4 : 0;
    for (int k = 0; k < K; k++) { float a0 = ph + k * 2 * PI / K, a1 = ph + (k + 1) * 2 * PI / K; vec3 d0 = u * cosf(a0) + w * sinf(a0), d1 = u * cosf(a1) + w * sinf(a1);
        mb.quadN(a + d0 * r0, a + d1 * r0, b + d1 * r1, b + d0 * r1, norm(d0 + d1), col, m); if (caps) { mb.tri(a, a + d0 * r0, a + d1 * r0, -d, col, m); mb.tri(b, b + d0 * r1, b + d1 * r1, d, col, m); } }
}
static u16 blockGlyph(char c) {   // 3 x 5, a row at a time from the top
    switch (c) {
    case 'A': return 0b010101111101101; case 'B': return 0b110101110101110; case 'C': return 0b011100100100011; case 'D': return 0b110101101101110; case 'E': return 0b111100110100111;
    case 'F': return 0b111100110100100; case 'G': return 0b011100101101011; case 'H': return 0b101101111101101; case 'I': return 0b111010010010111; case 'J': return 0b001001001101010; case 'K': return 0b101101110101101;
    case 'L': return 0b100100100100111; case 'M': return 0b101111111101101; case 'N': return 0b110101101101101; case 'O': return 0b111101101101111; case 'P': return 0b110101110100100;
    case 'R': return 0b110101110101101; case 'S': return 0b011100010001110; case 'T': return 0b111010010010010; case 'U': return 0b101101101101111; case 'V': return 0b101101101101010; case 'W': return 0b101101111111101;
    case 'X': return 0b101101010101101; case 'Y': return 0b101101010010010; case 'Z': return 0b111001010100111; case '0': return 0b111101101101111; case '1': return 0b010110010010111; case '2': return 0b111001111100111; case '3': return 0b111001111001111;
    case '4': return 0b101101111001001; case '5': return 0b111100111001111; case '6': return 0b111100111101111; case '7': return 0b111001001001001; case '8': return 0b111101111101111; case '9': return 0b111101111001111; default: return 0;
    }
}
// block letters on a wall facing -z, centred on cx, each dot px metres
static void signText(MB& mb, const char* s, float cx, float y0, float z, float px, C3 col, u8 m) {
    float w = (strlen(s) * 4 - 1) * px, x = cx + w * 0.5f;   // read from in front, so it runs toward -x
    for (; *s; s++, x -= 4 * px) { u16 g = blockGlyph(*s); for (int r = 0; r < 5; r++) for (int c = 0; c < 3; c++) { if (!(g >> (14 - r * 3 - c) & 1)) continue; int e = c; while (e < 2 && (g >> (14 - r * 3 - e - 1) & 1)) e++;
            float xa = x - c * px, xb = x - (e + 1) * px, yb = y0 + (4 - r) * px; mb.quadN(V(xa, yb, z), V(xb, yb, z), V(xb, yb + px, z), V(xa, yb + px, z), V(0, 0, -1), col, m); c = e; } }
}

// ------------------------------------------------------------------ the knockable ones (PR_*), each modelled standing at the origin and facing -z
static void propMesh(int kind, std::vector<Vtx>& out) {
    MB mb; mb.v = &out; C3 dark = col3(0.12f, 0.12f, 0.13f), steel = col3(0.5f, 0.5f, 0.52f), wht = col3(0.93f, 0.92f, 0.88f), wood = col3(0.5f, 0.36f, 0.22f);
    switch (kind) {
    case PR_HYDRANT: { C3 red = col3(0.8f, 0.12f, 0.08f); mb.prism(V(0, 0, 0), 0.08f, 0.2f, 0.2f, 8, red, 10, true); mb.prism(V(0, 0.08f, 0), 0.5f, 0.14f, 0.13f, 8, red, 10, false); mb.prism(V(0, 0.58f, 0), 0.05f, 0.18f, 0.18f, 8, wht, 10, true); mb.prism(V(0, 0.63f, 0), 0.14f, 0.15f, 0.05f, 8, red, 10, true);
        beam(mb, V(-0.24f, 0.42f, 0), V(0.24f, 0.42f, 0), 0.06f, 0.06f, 6, wht, 10, true); beam(mb, V(0, 0.36f, -0.24f), V(0, 0.36f, 0), 0.08f, 0.08f, 6, wht, 10, true); break; }
    case PR_BIN: { C3 g = col3(0.1f, 0.26f, 0.19f); mb.prism(V(0, 0, 0), 0.8f, 0.26f, 0.31f, 10, g, 13, false); mb.prism(V(0, 0.8f, 0), 0.06f, 0.34f, 0.34f, 10, steel, 12, true); mb.prism(V(0, 0.86f, 0), 0.16f, 0.32f, 0.14f, 10, dark, 13, true); break; }
    case PR_MAIL: { C3 b = col3(0.1f, 0.22f, 0.5f); for (int k = 0; k < 4; k++) mb.box((k & 1) ? 0.2f : -0.2f, (k & 2) ? 0.18f : -0.18f, 0, 0.18f, 0.04f, 0.04f, 0, b, 10, b, 10); mb.box(0, 0, 0.18f, 0.95f, 0.27f, 0.25f, 0, b, 10, b, 10, true);
        for (int k = 0; k < 6; k++) { float a0 = PI * k / 6, a1 = PI * (k + 1) / 6; vec3 d0 = V(0, sinf(a0), cosf(a0)), d1 = V(0, sinf(a1), cosf(a1)), o = V(0, 0.95f, 0), X = V(0.27f, 0, 0); mb.quadN(o + d0 * 0.25f - X, o + d0 * 0.25f + X, o + d1 * 0.25f + X, o + d1 * 0.25f - X, norm(d0 + d1), b, 10); for (int s = -1; s <= 1; s += 2) mb.tri(o + X * (float)s, o + d0 * 0.25f + X * (float)s, o + d1 * 0.25f + X * (float)s, V((float)s, 0, 0), b, 10); }
        mb.box(0, -0.25f, 0.82f, 0.9f, 0.19f, 0.03f, 0, wht, 13, wht, 13); break; }
    case PR_METER: { mb.prism(V(0, 0, 0), 1.0f, 0.04f, 0.035f, 6, steel, 12, false); mb.box(0, 0, 1.0f, 1.28f, 0.1f, 0.075f, 0, steel, 12, steel, 12, true); mb.prism(V(0, 1.28f, 0), 0.09f, 0.1f, 0.03f, 8, steel, 12, true); mb.box(0, -0.076f, 1.12f, 1.25f, 0.07f, 0.01f, 0, col3(0.75f, 0.15f, 0.1f), 13, dark, 13); break; }
    case PR_BENCH: { for (int k = -1; k <= 1; k += 2) { mb.box(0.75f * k, 0, 0, 0.42f, 0.04f, 0.22f, 0, dark, 13, dark, 13); mb.box(0.75f * k, 0.23f, 0, 0.88f, 0.04f, 0.03f, 0, dark, 13, dark, 13); }
        for (int k = 0; k < 3; k++) mb.box(0, -0.15f + k * 0.15f, 0.42f, 0.47f, 0.9f, 0.06f, 0, wood, 16, wood, 16, true); for (int k = 0; k < 2; k++) mb.box(0, 0.18f, 0.56f + k * 0.18f, 0.69f + k * 0.18f, 0.9f, 0.022f, 0, wood, 16, wood, 16, true); break; }
    case PR_STOP: { mb.prism(V(0, 0, 0), 2.75f, 0.04f, 0.04f, 5, steel, 12, true); C3 red = col3(0.72f, 0.07f, 0.06f); vec3 o = V(0, 2.4f, 0);
        for (int k = 0; k < 8; k++) { float a0 = (k + 0.5f) * PI / 4, a1 = (k + 1.5f) * PI / 4; vec3 d0 = V(cosf(a0), sinf(a0), 0), d1 = V(cosf(a1), sinf(a1), 0); mb.tri(o + V(0, 0, -0.05f), o + d0 * 0.42f + V(0, 0, -0.05f), o + d1 * 0.42f + V(0, 0, -0.05f), V(0, 0, -1), wht, 13); mb.tri(o + V(0, 0, -0.06f), o + d0 * 0.37f + V(0, 0, -0.06f), o + d1 * 0.37f + V(0, 0, -0.06f), V(0, 0, -1), red, 13); mb.tri(o + V(0, 0, 0.045f), o + d0 * 0.42f + V(0, 0, 0.045f), o + d1 * 0.42f + V(0, 0, 0.045f), V(0, 0, 1), steel, 12); }
        signText(mb, "STOP", 0, 2.31f, -0.075f, 0.04f, wht, 13); break; }
    case PR_HBOX: { mb.box(0, 0, 0, 1.0f, 0.05f, 0.05f, 0, wood, 16, wood, 16); mb.box(0, 0, 1.0f, 1.2f, 0.11f, 0.24f, 0, steel, 12, steel, 12, true); mb.prism(V(0, 1.2f, 0), 0.05f, 0.13f, 0.08f, 4, steel, 12, true, PI / 4); mb.box(0.125f, 0.05f, 1.12f, 1.36f, 0.012f, 0.03f, 0, col3(0.85f, 0.1f, 0.08f), 13, col3(0.85f, 0.1f, 0.08f), 13); break; }
    case PR_FENCE: { for (int k = 0; k < 2; k++) mb.box(0, 0.03f, 0.3f + k * 0.38f, 0.38f + k * 0.38f, 0.95f, 0.02f, 0, wht, 13, wht, 13);   // white pickets
        for (int k = 0; k < 7; k++) { float x = -0.81f + k * 0.27f; vec3 a = V(x - 0.06f, -0.25f, 0), b = V(x + 0.06f, -0.25f, 0), c = V(x + 0.06f, 0.85f, 0), d = V(x - 0.06f, 0.85f, 0); mb.quadN(a, b, c, d, V(0, 0, -1), wht, 13); mb.tri(d, c, V(x, 0.97f, 0), V(0, 0, -1), wht, 13); } break; }
    case PR_RAIL: { mb.box(-1.45f, 0, -0.5f, 1.2f, 0.07f, 0.07f, 0, wood, 16, wood, 16); for (int k = 0; k < 3; k++) mb.box(0, -0.08f, 0.32f + k * 0.34f, 0.44f + k * 0.34f, 1.52f, 0.025f, 0, dimC(wood, 1.15f), 16, dimC(wood, 1.15f), 16, true); break; }
    case PR_SCARE: { mb.box(0, 0, -0.4f, 1.9f, 0.05f, 0.05f, 0, wood, 16, wood, 16); mb.box(0, 0, 1.38f, 1.46f, 0.85f, 0.04f, 0, wood, 16, wood, 16, true); C3 sh = col3(0.55f, 0.16f, 0.12f), straw = col3(0.85f, 0.7f, 0.35f); mb.box(0, 0, 0.8f, 1.55f, 0.26f, 0.13f, 0, sh, 13, sh, 13, true);
        for (int k = -1; k <= 1; k += 2) { mb.box(0.48f * k, 0, 1.3f, 1.54f, 0.23f, 0.09f, 0, sh, 13, sh, 13, true); mb.box(0.8f * k, 0, 1.33f, 1.51f, 0.12f, 0.06f, 0, straw, 13, straw, 13, true); } mb.box(0, 0, 0.5f, 0.8f, 0.2f, 0.1f, 0, col3(0.18f, 0.24f, 0.4f), 13, dark, 13, true);
        mb.prism(V(0, 1.6f, 0), 0.34f, 0.16f, 0.18f, 8, straw, 13, true); mb.prism(V(0, 1.92f, 0), 0.03f, 0.36f, 0.36f, 10, dark, 13, true); mb.prism(V(0, 1.95f, 0), 0.24f, 0.19f, 0.13f, 8, dark, 13, true); break; }
    case PR_SPEED: case PR_SPEED2: { mb.prism(V(0, -0.3f, 0), 2.95f, 0.035f, 0.035f, 5, steel, 12, true); mb.box(0, -0.05f, 1.75f, 2.6f, 0.33f, 0.012f, 0, col3(0.1f, 0.1f, 0.1f), 13, dark, 13, true); mb.box(0, -0.066f, 1.78f, 2.57f, 0.3f, 0.008f, 0, col3(0.8f, 0.79f, 0.75f), 13, wht, 13, true);
        signText(mb, "SPEED", 0, 2.38f, -0.082f, 0.024f, dark, 13); signText(mb, "LIMIT", 0, 2.22f, -0.082f, 0.024f, dark, 13); signText(mb, kind == PR_SPEED ? "50" : "90", 0, 1.84f, -0.082f, 0.062f, dark, 13); break; }
    case PR_CURVE: { C3 yel = col3(0.72f, 0.5f, 0.06f); mb.prism(V(0, -0.3f, 0), 2.8f, 0.035f, 0.035f, 5, steel, 12, true); vec3 o = V(0, 2.2f, -0.05f); auto dia = [&](float r, float z, C3 c) { vec3 q = o + V(0, 0, z); mb.quadN(q + V(-r, 0, 0), q + V(0, -r, 0), q + V(r, 0, 0), q + V(0, r, 0), V(0, 0, -1), c, 13); }; dia(0.52f, 0, dark); dia(0.48f, -0.01f, yel); mb.quadN(o + V(-0.52f, 0, 0.02f), o + V(0, -0.52f, 0.02f), o + V(0.52f, 0, 0.02f), o + V(0, 0.52f, 0.02f), V(0, 0, 1), steel, 12);
        static const float X[5] = { 0.0f, 0.0f, 0.09f, -0.09f, 0.0f }, Y[5] = { -0.3f, -0.14f, -0.02f, 0.12f, 0.2f }; for (int k = 0; k < 4; k++) mb.quadN(o + V(X[k] - 0.035f, Y[k], -0.02f), o + V(X[k] + 0.035f, Y[k], -0.02f), o + V(X[k + 1] + 0.035f, Y[k + 1], -0.02f), o + V(X[k + 1] - 0.035f, Y[k + 1], -0.02f), V(0, 0, -1), dark, 13);   // a road that winds, with an arrow on the end
        mb.tri(o + V(-0.1f, 0.18f, -0.02f), o + V(0.1f, 0.18f, -0.02f), o + V(0, 0.33f, -0.02f), V(0, 0, -1), dark, 13); break; }
    case PR_CHEVL: case PR_CHEVR: { float f = kind == PR_CHEVR ? -1.0f : 1.0f; mb.prism(V(0, -0.4f, 0), 1.7f, 0.035f, 0.035f, 5, steel, 12, true); mb.box(0, -0.05f, 0.75f, 1.45f, 0.29f, 0.015f, 0, col3(0.72f, 0.5f, 0.06f), 13, dark, 13, true);   // read from in front, right is toward -x
        for (int k = -1; k <= 1; k += 2) { float y0 = 1.1f, y1 = 1.1f + 0.29f * k; mb.quadN(V(f * 0.2f, y0, -0.075f), V(f * 0.02f, y0, -0.075f), V(-f * 0.17f, y1, -0.075f), V(f * 0.01f, y1, -0.075f), V(0, 0, -1), dark, 13); } break; }
    case PR_NEWS: { static const vec3 NC[2] = { { 0.55f, 0.1f, 0.07f }, { 0.1f, 0.22f, 0.45f } }; for (int k = 0; k < 2; k++) { float x = k ? 0.27f : -0.27f; C3 c = colv(NC[k]); mb.box(x, 0, 0.0f, 0.4f, 0.05f, 0.05f, 0, dark, 13, dark, 13); mb.box(x, 0, 0.4f, 1.05f, 0.23f, 0.2f, 0, c, 10, c, 10, true); mb.box(x, -0.205f, 0.66f, 0.98f, 0.18f, 0.01f, 0, col3(0.2f, 0.24f, 0.25f), 11, dark, 13); mb.box(x, -0.21f, 0.68f, 0.86f, 0.13f, 0.012f, 0, col3(0.6f, 0.58f, 0.52f), 13, wht, 13); mb.box(x, -0.02f, 1.05f, 1.1f, 0.24f, 0.22f, 0, dark, 13, dark, 13); mb.box(x + 0.12f, -0.22f, 0.5f, 0.6f, 0.05f, 0.03f, 0, steel, 12, steel, 12, true); } break; }
    case PR_BAGS: { u32 s = 77; C3 bag = col3(0.055f, 0.055f, 0.06f), card = col3(0.45f, 0.33f, 0.2f); mb.blob(V(-0.32f, 0.26f, 0.02f), 0.36f, 0.36f, 0.32f, bag, 10, s); mb.blob(V(0.28f, 0.24f, 0.08f), 0.34f, 0.32f, 0.34f, bag, 10, s); mb.blob(V(0.02f, 0.5f, 0.12f), 0.3f, 0.3f, 0.28f, bag, 10, s); mb.prism(V(-0.32f, 0.55f, 0.02f), 0.12f, 0.04f, 0.09f, 5, bag, 10, true); mb.prism(V(0.02f, 0.74f, 0.12f), 0.12f, 0.04f, 0.09f, 5, bag, 10, true); mb.box(0.15f, -0.38f, 0, 0.3f, 0.26f, 0.17f, 0.3f, card, 13, card, 13); break; }
    case PR_BLOCK: { C3 org = col3(0.72f, 0.24f, 0.04f), pale = col3(0.75f, 0.74f, 0.7f); for (int k = -1; k <= 1; k += 2) for (int j = -1; j <= 1; j += 2) beam(mb, V(0.7f * k, 0, 0.3f * j), V(0.7f * k, 1.15f, 0.02f * j), 0.03f, 0.03f, 4, steel, 12); for (int r = 0; r < 2; r++) for (int k = 0; k < 8; k++) { float x0 = -0.88f + k * 0.22f, y = 0.55f + r * 0.35f, z = -0.17f + r * 0.1f; mb.box(x0 + 0.11f, z, y, y + 0.22f, 0.11f, 0.015f, 0, k & 1 ? pale : org, 13, k & 1 ? pale : org, 13, true); }
        for (int k = -1; k <= 1; k += 2) mb.prism(V(0.7f * k, 1.15f, 0), 0.16f, 0.07f, 0.07f, 7, col3(1.0f, 0.55f, 0.1f), 18, true); break; }
    }
}

// ------------------------------------------------------------------ the ones that move (drawn by the game each frame)
enum { MV_WHEEL, MV_BOAT, MV_BUOY, MV_COUNT };
static void moverMesh(int kind, std::vector<Vtx>& out) {
    MB mb; mb.v = &out; C3 wht = col3(0.93f, 0.92f, 0.88f), steel = col3(0.62f, 0.63f, 0.64f), red = col3(0.8f, 0.16f, 0.1f), wood = col3(0.45f, 0.28f, 0.16f);
    if (kind == MV_WHEEL) {   // a windpump's wheel, turning about z
        for (int k = 0; k < 14; k++) { float a = k * 2 * PI / 14; vec3 d = V(cosf(a), sinf(a), 0), q = V(-d.y, d.x, 0.45f); mb.quadN(d * 0.35f - q * 0.05f, d * 0.35f + q * 0.05f, d * 1.75f + q * 0.24f, d * 1.75f - q * 0.24f, norm(cross(d, q)), k % 7 ? steel : red, 12); }
        beam(mb, V(0, 0, -0.15f), V(0, 0, 0.7f), 0.12f, 0.12f, 6, steel, 12, true);
    } else if (kind == MV_BOAT) {
        const float Z[5] = { -3.4f, -2.0f, 0, 2.0f, 2.9f }, W[5] = { 0.04f, 0.75f, 1.1f, 0.95f, 0.7f }, Y[5] = { 1.0f, 0.8f, 0.68f, 0.7f, 0.75f };
        for (int k = 0; k < 4; k++) { for (int s = -1; s <= 1; s += 2) { float f = (float)s; mb.quad(V(W[k] * 0.55f * f, -0.5f, Z[k] * 0.9f), V(W[k + 1] * 0.55f * f, -0.5f, Z[k + 1] * 0.9f), V(W[k + 1] * f, Y[k + 1], Z[k + 1]), V(W[k] * f, Y[k], Z[k]), wht, 10); Vtx* v = &out[out.size() - 6]; if (v[0].nx * s < 0) for (int q = 0; q < 6; q++) { v[q].nx = -v[q].nx; v[q].ny = -v[q].ny; v[q].nz = -v[q].nz; } }
            mb.quadN(V(-W[k], Y[k] - 0.05f, Z[k]), V(W[k], Y[k] - 0.05f, Z[k]), V(W[k + 1], Y[k + 1] - 0.05f, Z[k + 1]), V(-W[k + 1], Y[k + 1] - 0.05f, Z[k + 1]), V(0, 1, 0), wood, 16); }
        mb.quadN(V(-0.7f, 0.75f, 2.9f), V(0.7f, 0.75f, 2.9f), V(0.38f, -0.5f, 2.6f), V(-0.38f, -0.5f, 2.6f), V(0, 0, 1), wht, 10); mb.box(0, 0.7f, 0.6f, 1.15f, 0.55f, 0.9f, 0, wht, 10, wht, 10);
        beam(mb, V(0, 0.5f, -0.6f), V(0, 8.2f, -0.6f), 0.07f, 0.04f, 6, wood, 16); beam(mb, V(0, 1.5f, -0.6f), V(0.3f, 1.45f, 2.6f), 0.05f, 0.04f, 5, wood, 16);
        mb.tri(V(0, 1.6f, -0.5f), V(0.3f, 1.55f, 2.5f), V(0, 8.0f, -0.55f), norm(V(1, 0.05f, 0.1f)), wht, 13); mb.tri(V(0, 1.1f, -3.2f), V(0.25f, 1.3f, -0.9f), V(0, 7.0f, -0.65f), norm(V(1, 0.05f, -0.1f)), red, 13);
    } else { mb.prism(V(0, -0.4f, 0), 0.8f, 0.7f, 0.7f, 10, red, 10, true); mb.prism(V(0, 0.4f, 0), 1.5f, 0.45f, 0.14f, 6, red, 10, false); mb.prism(V(0, 1.0f, 0), 0.35f, 0.34f, 0.27f, 6, wht, 10, false); mb.prism(V(0, 1.9f, 0), 0.22f, 0.13f, 0.13f, 6, col3(1.0f, 0.75f, 0.3f), 18, true); }
}

// ------------------------------------------------------------------ the fixed ones
// a parked car. o: on the ground under its middle. R, U, B: right, up and back
static void parkedCar(MB& mb, vec3 o, vec3 R, vec3 U, vec3 B, u32& s) {
    static const vec3 PAINT[8] = { {0.62f,0.13f,0.1f}, {0.16f,0.28f,0.42f}, {0.78f,0.74f,0.62f}, {0.2f,0.33f,0.26f}, {0.1f,0.11f,0.13f}, {0.7f,0.5f,0.18f}, {0.5f,0.55f,0.58f}, {0.42f,0.22f,0.16f} };
    C3 pc = jitterC(PAINT[rnd32(s) % 8], s, 0.15f), dark = col3(0.05f, 0.05f, 0.06f), glass = col3(0.1f, 0.13f, 0.16f), chrome = col3(0.7f, 0.7f, 0.72f); float roof = rnd01(s) < 0.3f ? 0.45f : 0.0f;   // some are wagons
    auto W = [&](float x, float y, float z) { return o + R * x + U * y + B * z; }; auto D = [&](float x, float y, float z) { return norm(R * x + U * y + B * z); };
    const float Z[10] = { -2.14f, -2.2f, -2.08f, -0.78f, -0.12f, 1.05f + roof, 1.6f + roof, 2.14f, 2.2f, 2.14f }, Y[10] = { 0.33f, 0.6f, 0.82f, 0.93f, 1.38f, 1.4f, 0.96f, 0.92f, 0.62f, 0.33f }; auto hw = [](float y) { return y < 0.97f ? 0.86f : 0.68f; };
    for (int k = 0; k < 9; k++) { if (k == 6 && Z[7] <= Z[6]) continue; float w0 = hw(Y[k]), w1 = hw(Y[k + 1]); bool gl = k == 3 || k == 5; /* bowed from side to side, so the sun glints off a spot and not the whole pane */ vec3 nm = D(0, Z[k + 1] - Z[k], Y[k] - Y[k + 1]), na = norm(nm - R * 0.3f), nb = norm(nm + R * 0.3f); mb.quadS(W(-w0, Y[k], Z[k]), W(w0, Y[k], Z[k]), W(w1, Y[k + 1], Z[k + 1]), W(-w1, Y[k + 1], Z[k + 1]), na, nb, nb, na, gl ? glass : pc, gl ? 11 : 10); }
    for (int sd = -1; sd <= 1; sd += 2) { float f = (float)sd, x = 0.86f * f; vec3 n = D(f, 0, 0), ng = D(f, 0.4f, 0);
        mb.quadN(W(x, 0.33f, -2.14f), W(x, 0.6f, -2.2f), W(x, 0.6f, 2.2f), W(x, 0.33f, 2.14f), n, pc, 10); mb.quadN(W(x, 0.6f, -2.2f), W(x, 0.82f, -2.08f), W(x, 0.92f, 2.14f), W(x, 0.6f, 2.2f), n, pc, 10); mb.tri(W(x, 0.82f, -2.08f), W(x, 0.93f, -0.78f), W(x, 0.92f, 2.14f), n, pc, 10);
        mb.quadN(W(x, 0.93f, -0.78f), W(0.68f * f, 1.38f, -0.12f), W(0.68f * f, 1.4f, 1.05f + roof), W(x, 0.96f, 1.6f + roof), ng, glass, 11);
        mb.quadN(W(x * 1.01f, 0.95f, 0.42f), W(0.69f * f, 1.4f, 0.42f), W(0.69f * f, 1.4f, 0.52f), W(x * 1.01f, 0.95f, 0.52f), ng, pc, 10); mb.quadN(W(x * 1.01f, 0.56f, -2.1f), W(x * 1.01f, 0.6f, -2.1f), W(x * 1.01f, 0.6f, 2.1f), W(x * 1.01f, 0.56f, 2.1f), n, chrome, 12);
        for (int e = -1; e <= 1; e += 2) { vec3 c = W(0.7f * f, 0.31f, 1.32f * e); beam(mb, c, c + R * (0.2f * f), 0.32f, 0.32f, 9, dark, 13, true); vec3 h = c + R * (0.215f * f); for (int k = 0; k < 7; k++) { float a0 = k * 2 * PI / 7, a1 = (k + 1) * 2 * PI / 7; mb.tri(h, h + (U * cosf(a0) + B * sinf(a0)) * 0.18f, h + (U * cosf(a1) + B * sinf(a1)) * 0.18f, n, chrome, 12); }
            float lx = 0.62f * f; mb.quadN(W(lx - 0.13f, 0.56f, 2.215f * e), W(lx + 0.13f, 0.56f, 2.215f * e), W(lx + 0.13f, 0.74f, 2.19f * e), W(lx - 0.13f, 0.74f, 2.19f * e), D(0, 0.1f, (float)e), e < 0 ? col3(0.9f, 0.88f, 0.78f) : col3(0.6f, 0.05f, 0.04f), 13); } }
    for (int e = -1; e <= 1; e += 2) mb.quadN(W(-0.88f, 0.38f, 2.24f * e), W(0.88f, 0.38f, 2.24f * e), W(0.88f, 0.5f, 2.24f * e), W(-0.88f, 0.5f, 2.24f * e), D(0, 0, (float)e), chrome, 12);
    mb.quadN(W(-0.84f, 0.3f, -2.1f), W(0.84f, 0.3f, -2.1f), W(0.84f, 0.3f, 2.1f), W(-0.84f, 0.3f, 2.1f), -U, dark, 13);
    // the fiddly bits: door gaps, handles, mirrors, a grille, number plates, wipers
    C3 plate = col3(0.7f, 0.68f, 0.62f), gapC = dimC(pc, 0.25f); auto rect = [&](float x0, float x1, float y0, float y1, float z, vec3 n, C3 c, u8 m) { mb.quadN(W(x0, y0, z), W(x1, y0, z), W(x1, y1, z), W(x0, y1, z), n, c, m); };
    rect(-0.46f, 0.46f, 0.56f, 0.74f, -2.222f, D(0, 0.1f, -1), dark, 13); for (int k = 0; k < 3; k++) rect(-0.44f, 0.44f, 0.6f + k * 0.045f, 0.615f + k * 0.045f, -2.232f, D(0, 0, -1), chrome, 12);
    for (int e = -1; e <= 1; e += 2) rect(-0.17f, 0.17f, 0.39f, 0.49f, 2.252f * e, D(0, 0, (float)e), plate, 13);
    for (int sd = -1; sd <= 1; sd += 2) { float f = (float)sd, x = 0.872f * f; vec3 n = D(f, 0, 0); for (float z : { -0.72f, 0.45f }) mb.quadN(W(x, 0.36f, z), W(x, 0.36f, z + 0.025f), W(x, 0.92f, z + 0.025f), W(x, 0.92f, z), n, gapC, 13);
        mb.quadN(W(x * 1.012f, 0.8f, 0.2f), W(x * 1.012f, 0.8f, 0.36f), W(x * 1.012f, 0.835f, 0.36f), W(x * 1.012f, 0.835f, 0.2f), n, chrome, 12); mb.quadN(W(0.8f * f, 1.0f, -0.56f), W(1.02f * f, 1.0f, -0.6f), W(1.02f * f, 1.12f, -0.6f), W(0.8f * f, 1.12f, -0.56f), D(0, 0, -1), pc, 10); mb.quadN(W(0.8f * f, 1.0f, -0.55f), W(1.02f * f, 1.0f, -0.58f), W(1.02f * f, 1.12f, -0.58f), W(0.8f * f, 1.12f, -0.55f), D(0, 0, 1), col3(0.4f, 0.45f, 0.48f), 12);
        vec3 a = W(0.12f * f + 0.1f, 0.965f, -0.74f), b = W(0.12f * f + 0.42f, 1.17f, -0.46f), w = D(0, 0.8f, -1) * 0.02f; mb.quadN(a + w, a + w + R * 0.03f, b + w + R * 0.03f, b + w, D(0, 0.8f, -1), dark, 13); }
}
// striped canvas over a shop front. zf: the wall, which faces -z. y: the floor
static void awning(MB& mb, float cx, float zf, float y, float hw, u32& s) {
    static const vec3 CL[5] = { {0.65f,0.14f,0.12f}, {0.13f,0.34f,0.27f}, {0.16f,0.27f,0.45f}, {0.76f,0.5f,0.14f}, {0.4f,0.17f,0.26f} }; C3 a = colv(CL[rnd32(s) % 5]), b = col3(0.9f, 0.86f, 0.74f); int n = tmax(3, (int)(hw * 2 / 0.75f)) | 1;
    for (int k = 0; k < n; k++) { float x0 = cx - hw + 2 * hw * k / n, x1 = cx - hw + 2 * hw * (k + 1) / n; C3 c = k & 1 ? b : a; float zo = zf - 1.15f; mb.quadN(V(x0, y + 3.5f, zf - 0.02f), V(x1, y + 3.5f, zf - 0.02f), V(x1, y + 2.75f, zo), V(x0, y + 2.75f, zo), norm(V(0, 1.15f, -0.75f)), c, 13); mb.quadN(V(x0, y + 2.75f, zo), V(x1, y + 2.75f, zo), V(x1, y + 2.5f, zo), V(x0, y + 2.5f, zo), V(0, 0, -1), c, 13); }
    for (int k = -1; k <= 1; k += 2) mb.tri(V(cx + hw * k, y + 3.5f, zf - 0.02f), V(cx + hw * k, y + 2.75f, zf - 0.02f), V(cx + hw * k, y + 2.75f, zf - 1.15f), V((float)k, 0, 0), a, 13);
}
// iron landings and stairs down a brick front
static void fireEscape(MB& mb, float x, float zf, float y, float h) {
    C3 iron = col3(0.1f, 0.1f, 0.11f); int n = 0; for (int f = 1; y + 3.6f * f < y + h - 1.2f && f < 9; f++) { float py = y + 3.6f * f; n = f; mb.box(x, zf - 0.6f, py, py + 0.09f, 1.6f, 0.56f, 0, iron, 13, iron, 13, true);
        mb.box(x, zf - 1.12f, py + 0.86f, py + 0.95f, 1.6f, 0.035f, 0, iron, 13, iron, 13, true); mb.box(x, zf - 1.12f, py + 0.45f, py + 0.51f, 1.6f, 0.02f, 0, iron, 13, iron, 13, true); for (int k = -2; k <= 2; k++) mb.box(x + k * 0.78f, zf - 1.12f, py + 0.09f, py + 0.86f, 0.03f, 0.03f, 0, iron, 13, iron, 13);
        for (int k = -1; k <= 1; k += 2) mb.box(x + 1.57f * k, zf - 0.6f, py + 0.86f, py + 0.95f, 0.035f, 0.5f, 0, iron, 13, iron, 13, true); }
    for (int f = 1; f < n; f++) { float d = f & 1 ? 1.0f : -1.0f, py = y + 3.6f * f + 0.09f; vec3 a = V(x - 1.2f * d, py, zf - 0.45f), b = V(x + 1.2f * d, py + 3.55f, zf - 0.45f), w = V(0, 0, 0.24f); for (int k = -1; k <= 1; k += 2) beam(mb, a + w * (float)k, b + w * (float)k, 0.06f, 0.06f, 4, iron, 13); for (int k = 1; k < 9; k++) { vec3 c = a + (b - a) * (k / 9.0f); mb.box(c.x, c.z, c.y - 0.03f, c.y + 0.03f, 0.14f, 0.24f, 0, iron, 13, iron, 13, true); } }
}
// a wooden water tank on a roof at y
static void waterTank(MB& mb, float x, float z, float y, u32& s) {
    C3 wood = jitterC(V(0.42f, 0.27f, 0.17f), s, 0.2f), dark = col3(0.14f, 0.14f, 0.15f); for (int k = 0; k < 4; k++) { float u = (k & 1) ? 0.95f : -0.95f, v = (k & 2) ? 0.95f : -0.95f; mb.box(x + u, z + v, y - 0.2f, y + 2.0f, 0.09f, 0.09f, 0, dark, 13, dark, 13); }
    beam(mb, V(x - 0.95f, y + 0.1f, z - 0.95f), V(x + 0.95f, y + 1.9f, z - 0.95f), 0.05f, 0.05f, 4, dark, 13); beam(mb, V(x + 0.95f, y + 0.1f, z + 0.95f), V(x - 0.95f, y + 1.9f, z + 0.95f), 0.05f, 0.05f, 4, dark, 13);
    mb.box(x, z, y + 2.0f, y + 2.15f, 1.35f, 1.35f, 0, dark, 13, dark, 13, true); mb.prism(V(x, y + 2.15f, z), 2.6f, 1.4f, 1.3f, 12, wood, 16, false); for (int k = 0; k < 3; k++) mb.prism(V(x, y + 2.5f + k * 0.85f, z), 0.07f, 1.43f, 1.43f, 12, dark, 13, false); mb.prism(V(x, y + 4.75f, z), 1.0f, 1.55f, 0.06f, 12, dimC(wood, 0.6f), 9, false);
}
// a painted hoarding on two posts. It faces -z; y: the ground under it
static void billboard(MB& mb, float x, float z, float y, u32& s) {
    struct Ad { const char *a, *b; vec3 bg, fg, hi; }; static const Ad AD[8] = { { "HOT PIE", "NEXT TOWN", {0.62f,0.16f,0.12f}, {0.95f,0.88f,0.7f}, {0.93f,0.66f,0.2f} }, { "MOTEL", "CLEAN BEDS", {0.12f,0.25f,0.36f}, {0.95f,0.88f,0.7f}, {0.85f,0.35f,0.2f} }, { "SLOW DOWN", "OR DONT", {0.88f,0.8f,0.6f}, {0.12f,0.12f,0.14f}, {0.7f,0.15f,0.1f} },
        { "TIRES", "ROUND ONES", {0.85f,0.6f,0.18f}, {0.12f,0.12f,0.14f}, {0.92f,0.88f,0.76f} }, { "DINER", "EAT HERE", {0.15f,0.34f,0.28f}, {0.95f,0.88f,0.7f}, {0.9f,0.6f,0.2f} }, { "FIZZ", "DRINK IT COLD", {0.75f,0.2f,0.14f}, {0.95f,0.92f,0.84f}, {0.2f,0.45f,0.5f} }, { "GOLF", "BRING BALLS", {0.35f,0.5f,0.28f}, {0.95f,0.92f,0.84f}, {0.9f,0.8f,0.4f} }, { "USED CARS", "SOME RUN", {0.16f,0.16f,0.2f}, {0.93f,0.7f,0.25f}, {0.7f,0.2f,0.15f} } };
    const Ad& ad = AD[rnd32(s) % 8]; C3 post = col3(0.33f, 0.24f, 0.16f), frame = col3(0.82f, 0.78f, 0.66f), fg = colv(ad.fg), hi = colv(ad.hi);
    for (int k = -1; k <= 1; k++) { mb.box(x + k * 2.9f, z + 0.25f, y - 2.5f, y + 6.0f, 0.13f, 0.13f, 0, post, 16, post, 16); beam(mb, V(x + k * 2.9f, y - 0.5f, z + 2.2f), V(x + k * 2.9f, y + 4.0f, z + 0.3f), 0.09f, 0.09f, 4, post, 16); }
    mb.box(x, z, y + 2.4f, y + 6.4f, 4.4f, 0.1f, 0, frame, 13, frame, 13, true); mb.box(x, z - 0.11f, y + 2.55f, y + 6.25f, 4.25f, 0.03f, 0, colv(ad.bg), 13, frame, 13); float f = z - 0.17f; mb.quadN(V(x - 4.25f, y + 2.55f, f), V(x + 4.25f, y + 2.55f, f), V(x + 4.25f, y + 2.95f, f), V(x - 4.25f, y + 2.95f, f), V(0, 0, -1), hi, 13);
    auto fit = [&](const char* t, float most) { return tmin(most, 7.6f / (strlen(t) * 4 - 1)); }; float p1 = fit(ad.a, 0.32f), p2 = fit(ad.b, 0.15f); signText(mb, ad.a, x, y + 4.35f, f, p1, fg, 13); signText(mb, ad.b, x, y + 3.25f, f, p2, hi, 13);
    mb.box(x, z - 0.75f, y + 2.05f, y + 2.12f, 4.2f, 0.4f, 0, post, 16, post, 16, true); for (int k = -1; k <= 1; k += 2) mb.box(x + 2 * k, z - 1.0f, y + 2.12f, y + 2.3f, 0.2f, 0.12f, 0, col3(1.0f, 0.86f, 0.6f), 18, post, 13);
}
// a bus shelter, open toward -z
static void busShelter(MB& mb, float x, float z, float y, u32& s) {
    C3 fr = col3(0.16f, 0.2f, 0.2f), gl = col3(0.3f, 0.4f, 0.4f), wood = col3(0.5f, 0.36f, 0.22f), ad = jitterC(V(0.85f, 0.62f, 0.3f), s, 0.3f); for (int k = 0; k < 4; k++) mb.box(x + ((k & 1) ? 1.7f : -1.7f), z + ((k & 2) ? 0.5f : -0.5f), y - 0.3f, y + 2.4f, 0.05f, 0.05f, 0, fr, 13, fr, 13);
    mb.box(x, z, y + 2.4f, y + 2.54f, 1.95f, 0.7f, 0, fr, 13, fr, 13, true); mb.box(x, z + 0.5f, y + 0.35f, y + 2.2f, 1.64f, 0.02f, 0, gl, 11, fr, 13, true); mb.box(x + 1.7f, z, y + 0.35f, y + 2.1f, 0.03f, 0.44f, 0, ad, 18, fr, 13, true); mb.box(x - 0.2f, z + 0.25f, y + 0.42f, y + 0.49f, 1.2f, 0.18f, 0, wood, 16, wood, 16, true); for (int k = -1; k <= 1; k += 2) mb.box(x - 0.2f + k * 0.95f, z + 0.25f, y - 0.2f, y + 0.42f, 0.04f, 0.14f, 0, fr, 13, fr, 13);
    mb.box(x - 2.4f, z - 0.4f, y - 0.2f, y + 2.7f, 0.04f, 0.04f, 0, fr, 13, fr, 13); mb.box(x - 2.4f, z - 0.4f, y + 2.7f, y + 3.2f, 0.3f, 0.03f, 0, col3(0.15f, 0.3f, 0.55f), 13, fr, 13, true); signText(mb, "BUS", x - 2.4f, y + 2.83f, z - 0.44f, 0.048f, col3(0.93f, 0.92f, 0.88f), 13);
}
static void phoneBooth(MB& mb, float x, float z, float y) {
    C3 red = col3(0.62f, 0.1f, 0.08f), gl = col3(0.3f, 0.38f, 0.38f); for (int k = 0; k < 4; k++) mb.box(x + ((k & 1) ? 0.42f : -0.42f), z + ((k & 2) ? 0.42f : -0.42f), y - 0.3f, y + 2.2f, 0.05f, 0.05f, 0, red, 10, red, 10);
    mb.box(x, z, y - 0.3f, y + 0.5f, 0.4f, 0.4f, 0, red, 10, red, 10); mb.box(x, z, y + 0.5f, y + 2.05f, 0.385f, 0.385f, 0, gl, 11, red, 10); for (int k = 0; k < 2; k++) mb.box(x, z, y + 0.95f + k * 0.5f, y + 1.0f + k * 0.5f, 0.41f, 0.41f, 0, red, 10, red, 10, true);
    mb.box(x, z, y + 2.05f, y + 2.35f, 0.46f, 0.46f, 0, col3(1.0f, 0.85f, 0.55f), 18, red, 10, true); mb.box(x, z, y + 2.35f, y + 2.48f, 0.52f, 0.52f, 0, red, 10, red, 10, true); signText(mb, "PHONE", x, y + 2.13f, z - 0.475f, 0.032f, col3(0.1f, 0.1f, 0.12f), 13);
}
// a street's name on a corner post, to be read from both sides: two blades, one for each street
static void nameSign(MB& mb, float x, float z, float y, u32& s) {
    static const char* NAMES[24] = { "OAK ST", "ELM ST", "MAIN ST", "MILL LN", "HILL RD", "PARK AVE", "LAKE RD", "PINE ST", "KING ST", "BAKER ST", "MAPLE DR", "FERRY RD", "UNION ST", "CEDAR LN", "RIVER RD", "FIRST AVE", "SOUTH ST", "HARBOR RD", "PLUM LN", "FOX RUN", "BIRCH LN", "STATION RD", "CHURCH ST", "WILLOW DR" };
    C3 post = col3(0.4f, 0.41f, 0.42f), gr = col3(0.03f, 0.2f, 0.11f), wh = col3(0.72f, 0.71f, 0.68f); mb.prism(V(x, y - 0.4f, z), 3.35f, 0.04f, 0.035f, 6, post, 12, true); u32 a = rnd32(s) % 24, b = (a + 1 + rnd32(s) % 22) % 24;
    const char* n = NAMES[a]; float px = 0.042f, w = (strlen(n) * 4 - 1) * px * 0.5f + 0.08f; mb.box(x, z, y + 2.68f, y + 2.98f, w, 0.014f, 0, gr, 13, gr, 13, true); signText(mb, n, x, y + 2.725f, z - 0.022f, px, wh, 13);
    { MB t = mb; std::vector<Vtx> q; t.v = &q; t.unturn(); signText(t, n, 0, y + 2.725f, -0.022f, px, wh, 13); for (Vtx& v : q) mb.vert(V(x - v.x, v.y, z - v.z), V(0, 0, 1), wh, 13);   /* the same turned half round, for the back */
      n = NAMES[b]; w = (strlen(n) * 4 - 1) * px * 0.5f + 0.08f; mb.box(x, z, y + 2.99f, y + 3.29f, 0.014f, w, 0, gr, 13, gr, 13, true); q.clear(); signText(t, n, 0, y + 3.035f, -0.022f, px, wh, 13); for (Vtx& v : q) { mb.vert(V(x + v.z, v.y, z - v.x), V(-1, 0, 0), wh, 13); } for (Vtx& v : q) mb.vert(V(x - v.z, v.y, z + v.x), V(1, 0, 0), wh, 13); }
}
// a concrete tub with a shrub in it
static void planter(MB& mb, float x, float z, float y, u32& s) {
    C3 con = jitterC(V(0.5f, 0.48f, 0.44f), s, 0.12f), soil = col3(0.14f, 0.1f, 0.07f), leaf = jitterC(V(0.12f, 0.28f, 0.12f), s, 0.3f); static const vec3 FC[4] = { { 0.6f, 0.12f, 0.1f }, { 0.6f, 0.42f, 0.08f }, { 0.5f, 0.2f, 0.42f }, { 0.6f, 0.58f, 0.54f } }; C3 fl = colv(FC[rnd32(s) % 4]);
    mb.prism(V(x, y - 0.1f, z), 0.72f, 0.42f, 0.55f, 8, con, 5, false); mb.prism(V(x, y + 0.62f, z), 0.09f, 0.6f, 0.6f, 8, con, 5, true); mb.prism(V(x, y + 0.71f, z), 0.015f, 0.5f, 0.5f, 8, soil, 13, true); mb.blob(V(x, y + 0.98f, z), 0.44f, 0.4f, 0.44f, leaf, 15, s);
    for (int k = 0; k < 9; k++) { float a = k * 2.4f, r = 0.24f + 0.2f * rnd01(s); vec3 p = V(x + cosf(a) * r, y + 0.86f + 0.3f * rnd01(s), z + sinf(a) * r); mb.box(p.x, p.z, p.y, p.y + 0.09f, 0.05f, 0.05f, a, fl, 13, fl, 13); }
}
// a length of steel guard rail from a to b (on the road's edge line). out: away from the road
static void guardRail(MB& mb, vec3 a, vec3 b, vec3 out, bool post) {
    C3 st = col3(0.52f, 0.53f, 0.54f), dk = col3(0.36f, 0.37f, 0.38f), wood = col3(0.3f, 0.24f, 0.18f); static const float Y[6] = { 0.42f, 0.48f, 0.56f, 0.64f, 0.72f, 0.78f }, D[6] = { 0.0f, -0.07f, 0.0f, 0.0f, -0.07f, 0.0f };   /* the W shape */
    for (int k = 0; k < 5; k++) { if (k == 2) { mb.quadN(a + V(0, Y[2], 0), b + V(0, Y[2], 0), b + V(0, Y[3], 0), a + V(0, Y[3], 0), -out, dk, 12); continue; } float n = D[k + 1] - D[k]; mb.quadN(a + V(0, Y[k], 0) + out * D[k], b + V(0, Y[k], 0) + out * D[k], b + V(0, Y[k + 1], 0) + out * D[k + 1], a + V(0, Y[k + 1], 0) + out * D[k + 1], norm(out * -1.0f + V(0, n > 0 ? 0.8f : -0.8f, 0)), st, 12); }
    mb.quadN(a + V(0, 0.42f, 0) + out * 0.012f, b + V(0, 0.42f, 0) + out * 0.012f, b + V(0, 0.78f, 0) + out * 0.012f, a + V(0, 0.78f, 0) + out * 0.012f, out, dk, 12);
    if (post) mb.box(a.x + out.x * 0.12f, a.z + out.z * 0.12f, a.y - 1.0f, a.y + 0.76f, 0.09f, 0.09f, atan2f(out.z, out.x), wood, 16, wood, 16);
}
// a windpump's tower; its wheel is a mover
static void windpump(MB& mb, vec3 p, float h, float yaw) {
    C3 st = col3(0.55f, 0.55f, 0.54f), red = col3(0.62f, 0.16f, 0.12f); auto leg = [&](int k, float t) { float r = lerpf(1.35f, 0.16f, t); return p + V(((k + 1) & 2) ? r : -r, h * t, (k & 2) ? r : -r); };
    for (int k = 0; k < 4; k++) { beam(mb, leg(k, 0) - V(0, 0.8f, 0), leg(k, 1), 0.07f, 0.05f, 4, st, 12); for (int q = 0; q < 4; q++) { float t0 = q * 0.23f + 0.06f, t1 = t0 + 0.2f; beam(mb, leg(k, t0), leg((k + 1) & 3, t1), 0.03f, 0.03f, 4, st, 12); beam(mb, leg(k, t1), leg((k + 1) & 3, t1), 0.035f, 0.035f, 4, st, 12); } }
    vec3 b = V(-sinf(yaw), 0, cosf(yaw)), o = p + V(0, h + 0.15f, 0); beam(mb, o, o + b * 2.3f, 0.05f, 0.04f, 4, st, 12); mb.quadN(o + b * 1.5f + V(0, -0.45f, 0), o + b * 2.7f + V(0, -0.6f, 0), o + b * 2.7f + V(0, 0.6f, 0), o + b * 1.5f + V(0, 0.45f, 0), V(b.z, 0, -b.x), red, 13); mb.prism(p + V(1.9f, -0.5f, 0), 1.1f, 1.1f, 1.1f, 12, st, 12, false); mb.prism(p + V(1.9f, 0.42f, 0), 0.02f, 1.08f, 1.08f, 12, st, 2, true);
}
// one power line sagging from a to b. world.vert gives it its width: always about a pixel, so it never breaks up into dashes.
// The normal is the way it runs, and red says which edge a corner is
static void wire(MB& mb, vec3 a, vec3 b, float sag) {
    const int N = 6; auto P = [&](int k) { float t = k / (float)N; return a + (b - a) * t - V(0, sag * 4 * t * (1 - t), 0); }; C3 L = { 0, 5, 5 }, Rr = { 255, 5, 5 };
    for (int k = 0; k < N; k++) { vec3 p = P(k), q = P(k + 1), d0 = norm(P(tmin(k + 1, N)) - P(tmax(k - 1, 0))), d1 = norm(P(tmin(k + 2, N)) - P(k)); mb.vert(p, d0, L, 25); mb.vert(p, d0, Rr, 25); mb.vert(q, d1, Rr, 25); mb.vert(p, d0, L, 25); mb.vert(q, d1, Rr, 25); mb.vert(q, d1, L, 25); }
}
// a tuft of grass. Material 26 sinks into the ground far away, so it never sparkles
static void tuft(MB& mb, vec3 p, float h, C3 col, u32& s) {
    float a = rnd01(s) * PI; for (int k = 0; k < 3; k++, a += PI / 3) { vec3 d = V(cosf(a), 0, sinf(a)) * (h * 0.42f), l = V(rnd01(s) - 0.5f, 0, rnd01(s) - 0.5f) * (h * 0.7f); mb.tri(p - d - V(0, 0.08f, 0), p + d - V(0, 0.08f, 0), p + l + V(0, h, 0), V(0, 1, 0), k == 1 ? dimC(col, 1.15f) : col, 26); }
}
#include "bushes.h"
#include "flowers.h"
