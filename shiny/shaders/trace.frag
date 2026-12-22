#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
// The cut lab's big stone, done properly. Every ray carries a single wavelength and its polarization (a Stokes vector).
// Its index comes from a Sellmeier curve, its absorption from bands, the light it finds from the spectrum of a real kind of lamp.
// The stone is convex, so a ray inside never branches: at each facet the part that gets out is added up exactly, and the rest goes on.
// Doubling crystals split it into an ordinary and an extraordinary ray, solved from the wave vectors, at every facet.
// The result is averaged with the frames before it for as long as the stone holds still.
struct Gem { vec4 r0, r1, r2, ab, info, ex, fx, c2, gl, sell, b0, b1, b2; };   // see gem.frag; sell: Sellmeier strength and resonance, sign of the index, reach. b0..b2: absorption bands (center, width, strength)
layout(std430, set = 0, binding = 2) readonly buffer GB { Gem g[]; };
layout(std430, set = 0, binding = 3) readonly buffer PB { vec4 pl[]; };
layout(set = 1, binding = 0) uniform sampler2D prev;
layout(push_constant) uniform PC { float weight, rays, seed, pad; } pc;
layout(location = 0) out vec4 o;
const int FX_ZONES = 2, FX_PLEO = 3, FX_OPAL = 4, FX_SHEEN = 5, FX_NEEDLES = 6, FX_HAZE = 7, FX_METAL = 8, FX_SOLID = 9;
const float PI = 3.14159265;
Gem q; int mode, cnt, base; float lam; vec3 bw;   // bw: how much of red, green and blue this wavelength belongs to
uint rs; float rnd() { rs = rs * 747796405u + 2891336453u; uint w = ((rs >> ((rs >> 28u) + 4u)) ^ rs) * 277803737u; w = (w >> 22u) ^ w; return float(w >> 8u) / 16777216.; }
float bell(float x, float m, float s) { x = (x - m) / s; return exp(-.5 * x * x); }
float bell2(float x, float m, float a, float b) { return bell(x, m, x < m ? a : b); }
vec3 cmf(float l) { return vec3(1.056 * bell2(l, 599.8, 37.9, 31.0) + .362 * bell2(l, 442.0, 16.0, 26.7) - .065 * bell2(l, 501.1, 20.4, 26.2), .821 * bell2(l, 568.8, 46.9, 40.5) + .286 * bell2(l, 530.9, 16.3, 31.1), 1.217 * bell2(l, 437.0, 11.8, 36.0) + .681 * bell2(l, 459.0, 26.0, 13.8)); }   // the eye, 1931 observer
float planck(float T) { const float c = 1.4388e7; return pow(560. / lam, 5.) * (exp(c / (560. * T)) - 1.) / (exp(c / (lam * T)) - 1.); }   // a glowing body, 1 at 560 nm
float led() { return .95 * bell(lam, 452., 10.) + bell2(lam, 565., 45., 62.); }
float uvLamp() { return 9. * bell(lam, 412., 11.) + .5 * bell(lam, 436., 5.); }
float rgb(vec3 c) { return dot(bw, c); }
vec3 W(vec3 d) { return vec3(dot(q.r0.xyz, d), dot(q.r1.xyz, d), dot(q.r2.xyz, d)); }
vec3 toLocal(vec3 d) { return q.r0.xyz * d.x + q.r1.xyz * d.y + q.r2.xyz * d.z; }
vec3 perp(vec3 d) { return normalize(cross(d, abs(d.x) < .7 ? vec3(1, 0, 0) : vec3(0, 1, 0))); }

