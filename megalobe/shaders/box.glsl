// box.glsl - what one sees inside a box. Close by, the ray is stepped from voxel to voxel through the outer three meters of the building.
// Further off, where a voxel is smaller than a pixel, the same walls come from pictures that were taken of the tiles at the start.
#include "common.glsl"
layout(location = 0) in vec3 vL;
layout(location = 1) flat in vec3 vC;
layout(location = 2) flat in uint vI;
layout(location = 3) in vec3 vW;
layout(location = 0) out vec4 oC;
#ifndef INSIDE
layout(depth_less) out float gl_FragDepth;
#endif

const int AIR = 0, WALL = 1, TRIM = 2, ACC = 3, GLASS = 4, FRAME = 5, STEEL = 6, DARK = 7, LIGHT = 8, SIGN = 9, PLANT = 10, WOOD = 11, CLOTH = 12, WALL2 = 13, GREY = 14, REDL = 15, WHITE = 16, CONC = 17, ROOF = 18, CORE = 19, PIPE = 20, SOLAR = 21, SAFETY = 22, NEON = 23, CARPET = 24, PLASTER = 25, CEIL = 26, SCREEN = 27, MARBLE = 28, LDOOR = 29;
const vec3 COLOR[30] = vec3[](vec3(0), vec3(0), vec3(0), vec3(0), vec3(0), vec3(.085, .09, .10), vec3(.50, .52, .54), vec3(.03, .03, .035), vec3(1, .86, .62), vec3(1), vec3(.13, .27, .07), vec3(.30, .17, .08), vec3(.5), vec3(0), vec3(.38, .39, .39), vec3(1, .08, .04), vec3(.74, .73, .70), vec3(.40, .39, .37), vec3(.27, .26, .25), vec3(.2), vec3(.46, .19, .08), vec3(.02, .035, .09), vec3(.80, .52, .04), vec3(1), vec3(.2, .2, .24), vec3(.62, .6, .56), vec3(.7, .7, .68), vec3(.3, .6, 1), vec3(.62, .58, .52), vec3(.5, .44, .34));
const int G0 = 0, GN = 1, GROW = 2, GUP = 3, MID = 4, PW = 5, PH = 6, ALT = 7, ALTP = 8, BAND = 9, BANDN = 10, TOP = 11, PIER = 12, PIERN = 13, MEGA = 14, MEGAP = 15, CORNER = 16, CORNERD = 17, PARAPET = 18, ROOFT = 19, ROOFN = 20, UNDER = 21;
const int R_BARE = 58, T_ENTRY = 86, I_DESK = 97, TAG = 22, WORN = 23; // TAG: how much is sprayed on it, from 1000 on: which mural it is. WORN: 0 to 3
const int RK_OPEN = 0, RK_CELLS = 1, RK_FLATS = 2, RK_LOBBY = 3, RK_EMPTY = 4, RK_MACHINES = 5, RK_SERVERS = 6, RK_CANTEEN = 7, RK_GARDEN = 8, RK_SHOP = 9;
const int FLOOR[10] = int[](CARPET, CARPET, WOOD, MARBLE, CONC, CONC, GREY, MARBLE, PLANT, WHITE);
const int FURN[80] = int[](2, 2, 1, 2, 9, 2, 8, 3, 1, 1, 3, 8, 1, 9, 4, 1, 5, 4, 6, 7, 8, 4, 5, 9, 0, 16, 0, 9, 0, 16, 0, 17, 0, 0, 18, 0, 0, 12, 0, 0, 11, 11, 12, 0, 11, 12, 10, 11, 10, 10, 10, 10, 10, 0, 10, 10, 7, 7, 13, 7, 9, 7, 7, 16, 15, 9, 16, 15, 15, 9, 0, 15, 14, 14, 14, 13, 14, 9, 14, 14);

Box B;
Look K;
ivec3 S; // of the whole mass
// what is inside of it, see City::interiors
int ROWS, SH, TALL, BX, BZ, BW, BF, kRow = -1, kKind = 0;
ivec4 KEEP, DOOR;
bool holed = false;
ivec3 HA, HB;
void setup() {
    ROWS = int(B.inner & 65535u); SH = B.bank >> 31 != 0u ? 8 : 12; TALL = int(B.bank >> 28 & 7u);
    BX = int(B.bank & 4095u); BZ = int(B.bank >> 12 & 4095u); BW = (int(B.bank >> 24 & 3u) + 1) * 14; BF = int(B.bank >> 26 & 3u);
    KEEP = ivec4(BX - (BF == 0 ? 14 : 6), BZ - (BF == 2 ? 14 : 6), BX + (BF < 2 ? 14 : BW) + (BF == 1 ? 14 : 6), BZ + (BF < 2 ? BW : 14) + (BF == 3 ? 14 : 6));
    DOOR = ivec4(B.door[0] & 65535u, B.door[0] >> 16, B.door[1] & 65535u, B.door[1] >> 16) - 1;
    if (B.hole != 0u) { Box h = pc.boxes.b[B.hole - 1u]; holed = true; HA = ivec3(h.x0 - B.x0 + 4, h.base - B.base, h.z0 - B.z0 + 4); HB = ivec3(h.x0 - B.x0 + h.sx - 4, h.base - B.base + h.H - 12, h.z0 - B.z0 + h.sz - 4); }
}
bool inHole(ivec3 p) { return holed && all(greaterThanEqual(p, HA)) && all(lessThan(p, HB)); }

