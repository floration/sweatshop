// What light does in a stone, shared by the traced picture (trace.frag) and by the light the stone throws around it (photon.vert).
struct Gem { vec4 r0, r1, r2, ab, info, ex, fx, c2, gl, sell, b0, b1, b2; };   // see gem.frag; sell: Sellmeier strength and resonance, sign of the index, reach. b0..b2: absorption bands (center, width, strength)
layout(std430, set = 0, binding = 2) readonly buffer GB { Gem g[]; };
layout(std430, set = 0, binding = 3) readonly buffer PB { vec4 pl[]; };
#include "pocket.glsl"
#include "stone.glsl"
#ifndef SPLITS   // trace.frag may say that this stone has none of these, and then the compiler drops them
#define ROUNDED true
#define SPLITS true
#define POCKETS true
#define COATS true
#define GROOVES true
#endif
const int FX_ZONES = 2, FX_PLEO = 3, FX_OPAL = 4, FX_SHEEN = 5, FX_NEEDLES = 6, FX_HAZE = 7, FX_METAL = 8, FX_SOLID = 9;
const float PI = 3.14159265;
Gem q; int mode, cnt, base; float lam; vec3 bw;   // bw: how much of red, green and blue this wavelength belongs to
void loadStone(int i) { q = g[i]; mode = int(u.misc.w + .5); cnt = int(q.info.x); base = int(q.info.y); }
void loadStone() { loadStone(0); }
uint rs; float rnd() { rs = rs * 747796405u + 2891336453u; uint w = ((rs >> ((rs >> 28u) + 4u)) ^ rs) * 277803737u; w = (w >> 22u) ^ w; return float(w >> 8u) / 16777216.; }
void seed(uint x) { rs = (x ^ 61u) ^ (x >> 16u); rs *= 9u; rs ^= rs >> 4u; rs *= 0x27d4eb2du; rs ^= rs >> 15u; }
float bell(float x, float m, float s) { x = (x - m) / s; return exp(-.5 * x * x); }
float bell2(float x, float m, float a, float b) { return bell(x, m, x < m ? a : b); }
vec3 cmf(float l) { return vec3(1.056 * bell2(l, 599.8, 37.9, 31.0) + .362 * bell2(l, 442.0, 16.0, 26.7) - .065 * bell2(l, 501.1, 20.4, 26.2), .821 * bell2(l, 568.8, 46.9, 40.5) + .286 * bell2(l, 530.9, 16.3, 31.1), 1.217 * bell2(l, 437.0, 11.8, 36.0) + .681 * bell2(l, 459.0, 26.0, 13.8)); }   // the eye, 1931 observer
const mat3 SCREEN = mat3(3.2406, -.9689, .0557, -1.5372, 1.8758, -.2040, -.4986, .0415, 1.0570); const vec3 WHITE = vec3(1.2048, .9484, .9087);
vec3 toRGB(vec3 xyz) { return SCREEN * xyz / WHITE; }
void setLam(float l) { lam = l; float bl = 1. / (1. + exp((lam - 492.) / 9.)), rd = 1. / (1. + exp((583. - lam) / 9.)); bw = vec3(rd, max(1. - rd - bl, 0.), bl); }
float pickLam(float uu) { setLam(538. - atanh(.85691062 - 1.82750197 * uu) * 138.888889); float ch = cosh(.0072 * (lam - 538.)); return .0039398042 / (ch * ch); }   // more rays where the eye sees more; returns how likely this one was
float planck(float T) { const float c = 1.4388e7; return pow(560. / lam, 5.) * (exp(c / (560. * T)) - 1.) / (exp(c / (lam * T)) - 1.); }   // a glowing body, 1 at 560 nm
float led() { return .95 * bell(lam, 452., 10.) + bell2(lam, 565., 45., 62.); }
float uvLamp() { return 9. * bell(lam, 412., 11.) + .5 * bell(lam, 436., 5.); }
float rgb(vec3 c) { return dot(bw, c); }
vec3 W(vec3 d) { return vec3(dot(q.r0.xyz, d), dot(q.r1.xyz, d), dot(q.r2.xyz, d)); }
vec3 toLocal(vec3 d) { return q.r0.xyz * d.x + q.r1.xyz * d.y + q.r2.xyz * d.z; }
vec3 center() { return vec3(q.r0.w, q.r1.w, q.r2.w); }
vec3 perp(vec3 d) { return normalize(cross(d, abs(d.x) < .7 ? vec3(1, 0, 0) : vec3(0, 1, 0))); }
int enter(vec3 p, vec3 d, out float t0) {   // the facet where a ray meets the stone from outside, or -1
    float t1 = 1e9; t0 = -1e9; int hit = -1; for (int j = 0; j < cnt; j++) { vec4 P = pl[(base + j) * 2]; float dn = dot(P.xyz, d), x = P.w - dot(P.xyz, p); if (abs(dn) < 1e-7) { if (x < 0.) return -1; continue; } x /= dn; if (dn < 0.) { if (x > t0) { t0 = x; hit = j; } } else t1 = min(t1, x); } return t0 > t1 ? -1 : hit;
}
int leave(vec3 p, vec3 d, out float t) { t = 1e9; int hit = -1; for (int i = 0; i < cnt; i++) { vec4 P = pl[(base + i) * 2]; float dn = dot(P.xyz, d); if (dn > 1e-6) { float x = max((P.w - dot(P.xyz, p)) / dn, 0.); if (x < t) { t = x; hit = i; } } } return hit; }
vec3 rounded(int f, vec3 p, vec3 d, float side) {   // a dome or a pebble is made of facets too, but they flow into each other: the normal is a mean of those close by. ex.y below 0 says how closely. side: 1 for a ray on its way out, -1 on its way in
    vec3 N = pl[(base + f) * 2].xyz; if (!ROUNDED || q.ex.y >= 0.) return N; vec3 s = vec3(0); for (int i = 0; i < cnt; i++) { vec4 P = pl[(base + i) * 2]; s += P.xyz * exp(q.ex.y * max(P.w - dot(P.xyz, p), 0.)); } s = normalize(s); return dot(s, d) * side > .02 ? s : N;
}
vec3 keepOut(vec3 v, vec3 m) { float c = dot(v, m); return !ROUNDED || c > 0. ? v : normalize(v + m * (.02 - c)); }   // light that has left must not go back in through the flat facet underneath

