// catalog.h - every kind of thing you can roll up, from thumbtacks to galaxies. Each is a few primitive parts in
// whatever units were handy; build() normalises them so the biggest side is 1 and the base sits on y = 0.
// Lots of them have googly eyes. That is the art direction.
#pragma once
#include "mesh.h"
#include "audio.h"

struct Part { u8 prim; Xf xf; u32 col; };   // col: 0xRRGGBB, or 1..3 = this object's random palette slots
enum { F_WALK = 1, F_HOP = 2, F_FLOAT = 4, F_BOB = 8, F_SPIN = 16, F_FACEZ = 32 };
struct ObjType { const char* name; float size; int flags; int snd; std::vector<Part> parts; float footR, height, hx, hz, taper = 1; };

static const u32 PALETTE[] = { 0xFF6FA8, 0x5EC8FF, 0xFFE14D, 0x5EE0A0, 0xB58CFF, 0xFF9A3D, 0xFF5A5A, 0x3DD6C9, 0xB4E85A, 0xFFB38A, 0x5A7BFF, 0xFF7FE0 };
static const int NPAL = sizeof PALETTE / sizeof PALETTE[0];
static inline vec3 rgb(u32 c) { return V(((c >> 16) & 255) / 255.0f, ((c >> 8) & 255) / 255.0f, (c & 255) / 255.0f); }
static inline vec3 partColor(u32 col, u32 seed) { if (col <= 3) return rgb(PALETTE[hashu(seed * 7 + col * 131) % NPAL]); return rgb(col); }

static std::vector<ObjType> g_types;
static std::vector<Part>* g_cur;
static void P(int prim, float x, float y, float z, float sx, float sy, float sz, u32 col, float rx = 0, float ry = 0, float rz = 0) {
    Xf m = xfEuler(rx, ry, rz); m.x = m.x * sx; m.y = m.y * sy; m.z = m.z * sz; m.t = V(x, y, z); Part p; p.prim = (u8)prim; p.xf = m; p.col = col; g_cur->push_back(p);
}
#define B(...) P(PR_CUBE, __VA_ARGS__)
#define S(...) P(PR_SPHERE, __VA_ARGS__)
#define C(...) P(PR_CYL, __VA_ARGS__)
#define K(...) P(PR_CONE, __VA_ARGS__)
#define T(...) P(PR_TORUS, __VA_ARGS__)
static const u32 WHITE = 0xFFFFFF, INK = 0x231A33, GREY = 0xB8B8C8, SKIN = 0xFFD2A8, WOOD = 0xB07848, LEAF = 0x5ED06A, GOLD = 0xFFD040;
static void eye(float x, float y, float z, float s) { S(x, y, z, s, s, s, WHITE); S(x + s * 0.05f, y - s * 0.05f, z + s * 0.36f, s * 0.5f, s * 0.5f, s * 0.5f, INK); }
static void eyes(float y, float z, float sp, float s) { eye(-sp, y, z, s); eye(sp, y, z, s * 1.1f); }
static void wheel(float x, float y, float z, float r, float w) { C(x, y, z, r * 2, w, r * 2, INK, 90); C(x, y, z + (z > 0 ? w * 0.05f : -w * 0.05f), r * 0.9f, w * 1.05f, r * 0.9f, GREY, 90); }

template<class F> static void def(const char* name, float size, int flags, int snd, F build) {
    ObjType t; t.name = name; t.size = size; t.flags = flags; t.snd = snd; g_cur = &t.parts; build();
    vec3 lo = V(1e9f, 1e9f, 1e9f), hi = V(-1e9f, -1e9f, -1e9f);
    for (const Part& p : t.parts) { vec3 a, b; primBounds(p.prim, a, b);
        for (int k = 0; k < 8; k++) { vec3 c = V(k & 1 ? b.x : a.x, k & 2 ? b.y : a.y, k & 4 ? b.z : a.z); vec3 w = mul(p.xf, c); lo = V(tmin(lo.x, w.x), tmin(lo.y, w.y), tmin(lo.z, w.z)); hi = V(tmax(hi.x, w.x), tmax(hi.y, w.y), tmax(hi.z, w.z)); } }
    vec3 ext = hi - lo; float k = 1.0f / tmax(ext.x, tmax(ext.y, ext.z)); vec3 sh = V(-(lo.x + hi.x) * 0.5f, -lo.y, -(lo.z + hi.z) * 0.5f);
    for (Part& p : t.parts) { p.xf.t = (p.xf.t + sh) * k; p.xf.x = p.xf.x * k; p.xf.y = p.xf.y * k; p.xf.z = p.xf.z * k; }
    t.footR = tmax(ext.x, ext.z) * 0.5f * k; t.height = ext.y * k; t.hx = ext.x * 0.5f * k; t.hz = ext.z * 0.5f * k; g_types.push_back(t);
}

