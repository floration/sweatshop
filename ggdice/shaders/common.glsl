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
#define C_NEON 6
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
#define M_WAX 8
const float PI = 3.14159265;

struct Die { vec4 ax, ay, az, pos, info; vec4 s[7]; vec4 c[7]; };   // axes in world space; info: first face, faces, rounding, first cell. c[0].w: how much open sky the die sees
struct Face { vec4 n, c, u, v; };                                   // plane, label center + half size, label right, label up
struct Orb { vec4 p, c; };                                          // glowing ball: center + radius, color + 1 for a flame
struct Zone { vec4 p, s, c, d; };                                   // a floor on the table: x z cos sin, shape hx hz material, color + gloss, second color
struct Group { vec4 s, i, ca, cb, da, db; };                        // a prop: bounding ball, first part + parts + two materials, two colors + gloss, their darker partners
struct Part { vec4 a, x, y, z, m; };                                // center + type (0 box, 1 tube), three axes + half sizes (tube: radius, half height, wall), m: slot slope rounding -
layout(std430, binding = 0) readonly buffer Scene {
    vec4 cam[4];      // position, right (w: aspect), up (w: tan half fov), forward (w: focus distance)
    vec4 sky[4];      // top, horizon, bottom, backdrop
    vec4 lit[32];     // eight distant lamps: direction + half width, color + half height, right + shape, up + softness
    vec4 tab[4];      // kind gloss scene-size light-map-half-size, color a, color b, lens radius - - -
    ivec4 cnt;        // dice, distant lamps, glowing balls, props
    ivec4 cnt2;       // zones, -, -, -
    Orb orb[8];
    Zone zone[8];
    Group grp[16];
    Part part[160];
    Die dice[12];
    Face faces[];
};
layout(binding = 1) uniform sampler2D atlas;
layout(binding = 2) uniform sampler3D noiseT;
layout(binding = 3) uniform sampler2D lightT;
layout(push_constant) uniform PC { vec4 res; ivec4 fr; } pc;   // res: w h alpha -, fr: seed spp mode firstChannel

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
    g /= s; return k * log(s);
}
bool sharpHit(int i, vec3 o, vec3 d, out float tn, out float tf) {
    int a = int(dice[i].info.x), n = int(dice[i].info.y); tn = -1e9; tf = 1e9;
    for (int f = 0; f < n; f++) { vec4 q = faces[a + f].n; float h = dot(o, q.xyz) - q.w, v = dot(d, q.xyz); if (abs(v) < 1e-7) { if (h > 0.0) return false; continue; } float t = -h / v; if (v < 0.0) tn = max(tn, t); else tf = min(tf, t); }
    return tn < tf;
}
// local space; true when the ray enters the die in front of o
bool enter(int i, vec3 o, vec3 d, out float t, out vec3 g) {
    float tn, tf; g = vec3(0); t = 0.0; if (!sharpHit(i, o, d, tn, tf) || tn < 0.0) return false; t = tn; float f = 1.0;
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
    g_neon = vec3(0);
    int a = int(dice[i].info.x), n = int(dice[i].info.y), b = 0; float h1 = -1e9, h2 = -1e9;
    for (int f = 0; f < n; f++) { vec4 q = faces[a + f].n; float h = dot(p, q.xyz) - q.w; if (h > h1) { h2 = h1; h1 = h; b = f; } else h2 = max(h2, h); }
    Face F = faces[a + b]; float ink = 0.0, trim = sv(i, S_TRIM), size = dice[i].pos.w;
    if (trim > 0.01) { float e = (h1 - h2) / size, c = 0.075 + trim * 0.03, w = 0.006 + trim * 0.022; ink = 1.0 - smoothstep(w - 0.004, w + 0.004, abs(e - c)); }
    float tube = sv(i, S_EDGE); if (tube > 0.01) { float e = (h1 - h2) / size, w = 0.012 + tube * 0.035; vec3 c = dice[i].c[C_NEON].rgb; g_neon = mix(c, vec3(1), 0.35 * smoothstep(w * 0.6, 0.0, e)) * smoothstep(w, w * 0.7, e) * (2.0 + 3.0 * tube) + c * exp(-max(e - w, 0.0) * 14.0) * 0.5 * tube; }
    vec2 uv = vec2(dot(p - F.c.xyz, F.u.xyz), -dot(p - F.c.xyz, F.v.xyz)) / F.c.w; if (max(abs(uv.x), abs(uv.y)) >= 0.985) return ink;
    int cell = int(dice[i].info.w) + b; vec2 o = vec2(cell & 15, cell >> 4), q = (o + uv * 0.5 + 0.5) / 16.0; float e = 1.5 / 4096.0;
    float s = textureLod(atlas, q, 0.0).r; vec2 gr = vec2(textureLod(atlas, q + vec2(e, 0), 0.0).r - s, textureLod(atlas, q + vec2(0, e), 0.0).r - s);
    float in_ = smoothstep(0.485, 0.515, s), wall = in_ * (1.0 - smoothstep(0.5, 0.66, s)); if (wall > 0.0 && dot(gr, gr) > 1e-9) { gr = normalize(gr); g = normalize(g + (F.u.xyz * gr.x - F.v.xyz * gr.y) * wall * 0.9); }
    if (sv(i, S_HOLLOW) > 0.5) { in_ *= 1.0 - smoothstep(0.60, 0.63, s); g_neon += dice[i].c[C_INK].rgb * sv(i, S_INKGLOW) * 0.8 * smoothstep(0.1, 0.5, s) * (1.0 - in_); }   // only the outline, like a bent glass tube
    return max(ink, in_);
}

