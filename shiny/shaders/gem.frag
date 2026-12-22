#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
// The stone is a convex solid: a list of facet planes. Every pixel walks a ray through it, refracting in, bouncing off the
// inside of the facets (totally, past the critical angle) and leaking out, once per color with that color's own index.
struct Gem { vec4 r0, r1, r2, ab, info, ex; };   // rotation + position, absorption + index, (planes, first plane, dispersion, size), (highlight plane, glow, dirt, -)
layout(std430, set = 0, binding = 2) readonly buffer GB { Gem g[]; };
layout(std430, set = 0, binding = 3) readonly buffer PB { vec4 pl[]; };
layout(location = 0) in vec3 vO; layout(location = 1) flat in int vG; layout(location = 2) flat in int vF;
layout(location = 0) out vec4 o;
vec3 W(Gem q, vec3 d) { return vec3(dot(q.r0.xyz, d), dot(q.r1.xyz, d), dot(q.r2.xyz, d)); }
float fres(float ci, float n1, float n2) { float s = n1 / n2; float k = 1. - s * s * (1. - ci * ci); if (k <= 0.) return 1.; float ct = sqrt(k); float a = (n1 * ci - n2 * ct) / (n1 * ci + n2 * ct), b = (n1 * ct - n2 * ci) / (n1 * ct + n2 * ci); return .5 * (a * a + b * b); }
vec3 bump(vec3 n, vec3 p, float r) { return r < .01 ? n : normalize(n + (hash3(floor(p * 70.)) - .5) * r * .22 + (hash3(floor(p * 19.)) - .5) * r * .25); }
float walk(Gem q, vec3 p, vec3 d, vec3 n, float ior, int ch, vec3 eye) {
    int cnt = int(q.info.x), base = int(q.info.y); float ci = max(-dot(d, n), 0.), F = fres(ci, 1., ior);
    float L = F * envGem(W(q, reflect(d, n)), eye)[ch], a = 1. - F; d = refract(d, n, 1. / ior); float ab = q.ab[ch];
    for (int b = 0; b < 9; b++) {
        float t = 1e9; int hit = -1; for (int i = 0; i < cnt; i++) { vec4 P = pl[(base + i) * 2]; float dn = dot(P.xyz, d); if (dn > 1e-5) { float s = max((P.w - dot(P.xyz, p)) / dn, 0.); if (s < t) { t = s; hit = i; } } }
        if (hit < 0) break; p += d * t; a *= exp(-ab * t); vec3 m = bump(pl[(base + hit) * 2].xyz, p, pl[(base + hit) * 2 + 1].x);
        float c = dot(d, m); if (c <= 0.) { m = pl[(base + hit) * 2].xyz; c = dot(d, m); }
        float f = fres(c, ior, 1.); if (f < 1.) { vec3 e = refract(d, -m, ior); L += a * (1. - f) * envGem(W(q, e), eye)[ch]; a *= f; }
        d = reflect(d, m); if (a < .012) break;
    }
    return L + a * .10;
}
void main() {
    Gem q = g[vG]; vec3 cw = u.cam.xyz - vec3(q.r0.w, q.r1.w, q.r2.w); vec3 cam = vec3(dot(vec3(q.r0.x, q.r1.x, q.r2.x), cw), dot(vec3(q.r0.y, q.r1.y, q.r2.y), cw), dot(vec3(q.r0.z, q.r1.z, q.r2.z), cw)) / q.info.w;
    vec4 P = pl[(int(q.info.y) + vF) * 2], X = pl[(int(q.info.y) + vF) * 2 + 1]; vec3 dx = dFdx(vO), dy = dFdy(vO); int ns = max(int(u.misc.x), 1); vec3 c = vec3(0);
    for (int s = 0; s < ns; s++) {
        vec2 j = ns == 1 ? vec2(0) : vec2(fract(float(s) * .7549 + .25), fract(float(s) * .5698 + .4)) - .5; vec3 p = vO + dx * j.x + dy * j.y; vec3 d = normalize(p - cam), n = bump(P.xyz, p, X.x); if (dot(d, n) > -.02) n = P.xyz;
        vec3 eye = W(q, -d); float ds = q.info.z, n0 = q.ab.w + ds * .5 * ((float(s) + .5) / float(ns) - .5);   // each ray takes its own slice of the color band, so strong fire smears instead of splitting into three ghosts
        c.r += walk(q, p, d, n, n0 - ds * .5, 0, eye); c.g += walk(q, p, d, n, n0, 1, eye); c.b += walk(q, p, d, n, n0 + ds * .6, 2, eye);
    }
    c /= float(ns); vec3 tint = exp(-q.ab.xyz * .9);
    float fr = X.x; vec3 wn = W(q, P.xyz); float nl = max(dot(wn, normalize(u.sun.xyz)), 0.);
    vec3 frost = (tint * .75 + .12) * (vec3(.30, .30, .33) + nl * vec3(1.0, .95, .85)) * (.75 + .5 * vnoise(vO * 9.)); c = mix(c, frost, .88 * smoothstep(0., .36, fr));
    float dirt = q.ex.z * smoothstep(.25, .75, vnoise(vO * 3.) * .7 + q.ex.z * .5); c = mix(c, vec3(.10, .08, .05) * (.5 + nl), clamp(dirt, 0., .85));
    if (int(q.ex.x) == vF) c += vec3(.9, .65, .25) * q.ex.y;
    o = vec4(c, 1);
}