static void buildCatalog() {
    // ---- crumbs: under a few centimetres
    def("thumbtack", 0.012f, 0, S_POP, [] { C(0, 1.1f, 0, 1, 0.3f, 1, 1); C(0, 1.3f, 0, 0.5f, 0.3f, 0.5f, 1); K(0, 0.5f, 0, 0.12f, 1, 0.12f, GREY, 180); });
    def("button", 0.014f, 0, S_POP, [] { C(0, 0.1f, 0, 1, 0.2f, 1, 1); T(0, 0.2f, 0, 1, 0.6f, 1, 1); for (int i = 0; i < 4; i++) C((i & 1) * 0.3f - 0.15f, 0.22f, (i >> 1) * 0.3f - 0.15f, 0.12f, 0.05f, 0.12f, INK); });
    def("pea", 0.009f, 0, S_POP, [] { S(0, 0.5f, 0, 1, 1, 1, 0x7CD650); });
    def("jellybean", 0.018f, 0, S_POP, [] { S(0, 0.3f, 0, 1, 0.6f, 0.6f, 1, 0, 0, 10); });
    def("candy", 0.022f, 0, S_POP, [] { S(0, 0.5f, 0, 1, 1, 1, 1); K(-0.8f, 0.5f, 0, 0.7f, 0.6f, 0.7f, 2, 0, 0, -90); K(0.8f, 0.5f, 0, 0.7f, 0.6f, 0.7f, 2, 0, 0, 90); eyes(0.6f, 0.42f, 0.17f, 0.2f); });
    def("die", 0.016f, 0, S_POP, [] { B(0, 0.5f, 0, 1, 1, 1, WHITE); S(0, 1.0f, 0, 0.2f, 0.06f, 0.2f, INK); S(-0.25f, 1.0f, -0.25f, 0.2f, 0.06f, 0.2f, INK); S(0.25f, 1.0f, 0.25f, 0.2f, 0.06f, 0.2f, INK); S(0, 0.5f, 0.5f, 0.2f, 0.2f, 0.06f, 0xFF4060); S(0.5f, 0.75f, 0.25f, 0.06f, 0.2f, 0.2f, INK); S(0.5f, 0.25f, -0.25f, 0.06f, 0.2f, 0.2f, INK); });
    def("coin", 0.022f, 0, S_PLINK, [] { C(0, 0.06f, 0, 1, 0.12f, 1, GOLD); C(0, 0.1f, 0, 0.75f, 0.1f, 0.75f, 0xFFE27A); });
    def("eraser", 0.035f, 0, S_POP, [] { B(0, 0.25f, 0, 1, 0.5f, 0.6f, 0xFF9BC0); B(0.25f, 0.26f, 0, 0.5f, 0.54f, 0.64f, 0x5EC8FF); });
    def("strawberry", 0.04f, 0, S_POP, [] { S(0, 0.65f, 0, 1, 0.9f, 1, 0xFF4A5A); K(0, 0.25f, 0, 0.9f, 0.6f, 0.9f, 0xFF4A5A, 180); for (int i = 0; i < 5; i++) B(cosf(i * 1.256f) * 0.25f, 1.1f, sinf(i * 1.256f) * 0.25f, 0.4f, 0.06f, 0.15f, LEAF, 0, -i * 72.0f, 0); eyes(0.7f, 0.42f, 0.16f, 0.18f); });
    def("battery", 0.05f, 0, S_POP, [] { C(0, 0.25f, 0, 0.5f, 1.4f, 0.5f, 0x3A3A48, 0, 0, 90); C(0.3f, 0.25f, 0, 0.52f, 0.8f, 0.52f, 0xFFB030, 0, 0, 90); C(0.75f, 0.25f, 0, 0.18f, 0.1f, 0.18f, GREY, 0, 0, 90); });
    def("egg", 0.055f, 0, S_POP, [] { S(0, 0.6f, 0, 0.82f, 1.2f, 0.82f, 0xFFF4DC); eyes(0.75f, 0.36f, 0.14f, 0.14f); });
    def("mushroom", 0.06f, 0, S_POP, [] { C(0, 0.35f, 0, 0.4f, 0.7f, 0.4f, 0xFFF0D8); S(0, 0.75f, 0, 1, 0.65f, 1, 0xFF4A5A); S(0.25f, 0.98f, 0.1f, 0.18f, 0.12f, 0.18f, WHITE); S(-0.2f, 0.95f, -0.25f, 0.15f, 0.1f, 0.15f, WHITE); S(-0.1f, 0.9f, 0.35f, 0.14f, 0.1f, 0.14f, WHITE); eyes(0.4f, 0.21f, 0.09f, 0.12f); });
    def("sushi", 0.05f, 0, S_POP, [] { B(0, 0.25f, 0, 1, 0.5f, 0.55f, 0xFFFBF2); B(0, 0.6f, 0, 1.1f, 0.22f, 0.6f, 0xFF8A5C); B(0, 0.45f, 0, 0.25f, 0.62f, 0.6f, 0x24303A); });
    def("cupcake", 0.07f, 0, S_POP, [] { C(0, 0.3f, 0, 0.8f, 0.6f, 0.8f, 1); S(0, 0.7f, 0, 1, 0.6f, 1, 0xFFE8F0); S(0, 0.95f, 0, 0.7f, 0.45f, 0.7f, 2); S(0, 1.25f, 0, 0.25f, 0.25f, 0.25f, 0xFF2A40); eyes(0.42f, 0.4f, 0.14f, 0.14f); });
    def("rubber duck", 0.08f, F_BOB, S_QUACK, [] { S(0, 0.35f, 0, 1, 0.7f, 0.8f, 0xFFD83A); S(0.3f, 0.85f, 0, 0.55f, 0.55f, 0.55f, 0xFFD83A); B(0.65f, 0.8f, 0, 0.3f, 0.1f, 0.25f, 0xFF8A20); eye(0.45f, 0.95f, 0.2f, 0.14f); eye(0.45f, 0.95f, -0.2f, 0.14f); S(-0.5f, 0.5f, 0, 0.3f, 0.3f, 0.3f, 0xFFD83A); });
    def("teacup", 0.08f, 0, S_POP, [] { C(0, 0.05f, 0, 1.2f, 0.1f, 1.2f, WHITE); C(0, 0.45f, 0, 0.8f, 0.7f, 0.8f, WHITE); C(0, 0.78f, 0, 0.7f, 0.04f, 0.7f, 0x8A5030); T(0.48f, 0.45f, 0, 0.45f, 0.5f, 0.45f, WHITE, 90); B(0, 0.45f, 0.41f, 0.5f, 0.2f, 0.02f, 1); });
    def("apple", 0.08f, 0, S_POP, [] { S(0, 0.48f, 0, 1, 0.95f, 1, 0xFF3A4A); C(0, 1.0f, 0, 0.06f, 0.25f, 0.06f, WOOD); B(0.12f, 1.05f, 0, 0.25f, 0.04f, 0.14f, LEAF, 0, 0, 20); eyes(0.55f, 0.44f, 0.15f, 0.16f); });
    def("donut", 0.09f, 0, S_POP, [] { T(0, 0.15f, 0, 1, 1, 1, 0xE8A860); T(0, 0.22f, 0, 1.02f, 0.75f, 1.02f, 1); for (int i = 0; i < 8; i++) B(cosf(i * 0.8f) * 0.35f, 0.33f, sinf(i * 0.8f) * 0.35f, 0.1f, 0.03f, 0.03f, PALETTE[i % NPAL], 0, i * 40.0f, 0); });
    def("crayon", 0.09f, 0, S_POP, [] { C(0, 0.06f, 0, 0.12f, 0.8f, 0.12f, 1, 0, 0, 90); K(0.5f, 0.06f, 0, 0.12f, 0.2f, 0.12f, 1, 0, 0, -90); C(-0.05f, 0.06f, 0, 0.125f, 0.4f, 0.125f, WHITE, 0, 0, 90); });
    def("snail", 0.06f, F_WALK, S_POP, [] { B(0, 0.1f, 0, 1.3f, 0.2f, 0.35f, 0xB4E85A); S(-0.1f, 0.5f, 0, 0.75f, 0.75f, 0.45f, 1); T(-0.1f, 0.5f, 0, 0.55f, 0.55f, 0.6f, 2, 90); C(0.55f, 0.35f, 0.08f, 0.04f, 0.4f, 0.04f, 0xB4E85A, 0, 0, -20); C(0.55f, 0.35f, -0.08f, 0.04f, 0.4f, 0.04f, 0xB4E85A, 0, 0, -20); S(0.62f, 0.55f, 0.08f, 0.1f, 0.1f, 0.1f, INK); S(0.62f, 0.55f, -0.08f, 0.1f, 0.1f, 0.1f, INK); });
    def("frog", 0.1f, F_WALK | F_HOP, S_POP, [] { S(0, 0.35f, 0, 1, 0.65f, 0.9f, 0x5ED06A); eye(0.2f, 0.7f, 0.22f, 0.3f); eye(0.2f, 0.7f, -0.22f, 0.3f); S(0.15f, 0.1f, 0.4f, 0.5f, 0.2f, 0.3f, 0x4AB858); S(0.15f, 0.1f, -0.4f, 0.5f, 0.2f, 0.3f, 0x4AB858); B(0.45f, 0.35f, 0, 0.05f, 0.05f, 0.4f, 0xFF5A7A); });
    // ---- toys and snacks
    def("toy car", 0.13f, 0, S_POP, [] { B(0, 0.35f, 0, 2, 0.45f, 1, 1); B(-0.1f, 0.75f, 0, 1.1f, 0.4f, 0.9f, 2); B(0.47f, 0.75f, 0, 0.02f, 0.3f, 0.75f, 0xBDEBFF); wheel(0.6f, 0.2f, 0.5f, 0.22f, 0.2f); wheel(-0.6f, 0.2f, 0.5f, 0.22f, 0.2f); wheel(0.6f, 0.2f, -0.5f, 0.22f, 0.2f); wheel(-0.6f, 0.2f, -0.5f, 0.22f, 0.2f); eye(1.0f, 0.45f, 0.25f, 0.18f); eye(1.0f, 0.45f, -0.25f, 0.18f); });
    def("alarm clock", 0.15f, 0, S_PLINK, [] { C(0, 0.55f, 0, 1, 0.45f, 1, 1, 90); C(0, 0.55f, 0.24f, 0.8f, 0.02f, 0.8f, WHITE, 90); B(0.1f, 0.6f, 0.26f, 0.25f, 0.05f, 0.02f, INK, 0, 0, 30); B(0, 0.65f, 0.26f, 0.04f, 0.25f, 0.02f, INK); S(-0.3f, 1.08f, 0, 0.35f, 0.25f, 0.35f, GOLD); S(0.3f, 1.08f, 0, 0.35f, 0.25f, 0.35f, GOLD); C(-0.3f, 0.07f, 0, 0.08f, 0.15f, 0.08f, INK); C(0.3f, 0.07f, 0, 0.08f, 0.15f, 0.08f, INK); });
    def("book", 0.22f, 0, S_POP, [] { B(0, 0.12f, 0, 0.75f, 0.24f, 1, 1); B(0.02f, 0.12f, 0, 0.73f, 0.2f, 0.97f, 0xFFF8E8); B(-0.37f, 0.12f, 0, 0.04f, 0.25f, 1, 2); });
    def("potted cactus", 0.22f, 0, S_POP, [] { C(0, 0.2f, 0, 0.6f, 0.4f, 0.6f, 0xE07A4A); C(0, 0.42f, 0, 0.66f, 0.08f, 0.66f, 0xE8885A); S(0, 0.95f, 0, 0.35f, 1.1f, 0.35f, 0x4CC06A); S(0.28f, 1.0f, 0, 0.18f, 0.4f, 0.18f, 0x4CC06A); S(-0.26f, 1.15f, 0, 0.18f, 0.35f, 0.18f, 0x4CC06A); S(0, 1.53f, 0, 0.15f, 0.15f, 0.15f, 0xFF6FA8); eyes(1.0f, 0.17f, 0.08f, 0.1f); });
    def("sneaker", 0.28f, 0, S_THUD, [] { B(0, 0.08f, 0, 1, 0.16f, 0.38f, WHITE); B(-0.1f, 0.32f, 0, 0.75f, 0.35f, 0.36f, 1); S(0.3f, 0.22f, 0, 0.45f, 0.3f, 0.36f, 1); B(-0.35f, 0.55f, 0, 0.25f, 0.3f, 0.34f, 2); for (int i = 0; i < 3; i++) B(0.05f + i * 0.1f, 0.48f - i * 0.05f, 0, 0.03f, 0.02f, 0.3f, WHITE, 0, 0, -30); });
    def("cake", 0.3f, 0, S_POP, [] { C(0, 0.2f, 0, 1, 0.4f, 1, 0xFFE0EC); C(0, 0.42f, 0, 1.02f, 0.06f, 1.02f, 1); C(0, 0.6f, 0, 0.7f, 0.3f, 0.7f, 0xFFE0EC); C(0, 0.77f, 0, 0.72f, 0.05f, 0.72f, 2); for (int i = 0; i < 3; i++) { C(-0.15f + i * 0.15f, 0.92f, 0, 0.05f, 0.25f, 0.05f, PALETTE[i * 3]); S(-0.15f + i * 0.15f, 1.08f, 0, 0.05f, 0.08f, 0.05f, 0xFFC020); } eyes(0.25f, 0.5f, 0.2f, 0.14f); });
    def("teddy bear", 0.35f, F_BOB, S_POP, [] { S(0, 0.35f, 0, 0.7f, 0.75f, 0.6f, 0xC08850); S(0, 0.95f, 0, 0.6f, 0.55f, 0.55f, 0xC08850); S(-0.24f, 1.2f, 0, 0.2f, 0.2f, 0.12f, 0xC08850); S(0.24f, 1.2f, 0, 0.2f, 0.2f, 0.12f, 0xC08850); S(0, 0.9f, 0.25f, 0.22f, 0.16f, 0.15f, 0xF0D0A8); S(0, 0.95f, 0.33f, 0.07f, 0.05f, 0.05f, INK); eyes(1.03f, 0.24f, 0.1f, 0.08f); S(-0.4f, 0.45f, 0.05f, 0.22f, 0.4f, 0.22f, 0xC08850, 0, 0, 30); S(0.4f, 0.45f, 0.05f, 0.22f, 0.4f, 0.22f, 0xC08850, 0, 0, -30); S(-0.2f, 0.08f, 0.15f, 0.25f, 0.18f, 0.35f, 0xC08850); S(0.2f, 0.08f, 0.15f, 0.25f, 0.18f, 0.35f, 0xC08850); B(0, 0.7f, 0.2f, 0.3f, 0.08f, 0.1f, 1); });
    def("fishbowl", 0.3f, 0, S_POP, [] { S(0, 0.5f, 0, 1, 1, 1, 0xAEE6FF); C(0, 0.98f, 0, 0.5f, 0.06f, 0.5f, 0xD8F4FF); S(0.08f, 0.45f, 0.5f, 0.3f, 0.2f, 0.06f, 0xFF8A20); K(-0.12f, 0.45f, 0.5f, 0.15f, 0.15f, 0.04f, 0xFF8A20, 0, 0, 90); });
    def("cat", 0.45f, F_WALK, S_MEOW, [] { S(0, 0.4f, 0, 1, 0.5f, 0.45f, 1); S(0.55f, 0.75f, 0, 0.45f, 0.42f, 0.42f, 1); K(0.55f, 1.0f, 0.12f, 0.14f, 0.2f, 0.1f, 1); K(0.55f, 1.0f, -0.12f, 0.14f, 0.2f, 0.1f, 1); eye(0.75f, 0.8f, 0.1f, 0.1f); eye(0.75f, 0.8f, -0.1f, 0.1f); S(0.78f, 0.7f, 0, 0.05f, 0.04f, 0.05f, 0xFF7FA0); for (int i = 0; i < 4; i++) C((i & 1) ? 0.3f : -0.3f, 0.12f, (i & 2) ? 0.12f : -0.12f, 0.12f, 0.25f, 0.12f, 1); C(-0.6f, 0.65f, 0, 0.07f, 0.6f, 0.07f, 1, 0, 0, 30); });
    def("dog", 0.65f, F_WALK, S_YELP, [] { B(0, 0.5f, 0, 1, 0.4f, 0.4f, 1); S(0.6f, 0.75f, 0, 0.45f, 0.4f, 0.4f, 1); S(0.85f, 0.68f, 0, 0.25f, 0.18f, 0.2f, 1); S(0.97f, 0.72f, 0, 0.08f, 0.07f, 0.08f, INK); S(0.55f, 0.75f, 0.22f, 0.12f, 0.35f, 0.06f, 2, 0, 0, -20); S(0.55f, 0.75f, -0.22f, 0.12f, 0.35f, 0.06f, 2, 0, 0, -20); eye(0.75f, 0.85f, 0.1f, 0.1f); eye(0.75f, 0.85f, -0.1f, 0.1f); for (int i = 0; i < 4; i++) C((i & 1) ? 0.35f : -0.35f, 0.17f, (i & 2) ? 0.13f : -0.13f, 0.13f, 0.35f, 0.13f, 1); C(-0.55f, 0.75f, 0, 0.06f, 0.35f, 0.06f, 1, 0, 0, 40); B(0.45f, 0.6f, 0, 0.06f, 0.3f, 0.42f, 0xFF3A4A); });
    def("traffic cone", 0.7f, 0, S_THUD, [] { B(0, 0.04f, 0, 0.6f, 0.08f, 0.6f, 0xFF7A20); K(0, 0.55f, 0, 0.45f, 1, 0.45f, 0xFF7A20); C(0, 0.55f, 0, 0.27f, 0.13f, 0.27f, WHITE); eyes(0.7f, 0.12f, 0.06f, 0.07f); });
    def("fire hydrant", 0.8f, 0, S_THUD, [] { C(0, 0.05f, 0, 0.6f, 0.1f, 0.6f, 0xFF3A3A); C(0, 0.4f, 0, 0.42f, 0.7f, 0.42f, 0xFF3A3A); S(0, 0.78f, 0, 0.44f, 0.35f, 0.44f, 0xFF3A3A); C(0, 0.98f, 0, 0.1f, 0.1f, 0.1f, GOLD); C(0.25f, 0.5f, 0, 0.16f, 0.2f, 0.16f, GOLD, 0, 0, 90); C(-0.25f, 0.5f, 0, 0.16f, 0.2f, 0.16f, GOLD, 0, 0, 90); eyes(0.68f, 0.2f, 0.08f, 0.09f); });
    def("chair", 0.9f, 0, S_THUD, [] { B(0, 0.45f, 0, 0.5f, 0.07f, 0.5f, 1); for (int i = 0; i < 4; i++) B((i & 1) ? 0.21f : -0.21f, 0.22f, (i & 2) ? 0.21f : -0.21f, 0.05f, 0.45f, 0.05f, WOOD); B(-0.23f, 0.75f, 0, 0.05f, 0.55f, 0.5f, 1); });
    def("trash can", 0.95f, 0, S_THUD, [] { C(0, 0.4f, 0, 0.55f, 0.8f, 0.55f, 0x8FA0B0); C(0, 0.83f, 0, 0.6f, 0.07f, 0.6f, 0x7A8A9A); B(0, 0.9f, 0, 0.2f, 0.05f, 0.06f, 0x7A8A9A); eyes(0.6f, 0.27f, 0.09f, 0.11f); B(0, 0.4f, 0.28f, 0.2f, 0.04f, 0.01f, INK); });
    def("mailbox", 1.2f, 0, S_THUD, [] { B(0, 0.45f, 0, 0.08f, 0.9f, 0.08f, WOOD); B(0, 1.0f, 0, 0.55f, 0.22f, 0.25f, 1); C(0, 1.1f, 0, 0.25f, 0.55f, 0.25f, 1, 0, 0, 90); B(0.1f, 1.25f, 0.14f, 0.04f, 0.2f, 0.02f, 0xFF3A3A); eye(0.28f, 1.07f, 0.06f, 0.07f); eye(0.28f, 1.07f, -0.06f, 0.07f); });
    def("sheep", 1.2f, F_WALK, S_MOO, [] { for (int i = 0; i < 7; i++) S(cosf(i * 0.9f) * 0.25f, 0.6f + (i & 1) * 0.12f, sinf(i * 0.9f) * 0.15f, 0.5f, 0.45f, 0.45f, WHITE); S(0.5f, 0.75f, 0, 0.3f, 0.35f, 0.28f, 0x332838); eye(0.6f, 0.82f, 0.07f, 0.08f); eye(0.6f, 0.82f, -0.07f, 0.08f); for (int i = 0; i < 4; i++) C((i & 1) ? 0.25f : -0.25f, 0.18f, (i & 2) ? 0.12f : -0.12f, 0.08f, 0.36f, 0.08f, 0x332838); });
    def("person", 1.7f, F_WALK | F_FACEZ, S_YELP, [] { C(-0.06f, 0.25f, 0, 0.1f, 0.5f, 0.1f, 2); C(0.06f, 0.25f, 0, 0.1f, 0.5f, 0.1f, 2); B(0, 0.68f, 0, 0.3f, 0.42f, 0.18f, 1); S(0, 1.02f, 0, 0.26f, 0.28f, 0.26f, SKIN); S(0, 1.12f, -0.02f, 0.27f, 0.14f, 0.27f, 3); eyes(1.05f, 0.11f, 0.05f, 0.06f); C(-0.2f, 0.7f, 0, 0.07f, 0.4f, 0.07f, SKIN, 0, 0, -20); C(0.2f, 0.7f, 0, 0.07f, 0.4f, 0.07f, SKIN, 0, 0, 20); });
    def("bicycle", 1.7f, 0, S_PLINK, [] { T(-0.5f, 0.32f, 0, 0.8f, 0.4f, 0.8f, INK, 90); T(0.5f, 0.32f, 0, 0.8f, 0.4f, 0.8f, INK, 90); B(0, 0.5f, 0, 0.8f, 0.05f, 0.05f, 1, 0, 0, -20); B(-0.2f, 0.5f, 0, 0.05f, 0.45f, 0.05f, 1, 0, 0, 20); B(0.4f, 0.55f, 0, 0.05f, 0.5f, 0.05f, 1, 0, 0, -20); B(-0.25f, 0.75f, 0, 0.22f, 0.05f, 0.1f, INK); B(0.45f, 0.82f, 0, 0.04f, 0.04f, 0.4f, GREY); });
    def("cow", 2.3f, F_WALK, S_MOO, [] { B(0, 0.75f, 0, 1.3f, 0.6f, 0.6f, WHITE); S(-0.2f, 0.95f, 0.3f, 0.4f, 0.3f, 0.05f, INK); S(0.3f, 0.7f, -0.3f, 0.35f, 0.25f, 0.05f, INK); B(0.8f, 0.95f, 0, 0.4f, 0.4f, 0.4f, WHITE); B(1.02f, 0.85f, 0, 0.12f, 0.22f, 0.36f, 0xFFB0C0); K(0.75f, 1.22f, 0.15f, 0.06f, 0.15f, 0.06f, 0xFFF0C0); K(0.75f, 1.22f, -0.15f, 0.06f, 0.15f, 0.06f, 0xFFF0C0); eye(0.95f, 1.05f, 0.1f, 0.1f); eye(0.95f, 1.05f, -0.1f, 0.1f); for (int i = 0; i < 4; i++) C((i & 1) ? 0.45f : -0.45f, 0.24f, (i & 2) ? 0.2f : -0.2f, 0.14f, 0.5f, 0.14f, WHITE); S(0.1f, 0.42f, 0, 0.3f, 0.15f, 0.25f, 0xFFB0C0); });
    // ---- the street
    def("car", 4.2f, 0, S_THUD, [] { B(0, 0.55f, 0, 4, 0.7f, 1.8f, 1); B(-0.3f, 1.15f, 0, 2.2f, 0.6f, 1.6f, 1); B(0.82f, 1.12f, 0, 0.05f, 0.5f, 1.5f, 0xBDEBFF); B(-1.42f, 1.12f, 0, 0.05f, 0.5f, 1.5f, 0xBDEBFF); for (int i = 0; i < 4; i++) wheel((i & 1) ? 1.3f : -1.3f, 0.35f, (i & 2) ? 0.85f : -0.85f, 0.38f, 0.3f); eye(2.0f, 0.65f, 0.55f, 0.32f); eye(2.0f, 0.65f, -0.55f, 0.32f); B(2.0f, 0.4f, 0, 0.05f, 0.1f, 1.0f, GREY); });
    def("tree", 7, F_BOB, S_THUD, [] { C(0, 1.5f, 0, 0.6f, 3, 0.6f, WOOD); S(0, 3.8f, 0, 3.2f, 2.8f, 3.2f, LEAF); S(0.8f, 4.9f, 0.3f, 2.2f, 2, 2.2f, 0x6EE07A); S(-0.7f, 4.6f, -0.5f, 2, 1.8f, 2, 0x4CC060); S(0.9f, 3.9f, 1.0f, 0.3f, 0.3f, 0.3f, 0xFF3A4A); S(-0.8f, 3.4f, 1.2f, 0.3f, 0.3f, 0.3f, 0xFF3A4A); });
    def("house", 9, 0, S_THUD, [] { B(0, 2, 0, 6, 4, 5, 1); B(0, 4.9f, 1.25f, 6.6f, 0.3f, 3.4f, 2, -35); B(0, 4.9f, -1.25f, 6.6f, 0.3f, 3.4f, 2, 35); B(0, 4.6f, 0, 5.9f, 1.8f, 0.05f, 1); B(0, 4.6f, 0, 0.05f, 1, 1, 1); B(1.6f, 4.8f, -1.2f, 0.7f, 2, 0.7f, 0xC05040); B(0, 1, 2.52f, 1.1f, 2, 0.05f, WOOD); S(0.35f, 1, 2.55f, 0.12f, 0.12f, 0.12f, GOLD); B(-1.9f, 2.5f, 2.52f, 1.2f, 1.2f, 0.05f, 0xBDEBFF); B(1.9f, 2.5f, 2.52f, 1.2f, 1.2f, 0.05f, 0xBDEBFF); S(-1.9f, 2.4f, 2.6f, 0.4f, 0.4f, 0.1f, INK); S(1.9f, 2.4f, 2.6f, 0.4f, 0.4f, 0.1f, INK); });
    def("bus", 11, 0, S_THUD, [] { B(0, 1.8f, 0, 11, 2.8f, 2.5f, 0xFFC830); B(0, 2.3f, 1.26f, 9.5f, 1, 0.05f, 0xBDEBFF); B(0, 2.3f, -1.26f, 9.5f, 1, 0.05f, 0xBDEBFF); B(5.52f, 2.3f, 0, 0.05f, 1.1f, 2.2f, 0xBDEBFF); B(0, 1.2f, 0, 11.05f, 0.2f, 2.55f, INK); for (int i = 0; i < 4; i++) wheel((i & 1) ? 3.5f : -3.5f, 0.55f, (i & 2) ? 1.2f : -1.2f, 0.55f, 0.4f); eye(5.55f, 1.4f, 0.8f, 0.45f); eye(5.55f, 1.4f, -0.8f, 0.45f); });
    def("windmill", 16, F_SPIN, S_THUD, [] { K(0, 5, 0, 5, 10, 5, 0xFFF0E0); K(0, 10.8f, 0, 3.4f, 2, 3.4f, 0xE05050); B(0, 1, 2.2f, 1.2f, 2, 0.2f, WOOD); for (int i = 0; i < 4; i++) B(cosf(i * 1.5708f) * 3, 8.5f + sinf(i * 1.5708f) * 3, 2.6f, 6, 1.1f, 0.1f, 0xFFE8C8, 0, 0, i * 90.0f); eyes(6.0f, 1.7f, 0.6f, 0.6f); });
    def("lighthouse", 35, 0, S_THUD, [] { for (int i = 0; i < 5; i++) C(0, 3 + i * 6, 0, 8 - i * 0.6f, 6, 8 - i * 0.6f, (i & 1) ? WHITE : 0xFF3A4A); C(0, 31.5f, 0, 4.2f, 3, 4.2f, 0xFFF4A0); K(0, 34.5f, 0, 5, 3, 5, 0xFF3A4A); eyes(31.5f, 2.0f, 0.8f, 0.9f); });
    def("ferris wheel", 45, F_SPIN, S_THUD, [] { T(0, 23, 0, 40, 4, 40, 1, 90); for (int i = 0; i < 6; i++) B(0, 23, 0, 0.6f, 38, 0.6f, WHITE, 0, 0, i * 30.0f); for (int i = 0; i < 8; i++) B(cosf(i * 0.785f) * 14, 23 + sinf(i * 0.785f) * 14, 0, 2.5f, 2.5f, 2.5f, PALETTE[i % NPAL]); B(-4, 10, 0, 1, 22, 1, GREY, 0, 0, -20); B(4, 10, 0, 1, 22, 1, GREY, 0, 0, 20); S(0, 23, 1, 3, 3, 3, GOLD); });
    def("rocket", 60, 0, S_THUD, [] { C(0, 20, 0, 9, 30, 9, WHITE); K(0, 42, 0, 9, 14, 9, 0xFF3A4A); for (int i = 0; i < 4; i++) B(cosf(i * 1.5708f) * 5, 7, sinf(i * 1.5708f) * 5, 1, 12, 6, 0xFF3A4A, 0, -i * 90.0f, 0); C(0, 28, 4.4f, 4, 0.5f, 4, 0x5EC8FF, 90); eyes(20, 4.5f, 2, 2.2f); C(0, 4, 0, 6, 2, 6, GREY); });
    def("tower block", 90, 0, S_THUD, [] { B(0, 45, 0, 30, 90, 30, 1); for (int i = 0; i < 12; i++) { B(0, 8 + i * 7, 15.1f, 26, 3, 0.3f, 0xBDEBFF); B(15.1f, 8 + i * 7, 0, 0.3f, 3, 26, 0xBDEBFF); } B(0, 91, 0, 8, 2, 8, GREY); eyes(70, 6, 15.4f, 5); });
    def("castle", 120, 0, S_THUD, [] { B(0, 15, 0, 80, 30, 60, 0xD8C8E8); for (int i = 0; i < 4; i++) { float x = (i & 1) ? 40 : -40, z = (i & 2) ? 30 : -30; C(x, 25, z, 16, 50, 16, 0xE8D8F8); K(x, 58, z, 20, 16, 20, 1); } B(0, 12, 30.5f, 16, 24, 1, WOOD); C(0, 40, 0, 20, 40, 20, 0xE8D8F8); K(0, 70, 0, 26, 20, 26, 2); eyes(42, 12, 10.5f, 4); });
    // ---- landscape
    def("hill", 400, 0, S_THUD, [] { S(0, 0, 0, 10, 5, 10, LEAF); S(2, 2.2f, 2, 0.6f, 0.9f, 0.6f, 0x4CC060); S(-2, 2.1f, 1, 0.5f, 0.8f, 0.5f, 0x4CC060); eyes(2.8f, 3.2f, 0.9f, 1.0f); });
    def("cloud", 300, F_FLOAT | F_BOB, S_WHOOSH, [] { S(0, 2, 0, 6, 3.5f, 4, WHITE); S(-2.5f, 1.6f, 0, 3.5f, 2.6f, 3.2f, WHITE); S(2.6f, 1.7f, 0, 3.8f, 2.8f, 3.4f, WHITE); S(1, 3, 0, 3, 2.6f, 3, WHITE); eyes(2.2f, 1.9f, 0.7f, 0.7f); S(0, 1.4f, 2.1f, 0.6f, 0.3f, 0.1f, 0xFF9BC0); });
    def("mountain", 2000, 0, S_THUD, [] { K(0, 5, 0, 14, 10, 14, 0x9A8AC0); K(0, 8.6f, 0, 4.4f, 2.8f, 4.4f, WHITE); K(5, 3, 3, 8, 6, 8, 0x8A7AB0); eyes(4.5f, 3.2f, 0.9f, 1.0f); });
    def("volcano", 3000, 0, S_THUD, [] { K(0, 4, 0, 16, 8, 16, 0x8A5A48); C(0, 7.6f, 0, 6, 0.6f, 6, 0xFF5A20); S(0, 8.3f, 0, 3, 1.5f, 3, 0xFFB020); eyes(4, 4.2f, 1.2f, 1.3f); });
    // ---- way up there
    def("moon", 3.4e6f, F_FLOAT | F_SPIN, S_THUD, [] { S(0, 0.5f, 0, 1, 1, 1, 0xE8E8F0); S(0.2f, 0.7f, 0.42f, 0.18f, 0.18f, 0.05f, 0xC8C8D8); S(-0.25f, 0.3f, 0.43f, 0.12f, 0.12f, 0.05f, 0xC8C8D8); eyes(0.55f, 0.45f, 0.13f, 0.15f); });
    def("planet", 1.2e7f, F_FLOAT | F_SPIN, S_THUD, [] { S(0, 0.5f, 0, 1, 1, 1, 1); T(0, 0.5f, 0, 1.9f, 0.2f, 1.9f, 2, 15); eyes(0.55f, 0.45f, 0.13f, 0.15f); });
    def("sun", 1.4e9f, F_FLOAT | F_SPIN, S_THUD, [] { S(0, 0.5f, 0, 1, 1, 1, 0xFFD040); for (int i = 0; i < 8; i++) K(cosf(i * 0.785f) * 0.62f, 0.5f + sinf(i * 0.785f) * 0.62f, 0, 0.2f, 0.3f, 0.2f, 0xFFA020, 0, 0, i * 45.0f - 90); eyes(0.6f, 0.45f, 0.14f, 0.16f); B(0, 0.32f, 0.48f, 0.3f, 0.05f, 0.02f, INK); });
    def("galaxy", 9e20f, F_FLOAT | F_SPIN, S_THUD, [] { S(0, 0.5f, 0, 0.3f, 0.3f, 0.3f, 0xFFF0C0); T(0, 0.5f, 0, 1, 0.2f, 1, 1); T(0, 0.5f, 0, 0.6f, 0.25f, 0.6f, 2); eyes(0.56f, 0.13f, 0.05f, 0.06f); });
    // collision boxes narrow toward the top for pointy and round things
    struct TP { const char* n; float t; }; static const TP tps[] = { {"traffic cone", 0.3f}, {"mountain", 0.15f}, {"volcano", 0.3f}, {"windmill", 0.45f}, {"lighthouse", 0.6f}, {"hill", 0.45f},
        {"cloud", 0.6f}, {"moon", 0.5f}, {"planet", 0.5f}, {"sun", 0.5f}, {"tree", 0.85f}, {"castle", 0.8f}, {"rocket", 0.6f}, {"cake", 0.75f}, {"sheep", 0.8f} };
    for (ObjType& t : g_types) for (const TP& p : tps) if (!strcmp(t.name, p.n)) t.taper = p.t;
}
