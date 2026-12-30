//# module grounds
// The lands of the games as height pictures: the same hashes, octaves and constants as ggscapes\src\grounds.h.
// Every node takes a place in meters (x to the right, z down the picture, the way the games' maps are drawn) and returns the
// game's height, moved and scaled so that it runs from about 0 to about 1. The two numbers at each return are that move and scale.

const int H_MIX = 0;
const int H_MUL = 1;
const int H_MULF = 2;
const int H_MUL16 = 3;
const int H_DINGLE = 4;
const int H_MEE = 5;
const int H_XZ = 6;
const int H_SKI = 7;
const float TAU = 6.2831853;

float sst(float a, float b, float x) {
    float t = clamp((x - a) / (b - a), 0.0, 1.0);
    return t * t * (3.0 - 2.0 * t);
}
int wrapi(int a, int n) { return a - n * int(floor(float(a) / float(n))); }
uint hashTwo(int x, int y, uint s) {
    uint h = s ^ (uint(x) * 0x27d4eb2du) ^ (uint(y) * 0x165667b1u);
    h ^= h >> 15u;
    h *= 0x85ebca6bu;
    h ^= h >> 13u;
    h *= 0xc2b2ae35u;
    h ^= h >> 16u;
    return h;
}
float cellHash(int kind, int x, int y, uint s) {
    if (kind == H_MIX) return float(hashTwo(x, y, s) >> 8u) * (1.0 / 16777216.0);
    if (kind == H_SKI) return float(hashTwo(x, y, s) & 0xffffffu) / 16777216.0;
    uint h;
    if (kind == H_XZ) {
        h = s ^ (uint(x) * 0x27d4eb2du) ^ (uint(y) * 0x9E3779B1u);
        h ^= h >> 15u;
        h *= 0x85ebca6bu;
        h ^= h >> 13u;
        h *= 0xc2b2ae35u;
        h ^= h >> 16u;
        return float(h >> 8u) * (1.0 / 16777216.0);
    }
    h = uint(x) * 374761393u + uint(y) * 668265263u;
    if (kind == H_MEE) h += s * 2147483647u + 1013904223u;
    else if (kind != H_DINGLE) h += s * 2246822519u;
    h = (h ^ (h >> 13u)) * 1274126177u;
    h ^= h >> 16u;
    if (kind == H_MUL) return float(h >> 8u) * (1.0 / 16777216.0);
    if (kind == H_MULF) return float(h) * (1.0 / 4294967296.0);
    if (kind == H_MUL16) return float(h & 0xffffu) / 65535.0;
    return float(h & 0xffffffu) / 16777216.0;
}
float vn(int kind, float x, float y, uint s) {
    float fx = floor(x), fy = floor(y), u = x - fx, v = y - fy;
    int i = int(fx), j = int(fy);
    u = u * u * (3.0 - 2.0 * u);
    v = v * v * (3.0 - 2.0 * v);
    return mix(mix(cellHash(kind, i, j, s), cellHash(kind, i + 1, j, s), u), mix(cellHash(kind, i, j + 1, s), cellHash(kind, i + 1, j + 1, s), u), v);
}
float fbmK(int kind, float x, float y, uint s, int oct, uint salt, float ox, float oy) {
    float sum = 0.0, a = 0.5, n = 0.0;
    for (int i = 0; i < oct; i++) {
        sum += vn(kind, x, y, s + uint(i) * salt) * a;
        n += a;
        a *= 0.5;
        x = x * 2.03 + ox;
        y = y * 2.03 + oy;
    }
    return sum / n;
}
float mix4(float x, float y, uint s, int oct) { return fbmK(H_MIX, x, y, s, oct, 101u, 0.0, 0.0); }
float flie4(float x, float y, uint s, int oct) { return fbmK(H_MIX, x, y, s, oct, 31u, 7.1, -3.7); }

// awalk's and carland's, with the smoother curve
float vnD(float x, float y, uint s) {
    float fx = floor(x), fy = floor(y), u = x - fx, v = y - fy;
    int i = int(fx), j = int(fy);
    u = u * u * u * (u * (u * 6.0 - 15.0) + 10.0);
    v = v * v * v * (v * (v * 6.0 - 15.0) + 10.0);
    return mix(mix(cellHash(H_MIX, i, j, s), cellHash(H_MIX, i + 1, j, s), u), mix(cellHash(H_MIX, i, j + 1, s), cellHash(H_MIX, i + 1, j + 1, s), u), v);
}
float fbmD(float x, float y, uint s, int oct) {
    float sum = 0.0, a = 0.5, n = 0.0;
    for (int i = 0; i < oct; i++) {
        sum += a * vnD(x, y, s + uint(i) * 1013u);
        n += a;
        a *= 0.5;
        x = x * 2.03 + 17.1;
        y = y * 2.03 - 9.7;
    }
    return sum / n;
}
float ridgedD(float x, float y, uint s, int oct) {
    float sum = 0.0, a = 0.5, n = 0.0, w = 1.0;
    for (int i = 0; i < oct; i++) {
        float v = 1.0 - abs(vnD(x, y, s + uint(i) * 7919u) * 2.0 - 1.0);
        v *= v;
        sum += a * v * w;
        w = clamp(v * 1.6, 0.0, 1.0);
        n += a;
        a *= 0.5;
        x = x * 2.1 + 3.3;
        y = y * 2.1 - 5.1;
    }
    return sum / n;
}
uint seedOf(float s) { return uint(max(s, 0.0) + 0.5); }

// ---- murk
float murkFade(float t) { return t * t * t * (t * (t * 6.0 - 15.0) + 10.0); }
float murkGrad(uint h, float gx, float gy) {
    float a = float(h & 0xffffu) * (TAU / 65536.0);
    return cos(a) * gx + sin(a) * gy;
}
float murkNoise(float x, float y, int per, uint sd) {
    int ix = int(floor(x)), iy = int(floor(y));
    int x0 = wrapi(ix, per), y0 = wrapi(iy, per), x1 = wrapi(x0 + 1, per), y1 = wrapi(y0 + 1, per);
    float fx = x - float(ix), fy = y - float(iy), u = murkFade(fx), v = murkFade(fy);
    return mix(mix(murkGrad(hashTwo(x0, y0, sd), fx, fy), murkGrad(hashTwo(x1, y0, sd), fx - 1.0, fy), u),
               mix(murkGrad(hashTwo(x0, y1, sd), fx, fy - 1.0), murkGrad(hashTwo(x1, y1, sd), fx - 1.0, fy - 1.0), u), v) * 1.5;
}
float murkLand(float x, float z, uint s, float big, float rough, float bend) {
    float u = x / 512.0, v = z / 512.0;
    float wu = u + bend * murkNoise(u * 4.0, v * 4.0, 4, s + 11u), wv = v + bend * murkNoise(u * 4.0, v * 4.0, 4, s + 12u);
    return murkNoise(wu * 4.0, wv * 4.0, 4, s + 1u) * 19.0 * big + murkNoise(wu * 8.0, wv * 8.0, 8, s + 2u) * 10.0 + murkNoise(u * 20.0, v * 20.0, 20, s + 3u) * 2.2 * rough;
}

//# node murk_hills | Misty hills | Grounds | murk
//# about Soft hills that repeat after 512 meters.
//# use picture
//# knob scale Meters_across 20 4000 700
//# knob offx Move_x -1000 1000 0
//# knob offy Move_y -1000 1000 0
//# knob seed Seed 0 999 1 1
//# knob big Big_hills 0 2 1
//# knob rough Roughness 0 6 1
//# knob bend Bend 0 0.2 0.035
float murk_hills(vec3 p, float scale, float offx, float offy, float seed, float big, float rough, float bend) {
    float x = p.x * scale + offx, z = offy - p.y * scale;
    uint s = seedOf(seed);
    float h = murkLand(x, z, s, big, rough, bend) + murkNoise(x / 8.0, z / 8.0, 64, s + 4u) * 0.35 * rough;
    return (h + 24.0) / 48.0;
}

//# node murk_frost | Frozen hills | Grounds | murk
//# about Steeper hills under snow, repeating after 512 meters.
//# use picture
//# knob scale Meters_across 20 4000 700
//# knob offx Move_x -1000 1000 0
//# knob offy Move_y -1000 1000 0
//# knob seed Seed 0 999 1 1
//# knob big Big_hills 0 2 1
//# knob rough Roughness 0 6 1
//# knob bend Bend 0 0.2 0.035
float murk_frost(vec3 p, float scale, float offx, float offy, float seed, float big, float rough, float bend) {
    float x = p.x * scale + offx, z = offy - p.y * scale;
    uint s = seedOf(seed) * 31u + 7u;
    float h = murkLand(x, z, s, big, rough, bend) * 1.2 + murkNoise(x / 8.0, z / 8.0, 64, s + 4u) * 0.35 * rough;
    return (h + 28.0) / 56.0;
}

