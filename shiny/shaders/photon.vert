#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "optics.glsl"
#include "table.glsl"
// Light the other way round: from the lamp, through the stone, to whatever it lands on. One vertex is one photon of one wavelength.
// At every facet it either leaves or stays, by the same Fresnel and polarization rules the picture uses, and it lights the pixel where it ends up.
layout(push_constant) uniform PC { float weight, count, seed, size; } pc;
layout(std430, set = 0, binding = 4) buffer TB { uint tally[]; };   // 6 rows of 32 wavelengths: came in, landed nearby, went off into the room, soaked up, glanced off the outside, landed (by the color it landed with)
layout(location = 0) out vec3 col;
int bin0; bool counting; void add(int row, int b, uint w) { if (counting && b >= 0 && b < 32) atomicAdd(tally[row * 32 + b], w); }
int binOf(float l) { return int(floor((l - 380.) / 11.25)); }
vec3 ball3() { float z = 1. - 2. * rnd(), f = 2. * PI * rnd(); return vec3(sqrt(max(1. - z * z, 0.)) * vec2(cos(f), sin(f)), z); }
void main() {
    gl_PointSize = pc.size; gl_Position = vec4(9., 9., .5, 1.); col = vec3(0); loadStone(); uint i = uint(gl_VertexIndex), s0 = uint(pc.seed); seed(s0 * 7919u); uvec3 sh = uvec3(rs, rs * 1664525u + 1013904223u, rs * 22695477u + 1u);
    vec3 h = vec3((i * uvec3(3518319153u, 2882110345u, 2360945575u) + sh) >> 8u) / 16777216.; seed(i * 9781u + s0 * 26699u); counting = (i & 3u) == 0u;   // evenly spread starting points; the rest is chance
    float pdf; if (mode == 4) { float e = clamp(h.x, 1e-4, .9999); setLam(412. + 7. * log(e / (1. - e))); pdf = e * (1. - e) / 7.; } else pdf = pickLam(h.x);   // the black light is one narrow line: spend the photons there
    float power = lampSpec() / pdf; bin0 = binOf(lam); uint w = uint(power * .0039398 * 256.);
    vec3 C = center(), P = lampPoint(vec2(rnd(), rnd())), a = C - P; float R = q.sell.w * q.info.w, far = length(a), an = 2. * PI * h.y; a /= far; vec3 x = perp(a), Q = C + R * sqrt(h.z) * (x * cos(an) + cross(a, x) * sin(an)), dw = normalize(Q - P);
    if (blocked(P, dw, length(Q - P) - R)) return; float flux = lampE() * u.lamp.w * u.lamp.w / (far * far) * PI * R * R / pc.count;
    vec3 p = toLocal(P + dw * (far - 2. * R) - C) / q.info.w, d = toLocal(dw); float t; int f = enter(p, d, t); if (f < 0) return; p += d * t; vec3 N = rounded(f, p, d, -1.); float ci = max(-dot(d, N), 1e-5); add(0, bin0, w); uint w1 = w; int kind = int(q.fx.x + .5);
    if (kind >= FX_METAL) {
        float r = kind == FX_METAL ? metal(p, N, ci) : 0.; vec2 am = amps(ci, sqrt(1. - (1. - ci * ci) / 2.4), 1., 1.55); float F = kind == FX_METAL ? r : .5 * dot(am, am);
        if (rnd() < F) { d = reflect(d, N); add(4, bin0, w); } else if (kind == FX_SOLID && rnd() < rgb(skin(p, ci))) d = normalize(N * 1.0001 + ball3()); else { add(3, bin0, w); return; }
    } else if (backed(N)) { if (rnd() < foil(ci)) { d = reflect(d, N); add(4, bin0, w); } else { add(3, bin0, w); return; }
    } else {
        float n = index(); vec3 kt = d + N * ci + grooves(f), s = cross(d, N); float sl = length(s); s = sl > 1e-4 ? s / sl : perp(d); float c2 = 1. - dot(kt, kt) / (n * n); vec2 am, r; bool shut = c2 <= 0.; if (!shut) r = edge(ci, sqrt(c2), 1., n);
        if (shut || rnd() < .5 * (r.x + r.y)) { d = reflect(d, N); add(4, bin0, w); }
        else {
            vec4 S = mueller(vec4(1, 0, 0, 0), 1. - r.x, 1. - r.y, sqrt((1. - r.x) * (1. - r.y)), 0.); S /= S.x; vec3 X = s, k; gZone = kind == FX_ZONES ? zone(p, q.fx.y) : 0.; inside(kt, N, n, S, X, k, d); keepSide(pl[(base + f) * 2].xyz, -1., k, d); bool out_ = false;
            float cloud = kind == FX_OPAL ? .6 * q.fx.y : kind == FX_SHEEN ? .5 : fog(), glow = mode == 4 ? 1.1 * max(q.gl.x, max(q.gl.y, q.gl.z)) : 0.;
            for (int b = 0; b < 150; b++) {
                int hit = leave(p, d, t); if (hit < 0) break; vec3 m; int pk = pocketHit(p, d, k, t, m); float ab = absorb(p, d, t), all3 = ab + cloud + glow;
                if (all3 > 0.) { float go = -log(max(1. - rnd(), 1e-7)) / all3; if (go < t) {   // something in there got it first
                    float who = rnd() * all3; if (who < ab) break; p += d * go; d = ball3(); S = vec4(1, 0, 0, 0); X = perp(d);
                    if (who >= ab + cloud) { float sum = q.gl.x + q.gl.y + q.gl.z, c = rnd() * sum; setLam((c < q.gl.x ? 618. : c < q.gl.x + q.gl.y ? 532. : 458.) + 24. * (rnd() + rnd() - 1.)); uint l = w1 / 2u; add(3, bin0, w1 - l); w1 = l; power *= .5; glow = 0.; n = index(); if (w1 == 0u) return; }   // black light in, ordinary color out: half the energy stays behind as heat
                    k = q.sell.z * d * n; continue; } }
                p += d * t; if (pk > 0) { float shine = 0.; through(pk, m, n, p, k, d, S, X, shine); if (rnd() > S.x) break; S /= max(S.x, 1e-6); continue; }   /* what is in the hollow may have soaked it up */ m = rounded(hit, p, k, 1.); float km = dot(k, m), nk = length(k); kt = k - m * km; float cin = max(abs(km) / nk, 1e-5); vec3 ko = kt + grooves(hit); float kk = dot(ko, ko); s = cross(k, m); sl = length(s); if (sl > 1e-4) turn(S, X, normalize(d), s / sl);
                if (backed(m)) { behind(cin, nk, kt, S); if (rnd() > S.x) break; S /= max(S.x, 1e-9); }
                else if (kk < 1.) { float ct = sqrt(1. - kk); am = amps(cin, ct, nk, 1.); r = edge(cin, ct, nk, 1.); float T = 1. - .5 * (r.x + r.y) - S.y * .5 * (r.x - r.y); if (rnd() < T) { d = keepOut(ko + m * ct, pl[(base + hit) * 2].xyz); out_ = true; break; } S = mueller(S, r.x, r.y, coatOf() == 1 ? sqrt(r.x * r.y) : am.x * am.y, 0.); S /= max(S.x, 1e-9); }
                else { float ww = sqrt(max(dot(kt, kt) - 1., 0.)) / nk, nn = 1. / (nk * nk), ph = 2. * (atan(ww, cin) - atan(ww, nn * cin)); S = mueller(S, 1., 1., cos(ph), sin(ph)); }
                inside(kt, m, n, S, X, k, d); keepSide(pl[(base + hit) * 2].xyz, -1., k, d);
            }
            if (!out_) { add(3, bin0, w1); return; }
        }
    }
    vec3 O = C + W(p) * q.info.w; d = normalize(W(d)); O += d * 1e-3;
    for (int b = 0; b < 3; b++) {
        Hit H = things(O, d); if (H.id == T_NONE) { add(2, bin0, w1); return; } O += d * H.t;
        if (H.id == T_STEEL) { if (b == 2 || rnd() > .62) { add(1, bin0, w1); add(5, binOf(lam), w1); return; } d = reflect(d, H.n); O += H.n * 1e-3; continue; }
        add(1, bin0, w1); add(5, binOf(lam), w1); vec2 ndc; if (!onScreen(O, H.n, ndc)) return; vec3 v = O - u.cam.xyz; float l2 = dot(v, v), l = sqrt(l2), ca = dot(v, u.camF.xyz) / l, om = 4. * u.camR.w * u.camU.w / (u.misc.y * u.misc.z) * ca * ca * ca;
        gl_Position = vec4(ndc, .5, 1.); col = toRGB(cmf(lam)) * power / 106.857 * flux * rgb(paint(H.id, O)) / PI * -dot(H.n, v) / (l * l2 * om) / (pc.size * pc.size); return;   // spread over the patch of surface that this pixel looks at
    }
}
