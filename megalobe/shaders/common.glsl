// common.glsl - everything that more than one shader needs: the frame, light, sky, haze, and the sums that say what is in a voxel.
#extension GL_EXT_buffer_reference : require
#extension GL_EXT_scalar_block_layout : require

struct Box { int x0, y0, z0, sx, sy, sz, base, H; uint look, bld, kind, seed, inner, bank, door[2], hole; };
struct Look { vec4 wall, trim, acc, glass; int k[24]; };
struct Bld { vec4 a, b; };          // height, -, -, -; how far its top is off: slow x, z, quick x, z
struct Inst { vec4 p, r, t; };      // place + yaw; pitch, roll, scale, glow; tint + kind
layout(buffer_reference, scalar) readonly buffer BoxB { Box b[]; };
layout(buffer_reference, scalar) readonly buffer LookB { Look l[]; };
layout(buffer_reference, scalar) readonly buffer BldB { Bld b[]; };
layout(buffer_reference, scalar) readonly buffer IdxB { uint i[]; };
layout(buffer_reference, scalar) readonly buffer InstB { Inst i[]; };
layout(buffer_reference, scalar) readonly buffer CellB { uint c[]; };
layout(buffer_reference, scalar) readonly buffer FrameB {
    mat4 vp, pvp;       // both for places counted from the camera
    vec4 cam;           // and the time
    vec4 dcam;          // how far the camera moved, and the number of the frame
    vec4 R, U, F;       // R.w, U.w: half the width and height of the view at 1 m. F.w: how wide a pixel is there
    vec4 sun;           // toward the light, and how much night there is
    vec4 sunC, zen, hor, amb, bounce, glow;
    vec4 res;
    mat4 sm[4];
    vec4 smr;           // half widths of the shadow maps
    vec4 headP[2], headD[2];
    vec4 cloud;         // base, thickness, how much, drift
    vec4 windv;         // drift of the clouds x, z; exposure; haze
    vec4 disc;          // toward the sun itself, and how much of a moon
    vec4 gate;          // the elevator that is open: where its bank begins, in voxels, and which one * 8 + how far
    vec4 room0, room1;  // what one is inside of, from corner to corner, counted from the camera. room0.w: whether
    vec4 grid;          // blocks from west to east and north to south, the middle of the interstate, how far up tSky goes
    vec4 hall;          // from where to where the interstate runs below the big one, and how much a texel of a shadow map may be off
};
layout(push_constant, scalar) uniform PC { FrameB f; BoxB boxes; LookB looks; BldB blds; IdxB idx; InstB inst; CellB cells; vec4 m; } pc;

layout(set = 0, binding = 0) uniform usampler3D tTiles;
layout(set = 0, binding = 1) uniform sampler2DArray tFar[3];
layout(set = 0, binding = 2) uniform sampler2DArray tGround;
layout(set = 0, binding = 3) uniform sampler3D tSky;
layout(set = 0, binding = 4) uniform sampler3D tNoise;
layout(set = 0, binding = 5) uniform sampler2D tTop;
layout(set = 0, binding = 6) uniform sampler2DArrayShadow tShadow;
layout(set = 0, binding = 7) uniform sampler2D tScene;
layout(set = 0, binding = 8) uniform sampler2D tDepth;
layout(set = 0, binding = 9) uniform sampler2D tCloud;
layout(set = 0, binding = 10) uniform sampler2D tHist[2];
layout(set = 0, binding = 11) uniform sampler2D tBloom[6];

#define FR pc.f
#define NIGHT FR.sun.w
const float VX = 0.25;
#define GRID ivec2(FR.grid.xy) // as in recipe.h: blocks, meters, the middle of the interstate, the hall below the big one
#define CITY (FR.grid.xy * 96.0)
#define HWY FR.grid.z
#define HALL0 FR.hall.x
#define HALL1 FR.hall.y

vec3 indoors(vec3 n) { return vec3(1, .88, .70) * mix(.95, .40, NIGHT) * (n.y > 0 ? mix(.72, 1.0, n.y) : mix(.72, .5, -n.y)); } // for models. Buildings know better: box.glsl
uint hs(uint x) { x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16; return x; }
uint hs3(uint a, uint b, uint c) { return hs(a + 0x9e3779b9u * hs(b + 0x85ebca6bu * hs(c + 1u))); }
float hf(uint a, uint b, uint c) { return float(hs3(a, b, c) >> 8) * (1.0 / 16777216.0); }
float ign(vec2 p) { p += 5.588238 * mod(FR.dcam.w, 64.0); return fract(52.9829189 * fract(dot(p, vec2(0.06711056, 0.00583715)))); }