// ---- carpet: repeats every 384 m
float carpetF(float x, float z, int per, uint s, int oct) {
    float sum = 0.0, a = 0.5, n = 0.0;
    for (int i = 0; i < oct; i++) {
        float u = x / 384.0 * float(per), v = z / 384.0 * float(per), fx = floor(u), fy = floor(v), q = u - fx, r = v - fy;
        int x0 = wrapi(int(fx), per), y0 = wrapi(int(fy), per), x1 = wrapi(int(fx) + 1, per), y1 = wrapi(int(fy) + 1, per);
        uint sd = s + uint(i) * 1013u;
        q = q * q * (3.0 - 2.0 * q);
        r = r * r * (3.0 - 2.0 * r);
        sum += a * mix(mix(cellHash(H_MUL, x0, y0, sd), cellHash(H_MUL, x1, y0, sd), q), mix(cellHash(H_MUL, x0, y1, sd), cellHash(H_MUL, x1, y1, sd), q), r);
        n += a;
        a *= 0.5;
        per *= 2;
    }
    return sum / n;
}
float carpetRidge(float x, float z, int per, uint sd) { return 1.0 - abs(2.0 * carpetF(x, z, per, sd, 3) - 1.0); }

//# node carpet_land | Land and sea | Grounds | carpet
//# about Islands and mountain ridges for flying a carpet over, repeating after 384 meters.
//# use picture
//# knob scale Meters_across 20 3000 600
//# knob offx Move_x -1000 1000 0
//# knob offy Move_y -1000 1000 0
//# knob seed Seed 0 999 1 1
//# knob hills Hills 0 2 1
//# knob ridge Ridges 0 60 18
float carpet_land(vec3 p, float scale, float offx, float offy, float seed, float hills, float ridge) {
    float x = p.x * scale + offx, z = offy - p.y * scale;
    uint s = seedOf(seed);
    float r = carpetRidge(x, z, 5, s + 77u);
    float h = (carpetF(x, z, 3, s, 5) - 0.42) * 70.0 * hills + r * r * ridge - 4.0;
    return (h + 20.0) / 58.0;
}

//# node carpet_cave | Cave floor | Grounds | carpet
//# about The plan of a cave with chambers, passages, lakes and rivers; the solid rock between them is high.
//# use picture
//# knob scale Meters_across 20 3000 500
//# knob offx Move_x -1000 1000 0
//# knob offy Move_y -1000 1000 0
//# knob seed Seed 0 999 1 1
//# knob room Bigger_rooms -0.2 0.2 0
//# knob rock Rock_height 0 60 20
//# knob water Lakes_and_rivers 0 1 1
float carpet_cave(vec3 p, float scale, float offx, float offy, float seed, float room, float rock, float water) {
    float x = p.x * scale + offx, z = offy - p.y * scale;
    uint s = seedOf(seed);
    float o = max(sst(0.44, 0.56, carpetF(x, z, 6, s + 5u, 3) + room), max(sst(0.82, 0.9, carpetRidge(x, z, 4, s + 9u)), sst(0.85, 0.92, carpetRidge(x, z, 5, s + 13u))));
    float base = (carpetF(x, z, 3, s + 1u, 3) - 0.5) * 12.0, gap = o * (26.0 + 18.0 * carpetF(x, z, 8, s + 3u, 2));
    float h = base + 1.0 - gap * 0.22 + (carpetF(x, z, 24, s + 4u, 2) - 0.5) * 2.5 * o;
    float lake = sst(0.54, 0.62, carpetF(x, z, 4, s + 41u, 3)) * sst(0.3, 0.7, o);
    float river = max(sst(0.93, 0.97, carpetRidge(x, z, 3, s + 57u)), sst(0.95, 0.98, carpetRidge(x, z, 4, s + 63u)));
    h = mix(h, min(h, -8.0), lake * water);
    h = mix(h, min(h, -7.0), river * water);
    return (h + (1.0 - o) * rock + 13.0) / 38.0;
}

// ---- coastr: six lands over the same three noises
float coastF(float x, float z, int oct, uint s) {
    float sum = 0.0, a = 1.0, n = 0.0;
    for (int i = 0; i < oct; i++) {
        sum += (vn(H_MULF, x, z, s + uint(i) * 101u) * 2.0 - 1.0) * a;
        n += a;
        a *= 0.5;
        x = x * 2.03 + 17.1;
        z = z * 2.03 - 9.3;
    }
    return sum / n;
}
// x: the wide land, y: the detail, z: the ridges
vec3 coastParts(float x, float z, uint s) {
    float r = 1.0 - abs(coastF(x * 0.0042, z * 0.0042, 3, s + 3u));
    return vec3(coastF(x * 0.0021, z * 0.0021, 4, s), coastF(x * 0.012, z * 0.012, 3, s + 7u), r * r);
}

//# node coast_meadow | Coast meadow | Grounds | coastr
//# about Wide gentle meadow hills.
//# use picture
//# knob scale Meters_across 50 20000 2500
//# knob offx Move_x -10000 10000 0
//# knob offy Move_y -10000 10000 0
//# knob seed Seed 0 999 1 1
//# knob hills Hill_height 0 90 30
//# knob rough Roughness 0 30 4
float coast_meadow(vec3 p, float scale, float offx, float offy, float seed, float hills, float rough) {
    vec3 c = coastParts(p.x * scale + offx, offy - p.y * scale, seedOf(seed));
    return (10.0 + hills * c.x + rough * c.y + 9.0) / 38.0;
}

//# node coast_desert | Stepped desert | Grounds | coastr
//# about Table hills with flat steps of 13 meters.
//# use picture
//# knob scale Meters_across 50 20000 2500
//# knob offx Move_x -10000 10000 0
//# knob offy Move_y -10000 10000 0
//# knob seed Seed 0 999 1 1
//# knob hills Hill_height 0 90 34
//# knob ridge Ridge_height 0 60 18
//# knob tread Step_height 2 40 13
//# knob rough Roughness 0 10 1.5
float coast_desert(vec3 p, float scale, float offx, float offy, float seed, float hills, float ridge, float tread, float rough) {
    vec3 c = coastParts(p.x * scale + offx, offy - p.y * scale, seedOf(seed));
    float m = 14.0 + hills * c.x + ridge * c.z, f = floor(m / tread);
    float h = f * tread + sst(0.7, 1.0, m / tread - f) * tread + rough * c.y;
    return (h + 2.0) / 50.0;
}

//# node coast_tundra | Tundra ridges | Grounds | coastr
//# about Cold land with long high ridges.
//# use picture
//# knob scale Meters_across 50 20000 2500
//# knob offx Move_x -10000 10000 0
//# knob offy Move_y -10000 10000 0
//# knob seed Seed 0 999 1 1
//# knob hills Hill_height 0 90 40
//# knob ridge Ridge_height 0 150 75
//# knob rough Roughness 0 30 6
float coast_tundra(vec3 p, float scale, float offx, float offy, float seed, float hills, float ridge, float rough) {
    vec3 c = coastParts(p.x * scale + offx, offy - p.y * scale, seedOf(seed));
    return (16.0 + hills * c.x + ridge * c.z + rough * c.y - 12.0) / 104.0;
}

//# node coast_neon | Neon terraces | Grounds | coastr
//# about Flat plates at a few heights with sharp edges.
//# use picture
//# knob scale Meters_across 50 20000 2500
//# knob offx Move_x -10000 10000 0
//# knob offy Move_y -10000 10000 0
//# knob seed Seed 0 999 1 1
//# knob plates Plates 1 16 5 1
//# knob rough Roughness 0 10 1.5
float coast_neon(vec3 p, float scale, float offx, float offy, float seed, float plates, float rough) {
    vec3 c = coastParts(p.x * scale + offx, offy - p.y * scale, seedOf(seed));
    float h = 2.0 + floor((c.x * 0.5 + 0.5) * plates) * 45.0 / plates + rough * c.y;
    return (h - 2.0) / 37.0;
}

//# node coast_volcano | Volcanic ridges | Grounds | coastr
//# about Rough black land with ridges over it.
//# use picture
//# knob scale Meters_across 50 20000 2500
//# knob offx Move_x -10000 10000 0
//# knob offy Move_y -10000 10000 0
//# knob seed Seed 0 999 1 1
//# knob hills Hill_height 0 90 38
//# knob ridge Ridge_height 0 150 50
//# knob rough Roughness 0 30 9
float coast_volcano(vec3 p, float scale, float offx, float offy, float seed, float hills, float ridge, float rough) {
    vec3 c = coastParts(p.x * scale + offx, offy - p.y * scale, seedOf(seed));
    return (6.0 + hills * c.x + ridge * c.z + rough * c.y) / 78.0;
}

//# node coast_autumn | Autumn hills | Grounds | coastr
//# about Rounded woodland hills.
//# use picture
//# knob scale Meters_across 50 20000 2500
//# knob offx Move_x -10000 10000 0
//# knob offy Move_y -10000 10000 0
//# knob seed Seed 0 999 1 1
//# knob hills Hill_height 0 90 36
//# knob rough Roughness 0 30 6
float coast_autumn(vec3 p, float scale, float offx, float offy, float seed, float hills, float rough) {
    vec3 c = coastParts(p.x * scale + offx, offy - p.y * scale, seedOf(seed));
    return (14.0 + hills * c.x + rough * c.y + 9.0) / 46.0;
}

