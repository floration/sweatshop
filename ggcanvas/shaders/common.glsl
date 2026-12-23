// common.glsl - shared by every compute pass.
// Units: every thickness is in micrometres (um), stresses are Pa, viscosity Pa.s, time in seconds.
// Lengths on the surface: one unit is 0.2 mm. The grid has Z cells to a unit, from 0.4 (0.5 mm cells) to 20 (0.01 mm cells).
// Everything with a real size is worked out in units, so paint behaves alike on every grid and a fine one only adds detail.
const float PI = 3.14159265;
#define Z g.scr.w
#define ZI max(1, int(round(g.scr.w)))
#define CELL_UM (200.0 / g.scr.w)
#define BS int(g.grid.x)
#define BH (int(g.grid.x) / 2)
#define TC int(g.grid.y)
#define USED(k) (((g.use.x >> (k)) & 1) != 0)
// Pigments come in groups of 4. The first 4 groups live in the main image, the others in a second one that is only made once a
// painting uses any of them: groups 4 to 7 are ordinary colors, 8 metals and pearl, 9 the ones that glow. Every pass exists for
// 4, 8 and 10 groups, so nobody pays for tubes that stay closed.
layout(constant_id = 0) const int NG = 4;
// 0: a plain painting. 1: older coats are remembered as they get buried. 2: masks, wax, salt, varnish and so on are in play.
layout(constant_id = 1) const int TECH = 0;
// 1: stiff paint that was covered while still wet is remembered for what it is, so that a firm tool can dig it up again.
layout(constant_id = 2) const int UND = 0;
const int NPIG = 40, STAT0 = 64; // stat: brush totals first, then a flag word for each tile

layout(std140, binding = 0) uniform Glob {
    vec4 K[80];      // absorption per um of pigment, 8 wavelength bands, two vec4 per pigment
    vec4 pg[40];     // scattering strength, refractive index, Stokes settling speed um/s, staining
    vec4 drier[10];  // how much each pigment speeds up (or slows) the curing of oil
    vec4 dens[10];   // density of each pigment, g/cm3
    vec4 W[6];       // 8 bands -> linear sRGB under the chosen lamp
    vec4 sup[4];     // per region: capacity um, soak rate, pin height, relief | kind, pitch, oil soak, wick speed
    vec4 supR[4];    // bare support reflectance, 8 bands per region
    ivec4 reg[2];    // region rectangles: 0 canvas, 1 palette
    vec4 sim;        // sin tilt, cos tilt, time, frame
    vec4 loadP[10];  // one um of the paint now being dipped into
    vec4 loadF0, loadF1;
    vec4 br0;        // radius in cells, aspect, stiffness, bristle size
    vec4 br1;        // bristle contrast, tip capacity, belly capacity, film thickness
    vec4 br2;        // load, scoop, mixing, thinner kind (0 water, 1 turpentine)
    vec4 cv;         // canvas on screen: scale, x, y, 1 to leave out the smooth close-up
    vec4 pv;         // palette on screen
    vec4 light;      // direction to the lamp, specular strength
    vec4 scr;        // width, height, dampness overlay, cells per unit
    vec4 grid;       // in cells: side of the brush patch, side of a work tile, width and height of the whole image
    ivec4 use;       // which groups of 4 pigments were ever used (one bit each), tiles in a row, picture has mips, chunks in a row
    vec4 tl;         // gravity along x, along y and into the sheet (1 in all), ultraviolet in the lamp
    vec4 ex;         // 1 when the canvas is a marbling bath, how much the paint is heaped on (impasto)
    vec4 lt[12];     // up to 4 lights, three each: where it is (or the way to it) and its kind | color, radius | what it points at, cosine of its cone, strength at 1 unit
    vec4 rm;         // light from the room itself, how many lights are on
    vec4 fr[4];      // the stretcher (frame.glsl), in units: on, knots across, down, what holds it | round edge, depth, folds, corner | staples apart, how much they draw, arrangement, painted sides + 2 staples | the brush pushing in: where, how deep, how wide
} g;

