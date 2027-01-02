// common.glsl - the scene, the lights, and everything that happens to a ray inside a die.
// A die is a smooth maximum of half spaces. That function is convex, so Newton steps from outside always land on the surface.
#define S_OPA_A 0
#define S_OPA_B 1
#define S_PATTERN 2
#define S_PSCALE 3
#define S_SWIRL 4
#define S_CONTRAST 5
#define S_TINT 6
#define S_IOR 7
#define S_GLIT 8
#define S_GLITSZ 9
#define S_HOLO 10
#define S_FOIL 11
#define S_FOILSZ 12
#define S_ROUGH 13
#define S_IRID 14
#define S_DISP 15
#define S_METAL 16
#define S_CORE 18
#define S_CORESZ 19
#define S_INKMETAL 20
#define S_INKGLOW 21
#define S_TRIM 22
#define S_LIQUID 24
#define S_PGLOW 25
#define S_EDGE 26
#define S_HOLLOW 27
#define S_GLOW 28
#define S_UV 29
#define S_CHANGE 30
#define S_RATE 31
#define S_STONE 32
#define S_RAISED 34
#define S_DICHRO 35
#define S_CRACK 36
#define S_SOFT 37
#define S_GRATE 38
#define S_INCL 39
#define S_INCLK 40
#define C_NEON 6
#define C_SHIFT 7
#define C_GLOW 8
#define C_INCL 9
#define C_A 0
#define C_B 1
#define C_GLIT 2
#define C_FOIL 3
#define C_CORE 4
#define C_INK 5
#define LMH tab[0].w   // the light map covers -LMH..LMH on the table
#define FAR_ tab[0].z  // how big the scene is: 1 for a plain set of dice
#define M_FELT 0
#define M_METAL 5
#define M_STONE 6
#define M_CLEAR 7
#define M_BLOCKS 8
#define M_NEON 15
#define M_WAX 16
const float PI = 3.14159265;
#ifdef LITE
const bool FULL = true;
#else
layout(constant_id = 0) const bool FULL = true;   // false: without the special effects, which the graphics driver has done in a fraction of the time. The studio opens with that one while the full one is still being translated
#endif

struct Die { vec4 ax, ay, az, pos, info, ext; vec4 s[11]; vec4 c[10]; };   // axes in world space (w: how far the liquid leans in x and z, seconds at rest); info: first plane, planes, rounding, first cell; ext: grinding ball (0 none), width of the bars of a cage (0 solid), planes with a number, side on top + 256 * kind of spokes. c[0].w: how much open sky the die sees
struct Face { vec4 n, c, u, v; };                                   // plane, label center + half size, label right, label up
struct Orb { vec4 p, c; };                                          // glowing ball: center + radius, color + 1 for a flame
struct Zone { vec4 p, s, c, d; };                                   // a floor on the table: x z cos sin, shape hx hz material, color + gloss, second color
struct Group { vec4 s, i, ca, cb, da, db; };                        // a prop: bounding ball, first part + parts + two materials, two colors + gloss, their darker partners
struct Part { vec4 a, x, y, z, m; };                                // center + type (0 box, 1 tube), three axes + half sizes (tube: radius, half height, wall), m: slot slope rounding -
layout(std430, binding = 0) readonly buffer Scene {
    vec4 cam[4];      // position, right (w: aspect), up (w: tan half fov), forward (w: focus distance)
    vec4 sky[4];      // top, horizon, bottom, backdrop
    vec4 lit[32];     // eight distant lamps: direction + half width, color + half height, right + shape, up + softness
    vec4 tab[4];      // kind gloss scene-size light-map-half-size, color a, color b, lens radius + time + black light + how warm the lamps are
    ivec4 cnt;        // dice, distant lamps, glowing balls, props
    ivec4 cnt2;       // zones, views into fractals, -, -
    Orb orb[8];
    Zone zone[8];
    Group grp[36];    // MAXGRP and MAXPART in vk.h
    Part part[400];
    vec4 pane[36];    // a view into a fractal: eye + distance to the surface, direction + depth, left top right bottom in parts of the picture
    vec4 pcam[4];     // the camera of the frame before (vk.h fills it in), to find a spot in the last picture
    vec4 pdie[48];    // and where the dice were then: three axes and the place of each
    Die dice[12];
    Face faces[];
};
layout(binding = 1) uniform sampler2D atlas;
layout(binding = 2) uniform sampler3D noiseT;
layout(binding = 3) uniform sampler2D lightT;
layout(push_constant) uniform PC { vec4 res; ivec4 fr; } pc;   // res: w h alpha -, fr: seed spp mode firstChannel. mode 2: swift while something moves, without what takes many frames to come out clean

uint g_seed;
uint pcg(uint v) { uint s = v * 747796405u + 2891336453u; uint w = ((s >> ((s >> 28u) + 4u)) ^ s) * 277803737u; return (w >> 22u) ^ w; }
void seedRnd(uvec2 p, uint f) { g_seed = pcg(p.x + pcg(p.y + pcg(f))); }
float rnd() { g_seed = g_seed * 747796405u + 2891336453u; uint w = ((g_seed >> ((g_seed >> 28u) + 4u)) ^ g_seed) * 277803737u; return float((w >> 22u) ^ w) * (1.0 / 4294967296.0); }
vec3 hash3(ivec3 c, uint k) { uvec3 v = uvec3(c + 4096) * 1664525u + 1013904223u + k * 977u; v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y; v ^= v >> 16u; v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y; return vec3(v & 0xFFFFFFu) / 16777216.0; }
vec3 rndBall() { float z = rnd() * 2.0 - 1.0, a = rnd() * 2.0 * PI, r = sqrt(1.0 - z * z); return vec3(r * cos(a), r * sin(a), z) * pow(rnd(), 1.0 / 3.0); }
float sv(int i, int k) { return dice[i].s[k >> 2][k & 3]; }
vec3 toL(int i, vec3 v) { return vec3(dot(v, dice[i].ax.xyz), dot(v, dice[i].ay.xyz), dot(v, dice[i].az.xyz)); }
vec3 toW(int i, vec3 v) { return dice[i].ax.xyz * v.x + dice[i].ay.xyz * v.y + dice[i].az.xyz * v.z; }
vec3 noise(vec3 p) { return texture(noiseT, p).rgb; }
vec3 rainbow(float t) { return 0.5 + 0.5 * cos(6.2831853 * (t + vec3(0.0, 0.33, 0.67))); }

// ---- lights ----
float g_vis = 1.0; vec3 g_pos = vec3(0);   // where irr() is asked for, and how open that place is
float lampShape(int k, vec2 q) {   // q: -1..1 across the lamp
    int s = int(lit[k * 4 + 2].w); float e = 0.01 + lit[k * 4 + 3].w; vec2 a = abs(q); float r = length(q);
    if (s == 1) return smoothstep(0.0, e, 1.0 - r) * (0.8 + 0.2 * (1.0 - r));
    if (s == 2) return smoothstep(0.0, e * 0.4, 1.0 - r) * smoothstep(0.0, e * 0.4, r - 0.66);
    float m = min(1.0 - a.x, 1.0 - a.y); if (m <= 0.0) return 0.0; float v = smoothstep(0.0, e, m) * (0.75 + 0.25 * m); if (s == 3) v *= smoothstep(0.05, 0.05 + e * 0.5, a.x) * smoothstep(0.05, 0.05 + e * 0.5, a.y); return v;
}
float lampArea(int k) { int s = int(lit[k * 4 + 2].w); return 4.0 * lit[k * 4].w * lit[k * 4 + 1].w * (s == 1 ? 0.78 : s == 2 ? 0.44 : s == 3 ? 0.88 : 1.0); }
vec3 skyBase(vec3 d) { return d.y > 0.0 ? mix(sky[1].rgb, sky[0].rgb, sqrt(d.y)) : mix(sky[1].rgb, sky[2].rgb, sqrt(-d.y)); }
vec3 env(vec3 d) {
    vec3 c = skyBase(d);
    for (int k = 0; k < cnt.y; k++) {
        float z = dot(d, lit[k * 4].xyz); if (z <= 0.0) continue; vec2 q = vec2(dot(d, lit[k * 4 + 2].xyz), dot(d, lit[k * 4 + 3].xyz)) / z / vec2(lit[k * 4].w, lit[k * 4 + 1].w);
        if (max(abs(q.x), abs(q.y)) < 1.0) c += lit[k * 4 + 1].rgb * lampShape(k, q);
    }
    return c;
}
bool hitOrb(vec3 o, vec3 d, inout float t, bool flame, out vec3 c) {   // the nearest glowing ball before t
    bool h = false; c = vec3(0);
    for (int k = 0; k < cnt.z; k++) {
        vec3 s = flame && orb[k].c.w > 0.5 ? vec3(1, 0.42, 1) : vec3(1), q = (o - orb[k].p.xyz) * s, e = d * s; float r = orb[k].p.w, a = dot(e, e), b = dot(q, e), x = b * b - a * (dot(q, q) - r * r); if (x <= 0.0) continue;
        float u = (-b - sqrt(x)) / a; if (u > 1e-4 && u < t) { t = u; h = true; vec3 n = (q + e * u) / r; c = orb[k].c.rgb; if (flame && orb[k].c.w > 0.5) c *= mix(vec3(0.25, 0.35, 0.9), vec3(1.0), smoothstep(-0.95, -0.2, n.y)) * mix(1.5, 0.7, smoothstep(0.2, 1.0, n.y)); }
    }
    return h;
}
vec3 irr(vec3 n) {   // light arriving on a matte surface, divided by pi
    vec3 c = mix(sky[2].rgb, sky[0].rgb, n.y * 0.5 + 0.5) * 0.6 + sky[1].rgb * 0.4;
    for (int k = 0; k < cnt.y; k++) { float A = lampArea(k); c += lit[k * 4 + 1].rgb * (A / (1.0 + 0.6 * A)) * 0.8 / PI * max(0.0, dot(n, lit[k * 4].xyz) * 0.85 + 0.15); }
    for (int k = 0; k < cnt.z; k++) { vec3 v = orb[k].p.xyz - g_pos; float r2 = orb[k].p.w * orb[k].p.w, d2 = max(dot(v, v), r2); c += orb[k].c.rgb * r2 / d2 * max(0.0, dot(n, v) / sqrt(d2) * 0.85 + 0.15); }
    return c * g_vis;
}

// ---- props: boxes and tubes. Only the way in counts, so a ray that starts on or inside a part leaves it freely ----
struct PHit { float t; vec3 n, lp; int part, g; };
bool hitProps(vec3 o, vec3 d, float far, bool solid, out PHit H) {   // solid: clear plastic does not count
    H.t = far; H.n = H.lp = vec3(0); H.part = H.g = -1;
    for (int g = 0; g < cnt.w; g++) {
        vec3 q = o - grp[g].s.xyz; float b = dot(q, d), c = dot(q, q) - grp[g].s.w * grp[g].s.w, x = b * b - c; if (x < 0.0 || (c > 0.0 && (b > 0.0 || -b - sqrt(x) > H.t))) continue;
        int a = int(grp[g].i.x), e = a + int(grp[g].i.y);
        for (int k = a; k < e; k++) {
            if (solid && (part[k].m.w > 0.5 || int(part[k].m.x > 0.5 ? grp[g].i.w : grp[g].i.z) == M_CLEAR)) continue;
            vec3 v = o - part[k].a.xyz, lo = vec3(dot(v, part[k].x.xyz), dot(v, part[k].y.xyz), dot(v, part[k].z.xyz)), ld = vec3(dot(d, part[k].x.xyz), dot(d, part[k].y.xyz), dot(d, part[k].z.xyz)), h = vec3(part[k].x.w, part[k].y.w, part[k].z.w);
            ld = mix(ld, vec3(1e-7), lessThan(abs(ld), vec3(1e-7))); vec3 sg = sign(ld);
            if (part[k].a.w < 0.5) {
                vec3 inv = 1.0 / ld, n = (-sg * h - lo) * inv, f = (sg * h - lo) * inv; float tn = max(n.x, max(n.y, n.z)), tf = min(f.x, min(f.y, f.z));
                if (tn < tf && tn > 1e-4 && tn < H.t) { H.t = tn; H.part = k; H.g = g; H.lp = lo + ld * tn; H.n = n.x == tn ? vec3(-sg.x, 0, 0) : n.y == tn ? vec3(0, -sg.y, 0) : vec3(0, 0, -sg.z); }
            } else {
                float m = part[k].m.y, A = ld.x * ld.x + ld.z * ld.z - m * m * ld.y * ld.y; bool hollow = h.z < h.x - 0.001;
                for (int s = 0; s < (hollow ? 2 : 1); s++) {
                    float r0 = h.x - (s == 1 ? h.z : 0.0) + m * lo.y, B = lo.x * ld.x + lo.z * ld.z - m * ld.y * r0, C = lo.x * lo.x + lo.z * lo.z - r0 * r0, D = B * B - A * C; if (D <= 0.0 || abs(A) < 1e-7) continue;
                    float t = (-B + (s == 0 ? -sqrt(D) : sqrt(D))) / A; vec3 p = lo + ld * t; if (t > 1e-4 && t < H.t && abs(p.y) <= h.y) { H.t = t; H.part = k; H.g = g; H.lp = p; H.n = normalize(vec3(p.x, -m * length(p.xz), p.z)) * (s == 0 ? 1.0 : -1.0); }
                }
                float t = (-sg.y * h.y - lo.y) / ld.y; vec3 p = lo + ld * t; float r = length(p.xz), ro = h.x + m * p.y; if (t > 1e-4 && t < H.t && r <= ro && (!hollow || r >= ro - h.z)) { H.t = t; H.part = k; H.g = g; H.lp = p; H.n = vec3(0, -sg.y, 0); }
            }
        }
    }
    if (H.part < 0) return false; int k = H.part; vec3 n = H.n;
    if (part[k].a.w < 0.5) { vec3 h = vec3(part[k].x.w, part[k].y.w, part[k].z.w), e = clamp(1.0 - (h - abs(H.lp)) / part[k].m.z, 0.0, 1.0); n = normalize(n + sign(H.lp) * e * e * (1.0 - abs(n)) * 0.8); }   // edges are rounded over
    H.n = part[k].x.xyz * n.x + part[k].y.xyz * n.y + part[k].z.xyz * n.z; if (dot(H.n, d) > 0.0) H.n = normalize(H.n - d * (dot(H.n, d) + 0.02)); return true;
}

