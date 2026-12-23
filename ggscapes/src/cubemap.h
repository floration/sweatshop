// cubemap.h - six square pictures that close around one point. Sides come in the order every engine uses (+x -x +y -y +z -z), each the way
// Direct3D, Vulkan and OpenGL sample it: look up a direction of the world and you get what lies in that direction.
#pragma once
#include "render.h"
#include "export.h"

enum { CUBE_SIDES, CUBE_CROSS, CUBE_DDS };
struct Cube {
    int n = 0;
    std::vector<float> light[6]; // linear, r g b
    std::vector<u8> px[6];       // as it looks on screen
};
static const char* const CUBE_SIDE[6] = { "px", "nx", "py", "ny", "pz", "nz" };
static vec3 cubeDir(int side, float a, float b) { // a: -1 left to 1 right, b: -1 bottom to 1 top
    return side == 0 ? V(1, b, -a) : side == 1 ? V(-1, b, a) : side == 2 ? V(a, 1, -b) : side == 3 ? V(a, -1, b) : side == 4 ? V(a, b, 1) : V(-a, b, -1);
}
static void cubeAt(vec3 d, int& side, float& a, float& b) { // the other way round, as a graphics card does it
    vec3 m = V(fabsf(d.x), fabsf(d.y), fabsf(d.z));
    if (m.x >= m.y && m.x >= m.z) side = d.x > 0 ? 0 : 1, a = (d.x > 0 ? -d.z : d.z) / m.x, b = d.y / m.x;
    else if (m.y >= m.z) side = d.y > 0 ? 2 : 3, a = d.x / m.y, b = (d.y > 0 ? -d.z : d.z) / m.y;
    else side = d.z > 0 ? 4 : 5, a = (d.z > 0 ? d.x : -d.x) / m.z, b = d.y / m.z;
}
// The camera for one side. Sides are mirror images of what a camera sees, so cubeTake turns them round.
static void cubeView(ViewDesc& v, int side) {
    v.f = cubeDir(side, 0, 0);
    v.u = cubeDir(side, 0, 1) - v.f;
    v.r = cross(v.f, v.u);
    v.tx = v.ty = 1;
    v.round = true;
}
// From a picture twice as large. bent: very bright values still have to be fitted into what a screen can show.
static void cubeTake(Cube& c, int side, const u16* p, bool bent) {
    static std::vector<float> lin, show[2];
    if (lin.empty()) {
        lin.resize(65536);
        show[0].resize(65536);
        show[1].resize(65536);
        for (int i = 0; i < 65536; i++) {
            float x = i & 0x8000 ? 0 : fromHalf((u16)i), y = x > .8f ? .8f + .2f * (1 - expf(-(x - .8f) / .2f)) : x;
            lin[i] = powf(x, 2.2f);
            show[0][i] = tmin(x, 1.0f);
            show[1][i] = tmin(y, 1.0f);
        }
    }
    const std::vector<float>& sh = show[bent ? 1 : 0];
    int n = c.n, w = n * 2;
    c.light[side].resize((size_t)n * n * 3);
    c.px[side].resize((size_t)n * n * 3);
    for (int y = 0; y < n; y++)
        for (int x = 0; x < n; x++) {
            const u16* q = p + ((size_t)y * 2 * w + (n - 1 - x) * 2) * 4;
            size_t o = ((size_t)y * n + x) * 3;
            for (int k = 0; k < 3; k++) {
                u16 h[4] = { q[k], q[k + 4], q[k + w * 4], q[k + w * 4 + 4] };
                float l = 0, s = 0;
                for (u16 i : h) l += lin[i] * .25f, s += sh[i] * .25f;
                c.light[side][o + k] = l;
                c.px[side][o + k] = (u8)(clampf(s * (1 + .10f * s), 0, 1) * 255 + .5f); // post.frag does the same
            }
        }
}
// East for west: what engines want that turn x round themselves. Signs on the sides can be read then.
static void cubeFlip(Cube& c) {
    std::swap(c.light[0], c.light[1]);
    std::swap(c.px[0], c.px[1]);
    for (int s = 0; s < 6; s++)
        for (int y = 0; y < c.n; y++)
            for (int x = 0; x < c.n / 2; x++)
                for (int k = 0; k < 3; k++) {
                    size_t a = ((size_t)y * c.n + x) * 3 + k, b = ((size_t)y * c.n + c.n - 1 - x) * 3 + k;
                    std::swap(c.light[s][a], c.light[s][b]);
                    std::swap(c.px[s][a], c.px[s][b]);
                }
}
static bool saveCubeSides(const std::string& stem, const Cube& c) {
    bool ok = true;
    for (int i = 0; i < 6 && ok; i++) ok = savePng(stem + "_" + CUBE_SIDE[i] + ".png", c.n, c.n, 3, 8, c.px[i].data(), c.n * 3);
    return ok;
}
// Unfolded: up on top, then -x +z +x -z in a row, down at the bottom.
static std::vector<u8> cubeCross(const Cube& c) {
    static const int X[6] = { 2, 0, 1, 1, 1, 3 }, Y[6] = { 1, 1, 0, 2, 1, 1 };
    size_t n = c.n, row = n * 3;
    std::vector<u8> o(n * n * 12 * 3, 0);
    for (int i = 0; i < 6; i++)
        for (size_t y = 0; y < n; y++) memcpy(&o[(Y[i] * n + y) * row * 4 + X[i] * row], &c.px[i][y * row], row);
    return o;
}
// One file with all six sides and their smaller copies, 16-bit floats, linear light.
static std::vector<u8> cubeDds(const Cube& c) {
    std::vector<u8> o;
    auto le = [&](u32 v) {
        for (int i = 0; i < 4; i++) o.push_back((u8)(v >> i * 8));
    };
    int mips = 1;
    while (c.n >> mips) mips++;
    le(0x20534444);
    u32 head[31] = { 124, 0x2100F, (u32)c.n, (u32)c.n, (u32)c.n * 8, 0, (u32)mips };
    head[18] = 32;         // a pixel format that says: see the second header
    head[19] = 4;
    head[20] = 0x30315844;
    head[26] = 0x401008;   // texture, mips
    head[27] = 0xFE00;     // cube, all six sides
    for (u32 v : head) le(v);
    le(10);                // R16G16B16A16_FLOAT
    le(3);
    le(4);
    le(1);
    le(0);
    for (int s = 0; s < 6; s++) {
        std::vector<float> a = c.light[s], b;
        for (int n = c.n; n; n /= 2) {
            for (size_t i = 0; i < (size_t)n * n; i++)
                for (int k = 0; k < 4; k++) {
                    u16 h = k < 3 ? toHalf(a[i * 3 + k]) : 0x3c00;
                    o.push_back((u8)h);
                    o.push_back((u8)(h >> 8));
                }
            int m = n / 2;
            b.resize((size_t)m * m * 3);
            for (int y = 0; y < m; y++)
                for (int x = 0; x < m; x++)
                    for (int k = 0; k < 3; k++) {
                        size_t q = ((size_t)y * 2 * n + x * 2) * 3 + k, r = q + (size_t)n * 3;
                        b[((size_t)y * m + x) * 3 + k] = (a[q] + a[q + 3] + a[r] + a[r + 3]) * .25f;
                    }
            a.swap(b);
        }
    }
    return o;
}