// ---- as in City::vox
int megaAt(int u, int y, int d) {
    int P = K.k[MEGAP], t = K.k[MEGA], y_ = y + 4096 * P;
    if (t == 1) { int a = (u + y_) % P, b = (y_ - u) % P; return (a < 12 || b < 12) && d >= 1 && d < 5 ? TRIM : 0; }
    if (t == 2) { int a = u % P, b = y_ % P; return (a < 14 || b < 14) && d < 5 ? TRIM : 0; }
    if (t == 3) return u % P < 2 && d >= 1 && d < 4 ? NEON : 0;
    return 0;
}
int pick(int col, int row, int face) {
    uint h = hs3(uint(col + face * 977), uint(row), B.seed);
    bool street = B.base == 0;
    if (street && row == 0) return K.k[G0] + int(h % uint(K.k[GN]));
    if (street && row < K.k[GROW]) return K.k[GUP];
    if (row == ((S.y - 12) >> 4) - 1) return K.k[TOP];
    if (K.k[BANDN] > 0 && row % K.k[BANDN] == K.k[BANDN] - 1) return K.k[BAND];
    if (K.k[PIERN] > 0 && col % K.k[PIERN] == 0) return K.k[PIER];
    int p = K.k[ALTP];
    if (p >= 256 ? int(hs3(uint(col + face * 977), 0u, B.seed) & 255u) < p - 256 : int(h & 255u) < p) return K.k[ALT];
    return K.k[MID] + col % K.k[PW] + (row % K.k[PH]) * K.k[PW];
}
int tileAt(int t, int u, int v, int d) { return int(texelFetch(tTiles, ivec3((t & 15) * 16 + u, (t >> 4) * 16 + v, d), 0).r); }
int roomKind(int row) {
    if (row == kRow) return kKind;
    int use = int(B.inner >> 16 & 7u), h = int(hs3(uint(row), 7u, B.seed) % 16u), k;
    if (B.base == 0 && row < TALL) k = use == 2 ? RK_MACHINES : use == 3 ? RK_SHOP : use == 5 ? RK_EMPTY : RK_LOBBY;
    else if (use == 0) k = h < 6 ? RK_OPEN : h < 12 ? RK_CELLS : h == 12 ? RK_CANTEEN : h == 13 ? RK_SERVERS : h == 14 ? RK_EMPTY : RK_GARDEN;
    else if (use == 1) k = h < 14 ? RK_FLATS : h == 14 ? RK_GARDEN : RK_EMPTY;
    else if (use == 2) k = h < 12 ? RK_MACHINES : h < 14 ? RK_OPEN : RK_EMPTY;
    else if (use == 3) k = row < 3 ? RK_SHOP : h < 5 ? RK_OPEN : h < 10 ? RK_CELLS : h < 13 ? RK_SHOP : RK_CANTEEN;
    else k = use == 4 && h < 14 ? RK_SERVERS : RK_EMPTY;
    kRow = row; kKind = k;
    return k;
}
int cabin(int row, int a, int b, int v) {
    int k = a / 14, l = a % 14;
    if (v >= 12) return b == 13 ? (v == 12 && l >= 5 && l < 9 ? LIGHT : MARBLE) : v == 12 && b >= 4 && b < 10 && l >= 4 && l < 10 ? LIGHT : STEEL;
    bool gap = l >= 4 && l < 10 && v < 11;
    if (b == 13) return gap ? AIR : l == 11 && v == 5 ? LIGHT : MARBLE;
    if (b == 12) {
        if (gap) { int g = int(FR.gate.w); return (g & 7) != 0 && g >> 3 == k && abs(2 * l - 13) < 2 * (g & 7) && ivec3(FR.gate.xyz) == ivec3(B.x0 + BX, B.base + row * 16, B.z0 + BZ) ? AIR : LDOOR; }
        return l == 11 && v >= 4 && v < 8 ? ((v & 1) != 0 ? STEEL : LIGHT) : STEEL;
    }
    if (a == 0 || a == BW - 1 || b == 0) return MARBLE;
    if (l < 2 || l >= 12 || b < 2) return v == 4 ? STEEL : b < 2 ? WHITE : WOOD;
    return AIR;
}
int inside(ivec3 p) {
    int row = p.y >> 4, v = p.y & 15;
    if (row >= ROWS) return CORE;
    bool lobby = B.base == 0 && row < TALL;
    int kind = roomKind(row), rx = p.x - BX, rz = p.z - BZ, a = BF < 2 ? rz : rx, b = BF == 0 ? 13 - rx : BF == 1 ? rx : BF == 2 ? 13 - rz : rz;
    if (v == 0 && !(lobby && row != 0)) return FLOOR[kind];
    if (a >= 0 && a < BW && b >= 0 && b < 14) return lobby && row != 0 ? MARBLE : cabin(row, a, b, v);
    int c = p.x >> 4, e = p.z >> 4, u = p.x & 15, w = p.z & 15;
    bool keep = p.x >= KEEP.x && p.z >= KEEP.y && p.x < KEEP.z && p.z < KEEP.w, mid = p.x >= 32 && p.x < S.x - 32, midz = p.z >= 32 && p.z < S.z - 32;
    if (v == 15 && !(lobby && row < TALL - 1)) return kind == RK_FLATS ? (u >= 6 && u < 10 && w >= 6 && w < 10 ? LIGHT : CEIL) : kind == RK_EMPTY ? ((c + e) % 3 == 0 && u >= 7 && u < 9 && w >= 7 && w < 9 ? LIGHT : CEIL) : u >= 6 && u < 10 && w >= 3 && w < 13 ? LIGHT : CEIL;
    if (c % 3 == 0 && e % 3 == 0 && u < 3 && w < 3 && mid && midz && !keep) return lobby ? MARBLE : PLASTER;
    if (lobby && row != 0) return AIR;
    bool parted = (kind == RK_CELLS || kind == RK_FLATS) && S.x >= 112;
    int q = e % 5;
    if (parted && mid && !keep) {
        if (w == 0 && (q == 2 || q == 3)) return c % 3 == 1 && u >= 5 && u < 11 && v < 11 ? AIR : PLASTER;
        if (w == 0 && q == 0 && e != 0 && (e + 2) * 16 < S.z - SH) return PLASTER;
        if (u == 0 && c % 3 == 0 && q != 2) return PLASTER;
    }
    if (v > 12 || c * 16 < SH || e * 16 < SH || c * 16 + 16 > S.x - SH || e * 16 + 16 > S.z - SH) return AIR;
    if (parted && (q == 2 || c < 2 || (c + 1) * 16 > S.x - 32 || (c % 3 == 1 && (q == 1 || q == 3)))) return AIR;
    if (c * 16 < KEEP.z && c * 16 + 16 > KEEP.x && e * 16 < KEEP.w && e * 16 + 16 > KEEP.y) return AIR;
    uint h = hs3(uint(c + e * 997), uint(row), B.seed + 9u);
    int f = FURN[kind * 8 + int(h & 7u)];
    if (f == 0) return AIR;
    ivec2 g = (h >> 12 & 1u) != 0u ? ivec2(w, u) : ivec2(u, w);
    if ((h >> 13 & 1u) != 0u) g.x = 15 - g.x;
    if ((h >> 14 & 1u) != 0u) g.y = 15 - g.y;
    return tileAt(I_DESK - 1 + f, g.x, g.y, v - 1);
}
int vox(ivec3 p) { // counted from the corner of the mass
    if (any(lessThan(p, ivec3(0))) || any(greaterThanEqual(p, S)) || inHole(p)) return 0;
    int dx = min(p.x, S.x - 1 - p.x), dz = min(p.z, S.z - 1 - p.z), d = min(dx, dz), yr = p.y - (S.y - 12);
    if (yr >= 0) {
        if (d < 4) return 0;
        if (yr == 0) return ROOF;
        if (d < 6) return yr <= K.k[PARAPET] ? TRIM : 0;
        if (K.k[ROOFT] < 0 || d < 14) return 0;
        int c = p.x >> 4, e = p.z >> 4;
        if (min(min(c * 16, S.x - 16 - c * 16), min(e * 16, S.z - 16 - e * 16)) < 14) return 0;
        uint h = hs3(uint(c), uint(e), B.seed + 5u);
        if (h % uint(K.k[ROOFN]) != 0u) return 0;
        int t = (h >> 8) % 3u != 0u ? K.k[ROOFT] : R_BARE + 1 + int((h >> 12) % 6u);
        return tileAt(t, p.x & 15, p.z & 15, yr);
    }
    if (ROWS > 0 && d >= SH) return inside(p);
    if (d >= 12) return CORE;
    bool xf = dx <= dz;
    int u = xf ? p.z : p.x, len = xf ? S.z : S.x, face = xf ? (p.x < S.x / 2 ? 0 : 1) : (p.z < S.z / 2 ? 2 : 3);
    if (p.y < 16 && DOOR[face] >= 0 && u >= DOOR[face] && u < DOOR[face] + 16) return tileAt(T_ENTRY, u - DOOR[face], p.y, d);
    if (u < K.k[CORNER] || u >= len - K.k[CORNER]) return d >= K.k[CORNERD] ? TRIM : 0;
    if (K.k[MEGA] != 0) { int q = megaAt(u, p.y, d); if (q != 0) return q; }
    return tileAt(pick(u >> 4, p.y >> 4, face), u & 15, p.y & 15, d);
}