// ---- sway, as in city.h
vec2 sway(uint b, float y) {
    if (b == 0u) return vec2(0);
    Bld q = pc.blds.b[b];
    float k = clamp(y / q.a.x, 0.0, 1.15), f = k * k * (3 - k) * .5, g = f * (1 - 1.25 * k) * 4;
    return q.b.xy * f + q.b.zw * g;
}

// ---- sky and haze
vec3 skyCol(vec3 d) {
    float h = max(d.y, 0.0), s = max(dot(d, FR.disc.xyz), 0.0);
    vec3 c = mix(FR.hor.rgb, FR.zen.rgb, pow(h, .42));
    float low = exp(-h * 5.0);
    c += FR.glow.rgb * (pow(s, 6.0) * .55 * low + pow(s, 40.0) * .6 + pow(s, 400.0) * 1.5);
    return c;
}
float thick(float y0, float dy, float L, float H) { // what lies between two heights, when the air thins out over H meters
    float k = dy / H;
    return exp(-max(y0, 0.0) / H) * L * (abs(k) < 1e-3 ? 1.0 - k * .5 : (1 - exp(-k)) / k);
}
vec3 haze0(vec3 col, vec3 rel) {
    float L = length(rel);
    vec3 d = rel / max(L, 1e-4);
    float a = (thick(FR.cam.y, rel.y, L, 2600.0) * 7.5e-5 + thick(FR.cam.y, rel.y, L, 260.0) * 7.0e-5) * FR.windv.w;
    vec3 T = exp(-a * vec3(.80, 1.0, 1.32));
    vec3 in_ = skyCol(normalize(vec3(d.x, max(d.y, 0.0) * .6 + .03, d.z))) * .92;
    in_ += NIGHT * vec3(.060, .036, .020) * exp(-max(FR.cam.y + rel.y * .5, 0.0) / 500.0); // the city lights its own haze
    return col * T + in_ * (1 - T);
}
// Downtown without an end: hall.w is how far one may see. What is that far off has turned into the sky behind it, so nobody sees where the city stops
vec3 beyond(vec3 d) { vec3 e = normalize(vec3(d.x, max(d.y, 0.0), d.z) + vec3(0, 1e-5, 0)); return haze0(skyCol(e), e * 60000.0); }
vec3 haze(vec3 col, vec3 rel) {
    vec3 c = haze0(col, rel);
    if (FR.hall.w > 0.0) c = mix(c, beyond(rel / max(length(rel), 1e-4)), smoothstep(FR.hall.w * .45, FR.hall.w, length(rel.xz)));
    return c;
}

