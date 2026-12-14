// world.h - the hollow: terrain height (mirrored exactly in scene.frag), trees, stations, hut, collision
#pragma once
#include "base.h"

static const float HUT_X = 14.0f, HUT_Z = -88.0f;          // hut centre (south slope); door faces north into the hollow
static const float HUT_HX = 2.6f, HUT_HZ = 3.0f, HUT_H = 2.5f, WALL = 0.35f, DOOR_HW = 0.55f;
static const float TREE_CELL = 9.0f;

// raw terrain without the hut pad. depth = metres the floor lies below the rim.
static float terrainRaw(float x, float z, float depth) {
    float r = len2(x, z);
    float bowl = 1.0f - smooth01(30.0f, 135.0f, r);
    float h = -depth * bowl;
    h += (vnoise(x / 23.0f, z / 23.0f) - 0.5f) * 3.2f + (vnoise(x / 7.1f, z / 7.1f) - 0.5f) * 0.7f;
    float zs = 12.0f * sinf(x / 37.0f) - 6.0f, dz = z - zs;
    float smask = smooth01(64.0f, 46.0f, r);
    h -= 1.3f * expf(-dz * dz / 5.0f) * smask;
    return h;
}
static float hutPad(float x, float z) {
    float dx = fabsf(x - HUT_X) - (HUT_HX + 1.0f), dz = fabsf(z - HUT_Z) - (HUT_HZ + 1.0f);
    float d = fmaxf(dx, dz);
    return smooth01(4.0f, 0.0f, d);
}
static float terrain(float x, float z, float depth) {
    float h = terrainRaw(x, z, depth);
    float m = hutPad(x, z);
    if (m > 0) h = lerpf(h, terrainRaw(HUT_X, HUT_Z, depth) - 0.05f, m);
    return h;
}
static float streamZ(float x) { return 12.0f * sinf(x / 37.0f) - 6.0f; }

// trees: one per 9 m cell at most; identical formula in the shader
struct Tree { bool on; float x, z, r, h; };
static float treeDensity(float x, float z) {
    float r = len2(x, z);
    float d = smooth01(62.0f, 84.0f, r) * 0.75f;
    d *= 1.0f - smooth01(165.0f, 195.0f, r) * 0.8f;
    d *= smooth01(0.25f, 0.65f, vnoise(x / 38.0f, z / 38.0f)) * 1.3f;
    if (fabsf(x) < 6.0f && z > 55.0f) d = 0;                    // the north path
    if (fabsf(x - HUT_X) < 9.0f && fabsf(z - HUT_Z) < 9.0f) d = 0;  // around the hut
    return d;
}
static Tree treeAt(int ix, int iz) {
    Tree t; t.on = false;
    float jx = hash2(ix * 7 + 3, iz * 13 + 5), jz = hash2(ix * 11 + 1, iz * 5 + 9), e = hash2(ix * 3 + 17, iz * 19 + 2);
    t.x = (ix + 0.5f + (jx - 0.5f) * 0.6f) * TREE_CELL; t.z = (iz + 0.5f + (jz - 0.5f) * 0.6f) * TREE_CELL;
    t.r = 0.15f + 0.16f * jx; t.h = 5.0f + 7.0f * jz;
    t.on = e < treeDensity(t.x, t.z);
    return t;
}

struct Station { const char* name; float x, z; };
static const Station STATIONS[5] = {
    { "S1", -38.0f, 22.0f }, { "S2", 34.0f, 40.0f }, { "S3", 28.0f, -32.0f }, { "S4", -52.0f, -26.0f }, { "S5", 58.0f, 2.0f }
};
static const float POLE_H = 2.2f;

// collision: pushes (x,z) out of trees, cairns, hut walls. r = body radius.
struct Box2 { float x0, z0, x1, z1; };
static void hutWalls(Box2* b, int& n) {
    n = 0;
    float x0 = HUT_X - HUT_HX, x1 = HUT_X + HUT_HX, z0 = HUT_Z - HUT_HZ, z1 = HUT_Z + HUT_HZ;
    b[n++] = { x0, z0, x1, z0 + WALL };                 // south
    b[n++] = { x0, z0, x0 + WALL, z1 };                 // west
    b[n++] = { x1 - WALL, z0, x1, z1 };                 // east
    b[n++] = { x0, z1 - WALL, HUT_X - DOOR_HW, z1 };    // north left of door
    b[n++] = { HUT_X + DOOR_HW, z1 - WALL, x1, z1 };    // north right of door
    b[n++] = { x0 + WALL, z0 + WALL, x0 + WALL + 1.0f, z0 + WALL + 2.0f };  // bed (south-west corner)
    b[n++] = { x1 - WALL - 0.9f, z0 + WALL + 0.3f, x1 - WALL, z0 + WALL + 1.6f }; // table (east)
}
static bool insideHut(float x, float z) { return fabsf(x - HUT_X) < HUT_HX - WALL && fabsf(z - HUT_Z) < HUT_HZ - WALL; }

static void collide(float& x, float& z, float r) {
    // trees
    int cx = (int)floorf(x / TREE_CELL), cz = (int)floorf(z / TREE_CELL);
    for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) {
        Tree t = treeAt(cx + i, cz + j); if (!t.on) continue;
        float dx = x - t.x, dz = z - t.z, d = len2(dx, dz), m = t.r + r;
        if (d < m && d > 1e-4f) { x = t.x + dx / d * m; z = t.z + dz / d * m; }
    }
    for (int s = 0; s < 5; s++) {
        float dx = x - STATIONS[s].x, dz = z - STATIONS[s].z, d = len2(dx, dz), m = 0.75f + r;
        if (d < m && d > 1e-4f) { x = STATIONS[s].x + dx / d * m; z = STATIONS[s].z + dz / d * m; }
    }
    Box2 b[8]; int n; hutWalls(b, n);
    for (int k = 0; k < n; k++) {
        float qx = clampf(x, b[k].x0, b[k].x1), qz = clampf(z, b[k].z0, b[k].z1);
        float dx = x - qx, dz = z - qz, d = len2(dx, dz);
        if (d < r) {
            if (d > 1e-4f) { x = qx + dx / d * r; z = qz + dz / d * r; }
            else { // centre inside box: push out along the shallowest axis
                float l = x - b[k].x0, rr = b[k].x1 - x, u = z - b[k].z0, dn = b[k].z1 - z, m = fminf(fminf(l, rr), fminf(u, dn));
                if (m == l) x = b[k].x0 - r; else if (m == rr) x = b[k].x1 + r; else if (m == u) z = b[k].z0 - r; else z = b[k].z1 + r;
            }
        }
    }
}