int region(ivec2 p) {
    for (int i = 0; i < 2; i++) if (p.x >= g.reg[i].x && p.y >= g.reg[i].y && p.x < g.reg[i].z && p.y < g.reg[i].w) return i;
    return -1;
}

uint pcg(uint v) { uint s = v * 747796405u + 2891336453u; uint w = ((s >> ((s >> 28u) + 4u)) ^ s) * 277803737u; return (w >> 22u) ^ w; }
float hash2(ivec2 p) { return float(pcg(uint(p.x) + pcg(uint(p.y)))) / 4294967295.0; }
float hash3(ivec2 p, uint s) { return float(pcg(uint(p.x) + pcg(uint(p.y) + pcg(s)))) / 4294967295.0; }
float vnoise(vec2 p) {
    ivec2 i = ivec2(floor(p)); vec2 f = fract(p); f = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash2(i), hash2(i + ivec2(1, 0)), f.x), mix(hash2(i + ivec2(0, 1)), hash2(i + ivec2(1, 1)), f.x), f.y);
}
float fbm(vec2 p) { return vnoise(p) * 0.5 + vnoise(p * 2.03 + 7.1) * 0.27 + vnoise(p * 4.1 + 3.7) * 0.15 + vnoise(p * 8.3 + 1.3) * 0.08; }

#ifdef COMPUTE
layout(binding = 1, rgba16f) uniform image2DArray C;
layout(binding = 2, rgba16f) uniform image2DArray B;
layout(binding = 3, rgba16f) uniform image2D SURF;
layout(binding = 4, rgba16f) uniform image2D HGT;
layout(std430, binding = 5) readonly buffer TL { uint tiles[]; };
layout(std430, binding = 6) buffer ST { uint stat[]; };
layout(binding = 12, rgba16f) uniform image2DArray X; // pigment groups 4 to 7: wet in layers 0-3, dry in 4-7. Groups 8, 9: wet in 8-9, dry in 10-11
layout(binding = 13, rgba16f) uniform image2DArray Q; // what the special techniques need, see below
layout(binding = 14, rgba16f) uniform image2D SCR;    // one layer of room to copy into
layout(binding = 28, rgba16f) uniform image2DArray U;   // the wet coat under the surface, see below
layout(push_constant) uniform PC{ vec4 a; vec4 b; ivec4 i; ivec4 j; } pc;

// Layers of the canvas image
const int L_P = 0;     // wet pigment, 16 channels
const int L_F0 = 4;    // wet: water, turpentine, drying oil, polymer
const int L_F1 = 5;    // wet: gum, oxidation * oil, pigment total, pouring medium with a little silicone (counts for no height)
const int L_D = 6;     // dry but still water-soluble pigment, 16 channels
const int L_DF = 10;   // gum in that deposit, water soaked into the support, oil soaked into it, deposit pigment total
const int L_BASE = 11; // height, sealed 0..1, fatness 0..1, porosity 0..1
const int L_R = 12;    // reflectance of everything already cured, 8 bands
// Layers of the technique image
const int Q_M = 0;     // on top of the surface: tape or stencil um (a stencil is over 200), masking fluid um, wax rubbed on um, salt grain
const int Q_A = 1;     // in the wet film: alcohol, brine, heat 0..1, encaustic wax um
const int Q_E = 2;     // cured: glow under ultraviolet (rgb), share of metal showing
const int Q_V = 3;     // varnish um, how matte it is, pearl showing, graphite burnish
const int Q_T = 4;     // height at which the last coat began, and the one before it (0: none)
const int Q_H = 5;     // reflectance of the coat under this one (2 layers), and of the one under that (2 more)
const int Q_O = 9;     // what lies on a mask, 4 broad bands
// Layers of the image under the surface. The base already counts this paint in its height and color; here is what it is made of, and the
// ground as it was before. Pigment groups 0 to 3 come first, groups 4 to 9 last.
const int U_F0 = 4, U_F1 = 5, U_BASE = 6, U_R = 7, U_E = 9; const int NUND = 16;