// ---- the solid ----
float field(int i, vec3 p, out vec3 g) {
    int a = int(dice[i].info.x), n = int(dice[i].info.y); float k = dice[i].info.z, s = 0.0; g = vec3(0);
    for (int f = 0; f < n; f++) { vec4 q = faces[a + f].n; float w = exp((dot(p, q.xyz) - q.w) / k); s += w; g += q.xyz * w; }
    if (dice[i].ext.x > 0.0) { float l = length(p), w = exp((l - dice[i].ext.x) / k); s += w; g += p / l * w; }   // ground down to a ball
    g /= s; return k * log(s);
}
// a cage: walls along every edge, the numbers standing free in the windows, held by spokes. Negative in the metal
float cageAt(int i, vec3 p) {
    int a = int(dice[i].info.x), n = int(dice[i].info.y), b = 0; float w = dice[i].ext.y, k = dice[i].info.z, h1 = -1e9, e = 1e9, s = 0.0; for (int f = 0; f < n; f++) { vec4 q = faces[a + f].n; float h = dot(p, q.xyz) - q.w; if (h > h1) { h1 = h; b = f; } }
    vec3 N = faces[a + b].n.xyz; for (int f = 0; f < n; f++) { vec4 q = faces[a + f].n; float h = dot(p, q.xyz) - q.w; s += exp((h - h1) / k); if (f != b) e = min(e, (h1 - h) / max(length(q.xyz - N), 1e-3)); } float m = e - w;
    if (b < int(dice[i].ext.z)) {
        Face F = faces[a + b]; vec2 q = vec2(dot(p - F.c.xyz, F.u.xyz), dot(p - F.c.xyz, F.v.xyz)), u = q / F.c.w; float t = w * 0.42; int sp = int(dice[i].ext.w) >> 8 & 3;
        if (max(abs(u.x), abs(u.y)) < 0.985) { int cell = int(dice[i].info.w) + b; m = min(m, (0.49 - textureLod(atlas, (vec2(cell & 15, cell >> 4) + vec2(u.x, -u.y) * 0.5 + 0.5) / 16.0, 0.0).r) * 0.21875 * F.c.w); } else m = min(m, max(length(q) - F.c.w * 1.1, 0.03 * F.c.w));
        if (sp == 0) m = min(m, min(abs(q.y), max(abs(q.x), q.y)) - t); else { float r = length(q), g = atan(q.x, q.y), c = 2.0 * PI / (sp == 1 ? 3.0 : 8.0); g = mod(g + (sp == 1 ? 0.0 : 0.0) + c * 0.5, c) - c * 0.5; m = min(m, (abs(g) > PI * 0.5 ? r : r * abs(sin(g))) - t); }
    }
    return max(h1 + k * log(s), max(m, -h1 - w * 1.15));
}
bool sharpHit(int i, vec3 o, vec3 d, out float tn, out float tf) {
    int a = int(dice[i].info.x), n = int(dice[i].info.y); tn = -1e9; tf = 1e9;
    for (int f = 0; f < n; f++) { vec4 q = faces[a + f].n; float h = dot(o, q.xyz) - q.w, v = dot(d, q.xyz); if (abs(v) < 1e-7) { if (h > 0.0) return false; continue; } float t = -h / v; if (v < 0.0) tn = max(tn, t); else tf = min(tf, t); }
    float r = dice[i].ext.x; if (r > 0.0) { float b = dot(o, d), D = b * b - dot(o, o) + r * r; if (D <= 0.0) return false; D = sqrt(D); tn = max(tn, -b - D); tf = min(tf, -b + D); }
    return tn < tf;
}
bool caged(int i) { return FULL && dice[i].ext.y > 0.0; }
float coreR(int i) { return caged(i) ? min(dice[i].pos.w * 0.62, max(0.0, faces[int(dice[i].info.x)].n.w - dice[i].ext.y * 1.3)) * dice[i].s[4].w : dice[i].pos.w * dice[i].s[4].w * 0.62; }
// local space; true when the ray enters the die in front of o. In a cage it may also have found the ball in the middle: then g is longer than 1
// a stellated die: every point that lies outside fewer than m of its planes (they come behind the planes of the hull). This is the m-th largest
// distance to them, which never overestimates how far the surface is, so a ray may walk by it
float starAt(int i, vec3 p, out vec3 n) {
    int a = int(dice[i].info.x) + int(dice[i].info.y), many = int(dice[i].c[1].w), m = int(dice[i].c[2].w); vec4 top = vec4(-1e9); ivec4 id = ivec4(0);
    for (int f = 0; f < many; f++) { vec4 q = faces[a + f].n; float h = dot(p, q.xyz) - q.w; int at = f; for (int z = 0; z < 4; z++) if (h > top[z]) { float th = top[z]; int ti = id[z]; top[z] = h; id[z] = at; h = th; at = ti; } }
    n = faces[a + id[m - 1]].n.xyz; return top[m - 1];
}
vec4 qm(vec4 a, vec4 b) { return vec4(a.w * b.xyz + b.w * a.xyz + cross(a.xyz, b.xyz), a.w * b.w - dot(a.xyz, b.xyz)); }   // quaternions: x y z w
vec3 qr(vec4 q, vec3 v) { vec3 t = 2.0 * cross(q.xyz, v); return v + q.w * t + cross(q.xyz, t); }
bool enter(int i, vec3 o, vec3 d, out float t, out vec3 g) {
    float tn, tf; g = vec3(0); t = 0.0; if (!sharpHit(i, o, d, tn, tf) || tn < 0.0) return false; t = tn; float f = 1.0;
    if (dice[i].c[9].w > 6.5) { float R = dice[i].pos.w; for (int k = 0; k < 60; k++) { f = starAt(i, o + d * t, g); if (f < 5e-4 * R) return true; t += f; if (t > tf) return false; } return false; }
    if (caged(i)) {
        float R = dice[i].pos.w, tc = 1e9; if (dice[i].s[4].z > 0.5) { float rc = coreR(i), b = dot(o, d), q = b * b - dot(o, o) + rc * rc; if (q > 0.0) tc = -b - sqrt(q); } float far = min(tf, tc);
        vec3 p = o; int ph = -1; for (int k = 0; k < 95; k++) {   // first the way to the metal, then four probes for its slope: one loop, so that the big function is compiled only once
            vec3 s = vec3((ph + 3) >> 1 & 1, ph >> 1 & 1, ph & 1) * 2.0 - 1.0; f = cageAt(i, ph < 0 ? o + d * t : p + s * 0.004 * R);
            if (ph >= 0) { g += s * f; if (++ph == 4) break; } else if (f < 0.0012 * R || k == 89) { if (f > 0.01 * R) return false; p = o + d * t; ph = 0; }
            else { t += max(f * 0.8, 0.004 * R); if (t >= far) { if (tc >= tf) return false; t = tc; g = normalize(o + d * t) * 2.0; return true; } }
        } g = normalize(g + 1e-7); if (dot(g, d) > -0.02) g = normalize(g - d * (dot(g, d) + 0.05)); return true;
    }
    for (int k = 0; k < 9; k++) { f = field(i, o + d * t, g); if (f < 2e-4) break; float v = dot(g, d); if (v > -1e-3) return false; t -= f / v; if (t > tf) return false; }
    if (f > 0.006) return false; g = normalize(g); return true;
}
float leave(int i, vec3 o, vec3 d, out vec3 g) {
    float tn, tf; g = d; if (!sharpHit(i, o, d, tn, tf)) return 0.0; float t = tf;
    for (int k = 0; k < 9; k++) { float f = field(i, o + d * t, g); if (f < 2e-4) break; float v = dot(g, d); if (v < 1e-3) break; t -= f / v; }
    g = normalize(g); return max(t, 0.0);
}
bool hitDice(vec3 o, vec3 d, int skip, out int id, out float t, out vec3 lp, out vec3 g) {
    id = -1; t = 1e9; lp = g = vec3(0);
    for (int i = 0; i < cnt.x; i++) {
        if (i == skip) continue; vec3 q = o - dice[i].pos.xyz; float b = dot(q, d), c = dot(q, q) - dice[i].pos.w * dice[i].pos.w; if (b * b < c || (c > 0.0 && b > 0.0)) continue;
        vec3 lo = toL(i, q), ld = toL(i, d), gg; float tt; if (enter(i, lo, ld, tt, gg) && tt < t) { t = tt; id = i; lp = lo + ld * tt; g = gg; }
    }
    return id >= 0;
}
// how much of this spot is engraved, and the normal inside the groove. Leaves behind what glows here: neon edges, light around the numbers
vec3 g_neon = vec3(0);
float engraving(int i, vec3 p, inout vec3 g) {
    g_neon = vec3(0); if (dot(g, g) > 1.5) return 0.0;   // the ball inside a cage
    int a = int(dice[i].info.x), n = int(dice[i].info.y), b = 0; float h1 = -1e9, h2 = -1e9;
    for (int f = 0; f < n; f++) { vec4 q = faces[a + f].n; float h = dot(p, q.xyz) - q.w; if (h > h1) { h2 = h1; h1 = h; b = f; } else h2 = max(h2, h); }
    Face F = faces[a + b]; float ink = 0.0, trim = sv(i, S_TRIM), size = dice[i].pos.w; if (caged(i)) { if (h1 < -0.02 * size) return 0.0; trim = 0.0; }
    if (trim > 0.01) { float e = (h1 - h2) / size, c = 0.075 + trim * 0.03, w = 0.006 + trim * 0.022; ink = 1.0 - smoothstep(w - 0.004, w + 0.004, abs(e - c)); }
    float tube = sv(i, S_EDGE); if (tube > 0.01) { float e = (h1 - h2) / size, w = 0.012 + tube * 0.035; vec3 c = dice[i].c[C_NEON].rgb; g_neon = mix(c, vec3(1), 0.35 * smoothstep(w * 0.6, 0.0, e)) * smoothstep(w, w * 0.7, e) * (2.0 + 3.0 * tube) + c * exp(-max(e - w, 0.0) * 14.0) * 0.5 * tube; }
    vec2 uv = vec2(dot(p - F.c.xyz, F.u.xyz), -dot(p - F.c.xyz, F.v.xyz)) / F.c.w; if (b >= int(dice[i].ext.z) || max(abs(uv.x), abs(uv.y)) >= 0.985) return ink;
    int cell = int(dice[i].info.w) + b; vec2 o = vec2(cell & 15, cell >> 4), q = (o + uv * 0.5 + 0.5) / 16.0; float e = 1.5 / 4096.0;
    float s = textureLod(atlas, q, 0.0).r; vec2 gr = vec2(textureLod(atlas, q + vec2(e, 0), 0.0).r - s, textureLod(atlas, q + vec2(0, e), 0.0).r - s);
    float in_ = smoothstep(0.485, 0.515, s), wall = in_ * (1.0 - smoothstep(0.5, 0.66, s)); if (caged(i)) return in_; if (sv(i, S_RAISED) > 0.5) { wall = smoothstep(0.40, 0.46, s) * (1.0 - smoothstep(0.54, 0.64, s)); wall *= -1.7; }   // raised numbers slope the other way
    if (wall != 0.0 && dot(gr, gr) > 1e-9) { gr = normalize(gr); g = normalize(g + (F.u.xyz * gr.x - F.v.xyz * gr.y) * wall * 0.9); }
    if (sv(i, S_HOLLOW) > 0.5) { in_ *= 1.0 - smoothstep(0.60, 0.63, s); g_neon += dice[i].c[C_INK].rgb * sv(i, S_INKGLOW) * 0.8 * smoothstep(0.1, 0.5, s) * (1.0 - in_); }   // only the outline, like a bent glass tube
    return max(ink, in_);
}

// ---- the table ----
vec3 matAlbedo(int k, vec2 p, vec3 a, vec3 b) {
    if (k == 0) { float f = noise(vec3(p * 1.7, 0.3)).x * 0.5 + noise(vec3(p * 4.3, 0.7)).y * 0.5, w = noise(vec3(p * 0.06, 0.1)).z; return mix(a, b, clamp(f * 1.5 - 0.35, 0.0, 1.0)) * (0.8 + 0.4 * w); }                                  // felt
    if (k == 1) { float pl = floor(p.y / 2.6), e = abs(fract(p.y / 2.6) - 0.5); vec2 q = p + vec2(pl * 7.3, 0); vec3 w = noise(vec3(q.x * 0.03, q.y * 0.16, pl * 0.37)); float r = fract((q.y + w.x * 5.0 + w.y * 2.0) * 0.9), g = noise(vec3(q.x * 0.12, q.y * 3.1, 0.5)).x; r = smoothstep(0.0, 0.75, r) * (1.0 - smoothstep(0.75, 1.0, r)); return mix(a, b, clamp(r * 0.75 + g * 0.6 - 0.2, 0.0, 1.0)) * (0.85 + 0.3 * w.z) * (1.0 - 0.75 * smoothstep(0.494, 0.499, e)); }   // planks
    if (k == 2) { p = mat2(0.82, 0.57, -0.57, 0.82) * p; vec3 w = noise(vec3(p * 0.021, 0.2)) - 0.5, w2 = noise(vec3(p.yx * 0.13 + w.xy, 0.45)) - 0.5; vec3 v = noise(vec3(p * vec2(0.03, 0.05) + w.xy * 0.4 + w2.xy * 0.07, 0.6 + w.z * 0.2 + p.x * 0.011)); float r = 1.0 - abs(v.x * 2.0 - 1.0), q = 1.0 - abs(v.y * 2.0 - 1.0); return mix(a, b, clamp(pow(r, 22.0) * (0.4 + w2.z) + pow(q, 60.0) * 0.45 + (v.z - 0.4) * 0.4, 0.0, 1.0)); }   // marble
    if (k == 3 || k == M_CLEAR || k >= M_NEON) return a;                                                                                         // lacquer
    if (k == M_METAL) return a * (0.88 + 0.24 * noise(vec3(p.x * 0.05, p.y * 2.3, 0.4)).x);                                                       // brushed metal
    if (k == M_STONE || k == M_BLOCKS) { bool bl = k == M_BLOCKS; p *= bl ? 0.8 : 1.25; float row = floor(p.y); vec2 q = vec2(p.x * 0.55 + (bl ? hash3(ivec3(row, 1, 7), 5u).x : fract(row * 0.5)), p.y), c = floor(q), f = abs(fract(q) - 0.5); vec3 h = hash3(ivec3(c, 7), 3u); float e = min((0.5 - f.x) / 0.55, 0.5 - f.y) + (noise(vec3(p * 0.5, 0.2)).x - 0.5) * 0.05, g = noise(vec3(p * 0.9, h.x)).y; return mix(b * 0.55, mix(a, b, clamp(g * 0.7 + h.y * 0.6 - 0.35, 0.0, 1.0)) * (0.75 + 0.45 * h.z), smoothstep(0.03, 0.075, e)) * (bl ? 0.75 + 0.5 * noise(vec3(p * 2.1, 0.6)).z : 1.0); }   // bricks, or big rough blocks
    if (k > M_BLOCKS) {
        vec3 w = noise(vec3(p * 0.09, 0.15)), m = noise(vec3(p * 0.45 + w.xy * 0.3, 0.55)), f = noise(vec3(mat2(0.83, 0.56, -0.56, 0.83) * p * 0.57 + w.zx * 0.2, 0.35 + w.y * 0.2));   // the noise repeats after 1, so nothing fine may come from a large factor
        if (k == 9) { vec2 q = mat2(0.9, 0.44, -0.44, 0.9) * p * 2.7, g = floor(q); vec3 h = hash3(ivec3(g, 5), 13u); float r = h.z > 0.55 ? 0.03 + 0.5 * (h.z - 0.55) * (h.z - 0.3) : 0.0; return mix(a, b, clamp(w.x * 0.9 + m.y * 0.5 - 0.35, 0.0, 1.0)) * (0.85 + 0.25 * f.x) * (1.0 - 0.6 * smoothstep(r, r * 0.6 - 0.001, length(q - g - 0.25 - 0.5 * h.xy))); }   // concrete with pores
        if (k == 10) { float row = floor(p.y / 0.46), v = fract(p.y / 0.46) * 2.0 - 1.0; vec3 h = hash3(ivec3(row, 3, 11), 7u); float n = abs(fract(p.x / 2.1 + h.x) - 0.5) * 2.1; return mix(a, b, 0.5 * h.y * m.x + 0.3 * f.x * f.x) * (0.25 + 0.8 * sqrt(max(0.0, 1.0 - v * v))) * (1.0 - 0.6 * smoothstep(0.05, 0.02, n)) * (1.0 + 0.25 * smoothstep(0.16, 0.06, n)); }   // bamboo poles with their nodes
        if (k == 11) return mix(mix(a, b, smoothstep(0.35, 0.62, m.x * 0.7 + w.y * 0.3)), a * vec3(1.35, 1.15, 0.8), smoothstep(0.52, 0.72, f.x * 0.5 + m.z * 0.5)) * (0.7 + 0.5 * f.y);   // rust in flakes
        if (k == 12) return mix(mix(a, b, 0.6 * f.x * m.y), vec3(0.30, 0.13, 0.06), smoothstep(0.50, 0.66, m.x * 0.6 + w.z * 0.4)) * (0.8 + 0.35 * f.z);   // copper that shows where the green is worn off
        if (k == 13) { vec2 c = floor(p / 0.17), q = fract(p / 0.17) * 2.0 - 1.0; bool up = mod(c.x + c.y, 4.0) < 2.0; float v = up ? q.x : q.y; return mix(b, a, (up ? 0.95 : 0.35) * (1.0 - 0.7 * v * v)); }   // twill weave
        vec3 c = mix(a, b, 0.25 * f.x); for (int i = 0; i < 2; i++) { vec2 q = (i == 0 ? mat2(0.88, 0.47, -0.47, 0.88) * 1.7 : mat2(0.6, -0.8, 0.8, 0.6) * 3.4) * p + float(i) * 5.3, g = floor(q); vec3 h = hash3(ivec3(g, i), 9u), e = hash3(ivec3(g, i), 31u); vec2 d = mat2(cos(h.z * 6.3), sin(h.z * 6.3), -sin(h.z * 6.3), cos(h.z * 6.3)) * (q - g - 0.27 - 0.46 * h.xy); float r = max(abs(d.x) * (1.0 + e.x), max(abs(d.y), dot(abs(d), vec2(0.72)))); c = mix(c, e.y < 0.35 ? a * vec3(0.72, 0.36, 0.26) : e.y < 0.65 ? a * 0.2 : e.y < 0.85 ? a * vec3(0.36, 0.5, 0.45) : vec3(0.9), smoothstep(0.02, -0.02, r + 0.03 - 0.30 * e.z)); } return c;   // terrazzo: chips of two sizes
    }
    vec3 w = noise(vec3(p * 0.4, 0.4)); float l = noise(vec3(p * 1.3 + w.xy * 0.2, 0.8)).x; return mix(a, b, smoothstep(0.42, 0.62, l) * 0.6 + w.z * 0.3);   // leather
}
// the floor of a tray, or the bare table; returns the polish
float floorAt(vec2 p, out vec3 alb) {
    int m = int(tab[0].x); float gl = tab[0].y; vec3 A = tab[1].rgb, B = tab[2].rgb; for (int k = 0; k < cnt2.x; k++) {
        vec2 r = p - zone[k].p.xy, q = vec2(r.x * zone[k].p.z - r.y * zone[k].p.w, r.x * zone[k].p.w + r.y * zone[k].p.z); vec2 a = abs(q); int s = int(zone[k].s.x); float h = zone[k].s.y;
        if (s == 0 ? (a.x < h && a.y < zone[k].s.z) : s == 1 ? dot(q, q) < h * h : max(a.y, a.x * 0.8660254 + a.y * 0.5) < h) { m = int(zone[k].s.w); p = q; A = zone[k].c.rgb; B = zone[k].d.rgb; gl = zone[k].c.w; break; }
    }
    alb = matAlbedo(m, p, A, B); return gl;
}
float g_gloss = 0.0;   // the polish of the spot tableCol() was asked for last
vec3 tableAlbedo(vec2 p) { vec3 a; g_gloss = floorAt(p, a); return a; }
vec3 propAlbedo(PHit h, out int mat, out float gloss) {
    int k = h.part; if (part[k].m.w > 0.5) { mat = M_CLEAR; gloss = 1.0; return vec3(0.75, 0.9, 1.0); } bool B = part[k].m.x > 0.5; mat = int(B ? grp[h.g].i.w : grp[h.g].i.z); vec4 a = B ? grp[h.g].cb : grp[h.g].ca; vec3 b = B ? grp[h.g].db.rgb : grp[h.g].da.rgb; gloss = a.w; vec2 q; vec3 s = vec3(part[k].x.w, part[k].y.w, part[k].z.w), p = h.lp;
    if (part[k].a.w > 0.5) { q = abs(p.y) > s.y - 0.002 ? p.xz : vec2(atan(p.z, p.x) * s.x, p.y); if (mat == 1) q = q.yx; }
    else { vec3 e = abs(abs(p) - s); vec2 z; if (e.x < e.y && e.x < e.z) { q = p.zy; z = s.zy; } else if (e.y < e.z) { q = p.xz; z = s.xz; } else { q = p.xy; z = s.xy; } if (mat != M_STONE && mat != M_BLOCKS && z.y > z.x) q = q.yx; }
    if (mat == 1) q = q * 1.9 + 1.3; if (mat != M_STONE && mat != M_BLOCKS) q += float(k & 15) * 3.71; return matAlbedo(mat, q, a.rgb, b);
}
vec3 fadeOut(vec3 c, vec2 p) { return mix(c, sky[3].rgb, smoothstep(11.0, 34.0, length(p) / FAR_)); }
vec3 tableCol(vec2 p) {
    g_vis = 1.0; g_pos = vec3(p.x, 0, p.y); vec3 L = irr(vec3(0, 1, 0)); vec2 q = p / (2.0 * LMH) + 0.5; float e = max(abs(p.x), abs(p.y)) / LMH; if (e < 1.0) L = mix(textureLod(lightT, q, 0.0).rgb, L, smoothstep(0.8, 1.0, e)); return fadeOut(tableAlbedo(p) * L, p);
}
float schlick(float c, float f0) { return f0 + (1.0 - f0) * pow(clamp(1.0 - c, 0.0, 1.0), 5.0); }
float fresnel(float c, float eta) { float s2 = (1.0 - c * c) / (eta * eta); if (s2 >= 1.0) return 1.0; float t = sqrt(1.0 - s2), a = (c - eta * t) / (c + eta * t), b = (eta * c - t) / (eta * c + t); return 0.5 * (a * a + b * b); }   // eta: far side / near side

