// common.glsl - the volume, as every pass sees it.
// The piece is a signed distance field on a fine grid, kept in bricks of 8x8x8 cells. Only bricks the surface passes through take
// memory; the rest are one word in the page table that says "air" or "solid, of this material".
#extension GL_EXT_shader_16bit_storage : require
#extension GL_GOOGLE_include_directive : enable

const float BAND = 4.0;             // distances are kept up to this many cells from the surface
const uint SOLID = 0x80000000u, SLOT = 0x40000000u, FRESH = 0x20000000u, SMASK = 0x00ffffffu;
const float PI = 3.14159265;

struct Light { vec4 pos, u, v, em, n; };  // pos.w type; u.w gobo; v.w grid; em.w area; n.w spread
layout(std140, binding = 0) uniform Glob {
    vec4 org;            // corner of the grid in mm, w: size of a cell in mm
    ivec4 dim;           // size of the grid in bricks, w: number of slots
    vec4 camP, camR, camU, camF;
    vec4 lens, lens2;    // shift xy, tilt xy; blades, blade turn, distortion, squeeze
    vec4 img;            // width, height, frame number, samples so far
    vec4 amb0, amb1;     // light from above and from the horizon; w: floor style, backdrop distance
    vec4 floorC, back;   // floor color, gloss; backdrop: direction cos and sin, bend, wheel radius
    vec4 filt;           // polarizer strength, its angle, lights hidden from the lens, noise limit
    vec4 kiln;           // reduction 0..1, crazing 0..1, grain turn, seed
    ivec4 nl;            // number of lights, bounces, samples per frame, denoise passes
    vec4 post[8];
    Light L[8];
} U;
layout(std430, binding = 1) buffer B1 { uint page[]; };
layout(std430, binding = 2) buffer B2 { int16_t phi[]; };
layout(std430, binding = 3) buffer B3 { uint attA[]; };  // top coat: kind-dependent bytes 0..2, thickness in byte 3
layout(std430, binding = 4) buffer B4 { uint attB[]; };  // material 5 bits, coat kind 3 bits, moisture, peak heat, finish
layout(std430, binding = 5) buffer B5 { uint attC[]; };  // pigment layer: rgb, opacity
layout(std430, binding = 6) buffer B6 { int freeN; int overflow; int pad6a, pad6b; uint freeL[]; };
layout(std430, binding = 10) buffer B10 { uint occ[]; };  // is there anything here: 4x4x4 bricks, then 4x4x4 of those

layout(std430, binding = 11) buffer B11 { uint mask[]; }; // 8 bits a brick, one for each corner of it: filled, or come loose