vec4 cl(ivec2 p, int l) { return imageLoad(C, ivec3(p, l)); }
// Cards may cut half floats off instead of rounding them, and a thousand cuts drain a painting. So every write is rounded here,
// up or down at random in proportion to what is left over: on average nothing is lost, and unchanged values stay exact.
uint rng = 1u;
void seed(ivec2 p, int s) { rng = pcg(uint(p.x) + pcg(uint(p.y) + pcg(uint(s)))); }
vec4 half4(vec4 v) {
    v = max(v, vec4(0)); vec4 q = uintBitsToFloat(((floatBitsToUint(max(v, vec4(6.2e-5))) >> 23u) - 10u) << 23u);
    rng = pcg(rng); return floor(v / q + (vec4((uvec4(rng) >> uvec4(0u, 8u, 16u, 24u)) & 255u) + 0.5) / 256.0) * q;
}
void cs(ivec2 p, int l, vec4 v) { imageStore(C, ivec3(p, l), half4(v)); }
void bs(ivec2 c, int l, vec4 v) { imageStore(B, ivec3(c, l), half4(v)); }
// pigment group k, wherever it is kept: wet and dry on the canvas, and in the brush (o: 0 tip, 6 belly, 12 and 18 scratch)
int xw(int k) { return k < 8 ? k - 4 : k; }
int xd(int k) { return k < 8 ? k : k + 2; }
vec4 wl(ivec2 p, int k) { return k < 4 ? cl(p, k) : imageLoad(X, ivec3(p, xw(k))); }
void ws(ivec2 p, int k, vec4 v) { if (k < 4) cs(p, k, v); else imageStore(X, ivec3(p, xw(k)), half4(v)); }
vec4 dl(ivec2 p, int k) { return k < 4 ? cl(p, L_D + k) : imageLoad(X, ivec3(p, xd(k))); }
void ds(ivec2 p, int k, vec4 v) { if (k < 4) cs(p, L_D + k, v); else imageStore(X, ivec3(p, xd(k)), half4(v)); }
int bk(int o, int k) { return k < 4 ? o + k : k < 8 ? 20 + o / 6 * 4 + k : 32 + o / 6 * 2 + k; }
vec4 ql(ivec2 p, int l) { return imageLoad(Q, ivec3(p, l)); }
void qs(ivec2 p, int l, vec4 v) { imageStore(Q, ivec3(p, l), half4(v)); }
int uk(int k) { return k < 4 ? k : k + 6; }
vec4 ul(ivec2 p, int l) { return imageLoad(U, ivec3(p, l)); }
void us(ivec2 p, int l, vec4 v) { imageStore(U, ivec3(p, l), half4(v)); }
vec4 stains(int k) { return vec4(g.pg[k * 4].w, g.pg[k * 4 + 1].w, g.pg[k * 4 + 2].w, g.pg[k * 4 + 3].w); }

// Half floats lose tiny changes, so a change below one step is applied as one whole step, at random, equally often.
float sto(float v, float d, float r) {
    if (d <= 0.0 || v <= 0.0) return 0.0;
    float q = exp2(floor(log2(max(v, 1e-4))) - 10.0);
    return min(v, d < q ? (r * q < d ? q : 0.0) : d);
}

float sum4(vec4 v) { return v.x + v.y + v.z + v.w; }
float wetH(vec4 a, vec4 b) { return sum4(a) + b.x + b.z; }