// ---- what is inside ----
vec2 boxUv(vec3 q) { vec3 a = abs(q); return a.x > a.y && a.x > a.z ? q.zy : a.y > a.z ? q.xz : q.xy; }
float circuit(vec2 p) {   // traces between pads; positive on the copper
    vec2 c = floor(p), f = fract(p) - 0.5; ivec2 i = ivec2(c); float d = 1e9; int n = 0;
    for (int k = 0; k < 4; k++) { ivec2 s = k == 0 ? ivec2(1, 0) : k == 1 ? ivec2(-1, 0) : k == 2 ? ivec2(0, 1) : ivec2(0, -1); vec3 h = hash3(ivec3(i + min(s, ivec2(0)), k >> 1), 51u); if (h.x > 0.56) continue; n++; vec2 u = vec2(s); float along = clamp(dot(f, u), 0.0, 0.5); d = min(d, length(f - u * along)); }
    float r = length(f); if (n == 1 || n == 4) return max(0.075 - d, 0.0) > 0.0 && r > 0.24 ? 0.075 - d : 0.07 - abs(r - 0.17); return n == 0 ? 0.05 - r : 0.075 - d;
}
float pattern(int i, vec3 p) {
    int k = int(sv(i, S_PATTERN) + 0.5); if (k == 0) return 0.0; float R = dice[i].pos.w; vec3 q = p / R + 0.013 * dice[i].info.w; float f = sv(i, S_PSCALE), sw = sv(i, S_SWIRL), c = sv(i, S_CONTRAST), m = 0.0;
    vec3 w = noise(q * f * 0.11 + 0.21) - 0.5; vec3 qq = q * f * 0.16 + w * sw * 0.55;
    if (k == 1) { vec3 v = noise(qq); m = v.x * 0.72 + noise(qq * 2.3 + w * sw * 0.5).y * 0.28; }                                                  // swirl
    else if (k == 2) { vec3 v = noise(qq); m = 1.0 - abs(v.x * 2.0 - 1.0) * 9.0; m = max(m, 0.75 - abs(noise(qq * 1.5 + v * 0.12).y * 2.0 - 1.0) * 14.0); }    // veins
    else if (k == 3) m = 0.5 + (q.y * 0.8 + q.x * 0.35) * 0.55 + w.x * sw * 0.7;                                                                   // fade
    else if (k == 4) m = 0.5 + 0.5 * sin((q.y + q.x * 0.3 + w.y * sw * 1.1) * f * 3.2);                                                             // layers
    else if (k == 5) { vec3 v = noise(qq * 0.8); m = v.x * 0.55 + noise(qq * 1.9 + v * 0.1).y * 0.3 + noise(qq * 4.1).z * 0.15; m = m * 1.25 - 0.17; }  // smoke
    else if (k == 6) { m = noise(q * f * 0.75 + w * sw * 0.1).x * 1.35 - 0.3; }                                                                      // speckle
    else if (k == 8) m = 0.5 + 6.0 * circuit(boxUv(q) * f * 1.6);                                                                     // circuit board
    else if (k == 9) m = 0.5 + 0.5 * sin(length(p / R + w * sw * 0.3) * f * 9.0) - 0.25;                                                             // rings around the middle
    else if (k == 10) { vec2 u = boxUv(q) * f * 1.5, s = vec2(1.0, 1.7320508), a = mod(u, s) - s * 0.5, b = mod(u - s * 0.5, s) - s * 0.5, h = abs(dot(a, a) < dot(b, b) ? a : b); m = 0.5 + 9.0 * (max(dot(h, s * 0.5), h.x) - 0.45); }   // honeycomb
    else if (k == 11) { vec2 u = boxUv(q) * f * vec2(2.4, 1.1); float row = floor(u.x), hh = hash3(ivec3(int(row), 5, 9), 3u).x; float v = u.y * (0.7 + hh) + hh * 17.0; vec3 h = hash3(ivec3(int(row), int(floor(v)), 2), 7u); m = 0.5 + 6.0 * min(0.3 - abs(fract(u.x) - 0.5), (0.18 + 0.3 * h.y - abs(fract(v) - 0.5))) * (h.x > 0.42 ? 1.0 : -1.0); if (h.x <= 0.42) m = 0.0; }   // rows of dashes
    else { float a = atan(q.z, q.x) + q.y * sw * 5.0 + w.x * sw * 3.0; m = 0.5 + 0.5 * sin(a * floor(1.0 + f)); }                                   // ribbons
    float e = mix(0.42, 0.02, c); return smoothstep(0.5 - e, 0.5 + e, m);
}
#include "stone.glsl"
// the three colors of a die right now: some change with the angle, with time or with the lamps. g_G: what it gives off by itself
vec3 g_A = vec3(0), g_B = vec3(0), g_C = vec3(0), g_G = vec3(0);
vec3 hueTurn(vec3 c, float a) { const vec3 k = vec3(0.57735); float s = sin(a), q = cos(a); return max(c * q + cross(k, c) * s + k * dot(k, c) * (1.0 - q), 0.0); }
float beat(int i) { return tab[3].y * max(1.0, floor(sv(i, S_RATE) * 6.0 + 0.5)) / 6.0; }   // whole turns every six seconds, so that a looping GIF closes
void tones(int i, float c) {   // c: cosine between the eye and the surface
    g_A = dice[i].c[C_A].rgb; g_B = dice[i].c[C_B].rgb; g_C = dice[i].c[C_SHIFT].rgb; g_G = dice[i].c[C_GLOW].rgb * (sv(i, S_GLOW) * 0.9 + sv(i, S_UV) * tab[3].z * 1.6); int k = int(sv(i, S_CHANGE) + 0.5); if (k == 0) return;
    if (k == 3) { float a = fract(beat(i)) * 2.0 * PI; g_A = hueTurn(g_A, a); g_B = hueTurn(g_B, a); g_C = hueTurn(g_C, a); return; }
    g_A = mix(g_A, g_C, k == 1 ? smoothstep(0.08, 0.62, 1.0 - c) * min(1.0, 0.4 + sv(i, S_RATE)) : k == 2 ? 0.5 - 0.5 * cos(2.0 * PI * beat(i)) : tab[3].w);
}
vec3 stained(int i, vec3 p, out float lead) {   // panes between lead lines, on the surface
    vec4 g = grains(p / dice[i].pos.w * sv(i, S_PSCALE) * 0.62 + 0.013 * dice[i].info.w); lead = 1.0 - smoothstep(0.045, 0.065, g.y - g.x); vec3 c = g.z < 0.34 ? g_A : g.z < 0.67 ? g_B : g_C; return mix(c, sqrt(c), 0.55 + 0.35 * g.w) * (0.80 + 0.5 * vnoise(p / dice[i].pos.w * 9.0));
}
// the newer patterns. q: place in the die, R = 1. m: how much of the second cloudiness, e: how much it shines by itself. mt: how metallic
// skin() has the ones that belong to solid stuff. They are looked up once where the ray meets the surface, and that color goes all the way through
float g_mt = 0.0, g_skinM = 0.5; vec3 g_skin = vec3(0.5);
bool skinned(int k) { return (k >= 12 && k <= 17) || k == 19 || k == 26; }
#ifndef LITE
vec3 skin(int i, int k, vec3 p, vec3 d, out float m) {
    vec3 q = p / dice[i].pos.w; float f = sv(i, S_PSCALE), sw = sv(i, S_SWIRL), ct = sv(i, S_CONTRAST); vec3 s = q + 0.013 * dice[i].info.w, w = noise(s * 0.24 + 0.21) - 0.5; m = 1.0;
    if (k == 12) {   // wood: year rings around a heart outside the die, pores along the grain
        vec2 r = s.xz + vec2(1.15, 0.45) + w.xy * sw * 0.45; float a = length(r) * f * 1.9 + w.z * 1.1 + (noise(vec3(s.x * 0.5, s.y * 0.05, s.z * 0.5)).x - 0.5) * 0.5, g = fract(a), band = smoothstep(0.0, 0.72, g) * (1.0 - smoothstep(0.86, 1.0, g)); float fine = noise(vec3(s.x * 2.3, s.y * 0.09, s.z * 2.3)).x, pore = smoothstep(0.62, 0.78, noise(vec3(s.x * 4.1, s.y * 0.19, s.z * 4.1)).y); m = clamp(band * 0.75 + (fine - 0.4) * 0.8, 0.0, 1.0) * (0.55 + 0.45 * ct); return mix(g_A, g_B, m) * (0.82 + 0.36 * noise(s * 0.09).z) * (1.0 - 0.5 * pore); }
    if (k == 13) { float v = s.y * f * 1.7 + w.x * sw * 7.0 + (noise(s * 0.85).y - 0.5) * 1.3 + s.x * 0.8, z = mix(0.42, 0.10, ct); m = smoothstep(0.5 - z, 0.5 + z, 0.5 + 0.5 * sin(v * 6.2832)); return mix(g_A, g_B, m) * (0.9 + 0.2 * noise(vec3(s.x * 2.0, s.y * 2.0, s.z * 2.0)).z); }   // folded steel
    if (k == 14) { vec3 v = noise(s * f * 0.075 + w * sw * 0.45); float h = (v.x + 0.35 * v.y + s.y * 0.22) * f * 2.2, g = fract(h), z = mix(0.18, 0.03, ct); m = 1.0; vec3 c = mix(g_A, g_B, smoothstep(0.34 - z, 0.34 + z, g)); c = mix(c, g_C, smoothstep(0.66 - z, 0.66 + z, g)); return mix(c, g_A, smoothstep(1.0 - 2.0 * z, 1.0, g)); }   // three metals rolled and carved
    if (k == 15) {   // iron from a meteorite: plates crossing in four directions
        const vec3 N[4] = vec3[4](vec3(0.577, 0.577, 0.577), vec3(0.577, -0.577, -0.577), vec3(-0.577, 0.577, -0.577), vec3(-0.577, -0.577, 0.577)); float v = 0.45, ed = 0.0; for (int j = 0; j < 4; j++) { float u = dot(s, N[j]) * f * 2.9 + (noise(s * 0.13).x - 0.5) * 0.5 + float(j) * 0.37, c = floor(u), z = fract(u); vec3 h = hash3(ivec3(int(c), j, 3), 41u); float on = smoothstep(0.50, 0.53, noise(s * 0.22 + h * 3.0).x), wd = 0.30 + 0.62 * h.x, in_ = step(z, wd) * on; v = mix(v, 0.15 + 0.85 * h.y, in_); ed = max(ed * (1.0 - in_ * 0.7), on * (smoothstep(0.05, 0.0, abs(z - wd)) + smoothstep(0.05, 0.0, z)) ); } m = mix(0.5, v, 0.35 + 0.65 * ct); return mix(g_B, g_A, m) * (0.92 + 0.16 * noise(s * 2.5).y) + g_A * min(ed, 1.0) * 0.22; }
    if (k == 16) {   // abalone: layers of color, dark lines where it grew
        vec3 v = noise(s * f * 0.07 + w * sw * 0.5); float t = v.x * 2.6 + v.y * 0.9, l = pow(abs(sin(t * 9.0 + w.z * 5.0)), 0.35), a = abs(dot(d, normalize(vec3(0.3, 0.8, 0.5) + w))); vec3 b = mix(g_A, g_B, 0.5 + 0.5 * sin(t * 7.0 + a * 3.0)), r = rainbow(t * 0.9 + a * 0.8 + v.z * 0.5); float lum = dot(b, vec3(0.3, 0.5, 0.2)); return mix(b, b * 0.55 + r * r * (lum + 0.12) * 1.3, 0.35 + 0.4 * ct) * mix(1.0, l * 1.15 + 0.05, ct) * (0.85 + 0.4 * noise(s * 1.3).x); }
    if (k == 17) {   // geode: grey crust, bands, and crystals growing into the hollow
        float r = length(q - vec3(0.42, 0.30, 0.34)) + (noise(s * 0.33).x - 0.5) * 0.30 + (noise(s * 1.1).y - 0.5) * 0.07; if (r > 1.08) return g_C * (0.6 + 0.8 * noise(s * 1.6).z);
        if (r > 0.72) { float g = (r - 0.72) / 0.36, h = noise(vec3(g * 0.9, 0.3, 0.7)).x; return mix(mix(g_A, g_B, smoothstep(0.35, 0.65, h)), g_A * 0.45, smoothstep(0.55, 0.9, 0.5 + 0.5 * sin(g * 55.0))) ; }
        vec4 g = grains(s * f * 1.55); float fl = pow(fract(g.w * 5.0 + abs(dot(d, normalize(vec3(g.z, g.w, 0.4) - 0.5))) * 1.5), 4.0), dp = smoothstep(0.15, 0.72, r); vec3 c = mix(g_A * 0.35, mix(g_A, g_B, 0.55 * g.z), 0.25 + 0.75 * dp * g.w); return c * (0.35 + 0.75 * smoothstep(0.0, 0.10, g.y - g.x)) + g_B * fl * 0.8; }
    if (k == 19) {   // painted flowers, leaves and curls
        vec3 z = normalize(q), X = normalize(cross(z, vec3(0.31, 0.92, 0.24))), Y = cross(z, X), u = s * f * 0.95; float ink = 0.0; for (int l = 0; l < 2; l++) { vec3 c = floor(u); for (int j = 0; j < 27; j++) { vec3 o = c + vec3(j % 3 - 1, j / 3 % 3 - 1, j / 9 - 1), h = hash3(ivec3(o), 61u + uint(l)), v = u - (o + 0.2 + 0.6 * h); vec3 h2 = hash3(ivec3(o), 67u + uint(l)); vec2 t = vec2(dot(v, X), dot(v, Y)); float dz = abs(dot(v, z)); if (dz > 0.42) continue; float r = length(t), a = atan(t.y, t.x) + h2.x * 6.28;
                if (l == 0) { if (h2.y > 0.62) continue; float n = h2.z > 0.5 ? 2.5 : 3.0, R = (0.30 + 0.14 * h2.z), pe = R * (0.50 + 0.5 * sqrt(abs(cos(a * n)))); if (r < pe) { float line = smoothstep(0.86, 0.97, r / pe), vein_ = smoothstep(0.5, 1.0, abs(sin(a * n * 7.0))) * 0.25; ink = max(ink, max(line, mix(0.85, 0.22, smoothstep(0.15, 0.95, r / pe)) + vein_ * (1.0 - r / pe))); if (r < R * 0.20) ink = r < R * 0.13 ? 0.15 : 1.0; } }
                else { if (h2.y > 0.75) continue; float ca = cos(h2.x * 6.28), sa = sin(h2.x * 6.28); vec2 y = vec2(t.x * ca + t.y * sa, t.y * ca - t.x * sa); float L = 0.34, W = 0.13 * (1.0 - y.x * y.x / (L * L)); if (abs(y.x) < L && abs(y.y) < W) ink = max(ink, y.y > 0.0 ? 0.75 : 0.42); if (abs(y.y) < 0.012 && abs(y.x) < L * 1.35) ink = max(ink, 0.9); } } u = u * 1.35 + 7.3; }
        m = clamp(ink, 0.0, 1.0) * (0.35 + 0.65 * ct); return mix(g_A, g_B, m * (0.85 + 0.15 * noise(s * 1.5).x)); }
    return min(rock(int(sv(i, S_STONE) + 0.5), s * (0.55 + 0.17 * f), g_B, abs(dot(d, normalize(q)))) * 1.35, vec3(0.95));
}
#endif
vec3 special(int i, int k, vec3 p, vec3 d, out float m, out float e) {   // the ones that hang in clear resin
    vec3 q = p / dice[i].pos.w; float f = sv(i, S_PSCALE), sw = sv(i, S_SWIRL), ct = sv(i, S_CONTRAST); vec3 s = q + 0.013 * dice[i].info.w, w = noise(s * 0.24 + 0.21) - 0.5; m = 1.0; e = 0.0; g_mt = 0.0;
    if (k == 18) {   // the sea running up a beach
        float b = q.y * 0.75 + q.x * 0.45 + (noise(s * f * 0.045).x - 0.5) * 0.75 + (noise(s * f * 0.17).y - 0.5) * 0.12, lace = 1.0 - abs(noise(s * f * 0.42 + w * 0.3).x * 2.0 - 1.0), bub = smoothstep(0.55, 0.95, lace); float foam = 0.0; for (int j = 0; j < 3; j++) { float z = b - (float(j) * 0.36 - 0.36); foam = max(foam, z > 0.0 ? smoothstep(0.24, 0.0, z) * bub : smoothstep(-0.035, 0.0, z)); }
        if (b < -0.36 - 0.01) { m = max(foam, 0.95); return mix(g_C * (0.75 + 0.4 * noise(s * 3.0).x), g_B, foam); } m = foam; return mix(mix(mix(g_A, vec3(0.35, 0.9, 0.8), 0.45), g_A * 0.45, smoothstep(-0.3, 0.7, b)), g_B, foam); }
    if (k == 20) { vec3 v = noise(s * f * 0.085 + w * sw * 0.7), v2 = noise(s * f * 0.21 + v * 0.35); float a = smoothstep(0.45, 0.85, v.x * 0.65 + v2.x * 0.35), b = smoothstep(0.48, 0.88, v.y * 0.65 + v2.y * 0.35), dk = smoothstep(0.55, 0.8, v2.z); m = clamp(max(a, b), 0.0, 1.0) * (1.0 - 0.6 * dk); e = m * sv(i, S_PGLOW) * 0.8; return mix(mix(g_A, g_C, b), g_B, a) * (1.0 - 0.5 * dk) + vec3(1.0, 0.85, 0.8) * a * b * 0.5; }   // glowing gas
    if (k == 21) { float b = dot(q, vec3(0.31, 0.93, 0.19)) + (noise(s * f * 0.06).x - 0.5) * sw * 1.5; m = smoothstep(-0.006, 0.006, b); if (ct > 0.8 && abs(b) < 0.020) { g_mt = 1.0; return dice[i].c[C_FOIL].rgb; } if (ct <= 0.8) m = smoothstep(-0.25, 0.25, b); return mix(g_A, g_B, m); }   // two pours, a seam of leaf between them
    if (k == 23) { vec4 g = grains(s * f * 0.85 + w * 0.6); vec3 h = normalize(hash3(ivec3(int(g.z * 4096.0), int(g.w * 4096.0), 1), 71u) - 0.5); float a = abs(dot(h, d)), fl = smoothstep(0.35, 0.95, a) * smoothstep(0.0, 0.07, g.y - g.x); vec3 r = rainbow(g.z * 0.9 + a * 0.9); m = 0.3 + 0.7 * fl; e = fl * 0.10; return mix(g_A, r * r * 1.25, fl * 0.9); }   // play of color
    if (k == 24) { float a = abs(dot(d, normalize(vec3(0.35, 0.85, 0.40) + w * 0.9))), pt = ct > 0.6 ? smoothstep(0.42, 0.62, noise(s * 0.16 + 0.4).x) : 1.0, fl = smoothstep(0.35, 0.95, a) * pt; vec3 r = ct > 0.6 ? mix(g_B, rainbow(noise(s * 0.10).y * 0.7 + 0.45 + a * 0.35), 0.55) : g_B; m = fl; e = fl * 0.12; float cr = smoothstep(0.75, 0.9, noise(vec3(s.x * 1.8, s.y * 0.3, s.z * 1.2)).x) * step(0.6, ct); return mix(g_A * (1.0 - 0.6 * cr), r, fl * 0.85); }   // a sheen that glides along under the surface
    if (k == 25) { m = smoothstep(0.50, 0.62 + 0.2 * (1.0 - ct), length(q) + (noise(s * 0.3).x - 0.5) * 0.10); return mix(g_A, g_B, m); }   // rind
    return g_A;
}
void tone(int i, vec3 p, vec3 d, out vec3 c, out float m, out float e) { int k = int(sv(i, S_PATTERN) + 0.5); g_mt = 0.0; if (skinned(k)) { c = g_skin; m = g_skinM; e = 0.0; } else if (k < 12) { m = pattern(i, p); c = mix(g_A, g_B, m); e = m * sv(i, S_PGLOW); } else if (FULL) c = special(i, k, p, d, m, e); else { c = mix(g_A, g_B, 0.4); m = 0.4; e = 0.0; } }
bool solidLook(int i) { float a = sv(i, S_OPA_A); int k = int(sv(i, S_PATTERN) + 0.5); if (k > 0) a = min(a, sv(i, S_OPA_B)); return caged(i) || (a > 0.97 && (k >= 12 || sv(i, S_SOFT) + sv(i, S_CRACK) + sv(i, S_GRATE) + sv(i, S_CHANGE) > 0.0)); }   // nothing to see inside: only the surface counts
void medium(int i, vec3 p, vec3 d, float len, int steps, inout vec3 thr, inout vec3 col) {
    if (len <= 0.0) return; float N = float(steps), j = rnd(), R = dice[i].pos.w; vec3 A = g_A, B = g_B; int kind = int(sv(i, S_PATTERN) + 0.5); float oa = sv(i, S_OPA_A), ob = sv(i, S_OPA_B), tint = sv(i, S_TINT) * 2.6 / R;
    bool flat_ = kind == 0 || kind == 22, em = g_G.r + g_G.g + g_G.b > 1e-4; if (kind == 22) A = vec3(0.98); vec3 amb = irr(vec3(0, 1, 0)) * 0.35;
    for (int k = 0; k < steps; k++) {
        float u = (float(k) + j) / N, dt = len * (2.0 * float(k) + 1.0) / (N * N); vec3 q = p + d * (len * u * u); float m = 0.0, e = 0.0; vec3 c = A; if (!flat_) tone(i, q, d, c, m, e); float o = mix(oa, ob, m), sig = (o * o * 9.0 + o * o * o * o * o * 40.0) / R;
        if (e > 0.0) col += thr * (kind < 12 ? B : c) * e * 4.0 * (1.0 - exp(-(sig + 0.8 / R) * dt));   // the second color shines by itself
        if (em) col += thr * g_G * (1.0 - exp(-(sig + 1.4 / R) * dt));
        vec3 ab = -log(clamp(c, 0.004, 0.996)) * tint * (1.0 - 0.7 * o);
        if (sig > 0.002) { float a = 1.0 - exp(-sig * dt); float l = length(q); vec3 L = irr(toW(i, q / max(l, 1e-4))) * mix(0.45, 1.0, smoothstep(0.1, 0.85, l / R)) + amb; col += thr * a * c * L; thr *= 1.0 - a; }
        thr *= exp(-ab * dt); if (max(thr.r, max(thr.g, thr.b)) < 0.004) { thr = vec3(0); return; }
    }
}
// one flake at most in every little cell; the ray walks the cells it passes
bool flakes(vec3 o, vec3 d, float tmax, float cs, float dens, int kind, uint key, out float t, out vec3 n, out float h) {   // kind: 0 glitter, 1 metal leaf, 2 bubbles, 3 petals
    bool leaf = kind == 1;
    vec3 p = o / cs, inv = 1.0 / (abs(d) + 1e-6); ivec3 c = ivec3(floor(p)), st = ivec3(sign(d)); vec3 side = (mix(1.0 - fract(p), fract(p), lessThan(d, vec3(0)))) * inv; float tm = tmax / cs; t = 0.0; n = vec3(0, 1, 0); h = 0.0;
    float at = 0.0;
    for (int k = 0; k < 52 && at < tm; k++) {
        vec3 r = hash3(c, key);
        if (r.x < dens) {
            vec3 r2 = hash3(c, key + 7u); vec3 nn = normalize(r2 * 2.0 - 1.0 + 1e-3); float rad = kind == 2 ? 0.07 + 0.30 * r.y * r.y : kind == 3 ? 0.40 + 0.09 * r.y : leaf ? 0.32 + 0.18 * r.y : 0.16 + 0.2 * r.y * r.y; vec3 cc = vec3(c) + 0.5 + (hash3(c, key + 13u) - 0.5) * (1.0 - 2.0 * rad); float v = dot(nn, d);
            if (kind == 2) { vec3 q = p - cc; float b = dot(q, d), D = b * b - dot(q, q) + rad * rad; if (D > 0.0) { float tt = -b - sqrt(D); if (tt > 0.0 && tt < tm) { t = tt * cs; n = (q + d * tt) / rad; h = rad * cs; return true; } } }
            else if (abs(v) > 0.02) { float tt = dot(cc - p, nn) / v; vec3 q = p + d * tt - cc; vec3 X = normalize(cross(nn, vec3(0.31, 0.77, 0.55))), Y = cross(nn, X); vec2 e = vec2(dot(q, X), dot(q, Y)); float a = atan(e.y, e.x), R;
                if (leaf) R = rad * (0.62 + 0.2 * sin(a * 3.0 + r2.x * 9.0) + 0.14 * sin(a * 7.0 + r2.y * 20.0) + 0.08 * sin(a * 13.0 + r2.z * 30.0)); else if (kind == 3) { e.y *= 1.6 + 0.5 * e.x / rad; R = rad * (1.0 - 0.12 * smoothstep(0.35, 0.0, abs(a))); } else R = rad * 0.866 / cos(mod(a, PI / 3.0) - PI / 6.0);
                if (tt > 0.0 && tt < tm && dot(e, e) < R * R) { t = tt * cs; n = leaf ? normalize(nn + (noise(q * 0.7 + r2) - 0.5) * 0.9) : kind == 3 ? normalize(nn + (X * e.x + Y * e.y) * 1.4 + (noise(q * 0.5 + r2) - 0.5) * 0.4) : nn; if (dot(n, d) > 0.0) n = -n; h = kind == 3 ? clamp(0.5 + e.x / rad * 0.5, 0.0, 1.0) : r2.z; return true; } }
        }
        if (side.x < side.y && side.x < side.z) { at = side.x; side.x += inv.x; c.x += st.x; } else if (side.y < side.z) { at = side.y; side.y += inv.y; c.y += st.y; } else { at = side.z; side.z += inv.z; c.z += st.z; }
    }
    return false;
}
vec3 coreCol(int i, vec3 n, vec3 d) {   // n: unit point on the ball, local
    int k = int(sv(i, S_CORE) + 0.5); vec3 c = dice[i].c[C_CORE].rgb, wn = toW(i, n), wd = toW(i, d); vec3 spec = env(reflect(wd, wn)) * schlick(-dot(wn, wd), 0.05); vec3 L = irr(wn);
    if (k == 1) return c * L * mix(vec3(1), rainbow(dot(wn, wd) * 0.9 + 0.2), 0.35) + spec * 1.4;                                                   // pearl
    if (k == 2) { vec3 f = toL(i, normalize(cam[0].xyz - dice[i].pos.xyz)); float a = acos(clamp(dot(n, f), -1.0, 1.0)); vec3 w = noise(n * 0.9 + 0.3), white = mix(vec3(0.93, 0.9, 0.84), vec3(0.75, 0.12, 0.08), smoothstep(0.62, 0.75, 1.0 - abs(w.x * 2.0 - 1.0)) * smoothstep(0.6, 1.8, a) * 0.8);
        vec3 X = normalize(cross(f, vec3(0.2, 0.9, 0.3))); float th = atan(dot(n, cross(f, X)), dot(n, X)), fib = noise(vec3(cos(th), sin(th), a * 0.4) * 1.7).y; vec3 iris = mix(c * 0.35, c * 1.5, fib) * mix(1.0, 0.25, smoothstep(0.42, 0.56, a)); vec3 e = mix(iris, white, smoothstep(0.55, 0.59, a)); return mix(vec3(0.005), e, smoothstep(0.2, 0.24, a)) * L + spec * 2.0; }   // an eye that follows you
    if (k == 3) { vec3 w = noise(n * 0.35) - 0.5; float b = noise(vec3(w.x * 0.25, n.y * 0.9 + w.y * 0.35, 0.3)).x; return mix(c * 0.45, mix(c, vec3(1), 0.55), smoothstep(0.3, 0.7, b)) * L * 1.1 + spec * 0.5; }   // planet
    if (k == 4) { float v = noise(n * 0.55 + noise(n * 0.3) * 0.3).x; float r = pow(1.0 - abs(v * 2.0 - 1.0), 3.0); return c * (0.12 + r * 7.0) + spec * 0.6; }                                         // ember
    if (k == 6) { float lat = abs(fract(n.y * 3.5) - 0.5), lon = abs(fract(atan(n.z, n.x) / PI * 4.0 + floor(n.y * 3.5) * 0.37) - 0.5), pole = smoothstep(0.80, 0.84, abs(n.y)); float g = max(smoothstep(0.42, 0.47, lat), smoothstep(0.445, 0.48, lon) * step(0.3, fract(n.y * 1.75 + 0.2))); return mix(c, vec3(1), 0.3) * max(g * (1.0 - pole), smoothstep(0.93, 0.95, abs(n.y))) * 5.0 + c * 0.10 + spec * 1.2; }   // reactor: a dark ball, its seams alight
    float s = noise(n * 0.5 + noise(n * 0.4 + 0.3) * 0.5).x; return mix(c * 0.2, c, smoothstep(0.3, 0.7, s)) * 0.3 + env(reflect(wd, normalize(wn + (noise(n * 0.8) - 0.5) * 0.35))) * mix(c, vec3(1), 0.2) * 0.85;   // liquid metal
}
bool needles(vec3 p, vec3 d, float tmax, float R, float dens, out float t, out vec3 n) {   // thin rods lying across each other
    t = tmax; n = vec3(0, 1, 0); bool hit = false; for (int k = 0; k < 28; k++) { vec3 h = hash3(ivec3(k, 3, 1), 81u); if (h.x > 0.25 + dens * 0.75) continue; vec3 c = (hash3(ivec3(k, 5, 2), 83u) - 0.5) * 1.1 * R, a = normalize(hash3(ivec3(k, 7, 4), 87u) - 0.5 + 1e-3), w = p - c; float b = dot(d, a), D = 1.0 - b * b; if (D < 1e-3) continue; float d0 = dot(d, w), e0 = dot(a, w), s = (b * e0 - d0) / D, z = (e0 - b * d0) / D, r = (0.004 + 0.009 * h.y * h.y) * R; vec3 q = w + d * s - a * z; float l = dot(q, q); if (l > r * r || abs(z) > (0.25 + 0.6 * h.z) * R) continue; s -= sqrt((r * r - l) / D); if (s > 0.0 && s < t) { t = s; hit = true; n = normalize(w + d * s - a * (z)); } }
    return hit;
}
#ifndef LITE
// ---- what can sit in the middle of a die. Everything is measured in a ball of radius 1 ----
float cap(vec3 p, vec3 a, vec3 b, float r0, float r1) { vec3 e = b - a; float t = clamp(dot(p - a, e) / dot(e, e), 0.0, 1.0); return length(p - a - e * t) - mix(r0, r1, t); }
float ell(vec3 p, vec3 r) { float k = length(p / r); return k * (k - 1.0) / max(length(p / (r * r)), 1e-4); }
float smin(float a, float b, float k) { float h = max(k - abs(a - b), 0.0) / k; return min(a, b) - h * h * k * 0.25; }
vec2 near2(vec2 a, vec2 b) { return a.x < b.x ? a : b; }
// y is up, z points at the viewer. Returns the distance and the stuff: 1 the chosen color, 2 dark, 3 pale, 4 eye, 5 leaf green, 6 pollen, 7 metal
vec2 creature(int k, vec3 p) {
    vec3 a = vec3(abs(p.x), p.yz);
    if (k == 14) {   // beetle: six legs
        float shell = ell(p - vec3(0, 0.02, -0.17), vec3(0.37, 0.25, 0.50)); shell += 0.018 * smoothstep(0.02, 0.0, a.x) * step(0.0, p.y) + 0.004 * sin(a.x * 70.0); shell = max(shell, -p.y - 0.10); float th = ell(p - vec3(0, 0.0, 0.36), vec3(0.27, 0.17, 0.20)); vec2 r = vec2(min(shell, th), 1.0);
        float dk = min(ell(p - vec3(0, -0.02, 0.56), vec3(0.15, 0.10, 0.13)), ell(p - vec3(0, -0.10, -0.05), vec3(0.30, 0.10, 0.50)));
        for (int j = 0; j < 3; j++) { float z = float(1 - j); vec3 h = vec3(0.20, -0.10, 0.10 + z * 0.24), kn = vec3(0.50, 0.04, 0.05 + z * 0.42), ft = vec3(0.66, -0.26, 0.05 + z * 0.56); dk = min(dk, min(cap(a, h, kn, 0.042, 0.032), min(cap(a, kn, ft, 0.028, 0.014), cap(a, ft, ft + vec3(0.09, -0.03, z * 0.07), 0.013, 0.008)))); }
        dk = min(dk, min(cap(a, vec3(0.06, 0.0, 0.64), vec3(0.20, 0.10, 0.80), 0.014, 0.012), cap(a, vec3(0.20, 0.10, 0.80), vec3(0.32, 0.08, 0.82), 0.016, 0.026))); dk = min(dk, cap(a, vec3(0.05, -0.05, 0.65), vec3(0.03, -0.06, 0.76), 0.030, 0.008)); return near2(r, vec2(dk, 2.0)); }
    if (k == 15) {   // spider: eight legs
        float b = smin(ell(p - vec3(0, 0.08, -0.36), vec3(0.28, 0.26, 0.34)), ell(p - vec3(0, -0.02, 0.10), vec3(0.19, 0.13, 0.23)), 0.05); vec2 r = vec2(b, 1.0); float lg = 1e9; for (int j = 0; j < 4; j++) { float g = 0.45 + float(j) * 0.72; vec3 e = vec3(sin(g), 0, cos(g)), h = vec3(0.13, -0.03, 0.10 + 0.13 * cos(g)), kn = h + e * 0.34 + vec3(0, 0.30, 0), an = h + e * 0.62 + vec3(0, 0.02, 0), ft = h + e * 0.74 + vec3(0, -0.28, 0); lg = min(lg, min(cap(a, h, kn, 0.034, 0.026), min(cap(a, kn, an, 0.024, 0.017), cap(a, an, ft, 0.016, 0.007)))); }
        lg = min(lg, min(cap(a, vec3(0.07, -0.05, 0.28), vec3(0.11, 0.02, 0.42), 0.022, 0.018), cap(a, vec3(0.05, -0.05, 0.28), vec3(0.03, -0.14, 0.34), 0.03, 0.010))); r = near2(r, vec2(lg, 1.0)); float ey = min(length(a - vec3(0.045, 0.055, 0.29)) - 0.026, length(a - vec3(0.10, 0.06, 0.25)) - 0.018); return near2(r, vec2(ey, 4.0)); }
    if (k == 16) {   // octopus: eight arms
        float hd = ell(p - vec3(0, 0.40, -0.10), vec3(0.27, 0.36, 0.29)), g = atan(p.x, p.z) + 0.3927, c = 0.7854, id = floor(g / c); g = mod(g, c) - c * 0.5; float r = length(p.xz), l = r * sin(g), x = r * cos(g), u = clamp(x, 0.0, 0.84), z = u / 0.84, yc = -0.02 - 0.42 * sin(z * 2.2) + 0.34 * z * z * z, lat = sin(z * 5.0 + id * 2.3) * 0.13 * z, rad = mix(0.125, 0.022, sqrt(z)); vec3 q = vec3(x - u, p.y - yc, l - lat); float arm = length(q) - rad; float d = smin(hd, arm * 0.8, 0.14); vec2 o = vec2(d, 1.0); float su = length(vec3(mod(x, 0.075) - 0.0375, p.y - yc + rad * 0.95, l - lat)) - rad * 0.38; if (x < 0.8) o = near2(o, vec2(su, 3.0)); vec3 e = a - vec3(0.17, 0.20, 0.17); return near2(near2(o, vec2(length(e) - 0.075, 3.0)), vec2(ell(e - vec3(0.022, 0.0, 0.048), vec3(0.045, 0.020, 0.036)), 4.0)); }
    if (k == 17) {   // ammonite: one tube wound up in a plane, ribbed
        float g = atan(p.z, p.x), r = length(p.xz), d = 1e9, m = 1.0; for (int j = 0; j < 5; j++) { float t = g - 6.2832 * float(j), c = 0.50 * exp(0.110 * t), w = c * 0.33, rb = 0.5 + 0.5 * sin(t * 17.0); float e = length(vec2(r - c, p.y)) - w * (0.93 + 0.09 * rb); if (e < d) { d = e; m = rb > 0.42 ? 3.0 : 1.0; } } return vec2(d * 0.8, m); }
    if (k == 18) {   // trilobite
        float seg = 0.5 + 0.5 * sin(p.z * 62.0), body = ell(p - vec3(0, -0.02, -0.22), vec3(0.46 - 0.10 * smoothstep(0.0, -0.8, p.z), 0.15, 0.62)), ax = ell(p - vec3(0, 0.03, -0.16), vec3(0.145, 0.19, 0.66)), pl = ell(a - vec3(0.27, 0.02, -0.16), vec3(0.15, 0.13, 0.56)); float d = smin(body, min(ax, pl), 0.03) + (p.z < 0.24 ? 0.014 * seg * step(-0.62, p.z) : 0.0); float hd = max(ell(p - vec3(0, 0.0, 0.34), vec3(0.54, 0.19, 0.42)), 0.22 - p.z - a.x * 0.25); hd = smin(hd, ell(p - vec3(0, 0.08, 0.44), vec3(0.17, 0.18, 0.24)), 0.04); d = min(d, hd); d = min(d, cap(a, vec3(0.47, -0.03, 0.22), vec3(0.50, -0.05, -0.36), 0.05, 0.010)); d = max(d, -p.y - 0.11); return near2(vec2(d, 1.0), vec2(ell(a - vec3(0.27, 0.13, 0.42), vec3(0.055, 0.075, 0.10)), 2.0)); }
    if (k == 19) {   // skull
        p.y -= 0.04; a.y -= 0.04; float d = smin(ell(p - vec3(0, 0.20, -0.14), vec3(0.47, 0.46, 0.58)), ell(p - vec3(0, -0.16, 0.20), vec3(0.32, 0.34, 0.27)), 0.16); d = smin(d, cap(a, vec3(0.32, -0.08, 0.27), vec3(0.42, -0.02, -0.02), 0.075, 0.04), 0.06); float jaw = max(ell(p - vec3(0, -0.46, 0.16), vec3(0.27, 0.20, 0.28)), p.y + 0.415); jaw = min(jaw, cap(a, vec3(0.24, -0.46, 0.12), vec3(0.33, -0.18, -0.08), 0.055, 0.045)); d = max(d, -p.y - 0.385);
        d = max(d, -ell(a - vec3(0.165, 0.02, 0.44), vec3(0.125, 0.115, 0.20))); d = max(d, -cap(a, vec3(0.018, -0.10, 0.50), vec3(0.045, -0.20, 0.48), 0.030, 0.045)); d = max(d, -ell(a - vec3(0.50, 0.03, 0.12), vec3(0.10, 0.12, 0.14))); d = min(d, jaw); if (p.y < -0.27 && p.y > -0.53 && p.z > 0.20) d += 0.016 * smoothstep(0.35, 0.0, abs(fract(a.x * 11.0) - 0.5)); return vec2(d * 0.85, 1.0); }
    if (k == 20) {   // a flower with a stem and two leaves
        float d = 1e9; for (int j = 0; j < 3; j++) { float n = j == 0 ? 8.0 : j == 1 ? 7.0 : 5.0, L = j == 0 ? 0.40 : j == 1 ? 0.29 : 0.19, c = 6.2832 / n, g = atan(p.x, p.z) + float(j) * 0.4, r = length(p.xz); g = mod(g, c) - c * 0.5; vec3 q = vec3(r * sin(g), p.y - 0.10 - float(j) * 0.055 - r * r * (0.30 + 0.35 * float(j)), r * cos(g) - L - 0.03); q.y -= q.x * q.x * 1.6; d = min(d, ell(q, vec3(L * 0.40, 0.022, L)) * 0.7); } vec2 o = vec2(d, 1.0); o = near2(o, vec2(ell(p - vec3(0, 0.20, 0), vec3(0.12, 0.08, 0.12)) + 0.010 * sin(p.x * 90.0) * sin(p.z * 90.0), 6.0));
        float st = cap(p, vec3(0, 0.12, 0), vec3(0.06, -0.86, -0.04), 0.030, 0.024); vec3 q = a - vec3(0.24, -0.42 , 0.0); q.xy = mat2(0.80, 0.60, -0.60, 0.80) * q.xy; q.y += q.x * q.x * 0.8; st = min(st, ell(q, vec3(0.25, 0.020, 0.105)) * 0.8); return near2(o, vec2(st, 5.0)); }
    p.yz = mat2(0.62, 0.785, -0.785, 0.62) * p.yz; float r = length(p.xz), g = atan(p.x, p.z), h = smoothstep(0.70, 0.73, r) + smoothstep(0.028, 0.018, length(vec2(mod(g, 0.2094) - 0.1047, 1.0) * vec2(r, r - 0.62))) + smoothstep(0.02, -0.02, r - 0.30 - 0.18 * pow(abs(cos(g * 4.0)), 3.0)) - smoothstep(0.02, -0.02, abs(r - 0.17) - 0.025); vec2 e = vec2(r - 0.80 - 0.006 * sin(g * 5.0 + 1.0), abs(p.y) - 0.055 - 0.016 * h); return vec2((min(max(e.x, e.y), 0.0) + length(max(e, 0.0)) - 0.012) * 0.7, 7.0);   // an old coin
}
// ---- what the impossible dice are made of ----
// the Mandelbulb: how far it is at least. trap: how close the point came to the middle on its way, for the color. bulbDE() in app.h is the same
float bulb(vec3 p, int it, out float trap) {
    vec3 z = p; float dr = 1.0, r = 0.0; trap = 1e9; for (int i = 0; i < it; i++) { r = length(z); if (r > 2.0) break; float th = acos(clamp(z.z / max(r, 1e-9), -1.0, 1.0)) * 8.0, ph = atan(z.y, z.x + 1e-12) * 8.0, r7 = r * r * r * r * r * r * r; dr = r7 * 8.0 * dr + 1.0; z = vec3(sin(th) * cos(ph), sin(ph) * sin(th), cos(th)) * (r7 * r) + p; trap = min(trap, length(z)); }
    return 0.5 * log(max(r, 1e-9)) * r / dr;
}
float capHit(vec3 ro, vec3 rd, vec3 pa, vec3 pb, float r) {   // where a ray meets a rod with round ends, -1 if nowhere
    vec3 ba = pb - pa, oa = ro - pa; float baba = dot(ba, ba), bard = dot(ba, rd), baoa = dot(ba, oa), rdoa = dot(rd, oa), oaoa = dot(oa, oa), a = baba - bard * bard, b = baba * rdoa - baoa * bard, c = baba * oaoa - baoa * baoa - r * r * baba, h = b * b - a * c;
    if (h >= 0.0 && a > 1e-9) { float t = (-b - sqrt(h)) / a, y = baoa + t * bard; if (y > 0.0 && y < baba) return t; oa = y <= 0.0 ? oa : ro - pb; b = dot(rd, oa); c = dot(oa, oa) - r * r; h = b * b - c; if (h > 0.0) return -b - sqrt(h); } return -1.0;
}
float segDist(vec3 p, vec3 d, float len, vec3 a, vec3 b) {   // how close the piece of a ray from p comes to the line from a to b
    vec3 e = b - a, w = p - a; float ee = dot(e, e), de = dot(d, e), dw = dot(d, w), ew = dot(e, w), D = ee - de * de, s = D > 1e-7 ? clamp((de * ew - dw * ee) / D, 0.0, len) : 0.0, t = clamp((ew + s * de) / ee, 0.0, 1.0); s = clamp(t * de - dw, 0.0, len); return length(w + d * s - e * t);
}
vec4 g_fx = vec4(0); int g_fxCell = 0;   // for fxField: how far the liquid metal has set, the time, its own number; the picture of the number it sets into
// 24 the fractal, 25 a Moebius band (around y), 26 liquid metal that sets into a number (x right, y up, z toward the eye). In a ball of radius 1
float fxField(int k, vec3 q) {
    if (k == 24) { float tr; return bulb(q * 1.3, 6, tr) / 1.3; }
    if (k == 25) { float th = atan(q.z, q.x); if (th < 0.0) th += 6.2831853; vec2 s = vec2(length(q.xz) - 0.58, q.y); float h = th * 0.5, ch = cos(h), sh = sin(h); vec2 e = abs(vec2(ch * s.x + sh * s.y, ch * s.y - sh * s.x)) - vec2(0.27, 0.028); return length(max(e, 0.0)) + min(max(e.x, e.y), 0.0) - 0.012; }   // the strip turns half around on its way once around
    float b = 1e9, T = g_fx.y; for (int j = 0; j < 5; j++) { float fj = float(j); vec3 c = vec3(0.36 * sin(T * 1.3 + fj * 2.1 + g_fx.z), -0.40 + 0.24 * sin(T * 1.7 + fj * 1.3), 0.36 * cos(T * 1.1 + fj * 2.9 + g_fx.z)); b = smin(b, length(q - c) - 0.27, 0.3); }
    vec2 uv = vec2(q.x, q.y + 0.22) / 0.74; float m = max(abs(uv.x), abs(uv.y)), g = m < 0.97 ? (0.5 - textureLod(atlas, (vec2(g_fxCell & 15, g_fxCell >> 4) + vec2(uv.x, -uv.y) * 0.5 + 0.5) / 16.0, 0.0).r) * 0.162 : 0.05 + (m - 0.97) * 0.74;
    float ball = length(q - vec3(0.0, -0.08, 0.0)) - 0.78;   // at rest: a ball of metal with the number standing out of it, front and back
    return mix(smin(b, ball + 0.25, 0.3), smin(ball, max(g, length(q) - 0.95), 0.03), g_fx.x);
}
// a miniature thunderstorm in a glass cube, along the way of the light from p: clouds under the lid, and lightning from there to the walls it struck
void storm(int i, vec3 p, vec3 d, float len, inout vec3 thr, inout vec3 col) {
    if (len <= 0.0) return; int a = int(dice[i].info.x); float hw = faces[a].n.w, T = tab[3].y, tm = dice[i].c[8].w, seed = dice[i].c[2].w; vec3 U = toL(i, vec3(0, 1, 0)), bc = mix(dice[i].c[C_CORE].rgb, vec3(0.75, 0.85, 1.0), 0.6); int walls = int(dice[i].c[1].w + 0.5), si = int(seed * 16.0);
    float flick = pow(max(0.0, sin(T * 9.0 + seed) * sin(T * 3.7 + seed * 2.0)), 10.0), flash = 0.0; vec3 S = U * 0.42 * hw, glow = vec3(0);
    for (int k = 0; k < 3; k++) {
        int wl = walls >> (3 * k) & 7; if (wl > 5) break; Face F = faces[a + wl]; vec3 h3 = hash3(ivec3(wl, k, si), 7u), E = F.n.xyz * F.n.w * 0.985 + (F.u.xyz * (h3.x - 0.5) + F.v.xyz * (h3.y - 0.5)) * 1.3 * F.n.w; float age = tm - (0.25 + 0.7 * float(k)); if (age < 0.0) break;
        float br = 0.22 + 9.0 * exp(-age * 4.5) + 0.12 * flick, near = 1e9; vec3 A = S; for (int j = 1; j <= 6; j++) { vec3 B = mix(S, E, float(j) / 6.0); if (j < 6) B += (hash3(ivec3(j, k + 7 * wl, si), 9u) - 0.5) * 0.34 * hw; near = min(near, segDist(p, d, len, A, B)); A = B; }
        float w = 0.012 * hw; glow += bc * br * (w * w / (near * near + w * w) * 3.0 + exp(-near / (0.09 * hw)) * 0.5); vec3 q = p - E; float tq = clamp(-dot(q, d), 0.0, len), de = length(q + d * tq), r = 0.07 * hw; glow += bc * br * r * r / (de * de + r * r) * 1.6; flash += exp(-age * 4.5); S = E;   /* the next one starts where this one struck */
    }
    const int N = 10; float j0 = rnd(), dt = len / float(N); for (int s = 0; s < N; s++) {
        vec3 x = p + d * ((float(s) + j0) * dt); float h = dot(x, U) / hw; vec3 nz = noise(x / hw * 0.16 + vec3(T * 0.012, 0.0, seed * 0.1)); float dens = smoothstep(0.15, 0.55, h + (nz.x - 0.5) * 1.1) * (0.4 + 1.6 * nz.y), op = 1.0 - exp(-dens * dt / hw * 2.6);
        vec3 lit = vec3(0.16, 0.18, 0.24) * (irr(vec3(0, 1, 0)) + 0.1) + bc * (flick * 0.9 + flash * 1.5 + 0.05) * nz.y; col += thr * op * lit; thr *= 1.0 - op;
    }
    col += thr * glow;
}
// goes through the middle. True when the light ends there; otherwise p and d are where it comes out
bool coreWalk(int i, int k, float rc, inout vec3 p, inout vec3 d, inout vec3 thr, inout vec3 col) {
    vec3 u = p / rc, c = dice[i].c[C_CORE].rgb, wp = toW(i, u), wd = toW(i, d); float tb = max(0.0, -2.0 * dot(u, d)), T = tab[3].y; vec3 amb = irr(vec3(0, 1, 0)) * 0.3, up = normalize(vec3(dice[i].ax.w, 1.0, dice[i].ay.w));
    bool end = false; vec3 en = vec3(0, 1, 0), eb = vec3(0), es = vec3(0), er = vec3(0, 1, 0);   // what the ray ends on: normal, color, shine, mirrored ray. Lit in one place, at the bottom
    if (k == 7) {   // a glass ball, not quite full
        float h0 = dot(wp, up) - 0.22, hv = dot(wd, up), tc = abs(hv) < 1e-4 ? 1e9 : -h0 / hv, t0 = 0.0, t1 = tb; if (h0 < 0.0) { if (hv > 0.0) t1 = min(tb, tc); } else if (hv < 0.0 && tc < tb) t0 = tc; else t1 = 0.0;
        for (int s = 0; s < 2; s++) { if (s == 1 && !(tc > 0.0 && tc < tb)) break; float F = s == 0 ? schlick(-dot(u, d), 0.05) : schlick(abs(hv), 0.04); col += thr * env(reflect(wd, s == 0 ? wp : hv < 0.0 ? up : -up)) * F; thr *= 1.0 - F; } float len = t1 - t0;
        if (len > 0.0) { const int N = 9; float j = rnd(), dt = len / float(N); for (int s = 0; s < N; s++) { vec3 x = wp + wd * (t0 + (float(s) + j) * dt); float a = up.x * 2.0 + T * 0.3491 * 3.0, q = length(x.xz) * 2.5; a += q; vec3 y = vec3(x.x * cos(a) - x.z * sin(a), x.y, x.x * sin(a) + x.z * cos(a)); float n = pow(noise(y * 0.30 + vec3(dice[i].ax.w, 0.0, dice[i].ay.w) * 0.2).x, 2.5), op = 1.0 - exp(-dt * (0.8 + 5.0 * n)); vec3 L = irr(normalize(x + 1e-3)) * mix(0.5, 1.0, length(x)) + amb; col += thr * op * mix(c, vec3(1), 0.25 * n) * L * 1.15; thr *= (1.0 - op) * exp(log(clamp(c, 0.02, 0.97)) * dt * 1.6); } }
    } else if (k == 8 || k == 9) {   // a flask, or an hourglass: always upright, like a compass in its bowl
        const int N = 52; float j = rnd(), dt = tb / float(N), was = 1.0, run = clamp(dice[i].az.w / 20.0, 0.0, 1.0); for (int s = 0; s < N; s++) {
            vec3 x = wp + wd * ((float(s) + j) * dt); float r = length(x.xz), y = x.y, gl, so; if (k == 8) { gl = smin(length(x - vec3(0, -0.26, 0)) - 0.56, max(r - 0.16, abs(y - 0.42) - 0.32), 0.10); gl = min(gl, max(r - 0.215, abs(y - 0.70) - 0.035)); so = max(r - 0.135, abs(y - 0.80) - 0.13); }
            else { gl = smin(length(x - vec3(0, 0.41, 0)) - 0.36, length(x + vec3(0, 0.41, 0)) - 0.36, 0.13); so = max(r - 0.50, abs(abs(y) - 0.83) - 0.055); float g = mod(atan(x.z, x.x) + 0.5, 2.0944) - 1.0472; so = min(so, max(length(vec2(r * cos(g) - 0.43, r * sin(g))) - 0.038, abs(y) - 0.82)); }
            if (so < 0.0) { vec3 n = abs(y) > (k == 8 ? 0.91 : 0.86) - 1.2 * dt ? vec3(0, sign(y), 0) : normalize(vec3(x.x, 0.02, x.z)); vec3 w = k == 8 ? vec3(0.42, 0.22, 0.10) : vec3(0.60, 0.34, 0.10); eb = w * (0.6 + 0.6 * noise(x * 1.3).x); es = k == 9 ? vec3(0.30, 0.2, 0.08) : vec3(0.02); en = n; er = reflect(wd, n); end = true; break; }
            if (gl < 0.0 != was < 0.0) { vec3 n = normalize(k == 8 ? (y > 0.24 ? vec3(x.x, 0, x.z) : x - vec3(0, -0.26, 0)) : x - vec3(0, 0.41 * sign(y), 0)); float ca = abs(dot(n, wd)), F = schlick(ca, 0.05); col += thr * env(reflect(wd, dot(n, wd) > 0.0 ? -n : n)) * F; thr *= (1.0 - F) * mix(0.62, 1.0, smoothstep(0.0, 0.45, ca)); } was = gl;
            if (gl < -0.035) {
                if (k == 8) { float h = dot(x, up) + 0.14; if (h < 0.0) { float n = noise(x * 0.35 + vec3(0, -T / 6.0, 0)).x, op = 1.0 - exp(-dt * (2.2 + 6.0 * n * n)); col += thr * op * mix(c, vec3(1), smoothstep(0.03, 0.0, -h) * 0.45) * (irr(normalize(x - vec3(0, -0.26, 0) + 1e-3)) * 1.1 + amb); thr *= (1.0 - op) * exp(log(clamp(c, 0.02, 0.97)) * dt * 1.2); } }
                else { bool sand = y > 0.0 ? y < 0.50 * pow(1.0 - run, 0.7) - (run < 0.99 ? 0.16 * smoothstep(0.20, 0.0, r) : 0.0) && run < 0.999 : y < -0.77 + 0.50 * pow(run, 0.6) - r * 0.45 * smoothstep(0.0, 0.1, run); if (run < 0.999 && y < 0.05 && r < 0.022) sand = true; if (sand) { eb = c * (0.75 + 0.5 * hash3(ivec3(floor(x * 70.0)), 91u).x); en = normalize(vec3(x.x, 0.35, x.z)); end = true; break; } }
            }
        }
    } else if (k == 10 || k == 11) {   // the same die once more
        vec3 o = u, e = d; float S = k == 10 ? 0.98 : 0.66, R = dice[i].pos.w; if (k == 11) { vec3 Y = toL(i, vec3(0, 1, 0)); float a = T * 2.0943951, sa = sin(a), ca = cos(a); o = o * ca + cross(Y, o) * sa + Y * dot(Y, o) * (1.0 - ca); e = e * ca + cross(Y, e) * sa + Y * dot(Y, e) * (1.0 - ca); }
        vec4 qi = vec4(dice[i].c[1].w, dice[i].c[2].w, dice[i].c[3].w, dice[i].c[4].w); bool tw = k == 10 && abs(dice[i].c[9].w - 1.0) < 0.5; if (tw) { S = 0.9; o = qr(vec4(-qi.xyz, qi.w), o); e = qr(vec4(-qi.xyz, qi.w), e); }   // shut in, and lying its own way
        int a = int(dice[i].info.x), n = int(dice[i].info.y), b = -1; float tn = -1e9, tf = 1e9; for (int f = 0; f < n; f++) { vec4 q = faces[a + f].n; float h = dot(o, q.xyz) - q.w / R * S, v = dot(e, q.xyz); if (abs(v) < 1e-6) { if (h > 0.0) tf = -1e9; continue; } float t = -h / v; if (v < 0.0) { if (t > tn) { tn = t; b = f; } } else tf = min(tf, t); } bool hit = b >= 0 && tn < tf && tn > 0.0;
        if (k == 11) for (int m = 0; m < 2; m++) { vec3 z = vec3(0, m == 0 ? 0.86 : -0.86, 0), w = wp - z; float bb = dot(w, wd), D = bb * bb - dot(w, w) + 0.0400; if (D <= 0.0) continue; float t = -bb - sqrt(D); if (t > 0.0 && (!hit || t < tn)) { vec3 q = (w + wd * t) / 0.2, mc = m == 0 ? vec3(0.65, 0.03, 0.03) : vec3(0.04, 0.10, 0.55); if (abs(q.y) < 0.18) mc = vec3(0.7); eb = mc; es = vec3(0.12); en = q; er = reflect(wd, q); end = true; break; } }
        if (hit && !end) { Face F = faces[a + b]; vec3 x = o + e * tn, fc = F.c.xyz / R * S; vec2 q = vec2(dot(x - fc, F.u.xyz), -dot(x - fc, F.v.xyz)) / (F.c.w / R * S); float ink = 0.0; if (b < int(dice[i].ext.z) && max(abs(q.x), abs(q.y)) < 0.985) { int cell = int(dice[i].info.w) + b; ink = smoothstep(0.47, 0.53, textureLod(atlas, (vec2(cell & 15, cell >> 4) + q * 0.5 + 0.5) / 16.0, 0.0).r); } vec3 nn = F.n.xyz; if (k == 11) { vec3 Y = toL(i, vec3(0, 1, 0)); float an = -T * 2.0943951, sa = sin(an), ca = cos(an); nn = nn * ca + cross(Y, nn) * sa + Y * dot(Y, nn) * (1.0 - ca); } if (tw) nn = qr(qi, nn); nn = toW(i, nn); float Fr = schlick(-dot(nn, wd), 0.05); eb = mix(c, dice[i].c[C_INK].rgb, ink) * (1.0 - Fr); es = vec3(Fr); en = nn; er = reflect(wd, nn); end = true; }
    } else if (k == 12) {   // six lights on wires around a small battery
        float bb = dot(u, d), D = bb * bb - dot(u, u) + 0.0324, tc = D > 0.0 ? -bb - sqrt(D) : 1e9; vec3 cn = u + d * tc; float d0 = bb, best = tc; vec3 bn = normalize(cn); int what = tc < 1e8 ? 1 : 0;
        for (int j = 0; j < 3; j++) { vec3 e = vec3(j == 0, j == 1, j == 2); float b = dot(d, e), Q = 1.0 - b * b; if (Q < 1e-3) continue; float e0 = dot(e, u), s = (b * e0 - d0) / Q, z = (e0 - b * d0) / Q; vec3 q = u + d * s - e * z; if (dot(q, q) < 0.0003 && abs(z) < 0.70 && s > 0.0 && s < best) { best = s; bn = normalize(q - d * 0.01); what = 2; } }
        for (int j = 0; j < 6; j++) { vec3 e = vec3(j >> 1 == 0, j >> 1 == 1, j >> 1 == 2) * ((j & 1) == 0 ? 0.70 : -0.70), w = u - e; float s = -dot(w, d); if (s < 0.0 || s > best + 0.05) continue; vec3 q = w + d * s; float h = dot(q, q), bl = 0.45 + 0.55 * (0.5 + 0.5 * sin(T * 2.0943951 + float(j) * 1.0472)); col += thr * bl * (mix(c, vec3(1), 0.55) * smoothstep(0.0095, 0.0060, h) * 9.0 + c * (exp(-h * 60.0) * 2.2 + exp(-h * 7.0) * 0.40)); }
        if (what > 0) { en = toW(i, bn); er = reflect(wd, en); eb = what == 1 ? vec3(0.03, 0.03, 0.035) : vec3(0.4, 0.25, 0.1); es = what == 1 ? vec3(0.06) : vec3(0.32, 0.2, 0.08); if (what == 1) col += thr * c * 0.05; end = true; }
    } else if (k == 13) {   // light bends around it, and matter falls in
        vec3 x = wp, v = wd, A = normalize(vec3(0.30, 1.0, 0.22)), X = normalize(cross(A, vec3(0, 0, 1))), Y = cross(A, X), hh = cross(x, v); float h2 = dot(hh, hh), side = dot(x, A); for (int s = 0; s < 90; s++) { float r = length(x); if (r < 0.215) return true; if (r > 1.001 && dot(x, v) > 0.0) break; float ds = clamp(r * 0.10, 0.02, 0.06); v = normalize(v - x * (0.30 * h2 / (r * r * r * r * r)) * ds); vec3 y = x + v * ds; float z = dot(y, A); if (z * side < 0.0) { vec3 q = mix(x, y, abs(side) / (abs(side) + abs(z))); float rr = length(q), g = atan(dot(q, Y), dot(q, X)); if (rr > 0.36 && rr < 0.95) { float a = g + 2.2 / rr - T * 2.0943951, n = noise(vec3(cos(a) * 0.22, sin(a) * 0.22, rr * 1.7)).x, de = smoothstep(0.36, 0.42, rr) * smoothstep(0.95, 0.62, rr) * (0.25 + 1.1 * n); vec3 tg = normalize(cross(A, q)); float dop = 1.0 - 0.55 * dot(tg, v); col += thr * mix(c, vec3(1.0, 0.95, 0.85), smoothstep(0.62, 0.36, rr) * 0.75) * de * dop * dop * 5.0 * pow(0.36 / rr, 1.3); thr *= 1.0 - 0.7 * clamp(de, 0.0, 1.0); } } side = z; x = y; } p = toL(i, normalize(x)) * rc; d = toL(i, v); return false;
    } else if (k == 22) {   // a tesseract: 16 corners, 32 edges, turned in four dimensions and seen from the fourth
        vec4 L = vec4(dice[i].c[1].w, dice[i].c[2].w, dice[i].c[3].w, dice[i].c[4].w); vec3 rv = vec3(dice[i].c[5].w, dice[i].c[6].w, dice[i].c[7].w); vec4 Rq = vec4(rv, sqrt(max(0.0, 1.0 - dot(rv, rv)))), E[4]; for (int j = 0; j < 4; j++) E[j] = qm(qm(L, vec4(j == 0, j == 1, j == 2, j == 3)), Rq);
        int ca = 0; for (int j = 1; j < 4; j++) if (abs(E[j].w) > abs(E[ca].w)) ca = j; int cb = ca == 0 ? 1 : 0; for (int j = 0; j < 4; j++) if (j != ca && abs(E[j].w) > abs(E[cb].w)) cb = j; if (ca > cb) { int z = ca; ca = cb; cb = z; }   // the square nearest to the eye in the fourth direction: tessFace() in app.h
        int face = (ca == 0 ? cb - 1 : ca == 1 ? cb + 1 : 5) * 4 + (E[ca].w < 0.0 ? 1 : 0) + (E[cb].w < 0.0 ? 2 : 0); float best = 1e9; vec3 bn = vec3(0, 1, 0), V[16];
        for (int v = 0; v < 16; v++) { vec4 q = E[0] * float((v & 1) * 2 - 1) + E[1] * float((v >> 1 & 1) * 2 - 1) + E[2] * float((v >> 2 & 1) * 2 - 1) + E[3] * float((v >> 3 & 1) * 2 - 1); V[v] = q.xyz * (1.1 / (3.2 - q.w)); }
        for (int v = 0; v < 16; v++) for (int b = 0; b < 4; b++) { if ((v >> b & 1) != 0) continue; vec3 A = V[v], B = V[v | 1 << b]; float t = capHit(u, d, A, B, 0.024); if (t > 0.0 && t < best) { best = t; vec3 x = u + d * t, e = B - A; bn = normalize(x - A - e * clamp(dot(x - A, e) / dot(e, e), 0.0, 1.0)); } }
        {   // that square, lit, with its number
            int m0 = 0; for (int j = 0; j < 4; j++) if (j != ca && j != cb) { m0 = j; break; } int m1 = 6 - ca - cb - m0; vec4 base = E[ca] * sign(E[ca].w) + E[cb] * sign(E[cb].w); vec3 P[4]; for (int j = 0; j < 4; j++) { vec4 q = base + E[m0] * (j == 1 || j == 2 ? 1.0 : -1.0) + E[m1] * (j > 1 ? 1.0 : -1.0); P[j] = q.xyz * (1.1 / (3.2 - q.w)); }
            vec3 nq = cross(P[1] - P[0], P[3] - P[0]); for (int tr = 0; tr < 2; tr++) { vec3 e1 = P[tr + 1] - P[0], e2 = P[tr + 2] - P[0], pv = cross(d, e2); float det = dot(e1, pv); if (abs(det) < 1e-7) continue; vec3 tv = u - P[0]; float b1 = dot(tv, pv) / det; vec3 qv = cross(tv, e1); float b2 = dot(d, qv) / det, t = dot(e2, qv) / det; if (b1 < 0.0 || b2 < 0.0 || b1 + b2 > 1.0 || t <= 0.0 || t > best) continue;
                vec2 uv = tr == 0 ? vec2(b1 + b2, b2) : vec2(b1, b1 + b2); if (dot(nq, d) > 0.0) uv.x = 1.0 - uv.x; uv = (uv - 0.5) * 2.5; float ink = 0.0; if (max(abs(uv.x), abs(uv.y)) < 0.97) { int cell = int(dice[i].info.w) + face; ink = smoothstep(0.47, 0.53, textureLod(atlas, (vec2(cell & 15, cell >> 4) + vec2(uv.x, -uv.y) * 0.5 + 0.5) / 16.0, 0.0).r); }
                col += thr * (c * 0.55 + vec3(2.2) * ink); thr *= 0.6; }
        }
        if (best < 1e8) { en = toW(i, bn); er = reflect(wd, en); eb = c * 0.12; es = mix(vec3(0.75), c, 0.45); col += thr * c * 0.75; end = true; }
    } else if (k >= 24) {   // a fractal, a Moebius band, or liquid metal: one way there for all three
        vec3 o = u, e = d; mat3 M = mat3(1.0); if (k != 24) { vec3 f = cam[0].xyz - dice[i].pos.xyz; f = normalize(vec3(f.x, 0.0, f.z) + vec3(1e-4, 0.0, 0.0)); vec3 Y = k == 25 ? normalize(vec3(f.x * 0.75, 0.66, f.z * 0.75)) : normalize(vec3(-f.x * 0.3, 0.95, -f.z * 0.3)), X = normalize(cross(Y, f)); M = mat3(X, Y, cross(X, Y)); o = wp * M; e = wd * M; }
        g_fx = vec4(dice[i].c[8].w, T, dice[i].c[2].w, 0.0); g_fxCell = int(dice[i].info.w) + (int(dice[i].ext.w) & 255); float t = 0.0, tbead = 1e9, n = max(dice[i].c[2].w, 1.0), bt = mod(dice[i].c[1].w, n); vec3 x = o, g = vec3(0), bc = vec3(0), neon = dice[i].c[C_NEON].rgb; int ph = -1;
        if (k == 25) {   // the light that runs along the band: its one side is twice around
            float tp = bt / n * 12.5663706, th = mod(tp, 6.2831853), h = th * 0.5, sd = tp < 6.2831853 ? 0.125 : -0.125; vec2 s = vec2(-sin(h) * sd, cos(h) * sd); bc = vec3((0.58 + s.x) * cos(th), s.y, (0.58 + s.x) * sin(th)); vec3 w = o - bc; float b = dot(w, e), D = b * b - dot(w, w) + 0.0064; if (D > 0.0 && -b - sqrt(D) > 0.0) tbead = -b - sqrt(D); float dd = length(w - e * b); col += thr * neon * exp(-dd * dd * 30.0) * 0.7;
        }
        for (int s = 0; s < 88; s++) {   // the way there, then four probes for the slope
            vec3 q = vec3((ph + 3) >> 1 & 1, ph >> 1 & 1, ph & 1) * 2.0 - 1.0; float z = fxField(k, ph < 0 ? o + e * t : x + q * 0.003);
            if (ph < 0) { if (z < 0.0025 || s == 82) { if (z > 0.012) break; x = o + e * t; ph = 0; } else { t += max(z * 0.7, 0.003); if (t >= tb || t > tbead) break; } } else { g += q * z; if (++ph == 4) break; }
        }
        if (ph == 4) {
            g = normalize(g + 1e-7); en = M * g; if (k == 24) en = toW(i, g); er = reflect(wd, en);
            if (k == 24) { float rr = length(x), oc = smoothstep(0.15, 0.8, rr); eb = mix(c * 0.2, mix(c, vec3(1), 0.45), smoothstep(0.4, 0.85, rr + (noise(x * 0.8).x - 0.5) * 0.2)) * oc; es = vec3(0.06) * oc; }
            else if (k == 25) {   // the numbers stand along its one side
                float th = atan(x.z, x.x); if (th < 0.0) th += 6.2831853; vec2 sq = vec2(length(x.xz) - 0.58, x.y); float h = th * 0.5; vec2 r = vec2(cos(h) * sq.x + sin(h) * sq.y, cos(h) * sq.y - sin(h) * sq.x); float tp = th + (r.y < 0.0 ? 6.2831853 : 0.0), seg = tp / 12.5663706 * n, L = 12.5663706 * 0.58 / n, sc = min(0.22, L * 0.42); vec2 uv = vec2((fract(seg) - 0.5) * L, r.x * sign(r.y)) / sc; float ink = 0.0; int idx = int(seg);
                if (abs(r.y) > 0.02 && max(abs(uv.x), abs(uv.y)) < 0.97) { int cell = int(dice[i].info.w) + idx; ink = smoothstep(0.47, 0.53, textureLod(atlas, (vec2(cell & 15, cell >> 4) + uv * 0.5 + 0.5) / 16.0, 0.0).r); }
                vec3 ic = dice[i].c[C_INK].rgb; eb = mix(c * 0.45, ic, ink); es = mix(c * 0.55 + 0.04, vec3(0.05), ink); if (idx == int(bt)) col += thr * (ink * ic * 2.5 + neon * 0.12) * dice[i].c[8].w;   /* the side the light stopped on */
            } else {   // liquid metal mirrors a bright room of its own, or it would be black in a dark one: sky above, a dark line at the horizon, warm floor below
                vec3 ca = dice[i].c[C_A].rgb; eb = ca * 0.03; es = mix(vec3(0.93), ca, 0.35); float hy = er.y, rim = pow(1.0 - abs(dot(wd, en)), 3.0);
                vec3 room = hy > 0.0 ? mix(vec3(0.95, 0.97, 1.0), vec3(0.16, 0.24, 0.42), smoothstep(0.0, 0.85, hy)) : mix(vec3(0.03), vec3(0.42, 0.34, 0.28), smoothstep(0.0, 0.55, -hy)); room *= smoothstep(0.0, 0.05, abs(hy)) * 0.85 + 0.15;
                col += thr * (es * room * 0.55 + neon * rim * 0.5); }
            end = true;
        } else if (tbead < tb) { vec3 bn = normalize(o + e * tbead - bc); en = M * bn; er = reflect(wd, en); eb = vec3(0); es = vec3(0.25); col += thr * (neon * 4.0 + 0.8); end = true; }
    } else {
        int top = int(dice[i].ext.w) & 255; Face F = faces[int(dice[i].info.x) + top]; vec3 Y = int(dice[i].ext.z) == 4 || dice[i].ext.w > 1023.5 ? -F.n.xyz : F.n.xyz, X = F.u.xyz, Z = cross(X, Y); mat3 M = mat3(X, Y, Z); vec3 o = u * M, e = d * M; float t = 0.0, oc = 1.0; vec2 h = vec2(1.0, 0.0); vec3 x = o, g = vec3(0); int ph = -1;
        for (int s = 0; s < 88; s++) {   // the way there, four probes for the slope, one for how much is in the way of the light
            vec3 q = vec3((ph + 3) >> 1 & 1, ph >> 1 & 1, ph & 1) * 2.0 - 1.0; vec2 z = creature(k, ph < 0 ? o + e * t : ph < 4 ? x + q * 0.004 : x + g * 0.10);
            if (ph < 0) { if (z.x < 0.003 || s == 80) { if (z.x > 0.012) break; h = z; x = o + e * t; ph = 0; } else { t += max(z.x * 0.75, 0.003); if (t >= tb) break; } } else if (ph < 4) { g += q * z.x; if (++ph == 4) g = normalize(g + 1e-7); } else { oc = clamp(0.35 + z.x / 0.10 * 0.65, 0.25, 1.0); ph = 5; break; }
        }
        if (ph == 5) {
            vec3 wn = toW(i, M * g), r = reflect(wd, wn); int m = int(h.y + 0.5); float ca = clamp(-dot(wd, wn), 0.0, 1.0); vec3 b = c, s = vec3(schlick(ca, 0.04)); float nz = noise(x * 0.9).x;
            if (k == 14 && m == 1) { b = c * 0.35; s = mix(c, rainbow(ca * 0.7 + 0.35) * dot(c, vec3(0.5)) * 1.6, 0.4) * (0.55 + 0.4 * pow(1.0 - ca, 2.0)); }
            else if (k == 15 && m == 1) { b *= 0.55 + 0.9 * nz; if (x.z < -0.1 && x.y > 0.1) b = mix(b, vec3(0.62, 0.45, 0.25), smoothstep(0.03, 0.0, abs(abs(x.x) - 0.05 - 0.05 * sin(x.z * 30.0)))); s *= 0.8; }
            else if (k == 16) { if (m == 1) b = mix(b * 0.7, mix(b, vec3(1), 0.45), smoothstep(0.50, 0.75, noise(x * 1.5).y)); else if (m == 3) b = vec3(0.85, 0.72, 0.62); }
            else if (k == 17) { b = mix(c, vec3(0.80, 0.70, 0.55), m == 3 ? 0.55 : 0.0) * (0.6 + 0.8 * nz); s *= 0.8; }
            else if (k == 18 || k == 19) { b *= (0.55 + 0.9 * nz) * mix(0.45, 1.0, oc); s *= 0.5; }
            else if (k == 20) { if (m == 1) { b = mix(mix(c, vec3(1), 0.55), c, smoothstep(0.75, 0.15, length(x.xz))); col += thr * b * amb * 1.5 * oc; } else if (m == 5) b = vec3(0.06, 0.22, 0.04); else b = vec3(0.90, 0.55, 0.05); s *= 0.4; }
            else if (m == 7) { b = c * 0.12; s = c * (0.55 + 0.45 * oc) * (0.75 + 0.4 * nz); r = normalize(r + (noise(x * 1.7) - 0.5) * 0.25); }
            if (m == 2) b = vec3(0.022, 0.017, 0.015); if (m == 4) { b = vec3(0.004); s = max(s, vec3(0.10)); } eb = b * oc; es = s * oc; en = wn; er = r; end = true;
        }
    }
    if (end) { col += thr * (eb * (irr(en) + amb) + es * env(er)); return true; }
    p = (u + d * tb) * rc; return false;
}
#endif
// slow waves over the surface, as if it had not quite set
float wave(vec3 q) { q += 0.60 * sin(q.yzx * 1.7 + vec3(0.0, 1.7, 4.1)); q += 0.35 * sin(q.zxy * 2.9 + vec3(2.3, 0.4, 1.1)); return dot(sin(q * 1.9), vec3(0.33)); }
vec3 ripple(int i, vec3 p, vec3 g) {
    float a = sv(i, S_LIQUID); if (a < 0.01) return g; vec3 q = p / dice[i].pos.w * 2.1 + dice[i].info.w * 0.37; const vec2 e = vec2(0.04, -0.04);
    vec3 n = (e.xyy * wave(q + e.xyy) + e.yyx * wave(q + e.yyx) + e.yxy * wave(q + e.yxy) + e.xxx * wave(q + e.xxx)) / (4.0 * 0.04 * 0.04); n -= g * dot(n, g); return normalize(g - n * a * 0.30);
}
vec3 metalEnv(vec3 d, float r) { return env(normalize(d + rndBall() * r)); }
vec3 inkCol(int i, vec3 n, vec3 d) { vec3 c = dice[i].c[C_INK].rgb, m = metalEnv(reflect(d, n), 0.22) * c * 1.15 + c * irr(n) * 0.35, p = c * irr(n) + env(reflect(d, n)) * 0.03; return mix(p, m, sv(i, S_INKMETAL)) + c * sv(i, S_INKGLOW) * 3.0; }
vec3 bodyGuess(int i) { int k = int(sv(i, S_PATTERN) + 0.5); return mix(g_A, g_B, k == 0 || k == 26 ? 0.0 : k == 12 ? 0.3 : 0.4); }   // the tones must be set
float crackle(int i, vec3 p, inout vec3 g) {   // a web of cracks; every shard leans its own way
    float a = sv(i, S_CRACK); if (!FULL || a < 0.01) return 0.0; vec3 q = p / dice[i].pos.w; q += (noise(q * 0.4) - 0.5) * 0.25; vec4 c = grains(q * 3.4 + 0.013 * dice[i].info.w); float e = c.y - c.x, w = 0.010 + 0.022 * a; g = normalize(g + (vec3(c.z, c.w, fract(c.z * 7.0 + c.w * 3.0)) - 0.5) * 0.16 * a); return (1.0 - smoothstep(w, w * 1.8, e)) * min(1.0, a * 1.5);
}
#ifndef LITE
// a disc full of fine grooves: every lamp comes back split into colors
vec3 grating(int i, vec3 lp, vec3 n, vec3 d) {
    int a = int(dice[i].info.x), b = 0; float h1 = -1e9; for (int f = 0; f < int(dice[i].ext.z); f++) { vec4 q = faces[a + f].n; float h = dot(lp, q.xyz) - q.w; if (h > h1) { h1 = h; b = f; } }
    vec3 r = lp - faces[a + b].c.xyz; r -= faces[a + b].n.xyz * dot(r, faces[a + b].n.xyz); vec3 T = toW(i, normalize(r + faces[a + b].u.xyz * 1e-3)), S = cross(n, T), c = vec3(0);
    for (int k = 0; k < cnt.y; k++) { vec3 h = lit[k * 4].xyz - d; if (dot(lit[k * 4].xyz, n) < 0.0) continue; float x = abs(dot(h, T)) * 1.65, y = dot(h, S), w = exp(-y * y * 7.0); if (x < 0.36) continue; for (int m = 1; m < 5; m++) { float l = x / float(m); if (l < 0.38 || l > 0.72) continue; c += lit[k * 4 + 1].rgb * lampArea(k) * w * hues(0.86 - (l - 0.38) / 0.34 * 0.86) / float(m); } }
    return c * 0.55 + rainbow(abs(dot(d, T)) * 2.2 + 0.3 * abs(dot(d, S))) * skyBase(reflect(d, n)) * 0.55;
}
#endif
vec3 dichro(float c) { return rainbow(0.62 + c * 0.75); }   // what a stack of thin films throws back; the rest goes through