// ---- the room, by wavelength
float room(vec3 d, vec3 eye) {
    if (mode == 5) return 1.;   // the furnace test: light everywhere, so a clear stone has to vanish
    float head = mix(1., .20, smoothstep(.93, .985, dot(d, eye)));
    if (mode == 1) {
        float up = smoothstep(-.06, .10, d.y), cloud = smoothstep(.35, .65, vnoise(d * 3.2 + 4.)); float sky = planck(5800.) * mix(1., pow(560. / lam, 3.4), .50) * mix(.95, .55, smoothstep(0., 1., d.y));
        float c = mix(rgb(vec3(.12, .10, .07)), mix(sky, 1.5 * planck(6500.), cloud * .75), up); c += 70. * planck(5500.) * smoothstep(.9945, .9965, dot(d, normalize(vec3(-.42, .78, .46)))); return c * head * .55;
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
float opal(vec3 p, vec3 d) {   // Bragg's law: stacked beads reflect one narrow color, and it slides toward blue as the ray tilts
    vec3 c = floor(p * 6.2 + 1.3 * vec3(vnoise(p * 6.), vnoise(p * 6. + 9.), vnoise(p * 6. + 17.))), r = hash3(c + 2.); float k = abs(dot(d, normalize(r - .5)));
    return bell(lam, mix(470., 760., r.y) * sqrt(.45 + .55 * k * k), 17.) * smoothstep(.45, 1., fract(r.x * 7.3 + k * 1.7)) * 5.;
}
// what one straight leg picks up inside, and what it keeps
float leg(vec3 p, vec3 d, float t, int b, inout float keep) {
    int k = int(q.fx.x + .5); float e = 0., v = q.fx.y; keep = exp(-absorb(p, d, t) * t); if (mode == 5) return 0.;
    if (k == FX_OPAL && b < 5) { float l = min(t, .9); e = (opal(p + d * l * rnd(), d) * (1. - exp(-3. * l)) + rgb(q.c2.xyz) * (1. - exp(-v * t))) * glowLight(); keep *= exp(-v * t); }
    if (k == FX_SHEEN && b < 5) { vec3 h = normalize(toLocal(normalize(vec3(-.35, .85, .40))) - d); float s = pow(abs(dot(h, normalize(vec3(.14, .08, 1.)))), v > .5 ? 16. : 9.), n = vnoise(p * 2.6 + 3.);
        float c = v > .5 ? bell(lam, mix(425., 640., vnoise(p * 1.9 + 7.)), 34.) * smoothstep(.25, .6, n) * 3.2 : pow(500. / lam, 4.) * (.5 + .6 * n) * .8, w = v > .5 ? 1.1 : .95; e = (s * c + (v > .5 ? .03 : .07)) * glowLight() * 1.3 * (1. - exp(-1.6 * t)); keep *= exp(-w * t); }
    if (k == FX_NEEDLES && b < 8) {
        float best = t, sh = -1.; for (int i = 0; i < 18; i++) { vec3 r = hash3(vec3(float(i) * 3.1, 5., 2.)), r2 = hash3(vec3(7., float(i) * 1.7, 4.)), c = (r - .5) * vec3(1.3, 1.3, .7) - vec3(0., 0., .15), m = normalize(r2 - .5 + vec3(.35, .1, 0.)), x = cross(d, m); float kk = dot(x, x); if (kk < 1e-4) continue; vec3 w = c - p; float s = dot(cross(w, m), x) / kk, h = abs(dot(w, x)) / sqrt(kk); if (s > 0. && s < best && h < .011) { best = s; sh = 1. - h / .011; } }
        if (sh >= 0.) { keep = 0.; e = rgb(q.c2.xyz) * glowLight() * (.30 + 1.5 * sh * sh); }
    }
    if (mode == 4) e += rgb(q.gl.xyz) * min(t, 1.6) * .16;
    return e;
}

// ---- polarization: S is what a polarization-blind eye sees along this path, X the axis it is measured against
void turn(inout vec4 S, inout vec3 X, vec3 dir, vec3 to) { float c = dot(X, to), s = dot(cross(dir, X), to), c2 = c * c - s * s, s2 = 2. * c * s; S.yz = vec2(S.y * c2 + S.z * s2, -S.y * s2 + S.z * c2); X = to; }
vec4 mueller(vec4 S, float s, float p, float c, float v) { float A = .5 * (s + p), B = .5 * (s - p); return vec4(S.x * A + S.y * B, S.x * B + S.y * A, S.z * c - S.w * v, S.z * v + S.w * c); }
// the wave inside after a facet. kt: the part of the wave vector along the facet, which never changes. m: outward normal
void inside(vec3 kt, vec3 m, float n, inout vec4 S, inout vec3 X, out vec3 k, out vec3 d) {
    float sg = q.sell.z, kk = dot(kt, kt), qo = sqrt(max(n * n - kk, 0.)); k = kt - m * sg * qo; d = sg * k / n; float sp = q.fx.z; if (sp == 0.) return;
    const vec3 ax = normalize(vec3(1., .25, .35)); vec3 eo = cross(d, ax); float le = length(eo); if (le < 1e-3) return; eo /= le; turn(S, X, d, eo); float po = clamp(.5 * (1. + S.y / max(S.x, 1e-6)), 0., 1.);
    if (rnd() < po) { S = vec4(S.x, S.x, 0., 0.); return; }   // the ordinary ray
    float ne = n + sp, iE = 1. / (ne * ne), gg = 1. / (n * n) - iE, ma = dot(m, ax), ka = dot(kt, ax), A = iE + gg * ma * ma, B = gg * ma * ka, D = B * B - A * (iE * kk + gg * ka * ka - 1.); S = vec4(S.x, -S.x, 0., 0.); if (D < 0.) return;
    k = kt + m * ((-B - sqrt(D)) / A); d = normalize(k * iE + ax * gg * dot(k, ax)); X = normalize(cross(d, ax));   // the extraordinary ray does not even travel along its own wave
}
vec2 amps(float ci, float ct, float n1, float n2) { return vec2((n1 * ci - n2 * ct) / (n1 * ci + n2 * ct), (n2 * ci - n1 * ct) / (n2 * ci + n1 * ct)); }

float solid(vec3 p, vec3 d, vec3 n, vec3 eye) {   // metals and solid stones
    float v = q.fx.y, ci = max(-dot(d, n), 0.), R = room(W(reflect(d, n)), eye);
    if (int(q.fx.x + .5) == FX_METAL) {
        float r = rgb(q.c2.xyz); if (q.c2.x > .99) r = mix(.36, .97, smoothstep(470., 590., lam));   // gold: its electrons swallow blue
        if (v > .5) { float th = 60. + 150. * vnoise(p * 2.1 + n * 3.) + 50. * hash1(floor(n * 40.)), c = sqrt(1. - (1. - ci * ci) / 6.2); r = .16 + .60 * (.5 - .5 * cos(4. * PI * 2.5 * th * c / lam)); }   // bismuth: interference in its oxide skin
        return mix(r, 1., pow(1. - ci, 5.)) * R;
    }
    float r1 = rnd(), r2 = rnd() * 2. * PI; vec3 X = perp(n), h = normalize(sqrt(r1) * (cos(r2) * X + sin(r2) * cross(n, X)) + sqrt(1. - r1) * n); float lit = min(room(W(h), eye), 12.);
    vec2 a = amps(ci, sqrt(1. - (1. - ci * ci) / 2.4), 1., 1.55); float F = .5 * dot(a, a); vec3 alb = q.c2.xyz;
    if (v < .5) { float r = length(p - vec3(.35, .15, .2)) + .35 * vnoise(p * 1.7) + .05 * vnoise(p * 7.); alb = mix(vec3(.006, .085, .045), vec3(.09, .46, .25), smoothstep(.1, .9, .5 + .5 * sin(r * 34. + 3. * sin(r * 9.)))); }
    else if (v < 1.5) { alb = mix(vec3(.010, .025, .20), vec3(.035, .085, .46), vnoise(p * 4.)); alb = mix(alb, vec3(.42, .46, .55), .55 * smoothstep(.70, .85, vnoise(p * 3.1 + 5.))); if (vnoise(p * 15. + 2.) > .83) return rgb(vec3(.74, .62, .34)) * R; }
    else if (v < 2.5) alb *= 1. + .16 * cos(4. * PI * 1.53 * 330. * sqrt(1. - (1. - ci * ci) / 2.34) / lam);
    else { vec3 r = refract(d, n, 1. / 1.53); for (int i = 0; i < 6; i++) { vec3 x = (p + r * .030 * (float(i) + .4)) * (36. + 5. * float(i)), z = hash3(floor(x) + float(i) * 13.); if (length(fract(x) - .5 - (z.zxy - .5) * .4) < .32) { vec3 fn = normalize(n + (z.yzx - .5) * 1.7); vec3 e = reflect(d, fn); if (dot(e, n) > 0.) return F * R + (1. - F) * exp(-.12 * float(i)) * mix(.45, .93, smoothstep(540., 620., lam)) * room(W(e), eye); } } }
    float L = (1. - F) * rgb(alb) * lit + F * R; if (mode == 4) L += rgb(q.gl.xyz) * .5; return L;
}

float trace(vec3 p, vec3 d, vec3 N) {
    vec3 eye = W(-d); if (q.fx.x > float(FX_METAL) - .5) return solid(p, d, N, eye);
    float n = index(), ci = max(-dot(d, N), 1e-5); vec3 kt = d + N * ci, s = cross(d, N); float sl = length(s); s = sl > 1e-4 ? s / sl : perp(d); float c2 = 1. - dot(kt, kt) / (n * n); if (c2 <= 0.) return room(W(reflect(d, N)), eye);
    vec2 a = amps(ci, sqrt(c2), 1., n), R = a * a; vec4 S = mueller(vec4(1, 0, 0, 0), 1. - R.x, 1. - R.y, sqrt((1. - R.x) * (1. - R.y)), 0.); vec3 X = s, k; float L = .5 * (R.x + R.y) * room(W(reflect(d, N)), eye);
    gZone = int(q.fx.x + .5) == FX_ZONES ? zone(p, q.fx.y) : 0.; inside(kt, N, n, S, X, k, d); float scat = 0.; if (int(q.fx.x + .5) == FX_HAZE && mode != 5) scat = q.fx.y > 1. ? 4.5 : .16 * pow(550. / lam, 4.);   // gummy: thick fog. aerogel: the same scattering that makes the sky blue
    for (int b = 0; b < 400; b++) {
        float t = 1e9; int hit = -1; for (int i = 0; i < cnt; i++) { vec4 P = pl[(base + i) * 2]; float dn = dot(P.xyz, d); if (dn > 1e-6) { float x = max((P.w - dot(P.xyz, p)) / dn, 0.); if (x < t) { t = x; hit = i; } } } if (hit < 0) break;
        if (scat > 0.) { float x = -log(max(1. - rnd(), 1e-7)) / scat; if (x < t) { S = vec4(S.x * exp(-absorb(p, d, x) * x), 0, 0, 0); p += d * x; float z = 1. - 2. * rnd(), f = 2. * PI * rnd(); d = vec3(sqrt(max(1. - z * z, 0.)) * vec2(cos(f), sin(f)), z); k = d * n; X = perp(d); if (S.x < .15) { float live = S.x / .15; if (rnd() > live) break; S /= live; } continue; } }
        float keep; float e = leg(p, d, t, b, keep); L += S.x * e; S *= keep; p += d * t;
        vec3 m = pl[(base + hit) * 2].xyz; float km = dot(k, m), nk = length(k); kt = k - m * km; float cin = max(abs(km) / nk, 1e-5), kk = dot(kt, kt); s = cross(k, m); sl = length(s); if (sl > 1e-4) turn(S, X, normalize(d), s / sl);
        if (kk < 1.) { float ct = sqrt(1. - kk); a = amps(cin, ct, nk, 1.); R = a * a; float outp = S.x * (1. - .5 * (R.x + R.y)) - S.y * .5 * (R.x - R.y); L += max(outp, 0.) * room(W(kt + m * ct), eye); S = mueller(S, R.x, R.y, a.x * a.y, 0.); }
        else { float w = sqrt(kk - 1.) / nk, nn = 1. / (nk * nk), ph = 2. * (atan(w, cin) - atan(w, nn * cin)); S = mueller(S, 1., 1., cos(ph), sin(ph)); }   // total reflection loses nothing, but twists the polarization
        inside(kt, m, n, S, X, k, d); if (S.x < 1e-4) break; if (b > 20 && S.x < 4.) { if (rnd() > .8) break; S /= .8; }   // light caught going round and round: follow a quarter of it and count that four times
if (S.x < .15) { float live = S.x / .15; if (rnd() > live) break; S /= live; }   // only faint rays are gambled away, and a survivor never outweighs the light it stands for
    }
    return L;
}
void main() {
    q = g[0]; mode = int(u.misc.w + .5); cnt = int(q.info.x); base = int(q.info.y); vec3 cw = u.cam.xyz - vec3(q.r0.w, q.r1.w, q.r2.w), cam = toLocal(cw) / q.info.w; ivec2 px = ivec2(gl_FragCoord.xy); vec4 sum = vec4(0);
    vec3 mid = toLocal(u.camF.xyz + u.camR.xyz * ((2. * gl_FragCoord.x / u.misc.y - 1.) * u.camR.w) + u.camU.xyz * ((1. - 2. * gl_FragCoord.y / u.misc.z) * u.camU.w)); mid = normalize(mid); float pixel = 3. * u.camU.w / u.misc.z * length(cam);
    if (length(cross(cam, mid)) < q.sell.w + pixel) {
        rs = uint(px.x) * 1973u + uint(px.y) * 9277u + uint(pc.seed) * 26699u; rs = (rs ^ 61u) ^ (rs >> 16u); rs *= 9u; rs ^= rs >> 4u; rs *= 0x27d4eb2du; rs ^= rs >> 15u; int N = max(int(pc.rays), 1); float slide = rnd();
        for (int i = 0; i < N; i++) {
            vec2 f = (vec2(px) + vec2(rnd(), rnd())) / u.misc.yz; vec3 d = normalize(toLocal(u.camF.xyz + u.camR.xyz * ((2. * f.x - 1.) * u.camR.w) + u.camU.xyz * ((1. - 2. * f.y) * u.camU.w)));
            float t0 = -1e9, t1 = 1e9; int hit = -1; for (int j = 0; j < cnt; j++) { vec4 P = pl[(base + j) * 2]; float dn = dot(P.xyz, d), x = P.w - dot(P.xyz, cam); if (abs(dn) < 1e-7) { if (x < 0.) t0 = 1e9; continue; } x /= dn; if (dn < 0.) { if (x > t0) { t0 = x; hit = j; } } else t1 = min(t1, x); } if (hit < 0 || t0 > t1) continue;
            float uu = (float(i) + slide) / float(N); lam = 538. - atanh(.85691062 - 1.82750197 * uu) * 138.888889; float ch = cosh(.0072 * (lam - 538.)), pdf = .0039398042 / (ch * ch);   // more rays where the eye sees more
            float bl = 1. / (1. + exp((lam - 492.) / 9.)), rd = 1. / (1. + exp((583. - lam) / 9.)); bw = vec3(rd, max(1. - rd - bl, 0.), bl);
            float L = trace(cam + d * t0, d, pl[(base + hit) * 2].xyz); if (isnan(L) || isinf(L)) L = 0.; sum += vec4(cmf(lam) * min(L, 80.) / (pdf * 106.857), 1.);
        }
        sum /= float(N); if (mode == 2) sum.xyz *= vec3(.827, 1., 3.7);   // eyes adapt to candlelight, but only about two thirds of the way
        vec3 c =mat3(3.2406, -.9689, .0557, -1.5372, 1.8758, -.2040, -.4986, .0415, 1.0570) * sum.xyz / vec3(1.2048, .9484, .9087); sum.xyz = c;
    }
    o = pc.weight >= 1. ? sum : mix(texelFetch(prev, px, 0), sum, pc.weight);
}