// Rheology of a paint from what is in it. mu: viscosity; tau: yield stress, the push needed before it moves at all.
void rheo(vec4 a, vec4 b, out float mu, out float tau) {
    float h = wetH(a, b) + 1e-4, liq = max(h - b.z, 1e-4), phi = b.z / h;
    float l = (a.x * log(0.001) + a.y * log(0.0015) + a.z * log(0.05) + a.w * log(6.0) + b.x * log(2.0)) / liq;
    float crowd = max(1.0 - phi / 0.62, 0.06);
    float ox = a.z > 0.01 ? clamp(b.y / a.z, 0.0, 1.0) : 0.0, pf = a.w / h;
    mu = exp(l) * pow(crowd, -1.55) * exp(ox * 8.0);
    // Beads of polymer in water crowd each other and hold still. Dissolved in solvent, as in spray enamel, the same polymer just runs.
    float solved = a.y / (a.x + a.y + 1e-4) * min(a.y / (h * 0.15), 1.0);
    tau = 900.0 * phi * phi * phi / crowd * (1.0 - 0.7 * solved * min(pf * 8.0, 1.0)) + 70.0 * pow(pf / 0.35, 3.0) * (1.0 - solved) + ox * ox * 400.0;
    // pouring medium is there to make paint level: it takes away the yield stress
    if (b.w > 0.0) { float sil = min(b.w / h, 0.02) / 0.02; tau *= exp(-7.0 * sil); mu = mix(mu, min(mu, 0.12), sil); }
}

// Refractive index of what sits between the pigment grains. Too little binder leaves air voids: chalky, matte, lighter.
float medium(vec4 a, float gum, float ps, out float voids) {
    float liq = sum4(a) + gum, vd = max(0.0, ps / 0.52 - ps - liq), t = liq + vd + 1e-5;
    voids = vd / t;
    return (a.x * 1.33 + a.y * 1.47 + a.z * 1.48 + a.w * 1.49 + gum * 1.47 + vd + 1e-5) / t;
}