//# node dingle_hollow | Hollow with a stream | Grounds | dingle
//# about A round hollow with a small stream winding through its floor.
//# use picture
//# knob scale Meters_across 10 1000 320
//# knob offx Move_x -300 300 0
//# knob offy Move_y -300 300 0
//# knob deep Depth 0 60 26
//# knob lumps Lumps 0 12 3.2
//# knob stream Stream_depth 0 8 1.3
float dingle_hollow(vec3 p, float scale, float offx, float offy, float deep, float lumps, float stream) {
    float x = p.x * scale + offx, z = offy - p.y * scale, r = sqrt(x * x + z * z), dc = z - (12.0 * sin(x / 37.0) - 6.0);
    float h = 26.0 - deep * (1.0 - sst(30.0, 135.0, r)) + (vn(H_DINGLE, x / 23.0, z / 23.0, 0u) - 0.5) * lumps;
    h += (vn(H_DINGLE, x / 7.1, z / 7.1, 0u) - 0.5) * 0.7 - stream * exp(-dc * dc / 5.0) * sst(64.0, 46.0, r);
    return (h + 3.0) / 31.0;
}

// ---- divers
//# node divers_farm | Farmland and river | Grounds | divers
//# about Mild farm country with a wide river bending through it.
//# use picture
//# knob scale Meters_across 100 30000 5000
//# knob offx Move_x -10000 10000 0
//# knob offy Move_y -10000 10000 0
//# knob seed Seed 0 9999 1201 1
//# knob hills Hill_height 0 200 70
//# knob river River_width 0.01 4 1
float divers_farm(vec3 p, float scale, float offx, float offy, float seed, float hills, float river) {
    float x = p.x * scale + offx, z = offy - p.y * scale;
    uint s = seedOf(seed);
    float h = 25.0 + hills * mix4(x / 1400.0, z / 1400.0, s, 4) + 10.0 * mix4(x / 260.0, z / 260.0, s + 9u, 3);
    float d = abs(z - (520.0 * sin(x / 1300.0) + 950.0 + 120.0 * sin(x / 410.0)));
    h = mix(-8.0, h, sst(28.0 * river, 140.0 * river, d));
    return (h + 8.0) / 98.0;
}

//# node divers_mesa | Mesas and canyons | Grounds | divers
//# about Table mountains in two storeys, cut by canyons.
//# use picture
//# knob scale Meters_across 100 30000 5000
//# knob offx Move_x -10000 10000 0
//# knob offy Move_y -10000 10000 0
//# knob seed Seed 0 9999 7713 1
//# knob much More_mesas -0.2 0.2 0
//# knob tall Mesa_height 0 400 210
//# knob upper Second_storey 0 300 130
//# knob canyon Canyon_depth 0 200 55
float divers_mesa(vec3 p, float scale, float offx, float offy, float seed, float much, float tall, float upper, float canyon) {
    float x = p.x * scale + offx, z = offy - p.y * scale;
    uint s = seedOf(seed);
    float n = mix4(x / 1100.0, z / 1100.0, s, 4) + much;
    float h = 30.0 + 25.0 * mix4(x / 420.0, z / 420.0, s + 3u, 3) + sst(0.54, 0.57, n) * tall + sst(0.66, 0.685, n) * upper;
    h -= sst(0.86, 0.95, 1.0 - abs(2.0 * mix4(x / 900.0 + 40.0, z / 900.0, s + 7u, 3) - 1.0)) * canyon;
    return (h + 20.0) / 410.0;
}

//# node divers_isles | Tropical isles | Grounds | divers
//# about Islands rising out of a flat sea floor, with a small one in the middle.
//# use picture
//# knob scale Meters_across 100 40000 8000
//# knob offx Move_x -20000 20000 0
//# knob offy Move_y -20000 20000 0
//# knob seed Seed 0 9999 5150 1
//# knob sea Sea_level 0.3 0.8 0.53
//# knob steep Height 100 3000 1100
//# toggle home Island_in_the_middle 1
float divers_isles(vec3 p, float scale, float offx, float offy, float seed, float sea, float steep, float home) {
    float x = p.x * scale + offx, z = offy - p.y * scale;
    uint s = seedOf(seed);
    float h = (mix4(x / 1500.0, z / 1500.0, s, 5) - sea) * steep + 14.0 * mix4(x / 200.0, z / 200.0, s + 5u, 2), d = sqrt(x * x + z * z);
    if (home > 0.5) h = max(h, mix(18.0, -40.0, sst(260.0, 640.0, d)) + 6.0 * mix4(x / 90.0, z / 90.0, s + 2u, 2));
    return (max(-45.0, h) + 45.0) / 330.0;
}

//# node divers_peaks | Sharp peaks | Grounds | divers
//# about High mountains with sharp crests.
//# use picture
//# knob scale Meters_across 100 40000 7000
//# knob offx Move_x -20000 20000 0
//# knob offy Move_y -20000 20000 0
//# knob seed Seed 0 9999 3307 1
//# knob keep Roughness 0.2 0.8 0.5
//# knob sharp Steepness 0.5 5 2
float divers_peaks(vec3 p, float scale, float offx, float offy, float seed, float keep, float sharp) {
    float x = p.x * scale + offx, z = offy - p.y * scale, rg = 0.0, a = 1.0, f = 1.0 / 1500.0, n = 0.0;
    uint s = seedOf(seed);
    for (int i = 0; i < 5; i++) {
        float r = 1.0 - abs(2.0 * vn(H_MIX, x * f, z * f, s + uint(i) * 31u) - 1.0);
        rg += r * r * a;
        n += a;
        a *= keep;
        f *= 2.1;
    }
    rg /= n;
    float h = 650.0 + 1700.0 * pow(rg, sharp) + 80.0 * mix4(x / 300.0, z / 300.0, s + 11u, 2);
    return (h - 650.0) / 1450.0;
}

//# node divers_plain | River plain | Grounds | divers
//# about Almost flat land with a river, the kind a city gets built on.
//# use picture
//# knob scale Meters_across 100 40000 7000
//# knob offx Move_x -20000 20000 0
//# knob offy Move_y -20000 20000 0
//# knob seed Seed 0 9999 9091 1
//# knob bumps Bumps 0 60 8
//# knob river River_width 0.01 8 1
float divers_plain(vec3 p, float scale, float offx, float offy, float seed, float bumps, float river) {
    float x = p.x * scale + offx, z = offy - p.y * scale;
    float h = 6.0 + bumps * mix4(x / 2200.0, z / 2200.0, seedOf(seed), 3), d = abs(x - (700.0 * sin(z / 2100.0) + 1350.0));
    h = mix(-8.0, h, sst(40.0 * river, 90.0 * river, d));
    return (h + 8.0) / 21.0;
}

//# node flie_island | Forty kilometer island | Grounds | flie
//# about One big island with a mountain range, a bay, a smaller island and a flat place for an airfield.
//# use picture
//# knob scale Meters_across 1000 80000 40000
//# knob offx Move_x -20000 20000 0
//# knob offy Move_y -20000 20000 0
//# knob seed Seed 0 999 0 1
//# knob mount Mountain_height 0 2 1
//# knob hills Hill_height 0 4 1
//# knob ragged Ragged_coast 0 3 1
float flie_island(vec3 p, float scale, float offx, float offy, float seed, float mount, float hills, float ragged) {
    float x = p.x * scale + offx, z = offy - p.y * scale;
    uint s = seedOf(seed);
    float r = sqrt(x * x + z * z) + (flie4(x / 6000.0, z / 6000.0, s + 5u, 3) - 0.5) * 5000.0 * ragged, land = 1.0 - sst(12500.0, 16500.0, r);
    float sea = sst(-5200.0, -7600.0, x + (flie4(z / 4000.0, 3.3, s + 7u, 4) - 0.5) * 3600.0 * ragged);
    float hb = 30.0 + 260.0 * pow(flie4(x / 5200.0, z / 5200.0, s + 11u, 6), 1.6) * 1.6 * hills;
    float mt = 1.0 - sst(1800.0, 8500.0, sqrt((x - 10200.0) * (x - 10200.0) / 1.44 + (z - 5200.0) * (z - 5200.0)));
    float rn = 1.0 - abs(2.0 * flie4(x / 2600.0, z / 2600.0, s + 21u, 5) - 1.0);
    float h = mix(-60.0, hb + mt * (700.0 + 1700.0 * rn * rn) * mt * mount, sst(0.0, 1.0, land * (1.0 - sea)));
    float di = sqrt((x + 12500.0) * (x + 12500.0) + (z - 3800.0) * (z - 3800.0)) + (flie4(x / 1500.0, z / 1500.0, s + 31u, 3) - 0.5) * 1200.0 * ragged;
    h = max(h, mix(-60.0, 20.0 + 140.0 * flie4(x / 1400.0, z / 1400.0, s + 33u, 4) * sst(1800.0, 600.0, di), 1.0 - sst(1500.0, 3400.0, di)));
    float dl = sqrt((x + 5300.0) * (x + 5300.0) + (z + 8900.0) * (z + 8900.0)) + (flie4(x / 900.0, z / 900.0, s + 41u, 3) - 0.5) * 500.0;
    h = mix(h, min(h, 56.0), 1.0 - sst(500.0, 1500.0, dl));
    return (h + 60.0) / 2500.0;
}

