#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
// The stone is a convex solid: a list of facet planes. Every pixel walks a ray through it, refracting in, bouncing off the
// inside of the facets (totally, past the critical angle) and leaking out, once per color with that color's own index.
// Odd materials add something on the way: a second color, patches of opal, a sheen, needles, haze. Metals stop the ray at the skin.
struct Gem { vec4 r0, r1, r2, ab, info, ex, fx, c2, gl, sell, b0, b1, b2; };   // rotation + position, absorption + index, (planes, first plane, dispersion, size), (highlight plane, glow, dirt, -), (effect, variant, image doubling), second color, black-light glow
layout(std430, set = 0, binding = 2) readonly buffer GB { Gem g[]; };
layout(std430, set = 0, binding = 3) readonly buffer PB { vec4 pl[]; };
layout(location = 0) in vec3 vO; layout(location = 1) flat in int vG; layout(location = 2) flat in int vF;
layout(location = 0) out vec4 o;
#include "pocket.glsl"
#include "stone.glsl"
const int FX_ZONES = 2, FX_PLEO = 3, FX_OPAL = 4, FX_SHEEN = 5, FX_NEEDLES = 6, FX_HAZE = 7, FX_METAL = 8, FX_SOLID = 9;
vec3 W(Gem q, vec3 d) { return vec3(dot(q.r0.xyz, d), dot(q.r1.xyz, d), dot(q.r2.xyz, d)); }
vec3 toLocal(Gem q, vec3 d) { return q.r0.xyz * d.x + q.r1.xyz * d.y + q.r2.xyz * d.z; }
float fres(float ci, float n1, float n2) { n1 = abs(n1); n2 = abs(n2); float s = n1 / n2; float k = 1. - s * s * (1. - ci * ci); if (k <= 0.) return 1.; float ct = sqrt(k); float a = (n1 * ci - n2 * ct) / (n1 * ci + n2 * ct), b = (n1 * ct - n2 * ci) / (n1 * ct + n2 * ci); return .5 * (a * a + b * b); }
vec3 bump(vec3 n, vec3 p, float r) { return r < .01 ? n : normalize(n + (hash3(floor(p * 70.)) - .5) * r * .22 + (hash3(floor(p * 19.)) - .5) * r * .25); }
vec3 rounded(Gem q, vec3 N, vec3 p, vec3 d, float side) {   // domes and pebbles, see optics.glsl
    if (q.ex.y >= 0.) return N; const int cnt = int(q.info.x), base = int(q.info.y); vec3 s = vec3(0); for (int i = 0; i < cnt; i++) { vec4 P = pl[(base + i) * 2]; s += P.xyz * exp(q.ex.y * max(P.w - dot(P.xyz, p), 0.)); } s = normalize(s); return dot(s, d) * side > .02 ? s : N;
}
vec3 rainbow(float h) { return clamp(abs(fract(h + vec3(0., .667, .333)) * 6. - 3.) - 1., 0., 1.); }
vec3 roomLight() { int m = int(u.misc.w + .5); return m == 1 ? vec3(1., 1.05, 1.15) : m == 2 ? vec3(.44, .26, .15) : m == 3 ? vec3(.25) : m == 4 ? vec3(.05, .016, .14) : vec3(.55, .55, .58); }
vec3 keyLight() { int m = int(u.misc.w + .5); return m == 1 ? vec3(1.3, 1.25, 1.1) : m == 2 ? vec3(.55, .30, .14) : m == 3 ? vec3(.3) : m == 4 ? vec3(.09, .03, .26) : vec3(.9, .85, .75); }
// opal: little stacks of beads, each patch facing its own way, so its color depends on the direction the light travels
float opal(vec3 p, vec3 d, int ch) {
    vec3 c = floor(p * 6.2 + 1.3 * vec3(vnoise(p * 6.), vnoise(p * 6. + 9.), vnoise(p * 6. + 17.))); vec3 r = hash3(c + 2.); float k = abs(dot(d, normalize(r - .5)));
    return rainbow(r.y + k * 1.1)[ch] * smoothstep(.50, 1., fract(r.x * 7.3 + k * 1.7)) * 1.7;
}
float gZone;   // which half of a two-tone stone the ray came in through: that color leads, or the bounces would stir both into mud
float zone(vec3 x, float v) { return v < .5 ? smoothstep(.54, .68, length(x.xy)) : smoothstep(-.10, .10, x.x + .16 * (vnoise(x * 3.) - .5)); }
// one leg of the ray inside the stone: returns the light it picks up, and dims what it carries
float leg(Gem q, vec3 p, vec3 d, float t, int ch, int b, inout float a) {
    int kind = int(q.fx.x + .5); float ab = q.ab[ch], e = 0., T, v = q.fx.y;
    if (kind == FX_ZONES) { float s = 0.; for (int i = 0; i < 4; i++) s += zone(p + d * t * (float(i) + .5) * .25, v); ab = mix(ab, q.c2[ch], mix(gZone, s * .25, .2)) * 1.25; }
    if (kind == FX_PLEO) ab = mix(ab, q.c2[ch], smoothstep(.15, .75, d.x * d.x));
    T = exp(-ab * t);
    if (kind == FX_OPAL && b < 3) { float l = min(t, .9); e = opal(p + d * l * .12, d, ch) + .4 * opal(p + d * l * .6, d, ch); e = e * (1. - exp(-3. * l)) * (roomLight()[ch] + .25 * keyLight()[ch]) * .62 + q.c2[ch] * roomLight()[ch] * (1. - exp(-v * t)); T *= exp(-v * t); }
    if (kind == FX_SHEEN && b < 3) {   // layers inside act like a hidden mirror: they flash when they sit halfway between the eye and the window
        vec3 l = toLocal(q, normalize(vec3(-.35, .85, .40))), h = normalize(l - d); float s = pow(abs(dot(h, normalize(vec3(.14, .08, 1.)))), v > .5 ? 16. : 9.), n = vnoise(p * 2.6 + 3.);
        float c = v > .5 ? rainbow(.36 + .42 * vnoise(p * 1.9 + 7.))[ch] * smoothstep(.25, .6, n) * 1.9 : q.c2[ch] * (.6 + .8 * n); float w = v > .5 ? 1.1 : .95; e = (s * c * (v > .5 ? 1.25 : .8) + (v > .5 ? .03 : .07)) * (roomLight()[ch] + .5 * keyLight()[ch]) * (1. - exp(-1.6 * t)); T *= exp(-w * t);
    }
    if (kind == FX_HAZE) { float k = exp(-v * t); e = q.c2[ch] * (roomLight()[ch] + .35 * keyLight()[ch]) * (1. - k); T *= k; }
    if (kind == FX_NEEDLES && b < 4) {
        float best = t, hit = 0., sh = 0.; for (int i = 0; i < 18; i++) { vec3 r = hash3(vec3(float(i) * 3.1, 5., 2.)), r2 = hash3(vec3(7., float(i) * 1.7, 4.)); vec3 c = (r - .5) * vec3(1.3, 1.3, .7) - vec3(0., 0., .15), m = normalize(r2 - .5 + vec3(.35, .1, 0.)); vec3 k = cross(d, m); float kk = dot(k, k); if (kk < 1e-4) continue; vec3 w = c - p; float s = dot(cross(w, m), k) / kk, dist = abs(dot(w, k)) / sqrt(kk); if (s > 0. && s < best && dist < .011) { best = s; hit = 1.; sh = 1. - dist / .011; } }
        if (hit > 0.) { e = q.c2[ch] * (roomLight()[ch] + keyLight()[ch]) * (.35 + 1.1 * sh * sh); T = 0.; }
    }
    if (u.misc.w > 3.5) e += q.gl[ch] * min(t, 1.6) * .16;
    float L = a * e; a *= T; return L;
}
vec3 across(vec3 d, vec3 n, float n1, float n2, vec3 push, out float F) {   // through a grooved facet: Snell's law with a sideways push. F is what stays behind
    float ci = -dot(d, n); vec3 t = ((d + n * ci) * n1 + push) / n2; float k = 1. - dot(t, t); if (k <= 0.) { F = 1.; return d; } float ct = sqrt(k), a = (n1 * ci - n2 * ct) / (n1 * ci + n2 * ct), b = (n2 * ci - n1 * ct) / (n2 * ci + n1 * ct); F = .5 * (a * a + b * b); return t - n * ct;
}
float coat(float ci, float n1, float n2, float nm, float l) {   // a facet with a thin film on it, see edge() in optics.glsl
    n1 = abs(n1); n2 = abs(n2); float nf = max(n1, n2) > 2. ? 1.38 : 2.4; float k = n1 * n1 * (1. - ci * ci), c2 = 1. - k / (n2 * n2); if (c2 <= 0.) return 1.; float ct = sqrt(c2), cf = sqrt(max(1. - k / (nf * nf), 1e-4)); vec2 r = vec2((n1 * ci - nf * cf) / (n1 * ci + nf * cf), (nf * ci - n1 * cf) / (nf * ci + n1 * cf)), s = vec2((nf * cf - n2 * ct) / (nf * cf + n2 * ct), (n2 * cf - nf * ct) / (n2 * cf + nf * ct)), x = 2. * r * s * cos(12.566371 * nf * cf * nm / l), R = (r * r + s * s + x) / (1. + r * r * s * s + x); return .5 * (R.x + R.y);
}
float walk(Gem q, vec3 p, vec3 d, vec3 n, float ior, int ch, vec3 eye, vec3 g0, float um) {   // g0: the grooves where the ray goes in. um: this color's wavelength in microns
    const int ck = int(q.c2.w + .5); const float fo = ck == 5 ? .05 : vec3(q.b0.w, q.b1.w, q.b2.w)[ch]; if (ck > 1 && n.z < -.02) return fo * envGem(W(q, reflect(d, n)), eye)[ch];
    int cnt = int(q.info.x), base = int(q.info.y); bool cd = dot(g0, g0) > 0.; float ci = max(-dot(d, n), 0.), F = fres(ci, 1., ior); vec3 in_ = cd ? across(d, n, 1., ior, g0 * um, F) : vec3(0); if (ck == 1) F = coat(ci, 1., ior, q.gl.w, um * 1000.);
    gZone = int(q.fx.x + .5) == FX_ZONES ? zone(p, q.fx.y) : 0.; float L = F * envGem(W(q, reflect(d, n)), eye)[ch], a = 1. - F; if (a < .001) return L; d = cd ? in_ : refract(d, n, 1. / ior);
    const int pk = int(q.fx.w + .5), at = base + cnt; const int most = pk > 0 ? 16 : 9; for (int b = 0; b < most; b++) {
        float t = 1e9; int hit = -1; for (int i = 0; i < cnt; i++) { vec4 P = pl[(base + i) * 2]; float dn = dot(P.xyz, d); if (dn > 1e-5) { float s = max((P.w - dot(P.xyz, p)) / dn, 0.); if (s < t) { t = s; hit = i; } } }
        if (hit < 0) break;
        if (pk > 0) {   // a hollow: this quick view follows only the stronger of the two ways at each of its walls
            float x, sn = abs(ior), ng = fillN(at, um * 1000.); const int fill = int(pl[at * 2 + 1].z + .5); vec3 w, h; if (pk == PK_GRID || pk == PK_SHIFT) { vec4 cr = pl[at * 2]; vec3 v = p - cr.xyz; float bb = dot(v, d), D = bb * bb - dot(v, v) + cr.w * cr.w; if (D > 0.) { D = sqrt(D); float t0 = max(-bb - D, 0.), t1 = min(-bb + D, t), mu = grid(at, d * sn, um * 1000., .5, .05, spacing(at, pk, p + d * mix(t0, t1, .3)), h); if (t1 > t0 && mu * (t1 - t0) > .7) { x = t0 + min(.7 / mu, t1 - t0); L += leg(q, p, d, x, ch, b, a); p += d * x; d = reflect(d, h); continue; } } }
            else if (wall(at, pk, p, d, false, x, w) && x < t) { L += leg(q, p, d, x, ch, b, a); p += d * x; float cw = dot(d, w), R = 0.;
                if (pk == PK_SHEET) { vec3 s = (d - w * cw) + pl[at * 2 + 3].xyz * ((hash1(p * 91.7) < .5 ? 1. : -1.) * um * 1000. / pl[at * 2 + 1].y / sn); float r = 1. - dot(s, s); if (r > 0.) d = s + w * sqrt(r); p += d * 2e-4; continue; }
                if (fill == IN_GOLD) { a *= goldBack(um * 1000., cw); d = reflect(d, w); continue; } if (pk == PK_GAP) { vec2 r = film(cw, sn, ng, pl[at * 2 + 1].y, um * 1000.); R = .5 * (r.x + r.y); } else R = fres(cw, ior, ng); if (R > .5) { d = reflect(d, w); continue; } if (pk == PK_GAP) { p += d * 2e-4; continue; }
                d = normalize(refract(d, -w, ior / ng)); wall(at, pk, p, d, true, x, w); p += d * x; a *= exp(-fillAbsorb(fill, um * 1000.) * x); int gas = fill; if (gas > 1 && gas < 5) L += a * x * (gas == 2 ? vec3(2.4, .5, .08) : gas == 3 ? vec3(.7, .3, 1.8) : vec3(.6, .9, 1.7))[ch]; vec3 e = refract(d, -w, ng / ior); d = dot(e, e) < .5 ? reflect(d, w) : normalize(e); if (dot(e, e) < .5) break; continue; }
        }
        L += leg(q, p, d, t, ch, b, a); p += d * t; vec3 m = bump(rounded(q, pl[(base + hit) * 2].xyz, p, d, 1.), p, pl[(base + hit) * 2 + 1].x);
        float c = dot(d, m); if (c <= 0.) { m = pl[(base + hit) * 2].xyz; c = dot(d, m); }
        if (ck > 1 && pl[(base + hit) * 2].z < -.02) { a *= ck == 5 ? fres(c, ior, 1.52) : mix(fo, 1., pow(1. - c, 5.)); d = reflect(d, m); if (a < .012) break; continue; }
        vec3 gv = pl[(base + hit) * 2 + 1].yzw, e; float f; bool gr = dot(gv, gv) > 0.; if (gr) e = across(d, -m, ior, 1., gv * um, f); else f = ck == 1 ? coat(c, ior, 1., q.gl.w, um * 1000.) : fres(c, ior, 1.); if (f < 1.) { if (!gr) e = refract(d, -m, ior); L += a * (1. - f) * envGem(W(q, e), eye)[ch]; a *= f; }
        d = reflect(d, m); if (q.ex.y < 0.) { vec3 fl = pl[(base + hit) * 2].xyz; float s = dot(d, fl); if (s > 0.) d -= fl * (2. * s); } if (a < .012) break;
    }
    return L + a * .10;
}
// metals and solid stones: the light stops at the surface
vec3 skin(Gem q, vec3 p, vec3 d, vec3 n, vec3 eye) {
    float v = q.fx.y, ci = max(-dot(d, n), 0.), nl = max(dot(W(q, n), normalize(u.sun.xyz)), 0.); vec3 R = envGem(W(q, reflect(d, n)), eye), c2 = q.c2.xyz;
    if (int(q.fx.x + .5) == FX_METAL) { if (v > .5) c2 = mix(vec3(.70, .66, .70), rainbow(.55 * vnoise(p * 2.1 + n * 3.) + .45 * hash1(floor(n * 40.)) + ci * .55) * .9 + .08, .78); return mix(c2, vec3(1), pow(1. - ci, 5.)) * R * .62 + c2 * (roomLight() * .16 + keyLight() * nl * .12); }
    vec3 alb = c2, add = vec3(0);
    if (v < .5) { float r = length(p - vec3(.35, .15, .2)) + .35 * vnoise(p * 1.7) + .05 * vnoise(p * 7.), b = .5 + .5 * sin(r * 34. + 3. * sin(r * 9.)); alb = mix(vec3(.006, .085, .045), vec3(.09, .46, .25), smoothstep(.1, .9, b)); }
    else if (v < 1.5) { alb = mix(vec3(.010, .025, .20), vec3(.035, .085, .46), vnoise(p * 4.)); alb = mix(alb, vec3(.42, .46, .55), .55 * smoothstep(.70, .85, vnoise(p * 3.1 + 5.))); float f = smoothstep(.80, .86, vnoise(p * 15. + 2.)); alb *= 1. - f; add = f * vec3(1., .74, .30) * (R + .35 * roomLight()); }
    else if (v < 2.5) { alb = c2 + (rainbow(ci * 1.25 + .12 + .1 * vnoise(p * 2.)) - .5) * .13; }
    else if (v > 3.5) { alb = rock(int(v + .5), p, c2, ci); if (v > 8.5 && v < 10.5) { vec3 i = refract(d, n, 1. / 1.54), l = -refract(-toLocal(q, normalize(vec3(-.35, .85, .40))), n, 1. / 1.54); float s = dot(threads(int(v + .5), p), normalize(l - i)); alb *= .55 + 2.6 * pow(max(1. - s * s, 0.), 40.); } }
    else { vec3 l = toLocal(q, normalize(vec3(-.35, .85, .40))), h = normalize(l - d); for (int i = 0; i < 4; i++) { vec3 x = (p + d * .035 * float(i)) * (36. + 9. * float(i)), r = hash3(floor(x) + float(i) * 13.); add += step(length(fract(x) - .5 - (r.zxy - .5) * .4), .30) * pow(abs(dot(h, normalize(r.yzx - .5))), 22.) * vec3(1., .52, .18) * (roomLight() + keyLight()) * 2.6 * exp(-.4 * float(i)); } }
    if (u.misc.w > 3.5) add += q.gl.xyz * .5; return alb * (roomLight() + keyLight() * nl) + add + fres(ci, 1., 1.55) * R;
}
void main() {
    Gem q = g[vG]; vec3 cw = u.cam.xyz - vec3(q.r0.w, q.r1.w, q.r2.w); vec3 cam = vec3(dot(vec3(q.r0.x, q.r1.x, q.r2.x), cw), dot(vec3(q.r0.y, q.r1.y, q.r2.y), cw), dot(vec3(q.r0.z, q.r1.z, q.r2.z), cw)) / q.info.w;
    vec4 P = pl[(int(q.info.y) + vF) * 2], X = pl[(int(q.info.y) + vF) * 2 + 1]; vec3 dx = dFdx(vO), dy = dFdy(vO); int ns = max(int(u.misc.x), 1); vec3 c = vec3(0); bool shut = q.fx.x > float(FX_METAL) - .5;
    for (int s = 0; s < ns; s++) {
        vec2 j = ns == 1 ? vec2(0) : vec2(fract(float(s) * .7549 + .25), fract(float(s) * .5698 + .4)) - .5; vec3 p = vO + dx * j.x + dy * j.y; vec3 d = normalize(p - cam), n = bump(rounded(q, P.xyz, p, d, -1.), p, X.x); if (dot(d, n) > -.02) n = P.xyz;
        vec3 eye = W(q, -d); if (shut) { c += skin(q, p, d, n, eye); continue; }
        float ds = q.info.z, n0 = q.ab.w + ds * .5 * ((float(s) + .5) / float(ns) - .5);   // each ray takes its own slice of the color band, so strong fire smears instead of splitting into three ghosts
        if (q.fx.z != 0. && (s & 1) == 1) { float k = dot(refract(d, n, 1. / n0), normalize(vec3(1., .25, .35))); n0 += q.fx.z * (1. - k * k); }   // a doubling crystal: half the light feels a second index that depends on its angle to the crystal's axis
        float um = .04 - .08 * (float(s) + .5) / float(ns); c.r += walk(q, p, d, n, n0 - ds * .5, 0, eye, X.yzw, .62 + um); c.g += walk(q, p, d, n, n0, 1, eye, X.yzw, .54 + um); c.b += walk(q, p, d, n, n0 + ds * .6, 2, eye, X.yzw, .46 + um);
    }
    c /= float(ns); vec3 tint = exp(-q.ab.xyz * .9);
    float fr = X.x; vec3 wn = W(q, P.xyz); float nl = max(dot(wn, normalize(u.sun.xyz)), 0.);
    vec3 frost = (tint * .75 + .12) * (vec3(.30, .30, .33) + nl * vec3(1.0, .95, .85)) * (.75 + .5 * vnoise(vO * 9.)); c = mix(c, frost, .88 * smoothstep(0., .36, fr));
    float dirt = q.ex.z * smoothstep(.25, .75, vnoise(vO * 3.) * .7 + q.ex.z * .5); c = mix(c, vec3(.10, .08, .05) * (.5 + nl), clamp(dirt, 0., .85));
    if (int(q.ex.x) == vF) c += vec3(.9, .65, .25) * q.ex.y;
    o = vec4(c, 1);
}