// ---- the room, by wavelength
float room(vec3 d, vec3 eye) {
    if (mode == 5) return 1.;   // the furnace test: light everywhere, so a clear stone has to vanish
    float head = mix(1., .20, smoothstep(.93, .985, dot(d, eye)));
    if (mode == 1) {
        float up = smoothstep(-.06, .10, d.y), cloud = smoothstep(.35, .65, vnoise(d * 3.2 + 4.)); float sky = planck(5800.) * mix(1., pow(560. / lam, 3.4), .50) * mix(.95, .55, smoothstep(0., 1., d.y));
        float c = mix(rgb(vec3(.12, .10, .07)), mix(sky, 1.5 * planck(6500.), cloud * .75), up); if (u.tab.x < .5) c += 70. * planck(5500.) * smoothstep(.9945, .9965, dot(d, normalize(vec3(-.42, .78, .46)))); return c * head * .55;
    }
    if (mode == 4) return (uvLamp() * (.018 + .85 * (softRect(d, normalize(vec3(-.5, .8, .3)), vec2(.75, .07), .02, 0.) + softRect(d, normalize(vec3(.6, .7, .2)), vec2(.75, .07), .02, 0.))) + .006) * head;
    if (mode == 2) {
        float c = mix(.018, .15, smoothstep(-.4, .9, d.y)); vec3 x = d * 6., i = floor(x); float h = hash1(i + 11.), t = length(fract(x) - .5 - (hash3(i + 5.) - .5) * .5);
        c += step(.55, h) * smoothstep(.17, .07, t) * smoothstep(-.15, .15, d.y) * 15. * (.6 + .8 * fract(h * 91.)); return c * planck(1900.) * head;
    }
    float c = mix(rgb(vec3(.035, .022, .015)), .12 * planck(4200.), smoothstep(-.5, .9, d.y));
    c += 3.4 * planck(6500.) * softRect(d, normalize(vec3(-.75, .62, .60)), vec2(.50, .42), .02, .9);
    c += 6.5 * planck(2850.) * softRect(d, normalize(vec3(.80, .66, .30)), vec2(.24, .24), .02, 0.);
    c += 1.9 * led() * softRect(d, normalize(vec3(.10, .42, -.90)), vec2(1.1, .10), .02, 0.);
    c += 1.6 * planck(4200.) * softRect(d, normalize(vec3(.05, .99, .12)), vec2(.45, .30), .02, 0.);
    vec3 x = d * 5., i = floor(x); float h = hash1(i + 3.), t = length(fract(x) - .5 - (hash3(i) - .5) * .5);
    c += step(.80, h) * smoothstep(.13, .05, t) * smoothstep(-.1, .3, d.y) * (fract(h * 57.) < .5 ? 9. * planck(2850.) : 9. * led()); return c * head * .8;
}
float glowLight() { return mode == 1 ? 1.1 * planck(6500.) : mode == 2 ? .34 * planck(1900.) : mode == 4 ? .10 * uvLamp() : mode == 5 ? 1. : .62 * planck(4600.); }   // what reaches the inside from all around, for things that scatter