const vec4 LAM0 = vec4(1.146, 1.098, 1.055, 1.018), LAM1 = vec4(0.983, 0.953, 0.924, 0.899);
void addKS(vec4 p, int o, float nm, inout vec4 k0, inout vec4 k1, inout float sc) {
    for (int c = 0; c < 4; c++) {
        float v = p[c]; if (v <= 0.0) continue; int i = o + c;
        k0 += v * g.K[i * 2]; k1 += v * g.K[i * 2 + 1];
        float m = g.pg[i].y / nm; m *= m; float L = (m - 1.0) / (m + 2.0);
        sc += v * g.pg[i].x * (L * L + 0.004);
    }
}
// Kubelka-Munk: reflectance of a layer (total absorption K, total scattering S) over a background Rg
vec4 km(vec4 K, vec4 S, vec4 Rg) {
    vec4 q = sqrt(K * (K + 2.0 * S));
    vec4 c = mix(q / tanh(clamp(q, vec4(1e-3), vec4(12.0))), vec4(1.0), lessThan(q, vec4(1e-3)));
    return clamp((S - Rg * (S + K) + Rg * c) / (S + K - Rg * S + c), 0.0, 1.0);
}
float LTR = 1.0; // how much light the last layer let through
void layer(vec4 p[NG], vec4 a, float gum, float ps, inout vec4 r0, inout vec4 r1, out float voids) {
    vec4 k0 = vec4(0), k1 = vec4(0); float sc = 0.0, nm = medium(a, gum, ps, voids);
    for (int i = 0; i < NG; i++) addKS(p[i], i * 4, nm, k0, k1, sc);
    // linseed oil is slightly yellow; a wet acrylic emulsion is milky and clears as it dries
    k0 += a.z * vec4(0.0012, 0.0005, 0.0001, 0.0);
    sc += a.w * 0.03 * a.x / (sum4(a) + ps + 1e-3);
    if (TECH > 0) { float kk = 0.125 * (sum4(k0) + sum4(k1)); LTR = exp(-sqrt(kk * (kk + 2.0 * sc))) / (1.0 + 0.5 * sc); }
    r0 = km(k0, sc * LAM0, r0); r1 = km(k1, sc * LAM1, r1);
}
// Metal flakes, pearl and glowing pigments: a film hides what shone under it and adds its own. e: glow rgb, metal showing.
void glow(vec4 p[NG], inout vec4 e, inout float pearl) {
    e *= LTR; pearl *= LTR; if (NG <= 8) return; int k = 8; vec4 m = p[min(k, NG - 1)], f = 1.0 - exp(-p[min(k + 1, NG - 1)] / 3.0);
    e.w = max(e.w, 1.0 - exp(-(m.x + m.y + m.z) / 1.3)); pearl = max(pearl, 1.0 - exp(-m.w / 3.0));
    e.rgb = max(e.rgb, f.x * vec3(1.0, 0.10, 0.32) + f.y * vec3(0.55, 1.0, 0.06) + f.z * vec3(0.07, 0.30, 1.0) + f.w * vec3(0.12, 1.0, 0.40));
}
float supportH(vec2 p, float kind, float pitch, float relief);
float supTone(vec2 p, float kind, float pitch);
float bareH(ivec2 p, int r) { return 400.0 + supportH((vec2(p - g.reg[r].xy) + 0.5) / Z, g.sup[r * 2 + 1].x, g.sup[r * 2 + 1].y, g.sup[r * 2].w); }
// The untouched support. Most of a big canvas has no memory behind it: reads there give 0, and as a real surface always stands
// about 400 um high, a height of 0 means bare canvas that looks like this.
void bare(ivec2 p, int r, out vec4 base, out vec4 r0, out vec4 r1) {
    float t = supTone(vec2(p) / Z, g.sup[r * 2 + 1].x, g.sup[r * 2 + 1].y);
    base = vec4(max(bareH(p, r), 1.0), 0, 0, r == 1 ? 0.15 : 0.75); r0 = min(g.supR[r * 2] * t, vec4(0.97)); r1 = min(g.supR[r * 2 + 1] * t, vec4(0.97));
}
// The coat under the surface counts as set from now on. It is part of the ground already, so there is only its make-up to forget.
void setUnder(ivec2 p) {
    if (UND == 0) return; if (wetH(ul(p, U_F0), ul(p, U_F1)) <= 0.0) return;
    for (int i = 0; i < NG; i++) imageStore(U, ivec3(p, uk(i)), vec4(0)); for (int l = U_F0; l <= U_E; l++) imageStore(U, ivec3(p, l), vec4(0));
}
// Turns a finished film into part of the permanent surface. Its colour is folded into the reflectance underneath.
void fold(ivec2 p, inout vec4 base, inout vec4 r0, inout vec4 r1, inout vec4 pg[NG], vec4 a, float gum, float ps, float crack) {
    float h = sum4(a) + gum + ps; if (h < 1e-4) return;
    if (TECH > 0 && h > 3.0) {
        // a new coat over one of some thickness: remember the old one, for sandpaper
        vec4 t = ql(p, Q_T); if (base.x - (t.x > 0.0 ? t.x : bareH(p, region(p))) > 10.0) { qs(p, Q_H + 2, ql(p, Q_H)); qs(p, Q_H + 3, ql(p, Q_H + 1)); qs(p, Q_H, r0); qs(p, Q_H + 1, r1); t.y = t.x; t.x = base.x; qs(p, Q_T, t); }
    }
    float voids; vec4 o0 = r0, o1 = r1; layer(pg, a, gum, ps, r0, r1, voids);
    if (TECH > 1) { vec4 e = ql(p, Q_E), v = ql(p, Q_V), m = ql(p, Q_M); glow(pg, e, v.z); float c = 1.0 - exp(-h / 4.0); base.x += v.x * step(1.0, h); v.x *= 1.0 - step(1.0, h); v.w *= 1.0 - c; m.z *= 1.0 - c; qs(p, Q_E, e); qs(p, Q_V, v); qs(p, Q_M, m); }
    r0 = mix(r0, o0 * 0.6, crack); r1 = mix(r1, o1 * 0.6, crack);
    float cover = 1.0 - exp(-h / 6.0), film = smoothstep(1.0, 12.0, a.z + a.w + gum);
    base.x += (h + max(0.0, ps / 0.52 - h)) * (1.0 - crack);
    base.y = 1.0 - (1.0 - base.y) * exp(-(a.w + a.z) / 7.0 - gum / 60.0);
    base.z = mix(base.z, clamp(a.z / h, 0.0, 1.0), cover);
    base.w = mix(base.w, max(clamp(voids * 1.6, 0.0, 1.0), 1.0 - film), cover);
    for (int i = 0; i < NG; i++) pg[i] = vec4(0);
}
void cure(ivec2 p, inout vec4 base, inout vec4 r0, inout vec4 r1, inout vec4 pg[NG], vec4 a, float gum, float ps, float crack) { if (sum4(a) + gum + ps < 1e-4) return; setUnder(p); fold(p, base, r0, r1, pg, a, gum, ps, crack); }
// A stiff coat disappears under another one while both are wet. It becomes part of the ground, and is remembered as wet paint. A cell
// has room for one such coat, so when it happens again the two are remembered as one, mixed.
void bury(ivec2 p, inout vec4 base, inout vec4 r0, inout vec4 r1, inout vec4 pg[NG], vec4 a, vec4 b) {
    if (UND > 0) {
        vec4 ua = ul(p, U_F0), ub = ul(p, U_F1); if (wetH(ua, ub) <= 0.0) { us(p, U_BASE, base); us(p, U_R, r0); us(p, U_R + 1, r1); if (TECH > 1) us(p, U_E, ql(p, Q_E)); }
        for (int i = 0; i < NG; i++) if (USED(i) && sum4(pg[i]) > 0.0) us(p, uk(i), ul(p, uk(i)) + pg[i]); us(p, U_F0, ua + a); us(p, U_F1, ub + b);
    }
    fold(p, base, r0, r1, pg, a, b.x, b.z, 0.0);
}
// The other way round: a share f of that coat is lifted back into the wet film. What stays is laid on the old ground anew.
bool dig(ivec2 p, float f) {
    if (UND == 0 || f <= 0.0) return false; vec4 ua = ul(p, U_F0), ub = ul(p, U_F1); float h = wetH(ua, ub); if (h <= 0.0) return false; if (h * (1.0 - f) < 4.0) f = 1.0;
    vec4 K[NG]; for (int i = 0; i < NG; i++) { K[i] = vec4(0); if (!USED(i)) continue; vec4 v = ul(p, uk(i)), m = v * f; if (sum4(v) <= 0.0) continue; K[i] = v - m; ws(p, i, wl(p, i) + m); us(p, uk(i), K[i]); }
    cs(p, L_F0, cl(p, L_F0) + ua * f); cs(p, L_F1, cl(p, L_F1) + ub * f); ua *= 1.0 - f; ub *= 1.0 - f; vec4 base = ul(p, U_BASE), r0 = ul(p, U_R), r1 = ul(p, U_R + 1);
    if (TECH > 0) { vec4 t = ql(p, Q_T); for (int n = 0; n < 2 && t.x > base.x + 2.0; n++) { t.x = t.y; t.y = 0.0; qs(p, Q_H, ql(p, Q_H + 2)); qs(p, Q_H + 1, ql(p, Q_H + 3)); qs(p, Q_T, t); } } if (TECH > 1) qs(p, Q_E, ul(p, U_E));
    if (f < 1.0) { us(p, U_F0, ua); us(p, U_F1, ub); fold(p, base, r0, r1, K, ua, ub.x, ub.z, 0.0); } else for (int l = U_F0; l <= U_E; l++) imageStore(U, ivec3(p, l), vec4(0));
    cs(p, L_BASE, base); cs(p, L_R, r0); cs(p, L_R + 1, r1); return true;
}
bool covered(vec4 m) { return m.x + m.y > 0.0; }
// Paint that lands on tape, a stencil or masking fluid. Only its look is kept: it leaves together with the mask.
void onMask(ivec2 p, vec4 pg[NG], vec4 a, vec4 b) { vec4 o = ql(p, Q_O), r0 = o.xxyy, r1 = o.zzww; float voids; layer(pg, a, b.x, b.z, r0, r1, voids); qs(p, Q_O, 0.5 * vec4(r0.x + r0.y, r0.z + r0.w, r1.x + r1.y, r1.z + r1.w)); }
#endif