// a cheap look at another die, as seen in a reflection or through this one
vec3 glanceDie(int i, vec3 lp, vec3 g, vec3 d) {
    g_vis = dice[i].c[0].w; g_pos = dice[i].pos.xyz; float ink = engraving(i, lp, g); bool ball = dot(g, g) > 1.5; if (ball) g *= 0.5; vec3 glow = g_neon, n = toW(i, ripple(i, lp, g)); tones(i, 0.6); vec3 c = ball ? dice[i].c[C_CORE].rgb : bodyGuess(i); glow += g_G; if (ink > 0.5) return inkCol(i, n, d); float F = schlick(-dot(n, d), 0.05) * (1.0 - 0.9 * sv(i, S_SOFT)), pl = sv(i, S_PGLOW); int pk = int(sv(i, S_PATTERN) + 0.5); if (pl > 0.0 && pk < 12) glow += g_B * pattern(i, lp) * pl * 3.0; if (pk == 21) { c = mix(g_A, g_B, step(0.0, dot(lp, vec3(0.31, 0.93, 0.19)))); } vec3 r = env(reflect(d, n)); if (sv(i, S_METAL) > 0.5) return r * c + glow; if (solidLook(i)) return c * irr(n) + r * F + glow;
    float o = max(sv(i, S_OPA_A), sv(i, S_OPA_B)); vec3 thru = env(normalize(refract(d, n, 0.66) + vec3(0, 0.4, 0))); return glow + r * F + (1.0 - F) * mix(thru * c * 0.5 + c * irr(n) * 0.4, c * irr(n), o);
}
vec3 outside(vec3 p, vec3 d, int skip) {
    int id; float t, v0 = g_vis; vec3 lp, g, c, p0 = g_pos, sA = g_A, sB = g_B, sC = g_C, sG = g_G; float tt = d.y < -1e-4 ? max(p.y, 0.0) / -d.y : 1e9; bool hit = hitDice(p, d, skip, id, t, lp, g) && t < tt; float far = hit ? t : tt; PHit h; vec3 oc;
    bool pr = cnt.w > 0 && hitProps(p, d, far, true, h); if (pr) far = h.t; bool ob = cnt.z > 0 && hitOrb(p, d, far, true, oc);
    if (ob) c = oc; else if (pr) { int m; float gl; g_vis = 0.5; g_pos = p + d * h.t; vec3 a = propAlbedo(h, m, gl), r = reflect(d, h.n); c = m == M_NEON ? a * 2.6 : m == M_METAL ? a * (skyBase(r) * 0.8 + irr(h.n) * 0.4) : a * irr(h.n) + env(r) * 0.04 * gl; }
    else if (hit) c = glanceDie(id, lp, g, d); else if (tt < 1e8) c = tableCol(p.xz + d.xz * tt); else c = env(d); g_vis = v0; g_pos = p0; g_A = sA; g_B = sB; g_C = sC; g_G = sG; return c;
}