// ---- the material, by wavelength
float index() { float l2 = lam * lam * 1e-6; return sqrt(max(1. + q.sell.x * l2 / (l2 - q.sell.y), .01)); }
float zone(vec3 x, float v) { return v < .5 ? smoothstep(.54, .68, length(x.xy)) : smoothstep(-.10, .10, x.x + .16 * (vnoise(x * 3.) - .5)); }
float gZone;
float absorb(vec3 p, vec3 d, float t) {
    if (mode == 5) return 0.; int k = int(q.fx.x + .5); if (q.b0.z > 0.) return q.b0.z * bell(lam, q.b0.x, q.b0.y) + q.b1.z * bell(lam, q.b1.x, max(q.b1.y, 1.)) + q.b2.z * bell(lam, q.b2.x, max(q.b2.y, 1.)) + .008;
    float a = rgb(q.ab.xyz); if (k == FX_ZONES) { float s = 0.; for (int i = 0; i < 4; i++) s += zone(p + d * t * (float(i) + .5) * .25, q.fx.y); a = mix(a, rgb(q.c2.xyz), mix(gZone, s * .25, .25)) * 1.25; }
    if (k == FX_PLEO) a = mix(a, rgb(q.c2.xyz), smoothstep(.15, .75, d.x * d.x)); return a;
}
float fog() { return int(q.fx.x + .5) == FX_HAZE && mode != 5 ? (q.fx.y > 2. ? q.fx.y : q.fx.y > 1. ? 4.5 : .16 * pow(550. / lam, 4.)) : 0.; }   // gummy: thick fog. aerogel: the same scattering that makes the sky blue
vec3 grooves(int f) { if (!GROOVES) return vec3(0); return pl[(base + f) * 2 + 1].yzw * (lam * 1e-3); }   // what fine grooves on a facet add to the sideways part of every wave that crosses it, either way: the grating law, with all the light in one order
vec2 amps(float ci, float ct, float n1, float n2) { return vec2((n1 * ci - n2 * ct) / (n1 * ci + n2 * ct), (n2 * ci - n1 * ct) / (n2 * ci + n1 * ct)); }
float metal(vec3 p, vec3 n, float ci) {   // how much of this wavelength a metal sends back
    float r = rgb(q.c2.xyz); if (q.c2.x > .99) r = mix(.36, .97, smoothstep(470., 590., lam));   // gold: its electrons swallow blue
    if (q.fx.y > .5) { float th = 60. + 150. * vnoise(p * 2.1 + n * 3.) + 50. * hash1(floor(n * 40.)), c = sqrt(1. - (1. - ci * ci) / 6.2); r = .16 + .60 * (.5 - .5 * cos(4. * PI * 2.5 * th * c / lam)); }   // bismuth: interference in its oxide skin
    return mix(r, 1., pow(1. - ci, 5.));
}
vec3 skin(vec3 p, float ci) {   // the color under the polish of a solid stone
    float v = q.fx.y; vec3 alb = q.c2.xyz;
    if (v < .5) { float r = length(p - vec3(.35, .15, .2)) + .35 * vnoise(p * 1.7) + .05 * vnoise(p * 7.); alb = mix(vec3(.006, .085, .045), vec3(.09, .46, .25), smoothstep(.1, .9, .5 + .5 * sin(r * 34. + 3. * sin(r * 9.)))); }
    else if (v < 1.5) { alb = mix(vec3(.010, .025, .20), vec3(.035, .085, .46), vnoise(p * 4.)); alb = mix(alb, vec3(.42, .46, .55), .55 * smoothstep(.70, .85, vnoise(p * 3.1 + 5.))); }
    else if (v < 2.5) alb *= 1. + .16 * cos(4. * PI * 1.53 * 330. * sqrt(1. - (1. - ci * ci) / 2.34) / lam);
    else if (v > 3.5) alb = rock(int(v + .5), p, alb, ci);
    return alb;
}
bool silky() { return q.fx.y > 8.5 && q.fx.y < 10.5; }   // tiger's eye and its kin
vec3 silk(vec3 p, vec3 d, vec3 n, float turn_) {   // fine threads under the polish mirror light into a cone round themselves: that is the band that slides over a tiger's eye. 0: it did not get out
    vec3 t = threads(int(q.fx.y + .5), p), i = refract(d, n, 1. / 1.54), a = perp(t); float c = dot(i, t); vec3 e = t * c + (a * cos(turn_) + cross(t, a) * sin(turn_)) * sqrt(max(1. - c * c, 0.)); return dot(e, n) > 0. ? refract(e, -n, 1.54) : vec3(0);
}