// ---- johnjohn and satisfy share this noise, -1 to 1
float meatN(float x, float z, uint s) { return vn(H_XZ, x, z, s) * 2.0 - 1.0; }
float meatF(float x, float z, int oct, uint s) {
    float sum = 0.0, a = 1.0, n = 0.0;
    for (int i = 0; i < oct; i++) {
        sum += meatN(x, z, s + uint(i) * 1013u) * a;
        n += a;
        a *= 0.5;
        x *= 2.03;
        z *= 2.03;
    }
    return sum / n;
}

//# node meat_land | Meat land | Grounds | johnjohn
//# about Swollen flesh with bulges, tumors, bone plateaus and gut valleys.
//# use picture
//# knob scale Meters_across 20 5000 900
//# knob offx Move_x -5000 5000 0
//# knob offy Move_y -5000 5000 0
//# knob seed Seed 0 9999 1337 1
//# knob bulges Bulges 0 50 16
//# knob tumors Tumors 0 40 9
//# knob bones Bone_height 0 40 11
float meat_land(vec3 p, float scale, float offx, float offy, float seed, float bulges, float tumors, float bones) {
    float x = p.x * scale + offx, z = offy - p.y * scale;
    uint s = seedOf(seed);
    float n1 = meatF(x * 0.0105, z * 0.0105, 4, s), n2 = meatN(x * 0.033 + 40.0, z * 0.033 - 17.0, s + 7u), n3 = meatF(x * 0.003, z * 0.003, 2, s + 99u);
    float bulge = max(0.0, n2);
    bulge = bulge * bulge * bulges;
    float h = 29.0 + n1 * 13.0 + bulge + n3 * 9.0;
    float t = meatF(x * 0.0032 + 11.0, z * 0.0032 - 7.0, 3, s + 500u), u = meatF(x * 0.0032 - 40.0, z * 0.0032 + 23.0, 3, s + 600u);
    float gut = sst(0.12, 0.24, t), bone = sst(-0.14, -0.26, t), tum = sst(0.15, 0.28, u) * (1.0 - gut) * (1.0 - bone);
    float lump = max(0.0, meatN(x * 0.09, z * 0.09, s + 13u)), hT = h + lump * lump * tumors + 2.0;
    h = mix(h, 24.5 + n1 * 5.0 + bulge * 0.25, gut);
    h = mix(h, 31.0 + bones * sst(-0.1, 0.15, n2) + n1 * 6.0, bone);
    h = clamp(mix(h, hT, tum), 4.0, 66.0) - 25.0;
    return (h + 9.0) / 36.0;
}

// ---- mee-channel
float meeF(float x, float y, uint s) {
    float a = 0.5, r = 0.0;
    for (int i = 0; i < 4; i++) {
        r += a * vn(H_MEE, x, y, s + uint(i));
        x *= 2.03;
        y *= 2.03;
        a *= 0.5;
    }
    return r;
}
float meeRaw(float q, float z, uint s, float hills, float rough) {
    return (meeF(q * 0.013 + 9.0, z * 0.013, s + 3u) - 0.47) * hills + (meeF(q * 0.06, z * 0.06, s + 7u) - 0.47) * rough;
}

//# node mee_wood | Forest trail | Grounds | mee-channel
//# about A forest floor with a smooth winding trail through it.
//# use picture
//# knob scale Meters_across 10 2000 220
//# knob offx Move_x -2000 2000 0
//# knob offy Move_y -2000 2000 0
//# knob seed Seed 0 999 0 1
//# knob hills Hill_height 0 50 17
//# knob rough Roughness 0 12 1.6
//# knob trail Trail_width 0 6 1
float mee_wood(vec3 p, float scale, float offx, float offy, float seed, float hills, float rough, float trail) {
    float x = p.x * scale + offx, z = offy - p.y * scale, tx = 13.0 * sin(z * 0.021) + 5.0 * sin(z * 0.049 + 1.0);
    uint s = seedOf(seed);
    float w = max(trail, 0.001), k = sst(1.5 * w, 11.0 * w, abs(x - tx));
    float h = mix(meeRaw(tx, z, s, hills, rough) * 0.75 - 0.10, meeRaw(x, z, s, hills, rough), k);
    return (h + 6.0) / 12.0;
}

// ---- mindfuck-sp: the island, from its drawn coastline
const vec2 COAST[59] = vec2[59](
    vec2(100.0, 395.0), vec2(150.0, 352.0), vec2(220.0, 345.0), vec2(300.0, 372.0), vec2(380.0, 385.0), vec2(450.0, 370.0), vec2(505.0, 335.0), vec2(540.0, 300.0),
    vec2(565.0, 262.0), vec2(582.0, 210.0), vec2(590.0, 150.0), vec2(592.0, 100.0), vec2(600.0, 80.0), vec2(625.0, 82.0), vec2(660.0, 100.0),
    vec2(700.0, 130.0), vec2(735.0, 170.0), vec2(765.0, 215.0), vec2(770.0, 245.0), vec2(745.0, 265.0), vec2(715.0, 290.0), vec2(690.0, 320.0), vec2(688.0, 360.0),
    vec2(705.0, 400.0), vec2(735.0, 430.0), vec2(745.0, 455.0), vec2(720.0, 485.0), vec2(740.0, 530.0), vec2(770.0, 575.0), vec2(810.0, 605.0),
    vec2(860.0, 625.0), vec2(900.0, 645.0), vec2(925.0, 690.0), vec2(950.0, 760.0), vec2(975.0, 830.0), vec2(985.0, 880.0), vec2(960.0, 915.0), vec2(905.0, 925.0),
    vec2(860.0, 890.0), vec2(825.0, 835.0), vec2(790.0, 780.0), vec2(750.0, 745.0), vec2(700.0, 725.0), vec2(640.0, 720.0), vec2(580.0, 700.0),
    vec2(520.0, 690.0), vec2(465.0, 710.0), vec2(420.0, 750.0), vec2(370.0, 775.0), vec2(300.0, 800.0), vec2(240.0, 830.0), vec2(180.0, 850.0), vec2(125.0, 845.0),
    vec2(95.0, 800.0), vec2(90.0, 720.0), vec2(100.0, 640.0), vec2(115.0, 560.0), vec2(120.0, 500.0), vec2(110.0, 450.0));
const vec4 HUMPS[7] = vec4[7](vec4(470.0, 560.0, 13.0, 75.0), vec4(230.0, 560.0, 9.0, 55.0), vec4(600.0, 670.0, 6.0, 40.0), vec4(880.0, 820.0, 10.0, 38.0),
    vec4(650.0, 170.0, 5.0, 45.0), vec4(600.0, 300.0, 4.0, 30.0), vec4(330.0, 700.0, 5.0, 40.0));
vec2 mindPos(float a, float b) { return vec2((a - 540.0) * 0.5, (b - 520.0) * 0.5); }
float segSq(vec2 q, vec2 a, vec2 b) {
    vec2 e = b - a;
    float t = clamp(dot(q - a, e) / max(dot(e, e), 0.000001), 0.0, 1.0);
    vec2 r = a + e * t - q;
    return dot(r, r);
}
float mindF(float a, float b, uint s) {
    float sum = 0.0, k = 0.5, q = 1.0;
    for (int i = 0; i < 4; i++) {
        sum += k * vn(H_MIX, a * q, b * q, s + uint(i) * 77u);
        k *= 0.5;
        q *= 2.03;
    }
    return sum;
}

//# node mind_island | Drawn island | Grounds | mindfuck-sp
//# about One island with a hand drawn coast, hills, cliffs and beaches.
//# use picture
//# knob scale Meters_across 20 2000 500
//# knob offx Move_x -500 500 0
//# knob offy Move_y -500 500 0
//# knob hills Hill_height 0 4 1
//# knob ragged Ragged_coast 0 40 9
//# knob rough Roughness 0 6 1
float mind_island(vec3 p, float scale, float offx, float offy, float hills, float ragged, float rough) {
    vec2 q = vec2(p.x * scale + offx, offy - p.y * scale);
    float x = q.x, z = q.y, best = 1000000000.0;
    bool inside = false;
    vec2 a = mindPos(COAST[58].x, COAST[58].y);
    for (int i = 0; i < 59; i++) {
        vec2 b = mindPos(COAST[i].x, COAST[i].y);
        if ((a.y > z) != (b.y > z)) {
            if (x < (b.x - a.x) * (z - a.y) / (b.y - a.y) + a.x) inside = !inside;
        }
        best = min(best, segSq(q, a, b));
        a = b;
    }
    float sd = (inside ? sqrt(best) : -sqrt(best)) + (mindF(x * 0.04, z * 0.04, 1u) - 0.5) * ragged, h;
    if (sd < 0.0) {
        h = -1.2 - clamp(-sd * 0.16, 0.0, 10.0) + (mindF(x * 0.05, z * 0.05, 9u) - 0.5) * 1.5 * rough;
    } else {
        h = 0.6 + mix(clamp(sd / 28.0, 0.0, 1.0) * 5.0, clamp(sd / 7.0, 0.0, 1.0) * 7.0, sst(640.0, 740.0, z / 0.5 + 520.0));
        for (int i = 0; i < 7; i++) {
            vec2 e = q - mindPos(HUMPS[i].x, HUMPS[i].y);
            h += HUMPS[i].z * hills * exp(-dot(e, e) / (HUMPS[i].w * HUMPS[i].w)) * sst(0.0, 14.0, sd);
        }
        h += ((mindF(x * 0.03, z * 0.03, 3u) - 0.5) * 3.0 * sst(0.0, 20.0, sd) + (mindF(x * 0.15, z * 0.15, 4u) - 0.5) * 0.8) * rough;
        float beach = sqrt(min(segSq(q, mindPos(160.0, 352.0), mindPos(530.0, 318.0)), segSq(q, mindPos(718.0, 480.0), mindPos(800.0, 605.0))));
        h = mix(h, 0.35 + sd * 0.07, (1.0 - sst(14.0, 34.0, beach)) * (1.0 - sst(10.0, 30.0, sd)));
    }
    return (h + 12.0) / 34.0;
}