float midR(int i, int core) { float R = dice[i].pos.w; return sv(i, S_CORESZ) * (core == 26 ? R * 0.97 : core < 7 ? R * 0.62 : min(R * 0.70, faces[int(dice[i].info.x)].n.w * 0.90)); }   // how big the middle is; the newer ones never touch the sides
#ifndef LITE
// follows the light through the die from a point just inside it. ior: for the color at hand. The very first round only looks at what the
// surface mirrors (from rp along rd, into refl); a solid die is done after that. This way the surroundings are compiled in once
vec3 insideDie(int i, vec3 p, vec3 d, float ior, vec3 rp, vec3 rd, bool solid, out vec3 refl) {
    vec3 thr = vec3(1), col = vec3(0); float R = dice[i].pos.w, gl = sv(i, S_GLIT), fo = sv(i, S_FOIL), rough = sv(i, S_ROUGH); int core = int(sv(i, S_CORE) + 0.5); float rc = midR(i, core), inc = sv(i, S_INCL), dic = sv(i, S_DICHRO), soft = sv(i, S_SOFT); int ik = int(sv(i, S_INCLK) + 0.5), pk = int(sv(i, S_PATTERN) + 0.5); rough = max(rough, soft * 0.8); refl = vec3(0);
    for (int s = -1; s < 9; s++) {
        vec3 oP = rp, oD = rd, w = vec3(1); if (s >= 0) {
        vec3 g, n = vec3(0); float te = leave(i, p, d, g), h = 0.0, tt; vec3 nn; int ev = 0; float t = te, hh;
        if (core > 0 && core != 23) { float b = dot(p, d), c = dot(p, p) - rc * rc, q = b * b - c; if (q > 0.0) { tt = -b - sqrt(q); if (tt > 0.0 && tt < t) { t = tt; ev = 1; } } }
        if (s < 4) for (int z = 0; z < 3; z++) { if ((z == 0 ? gl : z == 1 ? fo : ik == 0 ? 0.0 : inc) <= 0.005) continue; float cs = z == 0 ? mix(0.05, 0.17, sv(i, S_GLITSZ)) : z == 1 ? mix(0.22, 0.62, sv(i, S_FOILSZ)) : ik == 1 ? 0.24 : 0.46, dn = z == 0 ? gl * gl * 0.55 : z == 1 ? fo * 0.95 : inc * (ik == 1 ? 0.75 : 0.62); if (flakes(p, d, t, R * cs, dn, z < 2 ? z : ik + 1, z == 0 ? 11u : z == 1 ? 37u : 53u, tt, nn, hh)) { t = tt; n = nn; h = hh; ev = z < 2 ? 2 + z : 4 + ik; } }   // glitter, leaf, bubbles or petals
        if (FULL && s < 4 && inc > 0.005 && ik == 0 && needles(p, d, t, R, inc, tt, nn)) { t = tt; n = nn; ev = 4; }
        if (FULL && core == 23 && s < 4) storm(i, p, d, t, thr, col);
        medium(i, p, d, t, s == 0 ? 18 : s == 1 ? 9 : 5, thr, col); if (max(thr.r, max(thr.g, thr.b)) < 0.012) break;
        if (ev == 1) { p += d * t; if (!FULL || core < 7) { col += thr * coreCol(i, normalize(p), d); return col; } if (coreWalk(i, core, rc, p, d, thr, col)) return col; continue; }
        if (ev >= 2) {   // caught in the resin: glitter, leaf, needles, bubbles, petals
            vec3 wn = toW(i, n), wd = toW(i, d), c = dice[i].c[ev == 2 ? C_GLIT : ev == 3 ? C_FOIL : C_INCL].rgb, sh = c * 1.1; float ro = ev == 2 ? 0.05 : ev == 3 ? 0.12 : ev == 4 ? 0.08 : 0.0, q = clamp(-dot(wn, wd), 0.0, 1.0), F = pow(1.0 - q, 2.2) * 0.85 + 0.05; if (ev == 2) { c = mix(c, rainbow(h + dot(wn, wd) * 0.6) * 1.2, sv(i, S_HOLO)); sh = c * 1.1; }
            if (ev == 6) { c = mix(mix(c, vec3(1), 0.45), c, h) * (0.75 + 0.25 * smoothstep(0.1, 0.4, abs(fract(h * 5.0) - 0.5))) * 2.6; sh = vec3(0); } if (ev == 5) { c = vec3(0); sh = vec3(F); }
            col += thr * (sh * metalEnv(reflect(wd, wn), ro) + c * irr(wn) * 0.48); if (ev != 5) return col; thr *= 1.0 - F; p += d * (t + 2.0 * q * h + 1e-4 * R); continue;
        }
        p += d * te; vec3 ng = g; float ink = engraving(i, p, ng); if (ink > 0.5) { vec3 c = dice[i].c[C_INK].rgb; col += thr * (c * irr(toW(i, g)) * mix(0.8, 0.6, sv(i, S_INKMETAL)) + c * sv(i, S_INKGLOW) * 3.0); return col; } col += thr * g_neon;
        if (FULL && pk == 22) { float lead; vec3 pane = stained(i, p, lead); if (lead > 0.5) return col + thr * vec3(0.035) * irr(toW(i, g)); col += thr * pane * (irr(toW(i, g)) * 0.45 + 0.05); thr *= mix(vec3(1), pane, 0.4); }   // the far panes glow with the light behind them; two full colors on top of each other would be black
        vec3 cg = g; float cr = crackle(i, p, cg); if (cr > 0.0) { col += thr * cr * 0.5 * (irr(toW(i, g)) + irr(-toW(i, g))) * 0.6; thr *= 1.0 - 0.7 * cr; } if (dot(d, cg) > 0.02) g = cg;
        if (rough > 0.01) g = normalize(g + rndBall() * rough * 0.45); float c = clamp(dot(d, g), 0.0, 1.0), F = fresnel(c, 1.0 / ior); vec3 o = refract(d, -g, ior); if (dic > 0.0) thr *= mix(vec3(1), vec3(1.12) - dichro(c), dic * 0.85);
        w = F < 0.999 ? thr * (1.0 - F) : vec3(0); oP = dice[i].pos.xyz + toW(i, p); oD = toW(i, o); thr *= F; d = reflect(d, g); p -= g * 1e-4 * R; }
        vec3 seen = max(w.r, max(w.g, w.b)) > 0.0 ? outside(oP, oD, i) : vec3(0); if (s < 0) { refl = seen; if (solid) return col; continue; }
        col += w * seen; if (max(thr.r, max(thr.g, thr.b)) < 0.025) return col;
    }
    return col + thr * bodyGuess(i) * irr(vec3(0, 1, 0)) * 0.5;
}
vec3 shadeDie(int i, vec3 wp, vec3 lp, vec3 g, vec3 d, int ch) {
    g_vis = dice[i].c[0].w; g_pos = wp; if (dot(g, g) > 1.5) { g_vis *= 0.6; return coreCol(i, g * 0.5, toL(i, d)); }   // through the bars of a cage
    bool cage = caged(i), metal = sv(i, S_METAL) > 0.5; if (cage && dot(g, lp) < 0.0) g_vis *= 0.45; vec3 gg = g; float ink = engraving(i, lp, gg), rough = sv(i, S_ROUGH), soft = sv(i, S_SOFT); tones(i, clamp(-dot(toW(i, g), d), 0.0, 1.0)); if (ink > 0.5) { if (soft > 0.3) return dice[i].c[C_INK].rgb * irr(toW(i, gg)); return inkCol(i, toW(i, gg), d) + g_G * 0.15; }
    vec3 glow = g_neon; g = ripple(i, lp, g); int pk = int(sv(i, S_PATTERN) + 0.5); float lead = 0.0, cr = crackle(i, lp, g); vec3 pane = vec3(1); if (FULL && pk == 22) { pane = stained(i, lp, lead); if (lead > 0.01) { g = normalize(g + (hash3(ivec3(lp * 60.0), 5u) - 0.5) * 0.12); metal = lead > 0.5; } } if (dot(toW(i, g), d) > -0.03) g = gg; gg = g;
    if (rough > 0.01) { g = normalize(g + rndBall() * rough * 0.45); if (dot(toW(i, g), d) > -0.01) g = gg; }
    vec3 n = toW(i, g), r = reflect(d, n); float c = clamp(-dot(n, d), 0.0, 1.0), ir = sv(i, S_IRID); vec3 film = mix(vec3(1), rainbow(c * 1.25 + noise(lp * 0.22).x * 0.8), min(ir * 1.2, 1.0));
    if (soft > 0.01) { r = normalize(r + rndBall() * soft * 0.7); if (dot(r, n) < 0.02) r = normalize(r + n * 0.4); } float gt = sv(i, S_GRATE); bool solid = metal || solidLook(i);
    float ior = sv(i, S_IOR), ds = sv(i, S_DISP); vec3 w = vec3(1), R, ld0 = toL(i, d); if (ds > 0.01 && !solid) { w = vec3(ch == 0, ch == 1, ch == 2) * 3.0; ior += float(ch - 1) * ds * 0.09; } g_skin = bodyGuess(i); if (FULL && skinned(pk)) g_skin = skin(i, pk, lp, ld0, g_skinM);
    vec3 within = insideDie(i, lp - g * 2e-4, refract(ld0, g, 1.0 / ior), ior, wp + n * 1e-3, r.y < 0.0 && wp.y < 1e-3 ? vec3(r.x, -r.y, r.z) : r, solid, R); if (FULL && gt > 0.0) glow += grating(i, lp, toW(i, gg), d) * gt;
    if (solid) {   // everything with nothing to see inside
        vec3 m; float mm, e; g_mt = 0.0; if (lead > 0.5) { m = vec3(0.16); e = 0.0; } else tone(i, lp, toL(i, d), m, mm, e); if (cr > 0.0) m = mix(m, g_B, cr); glow += (pk < 12 ? g_B : m) * e * 3.0 + g_G; if (metal || g_mt > 0.5) return glow + R * mix(m, vec3(1), pow(1.0 - c, 5.0)) * mix(vec3(1), film * 1.3, ir) + m * irr(n) * (0.12 + 0.3 * lead);
        float F = fresnel(c, min(sv(i, S_IOR), 1.8)) * (1.0 - 0.88 * soft) * (gt > 0.5 ? 6.0 : 1.0); F = min(F, 1.0); return glow + m * irr(n) * (1.0 - F) * mix(vec3(1), 1.0 - film * 0.25, ir) + R * mix(vec3(F), film * (F + 0.22 * (1.0 - c * 0.6)), ir);
    }
    float F = fresnel(c, ior) * (1.0 - 0.8 * soft), dic = sv(i, S_DICHRO); vec3 spec = R * mix(vec3(F), film * (F + 0.28 * (1.0 - c * 0.6)), ir), body = vec3(1); if (dic > 0.0) { vec3 D = dichro(c); spec += R * D * 0.42 * dic; body = mix(vec3(1), vec3(1.12) - D, dic * 0.85); } if (cr > 0.0) { glow += cr * 0.5 * mix(g_B, vec3(1), 0.3) * irr(n) * 0.8; body *= 1.0 - 0.5 * cr; }
    return glow + spec + (1.0 - F) * mix(vec3(1), 1.0 - film * 0.25, ir) * pane * body * within * w;
}
#endif