// ---- behind the glass
vec3 lampColor(uint h) { uint a = h % 9u; return a < 5u ? vec3(1, .74, .44) : a < 7u ? vec3(1, .90, .72) : a < 8u ? vec3(.74, .88, 1) : vec3(1, .55, .30); }
float litShare() { return K.wall.a * mix(.30, .62, NIGHT); }
vec3 room(vec3 q, vec3 rd, uint h, bool lit, vec3 day) { // q: across the tile, up, in. The room is a box behind the window, one tile wide
    vec3 r = rd + vec3(1e-5);
    float tx = ((r.x > 0 ? 16.0 : 0.0) - q.x) / r.x, ty = ((r.y > 0 ? 14.0 : 1.0) - q.y) / r.y, tz = 18.0 / max(r.z, 1e-4), t = min(tx, min(ty, tz));
    vec3 p = q + r * t, wall = mix(vec3(.62, .58, .52), vec3(.35, .42, .46), float(h >> 5 & 7u) / 7.0), c = wall;
    if (t == ty) c = r.y > 0 ? (abs(p.x - 8.0) < 3.0 && mod(floor(p.z), 6.0) < 2.0 ? vec3(3.0) : vec3(.7)) : mix(vec3(.22, .15, .10), vec3(.25, .27, .30), float(h >> 9 & 1u));
    else if (t == tz && abs(floor(p.x) - 7.0) < 3.0 && floor(p.y) > 5.0 && floor(p.y) < 11.0 && (h >> 11 & 1u) == 0u) c = signCol(h >> 13) * .5; // something on the wall
    for (int k = 0; k < 2; k++) { // furniture stands in two rows
        float tf = (4.0 + 6.0 * float(k)) / max(r.z, 1e-4);
        if (tf > t) break;
        vec3 f = q + r * tf;
        uint g = hs3(uint(max(floor(f.x / 4.0), 0.0)), uint(k), h);
        float high = (g & 3u) == 0u ? 0.0 : 3.0 + float(g >> 3 & 3u);
        if ((g & 31u) == 5u) high = 8.0; // someone
        if (floor(f.y) <= high) { c = (g & 31u) == 5u ? (floor(f.y) > 6.0 ? vec3(.45, .28, .20) : signCol(g >> 7) * .35) : mix(vec3(.24, .15, .09), vec3(.42, .42, .44), float(g >> 6 & 3u) / 3.0); break; }
    }
    return c * (lit ? lampColor(h) * mix(.55, 1.05, NIGHT) : day * .16);
}
vec3 mirrored(vec3 rel, vec3 d, float open_, bool trace) { // what a window shows of the outside
    vec3 c = skyCol(d);
    if (!trace) return c * mix(.35, 1.0, open_);
    vec3 p = rel + FR.cam.xyz;
    float t = 14.0;
    for (int i = 0; i < 14; i++) {
        vec3 q = p + d * t;
        if (q.x < 0 || q.z < 0 || q.x > CITY.x || q.z > CITY.y) break;
        float top = textureLod(tTop, q.xz / CITY, 0).r;
        if (q.y < top) {
            ivec3 w = ivec3(floor(q / 4.0));
            float l = hf(uint(w.x + w.z), uint(w.y), 3u);
            vec3 wall = FR.hor.rgb * (.22 + .10 * float(w.y & 1)) + vec3(1, .7, .4) * NIGHT * step(.6, l) * .35;
            return mix(wall, FR.hor.rgb, 1 - exp(-t / 2500.0));
        }
        t *= 1.42;
    }
    return c;
}

// ---- in there it is as bright as the lamps on the ceiling make it, and near a window as the day does. d: voxels from the outside
int edgeOf(ivec3 c) { return min(min(c.x, S.x - 1 - c.x), min(c.z, S.z - 1 - c.z)); }
vec3 lampLight(vec3 p, vec3 n, int row, float d, vec3 day) {
    int k = roomKind(row);
    vec3 c = k == RK_FLATS ? vec3(1, .78, .52) : k == RK_SERVERS ? vec3(.30, .46, .80) : k == RK_MACHINES ? vec3(.92, .74, .48) : k == RK_EMPTY ? vec3(.40, .43, .48) : k == RK_SHOP ? vec3(1.08, 1.02, .94) : k == RK_LOBBY ? vec3(1.02, .86, .64) : k == RK_GARDEN ? vec3(.94, 1, .84) : vec3(1, .91, .76);
    vec2 q = fract(p.xz / 16.0) - .5;
    float up = fract(p.y / 16.0), pool = exp(-dot(q, q) * 7.0);
    float f = n.y > .5 ? .62 + .55 * pool : n.y < -.5 ? .50 + .25 * pool : .56 + .34 * up + (n.x != 0 ? .06 : 0.0);
    return c * f * mix(.95, .40, NIGHT) + day * exp(-max(d - float(SH), 0.0) / 24.0) * (n.y < -.5 ? .5 : 1.0);
}

// ---- grounds
vec3 field(vec2 p, float w) { // what lies around the city
    vec2 c = floor(p / vec2(420, 260));
    uint h = hs3(uint(int(c.x) + 500), uint(int(c.y) + 500), 3u);
    vec3 a = mix(vec3(.16, .17, .07), vec3(.26, .22, .11), float(h & 255u) / 255.0) * (.8 + .4 * float(h >> 8 & 255u) / 255.0);
    vec2 e = abs(fract(p / vec2(420, 260)) - .5) * vec2(420, 260);
    a = mix(a, vec3(.24, .21, .16), clamp((max(e.x - 205.0, e.y - 125.0)) / max(w, 1.0), 0.0, 1.0));
    float n = textureLod(tNoise, vec3(floor(p) / 90.0, .5), 0).r;
    return a * (.75 + .5 * mix(n, .5, clamp((w - 3.0) / 9.0, 0.0, 1.0)));
}
vec3 ground(vec2 p, vec2 gx, vec2 gy, float w) {
    vec2 c = floor(p / 96.0), l = p - c * 96.0;
    uint f = cellAt(p), lay = f & 15u;
    if (c.x < -1 || c.y < -1 || c.x > GRID.x || c.y > GRID.y) lay = 6u, f = 0u;
    bool st = (l.x < 10 && (f & 16u) != 0u) || (l.y < 10 && (f & 32u) != 0u) || (l.x > 86 && (f & 64u) != 0u) || (l.y > 86 && (f & 128u) != 0u);
    if (st) lay = lay == 10u ? 12u : lay == 11u || lay == 14u ? 13u : 0u; // the streets of the poor and of the rich
    if (lay == 6u) return field(p, w);
    vec3 a = textureGrad(tGround, vec3(l / 96.0, float(lay)), gx / 96.0, gy / 96.0).rgb;
    return a * (.86 + .28 * textureLod(tNoise, vec3((p + vec2(FR.zen.w, FR.hor.w)) / 340.0, .3), 0).r); // zen.w, hor.w: how far the whole city was moved, in the endless one
}