//# node pevil_pit | Pit among mountains | Grounds | pevil
//# about Hills with a round pit in the middle and mountains around the outside.
//# use picture
//# knob scale Meters_across 10 2000 540
//# knob offx Move_x -500 500 0
//# knob offy Move_y -500 500 0
//# knob seed Seed 0 999 0 1
//# knob hills Hill_height 0 80 26
//# knob wall Mountains_around 0 120 38
//# knob pit Pit_depth 0 40 3.5
float pevil_pit(vec3 p, float scale, float offx, float offy, float seed, float hills, float wall, float pit) {
    float x = p.x * scale + offx, z = offy - p.y * scale, d = sqrt(x * x + z * z);
    uint s = seedOf(seed);
    float h = mix4(x / 95.0 + 3.1, z / 95.0 - 7.2, 1234u + s, 4) * hills - 11.0 + mix4(x / 23.0, z / 23.0, 777u + s, 3) * 3.5;
    h += sst(216.0, 254.0, max(abs(x), abs(z))) * wall;
    float mid = mix4(3.1, -7.2, 1234u + s, 4) * hills - 11.0 + mix4(0.0, 0.0, 777u + s, 3) * 3.5;
    h = mix(h, mid, sst(40.0, 22.0, d));
    h = h - sst(16.0, 0.0, d) * pit + sst(10.0, 15.0, d) * sst(22.0, 16.0, d) * 1.8;
    return (h + 9.0) / 56.0;
}

// ---- skiibal
float skiN(float a, float b, uint s, uint seed) { return vn(H_SKI, a, b, (s * 2654435761u) ^ seed); }
float skiF(float a, float b, uint s, int oct, uint seed) {
    float k = 0.5, t = 0.0, n = 0.0;
    for (int i = 0; i < oct; i++) {
        n += skiN(a, b, s + uint(i) * 101u, seed) * k;
        t += k;
        a *= 2.03;
        b *= 2.03;
        k *= 0.5;
    }
    return n / t;
}

//# node ski_run | Ski run | Grounds | skiibal
//# about A winding ski run between two mountain sides, falling toward the bottom of the picture.
//# use picture
//# knob scale Meters_across 20 3000 600
//# knob offx Move_x -1000 1000 0
//# knob offy Down_the_run 0 20000 400
//# knob seed Seed 0 999 1 1
//# knob fall Slope 0 1.5 0.44
//# knob rough Roughness 0 4 1
//# knob moguls Moguls 0 6 1
float ski_run(vec3 p, float scale, float offx, float offy, float seed, float fall, float rough, float moguls) {
    float x = p.x * scale + offx, z = offy - p.y * scale;
    uint s = seedOf(seed);
    float o = float(s % 97u) * 0.37, w = sst(0.0, 150.0, z);
    float mid = 62.0 * sin(z / 250.0 + o) - 62.0 * sin(o) + 40.0 * sin(z / 125.0 + 1.3 + o) - 40.0 * sin(1.3 + o) + w * 16.0 * sin(z / 70.0 + 0.4 + o * 2.0);
    float pc = -62.0 / (250.0 * 250.0) * sin(z / 250.0 + o) - 40.0 / (125.0 * 125.0) * sin(z / 125.0 + 1.3 + o) - w * 16.0 / (70.0 * 70.0) * sin(z / 70.0 + 0.4 + o * 2.0);
    // the fall is counted from the middle of the picture, so that going down the run keeps the heights in reach
    float q = x - mid, a = abs(q), h = -fall * (z - offy) - 26.0 * skiN(z / 240.0, 0.0, 11u, s);
    h += a < 110.0 ? 0.0034 * q * q : 0.0034 * 110.0 * 110.0 + 0.0034 * 220.0 * 85.0 * (1.0 - exp(-(a - 110.0) / 85.0));
    if (a > 80.0) h += sst(80.0, 230.0, a) * 46.0 * (skiN(x / 95.0, z / 95.0, 61u, s) - 0.5) * rough;
    h += 7.0 * skiF(x / 80.0, z / 80.0, 21u, 2, s) - 30.0 * pc * 18.0 * tanh(clamp(q / 18.0, -9.0, 9.0)) + 16.0 * skiF(x / 38.0, z / 38.0, 31u, 3, s) * sst(24.0, 70.0, a) * rough;
    h += 0.35 * moguls * sin(x * 0.36) * sin(z * 0.28) * sst(0.55, 0.72, skiN(z / 110.0, 0.0, 41u, s)) * (1.0 - sst(12.0, 22.0, a));
    return (h + 150.0) / 380.0;
}

// ---- warr: battlefields, the same from both sides. A field is 240 m, its middle at 120, 120
float warrV(float x, float z, uint s) {
    float i = x / 2.5, j = z / 2.5;
    return 0.5 * (fbmK(H_MIX, i * 0.045, j * 0.045, s, 5, 977u, 0.0, 0.0) + fbmK(H_MIX, (96.0 - i) * 0.045, (96.0 - j) * 0.045, s, 5, 977u, 0.0, 0.0));
}

//# node warr_plains | Battlefield plains | Grounds | warr
//# about A battlefield that looks the same from both sides.
//# use picture
//# knob scale Meters_across 10 1000 240
//# knob offx Move_x -500 500 120
//# knob offy Move_y -500 500 120
//# knob seed Seed 0 999 1 1
//# knob relief Relief 0 3 1
float warr_plains(vec3 p, float scale, float offx, float offy, float seed, float relief) {
    float v = warrV(p.x * scale + offx, offy - p.y * scale, seedOf(seed));
    return (v - 0.5) / 0.5 * relief + 0.5;
}

//# node warr_hills | Battlefield highlands | Grounds | warr
//# about A battlefield with steep hills, the same from both sides.
//# use picture
//# knob scale Meters_across 10 1000 240
//# knob offx Move_x -500 500 120
//# knob offy Move_y -500 500 120
//# knob seed Seed 0 999 1 1
//# knob sharp Steepness 0.5 6 2
float warr_hills(vec3 p, float scale, float offx, float offy, float seed, float sharp) {
    float v = warrV(p.x * scale + offx, offy - p.y * scale, seedOf(seed));
    return (pow(v, sharp) * 1.6 - 0.1) / 0.72;
}

//# node warr_river | Battlefield river | Grounds | warr
//# about A battlefield with a river between the two sides.
//# use picture
//# knob scale Meters_across 10 1000 240
//# knob offx Move_x -500 500 120
//# knob offy Move_y -500 500 120
//# knob seed Seed 0 999 1 1
//# knob deep River_depth 0 10 3.5
//# knob wide River_width 1 60 14
float warr_river(vec3 p, float scale, float offx, float offy, float seed, float deep, float wide) {
    float x = p.x * scale + offx, z = offy - p.y * scale;
    uint s = seedOf(seed), r = s * 2654435761u + 7u;
    if (r == 0u) r = 1u;
    r ^= r << 13u;
    r ^= r >> 17u;
    r ^= r << 5u;
    float a = 18.0 + 10.0 * float(r >> 8u) / 16777216.0;
    r ^= r << 13u;
    r ^= r >> 17u;
    r ^= r << 5u;
    float k = 1.0 + floor(float(r >> 8u) / 16777216.0 * 2.0);
    float h = warrV(x, z, s) * 6.0, d = abs(z - (120.0 + a * sin(TAU * k * (x - 120.0) / 240.0)));
    if (d < wide) h -= deep * (1.0 - d / wide);
    return (h + 1.5) / 6.0;
}