// ---- how much light gets to a place
float openSky(vec3 wp) {
    vec3 q = vec3(wp.x / CITY.x, sqrt(max(wp.y - 3.0, 0.0) / FR.grid.w) * (47.0 / 48.0) + .5 / 48.0, wp.z / CITY.y);
    vec2 o = max(abs(q.xz - .5) - .5, 0.0) * CITY;
    return mix(textureLod(tSky, q, 0).r, 1.0, clamp((o.x + o.y) / 60.0, 0.0, 1.0));
}
const vec2 DISK[8] = vec2[](vec2(-.33, -.13), vec2(.47, -.38), vec2(-.06, .53), vec2(-.72, .43), vec2(.67, .30), vec2(.06, -.82), vec2(-.79, -.46), vec2(.38, .88));
float shadowAt(vec3 rel, vec3 n, vec2 frag) {
    float nl = dot(n, FR.sun.xyz);
    if (nl <= 0.0) return 0.0;
    float a = ign(frag) * 6.2832;
    mat2 r = mat2(cos(a), sin(a), -sin(a), cos(a));
    for (int c = 0; c < 4; c++) {
        float tex = FR.smr[c] * 2.0 / 2048.0;
        vec3 p = (FR.sm[c] * vec4(rel + n * tex * (1.6 + 1.5 * (1 - nl)), 1)).xyz;
        if (max(abs(p.x), abs(p.y)) > .985) continue;
        float s = 0, w = (c == 0 ? 2.2 : 1.8) / 2048.0;
        for (int i = 0; i < 6; i++) s += texture(tShadow, vec4(p.xy * .5 + .5 + r * DISK[i] * w, c, p.z - tex * FR.hall.z));
        return s / 6.0;
    }
    return 1.0;
}
uint cellAt(vec2 xz) { ivec2 c = clamp(ivec2(floor(xz / 96.0)) + 1, ivec2(0), GRID + 1); return pc.cells.c[c.y * (GRID.x + 2) + c.x]; }
vec3 bulb(vec3 p, vec3 n, vec3 l, float k) { vec3 d = l - p; float r2 = dot(d, d) + .6; return vec3(max(dot(n, d) / sqrt(r2), 0.0) * k / r2); }
vec3 lamps(vec3 p, vec3 n) { // the nearest street lamps. They stand where City::streets put them
    if (NIGHT < .02) return vec3(0);
    vec3 s = vec3(0);
    if (p.y < 34.0) {
        vec2 c = floor(p.xz / 96.0 + .5);
        for (int a = 0; a < 2; a++) {
            float across = a == 0 ? p.x - 96.0 * c.x : p.z - 96.0 * c.y, along = a == 0 ? p.z : p.x;
            if (abs(across) > 34.0) continue;
            float k = floor((along - 12.0) / 24.0 + .5);
            for (float i = -1; i <= 1; i++) {
                float t = 12.0 + 24.0 * (k + i), sd = mod(k + i, 2.0) > .5 ? -4.6 : 4.6;
                vec3 l = a == 0 ? vec3(96.0 * c.x + sd, 7.2, t) : vec3(t, 7.2, 96.0 * c.y + sd);
                uint f = cellAt(a == 0 ? vec2(l.x + 8.0, t) : vec2(t, l.z + 8.0));
                if ((f & (a == 0 ? 16u : 32u)) == 0u) continue;
                s += bulb(p, n, l, 34.0) * vec3(1, .72, .42);
            }
        }
    }
    if (abs(p.x - HWY) < 60.0 && p.y > 7.0 && p.y < 60.0) { // the interstate: tall lamps on the upper deck, strips of light under it
        float k = floor(p.z / 48.0 + .5), low = p.y < 15.6 ? 1.0 : 0.0;
        for (float i = -1; i <= 1; i++) s += bulb(p, n, vec3(HWY + low * sign(p.x - HWY) * 13.0, mix(28.0, 15.2, low), 48.0 * (k + i)), mix(170.0, 70.0, low)) * vec3(1, .80, .55);
    }
    return s * NIGHT;
}
vec3 heads(vec3 rel, vec3 n) { // of what you drive
    vec3 s = vec3(0);
    for (int i = 0; i < 2; i++) {
        if (FR.headP[i].w <= 0) continue;
        vec3 d = rel - FR.headP[i].xyz;
        float r2 = dot(d, d) + 1.0, c = dot(d, FR.headD[i].xyz) / sqrt(r2);
        s += smoothstep(FR.headD[i].w, FR.headD[i].w + .12, c) * FR.headP[i].w / r2 * max(dot(n, -d) / sqrt(r2), 0.0);
    }
    return s * vec3(1, .95, .85);
}
vec3 light(vec3 rel, vec3 n, float ao, float sh, float open_) {
    vec3 a = mix(FR.bounce.rgb, FR.amb.rgb, n.y * .5 + .5) * (open_ * .94 + .06);
    vec3 p = rel + FR.cam.xyz;
    if (abs(p.x - HWY) < 29.0 && p.y < 50.0 && p.z > HALL0 && p.z < HALL1) a += vec3(.30, .22, .14) * (.6 + .4 * n.y); // the hall under the big one is always lit
    return a * ao + FR.sunC.rgb * max(dot(n, FR.sun.xyz), 0.0) * sh + lamps(p, n) * ao + heads(rel, n);
}
vec3 signCol(uint h) { float a = float(h % 7u); return a < 1 ? vec3(1, .16, .10) : a < 2 ? vec3(.12, .75, 1) : a < 3 ? vec3(1, .62, .12) : a < 4 ? vec3(.2, 1, .45) : a < 5 ? vec3(1, .85, .7) : a < 6 ? vec3(1, .2, .6) : vec3(.9, .95, 1); }