// ---- polarization: S is what a polarization-blind eye sees along this path, X the axis it is measured against
void turn(inout vec4 S, inout vec3 X, vec3 dir, vec3 to) { float c = dot(X, to), s = dot(cross(dir, X), to), c2 = c * c - s * s, s2 = 2. * c * s; S.yz = vec2(S.y * c2 + S.z * s2, -S.y * s2 + S.z * c2); X = to; }
vec4 mueller(vec4 S, float s, float p, float c, float v) { float A = .5 * (s + p), B = .5 * (s - p); return vec4(S.x * A + S.y * B, S.x * B + S.y * A, S.z * c - S.w * v, S.z * v + S.w * c); }
// the wave inside after a facet. kt: the part of the wave vector along the facet, which never changes. m: outward normal
void inside(vec3 kt, vec3 m, float n, inout vec4 S, inout vec3 X, out vec3 k, out vec3 d) {
    float sg = q.sell.z, kk = dot(kt, kt), qo = sqrt(max(n * n - kk, 0.)); k = kt - m * sg * qo; d = sg * k / n; float sp = q.fx.z; if (!SPLITS || sp == 0.) return;
    const vec3 ax = normalize(vec3(1., .25, .35)); vec3 eo = cross(d, ax); float le = length(eo); if (le < 1e-3) return; eo /= le; turn(S, X, d, eo); float po = clamp(.5 * (1. + S.y / max(S.x, 1e-6)), 0., 1.);
    if (rnd() < po) { S = vec4(S.x, S.x, 0., 0.); return; }   // the ordinary ray
    float ne = n + sp, iE = 1. / (ne * ne), gg = 1. / (n * n) - iE, ma = dot(m, ax), ka = dot(kt, ax), A = iE + gg * ma * ma, B = gg * ma * ka, D = B * B - A * (iE * kk + gg * ka * ka - 1.); S = vec4(S.x, -S.x, 0., 0.); if (D < 0.) return;
    k = kt + m * ((-B - sqrt(D)) / A); d = normalize(k * iE + ax * gg * dot(k, ax)); X = normalize(cross(d, ax));   // the extraordinary ray does not even travel along its own wave
}

