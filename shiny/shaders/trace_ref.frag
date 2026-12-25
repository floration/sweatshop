#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "optics.glsl"
#include "table.glsl"
// THE REFEREE: the first, plain and slow version of trace.frag, kept as it was. Only the tests use it, to check the quick one.
// The cut lab's big stone, done properly. Every ray carries a single wavelength and its polarization (a Stokes vector).
// Its index comes from a Sellmeier curve, its absorption from bands, the light it finds from the spectrum of a real kind of lamp.
// The stone is convex, so a ray inside never branches: at each facet the part that gets out is added up exactly, and the rest goes on.
// Doubling crystals split it into an ordinary and an extraordinary ray, solved from the wave vectors, at every facet.
// The result is averaged with the frames before it for as long as the stone holds still.
layout(set = 1, binding = 0) uniform sampler2D prev;
layout(set = 1, binding = 1) uniform sampler2D table;   // the things around the stone as the camera sees them, with the light the stone throws on them
layout(push_constant) uniform PC { float weight, rays, seed, pad; } pc;
layout(location = 0) out vec4 o;
bool gDisc = true;
// what a ray finds once it is out: the room, or in the table view first of all whatever stands nearby
bool metalAt(vec3 p, vec3 d, out vec3 n, out vec4 col) {   // the setting, as the stone knows it, in the stone's own space: (rods, walls, bottom, top), its color, then the walls of a bezel (which way, how far, 1 if open there) and the rods (from and radius, to)
    int at = int(q.ex.w + .5); if (at == 0) return false; vec4 h = pl[at]; col = pl[at + 1]; float t = 1e9; int nc = int(h.x + .5), nw = int(h.y + .5); at += 2;
    if (nw > 0) { float t1 = 1e9; vec4 m = vec4(0); for (int i = 0; i < nw; i++) { vec4 w = pl[at + i]; float c = dot(w.xy, d.xy); if (c > 1e-5) { float s = (w.z - dot(w.xy, p.xy)) / c; if (s < t1) { t1 = s; m = w; } } } float z = p.z + d.z * t1; if (t1 > 1e-4 && m.w < .5 && z > h.z && z < h.w) { t = t1; n = vec3(-m.xy, 0.); } } at += nw;
    for (int i = 0; i < nc; i++) {
        vec4 a = pl[at + i * 2]; vec3 b = pl[at + i * 2 + 1].xyz, ba = b - a.xyz, o = p - a.xyz; float bb = dot(ba, ba), bd = dot(ba, d), bo = dot(ba, o), od = dot(o, d), A = max(bb - bd * bd, 1e-9), B = bb * od - bo * bd, C = bb * dot(o, o) - bo * bo - a.w * a.w * bb, D = B * B - A * C; if (D < 0.) continue;
        float s = (-B - sqrt(D)) / A, y = bo + s * bd; if (y > 0. && y < bb) { if (s > 1e-3 && s < t) { t = s; n = (o + d * s - ba * (y / bb)) / a.w; } continue; }
        vec3 oc = y <= 0. ? o : p - b; float e = dot(d, oc), f = e * e - dot(oc, oc) + a.w * a.w; if (f > 0.) { s = -e - sqrt(f); if (s > 1e-3 && s < t) { t = s; n = (oc + d * s) / a.w; } }
    }
    return t < 1e8;
}
float seen(vec3 p, vec3 dl, vec3 eye) {
    vec3 d = W(dl); if (u.tab.x < .5) { vec3 n; vec4 c; if (mode != 5 && metalAt(p, dl, n, c)) return rgb(c.rgb) * (.92 * room(W(reflect(dl, n)), eye) + .05 * glowLight()); return room(d, eye); } vec3 X = center() + W(p) * q.info.w + d * 1e-3; Hit h = things(X, d); if (h.id == T_NONE) return .35 * room(d, eye) + (gDisc ? lampDisc(d) : 0.); X += d * h.t;
    vec2 n; if (onScreen(X, h.n, n)) return rgb(max(texelFetch(table, ivec2((n * .5 + .5) * u.misc.yz), 0).rgb, 0.)); if (h.id == T_STEEL) return .3 * rgb(fillRGB); return rgb(max(lit(h.id, X, h.n, lampPoint(vec2(0)), true, u.tab.y < 1.5), 0.));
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
float solid(vec3 p, vec3 d, vec3 n, vec3 eye) {   // metals and solid stones
    float v = q.fx.y, ci = max(-dot(d, n), 0.), R = seen(p, reflect(d, n), eye); if (int(q.fx.x + .5) == FX_METAL) return metal(p, n, ci) * R;
    float r1 = rnd(), r2 = rnd() * 2. * PI; vec3 X = perp(n), h = normalize(sqrt(r1) * (cos(r2) * X + sin(r2) * cross(n, X)) + sqrt(1. - r1) * n); gDisc = false; float falls = min(seen(p, h, eye), 12.); gDisc = true; if (u.tab.x > .5) falls += lampE() * lampSpec() * max(dot(W(n), u.lamp.xyz), 0.) / PI;
    vec2 a = amps(ci, sqrt(1. - (1. - ci * ci) / 2.4), 1., 1.55); float F = .5 * dot(a, a); vec3 alb = skin(p, ci);
    if (v > .5 && v < 1.5 && vnoise(p * 15. + 2.) > .83) return rgb(vec3(.74, .62, .34)) * R;
    if (silky()) { vec3 e = silk(p, d, n, rnd() * 2. * PI); if (dot(e, e) > .1) alb += 1.7 * alb * min(seen(p, keepOut(e, n), eye), 20.) / max(falls, .05); }
    if (v >= 2.5 && v < 3.5) { vec3 r = refract(d, n, 1. / 1.53); for (int i = 0; i < 6; i++) { vec3 x = (p + r * .030 * (float(i) + .4)) * (36. + 5. * float(i)), z = hash3(floor(x) + float(i) * 13.); if (length(fract(x) - .5 - (z.zxy - .5) * .4) < .32) { vec3 fn = normalize(n + (z.yzx - .5) * 1.7); vec3 e = reflect(d, fn); if (dot(e, n) > 0.) return F * R + (1. - F) * exp(-.12 * float(i)) * mix(.45, .93, smoothstep(540., 620., lam)) * seen(p, e, eye); } } }
    float L = (1. - F) * rgb(alb) * falls + F * R; if (mode == 4) L += rgb(q.gl.xyz) * .5; return L;
}
float trace(vec3 p, vec3 d, int first) {
    vec3 N = rounded(first, p, d, -1.), eye = W(-d); if (q.fx.x > float(FX_METAL) - .5) return solid(p, d, N, eye); if (backed(N)) return foil(max(-dot(d, N), 0.)) * seen(p, reflect(d, N), eye);
    float n = index(), ci = max(-dot(d, N), 1e-5); vec3 kt = d + N * ci + grooves(first), s = cross(d, N); float sl = length(s); s = sl > 1e-4 ? s / sl : perp(d); float c2 = 1. - dot(kt, kt) / (n * n); if (c2 <= 0.) return seen(p, reflect(d, N), eye);
    vec2 a, R = edge(ci, sqrt(c2), 1., n); vec4 S = mueller(vec4(1, 0, 0, 0), 1. - R.x, 1. - R.y, sqrt((1. - R.x) * (1. - R.y)), 0.); vec3 X = s, k; float L = .5 * (R.x + R.y) * seen(p, reflect(d, N), eye);
    gZone = int(q.fx.x + .5) == FX_ZONES ? zone(p, q.fx.y) : 0.; inside(kt, N, n, S, X, k, d); keepSide(pl[(base + first) * 2].xyz, -1., k, d); float scat = fog();
    for (int b = 0; b < 400; b++) {
        float t; int hit = leave(p, d, t); if (hit < 0) break; vec3 m; int pk = pocketHit(p, d, k, t, m);
        if (scat > 0.) { float x = -log(max(1. - rnd(), 1e-7)) / scat; if (x < t) { S = vec4(S.x * exp(-absorb(p, d, x) * x), 0, 0, 0); p += d * x; float z = 1. - 2. * rnd(), f = 2. * PI * rnd(); d = vec3(sqrt(max(1. - z * z, 0.)) * vec2(cos(f), sin(f)), z); k = d * n; X = perp(d); if (S.x < .15) { float live = S.x / .15; if (rnd() > live) break; S /= live; } continue; } }
        float keep; float e = leg(p, d, t, b, keep); L += S.x * e; S *= keep; p += d * t;
        if (pk > 0) { through(pk, m, n, p, k, d, S, X, L); if (S.x < 1e-4) break; if (b > 20 && S.x < 4.) { if (rnd() > .8) break; S /= .8; } if (S.x < .15) { float live = S.x / .15; if (rnd() > live) break; S /= live; } continue; }
        m = rounded(hit, p, k, 1.); float km = dot(k, m), nk = length(k); kt = k - m * km; float cin = max(abs(km) / nk, 1e-5); vec3 ko = kt + grooves(hit); float kk = dot(ko, ko); s = cross(k, m); sl = length(s); if (sl > 1e-4) turn(S, X, normalize(d), s / sl);
        if (backed(m)) behind(cin, nk, kt, S);
        else if (kk < 1.) { float ct = sqrt(1. - kk); a = amps(cin, ct, nk, 1.); R = edge(cin, ct, nk, 1.); float outp = S.x * (1. - .5 * (R.x + R.y)) - S.y * .5 * (R.x - R.y); if (outp > 1e-5) L += outp * seen(p, keepOut(ko + m * ct, pl[(base + hit) * 2].xyz), eye); S = mueller(S, R.x, R.y, coatOf() == 1 ? sqrt(R.x * R.y) : a.x * a.y, 0.); }
        else { float w = sqrt(max(dot(kt, kt) - 1., 0.)) / nk, nn = 1. / (nk * nk), ph = 2. * (atan(w, cin) - atan(w, nn * cin)); S = mueller(S, 1., 1., cos(ph), sin(ph)); }   // total reflection loses nothing, but twists the polarization
        inside(kt, m, n, S, X, k, d); keepSide(pl[(base + hit) * 2].xyz, -1., k, d); if (S.x < 1e-4) break; if (b > 20 && S.x < 4.) { if (rnd() > .8) break; S /= .8; }   // light caught going round and round: follow a quarter of it and count that four times
        if (S.x < .15) { float live = S.x / .15; if (rnd() > live) break; S /= live; }   // only faint rays are gambled away, and a survivor never outweighs the light it stands for
    }
    return L;
}
void main() {
    loadStone(); ivec2 px = ivec2(gl_FragCoord.xy); vec4 sum = vec4(0); bool tab = u.tab.x > .5; if (tab && (u.tab.y > .5 && u.tab.y < 1.5 || gl_FragCoord.x < u.tab.z)) { o = sum; return; }
    vec3 mid = normalize(u.camF.xyz + u.camR.xyz * ((2. * gl_FragCoord.x / u.misc.y - 1.) * u.camR.w) + u.camU.xyz * ((1. - 2. * gl_FragCoord.y / u.misc.z) * u.camU.w)); const int stones = max(int(u.tab.w + .5), 1); int near = 0;   // a pair of earrings has two traced stones, and more in some designs: which of them could this pixel see?
    for (int i = 0; i < stones; i++) { vec3 v = u.cam.xyz - vec3(g[i].r0.w, g[i].r1.w, g[i].r2.w); if (length(cross(v, mid)) < g[i].sell.w * g[i].info.w + 3. * u.camU.w / u.misc.z * length(v)) near |= 1 << i; }
    if (near != 0) {
        if (tab) loadLamp(); seed(uint(px.x) * 1973u + uint(px.y) * 9277u + uint(pc.seed) * 26699u); int N = max(int(pc.rays), 1); float slide = rnd();
        for (int i = 0; i < N; i++) {
            vec2 f = (vec2(px) + vec2(rnd(), rnd())) / u.misc.yz; vec3 dw = normalize(u.camF.xyz + u.camR.xyz * ((2. * f.x - 1.) * u.camR.w) + u.camU.xyz * ((1. - 2. * f.y) * u.camU.w)); int hit = -1, who = -1, last = -1; float best = 1e9, t0 = 0.;
            for (int k = 0; k < stones; k++) if ((near >> k & 1) == 1) { loadStone(k); last = k; float t; int h = enter(toLocal(u.cam.xyz - center()) / q.info.w, toLocal(dw), t); if (h >= 0 && t * q.info.w < best) { best = t * q.info.w; t0 = t; hit = h; who = k; } }
            if (hit < 0) continue; if (who != last) loadStone(who); vec3 d = toLocal(dw), cam = toLocal(u.cam.xyz - center()) / q.info.w;
            if (tab && blocked(u.cam.xyz, W(d), t0 * q.info.w)) continue; float pdf = pickLam((float(i) + slide) / float(N));
            float L = trace(cam + d * t0, d, hit); if (isnan(L) || isinf(L)) L = 0.; sum += vec4(cmf(lam) * min(L, 80.) / (pdf * 106.857), 1.);
        }
        sum /= float(N); if (mode == 2) sum.xyz *= vec3(.827, 1., 3.7);   // eyes adapt to candlelight, but only about two thirds of the way
        sum.xyz = toRGB(sum.xyz);
    }
    o = pc.weight >= 1. ? sum : mix(texelFetch(prev, px, 0), sum, pc.weight);
}