// Single fibres of about 0.04 mm lying across each other, for grids fine enough to show them. Mean about zero.
float fibres(vec2 p) {
    float m = 0.0; for (int i = 0; i < 3; i++) { float t = 0.5 + float(i) * 1.1, bend = vnoise(p * 0.12 + float(i) * 9.0) * 2.0; vec2 q = vec2(cos(t) * p.x + sin(t) * p.y, cos(t) * p.y - sin(t) * p.x); m = max(m, 1.0 - 2.6 * abs(vnoise(vec2(q.x * 0.16, q.y * 2.3 + bend) + float(i) * 17.0) * 2.0 - 1.0)); }
    return m - 0.45;
}
// Bits of fibre and bark in paper pulp and raw cloth, short ones and long ones. Below 0 dark, above 0 light.
float flecks(vec2 p) {
    const float w = max(0.24, 0.5 / Z); float m = 0.0;
    for (int n = 0; n < 18; n++) {
        const float size = n < 9 ? 4.5 : 12.0; const int i = n % 3 - 1, j = n / 3 % 3 - 1; const ivec2 c = ivec2(floor(p / size)) + (n < 9 ? 0 : 5000);
        const ivec2 q = c + ivec2(i, j); const float way = hash2(q + 311) * 2.0 * PI, l = size * (0.08 + 0.38 * hash2(q + 523)); const vec2 d = p - (vec2(q - (n < 9 ? 0 : 5000)) + vec2(hash2(q), hash2(q + 157))) * size;
        const float u = cos(way) * d.x + sin(way) * d.y, v = cos(way) * d.y - sin(way) * d.x + 0.25 * u * u / size, a = (1.0 - smoothstep(l * 0.7, l + 0.3, abs(u))) * (1.0 - smoothstep(w * 0.5, w * 1.5, abs(v))) * min(1.0, 0.24 / w + 0.2);
        m += a * (hash2(q + 777) < 0.6 ? -1.0 : 0.6);
    }
    return clamp(m, -1.0, 1.0);
}
// How much lighter or darker than its average color a bare support is at p (in units). The part of kind behind the point is how flecked it is.
float supTone(vec2 p, float kind, float pitch) {
    const float k = floor(kind + 0.01), f = kind - k; float t = 1.0 + (vnoise(p * 0.45) - 0.5) * (k == 0.0 || k == 3.0 ? 0.06 : 0.02);
    if (f > 0.02) t *= 1.0 + f * (1.25 * flecks(p) + 0.7 * (vnoise(p * 0.07 + 7.0) - 0.5));
    if (k == 5.0) t *= 1.0 + 0.055 * cos(2.0 * PI * p.x / pitch);
    if (k == 6.0) t *= 1.0 + 0.22 * (vnoise(p * 1.9 + 3.0) - 0.5);
    if (k == 7.0) { const float ring = vnoise(vec2(p.x * 0.0035, p.y * 0.05) + 11.0) * 16.0 + p.y * 0.05; t *= 1.03 - 0.16 * pow(0.5 + 0.5 * sin(ring), 3.0) - 0.16 * smoothstep(0.66, 0.86, vnoise(vec2(p.x * 0.05, p.y * 1.5) + 60.0)); }
    return t;
}
// Relief of a bare support in um at p (in units), mean about zero. kind: 0 plain weave, 1 paper, 2 smooth, 3 long-fibre paper, 4 laid paper
// with the lines of its mould, 5 corrugated cardboard, 6 fine grit glued on, 7 wood
float supportH(vec2 p, float kind, float pitch, float relief) {
    if (kind < 0.5) {
        vec2 u = p / pitch; u.x += (fbm(vec2(u.x * 0.6, u.y * 0.07)) - 0.5) * 0.9; u.y += (fbm(vec2(u.x * 0.07, u.y * 0.6) + 31.0) - 0.5) * 0.9;
        vec2 f = fract(u) * 2.0 - 1.0; ivec2 c = ivec2(floor(u)); float s = ((c.x + c.y) & 1) == 0 ? 1.0 : -1.0;
        // threads of a coarse cloth lie apart, with holes between them
        const float open = pitch > 6.0 ? 1.0 + 0.05 * pitch : 0.9; float warp = sqrt(max(1.0 - f.x * f.x * open, 0.0)) + 0.5 * s * cos(f.y * PI * 0.5), weft = sqrt(max(1.0 - f.y * f.y * open, 0.0)) - 0.5 * s * cos(f.x * PI * 0.5);
        if (pitch > 6.0) { if (f.x * f.x * open > 1.0) warp = 0.1; if (f.y * f.y * open > 1.0) weft = 0.1; }
        float th = 0.8 + 0.4 * hash2(ivec2(warp > weft ? c.x : c.y + 977, warp > weft ? 3 : 5));
        // the fine grid can show the twisted strands each thread is spun from
        float strand = 0.0; if (Z > 1.5) { vec2 g2 = warp > weft ? f : f.yx; float k = hash2(ivec2(warp > weft ? c.x : c.y + 977, 9)); strand = 0.09 * sin((g2.x * 1.1 + g2.y) * PI * 1.5 + k * 6.28) * (1.0 - g2.x * g2.x);
            if (Z > 3.5) strand += 0.13 * (vnoise(vec2((g2.x * 1.1 + g2.y) * 6.0 + k * 90.0, (g2.y - g2.x) * 0.9 + 40.0 * hash2(c))) - 0.5) * (1.0 - g2.x * g2.x); }
        return (max(warp, weft) - 1.12 + strand) * relief * 1.3 * th;
    }
    if (kind < 1.5) { float n = fbm(p / pitch), m = fbm(p / pitch * 0.45 + 50.0), fuzz = Z > 1.5 ? (vnoise(p * vec2(1.7, 1.3) + 21.0) - 0.5) * 0.03 : 0.0; if (Z > 3.5) fuzz += 0.035 * fibres(p); return ((1.0 - abs(n * 2.0 - 0.95) * 1.6) * 0.7 + m * 0.6 - 0.72 + fuzz) * relief * 2.0; }
    if (kind < 2.5) return (fbm(p / pitch) - 0.45) * relief * 2.0;
    if (kind > 3.5) {
        // the noise is asked for in one place only, as this ends up in every shader
        const float n = vnoise(kind < 4.5 ? p * vec2(0.012, 0.03) : kind < 5.5 ? p * 0.02 : kind < 6.5 ? p * 1.1 + 5.0 : vec2(p.x * 0.05, p.y * 1.5) + 60.0), felt = fbm(kind > 5.5 && kind < 6.5 ? p * 0.9 + 40.0 : p / 5.0) - 0.47;
        if (kind < 4.5) {
            const float line = cos(2.0 * PI * (p.y + (n - 0.5) * 1.4) / pitch) * smoothstep(1.6, 3.2, pitch * Z), d = abs(mod(p.x, 125.0) - 62.5);
            return (0.30 * line - (pitch > 4.0 ? 0.35 * exp(-d * d / 1.8) : 0.0) + 0.7 * felt) * relief * 2.0;
        }
        if (kind < 5.5) return (0.5 * cos(2.0 * PI * p.x / pitch + (n - 0.5) * 0.8) + 0.55 * felt) * relief;
        if (kind < 6.5) return (0.6 * (n - 0.5) + 0.6 * felt) * relief * 2.4;
        return (0.35 * felt - 0.8 * smoothstep(0.66, 0.86, n) + 0.08) * relief;
    }
    float a = vnoise(vec2(p.x * 0.05 + p.y * 0.4, p.y * 0.05 - p.x * 0.02)), b = vnoise(vec2(p.x * 0.35 - p.y * 0.2, p.y * 0.06 + p.x * 0.05) + 40.0);
    return (max(a, b) - 0.6 + (Z > 3.5 ? 0.08 * fibres(p) : 0.0)) * relief * 2.0;
}