//# node warr_lakes | Battlefield lakes | Grounds | warr
//# about A battlefield whose low places are filled with flat water.
//# use picture
//# knob scale Meters_across 10 1000 240
//# knob offx Move_x -500 500 120
//# knob offy Move_y -500 500 120
//# knob seed Seed 0 999 1 1
//# knob level Water_level 0 0.9 0.32
//# toggle still Flat_water 1
float warr_lakes(vec3 p, float scale, float offx, float offy, float seed, float level, float still) {
    float h = (warrV(p.x * scale + offx, offy - p.y * scale, seedOf(seed)) - level) * 9.0;
    if (still > 0.5) h = max(h, 0.0);
    return h / 4.0;
}

//# node satisfy_plot | Plot of blocks | Grounds | satisfy
//# about Land made of blocks a meter high, with hills around a flat middle.
//# use picture
//# knob scale Meters_across 10 1000 256
//# knob offx Move_x -500 500 0
//# knob offy Move_y -500 500 0
//# knob seed Seed 0 999 1 1
//# knob bumps Bumps 0 5 1
//# knob rim Hills_around 0 40 13
float satisfy_plot(vec3 p, float scale, float offx, float offy, float seed, float bumps, float rim) {
    float x = floor(p.x * scale + offx) + 128.0, z = floor(offy - p.y * scale) + 128.0, a = (x - 128.0) / 128.0, b = (z - 128.0) / 128.0;
    uint s = seedOf(seed);
    float h = (meatN(x / 46.0, z / 46.0, s) * 3.2 + meatN(x / 17.0, z / 17.0, s + 5u) * 1.1) * bumps * sst(0.06, 0.35, sqrt(a * a + b * b));
    h = floor(h + sst(0.66, 0.98, max(abs(a), abs(b))) * (rim + 9.0 * meatN(x / 24.0, z / 24.0, s + 9u)));
    return (h + 4.0) / 26.0;
}

//# node realn_bumps | Bumps under grass | Grounds | realn
//# about Low soft bumps with flat ground between them.
//# use picture
//# knob scale Meters_across 5 1000 120
//# knob offx Move_x -1000 1000 0
//# knob offy Move_y -1000 1000 0
//# knob seed Seed 0 999 1 1
//# knob level Flat_ground 0 0.8 0.38
//# knob steep Steepness 0.5 10 2.4
float realn_bumps(vec3 p, float scale, float offx, float offy, float seed, float level, float steep) {
    float x = p.x * scale + offx, z = offy - p.y * scale;
    float n = clamp((fbmK(H_MUL, x * 0.07, z * 0.07, seedOf(seed) ^ 0x51edu, 3, 1013u, 17.1, 9.7) - level) * steep, 0.0, 1.0);
    return n * n * (3.0 - 2.0 * n);
}

// ---- rts
float rtsF(float x, float y, uint s) {
    float v = 0.0, a = 0.5, t = 0.0;
    for (int o = 0; o < 4; o++) {
        v += vn(H_MUL16, x, y, s + uint(o) * 101u) * a;
        t += a;
        x *= 2.03;
        y *= 2.03;
        a *= 0.5;
    }
    return v / t;
}

//# node rts_map | Strategy map | Grounds | rts
//# about Water, shores and flat plateaus with ramps, made for moving armies on.
//# use picture
//# knob scale Meters_across 20 3000 512
//# knob offx Move_x -2000 2000 0
//# knob offy Move_y -2000 2000 0
//# knob seed Seed 0 999 1 1
//# knob sea Sea_level 0.1 0.7 0.35
//# knob high Plateau_height 0 40 14
//# knob tread Step_height 0.5 12 3.2
float rts_map(vec3 p, float scale, float offx, float offy, float seed, float sea, float high, float tread) {
    float x = (p.x * scale + offx) / 4.0, z = (offy - p.y * scale) / 4.0;
    uint s = seedOf(seed);
    float h = rtsF(x / 34.0, z / 34.0, s), m = sst(0.52, 0.68, rtsF(x / 30.0, z / 30.0, s + 555u));
    float e = max(-0.3, h - sea) * 24.0, f = floor(m * high / tread), up = f * tread + sst(0.62, 1.0, m * high / tread - f) * tread;
    return (e + up * sst(sea + 0.01, sea + 0.09, h) + 5.0) / 26.0;
}

// ---- carland
float carMap(float x, float z, vec2 w, float size, int oct, uint salt, float bend, uint s) {
    return fbmD((x + w.x * bend) / size + float(salt) * 3.17, (z + w.y * bend) / size, s + salt, oct);
}

//# node car_country | Whole country | Grounds | carland
//# about A country with coasts, mountain ranges, mesas and deserts.
//# use picture
//# knob scale Meters_across 200 80000 20000
//# knob offx Move_x -50000 50000 0
//# knob offy Move_y -50000 50000 0
//# knob seed Seed 0 999 1 1
//# knob mountains Mountain_height 0 3 1
//# knob sea More_sea -0.2 0.3 0
//# knob dry More_desert -0.2 0.2 0
float car_country(vec3 p, float scale, float offx, float offy, float seed, float mountains, float sea, float dry) {
    float x = p.x * scale + offx, z = offy - p.y * scale;
    uint s = seedOf(seed);
    vec2 w = vec2(fbmD(x / 2300.0, z / 2300.0, s + 14u, 2) - 0.5, fbmD(x / 2300.0 + 57.3, z / 2300.0 - 11.9, s + 15u, 2) - 0.5) * 1700.0;
    float home = exp(-(x * x + z * z) / (2400.0 * 2400.0)), cont = carMap(x, z, w, 9000.0, 4, 1u, 1.0, s) + home * 0.4 - sea;
    float mount = sst(0.54, 0.7, carMap(x, z, w, 6500.0, 4, 2u, 1.0, s)) * (1.0 - home);
    float desert = sst(0.53, 0.6, carMap(x, z, w, 8000.0, 3, 3u, 0.8, s) + dry) * sst(0.55, 0.47, carMap(x, z, w, 5200.0, 3, 4u, 1.0, s)) * (1.0 - mount);
    float h = mix(22.0 + 70.0 * (fbmD(x / 2800.0, z / 2800.0, s + 10u, 3) - 0.5) + mount * mountains * 320.0 * fbmD(x / 4500.0, z / 4500.0, s + 11u, 3), -45.0, sst(0.37, 0.31, cont));
    float d = 32.0 * (fbmD(x / 420.0, z / 420.0, s + 20u, 4) - 0.5);
    if (mount > 0.001) d += mount * mount * mountains * (300.0 * ridgedD(x / 1300.0, z / 1300.0, s + 21u, 5) - 70.0);
    if (desert > 0.001) {
        float f = fbmD(x / 1000.0, z / 1000.0, s + 22u, 3), mesa = sst(0.585, 0.6, f) * 32.0 + sst(0.665, 0.675, f) * 24.0;
        float dune = 3.0 * sin(x * 0.021 + z * 0.013) * vnD(x / 200.0, z / 200.0, s + 23u);
        d = mix(d, d * 0.35 + mesa + dune, desert);
    }
    return (h + d + 60.0) / 400.0;
}