// ---- what was put on the outside. c2.w: 1 a clear film (gl.w nanometers thick) on every facet, of index 2.4, or 1.38 on stones past 2, where 2.4 would hardly show; behind the stone 2 silver foil, 3 gold foil, 4 colored foil (b0.w, b1.w, b2.w), 5 black paint
int coatOf() { return COATS ? int(q.c2.w + .5) : 0; }
bool backed(vec3 m) { return coatOf() > 1 && m.z < -.02; }
vec2 edge(float ci, float ct, float n1, float n2) {   // what a facet reflects, for both polarizations. A film adds the light from its two sides wave by wave, so each color gets its own answer
    vec2 a = amps(ci, ct, n1, n2); if (coatOf() != 1) return a * a; float nf = max(n1, n2) > 2. ? 1.38 : 2.4; float cf = sqrt(max(1. - n1 * n1 * (1. - ci * ci) / (nf * nf), 1e-4)); vec2 r = amps(ci, cf, n1, nf), s = amps(cf, ct, nf, n2), x = 2. * r * s * cos(4. * PI * nf * cf * q.gl.w / lam); return (r * r + s * s + x) / (1. + r * r * s * s + x);
}
float foil(float ci) { if (mode == 5) return 1.; int c = coatOf(); return c == 3 ? goldBack(lam, ci) : c == 2 ? .95 : c == 5 ? .05 : mix(rgb(vec3(q.b0.w, q.b1.w, q.b2.w)), 1., pow(1. - ci, 5.)); }
void behind(float cin, float nk, vec3 kt, inout vec4 S) {   // a ray meets the foil or the paint from inside. Paint is a dark glue of index 1.52: it swallows what gets into it and leaves the rest
    if (coatOf() != 5) { S *= foil(cin); return; } float kk = dot(kt, kt) / 2.3104; if (kk < 1.) { vec2 a = amps(cin, sqrt(1. - kk), nk, 1.52); S = mueller(S, a.x * a.x, a.y * a.y, a.x * a.y, 0.); }
}

