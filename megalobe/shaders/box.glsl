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

const int AIR = 0, WALL = 1, TRIM = 2, ACC = 3, GLASS = 4, FRAME = 5, STEEL = 6, DARK = 7, LIGHT = 8, SIGN = 9, PLANT = 10, WOOD = 11, CLOTH = 12, WALL2 = 13, GREY = 14, REDL = 15, WHITE = 16, CONC = 17, ROOF = 18, CORE = 19, PIPE = 20, SOLAR = 21, SAFETY = 22, NEON = 23;
const vec3 COLOR[24] = vec3[](vec3(0), vec3(0), vec3(0), vec3(0), vec3(0), vec3(.085, .09, .10), vec3(.50, .52, .54), vec3(.03, .03, .035), vec3(1, .86, .62), vec3(1), vec3(.13, .27, .07), vec3(.30, .17, .08), vec3(.5), vec3(0), vec3(.38, .39, .39), vec3(1, .08, .04), vec3(.74, .73, .70), vec3(.40, .39, .37), vec3(.27, .26, .25), vec3(.2), vec3(.46, .19, .08), vec3(.02, .035, .09), vec3(.80, .52, .04), vec3(1));
const int G0 = 0, GN = 1, GROW = 2, GUP = 3, MID = 4, PW = 5, PH = 6, ALT = 7, ALTP = 8, BAND = 9, BANDN = 10, TOP = 11, PIER = 12, PIERN = 13, MEGA = 14, MEGAP = 15, CORNER = 16, CORNERD = 17, PARAPET = 18, ROOFT = 19, ROOFN = 20, UNDER = 21;
const int R_BARE = 58;