ivec3 l1dim() { return (U.dim.xyz + 3) / 4; }
ivec3 l2dim() { return (l1dim() + 3) / 4; }
uint pageIdx(ivec3 b) { return uint(b.x + U.dim.x * (b.y + U.dim.y * b.z)); }
uint pageAt(ivec3 b) {
    b.y = max(b.y, 0); // the piece goes on "into" the table, so its underside is never a surface
    if (any(lessThan(b, ivec3(0))) || any(greaterThanEqual(b, U.dim.xyz))) return 0u;
    return page[pageIdx(b)];
}
uint cellIdx(ivec3 l) { return uint(l.x + l.y * 8 + l.z * 64); }
float phiV(ivec3 v) {
    v.y = max(v.y, 0); uint e = pageAt(v >> 3);
    if ((e & SLOT) != 0u) return float(int(phi[(e & SMASK) * 512u + cellIdx(v & 7)])) * (BAND / 32767.0);
    return e == 0u ? BAND : -BAND;
}
// Distance to the surface in cells, at a place given in cells
float sdf(vec3 g) {
    vec3 q = g - .5; ivec3 i = ivec3(floor(q)); vec3 f = q - vec3(i); float a, b, c, d, e, h, k, l; ivec3 m = i & 7;
    if (i.y >= 0 && all(lessThan(m, ivec3(7)))) {
        uint p = pageAt(i >> 3); if (p == 0u) return BAND; if ((p & SLOT) == 0u) return -BAND;
        uint o = (p & SMASK) * 512u + cellIdx(m);
        a = float(int(phi[o])); b = float(int(phi[o + 1u])); c = float(int(phi[o + 8u])); d = float(int(phi[o + 9u]));
        e = float(int(phi[o + 64u])); h = float(int(phi[o + 65u])); k = float(int(phi[o + 72u])); l = float(int(phi[o + 73u]));
        return mix(mix(mix(a, b, f.x), mix(c, d, f.x), f.y), mix(mix(e, h, f.x), mix(k, l, f.x), f.y), f.z) * (BAND / 32767.0);
    }
    a = phiV(i); b = phiV(i + ivec3(1, 0, 0)); c = phiV(i + ivec3(0, 1, 0)); d = phiV(i + ivec3(1, 1, 0));
    e = phiV(i + ivec3(0, 0, 1)); h = phiV(i + ivec3(1, 0, 1)); k = phiV(i + ivec3(0, 1, 1)); l = phiV(i + ivec3(1, 1, 1));
    return mix(mix(mix(a, b, f.x), mix(c, d, f.x), f.y), mix(mix(e, h, f.x), mix(k, l, f.x), f.y), f.z);
}
vec3 gradAt(vec3 g, float h) {
    return vec3(sdf(g + vec3(h, 0, 0)) - sdf(g - vec3(h, 0, 0)), sdf(g + vec3(0, h, 0)) - sdf(g - vec3(0, h, 0)), sdf(g + vec3(0, 0, h)) - sdf(g - vec3(0, 0, h)));
}
vec3 safeN(vec3 v, vec3 other) { float l = dot(v, v); return l > 1e-8 ? v * inversesqrt(l) : other; }
vec3 toCell(vec3 w) { return (w - U.org.xyz) / U.org.w; }
vec3 toMM(vec3 g) { return g * U.org.w + U.org.xyz; }

// What a cell is made of. A solid brick answers for all its cells.
struct Att { uint a, b, c; };
uint solidB(uint e) { return (e & 31u) | (e & 0x00ffff00u); }
Att attAt(ivec3 v) {
    v.y = max(v.y, 0); uint e = pageAt(v >> 3); Att r = Att(0u, 0u, 0u);
    if ((e & SLOT) != 0u) { uint o = (e & SMASK) * 512u + cellIdx(v & 7); r.a = attA[o]; r.b = attB[o]; r.c = attC[o]; } else if (e != 0u) r.b = solidB(e);
    return r;
}
bool airAt(ivec3 v) { return pageAt(v >> 3) == 0u; }

// ---- numbers that look random -------------------------------------------------------------------------------------------
uvec3 pcg3(uvec3 v) { v = v * 1664525u + 1013904223u; v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y; v ^= v >> 16u; v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y; return v; }
vec3 hash3(ivec3 p) { return vec3(pcg3(uvec3(p + 32768))) * (1.0 / 4294967295.0); }
float hash1(ivec3 p) { return hash3(p).x; }
float vnoise(vec3 p) {
    ivec3 i = ivec3(floor(p)); vec3 f = p - vec3(i); f = f * f * f * (f * (f * 6.0 - 15.0) + 10.0);
    return mix(mix(mix(hash1(i), hash1(i + ivec3(1, 0, 0)), f.x), mix(hash1(i + ivec3(0, 1, 0)), hash1(i + ivec3(1, 1, 0)), f.x), f.y),
        mix(mix(hash1(i + ivec3(0, 0, 1)), hash1(i + ivec3(1, 0, 1)), f.x), mix(hash1(i + ivec3(0, 1, 1)), hash1(i + ivec3(1, 1, 1)), f.x), f.y), f.z);
}
const mat3 TURN3 = mat3(0.0, 0.8, 0.6, -0.8, 0.36, -0.48, -0.6, -0.48, 0.64);
float fbm(vec3 p, int n) { float s = 0.0, a = .5, t = 0.0; for (int i = 0; i < n; i++) { s += a * vnoise(p); t += a; a *= .5; p = TURN3 * p * 2.03 + 7.1; } return s / t; }
// Nearest and second nearest of scattered points, and a number for the nearest
vec3 cells(vec3 p, out vec3 id) {
    ivec3 i = ivec3(floor(p)); vec3 f = p - vec3(i); float a = 9.0, b = 9.0; id = vec3(0);
    for (int z = -1; z < 2; z++) for (int y = -1; y < 2; y++) for (int x = -1; x < 2; x++) { ivec3 o = ivec3(x, y, z); vec3 h = hash3(i + o), r = vec3(o) + h - f; float d = dot(r, r); if (d < a) { b = a; a = d; id = h; } else if (d < b) b = d; }
    return vec3(sqrt(a), sqrt(b), sqrt(b) - sqrt(a));
}