// ---- awalk: what grows up beside its road, one long bend to the south
const int AW_DESERT = 0;
const int AW_FOREST = 1;
const int AW_MOUNTAIN = 2;
const int AW_COAST = 3;
const int AW_CANYON = 4;
const int AW_CITY = 5;
const int AW_LAVA = 6;
const int AW_SWAMP = 7;
const float AW_UP[8] = float[8](40.0, 40.0, 40.0, 13.0, 40.0, 24.0, 17.0, 4.0);
const float AW_EASE[8] = float[8](34.0, 24.0, 22.0, 16.0, 14.0, 20.0, 18.0, 11.0);
// relief: how much the land counts. wide: half the road's width. one: a number of the land's own
float awalkLand(int kind, float x, float z, uint seed, float relief, float wide, float one) {
    float rx = 70.0 * sin(z / 160.0) + 24.0 * sin(z / 71.0 + 1.0), off = x - rx, sl = 70.0 / 160.0 * cos(z / 160.0) + 24.0 / 71.0 * cos(z / 71.0 + 1.0);
    float d = abs(off) / sqrt(1.0 + sl * sl), side = clamp(off / 12.0, -1.0, 1.0), yi = AW_UP[kind];
    float n = fbmD(x / 210.0, z / 210.0, seed + 5u, 4), n2 = fbmD(x / 60.0, z / 60.0, seed + 9u, 3), h = yi;
    if (kind == AW_DESERT) {
        float m = vnD(x / 260.0, z / 260.0, seed + 21u), mesa = sst(0.60, 0.655, m) * sst(110.0, 200.0, d);
        h = yi - 3.0 + (n - 0.42) * 34.0 * sst(20.0, 200.0, d) + (n2 - 0.5) * 5.0 + mesa * one + sst(0.52, 0.60, m) * 9.0 * sst(80.0, 160.0, d);
    } else if (kind == AW_FOREST) {
        h = yi + (n - 0.40) * one * sst(14.0, 260.0, d) + (n2 - 0.45) * 9.0 * sst(12.0, 40.0, d) + side * 0.10 * min(d, 90.0);
    } else if (kind == AW_MOUNTAIN) {
        float k = clamp((vnD(x / 900.0, z / 900.0, seed + 33u) - 0.5) * 7.0, -1.0, 1.0), u = k * side * min(d, 420.0), rg = ridgedD(x / 240.0, z / 240.0, seed + 3u, 4);
        h = yi + (u > 0.0 ? u * 0.62 + rg * one * sst(30.0, 260.0, d) : u * 0.50 + rg * 34.0 * sst(60.0, 300.0, d)) + (n2 - 0.5) * 12.0 * sst(12.0, 50.0, d);
    } else if (kind == AW_COAST) {
        float cl = one * (30.0 + 60.0 * vnD(x / 170.0, z / 170.0, seed + 41u));
        h = yi + (n - 0.36) * 120.0 * sst(30.0, 330.0, d) + (n2 - 0.45) * 8.0 * sst(12.0, 40.0, d);
        if (side > 0.0) {
            float st = vnD(x / 34.0, z / 34.0, seed + 77u);
            h = mix(yi + (n2 - 0.4) * 7.0, -9.0, sst(cl, cl + 34.0, d));
            if (d > cl + 45.0 && st > 0.80) h += (st - 0.80) * 120.0;
        }
    } else if (kind == AW_CITY) {
        h = yi + (n - 0.42) * one * sst(60.0, 320.0, d);
    } else if (kind == AW_LAVA) {
        h = yi + (n - 0.42) * 62.0 * sst(24.0, 260.0, d) + (n2 - 0.5) * 10.0 * sst(13.0, 45.0, d) + ridgedD(x / 300.0, z / 300.0, seed + 3u, 4) * 75.0 * sst(110.0, 420.0, d);
        h = mix(h, -7.0, sst(0.56 - one, 0.66 - one, vnD(x / 180.0, z / 180.0, seed + 61u)) * sst(26.0, 90.0, d));
    } else if (kind == AW_SWAMP) {
        h = mix(yi, 1.3 + (n - 0.42) * 10.0, sst(18.0, 120.0, d)) + (n2 - 0.5) * 2.2 * sst(12.0, 40.0, d);
        h = mix(h, -1.8, sst(0.44 - one, 0.55 - one, vnD(x / 85.0, z / 85.0, seed + 61u)) * sst(15.0, 34.0, d));
    } else {
        float w = 24.0 + 46.0 * vnD(x / 190.0, z / 190.0, seed + 51u), q = sst(w, w + 42.0, d) * (one + 40.0 * n), f = floor(q / 13.0);
        q = mix(q, f * 13.0 + 13.0 * sst(0.55, 1.0, q / 13.0 - f), 0.85);
        h = yi + q + (n2 - 0.5) * 6.0 + (n - 0.5) * 40.0 * sst(120.0, 400.0, d);
    }
    h = yi + (h - yi) * relief;
    return mix(yi - 0.75, h, sst(wide, wide + AW_EASE[kind], d));
}

//# node awalk_desert | Desert roadside | Grounds | awalk
//# about A road through dunes and mesas.
//# use picture
//# knob scale Meters_across 20 5000 900
//# knob offx Move_x -5000 5000 0
//# knob offy Move_y -5000 5000 0
//# knob seed Seed 0 999 1 1
//# knob relief Relief 0 3 1
//# knob wide Road_width 0 60 14.5
//# knob mesa Mesa_height 0 200 55
float awalk_desert(vec3 p, float scale, float offx, float offy, float seed, float relief, float wide, float mesa) {
    return (awalkLand(AW_DESERT, p.x * scale + offx, offy - p.y * scale, seedOf(seed), relief, wide, mesa) - 25.0) / 85.0;
}

//# node awalk_forest | Forest roadside | Grounds | awalk
//# about A road through wooded hills.
//# use picture
//# knob scale Meters_across 20 5000 900
//# knob offx Move_x -5000 5000 0
//# knob offy Move_y -5000 5000 0
//# knob seed Seed 0 999 1 1
//# knob relief Relief 0 3 1
//# knob wide Road_width 0 60 14.5
//# knob hills Hill_height 0 300 95
float awalk_forest(vec3 p, float scale, float offx, float offy, float seed, float relief, float wide, float hills) {
    return (awalkLand(AW_FOREST, p.x * scale + offx, offy - p.y * scale, seedOf(seed), relief, wide, hills) - 14.0) / 76.0;
}

//# node awalk_mountain | Mountain pass | Grounds | awalk
//# about A road cut into a mountainside, with a drop on the other side.
//# use picture
//# knob scale Meters_across 20 5000 900
//# knob offx Move_x -5000 5000 0
//# knob offy Move_y -5000 5000 0
//# knob seed Seed 0 999 1 1
//# knob relief Relief 0 3 1
//# knob wide Road_width 0 60 14.5
//# knob ridge Ridge_height 0 300 95
float awalk_mountain(vec3 p, float scale, float offx, float offy, float seed, float relief, float wide, float ridge) {
    return (awalkLand(AW_MOUNTAIN, p.x * scale + offx, offy - p.y * scale, seedOf(seed), relief, wide, ridge) + 160.0) / 520.0;
}

//# node awalk_coast | Coast road | Grounds | awalk
//# about A road between hills and the sea, with rocks standing in the water.
//# use picture
//# knob scale Meters_across 20 5000 900
//# knob offx Move_x -5000 5000 0
//# knob offy Move_y -5000 5000 0
//# knob seed Seed 0 999 1 1
//# knob relief Relief 0 3 1
//# knob wide Road_width 0 60 14.5
//# knob shore Way_to_the_sea 0.2 5 1
float awalk_coast(vec3 p, float scale, float offx, float offy, float seed, float relief, float wide, float shore) {
    return (awalkLand(AW_COAST, p.x * scale + offx, offy - p.y * scale, seedOf(seed), relief, wide, shore) + 12.0) / 76.0;
}

//# node awalk_canyon | Canyon road | Grounds | awalk
//# about A road on the floor of a stepped canyon.
//# use picture
//# knob scale Meters_across 20 5000 900
//# knob offx Move_x -5000 5000 0
//# knob offy Move_y -5000 5000 0
//# knob seed Seed 0 999 1 1
//# knob relief Relief 0 3 1
//# knob wide Road_width 0 60 14.5
//# knob wall Wall_height 0 200 46
float awalk_canyon(vec3 p, float scale, float offx, float offy, float seed, float relief, float wide, float wall) {
    return (awalkLand(AW_CANYON, p.x * scale + offx, offy - p.y * scale, seedOf(seed), relief, wide, wall) - 34.0) / 86.0;
}

//# node awalk_town | Edge of town | Grounds | awalk
//# about Almost flat land that only rises far from the road.
//# use picture
//# knob scale Meters_across 20 5000 900
//# knob offx Move_x -5000 5000 0
//# knob offy Move_y -5000 5000 0
//# knob seed Seed 0 999 1 1
//# knob relief Relief 0 3 1
//# knob wide Road_width 0 60 14.5
//# knob hills Hill_height 0 100 14
float awalk_town(vec3 p, float scale, float offx, float offy, float seed, float relief, float wide, float hills) {
    return (awalkLand(AW_CITY, p.x * scale + offx, offy - p.y * scale, seedOf(seed), relief, wide, hills) - 20.0) / 10.0;
}

//# node awalk_lava | Lava field | Grounds | awalk
//# about Sharp volcanic land with flat lakes of lava.
//# use picture
//# knob scale Meters_across 20 5000 900
//# knob offx Move_x -5000 5000 0
//# knob offy Move_y -5000 5000 0
//# knob seed Seed 0 999 1 1
//# knob relief Relief 0 3 1
//# knob wide Road_width 0 60 14.5
//# knob lakes More_lava -0.3 0.4 0
float awalk_lava(vec3 p, float scale, float offx, float offy, float seed, float relief, float wide, float lakes) {
    return (awalkLand(AW_LAVA, p.x * scale + offx, offy - p.y * scale, seedOf(seed), relief, wide, lakes) + 8.0) / 92.0;
}

//# node awalk_swamp | Swamp | Grounds | awalk
//# about Low wet land with pools, and a road on a bank.
//# use picture
//# knob scale Meters_across 20 5000 600
//# knob offx Move_x -5000 5000 0
//# knob offy Move_y -5000 5000 0
//# knob seed Seed 0 999 1 1
//# knob relief Relief 0 3 1
//# knob wide Road_width 0 60 14.5
//# knob pools More_water -0.3 0.4 0
float awalk_swamp(vec3 p, float scale, float offx, float offy, float seed, float relief, float wide, float pools) {
    return (awalkLand(AW_SWAMP, p.x * scale + offx, offy - p.y * scale, seedOf(seed), relief, wide, pools) + 2.5) / 8.0;
}

// ---- crabfox: the islands on its world map. Their radius is 30
float crabU(float x, float z, float s, float ragged) {
    float a = atan(z, x);
    return sqrt(x * x + z * z) / (30.0 * (1.0 + (0.14 * sin(3.0 * a + s) + 0.08 * sin(5.0 * a + s * 1.7) + 0.05 * sin(8.0 * a + s * 0.3)) * ragged));
}
float crabBeach(float u) { return 0.25 + 0.5 * sst(1.0, 0.82, u); }
float crabSea(float u, float drop) { return max(-6.0, 0.25 - (u - 1.0) * drop); }

