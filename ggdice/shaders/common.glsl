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
#define C_A 0
#define C_B 1
#define C_GLIT 2
#define C_FOIL 3
#define C_CORE 4
#define C_INK 5
const float PI = 3.14159265, LMH = 9.0;   // the light map covers -LMH..LMH on the table

struct Die { vec4 ax, ay, az, pos, info; vec4 s[6]; vec4 c[6]; };   // axes in world space; info: first face, faces, rounding, first cell
struct Face { vec4 n, c, u, v; };                                   // plane, label center + half size, label right, label up
layout(std430, binding = 0) readonly buffer Scene {
    vec4 cam[4];      // position, right (w: aspect), up (w: tan half fov), forward (w: focus distance)
    vec4 sky[4];      // top, horizon, bottom, backdrop
    vec4 lit[10];     // five soft boxes: direction + half width, color + half height
    vec4 tab[4];      // kind gloss scale -, color a, color b, lens radius exposure bloom -
    ivec4 cnt;        // dice, light boxes, -, -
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
void boxBasis(int k, out vec3 L, out vec3 R, out vec3 U) { L = lit[k * 2].xyz; R = normalize(cross(abs(L.y) > 0.98 ? vec3(0, 0, 1) : vec3(0, 1, 0), L)); U = cross(L, R); }
vec3 skyBase(vec3 d) { return d.y > 0.0 ? mix(sky[1].rgb, sky[0].rgb, sqrt(d.y)) : mix(sky[1].rgb, sky[2].rgb, sqrt(-d.y)); }
vec3 env(vec3 d) {
    vec3 c = skyBase(d);
    for (int k = 0; k < cnt.y; k++) {
        vec3 L, R, U; boxBasis(k, L, R, U); float z = dot(d, L); if (z <= 0.0) continue;
        vec2 q = abs(vec2(dot(d, R), dot(d, U))) / z, s = vec2(lit[k * 2].w, lit[k * 2 + 1].w), e = (s - q) / s;
        if (min(e.x, e.y) <= 0.0) continue; c += lit[k * 2 + 1].rgb * smoothstep(0.0, 0.12, min(e.x, e.y)) * (0.75 + 0.25 * min(e.x, e.y));
    }
    return c;
}
vec3 irr(vec3 n) {   // light arriving on a matte surface, divided by pi
    vec3 c = mix(sky[2].rgb, sky[0].rgb, n.y * 0.5 + 0.5) * 0.6 + sky[1].rgb * 0.4;
    for (int k = 0; k < cnt.y; k++) { float A = 4.0 * lit[k * 2].w * lit[k * 2 + 1].w; c += lit[k * 2 + 1].rgb * (A / (1.0 + 0.6 * A)) * 0.8 / PI * max(0.0, dot(n, lit[k * 2].xyz) * 0.85 + 0.15); }
    return c;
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
// how much of this spot is engraved, and the normal inside the groove
float engraving(int i, vec3 p, inout vec3 g) {
    int a = int(dice[i].info.x), n = int(dice[i].info.y), b = 0; float h1 = -1e9, h2 = -1e9;
    for (int f = 0; f < n; f++) { vec4 q = faces[a + f].n; float h = dot(p, q.xyz) - q.w; if (h > h1) { h2 = h1; h1 = h; b = f; } else h2 = max(h2, h); }
    Face F = faces[a + b]; float ink = 0.0, trim = sv(i, S_TRIM), size = dice[i].pos.w;
    if (trim > 0.01) { float e = (h1 - h2) / size, c = 0.075 + trim * 0.03, w = 0.006 + trim * 0.022; ink = 1.0 - smoothstep(w - 0.004, w + 0.004, abs(e - c)); }
    vec2 uv = vec2(dot(p - F.c.xyz, F.u.xyz), -dot(p - F.c.xyz, F.v.xyz)) / F.c.w; if (max(abs(uv.x), abs(uv.y)) >= 0.985) return ink;
    int cell = int(dice[i].info.w) + b; vec2 o = vec2(cell & 15, cell >> 4), q = (o + uv * 0.5 + 0.5) / 16.0; float e = 1.5 / 4096.0;
    float s = textureLod(atlas, q, 0.0).r; vec2 gr = vec2(textureLod(atlas, q + vec2(e, 0), 0.0).r - s, textureLod(atlas, q + vec2(0, e), 0.0).r - s);
    float in_ = smoothstep(0.485, 0.515, s), wall = in_ * (1.0 - smoothstep(0.5, 0.66, s)); if (wall > 0.0 && dot(gr, gr) > 1e-9) { gr = normalize(gr); g = normalize(g + (F.u.xyz * gr.x - F.v.xyz * gr.y) * wall * 0.9); }
    return max(ink, in_);
}

// ---- the table ----
vec3 tableAlbedo(vec2 p) {
    int k = int(tab[0].x); vec3 a = tab[1].rgb, b = tab[2].rgb; float s = tab[0].z;
    if (k == 0) { float f = noise(vec3(p * 1.7, 0.3)).x * 0.5 + noise(vec3(p * 4.3, 0.7)).y * 0.5, w = noise(vec3(p * 0.06, 0.1)).z; return mix(a, b, clamp(f * 1.5 - 0.35, 0.0, 1.0)) * (0.8 + 0.4 * w); }                                  // felt
    if (k == 1) { float pl = floor(p.y / 2.6), e = abs(fract(p.y / 2.6) - 0.5); vec2 q = p + vec2(pl * 7.3, 0); vec3 w = noise(vec3(q.x * 0.03, q.y * 0.16, pl * 0.37)); float r = fract((q.y + w.x * 5.0 + w.y * 2.0) * 0.9), g = noise(vec3(q.x * 0.12, q.y * 3.1, 0.5)).x; r = smoothstep(0.0, 0.75, r) * (1.0 - smoothstep(0.75, 1.0, r)); return mix(a, b, clamp(r * 0.75 + g * 0.6 - 0.2, 0.0, 1.0)) * (0.85 + 0.3 * w.z) * (1.0 - 0.75 * smoothstep(0.494, 0.499, e)); }   // planks
    if (k == 2) { p = mat2(0.82, 0.57, -0.57, 0.82) * p; vec3 w = noise(vec3(p * 0.021, 0.2)) - 0.5, w2 = noise(vec3(p.yx * 0.13 + w.xy, 0.45)) - 0.5; vec3 v = noise(vec3(p * vec2(0.03, 0.05) + w.xy * 0.4 + w2.xy * 0.07, 0.6 + w.z * 0.2 + p.x * 0.011)); float r = 1.0 - abs(v.x * 2.0 - 1.0), q = 1.0 - abs(v.y * 2.0 - 1.0); return mix(a, b, clamp(pow(r, 22.0) * (0.4 + w2.z) + pow(q, 60.0) * 0.45 + (v.z - 0.4) * 0.4, 0.0, 1.0)); }   // marble
    if (k == 3) return a;                                                                                                                        // lacquer
    vec3 w = noise(vec3(p * 0.4, 0.4)); float l = noise(vec3(p * 1.3 + w.xy * 0.2, 0.8)).x; return mix(a, b, smoothstep(0.42, 0.62, l) * 0.6 + w.z * 0.3);   // leather
}
vec3 fadeOut(vec3 c, vec2 p) { return mix(c, sky[3].rgb, smoothstep(11.0, 34.0, length(p))); }
vec3 tableCol(vec2 p) {
    vec3 L = irr(vec3(0, 1, 0)); vec2 q = p / (2.0 * LMH) + 0.5; float e = max(abs(p.x), abs(p.y)) / LMH; if (e < 1.0) L = mix(textureLod(lightT, q, 0.0).rgb, L, smoothstep(0.8, 1.0, e)); return fadeOut(tableAlbedo(p) * L, p);
}
float schlick(float c, float f0) { return f0 + (1.0 - f0) * pow(clamp(1.0 - c, 0.0, 1.0), 5.0); }
float fresnel(float c, float eta) { float s2 = (1.0 - c * c) / (eta * eta); if (s2 >= 1.0) return 1.0; float t = sqrt(1.0 - s2), a = (c - eta * t) / (c + eta * t), b = (eta * c - t) / (eta * c + t); return 0.5 * (a * a + b * b); }   // eta: far side / near side

// ---- what is inside ----
float pattern(int i, vec3 p) {
    int k = int(sv(i, S_PATTERN) + 0.5); if (k == 0) return 0.0; float R = dice[i].pos.w; vec3 q = p / R + 0.013 * dice[i].info.w; float f = sv(i, S_PSCALE), sw = sv(i, S_SWIRL), c = sv(i, S_CONTRAST), m = 0.0;
    vec3 w = noise(q * f * 0.11 + 0.21) - 0.5; vec3 qq = q * f * 0.16 + w * sw * 0.55;
    if (k == 1) { vec3 v = noise(qq); m = v.x * 0.72 + noise(qq * 2.3 + w * sw * 0.5).y * 0.28; }                                                  // swirl
    else if (k == 2) { vec3 v = noise(qq); m = 1.0 - abs(v.x * 2.0 - 1.0) * 9.0; m = max(m, 0.75 - abs(noise(qq * 1.5 + v * 0.12).y * 2.0 - 1.0) * 14.0); }    // veins
    else if (k == 3) m = 0.5 + (q.y * 0.8 + q.x * 0.35) * 0.55 + w.x * sw * 0.7;                                                                   // fade
    else if (k == 4) m = 0.5 + 0.5 * sin((q.y + q.x * 0.3 + w.y * sw * 1.1) * f * 3.2);                                                             // layers
    else if (k == 5) { vec3 v = noise(qq * 0.8); m = v.x * 0.55 + noise(qq * 1.9 + v * 0.1).y * 0.3 + noise(qq * 4.1).z * 0.15; m = m * 1.25 - 0.17; }  // smoke
    else if (k == 6) { m = noise(q * f * 0.75 + w * sw * 0.1).x * 1.35 - 0.3; }                                                                      // speckle
    else { float a = atan(q.z, q.x) + q.y * sw * 5.0 + w.x * sw * 3.0; m = 0.5 + 0.5 * sin(a * floor(1.0 + f)); }                                   // ribbons
    float e = mix(0.42, 0.02, c); return smoothstep(0.5 - e, 0.5 + e, m);
}
void medium(int i, vec3 p, vec3 d, float len, int steps, inout vec3 thr, inout vec3 col) {
    if (len <= 0.0) return; float N = float(steps), j = rnd(), R = dice[i].pos.w; vec3 A = dice[i].c[C_A].rgb, B = dice[i].c[C_B].rgb; float oa = sv(i, S_OPA_A), ob = sv(i, S_OPA_B), tint = sv(i, S_TINT) * 2.6 / R;
    bool flat_ = sv(i, S_PATTERN) < 0.5; vec3 amb = irr(vec3(0, 1, 0)) * 0.35;
    for (int k = 0; k < steps; k++) {
        float u = (float(k) + j) / N, dt = len * (2.0 * float(k) + 1.0) / (N * N); vec3 q = p + d * (len * u * u); float m = flat_ ? 0.0 : pattern(i, q); vec3 c = mix(A, B, m); float o = mix(oa, ob, m), sig = (o * o * 9.0 + o * o * o * o * o * 40.0) / R;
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
    float s = noise(n * 0.5 + noise(n * 0.4 + 0.3) * 0.5).x; return mix(c * 0.2, c, smoothstep(0.3, 0.7, s)) * 0.3 + env(reflect(wd, normalize(wn + (noise(n * 0.8) - 0.5) * 0.35))) * mix(c, vec3(1), 0.2) * 0.85;   // liquid metal
}
vec3 metalEnv(vec3 d, float r) { return env(normalize(d + rndBall() * r)); }
vec3 inkCol(int i, vec3 n, vec3 d) { vec3 c = dice[i].c[C_INK].rgb, m = metalEnv(reflect(d, n), 0.22) * c * 1.15 + c * irr(n) * 0.35, p = c * irr(n) + env(reflect(d, n)) * 0.03; return mix(p, m, sv(i, S_INKMETAL)) + c * sv(i, S_INKGLOW) * 3.0; }
vec3 bodyGuess(int i) { return mix(dice[i].c[C_A].rgb, dice[i].c[C_B].rgb, sv(i, S_PATTERN) > 0.5 ? 0.4 : 0.0); }

// a cheap look at another die, as seen in a reflection or through this one
vec3 glanceDie(int i, vec3 lp, vec3 g, vec3 d) {
    float ink = engraving(i, lp, g); vec3 n = toW(i, g), c = bodyGuess(i); if (ink > 0.5) return inkCol(i, n, d); float F = schlick(-dot(n, d), 0.05); vec3 r = env(reflect(d, n)); if (sv(i, S_METAL) > 0.5) return r * c;
    float o = max(sv(i, S_OPA_A), sv(i, S_OPA_B)); vec3 thru = env(normalize(refract(d, n, 0.66) + vec3(0, 0.4, 0))); return r * F + (1.0 - F) * mix(thru * c * 0.5 + c * irr(n) * 0.4, c * irr(n), o);
}
vec3 outside(vec3 p, vec3 d, int skip) {
    int id; float t; vec3 lp, g; float tt = d.y < -1e-4 ? max(p.y, 0.0) / -d.y : 1e9; if (hitDice(p, d, skip, id, t, lp, g) && t < tt) return glanceDie(id, lp, g, d);
    if (tt < 1e8) return tableCol(p.xz + d.xz * tt); return env(d);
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
        p += d * te; vec3 ng = g; float ink = engraving(i, p, ng); if (ink > 0.5) { vec3 c = dice[i].c[C_INK].rgb; col += thr * (c * irr(toW(i, g)) * mix(0.8, 0.6, sv(i, S_INKMETAL)) + c * sv(i, S_INKGLOW) * 3.0); return col; }
        if (rough > 0.01) g = normalize(g + rndBall() * rough * 0.45); float c = clamp(dot(d, g), 0.0, 1.0), F = fresnel(c, 1.0 / ior); vec3 o = refract(d, -g, ior);
        if (F < 0.999) col += thr * (1.0 - F) * outside(dice[i].pos.xyz + toW(i, p), toW(i, o), i);
        thr *= F; d = reflect(d, g); p -= g * 1e-4 * R; if (max(thr.r, max(thr.g, thr.b)) < 0.025) return col;
    }
    return col + thr * bodyGuess(i) * irr(vec3(0, 1, 0)) * 0.5;
}
vec3 shadeDie(int i, vec3 wp, vec3 lp, vec3 g, vec3 d, int ch) {
    vec3 gg = g; float ink = engraving(i, lp, gg), rough = sv(i, S_ROUGH); if (ink > 0.5) return inkCol(i, toW(i, gg), d);
    if (rough > 0.01) { g = normalize(g + rndBall() * rough * 0.45); if (dot(toW(i, g), d) > -0.01) g = gg; }
    vec3 n = toW(i, g), r = reflect(d, n); float c = clamp(-dot(n, d), 0.0, 1.0), ir = sv(i, S_IRID); vec3 film = mix(vec3(1), rainbow(c * 1.25 + noise(lp * 0.22).x * 0.8), min(ir * 1.2, 1.0));
    vec3 R = outside(wp + n * 1e-3, r.y < 0.0 && wp.y < 1e-3 ? vec3(r.x, -r.y, r.z) : r, i);
    if (sv(i, S_METAL) > 0.5) { vec3 m = mix(dice[i].c[C_A].rgb, dice[i].c[C_B].rgb, pattern(i, lp)); return R * mix(m, vec3(1), pow(1.0 - c, 5.0)) * mix(vec3(1), film * 1.3, ir) + m * irr(n) * 0.12; }
    float ior = sv(i, S_IOR), ds = sv(i, S_DISP); vec3 w = vec3(1); if (ds > 0.01) { w = vec3(ch == 0, ch == 1, ch == 2) * 3.0; ior += float(ch - 1) * ds * 0.09; }
    float F = fresnel(c, ior); vec3 spec = R * mix(vec3(F), film * (F + 0.28 * (1.0 - c * 0.6)), ir); vec3 ld = refract(toL(i, d), g, 1.0 / ior);
    return spec + (1.0 - F) * mix(vec3(1), 1.0 - film * 0.25, ir) * insideDie(i, lp - g * 2e-4, ld, ior) * w;
}