Box B;
Look K;
ivec3 S; // of the whole mass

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
int vox(ivec3 p) { // counted from the corner of the mass
    if (any(lessThan(p, ivec3(0))) || any(greaterThanEqual(p, S))) return 0;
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
    if (d >= 12) return CORE;
    bool xf = dx <= dz;
    int u = xf ? p.z : p.x, len = xf ? S.z : S.x, face = xf ? (p.x < S.x / 2 ? 0 : 1) : (p.z < S.z / 2 ? 2 : 3);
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
    if (st) lay = 0u;
    if (lay == 6u) return field(p, w);
    vec3 a = textureGrad(tGround, vec3(l / 96.0, float(lay)), gx / 96.0, gy / 96.0).rgb;
    return a * (.86 + .28 * textureLod(tNoise, vec3(p / 340.0, .3), 0).r);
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
    else if (type == 6) { y = max(stripe(a, .3, px.x), stripe(s - h + 1.2, .3, px.x)); }
    else if (type == 4) { float r = abs(s - 2.6); c = mix(c * .55, base, step(1.5, r)); c = mix(c, vec3(.42), max(stripe(r - .75, .14, px.x), 0.0)); c *= 1 - .3 * dash(b, .3, .75, px.y) * step(r, 1.3) * clamp(1.4 - px.y, 0.0, 1.0); }
    return mix(mix(c, white, w * .9), yellow, y * .9);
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

    if (B.kind == 0u) {
        float lod = .75 + .5 * noise;
        bool roof = p.y + off >= float(S.y - 12) - .5;
        near = fp < (roof ? lod * 4.0 : lod);
        vec3 q0 = vC + vec3(0, off, 0); // from here on counted from the bottom of the mass
        if (near) {
            ivec3 lo = ivec3(0, int(off), 0), hi = ivec3(B.sx, int(off) + B.sy, B.sz) - 1, st = ivec3(sign(rd));
            cell = clamp(ivec3(floor(q0 + rd * (t + 1e-6) + vec3(st) * 1e-3)), lo, hi);
            vec3 tm = (vec3(cell) + max(vec3(st), 0.0) - q0) * inv, dt = abs(inv);
            m = 0;
            int i = 0;
            for (; i < 110; i++) {
                m = vox(cell);
                if (m != 0) break;
                if (tm.x < tm.y && tm.x < tm.z) { ax = 0; t = tm.x; tm.x += dt.x; cell.x += st.x; if (cell.x < lo.x || cell.x > hi.x) break; }
                else if (tm.y < tm.z) { ax = 1; t = tm.y; tm.y += dt.y; cell.y += st.y; if (cell.y < lo.y || cell.y > hi.y) break; }
                else { ax = 2; t = tm.z; tm.z += dt.z; cell.z += st.z; if (cell.z < lo.z || cell.z > hi.z) break; }
            }
            if (m == 0) { if (i < 110) discard; near = false; }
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

    vec3 rel = vW * t, wp = rel + FR.cam.xyz, view = normalize(vW);
#ifdef INSIDE
    gl_FragDepth = min(gl_FragCoord.z / max(t, 1e-4), 1.0);
#else
    t = max(t, 1.0);
    gl_FragDepth = gl_FragCoord.z / t;
#endif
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
    } else if (near) {
        ivec3 c = cell;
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
        if (m == LIGHT) emit = COLOR[LIGHT] * mix(.5, 2.4, NIGHT);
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
        // corners collect dirt and shade
        ivec3 in3 = ivec3(n), a3 = ax == 0 ? ivec3(0, 1, 0) : ivec3(1, 0, 0), b3 = ax == 2 ? ivec3(0, 1, 0) : ivec3(0, 0, 1);
        if (fp < .7) {
            ivec3 f = cell + in3;
            vec2 q = vec2(dot(p, vec3(a3)), dot(p, vec3(b3)));
            q = fract(q);
            float s = 0;
            s += (vox(f + a3) != 0 ? q.x : 0.0) + (vox(f - a3) != 0 ? 1 - q.x : 0.0) + (vox(f + b3) != 0 ? q.y : 0.0) + (vox(f - b3) != 0 ? 1 - q.y : 0.0);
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
            vec2 gx = (xf ? dLx.zy : dLx.xy) / 16.0, gy = (xf ? dLy.zy : dLy.xy) / 16.0;
            vec3 dn = -n;
            float dd = max(dot(rd, dn), 1e-4);
            vec2 sl = clamp(vec2(xf ? rd.z : rd.x, rd.y) / dd / 1.6, -1.0, 1.0) + 1.0; // from which side we look
            float bx = floor(sl.x + noise), by = floor(sl.y + fract(noise * 7.13 + .37));
            float lay = float(til * 9) + min(by, 2.0) * 3.0 + min(bx, 2.0);
            vec3 tc = vec3(fract(u / 16.0), fract(v / 16.0), lay);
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
        }
    }

    float sh = shadowAt(rel, n, gl_FragCoord.xy);
    if (B.kind == 0u && near && fp < .6 && sh > 0 && dot(n, FR.sun.xyz) > 0) { // the shade of balconies and ledges, voxel for voxel
        vec3 l = FR.sun.xyz + vec3(lessThan(abs(FR.sun.xyz), vec3(1e-4))) * 1e-4, il = 1.0 / l, q = p + n * .02;
        ivec3 st = ivec3(sign(l)), c = cell + ivec3(n);
        vec3 tm = (vec3(c) + max(vec3(st), 0.0) - q) * il, dt = abs(il);
        for (int i = 0; i < 26; i++) {
            if (any(lessThan(c, ivec3(0))) || any(greaterThanEqual(c, S))) break;
            if (vox(c) != 0) { sh = 0; break; }
            if (tm.x < tm.y && tm.x < tm.z) { tm.x += dt.x; c.x += st.x; } else if (tm.y < tm.z) { tm.y += dt.y; c.y += st.y; } else { tm.z += dt.z; c.z += st.z; }
        }
    }
    vec3 L = light(rel, N, ao, sh, open_), o = col * L + emit;
    if (B.kind == 0u && abs(wp.y - 2.0) < 6.0 && NIGHT > 0) o += col * vec3(1, .75, .45) * NIGHT * .10;
    if (glass > .02) {
        vec3 r = reflect(view, n);
        r.y = abs(r.y) < .01 ? .01 : r.y;
        float fr = pow(1 - max(dot(-view, n), 0.0), 5.0), k = mix(.10 + .30 * K.glass.a, 1.0, fr) * glass;
        vec3 mr = mirrored(rel, normalize(r), open_, fp < 12.0);
        mr += FR.sunC.rgb * sh * pow(max(dot(r, FR.sun.xyz), 0.0), 600.0) * 12.0;
        o = o * (1 - k * .8) + mr * mix(vec3(1), K.glass.rgb * 2.2, .5 * (1 - fr)) * k;
    }
    oC = vec4(haze(o, rel), 1);
}