// ---- roads, runways and aprons: painted here, so that they can be of any size. a: meters from the middle, b: along it, h: half the width,
// l: how long it is, e: from its beginning; px: how many meters a pixel covers, across and along
float stripe(float x, float w, float p) { return clamp((w * .5 - abs(x)) / p + .5, 0.0, 1.0) * min(1.0, w / p + .15); }
float dash(float x, float on, float all_, float p) { float m = mod(x, all_); return p > all_ * .5 ? on / all_ : clamp((on - m) / p + .5, 0.0, 1.0) * clamp(m / p + .5, 0.0, 1.0); }
vec3 pave(int type, float a, float b, float h, float e, float l, vec2 px, vec3 base) {
    const vec3 white = vec3(.62, .62, .58), yellow = vec3(.62, .40, .05);
    px = max(px, vec2(.02));
    vec3 c = base * (.86 + .28 * textureLod(tNoise, vec3(a / 90.0, b / 130.0, .3), 0).r);
    float s = abs(a), w = 0, y = 0;
    if (type == 0 || type == 5) {
        bool big = type == 5;
        float n = big ? 6.0 : 2.0, i0 = big ? 1.65 : .45, k = clamp(floor((s - i0) / 3.5 + .5), 1.0, n - 1.0);
        c *= 1 - .12 * smoothstep(.9, .2, abs(abs(mod(s - i0, 3.5) - 1.75) - .8)) * step(i0, s) * step(s, i0 + 3.5 * n) * clamp(1.5 - px.x, 0.0, 1.0); // where the wheels go
        w = max(stripe(s - i0 - 3.5 * n, .2, px.x), stripe(s - i0 - 3.5 * k, .15, px.x) * dash(b, 3.0, 12.0, px.y));
        y = big ? stripe(s - i0, .2, px.x) : stripe(s - .25, .15, px.x);
        c *= 1 - .35 * stripe(mod(b, 24.0) - .2, .3, px.y); // joints
    } else if (type == 1) { w = stripe(s - h + 1.0, .15, px.x); y = 0; }
    else if (type == 2) {
        c *= 1 - .45 * smoothstep(9.0, 2.0, s) * exp(-min(e, l - e) / 320.0); // rubber where they touch down
        float d = min(e, l - e);
        w = max(stripe(s - h + 3.0, .9, px.x), stripe(a, .9, px.x) * dash(b, 30.0, 50.0, px.y) * step(70.0, d));
        if (d > 8.0 && d < 40.0 && s < h - 5.0) w = max(w, dash(s - 1.2, 1.8, 3.6, px.x));
        if (abs(d - 240.0) < 24.0) w = max(w, stripe(s - 8.0, 6.0, px.x));
    } else if (type == 3) { vec2 j = min(mod(vec2(a, b), 7.5), 7.5 - mod(vec2(a, b), 7.5)); c *= 1 - .22 * max(stripe(j.x, .2, px.x), stripe(j.y, .2, px.y)); y = stripe(s - h + 1.5, .3, px.x); }
    else if (type == 7) { // a basketball court
        float ends = l * .5 - abs(e - l * .5), r = length(vec2(a, e - l * .5)), key = max(s - 2.4, ends - 6.2);
        c = mix(c, vec3(.09, .22, .30), step(max(key, -min(ends - .4, h - s - .4)), 0.0)); c = mix(c, vec3(.36, .10, .06), step(r, 1.8));
        w = max(max(stripe(h - s - .4, .12, px.x), stripe(ends - .4, .12, px.y)), max(stripe(e - l * .5, .12, px.y), stripe(r - 1.8, .12, px.x)));
        w = max(w, stripe(key, .12, px.x) * step(.4, ends)); if (min(ends, h - s) < .3) w = 0;
    }
    else if (type == 6) { y = max(stripe(a, .3, px.x), stripe(s - h + 1.2, .3, px.x)); }
    else if (type == 4) { float r = abs(s - 2.6); c = mix(c * .55, base, step(1.5, r)); c = mix(c, vec3(.42), max(stripe(r - .75, .14, px.x), 0.0)); c *= 1 - .3 * dash(b, .3, .75, px.y) * step(r, 1.3) * clamp(1.4 - px.y, 0.0, 1.0); }
    return mix(mix(c, white, w * .9), yellow, y * .9);
}

// ---- what happened to a wall since it was built. u, v: meters along it and up from the street, w: how many meters a pixel covers
vec4 art(vec2 q, float page, float dots) { return textureLod(tGround, vec3(q, page), max(log2(dots), 0.0)); } // the pages of art.h
vec3 skin(vec3 c, float u, float v, float len, float high, uint sd, float w) {
    int much = K.k[TAG], old = K.k[WORN];
    if (old > 0) {
        vec2 q = floor(vec2(u, v) * 8.0 + .5) / 8.0; float s = float(sd & 255u) / 255.0, fine = clamp(1.6 - w * 4.0, 0.0, 1.0);
        float run = textureLod(tNoise, vec3(q.x / 9.0, q.y / 70.0, s), 0).r, spot = textureLod(tNoise, vec3(q / 26.0, 1 - s), 0).r;
        c *= 1 - .16 * float(old) * smoothstep(.42, .68, run); c *= 1 - .10 * float(old) * exp(-v * .8);
        if (old > 1) c = mix(c, mix(vec3(.30, .16, .11), vec3(.22, .21, .20), step(.5, s)) * (.8 + .4 * hf(uint(q.x * 2.0), uint(q.y * 4.0), sd)), smoothstep(.63, .65, spot) * .85); // the plaster came off
    }
    if (much >= 1000) { vec4 a = art((vec2(much - 1000 & 1, much - 1000 >> 1) + vec2(clamp(u / len, .004, .996), 1 - clamp(v / high, .004, .996))) * .5, 17.0, w * 192.0 / len); return mix(c, a.rgb, a.a * .94); }
    if (much == 0 || v < .1 || v > 5.2) return c;
    if (len > 7.0) { // a large piece now and then
        float k = floor(u / 8.0); uint h = hs3(uint(int(k) + 64), sd, 401u); float W = 5.6 + 1.6 * float(h >> 8 & 15u) / 15.0, x = u - k * 8.0 - (8.0 - W) * float(h >> 12 & 15u) / 15.0, y = v - .2 - .5 * float(h >> 20 & 7u) / 7.0;
        if (int(h & 255u) < much && k * 8.0 + 8.0 <= len + .5 && x > 0 && x < W && y > 0 && y < W / 3) { uint n = (h >> 24) % 12u; vec4 a = art((vec2(n & 1u, n >> 1) + vec2(x / W, 1 - y * 3.0 / W)) * vec2(.5, 1.0 / 6.0), 15.0, w * 192.0 / W); c = mix(c, a.rgb, a.a * .93); }
    }
    { // and small ones, wherever there is room
        float k = floor(u / 2.6), W = min(2.3, len * .92); uint h = hs3(uint(int(k) + 64), sd, 733u); float x = u - k * 2.6 - (min(2.6, len) - W) * .5, y = v - .5 - 1.3 * float(h >> 12 & 15u) / 15.0;
        if (int(h & 255u) < much + much / 2 && k * 2.6 + W <= len + .1 && x > 0 && x < W && y > 0 && y < W / 4) { uint n = (h >> 20) % 36u; vec4 a = art((vec2(n % 3u, n / 3u) + vec2(x / W, 1 - y * 4.0 / W)) * vec2(1.0 / 3.0, 1.0 / 12.0), 16.0, w * 128.0 / W); c = mix(c, a.rgb, a.a * .85); }
    }
    return c;
}