// ---- the table ----
vec3 matAlbedo(int k, vec2 p, vec3 a, vec3 b) {
    if (k == 0) { float f = noise(vec3(p * 1.7, 0.3)).x * 0.5 + noise(vec3(p * 4.3, 0.7)).y * 0.5, w = noise(vec3(p * 0.06, 0.1)).z; return mix(a, b, clamp(f * 1.5 - 0.35, 0.0, 1.0)) * (0.8 + 0.4 * w); }                                  // felt
    if (k == 1) { float pl = floor(p.y / 2.6), e = abs(fract(p.y / 2.6) - 0.5); vec2 q = p + vec2(pl * 7.3, 0); vec3 w = noise(vec3(q.x * 0.03, q.y * 0.16, pl * 0.37)); float r = fract((q.y + w.x * 5.0 + w.y * 2.0) * 0.9), g = noise(vec3(q.x * 0.12, q.y * 3.1, 0.5)).x; r = smoothstep(0.0, 0.75, r) * (1.0 - smoothstep(0.75, 1.0, r)); return mix(a, b, clamp(r * 0.75 + g * 0.6 - 0.2, 0.0, 1.0)) * (0.85 + 0.3 * w.z) * (1.0 - 0.75 * smoothstep(0.494, 0.499, e)); }   // planks
    if (k == 2) { p = mat2(0.82, 0.57, -0.57, 0.82) * p; vec3 w = noise(vec3(p * 0.021, 0.2)) - 0.5, w2 = noise(vec3(p.yx * 0.13 + w.xy, 0.45)) - 0.5; vec3 v = noise(vec3(p * vec2(0.03, 0.05) + w.xy * 0.4 + w2.xy * 0.07, 0.6 + w.z * 0.2 + p.x * 0.011)); float r = 1.0 - abs(v.x * 2.0 - 1.0), q = 1.0 - abs(v.y * 2.0 - 1.0); return mix(a, b, clamp(pow(r, 22.0) * (0.4 + w2.z) + pow(q, 60.0) * 0.45 + (v.z - 0.4) * 0.4, 0.0, 1.0)); }   // marble
    if (k == 3 || k == M_CLEAR || k == M_WAX) return a;                                                                                          // lacquer
    if (k == M_METAL) return a * (0.88 + 0.24 * noise(vec3(p.x * 0.05, p.y * 2.3, 0.4)).x);                                                       // brushed metal
    if (k == M_STONE) { p *= 1.25; float row = floor(p.y); vec2 q = vec2(p.x * 0.55 + fract(row * 0.5), p.y), c = floor(q), f = abs(fract(q) - 0.5); vec3 h = hash3(ivec3(c, 7), 3u); float e = min((0.5 - f.x) / 0.55, 0.5 - f.y) + (noise(vec3(p * 0.5, 0.2)).x - 0.5) * 0.05, g = noise(vec3(p * 0.9, h.x)).y; return mix(b * 0.55, mix(a, b, clamp(g * 0.7 + h.y * 0.6 - 0.35, 0.0, 1.0)) * (0.75 + 0.45 * h.z), smoothstep(0.03, 0.075, e)); }   // bricks
    vec3 w = noise(vec3(p * 0.4, 0.4)); float l = noise(vec3(p * 1.3 + w.xy * 0.2, 0.8)).x; return mix(a, b, smoothstep(0.42, 0.62, l) * 0.6 + w.z * 0.3);   // leather
}
// the floor of a tray, or the bare table; returns the polish
float floorAt(vec2 p, out vec3 alb) {
    for (int k = 0; k < cnt2.x; k++) {
        vec2 r = p - zone[k].p.xy, q = vec2(r.x * zone[k].p.z - r.y * zone[k].p.w, r.x * zone[k].p.w + r.y * zone[k].p.z); vec2 a = abs(q); int s = int(zone[k].s.x); float h = zone[k].s.y;
        if (s == 0 ? (a.x < h && a.y < zone[k].s.z) : s == 1 ? dot(q, q) < h * h : max(a.y, a.x * 0.8660254 + a.y * 0.5) < h) { alb = matAlbedo(int(zone[k].s.w), q, zone[k].c.rgb, zone[k].d.rgb); return zone[k].c.w; }
    }
    alb = matAlbedo(int(tab[0].x), p, tab[1].rgb, tab[2].rgb); return tab[0].y;
}
vec3 tableAlbedo(vec2 p) { vec3 a; floorAt(p, a); return a; }
vec3 propAlbedo(PHit h, out int mat, out float gloss) {
    int k = h.part; if (part[k].m.w > 0.5) { mat = M_CLEAR; gloss = 1.0; return vec3(0.75, 0.9, 1.0); } bool B = part[k].m.x > 0.5; mat = int(B ? grp[h.g].i.w : grp[h.g].i.z); vec4 a = B ? grp[h.g].cb : grp[h.g].ca; vec3 b = B ? grp[h.g].db.rgb : grp[h.g].da.rgb; gloss = a.w; vec2 q; vec3 s = vec3(part[k].x.w, part[k].y.w, part[k].z.w), p = h.lp;
    if (part[k].a.w > 0.5) { q = abs(p.y) > s.y - 0.002 ? p.xz : vec2(atan(p.z, p.x) * s.x, p.y); if (mat == 1) q = q.yx; }
    else { vec3 e = abs(abs(p) - s); vec2 z; if (e.x < e.y && e.x < e.z) { q = p.zy; z = s.zy; } else if (e.y < e.z) { q = p.xz; z = s.xz; } else { q = p.xy; z = s.xy; } if (mat != M_STONE && z.y > z.x) q = q.yx; }
    if (mat == 1) q = q * 1.9 + 1.3; if (mat != M_STONE) q += float(k & 15) * 3.71; return matAlbedo(mat, q, a.rgb, b);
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
void medium(int i, vec3 p, vec3 d, float len, int steps, inout vec3 thr, inout vec3 col) {
    if (len <= 0.0) return; float N = float(steps), j = rnd(), R = dice[i].pos.w; vec3 A = dice[i].c[C_A].rgb, B = dice[i].c[C_B].rgb; float oa = sv(i, S_OPA_A), ob = sv(i, S_OPA_B), tint = sv(i, S_TINT) * 2.6 / R;
    float lit_ = sv(i, S_PGLOW); bool flat_ = sv(i, S_PATTERN) < 0.5; vec3 amb = irr(vec3(0, 1, 0)) * 0.35;
    for (int k = 0; k < steps; k++) {
        float u = (float(k) + j) / N, dt = len * (2.0 * float(k) + 1.0) / (N * N); vec3 q = p + d * (len * u * u); float m = flat_ ? 0.0 : pattern(i, q); vec3 c = mix(A, B, m); float o = mix(oa, ob, m), sig = (o * o * 9.0 + o * o * o * o * o * 40.0) / R;
        if (lit_ > 0.0 && !flat_) col += thr * B * m * lit_ * 4.0 * (1.0 - exp(-(sig + 0.8 / R) * dt));   // the second color shines by itself
        vec3 ab = -log(clamp(c, 0.004, 0.996)) * tint * (1.0 - 0.7 * o);
        if (sig > 0.002) { float a = 1.0 - exp(-sig * dt); float l = length(q); vec3 L = irr(toW(i, q / max(l, 1e-4))) * mix(0.45, 1.0, smoothstep(0.1, 0.85, l / R)) + amb; col += thr * a * c * L; thr *= 1.0 - a; }
        thr *= exp(-ab * dt); if (max(thr.r, max(thr.g, thr.b)) < 0.004) { thr = vec3(0); return; }
    }
}
// one flake at most in every little cell; the ray walks the cells it passes
bool flakes(vec3 o, vec3 d, float tmax, float cs, float dens, bool leaf, uint key, out float t, out vec3 n, out float h) {
    vec3 p = o / cs, inv = 1.0 / (abs(d) + 1e-6); ivec3 c = ivec3(floor(p)), st = ivec3(sign(d)); vec3 side = (mix(1.0 - fract(p), fract(p), lessThan(d, vec3(0)))) * inv; float tm = tmax / cs; t = 0.0; n = vec3(0, 1, 0); h = 0.0;
    float at = 0.0;
    for (int k = 0; k < 52 && at < tm; k++) {
        vec3 r = hash3(c, key);
        if (r.x < dens) {
            vec3 r2 = hash3(c, key + 7u); vec3 nn = normalize(r2 * 2.0 - 1.0 + 1e-3); float rad = leaf ? 0.32 + 0.18 * r.y : 0.16 + 0.2 * r.y * r.y; vec3 cc = vec3(c) + 0.5 + (hash3(c, key + 13u) - 0.5) * (1.0 - 2.0 * rad); float v = dot(nn, d);
            if (abs(v) > 0.02) { float tt = dot(cc - p, nn) / v; vec3 q = p + d * tt - cc; vec3 X = normalize(cross(nn, vec3(0.31, 0.77, 0.55))), Y = cross(nn, X); vec2 e = vec2(dot(q, X), dot(q, Y)); float a = atan(e.y, e.x), R;
                if (leaf) R = rad * (0.62 + 0.2 * sin(a * 3.0 + r2.x * 9.0) + 0.14 * sin(a * 7.0 + r2.y * 20.0) + 0.08 * sin(a * 13.0 + r2.z * 30.0)); else R = rad * 0.866 / cos(mod(a, PI / 3.0) - PI / 6.0);
                if (tt > 0.0 && tt < tm && dot(e, e) < R * R) { t = tt * cs; n = leaf ? normalize(nn + (noise(q * 0.7 + r2) - 0.5) * 0.9) : nn; if (dot(n, d) > 0.0) n = -n; h = r2.z; return true; } }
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
// slow waves over the surface, as if it had not quite set
float wave(vec3 q) { q += 0.60 * sin(q.yzx * 1.7 + vec3(0.0, 1.7, 4.1)); q += 0.35 * sin(q.zxy * 2.9 + vec3(2.3, 0.4, 1.1)); return dot(sin(q * 1.9), vec3(0.33)); }
vec3 ripple(int i, vec3 p, vec3 g) {
    float a = sv(i, S_LIQUID); if (a < 0.01) return g; vec3 q = p / dice[i].pos.w * 2.1 + dice[i].info.w * 0.37; const vec2 e = vec2(0.04, -0.04);
    vec3 n = (e.xyy * wave(q + e.xyy) + e.yyx * wave(q + e.yyx) + e.yxy * wave(q + e.yxy) + e.xxx * wave(q + e.xxx)) / (4.0 * 0.04 * 0.04); n -= g * dot(n, g); return normalize(g - n * a * 0.30);
}
vec3 metalEnv(vec3 d, float r) { return env(normalize(d + rndBall() * r)); }
vec3 inkCol(int i, vec3 n, vec3 d) { vec3 c = dice[i].c[C_INK].rgb, m = metalEnv(reflect(d, n), 0.22) * c * 1.15 + c * irr(n) * 0.35, p = c * irr(n) + env(reflect(d, n)) * 0.03; return mix(p, m, sv(i, S_INKMETAL)) + c * sv(i, S_INKGLOW) * 3.0; }
vec3 bodyGuess(int i) { return mix(dice[i].c[C_A].rgb, dice[i].c[C_B].rgb, sv(i, S_PATTERN) > 0.5 ? 0.4 : 0.0); }

// a cheap look at another die, as seen in a reflection or through this one
vec3 glanceDie(int i, vec3 lp, vec3 g, vec3 d) {
    g_vis = dice[i].c[0].w; g_pos = dice[i].pos.xyz; float ink = engraving(i, lp, g); vec3 glow = g_neon, n = toW(i, ripple(i, lp, g)), c = bodyGuess(i); if (ink > 0.5) return inkCol(i, n, d); float F = schlick(-dot(n, d), 0.05), pl = sv(i, S_PGLOW); if (pl > 0.0) glow += dice[i].c[C_B].rgb * pattern(i, lp) * pl * 3.0; vec3 r = env(reflect(d, n)); if (sv(i, S_METAL) > 0.5) return r * c + glow;
    float o = max(sv(i, S_OPA_A), sv(i, S_OPA_B)); vec3 thru = env(normalize(refract(d, n, 0.66) + vec3(0, 0.4, 0))); return glow + r * F + (1.0 - F) * mix(thru * c * 0.5 + c * irr(n) * 0.4, c * irr(n), o);
}
vec3 outside(vec3 p, vec3 d, int skip) {
    int id; float t, v0 = g_vis; vec3 lp, g, c, p0 = g_pos; float tt = d.y < -1e-4 ? max(p.y, 0.0) / -d.y : 1e9; bool hit = hitDice(p, d, skip, id, t, lp, g) && t < tt; float far = hit ? t : tt; PHit h; vec3 oc;
    bool pr = cnt.w > 0 && hitProps(p, d, far, true, h); if (pr) far = h.t; bool ob = cnt.z > 0 && hitOrb(p, d, far, true, oc);
    if (ob) c = oc; else if (pr) { int m; float gl; g_vis = 0.5; g_pos = p + d * h.t; vec3 a = propAlbedo(h, m, gl), r = reflect(d, h.n); c = m == M_METAL ? a * (skyBase(r) * 0.8 + irr(h.n) * 0.4) : a * irr(h.n) + env(r) * 0.04 * gl; }
    else if (hit) c = glanceDie(id, lp, g, d); else if (tt < 1e8) c = tableCol(p.xz + d.xz * tt); else c = env(d); g_vis = v0; g_pos = p0; return c;
}

// follows the light through the die from a point just inside it. ch: weight per color, ior: for that color
vec3 insideDie(int i, vec3 p, vec3 d, float ior) {
    vec3 thr = vec3(1), col = vec3(0); float R = dice[i].pos.w, gl = sv(i, S_GLIT), fo = sv(i, S_FOIL), rough = sv(i, S_ROUGH); int core = int(sv(i, S_CORE) + 0.5); float rc = sv(i, S_CORESZ) * R * 0.62;
    for (int s = 0; s < 7; s++) {
        vec3 g, n = vec3(0); float te = leave(i, p, d, g), h = 0.0, tt; vec3 nn; int ev = 0; float t = te, hh;
        if (core > 0) { float b = dot(p, d), c = dot(p, p) - rc * rc, q = b * b - c; if (q > 0.0) { tt = -b - sqrt(q); if (tt > 0.0 && tt < t) { t = tt; ev = 1; } } }
        if (s < 3 && gl > 0.005 && flakes(p, d, t, R * mix(0.05, 0.17, sv(i, S_GLITSZ)), gl * gl * 0.55, false, 11u, tt, nn, hh)) { t = tt; n = nn; h = hh; ev = 2; }
        if (s < 3 && fo > 0.005 && flakes(p, d, t, R * mix(0.22, 0.62, sv(i, S_FOILSZ)), fo * 0.95, true, 37u, tt, nn, hh)) { t = tt; n = nn; h = hh; ev = 3; }
        medium(i, p, d, t, s == 0 ? 18 : s == 1 ? 9 : 5, thr, col); if (max(thr.r, max(thr.g, thr.b)) < 0.012) break;
        if (ev == 1) { col += thr * coreCol(i, normalize(p + d * t), d); return col; }
        if (ev >= 2) { vec3 wn = toW(i, n), wd = toW(i, d), c = dice[i].c[ev == 2 ? C_GLIT : C_FOIL].rgb; if (ev == 2) c = mix(c, rainbow(h + dot(wn, wd) * 0.6) * 1.2, sv(i, S_HOLO)); vec3 r = reflect(wd, wn); col += thr * c * (metalEnv(r, ev == 2 ? 0.05 : 0.12) * 1.1 + irr(wn) * 0.45); return col; }
        p += d * te; vec3 ng = g; float ink = engraving(i, p, ng); if (ink > 0.5) { vec3 c = dice[i].c[C_INK].rgb; col += thr * (c * irr(toW(i, g)) * mix(0.8, 0.6, sv(i, S_INKMETAL)) + c * sv(i, S_INKGLOW) * 3.0); return col; } col += thr * g_neon;
        if (rough > 0.01) g = normalize(g + rndBall() * rough * 0.45); float c = clamp(dot(d, g), 0.0, 1.0), F = fresnel(c, 1.0 / ior); vec3 o = refract(d, -g, ior);
        if (F < 0.999) col += thr * (1.0 - F) * outside(dice[i].pos.xyz + toW(i, p), toW(i, o), i);
        thr *= F; d = reflect(d, g); p -= g * 1e-4 * R; if (max(thr.r, max(thr.g, thr.b)) < 0.025) return col;
    }
    return col + thr * bodyGuess(i) * irr(vec3(0, 1, 0)) * 0.5;
}
vec3 shadeDie(int i, vec3 wp, vec3 lp, vec3 g, vec3 d, int ch) {
    g_vis = dice[i].c[0].w; g_pos = wp; vec3 gg = g; float ink = engraving(i, lp, gg), rough = sv(i, S_ROUGH); if (ink > 0.5) return inkCol(i, toW(i, gg), d);
    vec3 glow = g_neon; g = ripple(i, lp, g); if (dot(toW(i, g), d) > -0.03) g = gg; gg = g;
    if (rough > 0.01) { g = normalize(g + rndBall() * rough * 0.45); if (dot(toW(i, g), d) > -0.01) g = gg; }
    vec3 n = toW(i, g), r = reflect(d, n); float c = clamp(-dot(n, d), 0.0, 1.0), ir = sv(i, S_IRID); vec3 film = mix(vec3(1), rainbow(c * 1.25 + noise(lp * 0.22).x * 0.8), min(ir * 1.2, 1.0));
    vec3 R = outside(wp + n * 1e-3, r.y < 0.0 && wp.y < 1e-3 ? vec3(r.x, -r.y, r.z) : r, i);
    if (sv(i, S_METAL) > 0.5) { float pt = pattern(i, lp); vec3 m = mix(dice[i].c[C_A].rgb, dice[i].c[C_B].rgb, pt); return glow + dice[i].c[C_B].rgb * pt * sv(i, S_PGLOW) * 3.0 + R * mix(m, vec3(1), pow(1.0 - c, 5.0)) * mix(vec3(1), film * 1.3, ir) + m * irr(n) * 0.12; }
    float ior = sv(i, S_IOR), ds = sv(i, S_DISP); vec3 w = vec3(1); if (ds > 0.01) { w = vec3(ch == 0, ch == 1, ch == 2) * 3.0; ior += float(ch - 1) * ds * 0.09; }
    float F = fresnel(c, ior); vec3 spec = R * mix(vec3(F), film * (F + 0.28 * (1.0 - c * 0.6)), ir); vec3 ld = refract(toL(i, d), g, 1.0 / ior);
    return glow + spec + (1.0 - F) * mix(vec3(1), 1.0 - film * 0.25, ir) * insideDie(i, lp - g * 2e-4, ld, ior) * w;
}