// ---- materials ----------------------------------------------------------------------------------------------------------
const uint M_TERRA = 0u, M_STONEW = 1u, M_PORC = 2u, M_BLACK = 3u, M_PLASTI = 4u, M_WAX = 5u, M_CARRARA = 6u, M_NERO = 7u, M_ALAB = 8u, M_SOAP = 9u, M_LIME = 10u,
    M_SANDST = 11u, M_GRANITE = 12u, M_MASON = 13u, M_MORTAR = 14u, M_PLASTER = 15u, M_ICE = 16u, M_SNOW = 17u, M_SAND = 18u, M_BRICK = 19u;
const uint C_NONE = 0u, C_GLAZE = 1u, C_VARNISH = 2u, C_LEAF = 3u, C_FROST = 4u;
uint matOf(uint b) { return b & 31u; }
uint kindOf(uint b) { return b >> 5 & 7u; }
float moistOf(uint b) { return float(b >> 8 & 255u) / 255.0; }
float heatOf(uint b) { return float(b >> 16 & 255u) / 255.0 * 1400.0; }
float finishOf(uint b) { return float(b >> 24) / 255.0; }
uint packB(uint m, uint k, float w, float heat, float fin) { return m | k << 5 | uint(clamp(w, 0.0, 1.0) * 255.0 + .5) << 8 | uint(clamp(heat / 1400.0, 0.0, 1.0) * 255.0 + .5) << 16 | uint(clamp(fin, 0.0, 1.0) * 255.0 + .5) << 24; }
bool isClay(uint m) { return m <= M_BLACK; }

// Brickwork: which brick a place is in, and how far it is from the nearest joint. Bricks of 215 x 65 x 102 mm at one third scale.
const vec3 BRICK = vec3(75.0, 25.0, 37.5); const float JOINT = 3.4;
float brickwork(vec3 p, out ivec3 id) {
    float row = floor(p.y / BRICK.y); vec3 q = p; q.x += mod(row, 2.0) * BRICK.x * .5; q.z += 18.75; id = ivec3(floor(q / BRICK));
    vec3 f = q - vec3(id) * BRICK, e = min(f, BRICK - f); return min(min(e.x, e.y), e.z) - JOINT * .5;
}
uint realMat(uint m, vec3 p) { if (m != M_MASON) return m; ivec3 id; vec3 w = (vec3(vnoise(p * .23), vnoise(p * .23 + 31.0), vnoise(p * .23 + 67.0)) - .5) * 1.6; return brickwork(p + w, id) > 0.0 ? M_BRICK : M_MORTAR; }

// How hard it is to work, 0 to 1. Clay goes from butter to stone as it dries and is fired.
float hardness(uint m, float wet, float heat) {
    if (isClay(m)) return heat > 1080.0 ? .86 : heat > 550.0 ? .62 : wet > .6 ? mix(.12, .04, (wet - .6) / .4) : wet > .3 ? mix(.3, .12, (wet - .3) / .3) : mix(.42, .3, wet / .3);
    const float H[20] = float[20](.1, .1, .1, .1, .1, .22, .7, .72, .5, .38, .58, .55, .95, .66, .5, .4, .46, .16, .05, .66);
    if (m == M_SAND) return wet > .1 ? .08 : .02; return H[min(m, 19u)];
}