void main() {
    B = pc.boxes.b[vI];
    K = pc.looks.l[B.look];
    S = ivec3(B.sx, B.H, B.sz);
    vec3 rd = vL - vC, seg = vec3(B.sx, B.sy, B.sz);
    rd += vec3(lessThan(abs(rd), vec3(1e-5))) * 1e-5;
    vec3 inv = 1.0 / rd, ta = -vC * inv, tb = (seg - vC) * inv, t0 = min(ta, tb), t1 = max(ta, tb);
    float in_ = max(max(t0.x, t0.y), t0.z), out_ = min(min(t1.x, t1.y), t1.z);
    float vz = 1.0 / gl_FragCoord.w;
    // how the wall runs across the screen, for the pictures of it. Taken before anything branches
    vec3 dLx = dFdx(vL), dLy = dFdy(vL);
#ifdef INSIDE
    float t = max(in_, 0.0);
    if (out_ <= t) discard;
#else
    float t = 1.0;
#endif
    float fp = vz * max(t, .02) * FR.F.w * 4.0; // voxels in a pixel
    int ax = t0.x >= t0.y && t0.x >= t0.z ? 0 : t0.y >= t0.z ? 1 : 2, m = WALL;
    float off = float(B.y0 - B.base), noise = ign(gl_FragCoord.xy);
    vec3 p = vC + rd * t, n = vec3(0);
    bool near = true;
    ivec3 cell = ivec3(0);
    bool been = false, thru = false, bare = false; // the ray was inside; it went through a window on its way there, and met nothing behind it
    float gT = 0, ind = 0;
    int gAx = 0;

    if (B.kind == 0u) {
        setup();
        float lod = .75 + .5 * noise;
        bool roof = p.y + off >= float(S.y - 12) - .5;
        near = fp < (roof ? lod * 4.0 : lod);
        vec3 q0 = vC + vec3(0, off, 0); // from here on counted from the bottom of the mass
        if (near) {
            ivec3 lo = ivec3(0, int(off), 0), hi = ivec3(B.sx, int(off) + B.sy, B.sz) - 1, st = ivec3(sign(rd));
            cell = clamp(ivec3(floor(q0 + rd * (t + 1e-6) + vec3(st) * 1e-3)), lo, hi);
            vec3 tm = (vec3(cell) + max(vec3(st), 0.0) - q0) * inv, dt = abs(inv);
            m = 0;
            int i = 0, lim = 110;
            for (; i < lim; i++) {
                if (inHole(cell)) { // nothing of this one in there: on to where it goes on
                    vec3 far_ = max((vec3(HA) - q0) * inv, (vec3(HB) - q0) * inv);
                    ax = far_.x <= far_.y && far_.x <= far_.z ? 0 : far_.y <= far_.z ? 1 : 2;
                    t = max(t, far_[ax]);
                    cell = clamp(ivec3(floor(q0 + rd * t)), HA, HB - 1);
                    cell[ax] = st[ax] > 0 ? HB[ax] : HA[ax] - 1;
                    tm = (vec3(cell) + max(vec3(st), 0.0) - q0) * inv;
                    if (any(lessThan(cell, lo)) || any(greaterThan(cell, hi))) { m = 0; break; }
                }
                int d = edgeOf(cell);
                if (!been && d >= SH && (cell.y >> 4) < ROWS) { been = true; lim = i + 560; }
                m = vox(cell);
                if (m == GLASS && ROWS > 0 && d < SH) { // one looks through it, from inside always and from outside when near enough
                    if (been || thru) m = 0;
                    else if (vz * t < (B.base == 0 && (cell.y >> 4) < TALL ? 55.0 : 24.0) * (.75 + .25 * noise)) { thru = true; gT = t; gAx = ax; m = 0; lim = i + 560; }
                }
                if (m != 0) break;
                if (tm.x < tm.y && tm.x < tm.z) { ax = 0; t = tm.x; tm.x += dt.x; cell.x += st.x; if (cell.x < lo.x || cell.x > hi.x) break; }
                else if (tm.y < tm.z) { ax = 1; t = tm.y; tm.y += dt.y; cell.y += st.y; if (cell.y < lo.y || cell.y > hi.y) break; }
                else { ax = 2; t = tm.z; tm.z += dt.z; cell.z += st.z; if (cell.z < lo.z || cell.z > hi.z) break; }
            }
            if (m == 0) {
                if (i < lim) { // out again on the other side. Of the window only what it mirrors is left, on as many dots as it is strong
                    if (!thru || fract(noise * 5.31 + .17) > mix(.10 + .30 * K.glass.a, 1.0, pow(1 - abs(normalize(rd)[gAx]), 5.0))) discard;
                    bare = true; t = gT; ax = gAx; m = GLASS;
                } else if (been || thru) m = PLASTER;
                else near = false;
            }
        }
        if (!near) { // the wall itself stands four voxels in
            vec3 a = (vec3(4, 0, 4) - q0) * inv, b = (vec3(S.x - 4, S.y - 11, S.z - 4) - q0) * inv, l = min(a, b), h = max(a, b);
            float e = max(max(l.x, l.y), l.z), x = min(min(h.x, h.y), h.z);
            if (e > x || x < 0) discard;
            ax = l.x >= l.y && l.x >= l.z ? 0 : l.y >= l.z ? 1 : 2;
            t = e;
#ifndef INSIDE
            t = max(t, 1.0);
#endif
            float y = q0.y + rd.y * e;
            if (y < off - .06 || y > off + float(B.sy) + .06) discard;
        }
        p = q0 + rd * t;
    } else p.y += off;
    n[ax] = -sign(rd[ax]);

    float tz_ = thru ? gT : t; // for the depth
    // The slab of a block goes on below its buildings and the roof of a part below the part above it, both exactly as high as the floor in there.
    // So to the depth buffer slabs and roofs are 2 cm lower than they look, or the two would flicker
    bool under = n.y > 0 && !thru && (B.kind == 3u || (B.kind == 0u && (near ? m == ROOF : true)));
#ifdef INSIDE
    if (under) tz_ *= 1 + .02 / max(-vW.y * tz_, .02);
    gl_FragDepth = min(gl_FragCoord.z / max(tz_, 1e-4), 1.0);
#else
    t = max(t, 1.0); tz_ = max(tz_, 1.0);
    if (under) tz_ *= 1 + .02 / max(-vW.y * tz_, .02);
    gl_FragDepth = gl_FragCoord.z / tz_;
#endif
    vec3 rel = vW * t, wp = rel + FR.cam.xyz, view = normalize(vW);
    fp = vz * t * FR.F.w * 4.0;
    vec3 col = vec3(.5), emit = vec3(0), N = n;
    float ao = 1, glass = 0;
    float open_ = openSky(wp + n * 11.0 + vec3(0, 2, 0));
    vec3 rnd = K.wall.rgb;

    if (B.kind == 4u) { emit = K.wall.rgb * mix(1.6, 2.6, NIGHT); col = K.wall.rgb * .2; }
    else if (B.kind == 5u || (B.kind == 3u && ax == 1)) {
        vec2 gx = dFdx(vL.xz) * VX, gy = dFdy(vL.xz) * VX;
        col = ground(wp.xz, gx, gy, fp);
        if (B.kind == 5u && ax != 1) discard;
    } else if (B.kind == 6u && ax == 1) {
        vec2 half_ = vec2(S.xz) * .125, q = p.xz * VX - half_, d = vec2(length(vec2(dLx.x, dLy.x)), length(vec2(dLx.z, dLy.z))) * VX;
        bool az = K.k[1] == 0;
        float h = az ? half_.x : half_.y, l = az ? half_.y : half_.x;
        if (n.y > 0) col = pave(K.k[0], az ? q.x : q.y, az ? wp.z : wp.x, h, (az ? q.y : q.x) + l, l * 2, az ? d : d.yx, K.wall.rgb);
        else { // from below: concrete, and lights for whoever is down there
            float a = abs(az ? q.x : q.y), b = az ? wp.z : wp.x, px = max(max(d.x, d.y), .02);
            col = K.wall.rgb * .8;
            if (K.k[0] != 2 && K.k[0] != 3 && wp.y > 6.0) emit = vec3(1.0, .80, .52) * mix(.5, 2.6, NIGHT) * stripe(a - h * .45, .4, px) * dash(b, 6.0, 12.0, px);
        }
    } else if (B.kind != 0u) {
        float g = hf(uint(int(floor(p.x - n.x * .5)) + int(floor(p.y - n.y * .5)) * 131), uint(int(floor(p.z - n.z * .5)) + 9000), B.seed);
        col = (B.kind == 3u ? vec3(.40, .39, .37) : K.wall.rgb) * mix(.93 + .14 * g, 1.0, clamp(fp, 0.0, 1.0));
        if (ax != 1 && (K.k[TAG] | K.k[WORN]) != 0) { float len = float(ax == 0 ? B.sz : B.sx) * VX, u = (ax == 0 ? p.z : p.x) * VX; if (n.x > 0 || n.z < 0) u = len - u; bool whole = K.k[TAG] >= 1000; if (whole && len < 2.0) col *= .8; else col = skin(col, u, whole ? p.y * VX : wp.y - .25, len, float(B.H) * VX, B.seed + uint(ax * 2 + (n[ax] > 0 ? 1 : 0)), fp * VX); }
    } else if (bare) { col = vec3(0); glass = 1; }
    else if (near) {
        ivec3 c = cell;
        if (been || thru) ind = smoothstep(1.0, float(SH), float(edgeOf(c + ivec3(n))));
        if (ind > .9 && (m == WALL || m == WALL2 || m == CORE)) m = PLASTER; // brick outside, not in here
        int dx = min(c.x, S.x - 1 - c.x), dz = min(c.z, S.z - 1 - c.z);
        bool xf = dx <= dz;
        int u = xf ? c.z : c.x, face = xf ? (c.x < S.x / 2 ? 0 : 1) : (c.z < S.z / 2 ? 2 : 3), row = c.y >> 4;
        uint h = hs3(uint((u >> 4) + face * 977), uint(row), B.seed + 17u);
        float g = hf(uint(c.x + c.y * 911), uint(c.z), B.seed);
        if (m == WALL || m == CORE) col = K.wall.rgb; else if (m == WALL2) col = K.wall.rgb * .72; else if (m == TRIM) col = K.trim.rgb; else if (m == ACC) col = K.acc.rgb; else if (m == CLOTH) col = signCol(h >> 3) * .30 * ((u >> 1 & 1) == 0 ? 1.0 : 1.9); else col = COLOR[m];
        col *= mix(.90 + .20 * g, 1.0, clamp(fp * .8, 0.0, 1.0));
        if (m == ROOF && K.k[ROOFT] == R_BARE + 6 && min(dx, dz) > 11 && hf(uint(c.x) >> 4, uint(c.z) >> 4, B.seed) >= .5) col = vec3(.12, .21, .055) * (.75 + .5 * g); // lawns
        if (m == ROOF && K.k[ROOFT] < 0) { // where a helicopter may land
            vec2 q = vec2(c.x - S.x / 2, c.z - S.z / 2) + .5;
            float r = length(q), a = max(abs(q.x), abs(q.y));
            col = r < 46.0 ? vec3(.10, .11, .12) : col;
            if (abs(r - 40.0) < 2.0 || (abs(abs(q.x) - 10.0) < 2.5 && abs(q.y) < 16.0) || (abs(q.y) < 2.5 && abs(q.x) < 10.0)) col = vec3(.85, .82, .72);
            if (abs(r - 46.0) < 1.0 && mod(floor(atan(q.y, q.x) * 8.0), 2.0) < 1.0) emit = vec3(.1, 1.2, .3) * NIGHT;
        }
        if (m == CARPET) col = mix(col, signCol(hs3(uint(row), 21u, B.seed)) * .22, .45) * ((c.x + c.z & 1) == 0 ? 1.06 : .94);
        if (m == LDOOR) { float a = (B.bank >> 26 & 3u) < 2u ? p.z - float(BZ) : p.x - float(BX); col = vec3(.46, .27, .085) * (.96 + .08 * g) * (abs(mod(a, 14.0) - 7.0) < .22 ? .12 : 1.0); } // brass, in two halves
        if (m == SCREEN) emit = vec3(.22, .46, .85) * mix(1.0, .5, NIGHT) * (.4 + .6 * g);
        if (m == LIGHT) emit = ind > .5 ? (roomKind(row) == RK_EMPTY || roomKind(row) == RK_SERVERS ? vec3(.62, .74, .95) : vec3(1.45, 1.26, .98)) * mix(1.25, .8, NIGHT) : COLOR[LIGHT] * mix(.5, 2.4, NIGHT);
        if (m == REDL) emit = vec3(1, .1, .05) * mix(.4, 1.8, NIGHT);
        if (m == SIGN) { bool on = (hs3(uint(u >> 1), uint(c.y >> 1), h) & 3u) != 0u; emit = signCol(h >> 7) * (on ? 1.0 : .12) * mix(.45, 2.0, NIGHT); }
        if (m == NEON) emit = mix(K.acc.rgb / max(max(K.acc.r, K.acc.g), K.acc.b), vec3(1, .9, .75), .35) * mix(.25, 2.0, NIGHT);
        if (K.k[UNDER] != 0 && ax == 1 && n.y < 0 && c.y == 0) { if ((c.x >> 2 & 7) == 0 && (c.z >> 3 & 3) != 0) emit = vec3(1.5, 1.15, .75); }
        if (m == GLASS) {
            glass = 1;
            vec3 du = xf ? vec3(0, 0, 1) : vec3(1, 0, 0), dn = xf ? vec3(face == 0 ? 1 : -1, 0, 0) : vec3(0, 0, face == 2 ? 1 : -1);
            vec3 q = vec3(mod(dot(p, du), 16.0), mod(p.y, 16.0), 0), r = normalize(rd), v = vec3(dot(r, du), r.y, max(dot(r, dn), .04));
            uint g2 = hs3(uint((u >> 4) + face * 977), uint(row), B.seed + 31u);
            bool lit = float(g2 >> 8 & 1023u) / 1024.0 < litShare() || (B.base == 0 && row < K.k[GROW]);
            vec3 inside = room(q, v, g2, lit, FR.amb.rgb * open_ + FR.sunC.rgb * .1);
            if ((g2 & 3u) == 0u && mod(p.y, 16.0) > 8.0 + float(g2 >> 4 & 3u)) inside = K.trim.rgb * light(rel, n, .8, 0.0, open_) * .55 + (lit ? lampColor(g2) * .30 : vec3(0)); // the blind is halfway down
            emit += mix(inside, K.glass.rgb * inside * 2.0, .35);
            col = K.glass.rgb * .10;
        }
        if (ind == 0 && ax != 1 && (K.k[TAG] | K.k[WORN]) != 0 && (m == WALL || m == WALL2 || m == TRIM || m == CONC || m == GREY || m == WOOD || m == CORE)) { float len = float(ax == 0 ? S.z : S.x) * VX, a = (ax == 0 ? p.z : p.x) * VX; if (n.x > 0 || n.z < 0) a = len - a; col = skin(col, a, B.base == 0 ? p.y * VX - .25 : 99.0, len, 0.0, B.seed + uint(face), fp * VX); }
        // corners collect dirt and shade
        ivec3 in3 = ivec3(n), a3 = ax == 0 ? ivec3(0, 1, 0) : ivec3(1, 0, 0), b3 = ax == 2 ? ivec3(0, 1, 0) : ivec3(0, 0, 1);
        if (fp < .7) {
            ivec3 f = cell + in3;
            vec2 q = vec2(dot(p, vec3(a3)), dot(p, vec3(b3)));
            q = fract(q);
            float s = 0;
            for (int k = 0; k < 4; k++) { ivec3 o = k < 2 ? a3 : b3; float w = k < 2 ? q.x : q.y; if ((k & 1) != 0) { o = -o; w = 1 - w; } if (vox(f + o) != 0) s += w; } // in a loop, or the compiler writes out vox() four more times
            ao = mix(1 / (1 + s * .55), .86, clamp(fp * 1.6 - .2, 0.0, 1.0));
        } else ao = .86;
    } else {
        bool top = ax == 1;
        if (top) {
            col = COLOR[ROOF] * (n.y > 0 ? 1.0 : .8);
            if (n.y > 0) {
                vec2 q = p.xz - vec2(S.xz) * .5;
                float r = length(q), e = min(min(p.x, float(S.x) - p.x), min(p.z, float(S.z) - p.z));
                if (e < 6.0) col = K.trim.rgb;
                else if (K.k[ROOFT] < 0) { col = r < 46.0 ? vec3(.10, .11, .12) : col; float c = clamp(3.0 / fp, 0.0, 1.0); if (abs(r - 40.0) < 2.0 + fp * .5 || (abs(abs(q.x) - 10.0) < 2.5 && abs(q.y) < 16.0) || (abs(q.y) < 2.5 && abs(q.x) < 10.0)) col = mix(col, vec3(.85, .82, .72), c); }
                else if (K.k[ROOFT] == R_BARE + 6) col = mix(col, vec3(.12, .21, .055), step(.5, hf(uint(p.x) >> 4, uint(p.z) >> 4, B.seed)) * step(11.0, e) * .9 + .08);
                else col *= .75 + .5 * hf(uint(p.x) >> 4, uint(p.z) >> 4, B.seed);
            } else { col = K.trim.rgb * .7; if (K.k[UNDER] != 0) { vec2 w = abs(fract(p.xz / vec2(32, 32)) - .5); emit = vec3(1.5, 1.15, .75) * mix(step(.44, w.x) * step(w.y, .37), .09, clamp(fp / 8.0 - .3, 0.0, 1.0)); } }
        } else {
            bool xf = ax == 0;
            int face = xf ? (n.x < 0 ? 0 : 1) : (n.z < 0 ? 2 : 3);
            float u = xf ? p.z : p.x, len = float(xf ? S.z : S.x), v = p.y;
            int iu = clamp(int(u), 0, int(len) - 1), iv = clamp(int(v), 0, S.y - 13), til = pick(iu >> 4, iv >> 4, face);
            float uu = u;
            if (iv < 16 && DOOR[face] >= 0 && iu >= DOOR[face] && iu < DOOR[face] + 16) { til = T_ENTRY; uu -= float(DOOR[face]); }
            vec2 gx = (xf ? dLx.zy : dLx.xy) / 16.0, gy = (xf ? dLy.zy : dLy.xy) / 16.0;
            vec3 dn = -n;
            float dd = max(dot(rd, dn), 1e-4);
            vec2 sl = clamp(vec2(xf ? rd.z : rd.x, rd.y) / dd / 1.6, -1.0, 1.0) + 1.0; // from which side we look
            float bx = floor(sl.x + noise), by = floor(sl.y + fract(noise * 7.13 + .37));
            float lay = float(til * 9) + min(by, 2.0) * 3.0 + min(bx, 2.0);
            vec3 tc = vec3(fract(uu / 16.0), fract(v / 16.0), lay);
            vec4 A = textureGrad(tFar[0], tc, gx, gy), Bc = textureGrad(tFar[1], tc, gx, gy), C = textureGrad(tFar[2], tc, gx, gy);
            Bc.rgb *= Bc.rgb;
            uint h = hs3(uint((iu >> 4) + face * 977), uint(iv >> 4), B.seed + 31u);
            float far = smoothstep(5.0, 18.0, fp); // a whole window is less than a pixel
            float share = litShare(), on = mix(float(h >> 8 & 1023u) / 1024.0 < share || (B.base == 0 && iv >> 4 < K.k[GROW]) ? 1.0 : 0.0, share, far);
            if (far > 0.0) { // from afar whole groups of windows are bright or dark, or a tower at night is one flat slab
                float lv = max(log2(fp / 7.0), 0.0); int g0 = int(lv);
                float a = float(hs3(uint((iu >> 4 >> g0) + face * 977), uint(iv >> 4 >> g0), B.seed + 71u + uint(g0)) & 1023u) / 1024.0;
                float b = float(hs3(uint((iu >> 4 >> (g0 + 1)) + face * 977), uint(iv >> 4 >> (g0 + 1)), B.seed + 72u + uint(g0)) & 1023u) / 1024.0;
                float c = mix(a, b, fract(lv));
                on = mix(on, share * (.12 + 2.6 * c * c), far);
            }
            glass = A.a;
            vec3 lampc = mix(lampColor(h), vec3(1, .78, .52), far);
            col = K.wall.rgb * A.r + K.trim.rgb * A.g + K.acc.rgb * A.b + Bc.rgb * (1 - Bc.a);
            ao = C.b;
            // shading that depends on where it faces was measured with the tile
            vec2 s = (C.rg - 128.0 / 255.0) * 2.0;
            N = normalize(n * max(1 - abs(s.x) - abs(s.y), .15) + (xf ? vec3(0, s.y, s.x) : vec3(s.x, s.y, 0)));
            vec3 neon = mix(K.acc.rgb / max(max(K.acc.r, K.acc.g), K.acc.b), vec3(1, .9, .75), .35);
            bool own = til == 24 || til == 25 || til == 26;
            emit = Bc.a * (own ? signCol(hs3(uint((iu >> 4) + face * 977), uint(iv >> 4), B.seed + 17u) >> 7) * .8 : Bc.r + Bc.g > .05 ? vec3(1, .8, .5) : neon) * mix(.35, 2.0, NIGHT);
            emit += glass * on * lampc * mix(.10, .62, NIGHT) * (.7 + .6 * float(h >> 20 & 255u) / 255.0 * (1 - far) + .3 * far);
            col += glass * K.glass.rgb * .10;
            if (K.k[MEGA] != 0) { // the big pattern, blurred to the size of a pixel
                float P = float(K.k[MEGAP]), w = max(fp * 1.2, .5), z = 0;
                if (K.k[MEGA] == 1) { vec2 a = mod(vec2(u + v, v - u), P); a = min(a, P - a + 12.0); vec2 c = clamp((12.0 - a) / w + .5, 0.0, 1.0) * min(vec2(1), 12.0 / w + .2); z = max(c.x, c.y); }
                else if (K.k[MEGA] == 2) { vec2 a = mod(vec2(u, v), P); vec2 c = clamp((14.0 - a) / w + .5, 0.0, 1.0) * clamp(a / w + .5, 0.0, 1.0); z = max(c.x, c.y); }
                else { float a = mod(u, P); float c = clamp((2.0 - a) / w + .5, 0.0, 1.0) * clamp(a / w + .5, 0.0, 1.0) * min(1.0, 4.0 / w); emit = mix(emit, neon * mix(.3, 2.4, NIGHT), c); }
                if (K.k[MEGA] < 3) { col = mix(col, K.trim.rgb, z); emit *= 1 - z; glass *= 1 - z; ao = mix(ao, 1.0, z); N = normalize(mix(N, n, z)); }
            }
            float cn = float(K.k[CORNER]), e = min(u, len - u);
            if (e < cn) { col = K.trim.rgb; emit = vec3(0); glass = 0; ao = 1; N = n; }
            if ((K.k[TAG] | K.k[WORN]) != 0 && fp < 40.0) { float a = u * VX, L_ = len * VX; if (n.x > 0 || n.z < 0) a = L_ - a; col = mix(skin(col, a, B.base == 0 ? v * VX - .25 : 99.0, L_, 0.0, B.seed + uint(face), fp * VX), col, clamp(glass, 0.0, 1.0)); }
        }
    }

    float sh = ind > 0 ? (fp < .6 ? 1.0 : 0.0) : shadowAt(rel, n, gl_FragCoord.xy);
    if (B.kind == 0u && near && !bare && fp < .6 && sh > 0 && dot(n, FR.sun.xyz) > 0) { // the shade of balconies and ledges, voxel for voxel, and where the sun comes in through the windows
        vec3 l = FR.sun.xyz + vec3(lessThan(abs(FR.sun.xyz), vec3(1e-4))) * 1e-4, il = 1.0 / l, q = p + n * .02;
        ivec3 st = ivec3(sign(l)), c = cell + ivec3(n);
        vec3 tm = (vec3(c) + max(vec3(st), 0.0) - q) * il, dt = abs(il);
        int i = 0, most = ind > 0 ? 64 : 26;
        for (; i < most; i++) {
            if (any(lessThan(c, ivec3(0))) || any(greaterThanEqual(c, S))) break;
            int s = vox(c);
            if (s != 0 && !(s == GLASS && ind > 0)) { sh = 0; break; }
            if (tm.x < tm.y && tm.x < tm.z) { tm.x += dt.x; c.x += st.x; } else if (tm.y < tm.z) { tm.y += dt.y; c.y += st.y; } else { tm.z += dt.z; c.z += st.z; }
        }
        if (ind > 0 && sh > 0) sh = i == most ? 0.0 : shadowAt(rel + l * (min(min(tm.x, tm.y), tm.z) * VX), FR.sun.xyz, gl_FragCoord.xy) * .8;
    }
    vec3 L = light(rel, N, ao, sh, open_);
    if (ind > 0) {
        ivec3 c = cell + ivec3(n);
        int dx = min(c.x, S.x - 1 - c.x), dz = min(c.z, S.z - 1 - c.z), d = min(dx, dz);
        vec3 out_ = dx <= dz ? vec3(c.x < S.x / 2 ? -1 : 1, 0, 0) : vec3(0, 0, c.z < S.z / 2 ? -1 : 1), day = (FR.amb.rgb * openSky(wp + out_ * (float(d) * VX + 9.0)) * .8 + FR.sunC.rgb * .05);
        L = mix(L, lampLight(p, N, c.y >> 4, float(d), day) * ao + FR.sunC.rgb * max(dot(n, FR.sun.xyz), 0.0) * sh + heads(rel, n), ind);
    }
    vec3 o = col * L + emit;
    if (B.kind == 0u && ind == 0 && abs(wp.y - 2.0) < 6.0 && NIGHT > 0) o += col * vec3(1, .75, .45) * NIGHT * .10;
    if (thru && !bare) { // and now the window it was seen through
        n = vec3(0); n[gAx] = -sign(rd[gAx]); rel = vW * gT; glass = 1; sh = 0; open_ = openSky(rel + FR.cam.xyz + n * 11.0 + vec3(0, 2, 0));
        o *= mix(vec3(1), K.glass.rgb * 1.6 + .25, .55);
    }
    if (glass > .02) {
        vec3 r = reflect(view, n);
        r.y = abs(r.y) < .01 ? .01 : r.y;
        float fr = pow(1 - max(dot(-view, n), 0.0), 5.0), k = mix(.10 + .30 * K.glass.a, 1.0, fr) * glass;
        vec3 mr = mirrored(rel, normalize(r), open_, fp < 12.0);
        mr += FR.sunC.rgb * sh * pow(max(dot(r, FR.sun.xyz), 0.0), 600.0) * 12.0;
        if (bare) k = 1;
        o = o * (1 - k * .8) + mr * mix(vec3(1), K.glass.rgb * 2.2, .5 * (1 - fr)) * k;
    }
    oC = vec4(haze(o, rel), 1);
}