// ---- a hollow in the stone
int pocketHit(vec3 p, vec3 d, vec3 k, inout float t, out vec3 m) {   // does the ray meet the pocket before the facet at t? If so t and m become the pocket's
    m = d; int pk = int(q.fx.w + .5), at = base + cnt; if (pk == 0) return 0; float x;
    if (pk == PK_GRID || pk == PK_SHIFT) {
        vec4 c = pl[at * 2]; vec3 v = p - c.xyz, h; float b = dot(v, d), D = b * b - dot(v, v) + c.w * c.w; if (D <= 0.) return 0; D = sqrt(D); float t0 = max(-b - D, 0.), t1 = min(-b + D, t); if (t1 <= t0) return 0; int n = pk == PK_SHIFT ? 10 : 1; float L = (t1 - t0) / float(n);
        for (int i = 0; i < n; i++) { float a = t0 + float(i) * L, mu = grid(at, k, lam, rnd(), .022, spacing(at, pk, p + d * (a + .5 * L)), h); if (mu < 1e-3) continue; x = -log(max(1. - rnd(), 1e-7)) / mu; if (x < L) { t = a + x; m = dot(d, h) > 0. ? h : -h; return pk; } } return 0; }
    vec3 w; if (!wall(at, pk, p, d, false, x, w) || x >= t) return 0; t = x; m = w; return pk;
}
float gasGlow(int f) {   // a gas with current through it shines in its own lines
    if (mode == 5 || f < 2 || f > 4) return 0.; if (f == 2) return 5. * (bell(lam, 640., 5.) + .8 * bell(lam, 614., 5.) + .55 * bell(lam, 588., 4.) + .5 * bell(lam, 703., 6.)); if (f == 3) return 4. * (bell(lam, 420., 6.) + .55 * bell(lam, 434., 5.) + .45 * bell(lam, 697., 6.) + .12 * bell(lam, 480., 9.)); return 1.6 * bell(lam, 467., 7.) + .9 * bell(lam, 485., 9.) + .5 * bell(lam, 540., 70.);
}
bool stayed(vec2 R, inout vec4 S, float c) {   // reflect or go on, by chance, with the odds this polarization has. The light carried stays the same either way
    float P = clamp(.5 * (R.x + R.y) + .5 * (R.x - R.y) * S.y / max(S.x, 1e-9), 0., 1.); if (rnd() < P) { S = mueller(S, R.x, R.y, c, 0.) / max(P, 1e-6); return true; } vec2 T = 1. - R; S = mueller(S, T.x, T.y, sqrt(max(T.x * T.y, 0.)), 0.) / max(1. - P, 1e-6); return false;
}
void across_(vec3 dir, vec3 m, inout vec4 S, inout vec3 X) { vec3 s = cross(dir, m); float l = length(s); if (l > 1e-4) turn(S, X, normalize(dir), s / l); }
vec3 bumpy(vec3 m, vec3 d, float r) { if (r <= 0.) return m; vec3 b = normalize(m + r * .55 * (vec3(rnd(), rnd(), rnd()) + vec3(rnd(), rnd(), rnd()) - 1.)); return dot(b, d) > .02 ? b : m; }   // a wall the laser left rough: every ray meets its own little slope
void keepSide(vec3 m, float want, inout vec3 k, inout vec3 d) { if (dot(d, m) * want < 0.) { d -= m * (2. * dot(d, m)); k -= m * (2. * dot(k, m)); } }   // but no slope may send it through the wall it bounced off
void through(int pk, vec3 m, float n, inout vec3 p, inout vec3 k, inout vec3 d, inout vec4 S, inout vec3 X, inout float glow) {   // the ray is at a wall of the pocket: follow it until it is back in the stone
    int at = base + cnt; vec4 f = pl[at * 2 + 1]; const int fill = int(f.z + .5); const float rough = pl[at * 2 + 4].z; const bool gridded = pk == PK_GRID || pk == PK_SHIFT; vec3 flat_ = m; if (!gridded && pk != PK_SHEET) m = bumpy(m, d, rough);
    float ng = fillN(at, lam), km = dot(k, m), nk = length(k), cin = max(abs(km) / nk, 1e-5); vec3 kt = k - m * km; if (gridded) { inside(kt, m, n, S, X, k, d); return; }
    if (pk == PK_SHEET) { float u = rnd(), w = .42 * (1. - rough); if (u < 2. * w) { vec3 x = kt + pl[at * 2 + 3].xyz * ((u < w ? 1. : -1.) * lam / f.y); if (dot(x, x) < .998 * n * n) kt = x; } inside(kt, -m, n, S, X, k, d); return; }   // fine lines written in a flat sheet: most light leaves in the two first orders, violet the least turned and red the most
    across_(d, m, S, X); if (fill == IN_GOLD) { if (mode != 5) S *= goldBack(lam, cin); inside(kt, m, n, S, X, k, d); keepSide(flat_, -1., k, d); return; }
    if (pk == PK_GAP) { vec2 R = film(cin, nk, ng, f.y, lam); if (stayed(R, S, sqrt(R.x * R.y))) { inside(kt, m, n, S, X, k, d); keepSide(flat_, -1., k, d); } else { inside(kt, -m, n, S, X, k, d); keepSide(flat_, 1., k, d); } return; }
    float kk = dot(kt, kt) / (ng * ng); if (kk >= 1.) { float w = sqrt(max(dot(kt, kt) - ng * ng, 0.)) / nk, nn = ng * ng / (nk * nk), ph = 2. * (atan(w, cin) - atan(w, nn * cin)); S = mueller(S, 1., 1., cos(ph), sin(ph)); inside(kt, m, n, S, X, k, d); keepSide(flat_, -1., k, d); return; }
    float ct = sqrt(1. - kk); vec2 a = amps(cin, ct, nk, ng); if (stayed(a * a, S, a.x * a.y)) { inside(kt, m, n, S, X, k, d); keepSide(flat_, -1., k, d); return; } d = normalize(kt / ng + m * ct); keepSide(flat_, 1., k, d); float g = gasGlow(fill), ab = mode == 5 ? 0. : fillAbsorb(fill, lam);
    for (int i = 0; i < 60; i++) { float t; wall(at, pk, p, d, true, t, flat_); p += d * t; glow += S.x * g * t; S *= exp(-ab * t); m = bumpy(flat_, d, rough); float ci = max(dot(d, m), 1e-5); kt = (d - m * ci) * ng; float c2 = 1. - dot(kt, kt) / (n * n); across_(d, m, S, X); if (c2 > 0.) { a = amps(ci, sqrt(c2), ng, n); if (!stayed(a * a, S, a.x * a.y)) { inside(kt, -m, n, S, X, k, d); keepSide(flat_, 1., k, d); return; } } d = normalize(d - m * (2. * ci)); keepSide(flat_, -1., k, d); }
    kt *= min(1., .99 * abs(n) / max(length(kt), 1e-6)); inside(kt, -m, n, S, X, k, d); keepSide(flat_, 1., k, d);   // sixty times round a hard heart: let it out
}