//# node crab_jungle | Jungle volcano island | Grounds | crabfox
//# about A small island with hills and a ribbed volcano with a crater.
//# use picture
//# knob scale Meters_across 5 300 80
//# knob offx Move_x -100 100 0
//# knob offy Move_y -100 100 0
//# knob seed Shape 0 999 1 1
//# knob ragged Ragged_coast 0 2.5 1
//# knob volcano Volcano_height 0 40 11.5
//# knob ribs Ribs 0 5 1
float crab_jungle(vec3 p, float scale, float offx, float offy, float seed, float ragged, float volcano, float ribs) {
    float x = p.x * scale + offx, z = offy - p.y * scale, a = atan(z, x);
    uint k = seedOf(seed);
    float sd = float(k % 31u), u = crabU(x, z, float(k % 97u), ragged), h;
    if (u >= 1.0) h = crabSea(u, 14.0);
    else {
        h = crabBeach(u) + sst(0.8, 0.45, u) * (2.5 + 3.5 * pow(1.0 - u, 1.3) * (0.75 + 0.35 * sin(a * 4.0 + sd)));
        float vc = clamp((0.46 - u) / 0.37, 0.0, 1.0), rib = abs(fract(a * 11.0 / TAU + 100.0) - 0.5) * 2.0;
        h += volcano * pow(vc, 1.45) + ((rib - 0.5) * 2.2 * vc * (1.0 - vc) * 3.0 + sin(a * 5.0 + sd) * 0.9 * vc * (1.0 - vc) * 3.0 + sin(a * 7.0 + sd) * 0.45 * vc * vc) * ribs;
        h -= 5.5 * sst(0.086, 0.062, u);
    }
    return (h + 6.0) / 25.0;
}

//# node crab_desert | Dune island | Grounds | crabfox
//# about A small island of curving dunes with a plateau in the middle.
//# use picture
//# knob scale Meters_across 5 300 80
//# knob offx Move_x -100 100 0
//# knob offy Move_y -100 100 0
//# knob seed Shape 0 999 1 1
//# knob ragged Ragged_coast 0 2.5 1
//# knob dunes Dune_height 0 8 1.4
//# knob table Plateau_height 0 15 3.5
float crab_desert(vec3 p, float scale, float offx, float offy, float seed, float ragged, float dunes, float table) {
    float x = p.x * scale + offx, z = offy - p.y * scale, a = atan(z, x);
    uint k = seedOf(seed);
    float sd = float(k % 31u), u = crabU(x, z, float(k % 97u), ragged), h;
    if (u >= 1.0) h = crabSea(u, 14.0);
    else {
        float dune = sin(u * 13.0 + a * 3.0 + sd) * 0.5 + 0.5;
        h = crabBeach(u) + sst(0.85, 0.55, u) * (1.2 + dunes * dune * dune) + sst(0.42, 0.36, u) * table * (0.8 + 0.2 * sin(a * 2.0 + sd));
    }
    return (h + 6.0) / 13.0;
}

//# node crab_snow | Snow peak island | Grounds | crabfox
//# about A small island with one tall snowy peak.
//# use picture
//# knob scale Meters_across 5 300 80
//# knob offx Move_x -100 100 0
//# knob offy Move_y -100 100 0
//# knob seed Shape 0 999 1 1
//# knob ragged Ragged_coast 0 2.5 1
//# knob peak Peak_height 0 50 17
//# knob ribs Ribs 0 1 0.25
float crab_snow(vec3 p, float scale, float offx, float offy, float seed, float ragged, float peak, float ribs) {
    float x = p.x * scale + offx, z = offy - p.y * scale, a = atan(z, x);
    uint k = seedOf(seed);
    float sd = float(k % 31u), u = crabU(x, z, float(k % 97u), ragged), h;
    if (u >= 1.0) h = crabSea(u, 14.0);
    else {
        float up = max(0.0, 0.85 - u);
        h = crabBeach(u) + sst(0.82, 0.55, u) * 1.5 + peak * up * up * (0.85 + ribs * sin(a * 5.0 + sd));
    }
    return (h + 6.0) / 22.0;
}

//# node crab_flat | Flat town island | Grounds | crabfox
//# about A small flat island with a beach around it.
//# use picture
//# knob scale Meters_across 5 300 80
//# knob offx Move_x -100 100 0
//# knob offy Move_y -100 100 0
//# knob seed Shape 0 999 1 1
//# knob ragged Ragged_coast 0 2.5 1
//# knob high Plateau_height 0 10 1.6
float crab_flat(vec3 p, float scale, float offx, float offy, float seed, float ragged, float high) {
    float x = p.x * scale + offx, z = offy - p.y * scale, u = crabU(x, z, float(seedOf(seed) % 97u), ragged);
    float h = u >= 1.0 ? crabSea(u, 14.0) : crabBeach(u) + sst(0.86, 0.78, u) * high;
    return (h + 6.0) / 8.4;
}

//# node crab_cloud | Cloud island | Grounds | crabfox
//# about A puffy floating island with steep edges.
//# use picture
//# knob scale Meters_across 5 300 80
//# knob offx Move_x -100 100 0
//# knob offy Move_y -100 100 0
//# knob seed Shape 0 999 1 1
//# knob ragged Ragged_edge 0 2.5 1
//# knob puffs Puffs 0 6 1.6
float crab_cloud(vec3 p, float scale, float offx, float offy, float seed, float ragged, float puffs) {
    float x = p.x * scale + offx, z = offy - p.y * scale, a = atan(z, x);
    uint k = seedOf(seed);
    float sd = float(k % 31u), u = crabU(x, z, float(k % 97u), ragged), h;
    if (u >= 1.0) h = crabSea(u, 25.0);
    else h = crabBeach(u) + sst(0.95, 0.6, u) * (2.2 + puffs * (abs(sin(a * 7.0 + sd)) * 0.6 + abs(sin(u * 9.0 + a * 2.0)) * 0.5) + 2.0 * (1.0 - u));
    return (h + 6.0) / 13.0;
}

//# node crab_space | Space rock island | Grounds | crabfox
//# about A floating rock with cracks winding into the middle.
//# use picture
//# knob scale Meters_across 5 300 80
//# knob offx Move_x -100 100 0
//# knob offy Move_y -100 100 0
//# knob seed Shape 0 999 1 1
//# knob ragged Ragged_edge 0 2.5 1
//# knob cracks Crack_depth 0 20 5
//# knob arms Crack_arms 1 12 4 1
float crab_space(vec3 p, float scale, float offx, float offy, float seed, float ragged, float cracks, float arms) {
    float x = p.x * scale + offx, z = offy - p.y * scale, a = atan(z, x);
    uint k = seedOf(seed);
    float sd = float(k % 31u), u = crabU(x, z, float(k % 97u), ragged), h;
    if (u >= 1.0) h = crabSea(u, 50.0);
    else {
        float cr = sin(u * 17.0 + a * arms + sd);
        h = crabBeach(u) + sst(0.85, 0.55, u) * (2.4 + 1.2 * (1.0 - u)) - max(0.0, cr - 0.75) * cracks;
    }
    return (h + 6.0) / 10.4;
}

// ---- muskism: hills drawn from the side in layers, one row behind the other
float muskH(uint q) {
    q ^= q >> 16u;
    q *= 0x7feb352du;
    q ^= q >> 15u;
    q *= 0x846ca68bu;
    q ^= q >> 16u;
    return float(q >> 8u) / 16777216.0;
}
float muskOne(float x) {
    float i = floor(x), f = x - i;
    uint a = uint(int(i));
    return mix(muskH(a * 0x9E3779B1u + 17u), muskH((a + 1u) * 0x9E3779B1u + 17u), f * f * (3.0 - 2.0 * f));
}
float muskF(float x) { return muskOne(x) * 0.55 + muskOne(x * 2.13 + 5.2) * 0.28 + muskOne(x * 4.37 + 11.7) * 0.17; }
float muskLayer(float x, float row, float s, float hills, float rough) {
    float q = x + row * 317.7 + s * 41.0;
    return 12.0 + hills * muskF(q / 140.0 + 13.0) + rough * muskF(q / 35.0 + 2.0);
}

//# node musk_rows | Rows of hills | Grounds | muskism
//# about Hill lines one behind the other, like a stage set seen from above.
//# use picture
//# knob scale Meters_across 20 5000 700
//# knob offx Move_x -5000 5000 0
//# knob offy Move_y -5000 5000 0
//# knob seed Seed 0 999 1 1
//# knob hills Hill_height 0 60 22
//# knob rough Roughness 0 30 6
//# knob gap Row_distance 5 300 60
float musk_rows(vec3 p, float scale, float offx, float offy, float seed, float hills, float rough, float gap) {
    float x = p.x * scale + offx, z = (offy - p.y * scale) / gap, row = floor(z), f = z - row, s = float(seedOf(seed) % 1000u);
    float h = mix(muskLayer(x, row, s, hills, rough), muskLayer(x, row + 1.0, s, hills, rough), f * f * (3.0 - 2.0 * f));
    return (h - 13.0) / 25.0;
}
